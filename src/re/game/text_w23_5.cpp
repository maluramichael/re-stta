// Nachbauten der Rückrufe aus Welle 23, Paket 5 (Funktionen, die Ghidra nur als Direktwert kannte: Nachrichtenempfänger
// von Tabelleneinträgen und Zeichenrückrufe), Beleg ghidra/dump.py <adresse>.
// Alle als naked asm 1:1 aus dem Listing, je Funktion mit verify2/flow/calls geprüft.
#include "re.h"

#include <windows.h>

#include <cstdint>

// Original code in the player's exe (RST-4031).
namespace {
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const quad_submit_scaled_53abe0 =
    re::orig<int __cdecl(void*, void*, float, float, uint32_t, uint32_t, float, float)>(0x53abe0);
}  // namespace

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
auto* const list58_call_53a780_53b030 = re::orig<int __cdecl(void*, uint8_t*, float, float, uint32_t)>(0x53b030);
auto* const list58_call_53ad60_scaled_53b090 =
    re::orig<int __cdecl(void* a, uint8_t* b, float x, float y, uint32_t e, float sx, float sy)>(0x53b090);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const list_push_back = re::orig<int __cdecl(void*, void*)>(0x53c0e0);
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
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
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
}  // namespace
