// Nachbauten aus Welle 24, Paket 5 (0x468020 bis 0x4748f0): Rückrufe, die nur als Direktwert vorkommen
// (meist Nachrichtenfunktionen von Tabelleneinträgen), alle als naked asm 1:1 aus dem Listing. Beleg ghidra/dump.py
// <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include "switch_tables.h"

namespace {
auto* const sub_402450 = re::orig<void* __cdecl()>(0x402450);
auto* const id_class_41fae0 = re::orig<int __cdecl(int id)>(0x41fae0);
auto* const list_find_by_id_423880 = re::orig<void* __cdecl(void* obj, int id, int mode)>(0x423880);
auto* const command_allowed_42cf10 = re::orig<int __cdecl(int a, int b, int c)>(0x42cf10);
auto* const id_in_set_42d420 = re::orig<int __cdecl(int id)>(0x42d420);
auto* const locator_resolve_checked_42d5d0 = re::orig<int __cdecl(int, const void*, const void*, int)>(0x42d5d0);
auto* const attack_check_flags_42d650 =
    re::orig<int __cdecl(float p1, const float* p2, void* p3, int* p4, void** p5, const float* p6, const float* p7,
                         const float* p8, int p9, float p10, float p11, float p12, float p13, float p14, void* p15)>(
        0x42d650);
auto* const follow_link_42d7b0 = re::orig<int __cdecl(void* p)>(0x42d7b0);
auto* const unit_weapon_model_load_42d7d0 = re::orig<int __cdecl(int* p1, void* p2)>(0x42d7d0);
auto* const has_matching_entry_42d990 = re::orig<int __cdecl(void* p)>(0x42d990);
auto* const list_nonempty_or_dispatch_42da70 = re::orig<int __cdecl(void* p)>(0x42da70);
auto* const send_235_42df10 = re::orig<int __cdecl(void*, int, int, int, int)>(0x42df10);
auto* const entry_consume_dispatch_113_42e050 = re::orig<int __cdecl(void* a1)>(0x42e050);
auto* const shell_pow_spawn_5_452320 = re::orig<int __cdecl(int* p)>(0x452320);
auto* const obj_init_free_slot_452350 = re::orig<int __cdecl(void*, void*)>(0x452350);
auto* const arc_move_update_all_452390 = re::orig<int __cdecl(float* p)>(0x452390);
auto* const free_field4_array5_4523c0 = re::orig<int __cdecl(uint8_t* p)>(0x4523c0);
auto* const draw_beam_quad_467c50 = re::orig<int __cdecl(void* p, void* q)>(0x467c50);
auto* const draw_quad_seg_468b90 = re::orig<int __cdecl(void* obj, void* seg)>(0x468b90);
auto* const trace_hit_effect_46a3d0 = re::orig<int __cdecl(void** p, int alt)>(0x46a3d0);
auto* const obj_track_update_46a700 = re::orig<int __cdecl(void*)>(0x46a700);
auto* const panel_draw_46a9c0 = re::orig<int __cdecl(void* /*ctx*/, void* /*obj*/)>(0x46a9c0);
auto* const copy_fields_46b7e0 = re::orig<int __cdecl(void* p)>(0x46b7e0);
auto* const view_fov_set_46b860 = re::orig<void __cdecl(void* p)>(0x46b860);
auto* const first_value_46b8f0 = re::orig<float __cdecl(void* p, int* out)>(0x46b8f0);
auto* const first_node_expire_46b970 = re::orig<int __cdecl(void**)>(0x46b970);
auto* const array35c_get_46cf20 = re::orig<int __cdecl(void*, void* p, int i)>(0x46cf20);
auto* const timer_advance_46d090 = re::orig<int __cdecl(void* p)>(0x46d090);
auto* const unit_refill_in_range_46d0d0 = re::orig<int __cdecl(void* p)>(0x46d0d0);
auto* const pow_fields_load_46e820 = re::orig<int __cdecl(const char* name, void* dst, int* idx)>(0x46e820);
auto* const grid_rows_draw_two_sided_46e8e0 = re::orig<int __cdecl(void* scene, void* grid)>(0x46e8e0);
auto* const effect_add_46f180 = re::orig<void* __cdecl(void* p)>(0x46f180);
auto* const spw_fade_set_46f280 = re::orig<int __cdecl(void*, int)>(0x46f280);
auto* const spw_fade_set_46f3c0 = re::orig<int __cdecl(void*, int)>(0x46f3c0);
auto* const smoke_sprite_add_4700c0 = re::orig<void* __cdecl(void* p)>(0x4700c0);
auto* const bughole_explosion_create_470160 = re::orig<int __cdecl(void*)>(0x470160);
auto* const fade_field64_4702e0 = re::orig<int __cdecl(void* p)>(0x4702e0);
auto* const cast_vector_from_quat_4704a0 = re::orig<void __cdecl(int, int)>(0x4704a0);
auto* const plane_slot_spawn_470c10 = re::orig<int __cdecl(void* p, int idx)>(0x470c10);
auto* const node_slot_release_4713a0 = re::orig<void __cdecl(void* p, int i)>(0x4713a0);
auto* const thrust_flames_draw_4713d0 = re::orig<int __cdecl(void* /*scene*/, void* /*obj*/, int /*mode*/)>(0x4713d0);
auto* const state2_set_471c20 = re::orig<int __cdecl(void* p)>(0x471c20);
auto* const message_queue_114_473760 = re::orig<int __cdecl(int* p)>(0x473760);
auto* const obj_kill_fx_sound_473780 = re::orig<int __cdecl(int* /*obj*/)>(0x473780);
auto* const flag_toggle_4739f0 = re::orig<int __cdecl(void* a, int b)>(0x4739f0);
auto* const mitarg_damaged_effect_create_474480 = re::orig<int __cdecl(void*)>(0x474480);
auto* const grid_visit_dist_check_474650 = re::orig<int __cdecl(const void* pos, void* a4)>(0x474650);
auto* const list_8c_process_474e70 = re::orig<int __cdecl(void*, void*)>(0x474e70);
auto* const tele_reset_list_474fe0 = re::orig<int __cdecl(void* a)>(0x474fe0);
auto* const tele_reset_gate_475130 = re::orig<int __cdecl(void* a)>(0x475130);
auto* const light_entries_update_475280 = re::orig<int __cdecl(void* p)>(0x475280);
auto* const teleporter_init_475370 = re::orig<int __cdecl(void** t, void* src)>(0x475370);
auto* const tree_rebuild_4897a0 = re::orig<void __cdecl(void*)>(0x4897a0);
auto* const net_object_add_489930 = re::orig<void* __cdecl(void*, const void*, float, const void*)>(0x489930);
auto* const dispatch_a13_4918e0 = re::orig<void* __cdecl(const void*, int)>(0x4918e0);
auto* const dispatch_a14_491910 = re::orig<int __cdecl(int)>(0x491910);
auto* const dispatch_a15_491930 = re::orig<int __cdecl(void*, float)>(0x491930);
auto* const dispatch_a1a_4919f0 = re::orig<int __cdecl(int a, int b)>(0x4919f0);
auto* const node_acquire_491fa0 =
    re::orig<void* __cdecl(int list, int a2, int* counter, int a4, uint32_t flags)>(0x491fa0);
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const node_recycle_to_pool_493de0 = re::orig<int __cdecl(void*)>(0x493de0);
auto* const object_sample_rgb_4970c0 = re::orig<int __cdecl(void*)>(0x4970c0);
auto* const list_move_back_14_497300 = re::orig<int __cdecl(void*, void*)>(0x497300);
auto* const list_take_first_14_497330 = re::orig<void* __cdecl(void*)>(0x497330);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const send_114_49ae00 = re::orig<int __cdecl(void*)>(0x49ae00);
auto* const flag7c_bit10_update_49ebc0 = re::orig<int __cdecl(void*, int)>(0x49ebc0);
auto* const flag7c_bit20_toggle_49ebf0 = re::orig<int __cdecl(void* p, int x)>(0x49ebf0);
auto* const node_add_pos_pair_4a46f0 = re::orig<int __cdecl(void*, const int*, const int*)>(0x4a46f0);
auto* const fn_4a5280 = re::orig<int __cdecl(void*, void*, uint32_t, const void*, const void*, int)>(0x4a5280);
auto* const fn_4a59c0 =
    re::orig<int __cdecl(const float*, const float*, float, float*, float*, int*, int, int)>(0x4a59c0);
auto* const draw_circle_3d_4a6230 = re::orig<int __cdecl(void*, int, int, int, int)>(0x4a6230);
auto* const grid_object_cells_update_4a6ca0 = re::orig<void __cdecl(int, void*)>(0x4a6ca0);
auto* const global_5b7ec8_get = re::orig<int __cdecl()>(0x4edae0);
auto* const global_5b7ef4_get = re::orig<int __cdecl()>(0x4effb0);
auto* const global_5b7e88_get = re::orig<void* __cdecl()>(0x4effd0);
auto* const global_5b7e94_get = re::orig<int __cdecl()>(0x4f0000);
auto* const global_5b7ec4_get = re::orig<void* __cdecl()>(0x4f0020);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const global_5b7f18_get = re::orig<int __cdecl()>(0x4f0090);
auto* const global_5b7f1c_get = re::orig<int __cdecl()>(0x4f00b0);
auto* const global_5b7f28_addr = re::orig<void* __cdecl()>(0x4f00d0);
auto* const camera_points_4f02a0 = re::orig<int __cdecl(float*, float*)>(0x4f02a0);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const sound_play_plain_volume_4f4c10 = re::orig<int __cdecl(int, const void*)>(0x4f4c10);
auto* const sample_stop_4f4c70 = re::orig<int __cdecl(int)>(0x4f4c70);
auto* const sound_set_entry_value_4f5410 = re::orig<int __cdecl(int, int)>(0x4f5410);
auto* const sound_set_entry_vec3_4f55d0 = re::orig<int* __cdecl(int, const void*)>(0x4f55d0);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const node_recycle_by_key_511d90 = re::orig<int __cdecl(int)>(0x511d90);
auto* const table_58cd38_get4 = re::orig<int __cdecl(int)>(0x52b950);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const bt_fatal = re::orig<void __cdecl(const char*, ...)>(0x531f30);
auto* const heap_alloc = re::orig<void* __cdecl(void*, int)>(0x532310);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const timer_ms_add_e0_537530 = re::orig<void* __cdecl(int, int, int*, int)>(0x537530);
auto* const timer_delete = re::orig<void __cdecl(void* timer)>(0x537560);
auto* const timer_add_537610 = re::orig<int __cdecl(void*, int, int, int)>(0x537610);
auto* const message_deliver = re::orig<int __cdecl(int to, int data, int kind, int a, int b)>(0x537db0);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const fields58_5c_set_538ee0 = re::orig<void* __cdecl(void*, int, int)>(0x538ee0);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const list_869d20_add_entry_539020 =
    re::orig<void* __cdecl(int, int, const int*, const int*, const int*, const int*, int)>(0x539020);
auto* const list_init = re::orig<void __cdecl(void* list)>(0x53bf30);
auto* const list_free_all = re::orig<int __cdecl(void* list)>(0x53bf50);
auto* const list_next = re::orig<void* __cdecl(void* list, void* node)>(0x53bf90);
auto* const list_delete = re::orig<int __cdecl(void* node)>(0x53c010);
auto* const list_remove = re::orig<void __cdecl(void* node)>(0x53c030);
auto* const list_push_front = re::orig<int __cdecl(void*, void*)>(0x53c0c0);
auto* const list_push_back = re::orig<void __cdecl(void* list, void* node)>(0x53c0e0);
auto* const list_first = re::orig<void* __cdecl(void* list)>(0x53c140);
auto* const quat_from_vectors_53c310 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c310);
auto* const fpu_atan2 = re::orig<double __cdecl(float, float)>(0x53c590);
auto* const fpu_tan = re::orig<double __cdecl(float)>(0x53c5b0);
auto* const vec3_dist_sq_53c960 = re::orig<double __cdecl(const float*, const float*)>(0x53c960);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const quat_mul_53cef0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53cef0);
auto* const quat_rotate_vec3_53d050 = re::orig<float* __cdecl(const float*, const float*, float*)>(0x53d050);
auto* const euler_xyz_to_quat_53d170 = re::orig<void __cdecl(const float*, float*)>(0x53d170);
auto* const light_entry_add_53ed30 = re::orig<void* __cdecl(int, const uint32_t*, float, uint32_t, int, int)>(0x53ed30);
auto* const node_move_children_and_requeue_53f1f0 = re::orig<int __cdecl(void*)>(0x53f1f0);
auto* const engine_noop = re::orig<void __cdecl()>(0x53f5c0);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const dynamic_object_create_5400b0 = re::orig<int __cdecl(int, int, int, int, int, int)>(0x5400b0);
auto* const spw_find_trace_by_name_5401a0 = re::orig<int __cdecl(void*, const char*)>(0x5401a0);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);
auto* const spw_field_flags_or_540350 = re::orig<int __cdecl(void* p, uint32_t idx, uint32_t bits)>(0x540350);
auto* const spw_field_flags_clear_5403a0 = re::orig<int __cdecl(uint8_t* p, uint32_t idx, uint32_t bits)>(0x5403a0);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const spw_find_named_child_then_541430_541a60 = re::orig<int __cdecl(int, const char*, void*, int*)>(0x541a60);
auto* const partner_release_541ac0 = re::orig<void __cdecl(void*)>(0x541ac0);
auto* const spw_attach_by_locator_541c60 =
    re::orig<int __cdecl(void*, void*, uint32_t, uint32_t, const char*, const char*)>(0x541c60);
auto* const event_insert_type_field_5421a0 =
    re::orig<int __cdecl(void* obj, uint32_t a, int idx, uint32_t b, const void* src)>(0x5421a0);
auto* const grid_tri_vec3_543f60 = re::orig<int __cdecl(int, const float*, float*)>(0x543f60);
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const fill_bytes_backward_5455a0 = re::orig<void* __cdecl(void*, int, int)>(0x5455a0);
auto* const file_load_dispatch_wrapper_545d20 =
    re::orig<int __cdecl(const char* path, void* display, int* out, int a)>(0x545d20);
