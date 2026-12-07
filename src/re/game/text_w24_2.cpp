// Nachbauten aus Welle 24, Paket 2 (0x439d20 bis 0x44fc80): Rückrufe, die nur als Direktwert vorkommen
// (meist Nachrichtenfunktionen von Tabelleneinträgen), alle als naked asm 1:1 aus dem Listing. Beleg ghidra/dump.py
// <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include "switch_tables.h"

namespace {
auto* const sub_402450 = re::orig<void* __cdecl()>(0x402450);
auto* const bug_message_431da0 =
    re::orig<int __cdecl(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*p1*/, void* /*p2*/)>(0x431da0);
auto* const state_reset_433750 = re::orig<int __cdecl(void* p, int a2, int timer_owner)>(0x433750);
auto* const unit_tick_433970 = re::orig<uint32_t __cdecl(void* p, void* a2, void* a3)>(0x433970);
auto* const release_target_effects_433f10 = re::orig<void* __cdecl(void* p)>(0x433f10);
auto* const orient_and_glow_4340e0 = re::orig<void __cdecl(void* p)>(0x4340e0);
auto* const node_init_434540 = re::orig<void __cdecl(void* p)>(0x434540);
auto* const rotate_set_434880 = re::orig<void __cdecl(void*, float, float)>(0x434880);
auto* const copy_vec_434960 = re::orig<void* __cdecl(void* obj)>(0x434960);
auto* const slots_expire_434a80 = re::orig<void __cdecl(void* p)>(0x434a80);
auto* const influence_sum_434b00 = re::orig<float __cdecl(int a, const float* b, float c)>(0x434b00);
auto* const dispatch_22b_clear_dc_434c90 = re::orig<int __cdecl(void*)>(0x434c90);
auto* const field_dc_get_434d20 = re::orig<int __cdecl(void*)>(0x434d20);
auto* const list_max_f14_439320 = re::orig<void* __cdecl(void* list)>(0x439320);
auto* const list_delete_by_field_c_4393c0 = re::orig<int __cdecl(void*, int)>(0x4393c0);
auto* const list_reset_set_14_439510 = re::orig<int __cdecl(void*, int, uint32_t)>(0x439510);
auto* const fn_4395c0 = re::orig<int __cdecl(void*, int)>(0x4395c0);
auto* const add_target_439b00 = re::orig<int __cdecl(void*, void*)>(0x439b00);
auto* const near_check_toggle_43ac00 = re::orig<void __cdecl(void* p)>(0x43ac00);
auto* const spawn_marker_43ae40 = re::orig<void __cdecl(void* p, int q)>(0x43ae40);
auto* const erupt_start_43afc0 = re::orig<int __cdecl(void*, int, int)>(0x43afc0);
auto* const random_child_effect_43b130 = re::orig<int __cdecl(void* p)>(0x43b130);
auto* const timer_restart_43b2c0 = re::orig<void* __cdecl(int a, int* t, int interval)>(0x43b2c0);
auto* const send_32c_to_targets_43b310 = re::orig<void __cdecl(void* obj, int a, int b, void* c)>(0x43b310);
auto* const timer_restart_slot_43b390 = re::orig<void* __cdecl(void* p, int idx)>(0x43b390);
auto* const dispatch_123_cmp_43b3c0 = re::orig<int __cdecl(void* p)>(0x43b3c0);
auto* const timer_slot_sync_43b400 = re::orig<int __cdecl(void* p)>(0x43b400);
auto* const check_32c_43b450 = re::orig<void __cdecl(void* p)>(0x43b450);
auto* const fade_step_43b4c0 = re::orig<void __cdecl(void* p)>(0x43b4c0);
auto* const cleanup_spawn_effects_43b540 = re::orig<int __cdecl(void* p, int effects)>(0x43b540);
auto* const bughole_text_parse_43b990 = re::orig<void __cdecl(int a1, int a2, void* cfg)>(0x43b990);
auto* const bughole_explode_create_43c8b0 = re::orig<int __cdecl(void* p)>(0x43c8b0);
auto* const bughole_init_43ca20 = re::orig<int __cdecl(void* p, void* q)>(0x43ca20);
auto* const bughole_init_43cba0 = re::orig<int __cdecl(void* p, int target)>(0x43cba0);
auto* const reset_state_43ce30 = re::orig<int __cdecl(int* p)>(0x43ce30);
auto* const link_pair_43ce60 = re::orig<void __cdecl(void* p)>(0x43ce60);
auto* const send_300_mission_text_43cf10 = re::orig<void __cdecl(int, void* obj, int target)>(0x43cf10);
auto* const timer_step_43cf80 = re::orig<void __cdecl(void*)>(0x43cf80);
auto* const entries_reset_if_flags_43cfe0 = re::orig<int __cdecl(void* p)>(0x43cfe0);
auto* const tree_release_43ed30 = re::orig<int __cdecl(void*)>(0x43ed30);
auto* const tree_time_update_43f270 = re::orig<int __cdecl(void*)>(0x43f270);
auto* const tree_sum_9c_43f780 = re::orig<int __cdecl(void* obj)>(0x43f780);
auto* const object_init_4410d0 = re::orig<int __cdecl(void* p)>(0x4410d0);
auto* const events_insert_11_4411f0 = re::orig<int __cdecl(void* p)>(0x4411f0);
auto* const dispatch_415_441240 = re::orig<int __cdecl(void* p)>(0x441240);
auto* const field_198_update_441380 = re::orig<void __cdecl(void* p)>(0x441380);
auto* const nearest_assign_type22_entries_4413d0 = re::orig<int __cdecl(void* p)>(0x4413d0);
auto* const random_entry_dispatch_441450 = re::orig<int __cdecl(void* p)>(0x441450);
auto* const cluster_collect_441540 = re::orig<void __cdecl(void* p)>(0x441540);
auto* const entry_create_if_list_empty_441860 = re::orig<void __cdecl(void* p)>(0x441860);
auto* const entries_update_441b90 = re::orig<int __cdecl(void* p)>(0x441b90);
auto* const send_426_to_entries_441de0 = re::orig<void __cdecl(void* p)>(0x441de0);
auto* const dispatch_113_337_441e60 = re::orig<int __cdecl(void* p)>(0x441e60);
auto* const send_23b_32c_to_targets_441fe0 = re::orig<int __cdecl(void* p)>(0x441fe0);
auto* const value_190_update_443300 = re::orig<void __cdecl(void* p, float a2)>(0x443300);
auto* const state_198_to_8_4435b0 = re::orig<int __cdecl(void* p)>(0x4435b0);
auto* const spw_slot_select_speed_443630 = re::orig<void __cdecl(void* p, float speed, int* slot)>(0x443630);
auto* const vectors_copy_446b80 = re::orig<int __cdecl(void* p)>(0x446b80);
auto* const plasma_explode_4496f0 = re::orig<void* __cdecl(void* p)>(0x4496f0);
auto* const neighbor_contacts_44c5c0 = re::orig<void __cdecl(void* p)>(0x44c5c0);
auto* const orient_quat_update_44ec70 = re::orig<int __cdecl(void* p)>(0x44ec70);
auto* const tanker_explode_44ef90 = re::orig<void* __cdecl(void* p)>(0x44ef90);
auto* const tree_rebuild_4897a0 = re::orig<void __cdecl(void*)>(0x4897a0);
auto* const net_object_add_489930 = re::orig<void* __cdecl(void*, const void*, float, const void*)>(0x489930);
auto* const dispatch_a14_491910 = re::orig<int __cdecl(int)>(0x491910);
auto* const dispatch_a15_491930 = re::orig<int __cdecl(void*, float)>(0x491930);
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const entry_create_493ca0 =
    re::orig<void* __cdecl(int, void*, int, float, uint32_t, int, int, int, int, const int*)>(0x493ca0);
auto* const cast_vector_set_4942c0 = re::orig<void __cdecl(void*, const float*)>(0x4942c0);
auto* const world_icon_add_4948e0 = re::orig<int __cdecl(uint32_t, const int*, const int*, const int*, int)>(0x4948e0);
auto* const timer_set_for_key_494b70 = re::orig<void* __cdecl(int a, int b)>(0x494b70);
auto* const list_set_flag4_494be0 = re::orig<void* __cdecl(int key, int val)>(0x494be0);
auto* const list_remove_all_by_owner_494c30 = re::orig<int __cdecl(int)>(0x494c30);
auto* const obj_fade_497250 = re::orig<int __cdecl(void*, int)>(0x497250);
auto* const list_move_back_14_497300 = re::orig<int __cdecl(void*, void*)>(0x497300);
auto* const list_take_first_14_497330 = re::orig<void* __cdecl(void*)>(0x497330);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const text_at_world_pos_4a67d0 = re::orig<int __cdecl(int obj, int text, const float* pos)>(0x4a67d0);
auto* const global_5b7ec4_get = re::orig<void* __cdecl()>(0x4f0020);
auto* const global_5b7ecc_get = re::orig<int __cdecl()>(0x4f0030);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const global_5b851c_prev = re::orig<int __cdecl()>(0x4f1580);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const sound_play_plain_volume_4f4c10 = re::orig<int __cdecl(int, const void*)>(0x4f4c10);
auto* const sample_stop_4f4c70 = re::orig<int __cdecl(int)>(0x4f4c70);
auto* const sound_set_entry_value_4f5410 = re::orig<int __cdecl(int, int)>(0x4f5410);
auto* const sound_set_entry_vec3_4f55d0 = re::orig<int* __cdecl(int, const void*)>(0x4f55d0);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const frame_start_seconds = re::orig<float __cdecl()>(0x533ec0);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const frame_rate_avg = re::orig<float __cdecl()>(0x533f20);
auto* const va_format = re::orig<const char* __cdecl(const char*, ...)>(0x533ff0);
auto* const timer_ms_add_e0_537530 = re::orig<void* __cdecl(int, int, int*, int)>(0x537530);
auto* const timer_delete = re::orig<void __cdecl(void* timer)>(0x537560);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const list_free_all = re::orig<int __cdecl(void* list)>(0x53bf50);
auto* const list_next = re::orig<void* __cdecl(void* list, void* node)>(0x53bf90);
auto* const list_delete = re::orig<int __cdecl(void* node)>(0x53c010);
auto* const list_push_back = re::orig<void __cdecl(void* list, void* node)>(0x53c0e0);
auto* const list_first = re::orig<void* __cdecl(void* list)>(0x53c140);
auto* const fpu_atan2 = re::orig<double __cdecl(float, float)>(0x53c590);
auto* const vec3_dist_sq_53c960 = re::orig<double __cdecl(const float*, const float*)>(0x53c960);
auto* const vec3_distance_53c990 = re::orig<double __cdecl(const float*, const float*)>(0x53c990);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const dynamic_object_create_5400b0 = re::orig<int __cdecl(int, int, int, int, int, int)>(0x5400b0);
auto* const spw_find_trace_by_name_5401a0 = re::orig<int __cdecl(void*, const char*)>(0x5401a0);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);
auto* const spw_set_slot_speed = re::orig<int __cdecl(void*, uint32_t, float)>(0x540300);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const spw_find_named_child_then_541430_541a60 = re::orig<int __cdecl(int, const char*, void*, int*)>(0x541a60);
auto* const event_insert_scaled_542160 =
    re::orig<int __cdecl(void* obj, float key, uint32_t a, int idx, uint32_t b, const void* src)>(0x542160);
auto* const event_insert_type_field_5421a0 =
    re::orig<int __cdecl(void* obj, uint32_t a, int idx, uint32_t b, const void* src)>(0x5421a0);
auto* const file_load_dispatch_wrapper_545d20 =
    re::orig<int __cdecl(const char* path, void* display, int* out, int a)>(0x545d20);
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
}  // namespace

// Nachrichtenfunktion des Tabelleneintrags 0xb5 (eingetragen in text_43.cpp, table_entry_set_b5_439cb0), nur als
// Direktwert erreichbar. Ruft u. a. node_release_492030, list_first, send_122_49ab00, list_move_back_14_497300; Texte
// "[BUGHOLE]_Spawning_Point_Bug", "[BUGHOLE]_Dynamic_Object_Bug"; 5 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus
// dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x439d20
__declspec(naked) int __cdecl entry_b5_message_439d20(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x14
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x2c]
        push esi
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x2c]
        push edi
        cmp eax, 0x346
        ja L_43a7c6
        cmp eax, 0x346
        jz L_43a7ad
        cmp eax, 0x21a
        ja L_43a5da
        jz L_43a59e
        cmp eax, 0x12c
        ja L_43a260
        jz L_43a250
        cmp eax, 0x6
        ja L_43a06a
        jz L_439f77
        dec eax
        jz L_439e51
        dec eax
        jnz L_43a56f
        mov eax, dword ptr [esi + 0x8]
        xor ebx, ebx
        cmp eax, ebx
        jz L_439da3
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x8], ebx
    L_439da3:
        mov eax, dword ptr [esi + 0x2c]
        cmp eax, ebx
        jz L_439db0
        mov dword ptr [eax + 0xc8], ebx
    L_439db0:
        mov eax, dword ptr [esi + 0x30]
        cmp eax, ebx
        jz L_439dbd
        mov dword ptr [eax + 0xc8], ebx
    L_439dbd:
        mov ecx, dword ptr [esi]
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebx
        jz L_439df6
    L_439dcf:
        mov edi, dword ptr [eax + 0x8]
        push eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_move_back_14_497300]
        push edi
        call dword ptr [spw_object_free_53f970]
        mov edx, dword ptr [esi]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x10
        cmp eax, ebx
        jnz L_439dcf
    L_439df6:
        mov eax, dword ptr [esi + 0x20]
        cmp eax, ebx
        jz L_439e09
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x20], ebx
    L_439e09:
        mov eax, dword ptr [esi + 0x24]
        cmp eax, ebx
        jz L_439e1c
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x24], ebx
    L_439e1c:
        mov eax, dword ptr [esi + 0xc8]
        cmp eax, ebx
        jz L_439e35
        push eax
        call dword ptr [tree_release_43ed30]
        add esp, 0x4
        mov dword ptr [esi + 0xc8], ebx
    L_439e35:
        mov eax, dword ptr [esi + 0x50]
        cmp eax, ebx
        jz L_43a56f
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x50], ebx
        jmp L_43a56f
    L_439e51:
        mov ecx, dword ptr [esp + 0x38]
        xor ebx, ebx
        mov dword ptr [esi], ebp
        mov dword ptr [esi + 0x18], ebx
        mov eax, dword ptr [ebp + 0x84]
        mov dword ptr [esi + 0x50], ebx
        mov dword ptr [esi + 0x54], eax
        mov edi, dword ptr [ecx + 0x38]
        mov dword ptr [esi + 0x28], ebx
        call dword ptr [send_122_49ab00]
        test byte ptr [eax + 0x80], 0x1
        jz L_43a56f
        push edi
        push esi
        call dword ptr [bughole_init_43ca20]
        add esp, 0x8
        test eax, eax
        jz L_439e9d
        push edi
        push esi
        mov dword ptr [esi + 0x10], ebx
        call dword ptr [link_pair_43ce60]
        add esp, 0x8
        jmp L_439eb3
    L_439e9d:
        mov edx, dword ptr [esp + 0x28]
        push edi
        push edx
        push esi
        mov dword ptr [esi + 0x10], 0x1
        call dword ptr [reset_state_43ce30]
        add esp, 0xc
    L_439eb3:
        mov eax, dword ptr [esp + 0x28]
        push eax
        push esi
        call dword ptr [bughole_init_43cba0]
        push esi
        call dword ptr [bughole_explode_create_43c8b0]
        mov ecx, dword ptr [esp + 0x34]
        push ecx
        push edi
        push esi
        call dword ptr [send_300_mission_text_43cf10]
        mov edx, dword ptr [esi + 0x90]
        lea ecx, dword ptr [esi + 0x20]
        mov eax, dword ptr [esi + edx*4 + 0x1e8]
        mov edx, dword ptr [esp + 0x40]
        push eax
        push ecx
        push edx
        call dword ptr [timer_restart_43b2c0]
        push edi
        push esi
        call dword ptr [spawn_marker_43ae40]
        push esi
        call dword ptr [entries_reset_if_flags_43cfe0]
        mov eax, dword ptr [esi + 0xc8]
        add esp, 0x30
        cmp eax, ebx
        jz L_439f15
        push eax
        call dword ptr [tree_sum_9c_43f780]
        add esp, 0x4
        mov dword ptr [esi + 0x12c], eax
    L_439f15:
        mov eax, dword ptr [esi + 0x10]
        sub eax, ebx
        jz L_439f4a
        dec eax
        jz L_439f38
        dec eax
        jnz L_43a56f
        push 0x563e70
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_43a56f
    L_439f38:
        push 0x563e44
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_43a56f
    L_439f4a:
        mov eax, dword ptr [esi + 0x18]
        test eax, 0x100000
        jnz L_439f65
        or eax, 0x1000000
        push esi
        mov dword ptr [esi + 0x18], eax
        call dword ptr [near_check_toggle_43ac00]
        add esp, 0x4
    L_439f65:
        push 0x563e18
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_43a56f
    L_439f77:
        cmp ebp, dword ptr [esi + 0x20]
        jnz L_439fa0
        test byte ptr [esi + 0x18], 0x1
        jnz L_43a56f
        cmp dword ptr [esi + 0xc], 0x2
        jnz L_43a56f
        push 0x0
        push esi
        call dword ptr [fn_4395c0]
        add esp, 0x8
        jmp L_43a56f
    L_439fa0:
        cmp ebp, dword ptr [esi + 0x24]
        jnz L_43a56f
        cmp dword ptr [esi + 0x10], 0x1
        jnz L_43a56f
        mov eax, dword ptr [esi + 0x18]
        test ah, 0x80
        jnz L_43a56f
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ecx + 0x88]
        mov dword ptr [esp + 0x10], eax
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_43a56f
        mov edx, dword ptr [esp + 0x10]
        lea eax, dword ptr [ecx + 0x20]
        mov ecx, dword ptr [ecx + 0x14]
        push edx
        push eax
        push ecx
        call dword ptr [influence_sum_434b00]
        mov eax, dword ptr [esi + 0x18]
        add esp, 0xc
        fst dword ptr [esi + 0xb0]
        test eax, 0x10000
        jz L_43a01b
        fadd dword ptr ds:[0x55c344]
        and eax, 0xfffeffff
        mov dword ptr [esi + 0x18], eax
        fstp dword ptr [esi + 0xb0]
        jmp L_43a01d
    L_43a01b:
        fstp st
    L_43a01d:
        fld dword ptr [esi + 0xb0]
        fcomp dword ptr [esi + 0xb4]
        fnstsw ax
        test ah, 0x1
        jnz L_43a56f
        mov eax, dword ptr [esi + 0x10]
        xor ebx, ebx
        cmp eax, ebx
        jnz L_43a053
        fld dword ptr [esi + 0xb0]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_43a053
        mov dword ptr [esi + 0x10], ebx
    L_43a053:
        mov edx, dword ptr [esi + 0xb0]
        mov dword ptr [esi + 0xb8], ebx
        mov dword ptr [esi + 0xb4], edx
        jmp L_43a56f
    L_43a06a:
        cmp eax, 0x10
        jz L_43a084
        cmp eax, 0x118
        jnz L_43a56f
        mov eax, dword ptr [esi]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_43a084:
        cmp dword ptr [ebp + 0x10], 0x3
        jnz L_43a56f
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [eax + 0x80]
        test ch, 0x8
        jz L_43a56f
        mov eax, dword ptr [esi + 0x18]
        xor ebx, ebx
        test eax, 0x20000000
        mov byte ptr [esp + 0x13], bl
        mov byte ptr [esp + 0x10], 0xc8
        mov byte ptr [esp + 0x11], bl
        mov byte ptr [esp + 0x12], bl
        jz L_43a103
        mov eax, dword ptr [esi]
        lea ecx, dword ptr [esp + 0x18]
        fld dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [eax + 0x28]
        fadd dword ptr ds:[0x55c3f0]
        lea eax, dword ptr [esp + 0x10]
        push eax
        push ecx
        fstp dword ptr [esp + 0x28]
        push 0x563e10
        call dword ptr [va_format]
        mov edx, dword ptr [ebp + 0x8]
        add esp, 0x4
        push eax
        mov eax, dword ptr [edx + 0x10]
        push eax
        call dword ptr [text_at_world_pos_4a67d0]
        add esp, 0x10
    L_43a103:
        mov eax, dword ptr [esi]
        lea ecx, dword ptr [esp + 0x10]
        lea edx, dword ptr [esp + 0x18]
        push ecx
        fld dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [eax + 0x28]
        fadd dword ptr ds:[0x55c3ec]
        mov eax, dword ptr [esi + 0x140]
        push edx
        push eax
        push 0x563e04
        fstp dword ptr [esp + 0x30]
        call dword ptr [va_format]
        mov ecx, dword ptr [ebp + 0x8]
        add esp, 0x8
        mov edx, dword ptr [ecx + 0x10]
        push eax
        push edx
        call dword ptr [text_at_world_pos_4a67d0]
        mov eax, dword ptr [esi]
        mov edx, dword ptr [esi + 0x12c]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x18]
        fld dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [eax + 0x28]
        fadd dword ptr ds:[0x55c380]
        lea eax, dword ptr [esp + 0x10]
        push eax
        mov eax, dword ptr [esi + 0x128]
        push ecx
        push edx
        push eax
        push 0x563df8
        fstp dword ptr [esp + 0x34]
        call dword ptr [va_format]
        mov ecx, dword ptr [ebp + 0x8]
        add esp, 0xc
        mov edx, dword ptr [ecx + 0x10]
        push eax
        push edx
        call dword ptr [text_at_world_pos_4a67d0]
        mov eax, dword ptr [esi]
        mov edx, dword ptr [esi + 0x90]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x18]
        fld dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [eax + 0x28]
        fadd dword ptr ds:[0x55c4b0]
        lea eax, dword ptr [esp + 0x10]
        push eax
        push ecx
        mov ecx, dword ptr [esi + 0x130]
        fstp dword ptr [esp + 0x28]
        mov eax, dword ptr [esi + edx*4 + 0x134]
        push eax
        push ecx
        push 0x563dec
        call dword ptr [va_format]
        mov edx, dword ptr [ebp + 0x8]
        add esp, 0xc
        push eax
        mov eax, dword ptr [edx + 0x10]
        push eax
        call dword ptr [text_at_world_pos_4a67d0]
        mov eax, dword ptr [esi]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x10]
        lea edx, dword ptr [esp + 0x18]
        fld dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [eax + 0x28]
        fadd dword ptr ds:[0x55c3b0]
        mov eax, dword ptr [esi + 0x90]
        push ecx
        push edx
        fstp dword ptr [esp + 0x28]
        mov ecx, dword ptr [esi + eax*4 + 0x1e8]
        push ecx
        push 0x563de0
        call dword ptr [va_format]
        mov edx, dword ptr [ebp + 0x8]
        add esp, 0x8
        push eax
        mov eax, dword ptr [edx + 0x10]
        push eax
        call dword ptr [text_at_world_pos_4a67d0]
        add esp, 0x10
        jmp L_43a56f
    L_43a250:
        push ebp
        push esi
        push ecx
        call dword ptr [bughole_text_parse_43b990]
        add esp, 0xc
        jmp L_43a56f
    L_43a260:
        add eax, 0xfffffec5
        cmp eax, 0xde
        ja L_43a56f
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_43aa48]
        cmp ecx, 0
        je L_43a4b5
        cmp ecx, 1
        je L_43a27f
        cmp ecx, 2
        je L_43a408
        cmp ecx, 3
        je L_43a440
        cmp ecx, 4
        je L_43a473
        cmp ecx, 5
        je L_43a56f
        int 3  // Sprungtabelle 0x43aa30 (6 Einträge), ecx vorher geprüft
    L_43a27f:
        mov eax, dword ptr [esi + 0xc8]
        xor ebx, ebx
        cmp eax, ebx
        jz L_43a294
        push eax
        call dword ptr [tree_time_update_43f270]
        add esp, 0x4
    L_43a294:
        fld dword ptr [esi + 0xa4]
        fcomp dword ptr ds:[0x55c438]
        fnstsw ax
        test ah, 0x1
        jz L_43a2b8
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0xa4]
        fstp dword ptr [esi + 0xa4]
    L_43a2b8:
        push esi
        call dword ptr [timer_step_43cf80]
        mov eax, dword ptr [esi + 0x50]
        add esp, 0x4
        cmp eax, ebx
        jz L_43a346
        test byte ptr [eax + 0x40], 0x1
        jnz L_43a346
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0xbc]
        fst dword ptr [esi + 0xbc]
        fcomp dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, 0x1
        jnz L_43a31e
        mov eax, dword ptr [esi + 0x50]
        mov dword ptr [esi + 0xbc], 0x41200000
        mov edx, dword ptr [eax + 0x40]
        or edx, 0x1
        mov dword ptr [eax + 0x40], edx
        mov eax, dword ptr [esi + 0x2c]
        cmp eax, ebx
        jz L_43a30f
        mov dword ptr [eax + 0xc8], ebx
    L_43a30f:
        mov eax, dword ptr [esi + 0x30]
        cmp eax, ebx
        jz L_43a346
        mov dword ptr [eax + 0xc8], ebx
        jmp L_43a346
    L_43a31e:
        mov edx, dword ptr [esi]
        fld dword ptr [edx + 0x84]
        call dword ptr [__ftol]
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [esi + 0x50]
        fild dword ptr [esp + 0x10]
        push ecx
        fdiv dword ptr [esi + 0x54]
        fstp dword ptr [esp]
        push eax
        call dword ptr [dispatch_a15_491930]
        add esp, 0x8
    L_43a346:
        mov eax, dword ptr [esi + 0xc]
        cmp eax, 0x3
        ja L_43a56f
        cmp eax, 0
        je L_43a359
        cmp eax, 1
        je L_43a386
        cmp eax, 2
        je L_43a3c2
        cmp eax, 3
        je L_43a3ee
        int 3  // Sprungtabelle 0x43ab28 (4 Einträge), eax vorher geprüft
    L_43a359:
        mov eax, dword ptr [esi + 0x18]
        test ah, 0x80
        jnz L_43a56f
        push esi
        call dword ptr [dispatch_123_cmp_43b3c0]
        add esp, 0x4
        test eax, eax
        jz L_43a56f
        push ebx
        push ebx
        push esi
        call dword ptr [erupt_start_43afc0]
        add esp, 0xc
        jmp L_43a56f
    L_43a386:
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c4ac]
        fstp dword ptr [esp + 0x10]
        call dword ptr [frame_seconds_avg]
        fmul dword ptr [esi + 0x38]
        fcomp dword ptr [esp + 0x10]
        fnstsw ax
        test ah, 0x41
        jnz L_43a56f
        push esi
        call dword ptr [random_child_effect_43b130]
        add esp, 0x4
        jmp L_43a56f
    L_43a3c2:
        cmp dword ptr [esi + 0x10], 0x2
        jz L_43a3da
        test dword ptr [esi + 0x18], 0x100000
        jnz L_43a3da
        push esi
        call dword ptr [near_check_toggle_43ac00]
        add esp, 0x4
    L_43a3da:
        push esi
        call dword ptr [timer_slot_sync_43b400]
        push esi
        call dword ptr [check_32c_43b450]
        add esp, 0x8
        jmp L_43a56f
    L_43a3ee:
        mov eax, dword ptr [esi + 0x18]
        test ah, 0x4
        jz L_43a56f
        push esi
        call dword ptr [fade_step_43b4c0]
        add esp, 0x4
        jmp L_43a56f
    L_43a408:
        mov eax, dword ptr [esi + 0x50]
        xor ebx, ebx
        xor edi, edi
        cmp eax, ebx
        jz L_43a5d0
        test byte ptr [eax + 0x40], 0x1
        jnz L_43a5d0
        mov ecx, dword ptr [esi]
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebx
        jz L_43a436
        mov edi, dword ptr [eax + 0x8]
    L_43a436:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_43a440:
        mov dword ptr [esp + 0x18], 0x0
        mov eax, dword ptr [esp + 0x18]
        mov edx, ebp
        mov dword ptr [esp + 0x1c], 0x0
        mov ecx, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x20], 0x3f800000
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x20]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
        jmp L_43a56f
    L_43a473:
        mov eax, dword ptr [esi + 0x18]
        mov ecx, dword ptr [esi]
        or eax, 0x10000
        xor edi, edi
        mov dword ptr [esi + 0x18], eax
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_43a4ab
        cmp dword ptr [esi + 0xc], 0x3
        jz L_43a4a0
        mov edi, 0x1
    L_43a4a0:
        push 0x1
        push esi
        call dword ptr [cleanup_spawn_effects_43b540]
        add esp, 0x8
    L_43a4ab:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_43a4b5:
        mov eax, dword ptr [esi + 0xc]
        cmp eax, 0x2
        jz L_43a4c6
        cmp eax, 0x1
        jnz L_43a56f
    L_43a4c6:
        mov eax, dword ptr [esi + 0x50]
        xor ebx, ebx
        cmp eax, ebx
        jz L_43a56f
        mov edx, dword ptr [eax + 0x40]
        and edx, 0xfffffffe
        mov dword ptr [eax + 0x40], edx
        mov eax, dword ptr [esi + 0x2c]
        cmp eax, ebx
        mov dword ptr [esi + 0xbc], ebx
        jz L_43a4f1
        mov edx, dword ptr [esi]
        mov dword ptr [eax + 0xc8], edx
    L_43a4f1:
        mov eax, dword ptr [esi + 0x30]
        cmp eax, ebx
        jz L_43a500
        mov ecx, dword ptr [esi]
        mov dword ptr [eax + 0xc8], ecx
    L_43a500:
        mov eax, dword ptr [esi + 0x18]
        mov ebp, 0x200000
        test eax, ebp
        jnz L_43a56b
        mov edx, dword ptr [esp + 0x34]
        push edx
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        add esp, 0x4
        cmp edi, ebx
        jz L_43a56b
        mov edx, dword ptr [esi + 0x18]
        or edx, ebp
        mov eax, edx
        mov dword ptr [esi + 0x18], edx
        test ah, 0x40
        jz L_43a548
        mov eax, dword ptr [edi + 0xcc]
        push ebx
        push 0x4000
        push 0x283
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_43a548:
        test dword ptr [esi + 0x18], 0x184000
        jnz L_43a56b
        mov ecx, dword ptr [edi + 0xcc]
        push ebx
        push 0x100000
        push 0x283
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_43a56b:
        mov ebp, dword ptr [esp + 0x34]
    L_43a56f:
        mov ecx, dword ptr [esp + 0x30]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x44]
        mov eax, esp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x34]
        mov dword ptr [eax + 0x4], ebp
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x38]
        push eax
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_43a59e:
        mov eax, dword ptr [esi + 0x18]
        test eax, 0x400000
        jnz L_43a659
        mov edx, dword ptr [esi + 0xc]
        mov ecx, 0x2
        cmp edx, ecx
        jnz L_43a659
        cmp dword ptr [esi + 0x10], ecx
        jz L_43a659
        test eax, 0x10000000
        jnz L_43a659
    L_43a5d0:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_43a5da:
        cmp eax, 0x315
        ja L_43a702
        jz L_43a6f6
        add eax, 0xfffffde4
        cmp eax, 0x34
        ja L_43a56f
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_43ab50]
        cmp edx, 0
        je L_43a608
        cmp edx, 1
        je L_43a666
        cmp edx, 2
        je L_43a630
        cmp edx, 3
        je L_43a659
        cmp edx, 4
        je L_43a625
        cmp edx, 5
        je L_43a56f
        int 3  // Sprungtabelle 0x43ab38 (6 Einträge), edx vorher geprüft
    L_43a608:
        cmp dword ptr [esi + 0xc], 0x2
        jnz L_43a659
        mov esi, dword ptr [esi + 0x50]
        test esi, esi
        jz L_43a659
        test byte ptr [esi + 0x40], 0x1
        jnz L_43a659
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_43a625:
        lea eax, dword ptr [esi + 0x78]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_43a630:
        mov eax, dword ptr [esi]
        add eax, 0x20
        mov ecx, eax
        mov eax, dword ptr [esp + 0x34]
        mov edx, eax
        mov esi, dword ptr [ecx]
        mov dword ptr [edx], esi
        mov esi, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], esi
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        fld dword ptr [eax + 0x8]
        fadd dword ptr ds:[0x55c358]
        fstp dword ptr [eax + 0x8]
    L_43a659:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_43a666:
        mov edx, dword ptr [esp + 0x28]
        xor ebx, ebx
        push ebx
        push ebx
        push 0x354
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, 0x1
        jnz L_43a56f
        mov eax, dword ptr [esp + 0x28]
        push ebx
        push ebx
        push 0x355
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_43a56f
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0x10]
        push edx
        call dword ptr [list_remove_all_by_owner_494c30]
        mov eax, dword ptr [esi]
        push 0x1
        add eax, 0x20
        push eax
        push ebx
        push ebx
        push 0x7
        call dword ptr [world_icon_add_4948e0]
        mov edi, eax
        add esp, 0x18
        cmp edi, ebx
        jl L_43a56f
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0x10]
        push edx
        push edi
        call dword ptr [list_set_flag4_494be0]
        mov dword ptr [esp + 0x18], ebp
        mov dword ptr [esp + 0x1c], ebx
        fild qword ptr [esp + 0x18]
        call dword ptr [__ftol]
        push eax
        push edi
        call dword ptr [timer_set_for_key_494b70]
        add esp, 0x10
        jmp L_43a56f
    L_43a6f6:
        mov eax, dword ptr [esp + 0x38]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_43a702:
        add eax, 0xfffffcbf
        cmp eax, 0x4
        ja L_43a56f
        cmp eax, 0
        je L_43a717
        cmp eax, 1
        je L_43a726
        cmp eax, 2
        je L_43a733
        cmp eax, 3
        je L_43a740
        cmp eax, 4
        je L_43a77d
        int 3  // Sprungtabelle 0x43ab88 (5 Einträge), eax vorher geprüft
    L_43a717:
        push ebp
        push esi
        call dword ptr [fn_4395c0]
        add esp, 0x8
        jmp L_43a56f
    L_43a726:
        mov eax, dword ptr [esi + 0x18]
        and al, 0xfe
        mov dword ptr [esi + 0x18], eax
        jmp L_43a56f
    L_43a733:
        mov eax, dword ptr [esi + 0x18]
        or al, 0x1
        mov dword ptr [esi + 0x18], eax
        jmp L_43a56f
    L_43a740:
        xor ebx, ebx
        mov dword ptr [esp + 0x10], 0x0
        cmp ebp, ebx
        jz L_43a755
        mov eax, dword ptr [ebp]
        mov dword ptr [esp + 0x10], eax
    L_43a755:
        mov edi, dword ptr [esi + 0x18]
        push 0x2
        and edi, 0xffff7fff
        push esi
        mov dword ptr [esi + 0x18], edi
        call dword ptr [timer_restart_slot_43b390]
        mov ecx, dword ptr [esp + 0x18]
        push ebx
        push ecx
        push esi
        call dword ptr [erupt_start_43afc0]
        add esp, 0x14
        jmp L_43a56f
    L_43a77d:
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [esi + eax*4 + 0x1e8], ebp
        mov ecx, dword ptr [esi + 0x90]
        cmp ecx, eax
        jnz L_43a56f
        mov edx, dword ptr [esp + 0x28]
        add esi, 0x20
        push ebp
        push esi
        push edx
        call dword ptr [timer_restart_43b2c0]
        add esp, 0xc
        jmp L_43a56f
    L_43a7ad:
        mov eax, dword ptr [esp + 0x38]
        cmp eax, 0x3
        jnc L_43a56f
        mov dword ptr [esi + eax*4 + 0x134], ebp
        jmp L_43a56f
    L_43a7c6:
        add eax, 0xfffffcb8
        cmp eax, 0x17
        ja L_43a56f
        cmp eax, 0
        je L_43a7db
        cmp eax, 1
        je L_43a80c
        cmp eax, 2
        je L_43a8ab
        cmp eax, 3
        je L_43a8c5
        cmp eax, 4
        je L_43a56f
        cmp eax, 5
        je L_43a7eb
        cmp eax, 6
        je L_43a801
        cmp eax, 7
        je L_43a900
        cmp eax, 8
        je L_43a910
        cmp eax, 9
        je L_43a929
        cmp eax, 10
        je L_43a937
        cmp eax, 11
        je L_43a93f
        cmp eax, 12
        je L_43a957
        cmp eax, 13
        je L_43a962
        cmp eax, 14
        je L_43a96d
        cmp eax, 15
        je L_43a97b
        cmp eax, 16
        je L_43a998
        cmp eax, 17
        je L_43a9b5
        cmp eax, 18
        je L_43a9c5
        cmp eax, 19
        je L_43a9d3
        cmp eax, 20
        je L_43a9f4
        cmp eax, 21
        je L_43a56f
        cmp eax, 22
        je L_43aa11
        cmp eax, 23
        je L_43aa1f
        int 3  // Sprungtabelle 0x43ab9c (24 Einträge), eax vorher geprüft
    L_43a7db:
        push 0x1
        push esi
        call dword ptr [cleanup_spawn_effects_43b540]
        add esp, 0x8
        jmp L_43a56f
    L_43a7eb:
        mov ecx, dword ptr [esp + 0x34]
        push ecx
        push esi
        call dword ptr [add_target_439b00]
        add esp, 0x8
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_43a801:
        mov eax, dword ptr [esi + 0x4]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_43a80c:
        mov eax, dword ptr [esp + 0x38]
        xor ebx, ebx
        cmp eax, 0x1b
        jnz L_43a827
        cmp dword ptr [esi + 0x124], ebx
        jle L_43a827
        dec dword ptr [esi + 0x120]
        jmp L_43a852
    L_43a827:
        cmp dword ptr [esi + 0x130], ebx
        jle L_43a83c
        call dword ptr [global_5b851c_prev]
        dec dword ptr [esi + 0x130]
        jmp L_43a852
    L_43a83c:
        mov eax, dword ptr [esi + 0x128]
        cmp eax, ebx
        jle L_43a852
        dec eax
        mov dword ptr [esi + 0x128], eax
        call dword ptr [global_5b851c_prev]
    L_43a852:
        mov ecx, dword ptr [esi + 0x144]
        xor edx, edx
        cmp ecx, ebx
        jle L_43a56f
        lea edi, dword ptr [esi + 0x148]
    L_43a868:
        cmp dword ptr [edi], ebp
        jnz L_43a898
        cmp edx, ecx
        mov eax, edx
        jge L_43a892
        mov ecx, edi
    L_43a874:
        inc eax
        cmp eax, 0x28
        jge L_43a885
        mov ebp, dword ptr [ecx + 0x4]
        mov dword ptr [ecx], ebp
        mov ebp, dword ptr [esp + 0x34]
        jmp L_43a887
    L_43a885:
        mov dword ptr [ecx], ebx
    L_43a887:
        add ecx, 0x4
        cmp eax, dword ptr [esi + 0x144]
        jl L_43a874
    L_43a892:
        dec dword ptr [esi + 0x144]
    L_43a898:
        mov ecx, dword ptr [esi + 0x144]
        inc edx
        add edi, 0x4
        cmp edx, ecx
        jl L_43a868
        jmp L_43a56f
    L_43a8ab:
        lea edi, dword ptr [esi + 0xe0]
        mov ecx, 0xf
        xor eax, eax
        rep stosd
        mov dword ptr [esi + 0x11c], eax
        jmp L_43a56f
    L_43a8c5:
        mov edx, dword ptr [esp + 0x38]
        mov dword ptr [esi + 0x11c], 0x0
        mov dword ptr [esi + ebp*4 + 0xe0], edx
        lea eax, dword ptr [esi + 0xe0]
        mov ecx, 0xf
    L_43a8e5:
        mov edx, dword ptr [eax]
        mov ebx, dword ptr [esi + 0x11c]
        add ebx, edx
        add eax, 0x4
        dec ecx
        mov dword ptr [esi + 0x11c], ebx
        jnz L_43a8e5
        jmp L_43a56f
    L_43a900:
        push 0x0
        push esi
        call dword ptr [cleanup_spawn_effects_43b540]
        add esp, 0x8
        jmp L_43a56f
    L_43a910:
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [esi + 0x74], ebp
        test eax, eax
        mov eax, dword ptr [esi + 0x18]
        jz L_43a92c
        or ah, 0x2
        mov dword ptr [esi + 0x18], eax
        jmp L_43a56f
    L_43a929:
        mov eax, dword ptr [esi + 0x18]
    L_43a92c:
        and ah, 0xfd
        mov dword ptr [esi + 0x18], eax
        jmp L_43a56f
    L_43a937:
        mov dword ptr [esi + 0x14], ebp
        jmp L_43a56f
    L_43a93f:
        cmp ebp, 0x3
        jnc L_43a56f
        push ebp
        push esi
        call dword ptr [timer_restart_slot_43b390]
        add esp, 0x8
        jmp L_43a56f
    L_43a957:
        mov eax, dword ptr [esi + 0x10]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_43a962:
        mov eax, dword ptr [esi + 0xc]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_43a96d:
        mov eax, dword ptr [esi + 0x90]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_43a97b:
        mov eax, dword ptr [esi + 0x18]
        test ebp, ebp
        jz L_43a98d
        or ah, 0x40
        mov dword ptr [esi + 0x18], eax
        jmp L_43a56f
    L_43a98d:
        and ah, 0xbf
        mov dword ptr [esi + 0x18], eax
        jmp L_43a56f
    L_43a998:
        mov eax, dword ptr [esi + 0x18]
        test ebp, ebp
        jz L_43a9aa
        or ah, 0x80
        mov dword ptr [esi + 0x18], eax
        jmp L_43a56f
    L_43a9aa:
        and ah, 0x7f
        mov dword ptr [esi + 0x18], eax
        jmp L_43a56f
    L_43a9b5:
        mov eax, dword ptr [esi + 0x18]
        and eax, 0x80000
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_43a9c5:
        mov eax, dword ptr [esi + 0xc8]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_43a9d3:
        mov eax, dword ptr [esi + 0x18]
        test ebp, ebp
        jz L_43a9e7
        or eax, 0x400000
        mov dword ptr [esi + 0x18], eax
        jmp L_43a56f
    L_43a9e7:
        and eax, 0xffbfffff
        mov dword ptr [esi + 0x18], eax
        jmp L_43a56f
    L_43a9f4:
        push 0x1
        push 0x1
        push 0x1
        push esi
        call dword ptr [send_32c_to_targets_43b310]
        mov esi, dword ptr [esi]
        add esp, 0x10
        and dword ptr [esi + 0x18], 0xfdffffff
        jmp L_43a56f
    L_43aa11:
        mov eax, dword ptr [esi + 0x1f8]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_43aa1f:
        mov eax, dword ptr [esi + 0x18]
        pop edi
        shr eax, 0x19
        pop esi
        pop ebp
        and eax, 0x1
        pop ebx
        add esp, 0x14
        ret
    }
}
RE_HOOK(0x439d20, entry_b5_message_439d20, "8b 4c 24 04 83 ec 14");

