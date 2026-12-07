// Nachbauten aus Welle 24, Paket 3 (0x450da0 bis 0x45dcf0): Rückrufe, die nur als Direktwert vorkommen
// (meist Nachrichtenfunktionen von Tabelleneinträgen), alle als naked asm 1:1 aus dem Listing. Beleg ghidra/dump.py
// <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include "switch_tables.h"

namespace {
auto* const sub_402450 = re::orig<void* __cdecl()>(0x402450);
auto* const renderer_table = re::orig<uint8_t* __cdecl()>(0x402460);
auto* const command_allowed_42cf10 = re::orig<int __cdecl(int a, int b, int c)>(0x42cf10);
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
auto* const bug_message_431da0 =
    re::orig<int __cdecl(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*p1*/, void* /*p2*/)>(0x431da0);
auto* const state_reset_433750 = re::orig<int __cdecl(void* p, int a2, int timer_owner)>(0x433750);
auto* const unit_tick_433970 = re::orig<uint32_t __cdecl(void* p, void* a2, void* a3)>(0x433970);
auto* const release_target_effects_433f10 = re::orig<void* __cdecl(void* p)>(0x433f10);
auto* const orient_and_glow_4340e0 = re::orig<void __cdecl(void* p)>(0x4340e0);
auto* const node_init_434540 = re::orig<void __cdecl(void* p)>(0x434540);
auto* const find_and_update_439480 = re::orig<void __cdecl()>(0x439480);
auto* const obj_place_452200 = re::orig<int __cdecl(int* p, const int* q)>(0x452200);
auto* const pow_fields_load_4533c0 = re::orig<int __cdecl(const char* name, void* dst, int* idx)>(0x4533c0);
auto* const polys_submit_453480 = re::orig<int __cdecl(void* a1, void* b)>(0x453480);
auto* const base_value_4536a0 = re::orig<float __cdecl(void* p)>(0x4536a0);
auto* const base_value_scaled_453750 = re::orig<float __cdecl(void* p)>(0x453750);
auto* const id_value_453770 = re::orig<int __cdecl(int id)>(0x453770);
auto* const spawn_effect_1313_4554e0 = re::orig<int __cdecl(void* p, int slot)>(0x4554e0);
auto* const ray_blocked_to_point_4559b0 = re::orig<int __cdecl(const float* /*from*/, const float* /*to*/)>(0x4559b0);
auto* const event_effect_1c13_455a70 = re::orig<int __cdecl(int, const int* pos)>(0x455a70);
auto* const dist_inv_set_455ae0 = re::orig<int __cdecl(void* p)>(0x455ae0);
auto* const launch_init_4561e0 = re::orig<int __cdecl(int* p, const float* target)>(0x4561e0);
auto* const nearby_objects_notify_456290 = re::orig<int __cdecl(int* p, float limit)>(0x456290);
auto* const draw_beam_quad_4563c0 = re::orig<int __cdecl(void* p, float* line, void* q)>(0x4563c0);
auto* const pow_slots_alloc_458780 = re::orig<int __cdecl(int* pp, unsigned count)>(0x458780);
auto* const pow_slot_set_first_free_4587e0 = re::orig<int __cdecl(int, const void*, unsigned)>(0x4587e0);
auto* const pow_slots_call_458ff0_458830 = re::orig<int __cdecl(int* p, unsigned n)>(0x458830);
auto* const pow_slots_call_459260_458870 = re::orig<int __cdecl(int* p, unsigned n)>(0x458870);
auto* const free_array_4588f0 = re::orig<int __cdecl(void** pp, uint32_t n)>(0x4588f0);
auto* const flags_clear_all_458940 = re::orig<void __cdecl(uint8_t* a, uint32_t n, uint32_t* out)>(0x458940);
auto* const slot_effect_spawn_45a880 = re::orig<int __cdecl(void*, int, int)>(0x45a880);
auto* const slot_spawn_effects_45aa20 = re::orig<void* __cdecl(void* p, int idx)>(0x45aa20);
auto* const pow_slot_add_45bef0 = re::orig<int __cdecl(int* p, int a)>(0x45bef0);
auto* const cherry_bomber_effect_45bfd0 = re::orig<void* __cdecl(void* p)>(0x45bfd0);
auto* const grid_visit_cb_45ba30_45c0e0 = re::orig<int __cdecl(uint8_t** pp)>(0x45c0e0);
auto* const cherry_explosion_create_45c120 = re::orig<int __cdecl(void*, void*, int)>(0x45c120);
auto* const dispatch_24d_then_4a5280_45c5c0 = re::orig<int __cdecl(int* p, void* q)>(0x45c5c0);
auto* const target_state_reset_45ca00 = re::orig<int __cdecl(int* p)>(0x45ca00);
auto* const draw_segment_quads_45d680 = re::orig<void __cdecl(void* ctx, void* o)>(0x45d680);
auto* const cast_vector_from_quat_4704a0 = re::orig<void __cdecl(int, int)>(0x4704a0);
auto* const list_foreach_named_488170 = re::orig<int __cdecl(void*, const char*, void*, int)>(0x488170);
auto* const tree_rebuild_4897a0 = re::orig<void __cdecl(void*)>(0x4897a0);
auto* const list_remove_item_clear_20_489900 = re::orig<int __cdecl(void*, void*)>(0x489900);
auto* const net_object_add_489930 = re::orig<void* __cdecl(void*, const void*, float, const void*)>(0x489930);
auto* const dispatch_a13_4918e0 = re::orig<void* __cdecl(const void*, int)>(0x4918e0);
auto* const dispatch_a14_491910 = re::orig<int __cdecl(int)>(0x491910);
auto* const dispatch_a15_491930 = re::orig<int __cdecl(void*, float)>(0x491930);
auto* const dispatch_a19_491960 = re::orig<int __cdecl(void*, const float*)>(0x491960);
auto* const send_a16_a18_491990 = re::orig<int __cdecl(int a)>(0x491990);
auto* const node_acquire_491fa0 =
    re::orig<void* __cdecl(int list, int a2, int* counter, int a4, uint32_t flags)>(0x491fa0);
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const entry_create_493ca0 =
    re::orig<void* __cdecl(int, void*, int, float, uint32_t, int, int, int, int, const int*)>(0x493ca0);
auto* const cast_vector_set_4942c0 = re::orig<void __cdecl(void*, const float*)>(0x4942c0);
auto* const list_move_back_14_497300 = re::orig<int __cdecl(void*, void*)>(0x497300);
auto* const list_take_first_14_497330 = re::orig<void* __cdecl(void*)>(0x497330);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const field260_of_dispatch_122_49ab20 = re::orig<int __cdecl()>(0x49ab20);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const send_114_49ae00 = re::orig<int __cdecl(void*)>(0x49ae00);
auto* const node_add_pos_pair_4a46f0 = re::orig<int __cdecl(void*, const int*, const int*)>(0x4a46f0);
auto* const fn_4a5280 = re::orig<int __cdecl(void*, void*, uint32_t, const void*, const void*, int)>(0x4a5280);
auto* const fn_4a59c0 =
    re::orig<int __cdecl(const float*, const float*, float, float*, float*, int*, int, int)>(0x4a59c0);
auto* const circle_solve_out3_4a5df0 =
    re::orig<void __cdecl(const float* p1, const float* p2, const float* p3, float r, float* out)>(0x4a5df0);
auto* const grid_visit_cells_4a6e40 = re::orig<void __cdecl(void* cb, void* ctx, int grid, void* self, const float* pos,
                                                            float radius, uint32_t want, uint32_t skip)>(0x4a6e40);
auto* const global_5b7b3c_get = re::orig<int __cdecl()>(0x4b08d0);
auto* const global_5b7ef4_get = re::orig<int __cdecl()>(0x4effb0);
auto* const global_5b7ef8_get = re::orig<int __cdecl()>(0x4effc0);
auto* const global_5b7ec4_get = re::orig<void* __cdecl()>(0x4f0020);
auto* const global_5b7ecc_get = re::orig<int __cdecl()>(0x4f0030);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const global_5b7f1c_get = re::orig<int __cdecl()>(0x4f00b0);
auto* const global_5b7ff4_get = re::orig<int __cdecl()>(0x4f0370);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const sample_stop_4f4c70 = re::orig<int __cdecl(int)>(0x4f4c70);
auto* const sound_set_entry_value_4f5410 = re::orig<int __cdecl(int, int)>(0x4f5410);
auto* const sound_set_entry_vec3_4f55d0 = re::orig<int* __cdecl(int, const void*)>(0x4f55d0);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const node_recycle_by_key_511d90 = re::orig<int __cdecl(int)>(0x511d90);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const frame_rate_avg = re::orig<float __cdecl()>(0x533f20);
auto* const timer_ms_add_e0_537530 = re::orig<void* __cdecl(int, int, int*, int)>(0x537530);
auto* const timer_delete = re::orig<void __cdecl(void* timer)>(0x537560);
auto* const message_deliver = re::orig<int __cdecl(int to, int data, int kind, int a, int b)>(0x537db0);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const fields58_5c_set_538ee0 = re::orig<void* __cdecl(void*, int, int)>(0x538ee0);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const list_delete_safe = re::orig<int __cdecl(int)>(0x539000);
auto* const list_869d20_add_entry_539020 =
    re::orig<void* __cdecl(int, int, const int*, const int*, const int*, const int*, int)>(0x539020);
auto* const list_remove = re::orig<void __cdecl(void* node)>(0x53c030);
auto* const list_push_back = re::orig<void __cdecl(void* list, void* node)>(0x53c0e0);
auto* const list_first = re::orig<void* __cdecl(void* list)>(0x53c140);
auto* const quat_from_vectors_53c310 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c310);
auto* const fpu_atan2 = re::orig<double __cdecl(float, float)>(0x53c590);
auto* const vec3_dist_sq_53c960 = re::orig<double __cdecl(const float*, const float*)>(0x53c960);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const vec3_normalize_to_53cac0 = re::orig<float __cdecl(const float*, float*)>(0x53cac0);
auto* const light_entry_add_53ed30 = re::orig<void* __cdecl(int, const uint32_t*, float, uint32_t, int, int)>(0x53ed30);
auto* const node_move_children_and_requeue_53f1f0 = re::orig<int __cdecl(void*)>(0x53f1f0);
auto* const copy3_to_28_53f260 = re::orig<void* __cdecl(void*, const int*)>(0x53f260);
auto* const set_packed_bytes_to_floats_9c_53f280 = re::orig<int __cdecl(void*, uint32_t)>(0x53f280);
auto* const field70_set_reciprocal_53f2c0 = re::orig<void __cdecl(void*, float)>(0x53f2c0);
auto* const return_zero_53f4f0 = re::orig<int __cdecl(void*)>(0x53f4f0);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const dynamic_object_create_5400b0 = re::orig<int __cdecl(int, int, int, int, int, int)>(0x5400b0);
auto* const spw_find_trace_by_name_5401a0 = re::orig<int __cdecl(void*, const char*)>(0x5401a0);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);
auto* const spw_set_slot_speed = re::orig<int __cdecl(void*, uint32_t, float)>(0x540300);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const spw_find_named_child_then_541430_541a60 = re::orig<int __cdecl(int, const char*, void*, int*)>(0x541a60);
auto* const partner_release_541ac0 = re::orig<void __cdecl(void*)>(0x541ac0);
auto* const spw_attach_by_locator_541c60 =
    re::orig<int __cdecl(void*, void*, uint32_t, uint32_t, const char*, const char*)>(0x541c60);
auto* const event_insert_scaled_542160 =
    re::orig<int __cdecl(void* obj, float key, uint32_t a, int idx, uint32_t b, const void* src)>(0x542160);
auto* const event_insert_type_field_5421a0 =
    re::orig<int __cdecl(void* obj, uint32_t a, int idx, uint32_t b, const void* src)>(0x5421a0);
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const file_load_dispatch_wrapper_545d20 =
    re::orig<int __cdecl(const char* path, void* display, int* out, int a)>(0x545d20);
auto* const ray_sphere_tree_trace_549420 =
    re::orig<int __cdecl(int g, const float* origin, const float* dir, float dist, void* out, float* d2)>(0x549420);
auto* const ray_vs_bounds_54a280 =
    re::orig<int __cdecl(int g, const float* origin, const float* dir, float dist, void* out, float* d2)>(0x54a280);
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const crt_cintrindisp2_stub_54e29a = re::orig<void()>(0x54e29a);
}  // namespace

// Nachrichtenfunktion des Tabelleneintrags 0x93 (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. unit_tick_433970, crt_rand_54e0bf, sub_402450, file_load_dispatch_wrapper_545d20; Texte
// "Export/Pows/cworkm.pow", "burrow"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl
// übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x450da0
__declspec(naked) int __cdecl entry_93_message_450da0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x50
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x68]
        cmp eax, 0x215
        push edi
        ja L_451a03
        jz L_45114b
        dec eax
        jz L_450e32
        sub eax, 0x5
        jz L_450dea
        sub eax, 0x20d
        jnz L_451afb
        push ecx
        mov ecx, dword ptr [esp + 0x78]
        push ecx
        push esi
        call dword ptr [unit_tick_433970]
        jmp L_451af8
    L_450dea:
        mov eax, dword ptr [esi + 0x58]
        test ah, 0x1
        jz L_451afb
        mov eax, dword ptr [esi + 0xf8]
        mov ebx, 0x1
        cmp eax, ebx
        jle L_451afb
        cmp eax, 0x11
        jge L_451afb
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        idiv ecx
        cmp edx, ebx
        jnz L_451afb
        inc dword ptr [esi + 0xf8]
        jmp L_451afb
    L_450e32:
        mov eax, dword ptr [esp + 0x70]
        mov edx, dword ptr [esp + 0x64]
        mov dword ptr [esi + 0x2c], eax
        push ecx
        mov dword ptr [eax + 0xcc], edx
        mov eax, dword ptr [esi + 0x2c]
        lea ecx, dword ptr [esp + 0x18]
        fld dword ptr [eax + 0xa4]
        fmul dword ptr ds:[0x55c494]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x565158
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov edx, dword ptr [esp + 0x84]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x30]
        add edx, 0x8
        add esp, 0x10
        rep stosd
        mov eax, dword ptr [edx]
        push 0x0
        mov dword ptr [esp + 0x24], eax
        lea eax, dword ptr [esp + 0x24]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x2c], ecx
        mov ecx, dword ptr [esp + 0x1c]
        mov edx, dword ptr [edx + 0x8]
        push 0x0
        mov dword ptr [esp + 0x34], edx
        push 0x0
        fld dword ptr [esp + 0x38]
        fadd dword ptr ds:[0x55c58c]
        push ecx
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x3f800000
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        fstp dword ptr [esp + 0x3c]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        lea ebx, dword ptr [esi + 0x154]
        add esp, 0x18
        mov dword ptr [esp + 0x10], eax
        mov edi, 0x5650e0
        mov ebp, ebx
    L_450efe:
        mov edx, dword ptr [edi]
        mov eax, dword ptr [esp + 0x10]
        push edx
        push eax
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [ebp], eax
        add edi, 0x4
        add esp, 0x8
        add ebp, 0x4
        cmp edi, 0x565114
        jl L_450efe
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x4
        test eax, eax
        jz L_450f48
        mov ecx, dword ptr [esp + 0x10]
        push eax
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x30
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_450f48:
        mov eax, dword ptr [esp + 0x74]
        mov eax, dword ptr [eax + 0x38]
        cmp eax, 0x3
        mov dword ptr [esi + 0x18], eax
        jnc L_450f5b
        test eax, eax
        ja L_450f62
    L_450f5b:
        mov dword ptr [esi + 0x18], 0x1
    L_450f62:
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
        mov eax, dword ptr [esp + 0x6c]
        xor ebp, ebp
        push ebp
        push ebp
        push 0x216
        push eax
        fstp dword ptr [esp + 0x2c]
        call dword ptr [input_dispatch]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c308]
        mov dword ptr [esi + 0x1c], eax
        mov dword ptr [eax + 0x24], ebp
        mov ecx, dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 0x2c]
        mov edi, dword ptr [esp + 0x2c]
        mov dword ptr [ecx + 0x28], ebp
        push edi
        call dword ptr [fpu_sin]
        mov edx, dword ptr [esi + 0x1c]
        push edi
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
        xor edi, edi
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esi + 0x1c]
        mov dword ptr [eax + 0x34], 0x3f800000
    L_451007:
        mov edx, dword ptr [ebp]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], edi
        push ecx
        push 0x450bc0
        push edx
        push 0x0
        push eax
        call dword ptr [event_insert_type_field_5421a0]
        add esp, 0x14
        inc edi
        add ebp, 0x4
        cmp edi, 0xd
        jc L_451007
        mov edx, dword ptr [esi + 0x160]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], 0xe
        push ecx
        push 0x450bc0
        push edx
        push 0x0
        push 0x425c0000
        push eax
        call dword ptr [event_insert_scaled_542160]
        mov edx, dword ptr [esi + 0x170]
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], 0xf
        push ecx
        push 0x450bc0
        push edx
        push 0x0
        push 0x42300000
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
        add eax, 0x144
        mov edx, 0x3
        mov edi, 0x1c
    L_4510ae:
        mov ebx, dword ptr [esi + 0x2c]
        cmp dword ptr [ebx + 0x1c], edi
        jnz L_4510bd
        lea ebx, dword ptr [eax + 0x18]
        mov dword ptr [ecx], ebx
        jmp L_4510bf
    L_4510bd:
        mov dword ptr [ecx], eax
    L_4510bf:
        add ecx, 0x4
        add eax, 0x8
        dec edx
        jnz L_4510ae
        mov ecx, dword ptr [esp + 0x64]
        push ecx
        push esi
        push esi
        call dword ptr [state_reset_433750]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0xc
        lea edx, dword ptr [esp + 0x14]
        mov dword ptr [esi + 0x188], 0xd
        push edx
        mov dword ptr [esp + 0x18], 0x0
        mov dword ptr [esp + 0x1c], 0xbf800000
        push 0x0
        fld dword ptr [eax + 0xa4]
        fmul dword ptr ds:[0x55c584]
        push 0x0
        push 0x0
        push 0x0
        push 0x3e19999a
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x1f3
        push ecx
        push 0x2
        call dword ptr [entry_create_493ca0]
        mov dword ptr [esi + 0x104], eax
        mov esi, dword ptr [esi + 0x2c]
        add esp, 0x28
        cmp dword ptr [esi + 0x1c], edi
        jnz L_451afb
        mov dword ptr [esi + 0x90], 0x41f00000
        jmp L_451afb
    L_45114b:
        push esi
        call dword ptr [orient_and_glow_4340e0]
        mov ecx, dword ptr [esi + 0x104]
        add esp, 0x4
        test ecx, ecx
        jz L_451178
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [edx + 0xc4]
        test eax, eax
        jz L_451178
        add eax, 0x54
        push eax
        push ecx
        call dword ptr [cast_vector_set_4942c0]
        add esp, 0x8
    L_451178:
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
        mov edx, dword ptr [esi + 0x148]
        mov dword ptr [esi + 0x14c], edx
        fstp dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x148], eax
        mov eax, dword ptr [esi + 0x60]
        dec eax
        cmp eax, 0xe
        ja L_4519f8
        cmp eax, 0
        je L_4511de
        cmp eax, 1
        je L_4511de
        cmp eax, 2
        je L_4519f8
        cmp eax, 3
        je L_4519f8
        cmp eax, 4
        je L_4519f8
        cmp eax, 5
        je L_4513f9
        cmp eax, 6
        je L_451456
        cmp eax, 7
        je L_4514a2
        cmp eax, 8
        je L_45155c
        cmp eax, 9
        je L_4515fe
        cmp eax, 10
        je L_4516bd
        cmp eax, 11
        je L_45182a
        cmp eax, 12
        je L_45190b
        cmp eax, 13
        je L_451957
        cmp eax, 14
        je L_45199c
        int 3  // Sprungtabelle 0x451b78 (15 Einträge), eax vorher geprüft
    L_4511de:
        test byte ptr [esi + 0x58], 0x40
        mov eax, dword ptr [esi + 0x2c]
        fld dword ptr [eax + 0x90]
        jz L_4512f5
        fmul dword ptr ds:[0x55c5c8]
        mov ecx, dword ptr [eax + 0xc4]
        fstp dword ptr [ecx + 0x44]
        mov eax, dword ptr [esi + 0x2c]
        fld dword ptr [eax + 0xa0]
        fmul dword ptr ds:[0x55c388]
        mov edx, dword ptr [eax + 0xc4]
        fstp dword ptr [edx + 0x40]
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_451290
        mov eax, dword ptr [esi + 0x188]
        mov edi, 0x5
        cmp eax, edi
        jz L_45126d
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
        add esp, 0x28
    L_45126d:
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [esi + 0x168]
        mov eax, dword ptr [esi + 0x1c]
        push ecx
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x188], edi
        jmp L_451afb
    L_451290:
        mov eax, dword ptr [esi + 0x188]
        mov edi, 0x6
        cmp eax, edi
        jz L_4512e5
        mov ecx, dword ptr [esi + 0x16c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x16c]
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
        push 0x234
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
    L_4512e5:
        mov eax, dword ptr [esi + 0x16c]
        push 0x3f800000
        jmp L_4519eb
    L_4512f5:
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
        jnz L_451392
        mov eax, dword ptr [esi + 0x188]
        xor edi, edi
        test eax, eax
        jz L_451366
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
    L_451366:
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c320]
        mov edx, dword ptr [esi + 0x1c]
        push ecx
        mov ecx, dword ptr [esi + 0x154]
        fstp dword ptr [esp]
        push ecx
        push edx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x188], edi
        jmp L_451afb
    L_451392:
        mov eax, dword ptr [esi + 0x188]
        mov edi, 0x2
        cmp eax, edi
        jz L_4513d6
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
    L_4513d6:
        mov ecx, dword ptr [esi + 0x15c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ecx
        push edx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x188], edi
        jmp L_451afb
    L_4513f9:
        cmp dword ptr [esi + 0x188], 0xb
        jz L_451806
        mov eax, dword ptr [esi + 0x180]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x180]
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
        mov edi, 0xb
        add ecx, 0x20
        push ecx
        push 0x234
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
        jmp L_451806
    L_451456:
        cmp dword ptr [esi + 0x188], 0xc
        jz L_451806
        mov ecx, dword ptr [esi + 0x184]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x184]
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
        mov edi, 0xc
        jmp L_451806
    L_4514a2:
        cmp dword ptr [esi + 0x188], 0xa
        jz L_451806
        mov ecx, dword ptr [esi + 0x17c]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x17c]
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
        mov edi, 0xa
        jz L_451524
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_451501
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_451501:
        sub eax, 0x0
        jz L_45151b
        dec eax
        jnz L_451806
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        push 0x236
        jmp L_451530
    L_45151b:
        mov eax, dword ptr [esi + 0x2c]
        add eax, 0x20
        push eax
        jmp L_45152b
    L_451524:
        mov ecx, dword ptr [esi + 0x2c]
        add ecx, 0x20
        push ecx
    L_45152b:
        push 0x235
    L_451530:
        call dword ptr [sound_play_slot_plain_4f4870]
        mov edx, dword ptr [esi + edi*4 + 0x154]
        mov eax, dword ptr [esi + 0x1c]
        add esp, 0x8
        push 0x3f800000
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x188], edi
        jmp L_451afb
    L_45155c:
        cmp dword ptr [esi + 0x188], 0x9
        jz L_4515da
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
        mov edi, 0x9
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4515b0
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4515b0:
        sub eax, 0x0
        jz L_4515c6
        dec eax
        jnz L_4515da
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        push 0x238
        jmp L_4515d2
    L_4515c6:
        mov eax, dword ptr [esi + 0x2c]
        add eax, 0x20
        push eax
        push 0x237
    L_4515d2:
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_4515da:
        mov ecx, dword ptr [esi + edi*4 + 0x154]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push ecx
        push edx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x188], edi
        jmp L_451afb
    L_4515fe:
        mov eax, dword ptr [esi + 0x188]
        mov edi, 0x9
        cmp eax, edi
        jz L_451685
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
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_451652
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_451652:
        sub eax, 0x0
        jz L_451668
        dec eax
        jnz L_45167c
        mov ecx, dword ptr [esi + 0x2c]
        add ecx, 0x20
        push ecx
        push 0x238
        jmp L_451674
    L_451668:
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        push 0x237
    L_451674:
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_45167c:
        push esi
        call dword ptr [node_init_434540]
        add esp, 0x4
    L_451685:
        mov eax, dword ptr [esi + 0x58]
        test ah, 0x40
        jz L_45169a
        mov eax, dword ptr [esi + 0x178]
        push 0x0
        jmp L_4519eb
    L_45169a:
        mov edx, dword ptr [esi + 0x178]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x188], edi
        jmp L_451afb
    L_4516bd:
        mov eax, dword ptr [esi + 0x188]
        mov ebx, 0x8
        cmp eax, ebx
        jz L_451806
        mov eax, dword ptr [esi + 0x2c]
        push 0x0
        mov edi, ebx
        mov ecx, dword ptr [eax + 0xc4]
        mov edx, dword ptr [eax + 0xcc]
        add ecx, 0x1c
        push ecx
        push 0x24a
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0xe8]
        push eax
        call dword ptr [send_11a_49ad60]
        mov ebp, eax
        add esp, 0x14
        test ebp, ebp
        jz L_45177d
        mov ecx, dword ptr [ebp + 0xcc]
        push 0x0
        push 0x0
        push 0x1c15
        push ecx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0xe8], 0x0
        push 0x0
        mov edx, dword ptr [eax + 0xc4]
        fld dword ptr [edx + 0x54]
        fmul dword ptr ds:[0x55c310]
        fstp dword ptr [esp + 0x28]
        mov ecx, dword ptr [eax + 0xc4]
        fld dword ptr [ecx + 0x58]
        fmul dword ptr ds:[0x55c310]
        mov ecx, dword ptr [ebp + 0xcc]
        fstp dword ptr [esp + 0x2c]
        mov edx, dword ptr [eax + 0xc4]
        lea eax, dword ptr [esp + 0x28]
        push eax
        push 0x1c13
        fld dword ptr [edx + 0x5c]
        fmul dword ptr ds:[0x55c310]
        push ecx
        fstp dword ptr [esp + 0x3c]
        call dword ptr [input_dispatch]
        add esp, 0x20
    L_45177d:
        push esi
        call dword ptr [release_target_effects_433f10]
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
        add esp, 0x2c
        mov dword ptr [esi + 0x188], ebx
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        idiv ecx
        sub edx, 0x0
        jz L_4517f2
        dec edx
        jz L_4517e4
        dec edx
        jnz L_451806
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        push 0x233
        jmp L_4517fe
    L_4517e4:
        mov eax, dword ptr [esi + 0x2c]
        add eax, 0x20
        push eax
        push 0x232
        jmp L_4517fe
    L_4517f2:
        mov ecx, dword ptr [esi + 0x2c]
        add ecx, 0x20
        push ecx
        push 0x231
    L_4517fe:
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_451806:
        mov edx, dword ptr [esi + edi*4 + 0x154]
        mov eax, dword ptr [esi + 0x1c]
        push 0x3f800000
        push edx
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        mov dword ptr [esi + 0x188], edi
        jmp L_451afb
    L_45182a:
        test byte ptr [esi + 0x58], 0x40
        jz L_451891
        mov ecx, dword ptr [esi + 0xe8]
        push ecx
        call dword ptr [send_11a_49ad60]
        mov ebp, eax
        add esp, 0x4
        test ebp, ebp
        jz L_451889
        lea edx, dword ptr [ebp + 0x30]
        push edx
        call dword ptr [list_first]
        mov ebx, dword ptr [eax + 0x8]
        push ebx
        call dword ptr [partner_release_541ac0]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0x8
        mov ecx, dword ptr [eax + 0x20]
        mov dword ptr [ebp + 0x20], ecx
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [edx + 0x24]
        mov dword ptr [ebp + 0x24], eax
        mov ecx, dword ptr [esi + 0x2c]
        mov edx, dword ptr [ecx + 0x28]
        mov dword ptr [ebp + 0x28], edx
        mov ecx, dword ptr [ebx + 0xc]
        and ecx, 0xffffffbf
        mov dword ptr [ebx + 0xc], ecx
        mov eax, dword ptr [ebp + 0x18]
        and eax, 0xfeffffff
        mov dword ptr [ebp + 0x18], eax
    L_451889:
        mov eax, dword ptr [esi + 0x58]
        and al, 0xbf
        mov dword ptr [esi + 0x58], eax
    L_451891:
        fld dword ptr [esi + 0x130]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_4518d4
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
        mov dword ptr [esi + 0x188], edi
        jmp L_451afb
    L_4518d4:
        fld dword ptr [esi + 0x130]
        fmul dword ptr ds:[0x55c574]
        mov ecx, dword ptr [esi + 0x1c]
        fstp dword ptr [ecx + 0x134]
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c4c4]
        mov dword ptr [esi + 0x188], edi
        fsubr dword ptr [esi + 0x130]
        fstp dword ptr [esi + 0x130]
        jmp L_451afb
    L_45190b:
        cmp dword ptr [esi + 0x188], 0x3
        jz L_4519df
        mov edx, dword ptr [esi + 0x160]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x160]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        mov edi, 0x3
        jmp L_4519df
    L_451957:
        cmp dword ptr [esi + 0x188], 0x4
        jz L_4519df
        mov edx, dword ptr [esi + 0x164]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x164]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        mov edi, 0x4
        jmp L_4519df
    L_45199c:
        cmp dword ptr [esi + 0x188], 0x7
        jz L_4519df
        mov edx, dword ptr [esi + 0x170]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x170]
        mov edx, dword ptr [esi + 0x1c]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        mov edi, 0x7
    L_4519df:
        mov eax, dword ptr [esi + edi*4 + 0x154]
        push 0x3f800000
    L_4519eb:
        mov ecx, dword ptr [esi + 0x1c]
        push eax
        push ecx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
    L_4519f8:
        mov dword ptr [esi + 0x188], edi
        jmp L_451afb
    L_451a03:
        sub eax, 0x31c
        jz L_451b31
        sub eax, 0x44
        jnz L_451afb
        call dword ptr [send_122_49ab00]
        cmp dword ptr [eax + 0x234], 0x1e
        jnc L_451afb
        mov eax, dword ptr [esi + 0x2c]
        cmp dword ptr [eax + 0x1c], 0x1b
        jnz L_451afb
        mov ebx, 0x1
        xor edi, edi
        mov dword ptr [esp + 0x48], ebx
        mov dword ptr [esp + 0x58], 0x64
        mov dword ptr [esp + 0x5c], edi
        mov edx, dword ptr [eax + 0x14]
        add eax, 0x20
        mov dword ptr [esp + 0x24], edx
        mov dword ptr [esp + 0x44], edi
        mov dword ptr [esp + 0x40], edi
        mov dword ptr [esp + 0x4c], 0x3f800000
        mov dword ptr [esp + 0x50], edi
        mov dword ptr [esp + 0x54], edi
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x28], ecx
        lea ecx, dword ptr [esp + 0x20]
        mov edx, dword ptr [eax + 0x4]
        push edi
        mov dword ptr [esp + 0x30], edx
        push ecx
        mov eax, dword ptr [eax + 0x8]
        push 0x113
        mov dword ptr [esp + 0x3c], eax
        mov dword ptr [esp + 0x40], edi
        mov dword ptr [esp + 0x44], edi
        mov dword ptr [esp + 0x48], edi
        mov dword ptr [esp + 0x2c], 0x33
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, edi
        jz L_451ad9
        mov edx, dword ptr [eax + 0x10]
        mov ecx, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0xe8], edx
        mov eax, dword ptr [eax + 0xcc]
        mov edx, dword ptr [ecx + 0x10]
        push edi
        push edx
        push 0x1c14
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_451ad9:
        mov ebp, dword ptr [esi + 0x58]
        push 0x43d030
        or ebp, ebx
        push 0xf
        push esi
        mov dword ptr [esi + 0x60], 0x6
        mov dword ptr [esi + 0x64], ebx
        mov dword ptr [esi + 0x58], ebp
        call dword ptr [find_and_update_439480]
    L_451af8:
        add esp, 0xc
    L_451afb:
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
        call dword ptr [bug_message_431da0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_451b31:
        mov edx, dword ptr [esp + 0x70]
        fild dword ptr [edx]
        fcom dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x41
        jnz L_451b6b
        fcomp dword ptr ds:[0x55c404]
        fnstsw ax
        test ah, 0x41
        jnz L_451b5e
        mov eax, 0x2
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_451b5e:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_451b6b:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        fstp st
        pop ebx
        add esp, 0x50
        ret
    }
}
RE_HOOK(0x450da0, entry_93_message_450da0, "8b 4c 24 04 83 ec 50");

