// Nachbauten aus Welle 24, Paket 4 (0x45e770 bis 0x467470): Rückrufe, die nur als Direktwert vorkommen
// (meist Nachrichtenfunktionen von Tabelleneinträgen), alle als naked asm 1:1 aus dem Listing. Beleg ghidra/dump.py
// <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include "switch_tables.h"

namespace {
auto* const sub_402450 = re::orig<void* __cdecl()>(0x402450);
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
auto* const pow_slots_alloc_458780 = re::orig<int __cdecl(int* pp, unsigned count)>(0x458780);
auto* const pow_slot_set_first_free_4587e0 = re::orig<int __cdecl(int, const void*, unsigned)>(0x4587e0);
auto* const pow_slots_call_458ff0_458830 = re::orig<int __cdecl(int* p, unsigned n)>(0x458830);
auto* const pow_slots_call_459260_458870 = re::orig<int __cdecl(int* p, unsigned n)>(0x458870);
auto* const reset_array_4588b0 = re::orig<int __cdecl(void* p, uint32_t n)>(0x4588b0);
auto* const free_array_4588f0 = re::orig<int __cdecl(void** pp, uint32_t n)>(0x4588f0);
auto* const flags_clear_all_458940 = re::orig<void __cdecl(uint8_t* a, uint32_t n, uint32_t* out)>(0x458940);
auto* const draw_beam_quad_45f450 = re::orig<int __cdecl(void* p, void* q)>(0x45f450);
auto* const beam_update_461450 = re::orig<int __cdecl(void* ctx, void* s, int i)>(0x461450);
auto* const draw_quad_line_4628f0 =
    re::orig<void __cdecl(void* obj, const float* seg, uint32_t* counter, float w)>(0x4628f0);
auto* const list_first_release_464110 = re::orig<int __cdecl(void* p)>(0x464110);
auto* const fields_c_14_init_464160 = re::orig<void* __cdecl(void* p)>(0x464160);
auto* const launch_vel_464180 = re::orig<void __cdecl(const float* a, const float* b, float* vel, float* t)>(0x464180);
auto* const beam_slot_update_464a20 = re::orig<int __cdecl(void* a, int* obj, int i)>(0x464a20);
auto* const draw_beam_quad_467100 = re::orig<int __cdecl(void* p, void* q)>(0x467100);
auto* const tree_rebuild_4897a0 = re::orig<void __cdecl(void*)>(0x4897a0);
auto* const list_remove_item_clear_20_489900 = re::orig<int __cdecl(void*, void*)>(0x489900);
auto* const net_object_add_489930 = re::orig<void* __cdecl(void*, const void*, float, const void*)>(0x489930);
auto* const generic_flame_emit_48f550 = re::orig<int __cdecl(uint8_t*, const float*, const float*, int)>(0x48f550);
auto* const generic_flame_on_message_48f8b0 = re::orig<int __cdecl(uint8_t*, int, uint32_t, uint8_t*, int)>(0x48f8b0);
auto* const node_acquire_491fa0 =
    re::orig<void* __cdecl(int list, int a2, int* counter, int a4, uint32_t flags)>(0x491fa0);
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const list_move_back_14_497300 = re::orig<int __cdecl(void*, void*)>(0x497300);
auto* const list_take_first_14_497330 = re::orig<void* __cdecl(void*)>(0x497330);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const send_114_49ae00 = re::orig<int __cdecl(void*)>(0x49ae00);
auto* const fn_4a5280 = re::orig<int __cdecl(void*, void*, uint32_t, const void*, const void*, int)>(0x4a5280);
auto* const grid_visit_cells_4a6e40 = re::orig<void __cdecl(void* cb, void* ctx, int grid, void* self, const float* pos,
                                                            float radius, uint32_t want, uint32_t skip)>(0x4a6e40);
auto* const global_5b7ec8_get = re::orig<int __cdecl()>(0x4edae0);
auto* const global_5b7e88_get = re::orig<void* __cdecl()>(0x4effd0);
auto* const global_5b7ec4_get = re::orig<void* __cdecl()>(0x4f0020);
auto* const global_5b7ecc_get = re::orig<int __cdecl()>(0x4f0030);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const global_5b7f1c_get = re::orig<int __cdecl()>(0x4f00b0);
auto* const global_5b7ff4_get = re::orig<int __cdecl()>(0x4f0370);
auto* const send_235_field_cc_4f0c50 = re::orig<int __cdecl(void*, int)>(0x4f0c50);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const sample_stop_4f4c70 = re::orig<int __cdecl(int)>(0x4f4c70);
auto* const sound_set_entry_value_4f5410 = re::orig<int __cdecl(int, int)>(0x4f5410);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const timer_ms_add_e0_537530 = re::orig<void* __cdecl(int, int, int*, int)>(0x537530);
auto* const timer_delete = re::orig<void __cdecl(void* timer)>(0x537560);
auto* const message_deliver = re::orig<int __cdecl(int to, int data, int kind, int a, int b)>(0x537db0);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const fields58_5c_set_538ee0 = re::orig<void* __cdecl(void*, int, int)>(0x538ee0);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const list_869d20_add_entry_539020 =
    re::orig<void* __cdecl(int, int, const int*, const int*, const int*, const int*, int)>(0x539020);
auto* const list_remove = re::orig<void __cdecl(void* node)>(0x53c030);
auto* const list_push_back = re::orig<void __cdecl(void* list, void* node)>(0x53c0e0);
auto* const list_first = re::orig<void* __cdecl(void* list)>(0x53c140);
auto* const fpu_atan2 = re::orig<double __cdecl(float, float)>(0x53c590);
auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
auto* const stack_top_53c8f0 = re::orig<void* __cdecl(void*)>(0x53c8f0);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const light_entry_add_53ed30 = re::orig<void* __cdecl(int, const uint32_t*, float, uint32_t, int, int)>(0x53ed30);
auto* const node_move_children_and_requeue_53f1f0 = re::orig<int __cdecl(void*)>(0x53f1f0);
auto* const copy3_to_28_53f260 = re::orig<void* __cdecl(void*, const int*)>(0x53f260);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const dynamic_object_create_5400b0 = re::orig<int __cdecl(int, int, int, int, int, int)>(0x5400b0);
auto* const spw_find_named_child_then_541430_541a60 = re::orig<int __cdecl(int, const char*, void*, int*)>(0x541a60);
auto* const partner_release_541ac0 = re::orig<void __cdecl(void*)>(0x541ac0);
auto* const spw_attach_by_locator_541c60 =
    re::orig<int __cdecl(void*, void*, uint32_t, uint32_t, const char*, const char*)>(0x541c60);
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const fill_bytes_backward_5455a0 = re::orig<void* __cdecl(void*, int, int)>(0x5455a0);
auto* const file_load_dispatch_wrapper_545d20 =
    re::orig<int __cdecl(const char* path, void* display, int* out, int a)>(0x545d20);
auto* const ray_sphere_tree_trace_549420 =
    re::orig<int __cdecl(int g, const float* origin, const float* dir, float dist, void* out, float* d2)>(0x549420);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
}  // namespace

int __cdecl fn_466780();
int __cdecl fn_466b70();

