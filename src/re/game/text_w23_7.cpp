// Nachbauten der Rückruffunktionen aus Welle 23, Paket 7 (nur als Direktwert in der Exe, docs/frame.md Nachtrag zu
// Welle X), alle als naked asm 1:1 aus dem Maschinencode, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include "switch_tables.h"

namespace {
auto* const locale_get_string = re::orig<const char* __cdecl(int)>(0x401730);
auto* const locale_get_string_offset = re::orig<const char* __cdecl(int base, int offset)>(0x401740);
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
auto* const renderer_table = re::orig<uint8_t* __cdecl()>(0x402460);
auto* const font_get_402d70 = re::orig<int* __cdecl(int)>(0x402d70);
auto* const global_5b1910_get = re::orig<int __cdecl()>(0x402da0);
auto* const table_560990_entry = re::orig<void* __cdecl(int)>(0x403600);
auto* const input_dispatch_1014_4041a0 = re::orig<int __cdecl(int a, int b, int c, int d, int e)>(0x4041a0);
auto* const input_dispatch_1014_zero_4041f0 = re::orig<int __cdecl()>(0x4041f0);
auto* const input_dispatch_1014_p4_404210 = re::orig<int __cdecl(int, int, int, int, int)>(0x404210);
auto* const input_dispatch_1018_1017_404250 = re::orig<int __cdecl(int a)>(0x404250);
auto* const message_deliver_814_404300 = re::orig<int __cdecl(int flag)>(0x404300);
auto* const input_dispatch_833_all_4054b0 = re::orig<int __cdecl(void*, void*, void*)>(0x4054b0);
auto* const input_dispatch_82f_all_4055b0 = re::orig<int __cdecl(void*, int)>(0x4055b0);
auto* const obj_set_flag4_list_4056a0 = re::orig<int __cdecl(void*, int)>(0x4056a0);
auto* const node_reparent_list_405710 = re::orig<int __cdecl(void*, int)>(0x405710);
auto* const state_name_index_427880 = re::orig<int __cdecl(const char*)>(0x427880);
auto* const anim_name_index_427990 = re::orig<int __cdecl(const char*)>(0x427990);
auto* const slots_fade_453a90 = re::orig<void __cdecl(void* p)>(0x453a90);
auto* const centroid_radius_453b10 = re::orig<void __cdecl(void* p)>(0x453b10);
auto* const debug_lines_453c30 = re::orig<int __cdecl(void* p)>(0x453c30);
auto* const grid_visit_cb_453d90_453d50 = re::orig<int __cdecl(uint8_t* p)>(0x453d50);
auto* const copy_vec3_to_14_4554b0 = re::orig<int __cdecl(void* p, const int* q)>(0x4554b0);
auto* const beam_quad_draw_expire_460cb0 =
    re::orig<int __cdecl(void* p, float* line, float* timer, int a4, unsigned a5, int* q)>(0x460cb0);
auto* const vtbl74_call_479e00 = re::orig<int __cdecl(void* a, void* b)>(0x479e00);
auto* const vtbl_ec_call_479ed0 =
    re::orig<void __cdecl(void* a, int* p2, int* p3, int* p4, int* p5, int c, int d)>(0x479ed0);
auto* const send_15_479fc0 = re::orig<int __cdecl(int)>(0x479fc0);
auto* const input_dispatch_17_47a170 = re::orig<int __cdecl(int a)>(0x47a170);
auto* const text_box_draw_47a330 = re::orig<int __cdecl(void*, void*, int, int, int, int, int)>(0x47a330);
auto* const call_47a170_47a510 = re::orig<int __cdecl(int a)>(0x47a510);
auto* const swap_5b1cd0_47a520 = re::orig<int __cdecl(int)>(0x47a520);
auto* const swap_5b1cd4_47a540 = re::orig<int __cdecl(int)>(0x47a540);
auto* const node_acquire_491fa0 =
    re::orig<void* __cdecl(int list, int a2, int* counter, int a4, uint32_t flags)>(0x491fa0);
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const renderer_view_reset_4aebb0 = re::orig<int __cdecl(int, int, int)>(0x4aebb0);
auto* const table_entry_4aec80 = re::orig<void* __cdecl(void*, int)>(0x4aec80);
auto* const table_592488_entry = re::orig<int __cdecl(int)>(0x4b0040);
auto* const global_5b7ee4_get = re::orig<int __cdecl()>(0x4eff80);
auto* const global_5b7e94_get = re::orig<int __cdecl()>(0x4f0000);
auto* const global_5b7ec4_get = re::orig<void* __cdecl()>(0x4f0020);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const global_5b7f1c_get = re::orig<int __cdecl()>(0x4f00b0);
auto* const send_926_4f0cd0 = re::orig<int __cdecl(int)>(0x4f0cd0);
auto* const node_foreach_others_set_flag31_4f15d0 = re::orig<int __cdecl(void* a, int b)>(0x4f15d0);
auto* const sound_stream_close_all_4f5230 = re::orig<void __cdecl()>(0x4f5230);
auto* const sound_stream_play_4f5260 = re::orig<int __cdecl(int)>(0x4f5260);
auto* const sound_set_sfx_master_volume_4f5720 = re::orig<int __cdecl(float)>(0x4f5720);
auto* const smoke_sprite_add_4fb970 = re::orig<void* __cdecl(uint8_t* p)>(0x4fb970);
auto* const send_1c13_via_5b7ee4_4fba10 = re::orig<void __cdecl(uint8_t* obj, const int* pos)>(0x4fba10);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const table_5bb148_float = re::orig<float __cdecl(int)>(0x4fec10);
auto* const scripted_sequence_load_51ad50 = re::orig<uint8_t* __cdecl(const char* path)>(0x51ad50);
auto* const free_entries_and_self_51b960 = re::orig<int __cdecl(void*)>(0x51b960);
auto* const entries_reset_51ba80 = re::orig<int __cdecl(uint8_t* p)>(0x51ba80);
auto* const table_entry_by_name_51bb70 = re::orig<char* __cdecl(uint8_t*, const char*)>(0x51bb70);
auto* const ss_sequence_update_51be70 =
    re::orig<int __cdecl(int a1, uint8_t* a2, uint8_t* obj, float a4, float a5, const float* ofs, int a7)>(0x51be70);
auto* const entries_resolve_type8_pairs_51ca70 = re::orig<int __cdecl(int, uint32_t, int)>(0x51ca70);
auto* const obj_inner_get_14_18_51cb40 = re::orig<int __cdecl(void*, int*, int*)>(0x51cb40);
auto* const field30_exchangef_51cbf0 = re::orig<float __cdecl(void*, int)>(0x51cbf0);
auto* const send_35fff_table560990_7_51d490 = re::orig<int __cdecl(uint8_t* p1, uint8_t* p2)>(0x51d490);
auto* const call_4f4870_37_52b500 = re::orig<int __cdecl()>(0x52b500);
auto* const call_4f4870_38_52b510 = re::orig<int __cdecl()>(0x52b510);
auto* const store_angles_tan_52cf80 = re::orig<void __cdecl(void*, float, float)>(0x52cf80);
auto* const set_input_locked_52cfe0 = re::orig<int __cdecl(int)>(0x52cfe0);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const table_280_not_284_5334d0 = re::orig<int __cdecl(void*, uint32_t)>(0x5334d0);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const frame_stats_warmup = re::orig<void __cdecl()>(0x533f50);
auto* const va_format = re::orig<const char* __cdecl(const char*, ...)>(0x533ff0);
auto* const atan_ratio_tan_tan_535640 = re::orig<float __cdecl(int, float)>(0x535640);
auto* const sorted_entry_add_38_535c60 = re::orig<void* __cdecl(void*, int, int, void*)>(0x535c60);
auto* const node_delete_535cc0 = re::orig<int __cdecl(void*)>(0x535cc0);
auto* const view_node_create_535ce0 =
    re::orig<void* __cdecl(int, int, const int*, const int*, int, int*, uint8_t*, uint8_t*, int, int*)>(0x535ce0);
auto* const view_node_destroy_535f00 = re::orig<int __cdecl(void*)>(0x535f00);
auto* const timer_delete = re::orig<void __cdecl(void* timer)>(0x537560);
auto* const timer_add_537610 = re::orig<int __cdecl(void*, int, int, int)>(0x537610);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const string_draw_5386a0 = re::orig<int __cdecl(int, int, const char*, float, float, float, uint32_t)>(0x5386a0);
auto* const string_draw_minus_scaled_width_5386e0 =
    re::orig<int __cdecl(void*, int, int, float, float, uint32_t, uint32_t)>(0x5386e0);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const list_delete_safe = re::orig<int __cdecl(int)>(0x539000);
auto* const list_869d20_add_entry_539020 =
    re::orig<void* __cdecl(int, int, const int*, const int*, const int*, const int*, int)>(0x539020);
auto* const object_with_children_free_539ca0 = re::orig<void __cdecl(void*)>(0x539ca0);
auto* const list_4_find_by_name_539ed0 = re::orig<void* __cdecl(void*, const char*)>(0x539ed0);
auto* const list_58_find_next_by_key_539f20 = re::orig<int __cdecl(int, int, int)>(0x539f20);
auto* const call_53a030_zero_53a010 = re::orig<void* __cdecl(int, int)>(0x53a010);
auto* const quad_submit_rect_53a780 = re::orig<int __cdecl(void*, void*, float, float, uint32_t, uint32_t)>(0x53a780);
auto* const quad_submit_53a900 = re::orig<int __cdecl(int, void*, int, int, int, int)>(0x53a900);
auto* const list58_call_53a780_53b030 = re::orig<int __cdecl(void*, uint8_t*, float, float, uint32_t)>(0x53b030);
auto* const list_next = re::orig<void* __cdecl(void* list, void* node)>(0x53bf90);
auto* const list_first = re::orig<void* __cdecl(void* list)>(0x53c140);
auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const pooled_block_to_list_53daa0 = re::orig<void* __cdecl(uint8_t*, void*)>(0x53daa0);
auto* const tessellate_clip_53db10 =
    re::orig<void* __cdecl(uint8_t* verts, int uv_count, uint32_t* count, float** boundary, uint32_t planes,
                           uint32_t flags, float rgb_scale, float alpha_scale)>(0x53db10);
auto* const engine_noop = re::orig<void __cdecl()>(0x53f5c0);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const dynamic_object_create_arg7_540120 =
    re::orig<void* __cdecl(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f, uint32_t g)>(
        0x540120);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const fn_541430 = re::orig<int __cdecl(int handle, int a, int b, int c, void* out, int* scratch)>(0x541430);
auto* const set_name_field_148_542720 = re::orig<char* __cdecl(int, const char*)>(0x542720);
auto* const file_load_dispatch_wrapper_545d20 =
    re::orig<int __cdecl(const char* path, void* display, int* out, int a)>(0x545d20);
auto* const tree_find_by_key_field_ec_54a410 = re::orig<void* __cdecl(void*, const char*)>(0x54a410);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
}  // namespace