// Nachrichtenfunktion des Tabelleneintrags 0x8c (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. nearest_assign_type22_entries_4413d0, random_entry_dispatch_441450, cluster_collect_441540,
// sample_stop_4f4c70; Texte "Export/Pows/brain.pow", "Export/Pows/mutantholland.po"; 2 Sprungtabellen als cmp/je-Kette.
// naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x440190
__declspec(naked) int __cdecl entry_8c_message_440190(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x2c
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x3c]
        mov ebp, dword ptr [esp + 0x48]
        push edi
        mov eax, dword ptr [esi + 0x2c]
        mov ebx, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x48]
        cmp eax, 0x31c
        ja L_440df9
        cmp eax, 0x31c
        jz L_440dbc
        cmp eax, 0x213
        ja L_44057f
        jz L_440519
        dec eax
        jz L_4402bf
        dec eax
        jz L_44022b
        sub eax, 0x4
        jnz L_44103e
        cmp ebp, dword ptr [ebx + 0x1f0]
        jnz L_44103e
        test byte ptr [ebx + 0x204], 0x20
        jz L_44020f
        push ebx
        call dword ptr [nearest_assign_type22_entries_4413d0]
        mov eax, dword ptr [ebx + 0x204]
        add esp, 0x4
        and al, 0xdf
        mov dword ptr [ebx + 0x204], eax
    L_44020f:
        push ebx
        call dword ptr [random_entry_dispatch_441450]
        push ebx
        call dword ptr [cluster_collect_441540]
        add esp, 0x8
    L_44021e:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_44022b:
        mov ecx, dword ptr [ebx + 0x310]
        push ecx
        call dword ptr [sample_stop_4f4c70]
        lea edx, dword ptr [ebx + 0x184]
        push edx
        call dword ptr [list_free_all]
        lea eax, dword ptr [ebx + 0x18c]
        push eax
        call dword ptr [list_free_all]
        lea edi, dword ptr [ebx + 0x1f4]
        push edi
        call dword ptr [list_first]
        mov esi, eax
        xor ebp, ebp
        add esp, 0x10
        cmp esi, ebp
        jz L_440284
    L_440266:
        mov ecx, dword ptr [esi + 0xc]
        push ecx
        call dword ptr [tree_release_43ed30]
        push esi
        call dword ptr [list_delete]
        push edi
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0xc
        cmp esi, ebp
        jnz L_440266
    L_440284:
        mov eax, dword ptr [ebx + 0x198]
        cmp eax, ebp
        jz L_44029d
        push eax
        call dword ptr [tree_release_43ed30]
        add esp, 0x4
        mov dword ptr [ebx + 0x198], ebp
    L_44029d:
        mov eax, dword ptr [ebx + 0x1f0]
        cmp eax, ebp
        jz L_44103e
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [ebx + 0x1f0], ebp
        jmp L_44103e
    L_4402bf:
        mov dword ptr [ebx + 0x2c], ebp
        mov eax, dword ptr [ebp + 0xc4]
        mov edx, dword ptr [eax + 0x58]
        fld dword ptr [eax + 0x54]
        push edx
        push ecx
        fchs
        fstp dword ptr [esp]
        call dword ptr [fpu_atan2]
        fadd dword ptr ds:[0x55c338]
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x34], 0x0
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x1c]
        mov esi, dword ptr [esp + 0x1c]
        push esi
        call dword ptr [fpu_sin]
        fstp dword ptr [esp + 0x3c]
        push esi
        call dword ptr [fpu_cos]
        mov eax, dword ptr [ebx + 0x2c]
        add esp, 0x10
        fstp dword ptr [esp + 0x34]
        mov ecx, dword ptr [eax + 0xc4]
        add ecx, 0x1c
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x1c], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x20], edx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x38], 0x3f800000
        mov dword ptr [esp + 0x24], ecx
        mov ecx, dword ptr [eax + 0x1c]
        cmp ecx, 0xd
        jnz L_440367
        fld dword ptr [eax + 0xa4]
        fmul dword ptr ds:[0x55c34c]
        push ecx
        lea edx, dword ptr [esp + 0x14]
        fstp dword ptr [esp]
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x564a60
        jmp L_44038c
    L_440367:
        cmp ecx, 0xe
        jnz L_440394
        fld dword ptr [eax + 0xa4]
        fmul dword ptr ds:[0x55c34c]
        push ecx
        lea eax, dword ptr [esp + 0x14]
        fstp dword ptr [esp]
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x564a40
    L_44038c:
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
    L_440394:
        mov edx, dword ptr [esp + 0x10]
        lea ecx, dword ptr [esp + 0x1c]
        push 0x0
        push ecx
        push 0x0
        push 0x0
        push edx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        add esp, 0x18
        mov dword ptr [ebx + 0x1c], eax
        mov esi, 0x564998
        lea edi, dword ptr [ebx + 0x154]
    L_4403c0:
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [ebx + 0x1c]
        push eax
        push ecx
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [edi], eax
        add esi, 0x4
        add esp, 0x8
        add edi, 0x4
        cmp esi, 0x5649c4
        jl L_4403c0
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x4
        test eax, eax
        jz L_440407
        mov edx, dword ptr [ebx + 0x1c]
        push eax
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [ebx + 0x2c]
        add eax, 0x30
        push eax
        call dword ptr [list_push_back]
        add esp, 0x8
    L_440407:
        push ebx
        call dword ptr [events_insert_11_4411f0]
        mov eax, dword ptr [ebx + 0x1c]
        add esp, 0x4
        mov dword ptr [ebx + 0x18], 0x1
        mov ecx, dword ptr [eax + 0xc]
        push 0x0
        or ecx, 0x8000000
        push 0x0
        push 0x122
        mov dword ptr [eax + 0xc], ecx
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        lea ecx, dword ptr [ebx + 0x8]
        add eax, 0xb4
        mov edx, 0x3
    L_44044a:
        mov dword ptr [ecx], eax
        add ecx, 0x4
        add eax, 0x8
        dec edx
        jnz L_44044a
        mov esi, dword ptr [esp + 0x40]
        push esi
        push ebx
        push ebx
        call dword ptr [state_reset_433750]
        push ebx
        call dword ptr [object_init_4410d0]
        push ebx
        mov dword ptr [ebx + 0x180], 0xb
        call dword ptr [nearest_assign_type22_entries_4413d0]
        mov ecx, dword ptr [ebx + 0x204]
        push 0x1
        push 0x0
        or ecx, 0x20
        push 0x2710
        push esi
        mov dword ptr [ebx + 0x204], ecx
        call dword ptr [timer_ms_add_e0_537530]
        mov edx, dword ptr [ebx + 0x2c]
        add esp, 0x24
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [ebx + 0x1f0], eax
        push ecx
        mov dword ptr [esp + 0x18], 0x0
        mov dword ptr [esp + 0x1c], 0xbf800000
        push 0x0
        fld dword ptr [edx + 0xa4]
        fmul dword ptr ds:[0x55c584]
        mov eax, dword ptr [ebx + 0x1c]
        push 0x0
        push 0x0
        push 0x0
        push 0x3ecccccd
        push ecx
        fstp dword ptr [esp]
        push 0x1f3
        push eax
        push 0x2
        call dword ptr [entry_create_493ca0]
        mov ecx, dword ptr [ebx + 0x2c]
        mov dword ptr [ebx + 0x104], eax
        add ecx, 0x20
        mov dword ptr [ebx + 0x310], 0xffffffff
        push ecx
        push 0x299
        call dword ptr [sound_play_plain_volume_4f4c10]
        push esi
        push eax
        mov dword ptr [ebx + 0x310], eax
        call dword ptr [sound_set_entry_value_4f5410]
        add esp, 0x38
        jmp L_44103e
    L_440519:
        mov eax, dword ptr [ebx + 0x60]
        cmp eax, 0xb
        jz L_440547
        cmp eax, 0xc
        jz L_440547
        push ebx
        call dword ptr [field_198_update_441380]
        push ebx
        call dword ptr [dispatch_415_441240]
        push ebx
        call dword ptr [slots_expire_434a80]
        push ebx
        call dword ptr [entry_create_if_list_empty_441860]
        push ebx
        call dword ptr [entries_update_441b90]
        add esp, 0x14
    L_440547:
        mov edx, dword ptr [esp + 0x50]
        push esi
        push edx
        push ebx
        call dword ptr [unit_tick_433970]
        mov eax, dword ptr [ebx + 0x60]
        add esp, 0xc
        cmp eax, 0xb
        jz L_44103e
        cmp eax, 0xc
        jz L_44103e
        push ebx
        call dword ptr [send_426_to_entries_441de0]
        push ebx
        call dword ptr [dispatch_113_337_441e60]
        add esp, 0x8
        jmp L_44103e
    L_44057f:
        sub eax, 0x215
        jz L_4406ec
        sub eax, 0x6
        jnz L_44103e
        mov eax, dword ptr [ebx + 0xe4]
        test eax, eax
        jnz L_4405b0
        push ebx
        call dword ptr [field_dc_get_434d20]
        mov edi, eax
        mov eax, dword ptr [ebx + 0x54]
        add esp, 0x4
        add eax, 0x5
        jmp L_4405b8
    L_4405b0:
        mov edi, eax
        mov eax, dword ptr [ebx + 0x54]
        add eax, 0x19
    L_4405b8:
        mov dword ptr [ebx + 0x54], eax
        mov eax, dword ptr [ebx + 0x2c]
        add eax, 0xd0
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        cmp ebp, 0x1
        mov esi, eax
        jnz L_44060c
        test esi, esi
        jz L_44060c
        fld dword ptr [ebx + 0x300]
        call dword ptr [__ftol]
        mov ecx, dword ptr [ebx + 0x200]
        push 0x0
        sub ecx, eax
        push edi
        mov dword ptr [ebx + 0x200], ecx
        mov ecx, dword ptr [esi + 0xcc]
        push 0x23b
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_44103e
    L_44060c:
        mov edx, dword ptr [ebx + 0x2c]
        push esi
        add edx, 0xd0
        push edx
        call dword ptr [list_next]
        add esp, 0x8
        cmp ebp, 0x2
        jnz L_44103e
        test eax, eax
        jz L_44103e
        mov eax, dword ptr [ebx + 0x308]
        test eax, eax
        jnz L_44103e
        push edi
        call dword ptr [send_11a_49ad60]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_44103e
        fld dword ptr [ebx + 0x304]
        call dword ptr [__ftol]
        mov edi, dword ptr [ebx + 0x200]
        sub edi, eax
        mov eax, dword ptr [ebx + 0x2c]
        mov dword ptr [ebx + 0x200], edi
        lea edi, dword ptr [esi + 0x20]
        add eax, 0x20
        push edi
        push eax
        call dword ptr [vec3_distance_53c990]
        fstp dword ptr [esp + 0x4]
        add esp, 0x4
        call dword ptr [sqrt_guarded_53c9f0]
        mov ecx, dword ptr [ebx + 0x2c]
        add esp, 0x4
        fmul dword ptr ds:[0x55c580]
        fsubr dword ptr [ecx + 0x8c]
        fsub dword ptr [esi + 0x8c]
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_44103c
        fmul dword ptr ds:[0x55c308]
        mov ecx, dword ptr [ecx + 0x10]
        push ecx
        call dword ptr [__ftol]
        mov edx, dword ptr [esi + 0xcc]
        push eax
        push 0x277
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x10]
        push edi
        push 0x298
        mov dword ptr [ebx + 0x308], eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x18
        jmp L_44103e
    L_4406ec:
        mov eax, dword ptr [ebx + 0x310]
        cmp eax, -0x1
        jz L_440707
        mov ecx, dword ptr [ebx + 0x2c]
        add ecx, 0x20
        push ecx
        push eax
        call dword ptr [sound_set_entry_vec3_4f55d0]
        add esp, 0x8
    L_440707:
        push ebx
        call dword ptr [orient_and_glow_4340e0]
        mov ecx, dword ptr [ebx + 0x104]
        add esp, 0x4
        test ecx, ecx
        jz L_440734
        mov edx, dword ptr [ebx + 0x2c]
        mov eax, dword ptr [edx + 0xc4]
        test eax, eax
        jz L_440734
        add eax, 0x54
        push eax
        push ecx
        call dword ptr [cast_vector_set_4942c0]
        add esp, 0x8
    L_440734:
        mov eax, dword ptr [ebx + 0x2c]
        mov esi, dword ptr [ebx + 0x180]
        mov eax, dword ptr [eax + 0xc4]
        lea ecx, dword ptr [eax + 0x1c]
        add eax, 0x28
        push ecx
        push eax
        call dword ptr [vec3_dist_sq_53c960]
        fstp dword ptr [esp + 0x4]
        add esp, 0x4
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x44]
        add esp, 0x4
        call dword ptr [frame_rate_avg]
        fmul dword ptr [esp + 0x40]
        fst dword ptr [esp + 0x40]
        fcomp qword ptr ds:[0x55c578]
        fnstsw ax
        test ah, 0x41
        jnz L_44078b
        mov eax, dword ptr [ebx + 0x204]
        or al, 0x20
        mov dword ptr [ebx + 0x204], eax
    L_44078b:
        mov eax, dword ptr [esp + 0x40]
        mov edx, dword ptr [ebx + 0x148]
        mov dword ptr [ebx + 0x148], eax
        mov eax, dword ptr [ebx + 0x60]
        dec eax
        mov dword ptr [ebx + 0x14c], edx
        cmp eax, 0x15
        ja L_440da9
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_44109c]
        cmp ecx, 0
        je L_4407bd
        cmp ecx, 1
        je L_44088d
        cmp ecx, 2
        je L_440b31
        cmp ecx, 3
        je L_440b4c
        cmp ecx, 4
        je L_440be4
        cmp ecx, 5
        je L_440c76
        cmp ecx, 6
        je L_440d32
        cmp ecx, 7
        je L_440985
        cmp ecx, 8
        je L_440a56
        cmp ecx, 9
        je L_440da9
        int 3  // Sprungtabelle 0x441074 (10 Einträge), ecx vorher geprüft
    L_4407bd:
        fld dword ptr [esp + 0x40]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_440841
        mov eax, dword ptr [ebx + 0x180]
        xor esi, esi
        test eax, eax
        jz L_44080d
        mov edx, dword ptr [ebx + 0x154]
        mov eax, dword ptr [ebx + 0x1c]
        push esi
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [ebx + 0x154]
        mov edx, dword ptr [ebx + 0x1c]
        push 0x3f800000
        push 0x1
        push esi
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_44080d:
        fld dword ptr [esp + 0x40]
        fmul dword ptr ds:[0x55c33c]
        mov eax, dword ptr [ebx + 0x154]
        push ecx
        mov ecx, dword ptr [ebx + 0x1c]
        fstp dword ptr [esp]
        push eax
        push ecx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [ebx + 0x180], esi
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_440841:
        cmp dword ptr [ebx + 0x180], 0x6
        jz L_440d06
        mov edx, dword ptr [ebx + 0x16c]
        mov eax, dword ptr [ebx + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        mov esi, 0x6
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [ebx + 0x16c]
        mov edx, dword ptr [ebx + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
        jmp L_440d06
    L_44088d:
        fld dword ptr [esp + 0x40]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_440916
        mov eax, dword ptr [ebx + 0x180]
        mov esi, 0x8
        cmp eax, esi
        jz L_4408e2
        mov edx, dword ptr [ebx + 0x174]
        mov eax, dword ptr [ebx + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [ebx + 0x174]
        mov edx, dword ptr [ebx + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_4408e2:
        fld dword ptr [esp + 0x40]
        fmul dword ptr ds:[0x55c33c]
        mov eax, dword ptr [ebx + 0x174]
        push ecx
        mov ecx, dword ptr [ebx + 0x1c]
        fstp dword ptr [esp]
        push eax
        push ecx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [ebx + 0x180], esi
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_440916:
        mov eax, dword ptr [ebx + 0x180]
        mov esi, 0x6
        cmp eax, esi
        jz L_44095a
        mov edx, dword ptr [ebx + 0x16c]
        mov eax, dword ptr [ebx + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [ebx + 0x16c]
        mov edx, dword ptr [ebx + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
    L_44095a:
        mov eax, dword ptr [ebx + 0x16c]
        mov ecx, dword ptr [ebx + 0x1c]
        push 0x3f800000
        push eax
        push ecx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [ebx + 0x180], esi
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_440985:
        fild dword ptr [ebx + 0x200]
        fcomp dword ptr [ebx + 0x300]
        fnstsw ax
        test ah, 0x1
        jnz L_4409fb
        mov eax, dword ptr [ebx + 0x180]
        mov esi, 0xa
        cmp eax, esi
        jz L_440da9
        mov edx, dword ptr [ebx + 0x17c]
        mov eax, dword ptr [ebx + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [ebx + 0x17c]
        mov edx, dword ptr [ebx + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [ebx + 0x58]
        add esp, 0x28
        and al, 0xfb
        mov dword ptr [ebx + 0x180], esi
        mov dword ptr [ebx + 0x58], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_4409fb:
        mov eax, dword ptr [ebx + 0x180]
        mov esi, 0x6
        cmp eax, esi
        jz L_440da9
        mov eax, dword ptr [ebx + 0x16c]
        mov ecx, dword ptr [ebx + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [ebx + 0x16c]
        mov eax, dword ptr [ebx + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
        mov dword ptr [ebx + 0x180], esi
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_440a56:
        fild dword ptr [ebx + 0x200]
        fcomp dword ptr [ebx + 0x304]
        fnstsw ax
        test ah, 0x1
        jnz L_440ad6
        mov eax, dword ptr [ebx + 0x308]
        test eax, eax
        jnz L_440ad6
        mov eax, dword ptr [ebx + 0x180]
        mov esi, 0xa
        cmp eax, esi
        jz L_440da9
        mov ecx, dword ptr [ebx + 0x17c]
        mov edx, dword ptr [ebx + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [ebx + 0x17c]
        mov ecx, dword ptr [ebx + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [ebx + 0x58]
        add esp, 0x28
        or al, 0x4
        mov dword ptr [ebx + 0x180], esi
        mov dword ptr [ebx + 0x58], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_440ad6:
        mov eax, dword ptr [ebx + 0x180]
        mov esi, 0x6
        cmp eax, esi
        jz L_440da9
        mov edx, dword ptr [ebx + 0x16c]
        mov eax, dword ptr [ebx + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [ebx + 0x16c]
        mov edx, dword ptr [ebx + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
        mov dword ptr [ebx + 0x180], esi
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_440b31:
        mov eax, dword ptr [ebx + 0x58]
        mov dword ptr [ebx + 0x180], esi
        and al, 0xfe
        mov dword ptr [ebx + 0x58], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_440b4c:
        mov eax, dword ptr [ebx + 0x180]
        mov esi, 0x7
        cmp eax, esi
        jz L_440bb9
        mov eax, dword ptr [ebx + 0x170]
        mov ecx, dword ptr [ebx + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [ebx + 0x170]
        mov eax, dword ptr [ebx + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov al, byte ptr [ebx + 0x58]
        add esp, 0x28
        test al, 0x10
        jz L_440ba5
        mov ecx, dword ptr [ebx + 0x2c]
        add ecx, 0x20
        push ecx
        push 0x297
        jmp L_440bb1
    L_440ba5:
        mov edx, dword ptr [ebx + 0x2c]
        add edx, 0x20
        push edx
        push 0x296
    L_440bb1:
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_440bb9:
        mov eax, dword ptr [ebx + 0x170]
        mov ecx, dword ptr [ebx + 0x1c]
        push 0x3f800000
        push eax
        push ecx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [ebx + 0x180], esi
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_440be4:
        mov eax, dword ptr [ebx + 0x180]
        mov esi, 0x1
        cmp eax, esi
        jz L_440c4b
        mov edx, dword ptr [ebx + 0x158]
        mov eax, dword ptr [ebx + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [ebx + 0x158]
        mov edx, dword ptr [ebx + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_440c36
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_440c36:
        mov ecx, dword ptr [ebx + 0x2c]
        add eax, 0x294
        add ecx, 0x20
        push ecx
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
    L_440c4b:
        mov edx, dword ptr [ebx + 0x158]
        mov eax, dword ptr [ebx + 0x1c]
        push 0x3f800000
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [ebx + 0x180], esi
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_440c76:
        mov eax, dword ptr [ebx + 0x180]
        cmp eax, 0x2
        jz L_440d06
        cmp eax, 0x9
        jz L_440d06
        push ebx
        call dword ptr [release_target_effects_433f10]
        push ebx
        call dword ptr [send_23b_32c_to_targets_441fe0]
        add esp, 0x8
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_440caa
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_440caa:
        sub eax, 0x0
        jz L_440cb9
        dec eax
        jnz L_440cbe
        mov esi, 0x9
        jmp L_440cbe
    L_440cb9:
        mov esi, 0x2
    L_440cbe:
        mov ecx, dword ptr [ebx + esi*4 + 0x154]
        mov edx, dword ptr [ebx + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [ebx + esi*4 + 0x154]
        mov ecx, dword ptr [ebx + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [ebx + 0x2c]
        add edx, 0x20
        push edx
        push 0x293
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
    L_440d06:
        mov eax, dword ptr [ebx + esi*4 + 0x154]
        mov ecx, dword ptr [ebx + 0x1c]
        push 0x3f800000
        push eax
        push ecx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [ebx + 0x180], esi
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_440d32:
        fld dword ptr [ebx + 0x130]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_440d7d
        mov eax, dword ptr [ebx + 0x1c]
        push 0x0
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x40
        mov dword ptr [eax + 0xc], ecx
        mov edx, dword ptr [ebx + 0x2c]
        push edx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        mov dword ptr [ebx + 0x180], esi
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_440d7d:
        fld dword ptr [ebx + 0x130]
        fmul dword ptr ds:[0x55c574]
        mov eax, dword ptr [ebx + 0x1c]
        fstp dword ptr [eax + 0x134]
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c4c4]
        fsubr dword ptr [ebx + 0x130]
        fstp dword ptr [ebx + 0x130]
    L_440da9:
        mov dword ptr [ebx + 0x180], esi
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_440dbc:
        mov ecx, dword ptr [esp + 0x4c]
        fild dword ptr [ecx]
        fcom dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x41
        jnz L_440ded
        fcomp dword ptr ds:[0x55c404]
        fnstsw ax
        test ah, 0x41
        jnz L_44021e
        mov eax, 0x2
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_440ded:
        fstp st
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_440df9:
        add eax, 0xfffffca0
        cmp eax, 0x5
        ja L_44103e
        cmp eax, 0
        je L_440f9c
        cmp eax, 1
        je L_440e0e
        cmp eax, 2
        je L_440e2a
        cmp eax, 3
        je L_440e82
        cmp eax, 4
        je L_440f91
        cmp eax, 5
        je L_440fcb
        int 3  // Sprungtabelle 0x4410b4 (6 Einträge), eax vorher geprüft
    L_440e0e:
        mov eax, dword ptr [esp + 0x50]
        test eax, eax
        jz L_440e1d
        mov dword ptr [eax + 0x1c], 0x1
    L_440e1d:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_440e2a:
        mov edx, dword ptr [esp + 0x4c]
        lea eax, dword ptr [ebx + 0x234]
        xor esi, esi
        mov ecx, eax
    L_440e38:
        cmp dword ptr [ecx], edx
        jz L_440e69
        inc esi
        add ecx, 0x4
        cmp esi, 0x19
        jc L_440e38
        xor esi, esi
    L_440e47:
        cmp dword ptr [eax], 0x0
        jz L_440e62
        inc esi
        add eax, 0x4
        cmp esi, 0x19
        jc L_440e47
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_440e62:
        mov dword ptr [ebx + esi*4 + 0x234], edx
    L_440e69:
        call dword ptr [frame_start_seconds]
        fstp dword ptr [ebx + esi*4 + 0x298]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_440e82:
        call dword ptr [send_122_49ab00]
        mov esi, dword ptr [ebx + 0x1c]
        mov edx, dword ptr [ebx + 0x2c]
        add esi, 0x18
        mov ecx, 0x8
        lea edi, dword ptr [esp + 0x1c]
        add edx, 0x30
        rep movsd
        push edx
        mov ebp, eax
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_440ed0
    L_440ead:
        mov esi, dword ptr [eax + 0x8]
        push eax
        push ebp
        call dword ptr [list_move_back_14_497300]
        push esi
        call dword ptr [spw_object_free_53f970]
        mov eax, dword ptr [ebx + 0x2c]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x10
        test eax, eax
        jnz L_440ead
    L_440ed0:
        mov ecx, dword ptr [ebx + 0x2c]
        mov dword ptr [ebx + 0x1c], 0x0
        push ecx
        lea edx, dword ptr [esp + 0x18]
        fld dword ptr [ecx + 0xa4]
        fmul dword ptr ds:[0x55c34c]
        fstp dword ptr [esp]
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x564a20
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, dword ptr [esp + 0x24]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x1c]
        push 0x0
        push eax
        push 0x0
        push 0x0
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        add esp, 0x18
        mov dword ptr [ebx + 0x1c], eax
        mov esi, 0x564998
        lea edi, dword ptr [ebx + 0x154]
    L_440f2e:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [ebx + 0x1c]
        push edx
        push eax
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [edi], eax
        add esi, 0x4
        add esp, 0x8
        add edi, 0x4
        cmp esi, 0x5649c4
        jl L_440f2e
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x4
        test eax, eax
        jz L_440f75
        mov ecx, dword ptr [ebx + 0x1c]
        push eax
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [ebx + 0x2c]
        add edx, 0x30
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_440f75:
        push ebx
        call dword ptr [events_insert_11_4411f0]
        mov eax, dword ptr [ebx + 0x204]
        add esp, 0x4
        or al, 0x10
        mov dword ptr [ebx + 0x204], eax
        jmp L_44103e
    L_440f91:
        mov eax, dword ptr [ebx + 0x1ec]
        cmp eax, 0x14
        jl L_440fa6
    L_440f9c:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_440fa6:
        mov ecx, dword ptr [esp + 0x4c]
        mov dword ptr [ebx + eax*4 + 0x19c], ecx
        mov eax, dword ptr [ebx + 0x1ec]
        inc eax
        mov dword ptr [ebx + 0x1ec], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_440fcb:
        mov ecx, dword ptr [ebx + 0x1ec]
        xor eax, eax
        test ecx, ecx
        jle L_440f9c
        mov esi, dword ptr [esp + 0x4c]
        lea edx, dword ptr [ebx + 0x19c]
    L_440fe1:
        cmp dword ptr [edx], esi
        jz L_440ff7
        inc eax
        add edx, 0x4
        cmp eax, ecx
        jl L_440fe1
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_440ff7:
        cmp eax, ecx
        jge L_441022
        lea ecx, dword ptr [ebx + eax*4 + 0x19c]
    L_441002:
        inc eax
        cmp eax, 0x14
        jge L_44100f
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [ecx], edx
        jmp L_441015
    L_44100f:
        mov dword ptr [ecx], 0x0
    L_441015:
        mov edx, dword ptr [ebx + 0x1ec]
        add ecx, 0x4
        cmp eax, edx
        jl L_441002
    L_441022:
        mov eax, dword ptr [ebx + 0x1ec]
        dec eax
        mov dword ptr [ebx + 0x1ec], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_44103c:
        fstp st
    L_44103e:
        mov ecx, dword ptr [esp + 0x48]
        mov edx, dword ptr [esp + 0x4c]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x5c]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0x50]
        push edx
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esp + 0x50]
        push eax
        call dword ptr [bug_message_431da0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    }
}
RE_HOOK(0x440190, entry_8c_message_440190, "83 ec 2c 53 55 56");

// Nachrichtenfunktion des Tabelleneintrags 0x8d (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. unit_tick_433970, sub_402450, file_load_dispatch_wrapper_545d20, global_5b7f14_get; Texte
// "Export/Pows/ccham.pow", "stealthtowalk"; 3 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit
// cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4427b0
__declspec(naked) int __cdecl entry_8d_message_4427b0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x2c
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x40]
        push esi
        mov esi, dword ptr [eax + 0x8]
        cmp ebp, 0x215
        push edi
        ja L_4431bd
        jz L_442aec
        mov eax, ebp
        dec eax
        jz L_4427fb
        sub eax, 0x212
        jnz L_44326c
        push ecx
        mov ecx, dword ptr [esp + 0x54]
        push ecx
        push esi
        call dword ptr [unit_tick_433970]
        add esp, 0xc
        jmp L_44326c
    L_4427fb:
        mov eax, dword ptr [esp + 0x4c]
        push ecx
        mov dword ptr [esi + 0x2c], eax
        lea edx, dword ptr [esp + 0x18]
        fld dword ptr [eax + 0xa4]
        fmul dword ptr ds:[0x55c4a8]
        fstp dword ptr [esp]
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x564bdc
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x2c]
        add esp, 0x10
        rep stosd
        mov eax, dword ptr [esp + 0x50]
        push 0x0
        add eax, 0x8
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x34], 0x3f800000
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x20], ecx
        lea ecx, dword ptr [esp + 0x20]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x28], edx
        mov edx, dword ptr [esp + 0x1c]
        mov eax, dword ptr [eax + 0x8]
        push 0x0
        mov dword ptr [esp + 0x30], eax
        push 0x0
        fld dword ptr [esp + 0x34]
        fadd dword ptr ds:[0x55c58c]
        push edx
        mov dword ptr [esp + 0x4c], 0x3f800000
        fstp dword ptr [esp + 0x38]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        lea ebp, dword ptr [esi + 0x158]
        add esp, 0x18
        mov dword ptr [esi + 0x1c], eax
        mov edi, 0x564b28
        mov ebx, ebp
    L_4428b6:
        mov eax, dword ptr [edi]
        mov ecx, dword ptr [esi + 0x1c]
        push eax
        push ecx
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [ebx], eax
        add edi, 0x4
        add esp, 0x8
        add ebx, 0x4
        cmp edi, 0x564b60
        jl L_4428b6
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        xor ebx, ebx
        add esp, 0x4
        cmp eax, ebx
        jz L_4428ff
        mov edx, dword ptr [esi + 0x1c]
        push eax
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esi + 0x2c]
        add eax, 0x30
        push eax
        call dword ptr [list_push_back]
        add esp, 0x8
    L_4428ff:
        mov ecx, dword ptr [esp + 0x50]
        mov eax, dword ptr [ecx + 0x38]
        cmp eax, 0x3
        mov dword ptr [esi + 0x18], eax
        jnc L_442912
        cmp eax, ebx
        ja L_442919
    L_442912:
        mov dword ptr [esi + 0x18], 0x1
    L_442919:
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [edx + 0xc4]
        mov ecx, dword ptr [eax + 0x58]
        fld dword ptr [eax + 0x54]
        push ecx
        push ecx
        fchs
        fstp dword ptr [esp]
        call dword ptr [fpu_atan2]
        fadd dword ptr ds:[0x55c338]
        mov edx, dword ptr [esi + 0x1c]
        fmul dword ptr ds:[0x55c308]
        mov dword ptr [edx + 0x24], ebx
        mov eax, dword ptr [esi + 0x1c]
        mov dword ptr [eax + 0x28], ebx
        fstp dword ptr [esp + 0x1c]
        mov edi, dword ptr [esp + 0x1c]
        push edi
        call dword ptr [fpu_sin]
        mov ecx, dword ptr [esi + 0x1c]
        push edi
        fstp dword ptr [ecx + 0x2c]
        call dword ptr [fpu_cos]
        mov edx, dword ptr [esi + 0x1c]
        add esp, 0x10
        mov dword ptr [esp + 0x14], esi
        mov ebx, ebp
        fstp dword ptr [edx + 0x30]
        mov eax, dword ptr [esi + 0x2c]
        mov edx, dword ptr [esi + 0x1c]
        add edx, 0x18
        mov ecx, dword ptr [eax + 0xc4]
        add ecx, 0x1c
        xor edi, edi
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esi + 0x1c]
        mov dword ptr [edx + 0x34], 0x3f800000
        mov dword ptr [esi + 0x190], 0x42c80000
    L_4429ad:
        mov ecx, dword ptr [ebx]
        mov edx, dword ptr [esi + 0x1c]
        lea eax, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], edi
        push eax
        push 0x4425b0
        push ecx
        push 0x0
        push edx
        call dword ptr [event_insert_type_field_5421a0]
        add esp, 0x14
        inc edi
        add ebx, 0x4
        cmp edi, 0xe
        jc L_4429ad
        mov ecx, dword ptr [esi + 0x174]
        mov edx, dword ptr [esi + 0x1c]
        lea eax, dword ptr [esp + 0x14]
        xor ebx, ebx
        push eax
        push 0x4425b0
        push ecx
        push ebx
        mov edi, 0xf
        push ebx
        push edx
        mov dword ptr [esp + 0x30], edi
        call dword ptr [event_insert_scaled_542160]
        mov ecx, dword ptr [esi + 0x174]
        mov edx, dword ptr [esi + 0x1c]
        lea eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], edi
        push eax
        push 0x4425b0
        push ecx
        push ebx
        push 0x40a00000
        push edx
        call dword ptr [event_insert_scaled_542160]
        mov ecx, dword ptr [esi + 0x184]
        mov edx, dword ptr [esi + 0x1c]
        lea eax, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x48], edi
        push eax
        push 0x4425b0
        push ecx
        push ebx
        push 0x41b00000
        push edx
        call dword ptr [event_insert_scaled_542160]
        add esp, 0x48
        push ebx
        push ebx
        push 0x122
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        lea ecx, dword ptr [esi + 0x8]
        add eax, 0xcc
        mov edx, 0x3
    L_442a69:
        mov dword ptr [ecx], eax
        add ecx, 0x4
        add eax, 0x8
        dec edx
        jnz L_442a69
        mov eax, dword ptr [esp + 0x40]
        push eax
        push esi
        push esi
        call dword ptr [state_reset_433750]
        mov edx, dword ptr [esi + 0x2c]
        add esp, 0xc
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esi + 0x198], 0xe
        push ecx
        mov dword ptr [esi + 0x194], ebx
        mov dword ptr [esi + 0x154], ebx
        mov dword ptr [esp + 0x18], 0x0
        mov dword ptr [esp + 0x1c], 0xbf800000
        push ebx
        fld dword ptr [edx + 0xa4]
        fmul dword ptr ds:[0x55c584]
        mov eax, dword ptr [esi + 0x1c]
        push ebx
        push ebx
        push ebx
        push 0x3ecccccd
        push ecx
        fstp dword ptr [esp]
        push 0x1f3
        push eax
        push 0x2
        call dword ptr [entry_create_493ca0]
        mov ebp, dword ptr [esp + 0x70]
        add esp, 0x28
        mov dword ptr [esi + 0x104], eax
        jmp L_44326c
    L_442aec:
        push esi
        call dword ptr [orient_and_glow_4340e0]
        mov ecx, dword ptr [esi + 0x104]
        xor ebx, ebx
        add esp, 0x4
        cmp ecx, ebx
        jz L_442b1b
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [edx + 0xc4]
        cmp eax, ebx
        jz L_442b1b
        add eax, 0x54
        push eax
        push ecx
        call dword ptr [cast_vector_set_4942c0]
        add esp, 0x8
    L_442b1b:
        mov eax, dword ptr [esi + 0x198]
        mov ecx, dword ptr [esi + 0x2c]
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [ecx + 0xc4]
        lea edx, dword ptr [eax + 0x1c]
        add eax, 0x28
        push edx
        push eax
        call dword ptr [vec3_dist_sq_53c960]
        fstp dword ptr [esp + 0x4]
        add esp, 0x4
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x18]
        call dword ptr [frame_rate_avg]
        fmul dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x18]
        mov edi, dword ptr [esp + 0x18]
        push edi
        push esi
        call dword ptr [value_190_update_443300]
        push esi
        call dword ptr [state_198_to_8_4435b0]
        add esp, 0x10
        cmp eax, 0x1
        jz L_44326c
        mov eax, dword ptr [esi + 0x148]
        mov ecx, edi
        mov dword ptr [esi + 0x14c], eax
        mov eax, dword ptr [esi + 0x60]
        dec eax
        mov dword ptr [esi + 0x148], ecx
        cmp eax, 0xb
        ja L_4431ae
        cmp eax, 0
        je L_442b9d
        cmp eax, 1
        je L_442beb
        cmp eax, 2
        je L_4431ae
        cmp eax, 3
        je L_442c33
        cmp eax, 4
        je L_4431ae
        cmp eax, 5
        je L_442f54
        cmp eax, 6
        je L_4431ae
        cmp eax, 7
        je L_442f6b
        cmp eax, 8
        je L_443009
        cmp eax, 9
        je L_443009
        cmp eax, 10
        je L_44308c
        cmp eax, 11
        je L_443151
        int 3  // Sprungtabelle 0x44329c (12 Einträge), eax vorher geprüft
    L_442b9d:
        mov eax, dword ptr [esi + 0x2c]
        lea ecx, dword ptr [esp + 0x10]
        push ecx
        push edi
        fld dword ptr [eax + 0x90]
        fmul dword ptr ds:[0x55c588]
        mov edx, dword ptr [eax + 0xc4]
        push esi
        fstp dword ptr [edx + 0x44]
        mov eax, dword ptr [esi + 0x2c]
        fld dword ptr [eax + 0xa0]
        fmul dword ptr ds:[0x55c3f4]
        mov eax, dword ptr [eax + 0xc4]
        fstp dword ptr [eax + 0x40]
        call dword ptr [spw_slot_select_speed_443630]
        mov edx, dword ptr [esp + 0x1c]
        add esp, 0xc
        mov dword ptr [esi + 0x198], edx
        jmp L_44326c
    L_442beb:
        mov eax, dword ptr [esi + 0x2c]
        fld dword ptr [eax + 0x90]
        fmul dword ptr ds:[0x55c4a0]
        mov edx, dword ptr [eax + 0xc4]
        fstp dword ptr [edx + 0x44]
        mov eax, dword ptr [esi + 0x2c]
        mov ecx, dword ptr [eax + 0xc4]
        mov edx, dword ptr [eax + 0xa0]
        lea eax, dword ptr [esp + 0x10]
        push eax
        push edi
        push esi
        mov dword ptr [ecx + 0x40], edx
        call dword ptr [spw_slot_select_speed_443630]
        mov edx, dword ptr [esp + 0x1c]
        add esp, 0xc
        mov dword ptr [esi + 0x198], edx
        jmp L_44326c
    L_442c33:
        mov eax, dword ptr [esi + 0x198]
        cmp eax, 0x6
        jz L_442c4e
        cmp eax, 0x7
        jz L_442c4e
        cmp eax, 0x8
        jz L_442c4e
        mov dword ptr [esi + 0x194], ebx
    L_442c4e:
        mov edi, dword ptr [esi + 0x154]
        mov ecx, dword ptr [esi + 0x194]
        and edi, 0xfffffffe
        sub ecx, ebx
        mov dword ptr [esi + 0x154], edi
        jz L_442dd0
        dec ecx
        jz L_442ce6
        dec ecx
        jnz L_4431ae
        cmp eax, 0x8
        jz L_442cba
        mov edx, dword ptr [esi + 0x1c]
        mov dword ptr [esp + 0x10], 0x8
        mov ecx, dword ptr [esi + 0x178]
        push ebx
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esp + 0x1c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        mov ecx, dword ptr [esi + eax*4 + 0x158]
        push ebx
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_442cba:
        mov eax, dword ptr [esp + 0x10]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f000000
        mov ecx, dword ptr [esi + eax*4 + 0x158]
        push ecx
        push edx
        call dword ptr [spw_set_slot_speed]
        mov edx, dword ptr [esp + 0x1c]
        add esp, 0xc
        mov dword ptr [esi + 0x198], edx
        jmp L_44326c
    L_442ce6:
        cmp eax, 0x7
        jz L_442d2b
        mov ecx, dword ptr [esi + 0x1c]
        mov dword ptr [esp + 0x10], 0x7
        mov eax, dword ptr [esi + 0x174]
        push ebx
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esp + 0x1c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        mov eax, dword ptr [esi + edx*4 + 0x158]
        push ebx
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_442d2b:
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x18], ebx
        mov eax, dword ptr [esi + edx*4 + 0x158]
        mov edx, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [eax + eax*8]
        mov eax, dword ptr [edx + 0x14]
        mov edx, dword ptr ds:[0x869d24]
        lea eax, dword ptr [eax + eax*2]
        shl eax, 0x5
        mov edx, dword ptr [eax + edx*1 + 0x2c]
        mov eax, 0xcccccccd
        mul dword ptr [edx + ecx*4 + 0x1c]
        mov eax, dword ptr [esi + 0x2c]
        shr edx, 0x7
        mov dword ptr [esp + 0x14], edx
        add eax, 0xd0
        fild qword ptr [esp + 0x14]
        push eax
        fmul dword ptr ds:[0x55c3d4]
        fstp dword ptr [esp + 0x18]
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebx
        jz L_442d96
        fld dword ptr [esp + 0x14]
        fmul dword ptr [eax + 0x90]
        push ecx
        fstp dword ptr [esp]
        jmp L_442d9b
    L_442d96:
        push 0x3f800000
    L_442d9b:
        mov ecx, dword ptr [esp + 0x14]
        mov eax, dword ptr [esi + 0x1c]
        mov edx, dword ptr [esi + ecx*4 + 0x158]
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        cmp edx, 0x4
        ja L_4431ae
        cmp edx, 0
        je L_442e56
        cmp edx, 1
        je L_442e79
        cmp edx, 2
        je L_442e9c
        cmp edx, 3
        je L_442ebf
        cmp edx, 4
        je L_442ee2
        int 3  // Sprungtabelle 0x4432cc (5 Einträge), edx vorher geprüft
    L_442dd0:
        cmp eax, 0x6
        jz L_4431ae
        cmp eax, 0xb
        jz L_4431ae
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_442df3
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_442df3:
        jnz L_442f05
        mov edx, dword ptr [esi + 0x1c]
        mov dword ptr [esp + 0x10], 0xb
        mov ecx, dword ptr [esi + 0x184]
        push ebx
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esp + 0x1c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        mov ecx, dword ptr [esi + eax*4 + 0x158]
        push ebx
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        cmp edx, 0x4
        ja L_4431ae
        cmp edx, 0
        je L_442e56
        cmp edx, 1
        je L_442e79
        cmp edx, 2
        je L_442e9c
        cmp edx, 3
        je L_442ebf
        cmp edx, 4
        je L_442ee2
        int 3  // Sprungtabelle 0x4432e0 (5 Einträge), edx vorher geprüft
    L_442e56:
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        push 0x275
        call dword ptr [sound_play_slot_plain_4f4870]
        mov edx, dword ptr [esp + 0x18]
        add esp, 0x8
        mov dword ptr [esi + 0x198], edx
        jmp L_44326c
    L_442e79:
        mov eax, dword ptr [esi + 0x2c]
        add eax, 0x20
        push eax
        push 0x276
        call dword ptr [sound_play_slot_plain_4f4870]
        mov edx, dword ptr [esp + 0x18]
        add esp, 0x8
        mov dword ptr [esi + 0x198], edx
        jmp L_44326c
    L_442e9c:
        mov ecx, dword ptr [esi + 0x2c]
        add ecx, 0x20
        push ecx
        push 0x270
        call dword ptr [sound_play_slot_plain_4f4870]
        mov edx, dword ptr [esp + 0x18]
        add esp, 0x8
        mov dword ptr [esi + 0x198], edx
        jmp L_44326c
    L_442ebf:
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        push 0x271
        call dword ptr [sound_play_slot_plain_4f4870]
        mov edx, dword ptr [esp + 0x18]
        add esp, 0x8
        mov dword ptr [esi + 0x198], edx
        jmp L_44326c
    L_442ee2:
        mov eax, dword ptr [esi + 0x2c]
        add eax, 0x20
        push eax
        push 0x272
        call dword ptr [sound_play_slot_plain_4f4870]
        mov edx, dword ptr [esp + 0x18]
        add esp, 0x8
        mov dword ptr [esi + 0x198], edx
        jmp L_44326c
    L_442f05:
        mov edx, dword ptr [esi + 0x1c]
        mov dword ptr [esp + 0x10], 0x6
        mov ecx, dword ptr [esi + 0x170]
        push ebx
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esp + 0x1c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        mov ecx, dword ptr [esi + eax*4 + 0x158]
        push ebx
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esp + 0x38]
        add esp, 0x28
        mov dword ptr [esi + 0x198], edx
        jmp L_44326c
    L_442f54:
        mov eax, dword ptr [esi + 0x58]
        mov edx, dword ptr [esp + 0x10]
        and al, 0xfe
        mov dword ptr [esi + 0x198], edx
        mov dword ptr [esi + 0x58], eax
        jmp L_44326c
    L_442f6b:
        test byte ptr [esi + 0x5c], 0x10
        jnz L_442fe9
        test byte ptr [esi + 0x154], 0x1
        jnz L_442fe9
        mov ecx, dword ptr [esi + 0x198]
        mov eax, 0x3
        cmp ecx, eax
        mov dword ptr [esp + 0x10], eax
        jz L_4431ae
        mov eax, dword ptr [esi + 0x164]
        push ebx
    L_442f98:
        mov ecx, dword ptr [esi + 0x1c]
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esp + 0x1c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        mov eax, dword ptr [esi + edx*4 + 0x158]
        push ebx
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        push 0x277
        call dword ptr [sound_play_slot_plain_4f4870]
        mov edx, dword ptr [esp + 0x40]
        add esp, 0x30
        mov dword ptr [esi + 0x198], edx
        jmp L_44326c
    L_442fe9:
        mov ecx, dword ptr [esi + 0x198]
        mov eax, 0xc
        cmp ecx, eax
        mov dword ptr [esp + 0x10], eax
        jz L_4431ae
        mov eax, dword ptr [esi + 0x188]
        push ebx
        jmp L_442f98
    L_443009:
        mov eax, dword ptr [esi + 0x198]
        mov edi, 0x4
        cmp eax, edi
        jz L_443060
        mov eax, dword ptr [esi + 0x168]
        mov ecx, dword ptr [esi + 0x1c]
        push ebx
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x168]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push ebx
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [esi + 0x2c]
        mov dword ptr [esp + 0x38], edi
        add ecx, 0x20
        push ecx
        push 0x278
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
    L_443060:
        mov edx, dword ptr [esp + 0x10]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        mov eax, dword ptr [esi + edx*4 + 0x158]
        push eax
        push ecx
        call dword ptr [spw_set_slot_speed]
        mov edx, dword ptr [esp + 0x1c]
        add esp, 0xc
        mov dword ptr [esi + 0x198], edx
        jmp L_44326c
    L_44308c:
        mov eax, dword ptr [esi + 0x198]
        mov edi, 0x5
        cmp eax, edi
        jz L_443125
        push esi
        call dword ptr [release_target_effects_433f10]
        mov eax, dword ptr [esi + 0x1c]
        mov dword ptr [esp + 0x14], edi
        mov edx, dword ptr [esi + 0x16c]
        push ebx
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esp + 0x20]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        mov edx, dword ptr [esi + ecx*4 + 0x158]
        push ebx
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [esp + 0x3c]
        add esp, 0x2c
        mov dword ptr [esi + 0x198], ecx
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4430fc
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4430fc:
        sub eax, ebx
        jz L_443111
        dec eax
        jnz L_443125
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        push 0x26f
        jmp L_44311d
    L_443111:
        mov eax, dword ptr [esi + 0x2c]
        add eax, 0x20
        push eax
        push 0x26e
    L_44311d:
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_443125:
        mov ecx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        mov edx, dword ptr [esi + ecx*4 + 0x158]
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        mov edx, dword ptr [esp + 0x1c]
        add esp, 0xc
        mov dword ptr [esi + 0x198], edx
        jmp L_44326c
    L_443151:
        fld dword ptr [esi + 0x130]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_443197
        mov eax, dword ptr [esi + 0x1c]
        push ebx
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x40
        mov dword ptr [eax + 0xc], ecx
        mov ecx, dword ptr [esi + 0x2c]
        push ecx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        mov edx, dword ptr [esp + 0x20]
        add esp, 0x10
        mov dword ptr [esi + 0x198], edx
        jmp L_44326c
    L_443197:
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c4c4]
        fsubr dword ptr [esi + 0x130]
        fstp dword ptr [esi + 0x130]
    L_4431ae:
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x198], edx
        jmp L_44326c
    L_4431bd:
        cmp ebp, 0x21b
        jz L_443217
        cmp ebp, 0x31c
        jnz L_44326c
        mov eax, dword ptr [esp + 0x4c]
        fild dword ptr [eax]
        fcom dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x41
        jnz L_44320b
        fcomp dword ptr ds:[0x55c404]
        fnstsw ax
        test ah, 0x41
        jnz L_4431fe
        mov eax, 0x2
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_4431fe:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_44320b:
        fstp st
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_443217:
        mov eax, dword ptr [esi + 0xe4]
        test eax, eax
        jnz L_443234
        push esi
        call dword ptr [field_dc_get_434d20]
        mov edi, eax
        mov eax, dword ptr [esi + 0x54]
        add esp, 0x4
        add eax, 0x5
        jmp L_44323c
    L_443234:
        mov edi, eax
        mov eax, dword ptr [esi + 0x54]
        add eax, 0x19
    L_44323c:
        mov ecx, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0x54], eax
        add ecx, 0xd0
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_44326c
        mov edx, dword ptr [eax + 0xcc]
        push 0x0
        push edi
        push 0x23b
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_44326c:
        mov ecx, dword ptr [esp + 0x4c]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x5c]
        mov eax, esp
        mov dword ptr [eax], ebp
        mov dword ptr [eax + 0x4], ecx
        mov ecx, dword ptr [esp + 0x4c]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x50]
        push eax
        push ecx
        call dword ptr [bug_message_431da0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    }
}
RE_HOOK(0x4427b0, entry_8d_message_4427b0, "8b 4c 24 04 83 ec 2c");