// Nachrichtenfunktion des Tabelleneintrags 0xb2 (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. message_on_2_release_notify_538140, obj_place_452200, timer_delete, frame_seconds_avg. naked
// asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x451d10
__declspec(naked) int __cdecl entry_b2_message_451d10(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x44
        xor ecx, ecx
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x50]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        cmp eax, ecx
        jnz L_451d53
        mov ecx, dword ptr [esp + 0x60]
        mov edx, dword ptr [esp + 0x64]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x74]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0x68]
        push edx
        push ebp
        mov dword ptr [eax + 0x8], ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_451d53:
        mov ebx, dword ptr [esp + 0x60]
        mov esi, dword ptr [eax + 0x8]
        mov edi, dword ptr [esp + 0x68]
        cmp ebx, 0x214
        ja L_452165
        cmp ebx, 0x214
        jz L_451e83
        mov eax, ebx
        dec eax
        jz L_451db4
        dec eax
        jz L_451d9b
        sub eax, 0x4
        jnz L_452173
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push esi
        call dword ptr [obj_place_452200]
        add esp, 0x8
        jmp L_452173
    L_451d9b:
        mov esi, dword ptr [esi + 0x30]
        cmp esi, ecx
        jz L_452173
        push esi
        call dword ptr [timer_delete]
        add esp, 0x4
        jmp L_452173
    L_451db4:
        mov edx, dword ptr [esp + 0x64]
        mov dword ptr [esi + 0x28], ecx
        mov dword ptr [esi], edx
        mov dword ptr [esi + 0x34], 0x8
        mov dword ptr [esi + 0x8], ecx
        mov dword ptr [esi + 0x2c], ecx
        mov eax, dword ptr [edi + 0x14]
        mov dword ptr [esi + 0xc], eax
        mov edx, dword ptr [edi + 0x18]
        mov dword ptr [esi + 0x10], edx
        mov eax, dword ptr [edi + 0x1c]
        mov dword ptr [esi + 0x14], eax
        mov dword ptr [esi + 0x4], ecx
        call dword ptr [frame_seconds_avg]
        mov ecx, dword ptr [esi]
        mov dword ptr [esp + 0x44], 0x0
        fmul dword ptr ds:[0x55c310]
        add ecx, 0x20
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x0
        push 0x1008c8
        mov edx, dword ptr [ecx]
        push 0x0
        fstp dword ptr [esp + 0x60]
        mov dword ptr [esp + 0x40], edx
        mov eax, dword ptr [ecx + 0x4]
        mov edx, dword ptr [esp + 0x60]
        mov dword ptr [esp + 0x44], eax
        mov ecx, dword ptr [ecx + 0x8]
        push edx
        mov dword ptr [esp + 0x4c], ecx
        push 0x3f000000
        fld dword ptr [esp + 0x50]
        fadd dword ptr ds:[0x55c320]
        lea eax, dword ptr [esp + 0x48]
        push 0x3f000000
        push eax
        push 0x20
        mov dword ptr [esp + 0x6c], 0x3f800000
        fstp dword ptr [esp + 0x5c]
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        push 0x1
        push 0x0
        push 0x2710
        push ebp
        mov dword ptr [esi + 0x2c], eax
        call dword ptr [timer_ms_add_e0_537530]
        add esp, 0x30
        mov dword ptr [esi + 0x30], eax
        jmp L_452173
    L_451e83:
        cmp dword ptr [esi + 0x4], ecx
        jnz L_452158
        cmp dword ptr [esi + 0x2c], ecx
        jz L_452158
        call dword ptr [frame_seconds_avg]
        fst dword ptr [esi + 0x24]
        fld dword ptr ds:[0x55c324]
        fld st
        fadd dword ptr [esi + 0xc]
        mov eax, dword ptr [esi]
        lea ecx, dword ptr [esp + 0x14]
        push ecx
        fst dword ptr [esp + 0x60]
        fstp dword ptr [esi + 0xc]
        fadd dword ptr [esi + 0x10]
        fstp dword ptr [esi + 0x10]
        fld st
        fmul dword ptr ds:[0x55c404]
        fsubr dword ptr [esi + 0x14]
        fstp dword ptr [esi + 0x14]
        fld dword ptr [esp + 0x60]
        fmul st, st(1)
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [eax + 0x20]
        mov eax, dword ptr [esi]
        fstp st
        fld dword ptr [esi + 0x10]
        fmul dword ptr [esi + 0x24]
        fadd dword ptr [eax + 0x24]
        fstp dword ptr [eax + 0x24]
        fld dword ptr [esi + 0x14]
        fmul dword ptr [esi + 0x24]
        mov eax, dword ptr [esi]
        fadd dword ptr [eax + 0x28]
        fstp dword ptr [eax + 0x28]
        fld dword ptr [esi + 0x24]
        fmul dword ptr [esi + 0xc]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esi + 0x24]
        fmul dword ptr [esi + 0x10]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esi + 0x24]
        fmul dword ptr [esi + 0x14]
        fstp dword ptr [esp + 0x20]
        call dword ptr [vec3_normalize_53ca50]
        fstp dword ptr [esp + 0x60]
        mov ecx, dword ptr [esp + 0x60]
        push 0x0
        push 0x0
        lea edx, dword ptr [esp + 0x38]
        push 0x0
        lea eax, dword ptr [esp + 0x30]
        push edx
        push eax
        lea edx, dword ptr [esp + 0x2c]
        lea edi, dword ptr [esi + 0x18]
        push ecx
        push edx
        push edi
        call dword ptr [fn_4a59c0]
        mov ebx, 0x1
        add esp, 0x24
        cmp eax, ebx
        jnz L_451f58
        lea eax, dword ptr [esp + 0x20]
        push eax
        push esi
        call dword ptr [obj_place_452200]
        add esp, 0x8
    L_451f58:
        mov eax, dword ptr [esi + 0x2c]
        test eax, eax
        jz L_451f7d
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0x20]
        mov dword ptr [eax + 0x14], edx
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [esi + 0x2c]
        mov edx, dword ptr [eax + 0x24]
        mov dword ptr [ecx + 0x18], edx
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [esi + 0x2c]
        mov edx, dword ptr [eax + 0x28]
        mov dword ptr [ecx + 0x1c], edx
    L_451f7d:
        cmp dword ptr [esi + 0x8], ebx
        jnz L_452125
        mov ecx, dword ptr [esi + 0x34]
        inc ecx
        mov eax, ecx
        mov dword ptr [esi + 0x34], ecx
        cmp eax, 0x8
        jc L_451f9b
        mov dword ptr [esi + 0x34], 0x0
    L_451f9b:
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x5c], eax
        fild dword ptr [esp + 0x5c]
        fmul dword ptr ds:[0x55c5d0]
        fstp dword ptr [esp + 0x5c]
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x58], eax
        fild dword ptr [esp + 0x58]
        fmul dword ptr ds:[0x55c5d0]
        fstp dword ptr [esp + 0x58]
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x60], eax
        fild dword ptr [esp + 0x60]
        fmul dword ptr ds:[0x55c5d0]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esi + 0x14]
        fld dword ptr [esi + 0x10]
        fld dword ptr [esi + 0xc]
        fld st(2)
        fmul st, st(3)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fld st(1)
        fmul st, st(2)
        faddp st(1), st
        fstp dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x10]
        fstp st
        fstp st
        fstp st
        push eax
        call dword ptr [sqrt_guarded_53c9f0]
        fld st
        fmul dword ptr [esp + 0x60]
        mov eax, dword ptr [esi + 0x34]
        add esp, 0x4
        fmul dword ptr ds:[0x55c5cc]
        fld dword ptr [esi + 0xc]
        fmul dword ptr ds:[0x55c388]
        lea ecx, dword ptr [eax + eax*2]
        faddp st(1), st
        fstp dword ptr [esi + ecx*4 + 0x38]
        mov eax, dword ptr [esi + 0x34]
        fld st
        fmul dword ptr [esp + 0x58]
        add eax, 0x5
        fmul dword ptr ds:[0x55c5cc]
        fld dword ptr [esi + 0x10]
        fmul dword ptr ds:[0x55c388]
        lea edx, dword ptr [eax + eax*2]
        faddp st(1), st
        fstp dword ptr [esi + edx*4]
        mov eax, dword ptr [esi + 0x34]
        fmul dword ptr [esp + 0x60]
        lea eax, dword ptr [eax + eax*2]
        fmul dword ptr ds:[0x55c5cc]
        fld dword ptr [esi + 0x14]
        fmul dword ptr ds:[0x55c388]
        faddp st(1), st
        fstp dword ptr [esi + eax*4 + 0x40]
        fld dword ptr [esp + 0x5c]
        fmul dword ptr ds:[0x55c32c]
        mov eax, dword ptr [esi]
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x0
        fadd dword ptr ds:[0x55c32c]
        fsub dword ptr ds:[0x55c33c]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x5c]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x58]
        fadd dword ptr [eax + 0x24]
        push 0x180888
        push 0x0
        push 0x40000000
        lea ecx, dword ptr [esp + 0x44]
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x6c]
        fadd dword ptr [eax + 0x28]
        mov eax, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x5c], 0x3f800000
        push eax
        push eax
        fadd dword ptr ds:[0x55c320]
        push ecx
        push 0x20
        fstp dword ptr [esp + 0x5c]
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        test eax, eax
        jz L_452128
        mov ecx, dword ptr [esi + 0x34]
        lea edx, dword ptr [ecx + ecx*2]
        lea ecx, dword ptr [esi + edx*4 + 0x38]
        push ecx
        push 0x4521b0
        push eax
        call dword ptr [fields58_5c_set_538ee0]
        add esp, 0xc
        jmp L_452128
    L_452125:
        mov dword ptr [esi + 0x8], ebx
    L_452128:
        mov eax, dword ptr [esi]
        mov edx, dword ptr [eax + 0x20]
        mov dword ptr [edi], edx
        mov ecx, dword ptr [eax + 0x24]
        mov dword ptr [esi + 0x1c], ecx
        mov edx, dword ptr [eax + 0x28]
        mov dword ptr [esi + 0x20], edx
        lea eax, dword ptr [esi + 0x40]
        mov ecx, 0x8
    L_452143:
        fld dword ptr [esi + 0x24]
        fmul dword ptr ds:[0x55c464]
        add eax, 0xc
        dec ecx
        fsubr dword ptr [eax - 0xc]
        fstp dword ptr [eax - 0xc]
        jnz L_452143
    L_452158:
        mov eax, dword ptr [esi]
        add eax, 0x20
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_452165:
        mov eax, ebx
        sub eax, 0x216
        jz L_45219a
        sub eax, 0x39
        jz L_45219a
    L_452173:
        mov ecx, dword ptr [esp + 0x64]
        mov edx, dword ptr [esp + 0x5c]
        sub esp, 0xc
        mov eax, esp
        push edx
        push ebp
        mov dword ptr [eax], ebx
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [eax + 0x8], edi
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_45219a:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x44
        ret
    }
}
RE_HOOK(0x451d10, entry_b2_message_451d10, "83 ec 44 33 c9 53");

// Nachrichtenfunktion des Tabelleneintrags 0xd9 (eingetragen in text_49.cpp, k_entries_499db0_b), nur als Direktwert
// erreichbar. Ruft u. a. frame_seconds_avg, list_remove_item_clear_20_489900, sample_stop_4f4c70,
// node_move_children_and_requeue_53f1f0; Texte "Export/Pows/Netsphere.pow", "sprites/effects/AirExplosion". naked asm
// 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4526a0
__declspec(naked) int __cdecl entry_d9_message_4526a0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x50
        mov eax, dword ptr [esp + 0x54]
        push ebx
        push ebp
        push esi
        mov ecx, dword ptr [eax + 0x2c]
        push edi
        mov esi, dword ptr [ecx + 0x8]
        call dword ptr [frame_seconds_avg]
        mov eax, dword ptr [esp + 0x6c]
        mov ecx, dword ptr [esp + 0x74]
        fstp dword ptr [esp + 0x10]
        mov edi, dword ptr [esp + 0x70]
        cmp eax, 0x21a
        ja L_4530de
        cmp eax, 0x21a
        jz L_4530c9
        cmp eax, 0x214
        ja L_452f51
        jz L_452f44
        cmp eax, 0x10
        ja L_452a63
        jz L_452a4a
        dec eax
        jz L_4527c7
        dec eax
        jnz L_453357
        mov eax, dword ptr [esi + 0x64]
        xor ebp, ebp
        cmp eax, ebp
        jz L_452726
        mov edx, dword ptr ds:[0x5d20fc]
        push eax
        push edx
        call dword ptr [list_remove_item_clear_20_489900]
        add esp, 0x8
        mov dword ptr [esi + 0x64], ebp
    L_452726:
        mov eax, dword ptr [esi + 0x68]
        cmp eax, ebp
        jl L_45273d
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0x68], 0xffffffff
    L_45273d:
        mov eax, dword ptr [esi + 0x60]
        cmp eax, ebp
        jz L_45274d
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
    L_45274d:
        mov eax, dword ptr [esi + 0x20]
        cmp eax, ebp
        jz L_45275d
        push eax
        call dword ptr [list_delete_safe]
        add esp, 0x4
    L_45275d:
        mov eax, dword ptr [esi + 0x5c]
        cmp eax, ebp
        jz L_452770
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x5c], ebp
    L_452770:
        mov eax, dword ptr [esi + 0x54]
        cmp eax, ebp
        jz L_452783
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x54], ebp
    L_452783:
        call dword ptr [send_122_49ab00]
        mov ebx, eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebp
        jz L_453357
    L_4527a0:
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
        jnz L_4527a0
        jmp L_453357
    L_4527c7:
        add ecx, 0x8
        mov dword ptr [esi], edi
        add edi, 0x20
        xor ebp, ebp
        mov edx, dword ptr [ecx]
        mov dword ptr [edi], edx
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edi + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edi + 0x8], ecx
        mov dword ptr [esi + 0x8], ebp
        mov dword ptr [esi + 0x5c], ebp
        mov dword ptr [esi + 0x58], ebp
        mov dword ptr [esi + 0x64], ebp
        mov dword ptr [esi + 0x4], ebp
        mov dword ptr [esi + 0x68], 0xffffffff
        call dword ptr [global_5b7b3c_get]
        mov edx, eax
        mov eax, dword ptr [esi]
        mov eax, dword ptr [eax + 0x1c]
        lea ecx, dword ptr [eax + eax*4]
        shl ecx, 0x3
        sub ecx, eax
        lea eax, dword ptr [esi + 0x24]
        push eax
        push eax
        fld dword ptr [edx + ecx*4 + 0x44]
        fmul dword ptr ds:[0x55c31c]
        push 0x5651f4
        mov dword ptr [esi + 0x54], ebp
        fstp dword ptr [esi + 0x6c]
        call dword ptr [pow_fields_load_4533c0]
        add esp, 0xc
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x10]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x5651d0
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov dword ptr [esp + 0x24], 0x3e800000
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e800000
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], ecx
        lea eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], edx
        push 0x40000000
        lea ecx, dword ptr [esp + 0x28]
        push eax
        lea edx, dword ptr [esp + 0x40]
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x50]
        push edx
        push eax
        push 0x666
        push ecx
        mov dword ptr [esp + 0x60], ebp
        mov dword ptr [esp + 0x64], ebp
        mov dword ptr [esp + 0x54], 0x3f800000
        mov dword ptr [esp + 0x58], 0x3e800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x10], eax
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x10]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x5651d0
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov dword ptr [esp + 0x44], ebp
        mov dword ptr [esp + 0x48], ebp
        mov dword ptr [esp + 0x38], 0x3f800000
        mov dword ptr [esp + 0x24], 0x3e800000
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e800000
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], ecx
        lea eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], edx
        push 0x41800000
        lea ecx, dword ptr [esp + 0x28]
        push eax
        lea edx, dword ptr [esp + 0x40]
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x50]
        push edx
        push eax
        push 0x666
        push ecx
        mov dword ptr [esp + 0x58], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x14], eax
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x10]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x5651b0
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov dword ptr [esp + 0x24], 0x3e800000
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e800000
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], ecx
        lea eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], edx
        push 0x41800000
        lea ecx, dword ptr [esp + 0x28]
        push eax
        lea edx, dword ptr [esp + 0x40]
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x50]
        push edx
        push eax
        push 0x667
        push ecx
        mov dword ptr [esp + 0x60], ebp
        mov dword ptr [esp + 0x64], ebp
        mov dword ptr [esp + 0x54], 0x3f800000
        mov dword ptr [esp + 0x58], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x18], eax
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x10]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x565190
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov dword ptr [esp + 0x24], 0x3e400000
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e400000
        mov edx, dword ptr [esp + 0x28]
        lea eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x2c], ecx
        push 0x41800000
        mov dword ptr [esp + 0x48], ebp
        mov dword ptr [esp + 0x4c], ebp
        mov dword ptr [esp + 0x3c], 0x3f700000
        mov dword ptr [esp + 0x40], 0x3f800000
        mov dword ptr [esp + 0x34], edx
        push eax
        lea ecx, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x40]
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x50]
        push edx
        push eax
        push 0x667
        push ecx
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x1c], eax
        jmp L_453357
    L_452a4a:
        mov eax, dword ptr [edi + 0x10]
        dec eax
        jnz L_453357
        push esi
        push edi
        call dword ptr [polys_submit_453480]
        add esp, 0x8
        jmp L_453357
    L_452a63:
        cmp eax, 0x213
        jnz L_453357
        mov edx, dword ptr [esi + 0x8]
        xor ebp, ebp
        push ebp
        push edx
        push 0x11a
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edi, eax
        add esp, 0x10
        cmp edi, ebp
        jnz L_452a94
        push ebp
        jmp L_453193
    L_452a94:
        mov eax, dword ptr [esi]
        lea ebx, dword ptr [edi + 0x20]
        mov cl, byte ptr [esi + 0x4]
        fld dword ptr [ebx]
        fsub dword ptr [eax + 0x20]
        test cl, 0x1
        fstp dword ptr [esp + 0x34]
        fld dword ptr [edi + 0x24]
        fsub dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [edi + 0x28]
        fsub dword ptr [eax + 0x28]
        fstp dword ptr [esp + 0x3c]
        jz L_452ca2
        cmp dword ptr [esi + 0x40], ebp
        jbe L_452bca
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x48]
        fcom dword ptr ds:[0x55c5e8]
        fst dword ptr [esi + 0x48]
        fnstsw ax
        test ah, 0x41
        jnz L_452bc8
        mov eax, dword ptr [esi + 0x40]
        mov edi, dword ptr [esi + 0x3c]
        fsub dword ptr ds:[0x55c5e8]
        mov edx, dword ptr [esi + 0x34]
        dec eax
        mov dword ptr [esi + 0x40], eax
        push 0x180a88
        lea ecx, dword ptr [eax + eax*8]
        fstp dword ptr [esi + 0x48]
        add ecx, edi
        fld dword ptr [esi + 0x2c]
        mov eax, dword ptr [edx + ecx*4 + 0x10]
        mov ecx, dword ptr [esi + 0x30]
        lea eax, dword ptr [eax + eax*8]
        lea edx, dword ptr [ecx + eax*4]
        mov eax, dword ptr [ecx + eax*4]
        mov dword ptr [esp + 0x44], eax
        mov eax, dword ptr [esi]
        fmul dword ptr [esp + 0x44]
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x48], ecx
        lea ecx, dword ptr [esp + 0x44]
        mov edx, dword ptr [edx + 0x8]
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esi + 0x2c]
        fmul dword ptr [esp + 0x48]
        mov dword ptr [esp + 0x4c], edx
        mov edx, dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esi + 0x2c]
        fmul dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x44]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esp + 0x48]
        fadd dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x4c]
        fadd dword ptr [eax + 0x28]
        lea eax, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x50], 0x0
        push eax
        push 0x3f800000
        fsub dword ptr ds:[0x55c34c]
        push 0x3f800000
        push 0x3f800000
        push ecx
        push edx
        mov dword ptr [esp + 0x6c], 0x0
        mov dword ptr [esp + 0x70], 0x0
        fstp dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x74], 0x3f800000
        mov dword ptr [esp + 0x2c], 0xffffff00
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        jmp L_452bca
    L_452bc8:
        fstp st
    L_452bca:
        fld dword ptr [esi + 0x2c]
        fcomp dword ptr [esi + 0x28]
        fnstsw ax
        test ah, 0x1
        jz L_452be8
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c344]
        fadd dword ptr [esi + 0x2c]
        fstp dword ptr [esi + 0x2c]
    L_452be8:
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x4c]
        fld qword ptr ds:[0x55c390]
        call dword ptr [crt_cintrindisp2_stub_54e29a]
        fstp dword ptr [esi + 0x4c]
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c33c]
        fsubr dword ptr [esi + 0x50]
        fld qword ptr ds:[0x55c390]
        call dword ptr [crt_cintrindisp2_stub_54e29a]
        mov eax, dword ptr [esi]
        fstp dword ptr [esi + 0x50]
        mov ecx, dword ptr [ebx]
        add eax, 0x20
        mov dword ptr [eax], ecx
        mov edx, dword ptr [ebx + 0x4]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [ebx + 0x8]
        mov dword ptr [eax + 0x8], ecx
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000003
        jns L_452c40
        dec eax
        or eax, 0xfffffffc
        inc eax
    L_452c40:
        cmp eax, 0x1
        mov eax, dword ptr [esi + 0x4]
        jnz L_452c4c
        or al, 0x10
        jmp L_452c4e
    L_452c4c:
        and al, 0xef
    L_452c4e:
        mov edi, dword ptr [esi]
        mov dword ptr [esi + 0x4], eax
        call dword ptr [frame_seconds_avg]
        fmul dword ptr [esi + 0x6c]
        mov edx, dword ptr [esi]
        fsubr dword ptr [edi + 0x84]
        fstp dword ptr [edx + 0x84]
        mov eax, dword ptr [esi]
        fld dword ptr [eax + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_453357
        mov eax, dword ptr [esi + 0x54]
        cmp eax, ebp
        jz L_453357
        push eax
        call dword ptr [dispatch_a14_491910]
        mov ecx, dword ptr [esi]
        add esp, 0x4
        mov dword ptr [esi + 0x54], ebp
        push ebp
        push ecx
        jmp L_453196
    L_452ca2:
        cmp dword ptr [esi + 0x44], 0x1
        jnz L_452cae
        push ebp
        jmp L_453195
    L_452cae:
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x38]
        faddp st(1), st
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x34]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c404]
        fnstsw ax
        test ah, 0x1
        jz L_452e98
        mov edx, dword ptr [edi + 0xcc]
        push ebp
        push ebp
        push 0x24c
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_452cfb
        push ebp
        jmp L_453193
    L_452cfb:
        mov eax, dword ptr [esi + 0x4]
        mov ecx, dword ptr [esi]
        or al, 0x1
        mov edx, ebx
        mov dword ptr [esi + 0x4], eax
        add ecx, 0x20
        mov eax, dword ptr [edx]
        push edi
        mov dword ptr [ecx], eax
        mov eax, dword ptr [edx + 0x4]
        mov dword ptr [ecx + 0x4], eax
        mov eax, 0xaaaaaaab
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esi + 0x38]
        mul ecx
        shr edx, 0x1
        sub ecx, edx
        mov dword ptr [esi + 0x40], ecx
        call dword ptr [base_value_4536a0]
        mov eax, dword ptr [esi + 0x20]
        add esp, 0x4
        fst dword ptr [esi + 0x28]
        fstp dword ptr [esi + 0x2c]
        cmp eax, ebp
        mov dword ptr [esi + 0x44], ebp
        mov dword ptr [esi + 0x48], ebp
        mov dword ptr [esi + 0x4c], 0x42820000
        mov dword ptr [esi + 0x50], ebp
        jz L_452d5d
        push eax
        call dword ptr [list_delete_safe]
        add esp, 0x4
        mov dword ptr [esi + 0x20], ebp
    L_452d5d:
        mov eax, dword ptr [esi + 0x60]
        cmp eax, ebp
        jz L_452d8d
        push 0xffb0ffb0
        push eax
        call dword ptr [set_packed_bytes_to_floats_9c_53f280]
        push edi
        call dword ptr [base_value_scaled_453750]
        fmul dword ptr ds:[0x55c5e4]
        mov eax, dword ptr [esi + 0x60]
        add esp, 0x8
        fstp dword ptr [esp]
        push eax
        call dword ptr [field70_set_reciprocal_53f2c0]
        add esp, 0x8
    L_452d8d:
        cmp dword ptr [esi + 0x5c], ebp
        jnz L_452dad
        mov ecx, dword ptr [esp + 0x64]
        push 0x1
        push 0x1
        push ebp
        push ecx
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [esi + 0x5c], eax
    L_452dad:
        mov edx, dword ptr [esi]
        mov ecx, dword ptr [edi + 0xcc]
        push ebp
        mov eax, dword ptr [edx + 0x10]
        push eax
        push 0x230
        push ecx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x64]
        add esp, 0x10
        cmp eax, ebp
        jnz L_452e4a
        mov edx, dword ptr [ebx]
        mov eax, dword ptr [ebx + 0x4]
        mov ecx, dword ptr [ebx + 0x8]
        mov dword ptr [esp + 0x1c], edx
        lea edx, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x20], eax
        push edx
        mov dword ptr [esp + 0x28], ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [grid_tri_height_544540]
        fld dword ptr [edi + 0x28]
        fsub dword ptr [esp + 0x2c]
        push edi
        fstp dword ptr [esp + 0x1c]
        call dword ptr [base_value_scaled_453750]
        fmul dword ptr ds:[0x55c308]
        fcomp dword ptr [esp + 0x1c]
        add esp, 0xc
        fnstsw ax
        test ah, 0x1
        jnz L_452e4a
        push 0x5b188c
        push edi
        call dword ptr [base_value_scaled_453750]
        mov eax, dword ptr [esi]
        mov ecx, dword ptr ds:[0x5d20fc]
        fstp dword ptr [esp]
        add eax, 0x20
        push eax
        push ecx
        call dword ptr [net_object_add_489930]
        mov dword ptr [esi + 0x64], eax
        mov edx, dword ptr ds:[0x5d20fc]
        push edx
        call dword ptr [tree_rebuild_4897a0]
        add esp, 0x14
    L_452e4a:
        cmp dword ptr [esi + 0x68], ebp
        jge L_452e65
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x2d3
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov dword ptr [esi + 0x68], eax
    L_452e65:
        mov ecx, dword ptr [esi + 0xc]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebp
        jz L_453357
        mov edx, dword ptr [eax + 0xcc]
        push ebp
        push 0x400000
        push 0x283
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_453357
    L_452e98:
        lea eax, dword ptr [esp + 0x34]
        push eax
        call dword ptr [vec3_normalize_53ca50]
        mov eax, dword ptr [esi]
        add esp, 0x4
        fstp st
        fld dword ptr [esp + 0x10]
        fmul dword ptr [eax + 0x90]
        lea ecx, dword ptr [esp + 0x28]
        push ecx
        fadd st, st
        fld st
        fmul dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x38]
        fld st
        fmul dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x40]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x38]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [eax + 0x20]
        mov eax, dword ptr [esi]
        fld dword ptr [esp + 0x3c]
        fadd dword ptr [eax + 0x24]
        fstp dword ptr [eax + 0x24]
        mov eax, dword ptr [esi]
        fld dword ptr [esp + 0x40]
        fadd dword ptr [eax + 0x28]
        fstp dword ptr [eax + 0x28]
        mov eax, dword ptr [esi]
        fld dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x34], 0x0
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [grid_tri_height_544540]
        mov esi, dword ptr [esi]
        add esp, 0x8
        fld dword ptr [esp + 0x30]
        fcomp dword ptr [esi + 0x28]
        fnstsw ax
        test ah, 0x41
        jnz L_453357
        fld dword ptr [esp + 0x30]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esi + 0x28]
        jmp L_453357
    L_452f44:
        mov eax, dword ptr [esi]
        add eax, 0x20
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_452f51:
        sub eax, 0x215
        jz L_452fa7
        dec eax
        jz L_453104
        sub eax, 0x3
        jnz L_453357
        mov edx, dword ptr [esi]
        mov dword ptr [esi + 0x4c], 0x427c0000
        fld dword ptr [edx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_453357
        mov eax, dword ptr [esi + 0x54]
        xor ebp, ebp
        cmp eax, ebp
        jz L_453357
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x54], ebp
        push ebp
        jmp L_453193
    L_452fa7:
        mov eax, dword ptr [esi + 0x60]
        xor ebp, ebp
        cmp eax, ebp
        jz L_452fbf
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push eax
        call dword ptr [copy3_to_28_53f260]
        add esp, 0x8
    L_452fbf:
        mov al, byte ptr [esi + 0x4]
        mov dword ptr [esi + 0x58], ebp
        test al, 0x1
        jz L_453357
        cmp dword ptr [esi + 0x54], ebp
        jnz L_453035
        mov edx, dword ptr [esi]
        push ebp
        add edx, 0x20
        push edx
        call dword ptr [dispatch_a13_4918e0]
        add esp, 0x8
        cmp eax, ebp
        mov dword ptr [esi + 0x54], eax
        jz L_45302c
        lea ecx, dword ptr [esp + 0x34]
        push ebp
        push ecx
        push eax
        mov dword ptr [esp + 0x40], 0x41980000
        mov dword ptr [esp + 0x44], 0x40800000
        call dword ptr [send_a16_a18_491990]
        mov edx, dword ptr [esi + 0x54]
        mov eax, 0xff000000
        add esp, 0xc
        mov dword ptr [edx + 0xc], eax
        mov ecx, dword ptr [esi + 0x54]
        mov dword ptr [ecx + 0x10], eax
        mov edx, dword ptr [esi + 0x54]
        mov dword ptr [edx + 0x14], 0xff0000ff
        mov eax, dword ptr [esi + 0x54]
        mov dword ptr [eax + 0x18], 0xffff0000
    L_45302c:
        cmp dword ptr [esi + 0x54], ebp
        jz L_453357
    L_453035:
        mov ecx, dword ptr [esi + 0x8]
        push ebp
        push ecx
        push 0x11a
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edi, eax
        add esp, 0x10
        cmp edi, ebp
        jz L_453357
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi]
        mov eax, dword ptr [eax + 0xa0]
        mov ecx, dword ptr [edx + 0x1c]
        fld dword ptr [edx + 0x84]
        lea ebx, dword ptr [ecx + ecx*4]
        push ecx
        shl ebx, 0x3
        sub ebx, ecx
        mov ecx, dword ptr [esi + 0x54]
        fdiv dword ptr [eax + ebx*4 + 0x44]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [dispatch_a15_491930]
        mov edx, dword ptr [esi]
        push edi
        add edx, 0x20
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x40], eax
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x44], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x48], edx
        call dword ptr [base_value_4536a0]
        fmul dword ptr ds:[0x55c5e0]
        mov ecx, dword ptr [esi + 0x54]
        lea eax, dword ptr [esp + 0x40]
        push eax
        push ecx
        fadd dword ptr [esp + 0x50]
        fstp dword ptr [esp + 0x50]
        call dword ptr [dispatch_a19_491960]
        add esp, 0x14
        jmp L_453357
    L_4530c9:
        mov eax, dword ptr [esi + 0x4]
        and eax, 0xff
        shr eax, 0x1
        and eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4530de:
        cmp eax, 0x426
        ja L_45326d
        jz L_453263
        sub eax, 0x23b
        jz L_453171
        sub eax, 0x10
        jz L_45310e
        sub eax, 0x4
        jnz L_453357
    L_453104:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_45310e:
        mov eax, dword ptr [esi + 0x4]
        xor ebp, ebp
        test al, 0x4
        jz L_45313d
        test al, 0x8
        jnz L_45313d
        mov eax, dword ptr [esi + 0x64]
        cmp eax, ebp
        jz L_453135
        mov edx, dword ptr ds:[0x5d20fc]
        push eax
        push edx
        call dword ptr [list_remove_item_clear_20_489900]
        add esp, 0x8
        mov dword ptr [esi + 0x64], ebp
    L_453135:
        mov eax, dword ptr [esi + 0x4]
        or al, 0x8
        mov dword ptr [esi + 0x4], eax
    L_45313d:
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [edi]
        add eax, 0x20
        mov dword ptr [eax], ecx
        mov edx, dword ptr [edi + 0x4]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [edi + 0x8]
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esi + 0x68]
        cmp eax, ebp
        jl L_453357
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push eax
        call dword ptr [sound_set_entry_vec3_4f55d0]
        add esp, 0x8
        jmp L_453357
    L_453171:
        xor ebp, ebp
        mov dword ptr [esi + 0x8], edi
        push ebp
        push edi
        push 0x11a
        mov dword ptr [esi + 0xc], ecx
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        push ebp
        jnz L_4531ae
    L_453193:
        mov eax, dword ptr [esi]
    L_453195:
        push eax
    L_453196:
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_453357
    L_4531ae:
        mov ecx, dword ptr [esi]
        push 0x1
        push 0xff606000
        add ecx, 0x20
        push 0x41200000
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [light_entry_add_53ed30]
        mov edx, dword ptr [esi]
        mov dword ptr [esi + 0x60], eax
        add edx, 0x20
        mov dword ptr [esp + 0x64], 0x0
        mov dword ptr [esp + 0x68], 0x0
        mov dword ptr [esp + 0x6c], 0x0
        mov eax, dword ptr [edx]
        add esp, 0x18
        mov dword ptr [esp + 0x40], eax
        lea eax, dword ptr [esp + 0x10]
        mov ecx, dword ptr [edx + 0x4]
        push 0x100ac8
        mov dword ptr [esp + 0x48], ecx
        push eax
        mov edx, dword ptr [edx + 0x8]
        push 0x3f800000
        mov dword ptr [esp + 0x54], edx
        mov edx, dword ptr [esi + 0x10]
        push 0x3f800000
        lea ecx, dword ptr [esp + 0x50]
        push 0x3f800000
        push ecx
        push edx
        mov dword ptr [esp + 0x74], 0x3f800000
        mov dword ptr [esp + 0x2c], 0xff80ff00
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        cmp eax, ebp
        mov dword ptr [esi + 0x20], eax
        jz L_453357
        mov ecx, dword ptr [esi]
        push ecx
        push 0x453390
        push eax
        call dword ptr [fields58_5c_set_538ee0]
        add esp, 0xc
        jmp L_453357
    L_453263:
        mov eax, dword ptr [esi + 0x4]
        or al, 0x2
        jmp L_453354
    L_45326d:
        sub eax, 0x427
        jz L_45334f
        dec eax
        jz L_45329a
        dec eax
        jnz L_453357
        mov esi, dword ptr [esi + 0x54]
        test esi, esi
        jz L_453357
        mov eax, dword ptr [esi + 0x40]
        or al, 0x1
        mov dword ptr [esi + 0x40], eax
        jmp L_453357
    L_45329a:
        mov edx, dword ptr [esi + 0x8]
        push edx
        call dword ptr [send_11a_49ad60]
        mov ebx, eax
        xor ebp, ebp
        add esp, 0x4
        cmp ebx, ebp
        jz L_45333f
        mov eax, dword ptr [esi + 0x4]
        test al, 0x4
        jnz L_453323
        or al, 0x4
        mov dword ptr [esi + 0x4], eax
        mov eax, dword ptr [esi + 0xc]
        push eax
        call dword ptr [send_11a_49ad60]
        mov esi, eax
        add esp, 0x4
        cmp esi, ebp
        jz L_453323
        mov ecx, dword ptr [esi + 0xcc]
        push ebp
        push 0x800000
        push 0x283
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebx + 0x1c]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x50]
        rep stosd
        push edx
        mov dword ptr [esp + 0x60], 0x1
        call dword ptr [id_value_453770]
        mov ecx, dword ptr [esi + 0xcc]
        mov dword ptr [esp + 0x68], eax
        lea eax, dword ptr [esp + 0x54]
        push ebp
        push eax
        push 0x235
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x24
    L_453323:
        push ebx
        call dword ptr [base_value_4536a0]
        fmul dword ptr ds:[0x55c5e0]
        add esp, 0x4
        call dword ptr [__ftol]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_45333f:
        fld dword ptr [esi + 0x2c]
        call dword ptr [__ftol]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_45334f:
        mov eax, dword ptr [esi + 0x4]
        and al, 0xfd
    L_453354:
        mov dword ptr [esi + 0x4], eax
    L_453357:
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
RE_HOOK(0x4526a0, entry_d9_message_4526a0, "83 ec 50 8b 44 24 54");

