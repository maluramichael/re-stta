// Nachbauten aus Welle 23, Paket 6: Rückrufe, die nur als Direktwert vorkommen (Nachrichtenfunktionen von
// Tabelleneinträgen, Zeichen-, Raster- und Zustandsrückrufe), alle als naked asm 1:1 aus dem Listing. Beleg
// ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

auto* const locale_get_string = re::orig<const char* __cdecl(int)>(0x401730);
auto* const locale_get_string_offset = re::orig<const char* __cdecl(int base, int offset)>(0x401740);
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
auto* const renderer_table = re::orig<uint8_t* __cdecl()>(0x402460);
auto* const global_5b1908_get = re::orig<int __cdecl()>(0x402d40);
auto* const font_get_402d70 = re::orig<int* __cdecl(int)>(0x402d70);
auto* const global_5b1910_get = re::orig<int __cdecl()>(0x402da0);
auto* const build_version = re::orig<const char* __cdecl()>(0x4042c0);
auto* const input_dispatch_833_all_4054b0 = re::orig<int __cdecl(void*, void*, void*)>(0x4054b0);
auto* const state_name_index_427880 = re::orig<int __cdecl(const char*)>(0x427880);
auto* const anim_name_index_427990 = re::orig<int __cdecl(const char*)>(0x427990);
auto* const send_235_42df10 = re::orig<int __cdecl(void*, int, int, int, int)>(0x42df10);
auto* const state_toggle_f8_433d10 = re::orig<void __cdecl(void* p)>(0x433d10);
auto* const state_name_index_434410 = re::orig<int __cdecl(const char* name)>(0x434410);
auto* const dispatch_22b_clear_dc_434c90 = re::orig<int __cdecl(void*)>(0x434c90);
auto* const list_delete_by_field_c_4393c0 = re::orig<int __cdecl(void*, int)>(0x4393c0);
auto* const list_reset_set_14_439510 = re::orig<int __cdecl(void*, int, uint32_t)>(0x439510);
auto* const flags58_clear_43ea80 = re::orig<void* __cdecl(void* p)>(0x43ea80);
auto* const vectors_copy_446b80 = re::orig<int __cdecl(void* p)>(0x446b80);
auto* const copy_vec3_to_14_4554b0 = re::orig<int __cdecl(void* p, const int* q)>(0x4554b0);
auto* const cast_vector_from_quat_4704a0 = re::orig<void __cdecl(int, int)>(0x4704a0);
auto* const spawn_random_debris_4722c0 = re::orig<void __cdecl(const float*, int, int, float)>(0x4722c0);
auto* const global_5b1c30_get = re::orig<int __cdecl()>(0x47a290);
auto* const text_lines_format_at_481a40 = re::orig<int __cdecl(int, int, const char*, int)>(0x481a40);
auto* const draw_marker_quad_label_48c810 =
    re::orig<int __cdecl(int dev, int vt, const float* m, uint8_t* e, int t0, int t1, int t2, int t3)>(0x48c810);
auto* const call_e4_with_flags_48cd20 = re::orig<int __cdecl(int a, void* b, int c, int d)>(0x48cd20);
auto* const link_draw_48cd60 = re::orig<int __cdecl(int ctx, uint8_t* drv, float* l)>(0x48cd60);
auto* const list_move_back_14_497300 = re::orig<int __cdecl(void*, void*)>(0x497300);
auto* const list_take_first_14_497330 = re::orig<void* __cdecl(void*)>(0x497330);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const send_11b_49adc0 = re::orig<void* __cdecl()>(0x49adc0);
auto* const dispatch_113_49ade0 = re::orig<int __cdecl(int, int)>(0x49ade0);
auto* const fn_4a5280 = re::orig<int __cdecl(void*, void*, uint32_t, const void*, const void*, int)>(0x4a5280);
auto* const global_5b7ec8_get = re::orig<int __cdecl()>(0x4edae0);
auto* const global_5b7ec4_get = re::orig<void* __cdecl()>(0x4f0020);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const fn_4f2740 =
    re::orig<int __cdecl(int, int, int, const char*, const void*, const void*, const void*, int, int, int)>(0x4f2740);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const ground_height_max_50ba30 = re::orig<float __cdecl(const float* p)>(0x50ba30);
auto* const c3m4_dropship_create_50baf0 = re::orig<int __cdecl(void*, float*, int)>(0x50baf0);
auto* const spw_fields_init_flag10_50bce0 = re::orig<uint32_t __cdecl(uint8_t* p)>(0x50bce0);
auto* const node_recycle_by_key_511d90 = re::orig<int __cdecl(int)>(0x511d90);
auto* const stss_set_terran_mode_51a9b0 = re::orig<int __cdecl(void*, void*)>(0x51a9b0);
auto* const table_entry_by_name_51bb70 = re::orig<char* __cdecl(uint8_t*, const char*)>(0x51bb70);
auto* const entries_resolve_type8_pairs_51ca70 = re::orig<int __cdecl(int, uint32_t, int)>(0x51ca70);
auto* const obj_inner_get_14_18_51cb40 = re::orig<int __cdecl(void*, int*, int*)>(0x51cb40);
auto* const send_35fff_table560990_7_51d490 = re::orig<int __cdecl(uint8_t* p1, uint8_t* p2)>(0x51d490);
auto* const draw_list_rects_51ef50 = re::orig<int __cdecl(int a0, void* p)>(0x51ef50);
auto* const unit_stats_screen_draw_51f080 = re::orig<int __cdecl(int view, uint8_t* p)>(0x51f080);
auto* const rows_14_draw_51fdd0 = re::orig<int __cdecl(void* view, uint8_t* p)>(0x51fdd0);
auto* const count_slots_or_matching_529280 = re::orig<int __cdecl(int, void* a, int idx)>(0x529280);
auto* const entry_count_reached_5292c0 = re::orig<int __cdecl(uint8_t* a, int b, int c)>(0x5292c0);
auto* const level_select_list_draw_52a280 = re::orig<float __cdecl(void* p1, void* surface)>(0x52a280);
auto* const table_58cd38_entry = re::orig<void* __cdecl(int)>(0x52b940);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const frame_stats_warmup = re::orig<void __cdecl()>(0x533f50);
auto* const va_format = re::orig<const char* __cdecl(const char*, ...)>(0x533ff0);
auto* const timer_delete = re::orig<void __cdecl(void* timer)>(0x537560);
auto* const timer_add_537610 = re::orig<int __cdecl(void*, int, int, int)>(0x537610);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const string_sum_table_1c_5384b0 = re::orig<int __cdecl(int, const char*)>(0x5384b0);
auto* const global_5bcb18_set = re::orig<void __cdecl(int value)>(0x538540);
auto* const string_draw_5386a0 = re::orig<int __cdecl(int, int, const char*, float, float, float, uint32_t)>(0x5386a0);
auto* const string_draw_minus_scaled_width_5386e0 =
    re::orig<int __cdecl(void*, int, int, float, float, uint32_t, uint32_t)>(0x5386e0);
auto* const string_draw_minus_width_538730 =
    re::orig<int __cdecl(int, int, int, float, float, float, uint32_t)>(0x538730);
auto* const string_draw_with_shadow_538780 =
    re::orig<int __cdecl(void*, int*, const char*, float, float, float, uint32_t)>(0x538780);
auto* const string_draw_minus_scaled_width_shadow_5387f0 =
    re::orig<int __cdecl(void*, int*, const char*, float, float, float, uint32_t)>(0x5387f0);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const list_delete_safe = re::orig<int __cdecl(int)>(0x539000);
auto* const list_869d20_add_entry_539020 =
    re::orig<void* __cdecl(int, int, const int*, const int*, const int*, const int*, int)>(0x539020);
auto* const list_58_find_next_by_key_539f20 = re::orig<int __cdecl(int, int, int)>(0x539f20);
auto* const list58_call_53a780_53b030 = re::orig<int __cdecl(void*, uint8_t*, float, float, uint32_t)>(0x53b030);
auto* const list_next = re::orig<void* __cdecl(void* list, void* node)>(0x53bf90);
auto* const list_push_back = re::orig<void __cdecl(void* list, void* node)>(0x53c0e0);
auto* const list_first = re::orig<void* __cdecl(void* list)>(0x53c140);
auto* const vec3_rotate_toward_53c3e0 = re::orig<void __cdecl(const float*, const float*, float, float*)>(0x53c3e0);
auto* const fld_arg_jump_54e390_53c570 = re::orig<float __cdecl(float)>(0x53c570);
auto* const fpu_atan2 = re::orig<double __cdecl(float, float)>(0x53c590);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const quat_mul_53cef0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53cef0);
auto* const quat_rotate_vec3_53d050 = re::orig<float* __cdecl(const float*, const float*, float*)>(0x53d050);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const dynamic_object_create_5400b0 = re::orig<int __cdecl(int, int, int, int, int, int)>(0x5400b0);
auto* const spw_find_trace_by_name_5401a0 = re::orig<int __cdecl(void*, const char*)>(0x5401a0);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const event_insert_type_field_5421a0 =
    re::orig<int __cdecl(void* obj, uint32_t a, int idx, uint32_t b, const void* src)>(0x5421a0);
auto* const list_28_find_by_name_542750 = re::orig<void* __cdecl(uint8_t*, const char*)>(0x542750);
auto* const file_load_dispatch_wrapper_545d20 =
    re::orig<int __cdecl(const char* path, void* display, int* out, int a)>(0x545d20);
auto* const obj_nearest_by_name1c_54aa40 = re::orig<int __cdecl(void*, const char*, const float*, void*)>(0x54aa40);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
}  // namespace

