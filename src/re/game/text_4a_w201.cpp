// Nachbauten aus dem Adressbereich 0x4a0000 bis 0x4affff (Welle 20, Paket 4, große Funktionen), Beleg ghidra/dump.py
// <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

// Original code in the player's exe (RST-4031).
namespace {
auto* const grid_visit_cells_4a6e40 = re::orig<void __cdecl(void* cb, void* ctx, int grid, void* self, const float* pos,
                                                            float radius, uint32_t want, uint32_t skip)>(0x4a6e40);
auto* const panel_slot_buttons_update_4ab6f0 =
    re::orig<void __cdecl(int /*a1*/, int /*a2*/, void* /*panel*/)>(0x4ab6f0);
}  // namespace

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
