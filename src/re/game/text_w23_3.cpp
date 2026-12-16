// Nachbauten aus Welle 23, Paket 3: Rückrufe, die nur als Direktwert vorkommen (Nachrichtenfunktionen von
// Tabelleneinträgen, Raster-, Listen-, Ereignis- und Zeichenrückrufe), Beleg ghidra/dump.py <adresse>. Drei
// Nachrichtenfunktionen (0x501d10, 0x501ec0, 0x508520) in C++ wie ihre Geschwister in text_50.cpp, der Rest als naked
// asm 1:1 aus der Disassembly (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur
// DS-Präfix, Aufrufe über re::orig-Zeiger, Sprunglängen, Sprungtabellen als cmp/je-Kette). Grund für asm: x87-Werte
// bleiben zwischen den Befehlen im Register, Sprungtabellen, Aufrufe über Funktionszeiger mit EAX beim RET als
// Ergebnis. Direktwerte mit Codeadressen (push 0x41b480, Bytetabelle 0x42e6d8) bleiben Exe-Adressen.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include "switch_tables.h"

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

auto* const locale_get_string = re::orig<const char* __cdecl(int)>(0x401730);
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
auto* const global_5b1910_get = re::orig<int __cdecl()>(0x402da0);
auto* const input_dispatch_833_all_4054b0 = re::orig<int __cdecl(void*, void*, void*)>(0x4054b0);
auto* const id_in_set_41f9f0 = re::orig<int __cdecl(int)>(0x41f9f0);
auto* const entity_create_7b_41fc80 = re::orig<int __cdecl(int, void*)>(0x41fc80);
auto* const table_entry_at_423040 = re::orig<int __cdecl(void*, int)>(0x423040);
auto* const reset_state_424f30 = re::orig<int __cdecl(void*)>(0x424f30);
auto* const send_235_42df10 = re::orig<int __cdecl(void*, int, int, int, int)>(0x42df10);
auto* const gib_blood_spawn_42e760 = re::orig<void __cdecl(void*, const float*, int, int, int)>(0x42e760);
auto* const effect_entry_spawn_42eae0 = re::orig<void* __cdecl(int, void*)>(0x42eae0);
auto* const gib_fire_part_create_42eb90 = re::orig<void __cdecl(void*, void*, float)>(0x42eb90);
auto* const gib_sprite_spawn_42ef10 = re::orig<void __cdecl(void*, const float*, int, float, int)>(0x42ef10);
auto* const entry_fade_42f2b0 = re::orig<void __cdecl(void*)>(0x42f2b0);
auto* const state_toggle_f8_433d10 = re::orig<void __cdecl(void* p)>(0x433d10);
auto* const state_8_random_advance_433de0 = re::orig<int __cdecl(void*)>(0x433de0);
auto* const state_24_random_advance_433ee0 = re::orig<void __cdecl(void*)>(0x433ee0);
auto* const ballistic_launch_434680 = re::orig<void __cdecl(void*)>(0x434680);
auto* const copy_vec_434960 = re::orig<void* __cdecl(void* obj)>(0x434960);
auto* const rotate_and_notify_4349b0 = re::orig<void __cdecl(void*, float)>(0x4349b0);
auto* const candidate_valid_43e5d0 = re::orig<int __cdecl(void*, void*, int)>(0x43e5d0);
auto* const offer_target_clear_43ea10 = re::orig<int __cdecl(void*)>(0x43ea10);
auto* const flags58_clear_43ea80 = re::orig<void* __cdecl(void* p)>(0x43ea80);
auto* const spw_reset_164_44fa80 = re::orig<int __cdecl(void*)>(0x44fa80);
auto* const prog0_setup_48ec20 = re::orig<int __cdecl(int)>(0x48ec20);
auto* const generic_flame_emit_48f550 = re::orig<int __cdecl(uint8_t*, const float*, const float*, int)>(0x48f550);
auto* const generic_flame_on_message_48f8b0 = re::orig<int __cdecl(uint8_t*, int, uint32_t, uint8_t*, int)>(0x48f8b0);
auto* const send_122_49ab00 = re::orig<int __cdecl()>(0x49ab00);
auto* const send_11a_49ad60 = re::orig<uint8_t* __cdecl(int)>(0x49ad60);
auto* const fn_4a5280 =
    re::orig<int __cdecl(uint8_t*, uint8_t*, float, const float*, const float*, const int*)>(0x4a5280);
auto* const float_pair_step_4a5660 = re::orig<void __cdecl(void*, const float*, int)>(0x4a5660);
auto* const fn_4a59c0 =
    re::orig<int __cdecl(const float*, const float*, float, float*, float*, int, int, int)>(0x4a59c0);
auto* const dispatch_723_if_marked_4a7270 = re::orig<int __cdecl()>(0x4a7270);
auto* const renderer_view_reset_4aebb0 = re::orig<int __cdecl(int, void*, int)>(0x4aebb0);
auto* const entry_kind_check_4aeca0 = re::orig<int __cdecl(void*)>(0x4aeca0);
auto* const best_slot_le6_4affd0 = re::orig<int __cdecl(void*)>(0x4affd0);
auto* const table_592488_entry = re::orig<void* __cdecl(int)>(0x4b0040);
auto* const send_cmd_35fff_4cdac0 = re::orig<int __cdecl(void*, void*)>(0x4cdac0);
auto* const global_5b7ec8_get = re::orig<int __cdecl()>(0x4edae0);
auto* const global_5b7e88_get = re::orig<int __cdecl()>(0x4effd0);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const global_5b7ff0_get = re::orig<int __cdecl()>(0x4f00c0);
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const global_5b7ff8_get = re::orig<int __cdecl()>(0x4f0ca0);
auto* const global_5b7ffc_get = re::orig<int __cdecl()>(0x4f0cb0);
auto* const node_foreach_others_set_flag31_4f15d0 = re::orig<int __cdecl(void*, int)>(0x4f15d0);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, int)>(0x4f4870);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const table_5bb148_float = re::orig<float __cdecl(int)>(0x4fec10);
auto* const table_entry_by_name_51bb70 = re::orig<char* __cdecl(uint8_t*, const char*)>(0x51bb70);
auto* const entries_resolve_type8_pairs_51ca70 = re::orig<int __cdecl(int, uint32_t, int)>(0x51ca70);
auto* const obj_inner_get_14_18_51cb40 = re::orig<int __cdecl(void*, int*, int*)>(0x51cb40);
auto* const send_35fff_table560990_7_51d490 = re::orig<int __cdecl(uint8_t*, uint8_t*)>(0x51d490);
auto* const send_35fff_table560990_0_52c2a0 = re::orig<int __cdecl(uint8_t*, uint8_t*)>(0x52c2a0);
auto* const bt_log = re::orig<int __cdecl(const char*, ...)>(0x531e00);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const system_get = re::orig<void* __cdecl(int)>(0x533fe0);
auto* const va_format = re::orig<const char* __cdecl(const char*, ...)>(0x533ff0);
auto* const profile_begin = re::orig<void __cdecl(void*, int)>(0x534a80);
auto* const profile_end = re::orig<void __cdecl(void*, int)>(0x534ab0);
auto* const timer_delete = re::orig<int __cdecl(void* timer)>(0x537560);
auto* const timer_add_537610 = re::orig<void* __cdecl(int, int, int*, int)>(0x537610);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, uint32_t, int, int)>(0x538140);
auto* const input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const string_draw_minus_scaled_width_5386e0 =
    re::orig<int __cdecl(uint32_t, int, const char*, uint32_t, uint32_t, uint32_t, uint32_t)>(0x5386e0);
auto* const string_draw_minus_scaled_width_shadow_5387f0 =
    re::orig<int __cdecl(uint32_t, int, const char*, uint32_t, uint32_t, uint32_t, uint32_t)>(0x5387f0);
auto* const string_draw_minus_width_shadow_538860 =
    re::orig<int __cdecl(uint32_t, int, const char*, uint32_t, uint32_t, uint32_t, uint32_t)>(0x538860);
auto* const text_draw_until_width_538c40 =
    re::orig<int __cdecl(void*, int*, int, int, float, int, float, int, float)>(0x538c40);
auto* const fields58_5c_set_538ee0 = re::orig<void* __cdecl(void*, int, int)>(0x538ee0);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(uint8_t*, uint8_t*, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const list_58_find_next_by_key_539f20 = re::orig<void* __cdecl(uint8_t*, void*, int)>(0x539f20);
auto* const quad_submit_53a900 = re::orig<int __cdecl(void*, void*, float, float, uint32_t, uint32_t)>(0x53a900);
auto* const list58_call_53a780_53b030 = re::orig<int __cdecl(void*, uint8_t*, float, float, uint32_t)>(0x53b030);
auto* const list_init = re::orig<int __cdecl(void*)>(0x53bf30);
auto* const list_free_all = re::orig<int __cdecl(void*)>(0x53bf50);
auto* const list_remove = re::orig<int __cdecl(void*)>(0x53c030);
auto* const list_push_front = re::orig<int __cdecl(void*, void*)>(0x53c0c0);
auto* const vec3_dist_sq_53c960 = re::orig<float __cdecl(const float*, const float*)>(0x53c960);
auto* const sqrt_guarded_53c9f0 = re::orig<float __cdecl(float)>(0x53c9f0);
auto* const vec3_normalize_53ca50 = re::orig<float __cdecl(float*)>(0x53ca50);
auto* const matrix_to_quat_53cc50 = re::orig<void __cdecl(const float*, float*)>(0x53cc50);
auto* const matrix3_matrix4_identity_53d720 = re::orig<void* __cdecl(uint32_t*)>(0x53d720);
auto* const objects_frustum_cull_540ce0 = re::orig<void __cdecl(uint8_t*, uint32_t)>(0x540ce0);
auto* const spw_find_named_child_then_541430_541a60 = re::orig<int __cdecl(uint8_t*, const char*, int, int)>(0x541a60);
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);  // Argument in ST0, Ergebnis in EDX:EAX
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const fn_54e710 = re::orig<void __cdecl()>(0x54e710);  // _chkstk: Größe in EAX
void*& g_node_5d20fc = re::global<void*>(0x5d20fc);
}  // namespace

// Nachrichtenempfänger C2M6SS4 (Zustand in (+0x2c)+8): 1 setzt Feld +4, löst die Tabelle 0x587df8 (2 Paare) auf, holt
// die Einheit aus +0x14 (0x51cb40, zweiter Wert nach +0x10) und hängt "Sgt Kursov" an sie (+0x90, Bits +0x40, Meldung
// 0x228); 2 löscht den Zustand mit Logzeile; 0xc13 meldet 0x27f an die Einheit und reiht Nachricht 2 ein. Danach weiter
// an 0x538140. Rückgabe wie EAX: dessen Ergebnis. Das Original legt den zweiten Wert (+0x18) von 0x51cb40 im
// Stapelplatz von a0 ab, hier lokal (0x51cb40 schreibt beide Werte immer).
// FUNCTION: STTA 0x501d10
int __cdecl c2m6_ss4_on_message_501d10(void* a0, int a1, uint32_t code, int a3, int a4) {
    int* const st = at<int*>(at<void*>(a0, 0x2c), 8);
    if (code == 0xc13) {
        if (uint8_t* u = send_11a_49ad60(st[4])) input_dispatch(at<int>(u, 0xcc), 0x27f, 0, 0);
        message_queue_add_norc_5381f0(reinterpret_cast<int>(a0), 2, 0, 0);
    } else if (code == 1) {
        st[1] = a3;
        entries_resolve_type8_pairs_51ca70(a3, 0x587df8, 2);
        st[4] = 0;
        int v14 = 0, v18 = 0;
        obj_inner_get_14_18_51cb40(at<void*>(a0, 0x14), &v14, &v18);
        st[4] = v18;
        if (uint8_t* u = send_11a_49ad60(v18)) {
            if (char* e = table_entry_by_name_51bb70(reinterpret_cast<uint8_t*>(st[1]),
                                                     reinterpret_cast<const char*>(0x587e30))) {
                at<uint8_t*>(e, 0x90) = u;
                at<uint32_t>(e, 0x40) = (at<uint32_t>(e, 0x40) & ~3u) | 4;
                input_dispatch(at<int>(u, 0xcc), 0x228, 1, 0);
            }
        }
    } else if (code == 2) {
        if (st[0] != 0) st[0] = 0;
        bt_log(reinterpret_cast<const char*>(0x587e3c));
    }
    return message_on_2_release_notify_538140(a0, a1, code, a3, a4);
}
RE_HOOK(0x501d10, c2m6_ss4_on_message_501d10, "51 53 8b 5c 24 0c 55");

// Nachrichtenempfänger C2M6SS5, wie 0x501d10 mit Feld +0xc statt +0x10, Tabelle 0x587e50 (3 Paare) und "Col Chaplin";
// zusätzlich 0xc14 mit Daten+0xc == 1: Meldung 0x93d an global_5b7ec8. Danach weiter an 0x538140, Rückgabe dessen
// Ergebnis.
// FUNCTION: STTA 0x501ec0
int __cdecl c2m6_ss5_on_message_501ec0(void* a0, int a1, uint32_t code, int a3, int a4) {
    int* const st = at<int*>(at<void*>(a0, 0x2c), 8);
    if (code > 0xc13) {
        if (code == 0xc14 && at<int>(reinterpret_cast<void*>(a4), 0xc) == 1)
            input_dispatch(global_5b7ec8_get(), 0x93d, 0, 0);
    } else if (code == 0xc13) {
        if (uint8_t* u = send_11a_49ad60(st[3])) input_dispatch(at<int>(u, 0xcc), 0x27f, 0, 0);
        message_queue_add_norc_5381f0(reinterpret_cast<int>(a0), 2, 0, 0);
    } else if (code == 1) {
        st[1] = a3;
        entries_resolve_type8_pairs_51ca70(a3, 0x587e50, 3);
        st[3] = 0;
        int v14 = 0, v18 = 0;
        obj_inner_get_14_18_51cb40(at<void*>(a0, 0x14), &v14, &v18);
        st[3] = v18;
        if (uint8_t* u = send_11a_49ad60(v18)) {
            if (char* e = table_entry_by_name_51bb70(reinterpret_cast<uint8_t*>(st[1]),
                                                     reinterpret_cast<const char*>(0x587ea0))) {
                at<uint8_t*>(e, 0x90) = u;
                at<uint32_t>(e, 0x40) = (at<uint32_t>(e, 0x40) & ~3u) | 4;
                input_dispatch(at<int>(u, 0xcc), 0x228, 1, 0);
            }
        }
    } else if (code == 2) {
        if (st[0] != 0) st[0] = 0;
        bt_log(reinterpret_cast<const char*>(0x587eac));
    }
    return message_on_2_release_notify_538140(a0, a1, code, a3, a4);
}
RE_HOOK(0x501ec0, c2m6_ss5_on_message_501ec0, "51 53 8b 5c 24 0c 55");