// Rückruf mit ev = {obj, Zustand}: verzweigt nach ev[1] (0 bis 0x10, Sprungtabelle 0x446ed0 als cmp/je-Kette), setzt
// obj+0x60 aus obj+0x64, Bits in obj+0x58/obj+0x190, obj+0x18c = 0xe und ruft meist flags58_clear_43ea80(obj, alter
// obj+0x60). Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur
// DS-Präfix und call über Zeiger).
// FUNCTION: STTA 0x446c90
__declspec(naked) void __cdecl state_event_callback_446c90(int /*a*/, int* /*ev*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        push esi
        push edi
        mov esi, dword ptr [eax]
        mov eax, dword ptr [eax + 0x4]
        cmp eax, 0x10
        mov edi, dword ptr [esi + 0x60]
        ja L_446e01
        cmp eax, 0
        je L_446cae
        cmp eax, 1
        je L_446cb7
        cmp eax, 2
        je L_446cdd
        cmp eax, 3
        je L_446d11
        cmp eax, 4
        je L_446d32
        cmp eax, 5
        je L_446d78
        cmp eax, 6
        je L_446d93
        cmp eax, 7
        je L_446da6
        cmp eax, 8
        je L_446dd7
        cmp eax, 9
        je L_446dea
        cmp eax, 10
        je L_446e0e
        cmp eax, 11
        je L_446e21
        cmp eax, 12
        je L_446e2a
        cmp eax, 13
        je L_446e6b
        cmp eax, 14
        je L_446e01
        cmp eax, 15
        je L_446e7f
        cmp eax, 16
        je L_446eb8
        int 3  // Sprungtabelle 0x446ed0 (17 Einträge), eax vorher geprüft
    L_446cae:
        mov eax, dword ptr [esi + 0x64]
        pop edi
        mov dword ptr [esi + 0x60], eax
        pop esi
        ret
    L_446cb7:
        push esi
        call dword ptr [state_toggle_f8_433d10]
        mov ecx, dword ptr [esi + 0x64]
        add esp, 0x4
        mov dword ptr [esi + 0x60], ecx
        mov dword ptr [esi + 0x18c], 0xe
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_446cdd:
        mov edx, dword ptr [esi + 0x64]
        mov eax, dword ptr [esi + 0x190]
        mov dword ptr [esi + 0x60], edx
        mov edx, dword ptr [esi + 0x58]
        and edx, 0xfffffffe
        test al, 0x2
        mov dword ptr [esi + 0x58], edx
        jz L_446e01
        and al, 0xfd
        push edi
        or al, 0x4
        push esi
        mov dword ptr [esi + 0x190], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_446d11:
        mov eax, dword ptr [esi + 0x64]
        mov dword ptr [esi + 0x60], eax
        mov eax, dword ptr [esi + 0x190]
        test al, 0x2
        jz L_446e0b
        and al, 0xfd
        pop edi
        or al, 0x4
        mov dword ptr [esi + 0x190], eax
        pop esi
        ret
    L_446d32:
        mov eax, dword ptr [esi + 0x190]
        mov ecx, dword ptr [esi + 0x64]
        test al, 0x2
        mov dword ptr [esi + 0x60], ecx
        mov dword ptr [esi + 0x18c], 0xe
        jz L_446d63
        and al, 0xfd
        push edi
        or al, 0x4
        push esi
        mov dword ptr [esi + 0x190], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_446d63:
        and al, 0xfb
        push edi
        push esi
        mov dword ptr [esi + 0x190], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_446d78:
        mov eax, dword ptr [esi + 0x190]
        push edi
        and al, 0xf7
        push esi
        mov dword ptr [esi + 0x190], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_446d93:
        mov edx, dword ptr [esi + 0x64]
        push edi
        push esi
        mov dword ptr [esi + 0x60], edx
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_446da6:
        mov eax, dword ptr [esi + 0x190]
        push 0xb
        and eax, 0xfffffdc7
        push esi
        or al, 0x80
        mov dword ptr [esi + 0x190], eax
        call dword ptr [list_delete_by_field_c_4393c0]
        push esi
        call dword ptr [dispatch_22b_clear_dc_434c90]
        add esp, 0xc
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_446dd7:
        mov ecx, dword ptr [esi + 0x64]
        push edi
        push esi
        mov dword ptr [esi + 0x60], ecx
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_446dea:
        cmp edi, 0xb
        jz L_446e01
        mov eax, dword ptr [esi + 0x58]
        mov edx, dword ptr [esi + 0x64]
        test al, 0x2
        mov dword ptr [esi + 0x60], edx
        jnz L_446e01
        and al, 0xfe
        mov dword ptr [esi + 0x58], eax
    L_446e01:
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
    L_446e0b:
        pop edi
        pop esi
        ret
    L_446e0e:
        mov eax, dword ptr [esi + 0x64]
        push edi
        push esi
        mov dword ptr [esi + 0x60], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_446e21:
        mov ecx, dword ptr [esi + 0x64]
        pop edi
        mov dword ptr [esi + 0x60], ecx
        pop esi
        ret
    L_446e2a:
        mov edx, dword ptr [esi + 0x64]
        mov eax, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0x60], edx
        push 0x0
        mov ecx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x21b
        push ecx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x58]
        add esp, 0x10
        and ah, 0xdf
        mov dword ptr [esi + 0x18c], 0xe
        push edi
        push esi
        mov dword ptr [esi + 0x58], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_446e6b:
        push edi
        push esi
        mov dword ptr [esi + 0x60], 0xc
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_446e7f:
        push esi
        call dword ptr [dispatch_22b_clear_dc_434c90]
        push 0x43d030
        push 0x2
        push esi
        call dword ptr [list_reset_set_14_439510]
        mov edi, dword ptr [esi + 0x58]
        push esi
        or edi, 0x400000
        mov dword ptr [esi + 0x58], edi
        call dword ptr [vectors_copy_446b80]
        mov eax, dword ptr [esi + 0x190]
        add esp, 0x14
        or al, 0x2
        mov dword ptr [esi + 0x190], eax
        pop edi
        pop esi
        ret
    L_446eb8:
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        push 0x2a4
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        ret
    }
}
RE_HOOK(0x446c90, state_event_callback_446c90, "8b 44 24 08 56 57");

// Editor-Ansicht des Netzes g_node_5d20fc: lädt bei Bedarf die Sprites netnode/netreg/ball/unball (0x5b314c bis
// 0x5b3158) über drv+0x30, zeichnet Knoten (0x48c810), Verbindungen (0x48cd60, Bit 0x40 in +0x14 umschalten) und bei
// 0x5b3134 die Kanten (0x48cd20), danach die Textzeilen über 0x481a40. Rückgabe 1, wenn ctx und drv gesetzt sind, sonst
// -1. Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und
// call über Zeiger).
// FUNCTION: STTA 0x48d000
__declspec(naked) int __cdecl netnode_editor_draw_48d000(void* /*ctx*/, void* /*drv*/) {
    __asm {
        mov eax, dword ptr ds:[0x5b3144]
        sub esp, 0x64
        cmp eax, 0x3
        jc L_48d017
        mov dword ptr ds:[0x5b3144], 0x0
    L_48d017:
        mov eax, dword ptr [esp + 0x68]
        push ebx
        or ebx, 0xffffffff
        push esi
        test eax, eax
        push edi
        mov dword ptr ds:[0x5d20f8], 0x0
        jz L_48d1dc
        mov ecx, dword ptr [esp + 0x78]
        test ecx, ecx
        jz L_48d1dc
        mov edx, dword ptr [eax + 0x54]
        push ebp
        test edx, edx
        jz L_48d1d6
        mov ebp, dword ptr [eax + 0x50]
        mov ebx, dword ptr [ecx + 0x30]
        push ebp
        mov dword ptr [esp + 0x80], ebp
        call dword ptr [ebx + 0x40]
        mov eax, dword ptr ds:[0x5b314c]
        add esp, 0x4
        test eax, eax
        jnz L_48d07b
        push 0x1
        push 0x5b314c
        push 0x56ab28
        push ebp
        call dword ptr [ebx + 0x7c]
        add esp, 0x10
    L_48d07b:
        mov eax, dword ptr ds:[0x5b3150]
        test eax, eax
        jnz L_48d097
        push 0x1
        push 0x5b3150
        push 0x56ab0c
        push ebp
        call dword ptr [ebx + 0x7c]
        add esp, 0x10
    L_48d097:
        mov eax, dword ptr ds:[0x5b3154]
        test eax, eax
        jnz L_48d0b3
        push 0x1
        push 0x5b3154
        push 0x56aaf4
        push ebp
        call dword ptr [ebx + 0x7c]
        add esp, 0x10
    L_48d0b3:
        mov eax, dword ptr ds:[0x5b3158]
        test eax, eax
        jnz L_48d0cf
        push 0x1
        push 0x5b3158
        push 0x56aad8
        push ebp
        call dword ptr [ebx + 0x7c]
        add esp, 0x10
    L_48d0cf:
        lea eax, dword ptr [esp + 0x14]
        push eax
        call dword ptr [ebx + 0x78]
        mov edx, dword ptr ds:[0x5d20fc]
        mov ecx, dword ptr [esp + 0x40]
        add edx, 0x8
        mov dword ptr [esp + 0x14], ecx
        push edx
        call dword ptr [list_first]
        add esp, 0x8
        mov dword ptr [esp + 0x78], eax
        test eax, eax
        jz L_48d1d6
        jmp L_48d103
    L_48d0ff:
        mov eax, dword ptr [esp + 0x78]
    L_48d103:
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr ds:[0x5b3158]
        mov ecx, dword ptr ds:[0x5b3154]
        mov edx, dword ptr ds:[0x5b3150]
        push eax
        mov eax, dword ptr ds:[0x5b314c]
        push ecx
        mov ecx, dword ptr [esp + 0x18]
        push edx
        push eax
        push esi
        push ecx
        push ebx
        push ebp
        call dword ptr [draw_marker_quad_label_48c810]
        push esi
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x24
        test edi, edi
        jz L_48d171
    L_48d13c:
        mov ebp, dword ptr [edi + 0x8]
        test byte ptr [ebp + 0x14], 0x40
        jnz L_48d154
        mov edx, dword ptr [esp + 0x7c]
        push ebp
        push ebx
        push edx
        call dword ptr [link_draw_48cd60]
        add esp, 0xc
    L_48d154:
        mov eax, dword ptr [ebp + 0x14]
        push edi
        xor eax, 0x40
        push esi
        mov dword ptr [ebp + 0x14], eax
        call dword ptr [list_next]
        mov edi, eax
        add esp, 0x8
        test edi, edi
        jnz L_48d13c
        mov ebp, dword ptr [esp + 0x7c]
    L_48d171:
        mov eax, dword ptr ds:[0x5b3134]
        test eax, eax
        jz L_48d1b3
        test dword ptr [esi + 0xc], 0xff0000
        jnz L_48d1b3
        mov eax, dword ptr [esi + 0x2c]
        xor edi, edi
        test eax, eax
        jbe L_48d1b3
    L_48d18c:
        mov edx, dword ptr [esi + 0x30]
        mov ecx, dword ptr ds:[0x5d20fc]
        mov eax, edi
        add eax, edx
        mov edx, dword ptr [ecx + 0x14]
        mov eax, dword ptr [edx + eax*4]
        push eax
        push esi
        push ebx
        push ebp
        call dword ptr [call_e4_with_flags_48cd20]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0x10
        inc edi
        cmp edi, eax
        jc L_48d18c
    L_48d1b3:
        mov edx, dword ptr ds:[0x5d20fc]
        mov ecx, dword ptr [esp + 0x78]
        add edx, 0x8
        push ecx
        push edx
        call dword ptr [list_next]
        add esp, 0x8
        mov dword ptr [esp + 0x78], eax
        test eax, eax
        jnz L_48d0ff
    L_48d1d6:
        mov ebx, 0x1
        pop ebp
    L_48d1dc:
        mov eax, dword ptr ds:[0x5d20fc]
        xor esi, esi
        mov ecx, dword ptr [eax + 0x3c2c]
        test ecx, ecx
        jbe L_48d21f
        xor edi, edi
    L_48d1ef:
        lea eax, dword ptr [edi + eax*1 + 0x2c]
        lea ecx, dword ptr [esi + 0x6]
        push eax
        push 0x56477c
        push ecx
        call dword ptr [global_5b1908_get]
        push eax
        call dword ptr [text_lines_format_at_481a40]
        mov eax, dword ptr ds:[0x5d20fc]
        add esp, 0x10
        inc esi
        add edi, 0x100
        cmp esi, dword ptr [eax + 0x3c2c]
        jc L_48d1ef
    L_48d21f:
        push 0x5d2120
        push 0x56477c
        push 0x3b
        call dword ptr [global_5b1908_get]
        push eax
        call dword ptr [text_lines_format_at_481a40]
        add esp, 0x10
        mov eax, ebx
        pop edi
        pop esi
        pop ebx
        add esp, 0x64
        ret
    }
}
RE_HOOK(0x48d000, netnode_editor_draw_48d000, "a1 44 31 5b 00 83 ec 64");

