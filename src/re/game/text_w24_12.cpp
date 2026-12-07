// Nachbauten aus Welle 24, Paket 12 (0x52a770 bis 0x530d80): Rückrufe, die nur als Direktwert vorkommen
// (meist Nachrichtenfunktionen von Tabelleneinträgen), alle als naked asm 1:1 aus dem Listing. Beleg ghidra/dump.py
// <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include "switch_tables.h"

namespace {
auto* const locale_get_string = re::orig<const char* __cdecl(int)>(0x401730);
auto* const locale_get_string_offset = re::orig<const char* __cdecl(int base, int offset)>(0x401740);
auto* const locale_current = re::orig<void* __cdecl()>(0x4017d0);
auto* const locale_find_by_ext = re::orig<int __cdecl(const char*)>(0x401960);
auto* const field488_set_from_flag_401ad0 = re::orig<int __cdecl(int a)>(0x401ad0);
auto* const sub_402450 = re::orig<void* __cdecl()>(0x402450);
auto* const renderer_table = re::orig<uint8_t* __cdecl()>(0x402460);
auto* const unk_5b18a8_set = re::orig<void __cdecl(int)>(0x402470);
auto* const obj_5b18f4_field58_exchange = re::orig<int __cdecl(int v)>(0x402d50);
auto* const global_5b1910_get = re::orig<int __cdecl()>(0x402da0);
auto* const sub_402f70 = re::orig<void __cdecl(void* options)>(0x402f70);
auto* const options_get = re::orig<uint8_t* __cdecl()>(0x402fd0);
auto* const sub_402fe0 = re::orig<void __cdecl(void*)>(0x402fe0);
auto* const table_560990_entry = re::orig<void* __cdecl(int)>(0x403600);
auto* const names_lists_create_403610 =
    re::orig<void* __cdecl(int p1, int p2, void* p3, uint8_t* p4, int p5, int count)>(0x403610);
auto* const names_lists_free_403730 = re::orig<int __cdecl(void* s)>(0x403730);
auto* const input_dispatch_1014_4041a0 = re::orig<int __cdecl(int a, int b, int c, int d, int e)>(0x4041a0);
auto* const input_dispatch_1014_zero_4041f0 = re::orig<int __cdecl()>(0x4041f0);
auto* const input_dispatch_1014_p4_404210 = re::orig<int __cdecl(int, int, int, int, int)>(0x404210);
auto* const message_deliver_814_404300 = re::orig<int __cdecl(int flag)>(0x404300);
auto* const input_dispatch_833_all_4054b0 = re::orig<int __cdecl(void*, void*, void*)>(0x4054b0);
auto* const list_find_obj_by_10_405530 = re::orig<void* __cdecl(void*, int)>(0x405530);
auto* const input_dispatch_82f_all_4055b0 = re::orig<int __cdecl(void*, int)>(0x4055b0);
auto* const rect_update_all_405600 = re::orig<int __cdecl(void*, float, float)>(0x405600);
auto* const list_set_obj_48_405670 = re::orig<int __cdecl(void*, int)>(0x405670);
auto* const obj_set_flag4_list_4056a0 = re::orig<int __cdecl(void*, int)>(0x4056a0);
auto* const obj_set_flag4_4056e0 = re::orig<uint32_t __cdecl(void*, int)>(0x4056e0);
auto* const node_reparent_list_405710 = re::orig<int __cdecl(void*, int)>(0x405710);
auto* const send_15_479fc0 = re::orig<int __cdecl(int)>(0x479fc0);
auto* const input_dispatch_14_479fe0 = re::orig<int __cdecl(uint32_t)>(0x479fe0);
auto* const input_dispatch_17_47a170 = re::orig<int __cdecl(int a)>(0x47a170);
auto* const call_47a170_47a510 = re::orig<int __cdecl(int a)>(0x47a510);
auto* const swap_5b1cd0_47a520 = re::orig<int __cdecl(int)>(0x47a520);
auto* const swap_5b1cd4_47a540 = re::orig<int __cdecl(int)>(0x47a540);
auto* const swap_5b1eb0_resort_47a560 = re::orig<int __cdecl(int v)>(0x47a560);
auto* const node_acquire_491fa0 =
    re::orig<void* __cdecl(int list, int a2, int* counter, int a4, uint32_t flags)>(0x491fa0);
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const callback_entry_new_4920a0 = re::orig<void* __cdecl(int a, int b)>(0x4920a0);
auto* const list_release_all_492130 = re::orig<void __cdecl(void* p)>(0x492130);
auto* const unit_type_index_by_name_49b890 = re::orig<int __cdecl(const char*)>(0x49b890);
auto* const icon_tables_load_4ae7e0 = re::orig<void* __cdecl()>(0x4ae7e0);
auto* const table_entry_4aec60 = re::orig<void* __cdecl(void* p, int i)>(0x4aec60);
auto* const heap_free_4aee60 = re::orig<int __cdecl(int)>(0x4aee60);
auto* const obj_free_with_slots_4aee70 = re::orig<int __cdecl(int)>(0x4aee70);
auto* const platoon_new_from_template_4af050 = re::orig<void* __cdecl(uint8_t* tmpl)>(0x4af050);
auto* const platoon_new_preset_4af160 = re::orig<void* __cdecl(int which)>(0x4af160);
auto* const fn_4af440 = re::orig<uint8_t* __cdecl(const char*)>(0x4af440);
auto* const fn_4afa00 = re::orig<int __cdecl(int, void*)>(0x4afa00);
auto* const global_5b7ef0_get = re::orig<int __cdecl()>(0x4eff90);
auto* const global_5b7e88_get = re::orig<void* __cdecl()>(0x4effd0);
auto* const global_5b7e94_get = re::orig<int __cdecl()>(0x4f0000);
auto* const global_5b7f1c_get = re::orig<int __cdecl()>(0x4f00b0);
auto* const global_5b7f28_addr = re::orig<void* __cdecl()>(0x4f00d0);
auto* const table_596478_entry_by_name_4f03e0 = re::orig<void* __cdecl(const char*)>(0x4f03e0);
auto* const global_5b7ff8_get = re::orig<int __cdecl()>(0x4f0ca0);
auto* const global_5b7e90_field_77c_4f2580 = re::orig<int __cdecl()>(0x4f2580);
auto* const global_5b7e90_set77c = re::orig<int __cdecl(int v)>(0x4f2590);
auto* const global_5b7e90_field_780_4f2630 = re::orig<int __cdecl()>(0x4f2630);
auto* const sound_table_597c80_by_mask_4f4550 = re::orig<int __cdecl(uint32_t)>(0x4f4550);
auto* const sample_free_by_mask_4f4590 = re::orig<void __cdecl(uint32_t)>(0x4f4590);
auto* const sound_play_dialogue_4f4c30 = re::orig<int __cdecl(int)>(0x4f4c30);
auto* const sample_stop_4f4c70 = re::orig<int __cdecl(int)>(0x4f4c70);
auto* const sound_3d_update_4f4df0 = re::orig<void __cdecl(const float* listener)>(0x4f4df0);
auto* const sound_stream_close_all_4f5230 = re::orig<void __cdecl()>(0x4f5230);
auto* const sound_stream_play_4f5260 = re::orig<int __cdecl(int)>(0x4f5260);
auto* const sound_set_entry_value_4f5410 = re::orig<int __cdecl(int, int)>(0x4f5410);
auto* const sound_volumes_reapply_4f5810 = re::orig<void __cdecl()>(0x4f5810);
auto* const sound_apply_volumes_4f5860 = re::orig<void __cdecl()>(0x4f5860);
auto* const send_35fff_table560990_7_51d490 = re::orig<int __cdecl(int, int, int)>(0x51d490);
auto* const set_flags4_by_scaled_value_528570 = re::orig<uint32_t __cdecl(float* pv, void* a, void* b)>(0x528570);
auto* const global_5bb1a4_get = re::orig<int __cdecl()>(0x52b8f0);
auto* const global_5bb1a4_exchange = re::orig<int __cdecl(int v)>(0x52b900);
auto* const global_5bb1a8_set = re::orig<char* __cdecl(const char* s)>(0x52b910);
auto* const global_5bb1a8_addr = re::orig<void* __cdecl()>(0x52b930);
auto* const table_58cd38_entry = re::orig<void* __cdecl(int)>(0x52b940);
auto* const table_58cd38_get4 = re::orig<int __cdecl(int)>(0x52b950);
auto* const enter_screen_52c360 = re::orig<int __cdecl(uint8_t* a, int b)>(0x52c360);
auto* const set_input_locked_52cfe0 = re::orig<int __cdecl(int)>(0x52cfe0);
auto* const video_path_52d0d0 = re::orig<char* __cdecl(int index)>(0x52d0d0);
auto* const set_defaults_2c_30_34_52d6d0 = re::orig<void* __cdecl(void* p)>(0x52d6d0);
auto* const effect_at_camera_type2_52eef0 = re::orig<int __cdecl(void*)>(0x52eef0);
auto* const effect_fade_update_52f030 = re::orig<int __cdecl(void* p1, uint8_t* p2)>(0x52f030);
auto* const effect_at_camera_type4_52f180 = re::orig<int __cdecl(void*)>(0x52f180);
auto* const effect_at_camera_type8_52f2a0 = re::orig<int __cdecl(void*)>(0x52f2a0);
auto* const effect_at_camera_offset_52f3c0 = re::orig<int __cdecl(void*, void*)>(0x52f3c0);
auto* const timed_entries_update_52f4c0 = re::orig<int __cdecl(void* /*obj*/)>(0x52f4c0);
auto* const object_init_10_list_entries_530460 = re::orig<void* __cdecl(uint8_t* p)>(0x530460);
auto* const clear_10_lists_4694_530500 = re::orig<int __cdecl(void* p)>(0x530500);
auto* const view_entry_add_4854_530540 = re::orig<void* __cdecl(void* unused, uint8_t* p)>(0x530540);
auto* const view_entry_add_by_mode_530590 = re::orig<int __cdecl(void* unused, uint8_t* p)>(0x530590);
auto* const input_dispatch_1715_if_1718_530cb0 = re::orig<int __cdecl(int)>(0x530cb0);
auto* const input_dispatch_1716_530ce0 = re::orig<int __cdecl(void* a)>(0x530ce0);
auto* const obj24_unblock_and_queue_531390 = re::orig<int __cdecl(void* p, int msg)>(0x531390);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const bt_fatal = re::orig<void __cdecl(const char*, ...)>(0x531f30);
auto* const table280_bit7_533480 = re::orig<int __cdecl(void*, uint32_t)>(0x533480);
auto* const table_284_not_280_5334a0 = re::orig<int __cdecl(void*, uint32_t)>(0x5334a0);
auto* const table_280_not_284_5334d0 = re::orig<int __cdecl(void*, uint32_t)>(0x5334d0);
auto* const shift_down_533860 = re::orig<int __cdecl(void*)>(0x533860);
auto* const fps_get = re::orig<float __cdecl()>(0x533ea0);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const frame_stats_warmup = re::orig<void __cdecl()>(0x533f50);
auto* const va_format = re::orig<const char* __cdecl(const char*, ...)>(0x533ff0);
auto* const atan_ratio_tan_tan_535640 = re::orig<float __cdecl(int, float)>(0x535640);
auto* const view_create_535680 = re::orig<void* __cdecl(
    uint8_t* a, int p2, int p3, uint8_t* p4, int p5, const int* p6, const int* p7, int p8, int p9, int p10, int* p11,
    float p12, float p13, int p14, int p15, int p16, float p17, float p18, int p19)>(0x535680);
auto* const sorted_entry_add_38_535c60 = re::orig<void* __cdecl(void*, int, int, void*)>(0x535c60);
auto* const node_delete_535cc0 = re::orig<int __cdecl(void*)>(0x535cc0);
auto* const view_node_create_535ce0 =
    re::orig<void* __cdecl(int, int, const int*, const int*, int, int*, uint8_t*, uint8_t*, int, int*)>(0x535ce0);
auto* const view_node_destroy_535f00 = re::orig<int __cdecl(void*)>(0x535f00);
auto* const field58_exchange_5365d0 = re::orig<int __cdecl(void* p, int v)>(0x5365d0);
auto* const timer_delete = re::orig<void __cdecl(void* timer)>(0x537560);
auto* const timer_add_537610 = re::orig<int __cdecl(void*, int, int, int)>(0x537610);
auto* const table_instance_new_5379f0 = re::orig<void* __cdecl(int, void*, int, int, int)>(0x5379f0);
auto* const message_deliver_children_537d10 = re::orig<int __cdecl(void* obj, int* msg, int a, int b, int c)>(0x537d10);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const receiver_unblock = re::orig<uint32_t __cdecl(void* p)>(0x538310);
auto* const receivers_block_538320 = re::orig<int __cdecl(void* p)>(0x538320);
auto* const string_draw_minus_scaled_width_5386e0 =
    re::orig<int __cdecl(void*, int, int, float, float, uint32_t, uint32_t)>(0x5386e0);
auto* const string_draw_minus_scaled_width_shadow_5387f0 =
    re::orig<int __cdecl(void*, int*, const char*, float, float, float, uint32_t)>(0x5387f0);
auto* const list_869d20_add_entry_539020 =
    re::orig<void* __cdecl(int, int, const int*, const int*, const int*, const int*, int)>(0x539020);
auto* const quad_draw_scaled_5394c0 = re::orig<int __cdecl(uint8_t* n, uint8_t* view)>(0x5394c0);
auto* const list_58_delete_all_and_self_539c60 = re::orig<int __cdecl(void* p)>(0x539c60);
auto* const object_with_children_free_539ca0 = re::orig<void __cdecl(void*)>(0x539ca0);
auto* const list_4_find_by_name_539ed0 = re::orig<void* __cdecl(void*, const char*)>(0x539ed0);
auto* const list_58_find_next_by_key_539f20 = re::orig<int __cdecl(int, int, int)>(0x539f20);
auto* const call_53a030_zero_53a010 = re::orig<void* __cdecl(int, int)>(0x53a010);
auto* const named_node_load_ini_53a460 =
    re::orig<void* __cdecl(const char* dir, const char* name, int with_text)>(0x53a460);
auto* const quad_submit_53a900 = re::orig<int __cdecl(int, void*, int, int, int, int)>(0x53a900);
auto* const list58_call_53a780_53b030 = re::orig<int __cdecl(void*, uint8_t*, float, float, uint32_t)>(0x53b030);
auto* const list_next = re::orig<void* __cdecl(void* list, void* node)>(0x53bf90);
auto* const list_first = re::orig<void* __cdecl(void* list)>(0x53c140);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const object_create_53ea20 = re::orig<uint8_t* __cdecl(int a, int b, int c, int d)>(0x53ea20);
auto* const dynamic_object_create_5400b0 = re::orig<int __cdecl(int, int, int, int, int, int)>(0x5400b0);
auto* const spw_find_trace_by_name_5401a0 = re::orig<int __cdecl(void*, const char*)>(0x5401a0);
auto* const spw_entries_set_fields_540510 =
    re::orig<int __cdecl(uint8_t* p, uint32_t a, uint32_t b, int d, int f)>(0x540510);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const fill_bytes_backward_5455a0 = re::orig<void* __cdecl(void*, int, int)>(0x5455a0);
auto* const file_load_dispatch_wrapper_545d20 =
    re::orig<int __cdecl(const char* path, void* display, int* out, int a)>(0x545d20);
auto* const crt_makepath_54d460 =
    re::orig<void __cdecl(char*, const char*, const char*, const char*, const char*)>(0x54d460);
auto* const strncpy_crt = re::orig<char* __cdecl(char*, const char*, size_t)>(0x54d500);
auto* const strcmpi_crt = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
auto* const strncat_crt = re::orig<char* __cdecl(char*, const char*, size_t)>(0x54e8d0);
auto* const crt_splitpath_54e9f3 = re::orig<void __cdecl(const char*, char*, char*, char*, char*)>(0x54e9f3);
}  // namespace

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_w23_7.cpp, entry_31_message_52a450).
// Ruft u. a. send_35fff_table560990_7_51d490, list58_call_53a780_53b030, list_58_find_next_by_key_539f20,
// locale_get_string. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe
// verglichen).
// FUNCTION: STTA 0x52a770
__declspec(naked) int __cdecl fn_52a770() {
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
        mov edi, dword ptr [eax + 0x80]
        mov eax, dword ptr [eax]
        push eax
        push esi
        call dword ptr [list58_call_53a780_53b030]
        mov ecx, dword ptr [ebx + 0xc]
        push 0x1
        push 0x0
        mov edx, dword ptr [ecx]
        push edx
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x2c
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
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x406
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x9
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x28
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
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x407
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_5386e0]
        fild dword ptr [edi + 0x50]
        add esp, 0x1c
        fmul dword ptr ds:[0x55c308]
        push 0x3fc00000
        push ecx
        fsubr dword ptr ds:[0x55c708]
        fstp dword ptr [esp]
        fild dword ptr [edi + 0x4c]
        push ecx
        fmul dword ptr ds:[0x55c308]
        fsubr dword ptr ds:[0x55c70c]
        fstp dword ptr [esp]
        push edi
        push esi
        call dword ptr [list58_call_53a780_53b030]
        mov eax, dword ptr [ebx + 0x10]
        push -0x1
        mov ecx, dword ptr [eax + 0x80]
        push ecx
        push esi
        call dword ptr [input_dispatch_833_all_4054b0]
        push 0x1
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov edx, dword ptr [ebx + 0xc]
        mov dword ptr [esp + 0x48], eax
        push 0x1
        push 0x0
        mov eax, dword ptr [edx + 0x84]
        push eax
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, dword ptr [ebp + 0x18]
        add esp, 0x38
        neg ecx
        sbb ecx, ecx
        and ecx, 0xff808081
        dec ecx
        push ecx
        mov ecx, dword ptr [esp + 0x20]
        push 0x3f800000
        push ecx
        fild dword ptr [ecx + 0x10]
        fstp dword ptr [esp]
        fild dword ptr [ecx + 0xc]
        push ecx
        fstp dword ptr [esp]
        push eax
        push esi
        call dword ptr [quad_submit_53a900]
        push 0x2
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x24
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
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x1d8
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_5386e0]
        push 0x3
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov edx, dword ptr [ebx + 0xc]
        mov dword ptr [esp + 0x44], eax
        push 0x2
        push 0x0
        mov eax, dword ptr [edx + 0x84]
        push eax
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, dword ptr [ebp + 0x18]
        add esp, 0x34
        dec ecx
        neg ecx
        sbb ecx, ecx
        and ecx, 0xff808081
        dec ecx
        push ecx
        mov ecx, dword ptr [esp + 0x20]
        push 0x3f800000
        push ecx
        fild dword ptr [ecx + 0x10]
        fstp dword ptr [esp]
        fild dword ptr [ecx + 0xc]
        push ecx
        fstp dword ptr [esp]
        push eax
        push esi
        call dword ptr [quad_submit_53a900]
        push 0x4
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x24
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
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x1d9
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_5386e0]
        push 0x5
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov edx, dword ptr [ebx + 0xc]
        mov dword ptr [esp + 0x44], eax
        push 0x3
        push 0x0
        mov eax, dword ptr [edx + 0x84]
        push eax
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, dword ptr [ebp + 0x18]
        add esp, 0x34
        sub ecx, 0x2
        neg ecx
        sbb ecx, ecx
        and ecx, 0xff808081
        dec ecx
        push ecx
        push 0x3f800000
        mov ecx, dword ptr [esp + 0x24]
        push ecx
        fild dword ptr [ecx + 0x10]
        fstp dword ptr [esp]
        fild dword ptr [ecx + 0xc]
        push ecx
        fstp dword ptr [esp]
        push eax
        push esi
        call dword ptr [quad_submit_53a900]
        push 0x6
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x24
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
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x1da
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_5386e0]
        push 0x7
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov edx, dword ptr [ebx + 0xc]
        mov dword ptr [esp + 0x44], eax
        push 0x4
        push 0x0
        mov eax, dword ptr [edx + 0x84]
        push eax
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, dword ptr [ebp + 0x18]
        add esp, 0x34
        sub ecx, 0x3
        neg ecx
        sbb ecx, ecx
        and ecx, 0xff808081
        dec ecx
        push ecx
        mov ecx, dword ptr [esp + 0x20]
        push 0x3f800000
        push ecx
        fild dword ptr [ecx + 0x10]
        fstp dword ptr [esp]
        fild dword ptr [ecx + 0xc]
        push ecx
        fstp dword ptr [esp]
        push eax
        push esi
        call dword ptr [quad_submit_53a900]
        push 0x8
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        add esp, 0x24
        mov ecx, eax
        fild dword ptr [ecx + 0x10]
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        push 0x3f800000
        push ecx
        fstp dword ptr [esp]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        sar eax, 0x1
        add eax, edx
        push ecx
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x1db
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_5386e0]
        add esp, 0x1c
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
}
RE_HOOK(0x52a770, fn_52a770, "8b 44 24 0c 8b 54 24 08");