// Nachrichtenempfänger C2M7SS5 (Zustand in (+0x2c)+8): 1 setzt +8 = a3, +0xc = a4[0], löst die Tabelle 0x588e78 (2
// Paare) auf und legt die beiden Werte aus 0x51cb40 (Objekt +0x14) in +0x1c und +0x10 ab; 2 schreibt eine Logzeile;
// 0xc13 reiht Nachricht 2 ein; 0xc14 je nach a4[3]: 0 meldet 0x1c17 an die Einheit aus +0x1c und setzt Flag 31 an den
// Knoten "bNode" (0x4f15d0), 1 meldet 0x93d an global_5b7ec8; danach Logzeile "[%s]" mit a4[6]. Weiter an 0x538140,
// Rückgabe dessen Ergebnis. Das Original legt den ersten Wert von 0x51cb40 im Stapelplatz von a0 ab, hier lokal
// (0x51cb40 schreibt beide).
// FUNCTION: STTA 0x508520
int __cdecl c2m7_ss5_on_message_508520(void* a0, int a1, uint32_t code, int a3, int* a4) {
    int* const st = at<int*>(at<void*>(a0, 0x2c), 8);
    if (code > 0xc13) {
        if (code == 0xc14) {
            const int kind = a4[3];
            if (kind == 0) {
                if (uint8_t* u = send_11a_49ad60(st[7])) input_dispatch(at<int>(u, 0xcc), 0x1c17, 0, 0);
                node_foreach_others_set_flag31_4f15d0(g_node_5d20fc, 0x571830);
            } else if (kind == 1) {
                input_dispatch(global_5b7ec8_get(), 0x93d, 0, 0);
            }
            bt_log(reinterpret_cast<const char*>(0x5872a0), a4[6]);
        }
    } else if (code == 0xc13) {
        message_queue_add_norc_5381f0(reinterpret_cast<int>(a0), 2, 0, 0);
    } else if (code == 1) {
        st[2] = a3;
        st[3] = a4[0];
        entries_resolve_type8_pairs_51ca70(a3, 0x588e78, 2);
        int v14 = 0, v18 = 0;
        obj_inner_get_14_18_51cb40(at<void*>(a0, 0x14), &v14, &v18);
        st[7] = v14;
        st[4] = v18;
    } else if (code == 2) {
        bt_log(reinterpret_cast<const char*>(0x588e94));
    }
    return message_on_2_release_notify_538140(a0, a1, code, a3, reinterpret_cast<int>(a4));
}
RE_HOOK(0x508520, c2m7_ss5_on_message_508520, "51 53 8b 5c 24 14 55");

// Rückruf der Listeneinträge vom Typ 0xb aus 0x409dd0: Objekt per send_11a_49ad60(id) holen (fehlt es: 0); 16 Farbbytes
// ab e+0x48 = 0xff - ftol(g_volume_scale / table_5bb148_float(0xb) * e+0x38); Position e+0x14..+0x1c dem Objekt nach
// (Typ 5: Versatz * 0x55c380 + Objektposition, z + 0x55c358, sonst addiert), e+0x40/+0x44 um 0x55c37c größer.
// Rückgabe 1.
// FUNCTION: STTA 0x409f10
__declspec(naked) int __cdecl effect_timer_entry_update_409f10(void* /*e*/, int /*id*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        sub esp, 0xc
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jnz L_409f28
        add esp, 0xc
        ret
    L_409f28:
        mov ecx, dword ptr [eax + 0xcc]
        push ebx
        push ebp
        push esi
        mov edx, dword ptr [ecx + 0x2c]
        mov esi, dword ptr [esp + 0x1c]
        push edi
        mov ebx, 0x4
        mov ebp, dword ptr [edx + 0x8]
        lea edi, dword ptr [esi + 0x49]
    L_409f44:
        push 0xb
        call dword ptr [table_5bb148_float]
        fdivr dword ptr ds:[0x55c314]
        fmul dword ptr [esi + 0x38]
        call dword ptr [__ftol]
        or cl, 0xff
        push 0xb
        sub cl, al
        mov byte ptr [edi - 0x1], cl
        call dword ptr [table_5bb148_float]
        fdivr dword ptr ds:[0x55c314]
        fmul dword ptr [esi + 0x38]
        call dword ptr [__ftol]
        or dl, 0xff
        push 0xb
        sub dl, al
        mov byte ptr [edi], dl
        call dword ptr [table_5bb148_float]
        fdivr dword ptr ds:[0x55c314]
        fmul dword ptr [esi + 0x38]
        call dword ptr [__ftol]
        or cl, 0xff
        push 0xb
        sub cl, al
        mov byte ptr [edi + 0x1], cl
        call dword ptr [table_5bb148_float]
        fdivr dword ptr ds:[0x55c314]
        add esp, 0x10
        fmul dword ptr [esi + 0x38]
        call dword ptr [__ftol]
        or dl, 0xff
        add edi, 0x4
        sub dl, al
        dec ebx
        mov byte ptr [edi - 0x2], dl
        jnz L_409f44
        mov eax, dword ptr [ebp + 0x3c]
        fld dword ptr [ebp + 0x1c4]
        cmp eax, 0x5
        jnz L_40a008
        fmul dword ptr ds:[0x55c380]
        fld dword ptr [ebp + 0x1c8]
        fmul dword ptr ds:[0x55c380]
        mov eax, dword ptr [ebp]
        fstp dword ptr [esp + 0x14]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [esi + 0x14]
        mov ecx, dword ptr [ebp]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [ecx + 0x24]
        fstp dword ptr [esi + 0x18]
        mov edx, dword ptr [ebp]
        fld dword ptr [edx + 0x28]
        fadd dword ptr ds:[0x55c358]
        jmp L_40a023
    L_40a008:
        fadd dword ptr [esi + 0x14]
        fstp dword ptr [esi + 0x14]
        fld dword ptr [ebp + 0x1c8]
        fadd dword ptr [esi + 0x18]
        fstp dword ptr [esi + 0x18]
        fld dword ptr [ebp + 0x1cc]
        fadd dword ptr [esi + 0x1c]
    L_40a023:
        fstp dword ptr [esi + 0x1c]
        fld dword ptr [esi + 0x40]
        fadd dword ptr ds:[0x55c37c]
        pop edi
        mov eax, 0x1
        fstp dword ptr [esi + 0x40]
        fld dword ptr [esi + 0x44]
        fadd dword ptr ds:[0x55c37c]
        fstp dword ptr [esi + 0x44]
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    }
}
RE_HOOK(0x409f10, effect_timer_entry_update_409f10, "8b 44 24 08 83 ec 0c");

// Rückruf der Listeneinträge vom Typ 0xe aus 0x40a050: Objekt per send_11a_49ad60(id) (fehlt es: 0), Position
// e+0x14..+0x1c um Frame-Zeit mal Geschwindigkeit +0x1d0..+0x1d8 weiter, Größe e+0x40 bis zur Grenze wachsen lassen (je
// nach id_in_set_41f9f0), e+0x44 = e+0x40, 16 Farbbytes ab e+0x48 aus table_5bb148_float(0xe). Rückgabe 1.
// FUNCTION: STTA 0x40a150
__declspec(naked) int __cdecl effect_entry_update_40a150(void* /*e*/, int /*id*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        sub esp, 0xc
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jnz L_40a168
        add esp, 0xc
        ret
    L_40a168:
        mov ecx, dword ptr [eax + 0xcc]
        push ebx
        push esi
        push edi
        mov edx, dword ptr [ecx + 0x2c]
        mov edi, dword ptr [edx + 0x8]
        call dword ptr [frame_seconds_avg]
        fmul dword ptr [edi + 0x1d0]
        fstp dword ptr [esp + 0xc]
        call dword ptr [frame_seconds_avg]
        fmul dword ptr [edi + 0x1d4]
        fstp dword ptr [esp + 0x10]
        call dword ptr [frame_seconds_avg]
        mov esi, dword ptr [esp + 0x1c]
        fmul dword ptr [edi + 0x1d8]
        fld dword ptr [esp + 0xc]
        fadd dword ptr [esi + 0x14]
        fstp dword ptr [esi + 0x14]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x18]
        fstp dword ptr [esi + 0x18]
        fadd dword ptr [esi + 0x1c]
        fstp dword ptr [esi + 0x1c]
        mov eax, dword ptr [edi]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_in_set_41f9f0]
        fld dword ptr [esi + 0x40]
        add esp, 0x4
        test eax, eax
        jz L_40a1ed
        fcomp dword ptr ds:[0x55c320]
        fnstsw ax
        test ah, 0x1
        jz L_40a20b
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c388]
        jmp L_40a205
    L_40a1ed:
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x1
        jz L_40a20b
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c384]
    L_40a205:
        fadd dword ptr [esi + 0x40]
        fstp dword ptr [esi + 0x40]
    L_40a20b:
        mov edx, dword ptr [esi + 0x40]
        lea edi, dword ptr [esi + 0x49]
        mov dword ptr [esi + 0x44], edx
        mov ebx, 0x4
    L_40a219:
        push 0xe
        call dword ptr [table_5bb148_float]
        fdivr dword ptr ds:[0x55c314]
        fmul dword ptr [esi + 0x38]
        call dword ptr [__ftol]
        or cl, 0xff
        push 0xe
        sub cl, al
        mov byte ptr [edi - 0x1], cl
        call dword ptr [table_5bb148_float]
        fdivr dword ptr ds:[0x55c314]
        fmul dword ptr [esi + 0x38]
        call dword ptr [__ftol]
        or dl, 0xff
        push 0xe
        sub dl, al
        mov byte ptr [edi], dl
        call dword ptr [table_5bb148_float]
        fdivr dword ptr ds:[0x55c314]
        fmul dword ptr [esi + 0x38]
        call dword ptr [__ftol]
        or cl, 0xff
        push 0xe
        sub cl, al
        mov byte ptr [edi + 0x1], cl
        call dword ptr [table_5bb148_float]
        fdivr dword ptr ds:[0x55c314]
        add esp, 0x10
        fmul dword ptr [esi + 0x38]
        call dword ptr [__ftol]
        or dl, 0xff
        add edi, 0x4
        sub dl, al
        dec ebx
        mov byte ptr [edi - 0x2], dl
        jnz L_40a219
        pop edi
        pop esi
        mov eax, 0x1
        pop ebx
        add esp, 0xc
        ret
    }
}
RE_HOOK(0x40a150, effect_entry_update_40a150, "8b 44 24 08 83 ec 0c");

// Rückruf der Meldung 0x12b an global_5b7ec4 (0x41a88b: input_dispatch(global_5b7ec4_get(), 0x12b, 0x41b4e0, ctx),
// vorher 0x5b1bd8 = 0): send_122_49ab00, dann für Objekte vom Typ 0xf oder 0x22 eines anderen Teams nahe ctx+0x26c
// Meldung 0x22c; solange 0x5b1bd8 == 0 einen Listeneintrag (0x538f00) mit Rückruf 0x41b480 anlegen und 0x5b1bd8 = 1.
// Rückgabe 1.
// FUNCTION: STTA 0x41b4e0
__declspec(naked) int __cdecl msg12b_visit_cb_41b4e0(void* /*obj*/, void* /*ctx*/) {
    __asm {
        sub esp, 0x1c
        push ebx
        push ebp
        push esi
        push edi
        call dword ptr [send_122_49ab00]
        mov esi, dword ptr [esp + 0x30]
        mov ebp, eax
        test esi, esi
        jz L_41b641
        mov ebx, dword ptr [esp + 0x34]
        mov eax, dword ptr [esi + 0x14]
        mov edx, dword ptr [ebx + 0x26c]
        mov edi, dword ptr [edx + 0x14]
        cmp eax, edi
        jz L_41b641
        mov ecx, dword ptr [esi + 0x1c]
        cmp ecx, 0xf
        jz L_41b523
        cmp ecx, 0x22
        jnz L_41b641
    L_41b523:
        fld dword ptr [esi + 0x20]
        fsub dword ptr [edx + 0x20]
        fld dword ptr [esi + 0x24]
        fsub dword ptr [edx + 0x24]
        fld dword ptr [esi + 0x28]
        fsub dword ptr [edx + 0x28]
        fld st
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fcomp dword ptr ds:[0x55c3cc]
        fstp st
        fnstsw ax
        fstp st
        test ah, 0x1
        fstp st
        jz L_41b58b
        fld dword ptr [edx + 0x8c]
        lea eax, dword ptr [ecx + ecx*4]
        push edi
        shl eax, 0x3
        sub eax, ecx
        mov ecx, dword ptr [ebp + 0xa0]
        fsub dword ptr [ecx + eax*4 + 0x4c]
        call dword ptr [__ftol]
        mov edx, dword ptr [esi + 0xcc]
        push eax
        push 0x22c
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_41b58b:
        mov eax, dword ptr ds:[0x5b1bd8]
        test eax, eax
        jnz L_41b641
        mov eax, dword ptr [ebx + 0x26c]
        mov dword ptr [esp + 0x1c], 0x0
        add eax, 0x20
        mov dword ptr [esp + 0x20], 0x0
        mov dword ptr [esp + 0x24], 0x0
        push 0x180888
        mov ecx, dword ptr [eax]
        push 0x0
        mov dword ptr [esp + 0x18], ecx
        push 0x3f800000
        mov edx, dword ptr [eax + 0x4]
        push 0x3e4ccccd
        mov dword ptr [esp + 0x24], edx
        mov edx, dword ptr [ebx + 0x300]
        mov eax, dword ptr [eax + 0x8]
        lea ecx, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x28], eax
        push 0x3e4ccccd
        fld dword ptr [esp + 0x2c]
        fadd dword ptr ds:[0x55c358]
        push ecx
        push edx
        mov dword ptr [esp + 0x44], 0x3f800000
        fstp dword ptr [esp + 0x34]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        test eax, eax
        jz L_41b62f
        mov ecx, dword ptr [ebx + 0x26c]
        mov edx, dword ptr [ecx + 0x10]
        push edx
        push 0x41b480
        push eax
        call dword ptr [fields58_5c_set_538ee0]
        add esp, 0xc
    L_41b62f:
        pop edi
        mov eax, 0x1
        pop esi
        pop ebp
        mov dword ptr ds:[0x5b1bd8], eax
        pop ebx
        add esp, 0x1c
        ret
    L_41b641:
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0x1c
        ret
    }
}
RE_HOOK(0x41b4e0, msg12b_visit_cb_41b4e0, "83 ec 1c 53 55 56");