// Dreht die Richtung obj+0x54 (in der Ebene) und die Neigung obj+0x5c um höchstens 0x5b4640 * obj+0x84 auf dir bzw. b+8
// zu (vec3_rotate_toward_53c3e0), Winkel über fpu_atan2 bzw. fld_arg_jump_54e390_53c570, daraus zwei Quaternionen
// (sin/cos), Ergebnis über quat_mul_53cef0/quat_rotate_vec3_53d050 nach out; danach obj+0x6c..0x74 = Kreuzprodukt aus
// obj+0x60.. und obj+0x54.. Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix und call über Zeiger).
// FUNCTION: STTA 0x49c1a0
__declspec(naked) void __cdecl orient_quat_toward_49c1a0(void* /*obj*/, int /*a2*/, const float* /*dir*/,
                                                         const float* /*b*/, float* /*out*/) {
    __asm {
        sub esp, 0x74
        push ebx
        push esi
        mov esi, dword ptr [esp + 0x80]
        mov eax, dword ptr ds:[0x5b4640]
        push edi
        mov dword ptr [esp + 0xc], eax
        lea edi, dword ptr [esi + 0x54]
        mov dword ptr [esp + 0x44], 0x0
        mov ecx, edi
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x3f800000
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
        mov eax, dword ptr [esp + 0x90]
        fstp st
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x24], ecx
        lea ecx, dword ptr [esp + 0x24]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x2c], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x30], eax
        mov dword ptr [esp + 0x30], 0x0
        call dword ptr [vec3_normalize_53ca50]
        fstp st
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esi + 0x84]
        add esp, 0x8
        lea edx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x20]
        push edx
        push ecx
        lea ecx, dword ptr [esp + 0x1c]
        fstp dword ptr [esp]
        push eax
        push ecx
        call dword ptr [vec3_rotate_toward_53c3e0]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x28]
        mov edx, dword ptr [esi + 0xc]
        add esp, 0xc
        fsubp st(1), st
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [edx + 0x1c]
        mov eax, dword ptr [esp + 0x44]
        fstp dword ptr [esp]
        push eax
        call dword ptr [fpu_atan2]
        fmul dword ptr ds:[0x55c308]
        mov dword ptr [esp + 0x68], 0x0
        fstp dword ptr [esp + 0x18]
        mov ebx, dword ptr [esp + 0x18]
        push ebx
        call dword ptr [fpu_sin]
        fstp dword ptr [esp + 0x70]
        push ebx
        mov dword ptr [esp + 0x78], 0x0
        call dword ptr [fpu_cos]
        fstp dword ptr [esp + 0x7c]
        fld dword ptr [esi + 0x5c]
        fld st
        fmul st, st(1)
        add esp, 0xc
        mov dword ptr [esp + 0x18], 0x0
        fsubr dword ptr ds:[0x55c30c]
        fstp dword ptr [esp]
        fstp st
        call dword ptr [sqrt_guarded_53c9f0]
        mov ebx, dword ptr [esp + 0x94]
        mov ecx, dword ptr [esi + 0x5c]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [ebx + 0x8]
        fld st
        fmul st, st(1)
        mov dword ptr [esp + 0x20], ecx
        mov dword ptr [esp + 0x24], 0x0
        fsubr dword ptr ds:[0x55c30c]
        fstp dword ptr [esp]
        fstp st
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0x84]
        mov edx, dword ptr [ebx + 0x8]
        add esp, 0x4
        lea eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x28], edx
        push eax
        push ecx
        lea ecx, dword ptr [esp + 0x28]
        lea edx, dword ptr [esp + 0x1c]
        fstp dword ptr [esp]
        push ecx
        push edx
        call dword ptr [vec3_rotate_toward_53c3e0]
        fld dword ptr [esp + 0x44]
        fmul dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x2c]
        fsubp st(1), st
        fstp dword ptr [esp + 0x48]
        mov eax, dword ptr [esp + 0x48]
        push eax
        call dword ptr [fld_arg_jump_54e390_53c570]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x24]
        mov ebx, dword ptr [esp + 0x24]
        push ebx
        call dword ptr [fpu_sin]
        fstp dword ptr [esp + 0x68]
        push ebx
        mov dword ptr [esp + 0x70], 0x0
        mov dword ptr [esp + 0x74], 0x0
        call dword ptr [fpu_cos]
        fstp dword ptr [esp + 0x78]
        lea ecx, dword ptr [esp + 0x8c]
        lea edx, dword ptr [esp + 0x6c]
        push ecx
        lea eax, dword ptr [esp + 0x80]
        push edx
        push eax
        call dword ptr [quat_mul_53cef0]
        mov ecx, dword ptr [esp + 0xbc]
        lea edx, dword ptr [esp + 0x6c]
        push ecx
        lea eax, dword ptr [esp + 0x9c]
        push edx
        push eax
        call dword ptr [quat_rotate_vec3_53d050]
        fld dword ptr [esi + 0x68]
        fmul dword ptr [esi + 0x58]
        fld dword ptr [esi + 0x64]
        fmul dword ptr [esi + 0x5c]
        add esp, 0x34
        fsubp st(1), st
        fstp dword ptr [esi + 0x6c]
        fld dword ptr [esi + 0x60]
        fmul dword ptr [esi + 0x5c]
        fld dword ptr [esi + 0x68]
        fmul dword ptr [edi]
        fsubp st(1), st
        fstp dword ptr [esi + 0x70]
        fld dword ptr [esi + 0x64]
        fmul dword ptr [edi]
        fld dword ptr [esi + 0x60]
        fmul dword ptr [esi + 0x58]
        fsubp st(1), st
        pop edi
        fstp dword ptr [esi + 0x74]
        pop esi
        pop ebx
        add esp, 0x74
        ret
    }
}
RE_HOOK(0x49c1a0, orient_quat_toward_49c1a0, "83 ec 74 53 56 8b b4 24 80 00 00 00");

// C1M7 SS5: Nachrichtenfunktion des Tabelleneintrags 0x4a (Daten in self+0x2c -> +0x8): 1 Init (CollapseWall, Tanker
// über 0x49ade0, Sound 0xa9), 2 Destroy, 0xc13 Dying, 0xc14 Trümmer; danach message_on_2_release_notify_538140. Als
// naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call
// über Zeiger).
// FUNCTION: STTA 0x509c80
__declspec(naked) int __cdecl c1m7_ss5_message_509c80(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                      void* /*data*/) {
    __asm {
        sub esp, 0x44
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x50]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x60]
        mov eax, dword ptr [ebp + 0x2c]
        cmp edi, 0xc13
        mov esi, dword ptr [eax + 0x8]
        ja L_509e4a
        jz L_509e04
        mov eax, edi
        dec eax
        jz L_509cc5
        dec eax
        jnz L_509eac
        push 0x5892f0
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_509eac
    L_509cc5:
        mov eax, dword ptr [esp + 0x64]
        mov ecx, dword ptr [esp + 0x68]
        mov dword ptr [esi + 0x8], eax
        push 0x1
        mov edx, dword ptr [ecx]
        push 0x589250
        push eax
        mov dword ptr [esi + 0xc], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov edx, dword ptr [ebp + 0x14]
        lea eax, dword ptr [esp + 0x1c]
        lea ecx, dword ptr [esp + 0x64]
        push eax
        push ecx
        push edx
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov eax, dword ptr [esp + 0x70]
        mov ecx, dword ptr [esp + 0x28]
        add esp, 0x18
        mov dword ptr [esi + 0x14], eax
        mov dword ptr [esi + 0x10], ecx
        push 0x0
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x8]
        push 0x5892e8
        push edx
        mov ebx, eax
        call dword ptr [table_entry_by_name_51bb70]
        mov edx, dword ptr ds:[0x5891f8]
        mov ecx, 0x10
        xor eax, eax
        lea edi, dword ptr [esp + 0x2c]
        rep stosd
        mov eax, dword ptr ds:[0x5891f0]
        mov ecx, dword ptr ds:[0x5891f4]
        mov dword ptr [esp + 0x34], eax
        mov eax, dword ptr ds:[0x589210]
        mov dword ptr [esp + 0x38], ecx
        mov ecx, dword ptr ds:[0x589214]
        mov dword ptr [esp + 0x3c], edx
        mov edx, dword ptr ds:[0x589218]
        mov dword ptr [esp + 0x58], eax
        mov dword ptr [esp + 0x5c], ecx
        mov dword ptr [esp + 0x60], edx
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x50], 0x0
        mov eax, dword ptr [ebx + 0x8]
        mov dword ptr [esp + 0x30], eax
        lea ecx, dword ptr [esp + 0x2c]
        mov eax, 0x1
        add ebx, 0xc
        push 0x0
        push ecx
        mov dword ptr [esp + 0x5c], eax
        mov dword ptr [esp + 0x54], ebx
        mov dword ptr [esp + 0x34], 0x19
        mov dword ptr [esp + 0x6c], eax
        call dword ptr [dispatch_113_49ade0]
        add esp, 0x20
        test eax, eax
        jz L_509dde
        mov eax, dword ptr [eax + 0x10]
        push eax
        push 0x5892c8
        mov dword ptr [esi + 0x18], eax
        call dword ptr [bt_log]
        add esp, 0x8
    L_509dde:
        push 0x589230
        push 0xa9
        call dword ptr [sound_play_slot_plain_4f4870]
        push eax
        push 0x589288
        call dword ptr [bt_log]
        mov edi, dword ptr [esp + 0x70]
        add esp, 0x10
        jmp L_509eac
    L_509e04:
        push 0x589274
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + 0x18]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x8
        test eax, eax
        jz L_509e39
        mov eax, dword ptr [eax + 0xcc]
        push 0x0
        push 0x589220
        push 0x266
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_509e39:
        push 0x0
        push 0x0
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_509eac
    L_509e4a:
        cmp edi, 0xc14
        jnz L_509eac
        mov ebx, dword ptr [esp + 0x68]
        mov eax, dword ptr [ebx + 0xc]
        test eax, eax
        jnz L_509e9b
        mov ecx, dword ptr [esi + 0x14]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_509e85
        mov edx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x1c17
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_509e85:
        push 0x45dac000
        push 0x33
        push 0xf
        push 0x589230
        call dword ptr [spawn_random_debris_4722c0]
        add esp, 0x10
    L_509e9b:
        mov eax, dword ptr [ebx + 0x18]
        push eax
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_509eac:
        mov edx, dword ptr [esp + 0x64]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x74]
        mov ecx, esp
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x68]
        push ecx
        push ebp
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    }
}
RE_HOOK(0x509c80, c1m7_ss5_message_509c80, "83 ec 44 53 55 8b 6c 24 50");