// Nachrichtenfunktion des Tabelleneintrags 0xb0 (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. message_on_2_release_notify_538140, send_122_49ab00, list_first, list_move_back_14_497300;
// Texte "Export/Pows/grenade.pow"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl
// übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x453ec0
__declspec(naked) int __cdecl entry_b0_message_453ec0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x78
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        push ebp
        xor ebp, ebp
        push esi
        cmp eax, ebp
        push edi
        jnz L_453f0f
        mov edx, dword ptr [esp + 0x94]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], edx
        mov edx, dword ptr [esp + 0xa4]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0xa8]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x9c]
        push eax
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x78
        ret
    L_453f0f:
        mov ebx, dword ptr [esp + 0x94]
        mov esi, dword ptr [eax + 0x8]
        cmp ebx, 0x215
        ja L_4544f3
        jz L_454476
        cmp ebx, 0x213
        ja L_4543d2
        jz L_454111
        mov eax, ebx
        dec eax
        jz L_453fc6
        dec eax
        jnz L_453f8b
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [esi]
        mov ebx, eax
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebp
        jz L_453f84
    L_453f62:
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
        jnz L_453f62
    L_453f84:
        mov ebx, dword ptr [esp + 0x94]
    L_453f8b:
        mov eax, dword ptr [esp + 0x98]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0xa8]
        mov edx, esp
        mov dword ptr [edx], ebx
        mov dword ptr [edx + 0x4], eax
        mov eax, dword ptr [esp + 0x98]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x9c]
        push edx
        push eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x78
        ret
    L_453fc6:
        mov ecx, dword ptr [esp + 0x98]
        mov eax, dword ptr [esp + 0x9c]
        mov dword ptr [esi], ecx
        mov dword ptr [esi + 0x8], ebp
        mov dword ptr [esi + 0xc], ebp
        mov dword ptr [esi + 0x10], ebp
        mov dword ptr [esi + 0x54], ebp
        mov dword ptr [esi + 0x5c], ebp
        mov dword ptr [esi + 0x50], ebp
        mov dword ptr [esi + 0x58], ebp
        mov dword ptr [esi + 0x44], ebp
        mov dword ptr [esi + 0x48], ebp
        mov dword ptr [esi + 0x4c], ebp
        fld dword ptr [eax + 0x8]
        fstp dword ptr [esi + 0x20]
        fld dword ptr [eax + 0xc]
        fstp dword ptr [esi + 0x24]
        fld dword ptr [eax + 0x10]
        fstp dword ptr [esi + 0x28]
        fld dword ptr [eax + 0x8]
        fstp dword ptr [esi + 0x14]
        fld dword ptr [eax + 0xc]
        fstp dword ptr [esi + 0x18]
        fld dword ptr [eax + 0x10]
        fstp dword ptr [esi + 0x1c]
        mov dword ptr [esi + 0x2c], ebp
        mov dword ptr [esi + 0x30], ebp
        mov dword ptr [esi + 0x34], ebp
        mov eax, dword ptr [ecx + 0xa4]
        lea ecx, dword ptr [esp + 0x34]
        push eax
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x561350
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x78]
        add esp, 0x10
        rep stosd
        mov eax, dword ptr [esp + 0x9c]
        push ebp
        mov dword ptr [esp + 0x78], 0x0
        mov dword ptr [esp + 0x7c], 0x0
        mov edx, dword ptr [eax + 0x8]
        mov ecx, dword ptr [eax + 0xc]
        mov dword ptr [esp + 0x6c], edx
        mov edx, dword ptr [eax + 0x10]
        mov dword ptr [esp + 0x74], edx
        lea eax, dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x74]
        fadd dword ptr ds:[0x55c3b4]
        mov dword ptr [esp + 0x70], ecx
        mov ecx, dword ptr [esp + 0x38]
        push eax
        push ebp
        push ebp
        push ecx
        fstp dword ptr [esp + 0x84]
        mov dword ptr [esp + 0x90], 0x0
        mov dword ptr [esp + 0x94], 0x0
        mov dword ptr [esp + 0x98], 0x3f800000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        cmp eax, ebp
        jz L_4540e9
        mov dword ptr [eax + 0x8], edi
        mov edx, dword ptr [esi]
        add edx, 0x30
        push eax
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_4540e9:
        mov eax, dword ptr [esp + 0x8c]
        push ebp
        push ebp
        push 0x216
        push eax
        call dword ptr [input_dispatch]
        mov dword ptr [esi + 0x4], eax
        mov esi, dword ptr [esi]
        add esp, 0x10
        or dword ptr [esi + 0x38], 0x20000
        jmp L_453f8b
    L_454111:
        cmp dword ptr [esi + 0x10], ebp
        jnz L_453f8b
        fld dword ptr [esi + 0x20]
        fsub dword ptr [esi + 0x44]
        lea edi, dword ptr [esi + 0x20]
        lea ecx, dword ptr [esi + 0x38]
        mov dword ptr [esp + 0x34], 0x3f800000
        mov edx, dword ptr [ecx]
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esi + 0x24]
        fsub dword ptr [esi + 0x48]
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x50], edx
        mov dword ptr [esp + 0x54], eax
        lea edx, dword ptr [esp + 0x34]
        mov ecx, dword ptr [ecx + 0x8]
        lea eax, dword ptr [esp + 0x5c]
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esi + 0x28]
        fsub dword ptr [esi + 0x4c]
        mov dword ptr [esp + 0x58], ecx
        push edx
        push eax
        lea ecx, dword ptr [esp + 0x58]
        push 0x3f800000
        push ecx
        fstp dword ptr [esp + 0x5c]
        push edi
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [ray_vs_bounds_54a280]
        add esp, 0x18
        mov ebx, eax
        lea edx, dword ptr [esp + 0x34]
        lea eax, dword ptr [esp + 0x5c]
        push edx
        push eax
        lea ecx, dword ptr [esp + 0x58]
        push 0x3f800000
        push ecx
        push edi
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [ray_sphere_tree_trace_549420]
        fld dword ptr [esp + 0x64]
        fmul dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x60]
        fmul dword ptr [esp + 0x60]
        mov ecx, eax
        add esp, 0x18
        faddp st(1), st
        fld dword ptr [esp + 0x44]
        fmul dword ptr [esp + 0x44]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c3b0]
        fnstsw ax
        test ah, 0x41
        jnz L_4541e6
        fld dword ptr [esi + 0x54]
        fcomp dword ptr [esi + 0x58]
        fnstsw ax
        test ah, 0x41
        jz L_4541e6
        cmp ebx, ebp
        jnz L_4541e6
        cmp ecx, ebp
        jz L_453f84
    L_4541e6:
        mov eax, dword ptr [esi + 0x4]
        mov dword ptr [esi + 0x10], 0x1
        push 0x180888
        push ebp
        mov edx, dword ptr [eax + 0xc]
        push 0x3f800000
        or edx, 0x40
        push 0x40000000
        mov dword ptr [eax + 0xc], edx
        mov ecx, dword ptr [edi + 0x8]
        mov edx, dword ptr [edi]
        mov eax, dword ptr [edi + 0x4]
        mov dword ptr [esp + 0x80], ecx
        mov dword ptr [esp + 0x78], edx
        fld dword ptr [esp + 0x80]
        fadd dword ptr ds:[0x55c3b4]
        lea edx, dword ptr [esp + 0x78]
        push 0x40000000
        push edx
        push 0x22
        mov dword ptr [esp + 0x90], 0x0
        mov dword ptr [esp + 0x94], 0x0
        fstp dword ptr [esp + 0x8c]
        mov dword ptr [esp + 0x98], 0x0
        mov dword ptr [esp + 0x88], eax
        mov dword ptr [esp + 0x9c], 0x3f800000
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        mov ecx, dword ptr [esi]
        add esp, 0x20
        xor edi, edi
        cmp dword ptr [ecx + 0xf4], ebp
        jbe L_453f84
    L_454296:
        mov eax, dword ptr [ecx + 0xf0]
        mov eax, dword ptr [eax + edi*4]
        cmp eax, ecx
        jz L_4543be
        fld dword ptr [eax + 0x20]
        fld dword ptr [eax + 0x28]
        fadd dword ptr ds:[0x55c358]
        mov edx, dword ptr [eax + 0x24]
        mov dword ptr [esp + 0x48], edx
        fstp dword ptr [esp + 0x4c]
        fcom dword ptr [ecx + 0x20]
        fnstsw ax
        test ah, 0x40
        jz L_454308
        fld dword ptr [ecx + 0x24]
        fcomp dword ptr [esp + 0x48]
        fnstsw ax
        test ah, 0x40
        jz L_454308
        fld dword ptr [ecx + 0x28]
        fcomp dword ptr [esp + 0x4c]
        fnstsw ax
        test ah, 0x40
        jz L_454308
        fstp st
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x3f800000
        jmp L_454373
    L_454308:
        fsub dword ptr [ecx + 0x20]
        push ecx
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x4c]
        fsub dword ptr [ecx + 0x24]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x50]
        fsub dword ptr [ecx + 0x28]
        fst dword ptr [esp + 0x44]
        fmul dword ptr [esp + 0x44]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x40]
        faddp st(1), st
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x3c]
        faddp st(1), st
        fstp dword ptr [esp]
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x30]
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [esp + 0x30]
        add esp, 0x4
        fld st
        fmul dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x38]
        fld st
        fmul dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x40]
        fstp dword ptr [esp + 0x40]
    L_454373:
        mov eax, dword ptr [esi + 0xc]
        push eax
        call dword ptr [send_11a_49ad60]
        mov ebx, eax
        mov eax, dword ptr [esi]
        lea edx, dword ptr [esp + 0x3c]
        push ebp
        mov ecx, dword ptr [eax + 0xf0]
        push edx
        mov ecx, dword ptr [ecx + edi*4]
        lea edx, dword ptr [ecx + 0x20]
        push edx
        mov edx, dword ptr [esp + 0x3c]
        push edx
        push ecx
        push eax
        call dword ptr [fn_4a5280]
        mov ecx, dword ptr [esi]
        push 0x1
        mov edx, dword ptr [ecx + 0xf0]
        mov ecx, dword ptr [ecx + 0x1c]
        mov edx, dword ptr [edx + edi*4]
        mov edx, dword ptr [edx + 0x1c]
        push edx
        push ecx
        push eax
        push ebx
        call dword ptr [send_235_42df10]
        add esp, 0x30
    L_4543be:
        mov ecx, dword ptr [esi]
        inc edi
        cmp edi, dword ptr [ecx + 0xf4]
        jc L_454296
        jmp L_453f84
    L_4543d2:
        cmp ebx, 0x214
        jnz L_453f8b
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x54]
        lea edi, dword ptr [esi + 0x20]
        mov edx, dword ptr [esi + 0x4]
        fst dword ptr [esi + 0x54]
        fld st
        fmul dword ptr [esi + 0x2c]
        fadd dword ptr [esi + 0x14]
        fst dword ptr [edi]
        fld st(1)
        fmul dword ptr [esi + 0x30]
        fadd dword ptr [esi + 0x18]
        fstp dword ptr [esi + 0x24]
        fld st(1)
        fmul dword ptr ds:[0x55c5dc]
        fsubr dword ptr [esi + 0x34]
        fmul st, st(2)
        fadd dword ptr [esi + 0x1c]
        fstp dword ptr [esi + 0x28]
        fstp dword ptr [edx + 0x18]
        mov eax, dword ptr [esi + 0x4]
        fstp st
        fld dword ptr [esi + 0x24]
        fstp dword ptr [eax + 0x1c]
        fld dword ptr [esi + 0x28]
        mov ecx, dword ptr [esi + 0x4]
        fstp dword ptr [ecx + 0x20]
        fld dword ptr [esi + 0x50]
        fadd dword ptr ds:[0x55c5fc]
        fst dword ptr [esp + 0x34]
        mov edx, dword ptr [esp + 0x34]
        fstp dword ptr [esi + 0x50]
        push edx
        call dword ptr [fpu_cos]
        mov eax, dword ptr [esi + 0x4]
        fstp dword ptr [eax + 0x24]
        mov ecx, dword ptr [esi + 0x4]
        mov dword ptr [ecx + 0x28], ebp
        mov edx, dword ptr [esi + 0x50]
        push edx
        call dword ptr [fpu_sin]
        mov eax, dword ptr [esi + 0x4]
        add esp, 0x8
        fstp dword ptr [eax + 0x2c]
        mov ecx, dword ptr [esi + 0x4]
        mov eax, edi
        mov dword ptr [ecx + 0x30], ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x78
        ret
    L_454476:
        cmp dword ptr [esi + 0x10], ebp
        jz L_453f8b
        mov edx, dword ptr [esi]
        push ebp
        push edx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        idiv ecx
        sub edx, ebp
        jz L_4544dd
        dec edx
        jz L_4544c7
        dec edx
        jnz L_453f8b
        add esi, 0x20
        push esi
        push 0x2be
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        jmp L_453f8b
    L_4544c7:
        add esi, 0x20
        push esi
        push 0x2bd
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        jmp L_453f8b
    L_4544dd:
        add esi, 0x20
        push esi
        push 0x2bc
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        jmp L_453f8b
    L_4544f3:
        lea eax, dword ptr [ebx - 0x216]
        cmp eax, 0x39
        ja L_453f8b
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_454ad4]
        cmp edx, 0
        je L_454511
        cmp edx, 1
        je L_45452a
        cmp edx, 2
        je L_454988
        cmp edx, 3
        je L_454ab5
        cmp edx, 4
        je L_453f8b
        int 3  // Sprungtabelle 0x454ac0 (5 Einträge), edx vorher geprüft
    L_454511:
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov eax, dword ptr [eax + 0x8]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x78
        ret
    L_45452a:
        mov eax, dword ptr [esp + 0x98]
        lea edi, dword ptr [esi + 0x44]
        mov edx, edi
        mov ebx, dword ptr [eax]
        add eax, 0x8
        mov ecx, dword ptr [ebx + 0x10]
        mov dword ptr [esi + 0x8], ecx
        mov ecx, dword ptr [eax]
        mov dword ptr [edx], ecx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0x98]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [esi + 0xc], edx
        mov eax, dword ptr [ebx + 0xc4]
        cmp eax, ebp
        jz L_454881
        mov ecx, dword ptr [eax + 0x34]
        mov edx, dword ptr [eax + 0x38]
        mov eax, dword ptr [esi + 0x14]
        mov dword ptr [esp + 0x14], ecx
        mov ecx, dword ptr [esi + 0x18]
        mov dword ptr [esp + 0x1c], edx
        mov edx, dword ptr [edi]
        mov dword ptr [esp + 0x2c], ecx
        mov ecx, dword ptr [esi]
        mov dword ptr [esp + 0x20], eax
        mov eax, dword ptr [esi + 0x48]
        mov dword ptr [esp + 0x18], edx
        mov edx, dword ptr [ecx + 0x90]
        mov dword ptr [esp + 0x24], eax
        mov dword ptr [esp + 0x34], edx
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3e8
        idiv ecx
        mov dword ptr [esp + 0x30], edx
        fild dword ptr [esp + 0x30]
        fsub dword ptr ds:[0x55c3c4]
        fmul dword ptr ds:[0x55c2f0]
        fadd dword ptr ds:[0x55c30c]
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x14]
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3e8
        idiv ecx
        push ecx
        mov dword ptr [esp + 0x34], edx
        fild dword ptr [esp + 0x34]
        fsub dword ptr ds:[0x55c3c4]
        fmul dword ptr ds:[0x55c2f0]
        fadd dword ptr ds:[0x55c30c]
        fmul dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x30]
        fsub dword ptr [esp + 0x28]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x24]
        fsub dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x30]
        fdiv dword ptr [esp + 0x28]
        fst dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x18]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        fst dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x1c]
        fsubp st(1), st
        fadd dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        call dword ptr [sqrt_guarded_53c9f0]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x24]
        fadd dword ptr ds:[0x55c30c]
        fld st(1)
        fadd st, st(3)
        fdiv st, st(1)
        fstp dword ptr [esp + 0x34]
        fxch st(1)
        fsub st, st(2)
        fdiv st, st(1)
        fstp dword ptr [esp + 0x38]
        fstp st
        fstp st
        fld dword ptr [esp + 0x28]
        fdiv dword ptr [esp + 0x30]
        fst dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x20]
        fsubr dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        fst dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x1c]
        fsubp st(1), st
        fadd dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        call dword ptr [sqrt_guarded_53c9f0]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x24]
        fadd dword ptr ds:[0x55c30c]
        fld st(2)
        fsub st, st(2)
        add esp, 0x4
        fdiv st, st(1)
        fstp dword ptr [esp + 0x28]
        fxch st(1)
        fchs
        fsub st, st(2)
        fdiv st, st(1)
        fstp dword ptr [esp + 0x20]
        fstp st
        fstp st
        fld dword ptr [esp + 0x14]
        fsub dword ptr [esp + 0x30]
        fdivr dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x14]
        fsub dword ptr [esp + 0x34]
        fdivr dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x1c]
        fsub dword ptr [esp + 0x28]
        fdivr dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x1c]
        fsub dword ptr [esp + 0x20]
        fdivr dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x2c]
        fcom dword ptr ds:[0x55c5f8]
        fnstsw ax
        test ah, 0x1
        jz L_454770
        fstp st
    L_454744:
        fld dword ptr [esp + 0x34]
    L_454748:
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c5f8]
        fnstsw ax
        test ah, 0x1
        jnz L_4547af
        fld dword ptr [esp + 0x2c]
        fcomp dword ptr ds:[0x55c5f8]
        fnstsw ax
        test ah, 0x1
        jz L_45479a
        fld dword ptr [esp + 0x28]
        jmp L_4547b3
    L_454770:
        fld dword ptr [esp + 0x18]
        fcomp dword ptr ds:[0x55c5f8]
        fnstsw ax
        test ah, 0x1
        jz L_454789
        fstp st
        fld dword ptr [esp + 0x30]
        jmp L_454748
    L_454789:
        fcomp dword ptr [esp + 0x18]
        fnstsw ax
        test ah, 0x1
        jz L_454744
        fld dword ptr [esp + 0x30]
        jmp L_454748
    L_45479a:
        fld dword ptr [esp + 0x10]
        fcomp dword ptr [esp + 0x2c]
        fnstsw ax
        test ah, 0x1
        jz L_4547af
        fld dword ptr [esp + 0x28]
        jmp L_4547b3
    L_4547af:
        fld dword ptr [esp + 0x20]
    L_4547b3:
        fld dword ptr [esp + 0x14]
        fsub st, st(2)
        push 0x180888
        push ebp
        push 0x3f800000
        push 0x3f800000
        fdivr dword ptr [esp + 0x34]
        push 0x3f800000
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [esp + 0x28]
        mov edx, dword ptr [esp + 0x2c]
        mov dword ptr [esi + 0x58], edx
        fadd dword ptr [edi]
        fstp dword ptr [edi]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [esp + 0x30]
        lea edi, dword ptr [esi + 0x20]
        mov ecx, edi
        fadd dword ptr [esi + 0x48]
        mov edx, dword ptr [ecx]
        fstp dword ptr [esi + 0x48]
        mov eax, dword ptr [ebx + 0xc4]
        lea ebx, dword ptr [esi + 0x2c]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [eax + 0x3c]
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x7c], edx
        mov dword ptr [esp + 0x88], 0x0
        mov dword ptr [esp + 0x8c], 0x0
        fadd dword ptr [esi + 0x4c]
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x90], 0x0
        mov dword ptr [esp + 0x80], eax
        mov dword ptr [esp + 0x84], ecx
        mov dword ptr [esp + 0x94], 0x3f800000
        lea edx, dword ptr [esp + 0x7c]
        fstp dword ptr [esi + 0x4c]
        fxch st(1)
        fstp dword ptr [ebx]
        fstp dword ptr [esi + 0x30]
        fld dword ptr [esi + 0x4c]
        fsub dword ptr [esi + 0x1c]
        fdiv dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c5f4]
        fsubp st(1), st
        fstp dword ptr [esi + 0x34]
        jmp L_45494f
    L_454881:
        fld dword ptr [esi + 0x14]
        fsub dword ptr [edi]
        fld dword ptr [esi + 0x18]
        fsub dword ptr [esi + 0x48]
        fld dword ptr [esi + 0x1c]
        fsub dword ptr [esi + 0x4c]
        fld st
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        push ecx
        faddp st(1), st
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fstp dword ptr [esp]
        fstp st
        fstp st
        fstp st
        call dword ptr [sqrt_guarded_53c9f0]
        mov eax, dword ptr [esi]
        lea ebx, dword ptr [esi + 0x2c]
        add esp, 0x4
        fdiv dword ptr [eax + 0x90]
        push 0x180888
        push ebp
        push 0x3f800000
        push 0x3f800000
        mov dword ptr [esp + 0x84], 0x0
        mov dword ptr [esp + 0x88], 0x0
        mov dword ptr [esp + 0x8c], 0x0
        mov dword ptr [esp + 0x90], 0x3f800000
        push 0x3f800000
        fst dword ptr [esi + 0x58]
        fld dword ptr [edi]
        fsub dword ptr [esi + 0x14]
        lea edi, dword ptr [esi + 0x20]
        mov ecx, edi
        fdiv st, st(1)
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x7c], edx
        lea edx, dword ptr [esp + 0x7c]
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x80], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x84], ecx
        fstp dword ptr [ebx]
        fld dword ptr [esi + 0x48]
        fsub dword ptr [esi + 0x18]
        fdiv st, st(1)
        fstp dword ptr [esi + 0x30]
        fld dword ptr [esi + 0x4c]
        fsub dword ptr [esi + 0x1c]
        fdiv st, st(1)
        fxch st(1)
        fmul dword ptr ds:[0x55c5f4]
        fsubp st(1), st
        fstp dword ptr [esi + 0x34]
    L_45494f:
        push edx
        push 0xc
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        add esi, 0x38
        push esi
        push ebx
        call dword ptr [vec3_normalize_to_53cac0]
        push edi
        push 0x2ba
        fstp st
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x10
        jmp L_453f84
    L_454988:
        mov eax, dword ptr [esp + 0x98]
        lea edi, dword ptr [esi + 0x44]
        mov dword ptr [esi + 0x8], ebp
        mov ecx, edi
        mov edx, dword ptr [eax]
        fld dword ptr [esi + 0x14]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x9c]
        fsub dword ptr [edi]
        fld dword ptr [esi + 0x18]
        fsub dword ptr [esi + 0x48]
        fld dword ptr [esi + 0x1c]
        fsub dword ptr [esi + 0x4c]
        fld st(2)
        fmul st, st(3)
        fld st(1)
        fmul st, st(2)
        push ecx
        mov dword ptr [esi + 0xc], ecx
        faddp st(1), st
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fstp dword ptr [esp]
        fstp st
        fstp st
        fstp st
        call dword ptr [sqrt_guarded_53c9f0]
        mov edx, dword ptr [esi]
        lea ebx, dword ptr [esi + 0x2c]
        add esp, 0x4
        fdiv dword ptr [edx + 0x90]
        push 0x180888
        push ebp
        push 0x3f800000
        push 0x3f800000
        push 0x3f800000
        mov dword ptr [esp + 0x88], 0x0
        mov dword ptr [esp + 0x8c], 0x0
        mov dword ptr [esp + 0x90], 0x0
        mov dword ptr [esp + 0x94], 0x3f800000
        fst dword ptr [esi + 0x58]
        fld dword ptr [edi]
        fsub dword ptr [esi + 0x14]
        lea edi, dword ptr [esi + 0x20]
        mov eax, edi
        fdiv st, st(1)
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x7c], ecx
        lea ecx, dword ptr [esp + 0x7c]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x84], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x88], eax
        fstp dword ptr [ebx]
        fld dword ptr [esi + 0x48]
        fsub dword ptr [esi + 0x18]
        fdiv st, st(1)
        fstp dword ptr [esi + 0x30]
        fld dword ptr [esi + 0x4c]
        fsub dword ptr [esi + 0x1c]
        fdiv st, st(1)
        fxch st(1)
        fmul dword ptr ds:[0x55c5f4]
        fsubp st(1), st
        fstp dword ptr [esi + 0x34]
        push 0xc
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esi, 0x38
        push esi
        push ebx
        call dword ptr [vec3_normalize_to_53cac0]
        push edi
        push 0x2ba
        fstp st
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
        jmp L_453f84
    L_454ab5:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x78
        ret
    }
}
RE_HOOK(0x453ec0, entry_b0_message_453ec0, "8b 4c 24 04 83 ec 78");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_45.cpp, flags_clear_all_458940).
// Ruft u. a. list_delete_safe, send_122_49ab00, list_first, list_move_back_14_497300; 1 Sprungtabelle als cmp/je-Kette.
// naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x454b10
__declspec(naked) int __cdecl fn_454b10() {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0x5c
        mov ecx, dword ptr [eax + 0x2c]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x70]
        push esi
        mov esi, dword ptr [ecx + 0x8]
        cmp ebp, 0x215
        push edi
        ja L_4551cf
        jz L_455058
        cmp ebp, 0x213
        ja L_455022
        jz L_454c30
        mov eax, ebp
        dec eax
        jz L_454bc0
        dec eax
        jnz L_454fed
        lea edi, dword ptr [esi + 0x270]
        mov ebx, 0xa
    L_454b60:
        mov eax, dword ptr [edi]
        test eax, eax
        jz L_454b75
        push eax
        call dword ptr [list_delete_safe]
        add esp, 0x4
        mov dword ptr [edi], 0x0
    L_454b75:
        add edi, 0x4
        dec ebx
        jnz L_454b60
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi]
        mov ebx, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_454bb6
    L_454b94:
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
        jnz L_454b94
    L_454bb6:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    L_454bc0:
        mov ecx, dword ptr [esp + 0x7c]
        mov ebx, 0xa
        mov dword ptr [esi], ecx
        mov edx, 0x1
        lea edi, dword ptr [esi + 0x270]
        mov ecx, ebx
        xor eax, eax
        mov dword ptr [esi + 0x25c], 0x3e428f5c
        mov dword ptr [esi + 0x260], edx
        rep stosd
        mov eax, dword ptr [esp + 0x80]
        xor ecx, ecx
        mov dword ptr [esi + 0x298], ecx
        mov dword ptr [esi + 0x29c], ecx
        mov eax, dword ptr [eax + 0x38]
        cmp eax, ecx
        mov dword ptr [esi + 0x2a0], eax
        jnz L_454c14
        mov dword ptr [esi + 0x2a0], edx
    L_454c14:
        cmp dword ptr [esi + 0x2a0], ebx
        jbe L_454c22
        mov dword ptr [esi + 0x2a0], ebx
    L_454c22:
        mov esi, dword ptr [esi]
        or dword ptr [esi + 0x38], 0x20000
        jmp L_454fed
    L_454c30:
        mov eax, dword ptr [esi + 0x298]
        test eax, eax
        jz L_454c6f
        mov eax, dword ptr [esi + 0x29c]
        test eax, eax
        jnz L_454fed
        mov ecx, dword ptr [esi]
        push 0x0
        push ecx
        push 0x114
        mov dword ptr [esi + 0x29c], 0x1
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_454fed
    L_454c6f:
        call dword ptr [frame_seconds_avg]
        fmul dword ptr [esi + 0x268]
        fadd dword ptr [esi + 0x264]
        fst dword ptr [esi + 0x264]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_454c9d
        mov dword ptr [esi + 0x264], 0x3f866666
    L_454c9d:
        mov edx, dword ptr [esi + 0x264]
        lea ebp, dword ptr [esi + 0x20]
        fld dword ptr ds:[0x55c30c]
        mov dword ptr [esp + 0x10], edx
        lea edi, dword ptr [esi + 0x144]
        fsub dword ptr [esp + 0x10]
        lea ebx, dword ptr [esi + 0x270]
        fld st
        fmul st, st(1)
        fst dword ptr [esp + 0x18]
        fmul st, st(1)
        fstp dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c340]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c340]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esi + 0x8]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esi + 0xc]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esi + 0x10]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esi + 0x14]
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esi + 0x18]
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esi + 0x1c]
        mov dword ptr [esp + 0x14], 0xa
        fstp dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [ebp]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0x24]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0x28]
        fstp dword ptr [esp + 0x28]
    L_454d51:
        cmp dword ptr [ebx], 0x0
        jz L_454ed9
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [edi - 0x78]
        mov eax, edi
        push edi
        fadd dword ptr [esp + 0x24]
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x30], ecx
        mov edx, dword ptr [eax + 0x4]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [edi - 0xf0]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x34], edx
        mov dword ptr [esp + 0x38], eax
        mov eax, dword ptr [ebx - 0x244]
        faddp st(1), st
        lea ecx, dword ptr [eax + eax*2]
        fmul dword ptr [esp + 0x14]
        fadd dword ptr [esp + ecx*4 + 0x3c]
        lea ecx, dword ptr [esp + 0x30]
        push ecx
        fstp dword ptr [edi]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [edi - 0x74]
        mov eax, dword ptr [ebx - 0x244]
        fadd dword ptr [esp + 0x2c]
        lea edx, dword ptr [eax + eax*2]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x20]
        fmul dword ptr [edi - 0xec]
        faddp st(1), st
        fmul dword ptr [esp + 0x18]
        fadd dword ptr [esp + edx*4 + 0x44]
        fstp dword ptr [edi + 0x4]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [edi - 0x70]
        mov eax, dword ptr [ebx - 0x244]
        fadd dword ptr [esp + 0x30]
        lea eax, dword ptr [eax + eax*2]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x20]
        fmul dword ptr [edi - 0xe8]
        faddp st(1), st
        fmul dword ptr [esp + 0x18]
        fadd dword ptr [esp + eax*4 + 0x48]
        fstp dword ptr [edi + 0x8]
        call dword ptr [ray_blocked_to_point_4559b0]
        add esp, 0x8
        test eax, eax
        jz L_454ed9
        mov edx, dword ptr [esi + 0x4]
        push edx
        call dword ptr [send_11a_49ad60]
        mov dword ptr [esp + 0x54], eax
        mov eax, edi
        add esp, 0x4
        mov dword ptr [esp + 0x54], 0x1
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x64], esi
        mov dword ptr [esp + 0x58], ecx
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [eax + 0x4]
        push 0x0
        mov dword ptr [esp + 0x60], edx
        push 0x400000
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x68], eax
        mov edx, dword ptr [ecx + 0x88]
        push edx
        push ebp
        push 0x0
        call dword ptr [global_5b7ff4_get]
        push eax
        lea eax, dword ptr [esp + 0x68]
        push eax
        push 0x455860
        call dword ptr [grid_visit_cells_4a6e40]
        mov ecx, dword ptr [ebx]
        push ecx
        call dword ptr [list_delete_safe]
        mov dword ptr [ebx], 0x0
        mov edx, dword ptr [esi + 0x2a0]
        push 0x0
        dec edx
        push edi
        push esi
        mov dword ptr [esi + 0x2a0], edx
        call dword ptr [event_effect_1c13_455a70]
        mov eax, dword ptr [esi + 0x2a0]
        add esp, 0x30
        test eax, eax
        jnz L_454ea7
        mov dword ptr [esi + 0x298], 0x1
    L_454ea7:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        idiv ecx
        sub edx, 0x0
        jz L_454ecb
        dec edx
        push edi
        jz L_454ec4
        push 0x2e6
        jmp L_454ed1
    L_454ec4:
        push 0x2e5
        jmp L_454ed1
    L_454ecb:
        push edi
        push 0x2e4
    L_454ed1:
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_454ed9:
        mov eax, dword ptr [esp + 0x14]
        add ebx, 0x4
        add edi, 0xc
        dec eax
        mov dword ptr [esp + 0x14], eax
        jnz L_454d51
        fld dword ptr [esi + 0x264]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_454fe9
        mov eax, dword ptr [esi + 0x2a0]
        test eax, eax
        jz L_454fe9
        mov edx, dword ptr [esi + 0x4]
        push edx
        call dword ptr [send_11a_49ad60]
        mov dword ptr [esp + 0x54], eax
        mov eax, ebp
        add esp, 0x4
        mov dword ptr [esp + 0x64], esi
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x58], ecx
        mov ecx, dword ptr [esi + 0x2a0]
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x54], ecx
        mov dword ptr [esp + 0x5c], edx
        mov edx, dword ptr [esi]
        mov eax, dword ptr [eax + 0x8]
        push 0x0
        mov dword ptr [esp + 0x64], eax
        mov eax, dword ptr [edx + 0x88]
        push 0x400000
        push eax
        push ebp
        push 0x0
        call dword ptr [global_5b7ff4_get]
        lea ecx, dword ptr [esp + 0x64]
        push eax
        push ecx
        push 0x455860
        call dword ptr [grid_visit_cells_4a6e40]
        add esp, 0x20
        mov dword ptr [esi + 0x298], 0x1
        lea ebx, dword ptr [esi + 0x144]
        lea edi, dword ptr [esi + 0x270]
        mov dword ptr [esp + 0x1c], 0xa
    L_454f90:
        mov eax, dword ptr [edi]
        test eax, eax
        jz L_454fae
        push eax
        call dword ptr [list_delete_safe]
        push 0x0
        push ebx
        push esi
        mov dword ptr [edi], 0x0
        call dword ptr [event_effect_1c13_455a70]
        add esp, 0x10
    L_454fae:
        mov eax, dword ptr [esp + 0x1c]
        add edi, 0x4
        add ebx, 0xc
        dec eax
        mov dword ptr [esp + 0x1c], eax
        jnz L_454f90
        push ebp
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_454fd1
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_454fd1:
        add eax, 0x2e5
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov dword ptr [esi + 0x2a0], 0x0
    L_454fe9:
        mov ebp, dword ptr [esp + 0x78]
    L_454fed:
        mov ecx, dword ptr [esp + 0x7c]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x8c]
        mov eax, esp
        mov dword ptr [eax], ebp
        mov dword ptr [eax + 0x4], ecx
        mov ecx, dword ptr [esp + 0x7c]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x80]
        push eax
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    L_455022:
        cmp ebp, 0x214
        jnz L_454fed
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0xc8]
        test eax, eax
        jz L_455045
        push 0x0
        push 0x0
        push 0x1b
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_455045:
        mov eax, dword ptr [esi]
        mov eax, dword ptr [eax + 0xc4]
        add eax, 0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    L_455058:
        cmp dword ptr [esi + 0x260], 0x1
        jnz L_455091
        mov dword ptr [esi + 0x260], 0x0
        lea eax, dword ptr [esi + 0x1bc]
        mov ecx, 0xa
    L_455076:
        lea edx, dword ptr [eax - 0x78]
        mov edi, eax
        add eax, 0xc
        dec ecx
        mov ebx, dword ptr [edx]
        mov dword ptr [edi], ebx
        mov ebx, dword ptr [edx + 0x4]
        mov dword ptr [edi + 0x4], ebx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [edi + 0x8], edx
        jnz L_455076
    L_455091:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x25c]
        fcom dword ptr ds:[0x55c32c]
        fst dword ptr [esi + 0x25c]
        fnstsw ax
        test ah, 0x1
        jnz L_45512c
        fsub dword ptr ds:[0x55c32c]
        lea edi, dword ptr [esi + 0x234]
        add esi, 0x1c0
        mov ebx, 0xa
        fstp dword ptr [esi + 0x9c]
    L_4550cc:
        mov ecx, dword ptr [edi]
        test ecx, ecx
        jz L_455108
        mov eax, dword ptr [edi + 0x3c]
        test eax, eax
        jz L_455108
        fld dword ptr [esi - 0x7c]
        fsub dword ptr [esi - 0x4]
        lea eax, dword ptr [esi - 0x7c]
        lea edx, dword ptr [esp + 0x2c]
        push edx
        push eax
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esi - 0x78]
        fsub dword ptr [esi]
        push ecx
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esi - 0x74]
        fsub dword ptr [esi + 0x4]
        fstp dword ptr [esp + 0x40]
        call dword ptr [node_add_pos_pair_4a46f0]
        add esp, 0xc
    L_455108:
        lea eax, dword ptr [esi - 0x7c]
        lea ecx, dword ptr [esi - 0x4]
        add edi, 0x4
        add esi, 0xc
        mov edx, dword ptr [eax]
        dec ebx
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        jnz L_4550cc
        jmp L_454fed
    L_45512c:
        lea ecx, dword ptr [esi + 0x234]
        lea eax, dword ptr [esi + 0x1c0]
        fstp st
        mov esi, 0xa
    L_45513f:
        mov edx, dword ptr [ecx]
        test edx, edx
        jz L_4551a7
        mov edi, dword ptr [ecx + 0x3c]
        test edi, edi
        jz L_4551a7
        fld dword ptr [eax - 0x7c]
        fsub dword ptr [eax - 0x4]
        mov edx, dword ptr [edx + 0x20]
        mov edi, dword ptr [eax - 0x7c]
        add edx, 0x8
        fstp dword ptr [esp + 0x20]
        fld dword ptr [eax - 0x78]
        fsub dword ptr [eax]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [eax - 0x74]
        fsub dword ptr [eax + 0x4]
        mov dword ptr [edx], edi
        mov edi, dword ptr [eax - 0x78]
        mov dword ptr [edx + 0x4], edi
        mov edi, dword ptr [eax - 0x74]
        mov dword ptr [edx + 0x8], edi
        mov edx, dword ptr [ecx]
        mov edi, dword ptr [esp + 0x20]
        mov edx, dword ptr [edx + 0x20]
        fstp dword ptr [esp + 0x28]
        add edx, 0x14
        mov dword ptr [edx], edi
        mov edi, dword ptr [esp + 0x24]
        mov dword ptr [edx + 0x4], edi
        mov edi, dword ptr [esp + 0x28]
        mov dword ptr [edx + 0x8], edi
        mov edx, dword ptr [ecx]
        mov edi, dword ptr [edx + 0x20]
        mov edx, dword ptr [edx + 0x3c]
        mov dword ptr [edi + 0x20], edx
    L_4551a7:
        lea edx, dword ptr [eax - 0x7c]
        lea edi, dword ptr [eax - 0x4]
        add ecx, 0x4
        add eax, 0xc
        mov ebx, dword ptr [edx]
        dec esi
        mov dword ptr [edi], ebx
        mov ebx, dword ptr [edx + 0x4]
        mov dword ptr [edi + 0x4], ebx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [edi + 0x8], edx
        jnz L_45513f
        jmp L_454fed
    L_4551cf:
        lea eax, dword ptr [ebp - 0x216]
        cmp eax, 0x39
        ja L_454fed
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_455414]
        cmp ecx, 0
        je L_4551ed
        cmp ecx, 1
        je L_45520e
        cmp ecx, 2
        je L_4553ea
        cmp ecx, 3
        je L_455218
        cmp ecx, 4
        je L_454fed
        int 3  // Sprungtabelle 0x455400 (5 Einträge), ecx vorher geprüft
    L_4551ed:
        mov edx, dword ptr [esi]
        xor edi, edi
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_455204
        mov edi, dword ptr [eax + 0x8]
    L_455204:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    L_45520e:
        mov edi, dword ptr [esp + 0x7c]
        xor ebx, ebx
        cmp edi, ebx
        jnz L_455222
    L_455218:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    L_455222:
        mov eax, dword ptr [edi]
        lea ecx, dword ptr [esi + 0x8]
        mov dword ptr [esi + 0x4], eax
        lea eax, dword ptr [edi + 0x14]
        push esi
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        lea edx, dword ptr [esi + 0x14]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        lea ecx, dword ptr [edi + 0x44]
        mov eax, dword ptr [edi + 0x44]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        lea eax, dword ptr [esi + 0x20]
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        lea edx, dword ptr [edi + 0x8]
        mov ecx, dword ptr [edi + 0x8]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esi + 0x264], ebx
        mov dword ptr [eax + 0x8], edx
        call dword ptr [dist_inv_set_455ae0]
        mov eax, dword ptr [esi + 0x2a0]
        add esp, 0x4
        test eax, eax
        jbe L_455390
        lea ebp, dword ptr [esi + 0x144]
        lea edi, dword ptr [esi + 0x2c]
    L_455291:
        mov eax, dword ptr [esp + 0x7c]
        mov dword ptr [edi], 0x0
        mov ecx, dword ptr [eax + 0x4]
        test ecx, ecx
        jz L_4552b4
        mov ecx, dword ptr [esi + 0x2a0]
        shr ecx, 0x1
        cmp ebx, ecx
        jbe L_4552b4
        mov dword ptr [edi], 0x1
    L_4552b4:
        mov eax, dword ptr [edi]
        mov ecx, ebp
        push ebx
        push esi
        lea edx, dword ptr [eax + eax*2]
        lea eax, dword ptr [esi + edx*4 + 0x8]
        mov edx, dword ptr [esi + edx*4 + 0x8]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        call dword ptr [spawn_effect_1313_4554e0]
        mov eax, dword ptr [edi]
        mov dword ptr [esp + 0x64], 0x0
        mov dword ptr [esp + 0x68], 0x0
        mov dword ptr [esp + 0x6c], 0x0
        lea ecx, dword ptr [eax + eax*2]
        add esp, 0x8
        lea edx, dword ptr [esi + ecx*4 + 0x8]
        push 0x100ac8
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x54], eax
        lea eax, dword ptr [esp + 0x20]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x5c], ecx
        push 0x3f800000
        mov edx, dword ptr [edx + 0x8]
        push 0x3e4ccccd
        lea ecx, dword ptr [esp + 0x60]
        push 0x3e4ccccd
        push ecx
        push 0x12
        mov dword ptr [esp + 0x74], edx
        mov dword ptr [esp + 0x84], 0x3f800000
        mov dword ptr [esp + 0x38], 0xffffffff
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        mov dword ptr [edi + 0x244], eax
        test eax, eax
        jz L_455373
        push ebp
        push 0x4554b0
        push eax
        call dword ptr [fields58_5c_set_538ee0]
        add esp, 0xc
    L_455373:
        mov eax, dword ptr [esi + 0x2a0]
        inc ebx
        add edi, 0x4
        add ebp, 0xc
        cmp ebx, eax
        jc L_455291
        mov edi, dword ptr [esp + 0x7c]
        mov ebp, dword ptr [esp + 0x78]
    L_455390:
        mov edx, dword ptr [esi]
        add edx, 0xe0
        push edx
        call dword ptr [list_first]
        mov ebx, eax
        add esp, 0x4
        test ebx, ebx
        jnz L_4553c5
        push eax
        push eax
        mov eax, dword ptr [esi]
        push 0x244
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        mov ebx, eax
        add esp, 0x10
        test ebx, ebx
        jz L_4553d4
    L_4553c5:
        push ebx
        call dword ptr [list_remove]
        push ebx
        call dword ptr [send_114_49ae00]
        add esp, 0x8
    L_4553d4:
        add edi, 0x14
        push edi
        push 0x2e3
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        jmp L_454fed
    L_4553ea:
        mov edx, dword ptr [esi]
        push edx
        call dword ptr [entry_consume_dispatch_113_42e050]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    }
}
RE_HOOK(0x454b10, fn_454b10, "8b 44 24 04 83 ec 5c");

