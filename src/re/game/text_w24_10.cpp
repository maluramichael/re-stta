// Nachbauten aus Welle 24, Paket 10 (0x502e40 bis 0x517430): Rückrufe, die nur als Direktwert vorkommen
// (meist Nachrichtenfunktionen von Tabelleneinträgen), alle als naked asm 1:1 aus dem Listing. Beleg ghidra/dump.py
// <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include "switch_tables.h"

namespace {
auto* const sub_402450 = re::orig<void* __cdecl()>(0x402450);
auto* const state_name_index_427880 = re::orig<int __cdecl(const char*)>(0x427880);
auto* const anim_name_index_427990 = re::orig<int __cdecl(const char*)>(0x427990);
auto* const state_name_index_434410 = re::orig<int __cdecl(const char* name)>(0x434410);
auto* const cast_vector_from_quat_4704a0 = re::orig<void __cdecl(int, int)>(0x4704a0);
auto* const swap_5b1cd0_47a520 = re::orig<int __cdecl(int)>(0x47a520);
auto* const foreach_result_488110 = re::orig<int __cdecl(void*, const char*)>(0x488110);
auto* const list_foreach_others_48d950 = re::orig<int __cdecl(void*, int, void*, void*)>(0x48d950);
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const node_recycle_to_pool_493de0 = re::orig<int __cdecl(void*)>(0x493de0);
auto* const list_take_first_14_497330 = re::orig<void* __cdecl(void*)>(0x497330);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const send_11b_49adc0 = re::orig<void* __cdecl()>(0x49adc0);
auto* const dispatch_113_49ade0 = re::orig<int __cdecl(int, int)>(0x49ade0);
auto* const send_114_49ae00 = re::orig<int __cdecl(void*)>(0x49ae00);
auto* const node_add_pos_pair_4a46f0 = re::orig<int __cdecl(void*, const int*, const int*)>(0x4a46f0);
auto* const global_5b7f08_thunk_4a71c0 = re::orig<int __cdecl()>(0x4a71c0);
auto* const send_733_flag0_4adf00 = re::orig<int __cdecl(const int* a, const int* b, const int* c)>(0x4adf00);
auto* const slot_by_field40_164_4b03a0 = re::orig<int __cdecl(void*, int)>(0x4b03a0);
auto* const global_5b7ec8_get = re::orig<int __cdecl()>(0x4edae0);
auto* const global_5b7ef0_get = re::orig<int __cdecl()>(0x4eff90);
auto* const global_5b7e88_get = re::orig<void* __cdecl()>(0x4effd0);
auto* const global_5b7ec4_get = re::orig<void* __cdecl()>(0x4f0020);
auto* const global_5b7ecc_get = re::orig<int __cdecl()>(0x4f0030);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const global_5b7f18_get = re::orig<int __cdecl()>(0x4f0090);
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const sound_play_plain_volume_4f4c10 = re::orig<int __cdecl(int, const void*)>(0x4f4c10);
auto* const sample_stop_4f4c70 = re::orig<int __cdecl(int)>(0x4f4c70);
auto* const heap_free_field8_4fa920 = re::orig<int __cdecl(void* p)>(0x4fa920);
auto* const unit_type_index_by_name_5036e0 = re::orig<int __cdecl(const char* name)>(0x5036e0);
auto* const table30_index_of_503740 = re::orig<int __cdecl(void* p, int v)>(0x503740);
auto* const sound_effect_slots_setup_50c800 = re::orig<void __cdecl(uint8_t* p)>(0x50c800);
auto* const grid_visit_at_pos_50ca00 = re::orig<int __cdecl(const float* pos)>(0x50ca00);
auto* const fx_1313_pair_spawn_50d940 = re::orig<int __cdecl(void*, float*)>(0x50d940);
auto* const entry_create_by_mode_50dc40 = re::orig<void* __cdecl(void* p, int mode)>(0x50dc40);
auto* const node_recycle_field_34_50dd20 = re::orig<int __cdecl(void* p)>(0x50dd20);
auto* const cast_vector_from_quat_50dd40 = re::orig<void __cdecl(uint8_t* p)>(0x50dd40);
auto* const thrust_effects_50e6b0 = re::orig<int __cdecl(int /*a*/, uint8_t* /*p*/, int /*b*/)>(0x50e6b0);
auto* const slot3c_acquire_50f600 = re::orig<void* __cdecl(int a, void* p, int idx)>(0x50f600);
auto* const slot3c_release_50f670 = re::orig<int __cdecl(void* p, int idx)>(0x50f670);
auto* const table70_collect_50fc80 = re::orig<int __cdecl(void* p, void* q)>(0x50fc80);
auto* const entry_find_or_create_511c10 = re::orig<int __cdecl(int, int*, int)>(0x511c10);
auto* const node_recycle_by_key_511d90 = re::orig<int __cdecl(int)>(0x511d90);
auto* const dropship_on_message_512180 =
    re::orig<int __cdecl(uint8_t* /*obj*/, int /*a2*/, uint32_t /*msg*/, int /*a4*/, int* /*a5*/)>(0x512180);
auto* const call_5421a0_cb514010_513fe0 = re::orig<int __cdecl(void* p)>(0x513fe0);
auto* const node_slot_acquire_20_516d90 = re::orig<int __cdecl(int a1, uint8_t* p, int idx)>(0x516d90);
auto* const node_slot_release_20_516de0 = re::orig<int __cdecl(uint8_t* p, int idx)>(0x516de0);
auto* const thrusters_update_517d00 = re::orig<int __cdecl(void* /*data*/, void* /*state*/, int /*which*/)>(0x517d00);
auto* const node_slot_acquire_38_518c40 = re::orig<int __cdecl(int a1, uint8_t* p, int idx)>(0x518c40);
auto* const node_slot_release_38_clear_70_518cb0 = re::orig<int __cdecl(uint8_t* p, int idx)>(0x518cb0);
auto* const stss_set_terran_mode_51a9b0 = re::orig<int __cdecl(void*, void*)>(0x51a9b0);
auto* const global_5bb1a0_get = re::orig<int __cdecl()>(0x51ac80);
auto* const table_entry_by_name_51bb70 = re::orig<char* __cdecl(uint8_t*, const char*)>(0x51bb70);
auto* const entries_resolve_type8_pairs_51ca70 = re::orig<int __cdecl(int, uint32_t, int)>(0x51ca70);
auto* const obj_inner_get_14_18_51cb40 = re::orig<int __cdecl(void*, int*, int*)>(0x51cb40);
auto* const entries_clear_bit1_by_key_51cba0 = re::orig<int __cdecl(int, int)>(0x51cba0);
auto* const field30_exchangef_51cbf0 = re::orig<float __cdecl(void*, int)>(0x51cbf0);
auto* const send_1213_to_5b7ffc_52cf50 = re::orig<int __cdecl(int, int)>(0x52cf50);
auto* const set_input_locked_52cfe0 = re::orig<int __cdecl(int)>(0x52cfe0);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const timer_delete = re::orig<void __cdecl(void* timer)>(0x537560);
auto* const timer_add_537610 = re::orig<int __cdecl(void*, int, int, int)>(0x537610);
auto* const table_instance_new_5379f0 = re::orig<void* __cdecl(int, void*, int, int, int)>(0x5379f0);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const list_869d20_add_entry_539020 =
    re::orig<void* __cdecl(int, int, const int*, const int*, const int*, const int*, int)>(0x539020);
auto* const list_push_back = re::orig<void __cdecl(void* list, void* node)>(0x53c0e0);
auto* const list_first = re::orig<void* __cdecl(void* list)>(0x53c140);
auto* const quat_from_vectors_fallback_53c220 =
    re::orig<void __cdecl(const float*, const float*, const float*, float*)>(0x53c220);
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const quat_to_matrix4_53cb90 = re::orig<void __cdecl(float*, const float*)>(0x53cb90);
auto* const quat_rotate_vec3_53d050 = re::orig<float* __cdecl(const float*, const float*, float*)>(0x53d050);
auto* const quat_to_euler_53d250 = re::orig<void __cdecl(const float* q, float* out)>(0x53d250);
auto* const node_move_children_and_requeue_53f1f0 = re::orig<int __cdecl(void*)>(0x53f1f0);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const dynamic_object_create_5400b0 = re::orig<int __cdecl(int, int, int, int, int, int)>(0x5400b0);
auto* const dynamic_object_create_arg7_540120 =
    re::orig<void* __cdecl(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f, uint32_t g)>(
        0x540120);
auto* const spw_find_trace_by_name_5401a0 = re::orig<int __cdecl(void*, const char*)>(0x5401a0);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const spw_find_named_child_then_541430_541a60 = re::orig<int __cdecl(int, const char*, void*, int*)>(0x541a60);
auto* const event_insert_type_field_5421a0 =
    re::orig<int __cdecl(void* obj, uint32_t a, int idx, uint32_t b, const void* src)>(0x5421a0);
auto* const set_name_field_148_542720 = re::orig<char* __cdecl(int, const char*)>(0x542720);
auto* const list_28_find_by_name_542750 = re::orig<void* __cdecl(uint8_t*, const char*)>(0x542750);
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const fill_bytes_backward_5455a0 = re::orig<void* __cdecl(void*, int, int)>(0x5455a0);
auto* const file_load_dispatch_wrapper_545d20 =
    re::orig<int __cdecl(const char* path, void* display, int* out, int a)>(0x545d20);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const strcmpi_crt = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
}  // namespace

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_50.cpp, table_entry_init_id43_502280).
// Ruft u. a. bt_log, entries_resolve_type8_pairs_51ca70, obj_inner_get_14_18_51cb40, global_5b7ec4_get; Texte
// "C1M6INIT_killed!", "PodDoor_A". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen
// die Exe verglichen).
// FUNCTION: STTA 0x502e40
__declspec(naked) int __cdecl fn_502e40() {
    __asm {
        sub esp, 0x4c
        push ebx
        mov ebx, dword ptr [esp + 0x5c]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x5c]
        cmp ebx, 0xc13
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        ja L_50311b
        jz L_50310a
        mov eax, ebx
        dec eax
        jz L_502e84
        dec eax
        jnz L_503177
        push 0x588254
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_503177
    L_502e84:
        mov eax, dword ptr [esp + 0x68]
        mov ecx, dword ptr [esp + 0x6c]
        mov dword ptr [esi + 0x8], eax
        push 0x2
        mov edx, dword ptr [ecx]
        push 0x588218
        push eax
        mov dword ptr [esi + 0xc], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov edx, dword ptr [edi + 0x14]
        lea eax, dword ptr [esp + 0x1c]
        lea ecx, dword ptr [esp + 0x20]
        push eax
        push ecx
        push edx
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov eax, dword ptr [esp + 0x28]
        add esp, 0x18
        mov dword ptr [esi + 0x10], eax
        push 0x0
        push 0x0
        push 0x11b
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x8]
        push 0x588248
        push ecx
        mov edi, eax
        call dword ptr [table_entry_by_name_51bb70]
        mov dword ptr [esp + 0x24], eax
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x60], 0x3f800000
        mov dword ptr [esp + 0x64], 0x0
        mov dword ptr [esp + 0x54], 0x0
        mov edx, dword ptr [edi + 0x8]
        lea eax, dword ptr [esp + 0x30]
        lea ebx, dword ptr [edi + 0xc]
        push 0x0
        push eax
        mov dword ptr [esp + 0x3c], edx
        mov dword ptr [esp + 0x60], 0x1
        mov dword ptr [esp + 0x58], ebx
        mov dword ptr [esp + 0x38], 0x24
        mov dword ptr [esp + 0x70], 0x0
        mov dword ptr [esp + 0x74], 0x0
        call dword ptr [dispatch_113_49ade0]
        mov dword ptr [esi + 0x18], eax
        mov edx, dword ptr [eax + 0x18]
        and edx, 0xff7fffff
        push 0x0
        mov dword ptr [eax + 0x18], edx
        mov eax, dword ptr [esi + 0x18]
        mov ecx, dword ptr [eax + 0x18]
        and ecx, 0xefffffff
        mov dword ptr [eax + 0x18], ecx
        mov edx, dword ptr [esi + 0x18]
        mov ecx, dword ptr [esp + 0x30]
        mov eax, dword ptr [edx + 0xcc]
        push ecx
        push 0xc15
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x18]
        mov edx, dword ptr [esi + 0x10]
        push 0x0
        push ecx
        push 0x93d
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x18]
        add esp, 0x40
        push 0x0
        push 0x0
        push 0x23c
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x8]
        push 0x58823c
        push edx
        call dword ptr [table_entry_by_name_51bb70]
        mov dword ptr [esp + 0x24], eax
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x60], 0x3f800000
        mov dword ptr [esp + 0x64], 0x0
        mov dword ptr [esp + 0x54], 0x0
        mov eax, dword ptr [edi + 0x8]
        lea ecx, dword ptr [esp + 0x30]
        push 0x0
        push ecx
        mov dword ptr [esp + 0x3c], eax
        mov dword ptr [esp + 0x60], 0x1
        mov dword ptr [esp + 0x58], ebx
        mov dword ptr [esp + 0x38], 0x24
        mov dword ptr [esp + 0x70], 0x2
        mov dword ptr [esp + 0x74], 0x0
        call dword ptr [dispatch_113_49ade0]
        mov edx, dword ptr [esp + 0x2c]
        mov dword ptr [esi + 0x14], eax
        mov eax, dword ptr [eax + 0xcc]
        push 0x0
        push edx
        push 0xc15
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x14]
        mov edx, dword ptr [esi + 0x10]
        push 0x1
        push ecx
        push 0x93d
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x14]
        add esp, 0x40
        mov ecx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x23b
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x14]
        push 0x0
        push 0x1
        push 0x241
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x56dd80
        push ecx
        call dword ptr [foreach_result_488110]
        mov edx, dword ptr ds:[0x5d20fc]
        push esi
        push 0x5031b0
        push eax
        push edx
        call dword ptr [list_foreach_others_48d950]
        mov edi, dword ptr [esp + 0x94]
        mov ebx, dword ptr [esp + 0x9c]
        add esp, 0x38
        jmp L_503177
    L_50310a:
        push 0x0
        push 0x0
        push 0x2
        push edi
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_503177
    L_50311b:
        cmp ebx, 0xc14
        jnz L_503177
        mov esi, dword ptr [esp + 0x6c]
        mov eax, dword ptr [esi + 0xc]
        sub eax, 0x0
        jz L_503158
        dec eax
        jnz L_503166
        mov eax, dword ptr [esp + 0x68]
        push 0x0
        mov edx, dword ptr [eax + 0x90]
        lea ecx, dword ptr [eax + 0x44]
        push ecx
        push 0x266
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_503166
    L_503158:
        mov ecx, dword ptr [esp + 0x68]
        push esi
        push ecx
        call dword ptr [stss_set_terran_mode_51a9b0]
        add esp, 0x8
    L_503166:
        mov edx, dword ptr [esi + 0x18]
        push edx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_503177:
        mov ecx, dword ptr [esp + 0x68]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x78]
        mov eax, esp
        mov dword ptr [eax], ebx
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x6c]
        push eax
        push edi
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebx
        add esp, 0x4c
        ret
    }
}
RE_HOOK(0x502e40, fn_502e40, "83 ec 4c 53 8b 5c 24 5c");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_50.cpp, table_entry_init_id47_502dc0).
// Ruft u. a. timer_delete, bt_log, entries_resolve_type8_pairs_51ca70, obj_inner_get_14_18_51cb40; Texte
// "C2M3TERRANS_killed!", "%s_%s"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl
// übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x503800
__declspec(naked) int __cdecl fn_503800() {
    __asm {
        sub esp, 0xb0
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0xc4]
        mov ebp, dword ptr [esp + 0xd4]
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0xcc]
        cmp eax, 0xc13
        ja L_5039b0
        cmp eax, 0xc13
        jz L_503935
        dec eax
        jz L_50386c
        dec eax
        jnz L_503fac
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_50385a
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi], 0x0
    L_50385a:
        push 0x58849c
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_503fac
    L_50386c:
        mov eax, dword ptr [esp + 0xd0]
        push 0xd
        mov dword ptr [esi + 0xc], eax
        mov ecx, dword ptr [ebp]
        push 0x588300
        push eax
        mov dword ptr [esi + 0x10], ecx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov ecx, dword ptr [edi + 0x14]
        lea edx, dword ptr [esp + 0xa0]
        lea eax, dword ptr [esp + 0x1c]
        push edx
        push eax
        push ecx
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov eax, dword ptr [esp + 0x28]
        xor ebx, ebx
        add esp, 0x18
        cmp eax, ebx
        mov dword ptr [esi + 0x14], eax
        jz L_5038ed
        lea edx, dword ptr [eax + 0x20]
        lea ecx, dword ptr [esi + 0x18]
        mov edi, dword ptr [edx]
        mov dword ptr [ecx], edi
        mov edi, dword ptr [edx + 0x4]
        mov dword ptr [ecx + 0x4], edi
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [eax + 0xc4]
        add ecx, 0x54
        lea edx, dword ptr [esi + 0x24]
        mov edi, dword ptr [ecx]
        mov dword ptr [edx], edi
        mov edi, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], edi
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        mov ecx, dword ptr [eax + 0x18]
        and ecx, 0xffbfffff
        mov dword ptr [eax + 0x18], ecx
    L_5038ed:
        mov edx, dword ptr [esp + 0xc4]
        push 0x1
        push ebx
        push 0x1
        push edx
        call dword ptr [timer_add_537610]
        add esp, 0x10
        mov dword ptr [esi], eax
        lea edi, dword ptr [esi + 0x30]
        mov ecx, 0x14
        xor eax, eax
        mov dword ptr [esi + 0x80], ebx
        rep stosd
        lea eax, dword ptr [esi + 0x84]
        mov ecx, 0x15
    L_503921:
        mov dword ptr [eax - 0x54], ebx
        mov dword ptr [eax], 0x1
        add eax, 0x4
        dec ecx
        jnz L_503921
        jmp L_503fac
    L_503935:
        call dword ptr [global_5b7ecc_get]
        mov eax, dword ptr [esi + 0x14]
        test eax, eax
        jz L_503963
        mov eax, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x27f
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x14]
        add esp, 0x10
        or dword ptr [eax + 0x18], 0x400000
    L_503963:
        mov eax, dword ptr [esi + 0x80]
        xor ebx, ebx
        test eax, eax
        jbe L_503995
        lea edi, dword ptr [esi + 0x30]
    L_503972:
        mov eax, dword ptr [edi]
        test eax, eax
        jz L_503987
        push eax
        call dword ptr [send_114_49ae00]
        add esp, 0x4
        mov dword ptr [edi], 0x0
    L_503987:
        mov eax, dword ptr [esi + 0x80]
        inc ebx
        add edi, 0x4
        cmp ebx, eax
        jc L_503972
    L_503995:
        mov ecx, dword ptr [esp + 0xc4]
        push 0x0
        push 0x0
        push 0x2
        push ecx
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_503fac
    L_5039b0:
        cmp eax, 0xc14
        jnz L_503fac
        mov eax, dword ptr [ebp + 0xc]
        mov ebx, dword ptr [esp + 0xd0]
        cmp eax, 0xc
        ja L_503f9b
        cmp eax, 0
        je L_503b78
        cmp eax, 1
        je L_503e64
        cmp eax, 2
        je L_503c05
        cmp eax, 3
        je L_503c4b
        cmp eax, 4
        je L_503cbb
        cmp eax, 5
        je L_503d68
        cmp eax, 6
        je L_503e12
        cmp eax, 7
        je L_503e32
        cmp eax, 8
        je L_503e50
        cmp eax, 9
        je L_5039d5
        cmp eax, 10
        je L_503ae9
        cmp eax, 11
        je L_503e7c
        cmp eax, 12
        je L_503f03
        int 3  // Sprungtabelle 0x503fec (13 Einträge), eax vorher geprüft
    L_5039d5:
        cmp dword ptr [esi + 0x80], 0x14
        jz L_503f9b
        call dword ptr [send_11b_49adc0]
        mov ecx, dword ptr [ebp + 0x18]
        mov ebx, eax
        lea edx, dword ptr [esp + 0x98]
        lea eax, dword ptr [esp + 0x20]
        push edx
        push eax
        push 0x56c64c
        push ecx
        call dword ptr [crt_sscanf_54d6d9]
        lea edx, dword ptr [esp + 0x30]
        push edx
        call dword ptr [unit_type_index_by_name_5036e0]
        mov edx, eax
        add esp, 0x14
        test edx, edx
        jl L_503f9b
        mov ecx, 0x10
        xor eax, eax
        lea edi, dword ptr [esp + 0x48]
        add ebx, 0xc
        rep stosd
        mov dword ptr [esp + 0x74], eax
        mov dword ptr [esp + 0x78], 0xbf800000
        mov dword ptr [esp + 0x7c], eax
        mov dword ptr [esp + 0x6c], eax
        mov eax, dword ptr [ebx - 0x4]
        lea ecx, dword ptr [esp + 0x48]
        push 0x0
        push ecx
        mov dword ptr [esp + 0x54], eax
        mov dword ptr [esp + 0x78], 0x1
        mov dword ptr [esp + 0x6c], 0x0
        mov dword ptr [esp + 0x68], 0x0
        mov dword ptr [esp + 0x64], 0x0
        mov dword ptr [esp + 0x70], ebx
        mov dword ptr [esp + 0x50], edx
        call dword ptr [dispatch_113_49ade0]
        mov edx, dword ptr [esi + 0x80]
        add esp, 0x8
        mov dword ptr [esi + edx*4 + 0x30], eax
        mov eax, dword ptr [esi + 0x80]
        mov ecx, dword ptr [esi + eax*4 + 0x30]
        test ecx, ecx
        jz L_503f9b
        mov edx, dword ptr [esi + 0xc]
        lea ecx, dword ptr [esp + 0x98]
        push ecx
        push edx
        call dword ptr [table_entry_by_name_51bb70]
        mov ecx, dword ptr [esi + 0x80]
        add esp, 0x8
        mov edx, dword ptr [esi + ecx*4 + 0x30]
        mov ecx, dword ptr [eax + 0x40]
        and ecx, 0xfffffffc
        mov dword ptr [eax + 0x90], edx
        or ecx, 0x4
        mov dword ptr [eax + 0x40], ecx
        mov eax, edx
        mov ecx, dword ptr [eax + 0x18]
        and ecx, 0xffbfffff
        mov dword ptr [eax + 0x18], ecx
        mov eax, dword ptr [esi + 0x80]
        inc eax
        mov dword ptr [esi + 0x80], eax
        jmp L_503f9b
    L_503ae9:
        mov eax, dword ptr [ebp + 0x18]
        lea edx, dword ptr [esp + 0x98]
        push edx
        push 0x56477c
        push eax
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_503b1d
        mov edx, dword ptr [esi + 0xc]
        lea ecx, dword ptr [esp + 0x98]
        push ecx
        push edx
        call dword ptr [table_entry_by_name_51bb70]
        add esp, 0x8
        mov ebx, eax
    L_503b1d:
        mov edx, dword ptr [esi + 0x80]
        xor edi, edi
        test edx, edx
        jbe L_503f9b
        lea ecx, dword ptr [esi + 0x30]
    L_503b30:
        mov eax, dword ptr [ecx]
        test eax, eax
        jz L_503b3e
        cmp dword ptr [ebx + 0x90], eax
        jz L_503b4b
    L_503b3e:
        inc edi
        add ecx, 0x4
        cmp edi, edx
        jc L_503b30
        jmp L_503f9b
    L_503b4b:
        mov edx, dword ptr [ebx + 0x40]
        mov dword ptr [ebx + 0x90], 0x0
        and edx, 0xfffffffb
        mov dword ptr [ebx + 0x40], edx
        mov eax, dword ptr [esi + edi*4 + 0x30]
        push eax
        call dword ptr [send_114_49ae00]
        add esp, 0x4
        mov dword ptr [esi + edi*4 + 0x30], 0x0
        jmp L_503f9b
    L_503b78:
        lea ecx, dword ptr [esp + 0x98]
        lea edx, dword ptr [esp + 0x48]
        push ecx
        mov ecx, dword ptr [ebp + 0x18]
        lea eax, dword ptr [esp + 0x24]
        push edx
        push eax
        push 0x588490
        push ecx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x14
        cmp eax, 0x3
        jnz L_503bb6
        mov eax, dword ptr [esi + 0xc]
        lea edx, dword ptr [esp + 0x98]
        push edx
        push eax
        call dword ptr [table_entry_by_name_51bb70]
        add esp, 0x8
        mov ebx, eax
    L_503bb6:
        lea ecx, dword ptr [esp + 0x20]
        push ecx
        call dword ptr [state_name_index_427880]
        lea edx, dword ptr [esp + 0x4c]
        mov esi, eax
        push edx
        call dword ptr [anim_name_index_427990]
        add esp, 0x8
        test esi, esi
        jl L_503bf3
        test eax, eax
        jl L_503bf3
        push eax
        mov eax, dword ptr [ebx + 0x90]
        push esi
        push 0x27e
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_503bf3:
        push 0x588474
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_503f9b
    L_503c05:
        mov eax, dword ptr [ebp + 0x18]
        lea edx, dword ptr [esp + 0x48]
        push edx
        push 0x56477c
        push eax
        call dword ptr [crt_sscanf_54d6d9]
        mov edx, dword ptr [esi + 0xc]
        lea ecx, dword ptr [esp + 0x54]
        push ecx
        push edx
        call dword ptr [table_entry_by_name_51bb70]
        mov esi, dword ptr [esi + 0x14]
        add esp, 0x14
        test esi, esi
        jz L_503f9b
        mov ecx, dword ptr [eax + 0x40]
        mov dword ptr [eax + 0x90], esi
        and ecx, 0xfffffffc
        or ecx, 0x4
        mov dword ptr [eax + 0x40], ecx
        jmp L_503f9b
    L_503c4b:
        lea edx, dword ptr [esp + 0x90]
        lea eax, dword ptr [esp + 0x8c]
        push edx
        lea ecx, dword ptr [esp + 0x8c]
        push eax
        lea edx, dword ptr [esp + 0x24]
        push ecx
        lea eax, dword ptr [esp + 0x24]
        push edx
        mov edx, dword ptr [ebp + 0x18]
        lea ecx, dword ptr [esp + 0x24]
        push eax
        push ecx
        push 0x588460
        push edx
        call dword ptr [crt_sscanf_54d6d9]
        mov esi, dword ptr [esi + 0x14]
        add esp, 0x20
        test esi, esi
        jz L_503f9b
        cmp eax, 0x3
        jnz L_503c97
        push 0x0
        jmp L_503ca8
    L_503c97:
        cmp eax, 0x6
        jnz L_503f9b
        lea edx, dword ptr [esp + 0x88]
        push edx
    L_503ca8:
        mov ecx, dword ptr [esi + 0xc8]
        lea eax, dword ptr [esp + 0x18]
        push eax
        push 0x13
        push ecx
        jmp L_503f93
    L_503cbb:
        mov ecx, dword ptr [ebp + 0x18]
        lea edx, dword ptr [esp + 0x48]
        lea eax, dword ptr [esp + 0x20]
        push edx
        push eax
        push 0x56c64c
        push ecx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x10
        cmp eax, 0x2
        jnz L_503f9b
        mov eax, dword ptr [esi + 0xc]
        lea edx, dword ptr [esp + 0x48]
        push edx
        push eax
        call dword ptr [table_entry_by_name_51bb70]
        mov ebx, eax
        mov ecx, dword ptr [ebx + 0x90]
        push ecx
        push esi
        call dword ptr [table30_index_of_503740]
        mov edi, eax
        add esp, 0x10
        cmp edi, -0x2
        jz L_503f9b
        inc edi
        lea edx, dword ptr [esp + 0x20]
        push 0x5643d0
        push edx
        mov dword ptr [esi + edi*4 + 0x84], 0x1
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_503d46
        lea eax, dword ptr [esp + 0x20]
        push 0x58845c
        push eax
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_503f9b
    L_503d46:
        mov dword ptr [esi + edi*4 + 0x84], 0x0
        mov ecx, dword ptr [ebx + 0x90]
        push 0x0
        push 0x0
        mov edx, dword ptr [ecx + 0xc8]
        push 0x17
        jmp L_503f92
    L_503d68:
        mov edx, dword ptr [ebp + 0x18]
        lea eax, dword ptr [esp + 0x48]
        lea ecx, dword ptr [esp + 0x20]
        push eax
        push ecx
        push 0x56c64c
        push edx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x10
        cmp eax, 0x2
        jnz L_503f9b
        mov ecx, dword ptr [esi + 0xc]
        lea eax, dword ptr [esp + 0x48]
        push eax
        push ecx
        call dword ptr [table_entry_by_name_51bb70]
        lea edx, dword ptr [esp + 0x28]
        push 0x5643d8
        push edx
        mov esi, eax
        call dword ptr [strcmpi_crt]
        add esp, 0x10
        test eax, eax
        jz L_503ded
        lea eax, dword ptr [esp + 0x20]
        push 0x588458
        push eax
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_503ded
        mov eax, dword ptr [esi + 0x90]
        mov ecx, dword ptr [eax + 0x18]
        and ecx, 0xfeffffff
        mov dword ptr [eax + 0x18], ecx
        mov esi, dword ptr [esi + 0x8c]
        mov eax, dword ptr [esi + 0xc]
        and al, 0xbf
        mov dword ptr [esi + 0xc], eax
        jmp L_503f9b
    L_503ded:
        mov eax, dword ptr [esi + 0x90]
        mov ecx, dword ptr [eax + 0x18]
        or ecx, 0x1000000
        mov dword ptr [eax + 0x18], ecx
        mov esi, dword ptr [esi + 0x8c]
        mov eax, dword ptr [esi + 0xc]
        or al, 0x40
        mov dword ptr [esi + 0xc], eax
        jmp L_503f9b
    L_503e12:
        mov eax, dword ptr [esi + 0x14]
        test eax, eax
        jz L_503f9b
        mov edx, dword ptr [eax + 0xc8]
        lea ecx, dword ptr [esi + 0x24]
        add esi, 0x18
        push ecx
        push esi
        push 0x13
        jmp L_503f92
    L_503e32:
        mov esi, dword ptr [esi + 0x14]
        test esi, esi
        jz L_503f9b
        push 0x0
        push esi
        push 0x11f
        call dword ptr [global_5b7ec4_get]
        push eax
        jmp L_503f93
    L_503e50:
        push 0x0
        push 0x0
        push 0x11e
        call dword ptr [global_5b7ec4_get]
        push eax
        jmp L_503f93
    L_503e64:
        mov eax, dword ptr [esi + 0x14]
        push 0x0
        push 0x0
        push 0x27f
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        jmp L_503f93
    L_503e7c:
        mov ecx, dword ptr [ebp + 0x18]
        lea edx, dword ptr [esp + 0x48]
        lea eax, dword ptr [esp + 0x20]
        push edx
        push eax
        push 0x56c64c
        push ecx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x10
        cmp eax, 0x2
        jnz L_503f9b
        mov eax, dword ptr [esi + 0xc]
        lea edx, dword ptr [esp + 0x48]
        push edx
        push eax
        call dword ptr [table_entry_by_name_51bb70]
        lea ecx, dword ptr [esp + 0x28]
        push 0x5643d8
        push ecx
        mov esi, eax
        call dword ptr [strcmpi_crt]
        add esp, 0x10
        test eax, eax
        jz L_503efa
        lea edx, dword ptr [esp + 0x20]
        push 0x588458
        push edx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_503efa
        mov eax, dword ptr [esi + 0x90]
        push 0x0
        push 0x200000
        push 0x41d
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        jmp L_503f93
    L_503efa:
        push 0x1
        push 0x200000
        jmp L_503f66
    L_503f03:
        mov eax, dword ptr [ebp + 0x18]
        lea ecx, dword ptr [esp + 0x48]
        lea edx, dword ptr [esp + 0x20]
        push ecx
        push edx
        push 0x56c64c
        push eax
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x10
        cmp eax, 0x2
        jnz L_503f9b
        mov edx, dword ptr [esi + 0xc]
        lea ecx, dword ptr [esp + 0x48]
        push ecx
        push edx
        call dword ptr [table_entry_by_name_51bb70]
        mov esi, eax
        lea eax, dword ptr [esp + 0x28]
        push 0x5643d8
        push eax
        call dword ptr [strcmpi_crt]
        add esp, 0x10
        test eax, eax
        jz L_503f7a
        lea ecx, dword ptr [esp + 0x20]
        push 0x588458
        push ecx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_503f7a
        push 0x0
        push 0x400000
    L_503f66:
        mov edx, dword ptr [esi + 0x90]
        push 0x41d
        mov eax, dword ptr [edx + 0xcc]
        push eax
        jmp L_503f93
    L_503f7a:
        mov ecx, dword ptr [esi + 0x90]
        push 0x1
        push 0x400000
        push 0x41d
        mov edx, dword ptr [ecx + 0xcc]
    L_503f92:
        push edx
    L_503f93:
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_503f9b:
        mov eax, dword ptr [ebp + 0x18]
        push eax
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_503fac:
        mov edx, dword ptr [esp + 0xcc]
        mov eax, dword ptr [esp + 0xd0]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0xd0]
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], ebp
        mov ecx, dword ptr [esp + 0xd4]
        push ecx
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb0
        ret
    }
}
RE_HOOK(0x503800, fn_503800, "81 ec b0 00 00 00");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_50.cpp, table_entry_init_id51_5046f0).
// Ruft u. a. spw_object_free_53f970, bt_log, sub_402450, file_load_dispatch_wrapper_545d20; Texte
// "Schmidt_task_killed!", "Export/Pows/Col_schimdt.pow". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und
// Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x5065e0
__declspec(naked) int __cdecl fn_5065e0() {
    __asm {
        sub esp, 0x38
        push ebx
        mov ebx, dword ptr [esp + 0x40]
        push ebp
        mov ebp, dword ptr [esp + 0x4c]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        cmp ebp, 0x216
        push edi
        mov esi, dword ptr [eax + 0x8]
        ja L_50683d
        jz L_506824
        cmp ebp, 0x118
        ja L_5067c6
        jz L_5067bc
        mov eax, ebp
        dec eax
        jz L_506647
        dec eax
        jnz L_5069bd
        mov esi, dword ptr [esi + 0x4]
        test esi, esi
        jz L_506635
        push esi
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
    L_506635:
        push 0x588a64
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_5069bd
    L_506647:
        mov ecx, dword ptr [esp + 0x58]
        lea edx, dword ptr [esp + 0x10]
        push 0x3f800000
        push edx
        mov dword ptr [esi], ecx
        call dword ptr [sub_402450]
        push eax
        push 0x588a48
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x38]
        add esp, 0x10
        rep stosd
        mov eax, dword ptr [esp + 0x5c]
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
        mov edx, dword ptr [esp + 0x18]
        mov eax, dword ptr [eax + 0x8]
        push 0x0
        push 0x0
        push edx
        mov dword ptr [esp + 0x44], eax
        mov dword ptr [esp + 0x58], 0x3f800000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        test eax, eax
        jz L_5066fb
        mov dword ptr [eax + 0x8], edi
        push eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_push_back]
        add esp, 0x8
    L_5066fb:
        push 0x0
        push 0x0
        push 0x216
        push ebx
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x4], eax
        test eax, eax
        jz L_50671b
        or dword ptr [eax + 0xc], 0x8000000
    L_50671b:
        mov ecx, dword ptr [esi + 0x4]
        push ecx
        push 0x588a28
        call dword ptr [bt_log]
        lea ebp, dword ptr [esi + 0x8]
        add esp, 0x8
        mov edi, 0x5889b0
        mov ebx, ebp
    L_506736:
        mov edx, dword ptr [edi]
        mov eax, dword ptr [esi + 0x4]
        push edx
        push eax
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [ebx], eax
        add edi, 0x4
        add esp, 0x8
        add ebx, 0x4
        cmp edi, 0x5889bc
        jc L_506736
        mov ecx, dword ptr [ebp]
        mov edx, dword ptr [esi + 0x4]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x1c
        mov dword ptr [esp + 0x10], esi
        xor edi, edi
        mov ebx, ebp
    L_50677d:
        mov ecx, dword ptr [ebx]
        mov edx, dword ptr [esi + 0x4]
        lea eax, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x14], edi
        push eax
        push 0x506590
        push ecx
        push 0x0
        push edx
        call dword ptr [event_insert_type_field_5421a0]
        add esp, 0x14
        inc edi
        add ebx, 0x4
        cmp edi, 0x3
        jc L_50677d
        mov ebp, dword ptr [esp + 0x54]
        mov dword ptr [esi + 0x14], 0x3f800000
        mov dword ptr [esi + 0x18], 0x0
        jmp L_5069bd
    L_5067bc:
        mov eax, dword ptr [esi]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x38
        ret
    L_5067c6:
        mov eax, ebp
        sub eax, 0x214
        jz L_5067f6
        dec eax
        jnz L_5069bd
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
        jmp L_5069bd
    L_5067f6:
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ecx + 0xc8]
        test eax, eax
        jz L_506811
        push 0x0
        push 0x0
        push 0x1b
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_506811:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0xc4]
        add eax, 0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x38
        ret
    L_506824:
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
        add esp, 0x38
        ret
    L_50683d:
        cmp ebp, 0x266
        ja L_50688e
        jz L_50686f
        mov eax, ebp
        sub eax, 0x24f
        jz L_506862
        dec eax
        jnz L_5069bd
        lea eax, dword ptr [esi + 0x14]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x38
        ret
    L_506862:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x38
        ret
    L_50686f:
        mov edx, dword ptr [esi]
        mov ecx, dword ptr [esp + 0x58]
        push 0x0
        push ecx
        mov eax, dword ptr [edx + 0xc8]
        push 0x15
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_5069bd
    L_50688e:
        cmp ebp, 0xc15
        jz L_50695d
        cmp ebp, 0x1c13
        jnz L_5069bd
        xor ebx, ebx
        mov edi, 0x5889c0
    L_5068ad:
        mov ecx, dword ptr [edi]
        mov edx, dword ptr [esp + 0x58]
        push ecx
        push edx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_5068cd
        add edi, 0x8
        inc ebx
        cmp edi, 0x5889d8
        jl L_5068ad
    L_5068cd:
        cmp ebx, 0x3
        jz L_5069bd
        mov ebx, dword ptr [ebx*8 + 0x5889c4]
        sub ebx, 0x0
        jz L_50691a
        dec ebx
        jz L_5068f1
        dec ebx
        jnz L_506949
        mov dword ptr [esi + 0x18], 0x1
        jmp L_506949
    L_5068f1:
        mov eax, dword ptr [esi + 0xc]
        mov ecx, dword ptr [esi + 0x4]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0xc]
        mov eax, dword ptr [esi + 0x4]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        jmp L_506941
    L_50691a:
        mov ecx, dword ptr [esi + 0x8]
        mov edx, dword ptr [esi + 0x4]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x8]
        mov ecx, dword ptr [esi + 0x4]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
    L_506941:
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_506949:
        mov edx, dword ptr [esp + 0x58]
        push edx
        push 0x588a14
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_5069bd
    L_50695d:
        mov edi, dword ptr [esp + 0x58]
        lea eax, dword ptr [esp + 0x1c]
        lea ecx, dword ptr [esp + 0x10]
        push eax
        lea edx, dword ptr [edi + 0x50]
        push ecx
        push edx
        mov dword ptr [esp + 0x1c], 0x0
        mov dword ptr [esp + 0x20], 0xbf800000
        mov dword ptr [esp + 0x24], 0x0
        call dword ptr [quat_rotate_vec3_53d050]
        mov ecx, dword ptr [esi]
        lea eax, dword ptr [esp + 0x28]
        add edi, 0x44
        push eax
        mov edx, dword ptr [ecx + 0xc8]
        push edi
        push 0x14
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [edi]
        add esp, 0x1c
        add eax, 0x20
        mov dword ptr [eax], ecx
        mov edx, dword ptr [edi + 0x4]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [edi + 0x8]
        mov dword ptr [eax + 0x8], ecx
    L_5069bd:
        mov eax, dword ptr [esp + 0x58]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x68]
        mov edx, esp
        mov dword ptr [edx], ebp
        mov dword ptr [edx + 0x4], eax
        mov eax, dword ptr [esp + 0x58]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x5c]
        push edx
        push eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x38
        ret
    }
}
RE_HOOK(0x5065e0, fn_5065e0, "83 ec 38 53 8b 5c 24 40");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_50.cpp, table_entry_init_ide6_506500).
// Ruft u. a. spw_object_free_53f970, bt_log, sub_402450, file_load_dispatch_wrapper_545d20; Texte
// "Volunteer_task_killed!", "Export/Pows/CondemnedTrooper"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem
// Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x506ad0
__declspec(naked) int __cdecl fn_506ad0() {
    __asm {
        sub esp, 0x38
        push ebx
        mov ebx, dword ptr [esp + 0x40]
        push ebp
        mov ebp, dword ptr [esp + 0x4c]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        cmp ebp, 0x216
        push edi
        mov esi, dword ptr [eax + 0x8]
        ja L_506d20
        jz L_506d07
        cmp ebp, 0x118
        ja L_506ca9
        jz L_506c9f
        mov eax, ebp
        dec eax
        jz L_506b37
        dec eax
        jnz L_506ee9
        mov esi, dword ptr [esi + 0x4]
        test esi, esi
        jz L_506b25
        push esi
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
    L_506b25:
        push 0x588b5c
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_506ee9
    L_506b37:
        mov ecx, dword ptr [esp + 0x58]
        lea edx, dword ptr [esp + 0x10]
        push 0x3f800000
        push edx
        mov dword ptr [esi], ecx
        call dword ptr [sub_402450]
        push eax
        push 0x588b38
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x38]
        add esp, 0x10
        rep stosd
        mov eax, dword ptr [esp + 0x5c]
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
        mov edx, dword ptr [esp + 0x18]
        mov eax, dword ptr [eax + 0x8]
        push 0x0
        push 0x0
        push edx
        mov dword ptr [esp + 0x44], eax
        mov dword ptr [esp + 0x58], 0x3f800000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        test eax, eax
        jz L_506beb
        mov dword ptr [eax + 0x8], edi
        push eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_push_back]
        add esp, 0x8
    L_506beb:
        push 0x0
        push 0x0
        push 0x216
        push ebx
        call dword ptr [input_dispatch]
        push eax
        push 0x588b14
        mov dword ptr [esi + 0x4], eax
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x4]
        add esp, 0x18
        test eax, eax
        jz L_506c19
        or dword ptr [eax + 0xc], 0x8000000
    L_506c19:
        lea ebp, dword ptr [esi + 0x8]
        mov edi, 0x588a80
        mov ebx, ebp
    L_506c23:
        mov ecx, dword ptr [edi]
        mov edx, dword ptr [esi + 0x4]
        push ecx
        push edx
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [ebx], eax
        add edi, 0x4
        add esp, 0x8
        add ebx, 0x4
        cmp edi, 0x588a90
        jc L_506c23
        mov eax, dword ptr [esi + 0x10]
        mov ecx, dword ptr [esi + 0x4]
        push 0x0
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x1c
        mov dword ptr [esp + 0x10], esi
        xor edi, edi
        mov ebx, ebp
    L_506c67:
        mov eax, dword ptr [ebx]
        mov ecx, dword ptr [esi + 0x4]
        lea edx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x14], edi
        push edx
        push 0x506a80
        push eax
        push 0x0
        push ecx
        call dword ptr [event_insert_type_field_5421a0]
        add esp, 0x14
        inc edi
        add ebx, 0x4
        cmp edi, 0x4
        jc L_506c67
        mov ebp, dword ptr [esp + 0x54]
        mov dword ptr [esi + 0x18], 0x3f800000
        jmp L_506ee9
    L_506c9f:
        mov eax, dword ptr [esi]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x38
        ret
    L_506ca9:
        mov eax, ebp
        sub eax, 0x214
        jz L_506cd9
        dec eax
        jnz L_506ee9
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
        jmp L_506ee9
    L_506cd9:
        mov eax, dword ptr [esi]
        mov eax, dword ptr [eax + 0xc8]
        test eax, eax
        jz L_506cf4
        push 0x0
        push 0x0
        push 0x1b
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_506cf4:
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ecx + 0xc4]
        add eax, 0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x38
        ret
    L_506d07:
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
        add esp, 0x38
        ret
    L_506d20:
        cmp ebp, 0x266
        ja L_506d71
        jz L_506d52
        mov eax, ebp
        sub eax, 0x24f
        jz L_506d45
        dec eax
        jnz L_506ee9
        lea eax, dword ptr [esi + 0x18]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x38
        ret
    L_506d45:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x38
        ret
    L_506d52:
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esp + 0x58]
        push 0x0
        push eax
        mov edx, dword ptr [ecx + 0xc8]
        push 0x15
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_506ee9
    L_506d71:
        cmp ebp, 0xc15
        jz L_506e89
        cmp ebp, 0x1c13
        jnz L_506ee9
        xor ebx, ebx
        mov edi, 0x588a90
    L_506d90:
        mov eax, dword ptr [edi]
        mov ecx, dword ptr [esp + 0x58]
        push eax
        push ecx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_506db0
        add edi, 0x8
        inc ebx
        cmp edi, 0x588ab0
        jl L_506d90
    L_506db0:
        cmp ebx, 0x4
        jz L_506ee9
        mov ebx, dword ptr [ebx*8 + 0x588a94]
        cmp ebx, 0x3
        ja L_506e75
        cmp ebx, 0
        je L_506dd0
        cmp ebx, 1
        je L_506df4
        cmp ebx, 2
        je L_506e1d
        cmp ebx, 3
        je L_506e46
        int 3  // Sprungtabelle 0x506f18 (4 Einträge), ebx vorher geprüft
    L_506dd0:
        mov edx, dword ptr [esi + 0x8]
        mov eax, dword ptr [esi + 0x4]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x8]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        jmp L_506e68
    L_506df4:
        mov eax, dword ptr [esi + 0xc]
        mov ecx, dword ptr [esi + 0x4]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0xc]
        mov eax, dword ptr [esi + 0x4]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        jmp L_506e6d
    L_506e1d:
        mov ecx, dword ptr [esi + 0x10]
        mov edx, dword ptr [esi + 0x4]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x10]
        mov ecx, dword ptr [esi + 0x4]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        jmp L_506e6d
    L_506e46:
        mov edx, dword ptr [esi + 0x14]
        mov eax, dword ptr [esi + 0x4]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x14]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
    L_506e68:
        mov edx, dword ptr [esi + 0x4]
        push ecx
        push edx
    L_506e6d:
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_506e75:
        mov eax, dword ptr [esp + 0x58]
        push eax
        push 0x588afc
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_506ee9
    L_506e89:
        mov edi, dword ptr [esp + 0x58]
        lea ecx, dword ptr [esp + 0x1c]
        lea edx, dword ptr [esp + 0x10]
        push ecx
        lea eax, dword ptr [edi + 0x50]
        push edx
        push eax
        mov dword ptr [esp + 0x1c], 0x0
        mov dword ptr [esp + 0x20], 0xbf800000
        mov dword ptr [esp + 0x24], 0x0
        call dword ptr [quat_rotate_vec3_53d050]
        mov edx, dword ptr [esi]
        lea ecx, dword ptr [esp + 0x28]
        add edi, 0x44
        push ecx
        mov eax, dword ptr [edx + 0xc8]
        push edi
        push 0x14
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [edi]
        add esp, 0x1c
        add ecx, 0x20
        mov dword ptr [ecx], edx
        mov eax, dword ptr [edi + 0x4]
        mov dword ptr [ecx + 0x4], eax
        mov edx, dword ptr [edi + 0x8]
        mov dword ptr [ecx + 0x8], edx
    L_506ee9:
        mov ecx, dword ptr [esp + 0x58]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x68]
        mov eax, esp
        mov dword ptr [eax], ebp
        mov dword ptr [eax + 0x4], ecx
        mov ecx, dword ptr [esp + 0x58]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x5c]
        push eax
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x38
        ret
    }
}
RE_HOOK(0x506ad0, fn_506ad0, "83 ec 38 53 8b 5c 24 40");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_50.cpp, table_entry_init_id50_506040).
// Ruft u. a. bt_log, entries_resolve_type8_pairs_51ca70, obj_inner_get_14_18_51cb40, global_5b7ec4_get; Texte
// "C2M5INIT_killed!", "BridgePoint". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen
// die Exe verglichen).
// FUNCTION: STTA 0x506fb0
__declspec(naked) int __cdecl fn_506fb0() {
    __asm {
        sub esp, 0x80
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x98]
        push esi
        mov esi, dword ptr [esp + 0x90]
        push edi
        mov edi, dword ptr [esp + 0x9c]
        mov eax, dword ptr [esi + 0x2c]
        cmp edi, 0xc13
        mov ebx, dword ptr [eax + 0x8]
        ja L_507212
        cmp edi, 0xc13
        jz L_5071fe
        mov eax, edi
        dec eax
        jz L_50700b
        dec eax
        jnz L_5072a6
        push 0x588bb0
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_5072a6
    L_50700b:
        mov ecx, dword ptr [esp + 0xa4]
        mov dword ptr [ebx + 0x8], ebp
        push 0x1
        push 0x588b78
        mov edx, dword ptr [ecx]
        push ebp
        mov dword ptr [ebx + 0xc], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov edx, dword ptr [esi + 0x14]
        lea eax, dword ptr [esp + 0x1c]
        lea ecx, dword ptr [esp + 0x20]
        push eax
        push ecx
        push edx
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov eax, dword ptr [esp + 0x28]
        add esp, 0x18
        mov dword ptr [ebx + 0x10], eax
        push 0x0
        push 0x0
        push 0x11b
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [ebx + 0x8]
        push 0x588ba4
        push ecx
        call dword ptr [table_entry_by_name_51bb70]
        mov edx, dword ptr [esp + 0x30]
        add esp, 0x18
        lea esi, dword ptr [eax + 0x44]
        lea eax, dword ptr [esp + 0x30]
        mov ecx, 0x8
        lea edi, dword ptr [esp + 0x30]
        push edx
        push eax
        rep movsd
        push 0x0
        call dword ptr [global_5bb1a0_get]
        push eax
        push 0x54
        call dword ptr [table_instance_new_5379f0]
        push 0x0
        mov dword ptr [ebx + 0x14], eax
        push eax
        mov eax, dword ptr [ebx + 0x10]
        push 0x93a
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [ebx + 0x14]
        push 0x0
        push 0x0
        push 0xc1a
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebx + 0x8]
        mov esi, dword ptr [esp + 0x48]
        push 0x588b98
        push edx
        call dword ptr [table_entry_by_name_51bb70]
        push esi
        mov edi, eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x40
        mov dword ptr [ebx + 0x1c], eax
        test eax, eax
        jz L_5070f1
        mov eax, dword ptr [eax + 0xcc]
        push 0x0
        push edi
        push 0xc15
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_5070f1:
        push 0x0
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [ebx + 0x8]
        push 0x588b8c
        push ecx
        mov esi, eax
        call dword ptr [table_entry_by_name_51bb70]
        mov edi, eax
        mov dword ptr [esp + 0x70], 0x0
        mov dword ptr [esp + 0x74], 0x0
        mov dword ptr [esp + 0x78], 0x0
        mov dword ptr [esp + 0x7c], 0x0
        mov dword ptr [esp + 0x80], 0x0
        mov dword ptr [esp + 0x84], 0x0
        mov dword ptr [esp + 0x94], 0x0
        mov dword ptr [esp + 0x98], 0x3f800000
        mov dword ptr [esp + 0x9c], 0x0
        mov dword ptr [esp + 0x8c], 0x0
        mov edx, dword ptr [esi + 0x8]
        mov eax, 0x1
        add esi, 0xc
        mov dword ptr [esp + 0x90], eax
        mov dword ptr [esp + 0xa0], eax
        lea eax, dword ptr [esp + 0x68]
        push 0x0
        push eax
        mov dword ptr [esp + 0x74], edx
        mov dword ptr [esp + 0x90], esi
        mov dword ptr [esp + 0x70], 0x15
        call dword ptr [dispatch_113_49ade0]
        mov dword ptr [ebx + 0x18], eax
        mov ecx, dword ptr [eax + 0xcc]
        push 0x0
        push edi
        push 0xc15
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebx + 0x18]
        push 0x0
        mov dword ptr [edi + 0x90], edx
        mov eax, dword ptr [ebx + 0x18]
        mov ecx, dword ptr [ebx + 0x10]
        push eax
        push 0x93b
        push ecx
        call dword ptr [input_dispatch]
        mov esi, dword ptr [esp + 0xd4]
        mov edi, dword ptr [esp + 0xdc]
        add esp, 0x40
        jmp L_5072a6
    L_5071fe:
        push 0x0
        push 0x0
        push 0x2
        push esi
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_5072a6
    L_507212:
        cmp edi, 0xc14
        jnz L_5072a6
        mov eax, dword ptr [esp + 0xa4]
        mov ecx, dword ptr [eax + 0xc]
        test ecx, ecx
        jnz L_50728e
        lea edx, dword ptr [esp + 0x30]
        lea ecx, dword ptr [esp + 0x1c]
        push edx
        mov edx, dword ptr [eax + 0x18]
        push ecx
        push 0x56c64c
        push edx
        call dword ptr [crt_sscanf_54d6d9]
        lea eax, dword ptr [esp + 0x2c]
        push eax
        call dword ptr [state_name_index_434410]
        lea ecx, dword ptr [esp + 0x44]
        mov ebx, eax
        push ecx
        call dword ptr [state_name_index_434410]
        add esp, 0x18
        test ebx, ebx
        jl L_507281
        test eax, eax
        jl L_507281
        mov edx, dword ptr [ebp + 0x90]
        push eax
        push ebx
        push 0x319
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_507281:
        push 0x5877d0
        call dword ptr [bt_log]
        add esp, 0x4
    L_50728e:
        mov ecx, dword ptr [esp + 0xa4]
        mov edx, dword ptr [ecx + 0x18]
        push edx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_5072a6:
        mov edx, dword ptr [esp + 0x98]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0xb0]
        mov eax, esp
        push edx
        push esi
        mov dword ptr [eax], edi
        mov dword ptr [eax + 0x4], ebp
        mov dword ptr [eax + 0x8], ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x80
        ret
    }
}
RE_HOOK(0x506fb0, fn_506fb0, "81 ec 80 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0x4e (eingetragen in text_50b.cpp, table_entry_register_4e_509110), nur als
// Direktwert erreichbar. Ruft u. a. bt_log, entries_resolve_type8_pairs_51ca70, obj_inner_get_14_18_51cb40,
// table_entry_by_name_51bb70; Texte "C2M1INIT_killed!", "Bridge1". naked asm 1:1 aus dem Maschinencode (mit cl
// übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x509190
__declspec(naked) int __cdecl entry_4e_message_509190(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x6c
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x7c]
        push edi
        mov edi, dword ptr [esp + 0x88]
        mov eax, dword ptr [esi + 0x2c]
        cmp edi, 0xc13
        mov ebx, dword ptr [eax + 0x8]
        ja L_509651
        jz L_509640
        mov eax, edi
        dec eax
        jz L_5091d8
        dec eax
        jnz L_5096b6
        push 0x5890d8
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_5096b6
    L_5091d8:
        mov eax, dword ptr [esp + 0x8c]
        mov ecx, dword ptr [esp + 0x90]
        mov dword ptr [ebx + 0x8], eax
        push 0x2
        mov edx, dword ptr [ecx]
        push 0x589080
        push eax
        mov dword ptr [ebx + 0xc], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov edx, dword ptr [esi + 0x14]
        lea eax, dword ptr [esp + 0x20]
        lea ecx, dword ptr [esp + 0x24]
        push eax
        push ecx
        push edx
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov ecx, dword ptr [ebx + 0x8]
        mov eax, dword ptr [esp + 0x2c]
        push 0x5890d0
        push ecx
        mov dword ptr [ebx + 0x10], eax
        call dword ptr [table_entry_by_name_51bb70]
        xor ebp, ebp
        lea edx, dword ptr [esp + 0x3c]
        lea esi, dword ptr [eax + 0x44]
        mov eax, dword ptr [ebx + 0x10]
        push ebp
        mov ecx, 0x8
        lea edi, dword ptr [esp + 0x40]
        push edx
        push 0x940
        push eax
        rep movsd
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [ebx + 0x8]
        push 0x5890c8
        push ecx
        call dword ptr [table_entry_by_name_51bb70]
        lea edx, dword ptr [esp + 0x54]
        lea esi, dword ptr [eax + 0x44]
        mov eax, dword ptr [ebx + 0x10]
        push ebp
        mov ecx, 0x8
        lea edi, dword ptr [esp + 0x58]
        push edx
        push 0x941
        rep movsd
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x48
        call dword ptr [send_11b_49adc0]
        mov esi, eax
        mov ecx, 0x10
        xor eax, eax
        lea edi, dword ptr [esp + 0x3c]
        rep stosd
        mov ecx, dword ptr [ebx + 0x8]
        push 0x5890c0
        push ecx
        call dword ptr [table_entry_by_name_51bb70]
        mov edi, eax
        mov dword ptr [esp + 0x70], ebp
        mov dword ptr [esp + 0x74], 0x3f800000
        mov dword ptr [esp + 0x78], ebp
        mov dword ptr [esp + 0x68], ebp
        mov edx, dword ptr [esi + 0x8]
        lea eax, dword ptr [esp + 0x44]
        add esi, 0xc
        push ebp
        push eax
        mov dword ptr [esp + 0x50], edx
        mov dword ptr [esp + 0x74], 0x1
        mov dword ptr [esp + 0x6c], esi
        mov dword ptr [esp + 0x4c], 0x24
        mov dword ptr [esp + 0x84], 0x3
        mov dword ptr [esp + 0x88], ebp
        call dword ptr [dispatch_113_49ade0]
        push ebp
        push edi
        mov dword ptr [ebx + 0x14], eax
        push 0xc15
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebx + 0x14]
        push ebp
        push ebp
        push 0x23f
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [ebx + 0x14]
        mov edx, dword ptr [ebx + 0x10]
        push ebp
        push ecx
        push 0x93c
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [ebx + 0x14]
        add esp, 0x40
        mov ecx, dword ptr [eax + 0xcc]
        push ebp
        push ebp
        push 0x242
        push ecx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [ebx + 0x14]
        push 0x56dd80
        mov ecx, dword ptr [eax + 0x18]
        and ecx, 0xffbfffff
        mov dword ptr [eax + 0x18], ecx
        mov edx, dword ptr ds:[0x5d20fc]
        push edx
        call dword ptr [foreach_result_488110]
        push ebx
        push 0x5031b0
        push eax
        mov eax, dword ptr ds:[0x5d20fc]
        push eax
        call dword ptr [list_foreach_others_48d950]
        mov ecx, dword ptr [ebx + 0x14]
        push ebp
        push ebp
        push 0x23c
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x38
        push ebp
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov esi, eax
        mov eax, dword ptr [ebx + 0x8]
        push 0x5890b4
        push eax
        call dword ptr [table_entry_by_name_51bb70]
        mov dword ptr [esp + 0x80], ebp
        mov dword ptr [esp + 0x84], 0x3f800000
        mov dword ptr [esp + 0x88], ebp
        mov dword ptr [esp + 0x78], ebp
        mov ecx, dword ptr [esi + 0x8]
        lea edx, dword ptr [esp + 0x54]
        lea edi, dword ptr [esi + 0xc]
        push ebp
        push edx
        mov dword ptr [esp + 0x30], eax
        mov dword ptr [esp + 0x60], ecx
        mov dword ptr [esp + 0x84], 0x1
        mov dword ptr [esp + 0x7c], edi
        mov dword ptr [esp + 0x5c], 0x2d
        mov dword ptr [esp + 0x94], 0x4
        mov dword ptr [esp + 0x98], ebp
        call dword ptr [dispatch_113_49ade0]
        mov ecx, dword ptr [esp + 0x30]
        push ebp
        mov dword ptr [ebx + 0x18], eax
        mov edx, dword ptr [eax + 0xcc]
        push ecx
        push 0xc15
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [ebx + 0x18]
        mov ecx, dword ptr [ebx + 0x10]
        push 0x1
        push eax
        push 0x93c
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebx + 0x18]
        add esp, 0x40
        mov eax, dword ptr [edx + 0xcc]
        push ebp
        push ebp
        push 0x242
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [ebx + 0x18]
        push ebp
        push ebp
        push 0x23c
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [ebx + 0x8]
        push 0x5890a8
        push eax
        call dword ptr [table_entry_by_name_51bb70]
        mov dword ptr [esp + 0x90], ebp
        mov dword ptr [esp + 0x94], 0x3f800000
        mov dword ptr [esp + 0x98], ebp
        mov dword ptr [esp + 0x88], ebp
        mov ecx, dword ptr [esi + 0x8]
        lea edx, dword ptr [esp + 0x64]
        push ebp
        push edx
        mov dword ptr [esp + 0x40], eax
        mov dword ptr [esp + 0x70], ecx
        mov dword ptr [esp + 0x94], 0x1
        mov dword ptr [esp + 0x8c], edi
        mov dword ptr [esp + 0x6c], 0x2d
        mov dword ptr [esp + 0xa4], 0x4
        mov dword ptr [esp + 0xa8], ebp
        call dword ptr [dispatch_113_49ade0]
        mov ecx, dword ptr [esp + 0x40]
        mov dword ptr [ebx + 0x1c], eax
        mov edx, dword ptr [eax + 0xcc]
        push ebp
        push ecx
        push 0xc15
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [ebx + 0x1c]
        add esp, 0x40
        fld dword ptr [eax + 0x28]
        fadd dword ptr ds:[0x55c308]
        push 0x2
        fstp dword ptr [eax + 0x28]
        mov eax, dword ptr [ebx + 0x1c]
        mov ecx, dword ptr [ebx + 0x10]
        push eax
        push 0x93c
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebx + 0x1c]
        push ebp
        push ebp
        push 0x242
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [ebx + 0x1c]
        push ebp
        push ebp
        push 0x23c
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [ebx + 0x8]
        push 0x58909c
        push eax
        call dword ptr [table_entry_by_name_51bb70]
        mov dword ptr [esp + 0xa0], ebp
        mov dword ptr [esp + 0xa4], 0x3f800000
        mov dword ptr [esp + 0xa8], ebp
        mov dword ptr [esp + 0x98], ebp
        mov ecx, dword ptr [esi + 0x8]
        lea edx, dword ptr [esp + 0x74]
        push ebp
        push edx
        mov dword ptr [esp + 0x50], eax
        mov dword ptr [esp + 0x80], ecx
        mov dword ptr [esp + 0xa4], 0x1
        mov dword ptr [esp + 0x9c], edi
        mov dword ptr [esp + 0x7c], 0x2d
        mov dword ptr [esp + 0xb4], 0x4
        mov dword ptr [esp + 0xb8], ebp
        call dword ptr [dispatch_113_49ade0]
        mov ecx, dword ptr [esp + 0x50]
        add esp, 0x40
        mov dword ptr [ebx + 0x20], eax
        mov edx, dword ptr [eax + 0xcc]
        push ebp
        push ecx
        push 0xc15
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [ebx + 0x20]
        push 0x3
        fld dword ptr [eax + 0x28]
        fadd dword ptr ds:[0x55c33c]
        fstp dword ptr [eax + 0x28]
        mov eax, dword ptr [ebx + 0x20]
        mov ecx, dword ptr [ebx + 0x10]
        push eax
        push 0x93c
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebx + 0x20]
        push ebp
        push ebp
        push 0x242
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [ebx + 0x20]
        push ebp
        push ebp
        push 0x23c
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        mov esi, dword ptr [esp + 0xc0]
        mov edi, dword ptr [esp + 0xc8]
        add esp, 0x40
        jmp L_5096b6
    L_509640:
        xor ebp, ebp
        push ebp
        push ebp
        push 0x2
        push esi
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_5096b6
    L_509651:
        cmp edi, 0xc14
        jnz L_5096b6
        mov ebx, dword ptr [esp + 0x90]
        xor ebp, ebp
        mov eax, dword ptr [ebx + 0xc]
        sub eax, ebp
        jz L_509694
        dec eax
        jnz L_5096a5
        mov eax, dword ptr [esp + 0x8c]
        push ebp
        mov edx, dword ptr [eax + 0x90]
        lea ecx, dword ptr [eax + 0x44]
        push ecx
        push 0x266
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_5096a5
    L_509694:
        mov ecx, dword ptr [esp + 0x8c]
        push ebx
        push ecx
        call dword ptr [stss_set_terran_mode_51a9b0]
        add esp, 0x8
    L_5096a5:
        mov edx, dword ptr [ebx + 0x18]
        push edx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_5096b6:
        mov ecx, dword ptr [esp + 0x8c]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x9c]
        mov eax, esp
        mov dword ptr [eax], edi
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x90]
        push eax
        push esi
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x6c
        ret
    }
}
RE_HOOK(0x509190, entry_4e_message_509190, "83 ec 6c 53 55 56");

