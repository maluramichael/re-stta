// Nachbauten aus dem Adressbereich 0x4e0000 bis 0x4effff (Welle 18, große Funktionen), Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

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
auto* const vec4_normalize_53cd80 = re::orig<void __cdecl(float*)>(0x53cd80);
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

// Zustand 8, Nachricht 0x10: Zeit +0x40 weiterzählen (über 0x55c354 auf 0), Helligkeit 1 - t * 0x55c738 auf
// [0x55c324, 0x55c30c] begrenzt an draw_quad_4eca50. Vergleiche wie im Original auf dem ungerundeten ST0.
__declspec(naked) void __cdecl c1m1d_fade_step(void*) {
    __asm {
        push esi
        push ecx
        mov esi, [esp + 0xc]
        mov eax, 0x533f00
        call eax
        fadd dword ptr [esi + 0x40]
        fst dword ptr [esi + 0x40]
        mov eax, 0x55c354
        fcomp dword ptr [eax]
        fnstsw ax
        test ah, 0x41
        jnz l1
        mov dword ptr [esi + 0x40], 0
    l1:
        fld dword ptr [esi + 0x40]
        mov eax, 0x55c738
        fmul dword ptr [eax]
        mov eax, 0x55c30c
        fsubr dword ptr [eax]
        fst dword ptr [esp]
        mov eax, 0x55c324
        fcomp dword ptr [eax]
        fnstsw ax
        test ah, 1
        jz l2
        mov dword ptr [esp], 0
        jmp l3
    l2:
        fld dword ptr [esp]
        mov eax, 0x55c30c
        fcomp dword ptr [eax]
        fnstsw ax
        test ah, 0x41
        jnz l3
        mov dword ptr [esp], 0x3f800000
    l3:
        mov eax, 0x4eca50
        call eax
        pop ecx
        pop esi
        ret
    }
}
}  // namespace

