// Nachbauten der Rückrufe aus Welle 23, Paket 5 (Funktionen, die Ghidra nur als Direktwert kannte: Nachrichtenempfänger
// von Tabelleneinträgen und Zeichenrückrufe), Beleg ghidra/dump.py <adresse>.
// Alle als naked asm 1:1 aus dem Listing, je Funktion mit verify2/flow/calls geprüft.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

auto* const locale_get_string = re::orig<const char* __cdecl(int)>(0x401730);
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
auto* const renderer_table = re::orig<uint8_t* __cdecl()>(0x402460);
auto* const font_get_402d70 = re::orig<int* __cdecl(int)>(0x402d70);
auto* const global_5b1910_get = re::orig<int __cdecl()>(0x402da0);
auto* const msg_35fff_404040 = re::orig<int __cdecl(int a, int b)>(0x404040);
auto* const view_call_53a900_404100 = re::orig<int __cdecl(int a1, int a2, int a3, int a4)>(0x404100);
auto* const input_dispatch_833_all_4054b0 = re::orig<int __cdecl(void*, void*, void*)>(0x4054b0);
auto* const state_name_index_427880 = re::orig<int __cdecl(const char*)>(0x427880);
auto* const anim_name_index_427990 = re::orig<int __cdecl(const char*)>(0x427990);
auto* const state_name_index_434410 = re::orig<int __cdecl(const char* name)>(0x434410);
auto* const random_fn4f4870_45b750 = re::orig<int __cdecl(void* p, const void* q)>(0x45b750);
auto* const counters_differ_47a590 = re::orig<int __cdecl()>(0x47a590);
auto* const table_clear_481ad0 = re::orig<int __cdecl(void* p)>(0x481ad0);
auto* const foreach_result_488110 = re::orig<int __cdecl(void*, const char*)>(0x488110);
auto* const list_move_back_14_497300 = re::orig<int __cdecl(void*, void*)>(0x497300);
auto* const list_take_first_14_497330 = re::orig<void* __cdecl(void*)>(0x497330);
auto* const dispatch_133_497b60 = re::orig<int __cdecl(const char*, void*, const float*)>(0x497b60);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const send_126_49ac20 = re::orig<int __cdecl(int, int, int)>(0x49ac20);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const send_11b_49adc0 = re::orig<uint8_t* __cdecl()>(0x49adc0);
auto* const fn_4a5280 = re::orig<int __cdecl(void*, void*, uint32_t, const void*, const void*, int)>(0x4a5280);
auto* const send_733_flag0_4adf00 = re::orig<int __cdecl(const int* a, const int* b, const int* c)>(0x4adf00);
auto* const count_used_table1f4_4b0590 = re::orig<int __cdecl(void*)>(0x4b0590);
auto* const global_5b7ec8_get = re::orig<int __cdecl()>(0x4edae0);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const globals_5b82b4_get = re::orig<float* __cdecl(float* a, float* b)>(0x4f12e0);
auto* const sound_play_dialogue_4f4c30 = re::orig<int __cdecl(int)>(0x4f4c30);
auto* const sound_debug_draw_4f5440 = re::orig<int __cdecl(int target)>(0x4f5440);
auto* const sound_memory_stats = re::orig<int __cdecl(int* current, int* max)>(0x4f5880);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const stss_set_terran_mode_51a9b0 = re::orig<int __cdecl(void*, void*)>(0x51a9b0);
auto* const table_entry_by_name_51bb70 = re::orig<char* __cdecl(uint8_t*, const char*)>(0x51bb70);
auto* const entries_resolve_type8_pairs_51ca70 = re::orig<int __cdecl(int, uint32_t, int)>(0x51ca70);
auto* const obj_inner_get_14_18_51cb40 = re::orig<int __cdecl(void*, int*, int*)>(0x51cb40);
auto* const send_35fff_table560990_7_51d490 = re::orig<int __cdecl(uint8_t* p1, uint8_t* p2)>(0x51d490);
auto* const draw_slot_icons_521840 = re::orig<void __cdecl(void* p1, uint8_t* self)>(0x521840);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const fps_get = re::orig<float __cdecl()>(0x533ea0);
auto* const va_format = re::orig<const char* __cdecl(const char*, ...)>(0x533ff0);
auto* const timer_delete = re::orig<int __cdecl(void*)>(0x537560);
auto* const timer_add_537610 = re::orig<int __cdecl(void*, int, int, int)>(0x537610);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const global_5bcaf8_get = re::orig<int __cdecl()>(0x5383c0);
auto* const string_draw_5386a0 = re::orig<int __cdecl(int, int, const char*, float, float, float, uint32_t)>(0x5386a0);
auto* const string_draw_minus_scaled_width_5386e0 =
    re::orig<int __cdecl(void*, int, int, float, float, uint32_t, uint32_t)>(0x5386e0);
auto* const string_draw_with_shadow_538780 =
    re::orig<int __cdecl(void*, int*, const char*, float, float, float, uint32_t)>(0x538780);
auto* const string_draw_minus_scaled_width_shadow_5387f0 =
    re::orig<int __cdecl(void*, int*, const char*, float, float, float, uint32_t)>(0x5387f0);
auto* const string_draw_minus_width_shadow_538860 =
    re::orig<int __cdecl(uint32_t a1, int a2, const char* s, uint32_t a4, uint32_t a5, uint32_t a6, uint32_t a7)>(
        0x538860);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const list_58_find_next_by_key_539f20 = re::orig<int __cdecl(int, int, int)>(0x539f20);
auto* const quad_submit_scaled_53abe0 =
    re::orig<int __cdecl(void*, void*, float, float, uint32_t, uint32_t, float, float)>(0x53abe0);
auto* const list58_call_53a780_53b030 = re::orig<int __cdecl(void*, uint8_t*, float, float, uint32_t)>(0x53b030);
auto* const list58_call_53ad60_scaled_53b090 =
    re::orig<int __cdecl(void* a, uint8_t* b, float x, float y, uint32_t e, float sx, float sy)>(0x53b090);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const list_push_back = re::orig<int __cdecl(void*, void*)>(0x53c0e0);
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const quat_rotate_vec3_53d050 = re::orig<float* __cdecl(const float*, const float*, float*)>(0x53d050);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const dynamic_object_create_5400b0 = re::orig<void* __cdecl(int, int, int, int, void*, int)>(0x5400b0);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);
auto* const spw_set_slot_speed = re::orig<int __cdecl(void*, uint32_t, float)>(0x540300);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const spw_attach_by_locator_541c60 =
    re::orig<int __cdecl(void*, void*, uint32_t, uint32_t, const char*, const char*)>(0x541c60);
auto* const event_insert_type_field_5421a0 = re::orig<int __cdecl(void*, int, int, uint32_t, void*)>(0x5421a0);
auto* const file_load_dispatch_wrapper_545d20 = re::orig<int __cdecl(const char*, void*, int*, uint32_t)>(0x545d20);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
}  // namespace

// Nachrichtenempfänger C3M7SS1 (Tabelleneintrag 0x71, Zustand st = (obj+0x2c) -> +8): 1 merkt a4 und a5[0], löst die
// Tabelle 0x589a50 auf (SetTerranMode, 2 Einträge), Timer nach st+0, Startvektor aus CAM_TARG (0x53d050, 0x497b60
// 'launch_v', 0x4adf00); 2 meldet 0x27f an alle Einheiten der Liste 0x4f0290 (+500..+0x244), löscht den Timer, Logzeile
// 'killed'; 0xc13 Meldung 0x93a und Nachricht 2 einreihen; 0xc14 Art 0: Terraner-Modus (0x51a9b0), Logzeile a5[6].
// Danach weiter an 0x538140, Rückgabe dessen Ergebnis (EAX).
// Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call
// über Zeiger).
// FUNCTION: STTA 0x50c110
__declspec(naked) int __cdecl c3m7_ss1_on_message_50c110(void* /*obj*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                         int* /*a5*/) {
    __asm {
        sub esp, 0x24
        push ebx
        mov ebx, dword ptr [esp + 0x38]
        push ebp
        mov ebp, dword ptr [esp + 0x30]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov edi, dword ptr [esp + 0x40]
        cmp edi, 0xc13
        mov esi, dword ptr [eax + 0x8]
        ja L_50c28f
        cmp edi, 0xc13
        jz L_50c26a
        mov eax, edi
        dec eax
        jz L_50c1bc
        dec eax
        jnz L_50c2d2
        mov edi, 0x1f4
    L_50c152:
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov eax, dword ptr [eax + edi*1]
        test eax, eax
        jz L_50c186
        mov ecx, dword ptr [eax + 0x40]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_50c186
        mov edx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x27f
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_50c186:
        add edi, 0x4
        cmp edi, 0x248
        jc L_50c152
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_50c1a6
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi], 0x0
    L_50c1a6:
        push 0x589a78
        call dword ptr [bt_log]
        mov edi, dword ptr [esp + 0x44]
        add esp, 0x4
        jmp L_50c2d2
    L_50c1bc:
        mov eax, dword ptr [esp + 0x48]
        mov dword ptr [esi + 0x4], ebx
        push 0x2
        push 0x589a50
        mov ecx, dword ptr [eax]
        push ebx
        mov dword ptr [esi + 0x8], ecx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        push 0x1
        push 0x0
        push 0x1
        push ebp
        call dword ptr [timer_add_537610]
        mov edx, dword ptr [esi + 0x4]
        push 0x589a6c
        push edx
        mov dword ptr [esi], eax
        call dword ptr [table_entry_by_name_51bb70]
        mov esi, eax
        lea eax, dword ptr [esp + 0x4c]
        lea ecx, dword ptr [esp + 0x40]
        push eax
        lea edx, dword ptr [esi + 0x50]
        push ecx
        push edx
        mov dword ptr [esp + 0x68], 0x3fe66666
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x0
        call dword ptr [quat_rotate_vec3_53d050]
        add esi, 0x44
        mov eax, dword ptr [esi]
        mov dword ptr [esp + 0x40], eax
        lea eax, dword ptr [esp + 0x58]
        mov ecx, dword ptr [esi + 0x4]
        push eax
        mov dword ptr [esp + 0x48], ecx
        lea ecx, dword ptr [esp + 0x44]
        mov edx, dword ptr [esi + 0x8]
        push ecx
        push 0x57513c
        mov dword ptr [esp + 0x54], edx
        call dword ptr [dispatch_133_497b60]
        lea edx, dword ptr [esp + 0x74]
        lea eax, dword ptr [esp + 0x64]
        push edx
        lea ecx, dword ptr [esp + 0x50]
        push eax
        push ecx
        call dword ptr [send_733_flag0_4adf00]
        add esp, 0x48
        jmp L_50c2d2
    L_50c26a:
        push 0x0
        push 0x0
        push 0x93a
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        push 0x0
        push 0x0
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x20
        jmp L_50c2d2
    L_50c28f:
        cmp edi, 0xc14
        jnz L_50c2d2
        mov esi, dword ptr [esp + 0x48]
        mov eax, dword ptr [esi + 0xc]
        sub eax, 0x0
        jnz L_50c2c1
        test ebx, ebx
        jz L_50c2c1
        test byte ptr [ebx + 0x40], 0x4
        jz L_50c2c1
        mov eax, dword ptr [ebx + 0x90]
        test eax, eax
        jz L_50c2c1
        push esi
        push ebx
        call dword ptr [stss_set_terran_mode_51a9b0]
        add esp, 0x8
    L_50c2c1:
        mov edx, dword ptr [esi + 0x18]
        push edx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_50c2d2:
        mov edx, dword ptr [esp + 0x3c]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x54]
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
        add esp, 0x24
        ret
    }
}
RE_HOOK(0x50c110, c3m7_ss1_on_message_50c110, "83 ec 24 53 8b 5c 24 38");