// Nachrichtenfunktion des Tabelleneintrags 0xdd (eingetragen in text_49.cpp, k_entries_499db0_b), nur als Direktwert
// erreichbar. Ruft u. a. frame_seconds_avg, timer_delete, send_122_49ab00, list_first; Texte "Export/Pows/grenade.pow",
// "sprites/effects/airexplode.p". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die
// Exe verglichen).
// FUNCTION: STTA 0x455b60
__declspec(naked) int __cdecl entry_dd_message_455b60(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x44
        push ebx
        mov ebx, dword ptr [esp + 0x4c]
        push esi
        push edi
        mov eax, dword ptr [ebx + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        call dword ptr [frame_seconds_avg]
        mov edi, dword ptr [esp + 0x5c]
        fstp dword ptr [esp + 0xc]
        cmp edi, 0x214
        ja L_456103
        jz L_45608e
        cmp edi, 0x6
        ja L_455e66
        jz L_455e53
        mov eax, edi
        dec eax
        jz L_455c09
        dec eax
        jnz L_45619d
        mov eax, dword ptr [esi + 0x54]
        test eax, eax
        jz L_455bc1
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x54], 0x0
    L_455bc1:
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [esi]
        mov ebx, eax
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_45619d
    L_455bde:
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
        test eax, eax
        jnz L_455bde
        mov edi, dword ptr [esp + 0x5c]
        jmp L_45619d
    L_455c09:
        mov ecx, dword ptr [esp + 0x64]
        mov eax, dword ptr [esp + 0x60]
        mov dword ptr [esi], eax
        add eax, 0x20
        lea ebx, dword ptr [ecx + 0x8]
        mov edx, ebx
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esi]
        mov dword ptr [esi + 0x50], 0x0
        mov dword ptr [esi + 0x10], 0x0
        mov dword ptr [esi + 0x14], 0x0
        mov dword ptr [esi + 0x54], 0x0
        mov ecx, dword ptr [eax + 0xa4]
        lea edx, dword ptr [esp + 0xc]
        push ecx
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x561350
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov edx, dword ptr [ebx + 0x8]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x40]
        rep stosd
        mov eax, dword ptr [ebx]
        mov ecx, dword ptr [ebx + 0x4]
        add esp, 0x10
        mov dword ptr [esp + 0x38], edx
        fld dword ptr [esp + 0x38]
        fadd dword ptr ds:[0x55c3b4]
        mov dword ptr [esp + 0x30], eax
        lea eax, dword ptr [esp + 0x30]
        push 0x0
        mov dword ptr [esp + 0x38], ecx
        mov ecx, dword ptr [esp + 0x10]
        push eax
        fstp dword ptr [esp + 0x40]
        push 0x0
        push 0x0
        push ecx
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x60], 0x3f800000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        test eax, eax
        jz L_455d18
        mov dword ptr [eax + 0x8], edi
        mov edx, dword ptr [esi]
        add edx, 0x30
        push eax
        push edx
        call dword ptr [list_push_back]
        mov eax, dword ptr [esp + 0x5c]
        push 0x0
        push 0x0
        push 0x216
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x18
        mov dword ptr [esi + 0x4], eax
        jmp L_455d1f
    L_455d18:
        mov dword ptr [esi + 0x4], 0x0
    L_455d1f:
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        mov ebx, 0x1
        lea edx, dword ptr [esp + 0xc]
        push ebx
        mov edi, dword ptr [ecx + 0x8]
        push edx
        push 0x5651b0
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        lea eax, dword ptr [esp + 0x28]
        push 0x41800000
        lea ecx, dword ptr [esp + 0x24]
        push eax
        lea edx, dword ptr [esp + 0x38]
        push ecx
        mov ecx, dword ptr [esp + 0x28]
        lea eax, dword ptr [esp + 0x44]
        push edx
        push eax
        push 0x667
        push ecx
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x4c], 0x3f800000
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x3c], 0x3e800000
        mov dword ptr [esp + 0x40], 0x3e800000
        mov dword ptr [esp + 0x44], 0x3e800000
        mov dword ptr [esp + 0x48], 0x3e800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x48], eax
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0xc]
        push ebx
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x5651d0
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
        push 0x41000000
        lea ecx, dword ptr [esp + 0x24]
        push eax
        lea edx, dword ptr [esp + 0x38]
        push ecx
        mov ecx, dword ptr [esp + 0x28]
        lea eax, dword ptr [esp + 0x44]
        push edx
        push eax
        push 0x666
        push ecx
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x4c], 0x3e800000
        mov dword ptr [esp + 0x50], 0x3e800000
        call dword ptr [list_869d20_add_entry_539020]
        mov dword ptr [esi + 0x4c], eax
        mov esi, dword ptr [esi]
        mov edi, dword ptr [esp + 0x88]
        add esp, 0x2c
        or dword ptr [esi + 0x38], 0x20000
        jmp L_45619d
    L_455e53:
        mov dword ptr [esi + 0x10], 0x1
        mov dword ptr [esi + 0x54], 0x0
        jmp L_45619d
    L_455e66:
        cmp edi, 0x10
        jz L_45619d
        cmp edi, 0x213
        jnz L_45619d
        mov eax, dword ptr [esi + 0x44]
        mov ebx, 0x1
        cmp eax, ebx
        jnz L_456062
        mov edx, dword ptr [esi]
        push ecx
        fld dword ptr [edx + 0x88]
        fmul dword ptr ds:[0x55c308]
        fld st
        fmul st, st(1)
        fstp dword ptr [esp]
        push esi
        fstp st
        call dword ptr [nearby_objects_notify_456290]
        add esp, 0x8
        cmp eax, ebx
        jz L_455f58
        cmp dword ptr [esi + 0x10], ebx
        jz L_455f58
        fld dword ptr [esp + 0xc]
        fadd dword ptr [esi + 0x50]
        fst dword ptr [esi + 0x50]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 0x41
        jnz L_45619d
        mov eax, dword ptr [esi]
        mov dword ptr [esi + 0x50], 0x0
        add eax, 0x20
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x0
        mov ecx, dword ptr [eax]
        push 0x180a88
        mov dword ptr [esp + 0x34], ecx
        push 0x0
        mov edx, dword ptr [eax + 0x4]
        push 0x3f800000
        mov dword ptr [esp + 0x40], edx
        mov edx, dword ptr [esi + 0x4c]
        mov eax, dword ptr [eax + 0x8]
        push 0x3e800000
        mov dword ptr [esp + 0x48], eax
        lea ecx, dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x48]
        fadd dword ptr ds:[0x55c418]
        push 0x3e800000
        push ecx
        push edx
        mov dword ptr [esp + 0x64], 0x3f800000
        fstp dword ptr [esp + 0x54]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        jmp L_45619d
    L_455f58:
        test eax, eax
        jnz L_455f80
        mov eax, dword ptr [esi + 0x10]
        test eax, eax
        jz L_455f80
        mov eax, dword ptr [esi]
        push ecx
        fld dword ptr [eax + 0x88]
        fadd st, st
        fld st
        fmul st, st(1)
        fstp dword ptr [esp]
        push esi
        fstp st
        call dword ptr [nearby_objects_notify_456290]
        add esp, 0x8
    L_455f80:
        mov ecx, dword ptr [esi]
        push 0x0
        push ecx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        mov edx, dword ptr [esi]
        add esp, 0x10
        add edx, 0x20
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x0
        mov eax, dword ptr [edx]
        push 0x180a88
        mov dword ptr [esp + 0x34], eax
        push 0x0
        mov ecx, dword ptr [edx + 0x4]
        push 0x3f800000
        mov dword ptr [esp + 0x40], ecx
        mov ecx, dword ptr [esi + 0x48]
        mov edx, dword ptr [edx + 0x8]
        push 0x40800000
        lea eax, dword ptr [esp + 0x40]
        push 0x40800000
        push eax
        push ecx
        mov dword ptr [esp + 0x54], edx
        mov dword ptr [esp + 0x64], 0x3f800000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        idiv ecx
        sub edx, 0x0
        jz L_45604a
        dec edx
        jz L_456032
        dec edx
        jnz L_45619d
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x2b8
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        jmp L_45619d
    L_456032:
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x2b7
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        jmp L_45619d
    L_45604a:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x2b6
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        jmp L_45619d
    L_456062:
        fld dword ptr [esi + 0x18]
        fcomp dword ptr [esi + 0x1c]
        fnstsw ax
        test ah, 0x41
        jnz L_45619d
        mov edx, dword ptr [esi]
        mov dword ptr [esi + 0x44], ebx
        add edx, 0x20
        push edx
        push 0x2c2
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        jmp L_45619d
    L_45608e:
        mov eax, dword ptr [esi + 0x44]
        test eax, eax
        jnz L_4560f9
        fld dword ptr [esp + 0xc]
        fadd dword ptr [esi + 0x18]
        mov eax, dword ptr [esi + 0x4]
        fst dword ptr [esi + 0x18]
        fld st
        fmul dword ptr [esi + 0x2c]
        fadd dword ptr [esi + 0x20]
        fst dword ptr [esi + 0x38]
        fld st(1)
        fmul dword ptr [esi + 0x30]
        fadd dword ptr [esi + 0x24]
        fstp dword ptr [esi + 0x3c]
        fld st(1)
        fmul dword ptr ds:[0x55c608]
        fsubr dword ptr [esi + 0x34]
        fmul st, st(2)
        fadd dword ptr [esi + 0x28]
        fstp dword ptr [esi + 0x40]
        fstp dword ptr [eax + 0x18]
        mov ecx, dword ptr [esi + 0x4]
        fstp st
        fld dword ptr [esi + 0x3c]
        fstp dword ptr [ecx + 0x1c]
        fld dword ptr [esi + 0x40]
        mov edx, dword ptr [esi + 0x4]
        fstp dword ptr [edx + 0x20]
        mov eax, dword ptr [esi + 0x4]
        mov ecx, dword ptr [esi + 0x38]
        add eax, 0x18
        mov dword ptr [eax], ecx
        mov edx, dword ptr [esi + 0x3c]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [esi + 0x40]
        mov dword ptr [eax + 0x8], ecx
    L_4560f9:
        lea eax, dword ptr [esi + 0x38]
        pop edi
        pop esi
        pop ebx
        add esp, 0x44
        ret
    L_456103:
        cmp edi, 0x427
        ja L_456195
        jz L_456159
        cmp edi, 0x216
        jz L_456141
        cmp edi, 0x426
        jnz L_45619d
        mov edx, dword ptr [esp + 0x60]
        push edx
        push esi
        call dword ptr [launch_init_4561e0]
        mov eax, dword ptr [esp + 0x6c]
        push eax
        mov dword ptr [esi + 0x8], eax
        call dword ptr [send_11a_49ad60]
        add esp, 0xc
        mov dword ptr [esi + 0xc], eax
        jmp L_45619d
    L_456141:
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov eax, dword ptr [eax + 0x8]
        add esp, 0x4
        pop edi
        pop esi
        pop ebx
        add esp, 0x44
        ret
    L_456159:
        mov ecx, dword ptr [esp + 0x60]
        mov eax, dword ptr [esi + 0x8]
        cmp ecx, eax
        jnz L_45619d
        mov eax, dword ptr [esi + 0x14]
        test eax, eax
        jnz L_45619d
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3e8
        push 0x0
        idiv ecx
        push 0x0
        add edx, 0x64
        push edx
        push ebx
        call dword ptr [timer_ms_add_e0_537530]
        add esp, 0x10
        mov dword ptr [esi + 0x54], eax
        mov dword ptr [esi + 0x14], 0x1
        jmp L_45619d
    L_456195:
        cmp edi, 0x428
        jz L_4561cb
    L_45619d:
        mov eax, dword ptr [esp + 0x60]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x70]
        mov edx, esp
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], eax
        mov eax, dword ptr [esp + 0x60]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x64]
        push edx
        push eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebx
        add esp, 0x44
        ret
    L_4561cb:
        mov eax, dword ptr [esi + 0x8]
        pop edi
        pop esi
        pop ebx
        add esp, 0x44
        ret
    }
}
RE_HOOK(0x455b60, entry_dd_message_455b60, "83 ec 44 53 8b 5c 24 4c");