// Missionsskript C1M1D: Nachrichten-Handler (Eintrag 0x08 der Skripttabelle, Zustand 0x74 Byte bei *(ctx+0x2c)+8).
// 1 Create, 2 Destroy, 8 je Bild, 0x10 Ausblenden, 0x1717 Dialogende; danach immer 0x538140 (außer 0x913: 1).
// FUNCTION: STTA 0x4eb210
int __cdecl c1m1d_mission_handler_4eb210(void* ctx, int a2, uint32_t msg, uint32_t a4, int a5) {
    uint8_t* const s = at<uint8_t*>(at<void*>(ctx, 0x2c), 8);
    uint32_t& flags = at<uint32_t>(s, 0);
    if (msg > 0x91a) {
        if (msg > 0xc13) {
            if (msg == 0x1413) {
                bt_log(str(0x57c118), a4, a5);
            } else if (msg == 0x1717) {
                bt_log(str(0x57c5c0), a5, a4);
                if (global_5b7e84_get()) {
                    auto plain = [&](uint32_t text, uint32_t extra) {
                        bt_log(str(text));
                        flags |= extra | 2;
                        at<uint32_t>(s, 0x3c) = 0;
                        at<uint32_t>(s, 0x54) = 0;
                    };
                    auto advance = [&](uint32_t text) {
                        bt_log(str(text));
                        advance_state_44_4ec9d0(s);
                        flags |= 2;
                        at<uint32_t>(s, 0x3c) = 0;
                        at<uint32_t>(s, 0x54) = 0;
                    };
                    switch (a4) {
                        case 0x57bf10:
                            bt_log(str(0x57c594));
                            camera_control_end_4f1bc0();
                            at<uint32_t>(s, 0x44) = 2;
                            flags |= 2;
                            at<uint32_t>(s, 0x3c) = 0;
                            at<uint32_t>(s, 0x54) = 0;
                            break;
                        case 0x57bf28:
                            plain(0x57c554, 0x200000);
                            break;
                        case 0x57bf40:
                            advance(0x57c524);
                            break;
                        case 0x57bf58:
                            plain(0x57c4cc, 0x200000);
                            break;
                        case 0x57bf70:
                            advance(0x57c49c);
                            break;
                        case 0x57bf88:
                            plain(0x57c454, 0x200000);
                            break;
                        case 0x57bfa0:
                            plain(0x57c3f4, 0x200000);
                            break;
                        case 0x57bfb8:
                            advance(0x57c3c0);
                            break;
                        case 0x57bfd0:
                            plain(0x57c350, 0x200000);
                            break;
                        case 0x57bfe8:
                            advance(0x57c31c);
                            break;
                        case 0x57c000:
                            plain(0x57c2d4, 0x200000);
                            break;
                        case 0x57c018:
                            plain(0x57c284, 0x200000);
                            break;
                        case 0x57c030:
                            plain(0x57c228, 0x200000);
                            break;
                        case 0x57c060:
                            plain(0x57c1b4, 0);
                            break;
                        case 0x57c078:
                            plain(0x57c180, 0);
                            break;
                        case 0x57c048:
                            bt_log(str(0x57c1e4));
                            if (!(flags & 0x10000000)) c1m1d_event_4ebe80(ctx, s, 0x10000000);
                            flags |= 2;
                            at<uint32_t>(s, 0x54) = 0;
                            break;
                        case 0x57c090:
                            bt_log(str(0x57c148));
                            flags |= 0x20000000;
                            c1m1d_halt_mission_4ecbd0(s);
                            flags |= 2;
                            at<uint32_t>(s, 0x54) = 0;
                            break;
                        default:
                            flags |= 2;
                            at<uint32_t>(s, 0x54) = 0;
                            break;
                    }
                }
            }
        } else if (msg == 0xc13) {
            bt_log(str(0x57c604), a4, a5);
        } else if (msg == 0x927) {
            bt_log(str(0x57c644), a4);
        } else if (msg == 0x931) {
            bt_log(str(0x57c664), a4);
        } else if (msg == 0x939) {
            bt_log(str(0x57c684));
            clear_state_bits_4ecb50(ctx, s);
        }
    } else if (msg == 0x91a) {
        bt_log(str(0x57c698), a4);
    } else if (msg > 0x10) {
        if (msg == 0x913) return 1;
        if (msg == 0x915) bt_log(str(0x57c6c0));
    } else if (msg == 0x10) {
        if (at<int>(s, 0x44) == 8) c1m1d_fade_step(s);
    } else if (msg == 1) {
        bt_log(str(0x57c6f4));
        memset(s, 0, 0x1d * 4);
        int* rz = reinterpret_cast<int*>(foreach_result_488110(g_node_5d20fc, str(0x56ddcc)));
        if (rz) {
            at<int>(s, 0x2c) = rz[4];
            at<int>(s, 0x30) = rz[5];
            at<int>(s, 0x34) = rz[6];
        }
        at<int>(s, 0x58) = -1;
        vec4_normalize_53cd80(reinterpret_cast<float*>(0x57c108));
        sound_init_block_4f4f40(sound_buffer_get());
        sound_table_597c80_by_mask_4f4550(0x20000000);
        at<int>(s, 0x38) = timer_add_537610(ctx, 1, 0, 1);
        at<void*>(s, 0x70) = node_acquire_491fa0(global_5b7f1c_get(), reinterpret_cast<int>(ctx), nullptr, 1, 1);
        at<int>(s, 0xc) = 0;
        at<int>(s, 4) = 0;
        at<int>(s, 0x10) = 0;
        at<int>(s, 8) = 0;
        bt_log(str(0x57c6d8));
        sound_stream_close_then_play_field_74_4f2330();
        frame_stats_warmup();
        log_create_units(s);
        c1m1d_find_special_units_4ec3b0(s);
        c1m1d_init_event_icons(s);
        field50_reset_4ec450(s);
        owner_flag28_bit7_4adea0(0);
        owner_flag28_bit8_4aded0(0);
        dispatch_737_d15_4ae0e0(0);
        dispatch_738_then_723_4ae120(0);
        dispatch_739_then_723_4ae140(0);
        owner_flag80000_set_4ae340(1);
    } else if (msg == 2) {
        bt_log(str(0x57c704));
        if (at<int>(s, 0x58) != -1) sample_stop_4f4c70(at<int>(s, 0x58));
        sample_free_by_mask_4f4590(0x20000000);
        sound_stream_close_all_4f5230();
        for (int i = 0; i < 2; ++i) {
            void*& e = at<void*>(s, 4 + i * 4);
            if (e) {
                free_entries_and_self_51b960(e);
                e = nullptr;
            }
        }
        if (at<int>(s, 0x4c) != -1) list_remove_by_key_494b10(at<int>(s, 0x4c));
        if (at<int>(s, 0x50) != -1) list_delete_by_key_4f9c20(at<int>(s, 0x50));
        if (at<void*>(s, 0x70)) node_release_492030(at<void*>(s, 0x70));
        if (at<void*>(s, 0x38)) {
            timer_delete(at<void*>(s, 0x38));
            at<int>(s, 0x38) = 0;
        }
    } else if (msg == 8) {
        c1m1d_add_frame_time(&at<float>(s, 0x3c));
        if ((flags & 2) && c1m1d_add_frame_time_gt(&at<float>(s, 0x54), &re::global<const float>(0x55c358))) {
            bt_log(str(0x57c714));
            const uint32_t f = flags & ~3u;
            at<int>(s, 0x54) = 0;
            flags = f;
        }
        c1m1d_update_4eb8a0(ctx, s);
        const uint32_t f = flags;
        if (f & 0x20000000) {
            flags = f & 0xdfffffff;
            input_dispatch(global_5b7e88_get(), 0x924, 2, 0);
        }
    }
    return message_on_2_release_notify_538140(ctx, a2, msg, a4, a5);
}
RE_HOOK(0x4eb210, c1m1d_mission_handler_4eb210, "53 8b 5c 24 08 55 8b 6c 24 14");