// Zeichenrückruf: Grundelement (0x51d490), bei Modus (p+8)->+0x1c != 2 Überschrift 0x433 und je belegtem der 0xd6
// Einträge ab +0xb4 (Schritt 0x1c) eine Zeile "%d/%d %s%s" (0x529280, 0x5292c0), ohne Eintrag Text 0x403. Rückgabe 1.
// Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call
// über Zeiger).
// FUNCTION: STTA 0x529020
__declspec(naked) int __cdecl slot_list_draw_529020(void* /*view*/, void* /*a2*/, void* /*p*/) {
    __asm {
        sub esp, 0x18
        mov eax, dword ptr [esp + 0x24]
        mov edx, dword ptr [esp + 0x20]
        push ebp
        mov ebp, dword ptr [esp + 0x20]
        push esi
        push edi
        mov edi, dword ptr [eax + 0x8]
        push eax
        push edx
        push ebp
        mov ecx, dword ptr [edi]
        mov dword ptr [esp + 0x2c], edi
        mov esi, dword ptr [ecx + 0x10]
        call dword ptr [send_35fff_table560990_7_51d490]
        add esp, 0xc
        call dword ptr [global_5b1910_get]
        mov dword ptr [esp + 0x1c], eax
        mov eax, dword ptr [edi + 0x1c]
        cmp eax, 0x2
        jz L_529241
        mov eax, dword ptr [esi + 0xc]
        push ebx
        push 0x40000000
        mov esi, dword ptr [eax + 0x30]
        fild dword ptr [esi + 0x50]
        fsubr dword ptr ds:[0x55c964]
        fst dword ptr [esp + 0x38]
        mov ecx, dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x34]
        push ecx
        push 0x0
        push esi
        push ebp
        call dword ptr [list58_call_53a780_53b030]
        push 0x1
        push 0x0
        push esi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x20
        fild dword ptr [ecx + 0x10]
        mov eax, dword ptr [ecx + 0x14]
        push 0xffe3f5ff
        cdq
        fadd dword ptr [esp + 0x34]
        push 0x3f800000
        sub eax, edx
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        mov dword ptr [esp + 0x40], eax
        push ecx
        fild dword ptr [esp + 0x44]
        fiadd dword ptr [ecx + 0xc]
        fstp dword ptr [esp]
        push 0x433
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push ebp
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        mov eax, dword ptr [edi]
        push 0x2
        push 0x0
        push esi
        mov edx, dword ptr [eax + 0x18]
        lea ebx, dword ptr [eax + 0xa8]
        mov dword ptr [esp + 0x40], edx
        mov dword ptr [esp + 0x54], ebx
        call dword ptr [list_58_find_next_by_key_539f20]
        mov dword ptr [esp + 0x3c], eax
        mov eax, dword ptr [eax + 0x10]
        xor edi, edi
        add esp, 0x28
        mov dword ptr [esp + 0x34], eax
        mov dword ptr [esp + 0x10], edi
        add ebx, 0x10
    L_529112:
        mov ecx, dword ptr [ebx - 0x4]
        mov eax, 0x1
        cmp ecx, eax
        jnz L_5291cb
        mov esi, dword ptr [esp + 0x18]
        mov ecx, dword ptr [esp + 0x2c]
        push edi
        push esi
        push ecx
        mov dword ptr [esp + 0x1c], eax
        call dword ptr [count_slots_or_matching_529280]
        mov edx, dword ptr [esp + 0x38]
        push edi
        push esi
        push edx
        mov dword ptr [esp + 0x34], eax
        call dword ptr [entry_count_reached_5292c0]
        mov esi, eax
        mov eax, dword ptr [ebx]
        add esp, 0x18
        neg esi
        sbb esi, esi
        and esi, 0xff68707f
        add esi, 0xffff0000
        cmp eax, 0x1
        mov eax, 0x5b188c
        jz L_52916c
        mov eax, 0x563c38
    L_52916c:
        push eax
        push edi
        push 0x0
        call dword ptr [locale_get_string_offset]
        mov ecx, dword ptr [esp + 0x28]
        add esp, 0x8
        push eax
        mov eax, dword ptr [ebx]
        push eax
        push ecx
        push 0x58b808
        call dword ptr [va_format]
        fild dword ptr [esp + 0x48]
        mov edx, dword ptr [esp + 0x28]
        add esp, 0x14
        fadd dword ptr [esp + 0x30]
        push esi
        push 0x3f800000
        push ecx
        fstp dword ptr [esp]
        fild dword ptr [edx + 0xc]
        push ecx
        fstp dword ptr [esp]
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push ebp
        call dword ptr [string_draw_with_shadow_538780]
        mov eax, dword ptr [esp + 0x3c]
        add esp, 0x1c
        mov ecx, dword ptr [eax]
        mov eax, dword ptr [esp + 0x34]
        add eax, ecx
        mov dword ptr [esp + 0x34], eax
    L_5291cb:
        inc edi
        add ebx, 0x1c
        cmp edi, 0xd6
        jl L_529112
        mov eax, dword ptr [esp + 0x10]
        pop ebx
        test eax, eax
        jnz L_529222
        fild dword ptr [esp + 0x30]
        mov edx, dword ptr [esp + 0x10]
        push 0xffcfe1ff
        push 0x3f800000
        push ecx
        fadd dword ptr [esp + 0x38]
        fstp dword ptr [esp]
        fild dword ptr [edx + 0xc]
        push ecx
        fstp dword ptr [esp]
        push 0x403
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push ebp
        call dword ptr [string_draw_with_shadow_538780]
        add esp, 0x1c
    L_529222:
        mov eax, dword ptr [esp + 0x20]
        push -0x1
        mov ecx, dword ptr [eax + 0x14]
        push ecx
        push ebp
        call dword ptr [input_dispatch_833_all_4054b0]
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        add esp, 0x18
        ret
    L_529241:
        mov edx, dword ptr [esi + 0xc]
        push 0x40000000
        push ecx
        mov eax, dword ptr [edx + 0x34]
        fild dword ptr [eax + 0x50]
        fsubr dword ptr ds:[0x55c964]
        fstp dword ptr [esp]
        push 0x0
        push eax
        push ebp
        call dword ptr [list58_call_53a780_53b030]
        mov eax, dword ptr [edi + 0x18]
        push -0x1
        push eax
        push ebp
        call dword ptr [input_dispatch_833_all_4054b0]
        add esp, 0x20
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        add esp, 0x18
        ret
    }
}
RE_HOOK(0x529020, slot_list_draw_529020, "83 ec 18 8b 44 24 24");

// Rückruf von grid_visit_cells_at_30_4900c0: Position von unit (Nachricht 0x24d) gegen die Streckenzüge der Liste
// ctx+8, Abstand kleiner ctx[0x1a]: Treffer über 0x4a5280, bei Flag 0x10000 in ctx[0]+0x18 zusätzlich send_235_42df10.
// Rückgabe 1. Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur
// DS-Präfix und call über Zeiger).
// FUNCTION: STTA 0x4900f0
__declspec(naked) int __cdecl grid_cell_segment_hit_4900f0(int /*cell*/, void* /*unit*/, int* /*ctx*/) {
    __asm {
        sub esp, 0x3c
        push ebx
        mov ebx, dword ptr [esp + 0x48]
        push ebp
        mov ebp, dword ptr [esp + 0x50]
        mov dword ptr [esp + 0x20], 0x0
        mov dword ptr [esp + 0x24], 0x0
        mov eax, dword ptr [ebp]
        mov dword ptr [esp + 0x28], 0x0
        push esi
        xor esi, esi
        cmp dword ptr [eax + 0xf8], ebx
        jz L_490349
        mov eax, dword ptr [eax + 0x14]
        mov ecx, dword ptr [ebx + 0x14]
        cmp eax, ecx
        jz L_490349
        fld dword ptr [ebx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_490349
        mov edx, dword ptr [ebx + 0xcc]
        push edi
        lea ecx, dword ptr [esp + 0x28]
        push esi
        push ecx
        push 0x24d
        push edx
        call dword ptr [input_dispatch]
        lea edi, dword ptr [ebp + 0x8]
        push edi
        call dword ptr [list_first]
        push eax
        push edi
        call dword ptr [list_next]
        mov edx, eax
        add esp, 0x1c
        test edx, edx
        jz L_49033c
    L_490181:
        test byte ptr [ebp + 0x4], 0x4
        jz L_49018f
        mov ecx, dword ptr [edx + 0x8]
        add ecx, 0x24
        jmp L_490198
    L_49018f:
        mov eax, dword ptr [edx + 0x8]
        mov ecx, dword ptr [eax + 0x38]
        add ecx, 0x14
    L_490198:
        test esi, esi
        jnz L_49019e
        mov esi, ecx
    L_49019e:
        test byte ptr [edx + 0xc], 0x1
        jz L_4902c6
        mov eax, dword ptr [esi]
        mov dword ptr [esp + 0x1c], eax
        mov eax, dword ptr [esi + 0x4]
        mov dword ptr [esp + 0x20], eax
        mov eax, dword ptr [esi + 0x8]
        mov dword ptr [esp + 0x24], eax
        mov eax, ecx
        mov esi, dword ptr [eax]
        mov dword ptr [esp + 0x34], esi
        mov esi, dword ptr [eax + 0x4]
        fld dword ptr [esp + 0x34]
        fsub dword ptr [esp + 0x1c]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x38], esi
        fld dword ptr [esp + 0x38]
        fsub dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x3c], eax
        fld dword ptr [esp + 0x3c]
        fsub dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x28]
        fsub dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x2c]
        fsub dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x30]
        fsub dword ptr [esp + 0x24]
        fmul st, st(3)
        fxch st(1)
        fmul st, st(4)
        faddp st(1), st
        fxch st(1)
        fmul st, st(4)
        faddp st(1), st
        fst dword ptr [esp + 0x58]
        fmul st, st(3)
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x58]
        fmul st, st(2)
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x58]
        fmul st, st(1)
        fstp dword ptr [esp + 0x18]
        fld st
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fdivr dword ptr ds:[0x55c30c]
        fstp st(3)
        fstp st
        fstp st
        fld st
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x10]
        fld st
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x14]
        fadd dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x28]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x2c]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x44]
        fsubr dword ptr [esp + 0x30]
        fld dword ptr [ebp + 0x68]
        fld st(1)
        fmul st, st(2)
        fld dword ptr [esp + 0x44]
        fmul dword ptr [esp + 0x44]
        faddp st(1), st
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x40]
        faddp st(1), st
        fld st(1)
        fmul st, st(2)
        fcompp
        fnstsw ax
        fstp st
        test ah, 0x41
        fstp st
        jz L_4902e9
    L_4902c6:
        push edx
        push edi
        mov esi, ecx
        call dword ptr [list_next]
        mov edx, eax
        add esp, 0x8
        test edx, edx
        jnz L_490181
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0x3c
        ret
    L_4902e9:
        mov eax, dword ptr [ebp]
        lea ecx, dword ptr [esp + 0x40]
        push 0x0
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        push edx
        push 0x0
        push ebx
        push eax
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x60], 0x0
        call dword ptr [fn_4a5280]
        mov ecx, dword ptr [ebp]
        add esp, 0x18
        test dword ptr [ecx + 0x18], 0x10000
        jz L_49033c
        mov edx, dword ptr [ebx + 0x1c]
        push 0x0
        push edx
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        push eax
        push ecx
        call dword ptr [send_235_42df10]
        add esp, 0x14
    L_49033c:
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0x3c
        ret
    L_490349:
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0x3c
        ret
    }
}
RE_HOOK(0x4900f0, grid_cell_segment_hit_4900f0, "83 ec 3c 53 8b 5c 24 48");

// C2M1 SSDrop: Nachrichtenfunktion des Tabelleneintrags 0x4d (Col_Bishop absetzen, Timer, Terran-Modus über 0x51a9b0),
// danach message_on_2_release_notify_538140.
// Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call
// über Zeiger).
// FUNCTION: STTA 0x508ea0
__declspec(naked) int __cdecl c2m1_ssdrop_message_508ea0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                         void* /*data*/) {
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
        cmp edi, 0xc13
        mov esi, dword ptr [eax + 0x8]
        ja L_508f79
        cmp edi, 0xc13
        jz L_508f65
        mov eax, edi
        dec eax
        jz L_508f20
        dec eax
        jz L_509019
        sub eax, 0x940
        jnz L_5090e4
        mov ecx, dword ptr [esi + 0x4]
        push 0x589070
        push ecx
        call dword ptr [table_entry_by_name_51bb70]
        mov edx, dword ptr [eax + 0x40]
        push 0x0
        and edx, 0xfffffffb
        push 0x0
        mov dword ptr [eax + 0x40], edx
        mov edx, dword ptr [eax + 0x90]
        push 0x27f
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x18
        jmp L_5090e4
    L_508f20:
        push 0x1
        push 0x0
        push 0x1
        push ebp
        mov dword ptr [esi + 0x4], ebx
        call dword ptr [timer_add_537610]
        mov ecx, dword ptr [esp + 0x38]
        mov dword ptr [esi], eax
        mov eax, dword ptr [esi + 0x4]
        push 0x4
        mov edx, dword ptr [ecx]
        push 0x588fd8
        push eax
        mov dword ptr [esi + 0x8], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov eax, dword ptr [ebp + 0x14]
        lea ecx, dword ptr [esp + 0x34]
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        push edx
        push eax
        call dword ptr [obj_inner_get_14_18_51cb40]
        add esp, 0x28
        jmp L_5090e4
    L_508f65:
        push 0x0
        push 0x0
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_5090e4
    L_508f79:
        mov eax, edi
        sub eax, 0xc14
        jz L_509074
        sub eax, 0x5
        jnz L_5090e4
        push 0x0
        push 0x0
        push 0x93b
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        push eax
        call dword ptr [send_11a_49ad60]
        mov ecx, dword ptr [esi + 0x4]
        push 0x589070
        push ecx
        mov dword ptr [esi + 0xc], eax
        call dword ptr [table_entry_by_name_51bb70]
        mov edx, dword ptr [esi + 0xc]
        mov edi, eax
        push 0x0
        push edi
        mov eax, dword ptr [edx + 0xcc]
        push 0xc15
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [edi + 0x40]
        add esp, 0x24
        and ecx, 0xfffffffc
        sub esp, 0x8
        or ecx, 0x4
        sub esp, 0x8
        mov dword ptr [edi + 0x40], ecx
        mov edx, dword ptr [esi + 0xc]
        mov dword ptr [edi + 0x90], edx
        mov eax, dword ptr [esi + 0xc]
        fld dword ptr [eax + 0x28]
        fstp qword ptr [esp + 0x10]
        fld dword ptr [eax + 0x24]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [eax + 0x20]
        fstp qword ptr [esp]
        push 0x589044
        call dword ptr [bt_log]
        mov edi, dword ptr [esp + 0x3c]
        add esp, 0x1c
    L_509019:
        mov eax, dword ptr [esi + 0x4]
        push 0x589070
        push eax
        call dword ptr [table_entry_by_name_51bb70]
        add esp, 0x8
        test eax, eax
        jz L_509050
        mov eax, dword ptr [eax + 0x90]
        test eax, eax
        jz L_509050
        mov ecx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x27f
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_509050:
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_509065
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi], 0x0
    L_509065:
        push 0x589030
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_5090e4
    L_509074:
        mov esi, dword ptr [esp + 0x28]
        mov eax, dword ptr [esi + 0xc]
        sub eax, 0x0
        jz L_5090c2
        dec eax
        jz L_5090a6
        dec eax
        jnz L_5090d3
        test ebx, ebx
        jz L_5090d3
        test byte ptr [ebx + 0x40], 0x4
        jz L_5090d3
        mov eax, dword ptr [ebx + 0x90]
        test eax, eax
        jz L_5090d3
        push esi
        push ebx
        call dword ptr [stss_set_terran_mode_51a9b0]
        add esp, 0x8
        jmp L_5090d3
    L_5090a6:
        test ebx, ebx
        jz L_5090d3
        mov eax, dword ptr [ebx + 0x40]
        test al, 0x4
        jz L_5090d3
        mov ecx, dword ptr [ebx + 0x90]
        test ecx, ecx
        jz L_5090d3
        and al, 0xfb
        mov dword ptr [ebx + 0x40], eax
        jmp L_5090d3
    L_5090c2:
        push 0x0
        push ebx
        push 0xc19
        push ebp
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_5090d3:
        mov edx, dword ptr [esi + 0x18]
        push edx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_5090e4:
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
RE_HOOK(0x508ea0, c2m1_ssdrop_message_508ea0, "51 53 8b 5c 24 18");