// Nachrichtenempfänger C1M7SS6 (Tabelleneintrag 0x4b): 1 löst die Tabelle 0x589308 auf (SetUnitMode), setzt DeSilva
// (Einheit aus 0x51cb40 -> st+0x14, Meldung 0x228) und spielt Dialog 0xa3; 2 Logzeile 'killed'; 0xc13 meldet 0x27f an
// st+0x14 und reiht Nachricht 2 ein; 0xc14 Art 0: Einheitenmodus aus a5[6] ('%s %s', 0x27e), Logzeilen.
// Danach weiter an 0x538140, Rückgabe dessen Ergebnis (EAX).
// Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call
// über Zeiger).
// FUNCTION: STTA 0x509f50
__declspec(naked) int __cdecl c1m7_ss6_on_message_509f50(void* /*obj*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                         int* /*a5*/) {
    __asm {
        sub esp, 0x54
        push ebx
        mov ebx, dword ptr [esp + 0x68]
        push ebp
        mov ebp, dword ptr [esp + 0x60]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov edi, dword ptr [esp + 0x70]
        cmp edi, 0xc13
        mov esi, dword ptr [eax + 0x8]
        ja L_50a075
        cmp edi, 0xc13
        jz L_50a039
        mov eax, edi
        dec eax
        jz L_509f9f
        dec eax
        jnz L_50a118
        push 0x58931c
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_50a118
    L_509f9f:
        mov ecx, dword ptr [esp + 0x78]
        mov dword ptr [esi + 0x8], ebx
        push 0x1
        push 0x589308
        mov edx, dword ptr [ecx]
        push ebx
        mov dword ptr [esi + 0xc], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov edx, dword ptr [ebp + 0x14]
        lea eax, dword ptr [esp + 0x1c]
        lea ecx, dword ptr [esp + 0x74]
        push eax
        push ecx
        push edx
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov eax, dword ptr [esp + 0x80]
        mov ecx, dword ptr [esp + 0x28]
        push eax
        mov dword ptr [esi + 0x14], eax
        mov dword ptr [esi + 0x10], ecx
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        add esp, 0x1c
        test edi, edi
        jz L_50a023
        mov edx, dword ptr [esi + 0x8]
        push 0x575b54
        push edx
        call dword ptr [table_entry_by_name_51bb70]
        mov ecx, dword ptr [eax + 0x40]
        mov dword ptr [eax + 0x90], edi
        and ecx, 0xfffffffc
        push 0x0
        or ecx, 0x4
        push 0x1
        mov dword ptr [eax + 0x40], ecx
        mov edx, dword ptr [edi + 0xcc]
        push 0x228
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x18
    L_50a023:
        push 0xa3
        call dword ptr [sound_play_dialogue_4f4c30]
        mov edi, dword ptr [esp + 0x74]
        add esp, 0x4
        jmp L_50a118
    L_50a039:
        mov eax, dword ptr [esi + 0x14]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_50a061
        mov ecx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x27f
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_50a061:
        push 0x0
        push 0x0
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_50a118
    L_50a075:
        cmp edi, 0xc14
        jnz L_50a118
        mov eax, dword ptr [esp + 0x78]
        mov ecx, dword ptr [eax + 0xc]
        test ecx, ecx
        jnz L_50a107
        lea edx, dword ptr [esp + 0x3c]
        lea ecx, dword ptr [esp + 0x14]
        push edx
        mov edx, dword ptr [eax + 0x18]
        push ecx
        push 0x56c64c
        push edx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x10
        cmp eax, 0x2
        jnz L_50a0e9
        lea eax, dword ptr [esp + 0x14]
        push eax
        call dword ptr [state_name_index_427880]
        lea ecx, dword ptr [esp + 0x40]
        mov esi, eax
        push ecx
        call dword ptr [anim_name_index_427990]
        add esp, 0x8
        test esi, esi
        jl L_50a0e9
        test eax, eax
        jl L_50a0e9
        mov edx, dword ptr [ebx + 0x90]
        push eax
        push esi
        push 0x27e
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_50a0e9:
        mov ecx, dword ptr [ebx + 0x90]
        mov edx, dword ptr [ecx + 0x10]
        push edx
        push 0x587f70
        call dword ptr [bt_log]
        mov eax, dword ptr [esp + 0x80]
        add esp, 0x8
    L_50a107:
        mov eax, dword ptr [eax + 0x18]
        push eax
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_50a118:
        mov eax, dword ptr [esp + 0x6c]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x84]
        mov ecx, esp
        push eax
        push ebp
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], ebx
        mov dword ptr [ecx + 0x8], edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x54
        ret
    }
}
RE_HOOK(0x509f50, c1m7_ss6_on_message_509f50, "83 ec 54 53 8b 5c 24 68");

// Nachrichtenempfänger C2M1SS2B (Tabelleneintrag 0x52): 1 löst die Tabelle 0x589188 auf (SetTerranMode, 3 Einträge),
// Timer, Bishop (st+0x10) über 0x266 zum Knoten aus 0x488110 schicken, 0x93d an st+0x14; 2 Timer löschen, Logzeile
// 'killed'; 0xc13 Nachricht 2 einreihen; 0xc14 Art 0 Terraner-Modus, 1/2 Meldung 0x23b/0x23c an st+0xc, Logzeile a5[6].
// Danach weiter an 0x538140, Rückgabe dessen Ergebnis (EAX).
// Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call
// über Zeiger).
// FUNCTION: STTA 0x509a10
__declspec(naked) int __cdecl c2m1_ss2b_on_message_509a10(void* /*obj*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                          int* /*a5*/) {
    __asm {
        sub esp, 0x10
        push ebx
        mov ebx, dword ptr [esp + 0x18]
        push ebp
        mov ebp, dword ptr [esp + 0x2c]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x30]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x2c]
        cmp eax, 0xc13
        ja L_509b5e
        cmp eax, 0xc13
        jz L_509b4d
        dec eax
        jz L_509a74
        dec eax
        jnz L_509bdc
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_509a62
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi], 0x0
    L_509a62:
        push 0x5891d8
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_509bdc
    L_509a74:
        mov dword ptr [esi + 0x4], edi
        mov ecx, dword ptr [ebp]
        push 0x3
        push 0x589188
        push edi
        mov dword ptr [esi + 0x8], ecx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov ecx, dword ptr [ebx + 0x14]
        lea edx, dword ptr [esp + 0x30]
        lea eax, dword ptr [esp + 0x1c]
        push edx
        push eax
        push ecx
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov edx, dword ptr [esp + 0x3c]
        push 0x1
        push 0x0
        push 0x1
        push ebx
        mov dword ptr [esi + 0x14], edx
        call dword ptr [timer_add_537610]
        mov dword ptr [esi], eax
        mov eax, dword ptr [esp + 0x38]
        push eax
        call dword ptr [send_11a_49ad60]
        mov dword ptr [esi + 0x10], eax
        add esp, 0x24
        fld dword ptr [eax + 0x28]
        fstp qword ptr [esp]
        fld dword ptr [eax + 0x24]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [eax + 0x20]
        sub esp, 0x8
        fstp qword ptr [esp]
        push 0x5891ac
        call dword ptr [bt_log]
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x56dd80
        push ecx
        call dword ptr [foreach_result_488110]
        add eax, 0x10
        push 0x0
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x3c], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x40], ecx
        mov ecx, dword ptr [esi + 0x10]
        mov edx, dword ptr [eax + 0x8]
        lea eax, dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x44], edx
        mov edx, dword ptr [ecx + 0xcc]
        push eax
        push 0x266
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x14]
        push 0x0
        push 0x0
        push 0x93d
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x44
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        mov dword ptr [esi + 0xc], eax
        jmp L_509bdc
    L_509b4d:
        push 0x0
        push 0x0
        push 0x2
        push ebx
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_509bdc
    L_509b5e:
        cmp eax, 0xc14
        jnz L_509bdc
        mov eax, dword ptr [ebp + 0xc]
        sub eax, 0x0
        jz L_509bad
        dec eax
        jz L_509b90
        dec eax
        jnz L_509bcb
        mov ecx, dword ptr [esi + 0xc]
        push 0x0
        push 0x1
        push 0x23c
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_509bcb
    L_509b90:
        mov eax, dword ptr [esi + 0xc]
        push 0x0
        push 0x1
        push 0x23b
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_509bcb
    L_509bad:
        test edi, edi
        jz L_509bcb
        test byte ptr [edi + 0x40], 0x4
        jz L_509bcb
        mov eax, dword ptr [edi + 0x90]
        test eax, eax
        jz L_509bcb
        push ebp
        push edi
        call dword ptr [stss_set_terran_mode_51a9b0]
        add esp, 0x8
    L_509bcb:
        mov edx, dword ptr [ebp + 0x18]
        push edx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_509bdc:
        mov ecx, dword ptr [esp + 0x2c]
        mov edx, dword ptr [esp + 0x28]
        sub esp, 0xc
        mov eax, esp
        push edx
        push ebx
        mov dword ptr [eax], ecx
        mov dword ptr [eax + 0x4], edi
        mov dword ptr [eax + 0x8], ebp
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x10
        ret
    }
}
RE_HOOK(0x509a10, c2m1_ss2b_on_message_509a10, "83 ec 10 53 8b 5c 24 18");