// Nachrichtenfunktion des Tabelleneintrags 0x8e (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. unit_tick_433970, sub_402450, file_load_dispatch_wrapper_545d20, global_5b7f14_get; Texte
// "Export/Pows/chariot.pow"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt
// und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x443c90
__declspec(naked) int __cdecl entry_8e_message_443c90(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x2c
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x40]
        push esi
        mov esi, dword ptr [eax + 0x8]
        cmp ebp, 0x215
        push edi
        ja L_444475
        jz L_443f67
        mov eax, ebp
        dec eax
        jz L_443cdb
        sub eax, 0x212
        jnz L_444524
        push ecx
        mov ecx, dword ptr [esp + 0x54]
        push ecx
        push esi
        call dword ptr [unit_tick_433970]
        add esp, 0xc
        jmp L_444524
    L_443cdb:
        mov eax, dword ptr [esp + 0x4c]
        push ecx
        mov dword ptr [esi + 0x2c], eax
        lea edx, dword ptr [esp + 0x18]
        fld dword ptr [eax + 0xa4]
        fmul dword ptr ds:[0x55c494]
        fstp dword ptr [esp]
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x564c10
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x2c]
        add esp, 0x10
        rep stosd
        mov eax, dword ptr [esp + 0x50]
        push 0x0
        add eax, 0x8
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x34], 0x3f800000
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x20], ecx
        lea ecx, dword ptr [esp + 0x20]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x28], edx
        mov edx, dword ptr [esp + 0x1c]
        mov eax, dword ptr [eax + 0x8]
        push 0x0
        mov dword ptr [esp + 0x30], eax
        push 0x0
        fld dword ptr [esp + 0x34]
        fadd dword ptr ds:[0x55c58c]
        push edx
        mov dword ptr [esp + 0x4c], 0x3f800000
        fstp dword ptr [esp + 0x38]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        lea ebp, dword ptr [esi + 0x154]
        add esp, 0x18
        mov dword ptr [esp + 0x10], eax
        mov edi, 0x564bf4
        mov ebx, ebp
    L_443d97:
        mov eax, dword ptr [edi]
        mov ecx, dword ptr [esp + 0x10]
        push eax
        push ecx
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [ebx], eax
        add edi, 0x4
        add esp, 0x8
        add ebx, 0x4
        cmp edi, 0x564c10
        jl L_443d97
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        xor ebx, ebx
        add esp, 0x4
        cmp eax, ebx
        jz L_443de2
        mov edx, dword ptr [esp + 0x10]
        push eax
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esi + 0x2c]
        add eax, 0x30
        push eax
        call dword ptr [list_push_back]
        add esp, 0x8
    L_443de2:
        mov ecx, dword ptr [esp + 0x50]
        mov eax, dword ptr [ecx + 0x38]
        cmp eax, 0x3
        mov dword ptr [esi + 0x18], eax
        jnc L_443df5
        cmp eax, ebx
        ja L_443dfc
    L_443df5:
        mov dword ptr [esi + 0x18], 0x1
    L_443dfc:
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [edx + 0xc4]
        mov ecx, dword ptr [eax + 0x58]
        fld dword ptr [eax + 0x54]
        push ecx
        push ecx
        fchs
        fstp dword ptr [esp]
        call dword ptr [fpu_atan2]
        fadd dword ptr ds:[0x55c338]
        mov edx, dword ptr [esp + 0x48]
        push ebx
        push ebx
        push 0x216
        push edx
        fstp dword ptr [esp + 0x2c]
        call dword ptr [input_dispatch]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c308]
        mov dword ptr [esi + 0x1c], eax
        mov dword ptr [eax + 0x24], ebx
        mov eax, dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 0x2c]
        mov edi, dword ptr [esp + 0x2c]
        mov dword ptr [eax + 0x28], ebx
        push edi
        call dword ptr [fpu_sin]
        mov ecx, dword ptr [esi + 0x1c]
        push edi
        fstp dword ptr [ecx + 0x2c]
        call dword ptr [fpu_cos]
        mov edx, dword ptr [esi + 0x1c]
        add esp, 0x20
        mov dword ptr [esp + 0x14], esi
        mov ebx, ebp
        fstp dword ptr [edx + 0x30]
        mov eax, dword ptr [esi + 0x2c]
        mov edx, dword ptr [esi + 0x1c]
        add edx, 0x18
        mov ecx, dword ptr [eax + 0xc4]
        add ecx, 0x1c
        xor edi, edi
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esi + 0x1c]
        mov dword ptr [edx + 0x34], 0x3f800000
    L_443e9f:
        mov ecx, dword ptr [ebx]
        mov edx, dword ptr [esi + 0x1c]
        lea eax, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], edi
        push eax
        push 0x443bc0
        push ecx
        push 0x0
        push edx
        call dword ptr [event_insert_type_field_5421a0]
        add esp, 0x14
        inc edi
        add ebx, 0x4
        cmp edi, 0x7
        jc L_443e9f
        push 0x0
        push 0x0
        push 0x122
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        lea ecx, dword ptr [esi + 0x8]
        add eax, 0xe4
        mov edx, 0x3
    L_443eeb:
        mov dword ptr [ecx], eax
        add ecx, 0x4
        add eax, 0x8
        dec edx
        jnz L_443eeb
        mov eax, dword ptr [esp + 0x40]
        push eax
        push esi
        push esi
        call dword ptr [state_reset_433750]
        mov edx, dword ptr [esi + 0x2c]
        add esp, 0xc
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esi + 0x170], 0x7
        push ecx
        mov dword ptr [esp + 0x18], 0x0
        mov dword ptr [esp + 0x1c], 0xbf800000
        push 0x0
        fld dword ptr [edx + 0xa4]
        fmul dword ptr ds:[0x55c584]
        mov eax, dword ptr [esp + 0x18]
        push 0x0
        push 0x0
        push 0x0
        push 0x3e19999a
        push ecx
        fstp dword ptr [esp]
        push 0x1f3
        push eax
        push 0x2
        call dword ptr [entry_create_493ca0]
        mov ebp, dword ptr [esp + 0x70]
        add esp, 0x28
        mov dword ptr [esi + 0x104], eax
        jmp L_444524
    L_443f67:
        push esi
        call dword ptr [orient_and_glow_4340e0]
        mov ecx, dword ptr [esi + 0x104]
        add esp, 0x4
        test ecx, ecx
        jz L_443f94
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [edx + 0xc4]
        test eax, eax
        jz L_443f94
        add eax, 0x54
        push eax
        push ecx
        call dword ptr [cast_vector_set_4942c0]
        add esp, 0x8
    L_443f94:
        mov eax, dword ptr [esi + 0x2c]
        mov edi, dword ptr [esi + 0x170]
        mov eax, dword ptr [eax + 0xc4]
        lea ecx, dword ptr [eax + 0x1c]
        add eax, 0x28
        push ecx
        push eax
        call dword ptr [vec3_dist_sq_53c960]
        fstp dword ptr [esp + 0x4]
        add esp, 0x4
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x14]
        add esp, 0x4
        call dword ptr [frame_rate_avg]
        fmul dword ptr [esp + 0x10]
        mov edx, dword ptr [esi + 0x148]
        mov dword ptr [esi + 0x14c], edx
        fstp dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x148], eax
        mov eax, dword ptr [esi + 0x60]
        dec eax
        cmp eax, 0xb
        ja L_44446a
        cmp eax, 0
        je L_443ffa
        cmp eax, 1
        je L_4440dd
        cmp eax, 2
        je L_44446a
        cmp eax, 3
        je L_44446a
        cmp eax, 4
        je L_44446a
        cmp eax, 5
        je L_4441c4
        cmp eax, 6
        je L_44446a
        cmp eax, 7
        je L_4441d7
        cmp eax, 8
        je L_444267
        cmp eax, 9
        je L_4442df
        cmp eax, 10
        je L_444374
        cmp eax, 11
        je L_4443fb
        int 3  // Sprungtabelle 0x444554 (12 Einträge), eax vorher geprüft
    L_443ffa:
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_444076
        mov eax, dword ptr [esi + 0x170]
        xor edi, edi
        test eax, eax
        jz L_44404a
        mov ecx, dword ptr [esi + 0x154]
        mov edx, dword ptr [esi + 0x1c]
        push edi
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x154]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push edi
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_44404a:
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c32c]
        mov edx, dword ptr [esi + 0x154]
        mov eax, dword ptr [esi + 0x1c]
        push ecx
        fstp dword ptr [esp]
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x170], edi
        jmp L_444524
    L_444076:
        cmp dword ptr [esi + 0x170], 0x6
        jz L_4440b9
        mov ecx, dword ptr [esi + 0x16c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        mov edi, 0x6
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x16c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
    L_4440b9:
        mov edx, dword ptr [esi + edi*4 + 0x154]
        mov eax, dword ptr [esi + 0x1c]
        push 0x40400000
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x170], edi
        jmp L_444524
    L_4440dd:
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_44415d
        mov eax, dword ptr [esi + 0x170]
        mov edi, 0x1
        cmp eax, edi
        jz L_444131
        mov ecx, dword ptr [esi + 0x158]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x158]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push edi
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_444131:
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c32c]
        mov edx, dword ptr [esi + 0x158]
        mov eax, dword ptr [esi + 0x1c]
        push ecx
        fstp dword ptr [esp]
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x170], edi
        jmp L_444524
    L_44415d:
        mov eax, dword ptr [esi + 0x170]
        mov edi, 0x6
        cmp eax, edi
        jz L_4441a1
        mov ecx, dword ptr [esi + 0x16c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x16c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
    L_4441a1:
        mov edx, dword ptr [esi + 0x16c]
        mov eax, dword ptr [esi + 0x1c]
        push 0x40400000
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x170], edi
        jmp L_444524
    L_4441c4:
        mov eax, dword ptr [esi + 0x58]
        mov dword ptr [esi + 0x170], edi
        and al, 0xfe
        mov dword ptr [esi + 0x58], eax
        jmp L_444524
    L_4441d7:
        cmp dword ptr [esi + 0x170], 0x5
        jz L_444243
        mov ecx, dword ptr [esi + 0x168]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x168]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov al, byte ptr [esi + 0x58]
        add esp, 0x28
        test al, 0x10
        mov edi, 0x5
        jz L_44422f
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        push 0x29c
        jmp L_44423b
    L_44422f:
        mov eax, dword ptr [esi + 0x2c]
        add eax, 0x20
        push eax
        push 0x29d
    L_44423b:
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_444243:
        mov ecx, dword ptr [esi + edi*4 + 0x154]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ecx
        push edx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x170], edi
        jmp L_444524
    L_444267:
        mov eax, dword ptr [esi + 0x170]
        mov edi, 0x3
        cmp eax, edi
        jz L_4442bc
        mov eax, dword ptr [esi + 0x160]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x160]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [esi + 0x2c]
        add ecx, 0x20
        push ecx
        push 0x29b
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
    L_4442bc:
        mov edx, dword ptr [esi + 0x160]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x170], edi
        jmp L_444524
    L_4442df:
        mov eax, dword ptr [esi + 0x170]
        mov edi, 0x2
        cmp eax, edi
        jz L_444329
        mov ecx, dword ptr [esi + 0x15c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x15c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        push esi
        call dword ptr [node_init_434540]
        add esp, 0x2c
    L_444329:
        mov eax, dword ptr [esi + 0x58]
        test ah, 0x40
        jz L_444351
        mov edx, dword ptr [esi + 0x15c]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x170], edi
        jmp L_444524
    L_444351:
        mov ecx, dword ptr [esi + 0x15c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ecx
        push edx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x170], edi
        jmp L_444524
    L_444374:
        mov eax, dword ptr [esi + 0x170]
        mov ebx, 0x4
        cmp eax, ebx
        jz L_4443d7
        push esi
        call dword ptr [release_target_effects_433f10]
        mov eax, dword ptr [esi + 0x164]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        mov edi, ebx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x164]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0x170], ebx
        add ecx, 0x20
        push ecx
        push 0x29a
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x34
    L_4443d7:
        mov edx, dword ptr [esi + edi*4 + 0x154]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x170], edi
        jmp L_444524
    L_4443fb:
        fld dword ptr [esi + 0x130]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_44443e
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x40
        mov dword ptr [eax + 0xc], ecx
        mov ecx, dword ptr [esi + 0x2c]
        push ecx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        mov dword ptr [esi + 0x170], edi
        jmp L_444524
    L_44443e:
        fld dword ptr [esi + 0x130]
        fmul dword ptr ds:[0x55c574]
        mov edx, dword ptr [esi + 0x1c]
        fstp dword ptr [edx + 0x134]
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c4c4]
        fsubr dword ptr [esi + 0x130]
        fstp dword ptr [esi + 0x130]
    L_44446a:
        mov dword ptr [esi + 0x170], edi
        jmp L_444524
    L_444475:
        cmp ebp, 0x21b
        jz L_4444cf
        cmp ebp, 0x31c
        jnz L_444524
        mov eax, dword ptr [esp + 0x4c]
        fild dword ptr [eax]
        fcom dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x41
        jnz L_4444c3
        fcomp dword ptr ds:[0x55c404]
        fnstsw ax
        test ah, 0x41
        jnz L_4444b6
        mov eax, 0x2
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_4444b6:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_4444c3:
        fstp st
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_4444cf:
        mov eax, dword ptr [esi + 0xe4]
        test eax, eax
        jnz L_4444ec
        push esi
        call dword ptr [field_dc_get_434d20]
        mov edi, eax
        mov eax, dword ptr [esi + 0x54]
        add esp, 0x4
        add eax, 0x5
        jmp L_4444f4
    L_4444ec:
        mov edi, eax
        mov eax, dword ptr [esi + 0x54]
        add eax, 0x19
    L_4444f4:
        mov ecx, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0x54], eax
        add ecx, 0xd0
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_444524
        mov edx, dword ptr [eax + 0xcc]
        push 0x0
        push edi
        push 0x23b
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_444524:
        mov ecx, dword ptr [esp + 0x4c]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x5c]
        mov eax, esp
        mov dword ptr [eax], ebp
        mov dword ptr [eax + 0x4], ecx
        mov ecx, dword ptr [esp + 0x4c]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x50]
        push eax
        push ecx
        call dword ptr [bug_message_431da0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    }
}
RE_HOOK(0x443c90, entry_8e_message_443c90, "8b 4c 24 04 83 ec 2c");