// Nachrichtenfunktion des Tabelleneintrags 0xad (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. message_on_2_release_notify_538140, timer_delete, node_release_492030, timer_ms_add_e0_537530;
// Texte "sprites/effects/bugplasma.pp"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl
// übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x456710
__declspec(naked) int __cdecl entry_ad_message_456710(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x2c
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        xor ebx, ebx
        push ebp
        push esi
        mov esi, dword ptr [eax + 0x8]
        cmp eax, ebx
        push edi
        jnz L_456756
        mov edx, dword ptr [esp + 0x48]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], edx
        mov edx, dword ptr [esp + 0x58]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0x5c]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x50]
        push eax
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_456756:
        mov ebp, dword ptr [esp + 0x48]
        mov edi, dword ptr [esp + 0x4c]
        cmp ebp, 0x216
        ja L_456a70
        cmp ebp, 0x216
        jz L_456a8e
        cmp ebp, 0x6
        ja L_456935
        jz L_45692c
        mov eax, ebp
        dec eax
        jz L_4567bd
        dec eax
        jnz L_456901
        mov eax, dword ptr [esi + 0x34]
        cmp eax, ebx
        jz L_4567a1
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
    L_4567a1:
        mov eax, dword ptr [esi + 0x10]
        cmp eax, ebx
        jz L_456901
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x10], ebx
        jmp L_456901
    L_4567bd:
        mov ecx, dword ptr [esp + 0x50]
        mov dword ptr [esi], edi
        lea edx, dword ptr [edi + 0x20]
        push 0x1
        lea eax, dword ptr [ecx + 0x8]
        push ebx
        mov ecx, eax
        push 0x186a0
        mov ebp, dword ptr [ecx]
        mov dword ptr [edx], ebp
        mov ebp, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], ebp
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esi]
        mov dword ptr [esi + 0x14], ebx
        mov dword ptr [esi + 0x10], ebx
        mov dword ptr [esi + 0x38], ebx
        mov ecx, dword ptr [eax]
        add edx, 0x20
        mov dword ptr [edx], ecx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0x5c]
        mov eax, dword ptr [eax + 0x8]
        add ecx, 0x2c
        mov dword ptr [edx + 0x8], eax
        lea edx, dword ptr [esi + 0x1c]
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x4c]
        push edx
        call dword ptr [timer_ms_add_e0_537530]
        add esp, 0x10
        mov dword ptr [esi + 0x34], eax
        call dword ptr [renderer_table]
        mov ebp, eax
        lea eax, dword ptr [esi + 0x8]
        push 0x1
        push eax
        push 0x565210
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov ecx, dword ptr [esi]
        mov dword ptr [esp + 0x3c], 0x3fb33333
        add ecx, 0x20
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x0
        add esp, 0x10
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x20], edx
        lea edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [ecx + 0x4]
        push 0x180a88
        mov dword ptr [esp + 0x28], eax
        mov al, 0xff
        mov ecx, dword ptr [ecx + 0x8]
        push edx
        mov dword ptr [esp + 0x30], ecx
        mov byte ptr [esp + 0x18], al
        fld dword ptr [esp + 0x30]
        fadd dword ptr ds:[0x55c30c]
        mov byte ptr [esp + 0x1b], al
        push 0x3ecccccd
        push 0x41c80000
        lea eax, dword ptr [esp + 0x30]
        push 0x41c80000
        push eax
        fstp dword ptr [esp + 0x40]
        push 0x1f
        mov dword ptr [esp + 0x54], 0x3f800000
        mov byte ptr [esp + 0x2d], 0x98
        mov byte ptr [esp + 0x2e], 0x18
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        mov eax, dword ptr [esi + 0x10]
        add esp, 0x20
        cmp eax, ebx
        jnz L_4568fd
        mov ecx, dword ptr [esp + 0x40]
        push 0x1
        push 0x1
        push ebx
        push ecx
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [esi + 0x10], eax
    L_4568fd:
        mov ebp, dword ptr [esp + 0x48]
    L_456901:
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x5c]
        mov edx, esp
        mov ecx, dword ptr [esp + 0x50]
        push ecx
        mov dword ptr [edx], ebp
        mov dword ptr [edx + 0x4], edi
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
    L_45692c:
        mov dword ptr [esi + 0x38], 0x1
        jmp L_456901
    L_456935:
        cmp ebp, 0x10
        jz L_4569b7
        cmp ebp, 0x214
        jnz L_456901
        call dword ptr [frame_seconds_avg]
        mov edx, dword ptr [esi]
        fmul dword ptr [edx + 0x90]
        fmul dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 0x48]
        call dword ptr [frame_seconds_avg]
        mov eax, dword ptr [esi]
        mov edi, eax
        fmul dword ptr [eax + 0x90]
        fmul dword ptr [esi + 0x20]
        fstp dword ptr [esp + 0x4c]
        call dword ptr [frame_seconds_avg]
        fmul dword ptr [edi + 0x90]
        lea ecx, dword ptr [esi + 0x28]
        fmul dword ptr [esi + 0x24]
        fld dword ptr [esp + 0x48]
        fadd dword ptr [edi + 0x20]
        fstp dword ptr [ecx]
        fld dword ptr [esp + 0x4c]
        fadd dword ptr [edi + 0x24]
        fstp dword ptr [esi + 0x2c]
        fadd dword ptr [edi + 0x28]
        fstp dword ptr [esi + 0x30]
        fld dword ptr [edi + 0x28]
        fcomp dword ptr ds:[0x55c484]
        fnstsw ax
        test ah, 0x41
        jnz L_4569ad
        mov dword ptr [esi + 0x38], 0x1
    L_4569ad:
        mov eax, ecx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_4569b7:
        mov eax, dword ptr [esi + 0x38]
        cmp eax, 0x1
        mov eax, dword ptr [esi + 0x10]
        jnz L_4569f2
        cmp eax, ebx
        jz L_456901
        push eax
        call dword ptr [node_release_492030]
        mov ecx, dword ptr [esi]
        add esp, 0x4
        mov dword ptr [esi + 0x10], ebx
        push ebx
        push ecx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_456901
    L_4569f2:
        cmp eax, ebx
        jz L_456901
        mov eax, dword ptr [edi + 0x10]
        dec eax
        jnz L_456901
        fld dword ptr [esi + 0x1c]
        fmul dword ptr ds:[0x55c624]
        fld dword ptr [esi + 0x20]
        fmul dword ptr ds:[0x55c624]
        mov ecx, dword ptr [esi]
        push esi
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esi + 0x24]
        fmul dword ptr ds:[0x55c624]
        lea eax, dword ptr [ecx + 0x20]
        fstp dword ptr [esp + 0x20]
        fadd dword ptr [eax]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [ecx + 0x24]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x20]
        fadd dword ptr [ecx + 0x28]
        fstp dword ptr [esp + 0x2c]
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x30], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x34], ecx
        mov edx, dword ptr [eax + 0x8]
        lea eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x38], edx
        push eax
        push edi
        call dword ptr [draw_beam_quad_4563c0]
        add esp, 0xc
        jmp L_456901
    L_456a70:
        lea eax, dword ptr [ebp - 0x241]
        cmp eax, 0xe
        ja L_456901
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_456ab4]
        cmp ecx, 0
        je L_456a8e
        cmp ecx, 1
        je L_456a98
        cmp ecx, 2
        je L_456901
        int 3  // Sprungtabelle 0x456aa8 (3 Einträge), ecx vorher geprüft
    L_456a8e:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_456a98:
        pop edi
        pop esi
        pop ebp
        mov eax, 0xd6
        pop ebx
        add esp, 0x2c
        ret
    }
}
RE_HOOK(0x456710, entry_ad_message_456710, "8b 4c 24 04 83 ec 2c");