auto* const obj_nearest_by_name1c_c8_54ab50 =
    re::orig<int __cdecl(uint8_t* p, const char* name, const float* pos, void** out)>(0x54ab50);
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const crt_cintrindisp2_stub_54e29a = re::orig<void()>(0x54e29a);
}  // namespace

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_46.cpp, view_fov_set_46b860).
// Ruft u. a. frame_seconds_get, draw_beam_quad_467c50, node_release_492030, node_move_children_and_requeue_53f1f0;
// Texte "sprites/effects/muzzlf03.ppm"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl
// übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x468020
__declspec(naked) int __cdecl fn_468020() {
    __asm {
        sub esp, 0xb4
        push ebx
        push ebp
        push esi
        push edi
        call dword ptr [frame_seconds_get]
        mov eax, dword ptr [esp + 0xc8]
        mov ebp, dword ptr [esp + 0xd0]
        cmp ebp, 0x241
        mov ecx, dword ptr [eax + 0x2c]
        fstp st
        mov esi, dword ptr [ecx + 0x8]
        ja L_4688ef
        jz L_468905
        cmp ebp, 0x213
        ja L_4682ca
        jz L_4682ae
        mov eax, ebp
        dec eax
        jz L_468186
        dec eax
        jz L_4680cc
        sub eax, 0xe
        jnz L_468148
        mov eax, dword ptr [esi + 0x3c]
        xor ebx, ebx
        cmp eax, ebx
        jz L_4680ad
        mov ecx, dword ptr [esp + 0xd4]
        mov eax, dword ptr [ecx + 0x10]
        dec eax
        jnz L_46809e
        push esi
        push ecx
        call dword ptr [draw_beam_quad_467c50]
        add esp, 0x8
    L_46809e:
        mov edx, dword ptr [esi + 0x3c]
        push edx
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x3c], ebx
    L_4680ad:
        mov eax, dword ptr [esi + 0x168]
        cmp eax, ebx
        jz L_468148
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
        mov dword ptr [esi + 0x168], ebx
        jmp L_468148
    L_4680cc:
        mov eax, dword ptr [esi + 0x168]
        xor ebx, ebx
        cmp eax, ebx
        jz L_4680e7
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
        mov dword ptr [esi + 0x168], ebx
    L_4680e7:
        lea eax, dword ptr [esi + 0x50]
        push eax
        call dword ptr [free_field4_array5_4523c0]
        mov eax, dword ptr [esi + 0x3c]
        add esp, 0x4
        cmp eax, ebx
        jz L_468106
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x3c], ebx
    L_468106:
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [esi]
        mov ebp, eax
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebx
        jz L_468141
    L_46811f:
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
        cmp eax, ebx
        jnz L_46811f
    L_468141:
        mov ebp, dword ptr [esp + 0xd0]
    L_468148:
        mov edx, dword ptr [esp + 0xd4]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0xe4]
        mov ecx, esp
        mov dword ptr [ecx], ebp
        mov dword ptr [ecx + 0x4], edx
        mov edx, dword ptr [esp + 0xd4]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0xd8]
        push ecx
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_468186:
        mov eax, dword ptr [esp + 0xd4]
        xor ebx, ebx
        fld dword ptr ds:[0x55c30c]
        mov dword ptr [esi], eax
        fdiv dword ptr [eax + 0x90]
        lea eax, dword ptr [esi + 0x50]
        mov dword ptr [esi + 0x3c], ebx
        push eax
        mov dword ptr [esi + 0x40], 0xd6
        mov dword ptr [esi + 0x1c], ebx
        mov dword ptr [esi + 0x20], ebx
        mov dword ptr [esi + 0x48], ebx
        mov dword ptr [esi + 0x4c], 0xffffffff
        mov dword ptr [esi + 0x44], ebx
        mov dword ptr [esi + 0x168], ebx
        fstp dword ptr [esi + 0x8]
        call dword ptr [shell_pow_spawn_5_452320]
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [esp + 0xdc]
        push ecx
        push edx
        call dword ptr [unit_weapon_model_load_42d7d0]
        mov edx, eax
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x3c]
        rep stosd
        mov eax, dword ptr [esp + 0xe4]
        add esp, 0xc
        add eax, 0x8
        mov dword ptr [esp + 0x3c], ebx
        push ebx
        mov dword ptr [esp + 0x44], ebx
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x48], 0x3f800000
        mov dword ptr [esp + 0x34], ecx
        mov dword ptr [esp + 0x4c], ebx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x38], ecx
        lea ecx, dword ptr [esp + 0x34]
        mov eax, dword ptr [eax + 0x8]
        push ecx
        mov dword ptr [esp + 0x40], eax
        push ebx
        fld dword ptr [esp + 0x44]
        fadd dword ptr ds:[0x55c3b4]
        push ebx
        push edx
        fstp dword ptr [esp + 0x4c]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        cmp eax, ebx
        jz L_468270
        mov dword ptr [eax + 0x8], edi
        mov edx, dword ptr [esi]
        add edx, 0x30
        push eax
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_468270:
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esi + 0xc]
        push 0x1
        push ecx
        mov edi, dword ptr [eax + 0x8]
        push 0x56540c
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov edx, dword ptr [esp + 0xd8]
        push ebx
        push ebx
        push 0x216
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x20
        mov dword ptr [esi + 0x4], eax
        jmp L_468148
    L_4682ae:
        lea eax, dword ptr [esi + 0x50]
        push eax
        call dword ptr [arc_move_update_all_452390]
        add esp, 0x4
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x8]
        fstp dword ptr [esi + 0x8]
        jmp L_468148
    L_4682ca:
        mov eax, ebp
        sub eax, 0x216
        jz L_4688d3
        sub eax, 0x25
        jz L_4682f5
        sub eax, 0x4
        jnz L_468148
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_4682f5:
        mov ecx, dword ptr [esp + 0xd8]
        xor ebx, ebx
        mov dword ptr [esp + 0x1c], ebx
        mov dword ptr [esp + 0x5c], ecx
        call dword ptr [frame_seconds_avg]
        fld st
        fadd dword ptr [esi + 0x1c]
        mov ecx, dword ptr [esi + 0x4]
        lea edx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x78]
        push edx
        push eax
        push 0x561128
        fstp dword ptr [esi + 0x1c]
        push ecx
        fadd dword ptr [esi + 0x20]
        fstp dword ptr [esi + 0x20]
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jnz L_468348
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_468348:
        mov edx, dword ptr [esp + 0xa8]
        mov eax, dword ptr [esp + 0xac]
        mov ecx, dword ptr [esp + 0xb0]
        mov dword ptr [esp + 0x10], edx
        mov edx, dword ptr [esp + 0x78]
        mov dword ptr [esp + 0x14], eax
        mov eax, dword ptr [esp + 0x7c]
        mov dword ptr [esp + 0x20], edx
        mov edx, dword ptr [esi]
        mov dword ptr [esp + 0x18], ecx
        mov ecx, dword ptr [esp + 0x80]
        push edx
        mov dword ptr [esp + 0x28], eax
        mov dword ptr [esp + 0x2c], ecx
        call dword ptr [follow_link_42d7b0]
        mov edi, eax
        add esp, 0x4
        cmp edi, ebx
        jnz L_4683a5
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_4683a5:
        mov ebp, dword ptr [esp + 0xd4]
        lea eax, dword ptr [esp + 0xb8]
        lea ecx, dword ptr [esp + 0x50]
        push eax
        lea edx, dword ptr [esp + 0x60]
        push ecx
        push edx
        push ebp
        call dword ptr [locator_resolve_checked_42d5d0]
        fld dword ptr [esp + 0x60]
        fsub dword ptr [esp + 0x20]
        lea eax, dword ptr [esp + 0x7c]
        push eax
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x68]
        fsub dword ptr [esp + 0x28]
        fstp dword ptr [esp + 0x84]
        fld dword ptr [esp + 0x6c]
        fsub dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x88]
        call dword ptr [vec3_normalize_53ca50]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x34]
        fmul dword ptr ds:[0x55c4cc]
        fld dword ptr [esp + 0x38]
        fmul dword ptr ds:[0x55c4cc]
        mov eax, dword ptr [esi]
        add esp, 0x14
        mov edx, dword ptr [esi + 0x8]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x28]
        fmul dword ptr ds:[0x55c4cc]
        push edi
        fstp dword ptr [esp + 0x6c]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x68]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x68]
        fld dword ptr [esp + 0x6c]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [eax + 0x90]
        mov ecx, dword ptr [edi + 0x78]
        push ecx
        push 0x3fc00000
        push 0x3f7c1c82
        push ecx
        lea ecx, dword ptr [esp + 0x64]
        fstp dword ptr [esp]
        push edx
        push ebp
        push ecx
        lea edx, dword ptr [esp + 0x40]
        lea ecx, dword ptr [esp + 0x80]
        push edx
        push ecx
        lea edx, dword ptr [esp + 0x44]
        lea ecx, dword ptr [esi + 0x40]
        push edx
        push ecx
        push eax
        mov eax, dword ptr [esp + 0x60]
        lea edx, dword ptr [esp + 0xa0]
        push edx
        push eax
        call dword ptr [attack_check_flags_42d650]
        mov edi, eax
        add esp, 0x3c
        cmp edi, ebx
        jnz L_468874
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esp + 0x1c]
        fld dword ptr [ecx + 0x98]
        fadd dword ptr [eax + 0x98]
        fstp dword ptr [eax + 0x98]
        mov ecx, dword ptr [esp + 0x1c]
        fld dword ptr [ecx + 0x98]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_4684f3
        push ecx
        call dword ptr [list_remove]
        mov edx, dword ptr [esp + 0x20]
        push edx
        call dword ptr [send_114_49ae00]
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [list_nonempty_or_dispatch_42da70]
        add esp, 0xc
    L_4684f3:
        fld dword ptr [esp + 0x20]
        fadd dword ptr [esp + 0x10]
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x14]
        lea ecx, dword ptr [esi + 0x24]
        mov dword ptr [esi + 0x8], ebx
        fstp dword ptr [esi + 0x30]
        fld dword ptr [esp + 0x24]
        fadd dword ptr [esp + 0x14]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x18]
        mov edi, 0x1
        fstp dword ptr [esi + 0x34]
        fld dword ptr [esp + 0x28]
        fadd dword ptr [esp + 0x18]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esi + 0x168]
        cmp eax, ebx
        fstp dword ptr [esi + 0x38]
        mov dword ptr [ecx + 0x8], edx
        jnz L_46855f
        push ebx
        push edi
        push -0x78
        lea eax, dword ptr [esp + 0x1c]
        push 0x40400000
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [light_entry_add_53ed30]
        add esp, 0x18
        mov dword ptr [esi + 0x168], eax
    L_46855f:
        cmp dword ptr [esi + 0x3c], ebx
        jnz L_468580
        mov ecx, dword ptr [esp + 0xc8]
        push edi
        push edi
        push ebx
        push ecx
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [esi + 0x3c], eax
    L_468580:
        fld dword ptr [esi + 0x1c]
        fcomp dword ptr ds:[0x55c33c]
        fnstsw ax
        test ah, 0x41
        jnz L_46864c
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x14
        push 0x180888
        idiv ecx
        mov ecx, dword ptr [esp + 0x1c]
        push ebx
        mov dword ptr [esp + 0x40], ecx
        push 0x3f99999a
        push ecx
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x44], eax
        mov dword ptr [esp + 0x58], 0x3f800000
        mov dword ptr [esp + 0x3c], edx
        mov edx, dword ptr [esp + 0x20]
        fild dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x40], edx
        lea edx, dword ptr [esp + 0x40]
        fmul dword ptr ds:[0x55c460]
        fld dword ptr [esi + 0x1c]
        fsub dword ptr ds:[0x55c33c]
        fstp dword ptr [esi + 0x1c]
        fld dword ptr [esp + 0x28]
        fadd dword ptr ds:[0x55c320]
        fstp dword ptr [esp + 0x48]
        fld st
        fmul dword ptr ds:[0x55c34c]
        fadd dword ptr ds:[0x55c32c]
        fstp dword ptr [esp]
        push ecx
        fmul dword ptr ds:[0x55c320]
        fadd dword ptr ds:[0x55c33c]
        fstp dword ptr [esp]
        push edx
        push 0x8
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
    L_46864c:
        cmp dword ptr [esi + 0x48], ebx
        jnz L_4686e3
        mov edx, dword ptr [esp + 0x50]
        mov ecx, dword ptr [esp + 0x5c]
        push 0x180888
        mov dword ptr [esi + 0x48], edi
        mov eax, dword ptr [ebp + 0x10]
        push ebx
        mov dword ptr [esp + 0x38], edx
        push 0x3f800000
        push 0x3f800000
        lea edx, dword ptr [esp + 0x40]
        mov dword ptr [esi + 0x44], eax
        mov eax, dword ptr [esp + 0x64]
        mov dword ptr [esi + 0x4c], ecx
        mov ecx, dword ptr [esp + 0x68]
        push 0x3f800000
        push edx
        push 0x16
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x60], 0x0
        mov dword ptr [esp + 0x50], eax
        mov dword ptr [esp + 0x54], ecx
        mov dword ptr [esp + 0x64], 0x3f800000
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        cmp eax, ebx
        jz L_4686e3
        push esi
        push 0x467fc0
        push eax
        call dword ptr [fields58_5c_set_538ee0]
        add esp, 0xc
    L_4686e3:
        fld dword ptr [esi + 0x20]
        fcomp dword ptr ds:[0x55c33c]
        fnstsw ax
        test ah, 0x1
        jnz L_468799
        fld dword ptr [esi + 0x20]
        fsub dword ptr ds:[0x55c33c]
        mov eax, dword ptr [esi]
        mov edx, dword ptr [esp + 0x20]
        fstp dword ptr [esi + 0x20]
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c6e0]
        mov ecx, dword ptr [eax + 0x14]
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x8c], edx
        mov dword ptr [esp + 0x90], eax
        fsubr dword ptr [esp + 0x10]
        lea edx, dword ptr [esp + 0x78]
        mov dword ptr [esp + 0x7c], ecx
        mov ecx, dword ptr [esp + 0x28]
        lea eax, dword ptr [esi + 0x50]
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c6e0]
        push edx
        push eax
        mov dword ptr [esp + 0x80], ebx
        mov dword ptr [esp + 0xa4], ebx
        fsubr dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0xa0], ebx
        mov dword ptr [esp + 0xa8], edi
        mov dword ptr [esp + 0x9c], ecx
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0x30]
        fmul dword ptr ds:[0x55c6e0]
        fadd dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x90]
        call dword ptr [obj_init_free_slot_452350]
        add esp, 0x8
    L_468799:
        fld dword ptr [esp + 0x28]
        fcomp qword ptr ds:[0x55c6d8]
        fnstsw ax
        test ah, 0x1
        jz L_4687cb
        fld dword ptr [esp + 0x24]
        fadd dword ptr [esp + 0x20]
        lea ecx, dword ptr [esp + 0x20]
        push ecx
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x2c]
        call dword ptr [vec3_normalize_53ca50]
        fstp st
        add esp, 0x4
    L_4687cb:
        lea edx, dword ptr [esp + 0xb8]
        lea eax, dword ptr [esp + 0x20]
        push edx
        mov edx, dword ptr [esi]
        lea ecx, dword ptr [esp + 0x54]
        push eax
        push ecx
        push ebx
        push ebp
        push edx
        call dword ptr [fn_4a5280]
        mov esi, dword ptr [esi]
        mov ecx, dword ptr [ebp + 0x1c]
        push ebx
        push ecx
        mov edx, dword ptr [esi + 0x1c]
        push edx
        push eax
        push esi
        call dword ptr [send_235_42df10]
        add esp, 0x2c
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        idiv ecx
        sub edx, ebx
        jz L_468855
        dec edx
        jz L_468836
        dec edx
        jnz L_46896a
        lea edx, dword ptr [esp + 0x10]
        push edx
        push 0x2c8
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_468836:
        lea eax, dword ptr [esp + 0x10]
        push eax
        push 0x2c7
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_468855:
        lea ecx, dword ptr [esp + 0x10]
        push ecx
        push 0x2c6
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_468874:
        cmp edi, 0x80
        jnz L_4688c6
        mov edx, dword ptr [esi]
        mov eax, dword ptr [esp + 0x1c]
        fld dword ptr [edx + 0x98]
        fadd dword ptr [eax + 0x98]
        fstp dword ptr [eax + 0x98]
        mov ecx, dword ptr [esp + 0x1c]
        fld dword ptr [ecx + 0x98]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_4688c6
        push ecx
        call dword ptr [list_remove]
        mov eax, dword ptr [esp + 0x20]
        push eax
        call dword ptr [send_114_49ae00]
        mov ecx, dword ptr [esi]
        push ecx
        call dword ptr [list_nonempty_or_dispatch_42da70]
        add esp, 0xc
    L_4688c6:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_4688d3:
        mov edx, dword ptr [esi]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        mov eax, dword ptr [eax + 0x8]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_4688ef:
        lea eax, dword ptr [ebp - 0x244]
        cmp eax, 0xb
        ja L_468148
        cmp eax, 0
        je L_468936
        cmp eax, 1
        je L_468912
        cmp eax, 2
        je L_468977
        cmp eax, 3
        je L_468ad8
        cmp eax, 4
        je L_468920
        cmp eax, 5
        je L_468148
        cmp eax, 6
        je L_468148
        cmp eax, 7
        je L_468148
        cmp eax, 8
        je L_468148
        cmp eax, 9
        je L_468148
        cmp eax, 10
        je L_468148
        cmp eax, 11
        je L_468905
        int 3  // Sprungtabelle 0x468b00 (12 Einträge), eax vorher geprüft
    L_468905:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_468912:
        mov eax, dword ptr [esi + 0x40]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_468920:
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [has_matching_entry_42d990]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_468936:
        mov ecx, dword ptr [esi]
        push ecx
        call dword ptr [entry_consume_dispatch_113_42e050]
        mov edi, eax
        xor ebx, ebx
        add esp, 0x4
        cmp edi, ebx
        jz L_46896a
        mov esi, dword ptr [esi + 0x4]
        cmp esi, ebx
        jz L_46896a
        cmp dword ptr [esp + 0xd4], ebx
        jnz L_46896a
        add esi, 0x18
        push esi
        push 0x2f2
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_46896a:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_468977:
        mov eax, dword ptr [esp + 0xd4]
        dec eax
        jz L_468a6e
        dec eax
        mov eax, dword ptr [esi]
        jz L_468a06
        mov ecx, dword ptr [eax + 0xf8]
        xor ebx, ebx
        cmp ecx, ebx
        jz L_468148
        mov edx, dword ptr [eax + 0x1c]
        mov eax, dword ptr [ecx + 0x1c]
        push edx
        push ebx
        push eax
        call dword ptr [command_allowed_42cf10]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_468148
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0xf8]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        mov edi, eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x8
        cmp edi, ebx
        jz L_468148
        cmp eax, ebx
        jz L_468148
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [edi + 0x8]
        push 0x56125c
        push 0x561258
        push ebx
        push ebx
        push ecx
        push edx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_468148
    L_468a06:
        mov eax, dword ptr [eax + 0xf8]
        xor ebx, ebx
        cmp eax, ebx
        jz L_468148
        mov eax, dword ptr [eax + 0xf8]
        cmp eax, ebx
        jz L_468148
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov ecx, dword ptr [esi]
        mov edi, eax
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x8
        cmp edi, ebx
        jz L_468148
        cmp eax, ebx
        jz L_468148
        mov edx, dword ptr [eax + 0x8]
        mov eax, dword ptr [edi + 0x8]
        push 0x56125c
        push 0x565398
        push ebx
        push ebx
        push edx
        push eax
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_468148
    L_468a6e:
        mov ecx, dword ptr [esi]
        xor ebx, ebx
        mov eax, dword ptr [ecx + 0xf8]
        cmp eax, ebx
        jz L_468148
        mov eax, dword ptr [eax + 0xf8]
        cmp eax, ebx
        jz L_468148
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov edx, dword ptr [esi]
        mov edi, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x8
        cmp edi, ebx
        jz L_468148
        cmp eax, ebx
        jz L_468148
        mov eax, dword ptr [eax + 0x8]
        mov ecx, dword ptr [edi + 0x8]
        push 0x56125c
        push 0x565394
        push ebx
        push ebx
        push eax
        push ecx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_468148
    L_468ad8:
        mov edx, dword ptr [esi]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_468148
        mov eax, dword ptr [eax + 0x8]
        push eax
        call dword ptr [partner_release_541ac0]
        add esp, 0x4
        jmp L_468148
    }
}
RE_HOOK(0x468020, fn_468020, "81 ec b4 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0xa0 (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. frame_seconds_get, draw_quad_seg_468b90, node_release_492030,
// node_move_children_and_requeue_53f1f0; Texte "sprites/effects/muzzlf03.ppm"; 1 Sprungtabelle als cmp/je-Kette. naked
// asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x468f70
__declspec(naked) int __cdecl entry_a0_message_468f70(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0xb4
        push ebx
        push ebp
        push esi
        push edi
        call dword ptr [frame_seconds_get]
        mov ebp, dword ptr [esp + 0xc8]
        mov edi, dword ptr [esp + 0xd0]
        mov ecx, dword ptr [esp + 0xd4]
        cmp edi, 0x241
        mov eax, dword ptr [ebp + 0x2c]
        fstp st
        mov esi, dword ptr [eax + 0x8]
        ja L_469868
        cmp edi, 0x241
        jz L_469a71
        cmp edi, 0x213
        ja L_469210
        jz L_4691f4
        mov eax, edi
        dec eax
        jz L_4690c3
        dec eax
        jz L_469025
        sub eax, 0xe
        jnz L_469ad4
        mov eax, dword ptr [esi + 0x3c]
        xor ebx, ebx
        cmp eax, ebx
        jz L_469003
        mov eax, dword ptr [ecx + 0x10]
        dec eax
        jnz L_468ff4
        push esi
        push ecx
        call dword ptr [draw_quad_seg_468b90]
        add esp, 0x8
    L_468ff4:
        mov ecx, dword ptr [esi + 0x3c]
        push ecx
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x3c], ebx
    L_469003:
        mov eax, dword ptr [esi + 0x170]
        cmp eax, ebx
        jz L_469ad4
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
        mov dword ptr [esi + 0x170], ebx
        jmp L_469ad4
    L_469025:
        mov eax, dword ptr [esi + 0x170]
        xor ebx, ebx
        cmp eax, ebx
        jz L_469040
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
        mov dword ptr [esi + 0x170], ebx
    L_469040:
        mov eax, dword ptr [esi + 0x168]
        or ebp, 0xffffffff
        cmp eax, ebp
        jz L_46905c
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0x168], ebp
    L_46905c:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, ebx
        jz L_46906f
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x3c], ebx
    L_46906f:
        lea edx, dword ptr [esi + 0x50]
        push edx
        call dword ptr [free_field4_array5_4523c0]
        call dword ptr [send_122_49ab00]
        mov ebp, eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x8
        cmp eax, ebx
        jz L_469ad4
    L_469095:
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
        jnz L_469095
        mov edi, dword ptr [esp + 0xd0]
        jmp L_469ad4
    L_4690c3:
        mov eax, dword ptr [esp + 0xd4]
        lea edx, dword ptr [esi + 0x50]
        fld dword ptr ds:[0x55c30c]
        mov dword ptr [esi], eax
        xor ebx, ebx
        fdiv dword ptr [eax + 0x90]
        or ebp, 0xffffffff
        push edx
        mov dword ptr [esi + 0x3c], ebx
        mov dword ptr [esi + 0x40], 0xd6
        mov dword ptr [esi + 0x1c], ebx
        mov dword ptr [esi + 0x20], ebx
        mov dword ptr [esi + 0x4c], ebx
        mov dword ptr [esi + 0x48], ebp
        mov dword ptr [esi + 0x168], ebp
        mov dword ptr [esi + 0x16c], ebx
        mov dword ptr [esi + 0x170], ebx
        fstp dword ptr [esi + 0x8]
        call dword ptr [shell_pow_spawn_5_452320]
        mov eax, dword ptr [esi]
        mov ebp, dword ptr [esp + 0xdc]
        push eax
        push ebp
        call dword ptr [unit_weapon_model_load_42d7d0]
        mov edx, eax
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x48]
        add ebp, 0x8
        add esp, 0xc
        rep stosd
        mov ecx, dword ptr [ebp]
        push ebx
        mov dword ptr [esp + 0x40], ecx
        mov dword ptr [esp + 0x4c], ebx
        mov eax, dword ptr [ebp + 0x4]
        mov dword ptr [esp + 0x50], ebx
        mov dword ptr [esp + 0x44], eax
        lea eax, dword ptr [esp + 0x40]
        mov ecx, dword ptr [ebp + 0x8]
        push eax
        mov dword ptr [esp + 0x4c], ecx
        push ebx
        fld dword ptr [esp + 0x50]
        fadd dword ptr ds:[0x55c3b4]
        push ebx
        push edx
        mov dword ptr [esp + 0x64], 0x3f800000
        mov dword ptr [esp + 0x68], ebx
        mov dword ptr [esp + 0x6c], 0x3f800000
        fstp dword ptr [esp + 0x58]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        cmp eax, ebx
        jz L_4691af
        mov dword ptr [eax + 0x8], edi
        mov ecx, dword ptr [esi]
        add ecx, 0x30
        push eax
        push ecx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_4691af:
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esi + 0xc]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x56540c
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov ecx, dword ptr [esp + 0xd8]
        push ebx
        push ebx
        push 0x216
        push ecx
        call dword ptr [input_dispatch]
        mov edi, dword ptr [esp + 0xf0]
        add esp, 0x20
        mov dword ptr [esi + 0x4], eax
        jmp L_469ad4
    L_4691f4:
        lea edx, dword ptr [esi + 0x50]
        push edx
        call dword ptr [arc_move_update_all_452390]
        add esp, 0x4
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x8]
        fstp dword ptr [esi + 0x8]
        jmp L_469ad4
    L_469210:
        mov eax, edi
        sub eax, 0x216
        jz L_46984c
        sub eax, 0x25
        jz L_46923b
        sub eax, 0x4
        jnz L_469ad4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_46923b:
        mov eax, dword ptr [esp + 0xd8]
        xor ebx, ebx
        mov dword ptr [esp + 0x10], ebx
        mov dword ptr [esp + 0x5c], eax
        call dword ptr [frame_seconds_avg]
        fld st
        fadd dword ptr [esi + 0x1c]
        mov eax, dword ptr [esi + 0x4]
        lea ecx, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x78]
        push ecx
        push edx
        push 0x561128
        fstp dword ptr [esi + 0x1c]
        push eax
        fadd dword ptr [esi + 0x20]
        fstp dword ptr [esi + 0x20]
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jnz L_46928e
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_46928e:
        mov ecx, dword ptr [esp + 0xa8]
        mov edx, dword ptr [esp + 0xac]
        mov eax, dword ptr [esp + 0xb0]
        mov dword ptr [esp + 0x14], ecx
        mov ecx, dword ptr [esp + 0x78]
        mov dword ptr [esp + 0x18], edx
        mov edx, dword ptr [esp + 0x7c]
        mov dword ptr [esp + 0x20], ecx
        mov ecx, dword ptr [esi]
        mov dword ptr [esp + 0x1c], eax
        mov eax, dword ptr [esp + 0x80]
        push ecx
        mov dword ptr [esp + 0x28], edx
        mov dword ptr [esp + 0x2c], eax
        call dword ptr [follow_link_42d7b0]
        mov edi, eax
        add esp, 0x4
        cmp edi, ebx
        jnz L_4692eb
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_4692eb:
        mov ebp, dword ptr [esp + 0xd4]
        lea edx, dword ptr [esp + 0xb8]
        lea eax, dword ptr [esp + 0x30]
        push edx
        lea ecx, dword ptr [esp + 0x60]
        push eax
        push ecx
        push ebp
        call dword ptr [locator_resolve_checked_42d5d0]
        fld dword ptr [esp + 0x40]
        fsub dword ptr [esp + 0x24]
        lea edx, dword ptr [esp + 0x7c]
        push edx
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x48]
        fsub dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x84]
        fld dword ptr [esp + 0x4c]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x88]
        call dword ptr [vec3_normalize_53ca50]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x34]
        fmul dword ptr ds:[0x55c4cc]
        fld dword ptr [esp + 0x38]
        fmul dword ptr ds:[0x55c4cc]
        mov eax, dword ptr [esi]
        add esp, 0x14
        mov edx, dword ptr [esi + 0x8]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x28]
        fmul dword ptr ds:[0x55c4cc]
        push edi
        fstp dword ptr [esp + 0x6c]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x68]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x68]
        fld dword ptr [esp + 0x6c]
        fadd dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [eax + 0x90]
        mov ecx, dword ptr [edi + 0x78]
        push ecx
        push 0x3fc00000
        push 0x3f7c1c82
        push ecx
        lea ecx, dword ptr [esp + 0x44]
        fstp dword ptr [esp]
        push edx
        push ebp
        push ecx
        lea edx, dword ptr [esp + 0x40]
        lea ecx, dword ptr [esp + 0x80]
        push edx
        push ecx
        lea edx, dword ptr [esp + 0x38]
        lea ecx, dword ptr [esi + 0x40]
        push edx
        push ecx
        push eax
        mov eax, dword ptr [esp + 0x60]
        lea edx, dword ptr [esp + 0xa0]
        push edx
        push eax
        call dword ptr [attack_check_flags_42d650]
        mov edi, eax
        add esp, 0x3c
        cmp edi, ebx
        jnz L_4697c5
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esp + 0x10]
        fld dword ptr [ecx + 0x98]
        fadd dword ptr [eax + 0x98]
        fstp dword ptr [eax + 0x98]
        mov ecx, dword ptr [esp + 0x10]
        fld dword ptr [ecx + 0x98]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_469439
        push ecx
        call dword ptr [list_remove]
        mov edx, dword ptr [esp + 0x14]
        push edx
        call dword ptr [send_114_49ae00]
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [list_nonempty_or_dispatch_42da70]
        add esp, 0xc
    L_469439:
        fld dword ptr [esp + 0x20]
        fadd dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x14]
        mov eax, dword ptr [esp + 0x18]
        lea ecx, dword ptr [esi + 0x24]
        mov dword ptr [esi + 0x8], ebx
        fstp dword ptr [esi + 0x30]
        fld dword ptr [esp + 0x24]
        fadd dword ptr [esp + 0x18]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x1c]
        mov edi, 0x1
        fstp dword ptr [esi + 0x34]
        fld dword ptr [esp + 0x28]
        fadd dword ptr [esp + 0x1c]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, ebx
        fstp dword ptr [esi + 0x38]
        mov dword ptr [ecx + 0x8], edx
        jnz L_46949c
        mov eax, dword ptr [esp + 0xc8]
        push edi
        push edi
        push ebx
        push eax
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [esi + 0x3c], eax
    L_46949c:
        fld dword ptr [esi + 0x1c]
        fcomp dword ptr ds:[0x55c33c]
        fnstsw ax
        test ah, 0x41
        jnz L_469568
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x14
        push 0x180888
        idiv ecx
        mov ecx, dword ptr [esp + 0x20]
        push ebx
        mov dword ptr [esp + 0x4c], ecx
        push 0x3f99999a
        push ecx
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x60], 0x0
        mov dword ptr [esp + 0x50], eax
        mov dword ptr [esp + 0x64], 0x3f800000
        mov dword ptr [esp + 0x3c], edx
        mov edx, dword ptr [esp + 0x24]
        fild dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x4c], edx
        lea edx, dword ptr [esp + 0x4c]
        fmul dword ptr ds:[0x55c460]
        fld dword ptr [esi + 0x1c]
        fsub dword ptr ds:[0x55c33c]
        fstp dword ptr [esi + 0x1c]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr ds:[0x55c320]
        fstp dword ptr [esp + 0x54]
        fld st
        fmul dword ptr ds:[0x55c34c]
        fadd dword ptr ds:[0x55c32c]
        fstp dword ptr [esp]
        push ecx
        fmul dword ptr ds:[0x55c320]
        fadd dword ptr ds:[0x55c33c]
        fstp dword ptr [esp]
        push edx
        push 0x8
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
    L_469568:
        cmp dword ptr [esi + 0x170], ebx
        jnz L_469592
        push ebx
        push edi
        push -0x78
        lea eax, dword ptr [esp + 0x20]
        push 0x40800000
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [light_entry_add_53ed30]
        add esp, 0x18
        mov dword ptr [esi + 0x170], eax
    L_469592:
        cmp dword ptr [esi + 0x4c], ebx
        jnz L_469629
        mov eax, dword ptr [esp + 0x30]
        mov edx, dword ptr [esp + 0x5c]
        push 0x180888
        mov dword ptr [esi + 0x4c], edi
        mov ecx, dword ptr [ebp + 0x10]
        push ebx
        mov dword ptr [esp + 0x44], eax
        push 0x3f800000
        push 0x3f800000
        lea eax, dword ptr [esp + 0x4c]
        mov dword ptr [esi + 0x44], ecx
        mov ecx, dword ptr [esp + 0x44]
        mov dword ptr [esi + 0x48], edx
        mov edx, dword ptr [esp + 0x48]
        push 0x3f800000
        push eax
        push 0x18
        mov dword ptr [esp + 0x64], 0x0
        mov dword ptr [esp + 0x68], 0x0
        mov dword ptr [esp + 0x6c], 0x0
        mov dword ptr [esp + 0x5c], ecx
        mov dword ptr [esp + 0x60], edx
        mov dword ptr [esp + 0x70], 0x3f800000
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        cmp eax, ebx
        jz L_469629
        push esi
        push 0x468f00
        push eax
        call dword ptr [fields58_5c_set_538ee0]
        add esp, 0xc
    L_469629:
        fld dword ptr [esi + 0x20]
        fcomp dword ptr ds:[0x55c33c]
        fnstsw ax
        test ah, 0x1
        jnz L_4696df
        fld dword ptr [esi + 0x20]
        fsub dword ptr ds:[0x55c33c]
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esp + 0x20]
        fstp dword ptr [esi + 0x20]
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c6e0]
        mov edx, dword ptr [ecx + 0x14]
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x8c], eax
        mov dword ptr [esp + 0x90], ecx
        fsubr dword ptr [esp + 0x14]
        lea eax, dword ptr [esp + 0x78]
        mov dword ptr [esp + 0x7c], edx
        mov edx, dword ptr [esp + 0x28]
        lea ecx, dword ptr [esi + 0x50]
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c6e0]
        push eax
        push ecx
        mov dword ptr [esp + 0x80], ebx
        mov dword ptr [esp + 0xa4], ebx
        fsubr dword ptr [esp + 0x20]
        mov dword ptr [esp + 0xa0], ebx
        mov dword ptr [esp + 0xa8], edi
        mov dword ptr [esp + 0x9c], edx
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0x30]
        fmul dword ptr ds:[0x55c6e0]
        fadd dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x90]
        call dword ptr [obj_init_free_slot_452350]
        add esp, 0x8
    L_4696df:
        lea edx, dword ptr [esp + 0xb8]
        lea eax, dword ptr [esp + 0x20]
        push edx
        mov edx, dword ptr [esi]
        lea ecx, dword ptr [esp + 0x34]
        push eax
        push ecx
        push ebx
        push ebp
        push edx
        call dword ptr [fn_4a5280]
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ebp + 0x1c]
        push ebx
        push edx
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        push eax
        push ecx
        call dword ptr [send_235_42df10]
        mov eax, dword ptr [esi + 0x168]
        add esp, 0x2c
        cmp eax, -0x1
        jnz L_4697b2
        mov ebp, dword ptr [ebp + 0x1c]
        sub ebp, 0x15
        jz L_469767
        dec ebp
        jz L_469749
        sub ebp, 0x3
        jz L_469749
        lea eax, dword ptr [esp + 0x14]
        push eax
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        add edx, 0x2ce
        jmp L_46977f
    L_469749:
        lea edx, dword ptr [esp + 0x30]
        push edx
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000003
        jns L_46975f
        dec eax
        or eax, 0xfffffffc
        inc eax
    L_46975f:
        add eax, 0x2f5
        push eax
        jmp L_469780
    L_469767:
        lea eax, dword ptr [esp + 0x30]
        push eax
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        idiv ecx
        add edx, 0x242
    L_46977f:
        push edx
    L_469780:
        call dword ptr [sound_play_slot_plain_4f4870]
        mov edx, dword ptr [esp + 0xd0]
        add esp, 0x8
        mov dword ptr [esi + 0x168], eax
        push edx
        push eax
        call dword ptr [sound_set_entry_value_4f5410]
        add esp, 0x8
        mov dword ptr [esi + 0x16c], ebx
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_4697b2:
        mov dword ptr [esi + 0x16c], edi
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_4697c5:
        cmp edi, 0x80
        jnz L_4698e8
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esp + 0x10]
        fld dword ptr [ecx + 0x98]
        fadd dword ptr [eax + 0x98]
        fstp dword ptr [eax + 0x98]
        mov ecx, dword ptr [esp + 0x10]
        fld dword ptr [ecx + 0x98]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_46981b
        push ecx
        call dword ptr [list_remove]
        mov edx, dword ptr [esp + 0x14]
        push edx
        call dword ptr [send_114_49ae00]
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [list_nonempty_or_dispatch_42da70]
        add esp, 0xc
    L_46981b:
        lea ecx, dword ptr [esp + 0x30]
        push ecx
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000003
        jns L_469831
        dec eax
        or eax, 0xfffffffc
        inc eax
    L_469831:
        add eax, 0x2f5
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_46984c:
        mov edx, dword ptr [esi]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        mov eax, dword ptr [eax + 0x8]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_469868:
        cmp edi, 0x24f
        ja L_469a7e
        jz L_469a71
        lea eax, dword ptr [edi - 0x244]
        cmp eax, 0x4
        ja L_469ad4
        cmp eax, 0
        je L_4698b4
        cmp eax, 1
        je L_469890
        cmp eax, 2
        je L_4698f5
        cmp eax, 3
        je L_469a51
        cmp eax, 4
        je L_46989e
        int 3  // Sprungtabelle 0x469b14 (5 Einträge), eax vorher geprüft
    L_469890:
        mov eax, dword ptr [esi + 0x40]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_46989e:
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [has_matching_entry_42d990]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_4698b4:
        mov ecx, dword ptr [esi]
        push ecx
        call dword ptr [entry_consume_dispatch_113_42e050]
        mov edi, eax
        xor ebx, ebx
        add esp, 0x4
        cmp edi, ebx
        jz L_4698e8
        mov esi, dword ptr [esi + 0x4]
        cmp esi, ebx
        jz L_4698e8
        cmp dword ptr [esp + 0xd4], ebx
        jnz L_4698e8
        add esi, 0x18
        push esi
        push 0x2f1
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_4698e8:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_4698f5:
        mov eax, ecx
        dec eax
        jz L_4699e7
        dec eax
        mov eax, dword ptr [esi]
        jz L_46997f
        mov ecx, dword ptr [eax + 0xf8]
        xor ebx, ebx
        cmp ecx, ebx
        jz L_469ad4
        mov edx, dword ptr [eax + 0x1c]
        mov eax, dword ptr [ecx + 0x1c]
        push edx
        push ebx
        push eax
        call dword ptr [command_allowed_42cf10]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_469ad4
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0xf8]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        mov ebp, eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x8
        cmp ebp, ebx
        jz L_469ad4
        cmp eax, ebx
        jz L_469ad4
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [ebp + 0x8]
        push 0x56125c
        push 0x561258
        push ebx
        push ebx
        push ecx
        push edx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_469ad4
    L_46997f:
        mov eax, dword ptr [eax + 0xf8]
        xor ebx, ebx
        cmp eax, ebx
        jz L_469ad4
        mov eax, dword ptr [eax + 0xf8]
        cmp eax, ebx
        jz L_469ad4
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov ecx, dword ptr [esi]
        mov ebp, eax
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x8
        cmp ebp, ebx
        jz L_469ad4
        cmp eax, ebx
        jz L_469ad4
        mov edx, dword ptr [eax + 0x8]
        mov eax, dword ptr [ebp + 0x8]
        push 0x56125c
        push 0x565398
        push ebx
        push ebx
        push edx
        push eax
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_469ad4
    L_4699e7:
        mov ecx, dword ptr [esi]
        xor ebx, ebx
        mov eax, dword ptr [ecx + 0xf8]
        cmp eax, ebx
        jz L_469ad4
        mov eax, dword ptr [eax + 0xf8]
        cmp eax, ebx
        jz L_469ad4
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov edx, dword ptr [esi]
        mov ebp, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x8
        cmp ebp, ebx
        jz L_469ad4
        cmp eax, ebx
        jz L_469ad4
        mov eax, dword ptr [eax + 0x8]
        mov ecx, dword ptr [ebp + 0x8]
        push 0x56125c
        push 0x565394
        push ebx
        push ebx
        push eax
        push ecx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_469ad4
    L_469a51:
        mov edx, dword ptr [esi]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_469ad4
        mov eax, dword ptr [eax + 0x8]
        push eax
        call dword ptr [partner_release_541ac0]
        add esp, 0x4
        jmp L_469ad4
    L_469a71:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    L_469a7e:
        cmp edi, 0x1413
        jnz L_469ad4
        mov eax, dword ptr [esi + 0x16c]
        xor ebx, ebx
        cmp eax, ebx
        jz L_469aca
        mov ecx, dword ptr [esi + 0x4]
        add ecx, 0x18
        push ecx
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        add edx, 0x2ce
        push edx
        call dword ptr [sound_play_slot_plain_4f4870]
        push ebp
        push eax
        mov dword ptr [esi + 0x168], eax
        call dword ptr [sound_set_entry_value_4f5410]
        add esp, 0x10
        mov dword ptr [esi + 0x16c], ebx
        jmp L_469ad4
    L_469aca:
        mov dword ptr [esi + 0x168], 0xffffffff
    L_469ad4:
        mov eax, dword ptr [esp + 0xd4]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0xe4]
        mov edx, esp
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], eax
        mov eax, dword ptr [esp + 0xd4]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0xd8]
        push edx
        push eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    }
}
RE_HOOK(0x468f70, entry_a0_message_468f70, "81 ec b4 00 00 00");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_46.cpp, table_entry_ed_468b30).
// Ruft u. a. frame_seconds_get, copy_fields_46b7e0, free_field4_array5_4523c0, node_release_492030; Texte
// "sprites/effects/sight.ppm", "sprites/effects/sniper_frame"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem
// Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x469b30
__declspec(naked) int __cdecl fn_469b30() {
    __asm {
        sub esp, 0x20
        push ebx
        push ebp
        push esi
        push edi
        call dword ptr [frame_seconds_get]
        mov eax, dword ptr [esp + 0x34]
        mov edi, dword ptr [esp + 0x3c]
        cmp edi, 0x246
        mov ecx, dword ptr [eax + 0x2c]
        fstp st
        mov esi, dword ptr [ecx + 0x8]
        mov ecx, dword ptr [esp + 0x40]
        ja L_46a051
        cmp edi, 0x246
        jz L_469ed4
        cmp edi, 0x216
        ja L_469e75
        jz L_469e5c
        cmp edi, 0x10
        ja L_469ddb
        jz L_469dc2
        mov eax, edi
        dec eax
        jz L_469c1d
        dec eax
        jnz L_46a2b5
        mov eax, dword ptr [esi + 0x18]
        test al, 0x4
        jz L_469bae
        and al, 0xfb
        push esi
        mov dword ptr [esi + 0x18], eax
        call dword ptr [copy_fields_46b7e0]
        add esp, 0x4
    L_469bae:
        lea edx, dword ptr [esi + 0x1c]
        push edx
        call dword ptr [free_field4_array5_4523c0]
        mov eax, dword ptr [esi + 0x148]
        xor ebx, ebx
        add esp, 0x4
        cmp eax, ebx
        jz L_469bd5
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x148], ebx
    L_469bd5:
        call dword ptr [send_122_49ab00]
        mov ebp, eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebx
        jz L_46a2b5
    L_469bf2:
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
        jnz L_469bf2
        mov edi, dword ptr [esp + 0x3c]
        jmp L_46a2b5
    L_469c1d:
        mov eax, dword ptr [esp + 0x40]
        lea edx, dword ptr [esi + 0x1c]
        fld dword ptr ds:[0x55c30c]
        mov dword ptr [esi], eax
        xor ebx, ebx
        fdiv dword ptr [eax + 0x90]
        push edx
        mov dword ptr [esi + 0xc], 0xd6
        mov dword ptr [esi + 0x10], ebx
        fstp dword ptr [esi + 0x8]
        call dword ptr [shell_pow_spawn_5_452320]
        mov eax, dword ptr [esi]
        mov dword ptr [esi + 0x148], ebx
        add eax, 0x20
        mov dword ptr [esi + 0x14], ebx
        mov dword ptr [esi + 0x160], ebx
        mov dword ptr [esi + 0x18], ebx
        mov dword ptr [esi + 0x15c], ebx
        mov edx, dword ptr [eax]
        lea ecx, dword ptr [esi + 0x150]
        add esp, 0x4
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esi + 0x1a0], 0x3f800000
        mov dword ptr [esi + 0x140], 0xff20e020
        mov dword ptr [ecx + 0x8], eax
        mov dword ptr [esi + 0x144], 0xffe0ffe0
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esi + 0x134]
        push 0x1
        push edx
        mov edi, dword ptr [ecx + 0x8]
        push 0x565560
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        add esp, 0x10
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esi + 0x138]
        push 0x1
        push ecx
        mov edi, dword ptr [eax + 0x8]
        push 0x56553c
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        add esp, 0x10
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esi + 0x13c]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x56540c
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov ecx, dword ptr [esi]
        mov ebp, dword ptr [esp + 0x54]
        push ecx
        push ebp
        call dword ptr [unit_weapon_model_load_42d7d0]
        mov edx, eax
        add esp, 0x18
        xor eax, eax
        mov ecx, 0x8
        lea edi, dword ptr [esp + 0x10]
        add ebp, 0x8
        rep stosd
        mov eax, dword ptr [ebp]
        mov dword ptr [esp + 0x1c], ebx
        mov dword ptr [esp + 0x10], eax
        mov ecx, dword ptr [ebp + 0x4]
        mov dword ptr [esp + 0x14], ecx
        mov eax, dword ptr [ebp + 0x8]
        mov dword ptr [esp + 0x18], eax
        fld dword ptr [esp + 0x18]
        fadd dword ptr ds:[0x55c3b4]
        lea ecx, dword ptr [esp + 0x10]
        push ebx
        push ecx
        push ebx
        push ebx
        push edx
        fstp dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x34], ebx
        mov dword ptr [esp + 0x38], 0x3f800000
        mov dword ptr [esp + 0x3c], ebx
        mov dword ptr [esp + 0x40], 0x3f800000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        cmp eax, ebx
        jz L_469da2
        mov dword ptr [eax + 0x8], edi
        mov edx, dword ptr [esi]
        add edx, 0x30
        push eax
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_469da2:
        mov eax, dword ptr [esp + 0x34]
        push ebx
        push ebx
        push 0x216
        push eax
        call dword ptr [input_dispatch]
        mov edi, dword ptr [esp + 0x4c]
        add esp, 0x10
        mov dword ptr [esi + 0x4], eax
        jmp L_46a2b5
    L_469dc2:
        cmp dword ptr [ecx + 0x10], 0x3
        jnz L_46a2b5
        push esi
        push ecx
        call dword ptr [panel_draw_46a9c0]
        add esp, 0x8
        jmp L_46a2b5
    L_469ddb:
        cmp edi, 0x213
        jnz L_46a2b5
        lea ecx, dword ptr [esi + 0x1c]
        push ecx
        call dword ptr [arc_move_update_all_452390]
        add esp, 0x4
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x8]
        mov eax, dword ptr [esi + 0x10]
        test eax, eax
        fstp dword ptr [esi + 0x8]
        jz L_46a2b5
        test byte ptr [esi + 0x18], 0x8
        jz L_469e4e
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c514]
        fadd dword ptr [esi + 0x1a0]
        fst dword ptr [esi + 0x1a0]
        fcomp dword ptr ds:[0x55c6e8]
        fnstsw ax
        test ah, 0x41
        jnz L_469e45
        mov eax, dword ptr [esi + 0x18]
        mov dword ptr [esi + 0x1a0], 0x40100000
        and al, 0xf7
        mov dword ptr [esi + 0x18], eax
    L_469e45:
        push esi
        call dword ptr [view_fov_set_46b860]
        add esp, 0x4
    L_469e4e:
        push esi
        call dword ptr [obj_track_update_46a700]
        add esp, 0x4
        jmp L_46a2b5
    L_469e5c:
        mov edx, dword ptr [esi]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        mov eax, dword ptr [eax + 0x8]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x20
        ret
    L_469e75:
        mov eax, edi
        sub eax, 0x241
        jz L_46a10f
        sub eax, 0x3
        jz L_469e99
        dec eax
        jnz L_46a2b5
        mov eax, dword ptr [esi + 0xc]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x20
        ret
    L_469e99:
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [entry_consume_dispatch_113_42e050]
        mov edi, eax
        xor ebx, ebx
        add esp, 0x4
        cmp edi, ebx
        jz L_469eca
        mov esi, dword ptr [esi + 0x4]
        cmp esi, ebx
        jz L_469eca
        cmp dword ptr [esp + 0x40], ebx
        jnz L_469eca
        add esi, 0x18
        push esi
        push 0x2f1
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_469eca:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x20
        ret
    L_469ed4:
        mov eax, ecx
        dec eax
        jz L_469fde
        dec eax
        jz L_469f6b
        mov eax, dword ptr [esi]
        xor ebx, ebx
        mov ecx, dword ptr [eax + 0xf8]
        cmp ecx, ebx
        jz L_46a2b5
        mov edx, dword ptr [eax + 0x1c]
        mov eax, dword ptr [ecx + 0x1c]
        push edx
        push ebx
        push eax
        call dword ptr [command_allowed_42cf10]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_46a2b5
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0xf8]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        mov ebp, eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x8
        cmp ebp, ebx
        jz L_46a2b5
        cmp eax, ebx
        jz L_46a2b5
        mov eax, dword ptr [eax + 0x8]
        mov ebp, dword ptr [ebp + 0x8]
        push 0x56125c
        push 0x561258
        mov ecx, dword ptr [eax + 0xc]
        push ebx
        push ebx
        and ecx, 0xffffffbf
        push eax
        push ebp
        mov dword ptr [eax + 0xc], ecx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_46a2b5
    L_469f6b:
        mov ecx, dword ptr [esi]
        xor ebx, ebx
        mov eax, dword ptr [ecx + 0xf8]
        cmp eax, ebx
        jz L_46a2b5
        mov eax, dword ptr [eax + 0xf8]
        cmp eax, ebx
        jz L_46a2b5
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov edx, dword ptr [esi]
        mov ebp, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x8
        cmp ebp, ebx
        jz L_46a2b5
        cmp eax, ebx
        jz L_46a2b5
        mov eax, dword ptr [eax + 0x8]
        mov ebp, dword ptr [ebp + 0x8]
        push 0x56125c
        push 0x565398
        mov ecx, dword ptr [eax + 0xc]
        push ebx
        push ebx
        and ecx, 0xffffffbf
        push eax
        push ebp
        mov dword ptr [eax + 0xc], ecx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_46a2b5
    L_469fde:
        mov eax, dword ptr [esi]
        xor ebx, ebx
        mov eax, dword ptr [eax + 0xf8]
        cmp eax, ebx
        jz L_46a2b5
        mov eax, dword ptr [eax + 0xf8]
        cmp eax, ebx
        jz L_46a2b5
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov ecx, dword ptr [esi]
        mov ebp, eax
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x8
        cmp ebp, ebx
        jz L_46a2b5
        cmp eax, ebx
        jz L_46a2b5
        mov eax, dword ptr [eax + 0x8]
        mov ebp, dword ptr [ebp + 0x8]
        push 0x56125c
        push 0x565394
        mov ecx, dword ptr [eax + 0xc]
        push ebx
        push ebx
        and ecx, 0xffffffbf
        push eax
        push ebp
        mov dword ptr [eax + 0xc], ecx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_46a2b5
    L_46a051:
        cmp edi, 0x426
        ja L_46a295
        jz L_46a157
        lea eax, dword ptr [edi - 0x247]
        cmp eax, 0xd
        ja L_46a2b5
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_46a354]
        cmp edx, 0
        je L_46a12c
        cmp edx, 1
        je L_46a119
        cmp edx, 2
        je L_46a10f
        cmp edx, 3
        je L_46a081
        cmp edx, 4
        je L_46a2b5
        int 3  // Sprungtabelle 0x46a340 (5 Einträge), edx vorher geprüft
    L_46a081:
        test byte ptr [esi + 0x18], 0x8
        jnz L_46a2b5
        mov eax, dword ptr [esp + 0x44]
        xor ebx, ebx
        cmp eax, ebx
        jz L_46a0a1
        fild dword ptr [esp + 0x44]
        fmul dword ptr ds:[0x55c31c]
        jmp L_46a0a7
    L_46a0a1:
        fld dword ptr ds:[0x55c33c]
    L_46a0a7:
        cmp dword ptr [esp + 0x40], ebx
        jz L_46a0e3
        fadd dword ptr [esi + 0x1a0]
        fst dword ptr [esi + 0x1a0]
        fcomp dword ptr ds:[0x55c6e4]
        fnstsw ax
        test ah, 0x1
        jnz L_46a106
        push esi
        mov dword ptr [esi + 0x1a0], 0x40733333
        call dword ptr [view_fov_set_46b860]
        add esp, 0x4
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x20
        ret
    L_46a0e3:
        fsubr dword ptr [esi + 0x1a0]
        fst dword ptr [esi + 0x1a0]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x1
        jz L_46a106
        mov dword ptr [esi + 0x1a0], 0x3f800000
    L_46a106:
        push esi
        call dword ptr [view_fov_set_46b860]
        add esp, 0x4
    L_46a10f:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x20
        ret
    L_46a119:
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [has_matching_entry_42d990]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x20
        ret
    L_46a12c:
        mov ecx, dword ptr [esi]
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_46a2b5
        mov eax, dword ptr [eax + 0x8]
        push eax
        or dword ptr [eax + 0xc], 0x40
        call dword ptr [partner_release_541ac0]
        add esp, 0x4
        jmp L_46a2b5
    L_46a157:
        mov ecx, dword ptr [esp + 0x44]
        mov eax, dword ptr [esi + 0x10]
        xor ebx, ebx
        mov ebp, eax
        cmp ecx, ebx
        jz L_46a172
        xor edx, edx
        cmp eax, ebx
        setz dl
        mov dword ptr [esi + 0x10], edx
        jmp L_46a180
    L_46a172:
        mov ecx, dword ptr [esp + 0x40]
        xor eax, eax
        cmp ecx, ebx
        setnz al
        mov dword ptr [esi + 0x10], eax
    L_46a180:
        mov eax, dword ptr [esi + 0x10]
        cmp eax, ebx
        jz L_46a20e
        cmp ebp, ebx
        jnz L_46a206
        cmp dword ptr [esi + 0x148], ebx
        jnz L_46a1b5
        mov ecx, dword ptr [esp + 0x34]
        push 0x1
        push 0x3
        push ebx
        push ecx
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [esi + 0x148], eax
    L_46a1b5:
        mov edx, dword ptr [esi + 0x18]
        push esi
        or edx, 0x8
        mov dword ptr [esi + 0x14c], 0xffff0000
        mov dword ptr [esi + 0x14], ebx
        mov dword ptr [esi + 0x1a0], 0x3f800000
        mov dword ptr [esi + 0x18], edx
        call dword ptr [first_node_expire_46b970]
        add esp, 0x4
        call dword ptr [global_5b7e94_get]
        mov edx, dword ptr [eax + 0x54]
        mov eax, dword ptr [edx + 0x8]
        mov ecx, dword ptr [eax + 0x9c]
        mov dword ptr [esi + 0x1a4], ecx
        mov edx, dword ptr [eax + 0xa0]
        mov dword ptr [esi + 0x1a8], edx
        jmp L_46a2b5
    L_46a206:
        cmp eax, ebx
        jnz L_46a2b5
    L_46a20e:
        cmp ebp, ebx
        jz L_46a2b5
        mov edx, dword ptr [esi + 0x18]
        mov eax, dword ptr [esi + 0x148]
        and edx, 0xfffffff7
        cmp eax, ebx
        mov dword ptr [esi + 0x18], edx
        jz L_46a238
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x148], ebx
    L_46a238:
        call dword ptr [global_5b7e94_get]
        mov eax, dword ptr [eax + 0x54]
        mov ecx, dword ptr [esi + 0x1a4]
        push ecx
        mov ebx, dword ptr [eax + 0x8]
        mov dword ptr [ebx + 0x9c], ecx
        mov edx, dword ptr [esi + 0x1a8]
        fld dword ptr [ebx + 0x9c]
        fmul dword ptr ds:[0x55c308]
        mov dword ptr [ebx + 0xa0], edx
        fstp dword ptr [esp]
        call dword ptr [fpu_tan]
        fstp dword ptr [ebx + 0xa4]
        fld dword ptr [ebx + 0xa0]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp]
        call dword ptr [fpu_tan]
        fstp dword ptr [ebx + 0xa8]
        add esp, 0x4
        jmp L_46a2b5
    L_46a295:
        mov eax, edi
        sub eax, 0x427
        jz L_46a2e4
        dec eax
        jz L_46a2b2
        dec eax
        jnz L_46a2b5
        lea eax, dword ptr [esi + 0x1a0]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x20
        ret
    L_46a2b2:
        mov dword ptr [esi + 0x14], ecx
    L_46a2b5:
        mov ecx, dword ptr [esp + 0x40]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x50]
        mov eax, esp
        mov dword ptr [eax], edi
        mov dword ptr [eax + 0x4], ecx
        mov ecx, dword ptr [esp + 0x40]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x44]
        push eax
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x20
        ret
    L_46a2e4:
        mov ecx, dword ptr [esi]
        fld dword ptr [esi + 0x8]
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [ecx + 0x90]
        fcompp
        fnstsw ax
        test ah, 0x41
        jz L_46a331
        push 0x0
        push ecx
        call dword ptr [first_value_46b8f0]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x8
        fnstsw ax
        test ah, 0x41
        jnz L_46a331
        mov edx, dword ptr [esp + 0x40]
        push edx
        push esi
        call dword ptr [trace_hit_effect_46a3d0]
        add esp, 0x8
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x20
        ret
    L_46a331:
        pop edi
        pop esi
        pop ebp
        mov eax, 0x40
        pop ebx
        add esp, 0x20
        ret
    }
}
RE_HOOK(0x469b30, fn_469b30, "83 ec 20 53 55 56");

