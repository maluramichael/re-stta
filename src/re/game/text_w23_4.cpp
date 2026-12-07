// Nachbauten aus Welle 23, Paket 4: Rückrufe, die in der Exe nur als Direktwert vorkommen (Nachrichtenfunktionen von
// Tabelleneinträgen, Ereignis-Rückrufe, Zeichenrückrufe), 1:1 als naked asm. Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

auto* const locale_get_string_offset = re::orig<const char* __cdecl(int base, int offset)>(0x401740);
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
auto* const renderer_table = re::orig<uint8_t* __cdecl()>(0x402460);
auto* const font_get_402d70 = re::orig<int* __cdecl(int)>(0x402d70);
auto* const global_5b1910_get = re::orig<int __cdecl()>(0x402da0);
auto* const input_dispatch_833_all_4054b0 = re::orig<int __cdecl(void*, void*, void*)>(0x4054b0);
auto* const table_mark_1dc_4314d0 = re::orig<uint32_t __cdecl(void* p, int id)>(0x4314d0);
auto* const toggle_state_1c_433c90 = re::orig<int __cdecl(void* p, int on)>(0x433c90);
auto* const field_c_20_clear_433ce0 = re::orig<void* __cdecl(void* p)>(0x433ce0);
auto* const state_toggle_f8_433d10 = re::orig<void __cdecl(void* p)>(0x433d10);
auto* const state_7_random_advance_433d70 = re::orig<int __cdecl(void* p)>(0x433d70);
auto* const state_name_index_434410 = re::orig<int __cdecl(const char* name)>(0x434410);
auto* const offer_target_clear_43ea10 = re::orig<int __cdecl(void*)>(0x43ea10);
auto* const flags58_clear_43ea80 = re::orig<void* __cdecl(void* p)>(0x43ea80);
auto* const point_visible_45b250 = re::orig<int __cdecl(void* a, const float* pt)>(0x45b250);
auto* const id_list_add_45b4a0 = re::orig<int __cdecl(void* p, void* q)>(0x45b4a0);
auto* const timers_age_45b500 = re::orig<void __cdecl(void* p)>(0x45b500);
auto* const counters_differ_47a590 = re::orig<int __cdecl()>(0x47a590);
auto* const generic_flame_emit_48f550 =
    re::orig<int __cdecl(uint8_t* p, const float* pos, const float* vel, int ignore)>(0x48f550);
auto* const generic_flame_on_message_48f8b0 =
    re::orig<int __cdecl(uint8_t* obj, int a2, uint32_t msg, uint8_t* data, int a5)>(0x48f8b0);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const send_11b_49adc0 = re::orig<void* __cdecl()>(0x49adc0);
auto* const dispatch_113_49ade0 = re::orig<int __cdecl(int, int)>(0x49ade0);
auto* const fn_4a5280 = re::orig<int __cdecl(void*, void*, uint32_t, const void*, const void*, int)>(0x4a5280);
auto* const last_not_minus1_of3_at48_4aea90 = re::orig<int __cdecl(int)>(0x4aea90);
auto* const row_value_by_type_bit_4b1100 = re::orig<int __cdecl(void* p)>(0x4b1100);
auto* const row_field14_4b12d0 = re::orig<int __cdecl(void* obj)>(0x4b12d0);
auto* const global_5b7ec8_get = re::orig<int __cdecl()>(0x4edae0);
auto* const global_5b7e88_get = re::orig<void* __cdecl()>(0x4effd0);
auto* const global_5b7ec4_get = re::orig<void* __cdecl()>(0x4f0020);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const index_by_name_59647c_4f0380 = re::orig<int __cdecl(const char*)>(0x4f0380);
auto* const sound_play_plain_volume_4f4c10 = re::orig<int __cdecl(int, const void*)>(0x4f4c10);
auto* const sample_stop_4f4c70 = re::orig<int __cdecl(int)>(0x4f4c70);
auto* const sound_set_entry_vec3_4f55d0 = re::orig<int* __cdecl(int, const void*)>(0x4f55d0);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const cargoship_on_message_510080 =
    re::orig<int __cdecl(uint8_t* obj, int a2, uint32_t msg, int a4, int* a5)>(0x510080);
auto* const entry_find_or_create_511c10 = re::orig<int __cdecl(int, int*, int)>(0x511c10);
auto* const node_recycle_by_key_511d90 = re::orig<int __cdecl(int)>(0x511d90);
auto* const ds10ship_message_514780 = re::orig<int __cdecl(void*, int, uint32_t, void*, void*)>(0x514780);
auto* const table_entry_by_name_51bb70 = re::orig<char* __cdecl(uint8_t*, const char*)>(0x51bb70);
auto* const entries_resolve_type8_pairs_51ca70 = re::orig<int __cdecl(int, uint32_t, int)>(0x51ca70);
auto* const obj_inner_get_14_18_51cb40 = re::orig<int __cdecl(void*, int*, int*)>(0x51cb40);
auto* const send_35fff_table560990_7_51d490 = re::orig<int __cdecl(uint8_t* p1, uint8_t* p2)>(0x51d490);
auto* const slot_counts_draw_523830 = re::orig<int __cdecl(uint8_t* target, uint8_t* p)>(0x523830);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const timer_delete = re::orig<void __cdecl(void* timer)>(0x537560);
auto* const timer_add_537610 = re::orig<int __cdecl(void*, int, int, int)>(0x537610);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const string_draw_minus_scaled_width_5386e0 =
    re::orig<int __cdecl(void*, int, int, float, float, uint32_t, uint32_t)>(0x5386e0);
auto* const text_draw_until_width_538c40 =
    re::orig<int __cdecl(int, int, int, float, float, float, float, float, uint32_t)>(0x538c40);
auto* const list_58_find_next_by_key_539f20 = re::orig<int __cdecl(int, int, int)>(0x539f20);
auto* const quad_submit_53a900 = re::orig<int __cdecl(int, void*, int, int, int, int)>(0x53a900);
auto* const list58_call_53a780_53b030 = re::orig<int __cdecl(void*, uint8_t*, float, float, uint32_t)>(0x53b030);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const quat_rotate_vec3_53d050 = re::orig<float* __cdecl(const float*, const float*, float*)>(0x53d050);
auto* const engine_noop = re::orig<void __cdecl()>(0x53f5c0);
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
auto* const fill_bytes_backward_5455a0 = re::orig<void* __cdecl(void*, int, int)>(0x5455a0);
auto* const file_load_dispatch_wrapper_545d20 =
    re::orig<int __cdecl(const char* path, void* display, int* out, int a)>(0x545d20);
auto* const obj_nearest_by_name1c_54aa40 = re::orig<int __cdecl(void*, const char*, const float*, void*)>(0x54aa40);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
}  // namespace