// Nachrichtenfunktion des Tabelleneintrags 0xae (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. node_move_children_and_requeue_53f1f0, timer_delete, send_122_49ab00, list_first; Texte
// "mbunk", "Export/Pows/homing.pow". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen
// die Exe verglichen).
// FUNCTION: STTA 0x456ad0
__declspec(naked) int __cdecl entry_ae_message_456ad0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0xcc
        mov ecx, dword ptr [eax + 0x2c]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0xe0]
        push esi
        mov esi, dword ptr [ecx + 0x8]
        cmp ebp, 0x215
        push edi
        ja L_45744a
        jz L_45722a
        cmp ebp, 0x6
        ja L_456e40
        jz L_456e2c
        mov eax, ebp
        dec eax
        jz L_456b7c
        dec eax
        jnz L_457736
        mov eax, dword ptr [esi + 0x54]
        test eax, eax
        jz L_456b28
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
    L_456b28:
        mov eax, dword ptr [esi + 0x48]
        test eax, eax
        jz L_456b38
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
    L_456b38:
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi]
        mov ebx, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_457736
    L_456b55:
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
        jnz L_456b55
        jmp L_457736
    L_456b7c:
        mov ecx, dword ptr [esp + 0xec]
        xor ebp, ebp
        mov dword ptr [esi], ecx
        mov dword ptr [esi + 0xc], ebp
        mov dword ptr [esi + 0x8], ebp
        mov dword ptr [esi + 0x4c], 0x3d8f5c29
        mov dword ptr [esi + 0x58], 0xffffffff
        mov dword ptr [esi + 0x10], ebp
        mov dword ptr [esi + 0x54], ebp
        mov edx, dword ptr ds:[0x5d20fc]
        push esi
        push 0x4577e0
        push 0x565248
        push edx
        call dword ptr [list_foreach_named_488170]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x1c]
        push 0x3fc00000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x565230
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x68]
        add esp, 0x10
        rep stosd
        mov edi, dword ptr [esp + 0xf0]
        push ebp
        mov dword ptr [esp + 0x68], ebp
        mov dword ptr [esp + 0x6c], ebp
        lea ecx, dword ptr [edi + 0x8]
        mov dword ptr [esp + 0x70], 0x3f800000
        mov dword ptr [esp + 0x74], ebp
        mov dword ptr [esp + 0x78], 0x3f800000
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x5c], edx
        lea edx, dword ptr [esp + 0x5c]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x64], eax
        mov eax, dword ptr [esp + 0x24]
        mov ecx, dword ptr [ecx + 0x8]
        push ebp
        mov dword ptr [esp + 0x6c], ecx
        push ebp
        fld dword ptr [esp + 0x70]
        fadd dword ptr ds:[0x55c3b4]
        push eax
        fstp dword ptr [esp + 0x74]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov ebx, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        cmp eax, ebp
        jz L_456c6b
        mov dword ptr [eax + 0x8], ebx
        mov ecx, dword ptr [esi]
        add ecx, 0x30
        push eax
        push ecx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_456c6b:
        mov edx, dword ptr [esi]
        add edi, 0x2c
        push edi
        push ebp
        mov eax, dword ptr [edx + 0xc8]
        push 0x13
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x54], ebp
        call dword ptr [global_5b7f14_get]
        mov ebx, eax
        fld dword ptr [ebx + 0x138]
        call dword ptr [__ftol]
        add eax, 0x1fe
        mov dword ptr [esp + 0x20], ebp
        mov dword ptr [esp + 0x1c], eax
        fild qword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c40c]
        call dword ptr [__ftol]
        fld dword ptr [ebx + 0x13c]
        mov edi, eax
        call dword ptr [__ftol]
        add eax, 0x1fe
        mov dword ptr [esp + 0x20], ebp
        mov dword ptr [esp + 0x1c], eax
        fild qword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c40c]
        call dword ptr [__ftol]
        fld dword ptr [ebx + 0x140]
        mov ebp, eax
        call dword ptr [__ftol]
        add eax, 0x1fe
        xor ebx, ebx
        mov dword ptr [esp + 0x1c], eax
        mov dword ptr [esp + 0x20], ebx
        fild qword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c40c]
        call dword ptr [__ftol]
        mov ecx, edi
        mov edx, dword ptr [esi]
        or ecx, 0xffffdc00
        mov dword ptr [esp + 0xa0], 0x19
        shl ecx, 0x8
        shl edi, 0x8
        or ecx, ebp
        or edi, ebp
        shl ecx, 0x8
        shl edi, 0x8
        or ecx, eax
        or edi, eax
        mov dword ptr [esp + 0xb0], ecx
        mov dword ptr [esp + 0xb4], edi
        mov dword ptr [esp + 0x90], 0x3dcccccd
        mov dword ptr [esp + 0x94], 0x3f400000
        mov dword ptr [esp + 0xa8], 0x3f000000
        mov dword ptr [esp + 0xcc], 0xc0ec
        mov dword ptr [esp + 0xc0], 0x6
        mov dword ptr [esp + 0xc4], 0xc
        mov dword ptr [esp + 0xa4], 0x3f800000
        mov eax, dword ptr [edx + 0xc4]
        add eax, 0x1c
        push ebx
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x7c], ecx
        lea ecx, dword ptr [esp + 0x7c]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x84], edx
        push 0x1313
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x90], ebx
        mov dword ptr [esp + 0x8c], eax
        mov dword ptr [esp + 0x94], ebx
        mov dword ptr [esp + 0x98], ebx
        call dword ptr [global_5b7ef4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x50], eax
        cmp eax, ebx
        jz L_456dfa
        lea edx, dword ptr [esp + 0x84]
        lea ecx, dword ptr [esp + 0x78]
        push edx
        push ecx
        push eax
        call dword ptr [node_add_pos_pair_4a46f0]
        add esp, 0xc
    L_456dfa:
        mov edx, dword ptr [esp + 0xe0]
        push ebx
        push ebx
        push 0x216
        push edx
        mov dword ptr [esi + 0x48], ebx
        call dword ptr [input_dispatch]
        mov dword ptr [esi + 0x4], eax
        mov esi, dword ptr [esi]
        mov ebp, dword ptr [esp + 0xf8]
        add esp, 0x10
        or dword ptr [esi + 0x38], 0x20000
        jmp L_457736
    L_456e2c:
        mov eax, dword ptr [esi + 0x8]
        mov dword ptr [esi + 0x48], 0x0
        or al, 0x2
        mov dword ptr [esi + 0x8], eax
        jmp L_457736
    L_456e40:
        mov eax, ebp
        sub eax, 0x213
        jz L_456ea2
        dec eax
        jnz L_457736
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x4c]
        mov eax, dword ptr [esi]
        fstp dword ptr [esi + 0x4c]
        mov eax, dword ptr [eax + 0xc8]
        test eax, eax
        jz L_456e8c
        sub esp, 0xc
        mov ecx, 0x1b
        mov edx, esp
        push 0x0
        push eax
        mov dword ptr [edx], ecx
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0x2c]
        mov dword ptr [edx + 0x8], ecx
        call dword ptr [message_deliver]
        add esp, 0x14
    L_456e8c:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0xc4]
        add eax, 0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xcc
        ret
    L_456ea2:
        mov eax, dword ptr [esi + 0x8]
        test al, 0x1
        jnz L_457736
        test al, 0x4
        jz L_456ece
        test al, 0x8
        jnz L_456ece
        mov eax, dword ptr ds:[0x5d20fc]
        push esi
        push 0x457790
        push 0x565248
        push eax
        call dword ptr [list_foreach_named_488170]
        add esp, 0x10
    L_456ece:
        mov ecx, dword ptr [esi + 0xc]
        push 0x0
        push ecx
        push 0x11a
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        lea edi, dword ptr [esi + 0x14]
        add esp, 0x10
        mov edx, edi
        mov ecx, dword ptr [edx]
        mov dword ptr [esp + 0x40], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x44], ecx
        mov ecx, dword ptr [esi + 0x8]
        mov edx, dword ptr [edx + 0x8]
        test cl, 0x8
        mov dword ptr [esp + 0x48], edx
        jz L_456f23
        mov ecx, dword ptr [esi]
        lea eax, dword ptr [esi + 0x5c]
        push 0x0
        push eax
        mov edx, dword ptr [ecx + 0xc8]
        push 0x15
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_456f7f
    L_456f23:
        test cl, 0x10
        jz L_456f40
        mov eax, dword ptr [esi]
        push 0x0
        push edi
        push 0x15
        mov ecx, dword ptr [eax + 0xc8]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_456f7f
    L_456f40:
        test eax, eax
        jz L_456f7f
        push 0x0
        lea edx, dword ptr [esi + 0x58]
        push edi
        push edx
        push eax
        call dword ptr [locator_resolve_checked_42d5d0]
        mov ecx, dword ptr [edi + 0x4]
        mov eax, dword ptr [edi]
        mov edx, dword ptr [edi + 0x8]
        mov dword ptr [esp + 0x54], ecx
        mov ecx, dword ptr [esi]
        mov dword ptr [esp + 0x50], eax
        lea eax, dword ptr [esp + 0x50]
        mov dword ptr [esp + 0x58], edx
        mov edx, dword ptr [ecx + 0xc8]
        push 0x0
        push eax
        push 0x15
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x20
    L_456f7f:
        mov eax, dword ptr [esi]
        fld dword ptr [eax + 0x20]
        fsub dword ptr [esp + 0x40]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [eax + 0x24]
        fsub dword ptr [esp + 0x44]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [eax + 0x28]
        fsub dword ptr [esp + 0x48]
        mov dword ptr [esp + 0x1c], 0x40800000
        mov eax, dword ptr [eax + 0xc4]
        add eax, 0x34
        mov ecx, dword ptr [eax]
        fstp dword ptr [esp + 0x38]
        mov dword ptr [esp + 0x4c], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x50], edx
        lea ecx, dword ptr [esp + 0x4c]
        mov eax, dword ptr [eax + 0x8]
        push ecx
        mov dword ptr [esp + 0x58], eax
        call dword ptr [vec3_normalize_53ca50]
        add esp, 0x4
        lea edx, dword ptr [esp + 0x1c]
        lea eax, dword ptr [esp + 0xd0]
        lea ecx, dword ptr [esp + 0x4c]
        push edx
        mov edx, dword ptr [esi]
        push eax
        push 0x40000000
        add edx, 0x20
        push ecx
        push edx
        fstp st
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [ray_vs_bounds_54a280]
        add esp, 0x18
        mov edi, eax
        lea eax, dword ptr [esp + 0x1c]
        lea ecx, dword ptr [esp + 0xd0]
        push eax
        mov eax, dword ptr [esi]
        push ecx
        lea edx, dword ptr [esp + 0x54]
        push 0x40000000
        add eax, 0x20
        push edx
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [ray_sphere_tree_trace_549420]
        mov ecx, dword ptr [esi + 0x8]
        add esp, 0x18
        test cl, 0x2
        jnz L_45706b
        test edi, edi
        jnz L_45706b
        test eax, eax
        jnz L_45706b
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x34]
        faddp st(1), st
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x30]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c3b0]
        fnstsw ax
        test ah, 0x41
        jz L_457736
    L_45706b:
        mov eax, dword ptr [esi + 0x4]
        or ecx, 0x1
        mov dword ptr [esi + 0x8], ecx
        push 0x0
        mov edx, dword ptr [eax + 0xc]
        push 0x0
        or edx, 0x40
        push 0x17
        mov dword ptr [eax + 0xc], edx
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0xc8]
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi]
        add esp, 0x10
        push 0x0
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x2bf
        call dword ptr [sound_play_slot_plain_4f4870]
        mov eax, dword ptr [esi]
        add esp, 0x18
        xor edi, edi
        mov ecx, dword ptr [eax + 0xf4]
        test ecx, ecx
        jbe L_457736
    L_4570ce:
        mov edx, dword ptr [eax + 0xf0]
        mov ecx, dword ptr [edx + edi*4]
        cmp ecx, eax
        jz L_457216
        fld dword ptr [ecx + 0x20]
        fld dword ptr [ecx + 0x28]
        fadd dword ptr ds:[0x55c30c]
        mov edx, dword ptr [ecx + 0x24]
        mov ecx, dword ptr [eax + 0x24]
        mov dword ptr [esp + 0x34], edx
        mov dword ptr [esp + 0x14], ecx
        fstp dword ptr [esp + 0x38]
        fld dword ptr [eax + 0x20]
        fld dword ptr [eax + 0x28]
        fsub dword ptr ds:[0x55c514]
        fstp dword ptr [esp + 0x18]
        fcom st(1)
        fnstsw ax
        test ah, 0x40
        jz L_45715a
        fld dword ptr [esp + 0x14]
        fcomp dword ptr [esp + 0x34]
        fnstsw ax
        test ah, 0x40
        jz L_45715a
        fld dword ptr [esp + 0x18]
        fcomp dword ptr [esp + 0x38]
        fnstsw ax
        test ah, 0x40
        jz L_45715a
        fstp st
        fstp st
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x24], 0x0
        mov dword ptr [esp + 0x28], 0x0
        mov dword ptr [esp + 0x2c], 0x3f800000
        jmp L_4571ca
    L_45715a:
        fxch st(1)
        fsub st, st(1)
        push ecx
        fstp dword ptr [esp + 0x28]
        fstp st
        fld dword ptr [esp + 0x38]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x3c]
        fsub dword ptr [esp + 0x1c]
        fst dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [esp + 0x2c]
        faddp st(1), st
        fld dword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x28]
        faddp st(1), st
        fstp dword ptr [esp]
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x40]
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [esp + 0x40]
        add esp, 0x4
        fld st
        fmul dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x24]
        fld st
        fmul dword ptr [esp + 0x28]
        fstp dword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x2c]
    L_4571ca:
        mov edx, dword ptr [esi + 0x10]
        push edx
        call dword ptr [send_11a_49ad60]
        mov ebx, eax
        mov eax, dword ptr [esi]
        lea edx, dword ptr [esp + 0x28]
        push 0x0
        mov ecx, dword ptr [eax + 0xf0]
        push edx
        mov ecx, dword ptr [ecx + edi*4]
        lea edx, dword ptr [ecx + 0x20]
        push edx
        mov edx, dword ptr [esp + 0x4c]
        push edx
        push ecx
        push eax
        call dword ptr [fn_4a5280]
        mov ecx, dword ptr [esi]
        push 0x1
        mov edx, dword ptr [ecx + 0xf0]
        mov ecx, dword ptr [ecx + 0x1c]
        mov edx, dword ptr [edx + edi*4]
        mov edx, dword ptr [edx + 0x1c]
        push edx
        push ecx
        push eax
        push ebx
        call dword ptr [send_235_42df10]
        add esp, 0x30
    L_457216:
        mov eax, dword ptr [esi]
        inc edi
        cmp edi, dword ptr [eax + 0xf4]
        jc L_4570ce
        jmp L_457736
    L_45722a:
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0xc4]
        test ecx, ecx
        jz L_457736
        mov ecx, dword ptr [esi + 0x4]
        test ecx, ecx
        jz L_457736
        mov dl, byte ptr [esi + 0x8]
        mov dword ptr [esp + 0x4c], 0x0
        test dl, 0x1
        mov dword ptr [esp + 0x50], 0xbf800000
        mov dword ptr [esp + 0x54], 0x0
        jnz L_4573be
        mov edx, dword ptr [eax + 0xc4]
        add ecx, 0x24
        add edx, 0x54
        push ecx
        lea eax, dword ptr [esp + 0x50]
        push edx
        push eax
        call dword ptr [quat_from_vectors_53c310]
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esi + 0x4]
        add eax, 0x18
        add esp, 0xc
        mov edx, dword ptr [ecx + 0xc4]
        add edx, 0x1c
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        fld dword ptr [esi + 0x4c]
        fcomp dword ptr ds:[0x55c634]
        fnstsw ax
        test ah, 0x1
        jnz L_457321
        fld dword ptr [esi + 0x4c]
        fsub dword ptr ds:[0x55c634]
        mov eax, dword ptr [esi]
        fstp dword ptr [esi + 0x4c]
        mov ecx, dword ptr [eax + 0xc4]
        fld dword ptr [ecx + 0x34]
        fmul dword ptr ds:[0x55c634]
        fstp dword ptr [esp + 0x10]
        mov edx, dword ptr [eax + 0xc4]
        fld dword ptr [edx + 0x38]
        fmul dword ptr ds:[0x55c634]
        fstp dword ptr [esp + 0x14]
        mov ecx, dword ptr [eax + 0xc4]
        fld dword ptr [ecx + 0x3c]
        fmul dword ptr ds:[0x55c634]
        mov ecx, dword ptr [esi + 0x50]
        test ecx, ecx
        fstp dword ptr [esp + 0x18]
        jz L_457399
        mov eax, dword ptr [eax + 0xc4]
        lea edx, dword ptr [esp + 0x10]
        add eax, 0x1c
        push edx
        push eax
        push ecx
        call dword ptr [node_add_pos_pair_4a46f0]
        add esp, 0xc
        jmp L_457399
    L_457321:
        mov ecx, dword ptr [esi + 0x50]
        test ecx, ecx
        jz L_457399
        mov edx, dword ptr [esi]
        mov ecx, dword ptr [ecx + 0x20]
        add ecx, 0x8
        mov eax, dword ptr [edx + 0xc4]
        fld dword ptr [eax + 0x34]
        fmul dword ptr ds:[0x55c634]
        add eax, 0x1c
        fstp dword ptr [esp + 0x10]
        fld dword ptr [eax + 0x1c]
        fmul dword ptr ds:[0x55c634]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [eax + 0x20]
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        fmul dword ptr ds:[0x55c634]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esi + 0x50]
        mov eax, dword ptr [esp + 0x10]
        mov edx, dword ptr [ecx + 0x20]
        mov ecx, dword ptr [esp + 0x14]
        add edx, 0x14
        fstp dword ptr [esp + 0x18]
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
        mov eax, dword ptr [esi + 0x50]
        mov ecx, dword ptr [eax + 0x20]
        mov edx, dword ptr [eax + 0x3c]
        mov dword ptr [ecx + 0x20], edx
    L_457399:
        mov eax, dword ptr [esi + 0x54]
        test eax, eax
        jz L_457736
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0xc4]
        add edx, 0x1c
        push edx
        push eax
        call dword ptr [copy3_to_28_53f260]
        add esp, 0x8
        jmp L_457736
    L_4573be:
        mov dword ptr [esp + 0x78], 0x30
        mov dword ptr [esp + 0x7c], 0x2
        mov dword ptr [esp + 0x80], 0x1
        mov dword ptr [esp + 0x84], 0x41100000
        mov dword ptr [esp + 0x98], 0x3f4ccccd
        mov eax, dword ptr [eax + 0xc4]
        add eax, 0x1c
        push 0x0
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0xa8], ecx
        lea ecx, dword ptr [esp + 0x7c]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0xb0], edx
        push 0x1c13
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0xa8], 0x41700000
        mov dword ptr [esp + 0xb8], eax
        mov dword ptr [esp + 0xac], 0x3e800000
        call dword ptr [global_5b7ef8_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_457736
    L_45744a:
        cmp ebp, 0x23c
        ja L_45767a
        jz L_457567
        mov eax, ebp
        sub eax, 0x216
        jz L_45754b
        sub eax, 0x25
        jnz L_457736
        mov ebx, dword ptr [esp + 0xec]
        lea ecx, dword ptr [esi + 0x58]
        lea edi, dword ptr [esi + 0x14]
        push 0x0
        mov edx, dword ptr [ebx + 0x4]
        mov eax, dword ptr [ebx]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [ebx + 0x8]
        mov dword ptr [esi + 0x10], edx
        mov edx, dword ptr [eax + 0x10]
        push edi
        push ecx
        push eax
        mov dword ptr [esi + 0xc], edx
        call dword ptr [locator_resolve_checked_42d5d0]
        mov ecx, dword ptr [edi + 0x4]
        mov eax, dword ptr [edi]
        mov edx, dword ptr [edi + 0x8]
        mov dword ptr [esp + 0x24], ecx
        mov ecx, dword ptr [esi]
        mov dword ptr [esp + 0x20], eax
        lea eax, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x28], edx
        mov edx, dword ptr [ecx + 0xc8]
        push 0x0
        push eax
        push 0x15
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x20
        call dword ptr [global_5b7b3c_get]
        mov ecx, dword ptr [ebx + 0xc]
        lea edx, dword ptr [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        lea ecx, dword ptr [eax + edx*4]
        test ecx, ecx
        jz L_45751f
        mov edx, dword ptr [esi]
        fld dword ptr [edx + 0x90]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_45751f
        fld dword ptr [ecx + 0x48]
        fdiv dword ptr [edx + 0x90]
        push 0x0
        push 0x0
        fmul dword ptr ds:[0x55c630]
        fmul dword ptr ds:[0x55c3e8]
        call dword ptr [__ftol]
        push eax
        mov eax, dword ptr [esp + 0xec]
        push eax
        jmp L_457530
    L_45751f:
        mov ecx, dword ptr [esp + 0xe0]
        push 0x0
        push 0x0
        push 0x1f40
        push ecx
    L_457530:
        call dword ptr [timer_ms_add_e0_537530]
        mov dword ptr [esi + 0x48], eax
        mov eax, dword ptr [esi + 0x54]
        add esp, 0x10
        test eax, eax
        jnz L_45765c
        jmp L_457631
    L_45754b:
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov eax, dword ptr [eax + 0x8]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xcc
        ret
    L_457567:
        mov edi, dword ptr [esi + 0x8]
        mov dword ptr [esi + 0x58], 0xffffffff
        or edi, 0x10
        lea eax, dword ptr [esi + 0x14]
        mov dword ptr [esi + 0x8], edi
        mov edi, dword ptr [esp + 0xec]
        push 0x0
        push eax
        mov ecx, dword ptr [edi + 0x8]
        mov dword ptr [esi + 0xc], 0x0
        mov dword ptr [esi + 0x10], ecx
        mov edx, dword ptr [edi + 0x10]
        mov ecx, eax
        mov eax, dword ptr [esi]
        mov ebx, dword ptr [edx]
        push 0x15
        mov dword ptr [ecx], ebx
        mov ebx, dword ptr [edx + 0x4]
        mov dword ptr [ecx + 0x4], ebx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [eax + 0xc8]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        call dword ptr [global_5b7b3c_get]
        mov ecx, dword ptr [edi + 0xc]
        lea edx, dword ptr [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        lea ecx, dword ptr [eax + edx*4]
        test ecx, ecx
        jz L_45760e
        mov edx, dword ptr [esi]
        fld dword ptr [edx + 0x90]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_45760e
        fld dword ptr [ecx + 0x48]
        fdiv dword ptr [edx + 0x90]
        push 0x0
        push 0x0
        fmul dword ptr ds:[0x55c630]
        fmul dword ptr ds:[0x55c3e8]
        call dword ptr [__ftol]
        push eax
        mov eax, dword ptr [esp + 0xec]
        push eax
        jmp L_45761f
    L_45760e:
        mov ecx, dword ptr [esp + 0xe0]
        push 0x0
        push 0x0
        push 0x1f40
        push ecx
    L_45761f:
        call dword ptr [timer_ms_add_e0_537530]
        mov dword ptr [esi + 0x48], eax
        mov eax, dword ptr [esi + 0x54]
        add esp, 0x10
        test eax, eax
        jnz L_45765c
    L_457631:
        mov edx, dword ptr [esi]
        push 0x0
        push 0x1
        push 0xffffff00
        mov eax, dword ptr [edx + 0xc4]
        push 0x40e00000
        add eax, 0x1c
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [light_entry_add_53ed30]
        add esp, 0x18
        mov dword ptr [esi + 0x54], eax
    L_45765c:
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0xc4]
        add edx, 0x1c
        push edx
        push 0x2bb
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        jmp L_457736
    L_45767a:
        cmp ebp, 0x24f
        jz L_457774
        cmp ebp, 0x426
        jnz L_457736
        mov edx, dword ptr [esp + 0xec]
        xor ecx, ecx
        test edx, edx
        jnz L_4576a6
        mov ecx, dword ptr [esp + 0xf0]
    L_4576a6:
        mov edi, dword ptr [esi + 0x8]
        mov eax, dword ptr [esi]
        or edi, 0x8
        mov dword ptr [esi + 0x8], edi
        mov edi, dword ptr [eax + 0xc4]
        test ecx, ecx
        fld dword ptr [edi + 0x54]
        fmul dword ptr ds:[0x55c3a4]
        fstp dword ptr [esi + 0x5c]
        mov edi, dword ptr [eax + 0xc4]
        fld dword ptr [edi + 0x58]
        fmul dword ptr ds:[0x55c3a4]
        mov dword ptr [esi + 0x64], 0x0
        fstp dword ptr [esi + 0x60]
        fld dword ptr [eax + 0x20]
        fadd dword ptr [esi + 0x5c]
        fstp dword ptr [esi + 0x5c]
        fld dword ptr [eax + 0x24]
        fadd dword ptr [esi + 0x60]
        fstp dword ptr [esi + 0x60]
        fld dword ptr [eax + 0x28]
        fadd dword ptr ds:[0x55c52c]
        fstp dword ptr [esi + 0x64]
        jz L_457715
        mov edx, dword ptr [ecx]
        add esi, 0x68
        mov eax, esi
        mov dword ptr [eax], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [eax + 0x8], ecx
        jmp L_45772d
    L_457715:
        add esi, 0x68
        add edx, 0x10
        mov eax, esi
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
    L_45772d:
        push esi
        call dword ptr [return_zero_53f4f0]
        add esp, 0x4
    L_457736:
        mov ecx, dword ptr [esp + 0xec]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0xfc]
        mov eax, esp
        mov dword ptr [eax], ebp
        mov dword ptr [eax + 0x4], ecx
        mov ecx, dword ptr [esp + 0xec]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0xf0]
        push eax
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xcc
        ret
    L_457774:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0xcc
        ret
    }
}
RE_HOOK(0x456ad0, entry_ae_message_456ad0, "8b 44 24 04 81 ec cc 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0xaf (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. message_on_2_release_notify_538140, node_move_children_and_requeue_53f1f0, free_array_4588f0,
// timer_delete; Texte "mbunk", "Export/Pows/pmissile.pow". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und
// Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4577f0
__declspec(naked) int __cdecl entry_af_message_4577f0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0xe0
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0xec]
        xor ebx, ebx
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        cmp eax, ebx
        jnz L_457848
        mov ecx, dword ptr [esp + 0xfc]
        mov edx, dword ptr [esp + 0x100]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x110]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0x104]
        push edx
        push ebp
        mov dword ptr [eax + 0x8], ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xe0
        ret
    L_457848:
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0xfc]
        mov edi, dword ptr [esp + 0x100]
        cmp eax, 0x215
        ja L_45846d
        cmp eax, 0x215
        jz L_45801d
        cmp eax, 0x10
        ja L_457bf9
        jz L_457bdc
        dec eax
        jz L_457912
        dec eax
        jz L_4578a0
        sub eax, 0x4
        jnz L_45871a
        mov dword ptr [esi + 0x24], 0x1
        mov dword ptr [esi + 0x28], ebx
        jmp L_45871a
    L_4578a0:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, ebx
        jz L_4578b0
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
    L_4578b0:
        lea eax, dword ptr [esi + 0x40]
        push 0x2
        push eax
        call dword ptr [free_array_4588f0]
        mov eax, dword ptr [esi + 0x28]
        add esp, 0x8
        cmp eax, ebx
        jz L_4578ce
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
    L_4578ce:
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [esi]
        mov ebp, eax
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebx
        jz L_45871a
    L_4578eb:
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
        jnz L_4578eb
        jmp L_45871a
    L_457912:
        mov eax, dword ptr [esp + 0x100]
        mov dword ptr [esi + 0xc], ebx
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x14], ebx
        mov dword ptr [esi + 0x18], ebx
        mov dword ptr [esi + 0x1c], ebx
        mov dword ptr [esi + 0x20], ebx
        mov dword ptr [esi + 0x30], ebx
        mov dword ptr [esi + 0x34], ebx
        mov dword ptr [esi + 0x38], 0x3d8f5c29
        mov dword ptr [esi + 0x44], 0xffffffff
        mov dword ptr [esi + 0x10], ebx
        mov dword ptr [esi + 0x3c], ebx
        mov dword ptr [esi + 0x4], ebx
        mov ecx, dword ptr ds:[0x5d20fc]
        push esi
        push 0x458770
        push 0x565248
        push ecx
        call dword ptr [list_foreach_named_488170]
        lea eax, dword ptr [esi + 0x40]
        push 0x2
        push eax
        mov dword ptr [eax], ebx
        call dword ptr [pow_slots_alloc_458780]
        add esp, 0x18
        lea edx, dword ptr [esp + 0x1c]
        push 0x3fe00000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x565250
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x5c]
        add esp, 0x10
        rep stosd
        mov eax, dword ptr [esp + 0x104]
        push ebx
        add eax, 0x8
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x60], 0x0
        mov dword ptr [esp + 0x64], 0x3f800000
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x68], 0x0
        mov dword ptr [esp + 0x50], ecx
        lea ecx, dword ptr [esp + 0x50]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x58], edx
        mov edx, dword ptr [esp + 0x24]
        mov eax, dword ptr [eax + 0x8]
        push ebx
        mov dword ptr [esp + 0x60], eax
        push ebx
        fld dword ptr [esp + 0x64]
        fadd dword ptr ds:[0x55c3b4]
        push edx
        mov dword ptr [esp + 0x7c], 0x3f800000
        fstp dword ptr [esp + 0x68]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        cmp eax, ebx
        jz L_457a2a
        mov dword ptr [eax + 0x8], edi
        push eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_push_back]
        add esp, 0x8
    L_457a2a:
        xor ebx, ebx
        mov dword ptr [esi + 0x28], ebx
        mov dword ptr [esi + 0x24], ebx
        mov dword ptr [esi + 0x3c], ebx
        call dword ptr [global_5b7f14_get]
        mov ebp, eax
        fld dword ptr [ebp + 0x138]
        call dword ptr [__ftol]
        add eax, 0x1fe
        mov dword ptr [esp + 0x20], ebx
        mov dword ptr [esp + 0x1c], eax
        fild qword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c40c]
        call dword ptr [__ftol]
        fld dword ptr [ebp + 0x13c]
        mov edi, eax
        call dword ptr [__ftol]
        add eax, 0x1fe
        mov dword ptr [esp + 0x20], ebx
        mov dword ptr [esp + 0x1c], eax
        fild qword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c40c]
        call dword ptr [__ftol]
        fld dword ptr [ebp + 0x140]
        mov ebx, eax
        call dword ptr [__ftol]
        add eax, 0x1fe
        mov dword ptr [esp + 0x20], 0x0
        mov dword ptr [esp + 0x1c], eax
        fild qword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c40c]
        call dword ptr [__ftol]
        mov ecx, edi
        mov edx, dword ptr [esi]
        or ecx, 0xffffdc00
        mov dword ptr [esp + 0x94], 0x19
        shl ecx, 0x8
        shl edi, 0x8
        or ecx, ebx
        or edi, ebx
        shl ecx, 0x8
        shl edi, 0x8
        or ecx, eax
        or edi, eax
        mov dword ptr [esp + 0xa4], ecx
        mov dword ptr [esp + 0xa8], edi
        mov dword ptr [esp + 0x84], 0x3dcccccd
        mov dword ptr [esp + 0x88], 0x3f400000
        mov dword ptr [esp + 0x9c], 0x3f000000
        mov dword ptr [esp + 0xc0], 0xc0ec
        mov dword ptr [esp + 0xb4], 0x6
        mov dword ptr [esp + 0xb8], 0xc
        mov dword ptr [esp + 0x98], 0x3f800000
        mov eax, dword ptr [edx + 0xc4]
        add eax, 0x1c
        push 0x0
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x70], ecx
        lea ecx, dword ptr [esp + 0x70]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x78], edx
        push 0x1313
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x84], 0x0
        mov dword ptr [esp + 0x80], eax
        mov dword ptr [esp + 0x88], 0x0
        mov dword ptr [esp + 0x8c], 0x0
        call dword ptr [global_5b7ef4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x2c], eax
        test eax, eax
        jz L_457bb2
        lea edx, dword ptr [esp + 0x78]
        lea ecx, dword ptr [esp + 0x6c]
        push edx
        push ecx
        push eax
        call dword ptr [node_add_pos_pair_4a46f0]
        add esp, 0xc
    L_457bb2:
        mov edx, dword ptr [esp + 0xf4]
        push 0x0
        push 0x0
        push 0x216
        push edx
        call dword ptr [input_dispatch]
        mov dword ptr [esi + 0x8], eax
        mov esi, dword ptr [esi]
        add esp, 0x10
        or dword ptr [esi + 0x38], 0x20000
        jmp L_45871a
    L_457bdc:
        cmp dword ptr [edi + 0x10], 0x3
        jnz L_45871a
        mov eax, dword ptr [esi + 0x40]
        push 0x2
        push eax
        call dword ptr [pow_slots_call_459260_458870]
        add esp, 0x8
        jmp L_45871a
    L_457bf9:
        sub eax, 0x213
        jz L_457c60
        dec eax
        jnz L_45871a
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x38]
        mov ecx, dword ptr [esi]
        fstp dword ptr [esi + 0x38]
        mov eax, dword ptr [ecx + 0xc8]
        cmp eax, ebx
        jz L_457c4a
        sub esp, 0xc
        mov ecx, 0x1b
        mov edx, esp
        push ebx
        push eax
        mov dword ptr [edx], ecx
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0x2c]
        mov dword ptr [edx + 0x8], ecx
        call dword ptr [message_deliver]
        mov eax, dword ptr [esi + 0x4]
        add esp, 0x14
        or al, 0x10
        mov dword ptr [esi + 0x4], eax
    L_457c4a:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0xc4]
        add eax, 0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xe0
        ret
    L_457c60:
        cmp dword ptr [esi + 0x20], ebx
        jnz L_457fb0
        mov eax, dword ptr [esi + 0x4]
        test al, 0x4
        jz L_457c8d
        test al, 0x8
        jnz L_457c8d
        mov eax, dword ptr ds:[0x5d20fc]
        push esi
        push 0x457790
        push 0x565248
        push eax
        call dword ptr [list_foreach_named_488170]
        add esp, 0x10
    L_457c8d:
        mov ecx, dword ptr [esi + 0xc]
        push ebx
        push ecx
        push 0x11a
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        lea edi, dword ptr [esi + 0x14]
        add esp, 0x10
        mov edx, edi
        mov ecx, dword ptr [edx]
        mov dword ptr [esp + 0x40], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x44], ecx
        mov ecx, dword ptr [esi + 0x4]
        mov edx, dword ptr [edx + 0x8]
        test cl, 0x8
        mov dword ptr [esp + 0x48], edx
        jz L_457ce0
        mov ecx, dword ptr [esi]
        lea eax, dword ptr [esi + 0x48]
        push ebx
        push eax
        mov edx, dword ptr [ecx + 0xc8]
        push 0x15
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_457d39
    L_457ce0:
        test cl, 0x1
        jz L_457cfc
        mov eax, dword ptr [esi]
        push ebx
        push edi
        push 0x15
        mov ecx, dword ptr [eax + 0xc8]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_457d39
    L_457cfc:
        cmp eax, ebx
        jz L_457d39
        push ebx
        lea edx, dword ptr [esi + 0x44]
        push edi
        push edx
        push eax
        call dword ptr [locator_resolve_checked_42d5d0]
        mov ecx, dword ptr [edi + 0x4]
        mov eax, dword ptr [edi]
        mov edx, dword ptr [edi + 0x8]
        mov dword ptr [esp + 0x54], ecx
        mov ecx, dword ptr [esi]
        mov dword ptr [esp + 0x50], eax
        lea eax, dword ptr [esp + 0x50]
        mov dword ptr [esp + 0x58], edx
        mov edx, dword ptr [ecx + 0xc8]
        push ebx
        push eax
        push 0x15
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x20
    L_457d39:
        mov eax, dword ptr [esi]
        fld dword ptr [eax + 0x20]
        fsub dword ptr [esp + 0x40]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [eax + 0x24]
        fsub dword ptr [esp + 0x44]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [eax + 0x28]
        fsub dword ptr [esp + 0x48]
        mov dword ptr [esp + 0x1c], 0x40800000
        mov eax, dword ptr [eax + 0xc4]
        add eax, 0x34
        mov ecx, dword ptr [eax]
        fstp dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x10], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x14], edx
        lea ecx, dword ptr [esp + 0x10]
        mov eax, dword ptr [eax + 0x8]
        push ecx
        mov dword ptr [esp + 0x1c], eax
        call dword ptr [vec3_normalize_53ca50]
        add esp, 0x4
        lea edx, dword ptr [esp + 0x1c]
        lea eax, dword ptr [esp + 0xe4]
        lea ecx, dword ptr [esp + 0x10]
        push edx
        mov edx, dword ptr [esi]
        push eax
        push 0x40000000
        add edx, 0x20
        push ecx
        push edx
        fstp st
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [ray_vs_bounds_54a280]
        add esp, 0x18
        mov edi, eax
        lea eax, dword ptr [esp + 0x1c]
        lea ecx, dword ptr [esp + 0xe4]
        push eax
        mov eax, dword ptr [esi]
        push ecx
        lea edx, dword ptr [esp + 0x18]
        push 0x40000000
        add eax, 0x20
        push edx
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [ray_sphere_tree_trace_549420]
        mov ecx, dword ptr [esi + 0x24]
        add esp, 0x18
        cmp ecx, ebx
        jnz L_457e24
        cmp edi, ebx
        jnz L_457e24
        cmp eax, ebx
        jnz L_457e24
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [esp + 0x2c]
        faddp st(1), st
        fld dword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x28]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c3b0]
        fnstsw ax
        test ah, 0x41
        jz L_457fb0
    L_457e24:
        test byte ptr [esi + 0x4], 0x10
        jz L_457fb0
        mov eax, dword ptr [esi + 0x8]
        mov dword ptr [esi + 0x20], 0x1
        push ebx
        push ebx
        mov edx, dword ptr [eax + 0xc]
        push 0x17
        or edx, 0x40
        mov dword ptr [eax + 0xc], edx
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0xc8]
        push edx
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi]
        add esp, 0x10
        xor edi, edi
        cmp dword ptr [ecx + 0xf4], ebx
        jbe L_457f9d
    L_457e66:
        mov eax, dword ptr [ecx + 0xf0]
        mov eax, dword ptr [eax + edi*4]
        cmp eax, ecx
        jz L_457f8e
        fld dword ptr [eax + 0x20]
        fld dword ptr [eax + 0x28]
        fadd dword ptr ds:[0x55c358]
        mov edx, dword ptr [eax + 0x24]
        mov dword ptr [esp + 0x2c], edx
        fstp dword ptr [esp + 0x30]
        fcom dword ptr [ecx + 0x20]
        fnstsw ax
        test ah, 0x40
        jz L_457ed8
        fld dword ptr [ecx + 0x24]
        fcomp dword ptr [esp + 0x2c]
        fnstsw ax
        test ah, 0x40
        jz L_457ed8
        fld dword ptr [ecx + 0x28]
        fcomp dword ptr [esp + 0x30]
        fnstsw ax
        test ah, 0x40
        jz L_457ed8
        fstp st
        mov dword ptr [esp + 0x24], 0x0
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x3c], 0x3f800000
        jmp L_457f43
    L_457ed8:
        fsub dword ptr [ecx + 0x20]
        push ecx
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x30]
        fsub dword ptr [ecx + 0x24]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x34]
        fsub dword ptr [ecx + 0x28]
        fst dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x3c]
        faddp st(1), st
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x38]
        faddp st(1), st
        fstp dword ptr [esp]
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x28]
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [esp + 0x28]
        add esp, 0x4
        fld st
        fmul dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x34]
        fld st
        fmul dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x3c]
    L_457f43:
        mov eax, dword ptr [esi + 0x10]
        push eax
        call dword ptr [send_11a_49ad60]
        mov ebp, eax
        mov eax, dword ptr [esi]
        lea edx, dword ptr [esp + 0x38]
        push ebx
        mov ecx, dword ptr [eax + 0xf0]
        push edx
        mov ecx, dword ptr [ecx + edi*4]
        lea edx, dword ptr [ecx + 0x20]
        push edx
        mov edx, dword ptr [esp + 0x34]
        push edx
        push ecx
        push eax
        call dword ptr [fn_4a5280]
        mov ecx, dword ptr [esi]
        push 0x1
        mov edx, dword ptr [ecx + 0xf0]
        mov ecx, dword ptr [ecx + 0x1c]
        mov edx, dword ptr [edx + edi*4]
        mov edx, dword ptr [edx + 0x1c]
        push edx
        push ecx
        push eax
        push ebp
        call dword ptr [send_235_42df10]
        add esp, 0x30
    L_457f8e:
        mov ecx, dword ptr [esi]
        inc edi
        cmp edi, dword ptr [ecx + 0xf4]
        jc L_457e66
    L_457f9d:
        mov edx, dword ptr [esi]
        add edx, 0x20
        push edx
        push 0x2c0
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_457fb0:
        mov eax, dword ptr [esi + 0x40]
        push 0x2
        push eax
        call dword ptr [pow_slots_call_458ff0_458830]
        mov eax, dword ptr [esi + 0x30]
        add esp, 0x8
        cmp eax, ebx
        jz L_45871a
        mov eax, dword ptr [esi + 0x40]
        cmp dword ptr [eax + 0x5c], 0x1
        jnz L_45871a
        lea ecx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x24], 0x42
        push ecx
        push 0x2
        push eax
        call dword ptr [flags_clear_all_458940]
        mov eax, dword ptr [esp + 0x30]
        add esp, 0xc
        cmp eax, ebx
        jnz L_45871a
        mov edx, dword ptr [esi]
        push ebx
        push edx
        push 0x114
        mov dword ptr [esi + 0x34], 0x1
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_45871a
    L_45801d:
        mov eax, dword ptr [esi]
        cmp dword ptr [eax + 0xc4], ebx
        jz L_45871a
        mov ecx, dword ptr [esi + 0x8]
        cmp ecx, ebx
        jz L_45871a
        mov edx, dword ptr [esi + 0x20]
        mov dword ptr [esp + 0x28], 0x3f800000
        cmp edx, ebx
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0x30], 0x0
        jnz L_4581ba
        mov dword ptr [ecx + 0x34], 0x3f800000
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esi + 0x8]
        mov edx, dword ptr [ecx + 0xc4]
        add eax, 0x24
        push eax
        add edx, 0x54
        lea eax, dword ptr [esp + 0x2c]
        push edx
        push eax
        call dword ptr [quat_from_vectors_53c310]
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esi + 0x8]
        add eax, 0x18
        add esp, 0xc
        mov edx, dword ptr [ecx + 0xc4]
        add edx, 0x1c
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        fld dword ptr [esi + 0x38]
        fcomp dword ptr ds:[0x55c634]
        fnstsw ax
        test ah, 0x1
        jnz L_45811d
        fld dword ptr [esi + 0x38]
        fsub dword ptr ds:[0x55c634]
        mov eax, dword ptr [esi]
        fstp dword ptr [esi + 0x38]
        mov ecx, dword ptr [eax + 0xc4]
        fld dword ptr [ecx + 0x34]
        fmul dword ptr ds:[0x55c634]
        fstp dword ptr [esp + 0x10]
        mov edx, dword ptr [eax + 0xc4]
        fld dword ptr [edx + 0x38]
        fmul dword ptr ds:[0x55c634]
        fstp dword ptr [esp + 0x14]
        mov ecx, dword ptr [eax + 0xc4]
        fld dword ptr [ecx + 0x3c]
        fmul dword ptr ds:[0x55c634]
        mov ecx, dword ptr [esi + 0x2c]
        cmp ecx, ebx
        fstp dword ptr [esp + 0x18]
        jz L_458195
        mov eax, dword ptr [eax + 0xc4]
        lea edx, dword ptr [esp + 0x10]
        add eax, 0x1c
        push edx
        push eax
        push ecx
        call dword ptr [node_add_pos_pair_4a46f0]
        add esp, 0xc
        jmp L_458195
    L_45811d:
        mov ecx, dword ptr [esi + 0x2c]
        cmp ecx, ebx
        jz L_458195
        mov edx, dword ptr [esi]
        mov ecx, dword ptr [ecx + 0x20]
        add ecx, 0x8
        mov eax, dword ptr [edx + 0xc4]
        fld dword ptr [eax + 0x34]
        fmul dword ptr ds:[0x55c634]
        add eax, 0x1c
        fstp dword ptr [esp + 0x10]
        fld dword ptr [eax + 0x1c]
        fmul dword ptr ds:[0x55c634]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [eax + 0x20]
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        fmul dword ptr ds:[0x55c634]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [esp + 0x10]
        mov edx, dword ptr [ecx + 0x20]
        mov ecx, dword ptr [esp + 0x14]
        add edx, 0x14
        fstp dword ptr [esp + 0x18]
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
        mov eax, dword ptr [esi + 0x2c]
        mov ecx, dword ptr [eax + 0x20]
        mov edx, dword ptr [eax + 0x3c]
        mov dword ptr [ecx + 0x20], edx
    L_458195:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, ebx
        jz L_45871a
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0xc4]
        add edx, 0x1c
        push edx
        push eax
        call dword ptr [copy3_to_28_53f260]
        add esp, 0x8
        jmp L_45871a
    L_4581ba:
        cmp dword ptr [esi + 0x30], ebx
        jnz L_45871a
        mov edi, 0x1
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esi + 0x30], edi
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x60], 0x0
        mov eax, dword ptr [eax + 0xc4]
        add eax, 0x1c
        push 0x180888
        push ebx
        push 0x3f800000
        mov ecx, dword ptr [eax]
        push 0x41000000
        mov dword ptr [esp + 0x5c], ecx
        lea ecx, dword ptr [esp + 0x5c]
        mov edx, dword ptr [eax + 0x4]
        push 0x41200000
        mov dword ptr [esp + 0x64], edx
        push ecx
        mov eax, dword ptr [eax + 0x8]
        push 0x22
        mov dword ptr [esp + 0x70], eax
        mov dword ptr [esp + 0x80], 0x3f800000
        fld dword ptr [esp + 0x70]
        fadd dword ptr ds:[0x55c380]
        fstp dword ptr [esp + 0x70]
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        lea edx, dword ptr [esp + 0x4c]
        push 0x180888
        push ebx
        push 0x3f800000
        push 0x41700000
        push 0x41700000
        push edx
        push 0x13
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        lea eax, dword ptr [esp + 0x4c]
        push 0x180888
        push ebx
        push 0x3f800000
        push 0x41700000
        push 0x41700000
        push eax
        push 0x13
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        mov eax, dword ptr [esi]
        mov dword ptr [esp + 0xa8], 0xa
        mov dword ptr [esp + 0xb8], 0x8ce
        mov dword ptr [esp + 0x90], 0x3
        mov dword ptr [esp + 0x8c], ebp
        fld dword ptr [eax + 0x88]
        fadd st, st
        add eax, 0x20
        fstp dword ptr [esp + 0x94]
        fld dword ptr [eax + 0x68]
        fmul dword ptr ds:[0x55c340]
        mov dword ptr [esp + 0x98], 0x3f333333
        mov dword ptr [esp + 0xa4], 0x3f333333
        mov dword ptr [esp + 0xb0], 0x41c80000
        mov dword ptr [esp + 0xb4], 0x0
        mov dword ptr [esp + 0xac], 0x40000000
        fstp dword ptr [esp + 0xa0]
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0xcc], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0xd0], edx
        mov eax, dword ptr [eax + 0x8]
        mov edx, dword ptr [esi + 0x40]
        mov dword ptr [esp + 0xd4], eax
        fld dword ptr [esp + 0xd4]
        fadd dword ptr ds:[0x55c354]
        lea ecx, dword ptr [esp + 0x8c]
        push 0x2
        push ecx
        push edx
        fstp dword ptr [esp + 0xe0]
        call dword ptr [pow_slot_set_first_free_4587e0]
        mov eax, dword ptr [esi]
        mov dword ptr [esp + 0xb4], 0x14
        add eax, 0x20
        mov dword ptr [esp + 0xc4], 0x8
        mov dword ptr [esp + 0xbc], 0x41200000
        mov dword ptr [esp + 0xc0], 0x0
        mov dword ptr [esp + 0xb8], 0x3f800000
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0xd8], ecx
        lea ecx, dword ptr [esp + 0x98]
        mov edx, dword ptr [eax + 0x4]
        push 0x2
        mov dword ptr [esp + 0xe0], edx
        mov edx, dword ptr [esi + 0x40]
        mov eax, dword ptr [eax + 0x8]
        push ecx
        mov dword ptr [esp + 0xe8], eax
        push edx
        fld dword ptr [esp + 0xec]
        fadd dword ptr ds:[0x55c358]
        fstp dword ptr [esp + 0xec]
        call dword ptr [pow_slot_set_first_free_4587e0]
        mov esi, dword ptr [esi]
        mov dword ptr [esp + 0x110], edi
        mov dword ptr [esp + 0x10c], 0x40400000
        mov dword ptr [esp + 0x108], 0x3f800000
        mov dword ptr [esp + 0x114], 0x43480000
        mov dword ptr [esp + 0x118], 0x32
        fld dword ptr [esi + 0x20]
        fstp dword ptr [esp + 0xfc]
        fld dword ptr [esi + 0x24]
        add esp, 0x38
        lea eax, dword ptr [esp + 0xc4]
        fstp dword ptr [esp + 0xc8]
        fld dword ptr [esi + 0x28]
        push ebx
        push eax
        fstp dword ptr [esp + 0xd4]
        push 0x637
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_45871a
    L_45846d:
        cmp eax, 0x23c
        ja L_45867b
        jz L_458582
        sub eax, 0x216
        jz L_458566
        sub eax, 0x25
        jnz L_45871a
        mov ebp, dword ptr [esp + 0x100]
        lea ecx, dword ptr [esi + 0x44]
        lea edi, dword ptr [esi + 0x14]
        push ebx
        mov edx, dword ptr [ebp + 0x4]
        mov eax, dword ptr [ebp]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [ebp + 0x8]
        mov dword ptr [esi + 0x10], edx
        mov edx, dword ptr [eax + 0x10]
        push edi
        push ecx
        push eax
        mov dword ptr [esi + 0xc], edx
        call dword ptr [locator_resolve_checked_42d5d0]
        mov ecx, dword ptr [edi + 0x4]
        mov eax, dword ptr [edi]
        mov edx, dword ptr [edi + 0x8]
        mov dword ptr [esp + 0x24], ecx
        mov ecx, dword ptr [esi]
        mov dword ptr [esp + 0x20], eax
        lea eax, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x28], edx
        mov edx, dword ptr [ecx + 0xc8]
        push ebx
        push eax
        push 0x15
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x20
        call dword ptr [global_5b7b3c_get]
        mov ecx, dword ptr [ebp + 0xc]
        lea edx, dword ptr [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        lea ecx, dword ptr [eax + edx*4]
        cmp ecx, ebx
        jz L_45853c
        mov edx, dword ptr [esi]
        fld dword ptr [edx + 0x90]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_45853c
        fld dword ptr [ecx + 0x48]
        fdiv dword ptr [edx + 0x90]
        push ebx
        push ebx
        fmul dword ptr ds:[0x55c630]
        fmul dword ptr ds:[0x55c3e8]
        call dword ptr [__ftol]
        push eax
        mov eax, dword ptr [esp + 0x100]
        push eax
        jmp L_45854b
    L_45853c:
        mov ecx, dword ptr [esp + 0xf4]
        push ebx
        push ebx
        push 0x1f40
        push ecx
    L_45854b:
        call dword ptr [timer_ms_add_e0_537530]
        mov dword ptr [esi + 0x28], eax
        mov eax, dword ptr [esi + 0x3c]
        add esp, 0x10
        cmp eax, ebx
        jnz L_458663
        jmp L_45863c
    L_458566:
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
        add esp, 0xe0
        ret
    L_458582:
        mov edx, dword ptr [esi + 0x4]
        mov dword ptr [esi + 0x44], 0xffffffff
        or edx, 0x1
        push ebx
        mov dword ptr [esi + 0x4], edx
        mov eax, dword ptr [edi + 0x8]
        mov dword ptr [esi + 0x10], eax
        mov ecx, dword ptr [edi + 0x10]
        lea eax, dword ptr [esi + 0x14]
        mov ebp, dword ptr [ecx]
        mov edx, eax
        push eax
        push 0x15
        mov dword ptr [edx], ebp
        mov ebp, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], ebp
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esi + 0xc], ebx
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0xc8]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        call dword ptr [global_5b7b3c_get]
        mov ecx, dword ptr [edi + 0xc]
        lea edx, dword ptr [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        lea ecx, dword ptr [eax + edx*4]
        cmp ecx, ebx
        jz L_45861b
        mov edx, dword ptr [esi]
        fld dword ptr [edx + 0x90]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_45861b
        fld dword ptr [ecx + 0x48]
        fdiv dword ptr [edx + 0x90]
        push ebx
        push ebx
        fmul dword ptr ds:[0x55c630]
        fmul dword ptr ds:[0x55c3e8]
        call dword ptr [__ftol]
        push eax
        mov eax, dword ptr [esp + 0x100]
        push eax
        jmp L_45862a
    L_45861b:
        mov ecx, dword ptr [esp + 0xf4]
        push ebx
        push ebx
        push 0x1f40
        push ecx
    L_45862a:
        call dword ptr [timer_ms_add_e0_537530]
        mov dword ptr [esi + 0x28], eax
        mov eax, dword ptr [esi + 0x3c]
        add esp, 0x10
        cmp eax, ebx
        jnz L_458663
    L_45863c:
        mov edx, dword ptr [esi]
        push ebx
        push 0x1
        push -0x78
        mov eax, dword ptr [edx + 0xc4]
        push 0x41200000
        add eax, 0x1c
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [light_entry_add_53ed30]
        add esp, 0x18
        mov dword ptr [esi + 0x3c], eax
    L_458663:
        mov ecx, dword ptr [esi]
        add ecx, 0x20
        push ecx
        push 0x2bb
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        jmp L_45871a
    L_45867b:
        cmp eax, 0x24f
        jz L_45875f
        cmp eax, 0x426
        jnz L_45871a
        xor ecx, ecx
        cmp edi, ebx
        jnz L_45869e
        mov ecx, dword ptr [esp + 0x104]
    L_45869e:
        mov edx, dword ptr [esi + 0x4]
        mov eax, dword ptr [esi]
        or edx, 0x8
        cmp ecx, ebx
        mov dword ptr [esi + 0x4], edx
        mov edx, dword ptr [eax + 0xc4]
        fld dword ptr [edx + 0x54]
        fmul dword ptr ds:[0x55c3a4]
        fstp dword ptr [esi + 0x48]
        mov edx, dword ptr [eax + 0xc4]
        fld dword ptr [edx + 0x58]
        fmul dword ptr ds:[0x55c3a4]
        mov dword ptr [esi + 0x50], ebx
        fstp dword ptr [esi + 0x4c]
        fld dword ptr [eax + 0x20]
        fadd dword ptr [esi + 0x48]
        fstp dword ptr [esi + 0x48]
        fld dword ptr [eax + 0x24]
        fadd dword ptr [esi + 0x4c]
        fstp dword ptr [esi + 0x4c]
        fld dword ptr [eax + 0x28]
        fadd dword ptr ds:[0x55c52c]
        fstp dword ptr [esi + 0x50]
        jz L_458704
        mov eax, dword ptr [ecx]
        add esi, 0x54
        mov dword ptr [esi], eax
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [esi + 0x4], edx
        mov eax, dword ptr [ecx + 0x8]
        jmp L_458717
    L_458704:
        add edi, 0x10
        add esi, 0x54
        mov ecx, dword ptr [edi]
        mov dword ptr [esi], ecx
        mov edx, dword ptr [edi + 0x4]
        mov dword ptr [esi + 0x4], edx
        mov eax, dword ptr [edi + 0x8]
    L_458717:
        mov dword ptr [esi + 0x8], eax
    L_45871a:
        mov edx, dword ptr [esp + 0xfc]
        mov eax, dword ptr [esp + 0x100]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x110]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esp + 0x104]
        push eax
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0x104]
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xe0
        ret
    L_45875f:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0xe0
        ret
    }
}
RE_HOOK(0x4577f0, entry_af_message_4577f0, "81 ec e0 00 00 00");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_45.cpp, table_entry_ea_455450).
// Ruft u. a. bt_log, sample_stop_4f4c70, send_122_49ab00, list_first; Texte "[Airstrike_Destroying]_..._D",
// "Export/Pows/grenade.pow"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt
// und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x459ea0
__declspec(naked) int __cdecl fn_459ea0() {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0x84
        mov ecx, dword ptr [eax + 0x2c]
        mov eax, dword ptr [esp + 0x90]
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [ecx + 0x8]
        mov ecx, dword ptr [esp + 0xa0]
        cmp eax, 0x213
        push edi
        ja L_45a736
        cmp eax, 0x213
        jz L_459fb5
        dec eax
        jz L_459f55
        dec eax
        jnz L_45a7b4
        push 0x5652bc
        call dword ptr [bt_log]
        add esp, 0x4
        lea edi, dword ptr [esi + 0x1a8]
        mov ebx, 0x5
    L_459efa:
        mov edx, dword ptr [edi]
        push edx
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        add edi, 0x4
        dec ebx
        jnz L_459efa
        call dword ptr [send_122_49ab00]
        mov ebx, eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_45a7b4
    L_459f28:
        mov edi, dword ptr [eax + 0x8]
        push eax
        push ebx
        call dword ptr [list_move_back_14_497300]
        push edi
        call dword ptr [spw_object_free_53f970]
        push edi
        call dword ptr [node_recycle_by_key_511d90]
        mov ecx, dword ptr [esi]
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x14
        test eax, eax
        jnz L_459f28
        jmp L_45a7b4
    L_459f55:
        lea edx, dword ptr [esi + 0x8]
        push 0x40400000
        push edx
        mov dword ptr [esi], ecx
        call dword ptr [sub_402450]
        push eax
        push 0x561350
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea eax, dword ptr [esi + 0x4]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x5652a0
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea eax, dword ptr [esi + 0x108]
        mov ecx, 0x5
        xor edx, edx
    L_459f9c:
        mov dword ptr [eax - 0x14], edx
        mov dword ptr [eax], edx
        mov dword ptr [eax + 0x8c], edx
        add eax, 0x4
        dec ecx
        jnz L_459f9c
        mov dword ptr [esi + 0x2c], edx
        jmp L_45a7b4
    L_459fb5:
        mov eax, dword ptr [esi + 0x2c]
        test eax, eax
        jz L_45a7b4
        call dword ptr [frame_seconds_avg]
        mov eax, dword ptr [esi + 0x40]
        mov ebp, 0x40
        fstp dword ptr [esp + 0x28]
        test eax, eax
        jnz L_45a434
        fld dword ptr [esp + 0x28]
        fadd dword ptr [esi + 0x34]
        fst dword ptr [esi + 0x34]
        fcomp dword ptr [esi + 0x3c]
        fnstsw ax
        test ah, 0x41
        jnz L_45a00b
        mov eax, dword ptr [esi + 0xe8]
        test eax, eax
        jnz L_45a00b
        mov dword ptr [esi + 0xe8], 0x1
        mov dword ptr [esi + 0xec], 0x0
    L_45a00b:
        mov eax, dword ptr [esi + 0xe8]
        xor ebx, ebx
        cmp eax, ebx
        jz L_45a06d
        fld dword ptr [esp + 0x28]
        fadd dword ptr [esi + 0xec]
        fst dword ptr [esi + 0xec]
        fcomp dword ptr ds:[0x55c360]
        fnstsw ax
        test ah, 0x41
        jnz L_45a06d
        mov dword ptr [esi + 0xec], ebx
        lea edi, dword ptr [esi + 0x194]
    L_45a040:
        mov eax, dword ptr [edi]
        cmp eax, 0x5
        jnc L_45a064
        push eax
        push ebx
        push esi
        call dword ptr [slot_effect_spawn_45a880]
        mov ecx, dword ptr [edi]
        add esp, 0xc
        inc ecx
        mov dword ptr [edi], ecx
        mov eax, dword ptr [esi + 0xf0]
        inc eax
        mov dword ptr [esi + 0xf0], eax
    L_45a064:
        inc ebx
        add edi, 0x4
        cmp ebx, 0x5
        jc L_45a040
    L_45a06d:
        fld dword ptr [esi + 0x34]
        fcomp dword ptr [esi + 0x38]
        fnstsw ax
        test ah, 0x41
        jnz L_45a0a0
        mov dword ptr [esi + 0x40], 0x1
        lea ecx, dword ptr [esi + 0xf4]
        mov edx, 0x5
    L_45a08c:
        mov eax, dword ptr [ecx]
        test eax, eax
        jz L_45a095
        or dword ptr [eax + 0xc], ebp
    L_45a095:
        add ecx, 0x4
        dec edx
        jnz L_45a08c
        jmp L_45a434
    L_45a0a0:
        lea ebp, dword ptr [esi + 0xf4]
        lea edi, dword ptr [esi + 0x160]
        mov dword ptr [esp + 0x10], 0x5
    L_45a0b4:
        cmp dword ptr [ebp], 0x0
        jz L_45a1e0
        fld dword ptr [esi + 0x1c]
        fmul dword ptr ds:[0x55c3bc]
        fld dword ptr [esi + 0x20]
        fmul dword ptr ds:[0x55c3bc]
        lea ebx, dword ptr [edi - 0x44]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esi + 0x24]
        fmul dword ptr ds:[0x55c3bc]
        fstp dword ptr [esp + 0x20]
        fadd dword ptr [ebx]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [edi - 0x40]
        mov ecx, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x34], ecx
        lea ecx, dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x20]
        fadd dword ptr [edi - 0x3c]
        mov edx, dword ptr [esp + 0x1c]
        push ecx
        mov dword ptr [esp + 0x3c], edx
        fstp dword ptr [esp + 0x24]
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x40], eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [grid_tri_height_544540]
        add esp, 0x8
        test eax, eax
        jz L_45a17a
        fld dword ptr [esp + 0x3c]
        fadd dword ptr ds:[0x55c4c4]
        fcom dword ptr [esi + 0x28]
        fnstsw ax
        test ah, 0x41
        jnz L_45a148
        fstp dword ptr [esi + 0x28]
        jmp L_45a14a
    L_45a148:
        fstp st
    L_45a14a:
        fld dword ptr [edi - 0x3c]
        fcomp dword ptr [esi + 0x28]
        fnstsw ax
        test ah, 0x1
        jz L_45a17a
        fld dword ptr [edi]
        fcomp dword ptr ds:[0x55c4c4]
        fnstsw ax
        test ah, 0x1
        jz L_45a180
        fld dword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x28]
        fmul dword ptr ds:[0x55c66c]
        fadd dword ptr [edi]
        fstp dword ptr [edi]
        jmp L_45a180
    L_45a17a:
        mov dword ptr [edi], 0x0
    L_45a180:
        fld dword ptr [esp + 0x28]
        fmul dword ptr [edi - 0x8]
        mov eax, ebx
        fadd dword ptr [ebx]
        fstp dword ptr [ebx]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [edi - 0x4]
        fadd dword ptr [edi - 0x40]
        fstp dword ptr [edi - 0x40]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [edi]
        fadd dword ptr [edi - 0x3c]
        fstp dword ptr [edi - 0x3c]
        mov edx, dword ptr [ebp]
        mov ecx, dword ptr [eax]
        add edx, 0x18
        mov dword ptr [edx], ecx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [edx + 0x8], eax
        mov ecx, dword ptr [ebp + 0x14]
        mov edx, dword ptr [ebp]
        push ecx
        push edx
        call dword ptr [cast_vector_from_quat_4704a0]
        mov eax, dword ptr [ebp + 0xb4]
        add esp, 0x8
        test eax, eax
        jl L_45a1e0
        push ebx
        push eax
        call dword ptr [sound_set_entry_vec3_4f55d0]
        add esp, 0x8
    L_45a1e0:
        mov eax, dword ptr [esp + 0x10]
        add ebp, 0x4
        add edi, 0xc
        dec eax
        mov dword ptr [esp + 0x10], eax
        jnz L_45a0b4
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x6c]
        fcom dword ptr ds:[0x55c388]
        fst dword ptr [esi + 0x6c]
        fnstsw ax
        test ah, 0x1
        jnz L_45a30a
        fsub dword ptr ds:[0x55c388]
        lea ebx, dword ptr [esi + 0x44]
        lea eax, dword ptr [esi + 0xf4]
        mov dword ptr [esp + 0x24], ebx
        lea edi, dword ptr [esi + 0x15c]
        mov dword ptr [esp + 0x10], eax
        mov dword ptr [esp + 0x14], 0x5
        fstp dword ptr [esi + 0x6c]
    L_45a239:
        cmp dword ptr [eax], 0x0
        jz L_45a2dd
        fld dword ptr [edi - 0x4]
        fmul dword ptr ds:[0x55c388]
        mov ebp, 0x2
        fstp dword ptr [esp + 0x34]
        fld dword ptr [edi]
        fmul dword ptr ds:[0x55c388]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [edi + 0x4]
        fmul dword ptr ds:[0x55c388]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [edi - 0xec]
        fadd dword ptr [edi - 0x40]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [edi - 0xe8]
        fadd dword ptr [edi - 0x3c]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [edi - 0xe4]
        fadd dword ptr [edi - 0x38]
        fstp dword ptr [esp + 0x20]
    L_45a294:
        mov eax, dword ptr [ebx]
        test eax, eax
        jz L_45a2ad
        lea ecx, dword ptr [esp + 0x34]
        lea edx, dword ptr [esp + 0x18]
        push ecx
        push edx
        push eax
        call dword ptr [node_add_pos_pair_4a46f0]
        add esp, 0xc
    L_45a2ad:
        fld dword ptr [esp + 0x18]
        fadd dword ptr [edi - 0xb0]
        add ebx, 0x4
        dec ebp
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [edi - 0xac]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x20]
        fadd dword ptr [edi - 0xa8]
        fstp dword ptr [esp + 0x20]
        jnz L_45a294
    L_45a2dd:
        mov eax, dword ptr [esp + 0x10]
        mov ebx, dword ptr [esp + 0x24]
        mov ecx, dword ptr [esp + 0x14]
        add eax, 0x4
        add edi, 0xc
        add ebx, 0x8
        dec ecx
        mov dword ptr [esp + 0x10], eax
        mov dword ptr [esp + 0x24], ebx
        mov dword ptr [esp + 0x14], ecx
        jnz L_45a239
        jmp L_45a434
    L_45a30a:
        lea eax, dword ptr [esi + 0x44]
        lea ecx, dword ptr [esi + 0xf4]
        mov dword ptr [esp + 0x14], eax
        lea eax, dword ptr [esi + 0x15c]
        fstp st
        mov dword ptr [esp + 0x24], ecx
        mov dword ptr [esp + 0x2c], 0x5
    L_45a32b:
        cmp dword ptr [ecx], 0x0
        jz L_45a40c
        fld dword ptr [eax - 0x4]
        fmul dword ptr ds:[0x55c388]
        mov ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x10], 0x2
        fstp dword ptr [esp + 0x34]
        fld dword ptr [eax]
        fmul dword ptr ds:[0x55c388]
        mov ebx, dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [eax + 0x4]
        fmul dword ptr ds:[0x55c388]
        mov edi, dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [eax - 0xec]
        fadd dword ptr [eax - 0x40]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [eax - 0xe8]
        fadd dword ptr [eax - 0x3c]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [eax - 0xe4]
        fadd dword ptr [eax - 0x38]
        fstp dword ptr [esp + 0x20]
    L_45a395:
        mov edx, dword ptr [ecx]
        test edx, edx
        jz L_45a3d4
        mov edx, dword ptr [edx + 0x20]
        mov ebp, dword ptr [esp + 0x18]
        add edx, 0x8
        mov dword ptr [edx], ebp
        mov ebp, dword ptr [esp + 0x1c]
        mov dword ptr [edx + 0x4], ebp
        mov ebp, dword ptr [esp + 0x20]
        mov dword ptr [edx + 0x8], ebp
        mov edx, dword ptr [ecx]
        mov ebp, dword ptr [esp + 0x3c]
        mov edx, dword ptr [edx + 0x20]
        add edx, 0x14
        mov dword ptr [edx], ebx
        mov dword ptr [edx + 0x4], edi
        mov dword ptr [edx + 0x8], ebp
        mov edx, dword ptr [ecx]
        mov ebp, dword ptr [edx + 0x20]
        mov edx, dword ptr [edx + 0x3c]
        mov dword ptr [ebp + 0x20], edx
    L_45a3d4:
        fld dword ptr [esp + 0x18]
        fadd dword ptr [eax - 0xb0]
        mov edx, dword ptr [esp + 0x10]
        add ecx, 0x4
        dec edx
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [eax - 0xac]
        mov dword ptr [esp + 0x10], edx
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x20]
        fadd dword ptr [eax - 0xa8]
        fstp dword ptr [esp + 0x20]
        jnz L_45a395
    L_45a40c:
        mov ecx, dword ptr [esp + 0x24]
        mov edi, dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x2c]
        add ecx, 0x4
        add eax, 0xc
        add edi, 0x8
        dec edx
        mov dword ptr [esp + 0x24], ecx
        mov dword ptr [esp + 0x14], edi
        mov dword ptr [esp + 0x2c], edx
        jnz L_45a32b
    L_45a434:
        lea eax, dword ptr [esi + 0x4dc]
        lea edi, dword ptr [esi + 0x220]
        mov dword ptr [esp + 0x10], eax
        lea eax, dword ptr [esi + 0x194]
        mov dword ptr [esp + 0x14], 0x2e
        mov dword ptr [esp + 0x4c], edi
        mov dword ptr [esp + 0x24], eax
    L_45a45a:
        mov ecx, dword ptr [eax]
        xor ebp, ebp
        test ecx, ecx
        mov dword ptr [esp + 0x30], ebp
        jbe L_45a6c0
        mov ecx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x2c], ecx
    L_45a476:
        mov edx, dword ptr [esp + 0x2c]
        cmp dword ptr [edx], 0x0
        jnz L_45a69f
        mov ecx, dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x28]
        fmul dword ptr ds:[0x55c464]
        lea eax, dword ptr [ecx + ebp*1 + 0x19]
        lea eax, dword ptr [eax + eax*2]
        fsubr dword ptr [esi + eax*4]
        lea eax, dword ptr [esi + eax*4]
        fst dword ptr [eax]
        fmul dword ptr [esp + 0x28]
        lea eax, dword ptr [ecx + ebp*1]
        lea edx, dword ptr [eax + eax*2]
        fadd dword ptr [esi + edx*4]
        lea eax, dword ptr [esi + edx*4]
        lea edx, dword ptr [ecx + ebp*1]
        lea ebx, dword ptr [esi + edx*4 + 0x104]
        fstp dword ptr [eax]
        mov edx, dword ptr [ebx]
        test edx, edx
        jz L_45a4df
        mov ecx, edi
        add edx, 0x18
        mov ebp, dword ptr [ecx]
        mov dword ptr [edx], ebp
        mov ebp, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], ebp
        mov ebp, dword ptr [esp + 0x30]
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        mov ecx, dword ptr [esp + 0x14]
    L_45a4df:
        fld dword ptr [eax]
        add ecx, ebp
        fcomp dword ptr [esi + ecx*4 + 0x3c0]
        fnstsw ax
        test ah, 0x1
        jz L_45a69f
        mov eax, dword ptr [esi + 0xc]
        push eax
        mov dword ptr [esp + 0x38], eax
        call dword ptr [send_11a_49ad60]
        mov edx, edi
        mov dword ptr [esp + 0x3c], eax
        add esp, 0x4
        mov dword ptr [esp + 0x48], esi
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x3c], eax
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [edx + 0x4]
        push 0x0
        mov dword ptr [esp + 0x44], ecx
        push 0x400000
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x4c], edx
        mov ecx, dword ptr [eax + 0x88]
        push ecx
        push edi
        push 0x0
        call dword ptr [global_5b7ff4_get]
        lea edx, dword ptr [esp + 0x48]
        push eax
        push edx
        push 0x45b060
        call dword ptr [grid_visit_cells_4a6e40]
        mov eax, dword ptr [ebx]
        add esp, 0x20
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x40
        mov dword ptr [eax + 0xc], ecx
        mov eax, dword ptr [esp + 0x2c]
        mov dword ptr [eax], 0x1
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x7
        idiv ecx
        cmp edx, 0x5
        ja L_45a5ac
        cmp edx, 0
        je L_45a57c
        cmp edx, 1
        je L_45a584
        cmp edx, 2
        je L_45a58c
        cmp edx, 3
        je L_45a594
        cmp edx, 4
        je L_45a59c
        cmp edx, 5
        je L_45a5a4
        int 3  // Sprungtabelle 0x45a7fc (6 Einträge), edx vorher geprüft
    L_45a57c:
        push edi
        push 0x2bf
        jmp L_45a5b2
    L_45a584:
        push edi
        push 0x2bc
        jmp L_45a5b2
    L_45a58c:
        push edi
        push 0x2bd
        jmp L_45a5b2
    L_45a594:
        push edi
        push 0x2be
        jmp L_45a5b2
    L_45a59c:
        push edi
        push 0x2e4
        jmp L_45a5b2
    L_45a5a4:
        push edi
        push 0x2e5
        jmp L_45a5b2
    L_45a5ac:
        push edi
        push 0x2e6
    L_45a5b2:
        call dword ptr [sound_play_slot_plain_4f4870]
        mov ecx, dword ptr [esi + 0xf0]
        add esp, 0x8
        dec ecx
        mov dword ptr [esp + 0x50], 0x47
        mov dword ptr [esi + 0xf0], ecx
        mov dword ptr [esp + 0x54], 0x2d
        mov dword ptr [esp + 0x58], 0x2
        mov dword ptr [esp + 0x5c], 0x40e00000
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x64
        mov dword ptr [esp + 0x68], 0x40400000
        idiv ecx
        mov dword ptr [esp + 0x60], 0x3f000000
        mov dword ptr [esp + 0x64], 0x3f800000
        mov dword ptr [esp + 0x30], edx
        mov edx, edi
        fild dword ptr [esp + 0x30]
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x7c], eax
        fmul dword ptr ds:[0x55c370]
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x80], ecx
        fadd dword ptr ds:[0x55c30c]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x84], edx
        fmul dword ptr [esp + 0x5c]
        fstp dword ptr [esp + 0x5c]
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x64
        push 0x0
        idiv ecx
        mov dword ptr [esp + 0x78], 0x41a00000
        mov dword ptr [esp + 0x7c], 0x3f000000
        mov dword ptr [esp + 0x34], edx
        lea edx, dword ptr [esp + 0x54]
        fild dword ptr [esp + 0x34]
        push edx
        push 0x1c13
        fmul dword ptr ds:[0x55c370]
        fadd dword ptr ds:[0x55c30c]
        fadd st, st
        fadd dword ptr [esp + 0x90]
        fstp dword ptr [esp + 0x90]
        call dword ptr [global_5b7ef8_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_45a69f:
        mov eax, dword ptr [esp + 0x24]
        mov edx, dword ptr [esp + 0x2c]
        inc ebp
        add edi, 0xc
        mov ecx, dword ptr [eax]
        add edx, 0x4
        cmp ebp, ecx
        mov dword ptr [esp + 0x30], ebp
        mov dword ptr [esp + 0x2c], edx
        jc L_45a476
    L_45a6c0:
        mov ecx, dword ptr [esp + 0x10]
        mov edi, dword ptr [esp + 0x4c]
        add ecx, 0x14
        add eax, 0x4
        mov dword ptr [esp + 0x10], ecx
        mov ecx, dword ptr [esp + 0x14]
        add ecx, 0x5
        add edi, 0x3c
        cmp ecx, 0x47
        mov dword ptr [esp + 0x24], eax
        mov dword ptr [esp + 0x4c], edi
        mov dword ptr [esp + 0x14], ecx
        jc L_45a45a
        mov eax, dword ptr [esi + 0xf0]
        test eax, eax
        jnz L_45a7b4
        mov eax, dword ptr [esi + 0x40]
        test eax, eax
        jz L_45a7b4
        mov eax, dword ptr [esi + 0x30]
        test eax, eax
        jnz L_45a7b4
        mov ecx, dword ptr [esi]
        push 0x0
        push ecx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        mov dword ptr [esi + 0x30], 0x1
        jmp L_45a7b4
    L_45a736:
        cmp eax, 0x23c
        jnz L_45a7b4
        mov edx, dword ptr [esp + 0xa8]
        lea eax, dword ptr [esi + 0x10]
        mov dword ptr [esi + 0xc], edx
        mov edx, dword ptr [ecx]
        mov dword ptr [eax], edx
        xor edi, edi
        mov edx, dword ptr [ecx + 0x4]
        lea ebx, dword ptr [esi + 0x4dc]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esi + 0x34], edi
        mov dword ptr [eax + 0x8], ecx
        mov dword ptr [esi + 0x38], 0x419b0000
        mov dword ptr [esi + 0x3c], 0x415c0000
        mov dword ptr [esi + 0xe8], edi
        mov dword ptr [esi + 0x40], edi
        mov dword ptr [esi + 0xf0], edi
        mov dword ptr [esi + 0x30], edi
        mov dword ptr [esi + 0x2c], 0x1
    L_45a78c:
        push edi
        push esi
        call dword ptr [slot_spawn_effects_45aa20]
        mov eax, ebx
        mov edx, 0x1
        add esp, 0x8
        inc edi
        mov dword ptr [eax], edx
        add ebx, 0x14
        cmp edi, 0x5
        mov dword ptr [eax + 0x4], edx
        mov dword ptr [eax + 0x8], edx
        mov dword ptr [eax + 0xc], edx
        mov dword ptr [eax + 0x10], edx
        jc L_45a78c
    L_45a7b4:
        mov edx, dword ptr [esp + 0xa0]
        mov eax, dword ptr [esp + 0xa4]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0xb4]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esp + 0xa8]
        push eax
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0xa8]
        push ecx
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
RE_HOOK(0x459ea0, fn_459ea0, "8b 44 24 04 81 ec 84 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0xa8 (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. node_move_children_and_requeue_53f1f0, send_122_49ab00, list_first, list_move_back_14_497300;
// 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen
// die Exe verglichen).
// FUNCTION: STTA 0x45bb50
__declspec(naked) int __cdecl entry_a8_message_45bb50(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x34
        push ebx
        mov ebx, dword ptr [esp + 0x44]
        push ebp
        mov ebp, dword ptr [esp + 0x40]
        push esi
        cmp ebx, 0x216
        mov eax, dword ptr [ebp + 0x2c]
        push edi
        mov esi, dword ptr [eax + 0x8]
        ja L_45be1b
        jz L_45bdf4
        cmp ebx, 0x10
        ja L_45bd52
        jz L_45bd27
        mov eax, ebx
        dec eax
        jz L_45bc21
        dec eax
        jnz L_45bbf6
        mov eax, dword ptr [esi + 0x2c]
        test eax, eax
        jz L_45bba9
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
        mov dword ptr [esi + 0x2c], 0x0
    L_45bba9:
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [esi]
        mov ebx, eax
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_45bbe4
    L_45bbc2:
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
        test eax, eax
        jnz L_45bbc2
    L_45bbe4:
        add esi, 0x10
        push 0x1
        push esi
        call dword ptr [free_array_4588f0]
        mov ebx, dword ptr [esp + 0x58]
        add esp, 0x8
    L_45bbf6:
        mov eax, dword ptr [esp + 0x54]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x64]
        mov edx, esp
        mov dword ptr [edx], ebx
        mov dword ptr [edx + 0x4], eax
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x58]
        push edx
        push ebp
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
    L_45bc19:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x34
        ret
    L_45bc21:
        mov eax, dword ptr [esp + 0x58]
        mov ecx, dword ptr [esp + 0x54]
        mov dword ptr [esi], ecx
        add ecx, 0x20
        lea edx, dword ptr [eax + 0x8]
        push ebp
        push eax
        push esi
        mov edi, dword ptr [edx]
        mov dword ptr [ecx], edi
        mov edi, dword ptr [edx + 0x4]
        mov dword ptr [ecx + 0x4], edi
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [ecx + 0x8], edx
        call dword ptr [cherry_explosion_create_45c120]
        push esi
        mov dword ptr [esi + 0x14], 0x0
        call dword ptr [cherry_bomber_effect_45bfd0]
        push ebp
        push esi
        call dword ptr [pow_slot_add_45bef0]
        push esi
        call dword ptr [grid_visit_cb_45ba30_45c0e0]
        mov eax, dword ptr [esi]
        add esp, 0x1c
        mov dword ptr [esp + 0x34], eax
        add eax, 0x20
        mov dword ptr [esp + 0x38], 0x40a00000
        mov dword ptr [esp + 0x3c], 0x41200000
        mov dword ptr [esp + 0x40], 0x3ecccccd
        mov dword ptr [esp + 0x1c], 0x0
        mov dword ptr [esp + 0x20], 0x0
        mov dword ptr [esp + 0x24], 0xbf800000
        mov ecx, dword ptr [eax]
        mov edi, 0xa
        mov dword ptr [esp + 0x10], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x14], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x28], 0x0
        mov dword ptr [esp + 0x18], eax
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0x30], 0x3f800000
    L_45bcd0:
        lea ecx, dword ptr [esp + 0x10]
        push 0x0
        push ecx
        push 0x1c13
        call dword ptr [field260_of_dispatch_122_49ab20]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        dec edi
        jnz L_45bcd0
        mov edx, dword ptr [esi]
        push 0x0
        push 0x1
        push 0xff0000ff
        add edx, 0x20
        push 0x40e00000
        push edx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [light_entry_add_53ed30]
        mov dword ptr [esi + 0x2c], eax
        mov eax, dword ptr [esi]
        add eax, 0x20
        push eax
        push 0x27f
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x20
        jmp L_45bbf6
    L_45bd27:
        mov eax, dword ptr [esp + 0x54]
        test eax, eax
        jz L_45bbf6
        mov ecx, eax
        cmp dword ptr [ecx + 0x10], 0x3
        jnz L_45bbf6
        mov edx, dword ptr [esi + 0x10]
        push 0x1
        push edx
        call dword ptr [pow_slots_call_459260_458870]
        add esp, 0x8
        jmp L_45bbf6
    L_45bd52:
        cmp ebx, 0x213
        jnz L_45bbf6
        mov eax, dword ptr [esi + 0x10]
        push 0x1
        push eax
        call dword ptr [pow_slots_call_458ff0_458830]
        mov eax, dword ptr [esi + 0x14]
        add esp, 0x8
        test eax, eax
        jz L_45bbf6
        mov eax, dword ptr [esi + 0x2c]
        test eax, eax
        jz L_45bd8e
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
        mov dword ptr [esi + 0x2c], 0x0
    L_45bd8e:
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c4c4]
        fsubr dword ptr [esi + 0x18]
        fst dword ptr [esi + 0x18]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_45bdc9
        mov ecx, dword ptr [esi]
        push 0x0
        push ecx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_45bbf6
    L_45bdc9:
        mov eax, 0x128
    L_45bdce:
        fld dword ptr [esi + eax*1 - 0x10c]
        fmul dword ptr [esi + 0x18]
        mov edx, dword ptr [esi + 0x4]
        add eax, 0x4
        cmp eax, 0x138
        fmul dword ptr ds:[0x55c370]
        fstp dword ptr [eax + edx*1 - 0x4]
        jl L_45bdce
        jmp L_45bbf6
    L_45bdf4:
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jnz L_45be10
    L_45be06:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x34
        ret
    L_45be10:
        mov eax, dword ptr [eax + 0x8]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x34
        ret
    L_45be1b:
        lea eax, dword ptr [ebx - 0x23f]
        cmp eax, 0x10
        ja L_45bbf6
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_45bed0]
        cmp ecx, 0
        je L_45be39
        cmp ecx, 1
        je L_45be06
        cmp ecx, 2
        je L_45beb2
        cmp ecx, 3
        je L_45bbf6
        int 3  // Sprungtabelle 0x45bec0 (4 Einträge), ecx vorher geprüft
    L_45be39:
        call dword ptr [send_122_49ab00]
        mov esi, dword ptr [esi]
        mov ecx, dword ptr [esi + 0xf8]
        test ecx, ecx
        jz L_45bea5
        test eax, eax
        jz L_45bea5
        mov eax, dword ptr [esp + 0x54]
        fld dword ptr [eax + 0x20]
        fsub dword ptr [ecx + 0x20]
        fld dword ptr [eax + 0x24]
        fsub dword ptr [ecx + 0x24]
        fld dword ptr [eax + 0x28]
        fsub dword ptr [ecx + 0x28]
        fld dword ptr [esi + 0x88]
        fld st(1)
        fmul st, st(2)
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fld st(4)
        fmul st, st(5)
        faddp st(1), st
        fld st(1)
        fmul st, st(2)
        fcompp
        fstp st
        fstp st
        fnstsw ax
        fstp st
        test ah, 0x1
        fstp st
        mov eax, 0x1
        jz L_45bc19
        mov eax, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x34
        ret
    L_45bea5:
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x34
        ret
    L_45beb2:
        pop edi
        pop esi
        pop ebp
        mov eax, 0xd6
        pop ebx
        add esp, 0x34
        ret
    }
}
RE_HOOK(0x45bb50, entry_a8_message_45bb50, "83 ec 34 53 8b 5c 24 44");