// Nachrichtenempfänger der Windmühle (Tabelleneintrag 0x83): 1 lädt Export/Pows/windmill.pow, legt das Objekt an
// (Ereignis 0x500a00, Animation mit Zufallsphase) und einen Timer; 2 löscht den Timer; 8 dreht das Rad nach Wind
// (0x4f12e0, sin/cos, Geschwindigkeit 0x540300).
// Danach weiter an 0x538140, Rückgabe dessen Ergebnis (EAX).
// Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call
// über Zeiger).
// FUNCTION: STTA 0x500a20
__declspec(naked) int __cdecl windmill_on_message_500a20(void* /*obj*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                         int* /*a5*/) {
    __asm {
        sub esp, 0x28
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x38]
        mov ebp, dword ptr [esp + 0x44]
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x40]
        dec eax
        jz L_500adc
        dec eax
        jz L_500abc
        sub eax, 0x6
        jnz L_500bf0
        lea ecx, dword ptr [esp + 0xc]
        lea edx, dword ptr [esp + 0x38]
        push ecx
        push edx
        call dword ptr [globals_5b82b4_get]
        mov eax, dword ptr [esi]
        add esp, 0x4
        mov dword ptr [eax + 0x24], 0x0
        mov ecx, dword ptr [esi]
        mov dword ptr [ecx + 0x28], 0x0
        fld dword ptr [esp + 0x3c]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp]
        call dword ptr [fpu_sin]
        mov edx, dword ptr [esi]
        fstp dword ptr [edx + 0x2c]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp]
        call dword ptr [fpu_cos]
        mov eax, dword ptr [esi]
        fstp dword ptr [eax + 0x30]
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c33c]
        mov ecx, dword ptr [esi]
        fstp dword ptr [esp]
        push 0x0
        push ecx
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        jmp L_500bf0
    L_500abc:
        mov eax, dword ptr [esi + 0x4]
        test eax, eax
        jz L_500bf0
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x4], 0x0
        jmp L_500bf0
    L_500adc:
        mov edx, ebp
        push 0x3f800000
        mov dword ptr [esp + 0x24], 0x0
        mov dword ptr [esp + 0x28], 0x0
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x2c], 0x3f800000
        mov dword ptr [esp + 0x18], eax
        lea eax, dword ptr [esp + 0x3c]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x20], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x38], 0x3f800000
        mov dword ptr [esp + 0x24], edx
        call dword ptr [display_get]
        push eax
        push 0x587790
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov edx, dword ptr [esp + 0x48]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x14]
        push 0x0
        push ecx
        push 0x0
        push 0x0
        push edx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        lea ecx, dword ptr [esp + 0x24]
        mov dword ptr [esi], eax
        push ecx
        push 0x500a00
        push 0x0
        push 0x0
        push eax
        mov dword ptr [esp + 0x38], esi
        call dword ptr [event_insert_type_field_5421a0]
        mov eax, dword ptr [esi]
        add esp, 0x2c
        test eax, eax
        jz L_500bf0
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push 0x0
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x28], eax
        mov eax, dword ptr [esp + 0x54]
        fild dword ptr [esp + 0x28]
        lea edx, dword ptr [eax + eax*2]
        mov eax, dword ptr ds:[0x869d24]
        shl edx, 0x5
        fmul dword ptr ds:[0x55c4ac]
        mov ecx, dword ptr [edx + eax*1 + 0x2c]
        mov eax, 0xcccccccd
        mov dword ptr [esp + 0x2c], 0x0
        add esp, 0x18
        mul dword ptr [ecx + 0x1c]
        shr edx, 0x7
        mov dword ptr [esp + 0x10], edx
        mov edx, dword ptr [esi]
        fimul dword ptr [esp + 0x10]
        fstp dword ptr [esp]
        push 0x0
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        push 0x1
        push 0x0
        push 0x1
        push edi
        call dword ptr [timer_add_537610]
        add esp, 0x1c
        mov dword ptr [esi + 0x4], eax
    L_500bf0:
        mov ecx, dword ptr [esp + 0x40]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x54]
        mov eax, esp
        mov dword ptr [eax], ecx
        mov dword ptr [eax + 0x4], ebp
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x48]
        push eax
        push edi
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        add esp, 0x28
        ret
    }
}
RE_HOOK(0x500a20, windmill_on_message_500a20, "83 ec 28 55 56 57");

// Nachrichtenempfänger des Tabelleneintrags 0xde (Export/Pows/h1_wrevolverm.pow): 1 legt das Modell an, hängt es in die
// Liste owner+0x30 und per Locator an owner+0xf8, merkt das Ergebnis von 0x216; 2 gibt alle Modelle frei; 0x216 liefert
// das erste Modell, 0x241 liefert 0.
// Danach weiter an 0x538140, Rückgabe dessen Ergebnis (EAX).
// Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call
// über Zeiger).
// FUNCTION: STTA 0x413700
__declspec(naked) int __cdecl revolver_on_message_413700(void* /*obj*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                         int* /*a5*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0x24
        mov ecx, dword ptr [eax + 0x2c]
        push ebx
        mov ebx, dword ptr [esp + 0x34]
        push ebp
        mov ebp, dword ptr [esp + 0x3c]
        push esi
        mov esi, dword ptr [ecx + 0x8]
        cmp ebx, 0x216
        push edi
        ja L_4138ec
        cmp ebx, 0x216
        jz L_4138d3
        mov eax, ebx
        dec eax
        jz L_4137a3
        dec eax
        jnz L_413778
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi]
        mov ebx, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_413774
    L_413752:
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
        jnz L_413752
    L_413774:
        mov ebx, dword ptr [esp + 0x40]
    L_413778:
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x54]
        mov ecx, esp
        mov eax, dword ptr [esp + 0x48]
        push eax
        mov dword ptr [ecx], ebx
        mov dword ptr [ecx + 0x4], ebp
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
    L_4137a3:
        mov dword ptr [esi], ebp
        mov dword ptr [esi + 0x8], 0xd6
        mov ecx, dword ptr [ebp + 0xa4]
        lea edx, dword ptr [esp + 0x10]
        push ecx
        push edx
        call dword ptr [display_get]
        push eax
        push 0x561260
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x24]
        add esp, 0x10
        rep stosd
        mov eax, dword ptr [esp + 0x48]
        push 0x0
        add eax, 0x8
        mov dword ptr [esp + 0x24], 0x0
        mov dword ptr [esp + 0x28], 0x0
        mov dword ptr [esp + 0x2c], 0x0
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x18], ecx
        lea ecx, dword ptr [esp + 0x18]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x20], edx
        mov edx, dword ptr [esp + 0x18]
        mov eax, dword ptr [eax + 0x8]
        push 0x0
        mov dword ptr [esp + 0x28], eax
        push 0x0
        fld dword ptr [esp + 0x2c]
        fadd dword ptr ds:[0x55c3b4]
        push edx
        mov dword ptr [esp + 0x44], 0x3f800000
        fstp dword ptr [esp + 0x30]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        test eax, eax
        jz L_41386a
        mov dword ptr [eax + 0x8], edi
        push eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_push_back]
        add esp, 0x8
    L_41386a:
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ecx + 0xf8]
        test eax, eax
        jz L_4138b5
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
        jz L_4138b5
        test eax, eax
        jz L_4138b5
        mov eax, dword ptr [eax + 0x8]
        mov ecx, dword ptr [edi + 0x8]
        push 0x56125c
        push 0x561258
        push 0x0
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_attach_by_locator_541c60]
        add esp, 0x18
    L_4138b5:
        mov edx, dword ptr [esp + 0x38]
        push 0x0
        push 0x0
        push 0x216
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x4], eax
        jmp L_413778
    L_4138d3:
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
        add esp, 0x24
        ret
    L_4138ec:
        cmp ebx, 0x241
        jz L_4138f9
        jmp L_413778
    L_4138f9:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x24
        ret
    }
}
RE_HOOK(0x413700, revolver_on_message_413700, "8b 44 24 04 83 ec 24");

// Zeichenrückruf: erst 0x404040, Überblendung nach node+8 (+0x10/+0x14, 0x404100); ohne 0x5d2230 Text 'Version
// expired'; bei 0x5b1bb8 == 1 Sound-Debug (0x4f5440); bei 0x5b1bb4 == 1 FPS, Treiberzeilen, SOUND_MEM und SCHED.
// Rückgabe 1. Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur
// DS-Präfix und call über Zeiger).
// FUNCTION: STTA 0x403e30
__declspec(naked) int __cdecl debug_overlay_draw_403e30(int /*target*/, int /*a2*/, void* /*node*/) {
    __asm {
        mov eax, dword ptr [esp + 0xc]
        push ebx
        mov ebx, dword ptr [esp + 0x8]
        push esi
        mov esi, dword ptr [eax + 0x8]
        push eax
        mov eax, dword ptr [esp + 0x14]
        push eax
        push ebx
        call dword ptr [msg_35fff_404040]
        mov eax, dword ptr [esi + 0x14]
        add esp, 0xc
        dec eax
        jz L_403e60
        dec eax
        jnz L_403e94
        mov ecx, dword ptr [esi + 0x10]
        push 0x3f800000
        push ecx
        jmp L_403e69
    L_403e60:
        mov edx, dword ptr [esi + 0x10]
        push 0x3f800000
        push edx
    L_403e69:
        fld dword ptr ds:[0x55c30c]
        fsub dword ptr [esi + 0x28]
        fmul dword ptr ds:[0x55c314]
        call dword ptr [__ftol]
        and eax, 0xff
        shl eax, 0x18
        or eax, 0xffffff
        push eax
        push ebx
        call dword ptr [view_call_53a900_404100]
        add esp, 0x10
    L_403e94:
        mov eax, dword ptr ds:[0x5d2230]
        test eax, eax
        jnz L_403ee8
        push 0xffff0000
        push 0x3f800000
        call dword ptr [display_get]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        push ecx
        fstp dword ptr [esp]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        push ecx
        fstp dword ptr [esp]
        push 0x560b50
        call dword ptr [va_format]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push ebx
        call dword ptr [string_draw_minus_scaled_width_5386e0]
        add esp, 0x1c
    L_403ee8:
        mov eax, dword ptr ds:[0x5b1bb8]
        mov esi, 0x1
        cmp eax, esi
        jnz L_403eff
        push ebx
        call dword ptr [sound_debug_draw_4f5440]
        add esp, 0x4
    L_403eff:
        cmp dword ptr ds:[0x5b1bb4], esi
        jnz L_404034
        push ebp
        push edi
        push 0x0
        call dword ptr [font_get_402d70]
        add esp, 0x4
        mov esi, eax
        call dword ptr [renderer_table]
        call dword ptr [eax + 0xfc]
        push -0x1
        push 0x3f800000
        push 0x41a00000
        push 0x0
        mov ebp, eax
        call dword ptr [fps_get]
        call dword ptr [__ftol]
        push eax
        push 0x560b44
        call dword ptr [va_format]
        add esp, 0x8
        push eax
        push esi
        push ebx
        call dword ptr [string_draw_5386a0]
        fild dword ptr [esi]
        add ebp, 0x10c
        push ebp
        fadd dword ptr ds:[0x55c310]
        fstp dword ptr [esp + 0x3c]
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x20
        test edi, edi
        jz L_403fa8
    L_403f75:
        mov eax, dword ptr [esp + 0x1c]
        push -0x1
        push 0x3f800000
        push eax
        lea ecx, dword ptr [edi + 0x8]
        push 0x0
        push ecx
        push esi
        push ebx
        call dword ptr [string_draw_with_shadow_538780]
        push edi
        push ebp
        call dword ptr [list_next]
        fild dword ptr [esi]
        mov edi, eax
        add esp, 0x24
        test edi, edi
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x1c]
        jnz L_403f75
    L_403fa8:
        fild dword ptr [esi]
        lea edx, dword ptr [esp + 0x18]
        lea eax, dword ptr [esp + 0x14]
        push edx
        push eax
        fadd dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x24]
        call dword ptr [sound_memory_stats]
        mov ecx, dword ptr [esp + 0x24]
        mov edx, dword ptr [esp + 0x20]
        mov eax, dword ptr [esp + 0x1c]
        add esp, 0x8
        push -0x1
        push 0x3f800000
        push ecx
        push 0x0
        push edx
        push eax
        push 0x560b28
        call dword ptr [va_format]
        add esp, 0xc
        push eax
        push esi
        push ebx
        call dword ptr [string_draw_5386a0]
        fild dword ptr [esi]
        add esp, 0x1c
        fadd dword ptr [esp + 0x1c]
        push -0x1
        push 0x3f800000
        fstp dword ptr [esp + 0x24]
        mov ecx, dword ptr [esp + 0x24]
        push ecx
        push 0x0
        call dword ptr [global_5bcaf8_get]
        push eax
        push 0x560b18
        call dword ptr [va_format]
        add esp, 0x8
        push eax
        push esi
        push ebx
        call dword ptr [string_draw_5386a0]
        add esp, 0x1c
        mov eax, 0x1
        pop edi
        pop ebp
        pop esi
        pop ebx
        ret
    L_404034:
        mov eax, esi
        pop esi
        pop ebx
        ret
    }
}
RE_HOOK(0x403e30, debug_overlay_draw_403e30, "8b 44 24 0c 53 8b 5c 24 08");

