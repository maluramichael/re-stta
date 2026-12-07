// Nachbauten aus dem Adressbereich 0x4a0000 bis 0x4affff (Welle 20, Paket 4, große Funktionen), Beleg ghidra/dump.py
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

auto* const global_5b7ed0_get = re::orig<void* __cdecl()>(0x4f0040);
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const slots_scan_best_4a9820 = re::orig<void __cdecl(void* p)>(0x4a9820);
auto* const send_11a_if_cc_4ae390 = re::orig<int __cdecl(void* p)>(0x4ae390);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const global_5b7ec4_get = re::orig<void* __cdecl()>(0x4f0020);
auto* const prog0_setup_48ec20 = re::orig<int __cdecl(int)>(0x48ec20);
auto* const send_11a_field40_4ae370 = re::orig<uint8_t* __cdecl(void*)>(0x4ae370);
auto* const dispatch_723_if_marked_4a7270 = re::orig<int __cdecl()>(0x4a7270);
auto* const panel_slots_refresh_4ab3c0 = re::orig<int __cdecl(int, int, uint8_t* p)>(0x4ab3c0);
auto* const panel_slot_buttons_update_4ab6f0 =
    re::orig<void __cdecl(int /*a1*/, int /*a2*/, void* /*panel*/)>(0x4ab6f0);
auto* const slot_by_field40_from_24_4b03e0 = re::orig<int __cdecl(int, int)>(0x4b03e0);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const send_125_49ab80 = re::orig<int __cdecl(int, int, int)>(0x49ab80);
auto* const global_5b7f28_addr = re::orig<void* __cdecl()>(0x4f00d0);
auto* const set_flag40_slots_480d10 = re::orig<int __cdecl()>(0x480d10);
auto* const table_active_id_4f3350 = re::orig<int __cdecl()>(0x4f3350);
auto* const min_dist_4811e0 = re::orig<float __cdecl()>(0x4811e0);
auto* const table_active_flag20_4f3380 = re::orig<uint32_t __cdecl()>(0x4f3380);
auto* const table_active_flag2_4f33b0 = re::orig<uint32_t __cdecl()>(0x4f33b0);
auto* const fn_48f060 = re::orig<int __cdecl(int, int, int, int, int, int, int, int)>(0x48f060);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const global_5b7e88_get = re::orig<void* __cdecl()>(0x4effd0);
auto* const dispatch_f15_493a60 = re::orig<int __cdecl()>(0x493a60);
auto* const sound_say_channel_4f5350 = re::orig<int __cdecl(int a, int b, int c)>(0x4f5350);
auto* const global_5b7f08_thunk_4a71c0 = re::orig<int __cdecl()>(0x4a71c0);
auto* const send_714_4a71d0 = re::orig<int __cdecl()>(0x4a71d0);
auto* const send_b16_via_5b7f00_4f59c0 = re::orig<int __cdecl()>(0x4f59c0);
auto* const send_b17_via_5b7efc_4f78d0 = re::orig<int __cdecl()>(0x4f78d0);
auto* const send_b29_via_5b7efc_4f9f00 = re::orig<int __cdecl()>(0x4f9f00);
auto* const send_b14_via_5b7f00_4f5980 = re::orig<int __cdecl()>(0x4f5980);
auto* const send_b14_via_5b7efc_4f7870 = re::orig<int __cdecl()>(0x4f7870);
auto* const swap_5b1cd0_47a520 = re::orig<int __cdecl(int)>(0x47a520);
auto* const dispatch_d14_0_496ed0 = re::orig<int __cdecl()>(0x496ed0);
auto* const send_11b_49adc0 = re::orig<void* __cdecl()>(0x49adc0);
auto* const send_127_49ad10 = re::orig<int __cdecl(int, int, int, int, int)>(0x49ad10);
auto* const counter_below_field_9c_4f22a0 = re::orig<int __cdecl()>(0x4f22a0);
auto* const owner_flags28_bit23_4ae3f0 = re::orig<uint32_t __cdecl(uint32_t* out)>(0x4ae3f0);
auto* const owner_flags28_bit24_4ae3c0 = re::orig<uint32_t __cdecl(uint32_t* out)>(0x4ae3c0);
auto* const global_5b7ff4_get = re::orig<int __cdecl()>(0x4f0370);
auto* const grid_visit_cells_4a6e40 = re::orig<void __cdecl(void* cb, void* ctx, int grid, void* self, const float* pos,
                                                            float radius, uint32_t want, uint32_t skip)>(0x4a6e40);
auto* const is_33_36_or_39_3b_4a5730 = re::orig<int __cdecl(int)>(0x4a5730);
auto* const send_11a_forward_49ace0 = re::orig<int __cdecl(int a, int b, int c, int d)>(0x49ace0);
auto* const sound_slot_reserve_4f21e0 = re::orig<int __cdecl(int i)>(0x4f21e0);
auto* const dispatch_f13_493a30 = re::orig<int __cdecl(int a)>(0x493a30);
auto* const slot_by_field40_164_4b03a0 = re::orig<int __cdecl(void*, int)>(0x4b03a0);
auto* const fieldb4_default2_4b16b0 = re::orig<void* __cdecl(void* p)>(0x4b16b0);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const global_5b8370_inc = re::orig<void __cdecl()>(0x4f22e0);
auto* const obj_set_flag4_4056e0 = re::orig<uint32_t __cdecl(void*, int)>(0x4056e0);
}  // namespace