// Nachrichtenfunktion des Tabelleneintrags 0xaa (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. target_state_reset_45ca00, node_release_492030, sample_stop_4f4c70, sub_402450; Texte
// "sprites/effects/Cons_lightni", "sprites/effects/Cons_lightni". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt
// und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x45cdd0
__declspec(naked) int __cdecl entry_aa_message_45cdd0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x5c
        push ebx
        mov ebx, dword ptr [esp + 0x6c]
        push ebp
        mov ebp, dword ptr [esp + 0x68]
        push esi
        cmp ebx, 0x23f
        mov eax, dword ptr [ebp + 0x2c]
        push edi
        mov esi, dword ptr [eax + 0x8]
        ja L_45d102
        jz L_45d00d
        cmp ebx, 0x213
        ja L_45cf4d
        jz L_45cee7
        mov eax, ebx
        dec eax
        jz L_45ce7c
        dec eax
        jz L_45ce50
        sub eax, 0xe
        jnz L_45d1b8
        mov ecx, dword ptr [esp + 0x7c]
        mov eax, dword ptr [ecx + 0x10]
        dec eax
        jnz L_45d1b8
        mov eax, dword ptr [esi + 0x30]
        test eax, eax
        jz L_45ce38
        push esi
        call dword ptr [target_state_reset_45ca00]
        add esp, 0x4
    L_45ce38:
        mov edx, dword ptr [esi + 0x4]
        push edx
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x4], 0x0
        jmp L_45d1b8
    L_45ce50:
        mov eax, dword ptr [esi + 0x50]
        push eax
        call dword ptr [sample_stop_4f4c70]
        mov eax, dword ptr [esi + 0x4]
        add esp, 0x4
        test eax, eax
        jz L_45d1b8
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x4], 0x0
        jmp L_45d1b8
    L_45ce7c:
        mov ecx, dword ptr [esp + 0x7c]
        mov dword ptr [esi], ecx
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esi + 0x8]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x565370
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        xor edi, edi
        add esp, 0x10
        mov dword ptr [esi + 0x4], edi
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esi + 0xc]
        push 0x1
        push edx
        mov ebp, dword ptr [ecx + 0x8]
        push 0x565348
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        add esp, 0x10
        lea eax, dword ptr [esi + 0x40]
        mov ecx, 0x4
    L_45ced3:
        mov dword ptr [eax - 0x10], edi
        mov dword ptr [eax], edi
        add eax, 0x4
        dec ecx
        jnz L_45ced3
        mov ebp, dword ptr [esp + 0x70]
        jmp L_45d1b8
    L_45cee7:
        fld dword ptr ds:[0x55c324]
        lea edi, dword ptr [esi + 0x40]
        mov ecx, 0x4
        mov eax, edi
    L_45cef7:
        cmp dword ptr [eax], 0x0
        jz L_45cf02
        fadd dword ptr ds:[0x55c30c]
    L_45cf02:
        add eax, 0x4
        dec ecx
        jnz L_45cef7
        fld dword ptr ds:[0x55c30c]
        fdiv st, st(1)
        mov ebx, 0x4
        fstp dword ptr [esp + 0x10]
        mov ebp, dword ptr [esp + 0x10]
        fstp st
    L_45cf1f:
        mov eax, dword ptr [edi]
        test eax, eax
        jz L_45cf3a
        mov ecx, dword ptr [eax + 0xcc]
        test ecx, ecx
        jz L_45cf3a
        push ebp
        push eax
        push esi
        call dword ptr [dispatch_24d_then_4a5280_45c5c0]
        add esp, 0xc
    L_45cf3a:
        add edi, 0x4
        dec ebx
        jnz L_45cf1f
        mov ebx, dword ptr [esp + 0x78]
        mov ebp, dword ptr [esp + 0x70]
        jmp L_45d1b8
    L_45cf4d:
        mov eax, ebx
        sub eax, 0x216
        jz L_45d123
        sub eax, 0x25
        jnz L_45d1b8
        mov eax, dword ptr [esi + 0x4]
        test eax, eax
        jnz L_45d1b8
        mov eax, dword ptr [esp + 0x7c]
        push eax
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_45d1b8
        mov ecx, dword ptr [esi]
        push 0x0
        push 0x0
        push 0x216
        mov edx, dword ptr [ecx + 0xf8]
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_45d1b8
        lea ecx, dword ptr [esp + 0x70]
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        push edx
        push 0x563c24
        push eax
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_45d1b8
        mov eax, dword ptr [esp + 0x5c]
        mov ecx, dword ptr [esp + 0x60]
        mov edx, dword ptr [esp + 0x64]
        mov dword ptr [esi + 0x24], eax
        mov eax, dword ptr [esi + 0x4]
        mov dword ptr [esi + 0x28], ecx
        test eax, eax
        mov dword ptr [esi + 0x2c], edx
        mov dword ptr [esi + 0x30], edi
        jnz L_45d1b8
        push 0x1
        push 0x1
        push 0x0
        push ebp
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [esi + 0x4], eax
        jmp L_45d1b8
    L_45d00d:
        xor edi, edi
        call dword ptr [send_122_49ab00]
        mov esi, dword ptr [esi]
        mov ecx, dword ptr [esi + 0xf8]
        test ecx, ecx
        jz L_45d0f5
        test eax, eax
        jz L_45d0f5
        mov eax, dword ptr [esp + 0x7c]
        fld dword ptr [eax + 0x20]
        fsub dword ptr [ecx + 0x20]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [eax + 0x24]
        fsub dword ptr [ecx + 0x24]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [eax + 0x28]
        fsub dword ptr [ecx + 0x28]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esi + 0x88]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x18]
        faddp st(1), st
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        faddp st(1), st
        fld st(1)
        fmul st, st(2)
        fcompp
        fnstsw ax
        test ah, 0x1
        fstp st
        jz L_45d084
        mov edi, 0x4
    L_45d084:
        mov eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [esp + 0x18]
        mov edx, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x20], eax
        lea eax, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x24], ecx
        push eax
        mov dword ptr [esp + 0x2c], edx
        call dword ptr [vec3_normalize_53ca50]
        mov eax, dword ptr [esp + 0x84]
        add esp, 0x4
        test eax, eax
        fstp st
        jz L_45d0de
        fld dword ptr [esp + 0x28]
        fmul dword ptr [eax + 0x8]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [eax + 0x4]
        faddp st(1), st
        fld dword ptr [esp + 0x20]
        fmul dword ptr [eax]
        faddp st(1), st
        fcomp qword ptr ds:[0x55c690]
        fnstsw ax
        test ah, 0x1
        jz L_45d0de
        or edi, 0x20
    L_45d0de:
        test edi, edi
        mov eax, 0x1
        jz L_45d1e1
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    L_45d0f5:
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    L_45d102:
        cmp ebx, 0x1413
        ja L_45d143
        jz L_45d13a
        mov eax, ebx
        sub eax, 0x241
        jz L_45d123
        sub eax, 0x4
        jz L_45d12d
        sub eax, 0xa
        jnz L_45d1b8
    L_45d123:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    L_45d12d:
        mov eax, 0xd6
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    L_45d13a:
        mov dword ptr [esi + 0x50], 0xffffffff
        jmp L_45d1b8
    L_45d143:
        mov eax, ebx
        sub eax, 0x1c13
        jz L_45d16c
        dec eax
        jnz L_45d1b8
        lea eax, dword ptr [esi + 0x40]
        mov ecx, 0x4
    L_45d157:
        mov dword ptr [eax - 0x10], 0x0
        mov dword ptr [eax], 0x0
        add eax, 0x4
        dec ecx
        jnz L_45d157
        jmp L_45d1b8
    L_45d16c:
        mov eax, dword ptr [esi + 0x50]
        test eax, eax
        jl L_45d183
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0x50], 0xffffffff
    L_45d183:
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_45d194
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_45d194:
        mov ecx, dword ptr [esi]
        add eax, 0x289
        mov edx, dword ptr [ecx + 0xf8]
        add edx, 0x20
        push edx
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        push ebp
        push eax
        mov dword ptr [esi + 0x50], eax
        call dword ptr [sound_set_entry_value_4f5410]
        add esp, 0x10
    L_45d1b8:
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
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
    L_45d1e1:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    }
}
RE_HOOK(0x45cdd0, entry_aa_message_45cdd0, "83 ec 5c 53 8b 5c 24 6c");