// Ereignisrückruf aus 0x42bfd0 (ctx = {Einheit, Index}): bei Index 2 und Bit 0x20 in +0x2c Meldungen 0x225/0x216 und je
// nach Bits in +0x28 0x41fc80, 0x927, 0x11f und 0x48ec20; Daten +0x18..+0x34 von e in das Ergebnis von 0x216 kopieren,
// e+0xc |= 0x40, Zustand der Einheit über 0x424f30 und 0x423040 zurücksetzen. Rückgabe: EAX wie im Original.
// FUNCTION: STTA 0x4207c0
__declspec(naked) int __cdecl unit_event_cb_4207c0(void* /*e*/, int* /*ctx*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        push esi
        mov esi, dword ptr [eax]
        mov eax, dword ptr [eax + 0x4]
        sub eax, 0x2
        jnz L_420916
        test byte ptr [esi + 0x2c], 0x20
        jz L_420916
        mov eax, dword ptr [esi + 0x28]
        push ebx
        mov ebx, 0x40000
        push ebp
        test eax, ebx
        jnz L_4207fd
        mov eax, dword ptr [esi]
        push esi
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [entity_create_7b_41fc80]
        add esp, 0x8
    L_4207fd:
        test dword ptr [esi + 0x28], 0x80000
        jz L_420821
        mov edx, dword ptr [esi]
        push 0x0
        mov eax, dword ptr [edx + 0x10]
        push eax
        push 0x927
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_420821:
        mov ecx, dword ptr [esi]
        push 0x0
        push 0x0
        push 0x225
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x28]
        add esp, 0x10
        test eax, ebx
        jnz L_42086c
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0x14]
        push ecx
        push eax
        push 0x11f
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [prog0_setup_48ec20]
        add esp, 0x14
        call dword ptr [dispatch_723_if_marked_4a7270]
    L_42086c:
        mov edx, dword ptr [esi]
        push 0x0
        push 0x0
        push 0x216
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esp + 0x20]
        add esp, 0x10
        test eax, eax
        jz L_4208d0
        mov edx, dword ptr [eax + 0xc]
        lea ebx, dword ptr [eax + 0x18]
        and edx, 0xffffffbf
        mov dword ptr [eax + 0xc], edx
        lea edx, dword ptr [ecx + 0x18]
        mov ebp, dword ptr [ecx + 0x18]
        mov dword ptr [ebx], ebp
        mov ebp, dword ptr [edx + 0x4]
        mov dword ptr [ebx + 0x4], ebp
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [ebx + 0x8], edx
        lea edx, dword ptr [ecx + 0x24]
        lea ebx, dword ptr [eax + 0x24]
        mov ebp, dword ptr [edx]
        mov dword ptr [ebx], ebp
        mov ebp, dword ptr [edx + 0x4]
        mov dword ptr [ebx + 0x4], ebp
        mov ebp, dword ptr [edx + 0x8]
        mov dword ptr [ebx + 0x8], ebp
        mov edx, dword ptr [edx + 0xc]
        mov dword ptr [ebx + 0xc], edx
        mov edx, dword ptr [ecx + 0x34]
        mov dword ptr [eax + 0x34], edx
    L_4208d0:
        mov eax, dword ptr [ecx + 0xc]
        push esi
        or al, 0x40
        mov dword ptr [ecx + 0xc], eax
        mov ebp, dword ptr [esi + 0x2c]
        and ebp, 0xffffffdf
        mov dword ptr [esi + 0x2c], ebp
        call dword ptr [reset_state_424f30]
        push 0x0
        push esi
        call dword ptr [table_entry_at_423040]
        push 0x0
        push esi
        mov dword ptr [esi + 0xa8], eax
        call dword ptr [table_entry_at_423040]
        add esp, 0x14
        mov dword ptr [esi + 0xa4], eax
        mov dword ptr [esi + 0x48], 0x0
        mov dword ptr [esi + 0x50], 0x0
        pop ebp
        pop ebx
    L_420916:
        pop esi
        ret
    }
}
RE_HOOK(0x4207c0, unit_event_cb_4207c0, "8b 44 24 08 56 8b 30");

// Nachrichtenfunktion von Tabelleneintrag 0x7f (Zustand in (+0x2c)+8): 1 Zeitgeber und sechs Listen anlegen, 2 alles
// freigeben, 8 entry_fade_42f2b0, 0x1c13 Blutspritzer (Bildtabelle nach Typ data+0x24+0x1c über Bytetabelle 0x42e6d8
// und Sprungtabelle 0x42e6cc, 3 Fälle), 0x1c14 0x42eae0, 0x1c15 0x42eb90. Danach weiter an 0x538140, Rückgabe dessen
// EAX.
// FUNCTION: STTA 0x42e540
__declspec(naked) int __cdecl gib_manager_on_message_42e540(void* /*self*/, int /*a2*/, uint32_t /*msg*/,
                                                            void* /*data*/, void* /*a5*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        push ebp
        mov ebp, dword ptr [esp + 0x10]
        push esi
        mov ecx, dword ptr [eax + 0x2c]
        push edi
        mov edi, dword ptr [esp + 0x1c]
        cmp ebp, 0x1c13
        mov esi, dword ptr [ecx + 0x8]
        ja L_42e67b
        cmp ebp, 0x1c13
        jz L_42e62d
        mov eax, ebp
        dec eax
        jz L_42e5d2
        dec eax
        jz L_42e58c
        sub eax, 0x6
        jnz L_42e6a4
        push esi
        call dword ptr [entry_fade_42f2b0]
        add esp, 0x4
        jmp L_42e6a4
    L_42e58c:
        lea edx, dword ptr [esi + 0x8]
        push edx
        call dword ptr [list_free_all]
        lea eax, dword ptr [esi + 0x10]
        push eax
        call dword ptr [list_free_all]
        lea ecx, dword ptr [esi + 0x28]
        push ecx
        call dword ptr [list_free_all]
        lea edx, dword ptr [esi + 0x30]
        push edx
        call dword ptr [list_free_all]
        lea eax, dword ptr [esi + 0x18]
        push eax
        call dword ptr [list_free_all]
        lea ecx, dword ptr [esi + 0x20]
        push ecx
        call dword ptr [list_free_all]
        mov edx, dword ptr [esi]
        push edx
        call dword ptr [timer_delete]
        add esp, 0x1c
        jmp L_42e6a4
    L_42e5d2:
        mov eax, dword ptr [esp + 0x10]
        push 0x1
        push 0x0
        push 0x1
        push eax
        call dword ptr [timer_add_537610]
        lea ecx, dword ptr [esi + 0x8]
        mov dword ptr [esi], eax
        push ecx
        call dword ptr [list_init]
        lea edx, dword ptr [esi + 0x10]
        push edx
        call dword ptr [list_init]
        lea eax, dword ptr [esi + 0x28]
        push eax
        call dword ptr [list_init]
        lea ecx, dword ptr [esi + 0x30]
        push ecx
        call dword ptr [list_init]
        lea edx, dword ptr [esi + 0x18]
        push edx
        call dword ptr [list_init]
        lea eax, dword ptr [esi + 0x20]
        push eax
        call dword ptr [list_init]
        add esp, 0x28
        mov dword ptr [esi + 0x38], 0x0
        mov dword ptr [esi + 0x3c], 0x0
        jmp L_42e6a4
    L_42e62d:
        mov edx, dword ptr [edi + 0x24]
        mov ecx, 0x1
        mov eax, dword ptr [edx + 0x1c]
        add eax, -0x11
        cmp eax, 0x86
        ja L_42e65a
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_42e6d8]
        cmp edx, 0
        je L_42e658
        cmp edx, 1
        je L_42e651
        cmp edx, 2
        je L_42e65a
        int 3  // Sprungtabelle 0x42e6cc (3 Einträge), edx vorher geprüft
    L_42e651:
        mov ecx, 0x2
        jmp L_42e65a
    L_42e658:
        xor ecx, ecx
    L_42e65a:
        push ecx
        push 0x1
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000003
        jns L_42e66e
        dec eax
        or eax, 0xfffffffc
        inc eax
    L_42e66e:
        push eax
        push edi
        push esi
        call dword ptr [gib_blood_spawn_42e760]
        add esp, 0x14
        jmp L_42e6a4
    L_42e67b:
        mov eax, ebp
        sub eax, 0x1c14
        jz L_42e69a
        dec eax
        jnz L_42e6a4
        mov eax, dword ptr [esp + 0x20]
        mov ecx, dword ptr [eax]
        push ecx
        push edi
        push esi
        call dword ptr [gib_fire_part_create_42eb90]
        add esp, 0xc
        jmp L_42e6a4
    L_42e69a:
        push edi
        push esi
        call dword ptr [effect_entry_spawn_42eae0]
        add esp, 0x8
    L_42e6a4:
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x2c]
        mov edx, esp
        mov ecx, dword ptr [esp + 0x20]
        push ecx
        mov dword ptr [edx], ebp
        mov dword ptr [edx + 0x4], edi
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [esp + 0x20]
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        ret
    }
}
RE_HOOK(0x42e540, gib_manager_on_message_42e540, "8b 44 24 04 55 8b 6c 24 10");

// Rückruf der Blutspritzer aus 0x42e760: fallen lassen (node+0x18 wächst mit der Frame-Zeit); zu tief oder Aufprall
// (0x4a59c0, dann Sprite über 0x42ef10): Knoten zurück in die freie Liste node+0x1c+0x10, Rückgabe 0; sonst
// e+0x14..+0x1c um Geschwindigkeit node+0xc..+0x14 mal Frame-Zeit weiter, Rückgabe 1.
// FUNCTION: STTA 0x42eda0
__declspec(naked) int __cdecl gib_blood_update_42eda0(void* /*e*/, void* /*node*/) {
    __asm {
        sub esp, 0x28
        push ebx
        push ebp
        push esi
        push edi
        call dword ptr [frame_seconds_avg]
        fstp dword ptr [esp + 0x10]
        mov esi, dword ptr [esp + 0x40]
        mov edi, dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x18]
        push 0x1
        fstp dword ptr [esi + 0x18]
        fld dword ptr [edi + 0x20]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [edi + 0x20]
        call dword ptr [table_5bb148_float]
        fsub dword ptr ds:[0x55c30c]
        add esp, 0x4
        fcomp dword ptr [edi + 0x38]
        fnstsw ax
        test ah, 0x41
        jz L_42edef
        mov dword ptr [edi + 0x3c], 0x0
    L_42edef:
        fld dword ptr [esi + 0x18]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 0x41
        jnz L_42ee1f
        push esi
        call dword ptr [list_remove]
        mov eax, dword ptr [esi + 0x1c]
        push esi
        add eax, 0x10
        push eax
        call dword ptr [list_push_front]
        add esp, 0xc
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_42ee1f:
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c464]
        test byte ptr [esi + 0x8], 0x1
        fsubr dword ptr [esi + 0x14]
        fst dword ptr [esi + 0x14]
        jz L_42eed2
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0xc]
        lea ebp, dword ptr [esi + 0xc]
        lea ecx, dword ptr [esp + 0x14]
        push ecx
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esi + 0x10]
        fstp dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x20]
        call dword ptr [vec3_normalize_53ca50]
        fstp dword ptr [esp + 0x44]
        mov ecx, dword ptr [esp + 0x44]
        push 0x0
        push 0x0
        lea edx, dword ptr [esp + 0x2c]
        push 0x0
        lea eax, dword ptr [esp + 0x3c]
        push edx
        push eax
        lea edx, dword ptr [esp + 0x2c]
        lea ebx, dword ptr [edi + 0x14]
        push ecx
        push edx
        push ebx
        call dword ptr [fn_4a59c0]
        add esp, 0x24
        test eax, eax
        jnz L_42ee9f
        fld dword ptr [esp + 0x10]
        fmul dword ptr [ebp]
        fadd dword ptr [ebx]
        fstp dword ptr [ebx]
        jmp L_42eee1
    L_42ee9f:
        mov eax, dword ptr [esi + 0x20]
        mov ecx, dword ptr [edi + 0x40]
        mov edx, dword ptr [esi + 0x1c]
        push eax
        push ecx
        push ebp
        push ebx
        push edx
        call dword ptr [gib_sprite_spawn_42ef10]
        push esi
        call dword ptr [list_remove]
        mov eax, dword ptr [esi + 0x1c]
        push esi
        add eax, 0x10
        push eax
        call dword ptr [list_push_front]
        add esp, 0x20
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_42eed2:
        fstp st
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0xc]
        fadd dword ptr [edi + 0x14]
        fstp dword ptr [edi + 0x14]
    L_42eee1:
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0x10]
        mov eax, 0x1
        fadd dword ptr [edi + 0x18]
        fstp dword ptr [edi + 0x18]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0x14]
        fadd dword ptr [edi + 0x1c]
        fstp dword ptr [edi + 0x1c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    }
}
RE_HOOK(0x42eda0, gib_blood_update_42eda0, "83 ec 28 53 55 56");