// Nachrichtenfunktion des Tabelleneintrags 0xd4 (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. message_queue_add_norc_5381f0, send_122_49ab00, list_first, list_move_back_14_497300. naked
// asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x45e770
__declspec(naked) int __cdecl entry_d4_message_45e770(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x40
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x54]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x54]
        cmp ebp, 0x246
        mov eax, dword ptr [edi + 0x2c]
        mov ebx, dword ptr [eax + 0x8]
        ja L_45eac8
        jz L_45ea90
        cmp ebp, 0x23f
        ja L_45ea47
        jz L_45ea00
        cmp ebp, 0x216
        ja L_45e92b
        jz L_45ed25
        mov eax, ebp
        dec eax
        jz L_45e82c
        dec eax
        jnz L_45ebf4
        mov ecx, dword ptr [ebx + 0xc]
        push 0x0
        push 0x0
        push 0x2
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [message_queue_add_norc_5381f0]
        mov eax, dword ptr [ebx + 0x10]
        push 0x0
        push 0x0
        push 0x2
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [message_queue_add_norc_5381f0]
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [ebx]
        mov esi, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x24
        test eax, eax
        jz L_45ebf4
    L_45e80e:
        push eax
        push esi
        call dword ptr [list_move_back_14_497300]
        mov eax, dword ptr [ebx]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0xc
        test eax, eax
        jnz L_45e80e
        jmp L_45ebf4
    L_45e82c:
        mov ecx, dword ptr [esp + 0x60]
        mov edx, dword ptr [esp + 0x64]
        mov dword ptr [ebx], ecx
        mov dword ptr [ebx + 0x8], 0xd6
        mov eax, dword ptr [edx + 0x3c]
        mov dword ptr [esp + 0x34], ecx
        mov dword ptr [ebx + 0x14], eax
        mov edx, dword ptr [edx + 0x4]
        add ecx, 0xd0
        mov dword ptr [esp + 0x10], eax
        lea eax, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x30], ecx
        push 0x0
        mov ecx, 0x1
        push eax
        push 0x113
        mov dword ptr [esp + 0x20], edx
        mov dword ptr [esp + 0x44], ecx
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x3f800000
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x24], 0x0
        mov dword ptr [esp + 0x28], 0x0
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x58], ecx
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x10]
        mov dword ptr [ebx + 0xc], eax
        mov dword ptr [esp + 0x4c], 0x2
        push 0x0
        push ecx
        push 0x113
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [ebx + 0xc]
        add esp, 0x10
        test ecx, ecx
        mov dword ptr [ebx + 0x10], eax
        jz L_45e911
        test eax, eax
        jz L_45e911
        mov edi, dword ptr [ebx]
        lea esi, dword ptr [ecx + 0x4c]
        add edi, 0x4c
        mov ecx, 0x1e
        rep movsd
        mov edi, dword ptr [esp + 0x54]
    L_45e911:
        push 0x0
        push 0x0
        push 0x216
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [ebx + 0x4], eax
        jmp L_45ebf4
    L_45e92b:
        cmp ebp, 0x23b
        jnz L_45ebf4
        mov eax, dword ptr [ebx]
        mov edx, dword ptr [eax + 0xf8]
        add eax, 0x20
        add edx, 0x20
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov ecx, 0xba
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [ebx + 0xc]
        cmp dword ptr [eax + 0x1c], ecx
        jnz L_45e9ae
        mov edx, dword ptr [ebx + 0x10]
        cmp dword ptr [edx + 0x1c], ecx
        jnz L_45e9ae
        mov edi, dword ptr [esp + 0x64]
        mov ebp, dword ptr [esp + 0x60]
        mov eax, dword ptr [eax + 0xcc]
        push edi
        push ebp
        push 0x23b
        push eax
        call dword ptr [input_dispatch]
        mov esi, eax
        add esp, 0x10
        cmp esi, 0x1
        jz L_45edc7
        mov ecx, dword ptr [ebx + 0x10]
        push edi
        push ebp
        push 0x23b
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_45e9e4
    L_45e9ae:
        mov edi, dword ptr [esp + 0x64]
        mov ebp, dword ptr [esp + 0x60]
        mov eax, dword ptr [eax + 0xcc]
        push edi
        push ebp
        push 0x23b
        push eax
        call dword ptr [input_dispatch]
        push edi
        push ebp
        mov esi, eax
        push 0x23b
    L_45e9d2:
        mov ecx, dword ptr [ebx + 0x10]
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x20
    L_45e9e4:
        cmp esi, 0x1
        jz L_45edc7
        cmp eax, 0x1
        jz L_45edc7
        or eax, esi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x40
        ret
    L_45ea00:
        mov eax, dword ptr [ebx]
        mov edi, dword ptr [esp + 0x64]
        mov ebp, dword ptr [esp + 0x60]
        push edi
        mov ecx, dword ptr [eax + 0xf8]
        add eax, 0x20
        add ecx, 0x20
        push ebp
        push 0x23f
        mov edx, dword ptr [ecx]
        mov dword ptr [eax], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [ebx + 0xc]
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        push edi
        push ebp
        mov esi, eax
        push 0x23f
        jmp L_45e9d2
    L_45ea47:
        mov eax, ebp
        sub eax, 0x241
        jz L_45ea83
        sub eax, 0x3
        jz L_45eb3a
        dec eax
        jnz L_45ebf4
        mov eax, dword ptr [ebx + 0xc]
        push 0x0
        push 0x0
        push 0x245
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x40
        ret
    L_45ea83:
        mov eax, 0x3
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x40
        ret
    L_45ea90:
        mov edx, dword ptr [ebx + 0xc]
        push 0x0
        push 0x1
        push 0x246
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [ebx + 0x10]
        push 0x0
        push 0x2
        push 0x246
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x20
        jmp L_45ebf4
    L_45eac8:
        cmp ebp, 0x427
        ja L_45ebdd
        jz L_45ebd2
        cmp ebp, 0x24f
        ja L_45ebbf
        jz L_45ed25
        mov eax, ebp
        sub eax, 0x247
        jz L_45eb8a
        dec eax
        jnz L_45ebf4
        mov eax, dword ptr [ebx + 0xc]
        push eax
        call dword ptr [has_matching_entry_42d990]
        add esp, 0x4
        test eax, eax
        jz L_45eb1d
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x40
        ret
    L_45eb1d:
        mov ecx, dword ptr [ebx + 0x10]
        push ecx
        call dword ptr [has_matching_entry_42d990]
        add esp, 0x4
        test eax, eax
        jz L_45eb3a
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x40
        ret
    L_45eb3a:
        mov eax, dword ptr [ebx + 0xc]
        test eax, eax
        jz L_45eb5f
        mov edx, dword ptr [esp + 0x64]
        mov ecx, dword ptr [esp + 0x60]
        push edx
        mov edx, dword ptr [eax + 0xcc]
        push ecx
        push 0x244
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_45eb5f:
        mov ebx, dword ptr [ebx + 0x10]
        test ebx, ebx
        jz L_45ebf4
        mov eax, dword ptr [esp + 0x64]
        mov ecx, dword ptr [esp + 0x60]
        mov edx, dword ptr [ebx + 0xcc]
        push eax
        push ecx
        push 0x244
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_45ebf4
    L_45eb8a:
        mov eax, dword ptr [ebx + 0xc]
        push 0x0
        push 0x0
        push 0x247
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebx + 0x10]
        push 0x0
        push 0x0
        push 0x247
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x20
        jmp L_45ebf4
    L_45ebbf:
        cmp ebp, 0x426
        jnz L_45ebf4
        mov eax, dword ptr [ebx + 0x14]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x40
        ret
    L_45ebd2:
        mov eax, dword ptr [ebx + 0xc]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x40
        ret
    L_45ebdd:
        mov eax, ebp
        sub eax, 0x428
        jz L_45edd4
        dec eax
        jz L_45ec93
        dec eax
        jz L_45ec1f
    L_45ebf4:
        mov edx, dword ptr [esp + 0x60]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x70]
        mov ecx, esp
        mov dword ptr [ecx], ebp
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x64]
        push ecx
        push edi
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x40
        ret
    L_45ec1f:
        mov esi, dword ptr [esp + 0x60]
        test esi, esi
        jz L_45ed25
        mov edi, dword ptr [esp + 0x64]
        test edi, edi
        jz L_45ed25
        mov dword ptr [esi], 0x0
        mov dword ptr [edi], 0x0
        mov eax, dword ptr [ebx + 0xc]
        test eax, eax
        jz L_45ec64
        add eax, 0xe0
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_45ec64
        mov edx, dword ptr [eax + 0x98]
        mov dword ptr [esi], edx
    L_45ec64:
        mov ebx, dword ptr [ebx + 0x10]
        test ebx, ebx
        jz L_45ec86
        add ebx, 0xe0
        push ebx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_45ec86
        mov eax, dword ptr [eax + 0x98]
        mov dword ptr [edi], eax
    L_45ec86:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x40
        ret
    L_45ec93:
        mov ecx, dword ptr [ebx + 0xc]
        push 0x0
        push 0x0
        push 0x216
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_45ecba
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x40
        ret
    L_45ecba:
        lea ecx, dword ptr [esp + 0x54]
        lea edx, dword ptr [esp + 0x10]
        push ecx
        push edx
        push 0x561128
        push eax
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_45ed25
        fld dword ptr [esp + 0x40]
        mov esi, dword ptr [esp + 0x60]
        mov eax, dword ptr [esp + 0x44]
        mov ecx, dword ptr [esp + 0x48]
        mov edi, dword ptr [esp + 0x64]
        fstp dword ptr [esi]
        fld dword ptr [esp + 0x10]
        mov edx, dword ptr [esp + 0x14]
        mov dword ptr [esi + 0x4], eax
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [esi + 0x8], ecx
        fstp dword ptr [edi]
        mov dword ptr [edi + 0x4], edx
        mov dword ptr [edi + 0x8], eax
        mov ecx, dword ptr [ebx + 0x10]
        push 0x0
        push 0x0
        push 0x216
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_45ed2f
    L_45ed25:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x40
        ret
    L_45ed2f:
        lea ecx, dword ptr [esp + 0x54]
        lea edx, dword ptr [esp + 0x10]
        push ecx
        push edx
        push 0x561128
        push eax
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_45ed25
        fld dword ptr [esp + 0x40]
        fadd dword ptr [esi]
        fstp dword ptr [esi]
        fld dword ptr [esp + 0x44]
        fadd dword ptr [esi + 0x4]
        fstp dword ptr [esi + 0x4]
        fld dword ptr [esp + 0x48]
        fadd dword ptr [esi + 0x8]
        fstp dword ptr [esi + 0x8]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [edi]
        fstp dword ptr [edi]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [edi + 0x4]
        fstp dword ptr [edi + 0x4]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [edi + 0x8]
        fstp dword ptr [edi + 0x8]
        fld dword ptr [esi]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esi]
        fld dword ptr [esi + 0x4]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esi + 0x4]
        fld dword ptr [esi + 0x8]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esi + 0x8]
        fld dword ptr [edi]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [edi]
        fld dword ptr [edi + 0x4]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [edi + 0x4]
        fld dword ptr [edi + 0x8]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [edi + 0x8]
    L_45edc7:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x40
        ret
    L_45edd4:
        mov eax, dword ptr [ebx + 0x10]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x40
        ret
    }
}
RE_HOOK(0x45e770, entry_d4_message_45e770, "83 ec 40 53 55 8b 6c 24 54");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_45.cpp, table_entry_ee_45a820).
// Ruft u. a. draw_beam_quad_45f450, node_release_492030, sample_stop_4f4c70, send_122_49ab00; Texte
// "sprites/effects/Cons_lightni". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die
// Exe verglichen).
// FUNCTION: STTA 0x45ee40
__declspec(naked) int __cdecl fn_45ee40() {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0xa8
        mov ecx, dword ptr [eax + 0x2c]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0xbc]
        push esi
        mov esi, dword ptr [ecx + 0x8]
        cmp ebp, 0x241
        push edi
        ja L_45f352
        jz L_45f345
        cmp ebp, 0x213
        ja L_45efc3
        jz L_45ef81
        mov eax, ebp
        dec eax
        jz L_45ef31
        dec eax
        jz L_45eec9
        sub eax, 0xe
        jnz L_45f40c
        mov ecx, dword ptr [esp + 0xc8]
        mov eax, dword ptr [ecx + 0x10]
        dec eax
        jnz L_45eeab
        push esi
        push ecx
        call dword ptr [draw_beam_quad_45f450]
        add esp, 0x8
    L_45eeab:
        mov eax, dword ptr [esi + 0x2c]
        xor ebx, ebx
        cmp eax, ebx
        jz L_45f40c
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x2c], ebx
        jmp L_45f40c
    L_45eec9:
        mov eax, dword ptr [esi + 0x38]
        cmp eax, -0x1
        jz L_45eee1
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0x38], 0xffffffff
    L_45eee1:
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi]
        mov edi, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        xor ebx, ebx
        add esp, 0x4
        cmp eax, ebx
        jz L_45ef15
    L_45eefc:
        push eax
        push edi
        call dword ptr [list_move_back_14_497300]
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0xc
        cmp eax, ebx
        jnz L_45eefc
    L_45ef15:
        mov eax, dword ptr [esi + 0x2c]
        cmp eax, ebx
        jz L_45f40c
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x2c], ebx
        jmp L_45f40c
    L_45ef31:
        mov ecx, dword ptr [esp + 0xc8]
        xor ebx, ebx
        mov dword ptr [esi], ecx
        mov dword ptr [esi + 0x2c], ebx
        mov dword ptr [esi + 0x4], 0xd6
        mov dword ptr [esi + 0x24], ebx
        mov dword ptr [esi + 0x38], 0xffffffff
        mov dword ptr [esi + 0x30], 0x3f800000
        mov dword ptr [esi + 0x34], ebx
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        add esi, 0x28
        push 0x1
        push esi
        mov edi, dword ptr [edx + 0x8]
        push 0x565370
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        add esp, 0x10
        jmp L_45f40c
    L_45ef81:
        fld dword ptr [esi + 0x30]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x1
        jz L_45f40c
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c418]
        fadd dword ptr [esi + 0x30]
        fst dword ptr [esi + 0x30]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_45f40c
        mov dword ptr [esi + 0x30], 0x3f800000
        jmp L_45f40c
    L_45efc3:
        mov eax, ebp
        sub eax, 0x216
        jz L_45f345
        sub eax, 0x25
        jz L_45efee
        sub eax, 0x4
        jnz L_45f40c
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa8
        ret
    L_45efee:
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esp + 0xcc]
        xor ebx, ebx
        push ecx
        mov dword ptr [esp + 0x34], ebx
        mov dword ptr [esp + 0x38], eax
        call dword ptr [follow_link_42d7b0]
        mov ebp, eax
        add esp, 0x4
        cmp ebp, ebx
        jnz L_45f020
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa8
        ret
    L_45f020:
        mov eax, dword ptr [esi]
        lea edx, dword ptr [esp + 0x78]
        push ebx
        push edx
        mov ecx, dword ptr [eax + 0xf8]
        push 0x426
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_45f056
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa8
        ret
    L_45f056:
        mov eax, dword ptr [esp + 0xa8]
        mov ecx, dword ptr [esp + 0xac]
        mov edx, dword ptr [esp + 0xb0]
        mov edi, dword ptr [esp + 0xc8]
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr [esp + 0x78]
        mov dword ptr [esp + 0x1c], ecx
        mov ecx, dword ptr [esp + 0x7c]
        mov dword ptr [esp + 0x20], edx
        mov edx, dword ptr [esp + 0x80]
        mov dword ptr [esp + 0x54], eax
        mov dword ptr [esp + 0x58], ecx
        lea eax, dword ptr [esp + 0x6c]
        mov dword ptr [esp + 0x5c], edx
        lea ecx, dword ptr [esp + 0x24]
        push eax
        lea edx, dword ptr [esp + 0x38]
        push ecx
        push edx
        push edi
        call dword ptr [locator_resolve_checked_42d5d0]
        fld dword ptr [esp + 0x34]
        fsub dword ptr [esp + 0x28]
        lea eax, dword ptr [esp + 0x70]
        push eax
        fstp dword ptr [esp + 0x74]
        fld dword ptr [esp + 0x3c]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x40]
        fsub dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x7c]
        call dword ptr [vec3_normalize_53ca50]
        mov ecx, dword ptr [ebp + 0x78]
        push ebp
        push ecx
        push 0x3f000000
        fstp dword ptr [esp + 0x30]
        push 0x3f7c1c82
        push ebx
        push 0x3f800000
        lea edx, dword ptr [esp + 0x50]
        push edi
        lea eax, dword ptr [esp + 0x84]
        push edx
        lea ecx, dword ptr [esp + 0x4c]
        push eax
        lea edx, dword ptr [esp + 0x68]
        push ecx
        mov ecx, dword ptr [esi]
        lea eax, dword ptr [esi + 0x4]
        push edx
        push eax
        mov eax, dword ptr [esp + 0x54]
        lea edx, dword ptr [esp + 0xa4]
        push ecx
        push edx
        push eax
        call dword ptr [attack_check_flags_42d650]
        fld dword ptr [esi + 0x30]
        fcomp dword ptr ds:[0x55c324]
        mov dword ptr [esp + 0x64], eax
        add esp, 0x50
        fnstsw ax
        test ah, 0x1
        jz L_45f148
        mov eax, dword ptr [esp + 0x14]
        mov dword ptr [esi + 0x30], ebx
        or al, 0x10
        jmp L_45f159
    L_45f148:
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [esi + 0x30]
        mov eax, dword ptr [esp + 0x14]
        and al, 0xef
        fstp dword ptr [esi + 0x30]
    L_45f159:
        cmp eax, ebx
        mov dword ptr [esp + 0x14], eax
        jnz L_45f336
        mov edx, dword ptr [esp + 0x18]
        mov eax, dword ptr [esp + 0x1c]
        lea ecx, dword ptr [esi + 0x8]
        mov dword ptr [esi + 0x8], edx
        mov edx, dword ptr [esp + 0x20]
        mov dword ptr [ecx + 0x4], eax
        lea eax, dword ptr [esi + 0x14]
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0x24]
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x2c]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x20], edx
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esi + 0x2c]
        cmp eax, ebx
        jnz L_45f1c0
        mov eax, dword ptr [esp + 0xbc]
        push 0x1
        push 0x1
        push ebx
        push eax
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [esi + 0x2c], eax
    L_45f1c0:
        mov ecx, dword ptr [esp + 0x18]
        mov edx, dword ptr [esp + 0x1c]
        mov eax, dword ptr [esp + 0x20]
        push 0x180888
        push ebx
        mov dword ptr [esp + 0x40], ecx
        push 0x3f800000
        push 0x3f800000
        lea ecx, dword ptr [esp + 0x48]
        push 0x3f800000
        push ecx
        push 0x13
        mov dword ptr [esp + 0x60], 0x0
        mov dword ptr [esp + 0x64], 0x0
        mov dword ptr [esp + 0x68], 0x0
        mov dword ptr [esp + 0x58], edx
        mov dword ptr [esp + 0x5c], eax
        mov dword ptr [esp + 0x6c], 0x3f800000
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        mov edx, dword ptr [esp + 0x44]
        mov eax, dword ptr [esp + 0x48]
        add esp, 0x20
        mov ecx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x38], edx
        lea edx, dword ptr [esp + 0x10]
        push 0x180a88
        push edx
        mov dword ptr [esp + 0x44], eax
        push 0x3f800000
        push 0x3f000000
        lea eax, dword ptr [esp + 0x48]
        push 0x3f000000
        push eax
        push 0x13
        mov dword ptr [esp + 0x5c], ecx
        mov dword ptr [esp + 0x2c], 0xffff6060
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        mov eax, dword ptr [edi + 0x1c]
        add esp, 0x20
        cmp eax, 0x1b
        jz L_45f2df
        call dword ptr [frame_seconds_avg]
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [edi + 0xcc]
        lea edx, dword ptr [esp + 0x10]
        push ebx
        fmul dword ptr [ecx + 0x84]
        push edx
        push 0x330
        push eax
        fchs
        fstp dword ptr [esp + 0x20]
        call dword ptr [input_dispatch]
        add esp, 0x10
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x34]
        fst dword ptr [esi + 0x34]
        fcomp dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, 0x41
        jnz L_45f30d
        push 0x19
        push ebp
        call dword ptr [send_235_field_cc_4f0c50]
        add esp, 0x8
        mov dword ptr [esi + 0x34], ebx
        jmp L_45f30d
    L_45f2df:
        lea ecx, dword ptr [esp + 0x6c]
        lea edx, dword ptr [esp + 0x54]
        push ecx
        mov ecx, dword ptr [esi]
        lea eax, dword ptr [esp + 0x28]
        push edx
        push eax
        push ebx
        push edi
        push ecx
        call dword ptr [fn_4a5280]
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [edi + 0x1c]
        push ebx
        push edx
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        push eax
        push ecx
        call dword ptr [send_235_42df10]
        add esp, 0x2c
    L_45f30d:
        cmp dword ptr [esi + 0x38], -0x1
        jnz L_45f336
        lea eax, dword ptr [esp + 0x18]
        push eax
        push 0x191
        call dword ptr [sound_play_slot_plain_4f4870]
        mov ecx, dword ptr [esp + 0xc4]
        mov dword ptr [esi + 0x38], eax
        push ecx
        push eax
        call dword ptr [sound_set_entry_value_4f5410]
        add esp, 0x10
    L_45f336:
        mov eax, dword ptr [esp + 0x14]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa8
        ret
    L_45f345:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa8
        ret
    L_45f352:
        cmp ebp, 0x24f
        ja L_45f3a5
        jz L_45f345
        mov eax, ebp
        sub eax, 0x244
        jz L_45f38f
        dec eax
        jz L_45f381
        sub eax, 0x3
        jnz L_45f40c
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa8
        ret
    L_45f381:
        mov eax, dword ptr [esi + 0x4]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa8
        ret
    L_45f38f:
        mov edx, dword ptr [esi]
        push edx
        call dword ptr [entry_consume_dispatch_113_42e050]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa8
        ret
    L_45f3a5:
        mov eax, ebp
        sub eax, 0x1413
        jz L_45f405
        sub eax, 0x801
        jz L_45f3c6
        dec eax
        jnz L_45f40c
        lea eax, dword ptr [esi + 0x30]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa8
        ret
    L_45f3c6:
        mov eax, dword ptr [esi]
        mov eax, dword ptr [eax + 0xf8]
        test eax, eax
        jz L_45f345
        mov ecx, dword ptr [esp + 0xcc]
        mov edx, dword ptr [esp + 0xc8]
        mov eax, dword ptr [eax + 0xcc]
        push ecx
        push edx
        push 0x426
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa8
        ret
    L_45f405:
        mov dword ptr [esi + 0x38], 0xffffffff
    L_45f40c:
        mov edx, dword ptr [esp + 0xc8]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0xd8]
        mov ecx, esp
        mov dword ptr [ecx], ebp
        mov dword ptr [ecx + 0x4], edx
        mov edx, dword ptr [esp + 0xc8]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0xcc]
        push ecx
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa8
        ret
    }
}
RE_HOOK(0x45ee40, fn_45ee40, "8b 44 24 04 81 ec a8 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0xa2 (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. message_on_2_release_notify_538140, list_first, send_122_49ab00, list_move_back_14_497300;
// Texte "sprites/effects/flamethrower"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl
// übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x45f7a0
__declspec(naked) int __cdecl entry_a2_message_45f7a0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x98
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        push esi
        push edi
        test eax, eax
        jnz L_45f7f1
        mov edx, dword ptr [esp + 0xb0]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], edx
        mov edx, dword ptr [esp + 0xc0]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0xc4]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0xb8]
        push eax
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_45f7f1:
        mov ebx, dword ptr [esp + 0xb0]
        mov esi, dword ptr [eax + 0x8]
        cmp ebx, 0x241
        ja L_45ff8d
        jz L_45ff45
        cmp ebx, 0x23b
        ja L_45fcd6
        jz L_45f9f5
        mov eax, ebx
        dec eax
        jz L_45f888
        dec eax
        jz L_45f84d
        sub eax, 0x214
        jnz L_4600a4
        mov ecx, dword ptr [esi]
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        mov eax, dword ptr [eax + 0x8]
        add esp, 0x4
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_45f84d:
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi]
        mov edi, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_4600a4
    L_45f86a:
        push eax
        push edi
        call dword ptr [list_move_back_14_497300]
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0xc
        test eax, eax
        jnz L_45f86a
        jmp L_4600a4
    L_45f888:
        mov ecx, dword ptr [esp + 0xb4]
        mov edx, dword ptr [esp + 0xb8]
        mov dword ptr [esi], ecx
        mov dword ptr [esi + 0x54], 0x2c9
        mov dword ptr [esi + 0x58], 0x2cb
        mov dword ptr [esi + 0x5c], 0x2ca
        mov eax, dword ptr [edx + 0x3c]
        mov edi, 0x3f000000
        mov dword ptr [esi + 0x60], edi
        mov dword ptr [esi + 0x64], 0x6
        mov dword ptr [esi + 0x68], 0x3fa66666
        mov dword ptr [esi + 0x6c], edi
        mov eax, dword ptr [ecx + 0x1c]
        push eax
        call dword ptr [id_in_set_42d420]
        add esp, 0x4
        test eax, eax
        jz L_45f8e2
        mov dword ptr [esi + 0x70], 0x3f800000
        jmp L_45f8e5
    L_45f8e2:
        mov dword ptr [esi + 0x70], edi
    L_45f8e5:
        push 0xf
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        mov dword ptr [esi + 0x40], eax
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esi + 0x44]
        push 0x1
        push edx
        mov edi, dword ptr [ecx + 0x8]
        push 0x5653c4
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [esp + 0xc8]
        push eax
        push ecx
        call dword ptr [unit_weapon_model_load_42d7d0]
        mov edx, eax
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x7c]
        rep stosd
        mov eax, dword ptr [esp + 0xd0]
        add esp, 0x18
        add eax, 0x8
        mov dword ptr [esp + 0x70], 0x0
        push 0x0
        mov dword ptr [esp + 0x78], 0x0
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x7c], 0x0
        mov dword ptr [esp + 0x68], ecx
        mov dword ptr [esp + 0x80], 0x0
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x84], 0x3f800000
        mov dword ptr [esp + 0x6c], ecx
        lea ecx, dword ptr [esp + 0x68]
        mov eax, dword ptr [eax + 0x8]
        push ecx
        mov dword ptr [esp + 0x74], eax
        push 0x0
        fld dword ptr [esp + 0x78]
        fadd dword ptr ds:[0x55c3b4]
        push 0x0
        push edx
        fstp dword ptr [esp + 0x80]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        test eax, eax
        jz L_45f9cd
        mov dword ptr [eax + 0x8], edi
        mov edx, dword ptr [esi]
        add edx, 0x30
        push eax
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_45f9cd:
        mov eax, dword ptr [esp + 0xa8]
        push 0x0
        push 0x0
        push 0x216
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x78], eax
        mov dword ptr [esi + 0x7c], 0xd6
        jmp L_4600a4
    L_45f9f5:
        mov ecx, dword ptr [esp + 0xb8]
        lea edx, dword ptr [esp + 0x60]
        lea eax, dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x44], ecx
        mov ecx, dword ptr [esi + 0x78]
        push edx
        push eax
        push 0x561128
        push ecx
        mov dword ptr [esp + 0x20], 0x0
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jnz L_45fa36
        mov eax, 0x100
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_45fa36:
        mov edx, dword ptr [esp + 0x94]
        mov eax, dword ptr [esp + 0x98]
        mov ecx, dword ptr [esp + 0x9c]
        mov dword ptr [esp + 0x14], edx
        mov edx, dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr [esp + 0x68]
        mov dword ptr [esp + 0x20], edx
        mov edx, dword ptr [esi]
        mov dword ptr [esp + 0x1c], ecx
        mov ecx, dword ptr [esp + 0x6c]
        push edx
        mov dword ptr [esp + 0x28], eax
        mov dword ptr [esp + 0x2c], ecx
        call dword ptr [follow_link_42d7b0]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jnz L_45fa8f
        mov eax, 0x100
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_45fa8f:
        mov ebx, dword ptr [esp + 0xb4]
        lea eax, dword ptr [esp + 0x48]
        push 0x0
        lea ecx, dword ptr [esp + 0x48]
        push eax
        push ecx
        push ebx
        call dword ptr [locator_resolve_checked_42d5d0]
        fld dword ptr [esp + 0x58]
        fsub dword ptr [esp + 0x24]
        lea edx, dword ptr [esp + 0x48]
        push edx
        fstp dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x60]
        fsub dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x64]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x54]
        call dword ptr [vec3_normalize_53ca50]
        mov ecx, dword ptr [ebx + 0xc4]
        add esp, 0x14
        fstp dword ptr [esp + 0xc]
        test ecx, ecx
        jz L_45fb5e
        fld dword ptr [esp + 0xc]
        fcomp dword ptr ds:[0x55c354]
        fnstsw ax
        test ah, 0x1
        jnz L_45fb5e
        fld dword ptr [esp + 0x40]
        fmul dword ptr [ecx + 0x3c]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [ecx + 0x38]
        lea edx, dword ptr [ecx + 0x34]
        faddp st(1), st
        fld dword ptr [esp + 0x38]
        fmul dword ptr [edx]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_45fb5e
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x54], eax
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x58], ecx
        mov edx, dword ptr [edx + 0x8]
        lea eax, dword ptr [esp + 0x54]
        mov dword ptr [esp + 0x5c], edx
        push eax
        call dword ptr [vec3_normalize_53ca50]
        fsubr dword ptr [esp + 0x10]
        add esp, 0x4
        fst dword ptr [esp + 0xc]
        fcomp dword ptr ds:[0x55c354]
        fnstsw ax
        test ah, 0x1
        jz L_45fb5e
        mov dword ptr [esp + 0xc], 0x3fc00000
    L_45fb5e:
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c4cc]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c4cc]
        mov edx, dword ptr [esi + 0x60]
        push edi
        lea eax, dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c4cc]
        fstp dword ptr [esp + 0x38]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x38]
        fadd dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x38]
        mov ecx, dword ptr [edi + 0x78]
        push ecx
        push 0x3fc00000
        push edx
        push 0x0
        push 0x3f800000
        push ebx
        lea ecx, dword ptr [esp + 0x3c]
        push eax
        lea edx, dword ptr [esp + 0x4c]
        push ecx
        lea eax, dword ptr [esp + 0x34]
        push edx
        mov edx, dword ptr [esi]
        lea ecx, dword ptr [esi + 0x7c]
        push eax
        push ecx
        mov ecx, dword ptr [esp + 0x3c]
        lea eax, dword ptr [esp + 0x68]
        push edx
        push eax
        push ecx
        call dword ptr [attack_check_flags_42d650]
        add esp, 0x3c
        test eax, eax
        jnz L_46009d
        mov eax, dword ptr [esi + 0x4]
        mov edx, dword ptr [esp + 0x10]
        or al, 0x4
        mov dword ptr [esi + 0x4], eax
        lea edi, dword ptr [edx + 0x98]
        call dword ptr [frame_seconds_avg]
        mov eax, dword ptr [esi]
        fmul dword ptr [eax + 0x98]
        fadd dword ptr [edi]
        fstp dword ptr [edi]
        mov ecx, dword ptr [esp + 0x10]
        fld dword ptr [ecx + 0x98]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_45fc44
        push ecx
        call dword ptr [list_remove]
        mov ecx, dword ptr [esp + 0x14]
        push ecx
        call dword ptr [send_114_49ae00]
        mov edx, dword ptr [esi]
        push edx
        call dword ptr [list_nonempty_or_dispatch_42da70]
        add esp, 0xc
    L_45fc44:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3c
        idiv ecx
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0xc], edx
        mov edx, dword ptr [esp + 0x20]
        fild dword ptr [esp + 0xc]
        push edx
        push eax
        fmul dword ptr ds:[0x55c5bc]
        fsub dword ptr ds:[0x55c340]
        fmul dword ptr ds:[0x55c368]
        fstp dword ptr [esp + 0x14]
        call dword ptr [fpu_atan2]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x14]
        mov edi, dword ptr [esp + 0x14]
        push edi
        call dword ptr [fpu_cos]
        fstp dword ptr [esp + 0x60]
        push edi
        call dword ptr [fpu_sin]
        mov ecx, dword ptr [esp + 0x38]
        mov edx, dword ptr [esp + 0xc4]
        fstp dword ptr [esp + 0x68]
        mov dword ptr [esp + 0x6c], ecx
        lea eax, dword ptr [esp + 0x64]
        push edx
        lea ecx, dword ptr [esp + 0x28]
        push eax
        push ecx
        push esi
        call dword ptr [generic_flame_emit_48f550]
        add esp, 0x20
        dec eax
        neg eax
        sbb eax, eax
        and eax, 0xff
        inc eax
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_45fcd6:
        mov eax, ebx
        sub eax, 0x23c
        jz L_45fd58
        sub eax, 0x3
        jnz L_4600a4
        mov esi, dword ptr [esi]
        mov ecx, dword ptr [esp + 0xb4]
        mov eax, dword ptr [esi + 0xf8]
        fld dword ptr [ecx + 0x20]
        fsub dword ptr [eax + 0x20]
        fld dword ptr [ecx + 0x24]
        fsub dword ptr [eax + 0x24]
        fld dword ptr [ecx + 0x28]
        fsub dword ptr [eax + 0x28]
        fld dword ptr [eax + 0xa4]
        fadd dword ptr [esi + 0x88]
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
        jz L_45fd49
        mov eax, 0x4
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_45fd49:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_45fd58:
        mov ecx, dword ptr [esi + 0x78]
        lea edx, dword ptr [esp + 0x60]
        lea eax, dword ptr [esp + 0x64]
        push edx
        push eax
        push 0x561128
        push ecx
        mov dword ptr [esp + 0x20], 0x0
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jnz L_45fd8e
        mov eax, 0x100
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_45fd8e:
        mov edx, dword ptr [esp + 0x94]
        mov eax, dword ptr [esp + 0x98]
        mov ecx, dword ptr [esp + 0x9c]
        mov dword ptr [esp + 0x14], edx
        mov edx, dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr [esp + 0x68]
        mov dword ptr [esp + 0x2c], edx
        mov edx, dword ptr [esi]
        mov dword ptr [esp + 0x1c], ecx
        mov ecx, dword ptr [esp + 0x6c]
        push edx
        mov dword ptr [esp + 0x34], eax
        mov dword ptr [esp + 0x38], ecx
        call dword ptr [follow_link_42d7b0]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jnz L_45fde7
        mov eax, 0x100
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_45fde7:
        mov eax, dword ptr [esp + 0xb4]
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x20], ecx
        lea ecx, dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x20]
        fsub dword ptr [esp + 0x14]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x28], edx
        fstp dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x28]
        fsub dword ptr [esp + 0x1c]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x2c], eax
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x2c]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x54]
        call dword ptr [vec3_normalize_53ca50]
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x30]
        fmul dword ptr ds:[0x55c4cc]
        fld dword ptr [esp + 0x34]
        fmul dword ptr ds:[0x55c4cc]
        mov eax, dword ptr [esi + 0x60]
        push edi
        lea ecx, dword ptr [esp + 0x28]
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr ds:[0x55c4cc]
        fstp dword ptr [esp + 0x48]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x44]
        fadd dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esp + 0x48]
        fadd dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x48]
        mov edx, dword ptr [edi + 0x78]
        push edx
        push 0x3fc00000
        push eax
        push 0x0
        push 0x3f800000
        push 0x0
        lea edx, dword ptr [esp + 0x4c]
        push ecx
        lea eax, dword ptr [esp + 0x5c]
        push edx
        lea ecx, dword ptr [esp + 0x38]
        push eax
        mov eax, dword ptr [esi]
        lea edx, dword ptr [esi + 0x7c]
        push ecx
        push edx
        mov edx, dword ptr [esp + 0x78]
        lea ecx, dword ptr [esp + 0x7c]
        push eax
        push ecx
        push edx
        call dword ptr [attack_check_flags_42d650]
        add esp, 0x40
        test eax, eax
        jnz L_4600a4
        mov eax, dword ptr [esi + 0x4]
        or al, 0x4
        mov dword ptr [esi + 0x4], eax
        mov eax, dword ptr [esp + 0x10]
        lea edi, dword ptr [eax + 0x98]
        call dword ptr [frame_seconds_avg]
        mov ecx, dword ptr [esi]
        fmul dword ptr [ecx + 0x98]
        fadd dword ptr [edi]
        fstp dword ptr [edi]
        mov ecx, dword ptr [esp + 0x10]
        fld dword ptr [ecx + 0x98]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_45ff1b
        push ecx
        call dword ptr [list_remove]
        mov edx, dword ptr [esp + 0x14]
        push edx
        call dword ptr [send_114_49ae00]
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [list_nonempty_or_dispatch_42da70]
        add esp, 0xc
    L_45ff1b:
        lea ecx, dword ptr [esp + 0x2c]
        push 0x0
        lea edx, dword ptr [esp + 0x18]
        push ecx
        push edx
        push esi
        call dword ptr [generic_flame_emit_48f550]
        add esp, 0x10
        dec eax
        neg eax
        sbb eax, eax
        and eax, 0xff
        inc eax
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_45ff45:
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0xf8]
        test ecx, ecx
        jz L_45ff81
        mov eax, dword ptr [eax + 0x1c]
        push eax
        call dword ptr [id_in_set_42d420]
        add esp, 0x4
        test eax, eax
        jz L_45ff81
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0xf8]
        cmp dword ptr [edx + 0x1c], 0xc2
        jz L_45ff81
        mov eax, 0x2
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_45ff81:
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_45ff8d:
        lea eax, dword ptr [ebx - 0x244]
        cmp eax, 0x4
        ja L_4600a4
        cmp eax, 0
        je L_45ffc5
        cmp eax, 1
        je L_45ffa3
        cmp eax, 2
        je L_460005
        cmp eax, 3
        je L_4601a3
        cmp eax, 4
        je L_45ffb0
        int 3  // Sprungtabelle 0x4601cc (5 Einträge), eax vorher geprüft
    L_45ffa3:
        mov eax, dword ptr [esi + 0x7c]
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_45ffb0:
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [has_matching_entry_42d990]
        add esp, 0x4
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_45ffc5:
        mov ecx, dword ptr [esi]
        push ecx
        call dword ptr [entry_consume_dispatch_113_42e050]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_45fff9
        mov esi, dword ptr [esi + 0x78]
        test esi, esi
        jz L_45fff9
        mov eax, dword ptr [esp + 0xb4]
        test eax, eax
        jnz L_45fff9
        add esi, 0x18
        push esi
        push 0x2e9
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_45fff9:
        mov eax, edi
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_460005:
        mov eax, dword ptr [esp + 0xb4]
        dec eax
        jz L_460139
        dec eax
        mov eax, dword ptr [esi]
        jz L_4600e1
        mov ecx, dword ptr [eax + 0xf8]
        test ecx, ecx
        jz L_4600a4
        mov edx, dword ptr [eax + 0x1c]
        mov eax, dword ptr [ecx + 0x1c]
        push edx
        push 0x0
        push eax
        call dword ptr [command_allowed_42cf10]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_4600a4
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
        test edi, edi
        jz L_4600a4
        test eax, eax
        jz L_4600a4
        mov ecx, dword ptr [esi]
        mov edi, dword ptr [edi + 0x8]
        mov ebx, dword ptr [eax + 0x8]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_in_set_42d420]
        add esp, 0x4
        test eax, eax
        jz L_460085
        push 0x5653a0
        jmp L_46008a
    L_460085:
        push 0x56125c
    L_46008a:
        push 0x561258
        push 0x0
        push 0x0
        push ebx
        push edi
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
    L_46009d:
        mov ebx, dword ptr [esp + 0xb0]
    L_4600a4:
        mov edx, dword ptr [esp + 0xb4]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0xc4]
        mov ecx, esp
        mov dword ptr [ecx], ebx
        mov dword ptr [ecx + 0x4], edx
        mov edx, dword ptr [esp + 0xb4]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0xb8]
        push ecx
        push edx
        call dword ptr [generic_flame_on_message_48f8b0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_4600e1:
        mov eax, dword ptr [eax + 0xf8]
        test eax, eax
        jz L_4600a4
        mov eax, dword ptr [eax + 0xf8]
        test eax, eax
        jz L_4600a4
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
        jz L_4600a4
        test eax, eax
        jz L_4600a4
        mov edx, dword ptr [eax + 0x8]
        mov eax, dword ptr [edi + 0x8]
        push 0x56539c
        push 0x565398
        push 0x0
        push 0x0
        push edx
        push eax
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_4600a4
    L_460139:
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ecx + 0xf8]
        test eax, eax
        jz L_4600a4
        mov eax, dword ptr [eax + 0xf8]
        test eax, eax
        jz L_4600a4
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
        jz L_4600a4
        test eax, eax
        jz L_4600a4
        mov eax, dword ptr [eax + 0x8]
        mov ecx, dword ptr [edi + 0x8]
        push 0x56539c
        push 0x565394
        push 0x0
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_4600a4
    L_4601a3:
        mov edx, dword ptr [esi]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_4600a4
        mov eax, dword ptr [eax + 0x8]
        push eax
        call dword ptr [partner_release_541ac0]
        add esp, 0x4
        jmp L_4600a4
    }
}
RE_HOOK(0x45f7a0, entry_a2_message_45f7a0, "8b 4c 24 04 81 ec 98 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0x9b (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. frame_seconds_avg, send_122_49ab00, list_first, list_move_back_14_497300; 1 Sprungtabelle als
// cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4601e0
__declspec(naked) int __cdecl entry_9b_message_4601e0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0xdc
        mov ecx, dword ptr [eax + 0x2c]
        push ebx
        mov ebx, dword ptr [esp + 0xec]
        push ebp
        mov ebp, dword ptr [esp + 0xf4]
        push esi
        mov esi, dword ptr [ecx + 0x8]
        cmp ebx, 0x241
        push edi
        ja L_460a72
        cmp ebx, 0x241
        jz L_460a88
        cmp ebx, 0x216
        ja L_4603bd
        jz L_4603a1
        mov eax, ebx
        dec eax
        jz L_4602c5
        dec eax
        jz L_46024c
        sub eax, 0x211
        jnz L_46028e
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x8]
        fstp dword ptr [esi + 0x8]
        jmp L_46028e
    L_46024c:
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi]
        mov ebx, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_460287
    L_460265:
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
        jnz L_460265
    L_460287:
        mov ebx, dword ptr [esp + 0xf8]
    L_46028e:
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x10c]
        mov edx, esp
        mov ecx, dword ptr [esp + 0x100]
        push ecx
        mov dword ptr [edx], ebx
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [esp + 0x100]
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
    L_4602ba:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xdc
        ret
    L_4602c5:
        fld dword ptr ds:[0x55c30c]
        mov dword ptr [esi], ebp
        mov ecx, dword ptr [esp + 0x100]
        fdiv dword ptr [ebp + 0x90]
        push ebp
        push ecx
        mov dword ptr [esi + 0xc], 0xd6
        fstp dword ptr [esi + 0x8]
        call dword ptr [unit_weapon_model_load_42d7d0]
        mov edx, eax
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x34]
        rep stosd
        mov eax, dword ptr [esp + 0x108]
        add esp, 0x8
        add eax, 0x8
        mov dword ptr [esp + 0x38], 0x0
        push 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x30], ecx
        mov dword ptr [esp + 0x48], 0x0
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x4c], 0x3f800000
        mov dword ptr [esp + 0x34], ecx
        lea ecx, dword ptr [esp + 0x30]
        mov eax, dword ptr [eax + 0x8]
        push ecx
        push 0x0
        push 0x0
        push edx
        mov dword ptr [esp + 0x48], eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        test eax, eax
        jz L_460380
        mov dword ptr [eax + 0x8], edi
        mov edx, dword ptr [esi]
        add edx, 0x30
        push eax
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_460380:
        mov eax, dword ptr [esp + 0xf0]
        push 0x0
        push 0x0
        push 0x216
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x4], eax
        jmp L_46028e
    L_4603a1:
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
        add esp, 0xdc
        ret
    L_4603bd:
        mov eax, ebx
        sub eax, 0x23b
        jz L_460716
        dec eax
        jz L_4603e6
        sub eax, 0x3
        jnz L_46028e
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xdc
        ret
    L_4603e6:
        mov ecx, dword ptr [esi + 0x4]
        lea edx, dword ptr [esp + 0x4c]
        lea eax, dword ptr [esp + 0xac]
        push edx
        push eax
        xor edi, edi
        push 0x561128
        push ecx
        mov dword ptr [esp + 0x20], edi
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jnz L_46041e
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xdc
        ret
    L_46041e:
        mov edx, dword ptr [esp + 0xdc]
        mov eax, dword ptr [esp + 0xe0]
        mov ecx, dword ptr [esp + 0xe4]
        mov dword ptr [esp + 0x2c], edx
        mov edx, dword ptr [esp + 0xac]
        mov dword ptr [esp + 0x30], eax
        mov eax, dword ptr [esp + 0xb0]
        mov dword ptr [esp + 0xa0], edx
        mov edx, dword ptr [esi]
        mov dword ptr [esp + 0x34], ecx
        mov ecx, dword ptr [esp + 0xb4]
        push edx
        mov dword ptr [esp + 0xa8], eax
        mov dword ptr [esp + 0xac], ecx
        call dword ptr [follow_link_42d7b0]
        mov ebx, eax
        add esp, 0x4
        cmp ebx, edi
        jnz L_46048a
    L_46047a:
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xdc
        ret
    L_46048a:
        mov eax, dword ptr [esp + 0xfc]
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x14], ecx
        lea ecx, dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x14]
        fsub dword ptr [esp + 0x2c]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x1c], edx
        fstp dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x1c]
        fsub dword ptr [esp + 0x34]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x20], eax
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x20]
        fsub dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x60]
        call dword ptr [vec3_normalize_53ca50]
        fstp dword ptr [esp + 0x54]
        mov eax, dword ptr [esi]
        add esp, 0x4
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [eax + 0x90]
        mov edx, dword ptr [esi + 0x8]
        push edi
        push 0x42c80000
        push 0x41200000
        push 0x3f7c1c82
        push ecx
        lea ecx, dword ptr [esp + 0x28]
        fstp dword ptr [esp]
        push edx
        push edi
        push ecx
        lea edx, dword ptr [esp + 0xc0]
        lea ecx, dword ptr [esp + 0x4c]
        push edx
        push ecx
        lea edx, dword ptr [esp + 0x38]
        lea ecx, dword ptr [esi + 0xc]
        push edx
        push ecx
        push eax
        mov eax, dword ptr [esp + 0x84]
        lea edx, dword ptr [esp + 0x88]
        push edx
        push eax
        call dword ptr [attack_check_flags_42d650]
        add esp, 0x3c
        and eax, 0xffffffdf
        jnz L_4602ba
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
        cmp eax, edi
        jz L_46047a
        mov edx, dword ptr [esi]
        mov dword ptr [esi + 0x8], edi
        mov eax, dword ptr [eax + 0x8]
        push 0xc
        mov ecx, dword ptr [edx + 0x14]
        push edi
        mov dword ptr [esp + 0x6c], ecx
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x68], edx
        mov dword ptr [esp + 0x8c], edi
        mov dword ptr [esp + 0x88], edi
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0xf8]
        add ecx, 0x20
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x70], edx
        lea edx, dword ptr [esp + 0x7c]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x78], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x94], 0x1
        mov dword ptr [esp + 0x7c], ecx
        mov dword ptr [esp + 0x98], 0x0
        mov dword ptr [esp + 0x9c], 0x3f800000
        mov dword ptr [esp + 0xa0], 0x0
        call dword ptr [fill_bytes_backward_5455a0]
        fld dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x80], 0x3f800000
        mov eax, dword ptr [esi]
        fsub dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x24]
        fsub dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x28]
        fsub dword ptr [eax + 0x28]
        lea eax, dword ptr [esp + 0x2c]
        push eax
        fstp dword ptr [esp + 0x38]
        call dword ptr [vec3_normalize_53ca50]
        mov eax, dword ptr [esp + 0x30]
        mov ecx, dword ptr [esp + 0x34]
        mov edx, dword ptr [esp + 0x38]
        mov dword ptr [esp + 0x9c], eax
        mov dword ptr [esp + 0x84], eax
        mov eax, dword ptr [esp + 0x44]
        add esp, 0x4
        mov dword ptr [esp + 0x9c], ecx
        mov dword ptr [esp + 0x84], ecx
        mov ecx, dword ptr [esp + 0x38]
        mov dword ptr [esp + 0x7c], eax
        mov ebp, esp
        mov eax, 0x113
        mov dword ptr [esp + 0xa0], edx
        mov dword ptr [esp + 0x88], edx
        mov edx, dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x74], ecx
        mov dword ptr [ebp], eax
        lea ecx, dword ptr [esp + 0x6c]
        mov dword ptr [esp + 0x78], edx
        mov dword ptr [ebp + 0x4], ecx
        xor edx, edx
        push edi
        fstp st
        mov dword ptr [ebp + 0x8], edx
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_deliver]
        add esp, 0x14
        cmp eax, edi
        jz L_4606bc
        mov ecx, dword ptr [ebx + 0x10]
        mov eax, dword ptr [eax + 0xcc]
        lea edx, dword ptr [esp + 0x14]
        push ecx
        push edx
        push 0x23c
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4606bc:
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
        jz L_460706
        push ecx
        call dword ptr [list_remove]
        mov edx, dword ptr [esp + 0x14]
    L_4606f5:
        push edx
        call dword ptr [send_114_49ae00]
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [list_nonempty_or_dispatch_42da70]
        add esp, 0xc
    L_460706:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xdc
        ret
    L_460716:
        mov ecx, dword ptr [esp + 0x100]
        lea edx, dword ptr [esp + 0x4c]
        lea eax, dword ptr [esp + 0xac]
        mov dword ptr [esp + 0x50], ecx
        mov ecx, dword ptr [esi + 0x4]
        push edx
        push eax
        xor ebp, ebp
        push 0x561128
        push ecx
        mov dword ptr [esp + 0x20], ebp
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jnz L_460759
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xdc
        ret
    L_460759:
        mov edx, dword ptr [esp + 0xdc]
        mov eax, dword ptr [esp + 0xe0]
        mov ecx, dword ptr [esp + 0xe4]
        mov dword ptr [esp + 0x20], edx
        mov edx, dword ptr [esp + 0xac]
        mov dword ptr [esp + 0x24], eax
        mov eax, dword ptr [esp + 0xb0]
        mov dword ptr [esp + 0xa0], edx
        mov edx, dword ptr [esi]
        mov dword ptr [esp + 0x28], ecx
        mov ecx, dword ptr [esp + 0xb4]
        push edx
        mov dword ptr [esp + 0xa8], eax
        mov dword ptr [esp + 0xac], ecx
        call dword ptr [follow_link_42d7b0]
        mov ebx, eax
        add esp, 0x4
        cmp ebx, ebp
        jnz L_4607c5
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xdc
        ret
    L_4607c5:
        mov edi, dword ptr [esp + 0xfc]
        lea eax, dword ptr [esp + 0x14]
        push ebp
        lea ecx, dword ptr [esp + 0x54]
        push eax
        push ecx
        push edi
        call dword ptr [locator_resolve_checked_42d5d0]
        fld dword ptr [esp + 0x24]
        fsub dword ptr [esp + 0x30]
        lea edx, dword ptr [esp + 0x64]
        push edx
        fstp dword ptr [esp + 0x68]
        fld dword ptr [esp + 0x2c]
        fsub dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x30]
        fsub dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x70]
        call dword ptr [vec3_normalize_53ca50]
        fstp dword ptr [esp + 0x60]
        mov eax, dword ptr [esi]
        add esp, 0x14
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [eax + 0x90]
        push ebp
        push 0x42c80000
        push 0x41200000
        push 0x3f7c1c82
        push ecx
        mov ecx, dword ptr [esi + 0x8]
        lea edx, dword ptr [esp + 0x28]
        fstp dword ptr [esp]
        push ecx
        push edi
        push edx
        lea ecx, dword ptr [esp + 0xc0]
        lea edx, dword ptr [esp + 0x40]
        push ecx
        push edx
        lea ecx, dword ptr [esp + 0x38]
        lea edx, dword ptr [esi + 0xc]
        push ecx
        mov ecx, dword ptr [esp + 0x78]
        push edx
        push eax
        lea eax, dword ptr [esp + 0x88]
        push eax
        push ecx
        call dword ptr [attack_check_flags_42d650]
        add esp, 0x3c
        and eax, 0xffffffdf
        jnz L_4602ba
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
        cmp eax, ebp
        jz L_46047a
        mov edx, dword ptr [esi]
        mov dword ptr [esi + 0x8], ebp
        mov eax, dword ptr [eax + 0x8]
        push 0xc
        mov ecx, dword ptr [edx + 0x14]
        push ebp
        mov dword ptr [esp + 0x6c], ecx
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x68], edx
        mov dword ptr [esp + 0x8c], ebp
        mov dword ptr [esp + 0x88], ebp
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0xf8]
        add ecx, 0x20
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x70], edx
        lea edx, dword ptr [esp + 0x7c]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x78], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x94], 0x1
        mov dword ptr [esp + 0x7c], ecx
        mov dword ptr [esp + 0x98], 0x0
        mov dword ptr [esp + 0x9c], 0x3f800000
        mov dword ptr [esp + 0xa0], 0x0
        call dword ptr [fill_bytes_backward_5455a0]
        fld dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x80], 0x3f800000
        mov eax, dword ptr [esi]
        fsub dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x24]
        fsub dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x28]
        fsub dword ptr [eax + 0x28]
        lea eax, dword ptr [esp + 0x38]
        push eax
        fstp dword ptr [esp + 0x44]
        call dword ptr [vec3_normalize_53ca50]
        fstp st
        fld dword ptr [edi + 0x90]
        mov edx, dword ptr [esp + 0x40]
        mov eax, dword ptr [esp + 0x44]
        fmul dword ptr [esp + 0x3c]
        mov ecx, dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0xa0], edx
        mov edx, dword ptr [esp + 0x34]
        mov dword ptr [esp + 0xa4], eax
        fstp dword ptr [esp + 0x84]
        fld dword ptr [edi + 0x90]
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [esp + 0x7c], edx
        fmul dword ptr [esp + 0x40]
        xor edx, edx
        add esp, 0x4
        mov dword ptr [esp + 0x98], ecx
        mov ecx, dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x84]
        fld dword ptr [edi + 0x90]
        mov dword ptr [esp + 0x7c], eax
        mov ebp, esp
        mov eax, 0x113
        mov dword ptr [esp + 0x74], ecx
        fmul dword ptr [esp + 0x40]
        mov dword ptr [ebp], eax
        lea ecx, dword ptr [esp + 0x6c]
        push edx
        mov dword ptr [ebp + 0x4], ecx
        fstp dword ptr [esp + 0x8c]
        mov dword ptr [ebp + 0x8], edx
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_deliver]
        add esp, 0x14
        test eax, eax
        jz L_460a30
        mov ecx, dword ptr [ebx + 0x10]
        mov edx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x30], ecx
        mov ecx, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x34], edx
        mov edx, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x38], ecx
        lea ecx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x3c], edx
        mov edx, dword ptr [eax + 0xcc]
        push 0x0
        push ecx
        push 0x23b
        push edx
        mov dword ptr [esp + 0x3c], edi
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_460a30:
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
        jz L_460706
        push ecx
        call dword ptr [list_remove]
        mov edx, dword ptr [esp + 0x14]
        jmp L_4606f5
    L_460a72:
        lea eax, dword ptr [ebx - 0x244]
        cmp eax, 0xb
        ja L_46028e
        cmp eax, 0
        je L_460ab9
        cmp eax, 1
        je L_460a95
        cmp eax, 2
        je L_460afa
        cmp eax, 3
        je L_460c59
        cmp eax, 4
        je L_460aa3
        cmp eax, 5
        je L_46028e
        cmp eax, 6
        je L_46028e
        cmp eax, 7
        je L_46028e
        cmp eax, 8
        je L_46028e
        cmp eax, 9
        je L_46028e
        cmp eax, 10
        je L_46028e
        cmp eax, 11
        je L_460a88
        int 3  // Sprungtabelle 0x460c80 (12 Einträge), eax vorher geprüft
    L_460a88:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xdc
        ret
    L_460a95:
        mov eax, dword ptr [esi + 0xc]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xdc
        ret
    L_460aa3:
        mov ecx, dword ptr [esi]
        push ecx
        call dword ptr [has_matching_entry_42d990]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xdc
        ret
    L_460ab9:
        mov edx, dword ptr [esi]
        push edx
        call dword ptr [entry_consume_dispatch_113_42e050]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_460aed
        mov esi, dword ptr [esi + 0x4]
        test esi, esi
        jz L_460aed
        mov eax, dword ptr [esp + 0xfc]
        test eax, eax
        jnz L_460aed
        add esi, 0x18
        push esi
        push 0x2ea
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_460aed:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xdc
        ret
    L_460afa:
        mov eax, ebp
        dec eax
        jz L_460bef
        dec eax
        jz L_460b85
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0xf8]
        test ecx, ecx
        jz L_46028e
        mov eax, dword ptr [eax + 0x1c]
        mov ecx, dword ptr [ecx + 0x1c]
        push eax
        push 0x0
        push ecx
        call dword ptr [command_allowed_42cf10]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_46028e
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
        jz L_46028e
        test eax, eax
        jz L_46028e
        mov edx, dword ptr [eax + 0x8]
        mov eax, dword ptr [edi + 0x8]
        push 0x56125c
        push 0x561258
        push 0x0
        push 0x0
        push edx
        push eax
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_46028e
    L_460b85:
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ecx + 0xf8]
        test eax, eax
        jz L_46028e
        mov eax, dword ptr [eax + 0xf8]
        test eax, eax
        jz L_46028e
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
        jz L_46028e
        test eax, eax
        jz L_46028e
        mov eax, dword ptr [eax + 0x8]
        mov ecx, dword ptr [edi + 0x8]
        push 0x56125c
        push 0x565398
        push 0x0
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_46028e
    L_460bef:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0xf8]
        test eax, eax
        jz L_46028e
        mov eax, dword ptr [eax + 0xf8]
        test eax, eax
        jz L_46028e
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
        jz L_46028e
        test eax, eax
        jz L_46028e
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [edi + 0x8]
        push 0x56125c
        push 0x565394
        push 0x0
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_46028e
    L_460c59:
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_46028e
        mov ecx, dword ptr [eax + 0x8]
        push ecx
        call dword ptr [partner_release_541ac0]
        add esp, 0x4
        jmp L_46028e
    }
}
RE_HOOK(0x4601e0, entry_9b_message_4601e0, "8b 44 24 04 81 ec dc 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0x9d (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. frame_seconds_avg, message_on_2_release_notify_538140, node_release_492030,
// beam_update_461450; Texte "sprites/effects/lightcannon.", "sprites/effects/muzzlf03.ppm"; 1 Sprungtabelle als
// cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x461ef0
__declspec(naked) int __cdecl entry_9d_message_461ef0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x8c
        push ebx
        push ebp
        push esi
        push edi
        call dword ptr [frame_seconds_avg]
        mov ecx, dword ptr [esp + 0xa0]
        xor ebp, ebp
        fstp st
        mov eax, dword ptr [ecx + 0x2c]
        cmp eax, ebp
        jnz L_461f4f
        mov edx, dword ptr [esp + 0xa8]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], edx
        mov edx, dword ptr [esp + 0xb8]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0xbc]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0xb0]
        push eax
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_461f4f:
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0xa8]
        mov edi, dword ptr [esp + 0xac]
        cmp eax, 0x23f
        ja L_462673
        cmp eax, 0x23f
        jz L_4622ac
        cmp eax, 0x213
        ja L_46221b
        jz L_46220b
        dec eax
        jz L_462082
        dec eax
        jz L_46200e
        sub eax, 0xe
        jnz L_462871
        lea ebx, dword ptr [esi + 0x1c]
        mov edx, 0x1
        mov eax, ebx
        mov ecx, 0x5
    L_461fa9:
        cmp dword ptr [eax], ebp
        jz L_461faf
        xor edx, edx
    L_461faf:
        add eax, 0x4
        dec ecx
        jnz L_461fa9
        cmp edx, ebp
        jz L_461fd2
        mov eax, dword ptr [esi + 0x148]
        cmp eax, ebp
        jz L_461fd2
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x148], ebp
    L_461fd2:
        cmp dword ptr [esi + 0x148], ebp
        jz L_462871
        mov eax, dword ptr [edi + 0x10]
        dec eax
        jnz L_462871
        xor edi, edi
    L_461fea:
        cmp dword ptr [ebx], ebp
        jz L_462000
        mov ecx, dword ptr [esp + 0xac]
        push edi
        push esi
        push ecx
        call dword ptr [beam_update_461450]
        add esp, 0xc
    L_462000:
        inc edi
        add ebx, 0x4
        cmp edi, 0x5
        jc L_461fea
        jmp L_462871
    L_46200e:
        lea edi, dword ptr [esi + 0x154]
        mov ebx, 0x5
    L_462019:
        mov eax, dword ptr [edi]
        cmp eax, ebp
        jz L_462028
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
    L_462028:
        add edi, 0x4
        dec ebx
        jnz L_462019
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi]
        mov edi, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebp
        jz L_462060
    L_462047:
        push eax
        push edi
        call dword ptr [list_move_back_14_497300]
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0xc
        cmp eax, ebp
        jnz L_462047
    L_462060:
        mov eax, dword ptr [esi + 0x148]
        cmp eax, ebp
        jz L_462871
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x148], ebp
        jmp L_462871
    L_462082:
        fld dword ptr ds:[0x55c30c]
        mov dword ptr [esi], edi
        mov dword ptr [esi + 0x148], ebp
        fdiv dword ptr [edi + 0x90]
        mov dword ptr [esi + 0x14c], ebp
        lea eax, dword ptr [esi + 0x30]
        mov ecx, 0x5
        or edi, 0xffffffff
        fstp dword ptr [esi + 0x18]
    L_4620aa:
        mov dword ptr [eax + 0x14], ebp
        mov dword ptr [eax], ebp
        mov dword ptr [eax + 0xa0], ebp
        mov dword ptr [eax + 0x104], edi
        mov dword ptr [eax + 0xf0], ebp
        mov dword ptr [eax - 0x14], ebp
        mov dword ptr [eax + 0x124], ebp
        add eax, 0x4
        dec ecx
        jnz L_4620aa
        mov ecx, dword ptr [esi]
        mov dword ptr [esi + 0x150], 0xd6
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_in_set_42d420]
        add esp, 0x4
        test eax, eax
        jz L_4620f5
        mov dword ptr [esi + 0x14], 0xffff4020
        jmp L_4620f8
    L_4620f5:
        mov dword ptr [esi + 0x14], edi
    L_4620f8:
        mov eax, dword ptr [esi]
        mov ebx, dword ptr [esp + 0xb0]
        push eax
        push ebx
        call dword ptr [unit_weapon_model_load_42d7d0]
        mov edx, eax
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x64]
        add ebx, 0x8
        add esp, 0x8
        rep stosd
        mov ecx, dword ptr [ebx]
        push ebp
        mov dword ptr [esp + 0x60], ecx
        mov dword ptr [esp + 0x6c], 0x0
        mov eax, dword ptr [ebx + 0x4]
        mov dword ptr [esp + 0x70], 0x0
        mov dword ptr [esp + 0x64], eax
        lea eax, dword ptr [esp + 0x60]
        mov ecx, dword ptr [ebx + 0x8]
        push eax
        mov dword ptr [esp + 0x6c], ecx
        push ebp
        fld dword ptr [esp + 0x70]
        fadd dword ptr ds:[0x55c3b4]
        push ebp
        push edx
        mov dword ptr [esp + 0x84], 0x0
        mov dword ptr [esp + 0x88], 0x0
        mov dword ptr [esp + 0x8c], 0x3f800000
        fstp dword ptr [esp + 0x78]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        cmp eax, ebp
        jz L_4621aa
        mov dword ptr [eax + 0x8], edi
        mov ecx, dword ptr [esi]
        add ecx, 0x30
        push eax
        push ecx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_4621aa:
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        push 0x1
        push 0x5b1c14
        push 0x56542c
        mov edi, dword ptr [edx + 0x8]
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        add esp, 0x10
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esi + 0x8]
        push 0x1
        push ecx
        mov edi, dword ptr [eax + 0x8]
        push 0x56540c
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov edx, dword ptr [esp + 0xb0]
        push ebp
        push ebp
        push 0x216
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x20
        mov dword ptr [esi + 0x4], eax
        jmp L_462871
    L_46220b:
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x18]
        fstp dword ptr [esi + 0x18]
        jmp L_462871
    L_46221b:
        sub eax, 0x216
        jz L_462657
        sub eax, 0x25
        jz L_4622bc
        sub eax, 0x3
        jnz L_462871
        mov ebx, dword ptr [esp + 0xb0]
        cmp ebx, ebp
        jz L_462366
        mov eax, dword ptr [esi]
        cmp dword ptr [eax + 0xf8], ebp
        jz L_462366
        mov edi, dword ptr [esp + 0xac]
        lea ecx, dword ptr [esp + 0x50]
        lea edx, dword ptr [esp + 0x30]
        push ecx
        lea eax, dword ptr [esi + edi*4 + 0x134]
        push edx
        push eax
        push ebx
        call dword ptr [locator_resolve_checked_42d5d0]
        lea edx, dword ptr [edi + edi*2 + 0x39]
        lea ecx, dword ptr [esp + 0x60]
        push ecx
        lea ecx, dword ptr [esp + 0x44]
        lea eax, dword ptr [esi + edx*4]
        mov edx, dword ptr [esi]
        push eax
        push ecx
        push ebp
        push ebx
        push edx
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
        add esp, 0x3c
        mov dword ptr [esi + edi*4 + 0xd0], ebp
    L_4622ac:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_4622bc:
        mov eax, dword ptr [esp + 0xb0]
        mov dword ptr [esp + 0x10], ebp
        mov dword ptr [esp + 0x3c], eax
        xor edi, edi
        lea eax, dword ptr [esi + 0x1c]
    L_4622d0:
        cmp dword ptr [eax], ebp
        jz L_4622ed
        inc edi
        add eax, 0x4
        cmp edi, 0x5
        jc L_4622d0
        mov eax, 0x40
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_4622ed:
        mov eax, dword ptr [esi + 0x4]
        lea ecx, dword ptr [esp + 0x20]
        lea edx, dword ptr [esp + 0x5c]
        push ecx
        push edx
        push 0x561128
        push eax
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jnz L_46231c
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_46231c:
        mov ecx, dword ptr [esp + 0x8c]
        mov edx, dword ptr [esp + 0x90]
        mov eax, dword ptr [esp + 0x94]
        mov dword ptr [esp + 0x14], ecx
        mov ecx, dword ptr [esp + 0x5c]
        mov dword ptr [esp + 0x18], edx
        mov edx, dword ptr [esp + 0x60]
        mov dword ptr [esp + 0x24], ecx
        mov ecx, dword ptr [esi]
        mov dword ptr [esp + 0x1c], eax
        mov eax, dword ptr [esp + 0x64]
        push ecx
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x30], eax
        call dword ptr [follow_link_42d7b0]
        mov ebx, eax
        add esp, 0x4
        cmp ebx, ebp
        jnz L_462376
    L_462366:
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_462376:
        lea edx, dword ptr [esp + 0x30]
        push ebp
        mov ebp, dword ptr [esp + 0xb0]
        lea eax, dword ptr [esp + 0x40]
        push edx
        push eax
        push ebp
        call dword ptr [locator_resolve_checked_42d5d0]
        fld dword ptr [esp + 0x40]
        fsub dword ptr [esp + 0x24]
        lea ecx, dword ptr [esp + 0x60]
        push ecx
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x48]
        fsub dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x68]
        fld dword ptr [esp + 0x4c]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x6c]
        call dword ptr [vec3_normalize_53ca50]
        mov eax, dword ptr [esi]
        add esp, 0x14
        fstp dword ptr [esp + 0x20]
        mov edx, dword ptr [eax + 0xf8]
        mov dword ptr [esp + 0x40], 0x3f5ddd6e
        cmp dword ptr [edx + 0x1c], 0xc2
        jz L_4623e4
        mov dword ptr [esp + 0x40], 0x3f7c1c82
    L_4623e4:
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c4cc]
        fld dword ptr [esp + 0x28]
        fmul dword ptr ds:[0x55c4cc]
        mov edx, dword ptr [esp + 0x40]
        push ebx
        fstp dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x30]
        fmul dword ptr ds:[0x55c4cc]
        fstp dword ptr [esp + 0x50]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x4c]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x50]
        fadd dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x50]
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [eax + 0x90]
        mov ecx, dword ptr [ebx + 0x78]
        push ecx
        push 0x3fc00000
        push edx
        push ecx
        mov ecx, dword ptr [esi + 0x18]
        lea edx, dword ptr [esp + 0x44]
        fstp dword ptr [esp]
        push ecx
        push ebp
        push edx
        lea ecx, dword ptr [esp + 0x44]
        lea edx, dword ptr [esp + 0x64]
        push ecx
        push edx
        lea ecx, dword ptr [esp + 0x38]
        lea edx, dword ptr [esi + 0x150]
        push ecx
        mov ecx, dword ptr [esp + 0x4c]
        push edx
        push eax
        lea eax, dword ptr [esp + 0x84]
        push eax
        push ecx
        call dword ptr [attack_check_flags_42d650]
        mov ebx, eax
        add esp, 0x3c
        test ebx, ebx
        jnz L_4625f8
        mov edx, dword ptr [ebp + 0x10]
        mov eax, dword ptr [esp + 0x3c]
        lea ecx, dword ptr [edi + edi*2 + 0x39]
        mov dword ptr [esi + edi*4 + 0xd0], edx
        fld dword ptr [esp + 0x20]
        mov dword ptr [esi + edi*4 + 0x134], eax
        mov eax, dword ptr [esp + 0x24]
        lea edx, dword ptr [esi + ecx*4]
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x2c]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
        fstp dword ptr [esi + edi*4 + 0x30]
        mov dword ptr [esi + edi*4 + 0x120], 0x1
        mov eax, dword ptr [esi + 0x148]
        test eax, eax
        jnz L_4624f7
        mov ecx, dword ptr [esp + 0xa0]
        push 0x1
        push 0x1
        push ebx
        push ecx
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [esi + 0x148], eax
    L_4624f7:
        lea edx, dword ptr [edi + edi*2]
        lea eax, dword ptr [esi + edx*8]
        mov edx, dword ptr [esp + 0x14]
        lea ecx, dword ptr [eax + 0x58]
        add eax, 0x64
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x18]
        mov dword ptr [ecx + 0x4], edx
        mov edx, dword ptr [esp + 0x1c]
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0x30]
        mov edx, dword ptr [esp + 0x34]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x38]
        mov dword ptr [eax + 0x4], edx
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esi + edi*4 + 0x154]
        test eax, eax
        jnz L_46255e
        push 0x0
        push 0x1
        push 0xff8800ff
        lea edx, dword ptr [esp + 0x20]
        push 0x40e00000
        push edx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [light_entry_add_53ed30]
        add esp, 0x18
        mov dword ptr [esi + edi*4 + 0x154], eax
    L_46255e:
        mov dword ptr [esi + 0x18], 0x0
        mov dword ptr [esi + edi*4 + 0x1c], 0x1
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_46257e
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_46257e:
        jz L_46258c
        lea eax, dword ptr [esp + 0x14]
        push eax
        push 0x2cc
        jmp L_462596
    L_46258c:
        lea ecx, dword ptr [esp + 0x14]
        push ecx
        push 0x2cd
    L_462596:
        call dword ptr [sound_play_slot_plain_4f4870]
        mov edx, dword ptr [esi]
        mov eax, dword ptr [esp + 0x18]
        add esp, 0x8
        fld dword ptr [edx + 0x98]
        fadd dword ptr [eax + 0x98]
        fstp dword ptr [eax + 0x98]
        mov ecx, dword ptr [esp + 0x10]
        fld dword ptr [ecx + 0x98]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_4625e8
        push ecx
        call dword ptr [list_remove]
        mov eax, dword ptr [esp + 0x14]
        push eax
        call dword ptr [send_114_49ae00]
        mov ecx, dword ptr [esi]
        push ecx
        call dword ptr [list_nonempty_or_dispatch_42da70]
        add esp, 0xc
    L_4625e8:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_4625f8:
        cmp ebx, 0x80
        jnz L_46264a
        mov edx, dword ptr [esi]
        mov eax, dword ptr [esp + 0x10]
        fld dword ptr [edx + 0x98]
        fadd dword ptr [eax + 0x98]
        fstp dword ptr [eax + 0x98]
        mov ecx, dword ptr [esp + 0x10]
        fld dword ptr [ecx + 0x98]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_46264a
        push ecx
        call dword ptr [list_remove]
        mov eax, dword ptr [esp + 0x14]
        push eax
        call dword ptr [send_114_49ae00]
        mov ecx, dword ptr [esi]
        push ecx
        call dword ptr [list_nonempty_or_dispatch_42da70]
        add esp, 0xc
    L_46264a:
        mov eax, ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_462657:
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
        add esp, 0x8c
        ret
    L_462673:
        add eax, 0xfffffdbf
        cmp eax, 0xe
        ja L_462871
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4628d8]
        cmp ecx, 0
        je L_462690
        cmp ecx, 1
        je L_4626d4
        cmp ecx, 2
        je L_4626a0
        cmp ecx, 3
        je L_462713
        cmp ecx, 4
        je L_462853
        cmp ecx, 5
        je L_4626be
        cmp ecx, 6
        je L_4626b1
        cmp ecx, 7
        je L_462871
        int 3  // Sprungtabelle 0x4628b8 (8 Einträge), ecx vorher geprüft
    L_462690:
        mov eax, 0x2
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_4626a0:
        mov eax, dword ptr [esi + 0x150]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_4626b1:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_4626be:
        mov edx, dword ptr [esi]
        push edx
        call dword ptr [has_matching_entry_42d990]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_4626d4:
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [entry_consume_dispatch_113_42e050]
        mov edi, eax
        add esp, 0x4
        cmp edi, ebp
        jz L_462706
        mov esi, dword ptr [esi + 0x4]
        cmp esi, ebp
        jz L_462706
        cmp dword ptr [esp + 0xac], ebp
        jnz L_462706
        add esi, 0x18
        push esi
        push 0x2ec
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_462706:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_462713:
        mov eax, edi
        dec eax
        jz L_4627fe
        dec eax
        mov eax, dword ptr [esi]
        jz L_46279b
        mov ecx, dword ptr [eax + 0xf8]
        cmp ecx, ebp
        jz L_462871
        mov edx, dword ptr [eax + 0x1c]
        mov eax, dword ptr [ecx + 0x1c]
        push edx
        push ebp
        push eax
        call dword ptr [command_allowed_42cf10]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_462871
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
        cmp edi, ebp
        jz L_462871
        cmp eax, ebp
        jz L_462871
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [edi + 0x8]
        push 0x5653a0
        push 0x561258
        push ebp
        push ebp
        push ecx
        push edx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_462871
    L_46279b:
        mov eax, dword ptr [eax + 0xf8]
        cmp eax, ebp
        jz L_462871
        mov eax, dword ptr [eax + 0xf8]
        cmp eax, ebp
        jz L_462871
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov ecx, dword ptr [esi]
        mov edi, eax
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x8
        cmp edi, ebp
        jz L_462871
        cmp eax, ebp
        jz L_462871
        mov edx, dword ptr [eax + 0x8]
        mov eax, dword ptr [edi + 0x8]
        push 0x56539c
        push 0x565398
        push ebp
        push ebp
        push edx
        push eax
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_462871
    L_4627fe:
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ecx + 0xf8]
        cmp eax, ebp
        jz L_462871
        mov eax, dword ptr [eax + 0xf8]
        cmp eax, ebp
        jz L_462871
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov edx, dword ptr [esi]
        mov edi, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x8
        cmp edi, ebp
        jz L_462871
        cmp eax, ebp
        jz L_462871
        mov eax, dword ptr [eax + 0x8]
        mov ecx, dword ptr [edi + 0x8]
        push 0x56539c
        push 0x565394
        push ebp
        push ebp
        push eax
        push ecx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_462871
    L_462853:
        mov edx, dword ptr [esi]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebp
        jz L_462871
        mov eax, dword ptr [eax + 0x8]
        push eax
        call dword ptr [partner_release_541ac0]
        add esp, 0x4
    L_462871:
        mov edx, dword ptr [esp + 0xa8]
        mov eax, dword ptr [esp + 0xac]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0xbc]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esp + 0xb0]
        push eax
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0xb0]
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    }
}
RE_HOOK(0x461ef0, entry_9d_message_461ef0, "81 ec 8c 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0x9c (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. frame_seconds_avg, draw_quad_line_4628f0, table_5bb148_int, global_5b7f14_get; Texte
// "sprites/effects/fx_02.ppm"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt
// und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x462c80
__declspec(naked) int __cdecl entry_9c_message_462c80(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x98
        push ebx
        push esi
        push edi
        call dword ptr [frame_seconds_avg]
        mov eax, dword ptr [esp + 0xa8]
        mov edi, dword ptr [esp + 0xb0]
        fstp dword ptr [esp + 0x10]
        mov ecx, dword ptr [eax + 0x2c]
        mov ebx, dword ptr [esp + 0xb4]
        cmp edi, 0x241
        mov esi, dword ptr [ecx + 0x8]
        ja L_463367
        cmp edi, 0x241
        jz L_46337d
        cmp edi, 0x213
        ja L_462fc3
        jz L_462f79
        mov eax, edi
        dec eax
        jz L_462e32
        dec eax
        jz L_462dc9
        sub eax, 0xe
        jnz L_463441
        mov eax, dword ptr [ebx + 0x10]
        dec eax
        jnz L_462da9
        mov edx, dword ptr [esi + 0x38]
        lea eax, dword ptr [esi + 0x2c]
        push edx
        lea ecx, dword ptr [esi + 0x10]
        push eax
        push ecx
        push ebx
        call dword ptr [draw_quad_line_4628f0]
        mov eax, dword ptr [esi + 0x3c]
        add esp, 0x10
        test eax, eax
        jnz L_462da9
        lea edx, dword ptr [esi + 0x1c]
        push 0x180a88
        mov dword ptr [esi + 0x3c], 0x1
        mov dword ptr [esp + 0x50], 0x0
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x44], eax
        mov eax, dword ptr [esi + 0x38]
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x48], ecx
        lea ecx, dword ptr [esp + 0x14]
        mov edx, dword ptr [edx + 0x8]
        push ecx
        mov dword ptr [esp + 0x50], edx
        push 0x3f800000
        push 0x3f800000
        lea edx, dword ptr [esp + 0x50]
        push 0x3f800000
        push edx
        push 0x17
        mov dword ptr [esp + 0x74], 0x3f800000
        mov dword ptr [esp + 0x2c], eax
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        test eax, eax
        jz L_462da9
        push esi
        push 0x462c10
        push eax
        call dword ptr [fields58_5c_set_538ee0]
        add esp, 0xc
    L_462da9:
        mov eax, dword ptr [esi + 0x28]
        test eax, eax
        jz L_463441
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x28], 0x0
        jmp L_463441
    L_462dc9:
        mov eax, dword ptr [esi + 0x48]
        test eax, eax
        jl L_462de0
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0x48], 0xffffffff
    L_462de0:
        call dword ptr [send_122_49ab00]
        mov edi, eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_462e12
    L_462df9:
        push eax
        push edi
        call dword ptr [list_move_back_14_497300]
        mov ecx, dword ptr [esi]
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0xc
        test eax, eax
        jnz L_462df9
    L_462e12:
        mov eax, dword ptr [esi + 0x28]
        test eax, eax
        jz L_46343a
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x28], 0x0
        jmp L_46343a
    L_462e32:
        mov dword ptr [esi], ebx
        mov dword ptr [esi + 0x28], 0x0
        mov dword ptr [esi + 0x30], 0xd6
        mov edx, dword ptr [ebx + 0x90]
        or edi, 0xffffffff
        mov dword ptr [esi + 0x8], edx
        mov dword ptr [esi + 0x2c], 0x0
        mov dword ptr [esi + 0x34], 0x0
        mov dword ptr [esi + 0x3c], 0x0
        mov dword ptr [esi + 0x44], edi
        mov dword ptr [esi + 0x48], edi
        mov eax, dword ptr [ebx + 0x1c]
        push eax
        call dword ptr [id_in_set_42d420]
        add esp, 0x4
        test eax, eax
        jz L_462e82
        mov dword ptr [esi + 0x38], 0xffff4020
        jmp L_462e85
    L_462e82:
        mov dword ptr [esi + 0x38], edi
    L_462e85:
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [esp + 0xb8]
        push ecx
        push edx
        call dword ptr [unit_weapon_model_load_42d7d0]
        mov edx, eax
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x48]
        rep stosd
        mov eax, dword ptr [esp + 0xc0]
        add esp, 0x8
        add eax, 0x8
        mov dword ptr [esp + 0x4c], 0x0
        push 0x0
        mov dword ptr [esp + 0x54], 0x0
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x44], ecx
        mov dword ptr [esp + 0x5c], 0x0
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x60], 0x3f800000
        mov dword ptr [esp + 0x48], ecx
        lea ecx, dword ptr [esp + 0x44]
        mov eax, dword ptr [eax + 0x8]
        push ecx
        mov dword ptr [esp + 0x50], eax
        push 0x0
        fld dword ptr [esp + 0x54]
        fadd dword ptr ds:[0x55c3b4]
        push 0x0
        push edx
        fstp dword ptr [esp + 0x5c]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        test eax, eax
        jz L_462f38
        mov dword ptr [eax + 0x8], edi
        mov edx, dword ptr [esi]
        add edx, 0x30
        push eax
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_462f38:
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        push 0x1
        push 0x5b1c18
        push 0x56544c
        mov edi, dword ptr [eax + 0x8]
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov ecx, dword ptr [esp + 0xb8]
        push 0x0
        push 0x0
        push 0x216
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x20
        mov dword ptr [esi + 0x4], eax
        jmp L_46343a
    L_462f79:
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x34]
        fstp dword ptr [esi + 0x34]
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x8]
        fstp dword ptr [esi + 0x8]
        fld dword ptr [esi + 0x34]
        fcomp dword ptr ds:[0x55c320]
        fnstsw ax
        test ah, 0x41
        jnz L_463441
        mov eax, dword ptr [esi + 0x48]
        test eax, eax
        jl L_463441
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0x48], 0xffffffff
        jmp L_463441
    L_462fc3:
        mov eax, edi
        sub eax, 0x216
        jz L_46334c
        sub eax, 0x25
        jz L_462fed
        sub eax, 0x4
        jnz L_463441
        mov eax, 0x1
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_462fed:
        mov edx, dword ptr [esp + 0xb8]
        lea eax, dword ptr [esp + 0x14]
        lea ecx, dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x18], edx
        mov edx, dword ptr [esi + 0x4]
        push eax
        push ecx
        push 0x561128
        push edx
        mov dword ptr [esp + 0x1c], 0x0
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jnz L_46302e
        mov eax, 0x100
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_46302e:
        mov eax, dword ptr [esp + 0x70]
        mov ecx, dword ptr [esp + 0x74]
        mov edx, dword ptr [esp + 0x78]
        mov dword ptr [esp + 0x80], eax
        mov eax, dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x84], ecx
        mov ecx, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x34], eax
        mov eax, dword ptr [esi]
        mov dword ptr [esp + 0x88], edx
        mov edx, dword ptr [esp + 0x48]
        push eax
        mov dword ptr [esp + 0x3c], ecx
        mov dword ptr [esp + 0x40], edx
        call dword ptr [follow_link_42d7b0]
        mov ebx, eax
        add esp, 0x4
        test ebx, ebx
        jnz L_463087
        mov eax, 0x100
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_463087:
        mov edi, dword ptr [esp + 0xb4]
        lea ecx, dword ptr [esp + 0x98]
        lea edx, dword ptr [esp + 0x1c]
        push ecx
        lea eax, dword ptr [esp + 0x1c]
        push edx
        push eax
        push edi
        call dword ptr [locator_resolve_checked_42d5d0]
        fld dword ptr [esp + 0x2c]
        fsub dword ptr [esp + 0x80]
        lea ecx, dword ptr [esp + 0x9c]
        push ecx
        fstp dword ptr [esp + 0xa0]
        fld dword ptr [esp + 0x34]
        fsub dword ptr [esp + 0x88]
        fstp dword ptr [esp + 0xa4]
        fld dword ptr [esp + 0x38]
        fsub dword ptr [esp + 0x8c]
        fstp dword ptr [esp + 0xa8]
        call dword ptr [vec3_normalize_53ca50]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x48]
        fmul dword ptr ds:[0x55c4cc]
        fld dword ptr [esp + 0x4c]
        fmul dword ptr ds:[0x55c4cc]
        mov eax, dword ptr [esi]
        push ebx
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esp + 0x54]
        fmul dword ptr ds:[0x55c4cc]
        fstp dword ptr [esp + 0x48]
        fadd dword ptr [esp + 0x88]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x44]
        fadd dword ptr [esp + 0x8c]
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esp + 0x48]
        fadd dword ptr [esp + 0x90]
        fstp dword ptr [esp + 0x48]
        mov edx, dword ptr [ebx + 0x78]
        mov ecx, dword ptr [eax + 0x90]
        push edx
        mov edx, dword ptr [esi + 0x8]
        push 0x3fa00000
        push 0x3f7c1c82
        push ecx
        push edx
        lea ecx, dword ptr [esp + 0x48]
        push edi
        push ecx
        lea edx, dword ptr [esp + 0x68]
        lea ecx, dword ptr [esp + 0x5c]
        push edx
        push ecx
        lea edx, dword ptr [esp + 0x48]
        lea ecx, dword ptr [esi + 0x30]
        push edx
        push ecx
        push eax
        mov eax, dword ptr [esp + 0x5c]
        lea edx, dword ptr [esp + 0xd4]
        push edx
        push eax
        call dword ptr [attack_check_flags_42d650]
        mov ebx, eax
        add esp, 0x50
        test ebx, ebx
        jnz L_4632ea
        mov edx, dword ptr [esp + 0x18]
        mov dword ptr [esi + 0x34], eax
        fld dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x8], eax
        mov ecx, dword ptr [edi + 0x10]
        mov eax, dword ptr [esp + 0xc]
        mov dword ptr [esi + 0x40], ecx
        mov ecx, dword ptr [esi]
        mov dword ptr [esi + 0x44], edx
        fmul dword ptr [ecx + 0x98]
        fadd dword ptr [eax + 0x98]
        fstp dword ptr [eax + 0x98]
        mov ecx, dword ptr [esp + 0xc]
        fld dword ptr [ecx + 0x98]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_4631f2
        push ecx
        call dword ptr [list_remove]
        mov edx, dword ptr [esp + 0x10]
        push edx
        call dword ptr [send_114_49ae00]
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [list_nonempty_or_dispatch_42da70]
        add esp, 0xc
    L_4631f2:
        mov ecx, dword ptr [esp + 0x80]
        mov edx, dword ptr [esp + 0x84]
        lea eax, dword ptr [esi + 0x10]
        lea ebx, dword ptr [esi + 0x1c]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x88]
        mov dword ptr [eax + 0x4], edx
        mov edx, ebx
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esp + 0x1c]
        mov ecx, dword ptr [esp + 0x20]
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
        mov eax, dword ptr [esi + 0x28]
        test eax, eax
        jnz L_463251
        mov ecx, dword ptr [esp + 0xa8]
        push 0x1
        push 0x1
        push 0x0
        push ecx
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [esi + 0x28], eax
    L_463251:
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000003
        jns L_463262
        dec eax
        or eax, 0xfffffffc
        inc eax
    L_463262:
        dec eax
        jz L_463281
        dec eax
        jz L_463275
        dec eax
        jnz L_46328d
        fld dword ptr [ebx]
        fadd dword ptr ds:[0x55c5c0]
        fstp dword ptr [ebx]
    L_463275:
        fld dword ptr [esi + 0x20]
        fadd dword ptr ds:[0x55c5c0]
        fstp dword ptr [esi + 0x20]
    L_463281:
        fld dword ptr [esi + 0x24]
        fadd dword ptr ds:[0x55c5c0]
        fstp dword ptr [esi + 0x24]
    L_46328d:
        lea edx, dword ptr [esp + 0x98]
        lea eax, dword ptr [esp + 0x34]
        push edx
        mov edx, dword ptr [esi]
        lea ecx, dword ptr [esp + 0x20]
        push eax
        push ecx
        push 0x0
        push edi
        push edx
        call dword ptr [fn_4a5280]
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [edi + 0x1c]
        push 0x0
        push edx
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        push eax
        push ecx
        call dword ptr [send_235_42df10]
        mov eax, dword ptr [esi + 0x48]
        add esp, 0x2c
        test eax, eax
        jge L_4632db
        lea eax, dword ptr [esi + 0x10]
        push eax
        push 0x2d5
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov dword ptr [esi + 0x48], eax
    L_4632db:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_4632ea:
        cmp ebx, 0x80
        jnz L_463340
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esp + 0xc]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [ecx + 0x98]
        fadd dword ptr [eax + 0x98]
        fstp dword ptr [eax + 0x98]
        mov ecx, dword ptr [esp + 0xc]
        fld dword ptr [ecx + 0x98]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_463340
        push ecx
        call dword ptr [list_remove]
        mov edx, dword ptr [esp + 0x10]
        push edx
        call dword ptr [send_114_49ae00]
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [list_nonempty_or_dispatch_42da70]
        add esp, 0xc
    L_463340:
        mov eax, ebx
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_46334c:
        mov ecx, dword ptr [esi]
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        mov eax, dword ptr [eax + 0x8]
        add esp, 0x4
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_463367:
        lea eax, dword ptr [edi - 0x244]
        cmp eax, 0xb
        ja L_463441
        cmp eax, 0
        je L_4633ab
        cmp eax, 1
        je L_463389
        cmp eax, 2
        je L_4633c0
        cmp eax, 3
        je L_463529
        cmp eax, 4
        je L_463396
        cmp eax, 5
        je L_463441
        cmp eax, 6
        je L_463441
        cmp eax, 7
        je L_463441
        cmp eax, 8
        je L_463441
        cmp eax, 9
        je L_463441
        cmp eax, 10
        je L_463441
        cmp eax, 11
        je L_46337d
        int 3  // Sprungtabelle 0x463550 (12 Einträge), eax vorher geprüft
    L_46337d:
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_463389:
        mov eax, dword ptr [esi + 0x30]
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_463396:
        mov edx, dword ptr [esi]
        push edx
        call dword ptr [has_matching_entry_42d990]
        add esp, 0x4
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_4633ab:
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [entry_consume_dispatch_113_42e050]
        add esp, 0x4
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_4633c0:
        mov eax, ebx
        dec eax
        jz L_4634c7
        dec eax
        mov eax, dword ptr [esi]
        jz L_463477
        mov ecx, dword ptr [eax + 0xf8]
        test ecx, ecx
        jz L_463441
        mov edx, dword ptr [eax + 0x1c]
        mov eax, dword ptr [ecx + 0x1c]
        push edx
        push 0x0
        push eax
        call dword ptr [command_allowed_42cf10]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_463441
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
        test edi, edi
        jz L_46343a
        test eax, eax
        jz L_46343a
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [edi + 0x8]
        push 0x56125c
        push 0x561258
        push 0x0
        push 0x0
        push ecx
        push edx
    L_463432:
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
    L_46343a:
        mov edi, dword ptr [esp + 0xb0]
    L_463441:
        sub esp, 0xc
        mov edx, dword ptr [esp + 0xc4]
        mov ecx, esp
        mov eax, dword ptr [esp + 0xb8]
        push eax
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], ebx
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0xb8]
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebx
        add esp, 0x98
        ret
    L_463477:
        mov eax, dword ptr [eax + 0xf8]
        test eax, eax
        jz L_463441
        mov eax, dword ptr [eax + 0xf8]
        test eax, eax
        jz L_463441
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
        jz L_46343a
        test eax, eax
        jz L_46343a
        mov edx, dword ptr [eax + 0x8]
        mov eax, dword ptr [edi + 0x8]
        push 0x56125c
        push 0x565398
        push 0x0
        push 0x0
        push edx
        push eax
        jmp L_463432
    L_4634c7:
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ecx + 0xf8]
        test eax, eax
        jz L_463441
        mov eax, dword ptr [eax + 0xf8]
        test eax, eax
        jz L_463441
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
        jz L_46343a
        test eax, eax
        jz L_46343a
        mov eax, dword ptr [eax + 0x8]
        mov ecx, dword ptr [edi + 0x8]
        push 0x56125c
        push 0x565394
        push 0x0
        push 0x0
        push eax
        push ecx
        jmp L_463432
    L_463529:
        mov edx, dword ptr [esi]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_463441
        mov eax, dword ptr [eax + 0x8]
        push eax
        call dword ptr [partner_release_541ac0]
        add esp, 0x4
        jmp L_463441
    }
}
RE_HOOK(0x462c80, entry_9c_message_462c80, "81 ec 98 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0xdc (eingetragen in text_49.cpp, k_entries_499db0_b), nur als Direktwert
// erreichbar. Ruft u. a. frame_seconds_get, frame_seconds_avg, list_first, send_122_49ab00. naked asm 1:1 aus dem
// Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x463580
__declspec(naked) int __cdecl entry_dc_message_463580(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0xb0
        push ebx
        push ebp
        push esi
        push edi
        call dword ptr [frame_seconds_get]
        mov ebx, dword ptr [esp + 0xc4]
        mov edi, dword ptr [esp + 0xcc]
        mov ebp, dword ptr [esp + 0xd0]
        cmp edi, 0x241
        mov eax, dword ptr [ebx + 0x2c]
        fstp st
        mov esi, dword ptr [eax + 0x8]
        ja L_463ab5
        cmp edi, 0x241
        jz L_463af6
        cmp edi, 0x216
        ja L_46362f
        jz L_46360b
        mov eax, edi
        dec eax
        jz L_4635ee
        sub eax, 0x212
        jnz L_463ac6
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x8]
        fstp dword ptr [esi + 0x8]
        jmp L_463ac6
    L_4635ee:
        fld dword ptr ds:[0x55c30c]
        mov dword ptr [esi], ebp
        fdiv dword ptr [ebp + 0x90]
        mov dword ptr [esi + 0xc], 0xd6
        fstp dword ptr [esi + 0x8]
        jmp L_463ac6
    L_46360b:
        mov ecx, dword ptr [esi]
        xor edi, edi
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_463622
        mov edi, dword ptr [eax + 0x8]
    L_463622:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb0
        ret
    L_46362f:
        cmp edi, 0x23c
        jnz L_463ac6
        xor ebx, ebx
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [esi]
        mov edx, eax
        mov dword ptr [esp + 0x30], edx
        mov eax, dword ptr [ecx + 0xf8]
        test eax, eax
        jz L_463aa5
        test edx, edx
        jz L_463aa5
        mov ebp, dword ptr [esp + 0xd0]
        fld dword ptr [ebp]
        fsub dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x20]
        mov edx, dword ptr [ecx + 0xf8]
        fld dword ptr [ebp + 0x4]
        fsub dword ptr [edx + 0x24]
        fstp dword ptr [esp + 0x24]
        mov eax, dword ptr [ecx + 0xf8]
        fld dword ptr [ebp + 0x8]
        fsub dword ptr [eax + 0x28]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x20]
        fmul dword ptr [esp + 0x20]
        faddp st(1), st
        fld dword ptr [ecx + 0x88]
        fld st
        fmulp st(1), st
        fld st(1)
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x1
        jz L_4636c1
        mov ebx, 0x2
    L_4636c1:
        fxch st(1)
        fcomp st(1)
        fnstsw ax
        test ah, 0x41
        fstp st
        jnz L_4636d1
        or ebx, 0x4
    L_4636d1:
        add ecx, 0xe0
        push ecx
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        mov dword ptr [esp + 0x2c], edi
        jnz L_463714
        mov ecx, dword ptr [esp + 0xc4]
        push eax
        push eax
        push 0x244
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esp + 0x2c], eax
        test eax, eax
        jnz L_463710
        or ebx, 0x10
        mov edi, eax
        jmp L_46371a
    L_463710:
        mov edi, dword ptr [esp + 0x2c]
    L_463714:
        mov edx, dword ptr [edi + 0x1c]
        mov dword ptr [esi + 0xc], edx
    L_46371a:
        lea eax, dword ptr [esp + 0x20]
        push eax
        call dword ptr [vec3_normalize_53ca50]
        mov eax, dword ptr [esp + 0xd8]
        add esp, 0x4
        test eax, eax
        fstp st
        jz L_46375c
        fld dword ptr [esp + 0x28]
        fmul dword ptr [eax + 0x8]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [eax + 0x4]
        faddp st(1), st
        fld dword ptr [esp + 0x20]
        fmul dword ptr [eax]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c6d0]
        fnstsw ax
        test ah, 0x1
        jz L_46375c
        or ebx, 0x20
    L_46375c:
        fld dword ptr [esi + 0x8]
        mov ecx, dword ptr [esi]
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [ecx + 0x90]
        fcompp
        fnstsw ax
        test ah, 0x41
        jnz L_463779
        or ebx, 0x40
    L_463779:
        test ebx, ebx
        jnz L_463a98
        mov eax, dword ptr [edi + 0x1c]
        lea edx, dword ptr [eax + eax*4]
        shl edx, 0x3
        sub edx, eax
        mov eax, dword ptr [esp + 0x30]
        mov ecx, dword ptr [eax + 0xa0]
        lea edx, dword ptr [ecx + edx*4 + 0x84]
        push edx
        call dword ptr [list_first]
        xor edx, edx
        add esp, 0x4
        cmp eax, edx
        jz L_463a50
        mov ecx, dword ptr [esi]
        mov dword ptr [esi + 0x8], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x3c], edx
        mov ebx, dword ptr [ecx + 0x14]
        mov dword ptr [esp + 0x1c], 0xc0f00000
        fld dword ptr ds:[0x55c324]
        fld dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x84], ebx
        mov eax, dword ptr [eax]
        mov dword ptr [esp + 0x80], eax
        mov dword ptr [esp + 0xa4], edx
        mov dword ptr [esp + 0xa0], edx
        mov eax, dword ptr [ecx + 0xf8]
        fsub st, st(1)
        add eax, 0x20
        mov dword ptr [esp + 0x30], edx
        mov ebx, dword ptr [eax]
        fstp dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x88], ebx
        mov ebx, dword ptr [eax + 0x4]
        fsub dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x8c], ebx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x90], eax
        mov dword ptr [esp + 0xa8], 0x1
        fstp dword ptr [esp + 0x38]
        mov dword ptr [esp + 0xac], edx
        mov dword ptr [esp + 0xb0], 0x3f800000
        mov dword ptr [esp + 0xb4], edx
        fld dword ptr [ecx + 0x98]
        fchs
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_463a50
        jmp L_463868
    L_463866:
        xor edx, edx
    L_463868:
        sub esp, 0xc
        mov eax, 0x113
        mov ecx, esp
        push edx
        mov dword ptr [ecx], eax
        lea eax, dword ptr [esp + 0x90]
        mov dword ptr [ecx + 0x4], eax
        xor eax, eax
        mov dword ptr [ecx + 0x8], eax
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_deliver]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x4c]
        add esp, 0x14
        mov ebx, eax
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x18]
        fadd dword ptr [ebp]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [ebp + 0x4]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [ebp + 0x8]
        fstp dword ptr [esp + 0x18]
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x64
        mov dword ptr [esp + 0x68], 0x0
        idiv ecx
        mov dword ptr [esp + 0x6c], 0x0
        mov dword ptr [esp + 0x70], 0xbf800000
        mov dword ptr [esp + 0x44], 0x40100000
        mov dword ptr [esp + 0x40], edx
        fild dword ptr [esp + 0x40]
        fmul dword ptr ds:[0x55c340]
        fmul dword ptr ds:[0x55c370]
        fld st
        fmul dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x50]
        fld st
        fmul dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x54]
        fmul dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x50]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [esp + 0x54]
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x5c], edx
        lea edx, dword ptr [esp + 0x44]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        mov eax, dword ptr [esp + 0x14]
        push edx
        fadd st, st(1)
        mov dword ptr [esp + 0x64], eax
        fstp dword ptr [esp + 0x1c]
        mov ecx, dword ptr [esp + 0x1c]
        fstp st
        mov dword ptr [esp + 0x68], ecx
        lea eax, dword ptr [esp + 0x78]
        lea ecx, dword ptr [esp + 0x6c]
        push eax
        push 0x3fc00000
        lea edx, dword ptr [esp + 0x68]
        push ecx
        push edx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [ray_sphere_tree_trace_549420]
        add esp, 0x18
        mov edi, eax
        lea eax, dword ptr [esp + 0x10]
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [grid_tri_height_544540]
        add esp, 0x8
        test edi, edi
        jz L_4639bd
        fld dword ptr [esp + 0x7c]
        fcomp dword ptr [esp + 0x18]
        fnstsw ax
        test ah, 0x41
        jnz L_4639bd
        mov ecx, dword ptr [esp + 0x7c]
        mov dword ptr [esp + 0x18], ecx
    L_4639bd:
        fld dword ptr [esp + 0x18]
        fadd dword ptr ds:[0x55c418]
        mov edx, dword ptr [esi]
        fstp dword ptr [esp + 0x18]
        mov eax, dword ptr [edx + 0xf8]
        lea edx, dword ptr [esp + 0x10]
        mov ecx, dword ptr [eax + 0x10]
        mov eax, dword ptr [ebx + 0xcc]
        push ecx
        push edx
        push 0x426
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi]
        fld dword ptr [eax + 0x98]
        fchs
        fdivr dword ptr ds:[0x55c4e4]
        mov ecx, dword ptr [eax + 0xf8]
        add ecx, 0x20
        push ecx
        push 0x2c1
        fadd dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x34]
        call dword ptr [sound_play_slot_plain_4f4870]
        mov eax, dword ptr [esp + 0x48]
        mov edx, dword ptr [esi]
        add esp, 0x18
        inc eax
        mov dword ptr [esp + 0x48], eax
        mov dword ptr [esp + 0x4c], 0x0
        fild qword ptr [esp + 0x48]
        fld dword ptr [edx + 0x98]
        fchs
        fcompp
        mov dword ptr [esp + 0x30], eax
        fnstsw ax
        test ah, 0x41
        jz L_463866
        mov edi, dword ptr [esp + 0x2c]
    L_463a50:
        mov eax, dword ptr [esi]
        fld dword ptr [eax + 0x98]
        fadd dword ptr [edi + 0x98]
        fst dword ptr [edi + 0x98]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_463a88
        push edi
        call dword ptr [list_remove]
        push edi
        call dword ptr [send_114_49ae00]
        mov ecx, dword ptr [esi]
        push ecx
        call dword ptr [list_nonempty_or_dispatch_42da70]
        add esp, 0xc
    L_463a88:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb0
        ret
    L_463a98:
        mov eax, ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb0
        ret
    L_463aa5:
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb0
        ret
    L_463ab5:
        mov eax, edi
        sub eax, 0x244
        jz L_463b11
        dec eax
        jz L_463b03
        sub eax, 0xa
        jz L_463af6
    L_463ac6:
        mov ecx, dword ptr [esp + 0xc8]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0xe0]
        mov edx, esp
        push ecx
        push ebx
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb0
        ret
    L_463af6:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb0
        ret
    L_463b03:
        mov eax, dword ptr [esi + 0xc]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb0
        ret
    L_463b11:
        mov edx, dword ptr [esi]
        push edx
        call dword ptr [entry_consume_dispatch_113_42e050]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb0
        ret
    }
}
RE_HOOK(0x463580, entry_dc_message_463580, "81 ec b0 00 00 00");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_46.cpp, table_entry_e2_46dfe0).
// Ruft u. a. global_5b7ec4_get, input_dispatch, fields_c_14_init_464160, reset_array_4588b0; Texte
// "Export/Pows/grenade.pow". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe
// verglichen).
// FUNCTION: STTA 0x463ba0
__declspec(naked) int __cdecl fn_463ba0() {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0x74
        mov ecx, dword ptr [eax + 0x2c]
        mov eax, dword ptr [esp + 0x80]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x8c]
        push esi
        mov esi, dword ptr [ecx + 0x8]
        cmp eax, 0x216
        push edi
        ja L_463f30
        cmp eax, 0x216
        jz L_463f0f
        dec eax
        jz L_463ebf
        dec eax
        jz L_463e70
        sub eax, 0x211
        jnz L_4640ce
        mov eax, dword ptr [esi + 0xc]
        dec eax
        jz L_463cfb
        dec eax
        jnz L_4640ce
        mov edx, dword ptr [esi + 0x14]
        push 0x0
        push edx
        push 0x11a
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edi, eax
        add esp, 0x10
        test edi, edi
        jnz L_463c3e
        push esi
        call dword ptr [fields_c_14_init_464160]
        mov eax, dword ptr [esi + 0x3c]
        push 0x1
        push eax
        call dword ptr [reset_array_4588b0]
        add esp, 0xc
        mov dword ptr [esi + 0xc], 0x3
        jmp L_4640ce
    L_463c3e:
        mov ecx, dword ptr [esi + 0x3c]
        push 0x1
        push ecx
        call dword ptr [pow_slots_call_458ff0_458830]
        mov eax, dword ptr [esi + 0x38]
        add esp, 0x8
        test eax, eax
        jnz L_463cad
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [esi + 0x10]
        fst dword ptr [esi + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_463cad
        mov eax, dword ptr [esi + 0x3c]
        lea edx, dword ptr [esp + 0x10]
        push edx
        push 0x1
        push eax
        mov dword ptr [esp + 0x1c], 0x100
        call dword ptr [flags_clear_all_458940]
        mov eax, dword ptr [esp + 0x1c]
        add esp, 0xc
        test eax, eax
        jnz L_463cad
        mov ecx, dword ptr [edi + 0xcc]
        push 0x0
        push 0x0
        push 0x342
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0xc], 0x3
    L_463cad:
        mov esi, dword ptr [esi]
        fld dword ptr [esi + 0x88]
        fst dword ptr [esp + 0x14]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4640ce
        mov edx, dword ptr [esp + 0x14]
        push 0x14088
        push 0x420000
        lea eax, dword ptr [esi + 0x20]
        push edx
        push eax
        push esi
        call dword ptr [global_5b7ff4_get]
        lea ecx, dword ptr [esp + 0x28]
        push eax
        push ecx
        push 0x4641f0
        call dword ptr [grid_visit_cells_4a6e40]
        add esp, 0x20
        jmp L_4640ce
    L_463cfb:
        mov edx, dword ptr [esi + 0x14]
        push 0x0
        push edx
        push 0x11a
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edi, eax
        add esp, 0x10
        test edi, edi
        jnz L_463d2e
        push esi
        call dword ptr [list_first_release_464110]
        push esi
        call dword ptr [fields_c_14_init_464160]
        add esp, 0x8
        jmp L_4640ce
    L_463d2e:
        fld dword ptr [esi + 0x34]
        fcomp dword ptr [esi + 0x30]
        fnstsw ax
        test ah, 0x41
        jnz L_463e07
        push esi
        call dword ptr [list_first_release_464110]
        lea eax, dword ptr [edi + 0x20]
        mov dword ptr [esp + 0x68], 0x100
        add esp, 0x4
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x78], ecx
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x7c], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x80], eax
        mov edx, dword ptr [ecx + 0xf8]
        mov eax, dword ptr [edx + 0x28]
        mov dword ptr [esp + 0x6c], 0x40400000
        mov dword ptr [esp + 0x80], eax
        mov eax, dword ptr [esi + 0x38]
        test eax, eax
        jz L_463d95
        mov dword ptr [esp + 0x74], 0xbf800000
        jmp L_463d9c
    L_463d95:
        mov ecx, dword ptr [esi + 0x10]
        mov dword ptr [esp + 0x74], ecx
    L_463d9c:
        mov eax, dword ptr [esi + 0x3c]
        lea edx, dword ptr [esp + 0x38]
        push 0x1
        push edx
        push eax
        mov dword ptr [esp + 0x74], 0x40000000
        mov dword ptr [esp + 0x7c], 0x3
        call dword ptr [pow_slot_set_first_free_4587e0]
        mov ecx, dword ptr [edi + 0xcc]
        push 0x0
        push 0x0
        push 0x343
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [edi + 0xcc]
        push 0x0
        push 0x0
        push 0x34f
        push edx
        call dword ptr [input_dispatch]
        lea eax, dword ptr [esp + 0xa4]
        push eax
        push 0x2b9
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x34
        mov dword ptr [esi + 0xc], 0x2
        jmp L_4640ce
    L_463e07:
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x34]
        mov ecx, dword ptr [esi]
        fst dword ptr [esi + 0x34]
        fmul dword ptr [esi + 0x24]
        fadd dword ptr [esi + 0x18]
        fstp dword ptr [ecx + 0x20]
        fld dword ptr [esi + 0x28]
        fmul dword ptr [esi + 0x34]
        mov edx, dword ptr [esi]
        fadd dword ptr [esi + 0x1c]
        fstp dword ptr [edx + 0x24]
        fld dword ptr [esi + 0x34]
        fmul dword ptr [esi + 0x2c]
        mov eax, dword ptr [esi]
        fadd dword ptr [esi + 0x20]
        fstp dword ptr [eax + 0x28]
        fld dword ptr [esi + 0x34]
        fmul dword ptr ds:[0x55c3ec]
        mov ecx, dword ptr [esi]
        fsubr dword ptr [esi + 0x2c]
        fmul dword ptr [esi + 0x34]
        fadd dword ptr [esi + 0x20]
        fstp dword ptr [ecx + 0x28]
        mov edx, dword ptr [esi]
        mov eax, dword ptr [esi + 0x4]
        add edx, 0x20
        add eax, 0x18
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        jmp L_4640ce
    L_463e70:
        lea eax, dword ptr [esi + 0x3c]
        push 0x1
        push eax
        call dword ptr [free_array_4588f0]
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [esi]
        mov ebx, eax
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0xc
        test eax, eax
        jz L_4640ce
    L_463e98:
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
        jnz L_463e98
        jmp L_4640ce
    L_463ebf:
        lea eax, dword ptr [esi + 0x3c]
        xor edi, edi
        push 0x1
        push eax
        mov dword ptr [esi], ebp
        mov dword ptr [esi + 0xc], edi
        mov dword ptr [esi + 0x10], 0x44160000
        mov dword ptr [esi + 0x38], 0x1
        mov dword ptr [esi + 0x14], edi
        mov dword ptr [eax], edi
        call dword ptr [pow_slots_alloc_458780]
        mov eax, dword ptr [esi]
        add esp, 0x8
        lea edx, dword ptr [esi + 0x8]
        mov ecx, dword ptr [eax + 0xa4]
        push ecx
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x561350
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        mov dword ptr [esi + 0x4], edi
        jmp L_4640ce
    L_463f0f:
        mov eax, dword ptr [esi]
        xor edi, edi
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_463f26
        mov edi, dword ptr [eax + 0x8]
    L_463f26:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x74
        ret
    L_463f30:
        sub eax, 0x23b
        jz L_463f52
        sub eax, 0x2
        jnz L_4640ce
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
    L_463f52:
        cmp dword ptr [esi + 0xc], 0x3
        jz L_4640ce
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ecx + 0xf8]
        test eax, eax
        jz L_4640ce
        push 0x0
        push ebp
        push 0x11a
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_4640ce
        cmp dword ptr [eax + 0x1c], 0x22
        jnz L_4640ce
        mov edx, dword ptr [esi]
        mov dword ptr [esi + 0x10], 0xbf800000
        mov dword ptr [esi + 0x38], 0x1
        mov dword ptr [esi + 0x14], ebp
        mov dword ptr [esi + 0xc], 0x1
        mov edi, dword ptr [edx + 0xf8]
        lea ecx, dword ptr [esi + 0x18]
        add edi, 0x20
        mov ebx, ecx
        add edx, 0x20
        mov ebp, dword ptr [edi]
        mov dword ptr [ebx], ebp
        mov ebp, dword ptr [edi + 0x4]
        mov dword ptr [ebx + 0x4], ebp
        mov edi, dword ptr [edi + 0x8]
        mov dword ptr [ebx + 0x8], edi
        mov edi, ecx
        fld dword ptr [esi + 0x20]
        fadd dword ptr ds:[0x55c35c]
        fstp dword ptr [esi + 0x20]
        mov ebx, dword ptr [edi]
        mov dword ptr [edx], ebx
        mov ebx, dword ptr [edi + 0x4]
        mov dword ptr [edx + 0x4], ebx
        lea ebx, dword ptr [eax + 0x20]
        mov edi, dword ptr [edi + 0x8]
        lea eax, dword ptr [esi + 0x24]
        mov dword ptr [edx + 0x8], edi
        lea edx, dword ptr [esi + 0x30]
        push edx
        push eax
        push ebx
        push ecx
        mov dword ptr [esi + 0x34], 0x0
        call dword ptr [launch_vel_464180]
        mov edx, dword ptr [ebx + 0x4]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x28]
        rep stosd
        mov ecx, dword ptr [ebx]
        mov eax, dword ptr [ebx + 0x8]
        mov dword ptr [esp + 0x28], ecx
        mov ecx, dword ptr [esi]
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x30], eax
        mov edx, dword ptr [ecx + 0xf8]
        mov ecx, dword ptr [esi + 0x8]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x18]
        fld dword ptr [edx + 0x28]
        fadd dword ptr ds:[0x55c35c]
        push 0x0
        push eax
        push 0x0
        push 0x0
        fadd dword ptr ds:[0x55c3b4]
        push ecx
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x3f800000
        fstp dword ptr [esp + 0x34]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        test eax, eax
        jz L_4640c7
        mov dword ptr [eax + 0x8], edi
        mov edx, dword ptr [esi]
        add edx, 0x30
        push eax
        push edx
        call dword ptr [list_push_back]
        mov eax, dword ptr [esi]
        push 0x0
        push 0x0
        push 0x216
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x18
        mov dword ptr [esi + 0x4], eax
    L_4640c7:
        mov ebp, dword ptr [esp + 0x94]
    L_4640ce:
        mov eax, dword ptr [esp + 0x90]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0xa4]
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x94]
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x98]
        push edx
        push eax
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
RE_HOOK(0x463ba0, fn_463ba0, "8b 44 24 04 83 ec 74");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_46.cpp, table_entry_e3_nervegas_463b30).
// Ruft u. a. message_on_2_release_notify_538140, free_array_4588f0, timer_delete, list_remove_item_clear_20_489900;
// Texte "Export/Pows/novabomb.pow"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl
// übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4642e0
__declspec(naked) int __cdecl fn_4642e0() {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x88
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        xor ebx, ebx
        push ebp
        push esi
        cmp eax, ebx
        push edi
        jnz L_464335
        mov edx, dword ptr [esp + 0xa4]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], edx
        mov edx, dword ptr [esp + 0xb4]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0xb8]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0xac]
        push eax
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x88
        ret
    L_464335:
        mov edi, dword ptr [esp + 0xa4]
        mov esi, dword ptr [eax + 0x8]
        cmp edi, 0x214
        ja L_4647ea
        jz L_4643e6
        cmp edi, 0x6
        ja L_46477b
        jz L_46447d
        mov eax, edi
        dec eax
        jz L_464424
        dec eax
        jnz L_4643e6
        lea ecx, dword ptr [esi + 0x50]
        push 0x1
        push ecx
        call dword ptr [free_array_4588f0]
        mov eax, dword ptr [esi + 0x38]
        add esp, 0x8
        cmp eax, ebx
        jz L_46438a
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
    L_46438a:
        mov eax, dword ptr [esi + 0x4c]
        cmp eax, ebx
        jz L_4643a4
        mov edx, dword ptr ds:[0x5d20fc]
        push eax
        push edx
        call dword ptr [list_remove_item_clear_20_489900]
        add esp, 0x8
        mov dword ptr [esi + 0x4c], ebx
    L_4643a4:
        call dword ptr [send_122_49ab00]
        mov ebp, eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebx
        jz L_4643df
    L_4643bd:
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
        jnz L_4643bd
    L_4643df:
        mov edi, dword ptr [esp + 0xa4]
    L_4643e6:
        mov ecx, dword ptr [esp + 0xa8]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0xb8]
        mov eax, esp
        mov dword ptr [eax], edi
        mov dword ptr [eax + 0x4], ecx
        mov ecx, dword ptr [esp + 0xa8]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0xac]
        push eax
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x88
        ret
    L_464424:
        mov edx, dword ptr [esp + 0xa8]
        lea eax, dword ptr [esi + 0x50]
        push 0x1
        push eax
        mov dword ptr [esi], edx
        mov dword ptr [esi + 0xc], ebx
        mov dword ptr [esi + 0x10], ebx
        mov dword ptr [esi + 0x14], ebx
        mov dword ptr [esi + 0x18], ebx
        mov dword ptr [esi + 0x1c], ebx
        mov dword ptr [esi + 0x3c], ebx
        mov dword ptr [esi + 0x38], ebx
        mov dword ptr [eax], ebx
        call dword ptr [pow_slots_alloc_458780]
        mov eax, dword ptr [esi]
        add esp, 0x8
        lea edx, dword ptr [esi + 0x8]
        mov ecx, dword ptr [eax + 0xa4]
        push ecx
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x5654dc
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        mov dword ptr [esi + 0x4], ebx
        mov dword ptr [esi + 0x4c], ebx
        jmp L_4643e6
    L_46447d:
        mov ecx, dword ptr [esi]
        mov ebp, 0x1
        mov dword ptr [esi + 0x1c], ebp
        mov dword ptr [esi + 0x38], ebx
        mov eax, dword ptr [ecx + 0xf4]
        xor edi, edi
        cmp eax, ebx
        jbe L_4645aa
    L_46449a:
        mov eax, dword ptr [ecx + 0xf0]
        mov eax, dword ptr [eax + edi*4]
        cmp eax, ecx
        jz L_46459b
        fld dword ptr [eax + 0x20]
        fld dword ptr [eax + 0x28]
        fadd dword ptr ds:[0x55c358]
        mov edx, dword ptr [eax + 0x24]
        mov dword ptr [esp + 0x44], edx
        fstp dword ptr [esp + 0x48]
        fcom dword ptr [ecx + 0x20]
        fnstsw ax
        test ah, 0x40
        jz L_46450c
        fld dword ptr [ecx + 0x24]
        fcomp dword ptr [esp + 0x44]
        fnstsw ax
        test ah, 0x40
        jz L_46450c
        fld dword ptr [ecx + 0x28]
        fcomp dword ptr [esp + 0x48]
        fnstsw ax
        test ah, 0x40
        jz L_46450c
        fstp st
        mov dword ptr [esp + 0x1c], 0x0
        mov dword ptr [esp + 0x10], 0x0
        mov dword ptr [esp + 0x14], 0x0
        mov dword ptr [esp + 0x18], 0x3f800000
        jmp L_464577
    L_46450c:
        fsub dword ptr [ecx + 0x20]
        push ecx
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x48]
        fsub dword ptr [ecx + 0x24]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x4c]
        fsub dword ptr [ecx + 0x28]
        fst dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x18]
        faddp st(1), st
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        faddp st(1), st
        fstp dword ptr [esp]
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x20]
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [esp + 0x20]
        add esp, 0x4
        fld st
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x10]
        fld st
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x18]
    L_464577:
        mov eax, dword ptr [esi]
        lea edx, dword ptr [esp + 0x10]
        push ebx
        push edx
        mov ecx, dword ptr [eax + 0xf0]
        mov ecx, dword ptr [ecx + edi*4]
        lea edx, dword ptr [ecx + 0x20]
        push edx
        mov edx, dword ptr [esp + 0x28]
        push edx
        push ecx
        push eax
        call dword ptr [fn_4a5280]
        add esp, 0x18
    L_46459b:
        mov ecx, dword ptr [esi]
        inc edi
        cmp edi, dword ptr [ecx + 0xf4]
        jc L_46449a
    L_4645aa:
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0xf8]
        add ecx, 0x20
        push ecx
        push 0x2b6
        call dword ptr [sound_play_slot_plain_4f4870]
        mov edx, dword ptr [esp + 0xa4]
        mov eax, dword ptr [esi]
        mov dword ptr [esp + 0x70], 0xa
        mov dword ptr [esp + 0x80], 0x4a
        mov dword ptr [esp + 0x58], 0x3
        mov dword ptr [esp + 0x54], edx
        mov ecx, dword ptr [eax + 0x88]
        lea edi, dword ptr [esi + 0x40]
        mov edx, edi
        mov dword ptr [esp + 0x5c], ecx
        fld dword ptr [eax + 0x88]
        mov eax, dword ptr [edx]
        push ebp
        fmul dword ptr ds:[0x55c354]
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x98], eax
        mov dword ptr [esp + 0x9c], ecx
        mov ecx, dword ptr [esi + 0x50]
        mov edx, dword ptr [edx + 0x8]
        lea eax, dword ptr [esp + 0x58]
        fstp dword ptr [esp + 0x6c]
        mov dword ptr [esp + 0xa0], edx
        push eax
        fld dword ptr [esp + 0xa4]
        fadd dword ptr ds:[0x55c354]
        push ecx
        mov dword ptr [esp + 0x84], 0x41c80000
        mov dword ptr [esp + 0x88], 0x0
        mov dword ptr [esp + 0x80], 0x40000000
        fstp dword ptr [esp + 0xa8]
        call dword ptr [pow_slot_set_first_free_4587e0]
        mov edx, edi
        push ebp
        mov dword ptr [esp + 0x80], 0x14
        mov dword ptr [esp + 0x90], 0x8
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x88], 0x41200000
        mov dword ptr [esp + 0xa4], eax
        lea eax, dword ptr [esp + 0x64]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0xac], ecx
        mov ecx, dword ptr [esi + 0x50]
        mov edx, dword ptr [edx + 0x8]
        push ecx
        mov dword ptr [esp + 0xb4], edx
        mov dword ptr [esp + 0x94], 0x0
        fld dword ptr [esp + 0xb4]
        fadd dword ptr ds:[0x55c358]
        mov dword ptr [esp + 0x8c], 0x3f800000
        fstp dword ptr [esp + 0xb4]
        call dword ptr [pow_slot_set_first_free_4587e0]
        mov eax, dword ptr [esi]
        mov dword ptr [esp + 0x54], ebp
        mov dword ptr [esp + 0x50], 0x40400000
        mov dword ptr [esp + 0x4c], 0x3f800000
        mov dword ptr [esp + 0x58], 0x43480000
        mov dword ptr [esp + 0x5c], 0x32
        fld dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [eax + 0x24]
        add esp, 0x20
        lea edx, dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [eax + 0x28]
        push ebx
        push edx
        fstp dword ptr [esp + 0x30]
        push 0x637
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        call dword ptr [send_122_49ab00]
        mov ebp, eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x14
        cmp eax, ebx
        jz L_464772
    L_46474e:
        mov ebx, dword ptr [eax + 0x8]
        push eax
        push ebp
        call dword ptr [list_move_back_14_497300]
        push ebx
        call dword ptr [spw_object_free_53f970]
        mov ecx, dword ptr [esi]
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x10
        test eax, eax
        jnz L_46474e
        xor ebx, ebx
    L_464772:
        mov dword ptr [esi + 0x4], ebx
        push edi
        jmp L_46497b
    L_46477b:
        cmp edi, 0x10
        jz L_4647c6
        cmp edi, 0x213
        jnz L_4643e6
        mov edx, dword ptr [esi + 0x50]
        mov ebp, 0x1
        push ebp
        push edx
        call dword ptr [pow_slots_call_458ff0_458830]
        mov esi, dword ptr [esi + 0x50]
        add esp, 0x8
        cmp dword ptr [esi + 0x5c], ebp
        jnz L_4643e6
        lea eax, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x1c], 0x42
        push eax
        push ebp
        push esi
        call dword ptr [flags_clear_all_458940]
        add esp, 0xc
        jmp L_4643e6
    L_4647c6:
        mov ecx, dword ptr [esp + 0xa8]
        cmp dword ptr [ecx + 0x10], 0x3
        jnz L_4643e6
        mov edx, dword ptr [esi + 0x50]
        push 0x1
        push edx
        call dword ptr [pow_slots_call_459260_458870]
        add esp, 0x8
        jmp L_4643e6
    L_4647ea:
        lea eax, dword ptr [edi - 0x215]
        cmp eax, 0x3a
        ja L_4643e6
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4649dc]
        cmp ecx, 0
        je L_4643e6
        cmp ecx, 1
        je L_464808
        cmp ecx, 2
        je L_464832
        cmp ecx, 3
        je L_464824
        cmp ecx, 4
        je L_4649b7
        cmp ecx, 5
        je L_4643e6
        int 3  // Sprungtabelle 0x4649c4 (6 Einträge), ecx vorher geprüft
    L_464808:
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
        add esp, 0x88
        ret
    L_464824:
        mov eax, dword ptr [esi + 0x3c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x88
        ret
    L_464832:
        mov eax, dword ptr [esi + 0x3c]
        mov ebp, 0x1
        cmp eax, ebp
        jz L_4643e6
        mov edx, dword ptr [esi]
        mov dword ptr [esi + 0x3c], ebp
        lea ebp, dword ptr [esi + 0x40]
        mov eax, dword ptr [edx + 0xf8]
        mov ecx, ebp
        add eax, 0x20
        mov edi, dword ptr [eax]
        mov dword ptr [ecx], edi
        mov edi, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edi
        lea edi, dword ptr [esp + 0x20]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, 0x8
        xor eax, eax
        rep stosd
        mov ecx, dword ptr [edx + 0xf8]
        add ecx, 0x20
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x20], edx
        lea edx, dword ptr [esp + 0x20]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x28], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x2c], ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [grid_tri_height_544540]
        fld dword ptr [esp + 0x30]
        fadd dword ptr ds:[0x55c3b4]
        mov ecx, dword ptr [esi + 0x8]
        add esp, 0x8
        lea eax, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x2c], 0x0
        push ebx
        push eax
        fstp dword ptr [esp + 0x30]
        push ebx
        push ebx
        push ecx
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x3f800000
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        cmp eax, ebx
        jz L_46492d
        mov dword ptr [eax + 0x8], edi
        mov edx, dword ptr [esi]
        add edx, 0x30
        push eax
        push edx
        call dword ptr [list_push_back]
        mov eax, dword ptr [esi]
        push ebx
        push ebx
        push 0x216
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x18
        mov dword ptr [esi + 0x4], eax
    L_46492d:
        mov edx, dword ptr [esi]
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x5654d4
        add edx, 0x20
        push 0x40800000
        push edx
        push eax
        call dword ptr [net_object_add_489930]
        add esp, 0x10
        cmp eax, ebx
        mov dword ptr [esi + 0x4c], eax
        jz L_464961
        mov ecx, dword ptr ds:[0x5d20fc]
        push ecx
        call dword ptr [tree_rebuild_4897a0]
        add esp, 0x4
    L_464961:
        push ebx
        push ebx
        push 0x1c13
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_464998
        push ebp
    L_46497b:
        push 0xc4
        push 0x930
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4643df
    L_464998:
        mov edx, dword ptr [esp + 0x9c]
        push ebx
        push ebx
        push 0x1388
        push edx
        call dword ptr [timer_ms_add_e0_537530]
        add esp, 0x10
        mov dword ptr [esi + 0x38], eax
        jmp L_4643df
    L_4649b7:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x88
        ret
    }
}
RE_HOOK(0x4642e0, fn_4642e0, "8b 4c 24 04 81 ec 88 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0x9f (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. frame_seconds_get, node_release_492030, beam_slot_update_464a20,
// node_move_children_and_requeue_53f1f0; Texte "sprites/effects/airexplosion", "sprites/effects/plasmaair.pp"; 1
// Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die
// Exe verglichen).
// FUNCTION: STTA 0x4651c0
__declspec(naked) int __cdecl entry_9f_message_4651c0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x94
        push ebx
        push ebp
        push esi
        push edi
        call dword ptr [frame_seconds_get]
        mov eax, dword ptr [esp + 0xa8]
        mov ebx, dword ptr [esp + 0xb8]
        mov edi, dword ptr [esp + 0xb4]
        mov ecx, dword ptr [eax + 0x2c]
        mov eax, dword ptr [esp + 0xb0]
        cmp eax, 0x23f
        mov esi, dword ptr [ecx + 0x8]
        fstp st
        ja L_465a65
        cmp eax, 0x23f
        jz L_4656db
        cmp eax, 0x213
        ja L_465648
        jz L_465638
        dec eax
        jz L_465319
        dec eax
        jz L_4652a3
        sub eax, 0xe
        jnz L_465c5b
        lea ebx, dword ptr [esi + 0x38]
        mov edx, 0x1
        mov eax, ebx
        mov ecx, 0x5
        xor ebp, ebp
    L_46523e:
        cmp dword ptr [eax], ebp
        jz L_465244
        xor edx, edx
    L_465244:
        add eax, 0x4
        dec ecx
        jnz L_46523e
        cmp edx, ebp
        jz L_465267
        mov eax, dword ptr [esi + 0x164]
        cmp eax, ebp
        jz L_465267
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x164], ebp
    L_465267:
        cmp dword ptr [esi + 0x164], ebp
        jz L_465c5b
        mov eax, dword ptr [edi + 0x10]
        dec eax
        jnz L_465c5b
        xor edi, edi
    L_46527f:
        cmp dword ptr [ebx], ebp
        jz L_465295
        mov edx, dword ptr [esp + 0xb4]
        push edi
        push esi
        push edx
        call dword ptr [beam_slot_update_464a20]
        add esp, 0xc
    L_465295:
        inc edi
        add ebx, 0x4
        cmp edi, 0x5
        jc L_46527f
        jmp L_465c5b
    L_4652a3:
        lea edi, dword ptr [esi + 0x174]
        mov ebx, 0x5
        xor ebp, ebp
    L_4652b0:
        mov eax, dword ptr [edi]
        cmp eax, ebp
        jz L_4652bf
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
    L_4652bf:
        add edi, 0x4
        dec ebx
        jnz L_4652b0
        call dword ptr [send_122_49ab00]
        mov edi, eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebp
        jz L_4652f7
    L_4652de:
        push eax
        push edi
        call dword ptr [list_move_back_14_497300]
        mov ecx, dword ptr [esi]
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0xc
        cmp eax, ebp
        jnz L_4652de
    L_4652f7:
        mov eax, dword ptr [esi + 0x164]
        cmp eax, ebp
        jz L_465c5b
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x164], ebp
        jmp L_465c5b
    L_465319:
        xor ebp, ebp
        mov dword ptr [esi], edi
        mov dword ptr [esi + 0x164], ebp
        mov edx, dword ptr [edi + 0x1c]
        push edx
        mov dword ptr [esp + 0x14], ebp
        call dword ptr [id_in_set_42d420]
        add esp, 0x4
        test eax, eax
        jz L_46533f
        mov dword ptr [esp + 0x10], 0x1
    L_46533f:
        mov eax, dword ptr [esi]
        mov ecx, 0x5
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [eax + 0x90]
        mov dword ptr [esi + 0x168], ebp
        mov dword ptr [esi + 0x170], ebp
        lea eax, dword ptr [esi + 0x4c]
        or edx, 0xffffffff
        fstp dword ptr [esi + 0x34]
    L_465367:
        mov dword ptr [eax + 0x14], ebp
        mov dword ptr [eax], ebp
        mov dword ptr [eax + 0xa0], ebp
        mov dword ptr [eax + 0x104], ebp
        mov dword ptr [eax - 0x14], ebp
        mov dword ptr [eax + 0xb4], edx
        mov dword ptr [eax + 0x128], ebp
        add eax, 0x4
        dec ecx
        jnz L_465367
        mov ecx, dword ptr [esi]
        mov dword ptr [esi + 0x16c], 0xd6
        push ecx
        push ebx
        call dword ptr [unit_weapon_model_load_42d7d0]
        mov edx, eax
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x6c]
        add ebx, 0x8
        add esp, 0x8
        rep stosd
        mov eax, dword ptr [ebx]
        push ebp
        mov dword ptr [esp + 0x68], eax
        mov dword ptr [esp + 0x74], 0x0
        mov ecx, dword ptr [ebx + 0x4]
        mov dword ptr [esp + 0x78], 0x0
        mov dword ptr [esp + 0x6c], ecx
        lea ecx, dword ptr [esp + 0x68]
        mov eax, dword ptr [ebx + 0x8]
        push ecx
        mov dword ptr [esp + 0x74], eax
        push ebp
        fld dword ptr [esp + 0x78]
        fadd dword ptr ds:[0x55c3b4]
        push ebp
        push edx
        mov dword ptr [esp + 0x8c], 0x0
        mov dword ptr [esp + 0x90], 0x0
        mov dword ptr [esp + 0x94], 0x3f800000
        fstp dword ptr [esp + 0x80]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        cmp eax, ebp
        jz L_465445
        mov dword ptr [eax + 0x8], edi
        mov edx, dword ptr [esi]
        add edx, 0x30
        push eax
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_465445:
        mov eax, dword ptr [esp + 0x10]
        lea edi, dword ptr [esi + 0x8]
        cmp eax, ebp
        jz L_465465
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        push 0x1
        push edi
        push 0x565518
        mov ebx, dword ptr [eax + 0x8]
        jmp L_465478
    L_465465:
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        push 0x1
        push edi
        push 0x5654f8
        mov ebx, dword ptr [ecx + 0x8]
    L_465478:
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebx + 0x7c]
        mov dword ptr [esp + 0x24], 0x3e800000
        mov edx, dword ptr [esp + 0x24]
        add esp, 0x10
        mov dword ptr [esp + 0x18], 0x3e800000
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x28], edx
        lea ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], eax
        push 0x41800000
        lea edx, dword ptr [esp + 0x18]
        push ecx
        lea eax, dword ptr [esp + 0x40]
        push edx
        mov edx, dword ptr [edi]
        lea ecx, dword ptr [esp + 0x3c]
        push eax
        push ecx
        push 0x800
        push edx
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x54], 0x3f800000
        mov dword ptr [esp + 0x58], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x1c
        mov dword ptr [esi + 0x14], eax
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        push 0x1
        push 0x5b1c1c
        push 0x56540c
        mov edi, dword ptr [eax + 0x8]
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        add esp, 0x10
        xor edi, edi
        lea ebx, dword ptr [esi + 0x18]
    L_465518:
        mov eax, edi
        xor edx, edx
        mov ecx, 0x3
        mov dword ptr [esp + 0x44], ebp
        div ecx
        mov eax, 0xaaaaaaab
        mov dword ptr [esp + 0x20], ebp
        mov dword ptr [esp + 0x14], 0x3e840000
        mov dword ptr [esp + 0x18], 0x3e840000
        lea ecx, dword ptr [esp + 0x28]
        push 0x40000000
        push ecx
        lea ecx, dword ptr [esp + 0x38]
        mov dword ptr [esp + 0x40], 0x3f800000
        mov dword ptr [esp + 0x44], 0x3f800000
        mov dword ptr [esp + 0x48], edx
        mul edi
        fild qword ptr [esp + 0x48]
        fmul dword ptr ds:[0x55c6c4]
        shr edx, 0x1
        mov eax, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x24], edx
        fmul dword ptr ds:[0x55c454]
        mov edx, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x34], eax
        mov dword ptr [esp + 0x30], edx
        lea edx, dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x38]
        fild qword ptr [esp + 0x24]
        lea eax, dword ptr [esp + 0x40]
        push edx
        push eax
        mov eax, dword ptr ds:[0x5b1c1c]
        fmul dword ptr ds:[0x55c6c4]
        lea edx, dword ptr [edi + 0x669]
        push ecx
        push edx
        push eax
        fmul dword ptr ds:[0x55c454]
        fstp dword ptr [esp + 0x50]
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x1c
        mov dword ptr [ebx], eax
        inc edi
        add ebx, 0x4
        cmp edi, 0x5
        jc L_465518
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esi + 0xc]
        push 0x1
        push edx
        mov edi, dword ptr [ecx + 0x8]
        push 0x56540c
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov eax, dword ptr [esp + 0x20]
        add esp, 0x10
        cmp eax, ebp
        jz L_46560b
        mov dword ptr [esi + 0x2c], 0xffff4020
        mov dword ptr [esi + 0x30], 0xffffffff
        jmp L_465619
    L_46560b:
        mov dword ptr [esi + 0x2c], 0xffffffff
        mov dword ptr [esi + 0x30], 0xff4050ff
    L_465619:
        mov eax, dword ptr [esp + 0xa8]
        push ebp
        push ebp
        push 0x216
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x4], eax
        jmp L_465c5b
    L_465638:
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x34]
        fstp dword ptr [esi + 0x34]
        jmp L_465c5b
    L_465648:
        sub eax, 0x216
        jz L_465a49
        sub eax, 0x25
        jz L_4656eb
        sub eax, 0x3
        jnz L_465c5b
        mov ebx, dword ptr [esp + 0xb8]
        xor ebp, ebp
        cmp ebx, ebp
        jz L_465799
        mov ecx, dword ptr [esi]
        cmp dword ptr [ecx + 0xf8], ebp
        jz L_465799
        mov edi, dword ptr [esp + 0xb4]
        lea edx, dword ptr [esp + 0x58]
        lea eax, dword ptr [esp + 0x4c]
        push edx
        lea ecx, dword ptr [esi + edi*4 + 0x100]
        push eax
        push ecx
        push ebx
        call dword ptr [locator_resolve_checked_42d5d0]
        lea eax, dword ptr [edi + edi*2 + 0x45]
        lea edx, dword ptr [esp + 0x68]
        push edx
        lea edx, dword ptr [esp + 0x60]
        lea ecx, dword ptr [esi + eax*4]
        mov eax, dword ptr [esi]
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
        add esp, 0x3c
        mov dword ptr [esi + edi*4 + 0xec], ebp
    L_4656db:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_4656eb:
        mov eax, dword ptr [esp + 0xb8]
        xor ebp, ebp
        mov dword ptr [esp + 0x38], eax
        mov dword ptr [esp + 0x10], ebp
        xor edi, edi
        lea eax, dword ptr [esi + 0x38]
    L_465701:
        cmp dword ptr [eax], ebp
        jz L_46571e
        inc edi
        add eax, 0x4
        cmp edi, 0x5
        jc L_465701
        mov eax, 0x40
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_46571e:
        mov eax, dword ptr [esi + 0x4]
        lea ecx, dword ptr [esp + 0x14]
        lea edx, dword ptr [esp + 0x64]
        push ecx
        push edx
        push 0x561128
        push eax
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jnz L_46574d
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_46574d:
        mov ecx, dword ptr [esp + 0x94]
        mov edx, dword ptr [esp + 0x98]
        mov eax, dword ptr [esp + 0x9c]
        mov dword ptr [esp + 0x1c], ecx
        mov ecx, dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x20], edx
        mov edx, dword ptr [esp + 0x68]
        mov dword ptr [esp + 0x4c], ecx
        mov ecx, dword ptr [esi]
        mov dword ptr [esp + 0x24], eax
        mov eax, dword ptr [esp + 0x6c]
        push ecx
        mov dword ptr [esp + 0x54], edx
        mov dword ptr [esp + 0x58], eax
        call dword ptr [follow_link_42d7b0]
        add esp, 0x4
        cmp eax, ebp
        mov dword ptr [esp + 0x14], eax
        jnz L_4657a9
    L_465799:
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_4657a9:
        mov ebx, dword ptr [esp + 0xb4]
        lea edx, dword ptr [esp + 0x40]
        push ebp
        lea eax, dword ptr [esp + 0x3c]
        push edx
        push eax
        push ebx
        call dword ptr [locator_resolve_checked_42d5d0]
        fld dword ptr [esp + 0x50]
        fsub dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x68]
        push ecx
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x58]
        fsub dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x5c]
        fsub dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x74]
        call dword ptr [vec3_normalize_53ca50]
        mov eax, dword ptr [esi]
        add esp, 0x14
        fstp dword ptr [esp + 0x28]
        mov edx, dword ptr [eax + 0xf8]
        mov dword ptr [esp + 0x30], 0x3f5ddd6e
        cmp dword ptr [edx + 0x1c], 0xc2
        jz L_465817
        mov dword ptr [esp + 0x30], 0x3f7c1c82
    L_465817:
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [eax + 0x90]
        mov ecx, dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x30]
        push ecx
        mov ecx, dword ptr [ecx + 0x78]
        push ecx
        push 0x3fc00000
        push edx
        push ecx
        mov ecx, dword ptr [esi + 0x34]
        lea edx, dword ptr [esp + 0x54]
        fstp dword ptr [esp]
        push ecx
        push ebx
        push edx
        lea ecx, dword ptr [esp + 0x6c]
        lea edx, dword ptr [esp + 0x3c]
        push ecx
        push edx
        lea ecx, dword ptr [esp + 0x38]
        lea edx, dword ptr [esi + 0x16c]
        push ecx
        mov ecx, dword ptr [esp + 0x54]
        push edx
        push eax
        lea eax, dword ptr [esp + 0x8c]
        push eax
        push ecx
        call dword ptr [attack_check_flags_42d650]
        add esp, 0x3c
        cmp eax, ebp
        mov dword ptr [esp + 0x14], eax
        jnz L_4659e6
        mov dword ptr [esi + edi*4 + 0x150], 0x1
        mov edx, dword ptr [ebx + 0x10]
        lea eax, dword ptr [edi + edi*2 + 0x45]
        mov dword ptr [esi + edi*4 + 0xec], edx
        mov edx, dword ptr [esp + 0x4c]
        lea ecx, dword ptr [esi + eax*4]
        mov eax, dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x28]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x54]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [ecx + 0x8], edx
        lea ecx, dword ptr [edi + edi*2]
        mov dword ptr [esi + edi*4 + 0x100], eax
        fstp dword ptr [esi + edi*4 + 0x4c]
        lea eax, dword ptr [esi + ecx*8]
        mov ecx, dword ptr [esp + 0x1c]
        lea edx, dword ptr [eax + 0x74]
        add eax, 0x80
        mov dword ptr [edx], ecx
        mov ecx, dword ptr [esp + 0x20]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x40]
        mov ecx, dword ptr [esp + 0x44]
        mov dword ptr [eax], edx
        mov edx, dword ptr [esp + 0x48]
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esi + 0x164]
        cmp eax, ebp
        jnz L_465920
        mov eax, dword ptr [esp + 0xa8]
        push 0x1
        push 0x1
        push ebp
        push eax
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [esi + 0x164], eax
    L_465920:
        cmp dword ptr [esi + edi*4 + 0x174], ebp
        jnz L_465950
        push ebp
        push 0x1
        push 0xff6464ff
        lea ecx, dword ptr [esp + 0x28]
        push 0x40e00000
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [light_entry_add_53ed30]
        add esp, 0x18
        mov dword ptr [esi + edi*4 + 0x174], eax
    L_465950:
        mov dword ptr [esi + 0x34], ebp
        mov dword ptr [esi + edi*4 + 0x38], 0x1
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_46596c
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_46596c:
        jz L_46597a
        lea edx, dword ptr [esp + 0x1c]
        push edx
        push 0x2d9
        jmp L_465984
    L_46597a:
        lea eax, dword ptr [esp + 0x1c]
        push eax
        push 0x2da
    L_465984:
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
        jz L_4659d6
        push ecx
        call dword ptr [list_remove]
        mov edx, dword ptr [esp + 0x14]
        push edx
        call dword ptr [send_114_49ae00]
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [list_nonempty_or_dispatch_42da70]
        add esp, 0xc
    L_4659d6:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_4659e6:
        mov edi, dword ptr [esp + 0x14]
        cmp edi, 0x80
        jnz L_465a3c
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
        jz L_465a3c
        push ecx
        call dword ptr [list_remove]
        mov edx, dword ptr [esp + 0x14]
        push edx
        call dword ptr [send_114_49ae00]
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [list_nonempty_or_dispatch_42da70]
        add esp, 0xc
    L_465a3c:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_465a49:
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
    L_465a65:
        add eax, 0xfffffdbf
        cmp eax, 0xe
        ja L_465c5b
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_465cbc]
        cmp edx, 0
        je L_465a82
        cmp edx, 1
        je L_465ab6
        cmp edx, 2
        je L_465a8f
        cmp edx, 3
        je L_465af7
        cmp edx, 4
        je L_465c3d
        cmp edx, 5
        je L_465aa0
        cmp edx, 6
        je L_465c5b
        int 3  // Sprungtabelle 0x465ca0 (7 Einträge), edx vorher geprüft
    L_465a82:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_465a8f:
        mov eax, dword ptr [esi + 0x16c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_465aa0:
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [has_matching_entry_42d990]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_465ab6:
        mov ecx, dword ptr [esi]
        push ecx
        call dword ptr [entry_consume_dispatch_113_42e050]
        mov edi, eax
        xor ebp, ebp
        add esp, 0x4
        cmp edi, ebp
        jz L_465aea
        mov esi, dword ptr [esi + 0x4]
        cmp esi, ebp
        jz L_465aea
        cmp dword ptr [esp + 0xb4], ebp
        jnz L_465aea
        add esi, 0x18
        push esi
        push 0x2ee
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_465aea:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_465af7:
        mov eax, edi
        dec eax
        jz L_465be6
        dec eax
        mov eax, dword ptr [esi]
        jz L_465b81
        mov ecx, dword ptr [eax + 0xf8]
        xor ebp, ebp
        cmp ecx, ebp
        jz L_465c5b
        mov edx, dword ptr [eax + 0x1c]
        mov eax, dword ptr [ecx + 0x1c]
        push edx
        push ebp
        push eax
        call dword ptr [command_allowed_42cf10]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_465c5b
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
        cmp edi, ebp
        jz L_465c5b
        cmp eax, ebp
        jz L_465c5b
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [edi + 0x8]
        push 0x56125c
        push 0x561258
        push ebp
        push ebp
        push ecx
        push edx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_465c5b
    L_465b81:
        mov eax, dword ptr [eax + 0xf8]
        xor ebp, ebp
        cmp eax, ebp
        jz L_465c5b
        mov eax, dword ptr [eax + 0xf8]
        cmp eax, ebp
        jz L_465c5b
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov ecx, dword ptr [esi]
        mov edi, eax
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x8
        cmp edi, ebp
        jz L_465c5b
        cmp eax, ebp
        jz L_465c5b
        mov edx, dword ptr [eax + 0x8]
        mov eax, dword ptr [edi + 0x8]
        push 0x56539c
        push 0x565398
        push ebp
        push ebp
        push edx
        push eax
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_465c5b
    L_465be6:
        mov ecx, dword ptr [esi]
        xor ebp, ebp
        mov eax, dword ptr [ecx + 0xf8]
        cmp eax, ebp
        jz L_465c5b
        mov eax, dword ptr [eax + 0xf8]
        cmp eax, ebp
        jz L_465c5b
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov edx, dword ptr [esi]
        mov edi, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x8
        cmp edi, ebp
        jz L_465c5b
        cmp eax, ebp
        jz L_465c5b
        mov eax, dword ptr [eax + 0x8]
        mov ecx, dword ptr [edi + 0x8]
        push 0x56539c
        push 0x565394
        push ebp
        push ebp
        push eax
        push ecx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_465c5b
    L_465c3d:
        mov edx, dword ptr [esi]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_465c5b
        mov eax, dword ptr [eax + 0x8]
        push eax
        call dword ptr [partner_release_541ac0]
        add esp, 0x4
    L_465c5b:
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
RE_HOOK(0x4651c0, entry_9f_message_4651c0, "81 ec 94 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0xda (eingetragen in text_49.cpp, k_entries_499db0_b), nur als Direktwert
// erreichbar. Ruft u. a. frame_seconds_get, node_release_492030, fn_466780, node_move_children_and_requeue_53f1f0; 1
// Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die
// Exe verglichen).
// FUNCTION: STTA 0x465cd0
__declspec(naked) int __cdecl entry_da_message_465cd0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x84
        push ebx
        push ebp
        push esi
        push edi
        call dword ptr [frame_seconds_get]
        mov eax, dword ptr [esp + 0x98]
        mov ebp, dword ptr [esp + 0xa0]
        mov edi, dword ptr [esp + 0xa4]
        cmp ebp, 0x23f
        mov ecx, dword ptr [eax + 0x2c]
        fstp st
        mov esi, dword ptr [ecx + 0x8]
        ja L_46651c
        cmp ebp, 0x23f
        jz L_466207
        cmp ebp, 0x213
        ja L_466169
        jz L_466159
        mov eax, ebp
        dec eax
        jz L_465e33
        dec eax
        jz L_465dbb
        sub eax, 0xe
        jnz L_466714
        lea ebx, dword ptr [esi + 0x30]
        mov edx, 0x1
        mov eax, ebx
        mov ecx, 0x5
    L_465d4e:
        cmp dword ptr [eax], 0x0
        jz L_465d55
        xor edx, edx
    L_465d55:
        add eax, 0x4
        dec ecx
        jnz L_465d4e
        test edx, edx
        jz L_465d7c
        mov eax, dword ptr [esi + 0x15c]
        test eax, eax
        jz L_465d7c
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x15c], 0x0
    L_465d7c:
        mov eax, dword ptr [esi + 0x15c]
        test eax, eax
        jz L_466714
        mov eax, dword ptr [edi + 0x10]
        dec eax
        jnz L_466714
        xor edi, edi
    L_465d96:
        cmp dword ptr [ebx], 0x0
        jz L_465dad
        mov edx, dword ptr [esp + 0xa4]
        push edi
        push esi
        push edx
        call fn_466780
        add esp, 0xc
    L_465dad:
        inc edi
        add ebx, 0x4
        cmp edi, 0x5
        jc L_465d96
        jmp L_466714
    L_465dbb:
        lea edi, dword ptr [esi + 0x16c]
        mov ebx, 0x5
    L_465dc6:
        mov eax, dword ptr [edi]
        test eax, eax
        jz L_465dd5
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
    L_465dd5:
        add edi, 0x4
        dec ebx
        jnz L_465dc6
        call dword ptr [send_122_49ab00]
        mov edi, eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_465e0d
    L_465df4:
        push eax
        push edi
        call dword ptr [list_move_back_14_497300]
        mov ecx, dword ptr [esi]
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0xc
        test eax, eax
        jnz L_465df4
    L_465e0d:
        mov eax, dword ptr [esi + 0x15c]
        test eax, eax
        jz L_466714
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x15c], 0x0
        jmp L_466714
    L_465e33:
        mov eax, dword ptr [esp + 0xa4]
        xor ebx, ebx
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x15c], ebx
        mov edx, dword ptr [eax + 0x1c]
        xor ebp, ebp
        push edx
        mov dword ptr [esp + 0x14], ebp
        call dword ptr [id_in_set_42d420]
        add esp, 0x4
        test eax, eax
        jz L_465e63
        mov ebp, 0x1
        mov dword ptr [esp + 0x10], ebp
    L_465e63:
        mov eax, dword ptr [esi]
        mov ecx, 0x5
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [eax + 0x90]
        mov dword ptr [esi + 0x160], ebx
        mov dword ptr [esi + 0x168], ebx
        lea eax, dword ptr [esi + 0x44]
        or edx, 0xffffffff
        fstp dword ptr [esi + 0x2c]
    L_465e8b:
        mov dword ptr [eax + 0x14], ebx
        mov dword ptr [eax], ebx
        mov dword ptr [eax + 0xa0], ebx
        mov dword ptr [eax + 0x104], ebx
        mov dword ptr [eax - 0x14], ebx
        mov dword ptr [eax + 0xb4], edx
        mov dword ptr [eax + 0x128], ebx
        add eax, 0x4
        dec ecx
        jnz L_465e8b
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [esp + 0xa8]
        push ecx
        push edx
        mov dword ptr [esi + 0x164], 0xd6
        call dword ptr [unit_weapon_model_load_42d7d0]
        mov edx, eax
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x5c]
        rep stosd
        mov eax, dword ptr [esp + 0xb0]
        add esp, 0x8
        add eax, 0x8
        mov dword ptr [esp + 0x60], 0x0
        push ebx
        mov dword ptr [esp + 0x68], 0x0
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x6c], 0x0
        mov dword ptr [esp + 0x58], ecx
        mov dword ptr [esp + 0x70], 0x0
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x74], 0x3f800000
        mov dword ptr [esp + 0x5c], ecx
        lea ecx, dword ptr [esp + 0x58]
        mov eax, dword ptr [eax + 0x8]
        push ecx
        mov dword ptr [esp + 0x64], eax
        push ebx
        fld dword ptr [esp + 0x68]
        fadd dword ptr ds:[0x55c3b4]
        push ebx
        push edx
        fstp dword ptr [esp + 0x70]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        cmp eax, ebx
        jz L_465f6b
        mov dword ptr [eax + 0x8], edi
        mov edx, dword ptr [esi]
        add edx, 0x30
        push eax
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_465f6b:
        cmp ebp, ebx
        lea edi, dword ptr [esi + 0x8]
        jz L_465f87
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        push 0x1
        push edi
        push 0x565518
        mov ebp, dword ptr [eax + 0x8]
        jmp L_465f9a
    L_465f87:
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        push 0x1
        push edi
        push 0x5654f8
        mov ebp, dword ptr [ecx + 0x8]
    L_465f9a:
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov dword ptr [esp + 0x24], 0x3e800000
        mov edx, dword ptr [esp + 0x24]
        add esp, 0x10
        mov dword ptr [esp + 0x18], 0x3e800000
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x28], edx
        lea ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], eax
        push 0x41800000
        lea edx, dword ptr [esp + 0x18]
        push ecx
        lea eax, dword ptr [esp + 0x44]
        push edx
        mov edx, dword ptr [edi]
        lea ecx, dword ptr [esp + 0x3c]
        push eax
        push ecx
        push 0x800
        push edx
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x58], 0x3f800000
        mov dword ptr [esp + 0x5c], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        mov dword ptr [esi + 0x10], eax
        mov eax, dword ptr [esp + 0x2c]
        add esp, 0x1c
        cmp eax, ebx
        jz L_466033
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        push 0x1
        push 0x5b1c20
        push 0x565518
        mov edi, dword ptr [eax + 0x8]
        jmp L_46604a
    L_466033:
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        push 0x1
        push 0x5b1c20
        push 0x5654f8
        mov edi, dword ptr [ecx + 0x8]
    L_46604a:
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        add esp, 0x10
        xor edi, edi
        lea ebx, dword ptr [esi + 0x14]
        xor ebp, ebp
    L_46605d:
        mov eax, edi
        xor edx, edx
        mov ecx, 0x3
        mov dword ptr [esp + 0x20], ebp
        div ecx
        mov dword ptr [esp + 0x14], 0x3e800000
        mov dword ptr [esp + 0x18], 0x3e800000
        mov eax, dword ptr [esp + 0x18]
        lea ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], eax
        push 0x3f800000
        push ecx
        lea eax, dword ptr [esp + 0x44]
        lea ecx, dword ptr [esp + 0x38]
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x44], 0x3f800000
        mov dword ptr [esp + 0x48], 0x3f800000
        mov dword ptr [esp + 0x24], edx
        mov edx, dword ptr [esp + 0x1c]
        fild qword ptr [esp + 0x24]
        mov dword ptr [esp + 0x30], edx
        lea edx, dword ptr [esp + 0x1c]
        push edx
        push eax
        fmul dword ptr ds:[0x55c6a0]
        mov eax, dword ptr ds:[0x5b1c20]
        lea edx, dword ptr [edi + 0x669]
        push ecx
        push edx
        fmul dword ptr ds:[0x55c61c]
        push eax
        fstp dword ptr [esp + 0x4c]
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x1c
        mov dword ptr [ebx], eax
        inc edi
        add ebx, 0x4
        cmp edi, 0x5
        jc L_46605d
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esi + 0xc]
        push 0x1
        push edx
        mov edi, dword ptr [ecx + 0x8]
        push 0x56540c
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov eax, dword ptr [esp + 0x20]
        add esp, 0x10
        cmp eax, ebp
        jz L_46612c
        mov dword ptr [esi + 0x28], 0xffff4020
        jmp L_466133
    L_46612c:
        mov dword ptr [esi + 0x28], 0xffffffff
    L_466133:
        mov eax, dword ptr [esp + 0x98]
        push ebp
        push ebp
        push 0x216
        push eax
        call dword ptr [input_dispatch]
        mov ebp, dword ptr [esp + 0xb0]
        add esp, 0x10
        mov dword ptr [esi + 0x4], eax
        jmp L_466714
    L_466159:
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x2c]
        fstp dword ptr [esi + 0x2c]
        jmp L_466714
    L_466169:
        mov eax, ebp
        sub eax, 0x216
        jz L_466500
        sub eax, 0x25
        jz L_466217
        sub eax, 0x3
        jnz L_466714
        mov ebx, dword ptr [esp + 0xa8]
        test ebx, ebx
        jz L_4662c6
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ecx + 0xf8]
        test eax, eax
        jz L_4662c6
        mov edi, dword ptr [esp + 0xa4]
        lea edx, dword ptr [esp + 0x48]
        lea eax, dword ptr [esp + 0x1c]
        push edx
        lea ecx, dword ptr [esi + edi*4 + 0xf8]
        push eax
        push ecx
        push ebx
        call dword ptr [locator_resolve_checked_42d5d0]
        lea eax, dword ptr [edi + edi*2]
        lea edx, dword ptr [esp + 0x58]
        push edx
        lea edx, dword ptr [esp + 0x30]
        lea ecx, dword ptr [esi + eax*4 + 0x10c]
        mov eax, dword ptr [esi]
        push ecx
        push edx
        push 0x0
        push ebx
        push eax
        call dword ptr [fn_4a5280]
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ebx + 0x1c]
        push 0x0
        push edx
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        push eax
        push ecx
        call dword ptr [send_235_42df10]
        add esp, 0x3c
        mov dword ptr [esi + edi*4 + 0xe4], 0x0
    L_466207:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x84
        ret
    L_466217:
        mov eax, dword ptr [esp + 0xa8]
        mov dword ptr [esp + 0x10], 0x0
        mov dword ptr [esp + 0x14], eax
        xor edi, edi
        lea eax, dword ptr [esi + 0x30]
    L_46622f:
        cmp dword ptr [eax], 0x0
        jz L_46624d
        inc edi
        add eax, 0x4
        cmp edi, 0x5
        jc L_46622f
        mov eax, 0x40
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x84
        ret
    L_46624d:
        mov eax, dword ptr [esi + 0x4]
        lea ecx, dword ptr [esp + 0x28]
        lea edx, dword ptr [esp + 0x54]
        push ecx
        push edx
        push 0x561128
        push eax
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jnz L_46627c
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x84
        ret
    L_46627c:
        mov ecx, dword ptr [esp + 0x84]
        mov edx, dword ptr [esp + 0x88]
        mov eax, dword ptr [esp + 0x8c]
        mov dword ptr [esp + 0x1c], ecx
        mov ecx, dword ptr [esp + 0x54]
        mov dword ptr [esp + 0x20], edx
        mov edx, dword ptr [esp + 0x58]
        mov dword ptr [esp + 0x3c], ecx
        mov ecx, dword ptr [esi]
        mov dword ptr [esp + 0x24], eax
        mov eax, dword ptr [esp + 0x5c]
        push ecx
        mov dword ptr [esp + 0x44], edx
        mov dword ptr [esp + 0x48], eax
        call dword ptr [follow_link_42d7b0]
        mov ebx, eax
        add esp, 0x4
        test ebx, ebx
        jnz L_4662d6
    L_4662c6:
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x84
        ret
    L_4662d6:
        mov ebp, dword ptr [esp + 0xa4]
        lea edx, dword ptr [esp + 0x30]
        push 0x0
        lea eax, dword ptr [esp + 0x18]
        push edx
        push eax
        push ebp
        call dword ptr [locator_resolve_checked_42d5d0]
        fld dword ptr [esp + 0x40]
        fsub dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x58]
        push ecx
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x48]
        fsub dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x4c]
        fsub dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x64]
        call dword ptr [vec3_normalize_53ca50]
        fstp dword ptr [esp + 0x3c]
        mov eax, dword ptr [esi]
        mov edx, dword ptr [ebx + 0x78]
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [eax + 0x90]
        add esp, 0x14
        push ebx
        push edx
        push 0x3fc00000
        push 0x3f7c1c82
        push ecx
        mov ecx, dword ptr [esi + 0x2c]
        lea edx, dword ptr [esp + 0x44]
        fstp dword ptr [esp]
        push ecx
        push ebp
        push edx
        lea ecx, dword ptr [esp + 0x5c]
        lea edx, dword ptr [esp + 0x3c]
        push ecx
        push edx
        lea ecx, dword ptr [esp + 0x38]
        lea edx, dword ptr [esi + 0x164]
        push ecx
        mov ecx, dword ptr [esp + 0x54]
        push edx
        push eax
        lea eax, dword ptr [esp + 0x7c]
        push eax
        push ecx
        call dword ptr [attack_check_flags_42d650]
        mov ebx, eax
        add esp, 0x3c
        test ebx, ebx
        jnz L_4664a1
        mov ebx, 0x1
        lea eax, dword ptr [edi + edi*2]
        mov dword ptr [esi + edi*4 + 0x148], ebx
        mov edx, dword ptr [ebp + 0x10]
        mov dword ptr [esi + edi*4 + 0xe4], edx
        mov edx, dword ptr [esp + 0x3c]
        lea ecx, dword ptr [esi + eax*4 + 0x10c]
        mov eax, dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x28]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x44]
        mov dword ptr [ecx + 0x4], eax
        lea eax, dword ptr [edi + edi*2]
        mov dword ptr [ecx + 0x8], edx
        mov edx, dword ptr [esp + 0x1c]
        lea ecx, dword ptr [esi + eax*8 + 0x6c]
        mov eax, dword ptr [esp + 0x20]
        mov dword ptr [esi + edi*4 + 0xf8], 0xffffffff
        fstp dword ptr [esi + edi*4 + 0x44]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [ecx + 0x4], eax
        lea eax, dword ptr [edi + edi*2 + 0xf]
        mov dword ptr [ecx + 0x8], edx
        mov edx, dword ptr [esp + 0x30]
        lea ecx, dword ptr [esi + eax*8]
        mov eax, dword ptr [esp + 0x34]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x38]
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], edx
        mov eax, dword ptr [esi + 0x15c]
        test eax, eax
        jnz L_466429
        mov eax, dword ptr [esp + 0x98]
        push ebx
        push ebx
        push 0x0
        push eax
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [esi + 0x15c], eax
    L_466429:
        mov eax, dword ptr [esi + edi*4 + 0x16c]
        test eax, eax
        jnz L_46645b
        push 0x0
        push ebx
        push 0xff6464ff
        lea ecx, dword ptr [esp + 0x28]
        push 0x40e00000
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [light_entry_add_53ed30]
        add esp, 0x18
        mov dword ptr [esi + edi*4 + 0x16c], eax
    L_46645b:
        mov dword ptr [esi + 0x2c], 0x0
        mov dword ptr [esi + edi*4 + 0x30], ebx
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_466477
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_466477:
        jz L_46648d
        lea edx, dword ptr [esp + 0x1c]
        push edx
        push 0x2d7
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        jmp L_4664a9
    L_46648d:
        lea eax, dword ptr [esp + 0x1c]
        push eax
        push 0x2d8
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        jmp L_4664a9
    L_4664a1:
        cmp ebx, 0x80
        jnz L_4664f3
    L_4664a9:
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
        jz L_4664f3
        push ecx
        call dword ptr [list_remove]
        mov edx, dword ptr [esp + 0x14]
        push edx
        call dword ptr [send_114_49ae00]
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [list_nonempty_or_dispatch_42da70]
        add esp, 0xc
    L_4664f3:
        mov eax, ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x84
        ret
    L_466500:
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
        add esp, 0x84
        ret
    L_46651c:
        lea eax, dword ptr [ebp - 0x241]
        cmp eax, 0xe
        ja L_466714
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_466770]
        cmp edx, 0
        je L_46653a
        cmp edx, 1
        je L_46656e
        cmp edx, 2
        je L_466547
        cmp edx, 3
        je L_4665af
        cmp edx, 4
        je L_4666f6
        cmp edx, 5
        je L_466558
        cmp edx, 6
        je L_466714
        int 3  // Sprungtabelle 0x466754 (7 Einträge), edx vorher geprüft
    L_46653a:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x84
        ret
    L_466547:
        mov eax, dword ptr [esi + 0x164]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x84
        ret
    L_466558:
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [has_matching_entry_42d990]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x84
        ret
    L_46656e:
        mov ecx, dword ptr [esi]
        push ecx
        call dword ptr [entry_consume_dispatch_113_42e050]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_4665a2
        mov esi, dword ptr [esi + 0x4]
        test esi, esi
        jz L_4665a2
        mov eax, dword ptr [esp + 0xa4]
        test eax, eax
        jnz L_4665a2
        add esi, 0x18
        push esi
        push 0x2ef
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_4665a2:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x84
        ret
    L_4665af:
        mov eax, edi
        dec eax
        jz L_46669f
        dec eax
        mov eax, dword ptr [esi]
        jz L_46663a
        mov ecx, dword ptr [eax + 0xf8]
        test ecx, ecx
        jz L_466714
        mov edx, dword ptr [eax + 0x1c]
        mov eax, dword ptr [ecx + 0x1c]
        push edx
        push 0x0
        push eax
        call dword ptr [command_allowed_42cf10]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_466714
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
        test edi, edi
        jz L_466714
        test eax, eax
        jz L_466714
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [edi + 0x8]
        push 0x56125c
        push 0x561258
        push 0x0
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_466714
    L_46663a:
        mov eax, dword ptr [eax + 0xf8]
        test eax, eax
        jz L_466714
        mov eax, dword ptr [eax + 0xf8]
        test eax, eax
        jz L_466714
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
        jz L_466714
        test eax, eax
        jz L_466714
        mov edx, dword ptr [eax + 0x8]
        mov eax, dword ptr [edi + 0x8]
        push 0x56125c
        push 0x565398
        push 0x0
        push 0x0
        push edx
        push eax
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_466714
    L_46669f:
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ecx + 0xf8]
        test eax, eax
        jz L_466714
        mov eax, dword ptr [eax + 0xf8]
        test eax, eax
        jz L_466714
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
        jz L_466714
        test eax, eax
        jz L_466714
        mov eax, dword ptr [eax + 0x8]
        mov ecx, dword ptr [edi + 0x8]
        push 0x56125c
        push 0x565394
        push 0x0
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_466714
    L_4666f6:
        mov edx, dword ptr [esi]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_466714
        mov eax, dword ptr [eax + 0x8]
        push eax
        call dword ptr [partner_release_541ac0]
        add esp, 0x4
    L_466714:
        mov edx, dword ptr [esp + 0xa4]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0xb4]
        mov ecx, esp
        mov dword ptr [ecx], ebp
        mov dword ptr [ecx + 0x4], edx
        mov edx, dword ptr [esp + 0xa4]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0xa8]
        push ecx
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
RE_HOOK(0x465cd0, entry_da_message_465cd0, "81 ec 84 00 00 00");