// Nachrichtenfunktion des Tabelleneintrags 0x22 (eingetragen in text_52.cpp, register_entries_all_52ab50), nur als
// Direktwert erreichbar. Ruft u. a. sound_stream_close_all_4f5230, sound_table_597c80_by_mask_4f4550, sub_402450,
// table_560990_entry; Texte "Interface/Interface.b2d", "BugIcon"; 5 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus
// dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x52abf0
__declspec(naked) int __cdecl entry_22_message_52abf0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x6c
        mov ecx, dword ptr [esp + 0x78]
        mov edx, dword ptr [esp + 0x7c]
        cmp ecx, 0x81f
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x78]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x90]
        mov eax, dword ptr [ebp + 0x2c]
        mov ebx, dword ptr [eax + 0x8]
        ja L_52b379
        cmp ecx, 0x81f
        jz L_52b40a
        lea eax, dword ptr [ecx - 0x1]
        cmp eax, 0x7
        ja L_52b40a
        cmp eax, 0
        je L_52ac3b
        cmp eax, 1
        je L_52ae89
        cmp eax, 2
        je L_52b40a
        cmp eax, 3
        je L_52b40a
        cmp eax, 4
        je L_52af3b
        cmp eax, 5
        je L_52b40a
        cmp eax, 6
        je L_52af18
        cmp eax, 7
        je L_52af08
        int 3  // Sprungtabelle 0x52b440 (8 Einträge), eax vorher geprüft
    L_52ac3b:
        mov ecx, 0x606
        xor eax, eax
        mov edi, ebx
        rep stosd
        mov dword ptr [ebx], ebp
        call dword ptr [sound_stream_close_all_4f5230]
        push 0x8
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        add esp, 0x4
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x1c]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x24]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x28]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x14]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        push 0x0
        push 0x0
        push 0x0
        fstp dword ptr [esp + 0x24]
        call dword ptr [sub_402450]
        push eax
        push 0x0
        lea ecx, dword ptr [esp + 0x28]
        push 0x0
        lea edx, dword ptr [esp + 0x34]
        push ecx
        push edx
        push 0x41200000
        push 0x7
        call dword ptr [table_560990_entry]
        mov eax, dword ptr [eax + 0x10]
        add esp, 0x4
        push eax
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [ebx + 0x4], eax
        mov ecx, dword ptr [ebp + 0x2c]
        push ecx
        push 0x0
        push 0x52b4e0
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        mov edx, dword ptr [ebx + 0x4]
        push 0x28
        push 0x58bb28
        push 0x58b948
        push edx
        push ebp
        push 0x58caf4
        mov dword ptr [ebx + 0x8], eax
        call dword ptr [names_lists_create_403610]
        add esp, 0x50
        mov dword ptr [ebx + 0x10], eax
        mov eax, dword ptr ds:[0x58b9c0]
        push 0x1
        push eax
        push 0x58caf4
        call dword ptr [named_node_load_ini_53a460]
        mov ecx, dword ptr [ebx + 0x10]
        mov dword ptr [esp + 0x8c], eax
        add eax, 0x58
        mov edx, dword ptr [ecx + 0xc]
        push eax
        mov esi, dword ptr [edx + 0x28]
        call dword ptr [list_first]
        mov edi, eax
        lea eax, dword ptr [esi + 0x58]
        push eax
        mov dword ptr [esp + 0x24], eax
        call dword ptr [list_first]
        add esp, 0x14
        mov esi, eax
        test edi, edi
        jz L_52adc2
    L_52ad74:
        lea eax, dword ptr [edi + 0x34]
        push eax
        call dword ptr [unit_type_index_by_name_49b890]
        add esp, 0x4
        cmp eax, -0x1
        jnz L_52ad98
        lea eax, dword ptr [edi + 0x34]
        push eax
        push 0x58cac8
        call dword ptr [bt_fatal]
        add esp, 0x8
        jmp L_52ad9b
    L_52ad98:
        mov dword ptr [esi + 0x8], eax
    L_52ad9b:
        mov eax, dword ptr [esp + 0x80]
        push edi
        add eax, 0x58
        push eax
        call dword ptr [list_next]
        mov ecx, dword ptr [esp + 0x18]
        push esi
        push ecx
        mov edi, eax
        call dword ptr [list_next]
        add esp, 0x10
        mov esi, eax
        test edi, edi
        jnz L_52ad74
    L_52adc2:
        mov edx, dword ptr [esp + 0x80]
        push edx
        call dword ptr [list_58_delete_all_and_self_539c60]
        call dword ptr [icon_tables_load_4ae7e0]
        push 0x1
        push 0x0
        push 0x1
        push ebp
        mov dword ptr [ebx + 0x1c], eax
        call dword ptr [timer_add_537610]
        push ebp
        mov dword ptr [ebx + 0xc], eax
        call dword ptr [send_15_479fc0]
        push 0x1
        call dword ptr [swap_5b1cd4_47a540]
        mov eax, dword ptr [esp + 0xa8]
        add esp, 0x1c
        cmp eax, 0x4
        mov dword ptr [ebx + 0x14], 0x0
        ja L_52ae67
        cmp eax, 0
        je L_52ae10
        cmp eax, 1
        je L_52ae1a
        cmp eax, 2
        je L_52ae67
        cmp eax, 3
        je L_52ae4b
        cmp eax, 4
        je L_52ae55
        int 3  // Sprungtabelle 0x52b460 (5 Einträge), eax vorher geprüft
    L_52ae10:
        xor eax, eax
        push eax
        push ebx
        push eax
        push ebp
        push 0x23
        jmp L_52ae5f
    L_52ae1a:
        call dword ptr [global_5bb1a8_addr]
        push eax
        call dword ptr [fn_4af440]
        mov esi, dword ptr [esp + 0x94]
        mov dword ptr [ebx + 0x18], eax
        push esi
        push ebx
        push 0x0
        push ebp
        push 0x28
        call dword ptr [table_instance_new_5379f0]
        push esi
        push 0x2
        push 0x13
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x28
        jmp L_52ae67
    L_52ae4b:
        xor eax, eax
        push eax
        push ebx
        push eax
        push ebp
        push 0x31
        jmp L_52ae5f
    L_52ae55:
        xor eax, eax
        xor ecx, ecx
        push ecx
        push eax
        push ecx
        push ebp
        push 0x32
    L_52ae5f:
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
    L_52ae67:
        push 0x0
        call dword ptr [input_dispatch_14_479fe0]
        call dword ptr [frame_stats_warmup]
        push 0x1
        call dword ptr [field488_set_from_flag_401ad0]
        mov edi, dword ptr [esp + 0x98]
        add esp, 0x8
        jmp L_52b40a
    L_52ae89:
        xor esi, esi
        push esi
        call dword ptr [field488_set_from_flag_401ad0]
        push esi
        call dword ptr [send_15_479fc0]
        mov eax, dword ptr [ebx + 0xc]
        add esp, 0x8
        cmp eax, esi
        jz L_52aead
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [ebx + 0xc], esi
    L_52aead:
        mov eax, dword ptr [ebx + 0x1c]
        cmp eax, esi
        jz L_52aec0
        push eax
        call dword ptr [heap_free_4aee60]
        add esp, 0x4
        mov dword ptr [ebx + 0x1c], esi
    L_52aec0:
        mov eax, dword ptr [ebx + 0x10]
        cmp eax, esi
        jz L_52aed3
        push eax
        call dword ptr [names_lists_free_403730]
        add esp, 0x4
        mov dword ptr [ebx + 0x10], esi
    L_52aed3:
        mov eax, dword ptr [ebx + 0x8]
        cmp eax, esi
        jz L_52aee6
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [ebx + 0x8], esi
    L_52aee6:
        mov eax, dword ptr [ebx + 0x4]
        cmp eax, esi
        jz L_52aef9
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [ebx + 0x4], esi
    L_52aef9:
        push 0x8
        call dword ptr [sample_free_by_mask_4f4590]
        add esp, 0x4
        jmp L_52b40a
    L_52af08:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [ebx + 0x14]
        fstp dword ptr [ebx + 0x14]
        jmp L_52b40a
    L_52af18:
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x90]
        push ecx
        push ebp
        mov dword ptr [eax + 0x4], edx
        mov dword ptr [eax + 0x8], edi
        call dword ptr [message_deliver_children_537d10]
        add esp, 0x14
        jmp L_52b40a
    L_52af3b:
        mov eax, dword ptr [edx + 0xc]
        add eax, -0x23
        cmp eax, 0x13
        ja L_52b40a
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_52b498]
        cmp edx, 0
        je L_52af59
        cmp edx, 1
        je L_52b0cb
        cmp edx, 2
        je L_52b26a
        cmp edx, 3
        je L_52b15b
        cmp edx, 4
        je L_52b2be
        cmp edx, 5
        je L_52b04a
        cmp edx, 6
        je L_52b331
        cmp edx, 7
        je L_52b342
        cmp edx, 8
        je L_52b40a
        int 3  // Sprungtabelle 0x52b474 (9 Einträge), edx vorher geprüft
    L_52af59:
        cmp edi, 0x5
        ja L_52b40a
        cmp edi, 0
        je L_52af7e
        cmp edi, 1
        je L_52aff7
        cmp edi, 2
        je L_52b00c
        cmp edi, 3
        je L_52b021
        cmp edi, 4
        je L_52b036
        cmp edi, 5
        je L_52af69
        int 3  // Sprungtabelle 0x52b4ac (6 Einträge), edi vorher geprüft
    L_52af69:
        xor eax, eax
        push eax
        push ebx
        push eax
        push ebp
        push 0x31
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_52b40a
    L_52af7e:
        call dword ptr [global_5bb1a8_addr]
        push eax
        call dword ptr [fn_4af440]
        push 0x0
        mov dword ptr [ebx + 0x18], eax
        call dword ptr [table_58cd38_get4]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_52afe2
        push 0x0
        call dword ptr [table_58cd38_entry]
        mov eax, dword ptr [eax + 0x14]
        mov edx, dword ptr [ebx + 0x18]
        or ecx, 0xffffffff
        add esp, 0x4
        lea eax, dword ptr [eax + eax*4]
        add edx, 0xd8
        lea eax, dword ptr [eax + eax*4]
        mov edi, dword ptr [eax*8 + 0x59647c]
        xor eax, eax
        repne scasb
        not ecx
        sub edi, ecx
        mov eax, ecx
        mov esi, edi
        mov edi, edx
        shr ecx, 0x2
        rep movsd
        mov ecx, eax
        and ecx, 0x3
        rep movsb
        mov edi, dword ptr [esp + 0x90]
    L_52afe2:
        xor eax, eax
        push eax
        push ebx
        push eax
        push ebp
        push 0x27
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_52b40a
    L_52aff7:
        xor eax, eax
        push eax
        push ebx
        push eax
        push ebp
        push 0x24
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_52b40a
    L_52b00c:
        xor eax, eax
        push eax
        push ebx
        push eax
        push ebp
        push 0x25
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_52b40a
    L_52b021:
        xor eax, eax
        push eax
        push ebx
        push eax
        push ebp
        push 0x36
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_52b40a
    L_52b036:
        push 0x0
        push 0x0
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_52b40a
    L_52b04a:
        xor esi, esi
        cmp edi, 0x92
        jz L_52b0b7
        jbe L_52b40a
        cmp edi, 0x96
        ja L_52b40a
        mov ecx, dword ptr [esp + 0x90]
        push 0x1
        mov edi, dword ptr [ecx*4 + 0x58bf4c]
        call dword ptr [global_5bb1a4_exchange]
        push 0x58cab0
        call dword ptr [global_5bb1a8_set]
        push edi
        call dword ptr [platoon_new_preset_4af160]
        mov dword ptr [ebx + 0x18], eax
        call dword ptr [global_5bb1a8_addr]
        mov edx, dword ptr [ebx + 0x18]
        push eax
        push edx
        call dword ptr [fn_4afa00]
        push esi
        push ebx
        push esi
        push ebp
        push 0x27
        call dword ptr [table_instance_new_5379f0]
        mov edi, dword ptr [esp + 0xb8]
        add esp, 0x28
        jmp L_52b40a
    L_52b0b7:
        push esi
        push ebx
        push 0x0
        push ebp
        push 0x23
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_52b40a
    L_52b0cb:
        xor eax, eax
        cmp edi, 0x1
        jnz L_52b344
        lea eax, dword ptr [ebx + 0x20]
        push eax
        call dword ptr [platoon_new_from_template_4af050]
        push 0x0
        mov dword ptr [ebx + 0x18], eax
        call dword ptr [table_58cd38_get4]
        add esp, 0x8
        cmp eax, edi
        jnz L_52b137
        push 0x0
        call dword ptr [table_58cd38_entry]
        mov eax, dword ptr [eax + 0x14]
        mov edx, dword ptr [ebx + 0x18]
        add esp, 0x4
        add edx, 0xd8
        lea eax, dword ptr [eax + eax*4]
        lea ecx, dword ptr [eax + eax*4]
        xor eax, eax
        mov edi, dword ptr [ecx*8 + 0x59647c]
        or ecx, 0xffffffff
        repne scasb
        not ecx
        sub edi, ecx
        mov eax, ecx
        mov esi, edi
        mov edi, edx
        shr ecx, 0x2
        rep movsd
        mov ecx, eax
        and ecx, 0x3
        rep movsb
        mov edi, dword ptr [esp + 0x90]
    L_52b137:
        call dword ptr [global_5bb1a8_addr]
        mov ecx, dword ptr [ebx + 0x18]
        push eax
        push ecx
        call dword ptr [fn_4afa00]
        xor eax, eax
        push eax
        push ebx
        push eax
        push ebp
        push 0x27
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x1c
        jmp L_52b40a
    L_52b15b:
        mov eax, edi
        sub eax, 0x1a
        jz L_52b23a
        dec eax
        jz L_52b1bf
        dec eax
        jnz L_52b40a
        mov eax, dword ptr [ebx + 0x18]
        xor esi, esi
        cmp eax, esi
        jz L_52b185
        push eax
        call dword ptr [obj_free_with_slots_4aee70]
        add esp, 0x4
        mov dword ptr [ebx + 0x18], esi
    L_52b185:
        call dword ptr [global_5bb1a4_get]
        push esi
        push ebx
        cmp eax, 0x1
        push esi
        push ebp
        jnz L_52b1a9
        push 0x31
        call dword ptr [table_instance_new_5379f0]
        mov edi, dword ptr [esp + 0xa4]
        add esp, 0x14
        jmp L_52b40a
    L_52b1a9:
        push 0x23
        call dword ptr [table_instance_new_5379f0]
        mov edi, dword ptr [esp + 0xa4]
        add esp, 0x14
        jmp L_52b40a
    L_52b1bf:
        mov edx, dword ptr [ebx + 0x18]
        push 0x58caa8
        add edx, 0xd8
        push edx
        call dword ptr [table_596478_entry_by_name_4f03e0]
        mov eax, dword ptr [eax + 0x4]
        add esp, 0x4
        push eax
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_52b205
        lea ecx, dword ptr [esp + 0x2c]
        push 0x9
        push ecx
        push 0x5
        push ebp
        mov dword ptr [esp + 0x48], 0x28
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_52b40a
    L_52b205:
        xor eax, eax
        push eax
        push ebx
        push eax
        push ebp
        push 0x28
        call dword ptr [table_instance_new_5379f0]
        push 0x0
        push 0x1
        push 0x13
        push eax
        call dword ptr [input_dispatch]
        push 0x3ecccccd
        push 0x3f800000
        push 0x0
        push 0x0
        push ebp
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x38
        jmp L_52b40a
    L_52b23a:
        mov eax, dword ptr [ebx + 0x18]
        mov esi, 0x1
        test eax, eax
        jz L_52b256
        push eax
        call dword ptr [obj_free_with_slots_4aee70]
        add esp, 0x4
        mov dword ptr [ebx + 0x18], 0x0
    L_52b256:
        push esi
        push ebx
        push 0x0
        push ebp
        push 0x25
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_52b40a
    L_52b26a:
        lea eax, dword ptr [edi - 0xa4]
        cmp eax, 0x3
        ja L_52b40a
        cmp eax, 0
        je L_52b280
        cmp eax, 1
        je L_52b29f
        cmp eax, 2
        je L_52b280
        cmp eax, 3
        je L_52b280
        int 3  // Sprungtabelle 0x52b4c4 (4 Einträge), eax vorher geprüft
    L_52b280:
        lea edx, dword ptr [esp + 0x2c]
        push 0x0
        push edx
        push 0x5
        push ebp
        mov dword ptr [esp + 0x48], 0x23
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_52b40a
    L_52b29f:
        lea eax, dword ptr [esp + 0x2c]
        push 0x1c
        push eax
        push 0x5
        push ebp
        mov dword ptr [esp + 0x48], 0x27
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_52b40a
    L_52b2be:
        mov eax, edi
        sub eax, 0x9
        jz L_52b30e
        dec eax
        jz L_52b2d1
        sub eax, 0x7
        jnz L_52b40a
    L_52b2d1:
        mov eax, dword ptr [ebx + 0x18]
        xor esi, esi
        cmp eax, esi
        jz L_52b2e6
        push eax
        call dword ptr [obj_free_with_slots_4aee70]
        add esp, 0x4
        mov dword ptr [ebx + 0x18], esi
    L_52b2e6:
        call dword ptr [global_5bb1a8_addr]
        push eax
        call dword ptr [fn_4af440]
        push esi
        push ebx
        push esi
        push ebp
        push 0x27
        mov dword ptr [ebx + 0x18], eax
        call dword ptr [table_instance_new_5379f0]
        mov edi, dword ptr [esp + 0xa8]
        add esp, 0x18
        jmp L_52b40a
    L_52b30e:
        call dword ptr [global_5bb1a8_addr]
        mov ecx, dword ptr [ebx + 0x18]
        push eax
        push ecx
        call dword ptr [fn_4afa00]
        push 0x0
        push 0x1
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x18
        jmp L_52b40a
    L_52b331:
        mov eax, edi
        sub eax, 0x0
        jz L_52b372
        dec eax
        jz L_52b358
        dec eax
        jnz L_52b40a
    L_52b342:
        xor eax, eax
    L_52b344:
        push eax
        push ebx
        push 0x0
        push ebp
        push 0x23
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_52b40a
    L_52b358:
        mov eax, 0x2
    L_52b35d:
        xor ecx, ecx
        push ecx
        push eax
        push ecx
        push ebp
        push 0x32
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_52b40a
    L_52b372:
        mov eax, 0x1
        jmp L_52b35d
    L_52b379:
        cmp ecx, 0x823
        ja L_52b390
        jz L_52b40a
        mov eax, ecx
        sub eax, 0x821
        jmp L_52b40a
    L_52b390:
        cmp ecx, 0x82e
        jz L_52b3f3
        cmp ecx, 0xe13
        jnz L_52b40a
        mov eax, dword ptr [ebx + 0x1c]
        xor esi, esi
        cmp eax, esi
        jz L_52b3b5
        push eax
        call dword ptr [heap_free_4aee60]
        add esp, 0x4
        mov dword ptr [ebx + 0x1c], esi
    L_52b3b5:
        mov eax, dword ptr [ebx + 0x10]
        cmp eax, esi
        jz L_52b3c8
        push eax
        call dword ptr [names_lists_free_403730]
        add esp, 0x4
        mov dword ptr [ebx + 0x10], esi
    L_52b3c8:
        mov edx, dword ptr [ebx + 0x4]
        push 0x28
        push 0x58bb28
        push 0x58b948
        push edx
        push ebp
        push 0x58caf4
        call dword ptr [names_lists_create_403610]
        add esp, 0x18
        mov dword ptr [ebx + 0x10], eax
        call dword ptr [icon_tables_load_4ae7e0]
        mov dword ptr [ebx + 0x1c], eax
        jmp L_52b40a
    L_52b3f3:
        mov eax, dword ptr [edx + 0x10]
        push eax
        push 0xd8
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
    L_52b40a:
        mov edx, dword ptr [esp + 0x88]
        mov eax, dword ptr [esp + 0x8c]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], edi
        mov ecx, dword ptr [esp + 0x90]
        push ecx
        push ebp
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
RE_HOOK(0x52abf0, entry_22_message_52abf0, "83 ec 6c 8b 4c 24 78");