// Rückruf der Listeneinträge vom Typ 6 aus 0x42eae0: Lebensdauer gegen table_5bb148_float(6) prüfen (abgelaufen: 0),
// sonst Position e+0x14..+0x20 mit Frame-Zeit und drei Zufallswerten verschieben, Größe e+0x40/+0x44 mal 0x55c4a8, 16
// Farbbytes ab e+0x48 aus table_5bb148_float(6). Rückgabe 1.
// FUNCTION: STTA 0x42f150
__declspec(naked) int __cdecl effect_entry_update_42f150(void* /*e*/) {
    __asm {
        push ecx
        push esi
        call dword ptr [frame_seconds_avg]
        fstp dword ptr [esp + 0x4]
        mov esi, dword ptr [esp + 0xc]
        push 0x6
        call dword ptr [table_5bb148_float]
        fsub dword ptr ds:[0x55c30c]
        fcomp dword ptr [esi + 0x38]
        add esp, 0x4
        fnstsw ax
        test ah, 0x41
        jz L_42f17e
        xor eax, eax
        pop esi
        pop ecx
        ret
    L_42f17e:
        fld dword ptr [esp + 0x4]
        fmul dword ptr ds:[0x55c354]
        push ebx
        push edi
        fadd dword ptr [esi + 0x1c]
        fstp dword ptr [esi + 0x1c]
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x14], eax
        fild dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c4ac]
        fsub dword ptr ds:[0x55c308]
        fmul dword ptr [esp + 0xc]
        fadd dword ptr [esi + 0x14]
        fstp dword ptr [esi + 0x14]
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x14], eax
        fild dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c4ac]
        fsub dword ptr ds:[0x55c308]
        fmul dword ptr [esp + 0xc]
        fadd dword ptr [esi + 0x18]
        fstp dword ptr [esi + 0x18]
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x14], eax
        lea edi, dword ptr [esi + 0x49]
        fild dword ptr [esp + 0x14]
        mov ebx, 0x4
        fmul dword ptr ds:[0x55c4ac]
        fsub dword ptr ds:[0x55c308]
        fmul dword ptr [esp + 0xc]
        fadd dword ptr [esi + 0x1c]
        fstp dword ptr [esi + 0x1c]
        fld dword ptr [esp + 0xc]
        fmul dword ptr ds:[0x55c47c]
        fadd dword ptr [esi + 0x20]
        fstp dword ptr [esi + 0x20]
        fld dword ptr [esi + 0x40]
        fmul dword ptr ds:[0x55c4a8]
        fstp dword ptr [esi + 0x40]
        fld dword ptr [esi + 0x44]
        fmul dword ptr ds:[0x55c4a8]
        fstp dword ptr [esi + 0x44]
    L_42f229:
        push 0x6
        call dword ptr [table_5bb148_float]
        fdivr dword ptr ds:[0x55c314]
        fmul dword ptr [esi + 0x38]
        call dword ptr [__ftol]
        or cl, 0xff
        push 0x6
        sub cl, al
        mov byte ptr [edi - 0x1], cl
        call dword ptr [table_5bb148_float]
        fdivr dword ptr ds:[0x55c314]
        fmul dword ptr [esi + 0x38]
        call dword ptr [__ftol]
        or dl, 0xff
        push 0x6
        sub dl, al
        mov byte ptr [edi], dl
        call dword ptr [table_5bb148_float]
        fdivr dword ptr ds:[0x55c314]
        fmul dword ptr [esi + 0x38]
        call dword ptr [__ftol]
        or cl, 0xff
        push 0x6
        sub cl, al
        mov byte ptr [edi + 0x1], cl
        call dword ptr [table_5bb148_float]
        fdivr dword ptr ds:[0x55c314]
        add esp, 0x10
        fmul dword ptr [esi + 0x38]
        call dword ptr [__ftol]
        or dl, 0xff
        add edi, 0x4
        sub dl, al
        dec ebx
        mov byte ptr [edi - 0x2], dl
        jnz L_42f229
        pop edi
        pop ebx
        mov eax, 0x1
        pop esi
        pop ecx
        ret
    }
}
RE_HOOK(0x42f150, effect_entry_update_42f150, "51 56 e8 b9 4d 10 00");

// Rasterrückruf der Zielsuche aus 0x435180 (ctx = {bestes Ziel, Grenze, Abstand, -, Sucher}): Typ 0x41 und ungültige
// Kandidaten (0x43e5d0) überspringen; sonst nach Abstand (vec3_dist_sq_53c960) bzw. Nähe zu Verbündeten bewerten und
// ctx[0] setzen. Rückgabe 1.
// FUNCTION: STTA 0x435010
__declspec(naked) int __cdecl grid_cb_target_search_435010(int /*a1*/, void* /*obj*/, int* /*ctx*/) {
    __asm {
        push ecx
        push esi
        mov esi, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x4], 0x0
        cmp dword ptr [esi + 0x1c], 0x41
        jnz L_43502c
        mov eax, 0x1
        pop esi
        pop ecx
        ret
    L_43502c:
        push ebx
        push ebp
        push edi
        mov edi, dword ptr [esp + 0x20]
        push 0x1
        push esi
        mov eax, dword ptr [edi + 0x10]
        push eax
        call dword ptr [candidate_valid_43e5d0]
        add esp, 0xc
        test eax, eax
        jz L_43516c
        mov ecx, dword ptr [esi + 0xcc]
        push 0x0
        push 0x0
        push 0x21d
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, 0x1
        jz L_43513a
        mov edx, dword ptr [edi + 0x10]
        test dword ptr [edx + 0x58], 0x40000
        jnz L_43513a
        mov eax, dword ptr [esi + 0xf4]
        xor ebp, ebp
        xor ebx, ebx
        test eax, eax
        jbe L_43510e
    L_43508d:
        mov eax, dword ptr [esi + 0xf0]
        mov edi, dword ptr [eax + ebx*4]
        test edi, edi
        jz L_4350fb
        mov ecx, dword ptr [esi + 0x10]
        mov eax, dword ptr [edi + 0x10]
        cmp ecx, eax
        jz L_4350fb
        mov edx, dword ptr [esi + 0x14]
        mov eax, dword ptr [edi + 0x14]
        cmp edx, eax
        jnz L_4350fb
        mov eax, dword ptr [edi + 0xcc]
        push 0x0
        push 0x0
        push 0x21c
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_4350fb
        add edi, 0x20
        lea ecx, dword ptr [esi + 0x20]
        push edi
        push ecx
        call dword ptr [vec3_dist_sq_53c960]
        fcom dword ptr [esp + 0x18]
        add esp, 0x8
        fnstsw ax
        test ah, 0x1
        jz L_4350ee
        fst dword ptr [esp + 0x10]
        mov ebp, 0x1
    L_4350ee:
        fcomp dword ptr ds:[0x55c534]
        fnstsw ax
        test ah, 0x41
        jnz L_43516c
    L_4350fb:
        mov eax, dword ptr [esi + 0xf4]
        inc ebx
        cmp ebx, eax
        jc L_43508d
        mov edi, dword ptr [esp + 0x20]
        test ebp, ebp
        jnz L_435118
    L_43510e:
        mov edx, dword ptr [esi + 0x88]
        mov dword ptr [esp + 0x10], edx
    L_435118:
        fld dword ptr [esp + 0x10]
        fcomp dword ptr [edi + 0x4]
        fnstsw ax
        test ah, 0x41
        jnz L_43516c
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [edi], esi
        mov dword ptr [edi + 0x4], eax
        pop edi
        pop ebp
        pop ebx
        mov eax, 0x1
        pop esi
        pop ecx
        ret
    L_43513a:
        mov ecx, dword ptr [edi + 0x10]
        lea eax, dword ptr [esi + 0x20]
        mov edx, dword ptr [ecx + 0x2c]
        add edx, 0x20
        push edx
        push eax
        call dword ptr [vec3_dist_sq_53c960]
        fcom dword ptr [edi + 0x8]
        add esp, 0x8
        fnstsw ax
        test ah, 0x1
        jz L_43516a
        fstp dword ptr [edi + 0x8]
        mov dword ptr [edi], esi
        pop edi
        pop ebp
        pop ebx
        mov eax, 0x1
        pop esi
        pop ecx
        ret
    L_43516a:
        fstp st
    L_43516c:
        pop edi
        pop ebp
        pop ebx
        mov eax, 0x1
        pop esi
        pop ecx
        ret
    }
}
RE_HOOK(0x435010, grid_cb_target_search_435010, "51 56 8b 74 24 10");