// Rückruf, nur als Direktwert erreichbar (Fundstelle laut work/x_inventory.txt eine andere Rückruffunktion).
// Ruft u. a. fn_466b70, send_11a_49ad60, frame_seconds_get, vec3_normalize_53ca50.
// naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x466780
__declspec(naked) int __cdecl fn_466780() {
    __asm {
        sub esp, 0xb0
        push ebp
        push esi
        mov esi, dword ptr [esp + 0xc0]
        push edi
        mov edi, dword ptr [esp + 0xc8]
        mov eax, dword ptr [esi + edi*4 + 0x30]
        test eax, eax
        jz L_466b5e
        mov eax, dword ptr [esi + edi*4 + 0x148]
        test eax, eax
        jz L_4667cb
        mov eax, dword ptr [esp + 0xc0]
        push edi
        push esi
        push eax
        call fn_466b70
        add esp, 0xc
        mov dword ptr [esi + edi*4 + 0x148], 0x0
    L_4667cb:
        mov ecx, dword ptr [esi + edi*4 + 0xe4]
        push ebx
        push ecx
        call dword ptr [send_11a_49ad60]
        mov dword ptr [esp + 0x20], eax
        call dword ptr [frame_seconds_get]
        fstp dword ptr [esp + 0x4c]
        lea ecx, dword ptr [edi + edi*2]
        lea edx, dword ptr [edi + edi*2 + 0xf]
        fld dword ptr [esi + edx*8]
        lea ebx, dword ptr [esi + ecx*8]
        lea eax, dword ptr [esi + edx*8]
        mov dword ptr [esp + 0x50], eax
        fsub dword ptr [ebx + 0x6c]
        lea ebp, dword ptr [ebx + 0x6c]
        mov edx, ebp
        fstp dword ptr [esp + 0x14]
        fld dword ptr [ebx + 0x7c]
        fsub dword ptr [ebx + 0x70]
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x5c], eax
        mov eax, ebp
        mov ecx, dword ptr [edx + 0x4]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [ebx + 0x80]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x60], ecx
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x64], edx
        fsub dword ptr [ebx + 0x74]
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x78], ecx
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x7c], edx
        mov eax, dword ptr [eax + 0x8]
        push ecx
        fstp dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x84], eax
        call dword ptr [vec3_normalize_53ca50]
        fstp st
        fld dword ptr [esi + edi*4 + 0x58]
        fmul dword ptr [esp + 0x18]
        add esp, 0x8
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x34], 0x0
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esi + edi*4 + 0x58]
        fmul dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x38], 0x3f800000
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esi + edi*4 + 0x58]
        fmul dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [ebp]
        fstp dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [ebx + 0x70]
        mov edx, dword ptr [esp + 0x58]
        mov dword ptr [esp + 0x20], edx
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [ebx + 0x74]
        mov eax, dword ptr [esp + 0x5c]
        mov dword ptr [esp + 0x24], eax
        fstp dword ptr [esp + 0x60]
        mov ecx, dword ptr [esp + 0x60]
        mov dword ptr [esp + 0x28], ecx
        mov eax, dword ptr [esi + 0x160]
        xor ebp, ebp
        push 0x180888
        push ebp
        mov ecx, dword ptr [esi + eax*4 + 0x14]
        push 0x3f800000
        push 0x3e99999a
        lea edx, dword ptr [esp + 0x30]
        push 0x3e99999a
        push edx
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        mov eax, dword ptr [esi + edi*4 + 0x16c]
        add esp, 0x20
        cmp eax, ebp
        jz L_466924
        lea edx, dword ptr [esp + 0x58]
        push edx
        push eax
        call dword ptr [copy3_to_28_53f260]
        add esp, 0x8
    L_466924:
        mov ebx, dword ptr [esp + 0x1c]
        cmp ebx, ebp
        jz L_46698f
        lea eax, dword ptr [esp + 0x3c]
        push ebp
        lea ecx, dword ptr [esi + edi*4 + 0xf8]
        push eax
        push ecx
        push ebx
        call dword ptr [locator_resolve_checked_42d5d0]
        fld dword ptr [esp + 0x4c]
        fsub dword ptr [esp + 0x68]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x50]
        fsub dword ptr [esp + 0x6c]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x54]
        fsub dword ptr [esp + 0x70]
        fst dword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x24]
        faddp st(1), st
        fld dword ptr [esp + 0x20]
        fmul dword ptr [esp + 0x20]
        faddp st(1), st
        fstp dword ptr [esp + 0x2c]
        mov edx, dword ptr [esp + 0x2c]
        push edx
        call dword ptr [sqrt_guarded_53c9f0]
        add esp, 0x14
        jmp L_4669ab
    L_46698f:
        fld dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x0
    L_4669ab:
        fcomp dword ptr ds:[0x55c6c0]
        fnstsw ax
        test ah, 0x1
        jz L_466a5a
        mov dword ptr [esi + edi*4 + 0x58], ebp
        mov dword ptr [esi + edi*4 + 0x30], ebp
        mov eax, dword ptr [esi + edi*4 + 0x16c]
        cmp eax, ebp
        jz L_4669df
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
        mov dword ptr [esi + edi*4 + 0x16c], ebp
    L_4669df:
        cmp ebx, ebp
        jz L_466afc
        mov eax, dword ptr [esp + 0x3c]
        mov ecx, dword ptr [esp + 0x40]
        mov edx, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x20], eax
        mov eax, dword ptr [esi]
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x24], ecx
        mov dword ptr [esp + 0x28], edx
        mov dword ptr [esp + 0x38], 0x3f800000
        mov ecx, dword ptr [eax + 0xcc]
        push ebx
        push edi
        push 0x23e
        push ecx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x10]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x20]
        push 0x180888
        push ebp
        push 0x40400000
        push 0x3fcccccd
        push 0x3fcccccd
        push edx
        push eax
        jmp L_466aee
    L_466a5a:
        fld dword ptr [esi + edi*4 + 0x58]
        fld dword ptr [esi + edi*4 + 0x44]
        fsub dword ptr ds:[0x55c30c]
        fcompp
        fnstsw ax
        test ah, 0x1
        jz L_466afc
        mov dword ptr [esi + edi*4 + 0x58], ebp
        mov dword ptr [esi + edi*4 + 0x30], ebp
        mov eax, dword ptr [esi + edi*4 + 0x16c]
        cmp eax, ebp
        jz L_466a98
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
        mov dword ptr [esi + edi*4 + 0x16c], ebp
    L_466a98:
        mov eax, dword ptr [esp + 0x4c]
        push 0x180888
        push ebp
        push 0x40400000
        mov ecx, dword ptr [eax]
        mov edx, dword ptr [eax + 0x4]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x2c], ecx
        mov dword ptr [esp + 0x30], edx
        mov edx, dword ptr [esi + 0x10]
        push 0x3f800000
        lea ecx, dword ptr [esp + 0x30]
        push 0x3f800000
        push ecx
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x40], eax
        mov dword ptr [esp + 0x50], 0x3f800000
        push edx
    L_466aee:
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
    L_466afc:
        fld dword ptr [esp + 0x48]
        fmul dword ptr ds:[0x55c4c4]
        pop ebx
        fadd dword ptr [esi + edi*4 + 0x58]
        fstp dword ptr [esi + edi*4 + 0x58]
        fld dword ptr [esp + 0x44]
        fadd dword ptr [esi + 0x168]
        fcom dword ptr ds:[0x55c33c]
        fst dword ptr [esi + 0x168]
        fnstsw ax
        test ah, 0x41
        jnz L_466b5c
        mov ecx, dword ptr [esi + 0x160]
        fsub dword ptr ds:[0x55c33c]
        inc ecx
        mov eax, ecx
        mov dword ptr [esi + 0x160], ecx
        cmp eax, 0x5
        fstp dword ptr [esi + 0x168]
        jnz L_466b5e
        mov dword ptr [esi + 0x160], ebp
        pop edi
        pop esi
        pop ebp
        add esp, 0xb0
        ret
    L_466b5c:
        fstp st
    L_466b5e:
        pop edi
        pop esi
        pop ebp
        add esp, 0xb0
        ret
    }
}
RE_HOOK(0x466780, fn_466780, "81 ec b0 00 00 00");