// Zustandsrückruf: ev[0] = Objekt o, ev[1] = Ereignis 0..15 (Sprungtabelle 0x450d58). Meist o+0x60 = o+0x64 und
// danach flags58_clear_43ea80(o, alter Zustand); je nach Ereignis vorher toggle_state_1c_433c90,
// state_toggle_f8_433d10, field_c_20_clear_433ce0, o+0x60 = 0xc, o+0x188 = 0xd; 14/15: Nachricht 0x1c14/0x1c15 an das
// Ziel aus send_11a(o+0xe8). Als naked asm 1:1 aus dem Listing (mit cl übersetzt und Befehl für Befehl gegen die Exe
// verglichen; abweichend nur DS-Präfix, call über Zeiger, Sprungtabelle als cmp/je-Kette).
// FUNCTION: STTA 0x450bc0
__declspec(naked) int __cdecl state_event_cb_450bc0(int /*a1*/, int* /*ev*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        push esi
        push edi
        mov esi, dword ptr [eax]
        mov eax, dword ptr [eax + 0x4]
        cmp eax, 0xf
        mov edi, dword ptr [esi + 0x60]
        ja L_450bf9
        cmp eax, 0
        je L_450bda
        cmp eax, 1
        je L_450c29
        cmp eax, 2
        je L_450c32
        cmp eax, 3
        je L_450be3
        cmp eax, 4
        je L_450c06
        cmp eax, 5
        je L_450c29
        cmp eax, 6
        je L_450c32
        cmp eax, 7
        je L_450c4e
        cmp eax, 8
        je L_450c74
        cmp eax, 9
        je L_450c88
        cmp eax, 10
        je L_450cae
        cmp eax, 11
        je L_450c3b
        cmp eax, 12
        je L_450c61
        cmp eax, 13
        je L_450bf9
        cmp eax, 14
        je L_450ccb
        cmp eax, 15
        je L_450d1a
        int 3  // Sprungtabelle 0x450d58 (16 Einträge), eax vorher geprüft
    L_450bda:
        mov eax, dword ptr [esi + 0x64]
        pop edi
        mov dword ptr [esi + 0x60], eax
        pop esi
        ret
    L_450be3:
        mov eax, dword ptr [esi + 0xe8]
        push eax
        push esi
        call dword ptr [toggle_state_1c_433c90]
        mov ecx, dword ptr [esi + 0x64]
        add esp, 0x8
        mov dword ptr [esi + 0x60], ecx
    L_450bf9:
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
    L_450c03:
        pop edi
        pop esi
        ret
    L_450c06:
        mov edx, dword ptr [esi + 0xe8]
        push edx
        push esi
        call dword ptr [toggle_state_1c_433c90]
        mov eax, dword ptr [esi + 0x64]
        add esp, 0x8
        mov dword ptr [esi + 0x60], eax
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_450c29:
        mov ecx, dword ptr [esi + 0x64]
        pop edi
        mov dword ptr [esi + 0x60], ecx
        pop esi
        ret
    L_450c32:
        push esi
        call dword ptr [state_toggle_f8_433d10]
        add esp, 0x4
    L_450c3b:
        mov edx, dword ptr [esi + 0x64]
        push edi
        push esi
        mov dword ptr [esi + 0x60], edx
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_450c4e:
        call dword ptr [engine_noop]
        push esi
        call dword ptr [field_c_20_clear_433ce0]
        add esp, 0x4
        call dword ptr [engine_noop]
    L_450c61:
        mov eax, dword ptr [esi + 0x64]
        push edi
        push esi
        mov dword ptr [esi + 0x60], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_450c74:
        push edi
        push esi
        mov dword ptr [esi + 0x60], 0xc
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_450c88:
        cmp edi, 0xa
        jz L_450bf9
        mov eax, dword ptr [esi + 0x58]
        test al, 0x2
        jnz L_450bf9
        and al, 0xfe
        push edi
        push esi
        mov dword ptr [esi + 0x58], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_450cae:
        mov ecx, dword ptr [esi + 0x64]
        push edi
        push esi
        mov dword ptr [esi + 0x188], 0xd
        mov dword ptr [esi + 0x60], ecx
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_450ccb:
        mov ecx, dword ptr [esi + 0xe8]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_450c03
        mov edx, dword ptr [esi + 0x2c]
        push 0x0
        mov ecx, dword ptr [edx + 0x10]
        mov edx, dword ptr [eax + 0xcc]
        push ecx
        push 0x1c14
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_450c03
        push eax
        push esi
        mov dword ptr [esi + 0xe8], eax
        call dword ptr [toggle_state_1c_433c90]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_450d1a:
        mov eax, dword ptr [esi + 0xe8]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_450c03
        mov ecx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x1c15
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0xe8], 0x0
        pop edi
        pop esi
        ret
    }
}
RE_HOOK(0x450bc0, state_event_cb_450bc0, "8b 44 24 08 56 57");

// Ereignis-Rückruf (eingetragen von 0x516e10, ctx = {Objekt, 2}): nur bei ev[1] == 2. Sucht die Kindknoten "DL" und
// "DR" (0x541a60), baut daraus zwei Punkt/Richtung-Paare (fehlt einer: Position aus *(o+0x10)+0x44 mit festen Werten)
// und schickt sie als Nachricht 0x92c mit o+0x98 über global_5b7e88_get/input_dispatch. Als naked asm 1:1 aus dem
// Listing (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix, call über
// Zeiger).
// FUNCTION: STTA 0x516e40
__declspec(naked) int __cdecl event_cb_dl_dr_msg92c_516e40(int /*a1*/, int* /*ev*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        sub esp, 0x84
        push ebx
        mov ebx, dword ptr [eax]
        mov eax, dword ptr [eax + 0x4]
        sub eax, 0x2
        jnz L_516fdd
        push esi
        lea eax, dword ptr [esp + 0x48]
        push edi
        mov edi, dword ptr [esp + 0x94]
        lea ecx, dword ptr [esp + 0x50]
        push eax
        push ecx
        push 0x589a20
        push edi
        xor esi, esi
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_516ece
        mov edx, dword ptr [esp + 0x80]
        mov eax, dword ptr [esp + 0x84]
        mov ecx, dword ptr [esp + 0x88]
        mov dword ptr [esp + 0x2c], edx
        mov edx, dword ptr [esp + 0x8c]
        mov dword ptr [esp + 0x30], eax
        mov eax, dword ptr [esp + 0x50]
        mov dword ptr [esp + 0x34], ecx
        mov ecx, dword ptr [esp + 0x54]
        mov dword ptr [esp + 0x38], edx
        mov edx, dword ptr [esp + 0x58]
        mov dword ptr [esp + 0x3c], eax
        mov eax, dword ptr [esp + 0x5c]
        mov dword ptr [esp + 0x40], ecx
        mov dword ptr [esp + 0x44], edx
        mov dword ptr [esp + 0x48], eax
        jmp L_516ed3
    L_516ece:
        mov esi, 0x1
    L_516ed3:
        lea ecx, dword ptr [esp + 0x4c]
        lea edx, dword ptr [esp + 0x50]
        push ecx
        push edx
        push 0x589a1c
        push edi
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_516f3f
        mov eax, dword ptr [esp + 0x80]
        mov ecx, dword ptr [esp + 0x84]
        mov edx, dword ptr [esp + 0x88]
        mov dword ptr [esp + 0xc], eax
        mov eax, dword ptr [esp + 0x8c]
        mov dword ptr [esp + 0x10], ecx
        mov ecx, dword ptr [esp + 0x70]
        mov dword ptr [esp + 0x14], edx
        mov edx, dword ptr [esp + 0x74]
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr [esp + 0x78]
        mov dword ptr [esp + 0x1c], ecx
        mov ecx, dword ptr [esp + 0x7c]
        mov dword ptr [esp + 0x20], edx
        test esi, esi
        mov dword ptr [esp + 0x24], eax
        mov dword ptr [esp + 0x28], ecx
        jz L_516fbc
    L_516f3f:
        mov eax, dword ptr [ebx + 0x10]
        mov edx, dword ptr [eax + 0x44]
        mov dword ptr [esp + 0xc], edx
        mov ecx, dword ptr [eax + 0x48]
        mov dword ptr [esp + 0x10], ecx
        mov edx, dword ptr [eax + 0x4c]
        mov dword ptr [esp + 0x14], edx
        mov dword ptr [esp + 0x18], 0x3f800000
        mov dword ptr [esp + 0x1c], 0x0
        mov dword ptr [esp + 0x20], 0xbf800000
        mov dword ptr [esp + 0x24], 0x0
        mov dword ptr [esp + 0x28], 0x3f800000
        mov ecx, dword ptr [eax + 0x44]
        mov dword ptr [esp + 0x2c], ecx
        mov edx, dword ptr [eax + 0x48]
        mov dword ptr [esp + 0x30], edx
        mov eax, dword ptr [eax + 0x4c]
        mov dword ptr [esp + 0x34], eax
        mov dword ptr [esp + 0x38], 0x3f800000
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0xbf800000
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x3f800000
    L_516fbc:
        mov ecx, dword ptr [ebx + 0x98]
        lea edx, dword ptr [esp + 0xc]
        push ecx
        push edx
        push 0x92c
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
    L_516fdd:
        pop ebx
        add esp, 0x84
        ret
    }
}
RE_HOOK(0x516e40, event_cb_dl_dr_msg92c_516e40, "8b 44 24 08 81 ec 84 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0x5c ("SSC2M6SS0"): 1 merkt Auslöser, Befehl "LaunchTac", 2 gibt die drei
// Tac-Fighter-Objekte frei, 0xc13 Nachricht 0x93b und Selbstabmeldung, 0xc14 lädt Tacfighter.pow und erzeugt Objekt
// Nummer n (aus dem Text) an der Position des Auslösers. Danach immer message_on_2_release_notify_538140.
// Als naked asm 1:1 aus dem Listing (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix, call über Zeiger).
// FUNCTION: STTA 0x501610
__declspec(naked) int __cdecl ssc2m6ss0_message_501610(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                       void* /*a5*/) {
    __asm {
        push ecx
        push ebx
        mov ebx, dword ptr [esp + 0xc]
        push ebp
        mov ebp, dword ptr [esp + 0x18]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x24]
        mov esi, dword ptr [eax + 0x8]
        cmp ebp, 0xc13
        ja L_5016c0
        cmp ebp, 0xc13
        jz L_501698
        mov eax, ebp
        dec eax
        jz L_501673
        dec eax
        jnz L_501799
        add esi, 0x10
        mov ebx, 0x3
    L_50164f:
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_501664
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        mov dword ptr [esi], 0x0
    L_501664:
        add esi, 0x4
        dec ebx
        jnz L_50164f
        mov ebx, dword ptr [esp + 0x18]
        jmp L_501799
    L_501673:
        push 0x1
        push 0x587958
        push edi
        mov dword ptr [esi + 0xc], edi
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        add esp, 0xc
        lea eax, dword ptr [esi + 0x10]
        xor ecx, ecx
        mov dword ptr [eax], ecx
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [eax + 0x8], ecx
        jmp L_501799
    L_501698:
        push 0x0
        push 0x0
        push 0x93b
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        push 0x0
        push 0x0
        push 0x2
        push ebx
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x20
        jmp L_501799
    L_5016c0:
        cmp ebp, 0xc14
        jnz L_501799
        mov eax, dword ptr [esp + 0x28]
        mov ecx, dword ptr [eax + 0xc]
        test ecx, ecx
        jnz L_501799
        mov eax, dword ptr [eax + 0x18]
        lea edx, dword ptr [esp + 0x18]
        push edx
        push 0x5610d4
        push eax
        call dword ptr [crt_sscanf_54d6d9]
        mov ecx, dword ptr [esp + 0x24]
        push ecx
        push 0x58798c
        call dword ptr [bt_log]
        mov eax, dword ptr [esp + 0x2c]
        add esp, 0x14
        test eax, eax
        jbe L_50170d
        dec eax
        mov dword ptr [esp + 0x18], eax
    L_50170d:
        lea edx, dword ptr [esp + 0x10]
        push 0x3f800000
        push edx
        call dword ptr [display_get]
        push eax
        push 0x56fd38
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, dword ptr [esp + 0x20]
        add esp, 0x10
        lea eax, dword ptr [edi + 0x44]
        push 0x0
        push 0x0
        push eax
        push 0x0
        push 0x0
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_arg7_540120]
        mov edx, dword ptr [esp + 0x34]
        add esp, 0x1c
        mov dword ptr [esi + edx*4 + 0x10], eax
        mov eax, dword ptr [esp + 0x18]
        mov eax, dword ptr [esi + eax*4 + 0x10]
        test eax, eax
        jz L_501799
        push eax
        push 0x587978
        call dword ptr [bt_log]
        mov ecx, dword ptr [esp + 0x20]
        add esp, 0x8
        mov eax, dword ptr [esi + ecx*4 + 0x10]
        mov edx, dword ptr [eax + 0xc]
        or edx, 0x8000000
        mov dword ptr [eax + 0xc], edx
        mov edx, dword ptr [edi + 0x40]
        mov eax, dword ptr [esp + 0x18]
        and edx, 0xfffffffa
        or edx, 0x2
        mov dword ptr [edi + 0x40], edx
        mov ecx, dword ptr [esi + eax*4 + 0x10]
        mov dword ptr [edi + 0x8c], ecx
    L_501799:
        mov ecx, dword ptr [esp + 0x1c]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x34]
        mov edx, esp
        push ecx
        push ebx
        mov dword ptr [edx], ebp
        mov dword ptr [edx + 0x4], edi
        mov dword ptr [edx + 0x8], eax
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
RE_HOOK(0x501610, ssc2m6ss0_message_501610, "51 53 8b 5c 24 0c");

// Zeichenrückruf: send_35fff_table560990_7_51d490, vier Bilder über list58_call_53a780_53b030 (das letzte versetzt um
// 0x55c960/0x55c964 minus Bildposition), drei Texte (darunter Sprachtext 0x436 + Index des Namens), dann
// input_dispatch_833_all_4054b0. Rückgabe 1.
// Als naked asm 1:1 aus dem Listing (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix, call über Zeiger).
// FUNCTION: STTA 0x5298f0
__declspec(naked) int __cdecl draw_cb_5298f0(void* /*target*/, void* /*a2*/, void* /*p*/) {
    __asm {
        mov eax, dword ptr [esp + 0xc]
        mov edx, dword ptr [esp + 0x8]
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x10]
        push edi
        mov edi, dword ptr [eax + 0x8]
        push eax
        push edx
        mov ecx, dword ptr [edi]
        push esi
        mov ebx, dword ptr [ecx + 0x10]
        call dword ptr [send_35fff_table560990_7_51d490]
        mov eax, dword ptr [ebx + 0xc]
        push 0x40000000
        push 0x0
        push 0x0
        mov ecx, dword ptr [eax]
        push ecx
        push esi
        call dword ptr [list58_call_53a780_53b030]
        mov edx, dword ptr [ebx + 0xc]
        push 0x40000000
        push 0x0
        push 0x0
        mov eax, dword ptr [edx + 0x10]
        push eax
        push esi
        call dword ptr [list58_call_53a780_53b030]
        mov ecx, dword ptr [edi + 0x18]
        push 0x3fc00000
        push 0x0
        push 0x0
        push ecx
        push esi
        call dword ptr [list58_call_53a780_53b030]
        mov edx, dword ptr [ebx + 0xc]
        add esp, 0x48
        mov eax, dword ptr [edx + 0x14]
        push 0x3fc00000
        fild dword ptr [eax + 0x4c]
        fsubr dword ptr ds:[0x55c960]
        fstp dword ptr [esp + 0x1c]
        fild dword ptr [eax + 0x50]
        mov edx, dword ptr [esp + 0x1c]
        fsubr dword ptr ds:[0x55c964]
        fstp dword ptr [esp + 0x20]
        mov ecx, dword ptr [esp + 0x20]
        push ecx
        push edx
        push eax
        push esi
        call dword ptr [list58_call_53a780_53b030]
        mov eax, dword ptr [ebx + 0xc]
        push 0x1
        push 0x0
        mov ecx, dword ptr [eax]
        push ecx
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x20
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
        mov edx, dword ptr [edi + 0x28]
        mov dword ptr [esp + 0x20], eax
        push ecx
        fild dword ptr [esp + 0x24]
        mov eax, dword ptr [edx + 0x10]
        fstp dword ptr [esp]
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_5386e0]
        mov eax, dword ptr [edi + 0x24]
        add esp, 0x1c
        fild dword ptr [eax + 0x10]
        push 0xffcfe1ff
        push 0x3f800000
        push ecx
        fstp dword ptr [esp]
        fild dword ptr [eax + 0xc]
        push ecx
        fstp dword ptr [esp]
        fild dword ptr [eax + 0x18]
        push ecx
        fstp dword ptr [esp]
        fild dword ptr [eax + 0x14]
        push ecx
        mov ecx, dword ptr [edi + 0x28]
        mov edx, dword ptr [ecx + 0xc]
        fstp dword ptr [esp]
        push edx
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [text_draw_until_width_538c40]
        mov eax, dword ptr [ebx + 0xc]
        push 0x1
        push 0x0
        mov ecx, dword ptr [eax + 0x14]
        push ecx
        call dword ptr [list_58_find_next_by_key_539f20]
        mov edx, dword ptr [edi + 0x1c]
        mov ebp, eax
        mov eax, dword ptr [edx + 0x4]
        push eax
        call dword ptr [index_by_name_59647c_4f0380]
        push eax
        push 0x436
        call dword ptr [locale_get_string_offset]
        fild dword ptr [ebp + 0x10]
        mov ecx, eax
        mov eax, dword ptr [ebp + 0x14]
        add esp, 0x3c
        fadd dword ptr [esp + 0x1c]
        cdq
        push 0xffcfe1ff
        push 0x3f800000
        sub eax, edx
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        mov dword ptr [esp + 0x28], eax
        push ecx
        fild dword ptr [esp + 0x2c]
        fiadd dword ptr [ebp + 0xc]
        fadd dword ptr [esp + 0x28]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_5386e0]
        mov ecx, dword ptr [ebx + 0x10]
        push -0x1
        mov edx, dword ptr [ecx + 0x14]
        push edx
        push esi
        call dword ptr [input_dispatch_833_all_4054b0]
        add esp, 0x28
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
}
RE_HOOK(0x5298f0, draw_cb_5298f0, "8b 44 24 0c 8b 54 24 08");