// Ereignisrückruf wie 0x44a590 (eingetragen bei 0x445524; Sprungtabelle 0x444bb4, 15 Fälle): u. a. 0x433de0, 0x433d10,
// 0x43ea10, Meldung 0x360, Drehung um pi (0x4349b0), obj+0x188 = 0xd. Rückgabe: EAX wie im Original.
// FUNCTION: STTA 0x444a60
__declspec(naked) int __cdecl anim_event_444a60(void* /*unused*/, int* /*ctx*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        push esi
        push edi
        mov esi, dword ptr [eax]
        mov eax, dword ptr [eax + 0x4]
        cmp eax, 0xe
        mov edi, dword ptr [esi + 0x60]
        ja L_444ad2
        cmp eax, 0
        je L_444a7a
        cmp eax, 1
        je L_444a8c
        cmp eax, 2
        je L_444a95
        cmp eax, 3
        je L_444ad2
        cmp eax, 4
        je L_444b0d
        cmp eax, 5
        je L_444b0d
        cmp eax, 6
        je L_444b0d
        cmp eax, 7
        je L_444ad2
        cmp eax, 8
        je L_444adf
        cmp eax, 9
        je L_444b21
        cmp eax, 10
        je L_444b40
        cmp eax, 11
        je L_444b6c
        cmp eax, 12
        je L_444ab1
        cmp eax, 13
        je L_444ad2
        cmp eax, 14
        je L_444b8b
        int 3  // Sprungtabelle 0x444bb4 (15 Einträge), eax vorher geprüft
    L_444a7a:
        mov eax, dword ptr [esi + 0x64]
        push esi
        mov dword ptr [esi + 0x60], eax
        call dword ptr [state_8_random_advance_433de0]
        add esp, 0x4
        pop edi
        pop esi
        ret
    L_444a8c:
        mov ecx, dword ptr [esi + 0x64]
        pop edi
        mov dword ptr [esi + 0x60], ecx
        pop esi
        ret
    L_444a95:
        push esi
        call dword ptr [state_toggle_f8_433d10]
        mov edx, dword ptr [esi + 0x64]
        add esp, 0x4
        mov dword ptr [esi + 0x60], edx
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_444ab1:
        mov eax, dword ptr [esi + 0x64]
        push esi
        mov dword ptr [esi + 0x60], eax
        call dword ptr [state_8_random_advance_433de0]
        mov ecx, dword ptr [esi + 0x54]
        add esp, 0x4
        add ecx, 0x5
        mov dword ptr [esi + 0x54], ecx
    L_444ac9:
        mov eax, dword ptr [esi + 0x58]
        and ah, 0xdf
        mov dword ptr [esi + 0x58], eax
    L_444ad2:
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
    L_444adc:
        pop edi
        pop esi
        ret
    L_444adf:
        mov ecx, dword ptr [esi + 0x64]
        mov edx, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0x60], ecx
        push 0x0
        mov eax, dword ptr [edx + 0xcc]
        push 0x0
        push 0x360
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_444b0d:
        push edi
        push esi
        mov dword ptr [esi + 0x60], 0xc
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_444b21:
        mov eax, dword ptr [esi + 0x58]
        mov ecx, dword ptr [esi + 0x64]
        test al, 0x2
        mov dword ptr [esi + 0x60], ecx
        jnz L_444ad2
        and al, 0xfe
        push edi
        push esi
        mov dword ptr [esi + 0x58], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_444b40:
        mov edx, dword ptr [esi + 0x64]
        push esi
        mov dword ptr [esi + 0x188], 0xd
        mov dword ptr [esi + 0x60], edx
        call dword ptr [offer_target_clear_43ea10]
        push esi
        call dword ptr [state_toggle_f8_433d10]
        add esp, 0x8
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_444b6c:
        mov eax, dword ptr [esi + 0x64]
        push esi
        mov dword ptr [esi + 0x60], eax
        call dword ptr [state_8_random_advance_433de0]
        push 0x40490fdb
        push esi
        call dword ptr [rotate_and_notify_4349b0]
        add esp, 0xc
        jmp L_444ac9
    L_444b8b:
        mov eax, dword ptr [esi + 0x58]
        test ah, 0x20
        jz L_444adc
        mov eax, dword ptr [esi + 0x18c]
        test eax, eax
        jnz L_444adc
        mov dword ptr [esi + 0x18c], 0x1
        pop edi
        pop esi
        ret
    }
}
RE_HOOK(0x444a60, anim_event_444a60, "8b 44 24 08 56 57");

// Ereignisrückruf (0x44a91b legt ihn per event_insert_type_field_5421a0 an) mit Kontext (Objekt, Index): je Index
// (Sprungtabelle 0x44a6cc, 12 Fälle, hier cmp/je-Kette) Zustand obj+0x60 = obj+0x64 oder 0xc, Bits in obj+0x58, teils
// 0x433ee0, Meldung 0x21b oder Zufallssound 0x25f/0x260, danach meist flags58_clear_43ea80(obj, alter Zustand).
// Rückgabe: EAX wie im Original.
// FUNCTION: STTA 0x44a590
__declspec(naked) int __cdecl anim_event_44a590(void* /*unused*/, int* /*ctx*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        push esi
        push edi
        mov esi, dword ptr [eax]
        mov eax, dword ptr [eax + 0x4]
        cmp eax, 0xb
        mov edi, dword ptr [esi + 0x60]
        ja L_44a63b
        cmp eax, 0
        je L_44a5ae
        cmp eax, 1
        je L_44a5c2
        cmp eax, 2
        je L_44a621
        cmp eax, 3
        je L_44a605
        cmp eax, 4
        je L_44a5cb
        cmp eax, 5
        je L_44a63b
        cmp eax, 6
        je L_44a5f1
        cmp eax, 7
        je L_44a648
        cmp eax, 8
        je L_44a667
        cmp eax, 9
        je L_44a63b
        cmp eax, 10
        je L_44a683
        cmp eax, 11
        je L_44a6a1
        int 3  // Sprungtabelle 0x44a6cc (12 Einträge), eax vorher geprüft
    L_44a5ae:
        mov eax, dword ptr [esi + 0x64]
        pop edi
        mov dword ptr [esi + 0x60], eax
        mov eax, dword ptr [esi + 0x58]
        or eax, 0x180000
        mov dword ptr [esi + 0x58], eax
        pop esi
        ret
    L_44a5c2:
        mov ecx, dword ptr [esi + 0x64]
        pop edi
        mov dword ptr [esi + 0x60], ecx
        pop esi
        ret
    L_44a5cb:
        mov edx, dword ptr [esi + 0x64]
        push esi
        mov dword ptr [esi + 0x178], 0x9
        mov dword ptr [esi + 0x60], edx
        call dword ptr [state_24_random_advance_433ee0]
        add esp, 0x4
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44a5f1:
        push edi
        push esi
        mov dword ptr [esi + 0x60], 0xc
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44a605:
        mov eax, dword ptr [esi + 0x64]
        push esi
        mov dword ptr [esi + 0x60], eax
        call dword ptr [state_24_random_advance_433ee0]
        add esp, 0x4
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44a621:
        mov ecx, dword ptr [esi + 0x64]
        push esi
        mov dword ptr [esi + 0x60], ecx
        call dword ptr [state_24_random_advance_433ee0]
        mov eax, dword ptr [esi + 0x58]
        add esp, 0x4
        or eax, 0x180000
        mov dword ptr [esi + 0x58], eax
    L_44a63b:
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44a648:
        mov eax, dword ptr [esi + 0x58]
        mov edx, dword ptr [esi + 0x64]
        test al, 0x2
        mov dword ptr [esi + 0x60], edx
        jnz L_44a63b
        and al, 0xfe
        push edi
        push esi
        mov dword ptr [esi + 0x58], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44a667:
        mov eax, dword ptr [esi + 0x64]
        push edi
        mov dword ptr [esi + 0x60], eax
        mov eax, dword ptr [esi + 0x58]
        and ah, 0xdf
        push esi
        mov dword ptr [esi + 0x58], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44a683:
        mov ecx, dword ptr [esi + 0x2c]
        push 0x0
        push 0x1
        push 0x21b
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        ret
    L_44a6a1:
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_44a6b2
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_44a6b2:
        mov ecx, dword ptr [esi + 0x2c]
        add eax, 0x25f
        add ecx, 0x20
        push ecx
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        ret
    }
}
RE_HOOK(0x44a590, anim_event_44a590, "8b 44 24 08 56 57");

// Ereignisrückruf wie 0x44a590 (eingetragen bei 0x44c2f2; Sprungtabelle 0x44b7e8, 20 Fälle): u. a. obj+0x198 = 0x11,
// 0x43ea10, 0x433d10, Meldung 0x21b, ballistic_launch_434680. Rückgabe: EAX wie im Original.
// FUNCTION: STTA 0x44b690
__declspec(naked) int __cdecl anim_event_44b690(void* /*unused*/, int* /*ctx*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        push esi
        push edi
        mov esi, dword ptr [eax]
        mov eax, dword ptr [eax + 0x4]
        cmp eax, 0x13
        mov edi, dword ptr [esi + 0x60]
        ja L_44b713
        cmp eax, 0
        je L_44b6aa
        cmp eax, 1
        je L_44b6b3
        cmp eax, 2
        je L_44b6bc
        cmp eax, 3
        je L_44b6e8
        cmp eax, 4
        je L_44b713
        cmp eax, 5
        je L_44b780
        cmp eax, 6
        je L_44b6fa
        cmp eax, 7
        je L_44b720
        cmp eax, 8
        je L_44b713
        cmp eax, 9
        je L_44b728
        cmp eax, 10
        je L_44b780
        cmp eax, 11
        je L_44b747
        cmp eax, 12
        je L_44b777
        cmp eax, 13
        je L_44b780
        cmp eax, 14
        je L_44b794
        cmp eax, 15
        je L_44b713
        cmp eax, 16
        je L_44b7af
        cmp eax, 17
        je L_44b713
        cmp eax, 18
        je L_44b7c8
        cmp eax, 19
        je L_44b7bc
        int 3  // Sprungtabelle 0x44b7e8 (20 Einträge), eax vorher geprüft
    L_44b6aa:
        mov eax, dword ptr [esi + 0x64]
        pop edi
        mov dword ptr [esi + 0x60], eax
        pop esi
        ret
    L_44b6b3:
        mov ecx, dword ptr [esi + 0x64]
        pop edi
        mov dword ptr [esi + 0x60], ecx
        pop esi
        ret
    L_44b6bc:
        mov edx, dword ptr [esi + 0x64]
        push esi
        mov dword ptr [esi + 0x198], 0x11
        mov dword ptr [esi + 0x60], edx
        call dword ptr [offer_target_clear_43ea10]
        push esi
        call dword ptr [state_toggle_f8_433d10]
        add esp, 0x8
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44b6e8:
        mov eax, dword ptr [esi + 0x64]
        mov dword ptr [esi + 0x198], 0x11
        mov dword ptr [esi + 0x60], eax
        jmp L_44b757
    L_44b6fa:
        push esi
        call dword ptr [state_toggle_f8_433d10]
        mov ecx, dword ptr [esi + 0x64]
        add esp, 0x4
        mov dword ptr [esi + 0x60], ecx
    L_44b709:
        mov dword ptr [esi + 0x198], 0x11
    L_44b713:
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44b720:
        mov edx, dword ptr [esi + 0x64]
        mov dword ptr [esi + 0x60], edx
        jmp L_44b72e
    L_44b728:
        mov eax, dword ptr [esi + 0x64]
        mov dword ptr [esi + 0x60], eax
    L_44b72e:
        mov eax, dword ptr [esi + 0x58]
        test al, 0x2
        jnz L_44b713
        and al, 0xfe
        push edi
        push esi
        mov dword ptr [esi + 0x58], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44b747:
        mov ecx, dword ptr [esi + 0x64]
        mov dword ptr [esi + 0x198], 0x11
        mov dword ptr [esi + 0x60], ecx
    L_44b757:
        mov eax, dword ptr [esi + 0x58]
        push edi
        and ah, 0xdf
        push esi
        mov dword ptr [esi + 0x58], eax
        mov dword ptr [esi + 0xf8], 0x1
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44b777:
        mov edx, dword ptr [esi + 0x64]
        pop edi
        mov dword ptr [esi + 0x60], edx
        pop esi
        ret
    L_44b780:
        push edi
        push esi
        mov dword ptr [esi + 0x60], 0xc
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44b794:
        mov eax, dword ptr [esi + 0x19c]
        push edi
        or al, 0x1
        push esi
        mov dword ptr [esi + 0x19c], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44b7af:
        mov eax, dword ptr [esi + 0x58]
        and al, 0xfe
        mov dword ptr [esi + 0x58], eax
        jmp L_44b709
    L_44b7bc:
        push esi
        call dword ptr [ballistic_launch_434680]
        add esp, 0x4
        pop edi
        pop esi
        ret
    L_44b7c8:
        mov eax, dword ptr [esi + 0x2c]
        push 0x0
        push 0x0
        push 0x21b
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        ret
    }
}
RE_HOOK(0x44b690, anim_event_44b690, "8b 44 24 08 56 57");

// Ereignisrückruf wie 0x44a590 (eingetragen bei 0x44e73c; Sprungtabelle 0x44dc54, 18 Fälle): u. a. obj+0x184 = 0xc,
// obj+0x194/+0x198/+0x18c/+0x190, copy_vec_434960, Zufallssound 0x25f/0x260. Rückgabe: EAX wie im Original.
// FUNCTION: STTA 0x44dad0
__declspec(naked) int __cdecl anim_event_44dad0(void* /*unused*/, int* /*ctx*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        push esi
        mov esi, dword ptr [eax]
        mov eax, dword ptr [eax + 0x4]
        cmp eax, 0x11
        mov ecx, dword ptr [esi + 0x60]
        ja L_44db20
        cmp eax, 0
        je L_44dae9
        cmp eax, 1
        je L_44db07
        cmp eax, 2
        je L_44dae9
        cmp eax, 3
        je L_44db19
        cmp eax, 4
        je L_44db2c
        cmp eax, 5
        je L_44db54
        cmp eax, 6
        je L_44db80
        cmp eax, 7
        je L_44dbae
        cmp eax, 8
        je L_44dbb6
        cmp eax, 9
        je L_44db6a
        cmp eax, 10
        je L_44dc03
        cmp eax, 11
        je L_44dc1b
        cmp eax, 12
        je L_44db20
        cmp eax, 13
        je L_44dc27
        cmp eax, 14
        je L_44dc33
        cmp eax, 15
        je L_44dc3f
        cmp eax, 16
        je L_44dc3f
        cmp eax, 17
        je L_44dbdb
        int 3  // Sprungtabelle 0x44dc54 (18 Einträge), eax vorher geprüft
    L_44dae9:
        mov eax, dword ptr [esi + 0x64]
        mov dword ptr [esi + 0x60], eax
        mov eax, dword ptr [esi + 0x58]
        test al, 0x2
        jnz L_44db20
        and al, 0xfe
        push ecx
        push esi
        mov dword ptr [esi + 0x58], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop esi
        ret
    L_44db07:
        mov edx, dword ptr [esi + 0x64]
        mov dword ptr [esi + 0x184], 0xc
        mov dword ptr [esi + 0x60], edx
        jmp L_44db90
    L_44db19:
        mov dword ptr [esi + 0x60], 0xc
    L_44db20:
        push ecx
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
    L_44db2a:
        pop esi
        ret
    L_44db2c:
        mov eax, dword ptr [esi + 0x58]
        mov edx, dword ptr [esi + 0x64]
        test al, 0x2
        mov dword ptr [esi + 0x60], edx
        mov dword ptr [esi + 0x184], 0xc
        jnz L_44db20
        and al, 0xfe
        push ecx
        push esi
        mov dword ptr [esi + 0x58], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop esi
        ret
    L_44db54:
        push ecx
        push esi
        mov dword ptr [esi + 0x194], 0x2
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop esi
        ret
    L_44db6a:
        push ecx
        push esi
        mov dword ptr [esi + 0x194], 0x0
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop esi
        ret
    L_44db80:
        mov eax, dword ptr [esi + 0x64]
        mov dword ptr [esi + 0x184], 0xc
        mov dword ptr [esi + 0x60], eax
    L_44db90:
        mov edx, dword ptr [esi + 0x58]
        mov eax, dword ptr [esi + 0x54]
        and dh, 0xdf
        add eax, 0x5
        push ecx
        push esi
        mov dword ptr [esi + 0x58], edx
        mov dword ptr [esi + 0x54], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop esi
        ret
    L_44dbae:
        mov edx, dword ptr [esi + 0x64]
        mov dword ptr [esi + 0x60], edx
        jmp L_44dbbc
    L_44dbb6:
        mov eax, dword ptr [esi + 0x64]
        mov dword ptr [esi + 0x60], eax
    L_44dbbc:
        mov eax, dword ptr [esi + 0x58]
        push ecx
        and ah, 0xdf
        push esi
        mov dword ptr [esi + 0x184], 0xc
        mov dword ptr [esi + 0x58], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop esi
        ret
    L_44dbdb:
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_44dbec
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_44dbec:
        mov ecx, dword ptr [esi + 0x2c]
        add eax, 0x25f
        add ecx, 0x20
        push ecx
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop esi
        ret
    L_44dc03:
        mov eax, dword ptr [esi + 0x58]
        mov edx, dword ptr [esi + 0x64]
        test al, 0x2
        mov dword ptr [esi + 0x60], edx
        jnz L_44db2a
        and al, 0xfe
        mov dword ptr [esi + 0x58], eax
        pop esi
        ret
    L_44dc1b:
        mov dword ptr [esi + 0x198], 0x0
        pop esi
        ret
    L_44dc27:
        mov dword ptr [esi + 0x18c], 0x1
        pop esi
        ret
    L_44dc33:
        mov dword ptr [esi + 0x18c], 0x0
        pop esi
        ret
    L_44dc3f:
        push esi
        mov dword ptr [esi + 0x190], 0x0
        call dword ptr [copy_vec_434960]
        add esp, 0x4
        pop esi
        ret
    }
}
RE_HOOK(0x44dad0, anim_event_44dad0, "8b 44 24 08 56 8b 30");

// Ereignisrückruf wie 0x44a590 (eingetragen bei 0x44fe94; Sprungtabelle 0x44fc2c, 18 Fälle): u. a. obj+0x18c = 0xe,
// 0x433d10, 0x44fa80, obj+0x190 und Meldung 0x21b. Rückgabe: EAX wie im Original.
// FUNCTION: STTA 0x44fad0
__declspec(naked) int __cdecl anim_event_44fad0(void* /*unused*/, int* /*ctx*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        push esi
        push edi
        mov esi, dword ptr [eax]
        mov eax, dword ptr [eax + 0x4]
        cmp eax, 0x11
        mov edi, dword ptr [esi + 0x60]
        ja L_44fb31
        cmp eax, 0
        je L_44faea
        cmp eax, 1
        je L_44faf3
        cmp eax, 2
        je L_44fafc
        cmp eax, 3
        je L_44fb78
        cmp eax, 4
        je L_44fb8e
        cmp eax, 5
        je L_44fb64
        cmp eax, 6
        je L_44fb22
        cmp eax, 7
        je L_44fb3e
        cmp eax, 8
        je L_44fb31
        cmp eax, 9
        je L_44fb51
        cmp eax, 10
        je L_44fb64
        cmp eax, 11
        je L_44fb78
        cmp eax, 12
        je L_44faea
        cmp eax, 13
        je L_44fb64
        cmp eax, 14
        je L_44fb31
        cmp eax, 15
        je L_44fbb4
        cmp eax, 16
        je L_44fbdc
        cmp eax, 17
        je L_44fc04
        int 3  // Sprungtabelle 0x44fc2c (18 Einträge), eax vorher geprüft
    L_44faea:
        mov eax, dword ptr [esi + 0x64]
        pop edi
        mov dword ptr [esi + 0x60], eax
        pop esi
        ret
    L_44faf3:
        mov ecx, dword ptr [esi + 0x64]
        pop edi
        mov dword ptr [esi + 0x60], ecx
        pop esi
        ret
    L_44fafc:
        mov edx, dword ptr [esi + 0x64]
        push esi
        mov dword ptr [esi + 0x18c], 0xe
        mov dword ptr [esi + 0x60], edx
        call dword ptr [state_toggle_f8_433d10]
        add esp, 0x4
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44fb22:
        push esi
        call dword ptr [state_toggle_f8_433d10]
        mov eax, dword ptr [esi + 0x64]
        add esp, 0x4
        mov dword ptr [esi + 0x60], eax
    L_44fb31:
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44fb3e:
        mov ecx, dword ptr [esi + 0x64]
        push edi
        push esi
        mov dword ptr [esi + 0x60], ecx
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44fb51:
        mov edx, dword ptr [esi + 0x64]
        push edi
        push esi
        mov dword ptr [esi + 0x60], edx
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44fb64:
        push edi
        push esi
        mov dword ptr [esi + 0x60], 0xc
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44fb78:
        push esi
        call dword ptr [spw_reset_164_44fa80]
        add esp, 0x4
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44fb8e:
        mov eax, dword ptr [esi + 0x58]
        mov ecx, dword ptr [esi + 0x64]
        and ah, 0xdf
        push edi
        push esi
        mov dword ptr [esi + 0x18c], 0xe
        mov dword ptr [esi + 0x60], ecx
        mov dword ptr [esi + 0x58], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44fbb4:
        mov edx, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0x190], 0x0
        push 0x0
        push 0x0
        mov eax, dword ptr [edx + 0xcc]
        push 0x21b
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        ret
    L_44fbdc:
        mov ecx, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0x190], 0x1
        push 0x0
        push 0x0
        mov edx, dword ptr [ecx + 0xcc]
        push 0x21b
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        ret
    L_44fc04:
        mov eax, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0x190], 0x1
        push 0x0
        push 0x0
        mov ecx, dword ptr [eax + 0xcc]
        push 0x21b
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        ret
    }
}
RE_HOOK(0x44fad0, anim_event_44fad0, "8b 44 24 08 56 57");

// Rasterrückruf aus 0x4522f0: anderes Team und Abstand höchstens self+0x88: Richtung normieren, fn_4a5280 und
// Zufallssound 0x247..0x249 (Bit 4 in obj+0x18) bzw. 0x24b..0x24e an obj+0x20. Rückgabe 1.
// FUNCTION: STTA 0x451bc0
__declspec(naked) int __cdecl grid_cb_impact_sound_451bc0(void* /*self*/, void* /*obj*/) {
    __asm {
        sub esp, 0xc
        push ebx
        push esi
        mov esi, dword ptr [esp + 0x1c]
        push edi
        mov edi, dword ptr [esp + 0x1c]
        mov eax, dword ptr [esi + 0x10]
        cmp eax, dword ptr [edi + 0x10]
        jz L_451cfd
        fld dword ptr [esi + 0x20]
        fsub dword ptr [edi + 0x20]
        lea ebx, dword ptr [esi + 0x20]
        fstp dword ptr [esp + 0xc]
        fld dword ptr [esi + 0x24]
        fsub dword ptr [edi + 0x24]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esi + 0x28]
        fsub dword ptr [edi + 0x28]
        fst dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x10]
        faddp st(1), st
        fld dword ptr [esp + 0xc]
        fmul dword ptr [esp + 0xc]
        faddp st(1), st
        fstp dword ptr [esp + 0x20]
        fld dword ptr [edi + 0x88]
        fld st
        fmul st, st(1)
        fld dword ptr [esp + 0x20]
        fcompp
        fnstsw ax
        test ah, 0x41
        fstp st
        jz L_451cfd
        fld dword ptr [esp + 0x20]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jz L_451c5f
        mov dword ptr [esp + 0xc], 0x0
        mov dword ptr [esp + 0x10], 0x0
        mov dword ptr [esp + 0x14], 0x3f800000
        jmp L_451c96
    L_451c5f:
        mov ecx, dword ptr [esp + 0x20]
        push ecx
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x24]
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [esp + 0x24]
        add esp, 0x4
        fld st
        fmul dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0xc]
        fld st
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x14]
    L_451c96:
        mov eax, dword ptr [esp + 0x20]
        lea edx, dword ptr [esp + 0xc]
        push 0x0
        push edx
        push ebx
        push eax
        push esi
        push edi
        call dword ptr [fn_4a5280]
        mov al, byte ptr [esi + 0x18]
        add esp, 0x18
        test al, 0x4
        jz L_451cdd
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        push ebx
        idiv ecx
        add edx, 0x247
        push edx
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov eax, 0x1
        pop edi
        pop esi
        pop ebx
        add esp, 0xc
        ret
    L_451cdd:
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000003
        jns L_451cee
        dec eax
        or eax, 0xfffffffc
        inc eax
    L_451cee:
        add eax, 0x24b
        push ebx
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_451cfd:
        pop edi
        pop esi
        mov eax, 0x1
        pop ebx
        add esp, 0xc
        ret
    }
}
RE_HOOK(0x451bc0, grid_cb_impact_sound_451bc0, "83 ec 0c 53 56 8b 74 24 1c");