// Nachrichtenempfänger des Tabelleneintrags 0xdb: 0x23f Abstandstest a4 gegen owner+0xf8 (1 oder 4), 0x245 liefert
// 0xd6, 0x216/0x241/0x24f liefern 0; 1 merkt a4; 0x23b Richtung zur Einheit, 0x4a5280 und Effekt über 0x538f00. Danach
// weiter an 0x538140, Rückgabe dessen Ergebnis (EAX). Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen
// die Exe verglichen; abweichend nur DS-Präfix und call über Zeiger).
// FUNCTION: STTA 0x466ef0
__declspec(naked) int __cdecl entry_db_on_message_466ef0(void* /*obj*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                         int* /*a5*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0x28
        mov ecx, dword ptr [eax + 0x2c]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x3c]
        mov ebx, dword ptr [ecx + 0x8]
        push esi
        cmp ebp, 0x23f
        push edi
        ja L_4670a2
        jz L_467033
        mov eax, ebp
        dec eax
        jz L_467028
        sub eax, 0x215
        jz L_4670f1
        sub eax, 0x25
        jnz L_4670b5
        mov edx, dword ptr [esp + 0x48]
        push edx
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_4670b5
        mov eax, dword ptr [ebx]
        lea esi, dword ptr [edi + 0x20]
        mov ecx, dword ptr [eax + 0xf8]
        fld dword ptr [esi]
        fsub dword ptr [ecx + 0x20]
        lea ecx, dword ptr [esp + 0x10]
        push ecx
        fstp dword ptr [esp + 0x14]
        mov edx, dword ptr [eax + 0xf8]
        fld dword ptr [edi + 0x24]
        fsub dword ptr [edx + 0x24]
        fstp dword ptr [esp + 0x18]
        mov eax, dword ptr [eax + 0xf8]
        fld dword ptr [edi + 0x28]
        fsub dword ptr [eax + 0x28]
        fstp dword ptr [esp + 0x1c]
        call dword ptr [vec3_normalize_53ca50]
        lea edx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x1c], 0x3e99999a
        fstp st
        push edx
        call dword ptr [vec3_normalize_53ca50]
        mov ecx, dword ptr [ebx]
        lea eax, dword ptr [esp + 0x18]
        push 0x0
        push eax
        push esi
        push 0x0
        push edi
        push ecx
        fstp st
        call dword ptr [fn_4a5280]
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x50], 0x0
        mov edx, dword ptr [esi]
        mov dword ptr [esp + 0x3c], edx
        mov eax, dword ptr [esi + 0x4]
        mov dword ptr [esp + 0x40], eax
        mov ecx, dword ptr [esi + 0x8]
        add esp, 0x20
        mov dword ptr [esp + 0x24], ecx
        fld dword ptr [esp + 0x24]
        fadd dword ptr ds:[0x55c354]
        push 0x180888
        push 0x0
        push 0x3f800000
        push 0x40400000
        lea edx, dword ptr [esp + 0x2c]
        push 0x40400000
        fstp dword ptr [esp + 0x38]
        push edx
        push 0x19
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        jmp L_4670b5
    L_467028:
        mov eax, dword ptr [esp + 0x48]
        mov dword ptr [ebx], eax
        jmp L_4670b5
    L_467033:
        mov ebx, dword ptr [ebx]
        mov ecx, dword ptr [esp + 0x48]
        mov eax, dword ptr [ebx + 0xf8]
        fld dword ptr [ecx + 0x20]
        fsub dword ptr [eax + 0x20]
        fld dword ptr [ecx + 0x24]
        fsub dword ptr [eax + 0x24]
        fld dword ptr [ecx + 0x28]
        fsub dword ptr [eax + 0x28]
        fld dword ptr [ebx + 0xa4]
        fadd dword ptr [ebx + 0x88]
        fadd dword ptr [ecx + 0xa4]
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
        jz L_467095
        mov eax, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_467095:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4670a2:
        mov eax, ebp
        sub eax, 0x241
        jz L_4670f1
        sub eax, 0x4
        jz L_4670e4
        sub eax, 0xa
        jz L_4670f1
    L_4670b5:
        mov edx, dword ptr [esp + 0x48]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x58]
        mov ecx, esp
        mov dword ptr [ecx], ebp
        mov dword ptr [ecx + 0x4], edx
        mov edx, dword ptr [esp + 0x48]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x4c]
        push ecx
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4670e4:
        mov eax, 0xd6
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4670f1:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x28
        ret
    }
}
RE_HOOK(0x466ef0, entry_db_on_message_466ef0, "8b 44 24 04 83 ec 28");

// Zeichenrückruf des Raster-Objekts (0x481610, sortierter Eintrag 1): je Zelle mit Wert != 9 ein Quad,
// Texturkoordinaten aus den beiden Halbbytes des Werts, über Treiberfunktion +0xd4; danach 0x481ad0. Rückgabe 1. Als
// naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call
// über Zeiger).
// FUNCTION: STTA 0x481830
__declspec(naked) int __cdecl grid_object_draw_cells_481830(void* /*entry*/, void* /*view*/) {
    __asm {
        sub esp, 0x98
        mov eax, dword ptr [esp + 0x9c]
        push ebx
        push esi
        xor ebx, ebx
        mov ecx, dword ptr [eax + 0x54]
        mov dword ptr [esp + 0x1c], ebx
        mov esi, dword ptr [ecx + 0x8]
        cmp dword ptr [esi + 0x14], ebx
        jle L_481a25
        push ebp
        mov ebp, dword ptr [esp + 0xac]
        push edi
        mov dword ptr [esp + 0x28], ebx
    L_481861:
        mov eax, dword ptr [esi + 0x2c]
        xor edi, edi
        cmp dword ptr [ebx + eax*1], edi
        jle L_481a08
        mov dword ptr [esp + 0x18], edi
    L_481873:
        mov edx, dword ptr [ebx + eax*1 + 0x4]
        mov al, byte ptr [edx + edi*1]
        cmp al, 0x9
        jz L_4819ee
        mov cl, al
        mov dword ptr [esp + 0x48], 0xbf800000
        and cl, 0xf
        mov dword ptr [esp + 0x64], 0xbf800000
        movsx edx, cl
        sar al, 0x4
        mov dword ptr [esp + 0x10], edx
        and al, 0xf
        fild dword ptr [esp + 0x10]
        movsx eax, al
        fmul dword ptr ds:[0x55c780]
        mov dword ptr [esp + 0x10], eax
        mov dword ptr [esp + 0x80], 0xbf800000
        fild dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x9c], 0xbf800000
        push 0x0
        push 0x0
        fmul dword ptr ds:[0x55c780]
        fst dword ptr [esp + 0x3c]
        fld st(1)
        fadd dword ptr ds:[0x55c780]
        fstp dword ptr [esp + 0x28]
        fld st
        fadd dword ptr ds:[0x55c780]
        fstp dword ptr [esp + 0x38]
        fild dword ptr [esp + 0x20]
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [esp + 0x74], eax
        mov eax, dword ptr [esp + 0x28]
        fsub dword ptr [ebp + 0x14]
        mov dword ptr [esp + 0x8c], eax
        fstp dword ptr [esp + 0x24]
        fild dword ptr [esp + 0x30]
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x48], ecx
        mov dword ptr [esp + 0x64], ecx
        fsub dword ptr [ebp + 0x18]
        mov ecx, dword ptr [esp + 0x38]
        mov dword ptr [esp + 0x90], ecx
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0xa8], ecx
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x24]
        fadd dword ptr ds:[0x55c380]
        mov edx, dword ptr [esp + 0x1c]
        mov ecx, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x4c], edx
        mov dword ptr [esp + 0xa0], ecx
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr ds:[0x55c380]
        fstp dword ptr [esp + 0x34]
        mov edx, dword ptr [esp + 0x34]
        mov eax, dword ptr [esp + 0x34]
        fld st(1)
        mov dword ptr [esp + 0x68], edx
        mov edx, dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x54]
        mov dword ptr [esp + 0x80], edx
        mov edx, dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x58]
        mov dword ptr [esp + 0x84], eax
        mov eax, dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x70]
        mov dword ptr [esp + 0xac], edx
        mov dword ptr [esp + 0x9c], eax
        mov edx, dword ptr [esi + 0x20]
        mov dword ptr [esp + 0x44], edx
        mov eax, dword ptr [esi + 0x20]
        mov dword ptr [esp + 0x60], eax
        mov ecx, dword ptr [esi + 0x20]
        mov dword ptr [esp + 0x7c], ecx
        mov edx, dword ptr [esi + 0x20]
        mov dword ptr [esp + 0x98], edx
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0x74]
        mov edx, dword ptr [ecx + 0x8]
        mov ecx, dword ptr [esi + 0x28]
        push ecx
        push 0x1
        lea ecx, dword ptr [esp + 0x48]
        push 0x4
        push ecx
        push eax
        call dword ptr [edx + 0xd4]
        add esp, 0x1c
    L_4819ee:
        mov eax, dword ptr [esi + 0x2c]
        mov edx, dword ptr [esp + 0x18]
        inc edi
        add edx, 0x8
        mov ecx, dword ptr [ebx + eax*1]
        mov dword ptr [esp + 0x18], edx
        cmp edi, ecx
        jl L_481873
    L_481a08:
        mov eax, dword ptr [esp + 0x24]
        mov ecx, dword ptr [esi + 0x14]
        inc eax
        add ebx, 0x8
        cmp eax, ecx
        mov dword ptr [esp + 0x24], eax
        mov dword ptr [esp + 0x28], ebx
        jl L_481861
        pop edi
        pop ebp
    L_481a25:
        push esi
        call dword ptr [table_clear_481ad0]
        add esp, 0x4
        mov eax, 0x1
        pop esi
        pop ebx
        add esp, 0x98
        ret
    }
}
RE_HOOK(0x481830, grid_object_draw_cells_481830, "81 ec 98 00 00 00");