// Nachrichtenfunktion des Tabelleneintrags 0x63 ("SSC2M7SS6"): 1 Befehl "SetBugMode" und die fünf Einheiten
// "Hopper1" bis "Hopper5" an die Einträge binden (Nachricht 0x13), 0xc14 "zustand zustand" lesen und Nachricht 0x319
// schicken, 0xc13 Selbstabmeldung, 2 Meldung. Danach immer message_on_2_release_notify_538140.
// Als naked asm 1:1 aus dem Listing (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix, call über Zeiger).
// FUNCTION: STTA 0x5086d0
__declspec(naked) int __cdecl ssc2m7ss6_message_5086d0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                       void* /*a5*/) {
    __asm {
        sub esp, 0x30
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x44]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x44]
        cmp ebp, 0xc13
        mov eax, dword ptr [edi + 0x2c]
        mov ebx, dword ptr [eax + 0x8]
        ja L_5087c3
        jz L_5087af
        mov eax, ebp
        dec eax
        jz L_508715
        dec eax
        jnz L_508855
        push 0x588f1c
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_508855
    L_508715:
        mov eax, dword ptr [esp + 0x50]
        mov ecx, dword ptr [esp + 0x54]
        mov dword ptr [ebx + 0x8], eax
        push 0x1
        mov edx, dword ptr [ecx]
        push 0x588ea8
        push eax
        mov dword ptr [ebx + 0xc], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov edx, dword ptr [edi + 0x14]
        lea eax, dword ptr [esp + 0x20]
        lea ecx, dword ptr [esp + 0x1c]
        push eax
        push ecx
        push edx
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov ebp, dword ptr [esp + 0x28]
        add esp, 0x18
        mov esi, 0x588eb0
    L_508751:
        mov eax, dword ptr [ebp]
        push eax
        call dword ptr [send_11a_49ad60]
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ebx + 0x8]
        push ecx
        push edx
        mov edi, eax
        call dword ptr [table_entry_by_name_51bb70]
        mov ecx, dword ptr [eax + 0x40]
        mov dword ptr [eax + 0x90], edi
        and ecx, 0xfffffffc
        push 0x0
        or ecx, 0x4
        mov dword ptr [eax + 0x40], ecx
        mov edx, dword ptr [ebx + 0xc]
        mov eax, dword ptr [edi + 0xc8]
        add edx, 0x44
        push edx
        push 0x13
        push eax
        call dword ptr [input_dispatch]
        add esi, 0x4
        add esp, 0x1c
        add ebp, 0x4
        cmp esi, 0x588ec4
        jc L_508751
        mov ebp, dword ptr [esp + 0x4c]
        mov edi, dword ptr [esp + 0x44]
        jmp L_508855
    L_5087af:
        push 0x0
        push 0x0
        push 0x2
        push edi
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_508855
    L_5087c3:
        cmp ebp, 0xc14
        jnz L_508855
        mov ebx, dword ptr [esp + 0x54]
        mov eax, dword ptr [ebx + 0xc]
        test eax, eax
        jnz L_508855
        mov eax, dword ptr [ebx + 0x18]
        lea ecx, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x18]
        push ecx
        push edx
        push 0x56c64c
        push eax
        call dword ptr [crt_sscanf_54d6d9]
        lea ecx, dword ptr [esp + 0x28]
        push ecx
        call dword ptr [state_name_index_434410]
        lea edx, dword ptr [esp + 0x40]
        mov esi, eax
        push edx
        call dword ptr [state_name_index_434410]
        add esp, 0x18
        test esi, esi
        jl L_508833
        test eax, eax
        jl L_508833
        push eax
        mov eax, dword ptr [esp + 0x54]
        push esi
        push 0x319
        mov ecx, dword ptr [eax + 0x90]
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_508833:
        mov eax, dword ptr [esp + 0x50]
        mov edx, dword ptr [ebx + 0x18]
        mov ecx, dword ptr [eax + 0x90]
        add ecx, 0x100
        push ecx
        push edx
        push 0x588ef8
        call dword ptr [bt_log]
        add esp, 0xc
    L_508855:
        mov ecx, dword ptr [esp + 0x50]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x60]
        mov eax, esp
        mov dword ptr [eax], ebp
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x54]
        push eax
        push edi
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x30
        ret
    }
}
RE_HOOK(0x5086d0, ssc2m7ss6_message_5086d0, "83 ec 30 53 55 8b 6c 24 44");

// Zustandsrückruf wie 0x450bc0 für eine andere Einheitenart (Ereignis 0..15, Sprungtabelle 0x442764): Felder o+0x60,
// o+0x58, o+0x194, o+0x198, o+0x154, Aufrufe state_toggle_f8_433d10, offer_target_clear_43ea10, table_mark_1dc_4314d0,
// 15: Nachricht 0x21b an *(o+0x2c)+0xcc.
// Als naked asm 1:1 aus dem Listing (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix, call über Zeiger, Sprungtabelle als cmp/je-Kette).
// FUNCTION: STTA 0x4425b0
__declspec(naked) int __cdecl state_event_cb_4425b0(int /*a1*/, int* /*ev*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        push esi
        push edi
        mov esi, dword ptr [eax]
        mov eax, dword ptr [eax + 0x4]
        cmp eax, 0xf
        mov edi, dword ptr [esi + 0x60]
        ja L_4425fb
        cmp eax, 0
        je L_4425ca
        cmp eax, 1
        je L_4425d3
        cmp eax, 2
        je L_442671
        cmp eax, 3
        je L_4425dc
        cmp eax, 4
        je L_44268d
        cmp eax, 5
        je L_44265d
        cmp eax, 6
        je L_442608
        cmp eax, 7
        je L_4426cc
        cmp eax, 8
        je L_442622
        cmp eax, 9
        je L_4426b0
        cmp eax, 10
        je L_44273a
        cmp eax, 11
        je L_4426cc
        cmp eax, 12
        je L_4426e8
        cmp eax, 13
        je L_44272c
        cmp eax, 14
        je L_4425fb
        cmp eax, 15
        je L_442743
        int 3  // Sprungtabelle 0x442764 (16 Einträge), eax vorher geprüft
    L_4425ca:
        mov eax, dword ptr [esi + 0x64]
        pop edi
        mov dword ptr [esi + 0x60], eax
        pop esi
        ret
    L_4425d3:
        mov ecx, dword ptr [esi + 0x64]
        pop edi
        mov dword ptr [esi + 0x60], ecx
        pop esi
        ret
    L_4425dc:
        mov edx, dword ptr [esi + 0x64]
        push esi
        mov dword ptr [esi + 0x198], 0xe
        mov dword ptr [esi + 0x60], edx
        call dword ptr [offer_target_clear_43ea10]
        push esi
        call dword ptr [state_toggle_f8_433d10]
        add esp, 0x8
    L_4425fb:
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_442608:
        mov eax, dword ptr [esi + 0x194]
        push edi
        inc eax
        push esi
        mov dword ptr [esi + 0x194], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_442622:
        mov edx, dword ptr [esi + 0x58]
        mov ecx, dword ptr [esi + 0x64]
        and dh, 0xdf
        mov dword ptr [esi + 0x60], ecx
        mov eax, edx
        mov dword ptr [esi + 0x58], edx
        test al, 0x2
        mov dword ptr [esi + 0x194], 0x0
        mov dword ptr [esi + 0x198], 0xe
        jnz L_4425fb
        and al, 0xfe
        push edi
        push esi
        mov dword ptr [esi + 0x58], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44265d:
        push edi
        push esi
        mov dword ptr [esi + 0x60], 0xc
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_442671:
        push esi
        call dword ptr [state_toggle_f8_433d10]
        mov edx, dword ptr [esi + 0x64]
        add esp, 0x4
        mov dword ptr [esi + 0x60], edx
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44268d:
        mov eax, dword ptr [esi + 0x64]
        mov dword ptr [esi + 0x60], eax
        mov eax, dword ptr [esi + 0x58]
        test al, 0x2
        jnz L_4425fb
        and al, 0xfe
        push edi
        push esi
        mov dword ptr [esi + 0x58], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_4426b0:
        push esi
        call dword ptr [state_toggle_f8_433d10]
        mov ecx, dword ptr [esi + 0x64]
        add esp, 0x4
        mov dword ptr [esi + 0x60], ecx
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_4426cc:
        mov eax, dword ptr [esi + 0x64]
        push edi
        mov dword ptr [esi + 0x60], eax
        mov eax, dword ptr [esi + 0x58]
        and ah, 0xdf
        push esi
        mov dword ptr [esi + 0x58], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_4426e8:
        mov ecx, dword ptr [esi + 0x64]
        push esi
        mov dword ptr [esi + 0x198], 0xe
        mov dword ptr [esi + 0x60], ecx
        call dword ptr [state_toggle_f8_433d10]
        mov eax, dword ptr [esi + 0x108]
        add esp, 0x4
        test eax, eax
        jz L_4425fb
        mov edx, dword ptr [esi + 0x2c]
        mov ecx, dword ptr [edx + 0x10]
        push ecx
        push eax
        call dword ptr [table_mark_1dc_4314d0]
        add esp, 0x8
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44272c:
        mov eax, dword ptr [esi + 0x154]
        and al, 0xfe
        mov dword ptr [esi + 0x154], eax
    L_44273a:
        mov edx, dword ptr [esi + 0x64]
        pop edi
        mov dword ptr [esi + 0x60], edx
        pop esi
        ret
    L_442743:
        mov eax, dword ptr [esi + 0x2c]
        push 0x0
        push 0x0
        push 0x21b
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        ret
    }
}
RE_HOOK(0x4425b0, state_event_cb_4425b0, "8b 44 24 08 56 57");

// Wie 0x516e40 (eingetragen von 0x513fe0), aber mit negierten Richtungen aus den Kindknoten "DL"/"DR" und o+0x94.
// Als naked asm 1:1 aus dem Listing (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix, call über Zeiger).
// FUNCTION: STTA 0x514010
__declspec(naked) int __cdecl event_cb_dl_dr_msg92c_514010(int /*a1*/, int* /*ev*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        sub esp, 0x84
        push ebx
        mov ebx, dword ptr [eax]
        mov eax, dword ptr [eax + 0x4]
        sub eax, 0x2
        jnz L_5141bd
        push esi
        lea eax, dword ptr [esp + 0x48]
        push edi
        mov edi, dword ptr [esp + 0x94]
        lea ecx, dword ptr [esp + 0x50]
        push eax
        push ecx
        push 0x589a20
        push edi
        xor esi, esi
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_5140a6
        fld dword ptr [esp + 0x70]
        fchs
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x74]
        fchs
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x78]
        mov edx, dword ptr [esp + 0x80]
        mov eax, dword ptr [esp + 0x84]
        mov ecx, dword ptr [esp + 0x88]
        mov dword ptr [esp + 0xc], edx
        mov edx, dword ptr [esp + 0x8c]
        mov dword ptr [esp + 0x10], eax
        fchs
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x7c]
        fchs
        fstp dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x14], ecx
        mov dword ptr [esp + 0x18], edx
        jmp L_5140ab
    L_5140a6:
        mov esi, 0x1
    L_5140ab:
        lea eax, dword ptr [esp + 0x4c]
        lea ecx, dword ptr [esp + 0x50]
        push eax
        push ecx
        push 0x589a1c
        push edi
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_51411f
        fld dword ptr [esp + 0x70]
        fchs
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x74]
        fchs
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x78]
        mov edx, dword ptr [esp + 0x80]
        mov eax, dword ptr [esp + 0x84]
        mov ecx, dword ptr [esp + 0x88]
        mov dword ptr [esp + 0x2c], edx
        mov edx, dword ptr [esp + 0x8c]
        mov dword ptr [esp + 0x30], eax
        fchs
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esp + 0x7c]
        fchs
        fstp dword ptr [esp + 0x48]
        test esi, esi
        mov dword ptr [esp + 0x34], ecx
        mov dword ptr [esp + 0x38], edx
        jz L_51419c
    L_51411f:
        mov eax, dword ptr [ebx + 0x10]
        mov ecx, dword ptr [eax + 0x44]
        mov dword ptr [esp + 0xc], ecx
        mov edx, dword ptr [eax + 0x48]
        mov dword ptr [esp + 0x10], edx
        mov ecx, dword ptr [eax + 0x4c]
        mov dword ptr [esp + 0x14], ecx
        mov dword ptr [esp + 0x18], 0x3f800000
        mov dword ptr [esp + 0x1c], 0x0
        mov dword ptr [esp + 0x20], 0xbf800000
        mov dword ptr [esp + 0x24], 0x0
        mov dword ptr [esp + 0x28], 0x3f800000
        mov edx, dword ptr [eax + 0x44]
        mov dword ptr [esp + 0x2c], edx
        mov ecx, dword ptr [eax + 0x48]
        mov dword ptr [esp + 0x30], ecx
        mov edx, dword ptr [eax + 0x4c]
        mov dword ptr [esp + 0x34], edx
        mov dword ptr [esp + 0x38], 0x3f800000
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0xbf800000
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x3f800000
    L_51419c:
        mov eax, dword ptr [ebx + 0x94]
        lea ecx, dword ptr [esp + 0xc]
        push eax
        push ecx
        push 0x92c
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
    L_5141bd:
        pop ebx
        add esp, 0x84
        ret
    }
}
RE_HOOK(0x514010, event_cb_dl_dr_msg92c_514010, "8b 44 24 08 81 ec 84 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0x42 ("SSC1M4SS1"): 1 merkt self in 0x5bb150, Befehle ab "SetUnitMode" (7),
// 2 löscht 0x5bb150, 0xc14 je Befehl 1 bis 6 (Sprungtabelle 0x501588): Einheitenmodus 0x1c13, Nachrichten 0x93a bis
// 0x93d, Einheit zerstören. Danach immer message_on_2_release_notify_538140.
// Als naked asm 1:1 aus dem Listing (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix, call über Zeiger, Sprungtabelle als cmp/je-Kette).
// FUNCTION: STTA 0x5013d0
__declspec(naked) int __cdecl ssc1m4ss1_message_5013d0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                       void* /*a5*/) {
    __asm {
        sub esp, 0x28
        push ebx
        mov ebx, dword ptr [esp + 0x30]
        push ebp
        mov ebp, dword ptr [esp + 0x3c]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        mov esi, dword ptr [esp + 0x44]
        push edi
        mov ecx, dword ptr [eax + 0x8]
        mov edi, dword ptr [esp + 0x4c]
        mov eax, ebp
        dec eax
        jz L_501541
        dec eax
        jz L_501528
        sub eax, 0xc12
        jnz L_501564
        mov eax, dword ptr [edi + 0xc]
        dec eax
        cmp eax, 0x5
        ja L_501515
        cmp eax, 0
        je L_50141c
        cmp eax, 1
        je L_501472
        cmp eax, 2
        je L_50148e
        cmp eax, 3
        je L_5014a7
        cmp eax, 4
        je L_5014c0
        cmp eax, 5
        je L_5014d9
        int 3  // Sprungtabelle 0x501588 (6 Einträge), eax vorher geprüft
    L_50141c:
        mov edx, dword ptr [edi + 0x18]
        lea ecx, dword ptr [esp + 0x10]
        push ecx
        push 0x56477c
        push edx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_501460
        mov eax, dword ptr [esi + 0x90]
        test eax, eax
        jz L_501460
        mov eax, dword ptr [eax + 0xcc]
        test eax, eax
        jz L_501460
        lea ecx, dword ptr [esp + 0x10]
        push 0x0
        push ecx
        push 0x1c13
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_501460:
        push 0x587940
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_501515
    L_501472:
        push 0x0
        push 0x0
        push 0x93a
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_501515
    L_50148e:
        push 0x0
        push 0x0
        push 0x93b
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_501515
    L_5014a7:
        push 0x0
        push 0x0
        push 0x93c
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_501515
    L_5014c0:
        push 0x0
        push 0x0
        push 0x93d
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_501515
    L_5014d9:
        push 0x587928
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + 0x40]
        add esp, 0x4
        and edx, 0xfffffffb
        mov dword ptr [esi + 0x40], edx
        mov edx, dword ptr [esi + 0x90]
        push 0x0
        push edx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        mov dword ptr [esi + 0x90], 0x0
    L_501515:
        mov eax, dword ptr [edi + 0x18]
        push eax
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_501564
    L_501528:
        push 0x587914
        mov dword ptr ds:[0x5bb150], 0x0
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_501564
    L_501541:
        mov dword ptr ds:[0x5bb150], ebx
        mov dword ptr [ecx + 0x8], esi
        mov edx, dword ptr [edi]
        push 0x7
        push 0x587878
        push esi
        mov dword ptr [ecx + 0xc], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        add esp, 0xc
        call dword ptr [send_11b_49adc0]
    L_501564:
        mov ecx, dword ptr [esp + 0x40]
        sub esp, 0xc
        mov eax, esp
        push ecx
        push ebx
        mov dword ptr [eax], ebp
        mov dword ptr [eax + 0x4], esi
        mov dword ptr [eax + 0x8], edi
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
RE_HOOK(0x5013d0, ssc1m4ss1_message_5013d0, "83 ec 28 53 8b 5c 24 30");

// Nachrichtenfunktion des Tabelleneintrags 0x77 ("SSCargoShipM"): 1 initialisiert Daten (Befehle ab
// "StartBackThrusters", Triebwerkstextur, Zeitgeber), 0xc14 mit Befehl 10 schickt 0xc19 mit dem gelesenen Text, alles
// andere geht an cargoship_on_message_510080.
// Als naked asm 1:1 aus dem Listing (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix, call über Zeiger).
// FUNCTION: STTA 0x50fec0
__declspec(naked) int __cdecl sscargoshipm_message_50fec0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                          void* /*a5*/) {
    __asm {
        sub esp, 0x100
        mov ecx, dword ptr [esp + 0x10c]
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x114]
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, ecx
        dec eax
        jz L_50ff95
        sub eax, 0xc13
        jz L_50ff25
        mov eax, dword ptr [esp + 0x120]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], ecx
        mov ecx, dword ptr [esp + 0x130]
        mov dword ptr [edx + 0x4], eax
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x124]
        push edx
        push edi
        call dword ptr [cargoship_on_message_510080]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x100
        ret
    L_50ff25:
        mov ebp, dword ptr [esp + 0x124]
        cmp dword ptr [ebp + 0xc], 0xa
        jz L_50ff62
        mov edx, dword ptr [esp + 0x118]
        sub esp, 0xc
        mov eax, esp
        push edx
        push edi
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x134]
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [eax + 0x8], ebp
        call dword ptr [cargoship_on_message_510080]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x100
        ret
    L_50ff62:
        mov ecx, dword ptr [ebp + 0x18]
        lea eax, dword ptr [esp + 0x10]
        push eax
        push 0x56477c
        push ecx
        call dword ptr [crt_sscanf_54d6d9]
        mov ebx, dword ptr [esp + 0x12c]
        lea edx, dword ptr [esp + 0x1c]
        push ebx
        push edx
        push 0xc19
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x1c
        jmp L_51004b
    L_50ff95:
        mov ebx, dword ptr [esp + 0x120]
        mov ebp, dword ptr [esp + 0x124]
        mov dword ptr [esi + 0xc], ebx
        push 0xe
        mov eax, dword ptr [ebp]
        push 0x589f60
        push ebx
        mov dword ptr [esi + 0x10], eax
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        xor ecx, ecx
        xor eax, eax
        mov dword ptr [esi + 0x30], ecx
        lea edi, dword ptr [esi + 0x70]
        mov dword ptr [esi + 0x34], ecx
        mov ecx, 0x8
        mov dword ptr [esi + 0x50], eax
        mov dword ptr [esi + 0x54], eax
        mov dword ptr [esi + 0x5c], 0x3f800000
        add esp, 0xc
        rep stosd
        call dword ptr [display_get]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esi + 0x2c]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x561218
        call dword ptr [display_get]
        push eax
        call dword ptr [edi + 0x7c]
        mov edi, 0x1
        push 0x13
        mov dword ptr [esi + 0x60], 0xffffffff
        mov dword ptr [esi + 0x64], edi
        mov dword ptr [esi + 0x9c], edi
        call dword ptr [table_5bb148_int]
        add esp, 0x14
        test eax, eax
        jz L_510027
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [esi + 0x58], ecx
        jmp L_51002e
    L_510027:
        mov dword ptr [esi + 0x58], 0x0
    L_51002e:
        mov edx, dword ptr [esp + 0x114]
        push edi
        push 0x0
        push edi
        push edx
        call dword ptr [timer_add_537610]
        mov edi, dword ptr [esp + 0x124]
        add esp, 0x10
        mov dword ptr [esi], eax
    L_51004b:
        mov ecx, dword ptr [esp + 0x11c]
        mov edx, dword ptr [esp + 0x118]
        sub esp, 0xc
        mov eax, esp
        push edx
        push edi
        mov dword ptr [eax], ecx
        mov dword ptr [eax + 0x4], ebx
        mov dword ptr [eax + 0x8], ebp
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x100
        ret
    }
}
RE_HOOK(0x50fec0, sscargoshipm_message_50fec0, "81 ec 00 01 00 00");

