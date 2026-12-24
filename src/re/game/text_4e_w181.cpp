// Nachbauten aus dem Adressbereich 0x4e0000 bis 0x4effff (Welle 18, große Funktionen), Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

// Original code in the player's exe (RST-4031).
namespace {
auto* const vec4_normalize_53cd80 = re::orig<void __cdecl(float*)>(0x53cd80);
}  // namespace

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

const char* str(uint32_t addr) {
    return reinterpret_cast<const char*>(static_cast<uintptr_t>(addr));
}

auto* const bt_log = re::orig<int __cdecl(const char*, ...)>(0x531e00);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int)>(0x538140);
auto* const c1m1d_update_4eb8a0 = re::orig<int __cdecl(void*, void*)>(0x4eb8a0);
auto* const c1m1d_event_4ebe80 = re::orig<int __cdecl(void*, void*, int)>(0x4ebe80);
auto* const global_5b7e88_get = re::orig<int __cdecl()>(0x4effd0);
auto* const input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
auto* const sample_stop_4f4c70 = re::orig<void __cdecl(int)>(0x4f4c70);
auto* const sample_free_by_mask_4f4590 = re::orig<void __cdecl(uint32_t)>(0x4f4590);
auto* const sound_stream_close_all_4f5230 = re::orig<void __cdecl()>(0x4f5230);
auto* const free_entries_and_self_51b960 = re::orig<int __cdecl(void*)>(0x51b960);
auto* const list_remove_by_key_494b10 = re::orig<int __cdecl(int)>(0x494b10);
auto* const list_delete_by_key_4f9c20 = re::orig<int __cdecl(int)>(0x4f9c20);
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const timer_delete = re::orig<int __cdecl(void*)>(0x537560);
auto* const foreach_result_488110 = re::orig<int __cdecl(void*, const char*)>(0x488110);
auto* const sound_buffer_get = re::orig<int __cdecl()>(0x4f4f20);
auto* const sound_init_block_4f4f40 = re::orig<int* __cdecl(int)>(0x4f4f40);
auto* const sound_table_597c80_by_mask_4f4550 = re::orig<int __cdecl(uint32_t)>(0x4f4550);
auto* const timer_add_537610 = re::orig<int __cdecl(void*, int, int, int)>(0x537610);
auto* const global_5b7f1c_get = re::orig<int __cdecl()>(0x4f00b0);
auto* const node_acquire_491fa0 =
    re::orig<void* __cdecl(int list, int a2, int* counter, int a4, uint32_t flags)>(0x491fa0);
auto* const sound_stream_close_then_play_field_74_4f2330 = re::orig<int __cdecl()>(0x4f2330);
auto* const frame_stats_warmup = re::orig<void __cdecl()>(0x533f50);
auto* const log_create_units = re::orig<void __cdecl(void*)>(0x4ec3a0);
auto* const c1m1d_find_special_units_4ec3b0 = re::orig<int __cdecl(void*)>(0x4ec3b0);
auto* const c1m1d_init_event_icons = re::orig<void* __cdecl(void*)>(0x4ec430);
auto* const field50_reset_4ec450 = re::orig<void* __cdecl(void*)>(0x4ec450);
auto* const owner_flag28_bit7_4adea0 = re::orig<int __cdecl(int)>(0x4adea0);
auto* const owner_flag28_bit8_4aded0 = re::orig<int __cdecl(int)>(0x4aded0);
auto* const dispatch_737_d15_4ae0e0 = re::orig<int __cdecl(int)>(0x4ae0e0);
auto* const dispatch_738_then_723_4ae120 = re::orig<int __cdecl(int)>(0x4ae120);
auto* const dispatch_739_then_723_4ae140 = re::orig<int __cdecl(int)>(0x4ae140);
auto* const owner_flag80000_set_4ae340 = re::orig<int __cdecl(int)>(0x4ae340);
auto* const clear_state_bits_4ecb50 = re::orig<int __cdecl(void*, void*)>(0x4ecb50);
auto* const global_5b7e84_get = re::orig<int __cdecl()>(0x4f3a30);
auto* const camera_control_end_4f1bc0 = re::orig<int __cdecl()>(0x4f1bc0);
auto* const advance_state_44_4ec9d0 = re::orig<void* __cdecl(void*)>(0x4ec9d0);
auto* const c1m1d_halt_mission_4ecbd0 = re::orig<void* __cdecl(void*)>(0x4ecbd0);
void*& g_node_5d20fc = re::global<void*>(0x5d20fc);

// *p += frame_seconds_get(), x87 wie im Original.
__declspec(naked) void __cdecl c1m1d_add_frame_time(float*) {
    __asm {
        mov eax, 0x533f00
        call eax
        mov eax, [esp + 4]
        fadd dword ptr [eax]
        fstp dword ptr [eax]
        ret
    }
}

// *p += frame_seconds_get(); 1, wenn die ungerundete Summe > *limit ist (NaN: 0), x87 wie im Original.
__declspec(naked) int __cdecl c1m1d_add_frame_time_gt(float*, const float*) {
    __asm {
        mov eax, 0x533f00
        call eax
        mov eax, [esp + 4]
        fadd dword ptr [eax]
        fst dword ptr [eax]
        mov eax, [esp + 8]
        fcomp dword ptr [eax]
        fnstsw ax
        test ah, 0x41
        jnz lbl_no
        mov eax, 1
        ret
    lbl_no:
        xor eax, eax
        ret
    }
}

}  // namespace
