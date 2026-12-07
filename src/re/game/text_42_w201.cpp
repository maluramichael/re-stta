// Nachbauten aus dem Adressbereich 0x420000 bis 0x42ffff (Welle 20, Paket 1, große Funktionen), Beleg ghidra/dump.py
// <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include "switch_tables.h"

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

auto* const field3c_in_10_14 = re::orig<int __cdecl(void*)>(0x41fc40);
auto* const sample_stop_4f4c70 = re::orig<int __cdecl(int)>(0x4f4c70);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const list_free_all = re::orig<int __cdecl(void* list)>(0x53bf50);
auto* const find_entry_containing_point_488dc0 = re::orig<void* __cdecl(void*, int)>(0x488dc0);
auto* const rzone_table_update_4f2b10 = re::orig<void __cdecl(void*, void*, int)>(0x4f2b10);
auto* const flag7c_bit8_update_49eb90 = re::orig<int __cdecl(void*, int)>(0x49eb90);
auto* const flag7c_bit10_update_49ebc0 = re::orig<int __cdecl(void*, int)>(0x49ebc0);
auto* const move_value_42b260 = re::orig<void __cdecl(void*)>(0x42b260);
auto* const list_rotate_last_to_front_49b080 = re::orig<void* __cdecl(void* p)>(0x49b080);
auto* const set_flag8_unless_12a_49b110 = re::orig<int __cdecl(void* p)>(0x49b110);
auto* const fill_bytes_backward_5455a0 = re::orig<void* __cdecl(void*, int, int)>(0x5455a0);
auto* const entry_add_front_49b0c0 = re::orig<int __cdecl(void* a, const uint32_t* src)>(0x49b0c0);
auto* const list_find_last_8_49af90 = re::orig<int __cdecl(int, int)>(0x49af90);
auto* const list_first = re::orig<void* __cdecl(void* list)>(0x53c140);
auto* const list_next = re::orig<void* __cdecl(void* list, void* node)>(0x53bf90);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const wounded_pow_load_42bef0 = re::orig<int __cdecl(void* p1, int* p2, int p3)>(0x42bef0);
auto* const wound_events_init_42bfd0 = re::orig<int __cdecl(void* p1, void* p2)>(0x42bfd0);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const dispatch_12a_pop_until_49b020 = re::orig<int __cdecl(void*)>(0x49b020);
auto* const entry_remove_by_value_49af40 = re::orig<int __cdecl(void* a, int x)>(0x49af40);
auto* const reset_state_424f30 = re::orig<int __cdecl(void* p)>(0x424f30);
auto* const table_entry_at_423040 = re::orig<int __cdecl(void* p, int off)>(0x423040);
auto* const global_5b7ec4_get = re::orig<void* __cdecl()>(0x4f0020);
auto* const entry_state_collect_42dc10 = re::orig<int __cdecl(void* p, void* q)>(0x42dc10);
auto* const scale_55c4a0 = re::orig<float __cdecl(float v)>(0x42c0b0);
auto* const field16c_add_49b8d0 = re::orig<int __cdecl(void* p, int v)>(0x49b8d0);
auto* const list_find_by_1c_42e010 = re::orig<void* __cdecl(void* p, int v)>(0x42e010);
auto* const list_has_entries_42e310 = re::orig<int __cdecl(void* p)>(0x42e310);
auto* const list_first_atd0_423c80 = re::orig<void* __cdecl(int)>(0x423c80);
auto* const list_select_next_423a40 = re::orig<void* __cdecl(void* p)>(0x423a40);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const global_5b7b3c_get = re::orig<int __cdecl()>(0x4b08d0);
auto* const range_flag_update_4235f0 =
    re::orig<int __cdecl(void* p1, const float* p2, int p3, int p4, int p5, int p6)>(0x4235f0);
auto* const list_last_or_dispatch_12a_49ae40 = re::orig<int __cdecl(int)>(0x49ae40);
auto* const entry_add_back_49ae70 = re::orig<int __cdecl(void* a, const uint32_t* src)>(0x49ae70);
auto* const list_entry_insert_49aec0 = re::orig<void* __cdecl(void* owner, const void* src, int pos)>(0x49aec0);
auto* const mode_value_42e260 = re::orig<int __cdecl(void* p, int id, int c)>(0x42e260);
auto* const entry_count_by_id_42be30 = re::orig<int __cdecl(int* p, int id)>(0x42be30);
auto* const list_find_by_id_423880 = re::orig<void* __cdecl(void* obj, int id, int mode)>(0x423880);
auto* const list_find_first_not_in_set_4238d0 = re::orig<void* __cdecl(void* obj, int id)>(0x4238d0);
auto* const first_of_list_i_49b550 = re::orig<int __cdecl(int)>(0x49b550);
auto* const entry_id_in_list_42e1d0 = re::orig<int __cdecl(void* p)>(0x42e1d0);
auto* const dispatch_248_entries_42b3f0 = re::orig<int __cdecl(void* p, int flags, int key)>(0x42b3f0);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const unit_state_sound_421ec0 = re::orig<int __cdecl(void*, int)>(0x421ec0);
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);  // Argument in ST0, Ergebnis in EDX:EAX
auto* const dispatch_23d_repeat_49b590 = re::orig<int __cdecl(int, int, int)>(0x49b590);
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const slot_by_field40_from_24_4b03e0 = re::orig<int __cdecl(int, int)>(0x4b03e0);
auto* const last_not_minus1_of3_at48_4aea90 = re::orig<int __cdecl(int)>(0x4aea90);
auto* const unit_type_entry = re::orig<char** __cdecl(int)>(0x49b770);
auto* const row_slot_set_4b1180 = re::orig<int __cdecl(int, int, int)>(0x4b1180);
auto* const entity_reset_42cbc0 = re::orig<int __cdecl(void* p)>(0x42cbc0);
auto* const dispatch_113_49ade0 = re::orig<int __cdecl(int, int)>(0x49ade0);
auto* const unit_voice_event_42c190 = re::orig<int __cdecl(int* p)>(0x42c190);
auto* const id_node_not_flagged_41fbd0 = re::orig<int __cdecl(int id, int p2)>(0x41fbd0);
auto* const vec_accum_clamp_4a66f0 = re::orig<void __cdecl(float*, const float*, float, float, float)>(0x4a66f0);
auto* const list_node_add_33_4a0630 = re::orig<void* __cdecl(void*, int, int, uint32_t)>(0x4a0630);
auto* const list_entry_delete_496ef0 = re::orig<int __cdecl(int)>(0x496ef0);
auto* const entity_create_7b_41fc80 = re::orig<int __cdecl(int, void* p2)>(0x41fc80);
auto* const yaw_sincos_set_420980 = re::orig<void* __cdecl(void*, void*)>(0x420980);
auto* const spw_list_set_fields_5404a0 =
    re::orig<int __cdecl(uint8_t* p, uint32_t* list, uint32_t a, uint32_t b, int d, int f)>(0x5404a0);
auto* const spw_set_slot_speed = re::orig<int __cdecl(void*, uint32_t, float)>(0x540300);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
}  // namespace