// Nachrichtenfunktion des Tabelleneintrags 0xe7 (eingetragen in text_50b.cpp, table_entry_register_e7_50a4b0), nur als
// Direktwert erreichbar. Ruft u. a. spw_object_free_53f970, bt_log, sub_402450, file_load_dispatch_wrapper_545d20;
// Texte "Peatree_task_killed!", "Export/Pows/Sgt_Peatree.POW". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt
// und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x50a5c0
__declspec(naked) int __cdecl entry_e7_message_50a5c0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x38
        push ebx
        mov ebx, dword ptr [esp + 0x40]
        push ebp
        mov ebp, dword ptr [esp + 0x4c]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        cmp ebp, 0x216
        push edi
        mov esi, dword ptr [eax + 0x8]
        ja L_50a820
        jz L_50a807
        cmp ebp, 0x118
        ja L_50a7a9
        jz L_50a79f
        mov eax, ebp
        dec eax
        jz L_50a627
        dec eax
        jnz L_50a9c4
        mov esi, dword ptr [esi + 0x4]
        test esi, esi
        jz L_50a615
        push esi
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
    L_50a615:
        push 0x58947c
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_50a9c4
    L_50a627:
        mov ecx, dword ptr [esp + 0x58]
        lea edx, dword ptr [esp + 0x10]
        push 0x3f800000
        push edx
        mov dword ptr [esi], ecx
        call dword ptr [sub_402450]
        push eax
        push 0x589460
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x38]
        add esp, 0x10
        rep stosd
        mov eax, dword ptr [esp + 0x5c]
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
        mov edx, dword ptr [esp + 0x18]
        mov eax, dword ptr [eax + 0x8]
        push 0x0
        push 0x0
        push edx
        mov dword ptr [esp + 0x44], eax
        mov dword ptr [esp + 0x58], 0x3f800000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        test eax, eax
        jz L_50a6db
        mov dword ptr [eax + 0x8], edi
        push eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_push_back]
        add esp, 0x8
    L_50a6db:
        push 0x0
        push 0x0
        push 0x216
        push ebx
        mov dword ptr [esi + 0x8], ebx
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x4], eax
        test eax, eax
        jz L_50a6fe
        or dword ptr [eax + 0xc], 0x8000000
    L_50a6fe:
        mov ecx, dword ptr [esi + 0x4]
        push ecx
        push 0x589440
        call dword ptr [bt_log]
        lea ebp, dword ptr [esi + 0xc]
        add esp, 0x8
        mov edi, 0x5893d0
        mov ebx, ebp
    L_50a719:
        mov edx, dword ptr [edi]
        mov eax, dword ptr [esi + 0x4]
        push edx
        push eax
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [ebx], eax
        add edi, 0x4
        add esp, 0x8
        add ebx, 0x4
        cmp edi, 0x5893e0
        jc L_50a719
        mov dword ptr [esp + 0x10], esi
        xor edi, edi
        mov ebx, ebp
    L_50a740:
        mov edx, dword ptr [ebx]
        mov eax, dword ptr [esi + 0x4]
        lea ecx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x14], edi
        push ecx
        push 0x50a540
        push edx
        push 0x0
        push eax
        call dword ptr [event_insert_type_field_5421a0]
        add esp, 0x14
        inc edi
        add ebx, 0x4
        cmp edi, 0x4
        jc L_50a740
        mov ecx, dword ptr [ebp]
        mov edx, dword ptr [esi + 0x4]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ebp, dword ptr [esp + 0x70]
        add esp, 0x1c
        mov dword ptr [esi + 0x1c], 0x3f800000
        mov dword ptr [esi + 0x20], 0x0
        jmp L_50a9c4
    L_50a79f:
        mov eax, dword ptr [esi]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x38
        ret
    L_50a7a9:
        mov eax, ebp
        sub eax, 0x214
        jz L_50a7d9
        dec eax
        jnz L_50a9c4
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
        jmp L_50a9c4
    L_50a7d9:
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ecx + 0xc8]
        test eax, eax
        jz L_50a7f4
        push 0x0
        push 0x0
        push 0x1b
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_50a7f4:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0xc4]
        add eax, 0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x38
        ret
    L_50a807:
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
        add esp, 0x38
        ret
    L_50a820:
        cmp ebp, 0x266
        ja L_50a871
        jz L_50a852
        mov eax, ebp
        sub eax, 0x24f
        jz L_50a845
        dec eax
        jnz L_50a9c4
        lea eax, dword ptr [esi + 0x1c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x38
        ret
    L_50a845:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x38
        ret
    L_50a852:
        mov edx, dword ptr [esi]
        mov ecx, dword ptr [esp + 0x58]
        push 0x0
        push ecx
        mov eax, dword ptr [edx + 0xc8]
        push 0x15
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_50a9c4
    L_50a871:
        cmp ebp, 0xc15
        jz L_50a937
        cmp ebp, 0x1c13
        jnz L_50a9c4
        xor ebx, ebx
        mov edi, 0x5893e0
    L_50a890:
        mov ecx, dword ptr [edi]
        mov edx, dword ptr [esp + 0x58]
        push ecx
        push edx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_50a8b0
        add edi, 0x8
        inc ebx
        cmp edi, 0x589400
        jl L_50a890
    L_50a8b0:
        cmp ebx, 0x4
        jz L_50a9c4
        mov ebx, dword ptr [ebx*8 + 0x5893e4]
        sub ebx, 0x0
        jz L_50a8f1
        dec ebx
        jnz L_50a920
        mov eax, dword ptr [esi + 0x10]
        mov ecx, dword ptr [esi + 0x4]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x10]
        mov eax, dword ptr [esi + 0x4]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        jmp L_50a918
    L_50a8f1:
        mov ecx, dword ptr [esi + 0xc]
        mov edx, dword ptr [esi + 0x4]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0xc]
        mov ecx, dword ptr [esi + 0x4]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
    L_50a918:
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_50a920:
        mov edx, dword ptr [esp + 0x58]
        push edx
        push 0x58942c
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_50a9c4
    L_50a937:
        mov edi, dword ptr [esp + 0x58]
        lea eax, dword ptr [esp + 0x1c]
        lea ecx, dword ptr [esp + 0x10]
        push eax
        lea edx, dword ptr [edi + 0x50]
        push ecx
        push edx
        mov dword ptr [esp + 0x1c], 0x0
        mov dword ptr [esp + 0x20], 0xbf800000
        mov dword ptr [esp + 0x24], 0x0
        call dword ptr [quat_rotate_vec3_53d050]
        mov ecx, dword ptr [esi]
        lea eax, dword ptr [esp + 0x28]
        add edi, 0x44
        push eax
        mov edx, dword ptr [ecx + 0xc8]
        push edi
        push 0x14
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [edi]
        add eax, 0x20
        add esp, 0x14
        sub esp, 0x8
        mov dword ptr [eax], ecx
        mov edx, dword ptr [edi + 0x4]
        sub esp, 0x8
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [edi + 0x8]
        mov dword ptr [eax + 0x8], ecx
        mov esi, dword ptr [esi]
        fld dword ptr [esi + 0x28]
        mov edx, dword ptr [esi + 0x10]
        fstp qword ptr [esp + 0x10]
        fld dword ptr [esi + 0x24]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [esi + 0x20]
        fstp qword ptr [esp]
        push edx
        push 0x589410
        call dword ptr [bt_log]
        add esp, 0x20
    L_50a9c4:
        mov ecx, dword ptr [esp + 0x58]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x68]
        mov eax, esp
        mov dword ptr [eax], ebp
        mov dword ptr [eax + 0x4], ecx
        mov ecx, dword ptr [esp + 0x58]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x5c]
        push eax
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x38
        ret
    }
}
RE_HOOK(0x50a5c0, entry_e7_message_50a5c0, "83 ec 38 53 8b 5c 24 40");