// Rückruf, nur als Direktwert erreichbar (Fundstelle laut work/x_inventory.txt eine andere Rückruffunktion).
// Ruft u. a. stack_top_53c8f0, matrix_transform_vec3_53c7d0, vec3_normalize_53ca50, crt_rand_54e0bf.
// naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x466b70
__declspec(naked) int __cdecl fn_466b70() {
    __asm {
        sub esp, 0xc0
        mov eax, dword ptr [esp + 0xc4]
        push ebx
        push ebp
        push esi
        mov ecx, dword ptr [eax + 0x8]
        push edi
        push 0x5d0760
        mov edx, dword ptr [ecx + 0x10]
        mov ebp, dword ptr [edx + 0x50]
        mov dword ptr [esp + 0x48], ebp
        mov eax, dword ptr [ebp + 0x74]
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0xbc], 0x0
        mov dword ptr [esp + 0x44], ecx
        mov dword ptr [esp + 0xc0], 0x0
        mov dword ptr [esp + 0xc4], 0xbf800000
        call dword ptr [stack_top_53c8f0]
        push 0x5cee40
        mov esi, eax
        call dword ptr [stack_top_53c8f0]
        mov ebx, eax
        lea edx, dword ptr [esp + 0x3c]
        lea eax, dword ptr [esp + 0xc0]
        push edx
        push eax
        push esi
        call dword ptr [matrix_transform_vec3_53c7d0]
        mov ecx, dword ptr [esp + 0xf0]
        mov edi, dword ptr [esp + 0xec]
        lea edx, dword ptr [ecx + ecx*2]
        lea ecx, dword ptr [ecx + ecx*2 + 0xf]
        fld dword ptr [edi + ecx*8]
        lea eax, dword ptr [edi + edx*8]
        lea edx, dword ptr [esp + 0x24]
        push edx
        fsub dword ptr [eax + 0x6c]
        lea esi, dword ptr [eax + 0x6c]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [eax + 0x7c]
        fsub dword ptr [eax + 0x70]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [eax + 0x80]
        fsub dword ptr [eax + 0x74]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x54]
        fmul dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x50]
        fmul dword ptr [esp + 0x3c]
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x54]
        fmul dword ptr [esp + 0x34]
        fsubp st(1), st
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x50]
        fmul dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x38]
        fsubp st(1), st
        fstp dword ptr [esp + 0x30]
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x18
        fnstsw ax
        test ah, 0x40
        jnz L_466ebe
        mov eax, esi
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x50], ecx
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x6c], ecx
        mov dword ptr [esp + 0x54], edx
        mov edx, dword ptr [esi + 0x4]
        mov eax, dword ptr [eax + 0x8]
        lea ecx, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x58], eax
        mov eax, dword ptr [esi + 0x8]
        push ecx
        mov dword ptr [esp + 0x74], edx
        mov dword ptr [esp + 0x78], eax
        call dword ptr [vec3_normalize_53ca50]
        fstp st
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c398]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c398]
        add esp, 0x4
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c398]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x50]
        fadd st, st(1)
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0x54]
        fadd dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0x58]
        fadd dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x90]
        fadd dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x70]
        fadd dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0xa8]
        fld dword ptr [esp + 0x74]
        fadd dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0xac]
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c34c]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c34c]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c34c]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x50]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x54]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x58]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x6c]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x70]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x74]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x74]
        fld dword ptr [esp + 0x88]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0x8c]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0x90]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x90]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0xa4]
        fld dword ptr [esp + 0xa8]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0xa8]
        fld dword ptr [esp + 0xac]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0xac]
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        mov dword ptr [esp + 0x2c], 0x0
        idiv ecx
        mov dword ptr [esp + 0xb4], 0x3f460000
        mov dword ptr [esp + 0x60], 0x3f460000
        mov dword ptr [esp + 0x98], 0x3f800000
        mov dword ptr [esp + 0x7c], 0x3f800000
        lea esi, dword ptr [esp + 0x50]
        mov ebp, 0x4
        mov eax, edx
        xor edx, edx
        div ecx
        mov dword ptr [esp + 0x28], edx
        fild qword ptr [esp + 0x28]
        fmul dword ptr ds:[0x55c6c4]
        fmul dword ptr ds:[0x55c454]
        fst dword ptr [esp + 0x78]
        fst dword ptr [esp + 0x5c]
        fadd dword ptr ds:[0x55c418]
        fst dword ptr [esp + 0xb0]
        fstp dword ptr [esp + 0x94]
    L_466e7d:
        lea edx, dword ptr [esp + 0xc4]
        push edx
        push esi
        push ebx
        call dword ptr [vec3_transform]
        mov ecx, dword ptr [esp + 0xd0]
        mov edx, dword ptr [esp + 0xd4]
        mov eax, esi
        add esp, 0xc
        add esi, 0x1c
        dec ebp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0xcc]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [edi + 0x28]
        mov dword ptr [eax + 0x8], ecx
        mov dword ptr [esi - 0x20], edx
        jnz L_466e7d
        mov ebp, dword ptr [esp + 0x44]
    L_466ebe:
        mov ecx, dword ptr [edi + 0xc]
        lea eax, dword ptr [esp + 0x34]
        push -0x1
        push eax
        mov eax, dword ptr [esp + 0x48]
        push ecx
        push 0x1
        lea edx, dword ptr [esp + 0x58]
        push 0x4
        push edx
        push ebp
        call dword ptr [eax + 0xf0]
        add esp, 0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc0
        ret
    }
}
RE_HOOK(0x466b70, fn_466b70, "81 ec c0 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0xa1 (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. frame_seconds_get, draw_beam_quad_467100, node_release_492030,
// node_move_children_and_requeue_53f1f0; Texte "Export/Pows/h1_wrevolverm.po", "sprites/effects/muzzlf03.ppm"; 1
// Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die
// Exe verglichen).
// FUNCTION: STTA 0x467470
__declspec(naked) int __cdecl entry_a1_message_467470(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x84
        push ebx
        push esi
        push edi
        call dword ptr [frame_seconds_get]
        mov eax, dword ptr [esp + 0x94]
        mov ebx, dword ptr [esp + 0x9c]
        cmp ebx, 0x241
        mov ecx, dword ptr [eax + 0x2c]
        fstp st
        mov esi, dword ptr [ecx + 0x8]
        ja L_467a51
        jz L_467a67
        cmp ebx, 0x213
        ja L_467739
        jz L_467729
        mov eax, ebx
        dec eax
        jz L_4675c8
        dec eax
        jz L_46751b
        sub eax, 0xe
        jnz L_46758b
        mov eax, dword ptr [esi + 0x34]
        test eax, eax
        jz L_4674fe
        mov ecx, dword ptr [esp + 0xa0]
        mov eax, dword ptr [ecx + 0x10]
        dec eax
        jnz L_4674eb
        push esi
        push ecx
        call dword ptr [draw_beam_quad_467100]
        add esp, 0x8
    L_4674eb:
        mov edx, dword ptr [esi + 0x34]
        push edx
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x34], 0x0
    L_4674fe:
        mov eax, dword ptr [esi + 0x40]
        test eax, eax
        jz L_46758b
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
        mov dword ptr [esi + 0x40], 0x0
        jmp L_46758b
    L_46751b:
        mov eax, dword ptr [esi + 0x40]
        test eax, eax
        jz L_467532
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
        mov dword ptr [esi + 0x40], 0x0
    L_467532:
        mov eax, dword ptr [esi + 0x34]
        test eax, eax
        jz L_467549
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x34], 0x0
    L_467549:
        call dword ptr [send_122_49ab00]
        mov ebx, eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_467584
    L_467562:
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
        test eax, eax
        jnz L_467562
    L_467584:
        mov ebx, dword ptr [esp + 0x9c]
    L_46758b:
        mov eax, dword ptr [esp + 0xa0]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0xb0]
        mov edx, esp
        mov dword ptr [edx], ebx
        mov dword ptr [edx + 0x4], eax
        mov eax, dword ptr [esp + 0xa0]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0xa4]
        push edx
        push eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
    L_4675be:
        pop edi
        pop esi
        pop ebx
        add esp, 0x84
        ret
    L_4675c8:
        mov ecx, dword ptr [esp + 0xa0]
        mov edx, dword ptr [esp + 0xa4]
        fld dword ptr ds:[0x55c30c]
        mov dword ptr [esi], ecx
        fdiv dword ptr [ecx + 0x90]
        mov dword ptr [esi + 0x34], 0x0
        mov dword ptr [esi + 0x38], 0xd6
        mov dword ptr [esi + 0x3c], 0xffffffff
        mov dword ptr [esi + 0x40], 0x0
        fstp dword ptr [esi + 0x8]
        mov eax, dword ptr [edx + 0x3c]
        dec eax
        jz L_467628
        dec eax
        jz L_46761a
        mov eax, dword ptr [ecx + 0xa4]
        lea ecx, dword ptr [esp + 0xc]
        push eax
        push ecx
        jmp L_467634
    L_46761a:
        mov edx, dword ptr [ecx + 0xa4]
        lea eax, dword ptr [esp + 0xc]
        push edx
        push eax
        jmp L_467634
    L_467628:
        mov ecx, dword ptr [ecx + 0xa4]
        lea edx, dword ptr [esp + 0xc]
        push ecx
        push edx
    L_467634:
        call dword ptr [sub_402450]
        push eax
        push 0x561260
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x48]
        add esp, 0x10
        rep stosd
        mov eax, dword ptr [esp + 0xa4]
        push 0x0
        add eax, 0x8
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x50], 0x0
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x3c], ecx
        lea ecx, dword ptr [esp + 0x3c]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x44], edx
        mov edx, dword ptr [esp + 0x14]
        mov eax, dword ptr [eax + 0x8]
        push 0x0
        mov dword ptr [esp + 0x4c], eax
        push 0x0
        fld dword ptr [esp + 0x50]
        fadd dword ptr ds:[0x55c3b4]
        push edx
        mov dword ptr [esp + 0x68], 0x3f800000
        fstp dword ptr [esp + 0x54]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        test eax, eax
        jz L_4676e9
        mov dword ptr [eax + 0x8], edi
        push eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_push_back]
        add esp, 0x8
    L_4676e9:
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esi + 0xc]
        push 0x1
        push edx
        mov edi, dword ptr [ecx + 0x8]
        push 0x56540c
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov eax, dword ptr [esp + 0xa4]
        push 0x0
        push 0x0
        push 0x216
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x20
        mov dword ptr [esi + 0x4], eax
        jmp L_46758b
    L_467729:
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x8]
        fstp dword ptr [esi + 0x8]
        jmp L_46758b
    L_467739:
        mov eax, ebx
        sub eax, 0x216
        jz L_467a36
        sub eax, 0x25
        jz L_467763
        sub eax, 0x4
        jnz L_46758b
        mov eax, 0x1
        pop edi
        pop esi
        pop ebx
        add esp, 0x84
        ret
    L_467763:
        mov ecx, dword ptr [esp + 0xa4]
        lea ebx, dword ptr [esi + 0x3c]
        lea edx, dword ptr [esp + 0x28]
        lea eax, dword ptr [esp + 0x38]
        mov dword ptr [ebx], ecx
        mov ecx, dword ptr [esi + 0x4]
        push edx
        push eax
        push 0x561128
        push ecx
        mov dword ptr [esp + 0x1c], 0x0
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jnz L_4677a5
        mov eax, 0x100
        pop edi
        pop esi
        pop ebx
        add esp, 0x84
        ret
    L_4677a5:
        mov edx, dword ptr [esp + 0x68]
        mov eax, dword ptr [esp + 0x6c]
        mov ecx, dword ptr [esp + 0x70]
        mov dword ptr [esp + 0x10], edx
        mov edx, dword ptr [esp + 0x38]
        mov dword ptr [esp + 0x14], eax
        mov eax, dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x2c], edx
        mov edx, dword ptr [esi]
        mov dword ptr [esp + 0x18], ecx
        mov ecx, dword ptr [esp + 0x40]
        push edx
        mov dword ptr [esp + 0x34], eax
        mov dword ptr [esp + 0x38], ecx
        call dword ptr [follow_link_42d7b0]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jnz L_4677f5
        mov eax, 0x100
        pop edi
        pop esi
        pop ebx
        add esp, 0x84
        ret
    L_4677f5:
        lea eax, dword ptr [esp + 0x84]
        lea ecx, dword ptr [esp + 0x1c]
        push eax
        push ecx
        push ebx
        mov ebx, dword ptr [esp + 0xac]
        push ebx
        call dword ptr [locator_resolve_checked_42d5d0]
        fld dword ptr [esp + 0x2c]
        fsub dword ptr [esp + 0x20]
        lea edx, dword ptr [esp + 0x88]
        push edx
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0x34]
        fsub dword ptr [esp + 0x28]
        fstp dword ptr [esp + 0x90]
        fld dword ptr [esp + 0x38]
        fsub dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x94]
        call dword ptr [vec3_normalize_53ca50]
        fstp dword ptr [esp + 0x3c]
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [edi + 0x78]
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [eax + 0x90]
        add esp, 0x14
        mov edx, dword ptr [esi + 0x8]
        push edi
        push ecx
        push 0x3f800000
        push 0x3f7c1c82
        push ecx
        lea ecx, dword ptr [esp + 0x30]
        fstp dword ptr [esp]
        push edx
        push ebx
        push ecx
        lea edx, dword ptr [esp + 0x4c]
        lea ecx, dword ptr [esp + 0x30]
        push edx
        push ecx
        lea edx, dword ptr [esp + 0x34]
        lea ecx, dword ptr [esi + 0x38]
        push edx
        push ecx
        push eax
        mov eax, dword ptr [esp + 0x5c]
        lea edx, dword ptr [esp + 0xac]
        push edx
        push eax
        call dword ptr [attack_check_flags_42d650]
        add esp, 0x3c
        and eax, 0xffffffef
        jnz L_4675be
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [esp + 0x10]
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x14]
        lea ecx, dword ptr [esi + 0x1c]
        mov dword ptr [esi + 0x8], 0x0
        fstp dword ptr [esi + 0x28]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0x14]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x18]
        fstp dword ptr [esi + 0x2c]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [esp + 0x18]
        mov dword ptr [ecx + 0x4], eax
        fstp dword ptr [esi + 0x30]
        mov dword ptr [ecx + 0x8], edx
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000003
        jns L_4678fe
        dec eax
        or eax, 0xfffffffc
        inc eax
    L_4678fe:
        dec eax
        jz L_46791f
        dec eax
        jz L_467913
        dec eax
        jnz L_46792b
        fld dword ptr [esi + 0x28]
        fadd dword ptr ds:[0x55c5c0]
        fstp dword ptr [esi + 0x28]
    L_467913:
        fld dword ptr [esi + 0x2c]
        fadd dword ptr ds:[0x55c5c0]
        fstp dword ptr [esi + 0x2c]
    L_46791f:
        fld dword ptr [esi + 0x30]
        fadd dword ptr ds:[0x55c5c0]
        fstp dword ptr [esi + 0x30]
    L_46792b:
        mov eax, dword ptr [esi + 0x40]
        test eax, eax
        jnz L_467953
        push 0x0
        push 0x1
        push -0x78
        lea eax, dword ptr [esp + 0x1c]
        push 0x40400000
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [light_entry_add_53ed30]
        add esp, 0x18
        mov dword ptr [esi + 0x40], eax
    L_467953:
        mov ecx, dword ptr [esp + 0x1c]
        mov edx, dword ptr [esp + 0x20]
        mov eax, dword ptr [esp + 0x24]
        push 0x180888
        push 0x0
        mov dword ptr [esp + 0x40], ecx
        push 0x40a00000
        push 0x3f800000
        lea ecx, dword ptr [esp + 0x48]
        push 0x3f800000
        push ecx
        push 0x16
        mov dword ptr [esp + 0x60], 0x0
        mov dword ptr [esp + 0x64], 0x0
        mov dword ptr [esp + 0x68], 0x0
        mov dword ptr [esp + 0x58], edx
        mov dword ptr [esp + 0x5c], eax
        mov dword ptr [esp + 0x6c], 0x3f800000
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        mov eax, dword ptr [esi + 0x34]
        add esp, 0x20
        test eax, eax
        jnz L_4679e5
        mov edx, dword ptr [esp + 0x94]
        push 0x1
        push 0x1
        push 0x0
        push edx
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [esi + 0x34], eax
    L_4679e5:
        lea eax, dword ptr [esp + 0x84]
        lea ecx, dword ptr [esp + 0x2c]
        push eax
        mov eax, dword ptr [esi]
        lea edx, dword ptr [esp + 0x20]
        push ecx
        push edx
        push 0x0
        push ebx
        push eax
        call dword ptr [fn_4a5280]
        mov esi, dword ptr [esi]
        mov ecx, dword ptr [ebx + 0x1c]
        push 0x0
        push ecx
        mov edx, dword ptr [esi + 0x1c]
        push edx
        push eax
        push esi
        call dword ptr [send_235_42df10]
        lea eax, dword ptr [esp + 0x3c]
        push eax
        push 0x2c5
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x34
    L_467a27:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebx
        add esp, 0x84
        ret
    L_467a36:
        mov ecx, dword ptr [esi]
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        mov eax, dword ptr [eax + 0x8]
        add esp, 0x4
        pop edi
        pop esi
        pop ebx
        add esp, 0x84
        ret
    L_467a51:
        lea eax, dword ptr [ebx - 0x244]
        cmp eax, 0xb
        ja L_46758b
        cmp eax, 0
        je L_467a80
        cmp eax, 1
        je L_467a73
        cmp eax, 2
        je L_467a95
        cmp eax, 3
        je L_467bf9
        cmp eax, 4
        je L_467a27
        cmp eax, 5
        je L_46758b
        cmp eax, 6
        je L_46758b
        cmp eax, 7
        je L_46758b
        cmp eax, 8
        je L_46758b
        cmp eax, 9
        je L_46758b
        cmp eax, 10
        je L_46758b
        cmp eax, 11
        je L_467a67
        int 3  // Sprungtabelle 0x467c20 (12 Einträge), eax vorher geprüft
    L_467a67:
        xor eax, eax
        pop edi
        pop esi
        pop ebx
        add esp, 0x84
        ret
    L_467a73:
        mov eax, dword ptr [esi + 0x38]
        pop edi
        pop esi
        pop ebx
        add esp, 0x84
        ret
    L_467a80:
        mov edx, dword ptr [esi]
        push edx
        call dword ptr [entry_consume_dispatch_113_42e050]
        add esp, 0x4
        pop edi
        pop esi
        pop ebx
        add esp, 0x84
        ret
    L_467a95:
        mov eax, dword ptr [esp + 0xa0]
        dec eax
        jz L_467b8f
        dec eax
        jz L_467b25
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0xf8]
        test ecx, ecx
        jz L_46758b
        mov eax, dword ptr [eax + 0x1c]
        mov ecx, dword ptr [ecx + 0x1c]
        push eax
        push 0x0
        push ecx
        call dword ptr [command_allowed_42cf10]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_46758b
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
        jz L_46758b
        test eax, eax
        jz L_46758b
        mov edx, dword ptr [eax + 0x8]
        mov eax, dword ptr [edi + 0x8]
        push 0x56125c
        push 0x561258
        push 0x0
        push 0x0
        push edx
        push eax
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_46758b
    L_467b25:
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ecx + 0xf8]
        test eax, eax
        jz L_46758b
        mov eax, dword ptr [eax + 0xf8]
        test eax, eax
        jz L_46758b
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
        jz L_46758b
        test eax, eax
        jz L_46758b
        mov eax, dword ptr [eax + 0x8]
        mov ecx, dword ptr [edi + 0x8]
        push 0x56125c
        push 0x565398
        push 0x0
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_46758b
    L_467b8f:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0xf8]
        test eax, eax
        jz L_46758b
        mov eax, dword ptr [eax + 0xf8]
        test eax, eax
        jz L_46758b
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
        jz L_46758b
        test eax, eax
        jz L_46758b
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [edi + 0x8]
        push 0x56125c
        push 0x565394
        push 0x0
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
        jmp L_46758b
    L_467bf9:
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_46758b
        mov ecx, dword ptr [eax + 0x8]
        push ecx
        call dword ptr [partner_release_541ac0]
        add esp, 0x4
        jmp L_46758b
    }
}
RE_HOOK(0x467470, entry_a1_message_467470, "81 ec 84 00 00 00");