// Nachrichtenfunktion des Tabelleneintrags 0x1f (Skriptsequenz "SS:", Daten self+0x2c -> +0x8): 1 legt Zustand und
// Timer an und meldet "Starting!", 8 zählt die Zeit weiter, ruft ss_sequence_update_51be70 je Eintrag und meldet am
// Ende "Killed!" oder setzt die Sequenz zurück ("Looped!"), 2 löscht den Timer, Rest über
// message_on_2_release_notify_538140. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen
// die Exe verglichen).
// FUNCTION: STTA 0x51bbc0
__declspec(naked) int __cdecl ss_sequence_message_51bbc0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                         void* /*a5*/) {
    __asm {
        sub esp, 0x8
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x14]
        push esi
        push edi
        xor ebx, ebx
        mov eax, dword ptr [ebp + 0x2c]
        mov dword ptr [esp + 0x1c], ebx
        mov esi, dword ptr [eax + 0x8]
        mov edi, dword ptr [esi + 0x4]
        cmp edi, ebx
        jz L_51bbe5
        lea ecx, dword ptr [edi + 0x30]
        mov dword ptr [esp + 0x1c], ecx
    L_51bbe5:
        mov eax, dword ptr [esp + 0x24]
        cmp eax, 0x8
        ja L_51be18
        jz L_51bd0a
        dec eax
        jz L_51bc63
        dec eax
        jnz L_51be35
        mov eax, dword ptr [edi + 0x24]
        mov dword ptr [esp + 0x10], ebx
        cmp eax, ebx
        jle L_51bc49
        mov edx, dword ptr [esp + 0x1c]
        add edx, 0x40
        mov dword ptr [esp + 0x1c], edx
    L_51bc18:
        mov eax, dword ptr [esp + 0x1c]
        test byte ptr [eax], 0x1
        jz L_51bc2b
        push 0x1
        call dword ptr [send_926_4f0cd0]
        add esp, 0x4
    L_51bc2b:
        mov eax, dword ptr [esp + 0x10]
        mov edx, dword ptr [esp + 0x1c]
        mov ecx, dword ptr [edi + 0x24]
        inc eax
        add edx, 0x94
        cmp eax, ecx
        mov dword ptr [esp + 0x10], eax
        mov dword ptr [esp + 0x1c], edx
        jl L_51bc18
    L_51bc49:
        mov eax, dword ptr [esi]
        cmp eax, ebx
        jz L_51be35
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi], ebx
        jmp L_51be35
    L_51bc63:
        mov ecx, 0xd
        xor eax, eax
        mov edi, esi
        rep stosd
        mov eax, dword ptr [esp + 0x28]
        push eax
        mov dword ptr [esi + 0x4], eax
        call dword ptr [entries_reset_51ba80]
        mov edi, 0x1
        push edi
        push ebx
        push edi
        push ebp
        call dword ptr [timer_add_537610]
        mov dword ptr [esi], eax
        mov eax, dword ptr [esp + 0x40]
        mov dword ptr [esi + 0x10], 0xbf800000
        mov dword ptr [esi + 0xc], ebx
        mov dword ptr [esi + 0x8], ebx
        mov ecx, dword ptr [eax]
        mov dword ptr [esi + 0x14], ecx
        mov edx, dword ptr [eax + 0x4]
        push 0x3f800000
        push ebp
        mov dword ptr [esi + 0x18], edx
        mov dword ptr [esi + 0x1c], ebx
        mov dword ptr [esi + 0x20], ebx
        mov dword ptr [esi + 0x24], ebx
        call dword ptr [field30_exchangef_51cbf0]
        push ebx
        push ebx
        push 0x8
        push ebp
        fstp st
        mov dword ptr [esi + 0x2c], edi
        mov dword ptr [esi + 0x28], ebx
        call dword ptr [input_dispatch]
        push ebx
        push ebx
        push 0x8
        push ebp
        mov dword ptr [esi + 0x10], 0xbf800000
        mov dword ptr [esi + 0xc], ebx
        mov dword ptr [esi + 0x28], edi
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [esi + 0x4]
        push eax
        push ecx
        push 0x58ac58
        mov dword ptr [esi + 0x10], 0xbf800000
        mov dword ptr [esi + 0xc], ebx
        mov dword ptr [esi + 0x2c], edi
        call dword ptr [bt_log]
        add esp, 0x48
        jmp L_51be35
    L_51bd0a:
        call dword ptr [engine_noop]
        test byte ptr [esi + 0x8], 0x1
        jnz L_51be35
        call dword ptr [frame_seconds_get]
        fmul dword ptr [esi + 0x30]
        mov dword ptr [esp + 0x10], ebx
        fadd dword ptr [esi + 0xc]
        fst dword ptr [esi + 0xc]
        fdiv dword ptr [edi + 0x2c]
        cmp dword ptr [edi + 0x24], ebx
        fstp dword ptr [esp + 0x14]
        jle L_51bd75
        mov ebx, dword ptr [esp + 0x1c]
    L_51bd3b:
        test byte ptr [ebx + 0x40], 0x8
        jnz L_51bd5d
        mov edx, dword ptr [esi + 0x28]
        mov ecx, dword ptr [esp + 0x14]
        lea eax, dword ptr [esi + 0x1c]
        push edx
        mov edx, dword ptr [esi + 0x10]
        push eax
        push ecx
        push edx
        push ebx
        push edi
        push ebp
        call dword ptr [ss_sequence_update_51be70]
        add esp, 0x1c
    L_51bd5d:
        mov eax, dword ptr [esp + 0x10]
        mov ecx, dword ptr [edi + 0x24]
        inc eax
        add ebx, 0x94
        cmp eax, ecx
        mov dword ptr [esp + 0x10], eax
        jl L_51bd3b
        xor ebx, ebx
    L_51bd75:
        mov eax, dword ptr [esp + 0x14]
        fld dword ptr [esi + 0xc]
        mov dword ptr [esi + 0x10], eax
        fcomp dword ptr [edi + 0x2c]
        fnstsw ax
        test ah, 0x1
        jnz L_51be35
        mov al, byte ptr [edi + 0x20]
        push edi
        test al, 0x2
        jz L_51bdb0
        call dword ptr [entries_reset_51ba80]
        push edi
        push 0x58ac00
        mov dword ptr [esi + 0xc], ebx
        call dword ptr [bt_log]
        add esp, 0xc
        jmp L_51be35
    L_51bdb0:
        mov ecx, dword ptr [ebp + 0x14]
        push ebp
        push 0xc13
        push ecx
        call dword ptr [input_dispatch]
        call dword ptr [engine_noop]
        lea eax, dword ptr [ebp + 0x18]
        push eax
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x14
        cmp esi, ebx
        jz L_51bdf9
    L_51bdd6:
        lea eax, dword ptr [ebp + 0x18]
        push esi
        push eax
        call dword ptr [list_next]
        push 0x0
        push edi
        push 0xc13
        push esi
        mov ebx, eax
        call dword ptr [input_dispatch]
        add esp, 0x18
        mov esi, ebx
        test ebx, ebx
        jnz L_51bdd6
    L_51bdf9:
        call dword ptr [engine_noop]
        push ebx
        push edi
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        push edi
        push 0x58abec
        call dword ptr [bt_log]
        add esp, 0x18
        jmp L_51be35
    L_51be18:
        cmp eax, 0xc16
        jnz L_51be35
        mov ebx, dword ptr [esp + 0x28]
        mov eax, dword ptr [esi + 0x8]
        xor edx, edx
        cmp ebx, 0x1
        setz dl
        and al, 0xfe
        or edx, eax
        mov dword ptr [esi + 0x8], edx
    L_51be35:
        mov edx, dword ptr [esp + 0x24]
        mov eax, dword ptr [esp + 0x28]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x38]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esp + 0x2c]
        push eax
        push ebp
        mov dword ptr [ecx + 0x8], edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    }
}
RE_HOOK(0x51bbc0, ss_sequence_message_51bbc0, "83 ec 08 53 55 8b 6c 24 14");

// Zeichnet ein Feld: zuerst send_35fff_table560990_7_51d490, dann Rahmen und Bilder über list58_call_53a780_53b030 und
// quad_submit_53a900, Texte 0x3ef und 0x42f bis 0x432 aus locale_get_string an den Positionen der Listeneinträge.
// Rückgabe 1. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x526d40
__declspec(naked) int __cdecl panel_draw_strings_526d40(void* /*dev*/, void* /*a2*/, void* /*obj*/) {
    __asm {
        sub esp, 0x44
        mov eax, dword ptr [esp + 0x50]
        mov edx, dword ptr [esp + 0x4c]
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x54]
        push edi
        mov edi, dword ptr [eax + 0x8]
        push eax
        push edx
        mov ecx, dword ptr [edi]
        push esi
        mov ebp, dword ptr [ecx + 0x10]
        call dword ptr [send_35fff_table560990_7_51d490]
        mov eax, dword ptr [ebp + 0xc]
        push 0x40000000
        push 0x0
        push 0x0
        mov ecx, dword ptr [eax]
        push ecx
        push esi
        call dword ptr [list58_call_53a780_53b030]
        mov eax, dword ptr [edi + 0xa4]
        lea edx, dword ptr [esp + 0x30]
        push 0x40
        push edx
        mov ecx, dword ptr [eax + 0xc]
        push 0x8a4
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebp + 0xc]
        push 0x1
        push 0x0
        mov eax, dword ptr [edx]
        push eax
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x3c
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
        push ecx
        mov dword ptr [esp + 0x70], eax
        lea ecx, dword ptr [esp + 0x20]
        fild dword ptr [esp + 0x70]
        fstp dword ptr [esp]
        push ecx
        push 0x3ef
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [va_format]
        add esp, 0x8
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_5386e0]
        mov edx, dword ptr [ebp + 0xc]
        push 0x3fc00000
        mov ebx, dword ptr [edx + 0x1c]
        fild dword ptr [ebx + 0x4c]
        fmul dword ptr ds:[0x55c308]
        fsubr dword ptr ds:[0x55c70c]
        fstp dword ptr [esp + 0x7c]
        fild dword ptr [ebx + 0x50]
        mov ecx, dword ptr [esp + 0x7c]
        fmul dword ptr ds:[0x55c308]
        fsubr dword ptr ds:[0x55c708]
        fstp dword ptr [esp + 0x80]
        mov eax, dword ptr [esp + 0x80]
        push eax
        push ecx
        push ebx
        push esi
        call dword ptr [list58_call_53a780_53b030]
        mov edx, dword ptr [ebp + 0x10]
        push -0x1
        mov eax, dword ptr [edx + 0x1c]
        push eax
        push esi
        call dword ptr [input_dispatch_833_all_4054b0]
        mov edx, dword ptr [edi]
        mov ecx, dword ptr [edi + 0x98]
        push ecx
        mov eax, dword ptr [edx + 0x1c]
        push eax
        call dword ptr [table_entry_4aec80]
        mov ecx, dword ptr [edi + 0xa8]
        add esp, 0x44
        fild dword ptr [ecx + 0x10]
        push -0x1
        push 0x3f800000
        push ecx
        fiadd dword ptr [eax + 0x10]
        fadd dword ptr [esp + 0x6c]
        fstp dword ptr [esp]
        fild dword ptr [ecx + 0xc]
        push ecx
        fiadd dword ptr [eax + 0xc]
        fadd dword ptr [esp + 0x6c]
        fstp dword ptr [esp]
        push eax
        push esi
        call dword ptr [quad_submit_53a900]
        mov ecx, dword ptr [edi + 0x9c]
        add esp, 0x18
        push 0x0
        push ecx
        call dword ptr [table_592488_entry]
        mov edx, dword ptr [edi]
        add esp, 0x4
        push eax
        mov eax, dword ptr [edx + 0x1c]
        push eax
        call dword ptr [renderer_view_reset_4aebb0]
        mov edi, dword ptr [edi + 0xac]
        add esp, 0xc
        fild dword ptr [edi + 0x10]
        push -0x1
        push 0x3f800000
        push ecx
        fiadd dword ptr [eax + 0x10]
        fadd dword ptr [esp + 0x6c]
        fstp dword ptr [esp]
        fild dword ptr [edi + 0xc]
        push ecx
        fiadd dword ptr [eax + 0xc]
        fadd dword ptr [esp + 0x6c]
        fstp dword ptr [esp]
        push eax
        push esi
        call dword ptr [quad_submit_53a900]
        push 0x64
        push 0x0
        push ebx
        call dword ptr [list_58_find_next_by_key_539f20]
        fild dword ptr [eax + 0x10]
        add esp, 0x24
        push 0xffa1c3ff
        push 0x3f800000
        push ecx
        fstp dword ptr [esp]
        fild dword ptr [eax + 0xc]
        push ecx
        fstp dword ptr [esp]
        push 0x42f
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        push 0x2
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        push esi
        call dword ptr [string_draw_5386a0]
        push 0x65
        push 0x0
        push ebx
        call dword ptr [list_58_find_next_by_key_539f20]
        fild dword ptr [eax + 0x10]
        add esp, 0x28
        push 0xffa1c3ff
        push 0x3f800000
        push ecx
        fstp dword ptr [esp]
        fild dword ptr [eax + 0xc]
        push ecx
        fstp dword ptr [esp]
        push 0x430
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        push 0x2
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        push esi
        call dword ptr [string_draw_5386a0]
        push 0xc8
        push 0x0
        push ebx
        call dword ptr [list_58_find_next_by_key_539f20]
        fild dword ptr [eax + 0x10]
        add esp, 0x28
        push 0xffa1c3ff
        push 0x3f800000
        push ecx
        fstp dword ptr [esp]
        fild dword ptr [eax + 0xc]
        push ecx
        fstp dword ptr [esp]
        push 0x431
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        push 0x2
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        push esi
        call dword ptr [string_draw_5386a0]
        push 0xc9
        push 0x0
        push ebx
        call dword ptr [list_58_find_next_by_key_539f20]
        fild dword ptr [eax + 0x10]
        add esp, 0x28
        push 0xffa1c3ff
        push 0x3f800000
        push ecx
        fstp dword ptr [esp]
        fild dword ptr [eax + 0xc]
        push ecx
        fstp dword ptr [esp]
        push 0x432
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        push 0x2
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        push esi
        call dword ptr [string_draw_5386a0]
        add esp, 0x1c
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    }
}
RE_HOOK(0x526d40, panel_draw_strings_526d40, "83 ec 44 8b 44 24 50");