// Nachrichtenfunktion des Tabelleneintrags 0x6d (eingetragen in text_50b.cpp, table_entry_register_6d_50c300), nur als
// Direktwert erreichbar. Ruft u. a. timer_delete, heap_free_field8_4fa920, bt_log, entries_resolve_type8_pairs_51ca70;
// Texte "C3M6SS2_killed!", "[%s]". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen
// die Exe verglichen).
// FUNCTION: STTA 0x50c370
__declspec(naked) int __cdecl entry_6d_message_50c370(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x18
        push ebx
        mov ebx, dword ptr [esp + 0x28]
        push ebp
        push esi
        mov ebp, dword ptr [esp + 0x34]
        push edi
        mov edi, dword ptr [esp + 0x2c]
        cmp ebx, 0x8
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        ja L_50c79a
        cmp ebx, 0x8
        jz L_50c42d
        mov eax, ebx
        dec eax
        jz L_50c3e3
        dec eax
        jnz L_50c7d9
        mov eax, dword ptr [esi + 0x10]
        test eax, eax
        jz L_50c3be
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x10], 0x0
    L_50c3be:
        add esi, 0x18
        push esi
        call dword ptr [heap_free_field8_4fa920]
        push 0x589b70
        mov dword ptr ds:[0x5bb174], 0x0
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_50c7d9
    L_50c3e3:
        mov ecx, dword ptr [esp + 0x3c]
        mov dword ptr ds:[0x5bb174], edi
        mov dword ptr [esi + 0x8], ebp
        push 0x1
        mov edx, dword ptr [ecx]
        push 0x589b50
        push ebp
        mov dword ptr [esi + 0xc], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        push 0x1
        push 0x0
        push 0x1
        push edi
        call dword ptr [timer_add_537610]
        push esi
        mov dword ptr [esi + 0x10], eax
        call dword ptr [sound_effect_slots_setup_50c800]
        add esp, 0x20
        mov dword ptr [esi + 0x14], 0x1
        mov dword ptr [esi + 0x4], 0x0
        jmp L_50c7d9
    L_50c42d:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x4]
        fstp dword ptr [esp + 0x2c]
        mov eax, dword ptr [esp + 0x2c]
        mov dword ptr [esi + 0x4], eax
        mov eax, dword ptr [esi + 0x14]
        test eax, eax
        jnz L_50c7d9
        fld dword ptr [esp + 0x2c]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_50c7d9
        fld dword ptr [esp + 0x2c]
        fcomp dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, 0x41
        jnz L_50c4ca
        mov ecx, dword ptr ds:[0x589afc]
        mov edx, dword ptr ds:[0x589b00]
        mov dword ptr [esp + 0x10], ecx
        mov ecx, dword ptr ds:[0x589b04]
        mov dword ptr [esp + 0x18], ecx
        lea ecx, dword ptr [esp + 0x10]
        lea eax, dword ptr [esp + 0x1c]
        push ecx
        push eax
        push 0x0
        push edi
        push 0x7b
        mov dword ptr [esp + 0x30], 0x44826ccd
        mov dword ptr [esp + 0x34], 0x431de666
        mov dword ptr [esp + 0x38], 0x42f00000
        mov dword ptr [esp + 0x28], edx
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        mov dword ptr [esi + 0x14], 0x1
        jmp L_50c7d9
    L_50c4ca:
        fld dword ptr [esp + 0x2c]
        fcomp dword ptr ds:[0x55c404]
        fnstsw ax
        test ah, 0x41
        jnz L_50c534
        mov ecx, dword ptr ds:[0x589ac4]
        mov edx, dword ptr ds:[0x589ac0]
        mov dword ptr [esp + 0x14], ecx
        lea ecx, dword ptr [esp + 0x10]
        lea eax, dword ptr [esp + 0x1c]
        push ecx
        push eax
        mov dword ptr [esp + 0x18], edx
        mov edx, dword ptr ds:[0x589ac8]
        push 0x0
        push edi
        push 0x7b
        mov dword ptr [esp + 0x30], 0x447ecccd
        mov dword ptr [esp + 0x34], 0x430d6666
        mov dword ptr [esp + 0x38], 0x42f00000
        mov dword ptr [esp + 0x2c], edx
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        mov dword ptr [esi + 0x4], 0x41200000
        jmp L_50c7d9
    L_50c534:
        fld dword ptr [esp + 0x2c]
        fcomp dword ptr ds:[0x55c380]
        fnstsw ax
        test ah, 0x41
        jnz L_50c598
        lea ecx, dword ptr [esp + 0x10]
        lea eax, dword ptr [esp + 0x1c]
        push ecx
        push eax
        push 0x0
        push edi
        push 0x7b
        mov dword ptr [esp + 0x30], 0x44820ccd
        mov dword ptr [esp + 0x34], 0x4327e666
        mov dword ptr [esp + 0x38], 0x42f00000
        mov dword ptr [esp + 0x24], 0x4483f666
        mov dword ptr [esp + 0x28], 0x42e43333
        mov dword ptr [esp + 0x2c], 0x4268cccd
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        mov dword ptr [esi + 0x4], 0x41100000
        jmp L_50c7d9
    L_50c598:
        fld dword ptr [esp + 0x2c]
        fcomp dword ptr ds:[0x55c570]
        fnstsw ax
        test ah, 0x41
        jnz L_50c5fc
        lea ecx, dword ptr [esp + 0x10]
        lea eax, dword ptr [esp + 0x1c]
        push ecx
        push eax
        push 0x0
        push edi
        push 0x7b
        mov dword ptr [esp + 0x30], 0x44824ccd
        mov dword ptr [esp + 0x34], 0x43200000
        mov dword ptr [esp + 0x38], 0x42f00000
        mov dword ptr [esp + 0x24], 0x4483499a
        mov dword ptr [esp + 0x28], 0x42decccd
        mov dword ptr [esp + 0x2c], 0x4268cccd
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        mov dword ptr [esi + 0x4], 0x41000000
        jmp L_50c7d9
    L_50c5fc:
        fld dword ptr [esp + 0x2c]
        fcomp dword ptr ds:[0x55c4b0]
        fnstsw ax
        test ah, 0x41
        jnz L_50c670
        mov ecx, dword ptr ds:[0x589acc]
        mov edx, dword ptr ds:[0x589ad0]
        mov dword ptr [esp + 0x10], ecx
        mov ecx, dword ptr ds:[0x589ad4]
        mov dword ptr [esp + 0x18], ecx
        lea ecx, dword ptr [esp + 0x10]
        lea eax, dword ptr [esp + 0x1c]
        push ecx
        push eax
        push 0x0
        push edi
        push 0x7b
        mov dword ptr [esp + 0x30], 0x447a6000
        mov dword ptr [esp + 0x34], 0x42d3999a
        mov dword ptr [esp + 0x38], 0x42f00000
        mov dword ptr [esp + 0x28], edx
        call dword ptr [table_instance_new_5379f0]
        lea edx, dword ptr [esp + 0x24]
        mov dword ptr [esi + 0x4], 0x40e00000
        push edx
        call dword ptr [grid_visit_at_pos_50ca00]
        add esp, 0x18
        jmp L_50c7d9
    L_50c670:
        fld dword ptr [esp + 0x2c]
        fcomp dword ptr ds:[0x55c3b0]
        fnstsw ax
        test ah, 0x41
        jnz L_50c6da
        mov ecx, dword ptr ds:[0x589ad8]
        mov edx, dword ptr ds:[0x589adc]
        mov dword ptr [esp + 0x10], ecx
        mov ecx, dword ptr ds:[0x589ae0]
        mov dword ptr [esp + 0x18], ecx
        lea ecx, dword ptr [esp + 0x10]
        lea eax, dword ptr [esp + 0x1c]
        push ecx
        push eax
        push 0x0
        push edi
        push 0x7b
        mov dword ptr [esp + 0x30], 0x447a6000
        mov dword ptr [esp + 0x34], 0x42d3999a
        mov dword ptr [esp + 0x38], 0x42f00000
        mov dword ptr [esp + 0x28], edx
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        mov dword ptr [esi + 0x4], 0x40c00000
        jmp L_50c7d9
    L_50c6da:
        fld dword ptr [esp + 0x2c]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 0x41
        jnz L_50c744
        mov ecx, dword ptr ds:[0x589ae8]
        mov edx, dword ptr ds:[0x589ae4]
        mov dword ptr [esp + 0x14], ecx
        lea ecx, dword ptr [esp + 0x10]
        lea eax, dword ptr [esp + 0x1c]
        push ecx
        push eax
        mov dword ptr [esp + 0x18], edx
        mov edx, dword ptr ds:[0x589aec]
        push 0x0
        push edi
        push 0x7b
        mov dword ptr [esp + 0x30], 0x447ecccd
        mov dword ptr [esp + 0x34], 0x430d6666
        mov dword ptr [esp + 0x38], 0x42f00000
        mov dword ptr [esp + 0x2c], edx
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        mov dword ptr [esi + 0x4], 0x40800000
        jmp L_50c7d9
    L_50c744:
        mov ecx, dword ptr ds:[0x589af0]
        mov edx, dword ptr ds:[0x589af4]
        mov dword ptr [esp + 0x10], ecx
        mov ecx, dword ptr ds:[0x589af8]
        mov dword ptr [esp + 0x18], ecx
        lea ecx, dword ptr [esp + 0x10]
        lea eax, dword ptr [esp + 0x1c]
        push ecx
        push eax
        push 0x0
        push edi
        push 0x7b
        mov dword ptr [esp + 0x30], 0x44826ccd
        mov dword ptr [esp + 0x34], 0x431de666
        mov dword ptr [esp + 0x38], 0x42f00000
        mov dword ptr [esp + 0x28], edx
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        mov dword ptr [esi + 0x4], 0x40000000
        jmp L_50c7d9
    L_50c79a:
        mov eax, ebx
        sub eax, 0xc13
        jz L_50c7ca
        dec eax
        jnz L_50c7d9
        mov eax, dword ptr [esp + 0x3c]
        xor ecx, ecx
        cmp dword ptr [eax + 0xc], ecx
        jnz L_50c7b7
        mov dword ptr [esi + 0x14], ecx
        mov dword ptr [esi + 0x4], ecx
    L_50c7b7:
        mov edx, dword ptr [eax + 0x18]
        push edx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_50c7d9
    L_50c7ca:
        push 0x0
        push 0x0
        push 0x2
        push edi
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_50c7d9:
        mov edx, dword ptr [esp + 0x30]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x48]
        mov eax, esp
        push edx
        push edi
        mov dword ptr [eax], ebx
        mov dword ptr [eax + 0x4], ebp
        mov dword ptr [eax + 0x8], ecx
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
RE_HOOK(0x50c370, entry_6d_message_50c370, "83 ec 18 53 8b 5c 24 28");

