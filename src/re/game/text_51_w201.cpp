// Nachbauten aus dem Adressbereich 0x510000 bis 0x51ffff (Welle 20, Paket 6, große Funktionen als naked asm),
// Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

// Original code in the player's exe (RST-4031).
namespace {
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const fpu_atan2 = re::orig<double __cdecl(float, float)>(0x53c590);
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
}  // namespace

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
auto* const table_entry_by_name_51bb70 = re::orig<char* __cdecl(uint8_t*, const char*)>(0x51bb70);
auto* const global_5b7ecc_get = re::orig<int __cdecl()>(0x4f0030);
auto* const global_5b1908_get = re::orig<int __cdecl()>(0x402d40);
auto* const text_lines_format_at_481a40 = re::orig<int __cdecl(int, int, const char*, int)>(0x481a40);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const stack_top_53c8f0 = re::orig<void* __cdecl(void*)>(0x53c8f0);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);  // Ergebnis in ST0
auto* const light_entry_add_53ed30 = re::orig<void* __cdecl(int, const uint32_t*, float, uint32_t, int, int)>(0x53ed30);
auto* const copy3_to_28_53f260 = re::orig<void* __cdecl(void*, const int*)>(0x53f260);
auto* const field70_set_reciprocal_53f2c0 = re::orig<void __cdecl(void*, float)>(0x53f2c0);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
}  // namespace