// C2M7 SS7 (Holland): Nachrichtenfunktion des Tabelleneintrags 0x64 (STSS_MESS_SETUNITMODE; 0xc14 mit Sprungtabelle
// 0x508b60, 4 Fälle, als cmp/je-Kette), danach message_on_2_release_notify_538140. Als naked asm 1:1 (mit cl übersetzt
// und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call über Zeiger).
// FUNCTION: STTA 0x5088f0
__declspec(naked) int __cdecl c2m7_ss7_message_5088f0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                      void* /*data*/) {
    __asm {
        sub esp, 0x80
        push ebx
        mov ebx, dword ptr [esp + 0x94]
        push ebp
        mov ebp, dword ptr [esp + 0x8c]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov edi, dword ptr [esp + 0x9c]
        cmp edi, 0xc13
        mov esi, dword ptr [eax + 0x8]
        ja L_5089e0
        cmp edi, 0xc13
        jz L_5089cc
        mov eax, edi
        dec eax
        jz L_50894b
        dec eax
        jnz L_508b2d
        push 0x588f80
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_508b2d
    L_50894b:
        mov ecx, dword ptr [esp + 0xa4]
        mov dword ptr [esi + 0x8], ebx
        push 0x4
        push 0x588f30
        mov edx, dword ptr [ecx]
        push ebx
        mov dword ptr [esi + 0xc], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov edx, dword ptr [ebp + 0x14]
        lea eax, dword ptr [esp + 0x20]
        lea ecx, dword ptr [esp + 0x1c]
        push eax
        push ecx
        push edx
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov edx, dword ptr [esi + 0x8]
        mov eax, dword ptr [esp + 0x28]
        mov ecx, dword ptr [esp + 0x2c]
        push 0x57198c
        push edx
        mov dword ptr [esi + 0x14], eax
        mov dword ptr [esi + 0x10], ecx
        call dword ptr [table_entry_by_name_51bb70]
        mov edi, eax
        mov eax, dword ptr [esi + 0x14]
        push eax
        call dword ptr [send_11a_49ad60]
        mov ecx, dword ptr [edi + 0x40]
        push 0x588f68
        and ecx, 0xfffffffc
        mov dword ptr [edi + 0x90], eax
        or ecx, 0x4
        mov dword ptr [edi + 0x40], ecx
        call dword ptr [bt_log]
        mov edi, dword ptr [esp + 0xc4]
        add esp, 0x28
        jmp L_508b2d
    L_5089cc:
        push 0x0
        push 0x0
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_508b2d
    L_5089e0:
        cmp edi, 0xc14
        jnz L_508b2d
        mov ecx, dword ptr [esp + 0xa4]
        mov eax, dword ptr [ecx + 0xc]
        cmp eax, 0x3
        ja L_508b15
        cmp eax, 0
        je L_508a4a
        cmp eax, 1
        je L_508a06
        cmp eax, 2
        je L_508a14
        cmp eax, 3
        je L_508a22
        int 3  // Sprungtabelle 0x508b60 (4 Einträge), eax vorher geprüft
    L_508a06:
        mov edx, dword ptr [esi + 0x14]
        push edx
        call dword ptr [send_11a_49ad60]
        jmp L_508b12
    L_508a14:
        mov eax, dword ptr [esi + 0x14]
        push eax
        call dword ptr [send_11a_49ad60]
        jmp L_508b12
    L_508a22:
        mov ecx, dword ptr [esi + 0x14]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        push 0x0
        push 0x0
        push 0x93e
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_508b15
    L_508a4a:
        mov ecx, dword ptr [ecx + 0x18]
        lea edx, dword ptr [esp + 0x68]
        lea eax, dword ptr [esp + 0x40]
        push edx
        push eax
        push 0x56c64c
        push ecx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x10
        cmp eax, 0x2
        jnz L_508b08
        mov edx, dword ptr [ebx + 0x90]
        mov eax, dword ptr [edx + 0x18]
        test eax, 0x10000
        jz L_508ac1
        lea eax, dword ptr [esp + 0x40]
        push eax
        call dword ptr [state_name_index_427880]
        lea ecx, dword ptr [esp + 0x6c]
        mov esi, eax
        push ecx
        call dword ptr [anim_name_index_427990]
        add esp, 0x8
        test esi, esi
        jl L_508b08
        test eax, eax
        jl L_508b08
        mov ecx, dword ptr [ebx + 0x90]
        test ecx, ecx
        jz L_508b08
        mov edx, dword ptr [ecx + 0xcc]
        push eax
        push esi
        push 0x27e
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_508b08
    L_508ac1:
        test eax, 0x20000
        jz L_508b08
        lea eax, dword ptr [esp + 0x18]
        push 0x564a18
        push eax
        mov dword ptr [esp + 0x44], 0x1
        mov dword ptr [esp + 0x40], 0x3f800000
        call dword ptr [crt_sprintf]
        mov edx, dword ptr [ebx + 0x90]
        lea ecx, dword ptr [esp + 0x20]
        push 0x0
        push ecx
        mov eax, dword ptr [edx + 0xcc]
        push 0x318
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x18
    L_508b08:
        push 0x587940
        call dword ptr [bt_log]
    L_508b12:
        add esp, 0x4
    L_508b15:
        mov ecx, dword ptr [esp + 0xa4]
        mov edx, dword ptr [ecx + 0x18]
        push edx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_508b2d:
        mov edx, dword ptr [esp + 0x98]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0xb0]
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
        add esp, 0x80
        ret
    }
}
RE_HOOK(0x5088f0, c2m7_ss7_message_5088f0, "81 ec 80 00 00 00");

// C2M5 SS2 (PlasmaBug01, Bridge): Nachrichtenfunktion des Tabelleneintrags 0x55 (STSS_MESS_SETBUGMODE),
// danach message_on_2_release_notify_538140.
// Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call
// über Zeiger).
// FUNCTION: STTA 0x507350
__declspec(naked) int __cdecl c2m5_ss2_message_507350(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                      void* /*data*/) {
    __asm {
        sub esp, 0x2c
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x38]
        mov ebx, dword ptr [esp + 0x44]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov edi, dword ptr [esp + 0x50]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x48]
        cmp eax, 0xc13
        ja L_507453
        cmp eax, 0xc13
        jz L_50743f
        dec eax
        jz L_5073be
        dec eax
        jnz L_5075a2
        mov esi, dword ptr [esi + 0x18]
        test esi, esi
        jz L_5073ac
        mov ecx, dword ptr [esi + 0xcc]
        push 0x0
        push 0x0
        push 0x31b
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_5073ac:
        push 0x588c0c
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_5075a2
    L_5073be:
        mov dword ptr [esi + 0x8], ebx
        mov edx, dword ptr [edi]
        push 0x3
        push 0x588bc8
        push ebx
        mov dword ptr [esi + 0xc], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov edx, dword ptr [ebp + 0x14]
        lea eax, dword ptr [esp + 0x4c]
        lea ecx, dword ptr [esp + 0x1c]
        push eax
        push ecx
        push edx
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov eax, dword ptr [esp + 0x58]
        xor ecx, ecx
        push ecx
        push ecx
        push 0x93c
        push eax
        mov dword ptr [esi + 0x10], eax
        mov dword ptr [esi + 0x14], ecx
        mov dword ptr [esi + 0x18], ecx
        call dword ptr [input_dispatch]
        mov dword ptr [esi + 0x14], eax
        mov eax, dword ptr [esi + 0x10]
        push 0x0
        push 0x0
        push 0x93d
        push eax
        call dword ptr [input_dispatch]
        push eax
        call dword ptr [send_11a_49ad60]
        mov ecx, dword ptr [esi + 0x8]
        push 0x588b8c
        push ecx
        mov dword ptr [esi + 0x18], eax
        call dword ptr [table_entry_by_name_51bb70]
        mov edx, dword ptr [esi + 0x18]
        add esp, 0x44
        mov dword ptr [eax + 0x90], edx
        jmp L_5075a2
    L_50743f:
        push 0x0
        push 0x0
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_5075a2
    L_507453:
        cmp eax, 0xc14
        jnz L_5075a2
        mov eax, dword ptr [edi + 0xc]
        sub eax, 0x0
        jz L_50752b
        dec eax
        jz L_507490
        dec eax
        jnz L_507591
        push 0x0
        push 0x0
        push 0x93e
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_507591
    L_507490:
        mov eax, dword ptr [esi + 0x14]
        test eax, eax
        jz L_507591
        push 0x0
        push 0x0
        push 0xc1b
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [eax]
        add esp, 0x10
        mov dword ptr [esp + 0x14], ecx
        lea ecx, dword ptr [esp + 0x40]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x1c], edx
        lea edx, dword ptr [esp + 0x18]
        mov eax, dword ptr [eax + 0x8]
        push edx
        push 0x56bd04
        mov dword ptr [esp + 0x28], eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_54aa40]
        mov eax, dword ptr [esp + 0x50]
        push 0x0
        push 0x1
        push 0xc1a
        mov eax, dword ptr [eax + 0x8]
        mov ecx, dword ptr [eax + 0x20]
        or ecx, 0x4
        mov dword ptr [eax + 0x20], ecx
        mov ecx, dword ptr [esi + 0x14]
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x14]
        push 0x0
        push 0x0
        push 0xc19
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x30
        push 0x0
        push 0x0
        push 0x93e
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_507591
    L_50752b:
        mov edx, dword ptr [edi + 0x18]
        lea eax, dword ptr [esp + 0x28]
        lea ecx, dword ptr [esp + 0x14]
        push eax
        push ecx
        push 0x56c64c
        push edx
        call dword ptr [crt_sscanf_54d6d9]
        lea eax, dword ptr [esp + 0x24]
        push eax
        call dword ptr [state_name_index_434410]
        lea ecx, dword ptr [esp + 0x3c]
        mov esi, eax
        push ecx
        call dword ptr [state_name_index_434410]
        add esp, 0x18
        test esi, esi
        jl L_507584
        test eax, eax
        jl L_507584
        mov ecx, dword ptr [ebx + 0x90]
        test ecx, ecx
        jz L_507584
        mov edx, dword ptr [ecx + 0xcc]
        push eax
        push esi
        push 0x319
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_507584:
        push 0x5877d0
        call dword ptr [bt_log]
        add esp, 0x4
    L_507591:
        mov eax, dword ptr [edi + 0x18]
        push eax
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_5075a2:
        mov edx, dword ptr [esp + 0x48]
        mov eax, dword ptr [esp + 0x44]
        sub esp, 0xc
        mov ecx, esp
        push eax
        push ebp
        mov dword ptr [ecx], edx
        mov dword ptr [ecx + 0x4], ebx
        mov dword ptr [ecx + 0x8], edi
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
RE_HOOK(0x507350, c2m5_ss2_message_507350, "83 ec 2c 53 55 8b 6c 24 38");