// Zustandsrückruf wie 0x450bc0 (Ereignis 0..13, Sprungtabelle 0x44cd84) mit state_7_random_advance_433d70;
// 12: Zufallswert nach o+0xb4 und je nach Zustand 0x10/0x11 Richtung aus *(o+0x2c)+0xc4 (+0x6c..0x74) nach o+0xa8.
// Als naked asm 1:1 aus dem Listing (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix, call über Zeiger, Sprungtabelle als cmp/je-Kette).
// FUNCTION: STTA 0x44cbc0
__declspec(naked) int __cdecl state_event_cb_44cbc0(int /*a1*/, int* /*ev*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        push esi
        push edi
        mov esi, dword ptr [eax]
        mov eax, dword ptr [eax + 0x4]
        cmp eax, 0xd
        mov edi, dword ptr [esi + 0x60]
        ja L_44cc34
        cmp eax, 0
        je L_44cbda
        cmp eax, 1
        je L_44cc34
        cmp eax, 2
        je L_44cc12
        cmp eax, 3
        je L_44cc7c
        cmp eax, 4
        je L_44cc7c
        cmp eax, 5
        je L_44cc5d
        cmp eax, 6
        je L_44cc34
        cmp eax, 7
        je L_44cbec
        cmp eax, 8
        je L_44cc41
        cmp eax, 9
        je L_44cc90
        cmp eax, 10
        je L_44cc34
        cmp eax, 11
        je L_44ccac
        cmp eax, 12
        je L_44ccca
        cmp eax, 13
        je L_44cd77
        int 3  // Sprungtabelle 0x44cd84 (14 Einträge), eax vorher geprüft
    L_44cbda:
        push esi
        call dword ptr [state_7_random_advance_433d70]
        mov eax, dword ptr [esi + 0x64]
        add esp, 0x4
        mov dword ptr [esi + 0x60], eax
        pop edi
        pop esi
        ret
    L_44cbec:
        mov ecx, dword ptr [esi + 0x64]
        push esi
        mov dword ptr [esi + 0x17c], 0xa
        mov dword ptr [esi + 0x60], ecx
        call dword ptr [state_toggle_f8_433d10]
        add esp, 0x4
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44cc12:
        push esi
        call dword ptr [state_7_random_advance_433d70]
        mov eax, dword ptr [esi + 0x58]
        mov edx, dword ptr [esi + 0x64]
        add esp, 0x4
        and ah, 0xdf
        mov dword ptr [esi + 0x58], eax
        mov dword ptr [esi + 0x17c], 0xa
        mov dword ptr [esi + 0x60], edx
    L_44cc34:
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
    L_44cc3e:
        pop edi
        pop esi
        ret
    L_44cc41:
        push esi
        call dword ptr [state_toggle_f8_433d10]
        mov eax, dword ptr [esi + 0x64]
        add esp, 0x4
        mov dword ptr [esi + 0x60], eax
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44cc5d:
        mov eax, dword ptr [esi + 0x58]
        mov ecx, dword ptr [esi + 0x64]
        test al, 0x2
        mov dword ptr [esi + 0x60], ecx
        jnz L_44cc34
        and al, 0xfe
        push edi
        push esi
        mov dword ptr [esi + 0x58], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44cc7c:
        push edi
        push esi
        mov dword ptr [esi + 0x60], 0xc
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44cc90:
        push esi
        call dword ptr [state_7_random_advance_433d70]
        mov edx, dword ptr [esi + 0x64]
        add esp, 0x4
        mov dword ptr [esi + 0x60], edx
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44ccac:
        mov eax, dword ptr [esi + 0x2c]
        push 0x0
        push 0x0
        push 0x21b
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        ret
    L_44ccca:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x6
        idiv ecx
        mov eax, dword ptr [esi + 0x60]
        sub edx, 0x3
        cmp eax, 0x11
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c5bc]
        fadd dword ptr ds:[0x55c30c]
        fmul dword ptr ds:[0x55c3ec]
        fstp dword ptr [esi + 0xb4]
        jnz L_44cd35
        mov eax, dword ptr [esi + 0x2c]
        pop edi
        mov edx, dword ptr [eax + 0xc4]
        mov ecx, dword ptr [edx + 0x6c]
        mov dword ptr [esi + 0xa8], ecx
        mov edx, dword ptr [eax + 0xc4]
        mov ecx, dword ptr [edx + 0x70]
        mov dword ptr [esi + 0xac], ecx
        mov edx, dword ptr [eax + 0xc4]
        mov eax, dword ptr [edx + 0x74]
        mov dword ptr [esi + 0xb0], eax
        pop esi
        ret
    L_44cd35:
        cmp eax, 0x10
        jnz L_44cc3e
        mov eax, dword ptr [esi + 0x2c]
        pop edi
        mov ecx, dword ptr [eax + 0xc4]
        fld dword ptr [ecx + 0x6c]
        fchs
        fstp dword ptr [esi + 0xa8]
        mov edx, dword ptr [eax + 0xc4]
        fld dword ptr [edx + 0x70]
        fchs
        fstp dword ptr [esi + 0xac]
        mov eax, dword ptr [eax + 0xc4]
        fld dword ptr [eax + 0x74]
        fchs
        fstp dword ptr [esi + 0xb0]
        pop esi
        ret
    L_44cd77:
        mov dword ptr [esi + 0xb4], 0x0
        pop edi
        pop esi
        ret
    }
}
RE_HOOK(0x44cbc0, state_event_cb_44cbc0, "8b 44 24 08 56 57");

// Nachrichtenfunktion des Tabelleneintrags 0xa7 (text_49.cpp): 1 Init, 0x213 timers_age_45b500, 0x23b prüft alle
// Objekte der Liste *(*d+0xf8)+0xf0 auf Sichtbarkeit und meldet neue über fn_4a5280, feste Antworten auf 0x216, 0x23f,
// 0x241, 0x245, 0x24f, sonst message_on_2_release_notify_538140.
// Als naked asm 1:1 aus dem Listing (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix, call über Zeiger).
// FUNCTION: STTA 0x45b580
__declspec(naked) int __cdecl entry_a7_message_45b580(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                      void* /*a5*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0xc
        mov ecx, dword ptr [eax + 0x2c]
        push ebx
        mov ebx, dword ptr [esp + 0x1c]
        push ebp
        push esi
        mov esi, dword ptr [ecx + 0x8]
        cmp ebx, 0x23f
        push edi
        ja L_45b6eb
        jz L_45b6de
        cmp ebx, 0x216
        ja L_45b5e5
        jz L_45b73a
        mov eax, ebx
        dec eax
        jz L_45b5d3
        sub eax, 0x212
        jnz L_45b6fe
        push esi
        call dword ptr [timers_age_45b500]
        add esp, 0x4
        jmp L_45b6fe
    L_45b5d3:
        mov edx, dword ptr [esp + 0x2c]
        mov dword ptr [esi + 0x7c], 0x0
        mov dword ptr [esi], edx
        jmp L_45b6fe
    L_45b5e5:
        cmp ebx, 0x23b
        jnz L_45b6fe
        mov eax, dword ptr [esi]
        xor ebp, ebp
        mov eax, dword ptr [eax + 0xf8]
        mov ecx, dword ptr [eax + 0xf4]
        test ecx, ecx
        jbe L_45b6fe
    L_45b609:
        mov ecx, dword ptr [eax + 0xf0]
        mov edi, dword ptr [ecx + ebp*4]
        cmp edi, eax
        jz L_45b6c7
        test byte ptr [edi + 0x18], 0xc8
        jnz L_45b6c7
        lea ebx, dword ptr [edi + 0x20]
        push ebx
        push esi
        call dword ptr [point_visible_45b250]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_45b6c3
        push edi
        push esi
        call dword ptr [id_list_add_45b4a0]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_45b6c3
        mov eax, dword ptr [esi]
        mov edx, dword ptr [eax + 0xf8]
        mov ecx, dword ptr [edx + 0xc4]
        fld dword ptr [ecx + 0x60]
        fadd dword ptr [ecx + 0x54]
        fstp dword ptr [esp + 0x10]
        mov ecx, dword ptr [eax + 0xf8]
        mov ecx, dword ptr [ecx + 0xc4]
        fld dword ptr [ecx + 0x64]
        fadd dword ptr [ecx + 0x58]
        fstp dword ptr [esp + 0x14]
        mov edx, dword ptr [eax + 0xf8]
        mov eax, dword ptr [edx + 0xc4]
        fld dword ptr [eax + 0x68]
        fadd dword ptr [eax + 0x5c]
        lea eax, dword ptr [esp + 0x10]
        push eax
        fstp dword ptr [esp + 0x1c]
        call dword ptr [vec3_normalize_53ca50]
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x1c], 0x3f000000
        fstp st
        push ecx
        call dword ptr [vec3_normalize_53ca50]
        mov eax, dword ptr [esi]
        lea edx, dword ptr [esp + 0x18]
        push 0x0
        push edx
        push ebx
        push 0x0
        push edi
        push eax
        fstp st
        call dword ptr [fn_4a5280]
        add esp, 0x20
    L_45b6c3:
        mov ebx, dword ptr [esp + 0x28]
    L_45b6c7:
        mov ecx, dword ptr [esi]
        inc ebp
        mov eax, dword ptr [ecx + 0xf8]
        cmp ebp, dword ptr [eax + 0xf4]
        jc L_45b609
        jmp L_45b6fe
    L_45b6de:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_45b6eb:
        mov eax, ebx
        sub eax, 0x241
        jz L_45b73a
        sub eax, 0x4
        jz L_45b72d
        sub eax, 0xa
        jz L_45b73a
    L_45b6fe:
        mov eax, dword ptr [esp + 0x2c]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x3c]
        mov edx, esp
        mov dword ptr [edx], ebx
        mov dword ptr [edx + 0x4], eax
        mov eax, dword ptr [esp + 0x2c]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x30]
        push edx
        push eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_45b72d:
        mov eax, 0xd6
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_45b73a:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0xc
        ret
    }
}
RE_HOOK(0x45b580, entry_a7_message_45b580, "8b 44 24 04 83 ec 0c");

// Nachrichtenfunktion des Tabelleneintrags 0x6c ("SSC3M3SS6"): 1 Init mit Befehl "EggFallSound" und Punkt
// "EggFallPoint", 2 Sound und Zeitgeber beenden, 8 Soundposition nachführen, 0xc14 Sound 0x167 an der Auslöserposition
// spielen, 0xc13 Selbstabmeldung. Danach immer message_on_2_release_notify_538140.
// Als naked asm 1:1 aus dem Listing (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix, call über Zeiger).
// FUNCTION: STTA 0x50b1a0
__declspec(naked) int __cdecl ssc3m3ss6_message_50b1a0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                       void* /*a5*/) {
    __asm {
        push ecx
        push ebx
        mov ebx, dword ptr [esp + 0x18]
        push ebp
        mov ebp, dword ptr [esp + 0x10]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov edi, dword ptr [esp + 0x20]
        cmp edi, 0x8
        mov esi, dword ptr [eax + 0x8]
        ja L_50b2d0
        cmp edi, 0x8
        jz L_50b2b2
        mov eax, edi
        dec eax
        jz L_50b211
        dec eax
        jnz L_50b33f
        push 0x589774
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x18]
        add esp, 0x4
        cmp eax, -0x1
        jz L_50b1f3
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
    L_50b1f3:
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_50b33f
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi], 0x0
        jmp L_50b33f
    L_50b211:
        push 0x589760
        call dword ptr [bt_log]
        mov ecx, 0x9
        xor eax, eax
        mov edi, esi
        push 0x2
        rep stosd
        mov ecx, dword ptr [esp + 0x30]
        xor edi, edi
        mov dword ptr [esi + 0x1c], edi
        mov dword ptr [esi + 0x20], edi
        mov dword ptr [esi + 0xc], ebx
        mov edx, dword ptr [ecx]
        push 0x5896b8
        push ebx
        mov dword ptr [esi + 0x10], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov edx, dword ptr [ebp + 0x14]
        lea eax, dword ptr [esp + 0x20]
        lea ecx, dword ptr [esp + 0x28]
        push eax
        push ecx
        push edx
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov eax, dword ptr [esp + 0x34]
        mov ecx, dword ptr [esp + 0x2c]
        add esp, 0x1c
        cmp eax, edi
        mov dword ptr [esi + 0x20], eax
        mov dword ptr [esi + 0x14], ecx
        jz L_50b299
        mov edx, dword ptr [esi + 0xc]
        push 0x589750
        push edx
        call dword ptr [table_entry_by_name_51bb70]
        add esp, 0x8
        cmp eax, edi
        jz L_50b299
        mov ecx, dword ptr [eax + 0x40]
        and ecx, 0xfffffffa
        or ecx, 0x2
        mov dword ptr [eax + 0x40], ecx
        mov edx, dword ptr [esi + 0x20]
        mov dword ptr [eax + 0x8c], edx
    L_50b299:
        push 0x1
        push edi
        push 0x1
        push ebp
        call dword ptr [timer_add_537610]
        mov edi, dword ptr [esp + 0x30]
        add esp, 0x10
        mov dword ptr [esi], eax
        jmp L_50b33f
    L_50b2b2:
        mov eax, dword ptr [esi + 0x18]
        cmp eax, -0x1
        jz L_50b33f
        mov ecx, dword ptr [esi + 0x20]
        add ecx, 0x18
        push ecx
        push eax
        call dword ptr [sound_set_entry_vec3_4f55d0]
        add esp, 0x8
        jmp L_50b33f
    L_50b2d0:
        mov eax, edi
        sub eax, 0xc13
        jz L_50b330
        dec eax
        jnz L_50b33f
        mov edx, dword ptr [esp + 0x28]
        mov eax, dword ptr [edx + 0xc]
        test eax, eax
        jnz L_50b33f
        fld dword ptr [ebx + 0x4c]
        sub esp, 0x8
        lea edi, dword ptr [ebx + 0x44]
        fstp qword ptr [esp]
        fld dword ptr [ebx + 0x48]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [edi]
        sub esp, 0x8
        fstp qword ptr [esp]
        push 0x589718
        call dword ptr [bt_log]
        push edi
        push 0x167
        call dword ptr [sound_play_plain_volume_4f4c10]
        push eax
        push 0x5896f4
        mov dword ptr [esi + 0x18], eax
        call dword ptr [bt_log]
        mov edi, dword ptr [esp + 0x4c]
        add esp, 0x2c
        jmp L_50b33f
    L_50b330:
        push 0x0
        push 0x0
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_50b33f:
        mov edx, dword ptr [esp + 0x1c]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x34]
        mov eax, esp
        push edx
        push ebp
        mov dword ptr [eax], edi
        mov dword ptr [eax + 0x4], ebx
        mov dword ptr [eax + 0x8], ecx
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
RE_HOOK(0x50b1a0, ssc3m3ss6_message_50b1a0, "51 53 8b 5c 24 18");