// Rasterrückruf (0x454e62 legt ihn vor grid_visit_cells_4a6e40 ab): Richtung und Abstand von ctx+8 zu obj+0x20 (z +
// 0x55c358), dann ctx[1] mal fn_4a5280 und send_235_42df10 an ctx[0]. Rückgabe 1.
// FUNCTION: STTA 0x455860
__declspec(naked) int __cdecl grid_cb_send_235_repeat_455860(void* /*unused*/, void* /*obj*/, int* /*ctx*/) {
    __asm {
        sub esp, 0x18
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x30]
        mov esi, dword ptr [esp + 0x34]
        fld dword ptr [edi + 0x20]
        fld dword ptr [edi + 0x28]
        fadd dword ptr ds:[0x55c358]
        lea ebp, dword ptr [edi + 0x20]
        mov eax, dword ptr [edi + 0x24]
        mov dword ptr [esp + 0x20], eax
        fstp dword ptr [esp + 0x24]
        fcom dword ptr [esi + 0x8]
        fnstsw ax
        test ah, 0x40
        jz L_4558c8
        fld dword ptr [esp + 0x20]
        fcomp dword ptr [esi + 0xc]
        fnstsw ax
        test ah, 0x40
        jz L_4558c8
        fstp st
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x10], 0x0
        mov dword ptr [esp + 0x14], 0x0
        mov dword ptr [esp + 0x18], 0x3f800000
        jmp L_455951
    L_4558c8:
        fsub dword ptr [esi + 0x8]
        push ecx
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x24]
        fsub dword ptr [esi + 0xc]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x28]
        fsub dword ptr [esi + 0x10]
        fst dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x18]
        faddp st(1), st
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        faddp st(1), st
        fstp dword ptr [esp]
        call dword ptr [sqrt_guarded_53c9f0]
        fst dword ptr [esp + 0x34]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jnz L_455940
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [esp + 0x30]
        fld st
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x10]
        fld st
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x18]
    L_455940:
        mov ecx, dword ptr [esp + 0x30]
        push ecx
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x34]
        add esp, 0x4
    L_455951:
        mov eax, dword ptr [esi + 0x4]
        xor ebx, ebx
        test eax, eax
        jbe L_455996
    L_45595a:
        mov ecx, dword ptr [esi + 0x14]
        mov eax, dword ptr [esp + 0x30]
        lea edx, dword ptr [esp + 0x10]
        push 0x0
        push edx
        mov edx, dword ptr [ecx]
        push ebp
        push eax
        push edi
        push edx
        call dword ptr [fn_4a5280]
        mov ecx, dword ptr [edi + 0x1c]
        mov edx, dword ptr [esi + 0x14]
        push 0x1
        push ecx
        mov ecx, dword ptr [edx]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        push eax
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [send_235_42df10]
        mov eax, dword ptr [esi + 0x4]
        add esp, 0x2c
        inc ebx
        cmp ebx, eax
        jc L_45595a
    L_455996:
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0x18
        ret
    }
}
RE_HOOK(0x455860, grid_cb_send_235_repeat_455860, "83 ec 18 53 55 56");

// Nachrichtenfunktion von Tabelleneintrag 0xa4 (Flammenwerfer-Einheit): ohne Zustand weiter an 0x538140; 1 Zustand
// füllen (Sounds 0x256..0x258, Werte, table_5bb148_int(0xf)); 0x23c Flamme über 0x48f550 (Rückgabe 1 oder 0x100); 0x23f
// Abstandstest gegen das Ziel (1 oder 4); 0x216/0x241: 0; sonst weiter an generic_flame_on_message_48f8b0.
// FUNCTION: STTA 0x46c1e0
__declspec(naked) int __cdecl flame_unit_on_message_46c1e0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                           int /*a5*/) {
    __asm {
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0xc]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        test eax, eax
        jnz L_46c21b
        mov ecx, dword ptr [esp + 0x1c]
        mov edx, dword ptr [esp + 0x20]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x30]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0x24]
        push edx
        push ebp
        mov dword ptr [eax + 0x8], ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    L_46c21b:
        mov edi, dword ptr [esp + 0x1c]
        mov esi, dword ptr [eax + 0x8]
        mov ebx, dword ptr [esp + 0x20]
        cmp edi, 0x23c
        ja L_46c2bf
        cmp edi, 0x23c
        jz L_46c29a
        mov eax, edi
        dec eax
        jz L_46c251
        sub eax, 0x215
        jnz L_46c2d1
    L_46c24a:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    L_46c251:
        push 0xf
        mov dword ptr [esi], ebx
        mov dword ptr [esi + 0x54], 0x256
        mov dword ptr [esi + 0x58], 0x257
        mov dword ptr [esi + 0x5c], 0x258
        mov dword ptr [esi + 0x60], 0x3f800000
        mov dword ptr [esi + 0x64], 0x6
        mov dword ptr [esi + 0x68], 0x40400000
        mov dword ptr [esi + 0x6c], 0x3f333333
        mov dword ptr [esi + 0x70], 0x40000000
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        mov dword ptr [esi + 0x40], eax
        jmp L_46c2d1
    L_46c29a:
        mov eax, dword ptr [esp + 0x24]
        mov ecx, dword ptr [esp + 0x20]
        push 0x0
        push eax
        push ecx
        push esi
        call dword ptr [generic_flame_emit_48f550]
        add esp, 0x10
        dec eax
        neg eax
        sbb eax, eax
        and eax, 0xff
        inc eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    L_46c2bf:
        mov eax, edi
        sub eax, 0x23f
        jz L_46c2f5
        sub eax, 0x2
        jz L_46c24a
    L_46c2d1:
        mov ecx, dword ptr [esp + 0x18]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x30]
        mov edx, esp
        push ecx
        push ebp
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], ebx
        mov dword ptr [edx + 0x8], eax
        call dword ptr [generic_flame_on_message_48f8b0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    L_46c2f5:
        mov esi, dword ptr [esi]
        mov ecx, dword ptr [esp + 0x20]
        mov eax, dword ptr [esi + 0xf8]
        fld dword ptr [ecx + 0x20]
        fsub dword ptr [eax + 0x20]
        fld dword ptr [ecx + 0x24]
        fsub dword ptr [eax + 0x24]
        fld dword ptr [ecx + 0x28]
        add eax, 0x20
        fsub dword ptr [eax + 0x8]
        fld dword ptr [esi + 0x88]
        fmul dword ptr ds:[0x55c308]
        fld st(1)
        fmul st, st(2)
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fld st(4)
        fmul st, st(5)
        faddp st(1), st
        fld st(1)
        fmul st, st(2)
        fcompp
        fstp st
        fstp st
        fnstsw ax
        fstp st
        test ah, 0x1
        fstp st
        mov eax, 0x4
        jnz L_46c351
        mov eax, 0x1
    L_46c351:
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
}
RE_HOOK(0x46c1e0, flame_unit_on_message_46c1e0, "53 55 8b 6c 24 0c");