// Nachrichtenfunktion des Tabelleneintrags 0xb3 (Daten self+0x2c -> +0x8, ohne Daten
// message_on_2_release_notify_538140): 1 setzt zehn Slots zurück, 2 löscht deren Listeneinträge, 0x213 zählt Zeit
// (slots_fade_453a90), 0x216 und 0x1c13 weitere Fälle (list_d0_add_entry_538f00, crt_rand_54e0bf). naked asm 1:1 aus
// dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4537c0
__declspec(naked) int __cdecl entry_b3_message_4537c0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x30
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        push ebp
        xor ebp, ebp
        push esi
        mov esi, dword ptr [eax + 0x8]
        cmp eax, ebp
        push edi
        jnz L_453806
        mov edx, dword ptr [esp + 0x4c]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], edx
        mov edx, dword ptr [esp + 0x5c]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0x60]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x54]
        push eax
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x30
        ret
    L_453806:
        mov edi, dword ptr [esp + 0x4c]
        mov ebx, dword ptr [esp + 0x50]
        cmp edi, 0x216
        ja L_45390b
        cmp edi, 0x216
        jz L_453a85
        mov eax, edi
        dec eax
        jz L_4538e2
        dec eax
        jz L_4538be
        sub eax, 0x211
        jnz L_453a5a
        cmp dword ptr [esi + 0x198], ebp
        jg L_453887
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x1ac]
        fst dword ptr [esi + 0x1ac]
        fcomp dword ptr ds:[0x55c550]
        fnstsw ax
        test ah, 0x1
        jnz L_453a5a
        mov ecx, dword ptr [esi]
        push ebp
        push ecx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_453a5a
    L_453887:
        push esi
        mov dword ptr [esi + 0x1ac], ebp
        call dword ptr [slots_fade_453a90]
        mov eax, dword ptr [esi + 0x198]
        add esp, 0x4
        cmp eax, ebp
        jle L_453a5a
        push esi
        call dword ptr [centroid_radius_453b10]
        push esi
        call dword ptr [debug_lines_453c30]
        push esi
        call dword ptr [grid_visit_cb_453d90_453d50]
        add esp, 0xc
        jmp L_453a5a
    L_4538be:
        add esi, 0x28
        mov edi, 0xa
    L_4538c6:
        mov eax, dword ptr [esi]
        cmp eax, ebp
        jz L_4538d7
        push eax
        call dword ptr [list_delete_safe]
        add esp, 0x4
        mov dword ptr [esi], ebp
    L_4538d7:
        add esi, 0x28
        dec edi
        jnz L_4538c6
        jmp L_453a56
    L_4538e2:
        mov dword ptr [esi], ebx
        mov dword ptr [esi + 0x4], ebp
        mov dword ptr [esi + 0x198], ebp
        lea eax, dword ptr [esi + 0x28]
        mov ecx, 0xa
    L_4538f5:
        mov dword ptr [eax - 0x4], ebp
        mov dword ptr [eax], ebp
        add eax, 0x28
        dec ecx
        jnz L_4538f5
        mov dword ptr [esi + 0x1ac], ebp
        jmp L_453a5a
    L_45390b:
        cmp edi, 0x24f
        jz L_453a85
        cmp edi, 0x1c13
        jnz L_453a5a
        xor ecx, ecx
        lea eax, dword ptr [esi + 0x24]
    L_453928:
        test byte ptr [eax], 0x1
        jz L_453936
        inc ecx
        add eax, 0x28
        cmp ecx, 0xa
        jl L_453928
    L_453936:
        cmp ecx, 0xa
        jz L_453a85
        lea edx, dword ptr [ecx + ecx*4]
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x38], 0x0
        lea eax, dword ptr [esi + edx*8]
        lea edx, dword ptr [eax + 0x8]
        mov dword ptr [eax + 0x24], 0x1
        mov ebp, dword ptr [ebx]
        mov edi, edx
        mov dword ptr [edi], ebp
        mov ebp, dword ptr [ebx + 0x4]
        mov dword ptr [edi + 0x4], ebp
        mov ebx, dword ptr [ebx + 0x8]
        mov dword ptr [edi + 0x8], ebx
        mov ebx, dword ptr [esp + 0x50]
        mov edi, dword ptr [ebx + 0xc]
        mov dword ptr [eax + 0x14], edi
        mov edi, dword ptr [ebx + 0x10]
        mov dword ptr [eax + 0x18], edi
        mov edi, dword ptr [ebx + 0x14]
        mov dword ptr [eax + 0x1c], edi
        mov edi, dword ptr [ebx + 0x18]
        mov dword ptr [eax + 0x20], edi
        mov edi, dword ptr [esi + 0x198]
        inc edi
        mov dword ptr [esi + 0x198], edi
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x24], eax
        mov eax, dword ptr [edx + 0x4]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x28], eax
        mov eax, dword ptr [ebx + 0xc]
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x3c], eax
        mov eax, dword ptr [ebx + 0x24]
        cmp eax, 0x2
        jnz L_4539ef
        lea eax, dword ptr [esp + 0x15]
        mov edx, 0x4
        mov cl, 0xff
    L_4539d0:
        mov byte ptr [eax - 0x1], cl
        mov byte ptr [eax], 0x28
        mov byte ptr [eax + 0x1], cl
        mov byte ptr [eax + 0x2], cl
        add eax, 0x4
        dec edx
        jnz L_4539d0
        add esi, 0xc8
        push 0x8ac8
        jmp L_4539fb
    L_4539ef:
        lea eax, dword ptr [ecx + ecx*4 + 0x5]
        push 0x1008c8
        lea esi, dword ptr [esi + eax*8]
    L_4539fb:
        mov eax, dword ptr [esp + 0x40]
        lea ecx, dword ptr [esp + 0x18]
        push ecx
        push 0x3f333333
        push eax
        lea edx, dword ptr [esp + 0x34]
        push eax
        push edx
        push 0x10
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        mov dword ptr [esi], eax
        test eax, eax
        jz L_453a56
        push 0x10
        call dword ptr [table_5bb148_float]
        add esp, 0x4
        call dword ptr [__ftol]
        mov edi, eax
        call dword ptr [crt_rand_54e0bf]
        cdq
        idiv edi
        mov eax, dword ptr [esi]
        inc edx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fstp dword ptr [eax + 0x38]
    L_453a56:
        mov edi, dword ptr [esp + 0x4c]
    L_453a5a:
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x60]
        mov ecx, esp
        mov eax, dword ptr [esp + 0x54]
        push eax
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], ebx
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0x54]
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x30
        ret
    L_453a85:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x30
        ret
    }
}
RE_HOOK(0x4537c0, entry_b3_message_4537c0, "8b 4c 24 04 83 ec 30");

// Zeichenrückruf des sortierten Eintrags (siehe text_47.cpp, 0x479b20 als Rückruf von sorted_entry_add_38_535c60):
// vtbl74_call_479e00, bei g_5b1cd0 == g_5b1cd4 == 1 Rechteck und animierte Kachel (Tabelle 0x565ea4, Zeit 0x5b1eb4).
// naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x479b20
__declspec(naked) int __cdecl sorted_entry_draw_479b20(void* /*dev*/, void* /*a2*/, void* /*a3*/) {
    __asm {
        mov eax, dword ptr [esp + 0xc]
        mov ecx, dword ptr [esp + 0x8]
        sub esp, 0x30
        push ebp
        mov ebp, dword ptr [esp + 0x38]
        push edi
        push eax
        push ecx
        push ebp
        call dword ptr [vtbl74_call_479e00]
        mov eax, dword ptr ds:[0x5b1cd0]
        mov edi, 0x1
        add esp, 0xc
        cmp eax, edi
        jnz L_479de9
        cmp dword ptr ds:[0x5b1cd4], edi
        jnz L_479de9
        mov eax, dword ptr ds:[0x5b1cf0]
        push ebx
        xor ebx, ebx
        cmp eax, ebx
        jz L_479bd3
        mov edx, dword ptr [eax + 0xc]
        mov eax, dword ptr [edx + 0x2c]
        mov eax, dword ptr [eax + 0x8]
        cmp dword ptr [eax + 0x68], ebx
        jnz L_479b7c
        lea ecx, dword ptr [eax + 0x2c]
        mov eax, dword ptr [eax + 0x1c]
        jmp L_479b82
    L_479b7c:
        lea ecx, dword ptr [eax + 0x60]
        mov eax, dword ptr [eax + 0x24]
    L_479b82:
        mov edx, dword ptr ds:[0x5b1cdc]
        mov dword ptr [esp + 0x18], ebx
        mov dword ptr [esp + 0x14], edx
        and eax, 0xffffff
        fild qword ptr [esp + 0x14]
        or eax, 0x80000000
        mov dword ptr [esp + 0x18], ebx
        push eax
        mov eax, dword ptr ds:[0x5b1cd8]
        fadd dword ptr ds:[0x5b1cf8]
        push 0x40000000
        push ecx
        mov dword ptr [esp + 0x20], eax
        fstp dword ptr [esp]
        fild qword ptr [esp + 0x20]
        push ecx
        fadd dword ptr ds:[0x5b1cf4]
        fstp dword ptr [esp]
        push ecx
        push ebp
        call dword ptr [quad_submit_rect_53a780]
        add esp, 0x18
    L_479bd3:
        push esi
        mov esi, dword ptr ds:[0x5b1ccc]
        lea ecx, dword ptr [esi + esi*8]
        shl ecx, 0x2
        cmp dword ptr [ecx + 0x565ea4], edi
        jle L_479cca
        call dword ptr [frame_seconds_get]
        mov esi, dword ptr ds:[0x5b1ccc]
        fadd dword ptr ds:[0x5b1eb4]
        lea ecx, dword ptr [esi + esi*8]
        shl ecx, 0x2
        fcom dword ptr [ecx + 0x565eb8]
        fst dword ptr ds:[0x5b1eb4]
        fnstsw ax
        test ah, 0x41
        jnz L_479cc6
        mov edi, dword ptr [ecx + 0x565ea4]
        mov edx, dword ptr ds:[0x5b1eb8]
    L_479c26:
        fsub dword ptr [ecx + 0x565eb8]
        lea eax, dword ptr [edx + 0x1]
        cdq
        fcom dword ptr [ecx + 0x565eb8]
        idiv edi
        fnstsw ax
        test ah, 0x41
        jz L_479c26
        fstp dword ptr ds:[0x5b1eb4]
        mov dword ptr ds:[0x5b1eb8], edx
        mov edi, 0x1
    L_479c50:
        fild dword ptr ds:[0x5b1eb8]
        fmul dword ptr [ecx + 0x565eb0]
        fadd dword ptr [ecx + 0x565ea8]
        fst dword ptr [esp + 0x10]
        fld dword ptr [ecx + 0x565eac]
        fst dword ptr [esp + 0x14]
        fld st(1)
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x1
        jnz L_479caa
    L_479c7f:
        fxch st(1)
        fsub dword ptr ds:[0x55c30c]
        fxch st(1)
        fadd dword ptr [ecx + 0x565eb4]
        fld st(1)
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x1
        jz L_479c7f
        fst dword ptr [esp + 0x14]
        fxch st(1)
        fst dword ptr [esp + 0x10]
        fxch st(1)
    L_479caa:
        fstp st
        fadd dword ptr [ecx + 0x565eb0]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [ecx + 0x565eb4]
        fstp dword ptr [esp + 0x1c]
        jmp L_479cea
    L_479cc6:
        fstp st
        jmp L_479c50
    L_479cca:
        mov dword ptr [esp + 0x14], 0x0
        mov dword ptr [esp + 0x10], 0x0
        mov dword ptr [esp + 0x1c], 0x3f800000
        mov dword ptr [esp + 0x18], 0x3f800000
    L_479cea:
        fild dword ptr [ecx + 0x565e9c]
        mov edx, dword ptr ds:[0x5b1cd8]
        mov dword ptr [esp + 0x24], ebx
        mov dword ptr [esp + 0x20], edx
        mov eax, dword ptr ds:[0x5b1cdc]
        fiadd dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x20], eax
        mov dword ptr [esp + 0x24], ebx
        mov dword ptr [esp + 0x3c], 0x3fc00000
        mov dword ptr [esp + 0x30], 0x3fc00000
        push -0x1
        lea edx, dword ptr [esp + 0x1c]
        lea eax, dword ptr [esp + 0x14]
        fst dword ptr [esp + 0x38]
        fild dword ptr [ecx + 0x565ea0]
        fiadd dword ptr [esp + 0x24]
        fst dword ptr [esp + 0x50]
        fstp dword ptr [esp + 0x3c]
        fadd dword ptr ds:[0x55c75c]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x50]
        fadd dword ptr ds:[0x55c75c]
        fstp dword ptr [esp + 0x30]
        mov ecx, dword ptr [esi*4 + 0x5b1c50]
        push ecx
        push edx
        lea ecx, dword ptr [esp + 0x34]
        push eax
        lea edx, dword ptr [esp + 0x44]
        push ecx
        push edx
        call dword ptr [renderer_table]
        push eax
        call dword ptr [vtbl_ec_call_479ed0]
        mov eax, dword ptr ds:[0x5b1dfc]
        add esp, 0x1c
        cmp eax, ebx
        pop esi
        jz L_479dd3
        cmp dword ptr ds:[0x5b1e0c], edi
        jnz L_479dd3
        mov ecx, dword ptr ds:[0x5b1cdc]
        mov dword ptr [esp + 0x20], ebx
        mov dword ptr [esp + 0x1c], ecx
        mov edx, dword ptr ds:[0x5b1cd8]
        fild qword ptr [esp + 0x1c]
        push -0x1
        push 0x3f800000
        push ecx
        mov dword ptr [esp + 0x28], edx
        fadd dword ptr ds:[0x55c758]
        mov dword ptr [esp + 0x2c], ebx
        fstp dword ptr [esp]
        fild qword ptr [esp + 0x28]
        push ecx
        fstp dword ptr [esp]
        push eax
        push ebp
        push 0x5b1c30
        call dword ptr [text_box_draw_47a330]
        add esp, 0x1c
    L_479dd3:
        mov eax, dword ptr ds:[0x5b1e04]
        cmp eax, ebx
        pop ebx
        jz L_479de9
        push -0x1
        push eax
        push ebp
        call dword ptr [input_dispatch_833_all_4054b0]
        add esp, 0xc
    L_479de9:
        mov eax, edi
        pop edi
        pop ebp
        add esp, 0x30
        ret
    }
}
RE_HOOK(0x479b20, sorted_entry_draw_479b20, "8b 44 24 0c 8b 4c 24 08");