// Nachrichtenfunktion des Tabelleneintrags 0xa9 (text_49.cpp, auf generic_flame_* aufgebaut): 1 Init der Werte, 0x213
// zufällige Soundkennung 0x27a..0x27c, 0x23c generic_flame_emit_48f550, 0x23f Reichweitentest, sonst
// generic_flame_on_message_48f8b0.
// Als naked asm 1:1 aus dem Listing (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix, call über Zeiger).
// FUNCTION: STTA 0x45c2c0
__declspec(naked) int __cdecl entry_a9_message_45c2c0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                      void* /*a5*/) {
    __asm {
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0xc]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        test eax, eax
        jnz L_45c2fb
        mov ecx, dword ptr [esp + 0x1c]
        mov edx, dword ptr [esp + 0x20]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x30]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0x24]
        push edx
        push ebp
        mov dword ptr [eax + 0x8], ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    L_45c2fb:
        mov edi, dword ptr [esp + 0x1c]
        mov esi, dword ptr [eax + 0x8]
        mov ebx, dword ptr [esp + 0x20]
        cmp edi, 0x23c
        ja L_45c3f2
        cmp edi, 0x23c
        jz L_45c3cd
        mov eax, edi
        dec eax
        jz L_45c384
        sub eax, 0x212
        jz L_45c33a
        sub eax, 0x3
        jnz L_45c404
    L_45c333:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    L_45c33a:
        cmp dword ptr [esi + 0x50], 0x1
        jl L_45c404
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        idiv ecx
        sub edx, 0x0
        jz L_45c378
        dec edx
        jz L_45c36c
        dec edx
        jnz L_45c404
        mov dword ptr [esi + 0x54], 0x27c
        jmp L_45c404
    L_45c36c:
        mov dword ptr [esi + 0x54], 0x27b
        jmp L_45c404
    L_45c378:
        mov dword ptr [esi + 0x54], 0x27a
        jmp L_45c404
    L_45c384:
        push 0x11
        mov dword ptr [esi], ebx
        mov dword ptr [esi + 0x54], 0x256
        mov dword ptr [esi + 0x58], 0x257
        mov dword ptr [esi + 0x5c], 0x258
        mov dword ptr [esi + 0x60], 0x3f800000
        mov dword ptr [esi + 0x64], 0x6
        mov dword ptr [esi + 0x68], 0x40400000
        mov dword ptr [esi + 0x6c], 0x3f333333
        mov dword ptr [esi + 0x70], 0x3f99999a
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        mov dword ptr [esi + 0x40], eax
        jmp L_45c404
    L_45c3cd:
        mov edx, dword ptr [esp + 0x24]
        mov eax, dword ptr [esp + 0x20]
        push 0x0
        push edx
        push eax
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
        pop ebp
        pop ebx
        ret
    L_45c3f2:
        mov eax, edi
        sub eax, 0x23f
        jz L_45c428
        sub eax, 0x2
        jz L_45c333
    L_45c404:
        mov eax, dword ptr [esp + 0x18]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x30]
        mov ecx, esp
        push eax
        push ebp
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], ebx
        mov dword ptr [ecx + 0x8], edx
        call dword ptr [generic_flame_on_message_48f8b0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    L_45c428:
        mov esi, dword ptr [esi]
        mov ecx, dword ptr [esp + 0x20]
        mov eax, dword ptr [esi + 0xf8]
        fld dword ptr [ecx + 0x20]
        fsub dword ptr [eax + 0x20]
        fld dword ptr [ecx + 0x24]
        fsub dword ptr [eax + 0x24]
        fld dword ptr [ecx + 0x28]
        add eax, 0x20
        fsub dword ptr [eax + 0x8]
        fld dword ptr [esi + 0x88]
        fmul dword ptr ds:[0x55c3f4]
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
        mov eax, 0x4
        jnz L_45c484
        mov eax, 0x1
    L_45c484:
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
}
RE_HOOK(0x45c2c0, entry_a9_message_45c2c0, "53 55 8b 6c 24 0c");