// Nachrichtenfunktion des Tabelleneintrags 0x8f (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. orient_and_glow_4340e0, cast_vector_set_4942c0, vec3_dist_sq_53c960, sqrt_guarded_53c9f0;
// Texte "Export/Pows/cchem.pow", "spray"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl
// übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x444bf0
__declspec(naked) int __cdecl entry_8f_message_444bf0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x64
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        mov ebx, dword ptr [esp + 0x74]
        push ebp
        push esi
        mov esi, dword ptr [eax + 0x8]
        cmp ebx, 0x21b
        push edi
        ja L_4456b9
        jz L_445617
        mov eax, ebx
        dec eax
        jz L_445346
        sub eax, 0x212
        jz L_445308
        mov ebp, 0x2
        sub eax, ebp
        jnz L_445774
        push esi
        call dword ptr [orient_and_glow_4340e0]
        mov ecx, dword ptr [esi + 0x104]
        add esp, 0x4
        test ecx, ecx
        jz L_444c65
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [edx + 0xc4]
        test eax, eax
        jz L_444c65
        add eax, 0x54
        push eax
        push ecx
        call dword ptr [cast_vector_set_4942c0]
        add esp, 0x8
    L_444c65:
        mov eax, dword ptr [esi + 0x2c]
        mov edi, dword ptr [esi + 0x188]
        mov eax, dword ptr [eax + 0xc4]
        lea ecx, dword ptr [eax + 0x1c]
        add eax, 0x28
        push ecx
        push eax
        call dword ptr [vec3_dist_sq_53c960]
        fstp dword ptr [esp + 0x4]
        add esp, 0x4
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x14]
        add esp, 0x4
        call dword ptr [frame_rate_avg]
        fmul dword ptr [esp + 0x10]
        mov eax, dword ptr [esi + 0x188]
        mov ebx, 0x1
        cmp eax, 0xc
        fstp dword ptr [esp + 0x10]
        jz L_444cc8
        cmp eax, 0xb
        jz L_444cc8
        cmp dword ptr [esi + 0x18c], ebx
        jnz L_444cc8
        mov dword ptr [esi + 0x18c], 0x0
    L_444cc8:
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [esi + 0x148]
        mov dword ptr [esi + 0x148], ecx
        mov ecx, dword ptr [esi + 0x60]
        dec ecx
        mov dword ptr [esi + 0x14c], edx
        cmp ecx, 0x13
        ja L_4452f6
        xor edx, edx
        mov dl, byte ptr [ecx + re_sw_445828]
        cmp edx, 0
        je L_444cfa
        cmp edx, 1
        je L_444deb
        cmp edx, 2
        je L_444f3d
        cmp edx, 3
        je L_444ed9
        cmp edx, 4
        je L_444f8c
        cmp edx, 5
        je L_444fa6
        cmp edx, 6
        je L_44505a
        cmp edx, 7
        je L_4450d1
        cmp edx, 8
        je L_445162
        cmp edx, 9
        je L_445221
        cmp edx, 10
        je L_4452a9
        cmp edx, 11
        je L_4452f6
        int 3  // Sprungtabelle 0x4457f8 (12 Einträge), edx vorher geprüft
    L_444cfa:
        mov eax, dword ptr [esi + 0x2c]
        fld dword ptr [eax + 0x90]
        fmul dword ptr ds:[0x55c588]
        mov eax, dword ptr [eax + 0xc4]
        fstp dword ptr [eax + 0x44]
        mov eax, dword ptr [esi + 0x2c]
        fld dword ptr [eax + 0xa0]
        fmul dword ptr ds:[0x55c3f4]
        mov ecx, dword ptr [eax + 0xc4]
        fstp dword ptr [ecx + 0x40]
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_444d97
        mov eax, dword ptr [esi + 0x188]
        xor edi, edi
        test eax, eax
        jz L_444d79
        mov edx, dword ptr [esi + 0x154]
        mov eax, dword ptr [esi + 0x1c]
        push edi
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x154]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebx
        push edi
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_444d79:
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c5a0]
        mov eax, dword ptr [esi + 0x154]
        push ecx
        mov ecx, dword ptr [esi + 0x1c]
        fstp dword ptr [esp]
        push eax
        push ecx
        jmp L_4452ee
    L_444d97:
        cmp dword ptr [esi + 0x188], ebp
        jz L_444dd5
        mov edx, dword ptr [esi + 0x15c]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebx
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        mov edi, ebp
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [esi + 0x15c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
    L_444dd5:
        mov eax, dword ptr [esi + edi*4 + 0x154]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push eax
        push ecx
        jmp L_4452ee
    L_444deb:
        mov eax, dword ptr [esi + 0x2c]
        fld dword ptr [eax + 0x90]
        fmul dword ptr ds:[0x55c4a0]
        mov edx, dword ptr [eax + 0xc4]
        fstp dword ptr [edx + 0x44]
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        mov eax, dword ptr [esi + 0x2c]
        mov ecx, dword ptr [eax + 0xc4]
        mov edx, dword ptr [eax + 0xa0]
        fnstsw ax
        mov dword ptr [ecx + 0x40], edx
        test ah, 0x41
        jnz L_444e84
        mov eax, dword ptr [esi + 0x188]
        mov edi, ebx
        cmp eax, ebx
        jz L_444e66
        mov eax, dword ptr [esi + 0x158]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x158]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebx
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_444e66:
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c5a0]
        mov edx, dword ptr [esi + 0x1c]
        push ecx
        mov ecx, dword ptr [esi + 0x158]
        fstp dword ptr [esp]
        push ecx
        push edx
        jmp L_4452ee
    L_444e84:
        mov eax, dword ptr [esi + 0x188]
        mov edi, ebp
        cmp eax, ebp
        jz L_444ec4
        mov eax, dword ptr [esi + 0x15c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebx
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esi + 0x15c]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
    L_444ec4:
        mov ecx, dword ptr [esi + 0x15c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ecx
        push edx
        jmp L_4452ee
    L_444ed9:
        cmp eax, 0x8
        jz L_445210
        mov eax, dword ptr [esi + 0x174]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        mov edi, 0x8
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x174]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebx
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [esi + 0x2c]
        add ecx, 0x20
        push ecx
        push 0x281
        call dword ptr [sound_play_slot_plain_4f4870]
        mov edx, dword ptr [esi + edi*4 + 0x154]
        add esp, 0x30
        push 0x3f800000
        jmp L_4452e9
    L_444f3d:
        cmp eax, 0xc
        jz L_444f7b
        mov ecx, dword ptr [esi + 0x184]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        mov edi, 0xc
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x184]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebx
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_444f7b:
        mov edx, dword ptr [esi + edi*4 + 0x154]
        push 0x3f800000
        jmp L_4452e9
    L_444f8c:
        mov eax, dword ptr [esi + 0x58]
        mov ebx, dword ptr [esp + 0x80]
        and al, 0xfe
        mov dword ptr [esi + 0x188], edi
        mov dword ptr [esi + 0x58], eax
        jmp L_445774
    L_444fa6:
        cmp eax, 0xa
        jz L_445044
        test byte ptr [esi + 0x58], 0x10
        jz L_444ff9
        mov ecx, dword ptr [esi + 0x2c]
        add ecx, 0x20
        push ecx
        push 0x280
        call dword ptr [sound_play_slot_plain_4f4870]
        mov ebx, dword ptr [esi + 0x58]
        push 0x19
        and ebx, 0xfdffffff
        push esi
        mov dword ptr [esi + 0x58], ebx
        call dword ptr [list_delete_by_field_c_4393c0]
        mov ebx, dword ptr [esp + 0x90]
        mov dword ptr [esi + 0x188], 0xd
        add esp, 0x10
        mov dword ptr [esi + 0x188], edi
        jmp L_445774
    L_444ff9:
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        push 0x282
        call dword ptr [sound_play_slot_plain_4f4870]
        mov eax, dword ptr [esi + 0x17c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x17c]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x30
        mov edi, 0xa
    L_445044:
        mov ecx, dword ptr [esi + edi*4 + 0x154]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ecx
        push edx
        jmp L_4452ee
    L_44505a:
        cmp eax, 0x9
        jz L_445210
        mov eax, dword ptr [esi + 0x178]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x178]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edi, 0x9
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4450ab
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4450ab:
        mov ecx, dword ptr [esi + 0x2c]
        add eax, 0x283
        add ecx, 0x20
        push ecx
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        mov edx, dword ptr [esi + edi*4 + 0x154]
        add esp, 0x30
        push 0x3f800000
        jmp L_4452e9
    L_4450d1:
        mov edi, 0x7
        cmp eax, edi
        jz L_445138
        mov ecx, dword ptr [esi + 0x170]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x170]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_44511d
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_44511d:
        mov edx, dword ptr [esi + 0x2c]
        add eax, 0x283
        add edx, 0x20
        push edx
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        push esi
        call dword ptr [node_init_434540]
        add esp, 0x34
    L_445138:
        mov eax, dword ptr [esi + 0x58]
        test ah, 0x40
        jz L_445152
        mov eax, dword ptr [esi + 0x170]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        jmp L_4452ee
    L_445152:
        mov edx, dword ptr [esi + 0x170]
        push 0x3f800000
        jmp L_4452e9
    L_445162:
        cmp eax, 0x5
        jz L_445210
        cmp eax, 0x6
        jz L_445210
        cmp eax, 0x8
        jz L_445210
        push esi
        call dword ptr [release_target_effects_433f10]
        add esp, 0x4
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        sub edx, 0x0
        jz L_4451bd
        dec edx
        jz L_4451b6
        mov edx, dword ptr [esi + 0x2c]
        mov edi, 0x8
        add edx, 0x20
        push edx
        push 0x281
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        jmp L_4451c2
    L_4451b6:
        mov edi, 0x6
        jmp L_4451c2
    L_4451bd:
        mov edi, 0x5
    L_4451c2:
        mov eax, dword ptr [esi + edi*4 + 0x154]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + edi*4 + 0x154]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0x188], edi
        add ecx, 0x20
        push ecx
        push 0x279
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
    L_445210:
        mov edx, dword ptr [esi + edi*4 + 0x154]
        push 0x3f800000
        jmp L_4452e9
    L_445221:
        fld dword ptr [esi + 0x130]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_44526b
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x40
        mov dword ptr [eax + 0xc], ecx
        mov ecx, dword ptr [esi + 0x2c]
        push ecx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        mov ebx, dword ptr [esp + 0x90]
        add esp, 0x10
        mov dword ptr [esi + 0x188], edi
        jmp L_445774
    L_44526b:
        fld dword ptr [esi + 0x130]
        fmul dword ptr ds:[0x55c574]
        mov edx, dword ptr [esi + 0x1c]
        fstp dword ptr [edx + 0x134]
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c4c4]
        mov ebx, dword ptr [esp + 0x80]
        mov dword ptr [esi + 0x188], edi
        fsubr dword ptr [esi + 0x130]
        fstp dword ptr [esi + 0x130]
        jmp L_445774
    L_4452a9:
        mov edi, 0xb
        cmp eax, edi
        jz L_4452de
        mov eax, dword ptr [esi + 0x180]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebx
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x1c
        mov dword ptr [esi + 0x18c], 0x0
    L_4452de:
        mov edx, dword ptr [esi + 0x180]
        push 0x40200000
    L_4452e9:
        mov eax, dword ptr [esi + 0x1c]
        push edx
        push eax
    L_4452ee:
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
    L_4452f6:
        mov ebx, dword ptr [esp + 0x80]
        mov dword ptr [esi + 0x188], edi
        jmp L_445774
    L_445308:
        push ecx
        mov ecx, dword ptr [esp + 0x8c]
        push ecx
        push esi
        call dword ptr [unit_tick_433970]
        mov eax, dword ptr [esi + 0x18c]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_445774
        mov edx, dword ptr [esi + 0x2c]
        push 0x0
        push 0x0
        push 0x21b
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        jmp L_445771
    L_445346:
        mov eax, dword ptr [esp + 0x84]
        push ecx
        mov dword ptr [esi + 0x2c], eax
        lea ecx, dword ptr [esp + 0x18]
        fld dword ptr [eax + 0xa4]
        fmul dword ptr ds:[0x55c59c]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x564c84
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov edx, dword ptr [esp + 0x98]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x44]
        add edx, 0x8
        add esp, 0x10
        rep stosd
        mov eax, dword ptr [edx]
        push 0x0
        mov dword ptr [esp + 0x38], eax
        lea eax, dword ptr [esp + 0x38]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x40], ecx
        mov ecx, dword ptr [esp + 0x1c]
        mov edx, dword ptr [edx + 0x8]
        push 0x0
        mov dword ptr [esp + 0x48], edx
        push 0x0
        fld dword ptr [esp + 0x4c]
        fadd dword ptr ds:[0x55c58c]
        push ecx
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x3f800000
        mov dword ptr [esp + 0x60], 0x0
        mov dword ptr [esp + 0x64], 0x3f800000
        fstp dword ptr [esp + 0x50]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        lea ebp, dword ptr [esi + 0x154]
        add esp, 0x18
        mov dword ptr [esp + 0x10], eax
        mov edi, 0x564c28
        mov ebx, ebp
    L_445408:
        mov edx, dword ptr [edi]
        mov eax, dword ptr [esp + 0x10]
        push edx
        push eax
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [ebx], eax
        add edi, 0x4
        add esp, 0x8
        add ebx, 0x4
        cmp edi, 0x564c5c
        jl L_445408
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        xor ebx, ebx
        add esp, 0x4
        cmp eax, ebx
        jz L_445453
        mov ecx, dword ptr [esp + 0x10]
        push eax
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x30
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_445453:
        mov eax, dword ptr [esp + 0x88]
        mov eax, dword ptr [eax + 0x38]
        cmp eax, 0x3
        mov dword ptr [esi + 0x18], eax
        jnc L_445469
        cmp eax, ebx
        ja L_445470
    L_445469:
        mov dword ptr [esi + 0x18], 0x1
    L_445470:
        mov ecx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [ecx + 0xc4]
        mov edx, dword ptr [eax + 0x58]
        fld dword ptr [eax + 0x54]
        push edx
        push ecx
        fchs
        fstp dword ptr [esp]
        call dword ptr [fpu_atan2]
        fadd dword ptr ds:[0x55c338]
        mov eax, dword ptr [esp + 0x80]
        push ebx
        push ebx
        push 0x216
        push eax
        fstp dword ptr [esp + 0x2c]
        call dword ptr [input_dispatch]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c308]
        mov dword ptr [esi + 0x1c], eax
        mov dword ptr [eax + 0x24], ebx
        mov ecx, dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 0x2c]
        mov edi, dword ptr [esp + 0x2c]
        mov dword ptr [ecx + 0x28], ebx
        push edi
        call dword ptr [fpu_sin]
        mov edx, dword ptr [esi + 0x1c]
        push edi
        fstp dword ptr [edx + 0x2c]
        call dword ptr [fpu_cos]
        mov eax, dword ptr [esi + 0x1c]
        add esp, 0x20
        mov dword ptr [esp + 0x14], esi
        mov ebx, ebp
        fstp dword ptr [eax + 0x30]
        mov ecx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [esi + 0x1c]
        add eax, 0x18
        mov edx, dword ptr [ecx + 0xc4]
        add edx, 0x1c
        xor edi, edi
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esi + 0x1c]
        mov dword ptr [eax + 0x34], 0x3f800000
    L_445516:
        mov edx, dword ptr [ebx]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], edi
        push ecx
        push 0x444a60
        push edx
        push 0x0
        push eax
        call dword ptr [event_insert_type_field_5421a0]
        add esp, 0x14
        inc edi
        add ebx, 0x4
        cmp edi, 0xd
        jc L_445516
        mov edx, dword ptr [esi + 0x180]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], 0xe
        push ecx
        push 0x444a60
        push edx
        push 0x0
        push 0x42440000
        push eax
        call dword ptr [event_insert_scaled_542160]
        add esp, 0x18
        push 0x0
        push 0x0
        push 0x122
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        lea ecx, dword ptr [esi + 0x8]
        add eax, 0xfc
        mov edx, 0x3
    L_44558e:
        mov dword ptr [ecx], eax
        add ecx, 0x4
        add eax, 0x8
        dec edx
        jnz L_44558e
        mov ecx, dword ptr [esp + 0x78]
        push ecx
        push esi
        push esi
        call dword ptr [state_reset_433750]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0xc
        lea edx, dword ptr [esp + 0x14]
        mov dword ptr [esi + 0x188], 0xd
        push edx
        mov dword ptr [esi + 0x18c], 0x0
        mov dword ptr [esp + 0x18], 0x0
        mov dword ptr [esp + 0x1c], 0xbf800000
        fld dword ptr [eax + 0xa4]
        fmul dword ptr ds:[0x55c584]
        push 0x0
        push 0x0
        push 0x0
        push 0x0
        push 0x3e4ccccd
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x1f3
        push ecx
        push 0x2
        call dword ptr [entry_create_493ca0]
        mov ebx, dword ptr [esp + 0xa8]
        add esp, 0x28
        mov dword ptr [esi + 0x104], eax
        jmp L_445774
    L_445617:
        mov eax, dword ptr [esi + 0xe4]
        test eax, eax
        jz L_44562a
        add dword ptr [esi + 0x54], 0x19
        jmp L_445774
    L_44562a:
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0xd0
        push edx
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_445774
        mov edx, dword ptr [esi + 0x1c]
        lea eax, dword ptr [esp + 0x14]
        lea ecx, dword ptr [esp + 0x34]
        push eax
        push ecx
        push 0x563c24
        push edx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_445774
        mov eax, dword ptr [esp + 0x64]
        mov ecx, dword ptr [esp + 0x68]
        mov edx, dword ptr [esp + 0x6c]
        mov dword ptr [esp + 0x28], eax
        mov eax, dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x2c], ecx
        mov ecx, dword ptr [esp + 0x38]
        mov dword ptr [esp + 0x30], edx
        mov edx, dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x1c], eax
        mov dword ptr [esp + 0x20], ecx
        lea eax, dword ptr [esp + 0x1c]
        lea ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x24], edx
        mov edx, dword ptr [edi + 0xcc]
        push eax
        push ecx
        push 0x23c
        push edx
        call dword ptr [input_dispatch]
        jmp L_445771
    L_4456b9:
        mov eax, ebx
        sub eax, 0x31c
        jz L_4457af
        sub eax, 0x44
        jnz L_445774
        mov eax, dword ptr [esi + 0x2c]
        push 0x0
        mov ecx, dword ptr [eax + 0x14]
        lea edx, dword ptr [eax + 0x20]
        mov dword ptr [esp + 0x3c], ecx
        mov dword ptr [esp + 0x38], 0x97
        mov dword ptr [esp + 0x5c], eax
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x60], 0x1
        mov ecx, dword ptr [edx]
        mov dword ptr [esp + 0x40], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x44], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x48], edx
        mov eax, dword ptr [eax + 0xc4]
        add eax, 0x54
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x64], ecx
        lea ecx, dword ptr [esp + 0x38]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x6c], edx
        push 0x113
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x74], eax
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x2c]
        add esp, 0x10
        push 0x0
        push edx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
    L_445771:
        add esp, 0x10
    L_445774:
        mov ecx, dword ptr [esp + 0x84]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x94]
        mov eax, esp
        mov dword ptr [eax], ebx
        mov dword ptr [eax + 0x4], ecx
        mov ecx, dword ptr [esp + 0x84]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x88]
        push eax
        push ecx
        call dword ptr [bug_message_431da0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    L_4457af:
        mov edx, dword ptr [esp + 0x84]
        fild dword ptr [edx]
        fcom dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x41
        jnz L_4457ec
        fcomp dword ptr ds:[0x55c404]
        fnstsw ax
        test ah, 0x41
        jnz L_4457df
        mov eax, 0x2
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    L_4457df:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    L_4457ec:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        fstp st
        pop ebx
        add esp, 0x64
        ret
    }
}
RE_HOOK(0x444bf0, entry_8f_message_444bf0, "8b 4c 24 04 83 ec 64");

// Nachrichtenfunktion des Tabelleneintrags 0x90 (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. orient_and_glow_4340e0, cast_vector_set_4942c0, vec3_dist_sq_53c960, sqrt_guarded_53c9f0;
// Texte "Export/Pows/cconm.pow", "aggressivewalk_005649d8  ; D"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus
// dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x445dc0
__declspec(naked) int __cdecl entry_90_message_445dc0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x2c
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        mov ebx, dword ptr [esp + 0x3c]
        push ebp
        push esi
        mov esi, dword ptr [eax + 0x8]
        cmp ebx, 0x21b
        push edi
        ja L_446856
        jz L_44680c
        mov eax, ebx
        dec eax
        jz L_446524
        sub eax, 0x212
        jz L_4464e6
        sub eax, 0x2
        jnz L_44687f
        push esi
        call dword ptr [orient_and_glow_4340e0]
        mov ecx, dword ptr [esi + 0x104]
        add esp, 0x4
        test ecx, ecx
        jz L_445e31
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [edx + 0xc4]
        test eax, eax
        jz L_445e31
        add eax, 0x54
        push eax
        push ecx
        call dword ptr [cast_vector_set_4942c0]
        add esp, 0x8
    L_445e31:
        mov eax, dword ptr [esi + 0x2c]
        mov edi, dword ptr [esi + 0x178]
        mov eax, dword ptr [eax + 0xc4]
        lea ecx, dword ptr [eax + 0x1c]
        add eax, 0x28
        push ecx
        push eax
        call dword ptr [vec3_dist_sq_53c960]
        fstp dword ptr [esp + 0x4]
        add esp, 0x4
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x14]
        add esp, 0x4
        call dword ptr [frame_rate_avg]
        fmul dword ptr [esp + 0x10]
        mov eax, dword ptr [esi + 0x60]
        mov ebx, 0x4
        cmp eax, ebx
        mov ebp, 0x1
        fstp dword ptr [esp + 0x10]
        jz L_445eb8
        mov edx, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0x174], 0x0
        add edx, 0xd0
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_445ef6
        mov eax, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x1c14
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_445ef6
    L_445eb8:
        mov eax, dword ptr [esi + 0x174]
        test eax, eax
        jnz L_445ef6
        mov ecx, dword ptr [esi + 0x2c]
        add ecx, 0xd0
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_445ef0
        mov edx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x1c13
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_445ef0:
        mov dword ptr [esi + 0x174], ebp
    L_445ef6:
        mov eax, dword ptr [esi + 0x148]
        mov ecx, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x14c], eax
        mov eax, dword ptr [esi + 0x60]
        dec eax
        mov dword ptr [esi + 0x148], ecx
        cmp eax, 0xb
        ja L_4464d7
        cmp eax, 0
        je L_445f20
        cmp eax, 1
        je L_44605d
        cmp eax, 2
        je L_4464d7
        cmp eax, 3
        je L_446170
        cmp eax, 4
        je L_4464d7
        cmp eax, 5
        je L_4461da
        cmp eax, 6
        je L_4464d7
        cmp eax, 7
        je L_4461f1
        cmp eax, 8
        je L_446285
        cmp eax, 9
        je L_446313
        cmp eax, 10
        je L_4463d3
        cmp eax, 11
        je L_446464
        int 3  // Sprungtabelle 0x4468f4 (12 Einträge), eax vorher geprüft
    L_445f20:
        mov eax, dword ptr [esi + 0x2c]
        fld dword ptr [eax + 0x90]
        fmul dword ptr ds:[0x55c588]
        mov edx, dword ptr [eax + 0xc4]
        fstp dword ptr [edx + 0x44]
        mov eax, dword ptr [esi + 0x2c]
        fld dword ptr [eax + 0xa0]
        fmul dword ptr ds:[0x55c3f4]
        mov eax, dword ptr [eax + 0xc4]
        fstp dword ptr [eax + 0x40]
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_445fd1
        mov eax, dword ptr [esi + 0x178]
        mov edi, ebp
        cmp eax, ebp
        jz L_445fa1
        mov ecx, dword ptr [esi + 0x158]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x158]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebp
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_445fa1:
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c33c]
        mov edx, dword ptr [esi + 0x158]
        mov eax, dword ptr [esi + 0x1c]
        push ecx
        fstp dword ptr [esp]
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        mov ebx, dword ptr [esp + 0x54]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_44687f
    L_445fd1:
        mov eax, dword ptr [esi + 0x178]
        mov edi, 0x3
        cmp eax, edi
        jz L_446036
        mov ecx, dword ptr [esi + 0x160]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebp
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x160]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, edi
        idiv ecx
        test edx, edx
        jnz L_446036
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        push 0x28d
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_446036:
        mov eax, dword ptr [esi + 0x160]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push eax
        push ecx
        call dword ptr [spw_set_slot_speed]
        mov ebx, dword ptr [esp + 0x54]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_44687f
    L_44605d:
        mov eax, dword ptr [esi + 0x2c]
        fld dword ptr [eax + 0x90]
        fmul dword ptr ds:[0x55c4a0]
        mov edx, dword ptr [eax + 0xc4]
        fstp dword ptr [edx + 0x44]
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        mov eax, dword ptr [esi + 0x2c]
        mov ecx, dword ptr [eax + 0xc4]
        mov edx, dword ptr [eax + 0xa0]
        fnstsw ax
        mov dword ptr [ecx + 0x40], edx
        test ah, 0x41
        jnz L_446106
        mov eax, dword ptr [esi + 0x178]
        xor edi, edi
        test eax, eax
        jz L_4460d6
        mov eax, dword ptr [esi + 0x154]
        mov ecx, dword ptr [esi + 0x1c]
        push edi
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x154]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebp
        push edi
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_4460d6:
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c33c]
        mov edx, dword ptr [esi + 0x1c]
        push ecx
        mov ecx, dword ptr [esi + 0x154]
        fstp dword ptr [esp]
        push ecx
        push edx
        call dword ptr [spw_set_slot_speed]
        mov ebx, dword ptr [esp + 0x54]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_44687f
    L_446106:
        mov eax, dword ptr [esi + 0x178]
        mov edi, 0x3
        cmp eax, edi
        jz L_446149
        mov eax, dword ptr [esi + 0x160]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebp
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esi + 0x160]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
    L_446149:
        mov ecx, dword ptr [esi + 0x160]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ecx
        push edx
        call dword ptr [spw_set_slot_speed]
        mov ebx, dword ptr [esp + 0x54]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_44687f
    L_446170:
        cmp dword ptr [esi + 0x178], 0x2
        jz L_4461b2
        mov eax, dword ptr [esi + 0x15c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        mov edi, 0x2
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x15c]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebp
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_4461b2:
        mov ecx, dword ptr [esi + edi*4 + 0x154]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ecx
        push edx
        call dword ptr [spw_set_slot_speed]
        mov ebx, dword ptr [esp + 0x54]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_44687f
    L_4461da:
        mov eax, dword ptr [esi + 0x58]
        mov ebx, dword ptr [esp + 0x48]
        and al, 0xfe
        mov dword ptr [esi + 0x178], edi
        mov dword ptr [esi + 0x58], eax
        jmp L_44687f
    L_4461f1:
        mov eax, dword ptr [esi + 0x178]
        mov edi, 0x5
        cmp eax, edi
        jz L_44625e
        mov eax, dword ptr [esi + 0x168]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x168]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov al, byte ptr [esi + 0x58]
        add esp, 0x28
        test al, 0x10
        jz L_44624a
        mov ecx, dword ptr [esi + 0x2c]
        add ecx, 0x20
        push ecx
        push 0x28e
        jmp L_446256
    L_44624a:
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        push 0x28c
    L_446256:
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_44625e:
        mov eax, dword ptr [esi + 0x168]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push eax
        push ecx
        call dword ptr [spw_set_slot_speed]
        mov ebx, dword ptr [esp + 0x54]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_44687f
    L_446285:
        mov eax, dword ptr [esi + 0x178]
        mov edi, 0x7
        cmp eax, edi
        jz L_4462ec
        mov edx, dword ptr [esi + 0x170]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x170]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4462d7
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4462d7:
        mov ecx, dword ptr [esi + 0x2c]
        add eax, 0x287
        add ecx, 0x20
        push ecx
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
    L_4462ec:
        mov edx, dword ptr [esi + 0x170]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        mov ebx, dword ptr [esp + 0x54]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_44687f
    L_446313:
        mov eax, dword ptr [esi + 0x178]
        mov edi, 0x6
        cmp eax, edi
        jz L_446380
        mov ecx, dword ptr [esi + 0x16c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x16c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_446365
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_446365:
        mov edx, dword ptr [esi + 0x2c]
        add eax, 0x287
        add edx, 0x20
        push edx
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        push esi
        call dword ptr [node_init_434540]
        add esp, 0x34
    L_446380:
        mov eax, dword ptr [esi + 0x58]
        test ah, 0x40
        jz L_4463ac
        mov eax, dword ptr [esi + 0x16c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_set_slot_speed]
        mov ebx, dword ptr [esp + 0x54]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_44687f
    L_4463ac:
        mov edx, dword ptr [esi + 0x16c]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        mov ebx, dword ptr [esp + 0x54]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_44687f
    L_4463d3:
        mov eax, dword ptr [esi + 0x178]
        mov edi, ebx
        cmp eax, ebx
        jz L_44643d
        push esi
        call dword ptr [release_target_effects_433f10]
        mov ecx, dword ptr [esi + 0x164]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x164]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_446428
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_446428:
        mov edx, dword ptr [esi + 0x2c]
        add eax, 0x285
        add edx, 0x20
        push edx
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x34
    L_44643d:
        mov eax, dword ptr [esi + 0x164]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push eax
        push ecx
        call dword ptr [spw_set_slot_speed]
        mov ebx, dword ptr [esp + 0x54]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_44687f
    L_446464:
        fld dword ptr [esi + 0x130]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_4464ab
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x40
        mov dword ptr [eax + 0xc], ecx
        mov edx, dword ptr [esi + 0x2c]
        push edx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        mov ebx, dword ptr [esp + 0x58]
        add esp, 0x10
        mov dword ptr [esi + 0x178], edi
        jmp L_44687f
    L_4464ab:
        fld dword ptr [esi + 0x130]
        fmul dword ptr ds:[0x55c574]
        mov eax, dword ptr [esi + 0x1c]
        fstp dword ptr [eax + 0x134]
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c4c4]
        fsubr dword ptr [esi + 0x130]
        fstp dword ptr [esi + 0x130]
    L_4464d7:
        mov ebx, dword ptr [esp + 0x48]
        mov dword ptr [esi + 0x178], edi
        jmp L_44687f
    L_4464e6:
        push ecx
        mov ecx, dword ptr [esp + 0x54]
        push ecx
        push esi
        call dword ptr [unit_tick_433970]
        mov eax, dword ptr [esi + 0x174]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_44687f
        mov edx, dword ptr [esi + 0x2c]
        push 0x0
        push 0x0
        push 0x21b
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_44687f
    L_446524:
        mov eax, dword ptr [esp + 0x4c]
        push ecx
        mov dword ptr [esi + 0x2c], eax
        lea ecx, dword ptr [esp + 0x18]
        fld dword ptr [eax + 0xa4]
        fmul dword ptr ds:[0x55c388]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x564cbc
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov edx, dword ptr [esp + 0x60]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x2c]
        add edx, 0x8
        add esp, 0x10
        rep stosd
        mov eax, dword ptr [edx]
        push 0x0
        mov dword ptr [esp + 0x20], eax
        lea eax, dword ptr [esp + 0x20]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x28], ecx
        mov ecx, dword ptr [esp + 0x1c]
        mov edx, dword ptr [edx + 0x8]
        push 0x0
        mov dword ptr [esp + 0x30], edx
        push 0x0
        fld dword ptr [esp + 0x34]
        fadd dword ptr ds:[0x55c58c]
        push ecx
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x3f800000
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x3f800000
        fstp dword ptr [esp + 0x38]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        lea ebp, dword ptr [esi + 0x154]
        add esp, 0x18
        mov dword ptr [esp + 0x10], eax
        mov edi, 0x564c9c
        mov ebx, ebp
    L_4465e0:
        mov edx, dword ptr [edi]
        mov eax, dword ptr [esp + 0x10]
        push edx
        push eax
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [ebx], eax
        add edi, 0x4
        add esp, 0x8
        add ebx, 0x4
        cmp edi, 0x564cbc
        jl L_4465e0
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        xor ebx, ebx
        add esp, 0x4
        cmp eax, ebx
        jz L_44662b
        mov ecx, dword ptr [esp + 0x10]
        push eax
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x30
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_44662b:
        mov eax, dword ptr [esp + 0x50]
        mov eax, dword ptr [eax + 0x38]
        cmp eax, 0x3
        mov dword ptr [esi + 0x18], eax
        jnc L_44663e
        cmp eax, ebx
        ja L_446645
    L_44663e:
        mov dword ptr [esi + 0x18], 0x1
    L_446645:
        mov ecx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [ecx + 0xc4]
        mov edx, dword ptr [eax + 0x58]
        fld dword ptr [eax + 0x54]
        push edx
        push ecx
        fchs
        fstp dword ptr [esp]
        call dword ptr [fpu_atan2]
        fadd dword ptr ds:[0x55c338]
        mov eax, dword ptr [esp + 0x48]
        push ebx
        push ebx
        push 0x216
        push eax
        fstp dword ptr [esp + 0x2c]
        call dword ptr [input_dispatch]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c308]
        mov dword ptr [esi + 0x1c], eax
        mov dword ptr [eax + 0x24], ebx
        mov ecx, dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 0x2c]
        mov edi, dword ptr [esp + 0x2c]
        mov dword ptr [ecx + 0x28], ebx
        push edi
        call dword ptr [fpu_sin]
        mov edx, dword ptr [esi + 0x1c]
        push edi
        fstp dword ptr [edx + 0x2c]
        call dword ptr [fpu_cos]
        mov eax, dword ptr [esi + 0x1c]
        add esp, 0x20
        mov dword ptr [esp + 0x14], esi
        mov ebx, ebp
        fstp dword ptr [eax + 0x30]
        mov ecx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [esi + 0x1c]
        add eax, 0x18
        mov edx, dword ptr [ecx + 0xc4]
        add edx, 0x1c
        xor edi, edi
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esi + 0x1c]
        mov dword ptr [eax + 0x34], 0x3f800000
    L_4466e8:
        mov edx, dword ptr [ebx]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], edi
        push ecx
        push 0x445cd0
        push edx
        push 0x0
        push eax
        call dword ptr [event_insert_type_field_5421a0]
        add esp, 0x14
        inc edi
        add ebx, 0x4
        cmp edi, 0x8
        jc L_4466e8
        mov edx, dword ptr [esi + 0x15c]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], 0x9
        push ecx
        push 0x445cd0
        push edx
        push 0x0
        push 0x41980000
        push eax
        call dword ptr [event_insert_scaled_542160]
        mov edx, dword ptr [esi + 0x15c]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], 0xa
        push ecx
        push 0x445cd0
        push edx
        push 0x0
        push 0x42040000
        push eax
        call dword ptr [event_insert_scaled_542160]
        add esp, 0x30
        push 0x0
        push 0x0
        push 0x122
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        lea ecx, dword ptr [esi + 0x8]
        add eax, 0x114
        mov edx, 0x3
    L_446789:
        mov dword ptr [ecx], eax
        add ecx, 0x4
        add eax, 0x8
        dec edx
        jnz L_446789
        mov ecx, dword ptr [esp + 0x40]
        push ecx
        push esi
        push esi
        call dword ptr [state_reset_433750]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0xc
        lea edx, dword ptr [esp + 0x14]
        mov dword ptr [esi + 0x178], 0x8
        push edx
        mov dword ptr [esp + 0x18], 0x0
        mov dword ptr [esp + 0x1c], 0xbf800000
        push 0x0
        fld dword ptr [eax + 0xa4]
        fmul dword ptr ds:[0x55c584]
        push 0x0
        push 0x0
        push 0x0
        push 0x3ecccccd
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x1f3
        push ecx
        push 0x2
        call dword ptr [entry_create_493ca0]
        mov ebx, dword ptr [esp + 0x70]
        add esp, 0x28
        mov dword ptr [esi + 0x104], eax
        mov dword ptr [esi + 0x17c], 0xffffffff
        jmp L_44687f
    L_44680c:
        mov eax, dword ptr [esi + 0xe4]
        test eax, eax
        jnz L_44687f
        push esi
        call dword ptr [field_dc_get_434d20]
        mov edx, dword ptr [esi + 0x2c]
        mov edi, eax
        mov eax, dword ptr [esi + 0x54]
        add edx, 0xd0
        add eax, 0x5
        push edx
        mov dword ptr [esi + 0x54], eax
        call dword ptr [list_first]
        add esp, 0x8
        test eax, eax
        jz L_44687f
        mov eax, dword ptr [eax + 0xcc]
        push 0x1
        push edi
        push 0x23b
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_44687f
    L_446856:
        mov eax, ebx
        sub eax, 0x31c
        jz L_4468ae
        sub eax, 0x45
        jz L_446875
        dec eax
        jnz L_44687f
        mov eax, dword ptr [esi + 0x17c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_446875:
        mov ecx, dword ptr [esp + 0x4c]
        mov dword ptr [esi + 0x17c], ecx
    L_44687f:
        mov eax, dword ptr [esp + 0x4c]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x5c]
        mov edx, esp
        mov dword ptr [edx], ebx
        mov dword ptr [edx + 0x4], eax
        mov eax, dword ptr [esp + 0x4c]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x50]
        push edx
        push eax
        call dword ptr [bug_message_431da0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_4468ae:
        mov ecx, dword ptr [esp + 0x4c]
        fild dword ptr [ecx]
        fcom dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x41
        jnz L_4468e8
        fcomp dword ptr ds:[0x55c404]
        fnstsw ax
        test ah, 0x41
        jnz L_4468db
        mov eax, 0x2
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_4468db:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_4468e8:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        fstp st
        pop ebx
        add esp, 0x2c
        ret
    }
}
RE_HOOK(0x445dc0, entry_90_message_445dc0, "8b 4c 24 04 83 ec 2c");

