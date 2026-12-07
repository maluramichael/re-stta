// Nachbauten aus dem Adressbereich 0x510000 bis 0x51ffff (Welle 20, Paket 6, große Funktionen als naked asm),
// Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include "switch_tables.h"

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

auto* const entries_resolve_type8_pairs_51ca70 = re::orig<int __cdecl(int, uint32_t, int)>(0x51ca70);
auto* const timer_add_537610 = re::orig<int __cdecl(void*, int, int, int)>(0x537610);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
auto* const node_move_children_and_requeue_53f1f0 = re::orig<int __cdecl(void*)>(0x53f1f0);
auto* const node_slot_release_30_5165f0 = re::orig<int __cdecl(uint8_t* p, int idx)>(0x5165f0);
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const sample_stop_4f4c70 = re::orig<int __cdecl(int)>(0x4f4c70);
auto* const timer_delete = re::orig<void __cdecl(void* timer)>(0x537560);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const sound_set_entry_vec3_4f55d0 = re::orig<int* __cdecl(int, const void*)>(0x4f55d0);
auto* const global_5b7f18_get = re::orig<int __cdecl()>(0x4f0090);
auto* const euler_xyz_to_quat_53d170 = re::orig<void __cdecl(const float*, float*)>(0x53d170);
auto* const cast_vector_from_quat_4704a0 = re::orig<void __cdecl(int, int)>(0x4704a0);
auto* const spw_find_named_child_then_541430_541a60 = re::orig<int __cdecl(int, const char*, void*, int*)>(0x541a60);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const thrustmain_draw_516ff0 = re::orig<int __cdecl(uint8_t* arg, uint8_t* obj)>(0x516ff0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const file_load_dispatch_wrapper_545d20 =
    re::orig<int __cdecl(const char* path, void* display, int* out, int a)>(0x545d20);
auto* const dynamic_object_create_5400b0 = re::orig<int __cdecl(int, int, int, int, int, int)>(0x5400b0);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const set_name_field_148_542720 = re::orig<char* __cdecl(int, const char*)>(0x542720);
auto* const sound_play_plain_volume_4f4c10 = re::orig<int __cdecl(int, const void*)>(0x4f4c10);
auto* const spw_find_trace_by_name_5401a0 = re::orig<int __cdecl(void*, const char*)>(0x5401a0);
auto* const call_5421a0_cb516e40_516e10 = re::orig<int __cdecl(void* p)>(0x516e10);
auto* const entry_find_or_create_511c10 = re::orig<int __cdecl(int, int*, int)>(0x511c10);
auto* const global_5b7f1c_get = re::orig<int __cdecl()>(0x4f00b0);
auto* const node_acquire_491fa0 =
    re::orig<void* __cdecl(int list, int a2, int* counter, int a4, uint32_t flags)>(0x491fa0);
auto* const node_slot_acquire_30_5165a0 = re::orig<int __cdecl(int a1, uint8_t* p, int idx)>(0x5165a0);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);
auto* const quat_rotate_vec3_53d050 = re::orig<float* __cdecl(const float*, const float*, float*)>(0x53d050);
auto* const global_5b7e88_get = re::orig<void* __cdecl()>(0x4effd0);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const list_28_find_by_name_542750 = re::orig<void* __cdecl(uint8_t*, const char*)>(0x542750);
auto* const entries_clear_bit1_by_key_51cba0 = re::orig<int __cdecl(int, int)>(0x51cba0);
auto* const node_recycle_by_key_511d90 = re::orig<int __cdecl(int)>(0x511d90);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);  // Ergebnis in ST0
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);                  // Ergebnis in ST0
auto* const fpu_atan2 = re::orig<double __cdecl(float, float)>(0x53c590);        // Ergebnis in ST0
auto* const table_entry_by_name_51bb70 = re::orig<char* __cdecl(uint8_t*, const char*)>(0x51bb70);
auto* const global_5b7ecc_get = re::orig<int __cdecl()>(0x4f0030);
auto* const global_5b1908_get = re::orig<int __cdecl()>(0x402d40);
auto* const text_lines_format_at_481a40 = re::orig<int __cdecl(int, int, const char*, int)>(0x481a40);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const stack_top_53c8f0 = re::orig<void* __cdecl(void*)>(0x53c8f0);
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);  // Ergebnis in ST0
auto* const light_entry_add_53ed30 = re::orig<void* __cdecl(int, const uint32_t*, float, uint32_t, int, int)>(0x53ed30);
auto* const copy3_to_28_53f260 = re::orig<void* __cdecl(void*, const int*)>(0x53f260);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);  // Ergebnis in ST0
auto* const field70_set_reciprocal_53f2c0 = re::orig<void __cdecl(void*, float)>(0x53f2c0);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);  // Argument und Ergebnis über ST0 / EAX
}  // namespace

int __cdecl ds10ship_thrusters_5155d0(void* data, void* state, int which);

