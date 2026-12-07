// Nachbauten aus dem Adressbereich 0x4d0000 bis 0x4dffff (Paket w16_6: Missionsschritt C3M4), Beleg ghidra/dump.py
// <adresse>. Eigene Datei neben text_4d.cpp und text_4d_w151.cpp, damit parallele Pakete sich nicht berühren.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
const char* str(uint32_t addr) {
    return reinterpret_cast<const char*>(addr);
}
int to_i32(const void* p) {
    return static_cast<int>(reinterpret_cast<uintptr_t>(p));
}

auto* const bt_log = re::orig<int __cdecl(const char*, ...)>(0x531e00);
auto* const input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
auto* const global_5b7e88_get = re::orig<int __cdecl()>(0x4effd0);
auto* const set_flag1_send_1713_4e8340 = re::orig<uint32_t* __cdecl(int, void*, int)>(0x4e8340);
auto* const dispatch_737_d15_4ae0e0 = re::orig<int __cdecl(int)>(0x4ae0e0);
auto* const dispatch_738_then_723_4ae120 = re::orig<int __cdecl(int)>(0x4ae120);
auto* const dispatch_739_then_723_4ae140 = re::orig<int __cdecl(int)>(0x4ae140);
auto* const table_instance_new_1f_51ba50 = re::orig<uint8_t* __cdecl(int, int, int)>(0x51ba50);
auto* const unit_dispatch_226_41c_4de710 = re::orig<int __cdecl(void*, int)>(0x4de710);
auto* const c3m4_assign_slots_4df590 = re::orig<int __cdecl(void*, int)>(0x4df590);
auto* const list_clear_flag1_5b7edc_494ad0 = re::orig<void* __cdecl(int)>(0x494ad0);
auto* const list_set_flag1_5b7edc_494a90 = re::orig<void* __cdecl(int)>(0x494a90);
auto* const list_entry_clear_flag20_4f9c90 = re::orig<int __cdecl(int)>(0x4f9c90);
auto* const list_entry_set_flag20_4f9c70 = re::orig<int __cdecl(int)>(0x4f9c70);
auto* const list_entry_set_flag200_4f9cb0 = re::orig<int __cdecl(int, int)>(0x4f9cb0);
auto* const release_npc_140_168_4dfd30 = re::orig<int __cdecl(void*)>(0x4dfd30);
auto* const list_clear_flag1_slots_98_4de7a0 = re::orig<int __cdecl(void*)>(0x4de7a0);
auto* const c3m4_start_consort_battle_4df120 = re::orig<int __cdecl(void*)>(0x4df120);
auto* const sound_stream_close_then_play_field_74_4f2330 = re::orig<int __cdecl()>(0x4f2330);
auto* const sound_stream_close_then_play_8_4f2350 = re::orig<int __cdecl()>(0x4f2350);
}  // namespace

// Missionsschritt C3M4: Ereignis code (Bitwert) auslösen, Bit in +0 merken, danach +0x60 = 0 (außer bei 0x4000).
// Sprungtabelle 0x4de15c mit Bytetabelle 0x4de174 (Index code-4) für 4, 8, 0x10, 0x20, 0x80, dazu Vergleiche für 0x200,
// 0x400, 0x4000, 0x10000, 0x20000, 0x2000000. Rückgabe wie EAX: Ergebnis des letzten Aufrufs; bei unbekanntem code
// code-4 (code < 0x200) bzw. code.
// FUNCTION: STTA 0x4dde50
int __cdecl fn_4dde50(int a, void* p, int code) {
    uint32_t& flags = at<uint32_t>(p, 0);
    int r;
    switch (static_cast<uint32_t>(code)) {
        case 4:
            bt_log(str(0x5788f0));
            flags |= 4;
            bt_log(str(0x5788d4));
            r = sound_stream_close_then_play_field_74_4f2330();
            break;
        case 8:
            bt_log(str(0x5788b8));
            flags |= 8;
            r = to_i32(set_flag1_send_1713_4e8340(a, p, 0x578130));
            break;
        case 0x10:
            bt_log(str(0x57889c));
            flags |= 0x10;
            set_flag1_send_1713_4e8340(a, p, 0x578148);
            dispatch_737_d15_4ae0e0(1);
            dispatch_738_then_723_4ae120(1);
            r = dispatch_739_then_723_4ae140(1);
            break;
        case 0x20:
            bt_log(str(0x578868));
            flags |= 0x20;
            r = to_i32(table_instance_new_1f_51ba50(at(p, 0xc), 0, 0));
            at(p, 0x1c) = r;
            break;
        case 0x80:
            bt_log(str(0x578848));
            flags |= 0x80;
            unit_dispatch_226_41c_4de710(p, 1);
            r = c3m4_assign_slots_4df590(p, 1);
            break;
        case 0x200:
            bt_log(str(0x57882c));
            flags |= 0x200;
            set_flag1_send_1713_4e8340(a, p, 0x578190);
            list_clear_flag1_5b7edc_494ad0(at(p, 0x90));
            list_entry_clear_flag20_4f9c90(at(p, 0xb8));
            r = release_npc_140_168_4dfd30(p);
            break;
        case 0x400:
            bt_log(str(0x5787f4));
            flags |= 0x400;
            set_flag1_send_1713_4e8340(a, p, 0x578160);
            list_clear_flag1_slots_98_4de7a0(p);
            r = c3m4_start_consort_battle_4df120(p);
            break;
        case 0x4000:
            bt_log(str(0x578810));
            flags |= 0x4000;
            list_set_flag1_5b7edc_494a90(at(p, 0x94));
            list_entry_set_flag20_4f9c70(at(p, 0xbc));
            return list_entry_set_flag200_4f9cb0(at(p, 0xbc), 1);
        case 0x10000:
            bt_log(str(0x5787d8));
            flags |= 0x10000;
            set_flag1_send_1713_4e8340(a, p, 0x578178);
            list_clear_flag1_5b7edc_494ad0(at(p, 0x94));
            r = list_entry_clear_flag20_4f9c90(at(p, 0xbc));
            break;
        case 0x20000:
            bt_log(str(0x5787a4));
            flags |= 0x20000;
            at(p, 0x24) = to_i32(table_instance_new_1f_51ba50(at(p, 0x14), 0, 0));
            bt_log(str(0x578788));
            r = sound_stream_close_then_play_8_4f2350();
            break;
        case 0x2000000:
            bt_log(str(0x5787bc));
            flags |= 0x2000000;
            r = input_dispatch(global_5b7e88_get(), 0x924, 1, 5);
            at(p, 0x84) = 6;
            break;
        default:
            return static_cast<uint32_t>(code) < 0x200 ? code - 4 : code;
    }
    at(p, 0x60) = 0;
    return r;
}
RE_HOOK(0x4dde50, fn_4dde50, "8b 44 24 0c 56 3d 00 02 00 00");