// Nachrichtenfunktion des Tabelleneintrags 0xab (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. send_11a_49ad60, global_5b7ec4_get, input_dispatch, circle_solve_out3_4a5df0; 1 Sprungtabelle
// als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe
// verglichen).
// FUNCTION: STTA 0x45d1f0
__declspec(naked) int __cdecl entry_ab_message_45d1f0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0x58
        mov ecx, dword ptr [eax + 0x2c]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x6c]
        push esi
        mov esi, dword ptr [esp + 0x78]
        push edi
        mov edi, dword ptr [ecx + 0x8]
        cmp ebp, 0x23f
        ja L_45d56b
        cmp ebp, 0x23f
        jz L_45d47f
        cmp ebp, 0x23b
        ja L_45d38b
        jz L_45d26a
        mov eax, ebp
        dec eax
        jz L_45d249
        sub eax, 0x215
        jnz L_45d360
    L_45d23f:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_45d249:
        mov eax, dword ptr [esp + 0x78]
        mov dword ptr [edi], eax
        mov edx, dword ptr [esi + 0x8]
        mov dword ptr [eax + 0x20], edx
        mov eax, dword ptr [edi]
        mov ecx, dword ptr [esi + 0xc]
        mov dword ptr [eax + 0x24], ecx
        mov edx, dword ptr [edi]
        mov eax, dword ptr [esi + 0x10]
        mov dword ptr [edx + 0x28], eax
        jmp L_45d360
    L_45d26a:
        mov ecx, dword ptr [esp + 0x78]
        push ecx
        call dword ptr [send_11a_49ad60]
        mov ebx, eax
        add esp, 0x4
        test ebx, ebx
        jz L_45d360
        test esi, esi
        jz L_45d360
        push 0x0
        push 0x0
        push 0x122
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [ebx + 0xc4]
        add esp, 0x10
        test eax, eax
        jz L_45d2c5
        lea edx, dword ptr [esp + 0x1c]
        add eax, 0x34
        push edx
        push 0x41500000
        push esi
        add ebx, 0x20
        push eax
        push ebx
        call dword ptr [circle_solve_out3_4a5df0]
        add esp, 0x14
    L_45d2c5:
        mov eax, dword ptr [edi]
        mov edx, esi
        mov ecx, dword ptr [eax + 0x14]
        xor eax, eax
        mov dword ptr [esp + 0x2c], ecx
        mov ecx, dword ptr [edx]
        mov dword ptr [esp + 0x30], ecx
        push eax
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x2c], 0x4e
        mov dword ptr [esp + 0x38], ecx
        mov ecx, dword ptr [esp + 0x20]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x40], ecx
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x3c], edx
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x50], eax
        mov dword ptr [esp + 0x44], edx
        lea edx, dword ptr [esp + 0x2c]
        push edx
        push 0x113
        mov dword ptr [esp + 0x54], eax
        mov dword ptr [esp + 0x5c], 0x1
        mov dword ptr [esp + 0x60], eax
        mov dword ptr [esp + 0x64], 0x3f800000
        mov dword ptr [esp + 0x68], eax
        mov dword ptr [esp + 0x50], ecx
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_45d34d
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_45d34d:
        add eax, 0x24e
        lea ecx, dword ptr [esp + 0x40]
    L_45d356:
        push ecx
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x18
    L_45d360:
        mov ecx, dword ptr [esp + 0x78]
        sub esp, 0xc
        mov eax, esp
        mov edx, dword ptr [esp + 0x7c]
        push edx
        mov dword ptr [eax], ebp
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [eax + 0x8], esi
        mov eax, dword ptr [esp + 0x7c]
        push eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
    L_45d383:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_45d38b:
        cmp ebp, 0x23c
        jnz L_45d360
        mov eax, dword ptr [esp + 0x78]
        xor ebx, ebx
        cmp eax, ebx
        mov dword ptr [esp + 0x1c], 0x0
        mov dword ptr [esp + 0x20], 0x0
        mov dword ptr [esp + 0x24], 0x0
        jz L_45d360
        cmp esi, ebx
        jz L_45d360
        push ebx
        push ebx
        push 0x122
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esp + 0x88]
        lea edx, dword ptr [esp + 0x20]
        push edx
        push 0x41500000
        lea eax, dword ptr [esp + 0x34]
        push esi
        push eax
        push ecx
        call dword ptr [circle_solve_out3_4a5df0]
        mov edx, dword ptr [edi]
        mov ecx, esi
        add esp, 0x24
        mov eax, dword ptr [edx + 0x14]
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x30], edx
        mov eax, dword ptr [ecx + 0x4]
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x3c], edx
        lea edx, dword ptr [esp + 0x28]
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x34], eax
        mov eax, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x38], ecx
        mov ecx, dword ptr [esp + 0x18]
        push ebx
        push edx
        push 0x113
        mov dword ptr [esp + 0x34], 0x4e
        mov dword ptr [esp + 0x58], ebx
        mov dword ptr [esp + 0x54], ebx
        mov dword ptr [esp + 0x5c], 0x1
        mov dword ptr [esp + 0x60], ebx
        mov dword ptr [esp + 0x64], 0x3f800000
        mov dword ptr [esp + 0x68], ebx
        mov dword ptr [esp + 0x4c], eax
        mov dword ptr [esp + 0x50], ecx
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_45d471
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_45d471:
        add eax, 0x24e
        lea ecx, dword ptr [esp + 0x40]
        jmp L_45d356
    L_45d47f:
        xor esi, esi
        call dword ptr [send_122_49ab00]
        mov edi, dword ptr [edi]
        mov ecx, dword ptr [edi + 0xf8]
        test ecx, ecx
        jz L_45d55e
        test eax, eax
        jz L_45d55e
        mov eax, dword ptr [esp + 0x78]
        fld dword ptr [eax + 0x20]
        fsub dword ptr [ecx + 0x20]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [eax + 0x24]
        fsub dword ptr [ecx + 0x24]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [eax + 0x28]
        fsub dword ptr [ecx + 0x28]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [edi + 0x88]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        faddp st(1), st
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x10]
        faddp st(1), st
        fld st(1)
        fmul st, st(2)
        fcompp
        fnstsw ax
        test ah, 0x1
        fstp st
        jz L_45d4f6
        mov esi, 0x4
    L_45d4f6:
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x1c], edx
        lea edx, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x20], eax
        push edx
        mov dword ptr [esp + 0x28], ecx
        call dword ptr [vec3_normalize_53ca50]
        mov eax, dword ptr [esp + 0x80]
        add esp, 0x4
        test eax, eax
        fstp st
        jz L_45d547
        fld dword ptr [esp + 0x20]
        fmul dword ptr [eax + 0x4]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [eax]
        faddp st(1), st
        fcomp qword ptr ds:[0x55c690]
        fnstsw ax
        test ah, 0x1
        jz L_45d547
    L_45d544:
        or esi, 0x20
    L_45d547:
        test esi, esi
        mov eax, 0x1
        jz L_45d383
        mov eax, esi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_45d55e:
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_45d56b:
        lea eax, dword ptr [ebp - 0x240]
        cmp eax, 0xf
        ja L_45d360
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_45d670]
        cmp ecx, 0
        je L_45d589
        cmp ecx, 1
        je L_45d23f
        cmp ecx, 2
        je L_45d652
        cmp ecx, 3
        je L_45d360
        int 3  // Sprungtabelle 0x45d660 (4 Einträge), ecx vorher geprüft
    L_45d589:
        xor esi, esi
        call dword ptr [send_122_49ab00]
        mov edi, dword ptr [edi]
        mov ecx, dword ptr [edi + 0xf8]
        test ecx, ecx
        jz L_45d55e
        test eax, eax
        jz L_45d55e
        mov eax, dword ptr [esp + 0x78]
        fld dword ptr [eax]
        fsub dword ptr [ecx + 0x20]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [eax + 0x4]
        fsub dword ptr [ecx + 0x24]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [eax + 0x8]
        fsub dword ptr [ecx + 0x28]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [edi + 0x88]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        faddp st(1), st
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x10]
        faddp st(1), st
        fld st(1)
        fmul st, st(2)
        fcompp
        fnstsw ax
        test ah, 0x1
        fstp st
        jz L_45d5f7
        mov esi, 0x4
    L_45d5f7:
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x1c], edx
        lea edx, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x20], eax
        push edx
        mov dword ptr [esp + 0x28], ecx
        call dword ptr [vec3_normalize_53ca50]
        mov eax, dword ptr [esp + 0x80]
        add esp, 0x4
        test eax, eax
        fstp st
        jz L_45d547
        fld dword ptr [esp + 0x20]
        fmul dword ptr [eax + 0x4]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [eax]
        faddp st(1), st
        fcomp qword ptr ds:[0x55c690]
        fnstsw ax
        test ah, 0x1
        jz L_45d547
        jmp L_45d544
    L_45d652:
        pop edi
        pop esi
        pop ebp
        mov eax, 0x4e
        pop ebx
        add esp, 0x58
        ret
    }
}
RE_HOOK(0x45d1f0, entry_ab_message_45d1f0, "8b 44 24 04 83 ec 58");

// Nachrichtenfunktion des Tabelleneintrags 0x9e (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. frame_seconds_get, draw_segment_quads_45d680, node_release_492030,
// node_move_children_and_requeue_53f1f0; Texte "sprites/effects/muzzlf02.ppm"; 1 Sprungtabelle als cmp/je-Kette. naked
// asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x45dcf0
__declspec(naked) int __cdecl entry_9e_message_45dcf0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x94
        push ebx
        push ebp
        push esi
        push edi
        call dword ptr [frame_seconds_get]
        mov ebx, dword ptr [esp + 0xa8]
        mov edi, dword ptr [esp + 0xb0]
        mov ecx, dword ptr [esp + 0xb4]
        cmp edi, 0x241
        mov eax, dword ptr [ebx + 0x2c]
        fstp st
        mov esi, dword ptr [eax + 0x8]
        ja L_45e4a8
        cmp edi, 0x241
        jz L_45e498
        cmp edi, 0x213
        ja L_45df58
        jz L_45df3d
        mov eax, edi
        dec eax
        jz L_45de28
        dec eax
        jz L_45dd9f
        sub eax, 0xe
        jnz L_45e71d
        mov eax, dword ptr [esi + 0x2c]
        xor ebp, ebp
        cmp eax, ebp
        jz L_45dd83
        mov eax, dword ptr [ecx + 0x10]
        dec eax
        jnz L_45dd74
        push esi
        push ecx
        call dword ptr [draw_segment_quads_45d680]
        add esp, 0x8
    L_45dd74:
        mov ecx, dword ptr [esi + 0x2c]
        push ecx
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x2c], ebp
    L_45dd83:
        mov eax, dword ptr [esi + 0x4c]
        cmp eax, ebp
        jz L_45e71d
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
        mov dword ptr [esi + 0x4c], ebp
        jmp L_45e71d
    L_45dd9f:
        mov eax, dword ptr [esi + 0x4c]
        xor ebp, ebp
        cmp eax, ebp
        jz L_45ddb4
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
        mov dword ptr [esi + 0x4c], ebp
    L_45ddb4:
        mov eax, dword ptr [esi + 0x44]
        or ebx, 0xffffffff
        cmp eax, ebx
        jz L_45ddca
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0x44], ebx
    L_45ddca:
        mov eax, dword ptr [esi + 0x2c]
        cmp eax, ebp
        jz L_45dddd
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x2c], ebp
    L_45dddd:
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi]
        mov ebx, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebp
        jz L_45e71d
    L_45ddfa:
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
        cmp eax, ebp
        jnz L_45ddfa
        mov edi, dword ptr [esp + 0xb0]
        jmp L_45e71d
    L_45de28:
        mov eax, dword ptr [esp + 0xb4]
        or ebx, 0xffffffff
        fld dword ptr ds:[0x55c30c]
        mov dword ptr [esi], eax
        xor ebp, ebp
        fdiv dword ptr [eax + 0x90]
        mov dword ptr [esi + 0x40], ebx
        mov dword ptr [esi + 0x44], ebx
        mov ebx, dword ptr [esp + 0xb8]
        push eax
        push ebx
        mov dword ptr [esi + 0x2c], ebp
        mov dword ptr [esi + 0x30], 0xd6
        mov dword ptr [esi + 0x34], ebp
        mov dword ptr [esi + 0x3c], ebp
        mov dword ptr [esi + 0x48], ebp
        mov dword ptr [esi + 0x4c], ebp
        fstp dword ptr [esi + 0x8]
        call dword ptr [unit_weapon_model_load_42d7d0]
        mov edx, eax
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x54]
        add ebx, 0x8
        add esp, 0x8
        rep stosd
        mov ecx, dword ptr [ebx]
        push ebp
        mov dword ptr [esp + 0x50], ecx
        mov dword ptr [esp + 0x5c], ebp
        mov eax, dword ptr [ebx + 0x4]
        mov dword ptr [esp + 0x60], ebp
        mov dword ptr [esp + 0x54], eax
        lea eax, dword ptr [esp + 0x50]
        mov ecx, dword ptr [ebx + 0x8]
        push eax
        mov dword ptr [esp + 0x5c], ecx
        push ebp
        fld dword ptr [esp + 0x60]
        fadd dword ptr ds:[0x55c3b4]
        push ebp
        push edx
        mov dword ptr [esp + 0x74], ebp
        mov dword ptr [esp + 0x78], ebp
        mov dword ptr [esp + 0x7c], 0x3f800000
        fstp dword ptr [esp + 0x68]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        cmp eax, ebp
        jz L_45def8
        mov dword ptr [eax + 0x8], edi
        mov ecx, dword ptr [esi]
        add ecx, 0x30
        push eax
        push ecx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_45def8:
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esi + 0xc]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x5653a4
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov ecx, dword ptr [esp + 0xb8]
        push ebp
        push ebp
        push 0x216
        push ecx
        call dword ptr [input_dispatch]
        mov edi, dword ptr [esp + 0xd0]
        add esp, 0x20
        mov dword ptr [esi + 0x4], eax
        jmp L_45e71d
    L_45df3d:
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x3c]
        fstp dword ptr [esi + 0x3c]
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x8]
        fstp dword ptr [esi + 0x8]
        jmp L_45e71d
    L_45df58:
        mov eax, edi
        sub eax, 0x216
        jz L_45e47c
        sub eax, 0x25
        jz L_45df83
        sub eax, 0x4
        jnz L_45e71d
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_45df83:
        mov edx, dword ptr [esp + 0xb8]
        lea ebx, dword ptr [esi + 0x40]
        lea eax, dword ptr [esp + 0x20]
        lea ecx, dword ptr [esp + 0x4c]
        mov dword ptr [ebx], edx
        mov edx, dword ptr [esi + 0x4]
        push eax
        push ecx
        xor ebp, ebp
        push 0x561128
        push edx
        mov dword ptr [esp + 0x20], ebp
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jnz L_45dfc4
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_45dfc4:
        mov eax, dword ptr [esp + 0x7c]
        mov ecx, dword ptr [esp + 0x80]
        mov edx, dword ptr [esp + 0x84]
        mov dword ptr [esp + 0x14], eax
        mov eax, dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0x18], ecx
        mov ecx, dword ptr [esp + 0x50]
        mov dword ptr [esp + 0x34], eax
        mov eax, dword ptr [esi]
        mov dword ptr [esp + 0x1c], edx
        mov edx, dword ptr [esp + 0x54]
        push eax
        mov dword ptr [esp + 0x3c], ecx
        mov dword ptr [esp + 0x40], edx
        call dword ptr [follow_link_42d7b0]
        mov edi, eax
        add esp, 0x4
        cmp edi, ebp
        jnz L_45e01b
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_45e01b:
        lea ecx, dword ptr [esp + 0x98]
        lea edx, dword ptr [esp + 0x24]
        push ecx
        push edx
        push ebx
        mov ebx, dword ptr [esp + 0xc0]
        push ebx
        call dword ptr [locator_resolve_checked_42d5d0]
        fld dword ptr [esp + 0x34]
        fsub dword ptr [esp + 0x24]
        lea eax, dword ptr [esp + 0x9c]
        push eax
        fstp dword ptr [esp + 0xa0]
        fld dword ptr [esp + 0x3c]
        fsub dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0xa4]
        fld dword ptr [esp + 0x40]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0xa8]
        call dword ptr [vec3_normalize_53ca50]
        mov eax, dword ptr [esi]
        add esp, 0x14
        fstp dword ptr [esp + 0x20]
        mov ecx, dword ptr [eax + 0xf8]
        mov dword ptr [esp + 0x30], 0x3f5ddd6e
        cmp dword ptr [ecx + 0x1c], 0xc2
        jz L_45e098
        mov dword ptr [esp + 0x30], 0x3f7c1c82
    L_45e098:
        fld dword ptr [esp + 0x34]
        fmul dword ptr ds:[0x55c4cc]
        fld dword ptr [esp + 0x38]
        fmul dword ptr ds:[0x55c4cc]
        mov ecx, dword ptr [esp + 0x30]
        push edi
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x40]
        fmul dword ptr ds:[0x55c4cc]
        fstp dword ptr [esp + 0x4c]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esp + 0x48]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x4c]
        fadd dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x4c]
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [eax + 0x90]
        mov edx, dword ptr [edi + 0x78]
        push edx
        mov edx, dword ptr [esi + 0x8]
        push 0x3fc00000
        push ecx
        push ecx
        lea ecx, dword ptr [esp + 0x38]
        fstp dword ptr [esp]
        push edx
        push ebx
        push ecx
        lea edx, dword ptr [esp + 0x54]
        lea ecx, dword ptr [esp + 0x60]
        push edx
        push ecx
        lea edx, dword ptr [esp + 0x38]
        lea ecx, dword ptr [esi + 0x30]
        push edx
        push ecx
        push eax
        mov eax, dword ptr [esp + 0x54]
        lea edx, dword ptr [esp + 0xc0]
        push edx
        push eax
        call dword ptr [attack_check_flags_42d650]
        mov edi, eax
        add esp, 0x3c
        cmp edi, ebp
        jnz L_45e41d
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
        jz L_45e184
        push ecx
        call dword ptr [list_remove]
        mov edx, dword ptr [esp + 0x14]
        push edx
        call dword ptr [send_114_49ae00]
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [list_nonempty_or_dispatch_42da70]
        add esp, 0xc
    L_45e184:
        mov edx, dword ptr [esp + 0x14]
        mov eax, dword ptr [esp + 0x18]
        lea ecx, dword ptr [esi + 0x14]
        lea edi, dword ptr [esi + 0x20]
        mov dword ptr [esi + 0x8], ebp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x1c]
        mov dword ptr [ecx + 0x4], eax
        mov eax, edi
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0x24]
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x2c]
        mov dword ptr [eax + 0x4], edx
        mov dword ptr [eax + 0x8], ecx
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000003
        jns L_45e1c8
        dec eax
        or eax, 0xfffffffc
        inc eax
    L_45e1c8:
        dec eax
        jz L_45e1e7
        dec eax
        jz L_45e1db
        dec eax
        jnz L_45e1f3
        fld dword ptr [edi]
        fadd dword ptr ds:[0x55c33c]
        fstp dword ptr [edi]
    L_45e1db:
        fld dword ptr [esi + 0x24]
        fadd dword ptr ds:[0x55c33c]
        fstp dword ptr [esi + 0x24]
    L_45e1e7:
        fld dword ptr [esi + 0x28]
        fadd dword ptr ds:[0x55c33c]
        fstp dword ptr [esi + 0x28]
    L_45e1f3:
        cmp dword ptr [esi + 0x2c], ebp
        jnz L_45e216
        mov edx, dword ptr [esp + 0xa8]
        push 0x1
        push 0x1
        push ebp
        push edx
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [esi + 0x2c], eax
    L_45e216:
        cmp dword ptr [esi + 0x4c], ebp
        jnz L_45e23b
        push ebp
        push 0x1
        push -0x78
        lea eax, dword ptr [esp + 0x20]
        push 0x40800000
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [light_entry_add_53ed30]
        add esp, 0x18
        mov dword ptr [esi + 0x4c], eax
    L_45e23b:
        mov ecx, dword ptr [esp + 0x24]
        mov edx, dword ptr [esp + 0x28]
        mov eax, dword ptr [esp + 0x2c]
        push 0x180888
        push ebp
        mov dword ptr [esp + 0x54], ecx
        push 0x40a00000
        push 0x3f800000
        lea ecx, dword ptr [esp + 0x5c]
        push 0x3f800000
        push ecx
        push 0x16
        mov dword ptr [esp + 0x74], 0x0
        mov dword ptr [esp + 0x78], 0x0
        mov dword ptr [esp + 0x7c], 0x0
        mov dword ptr [esp + 0x6c], edx
        mov dword ptr [esp + 0x70], eax
        mov dword ptr [esp + 0x80], 0x3f800000
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        fld dword ptr [esi + 0x3c]
        fcomp dword ptr ds:[0x55c320]
        add esp, 0x20
        fnstsw ax
        test ah, 0x41
        jnz L_45e375
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x14
        push 0x180888
        idiv ecx
        mov ecx, dword ptr [esp + 0x20]
        push ebp
        mov dword ptr [esp + 0x5c], ecx
        push 0x3f99999a
        push ecx
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x68], 0x0
        mov dword ptr [esp + 0x6c], 0x0
        mov dword ptr [esp + 0x70], 0x0
        mov dword ptr [esp + 0x60], eax
        mov dword ptr [esp + 0x74], 0x3f800000
        mov dword ptr [esp + 0x30], edx
        mov edx, dword ptr [esp + 0x24]
        fild dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x5c], edx
        lea edx, dword ptr [esp + 0x5c]
        fmul dword ptr ds:[0x55c460]
        fld dword ptr [esi + 0x3c]
        fsub dword ptr ds:[0x55c320]
        fstp dword ptr [esi + 0x3c]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x64]
        fld st
        fmul dword ptr ds:[0x55c4a8]
        fadd dword ptr ds:[0x55c320]
        fstp dword ptr [esp]
        push ecx
        fmul dword ptr ds:[0x55c3f4]
        fadd dword ptr ds:[0x55c32c]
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
    L_45e375:
        lea eax, dword ptr [esp + 0x98]
        lea ecx, dword ptr [esp + 0x34]
        push eax
        mov eax, dword ptr [esi]
        lea edx, dword ptr [esp + 0x28]
        push ecx
        push edx
        push ebp
        push ebx
        push eax
        call dword ptr [fn_4a5280]
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ebx + 0x1c]
        push ebp
        push edx
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        push eax
        push ecx
        call dword ptr [send_235_42df10]
        mov eax, dword ptr [esi + 0x44]
        add esp, 0x2c
        cmp eax, -0x1
        jnz L_45e406
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_45e3bf
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_45e3bf:
        jz L_45e3cd
        lea eax, dword ptr [esp + 0x14]
        push eax
        push 0x2c3
        jmp L_45e3d7
    L_45e3cd:
        lea ecx, dword ptr [esp + 0x14]
        push ecx
        push 0x2c4
    L_45e3d7:
        call dword ptr [sound_play_slot_plain_4f4870]
        mov edx, dword ptr [esp + 0xb0]
        add esp, 0x8
        mov dword ptr [esi + 0x44], eax
        push edx
        push eax
        call dword ptr [sound_set_entry_value_4f5410]
        add esp, 0x8
        mov dword ptr [esi + 0x48], ebp
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_45e406:
        mov dword ptr [esi + 0x48], 0x1
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_45e41d:
        cmp edi, 0x80
        jnz L_45e46f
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
        jz L_45e46f
        push ecx
        call dword ptr [list_remove]
        mov edx, dword ptr [esp + 0x14]
        push edx
        call dword ptr [send_114_49ae00]
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [list_nonempty_or_dispatch_42da70]
        add esp, 0xc
    L_45e46f:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_45e47c:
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
        add esp, 0x94
        ret
    L_45e498:
        mov eax, 0x2
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_45e4a8:
        cmp edi, 0x24f
        ja L_45e6be
        jz L_45e6b1
        lea eax, dword ptr [edi - 0x244]
        cmp eax, 0x4
        ja L_45e71d
        cmp eax, 0
        je L_45e4f4
        cmp eax, 1
        je L_45e4d0
        cmp eax, 2
        je L_45e535
        cmp eax, 3
        je L_45e691
        cmp eax, 4
        je L_45e4de
        int 3  // Sprungtabelle 0x45e75c (5 Einträge), eax vorher geprüft
    L_45e4d0:
        mov eax, dword ptr [esi + 0x30]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_45e4de:
        mov edx, dword ptr [esi]
        push edx
        call dword ptr [has_matching_entry_42d990]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_45e4f4:
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [entry_consume_dispatch_113_42e050]
        mov edi, eax
        xor ebp, ebp
        add esp, 0x4
        cmp edi, ebp
        jz L_45e528
        mov esi, dword ptr [esi + 0x4]
        cmp esi, ebp
        jz L_45e528
        cmp dword ptr [esp + 0xb4], ebp
        jnz L_45e528
        add esi, 0x18
        push esi
        push 0x2f0
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_45e528:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_45e535:
        mov eax, ecx
        dec eax
        jz L_45e627
        dec eax
        mov eax, dword ptr [esi]
        jz L_45e5bf
        mov ecx, dword ptr [eax + 0xf8]
        xor ebp, ebp
        cmp ecx, ebp
        jz L_45e71d
        mov edx, dword ptr [eax + 0x1c]
        mov eax, dword ptr [ecx + 0x1c]
        push edx
        push ebp
        push eax
        call dword ptr [command_allowed_42cf10]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_45e71d
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0xf8]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        mov ebx, eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x8
        cmp ebx, ebp
        jz L_45e71d
        cmp eax, ebp
        jz L_45e71d
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [ebx + 0x8]
        push 0x5653a0
        push 0x561258
        push ebp
        push ebp
        push ecx
        push edx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_45e71d
    L_45e5bf:
        mov eax, dword ptr [eax + 0xf8]
        xor ebp, ebp
        cmp eax, ebp
        jz L_45e71d
        mov eax, dword ptr [eax + 0xf8]
        cmp eax, ebp
        jz L_45e71d
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov ecx, dword ptr [esi]
        mov ebx, eax
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x8
        cmp ebx, ebp
        jz L_45e71d
        cmp eax, ebp
        jz L_45e71d
        mov edx, dword ptr [eax + 0x8]
        mov eax, dword ptr [ebx + 0x8]
        push 0x56539c
        push 0x565398
        push ebp
        push ebp
        push edx
        push eax
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_45e71d
    L_45e627:
        mov ecx, dword ptr [esi]
        xor ebp, ebp
        mov eax, dword ptr [ecx + 0xf8]
        cmp eax, ebp
        jz L_45e71d
        mov eax, dword ptr [eax + 0xf8]
        cmp eax, ebp
        jz L_45e71d
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov edx, dword ptr [esi]
        mov ebx, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x8
        cmp ebx, ebp
        jz L_45e71d
        cmp eax, ebp
        jz L_45e71d
        mov eax, dword ptr [eax + 0x8]
        mov ecx, dword ptr [ebx + 0x8]
        push 0x56539c
        push 0x565394
        push ebp
        push ebp
        push eax
        push ecx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_45e71d
    L_45e691:
        mov edx, dword ptr [esi]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_45e71d
        mov eax, dword ptr [eax + 0x8]
        push eax
        call dword ptr [partner_release_541ac0]
        add esp, 0x4
        jmp L_45e71d
    L_45e6b1:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_45e6be:
        cmp edi, 0x1413
        jnz L_45e71d
        mov eax, dword ptr [esi + 0x48]
        xor ebp, ebp
        cmp eax, ebp
        jz L_45e716
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_45e6e0
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_45e6e0:
        jz L_45e6f0
        mov ecx, dword ptr [esi + 0x4]
        add ecx, 0x18
        push ecx
        push 0x2c3
        jmp L_45e6fc
    L_45e6f0:
        mov edx, dword ptr [esi + 0x4]
        add edx, 0x18
        push edx
        push 0x2c4
    L_45e6fc:
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov dword ptr [esi + 0x44], eax
        push ebx
        push eax
        call dword ptr [sound_set_entry_value_4f5410]
        add esp, 0x8
        mov dword ptr [esi + 0x48], ebp
        jmp L_45e71d
    L_45e716:
        mov dword ptr [esi + 0x44], 0xffffffff
    L_45e71d:
        mov edx, dword ptr [esp + 0xb4]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0xc4]
        mov ecx, esp
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], edx
        mov edx, dword ptr [esp + 0xb4]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0xb8]
        push ecx
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    }
}
RE_HOOK(0x45dcf0, entry_9e_message_45dcf0, "81 ec 94 00 00 00");