// DS10-Schiff: Nachrichtenfunktion (self+0x2c -> +0x8 = Zustand st, Sprungtabellen 0x515548/0x51556c/0x51558c als
// cmp/je-Kette). Erzeugen (StartBackThrusters, Timer, Sprite thrusters2.ppm), Abschuss ("DS10ship killed!"),
// Rahmen-Update (Sound, Lage, Bremsdüse), Schubdüsen über 0x5155d0, Modell Export/Pows/DS10.pow laden,
// Tür/Landung/Objektmeldungen; am Ende immer 0x538140. Rückgabe: EAX wie im Original (Ergebnis von 0x538140).
// x87/Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur
// DS-Präfix, call über Zeiger und Sprungtabellen als cmp/je-Kette).
// FUNCTION: STTA 0x514780
__declspec(naked) int __cdecl ds10ship_message_514780(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x15c
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x16c]
        mov ebp, dword ptr [esp + 0x178]
        push edi
        mov eax, dword ptr [esi + 0x2c]
        mov edi, dword ptr [esp + 0x180]
        mov ebx, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x178]
        cmp eax, 0xc13
        ja L_514ad2
        cmp eax, 0xc13
        jz L_514abe
        dec eax
        cmp eax, 0xf
        ja L_515509
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_51555c]
        cmp ecx, 0
        je L_5147db
        cmp ecx, 1
        je L_514883
        cmp ecx, 2
        je L_514910
        cmp ecx, 3
        je L_514a41
        cmp ecx, 4
        je L_515509
        int 3  // Sprungtabelle 0x515548 (5 Einträge), ecx vorher geprüft
    L_5147db:
        mov dword ptr [ebx + 0xc], ebp
        mov edx, dword ptr [edi]
        push 0x10
        push 0x58a468
        push ebp
        mov dword ptr [ebx + 0x10], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        xor edi, edi
        push 0x1
        push edi
        push 0x1
        push esi
        call dword ptr [timer_add_537610]
        mov dword ptr [ebx], eax
        xor eax, eax
        mov dword ptr [ebx + 0x30], eax
        push 0x13
        mov dword ptr [ebx + 0x34], eax
        mov dword ptr [ebx + 0x50], edi
        mov dword ptr [ebx + 0x54], edi
        mov dword ptr [ebx + 0x5c], 0x3f800000
        mov dword ptr [ebx + 0xbc], edi
        mov dword ptr [ebx + 0xb8], edi
        call dword ptr [table_5bb148_int]
        add esp, 0x20
        cmp eax, edi
        jz L_514836
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [ebx + 0x58], ecx
        jmp L_514839
    L_514836:
        mov dword ptr [ebx + 0x58], edi
    L_514839:
        lea edi, dword ptr [ebx + 0x6c]
        mov ecx, 0x8
        xor eax, eax
        rep stosd
        call dword ptr [display_get]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [ebx + 0x2c]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x561218
        call dword ptr [display_get]
        push eax
        call dword ptr [edi + 0x7c]
        add esp, 0x10
        mov dword ptr [ebx + 0x68], 0xffffffff
        mov dword ptr [ebx + 0x94], 0x0
        mov dword ptr [ebx + 0x98], esi
        jmp L_515509
    L_514883:
        lea esi, dword ptr [ebx + 0x6c]
        mov edi, 0x8
    L_51488b:
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_51489a
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
    L_51489a:
        add esi, 0x4
        dec edi
        jnz L_51488b
        xor esi, esi
    L_5148a2:
        push esi
        push ebx
        call dword ptr [node_slot_release_30_5165f0]
        add esp, 0x8
        inc esi
        cmp esi, 0x2
        jc L_5148a2
        mov eax, dword ptr [ebx + 0xbc]
        xor esi, esi
        cmp eax, esi
        jz L_5148cd
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [ebx + 0xbc], esi
    L_5148cd:
        mov eax, dword ptr [ebx + 0x68]
        cmp eax, esi
        jl L_5148e4
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [ebx + 0x68], 0xffffffff
    L_5148e4:
        mov eax, dword ptr [ebx]
        cmp eax, esi
        jz L_5148f5
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [ebx], esi
    L_5148f5:
        push 0x58a5e4
        mov dword ptr [ebx + 0x14], esi
        mov dword ptr [ebx + 0xb4], esi
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_515509
    L_514910:
        mov eax, dword ptr [ebx + 0x68]
        test eax, eax
        jl L_514927
        mov ecx, dword ptr [ebx + 0x10]
        add ecx, 0x44
        push ecx
        push eax
        call dword ptr [sound_set_entry_vec3_4f55d0]
        add esp, 0x8
    L_514927:
        mov eax, dword ptr [ebx + 0x94]
        test eax, eax
        jz L_51497e
        call dword ptr [global_5b7f18_get]
        test eax, eax
        jz L_51497e
        mov ecx, dword ptr [ebx + 0x14]
        test ecx, ecx
        jz L_51497e
        fld dword ptr [ecx + 0x18]
        fadd dword ptr [ebx + 0x9c]
        add eax, 0x24
        push eax
        fstp dword ptr [eax - 0xc]
        mov edx, dword ptr [ebx + 0x14]
        fld dword ptr [ebx + 0xa0]
        fadd dword ptr [edx + 0x1c]
        lea edx, dword ptr [ebx + 0xa8]
        push edx
        fstp dword ptr [eax - 0x8]
        mov ecx, dword ptr [ebx + 0x14]
        fld dword ptr [ebx + 0xa4]
        fadd dword ptr [ecx + 0x20]
        fstp dword ptr [eax - 0x4]
        call dword ptr [euler_xyz_to_quat_53d170]
        add esp, 0x8
    L_51497e:
        mov eax, dword ptr [ebx + 0x14]
        test eax, eax
        jz L_515509
        mov ecx, dword ptr [ebx + 0xb4]
        push ecx
        push eax
        call dword ptr [cast_vector_from_quat_4704a0]
        mov ecx, dword ptr ds:[0x58a434]
        lea edx, dword ptr [esp + 0x30]
        lea eax, dword ptr [esp + 0x34]
        push edx
        mov edx, dword ptr [ebx + 0x14]
        push eax
        push ecx
        push edx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x18
        test eax, eax
        jnz L_5149c3
        mov dword ptr [ebx + 0x5c], 0x3f800000
        jmp L_515509
    L_5149c3:
        mov eax, dword ptr [esp + 0x5c]
        mov ecx, dword ptr [esp + 0x60]
        mov edx, dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x1c], eax
        mov dword ptr [esp + 0x10], eax
        lea eax, dword ptr [esp + 0x10]
        push eax
        mov dword ptr [esp + 0x24], ecx
        mov dword ptr [esp + 0x28], edx
        mov dword ptr [esp + 0x18], ecx
        mov dword ptr [esp + 0x1c], edx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [grid_tri_height_544540]
        add esp, 0x8
        test eax, eax
        jnz L_514a05
        mov dword ptr [ebx + 0x5c], 0x3f800000
    L_514a05:
        fld dword ptr [esp + 0x24]
        fsub dword ptr [esp + 0x18]
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_514a1c
        fchs
    L_514a1c:
        fcom dword ptr ds:[0x55c570]
        fnstsw ax
        test ah, 0x1
        jz L_515507
        fsub dword ptr ds:[0x55c30c]
        fmul dword ptr ds:[0x55c950]
        fstp dword ptr [ebx + 0x5c]
        jmp L_515509
    L_514a41:
        mov eax, dword ptr [ebx + 0x14]
        test eax, eax
        jz L_515509
        mov eax, dword ptr [ebp + 0x10]
        sub eax, 0x0
        jz L_514aa2
        dec eax
        jz L_514a86
        dec eax
        jnz L_515509
        mov eax, dword ptr [ebx + 0xbc]
        test eax, eax
        jz L_515509
        mov eax, dword ptr [ebx + 0x34]
        test eax, eax
        jnz L_515509
        push ebx
        push ebp
        call dword ptr [thrustmain_draw_516ff0]
        add esp, 0x8
        jmp L_515509
    L_514a86:
        mov eax, dword ptr [ebx + 0x34]
        test eax, eax
        jz L_515509
        push 0x1
        push ebx
        push ebp
        call ds10ship_thrusters_5155d0
        add esp, 0xc
        jmp L_515509
    L_514aa2:
        mov eax, dword ptr [ebx + 0x30]
        test eax, eax
        jz L_515509
        push 0x0
        push ebx
        push ebp
        call ds10ship_thrusters_5155d0
        add esp, 0xc
        jmp L_515509
    L_514abe:
        push 0x0
        push 0x0
        push 0x2
        push esi
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_515509
    L_514ad2:
        add eax, 0xfffff3ec
        cmp eax, 0x7
        ja L_515509
        cmp eax, 0
        je L_514c33
        cmp eax, 1
        je L_515509
        cmp eax, 2
        je L_515509
        cmp eax, 3
        je L_515509
        cmp eax, 4
        je L_515509
        cmp eax, 5
        je L_514ae7
        cmp eax, 6
        je L_51532a
        cmp eax, 7
        je L_515339
        int 3  // Sprungtabelle 0x51556c (8 Einträge), eax vorher geprüft
    L_514ae7:
        lea ecx, dword ptr [esp + 0x28]
        push 0x3f800000
        push ecx
        call dword ptr [display_get]
        push eax
        push 0x5657dc
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov edx, dword ptr [esp + 0x190]
        add esp, 0x10
        mov ecx, 0x8
        lea edi, dword ptr [esp + 0x2c]
        lea esi, dword ptr [edx + 0x44]
        lea eax, dword ptr [esp + 0x2c]
        rep movsd
        mov ecx, dword ptr [esp + 0x28]
        push 0x0
        push eax
        push 0x0
        push 0x0
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        add esp, 0x18
        mov dword ptr [ebx + 0x14], eax
        test eax, eax
        mov esi, 0x8000000
        jz L_514b46
        or dword ptr [eax + 0xc], esi
    L_514b46:
        mov edx, dword ptr [ebx + 0x14]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push 0x0
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [ebx + 0x14]
        push ebp
        push eax
        call dword ptr [set_name_field_148_542720]
        mov ecx, dword ptr [ebx + 0x14]
        push ecx
        push 0x58a5c8
        call dword ptr [bt_log]
        mov eax, dword ptr [ebx + 0x14]
        add esp, 0x2c
        mov ecx, dword ptr [eax + 0xc]
        or ecx, esi
        mov dword ptr [eax + 0xc], ecx
        mov edx, dword ptr [ebx + 0x14]
        mov dword ptr [edx + 0xcc], 0x41a00000
        mov eax, dword ptr [ebx + 0x68]
        test eax, eax
        jge L_514bb2
        mov eax, dword ptr [ebx + 0x10]
        add eax, 0x44
        push eax
        push 0x2e7
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0x8
        mov dword ptr [ebx + 0x68], eax
    L_514bb2:
        mov esi, 0x58a420
        lea edi, dword ptr [ebx + 0x18]
    L_514bba:
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ebx + 0x14]
        push ecx
        push edx
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [edi], eax
        add esi, 0x4
        add esp, 0x8
        add edi, 0x4
        cmp esi, 0x58a434
        jc L_514bba
        mov eax, dword ptr [ebx + 0x14]
        test eax, eax
        jz L_514be9
        push ebx
        call dword ptr [call_5421a0_cb516e40_516e10]
        add esp, 0x4
    L_514be9:
        mov ecx, dword ptr [ebx + 0x14]
        lea eax, dword ptr [ebx + 0xb4]
        push 0x1
        push eax
        push ecx
        call dword ptr [entry_find_or_create_511c10]
        mov eax, dword ptr [ebx + 0xbc]
        add esp, 0xc
        test eax, eax
        jnz L_515509
        mov edx, dword ptr [esp + 0x170]
        push 0x1
        push 0x2
        push 0x0
        push edx
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [ebx + 0xbc], eax
        jmp L_515509
    L_514c33:
        mov eax, dword ptr [edi + 0xc]
        cmp eax, 0xf
        ja L_51530d
        cmp eax, 0
        je L_514c46
        cmp eax, 1
        je L_514c57
        cmp eax, 2
        je L_514c67
        cmp eax, 3
        je L_514c78
        cmp eax, 4
        je L_515128
        cmp eax, 5
        je L_51529c
        cmp eax, 6
        je L_514cab
        cmp eax, 7
        je L_514cf0
        cmp eax, 8
        je L_514d35
        cmp eax, 9
        je L_514d9c
        cmp eax, 10
        je L_514e57
        cmp eax, 11
        je L_514e88
        cmp eax, 12
        je L_514efe
        cmp eax, 13
        je L_51530d
        cmp eax, 14
        je L_514f12
        cmp eax, 15
        je L_5150c2
        int 3  // Sprungtabelle 0x51558c (16 Einträge), eax vorher geprüft
    L_514c46:
        push 0x1
        push ebx
        push esi
        call dword ptr [node_slot_acquire_30_5165a0]
        add esp, 0xc
        jmp L_51530d
    L_514c57:
        push 0x1
        push ebx
        call dword ptr [node_slot_release_30_5165f0]
        add esp, 0x8
        jmp L_51530d
    L_514c67:
        push 0x0
        push ebx
        push esi
        call dword ptr [node_slot_acquire_30_5165a0]
        add esp, 0xc
        jmp L_51530d
    L_514c78:
        push 0x0
        push ebx
        call dword ptr [node_slot_release_30_5165f0]
        add esp, 0x8
        lea esi, dword ptr [ebx + 0x6c]
        mov edi, 0x8
    L_514c8b:
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_514c9a
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
    L_514c9a:
        mov dword ptr [esi], 0x0
        add esi, 0x4
        dec edi
        jnz L_514c8b
        jmp L_51530d
    L_514cab:
        mov eax, dword ptr [ebx + 0x28]
        mov ecx, dword ptr [ebx + 0x14]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [ebx + 0x28]
        mov eax, dword ptr [ebx + 0x14]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [ebx + 0x10]
        add ecx, 0x44
        push ecx
        push 0x305
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0x30
        jmp L_51530d
    L_514cf0:
        mov edx, dword ptr [ebx + 0x1c]
        mov eax, dword ptr [ebx + 0x14]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [ebx + 0x1c]
        mov edx, dword ptr [ebx + 0x14]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [ebx + 0x10]
        add eax, 0x44
        push eax
        push 0x306
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0x30
        jmp L_51530d
    L_514d35:
        mov ecx, dword ptr [ebx + 0x20]
        mov edx, dword ptr [ebx + 0x14]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [ebx + 0x20]
        mov ecx, dword ptr [ebx + 0x14]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [ebx + 0x10]
        add edx, 0x44
        push edx
        push 0x308
        call dword ptr [sound_play_plain_volume_4f4c10]
        mov eax, dword ptr [ebx + 0x68]
        add esp, 0x30
        test eax, eax
        mov dword ptr [ebx + 0x60], 0x0
        jl L_51530d
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [ebx + 0x68], 0xffffffff
        jmp L_51530d
    L_514d9c:
        mov eax, dword ptr [ebx + 0x24]
        mov ecx, dword ptr [ebx + 0x14]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [ebx + 0x24]
        mov eax, dword ptr [ebx + 0x14]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [ebx + 0x14]
        add esp, 0x20
        sub esp, 0x8
        fld dword ptr [eax + 0x20]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [eax + 0x1c]
        fstp qword ptr [esp]
        fld dword ptr [eax + 0x18]
        sub esp, 0x8
        fstp qword ptr [esp]
        push 0x58a59c
        call dword ptr [bt_log]
        mov eax, dword ptr [ebx + 0x14]
        lea ecx, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x38]
        push ecx
        add eax, 0x24
        push edx
        push eax
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0xbf800000
        mov dword ptr [esp + 0x4c], 0x0
        call dword ptr [quat_rotate_vec3_53d050]
        mov edx, dword ptr [ebx + 0x14]
        add esp, 0x28
        lea ecx, dword ptr [esp + 0x10]
        add edx, 0x18
        push ecx
        push edx
        push 0x915
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [ebx + 0x10]
        add eax, 0x44
        push eax
        push 0x309
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0x18
        jmp L_51530d
    L_514e57:
        mov ecx, dword ptr [ebx + 0x18]
        mov edx, dword ptr [ebx + 0x14]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [ebx + 0x18]
        mov ecx, dword ptr [ebx + 0x14]
        push 0x0
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x28
        jmp L_51530d
    L_514e88:
        mov edx, dword ptr [ebx + 0x28]
        mov eax, dword ptr [ebx + 0x14]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [ebx + 0x28]
        mov edx, dword ptr [ebx + 0x14]
        push 0x0
        push 0x0
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [ebx + 0x14]
        add esp, 0x20
        sub esp, 0x8
        fld dword ptr [eax + 0x20]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [eax + 0x1c]
        fstp qword ptr [esp]
        fld dword ptr [eax + 0x18]
        sub esp, 0x8
        fstp qword ptr [esp]
        push 0x58a574
        call dword ptr [bt_log]
        mov eax, dword ptr [ebx + 0x14]
        add esp, 0x1c
        add eax, 0x18
        push 0x0
        push eax
        push 0x917
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_51530d
    L_514efe:
        push 0x0
        push 0x0
        push 0x2
        push esi
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_51530d
    L_514f12:
        mov edx, dword ptr [edi + 0x18]
        lea ecx, dword ptr [esp + 0x6c]
        push ecx
        push 0x56477c
        push edx
        call dword ptr [crt_sscanf_54d6d9]
        lea eax, dword ptr [esp + 0x78]
        push eax
        push 0x58a54c
        call dword ptr [bt_log]
        add esp, 0x14
        lea ecx, dword ptr [esp + 0x6c]
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_28_find_by_name_542750]
        add esp, 0x8
        mov dword ptr [ebx + 0x14], eax
        test eax, eax
        jnz L_515041
        lea edx, dword ptr [esp + 0x28]
        push 0x3f800000
        push edx
        call dword ptr [display_get]
        push eax
        push 0x5657dc
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, dword ptr [esp + 0x38]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x40], 0x0
        push 0x0
        push eax
        push 0x0
        push 0x0
        push ecx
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
        mov dword ptr [ebx + 0x14], eax
        test eax, eax
        jz L_514fde
        or dword ptr [eax + 0xc], 0x8000000
    L_514fde:
        mov edx, dword ptr [ebx + 0x14]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push 0x0
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [ebx + 0x14]
        lea eax, dword ptr [esp + 0x88]
        push eax
        push ecx
        call dword ptr [set_name_field_148_542720]
        mov eax, dword ptr [ebx + 0x14]
        lea edx, dword ptr [esp + 0x90]
        push edx
        push eax
        push 0x58a52c
        call dword ptr [bt_log]
        mov eax, dword ptr [ebx + 0x68]
        add esp, 0x30
        test eax, eax
        jge L_515041
        mov ecx, dword ptr [ebx + 0x10]
        add ecx, 0x44
        push ecx
        push 0x307
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0x8
        mov dword ptr [ebx + 0x68], eax
    L_515041:
        mov esi, 0x58a420
        lea edi, dword ptr [ebx + 0x18]
    L_515049:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [ebx + 0x14]
        push edx
        push eax
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [edi], eax
        add esi, 0x4
        add esp, 0x8
        add edi, 0x4
        cmp esi, 0x58a434
        jc L_515049
        mov eax, dword ptr [ebx + 0x14]
        test eax, eax
        jz L_515078
        push ebx
        call dword ptr [call_5421a0_cb516e40_516e10]
        add esp, 0x4
    L_515078:
        mov edx, dword ptr [ebx + 0x14]
        lea ecx, dword ptr [ebx + 0xb4]
        push 0x1
        push ecx
        push edx
        call dword ptr [entry_find_or_create_511c10]
        mov eax, dword ptr [ebx + 0xbc]
        add esp, 0xc
        test eax, eax
        jnz L_51530d
        mov eax, dword ptr [esp + 0x170]
        push 0x1
        push 0x2
        push 0x0
        push eax
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [ebx + 0xbc], eax
        jmp L_51530d
    L_5150c2:
        mov edx, dword ptr [esp + 0x180]
        lea ecx, dword ptr [esp + 0x6c]
        push ecx
        push 0x56477c
        mov eax, dword ptr [edx + 0x18]
        push eax
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0xc
        lea ecx, dword ptr [esp + 0x6c]
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_28_find_by_name_542750]
        mov esi, eax
        xor edi, edi
        add esp, 0x8
        cmp esi, edi
        jz L_51511a
        mov edx, dword ptr [esp + 0x170]
        push esi
        mov eax, dword ptr [edx + 0x14]
        push eax
        call dword ptr [entries_clear_bit1_by_key_51cba0]
        push esi
        call dword ptr [node_recycle_by_key_511d90]
        push esi
        call dword ptr [spw_object_free_53f970]
        add esp, 0x10
    L_51511a:
        mov dword ptr [ebx + 0x14], edi
        mov dword ptr [ebx + 0xb4], edi
        jmp L_51530d
    L_515128:
        lea ecx, dword ptr [esp + 0x6c]
        lea edx, dword ptr [esp + 0x1c]
        push ecx
        lea eax, dword ptr [esp + 0x24]
        push edx
        lea ecx, dword ptr [esp + 0x2c]
        push eax
        lea edx, dword ptr [esp + 0x24]
        push ecx
        lea eax, dword ptr [esp + 0x24]
        push edx
        mov edx, dword ptr [edi + 0x18]
        lea ecx, dword ptr [esp + 0x24]
        push eax
        push ecx
        push 0x58a514
        push edx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x24
        cmp eax, 0x7
        jz L_5151b8
        mov ecx, dword ptr ds:[0x58a344]
        mov dx, word ptr ds:[0x58a348]
        mov dword ptr [esp + 0x6c], ecx
        mov cl, byte ptr ds:[0x58a34a]
        cmp eax, 0x6
        mov word ptr [esp + 0x70], dx
        mov byte ptr [esp + 0x72], cl
        jz L_5151b8
        mov dword ptr [esp + 0x10], 0x41f00000
        mov dword ptr [esp + 0x14], 0x42080000
        mov dword ptr [esp + 0x18], 0x42200000
        mov dword ptr [esp + 0x1c], 0x0
        mov dword ptr [esp + 0x20], 0x0
        mov dword ptr [esp + 0x24], 0x0
        jmp L_5151e2
    L_5151b8:
        fld dword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c368]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c368]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c368]
        fstp dword ptr [esp + 0x24]
    L_5151e2:
        mov eax, dword ptr [esp + 0x10]
        mov ecx, dword ptr [esp + 0x14]
        lea edx, dword ptr [ebx + 0x9c]
        mov dword ptr [ebx + 0x9c], eax
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [edx + 0x4], ecx
        lea ecx, dword ptr [esp + 0x10]
        push ecx
        mov dword ptr [edx + 0x8], eax
        call dword ptr [vec3_normalize_53ca50]
        fstp st
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esp + 0x1c]
        mov edx, dword ptr [esp + 0x1c]
        push edx
        call dword ptr [fpu_sin]
        fadd dword ptr ds:[0x55c3c0]
        mov ecx, dword ptr [esp + 0x18]
        mov edx, dword ptr [esp + 0x1c]
        mov eax, dword ptr [esp + 0x28]
        push ecx
        push edx
        mov dword ptr [ebx + 0xac], eax
        fstp dword ptr [ebx + 0xa8]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [ebx + 0xa8]
        fstp dword ptr [ebx + 0xa8]
        call dword ptr [fpu_atan2]
        fsub dword ptr ds:[0x55c3c0]
        mov ecx, dword ptr [ebx + 0xc]
        lea eax, dword ptr [esp + 0x7c]
        push eax
        push ecx
        fadd dword ptr [esp + 0x3c]
        fstp dword ptr [ebx + 0xb0]
        call dword ptr [table_entry_by_name_51bb70]
        add esp, 0x18
        test eax, eax
        jz L_51530d
        jmp L_5152cc
    L_51529c:
        mov eax, dword ptr [edi + 0x18]
        lea edx, dword ptr [esp + 0x6c]
        push edx
        push 0x56477c
        push eax
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_51530d
        mov edx, dword ptr [ebx + 0xc]
        lea ecx, dword ptr [esp + 0x6c]
        push ecx
        push edx
        call dword ptr [table_entry_by_name_51bb70]
        add esp, 0x8
        test eax, eax
        jz L_51530d
    L_5152cc:
        mov ecx, dword ptr [eax + 0x40]
        push 0x0
        and ecx, 0xfffffffe
        push 0x1
        push 0x636
        mov dword ptr [eax + 0x40], ecx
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
        add esp, 0x10
        mov dword ptr [ebx + 0x94], 0x1
    L_51530d:
        mov eax, dword ptr [esp + 0x180]
        mov ecx, dword ptr [eax + 0x18]
        push ecx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_515509
    L_51532a:
        mov dword ptr [ebx + 0x94], 0x0
        jmp L_515509
    L_515339:
        lea esi, dword ptr [ebx + 0x9c]
        mov edx, esi
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x10], eax
        lea eax, dword ptr [esp + 0x10]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x18], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x1c], edx
        call dword ptr [vec3_normalize_53ca50]
        fstp st
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esp + 0x1c]
        mov ecx, dword ptr [esp + 0x1c]
        push ecx
        call dword ptr [fpu_sin]
        fadd dword ptr ds:[0x55c3c0]
        mov edx, dword ptr [esp + 0x18]
        mov eax, dword ptr [esp + 0x1c]
        push edx
        push eax
        fsubr dword ptr [ebx + 0xa8]
        fstp dword ptr [esp + 0x2c]
        call dword ptr [fpu_atan2]
        fsub dword ptr ds:[0x55c3c0]
        mov eax, dword ptr [esp + 0x190]
        mov ecx, esi
        fsubr dword ptr [ebx + 0xb0]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [eax]
        fstp dword ptr [esp + 0x2c]
        fadd dword ptr [eax + 0x8]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [ebp]
        fadd dword ptr [esi]
        fstp dword ptr [esi]
        fld dword ptr [ebp + 0x4]
        fadd dword ptr [ebx + 0xa0]
        fstp dword ptr [ebx + 0xa0]
        fld dword ptr [ebp + 0x8]
        fadd dword ptr [ebx + 0xa4]
        fstp dword ptr [ebx + 0xa4]
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x20], edx
        lea edx, dword ptr [esp + 0x20]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x28], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x2c], ecx
        call dword ptr [vec3_normalize_53ca50]
        fstp st
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x28]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esp + 0x2c]
        mov eax, dword ptr [esp + 0x2c]
        push eax
        call dword ptr [fpu_sin]
        fadd dword ptr ds:[0x55c3c0]
        mov ecx, dword ptr [esp + 0x28]
        mov edx, dword ptr [esp + 0x2c]
        push ecx
        push edx
        mov dword ptr [ebx + 0xac], 0x0
        fstp dword ptr [ebx + 0xa8]
        fld dword ptr [esp + 0x3c]
        fadd dword ptr [ebx + 0xa8]
        fstp dword ptr [ebx + 0xa8]
        call dword ptr [fpu_atan2]
        fsub dword ptr ds:[0x55c3c0]
        add esp, 0x18
        sub esp, 0x8
        fadd dword ptr [esp + 0x34]
        sub esp, 0x8
        fstp dword ptr [ebx + 0xb0]
        fld dword ptr [ebx + 0xa4]
        fstp qword ptr [esp + 0x10]
        fld dword ptr [ebx + 0xa0]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [esi]
        fstp qword ptr [esp]
        push 0x58a334
        push 0xa
        call dword ptr [global_5b1908_get]
        push eax
        call dword ptr [text_lines_format_at_481a40]
        fld dword ptr [esp + 0x48]
        fmul dword ptr ds:[0x55c954]
        add esp, 0x1c
        fstp qword ptr [esp]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c954]
        push 0x0
        push 0x0
        sub esp, 0x8
        fstp qword ptr [esp]
        push 0x58a324
        push 0xb
        call dword ptr [global_5b1908_get]
        push eax
        call dword ptr [text_lines_format_at_481a40]
        add esp, 0x24
        jmp L_515509
    L_515507:
        fstp st
    L_515509:
        mov ecx, dword ptr [esp + 0x178]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x18c]
        mov eax, esp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x17c]
        mov dword ptr [eax + 0x4], ebp
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x180]
        push eax
        push ecx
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
RE_HOOK(0x514780, ds10ship_message_514780, "81 ec 5c 01 00 00");