// Nachrichtenfunktion des Tabelleneintrags 0xd8 (eingetragen in text_49.cpp, k_entries_499db0_b), nur als Direktwert
// erreichbar. Ruft u. a. frame_seconds_get, frame_seconds_avg, send_122_49ab00, list_first; 1 Sprungtabelle als
// cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x46b9d0
__declspec(naked) int __cdecl entry_d8_message_46b9d0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x88
        push ebx
        push ebp
        push esi
        push edi
        call dword ptr [frame_seconds_get]
        mov eax, dword ptr [esp + 0x9c]
        mov ebx, dword ptr [esp + 0xa4]
        mov ebp, dword ptr [esp + 0xa8]
        cmp ebx, 0x241
        mov ecx, dword ptr [eax + 0x2c]
        fstp st
        mov esi, dword ptr [ecx + 0x8]
        ja L_46bf7a
        cmp ebx, 0x241
        jz L_46bf3d
        cmp ebx, 0x216
        ja L_46bbc5
        jz L_46bba9
        mov eax, ebx
        dec eax
        jz L_46babf
        dec eax
        jz L_46ba46
        sub eax, 0x211
        jnz L_46ba88
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x8]
        fstp dword ptr [esi + 0x8]
        jmp L_46ba88
    L_46ba46:
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi]
        mov ebx, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_46ba81
    L_46ba5f:
        mov edi, dword ptr [eax + 0x8]
        push eax
        push ebx
        call dword ptr [list_move_back_14_497300]
        push edi
        call dword ptr [spw_object_free_53f970]
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x10
        test eax, eax
        jnz L_46ba5f
    L_46ba81:
        mov ebx, dword ptr [esp + 0xa4]
    L_46ba88:
        sub esp, 0xc
        mov eax, dword ptr [esp + 0xb8]
        mov edx, esp
        mov ecx, dword ptr [esp + 0xac]
        push ecx
        mov dword ptr [edx], ebx
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [esp + 0xac]
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
    L_46bab4:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x88
        ret
    L_46babf:
        fld dword ptr ds:[0x55c30c]
        mov dword ptr [esi], ebp
        mov ecx, dword ptr [esp + 0xac]
        fdiv dword ptr [ebp + 0x90]
        push ebp
        push ecx
        mov dword ptr [esi + 0xc], 0xd6
        fstp dword ptr [esi + 0x8]
        call dword ptr [unit_weapon_model_load_42d7d0]
        mov edx, eax
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x44]
        rep stosd
        mov eax, dword ptr [esp + 0xb4]
        add esp, 0x8
        add eax, 0x8
        mov dword ptr [esp + 0x48], 0x0
        push 0x0
        mov dword ptr [esp + 0x50], 0x0
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x54], 0x3f800000
        mov dword ptr [esp + 0x40], ecx
        mov dword ptr [esp + 0x58], 0x0
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x5c], 0x3f800000
        mov dword ptr [esp + 0x44], ecx
        lea ecx, dword ptr [esp + 0x40]
        mov eax, dword ptr [eax + 0x8]
        push ecx
        mov dword ptr [esp + 0x4c], eax
        push 0x0
        fld dword ptr [esp + 0x50]
        fadd dword ptr ds:[0x55c3b4]
        push 0x0
        push edx
        fstp dword ptr [esp + 0x58]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        test eax, eax
        jz L_46bb88
        mov dword ptr [eax + 0x8], edi
        mov edx, dword ptr [esi]
        add edx, 0x30
        push eax
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_46bb88:
        mov eax, dword ptr [esp + 0x9c]
        push 0x0
        push 0x0
        push 0x216
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x4], eax
        jmp L_46ba88
    L_46bba9:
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
        add esp, 0x88
        ret
    L_46bbc5:
        mov eax, ebx
        sub eax, 0x23b
        jz L_46bbe7
        sub eax, 0x4
        jnz L_46ba88
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x88
        ret
    L_46bbe7:
        mov edx, dword ptr [esp + 0xac]
        lea eax, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x7c], edx
        mov edx, dword ptr [esi + 0x4]
        push eax
        push ecx
        xor ebx, ebx
        push 0x561128
        push edx
        mov dword ptr [esp + 0x20], ebx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jnz L_46bc27
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x88
        ret
    L_46bc27:
        mov eax, dword ptr [esp + 0x6c]
        mov ecx, dword ptr [esp + 0x70]
        mov edx, dword ptr [esp + 0x74]
        mov dword ptr [esp + 0x14], eax
        mov eax, dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x18], ecx
        mov ecx, dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x8c], eax
        mov eax, dword ptr [esi]
        mov dword ptr [esp + 0x1c], edx
        mov edx, dword ptr [esp + 0x44]
        push eax
        mov dword ptr [esp + 0x94], ecx
        mov dword ptr [esp + 0x98], edx
        call dword ptr [follow_link_42d7b0]
        add esp, 0x4
        test eax, eax
        jnz L_46bc7f
    L_46bc6f:
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x88
        ret
    L_46bc7f:
        mov edi, dword ptr [esp + 0xa8]
        lea ecx, dword ptr [esp + 0x30]
        push ebx
        lea edx, dword ptr [esp + 0x80]
        push ecx
        push edx
        push edi
        call dword ptr [locator_resolve_checked_42d5d0]
        fld dword ptr [esp + 0x40]
        fsub dword ptr [esp + 0x24]
        lea eax, dword ptr [esp + 0x90]
        push eax
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x48]
        fsub dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x4c]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x9c]
        call dword ptr [vec3_normalize_53ca50]
        fstp dword ptr [esp + 0x40]
        mov eax, dword ptr [esi]
        add esp, 0x14
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [eax + 0x90]
        push ebx
        push 0x42c80000
        push 0x40400000
        push 0x3f7c1c82
        push ecx
        mov ecx, dword ptr [esi + 0x8]
        lea edx, dword ptr [esp + 0x44]
        fstp dword ptr [esp]
        push ecx
        push edi
        push edx
        lea ecx, dword ptr [esp + 0xac]
        lea edx, dword ptr [esp + 0x34]
        push ecx
        push edx
        lea ecx, dword ptr [esp + 0x38]
        lea edx, dword ptr [esi + 0xc]
        push ecx
        mov ecx, dword ptr [esp + 0x58]
        push edx
        push eax
        lea eax, dword ptr [esp + 0xb4]
        push eax
        push ecx
        call dword ptr [attack_check_flags_42d650]
        add esp, 0x3c
        cmp eax, ebx
        jnz L_46bab4
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [eax + 0xa0]
        mov ecx, dword ptr [edx + 0x1c]
        lea edx, dword ptr [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        lea ecx, dword ptr [eax + edx*4 + 0x84]
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebx
        jz L_46bc6f
        mov dword ptr [esi + 0x8], ebx
        mov ecx, dword ptr [eax + 0x8]
        mov eax, dword ptr [esi]
        push 0xc
        push ebx
        mov edx, dword ptr [eax + 0x14]
        mov dword ptr [esp + 0x48], edx
        mov ecx, dword ptr [ecx]
        mov dword ptr [esp + 0x44], ecx
        mov dword ptr [esp + 0x68], ebx
        mov dword ptr [esp + 0x64], ebx
        mov edx, dword ptr [eax + 0xf8]
        add edx, 0x20
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x4c], eax
        lea eax, dword ptr [esp + 0x58]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x54], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x70], 0x1
        mov dword ptr [esp + 0x58], edx
        mov dword ptr [esp + 0x74], 0x0
        mov dword ptr [esp + 0x78], 0x3f800000
        mov dword ptr [esp + 0x7c], 0x0
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi]
        mov dword ptr [esp + 0x5c], 0x3f800000
        fld dword ptr [esp + 0x3c]
        fsub dword ptr [eax + 0x20]
        lea ecx, dword ptr [esp + 0x2c]
        push ecx
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x44]
        fsub dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x48]
        fsub dword ptr [eax + 0x28]
        fstp dword ptr [esp + 0x38]
        call dword ptr [vec3_normalize_53ca50]
        fstp st
        fld dword ptr [edi + 0x90]
        fmul dword ptr [esp + 0x30]
        mov eax, dword ptr [esp + 0x34]
        mov ecx, dword ptr [esp + 0x38]
        mov edx, dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x7c], eax
        fstp dword ptr [esp + 0x60]
        fld dword ptr [edi + 0x90]
        mov eax, dword ptr [esp + 0x28]
        add esp, 0x4
        fmul dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x7c], ecx
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x54], eax
        mov ebp, esp
        fstp dword ptr [esp + 0x60]
        fld dword ptr [edi + 0x90]
        mov eax, 0x113
        mov dword ptr [esp + 0x74], edx
        mov edx, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x58], ecx
        fmul dword ptr [esp + 0x34]
        mov dword ptr [ebp], eax
        lea ecx, dword ptr [esp + 0x48]
        mov dword ptr [esp + 0x50], edx
        xor edx, edx
        mov dword ptr [ebp + 0x4], ecx
        push ebx
        fstp dword ptr [esp + 0x68]
        mov dword ptr [ebp + 0x8], edx
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_deliver]
        add esp, 0x14
        cmp eax, ebx
        jz L_46bed1
        mov edx, dword ptr [esi]
        mov ecx, dword ptr [edx + 0xf8]
        mov ebp, dword ptr [ecx + 0x1c]
        mov edx, dword ptr [ecx + 0x10]
        cmp ebp, 0xc2
        jnz L_46beb8
        mov ecx, dword ptr [ecx + 0xf8]
        cmp ecx, ebx
        jz L_46beb6
        mov edx, dword ptr [ecx + 0x10]
        jmp L_46beb8
    L_46beb6:
        xor edx, edx
    L_46beb8:
        mov ecx, dword ptr [edi + 0x10]
        push edx
        mov edx, dword ptr [eax + 0xcc]
        push ecx
        push 0x23b
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_46bed1:
        lea eax, dword ptr [esp + 0x14]
        push eax
        push 0x2d4
        call dword ptr [sound_play_slot_plain_4f4870]
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esp + 0x18]
        add esp, 0x8
        fld dword ptr [ecx + 0x98]
        fadd dword ptr [eax + 0x98]
        fstp dword ptr [eax + 0x98]
        mov ecx, dword ptr [esp + 0x10]
        fld dword ptr [ecx + 0x98]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_46bf2d
        push ecx
        call dword ptr [list_remove]
        mov edx, dword ptr [esp + 0x14]
        push edx
        call dword ptr [send_114_49ae00]
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [list_nonempty_or_dispatch_42da70]
        add esp, 0xc
    L_46bf2d:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x88
        ret
    L_46bf3d:
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0xf8]
        test ecx, ecx
        jz L_46bf90
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_in_set_42d420]
        add esp, 0x4
        test eax, eax
        jz L_46bf90
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0xf8]
        cmp dword ptr [eax + 0x1c], 0xc2
        jz L_46bf90
        mov eax, 0x2
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x88
        ret
    L_46bf7a:
        lea eax, dword ptr [ebx - 0x244]
        cmp eax, 0xb
        ja L_46ba88
        cmp eax, 0
        je L_46bfc1
        cmp eax, 1
        je L_46bf9d
        cmp eax, 2
        je L_46c002
        cmp eax, 3
        je L_46c17e
        cmp eax, 4
        je L_46bfab
        cmp eax, 5
        je L_46ba88
        cmp eax, 6
        je L_46ba88
        cmp eax, 7
        je L_46ba88
        cmp eax, 8
        je L_46ba88
        cmp eax, 9
        je L_46ba88
        cmp eax, 10
        je L_46ba88
        cmp eax, 11
        je L_46bf90
        int 3  // Sprungtabelle 0x46c1a8 (12 Einträge), eax vorher geprüft
    L_46bf90:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x88
        ret
    L_46bf9d:
        mov eax, dword ptr [esi + 0xc]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x88
        ret
    L_46bfab:
        mov ecx, dword ptr [esi]
        push ecx
        call dword ptr [has_matching_entry_42d990]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x88
        ret
    L_46bfc1:
        mov edx, dword ptr [esi]
        push edx
        call dword ptr [entry_consume_dispatch_113_42e050]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_46bff5
        mov esi, dword ptr [esi + 0x4]
        test esi, esi
        jz L_46bff5
        mov eax, dword ptr [esp + 0xa8]
        test eax, eax
        jnz L_46bff5
        add esi, 0x18
        push esi
        push 0x2f4
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_46bff5:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x88
        ret
    L_46c002:
        mov eax, ebp
        dec eax
        jz L_46c114
        dec eax
        jz L_46c0aa
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0xf8]
        test ecx, ecx
        jz L_46ba88
        mov eax, dword ptr [eax + 0x1c]
        mov ecx, dword ptr [ecx + 0x1c]
        push eax
        push 0x0
        push ecx
        call dword ptr [command_allowed_42cf10]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_46ba88
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0xf8]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov ecx, dword ptr [esi]
        mov edi, eax
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x8
        test edi, edi
        jz L_46ba88
        test eax, eax
        jz L_46ba88
        mov edx, dword ptr [esi]
        mov ebx, dword ptr [eax + 0x8]
        mov edi, dword ptr [edi + 0x8]
        mov eax, dword ptr [edx + 0x1c]
        push eax
        call dword ptr [id_in_set_42d420]
        add esp, 0x4
        test eax, eax
        jz L_46c08d
        push 0x5653a0
        jmp L_46c092
    L_46c08d:
        push 0x56125c
    L_46c092:
        push 0x561258
        push 0x0
        push 0x0
        push ebx
        push edi
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_46ba81
    L_46c0aa:
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ecx + 0xf8]
        test eax, eax
        jz L_46ba88
        mov eax, dword ptr [eax + 0xf8]
        test eax, eax
        jz L_46ba88
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov edx, dword ptr [esi]
        mov edi, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x8
        test edi, edi
        jz L_46ba88
        test eax, eax
        jz L_46ba88
        mov eax, dword ptr [eax + 0x8]
        mov ecx, dword ptr [edi + 0x8]
        push 0x56539c
        push 0x565398
        push 0x0
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_46ba88
    L_46c114:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0xf8]
        test eax, eax
        jz L_46ba88
        mov eax, dword ptr [eax + 0xf8]
        test eax, eax
        jz L_46ba88
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov edi, eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x8
        test edi, edi
        jz L_46ba88
        test eax, eax
        jz L_46ba88
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [edi + 0x8]
        push 0x56539c
        push 0x565394
        push 0x0
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_46ba88
    L_46c17e:
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_46ba88
        mov ecx, dword ptr [eax + 0x8]
        push ecx
        call dword ptr [partner_release_541ac0]
        add esp, 0x4
        jmp L_46ba88
    }
}
RE_HOOK(0x46b9d0, entry_d8_message_46b9d0, "81 ec 88 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0x9a (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. frame_seconds_avg, send_122_49ab00, list_first, list_move_back_14_497300; 3 Sprungtabellen als
// cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x46c360
__declspec(naked) int __cdecl entry_9a_message_46c360(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0xa0
        mov ecx, dword ptr [eax + 0x2c]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0xb4]
        push esi
        mov esi, dword ptr [ecx + 0x8]
        cmp ebp, 0x241
        push edi
        ja L_46cc6a
        jz L_46cc5a
        cmp ebp, 0x216
        ja L_46c55f
        jz L_46c543
        mov eax, ebp
        dec eax
        jz L_46c441
        dec eax
        jz L_46c3bf
        sub eax, 0x211
        jnz L_46c403
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x8]
        fstp dword ptr [esi + 0x8]
        jmp L_46c403
    L_46c3bf:
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi]
        mov ebp, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        xor ebx, ebx
        add esp, 0x4
        cmp eax, ebx
        jz L_46c3fc
    L_46c3da:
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
        cmp eax, ebx
        jnz L_46c3da
    L_46c3fc:
        mov ebp, dword ptr [esp + 0xbc]
    L_46c403:
        mov eax, dword ptr [esp + 0xc0]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0xd0]
        mov edx, esp
        mov dword ptr [edx], ebp
        mov dword ptr [edx + 0x4], eax
        mov eax, dword ptr [esp + 0xc0]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0xc4]
        push edx
        push eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
    L_46c436:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa0
        ret
    L_46c441:
        mov eax, dword ptr [esp + 0xc0]
        mov ebx, dword ptr [esp + 0xc4]
        fld dword ptr ds:[0x55c30c]
        mov dword ptr [esi], eax
        push eax
        fdiv dword ptr [eax + 0x90]
        push ebx
        mov dword ptr [esi + 0xc], 0xd6
        fstp dword ptr [esi + 0x8]
        call dword ptr [unit_weapon_model_load_42d7d0]
        mov edx, eax
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x48]
        add ebx, 0x8
        add esp, 0x8
        rep stosd
        mov ecx, dword ptr [ebx]
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x40], ecx
        mov dword ptr [esp + 0x50], 0x0
        mov eax, dword ptr [ebx + 0x4]
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x44], eax
        lea eax, dword ptr [esp + 0x40]
        mov ecx, dword ptr [ebx + 0x8]
        xor ebx, ebx
        push ebx
        push eax
        push ebx
        push ebx
        push edx
        mov dword ptr [esp + 0x5c], ecx
        mov dword ptr [esp + 0x6c], 0x0
        mov dword ptr [esp + 0x70], 0x3f800000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        cmp eax, ebx
        jz L_46c4fb
        mov dword ptr [eax + 0x8], edi
        mov ecx, dword ptr [esi]
        add ecx, 0x30
        push eax
        push ecx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_46c4fb:
        mov edx, dword ptr [esp + 0xb4]
        push ebx
        push ebx
        push 0x216
        push edx
        call dword ptr [input_dispatch]
        mov dword ptr [esi + 0x4], eax
        mov eax, dword ptr [esi]
        add esp, 0x10
        mov eax, dword ptr [eax + 0x1c]
        add eax, 0xffffff56
        cmp eax, 0x3
        ja L_46c52b
        cmp eax, 0
        je L_46c52b
        cmp eax, 1
        je L_46c52b
        cmp eax, 2
        je L_46c537
        cmp eax, 3
        je L_46c537
        int 3  // Sprungtabelle 0x46ce7c (4 Einträge), eax vorher geprüft
    L_46c52b:
        mov dword ptr [esi + 0x10], 0x41f00000
        jmp L_46c403
    L_46c537:
        mov dword ptr [esi + 0x10], 0x42480000
        jmp L_46c403
    L_46c543:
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
        add esp, 0xa0
        ret
    L_46c55f:
        lea eax, dword ptr [ebp - 0x23b]
        cmp eax, 0x4
        ja L_46c403
        cmp eax, 0
        je L_46c575
        cmp eax, 1
        je L_46c8f3
        cmp eax, 2
        je L_46c8f3
        cmp eax, 3
        je L_46c403
        cmp eax, 4
        je L_46cc5a
        int 3  // Sprungtabelle 0x46ce8c (5 Einträge), eax vorher geprüft
    L_46c575:
        mov edx, dword ptr [esp + 0xc4]
        lea eax, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x60]
        mov dword ptr [esp + 0x3c], edx
        mov edx, dword ptr [esi + 0x4]
        push eax
        push ecx
        xor ebx, ebx
        push 0x561128
        push edx
        mov dword ptr [esp + 0x20], ebx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jnz L_46c5b5
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa0
        ret
    L_46c5b5:
        mov eax, dword ptr [esp + 0x90]
        mov ecx, dword ptr [esp + 0x94]
        mov edx, dword ptr [esp + 0x98]
        mov dword ptr [esp + 0x20], eax
        mov eax, dword ptr [esp + 0x60]
        mov dword ptr [esp + 0x24], ecx
        mov ecx, dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x14], eax
        mov eax, dword ptr [esi]
        mov dword ptr [esp + 0x28], edx
        mov edx, dword ptr [esp + 0x68]
        push eax
        mov dword ptr [esp + 0x1c], ecx
        mov dword ptr [esp + 0x20], edx
        call dword ptr [follow_link_42d7b0]
        add esp, 0x4
        cmp eax, ebx
        mov dword ptr [esp + 0xac], eax
        jnz L_46c614
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa0
        ret
    L_46c614:
        mov edi, dword ptr [esp + 0xc0]
        lea ecx, dword ptr [esp + 0x30]
        push ebx
        lea edx, dword ptr [esp + 0x40]
        push ecx
        push edx
        push edi
        call dword ptr [locator_resolve_checked_42d5d0]
        fld dword ptr [esp + 0x40]
        fsub dword ptr [esp + 0x30]
        lea eax, dword ptr [esp + 0xb0]
        push eax
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0x48]
        fsub dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0xb8]
        fld dword ptr [esp + 0x4c]
        fsub dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0xbc]
        call dword ptr [vec3_normalize_53ca50]
        fstp dword ptr [esp + 0x40]
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [esi + 0x10]
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [eax + 0x90]
        add esp, 0x14
        mov edx, dword ptr [esi + 0x8]
        push ebx
        push 0x42c80000
        push ecx
        push 0x3f7c1c82
        push ecx
        lea ecx, dword ptr [esp + 0x44]
        fstp dword ptr [esp]
        push edx
        push edi
        push ecx
        lea edx, dword ptr [esp + 0x34]
        lea ecx, dword ptr [esp + 0x40]
        push edx
        push ecx
        lea edx, dword ptr [esp + 0x38]
        lea ecx, dword ptr [esi + 0xc]
        push edx
        push ecx
        push eax
        mov eax, dword ptr [esp + 0x60]
        lea edx, dword ptr [esp + 0xd4]
        push edx
        push eax
        call dword ptr [attack_check_flags_42d650]
        add esp, 0x3c
        cmp eax, ebx
        jnz L_46c436
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [esp + 0x10]
        mov eax, dword ptr [eax + 0xa0]
        mov ecx, dword ptr [ecx + 0x1c]
        lea edx, dword ptr [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        lea ecx, dword ptr [eax + edx*4 + 0x84]
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebx
        jz L_46c972
        mov dword ptr [esi + 0x8], ebx
        mov ecx, dword ptr [eax + 0x8]
        mov eax, dword ptr [esi]
        push 0xc
        push ebx
        mov edx, dword ptr [eax + 0x14]
        mov dword ptr [esp + 0x6c], edx
        mov ecx, dword ptr [ecx]
        mov dword ptr [esp + 0x68], ecx
        mov dword ptr [esp + 0x8c], ebx
        mov dword ptr [esp + 0x88], ebx
        mov edx, dword ptr [eax + 0xf8]
        add edx, 0x20
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x70], eax
        lea eax, dword ptr [esp + 0x7c]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x78], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x94], 0x1
        mov dword ptr [esp + 0x7c], edx
        mov dword ptr [esp + 0x98], 0x0
        mov dword ptr [esp + 0x9c], 0x3f800000
        mov dword ptr [esp + 0xa0], 0x0
        call dword ptr [fill_bytes_backward_5455a0]
        fld dword ptr [edi + 0x90]
        fmul dword ptr [esp + 0x20]
        mov eax, dword ptr [esp + 0x34]
        mov ecx, dword ptr [esp + 0x2c]
        mov edx, dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x7c], eax
        fstp dword ptr [esp + 0x80]
        fld dword ptr [edi + 0x90]
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x74], ecx
        mov ecx, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0xa0], eax
        fmul dword ptr [esp + 0x24]
        mov ebp, esp
        mov eax, 0x113
        mov dword ptr [esp + 0x78], edx
        mov edx, dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x84]
        fld dword ptr [edi + 0x90]
        mov dword ptr [esp + 0x98], ecx
        mov dword ptr [ebp], eax
        fmul dword ptr [esp + 0x28]
        lea ecx, dword ptr [esp + 0x6c]
        mov dword ptr [esp + 0x9c], edx
        mov dword ptr [ebp + 0x4], ecx
        xor edx, edx
        fstp dword ptr [esp + 0x88]
        push ebx
        mov dword ptr [ebp + 0x8], edx
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_deliver]
        add esp, 0x14
        cmp eax, ebx
        jz L_46c8b1
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0x1c]
        cmp edx, 0xac
        jc L_46c876
        cmp edx, 0xad
        ja L_46c876
        mov edx, dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x40], edi
        mov edi, dword ptr [esp + 0xac]
        mov eax, dword ptr [eax + 0xcc]
        mov dword ptr [esp + 0x44], edx
        push ebx
        mov edx, dword ptr [edi + 0x10]
        mov dword ptr [esp + 0x4c], edx
        mov ecx, dword ptr [ecx + 0x1c]
        lea edx, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x50], ecx
        push edx
        push 0x23b
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [edi + 0xcc]
        push ebx
        push 0x1000000
        push 0x283
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x20
        jmp L_46c8b1
    L_46c876:
        mov edx, dword ptr [esp + 0x3c]
        mov eax, dword ptr [eax + 0xcc]
        mov dword ptr [esp + 0x44], edx
        mov edx, dword ptr [esp + 0xac]
        push ebx
        mov dword ptr [esp + 0x44], edi
        mov edx, dword ptr [edx + 0x10]
        mov dword ptr [esp + 0x4c], edx
        mov ecx, dword ptr [ecx + 0x1c]
        lea edx, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x50], ecx
        push edx
        push 0x23b
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_46c8b1:
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esp + 0x10]
        fld dword ptr [ecx + 0x98]
        fadd dword ptr [eax + 0x98]
        fstp dword ptr [eax + 0x98]
        mov ecx, dword ptr [esp + 0x10]
        fld dword ptr [ecx + 0x98]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_46cc5a
        push ecx
        call dword ptr [list_remove]
        mov edx, dword ptr [esp + 0x14]
        jmp L_46cc49
    L_46c8f3:
        mov eax, dword ptr [esi + 0x4]
        lea ecx, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x60]
        push ecx
        push edx
        xor ebx, ebx
        push 0x561128
        push eax
        mov dword ptr [esp + 0x20], ebx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jnz L_46c928
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa0
        ret
    L_46c928:
        mov ecx, dword ptr [esp + 0x90]
        mov edx, dword ptr [esp + 0x94]
        mov eax, dword ptr [esp + 0x98]
        mov dword ptr [esp + 0x14], ecx
        mov ecx, dword ptr [esp + 0x60]
        mov dword ptr [esp + 0x18], edx
        mov edx, dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x30], ecx
        mov ecx, dword ptr [esi]
        mov dword ptr [esp + 0x1c], eax
        mov eax, dword ptr [esp + 0x68]
        push ecx
        mov dword ptr [esp + 0x38], edx
        mov dword ptr [esp + 0x3c], eax
        call dword ptr [follow_link_42d7b0]
        mov edi, eax
        add esp, 0x4
        cmp edi, ebx
        jnz L_46c982
    L_46c972:
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa0
        ret
    L_46c982:
        mov edx, dword ptr [esp + 0xc0]
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x20], eax
        lea eax, dword ptr [esp + 0xa0]
        fld dword ptr [esp + 0x20]
        fsub dword ptr [esp + 0x14]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x28], ecx
        fstp dword ptr [esp + 0xa4]
        fld dword ptr [esp + 0x28]
        fsub dword ptr [esp + 0x1c]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x2c], edx
        fstp dword ptr [esp + 0xa8]
        fld dword ptr [esp + 0x2c]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0xac]
        call dword ptr [vec3_normalize_53ca50]
        fstp dword ptr [esp + 0x30]
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [esi + 0x10]
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [eax + 0x90]
        add esp, 0x4
        mov edx, dword ptr [esi + 0x8]
        push ebx
        push 0x42c80000
        push ecx
        push 0x3f7c1c82
        push ecx
        lea ecx, dword ptr [esp + 0x34]
        fstp dword ptr [esp]
        push edx
        push ebx
        push ecx
        lea edx, dword ptr [esp + 0x50]
        lea ecx, dword ptr [esp + 0x34]
        push edx
        push ecx
        lea edx, dword ptr [esp + 0x38]
        lea ecx, dword ptr [esi + 0xc]
        push edx
        push ecx
        push eax
        mov eax, dword ptr [esp + 0x60]
        lea edx, dword ptr [esp + 0xd4]
        push edx
        push eax
        call dword ptr [attack_check_flags_42d650]
        add esp, 0x3c
        cmp ebp, 0x23d
        jnz L_46ca3c
        and al, 0x11
    L_46ca3c:
        cmp eax, ebx
        jnz L_46c436
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [esp + 0x10]
        mov eax, dword ptr [eax + 0xa0]
        mov ecx, dword ptr [ecx + 0x1c]
        lea edx, dword ptr [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        lea ecx, dword ptr [eax + edx*4 + 0x84]
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebx
        jz L_46c972
        mov dword ptr [esi + 0x8], ebx
        mov ecx, dword ptr [eax + 0x8]
        mov eax, dword ptr [esi]
        push 0xc
        push ebx
        mov edx, dword ptr [eax + 0x14]
        mov dword ptr [esp + 0x6c], edx
        mov ecx, dword ptr [ecx]
        mov dword ptr [esp + 0x68], ecx
        mov dword ptr [esp + 0x8c], ebx
        mov dword ptr [esp + 0x88], ebx
        mov edx, dword ptr [eax + 0xf8]
        add edx, 0x20
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x70], eax
        lea eax, dword ptr [esp + 0x7c]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x78], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x94], 0x1
        mov dword ptr [esp + 0x7c], edx
        mov dword ptr [esp + 0x98], 0x0
        mov dword ptr [esp + 0x9c], 0x3f800000
        mov dword ptr [esp + 0xa0], 0x0
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esp + 0x28]
        mov ecx, dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x7c], eax
        mov eax, dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x74], ecx
        mov ecx, dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x98], eax
        mov dword ptr [esp + 0x80], eax
        mov ebp, esp
        mov eax, 0x113
        mov dword ptr [esp + 0x78], edx
        mov edx, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x9c], ecx
        mov dword ptr [esp + 0x84], ecx
        mov dword ptr [ebp], eax
        lea ecx, dword ptr [esp + 0x6c]
        mov dword ptr [esp + 0xa0], edx
        mov dword ptr [esp + 0x88], edx
        mov dword ptr [ebp + 0x4], ecx
        xor edx, edx
        push ebx
        mov dword ptr [ebp + 0x8], edx
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_deliver]
        add esp, 0x14
        cmp eax, ebx
        jz L_46cc10
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0x1c]
        cmp edx, 0xac
        jc L_46cbd4
        cmp edx, 0xad
        ja L_46cbd4
        lea edx, dword ptr [esp + 0x20]
        mov eax, dword ptr [eax + 0xcc]
        mov dword ptr [esp + 0x50], edx
        mov edx, dword ptr [edi + 0x10]
        mov dword ptr [esp + 0x48], edx
        lea edx, dword ptr [esp + 0x40]
        push ebx
        mov dword ptr [esp + 0x44], ebx
        mov dword ptr [esp + 0x48], 0xffffffff
        mov ecx, dword ptr [ecx + 0x1c]
        push edx
        push 0x23c
        push eax
        mov dword ptr [esp + 0x5c], ecx
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [edi + 0xcc]
        push ebx
        push 0x1000000
        push 0x283
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x20
        jmp L_46cc10
    L_46cbd4:
        lea edx, dword ptr [esp + 0x20]
        mov eax, dword ptr [eax + 0xcc]
        mov dword ptr [esp + 0x50], edx
        mov edx, dword ptr [edi + 0x10]
        mov dword ptr [esp + 0x48], edx
        lea edx, dword ptr [esp + 0x40]
        push ebx
        mov dword ptr [esp + 0x44], ebx
        mov dword ptr [esp + 0x48], 0xffffffff
        mov ecx, dword ptr [ecx + 0x1c]
        push edx
        push 0x23c
        push eax
        mov dword ptr [esp + 0x5c], ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_46cc10:
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esp + 0x10]
        fld dword ptr [ecx + 0x98]
        fadd dword ptr [eax + 0x98]
        fstp dword ptr [eax + 0x98]
        mov ecx, dword ptr [esp + 0x10]
        fld dword ptr [ecx + 0x98]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_46cc5a
        push ecx
        call dword ptr [list_remove]
        mov edx, dword ptr [esp + 0x14]
    L_46cc49:
        push edx
        call dword ptr [send_114_49ae00]
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [list_nonempty_or_dispatch_42da70]
        add esp, 0xc
    L_46cc5a:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa0
        ret
    L_46cc6a:
        lea eax, dword ptr [ebp - 0x244]
        cmp eax, 0xb
        ja L_46c403
        cmp eax, 0
        je L_46ccb1
        cmp eax, 1
        je L_46cc8d
        cmp eax, 2
        je L_46ccf2
        cmp eax, 3
        je L_46ce55
        cmp eax, 4
        je L_46cc9b
        cmp eax, 5
        je L_46c403
        cmp eax, 6
        je L_46c403
        cmp eax, 7
        je L_46c403
        cmp eax, 8
        je L_46c403
        cmp eax, 9
        je L_46c403
        cmp eax, 10
        je L_46c403
        cmp eax, 11
        je L_46cc80
        int 3  // Sprungtabelle 0x46cea0 (12 Einträge), eax vorher geprüft
    L_46cc80:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa0
        ret
    L_46cc8d:
        mov eax, dword ptr [esi + 0xc]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa0
        ret
    L_46cc9b:
        mov ecx, dword ptr [esi]
        push ecx
        call dword ptr [has_matching_entry_42d990]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa0
        ret
    L_46ccb1:
        mov edx, dword ptr [esi]
        push edx
        call dword ptr [entry_consume_dispatch_113_42e050]
        mov edi, eax
        xor ebx, ebx
        add esp, 0x4
        cmp edi, ebx
        jz L_46cce5
        mov esi, dword ptr [esi + 0x4]
        cmp esi, ebx
        jz L_46cce5
        cmp dword ptr [esp + 0xc0], ebx
        jnz L_46cce5
        add esi, 0x18
        push esi
        push 0x2eb
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_46cce5:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa0
        ret
    L_46ccf2:
        mov eax, dword ptr [esp + 0xc0]
        dec eax
        jz L_46cdeb
        dec eax
        jz L_46cd81
        mov eax, dword ptr [esi]
        xor ebx, ebx
        mov ecx, dword ptr [eax + 0xf8]
        cmp ecx, ebx
        jz L_46c403
        mov eax, dword ptr [eax + 0x1c]
        mov ecx, dword ptr [ecx + 0x1c]
        push eax
        push ebx
        push ecx
        call dword ptr [command_allowed_42cf10]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_46c403
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0xf8]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov ecx, dword ptr [esi]
        mov edi, eax
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x8
        cmp edi, ebx
        jz L_46c403
        cmp eax, ebx
        jz L_46c403
        mov edx, dword ptr [eax + 0x8]
        mov eax, dword ptr [edi + 0x8]
        push 0x56558c
        push 0x561258
        push ebx
        push ebx
        push edx
        push eax
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_46c403
    L_46cd81:
        mov ecx, dword ptr [esi]
        xor ebx, ebx
        mov eax, dword ptr [ecx + 0xf8]
        cmp eax, ebx
        jz L_46c403
        mov eax, dword ptr [eax + 0xf8]
        cmp eax, ebx
        jz L_46c403
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov edx, dword ptr [esi]
        mov edi, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x8
        cmp edi, ebx
        jz L_46c403
        cmp eax, ebx
        jz L_46c403
        mov eax, dword ptr [eax + 0x8]
        mov ecx, dword ptr [edi + 0x8]
        push 0x56539c
        push 0x565398
        push ebx
        push ebx
        push eax
        push ecx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_46c403
    L_46cdeb:
        mov edx, dword ptr [esi]
        xor ebx, ebx
        mov eax, dword ptr [edx + 0xf8]
        cmp eax, ebx
        jz L_46c403
        mov eax, dword ptr [eax + 0xf8]
        cmp eax, ebx
        jz L_46c403
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov edi, eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x8
        cmp edi, ebx
        jz L_46c403
        cmp eax, ebx
        jz L_46c403
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [edi + 0x8]
        push 0x56539c
        push 0x565394
        push ebx
        push ebx
        push ecx
        push edx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_46c403
    L_46ce55:
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_46c403
        mov ecx, dword ptr [eax + 0x8]
        push ecx
        call dword ptr [partner_release_541ac0]
        add esp, 0x4
        jmp L_46c403
    }
}
RE_HOOK(0x46c360, entry_9a_message_46c360, "8b 44 24 04 81 ec a0 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0xbe (eingetragen in text_49.cpp, k_entries_499db0_b), nur als Direktwert
// erreichbar. Ruft u. a. send_122_49ab00, list_first, list_move_back_14_497300, spw_object_free_53f970; Texte
// "Export/Pows/ammo_drop.pow". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die
// Exe verglichen).
// FUNCTION: STTA 0x46d730
__declspec(naked) int __cdecl entry_be_message_46d730(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0x34
        mov ecx, dword ptr [eax + 0x2c]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x48]
        push esi
        mov esi, dword ptr [ecx + 0x8]
        cmp ebp, 0x13b
        push edi
        ja L_46da5a
        jz L_46da3b
        mov eax, ebp
        dec eax
        jz L_46d7c4
        dec eax
        jz L_46d778
        sub eax, 0x116
        jnz L_46da0c
        mov eax, dword ptr [esi + 0x364]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x34
        ret
    L_46d778:
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi + 0x364]
        mov ebx, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_46da0c
    L_46d799:
        mov edi, dword ptr [eax + 0x8]
        push eax
        push ebx
        call dword ptr [list_move_back_14_497300]
        push edi
        call dword ptr [spw_object_free_53f970]
        mov eax, dword ptr [esi + 0x364]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x10
        test eax, eax
        jnz L_46d799
        jmp L_46da0c
    L_46d7c4:
        mov ecx, dword ptr [esp + 0x54]
        lea edx, dword ptr [esp + 0x14]
        push 0x3f800000
        push edx
        mov dword ptr [esi + 0x364], ecx
        call dword ptr [sub_402450]
        push eax
        push 0x5655e4
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x34]
        add esp, 0x10
        rep stosd
        mov eax, dword ptr [esp + 0x58]
        push 0x0
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x38], 0x0
        lea edi, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x3c], 0x3f800000
        mov ecx, edi
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x3dcccccd
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x28], edx
        lea edx, dword ptr [esp + 0x28]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x30], eax
        mov eax, dword ptr [esp + 0x1c]
        mov ecx, dword ptr [ecx + 0x8]
        push 0x0
        push 0x0
        push eax
        mov dword ptr [esp + 0x40], ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        add esp, 0x18
        mov dword ptr [esp + 0x10], eax
        mov ebx, 0x565590
        lea ebp, dword ptr [esi + 0x35c]
    L_46d86a:
        mov ecx, dword ptr [ebx]
        mov edx, dword ptr [esp + 0x10]
        push ecx
        push edx
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [ebp], eax
        add ebx, 0x4
        add esp, 0x8
        add ebp, 0x4
        cmp ebx, 0x565598
        jl L_46d86a
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x4
        test eax, eax
        jz L_46d8b7
        mov ecx, dword ptr [esp + 0x10]
        push eax
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [esi + 0x364]
        add edx, 0x30
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_46d8b7:
        mov ebx, dword ptr [esp + 0x48]
        push 0x0
        push 0x0
        push 0x216
        push ebx
        call dword ptr [input_dispatch]
        mov dword ptr [esi + 0x358], eax
        mov ebp, dword ptr [eax + 0xc]
        or ebp, 0x8000000
        mov dword ptr [eax + 0xc], ebp
        mov eax, dword ptr [esi + 0x358]
        push eax
        call dword ptr [object_sample_rgb_4970c0]
        push 0x0
        push esi
        push ebx
        call dword ptr [array35c_get_46cf20]
        mov ecx, dword ptr [esi + 0x358]
        mov ebx, eax
        push 0x0
        push ebx
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x358]
        push 0x0
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push ebx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ebx, dword ptr [esi + 0x364]
        add esp, 0x48
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [ebx + 0x1c]
        mov eax, dword ptr [eax + 0xa0]
        push 0x0
        lea edx, dword ptr [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        fld dword ptr [eax + edx*4 + 0x30]
        fst dword ptr [esi + 0x368]
        fstp dword ptr [esi + 0x36c]
        mov ecx, dword ptr [ebx + 0x90]
        mov dword ptr [esi + 0x370], ecx
        mov ecx, dword ptr [edi + 0x8]
        mov edx, dword ptr [edi]
        mov eax, dword ptr [edi + 0x4]
        mov dword ptr [esp + 0x24], ecx
        mov dword ptr [esp + 0x1c], edx
        fld dword ptr [esp + 0x24]
        fadd dword ptr ds:[0x55c560]
        lea edx, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x20], eax
        push edx
        fstp dword ptr [esp + 0x28]
        call dword ptr [dispatch_a13_4918e0]
        push 0x0
        push eax
        mov dword ptr [esi + 0x374], eax
        call dword ptr [dispatch_a1a_4919f0]
        mov ecx, dword ptr [esi + 0x374]
        mov eax, 0xff000000
        add esp, 0x10
        mov dword ptr [ecx + 0x8], eax
        mov edx, dword ptr [esi + 0x374]
        mov dword ptr [edx + 0x10], eax
        mov ecx, dword ptr [esi + 0x374]
        mov dword ptr [ecx + 0xc], eax
        mov edx, dword ptr [esi + 0x374]
        mov dword ptr [edx + 0x14], 0xff00ff00
        mov eax, dword ptr [esi + 0x374]
        mov dword ptr [eax + 0x18], 0xffff0000
        mov dword ptr [esi + 0x378], 0x41200000
        mov dword ptr [esi + 0x37c], 0x0
        mov esi, dword ptr [esi + 0x364]
        test dword ptr [esi + 0x18], 0x400000
        jz L_46da08
        push esi
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [eax + 0x25c]
        push ecx
        call dword ptr [grid_object_cells_update_4a6ca0]
        add esp, 0x8
    L_46da08:
        mov ebp, dword ptr [esp + 0x50]
    L_46da0c:
        mov edx, dword ptr [esp + 0x54]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x64]
        mov ecx, esp
        mov dword ptr [ecx], ebp
        mov dword ptr [ecx + 0x4], edx
        mov edx, dword ptr [esp + 0x54]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x58]
        push ecx
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x34
        ret
    L_46da3b:
        mov eax, dword ptr [esi + 0x374]
        test eax, eax
        jz L_46da0c
        mov ecx, dword ptr [eax + 0x40]
        and ecx, 0xfffffffe
        mov dword ptr [eax + 0x40], ecx
        mov dword ptr [esi + 0x378], 0x0
        jmp L_46da0c
    L_46da5a:
        mov eax, ebp
        sub eax, 0x213
        jz L_46daa5
        sub eax, 0x3
        jz L_46da7a
        sub eax, 0x39
        jnz L_46da0c
        mov eax, 0x6
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x34
        ret
    L_46da7a:
        mov edx, dword ptr [esi + 0x364]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_46da9b
        mov eax, dword ptr [eax + 0x8]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x34
        ret
    L_46da9b:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x34
        ret
    L_46daa5:
        push esi
        call dword ptr [timer_advance_46d090]
        push esi
        call dword ptr [unit_refill_in_range_46d0d0]
        mov eax, dword ptr [esi + 0x374]
        add esp, 0x8
        test eax, eax
        jz L_46da0c
        mov cl, byte ptr [eax + 0x40]
        mov ebx, 0x1
        test cl, bl
        jnz L_46da0c
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x378]
        fst dword ptr [esi + 0x378]
        fcomp dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, bl
        jnz L_46db07
        mov dword ptr [esi + 0x378], 0x41200000
        mov esi, dword ptr [esi + 0x374]
        or dword ptr [esi + 0x40], ebx
        jmp L_46da0c
    L_46db07:
        fld dword ptr [esi + 0x36c]
        call dword ptr [__ftol]
        mov dword ptr [esp + 0x14], eax
        mov eax, dword ptr [esi + 0x374]
        fild dword ptr [esp + 0x14]
        push ecx
        fdiv dword ptr [esi + 0x368]
        fstp dword ptr [esp]
        push eax
        call dword ptr [dispatch_a15_491930]
        add esp, 0x8
        jmp L_46da0c
    }
}
RE_HOOK(0x46d730, entry_be_message_46d730, "8b 44 24 04 83 ec 34");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_46.cpp, table_entry_ec_46a370).
// Ruft u. a. send_122_49ab00, list_first, list_move_back_14_497300, spw_object_free_53f970; Texte
// "Export/Pows/SplittingRock.po", "split". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl
// gegen die Exe verglichen).
// FUNCTION: STTA 0x46dbb0
__declspec(naked) int __cdecl fn_46dbb0() {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x3c
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x50]
        mov ebx, dword ptr [eax + 0x8]
        push esi
        cmp ebp, 0x216
        push edi
        ja L_46de8b
        jz L_46de72
        cmp ebp, 0x213
        ja L_46de37
        jz L_46ddce
        mov eax, ebp
        dec eax
        jz L_46dc4a
        dec eax
        jz L_46dc06
        sub eax, 0x116
        jnz L_46dfa3
        mov eax, dword ptr [ebx]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x3c
        ret
    L_46dc06:
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [ebx]
        mov edi, eax
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_46dfa3
    L_46dc23:
        mov esi, dword ptr [eax + 0x8]
        push eax
        push edi
        call dword ptr [list_move_back_14_497300]
        push esi
        call dword ptr [spw_object_free_53f970]
        mov edx, dword ptr [ebx]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x10
        test eax, eax
        jnz L_46dc23
        jmp L_46dfa3
    L_46dc4a:
        mov eax, dword ptr [esp + 0x5c]
        lea ecx, dword ptr [esp + 0x10]
        push 0x3f800000
        push ecx
        mov dword ptr [ebx], eax
        call dword ptr [sub_402450]
        push eax
        push 0x565614
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov edx, dword ptr [esp + 0x70]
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
        mov ecx, dword ptr [esp + 0x18]
        mov edx, dword ptr [edx + 0x8]
        push 0x0
        push 0x0
        push ecx
        mov dword ptr [esp + 0x48], edx
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x54], 0x3f800000
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x3f800000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edx, dword ptr ds:[0x565600]
        mov esi, eax
        push edx
        push esi
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [ebx + 0x8], eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x24
        test eax, eax
        jz L_46dd0e
        mov dword ptr [eax + 0x8], esi
        push eax
        mov eax, dword ptr [ebx]
        add eax, 0x30
        push eax
        call dword ptr [list_push_back]
        add esp, 0x8
    L_46dd0e:
        lea edi, dword ptr [ebx + 0x10]
        mov ecx, 0x8
        lea esi, dword ptr [esp + 0x2c]
        rep movsd
        mov ecx, dword ptr [esp + 0x50]
        xor esi, esi
        push esi
        push esi
        push 0x216
        push ecx
        mov dword ptr [ebx + 0x30], esi
        call dword ptr [input_dispatch]
        mov dword ptr [ebx + 0x4], eax
        mov dword ptr [eax + 0x24], esi
        mov edx, dword ptr [ebx + 0x4]
        push esi
        mov dword ptr [edx + 0x28], esi
        call dword ptr [fpu_sin]
        mov eax, dword ptr [ebx + 0x4]
        push esi
        fstp dword ptr [eax + 0x2c]
        call dword ptr [fpu_cos]
        mov ecx, dword ptr [ebx + 0x4]
        push 0x3f800000
        push 0x1
        push esi
        fstp dword ptr [ecx + 0x30]
        mov edx, dword ptr [ebx]
        mov eax, dword ptr [ebx + 0x4]
        add edx, 0x20
        add eax, 0x18
        push 0x53f5d0
        push -0x1
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [ebx + 0x4]
        mov dword ptr [eax + 0x34], 0x3f800000
        mov ecx, dword ptr [ebx + 0x8]
        mov edx, dword ptr [ebx + 0x4]
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [ebx + 0x8]
        mov ecx, dword ptr [ebx + 0x4]
        push 0x1
        push eax
        push ecx
        call dword ptr [spw_field_flags_clear_5403a0]
        mov edx, dword ptr [ebx + 0x8]
        mov eax, dword ptr [ebx + 0x4]
        add esp, 0x40
        push 0x9
        push edx
        push eax
        call dword ptr [spw_field_flags_or_540350]
        mov ecx, dword ptr [ebx + 0x8]
        mov edx, dword ptr [ebx + 0x4]
        push esi
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x18
        jmp L_46dfa3
    L_46ddce:
        mov eax, dword ptr [ebx + 0x30]
        test eax, eax
        jnz L_46dfa3
        mov eax, dword ptr [ebx]
        xor esi, esi
        mov ecx, dword ptr [eax + 0xf4]
        test ecx, ecx
        jbe L_46dfa3
    L_46ddeb:
        mov ecx, dword ptr [eax + 0xf0]
        mov ecx, dword ptr [ecx + esi*4]
        cmp ecx, eax
        jz L_46de27
        lea edx, dword ptr [esp + 0x14]
        push 0x0
        push edx
        lea edx, dword ptr [ecx + 0x20]
        push edx
        push 0x0
        push ecx
        push eax
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x34], 0x0
        call dword ptr [fn_4a5280]
        add esp, 0x18
    L_46de27:
        mov eax, dword ptr [ebx]
        inc esi
        cmp esi, dword ptr [eax + 0xf4]
        jc L_46ddeb
        jmp L_46dfa3
    L_46de37:
        mov eax, ebp
        sub eax, 0x214
        jz L_46de67
        dec eax
        jnz L_46dfa3
        push 0x0
        push 0x0
        push 0x216
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [ebx + 0x4], eax
        lea esi, dword ptr [ebx + 0x10]
        lea edi, dword ptr [eax + 0x18]
        jmp L_46df9c
    L_46de67:
        lea eax, dword ptr [ebx + 0x10]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x3c
        ret
    L_46de72:
        mov eax, dword ptr [ebx]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov eax, dword ptr [eax + 0x8]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x3c
        ret
    L_46de8b:
        cmp ebp, 0x23c
        ja L_46df3e
        jz L_46df33
        mov eax, ebp
        sub eax, 0x218
        jz L_46df12
        sub eax, 0x23
        jnz L_46dfa3
        mov eax, dword ptr [ebx + 0x30]
        test eax, eax
        jnz L_46df05
        mov ecx, dword ptr [ebx + 0x8]
        mov edx, dword ptr [ebx + 0x4]
        push 0x1
        push ecx
        push edx
        call dword ptr [spw_field_flags_or_540350]
        mov eax, dword ptr [ebx]
        push 0x1
        mov ecx, dword ptr [eax + 0xc4]
        push ecx
        call dword ptr [flag7c_bit10_update_49ebc0]
        mov edx, dword ptr [ebx]
        push 0x1
        mov eax, dword ptr [edx + 0xc4]
        push eax
        call dword ptr [flag7c_bit20_toggle_49ebf0]
        mov ecx, dword ptr [ebx]
        add esp, 0x1c
        mov dword ptr [ecx + 0x84], 0x0
        mov dword ptr [ebx + 0x30], 0x1
    L_46defb:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x3c
        ret
    L_46df05:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x3c
        ret
    L_46df12:
        mov edx, dword ptr [ebx]
        mov ecx, dword ptr [esp + 0x5c]
        mov eax, dword ptr [edx + 0xc4]
        add eax, 0x54
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        jmp L_46dfa3
    L_46df33:
        mov eax, dword ptr [ebx + 0x30]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x3c
        ret
    L_46df3e:
        cmp ebp, 0x24f
        jz L_46defb
        cmp ebp, 0xc15
        jnz L_46dfa3
        mov esi, dword ptr [esp + 0x5c]
        lea ecx, dword ptr [esp + 0x20]
        lea edx, dword ptr [esp + 0x14]
        push ecx
        lea eax, dword ptr [esi + 0x50]
        push edx
        push eax
        mov dword ptr [esp + 0x20], 0x0
        mov dword ptr [esp + 0x24], 0x3f800000
        mov dword ptr [esp + 0x28], 0x0
        call dword ptr [quat_rotate_vec3_53d050]
        mov edx, dword ptr [ebx]
        lea ecx, dword ptr [esp + 0x2c]
        add esi, 0x44
        push ecx
        mov eax, dword ptr [edx + 0xc8]
        push esi
        push 0x14
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x1c
        lea edi, dword ptr [ebx + 0x10]
    L_46df9c:
        mov ecx, 0x8
        rep movsd
    L_46dfa3:
        mov edx, dword ptr [esp + 0x5c]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x6c]
        mov ecx, esp
        mov dword ptr [ecx], ebp
        mov dword ptr [ecx + 0x4], edx
        mov edx, dword ptr [esp + 0x5c]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x60]
        push ecx
        push edx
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
RE_HOOK(0x46dbb0, fn_46dbb0, "8b 4c 24 04 83 ec 3c");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_46.cpp, table_entry_c0_46db40).
// Ruft u. a. grid_rows_draw_two_sided_46e8e0, sample_stop_4f4c70, node_release_492030, send_122_49ab00; Texte
// "sprites/effects/laserhits02.", "Export/Pows/sphere.pow"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem
// Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x46e050
__declspec(naked) int __cdecl fn_46e050() {
    __asm {
        sub esp, 0x24
        mov ecx, dword ptr [esp + 0x34]
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x38]
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x40]
        cmp eax, 0x213
        ja L_46e570
        cmp eax, 0x213
        jz L_46e1c2
        dec eax
        jz L_46e114
        dec eax
        jz L_46e0ab
        sub eax, 0xe
        jnz L_46e61c
        mov eax, dword ptr [ecx + 0x10]
        dec eax
        jnz L_46e61c
        push esi
        push ecx
        call dword ptr [grid_rows_draw_two_sided_46e8e0]
        add esp, 0x8
        jmp L_46e61c
    L_46e0ab:
        mov eax, dword ptr [esi + 0x64]
        xor ebp, ebp
        cmp eax, ebp
        jl L_46e0bd
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
    L_46e0bd:
        mov eax, dword ptr [esi + 0x4]
        cmp eax, ebp
        jz L_46e0d0
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x4], ebp
    L_46e0d0:
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [esi]
        mov ebx, eax
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebp
        jz L_46e61c
    L_46e0ed:
        mov edi, dword ptr [eax + 0x8]
        push eax
        push ebx
        call dword ptr [list_move_back_14_497300]
        push edi
        call dword ptr [spw_object_free_53f970]
        mov edx, dword ptr [esi]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x10
        cmp eax, ebp
        jnz L_46e0ed
        jmp L_46e61c
    L_46e114:
        xor ebp, ebp
        mov dword ptr [esi], ecx
        mov dword ptr [esi + 0x4], ebp
        mov dword ptr [esi + 0x64], 0xffffffff
        mov dword ptr [esi + 0x20], ebp
        mov dword ptr [esi + 0x1c], ebp
        mov dword ptr [esi + 0x3c], ebp
        mov dword ptr [esi + 0x4c], ebp
        mov dword ptr [esi + 0x50], ebp
        mov dword ptr [esi + 0x54], ebp
        mov dword ptr [esi + 0x68], ebp
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esp + 0x10]
        push 0x1
        push ecx
        mov edi, dword ptr [eax + 0x8]
        push 0x565190
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov dword ptr [esp + 0x24], 0x3e400000
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e400000
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], edx
        lea ecx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], eax
        push 0x41800000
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
        mov dword ptr [esp + 0x58], ebp
        mov dword ptr [esp + 0x5c], ebp
        mov dword ptr [esp + 0x50], 0x3f700000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x74], eax
        jmp L_46e61c
    L_46e1c2:
        mov eax, dword ptr [esi + 0x20]
        mov ebx, 0x1
        cmp eax, ebx
        jnz L_46e22a
        test byte ptr [esi + 0x4c], 0x2
        jz L_46e1fd
        mov eax, dword ptr [esi + 0x4]
        xor ebp, ebp
        cmp eax, ebp
        jz L_46e216
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x4], ebp
        mov dword ptr [esi + 0x20], ebp
        mov dword ptr [esi + 0x1c], ebp
        mov dword ptr [esi + 0x3c], ebp
        mov dword ptr [esi + 0x50], ebp
        mov dword ptr [esi + 0x4c], ebp
        jmp L_46e61c
    L_46e1fd:
        mov eax, dword ptr [esi]
        xor ebp, ebp
        push ebp
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_46e216:
        mov dword ptr [esi + 0x20], ebp
        mov dword ptr [esi + 0x1c], ebp
        mov dword ptr [esi + 0x3c], ebp
        mov dword ptr [esi + 0x50], ebp
        mov dword ptr [esi + 0x4c], ebp
        jmp L_46e61c
    L_46e22a:
        mov al, byte ptr [esi + 0x4c]
        xor ebp, ebp
        test al, 0x4
        jz L_46e2ca
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [esi + 0x70]
        fst dword ptr [esi + 0x70]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_46e2ca
        test byte ptr [esi + 0x4c], 0x10
        jz L_46e26f
        lea ecx, dword ptr [esp + 0x2c]
        push ebp
        push ecx
        push 0x1c15
        push edi
        mov dword ptr [esp + 0x3c], ebp
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_46e2ca
    L_46e26f:
        mov edx, dword ptr [esi + 0x6c]
        push ebp
        push edx
        push 0x11a
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edi, eax
        add esp, 0x10
        cmp edi, ebp
        jz L_46e2c2
        mov eax, dword ptr [edi + 0x1c]
        push eax
        call dword ptr [id_class_41fae0]
        add esp, 0x4
        cmp eax, 0x3
        push ebp
        push ebp
        jz L_46e2ae
        mov ecx, dword ptr [edi + 0xcc]
        push 0x242
        push ecx
        jmp L_46e2ba
    L_46e2ae:
        mov edx, dword ptr [edi + 0xcc]
        push 0x25b
        push edx
    L_46e2ba:
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_46e2c2:
        mov eax, dword ptr [esi + 0x4c]
        and al, 0xfb
        mov dword ptr [esi + 0x4c], eax
    L_46e2ca:
        cmp dword ptr [esi + 0x1c], ebx
        jnz L_46e3a9
        mov eax, dword ptr [esi + 0x48]
        dec eax
        jz L_46e37c
        dec eax
        jz L_46e336
        dec eax
        jnz L_46e443
        cmp dword ptr [esi + 0x58], ebp
        jbe L_46e32b
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x5c]
        fst dword ptr [esi + 0x5c]
        fcomp dword ptr ds:[0x55c5e8]
        fnstsw ax
        test ah, 0x41
        jnz L_46e443
        push esi
        call dword ptr [effect_add_46f180]
        fld dword ptr [esi + 0x5c]
        fsub dword ptr ds:[0x55c5e8]
        mov eax, dword ptr [esi + 0x58]
        add esp, 0x4
        add eax, -0x2
        mov dword ptr [esi + 0x58], eax
        fstp dword ptr [esi + 0x5c]
        jmp L_46e443
    L_46e32b:
        mov dword ptr [esi + 0x58], ebp
        mov dword ptr [esi + 0x20], ebx
        jmp L_46e443
    L_46e336:
        mov ecx, dword ptr [esi + 0x14]
        mov eax, 0xaaaaaaab
        mul ecx
        shr edx, 0x1
        mov eax, ecx
        mov ecx, dword ptr [esi + 0x58]
        sub eax, edx
        cmp ecx, eax
        jz L_46e371
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x5c]
        fst dword ptr [esi + 0x5c]
        fcomp dword ptr ds:[0x55c5e8]
        fnstsw ax
        test ah, 0x41
        jnz L_46e443
        push esi
        call dword ptr [effect_add_46f180]
        jmp L_46e3e9
    L_46e371:
        mov dword ptr [esi + 0x58], eax
        mov dword ptr [esi + 0x20], ebx
        jmp L_46e443
    L_46e37c:
        cmp dword ptr [esi + 0x3c], ebp
        jz L_46e443
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [esi + 0x40]
        fst dword ptr [esi + 0x40]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_46e443
        mov dword ptr [esi + 0x20], ebx
        jmp L_46e443
    L_46e3a9:
        cmp dword ptr [esi + 0x68], ebp
        jz L_46e443
        mov eax, dword ptr [esi + 0x48]
        sub eax, 0x2
        jz L_46e403
        dec eax
        jnz L_46e443
        mov eax, dword ptr [esi + 0x14]
        mov ecx, dword ptr [esi + 0x58]
        cmp ecx, eax
        jz L_46e3fe
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x5c]
        fst dword ptr [esi + 0x5c]
        fcomp dword ptr ds:[0x55c5e8]
        fnstsw ax
        test ah, 0x41
        jnz L_46e443
        push esi
        call dword ptr [effect_add_46f180]
    L_46e3e9:
        fld dword ptr [esi + 0x5c]
        fsub dword ptr ds:[0x55c5e8]
        mov eax, dword ptr [esi + 0x58]
        add esp, 0x4
        add eax, 0x2
        fstp dword ptr [esi + 0x5c]
    L_46e3fe:
        mov dword ptr [esi + 0x58], eax
        jmp L_46e443
    L_46e403:
        cmp dword ptr [esi + 0x58], ebp
        jbe L_46e440
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x5c]
        fst dword ptr [esi + 0x5c]
        fcomp dword ptr ds:[0x55c5e8]
        fnstsw ax
        test ah, 0x41
        jnz L_46e443
        push esi
        call dword ptr [effect_add_46f180]
        fld dword ptr [esi + 0x5c]
        fsub dword ptr ds:[0x55c5e8]
        mov eax, dword ptr [esi + 0x58]
        add esp, 0x4
        add eax, -0x2
        mov dword ptr [esi + 0x58], eax
        fstp dword ptr [esi + 0x5c]
        jmp L_46e443
    L_46e440:
        mov dword ptr [esi + 0x58], ebp
    L_46e443:
        mov eax, dword ptr [esi + 0x4c]
        test al, 0x1
        jz L_46e4a4
        mov eax, dword ptr [esi + 0x50]
        fld dword ptr [esi + 0x34]
        cmp eax, ebp
        jz L_46e47c
        fcomp dword ptr ds:[0x55c720]
        fnstsw ax
        test ah, 0x41
        jnz L_46e474
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [esi + 0x34]
        fst dword ptr [esi + 0x34]
        fstp dword ptr [esi + 0x38]
        jmp L_46e546
    L_46e474:
        mov dword ptr [esi + 0x50], ebp
        jmp L_46e546
    L_46e47c:
        fcomp dword ptr ds:[0x55c71c]
        fnstsw ax
        test ah, 0x1
        jz L_46e49c
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x34]
        fst dword ptr [esi + 0x34]
        fstp dword ptr [esi + 0x38]
        jmp L_46e546
    L_46e49c:
        mov dword ptr [esi + 0x50], ebx
        jmp L_46e546
    L_46e4a4:
        test al, 0x20
        jz L_46e4dc
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x34]
        fld qword ptr ds:[0x55c390]
        call dword ptr [crt_cintrindisp2_stub_54e29a]
        fstp dword ptr [esi + 0x34]
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c33c]
        fsubr dword ptr [esi + 0x38]
        fld qword ptr ds:[0x55c390]
        call dword ptr [crt_cintrindisp2_stub_54e29a]
        fstp dword ptr [esi + 0x38]
        jmp L_46e546
    L_46e4dc:
        test al, 0x40
        jz L_46e546
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c51c]
        call dword ptr [__ftol]
        mov ecx, dword ptr [esi + 0x60]
        mov edi, dword ptr [esi + 0x54]
        mov edx, ecx
        shr edx, 0x18
        cmp edi, ebp
        jz L_46e51e
        add edx, eax
        cmp edx, 0xff
        jc L_46e514
        mov dword ptr [esi + 0x54], ebp
        or ecx, 0xff000000
        jmp L_46e543
    L_46e514:
        shl eax, 0x18
        add eax, ecx
        mov dword ptr [esi + 0x60], eax
        jmp L_46e546
    L_46e51e:
        sub edx, eax
        cmp edx, 0x30
        jc L_46e534
        cmp edx, 0xff
        ja L_46e534
        shl eax, 0x18
        sub ecx, eax
        jmp L_46e543
    L_46e534:
        and ecx, 0xffffff
        mov dword ptr [esi + 0x54], ebx
        add ecx, 0x60000000
    L_46e543:
        mov dword ptr [esi + 0x60], ecx
    L_46e546:
        cmp dword ptr [esi + 0x3c], ebp
        jz L_46e61c
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000003
        jns L_46e560
        dec eax
        or eax, 0xfffffffc
        inc eax
    L_46e560:
        dec eax
        neg eax
        sbb eax, eax
        neg eax
        inc eax
        mov dword ptr [esi + 0x3c], eax
        jmp L_46e61c
    L_46e570:
        sub eax, 0x1c14
        jz L_46e64f
        dec eax
        jz L_46e590
        dec eax
        jnz L_46e61c
        mov eax, dword ptr [esi + 0x68]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x24
        ret
    L_46e590:
        mov eax, dword ptr [esp + 0x44]
        mov ebx, dword ptr [esi + 0x48]
        mov edi, 0x1
        xor ebp, ebp
        mov dword ptr [esi + 0x1c], edi
        mov ecx, dword ptr [eax]
        mov eax, dword ptr [esi + 0x64]
        mov dword ptr [esi + 0x48], ecx
        cmp eax, ebp
        mov dword ptr [esi + 0x5c], ebp
        mov dword ptr [esi + 0x68], ebp
        jl L_46e5d1
        push eax
        call dword ptr [sample_stop_4f4c70]
        lea edx, dword ptr [esi + 0x24]
        push edx
        push 0xd1
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0xc
        mov dword ptr [esi + 0x64], 0xffffffff
    L_46e5d1:
        mov eax, dword ptr [esi + 0x48]
        dec eax
        jz L_46e60f
        dec eax
        jz L_46e5fa
        dec eax
        jz L_46e5e5
        mov dword ptr [esi + 0x3c], ebp
        mov dword ptr [esi + 0x20], edi
        jmp L_46e61c
    L_46e5e5:
        cmp ebx, 0x2
        jnz L_46e5f5
        mov eax, dword ptr [esi + 0x14]
        mov ecx, dword ptr [esi + 0x58]
        sub eax, ecx
        mov dword ptr [esi + 0x58], eax
    L_46e5f5:
        mov dword ptr [esi + 0x3c], ebp
        jmp L_46e61c
    L_46e5fa:
        cmp ebx, 0x3
        jnz L_46e60a
        mov ecx, dword ptr [esi + 0x14]
        mov eax, dword ptr [esi + 0x58]
        sub ecx, eax
        mov dword ptr [esi + 0x58], ecx
    L_46e60a:
        mov dword ptr [esi + 0x3c], ebp
        jmp L_46e61c
    L_46e60f:
        mov edx, dword ptr [esp + 0x44]
        mov dword ptr [esi + 0x3c], edi
        mov eax, dword ptr [edx + 0x4]
        mov dword ptr [esi + 0x40], eax
    L_46e61c:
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
    L_46e64f:
        mov edi, dword ptr [esp + 0x44]
        mov edx, dword ptr [edi + 0x4]
        mov dword ptr [esi + 0x44], edx
        mov eax, dword ptr [edi + 0x4]
        cmp eax, 0x4
        ja L_46e71d
        or ebx, 0xffffffff
        cmp eax, 0
        je L_46e66f
        cmp eax, 1
        je L_46e69e
        cmp eax, 2
        je L_46e6ca
        cmp eax, 3
        je L_46e6f6
        cmp eax, 4
        je L_46e702
        int 3  // Sprungtabelle 0x46e80c (5 Einträge), eax vorher geprüft
    L_46e66f:
        lea eax, dword ptr [esi + 0x8]
        push eax
        push eax
        push 0x565288
        call dword ptr [pow_fields_load_46e820]
        mov cl, byte ptr [edi + 0x1c]
        add esp, 0xc
        test cl, 0x8
        jz L_46e695
        mov dword ptr [esi + 0x60], 0xffffff00
        jmp L_46e717
    L_46e695:
        mov dword ptr [esi + 0x60], 0x40ffff00
        jmp L_46e717
    L_46e69e:
        lea eax, dword ptr [esi + 0x8]
        push eax
        push eax
        push 0x565288
        call dword ptr [pow_fields_load_46e820]
        mov cl, byte ptr [edi + 0x1c]
        add esp, 0xc
        test cl, 0x8
        jz L_46e6c1
        mov dword ptr [esi + 0x60], 0xff4040ff
        jmp L_46e717
    L_46e6c1:
        mov dword ptr [esi + 0x60], 0x404040ff
        jmp L_46e717
    L_46e6ca:
        lea eax, dword ptr [esi + 0x8]
        push eax
        push eax
        push 0x565288
        call dword ptr [pow_fields_load_46e820]
        mov cl, byte ptr [edi + 0x1c]
        add esp, 0xc
        test cl, 0x8
        jz L_46e6ed
        mov dword ptr [esi + 0x60], 0x4000e0
        jmp L_46e717
    L_46e6ed:
        mov dword ptr [esi + 0x60], 0x40a000e0
        jmp L_46e717
    L_46e6f6:
        lea eax, dword ptr [esi + 0x8]
        push eax
        push eax
        push 0x56565c
        jmp L_46e70c
    L_46e702:
        lea eax, dword ptr [esi + 0x8]
        push eax
        push eax
        push 0x56563c
    L_46e70c:
        call dword ptr [pow_fields_load_46e820]
        add esp, 0xc
        mov dword ptr [esi + 0x60], ebx
    L_46e717:
        xor ebp, ebp
        cmp eax, ebp
        jnz L_46e727
    L_46e71d:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x24
        ret
    L_46e727:
        mov eax, dword ptr [edi]
        lea ebx, dword ptr [edi + 0xc]
        mov edx, ebx
        mov dword ptr [esi + 0x30], eax
        lea ecx, dword ptr [esi + 0x24]
        mov eax, dword ptr [edx]
        mov dword ptr [ecx], eax
        mov eax, dword ptr [edx + 0x4]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esi]
        mov edx, dword ptr [edx + 0x8]
        add eax, 0x20
        mov dword ptr [ecx + 0x8], edx
        mov ecx, ebx
        mov edx, dword ptr [ecx]
        mov dword ptr [eax], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esi + 0x4]
        cmp eax, ebp
        mov dword ptr [esi + 0x3c], ebp
        mov dword ptr [esi + 0x34], 0x427c0000
        mov dword ptr [esi + 0x38], ebp
        mov dword ptr [esi + 0x1c], ebp
        mov dword ptr [esi + 0x20], ebp
        jnz L_46e790
        mov edx, dword ptr [esp + 0x38]
        push 0x1
        push 0x1
        push ebp
        push edx
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [esi + 0x4], eax
    L_46e790:
        cmp dword ptr [edi + 0x18], ebp
        jz L_46e7ae
        cmp dword ptr [esi + 0x64], -0x1
        jnz L_46e7ae
        push ebx
        push 0xd0
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0x8
        mov dword ptr [esi + 0x64], eax
        jmp L_46e7b5
    L_46e7ae:
        mov dword ptr [esi + 0x64], 0xffffffff
    L_46e7b5:
        mov eax, dword ptr [edi + 0x1c]
        mov dword ptr [esi + 0x68], 0x1
        mov dword ptr [esi + 0x4c], eax
        mov ecx, dword ptr [edi + 0x8]
        mov eax, ecx
        mov dword ptr [esi + 0x48], ecx
        sub eax, 0x2
        mov dword ptr [esi + 0x5c], ebp
        jz L_46e7da
        dec eax
        jnz L_46e7eb
        mov dword ptr [esi + 0x58], ebp
        jmp L_46e7eb
    L_46e7da:
        mov ecx, dword ptr [esi + 0x14]
        mov eax, 0xaaaaaaab
        mul ecx
        shr edx, 0x1
        sub ecx, edx
        mov dword ptr [esi + 0x58], ecx
    L_46e7eb:
        test byte ptr [esi + 0x4c], 0x4
        jz L_46e7fd
        mov edx, dword ptr [edi + 0x24]
        mov dword ptr [esi + 0x70], edx
        mov eax, dword ptr [edi + 0x20]
        mov dword ptr [esi + 0x6c], eax
    L_46e7fd:
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0x24
        ret
    }
}
RE_HOOK(0x46e050, fn_46e050, "83 ec 24 8b 4c 24 34");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_46.cpp, table_entry_e4_novabomb_464270).
// Ruft u. a. send_122_49ab00, list_first, list_move_back_14_497300, spw_object_free_53f970; Texte
// "Creating_Door_Type_[%d]", "Export/Pows/PodDoor_A.pow"; 3 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem
// Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x46f6c0
__declspec(naked) int __cdecl fn_46f6c0() {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x94
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        mov ebx, dword ptr [esp + 0xa4]
        push ebp
        mov ebp, dword ptr [eax + 0x8]
        push esi
        cmp ebx, 0x23b
        push edi
        ja L_46fdb1
        jz L_46fd9e
        cmp ebx, 0x215
        ja L_46fbaa
        jz L_46fb83
        cmp ebx, 0x118
        ja L_46fae4
        jz L_46fad6
        mov eax, ebx
        dec eax
        jz L_46f763
        dec eax
        jnz L_46fdf8
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [ebp + 0x4]
        mov edi, eax
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_46fdf8
    L_46f73b:
        mov esi, dword ptr [eax + 0x8]
        push eax
        push edi
        call dword ptr [list_move_back_14_497300]
        push esi
        call dword ptr [spw_object_free_53f970]
        mov edx, dword ptr [ebp + 0x4]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x10
        test eax, eax
        jnz L_46f73b
        jmp L_46fdf8
    L_46f763:
        mov eax, dword ptr [esp + 0xb4]
        mov edx, dword ptr [esp + 0xb8]
        mov dword ptr [ebp + 0x4], eax
        mov eax, dword ptr [edx + 0x38]
        mov dword ptr [ebp], ecx
        mov ecx, eax
        mov dword ptr [ebp + 0x3c], eax
        push ecx
        push 0x565768
        mov dword ptr [ebp + 0x48], 0x0
        call dword ptr [bt_log]
        mov eax, dword ptr [ebp + 0x3c]
        add esp, 0x8
        cmp eax, 0x6
        ja L_46f82f
        cmp eax, 0
        je L_46f7a7
        cmp eax, 1
        je L_46f7b7
        cmp eax, 2
        je L_46f7c7
        cmp eax, 3
        je L_46f7dc
        cmp eax, 4
        je L_46f7ef
        cmp eax, 5
        je L_46f803
        cmp eax, 6
        je L_46f813
        int 3  // Sprungtabelle 0x470020 (7 Einträge), eax vorher geprüft
    L_46f7a7:
        mov ecx, 0x6
        mov esi, 0x56574c
        lea edi, dword ptr [esp + 0x40]
        jmp L_46f821
    L_46f7b7:
        mov ecx, 0x6
        mov esi, 0x565730
        lea edi, dword ptr [esp + 0x40]
        jmp L_46f821
    L_46f7c7:
        mov ecx, 0x6
        mov esi, 0x565714
        lea edi, dword ptr [esp + 0x40]
        rep movsd
        movsw
        movsb
        jmp L_46f825
    L_46f7dc:
        mov ecx, 0x6
        mov esi, 0x5656f8
        lea edi, dword ptr [esp + 0x40]
        rep movsd
        movsb
        jmp L_46f825
    L_46f7ef:
        mov ecx, 0x7
        mov esi, 0x5656d8
        lea edi, dword ptr [esp + 0x40]
        rep movsd
        movsw
        jmp L_46f82f
    L_46f803:
        mov ecx, 0x8
        mov esi, 0x5656b4
        lea edi, dword ptr [esp + 0x40]
        jmp L_46f821
    L_46f813:
        mov ecx, 0x7
        mov esi, 0x565694
        lea edi, dword ptr [esp + 0x40]
    L_46f821:
        rep movsd
        movsw
    L_46f825:
        mov eax, dword ptr [ebp + 0x4]
        and dword ptr [eax + 0x18], 0xffbfffff
    L_46f82f:
        mov eax, dword ptr [ebp + 0x4]
        mov ebx, dword ptr [esp + 0xb8]
        push ebp
        mov edi, dword ptr [eax + 0x18]
        or edi, 0x10000000
        mov dword ptr [eax + 0x18], edi
        mov dword ptr [ebp + 0x40], 0x3f800000
        mov edx, dword ptr [ebx + 0x3c]
        mov dword ptr [ebp + 0x50], edx
        call dword ptr [smoke_sprite_add_4700c0]
        call dword ptr [send_122_49ab00]
        mov esi, eax
        mov eax, dword ptr [ebp + 0x4]
        add eax, 0x20
        push 0x0
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x18], ecx
        lea ecx, dword ptr [esp + 0x18]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x20], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x24], eax
        fld dword ptr [esp + 0x24]
        fadd dword ptr ds:[0x55c728]
        fstp dword ptr [esp + 0x24]
        call dword ptr [dispatch_a13_4918e0]
        mov ecx, 0xff000000
        mov dword ptr [ebp + 0x48], eax
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [ebp + 0x48]
        add esp, 0xc
        mov dword ptr [edx + 0x10], ecx
        mov eax, dword ptr [ebp + 0x48]
        push 0x3f800000
        mov dword ptr [eax + 0xc], ecx
        mov ecx, dword ptr [ebp + 0x48]
        mov dword ptr [ecx + 0x14], 0xff00ff00
        mov edx, dword ptr [ebp + 0x48]
        mov dword ptr [edx + 0x18], 0xffff0000
        mov eax, dword ptr [ebp + 0x4]
        mov edx, dword ptr [esi + 0xa0]
        mov edi, dword ptr [ebp + 0x38]
        mov eax, dword ptr [eax + 0x1c]
        and edi, 0x4
        lea ecx, dword ptr [eax + eax*4]
        shl ecx, 0x3
        sub ecx, eax
        mov eax, dword ptr [edx + ecx*4 + 0x44]
        lea ecx, dword ptr [esp + 0x14]
        push ecx
        mov dword ptr [ebp + 0x4c], eax
        mov dword ptr [ebp + 0x38], edi
        call dword ptr [sub_402450]
        lea edx, dword ptr [esp + 0x48]
        push eax
        push edx
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        xor eax, eax
        mov ecx, 0x8
        lea edi, dword ptr [esp + 0x20]
        add ebx, 0x8
        push 0x0
        rep stosd
        mov eax, dword ptr [ebx]
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x24], eax
        lea eax, dword ptr [esp + 0x24]
        mov ecx, dword ptr [ebx + 0x4]
        push eax
        mov dword ptr [esp + 0x2c], ecx
        mov ecx, dword ptr [esp + 0x18]
        mov edx, dword ptr [ebx + 0x8]
        push 0x0
        mov dword ptr [esp + 0x34], edx
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x3f800000
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x3f800000
        push 0x0
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        lea ebx, dword ptr [ebp + 0xc]
        add esp, 0x18
        mov dword ptr [esp + 0x1c], eax
        mov esi, 0x565680
        mov edi, ebx
    L_46f97a:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [esp + 0x1c]
        push edx
        push eax
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [edi], eax
        add esi, 0x4
        add esp, 0x8
        add edi, 0x4
        cmp esi, 0x565688
        jl L_46f97a
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x4
        test eax, eax
        jz L_46f9c3
        mov ecx, dword ptr [esp + 0x1c]
        push eax
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [ebp + 0x4]
        add edx, 0x30
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_46f9c3:
        mov eax, dword ptr [esp + 0xa8]
        lea edi, dword ptr [ebp + 0x18]
        mov ecx, 0x8
        lea esi, dword ptr [esp + 0x20]
        rep movsd
        xor esi, esi
        push esi
        push esi
        push 0x216
        push eax
        call dword ptr [input_dispatch]
        mov dword ptr [ebp + 0x8], eax
        mov dword ptr [eax + 0x24], esi
        mov ecx, dword ptr [ebp + 0x8]
        push esi
        mov dword ptr [ecx + 0x28], esi
        call dword ptr [fpu_sin]
        mov edx, dword ptr [ebp + 0x8]
        push esi
        fstp dword ptr [edx + 0x2c]
        call dword ptr [fpu_cos]
        mov eax, dword ptr [ebp + 0x8]
        mov dword ptr [esp + 0x28], ebp
        mov dword ptr [esp + 0x2c], esi
        fstp dword ptr [eax + 0x30]
        mov ecx, dword ptr [ebp + 0x4]
        mov edx, dword ptr [ebp + 0x8]
        add ecx, 0x20
        add edx, 0x18
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        lea eax, dword ptr [esp + 0x28]
        mov ecx, dword ptr [ecx + 0x8]
        push eax
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [ebp + 0x8]
        push 0x46f500
        mov dword ptr [edx + 0x34], 0x3f800000
        mov ecx, dword ptr [ebx]
        mov edx, dword ptr [ebp + 0x8]
        push ecx
        push esi
        push edx
        call dword ptr [event_insert_type_field_5421a0]
        mov ecx, dword ptr [ebp + 0x10]
        mov edx, dword ptr [ebp + 0x8]
        lea eax, dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x40], 0x1
        push eax
        push 0x46f500
        push ecx
        push esi
        push edx
        call dword ptr [event_insert_type_field_5421a0]
        mov eax, dword ptr [ebp + 0x8]
        add esp, 0x40
        mov edi, dword ptr [eax + 0xc]
        push esi
        or edi, 0x8000000
        push 0x9
        mov dword ptr [eax + 0xc], edi
        mov eax, dword ptr [ebx]
        mov ecx, dword ptr [ebp + 0x8]
        push esi
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [ebx]
        mov eax, dword ptr [ebp + 0x8]
        push esi
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
        mov dword ptr [ebp + 0x14], esi
        mov dword ptr [ebp + 0x38], esi
        mov dword ptr [ebp + 0x44], esi
        mov ecx, dword ptr [ebp + 0x4]
        push ecx
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [eax + 0x25c]
        push edx
        call dword ptr [grid_object_cells_update_4a6ca0]
        add esp, 0x8
        mov dword ptr [ebp + 0x54], 0x41200000
        jmp L_46fdf1
    L_46fad6:
        mov eax, dword ptr [ebp + 0x4]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_46fae4:
        mov eax, ebx
        sub eax, 0x213
        jz L_46fb02
        dec eax
        jnz L_46fdf8
        lea eax, dword ptr [ebp + 0x18]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_46fb02:
        mov eax, dword ptr [ebp + 0x48]
        test eax, eax
        jz L_46fb6b
        mov cl, byte ptr [eax + 0x40]
        mov ebx, 0x1
        test cl, bl
        jnz L_46fb64
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [ebp + 0x54]
        fst dword ptr [ebp + 0x54]
        fcomp dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, bl
        jnz L_46fb3b
        mov eax, dword ptr [ebp + 0x48]
        mov dword ptr [ebp + 0x54], 0x0
        or dword ptr [eax + 0x40], ebx
        jmp L_46fb64
    L_46fb3b:
        mov eax, dword ptr [ebp + 0x4]
        fld dword ptr [eax + 0x84]
        call dword ptr [__ftol]
        mov dword ptr [esp + 0x10], eax
        push ecx
        fild dword ptr [esp + 0x14]
        mov ecx, dword ptr [ebp + 0x48]
        fdiv dword ptr [ebp + 0x4c]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [dispatch_a15_491930]
        add esp, 0x8
    L_46fb64:
        mov ebx, dword ptr [esp + 0xb0]
    L_46fb6b:
        test byte ptr [ebp + 0x38], 0x8
        jz L_46fdf8
        push ebp
        call dword ptr [fade_field64_4702e0]
        add esp, 0x4
        jmp L_46fdf8
    L_46fb83:
        push 0x0
        push 0x0
        push 0x216
        push ecx
        call dword ptr [input_dispatch]
        lea esi, dword ptr [ebp + 0x18]
        lea edi, dword ptr [eax + 0x18]
        mov ecx, 0x8
        mov dword ptr [ebp + 0x8], eax
        add esp, 0x10
        rep movsd
        jmp L_46fdf8
    L_46fbaa:
        lea eax, dword ptr [ebx - 0x216]
        cmp eax, 0x19
        ja L_46fdf8
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_470054]
        cmp edx, 0
        je L_46fbc8
        cmp edx, 1
        je L_46fbe5
        cmp edx, 2
        je L_46fc28
        cmp edx, 3
        je L_46fbf5
        cmp edx, 4
        je L_46fd61
        cmp edx, 5
        je L_46fdf8
        int 3  // Sprungtabelle 0x47003c (6 Einträge), edx vorher geprüft
    L_46fbc8:
        mov eax, dword ptr [ebp + 0x4]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov eax, dword ptr [eax + 0x8]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_46fbe5:
        mov dword ptr [esp + 0xb4], 0x0
        jmp L_46fdf8
    L_46fbf5:
        mov ecx, dword ptr [ebp + 0x4]
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_46fc1b
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_46fc1b:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_46fc28:
        mov ecx, dword ptr [ebp + 0x4]
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_46fc49
        mov eax, dword ptr [ecx + 0x14]
        test eax, eax
        jz L_46fdf8
    L_46fc49:
        mov eax, dword ptr [ebp + 0x48]
        xor esi, esi
        cmp eax, esi
        mov ebx, 0x1
        jz L_46fc73
        test byte ptr [eax + 0x40], bl
        jz L_46fc73
        mov edx, dword ptr [esp + 0xa8]
        push esi
        push esi
        push 0x23f
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_46fc73:
        mov ecx, dword ptr [esp + 0xb8]
        mov eax, dword ptr [ebp + 0x4]
        fld dword ptr [ecx]
        fadd dword ptr [eax + 0x84]
        fstp dword ptr [eax + 0x84]
        mov ecx, dword ptr [ebp + 0x4]
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_46fdf1
        test byte ptr [ebp + 0x38], bl
        jz L_46fcb8
        mov edx, dword ptr [ebp + 0x4c]
        mov dword ptr [ecx + 0x84], edx
        jmp L_46fdf1
    L_46fcb8:
        mov dword ptr [ecx + 0x14], esi
        mov eax, dword ptr [ebp + 0x4]
        push 0x3f000000
        push 0x9
        mov ecx, dword ptr [eax + 0x18]
        push esi
        and ecx, 0xffbfffff
        push 0x53f5d0
        mov dword ptr [eax + 0x18], ecx
        mov eax, dword ptr [ebp + 0x5c]
        mov ecx, dword ptr [ebp + 0x58]
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [ebp + 0x5c]
        mov eax, dword ptr [ebp + 0x58]
        push esi
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [ebp + 0x58]
        mov edx, dword ptr [eax + 0xc]
        and edx, 0xffffffbf
        mov dword ptr [eax + 0xc], edx
        mov eax, dword ptr [ebp + 0x58]
        mov ecx, dword ptr [eax + 0xc]
        and ch, 0xfd
        mov dword ptr [eax + 0xc], ecx
        mov ecx, dword ptr [ebp + 0x4]
        add ecx, 0x20
        push ecx
        push 0x316
        call dword ptr [sound_play_plain_volume_4f4c10]
        mov eax, dword ptr [ebp + 0x48]
        add esp, 0x30
        cmp eax, esi
        jz L_46fd33
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [ebp + 0x48], esi
    L_46fd33:
        mov eax, dword ptr [ebp + 0x8]
        cmp eax, esi
        jz L_46fd3e
        or dword ptr [eax + 0xc], 0x40
    L_46fd3e:
        mov ebp, dword ptr [ebp + 0x4]
        mov edx, dword ptr [ebp + 0x1c]
        mov eax, dword ptr [ebp + 0x10]
        push edx
        push eax
        push 0x23e
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_46fdf1
    L_46fd61:
        mov al, byte ptr [ebp + 0x38]
        mov ebx, 0x1
        test al, bl
        jz L_46fd92
        mov ecx, dword ptr [ebp + 0x4]
        push 0x0
        mov edx, dword ptr [ecx + 0x10]
        push edx
        push 0x922
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        push ebx
        push ebp
        call dword ptr [spw_fade_set_46f3c0]
        add esp, 0x18
        jmp L_46fdf1
    L_46fd92:
        push ebx
        push ebp
        call dword ptr [spw_fade_set_46f280]
        add esp, 0x8
        jmp L_46fdf1
    L_46fd9e:
        mov eax, dword ptr [esp + 0xb4]
        push eax
        push ebp
        call dword ptr [spw_fade_set_46f280]
        add esp, 0x8
        jmp L_46fdf8
    L_46fdb1:
        cmp ebx, 0xc15
        ja L_46fdf8
        jz L_46ffd1
        lea eax, dword ptr [ebx - 0x23c]
        cmp eax, 0x14
        ja L_46fdf8
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_47009c]
        cmp ecx, 0
        je L_46ff3b
        cmp ecx, 1
        je L_46ff6a
        cmp ecx, 2
        je L_46fdd9
        cmp ecx, 3
        je L_46fe8f
        cmp ecx, 4
        je L_46ff2c
        cmp ecx, 5
        je L_46fe3a
        cmp ecx, 6
        je L_46ffbb
        cmp ecx, 7
        je L_46febb
        cmp ecx, 8
        je L_46ff83
        cmp ecx, 9
        je L_46fead
        cmp ecx, 10
        je L_46fdf8
        int 3  // Sprungtabelle 0x470070 (11 Einträge), ecx vorher geprüft
    L_46fdd9:
        mov ebp, dword ptr [ebp + 0x48]
        test ebp, ebp
        jz L_46fdf8
        mov eax, dword ptr [ebp + 0x40]
        mov ebx, 0x1
        test al, bl
        jz L_46fe36
        and al, 0xfe
    L_46fdee:
        mov dword ptr [ebp + 0x40], eax
    L_46fdf1:
        mov ebx, dword ptr [esp + 0xb0]
    L_46fdf8:
        mov ecx, dword ptr [esp + 0xb4]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0xc4]
        mov eax, esp
        mov dword ptr [eax], ebx
        mov dword ptr [eax + 0x4], ecx
        mov ecx, dword ptr [esp + 0xb4]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0xb8]
        push eax
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_46fe36:
        or eax, ebx
        jmp L_46fdee
    L_46fe3a:
        mov edx, dword ptr [ebp + 0x4]
        mov eax, dword ptr [ebp + 0x8]
        add edx, 0x20
        add eax, 0x18
        push ebp
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [ebp + 0x4]
        mov ecx, dword ptr [ebp + 0x48]
        add eax, 0x20
        add ecx, 0x1c
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        mov eax, dword ptr [ebp + 0x48]
        fld dword ptr [eax + 0x24]
        fadd dword ptr ds:[0x55c3ec]
        fstp dword ptr [eax + 0x24]
        call dword ptr [bughole_explosion_create_470160]
        add esp, 0x4
        jmp L_470000
    L_46fe8f:
        mov eax, dword ptr [ebp + 0x4]
        push 0x0
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_46fdf8
    L_46fead:
        lea eax, dword ptr [ebp + 0x40]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_46febb:
        cmp dword ptr [ebp + 0x3c], 0x4
        jnz L_46feff
        mov ecx, dword ptr [ebp + 0x4]
        mov eax, dword ptr [esp + 0xb4]
        add ecx, 0x20
        mov edx, eax
        mov esi, dword ptr [ecx]
        mov dword ptr [edx], esi
        mov esi, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], esi
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [ebp + 0x4]
        fld dword ptr [edx + 0x28]
        fsub dword ptr ds:[0x55c30c]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_46feff:
        mov eax, dword ptr [ebp + 0x4]
        mov ecx, dword ptr [esp + 0xb4]
        add eax, 0x20
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_46ff2c:
        mov ecx, dword ptr [esp + 0xb4]
        mov dword ptr [ebp + 0x50], ecx
        jmp L_46fdf8
    L_46ff3b:
        mov edx, dword ptr [ebp + 0x4]
        push 0x0
        mov eax, dword ptr [edx + 0x10]
        push eax
        push 0x922
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esp + 0xc4]
        push ecx
        push ebp
        call dword ptr [spw_fade_set_46f3c0]
        add esp, 0x18
        jmp L_46fdf8
    L_46ff6a:
        mov eax, dword ptr [esp + 0xb4]
        test eax, eax
        jz L_46fdf8
        mov edx, eax
        mov dword ptr [ebp + 0x44], edx
        jmp L_46fdf8
    L_46ff83:
        mov eax, dword ptr [ebp + 0x3c]
        cmp eax, 0x3
        jz L_46ffab
        cmp eax, 0x5
        jz L_46ffab
        cmp eax, 0x6
        jz L_46ffab
        mov eax, dword ptr [ebp + 0x50]
        neg eax
        sbb eax, eax
        and eax, 0x3
        inc eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_46ffab:
        mov eax, 0x9
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_46ffbb:
        mov eax, dword ptr [ebp + 0x38]
        pop edi
        and eax, 0xff
        pop esi
        pop ebp
        and eax, 0x1
        pop ebx
        add esp, 0x94
        ret
    L_46ffd1:
        mov eax, dword ptr [esp + 0xb4]
        mov edi, dword ptr [ebp + 0x8]
        add eax, 0x44
        add edi, 0x18
        mov ecx, 0x8
        mov esi, eax
        rep movsd
        mov ecx, dword ptr [ebp + 0x4]
        mov edx, dword ptr [eax]
        add ecx, 0x20
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
    L_470000:
        mov ecx, dword ptr [ebp + 0x4]
        push ecx
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [eax + 0x25c]
        push edx
        call dword ptr [grid_object_cells_update_4a6ca0]
        add esp, 0x8
        jmp L_46fdf8
    }
}
RE_HOOK(0x46f6c0, fn_46f6c0, "8b 4c 24 04 81 ec 94 00 00 00");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_47.cpp, table_entry_f0_4770f0).
// Ruft u. a. bt_log, send_122_49ab00, list_first, list_move_back_14_497300; Texte "[FlyBy_Destroying]_..._Destr",
// "Unknown_plane_type!"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und
// Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x470520
__declspec(naked) int __cdecl fn_470520() {
    __asm {
        sub esp, 0x28
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x34]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov ebx, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x44]
        cmp eax, 0x8
        ja L_470b40
        jz L_470797
        dec eax
        jz L_4705bd
        dec eax
        jnz L_470bc7
        push 0x56580c
        call dword ptr [bt_log]
        call dword ptr [send_122_49ab00]
        lea edi, dword ptr [ebx + 0x10]
        mov ebp, eax
        push edi
        call dword ptr [list_first]
        add esp, 0x8
        test eax, eax
        jz L_470592
    L_47056f:
        mov esi, dword ptr [eax + 0x8]
        push eax
        push ebp
        call dword ptr [list_move_back_14_497300]
        push esi
        call dword ptr [spw_object_free_53f970]
        push esi
        call dword ptr [node_recycle_by_key_511d90]
        push edi
        call dword ptr [list_first]
        add esp, 0x14
        test eax, eax
        jnz L_47056f
    L_470592:
        push 0x1
        push ebx
        call dword ptr [node_slot_release_4713a0]
        mov eax, dword ptr [ebx + 0x18]
        add esp, 0x8
        test eax, eax
        jz L_470bc7
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [ebx + 0x18], 0x0
        jmp L_470bc7
    L_4705bd:
        mov ecx, 0xad
        xor eax, eax
        mov edi, ebx
        rep stosd
        mov eax, dword ptr [esp + 0x4c]
        xor edi, edi
        mov dword ptr [ebx + 0x8], eax
        sub eax, edi
        mov dword ptr [ebx + 0x1c], ebp
        jz L_470603
        dec eax
        jz L_4705ed
        dec eax
        jz L_47061f
        push 0x5657f4
        call dword ptr [bt_fatal]
        add esp, 0x4
        jmp L_47061f
    L_4705ed:
        lea ecx, dword ptr [ebx + 0x4]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x5657dc
        jmp L_470617
    L_470603:
        lea edx, dword ptr [ebx + 0x4]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x5652a0
    L_470617:
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
    L_47061f:
        lea eax, dword ptr [ebx + 0x58]
        mov ecx, 0x3
    L_470627:
        mov dword ptr [eax - 0xc], edi
        mov dword ptr [eax], edi
        add eax, 0x4
        dec ecx
        jnz L_470627
        mov eax, dword ptr [ebx + 0x8]
        mov dword ptr [ebx + 0x2c], edi
        cmp eax, edi
        mov esi, 0x1
        jnz L_47065b
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        mov dword ptr [ebx + 0x48], 0x42a00000
        idiv ecx
        inc edx
        mov dword ptr [ebx + 0xc], edx
        jmp L_470672
    L_47065b:
        cmp eax, esi
        mov dword ptr [ebx + 0xc], esi
        jnz L_47066b
        mov dword ptr [ebx + 0x48], 0x42700000
        jmp L_470672
    L_47066b:
        mov dword ptr [ebx + 0x48], 0x42200000
    L_470672:
        mov eax, dword ptr [esp + 0x48]
        lea edx, dword ptr [ebx + 0x20]
        push esi
        push edi
        mov ecx, dword ptr [eax]
        push esi
        mov dword ptr [edx], ecx
        push ebp
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [edx + 0x8], eax
        call dword ptr [timer_add_537610]
        mov dword ptr [ebx + 0x18], eax
        mov eax, dword ptr [ebx + 0x8]
        add esp, 0x10
        cmp eax, esi
        mov dword ptr [ebx + 0x30], 0xffffffff
        jnz L_4706b1
        lea ecx, dword ptr [ebx + 0x64]
        push ecx
        push 0x2e7
        jmp L_470718
    L_4706b1:
        cmp eax, edi
        jnz L_4706c0
        lea edx, dword ptr [ebx + 0x64]
        push edx
        push 0x30a
        jmp L_470718
    L_4706c0:
        cmp eax, 0x2
        jnz L_470723
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        cmp dword ptr [ebx + 0x30], edi
        jge L_470723
        cmp edx, 0x4
        ja L_470723
        cmp edx, 0
        je L_4706e3
        cmp edx, 1
        je L_4706ee
        cmp edx, 2
        je L_4706f9
        cmp edx, 3
        je L_470704
        cmp edx, 4
        je L_47070f
        int 3  // Sprungtabelle 0x470bfc (5 Einträge), edx vorher geprüft
    L_4706e3:
        lea edx, dword ptr [ebx + 0x64]
        push edx
        push 0x14d
        jmp L_470718
    L_4706ee:
        lea eax, dword ptr [ebx + 0x64]
        push eax
        push 0x14e
        jmp L_470718
    L_4706f9:
        lea ecx, dword ptr [ebx + 0x64]
        push ecx
        push 0x14f
        jmp L_470718
    L_470704:
        lea edx, dword ptr [ebx + 0x64]
        push edx
        push 0x150
        jmp L_470718
    L_47070f:
        lea eax, dword ptr [ebx + 0x64]
        push eax
        push 0x151
    L_470718:
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0x8
        mov dword ptr [ebx + 0x30], eax
    L_470723:
        lea ecx, dword ptr [ebx + 0x10]
        push ecx
        call dword ptr [list_init]
        mov eax, dword ptr [ebx + 0x8]
        add esp, 0x4
        cmp eax, esi
        jnz L_47077e
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [ebx + 0x214]
        push esi
        push eax
        mov ebp, dword ptr [edx + 0x8]
        push 0x561218
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        add esp, 0x10
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        add ebx, 0x240
        push esi
        push ebx
        mov ebp, dword ptr [ecx + 0x8]
        push 0x561044
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        add esp, 0x10
    L_47077e:
        mov edx, dword ptr [esp + 0x3c]
        push edi
        push edi
        push 0x23c
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_470bc7
    L_470797:
        mov eax, dword ptr [ebx + 0x2c]
        test eax, eax
        jz L_470bc7
        call dword ptr [frame_seconds_avg]
        mov eax, dword ptr [ebx + 0x40]
        fstp dword ptr [esp + 0x10]
        test eax, eax
        jnz L_470b01
        fld dword ptr [esp + 0x10]
        fadd dword ptr [ebx + 0x34]
        mov eax, dword ptr [ebx + 0x30]
        test eax, eax
        fstp dword ptr [ebx + 0x34]
        jl L_4707d4
        lea ecx, dword ptr [ebx + 0x64]
        push ecx
        push eax
        call dword ptr [sound_set_entry_vec3_4f55d0]
        add esp, 0x8
    L_4707d4:
        fld dword ptr [ebx + 0x34]
        fcomp dword ptr [ebx + 0x3c]
        fnstsw ax
        test ah, 0x41
        jnz L_470809
        mov dword ptr [ebx + 0x40], 0x1
        lea ecx, dword ptr [ebx + 0x4c]
        mov edx, 0x3
        mov esi, 0x40
    L_4707f5:
        mov eax, dword ptr [ecx]
        test eax, eax
        jz L_4707fe
        or dword ptr [eax + 0xc], esi
    L_4707fe:
        add ecx, 0x4
        dec edx
        jnz L_4707f5
        jmp L_470af6
    L_470809:
        lea ebp, dword ptr [ebx + 0x4c]
        lea esi, dword ptr [ebx + 0x64]
        mov edi, ebp
        mov dword ptr [esp + 0x14], 0x3
    L_470819:
        cmp dword ptr [edi], 0x0
        jz L_47086b
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0x24]
        mov eax, esi
        fadd dword ptr [esi]
        fstp dword ptr [esi]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0x28]
        fadd dword ptr [esi + 0x4]
        fstp dword ptr [esi + 0x4]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0x2c]
        fadd dword ptr [esi + 0x8]
        fstp dword ptr [esi + 0x8]
        mov edx, dword ptr [edi]
        mov ecx, dword ptr [eax]
        add edx, 0x18
        mov dword ptr [edx], ecx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [edx + 0x8], eax
        mov ecx, dword ptr [edi + 0xc]
        mov edx, dword ptr [edi]
        push ecx
        push edx
        call dword ptr [cast_vector_from_quat_4704a0]
        add esp, 0x8
        jmp L_470896
    L_47086b:
        cmp dword ptr [ebx + 0x8], 0x2
        jnz L_470896
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0x24]
        fadd dword ptr [esi]
        fstp dword ptr [esi]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0x28]
        fadd dword ptr [esi + 0x4]
        fstp dword ptr [esi + 0x4]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0x2c]
        fadd dword ptr [esi + 0x8]
        fstp dword ptr [esi + 0x8]
    L_470896:
        mov eax, dword ptr [esp + 0x14]
        add edi, 0x4
        add esi, 0xc
        dec eax
        mov dword ptr [esp + 0x14], eax
        jnz L_470819
        mov eax, dword ptr [ebx + 0x8]
        test eax, eax
        jnz L_470af6
        call dword ptr [frame_seconds_get]
        fadd dword ptr [ebx + 0x268]
        fcom dword ptr ds:[0x55c388]
        fst dword ptr [ebx + 0x268]
        fnstsw ax
        test ah, 0x1
        jnz L_4709d2
        fsub dword ptr ds:[0x55c388]
        lea edi, dword ptr [ebx + 0x250]
        lea esi, dword ptr [ebx + 0x8c]
        mov dword ptr [esp + 0x10], edi
        mov dword ptr [esp + 0x14], ebp
        mov dword ptr [esp + 0x18], 0x3
        fstp dword ptr [ebx + 0x268]
    L_470900:
        cmp dword ptr [ebp], 0x0
        jz L_4709a5
        fld dword ptr [esi - 0x4]
        fmul dword ptr ds:[0x55c388]
        mov ebp, 0x2
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esi]
        fmul dword ptr ds:[0x55c388]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esi + 0x4]
        fmul dword ptr ds:[0x55c388]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esi + 0x1e0]
        fadd dword ptr [esi - 0x28]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esi + 0x1e4]
        fadd dword ptr [esi - 0x24]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esi + 0x1e8]
        fadd dword ptr [esi - 0x20]
        fstp dword ptr [esp + 0x28]
    L_47095c:
        mov eax, dword ptr [edi]
        test eax, eax
        jz L_470975
        lea ecx, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x20]
        push ecx
        push edx
        push eax
        call dword ptr [node_add_pos_pair_4a46f0]
        add esp, 0xc
    L_470975:
        fld dword ptr [esp + 0x20]
        fadd dword ptr [esi + 0x204]
        add edi, 0x4
        dec ebp
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x24]
        fadd dword ptr [esi + 0x208]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x28]
        fadd dword ptr [esi + 0x20c]
        fstp dword ptr [esp + 0x28]
        jnz L_47095c
    L_4709a5:
        mov ebp, dword ptr [esp + 0x14]
        mov edi, dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x18]
        add ebp, 0x4
        add edi, 0x8
        add esi, 0xc
        dec eax
        mov dword ptr [esp + 0x14], ebp
        mov dword ptr [esp + 0x10], edi
        mov dword ptr [esp + 0x18], eax
        jnz L_470900
        jmp L_470af6
    L_4709d2:
        lea ecx, dword ptr [ebx + 0x250]
        lea eax, dword ptr [ebx + 0x8c]
        fstp st
        mov dword ptr [esp + 0x10], ecx
        mov dword ptr [esp + 0x14], ebp
        mov dword ptr [esp + 0x1c], 0x3
    L_4709f0:
        cmp dword ptr [ebp], 0x0
        jz L_470ace
        fld dword ptr [eax - 0x4]
        fmul dword ptr ds:[0x55c388]
        mov dword ptr [esp + 0x18], 0x2
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [eax]
        fmul dword ptr ds:[0x55c388]
        mov edi, dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [eax + 0x4]
        fmul dword ptr ds:[0x55c388]
        mov esi, dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [eax + 0x1e0]
        fadd dword ptr [eax - 0x28]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [eax + 0x1e4]
        fadd dword ptr [eax - 0x24]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [eax + 0x1e8]
        fadd dword ptr [eax - 0x20]
        fstp dword ptr [esp + 0x28]
    L_470a57:
        mov edx, dword ptr [ecx]
        test edx, edx
        jz L_470a96
        mov edx, dword ptr [edx + 0x20]
        mov ebp, dword ptr [esp + 0x20]
        add edx, 0x8
        mov dword ptr [edx], ebp
        mov ebp, dword ptr [esp + 0x24]
        mov dword ptr [edx + 0x4], ebp
        mov ebp, dword ptr [esp + 0x28]
        mov dword ptr [edx + 0x8], ebp
        mov edx, dword ptr [ecx]
        mov ebp, dword ptr [esp + 0x34]
        mov edx, dword ptr [edx + 0x20]
        add edx, 0x14
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], esi
        mov dword ptr [edx + 0x8], ebp
        mov edx, dword ptr [ecx]
        mov ebp, dword ptr [edx + 0x20]
        mov edx, dword ptr [edx + 0x3c]
        mov dword ptr [ebp + 0x20], edx
    L_470a96:
        fld dword ptr [esp + 0x20]
        fadd dword ptr [eax + 0x204]
        mov edx, dword ptr [esp + 0x18]
        add ecx, 0x4
        dec edx
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x24]
        fadd dword ptr [eax + 0x208]
        mov dword ptr [esp + 0x18], edx
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x28]
        fadd dword ptr [eax + 0x20c]
        fstp dword ptr [esp + 0x28]
        jnz L_470a57
    L_470ace:
        mov ebp, dword ptr [esp + 0x14]
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [esp + 0x1c]
        add ebp, 0x4
        add ecx, 0x8
        add eax, 0xc
        dec edx
        mov dword ptr [esp + 0x14], ebp
        mov dword ptr [esp + 0x10], ecx
        mov dword ptr [esp + 0x1c], edx
        jnz L_4709f0
    L_470af6:
        mov eax, dword ptr [ebx + 0x40]
        test eax, eax
        jz L_470bc7
    L_470b01:
        mov eax, dword ptr [ebx + 0x30]
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [ebx + 0x30], 0xffffffff
        push 0x0
        push 0x0
        push 0x1c14
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esp + 0x4c]
        push 0x0
        push 0x0
        push 0x2
        push ecx
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x20
        jmp L_470bc7
    L_470b40:
        cmp eax, 0x10
        jz L_470b93
        cmp eax, 0x23c
        jnz L_470bc7
        mov eax, dword ptr [ebx + 0xc]
        cmp eax, 0x3
        ja L_470bc7
        fld dword ptr ds:[0x55c730]
        fdiv dword ptr [ebx + 0x48]
        xor esi, esi
        mov dword ptr [ebx + 0x2c], 0x1
        cmp eax, esi
        mov dword ptr [ebx + 0x34], esi
        mov dword ptr [ebx + 0x40], esi
        fstp dword ptr [ebx + 0x3c]
        fld dword ptr ds:[0x55c72c]
        fdiv dword ptr [ebx + 0x48]
        fstp dword ptr [ebx + 0x38]
        jbe L_470bc7
    L_470b7f:
        push esi
        push ebx
        call dword ptr [plane_slot_spawn_470c10]
        mov eax, dword ptr [ebx + 0xc]
        add esp, 0x8
        inc esi
        cmp esi, eax
        jc L_470b7f
        jmp L_470bc7
    L_470b93:
        mov eax, dword ptr [ebx + 0x8]
        mov esi, 0x1
        cmp eax, esi
        jnz L_470bc7
        mov eax, dword ptr [ebx + 0x4c]
        test eax, eax
        jz L_470bc7
        mov edx, dword ptr [esp + 0x48]
        mov eax, dword ptr [edx + 0x10]
        dec eax
        jnz L_470bc7
        mov eax, dword ptr [ebx + 0x21c]
        test eax, eax
        jz L_470bc7
        push esi
        mov eax, edx
        push ebx
        push eax
        call dword ptr [thrust_flames_draw_4713d0]
        add esp, 0xc
    L_470bc7:
        mov edx, dword ptr [esp + 0x44]
        mov eax, dword ptr [esp + 0x48]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x58]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esp + 0x4c]
        push eax
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0x4c]
        push ecx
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
RE_HOOK(0x470520, fn_470520, "83 ec 28 53 55 8b 6c 24 34");