// Zeichenrückruf: 0x51d490, Hintergrund, Symbole (0x521840), Texte 0x41f/0x420 und Zähler '%d/%d' (0x4b0590), bei
// node+0x1810 == 1 und 0x47a590 == 1 eine zweite Ebene. Rückgabe 1.
// Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call
// über Zeiger).
// FUNCTION: STTA 0x5213a0
__declspec(naked) int __cdecl ui_draw_slot_panel_5213a0(void* /*target*/, void* /*a2*/, void* /*node*/) {
    __asm {
        mov eax, dword ptr [esp + 0xc]
        mov edx, dword ptr [esp + 0x8]
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [eax + 0x8]
        push edi
        mov edi, dword ptr [esp + 0x14]
        mov ecx, dword ptr [esi]
        push eax
        push edx
        push edi
        mov ebx, dword ptr [ecx + 0x10]
        call dword ptr [send_35fff_table560990_7_51d490]
        mov eax, dword ptr [ebx + 0xc]
        push 0x40000000
        mov eax, dword ptr [eax + 0x44]
        fild dword ptr [eax + 0x4c]
        fsubr dword ptr ds:[0x55c960]
        fstp dword ptr [esp + 0x28]
        fild dword ptr [eax + 0x50]
        mov edx, dword ptr [esp + 0x28]
        fsubr dword ptr ds:[0x55c964]
        fstp dword ptr [esp + 0x2c]
        mov ecx, dword ptr [esp + 0x2c]
        push ecx
        push edx
        push eax
        push edi
        call dword ptr [list58_call_53a780_53b030]
        mov eax, dword ptr [esi + 0x18]
        push -0x1
        push eax
        push edi
        call dword ptr [input_dispatch_833_all_4054b0]
        push esi
        push edi
        call dword ptr [draw_slot_icons_521840]
        mov ecx, dword ptr [ebx + 0xc]
        push 0x190
        push 0x0
        mov edx, dword ptr [ecx + 0x44]
        push edx
        call dword ptr [list_58_find_next_by_key_539f20]
        add esp, 0x40
        mov ebp, eax
        push 0x41f
        call dword ptr [locale_get_string]
        fild dword ptr [ebp + 0x10]
        add esp, 0x4
        fadd dword ptr [esp + 0x1c]
        push 0xffcfe1ff
        push 0x3f800000
        push ecx
        fstp dword ptr [esp]
        fild dword ptr [ebp + 0x14]
        push ecx
        fiadd dword ptr [ebp + 0xc]
        fadd dword ptr [esp + 0x28]
        fstp dword ptr [esp]
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push edi
        call dword ptr [string_draw_minus_width_shadow_538860]
        mov eax, dword ptr [ebx + 0xc]
        push 0x3e8
        push 0x0
        mov ecx, dword ptr [eax + 0x44]
        push ecx
        call dword ptr [list_58_find_next_by_key_539f20]
        push 0x420
        mov ebp, eax
        call dword ptr [locale_get_string]
        fild dword ptr [ebp + 0x10]
        add esp, 0x2c
        mov ecx, eax
        fadd dword ptr [esp + 0x1c]
        push 0xff3b3b3b
        push 0x3f800000
        push ecx
        mov eax, dword ptr [ebp + 0x14]
        fstp dword ptr [esp]
        cdq
        sub eax, edx
        push ecx
        sar eax, 0x1
        mov dword ptr [esp + 0x24], eax
        fild dword ptr [esp + 0x24]
        fiadd dword ptr [ebp + 0xc]
        fadd dword ptr [esp + 0x28]
        fstp dword ptr [esp]
        push ecx
        push 0x2
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        push edi
        call dword ptr [string_draw_minus_scaled_width_5386e0]
        mov edx, dword ptr [ebx + 0xc]
        push 0x2
        push 0x0
        mov eax, dword ptr [edx + 0x44]
        push eax
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, dword ptr [esi + 0xd90]
        mov ebp, eax
        mov eax, dword ptr [esi]
        mov edx, dword ptr [ecx + 0x90]
        mov ecx, dword ptr [eax + 0x18]
        mov dword ptr [esp + 0x3c], edx
        push ecx
        call dword ptr [count_used_table1f4_4b0590]
        mov ecx, dword ptr [esp + 0x40]
        add esp, 0x2c
        xor edx, edx
        cmp eax, ecx
        setle dl
        dec edx
        fild dword ptr [ebp + 0x10]
        and edx, 0x2f1e01
        add edx, 0xffcfe1ff
        fadd dword ptr [esp + 0x1c]
        mov eax, edx
        push eax
        mov eax, dword ptr [ebp + 0x14]
        cdq
        push 0x3f800000
        sub eax, edx
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        mov dword ptr [esp + 0x20], eax
        mov eax, dword ptr [esi]
        fild dword ptr [esp + 0x20]
        push ecx
        fiadd dword ptr [ebp + 0xc]
        fadd dword ptr [esp + 0x28]
        fstp dword ptr [esp]
        push ecx
        mov ecx, dword ptr [eax + 0x18]
        push ecx
        call dword ptr [count_used_table1f4_4b0590]
        add esp, 0x4
        push eax
        push 0x58b2e0
        call dword ptr [va_format]
        add esp, 0xc
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push edi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        mov edx, dword ptr [esi]
        add esp, 0x1c
        cmp dword ptr [edx + 0x1810], 0x1
        jnz L_5215ae
        call dword ptr [counters_differ_47a590]
        cmp eax, 0x1
        jnz L_5215ae
        call dword ptr [renderer_table]
        mov esi, eax
        call dword ptr [display_get]
        push eax
        call dword ptr [esi + 0x40]
        mov eax, dword ptr [esp + 0x20]
        mov edx, dword ptr [ebx + 0xc]
        mov ecx, dword ptr [esp + 0x1c]
        push 0x3f99999a
        push eax
        mov eax, dword ptr [edx + 0x90]
        push ecx
        push eax
        push edi
        call dword ptr [list58_call_53a780_53b030]
        add esp, 0x18
    L_5215ae:
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        ret
    }
}
RE_HOOK(0x5213a0, ui_draw_slot_panel_5213a0, "8b 44 24 0c 8b 54 24 08");

// Nachrichtenempfänger C2M5SS5 (Tabelleneintrag 0x57): 1 merkt obj in 0x5bb168, löst die Tabelle 0x588ce0 auf, setzt
// Bishop (st+0x10, Meldung 0x13), Logzeile mit Position; 2 löscht 0x5bb168; 0xc13 meldet 0x27f, löst Bishop vom
// Eintrag, reiht Nachricht 2 ein; 0xc14 Art 0: Einheitenmodus aus a5[6]. Danach weiter an 0x538140, Rückgabe dessen
// Ergebnis (EAX). Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur
// DS-Präfix und call über Zeiger).
// FUNCTION: STTA 0x5079d0
__declspec(naked) int __cdecl c2m5_ss5_on_message_5079d0(void* /*obj*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                         int* /*a5*/) {
    __asm {
        sub esp, 0x54
        push ebx
        mov ebx, dword ptr [esp + 0x5c]
        push ebp
        mov ebp, dword ptr [esp + 0x6c]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x70]
        mov esi, dword ptr [eax + 0x8]
        cmp edi, 0xc13
        ja L_507b2d
        cmp edi, 0xc13
        jz L_507ae0
        mov eax, edi
        dec eax
        jz L_507a29
        dec eax
        jnz L_507bc3
        push 0x588d1c
        mov dword ptr ds:[0x5bb168], 0x0
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_507bc3
    L_507a29:
        mov ecx, dword ptr [esp + 0x78]
        mov dword ptr ds:[0x5bb168], ebx
        mov dword ptr [esi + 0x8], ebp
        push 0x1
        mov edx, dword ptr [ecx]
        push 0x588ce0
        push ebp
        mov dword ptr [esi + 0xc], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov edx, dword ptr [ebx + 0x14]
        lea eax, dword ptr [esp + 0x1c]
        lea ecx, dword ptr [esp + 0x74]
        push eax
        push ecx
        push edx
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov eax, dword ptr [esi + 0x8]
        push 0x571948
        push eax
        call dword ptr [table_entry_by_name_51bb70]
        mov ecx, dword ptr [esp + 0x88]
        mov edi, eax
        push ecx
        call dword ptr [send_11a_49ad60]
        mov edx, dword ptr [esi + 0xc]
        mov dword ptr [esi + 0x10], eax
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
        mov edx, dword ptr [esi + 0x10]
        mov dword ptr [edi + 0x90], edx
        mov esi, dword ptr [esi + 0x10]
        fld dword ptr [esi + 0x28]
        fstp qword ptr [esp + 0x10]
        fld dword ptr [esi + 0x24]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [esi + 0x20]
        fstp qword ptr [esp]
        push 0x588cf4
        call dword ptr [bt_log]
        mov edi, dword ptr [esp + 0x8c]
        add esp, 0x1c
        jmp L_507bc3
    L_507ae0:
        mov eax, dword ptr [esi + 0x10]
        push 0x0
        push 0x0
        push 0x27f
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x8]
        push 0x571948
        push edx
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
        add esp, 0x28
        jmp L_507bc3
    L_507b2d:
        cmp edi, 0xc14
        jnz L_507bc3
        mov eax, dword ptr [esp + 0x78]
        mov ecx, dword ptr [eax + 0xc]
        test ecx, ecx
        jnz L_507bb2
        mov eax, dword ptr [eax + 0x18]
        lea ecx, dword ptr [esp + 0x3c]
        lea edx, dword ptr [esp + 0x14]
        push ecx
        push edx
        push 0x56c64c
        push eax
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x10
        cmp eax, 0x2
        jnz L_507ba1
        lea ecx, dword ptr [esp + 0x14]
        push ecx
        call dword ptr [state_name_index_427880]
        lea edx, dword ptr [esp + 0x40]
        mov esi, eax
        push edx
        call dword ptr [anim_name_index_427990]
        add esp, 0x8
        test esi, esi
        jl L_507ba1
        test eax, eax
        jl L_507ba1
        push eax
        mov eax, dword ptr [ebp + 0x90]
        push esi
        push 0x27e
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_507ba1:
        push 0x587940
        call dword ptr [bt_log]
        mov eax, dword ptr [esp + 0x7c]
        add esp, 0x4
    L_507bb2:
        mov edx, dword ptr [eax + 0x18]
        push edx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_507bc3:
        mov edx, dword ptr [esp + 0x6c]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x84]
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
        add esp, 0x54
        ret
    }
}
RE_HOOK(0x5079d0, c2m5_ss5_on_message_5079d0, "83 ec 54 53 8b 5c 24 5c");