// DS10-Schiff: Schubdüsen-Effekte (thrustmain1/thrustmain4/thrustbrake1) für den Zustand state aktualisieren, which = 0
// oder 1 (aus 0x514780). Lichter über 0x53ed30, Matrizen über 0x53c7d0/0x53c760, Zufall 0x54e0bf, Lautstärkegrenzen
// 0x55c324/0x55c30c. x87/Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix, call über Zeiger und Sprungtabellen als cmp/je-Kette).
// FUNCTION: STTA 0x5155d0
__declspec(naked) int __cdecl ds10ship_thrusters_5155d0(void* /*data*/, void* /*state*/, int /*which*/) {
    __asm {
        sub esp, 0x134
        push ebx
        push ebp
        push esi
        push edi
        push 0x13
        call dword ptr [table_5bb148_int]
        mov esi, dword ptr [esp + 0x150]
        add esp, 0x4
        mov edx, dword ptr [esi + 0x54]
        inc edx
        mov eax, edx
        mov dword ptr [esi + 0x54], edx
        cmp eax, 0x2
        jnz L_515607
        mov eax, dword ptr [esi + 0x50]
        inc eax
        xor ebp, ebp
        mov dword ptr [esi + 0x50], eax
        mov dword ptr [esi + 0x54], ebp
        jmp L_515609
    L_515607:
        xor ebp, ebp
    L_515609:
        cmp dword ptr [esi + 0x50], 0x6
        jnz L_515612
        mov dword ptr [esi + 0x50], ebp
    L_515612:
        mov eax, dword ptr [esp + 0x148]
        push 0x5d0760
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [ecx + 0x10]
        mov eax, dword ptr [edx + 0x50]
        mov dword ptr [esp + 0xd8], eax
        mov eax, dword ptr [eax + 0x74]
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0xfc], 0x0
        mov dword ptr [esp + 0xdc], ecx
        mov dword ptr [esp + 0x100], 0x0
        mov dword ptr [esp + 0x104], 0xbf800000
        call dword ptr [stack_top_53c8f0]
        push 0x5cee40
        mov edi, eax
        call dword ptr [stack_top_53c8f0]
        mov dword ptr [esp + 0xe4], eax
        lea edx, dword ptr [esp + 0x34]
        lea eax, dword ptr [esp + 0x100]
        push edx
        push eax
        push edi
        call dword ptr [matrix_transform_vec3_53c7d0]
        mov eax, dword ptr [esp + 0x164]
        add esp, 0x14
        cmp eax, ebp
        jnz L_515e24
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [esi + 0x8c]
        fst dword ptr [esi + 0x8c]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_5156c1
        mov dword ptr [esi + 0x8c], 0x3e19999a
    L_5156c1:
        lea edi, dword ptr [esi + 0x6c]
        mov dword ptr [esp + 0xe0], ebp
        lea ebx, dword ptr [esi + 0x38]
        mov dword ptr [esp + 0xc4], 0x58a434
        mov dword ptr [esp + 0x44], edi
        jmp L_5156e5
    L_5156df:
        mov edi, dword ptr [esp + 0x44]
        xor ebp, ebp
    L_5156e5:
        mov eax, dword ptr [esp + 0xc4]
        lea ecx, dword ptr [esp + 0xf4]
        lea edx, dword ptr [esp + 0x104]
        push ecx
        mov ecx, dword ptr [eax]
        push edx
        mov edx, dword ptr [esi + 0x14]
        push ecx
        push edx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_51572c
        mov eax, dword ptr [esp + 0x134]
        mov ecx, dword ptr [esp + 0x138]
        mov edx, dword ptr [esp + 0x13c]
        mov dword ptr [ebx], eax
        mov dword ptr [esi + 0x3c], ecx
        mov dword ptr [esi + 0x40], edx
    L_51572c:
        fld dword ptr [esp + 0x13c]
        fsub dword ptr ds:[0x55c310]
        mov eax, dword ptr [esp + 0x134]
        mov ecx, dword ptr [esp + 0x138]
        mov dword ptr [esi + 0x44], eax
        mov dword ptr [esi + 0x48], ecx
        fstp dword ptr [esi + 0x4c]
        mov eax, dword ptr [edi]
        cmp eax, ebp
        jnz L_515780
        test byte ptr [esp + 0xe0], 0x1
        jz L_5157c8
        push ebp
        push 0x1
        push 0xff88ccff
        push 0x41200000
        push ebx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [light_entry_add_53ed30]
        add esp, 0x18
        mov dword ptr [edi], eax
        jmp L_5157c8
    L_515780:
        push ebx
        push eax
        call dword ptr [copy3_to_28_53f260]
        fld dword ptr ds:[0x5bb190]
        fadd dword ptr ds:[0x55c31c]
        fstp dword ptr ds:[0x5bb190]
        mov edx, dword ptr ds:[0x5bb190]
        push edx
        call dword ptr [fpu_cos]
        fadd dword ptr ds:[0x55c354]
        mov eax, dword ptr [edi]
        add esp, 0x8
        fmul dword ptr ds:[0x55c344]
        fadd dword ptr ds:[0x55c3ec]
        fstp dword ptr [esp]
        push eax
        call dword ptr [field70_set_reciprocal_53f2c0]
        add esp, 0x8
    L_5157c8:
        fld dword ptr [esi + 0x44]
        fsub dword ptr [ebx]
        lea ecx, dword ptr [esp + 0x1c]
        push ecx
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esi + 0x48]
        fsub dword ptr [esi + 0x3c]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esi + 0x4c]
        fsub dword ptr [esi + 0x40]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x1c]
        fsubp st(1), st
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x14]
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x18]
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jnz L_515ac2
        mov edx, ebx
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x5c], eax
        mov eax, ebx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x60], ecx
        mov ecx, dword ptr [eax]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x78], ecx
        mov dword ptr [esp + 0x64], edx
        mov edx, dword ptr [eax + 0x4]
        lea ecx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x7c], edx
        mov eax, dword ptr [eax + 0x8]
        push ecx
        mov dword ptr [esp + 0x84], eax
        call dword ptr [vec3_normalize_53ca50]
        add esp, 0x4
        fstp st
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_515894
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_515894:
        mov dword ptr [esp + 0x28], eax
        fild dword ptr [esp + 0x28]
        fsubr dword ptr ds:[0x55c570]
        fmul dword ptr [esi + 0x5c]
        fld dword ptr [esp + 0x10]
        fmul st, st(1)
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x14]
        fmul st, st(1)
        fstp dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x5c]
        fadd dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x64]
        fadd st, st(1)
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0x78]
        fadd dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0xb0]
        fld dword ptr [esp + 0x7c]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0xb4]
        fadd dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x5c]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x64]
        fadd dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x78]
        fsub dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x7c]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fsub dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x94]
        fsub dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x98]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x9c]
        fsub dword ptr [esp + 0x24]
        mov eax, dword ptr [esi + 0x50]
        mov dword ptr [esp + 0xf0], ebp
        mov edx, eax
        mov dword ptr [esp + 0xe8], ebp
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0xb0]
        fadd dword ptr [esp + 0x1c]
        and edx, 0x1
        lea edi, dword ptr [esp + 0x5c]
        mov dword ptr [esp + 0xec], edx
        mov ebp, 0x4
        fstp dword ptr [esp + 0xb0]
        fld dword ptr [esp + 0xb4]
        fadd dword ptr [esp + 0x20]
        shr eax, 0x1
        mov dword ptr [esp + 0xe4], eax
        fstp dword ptr [esp + 0xb4]
        fadd dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0xb8]
        fild qword ptr [esp + 0xec]
        fmul dword ptr ds:[0x55c458]
        fmul dword ptr ds:[0x55c454]
        fst dword ptr [esp + 0x84]
        fst dword ptr [esp + 0x68]
        fadd dword ptr ds:[0x55c450]
        fst dword ptr [esp + 0xbc]
        fstp dword ptr [esp + 0xa0]
        fild qword ptr [esp + 0xe4]
        fmul dword ptr ds:[0x55c44c]
        fmul dword ptr ds:[0x55c454]
        fst dword ptr [esp + 0xc0]
        fst dword ptr [esp + 0x6c]
        fadd dword ptr ds:[0x55c448]
        fst dword ptr [esp + 0xa4]
        fstp dword ptr [esp + 0x88]
    L_515a7d:
        mov ecx, dword ptr [esp + 0xdc]
        lea eax, dword ptr [esp + 0xc8]
        push eax
        push edi
        push ecx
        call dword ptr [vec3_transform]
        mov eax, dword ptr [esp + 0xd4]
        mov ecx, dword ptr [esp + 0xd8]
        mov edx, edi
        add esp, 0xc
        add edi, 0x1c
        dec ebp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0xd0]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
        mov dword ptr [edi - 0x20], 0xffffffff
        jnz L_515a7d
    L_515ac2:
        mov edx, dword ptr [esi + 0x2c]
        lea ecx, dword ptr [esp + 0x2c]
        push -0x1
        push ecx
        mov ecx, dword ptr [esp + 0xdc]
        push edx
        mov edx, dword ptr [esp + 0xe4]
        push 0x1
        lea eax, dword ptr [esp + 0x64]
        push 0x4
        push eax
        push ecx
        call dword ptr [edx + 0xf0]
        add esp, 0x1c
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x64
        idiv ecx
        mov eax, dword ptr [esp + 0x138]
        mov ecx, dword ptr [esp + 0x13c]
        mov dword ptr [esi + 0x48], eax
        mov dword ptr [esi + 0x4c], ecx
        mov dword ptr [esp + 0x28], edx
        mov edx, dword ptr [esp + 0x134]
        fild dword ptr [esp + 0x28]
        mov dword ptr [esi + 0x44], edx
        mov edx, ebx
        fmul dword ptr ds:[0x55c958]
        fld dword ptr [esi + 0x40]
        fadd dword ptr ds:[0x55c30c]
        fst dword ptr [esi + 0x40]
        fld dword ptr [esp + 0x134]
        fsub dword ptr [ebx]
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x5c], eax
        mov eax, ebx
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x138]
        fsub dword ptr [esi + 0x3c]
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x60], ecx
        mov ecx, dword ptr [eax]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x13c]
        fsub st, st(1)
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x78], ecx
        mov dword ptr [esp + 0x64], edx
        mov edx, dword ptr [eax + 0x4]
        fstp dword ptr [esp + 0x18]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x7c], edx
        fstp st
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x80], eax
        fsubp st(1), st
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x10]
        fsubp st(1), st
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [esp + 0x14]
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld st
        fadd dword ptr ds:[0x55c514]
        fld st
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x48]
        fld st
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x5c]
        fadd dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x64]
        fadd st, st(1)
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0x78]
        fadd dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0xb0]
        fld dword ptr [esp + 0x7c]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0x80]
        fadd st, st(1)
        fstp dword ptr [esp + 0xb8]
        fstp st
        fadd dword ptr ds:[0x55c354]
        fld st
        fmul dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x38]
        fld st
        fmul dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x38]
        fadd dword ptr [esp + 0x5c]
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x3c]
        fadd dword ptr [esp + 0x60]
        fstp dword ptr [esp + 0x60]
        fld st
        fadd dword ptr [esp + 0x64]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x78]
        fsub dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x7c]
        fsub dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fsub st, st(1)
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x94]
        fsub dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x98]
        fsub dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x9c]
        fsub st, st(1)
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0x38]
        fadd dword ptr [esp + 0xb0]
        mov dword ptr [esp + 0x84], 0x0
        mov dword ptr [esp + 0x68], 0x0
        mov dword ptr [esp + 0xbc], 0x3f000000
        mov dword ptr [esp + 0xa0], 0x3f000000
        fstp dword ptr [esp + 0xb0]
        fld dword ptr [esp + 0x3c]
        fadd dword ptr [esp + 0xb4]
        mov dword ptr [esp + 0xc0], 0x0
        mov dword ptr [esp + 0x6c], 0x0
        mov dword ptr [esp + 0xa4], 0x3f000000
        mov dword ptr [esp + 0x88], 0x3f000000
        fstp dword ptr [esp + 0xb4]
        lea edi, dword ptr [esp + 0x5c]
        mov ebp, 0x4
        fadd dword ptr [esp + 0xb8]
        fstp dword ptr [esp + 0xb8]
    L_515d72:
        mov edx, dword ptr [esp + 0xdc]
        lea ecx, dword ptr [esp + 0xc8]
        push ecx
        push edi
        push edx
        call dword ptr [vec3_transform]
        mov ecx, dword ptr [esp + 0xd4]
        mov edx, dword ptr [esp + 0xd8]
        mov eax, edi
        add esp, 0xc
        add edi, 0x1c
        dec ebp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0xd0]
        mov dword ptr [eax + 0x4], edx
        mov dword ptr [eax + 0x8], ecx
        mov dword ptr [edi - 0x20], 0xffffffff
        jnz L_515d72
        mov eax, dword ptr [esi + 0x58]
        lea edx, dword ptr [esp + 0x2c]
        push -0x1
        push edx
        mov edx, dword ptr [esp + 0xdc]
        push eax
        mov eax, dword ptr [esp + 0xe4]
        push 0x1
        lea ecx, dword ptr [esp + 0x64]
        push 0x4
        push ecx
        push edx
        call dword ptr [eax + 0xf0]
        mov eax, dword ptr [esp + 0xe0]
        mov ebp, dword ptr [esp + 0xfc]
        mov edx, dword ptr [esp + 0x60]
        add esp, 0x1c
        add eax, 0x4
        inc ebp
        add edx, 0x4
        cmp eax, 0x58a454
        mov dword ptr [esp + 0xe0], ebp
        mov dword ptr [esp + 0xc4], eax
        mov dword ptr [esp + 0x44], edx
        jc L_5156df
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x134
        ret
    L_515e24:
        cmp eax, 0x1
        jnz L_51658b
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [esi + 0x90]
        fst dword ptr [esi + 0x90]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_515e55
        mov dword ptr [esi + 0x90], 0x3e19999a
    L_515e55:
        mov ebx, 0x58a45c
        lea edi, dword ptr [esi + 0x38]
        mov dword ptr [esp + 0x44], ebx
        jmp L_515e69
    L_515e63:
        mov ebx, dword ptr [esp + 0x44]
        xor ebp, ebp
    L_515e69:
        mov eax, dword ptr [ebx - 0x8]
        lea ecx, dword ptr [esp + 0xf4]
        lea edx, dword ptr [esp + 0x104]
        push ecx
        mov ecx, dword ptr [esi + 0x14]
        push edx
        push eax
        push ecx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_515eaa
        mov edx, dword ptr [esp + 0x134]
        mov eax, dword ptr [esp + 0x138]
        mov ecx, dword ptr [esp + 0x13c]
        mov dword ptr [edi], edx
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0x40], ecx
    L_515eaa:
        mov ecx, dword ptr [ebx]
        lea edx, dword ptr [esp + 0xf4]
        lea eax, dword ptr [esp + 0x104]
        push edx
        mov edx, dword ptr [esi + 0x14]
        push eax
        push ecx
        push edx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_515eeb
        mov eax, dword ptr [esp + 0x134]
        mov ecx, dword ptr [esp + 0x138]
        mov edx, dword ptr [esp + 0x13c]
        mov dword ptr [esi + 0x44], eax
        mov dword ptr [esi + 0x48], ecx
        mov dword ptr [esi + 0x4c], edx
    L_515eeb:
        fld dword ptr [esi + 0x44]
        fsub dword ptr [edi]
        lea eax, dword ptr [esp + 0x1c]
        push eax
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esi + 0x48]
        fsub dword ptr [esi + 0x3c]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esi + 0x4c]
        fsub dword ptr [esi + 0x40]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x1c]
        fsubp st(1), st
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x14]
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x18]
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jnz L_516268
        mov ecx, edi
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x5c], edx
        mov edx, edi
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x60], eax
        mov eax, dword ptr [edx]
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x78], eax
        mov dword ptr [esp + 0x64], ecx
        mov ecx, dword ptr [edx + 0x4]
        lea eax, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x7c], ecx
        mov edx, dword ptr [edx + 0x8]
        push eax
        mov dword ptr [esp + 0x84], edx
        call dword ptr [vec3_normalize_53ca50]
        add esp, 0x4
        fstp st
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_515fb7
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_515fb7:
        mov dword ptr [esp + 0x28], eax
        fild dword ptr [esp + 0x28]
        fadd dword ptr ds:[0x55c570]
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x48]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_515fde
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_515fde:
        mov dword ptr [esp + 0x28], eax
        fild dword ptr [esp + 0x28]
        fadd dword ptr ds:[0x55c570]
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x4c]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_516005
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_516005:
        mov dword ptr [esp + 0x28], eax
        fild dword ptr [esp + 0x28]
        fadd dword ptr ds:[0x55c570]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x5c]
        fadd dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x64]
        fadd st, st(1)
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0x78]
        fadd dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0xb0]
        fld dword ptr [esp + 0x7c]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0xb4]
        fadd dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c330]
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x40]
        fld st
        fadd dword ptr [esp + 0x5c]
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x3c]
        fadd dword ptr [esp + 0x60]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x40]
        fadd dword ptr [esp + 0x64]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x78]
        fsub st, st(1)
        fstp dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x7c]
        fsub dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fsub dword ptr [esp + 0x40]
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x94]
        fsub st, st(1)
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x98]
        fsub dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x9c]
        fsub dword ptr [esp + 0x40]
        fstp dword ptr [esp + 0x9c]
        fadd dword ptr [esp + 0xb0]
        fstp dword ptr [esp + 0xb0]
        fld dword ptr [esp + 0x3c]
        fadd dword ptr [esp + 0xb4]
        mov eax, dword ptr [esi + 0x50]
        mov dword ptr [esp + 0xe8], ebp
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0x40]
        fadd st, st(1)
        mov ecx, eax
        mov dword ptr [esp + 0xf0], ebp
        and ecx, 0x1
        fstp dword ptr [esp + 0xb8]
        mov dword ptr [esp + 0xe4], ecx
        fstp st
        fild qword ptr [esp + 0xe4]
        shr eax, 0x1
        mov dword ptr [esp + 0xec], eax
        fmul dword ptr ds:[0x55c458]
        fmul dword ptr ds:[0x55c454]
        fst dword ptr [esp + 0x84]
        fst dword ptr [esp + 0x68]
        fadd dword ptr ds:[0x55c450]
        fst dword ptr [esp + 0xbc]
        fstp dword ptr [esp + 0xa0]
        fild qword ptr [esp + 0xec]
        fmul dword ptr ds:[0x55c44c]
        fmul dword ptr ds:[0x55c454]
        fst dword ptr [esp + 0xc0]
        fst dword ptr [esp + 0x6c]
        fadd dword ptr ds:[0x55c448]
        fst dword ptr [esp + 0xa4]
        fstp dword ptr [esp + 0x88]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x14]
        faddp st(1), st
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [esp + 0x10]
        faddp st(1), st
        fld st
        fmul st, st(1)
        fsubr dword ptr ds:[0x55c30c]
        fmul dword ptr ds:[0x55c350]
        call dword ptr [__ftol]
        mov edx, eax
        mov ebp, 0xff000000
        shl edx, 0x8
        add edx, eax
        lea ebx, dword ptr [esp + 0x5c]
        shl edx, 0x8
        add edx, eax
        mov dword ptr [esp + 0xc4], 0x4
        fstp st
        sub ebp, edx
    L_516219:
        mov ecx, dword ptr [esp + 0xdc]
        lea eax, dword ptr [esp + 0xc8]
        push eax
        push ebx
        push ecx
        call dword ptr [vec3_transform]
        mov eax, dword ptr [esp + 0xd4]
        mov ecx, dword ptr [esp + 0xd8]
        mov edx, ebx
        add esp, 0xc
        add ebx, 0x1c
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0xd0]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
        mov eax, dword ptr [esp + 0xc4]
        mov dword ptr [ebx - 0x20], ebp
        dec eax
        mov dword ptr [esp + 0xc4], eax
        jnz L_516219
    L_516268:
        mov edx, dword ptr [esi + 0x2c]
        lea ecx, dword ptr [esp + 0x2c]
        push -0x1
        push ecx
        mov ecx, dword ptr [esp + 0xdc]
        push edx
        mov edx, dword ptr [esp + 0xe4]
        push 0x1
        lea eax, dword ptr [esp + 0x64]
        push 0x4
        push eax
        push ecx
        call dword ptr [edx + 0xf0]
        add esp, 0x1c
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x64
        idiv ecx
        lea eax, dword ptr [esi + 0x44]
        mov ecx, eax
        mov dword ptr [esp + 0x28], edx
        mov edx, edi
        fild dword ptr [esp + 0x28]
        mov ebx, dword ptr [edx]
        mov dword ptr [ecx], ebx
        mov ebx, dword ptr [edx + 0x4]
        fmul dword ptr ds:[0x55c958]
        fld dword ptr [esi + 0x40]
        fadd dword ptr ds:[0x55c30c]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [ecx + 0x4], ebx
        mov dword ptr [ecx + 0x8], edx
        fst dword ptr [esi + 0x40]
        fld dword ptr [eax]
        fsub dword ptr [edi]
        mov eax, edi
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esi + 0x48]
        fsub dword ptr [esi + 0x3c]
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x5c], ecx
        mov ecx, edi
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esi + 0x4c]
        fsub st, st(1)
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x60], edx
        mov edx, dword ptr [ecx]
        fstp dword ptr [esp + 0x18]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x78], edx
        fstp st
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x64], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x7c], eax
        fsubp st(1), st
        mov ecx, dword ptr [ecx + 0x8]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x10]
        fsubp st(1), st
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [esp + 0x14]
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld st
        fadd dword ptr ds:[0x55c514]
        mov dword ptr [esp + 0x80], ecx
        fld st
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x48]
        fld st
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x5c]
        fadd dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x64]
        fadd st, st(1)
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0x78]
        fadd dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0xb0]
        fld dword ptr [esp + 0x7c]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0x80]
        fadd st, st(1)
        fstp dword ptr [esp + 0xb8]
        fstp st
        fadd dword ptr ds:[0x55c354]
        fld st
        fmul dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x38]
        fld st
        fmul dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x38]
        fadd dword ptr [esp + 0x5c]
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x3c]
        fadd dword ptr [esp + 0x60]
        fstp dword ptr [esp + 0x60]
        fld st
        fadd dword ptr [esp + 0x64]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x78]
        fsub dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x7c]
        fsub dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fsub st, st(1)
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x94]
        fsub dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x98]
        fsub dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x9c]
        fsub st, st(1)
        mov dword ptr [esp + 0x84], 0x0
        mov dword ptr [esp + 0x68], 0x0
        mov dword ptr [esp + 0xbc], 0x3f000000
        mov dword ptr [esp + 0xa0], 0x3f000000
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0x38]
        fadd dword ptr [esp + 0xb0]
        mov dword ptr [esp + 0xc0], 0x0
        mov dword ptr [esp + 0x6c], 0x0
        mov dword ptr [esp + 0xa4], 0x3f000000
        mov dword ptr [esp + 0x88], 0x3f000000
        fstp dword ptr [esp + 0xb0]
        fld dword ptr [esp + 0x3c]
        fadd dword ptr [esp + 0xb4]
        lea ebx, dword ptr [esp + 0x5c]
        mov ebp, 0x4
        fstp dword ptr [esp + 0xb4]
        fadd dword ptr [esp + 0xb8]
        fstp dword ptr [esp + 0xb8]
    L_516504:
        mov eax, dword ptr [esp + 0xdc]
        lea edx, dword ptr [esp + 0xc8]
        push edx
        push ebx
        push eax
        call dword ptr [vec3_transform]
        mov edx, dword ptr [esp + 0xd4]
        mov eax, dword ptr [esp + 0xd8]
        mov ecx, ebx
        add esp, 0xc
        add ebx, 0x1c
        dec ebp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0xd0]
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], edx
        mov dword ptr [ebx - 0x20], 0xffffffff
        jnz L_516504
        mov ecx, dword ptr [esi + 0x58]
        lea eax, dword ptr [esp + 0x2c]
        push -0x1
        push eax
        mov eax, dword ptr [esp + 0xdc]
        push ecx
        mov ecx, dword ptr [esp + 0xe4]
        push 0x1
        lea edx, dword ptr [esp + 0x64]
        push 0x4
        push edx
        push eax
        call dword ptr [ecx + 0xf0]
        mov eax, dword ptr [esp + 0x60]
        add esp, 0x1c
        add eax, 0x4
        cmp eax, 0x58a464
        mov dword ptr [esp + 0x44], eax
        jc L_515e63
    L_51658b:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x134
        ret
    }
}
RE_HOOK(0x5155d0, ds10ship_thrusters_5155d0, "81 ec 34 01 00 00");