// Nachrichtenfunktion des Tabelleneintrags 0x3e ("SSDropShipExplode"): 1 lädt die Explosion (dropship_exp_c1m2s2),
// 0xc14 erzeugt das Objekt an der Auslöserposition und startet die Animation, 2 gibt es frei, 0xc13 Selbstabmeldung.
// Danach immer message_on_2_release_notify_538140.
// Als naked asm 1:1 aus dem Listing (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix, call über Zeiger).
// FUNCTION: STTA 0x514260
__declspec(naked) int __cdecl ssdropshipexplode_message_514260(void* /*self*/, int /*a2*/, uint32_t /*msg*/,
                                                               void* /*a4*/, void* /*a5*/) {
    __asm {
        sub esp, 0x20
        push ebx
        mov ebx, dword ptr [esp + 0x30]
        push ebp
        mov ebp, dword ptr [esp + 0x2c]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov edi, dword ptr [esp + 0x40]
        cmp ebx, 0xc13
        mov esi, dword ptr [eax + 0x8]
        ja L_514332
        cmp ebx, 0xc13
        jz L_51431e
        mov eax, ebx
        dec eax
        jz L_5142d0
        dec eax
        jnz L_514405
        mov eax, dword ptr [esi + 0x14]
        test eax, eax
        jz L_5142b6
        push eax
        call dword ptr [node_recycle_by_key_511d90]
        mov ecx, dword ptr [esi + 0x14]
        push ecx
        call dword ptr [spw_object_free_53f970]
        add esp, 0x8
    L_5142b6:
        xor eax, eax
        push 0x58a404
        mov dword ptr [esi + 0x14], eax
        mov dword ptr [esi + 0x18], eax
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_514405
    L_5142d0:
        mov edx, dword ptr [esp + 0x44]
        mov dword ptr [esi + 0xc], edi
        push 0x1
        push 0x58a398
        mov eax, dword ptr [edx]
        push edi
        mov dword ptr [esi + 0x10], eax
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        add esp, 0xc
        mov dword ptr [esi + 0x14], 0x0
        add esi, 0x1c
        push 0x3f800000
        push esi
        call dword ptr [display_get]
        push eax
        push 0x58a3e0
        call dword ptr [file_load_dispatch_wrapper_545d20]
        push 0x58a3c4
        call dword ptr [bt_log]
        add esp, 0x14
        jmp L_514405
    L_51431e:
        push 0x0
        push 0x0
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_514405
    L_514332:
        cmp ebx, 0xc14
        jnz L_514405
        mov ecx, dword ptr [esp + 0x44]
        mov eax, dword ptr [ecx + 0xc]
        test eax, eax
        jnz L_5143f0
        mov edx, dword ptr [edi + 0x44]
        mov eax, dword ptr [edi + 0x48]
        mov ecx, dword ptr [edi + 0x4c]
        mov dword ptr [esp + 0x10], edx
        lea edx, dword ptr [esp + 0x10]
        push 0x0
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr [esi + 0x1c]
        push edx
        push 0x0
        push 0x0
        push eax
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x3c], 0x3f800000
        mov dword ptr [esp + 0x40], 0x3f800000
        mov dword ptr [esp + 0x2c], ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        add esp, 0x18
        mov dword ptr [esi + 0x14], eax
        test eax, eax
        jz L_5143b5
        or dword ptr [eax + 0xc], 0x8000000
    L_5143b5:
        mov ecx, dword ptr [esi + 0x14]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push 0x0
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esi + 0x14]
        push 0x58a3b4
        push edx
        call dword ptr [set_name_field_148_542720]
        mov ecx, dword ptr [esi + 0x14]
        lea eax, dword ptr [esi + 0x18]
        push 0x0
        push eax
        push ecx
        call dword ptr [entry_find_or_create_511c10]
        add esp, 0x30
    L_5143f0:
        mov edx, dword ptr [esp + 0x44]
        mov eax, dword ptr [edx + 0x18]
        push eax
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_514405:
        mov eax, dword ptr [esp + 0x38]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x50]
        mov ecx, esp
        push eax
        push ebp
        mov dword ptr [ecx], ebx
        mov dword ptr [ecx + 0x4], edi
        mov dword ptr [ecx + 0x8], edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x20
        ret
    }
}
RE_HOOK(0x514260, ssdropshipexplode_message_514260, "83 ec 20 53 8b 5c 24 30");

// Wie 0x514260 für den Tabelleneintrag 0x73 ("SSRetrievalBoatExplode", RetboatExpC1m2s5.pow, Modus 2 bei 0x511c10).
// Als naked asm 1:1 aus dem Listing (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix, call über Zeiger).
// FUNCTION: STTA 0x51a7e0
__declspec(naked) int __cdecl ssretrievalboatexplode_message_51a7e0(void* /*self*/, int /*a2*/, uint32_t /*msg*/,
                                                                    void* /*a4*/, void* /*a5*/) {
    __asm {
        sub esp, 0x20
        push ebx
        mov ebx, dword ptr [esp + 0x30]
        push ebp
        mov ebp, dword ptr [esp + 0x2c]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov edi, dword ptr [esp + 0x40]
        cmp ebx, 0xc13
        mov esi, dword ptr [eax + 0x8]
        ja L_51a8b2
        cmp ebx, 0xc13
        jz L_51a89e
        mov eax, ebx
        dec eax
        jz L_51a850
        dec eax
        jnz L_51a985
        mov eax, dword ptr [esi + 0x14]
        test eax, eax
        jz L_51a836
        push eax
        call dword ptr [node_recycle_by_key_511d90]
        mov ecx, dword ptr [esi + 0x14]
        push ecx
        call dword ptr [spw_object_free_53f970]
        add esp, 0x8
    L_51a836:
        xor eax, eax
        push 0x58a964
        mov dword ptr [esi + 0x14], eax
        mov dword ptr [esi + 0x18], eax
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_51a985
    L_51a850:
        mov edx, dword ptr [esp + 0x44]
        mov dword ptr [esi + 0xc], edi
        push 0x1
        push 0x58a8e8
        mov eax, dword ptr [edx]
        push edi
        mov dword ptr [esi + 0x10], eax
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        add esp, 0xc
        mov dword ptr [esi + 0x14], 0x0
        add esi, 0x1c
        push 0x3f800000
        push esi
        call dword ptr [display_get]
        push eax
        push 0x58a940
        call dword ptr [file_load_dispatch_wrapper_545d20]
        push 0x58a920
        call dword ptr [bt_log]
        add esp, 0x14
        jmp L_51a985
    L_51a89e:
        push 0x0
        push 0x0
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_51a985
    L_51a8b2:
        cmp ebx, 0xc14
        jnz L_51a985
        mov ecx, dword ptr [esp + 0x44]
        mov eax, dword ptr [ecx + 0xc]
        test eax, eax
        jnz L_51a970
        mov edx, dword ptr [edi + 0x44]
        mov eax, dword ptr [edi + 0x48]
        mov ecx, dword ptr [edi + 0x4c]
        mov dword ptr [esp + 0x10], edx
        lea edx, dword ptr [esp + 0x10]
        push 0x0
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr [esi + 0x1c]
        push edx
        push 0x0
        push 0x0
        push eax
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x3c], 0x3f800000
        mov dword ptr [esp + 0x40], 0x3f800000
        mov dword ptr [esp + 0x2c], ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        add esp, 0x18
        mov dword ptr [esi + 0x14], eax
        test eax, eax
        jz L_51a935
        or dword ptr [eax + 0xc], 0x8000000
    L_51a935:
        mov ecx, dword ptr [esi + 0x14]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push 0x0
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esi + 0x14]
        push 0x58a908
        push edx
        call dword ptr [set_name_field_148_542720]
        mov ecx, dword ptr [esi + 0x14]
        lea eax, dword ptr [esi + 0x18]
        push 0x2
        push eax
        push ecx
        call dword ptr [entry_find_or_create_511c10]
        add esp, 0x30
    L_51a970:
        mov edx, dword ptr [esp + 0x44]
        mov eax, dword ptr [edx + 0x18]
        push eax
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_51a985:
        mov eax, dword ptr [esp + 0x38]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x50]
        mov ecx, esp
        push eax
        push ebp
        mov dword ptr [ecx], ebx
        mov dword ptr [ecx + 0x4], edi
        mov dword ptr [ecx + 0x8], edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x20
        ret
    }
}
RE_HOOK(0x51a7e0, ssretrievalboatexplode_message_51a7e0, "83 ec 20 53 8b 5c 24 30");

// Nachrichtenfunktion des Tabelleneintrags 0x54 ("SSC2M5_Bridge"): 1 lädt Bridge.pow, Spur "collapse" mit Rückruf
// 0x508200, sucht "fort_wall_broken"; 0xc19 startet die Animation, 0xc1a setzt/löscht Bit 0x40, 0xc1b gibt *d+0x18
// zurück, 2 gibt frei. Sonst message_on_2_release_notify_538140 (Rückgabe 0 ohne Daten).
// Als naked asm 1:1 aus dem Listing (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix, call über Zeiger).
// FUNCTION: STTA 0x5082d0
__declspec(naked) int __cdecl ssc2m5_bridge_message_5082d0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                           void* /*a5*/) {
    __asm {
        sub esp, 0xc
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x18]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        test eax, eax
        jnz L_5082ea
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_5082ea:
        mov edi, dword ptr [esp + 0x28]
        mov esi, dword ptr [eax + 0x8]
        mov ebx, dword ptr [esp + 0x2c]
        cmp edi, 0xc19
        ja L_508450
        cmp edi, 0xc19
        jz L_508421
        mov eax, edi
        dec eax
        jz L_50833a
        dec eax
        jnz L_50847c
        mov esi, dword ptr [esi]
        test esi, esi
        jz L_508328
        push esi
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
    L_508328:
        push 0x588e5c
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_50847c
    L_50833a:
        push 0x10
        push 0x0
        push esi
        call dword ptr [fill_bytes_backward_5455a0]
        add esp, 0xc
        lea eax, dword ptr [esp + 0x20]
        push 0x3f800000
        push eax
        call dword ptr [display_get]
        push eax
        push 0x588e44
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, dword ptr [esp + 0x30]
        add esp, 0x10
        push 0x0
        push ebx
        push 0x0
        push 0x0
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov dword ptr [esi], eax
        mov edx, dword ptr ds:[0x588e1c]
        push edx
        push eax
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [esi + 0x4], eax
        mov ecx, dword ptr [esi + 0x4]
        mov edx, dword ptr [esi]
        lea eax, dword ptr [esp + 0x30]
        push eax
        push 0x508200
        push ecx
        push 0x0
        push edx
        mov dword ptr [esp + 0x44], esi
        mov dword ptr [esp + 0x48], 0x0
        call dword ptr [event_insert_type_field_5421a0]
        mov eax, dword ptr [esi + 0x4]
        mov ecx, dword ptr [esi]
        push 0x0
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esi + 0x4]
        mov eax, dword ptr [esi]
        add esp, 0x50
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi]
        mov dword ptr [esi + 0x8], ebp
        add ecx, 0x18
        add esp, 0xc
        add esi, 0xc
        mov edx, dword ptr [ecx]
        push esi
        mov dword ptr [esp + 0x14], edx
        lea edx, dword ptr [esp + 0x14]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x1c], eax
        push 0x588e30
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x24], ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_54aa40]
        mov eax, dword ptr [esi]
        add esp, 0x10
        mov eax, dword ptr [eax + 0x8]
        or dword ptr [eax + 0x20], 0x4
        jmp L_50847c
    L_508421:
        mov ecx, dword ptr [esi + 0x4]
        mov edx, dword ptr [esi]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x4]
        mov ecx, dword ptr [esi]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        add esp, 0x28
        jmp L_50847c
    L_508450:
        mov eax, edi
        sub eax, 0xc1a
        jz L_508469
        dec eax
        jnz L_50847c
        mov eax, dword ptr [esi]
        add eax, 0x18
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_508469:
        mov esi, dword ptr [esi]
        cmp ebx, 0x1
        mov eax, dword ptr [esi + 0xc]
        jnz L_508477
        and al, 0xbf
        jmp L_508479
    L_508477:
        or al, 0x40
    L_508479:
        mov dword ptr [esi + 0xc], eax
    L_50847c:
        mov ecx, dword ptr [esp + 0x24]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x3c]
        mov edx, esp
        push ecx
        push ebp
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], ebx
        mov dword ptr [edx + 0x8], eax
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
RE_HOOK(0x5082d0, ssc2m5_bridge_message_5082d0, "83 ec 0c 53 55 8b 6c 24 18");