// Nachrichtenfunktion des Tabelleneintrags 0x34 (eingetragen in text_52.cpp, register_entry_34_52b990), nur als
// Direktwert erreichbar. Ruft u. a. swap_5b1eb0_resort_47a560, input_dispatch_14_479fe0, input_dispatch_1014_p4_404210,
// send_15_479fc0; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl
// für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x52b9f0
__declspec(naked) int __cdecl entry_34_message_52b9f0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x18
        push ebx
        mov ebx, dword ptr [esp + 0x20]
        push ebp
        mov ebp, dword ptr [esp + 0x2c]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        cmp ebp, 0x821
        push edi
        mov esi, dword ptr [eax + 0x8]
        ja L_52bd40
        jz L_52bf14
        cmp ebp, 0x7
        ja L_52bd27
        jz L_52bcf4
        mov eax, ebp
        dec eax
        jz L_52bad5
        dec eax
        jnz L_52bf14
        mov ecx, dword ptr [esi + 0x18]
        push ecx
        call dword ptr [swap_5b1eb0_resort_47a560]
        mov edx, dword ptr [esi + 0x14]
        push edx
        call dword ptr [input_dispatch_14_479fe0]
        push 0x3ecccccd
        xor edi, edi
        push 0x3f800000
        push edi
        push edi
        push edi
        call dword ptr [input_dispatch_1014_p4_404210]
        mov eax, dword ptr [esi + 0x10]
        push eax
        call dword ptr [send_15_479fc0]
        add esp, 0x20
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [global_5b7ff8_get]
        mov ecx, dword ptr [eax + 0x10]
        mov edx, dword ptr [ecx]
        push edx
        call dword ptr [node_reparent_list_405710]
        add esp, 0x8
        push edi
        call dword ptr [global_5b7ff8_get]
        mov eax, dword ptr [eax + 0x10]
        mov ecx, dword ptr [eax]
        push ecx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [esi + 0x8]
        add esp, 0x8
        cmp eax, edi
        jz L_52baa8
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x8], edi
    L_52baa8:
        mov eax, dword ptr [esi + 0x4]
        cmp eax, edi
        jz L_52babb
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [esi + 0x4], edi
    L_52babb:
        mov eax, dword ptr [esi]
        cmp eax, edi
        jz L_52bf14
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [esi], edi
        jmp L_52bf14
    L_52bad5:
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x18]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x1c]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x24]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x10]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        push 0x0
        push 0x0
        push 0x0
        mov dword ptr [esi + 0x24], ebx
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        push eax
        push 0x0
        lea edx, dword ptr [esp + 0x24]
        push 0x0
        lea eax, dword ptr [esp + 0x30]
        push edx
        push eax
        push 0x41200000
        push 0x0
        call dword ptr [table_560990_entry]
        mov ecx, dword ptr [eax + 0x10]
        add esp, 0x4
        push ecx
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [esi], eax
        mov edx, dword ptr [ebx + 0x2c]
        push edx
        push 0x0
        push 0x52bf70
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        push 0x1
        push 0x0
        push 0x1
        push ebx
        mov dword ptr [esi + 0x4], eax
        call dword ptr [timer_add_537610]
        add esp, 0x48
        mov dword ptr [esi + 0x8], eax
        call dword ptr [global_5b7ff8_get]
        mov eax, dword ptr [eax + 0x10]
        push 0x1
        mov edi, dword ptr [eax]
        push edi
        mov dword ptr [esi + 0x28], edi
        call dword ptr [obj_set_flag4_list_4056a0]
        push 0x1
        push edi
        call dword ptr [input_dispatch_82f_all_4055b0]
        push ebx
        push edi
        call dword ptr [node_reparent_list_405710]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fild dword ptr [edi + 0x8]
        fmul dword ptr ds:[0x55c308]
        fsubp st(1), st
        fstp dword ptr [esi + 0x1c]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fild dword ptr [edi + 0xc]
        mov edx, dword ptr [esi + 0x1c]
        fmul dword ptr ds:[0x55c308]
        fsubp st(1), st
        fst dword ptr [esp + 0x44]
        mov ecx, dword ptr [esp + 0x44]
        fstp dword ptr [esi + 0x20]
        push ecx
        push edx
        push edi
        call dword ptr [rect_update_all_405600]
        push 0x3fe66666
        push edi
        call dword ptr [list_set_obj_48_405670]
        mov eax, dword ptr [esi + 0x28]
        push 0x4
        push eax
        call dword ptr [list_find_obj_by_10_405530]
        mov ecx, dword ptr [esi + 0x28]
        add esp, 0x34
        push eax
        push 0x3
        push ecx
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [options_get]
        add eax, 0x2c
        push eax
        call dword ptr [set_flags4_by_scaled_value_528570]
        mov edx, dword ptr [esi + 0x28]
        push 0x6
        push edx
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x14
        push eax
        mov eax, dword ptr [esi + 0x28]
        push 0x5
        push eax
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [options_get]
        add eax, 0x30
        push eax
        call dword ptr [set_flags4_by_scaled_value_528570]
        mov ecx, dword ptr [esi + 0x28]
        push 0x8
        push ecx
        call dword ptr [list_find_obj_by_10_405530]
        mov edx, dword ptr [esi + 0x28]
        add esp, 0x14
        push eax
        push 0x7
        push edx
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [options_get]
        add eax, 0x34
        push eax
        call dword ptr [set_flags4_by_scaled_value_528570]
        push ebx
        call dword ptr [send_15_479fc0]
        push 0x1
        mov dword ptr [esi + 0x10], eax
        call dword ptr [unk_5b18a8_set]
        mov eax, dword ptr [ebx + 0x14]
        push eax
        call dword ptr [receivers_block_538320]
        push ebx
        call dword ptr [receiver_unblock]
        push 0x3ecccccd
        push 0x3f333333
        push 0x0
        push 0x0
        push ebx
        call dword ptr [input_dispatch_1014_p4_404210]
        push 0x0
        call dword ptr [input_dispatch_14_479fe0]
        push 0x0
        mov dword ptr [esi + 0x14], eax
        call dword ptr [swap_5b1eb0_resort_47a560]
        add esp, 0x38
        mov dword ptr [esi + 0x18], eax
        call dword ptr [frame_stats_warmup]
        jmp L_52bf14
    L_52bcf4:
        mov ecx, dword ptr [esp + 0x3c]
        mov eax, dword ptr [ecx]
        sub eax, 0x2
        jnz L_52bf14
        push 0x1
        push ecx
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_52bf14
        push 0x0
        push esi
        call dword ptr [enter_screen_52c360]
        add esp, 0x8
        jmp L_52bf14
    L_52bd27:
        cmp ebp, 0x8
        jnz L_52bf14
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0xc]
        fstp dword ptr [esi + 0xc]
        jmp L_52bf14
    L_52bd40:
        cmp ebp, 0x82e
        ja L_52befa
        jz L_52bedd
        mov eax, ebp
        sub eax, 0x822
        jz L_52bf14
        dec eax
        jnz L_52bf14
        mov ecx, dword ptr [esp + 0x38]
        mov eax, dword ptr [ecx + 0x10]
        cmp eax, 0x8
        ja L_52bf14
        cmp eax, 0
        je L_52bd7d
        cmp eax, 1
        je L_52bd7d
        cmp eax, 2
        je L_52bd7d
        cmp eax, 3
        je L_52bd8c
        cmp eax, 4
        je L_52bdca
        cmp eax, 5
        je L_52bdf4
        cmp eax, 6
        je L_52be32
        cmp eax, 7
        je L_52be5c
        cmp eax, 8
        je L_52be86
        int 3  // Sprungtabelle 0x52bf40 (9 Einträge), eax vorher geprüft
    L_52bd7d:
        push eax
        push esi
        call dword ptr [enter_screen_52c360]
        add esp, 0x8
        jmp L_52bf14
    L_52bd8c:
        call dword ptr [options_get]
        fld dword ptr [eax + 0x2c]
        fsub dword ptr ds:[0x55c33c]
        add eax, 0x2c
        push 0x4
        fstp dword ptr [eax]
        mov edx, dword ptr [esi + 0x28]
        push edx
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        mov eax, dword ptr [esi + 0x28]
        push 0x3
        push eax
    L_52bdb4:
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [options_get]
        add eax, 0x2c
        jmp L_52bebf
    L_52bdca:
        call dword ptr [options_get]
        fld dword ptr [eax + 0x2c]
        fadd dword ptr ds:[0x55c33c]
        add eax, 0x2c
        push 0x4
        fstp dword ptr [eax]
        mov ecx, dword ptr [esi + 0x28]
        push ecx
        call dword ptr [list_find_obj_by_10_405530]
        mov edx, dword ptr [esi + 0x28]
        add esp, 0x8
        push eax
        push 0x3
        push edx
        jmp L_52bdb4
    L_52bdf4:
        call dword ptr [options_get]
        fld dword ptr [eax + 0x30]
        fsub dword ptr ds:[0x55c33c]
        add eax, 0x30
        push 0x6
        fstp dword ptr [eax]
        mov eax, dword ptr [esi + 0x28]
        push eax
        call dword ptr [list_find_obj_by_10_405530]
        mov ecx, dword ptr [esi + 0x28]
        add esp, 0x8
        push eax
        push 0x5
        push ecx
    L_52be1c:
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [options_get]
        add eax, 0x30
        jmp L_52bebf
    L_52be32:
        call dword ptr [options_get]
        fld dword ptr [eax + 0x30]
        fadd dword ptr ds:[0x55c33c]
        add eax, 0x30
        push 0x6
        fstp dword ptr [eax]
        mov edx, dword ptr [esi + 0x28]
        push edx
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        mov eax, dword ptr [esi + 0x28]
        push 0x5
        push eax
        jmp L_52be1c
    L_52be5c:
        call dword ptr [options_get]
        fld dword ptr [eax + 0x34]
        fsub dword ptr ds:[0x55c33c]
        add eax, 0x34
        push 0x8
        fstp dword ptr [eax]
        mov ecx, dword ptr [esi + 0x28]
        push ecx
        call dword ptr [list_find_obj_by_10_405530]
        mov edx, dword ptr [esi + 0x28]
        add esp, 0x8
        push eax
        push 0x7
        push edx
        jmp L_52beae
    L_52be86:
        call dword ptr [options_get]
        fld dword ptr [eax + 0x34]
        fadd dword ptr ds:[0x55c33c]
        add eax, 0x34
        push 0x8
        fstp dword ptr [eax]
        mov eax, dword ptr [esi + 0x28]
        push eax
        call dword ptr [list_find_obj_by_10_405530]
        mov ecx, dword ptr [esi + 0x28]
        add esp, 0x8
        push eax
        push 0x7
        push ecx
    L_52beae:
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [options_get]
        add eax, 0x34
    L_52bebf:
        push eax
        call dword ptr [set_flags4_by_scaled_value_528570]
        call dword ptr [options_get]
        push eax
        call dword ptr [sub_402f70]
        call dword ptr [options_get]
        push eax
        call dword ptr [sub_402fe0]
        jmp L_52bf11
    L_52bedd:
        mov edx, dword ptr [esp + 0x38]
        mov eax, dword ptr [edx + 0x10]
        push eax
        push 0x1ec
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
        jmp L_52bf14
    L_52befa:
        cmp ebp, 0x1016
        jnz L_52bf14
        push 0x0
        push 0x2
        push 0x0
        push 0x0
        push 0x0
        call dword ptr [input_dispatch_1014_4041a0]
    L_52bf11:
        add esp, 0x14
    L_52bf14:
        mov edx, dword ptr [esp + 0x38]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x48]
        mov ecx, esp
        mov dword ptr [ecx], ebp
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x3c]
        push ecx
        push ebx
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
RE_HOOK(0x52b9f0, entry_34_message_52b9f0, "83 ec 18 53 8b 5c 24 20");