// Zeichenrückruf: Grundelement (0x51d490), Überschrift 0x1d5/0x1d6, Liste über level_select_list_draw_52a280,
// die Einträge 1 bis 3 von table_58cd38_entry und unten "Ver %s" mit build_version. Rückgabe 1.
// Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call
// über Zeiger).
// FUNCTION: STTA 0x52a000
__declspec(naked) int __cdecl level_select_screen_draw_52a000(void* /*view*/, void* /*a2*/, void* /*p*/) {
    __asm {
        mov eax, dword ptr [esp + 0xc]
        mov edx, dword ptr [esp + 0x8]
        push ebx
        push ebp
        mov ebp, dword ptr [eax + 0x8]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x14]
        mov ecx, dword ptr [ebp]
        push eax
        push edx
        push edi
        mov esi, dword ptr [ecx + 0x10]
        call dword ptr [send_35fff_table560990_7_51d490]
        mov eax, dword ptr [esi + 0xc]
        push 0x40000000
        push 0x0
        push 0x0
        mov ecx, dword ptr [eax]
        push ecx
        push edi
        call dword ptr [list58_call_53a780_53b030]
        mov edx, dword ptr [esi + 0xc]
        push 0x1
        push 0x0
        mov eax, dword ptr [edx]
        push eax
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ebx, eax
        mov eax, dword ptr [ebp + 0x14]
        add esp, 0x2c
        test eax, eax
        jz L_52a06d
        add eax, 0x50
        push eax
        push 0x1d6
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [va_format]
        add esp, 0x8
        jmp L_52a07a
    L_52a06d:
        push 0x1d5
        call dword ptr [locale_get_string]
        add esp, 0x4
    L_52a07a:
        mov ecx, eax
        mov eax, dword ptr [ebx + 0x14]
        fild dword ptr [ebx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ebx + 0xc]
        push 0xffcfe1ff
        push 0x3f800000
        sar eax, 0x1
        push ecx
        add eax, edx
        mov dword ptr [esp + 0x28], eax
        fstp dword ptr [esp]
        fild dword ptr [esp + 0x28]
        push ecx
        fstp dword ptr [esp]
        push ecx
        call dword ptr [global_5b1910_get]
        push eax
        push edi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        mov ecx, dword ptr [esi + 0xc]
        push 0x40000000
        push 0x0
        push 0x0
        mov edx, dword ptr [ecx + 0x18]
        push edx
        push edi
        call dword ptr [list58_call_53a780_53b030]
        mov eax, dword ptr [esi + 0xc]
        add esp, 0x30
        mov eax, dword ptr [eax + 0x4]
        push 0x3fc00000
        push ecx
        fild dword ptr [eax + 0x50]
        fsubr dword ptr ds:[0x55c964]
        fstp dword ptr [esp]
        fild dword ptr [eax + 0x4c]
        push ecx
        fsubr dword ptr ds:[0x55c960]
        fstp dword ptr [esp]
        push eax
        push edi
        call dword ptr [list58_call_53a780_53b030]
        mov ecx, dword ptr [esi + 0x10]
        push -0x1
        mov edx, dword ptr [ecx + 0x4]
        push edx
        push edi
        call dword ptr [input_dispatch_833_all_4054b0]
        push 0x0
        call dword ptr [font_get_402d70]
        fild dword ptr [eax]
        push 0x0
        fst dword ptr [esp + 0x40]
        fadd dword ptr ds:[0x55c318]
        fstp dword ptr [esp + 0x44]
        call dword ptr [table_58cd38_entry]
        mov ecx, dword ptr [eax + 0x4]
        mov esi, 0x1
        add esp, 0x28
        cmp ecx, esi
        jnz L_52a147
        call dword ptr [global_5b1c30_get]
        push eax
        push ebp
        call dword ptr [level_select_list_draw_52a280]
        fstp dword ptr [esp + 0x24]
        add esp, 0x8
    L_52a147:
        push esi
        call dword ptr [table_58cd38_entry]
        mov ecx, dword ptr [eax + 0x4]
        add esp, 0x4
        cmp ecx, esi
        jnz L_52a19a
        mov eax, dword ptr [esp + 0x1c]
        push 0xff00ff00
        push 0x3f800000
        push eax
        push 0x0
        push esi
        call dword ptr [table_58cd38_entry]
        mov ecx, dword ptr [eax + 0x8]
        add esp, 0x4
        push ecx
        push 0x0
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1c30_get]
        push eax
        call dword ptr [string_draw_with_shadow_538780]
        fld dword ptr [esp + 0x38]
        fadd dword ptr [esp + 0x34]
        add esp, 0x1c
        fstp dword ptr [esp + 0x1c]
    L_52a19a:
        push 0x2
        call dword ptr [table_58cd38_entry]
        mov ecx, dword ptr [eax + 0x4]
        add esp, 0x4
        cmp ecx, esi
        jnz L_52a1ef
        mov edx, dword ptr [esp + 0x1c]
        push 0xff00ff00
        push 0x3f800000
        push edx
        push 0x0
        push 0x2
        call dword ptr [table_58cd38_entry]
        mov eax, dword ptr [eax + 0x8]
        add esp, 0x4
        push eax
        push 0x0
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1c30_get]
        push eax
        call dword ptr [string_draw_with_shadow_538780]
        fld dword ptr [esp + 0x38]
        fadd dword ptr [esp + 0x34]
        add esp, 0x1c
        fstp dword ptr [esp + 0x1c]
    L_52a1ef:
        push 0x3
        call dword ptr [table_58cd38_entry]
        mov ecx, dword ptr [eax + 0x4]
        add esp, 0x4
        cmp ecx, esi
        jnz L_52a238
        mov ecx, dword ptr [esp + 0x1c]
        push 0xff00ff00
        push 0x3f800000
        push ecx
        push 0x0
        push 0x3
        call dword ptr [table_58cd38_entry]
        mov edx, dword ptr [eax + 0x8]
        add esp, 0x4
        push edx
        push 0x0
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1c30_get]
        push eax
        call dword ptr [string_draw_with_shadow_538780]
        add esp, 0x1c
    L_52a238:
        push -0x1
        push 0x3f800000
        call dword ptr [global_5b1910_get]
        fild dword ptr [eax]
        push ecx
        fsubr dword ptr ds:[0x55c964]
        fstp dword ptr [esp]
        push 0x43a00000
        call dword ptr [build_version]
        push eax
        push 0x58b900
        call dword ptr [va_format]
        add esp, 0x8
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push edi
        call dword ptr [string_draw_minus_width_538730]
        add esp, 0x1c
        mov eax, esi
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
}
RE_HOOK(0x52a000, level_select_screen_draw_52a000, "8b 44 24 0c 8b 54 24 08");

// Zeichenrückruf: Grundelement (0x51d490), Rechtecke (0x51ef50), je nach Modus (p+8)->+0x2d8 die Texte 0x421/0x422,
// unit_stats_screen_draw_51f080 (Modus 1) oder rows_14_draw_51fdd0 (Modus 2), gedrehter Text 0x424. Rückgabe 1.
// Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call
// über Zeiger).
// FUNCTION: STTA 0x51ecc0
__declspec(naked) int __cdecl unit_screen_draw_51ecc0(void* /*view*/, void* /*a2*/, void* /*p*/) {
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
        mov ecx, dword ptr [edi + 0x4]
        push esi
        mov ebx, dword ptr [ecx + 0x10]
        call dword ptr [send_35fff_table560990_7_51d490]
        mov eax, dword ptr [ebx + 0xc]
        push 0x40000000
        push 0x0
        push 0x0
        mov ecx, dword ptr [eax + 0x50]
        push ecx
        push esi
        call dword ptr [list58_call_53a780_53b030]
        mov edx, dword ptr [edi + 0x20]
        push -0x1
        push edx
        push esi
        call dword ptr [input_dispatch_833_all_4054b0]
        push edi
        push esi
        call dword ptr [draw_list_rects_51ef50]
        mov eax, dword ptr [edi + 0x2d8]
        add esp, 0x34
        cmp eax, 0x2
        jz L_51edc5
        mov eax, dword ptr [ebx + 0xc]
        push 0x40000000
        push 0x0
        push ecx
        mov eax, dword ptr [eax + 0x74]
        fild dword ptr [eax + 0x4c]
        fsubr dword ptr ds:[0x55c960]
        fstp dword ptr [esp]
        push eax
        push esi
        call dword ptr [list58_call_53a780_53b030]
        mov ecx, dword ptr [ebx + 0xc]
        push 0x3e8
        push 0x0
        mov eax, dword ptr [ecx + 0x74]
        push eax
        fild dword ptr [eax + 0x4c]
        fsubr dword ptr ds:[0x55c960]
        fstp dword ptr [esp + 0x38]
        call dword ptr [list_58_find_next_by_key_539f20]
        mov dword ptr [esp + 0x3c], eax
        call dword ptr [renderer_table]
        mov ebp, eax
        call dword ptr [display_get]
        push eax
        call dword ptr [ebp + 0x40]
        push 0x421
        call dword ptr [locale_get_string]
        mov ecx, dword ptr [esp + 0x44]
        mov ebp, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        fild dword ptr [ecx + 0x10]
        cdq
        push 0xff3b3b3b
        push 0x3f800000
        sub eax, edx
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        mov dword ptr [esp + 0x28], eax
        push ecx
        fild dword ptr [esp + 0x2c]
        fiadd dword ptr [ecx + 0xc]
        fadd dword ptr [esp + 0x28]
        fstp dword ptr [esp]
        push ebp
        push 0x2
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_5386e0]
        add esp, 0x1c
    L_51edc5:
        mov eax, dword ptr [edi + 0x2d8]
        dec eax
        jz L_51ee91
        dec eax
        jnz L_51ee9b
        mov edx, dword ptr [ebx + 0xc]
        push 0x40000000
        push 0x0
        push ecx
        mov ebp, dword ptr [edx + 0x7c]
        fild dword ptr [ebp + 0x4c]
        fsubr dword ptr ds:[0x55c960]
        fstp dword ptr [esp]
        push ebp
        push esi
        call dword ptr [list58_call_53a780_53b030]
        fild dword ptr [ebp + 0x4c]
        push 0x3e8
        push 0x0
        push ebp
        fsubr dword ptr ds:[0x55c960]
        fstp dword ptr [esp + 0x38]
        call dword ptr [list_58_find_next_by_key_539f20]
        mov dword ptr [esp + 0x3c], eax
        call dword ptr [renderer_table]
        mov ebp, eax
        call dword ptr [display_get]
        push eax
        call dword ptr [ebp + 0x40]
        push 0x422
        call dword ptr [locale_get_string]
        mov ecx, dword ptr [esp + 0x44]
        mov ebp, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        fild dword ptr [ecx + 0x10]
        cdq
        push 0xff3b3b3b
        push 0x3f800000
        sub eax, edx
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        mov dword ptr [esp + 0x28], eax
        push ecx
        fild dword ptr [esp + 0x2c]
        fiadd dword ptr [ecx + 0xc]
        fadd dword ptr [esp + 0x28]
        fstp dword ptr [esp]
        push ebp
        push 0x2
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_5386e0]
        push edi
        push esi
        call dword ptr [rows_14_draw_51fdd0]
        mov eax, dword ptr [edi + 0x24]
        push -0x1
        push eax
        push esi
        call dword ptr [input_dispatch_833_all_4054b0]
        add esp, 0x30
        jmp L_51ee9b
    L_51ee91:
        push edi
        push esi
        call dword ptr [unit_stats_screen_draw_51f080]
        add esp, 0x8
    L_51ee9b:
        push 0x3fc90fdb
        call dword ptr [global_5bcb18_set]
        mov ecx, dword ptr [ebx + 0xc]
        push 0x3e8
        push 0x0
        mov edx, dword ptr [ecx + 0x50]
        push edx
        call dword ptr [list_58_find_next_by_key_539f20]
        push 0x424
        mov edi, eax
        call dword ptr [locale_get_string]
        mov ebx, eax
        mov eax, dword ptr [edi + 0x18]
        cdq
        sub eax, edx
        add esp, 0x14
        sar eax, 0x1
        mov dword ptr [esp + 0x1c], eax
        push ebx
        fild dword ptr [esp + 0x20]
        push 0x2
        fiadd dword ptr [edi + 0x10]
        fstp dword ptr [esp + 0x24]
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        call dword ptr [string_sum_table_1c_5384b0]
        cdq
        sub eax, edx
        add esp, 0x8
        sar eax, 0x1
        mov dword ptr [esp + 0x18], eax
        push 0xff3b3b3b
        fild dword ptr [esp + 0x1c]
        push 0x3f800000
        fsubr dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x24]
        mov eax, dword ptr [esp + 0x24]
        fild dword ptr [edi + 0xc]
        push eax
        push ecx
        fstp dword ptr [esp]
        push ebx
        push 0x2
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        push esi
        call dword ptr [string_draw_5386a0]
        push 0x0
        call dword ptr [global_5bcb18_set]
        add esp, 0x20
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
}
RE_HOOK(0x51ecc0, unit_screen_draw_51ecc0, "8b 44 24 0c 8b 54 24 08");