// Nachrichtenempfänger C2M5SS6 (Tabelleneintrag 0x58), wie 0x5079d0 mit 0x5bb16c und der Tabelle 0x588d30.
// Danach weiter an 0x538140, Rückgabe dessen Ergebnis (EAX).
// Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call
// über Zeiger).
// FUNCTION: STTA 0x507c60
__declspec(naked) int __cdecl c2m5_ss6_on_message_507c60(void* /*obj*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                         int* /*a5*/) {
    __asm {
        sub esp, 0x54
        push ebx
        mov ebx, dword ptr [esp + 0x5c]
        push ebp
        mov ebp, dword ptr [esp + 0x6c]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x70]
        mov esi, dword ptr [eax + 0x8]
        cmp edi, 0xc13
        ja L_507dbd
        cmp edi, 0xc13
        jz L_507d70
        mov eax, edi
        dec eax
        jz L_507cb9
        dec eax
        jnz L_507e53
        push 0x588d6c
        mov dword ptr ds:[0x5bb16c], 0x0
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_507e53
    L_507cb9:
        mov ecx, dword ptr [esp + 0x78]
        mov dword ptr ds:[0x5bb16c], ebx
        mov dword ptr [esi + 0x8], ebp
        push 0x1
        mov edx, dword ptr [ecx]
        push 0x588d30
        push ebp
        mov dword ptr [esi + 0xc], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov edx, dword ptr [ebx + 0x14]
        lea eax, dword ptr [esp + 0x1c]
        lea ecx, dword ptr [esp + 0x74]
        push eax
        push ecx
        push edx
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov eax, dword ptr [esi + 0x8]
        push 0x571948
        push eax
        call dword ptr [table_entry_by_name_51bb70]
        mov ecx, dword ptr [esp + 0x88]
        mov edi, eax
        push ecx
        call dword ptr [send_11a_49ad60]
        mov edx, dword ptr [esi + 0xc]
        mov dword ptr [esi + 0x10], eax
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
        mov edx, dword ptr [esi + 0x10]
        mov dword ptr [edi + 0x90], edx
        mov esi, dword ptr [esi + 0x10]
        fld dword ptr [esi + 0x28]
        fstp qword ptr [esp + 0x10]
        fld dword ptr [esi + 0x24]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [esi + 0x20]
        fstp qword ptr [esp]
        push 0x588d44
        call dword ptr [bt_log]
        mov edi, dword ptr [esp + 0x8c]
        add esp, 0x1c
        jmp L_507e53
    L_507d70:
        mov eax, dword ptr [esi + 0x10]
        push 0x0
        push 0x0
        push 0x27f
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x8]
        push 0x571948
        push edx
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
        add esp, 0x28
        jmp L_507e53
    L_507dbd:
        cmp edi, 0xc14
        jnz L_507e53
        mov eax, dword ptr [esp + 0x78]
        mov ecx, dword ptr [eax + 0xc]
        test ecx, ecx
        jnz L_507e42
        mov eax, dword ptr [eax + 0x18]
        lea ecx, dword ptr [esp + 0x3c]
        lea edx, dword ptr [esp + 0x14]
        push ecx
        push edx
        push 0x56c64c
        push eax
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x10
        cmp eax, 0x2
        jnz L_507e31
        lea ecx, dword ptr [esp + 0x14]
        push ecx
        call dword ptr [state_name_index_427880]
        lea edx, dword ptr [esp + 0x40]
        mov esi, eax
        push edx
        call dword ptr [anim_name_index_427990]
        add esp, 0x8
        test esi, esi
        jl L_507e31
        test eax, eax
        jl L_507e31
        push eax
        mov eax, dword ptr [ebp + 0x90]
        push esi
        push 0x27e
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_507e31:
        push 0x587940
        call dword ptr [bt_log]
        mov eax, dword ptr [esp + 0x7c]
        add esp, 0x4
    L_507e42:
        mov edx, dword ptr [eax + 0x18]
        push edx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_507e53:
        mov edx, dword ptr [esp + 0x6c]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x84]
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
        add esp, 0x54
        ret
    }
}
RE_HOOK(0x507c60, c2m5_ss6_on_message_507c60, "83 ec 54 53 8b 5c 24 5c");

// Zeichenrückruf: Fortschritt node+0x22c / node+0x228 als skaliertes Quad (0x53abe0), Hintergrund (0x53b090) und die
// Texte node+0x20 und node+0x120 ('%s', Farbe node+0x220). Rückgabe 1.
// Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call
// über Zeiger).
// FUNCTION: STTA 0x52c760
__declspec(naked) int __cdecl ui_draw_progress_panel_52c760(void* /*target*/, void* /*a2*/, void* /*node*/) {
    __asm {
        sub esp, 0x44
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x5c]
        push edi
        mov ebx, dword ptr [esi + 0x8]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c6f0]
        fstp dword ptr [esp + 0x60]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x14]
        mov eax, dword ptr [ebx + 0x10]
        mov ecx, dword ptr [ebx + 0x224]
        fmul dword ptr ds:[0x55c968]
        mov eax, dword ptr [eax + 0xc]
        mov edi, dword ptr [eax + ecx*4]
        mov edx, dword ptr [eax + 0xc]
        mov eax, dword ptr [ebx + 0x228]
        mov dword ptr [esp + 0x1c], edi
        fstp dword ptr [esp + 0x10]
        test eax, eax
        mov dword ptr [esp + 0x18], edx
        mov dword ptr [esp + 0x14], eax
        jz L_52c7ca
        fild dword ptr [ebx + 0x22c]
        fidiv dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x14]
        jmp L_52c7d2
    L_52c7ca:
        mov dword ptr [esp + 0x14], 0x0
    L_52c7d2:
        mov eax, dword ptr [esp + 0x5c]
        mov ebp, dword ptr [esp + 0x58]
        push esi
        push eax
        push ebp
        call dword ptr [send_35fff_table560990_7_51d490]
        push 0x3f800000
        push 0x0
        push 0xff000000
        push ebp
        call dword ptr [view_call_53a900_404100]
        call dword ptr [renderer_table]
        mov esi, eax
        call dword ptr [display_get]
        push eax
        call dword ptr [esi + 0x40]
        mov ecx, dword ptr [esp + 0x30]
        mov edx, dword ptr [esp + 0x80]
        push ecx
        push edx
        push 0x3f800000
        push 0x0
        push 0x0
        push edi
        push ebp
        call dword ptr [list58_call_53ad60_scaled_53b090]
        mov eax, dword ptr [esp + 0x54]
        push 0x0
        push 0x0
        push eax
        call dword ptr [list_58_find_next_by_key_539f20]
        add esp, 0x48
        mov esi, eax
        push 0x3
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        add esp, 0xc
        mov dword ptr [esp + 0x5c], eax
        test eax, eax
        jz L_52c8a2
        mov ecx, 0xd
        lea edi, dword ptr [esp + 0x20]
        rep movsd
        fild dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x60]
        call dword ptr [__ftol]
        mov ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x34], eax
        mov eax, dword ptr [esp + 0x5c]
        push 0x3f800000
        push ecx
        push -0x1
        fild dword ptr [eax + 0x10]
        push 0x3f800000
        push ecx
        lea edx, dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x24]
        fstp dword ptr [esp]
        fild dword ptr [eax + 0xc]
        push ecx
        fmul dword ptr [esp + 0x78]
        fstp dword ptr [esp]
        push edx
        push ebp
        call dword ptr [quad_submit_scaled_53abe0]
        mov edi, dword ptr [esp + 0x3c]
        add esp, 0x20
    L_52c8a2:
        call dword ptr [renderer_table]
        mov esi, eax
        call dword ptr [display_get]
        push eax
        call dword ptr [esi + 0x40]
        push 0x1
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        add esp, 0x10
        test eax, eax
        jz L_52c911
        fild dword ptr [eax + 0x10]
        mov ecx, dword ptr [ebx + 0x220]
        lea edx, dword ptr [ebx + 0x20]
        push ecx
        push 0x3f800000
        fmul dword ptr [esp + 0x18]
        push ecx
        fstp dword ptr [esp]
        fild dword ptr [eax + 0x14]
        push ecx
        fmul dword ptr ds:[0x55c308]
        fild dword ptr [eax + 0xc]
        faddp st(1), st
        fmul dword ptr [esp + 0x70]
        fstp dword ptr [esp]
        push edx
        push 0x56477c
        call dword ptr [va_format]
        add esp, 0x8
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push ebp
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        add esp, 0x1c
    L_52c911:
        mov eax, dword ptr [esp + 0x18]
        push 0x2
        push 0x0
        push eax
        call dword ptr [list_58_find_next_by_key_539f20]
        add esp, 0xc
        test eax, eax
        jz L_52c977
        fild dword ptr [eax + 0x10]
        mov ecx, dword ptr [ebx + 0x220]
        add ebx, 0x120
        push ecx
        push 0x3f800000
        fmul dword ptr [esp + 0x18]
        push ecx
        fstp dword ptr [esp]
        fild dword ptr [eax + 0x14]
        push ecx
        fmul dword ptr ds:[0x55c308]
        fild dword ptr [eax + 0xc]
        faddp st(1), st
        fmul dword ptr [esp + 0x70]
        fstp dword ptr [esp]
        push ebx
        push 0x56477c
        call dword ptr [va_format]
        add esp, 0x8
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push ebp
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        add esp, 0x1c
    L_52c977:
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0x44
        ret
    }
}
RE_HOOK(0x52c760, ui_draw_progress_panel_52c760, "83 ec 44 53 55 56");

// Nachrichtenempfänger C3M6SS5 (Tabelleneintrag 0x6f): 1 merkt obj in 0x5bb17c, Tabelle 0x589d00 (Salute), Timer,
// Meldung 0x17 an alle Einheiten aus 0x49adc0; 8 einmalig 0x49ac20 und Marschbefehl 0x266; 2 Timer löschen;
// 0xc13 Nachricht 2; 0xc14 Art 0 Salute-Animation (0x27e), Art 1 Meldung 0x93b.
// Danach weiter an 0x538140, Rückgabe dessen Ergebnis (EAX).
// Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call
// über Zeiger).
// FUNCTION: STTA 0x50d110
__declspec(naked) int __cdecl c3m6_ss5_on_message_50d110(void* /*obj*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                         int* /*a5*/) {
    __asm {
        sub esp, 0x10
        push ebx
        mov ebx, dword ptr [esp + 0x18]
        push ebp
        mov ebp, dword ptr [esp + 0x24]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        cmp ebp, 0x8
        push edi
        mov esi, dword ptr [eax + 0x8]
        ja L_50d274
        jz L_50d219
        mov eax, ebp
        dec eax
        jz L_50d16d
        dec eax
        jnz L_50d30b
        mov eax, dword ptr [esi + 0x10]
        xor edi, edi
        cmp eax, edi
        jz L_50d155
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x10], edi
    L_50d155:
        push 0x589d1c
        mov dword ptr ds:[0x5bb17c], edi
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_50d30b
    L_50d16d:
        mov eax, dword ptr [esp + 0x30]
        mov ecx, dword ptr [esp + 0x34]
        mov dword ptr ds:[0x5bb17c], ebx
        mov dword ptr [esi + 0x8], eax
        mov edx, dword ptr [ecx]
        push 0x2
        push 0x589d00
        push eax
        mov dword ptr [esi + 0xc], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov edx, dword ptr [ebx + 0x14]
        lea eax, dword ptr [esp + 0x1c]
        lea ecx, dword ptr [esp + 0x30]
        push eax
        push ecx
        push edx
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov eax, dword ptr [esp + 0x3c]
        xor edi, edi
        add esp, 0x18
        cmp eax, edi
        jbe L_50d1bc
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        mov dword ptr [esi + 0x14], eax
    L_50d1bc:
        push 0x1
        push edi
        push 0x1
        push ebx
        call dword ptr [timer_add_537610]
        mov dword ptr [esi + 0x10], eax
        mov dword ptr [esi + 0x4], edi
        mov dword ptr [esi + 0x18], edi
        call dword ptr [send_11b_49adc0]
        lea edi, dword ptr [eax + 0xc]
        push edi
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x14
        test esi, esi
        jz L_50d30b
    L_50d1eb:
        mov eax, dword ptr [esi + 0xc8]
        test eax, eax
        jz L_50d204
        push 0x0
        push 0x0
        push 0x17
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_50d204:
        push esi
        push edi
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_50d1eb
        jmp L_50d30b
    L_50d219:
        mov eax, dword ptr [esi + 0x18]
        test eax, eax
        jnz L_50d30b
        push 0x0
        push 0x0
        push 0x260
        mov dword ptr [esi + 0x18], 0x1
        call dword ptr [send_126_49ac20]
        mov ecx, dword ptr [esi + 0x14]
        lea eax, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x20], 0x4487f99a
        mov dword ptr [esp + 0x24], 0x42d9999a
        mov dword ptr [esp + 0x28], 0x4268cccd
        mov edx, dword ptr [ecx + 0xcc]
        push 0x0
        push eax
        push 0x266
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x1c
        jmp L_50d30b
    L_50d274:
        mov eax, ebp
        sub eax, 0xc13
        jz L_50d2fc
        dec eax
        jnz L_50d30b
        mov eax, dword ptr [esp + 0x34]
        mov eax, dword ptr [eax + 0xc]
        sub eax, 0x0
        jz L_50d2a4
        dec eax
        jnz L_50d2e5
        push 0x0
        push 0x0
        push 0x93b
        call dword ptr [global_5b7ec8_get]
        push eax
        jmp L_50d2dd
    L_50d2a4:
        mov eax, dword ptr [esi + 0x14]
        test eax, eax
        jz L_50d2e5
        push 0x574848
        call dword ptr [state_name_index_427880]
        push 0x574848
        mov edi, eax
        call dword ptr [anim_name_index_427990]
        add esp, 0x8
        test edi, edi
        jl L_50d2e5
        test eax, eax
        jl L_50d2e5
        mov ecx, dword ptr [esi + 0x14]
        push eax
        push edi
        push 0x27e
        mov edx, dword ptr [ecx + 0xcc]
        push edx
    L_50d2dd:
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_50d2e5:
        mov eax, dword ptr [esp + 0x34]
        mov ecx, dword ptr [eax + 0x18]
        push ecx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_50d30b
    L_50d2fc:
        push 0x0
        push 0x0
        push 0x2
        push ebx
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_50d30b:
        mov eax, dword ptr [esp + 0x30]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x40]
        mov edx, esp
        mov dword ptr [edx], ebp
        mov dword ptr [edx + 0x4], eax
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x34]
        push edx
        push ebx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x10
        ret
    }
}
RE_HOOK(0x50d110, c3m6_ss5_on_message_50d110, "83 ec 10 53 8b 5c 24 18");