// Nachrichtenfunktion des Tabelleneintrags 0xfb (Demo, "Demo/Demo.b2d"): 1 legt Ansicht, Timer und Demo-Daten an,
// 2 räumt sie ab, 7 (*data == 2 und table_280_not_284_5334d0 mit 1 oder 0x39) und 0x1016 rufen
// input_dispatch_1014_p4_404210. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die
// Exe verglichen).
// FUNCTION: STTA 0x531420
__declspec(naked) int __cdecl demo_message_531420(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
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
        cmp ebx, 0x821
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        ja L_5316a7
        cmp ebx, 0x821
        jz L_5316d7
        cmp ebx, 0x7
        ja L_531677
        jz L_531632
        mov eax, ebx
        dec eax
        jz L_5314e4
        dec eax
        jnz L_5316d7
        call dword ptr [sound_stream_close_all_4f5230]
        push 0x0
        call dword ptr [send_15_479fc0]
        push 0x1
        call dword ptr [swap_5b1cd0_47a520]
        mov eax, dword ptr [esi + 0x10]
        add esp, 0x8
        test eax, eax
        jz L_531492
        push eax
        call dword ptr [object_with_children_free_539ca0]
        add esp, 0x4
    L_531492:
        mov eax, dword ptr [esi + 0x8]
        test eax, eax
        jz L_5314a9
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x8], 0x0
    L_5314a9:
        mov eax, dword ptr [esi + 0x4]
        test eax, eax
        jz L_5314c0
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [esi + 0x4], 0x0
    L_5314c0:
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_5314d5
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [esi], 0x0
    L_5314d5:
        push 0x1
        call dword ptr [swap_5b1cd4_47a540]
        add esp, 0x4
        jmp L_5316d7
    L_5314e4:
        push 0x1
        call dword ptr [message_deliver_814_404300]
        push 0x0
        call dword ptr [input_dispatch_17_47a170]
        push 0x1
        call dword ptr [swap_5b1cd4_47a540]
        push 0x0
        call dword ptr [swap_5b1cd0_47a520]
        add esp, 0x10
        call dword ptr [display_get]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x18]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x20]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x1c]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x24]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x10]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        push 0x0
        push 0x0
        push 0x0
        fstp dword ptr [esp + 0x20]
        call dword ptr [display_get]
        push eax
        push 0x0
        lea ecx, dword ptr [esp + 0x24]
        push 0x0
        lea edx, dword ptr [esp + 0x30]
        push ecx
        push edx
        push 0x41200000
        push 0x7
        call dword ptr [table_560990_entry]
        mov eax, dword ptr [eax + 0x10]
        add esp, 0x4
        push eax
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [esi], eax
        mov ecx, dword ptr [edi + 0x2c]
        push ecx
        push 0x0
        push 0x531700
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        push 0x1
        push 0x0
        push 0x1
        push edi
        mov dword ptr [esi + 0x4], eax
        call dword ptr [timer_add_537610]
        add esp, 0x48
        mov dword ptr [esi + 0x8], eax
        call dword ptr [display_get]
        push eax
        push 0x58d180
        call dword ptr [call_53a030_zero_53a010]
        add esp, 0x8
        mov dword ptr [esi + 0x10], eax
        mov ecx, ebp
        test ebp, ebp
        jnz L_5315f7
        mov ecx, 0x58d178
        mov dword ptr [esi + 0x18], 0x41f00000
        jmp L_5315fe
    L_5315f7:
        mov dword ptr [esi + 0x18], 0x41400000
    L_5315fe:
        push ecx
        push eax
        call dword ptr [list_4_find_by_name_539ed0]
        push edi
        mov dword ptr [esi + 0x14], eax
        call dword ptr [send_15_479fc0]
        mov eax, dword ptr [esp + 0x48]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_5316d7
        call dword ptr [sound_stream_close_all_4f5230]
        push 0x6
        call dword ptr [sound_stream_play_4f5260]
        add esp, 0x4
        jmp L_5316d7
    L_531632:
        mov edx, dword ptr [esp + 0x3c]
        mov eax, dword ptr [edx]
        sub eax, 0x2
        jnz L_5316d7
        mov esi, edx
        push 0x1
        push esi
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jnz L_531661
        push 0x39
        push esi
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_5316d7
    L_531661:
        push 0x40000000
        push 0x0
        push 0x0
        push 0x1
        push edi
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x14
        jmp L_5316d7
    L_531677:
        cmp ebx, 0x8
        jnz L_5316d7
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0xc]
        fst dword ptr [esi + 0xc]
        fcomp dword ptr [esi + 0x18]
        fnstsw ax
        test ah, 0x41
        jnz L_5316d7
        push 0x40000000
        push 0x0
        push 0x0
        push 0x1
        push edi
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x14
        jmp L_5316d7
    L_5316a7:
        cmp ebx, 0x82e
        ja L_5316ba
        jz L_5316d7
        mov eax, ebx
        sub eax, 0x822
        jmp L_5316d7
    L_5316ba:
        cmp ebx, 0x1016
        jnz L_5316d7
        cmp dword ptr [ebp + 0x8], 0x1
        jnz L_5316d7
        push 0x0
        push 0x0
        push 0x2
        push edi
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_5316d7:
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
RE_HOOK(0x531420, demo_message_531420, "83 ec 18 53 8b 5c 24 28");

// Nachrichtenfunktion C1M7_SS8 (Tabelleneintrag 0x4c): 1 liest Einheiten ("Troop%02d", "Body2") und trägt sie in die
// Sequenzeinträge (+0x90), 0xc13 schickt 0x27f an die Einheiten und Nachricht 2 an sich, 0xc14
// SETUNITMODE/DESTORY_UNIT. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe
// verglichen).
// FUNCTION: STTA 0x50a1c0
__declspec(naked) int __cdecl c1m7_ss8_message_50a1c0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x58
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x64]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x74]
        mov eax, dword ptr [ebp + 0x2c]
        cmp edi, 0xc13
        mov esi, dword ptr [eax + 0x8]
        ja L_50a3d1
        jz L_50a357
        mov eax, edi
        dec eax
        jz L_50a205
        dec eax
        jnz L_50a329
        push 0x5893b8
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_50a329
    L_50a205:
        mov eax, dword ptr [esp + 0x78]
        mov ecx, dword ptr [esp + 0x7c]
        mov dword ptr [esi + 0x8], eax
        push 0x2
        mov edx, dword ptr [ecx]
        push 0x589330
        push eax
        mov dword ptr [esi + 0xc], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov edx, dword ptr [ebp + 0x14]
        lea eax, dword ptr [esp + 0x1c]
        lea ecx, dword ptr [esp + 0x20]
        push eax
        push ecx
        push edx
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov eax, dword ptr [esp + 0x28]
        lea ebx, dword ptr [esi + 0x18]
        mov dword ptr [esi + 0x10], eax
        mov eax, dword ptr [esp + 0x2c]
        add esp, 0x18
        mov edx, 0x5
        mov ecx, dword ptr [eax]
        add eax, 0x4
        mov dword ptr [esi + 0x14], ecx
        mov ecx, ebx
    L_50a255:
        mov edi, dword ptr [eax]
        add eax, 0x4
        mov dword ptr [ecx], edi
        add ecx, 0x4
        dec edx
        jnz L_50a255
        mov edx, dword ptr [eax]
        mov eax, dword ptr [esi + 0x14]
        push eax
        mov dword ptr [esi + 0x2c], edx
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_50a29c
        mov ecx, dword ptr [esi + 0x8]
        push 0x575350
        push ecx
        call dword ptr [table_entry_by_name_51bb70]
        mov edx, dword ptr [eax + 0x40]
        add esp, 0x8
        and edx, 0xfffffffc
        mov dword ptr [eax + 0x90], edi
        or edx, 0x4
        mov dword ptr [eax + 0x40], edx
    L_50a29c:
        xor edi, edi
        mov ebp, ebx
    L_50a2a0:
        mov eax, dword ptr [ebp]
        push eax
        call dword ptr [send_11a_49ad60]
        mov ebx, eax
        add esp, 0x4
        test ebx, ebx
        jz L_50a2df
        lea ecx, dword ptr [edi + 0x1]
        push ecx
        push 0x5893ac
        call dword ptr [va_format]
        mov edx, dword ptr [esi + 0x8]
        push eax
        push edx
        call dword ptr [table_entry_by_name_51bb70]
        mov ecx, dword ptr [eax + 0x40]
        add esp, 0x10
        and ecx, 0xfffffffc
        mov dword ptr [eax + 0x90], ebx
        or ecx, 0x4
        mov dword ptr [eax + 0x40], ecx
    L_50a2df:
        inc edi
        add ebp, 0x4
        cmp edi, 0x5
        jc L_50a2a0
        mov edx, dword ptr [esi + 0x2c]
        push edx
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_50a321
        mov eax, dword ptr [esi + 0x8]
        push 0x5893a4
        push eax
        call dword ptr [table_entry_by_name_51bb70]
        add esp, 0x8
        test eax, eax
        jz L_50a321
        mov ecx, dword ptr [eax + 0x40]
        mov dword ptr [eax + 0x90], edi
        and ecx, 0xfffffffc
        or ecx, 0x4
        mov dword ptr [eax + 0x40], ecx
    L_50a321:
        mov ebp, dword ptr [esp + 0x6c]
    L_50a325:
        mov edi, dword ptr [esp + 0x74]
    L_50a329:
        mov eax, dword ptr [esp + 0x78]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x88]
        mov edx, esp
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], eax
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x7c]
        push edx
        push ebp
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_50a357:
        mov edx, dword ptr [esi + 0x14]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_50a37f
        mov eax, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x27f
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_50a37f:
        lea edi, dword ptr [esi + 0x18]
        mov ebx, 0x5
    L_50a387:
        mov ecx, dword ptr [edi]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_50a3ae
        mov edx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x27f
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_50a3ae:
        add edi, 0x4
        dec ebx
        jnz L_50a387
        mov eax, dword ptr [esi + 0x2c]
        push eax
        call dword ptr [send_11a_49ad60]
        push 0x0
        push 0x0
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x14
        jmp L_50a325
    L_50a3d1:
        cmp edi, 0xc14
        jnz L_50a329
        mov ebx, dword ptr [esp + 0x7c]
        mov eax, dword ptr [ebx + 0xc]
        sub eax, 0x0
        jz L_50a425
        dec eax
        jnz L_50a490
        push 0x589380
        call dword ptr [bt_log]
        mov eax, dword ptr [esp + 0x7c]
        add esp, 0x4
        mov edx, dword ptr [eax + 0x40]
        mov ecx, dword ptr [eax + 0x90]
        push 0x0
        and edx, 0xfffffffb
        push ecx
        push 0x114
        mov dword ptr [eax + 0x40], edx
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        jmp L_50a48d
    L_50a425:
        push 0x58935c
        call dword ptr [bt_log]
        mov ecx, dword ptr [ebx + 0x18]
        lea edx, dword ptr [esp + 0x44]
        lea eax, dword ptr [esp + 0x1c]
        push edx
        push eax
        push 0x56c64c
        push ecx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x14
        cmp eax, 0x2
        jnz L_50a490
        lea edx, dword ptr [esp + 0x18]
        push edx
        call dword ptr [state_name_index_427880]
        mov esi, eax
        lea eax, dword ptr [esp + 0x44]
        push eax
        call dword ptr [anim_name_index_427990]
        add esp, 0x8
        test esi, esi
        jl L_50a490
        test eax, eax
        jl L_50a490
        mov ecx, dword ptr [esp + 0x78]
        push eax
        push esi
        push 0x27e
        mov edx, dword ptr [ecx + 0x90]
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
    L_50a48d:
        add esp, 0x10
    L_50a490:
        mov ecx, dword ptr [ebx + 0x18]
        push ecx
        push 0x58934c
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_50a329
    }
}
RE_HOOK(0x50a1c0, c1m7_ss8_message_50a1c0, "83 ec 58 53 55 8b 6c 24 64");