// Befehlstasten des Spielers auswerten (im Dump kein Aufrufer; Zustand an *(g_obj_5b79c0+0x2c)+8): Flags +0x28 der
// Slots aus 0x4ae390/0x5381c0 (Meldung 0x247, Fälle 0x62 bis 0x79), dann die gedrückte Taste +0x2e3c (COM1 bis COM10,
// Ext_COM1 bis 3, SP_Com: heal, repair, Minen, Medevac, Luftschlag ... über die Tabellen 0x4aafb4/0x4ab070) und den
// laufenden Befehl +0x50/+0x68 (Tabelle 0x4aaff8), Meldungen über bt_log, Ausführung über 0x49ab00/0x49ab80/0x49ad60
// ..., am Ende Flag 4 der acht Objekte an +0x1124 über 0x4056e0. x87/Ablauf als naked asm 1:1 (mit cl übersetzt und
// Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix, call über Zeiger, Sprungtabellen als
// cmp/je-Kette).
// FUNCTION: STTA 0x4a98f0
__declspec(naked) void __cdecl command_buttons_update_4a98f0() {
    __asm {
        sub esp, 0xa8
        mov eax, dword ptr ds:[0x5b79c0]
        push ebx
        push ebp
        push esi
        mov ecx, dword ptr [eax + 0x2c]
        push edi
        mov ebp, dword ptr [ecx + 0x8]
        call dword ptr [global_5b7ed0_get]
        mov edx, dword ptr [eax + 0x2c]
        mov eax, dword ptr [ebp + 0xf7c]
        xor ebx, ebx
        mov esi, dword ptr [edx + 0x8]
        cmp eax, ebx
        mov dword ptr [esp + 0x20], ebx
        mov dword ptr [esp + 0x38], ebx
        mov dword ptr [esp + 0x28], ebx
        mov dword ptr [esp + 0x2c], ebx
        mov dword ptr [esp + 0x1c], ebx
        mov dword ptr [esp + 0x18], ebx
        mov dword ptr [esp + 0x24], ebx
        mov dword ptr [esp + 0x3c], ebx
        mov dword ptr [esp + 0x10], ebx
        mov dword ptr [esp + 0x60], ebx
        jz L_4a9961
        mov edi, dword ptr [eax + 0x64]
        cmp edi, ebx
        jz L_4a9961
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov ecx, dword ptr [edi + 0x9c]
        mov edx, dword ptr [eax + ecx*4 + 0x164]
        mov dword ptr [esp + 0x24], edx
    L_4a9961:
        push ebp
        mov dword ptr [ebp + 0x38], 0xffffffff
        call dword ptr [slots_scan_best_4a9820]
        mov eax, dword ptr [ebp + 0x28]
        add esp, 0x4
        and eax, 0xfbffffea
        mov dword ptr [esp + 0x14], ebx
        mov dword ptr [ebp + 0x28], eax
        lea eax, dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x34], eax
        lea eax, dword ptr [ebp + 0xdbc]
        mov dword ptr [esp + 0x30], eax
    L_4a9992:
        mov ecx, dword ptr [esp + 0x30]
        mov edi, dword ptr [ecx]
        push edi
        call dword ptr [send_11a_if_cc_4ae390]
        mov ebx, eax
        add esp, 0x4
        test ebx, ebx
        jz L_4a9bbb
        mov eax, dword ptr [esp + 0x24]
        test eax, eax
        jz L_4a9a1b
        mov ecx, dword ptr [ebx + 0x10]
        mov edx, eax
        mov eax, dword ptr [edx + 0x40]
        cmp eax, ecx
        jnz L_4a9a1b
        mov ecx, dword ptr [ebx + 0xcc]
        push 0x0
        push 0x0
        push 0x21c
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebp + 0x28]
        add esp, 0x10
        cmp eax, 0x1
        jnz L_4a99fd
        and edx, 0xfffffffe
        mov dword ptr [ebp + 0x28], edx
        mov cl, byte ptr [edi + 0x44]
        test cl, 0x28
        mov eax, edx
        jnz L_4a99f6
        or al, 0x10
        mov dword ptr [ebp + 0x28], eax
        jmp L_4a9a06
    L_4a99f6:
        and al, 0xef
        mov dword ptr [ebp + 0x28], eax
        jmp L_4a9a06
    L_4a99fd:
        and edx, 0xffffffef
        or edx, 0x1
        mov dword ptr [ebp + 0x28], edx
    L_4a9a06:
        mov eax, dword ptr [esp + 0x24]
        mov ecx, dword ptr [eax + 0x40]
        mov eax, dword ptr [ebp + 0x30]
        cmp ecx, eax
        jnz L_4a9a1b
        or dword ptr [ebp + 0x28], 0x4000000
    L_4a9a1b:
        mov eax, dword ptr [edi + 0x44]
        test al, 0x2
        jz L_4a9a44
        test al, 0x20
        jz L_4a9a44
        test al, 0x10
        jnz L_4a9a44
        mov eax, dword ptr [esp + 0x34]
        mov edx, dword ptr [esp + 0x14]
        mov dword ptr [eax], edx
        mov edx, dword ptr [esp + 0x20]
        inc edx
        add eax, 0x4
        mov dword ptr [esp + 0x20], edx
        mov dword ptr [esp + 0x34], eax
    L_4a9a44:
        test dword ptr [ebx + 0x18], 0x800000
        jz L_4a9bbb
        mov eax, dword ptr [edi + 0x8c]
        mov ecx, dword ptr [edi + 0x88]
        mov edx, dword ptr [ebx + 0xcc]
        push eax
        push ecx
        push 0x247
        push edx
        call dword ptr [input_dispatch]
        mov edi, eax
        mov eax, dword ptr [ebx + 0x1c]
        add eax, -0x62
        add esp, 0x10
        cmp eax, 0x17
        ja L_4a9aab
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4aaf9c]
        cmp ecx, 0
        je L_4a9a8f
        cmp ecx, 1
        je L_4a9aa3
        cmp ecx, 2
        je L_4a9a99
        cmp ecx, 3
        je L_4a9aab
        int 3  // Sprungtabelle 0x4aaf8c (4 Einträge), ecx vorher geprüft
    L_4a9a8f:
        mov dword ptr [esp + 0x3c], 0x1
        jmp L_4a9aab
    L_4a9a99:
        mov dword ptr [esp + 0x10], 0x1
        jmp L_4a9aab
    L_4a9aa3:
        mov dword ptr [esp + 0x60], 0x1
    L_4a9aab:
        test edi, edi
        jz L_4a9ba6
        mov eax, dword ptr [edi + 0x20]
        mov ecx, dword ptr [esp + 0x1c]
        cmp ecx, eax
        jge L_4a9ac2
        mov dword ptr [esp + 0x1c], eax
    L_4a9ac2:
        mov eax, dword ptr [edi + 0x1c]
        mov ecx, dword ptr [esp + 0x18]
        cmp ecx, eax
        jge L_4a9ad1
        mov dword ptr [esp + 0x18], eax
    L_4a9ad1:
        fld dword ptr [edi + 0x8]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_4a9af1
        fld dword ptr [edi + 0xc]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4a9af9
    L_4a9af1:
        mov dword ptr [esp + 0x38], 0x1
    L_4a9af9:
        mov eax, dword ptr [esp + 0x28]
        test eax, eax
        jnz L_4a9ba6
        test byte ptr [edi + 0x24], 0x1
        jz L_4a9b5e
        cmp dword ptr [edi + 0x4], -0x1
        jz L_4a9ba6
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [edi + 0x4]
        mov eax, dword ptr [eax + 0xa0]
        lea edx, dword ptr [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        fld dword ptr [eax + edx*4 + 0x30]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x40
        jz L_4a9ba6
        fld dword ptr [edi + 0xc]
        fcomp dword ptr ds:[0x55c324]
        mov dword ptr [esp + 0x2c], 0x1
        fnstsw ax
        test ah, 0x41
        jnz L_4a9ba6
        mov dword ptr [esp + 0x28], 0x1
        jmp L_4a9ba6
    L_4a9b5e:
        cmp dword ptr [edi], -0x1
        jz L_4a9ba6
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [edi]
        mov eax, dword ptr [eax + 0xa0]
        lea edx, dword ptr [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        fld dword ptr [eax + edx*4 + 0x30]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x40
        jz L_4a9ba6
        fld dword ptr [edi + 0x8]
        fcomp dword ptr ds:[0x55c324]
        mov ecx, 0x1
        mov dword ptr [esp + 0x2c], ecx
        fnstsw ax
        test ah, 0x41
        jnz L_4a9ba6
        mov dword ptr [esp + 0x28], ecx
    L_4a9ba6:
        mov eax, dword ptr [ebx + 0x1c]
        cmp eax, 0x7a
        jc L_4a9bbb
        cmp eax, 0x7b
        ja L_4a9bbb
        mov eax, dword ptr [ebp + 0x28]
        or al, 0x4
        mov dword ptr [ebp + 0x28], eax
    L_4a9bbb:
        mov eax, dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x30]
        inc eax
        add edx, 0x14
        cmp eax, 0x15
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x30], edx
        jl L_4a9992
        mov ecx, dword ptr [esp + 0x38]
        mov eax, 0x1
        cmp ecx, eax
        mov ecx, dword ptr [ebp + 0x28]
        jnz L_4a9bf0
        or ecx, 0x400000
        jmp L_4a9bf6
    L_4a9bf0:
        and ecx, 0xffbfffff
    L_4a9bf6:
        mov dword ptr [ebp + 0x28], ecx
        mov ecx, dword ptr [esp + 0x3c]
        cmp ecx, eax
        mov ecx, dword ptr [ebp + 0x28]
        jnz L_4a9c0c
        or ecx, 0x800000
        jmp L_4a9c12
    L_4a9c0c:
        and ecx, 0xff7fffff
    L_4a9c12:
        mov dword ptr [ebp + 0x28], ecx
        mov ecx, dword ptr [esp + 0x2c]
        cmp ecx, eax
        mov ecx, dword ptr [ebp + 0x28]
        jnz L_4a9c28
        or ecx, 0x1000000
        jmp L_4a9c2e
    L_4a9c28:
        and ecx, 0xfeffffff
    L_4a9c2e:
        mov dword ptr [ebp + 0x28], ecx
        mov ecx, dword ptr [esp + 0x28]
        cmp ecx, eax
        mov eax, dword ptr [ebp + 0x28]
        jnz L_4a9c43
        or eax, 0x2000000
        jmp L_4a9c48
    L_4a9c43:
        and eax, 0xfdffffff
    L_4a9c48:
        mov ecx, dword ptr [esp + 0x1c]
        mov edx, dword ptr [esp + 0x18]
        test al, 0x8
        mov dword ptr [ebp + 0x28], eax
        mov dword ptr [ebp + 0x2e2c], ecx
        mov dword ptr [ebp + 0x2e30], edx
        jz L_4a9c7d
        test al, 0x40
        jz L_4a9c75
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [prog0_setup_48ec20]
        add esp, 0x4
    L_4a9c75:
        mov eax, dword ptr [ebp + 0x28]
        and al, 0xf7
        mov dword ptr [ebp + 0x28], eax
    L_4a9c7d:
        mov eax, dword ptr [esi + 0x68]
        sub eax, 0x9
        jz L_4a9caa
        dec eax
        jnz L_4a9ccc
        mov ecx, dword ptr [esp + 0x60]
        xor eax, eax
        cmp ecx, eax
        jnz L_4a9cce
        mov dword ptr [esi + 0x50], eax
        mov dword ptr [esi + 0x68], eax
        mov dword ptr [ebp + 0x2e38], eax
        mov dword ptr [ebp + 0x2e44], 0xffffffff
        jmp L_4a9cce
    L_4a9caa:
        mov ecx, dword ptr [esp + 0x10]
        xor eax, eax
        cmp ecx, eax
        jnz L_4a9cce
        mov dword ptr [esi + 0x50], eax
        mov dword ptr [esi + 0x68], eax
        mov dword ptr [ebp + 0x2e38], eax
        mov dword ptr [ebp + 0x2e44], 0xffffffff
        jmp L_4a9cce
    L_4a9ccc:
        xor eax, eax
    L_4a9cce:
        cmp dword ptr [esp + 0x20], eax
        jle L_4a9e11
        lea eax, dword ptr [ebp + 0xdbc]
        mov dword ptr [esp + 0x10], 0x15
        mov dword ptr [esp + 0x1c], eax
    L_4a9cea:
        mov eax, dword ptr [esp + 0x1c]
        mov edi, dword ptr [eax]
        push edi
        call dword ptr [send_11a_field40_4ae370]
        mov ebx, eax
        add esp, 0x4
        test ebx, ebx
        jz L_4a9df7
        test byte ptr [edi + 0x44], 0x2
        jnz L_4a9df7
        mov eax, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x14], 0x0
        test eax, eax
        jle L_4a9df7
        lea ecx, dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x18], ecx
    L_4a9d29:
        mov edx, dword ptr [esp + 0x18]
        mov edi, dword ptr [edx]
        lea eax, dword ptr [edi + edi*4]
        mov ecx, dword ptr [ebp + eax*4 + 0xdbc]
        push ecx
        call dword ptr [send_11a_field40_4ae370]
        mov ecx, eax
        add esp, 0x4
        fld dword ptr [ecx + 0x20]
        fsub dword ptr [ebx + 0x20]
        fld dword ptr [ecx + 0x24]
        fsub dword ptr [ebx + 0x24]
        fld st
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fcomp dword ptr ds:[0x55c4c4]
        fnstsw ax
        fstp st
        test ah, 0x1
        fstp st
        jnz L_4a9d89
        mov eax, dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x18]
        mov ecx, dword ptr [esp + 0x20]
        inc eax
        add edx, 0x4
        cmp eax, ecx
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x18], edx
        jl L_4a9d29
        jmp L_4a9df7
    L_4a9d89:
        lea edx, dword ptr [edi + edi*4]
        mov edx, dword ptr [ebp + edx*4 + 0xdbc]
        mov eax, dword ptr [edx + 0x44]
        test al, 0x10
        jnz L_4a9df7
        or al, 0x10
        mov dword ptr [edx + 0x44], eax
        mov edx, dword ptr [ebp + 0x28]
        or edx, 0x20
        mov dword ptr [ebp + 0x28], edx
        mov ecx, dword ptr [ecx + 0xcc]
        test ecx, ecx
        jz L_4a9df7
        push 0x0
        push 0x0
        push 0x419
        push ecx
        call dword ptr [input_dispatch]
        mov ebx, dword ptr [ebx + 0xcc]
        add esp, 0x10
        test ebx, ebx
        jz L_4a9df7
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x40]
        push eax
        rep stosd
        lea eax, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x48], 0x1
        push eax
        push 0x235
        push ebx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4a9df7:
        mov ecx, dword ptr [esp + 0x1c]
        mov eax, dword ptr [esp + 0x10]
        add ecx, 0x14
        dec eax
        mov dword ptr [esp + 0x1c], ecx
        mov dword ptr [esp + 0x10], eax
        jnz L_4a9cea
    L_4a9e11:
        mov eax, dword ptr [ebp + 0x28]
        test al, 0x20
        jz L_4a9e24
        and al, 0xdf
        mov dword ptr [ebp + 0x28], eax
        call dword ptr [dispatch_723_if_marked_4a7270]
        jmp L_4a9e5a
    L_4a9e24:
        mov ecx, dword ptr [ebp + 0x34]
        mov eax, dword ptr [ebp + 0x30]
        cmp ecx, eax
        jz L_4a9e5a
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
        add esp, 0xc
    L_4a9e5a:
        mov eax, dword ptr [ebp + 0x30]
        push eax
        mov dword ptr [ebp + 0x34], eax
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_by_field40_from_24_4b03e0]
        mov dword ptr [esp + 0x1c], eax
        mov eax, dword ptr [ebp + 0x2e38]
        xor edi, edi
        add esp, 0x8
        cmp eax, edi
        jz L_4aa01c
        mov eax, dword ptr [ebp + 0x2e3c]
        mov ebx, 0x10
        add eax, -0x19
        cmp eax, ebx
        ja L_4aa01c
        cmp eax, 0
        je L_4a9ea0
        cmp eax, 1
        je L_4a9ec0
        cmp eax, 2
        je L_4a9f08
        cmp eax, 3
        je L_4a9f28
        cmp eax, 4
        je L_4a9f4f
        cmp eax, 5
        je L_4a9f6f
        cmp eax, 6
        je L_4aa071
        cmp eax, 7
        je L_4aa0c2
        cmp eax, 8
        je L_4aa112
        cmp eax, 9
        je L_4aa161
        cmp eax, 10
        je L_4aa224
        cmp eax, 11
        je L_4aa2bd
        cmp eax, 12
        je L_4aa2dd
        cmp eax, 13
        je L_4aa344
        cmp eax, 14
        je L_4aa344
        cmp eax, 15
        je L_4aa344
        cmp eax, 16
        je L_4aa344
        int 3  // Sprungtabelle 0x4aafb4 (17 Einträge), eax vorher geprüft
    L_4a9ea0:
        push 0x56cbec
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0x50], 0x4
        mov dword ptr [esi + 0x68], 0x1
        jmp L_4aa01c
    L_4a9ec0:
        push 0x56cbd4
        call dword ptr [bt_log]
        push edi
        push edi
        push 0x27b
        call dword ptr [send_125_49ab80]
        push edi
        push edi
        push 0x26b
        call dword ptr [send_125_49ab80]
        mov dword ptr [esi + 0x50], edi
        mov dword ptr [esi + 0x68], 0x4
        mov eax, dword ptr [ebp + 0x3058]
        add esp, 0x1c
        cmp eax, edi
        jz L_4aa01c
        push edi
        call eax
        add esp, 0x4
        jmp L_4aa01c
    L_4a9f08:
        push 0x56cbbc
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0x50], 0x2
        mov dword ptr [esi + 0x68], 0x5
        jmp L_4aa01c
    L_4a9f28:
        push 0x56cba0
        call dword ptr [bt_log]
        lea ecx, dword ptr [esi + 0x74]
        push ecx
        push edi
        push 0x26d
        call dword ptr [send_125_49ab80]
        add esp, 0x10
        mov dword ptr [esi + 0x50], edi
        mov dword ptr [esi + 0x68], edi
        jmp L_4aa01c
    L_4a9f4f:
        push 0x56cb84
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0x50], 0x1
        mov dword ptr [esi + 0x68], 0x8
        jmp L_4aa01c
    L_4a9f6f:
        call dword ptr [global_5b7f28_addr]
        test byte ptr [eax + 0x5c], 0x80
        jz L_4aa01c
        push 0x56cb60
        call dword ptr [bt_log]
        lea eax, dword ptr [ebp + 0xdbc]
        add esp, 0x4
        mov dword ptr [esi + 0x50], 0x0
        mov dword ptr [esi + 0x68], 0x17
        mov edi, 0x24
        mov ebx, eax
    L_4a9fa6:
        mov edx, dword ptr [ebx]
        push edx
        call dword ptr [send_11a_if_cc_4ae390]
        add esp, 0x4
        test eax, eax
        jz L_4aa00e
        test dword ptr [eax + 0x18], 0x800000
        jz L_4aa00e
        cmp edi, 0x24
        jz L_4a9fec
        cmp edi, 0x2a
        jz L_4a9fec
        cmp edi, 0x30
        jz L_4a9fec
        mov ecx, dword ptr [eax + 0x1c]
        cmp ecx, 0x68
        jc L_4a9fda
        cmp ecx, 0x6d
        jbe L_4a9ff6
    L_4a9fda:
        mov ecx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x241
        push ecx
        jmp L_4aa006
    L_4a9fec:
        mov edx, dword ptr [ebx]
        mov ecx, dword ptr [edx + 0x44]
        test ch, 0x4
        jz L_4aa00e
    L_4a9ff6:
        mov eax, dword ptr [eax + 0xcc]
        push 0x1
        push 0x1
        push 0x241
        push eax
    L_4aa006:
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4aa00e:
        inc edi
        add ebx, 0x14
        lea ecx, dword ptr [edi - 0x24]
        cmp ecx, 0x15
        jl L_4a9fa6
    L_4aa01a:
        xor edi, edi
    L_4aa01c:
        mov dword ptr [ebp + 0x2e3c], 0xffffffff
        mov eax, dword ptr [esi + 0x50]
        cmp eax, edi
        jz L_4aaebd
        mov ecx, dword ptr [esi + 0x68]
        dec ecx
        cmp ecx, 0x20
        ja L_4aaebd
        xor edx, edx
        mov dl, byte ptr [ecx + re_sw_4ab034]
        cmp edx, 0
        je L_4aa04d
        cmp edx, 1
        je L_4aabd9
        cmp edx, 2
        je L_4aa881
        cmp edx, 3
        je L_4aaad3
        cmp edx, 4
        je L_4aab57
        cmp edx, 5
        je L_4aac4b
        cmp edx, 6
        je L_4aac7b
        cmp edx, 7
        je L_4aacab
        cmp edx, 8
        je L_4aacd1
        cmp edx, 9
        je L_4aacf7
        cmp edx, 10
        je L_4aab7d
        cmp edx, 11
        je L_4aae44
        cmp edx, 12
        je L_4aabed
        cmp edx, 13
        je L_4aab15
        cmp edx, 14
        je L_4aaebd
        int 3  // Sprungtabelle 0x4aaff8 (15 Einträge), edx vorher geprüft
    L_4aa04d:
        cmp eax, 0xb
        jnz L_4aaebd
        mov dword ptr [esi + 0x50], edi
        mov eax, dword ptr [ebp + 0x305c]
        cmp eax, edi
        jz L_4aa069
        push edi
        call eax
        add esp, 0x4
    L_4aa069:
        mov dword ptr [esi + 0x68], edi
        jmp L_4aaebd
    L_4aa071:
        mov eax, dword ptr [esi + 0x68]
        mov edi, 0x18
        cmp eax, edi
        jz L_4aa0a0
        push 0x56cb40
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0x70], 0x0
        mov dword ptr [esi + 0x50], 0x5
        mov dword ptr [esi + 0x68], edi
        jmp L_4aa01a
    L_4aa0a0:
        push 0x56cb20
        call dword ptr [bt_log]
        xor eax, eax
        add esp, 0x4
        mov dword ptr [esi + 0x70], eax
        mov dword ptr [esi + 0x50], eax
        mov dword ptr [esi + 0x68], eax
        call dword ptr [set_flag40_slots_480d10]
        jmp L_4aa01a
    L_4aa0c2:
        cmp dword ptr [esi + 0x50], 0xc
        jnz L_4aa0e4
        mov eax, dword ptr [esi + 0x70]
        cmp eax, edi
        jle L_4aa0e1
        lea edx, dword ptr [esi + 0x74]
        push edx
        push eax
        push 0x21f
        call dword ptr [send_125_49ab80]
        add esp, 0xc
    L_4aa0e1:
        mov dword ptr [esi + 0x50], edi
    L_4aa0e4:
        push 0x56cb00
        call dword ptr [bt_log]
        push edi
        push 0x1
        push 0x26a
        call dword ptr [send_125_49ab80]
        add esp, 0x10
        mov dword ptr [esi + 0x50], edi
        mov dword ptr [esi + 0x68], 0x1a
        call dword ptr [set_flag40_slots_480d10]
        jmp L_4aa01c
    L_4aa112:
        cmp dword ptr [esi + 0x50], 0xc
        jnz L_4aa134
        mov eax, dword ptr [esi + 0x70]
        cmp eax, edi
        jle L_4aa131
        lea ecx, dword ptr [esi + 0x74]
        push ecx
        push eax
        push 0x21f
        call dword ptr [send_125_49ab80]
        add esp, 0xc
    L_4aa131:
        mov dword ptr [esi + 0x50], edi
    L_4aa134:
        push 0x56cae0
        call dword ptr [bt_log]
        push edi
        push edi
        push 0x26a
        call dword ptr [send_125_49ab80]
        add esp, 0x10
        mov dword ptr [esi + 0x50], edi
        mov dword ptr [esi + 0x68], 0x19
        call dword ptr [set_flag40_slots_480d10]
        jmp L_4aa01c
    L_4aa161:
        test byte ptr [ebp + 0x28], 0x80
        jnz L_4aa21c
        call dword ptr [table_active_id_4f3350]
        push 0x56cabc
        mov edi, eax
        call dword ptr [bt_log]
        add esp, 0x4
        test edi, edi
        jz L_4aa213
        call dword ptr [min_dist_4811e0]
        fst dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c530]
        fnstsw ax
        test ah, 0x1
        jz L_4aa1b1
        lea edx, dword ptr [esp + 0x10]
        push 0x0
        push edx
        push 0x251
        call dword ptr [send_125_49ab80]
        add esp, 0xc
    L_4aa1b1:
        call dword ptr [table_active_flag20_4f3380]
        test eax, eax
        jnz L_4aa200
        call dword ptr [table_active_flag2_4f33b0]
        test eax, eax
        jnz L_4aa200
        push 0x1
        push eax
        push 0x1
        push eax
        add edi, 0x10
        push eax
        push edi
        push 0x266
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [fn_48f060]
        push 0x0
        push 0x2
        push 0x283
        call dword ptr [send_125_49ab80]
        add esp, 0x2c
        xor edi, edi
        mov dword ptr [esi + 0x68], 0x3
        mov dword ptr [esi + 0x50], edi
        jmp L_4aa01c
    L_4aa200:
        add edi, 0x10
        push 0x0
        push edi
        push 0x266
        call dword ptr [send_125_49ab80]
        add esp, 0xc
    L_4aa213:
        mov dword ptr [esi + 0x68], 0x3
        xor edi, edi
    L_4aa21c:
        mov dword ptr [esi + 0x50], edi
        jmp L_4aa01c
    L_4aa224:
        test dword ptr [ebp + 0x28], 0x10000
        jnz L_4aa01c
        lea eax, dword ptr [ebp + 0xdbc]
        mov ebx, 0x1
        mov edi, eax
        mov dword ptr [esp + 0x10], 0x15
    L_4aa246:
        mov eax, dword ptr [edi]
        test eax, eax
        jz L_4aa286
        cmp ebx, 0x1
        jnz L_4aa286
        mov eax, dword ptr [eax + 0x40]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4aa286
        test dword ptr [eax + 0x18], 0x800000
        jz L_4aa286
        mov eax, dword ptr [eax + 0x1c]
        add eax, -0x5c
        cmp eax, 0xf
        ja L_4aa284
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4ab060]
        cmp ecx, 0
        je L_4aa286
        cmp ecx, 1
        je L_4aa284
        int 3  // Sprungtabelle 0x4ab058 (2 Einträge), ecx vorher geprüft
    L_4aa284:
        xor ebx, ebx
    L_4aa286:
        mov eax, dword ptr [esp + 0x10]
        add edi, 0x14
        dec eax
        mov dword ptr [esp + 0x10], eax
        jnz L_4aa246
        cmp ebx, 0x1
        jnz L_4aa01a
        push 0x56caa0
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0x50], 0x4
        mov dword ptr [esi + 0x68], 0x2
        jmp L_4aa01a
    L_4aa2bd:
        push 0x56ca80
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0x50], 0x2
        mov dword ptr [esi + 0x68], 0x1d
        jmp L_4aa01c
    L_4aa2dd:
        push 0x56ca4c
        call dword ptr [bt_log]
        mov dword ptr [esi + 0x50], edi
        mov eax, dword ptr [ebp + 0xf70]
        add esp, 0x4
        test ah, 0x10
        jz L_4aa33c
        push 0x56ca30
        call dword ptr [bt_log]
        mov eax, dword ptr [ebp + 0x3054]
        add esp, 0x4
        test al, 0x1
        jz L_4aa31b
        and al, 0xfe
        push edi
        mov dword ptr [ebp + 0x3054], eax
        push edi
        jmp L_4aa326
    L_4aa31b:
        or al, 0x1
        push edi
        mov dword ptr [ebp + 0x3054], eax
        push 0x1
    L_4aa326:
        push 0x92b
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x50], edi
    L_4aa33c:
        mov dword ptr [esi + 0x68], edi
        jmp L_4aa01c
    L_4aa344:
        push 0x56ca1c
        call dword ptr [bt_log]
        mov dword ptr [esi + 0x50], edi
        mov edx, dword ptr [ebp + 0x2e38]
        add esp, 0x4
        mov eax, dword ptr [edx + 0x64]
        mov eax, dword ptr [eax + 0x9c]
        cmp eax, ebx
        ja L_4aa01c
        cmp eax, 0
        je L_4aa372
        cmp eax, 1
        je L_4aa392
        cmp eax, 2
        je L_4aa3b2
        cmp eax, 3
        je L_4aa3dc
        cmp eax, 4
        je L_4aa3fc
        cmp eax, 5
        je L_4aa434
        cmp eax, 6
        je L_4aa46c
        cmp eax, 7
        je L_4aa488
        cmp eax, 8
        je L_4aa507
        cmp eax, 9
        je L_4aa5e1
        cmp eax, 10
        je L_4aa657
        cmp eax, 11
        je L_4aa68f
        cmp eax, 12
        je L_4aa6c7
        cmp eax, 13
        je L_4aa730
        cmp eax, 14
        je L_4aa769
        cmp eax, 15
        je L_4aa7e7
        cmp eax, 16
        je L_4aa82b
        int 3  // Sprungtabelle 0x4ab070 (17 Einträge), eax vorher geprüft
    L_4aa372:
        push 0x56ca14
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0x50], 0x1
        mov dword ptr [esi + 0x68], 0x9
        jmp L_4aa01c
    L_4aa392:
        push 0x56ca0c
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0x50], 0x1
        mov dword ptr [esi + 0x68], 0xa
        jmp L_4aa01c
    L_4aa3b2:
        push 0x56ca00
        call dword ptr [bt_log]
        push 0x1
        push 0x1
        push 0x25a
        mov dword ptr [esi + 0x50], edi
        mov dword ptr [esi + 0x68], 0xb
        call dword ptr [send_125_49ab80]
        add esp, 0x10
        jmp L_4aa01c
    L_4aa3dc:
        push 0x56c9f0
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0x50], 0x3
        mov dword ptr [esi + 0x68], 0xc
        jmp L_4aa01c
    L_4aa3fc:
        push 0x56c9e0
        call dword ptr [bt_log]
        push 0x1
        push 0x1
        push 0x25b
        mov dword ptr [esi + 0x50], edi
        mov dword ptr [esi + 0x68], 0xd
        call dword ptr [send_125_49ab80]
        push 0x1
        push 0x1
        push 0x242
        call dword ptr [send_125_49ab80]
        add esp, 0x1c
        jmp L_4aa01c
    L_4aa434:
        push 0x56c9d0
        call dword ptr [bt_log]
        push 0x1
        push 0x1
        push 0x25c
        mov dword ptr [esi + 0x50], edi
        mov dword ptr [esi + 0x68], 0xe
        call dword ptr [send_125_49ab80]
        push 0x1
        push 0x1
        push 0x25d
        call dword ptr [send_125_49ab80]
        add esp, 0x1c
        jmp L_4aa01c
    L_4aa46c:
        push 0x56c9c4
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0x50], 0x4
        mov dword ptr [esi + 0x68], ebx
        jmp L_4aa01c
    L_4aa488:
        call dword ptr [dispatch_f15_493a60]
        test eax, eax
        jle L_4aa4eb
        mov ecx, dword ptr [ebp + 0x30]
        push ecx
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        call dword ptr [dispatch_f15_493a60]
        push eax
        push 0x56c9ac
        call dword ptr [bt_log]
        add esp, 0xc
        mov dword ptr [esi + 0x50], 0x1
        test edi, edi
        mov dword ptr [esi + 0x68], 0x11
        jz L_4aa4dc
        mov eax, dword ptr [edi + 0x1c]
        cmp eax, 0x78
        jz L_4aa4ce
        cmp eax, 0x79
        jnz L_4aa4dc
    L_4aa4ce:
        mov edx, dword ptr [edi + 0x10]
        mov dword ptr [ebp + 0x3064], edx
        jmp L_4aa01a
    L_4aa4dc:
        mov dword ptr [ebp + 0x3064], 0x0
        jmp L_4aa01a
    L_4aa4eb:
        push edi
        push 0x3d
        mov dword ptr [esi + 0x50], edi
        call dword ptr [global_5b7f28_addr]
        mov eax, dword ptr [eax + 0x18]
        push eax
        call dword ptr [sound_say_channel_4f5350]
        add esp, 0xc
        jmp L_4aa01c
    L_4aa507:
        mov ecx, dword ptr [esp + 0x14]
        push ecx
        call dword ptr [send_11a_if_cc_4ae390]
        push 0x56c9a4
        mov edi, eax
        call dword ptr [bt_log]
        mov ecx, dword ptr [esi]
        add esp, 0x8
        and ecx, 0xffffffef
        mov dword ptr [esi + 0x50], 0xf
        test edi, edi
        mov dword ptr [esi + 0x68], 0x12
        mov dword ptr [esi], ecx
        jz L_4aa01a
        push 0x0
        push 0x0
        push 0x726
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        push 0x0
        push edi
        push 0x11f
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [edi + 0xcc]
        push 0x0
        push 0x1
        push 0x275
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x20
        call dword ptr [send_714_4a71d0]
        mov edx, dword ptr [esi + 0x5c]
        and dh, 0xe3
        mov dword ptr [esi + 0x5c], edx
        call dword ptr [send_b16_via_5b7f00_4f59c0]
        cmp eax, 0x1
        jnz L_4aa59f
        mov eax, dword ptr [esi + 0x5c]
        or ah, 0x10
        jmp L_4aa5c0
    L_4aa59f:
        call dword ptr [send_b17_via_5b7efc_4f78d0]
        cmp eax, 0x1
        jnz L_4aa5ba
        call dword ptr [send_b29_via_5b7efc_4f9f00]
        test eax, eax
        jnz L_4aa5ba
        mov eax, dword ptr [esi + 0x5c]
        or ah, 0x8
        jmp L_4aa5c0
    L_4aa5ba:
        mov eax, dword ptr [esi + 0x5c]
        or ah, 0x4
    L_4aa5c0:
        mov dword ptr [esi + 0x5c], eax
        call dword ptr [send_b14_via_5b7f00_4f5980]
        call dword ptr [send_b14_via_5b7efc_4f7870]
        push 0x0
        call dword ptr [swap_5b1cd0_47a520]
        add esp, 0x4
        call dword ptr [dispatch_d14_0_496ed0]
        jmp L_4aa01a
    L_4aa5e1:
        push 0x56c994
        call dword ptr [bt_log]
        lea eax, dword ptr [ebp + 0xdbc]
        add esp, 0x4
        mov dword ptr [esi + 0x50], 0x0
        mov dword ptr [esi + 0x68], 0x13
        mov edi, eax
        mov ebx, 0x15
    L_4aa609:
        mov eax, dword ptr [edi]
        push eax
        call dword ptr [send_11a_if_cc_4ae390]
        add esp, 0x4
        test eax, eax
        jz L_4aa64c
        test dword ptr [eax + 0x18], 0x800000
        jz L_4aa64c
        mov ecx, dword ptr [eax + 0x1c]
        cmp ecx, 0x74
        jc L_4aa64c
        cmp ecx, 0x75
        ja L_4aa64c
        mov ecx, dword ptr [eax + 0x10]
        push 0x0
        push ecx
        push 0x427
        call dword ptr [send_11b_49adc0]
        mov edx, dword ptr [eax + 0x8]
        push edx
        push 0x52
        call dword ptr [send_127_49ad10]
        add esp, 0x14
    L_4aa64c:
        add edi, 0x14
        dec ebx
        jnz L_4aa609
        jmp L_4aa01a
    L_4aa657:
        push 0x56c98c
        call dword ptr [bt_log]
        push 0x1
        push 0x1
        push 0x25d
        mov dword ptr [esi + 0x50], edi
        mov dword ptr [esi + 0x68], 0x14
        call dword ptr [send_125_49ab80]
        push 0x1
        push 0x1
        push 0x25c
        call dword ptr [send_125_49ab80]
        add esp, 0x1c
        jmp L_4aa01c
    L_4aa68f:
        push 0x56c97c
        call dword ptr [bt_log]
        push 0x1
        push 0x1
        push 0x242
        mov dword ptr [esi + 0x50], edi
        mov dword ptr [esi + 0x68], 0x15
        call dword ptr [send_125_49ab80]
        push 0x1
        push 0x1
        push 0x25b
        call dword ptr [send_125_49ab80]
        add esp, 0x1c
        jmp L_4aa01c
    L_4aa6c7:
        mov eax, dword ptr [ebp + 0x28]
        test ah, 0x1
        jnz L_4aa714
        push 0x56c96c
        call dword ptr [bt_log]
        add esp, 0x4
        push edi
        push edi
        push 0x928
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        push edi
        push 0x3a
        call dword ptr [global_5b7f28_addr]
        mov eax, dword ptr [eax + 0x18]
        push eax
        call dword ptr [sound_say_channel_4f5350]
        add esp, 0xc
        mov dword ptr [esi + 0x68], 0x1b
        mov dword ptr [esi + 0x50], edi
        jmp L_4aa01c
    L_4aa714:
        push edi
        push 0x3b
        call dword ptr [global_5b7f28_addr]
        mov ecx, dword ptr [eax + 0x18]
        push ecx
        call dword ptr [sound_say_channel_4f5350]
        add esp, 0xc
        mov dword ptr [esi + 0x50], edi
        jmp L_4aa01c
    L_4aa730:
        mov eax, dword ptr [ebp + 0x28]
        test ah, 0x8
        jnz L_4aa01a
        call dword ptr [counter_below_field_9c_4f22a0]
        test eax, eax
        jz L_4aa01a
        push 0x56c960
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0x50], 0x4
        mov dword ptr [esi + 0x68], 0x1c
        jmp L_4aa01c
    L_4aa769:
        mov edx, dword ptr [esp + 0x14]
        push edx
        call dword ptr [send_11a_if_cc_4ae390]
        push 0x56c954
        mov edi, eax
        call dword ptr [bt_log]
        add esp, 0x8
        mov dword ptr [esi + 0x50], ebx
        test edi, edi
        mov dword ptr [esi + 0x68], 0x1e
        jz L_4aa01a
        push 0x0
        push 0x0
        push 0x726
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        push 0x0
        push edi
        push 0x11f
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [edi + 0xcc]
        push 0x1
        push 0x0
        push 0x256
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x20
        test eax, eax
        jnz L_4aa7dd
        mov dword ptr [esi + 0x50], eax
    L_4aa7dd:
        call dword ptr [dispatch_723_if_marked_4a7270]
        jmp L_4aa01a
    L_4aa7e7:
        lea ecx, dword ptr [esp + 0x10]
        push ecx
        call dword ptr [owner_flags28_bit23_4ae3f0]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_4aa01c
        cmp dword ptr [esp + 0x10], edi
        jnz L_4aa80b
        push edi
        push 0x20000000
        jmp L_4aa849
    L_4aa80b:
        push 0x56c944
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0x50], 0x2
        mov dword ptr [esi + 0x68], 0x1f
        jmp L_4aa01c
    L_4aa82b:
        lea edx, dword ptr [esp + 0x10]
        push edx
        call dword ptr [owner_flags28_bit24_4ae3c0]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_4aa856
        cmp dword ptr [esp + 0x10], edi
        jnz L_4aa861
        push edi
        push 0x10000000
    L_4aa849:
        push 0x283
        call dword ptr [send_125_49ab80]
        add esp, 0xc
    L_4aa856:
        mov dword ptr [ebp + 0x2e38], edi
        jmp L_4aa01c
    L_4aa861:
        push 0x56c938
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0x50], 0x2
        mov dword ptr [esi + 0x68], 0x20
        jmp L_4aa01c
    L_4aa881:
        cmp eax, 0x9
        jnz L_4aa935
        call dword ptr [min_dist_4811e0]
        fst dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c530]
        fnstsw ax
        test ah, 0x1
        jz L_4aa8b3
        lea eax, dword ptr [esp + 0x10]
        push edi
        push eax
        push 0x251
        call dword ptr [send_125_49ab80]
        add esp, 0xc
    L_4aa8b3:
        mov eax, dword ptr [esi + 0x68]
        sub eax, 0x1f
        jz L_4aa918
        dec eax
        jz L_4aa8ea
        mov eax, dword ptr [ebp + 0x3c]
        xor ecx, ecx
        mov edx, dword ptr [esi + 0x6c]
        cmp eax, 0x1
        setle cl
        dec ecx
        and ecx, 0x2
        push ecx
        push edx
        push 0x264
        call dword ptr [send_125_49ab80]
        add esp, 0xc
        mov dword ptr [esi + 0x50], edi
        mov dword ptr [esi + 0x68], edi
        jmp L_4aaebd
    L_4aa8ea:
        mov ecx, dword ptr [ebp + 0x3c]
        xor eax, eax
        cmp ecx, 0x1
        mov ecx, dword ptr [esi + 0x6c]
        setle al
        dec eax
        and eax, 0x2
        or al, 0x4
        push eax
        push ecx
        push 0x264
        call dword ptr [send_125_49ab80]
        add esp, 0xc
        mov dword ptr [esi + 0x50], edi
        mov dword ptr [esi + 0x68], edi
        jmp L_4aaebd
    L_4aa918:
        mov edx, dword ptr [esi + 0x6c]
        push edi
        push edx
        push 0x27c
        call dword ptr [send_125_49ab80]
        add esp, 0xc
        mov dword ptr [esi + 0x50], edi
        mov dword ptr [esi + 0x68], edi
        jmp L_4aaebd
    L_4aa935:
        cmp eax, 0xb
        jnz L_4aaebd
        lea edi, dword ptr [esi + 0x74]
        xor ebx, ebx
        mov eax, edi
        push ebx
        push ebx
        push 0x11b
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x5c], 0x447a0000
        mov dword ptr [esp + 0x4c], ecx
        mov dword ptr [esp + 0x58], ebx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x50], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x54], eax
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x54], eax
        push ebx
        push 0x400000
        push 0x40a00000
        push ecx
        push ebx
        call dword ptr [global_5b7ff4_get]
        lea edx, dword ptr [esp + 0x54]
        push eax
        push edx
        push 0x4ad190
        call dword ptr [grid_visit_cells_4a6e40]
        mov eax, dword ptr [esp + 0x6c]
        add esp, 0x20
        cmp eax, ebx
        jz L_4aaa99
        mov eax, dword ptr [eax + 0x1c]
        push eax
        call dword ptr [is_33_36_or_39_3b_4a5730]
        add esp, 0x4
        test eax, eax
        jnz L_4aaa99
        mov ecx, dword ptr [esp + 0x4c]
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4aaac8
        call dword ptr [min_dist_4811e0]
        fst dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c530]
        fnstsw ax
        test ah, 0x1
        jz L_4aaa0b
        lea edx, dword ptr [esp + 0x10]
        push ebx
        push edx
        push 0x251
        call dword ptr [send_125_49ab80]
        add esp, 0xc
    L_4aaa0b:
        mov eax, dword ptr [esi + 0x68]
        sub eax, 0x1f
        jz L_4aaa78
        dec eax
        jz L_4aaa46
        mov ecx, dword ptr [ebp + 0x3c]
        xor eax, eax
        cmp ecx, 0x1
        mov ecx, dword ptr [esp + 0x4c]
        setle al
        mov edx, dword ptr [ecx + 0x10]
        dec eax
        and eax, 0x2
        push eax
        push edx
        push 0x264
        call dword ptr [send_125_49ab80]
        add esp, 0xc
        mov dword ptr [esi + 0x50], ebx
        mov dword ptr [esi + 0x68], ebx
        jmp L_4aaebb
    L_4aaa46:
        mov edx, dword ptr [ebp + 0x3c]
        mov ecx, dword ptr [esp + 0x4c]
        xor eax, eax
        cmp edx, 0x1
        mov edx, dword ptr [ecx + 0x10]
        setle al
        dec eax
        and eax, 0x2
        or al, 0x4
        push eax
        push edx
        push 0x264
        call dword ptr [send_125_49ab80]
        add esp, 0xc
        mov dword ptr [esi + 0x50], ebx
        mov dword ptr [esi + 0x68], ebx
        jmp L_4aaebb
    L_4aaa78:
        mov eax, dword ptr [esp + 0x4c]
        push ebx
        mov ecx, dword ptr [eax + 0x10]
        push ecx
        push 0x27c
        call dword ptr [send_125_49ab80]
        add esp, 0xc
        mov dword ptr [esi + 0x50], ebx
        mov dword ptr [esi + 0x68], ebx
        jmp L_4aaebb
    L_4aaa99:
        mov ecx, dword ptr [ebp + 0x3c]
        xor eax, eax
        cmp ecx, 0x1
        mov ecx, dword ptr [esi + 0x68]
        setle al
        dec eax
        and eax, 0x2
        sub ecx, 0x1f
        jz L_4aaab7
        dec ecx
        jnz L_4aaac8
        or al, 0x4
        jmp L_4aaab9
    L_4aaab7:
        or al, 0x1
    L_4aaab9:
        push eax
        push edi
        push 0x265
        call dword ptr [send_125_49ab80]
        add esp, 0xc
    L_4aaac8:
        mov dword ptr [esi + 0x50], ebx
        mov dword ptr [esi + 0x68], ebx
        jmp L_4aaebb
    L_4aaad3:
        cmp eax, 0xd
        jnz L_4aaebd
        mov edx, dword ptr [esp + 0x14]
        push edx
        call dword ptr [send_11a_if_cc_4ae390]
        add esp, 0x4
        cmp eax, edi
        jz L_4aab0a
        mov ecx, dword ptr [esi + 0x6c]
        mov edx, dword ptr [eax + 0xcc]
        push ecx
        push 0xc3
        push 0x27a
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4aab0a:
        mov dword ptr [esi + 0x50], edi
        mov dword ptr [esi + 0x68], edi
        jmp L_4aaebd
    L_4aab15:
        cmp eax, 0xb
        jnz L_4aaebd
        mov eax, dword ptr [esp + 0x14]
        push eax
        call dword ptr [send_11a_if_cc_4ae390]
        add esp, 0x4
        cmp eax, edi
        jz L_4aab0a
        mov edx, dword ptr [eax + 0xcc]
        lea ecx, dword ptr [esi + 0x74]
        push ecx
        push 0xc4
        push 0x27a
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x50], edi
        mov dword ptr [esi + 0x68], edi
        jmp L_4aaebd
    L_4aab57:
        cmp eax, 0x8
        jnz L_4aaebd
        mov eax, dword ptr [esi + 0x6c]
        push edi
        push eax
        push 0x26c
        call dword ptr [send_125_49ab80]
        add esp, 0xc
        mov dword ptr [esi + 0x50], edi
        mov dword ptr [esi + 0x68], edi
        jmp L_4aaebd
    L_4aab7d:
        cmp eax, 0xc
        jnz L_4aaebd
        cmp dword ptr [esi + 0x70], edi
        jle L_4aabcd
        lea edi, dword ptr [ebp + 0xdbc]
        mov ebx, 0x15
    L_4aab96:
        mov ecx, dword ptr [edi]
        push ecx
        call dword ptr [send_11a_if_cc_4ae390]
        add esp, 0x4
        test eax, eax
        jz L_4aabc7
        test dword ptr [eax + 0x18], 0x800000
        jz L_4aabc7
        mov ecx, dword ptr [esi + 0x70]
        lea edx, dword ptr [esi + 0x74]
        push edx
        mov edx, dword ptr [eax + 0x10]
        push ecx
        push 0x21f
        push edx
        call dword ptr [send_11a_forward_49ace0]
        add esp, 0x10
    L_4aabc7:
        add edi, 0x14
        dec ebx
        jnz L_4aab96
    L_4aabcd:
        mov dword ptr [esi + 0x50], 0x0
        jmp L_4aaebb
    L_4aabd9:
        cmp eax, 0xb
        jnz L_4aaebd
        mov dword ptr [esi + 0x50], edi
        mov dword ptr [esi + 0x68], edi
        jmp L_4aaebd
    L_4aabed:
        cmp eax, 0x9
        jnz L_4aaebd
        mov eax, dword ptr [esi + 0x6c]
        push eax
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        xor ebx, ebx
        add esp, 0x4
        cmp edi, ebx
        jz L_4aac40
        mov ecx, dword ptr [edi + 0xcc]
        push ebx
        push ebx
        push 0x24c
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_4aac40
        mov edx, dword ptr [edi + 0x1c]
        push edx
        call dword ptr [sound_slot_reserve_4f21e0]
        add esp, 0x4
        test eax, eax
        jz L_4aac40
        mov eax, dword ptr [esi + 0x6c]
        push eax
        call dword ptr [dispatch_f13_493a30]
        add esp, 0x4
    L_4aac40:
        mov dword ptr [esi + 0x50], ebx
        mov dword ptr [esi + 0x68], ebx
        jmp L_4aaebb
    L_4aac4b:
        cmp eax, 0x8
        jnz L_4aaebd
        mov ecx, dword ptr [esi + 0x6c]
        lea edx, dword ptr [esp + 0x64]
        push edx
        push 0x1
        push 0x270
        mov dword ptr [esp + 0x70], ecx
        call dword ptr [send_125_49ab80]
        add esp, 0xc
        mov dword ptr [esi + 0x50], 0x1
        jmp L_4aaebd
    L_4aac7b:
        cmp eax, 0x8
        jnz L_4aaebd
        mov eax, dword ptr [esi + 0x6c]
        lea ecx, dword ptr [esp + 0x64]
        push ecx
        push 0x1
        push 0x271
        mov dword ptr [esp + 0x70], eax
        call dword ptr [send_125_49ab80]
        add esp, 0xc
        mov dword ptr [esi + 0x50], 0x1
        jmp L_4aaebd
    L_4aacab:
        cmp eax, 0xa
        jnz L_4aaebd
        mov edx, dword ptr [esi + 0x6c]
        push edi
        push edx
        push 0x259
        call dword ptr [send_125_49ab80]
        add esp, 0xc
        mov dword ptr [esi + 0x50], edi
        mov dword ptr [esi + 0x68], edi
        jmp L_4aaebd
    L_4aacd1:
        cmp eax, 0xb
        jnz L_4aaebd
        lea eax, dword ptr [esi + 0x74]
        push edi
        push eax
        push 0x26f
        call dword ptr [send_125_49ab80]
        add esp, 0xc
        mov dword ptr [esi + 0x50], edi
        mov dword ptr [esi + 0x68], edi
        jmp L_4aaebd
    L_4aacf7:
        cmp eax, 0x8
        jnz L_4aaebd
        xor edi, edi
        lea ebx, dword ptr [ebp + 0xdbc]
    L_4aad08:
        mov ecx, dword ptr [ebx]
        push ecx
        call dword ptr [send_11a_if_cc_4ae390]
        add esp, 0x4
        test eax, eax
        jz L_4aad21
        mov edx, dword ptr [eax + 0x10]
        mov ecx, dword ptr [esi + 0x6c]
        cmp edx, ecx
        jz L_4aad36
    L_4aad21:
        inc edi
        add ebx, 0x14
        cmp edi, 0x15
        jl L_4aad08
        mov dword ptr [esi + 0x68], 0x0
        jmp L_4aaebb
    L_4aad36:
        mov eax, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x21c
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_4aae2d
        lea ecx, dword ptr [edi + edi*4]
        mov edx, dword ptr [ebp + ecx*4 + 0xdbc]
        lea ebx, dword ptr [ebp + ecx*4 + 0xdbc]
        test byte ptr [edx + 0x44], 0x28
        jnz L_4aae2d
        mov eax, dword ptr [esi + 0x6c]
        push eax
        call dword ptr [dispatch_f13_493a30]
        xor edi, edi
        mov dword ptr [esi + 0x50], edi
        mov ecx, dword ptr [ebp + 0x3064]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x8
        cmp eax, edi
        jz L_4aadcf
        mov edx, dword ptr [eax + 0xcc]
        cmp edx, edi
        jz L_4aadcf
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x40]
        push eax
        rep stosd
        lea eax, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x44], 0x1
        push eax
        push 0x235
        push edx
        mov dword ptr [esp + 0x64], 0x64
        call dword ptr [input_dispatch]
        add esp, 0x10
        xor edi, edi
    L_4aadcf:
        mov ecx, dword ptr [esi + 0x6c]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, edi
        jz L_4aadf7
        mov edx, dword ptr [eax + 0x10]
        push edx
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_by_field40_164_4b03a0]
        push eax
        call dword ptr [fieldb4_default2_4b16b0]
        add esp, 0xc
    L_4aadf7:
        mov eax, dword ptr [ebx]
        mov ecx, dword ptr [eax + 0x44]
        or ecx, 0x8
        mov dword ptr [eax + 0x44], ecx
        mov dword ptr [esi + 0x68], edi
        mov dword ptr [esi + 0x50], edi
        call dword ptr [dispatch_723_if_marked_4a7270]
        push edi
        push 0x3c
        call dword ptr [global_5b7f28_addr]
        mov eax, dword ptr [eax + 0x18]
        push eax
        call dword ptr [sound_say_channel_4f5350]
        add esp, 0xc
        mov dword ptr [esi + 0x68], 0x0
        jmp L_4aaebb
    L_4aae2d:
        mov dword ptr [esi + 0x68], 0x11
        mov dword ptr [esi + 0x50], 0x1
        mov dword ptr [esi + 0x68], 0x0
        jmp L_4aaebb
    L_4aae44:
        cmp eax, 0xb
        jnz L_4aaebd
        mov ecx, dword ptr [esp + 0x14]
        push ecx
        call dword ptr [send_11a_if_cc_4ae390]
        lea edx, dword ptr [esi + 0x74]
        mov edi, eax
        add esp, 0x4
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x40], eax
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x44], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x48], edx
        call dword ptr [counter_below_field_9c_4f22a0]
        test eax, eax
        jz L_4aaeaf
        test edi, edi
        jz L_4aaeaf
        push 0x0
        push 0x17c
        call dword ptr [sound_play_slot_plain_4f4870]
        mov ecx, dword ptr [edi + 0xcc]
        lea eax, dword ptr [esp + 0x48]
        push 0x0
        push eax
        push 0x276
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x18
        mov dword ptr [esi + 0x68], 0x0
        call dword ptr [global_5b8370_inc]
    L_4aaeaf:
        mov dword ptr [esi + 0x50], 0x0
        call dword ptr [dispatch_723_if_marked_4a7270]
    L_4aaebb:
        xor edi, edi
    L_4aaebd:
        mov eax, dword ptr [esi + 0x50]
        cmp eax, edi
        mov dword ptr [esi + 0x54], eax
        jnz L_4aaecd
        mov dword ptr [ebp + 0x2e38], edi
    L_4aaecd:
        cmp dword ptr [esp + 0x14], edi
        jz L_4aaf4f
        cmp dword ptr [ebp + 0x18], 0x1
        jnz L_4aaf4f
        test byte ptr [ebp + 0x1c], 0x8
        mov eax, dword ptr [ebp + 0x28]
        jz L_4aaf1b
        test ah, 0x10
        jnz L_4aaf81
        or ah, 0x10
        mov esi, 0x8
        mov dword ptr [ebp + 0x28], eax
        add ebp, 0x1124
    L_4aaefc:
        mov edx, dword ptr [ebp]
        push 0x1
        push edx
        call dword ptr [obj_set_flag4_4056e0]
        add esp, 0x8
        add ebp, 0x4
        dec esi
        jnz L_4aaefc
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa8
        ret
    L_4aaf1b:
        test ah, 0x10
        jz L_4aaf81
        and ah, 0xef
        mov esi, 0x8
        mov dword ptr [ebp + 0x28], eax
        add ebp, 0x1124
    L_4aaf31:
        mov eax, dword ptr [ebp]
        push edi
        push eax
        call dword ptr [obj_set_flag4_4056e0]
        add esp, 0x8
        add ebp, 0x4
        dec esi
        jnz L_4aaf31
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa8
        ret
    L_4aaf4f:
        test byte ptr [ebp + 0x1c], 0x8
        jz L_4aaf81
        mov eax, dword ptr [ebp + 0x28]
        test ah, 0x10
        jz L_4aaf81
        and ah, 0xef
        mov esi, 0x8
        mov dword ptr [ebp + 0x28], eax
        add ebp, 0x1124
    L_4aaf6e:
        mov ecx, dword ptr [ebp]
        push edi
        push ecx
        call dword ptr [obj_set_flag4_4056e0]
        add esp, 0x8
        add ebp, 0x4
        dec esi
        jnz L_4aaf6e
    L_4aaf81:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa8
        ret
    }
}
RE_HOOK(0x4a98f0, command_buttons_update_4a98f0, "81 ec a8 00 00 00 a1 c0 79 5b 00");