// Nachrichtenempfänger C2M1SS2 (Tabelleneintrag 0x4f): wie 0x509a10 mit MAJ_BISHOP und der Tabelle 0x5890f8,
// Logzeilen 'C2M1SS2 killed!' und 'Put Bishop at'.
// Danach weiter an 0x538140, Rückgabe dessen Ergebnis (EAX).
// Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call
// über Zeiger).
// FUNCTION: STTA 0x509760
__declspec(naked) int __cdecl c2m1_ss2_on_message_509760(void* /*obj*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                         int* /*a5*/) {
    __asm {
        push ecx
        push ebx
        mov ebx, dword ptr [esp + 0xc]
        push ebp
        mov ebp, dword ptr [esp + 0x20]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x24]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x20]
        cmp eax, 0xc13
        ja L_5098e5
        cmp eax, 0xc13
        jz L_5098d4
        dec eax
        jz L_509819
        dec eax
        jnz L_509963
        mov ecx, dword ptr [esi + 0x4]
        push 0x589170
        push ecx
        call dword ptr [table_entry_by_name_51bb70]
        add esp, 0x8
        test eax, eax
        jz L_5097d6
        mov eax, dword ptr [eax + 0x90]
        test eax, eax
        jz L_5097d6
        mov edx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x27f
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_5097d6:
        mov eax, dword ptr [esi + 0x10]
        push 0x0
        mov ecx, dword ptr [eax + 0x10]
        push ecx
        push 0x27f
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi]
        add esp, 0x10
        test eax, eax
        jz L_509807
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi], 0x0
    L_509807:
        push 0x58915c
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_509963
    L_509819:
        mov dword ptr [esi + 0x4], edi
        mov edx, dword ptr [ebp]
        push 0x3
        push 0x5890f8
        push edi
        mov dword ptr [esi + 0x8], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov edx, dword ptr [ebx + 0x14]
        lea eax, dword ptr [esp + 0x24]
        lea ecx, dword ptr [esp + 0x1c]
        push eax
        push ecx
        push edx
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov eax, dword ptr [esp + 0x30]
        push 0x1
        push 0x0
        push 0x1
        push ebx
        mov dword ptr [esi + 0x14], eax
        call dword ptr [timer_add_537610]
        mov ecx, dword ptr [esp + 0x38]
        mov dword ptr [esi], eax
        push ecx
        call dword ptr [send_11a_49ad60]
        mov edx, dword ptr [esi + 0x4]
        push 0x589170
        push edx
        mov dword ptr [esi + 0x10], eax
        call dword ptr [table_entry_by_name_51bb70]
        mov ecx, dword ptr [eax + 0x40]
        add esp, 0x2c
        and ecx, 0xfffffffc
        sub esp, 0x8
        or ecx, 0x4
        sub esp, 0x8
        mov dword ptr [eax + 0x40], ecx
        mov edx, dword ptr [esi + 0x10]
        mov dword ptr [eax + 0x90], edx
        mov eax, dword ptr [esi + 0x10]
        fld dword ptr [eax + 0x28]
        fstp qword ptr [esp + 0x10]
        fld dword ptr [eax + 0x24]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [eax + 0x20]
        fstp qword ptr [esp]
        push 0x589134
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x14]
        push 0x0
        push 0x0
        push 0x93d
        push eax
        call dword ptr [input_dispatch]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x30
        mov dword ptr [esi + 0xc], eax
        jmp L_509963
    L_5098d4:
        push 0x0
        push 0x0
        push 0x2
        push ebx
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_509963
    L_5098e5:
        cmp eax, 0xc14
        jnz L_509963
        mov eax, dword ptr [ebp + 0xc]
        sub eax, 0x0
        jz L_509934
        dec eax
        jz L_509917
        dec eax
        jnz L_509952
        mov ecx, dword ptr [esi + 0xc]
        push 0x0
        push 0x1
        push 0x23c
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_509952
    L_509917:
        mov eax, dword ptr [esi + 0xc]
        push 0x0
        push 0x1
        push 0x23b
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_509952
    L_509934:
        test edi, edi
        jz L_509952
        test byte ptr [edi + 0x40], 0x4
        jz L_509952
        mov eax, dword ptr [edi + 0x90]
        test eax, eax
        jz L_509952
        push ebp
        push edi
        call dword ptr [stss_set_terran_mode_51a9b0]
        add esp, 0x8
    L_509952:
        mov edx, dword ptr [ebp + 0x18]
        push edx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_509963:
        mov ecx, dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x1c]
        sub esp, 0xc
        mov eax, esp
        push edx
        push ebx
        mov dword ptr [eax], ecx
        mov dword ptr [eax + 0x4], edi
        mov dword ptr [eax + 0x8], ebp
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
RE_HOOK(0x509760, c2m1_ss2_on_message_509760, "51 53 8b 5c 24 0c");