// Rückruf von obj_sphere_walk2 (siehe text_54.cpp): transformiert und schneidet das Polygon des Knotens
// (matrix_transform_vec3_53c7d0, vec3_transform, tessellate_clip_53db10, pooled_block_to_list_53daa0). Rückgabe EAX wie
// im Original. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x54b1c0
__declspec(naked) int __cdecl sphere_walk_cb_54b1c0(void* /*a1*/, uint32_t /*a2*/, float /*a3*/, float /*a4*/,
                                                    int /*node*/) {
    __asm {
        sub esp, 0x50
        mov edx, dword ptr ds:[0x5d2560]
        lea eax, dword ptr [esp + 0x4]
        add edx, 0x2c
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x68]
        push eax
        lea ecx, dword ptr [edi + 0x4]
        push ecx
        push edx
        call dword ptr [matrix_transform_vec3_53c7d0]
        fld dword ptr [esp + 0x28]
        fcomp dword ptr ds:[0x55c360]
        add esp, 0xc
        fnstsw ax
        test ah, 0x41
        jnz L_54b48b
        mov esi, dword ptr [esp + 0x74]
        mov eax, dword ptr [esi + 0xc]
        test byte ptr [eax + 0xc], 0x40
        jz L_54b23b
        fld dword ptr [esp + 0x18]
        fmul dword ptr [eax + 0xc4]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [eax + 0xc0]
        faddp st(1), st
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [eax + 0xc8]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c33c]
        fnstsw ax
        test ah, 0x41
        jz L_54b48f
    L_54b23b:
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [esp + 0x1c]
        mov ebp, dword ptr [esp + 0x6c]
        test ebp, ebp
        fstp dword ptr [esp + 0x10]
        jbe L_54b291
        lea ebx, dword ptr [esp + 0x20]
        lea esi, dword ptr [esp + 0x30]
        add edi, 0x14
    L_54b25c:
        mov eax, dword ptr [edi]
        mov ecx, dword ptr [esp + 0x70]
        push esi
        lea eax, dword ptr [eax + eax*4]
        lea edx, dword ptr [ecx + eax*4]
        mov eax, dword ptr ds:[0x5d2560]
        add eax, 0x2c
        push edx
        push eax
        call dword ptr [vec3_transform]
        mov dword ptr [ebx], esi
        add esp, 0xc
        add esi, 0xc
        add edi, 0x4
        add ebx, 0x4
        dec ebp
        jnz L_54b25c
        mov esi, dword ptr [esp + 0x74]
        mov ebp, dword ptr [esp + 0x6c]
    L_54b291:
        mov ecx, dword ptr [esi + 0xc]
        xor edx, edx
        fld dword ptr ds:[0x55c3e8]
        mov eax, dword ptr [ecx + 0x9c]
        mov dword ptr [esp + 0x70], 0x0
        test eax, eax
        mov dword ptr [esp + 0x68], eax
        jbe L_54b32d
        xor ecx, ecx
    L_54b2b4:
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x14]
        mov eax, dword ptr [esi + 0xc]
        faddp st(1), st
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x1c]
        lea eax, dword ptr [ecx + eax*1 + 0x20]
        faddp st(1), st
        fld dword ptr [esp + 0x18]
        fmul dword ptr [eax + 0x4]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [eax]
        faddp st(1), st
        fsubp st(1), st
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x6c]
        mov edi, dword ptr [esp + 0x6c]
        fcomp st(1)
        mov dword ptr [eax + 0x8], edi
        fnstsw ax
        test ah, 0x1
        jz L_54b30a
        fstp st
        fld dword ptr [esp + 0x6c]
    L_54b30a:
        fld dword ptr [esp + 0x6c]
        fcomp dword ptr [esp + 0x70]
        fnstsw ax
        test ah, 0x41
        jnz L_54b321
        mov eax, dword ptr [esp + 0x6c]
        mov dword ptr [esp + 0x70], eax
    L_54b321:
        mov eax, dword ptr [esp + 0x68]
        inc edx
        add ecx, 0x1c
        cmp edx, eax
        jc L_54b2b4
    L_54b32d:
        mov ecx, dword ptr [esi + 0xc]
        fld dword ptr [ecx + 0xb4]
        fadd dword ptr [ecx + 0xac]
        fcomp st(1)
        fnstsw ax
        test ah, 0x41
        fstp st
        jnz L_54b48f
        fld dword ptr [ecx + 0xac]
        fsub dword ptr [ecx + 0xb4]
        fcomp dword ptr [esp + 0x70]
        fnstsw ax
        test ah, 0x1
        jz L_54b48f
        mov edx, dword ptr [ecx + 0xd0]
        mov eax, dword ptr [ecx + 0xcc]
        push edx
        push eax
        push 0x1
        lea edx, dword ptr [esp + 0x2c]
        push ebp
        lea eax, dword ptr [esp + 0x78]
        push edx
        push eax
        add ecx, 0x18
        push 0x1
        push ecx
        call dword ptr [tessellate_clip_53db10]
        mov ecx, dword ptr [esp + 0x88]
        add esp, 0x20
        cmp ecx, 0x2
        mov ebp, eax
        jbe L_54b48b
        mov eax, dword ptr ds:[0x5d28a0]
        lea edx, dword ptr [ecx + ecx*2]
        mov esi, dword ptr [eax + 0x8]
        lea edx, dword ptr [esi + edx*1 - 0x6]
        cmp edx, 0x80
        jbe L_54b3d8
        mov eax, dword ptr [esp + 0x74]
        mov ecx, dword ptr ds:[0x5c725c]
        add eax, 0x10
        push eax
        push ecx
        call dword ptr [pooled_block_to_list_53daa0]
        mov ecx, dword ptr [esp + 0x70]
        add esp, 0x8
        mov dword ptr ds:[0x5d28a0], eax
    L_54b3d8:
        test eax, eax
        jz L_54b48b
        mov ebx, 0x2
        cmp ecx, ebx
        jbe L_54b485
        lea edx, dword ptr [ebp + 0x10]
        jmp L_54b3f7
    L_54b3f2:
        mov eax, dword ptr ds:[0x5d28a0]
    L_54b3f7:
        mov ecx, dword ptr [eax + 0x8]
        add edx, 0x8
        lea esi, dword ptr [ecx*8]
        sub esi, ecx
        mov ecx, 0x7
        lea edi, dword ptr [eax + esi*4 + 0xc]
        mov esi, dword ptr [ebp]
        rep movsd
        mov eax, dword ptr ds:[0x5d28a0]
        mov ecx, dword ptr [eax + 0x8]
        inc ecx
        mov dword ptr [eax + 0x8], ecx
        mov ecx, dword ptr ds:[0x5d28a0]
        mov eax, dword ptr [ecx + 0x8]
        lea esi, dword ptr [eax*8]
        sub esi, eax
        lea edi, dword ptr [ecx + esi*4 + 0xc]
        mov esi, dword ptr [edx - 0x10]
        mov ecx, 0x7
        rep movsd
        mov eax, dword ptr ds:[0x5d28a0]
        mov ecx, dword ptr [eax + 0x8]
        inc ecx
        mov dword ptr [eax + 0x8], ecx
        mov ecx, dword ptr ds:[0x5d28a0]
        mov eax, dword ptr [ecx + 0x8]
        lea esi, dword ptr [eax*8]
        sub esi, eax
        lea edi, dword ptr [ecx + esi*4 + 0xc]
        mov esi, dword ptr [edx - 0x8]
        mov ecx, 0x7
        rep movsd
        mov eax, dword ptr ds:[0x5d28a0]
        mov edi, dword ptr [eax + 0x8]
        inc edi
        inc ebx
        mov dword ptr [eax + 0x8], edi
        mov eax, dword ptr [esp + 0x68]
        cmp ebx, eax
        jc L_54b3f2
    L_54b485:
        inc dword ptr ds:[0x864900]
    L_54b48b:
        mov esi, dword ptr [esp + 0x74]
    L_54b48f:
        mov edx, dword ptr [esi + 0xc]
        mov eax, dword ptr ds:[0x864900]
        pop edi
        mov esi, dword ptr [edx + 0xb8]
        cmp eax, esi
        pop esi
        sbb eax, eax
        pop ebp
        neg eax
        pop ebx
        add esp, 0x50
        ret
    }
}
RE_HOOK(0x54b1c0, sphere_walk_cb_54b1c0, "83 ec 50 8b 15 60 25 5d 00");