// Nachrichtenfunktion des Tabelleneintrags 0x91 (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. obj_fade_497250, orient_and_glow_4340e0, cast_vector_set_4942c0, vec3_dist_sq_53c960; Texte
// "Export/Pows/hopper.pow", "injureddeath"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit
// cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x446f20
__declspec(naked) int __cdecl entry_91_message_446f20(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x2c
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x40]
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x48]
        cmp eax, 0x21b
        ja L_447bae
        jz L_447adf
        dec eax
        jz L_447805
        sub eax, 0x212
        jz L_447772
        sub eax, 0x2
        jnz L_447bf6
        mov eax, dword ptr [esi + 0x58]
        mov ebp, 0x400000
        test eax, ebp
        jz L_446fc5
        mov ecx, dword ptr [esi + 0x2c]
        push 0x0
        push ecx
        call dword ptr [obj_fade_497250]
        mov eax, dword ptr [esi + 0x1c]
        lea edx, dword ptr [esi + 0x1e8]
        add eax, 0x24
        add esp, 0x8
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov ecx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [edx + 0xc]
        mov dword ptr [eax + 0xc], edx
        mov eax, dword ptr [esi + 0x2c]
        mov ecx, dword ptr [esi + 0x1c]
        add eax, 0x20
        add ecx, 0x18
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esi + 0x1c]
        mov dword ptr [ecx + 0x34], 0x3f800000
        jmp L_446fce
    L_446fc5:
        push esi
        call dword ptr [orient_and_glow_4340e0]
        add esp, 0x4
    L_446fce:
        mov eax, dword ptr [esi + 0x104]
        test eax, eax
        jz L_446ffc
        test dword ptr [esi + 0x58], ebp
        jnz L_446fec
        mov edx, dword ptr [esi + 0x2c]
        mov ecx, dword ptr [edx + 0xc4]
        add ecx, 0x54
        push ecx
        jmp L_446ff3
    L_446fec:
        lea edx, dword ptr [esi + 0x204]
        push edx
    L_446ff3:
        push eax
        call dword ptr [cast_vector_set_4942c0]
        add esp, 0x8
    L_446ffc:
        mov eax, dword ptr [esi + 0x60]
        mov ebx, 0x1
        cmp eax, ebx
        jz L_447016
        mov eax, dword ptr [esi + 0x190]
        and al, 0xf3
        mov dword ptr [esi + 0x190], eax
    L_447016:
        mov eax, dword ptr [esi + 0x2c]
        mov edi, dword ptr [esi + 0x18c]
        mov eax, dword ptr [eax + 0xc4]
        lea ecx, dword ptr [eax + 0x1c]
        add eax, 0x28
        push ecx
        push eax
        call dword ptr [vec3_dist_sq_53c960]
        fstp dword ptr [esp + 0x4]
        add esp, 0x4
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x14]
        add esp, 0x4
        call dword ptr [frame_rate_avg]
        fmul dword ptr [esp + 0x10]
        mov ecx, dword ptr [esi + 0x58]
        mov eax, ecx
        and eax, ebp
        fstp dword ptr [esp + 0x10]
        jnz L_447071
        mov edx, dword ptr [esi + 0x148]
        mov dword ptr [esi + 0x14c], edx
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x148], edx
    L_447071:
        mov edx, dword ptr [esi + 0x60]
        lea ebp, dword ptr [edx - 0x1]
        cmp ebp, 0x16
        ja L_447767
        xor edx, edx
        mov dl, byte ptr [ebp + re_sw_447c94]
        cmp edx, 0
        je L_44708f
        cmp edx, 1
        je L_447429
        cmp edx, 2
        je L_447506
        cmp edx, 3
        je L_44758f
        cmp edx, 4
        je L_4475a0
        cmp edx, 5
        je L_447646
        cmp edx, 6
        je L_4476f8
        cmp edx, 7
        je L_4474ab
        cmp edx, 8
        je L_447767
        int 3  // Sprungtabelle 0x447c70 (9 Einträge), edx vorher geprüft
    L_44708f:
        test eax, eax
        jz L_44727e
        mov eax, dword ptr [esi + 0x190]
        test al, 0x10
        jz L_4471c5
        test al, 0x8
        jz L_44711d
        mov eax, dword ptr [esi + 0x18c]
        mov edi, 0x5
        cmp eax, edi
        jz L_447767
        mov eax, dword ptr [esi + 0x168]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x168]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebx
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [esi + 0x2c]
        add ecx, 0x20
        push ecx
        push 0x2a4
        call dword ptr [sound_play_slot_plain_4f4870]
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        push 0x2a3
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x38
        mov dword ptr [esi + 0x18c], edi
        jmp L_447bf6
    L_44711d:
        test al, 0x20
        jz L_447173
        mov eax, dword ptr [esi + 0x18c]
        mov edi, 0x7
        cmp eax, edi
        jz L_447767
        mov eax, dword ptr [esi + 0x170]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x170]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebx
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        mov dword ptr [esi + 0x18c], edi
        jmp L_447bf6
    L_447173:
        mov eax, dword ptr [esi + 0x18c]
        mov edi, 0x6
        cmp eax, edi
        jz L_447767
        mov ecx, dword ptr [esi + 0x16c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x16c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebx
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        mov dword ptr [esi + 0x18c], edi
        jmp L_447bf6
    L_4471c5:
        test al, 0x4
        jz L_44722c
        mov eax, dword ptr [esi + 0x18c]
        mov edi, 0x4
        cmp eax, edi
        jz L_447767
        mov edx, dword ptr [esi + 0x164]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x164]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebx
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x2c]
        add eax, 0x20
        push eax
        push 0x2a4
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
        mov dword ptr [esi + 0x18c], edi
        jmp L_447bf6
    L_44722c:
        mov eax, dword ptr [esi + 0x18c]
        mov edi, 0x3
        cmp eax, edi
        jz L_447767
        mov ecx, dword ptr [esi + 0x160]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x160]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebx
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        mov dword ptr [esi + 0x18c], edi
        jmp L_447bf6
    L_44727e:
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_44739f
        mov edi, dword ptr [esi + 0x2c]
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [eax + 0xa0]
        mov ecx, dword ptr [edx + 0x1c]
        lea edx, dword ptr [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        fld dword ptr [eax + edx*4 + 0x44]
        fmul dword ptr ds:[0x55c34c]
        fcomp dword ptr [edi + 0x84]
        fnstsw ax
        test ah, 0x1
        jz L_447330
        mov eax, dword ptr [esi + 0x18c]
        xor edi, edi
        test eax, eax
        jz L_447304
        mov ecx, dword ptr [esi + 0x154]
        mov edx, dword ptr [esi + 0x1c]
        push edi
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x154]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebx
        push edi
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_447304:
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c320]
        mov edx, dword ptr [esi + 0x154]
        mov eax, dword ptr [esi + 0x1c]
        push ecx
        fstp dword ptr [esp]
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x18c], edi
        jmp L_447bf6
    L_447330:
        mov eax, dword ptr [esi + 0x18c]
        mov edi, 0xb
        cmp eax, edi
        jz L_447373
        mov ecx, dword ptr [esi + 0x180]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x180]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebx
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_447373:
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c320]
        mov edx, dword ptr [esi + 0x180]
        mov eax, dword ptr [esi + 0x1c]
        push ecx
        fstp dword ptr [esp]
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x18c], edi
        jmp L_447bf6
    L_44739f:
        mov eax, dword ptr [esi + 0x18c]
        mov edi, ebx
        cmp eax, ebx
        jz L_447767
        mov ecx, dword ptr [esi + 0x158]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebx
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x158]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        idiv ecx
        test edx, edx
        jnz L_447767
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_447409
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_447409:
        mov edx, dword ptr [esi + 0x2c]
        add eax, 0x29f
        add edx, 0x20
        push edx
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov dword ptr [esi + 0x18c], edi
        jmp L_447bf6
    L_447429:
        test eax, eax
        jz L_447497
        mov eax, dword ptr [esi + 0x18c]
        cmp eax, 0x6
        jz L_447767
        cmp eax, 0x5
        jz L_447767
        mov eax, dword ptr [esi + 0x168]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        mov edi, 0x5
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x168]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebx
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x190]
        add esp, 0x28
        or al, 0x8
        mov dword ptr [esi + 0x18c], edi
        mov dword ptr [esi + 0x190], eax
        jmp L_447bf6
    L_447497:
        push esi
        call dword ptr [dispatch_22b_clear_dc_434c90]
        add esp, 0x4
        mov dword ptr [esi + 0x18c], edi
        jmp L_447bf6
    L_4474ab:
        mov eax, dword ptr [esi + 0x18c]
        mov edi, 0x2
        cmp eax, edi
        jz L_447767
        mov ecx, dword ptr [esi + 0x15c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x15c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x58]
        add esp, 0x28
        or eax, ebx
        mov dword ptr [esi + 0x18c], edi
        mov dword ptr [esi + 0x58], eax
        jmp L_447bf6
    L_447506:
        mov ebp, dword ptr [esi + 0x2c]
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [eax + 0xa0]
        mov ecx, dword ptr [edx + 0x1c]
        lea edx, dword ptr [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        fld dword ptr [eax + edx*4 + 0x44]
        fmul dword ptr ds:[0x55c34c]
        fcomp dword ptr [ebp + 0x84]
        fnstsw ax
        test ah, 0x1
        jnz L_447767
        mov eax, dword ptr [esi + 0x18c]
        mov edi, 0xc
        cmp eax, edi
        jz L_447767
        mov ecx, dword ptr [esi + 0x184]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebx
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x184]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
        mov dword ptr [esi + 0x18c], edi
        jmp L_447bf6
    L_44758f:
        and ecx, 0xfffffffe
        mov dword ptr [esi + 0x18c], edi
        mov dword ptr [esi + 0x58], ecx
        jmp L_447bf6
    L_4475a0:
        test eax, eax
        jz L_44761f
        mov eax, dword ptr [esi + 0x18c]
        mov edi, 0x9
        cmp eax, edi
        jz L_447767
        mov edx, dword ptr [esi + 0x178]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebx
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [esi + 0x178]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x2c]
        add eax, 0x20
        push eax
        push 0x2a1
    L_4475f4:
        call dword ptr [sound_play_slot_plain_4f4870]
        mov eax, dword ptr [esi + 0x190]
        add esp, 0x30
        and al, 0xc4
        mov dword ptr [esi + 0x24c], 0x4
        mov dword ptr [esi + 0x190], eax
        mov dword ptr [esi + 0x18c], edi
        jmp L_447bf6
    L_44761f:
        mov ecx, dword ptr [esi + 0x2c]
        add ecx, 0x20
        push ecx
        push 0x2a1
        call dword ptr [sound_play_slot_plain_4f4870]
        mov eax, dword ptr [esi + 0x58]
        add esp, 0x8
        and al, 0xfe
        mov dword ptr [esi + 0x18c], edi
        mov dword ptr [esi + 0x58], eax
        jmp L_447bf6
    L_447646:
        test eax, eax
        jnz L_4476a3
        mov eax, dword ptr [esi + 0x18c]
        mov edi, 0xd
        cmp eax, edi
        jz L_447767
        mov edx, dword ptr [esi + 0x188]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [esi + 0x188]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        push esi
        call dword ptr [release_target_effects_433f10]
        add esp, 0x2c
        mov dword ptr [esi + 0x18c], edi
        jmp L_447bf6
    L_4476a3:
        mov eax, dword ptr [esi + 0x18c]
        mov edi, 0x9
        cmp eax, edi
        jz L_447767
        mov eax, dword ptr [esi + 0x178]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebx
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esi + 0x178]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x2c]
        add ecx, 0x20
        push ecx
        push 0x29e
        jmp L_4475f4
    L_4476f8:
        fld dword ptr [esi + 0x130]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_44773b
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x40
        mov dword ptr [eax + 0xc], ecx
        mov edx, dword ptr [esi + 0x2c]
        push edx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        mov dword ptr [esi + 0x18c], edi
        jmp L_447bf6
    L_44773b:
        fld dword ptr [esi + 0x130]
        fmul dword ptr ds:[0x55c574]
        mov eax, dword ptr [esi + 0x1c]
        fstp dword ptr [eax + 0x134]
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c4c4]
        fsubr dword ptr [esi + 0x130]
        fstp dword ptr [esi + 0x130]
    L_447767:
        mov dword ptr [esi + 0x18c], edi
        jmp L_447bf6
    L_447772:
        test dword ptr [esi + 0x58], 0x400000
        jz L_4477be
        mov ebx, dword ptr [esi + 0x2c]
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [eax + 0xa0]
        mov ecx, dword ptr [ecx + 0x1c]
        lea edx, dword ptr [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        fld dword ptr [eax + edx*4 + 0x44]
        fmul dword ptr ds:[0x55c34c]
        fcomp dword ptr [ebx + 0x84]
        fnstsw ax
        test ah, 0x1
        jnz L_4477f1
        mov edi, 0x9
        mov dword ptr [esi + 0x60], edi
        mov dword ptr [esi + 0x64], edi
        jmp L_447bf6
    L_4477be:
        call dword ptr [send_122_49ab00]
        fld dword ptr [eax + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jnz L_4477f1
        mov ecx, dword ptr [esi + 0x2c]
        push 0x0
        push 0x6
        push 0x335
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4477f1:
        mov eax, dword ptr [esp + 0x50]
        push edi
        push eax
        push esi
        call dword ptr [unit_tick_433970]
        add esp, 0xc
        jmp L_447bf6
    L_447805:
        mov eax, dword ptr [esp + 0x4c]
        push ecx
        mov dword ptr [esi + 0x2c], eax
        lea ecx, dword ptr [esp + 0x18]
        fld dword ptr [eax + 0xa4]
        fmul dword ptr ds:[0x55c398]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x564d9c
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov edx, dword ptr [esp + 0x60]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x2c]
        add edx, 0x8
        add esp, 0x10
        rep stosd
        mov eax, dword ptr [edx]
        push 0x0
        mov dword ptr [esp + 0x20], eax
        lea eax, dword ptr [esp + 0x20]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x28], ecx
        mov ecx, dword ptr [esp + 0x1c]
        mov edx, dword ptr [edx + 0x8]
        push 0x0
        push 0x0
        push ecx
        mov dword ptr [esp + 0x38], edx
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x3f800000
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x3f800000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        lea ebp, dword ptr [esi + 0x154]
        add esp, 0x18
        mov dword ptr [esp + 0x10], eax
        mov edi, 0x564cd4
        mov ebx, ebp
    L_4478b3:
        mov edx, dword ptr [edi]
        mov eax, dword ptr [esp + 0x10]
        push edx
        push eax
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [ebx], eax
        add edi, 0x4
        add esp, 0x8
        add ebx, 0x4
        cmp edi, 0x564d0c
        jl L_4478b3
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x4
        test eax, eax
        jz L_4478fc
        mov ecx, dword ptr [esp + 0x10]
        push eax
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x30
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_4478fc:
        mov eax, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0x18], 0x1
        mov eax, dword ptr [eax + 0xc4]
        mov ecx, dword ptr [eax + 0x58]
        fld dword ptr [eax + 0x54]
        push ecx
        push ecx
        fchs
        fstp dword ptr [esp]
        call dword ptr [fpu_atan2]
        fadd dword ptr ds:[0x55c338]
        mov edx, dword ptr [esp + 0x48]
        xor ebx, ebx
        push ebx
        push ebx
        push 0x216
        push edx
        fstp dword ptr [esp + 0x2c]
        call dword ptr [input_dispatch]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c308]
        mov dword ptr [esi + 0x1c], eax
        mov dword ptr [eax + 0x24], ebx
        mov eax, dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 0x2c]
        mov edi, dword ptr [esp + 0x2c]
        mov dword ptr [eax + 0x28], ebx
        push edi
        call dword ptr [fpu_sin]
        mov ecx, dword ptr [esi + 0x1c]
        push edi
        fstp dword ptr [ecx + 0x2c]
        call dword ptr [fpu_cos]
        mov edx, dword ptr [esi + 0x1c]
        add esp, 0x20
        mov dword ptr [esp + 0x14], esi
        mov ebx, ebp
        fstp dword ptr [edx + 0x30]
        mov eax, dword ptr [esi + 0x2c]
        mov edx, dword ptr [esi + 0x1c]
        add edx, 0x18
        mov ecx, dword ptr [eax + 0xc4]
        add ecx, 0x1c
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esi + 0x1c]
        mov dword ptr [edx + 0x34], 0x3f800000
        mov eax, dword ptr [esi + 0x1c]
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x8000000
        xor edi, edi
        mov dword ptr [eax + 0xc], ecx
    L_4479b7:
        mov ecx, dword ptr [ebx]
        mov edx, dword ptr [esi + 0x1c]
        lea eax, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], edi
        push eax
        push 0x446c90
        push ecx
        push 0x0
        push edx
        call dword ptr [event_insert_type_field_5421a0]
        add esp, 0x14
        inc edi
        add ebx, 0x4
        cmp edi, 0xe
        jc L_4479b7
        mov ecx, dword ptr [esi + 0x15c]
        mov edx, dword ptr [esi + 0x1c]
        lea eax, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], 0xf
        push eax
        push 0x446c90
        push ecx
        push 0x0
        push 0x421c0000
        push edx
        call dword ptr [event_insert_scaled_542160]
        mov ecx, dword ptr [esi + 0x168]
        mov edx, dword ptr [esi + 0x1c]
        lea eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], 0x10
        push eax
        push 0x446c90
        push ecx
        push 0x0
        push 0x41b80000
        push edx
        call dword ptr [event_insert_scaled_542160]
        add esp, 0x30
        push 0x0
        push 0x0
        push 0x122
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        lea ecx, dword ptr [esi + 0x8]
        add eax, 0x12c
        mov edx, 0x3
    L_447a58:
        mov dword ptr [ecx], eax
        add ecx, 0x4
        add eax, 0x8
        dec edx
        jnz L_447a58
        mov eax, dword ptr [esp + 0x40]
        push eax
        push esi
        push esi
        call dword ptr [state_reset_433750]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0xc
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esi + 0x230], eax
        push ecx
        mov dword ptr [esi + 0x18c], 0xe
        mov dword ptr [esp + 0x18], 0x0
        mov dword ptr [esp + 0x1c], 0xbf800000
        fld dword ptr [eax + 0xa4]
        fmul dword ptr ds:[0x55c584]
        push 0x42480000
        mov edx, dword ptr [esp + 0x18]
        push 0x0
        push 0x428c0000
        push 0x41700000
        push 0x3dcccccd
        push ecx
        fstp dword ptr [esp]
        push 0x703
        push edx
        push 0x2
        call dword ptr [entry_create_493ca0]
        add esp, 0x28
        mov dword ptr [esi + 0x104], eax
        jmp L_447bf6
    L_447adf:
        mov edi, dword ptr [esi + 0xe4]
        test edi, edi
        jnz L_447af4
        push esi
        call dword ptr [field_dc_get_434d20]
        add esp, 0x4
        mov edi, eax
    L_447af4:
        push edi
        call dword ptr [send_11a_49ad60]
        mov ebx, eax
        mov eax, dword ptr [esi + 0x2c]
        add eax, 0xd0
        push eax
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jz L_447bf6
        test ebx, ebx
        jz L_447bf6
        mov ebx, dword ptr [ebx + 0xcc]
        test ebx, ebx
        jz L_447bf6
        push 0x0
        push 0x0
        push 0x21d
        push ebx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_447b95
        mov ecx, dword ptr [esi + 0x84]
        mov edx, dword ptr [esi + 0x80]
        mov eax, 0xc47a0000
        push 0x0
        mov dword ptr [esi + 0x84], eax
        mov dword ptr [esi + 0x80], eax
        mov eax, dword ptr [esi + 0xcc]
        push edi
        push 0x23b
        push eax
        mov dword ptr [esp + 0x24], ecx
        mov dword ptr [esp + 0x20], edx
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esp + 0x24]
        mov edx, dword ptr [esp + 0x20]
        add esp, 0x10
        mov dword ptr [esi + 0x84], ecx
        mov dword ptr [esi + 0x80], edx
        jmp L_447bf6
    L_447b95:
        mov eax, dword ptr [esi + 0xcc]
        push 0x0
        push edi
        push 0x23b
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_447bf6
    L_447bae:
        sub eax, 0x31c
        jz L_447c29
        sub eax, 0x44
        jz L_447bce
        dec eax
        jnz L_447bf6
        mov eax, dword ptr [esi + 0x58]
        mov dword ptr [esi + 0x60], 0x9
        or al, 0x1
        mov dword ptr [esi + 0x58], eax
        jmp L_447bf6
    L_447bce:
        push esi
        call dword ptr [dispatch_22b_clear_dc_434c90]
        push 0x43d030
        push 0x1
        push esi
        call dword ptr [list_reset_set_14_439510]
        mov edx, dword ptr [esi + 0x58]
        push esi
        and edx, 0xffbfffff
        mov dword ptr [esi + 0x58], edx
        call dword ptr [vectors_copy_446b80]
        add esp, 0x14
    L_447bf6:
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
        call dword ptr [bug_message_431da0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_447c29:
        mov edx, dword ptr [esp + 0x4c]
        fild dword ptr [edx]
        fcom dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x41
        jnz L_447c63
        fcomp dword ptr ds:[0x55c404]
        fnstsw ax
        test ah, 0x41
        jnz L_447c56
        mov eax, 0x2
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_447c56:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_447c63:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        fstp st
        pop ebx
        add esp, 0x2c
        ret
    }
}
RE_HOOK(0x446f20, entry_91_message_446f20, "83 ec 2c 53 55 56");

// Nachrichtenfunktion des Tabelleneintrags 0x99 (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. unit_tick_433970, sub_402450, file_load_dispatch_wrapper_545d20, global_5b7f14_get; Texte
// "Export/Pows/clarvm.pow", "squirm_00564de8  ; s_station"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem
// Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x448230
__declspec(naked) int __cdecl entry_99_message_448230(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x2c
        push ebx
        mov ebx, dword ptr [esp + 0x3c]
        push ebp
        mov ebp, dword ptr [esp + 0x38]
        push esi
        cmp ebx, 0x215
        mov eax, dword ptr [ebp + 0x2c]
        push edi
        mov esi, dword ptr [eax + 0x8]
        ja L_448ac5
        jz L_448533
        mov eax, ebx
        dec eax
        jz L_44827b
        sub eax, 0x212
        jnz L_448b6d
        mov ecx, dword ptr [esp + 0x50]
        push ebp
        push ecx
        push esi
        call dword ptr [unit_tick_433970]
        add esp, 0xc
        jmp L_448b6d
    L_44827b:
        mov eax, dword ptr [esp + 0x4c]
        push ecx
        mov dword ptr [esi + 0x2c], eax
        lea edx, dword ptr [esp + 0x18]
        fld dword ptr [eax + 0xa4]
        fadd st, st
        fstp dword ptr [esp]
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x564df0
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x2c]
        add esp, 0x10
        rep stosd
        mov eax, dword ptr [esp + 0x50]
        push 0x0
        add eax, 0x8
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x34], 0x3f800000
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x20], ecx
        lea ecx, dword ptr [esp + 0x20]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x28], edx
        mov edx, dword ptr [esp + 0x1c]
        mov eax, dword ptr [eax + 0x8]
        push 0x0
        mov dword ptr [esp + 0x30], eax
        push 0x0
        fld dword ptr [esp + 0x34]
        fadd dword ptr ds:[0x55c58c]
        push edx
        mov dword ptr [esp + 0x4c], 0x3f800000
        fstp dword ptr [esp + 0x38]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        lea ebp, dword ptr [esi + 0x154]
        add esp, 0x18
        mov dword ptr [esp + 0x10], eax
        mov edi, 0x564db4
        mov ebx, ebp
    L_448333:
        mov eax, dword ptr [edi]
        mov ecx, dword ptr [esp + 0x10]
        push eax
        push ecx
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [ebx], eax
        add edi, 0x4
        add esp, 0x8
        add ebx, 0x4
        cmp edi, 0x564dd8
        jl L_448333
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        xor ebx, ebx
        add esp, 0x4
        cmp eax, ebx
        jz L_44837e
        mov edx, dword ptr [esp + 0x10]
        push eax
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esi + 0x2c]
        add eax, 0x30
        push eax
        call dword ptr [list_push_back]
        add esp, 0x8
    L_44837e:
        mov ecx, dword ptr [esp + 0x50]
        mov eax, dword ptr [ecx + 0x38]
        cmp eax, 0x3
        mov dword ptr [esi + 0x18], eax
        jnc L_448391
        cmp eax, ebx
        ja L_448398
    L_448391:
        mov dword ptr [esi + 0x18], 0x1
    L_448398:
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [edx + 0xc4]
        mov ecx, dword ptr [eax + 0x58]
        fld dword ptr [eax + 0x54]
        push ecx
        push ecx
        fchs
        fstp dword ptr [esp]
        call dword ptr [fpu_atan2]
        fadd dword ptr ds:[0x55c338]
        mov edx, dword ptr [esp + 0x48]
        push ebx
        push ebx
        push 0x216
        push edx
        fstp dword ptr [esp + 0x2c]
        call dword ptr [input_dispatch]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c308]
        mov dword ptr [esi + 0x1c], eax
        mov dword ptr [eax + 0x24], ebx
        mov eax, dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 0x2c]
        mov edi, dword ptr [esp + 0x2c]
        mov dword ptr [eax + 0x28], ebx
        push edi
        call dword ptr [fpu_sin]
        mov ecx, dword ptr [esi + 0x1c]
        push edi
        fstp dword ptr [ecx + 0x2c]
        call dword ptr [fpu_cos]
        mov edx, dword ptr [esi + 0x1c]
        add esp, 0x20
        mov dword ptr [esp + 0x14], esi
        mov ebx, ebp
        fstp dword ptr [edx + 0x30]
        mov eax, dword ptr [esi + 0x2c]
        mov edx, dword ptr [esi + 0x1c]
        add edx, 0x18
        mov ecx, dword ptr [eax + 0xc4]
        add ecx, 0x1c
        xor edi, edi
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esi + 0x1c]
        mov dword ptr [edx + 0x34], 0x3f800000
    L_44843b:
        mov ecx, dword ptr [ebx]
        mov edx, dword ptr [esi + 0x1c]
        lea eax, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], edi
        push eax
        push 0x448110
        push ecx
        push 0x0
        push edx
        call dword ptr [event_insert_type_field_5421a0]
        add esp, 0x14
        inc edi
        add ebx, 0x4
        cmp edi, 0x9
        jc L_44843b
        mov ecx, dword ptr [esi + 0x15c]
        mov edx, dword ptr [esi + 0x1c]
        lea eax, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], 0xa
        push eax
        push 0x448110
        push ecx
        push 0x0
        push 0x41800000
        push edx
        call dword ptr [event_insert_scaled_542160]
        add esp, 0x18
        push 0x0
        push 0x0
        push 0x122
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        lea ecx, dword ptr [esi + 0x8]
        add eax, 0x1bc
        mov edx, 0x3
    L_4484b3:
        mov dword ptr [ecx], eax
        add ecx, 0x4
        add eax, 0x8
        dec edx
        jnz L_4484b3
        mov eax, dword ptr [esp + 0x40]
        push eax
        push esi
        push esi
        call dword ptr [state_reset_433750]
        mov edx, dword ptr [esi + 0x2c]
        add esp, 0xc
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esi + 0x178], 0x9
        push ecx
        mov dword ptr [esp + 0x18], 0x0
        mov dword ptr [esp + 0x1c], 0xbf800000
        push 0x0
        fld dword ptr [edx + 0xa4]
        fmul dword ptr ds:[0x55c584]
        mov eax, dword ptr [esp + 0x18]
        push 0x0
        push 0x0
        push 0x0
        push 0x3e99999a
        push ecx
        fstp dword ptr [esp]
        push 0x1f3
        push eax
        push 0x2
        call dword ptr [entry_create_493ca0]
        mov ebx, dword ptr [esp + 0x70]
        mov ebp, dword ptr [esp + 0x68]
        add esp, 0x28
        mov dword ptr [esi + 0x104], eax
        jmp L_448b6d
    L_448533:
        push esi
        call dword ptr [orient_and_glow_4340e0]
        mov ecx, dword ptr [esi + 0x104]
        add esp, 0x4
        test ecx, ecx
        jz L_448560
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [edx + 0xc4]
        test eax, eax
        jz L_448560
        add eax, 0x54
        push eax
        push ecx
        call dword ptr [cast_vector_set_4942c0]
        add esp, 0x8
    L_448560:
        mov eax, dword ptr [esi + 0x2c]
        mov edi, dword ptr [esi + 0x178]
        mov eax, dword ptr [eax + 0xc4]
        lea ecx, dword ptr [eax + 0x1c]
        add eax, 0x28
        push ecx
        push eax
        call dword ptr [vec3_dist_sq_53c960]
        fstp dword ptr [esp + 0x4]
        add esp, 0x4
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x44]
        add esp, 0x4
        call dword ptr [frame_rate_avg]
        fmul dword ptr [esp + 0x40]
        mov edx, dword ptr [esi + 0x148]
        mov dword ptr [esi + 0x14c], edx
        fstp dword ptr [esp + 0x40]
        mov eax, dword ptr [esp + 0x40]
        mov dword ptr [esi + 0x148], eax
        mov eax, dword ptr [esi + 0x60]
        dec eax
        cmp eax, 0xb
        ja L_448aba
        cmp eax, 0
        je L_4485c6
        cmp eax, 1
        je L_448694
        cmp eax, 2
        je L_448aba
        cmp eax, 3
        je L_448720
        cmp eax, 4
        je L_448aba
        cmp eax, 5
        je L_448798
        cmp eax, 6
        je L_448aba
        cmp eax, 7
        je L_4487ab
        cmp eax, 8
        je L_44883b
        cmp eax, 9
        je L_4488b2
        cmp eax, 10
        je L_448958
        cmp eax, 11
        je L_448a4b
        int 3  // Sprungtabelle 0x448b98 (12 Einträge), eax vorher geprüft
    L_4485c6:
        fld dword ptr [esp + 0x40]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_448644
        mov eax, dword ptr [esi + 0x178]
        xor edi, edi
        test eax, eax
        jz L_448618
    L_4485e3:
        mov ecx, dword ptr [esi + 0x154]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x154]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_448618:
        fld dword ptr [esp + 0x40]
        fmul dword ptr ds:[0x55c320]
        mov edx, dword ptr [esi + 0x154]
        push ecx
        fstp dword ptr [esp]
    L_44862c:
        mov eax, dword ptr [esi + 0x1c]
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_448b6d
    L_448644:
        cmp dword ptr [esi + 0x178], 0x1
        jz L_448686
        mov ecx, dword ptr [esi + 0x158]
        mov edx, dword ptr [esi + 0x1c]
        mov edi, 0x1
        push 0x3f800000
        push edi
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x158]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
    L_448686:
        mov edx, dword ptr [esi + edi*4 + 0x154]
        push 0x3f800000
        jmp L_44862c
    L_448694:
        fld dword ptr [esp + 0x40]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4486ba
        mov eax, dword ptr [esi + 0x178]
        xor edi, edi
        test eax, eax
        jz L_448618
        jmp L_4485e3
    L_4486ba:
        mov eax, dword ptr [esi + 0x178]
        mov edi, 0x1
        cmp eax, edi
        jz L_4486fd
        mov ecx, dword ptr [esi + 0x158]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push edi
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x158]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
    L_4486fd:
        mov edx, dword ptr [esi + 0x158]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_448b6d
    L_448720:
        cmp dword ptr [esi + 0x178], 0x2
        jz L_448774
        mov ecx, dword ptr [esi + 0x15c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        mov edi, 0x2
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x15c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        push 0x26c
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
    L_448774:
        mov eax, dword ptr [esi + edi*4 + 0x154]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push eax
        push ecx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_448b6d
    L_448798:
        mov eax, dword ptr [esi + 0x58]
        mov dword ptr [esi + 0x178], edi
        and al, 0xfe
        mov dword ptr [esi + 0x58], eax
        jmp L_448b6d
    L_4487ab:
        mov eax, dword ptr [esi + 0x178]
        mov edi, 0x8
        cmp eax, edi
        jz L_448818
        mov edx, dword ptr [esi + 0x174]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x174]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov al, byte ptr [esi + 0x58]
        add esp, 0x28
        test al, 0x10
        jz L_448804
        mov eax, dword ptr [esi + 0x2c]
        add eax, 0x20
        push eax
        push 0x26b
        jmp L_448810
    L_448804:
        mov ecx, dword ptr [esi + 0x2c]
        add ecx, 0x20
        push ecx
        push 0x26a
    L_448810:
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_448818:
        mov edx, dword ptr [esi + 0x174]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_448b6d
    L_44883b:
        cmp dword ptr [esi + 0x178], 0x6
        jz L_44888f
        mov ecx, dword ptr [esi + 0x16c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x16c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esi + 0x2c]
        mov edi, 0x6
        add edx, 0x20
        push edx
        push 0x26d
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
    L_44888f:
        mov eax, dword ptr [esi + 0x16c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push eax
        push ecx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_448b6d
    L_4488b2:
        mov eax, dword ptr [esi + 0x178]
        mov edi, 0x7
        cmp eax, edi
        jz L_44890d
        mov edx, dword ptr [esi + 0x170]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x170]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x2c]
        add eax, 0x20
        push eax
        push 0x26d
        call dword ptr [sound_play_slot_plain_4f4870]
        push esi
        call dword ptr [node_init_434540]
        add esp, 0x34
    L_44890d:
        mov eax, dword ptr [esi + 0x58]
        test ah, 0x40
        jz L_448935
        mov ecx, dword ptr [esi + 0x170]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_448b6d
    L_448935:
        mov eax, dword ptr [esi + 0x170]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push eax
        push ecx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_448b6d
    L_448958:
        mov eax, dword ptr [esi + 0x2c]
        push 0x0
        mov edx, dword ptr [eax + 0xc4]
        mov eax, dword ptr [eax + 0xcc]
        add edx, 0x1c
        push edx
        push 0x24a
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x178]
        add esp, 0x10
        cmp eax, 0x3
        jz L_448a27
        cmp eax, 0x4
        jz L_448a27
        cmp eax, 0x5
        jz L_448a27
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        idiv ecx
        sub edx, 0x0
        jz L_4489c2
        dec edx
        jz L_4489bb
        dec edx
        jnz L_4489c7
        mov edi, 0x5
        jmp L_4489c7
    L_4489bb:
        mov edi, 0x4
        jmp L_4489c7
    L_4489c2:
        mov edi, 0x3
    L_4489c7:
        mov edx, dword ptr [esi + edi*4 + 0x154]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + edi*4 + 0x154]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov dword ptr [esi + 0x178], edi
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_448a12
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_448a12:
        mov ecx, dword ptr [esi + 0x2c]
        add eax, 0x263
        add ecx, 0x20
        push ecx
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
    L_448a27:
        mov edx, dword ptr [esi + edi*4 + 0x154]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_448b6d
    L_448a4b:
        fld dword ptr [esi + 0x130]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_448a8e
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        mov edx, dword ptr [eax + 0xc]
        or edx, 0x40
        mov dword ptr [eax + 0xc], edx
        mov ecx, dword ptr [esi + 0x2c]
        push ecx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        mov dword ptr [esi + 0x178], edi
        jmp L_448b6d
    L_448a8e:
        fld dword ptr [esi + 0x130]
        fmul dword ptr ds:[0x55c574]
        mov edx, dword ptr [esi + 0x1c]
        fstp dword ptr [edx + 0x134]
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c4c4]
        fsubr dword ptr [esi + 0x130]
        fstp dword ptr [esi + 0x130]
    L_448aba:
        mov dword ptr [esi + 0x178], edi
        jmp L_448b6d
    L_448ac5:
        cmp ebx, 0x21b
        jz L_448b1f
        cmp ebx, 0x31c
        jnz L_448b6d
        mov eax, dword ptr [esp + 0x4c]
        fild dword ptr [eax]
        fcom dword ptr ds:[0x55c340]
        fnstsw ax
        test ah, 0x41
        jnz L_448b13
        fcomp dword ptr ds:[0x55c4b0]
        fnstsw ax
        test ah, 0x41
        jnz L_448b06
        mov eax, 0x2
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_448b06:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_448b13:
        fstp st
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_448b1f:
        mov eax, dword ptr [esi + 0xe4]
        test eax, eax
        jnz L_448b69
        push esi
        call dword ptr [field_dc_get_434d20]
        mov ecx, dword ptr [esi + 0x54]
        mov edi, eax
        add ecx, 0x5
        mov dword ptr [esi + 0x54], ecx
        mov ecx, dword ptr [esi + 0x2c]
        add ecx, 0xd0
        push ecx
        call dword ptr [list_first]
        add esp, 0x8
        test eax, eax
        jz L_448b6d
        mov edx, dword ptr [eax + 0xcc]
        push 0x0
        push edi
        push 0x23b
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_448b6d
    L_448b69:
        add dword ptr [esi + 0x54], 0x19
    L_448b6d:
        mov ecx, dword ptr [esp + 0x4c]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x5c]
        mov eax, esp
        mov dword ptr [eax], ebx
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x50]
        push eax
        push ebp
        call dword ptr [bug_message_431da0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    }
}
RE_HOOK(0x448230, entry_99_message_448230, "83 ec 2c 53 8b 5c 24 3c");