// Nachrichtenfunktion des Tabelleneintrags 0xbd (Modell Export\Pows\statue.pow): 1 Init (Objekt anlegen, Spur,
// Ereignis), 2 Objekte freigeben, 0x118/0x216/0x218/0x24f Abfragen, sonst message_on_2_release_notify_538140. Als naked
// asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call über
// Zeiger).
// FUNCTION: STTA 0x475760
__declspec(naked) int __cdecl pow_statue_message_475760(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                        void* /*data*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0x2c
        mov ecx, dword ptr [eax + 0x2c]
        push ebx
        mov ebx, dword ptr [esp + 0x3c]
        push esi
        mov esi, dword ptr [ecx + 0x8]
        cmp ebx, 0x216
        push edi
        ja L_47599f
        jz L_475987
        mov eax, ebx
        dec eax
        jz L_47580f
        dec eax
        jz L_4757a2
        sub eax, 0x116
        jnz L_4757e1
        mov eax, dword ptr [esi]
        pop edi
        pop esi
        pop ebx
        add esp, 0x2c
        ret
    L_4757a2:
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi]
        mov ebx, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_4757dd
    L_4757bb:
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
        jnz L_4757bb
    L_4757dd:
        mov ebx, dword ptr [esp + 0x44]
    L_4757e1:
        mov ecx, dword ptr [esp + 0x48]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x58]
        mov eax, esp
        mov dword ptr [eax], ebx
        mov dword ptr [eax + 0x4], ecx
        mov ecx, dword ptr [esp + 0x48]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x4c]
        push eax
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebx
        add esp, 0x2c
        ret
    L_47580f:
        mov ecx, dword ptr [esp + 0x48]
        lea edx, dword ptr [esp + 0xc]
        push 0x3f800000
        push edx
        mov dword ptr [esi], ecx
        call dword ptr [display_get]
        push eax
        push 0x565db4
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x28]
        add esp, 0x10
        rep stosd
        mov eax, dword ptr [esp + 0x4c]
        push 0x0
        mov dword ptr [esp + 0x28], 0x0
        mov dword ptr [esp + 0x2c], 0x0
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [eax + 0xc]
        fld dword ptr [eax + 0x10]
        fadd dword ptr ds:[0x55c52c]
        lea eax, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x1c], ecx
        mov ecx, dword ptr [esp + 0x10]
        push eax
        push 0x0
        push 0x0
        fstp dword ptr [esp + 0x30]
        push ecx
        mov dword ptr [esp + 0x30], edx
        mov dword ptr [esp + 0x40], 0x3f800000
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x3f800000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edx, dword ptr ds:[0x565da8]
        mov edi, eax
        push edx
        push edi
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [esi + 0x8], eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x24
        test eax, eax
        jz L_4758d7
        mov dword ptr [eax + 0x8], edi
        push eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_push_back]
        add esp, 0x8
    L_4758d7:
        mov ecx, dword ptr [esp + 0x3c]
        push 0x0
        push 0x0
        push 0x216
        push ecx
        call dword ptr [input_dispatch]
        mov dword ptr [esi + 0x4], eax
        mov dword ptr [eax + 0x24], 0x0
        mov edx, dword ptr [esi + 0x4]
        push 0x0
        mov dword ptr [edx + 0x28], 0x0
        call dword ptr [fpu_sin]
        mov eax, dword ptr [esi + 0x4]
        push 0x0
        fstp dword ptr [eax + 0x2c]
        call dword ptr [fpu_cos]
        mov ecx, dword ptr [esi + 0x4]
        push 0x3f800000
        push 0x1
        push 0x0
        fstp dword ptr [ecx + 0x30]
        mov edx, dword ptr [esi]
        mov eax, dword ptr [esi + 0x4]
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
        mov eax, dword ptr [esi + 0x4]
        mov dword ptr [eax + 0x34], 0x3f800000
        mov ecx, dword ptr [esi + 0x8]
        mov edx, dword ptr [esi + 0x4]
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [esi + 0x8]
        mov edx, dword ptr [esi + 0x4]
        lea eax, dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x40], esi
        push eax
        push 0x53f5c0
        push ecx
        push 0x0
        push edx
        mov dword ptr [esp + 0x58], 0x0
        call dword ptr [event_insert_type_field_5421a0]
        add esp, 0x48
        jmp L_4757e1
    L_475987:
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        mov eax, dword ptr [eax + 0x8]
        add esp, 0x4
        pop edi
        pop esi
        pop ebx
        add esp, 0x2c
        ret
    L_47599f:
        mov eax, ebx
        sub eax, 0x218
        jz L_4759ba
        sub eax, 0x37
        jnz L_4757e1
        pop edi
        pop esi
        xor eax, eax
        pop ebx
        add esp, 0x2c
        ret
    L_4759ba:
        mov ecx, dword ptr [esp + 0x48]
        mov dword ptr [esp + 0xc], 0x0
        mov edx, dword ptr [esp + 0xc]
        mov dword ptr [esp + 0x10], 0x0
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [ecx], edx
        mov dword ptr [esp + 0x14], 0x3f800000
        mov edx, dword ptr [esp + 0x14]
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], edx
        jmp L_4757e1
    }
}
RE_HOOK(0x475760, pow_statue_message_475760, "8b 44 24 04 83 ec 2c");

// Nachrichtenfunktion des Tabelleneintrags 0x7c (Sprite flare01.ppm): 1 Init (Timer, Listeneinträge 0x539020/0x538f00),
// 2 Freigabe, 8 Position nachführen, 0xc13/0xc14; danach message_on_2_release_notify_538140.
// Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call
// über Zeiger).
// FUNCTION: STTA 0x4fb6d0
__declspec(naked) int __cdecl flare_effect_message_4fb6d0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                          void* /*data*/) {
    __asm {
        sub esp, 0x3c
        push ebx
        mov ebx, dword ptr [esp + 0x44]
        push ebp
        mov ebp, dword ptr [esp + 0x58]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x58]
        mov esi, dword ptr [eax + 0x8]
        cmp edi, 0x8
        ja L_4fb865
        cmp edi, 0x8
        jz L_4fb84d
        mov eax, edi
        dec eax
        jz L_4fb73c
        dec eax
        jnz L_4fb93c
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_4fb71c
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi], 0x0
    L_4fb71c:
        mov eax, dword ptr [esi + 0x18]
        test eax, eax
        jz L_4fb93c
        push eax
        call dword ptr [list_delete_safe]
        add esp, 0x4
        mov dword ptr [esi + 0x18], 0x0
        jmp L_4fb93c
    L_4fb73c:
        push 0x1
        push 0x0
        push 0x1
        push ebx
        call dword ptr [timer_add_537610]
        add esp, 0x10
        mov dword ptr [esi], eax
        lea edi, dword ptr [esi + 0x1c]
        call dword ptr [display_get]
        mov ecx, dword ptr [eax + 0x74]
        push 0x1
        push edi
        push 0x5872ec
        mov ebp, dword ptr [ecx + 0x8]
        call dword ptr [display_get]
        push eax
        call dword ptr [ebp + 0x7c]
        mov dword ptr [esp + 0x20], 0x3f800000
        mov edx, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x24], 0x3f800000
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], edx
        lea ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], eax
        push 0x3f800000
        lea edx, dword ptr [esp + 0x24]
        push ecx
        lea eax, dword ptr [esp + 0x38]
        push edx
        mov edx, dword ptr [edi]
        lea ecx, dword ptr [esp + 0x44]
        push eax
        push ecx
        push 0x667
        push edx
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
        mov dword ptr [esp + 0x74], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        lea ecx, dword ptr [esp + 0x30]
        mov dword ptr [esi + 0x10], eax
        push 0x100a80
        push 0x0
        push 0x3f000000
        push 0x41200000
        push 0x41200000
        push ecx
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        mov edi, dword ptr [esp + 0x78]
        mov ebp, dword ptr [esp + 0x80]
        add esp, 0x20
        mov dword ptr [esi + 0x18], eax
        jmp L_4fb93c
    L_4fb84d:
        mov edx, dword ptr [esi + 0xc]
        mov eax, dword ptr [esi + 0x18]
        add edx, 0x44
        push edx
        push eax
        call dword ptr [copy_vec3_to_14_4554b0]
        add esp, 0x8
        jmp L_4fb93c
    L_4fb865:
        mov eax, edi
        sub eax, 0xc13
        jz L_4fb92d
        dec eax
        jnz L_4fb93c
        mov eax, dword ptr [ebp + 0xc]
        test eax, eax
        jnz L_4fb91a
        mov edx, dword ptr [ebp + 0x18]
        lea ecx, dword ptr [esp + 0x50]
        push ecx
        push 0x569208
        push edx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_4fb91a
        mov eax, dword ptr [esi + 0x18]
        test eax, eax
        jz L_4fb8b6
        push eax
        call dword ptr [list_delete_safe]
        add esp, 0x4
        mov dword ptr [esi + 0x18], 0x0
    L_4fb8b6:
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
    L_4fb91a:
        mov edx, dword ptr [ebp + 0x18]
        push edx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_4fb93c
    L_4fb92d:
        push 0x0
        push 0x0
        push 0x2
        push ebx
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4fb93c:
        mov ecx, dword ptr [esp + 0x5c]
        mov edx, dword ptr [esp + 0x54]
        sub esp, 0xc
        mov eax, esp
        push edx
        push ebx
        mov dword ptr [eax], edi
        mov dword ptr [eax + 0x4], ecx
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
RE_HOOK(0x4fb6d0, flare_effect_message_4fb6d0, "83 ec 3c 53 8b 5c 24 44");