// Nachrichtenfunktion C2M6 Brücke (Tabelleneintrag 0x5d): 1 lädt Sequenz "Export/SSE/C2M6/bridge1.SSE" und Objekte
// (rock.pow, brokenbridge1.pow), 0xc13/0xc14 Sequenzereignisse ("C2M6SS1 killed!"), 2 räumt ab.
// naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x501850
__declspec(naked) int __cdecl c2m6_bridge_message_501850(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                         void* /*a5*/) {
    __asm {
        sub esp, 0x20
        push ebx
        mov ebx, dword ptr [esp + 0x28]
        push ebp
        mov ebp, dword ptr [esp + 0x38]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x3c]
        mov esi, dword ptr [eax + 0x8]
        cmp edi, 0xc13
        ja L_501a2d
        cmp edi, 0xc13
        jz L_501a1c
        mov eax, edi
        dec eax
        jz L_5018b4
        dec eax
        jnz L_5019f5
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_5018a2
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi], 0x0
    L_5018a2:
        push 0x587db0
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_5019f5
    L_5018b4:
        mov ecx, dword ptr [esp + 0x44]
        mov dword ptr [esi + 0xc], ebp
        push 0x3
        push 0x5879a0
        mov edx, dword ptr [ecx]
        push ebp
        mov dword ptr [esi + 0x10], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        push 0x1
        push 0x0
        push 0x1
        push ebx
        call dword ptr [timer_add_537610]
        mov dword ptr [esi], eax
        mov eax, dword ptr [ebx + 0x14]
        lea edi, dword ptr [esi + 0x1c]
        push 0x0
        push edi
        push eax
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov eax, dword ptr [edi]
        lea ecx, dword ptr [eax + eax*4]
        shl ecx, 0x4
        add ecx, 0x587a78
        push ecx
        call dword ptr [scripted_sequence_load_51ad50]
        mov edx, dword ptr [edi]
        mov dword ptr [esi + 0x20], eax
        shl edx, 0x4
        add edx, 0x587d48
        push edx
        push eax
        call dword ptr [table_entry_by_name_51bb70]
        mov ecx, dword ptr [eax + 0x7c]
        lea edx, dword ptr [esi + 0x24]
        add ecx, 0x20
        mov edi, dword ptr [ecx]
        mov dword ptr [edx], edi
        mov edi, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], edi
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [eax + 0x80]
        add edx, 0x18
        lea eax, dword ptr [esi + 0x30]
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov ecx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [edx + 0xc]
        mov dword ptr [esi + 0x40], 0x3f800000
        mov dword ptr [eax + 0xc], edx
        mov eax, dword ptr [esi + 0x20]
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x38
        lea ecx, dword ptr [esp + 0x34]
        push 0x3f800000
        push ecx
        call dword ptr [display_get]
        push eax
        push 0x56fcc0
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x10]
        rep stosd
        push eax
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x18], eax
        mov dword ptr [esp + 0x1c], eax
        mov dword ptr [esp + 0x20], eax
        mov dword ptr [esp + 0x24], eax
        mov dword ptr [esp + 0x28], eax
        mov dword ptr [esp + 0x2c], 0x3f800000
        mov dword ptr [esp + 0x30], 0x3f800000
        push eax
        lea edx, dword ptr [esp + 0x18]
        push edx
        push eax
        push eax
        mov eax, dword ptr [esp + 0x48]
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_arg7_540120]
        add esp, 0x1c
        mov dword ptr [esi + 0x14], eax
        test eax, eax
        jz L_5019f1
        mov ecx, dword ptr [esp + 0x44]
        mov eax, dword ptr [ecx]
        mov edx, dword ptr [eax + 0x40]
        and edx, 0xfffffffa
        or edx, 0x2
        mov dword ptr [eax + 0x40], edx
        mov ecx, dword ptr [esi + 0x14]
        mov dword ptr [eax + 0x8c], ecx
    L_5019f1:
        mov edi, dword ptr [esp + 0x3c]
    L_5019f5:
        mov edx, dword ptr [esp + 0x38]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x50]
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
        add esp, 0x20
        ret
    L_501a1c:
        push 0x0
        push 0x0
        push 0x2
        push ebx
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_5019f5
    L_501a2d:
        cmp edi, 0xc14
        jnz L_5019f5
        mov edx, dword ptr [esp + 0x44]
        mov eax, dword ptr [edx + 0xc]
        sub eax, 0x0
        jz L_501aa4
        dec eax
        jz L_501a55
        dec eax
        jnz L_5019f5
        mov eax, dword ptr [esi + 0x14]
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        jmp L_5019f5
    L_501a55:
        mov ecx, dword ptr [esi + 0x1c]
        shl ecx, 0x6
        add ecx, 0x587b68
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [tree_find_by_key_field_ec_54a410]
        add esp, 0x8
        test eax, eax
        jz L_501a78
        or dword ptr [eax + 0x20], 0x4
    L_501a78:
        mov edx, dword ptr [esi + 0x1c]
        shl edx, 0x6
        add edx, 0x587c28
        push edx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [tree_find_by_key_field_ec_54a410]
        add esp, 0x8
        test eax, eax
        jz L_5019f5
        and dword ptr [eax + 0x20], 0xfffffffb
        jmp L_5019f5
    L_501aa4:
        mov eax, dword ptr [esi + 0x1c]
        mov ecx, dword ptr ds:[0x5d20fc]
        shl eax, 0x4
        add eax, 0x587ce8
        push eax
        push ecx
        call dword ptr [node_foreach_others_set_flag31_4f15d0]
        add esp, 0x8
        lea edx, dword ptr [esp + 0x34]
        push 0x3f800000
        push edx
        call dword ptr [display_get]
        push eax
        mov eax, dword ptr [esi + 0x1c]
        shl eax, 0x6
        add eax, 0x5879b8
        push eax
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov edx, dword ptr [esp + 0x44]
        add esp, 0x10
        lea ecx, dword ptr [esi + 0x24]
        push 0x0
        push 0x0
        push ecx
        push 0x0
        push 0x0
        push edx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_arg7_540120]
        push 0x0
        push 0x0
        push eax
        mov dword ptr [esi + 0x18], eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x18]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push 0x0
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [esi + 0x1c]
        mov edx, dword ptr [esi + 0x18]
        shl ecx, 0x4
        add esp, 0x44
        add ecx, 0x587ce8
        push ecx
        push edx
        call dword ptr [set_name_field_148_542720]
        add esp, 0x8
        jmp L_5019f5
    }
}
RE_HOOK(0x501850, c2m6_bridge_message_501850, "83 ec 20 53 8b 5c 24 28");

// Nachrichtenfunktion des Tabelleneintrags 0x33: 1 legt Ansicht und Timer an, 2 räumt ab, 8 mit frame_seconds_get
// (atan_ratio_tan_tan_535640, store_angles_tan_52cf80), 0x1016 und 0x1213 bis 0x1216 (zwei Sprungtabellen als cmp/je).
// naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x52ca80
__declspec(naked) int __cdecl entry_33_message_52ca80(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x18
        push ebx
        mov ebx, dword ptr [esp + 0x2c]
        push ebp
        mov ebp, dword ptr [esp + 0x24]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov edi, dword ptr [esp + 0x34]
        cmp edi, 0x1016
        mov esi, dword ptr [eax + 0x8]
        ja L_52ccdd
        cmp edi, 0x1016
        jz L_52ccc9
        lea eax, dword ptr [edi - 0x1]
        cmp eax, 0x7
        ja L_52cca2
        cmp eax, 0
        je L_52cac4
        cmp eax, 1
        je L_52cb93
        cmp eax, 2
        je L_52cca2
        cmp eax, 3
        je L_52cca2
        cmp eax, 4
        je L_52cca2
        cmp eax, 5
        je L_52cca2
        cmp eax, 6
        je L_52cca2
        cmp eax, 7
        je L_52cbdf
        int 3  // Sprungtabelle 0x52cd80 (8 Einträge), eax vorher geprüft
    L_52cac4:
        call dword ptr [display_get]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x18]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x20]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x1c]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x24]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x10]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        push 0x0
        push 0x0
        push 0x0
        fstp dword ptr [esp + 0x20]
        call dword ptr [display_get]
        push eax
        push 0x0
        lea ecx, dword ptr [esp + 0x24]
        push 0x0
        lea edx, dword ptr [esp + 0x30]
        push ecx
        push edx
        push 0x41200000
        push 0x3
        call dword ptr [table_560990_entry]
        mov eax, dword ptr [eax + 0x10]
        add esp, 0x4
        push eax
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [esi], eax
        mov ecx, dword ptr [ebp + 0x2c]
        push ecx
        push 0x0
        push 0x52cdb0
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        push 0x1
        push 0x0
        push 0x1
        push ebp
        mov dword ptr [esi + 0x4], eax
        call dword ptr [timer_add_537610]
        add esp, 0x48
        mov dword ptr [esi + 0x8], eax
        jmp L_52cca2
    L_52cb93:
        mov eax, dword ptr [esi + 0x8]
        test eax, eax
        jz L_52cbaa
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x8], 0x0
    L_52cbaa:
        mov eax, dword ptr [esi + 0x4]
        test eax, eax
        jz L_52cbc1
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [esi + 0x4], 0x0
    L_52cbc1:
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_52cca2
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [esi], 0x0
        jmp L_52cca2
    L_52cbdf:
        call dword ptr [frame_seconds_get]
        fdiv dword ptr [esi + 0x18]
        fld dword ptr [esi + 0x10]
        fcomp dword ptr [esi + 0x14]
        fnstsw ax
        test ah, 0x40
        jnz L_52cd78
        fld dword ptr [esi + 0x10]
        fcomp dword ptr [esi + 0x14]
        fnstsw ax
        test ah, 0x1
        jz L_52cc1d
        fadd dword ptr [esi + 0x10]
        fst dword ptr [esi + 0x10]
        fcomp dword ptr [esi + 0x14]
        fnstsw ax
        test ah, 0x41
        jnz L_52cc33
        mov edx, dword ptr [esi + 0x14]
        mov dword ptr [esi + 0x10], edx
        jmp L_52cc33
    L_52cc1d:
        fsubr dword ptr [esi + 0x10]
        fst dword ptr [esi + 0x10]
        fcomp dword ptr [esi + 0x14]
        fnstsw ax
        test ah, 0x1
        jz L_52cc33
        mov eax, dword ptr [esi + 0x14]
        mov dword ptr [esi + 0x10], eax
    L_52cc33:
        fld dword ptr [esi + 0x10]
        fmul dword ptr ds:[0x55c3ec]
        fsubr dword ptr ds:[0x55c4c4]
        fmul dword ptr ds:[0x55c368]
        fstp dword ptr [esp + 0x2c]
        mov edi, dword ptr [esp + 0x2c]
        push edi
        call dword ptr [display_get]
        push eax
        call dword ptr [atan_ratio_tan_tan_535640]
        fstp dword ptr [esp + 0x34]
        mov ecx, dword ptr [esp + 0x34]
        add esp, 0x8
        push edi
        push ecx
        call dword ptr [global_5b7e94_get]
        push eax
        call dword ptr [store_angles_tan_52cf80]
        fld dword ptr [esi + 0x10]
        fcomp dword ptr [esi + 0x14]
        add esp, 0xc
        fnstsw ax
        test ah, 0x40
        jz L_52cc9e
        fld dword ptr [esi + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jz L_52cc9e
        push 0x1
        call dword ptr [set_input_locked_52cfe0]
        add esp, 0x4
    L_52cc9e:
        mov edi, dword ptr [esp + 0x34]
    L_52cca2:
        mov eax, dword ptr [esp + 0x30]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x48]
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
        add esp, 0x18
        ret
    L_52ccc9:
        push 0x0
        push 0x2
        push 0x0
        push 0x0
        push 0x0
        call dword ptr [input_dispatch_1014_4041a0]
        add esp, 0x14
        jmp L_52cca2
    L_52ccdd:
        lea eax, dword ptr [edi - 0x1213]
        cmp eax, 0x3
        ja L_52cca2
        cmp eax, 0
        je L_52ccef
        cmp eax, 1
        je L_52cd1c
        cmp eax, 2
        je L_52cd50
        cmp eax, 3
        je L_52cd60
        int 3  // Sprungtabelle 0x52cda0 (4 Einträge), eax vorher geprüft
    L_52ccef:
        cmp dword ptr [ebx], 0x0
        jnz L_52cd03
        mov dword ptr [esi + 0x14], 0x0
        mov edx, dword ptr [ebx + 0x4]
        mov dword ptr [esi + 0x18], edx
        jmp L_52cca2
    L_52cd03:
        mov dword ptr [esi + 0x14], 0x3f800000
        mov eax, dword ptr [ebx + 0x4]
        push 0x0
        mov dword ptr [esi + 0x18], eax
        call dword ptr [set_input_locked_52cfe0]
        add esp, 0x4
        jmp L_52cca2
    L_52cd1c:
        fld dword ptr [esi + 0x10]
        fcomp dword ptr [esi + 0x14]
        fnstsw ax
        test ah, 0x40
        jz L_52cd43
        fld dword ptr [esi + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jz L_52cd43
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x18
        ret
    L_52cd43:
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0x18
        ret
    L_52cd50:
        fld dword ptr [esi + 0x10]
        fmul dword ptr ds:[0x55c6a0]
        fstp dword ptr [ebx]
        jmp L_52cca2
    L_52cd60:
        call dword ptr [display_get]
        fld dword ptr [esi + 0x10]
        fmul dword ptr ds:[0x55c6a0]
        fsubr dword ptr [eax + 0x14]
        fstp dword ptr [ebx]
        jmp L_52cca2
    L_52cd78:
        fstp st
        jmp L_52cca2
    }
}
RE_HOOK(0x52ca80, entry_33_message_52ca80, "83 ec 18 53 8b 5c 24 2c");