// Nachrichtenfunktion des Tabelleneintrags 0x98 (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. sub_402450, file_load_dispatch_wrapper_545d20, global_5b7f14_get,
// dynamic_object_create_5400b0; Texte "Export/Pows/plasma.pow", "attack_00564de0  ; s_station"; 1 Sprungtabelle als
// cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x448e60
__declspec(naked) int __cdecl entry_98_message_448e60(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x5c
        push ebx
        mov ebx, dword ptr [esp + 0x6c]
        push ebp
        mov ebp, dword ptr [esp + 0x68]
        push esi
        cmp ebx, 0x21b
        mov eax, dword ptr [ebp + 0x2c]
        push edi
        mov esi, dword ptr [eax + 0x8]
        ja L_4495f6
        jz L_449567
        cmp ebx, 0x213
        ja L_449255
        jz L_44923e
        mov eax, ebx
        dec eax
        jnz L_449604
        mov eax, dword ptr [esp + 0x7c]
        push ecx
        mov dword ptr [esi + 0x2c], eax
        lea ecx, dword ptr [esp + 0x18]
        fld dword ptr [eax + 0xa4]
        fmul dword ptr ds:[0x55c33c]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x564e34
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov edx, dword ptr [esp + 0x90]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x3c]
        add edx, 0x8
        add esp, 0x10
        rep stosd
        mov eax, dword ptr [edx]
        push 0x0
        mov dword ptr [esp + 0x30], eax
        lea eax, dword ptr [esp + 0x30]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x38], ecx
        mov ecx, dword ptr [esp + 0x1c]
        mov edx, dword ptr [edx + 0x8]
        push 0x0
        mov dword ptr [esp + 0x40], edx
        push 0x0
        fld dword ptr [esp + 0x44]
        fadd dword ptr ds:[0x55c58c]
        push ecx
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x54], 0x3f800000
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x3f800000
        fstp dword ptr [esp + 0x48]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        lea ebx, dword ptr [esi + 0x154]
        add esp, 0x18
        mov dword ptr [esp + 0x10], eax
        mov edi, 0x564e08
        mov ebp, ebx
    L_448f61:
        mov edx, dword ptr [edi]
        mov eax, dword ptr [esp + 0x10]
        push edx
        push eax
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [ebp], eax
        add edi, 0x4
        add esp, 0x8
        add ebp, 0x4
        cmp edi, 0x564e14
        jl L_448f61
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        xor edi, edi
        add esp, 0x4
        cmp eax, edi
        jz L_448fad
        mov ecx, dword ptr [esp + 0x10]
        push eax
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x30
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_448fad:
        mov eax, dword ptr [esp + 0x80]
        mov eax, dword ptr [eax + 0x38]
        cmp eax, 0x3
        mov dword ptr [esi + 0x18], eax
        jnc L_448fc3
        cmp eax, edi
        ja L_448fca
    L_448fc3:
        mov dword ptr [esi + 0x18], 0x1
    L_448fca:
        mov ecx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [ecx + 0xc4]
        mov edx, dword ptr [eax + 0x58]
        fld dword ptr [eax + 0x54]
        push edx
        push ecx
        fchs
        fstp dword ptr [esp]
        call dword ptr [fpu_atan2]
        fadd dword ptr ds:[0x55c338]
        mov eax, dword ptr [esp + 0x78]
        push edi
        push edi
        push 0x216
        push eax
        fstp dword ptr [esp + 0x2c]
        call dword ptr [input_dispatch]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c308]
        mov dword ptr [esi + 0x1c], eax
        mov dword ptr [eax + 0x24], edi
        mov ecx, dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 0x2c]
        mov ebp, dword ptr [esp + 0x2c]
        mov dword ptr [ecx + 0x28], edi
        push ebp
        call dword ptr [fpu_sin]
        mov edx, dword ptr [esi + 0x1c]
        push ebp
        fstp dword ptr [edx + 0x2c]
        call dword ptr [fpu_cos]
        mov eax, dword ptr [esi + 0x1c]
        add esp, 0x20
        mov dword ptr [esp + 0x14], esi
        mov ebp, ebx
        fstp dword ptr [eax + 0x30]
        mov ecx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [esi + 0x1c]
        add eax, 0x18
        mov edx, dword ptr [ecx + 0xc4]
        add edx, 0x1c
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esi + 0x1c]
        mov dword ptr [eax + 0x34], 0x3f800000
        mov eax, dword ptr [esi + 0x1c]
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x8000000
        mov dword ptr [eax + 0xc], ecx
        mov ecx, dword ptr [esi + 0x1c]
        mov dword ptr [ecx + 0xcc], 0x41a00000
    L_449087:
        mov eax, dword ptr [ebp]
        mov ecx, dword ptr [esi + 0x1c]
        lea edx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], edi
        push edx
        push 0x448cb0
        push eax
        push 0x0
        push ecx
        call dword ptr [event_insert_type_field_5421a0]
        add esp, 0x14
        inc edi
        add ebp, 0x4
        cmp edi, 0x3
        jc L_449087
        mov eax, dword ptr [ebx]
        mov ecx, dword ptr [esi + 0x1c]
        lea edx, dword ptr [esp + 0x14]
        xor ebp, ebp
        push edx
        push 0x448cb0
        push eax
        push ebp
        push 0x43350000
        push ecx
        mov dword ptr [esp + 0x30], 0x4
        call dword ptr [event_insert_scaled_542160]
        mov eax, dword ptr [ebx]
        mov ecx, dword ptr [esi + 0x1c]
        lea edx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], 0x5
        push edx
        push 0x448cb0
        push eax
        push ebp
        push 0x42980000
        push ecx
        call dword ptr [event_insert_scaled_542160]
        mov eax, dword ptr [esi + 0x15c]
        mov ecx, dword ptr [esi + 0x1c]
        lea edx, dword ptr [esp + 0x44]
        mov edi, 0x6
        push edx
        push 0x448cb0
        push eax
        push ebp
        push 0x421c0000
        push ecx
        mov dword ptr [esp + 0x60], edi
        call dword ptr [event_insert_scaled_542160]
        mov eax, dword ptr [esi + 0x15c]
        mov ecx, dword ptr [esi + 0x1c]
        add esp, 0x48
        lea edx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], edi
        push edx
        push 0x448cb0
        push eax
        push ebp
        push 0x42a00000
        push ecx
        call dword ptr [event_insert_scaled_542160]
        add esp, 0x18
        mov dword ptr [esi + 0x164], ebp
        push ebp
        push ebp
        push 0x122
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        lea ecx, dword ptr [esi + 0x8]
        add eax, 0x204
        mov edx, 0x3
    L_449175:
        mov dword ptr [ecx], eax
        add ecx, 0x4
        add eax, 0x8
        dec edx
        jnz L_449175
        mov edx, dword ptr [esp + 0x70]
        push edx
        push esi
        push esi
        call dword ptr [state_reset_433750]
        mov ecx, dword ptr [esi + 0x2c]
        add esp, 0xc
        lea eax, dword ptr [esp + 0x14]
        mov dword ptr [esi + 0x160], 0x3
        push eax
        mov dword ptr [esp + 0x18], 0x0
        mov dword ptr [esp + 0x1c], 0xbf800000
        push 0x43160000
        fld dword ptr [ecx + 0xa4]
        fmul dword ptr ds:[0x55c584]
        mov edx, dword ptr [esp + 0x18]
        push ebp
        push ebp
        push ebp
        push 0x3f000000
        push ecx
        fstp dword ptr [esp]
        push 0x173
        push edx
        push 0x2
        call dword ptr [entry_create_493ca0]
        add esp, 0x28
        mov dword ptr [esi + 0x104], eax
        call dword ptr [send_122_49ab00]
        test byte ptr [eax + 0x80], 0x1
        jnz L_449225
        mov eax, dword ptr [esi + 0x158]
        mov ecx, dword ptr [esi + 0x1c]
        push ebp
        push 0x1
        push ebp
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esi + 0x158]
        mov eax, dword ptr [esi + 0x1c]
        push ebp
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
    L_449225:
        mov ebx, dword ptr [esp + 0x78]
        mov dword ptr [esi + 0x16c], ebp
        mov dword ptr [esi + 0x184], ebp
        mov ebp, dword ptr [esp + 0x70]
        jmp L_449649
    L_44923e:
        mov ecx, dword ptr [esp + 0x80]
        push ebp
        push ecx
        push esi
        call dword ptr [unit_tick_433970]
        add esp, 0xc
        jmp L_449649
    L_449255:
        cmp ebx, 0x215
        jnz L_449649
        push esi
        call dword ptr [orient_and_glow_4340e0]
        mov ecx, dword ptr [esi + 0x104]
        add esp, 0x4
        test ecx, ecx
        jz L_44928e
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [edx + 0xc4]
        test eax, eax
        jz L_44928e
        add eax, 0x54
        push eax
        push ecx
        call dword ptr [cast_vector_set_4942c0]
        add esp, 0x8
    L_44928e:
        mov eax, dword ptr [esi + 0x60]
        mov edi, dword ptr [esi + 0x160]
        dec eax
        cmp eax, 0x11
        ja L_44955c
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4496dc]
        cmp ecx, 0
        je L_4492b0
        cmp ecx, 1
        je L_449370
        cmp ecx, 2
        je L_4493f3
        cmp ecx, 3
        je L_4493e0
        cmp ecx, 4
        je L_449487
        cmp ecx, 5
        je L_4494d2
        cmp ecx, 6
        je L_44955c
        int 3  // Sprungtabelle 0x4496c0 (7 Einträge), ecx vorher geprüft
    L_4492b0:
        cmp edi, 0x1
        jz L_44955c
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x70], eax
        mov eax, dword ptr [esi + 0x158]
        fild dword ptr [esp + 0x70]
        mov ecx, dword ptr [esi + 0x1c]
        mov edi, 0x1
        fmul dword ptr ds:[0x55c4ac]
        fsub dword ptr ds:[0x55c308]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x70]
        mov edx, dword ptr [esp + 0x70]
        push edx
        push edi
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esi + 0x158]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000003
        jns L_449326
        dec eax
        or eax, 0xfffffffc
        inc eax
    L_449326:
        sub eax, 0x0
        jz L_449351
        dec eax
        jnz L_44955c
        mov ecx, dword ptr [esi + 0x2c]
        add ecx, 0x20
        push ecx
        push 0x23a
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov dword ptr [esi + 0x160], edi
        jmp L_449649
    L_449351:
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        push 0x239
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov dword ptr [esi + 0x160], edi
        jmp L_449649
    L_449370:
        cmp edi, 0x1
        jz L_44955c
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x70], eax
        mov ecx, dword ptr [esi + 0x158]
        fild dword ptr [esp + 0x70]
        mov edx, dword ptr [esi + 0x1c]
        mov edi, 0x1
        fmul dword ptr ds:[0x55c4ac]
        fsub dword ptr ds:[0x55c308]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x70]
        mov eax, dword ptr [esp + 0x70]
        push eax
        push edi
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x158]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
        mov dword ptr [esi + 0x160], edi
        jmp L_449649
    L_4493e0:
        mov eax, dword ptr [esi + 0x58]
        mov dword ptr [esi + 0x160], edi
        and al, 0xfe
        mov dword ptr [esi + 0x58], eax
        jmp L_449649
    L_4493f3:
        test edi, edi
        jz L_44955c
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x70], eax
        mov edx, dword ptr [esi + 0x154]
        fild dword ptr [esp + 0x70]
        mov eax, dword ptr [esi + 0x1c]
        xor edi, edi
        push edi
        push edx
        fmul dword ptr ds:[0x55c4ac]
        push eax
        fsub dword ptr ds:[0x55c308]
        fmul dword ptr ds:[0x55c320]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x7c]
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esp + 0x7c]
        mov edx, dword ptr [esi + 0x154]
        mov eax, dword ptr [esi + 0x1c]
        push ecx
        push 0x1
        push edi
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [esi + 0x2c]
        add esp, 0x28
        add ecx, 0x20
        push ecx
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        idiv ecx
        add edx, 0x23b
        push edx
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov dword ptr [esi + 0x160], edi
        jmp L_449649
    L_449487:
        test byte ptr [esi + 0x164], 0x4
        jnz L_44955c
        push esi
        call dword ptr [release_target_effects_433f10]
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        push 0x241
        call dword ptr [sound_play_slot_plain_4f4870]
        push esi
        call dword ptr [plasma_explode_4496f0]
        mov eax, dword ptr [esi + 0x164]
        add esp, 0x10
        or al, 0x4
        mov edi, 0x3
        mov dword ptr [esi + 0x164], eax
        mov dword ptr [esi + 0x160], edi
        jmp L_449649
    L_4494d2:
        cmp edi, 0x2
        jz L_44955c
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x70], eax
        mov eax, dword ptr [esi + 0x15c]
        fild dword ptr [esp + 0x70]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        fmul dword ptr ds:[0x55c4ac]
        mov edi, 0x2
        fsub dword ptr ds:[0x55c308]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x7c]
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esp + 0x7c]
        mov eax, dword ptr [esi + 0x15c]
        mov ecx, dword ptr [esi + 0x1c]
        push edx
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        fld dword ptr [esp + 0x98]
        fmul dword ptr ds:[0x55c3bc]
        add esp, 0x24
        fdivr dword ptr ds:[0x55c5a4]
        fstp dword ptr [esp]
        push 0x3f490fdb
        push esi
        call dword ptr [rotate_set_434880]
        add esp, 0xc
    L_44955c:
        mov dword ptr [esi + 0x160], edi
        jmp L_449649
    L_449567:
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0xd0
        push edx
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_449649
        mov edx, dword ptr [esi + 0x1c]
        lea eax, dword ptr [esp + 0x70]
        lea ecx, dword ptr [esp + 0x2c]
        push eax
        push ecx
        push 0x563c24
        push edx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_449649
        mov eax, dword ptr [esp + 0x5c]
        mov ecx, dword ptr [esp + 0x60]
        mov edx, dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x20], eax
        mov eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x24], ecx
        mov ecx, dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x28], edx
        mov edx, dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x18], ecx
        lea eax, dword ptr [esp + 0x14]
        lea ecx, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x1c], edx
        mov edx, dword ptr [edi + 0xcc]
        push eax
        push ecx
        push 0x23c
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_449649
    L_4495f6:
        mov eax, ebx
        sub eax, 0x31c
        jz L_44967a
        sub eax, 0x44
        jz L_449626
    L_449604:
        dec eax
        jnz L_449649
        mov eax, dword ptr [esi + 0x16c]
        test eax, eax
        jz L_449649
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        mov dword ptr [esi + 0x16c], 0x0
        jmp L_449649
    L_449626:
        mov ecx, dword ptr [esp + 0x7c]
        mov eax, 0x1
        cmp ecx, eax
        jnz L_44963b
        or dword ptr [esi + 0x164], eax
        jmp L_449649
    L_44963b:
        mov eax, dword ptr [esi + 0x164]
        and al, 0xfe
        mov dword ptr [esi + 0x164], eax
    L_449649:
        mov ecx, dword ptr [esp + 0x7c]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x8c]
        mov eax, esp
        mov dword ptr [eax], ebx
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x80]
        push eax
        push ebp
        call dword ptr [bug_message_431da0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    L_44967a:
        mov ecx, dword ptr [esp + 0x7c]
        fild dword ptr [ecx]
        fcom dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, 0x41
        jnz L_4496b4
        fcomp dword ptr ds:[0x55c4e4]
        fnstsw ax
        test ah, 0x41
        jnz L_4496a7
        mov eax, 0x2
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    L_4496a7:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    L_4496b4:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        fstp st
        pop ebx
        add esp, 0x5c
        ret
    }
}
RE_HOOK(0x448e60, entry_98_message_448e60, "83 ec 5c 53 8b 5c 24 6c");

// Nachrichtenfunktion des Tabelleneintrags 0x94 (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. unit_tick_433970, sub_402450, file_load_dispatch_wrapper_545d20, global_5b7f14_get; Texte
// "Export/Pows/crhim.pow", "stationaryalert"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode
// (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x44a700
__declspec(naked) int __cdecl entry_94_message_44a700(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x2c
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x40]
        push esi
        mov esi, dword ptr [eax + 0x8]
        cmp ebp, 0x215
        push edi
        ja L_44b071
        jz L_44aa97
        mov eax, ebp
        dec eax
        jz L_44a74b
        sub eax, 0x212
        jnz L_44b170
        push ecx
        mov ecx, dword ptr [esp + 0x54]
        push ecx
        push esi
        call dword ptr [unit_tick_433970]
        add esp, 0xc
        jmp L_44b170
    L_44a74b:
        mov eax, dword ptr [esp + 0x4c]
        push ecx
        mov dword ptr [esi + 0x2c], eax
        lea edx, dword ptr [esp + 0x18]
        fld dword ptr [eax + 0xa4]
        fmul dword ptr ds:[0x55c5b4]
        fstp dword ptr [esp]
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x564ec4
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x2c]
        add esp, 0x10
        rep stosd
        mov eax, dword ptr [esp + 0x50]
        push 0x0
        add eax, 0x8
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x34], 0x3f800000
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x20], ecx
        lea ecx, dword ptr [esp + 0x20]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x28], edx
        mov edx, dword ptr [esp + 0x1c]
        mov eax, dword ptr [eax + 0x8]
        push 0x0
        mov dword ptr [esp + 0x30], eax
        push 0x0
        fld dword ptr [esp + 0x34]
        fadd dword ptr ds:[0x55c58c]
        push edx
        mov dword ptr [esp + 0x4c], 0x3f800000
        fstp dword ptr [esp + 0x38]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        lea ebp, dword ptr [esi + 0x154]
        add esp, 0x18
        mov dword ptr [esp + 0x10], eax
        mov edi, 0x564e90
        mov ebx, ebp
    L_44a807:
        mov eax, dword ptr [edi]
        mov ecx, dword ptr [esp + 0x10]
        push eax
        push ecx
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [ebx], eax
        add edi, 0x4
        add esp, 0x8
        add ebx, 0x4
        cmp edi, 0x564eb4
        jl L_44a807
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        xor edi, edi
        add esp, 0x4
        cmp eax, edi
        jz L_44a852
        mov edx, dword ptr [esp + 0x10]
        push eax
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esi + 0x2c]
        add eax, 0x30
        push eax
        call dword ptr [list_push_back]
        add esp, 0x8
    L_44a852:
        mov ecx, dword ptr [esp + 0x50]
        mov eax, dword ptr [ecx + 0x38]
        cmp eax, 0x3
        mov dword ptr [esi + 0x18], eax
        jnc L_44a865
        cmp eax, edi
        ja L_44a86c
    L_44a865:
        mov dword ptr [esi + 0x18], 0x1
    L_44a86c:
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [edx + 0xc4]
        mov ecx, dword ptr [eax + 0x58]
        fld dword ptr [eax + 0x54]
        push ecx
        push ecx
        fchs
        fstp dword ptr [esp]
        call dword ptr [fpu_atan2]
        fadd dword ptr ds:[0x55c338]
        mov edx, dword ptr [esp + 0x48]
        push edi
        push edi
        push 0x216
        push edx
        fstp dword ptr [esp + 0x2c]
        call dword ptr [input_dispatch]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c308]
        mov dword ptr [esi + 0x1c], eax
        mov dword ptr [eax + 0x24], edi
        mov eax, dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 0x2c]
        mov ebx, dword ptr [esp + 0x2c]
        mov dword ptr [eax + 0x28], edi
        push ebx
        call dword ptr [fpu_sin]
        mov ecx, dword ptr [esi + 0x1c]
        push ebx
        fstp dword ptr [ecx + 0x2c]
        call dword ptr [fpu_cos]
        mov edx, dword ptr [esi + 0x1c]
        add esp, 0x20
        mov dword ptr [esp + 0x14], esi
        mov ebx, ebp
        fstp dword ptr [edx + 0x30]
        mov eax, dword ptr [esi + 0x2c]
        mov edx, dword ptr [esi + 0x1c]
        mov ecx, dword ptr [eax + 0xc4]
        add ecx, 0x1c
        add edx, 0x18
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esi + 0x1c]
        mov dword ptr [edx + 0x34], 0x3f800000
    L_44a90d:
        mov ecx, dword ptr [ebx]
        mov edx, dword ptr [esi + 0x1c]
        lea eax, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], edi
        push eax
        push 0x44a590
        push ecx
        push 0x0
        push edx
        call dword ptr [event_insert_type_field_5421a0]
        add esp, 0x14
        inc edi
        add ebx, 0x4
        cmp edi, 0x9
        jc L_44a90d
        mov ecx, dword ptr [esi + 0x174]
        mov edx, dword ptr [esi + 0x1c]
        lea eax, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], 0xa
        push eax
        push 0x44a590
        push ecx
        push 0x0
        push 0x41c80000
        push edx
        call dword ptr [event_insert_scaled_542160]
        mov ecx, dword ptr [ebp]
        mov edx, dword ptr [esi + 0x1c]
        lea eax, dword ptr [esp + 0x2c]
        mov edi, 0xb
        push eax
        push 0x44a590
        push ecx
        push 0x0
        push 0x41700000
        push edx
        mov dword ptr [esp + 0x48], edi
        call dword ptr [event_insert_scaled_542160]
        mov ecx, dword ptr [ebp]
        mov edx, dword ptr [esi + 0x1c]
        lea eax, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x48], edi
        push eax
        push 0x44a590
        push ecx
        push 0x0
        push 0x41f00000
        push edx
        call dword ptr [event_insert_scaled_542160]
        mov ecx, dword ptr [esi + 0x158]
        mov edx, dword ptr [esi + 0x1c]
        add esp, 0x48
        lea eax, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], edi
        push eax
        push 0x44a590
        push ecx
        push 0x0
        push 0x41000000
        push edx
        call dword ptr [event_insert_scaled_542160]
        mov ecx, dword ptr [esi + 0x158]
        mov edx, dword ptr [esi + 0x1c]
        lea eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], edi
        push eax
        push 0x44a590
        push ecx
        push 0x0
        push 0x41800000
        push edx
        call dword ptr [event_insert_scaled_542160]
        add esp, 0x30
        push 0x0
        push 0x0
        push 0x122
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        lea ecx, dword ptr [esi + 0x8]
        add eax, 0x18c
        mov edx, 0x3
    L_44aa1b:
        mov dword ptr [ecx], eax
        add ecx, 0x4
        add eax, 0x8
        dec edx
        jnz L_44aa1b
        mov eax, dword ptr [esp + 0x40]
        push eax
        push esi
        push esi
        call dword ptr [state_reset_433750]
        mov edx, dword ptr [esi + 0x2c]
        add esp, 0xc
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esi + 0x178], 0x9
        push ecx
        mov dword ptr [esp + 0x18], 0x0
        mov dword ptr [esp + 0x1c], 0xbf800000
        push 0x0
        fld dword ptr [edx + 0xa4]
        fmul dword ptr ds:[0x55c584]
        mov eax, dword ptr [esp + 0x18]
        push 0x0
        push 0x0
        push 0x0
        push 0x3e99999a
        push ecx
        fstp dword ptr [esp]
        push 0x1f3
        push eax
        push 0x2
        call dword ptr [entry_create_493ca0]
        mov ebp, dword ptr [esp + 0x70]
        add esp, 0x28
        mov dword ptr [esi + 0x104], eax
        jmp L_44b170
    L_44aa97:
        push esi
        call dword ptr [orient_and_glow_4340e0]
        mov ecx, dword ptr [esi + 0x104]
        add esp, 0x4
        test ecx, ecx
        jz L_44aac4
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [edx + 0xc4]
        test eax, eax
        jz L_44aac4
        add eax, 0x54
        push eax
        push ecx
        call dword ptr [cast_vector_set_4942c0]
        add esp, 0x8
    L_44aac4:
        mov eax, dword ptr [esi + 0x2c]
        mov edi, dword ptr [esi + 0x178]
        mov eax, dword ptr [eax + 0xc4]
        lea ecx, dword ptr [eax + 0x1c]
        add eax, 0x28
        push ecx
        push eax
        call dword ptr [vec3_dist_sq_53c960]
        fstp dword ptr [esp + 0x4]
        add esp, 0x4
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x14]
        add esp, 0x4
        call dword ptr [frame_rate_avg]
        fmul dword ptr [esp + 0x10]
        mov edx, dword ptr [esi + 0x148]
        mov dword ptr [esi + 0x14c], edx
        fstp dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x148], eax
        mov eax, dword ptr [esi + 0x60]
        dec eax
        cmp eax, 0xb
        ja L_44b066
        cmp eax, 0
        je L_44ab2a
        cmp eax, 1
        je L_44ac3d
        cmp eax, 2
        je L_44ad3a
        cmp eax, 3
        je L_44ad8d
        cmp eax, 4
        je L_44b066
        cmp eax, 5
        je L_44adef
        cmp eax, 6
        je L_44b066
        cmp eax, 7
        je L_44ae02
        cmp eax, 8
        je L_44ae7d
        cmp eax, 9
        je L_44aee1
        cmp eax, 10
        je L_44af87
        cmp eax, 11
        je L_44aff7
        int 3  // Sprungtabelle 0x44b1a0 (12 Einträge), eax vorher geprüft
    L_44ab2a:
        mov eax, dword ptr [esi + 0x2c]
        fld dword ptr [eax + 0x90]
        fmul dword ptr ds:[0x55c588]
        mov ecx, dword ptr [eax + 0xc4]
        fstp dword ptr [ecx + 0x44]
        mov eax, dword ptr [esi + 0x2c]
        fld dword ptr [eax + 0xa0]
        fmul dword ptr ds:[0x55c3f4]
        mov edx, dword ptr [eax + 0xc4]
        fstp dword ptr [edx + 0x40]
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_44abd6
        mov eax, dword ptr [esi + 0x178]
        xor edi, edi
        test eax, eax
        jz L_44abaa
        mov eax, dword ptr [esi + 0x154]
        mov ecx, dword ptr [esi + 0x1c]
        push edi
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x154]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push edi
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_44abaa:
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c33c]
        mov edx, dword ptr [esi + 0x1c]
        push ecx
        mov ecx, dword ptr [esi + 0x154]
        fstp dword ptr [esp]
        push ecx
        push edx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_44b170
    L_44abd6:
        cmp dword ptr [esi + 0x178], 0x3
        jz L_44ac19
        mov eax, dword ptr [esi + 0x160]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        mov edi, 0x3
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esi + 0x160]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
    L_44ac19:
        mov ecx, dword ptr [esi + edi*4 + 0x154]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ecx
        push edx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_44b170
    L_44ac3d:
        mov eax, dword ptr [esi + 0x2c]
        fld dword ptr [eax + 0x90]
        fmul dword ptr ds:[0x55c4a0]
        mov eax, dword ptr [eax + 0xc4]
        fstp dword ptr [eax + 0x44]
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        mov eax, dword ptr [esi + 0x2c]
        mov ecx, dword ptr [eax + 0xc4]
        mov edx, dword ptr [eax + 0xa0]
        fnstsw ax
        mov dword ptr [ecx + 0x40], edx
        test ah, 0x41
        jnz L_44ace7
        mov eax, dword ptr [esi + 0x178]
        mov edi, 0x1
        cmp eax, edi
        jz L_44acbb
        mov eax, dword ptr [esi + 0x158]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x158]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push edi
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_44acbb:
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c33c]
        mov edx, dword ptr [esi + 0x1c]
        push ecx
        mov ecx, dword ptr [esi + 0x158]
        fstp dword ptr [esp]
        push ecx
        push edx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_44b170
    L_44ace7:
        mov eax, dword ptr [esi + 0x178]
        mov edi, 0x2
        cmp eax, edi
        jz L_44b066
        mov eax, dword ptr [esi + 0x15c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esi + 0x15c]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
        mov dword ptr [esi + 0x178], edi
        jmp L_44b170
    L_44ad3a:
        mov eax, dword ptr [esi + 0x178]
        mov edi, 0x2
        cmp eax, edi
        jz L_44b066
        mov ecx, dword ptr [esi + 0x15c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x15c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
        mov dword ptr [esi + 0x178], edi
        jmp L_44b170
    L_44ad8d:
        mov eax, dword ptr [esi + 0x178]
        mov edi, 0x8
        cmp eax, edi
        jz L_44b066
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0xd0
        push edx
        call dword ptr [list_first]
        mov eax, dword ptr [esi + 0x174]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x174]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x2c
        mov dword ptr [esi + 0x178], edi
        jmp L_44b170
    L_44adef:
        mov eax, dword ptr [esi + 0x58]
        mov dword ptr [esi + 0x178], edi
        and al, 0xfe
        mov dword ptr [esi + 0x58], eax
        jmp L_44b170
    L_44ae02:
        mov eax, dword ptr [esi + 0x178]
        mov edi, 0x4
        cmp eax, edi
        jz L_44b066
        test byte ptr [esi + 0x58], 0x10
        jz L_44ae29
        mov ecx, dword ptr [esi + 0x2c]
        add ecx, 0x20
        push ecx
        push 0x290
        jmp L_44ae35
    L_44ae29:
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        push 0x292
    L_44ae35:
        call dword ptr [sound_play_slot_plain_4f4870]
        mov eax, dword ptr [esi + 0x164]
        mov ecx, dword ptr [esi + 0x1c]
        add esp, 0x8
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x164]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        mov dword ptr [esi + 0x178], edi
        jmp L_44b170
    L_44ae7d:
        mov eax, dword ptr [esi + 0x178]
        mov edi, 0x7
        cmp eax, edi
        jz L_44b066
        mov ecx, dword ptr [esi + 0x170]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x170]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        push 0x291
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
        mov dword ptr [esi + 0x178], edi
        jmp L_44b170
    L_44aee1:
        mov eax, dword ptr [esi + 0x178]
        mov edi, 0x5
        cmp eax, edi
        jz L_44af3c
        mov eax, dword ptr [esi + 0x168]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x168]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [esi + 0x2c]
        add ecx, 0x20
        push ecx
        push 0x291
        call dword ptr [sound_play_slot_plain_4f4870]
        push esi
        call dword ptr [node_init_434540]
        add esp, 0x34
    L_44af3c:
        mov eax, dword ptr [esi + 0x58]
        test ah, 0x40
        jz L_44af64
        mov edx, dword ptr [esi + 0x168]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_44b170
    L_44af64:
        mov ecx, dword ptr [esi + 0x168]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ecx
        push edx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x178], edi
        jmp L_44b170
    L_44af87:
        mov eax, dword ptr [esi + 0x178]
        mov edi, 0x6
        cmp eax, edi
        jz L_44b066
        push esi
        call dword ptr [release_target_effects_433f10]
        mov eax, dword ptr [esi + 0x16c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x16c]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0x178], edi
        add ecx, 0x20
        push ecx
        push 0x28f
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x34
        mov dword ptr [esi + 0x178], edi
        jmp L_44b170
    L_44aff7:
        fld dword ptr [esi + 0x130]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_44b03a
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x40
        mov dword ptr [eax + 0xc], ecx
        mov edx, dword ptr [esi + 0x2c]
        push edx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        mov dword ptr [esi + 0x178], edi
        jmp L_44b170
    L_44b03a:
        fld dword ptr [esi + 0x130]
        fmul dword ptr ds:[0x55c574]
        mov eax, dword ptr [esi + 0x1c]
        fstp dword ptr [eax + 0x134]
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c4c4]
        fsubr dword ptr [esi + 0x130]
        fstp dword ptr [esi + 0x130]
    L_44b066:
        mov dword ptr [esi + 0x178], edi
        jmp L_44b170
    L_44b071:
        cmp ebp, 0x21b
        jz L_44b0cb
        cmp ebp, 0x31c
        jnz L_44b170
        mov ecx, dword ptr [esp + 0x4c]
        fild dword ptr [ecx]
        fcom dword ptr ds:[0x55c4b0]
        fnstsw ax
        test ah, 0x41
        jnz L_44b0bf
        fcomp dword ptr ds:[0x55c374]
        fnstsw ax
        test ah, 0x41
        jnz L_44b0b2
        mov eax, 0x2
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_44b0b2:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_44b0bf:
        fstp st
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_44b0cb:
        mov eax, dword ptr [esi + 0xe4]
        mov dword ptr [esp + 0x10], 0x3f800000
        test eax, eax
        jnz L_44b0f0
        push esi
        call dword ptr [field_dc_get_434d20]
        mov ebx, eax
        mov eax, dword ptr [esi + 0x54]
        add esp, 0x4
        add eax, 0x5
        jmp L_44b0f8
    L_44b0f0:
        mov ebx, eax
        mov eax, dword ptr [esi + 0x54]
        add eax, 0x19
    L_44b0f8:
        mov edx, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0x54], eax
        add edx, 0xd0
        push edx
        call dword ptr [list_first]
        mov edi, eax
        mov eax, dword ptr [esp + 0x50]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_44b136
        test edi, edi
        jz L_44b136
        mov ecx, dword ptr [edi + 0xcc]
        lea eax, dword ptr [esp + 0x10]
        push eax
        push ebx
        push 0x23b
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_44b136:
        mov edx, dword ptr [esi + 0x2c]
        push edi
        add edx, 0xd0
        push edx
        call dword ptr [list_next]
        mov ecx, dword ptr [esp + 0x54]
        add esp, 0x8
        cmp ecx, 0x2
        jnz L_44b170
        test eax, eax
        jz L_44b170
        mov edx, dword ptr [eax + 0xcc]
        lea ecx, dword ptr [esp + 0x10]
        push ecx
        push ebx
        push 0x23b
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_44b170:
        mov ecx, dword ptr [esp + 0x4c]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x5c]
        mov eax, esp
        mov dword ptr [eax], ebp
        mov dword ptr [eax + 0x4], ecx
        mov ecx, dword ptr [esp + 0x4c]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x50]
        push eax
        push ecx
        call dword ptr [bug_message_431da0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    }
}
RE_HOOK(0x44a700, entry_94_message_44a700, "8b 4c 24 04 83 ec 2c");