// SS C3M4 DS: Nachrichtenfunktion des Tabelleneintrags 0xfa (Landungsschiff suchen/anlegen, Deckenhöhe über 0x50ba30,
// Timer), danach message_on_2_release_notify_538140.
// Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call
// über Zeiger).
// FUNCTION: STTA 0x50b790
__declspec(naked) int __cdecl c3m4_dropship_message_50b790(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                           void* /*data*/) {
    __asm {
        sub esp, 0xc
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x18]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x28]
        dec eax
        jz L_50b8bb
        dec eax
        jz L_50b862
        sub eax, 0x6
        jnz L_50b9f6
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0xc]
        mov al, byte ptr [esi]
        xor ebx, ebx
        test al, 0x10
        fstp dword ptr [esi + 0xc]
        jnz L_50b7db
        push esi
        call dword ptr [spw_fields_init_flag10_50bce0]
        add esp, 0x4
        mov dword ptr [esi + 0xc], ebx
    L_50b7db:
        mov ecx, dword ptr [esi]
        test cl, 0x2
        jnz L_50b7ff
        test cl, 0x10
        jz L_50b7ff
        fld dword ptr [esi + 0xc]
        fcomp dword ptr ds:[0x55c308]
        fnstsw ax
        test ah, 0x41
        jnz L_50b7ff
        or ecx, 0x2
        mov dword ptr [esi + 0xc], ebx
        mov dword ptr [esi], ecx
    L_50b7ff:
        mov eax, dword ptr [esi]
        test al, 0x2
        jz L_50b84d
        test al, 0x4
        jnz L_50b84d
        mov eax, dword ptr [esi + 0x1c]
        cmp eax, ebx
        jz L_50b84d
        mov edi, eax
        call dword ptr [frame_seconds_get]
        fmul dword ptr ds:[0x55c94c]
        fadd dword ptr [edi + 0x20]
        fstp dword ptr [edi + 0x20]
        mov ecx, dword ptr [esi + 0x1c]
        fld dword ptr [ecx + 0x20]
        fcomp dword ptr [esi + 0x24]
        fnstsw ax
        test ah, 0x41
        jnz L_50b84d
        mov edx, dword ptr [esi + 0x24]
        push ebx
        mov dword ptr [ecx + 0x20], edx
        mov ecx, dword ptr [esi]
        push ebx
        or cl, 0x84
        push 0x2
        push ebp
        mov dword ptr [esi], ecx
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_50b84d:
        mov eax, dword ptr [esi + 0x40]
        mov ecx, dword ptr [esi + 0x1c]
        push eax
        push ecx
        call dword ptr [cast_vector_from_quat_4704a0]
        add esp, 0x8
        jmp L_50b9f6
    L_50b862:
        push 0x5899d0
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x1c]
        xor ebx, ebx
        add esp, 0x4
        cmp eax, ebx
        jz L_50b890
        push eax
        call dword ptr [node_recycle_by_key_511d90]
        mov edx, dword ptr [esi + 0x1c]
        push edx
        call dword ptr [spw_object_free_53f970]
        add esp, 0x8
        mov dword ptr [esi + 0x40], ebx
        mov dword ptr [esi + 0x1c], ebx
    L_50b890:
        mov eax, dword ptr [esi + 0x8]
        cmp eax, ebx
        jz L_50b8a3
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x8], ebx
    L_50b8a3:
        mov eax, dword ptr [ebp + 0x14]
        push ebx
        push ebp
        push 0x1813
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_50b9f6
    L_50b8bb:
        push 0x5899ac
        call dword ptr [bt_log]
        mov ecx, 0x11
        xor eax, eax
        mov edi, esi
        xor ebx, ebx
        rep stosd
        mov edi, dword ptr [esp + 0x30]
        mov dword ptr [esi], ebx
        mov dword ptr [esi + 0x4], ebx
        mov dword ptr [esi + 0xc], ebx
        mov dword ptr [esi + 0x8], ebx
        mov dword ptr [esi + 0x38], ebx
        mov dword ptr [esi + 0x1c], ebx
        mov dword ptr [esi + 0x3c], ebp
        mov ecx, dword ptr [edi]
        add edi, 0x8
        mov dword ptr [esi + 0x4], ecx
        mov edx, dword ptr [edi - 0x4]
        push edi
        mov dword ptr [esi + 0x20], edx
        call dword ptr [ground_height_max_50ba30]
        mov eax, dword ptr [esi + 0x20]
        add esp, 0x8
        fstp dword ptr [esi + 0x24]
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_28_find_by_name_542750]
        add esp, 0x8
        cmp eax, ebx
        mov dword ptr [esi + 0x1c], eax
        jnz L_50b950
        mov edx, dword ptr [edi + 0x4]
        mov ecx, dword ptr [edi]
        mov eax, dword ptr [edi + 0x8]
        mov dword ptr [esp + 0x14], edx
        mov edx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x10], ecx
        mov ecx, dword ptr [esi + 0x24]
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr [edx + 0x14]
        mov dword ptr [esp + 0x18], ecx
        lea ecx, dword ptr [esp + 0x10]
        push eax
        push ecx
        push esi
        call dword ptr [c3m4_dropship_create_50baf0]
        add esp, 0xc
        jmp L_50b997
    L_50b950:
        mov edx, dword ptr [esi + 0x20]
        push edx
        push 0x589984
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x1c]
        lea edx, dword ptr [esi + 0x28]
        add esp, 0x8
        lea ecx, dword ptr [eax + 0x24]
        add eax, 0x18
        mov edi, dword ptr [ecx]
        mov dword ptr [edx], edi
        mov edi, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], edi
        mov edi, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], edi
        mov ecx, dword ptr [ecx + 0xc]
        mov dword ptr [edx + 0xc], ecx
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x10], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x14], ecx
        mov edx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x18], edx
    L_50b997:
        fld dword ptr [esi + 0x24]
        fadd dword ptr ds:[0x55c63c]
        sub esp, 0x8
        sub esp, 0x8
        sub esp, 0x8
        fstp dword ptr [esi + 0x24]
        fld dword ptr [esp + 0x30]
        fstp qword ptr [esp + 0x10]
        fld dword ptr [esp + 0x2c]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [esp + 0x28]
        fstp qword ptr [esp]
        push 0x58980c
        call dword ptr [bt_log]
        fld dword ptr [esi + 0x24]
        add esp, 0x14
        fstp qword ptr [esp]
        push 0x589954
        call dword ptr [bt_log]
        push 0x1
        push ebx
        push 0x1
        push ebp
        call dword ptr [timer_add_537610]
        add esp, 0x1c
        mov dword ptr [esi + 0x8], eax
        call dword ptr [frame_stats_warmup]
    L_50b9f6:
        mov ecx, dword ptr [esp + 0x28]
        mov edx, dword ptr [esp + 0x2c]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x3c]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0x30]
        push edx
        push ebp
        mov dword ptr [eax + 0x8], ecx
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
RE_HOOK(0x50b790, c3m4_dropship_message_50b790, "83 ec 0c 53 55 8b 6c 24 18");

// C1M6 SS4 (Col/James Owen, Troop01): Nachrichtenfunktion des Tabelleneintrags 0x49 (0xc14 mit Sprungtabelle 0x5036c8,
// 4 Fälle, als cmp/je-Kette), danach message_on_2_release_notify_538140.
// Als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call
// über Zeiger).
// FUNCTION: STTA 0x503430
__declspec(naked) int __cdecl c1m6_ss4_message_503430(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*a4*/,
                                                      void* /*data*/) {
    __asm {
        sub esp, 0x14
        push ebx
        mov ebx, dword ptr [esp + 0x24]
        push ebp
        push esi
        mov ebp, dword ptr [esp + 0x30]
        push edi
        mov edi, dword ptr [esp + 0x28]
        cmp ebx, 0xc13
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        ja L_503626
        cmp ebx, 0xc13
        jz L_503615
        mov eax, ebx
        dec eax
        jz L_5034d2
        dec eax
        jnz L_50369f
        mov eax, dword ptr [esi + 0x14]
        test eax, eax
        jz L_503490
        mov eax, dword ptr [eax + 0xc4]
        mov edx, dword ptr [eax + 0x7c]
        and dl, 0x7f
        mov dword ptr [eax + 0x7c], edx
        mov ecx, dword ptr [esi + 0x14]
        mov eax, dword ptr [ecx + 0xc4]
        or dword ptr [eax + 0x7c], 0x8
    L_503490:
        mov edx, dword ptr [esi + 0x14]
        push 0x0
        push 0x0
        push 0x27f
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x10]
        push 0x0
        push 0x0
        push 0x27f
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        push 0x5882e8
        call dword ptr [bt_log]
        add esp, 0x24
        jmp L_50369f
    L_5034d2:
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [esi + 0x8], ebp
        push 0x4
        push 0x588298
        mov ecx, dword ptr [eax]
        push ebp
        mov dword ptr [esi + 0xc], ecx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov ecx, dword ptr [edi + 0x14]
        lea edx, dword ptr [esp + 0x20]
        lea eax, dword ptr [esp + 0x1c]
        push edx
        push eax
        push ecx
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov ecx, dword ptr [esi + 0x8]
        mov edx, dword ptr [esp + 0x28]
        mov eax, dword ptr [esp + 0x2c]
        push 0x58827c
        push ecx
        mov dword ptr [esi + 0x10], edx
        mov dword ptr [esi + 0x30], eax
        call dword ptr [table_entry_by_name_51bb70]
        mov edx, dword ptr [eax + 0x40]
        mov dword ptr [esp + 0x38], 0x0
        and edx, 0xfffffffc
        mov dword ptr [esp + 0x3c], 0xbf800000
        or edx, 0x4
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [eax + 0x40], edx
        mov ecx, dword ptr [esi + 0x10]
        mov dword ptr [eax + 0x90], ecx
        call dword ptr [send_11b_49adc0]
        mov edx, dword ptr [esi + 0x8]
        push 0x5882dc
        push edx
        mov edi, eax
        call dword ptr [table_entry_by_name_51bb70]
        mov ebx, eax
        push 0x0
        push 0x1
        push 0x1
        lea eax, dword ptr [esp + 0x4c]
        push edi
        lea ecx, dword ptr [ebx + 0x44]
        push eax
        push ecx
        push 0x5882d0
        push 0x8
        push 0x6c
        push 0xd5
        call dword ptr [fn_4f2740]
        mov edx, dword ptr [eax + 0x40]
        add esp, 0x50
        push edx
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        push 0x0
        mov eax, dword ptr [edi + 0xc4]
        mov edx, dword ptr [eax + 0x7c]
        and dl, 0x7f
        mov dword ptr [eax + 0x7c], edx
        mov eax, dword ptr [edi + 0xc4]
        mov ecx, dword ptr [eax + 0x7c]
        or ecx, 0x8
        mov dword ptr [eax + 0x7c], ecx
        mov eax, dword ptr [esi + 0xc]
        mov ecx, dword ptr [edi + 0xc8]
        add eax, 0x44
        push eax
        push 0x13
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebx + 0x40]
        mov dword ptr [ebx + 0x90], edi
        and edx, 0xfffffffc
        push 0x2
        or edx, 0x4
        push edi
        mov dword ptr [ebx + 0x40], edx
        mov dword ptr [esi + 0x14], edi
        mov eax, dword ptr [esi + 0x30]
        push 0x93d
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x30]
        push 0x0
        push 0x0
        push 0x93f
        push ecx
        call dword ptr [input_dispatch]
        push eax
        call dword ptr [send_11a_49ad60]
        mov ebx, dword ptr [esp + 0x68]
        mov edi, dword ptr [esp + 0x60]
        add esp, 0x38
        mov dword ptr [esi + 0x34], eax
        jmp L_50369f
    L_503615:
        push 0x0
        push 0x0
        push 0x2
        push edi
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_50369f
    L_503626:
        cmp ebx, 0xc14
        jnz L_50369f
        mov ecx, dword ptr [esp + 0x38]
        mov eax, dword ptr [ecx + 0xc]
        cmp eax, 0x3
        ja L_50368a
        cmp eax, 0
        je L_503641
        cmp eax, 1
        je L_50364d
        cmp eax, 2
        je L_503660
        cmp eax, 3
        je L_50366f
        int 3  // Sprungtabelle 0x5036c8 (4 Einträge), eax vorher geprüft
    L_503641:
        push ecx
        push ebp
        call dword ptr [stss_set_terran_mode_51a9b0]
        add esp, 0x8
        jmp L_50368a
    L_50364d:
        mov eax, dword ptr [ebp + 0x90]
        lea edx, dword ptr [ebp + 0x44]
        push 0x0
        push edx
        push 0x266
        jmp L_50367b
    L_503660:
        mov edx, dword ptr [esi + 0x30]
        push 0x0
        push 0x0
        push 0x93e
        push edx
        jmp L_503682
    L_50366f:
        mov eax, dword ptr [esi + 0x34]
        push 0x0
        push 0x1
        push 0x23b
    L_50367b:
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
    L_503682:
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_50368a:
        mov edx, dword ptr [esp + 0x38]
        mov eax, dword ptr [edx + 0x18]
        push eax
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_50369f:
        mov eax, dword ptr [esp + 0x2c]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x44]
        mov ecx, esp
        push eax
        push edi
        mov dword ptr [ecx], ebx
        mov dword ptr [ecx + 0x4], ebp
        mov dword ptr [ecx + 0x8], edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    }
}
RE_HOOK(0x503430, c1m6_ss4_message_503430, "83 ec 14 53 8b 5c 24 24");