// Nachrichtenfunktion des Tabelleneintrags 0xbf (eingetragen in text_49.cpp, k_entries_499db0_b), nur als Direktwert
// erreichbar. Ruft u. a. send_122_49ab00, list_first, list_move_back_14_497300, spw_object_free_53f970; Texte
// "Export/Pows/fortPlaceholder.", "Fort_Wall". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für
// Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x471d50
__declspec(naked) int __cdecl entry_bf_message_471d50(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0x30
        mov ecx, dword ptr [eax + 0x2c]
        push ebx
        push esi
        push edi
        mov edi, dword ptr [esp + 0x48]
        mov esi, dword ptr [ecx + 0x8]
        cmp edi, 0x218
        ja L_472060
        jz L_47202b
        cmp edi, 0x213
        ja L_472003
        jz L_471fbd
        mov eax, edi
        dec eax
        jz L_471e14
        dec eax
        jz L_471da5
        sub eax, 0x116
        jnz L_471de6
        mov eax, dword ptr [esi + 0x4]
        pop edi
        pop esi
        pop ebx
        add esp, 0x30
        ret
    L_471da5:
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi + 0x4]
        mov ebx, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_471de6
    L_471dbf:
        mov edi, dword ptr [eax + 0x8]
        push eax
        push ebx
        call dword ptr [list_move_back_14_497300]
        push edi
        call dword ptr [spw_object_free_53f970]
        mov eax, dword ptr [esi + 0x4]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x10
        test eax, eax
        jnz L_471dbf
    L_471de2:
        mov edi, dword ptr [esp + 0x48]
    L_471de6:
        mov eax, dword ptr [esp + 0x4c]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x5c]
        mov edx, esp
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], eax
        mov eax, dword ptr [esp + 0x4c]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x50]
        push edx
        push eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebx
        add esp, 0x30
        ret
    L_471e14:
        mov ecx, dword ptr [esp + 0x4c]
        lea edx, dword ptr [esp + 0xc]
        push 0x3f800000
        push edx
        mov dword ptr [esi + 0x4], ecx
        call dword ptr [sub_402450]
        push eax
        push 0x565868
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
        mov dword ptr [esp + 0x34], 0x0
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x38], 0x3f800000
        mov dword ptr [esp + 0x20], ecx
        lea ecx, dword ptr [esp + 0x20]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x28], edx
        mov edx, dword ptr [esp + 0x14]
        mov eax, dword ptr [eax + 0x8]
        push 0x0
        push 0x0
        push edx
        mov dword ptr [esp + 0x38], eax
        mov dword ptr [esp + 0x4c], 0x3f800000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov dword ptr [esi + 0x8], eax
        mov dword ptr [eax + 0x24], 0x0
        mov eax, dword ptr [esi + 0x8]
        push 0x0
        mov dword ptr [eax + 0x28], 0x0
        call dword ptr [fpu_sin]
        mov ecx, dword ptr [esi + 0x8]
        push 0x0
        fstp dword ptr [ecx + 0x2c]
        call dword ptr [fpu_cos]
        mov edx, dword ptr [esi + 0x8]
        add esp, 0x20
        fstp dword ptr [edx + 0x30]
        mov eax, dword ptr [esi + 0x4]
        mov ecx, dword ptr [esi + 0x8]
        add eax, 0x20
        add ecx, 0x18
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esi + 0x8]
        mov dword ptr [ecx + 0x34], 0x3f800000
        mov eax, dword ptr [esi + 0x8]
        mov edi, dword ptr [eax + 0xc]
        or edi, 0x200
        mov dword ptr [eax + 0xc], edi
        mov edx, dword ptr [esi + 0x8]
        lea edi, dword ptr [esi + 0xc]
        add edx, 0x18
        push edi
        push edx
        push 0x56585c
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_c8_54ab50]
        mov eax, dword ptr [esi + 0x8]
        add esp, 0x10
        lea ebx, dword ptr [esi + 0x10]
        add eax, 0x18
        push ebx
        push eax
        push 0x565848
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_c8_54ab50]
        mov edi, dword ptr [edi]
        add esp, 0x10
        test edi, edi
        jz L_471f56
        mov edi, dword ptr [edi + 0x8]
        mov eax, dword ptr [edi + 0x20]
        and al, 0xfb
        mov dword ptr [edi + 0x20], eax
    L_471f56:
        mov ebx, dword ptr [ebx]
        test ebx, ebx
        jz L_471f67
        mov ebx, dword ptr [ebx + 0x8]
        mov eax, dword ptr [ebx + 0x20]
        or al, 0x4
        mov dword ptr [ebx + 0x20], eax
    L_471f67:
        mov eax, dword ptr [esi + 0x8]
        mov edx, dword ptr [eax + 0xc]
        or edx, 0x40
        mov dword ptr [eax + 0xc], edx
        mov eax, dword ptr [esi + 0x4]
        mov dword ptr [esi + 0x14], 0x0
        mov dword ptr [esi], 0x0
        mov ecx, dword ptr [eax + 0x18]
        and ch, 0xbf
        mov dword ptr [eax + 0x18], ecx
        mov dword ptr [esi + 0x18], 0x3f800000
        mov esi, dword ptr [esi + 0x4]
        test dword ptr [esi + 0x18], 0x400000
        jz L_471de2
        push esi
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [eax + 0x25c]
        push ecx
        call dword ptr [grid_object_cells_update_4a6ca0]
        add esp, 0x8
        jmp L_471de2
    L_471fbd:
        mov eax, dword ptr [esi + 0x14]
        test eax, eax
        jz L_471de6
        mov ebx, dword ptr [esi + 0x4]
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi + 0x4]
        mov eax, dword ptr [eax + 0xa0]
        fld dword ptr [ebx + 0x84]
        mov ecx, dword ptr [edx + 0x1c]
        push ecx
        lea edx, dword ptr [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        mov ecx, dword ptr [esi + 0x14]
        fdiv dword ptr [eax + edx*4 + 0x44]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [dispatch_a15_491930]
        add esp, 0x8
        jmp L_471de6
    L_472003:
        mov eax, edi
        sub eax, 0x214
        jz L_47201e
        sub eax, 0x2
        jnz L_471de6
    L_472015:
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, 0x30
        ret
    L_47201e:
        mov eax, dword ptr [esi + 0x4]
        add eax, 0x20
        pop edi
        pop esi
        pop ebx
        add esp, 0x30
        ret
    L_47202b:
        mov edx, dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0x10], 0x0
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x14], 0x0
        mov ecx, dword ptr [esp + 0x14]
        mov dword ptr [edx], eax
        mov dword ptr [esp + 0x18], 0x3f800000
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
        jmp L_471de6
    L_472060:
        cmp edi, 0x24f
        ja L_4720d2
        jz L_472015
        mov eax, edi
        sub eax, 0x219
        jz L_47208c
        sub eax, 0x3
        jnz L_471de6
        mov ecx, dword ptr [esi]
        xor eax, eax
        test ecx, ecx
        setnz al
        pop edi
        pop esi
        pop ebx
        add esp, 0x30
        ret
    L_47208c:
        mov ecx, dword ptr [esi + 0x4]
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_471de6
        push esi
        call dword ptr [state2_set_471c20]
        mov esi, dword ptr [esi + 0x4]
        add esp, 0x4
        mov edx, dword ptr [esi + 0x1c]
        mov eax, dword ptr [esi + 0x10]
        push edx
        push eax
        push 0x91b
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_471de6
    L_4720d2:
        cmp edi, 0x250
        jz L_472104
        cmp edi, 0x426
        jnz L_471de6
        mov ecx, dword ptr [esi + 0x4]
        push 0x0
        push ecx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_471de6
    L_472104:
        lea eax, dword ptr [esi + 0x18]
        pop edi
        pop esi
        pop ebx
        add esp, 0x30
        ret
    }
}
RE_HOOK(0x471d50, entry_bf_message_471d50, "8b 44 24 04 83 ec 30");