// Nachrichtenfunktion des Tabelleneintrags 0x79 (eingetragen in text_50b.cpp, table_entry_register_79_50d340), nur als
// Direktwert erreichbar. Ruft u. a. quat_rotate_vec3_53d050, frame_seconds_get, node_add_pos_pair_4a46f0,
// cast_vector_from_quat_50dd40; Texte "Export/Pows/TacfighterEndSeq", "Export/Pows/Tacfighter.pow"; 1 Sprungtabelle als
// cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x50d3b0
__declspec(naked) int __cdecl entry_79_message_50d3b0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x134
        push ebx
        mov ebx, dword ptr [esp + 0x13c]
        push ebp
        mov ebp, dword ptr [esp + 0x14c]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        push edi
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x150]
        cmp eax, 0xc13
        ja L_50d6ae
        cmp eax, 0xc13
        jz L_50d8a4
        dec eax
        jz L_50d674
        dec eax
        jz L_50d63a
        sub eax, 0x6
        jnz L_50d8e7
        mov eax, dword ptr [esi + 0xc]
        test al, 0x4
        jz L_50d40e
        and al, 0xfb
        mov dword ptr [esi + 0xc], eax
    L_50d40e:
        test byte ptr [esi + 0xc], 0x8
        jz L_50d8e7
        mov eax, dword ptr [esi + 0x8]
        lea ecx, dword ptr [esp + 0x20]
        lea edx, dword ptr [esp + 0x38]
        push ecx
        add eax, 0x24
        push edx
        push eax
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0xbf800000
        mov dword ptr [esp + 0x4c], 0x0
        call dword ptr [quat_rotate_vec3_53d050]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c66c]
        add esp, 0xc
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c66c]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x28]
        fmul dword ptr ds:[0x55c66c]
        fstp dword ptr [esp + 0x28]
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x18]
        fcom dword ptr ds:[0x55c388]
        fst dword ptr [esi + 0x18]
        fnstsw ax
        test ah, 0x1
        jnz L_50d548
        fsub dword ptr ds:[0x55c388]
        mov eax, dword ptr [esi + 0x8]
        test eax, eax
        fstp dword ptr [esi + 0x18]
        jz L_50d62c
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c388]
        lea edi, dword ptr [esi + 0x10]
        mov ebx, 0x2
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c388]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x28]
        fmul dword ptr ds:[0x55c388]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [eax + 0x18]
        fadd dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [eax + 0x1c]
        fadd dword ptr [esi + 0x20]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [eax + 0x20]
        fadd dword ptr [esi + 0x24]
        fstp dword ptr [esp + 0x1c]
    L_50d4f3:
        mov eax, dword ptr [edi]
        test eax, eax
        jz L_50d50c
        lea ecx, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x14]
        push ecx
        push edx
        push eax
        call dword ptr [node_add_pos_pair_4a46f0]
        add esp, 0xc
    L_50d50c:
        fld dword ptr [esp + 0x14]
        fadd dword ptr [esi + 0x28]
        add edi, 0x4
        dec ebx
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [esi + 0x2c]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [esi + 0x30]
        fstp dword ptr [esp + 0x1c]
        jnz L_50d4f3
        mov ebx, dword ptr [esp + 0x148]
        push esi
        call dword ptr [cast_vector_from_quat_50dd40]
        add esp, 0x4
        jmp L_50d8e7
    L_50d548:
        mov eax, dword ptr [esi + 0x8]
        test eax, eax
        fstp st
        jz L_50d62c
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c388]
        mov dword ptr [esp + 0x10], 0x2
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c388]
        mov edi, dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x28]
        fmul dword ptr ds:[0x55c388]
        mov edx, dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [eax + 0x18]
        fadd dword ptr [esi + 0x1c]
        mov ebx, dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [eax + 0x1c]
        fadd dword ptr [esi + 0x20]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [eax + 0x20]
        fadd dword ptr [esi + 0x24]
        lea eax, dword ptr [esi + 0x10]
        fstp dword ptr [esp + 0x1c]
    L_50d5b4:
        mov ecx, dword ptr [eax]
        test ecx, ecx
        jz L_50d5f6
        mov ecx, dword ptr [ecx + 0x20]
        mov ebp, dword ptr [esp + 0x14]
        add ecx, 0x8
        mov dword ptr [ecx], ebp
        mov ebp, dword ptr [esp + 0x18]
        mov dword ptr [ecx + 0x4], ebp
        mov ebp, dword ptr [esp + 0x1c]
        mov dword ptr [ecx + 0x8], ebp
        mov ecx, dword ptr [eax]
        mov ecx, dword ptr [ecx + 0x20]
        add ecx, 0x14
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], ebx
        mov ecx, dword ptr [eax]
        mov ebp, dword ptr [ecx + 0x20]
        mov ecx, dword ptr [ecx + 0x3c]
        mov dword ptr [ebp + 0x20], ecx
        mov ebp, dword ptr [esp + 0x154]
    L_50d5f6:
        fld dword ptr [esp + 0x14]
        fadd dword ptr [esi + 0x28]
        mov ecx, dword ptr [esp + 0x10]
        add eax, 0x4
        dec ecx
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [esi + 0x2c]
        mov dword ptr [esp + 0x10], ecx
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [esi + 0x30]
        fstp dword ptr [esp + 0x1c]
        jnz L_50d5b4
        mov ebx, dword ptr [esp + 0x148]
    L_50d62c:
        push esi
        call dword ptr [cast_vector_from_quat_50dd40]
        add esp, 0x4
        jmp L_50d8e7
    L_50d63a:
        push esi
        call dword ptr [node_recycle_field_34_50dd20]
        mov eax, dword ptr [esi + 0x4]
        xor edi, edi
        add esp, 0x4
        cmp eax, edi
        jz L_50d658
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x4], edi
    L_50d658:
        mov eax, dword ptr [esi + 0x8]
        cmp eax, edi
        jz L_50d8e7
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        mov dword ptr [esi + 0x8], edi
        jmp L_50d8e7
    L_50d674:
        xor edi, edi
        xor edx, edx
        mov dword ptr [esi], ebp
        mov dword ptr [esi + 0x8], edi
        mov dword ptr [esi + 0x34], edi
        mov dword ptr [esi + 0xc], edi
        mov dword ptr [esi + 0x10], edx
        push 0x5
        mov dword ptr [esi + 0x14], edx
        mov eax, dword ptr [esi]
        push 0x589d30
        push eax
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        push 0x1
        push edi
        push 0x1
        push ebx
        call dword ptr [timer_add_537610]
        add esp, 0x1c
        mov dword ptr [esi + 0x4], eax
        jmp L_50d8e7
    L_50d6ae:
        cmp eax, 0xc14
        jz L_50d6d5
        cmp eax, 0x1016
        jnz L_50d8e7
        mov eax, dword ptr [esi + 0xc]
        test al, 0x1
        jnz L_50d8e7
        or al, 0x1
        mov dword ptr [esi + 0xc], eax
        jmp L_50d8e7
    L_50d6d5:
        mov ecx, dword ptr [esp + 0x158]
        mov eax, dword ptr [ecx + 0xc]
        cmp eax, 0x4
        ja L_50d8e7
        cmp eax, 0
        je L_50d890
        cmp eax, 1
        je L_50d6ef
        cmp eax, 2
        je L_50d772
        cmp eax, 3
        je L_50d809
        cmp eax, 4
        je L_50d8b5
        int 3  // Sprungtabelle 0x50d920 (5 Einträge), eax vorher geprüft
    L_50d6ef:
        mov eax, dword ptr [ecx + 0x18]
        lea edx, dword ptr [esp + 0x44]
        push edx
        push 0x56477c
        push eax
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0xc
        lea ecx, dword ptr [esp + 0x10]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x584bb0
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov eax, dword ptr [esp + 0x20]
        add esp, 0x10
        lea edx, dword ptr [ebp + 0x44]
        push 0x0
        push 0x0
        push edx
        push 0x0
        push 0x0
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_arg7_540120]
        add esp, 0x1c
        mov dword ptr [esi + 0x8], eax
        test eax, eax
        jz L_50d8e7
        mov edi, dword ptr [eax + 0xc]
        or edi, 0x8000000
        mov dword ptr [eax + 0xc], edi
        mov ecx, dword ptr [ebp + 0x40]
        and ecx, 0xfffffffa
        or ecx, 0x2
        mov dword ptr [ebp + 0x40], ecx
        mov edx, dword ptr [esi + 0x8]
        mov dword ptr [ebp + 0x8c], edx
        jmp L_50d8e7
    L_50d772:
        mov ecx, dword ptr [ecx + 0x18]
        lea eax, dword ptr [esp + 0x44]
        push eax
        push 0x56477c
        push ecx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0xc
        lea edx, dword ptr [esp + 0x10]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56fd38
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov eax, dword ptr [esp + 0x20]
        add esp, 0x10
        lea edi, dword ptr [ebp + 0x44]
        push 0x0
        push 0x0
        push edi
        push 0x0
        push 0x0
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_arg7_540120]
        add esp, 0x1c
        mov dword ptr [esi + 0x8], eax
        test eax, eax
        jz L_50d7f9
        push edi
        push esi
        call dword ptr [fx_1313_pair_spawn_50d940]
        mov eax, dword ptr [esi + 0x8]
        add esp, 0x8
        mov edi, dword ptr [eax + 0xc]
        or edi, 0x8000000
        mov dword ptr [eax + 0xc], edi
        mov ecx, dword ptr [ebp + 0x40]
        and ecx, 0xfffffffa
        or ecx, 0x2
        mov dword ptr [ebp + 0x40], ecx
        mov edx, dword ptr [esi + 0x8]
        mov dword ptr [ebp + 0x8c], edx
    L_50d7f9:
        push 0x0
        push esi
        call dword ptr [entry_create_by_mode_50dc40]
        add esp, 0x8
        jmp L_50d8e7
    L_50d809:
        mov ecx, dword ptr [ecx + 0x18]
        lea eax, dword ptr [esp + 0x44]
        push eax
        push 0x56477c
        push ecx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0xc
        lea edx, dword ptr [esp + 0x10]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x584b94
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, dword ptr [esp + 0x20]
        add esp, 0x10
        lea eax, dword ptr [ebp + 0x44]
        push 0x0
        push 0x0
        push eax
        push 0x0
        push 0x0
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_arg7_540120]
        add esp, 0x1c
        mov dword ptr [esi + 0x8], eax
        test eax, eax
        jz L_50d883
        mov edx, dword ptr [eax + 0xc]
        or edx, 0x8000000
        mov dword ptr [eax + 0xc], edx
        mov edx, dword ptr [ebp + 0x40]
        and edx, 0xfffffffa
        or edx, 0x2
        mov dword ptr [ebp + 0x40], edx
        mov eax, dword ptr [esi + 0x8]
        mov dword ptr [ebp + 0x8c], eax
    L_50d883:
        push 0x1
        push esi
        call dword ptr [entry_create_by_mode_50dc40]
        add esp, 0x8
        jmp L_50d8e7
    L_50d890:
        mov esi, dword ptr [esi + 0x8]
        test esi, esi
        jz L_50d8a4
        mov ecx, dword ptr [ebx + 0x14]
        push esi
        push ecx
        call dword ptr [entries_clear_bit1_by_key_51cba0]
        add esp, 0x8
    L_50d8a4:
        push 0x0
        push 0x0
        push 0x2
        push ebx
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_50d8e7
    L_50d8b5:
        mov al, byte ptr [esi + 0xc]
        mov ebx, 0x2
        test al, bl
        jnz L_50d8e0
        push 0x0
        push 0x0
        push 0x1616
        call dword ptr [global_5b7ef0_get]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0xc]
        add esp, 0x10
        or eax, ebx
        mov dword ptr [esi + 0xc], eax
    L_50d8e0:
        mov ebx, dword ptr [esp + 0x148]
    L_50d8e7:
        mov eax, dword ptr [esp + 0x150]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x164]
        mov edx, esp
        mov dword ptr [edx], eax
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x158]
        push edx
        push ebx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x134
        ret
    }
}
RE_HOOK(0x50d3b0, entry_79_message_50d3b0, "81 ec 34 01 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0xba (eingetragen in text_50b.cpp, table_entry_register_ba_50ddc0), nur als
// Direktwert erreichbar. Ruft u. a. fill_bytes_backward_5455a0, entries_resolve_type8_pairs_51ca70,
// obj_inner_get_14_18_51cb40, sub_402450; Texte "sprites/effects/thrusters2.p", "sprites/effects/fx_01.ppm"; 2
// Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen
// die Exe verglichen).
// FUNCTION: STTA 0x50de30
__declspec(naked) int __cdecl entry_ba_message_50de30(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x5c
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x74]
        push edi
        mov edi, dword ptr [esp + 0x70]
        cmp esi, 0x214
        mov eax, dword ptr [edi + 0x2c]
        mov ebx, dword ptr [eax + 0x8]
        ja L_50e2c6
        jz L_50e2b8
        lea eax, dword ptr [esi - 0x1]
        cmp eax, 0xf
        ja L_50e635
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_50e67c]
        cmp ecx, 0
        je L_50de72
        cmp ecx, 1
        je L_50df8f
        cmp ecx, 2
        je L_50e049
        cmp ecx, 3
        je L_50e25c
        cmp ecx, 4
        je L_50e635
        int 3  // Sprungtabelle 0x50e668 (5 Einträge), ecx vorher geprüft
    L_50de72:
        xor esi, esi
        push 0x88
        push esi
        push ebx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esp + 0x88]
        mov edx, dword ptr [esp + 0x8c]
        mov dword ptr [ebx + 0x4], eax
        push 0x8
        mov ecx, dword ptr [edx]
        push 0x589dc8
        push eax
        mov dword ptr [ebx + 0x8], ecx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov ecx, dword ptr [edi + 0x14]
        lea edx, dword ptr [esp + 0x28]
        lea eax, dword ptr [esp + 0x88]
        push edx
        push eax
        push ecx
        call dword ptr [obj_inner_get_14_18_51cb40]
        xor edx, edx
        mov dword ptr [ebx + 0x74], esi
        mov dword ptr [ebx + 0x3c], edx
        xor eax, eax
        mov dword ptr [ebx + 0x40], edx
        mov dword ptr [ebx + 0x60], esi
        mov dword ptr [ebx + 0x64], esi
        mov dword ptr [ebx + 0x70], 0x3f800000
        mov dword ptr [ebx + 0x78], eax
        add esp, 0x24
        mov dword ptr [ebx + 0x7c], eax
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [ebx + 0x44]
        push 0x1
        push edx
        mov ebp, dword ptr [ecx + 0x8]
        push 0x561218
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        add esp, 0x10
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [ebx + 0x68]
        push 0x1
        push ecx
        mov ebp, dword ptr [eax + 0x8]
        push 0x561044
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov edx, dword ptr [esp + 0x20]
        mov eax, dword ptr [esp + 0x80]
        mov dword ptr [esp + 0x24], edx
        mov dword ptr [esp + 0x28], esi
        fild qword ptr [esp + 0x24]
        push eax
        mov dword ptr [ebx + 0x38], 0xffffffff
        mov dword ptr [ebx + 0x28], eax
        fstp dword ptr [ebx + 0x30]
        call dword ptr [send_11a_49ad60]
        mov dword ptr [ebx + 0x2c], eax
        mov eax, dword ptr [eax + 0xcc]
        push esi
        push esi
        push 0x24c
        push eax
        call dword ptr [input_dispatch]
        push 0x1
        push esi
        push 0x1
        push edi
        mov dword ptr [ebx + 0x20], eax
        call dword ptr [timer_add_537610]
        mov ecx, dword ptr [esp + 0xb4]
        mov dword ptr [ebx], eax
        mov edx, dword ptr [ecx]
        push edx
        push 0x589ee4
        push 0xc19
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x44
        jmp L_50e631
    L_50df8f:
        mov eax, dword ptr [ebx + 0x38]
        xor ebp, ebp
        cmp eax, ebp
        jl L_50dfa8
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [ebx + 0x38], 0xffffffff
    L_50dfa8:
        lea esi, dword ptr [ebx + 0x78]
        mov edi, 0x2
    L_50dfb0:
        mov eax, dword ptr [esi]
        cmp eax, ebp
        jz L_50dfbf
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
    L_50dfbf:
        add esi, 0x4
        dec edi
        jnz L_50dfb0
        xor esi, esi
    L_50dfc7:
        push esi
        push ebx
        call dword ptr [slot3c_release_50f670]
        add esp, 0x8
        inc esi
        cmp esi, 0x2
        jc L_50dfc7
        mov eax, dword ptr [ebx + 0x28]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebp
        mov dword ptr [ebx + 0x2c], eax
        jz L_50dfff
        push ebp
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_50dfff:
        mov eax, dword ptr [ebx]
        cmp eax, ebp
        jz L_50e010
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [ebx], ebp
    L_50e010:
        cmp dword ptr [ebx + 0xc], ebp
        jz L_50e037
        mov eax, dword ptr [ebx + 0x34]
        cmp eax, ebp
        jz L_50e028
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [ebx + 0x34], ebp
    L_50e028:
        mov ecx, dword ptr [ebx + 0xc]
        push ecx
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        mov dword ptr [ebx + 0xc], ebp
    L_50e037:
        push 0x589ecc
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_50e62d
    L_50e049:
        test byte ptr [ebx + 0x1c], 0x1
        jz L_50e14b
        mov edx, dword ptr [ebx + 0x28]
        push edx
        call dword ptr [send_11a_49ad60]
        mov dword ptr [ebx + 0x2c], eax
        mov eax, dword ptr [ebx + 0x20]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x8
        mov dword ptr [ebx + 0x24], eax
        test eax, eax
        jz L_50e14b
        mov eax, dword ptr [ebx + 0x2c]
        test eax, eax
        jz L_50e14b
        push 0x0
        push 0x0
        push 0x216
        push edi
        call dword ptr [input_dispatch]
        mov dword ptr [ebx + 0xc], eax
        add eax, 0x18
        push 0x0
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x28], ecx
        lea ecx, dword ptr [esp + 0x28]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x30], edx
        mov edx, dword ptr [ebx + 0x24]
        mov eax, dword ptr [eax + 0x8]
        push 0x24b
        mov dword ptr [esp + 0x38], eax
        fld dword ptr [esp + 0x38]
        fsub dword ptr [ebx + 0x30]
        fstp dword ptr [esp + 0x38]
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [ebx + 0x2c]
        push 0x0
        push 0x0
        push 0x216
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esp + 0x44]
        add eax, 0x18
        add esp, 0x30
        mov dword ptr [eax], ecx
        mov edx, dword ptr [esp + 0x18]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [esp + 0x1c]
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [ebx + 0x2c]
        mov edx, dword ptr [eax + 0x18]
        and edx, 0xfbffffff
        mov dword ptr [eax + 0x18], edx
        mov edx, dword ptr [ebx + 0x2c]
        mov eax, dword ptr [esp + 0x14]
        add edx, 0x20
        mov dword ptr [edx], eax
        mov ecx, dword ptr [esp + 0x18]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [esp + 0x1c]
        mov dword ptr [edx + 0x8], eax
        mov ecx, dword ptr [ebx + 0x2c]
        mov eax, dword ptr [esp + 0x14]
        mov edx, dword ptr [ecx + 0xc4]
        add edx, 0x1c
        mov dword ptr [edx], eax
        mov ecx, dword ptr [esp + 0x18]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [esp + 0x1c]
        mov dword ptr [edx + 0x8], eax
    L_50e14b:
        mov ecx, dword ptr [ebx + 0x34]
        mov edx, dword ptr [ebx + 0xc]
        push ecx
        push edx
        call dword ptr [cast_vector_from_quat_4704a0]
        mov eax, dword ptr [ebx + 0xc]
        add esp, 0x8
        test eax, eax
        jz L_50e635
        lea ecx, dword ptr [esp + 0x70]
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        mov ecx, dword ptr ds:[0x589da8]
        push edx
        push ecx
        push eax
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jnz L_50e190
        mov dword ptr [ebx + 0x70], 0x3f800000
        jmp L_50e635
    L_50e190:
        mov edx, dword ptr [esp + 0x5c]
        mov eax, dword ptr [esp + 0x60]
        mov ecx, dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x14], edx
        mov dword ptr [esp + 0x20], edx
        lea edx, dword ptr [esp + 0x20]
        push edx
        mov dword ptr [esp + 0x1c], eax
        mov dword ptr [esp + 0x20], ecx
        mov dword ptr [esp + 0x28], eax
        mov dword ptr [esp + 0x2c], ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [grid_tri_height_544540]
        add esp, 0x8
        test eax, eax
        jnz L_50e1d2
        mov dword ptr [ebx + 0x70], 0x3f800000
    L_50e1d2:
        fld dword ptr [esp + 0x1c]
        fsub dword ptr [esp + 0x28]
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_50e1e9
        fchs
    L_50e1e9:
        fcom dword ptr ds:[0x55c3b0]
        fnstsw ax
        test ah, 0x1
        jz L_50e207
        fsub dword ptr ds:[0x55c30c]
        fmul dword ptr ds:[0x55c418]
        fstp dword ptr [ebx + 0x70]
        jmp L_50e209
    L_50e207:
        fstp st
    L_50e209:
        cmp dword ptr [ebx + 0x74], 0x1
        jnz L_50e635
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [ebx + 0x6c]
        fst dword ptr [ebx + 0x6c]
        fcomp dword ptr ds:[0x55c424]
        fnstsw ax
        test ah, 0x41
        jnz L_50e635
        mov eax, dword ptr [ebx + 0x38]
        mov dword ptr [ebx + 0x6c], 0x0
        cmp eax, -0x1
        jnz L_50e635
        lea eax, dword ptr [esp + 0x14]
        push eax
        push 0x301
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov dword ptr [ebx + 0x38], eax
        jmp L_50e635
    L_50e25c:
        mov eax, dword ptr [ebx + 0xc]
        test eax, eax
        jz L_50e635
        mov ecx, dword ptr [esp + 0x7c]
        mov eax, dword ptr [ecx + 0x10]
        sub eax, 0x0
        jz L_50e298
        dec eax
        jnz L_50e635
        mov eax, dword ptr [ebx + 0x40]
        test eax, eax
        jz L_50e635
        push 0x1
        mov edx, ecx
        push ebx
        push edx
        call dword ptr [thrust_effects_50e6b0]
        add esp, 0xc
        jmp L_50e635
    L_50e298:
        mov eax, dword ptr [ebx + 0x3c]
        test eax, eax
        jz L_50e635
        mov eax, dword ptr [esp + 0x7c]
        push 0x0
        push ebx
        push eax
        call dword ptr [thrust_effects_50e6b0]
        add esp, 0xc
        jmp L_50e635
    L_50e2b8:
        mov eax, dword ptr [ebx + 0xc]
        add eax, 0x18
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    L_50e2c6:
        cmp esi, 0xc14
        ja L_50e53f
        jz L_50e307
        cmp esi, 0x216
        jz L_50e2fc
        cmp esi, 0xc13
        jnz L_50e635
        push 0x0
        push 0x0
        push 0x2
        push edi
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_50e635
    L_50e2fc:
        mov eax, dword ptr [ebx + 0xc]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    L_50e307:
        mov ebp, dword ptr [esp + 0x80]
        mov eax, dword ptr [ebp + 0xc]
        cmp eax, 0x7
        ja L_50e529
        cmp eax, 0
        je L_50e38e
        cmp eax, 1
        je L_50e3c2
        cmp eax, 2
        je L_50e40d
        cmp eax, 3
        je L_50e41e
        cmp eax, 4
        je L_50e321
        cmp eax, 5
        je L_50e332
        cmp eax, 6
        je L_50e342
        cmp eax, 7
        je L_50e353
        int 3  // Sprungtabelle 0x50e68c (8 Einträge), eax vorher geprüft
    L_50e321:
        push 0x1
        push ebx
        push edi
        call dword ptr [slot3c_acquire_50f600]
        add esp, 0xc
        jmp L_50e529
    L_50e332:
        push 0x1
        push ebx
        call dword ptr [slot3c_release_50f670]
        add esp, 0x8
        jmp L_50e529
    L_50e342:
        push 0x0
        push ebx
        push edi
        call dword ptr [slot3c_acquire_50f600]
        add esp, 0xc
        jmp L_50e529
    L_50e353:
        push 0x0
        push ebx
        call dword ptr [slot3c_release_50f670]
        add esp, 0x8
        lea esi, dword ptr [ebx + 0x78]
        mov edi, 0x2
    L_50e366:
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_50e375
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
    L_50e375:
        mov dword ptr [esi], 0x0
        add esi, 0x4
        dec edi
        jnz L_50e366
        mov edi, dword ptr [esp + 0x70]
        mov esi, dword ptr [esp + 0x78]
        jmp L_50e529
    L_50e38e:
        mov ecx, dword ptr [ebx + 0x10]
        mov edx, dword ptr [ebx + 0xc]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [ebx + 0x10]
        mov ecx, dword ptr [ebx + 0xc]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        jmp L_50e529
    L_50e3c2:
        mov edx, dword ptr [ebx + 0x20]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        mov dword ptr [ebx + 0x24], eax
        test eax, eax
        jz L_50e529
        mov eax, dword ptr [ebx + 0x14]
        mov ecx, dword ptr [ebx + 0xc]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [ebx + 0x14]
        mov eax, dword ptr [ebx + 0xc]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        jmp L_50e529
    L_50e40d:
        push 0x0
        push 0x0
        push 0x2
        push edi
        call dword ptr [message_queue_add_norc_5381f0]
        jmp L_50e526
    L_50e41e:
        mov ecx, dword ptr [ebx + 0x20]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        mov dword ptr [ebx + 0x24], eax
        test eax, eax
        push 0x0
        jnz L_50e48e
        mov edx, dword ptr [ebx + 0x28]
        push edx
        push 0x91e
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [ebx + 0x18]
        mov ecx, dword ptr [ebx + 0xc]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [ebx + 0x18]
        mov eax, dword ptr [ebx + 0xc]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [ebx + 0x2c]
        add esp, 0x38
        mov edx, dword ptr [ecx + 0x1c]
        push 0x0
        push edx
        push 0x91f
        call dword ptr [global_5b7e88_get]
        jmp L_50e520
    L_50e48e:
        mov eax, dword ptr [eax + 0xcc]
        push 0x0
        push 0x426
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [ebx + 0x24]
        push 0x0
        push 0x0
        push 0x429
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebx + 0x1c]
        mov eax, dword ptr [ebx + 0x28]
        or edx, 0x1
        push eax
        mov dword ptr [ebx + 0x1c], edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x24
        mov dword ptr [ebx + 0x2c], eax
        test eax, eax
        push 0x1
        jz L_50e4fb
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        push 0x91f
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebx + 0x2c]
        mov ecx, dword ptr [ebx + 0x28]
        add esp, 0x10
        mov eax, dword ptr [edx + 0x1c]
        push eax
        push ecx
        jmp L_50e516
    L_50e4fb:
        push 0x0
        push 0x91f
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebx + 0x28]
        add esp, 0x10
        push 0x0
        push edx
    L_50e516:
        push 0x91f
        call dword ptr [global_5b7ec8_get]
    L_50e520:
        push eax
        call dword ptr [input_dispatch]
    L_50e526:
        add esp, 0x10
    L_50e529:
        mov eax, dword ptr [ebp + 0x18]
        push eax
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_50e635
    L_50e53f:
        cmp esi, 0xc19
        jnz L_50e635
        lea ecx, dword ptr [esp + 0x10]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56ddf4
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov edx, dword ptr [esp + 0x90]
        add esp, 0x10
        mov ecx, 0x8
        lea edi, dword ptr [esp + 0x2c]
        lea esi, dword ptr [edx + 0x44]
        lea eax, dword ptr [esp + 0x2c]
        rep movsd
        mov ecx, dword ptr [esp + 0x10]
        push 0x0
        push eax
        push 0x0
        push 0x0
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov dword ptr [ebx + 0xc], eax
        mov ecx, dword ptr [eax + 0xc]
        add esp, 0x18
        or ecx, 0x8000000
        lea ebp, dword ptr [ebx + 0x10]
        mov dword ptr [eax + 0xc], ecx
        mov esi, 0x589dbc
        mov edi, ebp
    L_50e5b4:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [ebx + 0xc]
        push edx
        push eax
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [edi], eax
        add esi, 0x4
        add esp, 0x8
        add edi, 0x4
        cmp esi, 0x589dc8
        jc L_50e5b4
        mov ecx, dword ptr [ebp]
        mov edx, dword ptr [ebx + 0xc]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [ebp]
        mov ecx, dword ptr [ebx + 0xc]
        push 0x0
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esp + 0xa4]
        mov eax, dword ptr [ebx + 0xc]
        push edx
        push eax
        call dword ptr [set_name_field_148_542720]
        mov ecx, dword ptr [ebx + 0xc]
        push ecx
        push 0x589eac
        call dword ptr [bt_log]
        mov eax, dword ptr [ebx + 0xc]
        lea edx, dword ptr [ebx + 0x34]
        push 0x5
        push edx
        push eax
        call dword ptr [entry_find_or_create_511c10]
        add esp, 0x44
    L_50e62d:
        mov edi, dword ptr [esp + 0x70]
    L_50e631:
        mov esi, dword ptr [esp + 0x78]
    L_50e635:
        mov edx, dword ptr [esp + 0x7c]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x8c]
        mov ecx, esp
        mov dword ptr [ecx], esi
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x80]
        push ecx
        push edi
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    }
}
RE_HOOK(0x50de30, entry_ba_message_50de30, "83 ec 5c 53 55 56");