// Nachrichtenempfänger des Tabelleneintrags 0xa6: 0x23f Abstandstest (4) und Richtungstest gegen dir (0x20), sonst 1;
// 0x245 liefert 0xd6, 0x216/0x241/0x24f liefern 0; 1 merkt a4; 0x23b 0x45b750 und 0x4a5280 Richtung owner+0xf8.
// Danach weiter an 0x538140, Rückgabe dessen Ergebnis (EAX).
// Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call
// über Zeiger).
// FUNCTION: STTA 0x45b800
__declspec(naked) int __cdecl entry_a6_on_message_45b800(void* /*obj*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                         float* /*dir*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0x18
        mov ecx, dword ptr [eax + 0x2c]
        push ebx
        mov ebx, dword ptr [esp + 0x28]
        push ebp
        mov ebp, dword ptr [esp + 0x30]
        push esi
        mov esi, dword ptr [ecx + 0x8]
        cmp ebx, 0x23f
        push edi
        ja L_45b9d4
        cmp ebx, 0x23f
        jz L_45b8e8
        mov eax, ebx
        dec eax
        jz L_45b8e1
        sub eax, 0x215
        jz L_45ba1f
        sub eax, 0x25
        jnz L_45b9e7
        push ebp
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_45b9e7
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0xf8]
        add eax, 0x20
        push eax
        push edi
        call dword ptr [random_fn4f4870_45b750]
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0xf8]
        mov ecx, dword ptr [ecx + 0xc4]
        fld dword ptr [ecx + 0x60]
        fadd dword ptr [ecx + 0x54]
        fstp dword ptr [esp + 0x24]
        mov edx, dword ptr [eax + 0xf8]
        mov ecx, dword ptr [edx + 0xc4]
        fld dword ptr [ecx + 0x64]
        fadd dword ptr [ecx + 0x58]
        lea ecx, dword ptr [esp + 0x24]
        push ecx
        fstp dword ptr [esp + 0x2c]
        mov eax, dword ptr [eax + 0xf8]
        mov eax, dword ptr [eax + 0xc4]
        fld dword ptr [eax + 0x68]
        fadd dword ptr [eax + 0x5c]
        fstp dword ptr [esp + 0x30]
        call dword ptr [vec3_normalize_53ca50]
        mov ecx, dword ptr [esi]
        lea edx, dword ptr [esp + 0x28]
        push 0x0
        lea eax, dword ptr [edi + 0x20]
        push edx
        push eax
        push 0x0
        push edi
        push ecx
        fstp st
        call dword ptr [fn_4a5280]
        add esp, 0x24
        jmp L_45b9e7
    L_45b8e1:
        mov dword ptr [esi], ebp
        jmp L_45b9e7
    L_45b8e8:
        mov eax, dword ptr [esi]
        mov edi, dword ptr [esp + 0x38]
        xor ebx, ebx
        mov ecx, dword ptr [eax + 0xf8]
        fld dword ptr [edi + 0x20]
        fsub dword ptr [ecx + 0x20]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [edi + 0x24]
        fsub dword ptr [ecx + 0x24]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [edi + 0x28]
        fsub dword ptr [ecx + 0x28]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [eax + 0xa4]
        fadd dword ptr [eax + 0x88]
        fadd dword ptr [edi + 0xa4]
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
        jz L_45b956
        mov ebx, 0x4
    L_45b956:
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x1c], edx
        lea edx, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x20], eax
        push edx
        mov dword ptr [esp + 0x28], ecx
        call dword ptr [vec3_normalize_53ca50]
        mov eax, dword ptr [esi]
        add esp, 0x4
        fstp st
        mov ecx, dword ptr [eax + 0xf8]
        cmp dword ptr [ecx + 0x1c], 0x16
        jz L_45b9c1
        cmp dword ptr [edi + 0x1c], 0x41
        jz L_45b9c1
        mov eax, dword ptr [esp + 0x3c]
        test eax, eax
        jz L_45b9c1
        fld dword ptr [esp + 0x24]
        fmul dword ptr [eax + 0x8]
        fld dword ptr [esp + 0x20]
        fmul dword ptr [eax + 0x4]
        faddp st(1), st
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [eax]
        faddp st(1), st
        fcomp qword ptr ds:[0x55c690]
        fnstsw ax
        test ah, 0x1
        jz L_45b9c1
        or ebx, 0x20
    L_45b9c1:
        test ebx, ebx
        mov eax, 0x1
        jz L_45ba21
        mov eax, ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x18
        ret
    L_45b9d4:
        mov eax, ebx
        sub eax, 0x241
        jz L_45ba1f
        sub eax, 0x4
        jz L_45ba12
        sub eax, 0xa
        jz L_45ba1f
    L_45b9e7:
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x48]
        mov edx, esp
        mov ecx, dword ptr [esp + 0x3c]
        push ecx
        mov dword ptr [edx], ebx
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [esp + 0x3c]
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x18
        ret
    L_45ba12:
        mov eax, 0xd6
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x18
        ret
    L_45ba1f:
        xor eax, eax
    L_45ba21:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x18
        ret
    }
}
RE_HOOK(0x45b800, entry_a6_on_message_45b800, "8b 44 24 04 83 ec 18");

// Nachrichtenempfänger C3M1SS1 (Tabelleneintrag 0x69): 1 Tabelle 0x5894f8, Timer, Einträge Point01.. an die Einheiten
// der Liste 0x4f0290 binden; 2 meldet 0x27f an alle, löscht den Timer; 0xc13 Meldung 0x93b und Nachricht 2;
// 0xc14 Art 0 Terraner-Modus.
// Danach weiter an 0x538140, Rückgabe dessen Ergebnis (EAX).
// Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call
// über Zeiger).
// FUNCTION: STTA 0x50aa70
__declspec(naked) int __cdecl c3m1_ss1_on_message_50aa70(void* /*obj*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                         int* /*a5*/) {
    __asm {
        push ecx
        push ebx
        mov ebx, dword ptr [esp + 0x14]
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x18]
        cmp ebx, 0xc13
        mov eax, dword ptr [edi + 0x2c]
        mov ebp, dword ptr [eax + 0x8]
        ja L_50ac2f
        jz L_50ac0a
        mov eax, ebx
        dec eax
        jz L_50ab5c
        dec eax
        jnz L_50ac75
        call dword ptr [send_11b_49adc0]
        mov esi, 0x5894a0
    L_50aaaf:
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ebp + 0x4]
        push ecx
        push edx
        call dword ptr [table_entry_by_name_51bb70]
        add esp, 0x8
        test eax, eax
        jz L_50aae4
        mov eax, dword ptr [eax + 0x90]
        test eax, eax
        jz L_50aae4
        mov eax, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x27f
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_50aae4:
        add esi, 0x4
        cmp esi, 0x5894f4
        jl L_50aaaf
        mov esi, 0x1f4
    L_50aaf4:
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov eax, dword ptr [eax + esi*1]
        test eax, eax
        jz L_50ab28
        mov ecx, dword ptr [eax + 0x40]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_50ab28
        mov edx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x27f
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_50ab28:
        add esi, 0x4
        cmp esi, 0x248
        jl L_50aaf4
        mov eax, dword ptr [ebp]
        test eax, eax
        jz L_50ab4a
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [ebp], 0x0
    L_50ab4a:
        push 0x5895b4
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_50ac75
    L_50ab5c:
        mov eax, dword ptr [esp + 0x24]
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [ebp + 0x4], eax
        push 0x2
        mov edx, dword ptr [ecx]
        push 0x5894f8
        push eax
        mov dword ptr [ebp + 0x8], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        push 0x1
        push 0x0
        push 0x1
        push edi
        call dword ptr [timer_add_537610]
        mov dword ptr [ebp], eax
        call dword ptr [send_11b_49adc0]
        add eax, 0xc
        push eax
        call dword ptr [list_first]
        mov edi, 0x1f4
        mov eax, 0x5894a0
        add esp, 0x20
        sub eax, edi
        mov dword ptr [esp + 0x10], eax
        jmp L_50abaf
    L_50abab:
        mov eax, dword ptr [esp + 0x10]
    L_50abaf:
        mov eax, dword ptr [eax + edi*1]
        mov ecx, dword ptr [ebp + 0x4]
        push eax
        push ecx
        call dword ptr [table_entry_by_name_51bb70]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jz L_50abf5
        xor ebx, ebx
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov eax, dword ptr [eax + edi*1]
        test eax, eax
        jz L_50abe1
        mov edx, dword ptr [eax + 0x40]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        mov ebx, eax
    L_50abe1:
        test ebx, ebx
        mov dword ptr [esi + 0x90], ebx
        jz L_50abf5
        mov eax, dword ptr [esi + 0x40]
        and al, 0xfc
        or al, 0x4
        mov dword ptr [esi + 0x40], eax
    L_50abf5:
        add edi, 0x4
        cmp edi, 0x248
        jl L_50abab
        mov edi, dword ptr [esp + 0x18]
        mov ebx, dword ptr [esp + 0x20]
        jmp L_50ac75
    L_50ac0a:
        push 0x0
        push 0x0
        push 0x93b
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        push 0x0
        push 0x0
        push 0x2
        push edi
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x20
        jmp L_50ac75
    L_50ac2f:
        cmp ebx, 0xc14
        jnz L_50ac75
        mov esi, dword ptr [esp + 0x28]
        mov eax, dword ptr [esi + 0xc]
        test eax, eax
        jnz L_50ac64
        mov eax, dword ptr [esp + 0x24]
        test eax, eax
        jz L_50ac64
        test byte ptr [eax + 0x40], 0x4
        jz L_50ac64
        mov ecx, dword ptr [eax + 0x90]
        test ecx, ecx
        jz L_50ac64
        push esi
        push eax
        call dword ptr [stss_set_terran_mode_51a9b0]
        add esp, 0x8
    L_50ac64:
        mov ecx, dword ptr [esi + 0x18]
        push ecx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_50ac75:
        mov eax, dword ptr [esp + 0x24]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x34]
        mov edx, esp
        mov dword ptr [edx], ebx
        mov dword ptr [edx + 0x4], eax
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x28]
        push edx
        push edi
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
RE_HOOK(0x50aa70, c3m1_ss1_on_message_50aa70, "51 53 8b 5c 24 14");

// Nachrichtenempfänger C2M7SS8 (Tabelleneintrag 0x65): 1 Tabelle 0x588f98 (4 Einträge), Einheiten aus 0x51cb40;
// 2 Logzeile; 0xc13 Meldung 0x31b an Holland, Nachricht 2; 0xc14 Art 0 Einheitenmodus (0x27e) oder 'stationary'
// (0x318). Danach weiter an 0x538140, Rückgabe dessen Ergebnis (EAX). Als naked asm 1:1 (mit cl übersetzt und Befehl
// für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call über Zeiger).
// FUNCTION: STTA 0x508be0
__declspec(naked) int __cdecl c2m7_ss8_on_message_508be0(void* /*obj*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                         int* /*a5*/) {
    __asm {
        sub esp, 0x80
        push ebx
        mov ebx, dword ptr [esp + 0x88]
        push ebp
        mov ebp, dword ptr [esp + 0x94]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        push edi
        mov edi, dword ptr [esp + 0xa0]
        mov esi, dword ptr [eax + 0x8]
        cmp ebp, 0xc13
        ja L_508ccb
        cmp ebp, 0xc13
        jz L_508c7c
        mov eax, ebp
        dec eax
        jz L_508c37
        dec eax
        jnz L_508de4
        push 0x588fc4
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_508de4
    L_508c37:
        mov ecx, dword ptr [esp + 0xa4]
        mov dword ptr [esi + 0x8], edi
        push 0x4
        push 0x588f98
        mov edx, dword ptr [ecx]
        push edi
        mov dword ptr [esi + 0xc], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov edx, dword ptr [ebx + 0x14]
        lea eax, dword ptr [esp + 0x20]
        lea ecx, dword ptr [esp + 0x1c]
        push eax
        push ecx
        push edx
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov eax, dword ptr [esp + 0x28]
        mov ecx, dword ptr [esp + 0x2c]
        add esp, 0x18
        mov dword ptr [esi + 0x14], eax
        mov dword ptr [esi + 0x10], ecx
        jmp L_508de4
    L_508c7c:
        mov edx, dword ptr [esi + 0x8]
        push 0x57198c
        push edx
        call dword ptr [table_entry_by_name_51bb70]
        add esp, 0x8
        test eax, eax
        jz L_508cb7
        mov eax, dword ptr [eax + 0x90]
        test eax, eax
        jz L_508cb7
        mov eax, dword ptr [eax + 0xcc]
        test eax, eax
        jz L_508cb7
        push 0x0
        push 0x0
        push 0x31b
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_508cb7:
        push 0x0
        push 0x0
        push 0x2
        push ebx
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_508de4
    L_508ccb:
        cmp ebp, 0xc14
        jnz L_508de4
        mov eax, dword ptr [esp + 0xa4]
        mov ecx, dword ptr [eax + 0xc]
        test ecx, ecx
        jnz L_508dd3
        mov eax, dword ptr [eax + 0x18]
        lea ecx, dword ptr [esp + 0x68]
        lea edx, dword ptr [esp + 0x40]
        push ecx
        push edx
        push 0x56c64c
        push eax
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x10
        cmp eax, 0x2
        jnz L_508dbf
        mov ecx, dword ptr [edi + 0x90]
        mov eax, dword ptr [ecx + 0x18]
        test eax, 0x10000
        jz L_508d64
        lea edx, dword ptr [esp + 0x40]
        push edx
        call dword ptr [state_name_index_427880]
        mov esi, eax
        lea eax, dword ptr [esp + 0x6c]
        push eax
        call dword ptr [anim_name_index_427990]
        add esp, 0x8
        test esi, esi
        jl L_508dbf
        test eax, eax
        jl L_508dbf
        mov ecx, dword ptr [edi + 0x90]
        test ecx, ecx
        jz L_508dbf
        mov ecx, dword ptr [ecx + 0xcc]
        push eax
        push esi
        push 0x27e
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_508dbf
    L_508d64:
        test eax, 0x20000
        jz L_508dbf
        lea edx, dword ptr [esp + 0x40]
        push edx
        call dword ptr [state_name_index_434410]
        lea eax, dword ptr [esp + 0x6c]
        push eax
        call dword ptr [state_name_index_434410]
        lea ecx, dword ptr [esp + 0x20]
        push 0x5649e8
        push ecx
        mov dword ptr [esp + 0x4c], 0x1
        mov dword ptr [esp + 0x48], 0x3f800000
        call dword ptr [crt_sprintf]
        mov eax, dword ptr [edi + 0x90]
        lea edx, dword ptr [esp + 0x28]
        push 0x0
        push edx
        mov ecx, dword ptr [eax + 0xcc]
        push 0x318
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x20
    L_508dbf:
        push 0x587940
        call dword ptr [bt_log]
        mov eax, dword ptr [esp + 0xa8]
        add esp, 0x4
    L_508dd3:
        mov edx, dword ptr [eax + 0x18]
        push edx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_508de4:
        mov edx, dword ptr [esp + 0x98]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0xb0]
        mov eax, esp
        push edx
        push ebx
        mov dword ptr [eax], ebp
        mov dword ptr [eax + 0x4], edi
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
RE_HOOK(0x508be0, c2m7_ss8_on_message_508be0, "81 ec 80 00 00 00");