// Nachrichtenfunktion einer Einheit (Daten in self+0x2c -> +0x8): verzweigt nach msg (Vergleichskette und vier
// Sprungtabellen, hier als cmp/je-Ketten), u. a. Verwundung (0x42bef0, 0x42bfd0), Sprachereignis 0x42c190, Listen
// self+0x30/+0xd0/+0xe8; unbehandelte Nachrichten gehen an 0x538140. Rückgabe: EAX wie im Original. Ablauf als naked
// asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix, call über Zeiger
// und Sprungtabellen als cmp/je-Kette).
// FUNCTION: STTA 0x427ad0
__declspec(naked) int __cdecl unit_message_427ad0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*p1*/,
                                                  void* /*p2*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0x50
        mov ecx, dword ptr [eax + 0x2c]
        push ebx
        mov ebx, dword ptr [esp + 0x64]
        push ebp
        mov ebp, dword ptr [ecx + 0x8]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x6c]
        cmp edi, 0x24c
        ja L_4287fe
        cmp edi, 0x24c
        jz L_4287d3
        cmp edi, 0x232
        ja L_42822b
        jz L_427ea6
        cmp edi, 0x226
        ja L_427cae
        jz L_427ca3
        cmp edi, 0x223
        ja L_427bf8
        jz L_427be3
        mov eax, edi
        sub eax, 0x2
        jz L_427b7e
        sub eax, 0x21b
        jz L_427b59
        sub eax, 0x5
        jnz L_42959f
        mov dword ptr [ebp + 0x204], ebx
        jmp L_4295a7
    L_427b59:
        push ebp
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        test eax, eax
        jnz L_4287c6
        test byte ptr [ebp + 0x28], 0x1
        jnz L_4287c6
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_427b7e:
        mov eax, dword ptr [ebp + 0xdc]
        cmp eax, -0x1
        jz L_427b9c
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [ebp + 0xdc], 0xffffffff
    L_427b9c:
        mov edx, dword ptr [esp + 0x64]
        xor esi, esi
        push esi
        push esi
        push 0x419
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr ds:[0x5b1c08]
        add esp, 0x10
        cmp eax, esi
        jz L_427bc1
        mov dword ptr ds:[0x5b1c08], esi
    L_427bc1:
        cmp dword ptr ds:[0x5b1c0c], esi
        jz L_427bcf
        mov dword ptr ds:[0x5b1c0c], esi
    L_427bcf:
        add ebp, 0x1f0
        push ebp
        call dword ptr [list_free_all]
        add esp, 0x4
        jmp L_4295a7
    L_427be3:
        mov eax, dword ptr [esp + 0x74]
        mov dword ptr [ebp + 0x1fc], ebx
        mov dword ptr [ebp + 0x200], eax
        jmp L_4295a7
    L_427bf8:
        mov eax, edi
        sub eax, 0x224
        jz L_427c98
        dec eax
        jnz L_42959f
        mov dword ptr [ebp + 0x7c], ebx
        mov eax, dword ptr [ebp]
        test ebx, ebx
        jz L_427c57
        mov ecx, dword ptr [eax + 0x18]
        mov esi, 0x1000000
        test ecx, esi
        jnz L_42959f
        mov ecx, dword ptr ds:[0x5d20fc]
        add eax, 0x20
        push eax
        push ecx
        call dword ptr [find_entry_containing_point_488dc0]
        add esp, 0x8
        test eax, eax
        jz L_427c4c
        mov edx, dword ptr [ebp]
        push 0x0
        push edx
        push eax
        call dword ptr [rzone_table_update_4f2b10]
        add esp, 0xc
    L_427c4c:
        mov ebp, dword ptr [ebp]
        or dword ptr [ebp + 0x18], esi
        jmp L_4295a7
    L_427c57:
        test dword ptr [eax + 0x18], 0x1000000
        jz L_42959f
        add eax, 0x20
        push eax
        mov eax, dword ptr ds:[0x5d20fc]
        push eax
        call dword ptr [find_entry_containing_point_488dc0]
        add esp, 0x8
        test eax, eax
        jz L_427c89
        mov ecx, dword ptr [ebp]
        push 0x1
        push ecx
        push eax
        call dword ptr [rzone_table_update_4f2b10]
        add esp, 0xc
    L_427c89:
        mov ebp, dword ptr [ebp]
        and dword ptr [ebp + 0x18], 0xfeffffff
        jmp L_4295a7
    L_427c98:
        mov dword ptr [ebp + 0x208], ebx
        jmp L_4295a7
    L_427ca3:
        mov dword ptr [ebp + 0x228], ebx
        jmp L_4295a7
    L_427cae:
        lea eax, dword ptr [edi - 0x227]
        cmp eax, 0x9
        ja L_42959f
        cmp eax, 0
        je L_427cc4
        cmp eax, 1
        je L_427cfa
        cmp eax, 2
        je L_427dd6
        cmp eax, 3
        je L_427da8
        cmp eax, 4
        je L_427dbd
        cmp eax, 5
        je L_42959f
        cmp eax, 6
        je L_42959f
        cmp eax, 7
        je L_42959f
        cmp eax, 8
        je L_42959f
        cmp eax, 9
        je L_427de4
        int 3  // Sprungtabelle dword ptr [EAX*0x4 + 0x4295d8] (10 Einträge), vorher geprüft
    L_427cc4:
        test ebx, ebx
        jz L_42959f
        mov esi, dword ptr [esp + 0x74]
        test esi, esi
        jbe L_427cef
        mov eax, ebx
        lea ecx, dword ptr [ebp + 0x22c]
        mov edx, esi
    L_427cde:
        mov edi, dword ptr [eax]
        add eax, 0x4
        mov dword ptr [ecx], edi
        add ecx, 0x4
        dec edx
        jnz L_427cde
        mov edi, dword ptr [esp + 0x6c]
    L_427cef:
        mov dword ptr [ebp + 0x24c], esi
        jmp L_4295a7
    L_427cfa:
        mov edx, dword ptr [ebp]
        push 0x0
        push 0x0
        push 0x216
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_42959f
        mov ecx, dword ptr [eax + 0xc]
        test ebx, ebx
        jnz L_427d66
        or ecx, 0x240
        push 0x0
        mov dword ptr [eax + 0xc], ecx
        mov eax, dword ptr [ebp]
        mov esi, dword ptr [eax + 0x18]
        and esi, 0xf7ffffff
        mov dword ptr [eax + 0x18], esi
        mov ecx, dword ptr [ebp]
        mov edx, dword ptr [ecx + 0xc4]
        push edx
        call dword ptr [flag7c_bit8_update_49eb90]
        mov eax, dword ptr [ebp]
        push 0x0
        mov ecx, dword ptr [eax + 0xc4]
        push ecx
        call dword ptr [flag7c_bit10_update_49ebc0]
        add esp, 0x10
        jmp L_4295a7
    L_427d66:
        and ecx, 0xfffffdbf
        push 0x1
        mov dword ptr [eax + 0xc], ecx
        mov eax, dword ptr [ebp]
        mov esi, dword ptr [eax + 0x18]
        or esi, 0x8000000
        mov dword ptr [eax + 0x18], esi
        mov edx, dword ptr [ebp]
        mov eax, dword ptr [edx + 0xc4]
        push eax
        call dword ptr [flag7c_bit8_update_49eb90]
        mov ecx, dword ptr [ebp]
        push 0x1
        mov edx, dword ptr [ecx + 0xc4]
        push edx
        call dword ptr [flag7c_bit10_update_49ebc0]
        add esp, 0x10
        jmp L_4295a7
    L_427da8:
        mov eax, dword ptr [ebp + 0x20c]
        inc eax
        mov dword ptr [ebp + 0x20c], eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_427dbd:
        mov eax, dword ptr [ebp + 0x20c]
        dec eax
        mov dword ptr [ebp + 0x20c], eax
        jns L_427dd6
        mov dword ptr [ebp + 0x20c], 0x0
    L_427dd6:
        mov eax, dword ptr [ebp + 0x20c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_427de4:
        mov eax, dword ptr [ebp + 0x3c]
        cmp eax, 0x8
        jz L_42959f
        cmp eax, 0x9
        jz L_42959f
        cmp eax, 0xf
        jz L_42959f
        test byte ptr [ebp + 0x28], 0x10
        jnz L_42959f
        mov eax, dword ptr [ebp + 0x64]
        and eax, 0x3
        cmp eax, 0x2
        jc L_427e25
        cmp eax, 0x3
        ja L_427e25
        push ebp
        call dword ptr [move_value_42b260]
        add esp, 0x4
    L_427e25:
        mov eax, dword ptr [ebp]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        xor esi, esi
        add esp, 0x4
        cmp eax, esi
        jz L_427e40
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_427e40:
        push 0x30
        lea ecx, dword ptr [esp + 0x24]
        push esi
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [ebp]
        lea edx, dword ptr [esp + 0x2c]
        push edx
        push eax
        mov dword ptr [esp + 0x34], 0x15
        mov dword ptr [esp + 0x38], ebx
        call dword ptr [entry_add_front_49b0c0]
        mov edx, dword ptr [ebp + 0x2c]
        mov ecx, dword ptr [ebp]
        or dl, 0x80
        mov dword ptr [ebp + 0xe8], esi
        mov dword ptr [ebp + 0xc4], esi
        mov dword ptr [ebp + 0xc0], esi
        mov dword ptr [ebp + 0x1bc], esi
        mov dword ptr [ebp + 0x2c], edx
        mov dword ptr [ebp + 0x6c], esi
        mov edx, dword ptr [ecx + 0xc8]
        push esi
        push esi
        push 0x17
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x24
        jmp L_4295a7
    L_427ea6:
        xor edi, edi
        cmp ebx, edi
        jnz L_42959f
        mov eax, dword ptr [ebp]
        push 0x16
        push eax
        mov dword ptr [esp + 0x18], edi
        xor ebx, ebx
        call dword ptr [list_find_last_8_49af90]
        mov ecx, dword ptr [esp + 0x7c]
        add esp, 0x8
        cmp ecx, edi
        jz L_427ef6
        cmp eax, edi
        jnz L_4287c6
        mov ebx, 0x1
    L_427ed9:
        mov ecx, dword ptr [ebp]
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, edi
        jnz L_427f19
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_427ef6:
        cmp eax, edi
        jnz L_427f07
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_427f07:
        cmp dword ptr [eax + 0x10], edi
        jz L_427ed9
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_427f19:
        mov esi, dword ptr [eax + 0x8]
        cmp esi, edi
        jnz L_427f2a
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_427f2a:
        mov edx, dword ptr [ebp]
        push eax
        add edx, 0x30
        push edx
        call dword ptr [list_next]
        add esp, 0x8
        cmp eax, edi
        jz L_427f45
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x10], eax
    L_427f45:
        cmp ebx, edi
        jz L_42813a
        mov ecx, dword ptr [esp + 0x74]
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x14], edx
        lea edx, dword ptr [esp + 0x14]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x1c], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x20], ecx
        mov dword ptr [esp + 0x20], 0x0
        call dword ptr [vec3_normalize_53ca50]
        mov eax, dword ptr [esp + 0x14]
        add esp, 0x4
        cmp eax, edi
        fstp st
        jnz L_427fa2
        lea eax, dword ptr [esi + 0x18]
        lea ecx, dword ptr [esp + 0x10]
        push eax
        push ecx
        push ebp
        call dword ptr [wounded_pow_load_42bef0]
        add esp, 0xc
        test eax, eax
        jnz L_427fa2
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_427fa2:
        mov edx, dword ptr [esp + 0x10]
        push edx
        push ebp
        call dword ptr [wound_events_init_42bfd0]
        add esp, 0x8
        test eax, eax
        jnz L_427fbc
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_427fbc:
        mov ecx, dword ptr [esp + 0x10]
        lea eax, dword ptr [esi + 0x18]
        add ecx, 0x18
        push edi
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        mov edx, dword ptr [esp + 0x14]
        lea ecx, dword ptr [esi + 0x24]
        add edx, 0x24
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov eax, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], eax
        mov ecx, dword ptr [ecx + 0xc]
        mov dword ptr [edx + 0xc], ecx
        mov eax, dword ptr [esp + 0x14]
        mov edx, dword ptr [esi + 0x34]
        mov dword ptr [eax + 0x34], edx
        mov eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xffffffbf
        mov dword ptr [eax + 0xc], ecx
        mov eax, dword ptr [esi + 0xc]
        or al, 0x40
        mov dword ptr [esi + 0xc], eax
        mov ecx, dword ptr [ebp + 0x1f8]
        mov eax, dword ptr [esp + 0x14]
        mov edx, dword ptr [ecx + 0xc]
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [ebp + 0x1f8]
        mov eax, dword ptr [esp + 0x1c]
        push 0x3f800000
        push 0x3
        mov edx, dword ptr [ecx + 0xc]
        push edi
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [ebp]
        push ecx
        call dword ptr [dispatch_12a_pop_until_49b020]
        mov edx, dword ptr [ebp]
        mov dword ptr [ebp + 0xe8], edi
        mov dword ptr [ebp + 0xc4], edi
        mov dword ptr [ebp + 0xc0], edi
        mov dword ptr [ebp + 0x1bc], edi
        mov dword ptr [ebp + 0x6c], edi
        mov eax, dword ptr [edx + 0xc8]
        push edi
        push edi
        push 0x17
        push eax
        call dword ptr [input_dispatch]
        push 0x30
        lea ecx, dword ptr [esp + 0x60]
        push edi
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov edx, dword ptr [esp + 0x5c]
        mov eax, dword ptr [esp + 0x60]
        mov ecx, dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x78], edx
        mov edx, dword ptr [esp + 0x58]
        add esp, 0x48
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c3a8]
        mov dword ptr [esp + 0x20], 0x16
        mov dword ptr [esp + 0x28], edi
        mov dword ptr [esp + 0x34], eax
        mov dword ptr [esp + 0x38], ecx
        mov dword ptr [esp + 0x2c], edx
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c3a8]
        mov ecx, dword ptr [ebp]
        lea eax, dword ptr [esp + 0x20]
        push eax
        push ecx
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esp + 0x4c]
        call dword ptr [entry_add_front_49b0c0]
        mov edx, dword ptr [ebp]
        mov eax, 0x19
        mov dword ptr [ebp + 0x3c], eax
        mov dword ptr [ebp + 0x38], eax
        mov eax, dword ptr [edx + 0xcc]
        push edi
        push 0x1
        push 0x225
        push eax
        call dword ptr [input_dispatch]
        mov ebp, dword ptr [ebp]
        mov ebx, dword ptr [esp + 0x88]
        mov edi, dword ptr [esp + 0x84]
        add esp, 0x18
        and dword ptr [ebp + 0x18], 0xee7fffff
        jmp L_4295a7
    L_42813a:
        mov ecx, dword ptr [ebp]
        push 0x16
        push ecx
        call dword ptr [entry_remove_by_value_49af40]
        mov eax, dword ptr [esp + 0x18]
        add esp, 0x8
        cmp eax, edi
        mov eax, dword ptr [esi + 0xc]
        jnz L_42817e
        and al, 0xbf
        push edi
        mov dword ptr [esi + 0xc], eax
        mov edx, dword ptr [ebp]
        push edi
        push 0x225
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_42817e:
        and al, 0xbf
        lea edx, dword ptr [esi + 0x18]
        mov dword ptr [esi + 0xc], eax
        mov ecx, dword ptr [esp + 0x10]
        add ecx, 0x18
        push ebp
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        lea eax, dword ptr [esi + 0x24]
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x14]
        add edx, 0x24
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov ecx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [edx + 0xc]
        mov dword ptr [eax + 0xc], edx
        mov eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [eax + 0x34]
        mov dword ptr [esi + 0x34], ecx
        mov eax, dword ptr [esp + 0x14]
        or dword ptr [eax + 0xc], 0x40
        call dword ptr [reset_state_424f30]
        push edi
        push ebp
        call dword ptr [table_entry_at_423040]
        push edi
        push ebp
        mov dword ptr [ebp + 0xa8], eax
        call dword ptr [table_entry_at_423040]
        mov edx, dword ptr [ebp]
        mov dword ptr [ebp + 0xa4], eax
        mov dword ptr [ebp + 0x48], edi
        mov dword ptr [ebp + 0x50], edi
        mov eax, dword ptr [edx + 0xcc]
        push edi
        push edi
        push 0x225
        push eax
        call dword ptr [input_dispatch]
        mov ebp, dword ptr [ebp]
        mov ebx, dword ptr [esp + 0x94]
        mov edi, dword ptr [esp + 0x90]
        add esp, 0x24
        or dword ptr [ebp + 0x18], 0x10000000
        jmp L_4295a7
    L_42822b:
        lea eax, dword ptr [edi - 0x233]
        cmp eax, 0x15
        ja L_42959f
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_429638]
        cmp ecx, 0
        je L_4283d0
        cmp ecx, 1
        je L_428456
        cmp ecx, 2
        je L_428464
        cmp ecx, 3
        je L_428536
        cmp ecx, 4
        je L_4286e1
        cmp ecx, 5
        je L_4286ef
        cmp ecx, 6
        je L_4285b1
        cmp ecx, 7
        je L_428546
        cmp ecx, 8
        je L_428249
        cmp ecx, 9
        je L_428271
        cmp ecx, 10
        je L_428256
        cmp ecx, 11
        je L_428303
        cmp ecx, 12
        je L_428331
        cmp ecx, 13
        je L_42959f
        int 3  // Sprungtabelle dword ptr [ECX*0x4 + 0x429600] (14 Einträge), vorher geprüft
    L_428249:
        mov eax, dword ptr [ebp + 0x2c]
        or al, 0x8
        mov dword ptr [ebp + 0x2c], eax
        jmp L_4295a7
    L_428256:
        mov eax, dword ptr [ebp + 0x2c]
        test ebx, ebx
        jz L_428267
        or al, 0x10
        mov dword ptr [ebp + 0x2c], eax
        jmp L_4295a7
    L_428267:
        and al, 0xef
        mov dword ptr [ebp + 0x2c], eax
        jmp L_4295a7
    L_428271:
        mov ebp, dword ptr [ebp]
        mov eax, dword ptr [esp + 0x70]
        lea ecx, dword ptr [esp + 0x20]
        push 0x0
        mov edx, dword ptr [ebp + 0x14]
        mov dword ptr [esp + 0x48], ebp
        add ebp, 0xe8
        push ecx
        push 0x113
        mov dword ptr [esp + 0x30], edx
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x4c], ebp
        mov dword ptr [esp + 0x54], 0x1
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x60], 0x0
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_428303:
        mov edx, dword ptr [esp + 0x70]
        mov eax, dword ptr [esp + 0x74]
        push 0x5b1be0
        push ebp
        mov dword ptr ds:[0x5b1be0], edx
        mov dword ptr ds:[0x5b1be4], eax
        call dword ptr [entry_state_collect_42dc10]
        add esp, 0x8
        mov eax, 0x5b1be0
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_428331:
        mov ebx, dword ptr [esp + 0x70]
        xor edi, edi
        test ebx, ebx
        jnz L_428345
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_428345:
        mov ecx, dword ptr [ebp]
        add ecx, 0xd0
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_428381
        mov esi, ebx
    L_42835d:
        mov edx, dword ptr [eax + 0x1c]
        inc edi
        mov dword ptr [esi], edx
        add esi, 0x4
        cmp edi, 0x1
        jg L_428381
        push eax
        mov eax, dword ptr [ebp]
        add eax, 0xd0
        push eax
        call dword ptr [list_next]
        add esp, 0x8
        test eax, eax
        jnz L_42835d
    L_428381:
        mov ecx, dword ptr [ebp]
        mov esi, 0x2
        add ecx, 0xe8
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_4283c3
        lea edi, dword ptr [ebx + 0x8]
    L_42839f:
        mov edx, dword ptr [eax + 0x1c]
        inc esi
        mov dword ptr [edi], edx
        add edi, 0x4
        cmp esi, 0x3
        jg L_4283c3
        push eax
        mov eax, dword ptr [ebp]
        add eax, 0xe8
        push eax
        call dword ptr [list_next]
        add esp, 0x8
        test eax, eax
        jnz L_42839f
    L_4283c3:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4283d0:
        lea edi, dword ptr [ebp + 0x250]
        mov ecx, 0x7
        mov esi, ebx
        rep movsd
        mov ecx, dword ptr [ebp]
        mov edx, dword ptr [ebx + 0xc]
        mov dword ptr [ecx + 0x84], edx
        mov eax, dword ptr [ebp]
        mov ecx, dword ptr [ebx + 0x18]
        mov dword ptr [eax + 0x80], ecx
        mov edx, dword ptr [ebp]
        mov eax, dword ptr [ebx + 0x4]
        mov dword ptr [edx + 0x78], eax
        mov ecx, dword ptr [ebp]
        mov edx, dword ptr [ebx + 0x8]
        mov dword ptr [ecx + 0x88], edx
        mov eax, dword ptr [ebp]
        mov ecx, dword ptr [ebx + 0x14]
        mov dword ptr [eax + 0x8c], ecx
        mov edx, dword ptr [ebx + 0x10]
        push edx
        call dword ptr [scale_55c4a0]
        mov eax, dword ptr [ebp]
        fstp dword ptr [eax + 0x90]
        mov ecx, dword ptr [ebp]
        mov edx, dword ptr [ebx]
        mov dword ptr [ecx + 0x94], edx
        mov eax, dword ptr [ebx + 0x10]
        push eax
        call dword ptr [scale_55c4a0]
        mov ecx, dword ptr [ebp]
        mov edi, dword ptr [esp + 0x74]
        add esp, 0x8
        mov edx, dword ptr [ecx + 0xc4]
        fstp dword ptr [edx + 0x44]
        jmp L_4295a7
    L_428456:
        lea eax, dword ptr [ebp + 0x250]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_428464:
        mov eax, dword ptr [ebp]
        mov ecx, dword ptr [ebx + 0x8]
        mov edx, dword ptr [eax + 0x160]
        add edx, ecx
        mov dword ptr [eax + 0x160], edx
        mov eax, dword ptr [ebp]
        mov edx, dword ptr [ebx + 0x4]
        mov esi, dword ptr [eax + 0x15c]
        add esi, edx
        mov dword ptr [eax + 0x15c], esi
        mov eax, dword ptr [ebp]
        mov ecx, dword ptr [ebx + 0x10]
        mov edx, dword ptr [eax + 0x168]
        add edx, ecx
        mov dword ptr [eax + 0x168], edx
        mov eax, dword ptr [ebp]
        mov edx, dword ptr [ebx + 0xc]
        mov esi, dword ptr [eax + 0x164]
        add esi, edx
        mov dword ptr [eax + 0x164], esi
        mov eax, dword ptr [ebp]
        mov ecx, dword ptr [ebx]
        mov edx, dword ptr [eax + 0x158]
        add edx, ecx
        mov dword ptr [eax + 0x158], edx
        mov eax, dword ptr [ebp]
        mov edx, dword ptr [ebx + 0x18]
        mov esi, dword ptr [eax + 0x170]
        add esi, edx
        mov dword ptr [eax + 0x170], esi
        mov eax, dword ptr [ebp]
        mov ecx, dword ptr [ebx + 0x1c]
        mov edx, dword ptr [eax + 0x174]
        add edx, ecx
        mov dword ptr [eax + 0x174], edx
        mov edx, dword ptr [ebx + 0x14]
        mov eax, dword ptr [ebp]
        push edx
        push eax
        call dword ptr [field16c_add_49b8d0]
        mov eax, dword ptr [esp + 0x7c]
        add esp, 0x8
        test eax, eax
        jnz L_42959f
        mov eax, dword ptr [ebx + 0x10]
        test eax, eax
        jz L_42959f
        mov ecx, dword ptr [ebp]
        push 0x0
        push 0x40
        push 0x283
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4295a7
    L_428536:
        mov eax, dword ptr [ebp]
        add eax, 0x158
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_428546:
        mov eax, dword ptr [esp + 0x74]
        xor esi, esi
        cmp eax, esi
        jz L_428588
        mov eax, dword ptr [ebp]
        add eax, 0xe0
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, esi
        jz L_42959f
    L_428569:
        mov dword ptr [eax + 0x68], esi
        mov ecx, dword ptr [ebp]
        add ecx, 0xe0
        push eax
        push ecx
        call dword ptr [list_next]
        add esp, 0x8
        cmp eax, esi
        jnz L_428569
        jmp L_4295a7
    L_428588:
        mov edx, dword ptr [ebp]
        push ebx
        push edx
        call dword ptr [list_find_by_1c_42e010]
        add esp, 0x8
        cmp eax, esi
        jz L_42959f
        mov ecx, dword ptr [eax + 0x68]
        cmp ecx, esi
        jle L_42959f
        dec ecx
        mov dword ptr [eax + 0x68], ecx
        jmp L_4295a7
    L_4285b1:
        mov ecx, dword ptr [ebp]
        mov eax, dword ptr [ecx + 0x1c]
        cmp eax, 0x62
        jz L_4285da
        cmp eax, 0x63
        jz L_4285da
        cmp eax, 0x5c
        jz L_4285da
        cmp eax, 0x5d
        jz L_4285da
        cmp eax, 0x68
        jz L_4285da
        cmp eax, 0x69
        mov ebx, 0x1
        jnz L_4285df
    L_4285da:
        mov ebx, 0x2
    L_4285df:
        mov esi, dword ptr [esp + 0x70]
        push esi
        push ecx
        call dword ptr [list_find_by_1c_42e010]
        mov edi, eax
        add esp, 0x8
        test edi, edi
        jnz L_42865e
        mov eax, dword ptr [ebp]
        lea edx, dword ptr [esp + 0x20]
        push edi
        push edx
        mov ecx, dword ptr [eax + 0x14]
        mov dword ptr [esp + 0x4c], eax
        add eax, 0xe0
        push 0x113
        mov dword ptr [esp + 0x30], ecx
        mov dword ptr [esp + 0x2c], esi
        mov dword ptr [esp + 0x4c], eax
        mov dword ptr [esp + 0x54], 0x1
        mov dword ptr [esp + 0x58], edi
        mov dword ptr [esp + 0x5c], edi
        mov dword ptr [esp + 0x60], edi
        mov dword ptr [esp + 0x34], edi
        mov dword ptr [esp + 0x38], edi
        mov dword ptr [esp + 0x3c], edi
        mov dword ptr [esp + 0x40], edi
        mov dword ptr [esp + 0x44], edi
        mov dword ptr [esp + 0x48], edi
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edi, eax
        add esp, 0x10
        test edi, edi
        jz L_428661
        mov dword ptr [edi + 0x68], ebx
        jmp L_428661
    L_42865e:
        add dword ptr [edi + 0x68], ebx
    L_428661:
        mov eax, dword ptr [ebp]
        add eax, 0xd0
        push eax
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_4286b5
    L_428678:
        push esi
        call dword ptr [list_has_entries_42e310]
        add esp, 0x4
        test eax, eax
        jnz L_42869c
        mov ecx, dword ptr [esi + 0xcc]
        push eax
        push 0x1
        push 0x244
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_42869c:
        mov edx, dword ptr [ebp]
        push esi
        add edx, 0xd0
        push edx
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_428678
    L_4286b5:
        mov eax, dword ptr [ebp]
        push eax
        call dword ptr [list_first_atd0_423c80]
        add esp, 0x4
        test eax, eax
        jz L_4286d7
        cmp dword ptr [eax + 0x1c], 0xb9
        jnz L_4286d7
        push ebp
        call dword ptr [list_select_next_423a40]
        add esp, 0x4
    L_4286d7:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4286e1:
        mov eax, dword ptr [ebp + 0x2c]
        and eax, 0x3
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4286ef:
        mov bl, byte ptr [esp + 0x74]
        test bl, 0x8
        jz L_428712
        mov ecx, dword ptr [esp + 0x70]
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x6c], edx
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x70], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x74], ecx
        jmp L_428742
    L_428712:
        mov edx, dword ptr [esp + 0x70]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jnz L_42872b
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_42872b:
        add eax, 0x20
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x6c], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x70], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x74], eax
    L_428742:
        test bl, 0x1
        jz L_4287aa
        call dword ptr [global_5b7b3c_get]
        add eax, 0x6798
        jnz L_42875d
    L_428753:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_42875d:
        mov ebp, dword ptr [ebp]
        fld dword ptr [ebp + 0x20]
        fsub dword ptr [esp + 0x6c]
        fld dword ptr [ebp + 0x24]
        fsub dword ptr [esp + 0x70]
        fld dword ptr [ebp + 0x28]
        fsub dword ptr [esp + 0x74]
        fld dword ptr [eax + 0x48]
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
        test ah, 0x41
        fstp st
        jnz L_428753
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4287aa:
        lea ecx, dword ptr [ebp + 0x10]
        push 0x0
        push ecx
        push 0x1
        lea edx, dword ptr [esp + 0x78]
        push 0x0
        push edx
        push ebp
        call dword ptr [range_flag_update_4235f0]
        add esp, 0x18
        test eax, eax
        jz L_428753
    L_4287c6:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4287d3:
        test byte ptr [ebp + 0x2c], 0x80
        jz L_428753
        mov eax, dword ptr [ebp]
        push 0x15
        push eax
        call dword ptr [list_find_last_8_49af90]
        add esp, 0x8
        test eax, eax
        jz L_428753
        mov eax, dword ptr [eax + 0xc]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4287fe:
        cmp edi, 0x417
        ja L_428ff9
        jz L_428fe5
        cmp edi, 0x276
        ja L_428e42
        jz L_428de0
        lea eax, dword ptr [edi - 0x251]
        cmp eax, 0x14
        ja L_42959f
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_42966c]
        cmp ecx, 0
        je L_42884e
        cmp ecx, 1
        je L_428840
        cmp ecx, 2
        je L_42887e
        cmp ecx, 3
        je L_4289e0
        cmp ecx, 4
        je L_428c04
        cmp ecx, 5
        je L_428aae
        cmp ecx, 6
        je L_42959f
        int 3  // Sprungtabelle dword ptr [ECX*0x4 + 0x429650] (7 Einträge), vorher geprüft
    L_428840:
        mov eax, dword ptr [ebp + 0x64]
        and eax, 0x3
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_42884e:
        mov edx, dword ptr [ebx]
        push ebp
        mov dword ptr [esp + 0x14], edx
        call dword ptr [move_value_42b260]
        mov eax, dword ptr [ebp]
        add esp, 0x4
        mov ecx, dword ptr [eax + 0xc4]
        mov edx, dword ptr [ecx + 0x44]
        mov ecx, dword ptr [esp + 0x10]
        mov dword ptr [ebp + 0x78], edx
        mov eax, dword ptr [eax + 0xc4]
        mov dword ptr [eax + 0x44], ecx
        jmp L_4295a7
    L_42887e:
        mov eax, dword ptr [esp + 0x74]
        xor edi, edi
        xor esi, esi
        cmp eax, edi
        mov dword ptr [esp + 0x10], edi
        jz L_4288a3
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x18], edi
        fild qword ptr [esp + 0x14]
        mov esi, 0x1
        fstp dword ptr [esp + 0x14]
    L_4288a3:
        cmp ebx, edi
        jnz L_4288de
        cmp esi, edi
        jnz L_4288de
        mov edx, dword ptr [ebp]
        push 0x14
        push edx
        call dword ptr [entry_remove_by_value_49af40]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_42959f
    L_4288c2:
        mov eax, dword ptr [ebp]
        push 0x14
        push eax
        call dword ptr [entry_remove_by_value_49af40]
        add esp, 0x8
        cmp eax, 0x1
        jz L_4288c2
        mov edi, dword ptr [esp + 0x6c]
        jmp L_4295a7
    L_4288de:
        mov eax, dword ptr [ebp + 0x3c]
        cmp eax, 0x8
        jz L_42959f
        cmp eax, 0x9
        jz L_42959f
        mov ecx, dword ptr [ebp]
        push 0x14
        push ecx
        call dword ptr [entry_remove_by_value_49af40]
        mov edx, dword ptr [ebp]
        mov dword ptr [ebp + 0xc4], edi
        mov dword ptr [ebp + 0xc0], edi
        mov dword ptr [ebp + 0x6c], edi
        mov dword ptr [ebp + 0xe8], edi
        mov dword ptr [ebp + 0x50], 0x2
        mov eax, dword ptr [edx + 0xc8]
        push edi
        push edi
        push 0x17
        push eax
        call dword ptr [input_dispatch]
        push 0x30
        lea ecx, dword ptr [esp + 0x3c]
        push edi
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        add esp, 0x24
        cmp esi, edi
        mov dword ptr [esp + 0x20], 0x14
        jz L_42895b
        mov edx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x2c], 0x1
        mov dword ptr [esp + 0x48], edx
        jmp L_428967
    L_42895b:
        mov dword ptr [esp + 0x2c], edi
        mov dword ptr [esp + 0x48], 0x0
    L_428967:
        mov eax, dword ptr [ebp]
        push eax
        call dword ptr [list_last_or_dispatch_12a_49ae40]
        add esp, 0x4
        cmp eax, edi
        mov esi, 0xf
        jz L_428991
        cmp dword ptr [eax + 0x8], esi
        jnz L_428991
        mov edx, dword ptr [eax + 0x14]
        mov ecx, 0x1
        cmp edx, ecx
        jnz L_428991
        mov dword ptr [esp + 0x10], ecx
    L_428991:
        push ebp
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_4289c4
        cmp dword ptr [ebp + 0x3c], esi
        jz L_4289c4
        cmp dword ptr [esp + 0x10], edi
        jnz L_4289c4
        mov edx, dword ptr [ebp]
        lea ecx, dword ptr [esp + 0x20]
        push ecx
        push edx
        call dword ptr [entry_add_back_49ae70]
        mov edi, dword ptr [esp + 0x74]
        add esp, 0x8
        jmp L_4295a7
    L_4289c4:
        mov ecx, dword ptr [ebp]
        lea eax, dword ptr [esp + 0x20]
        push 0x1
        push eax
        push ecx
        call dword ptr [list_entry_insert_49aec0]
        mov edi, dword ptr [esp + 0x78]
        add esp, 0xc
        jmp L_4295a7
    L_4289e0:
        mov edx, dword ptr [ebp]
        mov esi, dword ptr [esp + 0x70]
        xor ebx, ebx
        mov eax, dword ptr [edx + 0x1c]
        mov dword ptr [esp + 0x64], ebx
        push eax
        push esi
        push ebp
        mov dword ptr [esp + 0x74], ebx
        call dword ptr [mode_value_42e260]
        push esi
        push ebp
        mov edi, eax
        call dword ptr [entry_count_by_id_42be30]
        mov ecx, dword ptr [ebp]
        push 0x1
        push 0xc2
        push ecx
        mov dword ptr [esp + 0x8c], eax
        call dword ptr [list_find_by_id_423880]
        add esp, 0x20
        test eax, eax
        jz L_428a49
        mov edx, dword ptr [eax + 0xcc]
        push ebx
        push ebx
        push 0x426
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, esi
        jnz L_428a8e
        add edi, edi
        mov dword ptr [esp + 0x68], 0x1
        jmp L_428a8e
    L_428a49:
        mov eax, dword ptr [ebp]
        push esi
        push eax
        call dword ptr [list_find_first_not_in_set_4238d0]
        mov ebx, eax
        add esp, 0x8
        test ebx, ebx
        jz L_428a8a
        push esi
        call dword ptr [first_of_list_i_49b550]
        mov ecx, dword ptr [ebx + 0x1c]
        mov esi, eax
        push ecx
        call dword ptr [first_of_list_i_49b550]
        add esp, 0x8
        cmp esi, eax
        jnz L_428a8a
        mov edx, dword ptr [ebp]
        mov ecx, dword ptr [ebx + 0x1c]
        mov eax, dword ptr [edx + 0x1c]
        push eax
        push ecx
        push ebp
        call dword ptr [mode_value_42e260]
        add esp, 0xc
        add edi, eax
    L_428a8a:
        mov ebx, dword ptr [esp + 0x64]
    L_428a8e:
        mov eax, dword ptr [esp + 0x6c]
        cmp edi, eax
        jbe L_428a9a
        sub edi, eax
        mov ebx, edi
    L_428a9a:
        mov eax, dword ptr [esp + 0x68]
        test eax, eax
        jz L_428aa4
        shr ebx, 0x1
    L_428aa4:
        mov eax, ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_428aae:
        mov eax, dword ptr [ebp + 0x3c]
        cmp eax, 0x8
        jz L_42959f
        cmp eax, 0x9
        jz L_42959f
        push ebp
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_42959f
        cmp dword ptr [ebp + 0x3c], 0xf
        jz L_42959f
        test byte ptr [ebp + 0x28], 0x10
        jnz L_42959f
        mov eax, dword ptr [ebp + 0x64]
        and eax, 0x3
        cmp eax, 0x2
        jc L_428b02
        cmp eax, 0x3
        ja L_428b02
        push ebp
        call dword ptr [move_value_42b260]
        add esp, 0x4
    L_428b02:
        test ebx, ebx
        jz L_42959f
        mov al, byte ptr [esp + 0x74]
        mov ecx, dword ptr [ebp + 0x2c]
        test al, 0x10
        jz L_428b1a
        or ch, 0x40
        jmp L_428b1d
    L_428b1a:
        and ch, 0xbf
    L_428b1d:
        test al, 0x1
        mov dword ptr [ebp + 0x2c], ecx
        jz L_428b58
        mov ecx, dword ptr [ebp]
        mov eax, dword ptr [ecx + 0x1c]
        cmp eax, 0x62
        jc L_42959f
        cmp eax, 0x65
        ja L_42959f
        push ecx
        call dword ptr [entry_id_in_list_42e1d0]
        add esp, 0x4
        test eax, eax
        jz L_42959f
        mov eax, dword ptr [ebp + 0x28]
        or ah, 0x2
        mov dword ptr [ebp + 0x28], eax
        jmp L_428b76
    L_428b58:
        mov edx, dword ptr [ebp + 0x28]
        push 0x0
        and dh, 0xfd
        push 0x8
        push ebp
        mov dword ptr [ebp + 0x28], edx
        call dword ptr [dispatch_248_entries_42b3f0]
        add esp, 0xc
        test eax, eax
        jz L_42959f
    L_428b76:
        mov edx, dword ptr [ebp]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        test eax, eax
        jz L_428b8f
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_428b8f:
        push 0x30
        lea eax, dword ptr [esp + 0x24]
        push 0x0
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, ebx
        mov dword ptr [esp + 0x2c], 0x2
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x3c], edx
        lea edx, dword ptr [esp + 0x2c]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x44], eax
        mov eax, dword ptr [ebp]
        mov ecx, dword ptr [ecx + 0x8]
        push eax
        mov dword ptr [esp + 0x4c], ecx
        call dword ptr [entry_add_front_49b0c0]
        mov ecx, dword ptr [ebp + 0x28]
        add esp, 0x14
        and ecx, 0xfffffffd
        mov dword ptr [ebp + 0xe8], 0x0
        mov dword ptr [ebp + 0x28], ecx
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        test edx, edx
        jz L_42959f
        push 0x2
        push ebp
        call dword ptr [unit_state_sound_421ec0]
        add esp, 0x8
        jmp L_4295a7
    L_428c04:
        mov edx, dword ptr [ebp]
        mov eax, dword ptr [ebp + 0x25c]
        mov ebx, 0x1
        mov dword ptr [edx + 0x84], eax
        mov ecx, dword ptr [ebp]
        mov edx, dword ptr [ebp + 0x268]
        push ebx
        mov dword ptr [ecx + 0x80], edx
        mov eax, dword ptr [ebp]
        push 0x0
        push 0x23e
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebp]
        add edx, 0xd0
        push edx
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x14
        test esi, esi
        jz L_428cde
    L_428c5a:
        mov edi, dword ptr [esi + 0x1c]
        cmp edi, 0xc2
        jnz L_428c7f
        mov eax, dword ptr [esi + 0xcc]
        push 0x0
        push 0x0
        push 0x426
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov edi, eax
    L_428c7f:
        cmp edi, 0xb9
        jz L_428c89
        xor ebx, ebx
    L_428c89:
        mov ecx, dword ptr [ebp]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        push edi
        push ebp
        call dword ptr [mode_value_42e260]
        mov dword ptr [esp + 0x20], eax
        mov dword ptr [esp + 0x24], 0x0
        fild qword ptr [esp + 0x20]
        call dword ptr [__ftol]
        push eax
        mov eax, dword ptr [ebp]
        push edi
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [dispatch_23d_repeat_49b590]
        mov edx, dword ptr [ebp]
        push esi
        add edx, 0xd0
        push edx
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x20
        test esi, esi
        jnz L_428c5a
        test ebx, ebx
        jz L_428da1
    L_428cde:
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov ecx, dword ptr [ebp]
        mov edx, dword ptr [ecx + 0x10]
        push edx
        push eax
        call dword ptr [slot_by_field40_from_24_4b03e0]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jz L_428da1
        push esi
        call dword ptr [last_not_minus1_of3_at48_4aea90]
        push eax
        call dword ptr [unit_type_entry]
        mov edi, eax
        or ebx, 0xffffffff
        add esp, 0x8
        cmp dword ptr [edi + 0x10], ebx
        jz L_428d35
        push 0x0
        call dword ptr [global_5b7b3c_get]
        mov ecx, dword ptr [edi + 0x10]
        lea edx, dword ptr [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        lea eax, dword ptr [eax + edx*4]
        push eax
        push esi
        call dword ptr [row_slot_set_4b1180]
        add esp, 0xc
    L_428d35:
        cmp dword ptr [edi + 0x14], ebx
        jz L_428d59
        push 0x1
        call dword ptr [global_5b7b3c_get]
        mov ecx, dword ptr [edi + 0x10]
        lea edx, dword ptr [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        lea eax, dword ptr [eax + edx*4]
        push eax
        push esi
        call dword ptr [row_slot_set_4b1180]
        add esp, 0xc
    L_428d59:
        mov eax, dword ptr [esi + 0x88]
        cmp eax, ebx
        jz L_428d7d
        mov ecx, dword ptr [ebp]
        push 0x0
        push eax
        push 0x23c
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_428d7d:
        mov esi, dword ptr [esi + 0x8c]
        cmp esi, ebx
        jz L_428da1
        mov eax, dword ptr [ebp]
        push 0x0
        push esi
        push 0x23c
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_428da1:
        push ebp
        call dword ptr [entity_reset_42cbc0]
        mov edx, dword ptr [ebp]
        mov eax, dword ptr ds:[0x5d20fc]
        add edx, 0x20
        push edx
        push eax
        call dword ptr [find_entry_containing_point_488dc0]
        add esp, 0xc
        test eax, eax
        jz L_42959f
        mov ecx, dword ptr [ebp]
        push 0x1
        push ecx
        push eax
        call dword ptr [rzone_table_update_4f2b10]
        mov ebx, dword ptr [esp + 0x7c]
        mov edi, dword ptr [esp + 0x78]
        add esp, 0xc
        jmp L_4295a7
    L_428de0:
        mov edx, dword ptr [ebp]
        mov ecx, 0x10
        xor eax, eax
        lea edi, dword ptr [esp + 0x20]
        rep stosd
        mov dword ptr [esp + 0x44], eax
        mov ecx, dword ptr [edx + 0x14]
        lea edx, dword ptr [esp + 0x20]
        push eax
        push edx
        mov dword ptr [esp + 0x2c], ecx
        mov dword ptr [esp + 0x50], 0x1
        mov dword ptr [esp + 0x48], eax
        mov dword ptr [esp + 0x28], 0x8f
        call dword ptr [dispatch_113_49ade0]
        mov ecx, dword ptr [ebp]
        mov eax, dword ptr [eax + 0xcc]
        mov edx, dword ptr [ecx + 0x10]
        push edx
        push ebx
        push 0x23c
        push eax
        call dword ptr [input_dispatch]
        mov edi, dword ptr [esp + 0x84]
        add esp, 0x18
        jmp L_4295a7
    L_428e42:
        cmp edi, 0x414
        ja L_428fa7
        jz L_428efe
        mov eax, edi
        sub eax, 0x280
        jz L_428eb9
        sub eax, 0x3
        jz L_428e77
        sub eax, 0x190
        jnz L_42959f
        mov eax, ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_428e77:
        mov eax, dword ptr [esp + 0x74]
        test eax, eax
        jz L_428e89
        mov ecx, dword ptr [ebp + 0x30]
        not eax
        and ecx, eax
        mov dword ptr [ebp + 0x30], ecx
    L_428e89:
        test ebx, ebx
        jz L_428e90
        or dword ptr [ebp + 0x30], ebx
    L_428e90:
        test byte ptr [ebp + 0x30], 0x10
        jnz L_428eab
        mov eax, dword ptr [ebp + 0x3c]
        cmp eax, 0x8
        jz L_42959f
        cmp eax, 0x9
        jz L_42959f
    L_428eab:
        push ebp
        call dword ptr [unit_voice_event_42c190]
        add esp, 0x4
        jmp L_4295a7
    L_428eb9:
        mov ecx, dword ptr [esp + 0x70]
        mov eax, dword ptr [ebp]
        push 0x0
        mov edx, dword ptr [ecx]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        mov dword ptr [esp + 0x6c], edx
        call dword ptr [id_node_not_flagged_41fbd0]
        add esp, 0x8
        test eax, eax
        jz L_4287c6
        fld dword ptr [ebp + 0x1a4]
        fcomp dword ptr [esp + 0x64]
        fnstsw ax
        test ah, 0x1
        jz L_428753
        mov eax, 0x2
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_428efe:
        mov edx, ebx
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x14], eax
        mov eax, dword ptr [esp + 0x74]
        mov ecx, dword ptr [edx + 0x4]
        test eax, eax
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x18], ecx
        mov dword ptr [esp + 0x1c], edx
        jnz L_428f24
        mov dword ptr [esp + 0x1c], 0x0
    L_428f24:
        test dword ptr [ebp + 0x28], 0x800000
        jnz L_42959f
        mov eax, dword ptr [ebp]
        push 0x3f800000
        push 0x40a00000
        mov ecx, dword ptr [eax + 0xc4]
        lea eax, dword ptr [esp + 0x1c]
        mov edx, dword ptr [ecx + 0x14]
        lea ecx, dword ptr [ebp + 0x21c]
        push edx
        push eax
        push ecx
        call dword ptr [vec_accum_clamp_4a66f0]
        mov eax, dword ptr [ebp + 0x8c]
        add esp, 0x14
        test eax, eax
        jnz L_42959f
        mov edx, dword ptr [ebp]
        push 0x0
        push 0x0
        push 0x2
        mov eax, dword ptr [edx + 0xc4]
        push eax
        call dword ptr [list_node_add_33_4a0630]
        mov esi, dword ptr [ebp + 0x28]
        mov ecx, dword ptr [ebp]
        or esi, 0x1
        mov dword ptr [ebp + 0x8c], eax
        mov dword ptr [ebp + 0x28], esi
        mov edx, dword ptr [ecx + 0xc4]
        push 0x0
        push edx
        call dword ptr [flag7c_bit8_update_49eb90]
        add esp, 0x18
        jmp L_4295a7
    L_428fa7:
        mov eax, edi
        sub eax, 0x415
        jz L_428fd2
        dec eax
        jnz L_42959f
        mov eax, dword ptr [ebp + 0x28]
        test eax, 0x800000
        jnz L_42959f
        or al, 0x40
        mov dword ptr [ebp + 0x4], ebx
        mov dword ptr [ebp + 0x28], eax
        jmp L_4295a7
    L_428fd2:
        mov ecx, dword ptr [ebp + 0x3c]
        xor eax, eax
        cmp ecx, 0xf
        setz al
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_428fe5:
        mov eax, dword ptr [ebp + 0x28]
        mov dword ptr [ebp + 0x4], 0x0
        and al, 0xbf
        mov dword ptr [ebp + 0x28], eax
        jmp L_4295a7
    L_428ff9:
        cmp edi, 0x1413
        ja L_42959f
        jz L_42958b
        lea eax, dword ptr [edi - 0x418]
        cmp eax, 0xc
        ja L_42959f
        cmp eax, 0
        je L_429050
        cmp eax, 1
        je L_429021
        cmp eax, 2
        je L_42959f
        cmp eax, 3
        je L_429066
        cmp eax, 4
        je L_42903d
        cmp eax, 5
        je L_429035
        cmp eax, 6
        je L_42907e
        cmp eax, 7
        je L_42926c
        cmp eax, 8
        je L_42959f
        cmp eax, 9
        je L_4292e8
        cmp eax, 10
        je L_42946d
        cmp eax, 11
        je L_4294a3
        cmp eax, 12
        je L_4294c5
        int 3  // Sprungtabelle dword ptr [EAX*0x4 + 0x429684] (13 Einträge), vorher geprüft
    L_429021:
        mov eax, dword ptr [ebp]
        mov ecx, dword ptr [eax + 0x10]
        push ecx
        call dword ptr [list_entry_delete_496ef0]
        add esp, 0x4
        jmp L_4295a7
    L_429035:
        mov eax, dword ptr [esp + 0x74]
        test eax, eax
        jz L_429045
    L_42903d:
        or dword ptr [ebp + 0x28], ebx
        jmp L_4295a7
    L_429045:
        mov edx, dword ptr [ebp + 0x28]
        mov dword ptr [ebp + 0x28], edx
        jmp L_4295a7
    L_429050:
        mov eax, dword ptr [ebp + 0x28]
        and eax, 0xff
        shr eax, 0x5
        and eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_429066:
        mov eax, dword ptr [ebp]
        push ebp
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [entity_create_7b_41fc80]
        add esp, 0x8
        jmp L_4295a7
    L_42907e:
        mov eax, dword ptr [esp + 0x70]
        xor edi, edi
        test eax, eax
        mov al, byte ptr [ebp + 0x2c]
        mov dword ptr [esp + 0x64], 0x0
        jz L_4290bb
        test al, 0x20
        jnz L_4287c6
        mov edi, 0x1
    L_4290a0:
        mov edx, dword ptr [ebp]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jnz L_4290cc
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4290bb:
        test al, 0x20
        jnz L_4290a0
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4290cc:
        mov esi, dword ptr [eax + 0x8]
        test esi, esi
        jnz L_4290dd
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4290dd:
        push eax
        mov eax, dword ptr [ebp]
        add eax, 0x30
        push eax
        call dword ptr [list_next]
        add esp, 0x8
        test eax, eax
        jz L_4290fa
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x64], eax
        jmp L_4290fe
    L_4290fa:
        mov eax, dword ptr [esp + 0x64]
    L_4290fe:
        test edi, edi
        jz L_4291f6
        test eax, eax
        jnz L_42912c
        lea ecx, dword ptr [esi + 0x18]
        lea edx, dword ptr [esp + 0x64]
        push ecx
        push edx
        push ebp
        call dword ptr [wounded_pow_load_42bef0]
        add esp, 0xc
        test eax, eax
        jnz L_429128
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_429128:
        mov eax, dword ptr [esp + 0x64]
    L_42912c:
        push eax
        push ebp
        call dword ptr [wound_events_init_42bfd0]
        add esp, 0x8
        test eax, eax
        jnz L_429142
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_429142:
        mov ecx, dword ptr [esp + 0x64]
        lea eax, dword ptr [esi + 0x18]
        add ecx, 0x18
        push 0x0
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        mov edx, dword ptr [esp + 0x68]
        lea ecx, dword ptr [esi + 0x24]
        add edx, 0x24
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov eax, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], eax
        mov ecx, dword ptr [ecx + 0xc]
        mov dword ptr [edx + 0xc], ecx
        mov eax, dword ptr [esp + 0x68]
        mov edx, dword ptr [esi + 0x34]
        mov dword ptr [eax + 0x34], edx
        mov edx, dword ptr [ebp + 0x2c]
        mov eax, dword ptr [esp + 0x68]
        or edx, 0x60
        mov dword ptr [ebp + 0x2c], edx
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xffffffbf
        mov dword ptr [eax + 0xc], ecx
        mov ebx, dword ptr [esi + 0xc]
        or ebx, 0x40
        mov dword ptr [esi + 0xc], ebx
        mov ecx, dword ptr [ebp + 0x1f8]
        mov eax, dword ptr [esp + 0x68]
        mov edx, dword ptr [ecx]
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [ebp + 0x1f8]
        mov eax, dword ptr [esp + 0x70]
        push 0x3f800000
        push 0x3
        mov edx, dword ptr [ecx]
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [ebp]
        push ecx
        call dword ptr [dispatch_12a_pop_until_49b020]
        add esp, 0x2c
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4291f6:
        test eax, eax
        jnz L_429218
        mov ecx, dword ptr [esi + 0xc]
        and ecx, 0xffffffbf
        mov dword ptr [esi + 0xc], ecx
        mov eax, dword ptr [ebp + 0x2c]
        and al, 0x9f
        mov dword ptr [ebp + 0x2c], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_429218:
        test byte ptr [ebp + 0x2c], 0x40
        jz L_429257
        mov edx, dword ptr [ebp + 0x1f8]
        push 0x0
        mov ecx, dword ptr [edx + 0x8]
        push ecx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [ebp + 0x1f8]
        mov ecx, dword ptr [esp + 0x70]
        push 0x3f800000
        push 0x9
        mov eax, dword ptr [edx + 0x8]
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
    L_429257:
        mov eax, dword ptr [ebp + 0x2c]
        and al, 0xbf
        mov dword ptr [ebp + 0x2c], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_42926c:
        mov edx, dword ptr [ebp]
        push edx
        call dword ptr [list_last_or_dispatch_12a_49ae40]
        mov ecx, dword ptr [esp + 0x74]
        add esp, 0x4
        test ecx, ecx
        jz L_428753
        test eax, eax
        jz L_428753
        mov edx, dword ptr [eax + 0x8]
        lea esi, dword ptr [ecx + 0x10]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x10]
        mov dword ptr [ecx + 0x8], edx
        mov edx, dword ptr [eax + 0xc]
        mov dword ptr [ecx + 0x4], edx
        mov edx, dword ptr [eax + 0x34]
        mov dword ptr [ecx + 0x2c], edx
        mov edx, dword ptr [eax + 0x14]
        mov dword ptr [ecx + 0xc], edx
        mov edx, dword ptr [eax + 0x30]
        mov dword ptr [ecx + 0x28], edx
        lea edx, dword ptr [eax + 0x18]
        add eax, 0x24
        add ecx, 0x1c
        mov edi, dword ptr [edx]
        mov dword ptr [esi], edi
        mov edi, dword ptr [edx + 0x4]
        mov dword ptr [esi + 0x4], edi
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esi + 0x8], edx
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
        add esp, 0x50
        ret
    L_4292e8:
        test ebx, ebx
        jz L_42959f
        mov ecx, dword ptr [ebx]
        mov dword ptr [esp + 0x10], ecx
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_429311
        mov dword ptr [esp + 0x10], 0x0
        jmp L_42932a
    L_429311:
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_42932a
        mov dword ptr [esp + 0x10], 0x3f800000
    L_42932a:
        mov edx, dword ptr [ebp]
        push 0x0
        push 0x0
        push 0x216
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_42935f
        mov ecx, dword ptr [eax + 0xdc]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [ecx + 0x144]
        fstp dword ptr [eax + 0x134]
    L_42935f:
        mov edx, dword ptr [ebp]
        add edx, 0xd0
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        mov esi, 0x2000000
        test eax, eax
        jz L_4293da
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_4293da
        mov eax, dword ptr [eax + 0x8]
        test eax, eax
        jz L_4293da
        mov ecx, dword ptr [eax + 0xdc]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [ecx + 0x138]
        fstp dword ptr [eax + 0x128]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [ecx + 0x13c]
        fstp dword ptr [eax + 0x12c]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [ecx + 0x140]
        fstp dword ptr [eax + 0x130]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [ecx + 0x144]
        or dword ptr [eax + 0xc], esi
        fstp dword ptr [eax + 0x134]
    L_4293da:
        cmp dword ptr [esp + 0x74], 0x1
        jnz L_42959f
        mov eax, dword ptr [ebp]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_42959f
        mov ecx, dword ptr [ebp]
        push eax
        add ecx, 0x30
        push ecx
        call dword ptr [list_next]
        add esp, 0x8
        test eax, eax
        jz L_42959f
        mov eax, dword ptr [eax + 0x8]
        test eax, eax
        jz L_42959f
        mov ecx, dword ptr [eax + 0xdc]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [ecx + 0x138]
        fstp dword ptr [eax + 0x128]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [ecx + 0x13c]
        fstp dword ptr [eax + 0x12c]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [ecx + 0x140]
        fstp dword ptr [eax + 0x130]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [ecx + 0x144]
        or dword ptr [eax + 0xc], esi
        fstp dword ptr [eax + 0x134]
        jmp L_4295a7
    L_42946d:
        mov edx, dword ptr [ebp]
        xor esi, esi
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_429499
        push eax
        mov eax, dword ptr [ebp]
        add eax, 0x30
        push eax
        call dword ptr [list_next]
        add esp, 0x8
        test eax, eax
        jz L_429499
        mov esi, dword ptr [eax + 0x8]
    L_429499:
        mov eax, esi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4294a3:
        mov eax, dword ptr [ebp + 0x2c]
        cmp ebx, 0x1
        jnz L_4294b8
        or eax, 0x10000
        mov dword ptr [ebp + 0x2c], eax
        jmp L_4295a7
    L_4294b8:
        and eax, 0xfffeffff
        mov dword ptr [ebp + 0x2c], eax
        jmp L_4295a7
    L_4294c5:
        push 0x18
        push ebp
        mov dword ptr [ebp + 0x50], 0x3
        call dword ptr [table_entry_at_423040]
        push 0x18
        push ebp
        mov dword ptr [ebp + 0xa8], eax
        call dword ptr [table_entry_at_423040]
        mov ecx, dword ptr [ebp]
        mov dword ptr [ebp + 0xa4], eax
        mov eax, 0x1
        push 0x0
        mov dword ptr [ebp + 0xc4], eax
        mov dword ptr [ebp + 0xc0], eax
        mov edx, dword ptr [ecx + 0xcc]
        push 0x0
        push 0x216
        push edx
        call dword ptr [input_dispatch]
        mov esi, eax
        add esp, 0x20
        test esi, esi
        jz L_42959f
        push esi
        push ebp
        call dword ptr [yaw_sincos_set_420980]
        mov eax, dword ptr [ebp + 0xa8]
        mov ecx, dword ptr [ebp + 0xb0]
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        push esi
        call dword ptr [spw_list_set_fields_5404a0]
        mov edx, dword ptr [ebp + 0xa8]
        push 0x3f800000
        push edx
        push esi
        call dword ptr [spw_set_slot_speed]
        mov eax, dword ptr [ebp + 0xa4]
        mov ecx, dword ptr [ebp + 0xac]
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        push esi
        call dword ptr [spw_list_set_fields_5404a0]
        mov edx, dword ptr [ebp + 0xa4]
        add esp, 0x44
        push 0x3f800000
        push edx
        push esi
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        jmp L_4295a7
    L_42958b:
        cmp ebx, dword ptr [ebp + 0xdc]
        jnz L_42959f
        mov dword ptr [ebp + 0xdc], 0xffffffff
        jmp L_4295a7
    L_42959f:
        mov edi, dword ptr [esp + 0x6c]
        mov ebx, dword ptr [esp + 0x70]
    L_4295a7:
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x80]
        mov eax, esp
        mov edx, dword ptr [esp + 0x74]
        push edx
        mov dword ptr [eax], edi
        mov dword ptr [eax + 0x4], ebx
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esp + 0x74]
        push eax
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
RE_HOOK(0x427ad0, unit_message_427ad0, "8b 44 24 04 83 ec 50 8b 48 2c");