// Nachrichtenfunktion des Tabelleneintrags 0xf4 (eingetragen in text_50b.cpp, table_entry_register_f4_50f6b0), nur als
// Direktwert erreichbar. Ruft u. a. global_5b7f18_get, frame_seconds_avg, message_queue_add_norc_5381f0,
// send_11a_49ad60; Texte "launch_v". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen
// die Exe verglichen).
// FUNCTION: STTA 0x50f730
__declspec(naked) int __cdecl entry_f4_message_50f730(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x68
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x74]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x84]
        dec eax
        jz L_50fa49
        dec eax
        jz L_50f917
        sub eax, 0x6
        jnz L_50f9ff
        call dword ptr [global_5b7f18_get]
        mov eax, dword ptr [esi + 0xe0]
        test eax, eax
        jz L_50f7ae
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0xe8]
        fst dword ptr [esi + 0xe8]
        fcomp dword ptr [esi + 0xe4]
        fnstsw ax
        test ah, 0x41
        jnz L_50f9ff
        push 0x0
        push 0x0
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        mov dword ptr [esi + 0xe0], 0x0
        jmp L_50f9ff
    L_50f7ae:
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x1c]
        fst dword ptr [esi + 0x1c]
        fcomp dword ptr ds:[0x55c330]
        fnstsw ax
        test ah, 0x41
        jnz L_50f9ff
        mov ecx, dword ptr [esi + 0x68]
        mov eax, dword ptr [esi + 0x6c]
        cmp ecx, eax
        jnc L_50f9ff
        mov edi, dword ptr [esi + 0x5c]
        xor eax, eax
        test edi, edi
        setz al
        test eax, eax
        mov dword ptr [esi + 0x5c], eax
        lea ebp, dword ptr [esi + 0x20]
        jnz L_50f7ef
        lea ebp, dword ptr [esi + 0x38]
    L_50f7ef:
        mov ecx, dword ptr [esi + ecx*4 + 0x70]
        lea ebx, dword ptr [esi + 0x2c]
        push ecx
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_50f8ec
        mov edx, dword ptr [edi + 0xcc]
        push ebx
        push ebp
        push 0x24b
        push edx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x64]
        lea eax, dword ptr [esp + 0x38]
        lea ecx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x34], 0x3f800000
        push eax
        mov eax, dword ptr [edx + 0x48]
        push ecx
        push ebx
        push eax
        call dword ptr [quat_from_vectors_fallback_53c220]
        lea ecx, dword ptr [esp + 0x48]
        lea edx, dword ptr [esp + 0x58]
        push ecx
        push edx
        call dword ptr [quat_to_matrix4_53cb90]
        mov ecx, dword ptr [esi + 0x64]
        mov eax, dword ptr [esi + 0x68]
        add esp, 0x28
        cmp eax, dword ptr [ecx + 0x68]
        jnc L_50f8ec
        mov ecx, dword ptr [ecx + 0x48]
        lea edx, dword ptr [esp + 0x10]
        shl eax, 0x5
        push edx
        lea edx, dword ptr [ecx + eax*1 + 0xc]
        lea eax, dword ptr [esp + 0x3c]
        push edx
        push eax
        call dword ptr [matrix_transform_vec3_53c7d0]
        fld dword ptr [esi + 0xec]
        fmul dword ptr [esp + 0x1c]
        lea ecx, dword ptr [esp + 0x28]
        push 0x0
        push ecx
        push 0x266
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esi + 0xec]
        fmul dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esi + 0xec]
        fmul dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x28]
        fadd dword ptr [esi + 0x50]
        mov edx, dword ptr [edi + 0xcc]
        push edx
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esi + 0x54]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [esi + 0x58]
        fstp dword ptr [esp + 0x40]
        call dword ptr [input_dispatch]
        add esp, 0x1c
    L_50f8ec:
        mov edx, dword ptr [esi + 0x68]
        mov ecx, dword ptr [esi + 0x6c]
        inc edx
        mov eax, edx
        mov dword ptr [esi + 0x68], edx
        cmp eax, ecx
        jc L_50f90b
        mov dword ptr [esi + 0xe0], 0x1
        jmp L_50f9ff
    L_50f90b:
        mov dword ptr [esi + 0x1c], 0x0
        jmp L_50f9ff
    L_50f917:
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_50f92c
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi], 0x0
    L_50f92c:
        mov eax, dword ptr [esi + 0x8]
        test eax, eax
        jz L_50f950
        mov eax, dword ptr [esi + 0xc]
        test eax, eax
        jz L_50f949
        mov ecx, dword ptr [esi + 0x18]
        push ecx
        push eax
        call dword ptr [field30_exchangef_51cbf0]
        fstp st
        add esp, 0x8
    L_50f949:
        mov dword ptr [esi + 0x8], 0x0
    L_50f950:
        test byte ptr [esi + 0x4], 0x10
        jz L_50f9e6
        mov edx, dword ptr [esi + 0x10]
        push 0x0
        push 0x0
        push 0xc1a
        push edx
        call dword ptr [input_dispatch]
        push 0x3f000000
        push 0x0
        call dword ptr [send_1213_to_5b7ffc_52cf50]
        push 0x1
        call dword ptr [set_input_locked_52cfe0]
        push 0x1
        call dword ptr [swap_5b1cd0_47a520]
        add esp, 0x20
        push 0x0
        push 0x0
        push 0x62c
        call dword ptr [global_5b7ecc_get]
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
        mov ebp, dword ptr [esi + 0x4]
        lea eax, dword ptr [esi + 0x2c]
        push 0x0
        lea ecx, dword ptr [esi + 0x50]
        and ebp, 0xffffffef
        push eax
        push ecx
        mov dword ptr [esi + 0x4], ebp
        call dword ptr [send_733_flag0_4adf00]
        add esp, 0x1c
    L_50f9e6:
        mov esi, dword ptr [esi + 0x14]
        push 0x0
        test esi, esi
        push 0x0
        push 0xc1c
        jz L_50fa41
        push esi
    L_50f9f7:
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_50f9ff:
        mov ebp, dword ptr [esp + 0x88]
    L_50fa06:
        mov edx, dword ptr [esp + 0x84]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x98]
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x88]
        mov dword ptr [ecx + 0x4], ebp
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x8c]
        push ecx
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x68
        ret
    L_50fa41:
        call dword ptr [global_5b7ec8_get]
        push eax
        jmp L_50f9f7
    L_50fa49:
        xor ebx, ebx
        push 0x1
        mov ecx, 0x3d
        xor eax, eax
        mov edi, esi
        push ebx
        push 0x1
        push ebp
        rep stosd
        call dword ptr [timer_add_537610]
        mov ebp, dword ptr [esp + 0x98]
        mov dword ptr [esi], eax
        add esp, 0x10
        mov edx, dword ptr [ebp + 0x20]
        mov dword ptr [esi + 0x14], edx
        mov eax, dword ptr [ebp + 0x24]
        mov dword ptr [esi + 0xf0], eax
        mov ecx, dword ptr [ebp + 0x4]
        mov eax, dword ptr [ebp]
        mov dword ptr [esi + 0xc], ecx
        mov ecx, dword ptr [ebp + 0x10]
        test cl, 0x8
        mov dword ptr [esi + 0x4], ecx
        jz L_50fa98
        mov edx, dword ptr [ebp + 0x14]
        mov dword ptr [esi + 0x60], edx
        jmp L_50fa9f
    L_50fa98:
        mov dword ptr [esi + 0x60], 0x42000000
    L_50fa9f:
        test byte ptr [esi + 0x4], 0x10
        jz L_50faad
        mov ecx, dword ptr [ebp + 0x1c]
        mov dword ptr [esi + 0x10], ecx
        jmp L_50fab0
    L_50faad:
        mov dword ptr [esi + 0x10], ebx
    L_50fab0:
        mov edx, dword ptr [eax]
        lea edi, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0x20], edx
        push edi
        fld dword ptr [eax + 0x4]
        fstp dword ptr [esi + 0x24]
        fld dword ptr [eax + 0x8]
        fstp dword ptr [esi + 0x28]
        fld dword ptr [eax + 0x10]
        fstp dword ptr [edi]
        fld dword ptr [eax + 0x14]
        fstp dword ptr [esi + 0x30]
        mov dword ptr [esi + 0x34], ebx
        lea ebx, dword ptr [esi + 0x44]
        fld dword ptr [eax + 0x20]
        fstp dword ptr [esi + 0x38]
        fld dword ptr [eax + 0x24]
        fstp dword ptr [esi + 0x3c]
        fld dword ptr [eax + 0x28]
        fstp dword ptr [esi + 0x40]
        fld dword ptr [eax + 0x30]
        fstp dword ptr [ebx]
        fld dword ptr [eax + 0x34]
        fstp dword ptr [esi + 0x48]
        mov dword ptr [esi + 0x4c], 0x0
        call dword ptr [vec3_normalize_53ca50]
        fstp st
        push ebx
        call dword ptr [vec3_normalize_53ca50]
        fstp st
        fld dword ptr [esi + 0x60]
        fmul dword ptr [edi]
        fld dword ptr [esi + 0x60]
        fmul dword ptr [esi + 0x30]
        add esp, 0x8
        xor edi, edi
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esi + 0x60]
        fmul dword ptr [esi + 0x34]
        mov dword ptr [esi + 0xe0], edi
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esi + 0x20]
        fadd dword ptr [esi + 0x38]
        fmul dword ptr ds:[0x55c308]
        fadd st, st(1)
        fstp dword ptr [esi + 0x50]
        fstp st
        fld dword ptr [esi + 0x3c]
        fadd dword ptr [esi + 0x24]
        fmul dword ptr ds:[0x55c308]
        fadd dword ptr [esp + 0x20]
        fstp dword ptr [esi + 0x54]
        fld dword ptr [esi + 0x28]
        fadd dword ptr [esi + 0x40]
        fmul dword ptr ds:[0x55c308]
        fadd dword ptr [esp + 0x24]
        fstp dword ptr [esi + 0x58]
        mov eax, dword ptr [esi + 0xc]
        cmp eax, edi
        jz L_50fb7a
        push edi
        push eax
        call dword ptr [field30_exchangef_51cbf0]
        fstp dword ptr [esi + 0x18]
        add esp, 0x8
    L_50fb7a:
        mov dword ptr [esi + 0xd0], edi
        mov dword ptr [esi + 0xd4], edi
        mov dword ptr [esi + 0xd8], edi
        mov dword ptr [esi + 0xdc], edi
        call dword ptr [global_5b7f18_get]
        cmp eax, edi
        jz L_50fbd0
        lea ecx, dword ptr [esp + 0x10]
        add eax, 0x24
        push ecx
        push eax
        call dword ptr [quat_to_euler_53d250]
        mov edx, dword ptr [esp + 0x20]
        mov eax, dword ptr [esp + 0x18]
        mov ecx, dword ptr [esp + 0x1c]
        add esp, 0x8
        mov dword ptr [esi + 0xd0], edx
        mov dword ptr [esi + 0xd4], eax
        mov dword ptr [esi + 0xd8], ecx
        mov dword ptr [esi + 0xdc], edx
    L_50fbd0:
        mov al, byte ptr [esi + 0x4]
        mov dword ptr [esi + 0x1c], edi
        test al, 0x20
        mov dword ptr [esi + 0x68], edi
        mov dword ptr [esi + 0x8], 0x1
        mov dword ptr [esi + 0x5c], edi
        mov dword ptr [esi + 0xe8], edi
        mov dword ptr [esi + 0xe4], edi
        jz L_50fbfc
        mov eax, dword ptr [ebp + 0x18]
        mov dword ptr [esi + 0xe4], eax
    L_50fbfc:
        fld dword ptr [esi + 0xe4]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 0x1
        jz L_50fc19
        mov dword ptr [esi + 0xe4], 0x40000000
    L_50fc19:
        mov al, byte ptr [esi + 0x4]
        push edi
        test al, 0x40
        jz L_50fc31
        mov ecx, dword ptr [esi + 0xf0]
        mov edx, dword ptr [ecx*4 + 0x589ef0]
        push edx
        jmp L_50fc36
    L_50fc31:
        push 0x57513c
    L_50fc36:
        push 0x12f
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x64], eax
        mov dword ptr [esi + 0xec], 0x3f99999a
        push ebp
        push esi
        call dword ptr [table70_collect_50fc80]
        add esp, 0x8
        test eax, eax
        jnz L_50fa06
        mov eax, dword ptr [esp + 0x7c]
        push edi
        push edi
        push 0x2
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_50fa06
    }
}
RE_HOOK(0x50f730, entry_f4_message_50f730, "83 ec 68 53 55 8b 6c 24 74");