// Nachrichtenfunktion des Tabelleneintrags 0x95 (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. orient_and_glow_4340e0, cast_vector_set_4942c0, vec3_dist_sq_53c960, sqrt_guarded_53c9f0;
// Texte "Export/Pows/crwarm.pow", "pounceland"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode
// (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x44b840
__declspec(naked) int __cdecl entry_95_message_44b840(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x2c
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        mov ebx, dword ptr [esp + 0x3c]
        push ebp
        push esi
        mov esi, dword ptr [eax + 0x8]
        cmp ebx, 0x21b
        push edi
        ja L_44c48c
        jz L_44c431
        mov eax, ebx
        dec eax
        jz L_44c120
        sub eax, 0x212
        jz L_44c10c
        sub eax, 0x2
        jnz L_44c4fc
        push esi
        call dword ptr [orient_and_glow_4340e0]
        mov ecx, dword ptr [esi + 0x104]
        add esp, 0x4
        test ecx, ecx
        jz L_44b8b1
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [edx + 0xc4]
        test eax, eax
        jz L_44b8b1
        add eax, 0x54
        push eax
        push ecx
        call dword ptr [cast_vector_set_4942c0]
        add esp, 0x8
    L_44b8b1:
        mov eax, dword ptr [esi + 0x2c]
        mov edi, dword ptr [esi + 0x198]
        mov eax, dword ptr [eax + 0xc4]
        lea ecx, dword ptr [eax + 0x1c]
        add eax, 0x28
        push ecx
        push eax
        call dword ptr [vec3_dist_sq_53c960]
        fstp dword ptr [esp + 0x4]
        add esp, 0x4
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x14]
        add esp, 0x4
        call dword ptr [frame_rate_avg]
        fmul dword ptr [esp + 0x10]
        mov edx, dword ptr [esi + 0x148]
        mov dword ptr [esi + 0x14c], edx
        fstp dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x148], eax
        mov eax, dword ptr [esi + 0x60]
        dec eax
        cmp eax, 0x17
        ja L_44c101
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_44c5a0]
        cmp ecx, 0
        je L_44b91f
        cmp ecx, 1
        je L_44ba32
        cmp ecx, 2
        je L_44bbc7
        cmp ecx, 3
        je L_44bd8d
        cmp ecx, 4
        je L_44bddf
        cmp ecx, 5
        je L_44be90
        cmp ecx, 6
        je L_44bf06
        cmp ecx, 7
        je L_44bfbe
        cmp ecx, 8
        je L_44c092
        cmp ecx, 9
        je L_44bcdb
        cmp ecx, 10
        je L_44c101
        int 3  // Sprungtabelle 0x44c574 (11 Einträge), ecx vorher geprüft
    L_44b91f:
        mov eax, dword ptr [esi + 0x2c]
        fld dword ptr [eax + 0x90]
        fmul dword ptr ds:[0x55c588]
        mov edx, dword ptr [eax + 0xc4]
        fstp dword ptr [edx + 0x44]
        mov eax, dword ptr [esi + 0x2c]
        fld dword ptr [eax + 0xa0]
        fmul dword ptr ds:[0x55c3f4]
        mov eax, dword ptr [eax + 0xc4]
        fstp dword ptr [eax + 0x40]
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_44b9cb
        mov eax, dword ptr [esi + 0x198]
        xor edi, edi
        test eax, eax
        jz L_44b99f
        mov ecx, dword ptr [esi + 0x154]
        mov edx, dword ptr [esi + 0x1c]
        push edi
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x154]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push edi
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_44b99f:
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c33c]
        mov edx, dword ptr [esi + 0x154]
        mov eax, dword ptr [esi + 0x1c]
        push ecx
        fstp dword ptr [esp]
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x198], edi
        jmp L_44c4fc
    L_44b9cb:
        cmp dword ptr [esi + 0x198], 0x6
        jz L_44ba0e
        mov ecx, dword ptr [esi + 0x16c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        mov edi, 0x6
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x16c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
    L_44ba0e:
        mov edx, dword ptr [esi + edi*4 + 0x154]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x198], edi
        jmp L_44c4fc
    L_44ba32:
        mov eax, dword ptr [esi + 0x2c]
        fld dword ptr [eax + 0x90]
        fmul dword ptr ds:[0x55c4a0]
        mov ecx, dword ptr [eax + 0xc4]
        fstp dword ptr [ecx + 0x44]
        mov eax, dword ptr [esi + 0x2c]
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        mov edx, dword ptr [eax + 0xc4]
        mov eax, dword ptr [eax + 0xa0]
        mov dword ptr [edx + 0x40], eax
        fnstsw ax
        test ah, 0x41
        jnz L_44bb60
        fld dword ptr [esi + 0x7c]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_44baf1
        mov eax, dword ptr [esi + 0x198]
        mov edi, 0xc
        cmp eax, edi
        jz L_44bac5
        mov ecx, dword ptr [esi + 0x184]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x184]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_44bac5:
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c33c]
        mov edx, dword ptr [esi + 0x184]
        mov eax, dword ptr [esi + 0x1c]
        push ecx
        fstp dword ptr [esp]
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x198], edi
        jmp L_44c4fc
    L_44baf1:
        mov eax, dword ptr [esi + 0x198]
        mov edi, 0x1
        cmp eax, edi
        jz L_44bb34
        mov ecx, dword ptr [esi + 0x158]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x158]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push edi
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_44bb34:
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c33c]
        mov edx, dword ptr [esi + 0x158]
        mov eax, dword ptr [esi + 0x1c]
        push ecx
        fstp dword ptr [esp]
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x198], edi
        jmp L_44c4fc
    L_44bb60:
        mov eax, dword ptr [esi + 0x198]
        mov edi, 0x6
        cmp eax, edi
        jz L_44bba4
        mov ecx, dword ptr [esi + 0x16c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x16c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
    L_44bba4:
        mov edx, dword ptr [esi + 0x16c]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x198], edi
        jmp L_44c4fc
    L_44bbc7:
        mov eax, dword ptr [esi + 0x198]
        cmp eax, 0x3
        jz L_44bc4f
        cmp eax, 0xb
        jz L_44bc4f
        call dword ptr [crt_rand_54e0bf]
        mov edi, eax
        and edi, 0x80000001
        jns L_44bbeb
        dec edi
        or edi, 0xfffffffe
        inc edi
    L_44bbeb:
        neg edi
        sbb edi, edi
        mov edx, dword ptr [esi + 0x1c]
        and edi, 0xfffffff8
        push 0x0
        add edi, 0xb
        mov ecx, dword ptr [esi + edi*4 + 0x154]
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + edi*4 + 0x154]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_44bc3a
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_44bc3a:
        mov edx, dword ptr [esi + 0x2c]
        add eax, 0x2a9
        add edx, 0x20
        push edx
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
    L_44bc4f:
        mov eax, dword ptr [esi + 0x1c]
        mov dword ptr [esp + 0x18], 0x0
        mov eax, dword ptr [eax + 0x14]
        lea ecx, dword ptr [eax + eax*2]
        mov eax, dword ptr [esi + edi*4 + 0x154]
        shl ecx, 0x5
        lea edx, dword ptr [eax + eax*8]
        mov eax, dword ptr ds:[0x869d24]
        mov ecx, dword ptr [ecx + eax*1 + 0x2c]
        mov eax, 0xcccccccd
        mul dword ptr [ecx + edx*4 + 0x1c]
        shr edx, 0x7
        mov dword ptr [esp + 0x14], edx
        mov edx, dword ptr [esi + 0x2c]
        fild qword ptr [esp + 0x14]
        add edx, 0xd0
        push edx
        fmul dword ptr ds:[0x55c3d4]
        fstp dword ptr [esp + 0x14]
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_44ba0e
        fld dword ptr [esp + 0x10]
        fmul dword ptr [eax + 0x90]
        mov eax, dword ptr [esi + edi*4 + 0x154]
        push ecx
        mov ecx, dword ptr [esi + 0x1c]
        fstp dword ptr [esp]
        push eax
        push ecx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x198], edi
        jmp L_44c4fc
    L_44bcdb:
        mov eax, dword ptr [esi + 0x198]
        cmp eax, 0x10
        jz L_44c101
        test byte ptr [esi + 0x19c], 0x1
        jz L_44bd40
        mov edi, 0xf
        cmp eax, edi
        jz L_44c101
        mov ecx, dword ptr [esi + 0x190]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x190]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        mov dword ptr [esi + 0x198], edi
        jmp L_44c4fc
    L_44bd40:
        mov edi, 0xe
        cmp eax, edi
        jz L_44c101
        mov edx, dword ptr [esi + 0x18c]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x18c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        mov dword ptr [esi + 0x198], edi
        jmp L_44c4fc
    L_44bd8d:
        mov eax, dword ptr [esi + 0x198]
        mov edi, 0x9
        cmp eax, edi
        jz L_44c101
        mov eax, dword ptr [esi + 0x178]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x178]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push edi
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        mov dword ptr [esi + 0x198], edi
        jmp L_44c4fc
    L_44bddf:
        mov eax, dword ptr [esi + 0x198]
        mov edi, 0x2
        cmp eax, edi
        jz L_44be6d
        mov ecx, dword ptr [esi + 0x15c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x15c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov al, byte ptr [esi + 0x58]
        add esp, 0x28
        test al, 0x10
        jz L_44be4a
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_44be3b
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_44be3b:
        mov edx, dword ptr [esi + 0x2c]
        add eax, 0x2b0
        add edx, 0x20
        push edx
        push eax
        jmp L_44be65
    L_44be4a:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        idiv ecx
        mov eax, dword ptr [esi + 0x2c]
        add edx, 0x2ab
        add eax, 0x20
        push eax
        push edx
    L_44be65:
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_44be6d:
        mov ecx, dword ptr [esi + 0x15c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ecx
        push edx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x198], edi
        jmp L_44c4fc
    L_44be90:
        mov eax, dword ptr [esi + 0x198]
        mov edi, 0x7
        cmp eax, edi
        jz L_44c101
        mov eax, dword ptr [esi + 0x170]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x170]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_44bee6
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_44bee6:
        mov ecx, dword ptr [esi + 0x2c]
        add eax, 0x2b0
        add ecx, 0x20
        push ecx
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
        mov dword ptr [esi + 0x198], edi
        jmp L_44c4fc
    L_44bf06:
        mov eax, dword ptr [esi + 0x198]
        mov edi, 0x8
        cmp eax, edi
        jz L_44bf73
        mov edx, dword ptr [esi + 0x174]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x174]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_44bf58
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_44bf58:
        mov ecx, dword ptr [esi + 0x2c]
        add eax, 0x2ae
        add ecx, 0x20
        push ecx
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        push esi
        call dword ptr [node_init_434540]
        add esp, 0x34
    L_44bf73:
        mov eax, dword ptr [esi + 0x58]
        test ah, 0x40
        jz L_44bf9b
        mov edx, dword ptr [esi + 0x174]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x198], edi
        jmp L_44c4fc
    L_44bf9b:
        mov ecx, dword ptr [esi + 0x174]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ecx
        push edx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x198], edi
        jmp L_44c4fc
    L_44bfbe:
        mov eax, dword ptr [esi + 0x198]
        cmp eax, 0x5
        jz L_44c06e
        cmp eax, 0xa
        jz L_44c06e
        cmp eax, 0xd
        jz L_44c06e
        push esi
        call dword ptr [release_target_effects_433f10]
        add esp, 0x4
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_44bff9
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_44bff9:
        sub eax, 0x0
        jz L_44c012
        dec eax
        jz L_44c00b
        dec eax
        jnz L_44c017
        mov edi, 0xd
        jmp L_44c017
    L_44c00b:
        mov edi, 0xa
        jmp L_44c017
    L_44c012:
        mov edi, 0x5
    L_44c017:
        mov eax, dword ptr [esi + edi*4 + 0x154]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + edi*4 + 0x154]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        idiv ecx
        mov eax, dword ptr [esi + 0x2c]
        add eax, 0x20
        push eax
        add edx, 0x2a6
        push edx
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
    L_44c06e:
        mov ecx, dword ptr [esi + edi*4 + 0x154]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ecx
        push edx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x198], edi
        jmp L_44c4fc
    L_44c092:
        fld dword ptr [esi + 0x130]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_44c0d5
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x40
        mov dword ptr [eax + 0xc], ecx
        mov eax, dword ptr [esi + 0x2c]
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        mov dword ptr [esi + 0x198], edi
        jmp L_44c4fc
    L_44c0d5:
        fld dword ptr [esi + 0x130]
        fmul dword ptr ds:[0x55c574]
        mov ecx, dword ptr [esi + 0x1c]
        fstp dword ptr [ecx + 0x134]
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c4c4]
        fsubr dword ptr [esi + 0x130]
        fstp dword ptr [esi + 0x130]
    L_44c101:
        mov dword ptr [esi + 0x198], edi
        jmp L_44c4fc
    L_44c10c:
        mov edx, dword ptr [esp + 0x50]
        push ecx
        push edx
        push esi
        call dword ptr [unit_tick_433970]
        add esp, 0xc
        jmp L_44c4fc
    L_44c120:
        mov eax, dword ptr [esp + 0x4c]
        push ecx
        mov dword ptr [esi + 0x2c], eax
        fld dword ptr [eax + 0xa4]
        fmul dword ptr ds:[0x55c5b8]
        lea eax, dword ptr [esp + 0x18]
        fstp dword ptr [esp]
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x564f64
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x2c]
        add esp, 0x10
        rep stosd
        mov ecx, dword ptr [esp + 0x50]
        push 0x0
        add ecx, 0x8
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x34], 0x3f800000
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x20], edx
        lea edx, dword ptr [esp + 0x20]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x28], eax
        mov eax, dword ptr [esp + 0x1c]
        mov ecx, dword ptr [ecx + 0x8]
        push 0x0
        mov dword ptr [esp + 0x30], ecx
        push 0x0
        fld dword ptr [esp + 0x34]
        fadd dword ptr ds:[0x55c58c]
        push eax
        mov dword ptr [esp + 0x4c], 0x3f800000
        fstp dword ptr [esp + 0x38]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        lea ebp, dword ptr [esi + 0x154]
        add esp, 0x18
        mov dword ptr [esp + 0x10], eax
        mov edi, 0x564edc
        mov ebx, ebp
    L_44c1dc:
        mov ecx, dword ptr [edi]
        mov edx, dword ptr [esp + 0x10]
        push ecx
        push edx
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [ebx], eax
        add edi, 0x4
        add esp, 0x8
        add ebx, 0x4
        cmp edi, 0x564f20
        jl L_44c1dc
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x4
        test eax, eax
        jz L_44c225
        mov ecx, dword ptr [esp + 0x10]
        push eax
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x30
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_44c225:
        mov eax, dword ptr [esp + 0x50]
        mov eax, dword ptr [eax + 0x38]
        cmp eax, 0x3
        mov dword ptr [esi + 0x18], eax
        jnc L_44c238
        test eax, eax
        ja L_44c23f
    L_44c238:
        mov dword ptr [esi + 0x18], 0x1
    L_44c23f:
        mov ecx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [ecx + 0xc4]
        mov edx, dword ptr [eax + 0x58]
        fld dword ptr [eax + 0x54]
        push edx
        push ecx
        fchs
        fstp dword ptr [esp]
        call dword ptr [fpu_atan2]
        fadd dword ptr ds:[0x55c338]
        mov eax, dword ptr [esp + 0x48]
        xor ebx, ebx
        push ebx
        push ebx
        push 0x216
        push eax
        fstp dword ptr [esp + 0x2c]
        call dword ptr [input_dispatch]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c308]
        mov dword ptr [esi + 0x1c], eax
        mov dword ptr [eax + 0x24], ebx
        mov ecx, dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 0x2c]
        mov edi, dword ptr [esp + 0x2c]
        mov dword ptr [ecx + 0x28], ebx
        push edi
        call dword ptr [fpu_sin]
        mov edx, dword ptr [esi + 0x1c]
        push edi
        fstp dword ptr [edx + 0x2c]
        call dword ptr [fpu_cos]
        mov eax, dword ptr [esi + 0x1c]
        add esp, 0x20
        mov dword ptr [esp + 0x14], esi
        mov ebx, ebp
        fstp dword ptr [eax + 0x30]
        mov ecx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [esi + 0x1c]
        add eax, 0x18
        mov edx, dword ptr [ecx + 0xc4]
        add edx, 0x1c
        xor edi, edi
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esi + 0x1c]
        mov dword ptr [eax + 0x34], 0x3f800000
    L_44c2e4:
        mov edx, dword ptr [ebx]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], edi
        push ecx
        push 0x44b690
        push edx
        push 0x0
        push eax
        call dword ptr [event_insert_type_field_5421a0]
        add esp, 0x14
        inc edi
        add ebx, 0x4
        cmp edi, 0x11
        jc L_44c2e4
        mov edx, dword ptr [esi + 0x160]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x14]
        mov edi, 0x12
        push ecx
        push 0x44b690
        push edx
        push 0x0
        push 0x40e00000
        push eax
        mov dword ptr [esp + 0x30], edi
        call dword ptr [event_insert_scaled_542160]
        mov edx, dword ptr [esi + 0x180]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], edi
        push ecx
        push 0x44b690
        push edx
        push 0x0
        push 0x41100000
        push eax
        call dword ptr [event_insert_scaled_542160]
        mov edx, dword ptr [esi + 0x18c]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x48], 0x13
        push ecx
        push 0x44b690
        push edx
        push 0x0
        push 0x42640000
        push eax
        call dword ptr [event_insert_scaled_542160]
        add esp, 0x48
        push 0x0
        push 0x0
        push 0x122
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        lea ecx, dword ptr [esi + 0x8]
        add eax, 0x1a4
        mov edx, 0x3
    L_44c3ab:
        mov dword ptr [ecx], eax
        add ecx, 0x4
        add eax, 0x8
        dec edx
        jnz L_44c3ab
        mov ecx, dword ptr [esp + 0x40]
        mov dword ptr [esi + 0x19c], 0x0
        push ecx
        push esi
        push esi
        call dword ptr [state_reset_433750]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0xc
        lea edx, dword ptr [esp + 0x14]
        mov dword ptr [esi + 0x198], 0x11
        push edx
        mov dword ptr [esp + 0x18], 0x0
        mov dword ptr [esp + 0x1c], 0xbf800000
        push 0x0
        fld dword ptr [eax + 0xa4]
        fmul dword ptr ds:[0x55c584]
        push 0x0
        push 0x0
        push 0x0
        push 0x3e99999a
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x1f3
        push ecx
        push 0x2
        call dword ptr [entry_create_493ca0]
        mov ebx, dword ptr [esp + 0x70]
        add esp, 0x28
        mov dword ptr [esi + 0x104], eax
        jmp L_44c4fc
    L_44c431:
        mov eax, dword ptr [esi + 0xe4]
        test eax, eax
        jnz L_44c44e
        push esi
        call dword ptr [field_dc_get_434d20]
        mov edi, eax
        mov eax, dword ptr [esi + 0x54]
        add esp, 0x4
        add eax, 0x5
        jmp L_44c456
    L_44c44e:
        mov edi, eax
        mov eax, dword ptr [esi + 0x54]
        add eax, 0x19
    L_44c456:
        mov edx, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0x54], eax
        add edx, 0xd0
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_44c4fc
        mov eax, dword ptr [eax + 0xcc]
        push 0x0
        push edi
        push 0x23b
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_44c4fc
    L_44c48c:
        mov eax, ebx
        sub eax, 0x31c
        jz L_44c52b
        sub eax, 0x1a
        jnz L_44c4fc
        mov ebp, dword ptr [esi + 0x19c]
        mov ecx, dword ptr [esi + 0x194]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        and ebp, 0xfffffffe
        push ecx
        push edx
        mov dword ptr [esi + 0x19c], ebp
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x194]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        push esi
        mov dword ptr [esi + 0x198], 0x10
        call dword ptr [neighbor_contacts_44c5c0]
        add esp, 0x2c
        mov dword ptr [esi + 0xf8], 0x1
    L_44c4fc:
        mov eax, dword ptr [esp + 0x4c]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x5c]
        mov edx, esp
        mov dword ptr [edx], ebx
        mov dword ptr [edx + 0x4], eax
        mov eax, dword ptr [esp + 0x4c]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x50]
        push edx
        push eax
        call dword ptr [bug_message_431da0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_44c52b:
        mov ecx, dword ptr [esp + 0x4c]
        fild dword ptr [ecx]
        fcom dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x41
        jnz L_44c565
        fcomp dword ptr ds:[0x55c404]
        fnstsw ax
        test ah, 0x41
        jnz L_44c558
        mov eax, 0x2
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_44c558:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_44c565:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        fstp st
        pop ebx
        add esp, 0x2c
        ret
    }
}
RE_HOOK(0x44b840, entry_95_message_44b840, "8b 4c 24 04 83 ec 2c");

// Nachrichtenfunktion des Tabelleneintrags 0x96 (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. unit_tick_433970, sub_402450, file_load_dispatch_wrapper_545d20, global_5b7f14_get; Texte
// "Export/Pows/CspitM.pow"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und
// Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x44cdc0
__declspec(naked) int __cdecl entry_96_message_44cdc0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x58
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x6c]
        push esi
        mov esi, dword ptr [eax + 0x8]
        cmp ebp, 0x215
        push edi
        ja L_44d6f9
        jz L_44d11b
        mov eax, ebp
        dec eax
        jz L_44ce0e
        sub eax, 0x212
        jnz L_44d80d
        push ecx
        mov ecx, dword ptr [esp + 0x80]
        push ecx
        push esi
        call dword ptr [unit_tick_433970]
        add esp, 0xc
        jmp L_44d80d
    L_44ce0e:
        mov eax, dword ptr [esp + 0x78]
        push ecx
        mov dword ptr [esi + 0x2c], eax
        lea edx, dword ptr [esp + 0x18]
        fld dword ptr [eax + 0xa4]
        fmul dword ptr ds:[0x55c494]
        fstp dword ptr [esp]
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x564fac
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x38]
        add esp, 0x10
        rep stosd
        mov eax, dword ptr [esp + 0x7c]
        push 0x0
        add eax, 0x8
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x3f800000
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x2c], ecx
        lea ecx, dword ptr [esp + 0x2c]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x34], edx
        mov edx, dword ptr [esp + 0x1c]
        mov eax, dword ptr [eax + 0x8]
        push 0x0
        mov dword ptr [esp + 0x3c], eax
        push 0x0
        fld dword ptr [esp + 0x40]
        fadd dword ptr ds:[0x55c58c]
        push edx
        mov dword ptr [esp + 0x58], 0x3f800000
        fstp dword ptr [esp + 0x44]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        lea ebp, dword ptr [esi + 0x154]
        add esp, 0x18
        mov dword ptr [esp + 0x10], eax
        mov edi, 0x564f7c
        mov ebx, ebp
    L_44ceca:
        mov eax, dword ptr [edi]
        mov ecx, dword ptr [esp + 0x10]
        push eax
        push ecx
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [ebx], eax
        add edi, 0x4
        add esp, 0x8
        add ebx, 0x4
        cmp edi, 0x564fa4
        jl L_44ceca
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        xor ebx, ebx
        add esp, 0x4
        cmp eax, ebx
        jz L_44cf15
        mov edx, dword ptr [esp + 0x10]
        push eax
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esi + 0x2c]
        add eax, 0x30
        push eax
        call dword ptr [list_push_back]
        add esp, 0x8
    L_44cf15:
        mov ecx, dword ptr [esp + 0x7c]
        mov eax, dword ptr [ecx + 0x38]
        cmp eax, 0x3
        mov dword ptr [esi + 0x18], eax
        jnc L_44cf28
        cmp eax, ebx
        ja L_44cf2f
    L_44cf28:
        mov dword ptr [esi + 0x18], 0x1
    L_44cf2f:
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [edx + 0xc4]
        mov ecx, dword ptr [eax + 0x58]
        fld dword ptr [eax + 0x54]
        push ecx
        push ecx
        fchs
        fstp dword ptr [esp]
        call dword ptr [fpu_atan2]
        fadd dword ptr ds:[0x55c338]
        mov edx, dword ptr [esp + 0x74]
        push ebx
        push ebx
        push 0x216
        push edx
        fstp dword ptr [esp + 0x2c]
        call dword ptr [input_dispatch]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c308]
        mov dword ptr [esi + 0x1c], eax
        mov dword ptr [eax + 0x24], ebx
        mov eax, dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 0x2c]
        mov edi, dword ptr [esp + 0x2c]
        mov dword ptr [eax + 0x28], ebx
        push edi
        call dword ptr [fpu_sin]
        mov ecx, dword ptr [esi + 0x1c]
        push edi
        fstp dword ptr [ecx + 0x2c]
        call dword ptr [fpu_cos]
        mov edx, dword ptr [esi + 0x1c]
        add esp, 0x20
        mov dword ptr [esp + 0x14], esi
        mov ebx, ebp
        fstp dword ptr [edx + 0x30]
        mov eax, dword ptr [esi + 0x2c]
        mov edx, dword ptr [esi + 0x1c]
        add edx, 0x18
        mov ecx, dword ptr [eax + 0xc4]
        add ecx, 0x1c
        xor edi, edi
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esi + 0x1c]
        mov dword ptr [edx + 0x34], 0x3f800000
    L_44cfd2:
        mov ecx, dword ptr [ebx]
        mov edx, dword ptr [esi + 0x1c]
        lea eax, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], edi
        push eax
        push 0x44cbc0
        push ecx
        push 0x0
        push edx
        call dword ptr [event_insert_type_field_5421a0]
        add esp, 0x14
        inc edi
        add ebx, 0x4
        cmp edi, 0xa
        jc L_44cfd2
        mov ecx, dword ptr [esi + 0x15c]
        mov edx, dword ptr [esi + 0x1c]
        lea eax, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], 0xb
        push eax
        push 0x44cbc0
        push ecx
        push 0x0
        push 0x41600000
        push edx
        call dword ptr [event_insert_scaled_542160]
        mov ecx, dword ptr [esi + 0x178]
        mov edx, dword ptr [esi + 0x1c]
        lea eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], 0xc
        push eax
        push 0x44cbc0
        push ecx
        push 0x0
        push 0x40c00000
        push edx
        call dword ptr [event_insert_scaled_542160]
        mov ecx, dword ptr [esi + 0x178]
        mov edx, dword ptr [esi + 0x1c]
        lea eax, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x48], 0xd
        push eax
        push 0x44cbc0
        push ecx
        push 0x0
        push 0x41600000
        push edx
        call dword ptr [event_insert_scaled_542160]
        add esp, 0x48
        push 0x0
        push 0x0
        push 0x122
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        lea ecx, dword ptr [esi + 0x8]
        add eax, 0x1d4
        mov edx, 0x3
    L_44d09c:
        mov dword ptr [ecx], eax
        add ecx, 0x4
        add eax, 0x8
        dec edx
        jnz L_44d09c
        mov eax, dword ptr [esp + 0x6c]
        push eax
        push esi
        push esi
        call dword ptr [state_reset_433750]
        mov edx, dword ptr [esi + 0x2c]
        add esp, 0xc
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esi + 0x17c], 0xa
        push ecx
        mov dword ptr [esp + 0x18], 0x0
        mov dword ptr [esp + 0x1c], 0xbf800000
        push 0x0
        fld dword ptr [edx + 0xa4]
        fmul dword ptr ds:[0x55c584]
        mov eax, dword ptr [esp + 0x18]
        push 0x0
        push 0x0
        push 0x0
        push 0x3e2e147b
        push ecx
        fstp dword ptr [esp]
        push 0x1f3
        push eax
        push 0x2
        call dword ptr [entry_create_493ca0]
        mov ebp, dword ptr [esp + 0x9c]
        add esp, 0x28
        mov dword ptr [esi + 0x104], eax
        jmp L_44d80d
    L_44d11b:
        push esi
        call dword ptr [orient_and_glow_4340e0]
        mov ecx, dword ptr [esi + 0x104]
        add esp, 0x4
        test ecx, ecx
        jz L_44d148
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [edx + 0xc4]
        test eax, eax
        jz L_44d148
        add eax, 0x54
        push eax
        push ecx
        call dword ptr [cast_vector_set_4942c0]
        add esp, 0x8
    L_44d148:
        mov eax, dword ptr [esi + 0x2c]
        mov edi, dword ptr [esi + 0x17c]
        mov eax, dword ptr [eax + 0xc4]
        lea ecx, dword ptr [eax + 0x1c]
        add eax, 0x28
        push ecx
        push eax
        call dword ptr [vec3_dist_sq_53c960]
        fstp dword ptr [esp + 0x4]
        add esp, 0x4
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x14]
        add esp, 0x4
        call dword ptr [frame_rate_avg]
        fmul dword ptr [esp + 0x10]
        mov edx, dword ptr [esi + 0x148]
        mov dword ptr [esi + 0x14c], edx
        fstp dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x148], eax
        mov eax, dword ptr [esi + 0x60]
        dec eax
        cmp eax, 0x10
        ja L_44d6ee
        cmp eax, 0
        je L_44d1ae
        cmp eax, 1
        je L_44d26b
        cmp eax, 2
        je L_44d6ee
        cmp eax, 3
        je L_44d32c
        cmp eax, 4
        je L_44d6ee
        cmp eax, 5
        je L_44d380
        cmp eax, 6
        je L_44d6ee
        cmp eax, 7
        je L_44d393
        cmp eax, 8
        je L_44d422
        cmp eax, 9
        je L_44d4ae
        cmp eax, 10
        je L_44d553
        cmp eax, 11
        je L_44d607
        cmp eax, 12
        je L_44d6ee
        cmp eax, 13
        je L_44d6ee
        cmp eax, 14
        je L_44d6ee
        cmp eax, 15
        je L_44d681
        cmp eax, 16
        je L_44d692
        int 3  // Sprungtabelle 0x44d840 (17 Einträge), eax vorher geprüft
    L_44d1ae:
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_44d217
        mov eax, dword ptr [esi + 0x17c]
        xor edi, edi
        test eax, eax
        jz L_44d1fe
        mov ecx, dword ptr [esi + 0x154]
        mov edx, dword ptr [esi + 0x1c]
        push edi
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x154]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push edi
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_44d1fe:
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c33c]
        mov edx, dword ptr [esi + 0x154]
        push ecx
        fstp dword ptr [esp]
        jmp L_44d6e1
    L_44d217:
        cmp dword ptr [esi + 0x17c], 0x8
        jz L_44d25a
        mov ecx, dword ptr [esi + 0x174]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        mov edi, 0x8
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x174]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
    L_44d25a:
        mov edx, dword ptr [esi + edi*4 + 0x154]
        push 0x3f800000
        jmp L_44d6e1
    L_44d26b:
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_44d2d8
        mov eax, dword ptr [esi + 0x17c]
        mov edi, 0x1
        cmp eax, edi
        jz L_44d2bf
        mov ecx, dword ptr [esi + 0x158]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x158]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push edi
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_44d2bf:
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c33c]
        mov edx, dword ptr [esi + 0x158]
        push ecx
        fstp dword ptr [esp]
        jmp L_44d6e1
    L_44d2d8:
        mov eax, dword ptr [esi + 0x17c]
        mov edi, 0x8
        cmp eax, edi
        jz L_44d31c
        mov ecx, dword ptr [esi + 0x174]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x174]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
    L_44d31c:
        mov edx, dword ptr [esi + 0x174]
        push 0x3f800000
        jmp L_44d6e1
    L_44d32c:
        mov eax, dword ptr [esi + 0x17c]
        mov edi, 0x2
        cmp eax, edi
        jz L_44d370
        mov ecx, dword ptr [esi + 0x15c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x15c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_44d370:
        mov edx, dword ptr [esi + 0x15c]
        push 0x3fa66666
        jmp L_44d6e1
    L_44d380:
        mov eax, dword ptr [esi + 0x58]
        mov dword ptr [esi + 0x17c], edi
        and al, 0xfe
        mov dword ptr [esi + 0x58], eax
        jmp L_44d80d
    L_44d393:
        cmp dword ptr [esi + 0x17c], 0x7
        jz L_44d411
        mov ecx, dword ptr [esi + 0x170]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        mov edi, 0x7
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x170]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov al, byte ptr [esi + 0x58]
        add esp, 0x28
        test al, 0x10
        jz L_44d3eb
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        push 0x250
        jmp L_44d409
    L_44d3eb:
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_44d3fc
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_44d3fc:
        mov ecx, dword ptr [esi + 0x2c]
        add eax, 0x254
        add ecx, 0x20
        push ecx
        push eax
    L_44d409:
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_44d411:
        mov edx, dword ptr [esi + edi*4 + 0x154]
        push 0x3f800000
        jmp L_44d6e1
    L_44d422:
        cmp dword ptr [esi + 0x17c], 0x5
        jz L_44d49d
        mov ecx, dword ptr [esi + 0x168]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        mov edi, 0x5
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x168]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esi + 0x168]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_44d488
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_44d488:
        mov ecx, dword ptr [esi + 0x2c]
        add eax, 0x251
        add ecx, 0x20
        push ecx
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x3c
    L_44d49d:
        mov edx, dword ptr [esi + edi*4 + 0x154]
        push 0x3f800000
        jmp L_44d6e1
    L_44d4ae:
        mov eax, dword ptr [esi + 0x17c]
        mov edi, 0x6
        cmp eax, edi
        jz L_44d51b
        mov ecx, dword ptr [esi + 0x16c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x16c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_44d500
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_44d500:
        mov edx, dword ptr [esi + 0x2c]
        add eax, 0x251
        add edx, 0x20
        push edx
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        push esi
        call dword ptr [node_init_434540]
        add esp, 0x34
    L_44d51b:
        mov eax, dword ptr [esi + 0x58]
        test ah, 0x40
        jz L_44d543
        mov eax, dword ptr [esi + 0x16c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x17c], edi
        jmp L_44d80d
    L_44d543:
        mov edx, dword ptr [esi + 0x16c]
        push 0x3f800000
        jmp L_44d6e1
    L_44d553:
        mov eax, dword ptr [esi + 0x17c]
        cmp eax, 0x3
        jz L_44d5e3
        cmp eax, 0x4
        jz L_44d5e3
        push esi
        call dword ptr [release_target_effects_433f10]
        add esp, 0x4
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_44d581
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_44d581:
        sub eax, 0x0
        jz L_44d590
        dec eax
        jnz L_44d595
        mov edi, 0x4
        jmp L_44d595
    L_44d590:
        mov edi, 0x3
    L_44d595:
        mov ecx, dword ptr [esi + edi*4 + 0x154]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + edi*4 + 0x154]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0x17c], edi
        add edx, 0x20
        push edx
        push 0x253
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
    L_44d5e3:
        mov eax, dword ptr [esi + edi*4 + 0x154]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push eax
        push ecx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x17c], edi
        jmp L_44d80d
    L_44d607:
        fld dword ptr [esi + 0x130]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_44d64a
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x40
        mov dword ptr [eax + 0xc], ecx
        mov edx, dword ptr [esi + 0x2c]
        push edx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        mov dword ptr [esi + 0x17c], edi
        jmp L_44d80d
    L_44d64a:
        fld dword ptr [esi + 0x130]
        fmul dword ptr ds:[0x55c574]
        mov eax, dword ptr [esi + 0x1c]
        fstp dword ptr [eax + 0x134]
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c4c4]
        mov dword ptr [esi + 0x17c], edi
        fsubr dword ptr [esi + 0x130]
        fstp dword ptr [esi + 0x130]
        jmp L_44d80d
    L_44d681:
        mov eax, dword ptr [esi + 0x17c]
        mov edi, 0x9
        cmp eax, edi
        jz L_44d6d6
        jmp L_44d6a1
    L_44d692:
        mov eax, dword ptr [esi + 0x17c]
        mov edi, 0x9
        cmp eax, edi
        jz L_44d6d6
    L_44d6a1:
        mov ecx, dword ptr [esi + 0x178]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x178]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_44d6d6:
        mov edx, dword ptr [esi + 0x178]
        push 0x3fa66666
    L_44d6e1:
        mov eax, dword ptr [esi + 0x1c]
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
    L_44d6ee:
        mov dword ptr [esi + 0x17c], edi
        jmp L_44d80d
    L_44d6f9:
        cmp ebp, 0x21b
        jz L_44d753
        cmp ebp, 0x31c
        jnz L_44d80d
        mov ecx, dword ptr [esp + 0x78]
        fild dword ptr [ecx]
        fcom dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x41
        jnz L_44d747
        fcomp dword ptr ds:[0x55c404]
        fnstsw ax
        test ah, 0x41
        jnz L_44d73a
        mov eax, 0x2
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_44d73a:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_44d747:
        fstp st
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_44d753:
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0xd0
        push edx
        call dword ptr [list_first]
        mov ebx, eax
        add esp, 0x4
        test ebx, ebx
        jz L_44d80d
        mov edx, dword ptr [esi + 0x1c]
        lea eax, dword ptr [esp + 0x14]
        lea ecx, dword ptr [esp + 0x28]
        push eax
        push ecx
        push 0x563c24
        push edx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_44d80d
        mov eax, dword ptr [esp + 0x58]
        mov ecx, dword ptr [esp + 0x5c]
        mov edx, dword ptr [esp + 0x60]
        mov dword ptr [esp + 0x1c], eax
        mov eax, dword ptr [esi + 0xe4]
        mov dword ptr [esp + 0x20], ecx
        test eax, eax
        mov dword ptr [esp + 0x24], edx
        jnz L_44d80d
        push esi
        call dword ptr [field_dc_get_434d20]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jnz L_44d7f3
        push esi
        call dword ptr [list_max_f14_439320]
        add esp, 0x4
        test eax, eax
        jz L_44d7f3
        cmp dword ptr [eax + 0xc], 0x2c
        jnz L_44d7f3
        add eax, 0x1c
        test eax, eax
        jz L_44d7f3
        mov edx, dword ptr [ebx + 0xcc]
        lea ecx, dword ptr [esp + 0x1c]
        push ecx
        push eax
        push 0x23c
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_44d7f3:
        mov ecx, dword ptr [ebx + 0xcc]
        lea eax, dword ptr [esp + 0x1c]
        push eax
        push edi
        push 0x23b
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_44d80d:
        mov eax, dword ptr [esp + 0x78]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x88]
        mov edx, esp
        mov dword ptr [edx], ebp
        mov dword ptr [edx + 0x4], eax
        mov eax, dword ptr [esp + 0x78]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x7c]
        push edx
        push eax
        call dword ptr [bug_message_431da0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    }
}
RE_HOOK(0x44cdc0, entry_96_message_44cdc0, "8b 4c 24 04 83 ec 58");