// Rasterrückruf aus 0x4a6010 (ctx = {Radius, Quelle, Faktor}): Meldung 0x21c, sonst innerhalb des Radius 14 Werte der
// Quelle kopieren, Stoß mit dem Abstand skalieren, float_pair_step_4a5660 und Meldung 0x219 an obj. Rückgabe 1.
// FUNCTION: STTA 0x4a6060
__declspec(naked) int __cdecl grid_cb_push_radius_4a6060(int /*a1*/, void* /*obj*/, float* /*ctx*/) {
    __asm {
        sub esp, 0x44
        push ebx
        mov ebx, dword ptr [esp + 0x50]
        push ebp
        push esi
        mov eax, dword ptr [ebx + 0xcc]
        push 0x0
        push 0x0
        push 0x21c
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, 0x1
        jz L_4a61ad
        mov ebp, dword ptr [esp + 0x5c]
        fld dword ptr [ebx + 0x20]
        mov esi, dword ptr [ebp + 0x4]
        fsub dword ptr [esi + 0x18]
        fstp dword ptr [esp + 0xc]
        fld dword ptr [ebx + 0x24]
        fsub dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [ebx + 0x28]
        fsub dword ptr [esi + 0x20]
        fld st
        fmul st, st(1)
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x10]
        faddp st(1), st
        fld dword ptr [esp + 0xc]
        fmul dword ptr [esp + 0xc]
        faddp st(1), st
        fstp dword ptr [esp + 0x58]
        fstp st
        fld dword ptr [ebp]
        fld st
        fmul st, st(1)
        fld dword ptr [esp + 0x58]
        fcompp
        fnstsw ax
        test ah, 0x41
        fstp st
        jz L_4a61ad
        fld dword ptr [esp + 0x58]
        fcomp dword ptr ds:[0x55c324]
        push edi
        mov ecx, 0xe
        lea edi, dword ptr [esp + 0x1c]
        rep movsd
        fnstsw ax
        test ah, 0x41
        pop edi
        jnz L_4a6133
        mov ecx, dword ptr [esp + 0x58]
        push ecx
        call dword ptr [sqrt_guarded_53c9f0]
        fld dword ptr ds:[0x55c30c]
        fdiv st, st(1)
        add esp, 0x4
        mov dword ptr [esp + 0x44], 0x3f800000
        fld st
        fmul dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x40]
        jmp L_4a6139
    L_4a6133:
        fld dword ptr ds:[0x55c324]
    L_4a6139:
        fld dword ptr ds:[0x55c4cc]
        fdiv dword ptr [ebp]
        lea edx, dword ptr [esp + 0x18]
        push 0x0
        push edx
        push ebx
        mov dword ptr [esp + 0x54], 0xffffffff
        fmulp st(1), st
        fadd dword ptr ds:[0x55c30c]
        fld dword ptr [esp + 0x24]
        fmul st, st(1)
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x28]
        fmul st, st(1)
        fstp dword ptr [esp + 0x28]
        fmul dword ptr [ebp + 0x8]
        fld st
        fmul dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0x30]
        fld st
        fmul dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x50]
        fstp dword ptr [esp + 0x38]
        call dword ptr [float_pair_step_4a5660]
        mov ecx, dword ptr [ebx + 0xcc]
        lea eax, dword ptr [esp + 0x24]
        push eax
        push 0x0
        push 0x219
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x1c
    L_4a61ad:
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0x44
        ret
    }
}
RE_HOOK(0x4a6060, grid_cb_push_radius_4a6060, "83 ec 44 53 8b 5c 24 50");

// Rasterrückruf aus 0x4bdb70 und 0x4cfcd0 (Radius 150): Stoß von pos weg, mit dem Abstand schwächer (0x55c490),
// Faktoren 0x55c318 und 0x55c860, über float_pair_step_4a5660 und Meldung 0x219 an obj. Rückgabe 1.
// FUNCTION: STTA 0x4cfd00
__declspec(naked) int __cdecl grid_cb_push_4cfd00(int /*a1*/, void* /*obj*/, const float* /*pos*/) {
    __asm {
        sub esp, 0x50
        push esi
        mov esi, dword ptr [esp + 0x5c]
        test esi, esi
        jz L_4cfe4c
        fld dword ptr [esi + 0x20]
        fld dword ptr [esi + 0x28]
        fadd dword ptr ds:[0x55c358]
        mov ecx, dword ptr [esp + 0x60]
        mov eax, dword ptr [esi + 0x24]
        mov dword ptr [esp + 0x14], eax
        fstp dword ptr [esp + 0x18]
        fld st
        fcomp dword ptr [ecx]
        fnstsw ax
        test ah, 0x40
        jz L_4cfd66
        fld dword ptr [esp + 0x14]
        fcomp dword ptr [ecx + 0x4]
        fnstsw ax
        test ah, 0x40
        jz L_4cfd66
        fstp st
        fld dword ptr ds:[0x55c324]
        mov dword ptr [esp + 0x4], 0x0
        mov dword ptr [esp + 0x8], 0x0
        mov dword ptr [esp + 0xc], 0x3f800000
        jmp L_4cfdca
    L_4cfd66:
        fsub dword ptr [ecx]
        push ecx
        fstp dword ptr [esp + 0x8]
        fld dword ptr [esp + 0x18]
        fsub dword ptr [ecx + 0x4]
        fstp dword ptr [esp + 0xc]
        fld dword ptr [esp + 0x1c]
        fsub dword ptr [ecx + 0x8]
        fst dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp + 0xc]
        fmul dword ptr [esp + 0xc]
        faddp st(1), st
        fld dword ptr [esp + 0x8]
        fmul dword ptr [esp + 0x8]
        faddp st(1), st
        fstp dword ptr [esp]
        call dword ptr [sqrt_guarded_53c9f0]
        fld dword ptr ds:[0x55c30c]
        fdiv st, st(1)
        add esp, 0x4
        fld st
        fmul dword ptr [esp + 0x4]
        fstp dword ptr [esp + 0x4]
        fld st
        fmul dword ptr [esp + 0x8]
        fstp dword ptr [esp + 0x8]
        fmul dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0xc]
    L_4cfdca:
        fmul dword ptr ds:[0x55c490]
        lea ecx, dword ptr [esp + 0x1c]
        push 0x1
        push ecx
        push esi
        fsubr dword ptr ds:[0x55c30c]
        mov dword ptr [esp + 0x30], 0x1
        mov dword ptr [esp + 0x58], 0xffffffff
        fld st
        fmul dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c318]
        fstp dword ptr [esp + 0x34]
        fld st
        fmul dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c318]
        fstp dword ptr [esp + 0x38]
        fld st
        fmul dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c318]
        fstp dword ptr [esp + 0x3c]
        fmul dword ptr ds:[0x55c860]
        fst dword ptr [esp + 0x28]
        fstp dword ptr [esp + 0x2c]
        call dword ptr [float_pair_step_4a5660]
        mov eax, dword ptr [esi + 0xcc]
        lea edx, dword ptr [esp + 0x28]
        push edx
        push 0x0
        push 0x219
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x1c
    L_4cfe4c:
        mov eax, 0x1
        pop esi
        add esp, 0x50
        ret
    }
}
RE_HOOK(0x4cfd00, grid_cb_push_4cfd00, "83 ec 50 56 8b 74 24 5c");

// Ereignisrückruf aus 0x50bd40 (ctx = {p, Index}): bei Index 2 Bit 0x20 in *p setzen, zwei Punkte aus p+0x1c, Knoten
// 0x589a20 und 0x589a1c per 0x541a60 suchen und Meldung 0x92c an global_5b7e88. Rückgabe: EAX wie im Original.
// FUNCTION: STTA 0x50bd80
__declspec(naked) int __cdecl event_cb_spawn_92c_50bd80(void* /*obj*/, int* /*ctx*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        sub esp, 0x84
        push esi
        mov esi, dword ptr [eax]
        mov eax, dword ptr [eax + 0x4]
        sub eax, 0x2
        jnz L_50bf08
        mov eax, dword ptr [esi]
        push edi
        or al, 0x20
        mov edi, dword ptr [esp + 0x90]
        mov dword ptr [esi], eax
        mov eax, dword ptr [esi + 0x1c]
        mov ecx, dword ptr [eax + 0x18]
        mov dword ptr [esp + 0x8], ecx
        mov edx, dword ptr [eax + 0x1c]
        mov dword ptr [esp + 0xc], edx
        mov ecx, dword ptr [eax + 0x20]
        mov dword ptr [esp + 0x10], ecx
        mov dword ptr [esp + 0x14], 0x3f800000
        mov dword ptr [esp + 0x18], 0x0
        mov dword ptr [esp + 0x1c], 0xbf800000
        mov dword ptr [esp + 0x20], 0x0
        mov dword ptr [esp + 0x24], 0x3f800000
        mov edx, dword ptr [eax + 0x18]
        mov dword ptr [esp + 0x28], edx
        mov ecx, dword ptr [eax + 0x1c]
        mov dword ptr [esp + 0x2c], ecx
        mov edx, dword ptr [eax + 0x20]
        lea eax, dword ptr [esp + 0x48]
        lea ecx, dword ptr [esp + 0x4c]
        push eax
        push ecx
        push 0x589a20
        push edi
        mov dword ptr [esp + 0x40], edx
        mov dword ptr [esp + 0x44], 0x3f800000
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0xbf800000
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_50be89
        mov edx, dword ptr [esp + 0x7c]
        mov eax, dword ptr [esp + 0x80]
        mov ecx, dword ptr [esp + 0x84]
        mov dword ptr [esp + 0x28], edx
        mov edx, dword ptr [esp + 0x88]
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0x30], ecx
        mov ecx, dword ptr [esp + 0x50]
        mov dword ptr [esp + 0x34], edx
        mov edx, dword ptr [esp + 0x54]
        mov dword ptr [esp + 0x38], eax
        mov eax, dword ptr [esp + 0x58]
        mov dword ptr [esp + 0x3c], ecx
        mov dword ptr [esp + 0x40], edx
        mov dword ptr [esp + 0x44], eax
    L_50be89:
        lea ecx, dword ptr [esp + 0x48]
        lea edx, dword ptr [esp + 0x4c]
        push ecx
        push edx
        push 0x589a1c
        push edi
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        pop edi
        jz L_50beec
        mov eax, dword ptr [esp + 0x78]
        mov ecx, dword ptr [esp + 0x7c]
        mov edx, dword ptr [esp + 0x80]
        mov dword ptr [esp + 0x4], eax
        mov eax, dword ptr [esp + 0x84]
        mov dword ptr [esp + 0x8], ecx
        mov ecx, dword ptr [esp + 0x68]
        mov dword ptr [esp + 0xc], edx
        mov edx, dword ptr [esp + 0x6c]
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [esp + 0x70]
        mov dword ptr [esp + 0x14], ecx
        mov ecx, dword ptr [esp + 0x74]
        mov dword ptr [esp + 0x18], edx
        mov dword ptr [esp + 0x1c], eax
        mov dword ptr [esp + 0x20], ecx
    L_50beec:
        mov edx, dword ptr [esi + 0x3c]
        lea eax, dword ptr [esp + 0x4]
        push edx
        push eax
        push 0x92c
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_50bf08:
        pop esi
        add esp, 0x84
        ret
    }
}
RE_HOOK(0x50bd80, event_cb_spawn_92c_50bd80, "8b 44 24 08 81 ec 84 00 00 00");

// Wie 0x4cfd00 mit anderen Faktoren (Rasterabfrage aus 0x50ca00, Radius 150). Rückgabe 1.
// FUNCTION: STTA 0x50ca30
__declspec(naked) int __cdecl grid_cb_push_50ca30(int /*a1*/, void* /*obj*/, const float* /*pos*/) {
    __asm {
        sub esp, 0x50
        push esi
        mov esi, dword ptr [esp + 0x5c]
        test esi, esi
        jz L_50cb7c
        fld dword ptr [esi + 0x20]
        fld dword ptr [esi + 0x28]
        fadd dword ptr ds:[0x55c358]
        mov ecx, dword ptr [esp + 0x60]
        mov eax, dword ptr [esi + 0x24]
        mov dword ptr [esp + 0x14], eax
        fstp dword ptr [esp + 0x18]
        fld st
        fcomp dword ptr [ecx]
        fnstsw ax
        test ah, 0x40
        jz L_50ca96
        fld dword ptr [esp + 0x14]
        fcomp dword ptr [ecx + 0x4]
        fnstsw ax
        test ah, 0x40
        jz L_50ca96
        fstp st
        fld dword ptr ds:[0x55c324]
        mov dword ptr [esp + 0x4], 0x0
        mov dword ptr [esp + 0x8], 0x0
        mov dword ptr [esp + 0xc], 0x3f800000
        jmp L_50cafa
    L_50ca96:
        fsub dword ptr [ecx]
        push ecx
        fstp dword ptr [esp + 0x8]
        fld dword ptr [esp + 0x18]
        fsub dword ptr [ecx + 0x4]
        fstp dword ptr [esp + 0xc]
        fld dword ptr [esp + 0x1c]
        fsub dword ptr [ecx + 0x8]
        fst dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp + 0xc]
        fmul dword ptr [esp + 0xc]
        faddp st(1), st
        fld dword ptr [esp + 0x8]
        fmul dword ptr [esp + 0x8]
        faddp st(1), st
        fstp dword ptr [esp]
        call dword ptr [sqrt_guarded_53c9f0]
        fld dword ptr ds:[0x55c30c]
        fdiv st, st(1)
        add esp, 0x4
        fld st
        fmul dword ptr [esp + 0x4]
        fstp dword ptr [esp + 0x4]
        fld st
        fmul dword ptr [esp + 0x8]
        fstp dword ptr [esp + 0x8]
        fmul dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0xc]
    L_50cafa:
        fmul dword ptr ds:[0x55c490]
        lea ecx, dword ptr [esp + 0x1c]
        push 0x1
        push ecx
        push esi
        fsubr dword ptr ds:[0x55c30c]
        mov dword ptr [esp + 0x30], 0x1
        mov dword ptr [esp + 0x58], 0xffffffff
        fld st
        fmul dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c524]
        fstp dword ptr [esp + 0x34]
        fld st
        fmul dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c524]
        fstp dword ptr [esp + 0x38]
        fld st
        fmul dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c524]
        fstp dword ptr [esp + 0x3c]
        fmul dword ptr ds:[0x55c878]
        fst dword ptr [esp + 0x28]
        fstp dword ptr [esp + 0x2c]
        call dword ptr [float_pair_step_4a5660]
        mov eax, dword ptr [esi + 0xcc]
        lea edx, dword ptr [esp + 0x28]
        push edx
        push 0x0
        push 0x219
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x1c
    L_50cb7c:
        mov eax, 0x1
        pop esi
        add esp, 0x50
        ret
    }
}
RE_HOOK(0x50ca30, grid_cb_push_50ca30, "83 ec 50 56 8b 74 24 5c");