// Nachrichtenfunktion des Tabelleneintrags 0x3d (eingetragen in text_51.cpp, table_register_3d_511b20), nur als
// Direktwert erreichbar. Ruft u. a. dropship_on_message_512180, crt_sscanf_54d6d9, bt_log, global_5b7f14_get; Texte
// "SGM_ST_SS_DROPSHIP_ENDGAME_S", "Export/Pows/DropshipEndSeq.p". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt
// und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x511db0
__declspec(naked) int __cdecl entry_3d_message_511db0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x144
        mov ecx, dword ptr [esp + 0x150]
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x154]
        push edi
        mov eax, dword ptr [esi + 0x2c]
        mov ebx, dword ptr [eax + 0x8]
        mov eax, ecx
        dec eax
        jz L_5120e0
        sub eax, 0xc13
        jz L_511e15
        mov eax, dword ptr [esp + 0x164]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], ecx
        mov ecx, dword ptr [esp + 0x174]
        mov dword ptr [edx + 0x4], eax
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x168]
        push edx
        push esi
        call dword ptr [dropship_on_message_512180]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x144
        ret
    L_511e15:
        mov edi, dword ptr [esp + 0x168]
        mov eax, dword ptr [edi + 0xc]
        cmp eax, 0xc
        jz L_5120b0
        cmp eax, 0xf
        jz L_511e5d
        mov edx, dword ptr [esp + 0x15c]
        sub esp, 0xc
        mov eax, esp
        push edx
        push esi
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x178]
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [eax + 0x8], edi
        call dword ptr [dropship_on_message_512180]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x144
        ret
    L_511e5d:
        mov ecx, dword ptr [edi + 0x18]
        lea eax, dword ptr [esp + 0x54]
        push eax
        push 0x56477c
        push ecx
        call dword ptr [crt_sscanf_54d6d9]
        xor edx, edx
        xor esi, esi
        mov dword ptr [ebx + 0x34], edx
        xor eax, eax
        mov dword ptr [ebx + 0x38], edx
        mov dword ptr [ebx + 0x54], esi
        mov dword ptr [ebx + 0x58], esi
        mov dword ptr [ebx + 0x64], 0x3f800000
        mov dword ptr [ebx + 0x78], eax
        lea ecx, dword ptr [esp + 0x60]
        mov dword ptr [ebx + 0x7c], eax
        push ecx
        mov dword ptr [ebx + 0x80], eax
        push 0x58a2ec
        mov dword ptr [ebx + 0x84], eax
        call dword ptr [bt_log]
        add esp, 0x14
        lea edx, dword ptr [esp + 0x54]
        push edx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_28_find_by_name_542750]
        mov ebp, dword ptr [esp + 0x16c]
        add esp, 0x8
        cmp eax, esi
        mov dword ptr [ebx + 0x14], eax
        jnz L_511f86
        lea eax, dword ptr [esp + 0x18]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x584b74
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov edx, dword ptr [esp + 0x28]
        lea esi, dword ptr [ebp + 0x44]
        mov ecx, 0x8
        lea edi, dword ptr [esp + 0x44]
        add esp, 0x10
        rep movsd
        lea ecx, dword ptr [esp + 0x34]
        push 0x0
        push ecx
        push 0x0
        push 0x0
        push edx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        add esp, 0x18
        mov dword ptr [ebx + 0x14], eax
        test eax, eax
        mov esi, 0x8000000
        jz L_511f2a
        or dword ptr [eax + 0xc], esi
    L_511f2a:
        mov eax, dword ptr [ebx + 0x14]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push 0x0
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [ebx + 0x14]
        lea ecx, dword ptr [esp + 0x70]
        push ecx
        push edx
        call dword ptr [set_name_field_148_542720]
        mov eax, dword ptr [ebx + 0x14]
        push eax
        push 0x58a2d0
        call dword ptr [bt_log]
        mov eax, dword ptr [ebx + 0x14]
        add esp, 0x2c
        mov ecx, dword ptr [eax + 0xc]
        or ecx, esi
        mov dword ptr [eax + 0xc], ecx
        mov ecx, dword ptr [ebx + 0x14]
        mov dword ptr [ecx + 0xcc], 0x41a00000
        mov dword ptr [ebx + 0xb4], 0x1
    L_511f86:
        mov eax, dword ptr [ebx + 0x14]
        lea edx, dword ptr [ebx + 0xb0]
        push 0x0
        push edx
        push eax
        call dword ptr [entry_find_or_create_511c10]
        mov eax, dword ptr [ebx + 0x70]
        add esp, 0xc
        test eax, eax
        jge L_511fc0
        mov eax, dword ptr [ebx + 0x74]
        test eax, eax
        jz L_511fc0
        mov ecx, dword ptr [ebx + 0x10]
        add ecx, 0x44
        push ecx
        push 0x2fb
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0x8
        mov dword ptr [ebx + 0x70], eax
    L_511fc0:
        mov esi, 0x58a178
        lea edi, dword ptr [ebx + 0x1c]
    L_511fc8:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [ebx + 0x14]
        push edx
        push eax
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [edi], eax
        add esi, 0x4
        add esp, 0x8
        add edi, 0x4
        cmp esi, 0x58a18c
        jc L_511fc8
        mov eax, dword ptr [ebx + 0x14]
        test eax, eax
        jz L_511ff7
        push ebx
        call dword ptr [call_5421a0_cb514010_513fe0]
        add esp, 0x4
    L_511ff7:
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [ebx + 0x30]
        push 0x1
        push edx
        mov esi, dword ptr [ecx + 0x8]
        push 0x561218
        call dword ptr [sub_402450]
        push eax
        call dword ptr [esi + 0x7c]
        add esp, 0x10
        lea esi, dword ptr [ebx + 0x5c]
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        push 0x1
        push esi
        push 0x561044
        mov edi, dword ptr [eax + 0x8]
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov dword ptr [esp + 0x20], 0x3f000000
        mov ecx, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x24], 0x3f000000
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x3c], ecx
        lea eax, dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x40], edx
        push 0x40000000
        lea ecx, dword ptr [esp + 0x24]
        push eax
        lea edx, dword ptr [esp + 0x34]
        push ecx
        mov ecx, dword ptr [esi]
        lea eax, dword ptr [esp + 0x40]
        push edx
        push eax
        push 0x668
        push ecx
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x48], 0x3f800000
        mov dword ptr [esp + 0x4c], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        mov esi, dword ptr [esp + 0x184]
        add esp, 0x2c
        mov dword ptr [ebx + 0x60], eax
        jmp L_512142
    L_5120b0:
        mov eax, dword ptr [edi + 0x18]
        lea edx, dword ptr [esp + 0x54]
        push edx
        push 0x56477c
        push eax
        call dword ptr [crt_sscanf_54d6d9]
        mov ebp, dword ptr [esp + 0x170]
        lea ecx, dword ptr [esp + 0x60]
        push ebp
        push ecx
        push 0xc19
        push esi
        call dword ptr [input_dispatch]
        add esp, 0x1c
        jmp L_512149
    L_5120e0:
        mov ebp, dword ptr [esp + 0x164]
        mov edx, dword ptr [esp + 0x168]
        mov dword ptr [ebx + 0xc], ebp
        push 0x10
        mov eax, dword ptr [edx]
        push 0x58a190
        push ebp
        mov dword ptr [ebx + 0x10], eax
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov edi, 0x1
        push edi
        push 0x0
        push edi
        push esi
        call dword ptr [timer_add_537610]
        add esp, 0x1c
        mov dword ptr [ebx], eax
        xor eax, eax
        mov dword ptr [ebx + 0x68], edi
        mov dword ptr [ebx + 0x6c], 0x3f666666
        mov dword ptr [ebx + 0x18], edi
        mov dword ptr [ebx + 0x70], 0xffffffff
        mov dword ptr [ebx + 0x74], edi
        mov dword ptr [ebx + 0x90], eax
        mov dword ptr [ebx + 0x94], esi
        mov dword ptr [ebx + 0xb4], eax
    L_512142:
        mov edi, dword ptr [esp + 0x168]
    L_512149:
        mov edx, dword ptr [esp + 0x160]
        mov eax, dword ptr [esp + 0x15c]
        sub esp, 0xc
        mov ecx, esp
        push eax
        push esi
        mov dword ptr [ecx], edx
        mov dword ptr [ecx + 0x4], ebp
        mov dword ptr [ecx + 0x8], edi
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x144
        ret
    }
}
RE_HOOK(0x511db0, entry_3d_message_511db0, "81 ec 44 01 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0xb8 (eingetragen in text_51.cpp, table_register_b8_514520), nur als
// Direktwert erreichbar. Ruft u. a. node_move_children_and_requeue_53f1f0, node_slot_release_20_516de0,
// node_release_492030, node_recycle_by_key_511d90; Texte "DS10ship_killed!", "Export/Pows/DS10.pow"; 1 Sprungtabelle
// als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe
// verglichen).
// FUNCTION: STTA 0x516620
__declspec(naked) int __cdecl entry_b8_message_516620(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0x38
        mov ecx, dword ptr [eax + 0x2c]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x4c]
        push esi
        mov esi, dword ptr [ecx + 0x8]
        cmp ebp, 0x216
        push edi
        ja L_516944
        jz L_51692b
        cmp ebp, 0x118
        ja L_5168ba
        jz L_5168b0
        mov eax, ebp
        dec eax
        jz L_5166eb
        dec eax
        jnz L_516d24
        lea edi, dword ptr [esi + 0x5c]
        mov ebx, 0x8
    L_516671:
        mov eax, dword ptr [edi]
        xor ebp, ebp
        cmp eax, ebp
        jz L_516682
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
    L_516682:
        add edi, 0x4
        dec ebx
        jnz L_516671
        xor edi, edi
    L_51668a:
        push edi
        push esi
        call dword ptr [node_slot_release_20_516de0]
        add esp, 0x8
        inc edi
        cmp edi, 0x2
        jc L_51668a
        mov eax, dword ptr [esi + 0x90]
        cmp eax, ebp
        jz L_5166b3
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x90], ebp
    L_5166b3:
        mov eax, dword ptr [esi + 0x4]
        cmp eax, ebp
        jz L_5166cc
        push eax
        call dword ptr [node_recycle_by_key_511d90]
        mov edx, dword ptr [esi + 0x4]
        push edx
        call dword ptr [spw_object_free_53f970]
        add esp, 0x8
    L_5166cc:
        push 0x58a5e4
        mov dword ptr [esi + 0x4], ebp
        mov dword ptr [esi + 0x88], ebp
        call dword ptr [bt_log]
        mov ebp, dword ptr [esp + 0x58]
        add esp, 0x4
        jmp L_516d24
    L_5166eb:
        xor eax, eax
        xor ebx, ebx
        mov dword ptr [esi + 0x20], eax
        lea edi, dword ptr [esi + 0x5c]
        mov dword ptr [esi + 0x24], eax
        mov ecx, 0x8
        mov dword ptr [esi + 0x40], ebx
        mov dword ptr [esi + 0x44], ebx
        mov dword ptr [esi + 0x4c], 0x3f800000
        mov dword ptr [esi + 0x90], ebx
        mov dword ptr [esi + 0x8c], ebx
        lea edx, dword ptr [esp + 0x10]
        rep stosd
        mov ecx, dword ptr [esp + 0x58]
        push 0x3f800000
        push edx
        mov dword ptr [esi], ecx
        call dword ptr [sub_402450]
        push eax
        push 0x5657dc
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x38]
        add esp, 0x10
        rep stosd
        mov eax, dword ptr [esp + 0x5c]
        push ebx
        add eax, 0x8
        mov dword ptr [esp + 0x38], ebx
        mov dword ptr [esp + 0x3c], ebx
        mov dword ptr [esp + 0x40], 0x3f800000
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x44], ebx
        mov dword ptr [esp + 0x2c], ecx
        lea ecx, dword ptr [esp + 0x2c]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x34], edx
        mov edx, dword ptr [esp + 0x18]
        mov eax, dword ptr [eax + 0x8]
        push ebx
        push ebx
        push edx
        mov dword ptr [esp + 0x44], eax
        mov dword ptr [esp + 0x58], 0x3f800000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        cmp eax, ebx
        jz L_5167bd
        mov dword ptr [eax + 0x8], edi
        push eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_push_back]
        add esp, 0x8
    L_5167bd:
        mov ecx, dword ptr [esp + 0x4c]
        push ebx
        push ebx
        push 0x216
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, ebx
        mov dword ptr [esi + 0x4], eax
        jz L_5167df
        or dword ptr [eax + 0xc], 0x8000000
    L_5167df:
        mov edx, dword ptr [esi + 0x4]
        push edx
        push 0x58a5c8
        call dword ptr [bt_log]
        lea ebp, dword ptr [esi + 0x8]
        add esp, 0x8
        mov edi, 0x58a420
        mov ebx, ebp
    L_5167fa:
        mov eax, dword ptr [edi]
        mov ecx, dword ptr [esi + 0x4]
        push eax
        push ecx
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [ebx], eax
        add edi, 0x4
        add esp, 0x8
        add ebx, 0x4
        cmp edi, 0x58a434
        jc L_5167fa
        mov edx, dword ptr [ebp]
        mov eax, dword ptr [esi + 0x4]
        push 0x0
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x1c
        mov dword ptr [esp + 0x10], esi
        xor edi, edi
        mov ebx, ebp
    L_51683e:
        mov edx, dword ptr [ebx]
        mov eax, dword ptr [esi + 0x4]
        lea ecx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x14], edi
        push ecx
        push 0x53f5c0
        push edx
        push 0x0
        push eax
        call dword ptr [event_insert_type_field_5421a0]
        add esp, 0x14
        inc edi
        add ebx, 0x4
        cmp edi, 0x5
        jc L_51683e
        mov edx, dword ptr [esi + 0x4]
        lea ecx, dword ptr [esi + 0x88]
        push 0x1
        push ecx
        push edx
        call dword ptr [entry_find_or_create_511c10]
        add esp, 0xc
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esi + 0x1c]
        push 0x1
        push ecx
        mov edi, dword ptr [eax + 0x8]
        push 0x561218
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov ebp, dword ptr [esp + 0x64]
        add esp, 0x10
        mov dword ptr [esi + 0x84], 0x3f800000
        jmp L_516d24
    L_5168b0:
        mov eax, dword ptr [esi]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x38
        ret
    L_5168ba:
        mov eax, ebp
        sub eax, 0x214
        jz L_5168fd
        dec eax
        jnz L_516d24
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
        mov eax, dword ptr [esi + 0x88]
        mov ecx, dword ptr [esi + 0x4]
        push eax
        push ecx
        call dword ptr [cast_vector_from_quat_4704a0]
        add esp, 0x8
        jmp L_516d24
    L_5168fd:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0xc8]
        test eax, eax
        jz L_516918
        push 0x0
        push 0x0
        push 0x1b
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_516918:
        mov eax, dword ptr [esi]
        mov eax, dword ptr [eax + 0xc4]
        add eax, 0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x38
        ret
    L_51692b:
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
        add esp, 0x38
        ret
    L_516944:
        cmp ebp, 0x266
        ja L_516998
        jz L_516979
        mov eax, ebp
        sub eax, 0x24f
        jz L_51696c
        dec eax
        jnz L_516d24
        lea eax, dword ptr [esi + 0x84]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x38
        ret
    L_51696c:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x38
        ret
    L_516979:
        mov eax, dword ptr [esi]
        mov edx, dword ptr [esp + 0x58]
        push 0x0
        push edx
        mov ecx, dword ptr [eax + 0xc8]
        push 0x15
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_516d24
    L_516998:
        cmp ebp, 0xc15
        jz L_516c97
        cmp ebp, 0x1c13
        jnz L_516d24
        xor ebx, ebx
        mov edi, 0x58a468
    L_5169b7:
        mov edx, dword ptr [edi]
        mov eax, dword ptr [esp + 0x58]
        push edx
        push eax
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_5169d7
        add edi, 0x8
        inc ebx
        cmp edi, 0x58a4e8
        jl L_5169b7
    L_5169d7:
        cmp ebx, 0x10
        jz L_516d24
        mov ebx, dword ptr [ebx*8 + 0x58a46c]
        cmp ebx, 0xc
        ja L_516d24
        cmp ebx, 0
        je L_5169f7
        cmp ebx, 1
        je L_516a16
        cmp ebx, 2
        je L_516a26
        cmp ebx, 3
        je L_516a3b
        cmp ebx, 4
        je L_516d24
        cmp ebx, 5
        je L_516d24
        cmp ebx, 6
        je L_516a6e
        cmp ebx, 7
        je L_516ab3
        cmp ebx, 8
        je L_516af8
        cmp ebx, 9
        je L_516b58
        cmp ebx, 10
        je L_516bf4
        cmp ebx, 11
        je L_516c25
        cmp ebx, 12
        je L_516c7f
        int 3  // Sprungtabelle 0x516d54 (13 Einträge), ebx vorher geprüft
    L_5169f7:
        mov ecx, dword ptr [esp + 0x4c]
        push 0x1
        push esi
        push ecx
        call dword ptr [node_slot_acquire_20_516d90]
        push 0x58a650
        call dword ptr [bt_log]
        add esp, 0x10
        jmp L_516d24
    L_516a16:
        push 0x1
        push esi
        call dword ptr [node_slot_release_20_516de0]
        add esp, 0x8
        jmp L_516d24
    L_516a26:
        mov edx, dword ptr [esp + 0x4c]
        push 0x0
        push esi
        push edx
        call dword ptr [node_slot_acquire_20_516d90]
        add esp, 0xc
        jmp L_516d24
    L_516a3b:
        push 0x0
        push esi
        call dword ptr [node_slot_release_20_516de0]
        add esp, 0x8
        add esi, 0x5c
        mov edi, 0x8
    L_516a4e:
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_516a5d
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
    L_516a5d:
        mov dword ptr [esi], 0x0
        add esi, 0x4
        dec edi
        jnz L_516a4e
        jmp L_516d24
    L_516a6e:
        mov eax, dword ptr [esi + 0x18]
        mov ecx, dword ptr [esi + 0x4]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x18]
        mov eax, dword ptr [esi + 0x4]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [esi + 0x4]
        add ecx, 0x18
        push ecx
        push 0x305
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
        jmp L_516d24
    L_516ab3:
        mov edx, dword ptr [esi + 0xc]
        mov eax, dword ptr [esi + 0x4]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0xc]
        mov edx, dword ptr [esi + 0x4]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x4]
        add eax, 0x18
        push eax
        push 0x306
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
        jmp L_516d24
    L_516af8:
        mov ecx, dword ptr [esi + 0x10]
        mov edx, dword ptr [esi + 0x4]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x10]
        mov ecx, dword ptr [esi + 0x4]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esi + 0x4]
        add edx, 0x18
        push edx
        push 0x308
        call dword ptr [sound_play_slot_plain_4f4870]
        mov eax, dword ptr [esi + 0x58]
        add esp, 0x30
        test eax, eax
        jl L_516d24
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0x58], 0xffffffff
        jmp L_516d24
    L_516b58:
        mov eax, dword ptr [esi + 0x14]
        mov ecx, dword ptr [esi + 0x4]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x14]
        mov eax, dword ptr [esi + 0x4]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x4]
        add esp, 0x20
        sub esp, 0x8
        fld dword ptr [eax + 0x20]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [eax + 0x1c]
        fstp qword ptr [esp]
        fld dword ptr [eax + 0x18]
        sub esp, 0x8
        fstp qword ptr [esp]
        push 0x58a630
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x4]
        lea ecx, dword ptr [esp + 0x38]
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        add eax, 0x24
        push edx
        push eax
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x3c], 0xbf800000
        mov dword ptr [esp + 0x40], 0x0
        call dword ptr [quat_rotate_vec3_53d050]
        mov ecx, dword ptr [esi + 0x4]
        add ecx, 0x18
        push ecx
        push 0x309
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x30
        jmp L_516d24
    L_516bf4:
        mov edx, dword ptr [esi + 0x8]
        mov eax, dword ptr [esi + 0x4]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x8]
        mov edx, dword ptr [esi + 0x4]
        push 0x0
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        jmp L_516d24
    L_516c25:
        mov eax, dword ptr [esi + 0x18]
        mov ecx, dword ptr [esi + 0x4]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x18]
        mov eax, dword ptr [esi + 0x4]
        push 0x0
        push 0x0
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov esi, dword ptr [esi + 0x4]
        add esp, 0x20
        sub esp, 0x8
        fld dword ptr [esi + 0x20]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [esi + 0x1c]
        fstp qword ptr [esp]
        fld dword ptr [esi + 0x18]
        sub esp, 0x8
        fstp qword ptr [esp]
        push 0x58a614
        call dword ptr [bt_log]
        add esp, 0x1c
        jmp L_516d24
    L_516c7f:
        mov ecx, dword ptr [esp + 0x4c]
        push 0x0
        push 0x0
        push 0x2
        push ecx
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_516d24
    L_516c97:
        mov edi, dword ptr [esp + 0x58]
        lea edx, dword ptr [esp + 0x1c]
        lea eax, dword ptr [esp + 0x10]
        push edx
        lea ecx, dword ptr [edi + 0x50]
        push eax
        push ecx
        mov dword ptr [esp + 0x1c], 0x0
        mov dword ptr [esp + 0x20], 0xbf800000
        mov dword ptr [esp + 0x24], 0x0
        call dword ptr [quat_rotate_vec3_53d050]
        mov eax, dword ptr [esi]
        lea edx, dword ptr [esp + 0x28]
        add edi, 0x44
        push edx
        mov ecx, dword ptr [eax + 0xc8]
        push edi
        push 0x14
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edi]
        add edx, 0x20
        add esp, 0x14
        sub esp, 0x8
        mov dword ptr [edx], eax
        mov ecx, dword ptr [edi + 0x4]
        sub esp, 0x8
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [edi + 0x8]
        mov dword ptr [edx + 0x8], eax
        mov esi, dword ptr [esi]
        fld dword ptr [esi + 0x28]
        mov ecx, dword ptr [esi + 0x10]
        fstp qword ptr [esp + 0x10]
        fld dword ptr [esi + 0x24]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [esi + 0x20]
        fstp qword ptr [esp]
        push ecx
        push 0x58a5f8
        call dword ptr [bt_log]
        add esp, 0x20
    L_516d24:
        mov eax, dword ptr [esp + 0x58]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x68]
        mov edx, esp
        mov dword ptr [edx], ebp
        mov dword ptr [edx + 0x4], eax
        mov eax, dword ptr [esp + 0x58]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x5c]
        push edx
        push eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x38
        ret
    }
}
RE_HOOK(0x516620, entry_b8_message_516620, "8b 44 24 04 83 ec 38");