// Nachrichtenfunktion des Tabelleneintrags 0x7d ("sprites/effects/flare01.ppm"): 1 legt Sprite und Timer an,
// 8 mit indirektem Aufruf [reg+0x7c], 0xc14 Sequenzereignis, 2 räumt ab.
// naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4fb3b0
__declspec(naked) int __cdecl flare_message_4fb3b0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                   void* /*a5*/) {
    __asm {
        sub esp, 0x3c
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x50]
        mov ebx, dword ptr [esp + 0x5c]
        mov ebp, dword ptr [esp + 0x60]
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x58]
        cmp eax, 0x8
        ja L_4fb5c7
        cmp eax, 0x8
        jz L_4fb593
        dec eax
        jz L_4fb433
        dec eax
        jnz L_4fb69c
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_4fb3fe
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi], 0x0
    L_4fb3fe:
        mov eax, dword ptr [esi + 0x18]
        test eax, eax
        jz L_4fb415
        push eax
        call dword ptr [list_delete_safe]
        add esp, 0x4
        mov dword ptr [esi + 0x18], 0x0
    L_4fb415:
        mov esi, dword ptr [esi + 0x20]
        test esi, esi
        jz L_4fb69c
        push 0x1
        push esi
        push 0x1c14
        call dword ptr [global_5b7ee4_get]
        push eax
        jmp L_4fb694
    L_4fb433:
        mov dword ptr [esi + 0x8], ebx
        mov ecx, dword ptr [ebp]
        push 0x1
        push 0x5872c0
        push ebx
        mov dword ptr [esi + 0xc], ecx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        push 0x1
        push 0x0
        push 0x1
        push edi
        call dword ptr [timer_add_537610]
        add esp, 0x1c
        mov dword ptr [esi], eax
        lea edi, dword ptr [esi + 0x1c]
        call dword ptr [display_get]
        mov edx, dword ptr [eax + 0x74]
        push 0x1
        push edi
        push 0x5872ec
        mov ebp, dword ptr [edx + 0x8]
        call dword ptr [display_get]
        push eax
        call dword ptr [ebp + 0x7c]
        mov dword ptr [esp + 0x20], 0x3f800000
        mov eax, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x24], 0x3f800000
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], eax
        lea edx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], ecx
        push 0x3f800000
        lea eax, dword ptr [esp + 0x24]
        push edx
        lea ecx, dword ptr [esp + 0x38]
        push eax
        mov eax, dword ptr [edi]
        lea edx, dword ptr [esp + 0x44]
        push ecx
        push edx
        push 0x667
        push eax
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x4c], 0x3f800000
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x60], 0x0
        mov dword ptr [esp + 0x64], 0x0
        mov dword ptr [esp + 0x68], 0x0
        mov dword ptr [esp + 0x6c], 0x0
        mov dword ptr [esp + 0x70], 0x0
        mov dword ptr [esp + 0x74], 0x3ea8f5c3
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        lea ecx, dword ptr [esp + 0x30]
        mov dword ptr [esi + 0x10], eax
        push 0x108a80
        push 0x0
        push 0x3f000000
        push 0x40000000
        push 0x40000000
        push ecx
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        mov dword ptr [esi + 0x18], eax
        xor eax, eax
        mov cl, 0xff
    L_4fb54e:
        mov edx, dword ptr [esi + 0x18]
        add eax, 0x4
        cmp eax, 0x10
        mov byte ptr [edx + eax*1 + 0x44], cl
        mov edx, dword ptr [esi + 0x18]
        mov byte ptr [edx + eax*1 + 0x45], cl
        mov edx, dword ptr [esi + 0x18]
        mov byte ptr [edx + eax*1 + 0x46], cl
        mov edx, dword ptr [esi + 0x18]
        mov byte ptr [edx + eax*1 + 0x47], cl
        jl L_4fb54e
        push esi
        call dword ptr [smoke_sprite_add_4fb970]
        lea eax, dword ptr [esp + 0x34]
        push eax
        push esi
        call dword ptr [send_1c13_via_5b7ee4_4fba10]
        mov edi, dword ptr [esp + 0x5c]
        mov ebp, dword ptr [esp + 0x6c]
        add esp, 0xc
        jmp L_4fb69c
    L_4fb593:
        mov ecx, dword ptr [esi + 0xc]
        mov edx, dword ptr [esi + 0x18]
        add ecx, 0x44
        push ecx
        push edx
        call dword ptr [copy_vec3_to_14_4554b0]
        mov eax, dword ptr [esi + 0xc]
        mov ecx, dword ptr [esi + 0x20]
        add eax, 0x44
        add esp, 0x8
        add ecx, 0x14
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        jmp L_4fb69c
    L_4fb5c7:
        sub eax, 0xc13
        jz L_4fb68d
        dec eax
        jnz L_4fb69c
        mov eax, dword ptr [ebp + 0xc]
        test eax, eax
        jnz L_4fb67a
        mov edx, dword ptr [ebp + 0x18]
        lea ecx, dword ptr [esp + 0x50]
        push ecx
        push 0x569208
        push edx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_4fb67a
        mov eax, dword ptr [esi + 0x18]
        test eax, eax
        jz L_4fb616
        push eax
        call dword ptr [list_delete_safe]
        add esp, 0x4
        mov dword ptr [esi + 0x18], 0x0
    L_4fb616:
        mov eax, dword ptr [esp + 0x50]
        mov ecx, dword ptr [esi + 0x10]
        push 0x100a80
        push 0x0
        push 0x3f000000
        push eax
        push eax
        lea eax, dword ptr [esp + 0x44]
        push eax
        push ecx
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x60], 0x0
        mov dword ptr [esp + 0x64], 0x3f800000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        mov dword ptr [esi + 0x18], eax
    L_4fb67a:
        mov edx, dword ptr [ebp + 0x18]
        push edx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_4fb69c
    L_4fb68d:
        push 0x0
        push 0x0
        push 0x2
        push edi
    L_4fb694:
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4fb69c:
        mov ecx, dword ptr [esp + 0x58]
        mov edx, dword ptr [esp + 0x54]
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
        add esp, 0x3c
        ret
    }
}
RE_HOOK(0x4fb3b0, flare_message_4fb3b0, "83 ec 3c 53 55 56");

// Nachrichtenfunktion des Tabelleneintrags 0x3a ("sprites/effects/fadeblank.ppm"): 1 und 2
// Ansicht und Timer, 8 mit frame_seconds_get und sound_set_sfx_master_volume_4f5720, 0xe13, 0x1013 bis 0x1018
// (Sprungtabelle). naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe
// verglichen).
// FUNCTION: STTA 0x403b00
__declspec(naked) int __cdecl fadeblank_message_403b00(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                       void* /*a5*/) {
    __asm {
        sub esp, 0x20
        push ebx
        mov ebx, dword ptr [esp + 0x30]
        push ebp
        push esi
        mov ebp, dword ptr [esp + 0x3c]
        push edi
        mov edi, dword ptr [esp + 0x34]
        cmp ebx, 0x1013
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        ja L_403da9
        cmp ebx, 0x1013
        jz L_403d9c
        cmp ebx, 0x8
        ja L_403d6c
        jz L_403c90
        mov eax, ebx
        dec eax
        jz L_403b9a
        dec eax
        jnz L_403d3e
        mov eax, dword ptr [esi + 0xc]
        test eax, eax
        jz L_403b63
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0xc], 0x0
    L_403b63:
        mov eax, dword ptr [esi + 0x8]
        test eax, eax
        jz L_403b7a
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [esi + 0x8], 0x0
    L_403b7a:
        mov eax, dword ptr [esi + 0x4]
        test eax, eax
        jz L_403d3e
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [esi + 0x4], 0x0
        jmp L_403d3e
    L_403b9a:
        mov dword ptr ds:[0x5b1bb0], edi
        mov dword ptr [esi], edi
        call dword ptr [display_get]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x20]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x28]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x24]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x2c]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x10]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        push 0x0
        push 0x0
        push 0x0
        fstp dword ptr [esp + 0x20]
        call dword ptr [display_get]
        push eax
        push 0x0
        lea ecx, dword ptr [esp + 0x24]
        push 0x0
        lea edx, dword ptr [esp + 0x38]
        push ecx
        push edx
        push 0x41200000
        push 0x1
        call dword ptr [table_560990_entry]
        mov eax, dword ptr [eax + 0x10]
        add esp, 0x4
        push eax
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [esi + 0x4], eax
        mov ecx, dword ptr [edi + 0x2c]
        push ecx
        push 0x0
        push 0x403e30
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        push 0x1
        push 0x0
        push 0x1
        push edi
        mov dword ptr [esi + 0x8], eax
        call dword ptr [timer_add_537610]
        add esp, 0x48
        mov dword ptr [esi + 0xc], eax
        call dword ptr [input_dispatch_1014_zero_4041f0]
        push 0x1
        call dword ptr [input_dispatch_1018_1017_404250]
        push 0x0
        push 0x0
        push 0xe13
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x14
        jmp L_403d3e
    L_403c90:
        mov eax, dword ptr [esi + 0x14]
        dec eax
        jnz L_403d3e
        call dword ptr [frame_seconds_get]
        fdiv dword ptr [esi + 0x30]
        mov eax, dword ptr [esi + 0x18]
        mov edx, dword ptr [esi + 0x14]
        mov ecx, dword ptr [esi + 0x1c]
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x10], edx
        mov edx, dword ptr [esi + 0x20]
        mov dword ptr [esp + 0x18], ecx
        mov dword ptr [esp + 0x1c], edx
        fld dword ptr [esi + 0x28]
        fcomp dword ptr [esi + 0x2c]
        fnstsw ax
        test ah, 0x40
        jz L_403cf1
        fstp st
        call dword ptr [input_dispatch_1014_zero_4041f0]
        mov eax, dword ptr [esp + 0x14]
        test eax, eax
        jz L_403d3e
        lea ecx, dword ptr [esp + 0x10]
        push 0x0
        push ecx
        push 0x1016
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_403d3e
    L_403cf1:
        fld dword ptr [esi + 0x28]
        fcomp dword ptr [esi + 0x2c]
        fnstsw ax
        test ah, 0x1
        jz L_403d16
        fadd dword ptr [esi + 0x28]
        fst dword ptr [esi + 0x28]
        fcomp dword ptr [esi + 0x2c]
        fnstsw ax
        test ah, 0x41
        jnz L_403d2c
        mov edx, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0x28], edx
        jmp L_403d2c
    L_403d16:
        fsubr dword ptr [esi + 0x28]
        fst dword ptr [esi + 0x28]
        fcomp dword ptr [esi + 0x2c]
        fnstsw ax
        test ah, 0x1
        jz L_403d2c
        mov eax, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0x28], eax
    L_403d2c:
        cmp dword ptr [esi + 0x24], 0x1
        jnz L_403d65
        mov ecx, dword ptr [esi + 0x28]
        push ecx
    L_403d36:
        call dword ptr [sound_set_sfx_master_volume_4f5720]
        add esp, 0x4
    L_403d3e:
        mov ecx, dword ptr [esp + 0x38]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x50]
        mov edx, esp
        push ecx
        push edi
        mov dword ptr [edx], ebx
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
    L_403d5d:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x20
        ret
    L_403d65:
        push 0x3f800000
        jmp L_403d36
    L_403d6c:
        cmp ebx, 0xe13
        jnz L_403d3e
        call dword ptr [renderer_table]
        add esi, 0x10
        push 0x1
        mov edx, eax
        push esi
        push 0x560af8
        mov dword ptr [esp + 0x40], edx
        call dword ptr [display_get]
        mov edx, dword ptr [esp + 0x40]
        push eax
        call dword ptr [edx + 0x7c]
        add esp, 0x10
        jmp L_403d3e
    L_403d9c:
        mov eax, dword ptr ds:[0x5b1bb0]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x20
        ret
    L_403da9:
        lea eax, dword ptr [ebx - 0x1014]
        cmp eax, 0x4
        ja L_403d3e
        cmp eax, 0
        je L_403dbb
        cmp eax, 1
        je L_403dfe
        cmp eax, 2
        je L_403d3e
        cmp eax, 3
        je L_403e09
        cmp eax, 4
        je L_403e11
        int 3  // Sprungtabelle 0x403e1c (5 Einträge), eax vorher geprüft
    L_403dbb:
        mov edx, dword ptr [esp + 0x40]
        mov eax, dword ptr [esi + 0x14]
        lea ecx, dword ptr [esi + 0x14]
        mov ebx, dword ptr [edx]
        mov edi, ecx
        mov dword ptr [edi], ebx
        mov ebx, dword ptr [edx + 0x4]
        mov dword ptr [edi + 0x4], ebx
        mov ebx, dword ptr [edx + 0x8]
        mov dword ptr [edi + 0x8], ebx
        mov edx, dword ptr [edx + 0xc]
        mov dword ptr [edi + 0xc], edx
        mov ecx, dword ptr [ecx]
        dec ecx
        jnz L_403d5d
        mov ecx, dword ptr [esp + 0x44]
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [esi + 0x2c], edx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esi + 0x30], ecx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x20
        ret
    L_403dfe:
        mov eax, dword ptr [esi + 0x14]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x20
        ret
    L_403e09:
        mov dword ptr [esi + 0x24], ebp
        jmp L_403d3e
    L_403e11:
        mov eax, dword ptr [esi + 0x24]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x20
        ret
    }
}
RE_HOOK(0x403b00, fadeblank_message_403b00, "83 ec 20 53 8b 5c 24 30");