// Nachrichtenfunktion des Tabelleneintrags 0x3b (eingetragen in text_52.cpp, register_entry_3b_52c3a0), nur als
// Direktwert erreichbar. Ruft u. a. timer_delete, names_lists_free_403730, node_delete_535cc0,
// view_node_destroy_535f00; Texte "Interface/Interface.b2d"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem
// Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x52c400
__declspec(naked) int __cdecl entry_3b_message_52c400(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x18
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x2c]
        push esi
        mov ebx, dword ptr [esp + 0x34]
        push edi
        mov edi, dword ptr [esp + 0x2c]
        cmp ebp, 0x1115
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        ja L_52c6a1
        cmp ebp, 0x1115
        jz L_52c683
        cmp ebp, 0x8
        ja L_52c600
        jz L_52c5f0
        mov eax, ebp
        dec eax
        jz L_52c4a6
        dec eax
        jnz L_52c718
        mov eax, dword ptr [esi + 0xc]
        test eax, eax
        jz L_52c463
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0xc], 0x0
    L_52c463:
        mov ecx, dword ptr [esi + 0x10]
        push ecx
        call dword ptr [names_lists_free_403730]
        mov eax, dword ptr [esi + 0x8]
        add esp, 0x4
        test eax, eax
        jz L_52c486
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [esi + 0x8], 0x0
    L_52c486:
        mov eax, dword ptr [esi + 0x4]
        test eax, eax
        jz L_52c718
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [esi + 0x4], 0x0
        jmp L_52c718
    L_52c4a6:
        push 0x1
        call dword ptr [message_deliver_814_404300]
        push 0x0
        call dword ptr [input_dispatch_17_47a170]
        add esp, 0x8
        mov dword ptr [esi], edi
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x18]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x1c]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x24]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x10]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        push 0x0
        push 0x0
        push 0x0
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        push eax
        push 0x0
        lea edx, dword ptr [esp + 0x24]
        push 0x0
        lea eax, dword ptr [esp + 0x30]
        push edx
        push eax
        push 0x41200000
        push 0x2
        call dword ptr [table_560990_entry]
        mov ecx, dword ptr [eax + 0x10]
        add esp, 0x4
        push ecx
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [esi + 0x4], eax
        mov edx, dword ptr [edi + 0x2c]
        push edx
        push 0x0
        push 0x52c760
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        mov dword ptr [esi + 0x8], eax
        mov eax, dword ptr [esi + 0x4]
        push 0x4
        push 0x0
        push 0x58cec0
        push eax
        push edi
        push 0x58caf4
        call dword ptr [names_lists_create_403610]
        add esp, 0x50
        mov dword ptr [esi + 0x10], eax
        push 0x1
        push 0x0
        push 0x1
        push edi
        call dword ptr [timer_add_537610]
        mov dword ptr [esi + 0xc], eax
        mov dword ptr [esi + 0x14], 0x0
        mov ecx, dword ptr [esp + 0x4c]
        mov dword ptr [esi + 0x18], ebx
        mov dword ptr [esi + 0x1c], ecx
        call dword ptr [sound_stream_close_all_4f5230]
        push 0x0
        call dword ptr [swap_5b1cd4_47a540]
        push -0x1
        push 0x5b188c
        push 0x1115
        push edi
        mov dword ptr [esi + 0x230], eax
        call dword ptr [input_dispatch]
        push 0x3ecccccd
        push 0x3f800000
        push 0x0
        push 0x0
        push edi
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x38
        jmp L_52c718
    L_52c5f0:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x14]
        fstp dword ptr [esi + 0x14]
        jmp L_52c718
    L_52c600:
        cmp ebp, 0x1016
        jz L_52c62d
        cmp ebp, 0x1114
        jnz L_52c718
        push 0x3ecccccd
        push 0x0
        push 0x0
        push 0x1
        push edi
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x14
        jmp L_52c718
    L_52c62d:
        cmp dword ptr [ebx + 0x8], 0x1
        jnz L_52c65d
        mov edx, dword ptr [esi + 0x1c]
        mov eax, dword ptr [esi + 0x18]
        mov ecx, dword ptr [edi + 0x14]
        push edx
        push eax
        push 0x1114
        push ecx
        call dword ptr [input_dispatch]
        push 0x0
        push 0x0
        push 0x2
        push edi
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x20
        jmp L_52c718
    L_52c65d:
        mov eax, dword ptr [edi + 0x14]
        test eax, eax
        jz L_52c718
        mov edx, dword ptr [esi + 0x1c]
        mov ecx, dword ptr [esi + 0x18]
        push edx
        push ecx
        push 0x1113
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_52c718
    L_52c683:
        push 0x100
        lea edx, dword ptr [esi + 0x20]
        push ebx
        push edx
        call dword ptr [strncpy_crt]
        mov eax, dword ptr [esp + 0x48]
        add esp, 0xc
        mov dword ptr [esi + 0x220], eax
        jmp L_52c718
    L_52c6a1:
        lea eax, dword ptr [ebp - 0x1116]
        cmp eax, 0x4
        ja L_52c718
        cmp eax, 0
        je L_52c6b3
        cmp eax, 1
        je L_52c6d4
        cmp eax, 2
        je L_52c6ec
        cmp eax, 3
        je L_52c704
        cmp eax, 4
        je L_52c712
        int 3  // Sprungtabelle 0x52c740 (5 Einträge), eax vorher geprüft
    L_52c6b3:
        push 0x100
        lea ecx, dword ptr [esi + 0x120]
        push ebx
        push ecx
        call dword ptr [strncpy_crt]
        mov edx, dword ptr [esp + 0x48]
        add esp, 0xc
        mov dword ptr [esi + 0x220], edx
        jmp L_52c718
    L_52c6d4:
        mov ecx, dword ptr [esp + 0x38]
        mov eax, dword ptr [esi + 0x228]
        mov dword ptr [esi + 0x228], ecx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x18
        ret
    L_52c6ec:
        mov edx, dword ptr [esp + 0x38]
        mov eax, dword ptr [esi + 0x22c]
        mov dword ptr [esi + 0x22c], edx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x18
        ret
    L_52c704:
        mov eax, dword ptr [esi + 0x22c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x18
        ret
    L_52c712:
        mov dword ptr [esi + 0x224], ebx
    L_52c718:
        mov edx, dword ptr [esp + 0x30]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x48]
        mov eax, esp
        push edx
        push edi
        mov dword ptr [eax], ebp
        mov dword ptr [eax + 0x4], ebx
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
RE_HOOK(0x52c400, entry_3b_message_52c400, "83 ec 18 53 55 8b 6c 24 2c");