// Nachrichtenfunktion des Tabelleneintrags 0xbb (eingetragen in text_51.cpp, table_register_bb_5173c0), nur als
// Direktwert erreichbar. Ruft u. a. fill_bytes_backward_5455a0, entries_resolve_type8_pairs_51ca70,
// obj_inner_get_14_18_51cb40, send_11a_49ad60; Texte "sprites/effects/thrusters2.p", "sprites/effects/fx_01.ppm"; 2
// Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen
// die Exe verglichen).
// FUNCTION: STTA 0x517430
__declspec(naked) int __cdecl entry_bb_message_517430(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x5c
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x68]
        push esi
        mov esi, dword ptr [esp + 0x74]
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        cmp esi, 0x214
        mov ebx, dword ptr [eax + 0x8]
        ja L_517831
        jz L_517823
        lea eax, dword ptr [esi - 0x1]
        cmp eax, 0xf
        ja L_517c70
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_517cb8]
        cmp ecx, 0
        je L_517472
        cmp ecx, 1
        je L_517580
        cmp ecx, 2
        je L_517626
        cmp ecx, 3
        je L_5177c7
        cmp ecx, 4
        je L_517c70
        int 3  // Sprungtabelle 0x517ca4 (5 Einträge), ecx vorher geprüft
    L_517472:
        xor esi, esi
        push 0x84
        push esi
        push ebx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esp + 0x88]
        mov edx, dword ptr [esp + 0x8c]
        mov dword ptr [ebx + 0x4], eax
        push 0xb
        mov ecx, dword ptr [edx]
        push 0x58a6a0
        push eax
        mov dword ptr [ebx + 0x8], ecx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov ecx, dword ptr [ebp + 0x14]
        lea edx, dword ptr [esp + 0x28]
        lea eax, dword ptr [esp + 0x88]
        push edx
        push eax
        push ecx
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov eax, dword ptr [esp + 0x94]
        push eax
        mov dword ptr [ebx + 0x28], eax
        call dword ptr [send_11a_49ad60]
        mov edx, dword ptr [ebx + 0x28]
        add esp, 0x28
        mov dword ptr [ebx + 0x2c], eax
        push edx
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_by_field40_164_4b03a0]
        add esp, 0x8
        cmp eax, esi
        jz L_5174e9
        or dword ptr [eax + 0x44], 0x8
    L_5174e9:
        xor eax, eax
        mov dword ptr [ebx + 0x70], esi
        mov dword ptr [ebx + 0x38], eax
        xor ecx, ecx
        mov dword ptr [ebx + 0x3c], eax
        mov dword ptr [ebx + 0x5c], esi
        mov dword ptr [ebx + 0x60], esi
        mov dword ptr [ebx + 0x6c], 0x3f800000
        mov dword ptr [ebx + 0x74], ecx
        mov dword ptr [ebx + 0x78], ecx
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [ebx + 0x40]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x561218
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        add esp, 0x10
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [ebx + 0x64]
        push 0x1
        push edx
        mov edi, dword ptr [ecx + 0x8]
        push 0x561044
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        push 0x1
        push esi
        push 0x1
        push ebp
        mov dword ptr [ebx + 0x34], 0xffffffff
        call dword ptr [timer_add_537610]
        mov dword ptr [ebx], eax
        mov eax, dword ptr [esp + 0xa0]
        mov ecx, dword ptr [eax]
        push ecx
        push 0x58a7cc
        push 0xc19
        push ebp
        call dword ptr [input_dispatch]
        add esp, 0x30
        jmp L_517c6c
    L_517580:
        mov eax, dword ptr [ebx + 0x34]
        xor ebp, ebp
        cmp eax, ebp
        jl L_517599
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [ebx + 0x34], 0xffffffff
    L_517599:
        lea esi, dword ptr [ebx + 0x74]
        mov edi, 0x2
    L_5175a1:
        mov eax, dword ptr [esi]
        cmp eax, ebp
        jz L_5175b0
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
    L_5175b0:
        add esi, 0x4
        dec edi
        jnz L_5175a1
        xor esi, esi
    L_5175b8:
        push esi
        push ebx
        call dword ptr [node_slot_release_38_clear_70_518cb0]
        add esp, 0x8
        inc esi
        cmp esi, 0x2
        jc L_5175b8
        mov edx, dword ptr [ebx + 0x28]
        push ebp
        push edx
        push 0x721
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [ebx]
        add esp, 0x10
        cmp eax, ebp
        jz L_5175f1
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [ebx], ebp
    L_5175f1:
        mov eax, dword ptr [ebx + 0xc]
        cmp eax, ebp
        jz L_51760a
        push eax
        call dword ptr [node_recycle_by_key_511d90]
        mov eax, dword ptr [ebx + 0xc]
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x8
    L_51760a:
        push 0x589ecc
        mov dword ptr [ebx + 0xc], ebp
        mov dword ptr [ebx + 0x30], ebp
        call dword ptr [bt_log]
        mov ebp, dword ptr [esp + 0x74]
        add esp, 0x4
        jmp L_517c6c
    L_517626:
        test byte ptr [ebx + 0x24], 0x1
        jz L_5176b6
        mov ecx, dword ptr [ebx + 0x28]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        mov dword ptr [ebx + 0x2c], eax
        test eax, eax
        jz L_5176b6
        mov edx, dword ptr [ebx + 0xc]
        mov eax, dword ptr [eax + 0xcc]
        add edx, 0x18
        push 0x0
        push 0x0
        push 0x216
        mov esi, dword ptr [edx]
        push eax
        mov edi, dword ptr [edx + 0x4]
        mov ebp, dword ptr [edx + 0x8]
        call dword ptr [input_dispatch]
        mov edx, dword ptr [eax + 0xc]
        add eax, 0x18
        or edx, 0x40
        add esp, 0x10
        mov dword ptr [eax - 0xc], edx
        mov dword ptr [eax], esi
        mov dword ptr [eax + 0x4], edi
        mov dword ptr [eax + 0x8], ebp
        mov eax, dword ptr [ebx + 0x2c]
        mov ecx, dword ptr [eax + 0x18]
        and ecx, 0xfbffffff
        mov dword ptr [eax + 0x18], ecx
        mov ecx, dword ptr [ebx + 0x2c]
        add ecx, 0x20
        mov dword ptr [ecx], esi
        mov dword ptr [ecx + 0x4], edi
        mov dword ptr [ecx + 0x8], ebp
        mov edx, dword ptr [ebx + 0x2c]
        mov eax, dword ptr [edx + 0xc4]
        add eax, 0x1c
        mov dword ptr [eax], esi
        mov esi, dword ptr [esp + 0x78]
        mov dword ptr [eax + 0x4], edi
        mov dword ptr [eax + 0x8], ebp
        mov ebp, dword ptr [esp + 0x70]
    L_5176b6:
        mov ecx, dword ptr [ebx + 0x30]
        mov edx, dword ptr [ebx + 0xc]
        push ecx
        push edx
        call dword ptr [cast_vector_from_quat_4704a0]
        mov eax, dword ptr [ebx + 0xc]
        add esp, 0x8
        test eax, eax
        jz L_517c70
        lea ecx, dword ptr [esp + 0x70]
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        mov ecx, dword ptr ds:[0x58a678]
        push edx
        push ecx
        push eax
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jnz L_5176fb
        mov dword ptr [ebx + 0x6c], 0x3f800000
        jmp L_517c70
    L_5176fb:
        mov edx, dword ptr [esp + 0x5c]
        mov eax, dword ptr [esp + 0x60]
        mov ecx, dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x14], edx
        mov dword ptr [esp + 0x20], edx
        lea edx, dword ptr [esp + 0x20]
        push edx
        mov dword ptr [esp + 0x1c], eax
        mov dword ptr [esp + 0x20], ecx
        mov dword ptr [esp + 0x28], eax
        mov dword ptr [esp + 0x2c], ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [grid_tri_height_544540]
        add esp, 0x8
        test eax, eax
        jnz L_51773d
        mov dword ptr [ebx + 0x6c], 0x3f800000
    L_51773d:
        fld dword ptr [esp + 0x1c]
        fsub dword ptr [esp + 0x28]
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_517754
        fchs
    L_517754:
        fcom dword ptr ds:[0x55c3b0]
        fnstsw ax
        test ah, 0x1
        jz L_517772
        fsub dword ptr ds:[0x55c30c]
        fmul dword ptr ds:[0x55c418]
        fstp dword ptr [ebx + 0x6c]
        jmp L_517774
    L_517772:
        fstp st
    L_517774:
        cmp dword ptr [ebx + 0x70], 0x1
        jnz L_517c70
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [ebx + 0x68]
        fst dword ptr [ebx + 0x68]
        fcomp dword ptr ds:[0x55c424]
        fnstsw ax
        test ah, 0x41
        jnz L_517c70
        mov eax, dword ptr [ebx + 0x34]
        mov dword ptr [ebx + 0x68], 0x0
        cmp eax, -0x1
        jnz L_517c70
        lea eax, dword ptr [esp + 0x14]
        push eax
        push 0x301
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov dword ptr [ebx + 0x34], eax
        jmp L_517c70
    L_5177c7:
        mov eax, dword ptr [ebx + 0xc]
        test eax, eax
        jz L_517c70
        mov ecx, dword ptr [esp + 0x7c]
        mov eax, dword ptr [ecx + 0x10]
        sub eax, 0x0
        jz L_517803
        dec eax
        jnz L_517c70
        mov eax, dword ptr [ebx + 0x3c]
        test eax, eax
        jz L_517c70
        push 0x1
        mov edx, ecx
        push ebx
        push edx
        call dword ptr [thrusters_update_517d00]
        add esp, 0xc
        jmp L_517c70
    L_517803:
        mov eax, dword ptr [ebx + 0x38]
        test eax, eax
        jz L_517c70
        mov eax, dword ptr [esp + 0x7c]
        push 0x0
        push ebx
        push eax
        call dword ptr [thrusters_update_517d00]
        add esp, 0xc
        jmp L_517c70
    L_517823:
        mov eax, dword ptr [ebx + 0xc]
        add eax, 0x18
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    L_517831:
        cmp esi, 0xc14
        ja L_517b85
        jz L_517893
        cmp esi, 0x216
        jz L_517888
        cmp esi, 0xc13
        jnz L_517c70
        mov ecx, dword ptr [ebx + 0x4]
        push 0x58a7bc
        push ecx
        call dword ptr [table_entry_by_name_51bb70]
        mov ecx, dword ptr [eax + 0x40]
        push 0x0
        push 0x0
        and ecx, 0xfffffffb
        push 0x2
        push ebp
        mov dword ptr [eax + 0x40], ecx
        mov dword ptr [eax + 0x90], 0x0
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x18
        jmp L_517c70
    L_517888:
        mov eax, dword ptr [ebx + 0xc]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    L_517893:
        mov edi, dword ptr [esp + 0x80]
        mov eax, dword ptr [edi + 0xc]
        cmp eax, 0xa
        ja L_517b6f
        cmp eax, 0
        je L_517912
        cmp eax, 1
        je L_517943
        cmp eax, 2
        je L_517977
        cmp eax, 3
        je L_5179ab
        cmp eax, 4
        je L_517a9b
        cmp eax, 5
        je L_517acf
        cmp eax, 6
        je L_517ae3
        cmp eax, 7
        je L_5178ad
        cmp eax, 8
        je L_5178be
        cmp eax, 9
        je L_5178ce
        cmp eax, 10
        je L_5178df
        int 3  // Sprungtabelle 0x517cc8 (11 Einträge), eax vorher geprüft
    L_5178ad:
        push 0x1
        push ebx
        push ebp
        call dword ptr [node_slot_acquire_38_518c40]
        add esp, 0xc
        jmp L_517b6f
    L_5178be:
        push 0x1
        push ebx
        call dword ptr [node_slot_release_38_clear_70_518cb0]
        add esp, 0x8
        jmp L_517b6f
    L_5178ce:
        push 0x0
        push ebx
        push ebp
        call dword ptr [node_slot_acquire_38_518c40]
        add esp, 0xc
        jmp L_517b6f
    L_5178df:
        push 0x0
        push ebx
        call dword ptr [node_slot_release_38_clear_70_518cb0]
        add esp, 0x8
        add ebx, 0x74
        mov esi, 0x2
    L_5178f2:
        mov eax, dword ptr [ebx]
        test eax, eax
        jz L_517901
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
    L_517901:
        mov dword ptr [ebx], 0x0
        add ebx, 0x4
        dec esi
        jnz L_5178f2
        jmp L_517b6b
    L_517912:
        mov edx, dword ptr [ebx + 0x10]
        mov eax, dword ptr [ebx + 0xc]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [ebx + 0x10]
        mov edx, dword ptr [ebx + 0xc]
        push 0x0
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        jmp L_517b6f
    L_517943:
        mov eax, dword ptr [ebx + 0x14]
        mov ecx, dword ptr [ebx + 0xc]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [ebx + 0x14]
        mov eax, dword ptr [ebx + 0xc]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        jmp L_517b6f
    L_517977:
        mov ecx, dword ptr [ebx + 0x18]
        mov edx, dword ptr [ebx + 0xc]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [ebx + 0x18]
        mov ecx, dword ptr [ebx + 0xc]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        jmp L_517b6f
    L_5179ab:
        mov edx, dword ptr [ebx + 0x1c]
        mov eax, dword ptr [ebx + 0xc]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [ebx + 0x1c]
        mov edx, dword ptr [ebx + 0xc]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [ebx + 0x28]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x2c
        mov dword ptr [ebx + 0x2c], eax
        test eax, eax
        push 0x0
        jz L_517a4f
        mov ecx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x216
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_517a0a
        or dword ptr [eax + 0xc], 0x40
    L_517a0a:
        mov eax, dword ptr [ebx + 0x2c]
        mov edx, dword ptr [eax + 0x18]
        and edx, 0xef1fffff
        mov dword ptr [eax + 0x18], edx
        mov edx, dword ptr [ebx + 0x2c]
        mov ecx, dword ptr [ebx + 0x28]
        mov eax, dword ptr [edx + 0x1c]
        push eax
        push ecx
        push 0x920
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebx + 0x2c]
        add esp, 0x10
        mov eax, dword ptr [edx + 0xcc]
        test eax, eax
        jz L_517a66
        push 0x0
        push 0x0
        push 0x23a
        jmp L_517a5d
    L_517a4f:
        mov eax, dword ptr [ebx + 0x28]
        push eax
        push 0x920
        call dword ptr [global_5b7ec8_get]
    L_517a5d:
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_517a66:
        push 0x0
        push 0x0
        push 0x62c
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [ebx + 0x28]
        add esp, 0x10
        push 0x0
        push ecx
        push 0x721
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_517b6f
    L_517a9b:
        mov edx, dword ptr [ebx + 0x20]
        mov eax, dword ptr [ebx + 0xc]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [ebx + 0x20]
        mov edx, dword ptr [ebx + 0xc]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        jmp L_517b6f
    L_517acf:
        push 0x0
        push 0x0
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_517b6f
    L_517ae3:
        mov edx, dword ptr [ebx + 0x24]
        mov eax, dword ptr [ebx + 0x28]
        or edx, 0x1
        push eax
        mov dword ptr [ebx + 0x24], edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        mov dword ptr [ebx + 0x2c], eax
        test eax, eax
        jz L_517b6f
        mov ecx, dword ptr [ebx + 0x4]
        push 0x58a7bc
        push ecx
        call dword ptr [table_entry_by_name_51bb70]
        mov edx, dword ptr [ebx + 0x8]
        mov esi, eax
        mov eax, dword ptr [ebx + 0x2c]
        add edx, 0x44
        push 0x0
        push edx
        mov ecx, dword ptr [eax + 0xc8]
        push 0x13
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x40]
        add esp, 0x10
        and edx, 0xfffffffc
        sub esp, 0x8
        or edx, 0x4
        sub esp, 0x8
        mov dword ptr [esi + 0x40], edx
        mov eax, dword ptr [ebx + 0x2c]
        mov dword ptr [esi + 0x90], eax
        mov ebx, dword ptr [ebx + 0x2c]
        fld dword ptr [ebx + 0x28]
        fstp qword ptr [esp + 0x10]
        fld dword ptr [ebx + 0x24]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [ebx + 0x20]
        fstp qword ptr [esp]
        push 0x58a790
        call dword ptr [bt_log]
        add esp, 0x1c
    L_517b6b:
        mov esi, dword ptr [esp + 0x78]
    L_517b6f:
        mov ecx, dword ptr [edi + 0x18]
        push ecx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_517c70
    L_517b85:
        cmp esi, 0xc19
        jnz L_517c70
        lea edx, dword ptr [esp + 0x70]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56de10
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov eax, dword ptr [esp + 0x90]
        mov edx, dword ptr [esp + 0x80]
        mov ecx, 0x8
        lea edi, dword ptr [esp + 0x3c]
        lea esi, dword ptr [eax + 0x44]
        add esp, 0x10
        rep movsd
        lea ecx, dword ptr [esp + 0x2c]
        push 0x0
        push ecx
        push 0x0
        push 0x0
        push edx
        mov dword ptr [esp + 0x5c], 0x3f800000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        add esp, 0x18
        mov dword ptr [ebx + 0xc], eax
        mov esi, 0x58a68c
        lea edi, dword ptr [ebx + 0x10]
    L_517bf7:
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [ebx + 0xc]
        push eax
        push ecx
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [edi], eax
        add esi, 0x4
        add esp, 0x8
        add edi, 0x4
        cmp esi, 0x58a6a0
        jc L_517bf7
        mov edx, dword ptr [ebx + 0xc]
        push 0x0
        push 0x0
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [ebx + 0xc]
        push 0x0
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push 0x0
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [esp + 0xa4]
        mov edx, dword ptr [ebx + 0xc]
        push ecx
        push edx
        call dword ptr [set_name_field_148_542720]
        mov eax, dword ptr [ebx + 0xc]
        push eax
        push 0x58a770
        call dword ptr [bt_log]
        mov edx, dword ptr [ebx + 0xc]
        lea ecx, dword ptr [ebx + 0x30]
        push 0x3
        push ecx
        push edx
        call dword ptr [entry_find_or_create_511c10]
        add esp, 0x44
    L_517c6c:
        mov esi, dword ptr [esp + 0x78]
    L_517c70:
        mov ecx, dword ptr [esp + 0x7c]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x8c]
        mov eax, esp
        mov dword ptr [eax], esi
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x80]
        push eax
        push ebp
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    }
}
RE_HOOK(0x517430, entry_bb_message_517430, "83 ec 5c 53 55 8b 6c 24 68");