// Zeichenrückruf (0x525d04 trägt ihn per sorted_entry_add_38_535c60 ein): Grundelement über 0x51d490, Text 0x3eb/0x3ec
// und die Ziffern 0 bis 10 (Format 0x5610d4) an den Positionen der Liste, Rahmen und Kinder über 0x4054b0. Rückgabe 1.
// FUNCTION: STTA 0x5263a0
__declspec(naked) int __cdecl widget_draw_5263a0(void* /*a1*/, void* /*a2*/, void* /*w*/) {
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
        mov ebx, dword ptr [eax + 0xc]
        mov eax, dword ptr [eax]
        push eax
        push edi
        call dword ptr [list58_call_53a780_53b030]
        mov ecx, dword ptr [esi + 0xc]
        push 0x1
        push 0x0
        mov edx, dword ptr [ecx]
        push edx
        call dword ptr [list_58_find_next_by_key_539f20]
        mov esi, eax
        mov eax, dword ptr [ebp + 0x24]
        add esp, 0x2c
        test eax, eax
        jnz L_5263fb
        push 0x3eb
        jmp L_526400
    L_5263fb:
        push 0x3ec
    L_526400:
        call dword ptr [locale_get_string]
        mov ecx, eax
        mov eax, dword ptr [esi + 0x14]
        fild dword ptr [esi + 0x10]
        cdq
        add esp, 0x4
        sub eax, edx
        mov edx, dword ptr [esi + 0xc]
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
        add esp, 0x1c
        xor esi, esi
    L_526446:
        lea eax, dword ptr [esi + 0xa]
        push eax
        push 0x0
        push ebx
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0xc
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
        push esi
        push 0x5610d4
        call dword ptr [va_format]
        add esp, 0x8
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push edi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        add esp, 0x1c
        inc esi
        cmp esi, 0xb
        jl L_526446
        fild dword ptr [ebx + 0x50]
        push 0x3fc00000
        push ecx
        fmul dword ptr ds:[0x55c308]
        fsubr dword ptr ds:[0x55c708]
        fstp dword ptr [esp]
        fild dword ptr [ebx + 0x4c]
        push ecx
        fmul dword ptr ds:[0x55c308]
        fsubr dword ptr ds:[0x55c70c]
        fstp dword ptr [esp]
        push ebx
        push edi
        call dword ptr [list58_call_53a780_53b030]
        mov ecx, dword ptr [ebp + 0x18]
        push -0x1
        push ecx
        push edi
        call dword ptr [input_dispatch_833_all_4054b0]
        add esp, 0x20
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
}
RE_HOOK(0x5263a0, widget_draw_5263a0, "8b 44 24 0c 8b 54 24 08");

// Zeichenrückruf (0x530849 trägt ihn per sorted_entry_add_38_535c60 ein): Grundelement über send_cmd_35fff_4cdac0; bei
// w+8+0x1c == 1 Rahmen am rechten Rand (Breite aus display_get()+0x10 minus +0x4c), y per Meldung 0x1215 an
// global_5b7ffc, Bild und optional Text locale_get_string(+0x44). Rückgabe 1.
// FUNCTION: STTA 0x530ae0
__declspec(naked) int __cdecl widget_draw_530ae0(void* /*a1*/, void* /*a2*/, void* /*w*/) {
    __asm {
        mov eax, dword ptr [esp + 0xc]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0xc]
        push esi
        mov esi, dword ptr [eax + 0x8]
        push edi
        push eax
        mov eax, dword ptr [esp + 0x1c]
        push eax
        push ebp
        call dword ptr [send_cmd_35fff_4cdac0]
        mov ecx, dword ptr [esi + 0x1c]
        mov eax, 0x1
        add esp, 0xc
        cmp ecx, eax
        jnz L_530c27
        call dword ptr [display_get]
        fld dword ptr [eax + 0x10]
        call dword ptr [__ftol]
        mov ecx, dword ptr [esi + 0x28]
        mov ebx, eax
        push 0x0
        mov edx, dword ptr [ecx + 0x4c]
        sub ebx, edx
        lea edx, dword ptr [esp + 0x20]
        push edx
        push 0x1215
        mov dword ptr [esp + 0x24], ebx
        call dword ptr [global_5b7ffc_get]
        push eax
        call dword ptr [input_dispatch]
        fild dword ptr [esp + 0x28]
        mov eax, dword ptr [esp + 0x2c]
        mov edx, dword ptr [esi + 0x28]
        push 0x40000000
        push eax
        fstp dword ptr [esp + 0x30]
        mov ecx, dword ptr [esp + 0x30]
        push ecx
        push edx
        push ebp
        call dword ptr [list58_call_53a780_53b030]
        fld dword ptr [esi + 0x38]
        fmul dword ptr ds:[0x55c314]
        mov edi, dword ptr [esi + 0x2c]
        add esp, 0x24
        call dword ptr [__ftol]
        fild dword ptr [edi + 0x10]
        and eax, 0xff
        shl eax, 0x18
        fadd dword ptr [esp + 0x1c]
        or eax, 0xffffff
        push eax
        push 0x3fc00000
        push ecx
        mov eax, dword ptr [esi + 0x30]
        fstp dword ptr [esp]
        fild dword ptr [edi + 0xc]
        push ecx
        fadd dword ptr [esp + 0x28]
        fstp dword ptr [esp]
        push eax
        push ebp
        call dword ptr [quad_submit_53a900]
        mov eax, dword ptr [esi + 0x44]
        add esp, 0x18
        test eax, eax
        jz L_530c22
        mov ecx, dword ptr [esi + 0x28]
        push 0x2
        push 0x0
        push ecx
        call dword ptr [list_58_find_next_by_key_539f20]
        fld dword ptr [esi + 0x38]
        fmul dword ptr ds:[0x55c314]
        add esp, 0xc
        mov edi, eax
        call dword ptr [__ftol]
        fild dword ptr [edi + 0x10]
        mov edx, dword ptr [edi + 0x14]
        and eax, 0xff
        shl eax, 0x18
        fadd dword ptr [esp + 0x1c]
        or eax, 0xcfe1ff
        push eax
        mov eax, dword ptr [edi + 0xc]
        push 0x3f800000
        add edx, eax
        push ecx
        mov eax, dword ptr [esi + 0x44]
        add edx, ebx
        fstp dword ptr [esp]
        mov dword ptr [esp + 0x24], edx
        push ecx
        fild dword ptr [esp + 0x28]
        fstp dword ptr [esp]
        push eax
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push ebp
        call dword ptr [string_draw_minus_width_shadow_538860]
        add esp, 0x1c
    L_530c22:
        mov eax, 0x1
    L_530c27:
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
}
RE_HOOK(0x530ae0, widget_draw_530ae0, "8b 44 24 0c 53 55");

// Zeichenrückruf (0x530f02 trägt ihn per sorted_entry_add_38_535c60 ein): Grundelement über 0x52c2a0, Rahmen, Titel und
// Text (0x5386e0, 0x538c40) und das Bild des besten Platzes (0x4affd0, 0x4aebb0) über quad_submit_53a900. Rückgabe 1.
// FUNCTION: STTA 0x531220
__declspec(naked) int __cdecl widget_draw_531220(void* /*a1*/, void* /*a2*/, void* /*w*/) {
    __asm {
        push ecx
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x20]
        mov esi, dword ptr [edi + 0x8]
        call dword ptr [global_5b7ff8_get]
        mov ebp, eax
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [best_slot_le6_4affd0]
        mov ecx, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x14], eax
        mov eax, dword ptr [ebp + 0xc]
        push edi
        mov edi, dword ptr [esp + 0x20]
        push ecx
        mov ebx, dword ptr [eax + 0x8]
        push edi
        call dword ptr [send_35fff_table560990_0_52c2a0]
        mov edx, dword ptr [esi + 0x20]
        mov eax, dword ptr [esi + 0x1c]
        push 0x40000000
        push edx
        push eax
        push ebx
        push edi
        call dword ptr [list58_call_53a780_53b030]
        mov ecx, dword ptr [ebp + 0x10]
        push -0x1
        mov edx, dword ptr [ecx + 0x8]
        push edx
        push edi
        call dword ptr [input_dispatch_833_all_4054b0]
        push 0x2
        push 0x0
        push ebx
        call dword ptr [list_58_find_next_by_key_539f20]
        push 0x3
        push 0x0
        push ebx
        mov ebp, eax
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x48
        fild dword ptr [ecx + 0x10]
        mov eax, dword ptr [ecx + 0x14]
        push 0xffff0000
        cdq
        fadd dword ptr [esi + 0x20]
        push 0x3fc00000
        sub eax, edx
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fiadd dword ptr [ecx + 0xc]
        fadd dword ptr [esi + 0x1c]
        call dword ptr [__ftol]
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [esi + 0x2c]
        fild dword ptr [esp + 0x2c]
        push ecx
        fstp dword ptr [esp]
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push edi
        call dword ptr [string_draw_minus_scaled_width_5386e0]
        fild dword ptr [ebp + 0x10]
        add esp, 0x1c
        fadd dword ptr [esi + 0x20]
        push 0xffcfe1ff
        push 0x3fc00000
        push ecx
        fstp dword ptr [esp]
        fild dword ptr [ebp + 0xc]
        push ecx
        fadd dword ptr [esi + 0x1c]
        fstp dword ptr [esp]
        fild dword ptr [ebp + 0x18]
        push ecx
        fstp dword ptr [esp]
        fild dword ptr [ebp + 0x14]
        push ecx
        lea ecx, dword ptr [esi + 0x30]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [global_5b1910_get]
        push eax
        push edi
        call dword ptr [text_draw_until_width_538c40]
        push 0x1
        push 0x0
        push ebx
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ebp, dword ptr [esp + 0x40]
        mov ebx, eax
        lea edx, dword ptr [ebp + 0x48]
        push edx
        call dword ptr [entry_kind_check_4aeca0]
        add esp, 0x34
        push eax
        mov eax, dword ptr [ebp + 0x84]
        push eax
        call dword ptr [table_592488_entry]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7ff0_get]
        push eax
        call dword ptr [renderer_view_reset_4aebb0]
        fild dword ptr [ebx + 0x10]
        add esp, 0xc
        fadd dword ptr [esi + 0x20]
        push -0x1
        push 0x3fc00000
        push ecx
        fstp dword ptr [esp]
        fild dword ptr [ebx + 0xc]
        push ecx
        fadd dword ptr [esi + 0x1c]
        fstp dword ptr [esp]
        push eax
        push edi
        call dword ptr [quad_submit_53a900]
        add esp, 0x18
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        pop ecx
        ret
    }
}
RE_HOOK(0x531220, widget_draw_531220, "51 53 55 56 57 8b 7c 24 20");

// Rückruf der sortierten Liste (eingetragen per sorted_entry_add_38_535c60 bei 0x4ee172, 0x52296c, 0x52d977). Mit
// Zeitmessung (Slot 3): Kamera-Matrizen von view+0x54+8 nach 0x862820/0x8628a0, Quaternion und Position in den
// Stapelpuffer (0x2de4 Byte, _chkstk), Globals 0x5c69ec/0x5be670/0x5c4f48 setzen; liefern die Rückrufe +0x8c und +0x78
// des Objekts aus 0x5c69ec+0x74+8 beide 1, zwei Werte nach 0x5ad100/0x5ad104; dann objects_frustum_cull_540ce0.
// Rückgabe -1.
// FUNCTION: STTA 0x540b50
__declspec(naked) int __cdecl scene_cull_profiled_540b50(void* /*view*/, void* /*ctx*/) {
    __asm {
        mov eax, 0x2de4
        call dword ptr [fn_54e710]
        push ebp
        push 0x3
        push 0x0
        call dword ptr [system_get]
        add esp, 0x4
        push eax
        call dword ptr [profile_begin]
        mov ebp, dword ptr [esp + 0x2df4]
        add esp, 0x8
        test ebp, ebp
        jz L_540c8e
        mov eax, dword ptr [esp + 0x2df0]
        test eax, eax
        jz L_540c8e
        mov eax, dword ptr [ebp + 0x54]
        test eax, eax
        jz L_540c8e
        push ebx
        mov ebx, dword ptr [eax + 0x8]
        push esi
        push edi
        lea esi, dword ptr [ebx + 0x1c]
        mov ecx, 0x10
        mov edi, 0x862820
        lea eax, dword ptr [esp + 0x870]
        rep movsd
        lea esi, dword ptr [ebx + 0x5c]
        mov ecx, 0x10
        mov edi, 0x8628a0
        push eax
        rep movsd
        call dword ptr [matrix3_matrix4_identity_53d720]
        mov eax, dword ptr [esp + 0x874]
        lea ecx, dword ptr [eax + eax*2]
        shl ecx, 0x5
        lea esi, dword ptr [esp + ecx*1 + 0x878]
        lea edx, dword ptr [esi + 0xc]
        push edx
        push 0x8628a0
        call dword ptr [matrix_to_quat_53cc50]
        mov ecx, dword ptr ds:[0x8628d0]
        mov eax, esi
        lea edi, dword ptr [esi + 0x20]
        mov esi, 0x8628a0
        mov dword ptr [eax], ecx
        mov edx, dword ptr ds:[0x8628d4]
        add esp, 0xc
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr ds:[0x8628d8]
        mov dword ptr [eax + 0x8], ecx
        mov ecx, 0x10
        rep movsd
        mov eax, dword ptr [ebp + 0x50]
        mov ebx, dword ptr [ebx]
        mov dword ptr ds:[0x5c69ec], eax
        mov dword ptr ds:[0x5be670], ebp
        mov edx, dword ptr [eax + 0x74]
        mov esi, dword ptr [edx + 0x8]
        test esi, esi
        jz L_540c6a
        lea eax, dword ptr [esp + 0x70]
        push eax
        call dword ptr [esi + 0x8c]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_540c6a
        lea ecx, dword ptr [esp + 0x10]
        push ecx
        call dword ptr [esi + 0x78]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_540c6a
        mov edx, dword ptr [esp + 0x18]
        mov eax, dword ptr [esp + 0x14]
        mov dword ptr ds:[0x5ad100], edx
        mov dword ptr ds:[0x5ad104], eax
    L_540c6a:
        mov ecx, dword ptr [esp + 0x2dfc]
        lea eax, dword ptr [esp + 0x870]
        push eax
        push ebx
        mov edx, dword ptr [ecx + 0x30]
        mov dword ptr ds:[0x5c4f48], edx
        call dword ptr [objects_frustum_cull_540ce0]
        add esp, 0x8
        pop edi
        pop esi
        pop ebx
    L_540c8e:
        push 0x3
        push 0x0
        call dword ptr [system_get]
        add esp, 0x4
        push eax
        call dword ptr [profile_end]
        add esp, 0x8
        or eax, 0xffffffff
        pop ebp
        add esp, 0x2de4
        ret
    }
}
RE_HOOK(0x540b50, scene_cull_profiled_540b50, "b8 e4 2d 00 00 e8 b6 db 00 00");