// Nachrichtenfunktion des Tabelleneintrags 0x97 (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. orient_quat_update_44ec70, cast_vector_set_4942c0, vec3_dist_sq_53c960, sqrt_guarded_53c9f0;
// Texte "Export/Pows/tanker.pow", "erupt_00564f50  ; s_attack1"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus
// dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x44dd00
__declspec(naked) int __cdecl entry_97_message_44dd00(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x64
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x7c]
        cmp eax, 0x21b
        push edi
        ja L_44eb82
        jz L_44eaf1
        dec eax
        jz L_44e540
        sub eax, 0x212
        jz L_44e4ff
        mov ebx, 0x2
        sub eax, ebx
        jnz L_44ebab
        mov eax, dword ptr [esi + 0x60]
        mov ebp, 0x1
        cmp eax, ebx
        jnz L_44dd54
        mov dword ptr [esi + 0x60], ebp
    L_44dd54:
        push esi
        call dword ptr [orient_quat_update_44ec70]
        mov ecx, dword ptr [esi + 0x104]
        add esp, 0x4
        test ecx, ecx
        jz L_44dd81
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [edx + 0xc4]
        test eax, eax
        jz L_44dd81
        add eax, 0x54
        push eax
        push ecx
        call dword ptr [cast_vector_set_4942c0]
        add esp, 0x8
    L_44dd81:
        mov eax, dword ptr [esi + 0x2c]
        mov edi, dword ptr [esi + 0x184]
        mov eax, dword ptr [eax + 0xc4]
        lea ecx, dword ptr [eax + 0x1c]
        add eax, 0x28
        push ecx
        push eax
        call dword ptr [vec3_dist_sq_53c960]
        fstp dword ptr [esp + 0x4]
        add esp, 0x4
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x14]
        add esp, 0x4
        call dword ptr [frame_rate_avg]
        fmul dword ptr [esp + 0x10]
        mov edx, dword ptr [esi + 0x58]
        mov eax, dword ptr [esi + 0x60]
        and edx, 0xfffdffff
        cmp eax, 0x12
        mov dword ptr [esi + 0x58], edx
        fstp dword ptr [esp + 0x10]
        jz L_44ddf1
        cmp eax, 0x13
        jz L_44ddf1
        cmp dword ptr [esi + 0x190], ebp
        jnz L_44ddf1
        push esi
        mov dword ptr [esi + 0x190], 0x0
        call dword ptr [copy_vec_434960]
        add esp, 0x4
    L_44ddf1:
        mov eax, dword ptr [esi + 0x60]
        cmp eax, ebp
        jz L_44de05
        cmp eax, ebx
        jz L_44de05
        cmp eax, 0x6
        jnz L_44dea7
    L_44de05:
        mov ecx, dword ptr [esi + 0x194]
        test ecx, ecx
        jz L_44dea7
        mov eax, dword ptr [esi + 0x184]
        cmp eax, 0x9
        jz L_44de8d
        cmp eax, 0x5
        mov dword ptr [esp + 0x10], 0x0
        jnz L_44de4b
        mov eax, dword ptr [esi + 0x168]
        fld dword ptr ds:[0x55c5c4]
        lea edx, dword ptr [eax + eax*4]
        mov eax, dword ptr [esi + 0x1c]
        mov ecx, dword ptr [eax + 0xe0]
        fsub dword ptr [ecx + edx*4 + 0x8]
        fstp dword ptr [esp + 0x10]
    L_44de4b:
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esi + 0x178]
        mov ecx, dword ptr [esi + 0x1c]
        push edx
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x178]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3fc00000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        mov dword ptr [esi + 0x18c], 0x0
    L_44de8d:
        mov eax, dword ptr [esi + 0x58]
        mov dword ptr [esi + 0x184], 0x9
        or eax, 0x20000
        mov dword ptr [esi + 0x58], eax
        jmp L_44ebab
    L_44dea7:
        mov ecx, dword ptr [esi + 0x148]
        mov edx, dword ptr [esp + 0x10]
        dec eax
        mov dword ptr [esi + 0x14c], ecx
        cmp eax, 0x12
        mov dword ptr [esi + 0x148], edx
        ja L_44e4f4
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_44ec5c]
        cmp ecx, 0
        je L_44ded6
        cmp ecx, 1
        je L_44e10e
        cmp ecx, 2
        je L_44e059
        cmp ecx, 3
        je L_44e3f4
        cmp ecx, 4
        je L_44e47a
        cmp ecx, 5
        je L_44e361
        cmp ecx, 6
        je L_44e1d5
        cmp ecx, 7
        je L_44e29b
        cmp ecx, 8
        je L_44e4f4
        int 3  // Sprungtabelle 0x44ec38 (9 Einträge), ecx vorher geprüft
    L_44ded6:
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_44dfb6
        mov eax, dword ptr [esi + 0x198]
        sub eax, 0x0
        jz L_44df5a
        dec eax
        jnz L_44e4f4
        mov eax, dword ptr [esi + 0x184]
        mov edi, 0xb
        cmp eax, edi
        jz L_44df41
        mov edx, dword ptr [esi + 0x180]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x180]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_44df41:
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c5c0]
        mov eax, dword ptr [esi + 0x180]
        push ecx
        fstp dword ptr [esp]
        jmp L_44e4e7
    L_44df5a:
        mov eax, dword ptr [esi + 0x184]
        mov edi, 0xa
        cmp eax, edi
        jz L_44df9d
        mov edx, dword ptr [esi + 0x17c]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x17c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebp
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_44df9d:
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c33c]
        mov eax, dword ptr [esi + 0x17c]
        push ecx
        fstp dword ptr [esp]
        jmp L_44e4e7
    L_44dfb6:
        mov eax, dword ptr [esi + 0x184]
        mov edi, 0x4
        cmp eax, edi
        mov dword ptr [esi + 0x198], ebp
        jz L_44e036
        mov edx, dword ptr [esi + 0x164]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebp
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [esi + 0x164]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0xf
        idiv ecx
        cmp edx, ebp
        ja L_44e01e
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        push 0x25d
        jmp L_44e02e
    L_44e01e:
        cmp edx, ebx
        jnz L_44e036
        mov eax, dword ptr [esi + 0x2c]
        add eax, 0x20
        push eax
        push 0x25e
    L_44e02e:
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_44e036:
        mov ecx, dword ptr [esi + 0x164]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ecx
        push edx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x184], edi
        jmp L_44ebab
    L_44e059:
        mov eax, dword ptr [esi + 0x184]
        test eax, eax
        jz L_44e104
        mov eax, dword ptr [esi + 0x154]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x154]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x2c]
        mov dword ptr [esp + 0x70], ebp
        mov dword ptr [esp + 0x6c], 0x40a00000
        mov dword ptr [esp + 0x68], 0x3f800000
        mov dword ptr [esp + 0x74], 0x42c80000
        mov dword ptr [esp + 0x78], 0x32
        fld dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [eax + 0x24]
        add esp, 0x28
        xor edi, edi
        fstp dword ptr [esp + 0x38]
        fld dword ptr [eax + 0x28]
        lea ecx, dword ptr [esp + 0x34]
        push edi
        push ecx
        push 0x637
        fstp dword ptr [esp + 0x48]
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        push 0x25c
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0x18
    L_44e104:
        push 0x3f000000
        jmp L_44e4e0
    L_44e10e:
        mov eax, dword ptr [esi + 0x194]
        sub eax, 0x0
        jz L_44e179
        sub eax, ebx
        jnz L_44e4f4
        mov eax, dword ptr [esi + 0x184]
        mov edi, 0x6
        cmp eax, edi
        jz L_44e4f4
        mov edx, dword ptr [esi + 0x16c]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x16c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3fc00000
        push ebp
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        mov dword ptr [esi + 0x18c], ebp
        mov dword ptr [esi + 0x184], edi
        jmp L_44ebab
    L_44e179:
        mov eax, dword ptr [esi + 0x168]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        mov edi, 0x5
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x168]
        mov eax, dword ptr [esi + 0x1c]
        push 0x40800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0x194], ebp
        add ecx, 0x20
        push ecx
        push 0x25e
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
        mov dword ptr [esi + 0x184], edi
        jmp L_44ebab
    L_44e1d5:
        mov eax, dword ptr [esi + 0x194]
        sub eax, 0x0
        jz L_44e250
        sub eax, ebx
        jnz L_44e4f4
        mov eax, dword ptr [esi + 0x184]
        mov edi, 0x8
        cmp eax, edi
        jz L_44e4f4
        mov edx, dword ptr [esi + 0x174]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x174]
        mov edx, dword ptr [esi + 0x1c]
        push 0x40000000
        push ebp
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        push 0x3fa00000
        push 0x3f5f66f3
        push esi
        call dword ptr [rotate_set_434880]
        add esp, 0x34
        mov dword ptr [esi + 0x190], ebp
        mov dword ptr [esi + 0x184], edi
        jmp L_44ebab
    L_44e250:
        mov eax, dword ptr [esi + 0x168]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        mov edi, 0x5
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x168]
        mov eax, dword ptr [esi + 0x1c]
        push 0x40800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        mov dword ptr [esi + 0x194], ebp
        mov dword ptr [esi + 0x184], edi
        jmp L_44ebab
    L_44e29b:
        mov eax, dword ptr [esi + 0x194]
        sub eax, 0x0
        jz L_44e316
        sub eax, ebx
        jnz L_44e4f4
        mov eax, dword ptr [esi + 0x184]
        mov edi, 0x7
        cmp eax, edi
        jz L_44e4f4
        mov ecx, dword ptr [esi + 0x170]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x170]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x40000000
        push ebp
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        push 0x3fa00000
        push 0xbf5f66f3
        push esi
        call dword ptr [rotate_set_434880]
        add esp, 0x34
        mov dword ptr [esi + 0x190], ebp
        mov dword ptr [esi + 0x184], edi
        jmp L_44ebab
    L_44e316:
        mov edx, dword ptr [esi + 0x168]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        mov edi, 0x5
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x168]
        mov edx, dword ptr [esi + 0x1c]
        push 0x40800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        mov dword ptr [esi + 0x194], ebp
        mov dword ptr [esi + 0x184], edi
        jmp L_44ebab
    L_44e361:
        test byte ptr [esi + 0x188], bl
        jnz L_44e4f4
        push esi
        call dword ptr [release_target_effects_433f10]
        mov eax, dword ptr [esi + 0x2c]
        mov edx, dword ptr ds:[0x5d20fc]
        add esp, 0x4
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        push 0x5b188c
        push ecx
        fld dword ptr [ecx + 0x10]
        fsub dword ptr ds:[0x55c354]
        fstp dword ptr [esp]
        push eax
        push edx
        call dword ptr [net_object_add_489930]
        add esp, 0x10
        mov dword ptr [esi + 0x1bc], eax
        test eax, eax
        jz L_44e3bc
        mov eax, dword ptr ds:[0x5d20fc]
        push eax
        call dword ptr [tree_rebuild_4897a0]
        add esp, 0x4
    L_44e3bc:
        mov ecx, dword ptr [esi + 0x2c]
        add ecx, 0x20
        push ecx
        push 0x25a
        call dword ptr [sound_play_slot_plain_4f4870]
        push esi
        call dword ptr [tanker_explode_44ef90]
        mov eax, dword ptr [esi + 0x188]
        add esp, 0xc
        or eax, ebx
        mov edi, 0xc
        mov dword ptr [esi + 0x188], eax
        mov dword ptr [esi + 0x184], edi
        jmp L_44ebab
    L_44e3f4:
        mov eax, dword ptr [esi + 0x184]
        mov edi, ebx
        cmp eax, ebx
        jz L_44e457
        mov edx, dword ptr [esi + 0x15c]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x15c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebp
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_44e442
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_44e442:
        mov ecx, dword ptr [esi + 0x2c]
        add eax, 0x261
        add ecx, 0x20
        push ecx
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
    L_44e457:
        mov edx, dword ptr [esi + 0x15c]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x184], edi
        jmp L_44ebab
    L_44e47a:
        cmp dword ptr [esi + 0x184], ebx
        jz L_44e4db
        mov ecx, dword ptr [esi + 0x15c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        mov edi, ebx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x15c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ebp
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_44e4c6
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_44e4c6:
        mov edx, dword ptr [esi + 0x2c]
        add eax, 0x261
        add edx, 0x20
        push edx
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
    L_44e4db:
        push 0x3f800000
    L_44e4e0:
        mov eax, dword ptr [esi + edi*4 + 0x154]
    L_44e4e7:
        mov ecx, dword ptr [esi + 0x1c]
        push eax
        push ecx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
    L_44e4f4:
        mov dword ptr [esi + 0x184], edi
        jmp L_44ebab
    L_44e4ff:
        mov edx, dword ptr [esp + 0x88]
        push ecx
        push edx
        push esi
        call dword ptr [unit_tick_433970]
        mov eax, dword ptr [esi + 0x18c]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_44ebab
        mov eax, dword ptr [esi + 0x2c]
        push 0x0
        push 0x0
        push 0x21b
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_44ebab
    L_44e540:
        mov eax, dword ptr [esp + 0x84]
        push ecx
        mov dword ptr [esi + 0x2c], eax
        lea edx, dword ptr [esp + 0x18]
        fld dword ptr [eax + 0xa4]
        fmul dword ptr ds:[0x55c32c]
        fstp dword ptr [esp]
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56503c
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x44]
        add esp, 0x10
        rep stosd
        mov eax, dword ptr [esp + 0x88]
        push 0x0
        add eax, 0x8
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x3f800000
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x38], ecx
        lea ecx, dword ptr [esp + 0x38]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x40], edx
        mov edx, dword ptr [esp + 0x1c]
        mov eax, dword ptr [eax + 0x8]
        push 0x0
        mov dword ptr [esp + 0x48], eax
        push 0x0
        fld dword ptr [esp + 0x4c]
        fadd dword ptr ds:[0x55c58c]
        push edx
        mov dword ptr [esp + 0x64], 0x3f800000
        fstp dword ptr [esp + 0x50]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        lea ebp, dword ptr [esi + 0x154]
        add esp, 0x18
        mov dword ptr [esp + 0x10], eax
        mov edi, 0x564fc4
        mov ebx, ebp
    L_44e602:
        mov eax, dword ptr [edi]
        mov ecx, dword ptr [esp + 0x10]
        push eax
        push ecx
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [ebx], eax
        add edi, 0x4
        add esp, 0x8
        add ebx, 0x4
        cmp edi, 0x564ff4
        jl L_44e602
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x4
        test eax, eax
        jz L_44e64b
        mov edx, dword ptr [esp + 0x10]
        push eax
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esi + 0x2c]
        add eax, 0x30
        push eax
        call dword ptr [list_push_back]
        add esp, 0x8
    L_44e64b:
        mov ecx, dword ptr [esp + 0x88]
        mov eax, dword ptr [ecx + 0x38]
        cmp eax, 0x3
        mov dword ptr [esi + 0x18], eax
        jnc L_44e661
        test eax, eax
        ja L_44e668
    L_44e661:
        mov dword ptr [esi + 0x18], 0x1
    L_44e668:
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [edx + 0xc4]
        mov ecx, dword ptr [eax + 0x58]
        fld dword ptr [eax + 0x54]
        push ecx
        push ecx
        fchs
        fstp dword ptr [esp]
        call dword ptr [fpu_atan2]
        fadd dword ptr ds:[0x55c338]
        mov edx, dword ptr [esp + 0x80]
        xor ebx, ebx
        push ebx
        push ebx
        push 0x216
        push edx
        fstp dword ptr [esp + 0x2c]
        call dword ptr [input_dispatch]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c308]
        mov dword ptr [esi + 0x1c], eax
        mov dword ptr [eax + 0x24], ebx
        mov eax, dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 0x2c]
        mov edi, dword ptr [esp + 0x2c]
        mov dword ptr [eax + 0x28], ebx
        push edi
        call dword ptr [fpu_sin]
        mov ecx, dword ptr [esi + 0x1c]
        push edi
        fstp dword ptr [ecx + 0x2c]
        call dword ptr [fpu_cos]
        mov edx, dword ptr [esi + 0x1c]
        add esp, 0x20
        xor edi, edi
        mov ebx, ebp
        fstp dword ptr [edx + 0x30]
        mov eax, dword ptr [esi + 0x2c]
        mov edx, dword ptr [esi + 0x1c]
        add edx, 0x18
        mov dword ptr [esp + 0x14], esi
        mov ecx, dword ptr [eax + 0xc4]
        add ecx, 0x1c
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esi + 0x1c]
        mov dword ptr [edx + 0x34], 0x3f800000
        mov eax, dword ptr [esi + 0x1c]
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x8000000
        xor ebp, ebp
        mov dword ptr [eax + 0xc], ecx
        mov eax, dword ptr [esi + 0x1c]
        mov dword ptr [eax + 0xcc], 0x42480000
    L_44e72e:
        mov edx, dword ptr [ebx]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], edi
        push ecx
        push 0x44dad0
        push edx
        push ebp
        push eax
        call dword ptr [event_insert_type_field_5421a0]
        add esp, 0x14
        inc edi
        add ebx, 0x4
        cmp edi, 0xc
        jc L_44e72e
        mov edx, dword ptr [esi + 0x158]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], 0xd
        push ecx
        push 0x44dad0
        push edx
        push ebp
        push 0x41a00000
        push eax
        call dword ptr [event_insert_scaled_542160]
        mov edx, dword ptr [esi + 0x158]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], 0xe
        push ecx
        push 0x44dad0
        push edx
        push ebp
        push 0x42540000
        push eax
        call dword ptr [event_insert_scaled_542160]
        mov edx, dword ptr [esi + 0x170]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x48], 0xf
        push ecx
        push 0x44dad0
        push edx
        push ebp
        push 0x42960000
        push eax
        call dword ptr [event_insert_scaled_542160]
        mov edx, dword ptr [esi + 0x174]
        mov eax, dword ptr [esi + 0x1c]
        add esp, 0x48
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], 0x10
        push ecx
        push 0x44dad0
        push edx
        push ebp
        push 0x42960000
        push eax
        call dword ptr [event_insert_scaled_542160]
        mov edx, dword ptr [esi + 0x174]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x2c]
        mov edi, 0x11
        push ecx
        push 0x44dad0
        push edx
        push ebp
        push 0x41d00000
        push eax
        mov dword ptr [esp + 0x48], edi
        call dword ptr [event_insert_scaled_542160]
        mov edx, dword ptr [esi + 0x174]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x48], edi
        push ecx
        push 0x44dad0
        push edx
        push ebp
        push 0x42100000
        push eax
        call dword ptr [event_insert_scaled_542160]
        mov edx, dword ptr [esi + 0x174]
        mov eax, dword ptr [esi + 0x1c]
        add esp, 0x48
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], edi
        push ecx
        push 0x44dad0
        push edx
        push ebp
        push 0x42700000
        push eax
        call dword ptr [event_insert_scaled_542160]
        mov dword ptr [esp + 0x30], edi
        mov edx, dword ptr [esi + 0x174]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x2c]
        push ecx
        push 0x44dad0
        push edx
        push ebp
        push 0x42840000
        push eax
        call dword ptr [event_insert_scaled_542160]
        mov edx, dword ptr [esi + 0x170]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x48], edi
        push ecx
        push 0x44dad0
        push edx
        push ebp
        push 0x41e80000
        push eax
        call dword ptr [event_insert_scaled_542160]
        mov edx, dword ptr [esi + 0x170]
        mov eax, dword ptr [esi + 0x1c]
        add esp, 0x48
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], edi
        push ecx
        push 0x44dad0
        push edx
        push ebp
        push 0x42100000
        push eax
        call dword ptr [event_insert_scaled_542160]
        mov edx, dword ptr [esi + 0x170]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], edi
        push ecx
        push 0x44dad0
        push edx
        push ebp
        push 0x421c0000
        push eax
        call dword ptr [event_insert_scaled_542160]
        mov edx, dword ptr [esi + 0x170]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x48], edi
        push ecx
        push 0x44dad0
        push edx
        push ebp
        push 0x422c0000
        push eax
        call dword ptr [event_insert_scaled_542160]
        mov edx, dword ptr [esi + 0x17c]
        mov eax, dword ptr [esi + 0x1c]
        add esp, 0x48
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], edi
        push ecx
        push 0x44dad0
        push edx
        push ebp
        push 0x41c00000
        push eax
        call dword ptr [event_insert_scaled_542160]
        mov edx, dword ptr [esi + 0x17c]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], edi
        push ecx
        push 0x44dad0
        push edx
        push ebp
        push 0x42040000
        push eax
        call dword ptr [event_insert_scaled_542160]
        lea ecx, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x48], edi
        push ecx
        mov edx, dword ptr [esi + 0x17c]
        mov eax, dword ptr [esi + 0x1c]
        push 0x44dad0
        push edx
        push ebp
        push 0x42180000
        push eax
        call dword ptr [event_insert_scaled_542160]
        mov edx, dword ptr [esi + 0x17c]
        mov eax, dword ptr [esi + 0x1c]
        add esp, 0x48
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], edi
        push ecx
        push 0x44dad0
        push edx
        push ebp
        push 0x42240000
        push eax
        call dword ptr [event_insert_scaled_542160]
        add esp, 0x18
        push ebp
        push ebp
        push 0x122
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        lea ecx, dword ptr [esi + 0x8]
        add eax, 0x1ec
        mov edx, 0x3
    L_44e9de:
        mov dword ptr [ecx], eax
        add ecx, 0x4
        add eax, 0x8
        dec edx
        jnz L_44e9de
        mov ecx, dword ptr [esp + 0x78]
        push ecx
        push esi
        push esi
        call dword ptr [state_reset_433750]
        mov edi, dword ptr [esi + 0x2c]
        add esp, 0xc
        mov dword ptr [esi + 0x188], ebp
        mov dword ptr [esi + 0x184], 0xc
        mov dword ptr [esi + 0x194], ebp
        mov dword ptr [esi + 0x198], 0x1
        mov dword ptr [esi + 0x18c], ebp
        mov dword ptr [esi + 0x190], ebp
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [edi + 0x1c]
        mov eax, dword ptr [eax + 0xa0]
        mov dword ptr [esp + 0x14], 0x0
        mov dword ptr [esp + 0x18], 0xbf800000
        lea edx, dword ptr [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        mov ecx, dword ptr [eax + edx*4 + 0x48]
        lea edx, dword ptr [esp + 0x14]
        mov dword ptr [edi + 0x88], ecx
        mov eax, dword ptr [esi + 0x2c]
        push edx
        push ebp
        fld dword ptr [eax + 0xa4]
        fmul dword ptr ds:[0x55c584]
        push ebp
        push ebp
        push ebp
        push 0x3f000000
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x1f3
        push ecx
        push 0x2
        call dword ptr [entry_create_493ca0]
        mov ecx, dword ptr [esi + 0x1c]
        mov dword ptr [esi + 0x104], eax
        lea edx, dword ptr [esp + 0x3c]
        lea eax, dword ptr [esp + 0x5c]
        push edx
        push eax
        push 0x563c90
        push ecx
        mov dword ptr [esi + 0x1a0], ebp
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x38
        test eax, eax
        jz L_44eae6
        mov eax, dword ptr [esp + 0x68]
        mov edx, dword ptr [esp + 0x64]
        mov ecx, dword ptr [esp + 0x6c]
        mov dword ptr [esp + 0x20], eax
        mov eax, dword ptr [esi + 0x1c]
        mov dword ptr [esp + 0x1c], edx
        lea edx, dword ptr [esp + 0x1c]
        add eax, 0x18
        push edx
        push eax
        mov dword ptr [esp + 0x2c], ecx
        call dword ptr [vec3_distance_53c990]
        fstp dword ptr [esi + 0x1b8]
        add esp, 0x8
    L_44eae6:
        mov dword ptr [esi + 0x1bc], ebp
        jmp L_44ebab
    L_44eaf1:
        mov ecx, dword ptr [esi + 0x2c]
        add ecx, 0xd0
        push ecx
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_44ebab
        mov ecx, dword ptr [esi + 0x1c]
        lea edx, dword ptr [esp + 0x14]
        lea eax, dword ptr [esp + 0x34]
        push edx
        push eax
        push 0x563c24
        push ecx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_44ebab
        fld dword ptr [esp + 0x44]
        fchs
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x48]
        mov edx, dword ptr [esp + 0x64]
        mov eax, dword ptr [esp + 0x68]
        mov ecx, dword ptr [esp + 0x6c]
        mov dword ptr [esp + 0x28], edx
        fchs
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x4c]
        fchs
        mov dword ptr [esp + 0x2c], eax
        lea edx, dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x24]
        lea eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x30], ecx
        mov ecx, dword ptr [edi + 0xcc]
        push edx
        push eax
        push 0x23c
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_44ebab
    L_44eb82:
        sub eax, 0x31c
        jz L_44ebed
        sub eax, 0x44
        jnz L_44ebab
        mov eax, dword ptr [esi + 0x1a0]
        test eax, eax
        jz L_44ebab
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        mov dword ptr [esi + 0x1a0], 0x0
    L_44ebab:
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
        call dword ptr [bug_message_431da0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    L_44ebed:
        mov eax, dword ptr [esp + 0x84]
        fild dword ptr [eax]
        fcom dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, 0x41
        jnz L_44ec2a
        fcomp dword ptr ds:[0x55c4e4]
        fnstsw ax
        test ah, 0x41
        jnz L_44ec1d
        mov eax, 0x2
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    L_44ec1d:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    L_44ec2a:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        fstp st
        pop ebx
        add esp, 0x64
        ret
    }
}
RE_HOOK(0x44dd00, entry_97_message_44dd00, "8b 4c 24 04 83 ec 64");

// Nachrichtenfunktion des Tabelleneintrags 0x92 (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. unit_tick_433970, sub_402450, file_load_dispatch_wrapper_545d20, global_5b7f14_get; Texte
// "Export/Pows/cwarm.pow"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und
// Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x44fc80
__declspec(naked) int __cdecl entry_92_message_44fc80(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x2c
        push ebx
        mov ebx, dword ptr [esp + 0x3c]
        push ebp
        mov ebp, dword ptr [esp + 0x38]
        push esi
        cmp ebx, 0x215
        mov eax, dword ptr [ebp + 0x2c]
        push edi
        mov esi, dword ptr [eax + 0x8]
        ja L_450782
        jz L_44ffa4
        mov eax, ebx
        dec eax
        jz L_44fccb
        sub eax, 0x212
        jnz L_450831
        mov ecx, dword ptr [esp + 0x50]
        push ebp
        push ecx
        push esi
        call dword ptr [unit_tick_433970]
        add esp, 0xc
        jmp L_450831
    L_44fccb:
        mov eax, dword ptr [esp + 0x4c]
        mov dword ptr [esi + 0x2c], eax
        mov edx, dword ptr [eax + 0xa4]
        lea eax, dword ptr [esp + 0x14]
        push edx
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x5650c8
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x2c]
        add esp, 0x10
        rep stosd
        mov ecx, dword ptr [esp + 0x50]
        push 0x0
        add ecx, 0x8
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x34], 0x3f800000
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x20], edx
        lea edx, dword ptr [esp + 0x20]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x28], eax
        mov eax, dword ptr [esp + 0x1c]
        mov ecx, dword ptr [ecx + 0x8]
        push 0x0
        mov dword ptr [esp + 0x30], ecx
        push 0x0
        fld dword ptr [esp + 0x34]
        fadd dword ptr ds:[0x55c58c]
        push eax
        mov dword ptr [esp + 0x4c], 0x3f800000
        fstp dword ptr [esp + 0x38]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        lea ebp, dword ptr [esi + 0x154]
        add esp, 0x18
        mov dword ptr [esp + 0x10], eax
        mov edi, 0x565090
        mov ebx, ebp
    L_44fd7e:
        mov ecx, dword ptr [edi]
        mov edx, dword ptr [esp + 0x10]
        push ecx
        push edx
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [ebx], eax
        add edi, 0x4
        add esp, 0x8
        add ebx, 0x4
        cmp edi, 0x5650c8
        jl L_44fd7e
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        xor ebx, ebx
        add esp, 0x4
        cmp eax, ebx
        jz L_44fdc9
        mov ecx, dword ptr [esp + 0x10]
        push eax
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x30
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_44fdc9:
        mov eax, dword ptr [esp + 0x50]
        mov eax, dword ptr [eax + 0x38]
        cmp eax, 0x3
        mov dword ptr [esi + 0x18], eax
        jnc L_44fddc
        cmp eax, ebx
        ja L_44fde3
    L_44fddc:
        mov dword ptr [esi + 0x18], 0x1
    L_44fde3:
        mov ecx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [ecx + 0xc4]
        mov edx, dword ptr [eax + 0x58]
        fld dword ptr [eax + 0x54]
        push edx
        push ecx
        fchs
        fstp dword ptr [esp]
        call dword ptr [fpu_atan2]
        fadd dword ptr ds:[0x55c338]
        mov eax, dword ptr [esp + 0x48]
        push ebx
        push ebx
        push 0x216
        push eax
        fstp dword ptr [esp + 0x2c]
        call dword ptr [input_dispatch]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c308]
        mov dword ptr [esi + 0x1c], eax
        mov dword ptr [eax + 0x24], ebx
        mov ecx, dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 0x2c]
        mov edi, dword ptr [esp + 0x2c]
        mov dword ptr [ecx + 0x28], ebx
        push edi
        call dword ptr [fpu_sin]
        mov edx, dword ptr [esi + 0x1c]
        push edi
        fstp dword ptr [edx + 0x2c]
        call dword ptr [fpu_cos]
        mov eax, dword ptr [esi + 0x1c]
        add esp, 0x20
        mov dword ptr [esp + 0x14], esi
        mov ebx, ebp
        fstp dword ptr [eax + 0x30]
        mov ecx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [esi + 0x1c]
        add eax, 0x18
        mov edx, dword ptr [ecx + 0xc4]
        add edx, 0x1c
        xor edi, edi
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esi + 0x1c]
        mov dword ptr [eax + 0x34], 0x3f800000
    L_44fe86:
        mov edx, dword ptr [ebx]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], edi
        push ecx
        push 0x44fad0
        push edx
        push 0x0
        push eax
        call dword ptr [event_insert_type_field_5421a0]
        add esp, 0x14
        inc edi
        add ebx, 0x4
        cmp edi, 0xe
        jc L_44fe86
        mov edx, dword ptr [esi + 0x160]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x14]
        mov edi, 0xf
        push ecx
        push 0x44fad0
        push edx
        push 0x0
        push 0x40e00000
        push eax
        mov dword ptr [esp + 0x30], edi
        call dword ptr [event_insert_scaled_542160]
        mov edx, dword ptr [esi + 0x180]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], edi
        push ecx
        push 0x44fad0
        push edx
        push 0x0
        push 0x41100000
        push eax
        call dword ptr [event_insert_scaled_542160]
        add esp, 0x30
        push 0x0
        push 0x0
        push 0x122
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        lea ecx, dword ptr [esi + 0x8]
        add eax, 0x174
        mov edx, 0x3
    L_44ff24:
        mov dword ptr [ecx], eax
        add ecx, 0x4
        add eax, 0x8
        dec edx
        jnz L_44ff24
        mov ecx, dword ptr [esp + 0x40]
        push ecx
        push esi
        push esi
        call dword ptr [state_reset_433750]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0xc
        lea edx, dword ptr [esp + 0x14]
        mov dword ptr [esi + 0x18c], 0xe
        push edx
        mov dword ptr [esp + 0x18], 0x0
        mov dword ptr [esp + 0x1c], 0xbf800000
        push 0x0
        fld dword ptr [eax + 0xa4]
        fmul dword ptr ds:[0x55c584]
        push 0x0
        push 0x0
        push 0x0
        push 0x3e99999a
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x1f3
        push ecx
        push 0x2
        call dword ptr [entry_create_493ca0]
        mov ebp, dword ptr [esp + 0x68]
        mov ebx, dword ptr [esp + 0x70]
        add esp, 0x28
        mov dword ptr [esi + 0x104], eax
        jmp L_450831
    L_44ffa4:
        push esi
        call dword ptr [orient_and_glow_4340e0]
        mov ecx, dword ptr [esi + 0x104]
        add esp, 0x4
        test ecx, ecx
        jz L_44ffd1
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [edx + 0xc4]
        test eax, eax
        jz L_44ffd1
        add eax, 0x54
        push eax
        push ecx
        call dword ptr [cast_vector_set_4942c0]
        add esp, 0x8
    L_44ffd1:
        mov eax, dword ptr [esi + 0x2c]
        mov edi, dword ptr [esi + 0x18c]
        mov eax, dword ptr [eax + 0xc4]
        lea ecx, dword ptr [eax + 0x1c]
        add eax, 0x28
        push ecx
        push eax
        call dword ptr [vec3_dist_sq_53c960]
        fstp dword ptr [esp + 0x4]
        add esp, 0x4
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x44]
        add esp, 0x4
        call dword ptr [frame_rate_avg]
        fmul dword ptr [esp + 0x40]
        mov edx, dword ptr [esi + 0x148]
        mov dword ptr [esi + 0x14c], edx
        fstp dword ptr [esp + 0x40]
        mov eax, dword ptr [esp + 0x40]
        mov dword ptr [esi + 0x148], eax
        mov eax, dword ptr [esi + 0x60]
        dec eax
        cmp eax, 0xb
        ja L_450777
        cmp eax, 0
        je L_450037
        cmp eax, 1
        je L_450153
        cmp eax, 2
        je L_450777
        cmp eax, 3
        je L_45030b
        cmp eax, 4
        je L_450777
        cmp eax, 5
        je L_450426
        cmp eax, 6
        je L_450777
        cmp eax, 7
        je L_450472
        cmp eax, 8
        je L_4504fb
        cmp eax, 9
        je L_450574
        cmp eax, 10
        je L_45062f
        cmp eax, 11
        je L_450708
        int 3  // Sprungtabelle 0x45085c (12 Einträge), eax vorher geprüft
    L_450037:
        mov eax, dword ptr [esi + 0x2c]
        fld dword ptr [eax + 0x90]
        fmul dword ptr ds:[0x55c588]
        mov ecx, dword ptr [eax + 0xc4]
        fstp dword ptr [ecx + 0x44]
        mov eax, dword ptr [esi + 0x2c]
        fld dword ptr [eax + 0xa0]
        fmul dword ptr ds:[0x55c3f4]
        mov edx, dword ptr [eax + 0xc4]
        fstp dword ptr [edx + 0x40]
        fld dword ptr [esp + 0x40]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4500e3
        mov eax, dword ptr [esi + 0x18c]
        xor edi, edi
        test eax, eax
        jz L_4500b7
        mov eax, dword ptr [esi + 0x154]
        mov ecx, dword ptr [esi + 0x1c]
        push edi
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x154]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push edi
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_4500b7:
        fld dword ptr [esp + 0x40]
        fmul dword ptr ds:[0x55c33c]
        mov edx, dword ptr [esi + 0x1c]
        push ecx
        mov ecx, dword ptr [esi + 0x154]
        fstp dword ptr [esp]
        push ecx
        push edx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x18c], edi
        jmp L_450831
    L_4500e3:
        cmp dword ptr [esi + 0x18c], 0x6
        jz L_450149
        mov eax, dword ptr [esi + 0x16c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        mov edi, 0x6
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esi + 0x16c]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x2c]
        add esp, 0x28
        add ecx, 0x20
        push ecx
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        idiv ecx
        add edx, 0x22c
        push edx
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_450149:
        push 0x3fcccccd
        jmp L_4506e9
    L_450153:
        mov eax, dword ptr [esi + 0x2c]
        fld dword ptr [eax + 0x90]
        fmul dword ptr ds:[0x55c4a0]
        mov ecx, dword ptr [eax + 0xc4]
        fstp dword ptr [ecx + 0x44]
        mov eax, dword ptr [esi + 0x2c]
        fld dword ptr [esp + 0x40]
        fcomp dword ptr ds:[0x55c324]
        mov edx, dword ptr [eax + 0xc4]
        mov eax, dword ptr [eax + 0xa0]
        mov dword ptr [edx + 0x40], eax
        fnstsw ax
        test ah, 0x41
        jnz L_450281
        fld dword ptr [esi + 0x7c]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_450212
        mov eax, dword ptr [esi + 0x18c]
        mov edi, 0xc
        cmp eax, edi
        jz L_4501e6
        mov ecx, dword ptr [esi + 0x184]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x184]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_4501e6:
        fld dword ptr [esp + 0x40]
        fmul dword ptr ds:[0x55c33c]
        mov edx, dword ptr [esi + 0x154]
        mov eax, dword ptr [esi + 0x1c]
        push ecx
        fstp dword ptr [esp]
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x18c], edi
        jmp L_450831
    L_450212:
        mov eax, dword ptr [esi + 0x18c]
        mov edi, 0x1
        cmp eax, edi
        jz L_450255
        mov ecx, dword ptr [esi + 0x158]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x158]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push edi
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_450255:
        fld dword ptr [esp + 0x40]
        fmul dword ptr ds:[0x55c33c]
        mov edx, dword ptr [esi + 0x158]
        mov eax, dword ptr [esi + 0x1c]
        push ecx
        fstp dword ptr [esp]
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x18c], edi
        jmp L_450831
    L_450281:
        mov eax, dword ptr [esi + 0x18c]
        mov edi, 0x6
        cmp eax, edi
        jz L_4502e8
        mov ecx, dword ptr [esi + 0x16c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x16c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x2c]
        add esp, 0x28
        add edx, 0x20
        push edx
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        idiv ecx
        add edx, 0x22c
        push edx
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_4502e8:
        mov edx, dword ptr [esi + 0x16c]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3fcccccd
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x18c], edi
        jmp L_450831
    L_45030b:
        mov eax, dword ptr [esi + 0x18c]
        cmp eax, 0x3
        jz L_45039a
        cmp eax, 0xb
        jz L_45039a
        call dword ptr [crt_rand_54e0bf]
        mov edi, eax
        and edi, 0x80000001
        jns L_450333
        dec edi
        or edi, 0xfffffffe
        inc edi
    L_450333:
        neg edi
        sbb edi, edi
        mov edx, dword ptr [esi + 0x1c]
        and edi, 0xfffffff8
        push 0x0
        add edi, 0xb
        mov ecx, dword ptr [esi + edi*4 + 0x154]
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + edi*4 + 0x154]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esi + 0x2c]
        add esp, 0x28
        add edx, 0x20
        push edx
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000003
        jns L_45038c
        dec eax
        or eax, 0xfffffffc
        inc eax
    L_45038c:
        add eax, 0x21b
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_45039a:
        mov eax, dword ptr [esi + 0x1c]
        mov dword ptr [esp + 0x18], 0x0
        mov eax, dword ptr [eax + 0x14]
        lea ecx, dword ptr [eax + eax*2]
        mov eax, dword ptr [esi + edi*4 + 0x154]
        shl ecx, 0x5
        lea edx, dword ptr [eax + eax*8]
        mov eax, dword ptr ds:[0x869d24]
        mov ecx, dword ptr [ecx + eax*1 + 0x2c]
        mov eax, 0xcccccccd
        mul dword ptr [ecx + edx*4 + 0x1c]
        shr edx, 0x7
        mov dword ptr [esp + 0x14], edx
        mov edx, dword ptr [esi + 0x2c]
        fild qword ptr [esp + 0x14]
        add edx, 0xd0
        push edx
        fmul dword ptr ds:[0x55c3d4]
        fstp dword ptr [esp + 0x44]
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_4506e4
        fld dword ptr [esp + 0x40]
        fmul dword ptr [eax + 0x90]
        mov eax, dword ptr [esi + edi*4 + 0x154]
        push ecx
        mov ecx, dword ptr [esi + 0x1c]
        fstp dword ptr [esp]
        push eax
        push ecx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x18c], edi
        jmp L_450831
    L_450426:
        cmp dword ptr [esi + 0x18c], 0x9
        jz L_4506e4
        mov ecx, dword ptr [esi + 0x178]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x178]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        mov edi, 0x9
        jmp L_4506e4
    L_450472:
        cmp dword ptr [esi + 0x18c], 0x2
        jz L_4506e4
        mov ecx, dword ptr [esi + 0x15c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x15c]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov al, byte ptr [esi + 0x58]
        mov edx, dword ptr [esi + 0x2c]
        add esp, 0x28
        mov edi, 0x2
        test al, 0x10
        jz L_4504df
        add edx, 0x20
        push edx
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        idiv ecx
        add edx, 0x224
        jmp L_4506db
    L_4504df:
        add edx, 0x20
        push edx
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        add edx, 0x21f
        jmp L_4506db
    L_4504fb:
        mov eax, dword ptr [esi + 0x18c]
        mov edi, 0x7
        cmp eax, edi
        jz L_450777
        mov ecx, dword ptr [esi + 0x170]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x170]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esi + 0x2c]
        add esp, 0x28
        add edx, 0x20
        push edx
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_45055b
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_45055b:
        add eax, 0x22f
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov dword ptr [esi + 0x18c], edi
        jmp L_450831
    L_450574:
        mov eax, dword ptr [esi + 0x18c]
        mov edi, 0x8
        cmp eax, edi
        jz L_4505e4
        mov eax, dword ptr [esi + 0x174]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x174]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [esi + 0x2c]
        add esp, 0x28
        add ecx, 0x20
        push ecx
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4505d0
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4505d0:
        add eax, 0x22f
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        push esi
        call dword ptr [node_init_434540]
        add esp, 0xc
    L_4505e4:
        mov eax, dword ptr [esi + 0x58]
        test ah, 0x40
        jz L_45060c
        mov edx, dword ptr [esi + 0x174]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x18c], edi
        jmp L_450831
    L_45060c:
        mov ecx, dword ptr [esi + 0x174]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f19999a
        push ecx
        push edx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x18c], edi
        jmp L_450831
    L_45062f:
        mov eax, dword ptr [esi + 0x18c]
        cmp eax, 0x5
        jz L_4506e4
        cmp eax, 0xa
        jz L_4506e4
        cmp eax, 0xd
        jz L_4506e4
        push esi
        call dword ptr [release_target_effects_433f10]
        add esp, 0x4
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        idiv ecx
        sub edx, 0x0
        jz L_45067f
        dec edx
        jz L_450678
        dec edx
        jnz L_450684
        mov edi, 0xd
        jmp L_450684
    L_450678:
        mov edi, 0xa
        jmp L_450684
    L_45067f:
        mov edi, 0x5
    L_450684:
        mov edx, dword ptr [esi + edi*4 + 0x154]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + edi*4 + 0x154]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0x28
        add eax, 0x20
        mov dword ptr [esi + 0x18c], edi
        push eax
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        add edx, 0x227
    L_4506db:
        push edx
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_4506e4:
        push 0x3f800000
    L_4506e9:
        mov edx, dword ptr [esi + edi*4 + 0x154]
        mov eax, dword ptr [esi + 0x1c]
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x18c], edi
        jmp L_450831
    L_450708:
        fld dword ptr [esi + 0x130]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_45074b
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        mov edx, dword ptr [eax + 0xc]
        or edx, 0x40
        mov dword ptr [eax + 0xc], edx
        mov ecx, dword ptr [esi + 0x2c]
        push ecx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        mov dword ptr [esi + 0x18c], edi
        jmp L_450831
    L_45074b:
        fld dword ptr [esi + 0x130]
        fmul dword ptr ds:[0x55c574]
        mov edx, dword ptr [esi + 0x1c]
        fstp dword ptr [edx + 0x134]
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c4c4]
        fsubr dword ptr [esi + 0x130]
        fstp dword ptr [esi + 0x130]
    L_450777:
        mov dword ptr [esi + 0x18c], edi
        jmp L_450831
    L_450782:
        cmp ebx, 0x21b
        jz L_4507dc
        cmp ebx, 0x31c
        jnz L_450831
        mov eax, dword ptr [esp + 0x4c]
        fild dword ptr [eax]
        fcom dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x41
        jnz L_4507d0
        fcomp dword ptr ds:[0x55c404]
        fnstsw ax
        test ah, 0x41
        jnz L_4507c3
        mov eax, 0x2
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_4507c3:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_4507d0:
        fstp st
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_4507dc:
        mov eax, dword ptr [esi + 0xe4]
        test eax, eax
        jnz L_4507f9
        push esi
        call dword ptr [field_dc_get_434d20]
        mov edi, eax
        mov eax, dword ptr [esi + 0x54]
        add esp, 0x4
        add eax, 0x5
        jmp L_450801
    L_4507f9:
        mov edi, eax
        mov eax, dword ptr [esi + 0x54]
        add eax, 0x19
    L_450801:
        mov ecx, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0x54], eax
        add ecx, 0xd0
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_450831
        mov edx, dword ptr [eax + 0xcc]
        push 0x0
        push edi
        push 0x23b
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_450831:
        mov ecx, dword ptr [esp + 0x4c]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x5c]
        mov eax, esp
        mov dword ptr [eax], ebx
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x50]
        push eax
        push ebp
        call dword ptr [bug_message_431da0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    }
}
RE_HOOK(0x44fc80, entry_92_message_44fc80, "83 ec 2c 53 8b 5c 24 3c");