// Nachrichtenfunktion des Tabelleneintrags 0x32 (eingetragen in text_52.cpp, register_entry_32_52d140), nur als
// Direktwert erreichbar. Ruft u. a. frame_stats_warmup, input_dispatch_1014_zero_4041f0, swap_5b1cd0_47a520,
// send_15_479fc0; Texte "Interface/Interface.b2d", "movieplayer". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt
// und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x52d1a0
__declspec(naked) int __cdecl entry_32_message_52d1a0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x424
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x430]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x440]
        mov eax, dword ptr [ebp + 0x2c]
        cmp edi, 0x7
        mov ebx, dword ptr [eax + 0x8]
        ja L_52d575
        jz L_52d528
        mov eax, edi
        dec eax
        jz L_52d270
        dec eax
        jnz L_52d5f5
        call dword ptr [frame_stats_warmup]
        call dword ptr [input_dispatch_1014_zero_4041f0]
        mov eax, dword ptr [ebx + 0x24]
        xor esi, esi
        cmp eax, esi
        jz L_52d209
        mov ecx, dword ptr [ebx + 0x4]
        push eax
        mov edx, dword ptr [ecx + 0x50]
        mov ecx, dword ptr [edx + 0x74]
        mov edx, dword ptr [ecx + 0x8]
        call dword ptr [edx + 0xac]
        add esp, 0x4
        mov dword ptr [ebx + 0x24], esi
    L_52d209:
        mov eax, dword ptr [ebx + 0x1c]
        push eax
        call dword ptr [swap_5b1cd0_47a520]
        mov ecx, dword ptr [ebx + 0x18]
        push ecx
        call dword ptr [send_15_479fc0]
        mov eax, dword ptr [ebx + 0xc]
        add esp, 0x8
        cmp eax, esi
        jz L_52d231
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [ebx + 0xc], esi
    L_52d231:
        mov eax, dword ptr [ebx + 0x10]
        cmp eax, esi
        jz L_52d241
        push eax
        call dword ptr [object_with_children_free_539ca0]
        add esp, 0x4
    L_52d241:
        mov eax, dword ptr [ebx + 0x8]
        cmp eax, esi
        jz L_52d254
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [ebx + 0x8], esi
    L_52d254:
        mov eax, dword ptr [ebx + 0x4]
        cmp eax, esi
        jz L_52d5f5
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [ebx + 0x4], esi
        jmp L_52d5f5
    L_52d270:
        mov dword ptr [ebx], ebp
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x28]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x24]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x2c]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x18]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        push 0x0
        push 0x0
        push 0x0
        fstp dword ptr [esp + 0x28]
        call dword ptr [sub_402450]
        push eax
        push 0x0
        lea edx, dword ptr [esp + 0x2c]
        push 0x0
        lea eax, dword ptr [esp + 0x38]
        push edx
        push eax
        push 0x41200000
        push 0x2
        call dword ptr [table_560990_entry]
        mov ecx, dword ptr [eax + 0x10]
        add esp, 0x4
        push ecx
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [ebx + 0x4], eax
        mov edx, dword ptr [ebp + 0x2c]
        push edx
        push 0x0
        push 0x52d630
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        mov dword ptr [ebx + 0x8], eax
        call dword ptr [sub_402450]
        push eax
        push 0x58caf4
        call dword ptr [call_53a030_zero_53a010]
        add esp, 0x40
        mov dword ptr [ebx + 0x10], eax
        push 0x58cf58
        push eax
        call dword ptr [list_4_find_by_name_539ed0]
        push 0x1
        push 0x0
        push 0x1
        push ebp
        mov dword ptr [ebx + 0x14], eax
        call dword ptr [timer_add_537610]
        mov dword ptr [ebx + 0xc], eax
        mov eax, dword ptr [esp + 0x45c]
        push 0x0
        mov dword ptr [ebx + 0x28], 0x0
        mov dword ptr [ebx + 0x20], eax
        call dword ptr [swap_5b1cd0_47a520]
        mov dword ptr [ebx + 0x1c], eax
        push ebp
        call dword ptr [send_15_479fc0]
        mov ecx, dword ptr [ebx + 0x20]
        mov dword ptr [ebx + 0x18], eax
        push ecx
        call dword ptr [video_path_52d0d0]
        add esp, 0x24
        test eax, eax
        jz L_52d50d
        mov edx, dword ptr [ebx + 0x4]
        mov eax, dword ptr [edx + 0x50]
        mov edx, dword ptr [ebx + 0x20]
        push edx
        mov ecx, dword ptr [eax + 0x74]
        mov esi, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x18], esi
        call dword ptr [video_path_52d0d0]
        mov edi, eax
        call dword ptr [locale_current]
        mov eax, dword ptr [eax]
        push eax
        call dword ptr [locale_find_by_ext]
        add esp, 0x8
        test eax, eax
        jz L_52d484
        lea ecx, dword ptr [esp + 0x130]
        lea edx, dword ptr [esp + 0x30]
        push ecx
        lea eax, dword ptr [esp + 0x234]
        push edx
        lea ecx, dword ptr [esp + 0x18]
        push eax
        push ecx
        push edi
        call dword ptr [crt_splitpath_54e9f3]
        mov edi, 0x561040
        or ecx, 0xffffffff
        xor eax, eax
        lea edx, dword ptr [esp + 0x44]
        repne scasb
        not ecx
        sub edi, ecx
        mov esi, edi
        mov edi, edx
        mov edx, ecx
        or ecx, 0xffffffff
        repne scasb
        mov ecx, edx
        dec edi
        shr ecx, 0x2
        rep movsd
        mov ecx, edx
        and ecx, 0x3
        rep movsb
        call dword ptr [locale_current]
        mov edi, dword ptr [eax]
        or ecx, 0xffffffff
        xor eax, eax
        lea edx, dword ptr [esp + 0x44]
        repne scasb
        not ecx
        sub edi, ecx
        mov esi, edi
        mov edi, edx
        mov edx, ecx
        or ecx, 0xffffffff
        repne scasb
        mov ecx, edx
        dec edi
        shr ecx, 0x2
        rep movsd
        mov ecx, edx
        lea eax, dword ptr [esp + 0x144]
        and ecx, 0x3
        push eax
        rep movsb
        lea ecx, dword ptr [esp + 0x48]
        lea edx, dword ptr [esp + 0x248]
        push ecx
        lea eax, dword ptr [esp + 0x2c]
        push edx
        lea ecx, dword ptr [esp + 0x350]
        push eax
        push ecx
        call dword ptr [crt_makepath_54d460]
        lea edx, dword ptr [esp + 0x358]
        push edx
        call dword ptr [va_format]
        mov esi, dword ptr [esp + 0x40]
        add esp, 0x2c
        mov edi, eax
    L_52d484:
        mov ecx, dword ptr [ebx + 0x4]
        mov eax, dword ptr [ebx + 0x14]
        push 0x8
        push edi
        mov edx, dword ptr [ecx + 0x50]
        push eax
        push edx
        call dword ptr [esi + 0xa8]
        add esp, 0x10
        mov dword ptr [ebx + 0x24], eax
        test eax, eax
        jnz L_52d4c8
        mov eax, dword ptr [ebx + 0x20]
        push 0x8
        push eax
        call dword ptr [video_path_52d0d0]
        mov edx, dword ptr [ebx + 0x4]
        mov ecx, dword ptr [ebx + 0x14]
        add esp, 0x4
        push eax
        mov eax, dword ptr [edx + 0x50]
        push ecx
        push eax
        call dword ptr [esi + 0xa8]
        add esp, 0x10
        mov dword ptr [ebx + 0x24], eax
    L_52d4c8:
        mov eax, dword ptr [ebx + 0x24]
        test eax, eax
        jz L_52d4e5
        push eax
        call dword ptr [esi + 0xb8]
        mov ecx, dword ptr [ebx + 0x24]
        push 0x0
        push ecx
        call dword ptr [esi + 0xb0]
        add esp, 0xc
    L_52d4e5:
        push 0x3ecccccd
        push 0x3f800000
        push 0x0
        push 0x0
        push ebp
        call dword ptr [input_dispatch_1014_p4_404210]
        mov edi, dword ptr [esp + 0x454]
        add esp, 0x14
        call dword ptr [frame_stats_warmup]
        jmp L_52d5f5
    L_52d50d:
        mov edx, dword ptr [ebx + 0x20]
        push 0x0
        push edx
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        call dword ptr [frame_stats_warmup]
        jmp L_52d5f5
    L_52d528:
        mov esi, dword ptr [esp + 0x448]
        mov eax, dword ptr [esi]
        sub eax, 0x2
        jnz L_52d5f5
        push 0x1
        push esi
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jnz L_52d55c
        push 0x39
        push esi
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_52d5f5
    L_52d55c:
        push 0x3ecccccd
        push 0x0
        push 0x0
        push 0x1
        push ebp
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x14
        jmp L_52d5f5
    L_52d575:
        cmp edi, 0x8
        jz L_52d597
        cmp edi, 0x1016
        jnz L_52d5f5
        mov eax, dword ptr [esp + 0x444]
        cmp dword ptr [eax + 0x8], 0x1
        jnz L_52d5f5
        mov ecx, dword ptr [ebx + 0x20]
        push 0x0
        push ecx
        jmp L_52d5ea
    L_52d597:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [ebx + 0x28]
        mov eax, dword ptr [ebx + 0x24]
        test eax, eax
        fstp dword ptr [ebx + 0x28]
        jz L_52d5e4
        test byte ptr [eax + 0xc], 0x8
        jz L_52d5c5
        mov edx, dword ptr [ebx + 0x4]
        push eax
        mov ecx, dword ptr [edx + 0x50]
        mov edx, dword ptr [ecx + 0x74]
        mov ecx, dword ptr [edx + 0x8]
        call dword ptr [ecx + 0xa4]
        add esp, 0x4
    L_52d5c5:
        mov edx, dword ptr [ebx + 0x24]
        test byte ptr [edx + 0xc], 0x2
        jnz L_52d5f5
        push 0x3ecccccd
        push 0x0
        push 0x0
        push 0x1
        push ebp
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x14
        jmp L_52d5f5
    L_52d5e4:
        mov eax, dword ptr [ebx + 0x20]
        push 0x0
        push eax
    L_52d5ea:
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_52d5f5:
        mov edx, dword ptr [esp + 0x444]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x454]
        mov ecx, esp
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x448]
        push ecx
        push ebp
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x424
        ret
    }
}
RE_HOOK(0x52d1a0, entry_32_message_52d1a0, "81 ec 24 04 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0x21 (eingetragen in text_52.cpp, register_entry_21_52d670), nur als
// Direktwert erreichbar. Ruft u. a. timer_delete, object_create_53ea20, fpu_sin, fpu_cos; Texte "Camera",
// "ra_0058a344+4". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe
// verglichen).
// FUNCTION: STTA 0x52d700
__declspec(naked) int __cdecl entry_21_message_52d700(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x8c
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0xa4]
        mov ebp, dword ptr [esp + 0xac]
        push edi
        mov edi, dword ptr [esp + 0xa0]
        cmp esi, 0x7
        mov eax, dword ptr [edi + 0x2c]
        mov ebx, dword ptr [eax + 0x8]
        ja L_52dd2b
        cmp esi, 0x7
        jz L_52daaa
        mov eax, esi
        dec eax
        jz L_52d763
        dec eax
        jnz L_52ddca
        mov eax, dword ptr [ebx + 0x20]
        test eax, eax
        jz L_52ddca
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [ebx + 0x20], 0x0
        jmp L_52ddca
    L_52d763:
        push 0x0
        push 0x1
        push 0x3f800000
        mov dword ptr [ebx], edi
        push 0x0
        mov dword ptr ds:[0x5cdd18], ebx
        call dword ptr [object_create_53ea20]
        push 0x3f490fdb
        mov dword ptr [ebx + 0x10], eax
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x3c], 0x3f800000
        call dword ptr [fpu_sin]
        fstp dword ptr [esp + 0x30]
        push 0x3f490fdb
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x3c], 0x0
        call dword ptr [fpu_cos]
        mov edx, dword ptr [ebx + 0x10]
        lea ecx, dword ptr [esp + 0x28]
        fstp dword ptr [esp + 0x40]
        push 0x0
        push ecx
        push -0x1
        push 0x0
        push 0x2bb
        push edx
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x5c], 0x3f800000
        call dword ptr [dynamic_object_create_5400b0]
        mov dword ptr [ebx + 0x14], eax
        mov ecx, dword ptr ds:[0x58a344]
        add eax, 0x148
        add esp, 0x30
        mov dword ptr [eax], ecx
        mov dx, word ptr ds:[0x58a348]
        mov word ptr [eax + 0x4], dx
        mov cl, byte ptr ds:[0x58a34a]
        mov byte ptr [eax + 0x6], cl
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x10]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x14]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x18]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x1c]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x34]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        push 0x3f32b8c2
        fstp dword ptr [esp + 0x3c]
        call dword ptr [sub_402450]
        push eax
        call dword ptr [atan_ratio_tan_tan_535640]
        fstp dword ptr [esp + 0x38]
        add esp, 0x8
        push 0x3f
        mov edx, dword ptr [esp + 0x34]
        push 0x3f32b8c2
        push edx
        push 0x3f800000
        push 0x3f800000
        push 0x0
        push 0x6
        call dword ptr [table_560990_entry]
        mov eax, dword ptr [eax + 0x4]
        add esp, 0x4
        push eax
        push 0x6
        call dword ptr [table_560990_entry]
        mov ecx, dword ptr [eax]
        add esp, 0x4
        push ecx
        push 0x0
        push 0x0
        push 0x6
        call dword ptr [table_560990_entry]
        mov edx, dword ptr [eax + 0xc]
        add esp, 0x4
        push edx
        push 0x6
        call dword ptr [table_560990_entry]
        mov eax, dword ptr [eax + 0x8]
        add esp, 0x4
        lea ecx, dword ptr [esp + 0x60]
        lea edx, dword ptr [esp + 0x3c]
        push eax
        push ecx
        push edx
        push 0x6
        call dword ptr [table_560990_entry]
        mov eax, dword ptr [eax + 0x10]
        mov ecx, dword ptr [ebx + 0x14]
        mov edx, dword ptr [ebx + 0x10]
        add esp, 0x4
        push eax
        push 0x0
        push ecx
        push edx
        call dword ptr [sub_402450]
        push eax
        call dword ptr [view_create_535680]
        push 0xffff0000
        push eax
        mov dword ptr [ebx + 0x4], eax
        call dword ptr [field58_exchange_5365d0]
        mov eax, dword ptr [ebx + 0x4]
        add esp, 0x54
        mov esi, dword ptr [eax + 0x34]
        push 0xffff0000
        and esi, 0xfffffffb
        mov dword ptr [eax + 0x34], esi
        call dword ptr [obj_5b18f4_field58_exchange]
        mov eax, dword ptr [ebx + 0x4]
        push 0x0
        push 0x190
        push 0x52de00
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        mov ecx, dword ptr [ebx + 0x4]
        push 0x0
        push 0x1e0
        push 0x540b50
        push ecx
        mov dword ptr [ebx + 0x8], eax
        call dword ptr [sorted_entry_add_38_535c60]
        add esp, 0x24
        mov dword ptr [ebx + 0xc], eax
        mov edx, dword ptr ds:[0x58cf6c]
        push edx
        push 0x58cf74
        call dword ptr [sub_402450]
        push eax
        mov eax, dword ptr ds:[0x58cf68]
        push eax
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x30], 0x0
        mov edx, dword ptr ds:[0x58cf74]
        mov eax, dword ptr [ebx + 0x10]
        lea ecx, dword ptr [esp + 0x20]
        push 0x0
        push ecx
        push 0x0
        push 0x0
        push edx
        push eax
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [dynamic_object_create_5400b0]
        add esp, 0x28
        mov dword ptr [ebx + 0x18], eax
        mov ecx, dword ptr ds:[0x58cf70]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push eax
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov edx, dword ptr [ebx + 0x18]
        add esp, 0x8
        push eax
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        push 0x0
        push 0x58cfb0
        call dword ptr [va_format]
        mov edx, dword ptr [ebx + 0x18]
        mov edi, eax
        or ecx, 0xffffffff
        xor eax, eax
        add edx, 0x148
        push 0x1
        repne scasb
        not ecx
        sub edi, ecx
        push 0x0
        mov eax, ecx
        mov esi, edi
        mov edi, edx
        push 0x1
        shr ecx, 0x2
        rep movsd
        mov ecx, eax
        and ecx, 0x3
        rep movsb
        mov ecx, dword ptr [esp + 0xd0]
        push ecx
        call dword ptr [timer_add_537610]
        push 0x1
        mov dword ptr [ebx + 0x20], eax
        call dword ptr [unk_5b18a8_set]
        push ebx
        call dword ptr [set_defaults_2c_30_34_52d6d0]
        call dword ptr [sound_stream_close_all_4f5230]
        push 0x6
        call dword ptr [sound_stream_play_4f5260]
        add esp, 0x40
        call dword ptr [frame_stats_warmup]
        mov edi, dword ptr [esp + 0xa0]
        jmp L_52ddc3
    L_52daaa:
        mov eax, dword ptr [ebp]
        dec eax
        jz L_52dd02
        dec eax
        jnz L_52ddca
        push 0xcb
        push ebp
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_52db00
        push ebp
        call dword ptr [shift_down_533860]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_52daef
        call dword ptr [frame_seconds_get]
        fmul dword ptr ds:[0x55c34c]
        fsubr dword ptr [ebx + 0x28]
        fstp dword ptr [ebx + 0x28]
        jmp L_52db00
    L_52daef:
        call dword ptr [frame_seconds_get]
        fmul dword ptr ds:[0x55c4b0]
        fsubr dword ptr [ebx + 0x2c]
        fstp dword ptr [ebx + 0x2c]
    L_52db00:
        push 0xcd
        push ebp
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_52db45
        push ebp
        call dword ptr [shift_down_533860]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_52db34
        call dword ptr [frame_seconds_get]
        fmul dword ptr ds:[0x55c34c]
        fadd dword ptr [ebx + 0x28]
        fstp dword ptr [ebx + 0x28]
        jmp L_52db45
    L_52db34:
        call dword ptr [frame_seconds_get]
        fmul dword ptr ds:[0x55c4b0]
        fadd dword ptr [ebx + 0x2c]
        fstp dword ptr [ebx + 0x2c]
    L_52db45:
        push 0xc8
        push ebp
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_52db8a
        push ebp
        call dword ptr [shift_down_533860]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_52db79
        call dword ptr [frame_seconds_get]
        fmul dword ptr ds:[0x55c4b0]
        fadd dword ptr [ebx + 0x30]
        fstp dword ptr [ebx + 0x30]
        jmp L_52db8a
    L_52db79:
        call dword ptr [frame_seconds_get]
        fmul dword ptr ds:[0x55c4b0]
        fadd dword ptr [ebx + 0x34]
        fstp dword ptr [ebx + 0x34]
    L_52db8a:
        push 0xd0
        push ebp
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_52dbcf
        push ebp
        call dword ptr [shift_down_533860]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_52dbbe
        call dword ptr [frame_seconds_get]
        fmul dword ptr ds:[0x55c4b0]
        fsubr dword ptr [ebx + 0x30]
        fstp dword ptr [ebx + 0x30]
        jmp L_52dbcf
    L_52dbbe:
        call dword ptr [frame_seconds_get]
        fmul dword ptr ds:[0x55c4b0]
        fsubr dword ptr [ebx + 0x34]
        fstp dword ptr [ebx + 0x34]
    L_52dbcf:
        push 0x1f
        push ebp
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_52dc34
        push ebp
        call dword ptr [shift_down_533860]
        add esp, 0x4
        cmp eax, 0x1
        mov eax, dword ptr ds:[0x5bb4b8]
        jnz L_52dbf9
        test eax, eax
        jbe L_52dc1e
        dec eax
        jmp L_52dc19
    L_52dbf9:
        inc eax
        mov dword ptr ds:[0x5bb4b8], eax
        mov edx, dword ptr [ebx + 0x18]
        mov ecx, dword ptr [edx + 0x14]
        mov edx, dword ptr ds:[0x869d24]
        lea ecx, dword ptr [ecx + ecx*2]
        shl ecx, 0x5
        cmp eax, dword ptr [ecx + edx*1 + 0x1c]
        jbe L_52dc1e
        xor eax, eax
    L_52dc19:
        mov dword ptr ds:[0x5bb4b8], eax
    L_52dc1e:
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        mov eax, dword ptr [ebx + 0x18]
        push eax
        call dword ptr [spw_entries_set_fields_540510]
        add esp, 0x14
    L_52dc34:
        push 0x19
        push ebp
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_52dc60
        push ebp
        call dword ptr [shift_down_533860]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_52dc56
        push 0x0
        jmp L_52dc58
    L_52dc56:
        push 0x1
    L_52dc58:
        call dword ptr [unk_5b18a8_set]
        add esp, 0x4
    L_52dc60:
        push 0x13
        push ebp
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_52dc85
        push ebp
        call dword ptr [shift_down_533860]
        add esp, 0x4
        dec eax
        neg eax
        sbb eax, eax
        neg eax
        mov dword ptr ds:[0x5ad10c], eax
    L_52dc85:
        push 0x1e
        push ebp
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_52dc9e
        push ebx
        call dword ptr [set_defaults_2c_30_34_52d6d0]
        add esp, 0x4
    L_52dc9e:
        push 0x11
        push ebp
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_52ddca
        call dword ptr [sub_402450]
        call dword ptr [renderer_table]
        mov ebx, dword ptr [ebx + 0x4]
        lea ecx, dword ptr [esp + 0x3c]
        mov esi, eax
        push ecx
        call dword ptr [esi + 0x78]
        mov eax, dword ptr [esp + 0x40]
        add esp, 0x4
        test eax, 0x40000
        jz L_52dce3
        and eax, 0xfffbffff
        or eax, 0x80000
        jmp L_52dced
    L_52dce3:
        and eax, 0xfff7ffff
        or eax, 0x40000
    L_52dced:
        lea edx, dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x3c], eax
        push edx
        push ebx
        call dword ptr [esi + 0x74]
        add esp, 0x8
        jmp L_52ddc3
    L_52dd02:
        fild dword ptr [ebp + 0x294]
        fmul dword ptr ds:[0x55c368]
        fadd dword ptr [ebx + 0x38]
        fstp dword ptr [ebx + 0x38]
        fild dword ptr [ebp + 0x298]
        fmul dword ptr ds:[0x55c368]
        fsubr dword ptr [ebx + 0x3c]
        fstp dword ptr [ebx + 0x3c]
        jmp L_52ddca
    L_52dd2b:
        cmp esi, 0x8
        jz L_52dd4b
        cmp esi, 0x1717
        jnz L_52ddca
        push 0x58cf98
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_52ddca
    L_52dd4b:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [ebx + 0x24]
        xor esi, esi
        fstp dword ptr [ebx + 0x24]
        mov eax, dword ptr [ebx + 0x18]
        cmp eax, esi
        jz L_52dd9a
        mov dword ptr [eax + 0x24], esi
        mov eax, dword ptr [ebx + 0x18]
        push ecx
        mov dword ptr [eax + 0x28], esi
        fld dword ptr [ebx + 0x24]
        fmul dword ptr ds:[0x55c418]
        fstp dword ptr [esp]
        call dword ptr [fpu_sin]
        mov ecx, dword ptr [ebx + 0x18]
        fstp dword ptr [ecx + 0x2c]
        fld dword ptr [ebx + 0x24]
        fmul dword ptr ds:[0x55c418]
        fstp dword ptr [esp]
        call dword ptr [fpu_cos]
        mov edx, dword ptr [ebx + 0x18]
        add esp, 0x4
        fstp dword ptr [edx + 0x30]
    L_52dd9a:
        mov ecx, dword ptr [ebx + 0x14]
        lea eax, dword ptr [ebx + 0x2c]
        add ecx, 0x18
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        call dword ptr [fps_get]
        push esi
        fstp st
        call dword ptr [sound_3d_update_4f4df0]
        add esp, 0x4
    L_52ddc3:
        mov esi, dword ptr [esp + 0xa8]
    L_52ddca:
        mov edx, dword ptr [esp + 0xac]
        mov eax, dword ptr [esp + 0xa4]
        sub esp, 0xc
        mov ecx, esp
        push eax
        push edi
        mov dword ptr [ecx], esi
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], ebp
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
RE_HOOK(0x52d700, entry_21_message_52d700, "81 ec 8c 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0xf3 (eingetragen in text_52.cpp, register_entry_f3_52de40), nur als
// Direktwert erreichbar. Ruft u. a. effect_at_camera_offset_52f3c0, effect_at_camera_type2_52eef0,
// effect_at_camera_type4_52f180, effect_at_camera_type8_52f2a0; Texte "sprites/effects/Rain.ppm",
// "sprites/effects/Snow2.ppm"; 2 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt
// und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x52deb0
__declspec(naked) int __cdecl entry_f3_message_52deb0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x20
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x2c]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x3c]
        mov eax, dword ptr [ebp + 0x2c]
        cmp edi, 0x1617
        mov ebx, dword ptr [eax + 0x8]
        ja L_52e939
        jz L_52e92a
        cmp edi, 0x10
        ja L_52e82f
        jz L_52e7a5
        mov eax, edi
        dec eax
        jz L_52dfc5
        dec eax
        jz L_52df64
        sub eax, 0x6
        jnz L_52ea14
        mov eax, dword ptr [ebx + 0x47f8]
        add eax, 0xffffe9ed
        cmp eax, 0x7
        ja L_52ea14
        cmp eax, 0
        je L_52df16
        cmp eax, 1
        je L_52ea14
        cmp eax, 2
        je L_52ea14
        cmp eax, 3
        je L_52df2b
        cmp eax, 4
        je L_52df39
        cmp eax, 5
        je L_52df47
        cmp eax, 6
        je L_52ea14
        cmp eax, 7
        je L_52df55
        int 3  // Sprungtabelle 0x52ea40 (8 Einträge), eax vorher geprüft
    L_52df16:
        add ebx, 0x4800
        push ebx
        push ebp
        call dword ptr [effect_at_camera_offset_52f3c0]
        add esp, 0x8
        jmp L_52ea14
    L_52df2b:
        push ebp
        call dword ptr [effect_at_camera_type2_52eef0]
        add esp, 0x4
        jmp L_52ea14
    L_52df39:
        push ebp
        call dword ptr [effect_at_camera_type4_52f180]
        add esp, 0x4
        jmp L_52ea14
    L_52df47:
        push ebp
        call dword ptr [effect_at_camera_type8_52f2a0]
        add esp, 0x4
        jmp L_52ea14
    L_52df55:
        push ebx
        push ebp
        call dword ptr [effect_fade_update_52f030]
        add esp, 0x8
        jmp L_52ea14
    L_52df64:
        mov ecx, dword ptr [ebx]
        push ecx
        call dword ptr [timer_delete]
        mov eax, dword ptr [ebx + 0x4894]
        xor esi, esi
        add esp, 0x4
        cmp eax, esi
        jz L_52df8a
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [ebx + 0x4894], esi
    L_52df8a:
        mov eax, dword ptr [ebx + 0x4898]
        cmp eax, esi
        jz L_52dfa3
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [ebx + 0x4898], esi
    L_52dfa3:
        mov eax, dword ptr [ebx + 0x4878]
        cmp eax, esi
        jz L_52ea14
        push eax
        call dword ptr [list_release_all_492130]
        add esp, 0x4
        mov dword ptr [ebx + 0x4878], esi
        jmp L_52ea14
    L_52dfc5:
        xor esi, esi
        push 0x489c
        push esi
        push ebx
        call dword ptr [fill_bytes_backward_5455a0]
        push 0x1
        push esi
        push 0x1
        push ebp
        call dword ptr [timer_add_537610]
        add esp, 0x1c
        mov dword ptr [ebx], eax
        mov dword ptr [ebx + 0x4858], esi
        push 0x21c
        call dword ptr [global_5b7e94_get]
        push eax
        call dword ptr [callback_entry_new_4920a0]
        add esp, 0x8
        cmp eax, esi
        mov dword ptr [ebx + 0x4878], eax
        jz L_52e01d
        push 0x1
        push 0x1
        push esi
        push ebp
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [ebx + 0x4894], eax
        jmp L_52e023
    L_52e01d:
        mov dword ptr [ebx + 0x4894], esi
    L_52e023:
        push 0x1
        push 0x1
        push esi
        push ebp
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [ebx + 0x4898], eax
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x34]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x587434
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov dword ptr [esp + 0x30], 0x3f800000
        mov ecx, dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x34], 0x3f800000
        mov edx, dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x20], ecx
        lea eax, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x24], edx
        push 0x3f800000
        lea ecx, dword ptr [esp + 0x34]
        push eax
        lea edx, dword ptr [esp + 0x40]
        push ecx
        mov ecx, dword ptr [esp + 0x50]
        lea eax, dword ptr [esp + 0x34]
        push edx
        push eax
        push 0x666
        push ecx
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x54], 0x3f800000
        mov dword ptr [esp + 0x58], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [ebx + 0x4], eax
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x34]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x58d07c
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov dword ptr [esp + 0x30], 0x3f800000
        mov ecx, dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x34], 0x3f800000
        mov edx, dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x20], ecx
        lea eax, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x24], edx
        push 0x3f800000
        lea ecx, dword ptr [esp + 0x34]
        push eax
        lea edx, dword ptr [esp + 0x40]
        push ecx
        mov ecx, dword ptr [esp + 0x50]
        lea eax, dword ptr [esp + 0x34]
        push edx
        push eax
        push 0x666
        push ecx
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x54], 0x3f800000
        mov dword ptr [esp + 0x58], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [ebx + 0x8], eax
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        mov edi, dword ptr [edx + 0x8]
        lea eax, dword ptr [esp + 0x34]
        push 0x1
        push eax
        push 0x58d058
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        lea ecx, dword ptr [esp + 0x20]
        push 0x3f800000
        lea edx, dword ptr [esp + 0x34]
        push ecx
        lea eax, dword ptr [esp + 0x40]
        push edx
        mov edx, dword ptr [esp + 0x50]
        lea ecx, dword ptr [esp + 0x34]
        push eax
        push ecx
        push 0x666
        push edx
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x3c], 0x3f000000
        mov dword ptr [esp + 0x40], 0x3f000000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [ebx + 0x10], eax
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esp + 0x34]
        push 0x1
        push ecx
        mov edi, dword ptr [eax + 0x8]
        push 0x58d034
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        lea edx, dword ptr [esp + 0x20]
        push 0x3f800000
        lea eax, dword ptr [esp + 0x34]
        push edx
        lea ecx, dword ptr [esp + 0x40]
        push eax
        mov eax, dword ptr [esp + 0x50]
        lea edx, dword ptr [esp + 0x34]
        push ecx
        push edx
        push 0x666
        push eax
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x3c], 0x3f800000
        mov dword ptr [esp + 0x40], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [ebx + 0x14], eax
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esp + 0x34]
        push 0x1
        push edx
        mov edi, dword ptr [ecx + 0x8]
        push 0x58d058
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        lea eax, dword ptr [esp + 0x20]
        push 0x3f800000
        lea ecx, dword ptr [esp + 0x34]
        push eax
        lea edx, dword ptr [esp + 0x40]
        push ecx
        mov ecx, dword ptr [esp + 0x50]
        lea eax, dword ptr [esp + 0x34]
        push edx
        push eax
        mov dword ptr [esp + 0x3c], 0x3f000000
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x34], 0x3f000000
        mov dword ptr [esp + 0x38], 0x3f000000
        push 0x666
        push ecx
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [ebx + 0x18], eax
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x34]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x58d058
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        lea ecx, dword ptr [esp + 0x20]
        push 0x3f800000
        lea edx, dword ptr [esp + 0x34]
        push ecx
        lea eax, dword ptr [esp + 0x40]
        push edx
        mov edx, dword ptr [esp + 0x50]
        lea ecx, dword ptr [esp + 0x34]
        push eax
        push ecx
        push 0x666
        push edx
        mov dword ptr [esp + 0x44], 0x3f000000
        mov dword ptr [esp + 0x48], 0x3f000000
        mov dword ptr [esp + 0x3c], 0x3f000000
        mov dword ptr [esp + 0x40], 0x3f000000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [ebx + 0x1c], eax
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esp + 0x34]
        push 0x1
        push ecx
        mov edi, dword ptr [eax + 0x8]
        push 0x58d058
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        lea edx, dword ptr [esp + 0x20]
        push 0x3f800000
        lea eax, dword ptr [esp + 0x34]
        push edx
        lea ecx, dword ptr [esp + 0x40]
        push eax
        mov eax, dword ptr [esp + 0x50]
        lea edx, dword ptr [esp + 0x34]
        push ecx
        push edx
        push 0x666
        push eax
        mov dword ptr [esp + 0x44], 0x3f000000
        mov dword ptr [esp + 0x48], 0x3f000000
        mov dword ptr [esp + 0x3c], 0x3f000000
        mov dword ptr [esp + 0x40], 0x3f000000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [ebx + 0x20], eax
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esp + 0x34]
        push 0x1
        push edx
        mov edi, dword ptr [ecx + 0x8]
        push 0x58d034
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        lea eax, dword ptr [esp + 0x20]
        push 0x3f800000
        lea ecx, dword ptr [esp + 0x34]
        push eax
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x28], 0x3f800000
        mov dword ptr [esp + 0x2c], 0x3f800000
        push ecx
        mov ecx, dword ptr [esp + 0x50]
        lea edx, dword ptr [esp + 0x44]
        lea eax, dword ptr [esp + 0x34]
        push edx
        push eax
        push 0x666
        push ecx
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [ebx + 0x24], eax
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x34]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x58d058
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        lea ecx, dword ptr [esp + 0x20]
        push 0x3f800000
        lea edx, dword ptr [esp + 0x34]
        push ecx
        lea eax, dword ptr [esp + 0x40]
        push edx
        mov edx, dword ptr [esp + 0x50]
        lea ecx, dword ptr [esp + 0x34]
        push eax
        push ecx
        push 0x666
        push edx
        mov dword ptr [esp + 0x44], 0x3f000000
        mov dword ptr [esp + 0x48], 0x3f000000
        mov dword ptr [esp + 0x3c], 0x3f000000
        mov dword ptr [esp + 0x40], 0x3f000000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [ebx + 0x28], eax
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esp + 0x34]
        push 0x1
        push ecx
        mov edi, dword ptr [eax + 0x8]
        push 0x58d058
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        lea edx, dword ptr [esp + 0x20]
        push 0x3f800000
        lea eax, dword ptr [esp + 0x34]
        push edx
        lea ecx, dword ptr [esp + 0x40]
        push eax
        mov eax, dword ptr [esp + 0x50]
        lea edx, dword ptr [esp + 0x34]
        push ecx
        push edx
        push 0x666
        push eax
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x3f000000
        mov dword ptr [esp + 0x3c], 0x3f000000
        mov dword ptr [esp + 0x40], 0x3f000000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [ebx + 0x2c], eax
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esp + 0x34]
        push 0x1
        push edx
        mov edi, dword ptr [ecx + 0x8]
        push 0x587414
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov dword ptr [esp + 0x28], 0x0
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0x20], 0x3f800000
        lea eax, dword ptr [esp + 0x20]
        push 0x3f800000
        lea ecx, dword ptr [esp + 0x34]
        push eax
        lea edx, dword ptr [esp + 0x40]
        push ecx
        mov ecx, dword ptr [esp + 0x50]
        lea eax, dword ptr [esp + 0x34]
        push edx
        push eax
        push 0x666
        push ecx
        mov dword ptr [esp + 0x40], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [ebx + 0x30], eax
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x34]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x58d010
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        lea ecx, dword ptr [esp + 0x20]
        push 0x3f800000
        lea edx, dword ptr [esp + 0x34]
        push ecx
        lea eax, dword ptr [esp + 0x40]
        push edx
        mov edx, dword ptr [esp + 0x50]
        lea ecx, dword ptr [esp + 0x34]
        push eax
        push ecx
        push 0x666
        push edx
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x3c], 0x3f800000
        mov dword ptr [esp + 0x40], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        mov dword ptr [ebx + 0x34], eax
        lea eax, dword ptr [esp + 0x3c]
        push 0x3f800000
        lea ecx, dword ptr [esp + 0x50]
        push eax
        lea edx, dword ptr [esp + 0x5c]
        push ecx
        lea eax, dword ptr [esp + 0x50]
        push edx
        push eax
        push 0x666
        push esi
        mov dword ptr [esp + 0x7c], esi
        mov dword ptr [esp + 0x60], 0x0
        mov dword ptr [esp + 0x64], 0x0
        mov dword ptr [esp + 0x58], 0x3f800000
        mov dword ptr [esp + 0x5c], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x48
        mov dword ptr [ebx + 0x4854], eax
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esp + 0x34]
        push 0x1
        push edx
        mov edi, dword ptr [ecx + 0x8]
        push 0x58cfec
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        lea eax, dword ptr [esp + 0x20]
        push 0x3f800000
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x24], 0x3f800000
        mov dword ptr [esp + 0x28], 0x3f800000
        push eax
        lea ecx, dword ptr [esp + 0x38]
        lea edx, dword ptr [esp + 0x40]
        push ecx
        mov ecx, dword ptr [esp + 0x50]
        lea eax, dword ptr [esp + 0x34]
        push edx
        push eax
        push 0x666
        push ecx
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [ebx + 0x4870], eax
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x34]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x58cfd0
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        lea ecx, dword ptr [esp + 0x20]
        push 0x3f800000
        lea edx, dword ptr [esp + 0x34]
        push ecx
        lea eax, dword ptr [esp + 0x40]
        push edx
        mov edx, dword ptr [esp + 0x50]
        lea ecx, dword ptr [esp + 0x34]
        push eax
        push ecx
        push 0x666
        push edx
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x3c], 0x3f800000
        mov dword ptr [esp + 0x40], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [ebx + 0x486c], eax
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esp + 0x34]
        push 0x1
        push ecx
        mov edi, dword ptr [eax + 0x8]
        push 0x5722d8
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov dword ptr [esp + 0x30], 0x3e800000
        mov edx, dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x34], 0x3e800000
        mov eax, dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x20], edx
        lea ecx, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x24], eax
        push 0x41800000
        lea edx, dword ptr [esp + 0x34]
        push ecx
        lea eax, dword ptr [esp + 0x40]
        push edx
        mov edx, dword ptr [esp + 0x50]
        lea ecx, dword ptr [esp + 0x34]
        push eax
        push ecx
        push 0x666
        push edx
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x54], 0x3e800000
        mov dword ptr [esp + 0x58], 0x3e800000
        call dword ptr [list_869d20_add_entry_539020]
        mov dword ptr [ebx + 0xc], eax
        add esp, 0x2c
        lea eax, dword ptr [ebx + 0x60]
        mov ecx, 0x1f4
        mov edx, 0x2000
    L_52e770:
        mov dword ptr [eax - 0x20], edx
        mov dword ptr [eax], 0xbf800000
        add eax, 0x24
        dec ecx
        jnz L_52e770
        or eax, 0xffffffff
        mov dword ptr [ebx + 0x3c], esi
        mov dword ptr [ebx + 0x38], esi
        mov dword ptr [ebx + 0x47f8], eax
        mov dword ptr [ebx + 0x4864], esi
        mov dword ptr [ebx + 0x4868], esi
        mov dword ptr [ebx + 0x4874], eax
        jmp L_52ea10
    L_52e7a5:
        mov eax, dword ptr [esp + 0x40]
        mov ecx, dword ptr [ebx + 0x4898]
        cmp eax, ecx
        jnz L_52e7c1
        push ebp
        call dword ptr [timed_entries_update_52f4c0]
        add esp, 0x4
        jmp L_52ea14
    L_52e7c1:
        cmp eax, dword ptr [ebx + 0x4894]
        jnz L_52ea14
        mov eax, dword ptr [ebx + 0x4858]
        xor esi, esi
        cmp eax, esi
        jz L_52ea14
        call dword ptr [global_5b7e94_get]
        mov eax, dword ptr [eax + 0x50]
        mov ecx, dword ptr [eax + 0x74]
        mov edi, dword ptr [ecx + 0x8]
        call dword ptr [global_5b7e94_get]
        mov edx, dword ptr [eax + 0x50]
        push edx
        call dword ptr [edi + 0x48]
        call dword ptr [global_5b7e94_get]
        mov eax, dword ptr [eax + 0x50]
        mov ecx, dword ptr [eax + 0x74]
        mov edi, dword ptr [ecx + 0x8]
        call dword ptr [global_5b7e94_get]
        mov edx, dword ptr [eax + 0x50]
        push edx
        call dword ptr [edi + 0x4c]
        add esp, 0x8
        push esi
        call dword ptr [global_5b7e94_get]
        push eax
        mov eax, dword ptr [ebx + 0x4858]
        push eax
        call dword ptr [quad_draw_scaled_5394c0]
        add esp, 0xc
        jmp L_52ea10
    L_52e82f:
        mov eax, edi
        sub eax, 0x1613
        jz L_52e902
        dec eax
        jz L_52e857
        sub eax, 0x2
        jnz L_52ea14
        mov dword ptr [ebx + 0x47f8], 0x1616
        jmp L_52ea14
    L_52e857:
        call dword ptr [global_5b7f28_addr]
        add eax, 0x4c
        add ebx, 0x4810
        mov ecx, dword ptr [eax]
        mov dword ptr [ebx], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ebx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ebx + 0x8], eax
        call dword ptr [global_5b7f28_addr]
        mov cl, byte ptr [eax + 0x5c]
        xor esi, esi
        test cl, 0x2
        jz L_52e899
        push esi
        push esi
        push 0x1616
        call dword ptr [global_5b7ef0_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_52e899:
        call dword ptr [global_5b7f28_addr]
        test byte ptr [eax + 0x5c], 0x4
        jz L_52e8b9
        push esi
        push esi
        push 0x1617
        call dword ptr [global_5b7ef0_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_52e8b9:
        call dword ptr [global_5b7f28_addr]
        test byte ptr [eax + 0x5c], 0x8
        jz L_52e8d9
        push esi
        push esi
        push 0x1618
        call dword ptr [global_5b7ef0_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_52e8d9:
        call dword ptr [global_5b7f28_addr]
        test byte ptr [eax + 0x5c], 0x10
        jz L_52ea14
        push esi
        push esi
        push 0x161b
        call dword ptr [global_5b7ef0_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_52ea14
    L_52e902:
        mov esi, dword ptr [esp + 0x40]
        test esi, esi
        jz L_52e91b
        lea edi, dword ptr [ebx + 0x4800]
        mov ecx, 0x15
        rep movsd
        mov edi, dword ptr [esp + 0x3c]
    L_52e91b:
        mov dword ptr [ebx + 0x47f8], 0x1613
        jmp L_52ea14
    L_52e92a:
        mov dword ptr [ebx + 0x47f8], 0x1617
        jmp L_52ea14
    L_52e939:
        lea eax, dword ptr [edi - 0x1618]
        cmp eax, 0x6
        ja L_52ea14
        cmp eax, 0
        je L_52e94f
        cmp eax, 1
        je L_52e987
        cmp eax, 2
        je L_52e95e
        cmp eax, 3
        je L_52e9cb
        cmp eax, 4
        je L_52e9d6
        cmp eax, 5
        je L_52e9e1
        cmp eax, 6
        je L_52e9b5
        int 3  // Sprungtabelle 0x52ea60 (7 Einträge), eax vorher geprüft
    L_52e94f:
        mov dword ptr [ebx + 0x47f8], 0x1618
        jmp L_52ea14
    L_52e95e:
        cmp dword ptr [ebx + 0x47f8], 0x1616
        jnz L_52ea14
        mov dword ptr [ebx + 0x47f8], 0x161a
        mov dword ptr [ebx + 0x4860], 0x0
        jmp L_52ea14
    L_52e987:
        cmp dword ptr [ebx + 0x47f8], 0x1616
        jnz L_52e9a9
        mov dword ptr [ebx + 0x47f8], 0x161a
        mov dword ptr [ebx + 0x4860], 0x0
        jmp L_52ea14
    L_52e9a9:
        mov dword ptr [ebx + 0x47f8], 0x1619
        jmp L_52ea14
    L_52e9b5:
        mov eax, dword ptr [ebx + 0x4858]
        test eax, eax
        jnz L_52ea14
        push ebx
        push ebp
        call dword ptr [view_entry_add_4854_530540]
        add esp, 0x8
        jmp L_52ea14
    L_52e9cb:
        push ebp
        call dword ptr [object_init_10_list_entries_530460]
        add esp, 0x4
        jmp L_52ea14
    L_52e9d6:
        push ebp
        call dword ptr [clear_10_lists_4694_530500]
        add esp, 0x4
        jmp L_52ea14
    L_52e9e1:
        mov eax, dword ptr [ebx + 0x4864]
        xor esi, esi
        cmp eax, esi
        jnz L_52ea14
        cmp dword ptr [ebx + 0x4868], esi
        jnz L_52ea14
        mov esi, dword ptr [esp + 0x40]
        lea edi, dword ptr [ebx + 0x487c]
        mov ecx, 0x6
        push ebx
        rep movsd
        push ebp
        call dword ptr [view_entry_add_by_mode_530590]
        add esp, 0x8
    L_52ea10:
        mov edi, dword ptr [esp + 0x3c]
    L_52ea14:
        mov edx, dword ptr [esp + 0x40]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x50]
        mov ecx, esp
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x44]
        push ecx
        push ebp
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
RE_HOOK(0x52deb0, entry_f3_message_52deb0, "83 ec 20 53 55 8b 6c 24 2c");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_53.cpp, view_point_from_root_535a60).
// Ruft u. a. input_dispatch_1715_if_1718_530cb0, object_with_children_free_539ca0, timer_delete, node_delete_535cc0;
// Texte "Common/TalkingHead.b2d", "TalkingHeadPanel"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem
// Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x530700
__declspec(naked) int __cdecl fn_530700() {
    __asm {
        sub esp, 0x18
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x2c]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x2c]
        cmp ebp, 0x1713
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        ja L_53098c
        jz L_530956
        cmp ebp, 0x8
        ja L_53093e
        jz L_5308b7
        mov eax, ebp
        dec eax
        jz L_5307a0
        dec eax
        jnz L_530a99
        push edi
        call dword ptr [input_dispatch_1715_if_1718_530cb0]
        mov eax, dword ptr [esi + 0x24]
        xor ebx, ebx
        add esp, 0x4
        cmp eax, ebx
        jz L_530760
        push eax
        call dword ptr [object_with_children_free_539ca0]
        add esp, 0x4
        mov dword ptr [esi + 0x24], ebx
    L_530760:
        mov eax, dword ptr [esi + 0xc]
        cmp eax, ebx
        jz L_530773
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0xc], ebx
    L_530773:
        mov eax, dword ptr [esi + 0x4]
        cmp eax, ebx
        jz L_530786
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [esi + 0x4], ebx
    L_530786:
        mov eax, dword ptr [esi]
        cmp eax, ebx
        jz L_530a99
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [esi], ebx
        jmp L_530a99
    L_5307a0:
        mov dword ptr [esi + 0x8], edi
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x18]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x1c]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x24]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x10]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        xor ebx, ebx
        push ebx
        push ebx
        fstp dword ptr [esp + 0x1c]
        push ebx
        call dword ptr [sub_402450]
        push eax
        push ebx
        lea ecx, dword ptr [esp + 0x24]
        push ebx
        lea edx, dword ptr [esp + 0x30]
        push ecx
        push edx
        push 0x41200000
        push 0x4
        call dword ptr [table_560990_entry]
        mov eax, dword ptr [eax + 0x10]
        add esp, 0x4
        push eax
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [esi], eax
        mov ecx, dword ptr [edi + 0x2c]
        push ecx
        push ebx
        push 0x530ae0
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        push 0x1
        push ebx
        push 0x1
        push edi
        mov dword ptr [esi + 0x4], eax
        call dword ptr [timer_add_537610]
        mov edx, dword ptr [esp + 0x80]
        add esp, 0x48
        mov dword ptr [esi + 0xc], eax
        mov dword ptr [esi + 0x18], ebx
        mov dword ptr [esi + 0x1c], ebx
        mov dword ptr [esi + 0x34], edx
        call dword ptr [sub_402450]
        push eax
        push 0x58d15c
        call dword ptr [call_53a030_zero_53a010]
        push 0x58d148
        push eax
        mov dword ptr [esi + 0x24], eax
        call dword ptr [list_4_find_by_name_539ed0]
        mov dword ptr [esi + 0x28], eax
        push 0x1
        push ebx
        push eax
        call dword ptr [list_58_find_next_by_key_539f20]
        add esp, 0x1c
        mov dword ptr [esi + 0x2c], eax
        mov dword ptr [esi + 0x40], 0x3e800000
        mov dword ptr [esi + 0x38], ebx
        jmp L_530a99
    L_5308b7:
        call dword ptr [frame_seconds_get]
        fdiv dword ptr [esi + 0x40]
        fld dword ptr [esi + 0x38]
        fcomp dword ptr [esi + 0x3c]
        fnstsw ax
        test ah, 0x40
        jnz L_530a97
        fld dword ptr [esi + 0x38]
        fcomp dword ptr [esi + 0x3c]
        fnstsw ax
        test ah, 0x1
        jz L_5308f5
        fadd dword ptr [esi + 0x38]
        fst dword ptr [esi + 0x38]
        fcomp dword ptr [esi + 0x3c]
        fnstsw ax
        test ah, 0x41
        jnz L_53090b
        mov eax, dword ptr [esi + 0x3c]
        mov dword ptr [esi + 0x38], eax
        jmp L_53090b
    L_5308f5:
        fsubr dword ptr [esi + 0x38]
        fst dword ptr [esi + 0x38]
        fcomp dword ptr [esi + 0x3c]
        fnstsw ax
        test ah, 0x1
        jz L_53090b
        mov ecx, dword ptr [esi + 0x3c]
        mov dword ptr [esi + 0x38], ecx
    L_53090b:
        fld dword ptr [esi + 0x38]
        fcomp dword ptr [esi + 0x3c]
        fnstsw ax
        test ah, 0x40
        jz L_530a99
        fld dword ptr [esi + 0x38]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jz L_530a99
        push edi
        call dword ptr [input_dispatch_1716_530ce0]
        add esp, 0x4
        jmp L_530a99
    L_53093e:
        cmp ebp, 0x1413
        jnz L_530a99
        mov dword ptr [esi + 0x3c], 0x0
        jmp L_530a99
    L_530956:
        mov edx, dword ptr [esp + 0x38]
        push edi
        mov dword ptr [esi + 0x14], edx
        call dword ptr [input_dispatch_1715_if_1718_530cb0]
        xor ebx, ebx
        mov dword ptr [esi + 0x20], 0xffffffff
        mov dword ptr [esi + 0x18], ebx
        mov dword ptr [esi + 0x10], ebx
        mov dword ptr [esi + 0x1c], 0x1
        call dword ptr [sound_volumes_reapply_4f5810]
        push edi
        call dword ptr [input_dispatch_1716_530ce0]
        add esp, 0x8
        jmp L_530a99
    L_53098c:
        lea eax, dword ptr [ebp - 0x1714]
        cmp eax, 0x4
        ja L_530a99
        cmp eax, 0
        je L_5309a2
        cmp eax, 1
        je L_5309e5
        cmp eax, 2
        je L_530a0c
        cmp eax, 3
        je L_530a99
        cmp eax, 4
        je L_530a8c
        int 3  // Sprungtabelle 0x530ac4 (5 Einträge), eax vorher geprüft
    L_5309a2:
        mov eax, dword ptr [esi + 0x14]
        xor ebx, ebx
        cmp eax, ebx
        jnz L_5309b8
        push 0x58d0f8
        call dword ptr [bt_fatal]
        add esp, 0x4
    L_5309b8:
        push edi
        call dword ptr [input_dispatch_1715_if_1718_530cb0]
        mov dword ptr [esi + 0x18], ebx
        mov dword ptr [esi + 0x10], ebx
        mov dword ptr [esi + 0x20], 0xffffffff
        mov dword ptr [esi + 0x1c], 0x1
        call dword ptr [sound_volumes_reapply_4f5810]
        push edi
        call dword ptr [input_dispatch_1716_530ce0]
        add esp, 0x8
        jmp L_530a99
    L_5309e5:
        cmp dword ptr [esi + 0x1c], 0x1
        jnz L_530a99
        call dword ptr [sound_apply_volumes_4f5860]
        mov eax, dword ptr [esi + 0x20]
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0x1c], 0x0
        jmp L_530a99
    L_530a0c:
        cmp dword ptr [esi + 0x1c], 0x1
        jnz L_530a99
        mov ecx, dword ptr [esi + 0x20]
        mov dword ptr [esi + 0x3c], 0x3f800000
        push ecx
        call dword ptr [sample_stop_4f4c70]
        mov eax, dword ptr [esi + 0x18]
        mov ecx, dword ptr [esi + 0x14]
        add esp, 0x4
        lea edx, dword ptr [eax + eax*2]
        inc eax
        mov dword ptr [esi + 0x18], eax
        mov eax, dword ptr [ecx + edx*4]
        lea ebx, dword ptr [ecx + edx*4]
        cmp eax, -0x1
        jnz L_530a5f
        mov eax, dword ptr [ebx + 0x4]
        push eax
        push ecx
        mov ecx, dword ptr [edi + 0x14]
        push 0x1717
        push ecx
        call dword ptr [input_dispatch]
        push edi
        call dword ptr [input_dispatch_1715_if_1718_530cb0]
        add esp, 0x14
        jmp L_530a99
    L_530a5f:
        mov edx, dword ptr [ebx + 0x4]
        push edx
        call dword ptr [sound_play_dialogue_4f4c30]
        push edi
        push eax
        mov dword ptr [esi + 0x20], eax
        call dword ptr [sound_set_entry_value_4f5410]
        mov eax, dword ptr [ebx]
        mov ecx, dword ptr [esi + 0x34]
        push eax
        push ecx
        call dword ptr [table_entry_4aec60]
        mov dword ptr [esi + 0x30], eax
        mov edx, dword ptr [ebx + 0x8]
        add esp, 0x14
        mov dword ptr [esi + 0x44], edx
        jmp L_530a99
    L_530a8c:
        mov eax, dword ptr [esi + 0x1c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x18
        ret
    L_530a97:
        fstp st
    L_530a99:
        mov ecx, dword ptr [esp + 0x38]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x48]
        mov eax, esp
        mov dword ptr [eax], ebp
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x3c]
        push eax
        push edi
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
RE_HOOK(0x530700, fn_530700, "83 ec 18 53 55 8b 6c 24 2c");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_53.cpp, table_entry_register_20_5306a0).
// Ruft u. a. swap_5b1eb0_resort_47a560, input_dispatch_14_479fe0, send_15_479fc0, global_5b7e88_get.
// naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x530d80
__declspec(naked) int __cdecl fn_530d80() {
    __asm {
        sub esp, 0x18
        push ebx
        mov ebx, dword ptr [esp + 0x20]
        push ebp
        mov ebp, dword ptr [esp + 0x2c]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        cmp ebp, 0x821
        push edi
        mov esi, dword ptr [eax + 0x8]
        ja L_531142
        jz L_5311e8
        cmp ebp, 0x7
        ja L_531129
        jz L_5311e8
        mov eax, ebp
        dec eax
        jz L_530e55
        dec eax
        jnz L_5311e8
        mov ecx, dword ptr [esi + 0x18]
        push ecx
        call dword ptr [swap_5b1eb0_resort_47a560]
        mov edx, dword ptr [esi + 0x14]
        push edx
        call dword ptr [input_dispatch_14_479fe0]
        mov eax, dword ptr [esi + 0x10]
        push eax
        call dword ptr [send_15_479fc0]
        add esp, 0xc
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [global_5b7ff8_get]
        mov ecx, dword ptr [eax + 0x10]
        mov edx, dword ptr [ecx + 0x8]
        push edx
        call dword ptr [node_reparent_list_405710]
        add esp, 0x8
        xor edi, edi
        push edi
        call dword ptr [global_5b7ff8_get]
        mov eax, dword ptr [eax + 0x10]
        mov ecx, dword ptr [eax + 0x8]
        push ecx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [esi + 0x8]
        add esp, 0x8
        cmp eax, edi
        jz L_530e28
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x8], edi
    L_530e28:
        mov eax, dword ptr [esi + 0x4]
        cmp eax, edi
        jz L_530e3b
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [esi + 0x4], edi
    L_530e3b:
        mov eax, dword ptr [esi]
        cmp eax, edi
        jz L_5311e8
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [esi], edi
        jmp L_5311e8
    L_530e55:
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x18]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x1c]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x24]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x10]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        push 0x0
        push 0x0
        push 0x0
        mov dword ptr [esi + 0x24], ebx
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        push eax
        push 0x0
        lea edx, dword ptr [esp + 0x24]
        push 0x0
        lea eax, dword ptr [esp + 0x30]
        push edx
        push eax
        push 0x41200000
        push 0x0
        call dword ptr [table_560990_entry]
        mov ecx, dword ptr [eax + 0x10]
        add esp, 0x4
        push ecx
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [esi], eax
        mov edx, dword ptr [ebx + 0x2c]
        push edx
        push 0x0
        push 0x531220
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        push 0x1
        push 0x0
        push 0x1
        push ebx
        mov dword ptr [esi + 0x4], eax
        call dword ptr [timer_add_537610]
        add esp, 0x48
        mov dword ptr [esi + 0x8], eax
        call dword ptr [global_5b7ff8_get]
        mov eax, dword ptr [eax + 0x10]
        push 0x1
        mov edi, dword ptr [eax + 0x8]
        push edi
        call dword ptr [obj_set_flag4_list_4056a0]
        push 0x1
        push edi
        call dword ptr [input_dispatch_82f_all_4055b0]
        push ebx
        push edi
        call dword ptr [node_reparent_list_405710]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fild dword ptr [edi + 0x8]
        fmul dword ptr ds:[0x55c308]
        fsubp st(1), st
        fstp dword ptr [esi + 0x1c]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fild dword ptr [edi + 0xc]
        mov edx, dword ptr [esi + 0x1c]
        fmul dword ptr ds:[0x55c308]
        fsubp st(1), st
        fst dword ptr [esp + 0x44]
        mov ecx, dword ptr [esp + 0x44]
        fstp dword ptr [esi + 0x20]
        push ecx
        push edx
        push edi
        call dword ptr [rect_update_all_405600]
        push 0x3fe66666
        push edi
        call dword ptr [list_set_obj_48_405670]
        add esp, 0x2c
        push 0x0
        push 0xa
        push edi
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [obj_set_flag4_4056e0]
        add esp, 0x8
        call dword ptr [global_5b7e90_field_77c_4f2580]
        test eax, eax
        jle L_530fd2
        push 0x1
        push 0xa
        push edi
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [obj_set_flag4_4056e0]
        add esp, 0x8
    L_530fd2:
        push ebx
        call dword ptr [send_15_479fc0]
        push 0x3f99999a
        push 0x3f333333
        push 0x0
        push 0x0
        push ebx
        mov dword ptr [esi + 0x10], eax
        call dword ptr [input_dispatch_1014_p4_404210]
        push 0x0
        call dword ptr [input_dispatch_14_479fe0]
        push 0x0
        mov dword ptr [esi + 0x14], eax
        call dword ptr [swap_5b1eb0_resort_47a560]
        mov dword ptr [esi + 0x18], eax
        mov eax, dword ptr [esp + 0x58]
        add esp, 0x20
        mov dword ptr [esi + 0x28], eax
        sub eax, 0x2
        jz L_531057
        dec eax
        jnz L_5310f8
        push 0x1d0
        call dword ptr [locale_get_string]
        add esp, 0x4
        mov dword ptr [esi + 0x2c], eax
        lea ebp, dword ptr [esi + 0x30]
        push 0x7d0
        push 0x1d3
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        push ebp
        call dword ptr [strncpy_crt]
        add esp, 0xc
        call dword ptr [global_5b7e90_field_77c_4f2580]
        test eax, eax
        jle L_5310f4
        jmp L_53109f
    L_531057:
        push 0x1d1
        call dword ptr [locale_get_string]
        add esp, 0x4
        mov dword ptr [esi + 0x2c], eax
        call dword ptr [global_5b7e90_field_780_4f2630]
        test eax, eax
        lea ebp, dword ptr [esi + 0x30]
        push 0x7d0
        jz L_53107f
        call dword ptr [global_5b7e90_field_780_4f2630]
        jmp L_53108c
    L_53107f:
        push 0x1d4
        call dword ptr [locale_get_string]
        add esp, 0x4
    L_53108c:
        push eax
        push ebp
        call dword ptr [strncpy_crt]
        add esp, 0xc
        call dword ptr [global_5b7e90_field_77c_4f2580]
        test eax, eax
        jle L_5310f4
    L_53109f:
        mov edi, 0x58d174
        or ecx, 0xffffffff
        xor eax, eax
        push 0x7d0
        repne scasb
        not ecx
        sub edi, ecx
        mov esi, edi
        mov edx, ecx
        mov edi, ebp
        or ecx, 0xffffffff
        repne scasb
        mov ecx, edx
        dec edi
        shr ecx, 0x2
        rep movsd
        mov ecx, edx
        and ecx, 0x3
        rep movsb
        call dword ptr [global_5b7e90_field_77c_4f2580]
        push eax
        push 0x1d2
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [va_format]
        add esp, 0x8
        push eax
        push ebp
        call dword ptr [strncat_crt]
        add esp, 0xc
    L_5310f4:
        mov ebp, dword ptr [esp + 0x34]
    L_5310f8:
        push 0x0
        call dword ptr [set_input_locked_52cfe0]
        push 0x1
        call dword ptr [swap_5b1cd4_47a540]
        push 0x1
        call dword ptr [unk_5b18a8_set]
        mov eax, dword ptr [ebx + 0x14]
        push eax
        call dword ptr [receivers_block_538320]
        push ebx
        call dword ptr [receiver_unblock]
        add esp, 0x14
        call dword ptr [frame_stats_warmup]
        jmp L_5311e8
    L_531129:
        cmp ebp, 0x8
        jnz L_5311e8
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0xc]
        fstp dword ptr [esi + 0xc]
        jmp L_5311e8
    L_531142:
        cmp ebp, 0x82e
        ja L_5311ce
        jz L_5311b1
        mov eax, ebp
        sub eax, 0x822
        jz L_5311e8
        dec eax
        jnz L_5311e8
        mov ecx, dword ptr [esp + 0x38]
        mov eax, dword ptr [ecx + 0x10]
        sub eax, 0x9
        jz L_5311a4
        dec eax
        jz L_531185
        dec eax
        jnz L_5311e8
        mov edx, dword ptr [esi + 0x28]
        push edx
        push esi
        call dword ptr [obj24_unblock_and_queue_531390]
        add esp, 0x8
        jmp L_5311e8
    L_531185:
        inc dword ptr ds:[0x5cee08]
        call dword ptr [global_5b7e90_field_77c_4f2580]
        dec eax
        push eax
        call dword ptr [global_5b7e90_set77c]
        push 0x5
        push esi
        call dword ptr [obj24_unblock_and_queue_531390]
        add esp, 0xc
        jmp L_5311e8
    L_5311a4:
        push 0x4
        push esi
        call dword ptr [obj24_unblock_and_queue_531390]
        add esp, 0x8
        jmp L_5311e8
    L_5311b1:
        mov eax, dword ptr [esp + 0x38]
        mov ecx, dword ptr [eax + 0x10]
        push ecx
        push 0x1ec
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
        jmp L_5311e8
    L_5311ce:
        cmp ebp, 0x1016
        jnz L_5311e8
        push 0x0
        push 0x2
        push 0x0
        push 0x0
        push 0x0
        call dword ptr [input_dispatch_1014_4041a0]
        add esp, 0x14
    L_5311e8:
        mov eax, dword ptr [esp + 0x38]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x48]
        mov edx, esp
        mov dword ptr [edx], ebp
        mov dword ptr [edx + 0x4], eax
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x3c]
        push edx
        push ebx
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
RE_HOOK(0x530d80, fn_530d80, "83 ec 18 53 8b 5c 24 20");