// Nachrichtenfunktion des Tabelleneintrags 0x5b ("SSC2M5SS_RETOUT"): 1 merkt self in 0x5bb160 und setzt den
// "CondmenedTrooper" an die Auslöserposition, 0xc14 Einheitenmodus 0x1c13, 0xc13 löst ihn und meldet ab, 2 löscht
// 0x5bb160. Danach immer message_on_2_release_notify_538140.
// Als naked asm 1:1 aus dem Listing (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix, call über Zeiger).
// FUNCTION: STTA 0x506320
__declspec(naked) int __cdecl ssc2m5ss_retout_message_506320(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                             void* /*a5*/) {
    __asm {
        sub esp, 0x2c
        push ebx
        mov ebx, dword ptr [esp + 0x34]
        push ebp
        mov ebp, dword ptr [esp + 0x44]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x48]
        mov esi, dword ptr [eax + 0x8]
        cmp edi, 0xc13
        ja L_50645c
        cmp edi, 0xc13
        jz L_50642a
        mov eax, edi
        dec eax
        jz L_506379
        dec eax
        jnz L_5064d1
        push 0x588998
        mov dword ptr ds:[0x5bb160], 0x0
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_5064d1
    L_506379:
        mov ecx, dword ptr [esp + 0x50]
        mov dword ptr ds:[0x5bb160], ebx
        mov dword ptr [esi + 0x8], ebp
        push 0x1
        mov edx, dword ptr [ecx]
        push 0x588908
        push ebp
        mov dword ptr [esi + 0xc], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov edx, dword ptr [ebx + 0x14]
        lea eax, dword ptr [esp + 0x1c]
        lea ecx, dword ptr [esp + 0x4c]
        push eax
        push ecx
        push edx
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov eax, dword ptr [esi + 0x8]
        push 0x588984
        push eax
        call dword ptr [table_entry_by_name_51bb70]
        mov ecx, dword ptr [esp + 0x60]
        mov edi, eax
        push ecx
        call dword ptr [send_11a_49ad60]
        mov edx, dword ptr [esi + 0xc]
        mov dword ptr [esi + 0x14], eax
        mov eax, dword ptr [eax + 0xc8]
        add edx, 0x44
        push 0x0
        push edx
        push 0x13
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [edi + 0x40]
        add esp, 0x2c
        and ecx, 0xfffffffc
        sub esp, 0x8
        or ecx, 0x4
        sub esp, 0x8
        mov dword ptr [edi + 0x40], ecx
        mov edx, dword ptr [esi + 0x14]
        mov dword ptr [edi + 0x90], edx
        mov esi, dword ptr [esi + 0x14]
        fld dword ptr [esi + 0x28]
        fstp qword ptr [esp + 0x10]
        fld dword ptr [esi + 0x24]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [esi + 0x20]
        fstp qword ptr [esp]
        push 0x588950
        call dword ptr [bt_log]
        mov edi, dword ptr [esp + 0x64]
        add esp, 0x1c
        jmp L_5064d1
    L_50642a:
        mov eax, dword ptr [esi + 0x8]
        push 0x588984
        push eax
        call dword ptr [table_entry_by_name_51bb70]
        mov ecx, dword ptr [eax + 0x40]
        push 0x0
        push 0x0
        and ecx, 0xfffffffb
        push 0x2
        push ebx
        mov dword ptr [eax + 0x40], ecx
        mov dword ptr [eax + 0x90], 0x0
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x18
        jmp L_5064d1
    L_50645c:
        cmp edi, 0xc14
        jnz L_5064d1
        mov esi, dword ptr [esp + 0x50]
        mov eax, dword ptr [esi + 0xc]
        test eax, eax
        jnz L_5064c0
        mov edx, dword ptr [esi + 0x18]
        lea ecx, dword ptr [esp + 0x14]
        push ecx
        push 0x56477c
        push edx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_5064b3
        mov eax, dword ptr [ebp + 0x90]
        test eax, eax
        jz L_5064b3
        mov eax, dword ptr [eax + 0xcc]
        test eax, eax
        jz L_5064b3
        lea ecx, dword ptr [esp + 0x14]
        push 0x0
        push ecx
        push 0x1c13
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_5064b3:
        push 0x588934
        call dword ptr [bt_log]
        add esp, 0x4
    L_5064c0:
        mov edx, dword ptr [esi + 0x18]
        push edx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_5064d1:
        mov edx, dword ptr [esp + 0x44]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x5c]
        mov eax, esp
        push edx
        push ebx
        mov dword ptr [eax], edi
        mov dword ptr [eax + 0x4], ebp
        mov dword ptr [eax + 0x8], ecx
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
RE_HOOK(0x506320, ssc2m5ss_retout_message_506320, "83 ec 2c 53 8b 5c 24 34");