// Schubdüsen-Effekte (ThrustMain1/thrustbrake2) für den Zustand state aktualisieren, gleiches Muster wie 0x5155d0
// (Zähler state+0x60/+0x5c). x87/Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe
// verglichen; abweichend nur DS-Präfix, call über Zeiger und Sprungtabellen als cmp/je-Kette).
// FUNCTION: STTA 0x517d00
__declspec(naked) int __cdecl thrusters_update_517d00(void* /*data*/, void* /*state*/, int /*which*/) {
    __asm {
        sub esp, 0x134
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x148]
        push edi
        mov edx, dword ptr [esi + 0x60]
        inc edx
        mov eax, edx
        mov dword ptr [esi + 0x60], edx
        cmp eax, 0x2
        jnz L_517d2d
        mov eax, dword ptr [esi + 0x5c]
        inc eax
        xor ebx, ebx
        mov dword ptr [esi + 0x5c], eax
        mov dword ptr [esi + 0x60], ebx
        jmp L_517d2f
    L_517d2d:
        xor ebx, ebx
    L_517d2f:
        cmp dword ptr [esi + 0x5c], 0x6
        jnz L_517d38
        mov dword ptr [esi + 0x5c], ebx
    L_517d38:
        mov eax, dword ptr [esp + 0x148]
        push 0x5d0760
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [ecx + 0x10]
        mov eax, dword ptr [edx + 0x50]
        mov dword ptr [esp + 0xe4], eax
        mov eax, dword ptr [eax + 0x74]
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0xfc], 0x0
        mov dword ptr [esp + 0xe0], ecx
        mov dword ptr [esp + 0x100], 0x0
        mov dword ptr [esp + 0x104], 0xbf800000
        call dword ptr [stack_top_53c8f0]
        push 0x5cee40
        mov edi, eax
        call dword ptr [stack_top_53c8f0]
        mov dword ptr [esp + 0xe0], eax
        lea edx, dword ptr [esp + 0x40]
        lea eax, dword ptr [esp + 0x100]
        push edx
        push eax
        push edi
        call dword ptr [matrix_transform_vec3_53c7d0]
        mov eax, dword ptr [esp + 0x164]
        add esp, 0x14
        cmp eax, ebx
        jnz L_51852d
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [esi + 0x7c]
        fcom dword ptr ds:[0x55c324]
        fst dword ptr [esi + 0x7c]
        fnstsw ax
        test ah, 0x1
        jz L_517dea
        fstp st
        mov dword ptr [esi + 0x7c], 0x3e19999a
        mov dword ptr [esp + 0x44], 0x1
        jmp L_517e03
    L_517dea:
        fcomp dword ptr ds:[0x55c628]
        mov dword ptr [esp + 0x44], 0x1
        fnstsw ax
        test ah, 0x1
        jnz L_517e03
        mov dword ptr [esp + 0x44], ebx
    L_517e03:
        lea ebp, dword ptr [esi + 0x74]
        mov dword ptr [esp + 0xc4], 0x58a678
        mov dword ptr [esp + 0xc8], ebp
    L_517e18:
        mov eax, dword ptr [esp + 0xc4]
        lea ecx, dword ptr [esp + 0xf4]
        lea edx, dword ptr [esp + 0x104]
        push ecx
        mov ecx, dword ptr [eax]
        push edx
        mov edx, dword ptr [esi + 0xc]
        push ecx
        push edx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_517e60
        mov eax, dword ptr [esp + 0x134]
        mov ecx, dword ptr [esp + 0x138]
        mov edx, dword ptr [esp + 0x13c]
        mov dword ptr [esi + 0x44], eax
        mov dword ptr [esi + 0x48], ecx
        mov dword ptr [esi + 0x4c], edx
    L_517e60:
        fld dword ptr [esp + 0x13c]
        fsub dword ptr ds:[0x55c3b0]
        mov eax, dword ptr [esp + 0x134]
        mov ecx, dword ptr [esp + 0x138]
        mov dword ptr [esi + 0x50], eax
        mov dword ptr [esi + 0x54], ecx
        fstp dword ptr [esi + 0x58]
        mov eax, dword ptr [ebp]
        lea edi, dword ptr [esi + 0x44]
        cmp eax, ebx
        jnz L_517eaf
        push ebx
        push 0x1
        push 0xff88ccff
        push 0x41200000
        push edi
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [light_entry_add_53ed30]
        add esp, 0x18
        mov dword ptr [ebp], eax
        jmp L_517ef8
    L_517eaf:
        push edi
        push eax
        call dword ptr [copy3_to_28_53f260]
        fld dword ptr ds:[0x5bb198]
        fadd dword ptr ds:[0x55c31c]
        fstp dword ptr ds:[0x5bb198]
        mov edx, dword ptr ds:[0x5bb198]
        push edx
        call dword ptr [fpu_cos]
        fadd dword ptr ds:[0x55c354]
        mov eax, dword ptr [ebp]
        add esp, 0x8
        fmul dword ptr ds:[0x55c344]
        fadd dword ptr ds:[0x55c3ec]
        fstp dword ptr [esp]
        push eax
        call dword ptr [field70_set_reciprocal_53f2c0]
        add esp, 0x8
    L_517ef8:
        fld dword ptr [esi + 0x50]
        fsub dword ptr [edi]
        lea ecx, dword ptr [esp + 0x1c]
        push ecx
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esi + 0x54]
        fsub dword ptr [esi + 0x48]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esi + 0x58]
        fsub dword ptr [esi + 0x4c]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x44]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x1c]
        fsubp st(1), st
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x44]
        fmul dword ptr [esp + 0x14]
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x18]
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jnz L_5181fb
        mov edx, edi
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x5c], eax
        mov eax, edi
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x60], ecx
        mov ecx, dword ptr [eax]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x78], ecx
        mov dword ptr [esp + 0x64], edx
        mov edx, dword ptr [eax + 0x4]
        lea ecx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x7c], edx
        mov eax, dword ptr [eax + 0x8]
        push ecx
        mov dword ptr [esp + 0x84], eax
        call dword ptr [vec3_normalize_53ca50]
        add esp, 0x4
        fstp st
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_517fc4
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_517fc4:
        mov dword ptr [esp + 0x28], eax
        fild dword ptr [esp + 0x28]
        fsubr dword ptr ds:[0x55c3b0]
        fmul dword ptr [esi + 0x6c]
        fld dword ptr [esp + 0x10]
        fmul st, st(1)
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x14]
        fmul st, st(1)
        fstp dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x5c]
        fadd dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x64]
        fadd st, st(1)
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0x78]
        fadd dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0xb0]
        fld dword ptr [esp + 0x7c]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0xb4]
        fadd dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x5c]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x64]
        fadd dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x78]
        fsub dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x7c]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fsub dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x94]
        fsub dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x98]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x9c]
        fsub dword ptr [esp + 0x24]
        mov eax, dword ptr [esi + 0x5c]
        mov dword ptr [esp + 0xf0], ebx
        mov edx, eax
        mov dword ptr [esp + 0xe8], ebx
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0xb0]
        fadd dword ptr [esp + 0x1c]
        and edx, 0x1
        lea ebx, dword ptr [esp + 0x5c]
        mov dword ptr [esp + 0xec], edx
        mov ebp, 0x4
        fstp dword ptr [esp + 0xb0]
        fld dword ptr [esp + 0xb4]
        fadd dword ptr [esp + 0x20]
        shr eax, 0x1
        mov dword ptr [esp + 0xe4], eax
        fstp dword ptr [esp + 0xb4]
        fadd dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0xb8]
        fild qword ptr [esp + 0xec]
        fmul dword ptr ds:[0x55c458]
        fmul dword ptr ds:[0x55c454]
        fst dword ptr [esp + 0x84]
        fst dword ptr [esp + 0x68]
        fadd dword ptr ds:[0x55c450]
        fst dword ptr [esp + 0xbc]
        fstp dword ptr [esp + 0xa0]
        fild qword ptr [esp + 0xe4]
        fmul dword ptr ds:[0x55c44c]
        fmul dword ptr ds:[0x55c454]
        fst dword ptr [esp + 0xc0]
        fst dword ptr [esp + 0x6c]
        fadd dword ptr ds:[0x55c448]
        fst dword ptr [esp + 0xa4]
        fstp dword ptr [esp + 0x88]
    L_5181ad:
        mov ecx, dword ptr [esp + 0xd8]
        lea eax, dword ptr [esp + 0xcc]
        push eax
        push ebx
        push ecx
        call dword ptr [vec3_transform]
        mov eax, dword ptr [esp + 0xd8]
        mov ecx, dword ptr [esp + 0xdc]
        mov edx, ebx
        add esp, 0xc
        add ebx, 0x1c
        dec ebp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0xd4]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
        mov dword ptr [ebx - 0x20], 0xffffffff
        jnz L_5181ad
        mov ebp, dword ptr [esp + 0xc8]
        xor ebx, ebx
    L_5181fb:
        mov edx, dword ptr [esi + 0x40]
        lea ecx, dword ptr [esp + 0x38]
        push -0x1
        push ecx
        mov ecx, dword ptr [esp + 0xe8]
        push edx
        mov edx, dword ptr [esp + 0xe8]
        push 0x1
        lea eax, dword ptr [esp + 0x64]
        push 0x4
        push eax
        push ecx
        call dword ptr [edx + 0xf0]
        mov eax, dword ptr [esp + 0x60]
        add esp, 0x1c
        cmp eax, 0x1
        jnz L_5184fc
        fld dword ptr [esi + 0x4c]
        fadd dword ptr ds:[0x55c30c]
        mov eax, dword ptr [esp + 0x134]
        mov ecx, dword ptr [esp + 0x138]
        mov dword ptr [esi + 0x50], eax
        mov eax, edi
        mov edx, dword ptr [esp + 0x13c]
        mov dword ptr [esi + 0x54], ecx
        fst dword ptr [esi + 0x4c]
        fld dword ptr [esp + 0x134]
        fsub dword ptr [edi]
        mov ecx, dword ptr [eax]
        mov dword ptr [esi + 0x58], edx
        mov dword ptr [esp + 0x5c], ecx
        mov ecx, dword ptr [edi]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x138]
        fsub dword ptr [esi + 0x48]
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x78], ecx
        mov dword ptr [esp + 0x60], edx
        mov edx, dword ptr [edi + 0x4]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x13c]
        fsub st, st(1)
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x7c], edx
        mov dword ptr [esp + 0x64], eax
        mov eax, dword ptr [edi + 0x8]
        fstp dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x80], eax
        fstp st
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x18]
        fsubp st(1), st
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x10]
        fsubp st(1), st
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x14]
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c354]
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c354]
        fstp dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c354]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x5c]
        fadd st, st(1)
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x64]
        fadd dword ptr [esp + 0x50]
        fstp dword ptr [esp + 0x9c]
        fadd dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x7c]
        fadd dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0x84], 0x0
        mov dword ptr [esp + 0x68], 0x0
        mov dword ptr [esp + 0xbc], 0x3f000000
        mov dword ptr [esp + 0xa0], 0x3f000000
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0x80]
        fadd dword ptr [esp + 0x50]
        mov dword ptr [esp + 0xc0], 0x0
        mov dword ptr [esp + 0x6c], 0x0
        mov dword ptr [esp + 0xa4], 0x3f000000
        mov dword ptr [esp + 0x88], 0x3f000000
        fstp dword ptr [esp + 0xb8]
        fld dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x34]
        lea edi, dword ptr [esp + 0x5c]
        mov ebx, 0x4
        fld st
        fadd dword ptr [esp + 0x5c]
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0x60]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [esp + 0x64]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x78]
        fsub st, st(1)
        fstp dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x7c]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fsub dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x94]
        fsub st, st(1)
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x98]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x9c]
        fsub dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x9c]
        fadd st, st(1)
        fstp dword ptr [esp + 0xb0]
        fstp st
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0xb4]
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [esp + 0xb8]
        fstp dword ptr [esp + 0xb8]
    L_518489:
        mov edx, dword ptr [esp + 0xd8]
        lea ecx, dword ptr [esp + 0xcc]
        push ecx
        push edi
        push edx
        call dword ptr [vec3_transform]
        mov ecx, dword ptr [esp + 0xd8]
        mov edx, dword ptr [esp + 0xdc]
        mov eax, edi
        add esp, 0xc
        add edi, 0x1c
        dec ebx
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0xd4]
        mov dword ptr [eax + 0x4], edx
        mov dword ptr [eax + 0x8], ecx
        mov dword ptr [edi - 0x20], 0xffffffff
        jnz L_518489
        mov eax, dword ptr [esi + 0x64]
        lea edx, dword ptr [esp + 0x38]
        push -0x1
        push edx
        mov edx, dword ptr [esp + 0xe8]
        push eax
        mov eax, dword ptr [esp + 0xe8]
        push 0x1
        lea ecx, dword ptr [esp + 0x64]
        push 0x4
        push ecx
        push edx
        call dword ptr [eax + 0xf0]
        add esp, 0x1c
        xor ebx, ebx
    L_5184fc:
        mov eax, dword ptr [esp + 0xc4]
        add ebp, 0x4
        add eax, 0x4
        mov dword ptr [esp + 0xc8], ebp
        cmp eax, 0x58a680
        mov dword ptr [esp + 0xc4], eax
        jc L_517e18
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x134
        ret
    L_51852d:
        mov edi, 0x1
        cmp eax, edi
        jnz L_518c33
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [esi + 0x80]
        fcom dword ptr ds:[0x55c324]
        fst dword ptr [esi + 0x80]
        fnstsw ax
        test ah, 0x1
        jz L_51856a
        fstp st
        mov dword ptr [esi + 0x80], 0x3e19999a
        mov dword ptr [esp + 0x44], edi
        jmp L_51857f
    L_51856a:
        fcomp dword ptr ds:[0x55c628]
        mov dword ptr [esp + 0x44], edi
        fnstsw ax
        test ah, 0x1
        jnz L_51857f
        mov dword ptr [esp + 0x44], ebx
    L_51857f:
        mov eax, 0x58a680
        lea ebx, dword ptr [esi + 0x44]
        mov dword ptr [esp + 0xc8], eax
    L_51858e:
        mov eax, dword ptr [eax]
        lea ecx, dword ptr [esp + 0xf4]
        lea edx, dword ptr [esp + 0x104]
        push ecx
        mov ecx, dword ptr [esi + 0xc]
        push edx
        push eax
        push ecx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_5185ce
        mov edx, dword ptr [esp + 0x134]
        mov eax, dword ptr [esp + 0x138]
        mov ecx, dword ptr [esp + 0x13c]
        mov dword ptr [ebx], edx
        mov dword ptr [esi + 0x48], eax
        mov dword ptr [esi + 0x4c], ecx
    L_5185ce:
        fld dword ptr [esp + 0x134]
        fadd dword ptr [ebx]
        fst dword ptr [esi + 0x50]
        fld dword ptr [esp + 0x138]
        fadd dword ptr [esi + 0x48]
        lea edx, dword ptr [esp + 0x1c]
        fst dword ptr [esp + 0x28]
        fstp dword ptr [esi + 0x54]
        fld dword ptr [esp + 0x13c]
        fadd dword ptr [esi + 0x4c]
        push edx
        fst dword ptr [esp + 0xc8]
        fstp dword ptr [esi + 0x58]
        fsub dword ptr [ebx]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x2c]
        fsub dword ptr [esi + 0x48]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0xc8]
        fsub dword ptr [esi + 0x4c]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x44]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x1c]
        fsubp st(1), st
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x44]
        fmul dword ptr [esp + 0x14]
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x18]
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jnz L_51892a
        mov eax, ebx
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x5c], ecx
        mov ecx, ebx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x60], edx
        mov edx, dword ptr [ecx]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x78], edx
        mov dword ptr [esp + 0x64], eax
        mov eax, dword ptr [ecx + 0x4]
        lea edx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x7c], eax
        mov ecx, dword ptr [ecx + 0x8]
        push edx
        mov dword ptr [esp + 0x84], ecx
        call dword ptr [vec3_normalize_53ca50]
        add esp, 0x4
        fstp st
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_5186cd
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_5186cd:
        mov dword ptr [esp + 0x28], eax
        fild dword ptr [esp + 0x28]
        fadd dword ptr ds:[0x55c570]
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x48]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_5186f4
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_5186f4:
        mov dword ptr [esp + 0x28], eax
        fild dword ptr [esp + 0x28]
        fadd dword ptr ds:[0x55c570]
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x4c]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_51871b
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_51871b:
        mov dword ptr [esp + 0x28], eax
        fild dword ptr [esp + 0x28]
        fadd dword ptr ds:[0x55c570]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x5c]
        fadd dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x64]
        fadd st, st(1)
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0x78]
        fadd dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0xb0]
        fld dword ptr [esp + 0x7c]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0xb4]
        fadd dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c330]
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x34]
        fld st
        fadd dword ptr [esp + 0x5c]
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0x60]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [esp + 0x64]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x78]
        fsub st, st(1)
        fstp dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x7c]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fsub dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x94]
        fsub st, st(1)
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x98]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x9c]
        fsub dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x9c]
        fadd dword ptr [esp + 0xb0]
        fstp dword ptr [esp + 0xb0]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0xb4]
        mov eax, dword ptr [esi + 0x5c]
        lea edi, dword ptr [esp + 0x5c]
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0x34]
        fadd st, st(1)
        mov ecx, eax
        mov ebp, 0x4
        and ecx, 0x1
        fstp dword ptr [esp + 0xb8]
        mov dword ptr [esp + 0xe4], ecx
        xor ecx, ecx
        fstp st
        mov dword ptr [esp + 0xe8], ecx
        mov dword ptr [esp + 0xf0], ecx
        fild qword ptr [esp + 0xe4]
        shr eax, 0x1
        mov dword ptr [esp + 0xec], eax
        fmul dword ptr ds:[0x55c458]
        fmul dword ptr ds:[0x55c454]
        fst dword ptr [esp + 0x84]
        fst dword ptr [esp + 0x68]
        fadd dword ptr ds:[0x55c450]
        fst dword ptr [esp + 0xbc]
        fstp dword ptr [esp + 0xa0]
        fild qword ptr [esp + 0xec]
        fmul dword ptr ds:[0x55c44c]
        fmul dword ptr ds:[0x55c454]
        fst dword ptr [esp + 0xc0]
        fst dword ptr [esp + 0x6c]
        fadd dword ptr ds:[0x55c448]
        fst dword ptr [esp + 0xa4]
        fstp dword ptr [esp + 0x88]
    L_5188e5:
        mov eax, dword ptr [esp + 0xd8]
        lea edx, dword ptr [esp + 0xcc]
        push edx
        push edi
        push eax
        call dword ptr [vec3_transform]
        mov edx, dword ptr [esp + 0xd8]
        mov eax, dword ptr [esp + 0xdc]
        mov ecx, edi
        add esp, 0xc
        add edi, 0x1c
        dec ebp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0xd4]
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], edx
        mov dword ptr [edi - 0x20], 0xffffffff
        jnz L_5188e5
    L_51892a:
        mov ecx, dword ptr [esi + 0x40]
        lea eax, dword ptr [esp + 0x38]
        push -0x1
        push eax
        mov eax, dword ptr [esp + 0xe8]
        push ecx
        mov ecx, dword ptr [esp + 0xe8]
        push 0x1
        lea edx, dword ptr [esp + 0x64]
        push 0x4
        push edx
        push eax
        call dword ptr [ecx + 0xf0]
        mov eax, dword ptr [esp + 0x60]
        add esp, 0x1c
        cmp eax, 0x1
        jnz L_518c17
        fld dword ptr [esi + 0x4c]
        fadd dword ptr ds:[0x55c30c]
        lea eax, dword ptr [esi + 0x50]
        mov edx, ebx
        mov ecx, eax
        mov edi, dword ptr [edx]
        mov dword ptr [ecx], edi
        mov edi, dword ptr [edx + 0x4]
        mov dword ptr [ecx + 0x4], edi
        mov edx, dword ptr [edx + 0x8]
        fst dword ptr [esi + 0x4c]
        mov dword ptr [ecx + 0x8], edx
        fld dword ptr [eax]
        fsub dword ptr [ebx]
        mov eax, ebx
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esi + 0x54]
        fsub dword ptr [esi + 0x48]
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x5c], ecx
        mov ecx, ebx
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esi + 0x58]
        fsub st, st(1)
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x60], edx
        mov edx, dword ptr [ecx]
        fstp dword ptr [esp + 0x18]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x78], edx
        fstp st
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x64], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x7c], eax
        fsubp st(1), st
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x80], ecx
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x10]
        fsubp st(1), st
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x14]
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c354]
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c354]
        fstp dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c354]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x5c]
        fadd st, st(1)
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x64]
        fadd dword ptr [esp + 0x50]
        fstp dword ptr [esp + 0x9c]
        mov dword ptr [esp + 0x84], 0x0
        mov dword ptr [esp + 0x68], 0x0
        fadd dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x7c]
        fadd dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0xbc], 0x3f000000
        mov dword ptr [esp + 0xa0], 0x3f000000
        mov dword ptr [esp + 0xc0], 0x0
        mov dword ptr [esp + 0x6c], 0x0
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0x80]
        fadd dword ptr [esp + 0x50]
        mov dword ptr [esp + 0xa4], 0x3f000000
        mov dword ptr [esp + 0x88], 0x3f000000
        lea edi, dword ptr [esp + 0x5c]
        mov ebp, 0x4
        fstp dword ptr [esp + 0xb8]
        fld dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x34]
        fld st
        fadd dword ptr [esp + 0x5c]
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0x60]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [esp + 0x64]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x78]
        fsub st, st(1)
        fstp dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x7c]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fsub dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x94]
        fsub st, st(1)
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x98]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x9c]
        fsub dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x9c]
        fadd st, st(1)
        fstp dword ptr [esp + 0xb0]
        fstp st
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0xb4]
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [esp + 0xb8]
        fstp dword ptr [esp + 0xb8]
    L_518ba6:
        mov eax, dword ptr [esp + 0xd8]
        lea edx, dword ptr [esp + 0xcc]
        push edx
        push edi
        push eax
        call dword ptr [vec3_transform]
        mov edx, dword ptr [esp + 0xd8]
        mov eax, dword ptr [esp + 0xdc]
        mov ecx, edi
        add esp, 0xc
        add edi, 0x1c
        dec ebp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0xd4]
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], edx
        mov dword ptr [edi - 0x20], 0xffffffff
        jnz L_518ba6
        mov ecx, dword ptr [esi + 0x64]
        lea eax, dword ptr [esp + 0x38]
        push -0x1
        push eax
        mov eax, dword ptr [esp + 0xe8]
        push ecx
        mov ecx, dword ptr [esp + 0xe8]
        push 0x1
        lea edx, dword ptr [esp + 0x64]
        push 0x4
        push edx
        push eax
        call dword ptr [ecx + 0xf0]
        add esp, 0x1c
    L_518c17:
        mov eax, dword ptr [esp + 0xc8]
        add eax, 0x4
        cmp eax, 0x58a68c
        mov dword ptr [esp + 0xc8], eax
        jc L_51858e
    L_518c33:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x134
        ret
    }
}
RE_HOOK(0x517d00, thrusters_update_517d00, "81 ec 34 01 00 00");