// Nachrichtenfunktion des Tabelleneintrags 0xa5 ("sprites/effects/larval_phlegm.ppm"): 1 und 2 Knoten
// anlegen/freigeben, 0x10, 0x216, 0x23b bis 0x24f (Sprungtabelle über Bytetabelle 0x46143c, als cmp/je auf EDX), u. a.
// beam_quad_draw_expire_460cb0. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die
// Exe verglichen).
// FUNCTION: STTA 0x461110
__declspec(naked) int __cdecl larval_phlegm_message_461110(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                           void* /*a5*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0x5c
        mov ecx, dword ptr [eax + 0x2c]
        push ebp
        mov ebp, dword ptr [esp + 0x6c]
        push esi
        mov esi, dword ptr [ecx + 0x8]
        cmp ebp, 0x23b
        push edi
        ja L_46130f
        jz L_461210
        cmp ebp, 0x10
        ja L_4611fb
        jz L_4611d4
        mov eax, ebp
        dec eax
        jz L_461195
        dec eax
        jnz L_461164
        mov eax, dword ptr [esi + 0x58]
        test eax, eax
        jz L_461164
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x58], 0x0
    L_461164:
        mov edx, dword ptr [esp + 0x78]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x88]
        mov ecx, esp
        mov dword ptr [ecx], ebp
        mov dword ptr [ecx + 0x4], edx
        mov edx, dword ptr [esp + 0x78]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x7c]
        push ecx
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
    L_46118e:
        pop edi
        pop esi
        pop ebp
        add esp, 0x5c
        ret
    L_461195:
        mov edx, dword ptr [esp + 0x78]
        mov dword ptr [esi], edx
        call dword ptr [display_get]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esi + 0x10]
        push 0x1
        push ecx
        mov edi, dword ptr [eax + 0x8]
        push 0x5653e8
        call dword ptr [display_get]
        push eax
        call dword ptr [edi + 0x7c]
        add esp, 0x10
        mov dword ptr [esi + 0x54], 0x0
        mov dword ptr [esi + 0x58], 0x0
        mov dword ptr [esi + 0x4], 0x0
        jmp L_461164
    L_4611d4:
        mov edx, dword ptr [esp + 0x78]
        mov eax, dword ptr [edx + 0x10]
        dec eax
        jnz L_461164
        mov eax, dword ptr [esi + 0x10]
        push esi
        push 0x1c
        lea ecx, dword ptr [esi + 0x54]
        push eax
        add esi, 0x3c
        push ecx
        push esi
        push edx
        call dword ptr [beam_quad_draw_expire_460cb0]
        add esp, 0x18
        jmp L_461164
    L_4611fb:
        cmp ebp, 0x216
        jnz L_461164
    L_461207:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        add esp, 0x5c
        ret
    L_461210:
        mov eax, dword ptr [esi + 0x58]
        test eax, eax
        jnz L_461164
        mov eax, dword ptr [esp + 0x78]
        push eax
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_461164
        mov edx, dword ptr [edi + 0xcc]
        lea ecx, dword ptr [esp + 0x10]
        push 0x0
        push ecx
        push 0x24d
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi]
        push 0x0
        push 0x0
        push 0x216
        mov ecx, dword ptr [eax + 0xf8]
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x20
        test eax, eax
        jz L_461164
        lea ecx, dword ptr [esp + 0xc]
        lea edx, dword ptr [esp + 0x28]
        push ecx
        push edx
        push -0x1
        push 0x0
        push 0xa
        push eax
        call dword ptr [fn_541430]
        add esp, 0x18
        test eax, eax
        jz L_461164
        mov eax, dword ptr [esp + 0x58]
        mov ecx, dword ptr [esp + 0x5c]
        mov edx, dword ptr [esp + 0x60]
        mov dword ptr [esp + 0x1c], eax
        mov dword ptr [esp + 0x20], ecx
        mov ecx, dword ptr [esp + 0x1c]
        lea eax, dword ptr [esi + 0x3c]
        mov dword ptr [esp + 0x24], edx
        mov edx, dword ptr [esp + 0x20]
        mov dword ptr [esi + 0x4], edi
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esi + 0x54], 0x0
        mov dword ptr [eax + 0x4], edx
        lea edx, dword ptr [esi + 0x48]
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esp + 0x10]
        mov ecx, dword ptr [esp + 0x14]
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
        mov eax, dword ptr [esi + 0x58]
        test eax, eax
        jnz L_461164
        mov ecx, dword ptr [esp + 0x6c]
        push 0x1
        push 0x1
        push 0x0
        push ecx
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [esi + 0x58], eax
        jmp L_461164
    L_46130f:
        lea eax, dword ptr [ebp - 0x23f]
        cmp eax, 0x10
        ja L_461164
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_46143c]
        cmp edx, 0
        je L_46132d
        cmp edx, 1
        je L_461207
        cmp edx, 2
        je L_461420
        cmp edx, 3
        je L_461164
        int 3  // Sprungtabelle 0x46142c (4 Einträge), edx vorher geprüft
    L_46132d:
        xor edi, edi
        call dword ptr [send_122_49ab00]
        mov esi, dword ptr [esi]
        mov ecx, dword ptr [esi + 0xf8]
        test ecx, ecx
        jz L_461414
        test eax, eax
        jz L_461414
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
        fld dword ptr [esi + 0x88]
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
        jz L_4613a4
        mov edi, 0x4
    L_4613a4:
        mov eax, dword ptr [esp + 0x10]
        mov ecx, dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x1c], eax
        lea eax, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x20], ecx
        push eax
        mov dword ptr [esp + 0x28], edx
        call dword ptr [vec3_normalize_53ca50]
        mov eax, dword ptr [esp + 0x80]
        add esp, 0x4
        test eax, eax
        fstp st
        jz L_4613fe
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
        jz L_4613fe
        or edi, 0x20
    L_4613fe:
        test edi, edi
        mov eax, 0x1
        jz L_46118e
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        add esp, 0x5c
        ret
    L_461414:
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        add esp, 0x5c
        ret
    L_461420:
        pop edi
        pop esi
        mov eax, 0xd6
        pop ebp
        add esp, 0x5c
        ret
    }
}
RE_HOOK(0x461110, larval_phlegm_message_461110, "8b 44 24 04 83 ec 5c");

// Nachrichtenfunktion des Tabelleneintrags 0x31: 1 legt Ansicht und Timer an, 2 räumt ab, 8 zählt die Zeit,
// 0x81f, 0x821 bis 0x823, 0x82e und 0x1016 Eingaben und Texte (locale_get_string_offset).
// naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x52a450
__declspec(naked) int __cdecl entry_31_message_52a450(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x18
        push ebx
        mov ebx, dword ptr [esp + 0x20]
        push esi
        push edi
        mov eax, dword ptr [ebx + 0x2c]
        mov edi, dword ptr [esp + 0x30]
        cmp edi, 0x821
        mov esi, dword ptr [eax + 0x8]
        ja L_52a6b9
        jz L_52a68a
        cmp edi, 0x7
        ja L_52a65f
        jz L_52a744
        mov eax, edi
        dec eax
        jz L_52a523
        dec eax
        jnz L_52a744
        push 0x1
        call dword ptr [message_deliver_814_404300]
        mov ecx, dword ptr [esi + 0x14]
        push ecx
        call dword ptr [send_15_479fc0]
        mov eax, dword ptr [esi]
        mov edx, dword ptr [eax]
        mov eax, dword ptr [eax + 0x10]
        push edx
        mov ecx, dword ptr [eax + 0x10]
        mov edx, dword ptr [ecx + 0x80]
        push edx
        call dword ptr [node_reparent_list_405710]
        mov eax, dword ptr [esi]
        push 0x0
        mov ecx, dword ptr [eax + 0x10]
        mov edx, dword ptr [ecx + 0x10]
        mov eax, dword ptr [edx + 0x80]
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [esi + 0xc]
        add esp, 0x18
        test eax, eax
        jz L_52a4ec
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0xc], 0x0
    L_52a4ec:
        mov eax, dword ptr [esi + 0x8]
        test eax, eax
        jz L_52a503
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [esi + 0x8], 0x0
    L_52a503:
        mov eax, dword ptr [esi + 0x4]
        test eax, eax
        jz L_52a744
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [esi + 0x4], 0x0
        jmp L_52a744
    L_52a523:
        push 0x1
        call dword ptr [message_deliver_814_404300]
        push 0x0
        call dword ptr [input_dispatch_17_47a170]
        mov ecx, dword ptr [esp + 0x3c]
        add esp, 0x8
        mov dword ptr [esi], ecx
        call dword ptr [display_get]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x14]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x1c]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x18]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x20]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0xc]
        call dword ptr [display_get]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        push 0x0
        push 0x0
        push 0x0
        fstp dword ptr [esp + 0x1c]
        call dword ptr [display_get]
        push eax
        push 0x0
        lea edx, dword ptr [esp + 0x20]
        push 0x0
        lea eax, dword ptr [esp + 0x2c]
        push edx
        push eax
        push 0x41200000
        push 0x7
        call dword ptr [table_560990_entry]
        mov ecx, dword ptr [eax + 0x10]
        add esp, 0x4
        push ecx
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [esi + 0x4], eax
        mov edx, dword ptr [ebx + 0x2c]
        push edx
        push 0x0
        push 0x52a770
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        push 0x1
        push 0x0
        push 0x1
        push ebx
        mov dword ptr [esi + 0x8], eax
        call dword ptr [timer_add_537610]
        mov dword ptr [esi + 0xc], eax
        mov eax, dword ptr [esi]
        add esp, 0x48
        mov ecx, dword ptr [eax + 0x10]
        push 0x1
        mov edx, dword ptr [ecx + 0x10]
        mov edi, dword ptr [edx + 0x80]
        push edi
        call dword ptr [obj_set_flag4_list_4056a0]
        push 0x1
        push edi
        call dword ptr [input_dispatch_82f_all_4055b0]
        push ebx
        push edi
        call dword ptr [node_reparent_list_405710]
        push ebx
        mov dword ptr [esi + 0x18], 0xffffffff
        call dword ptr [send_15_479fc0]
        push 0x3ecccccd
        push 0x3f800000
        push 0x0
        push 0x0
        push ebx
        mov dword ptr [esi + 0x14], eax
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x30
        call dword ptr [frame_stats_warmup]
        mov edi, dword ptr [esp + 0x30]
        jmp L_52a744
    L_52a65f:
        cmp edi, 0x8
        jz L_52a67a
        cmp edi, 0x81f
        jnz L_52a744
        call dword ptr [call_4f4870_38_52b510]
        jmp L_52a744
    L_52a67a:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x10]
        fstp dword ptr [esi + 0x10]
        jmp L_52a744
    L_52a68a:
        call dword ptr [call_4f4870_37_52b500]
        mov eax, dword ptr [esp + 0x34]
        mov eax, dword ptr [eax + 0x10]
        cmp eax, 0x93
        jl L_52a744
        cmp eax, 0x96
        jg L_52a744
        add eax, 0xffffff6d
        mov dword ptr [esi + 0x18], eax
        jmp L_52a744
    L_52a6b9:
        cmp edi, 0x82e
        ja L_52a71f
        jz L_52a702
        mov eax, edi
        sub eax, 0x822
        jz L_52a6f9
        dec eax
        jnz L_52a744
        mov ecx, dword ptr [esp + 0x34]
        mov eax, dword ptr [ecx + 0x10]
        cmp eax, 0x92
        jl L_52a744
        cmp eax, 0x96
        jg L_52a744
        push 0x3ecccccd
        push 0x0
        push eax
        push 0x1
        push ebx
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x14
        jmp L_52a744
    L_52a6f9:
        mov dword ptr [esi + 0x18], 0xffffffff
        jmp L_52a744
    L_52a702:
        mov edx, dword ptr [esp + 0x34]
        mov eax, dword ptr [edx + 0x10]
        push eax
        push 0xd8
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
        jmp L_52a744
    L_52a71f:
        cmp edi, 0x1016
        jnz L_52a744
        mov ecx, dword ptr [esp + 0x34]
        cmp dword ptr [ecx + 0x8], 0x1
        jnz L_52a744
        mov edx, ecx
        push 0x0
        mov eax, dword ptr [edx + 0xc]
        push eax
        push 0x2
        push ebx
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_52a744:
        mov edx, dword ptr [esp + 0x34]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x44]
        mov ecx, esp
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x38]
        push ecx
        push ebx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebx
        add esp, 0x18
        ret
    }
}
RE_HOOK(0x52a450, entry_31_message_52a450, "83 ec 18 53 8b 5c 24 20");
