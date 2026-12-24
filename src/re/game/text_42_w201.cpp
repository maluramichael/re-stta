// Nachbauten aus dem Adressbereich 0x420000 bis 0x42ffff (Welle 20, Paket 1, große Funktionen), Beleg ghidra/dump.py
// <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

// Original code in the player's exe (RST-4031).
namespace {
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);
auto* const yaw_sincos_set_420980 = re::orig<void* __cdecl(void*, void*)>(0x420980);
auto* const unit_state_sound_421ec0 = re::orig<int __cdecl(void*, int)>(0x421ec0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
}  // namespace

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
auto* const spw_list_set_fields_5404a0 =
    re::orig<int __cdecl(uint8_t* p, uint32_t* list, uint32_t a, uint32_t b, int d, int f)>(0x5404a0);
auto* const spw_set_slot_speed = re::orig<int __cdecl(void*, uint32_t, float)>(0x540300);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
}  // namespace