// Rückruf des Gitterbesuchs aus text_4c.cpp: Richtung vom Mittelpunkt st+8 zur Einheit (normiert, Länge über
// sqrt_guarded_53c9f0), Stärke nach Abstand, Meldung Freund/Feind über bt_log, Nachricht 0x219 an die Einheit, bei
// Flag 0x10000 ein zweites Mal mit HP * 0x55c86c. Rückgabe 1.
// Als naked asm 1:1 aus dem Listing (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix, call über Zeiger).
// FUNCTION: STTA 0x4c4870
__declspec(naked) int __cdecl grid_unit_hit_219_4c4870(void* /*a1*/, void* /*unit*/, void* /*st*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0x50
        test eax, eax
        jnz L_4c4884
        mov eax, 0x1
        add esp, 0x50
        ret
    L_4c4884:
        push esi
        mov esi, dword ptr [esp + 0x5c]
        mov ecx, dword ptr [esp + 0x60]
        fld dword ptr [esi + 0x20]
        fld dword ptr [esi + 0x28]
        fadd dword ptr ds:[0x55c358]
        mov eax, dword ptr [esi + 0x24]
        mov dword ptr [esp + 0x14], eax
        fstp dword ptr [esp + 0x18]
        fcom dword ptr [ecx + 0x8]
        fnstsw ax
        test ah, 0x40
        jz L_4c48de
        fld dword ptr [esp + 0x14]
        fcomp dword ptr [ecx + 0xc]
        fnstsw ax
        test ah, 0x40
        jz L_4c48de
        fstp st
        fld dword ptr ds:[0x55c324]
        mov dword ptr [esp + 0x4], 0x0
        mov dword ptr [esp + 0x8], 0x0
        mov dword ptr [esp + 0xc], 0x3f800000
        jmp L_4c4933
    L_4c48de:
        fsub dword ptr [ecx + 0x8]
        push ecx
        fstp dword ptr [esp + 0x8]
        fld dword ptr [esp + 0x18]
        fsub dword ptr [ecx + 0xc]
        fstp dword ptr [esp + 0xc]
        fld dword ptr [esp + 0x1c]
        fsub dword ptr [ecx + 0x10]
        fst dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp + 0xc]
        fmul dword ptr [esp + 0xc]
        faddp st(1), st
        fld dword ptr [esp + 0x8]
        fmul dword ptr [esp + 0x8]
        faddp st(1), st
        fstp dword ptr [esp]
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x5c]
        lea ecx, dword ptr [esp + 0x8]
        push ecx
        call dword ptr [vec3_normalize_53ca50]
        fstp st
        fld dword ptr [esp + 0x60]
        add esp, 0x8
    L_4c4933:
        fmul dword ptr ds:[0x55c870]
        test dword ptr [esi + 0x18], 0x10000
        fsubr dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x58]
        jz L_4c496f
        fld dword ptr [esi + 0x84]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push 0x0
        mov dword ptr [esp + 0x24], 0x0
        sub esp, 0x8
        fstp qword ptr [esp]
        push edx
        push 0x572264
        jmp L_4c499d
    L_4c496f:
        fld dword ptr [esi + 0x84]
        fchs
        fsub dword ptr ds:[0x55c358]
        mov eax, dword ptr [esi + 0x1c]
        sub esp, 0x8
        sub esp, 0x8
        fst dword ptr [esp + 0x2c]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [esi + 0x84]
        fstp qword ptr [esp]
        push eax
        push 0x572234
    L_4c499d:
        call dword ptr [bt_log]
        fld dword ptr [esi + 0x80]
        fchs
        fsub dword ptr ds:[0x55c358]
        mov edx, dword ptr [esi + 0x10]
        mov eax, dword ptr [esi + 0xcc]
        add esp, 0x18
        lea ecx, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x24], 0x1
        mov dword ptr [esp + 0x4c], 0xffffffff
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x58]
        fmul dword ptr [esp + 0x4]
        push ecx
        push edx
        push 0x219
        push eax
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x68]
        fmul dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x68]
        fmul dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x40]
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x18]
        add esp, 0x10
        test eax, 0x10000
        jz L_4c4a3f
        fld dword ptr [esi + 0x84]
        fmul dword ptr ds:[0x55c86c]
        mov edx, dword ptr [esi + 0x10]
        mov eax, dword ptr [esi + 0xcc]
        lea ecx, dword ptr [esp + 0x1c]
        push ecx
        push edx
        fstp dword ptr [esp + 0x24]
        push 0x219
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4c4a3f:
        mov eax, 0x1
        pop esi
        add esp, 0x50
        ret
    }
}
RE_HOOK(0x4c4870, grid_unit_hit_219_4c4870, "8b 44 24 04 83 ec 50");

// Nachrichtenfunktion des Tabelleneintrags 0x61 ("SSC2M6SS6"): 1 Befehl "RockHits", sucht "Computer" und erzeugt
// dort ein Objekt Typ 0x5b (dispatch_113_49ade0), 0xc14 schickt 0xc19 an sich, 0xc19 schickt 0x23b an das Objekt, 0xc13
// 0xc19 und Selbstabmeldung. Danach immer message_on_2_release_notify_538140.
// Als naked asm 1:1 aus dem Listing (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix, call über Zeiger).
// FUNCTION: STTA 0x5020a0
__declspec(naked) int __cdecl ssc2m6ss6_message_5020a0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                       void* /*a5*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x40
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        mov ebx, dword ptr [esp + 0x50]
        push ebp
        mov ebp, dword ptr [esp + 0x58]
        push esi
        mov esi, dword ptr [eax + 0x8]
        push edi
        mov edi, dword ptr [esp + 0x64]
        cmp ebx, 0xc13
        ja L_502219
        cmp ebx, 0xc13
        jz L_5021f5
        mov eax, ebx
        dec eax
        jz L_5020fe
        dec eax
        jnz L_502254
        cmp dword ptr [esi], 0x0
        jz L_5020ec
        mov dword ptr [esi], 0x0
    L_5020ec:
        push 0x587ed4
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_502254
    L_5020fe:
        mov dword ptr [esi + 0x4], ebp
        mov ecx, dword ptr [edi]
        push 0x1
        push 0x587ec0
        push ebp
        mov dword ptr [esi + 0x8], ecx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        add esp, 0xc
        push 0x0
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        xor ecx, ecx
        add esp, 0x10
        cmp eax, ecx
        jz L_502254
        mov dword ptr [esp + 0x38], 0x1
        mov dword ptr [esp + 0x48], ecx
        mov dword ptr [esp + 0x4c], ecx
        mov edx, dword ptr [eax + 0x8]
        add eax, 0xc
        mov dword ptr [esp + 0x34], ecx
        mov dword ptr [esp + 0x30], eax
        mov eax, dword ptr [edi]
        mov dword ptr [esp + 0x14], edx
        mov dword ptr [esp + 0x10], 0x5b
        lea ecx, dword ptr [eax + 0x44]
        add eax, 0x50
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x60], 0x3f800000
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x64], 0x0
        mov dword ptr [esp + 0x18], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x1c], edx
        lea edx, dword ptr [esp + 0x3c]
        mov ecx, dword ptr [ecx + 0x8]
        push edx
        mov dword ptr [esp + 0x24], ecx
        lea ecx, dword ptr [esp + 0x60]
        push ecx
        push eax
        call dword ptr [quat_rotate_vec3_53d050]
        lea edx, dword ptr [esp + 0x1c]
        push 0x0
        push edx
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        call dword ptr [dispatch_113_49ade0]
        mov dword ptr [esi + 0xc], eax
        mov eax, dword ptr [edi]
        add esp, 0x14
        mov edx, dword ptr [eax + 0x40]
        and edx, 0xfffffff8
        mov dword ptr [eax + 0x40], edx
        mov eax, dword ptr [edi]
        mov ecx, dword ptr [eax + 0x40]
        or ecx, 0x4
        mov dword ptr [eax + 0x40], ecx
        mov eax, dword ptr [edi]
        mov ecx, dword ptr [esi + 0xc]
        mov dword ptr [eax + 0x90], ecx
        jmp L_502254
    L_5021f5:
        push 0x0
        push 0x0
        push 0xc19
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esp + 0x64]
        push 0x0
        push 0x0
        push 0x2
        push edx
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x20
        jmp L_502254
    L_502219:
        mov eax, ebx
        sub eax, 0xc14
        jz L_50223b
        sub eax, 0x5
        jnz L_502254
        mov eax, dword ptr [esi + 0xc]
        push 0x0
        push 0x0
        push 0x23b
        mov ecx, dword ptr [eax + 0xcc]
        jmp L_50224b
    L_50223b:
        mov eax, dword ptr [edi + 0xc]
        test eax, eax
        jnz L_502254
        push 0x0
        push 0x0
        push 0xc19
    L_50224b:
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_502254:
        mov eax, dword ptr [esp + 0x58]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x60]
        mov edx, esp
        push eax
        push ecx
        mov dword ptr [edx], ebx
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], edi
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x40
        ret
    }
}
RE_HOOK(0x5020a0, ssc2m6ss6_message_5020a0, "8b 4c 24 04 83 ec 40");

// Zeichenrückruf: Hintergrund, Sprachtext zum Ergebnis der Nachricht 0x17 und je nach row_field14_4b12d0 ein
// Zusatzbild, sieben Schaltflächen (input_dispatch_833_all_4054b0), slot_counts_draw_523830, bei *(*d)+0x1810 == 2/3
// und counters_differ_47a590 ein weiteres Bild. Rückgabe 1. Als naked asm 1:1 aus dem Listing (mit cl übersetzt und
// Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix, call über Zeiger).
// FUNCTION: STTA 0x523650
__declspec(naked) int __cdecl draw_cb_523650(void* /*target*/, void* /*a2*/, void* /*p*/) {
    __asm {
        mov eax, dword ptr [esp + 0xc]
        mov edx, dword ptr [esp + 0x8]
        push ebx
        push ebp
        mov ebp, dword ptr [eax + 0x8]
        push esi
        mov esi, dword ptr [esp + 0x10]
        push edi
        mov ecx, dword ptr [ebp]
        push eax
        push edx
        push esi
        mov ebx, dword ptr [ecx + 0x10]
        call dword ptr [send_35fff_table560990_7_51d490]
        mov eax, dword ptr [ebx + 0xc]
        push 0x40000000
        push 0x0
        push 0x0
        mov ecx, dword ptr [eax + 0x5c]
        push ecx
        push esi
        call dword ptr [list58_call_53a780_53b030]
        mov edx, dword ptr [ebp + 0x18]
        push 0x0
        push 0x0
        push 0x17
        mov eax, dword ptr [edx + 0x14]
        push eax
        call dword ptr [input_dispatch]
        mov edi, eax
        add esp, 0x30
        test edi, edi
        jz L_52376f
        mov ecx, dword ptr [ebp + 0x24]
        push 0xffcfe1ff
        push 0x3f800000
        push ecx
        mov eax, dword ptr [ecx + 0x14]
        fild dword ptr [ecx + 0x10]
        cdq
        fstp dword ptr [esp]
        sub eax, edx
        push ecx
        sar eax, 0x1
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fiadd dword ptr [ecx + 0xc]
        fstp dword ptr [esp]
        push edi
        call dword ptr [last_not_minus1_of3_at48_4aea90]
        push eax
        push 0x0
        call dword ptr [locale_get_string_offset]
        add esp, 0xc
        push eax
        push 0x2
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_5386e0]
        mov ecx, dword ptr [ebx + 0xc]
        push 0x64
        push 0x0
        mov edx, dword ptr [ecx + 0x5c]
        push edx
        call dword ptr [list_58_find_next_by_key_539f20]
        push edi
        mov dword ptr [esp + 0x48], eax
        call dword ptr [row_field14_4b12d0]
        add esp, 0x2c
        cmp eax, 0x1
        jnz L_52374e
        mov eax, dword ptr [ebx + 0xc]
        push 0x64
        push 0x0
        mov ecx, dword ptr [eax + 0x54]
        push ecx
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, dword ptr [esp + 0x28]
        add esp, 0xc
        fild dword ptr [ecx + 0x10]
        push -0x1
        push 0x3f800000
        push ecx
        fstp dword ptr [esp]
        fild dword ptr [ecx + 0xc]
        push ecx
        fstp dword ptr [esp]
        push eax
        push esi
        call dword ptr [quad_submit_53a900]
        add esp, 0x18
        jmp L_52376f
    L_52374e:
        push edi
        call dword ptr [row_value_by_type_bit_4b1100]
        add esp, 0x4
        cmp eax, 0x2
        jnz L_52376f
        mov edx, dword ptr [ebx + 0xc]
        push 0x65
        push 0x0
        mov eax, dword ptr [edx + 0x54]
        push eax
        call dword ptr [list_58_find_next_by_key_539f20]
        add esp, 0xc
    L_52376f:
        lea edi, dword ptr [ebp + 0x6c]
        mov dword ptr [esp + 0x1c], 0x7
    L_52377a:
        mov ecx, dword ptr [edi]
        push -0x1
        push ecx
        push esi
        call dword ptr [input_dispatch_833_all_4054b0]
        mov eax, dword ptr [esp + 0x28]
        add esp, 0xc
        add edi, 0x4
        dec eax
        mov dword ptr [esp + 0x1c], eax
        jnz L_52377a
        push ebp
        push esi
        call dword ptr [slot_counts_draw_523830]
        mov edx, dword ptr [ebp]
        add esp, 0x8
        cmp dword ptr [edx + 0x1810], 0x2
        jnz L_5237e2
        call dword ptr [counters_differ_47a590]
        cmp eax, 0x1
        jnz L_5237e2
        call dword ptr [renderer_table]
        mov edi, eax
        call dword ptr [display_get]
        push eax
        call dword ptr [edi + 0x40]
        mov eax, dword ptr [ebx + 0xc]
        push 0x3f99999a
        push 0x0
        push 0x0
        mov ecx, dword ptr [eax + 0x98]
        push ecx
        push esi
        call dword ptr [list58_call_53a780_53b030]
        add esp, 0x18
    L_5237e2:
        mov edx, dword ptr [ebp]
        cmp dword ptr [edx + 0x1810], 0x3
        jnz L_523824
        call dword ptr [counters_differ_47a590]
        cmp eax, 0x1
        jnz L_523824
        call dword ptr [renderer_table]
        mov edi, eax
        call dword ptr [display_get]
        push eax
        call dword ptr [edi + 0x40]
        mov eax, dword ptr [ebx + 0xc]
        push 0x3f99999a
        push 0x0
        push 0x0
        mov ecx, dword ptr [eax + 0x9c]
        push ecx
        push esi
        call dword ptr [list58_call_53a780_53b030]
        add esp, 0x18
    L_523824:
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        ret
    }
}
RE_HOOK(0x523650, draw_cb_523650, "8b 44 24 0c 8b 54 24 08");

// Nachrichtenfunktion des Tabelleneintrags 0x75 ("SSDS10ShipM"): 1 initialisiert Daten (Befehle ab
// "StartBackThrusters", Zeitgeber, Triebwerkstextur), 0xc14 mit Befehl 13 schickt 0xc19 mit dem gelesenen Text, alles
// andere geht an ds10ship_message_514780.
// Als naked asm 1:1 aus dem Listing (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix, call über Zeiger).
// FUNCTION: STTA 0x514590
__declspec(naked) int __cdecl ssds10shipm_message_514590(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                         void* /*a5*/) {
    __asm {
        sub esp, 0x100
        push ebx
        mov ebx, dword ptr [esp + 0x108]
        push ebp
        push esi
        mov eax, dword ptr [ebx + 0x2c]
        push edi
        mov edi, dword ptr [esp + 0x11c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, edi
        dec eax
        jz L_514665
        sub eax, 0xc13
        jz L_5145f5
        mov edx, dword ptr [esp + 0x120]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x130]
        mov ecx, esp
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x124]
        push ecx
        push ebx
        call dword ptr [ds10ship_message_514780]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x100
        ret
    L_5145f5:
        mov esi, dword ptr [esp + 0x124]
        cmp dword ptr [esi + 0xc], 0xd
        jz L_514632
        mov eax, dword ptr [esp + 0x120]
        mov ecx, dword ptr [esp + 0x118]
        sub esp, 0xc
        mov edx, esp
        push ecx
        push ebx
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], eax
        mov dword ptr [edx + 0x8], esi
        call dword ptr [ds10ship_message_514780]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x100
        ret
    L_514632:
        mov eax, dword ptr [esi + 0x18]
        lea edx, dword ptr [esp + 0x10]
        push edx
        push 0x56477c
        push eax
        call dword ptr [crt_sscanf_54d6d9]
        mov ecx, dword ptr [esp + 0x12c]
        lea edx, dword ptr [esp + 0x1c]
        push ecx
        push edx
        push 0xc19
        push ebx
        call dword ptr [input_dispatch]
        add esp, 0x1c
        jmp L_514741
    L_514665:
        mov eax, dword ptr [esp + 0x120]
        mov ecx, dword ptr [esp + 0x124]
        mov dword ptr [esi + 0xc], eax
        push 0x10
        mov edx, dword ptr [ecx]
        push 0x58a468
        push eax
        mov dword ptr [esi + 0x10], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        xor ebp, ebp
        push 0x1
        push ebp
        push 0x1
        push ebx
        call dword ptr [timer_add_537610]
        push 0x13
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x60], 0x1
        mov dword ptr [esi + 0x64], 0x3f400000
        mov dword ptr [esi + 0x68], 0xffffffff
        mov dword ptr [esi + 0x94], ebp
        mov dword ptr [esi + 0x98], ebx
        call dword ptr [table_5bb148_int]
        add esp, 0x20
        cmp eax, ebp
        jz L_5146ce
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esi + 0x58], eax
        jmp L_5146d1
    L_5146ce:
        mov dword ptr [esi + 0x58], ebp
    L_5146d1:
        xor ecx, ecx
        lea edi, dword ptr [esi + 0x6c]
        mov dword ptr [esi + 0x30], ecx
        xor eax, eax
        mov dword ptr [esi + 0x34], ecx
        mov ecx, 0x8
        mov dword ptr [esi + 0x50], ebp
        mov dword ptr [esi + 0x54], ebp
        mov dword ptr [esi + 0x5c], 0x3f800000
        mov dword ptr [esi + 0xbc], ebp
        mov dword ptr [esi + 0xb8], ebp
        rep stosd
        call dword ptr [display_get]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esi + 0x2c]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x561218
        call dword ptr [display_get]
        push eax
        call dword ptr [edi + 0x7c]
        mov edi, dword ptr [esp + 0x12c]
        mov dword ptr [esi + 0x68], 0xffffffff
        mov dword ptr [esi + 0x94], ebp
        mov dword ptr [esi + 0x98], ebx
        mov esi, dword ptr [esp + 0x134]
        add esp, 0x10
    L_514741:
        mov edx, dword ptr [esp + 0x120]
        mov eax, dword ptr [esp + 0x118]
        sub esp, 0xc
        mov ecx, esp
        push eax
        push ebx
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], esi
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x100
        ret
    }
}
RE_HOOK(0x514590, ssds10shipm_message_514590, "81 ec 00 01 00 00");