// Nachrichtenfunktion des Tabelleneintrags 0xbc (eingetragen in text_49.cpp, k_entries_499db0_b), nur als Direktwert
// erreichbar. Ruft u. a. crt_rand_54e0bf, sub_402450, file_load_dispatch_wrapper_545d20, send_122_49ab00; Texte
// "Export/Pows/rock03.pow", "Export/Pows/rock02.pow"; 4 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem
// Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x472440
__declspec(naked) int __cdecl entry_bc_message_472440(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x10c
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        mov ebx, dword ptr [esp + 0x124]
        push ebp
        push esi
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x124]
        push edi
        mov edi, dword ptr [esp + 0x12c]
        cmp eax, 0x21c
        ja L_473438
        cmp eax, 0x21c
        jz L_4735cb
        cmp eax, 0x118
        ja L_47330d
        jz L_473300
        dec eax
        cmp eax, 0x7
        ja L_4736a3
        cmp eax, 0
        je L_4724a1
        cmp eax, 1
        je L_472c27
        cmp eax, 2
        je L_4736a3
        cmp eax, 3
        je L_4736a3
        cmp eax, 4
        je L_4736a3
        cmp eax, 5
        je L_472ccf
        cmp eax, 6
        je L_4736a3
        cmp eax, 7
        je L_472ce4
        int 3  // Sprungtabelle 0x4736e8 (8 Einträge), eax vorher geprüft
    L_4724a1:
        xor ebp, ebp
        mov dword ptr [esi], edi
        mov dword ptr [esi + 0x8], ebp
        mov dword ptr [esi + 0x64], ebp
        cmp dword ptr [ebx + 0x38], ebp
        jnz L_4724b7
        mov dword ptr [ebx + 0x38], 0x64
    L_4724b7:
        mov ecx, dword ptr [ebx + 0x38]
        mov dword ptr [esp + 0x18], ebp
        mov dword ptr [esp + 0x14], ecx
        fild qword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c370]
        fstp dword ptr [esi + 0x20]
        cmp dword ptr [ebx + 0x3c], ebp
        jz L_4724dd
        mov eax, dword ptr [esi + 0x8]
        or ah, 0x4
        mov dword ptr [esi + 0x8], eax
    L_4724dd:
        lea edi, dword ptr [esi + 0x58]
        lea edx, dword ptr [ebx + 0x2c]
        mov eax, edi
        mov dword ptr [esp + 0x68], 0x0
        mov ecx, dword ptr [edx]
        mov dword ptr [esp + 0x6c], 0x0
        mov dword ptr [eax], ecx
        mov dword ptr [esp + 0x70], 0x0
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x74], 0x3f800000
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [esp + 0x38], 0x0
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esi]
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x3f800000
        mov dword ptr [esi + 0x68], ebp
        mov ecx, dword ptr [eax + 0x1c]
        add ecx, -0x33
        cmp ecx, 0x8
        ja L_472c06
        cmp ecx, 0
        je L_472550
        cmp ecx, 1
        je L_4725d0
        cmp ecx, 2
        je L_4728e4
        cmp ecx, 3
        je L_47290a
        cmp ecx, 4
        je L_472a0c
        cmp ecx, 5
        je L_472a82
        cmp ecx, 6
        je L_472af9
        cmp ecx, 7
        je L_472b23
        cmp ecx, 8
        je L_472b4d
        int 3  // Sprungtabelle 0x473708 (9 Einträge), ecx vorher geprüft
    L_472550:
        fld dword ptr [esi + 0x20]
        fmul dword ptr ds:[0x55c5f0]
        fstp dword ptr [esi + 0x20]
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        idiv ecx
        sub edx, ebp
        jz L_47259f
        dec edx
        jz L_472589
        dec edx
        jnz L_4725bb
        mov edx, dword ptr [esi + 0x20]
        lea eax, dword ptr [esp + 0x10]
        push edx
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x565a4c
        jmp L_4725b3
    L_472589:
        mov ecx, dword ptr [esi + 0x20]
        lea edx, dword ptr [esp + 0x10]
        push ecx
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x565a34
        jmp L_4725b3
    L_47259f:
        mov eax, dword ptr [esi + 0x20]
        lea ecx, dword ptr [esp + 0x10]
        push eax
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x565a1c
    L_4725b3:
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
    L_4725bb:
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [eax + 0x234]
        add eax, 0x234
        inc ecx
        mov dword ptr [eax], ecx
        jmp L_472610
    L_4725d0:
        fld dword ptr [esi + 0x20]
        fadd st, st
        fstp dword ptr [esi + 0x20]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4725e9
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4725e9:
        sub eax, ebp
        jz L_4728cb
        dec eax
        jnz L_472610
        mov edx, dword ptr [esi + 0x20]
        lea eax, dword ptr [esp + 0x10]
        push edx
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x565a00
    L_472608:
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
    L_472610:
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x38], 0x0
        fild dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x3c], 0x0
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c47c]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x14]
        mov edi, dword ptr [esp + 0x14]
        push edi
        call dword ptr [fpu_sin]
        fstp dword ptr [esp + 0x44]
        push edi
        call dword ptr [fpu_cos]
        add esp, 0x8
    L_47265a:
        fstp dword ptr [esp + 0x44]
    L_47265e:
        lea eax, dword ptr [esp + 0x58]
        lea ecx, dword ptr [esp + 0x38]
        push eax
        lea edx, dword ptr [esp + 0x6c]
        push ecx
        push edx
        call dword ptr [quat_mul_53cef0]
        lea eax, dword ptr [ebx + 0x8]
        add esp, 0xc
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x84], ecx
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x88], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x8c], eax
        mov eax, dword ptr [ecx + 0x1c]
        cmp eax, 0x33
        jz L_4726a9
        cmp eax, 0x34
        jz L_4726a9
        cmp eax, 0x35
        jnz L_4726c0
    L_4726a9:
        fld dword ptr [ecx + 0xa4]
        fmul dword ptr [esi + 0x20]
        fadd dword ptr [esp + 0x8c]
        fstp dword ptr [esp + 0x8c]
    L_4726c0:
        mov edx, dword ptr [esp + 0x5c]
        mov eax, dword ptr [esp + 0x60]
        mov ecx, dword ptr [esp + 0x58]
        mov dword ptr [esp + 0x94], edx
        lea edx, dword ptr [esp + 0x84]
        push ebp
        mov dword ptr [esp + 0x9c], eax
        mov eax, dword ptr [esp + 0x14]
        push edx
        mov dword ptr [esp + 0x98], ecx
        mov ecx, dword ptr [esp + 0x6c]
        push ebp
        push ebp
        push eax
        mov dword ptr [esp + 0xb0], ecx
        mov dword ptr [esp + 0xb4], 0x3f800000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        cmp eax, ebp
        jz L_472738
        mov dword ptr [eax + 0x8], edi
        mov ecx, dword ptr [esi]
        add ecx, 0x30
        push eax
        push ecx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_472738:
        mov edx, dword ptr [esp + 0x120]
        push ebp
        push ebp
        push 0x216
        push edx
        call dword ptr [input_dispatch]
        lea ecx, dword ptr [eax + 0x24]
        mov dword ptr [esi + 0x4], eax
        mov dword ptr [esi + 0xc], ebp
        mov dword ptr [esi + 0x1c], ebp
        mov dword ptr [esi + 0x34], ebp
        mov dword ptr [esi + 0x30], ebp
        mov dword ptr [esi + 0x10], ebp
        mov dword ptr [esi + 0x14], ebp
        mov dword ptr [esi + 0x18], ebp
        mov edi, dword ptr [ecx]
        lea edx, dword ptr [esi + 0x38]
        push eax
        mov dword ptr [edx], edi
        mov edi, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], edi
        mov edi, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], edi
        mov ecx, dword ptr [ecx + 0xc]
        mov dword ptr [edx + 0xc], ecx
        call dword ptr [object_sample_rgb_4970c0]
        mov eax, dword ptr [esi]
        add esp, 0x14
        test dword ptr [eax + 0x18], 0x400000
        jz L_4727a9
        push eax
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [eax + 0x25c]
        push edx
        call dword ptr [grid_object_cells_update_4a6ca0]
        add esp, 0x8
    L_4727a9:
        mov eax, dword ptr [esi + 0x8]
        mov dword ptr [esi + 0x4c], 0x3f800000
        test ah, 0x4
        jz L_4736a3
        mov dword ptr [esi + 0x54], ebp
        mov eax, dword ptr [ebx + 0x3c]
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x18], ebp
        fild qword ptr [esp + 0x14]
        mov eax, dword ptr [esi + 0x4]
        mov dword ptr [esp + 0xec], 0x2
        mov dword ptr [esp + 0x100], ebp
        mov dword ptr [esp + 0xfc], 0x40402000
        fmul dword ptr ds:[0x55c31c]
        add eax, 0x18
        push ebp
        fstp dword ptr [esp + 0xf4]
        fld dword ptr [eax + 0xb4]
        fmul dword ptr ds:[0x55c308]
        mov dword ptr [esp + 0xe4], 0x0
        mov dword ptr [esp + 0xf8], 0x3f2b851f
        mov dword ptr [esp + 0x11c], 0x40e4
        mov dword ptr [esp + 0x110], 0x3
        mov dword ptr [esp + 0x114], 0x6
        fstp dword ptr [esp + 0xe0]
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0xc8], ecx
        lea ecx, dword ptr [esp + 0xc8]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0xd0], edx
        push 0x1313
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0xdc], 0x0
        mov dword ptr [esp + 0xd8], eax
        mov dword ptr [esp + 0xe0], 0x0
        mov dword ptr [esp + 0xe4], 0x0
        call dword ptr [global_5b7ef4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, ebp
        mov dword ptr [esi + 0x50], eax
        jz L_4736a3
        lea edx, dword ptr [esp + 0xd0]
        lea ecx, dword ptr [esp + 0xc4]
        push edx
        push ecx
        push eax
        call dword ptr [node_add_pos_pair_4a46f0]
        add esp, 0xc
        jmp L_4736a3
    L_4728cb:
        mov ecx, dword ptr [esi + 0x20]
        lea edx, dword ptr [esp + 0x10]
        push ecx
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x5659e4
        jmp L_472608
    L_4728e4:
        fld dword ptr [esi + 0x20]
        fadd st, st
        lea ecx, dword ptr [esp + 0x10]
        fst dword ptr [esp + 0x14]
        mov eax, dword ptr [esp + 0x14]
        fstp dword ptr [esi + 0x20]
        push eax
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x5659c8
        jmp L_472608
    L_47290a:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        cmp edx, 0x4
        ja L_472944
        cmp edx, 0
        je L_472923
        cmp edx, 1
        je L_472991
        cmp edx, 2
        je L_4729ac
        cmp edx, 3
        je L_4729ca
        cmp edx, 4
        je L_4729e8
        int 3  // Sprungtabelle 0x47372c (5 Einträge), edx vorher geprüft
    L_472923:
        mov edx, dword ptr [esi]
        lea ecx, dword ptr [esp + 0x10]
        mov eax, dword ptr [edx + 0xa4]
        push eax
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x5659ac
    L_47293c:
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
    L_472944:
        mov edx, dword ptr [esi + 0x5c]
        fld dword ptr [edi]
        push edx
        push ecx
        fchs
        fstp dword ptr [esp]
        call dword ptr [fpu_atan2]
        fadd dword ptr ds:[0x55c338]
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x0
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x1c]
        mov edi, dword ptr [esp + 0x1c]
        push edi
        call dword ptr [fpu_sin]
        fstp dword ptr [esp + 0x4c]
        push edi
        call dword ptr [fpu_cos]
        add esp, 0x10
        jmp L_47265a
    L_472991:
        mov edx, dword ptr [esi]
        lea ecx, dword ptr [esp + 0x10]
        mov eax, dword ptr [edx + 0xa4]
        push eax
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x565990
        jmp L_47293c
    L_4729ac:
        mov edx, dword ptr [esi]
        lea ecx, dword ptr [esp + 0x10]
        mov eax, dword ptr [edx + 0xa4]
        push eax
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x565974
        jmp L_47293c
    L_4729ca:
        mov edx, dword ptr [esi]
        lea ecx, dword ptr [esp + 0x10]
        mov eax, dword ptr [edx + 0xa4]
        push eax
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x565958
        jmp L_47293c
    L_4729e8:
        mov edx, dword ptr [esi]
        push ecx
        lea eax, dword ptr [esp + 0x14]
        fld dword ptr [edx + 0xa4]
        fmul dword ptr [esi + 0x20]
        fstp dword ptr [esp]
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x56593c
        jmp L_47293c
    L_472a0c:
        mov ecx, dword ptr [eax + 0xa4]
        lea edx, dword ptr [esp + 0x10]
        push ecx
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56591c
        call dword ptr [file_load_dispatch_wrapper_545d20]
        push 0x1
        call dword ptr [table_58cd38_get4]
        add esp, 0x14
        test eax, eax
        jnz L_472944
        mov eax, dword ptr [esi]
        push 0x5b188c
        push ecx
        fld dword ptr [eax + 0xa4]
        fmul dword ptr ds:[0x55c3b0]
        add eax, 0x20
        fstp dword ptr [esp]
        push eax
        mov eax, dword ptr ds:[0x5d20fc]
        push eax
        call dword ptr [net_object_add_489930]
        add esp, 0x10
        cmp eax, ebp
        mov dword ptr [esi + 0x68], eax
        jz L_472944
        mov ecx, dword ptr ds:[0x5d20fc]
        push ecx
        call dword ptr [tree_rebuild_4897a0]
        add esp, 0x4
        jmp L_472944
    L_472a82:
        mov edx, dword ptr [eax + 0xa4]
        lea eax, dword ptr [esp + 0x10]
        push edx
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x565900
        call dword ptr [file_load_dispatch_wrapper_545d20]
        push 0x1
        call dword ptr [table_58cd38_get4]
        add esp, 0x14
        test eax, eax
        jnz L_472944
        mov eax, dword ptr [esi]
        push 0x5b188c
        push ecx
        mov ecx, dword ptr ds:[0x5d20fc]
        fld dword ptr [eax + 0xa4]
        fmul dword ptr ds:[0x55c73c]
        add eax, 0x20
        fstp dword ptr [esp]
        push eax
        push ecx
        call dword ptr [net_object_add_489930]
        add esp, 0x10
        cmp eax, ebp
        mov dword ptr [esi + 0x68], eax
        jz L_472944
        mov edx, dword ptr ds:[0x5d20fc]
        push edx
        call dword ptr [tree_rebuild_4897a0]
        add esp, 0x4
        jmp L_472944
    L_472af9:
        mov eax, dword ptr [esi + 0x20]
        lea ecx, dword ptr [esp + 0x10]
        push eax
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x5658e4
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov eax, dword ptr [esi]
        add esp, 0x10
        or dword ptr [eax + 0x18], 0x8000000
        jmp L_472610
    L_472b23:
        mov edx, dword ptr [esi + 0x20]
        lea eax, dword ptr [esp + 0x10]
        push edx
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x5658c8
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov eax, dword ptr [esi]
        add esp, 0x10
        or dword ptr [eax + 0x18], 0x8000000
        jmp L_472944
    L_472b4d:
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_472b76
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_472b76:
        sub eax, ebp
        jz L_472b93
        dec eax
        jnz L_472baf
        mov ecx, dword ptr [esi + 0x20]
        lea edx, dword ptr [esp + 0x10]
        push ecx
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x5658ac
        jmp L_472ba7
    L_472b93:
        mov eax, dword ptr [esi + 0x20]
        lea ecx, dword ptr [esp + 0x10]
        push eax
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x565890
    L_472ba7:
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
    L_472baf:
        lea edx, dword ptr [esp + 0x2c]
        lea edi, dword ptr [ebx + 0x8]
        push edx
        push edi
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [grid_tri_vec3_543f60]
        add esp, 0xc
        push edi
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [grid_tri_height_544540]
        fld dword ptr [esp + 0x3c]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x8
        fnstsw ax
        test ah, 0x41
        jnz L_472610
        lea eax, dword ptr [esp + 0x68]
        lea ecx, dword ptr [esp + 0x2c]
        push eax
        lea edx, dword ptr [esp + 0x4c]
        push ecx
        push edx
        call dword ptr [quat_from_vectors_53c310]
        add esp, 0xc
        jmp L_472610
    L_472c06:
        mov eax, dword ptr [esi + 0x20]
        lea ecx, dword ptr [esp + 0x10]
        push eax
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x565a1c
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        jmp L_47265e
    L_472c27:
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi]
        mov dword ptr [esp + 0x14], eax
        cmp dword ptr [edx + 0x1c], 0x33
        jnz L_472c3e
        dec dword ptr [eax + 0x234]
    L_472c3e:
        mov eax, dword ptr [esi + 0x64]
        xor ebp, ebp
        cmp eax, ebp
        jz L_472c53
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x64], ebp
    L_472c53:
        mov eax, dword ptr [esi + 0xc]
        cmp eax, ebp
        jz L_472c63
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
    L_472c63:
        mov eax, dword ptr [esi + 0x1c]
        cmp eax, ebp
        jz L_472c76
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x1c], ebp
    L_472c76:
        call dword ptr [engine_noop]
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x4
        cmp edi, ebp
        jz L_4736a3
    L_472c93:
        call dword ptr [engine_noop]
        mov ecx, dword ptr [esp + 0x14]
        mov ebx, dword ptr [edi + 0x8]
        push edi
        push ecx
        call dword ptr [list_move_back_14_497300]
        call dword ptr [engine_noop]
        push ebx
        call dword ptr [spw_object_free_53f970]
        call dword ptr [engine_noop]
        mov edx, dword ptr [esi]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x10
        cmp edi, ebp
        jnz L_472c93
        jmp L_4736a3
    L_472ccf:
        push esi
        call dword ptr [obj_kill_fx_sound_473780]
        add esp, 0x4
        mov dword ptr [esi + 0x64], 0x0
        jmp L_4736a3
    L_472ce4:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x54]
        mov eax, dword ptr [esi + 0x4]
        push eax
        fstp dword ptr [esi + 0x54]
        call dword ptr [object_sample_rgb_4970c0]
        lea ecx, dword ptr [esp + 0x3c]
        lea edx, dword ptr [esp + 0x6c]
        push ecx
        push edx
        call dword ptr [camera_points_4f02a0]
        mov ecx, dword ptr [esi]
        add esp, 0xc
        fld dword ptr [esp + 0x70]
        fsub dword ptr ds:[0x55c3ec]
        fcomp dword ptr [ecx + 0x28]
        fnstsw ax
        test ah, 0x41
        jnz L_472d2e
        push ecx
        call dword ptr [send_114_49ae00]
        add esp, 0x4
        jmp L_4736a3
    L_472d2e:
        mov eax, dword ptr [esi + 0x8]
        test al, 0x1
        jz L_4731d0
        call dword ptr [frame_seconds_avg]
        mov eax, dword ptr [esi]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c464]
        add eax, 0x20
        mov ecx, eax
        fsubr dword ptr [esi + 0x18]
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x78], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x7c], edx
        mov ecx, dword ptr [ecx + 0x8]
        fstp dword ptr [esi + 0x18]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0x10]
        mov dword ptr [esp + 0x80], ecx
        fadd dword ptr [eax]
        fstp dword ptr [eax]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0x14]
        mov eax, dword ptr [esi]
        fadd dword ptr [eax + 0x24]
        fstp dword ptr [eax + 0x24]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0x18]
        mov eax, dword ptr [esi]
        fadd dword ptr [eax + 0x28]
        fstp dword ptr [eax + 0x28]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0x30]
        fadd dword ptr [esi + 0x34]
        fst dword ptr [esp + 0x14]
        fst dword ptr [esi + 0x34]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_472dc9
        fld dword ptr [esp + 0x14]
        fld qword ptr ds:[0x55c508]
        call dword ptr [crt_cintrindisp2_stub_54e29a]
        fstp dword ptr [esi + 0x34]
    L_472dc9:
        fld dword ptr [esi + 0x34]
        fcomp dword ptr ds:[0x55c47c]
        fnstsw ax
        test ah, 0x41
        jnz L_472dea
        fld dword ptr [esi + 0x34]
        fld qword ptr ds:[0x55c500]
        call dword ptr [crt_cintrindisp2_stub_54e29a]
        fstp dword ptr [esi + 0x34]
    L_472dea:
        fld dword ptr [esi + 0x34]
        fmul dword ptr ds:[0x55c308]
        push ecx
        fstp dword ptr [esp]
        call dword ptr [fpu_sin]
        lea ebx, dword ptr [esi + 0x24]
        fld st
        fmul dword ptr [ebx]
        fstp dword ptr [esp + 0x88]
        fld st
        fmul dword ptr [esi + 0x28]
        fstp dword ptr [esp + 0x8c]
        fmul dword ptr [esi + 0x2c]
        fstp dword ptr [esp + 0x90]
        fld dword ptr [esi + 0x34]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp]
        call dword ptr [fpu_cos]
        mov edx, dword ptr [esi + 0x4]
        lea edi, dword ptr [esi + 0x38]
        fstp dword ptr [esp + 0x94]
        add edx, 0x24
        lea eax, dword ptr [esp + 0x88]
        push edx
        push edi
        push eax
        call dword ptr [quat_mul_53cef0]
        fld dword ptr [esp + 0x20]
        fmul dword ptr [esi + 0x10]
        lea ecx, dword ptr [esp + 0x58]
        push ecx
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esi + 0x14]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esi + 0x18]
        fstp dword ptr [esp + 0x64]
        call dword ptr [vec3_normalize_53ca50]
        fstp dword ptr [esp + 0x28]
        mov ecx, dword ptr [esp + 0x28]
        xor ebp, ebp
        push ebp
        push ebp
        lea edx, dword ptr [esp + 0x3c]
        push ebp
        lea eax, dword ptr [esp + 0x78]
        push edx
        push eax
        lea edx, dword ptr [esp + 0x70]
        push ecx
        lea eax, dword ptr [esp + 0xa4]
        push edx
        push eax
        call dword ptr [fn_4a59c0]
        add esp, 0x34
        cmp eax, 0x1
        jnz L_47301b
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [esp + 0x58]
        add ecx, 0x20
        mov dword ptr [ecx], edx
        mov eax, dword ptr [esp + 0x5c]
        mov dword ptr [ecx + 0x4], eax
        mov edx, dword ptr [esp + 0x60]
        push ecx
        mov dword ptr [ecx + 0x8], edx
        fld dword ptr [esi + 0x18]
        fld dword ptr [esi + 0x14]
        fld dword ptr [esi + 0x10]
        fld st(1)
        fmul st, st(2)
        fld st(1)
        fmul st, st(2)
        faddp st(1), st
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fstp dword ptr [esp]
        fstp st
        fstp st
        fstp st
        call dword ptr [sqrt_guarded_53c9f0]
        fcom dword ptr ds:[0x55c358]
        add esp, 0x4
        fnstsw ax
        test ah, 0x41
        jnz L_4730df
        fld dword ptr ds:[0x55c30c]
        fdiv st, st(1)
        mov ecx, dword ptr [esi + 0x4]
        add ecx, 0x24
        fld st
        fmul dword ptr [esi + 0x10]
        fstp dword ptr [esi + 0x10]
        fld st
        fmul dword ptr [esi + 0x14]
        fstp dword ptr [esi + 0x14]
        fmul dword ptr [esi + 0x18]
        fstp dword ptr [esi + 0x18]
        fmul dword ptr ds:[0x55c418]
        fld dword ptr [esp + 0x20]
        fadd st, st
        fadd dword ptr [esi + 0x10]
        fmul st, st(1)
        fst dword ptr [esp + 0x14]
        fstp dword ptr [esi + 0x10]
        fld dword ptr [esp + 0x24]
        fadd st, st
        fadd dword ptr [esi + 0x14]
        fmul st, st(1)
        fst dword ptr [esp + 0x54]
        fstp dword ptr [esi + 0x14]
        fld dword ptr [esp + 0x28]
        fadd st, st
        fadd dword ptr [esi + 0x18]
        fmul st, st(1)
        fstp dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x10]
        fstp st
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x54]
        mov dword ptr [esi + 0x18], eax
        mov edx, dword ptr [ecx]
        mov dword ptr [edi], edx
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edi + 0x4], eax
        mov edx, dword ptr [ecx + 0x8]
        mov dword ptr [edi + 0x8], edx
        mov eax, dword ptr [ecx + 0xc]
        mov dword ptr [esi + 0x34], ebp
        fsubp st(1), st
        fst dword ptr [ebx]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x20]
        fmul dword ptr [esp + 0x10]
        mov dword ptr [edi + 0xc], eax
        fsubp st(1), st
        fst dword ptr [esp + 0x10]
        fstp dword ptr [esi + 0x28]
        fld dword ptr [esp + 0x20]
        fmul dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x14]
        fsubp st(1), st
        fst dword ptr [esp + 0x14]
        fstp dword ptr [esi + 0x2c]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jz L_473010
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jz L_473010
        fld dword ptr [esp + 0x14]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jz L_473010
        mov edx, dword ptr [esp + 0x20]
        mov eax, dword ptr [esp + 0x24]
        mov ecx, ebx
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], edx
    L_473010:
        push ebx
        call dword ptr [vec3_normalize_53ca50]
        fstp st
        add esp, 0x4
    L_47301b:
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [esi + 0x4]
        add eax, 0x20
        add ecx, 0x18
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esi + 0x4]
        fld dword ptr [ecx + 0xa4]
        fmul dword ptr [esi + 0x20]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [eax + 0x20]
        mov eax, dword ptr [esi + 0x8]
        test ah, 0x4
        jz L_4736a3
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x54]
        fcom dword ptr ds:[0x55c634]
        fst dword ptr [esi + 0x54]
        fnstsw ax
        test ah, 0x1
        jnz L_473139
        fsub dword ptr ds:[0x55c634]
        mov edx, dword ptr [esi + 0x4]
        add edx, 0x18
        fstp dword ptr [esi + 0x54]
        mov eax, dword ptr [edx]
        fld dword ptr [esi + 0x10]
        fmul dword ptr ds:[0x55c634]
        mov dword ptr [esp + 0x2c], eax
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x30], ecx
        mov edx, dword ptr [edx + 0x8]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esi + 0x14]
        fmul dword ptr ds:[0x55c634]
        mov dword ptr [esp + 0x34], edx
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esi + 0x18]
        fmul dword ptr ds:[0x55c634]
        mov esi, dword ptr [esi + 0x50]
        cmp esi, ebp
        fstp dword ptr [esp + 0x1c]
        jz L_4736a3
        lea eax, dword ptr [esp + 0x14]
        lea ecx, dword ptr [esp + 0x2c]
        push eax
        push ecx
        push esi
        call dword ptr [node_add_pos_pair_4a46f0]
        add esp, 0xc
        jmp L_4736a3
    L_4730df:
        mov dword ptr [edi], ebp
        mov edi, dword ptr [esi + 0x8]
        mov eax, 0x3f800000
        and edi, 0xfffffffe
        mov dword ptr [esi + 0x44], eax
        mov dword ptr [ebx], eax
        mov dword ptr [esi + 0x30], eax
        mov eax, dword ptr [esi + 0x4]
        mov dword ptr [esi + 0x10], ebp
        mov dword ptr [esi + 0x14], ebp
        mov dword ptr [esi + 0x18], ebp
        mov dword ptr [esi + 0x3c], ebp
        mov dword ptr [esi + 0x40], ebp
        mov dword ptr [esi + 0x28], ebp
        mov dword ptr [esi + 0x2c], ebp
        mov dword ptr [esi + 0x34], ebp
        mov dword ptr [esi + 0x8], edi
        mov edx, dword ptr [eax + 0xc]
        and edx, 0xffffffbf
        mov dword ptr [eax + 0xc], edx
        mov eax, dword ptr [esi + 0x1c]
        cmp eax, ebp
        fstp st
        jz L_4736a3
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x1c], ebp
        jmp L_4736a3
    L_473139:
        mov edi, dword ptr [esi + 0x50]
        cmp edi, ebp
        fstp st
        jz L_4736a3
        fld dword ptr [esi + 0x10]
        fmul dword ptr ds:[0x55c634]
        fld dword ptr [esi + 0x14]
        fmul dword ptr ds:[0x55c634]
        mov edx, dword ptr [esi + 0x4]
        mov edi, dword ptr [edi + 0x20]
        add edx, 0x18
        add edi, 0x8
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esi + 0x18]
        fmul dword ptr ds:[0x55c634]
        mov eax, dword ptr [edx]
        fstp dword ptr [esp + 0x1c]
        mov ecx, dword ptr [edx + 0x4]
        fadd dword ptr [esi + 0x10]
        mov edx, dword ptr [edx + 0x8]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [esi + 0x14]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [esi + 0x18]
        mov dword ptr [edi], eax
        mov dword ptr [edi + 0x4], ecx
        mov dword ptr [edi + 0x8], edx
        mov eax, dword ptr [esi + 0x50]
        mov edx, dword ptr [esp + 0x14]
        mov ecx, dword ptr [eax + 0x20]
        mov eax, dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x1c]
        add ecx, 0x14
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x1c]
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], edx
        mov esi, dword ptr [esi + 0x50]
        mov eax, dword ptr [esi + 0x20]
        mov ecx, dword ptr [esi + 0x3c]
        mov dword ptr [eax + 0x20], ecx
        jmp L_4736a3
    L_4731d0:
        test al, 0x2
        jz L_47329c
        mov edx, dword ptr [esi + 0x48]
        push edx
        call dword ptr [send_11a_49ad60]
        xor ebp, ebp
        add esp, 0x4
        cmp eax, ebp
        jz L_47325d
        mov eax, dword ptr [eax + 0xcc]
        push ebp
        push ebp
        push 0x216
        push eax
        call dword ptr [input_dispatch]
        mov edi, eax
        add esp, 0x10
        cmp edi, ebp
        jz L_47325d
        lea ecx, dword ptr [esp + 0x14]
        lea edx, dword ptr [esp + 0x84]
        push ecx
        push edx
        push 0x561258
        push edi
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_47325d
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [esp + 0xb4]
        mov dword ptr [eax + 0x20], ecx
        mov edx, dword ptr [esi]
        mov eax, dword ptr [esp + 0xb8]
        mov dword ptr [edx + 0x24], eax
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [esp + 0xbc]
        mov dword ptr [ecx + 0x28], edx
        mov al, byte ptr [edi + 0xc]
        mov ecx, 0x40
        test al, cl
        jz L_473261
        mov eax, dword ptr [esi + 0x4]
        or dword ptr [eax + 0xc], ecx
        jmp L_473268
    L_47325d:
        and dword ptr [esi + 0x8], 0xfffffffd
    L_473261:
        mov eax, dword ptr [esi + 0x4]
        and dword ptr [eax + 0xc], 0xffffffbf
    L_473268:
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [esi + 0x4]
        add eax, 0x20
        add ecx, 0x18
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esi + 0x4]
        fld dword ptr [ecx + 0xa4]
        fmul dword ptr [esi + 0x20]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [eax + 0x20]
        jmp L_4736a3
    L_47329c:
        test al, 0x10
        jz L_4732e8
        call dword ptr [global_5b7f18_get]
        add eax, 0x18
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x2c], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x30], ecx
        mov edx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x34], edx
        call dword ptr [global_5b7f28_addr]
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [eax + 0x58]
        add ecx, 0x20
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        push edx
        mov dword ptr [esp + 0x1c], eax
        call dword ptr [vec3_dist_sq_53c960]
        push esi
        fstp st
        call dword ptr [message_queue_114_473760]
        add esp, 0xc
        jmp L_4736a3
    L_4732e8:
        mov eax, dword ptr [esi + 0xc]
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0xc], 0x0
        jmp L_4736a3
    L_473300:
        mov eax, dword ptr [esi]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x10c
        ret
    L_47330d:
        add eax, 0xfffffdeb
        cmp eax, 0x4
        ja L_4736a3
        cmp eax, 0
        je L_473322
        cmp eax, 1
        je L_47339e
        cmp eax, 2
        je L_4736a3
        cmp eax, 3
        je L_4733c9
        cmp eax, 4
        je L_4733e1
        int 3  // Sprungtabelle 0x473740 (5 Einträge), eax vorher geprüft
    L_473322:
        call dword ptr [send_122_49ab00]
        test byte ptr [eax + 0x80], 0x10
        jz L_4736a3
        mov esi, dword ptr [esi]
        mov dword ptr [esp + 0x14], 0x41000000
        lea ecx, dword ptr [esi + 0x20]
        mov edx, dword ptr [esi + 0x20]
        mov dword ptr [esp + 0x20], edx
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x24], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x28], ecx
        fld dword ptr [esp + 0x28]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x28]
        mov esi, dword ptr [esi + 0x1c]
        sub esi, 0x39
        jz L_47337b
        dec esi
        jnz L_4736a3
        mov dword ptr [esp + 0x14], 0x41800000
    L_47337b:
        mov edx, dword ptr [esp + 0x14]
        push 0x0
        push 0xff
        push 0xff
        lea eax, dword ptr [esp + 0x2c]
        push edx
        push eax
        call dword ptr [draw_circle_3d_4a6230]
        add esp, 0x14
        jmp L_4736a3
    L_47339e:
        mov ecx, dword ptr [esi]
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jnz L_4733bb
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x10c
        ret
    L_4733bb:
        mov eax, dword ptr [eax + 0x8]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x10c
        ret
    L_4733c9:
        add esi, 0x58
        mov edx, dword ptr [esi]
        mov dword ptr [edi], edx
        mov eax, dword ptr [esi + 0x4]
        mov dword ptr [edi + 0x4], eax
        mov ecx, dword ptr [esi + 0x8]
        mov dword ptr [edi + 0x8], ecx
        jmp L_4736a3
    L_4733e1:
        mov ecx, dword ptr [esi]
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_4736a3
        mov ecx, dword ptr [ecx + 0x1c]
        cmp ecx, 0x39
        jc L_47342a
        cmp ecx, 0x3a
        ja L_47342a
        mov eax, dword ptr [esi + 0x64]
        xor ebp, ebp
        cmp eax, ebp
        jz L_47341c
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x64], ebp
    L_47341c:
        push esi
        call dword ptr [obj_kill_fx_sound_473780]
        add esp, 0x4
        jmp L_4736a3
    L_47342a:
        push esi
        call dword ptr [message_queue_114_473760]
        add esp, 0x4
        jmp L_4736a3
    L_473438:
        cmp eax, 0x1c14
        ja L_47361e
        jz L_4735c4
        cmp eax, 0x250
        ja L_4734ca
        jz L_4734bc
        sub eax, 0x24d
        jz L_473472
        sub eax, 0x2
        jnz L_4736a3
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x10c
        ret
    L_473472:
        mov edx, dword ptr [esi + 0x4]
        mov ecx, dword ptr [esp + 0x12c]
        add edx, 0x18
        mov eax, ecx
        mov edi, dword ptr [edx]
        mov dword ptr [eax], edi
        mov edi, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], edi
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esi]
        mov eax, dword ptr [eax + 0x1c]
        cmp eax, 0x39
        jc L_4734ac
        cmp eax, 0x3a
        ja L_4734ac
        fld dword ptr [ecx + 0x8]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [ecx + 0x8]
    L_4734ac:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x10c
        ret
    L_4734bc:
        lea eax, dword ptr [esi + 0x4c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x10c
        ret
    L_4734ca:
        cmp eax, 0x1c13
        jnz L_4736a3
        mov edx, dword ptr [esi + 0x8]
        mov eax, dword ptr [esi + 0xc]
        xor ebp, ebp
        or edx, 0x1
        cmp eax, ebp
        mov dword ptr [esi + 0x8], edx
        jnz L_473500
        push 0x1
        push ebp
        push 0x1
        push ecx
        call dword ptr [timer_add_537610]
        add esp, 0x10
        cmp eax, ebp
        mov dword ptr [esi + 0xc], eax
        jz L_4736a3
    L_473500:
        mov ecx, dword ptr [esi]
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [ecx + 0x9c]
        fld st
        fmul dword ptr [edi]
        fstp dword ptr [esp + 0x2c]
        fld st
        fmul dword ptr [edi + 0x4]
        fstp dword ptr [esp + 0x30]
        fmul dword ptr [edi + 0x8]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [esi + 0x10]
        lea edi, dword ptr [esi + 0x24]
        fstp dword ptr [esi + 0x10]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esi + 0x14]
        fstp dword ptr [esi + 0x14]
        fadd dword ptr [esi + 0x18]
        fstp dword ptr [esi + 0x18]
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x14], eax
        fild dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c4ac]
        fadd st, st
        fsub dword ptr ds:[0x55c30c]
        fstp dword ptr [edi]
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x14], eax
        fild dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c4ac]
        fadd st, st
        fsub dword ptr ds:[0x55c30c]
        fstp dword ptr [esi + 0x28]
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x14], eax
        push edi
        fild dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c4ac]
        fadd st, st
        fsub dword ptr ds:[0x55c30c]
        fstp dword ptr [esi + 0x2c]
        call dword ptr [vec3_normalize_53ca50]
        add esp, 0x4
        fstp st
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x14], eax
        fild dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c4ac]
        fadd dword ptr ds:[0x55c354]
        fstp dword ptr [esi + 0x30]
        jmp L_4736a3
    L_4735c4:
        mov eax, dword ptr [esi + 0x8]
        test al, 0x2
        jz L_4735d8
    L_4735cb:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x10c
        ret
    L_4735d8:
        mov edx, dword ptr [esp + 0x12c]
        or al, 0x2
        mov dword ptr [esi + 0x8], eax
        mov eax, dword ptr [esi + 0xc]
        xor ebp, ebp
        mov dword ptr [esi + 0x48], edx
        cmp eax, ebp
        jnz L_473601
        push 0x1
        push ebp
        push 0x1
        push ecx
        call dword ptr [timer_add_537610]
        add esp, 0x10
        mov dword ptr [esi + 0xc], eax
    L_473601:
        mov esi, dword ptr [esi]
        mov eax, dword ptr [esi + 0x18]
        or eax, 0x1000000
        mov dword ptr [esi + 0x18], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x10c
        ret
    L_47361e:
        sub eax, 0x1c15
        jz L_473671
        dec eax
        jz L_473635
        dec eax
        jnz L_4736a3
        mov eax, dword ptr [esi + 0x8]
        or al, 0x10
        mov dword ptr [esi + 0x8], eax
        jmp L_4736a3
    L_473635:
        mov eax, dword ptr [esi + 0x64]
        xor ebp, ebp
        cmp eax, ebp
        jnz L_4736a3
        mov al, byte ptr [esi + 0x8]
        mov ebx, 0x4
        test al, bl
        jnz L_4736a3
        push ebp
        push ebp
        push 0x113
        push ecx
        call dword ptr [timer_ms_add_e0_537530]
        mov ecx, dword ptr [esi + 0x8]
        mov dword ptr [esi + 0x64], eax
        or ecx, ebx
        add esp, 0x10
        mov dword ptr [esi + 0x8], ecx
        mov esi, dword ptr [esi]
        mov eax, dword ptr [esi + 0x18]
        and eax, 0xffbfffff
        jmp L_4736a0
    L_473671:
        mov edx, dword ptr [esi + 0x8]
        mov eax, dword ptr [esi + 0xc]
        xor ebp, ebp
        and edx, 0xfffffffd
        cmp eax, ebp
        mov dword ptr [esi + 0x8], edx
        jz L_473696
        push eax
        call dword ptr [timer_delete]
        mov eax, dword ptr [esi + 0x4]
        mov dword ptr [esi + 0xc], ebp
        add esp, 0x4
        and dword ptr [eax + 0xc], 0xffffffbf
    L_473696:
        mov esi, dword ptr [esi]
        mov eax, dword ptr [esi + 0x18]
        and eax, 0xfeffffff
    L_4736a0:
        mov dword ptr [esi + 0x18], eax
    L_4736a3:
        mov ecx, dword ptr [esp + 0x128]
        mov edx, dword ptr [esp + 0x12c]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x13c]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0x130]
        push edx
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esp + 0x130]
        push eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x10c
        ret
    }
}
RE_HOOK(0x472440, entry_bc_message_472440, "8b 4c 24 04 81 ec 0c 01 00 00");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_47.cpp, table_entry_df_solarcollector_474720).
// Ruft u. a. send_122_49ab00, list_first, list_move_back_14_497300, spw_object_free_53f970; Texte
// "Export/Pows/mitargred.pow", "Export/Pows/mitargred.pow_00"; 2 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem
// Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x473b10
__declspec(naked) int __cdecl fn_473b10() {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0x9c
        mov ecx, dword ptr [eax + 0x2c]
        push ebx
        mov ebx, dword ptr [esp + 0xac]
        push ebp
        mov ebp, dword ptr [ecx + 0x8]
        push esi
        cmp ebx, 0x21c
        push edi
        ja L_474245
        jz L_474212
        cmp ebx, 0x214
        ja L_473fbc
        jz L_473fae
        cmp ebx, 0x118
        ja L_473eea
        jz L_473edc
        mov eax, ebx
        dec eax
        jz L_473bb3
        dec eax
        jnz L_474288
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [ebp + 0x4]
        mov edi, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_474288
    L_473b8b:
        mov esi, dword ptr [eax + 0x8]
        push eax
        push edi
        call dword ptr [list_move_back_14_497300]
        push esi
        call dword ptr [spw_object_free_53f970]
        mov eax, dword ptr [ebp + 0x4]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x10
        test eax, eax
        jnz L_473b8b
        jmp L_474288
    L_473bb3:
        mov ecx, dword ptr [esp + 0xbc]
        mov edx, dword ptr [esp + 0xc0]
        mov eax, dword ptr [esp + 0xb0]
        mov dword ptr [ebp + 0x4], ecx
        mov ebx, dword ptr [edx + 0x38]
        mov dword ptr [ebp + 0x40], 0x0
        mov dword ptr [ebp], eax
        mov dword ptr [ebp + 0x48], 0x3f800000
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [ebp + 0x4]
        mov esi, eax
        add ecx, 0x20
        push 0x0
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x14], edx
        lea edx, dword ptr [esp + 0x14]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x1c], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x20], ecx
        fld dword ptr [esp + 0x20]
        fadd dword ptr ds:[0x55c344]
        fstp dword ptr [esp + 0x20]
        call dword ptr [dispatch_a13_4918e0]
        mov ecx, 0xff000000
        mov dword ptr [ebp + 0x40], eax
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [ebp + 0x40]
        add esp, 0x8
        mov dword ptr [eax + 0x10], ecx
        mov edx, dword ptr [ebp + 0x40]
        mov dword ptr [edx + 0xc], ecx
        mov eax, dword ptr [ebp + 0x40]
        mov dword ptr [eax + 0x14], 0xff00ff00
        mov ecx, dword ptr [ebp + 0x40]
        mov dword ptr [ecx + 0x18], 0xffff0000
        mov eax, dword ptr [ebp + 0x4]
        mov ecx, dword ptr [eax + 0x1c]
        lea edx, dword ptr [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        mov ecx, dword ptr [esi + 0xa0]
        mov esi, dword ptr [ebp + 0x38]
        mov edx, dword ptr [ecx + edx*4 + 0x44]
        and esi, 0x4
        mov dword ptr [ebp + 0x44], edx
        mov dword ptr [ebp + 0x38], esi
        mov ecx, dword ptr [eax + 0x1c]
        sub ecx, 0x2a
        jz L_473c9e
        dec ecx
        jz L_473c8c
        dec ecx
        mov esi, 0x565acc
        mov ecx, 0x6
        lea edi, dword ptr [esp + 0x48]
        rep movsd
        movsw
        jmp L_473cb1
    L_473c8c:
        mov ecx, 0x7
        mov esi, 0x565ab0
        lea edi, dword ptr [esp + 0x48]
        rep movsd
        jmp L_473cb1
    L_473c9e:
        mov ecx, 0x6
        mov esi, 0x565a94
        lea edi, dword ptr [esp + 0x48]
        rep movsd
        movsw
        movsb
    L_473cb1:
        mov edx, dword ptr [eax + 0x18]
        push 0x3f800000
        or edx, 0x10000000
        mov dword ptr [eax + 0x18], edx
        mov eax, dword ptr [ebp + 0x4]
        mov ecx, dword ptr [eax + 0x18]
        and ecx, 0xffbfffff
        mov dword ptr [eax + 0x18], ecx
        lea eax, dword ptr [esp + 0x14]
        push eax
        call dword ptr [sub_402450]
        lea ecx, dword ptr [esp + 0x50]
        push eax
        push ecx
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov edx, dword ptr [ebp + 0x4]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x2c]
        add edx, 0x20
        add esp, 0x10
        rep stosd
        mov dword ptr [esp + 0x38], 0x3f99999a
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x1c], eax
        lea eax, dword ptr [esp + 0x1c]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x24], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x28], edx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [grid_tri_height_544540]
        add esp, 0x8
        test ebx, ebx
        jnz L_473d45
        mov dword ptr [esp + 0x28], ebx
        mov dword ptr [esp + 0x2c], ebx
        mov dword ptr [esp + 0x30], 0x3f800000
        mov dword ptr [esp + 0x34], ebx
        jmp L_473d7b
    L_473d45:
        mov ebx, dword ptr [ebx + 0x8]
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov ecx, dword ptr [ebx + 0x2c]
        mov edx, dword ptr [ebx + 0x30]
        push ecx
        push edx
        call dword ptr [fpu_atan2]
        fstp dword ptr [esp + 0x4c]
        lea eax, dword ptr [esp + 0x30]
        lea ecx, dword ptr [esp + 0x44]
        push eax
        push ecx
        call dword ptr [euler_xyz_to_quat_53d170]
        add esp, 0x10
    L_473d7b:
        mov eax, dword ptr [esp + 0x10]
        lea edx, dword ptr [esp + 0x1c]
        push 0x0
        push edx
        push 0x0
        push 0x0
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        add esp, 0x18
        mov ebx, eax
        mov esi, 0x565a6c
        lea edi, dword ptr [ebp + 0xc]
    L_473da3:
        mov ecx, dword ptr [esi]
        push ecx
        push ebx
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [edi], eax
        add esi, 0x4
        add esp, 0x8
        add edi, 0x4
        cmp esi, 0x565a74
        jl L_473da3
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x4
        test eax, eax
        jz L_473de4
        mov dword ptr [eax + 0x8], ebx
        mov edx, dword ptr [ebp + 0x4]
        add edx, 0x30
        push eax
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_473de4:
        mov eax, dword ptr [esp + 0xb0]
        lea ebx, dword ptr [ebp + 0x18]
        push 0x0
        mov ecx, 0x8
        lea esi, dword ptr [esp + 0x20]
        mov edi, ebx
        push 0x0
        push 0x216
        rep movsd
        push eax
        call dword ptr [input_dispatch]
        lea edi, dword ptr [eax + 0x18]
        mov ecx, 0x8
        mov esi, ebx
        mov dword ptr [ebp + 0x8], eax
        rep movsd
        push ebp
        call dword ptr [mitarg_damaged_effect_create_474480]
        mov edx, dword ptr [ebp + 0xc]
        mov eax, dword ptr [ebp + 0x8]
        lea ecx, dword ptr [esp + 0x24]
        xor esi, esi
        push ecx
        push 0x53f5c0
        push edx
        push esi
        push eax
        mov dword ptr [esp + 0x38], ebp
        mov dword ptr [esp + 0x3c], esi
        call dword ptr [event_insert_type_field_5421a0]
        mov edx, dword ptr [ebp + 0x10]
        mov eax, dword ptr [ebp + 0x8]
        lea ecx, dword ptr [esp + 0x38]
        mov dword ptr [esp + 0x3c], 0x1
        push ecx
        push 0x53f5c0
        push edx
        push esi
        push eax
        call dword ptr [event_insert_type_field_5421a0]
        mov eax, dword ptr [ebp + 0x8]
        push 0x3f800000
        push 0x9
        push esi
        mov ecx, dword ptr [eax + 0xc]
        push 0x53f5d0
        or ecx, 0x8000000
        push -0x1
        mov dword ptr [eax + 0xc], ecx
        mov ecx, dword ptr [ebp + 0x10]
        mov edx, dword ptr [ebp + 0x8]
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [ebp + 0x10]
        mov ecx, dword ptr [ebp + 0x8]
        add esp, 0x58
        push esi
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [ebp + 0x8]
        add esp, 0xc
        fld dword ptr [eax + 0xcc]
        fmul dword ptr ds:[0x55c340]
        fstp dword ptr [eax + 0xcc]
        mov edx, dword ptr [ebp + 0x4]
        mov dword ptr [ebp + 0x38], esi
        push edx
        call dword ptr [send_122_49ab00]
        mov eax, dword ptr [eax + 0x25c]
        push eax
        call dword ptr [grid_object_cells_update_4a6ca0]
        add esp, 0x8
        mov dword ptr [ebp + 0x4c], 0x41f00000
        jmp L_474281
    L_473edc:
        mov eax, dword ptr [ebp + 0x4]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x9c
        ret
    L_473eea:
        cmp ebx, 0x213
        jnz L_474288
        mov al, byte ptr [ebp + 0x38]
        xor esi, esi
        test al, 0x10
        mov ebx, 0x1
        jnz L_473f3c
        mov eax, dword ptr [ebp + 0x4]
        push eax
        add eax, 0x20
        push eax
        call dword ptr [grid_visit_dist_check_474650]
        add esp, 0x8
        test eax, eax
        jz L_473f3c
        mov eax, dword ptr [ebp + 0x40]
        cmp eax, esi
        jz L_473f3c
        mov ecx, dword ptr [eax + 0x40]
        and ecx, 0xfffffffe
        mov dword ptr [eax + 0x40], ecx
        mov al, byte ptr [ebp + 0x38]
        test al, bl
        jnz L_473f39
        push ebx
        push ebp
        call dword ptr [flag_toggle_4739f0]
        add esp, 0x8
    L_473f39:
        mov dword ptr [ebp + 0x4c], esi
    L_473f3c:
        mov eax, dword ptr [ebp + 0x40]
        cmp eax, esi
        jz L_474281
        test byte ptr [eax + 0x40], bl
        jnz L_474281
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [ebp + 0x4c]
        fst dword ptr [ebp + 0x4c]
        fcomp dword ptr ds:[0x55c3bc]
        fnstsw ax
        test ah, 0x1
        jnz L_473f80
        mov eax, dword ptr [ebp + 0x40]
        mov dword ptr [ebp + 0x4c], esi
        push esi
        push ebp
        or dword ptr [eax + 0x40], ebx
        call dword ptr [flag_toggle_4739f0]
        add esp, 0x8
        jmp L_474281
    L_473f80:
        mov ecx, dword ptr [ebp + 0x4]
        fld dword ptr [ecx + 0x84]
        call dword ptr [__ftol]
        mov dword ptr [esp + 0x10], eax
        mov edx, dword ptr [ebp + 0x40]
        fild dword ptr [esp + 0x10]
        push ecx
        fdiv dword ptr [ebp + 0x44]
        fstp dword ptr [esp]
        push edx
        call dword ptr [dispatch_a15_491930]
        add esp, 0x8
        jmp L_474281
    L_473fae:
        lea eax, dword ptr [ebp + 0x18]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x9c
        ret
    L_473fbc:
        lea eax, dword ptr [ebx - 0x215]
        cmp eax, 0x4
        ja L_474288
        cmp eax, 0
        je L_473fd2
        cmp eax, 1
        je L_474000
        cmp eax, 2
        je L_474288
        cmp eax, 3
        je L_47401d
        cmp eax, 4
        je L_47402d
        int 3  // Sprungtabelle 0x474448 (5 Einträge), eax vorher geprüft
    L_473fd2:
        mov eax, dword ptr [esp + 0xb0]
        push 0x0
        push 0x0
        push 0x216
        push eax
        call dword ptr [input_dispatch]
        lea esi, dword ptr [ebp + 0x18]
        lea edi, dword ptr [eax + 0x18]
        mov ecx, 0x8
        mov dword ptr [ebp + 0x8], eax
        add esp, 0x10
        rep movsd
        jmp L_474288
    L_474000:
        mov ecx, dword ptr [ebp + 0x4]
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        mov eax, dword ptr [eax + 0x8]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x9c
        ret
    L_47401d:
        mov dword ptr [esp + 0xbc], 0x0
        jmp L_474288
    L_47402d:
        push 0x0
        push 0x0
        push 0x11b
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_474098
        lea ebx, dword ptr [eax + 0xc]
        push ebx
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_474098
    L_47405a:
        mov edx, dword ptr [esp + 0xbc]
        push 0x0
        push edx
        push esi
        call dword ptr [list_find_by_id_423880]
        mov edi, eax
        add esp, 0xc
        test edi, edi
        jz L_474081
        mov eax, dword ptr [esp + 0xbc]
        mov ecx, dword ptr [edi + 0x10]
        cmp ecx, eax
        jz L_474093
    L_474081:
        push esi
        push ebx
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_47405a
        jmp L_47409c
    L_474093:
        mov eax, dword ptr [edi + 0x1c]
        jmp L_4740a0
    L_474098:
        mov edi, dword ptr [esp + 0x10]
    L_47409c:
        mov eax, dword ptr [esp + 0x10]
    L_4740a0:
        xor esi, esi
        cmp edi, esi
        jnz L_4740ab
        mov eax, 0x53
    L_4740ab:
        mov ecx, dword ptr [ebp + 0x4]
        mov ecx, dword ptr [ecx + 0x1c]
        sub ecx, 0x2a
        jz L_4740e6
        dec ecx
        jz L_4740da
        dec ecx
        jnz L_474117
        cmp eax, 0xbe
        jz L_474117
        cmp eax, 0xbf
        jz L_474117
        cmp eax, 0xa7
        jz L_474117
        cmp eax, 0xa8
        jz L_474117
        jmp L_474102
    L_4740da:
        cmp eax, 0x53
        jz L_474117
        cmp eax, 0x54
        jz L_474117
        jmp L_474102
    L_4740e6:
        cmp eax, 0xa7
        jz L_474117
        cmp eax, 0xa8
        jz L_474117
        cmp eax, 0xbe
        jz L_474117
        cmp eax, 0xbf
        jz L_474117
    L_474102:
        push esi
        push eax
        push 0x932
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_474117:
        mov ecx, dword ptr [ebp + 0x4]
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_474136
        cmp dword ptr [ecx + 0x14], esi
        jz L_474281
    L_474136:
        mov eax, dword ptr [ebp + 0x40]
        cmp eax, esi
        jz L_47415a
        test byte ptr [eax + 0x40], 0x1
        jz L_47415a
        mov edx, dword ptr [esp + 0xb0]
        push esi
        push esi
        push 0x23f
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_47415a:
        mov ecx, dword ptr [ebp + 0x4]
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_474281
        mov dword ptr [ecx + 0x14], esi
        mov eax, dword ptr [ebp + 0x4]
        push esi
        push 0x9
        mov edx, dword ptr [eax + 0x18]
        push esi
        and edx, 0xffbfffff
        push 0x53f5d0
        mov dword ptr [eax + 0x18], edx
        mov eax, dword ptr [ebp + 0x8]
        push -0x1
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x40
        mov dword ptr [eax + 0xc], ecx
        mov eax, dword ptr [ebp + 0x8]
        mov ebx, dword ptr [eax + 0xc]
        or bh, 0x2
        mov dword ptr [eax + 0xc], ebx
        mov eax, dword ptr [ebp + 0x58]
        mov ecx, dword ptr [ebp + 0x50]
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [ebp + 0x58]
        mov eax, dword ptr [ebp + 0x50]
        push esi
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [ebp + 0x50]
        add esp, 0x28
        mov edi, dword ptr [eax + 0xc]
        and edi, 0xffffffbf
        mov dword ptr [eax + 0xc], edi
        mov eax, dword ptr [ebp + 0x50]
        mov edx, dword ptr [eax + 0xc]
        and dh, 0xfd
        mov dword ptr [eax + 0xc], edx
        mov eax, dword ptr [ebp + 0x40]
        cmp eax, esi
        jz L_4741f2
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [ebp + 0x40], esi
    L_4741f2:
        mov ebp, dword ptr [ebp + 0x4]
        mov ecx, dword ptr [ebp + 0x1c]
        mov edx, dword ptr [ebp + 0x10]
        push ecx
        push edx
        push 0x23e
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_474281
    L_474212:
        mov eax, dword ptr [ebp + 0x4]
        fld dword ptr [eax + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_474238
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x9c
        ret
    L_474238:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x9c
        ret
    L_474245:
        cmp ebx, 0x24d
        ja L_4743f2
        jz L_4743b7
        lea eax, dword ptr [ebx - 0x23b]
        cmp eax, 0x7
        ja L_474288
        cmp eax, 0
        je L_4742e5
        cmp eax, 1
        je L_474311
        cmp eax, 2
        je L_474288
        cmp eax, 3
        je L_474288
        cmp eax, 4
        je L_474269
        cmp eax, 5
        je L_4742ca
        cmp eax, 6
        je L_47432a
        cmp eax, 7
        je L_47434d
        int 3  // Sprungtabelle 0x47445c (8 Einträge), eax vorher geprüft
    L_474269:
        mov ebp, dword ptr [ebp + 0x40]
        test ebp, ebp
        jz L_474288
        mov eax, dword ptr [ebp + 0x40]
        mov ebx, 0x1
        test al, bl
        jz L_4742c6
        and al, 0xfe
    L_47427e:
        mov dword ptr [ebp + 0x40], eax
    L_474281:
        mov ebx, dword ptr [esp + 0xb8]
    L_474288:
        mov edx, dword ptr [esp + 0xbc]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0xcc]
        mov ecx, esp
        mov dword ptr [ecx], ebx
        mov dword ptr [ecx + 0x4], edx
        mov edx, dword ptr [esp + 0xbc]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0xc0]
        push ecx
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x9c
        ret
    L_4742c6:
        or eax, ebx
        jmp L_47427e
    L_4742ca:
        mov ecx, dword ptr [ebp + 0x4]
        push 0x0
        push ecx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_474288
    L_4742e5:
        mov esi, dword ptr [esp + 0xbc]
        push esi
        push ebp
        call dword ptr [flag_toggle_4739f0]
        add esp, 0x8
        test esi, esi
        jnz L_474288
        mov dword ptr [ebp + 0x4c], esi
        mov ebp, dword ptr [ebp + 0x40]
        test ebp, ebp
        jz L_474288
        mov eax, dword ptr [ebp + 0x40]
        or al, 0x1
        mov dword ptr [ebp + 0x40], eax
        jmp L_474288
    L_474311:
        mov eax, dword ptr [esp + 0xbc]
        test eax, eax
        jz L_474288
        mov edx, eax
        mov dword ptr [ebp + 0x3c], edx
        jmp L_474288
    L_47432a:
        mov eax, dword ptr [esp + 0xbc]
        cmp eax, 0x1
        mov eax, dword ptr [ebp + 0x38]
        jnz L_474343
        and al, 0xef
        mov dword ptr [ebp + 0x38], eax
        jmp L_474288
    L_474343:
        or al, 0x10
        mov dword ptr [ebp + 0x38], eax
        jmp L_474288
    L_47434d:
        mov eax, dword ptr [esp + 0xbc]
        test eax, eax
        jz L_474288
        mov ecx, eax
        mov eax, dword ptr [ebp + 0x4]
        fld dword ptr [ecx]
        fmul dword ptr [ebp + 0x44]
        fstp dword ptr [ebp + 0x44]
        fld dword ptr [ecx]
        fmul dword ptr [eax + 0x84]
        fstp dword ptr [eax + 0x84]
        mov esi, dword ptr [ebp + 0x40]
        test esi, esi
        jz L_474288
        test byte ptr [esi + 0x40], 0x1
        jnz L_474288
        mov eax, dword ptr [ebp + 0x4]
        fld dword ptr [eax + 0x84]
        call dword ptr [__ftol]
        mov dword ptr [esp + 0x10], eax
        push ecx
        fild dword ptr [esp + 0x14]
        fdiv dword ptr [ebp + 0x44]
        fstp dword ptr [esp]
        push esi
        call dword ptr [dispatch_a15_491930]
        add esp, 0x8
        jmp L_474288
    L_4743b7:
        mov ecx, dword ptr [ebp + 0x4]
        mov eax, dword ptr [esp + 0xbc]
        add ecx, 0x20
        mov edx, eax
        mov esi, dword ptr [ecx]
        mov dword ptr [edx], esi
        mov esi, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], esi
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        fld dword ptr [eax + 0x8]
        fadd dword ptr ds:[0x55c514]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x9c
        ret
    L_4743f2:
        cmp ebx, 0x250
        jz L_47443a
        cmp ebx, 0xc15
        jnz L_474288
        mov edx, dword ptr [esp + 0xbc]
        mov edi, dword ptr [ebp + 0x8]
        add edi, 0x18
        mov ecx, 0x8
        lea eax, dword ptr [edx + 0x44]
        mov esi, eax
        rep movsd
        mov ecx, dword ptr [ebp + 0x4]
        mov edx, dword ptr [eax]
        add ecx, 0x20
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        jmp L_474288
    L_47443a:
        pop edi
        lea eax, dword ptr [ebp + 0x48]
        pop esi
        pop ebp
        pop ebx
        add esp, 0x9c
        ret
    }
}
RE_HOOK(0x473b10, fn_473b10, "8b 44 24 04 81 ec 9c 00 00 00");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_47.cpp, table_entry_d0_47b390).
// Ruft u. a. node_move_children_and_requeue_53f1f0, list_free_all, send_122_49ab00, list_first.
// naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4748f0
__declspec(naked) int __cdecl fn_4748f0() {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        mov edx, dword ptr [esp + 0x10]
        sub esp, 0xc
        mov ecx, dword ptr [eax + 0x2c]
        mov eax, dword ptr [esp + 0x18]
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [ecx + 0x8]
        cmp eax, 0x22d
        push edi
        ja L_474c13
        cmp eax, 0x22d
        jz L_474b8f
        cmp eax, 0x214
        ja L_474b3f
        jz L_474b32
        cmp eax, 0x118
        ja L_474a82
        jz L_474a78
        dec eax
        jz L_4749cf
        dec eax
        jnz L_474e39
        mov eax, dword ptr [esi + 0x88]
        xor ebp, ebp
        xor ebx, ebx
        cmp eax, ebp
        jbe L_47497f
        lea edi, dword ptr [esi + 0x18]
    L_474960:
        mov eax, dword ptr [edi]
        cmp eax, ebp
        jz L_474971
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
        mov dword ptr [edi], ebp
    L_474971:
        mov eax, dword ptr [esi + 0x88]
        inc ebx
        add edi, 0x18
        cmp ebx, eax
        jc L_474960
    L_47497f:
        lea edx, dword ptr [esi + 0x8c]
        push edx
        call dword ptr [list_free_all]
        call dword ptr [send_122_49ab00]
        mov ebx, eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x8
        cmp eax, ebp
        jz L_474e39
    L_4749a8:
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
        jnz L_4749a8
        jmp L_474e39
    L_4749cf:
        mov ecx, 0x31
        xor eax, eax
        mov edi, esi
        xor ebp, ebp
        rep stosd
        mov dword ptr [esi], edx
        mov dword ptr [esi + 0x8], ebp
        mov dword ptr [esi + 0xc], ebp
        mov dword ptr [esi + 0x4], ebp
        mov dword ptr [esi + 0x88], ebp
        mov dword ptr [esi + 0x98], ebp
        mov dword ptr [esi + 0x9c], ebp
        lea eax, dword ptr [esi + 0x14]
        mov ecx, 0x5
    L_474a01:
        mov dword ptr [eax - 0x4], ebp
        mov dword ptr [eax], ebp
        mov dword ptr [eax + 0x4], ebp
        mov dword ptr [eax + 0x8], ebp
        mov dword ptr [eax + 0xc], ebp
        add eax, 0x18
        dec ecx
        jnz L_474a01
        lea edx, dword ptr [esi + 0x8c]
        push edx
        call dword ptr [list_init]
        mov eax, dword ptr [esp + 0x34]
        push eax
        push esi
        call dword ptr [teleporter_init_475370]
        add esp, 0xc
        test eax, eax
        jnz L_474a4f
        mov ecx, dword ptr [esi]
        push ebp
        push ecx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_474e39
    L_474a4f:
        mov esi, dword ptr [esi]
        test dword ptr [esi + 0x18], 0x400000
        jz L_474e39
        push esi
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [eax + 0x25c]
        push edx
        call dword ptr [grid_object_cells_update_4a6ca0]
        add esp, 0x8
        jmp L_474e39
    L_474a78:
        mov eax, dword ptr [esi]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_474a82:
        cmp eax, 0x213
        jnz L_474e39
        push esi
        call dword ptr [light_entries_update_475280]
        add esp, 0x4
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x9c]
        mov eax, dword ptr [esi + 0x98]
        dec eax
        fst dword ptr [esi + 0x9c]
        jz L_474ae0
        dec eax
        jnz L_474e37
        fcomp dword ptr ds:[0x55c4a8]
        fnstsw ax
        test ah, 0x41
        jnz L_474e39
        push esi
        call dword ptr [tele_reset_gate_475130]
        add esp, 0x4
        mov dword ptr [esi + 0x98], 0x0
        jmp L_474e39
    L_474ae0:
        fcomp dword ptr ds:[0x55c4a8]
        fnstsw ax
        test ah, 0x41
        jnz L_474e39
        mov eax, dword ptr [esi + 0xa0]
        lea eax, dword ptr [eax + eax*2]
        mov ecx, dword ptr [esi + eax*8 + 0x1c]
        push ecx
        push esi
        call dword ptr [list_8c_process_474e70]
        lea edx, dword ptr [esi + 0xa4]
        push edx
        push 0x147
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x10
        mov dword ptr [esi + 0x98], 0x2
        mov dword ptr [esi + 0x9c], 0x0
        jmp L_474e39
    L_474b32:
        mov eax, dword ptr [esi]
        add eax, 0x20
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_474b3f:
        sub eax, 0x216
        jz L_474b54
        sub eax, 0x2
        jz L_474b5e
        sub eax, 0x4
        jnz L_474e39
    L_474b54:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_474b5e:
        mov dword ptr [esp + 0x10], 0x0
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x14], 0x0
        mov ecx, dword ptr [esp + 0x14]
        mov dword ptr [edx], eax
        mov dword ptr [esp + 0x18], 0x3f800000
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
        jmp L_474e39
    L_474b8f:
        xor ebp, ebp
        cmp edx, ebp
        jz L_474e39
        lea ecx, dword ptr [esi + 0x8c]
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_474e39
        mov edx, dword ptr [esi + 0x88]
        xor eax, eax
        cmp edx, ebp
        jbe L_474e39
        mov edi, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esi + 0x20]
    L_474bc7:
        cmp dword ptr [ecx - 0x10], edi
        jnz L_474bd1
        test byte ptr [ecx], 0x1
        jnz L_474bde
    L_474bd1:
        inc eax
        add ecx, 0x18
        cmp eax, edx
        jc L_474bc7
        jmp L_474e39
    L_474bde:
        mov edx, dword ptr [esi + 0xc]
        mov dword ptr [esi + 0x9c], ebp
        add edx, 0x10
        mov dword ptr [esi + 0x98], 0x1
        push edx
        push 0x146
        mov dword ptr [esi + 0xa0], eax
        call dword ptr [sound_play_slot_plain_4f4870]
        push esi
        call dword ptr [tele_reset_list_474fe0]
        add esp, 0xc
        jmp L_474e39
    L_474c13:
        cmp eax, 0x914
        ja L_474d7e
        jz L_474d2b
        cmp eax, 0x250
        ja L_474ca8
        jz L_474c9a
        sub eax, 0x22e
        jz L_474c4a
        sub eax, 0x21
        jnz L_474e39
        mov eax, 0x5
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_474c4a:
        xor ebp, ebp
        cmp edx, ebp
        jz L_474e39
        mov eax, dword ptr [esi + 0x88]
        xor ebx, ebx
        cmp eax, ebp
        jbe L_474e39
        lea edi, dword ptr [esi + 0x14]
    L_474c67:
        mov eax, dword ptr [edi - 0x4]
        mov ecx, dword ptr [esp + 0x2c]
        cmp eax, ecx
        jnz L_474c87
        test byte ptr [edi + 0xc], 0x1
        jz L_474c87
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c388]
        fadd dword ptr [edi]
        fstp dword ptr [edi]
    L_474c87:
        mov eax, dword ptr [esi + 0x88]
        inc ebx
        add edi, 0x18
        cmp ebx, eax
        jc L_474c67
        jmp L_474e39
    L_474c9a:
        lea eax, dword ptr [esi + 0x94]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_474ca8:
        cmp eax, 0x913
        jnz L_474e39
        mov edi, dword ptr [esp + 0x30]
        xor ebp, ebp
        cmp edi, ebp
        jnz L_474cca
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_474cca:
        add esi, 0x8c
        push esi
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebp
        jz L_474cf9
    L_474cdd:
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [edi + 0x10]
        cmp ecx, edx
        jz L_474d71
        push eax
        push esi
        call dword ptr [list_next]
        add esp, 0x8
        cmp eax, ebp
        jnz L_474cdd
    L_474cf9:
        mov edx, dword ptr ds:[0x869d3c]
        push 0xc
        push edx
        call dword ptr [heap_alloc]
        add esp, 0x8
        cmp eax, ebp
        jz L_474d1e
        mov ecx, dword ptr [edi + 0x10]
        push eax
        push esi
        mov dword ptr [eax + 0x8], ecx
        call dword ptr [list_push_front]
        add esp, 0x8
    L_474d1e:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_474d2b:
        add esi, 0x8c
        push esi
        call dword ptr [list_first]
        xor ebp, ebp
        add esp, 0x4
        cmp eax, ebp
        jz L_474d71
        mov edi, dword ptr [esp + 0x30]
    L_474d44:
        mov edx, dword ptr [eax + 0x8]
        mov ecx, dword ptr [edi + 0x10]
        cmp edx, ecx
        push eax
        jz L_474d69
        push esi
        call dword ptr [list_next]
        add esp, 0x8
        cmp eax, ebp
        jnz L_474d44
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_474d69:
        call dword ptr [list_delete]
        add esp, 0x4
    L_474d71:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_474d7e:
        sub eax, 0x1c13
        jz L_474de2
        dec eax
        jz L_474d99
        dec eax
        jnz L_474e39
        mov eax, esi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_474d99:
        xor ebp, ebp
        cmp edx, ebp
        jz L_474e39
        mov edx, dword ptr [esi + 0x88]
        xor eax, eax
        cmp edx, ebp
        jbe L_474b54
        mov edi, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esi + 0x10]
    L_474dba:
        cmp dword ptr [ecx], edi
        jz L_474dd0
        inc eax
        add ecx, 0x18
        cmp eax, edx
        jc L_474dba
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_474dd0:
        lea eax, dword ptr [eax + eax*2]
        mov eax, dword ptr [esi + eax*8 + 0x20]
        and eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_474de2:
        mov eax, dword ptr [esp + 0x30]
        xor ebp, ebp
        cmp eax, ebp
        jz L_474e39
        mov edx, dword ptr [esi + 0x88]
        xor eax, eax
        cmp edx, ebp
        jbe L_474e39
        mov edi, dword ptr [esp + 0x30]
        lea ecx, dword ptr [esi + 0x10]
    L_474dff:
        cmp dword ptr [ecx], edi
        jz L_474e0d
        inc eax
        add ecx, 0x18
        cmp eax, edx
        jc L_474dff
        jmp L_474e39
    L_474e0d:
        cmp dword ptr [esp + 0x2c], ebp
        jz L_474e25
        lea ecx, dword ptr [eax + eax*2]
        lea eax, dword ptr [esi + ecx*8 + 0x20]
        mov ecx, dword ptr [esi + ecx*8 + 0x20]
        or ecx, 0x1
        mov dword ptr [eax], ecx
        jmp L_474e39
    L_474e25:
        lea edx, dword ptr [eax + eax*2]
        mov ecx, dword ptr [esi + edx*8 + 0x20]
        lea eax, dword ptr [esi + edx*8 + 0x20]
        and ecx, 0xfffffffe
        mov dword ptr [eax], ecx
        jmp L_474e39
    L_474e37:
        fstp st
    L_474e39:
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
RE_HOOK(0x4748f0, fn_4748f0, "8b 44 24 04 8b 54 24 10");
