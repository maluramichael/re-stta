// Nachbauten aus Welle 23, Paket 2: Rückrufe, die nur als Direktwert vorkommen (Raster- und Listenrückrufe,
// Nachrichtenfunktionen von Tabelleneinträgen, Ereignis- und Zeichenrückrufe), Beleg ghidra/dump.py <adresse>.
// Alle als naked asm 1:1 aus der Disassembly (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix, Aufrufe über re::orig-Zeiger, Sprunglängen, Sprungtabellen als cmp/je-Kette). Grund für asm
// auch bei reiner Ganzzahl-Logik: die Aufrufer erreichen sie über Funktionszeiger, Stapel, RET-Form und EAX beim RET
// bleiben so exakt gleich. Direktwerte mit eigenen Codeadressen (push 0x43f9f0, push 0x4fe320) bleiben Exe-Adressen,
// der Hook leitet sie auf den Nachbau.
#include "re.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include "switch_tables.h"

namespace {
auto* const locale_get_string = re::orig<const char* __cdecl(int)>(0x401730);
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
auto* const renderer_table = re::orig<uint8_t* __cdecl()>(0x402460);
auto* const font_get_402d70 = re::orig<int* __cdecl(int)>(0x402d70);
auto* const table_560990_entry = re::orig<void* __cdecl(int)>(0x403600);
auto* const input_dispatch_833_all_4054b0 = re::orig<int __cdecl(void*, void*, void*)>(0x4054b0);
auto* const send_235_42df10 = re::orig<int __cdecl(void*, int, int, int, int)>(0x42df10);
auto* const state_toggle_f8_433d10 = re::orig<void __cdecl(void* p)>(0x433d10);
auto* const cycle_counter_433e80 = re::orig<void* __cdecl(void* p)>(0x433e80);
auto* const release_target_effects_433f10 = re::orig<void* __cdecl(void* p)>(0x433f10);
auto* const copy_vec_434960 = re::orig<void* __cdecl(void* obj)>(0x434960);
auto* const offer_target_clear_43ea10 = re::orig<int __cdecl(void*)>(0x43ea10);
auto* const flags58_clear_43ea80 = re::orig<void* __cdecl(void* p)>(0x43ea80);
auto* const pow_slot_set_first_free_4587e0 = re::orig<int __cdecl(int, const void*, unsigned)>(0x4587e0);
auto* const cast_vector_from_quat_4704a0 = re::orig<void __cdecl(int, int)>(0x4704a0);
auto* const angle_inside_cone_478440 = re::orig<int __cdecl(void* a, float* b)>(0x478440);
auto* const counters_differ_47a590 = re::orig<int __cdecl()>(0x47a590);
auto* const list_foreach_others_48d950 = re::orig<int __cdecl(void*, int, void*, void*)>(0x48d950);
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const list_move_back_14_497300 = re::orig<int __cdecl(void*, void*)>(0x497300);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const dispatch_113_49ade0 = re::orig<int __cdecl(int, int)>(0x49ade0);
auto* const unit_type_index_by_name_49b890 = re::orig<int __cdecl(const char*)>(0x49b890);
auto* const fn_4a5280 = re::orig<int __cdecl(void*, void*, uint32_t, const void*, const void*, int)>(0x4a5280);
auto* const is_33_36_or_39_3b_4a5730 = re::orig<int __cdecl(int)>(0x4a5730);
auto* const global_5b7b3c_get = re::orig<int __cdecl()>(0x4b08d0);
auto* const global_5b7ec8_get = re::orig<int __cdecl()>(0x4edae0);
auto* const global_5b7ee4_get = re::orig<int __cdecl()>(0x4eff80);
auto* const global_5b7ec4_get = re::orig<void* __cdecl()>(0x4f0020);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const point_add_scaled_4f7440 = re::orig<int __cdecl(uint8_t* p, const float* v, int c, int d, int e)>(0x4f7440);
auto* const heap_free_field8_4fa920 = re::orig<int __cdecl(void* p)>(0x4fa920);
auto* const params_init_by_type_4fe3f0 = re::orig<int __cdecl(void* p, unsigned idx)>(0x4fe3f0);
auto* const smoke_created_501250 = re::orig<int __cdecl(const float* p)>(0x501250);
auto* const retrievalboat_on_message_5048a0 =
    re::orig<int __cdecl(uint8_t* obj, int a2, uint32_t msg, int a4, int* a5)>(0x5048a0);
auto* const ground_height_max_5061e0 = re::orig<float __cdecl(const float* p)>(0x5061e0);  // Rückgabe in ST0
auto* const sound_effect_slots_setup_50cd10 = re::orig<void __cdecl(uint8_t* p)>(0x50cd10);
auto* const objects_create_3_50cf10 = re::orig<int __cdecl(uint8_t* p)>(0x50cf10);
auto* const stss_set_terran_mode_51a9b0 = re::orig<int __cdecl(void*, void*)>(0x51a9b0);
auto* const table_entry_by_name_51bb70 = re::orig<char* __cdecl(uint8_t*, const char*)>(0x51bb70);
auto* const entries_resolve_type8_pairs_51ca70 = re::orig<int __cdecl(int, uint32_t, int)>(0x51ca70);
auto* const obj_inner_get_14_18_51cb40 = re::orig<int __cdecl(void*, int*, int*)>(0x51cb40);
auto* const send_35fff_table560990_7_51d490 = re::orig<int __cdecl(uint8_t* p1, uint8_t* p2)>(0x51d490);
auto* const draw_list_rects_51d550 = re::orig<int __cdecl(int a0, void* p)>(0x51d550);
auto* const panel_434_draw_51d900 = re::orig<int __cdecl(void* dst, uint8_t* p)>(0x51d900);
auto* const crossfade_texts_draw_51dc70 = re::orig<int __cdecl(void* view, uint8_t* p)>(0x51dc70);
auto* const draw_slot_icons_520a00 = re::orig<void __cdecl(void* p1, uint8_t* self)>(0x520a00);
auto* const send_35fff_table560990_9_5239f0 = re::orig<int __cdecl(uint8_t* p1, uint8_t* p2)>(0x5239f0);
auto* const unit_stats_compare_draw_524e90 = re::orig<int __cdecl(uint8_t* view, uint8_t* p)>(0x524e90);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const bt_fatal = re::orig<void __cdecl(const char*, ...)>(0x531f30);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);  // Rückgabe in ST0
auto* const timer_delete = re::orig<void __cdecl(void* timer)>(0x537560);
auto* const timer_add_537610 = re::orig<int __cdecl(void*, int, int, int)>(0x537610);
auto* const message_deliver = re::orig<int __cdecl(int to, int data, int kind, int a, int b)>(0x537db0);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const string_sum_table_1c_5384b0 = re::orig<int __cdecl(int, const char*)>(0x5384b0);
auto* const global_5bcb18_set = re::orig<void __cdecl(int value)>(0x538540);
auto* const string_draw_5386a0 = re::orig<int __cdecl(int, int, const char*, float, float, float, uint32_t)>(0x5386a0);
auto* const string_draw_minus_scaled_width_5386e0 =
    re::orig<int __cdecl(void*, int, int, float, float, uint32_t, uint32_t)>(0x5386e0);
auto* const list_58_find_next_by_key_539f20 = re::orig<int __cdecl(int, int, int)>(0x539f20);
auto* const list58_call_53a780_53b030 = re::orig<int __cdecl(void*, uint8_t*, float, float, uint32_t)>(0x53b030);
auto* const list_next = re::orig<void* __cdecl(void* list, void* node)>(0x53bf90);
auto* const list_first = re::orig<void* __cdecl(void* list)>(0x53c140);
auto* const matrix_stack_push_mul_53c870 = re::orig<void* __cdecl(void*, const void*)>(0x53c870);
auto* const stack64_pop_53c8d0 = re::orig<int __cdecl(void*)>(0x53c8d0);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);     // Rückgabe in ST0
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);  // Rückgabe in ST0
auto* const quat_mul_53cef0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53cef0);
auto* const euler_xyz_to_quat_53d170 = re::orig<void __cdecl(const float*, float*)>(0x53d170);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const ray_sphere_tree_trace_549420 =
    re::orig<int __cdecl(int g, const float* origin, const float* dir, float dist, void* out, float* d2)>(0x549420);
auto* const bsp_render_walk_54aeb0 = re::orig<void __cdecl(uint32_t node)>(0x54aeb0);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);  // nimmt ST0, Ergebnis in EAX
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const strcmpi_crt = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
auto* const fn_55ba20 = re::orig<int __cdecl(const char*, const char*, int)>(0x55ba20);
}  // namespace

// Rasterrückruf (0x4a6e40, Aufrufer text_49.cpp): liegt b näher an a als die Summe der Radien (Abstand² gegen
// (2 * b+0xa4 + a+0x88) * a+0x88 + b+0xa4², x87) und passt die Maske 0x5b4634/0x5b4638, dann b+0x40 |= a+0x14 und b in
// die Ausgabeliste des Kontexts ctx (+4 Feld, +0xc Zähler bis *ctx+8). Rückgabe immer 1.
// FUNCTION: STTA 0x497ac0
__declspec(naked) int __cdecl grid_collect_in_range_497ac0(void* /*a*/, void* /*b*/, void* /*ctx*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x8]
        mov edx, dword ptr [esp + 0x4]
        push esi
        fld dword ptr [ecx + 0x20]
        fsub dword ptr [edx + 0x20]
        fld dword ptr [ecx + 0x24]
        fsub dword ptr [edx + 0x24]
        fld dword ptr [ecx + 0x28]
        fsub dword ptr [edx + 0x28]
        fld dword ptr [ecx + 0xa4]
        fld dword ptr [ecx + 0xa4]
        fadd st, st
        fadd dword ptr [edx + 0x88]
        fmul dword ptr [edx + 0x88]
        fld st(1)
        fmul st, st(2)
        faddp st(1), st
        fld st(2)
        fmul st, st(3)
        fld st(4)
        fmul st, st(5)
        faddp st(1), st
        fld st(5)
        fmul st, st(6)
        faddp st(1), st
        fcompp
        fstp st
        fstp st
        fnstsw ax
        fstp st
        test ah, 0x1
        fstp st
        jz L_497b57
        mov eax, dword ptr ds:[0x5b4634]
        test eax, eax
        jz L_497b31
        mov eax, dword ptr ds:[0x5b4638]
        mov esi, dword ptr [ecx + 0x14]
        _emit 0x85
        _emit 0xf0  // TEST EAX,ESI (Kodierung wie im Original)
        jnz L_497b57
    L_497b31:
        mov edx, dword ptr [edx + 0x14]
        mov eax, dword ptr [ecx + 0x40]
        or eax, edx
        mov dword ptr [ecx + 0x40], eax
        mov eax, dword ptr [esp + 0x10]
        mov edx, dword ptr [eax + 0xc]
         // ABWEICHUNG (#3989): Das Original (0x497b31) schreibt vor der Prüfung, bei voller Liste hinter das Fenster.
        mov esi, dword ptr [eax + 0x8]
        cmp edx, dword ptr [esi]
        jae L_497b57
        mov esi, dword ptr [eax + 0x4]
        mov dword ptr [esi + edx*4], ecx
        inc edx
        mov dword ptr [eax + 0xc], edx
    L_497b57:
        mov eax, 0x1
        pop esi
        ret
    }
}
RE_HOOK(0x497ac0, grid_collect_in_range_497ac0, "8b 4c 24 08 8b 54 24 04");

// Rückruf für list_foreach_others_48d950 (Aufrufer text_43.cpp): Name node+0x44 beginnt mit "PE_" bei Modus ctx[4] == 1
// bzw. "PS_" bei Modus 0 (0x55ba20, 3 Zeichen): Treffer ctx[3] = node. Sonst rekursiv über die Nachbarn von node
// (Kontext ctx[1] = ctx[0], ctx[2] = node, ctx[3] = 0). Treffer: ctx[3] = node, Rückgabe 0 (Abbruch), sonst 1.
// FUNCTION: STTA 0x43f9f0
__declspec(naked) int __cdecl node_search_by_prefix_43f9f0(void* /*list*/, void* /*node*/, void* /*unused*/,
                                                           int* /*ctx*/) {
    __asm {
        mov eax, dword ptr [esp + 0x10]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x10]
        push 0x3
        push 0x564880
        lea esi, dword ptr [edi + 0x44]
        mov dword ptr [esp + 0x20], eax
        push esi
        call dword ptr [fn_55ba20]
        add esp, 0xc
        test eax, eax
        jnz L_43fa1f
        mov eax, dword ptr [esp + 0x18]
        cmp dword ptr [eax + 0x10], 0x1
        jz L_43fa3e
    L_43fa1f:
        push 0x3
        push 0x56487c
        push esi
        call dword ptr [fn_55ba20]
        add esp, 0xc
        test eax, eax
        mov eax, dword ptr [esp + 0x18]
        jnz L_43fa43
        mov ecx, dword ptr [eax + 0x10]
        test ecx, ecx
        jnz L_43fa43
    L_43fa3e:
        mov dword ptr [eax + 0xc], edi
        jmp L_43fa74
    L_43fa43:
        mov ecx, dword ptr [eax]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [esp + 0x18]
        lea ecx, dword ptr [esp + 0x18]
        mov dword ptr [edx + 0x8], edi
        mov eax, dword ptr [esp + 0x18]
        push ecx
        push 0x43f9f0
        mov dword ptr [eax + 0xc], 0x0
        mov edx, dword ptr ds:[0x5d20fc]
        push edi
        push edx
        call dword ptr [list_foreach_others_48d950]
        add esp, 0x10
    L_43fa74:
        mov eax, dword ptr [esp + 0x18]
        mov ecx, dword ptr [eax + 0xc]
        test ecx, ecx
        jz L_43fa87
        mov dword ptr [eax + 0xc], edi
        pop edi
        xor eax, eax
        pop esi
        ret
    L_43fa87:
        pop edi
        mov eax, 0x1
        pop esi
        ret
    }
}
RE_HOOK(0x43f9f0, node_search_by_prefix_43f9f0, "8b 44 24 10 56 57");

// Ereignisrückruf mit Kontext (Objekt, Index): je Index (Sprungtabelle 0x443c68, 7 Fälle, hier cmp/je-Kette) Zustand
// obj+0x60 = obj+0x64 oder 0xc, teils 0x433d10 und obj+0x170 = 7, danach meist flags58_clear_43ea80(obj, alter
// Zustand). Rückgabe: EAX wie im Original.
// FUNCTION: STTA 0x443bc0
__declspec(naked) int __cdecl anim_event_443bc0(void* /*unused*/, int* /*ctx*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        push esi
        push edi
        mov esi, dword ptr [eax]
        mov eax, dword ptr [eax + 0x4]
        cmp eax, 0x6
        mov edi, dword ptr [esi + 0x60]
        ja L_443c58
        cmp eax, 0
        je L_443bde
        cmp eax, 1
        je L_443be7
        cmp eax, 2
        je L_443c58
        cmp eax, 3
        je L_443bf0
        cmp eax, 4
        je L_443c0f
        cmp eax, 5
        je L_443c23
        cmp eax, 6
        je L_443c49
        int 3  // Sprungtabelle 0x443c68 (7 Einträge), eax vorher geprüft
    L_443bde:
        mov eax, dword ptr [esi + 0x64]
        pop edi
        mov dword ptr [esi + 0x60], eax
        pop esi
        ret
    L_443be7:
        mov ecx, dword ptr [esi + 0x64]
        pop edi
        mov dword ptr [esi + 0x60], ecx
        pop esi
        ret
    L_443bf0:
        mov eax, dword ptr [esi + 0x58]
        mov edx, dword ptr [esi + 0x64]
        test al, 0x2
        mov dword ptr [esi + 0x60], edx
        jnz L_443c58
        and al, 0xfe
        push edi
        push esi
        mov dword ptr [esi + 0x58], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_443c0f:
        push edi
        push esi
        mov dword ptr [esi + 0x60], 0xc
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_443c23:
        mov eax, dword ptr [esi + 0x64]
        push esi
        mov dword ptr [esi + 0x170], 0x7
        mov dword ptr [esi + 0x60], eax
        call dword ptr [state_toggle_f8_433d10]
        add esp, 0x4
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_443c49:
        push esi
        call dword ptr [state_toggle_f8_433d10]
        mov ecx, dword ptr [esi + 0x64]
        add esp, 0x4
        mov dword ptr [esi + 0x60], ecx
    L_443c58:
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    }
}
RE_HOOK(0x443bc0, anim_event_443bc0, "8b 44 24 08 56 57");

// Rückruf aus text_4f.cpp mit args = {id, Flag, Objekt}: Erzeugungsblock auf dem Stapel (Typ args[0], Position obj+0xc,
// bei Flag args[1] Bezug obj), Nachricht 0x113 an global_5b7ec4. Fehlschlag: bt_log "[MISSCONT] Error: Failed to
// auto-create Feature", sonst bei Typ 0xc7 Nachricht 0x1c1f an das neue Objekt. Rückgabe: EAX wie im Original.
// FUNCTION: STTA 0x4f0d40
__declspec(naked) int __cdecl misscont_feature_create_4f0d40(void* /*obj*/, int* /*args*/) {
    __asm {
        sub esp, 0x40
        mov ecx, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x28], 0x1
        mov dword ptr [esp + 0x24], 0x0
        lea eax, dword ptr [ecx + 0xc]
        mov edx, dword ptr [ecx + 0xc]
        mov dword ptr [esp + 0x8], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0xc], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [esp + 0x48]
        mov edx, dword ptr [eax]
        _emit 0x89
        _emit 0x54
        _emit 0x24
        _emit 0x00  // MOV dword ptr [ESP],EDX (Kodierung wie im Original)
        mov edx, dword ptr [eax + 0x8]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x20], 0x0
        mov dword ptr [esp + 0x4], edx
        mov edx, dword ptr [eax + 0x4]
        test edx, edx
        jz L_4f0d96
        mov dword ptr [esp + 0x38], ecx
    L_4f0d96:
        _emit 0x8d
        _emit 0x44
        _emit 0x24
        _emit 0x00  // LEA EAX,[ESP] (Kodierung wie im Original)
        push 0x0
        push eax
        push 0x113
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_4f0dc5
        push 0x585544
        call dword ptr [bt_log]
        add esp, 0x4
        add esp, 0x40
        ret
    L_4f0dc5:
        cmp dword ptr [eax + 0x1c], 0xc7
        jnz L_4f0de6
        mov ecx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x1c1f
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4f0de6:
        add esp, 0x40
        ret
    }
}
RE_HOOK(0x4f0d40, misscont_feature_create_4f0d40, "83 ec 40 8b 4c 24 44");

// Zeilenrückruf für ini_read_section "mandatory" (Aufrufer text_52.cpp): "%s %d" = Einheitentyp und Anzahl, Typ über
// 0x49b890, Eintrag p + 0x1c * Typ: +0xc = 1, +0x10 = Anzahl; Fehler (unbekannter Typ, weibliche Einheit) über
// bt_fatal. Rückgabe 1 bei gültigem Eintrag, sonst 0.
// FUNCTION: STTA 0x52b7a0
__declspec(naked) int __cdecl briefing_read_mandatory_52b7a0(const char* /*line*/, uint8_t* /*p*/) {
    __asm {
        sub esp, 0x104
        push esi
        push edi
        mov edi, dword ptr [esp + 0x110]
        cmp byte ptr [edi], 0x0
        jz L_52b843
        lea eax, dword ptr [esp + 0x8]
        lea ecx, dword ptr [esp + 0xc]
        push eax
        push ecx
        push 0x58cc24
        push edi
        call dword ptr [crt_sscanf_54d6d9]
        lea edx, dword ptr [esp + 0x1c]
        push edx
        call dword ptr [unit_type_index_by_name_49b890]
        mov esi, eax
        add esp, 0x14
        cmp esi, -0x1
        jz L_52b835
        mov ecx, dword ptr [esp + 0x114]
        lea eax, dword ptr [esi*8]
        sub eax, esi
        lea eax, dword ptr [ecx + eax*4]
        mov dword ptr [eax + 0xc], 0x1
        mov edx, dword ptr [esp + 0x8]
        mov dword ptr [eax + 0x10], edx
        call dword ptr [global_5b7b3c_get]
        lea ecx, dword ptr [esi + esi*4]
        shl ecx, 0x3
        sub ecx, esi
        test byte ptr [eax + ecx*4 + 0x94], 0x2
        jz L_52b827
        push edi
        push 0x58cc74
        call dword ptr [bt_fatal]
        add esp, 0x8
    L_52b827:
        pop edi
        mov eax, 0x1
        pop esi
        add esp, 0x104
        ret
    L_52b835:
        push edi
        push 0x58cc2c
        call dword ptr [bt_fatal]
        add esp, 0x8
    L_52b843:
        pop edi
        xor eax, eax
        pop esi
        add esp, 0x104
        ret
    }
}
RE_HOOK(0x52b7a0, briefing_read_mandatory_52b7a0, "81 ec 04 01 00 00");

// Szene a (a+0x54 -> +8 Kamera) für den BSP-Durchlauf vorbereiten: zwei 4x4-Matrizen nach 0x862820/0x8628a0, Kopie nach
// 0x5d28c0, Kontext-Globals 0x5c725c/0x5c7aa0/0x5c6dac/0x5c6f38/0x5c6da8 setzen, dann bsp_render_walk_54aeb0 ab dem
// Wurzelknoten. Rückgabe immer -1.
// FUNCTION: STTA 0x54c710
__declspec(naked) int __cdecl bsp_render_begin_54c710(void* /*scene*/, void* /*view*/) {
    __asm {
        mov edx, dword ptr [esp + 0x4]
        push ebx
        test edx, edx
        jz L_54c7be
        mov ebx, dword ptr [esp + 0xc]
        test ebx, ebx
        jz L_54c7be
        mov eax, dword ptr [edx + 0x54]
        test eax, eax
        jz L_54c7be
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr ds:[0x5c6da8], edx
        push esi
        push edi
        mov ecx, dword ptr [eax]
        lea esi, dword ptr [eax + 0x1c]
        mov dword ptr ds:[0x5c725c], ecx
        mov ecx, 0x10
        mov edi, 0x862820
        rep movsd
        lea esi, dword ptr [eax + 0x5c]
        mov ecx, 0x10
        mov edi, 0x8628a0
        rep movsd
        mov ecx, 0x10
        mov esi, 0x8628a0
        mov edi, 0x5d28c0
        rep movsd
        mov dword ptr ds:[0x5d28f0], 0x0
        mov dword ptr ds:[0x5d28f4], 0x0
        mov eax, dword ptr [eax]
        pop edi
        mov dword ptr ds:[0x5c725c], eax
        mov ecx, dword ptr [edx + 0x50]
        mov dword ptr ds:[0x5c7aa0], ecx
        mov dword ptr ds:[0x5c6dac], edx
        mov edx, dword ptr [ebx + 0x30]
        pop esi
        mov dword ptr ds:[0x5c6f38], edx
        mov eax, dword ptr [eax + 0xec]
        test eax, eax
        jz L_54c7be
        push eax
        call dword ptr [bsp_render_walk_54aeb0]
        add esp, 0x4
    L_54c7be:
        or eax, 0xffffffff
        pop ebx
        ret
    }
}
RE_HOOK(0x54c710, bsp_render_begin_54c710, "8b 54 24 04 53 85 d2");

// Nachrichtenfunktion des Tabelleneintrags 0xdf "SolarCollector" (text_47.cpp): 1 = Objekt merken und Position aus a5,
// 2 = Liste +0x30 leeren (Objekte freigeben), 0x24f = 0. Sonst und danach message_on_2_release_notify_538140.
// FUNCTION: STTA 0x4747b0
__declspec(naked) int __cdecl solar_collector_on_message_4747b0(void* /*self*/, int /*a2*/, int /*msg*/, void* /*a4*/,
                                                                void* /*a5*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x18]
        mov ecx, dword ptr [eax + 0x2c]
        mov eax, dword ptr [esp + 0x14]
        push esi
        dec eax
        mov esi, dword ptr [ecx + 0x8]
        push edi
        jz L_474817
        dec eax
        jz L_4747da
        sub eax, 0x24d
        jnz L_47483a
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    L_4747da:
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi]
        mov ebx, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_47483a
    L_4747f3:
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
        jnz L_4747f3
        jmp L_47483a
    L_474817:
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esi], ebp
        add ecx, 0x8
        mov dword ptr [esi + 0x4], 0x0
        lea edx, dword ptr [ebp + 0x20]
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
    L_47483a:
        mov eax, dword ptr [esp + 0x1c]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x30]
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x20]
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x24]
        push edx
        push eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
}
RE_HOOK(0x4747b0, solar_collector_on_message_4747b0, "8b 44 24 04 53 55");

// Sichtprüfung von from nach to: Richtung normalisieren (0x53ca50), Geländehöhe unter to (0x544540), Strahl über
// 0x549420 (Werte 3.0 und 9.0). Rückgabe 0, wenn to über dem Gelände liegt und nichts getroffen wird, sonst 1.
// FUNCTION: STTA 0x4559b0
__declspec(naked) int __cdecl ray_blocked_to_point_4559b0(const float* /*from*/, const float* /*to*/) {
    __asm {
        sub esp, 0x1c
        push ebx
        push esi
        mov esi, dword ptr [esp + 0x2c]
        push edi
        mov edi, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x1c]
        fld dword ptr [esi]
        fsub dword ptr [edi]
        push eax
        xor ebx, ebx
        mov dword ptr [esp + 0x10], 0x41100000
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esi + 0x4]
        fsub dword ptr [edi + 0x4]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esi + 0x8]
        fsub dword ptr [edi + 0x8]
        fstp dword ptr [esp + 0x28]
        call dword ptr [vec3_normalize_53ca50]
        mov ecx, esi
        add esp, 0x4
        fstp st
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x10], edx
        lea edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x18], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x1c], ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [grid_tri_height_544540]
        fld dword ptr [esp + 0x20]
        fcomp dword ptr [esi + 0x8]
        add esp, 0x8
        fnstsw ax
        test ah, 0x41
        jnz L_455a2f
        mov ebx, 0x1
    L_455a2f:
        lea eax, dword ptr [esp + 0xc]
        lea ecx, dword ptr [esp + 0x10]
        push eax
        push ecx
        lea edx, dword ptr [esp + 0x24]
        push 0x40400000
        push edx
        push edi
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [ray_sphere_tree_trace_549420]
        add esp, 0x18
        test ebx, ebx
        pop edi
        pop esi
        pop ebx
        jnz L_455a61
        test eax, eax
        jnz L_455a61
        add esp, 0x1c
        ret
    L_455a61:
        mov eax, 0x1
        add esp, 0x1c
        ret
    }
}
RE_HOOK(0x4559b0, ray_blocked_to_point_4559b0, "83 ec 1c 53 56 8b 74 24 2c");

// Rückruf des sortierten Eintrags (text_48.cpp): Zeichenblock 0x35fff mit Größe entry+0x14/+0x18, Skalierung 1.0 und
// Farbe aus table_560990_entry(2) an die Methode +0x74 des Geräts obj+0x50 -> +0x74 -> +8. Rückgabe 1.
// FUNCTION: STTA 0x481770
__declspec(naked) int __cdecl send_35fff_draw_481770(void* /*obj*/, void* /*entry*/) {
    __asm {
        sub esp, 0x60
        push ebx
        push esi
        push edi
        mov edi, dword ptr [esp + 0x70]
        xor esi, esi
        push 0x2
        mov eax, dword ptr [edi + 0x50]
        mov ecx, dword ptr [eax + 0x74]
        mov eax, dword ptr [esp + 0x78]
        fld dword ptr [eax + 0x14]
        mov ebx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x24], 0x3f800000
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [eax + 0x18]
        fstp dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x28], 0x3f800000
        mov dword ptr [esp + 0x34], esi
        mov dword ptr [esp + 0x38], esi
        mov dword ptr [esp + 0x44], esi
        mov dword ptr [esp + 0x40], esi
        mov dword ptr [esp + 0x4c], esi
        mov dword ptr [esp + 0x50], esi
        mov dword ptr [esp + 0x54], esi
        mov dword ptr [esp + 0x58], esi
        call dword ptr [table_560990_entry]
        mov edx, dword ptr [eax]
        push 0x2
        mov dword ptr [esp + 0x18], edx
        call dword ptr [table_560990_entry]
        mov eax, dword ptr [eax + 0x4]
        push 0x2
        mov dword ptr [esp + 0x20], eax
        call dword ptr [table_560990_entry]
        mov ecx, dword ptr [eax + 0x8]
        push 0x2
        mov dword ptr [esp + 0x28], ecx
        call dword ptr [table_560990_entry]
        mov edx, dword ptr [eax + 0xc]
        lea eax, dword ptr [esp + 0x1c]
        push eax
        push edi
        mov dword ptr [esp + 0x34], edx
        mov dword ptr [esp + 0x5c], esi
        mov dword ptr [esp + 0x50], esi
        mov dword ptr [esp + 0x70], esi
        mov dword ptr [esp + 0x24], 0x35fff
        call dword ptr [ebx + 0x74]
        add esp, 0x18
        mov eax, 0x1
        pop edi
        pop esi
        pop ebx
        add esp, 0x60
        ret
    }
}
RE_HOOK(0x481770, send_35fff_draw_481770, "83 ec 60 53 56 57");

// Partikelrückruf (fields58_5c_set_538ee0, text_45.cpp): vier Farbbytes ab p+0x48 je um 15 senken, p+0x20 += Konstante,
// Größe p+0x40/+0x44 skalieren, p+0x14/+0x18 zufällig um (rand % 5) * Schritt verschieben. Rückgabe 1.
// FUNCTION: STTA 0x459790
__declspec(naked) int __cdecl particle_fade_drift_459790(uint8_t* /*p*/) {
    __asm {
        push ebx
        push esi
        mov esi, dword ptr [esp + 0xc]
        mov edx, 0x4
        mov cl, 0xf1
        lea eax, dword ptr [esi + 0x49]
    L_4597a0:
        mov bl, byte ptr [eax - 0x1]
        add eax, 0x4
        add bl, cl
        mov byte ptr [eax - 0x5], bl
        mov bl, byte ptr [eax - 0x4]
        add bl, cl
        mov byte ptr [eax - 0x4], bl
        mov bl, byte ptr [eax - 0x3]
        add bl, cl
        mov byte ptr [eax - 0x3], bl
        mov bl, byte ptr [eax - 0x2]
        add bl, cl
        dec edx
        mov byte ptr [eax - 0x2], bl
        jnz L_4597a0
        fld dword ptr [esi + 0x20]
        fadd dword ptr ds:[0x55c62c]
        fstp dword ptr [esi + 0x20]
        fld dword ptr [esi + 0x40]
        fmul dword ptr ds:[0x55c660]
        fst dword ptr [esi + 0x40]
        fstp dword ptr [esi + 0x44]
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        mov dword ptr [esp + 0xc], edx
        fild dword ptr [esp + 0xc]
        fmul dword ptr ds:[0x55c370]
        fstp dword ptr [esp + 0xc]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_459811
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_459811:
        jz L_45982f
        fld dword ptr [esp + 0xc]
        fadd dword ptr [esi + 0x14]
        mov eax, 0x1
        fstp dword ptr [esi + 0x14]
        fld dword ptr [esp + 0xc]
        fadd dword ptr [esi + 0x18]
        fstp dword ptr [esi + 0x18]
        pop esi
        pop ebx
        ret
    L_45982f:
        fld dword ptr [esi + 0x14]
        fsub dword ptr [esp + 0xc]
        mov eax, 0x1
        fstp dword ptr [esi + 0x14]
        fld dword ptr [esi + 0x18]
        fsub dword ptr [esp + 0xc]
        fstp dword ptr [esi + 0x18]
        pop esi
        pop ebx
        ret
    }
}
RE_HOOK(0x459790, particle_fade_drift_459790, "53 56 8b 74 24 0c");

// Objekt obj als Kartenpunkt eintragen, wenn Maske obj+0x40 & map+0x88 oder map+0x1434 Bit 0: Art nach obj+0x18 und
// den Schaltern map+0x1438 (0, 2 oder 4), dann point_add_scaled_4f7440(map, obj+0x20, Art, 0, -1). Rückgabe 1.
// FUNCTION: STTA 0x4f7380
__declspec(naked) int __cdecl object_add_map_point_4f7380(uint8_t* /*obj*/, uint8_t* /*map*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x8]
        push esi
        mov esi, dword ptr [esp + 0x8]
        push edi
        mov eax, dword ptr [ecx + 0x88]
        xor edi, edi
        test dword ptr [esi + 0x40], eax
        jnz L_4f73a4
        test byte ptr [ecx + 0x1434], 0x1
        jz L_4f7433
    L_4f73a4:
        mov edx, dword ptr [esi + 0x18]
        test edx, 0x10000
        jz L_4f73f3
        test dh, 0x40
        jz L_4f73c6
        xor eax, eax
        test byte ptr [ecx + 0x1438], 0x4
        jz L_4f73f7
        mov edi, 0x1
        jmp L_4f73f7
    L_4f73c6:
        test dl, 0xc0
        jnz L_4f73f3
        fld dword ptr [esi + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4f73f3
        test byte ptr [ecx + 0x1438], 0x1
        mov eax, 0x2
        jz L_4f73f7
        mov edi, 0x1
        jmp L_4f73f7
    L_4f73f3:
        mov eax, dword ptr [esp + 0x10]
    L_4f73f7:
        test edx, 0x20000
        jz L_4f7415
        test edx, 0x80000
        jz L_4f7415
        test byte ptr [ecx + 0x1438], 0x8
        mov eax, 0x4
        jnz L_4f7419
    L_4f7415:
        test edi, edi
        jz L_4f7433
    L_4f7419:
        test edx, 0x1000000
        jnz L_4f7433
        push -0x1
        push 0x0
        add esi, 0x20
        push eax
        push esi
        push ecx
        call dword ptr [point_add_scaled_4f7440]
        add esp, 0x14
    L_4f7433:
        pop edi
        mov eax, 0x1
        pop esi
        ret
    }
}
RE_HOOK(0x4f7380, object_add_map_point_4f7380, "8b 4c 24 08 56 8b 74 24 08");

// Partikelrückruf (0x538f00, text_45.cpp): Farbbytes p+0x48 aus einem __ftol-Wert setzen (Alpha 0xff), p+0x20 und Größe
// wie 0x459790, Zufallsverschiebung, p+0x1c += frame_seconds_avg * Konstante. Rückgabe 1.
// FUNCTION: STTA 0x459850
__declspec(naked) int __cdecl particle_fade_time_459850(uint8_t* /*p*/) {
    __asm {
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x10]
        mov ebp, 0x4
        lea esi, dword ptr [edi + 0x49]
    L_45985f:
        fld dword ptr [edi + 0x38]
        fmul dword ptr ds:[0x55c668]
        call dword ptr [__ftol]
        or cl, 0xff
        add esi, 0x4
        sub cl, al
        dec ebp
        mov byte ptr [esi - 0x5], cl
        mov byte ptr [esi - 0x4], cl
        mov byte ptr [esi - 0x3], cl
        mov byte ptr [esi - 0x2], 0xff
        jnz L_45985f
        fld dword ptr [edi + 0x20]
        fadd dword ptr ds:[0x55c360]
        fstp dword ptr [edi + 0x20]
        fld dword ptr [edi + 0x40]
        fmul dword ptr ds:[0x55c664]
        fst dword ptr [edi + 0x40]
        fstp dword ptr [edi + 0x44]
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c370]
        fstp dword ptr [esp + 0x10]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4598d0
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4598d0:
        jz L_4598e5
        fld dword ptr [esp + 0x10]
        fadd dword ptr [edi + 0x14]
        fstp dword ptr [edi + 0x14]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [edi + 0x18]
        jmp L_4598f6
    L_4598e5:
        fld dword ptr [edi + 0x14]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [edi + 0x14]
        fld dword ptr [edi + 0x18]
        fsub dword ptr [esp + 0x10]
    L_4598f6:
        fstp dword ptr [edi + 0x18]
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c344]
        mov eax, 0x1
        fadd dword ptr [edi + 0x1c]
        fstp dword ptr [edi + 0x1c]
        pop edi
        pop esi
        pop ebp
        ret
    }
}
RE_HOOK(0x459850, particle_fade_time_459850, "55 56 57 8b 7c 24 10");

// Ereignisrückruf mit Kontext (Objekt, Index), wie 0x443bc0 (Sprungtabelle 0x445d9c, 8 Fälle): Zustand obj+0x60,
// obj+0x178 = 8, Bit 0x2000 in obj+0x58 löschen, 0x433d10, flags58_clear_43ea80. Rückgabe: EAX wie im Original.
// FUNCTION: STTA 0x445cd0
__declspec(naked) int __cdecl anim_event_445cd0(void* /*unused*/, int* /*ctx*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        push esi
        push edi
        mov esi, dword ptr [eax]
        mov eax, dword ptr [eax + 0x4]
        cmp eax, 0x7
        mov edi, dword ptr [esi + 0x60]
        ja L_445d8e
        cmp eax, 0
        je L_445cf7
        cmp eax, 1
        je L_445cee
        cmp eax, 2
        je L_445d26
        cmp eax, 3
        je L_445d60
        cmp eax, 4
        je L_445d4c
        cmp eax, 5
        je L_445d00
        cmp eax, 6
        je L_445d8e
        cmp eax, 7
        je L_445d7c
        int 3  // Sprungtabelle 0x445d9c (8 Einträge), eax vorher geprüft
    L_445cee:
        mov eax, dword ptr [esi + 0x64]
        pop edi
        mov dword ptr [esi + 0x60], eax
        pop esi
        ret
    L_445cf7:
        mov ecx, dword ptr [esi + 0x64]
        pop edi
        mov dword ptr [esi + 0x60], ecx
        pop esi
        ret
    L_445d00:
        mov edx, dword ptr [esi + 0x64]
        push esi
        mov dword ptr [esi + 0x178], 0x8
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
    L_445d26:
        mov eax, dword ptr [esi + 0x64]
        push edi
        mov dword ptr [esi + 0x60], eax
        mov eax, dword ptr [esi + 0x58]
        and ah, 0xdf
        push esi
        mov dword ptr [esi + 0x178], 0x8
        mov dword ptr [esi + 0x58], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_445d4c:
        push edi
        push esi
        mov dword ptr [esi + 0x60], 0xc
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_445d60:
        push esi
        call dword ptr [state_toggle_f8_433d10]
        mov ecx, dword ptr [esi + 0x64]
        add esp, 0x4
        mov dword ptr [esi + 0x60], ecx
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_445d7c:
        mov eax, dword ptr [esi + 0x58]
        mov edx, dword ptr [esi + 0x64]
        test al, 0x2
        mov dword ptr [esi + 0x60], edx
        jnz L_445d8e
        and al, 0xfe
        mov dword ptr [esi + 0x58], eax
    L_445d8e:
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    }
}
RE_HOOK(0x445cd0, anim_event_445cd0, "8b 44 24 08 56 57");

// Rückruf für list_foreach_others_48d950 (text_4f.cpp): Knoten ohne Bit 0 in +0xc: Typnummer "%i" aus dem Namen +0x44,
// Parameter über 0x4fe3f0, bei Erfolg Objekt mit Position node+0x10 und Ziel parent+0x10 per Nachricht 0x1c13 an
// global_5b7ee4 erzeugen; Bit 0 setzen und rekursiv über die Nachbarn. Rückgabe 1.
// FUNCTION: STTA 0x4fe320
__declspec(naked) int __cdecl node_spawn_by_name_4fe320(void* /*list*/, uint8_t* /*node*/, void* /*unused*/,
                                                        uint8_t* /*parent*/) {
    __asm {
        sub esp, 0x78
        push esi
        mov esi, dword ptr [esp + 0x84]
        test byte ptr [esi + 0xc], 0x1
        jnz L_4fe3e2
        lea eax, dword ptr [esp + 0x4]
        lea ecx, dword ptr [esi + 0x44]
        push eax
        push 0x563e9c
        push ecx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_4fe3c4
        mov edx, dword ptr [esp + 0x4]
        lea eax, dword ptr [esp + 0x8]
        push edx
        push eax
        call dword ptr [params_init_by_type_4fe3f0]
        mov eax, dword ptr [esp + 0x50]
        add esp, 0x8
        test eax, eax
        jz L_4fe3c4
        lea ecx, dword ptr [esi + 0x10]
        push 0x0
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x10], edx
        mov edx, dword ptr [esp + 0x90]
        mov eax, dword ptr [ecx + 0x4]
        add edx, 0x10
        mov dword ptr [esp + 0x14], eax
        mov eax, dword ptr [esp + 0xc]
        mov ecx, dword ptr [ecx + 0x8]
        or ah, 0x44
        mov dword ptr [esp + 0xc], eax
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x18], ecx
        mov dword ptr [esp + 0x1c], eax
        mov ecx, dword ptr [edx + 0x4]
        lea eax, dword ptr [esp + 0xc]
        push eax
        push 0x1c13
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x28], ecx
        mov dword ptr [esp + 0x2c], edx
        call dword ptr [global_5b7ee4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4fe3c4:
        mov eax, dword ptr [esi + 0xc]
        push esi
        or al, 0x1
        push 0x4fe320
        mov dword ptr [esi + 0xc], eax
        mov ecx, dword ptr ds:[0x5d20fc]
        push esi
        push ecx
        call dword ptr [list_foreach_others_48d950]
        add esp, 0x10
    L_4fe3e2:
        mov eax, 0x1
        pop esi
        add esp, 0x78
        ret
    }
}
RE_HOOK(0x4fe320, node_spawn_by_name_4fe320, "83 ec 78 56 8b b4 24 84 00 00 00");

// Zeichenrückruf einer Bildschirmtafel: Grundzeichnung 0x5239f0, Rahmen 0x53b030, Titel locale 0x427 zentriert in der
// Zeile (Schrift 2, Farbe 0xff3b3b3b, Drehung 0x5bcb18 = pi/2 während des Zeichnens). Rückgabe 1.
// FUNCTION: STTA 0x523570
__declspec(naked) int __cdecl panel_draw_title_427_523570(void* /*view*/, int /*a2*/, void* /*panel*/) {
    __asm {
        mov eax, dword ptr [esp + 0xc]
        push ebx
        push esi
        push edi
        mov ecx, dword ptr [eax + 0x8]
        mov edi, dword ptr [esp + 0x10]
        push eax
        mov eax, dword ptr [esp + 0x18]
        mov edx, dword ptr [ecx]
        push eax
        push edi
        mov esi, dword ptr [edx + 0x10]
        call dword ptr [send_35fff_table560990_9_5239f0]
        mov ecx, dword ptr [esi + 0xc]
        push 0x40000000
        push 0x0
        push 0x0
        mov edx, dword ptr [ecx + 0x58]
        push edx
        push edi
        call dword ptr [list58_call_53a780_53b030]
        push 0x3fc90fdb
        call dword ptr [global_5bcb18_set]
        mov eax, dword ptr [esi + 0xc]
        push 0x3e8
        push 0x0
        mov ecx, dword ptr [eax + 0x58]
        push ecx
        call dword ptr [list_58_find_next_by_key_539f20]
        push 0x427
        mov esi, eax
        call dword ptr [locale_get_string]
        mov ebx, eax
        mov eax, dword ptr [esi + 0x18]
        cdq
        sub eax, edx
        add esp, 0x34
        sar eax, 0x1
        mov dword ptr [esp + 0x18], eax
        push ebx
        fild dword ptr [esp + 0x1c]
        push 0x2
        fiadd dword ptr [esi + 0x10]
        fstp dword ptr [esp + 0x20]
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        call dword ptr [string_sum_table_1c_5384b0]
        cdq
        sub eax, edx
        add esp, 0x8
        sar eax, 0x1
        mov dword ptr [esp + 0x14], eax
        push 0xff3b3b3b
        fild dword ptr [esp + 0x18]
        push 0x3f800000
        fsubr dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x20]
        fild dword ptr [esi + 0xc]
        push edx
        push ecx
        fstp dword ptr [esp]
        push ebx
        push 0x2
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        push edi
        call dword ptr [string_draw_5386a0]
        push 0x0
        call dword ptr [global_5bcb18_set]
        add esp, 0x20
        mov eax, 0x1
        pop edi
        pop esi
        pop ebx
        ret
    }
}
RE_HOOK(0x523570, panel_draw_title_427_523570, "8b 44 24 0c 53 56");

// Wie 0x523570 mit Grundzeichnung 0x51d490, Listeneinträgen 0x4054b0, Werten 0x524e90 und Titel locale 0x428 in der
// Zeile aus 0x58b4c0. Rückgabe 1.
// FUNCTION: STTA 0x524da0
__declspec(naked) int __cdecl panel_draw_title_428_524da0(void* /*view*/, int /*a2*/, void* /*panel*/) {
    __asm {
        mov eax, dword ptr [esp + 0xc]
        mov edx, dword ptr [esp + 0x8]
        push ebx
        push esi
        mov esi, dword ptr [esp + 0xc]
        push edi
        mov edi, dword ptr [eax + 0x8]
        push eax
        push edx
        push esi
        mov ecx, dword ptr [edi + 0x4]
        mov ebx, dword ptr [ecx + 0x10]
        call dword ptr [send_35fff_table560990_7_51d490]
        mov eax, dword ptr [ebx + 0xc]
        push 0x40000000
        push 0x0
        push 0x0
        mov ecx, dword ptr [eax + 0x2c]
        push ecx
        push esi
        call dword ptr [list58_call_53a780_53b030]
        mov edx, dword ptr [edi + 0x18]
        push -0x1
        push edx
        push esi
        call dword ptr [input_dispatch_833_all_4054b0]
        push edi
        push esi
        call dword ptr [unit_stats_compare_draw_524e90]
        push 0x3fc90fdb
        call dword ptr [global_5bcb18_set]
        mov edi, dword ptr ds:[0x58b4c0]
        push 0x428
        call dword ptr [locale_get_string]
        mov ebx, eax
        mov eax, dword ptr [edi + 0x18]
        cdq
        sub eax, edx
        add esp, 0x3c
        sar eax, 0x1
        mov dword ptr [esp + 0x18], eax
        push ebx
        fild dword ptr [esp + 0x1c]
        push 0x2
        fiadd dword ptr [edi + 0x10]
        fstp dword ptr [esp + 0x20]
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        call dword ptr [string_sum_table_1c_5384b0]
        cdq
        sub eax, edx
        add esp, 0x8
        sar eax, 0x1
        mov dword ptr [esp + 0x14], eax
        push 0xff3b3b3b
        fild dword ptr [esp + 0x18]
        push 0x3f800000
        fsubr dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x20]
        mov eax, dword ptr [esp + 0x20]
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
        pop ebx
        ret
    }
}
RE_HOOK(0x524da0, panel_draw_title_428_524da0, "8b 44 24 0c 8b 54 24 08");

// Ereignisrückruf mit Kontext (Objekt, Index), wie 0x443bc0 (Sprungtabelle 0x4481fc, 11 Fälle): Zustand obj+0x60,
// obj+0x178 = 9, 0x433f10, 0x43ea10, 0x433d10, bei Index 10 Nachricht 0x21b. Rückgabe: EAX wie im Original.
// FUNCTION: STTA 0x448110
__declspec(naked) int __cdecl anim_event_448110(void* /*unused*/, int* /*ctx*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        push esi
        push edi
        mov esi, dword ptr [eax]
        mov eax, dword ptr [eax + 0x4]
        cmp eax, 0xa
        mov edi, dword ptr [esi + 0x60]
        ja L_448178
        cmp eax, 0
        je L_44812a
        cmp eax, 1
        je L_448185
        cmp eax, 2
        je L_44815f
        cmp eax, 3
        je L_4481c0
        cmp eax, 4
        je L_4481c0
        cmp eax, 5
        je L_4481c0
        cmp eax, 6
        je L_4481a1
        cmp eax, 7
        je L_448178
        cmp eax, 8
        je L_448133
        cmp eax, 9
        je L_448178
        cmp eax, 10
        je L_4481dd
        int 3  // Sprungtabelle 0x4481fc (11 Einträge), eax vorher geprüft
    L_44812a:
        mov eax, dword ptr [esi + 0x64]
        pop edi
        mov dword ptr [esi + 0x60], eax
        pop esi
        ret
    L_448133:
        mov ecx, dword ptr [esi + 0x64]
        push esi
        mov dword ptr [esi + 0x178], 0x9
        mov dword ptr [esi + 0x60], ecx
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
    L_44815f:
        mov eax, dword ptr [esi + 0x58]
        mov edx, dword ptr [esi + 0x64]
        and ah, 0xdf
        mov dword ptr [esi + 0x178], 0x9
        mov dword ptr [esi + 0x60], edx
        mov dword ptr [esi + 0x58], eax
    L_448178:
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_448185:
        push esi
        call dword ptr [state_toggle_f8_433d10]
        mov eax, dword ptr [esi + 0x64]
        add esp, 0x4
        mov dword ptr [esi + 0x60], eax
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_4481a1:
        mov eax, dword ptr [esi + 0x58]
        mov ecx, dword ptr [esi + 0x64]
        test al, 0x2
        mov dword ptr [esi + 0x60], ecx
        jnz L_448178
        and al, 0xfe
        push edi
        push esi
        mov dword ptr [esi + 0x58], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_4481c0:
        push esi
        mov dword ptr [esi + 0x60], 0xc
        call dword ptr [release_target_effects_433f10]
        add esp, 0x4
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_4481dd:
        mov edx, dword ptr [esi + 0x2c]
        push 0x0
        push 0x0
        push 0x21b
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        ret
    }
}
RE_HOOK(0x448110, anim_event_448110, "8b 44 24 08 56 57");

// Ereignisrückruf (event_insert_scaled_542160, text_42.cpp) für die Ereignisse 10 und 25: Effektblock (Art 7 bzw. 8,
// Position des Objekts mit angehobenem z) über pow_slot_set_first_free_4587e0 in die Liste obj+0x1b0. Rückgabe: EAX
// wie im Original.
// FUNCTION: STTA 0x4206d0
__declspec(naked) int __cdecl event_pow_spawn_4206d0(void* /*unused*/, int* /*ctx*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        sub esp, 0x4c
        mov ecx, dword ptr [eax]
        mov eax, dword ptr [eax + 0x4]
        cmp eax, 0xa
        jz L_420753
        cmp eax, 0x19
        jnz L_4207b8
        mov eax, dword ptr [ecx]
        mov dword ptr [esp + 0x1c], 0x8
        add eax, 0x20
        mov dword ptr [esp + 0x2c], 0x39
        mov dword ptr [esp + 0x24], 0x40800000
        mov dword ptr [esp + 0x28], 0x41200000
        mov dword ptr [esp + 0x20], 0x3f000000
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x40], edx
        push 0x3
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x48], edx
        lea edx, dword ptr [esp + 0x4]
        mov eax, dword ptr [eax + 0x8]
        push edx
        mov dword ptr [esp + 0x50], eax
        mov eax, dword ptr [ecx + 0x1b0]
        fld dword ptr [esp + 0x50]
        fadd dword ptr ds:[0x55c408]
        push eax
        fstp dword ptr [esp + 0x54]
        call dword ptr [pow_slot_set_first_free_4587e0]
        add esp, 0xc
        add esp, 0x4c
        ret
    L_420753:
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x1c], 0x7
        add edx, 0x20
        mov dword ptr [esp + 0x2c], 0x19
        mov dword ptr [esp + 0x24], 0x40e00000
        mov dword ptr [esp + 0x28], 0x0
        mov dword ptr [esp + 0x20], 0x3ee66666
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x40], eax
        mov ecx, dword ptr [ecx + 0x1b0]
        mov eax, dword ptr [edx + 0x4]
        push 0x3
        mov dword ptr [esp + 0x48], eax
        lea eax, dword ptr [esp + 0x4]
        mov edx, dword ptr [edx + 0x8]
        push eax
        mov dword ptr [esp + 0x50], edx
        push ecx
        fld dword ptr [esp + 0x54]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x54]
        call dword ptr [pow_slot_set_first_free_4587e0]
        add esp, 0xc
    L_4207b8:
        add esp, 0x4c
        ret
    }
}
RE_HOOK(0x4206d0, event_pow_spawn_4206d0, "8b 44 24 08 83 ec 4c");

// Rückruf des sortierten Eintrags (text_49.cpp): Matrizen über die Methode +0x78 von b+0x30 holen, auf die Stapel
// 0x5d0760/0x5cee40 legen, Liste entry+8 durchgehen (Bit 0x1: message_deliver 0x10, sonst Bit 0x2: Rückruf +0x14, bei
// != 1 node_release_492030), Stapel wieder abbauen. Rückgabe 1, bei fehlenden Argumenten -1.
// FUNCTION: STTA 0x492170
__declspec(naked) int __cdecl refblock_draw_list_492170(void* /*a*/, void* /*b*/, void* /*entry*/) {
    __asm {
        mov edx, dword ptr [esp + 0x4]
        sub esp, 0x60
        or eax, 0xffffffff
        push ebx
        push esi
        test edx, edx
        push edi
        jz L_49225b
        mov ecx, dword ptr [esp + 0x74]
        test ecx, ecx
        jz L_49225b
        mov esi, dword ptr [edx + 0x54]
        test esi, esi
        jz L_49225b
        mov esi, dword ptr [esp + 0x78]
        test esi, esi
        jz L_49225b
        mov eax, dword ptr [ecx + 0x30]
        lea ecx, dword ptr [esp + 0xc]
        push ecx
        call dword ptr [eax + 0x78]
        mov edx, dword ptr [esp + 0x34]
        mov ebx, dword ptr [esi + 0x8]
        push edx
        push 0x5d0760
        call dword ptr [matrix_stack_push_mul_53c870]
        mov eax, dword ptr [esp + 0x40]
        push eax
        push 0x5cee40
        call dword ptr [matrix_stack_push_mul_53c870]
        push ebx
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x18
        test edi, edi
        jz L_49223f
    L_4921e3:
        push edi
        push ebx
        mov esi, edi
        call dword ptr [list_next]
        mov edi, eax
        mov eax, dword ptr [esi + 0xc]
        add esp, 0x8
        test al, 0x1
        jz L_49221e
        sub esp, 0xc
        mov eax, 0x10
        mov edx, esp
        xor ecx, ecx
        mov dword ptr [edx], eax
        mov eax, dword ptr [esi + 0x18]
        push eax
        mov dword ptr [edx + 0x4], esi
        mov dword ptr [edx + 0x8], ecx
        mov ecx, dword ptr [esi + 0x14]
        push ecx
        call dword ptr [message_deliver]
        add esp, 0x14
        jmp L_49223b
    L_49221e:
        test al, 0x2
        jz L_49223b
        mov edx, dword ptr [esi + 0x18]
        push edx
        push esi
        call dword ptr [esi + 0x14]
        add esp, 0x8
        cmp eax, 0x1
        jz L_49223b
        push esi
        call dword ptr [node_release_492030]
        add esp, 0x4
    L_49223b:
        test edi, edi
        jnz L_4921e3
    L_49223f:
        push 0x5d0760
        call dword ptr [stack64_pop_53c8d0]
        push 0x5cee40
        call dword ptr [stack64_pop_53c8d0]
        add esp, 0x8
        mov eax, 0x1
    L_49225b:
        pop edi
        pop esi
        pop ebx
        add esp, 0x60
        ret
    }
}
RE_HOOK(0x492170, refblock_draw_list_492170, "8b 54 24 04 83 ec 60");

// Rasterrückruf (text_45.cpp): anderes Objekt im Radius self+0x88: Richtung self -> obj normalisieren (Abstand 0:
// (0, 0, 1)), dann fn_4a5280(self, obj, Abstand, obj+0x20, Richtung, 0). Rückgabe 1.
// FUNCTION: STTA 0x45ba30
__declspec(naked) int __cdecl grid_push_away_45ba30(uint8_t* /*self*/, uint8_t* /*obj*/) {
    __asm {
        sub esp, 0xc
        push ebx
        push esi
        mov esi, dword ptr [esp + 0x18]
        push edi
        mov edi, dword ptr [esp + 0x20]
        mov ecx, dword ptr [esi + 0x10]
        mov eax, dword ptr [edi + 0x10]
        cmp eax, ecx
        jz L_45bb1b
        fld dword ptr [edi + 0x20]
        fsub dword ptr [esi + 0x20]
        lea ebx, dword ptr [edi + 0x20]
        fstp dword ptr [esp + 0xc]
        fld dword ptr [edi + 0x24]
        fsub dword ptr [esi + 0x24]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [edi + 0x28]
        fsub dword ptr [esi + 0x28]
        fst dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x10]
        faddp st(1), st
        fld dword ptr [esp + 0xc]
        fmul dword ptr [esp + 0xc]
        faddp st(1), st
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esi + 0x88]
        fld st
        fmul st, st(1)
        fld dword ptr [esp + 0x20]
        fcompp
        fnstsw ax
        test ah, 0x41
        fstp st
        jz L_45bb1b
        fld dword ptr [esp + 0x20]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jz L_45bacd
        mov dword ptr [esp + 0xc], 0x0
        mov dword ptr [esp + 0x10], 0x0
        mov dword ptr [esp + 0x14], 0x3f800000
        jmp L_45bb04
    L_45bacd:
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
    L_45bb04:
        mov eax, dword ptr [esp + 0x20]
        lea edx, dword ptr [esp + 0xc]
        push 0x0
        push edx
        push ebx
        push eax
        push edi
        push esi
        call dword ptr [fn_4a5280]
        add esp, 0x18
    L_45bb1b:
        pop edi
        pop esi
        mov eax, 0x1
        pop ebx
        add esp, 0xc
        ret
    }
}
RE_HOOK(0x45ba30, grid_push_away_45ba30, "83 ec 0c 53 56 8b 74 24 18");

// Ereignisrückruf mit Kontext (Objekt, Index), wie 0x443bc0 (Sprungtabelle 0x448dac, 7 Fälle): Zustand obj+0x60,
// obj+0x160 = 3, 0x433e80, 0x434960, Nachricht 0x21b, Töne 0x23e bis 0x240. Rückgabe: EAX wie im Original.
// FUNCTION: STTA 0x448cb0
__declspec(naked) int __cdecl anim_event_448cb0(void* /*unused*/, int* /*ctx*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        push esi
        push edi
        mov esi, dword ptr [eax]
        mov eax, dword ptr [eax + 0x4]
        cmp eax, 0x6
        mov edi, dword ptr [esi + 0x60]
        ja L_448cf6
        cmp eax, 0
        je L_448cca
        cmp eax, 1
        je L_448d03
        cmp eax, 2
        je L_448d2b
        cmp eax, 3
        je L_448cf6
        cmp eax, 4
        je L_448d76
        cmp eax, 5
        je L_448d94
        cmp eax, 6
        je L_448d4d
        int 3  // Sprungtabelle 0x448dac (7 Einträge), eax vorher geprüft
    L_448cca:
        mov eax, dword ptr [esi + 0x64]
        mov ecx, dword ptr [esi + 0x58]
        mov dword ptr [esi + 0x60], eax
        mov al, byte ptr [esi + 0x164]
        and ch, 0xdf
        mov dword ptr [esi + 0x160], 0x3
        test al, 0x1
        mov dword ptr [esi + 0x58], ecx
        jnz L_448cf6
        push esi
        call dword ptr [cycle_counter_433e80]
        add esp, 0x4
    L_448cf6:
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_448d03:
        mov ecx, dword ptr [esi + 0x64]
        push esi
        mov dword ptr [esi + 0x60], ecx
        call dword ptr [cycle_counter_433e80]
        mov eax, dword ptr [esi + 0x58]
        add esp, 0x4
        test al, 0x2
        jnz L_448cf6
        and al, 0xfe
        push edi
        push esi
        mov dword ptr [esi + 0x58], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_448d2b:
        mov edx, dword ptr [esi + 0x64]
        push esi
        mov dword ptr [esi + 0x60], edx
        call dword ptr [cycle_counter_433e80]
        push esi
        call dword ptr [copy_vec_434960]
        add esp, 0x8
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_448d4d:
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_448d5e
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_448d5e:
        mov ecx, dword ptr [esi + 0x2c]
        add eax, 0x23f
        add ecx, 0x20
        push ecx
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_448d76:
        mov edx, dword ptr [esi + 0x2c]
        push 0x0
        push 0x0
        push 0x21b
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        ret
    L_448d94:
        mov ecx, dword ptr [esi + 0x2c]
        add ecx, 0x20
        push ecx
        push 0x23e
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        pop edi
        pop esi
        ret
    }
}
RE_HOOK(0x448cb0, anim_event_448cb0, "8b 44 24 08 56 57");

// Nachrichtenfunktion des Tabelleneintrags 0x70 "SSC3M7INIT" (text_50b.cpp): 1 = Daten merken, Ziel "QueenPoint"
// (32 Byte ab +0x44) per Nachricht 0x93c an das Objekt, 2 = Log, 0xc13 = Nachricht 2, 0xc14 = Log. Danach
// message_on_2_release_notify_538140. Rückgabe: EAX wie im Original.
// FUNCTION: STTA 0x50bf90
__declspec(naked) int __cdecl ssc3m7init_on_message_50bf90(uint8_t* /*self*/, int /*a2*/, uint32_t /*msg*/, int /*a4*/,
                                                           int* /*a5*/) {
    __asm {
        sub esp, 0x24
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x30]
        push esi
        mov esi, dword ptr [esp + 0x3c]
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        cmp esi, 0xc13
        mov ebx, dword ptr [eax + 0x8]
        ja L_50c04a
        jz L_50c039
        mov eax, esi
        dec eax
        jz L_50bfd5
        dec eax
        jnz L_50c067
        push 0x589a3c
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_50c067
    L_50bfd5:
        mov ecx, dword ptr [esp + 0x44]
        mov edx, dword ptr [esp + 0x48]
        mov dword ptr [ebx + 0x8], ecx
        lea ecx, dword ptr [esp + 0x38]
        mov eax, dword ptr [edx]
        lea edx, dword ptr [esp + 0x10]
        mov dword ptr [ebx + 0xc], eax
        mov eax, dword ptr [ebp + 0x14]
        push ecx
        push edx
        push eax
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov edx, dword ptr [ebx + 0x8]
        mov ecx, dword ptr [esp + 0x44]
        push 0x589a30
        push edx
        mov dword ptr [ebx + 0x10], ecx
        call dword ptr [table_entry_by_name_51bb70]
        lea esi, dword ptr [eax + 0x44]
        mov ecx, 0x8
        lea edi, dword ptr [esp + 0x28]
        lea eax, dword ptr [esp + 0x28]
        rep movsd
        mov ecx, dword ptr [ebx + 0x10]
        push 0x0
        push eax
        push 0x93c
        push ecx
        call dword ptr [input_dispatch]
        mov esi, dword ptr [esp + 0x64]
        add esp, 0x24
        jmp L_50c067
    L_50c039:
        push 0x0
        push 0x0
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_50c067
    L_50c04a:
        cmp esi, 0xc14
        jnz L_50c067
        mov edx, dword ptr [esp + 0x48]
        mov eax, dword ptr [edx + 0x18]
        push eax
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_50c067:
        mov edx, dword ptr [esp + 0x44]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x54]
        mov ecx, esp
        mov dword ptr [ecx], esi
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x48]
        push ecx
        push ebp
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x24
        ret
    }
}
RE_HOOK(0x50bf90, ssc3m7init_on_message_50bf90, "83 ec 24 53 55 8b 6c 24 30");

// Nachrichtenfunktion des Tabelleneintrags 0x6e "SSC3M6SS3" (text_50b.cpp): 1 = einrichten ("BaseExplode", Zeitgeber,
// 0x50cd10, 0x50cf10, 0x5bb178 = self), 2 = Zeitgeber und Liste freigeben, Log, 0xc13/0xc14 wie die anderen.
// Danach message_on_2_release_notify_538140. Rückgabe: EAX wie im Original.
// FUNCTION: STTA 0x50cc00
__declspec(naked) int __cdecl ssc3m6ss3_on_message_50cc00(uint8_t* /*self*/, int /*a2*/, uint32_t /*msg*/, int /*a4*/,
                                                          int* /*a5*/) {
    __asm {
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x14]
        push esi
        mov ebx, dword ptr [esp + 0x1c]
        push edi
        mov edi, dword ptr [esp + 0x14]
        cmp ebp, 0xc13
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        ja L_50ccc2
        cmp ebp, 0xc13
        jz L_50ccb1
        mov eax, ebp
        dec eax
        jz L_50cc6b
        dec eax
        jnz L_50ccdf
        mov eax, dword ptr [esi + 0x10]
        test eax, eax
        jz L_50cc51
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x10], 0x0
    L_50cc51:
        add esi, 0x14
        push esi
        call dword ptr [heap_free_field8_4fa920]
        mov dword ptr ds:[0x5bb178], 0x0
        push 0x589c5c
        jmp L_50ccd7
    L_50cc6b:
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr ds:[0x5bb178], edi
        mov dword ptr [esi + 0x8], ebx
        push 0x1
        mov edx, dword ptr [ecx]
        push 0x589c48
        push ebx
        mov dword ptr [esi + 0xc], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        push 0x1
        push 0x0
        push 0x1
        push edi
        call dword ptr [timer_add_537610]
        push esi
        mov dword ptr [esi + 0x10], eax
        call dword ptr [sound_effect_slots_setup_50cd10]
        push esi
        call dword ptr [objects_create_3_50cf10]
        add esp, 0x24
        mov dword ptr [esi + 0x4], 0x0
        jmp L_50ccdf
    L_50ccb1:
        push 0x0
        push 0x0
        push 0x2
        push edi
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_50ccdf
    L_50ccc2:
        cmp ebp, 0xc14
        jnz L_50ccdf
        mov eax, dword ptr [esp + 0x24]
        mov ecx, dword ptr [eax + 0x18]
        push ecx
        push 0x5872a0
    L_50ccd7:
        call dword ptr [bt_log]
        add esp, 0x8
    L_50ccdf:
        mov ecx, dword ptr [esp + 0x18]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x30]
        mov edx, esp
        push ecx
        push edi
        mov dword ptr [edx], ebp
        mov dword ptr [edx + 0x4], ebx
        mov dword ptr [edx + 0x8], eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
}
RE_HOOK(0x50cc00, ssc3m6ss3_on_message_50cc00, "53 55 8b 6c 24 14");

// Nachrichtenfunktion des Tabelleneintrags 0x43 "SSC1M5INIT" (text_50.cpp): 1 = "SetTerranMode" auflösen, Nachricht
// 0xc15 mit "PodDoor_B" an das Objekt, 2 = Log, 0xc14 = bei a5[3] == 0 stss_set_terran_mode_51a9b0, Log.
// Danach message_on_2_release_notify_538140. Rückgabe: EAX wie im Original.
// FUNCTION: STTA 0x502300
__declspec(naked) int __cdecl ssc1m5init_on_message_502300(uint8_t* /*self*/, int /*a2*/, uint32_t /*msg*/, int /*a4*/,
                                                           int* /*a5*/) {
    __asm {
        push ecx
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x18]
        mov ebx, dword ptr [esp + 0x24]
        mov ebp, dword ptr [esp + 0x28]
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x20]
        cmp eax, 0xc13
        ja L_5023b6
        cmp eax, 0xc13
        jz L_5023a5
        dec eax
        jz L_502349
        dec eax
        jnz L_5023df
        push 0x587f18
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_5023df
    L_502349:
        mov dword ptr [esi + 0x8], ebx
        mov ecx, dword ptr [ebp]
        push 0x1
        push 0x587ee8
        push ebx
        mov dword ptr [esi + 0xc], ecx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov ecx, dword ptr [edi + 0x14]
        lea edx, dword ptr [esp + 0x1c]
        lea eax, dword ptr [esp + 0x24]
        push edx
        push eax
        push ecx
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov edx, dword ptr [esi + 0x8]
        push 0x587f0c
        push edx
        call dword ptr [table_entry_by_name_51bb70]
        mov esi, eax
        mov eax, dword ptr [esp + 0x38]
        push eax
        call dword ptr [send_11a_49ad60]
        mov ecx, dword ptr [eax + 0xcc]
        push 0x0
        push esi
        push 0xc15
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x34
        jmp L_5023df
    L_5023a5:
        push 0x0
        push 0x0
        push 0x2
        push edi
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_5023df
    L_5023b6:
        cmp eax, 0xc14
        jnz L_5023df
        mov eax, dword ptr [ebp + 0xc]
        test eax, eax
        jnz L_5023ce
        push ebp
        push ebx
        call dword ptr [stss_set_terran_mode_51a9b0]
        add esp, 0x8
    L_5023ce:
        mov edx, dword ptr [ebp + 0x18]
        push edx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_5023df:
        mov ecx, dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x1c]
        sub esp, 0xc
        mov eax, esp
        push edx
        push edi
        mov dword ptr [eax], ecx
        mov dword ptr [eax + 0x4], ebx
        mov dword ptr [eax + 0x8], ebp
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
RE_HOOK(0x502300, ssc1m5init_on_message_502300, "51 53 55 56 57 8b 7c 24 18");

// Zeichenrückruf einer Bildschirmtafel: Grundzeichnung 0x51d490, Rahmen 0x53b030 (verschoben um 0x55c960 - Breite),
// Listeneinträge 0x4054b0, Name zentriert (0x5386e0), Symbole 0x520a00, bei panel+0x1810 == 1 und 0x47a590 == 1 die
// Methode +0x40 des Renderers und ein zweiter Rahmen. Rückgabe 1.
// FUNCTION: STTA 0x5207d0
__declspec(naked) int __cdecl panel_draw_slots_5207d0(void* /*view*/, int /*a2*/, void* /*panel*/) {
    __asm {
        mov eax, dword ptr [esp + 0xc]
        mov edx, dword ptr [esp + 0x8]
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [eax + 0x8]
        push edi
        mov edi, dword ptr [esp + 0x14]
        mov ecx, dword ptr [esi]
        push eax
        push edx
        push edi
        mov ebx, dword ptr [ecx + 0x10]
        call dword ptr [send_35fff_table560990_7_51d490]
        mov eax, dword ptr [ebx + 0xc]
        push 0x40000000
        push 0x0
        mov eax, dword ptr [eax + 0x48]
        fild dword ptr [eax + 0x4c]
        fsubr dword ptr ds:[0x55c960]
        fstp dword ptr [esp + 0x30]
        mov ebp, dword ptr [esp + 0x30]
        push ebp
        push eax
        push edi
        call dword ptr [list58_call_53a780_53b030]
        mov ecx, dword ptr [esi + 0x18]
        push -0x1
        push ecx
        push edi
        call dword ptr [input_dispatch_833_all_4054b0]
        mov edx, dword ptr [ebx + 0xc]
        push 0x3e8
        push 0x0
        mov eax, dword ptr [edx + 0x48]
        push eax
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x38
        mov eax, dword ptr [ecx + 0x14]
        push 0xff3b3b3b
        fild dword ptr [ecx + 0x10]
        cdq
        push 0x3f800000
        sub eax, edx
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        mov dword ptr [esp + 0x24], eax
        push ecx
        fild dword ptr [esp + 0x28]
        fiadd dword ptr [ecx + 0xc]
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0x18]
        add edx, 0x90
        fadd dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push edx
        push 0x2
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        push edi
        call dword ptr [string_draw_minus_scaled_width_5386e0]
        push esi
        push edi
        call dword ptr [draw_slot_icons_520a00]
        mov eax, dword ptr [esi]
        add esp, 0x24
        cmp dword ptr [eax + 0x1810], 0x1
        jnz L_5208cd
        call dword ptr [counters_differ_47a590]
        cmp eax, 0x1
        jnz L_5208cd
        call dword ptr [renderer_table]
        mov esi, eax
        call dword ptr [display_get]
        push eax
        call dword ptr [esi + 0x40]
        mov ecx, dword ptr [ebx + 0xc]
        push 0x3f99999a
        push 0x0
        push ebp
        mov edx, dword ptr [ecx + 0x94]
        push edx
        push edi
        call dword ptr [list58_call_53a780_53b030]
        add esp, 0x18
    L_5208cd:
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        ret
    }
}
RE_HOOK(0x5207d0, panel_draw_slots_5207d0, "8b 44 24 0c 8b 54 24 08");

// Rückruf für Nachricht 0x12b (C2M7, text_4c.cpp) je Einheit nach Typ unit+0x1c (zweistufige Sprungtabelle 0x4c28e0 ->
// 0x4c28d0, hier cmp/je-Kette): "Hopper%d" (1..5) nach mission+0x13c, Bishop nach +0x124, bei 0x87..0x8a Zähler +0x108
// und "Rippon" nach +0x134, je mit bt_log. Rückgabe 1.
// FUNCTION: STTA 0x4c27c0
__declspec(naked) int __cdecl c2m7_find_units_4c27c0(uint8_t* /*unit*/, uint8_t* /*mission*/) {
    __asm {
        sub esp, 0x10
        push ebp
        mov ebp, dword ptr [esp + 0x18]
        push esi
        mov eax, dword ptr [ebp + 0x1c]
        add eax, -0x13
        cmp eax, 0x77
        ja L_4c28c2
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4c28e0]
        cmp ecx, 0
        je L_4c280d
        cmp ecx, 1
        je L_4c27e7
        cmp ecx, 2
        je L_4c2876
        cmp ecx, 3
        je L_4c28c2
        int 3  // Sprungtabelle 0x4c28d0 (4 Einträge), ecx vorher geprüft
    L_4c27e7:
        mov ebp, dword ptr [ebp + 0x10]
        mov edx, dword ptr [esp + 0x20]
        push ebp
        push 0x571b98
        mov dword ptr [edx + 0x124], ebp
        call dword ptr [bt_log]
        add esp, 0x8
        mov eax, 0x1
        pop esi
        pop ebp
        add esp, 0x10
        ret
    L_4c280d:
        mov eax, dword ptr [esp + 0x20]
        push ebx
        push edi
        xor esi, esi
        lea ebx, dword ptr [eax + 0x13c]
    L_4c281b:
        lea edi, dword ptr [esi + 0x1]
        lea ecx, dword ptr [esp + 0x10]
        push edi
        push 0x571b8c
        push ecx
        call dword ptr [crt_sprintf]
        lea edx, dword ptr [esp + 0x1c]
        lea eax, dword ptr [ebp + 0x100]
        push edx
        push eax
        call dword ptr [strcmpi_crt]
        add esp, 0x14
        test eax, eax
        jnz L_4c285f
        mov eax, dword ptr [ebp + 0x10]
        mov dword ptr [ebx], eax
        push eax
        lea eax, dword ptr [esp + 0x14]
        push eax
        push esi
        push 0x571b64
        call dword ptr [bt_log]
        add esp, 0x10
    L_4c285f:
        mov esi, edi
        add ebx, 0x4
        cmp esi, 0x5
        jc L_4c281b
        pop edi
        pop ebx
        pop esi
        mov eax, 0x1
        pop ebp
        add esp, 0x10
        ret
    L_4c2876:
        mov esi, dword ptr [esp + 0x20]
        mov ecx, dword ptr [esi + 0x124]
        push ecx
        call dword ptr [send_11a_49ad60]
        mov eax, dword ptr [esi + 0x108]
        lea edx, dword ptr [ebp + 0x100]
        inc eax
        push 0x571b5c
        push edx
        mov dword ptr [esi + 0x108], eax
        call dword ptr [strcmpi_crt]
        add esp, 0xc
        test eax, eax
        jnz L_4c28c2
        mov ebp, dword ptr [ebp + 0x10]
        push ebp
        push 0x571b3c
        mov dword ptr [esi + 0x134], ebp
        call dword ptr [bt_log]
        add esp, 0x8
    L_4c28c2:
        pop esi
        mov eax, 0x1
        pop ebp
        add esp, 0x10
        ret
    }
}
RE_HOOK(0x4c27c0, c2m7_find_units_4c27c0, "83 ec 10 55 8b 6c 24 18");

// Rückruf für Nachricht 0x12b (C2M6, text_4b.cpp): Typ 0x15 ohne Bit 0x10000 zählt mission+0x100. Sondereinheiten
// Bishop/Chaplin/Kursov (mission+0xe8/+0xec/+0xf0) bekommen die Nachrichten 0x225, 0x41c, 0x226 (und 0x228), mit Log.
// Rückgabe 1.
// FUNCTION: STTA 0x4b9cb0
__declspec(naked) int __cdecl c2m6_check_unit_4b9cb0(uint8_t* /*unit*/, uint8_t* /*mission*/) {
    __asm {
        push ebx
        push esi
        mov esi, dword ptr [esp + 0xc]
        push edi
        mov eax, dword ptr [esi + 0x18]
        test eax, 0x10000
        jz L_4b9da7
        xor edi, edi
        mov ebx, 0x1
        test ah, 0x40
        jnz L_4b9db7
        test al, 0x48
        jnz L_4b9db7
        mov ecx, dword ptr [esp + 0x14]
        mov eax, dword ptr [esi + 0x10]
        cmp eax, dword ptr [ecx + 0xe8]
        jnz L_4b9cfd
        push 0x5701cc
        call dword ptr [bt_log]
        add esp, 0x4
        mov edi, ebx
        jmp L_4b9d27
    L_4b9cfd:
        cmp eax, dword ptr [ecx + 0xec]
        jnz L_4b9d0c
        push 0x5701b0
        jmp L_4b9d1d
    L_4b9d0c:
        cmp eax, dword ptr [ecx + 0xf0]
        jnz L_4b9db7
        push 0x570194
    L_4b9d1d:
        call dword ptr [bt_log]
        add esp, 0x4
        xor ebx, ebx
    L_4b9d27:
        mov eax, dword ptr [esi + 0xcc]
        push 0x0
        push 0x1
        push 0x225
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0xcc]
        push 0x0
        push 0xc0000
        push 0x41c
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x20
        cmp edi, 0x1
        push 0x0
        jnz L_4b9d6e
        mov edx, dword ptr [esi + 0xcc]
        push 0x0
        push 0x226
        push edx
        jmp L_4b9d7c
    L_4b9d6e:
        mov eax, dword ptr [esi + 0xcc]
        push 0x1
        push 0x226
        push eax
    L_4b9d7c:
        call dword ptr [input_dispatch]
        add esp, 0x10
        test ebx, ebx
        jnz L_4b9db7
        mov ecx, dword ptr [esi + 0xcc]
        push ebx
        push ebx
        push 0x228
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov eax, 0x1
        pop edi
        pop esi
        pop ebx
        ret
    L_4b9da7:
        cmp dword ptr [esi + 0x1c], 0x15
        jnz L_4b9db7
        mov eax, dword ptr [esp + 0x14]
        inc dword ptr [eax + 0x100]
    L_4b9db7:
        pop edi
        pop esi
        mov eax, 0x1
        pop ebx
        ret
    }
}
RE_HOOK(0x4b9cb0, c2m6_check_unit_4b9cb0, "53 56 8b 74 24 0c");

// Wie 0x523570 mit Grundzeichnung 0x51d490, Listeneinträgen 0x4054b0, Rechtecken 0x51d550, je nach panel+0xb30 Tafel
// 0x51d900 oder Überblendung 0x51dc70 und Titel locale 0x423. Rückgabe 1.
// FUNCTION: STTA 0x51d370
__declspec(naked) int __cdecl panel_draw_title_423_51d370(void* /*view*/, int /*a2*/, void* /*panel*/) {
    __asm {
        mov eax, dword ptr [esp + 0xc]
        mov edx, dword ptr [esp + 0x8]
        push ebx
        push esi
        mov esi, dword ptr [eax + 0x8]
        push edi
        mov edi, dword ptr [esp + 0x10]
        push eax
        mov ecx, dword ptr [esi]
        push edx
        push edi
        mov ebx, dword ptr [ecx + 0x10]
        call dword ptr [send_35fff_table560990_7_51d490]
        mov eax, dword ptr [ebx + 0xc]
        push 0x40000000
        push 0x0
        push 0x0
        mov ecx, dword ptr [eax + 0x4c]
        push ecx
        push edi
        call dword ptr [list58_call_53a780_53b030]
        mov edx, dword ptr [esi + 0x28]
        push -0x1
        push edx
        push edi
        call dword ptr [input_dispatch_833_all_4054b0]
        push esi
        push edi
        call dword ptr [draw_list_rects_51d550]
        mov eax, dword ptr [esi + 0xb30]
        add esp, 0x34
        sub eax, 0x0
        jz L_51d3d2
        dec eax
        jnz L_51d3dc
        push esi
        push edi
        call dword ptr [crossfade_texts_draw_51dc70]
        jmp L_51d3d9
    L_51d3d2:
        push esi
        push edi
        call dword ptr [panel_434_draw_51d900]
    L_51d3d9:
        add esp, 0x8
    L_51d3dc:
        push 0x3fc90fdb
        call dword ptr [global_5bcb18_set]
        mov eax, dword ptr [ebx + 0xc]
        push 0x3e8
        push 0x0
        mov ecx, dword ptr [eax + 0x4c]
        push ecx
        call dword ptr [list_58_find_next_by_key_539f20]
        push 0x423
        mov esi, eax
        call dword ptr [locale_get_string]
        mov ebx, eax
        mov eax, dword ptr [esi + 0x18]
        cdq
        sub eax, edx
        add esp, 0x14
        sar eax, 0x1
        mov dword ptr [esp + 0x18], eax
        push ebx
        fild dword ptr [esp + 0x1c]
        push 0x2
        fiadd dword ptr [esi + 0x10]
        fstp dword ptr [esp + 0x20]
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        call dword ptr [string_sum_table_1c_5384b0]
        cdq
        sub eax, edx
        add esp, 0x8
        sar eax, 0x1
        mov dword ptr [esp + 0x14], eax
        push 0xff3b3b3b
        fild dword ptr [esp + 0x18]
        push 0x3f800000
        fsubr dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x20]
        fild dword ptr [esi + 0xc]
        push edx
        push ecx
        fstp dword ptr [esp]
        push ebx
        push 0x2
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        push edi
        call dword ptr [string_draw_5386a0]
        push 0x0
        call dword ptr [global_5bcb18_set]
        add esp, 0x20
        mov eax, 0x1
        pop edi
        pop esi
        pop ebx
        ret
    }
}
RE_HOOK(0x51d370, panel_draw_title_423_51d370, "8b 44 24 0c 8b 54 24 08");

// Nachrichtenfunktion des Tabelleneintrags 0x51 "SSC2M4_FarmOUT" (text_50.cpp): erst retrievalboat_on_message_5048a0,
// dann 1 = Zielpunkt und Bodenhöhe (0x5061e0) und Drehung (0x53d170) merken, 8 = Objekt +0x64 absenken bis zur Höhe,
// Drehung anwenden (0x53cef0, 0x4704a0). Danach message_on_2_release_notify_538140. Rückgabe: EAX wie im Original.
// FUNCTION: STTA 0x504780
__declspec(naked) int __cdecl farm_out_on_message_504780(uint8_t* /*self*/, int /*a2*/, int /*msg*/, int /*a4*/,
                                                         int /*a5*/) {
    __asm {
        sub esp, 0x10
        mov edx, dword ptr [esp + 0x20]
        push ebx
        mov ebx, dword ptr [esp + 0x20]
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x24]
        sub esp, 0xc
        mov eax, dword ptr [edi + 0x2c]
        mov ecx, esp
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x40]
        mov dword ptr [ecx], ebx
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x34]
        push ecx
        push edi
        call dword ptr [retrievalboat_on_message_5048a0]
        mov eax, ebx
        add esp, 0x14
        dec eax
        jz L_504819
        sub eax, 0x7
        jnz L_50486b
        mov eax, dword ptr [esi + 0x64]
        test eax, eax
        jz L_50486b
        fld dword ptr [eax + 0x20]
        fsub dword ptr ds:[0x55c948]
        fstp dword ptr [eax + 0x20]
        mov ecx, dword ptr [esi + 0x64]
        fld dword ptr [ecx + 0x20]
        fcomp dword ptr [esi + 0x6c]
        fnstsw ax
        test ah, 0x1
        jz L_5047f3
        mov edx, dword ptr [esi + 0x6c]
        mov dword ptr [ecx + 0x20], edx
    L_5047f3:
        mov eax, dword ptr [esi + 0x64]
        lea ecx, dword ptr [esi + 0x70]
        add eax, 0x24
        push eax
        push ecx
        push eax
        call dword ptr [quat_mul_53cef0]
        mov edx, dword ptr [esi + 0x80]
        mov eax, dword ptr [esi + 0x64]
        push edx
        push eax
        call dword ptr [cast_vector_from_quat_4704a0]
        add esp, 0x14
        jmp L_50486b
    L_504819:
        mov eax, dword ptr [edi + 0x14]
        lea ecx, dword ptr [esp + 0x10]
        lea edx, dword ptr [esp + 0x24]
        push ecx
        push edx
        push eax
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov eax, dword ptr [esp + 0x30]
        mov ebp, eax
        mov ecx, dword ptr [eax]
        add eax, 0x4
        push eax
        mov dword ptr [esi + 0x68], ecx
        call dword ptr [ground_height_max_5061e0]
        fstp dword ptr [esi + 0x6c]
        add esi, 0x70
        mov dword ptr [esp + 0x24], 0x0
        mov dword ptr [esp + 0x28], 0x0
        mov edx, dword ptr [ebp + 0x10]
        lea eax, dword ptr [esp + 0x24]
        push esi
        push eax
        mov dword ptr [esp + 0x34], edx
        call dword ptr [euler_xyz_to_quat_53d170]
        add esp, 0x18
    L_50486b:
        mov edx, dword ptr [esp + 0x30]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x40]
        mov ecx, esp
        mov dword ptr [ecx], ebx
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x34]
        push ecx
        push edi
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x10
        ret
    }
}
RE_HOOK(0x504780, farm_out_on_message_504780, "83 ec 10 8b 54 24 20");

// Nachrichtenfunktion des Tabelleneintrags 0x50 "SSC2M4_FarmIN" (text_50.cpp), Code gleich 0x504780.
// Rückgabe: EAX wie im Original.
// FUNCTION: STTA 0x5060c0
__declspec(naked) int __cdecl farm_in_on_message_5060c0(uint8_t* /*self*/, int /*a2*/, int /*msg*/, int /*a4*/,
                                                        int /*a5*/) {
    __asm {
        sub esp, 0x10
        mov edx, dword ptr [esp + 0x20]
        push ebx
        mov ebx, dword ptr [esp + 0x20]
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x24]
        sub esp, 0xc
        mov eax, dword ptr [edi + 0x2c]
        mov ecx, esp
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x40]
        mov dword ptr [ecx], ebx
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x34]
        push ecx
        push edi
        call dword ptr [retrievalboat_on_message_5048a0]
        mov eax, ebx
        add esp, 0x14
        dec eax
        jz L_506159
        sub eax, 0x7
        jnz L_5061ab
        mov eax, dword ptr [esi + 0x64]
        test eax, eax
        jz L_5061ab
        fld dword ptr [eax + 0x20]
        fsub dword ptr ds:[0x55c948]
        fstp dword ptr [eax + 0x20]
        mov ecx, dword ptr [esi + 0x64]
        fld dword ptr [ecx + 0x20]
        fcomp dword ptr [esi + 0x6c]
        fnstsw ax
        test ah, 0x1
        jz L_506133
        mov edx, dword ptr [esi + 0x6c]
        mov dword ptr [ecx + 0x20], edx
    L_506133:
        mov eax, dword ptr [esi + 0x64]
        lea ecx, dword ptr [esi + 0x70]
        add eax, 0x24
        push eax
        push ecx
        push eax
        call dword ptr [quat_mul_53cef0]
        mov edx, dword ptr [esi + 0x80]
        mov eax, dword ptr [esi + 0x64]
        push edx
        push eax
        call dword ptr [cast_vector_from_quat_4704a0]
        add esp, 0x14
        jmp L_5061ab
    L_506159:
        mov eax, dword ptr [edi + 0x14]
        lea ecx, dword ptr [esp + 0x10]
        lea edx, dword ptr [esp + 0x24]
        push ecx
        push edx
        push eax
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov eax, dword ptr [esp + 0x30]
        mov ebp, eax
        mov ecx, dword ptr [eax]
        add eax, 0x4
        push eax
        mov dword ptr [esi + 0x68], ecx
        call dword ptr [ground_height_max_5061e0]
        fstp dword ptr [esi + 0x6c]
        add esi, 0x70
        mov dword ptr [esp + 0x24], 0x0
        mov dword ptr [esp + 0x28], 0x0
        mov edx, dword ptr [ebp + 0x10]
        lea eax, dword ptr [esp + 0x24]
        push esi
        push eax
        mov dword ptr [esp + 0x34], edx
        call dword ptr [euler_xyz_to_quat_53d170]
        add esp, 0x18
    L_5061ab:
        mov edx, dword ptr [esp + 0x30]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x40]
        mov ecx, esp
        mov dword ptr [ecx], ebx
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x34]
        push ecx
        push edi
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x10
        ret
    }
}
RE_HOOK(0x5060c0, farm_in_on_message_5060c0, "83 ec 10 8b 54 24 20");

// Ereignisrückruf mit Kontext (Objekt, Index) für event_insert_type_field_5421a0 (text_44.cpp), Sprungtabelle 0x440160
// (11 Fälle): Zustand obj+0x60, obj+0x180 = 0xb, 0x43ea10, 0x433d10, bei Index 10 Nachricht 0x21b (1 oder 2 nach
// Bit 2 in obj+0x58), meist flags58_clear_43ea80. Rückgabe: EAX wie im Original.
// FUNCTION: STTA 0x440040
__declspec(naked) int __cdecl anim_event_440040(void* /*unused*/, int* /*ctx*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        push esi
        push edi
        mov esi, dword ptr [eax]
        mov eax, dword ptr [eax + 0x4]
        cmp eax, 0xa
        mov edi, dword ptr [esi + 0x60]
        ja L_440150
        cmp eax, 0
        je L_44005e
        cmp eax, 1
        je L_440067
        cmp eax, 2
        je L_440101
        cmp eax, 3
        je L_4400b9
        cmp eax, 4
        je L_44008a
        cmp eax, 5
        je L_44009d
        cmp eax, 6
        je L_4400b0
        cmp eax, 7
        je L_4400cc
        cmp eax, 8
        je L_4400f8
        cmp eax, 9
        je L_440101
        cmp eax, 10
        je L_440115
        int 3  // Sprungtabelle 0x440160 (11 Einträge), eax vorher geprüft
    L_44005e:
        mov eax, dword ptr [esi + 0x64]
        pop edi
        mov dword ptr [esi + 0x60], eax
        pop esi
        ret
    L_440067:
        mov eax, dword ptr [esi + 0x58]
        mov ecx, dword ptr [esi + 0x64]
        test al, 0x2
        mov dword ptr [esi + 0x60], ecx
        jnz L_440150
        and al, 0xfe
        push edi
        push esi
        mov dword ptr [esi + 0x58], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44008a:
        mov eax, dword ptr [esi + 0x64]
        push edi
        push esi
        mov dword ptr [esi + 0x60], eax
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_44009d:
        mov ecx, dword ptr [esi + 0x64]
        push edi
        push esi
        mov dword ptr [esi + 0x60], ecx
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_4400b0:
        push esi
        call dword ptr [state_toggle_f8_433d10]
        add esp, 0x4
    L_4400b9:
        mov edx, dword ptr [esi + 0x64]
        push edi
        push esi
        mov dword ptr [esi + 0x60], edx
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_4400cc:
        mov eax, dword ptr [esi + 0x64]
        push esi
        mov dword ptr [esi + 0x180], 0xb
        mov dword ptr [esi + 0x60], eax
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
    L_4400f8:
        mov ecx, dword ptr [esi + 0x64]
        pop edi
        mov dword ptr [esi + 0x60], ecx
        pop esi
        ret
    L_440101:
        push edi
        push esi
        mov dword ptr [esi + 0x60], 0xc
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    L_440115:
        mov al, byte ptr [esi + 0x58]
        mov edx, dword ptr [esi + 0x64]
        test al, 0x4
        mov dword ptr [esi + 0x60], edx
        push 0x0
        jz L_440137
        mov eax, dword ptr [esi + 0x2c]
        push 0x2
        push 0x21b
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        jmp L_440148
    L_440137:
        mov edx, dword ptr [esi + 0x2c]
        push 0x1
        push 0x21b
        mov eax, dword ptr [edx + 0xcc]
        push eax
    L_440148:
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_440150:
        push edi
        push esi
        call dword ptr [flags58_clear_43ea80]
        add esp, 0x8
        pop edi
        pop esi
        ret
    }
}
RE_HOOK(0x440040, anim_event_440040, "8b 44 24 08 56 57");

// Nachrichtenfunktion des Tabelleneintrags 0x41 "SSC1M2SS2" (text_50.cpp): 1 = einrichten ("ShipExplode", 0x5bb14c =
// self), 2 = Log, 0xc14 = bei a5[3] == 0 Nachricht 0x93a und zwei Rauchwolken (0x501250), Log. Danach
// message_on_2_release_notify_538140. Rückgabe: EAX wie im Original.
// FUNCTION: STTA 0x501120
__declspec(naked) int __cdecl ssc1m2ss2_on_message_501120(uint8_t* /*self*/, int /*a2*/, uint32_t /*msg*/, int /*a4*/,
                                                          int* /*a5*/) {
    __asm {
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x18]
        mov ebx, dword ptr [esp + 0x1c]
        push esi
        mov esi, dword ptr [esp + 0x10]
        push edi
        mov edi, dword ptr [esp + 0x1c]
        mov eax, dword ptr [esi + 0x2c]
        cmp edi, 0xc13
        mov eax, dword ptr [eax + 0x8]
        ja L_5011a6
        cmp edi, 0xc13
        jz L_501195
        mov ecx, edi
        dec ecx
        jz L_501172
        dec ecx
        jnz L_501221
        push 0x587838
        mov dword ptr ds:[0x5bb14c], 0x0
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_501221
    L_501172:
        mov dword ptr ds:[0x5bb14c], esi
        mov dword ptr [eax + 0x8], ebp
        mov ecx, dword ptr [ebx]
        push 0x1
        push 0x587818
        push ebp
        mov dword ptr [eax + 0xc], ecx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        add esp, 0xc
        jmp L_501221
    L_501195:
        push 0x0
        push 0x0
        push 0x2
        push esi
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_501221
    L_5011a6:
        cmp edi, 0xc14
        jnz L_501221
        mov eax, dword ptr [ebx + 0xc]
        test eax, eax
        jnz L_501210
        push 0x0
        push 0x0
        push 0x93a
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        lea edx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x2c], 0x4398d99a
        push edx
        mov dword ptr [esp + 0x34], 0x4427199a
        mov dword ptr [esp + 0x38], 0x41666666
        call dword ptr [smoke_created_501250]
        lea eax, dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x30], 0x4396a666
        push eax
        mov dword ptr [esp + 0x38], 0x4426f333
        mov dword ptr [esp + 0x3c], 0x4169999a
        call dword ptr [smoke_created_501250]
        add esp, 0x18
    L_501210:
        mov ecx, dword ptr [ebx + 0x18]
        push ecx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_501221:
        mov eax, dword ptr [esp + 0x18]
        sub esp, 0xc
        mov edx, esp
        push eax
        push esi
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], ebx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
}
RE_HOOK(0x501120, ssc1m2ss2_on_message_501120, "53 55 8b 6c 24 18");

// Rasterrückruf: Richtung vom Punkt ctx+8 zum Objekt (z angehoben) normalisieren (gleiche x/y: (0, 0, 1)), fn_4a5280
// mit dem Auslöser **ctx+0x14, bei ctx+4 != 0 zusätzlich send_235_42df10. Rückgabe 1.
// FUNCTION: STTA 0x45b060
__declspec(naked) int __cdecl grid_push_from_point_45b060(void* /*unused*/, uint8_t* /*obj*/, uint8_t* /*ctx*/) {
    __asm {
        sub esp, 0x18
        push ebx
        push esi
        push edi
        mov edi, dword ptr [esp + 0x2c]
        mov esi, dword ptr [esp + 0x30]
        fld dword ptr [edi + 0x20]
        fld dword ptr [edi + 0x28]
        fadd dword ptr ds:[0x55c358]
        lea ebx, dword ptr [edi + 0x20]
        mov eax, dword ptr [edi + 0x24]
        mov dword ptr [esp + 0x1c], eax
        fstp dword ptr [esp + 0x20]
        fcom dword ptr [esi + 0x8]
        fnstsw ax
        test ah, 0x40
        jz L_45b0c4
        fld dword ptr [esp + 0x1c]
        fcomp dword ptr [esi + 0xc]
        fnstsw ax
        test ah, 0x40
        jz L_45b0c4
        fstp st
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0xc], 0x0
        mov dword ptr [esp + 0x10], 0x0
        mov dword ptr [esp + 0x14], 0x3f800000
        jmp L_45b13c
    L_45b0c4:
        fsub dword ptr [esi + 0x8]
        push ecx
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x20]
        fsub dword ptr [esi + 0xc]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x24]
        fsub dword ptr [esi + 0x10]
        fst dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        faddp st(1), st
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x10]
        faddp st(1), st
        fstp dword ptr [esp]
        call dword ptr [sqrt_guarded_53c9f0]
        fst dword ptr [esp + 0x30]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jnz L_45b13c
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [esp + 0x2c]
        fld st
        fmul dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0xc]
        fld st
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x14]
    L_45b13c:
        mov eax, dword ptr [esi + 0x14]
        mov edx, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0xc]
        push 0x0
        push ecx
        mov ecx, dword ptr [eax]
        push ebx
        push edx
        push edi
        push ecx
        call dword ptr [fn_4a5280]
        mov ecx, dword ptr [esi + 0x4]
        add esp, 0x18
        test ecx, ecx
        jz L_45b178
        mov edx, dword ptr [edi + 0x1c]
        push 0x1
        push edx
        mov edx, dword ptr [esi + 0x14]
        mov edx, dword ptr [edx]
        mov edx, dword ptr [edx + 0x1c]
        push edx
        push eax
        push ecx
        call dword ptr [send_235_42df10]
        add esp, 0x14
    L_45b178:
        pop edi
        pop esi
        mov eax, 0x1
        pop ebx
        add esp, 0x18
        ret
    }
}
RE_HOOK(0x45b060, grid_push_from_point_45b060, "83 ec 18 53 56 57");

// Rasterrückruf zur Zielwahl (text_47.cpp): Objekt mit passender Maske ctx[0], nicht Typ 0x1e/0x2d/0x4a5730, frei
// (Nachricht 0x21c == 0), im Abstand unter Reichweite (Nachricht 0x250) und näher als bisher (ctx[1]) und im Kegel
// (0x478440): ctx[2] = obj, ctx[1] = Abstand². Rückgabe 1.
// FUNCTION: STTA 0x478310
__declspec(naked) int __cdecl target_pick_in_cone_478310(void* /*unused*/, uint8_t* /*obj*/, uint32_t* /*ctx*/) {
    __asm {
        sub esp, 0xc
        push esi
        mov esi, dword ptr [esp + 0x18]
        push edi
        mov edi, dword ptr [esp + 0x20]
        mov eax, dword ptr [esi + 0x14]
        test dword ptr [edi], eax
        jz L_478429
        mov ecx, dword ptr [esi + 0x1c]
        push ecx
        call dword ptr [is_33_36_or_39_3b_4a5730]
        add esp, 0x4
        test eax, eax
        jnz L_478429
        mov eax, dword ptr [esi + 0x1c]
        cmp eax, 0x1e
        jz L_478429
        cmp eax, 0x2d
        jz L_478429
        mov edx, dword ptr [esi + 0xcc]
        push 0x0
        push 0x0
        push 0x21c
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_478429
        fld dword ptr [esi + 0x20]
        fsub dword ptr [edi + 0xc]
        mov eax, dword ptr [edi + 0x18]
        push 0x0
        push 0x0
        push 0x250
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esi + 0x24]
        fsub dword ptr [edi + 0x10]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esi + 0x28]
        fsub dword ptr [edi + 0x14]
        fst dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x18]
        mov ecx, dword ptr [eax]
        mov eax, dword ptr [esi + 0xcc]
        push eax
        faddp st(1), st
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x18]
        mov edx, dword ptr [ecx + 0x88]
        mov dword ptr [esp + 0x30], edx
        faddp st(1), st
        fstp dword ptr [esp + 0x2c]
        call dword ptr [input_dispatch]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [eax]
        add esp, 0x10
        fld st
        fmul st, st(1)
        fld dword ptr [esp + 0x1c]
        fcompp
        fnstsw ax
        test ah, 0x1
        fstp st
        jz L_478429
        fld dword ptr [esp + 0x1c]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_478429
        fld dword ptr [esp + 0x1c]
        fcomp dword ptr [edi + 0x4]
        fnstsw ax
        test ah, 0x1
        jz L_478429
        mov edx, dword ptr [edi + 0x18]
        lea ecx, dword ptr [esp + 0x8]
        push ecx
        push edx
        call dword ptr [angle_inside_cone_478440]
        add esp, 0x8
        test eax, eax
        jz L_478429
        mov eax, dword ptr [esp + 0x1c]
        mov dword ptr [edi + 0x8], esi
        mov dword ptr [edi + 0x4], eax
    L_478429:
        pop edi
        mov eax, 0x1
        pop esi
        add esp, 0xc
        ret
    }
}
RE_HOOK(0x478310, target_pick_in_cone_478310, "83 ec 0c 56 8b 74 24 18");

// Nachrichtenfunktion des Tabelleneintrags 0x48 "SSC1M6SS3" (text_50.cpp): 1 = "SetTerranMode" auflösen, Objekt
// "Troop01" an das eigene Objekt binden, 2 = Nachricht 0x27f und Log, 0xc14 = stss_set_terran_mode_51a9b0, Log.
// Danach message_on_2_release_notify_538140. Rückgabe: EAX wie im Original.
// FUNCTION: STTA 0x503290
__declspec(naked) int __cdecl ssc1m6ss3_on_message_503290(uint8_t* /*self*/, int /*a2*/, uint32_t /*msg*/, int /*a4*/,
                                                          int* /*a5*/) {
    __asm {
        push ecx
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x18]
        mov ebx, dword ptr [esp + 0x24]
        mov ebp, dword ptr [esp + 0x28]
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x20]
        cmp eax, 0xc13
        ja L_50336c
        cmp eax, 0xc13
        jz L_50335b
        dec eax
        jz L_5032f5
        dec eax
        jnz L_503395
        mov ecx, dword ptr [esi + 0x10]
        push 0x0
        push 0x0
        push 0x27f
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        push 0x588284
        call dword ptr [bt_log]
        add esp, 0x14
        jmp L_503395
    L_5032f5:
        mov dword ptr [esi + 0x8], ebx
        mov eax, dword ptr [ebp]
        push 0x1
        push 0x588268
        push ebx
        mov dword ptr [esi + 0xc], eax
        mov dword ptr [esi + 0x18], 0x0
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov eax, dword ptr [edi + 0x14]
        lea ecx, dword ptr [esp + 0x1c]
        lea edx, dword ptr [esp + 0x24]
        push ecx
        push edx
        push eax
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov eax, dword ptr [esp + 0x30]
        add esp, 0x18
        test eax, eax
        mov dword ptr [esi + 0x10], eax
        jz L_503395
        mov ecx, dword ptr [esi + 0x8]
        push 0x58827c
        push ecx
        call dword ptr [table_entry_by_name_51bb70]
        mov ecx, dword ptr [eax + 0x40]
        mov edx, dword ptr [esi + 0x10]
        and ecx, 0xfffffffc
        add esp, 0x8
        or ecx, 0x4
        mov dword ptr [eax + 0x90], edx
        mov dword ptr [eax + 0x40], ecx
        jmp L_503395
    L_50335b:
        push 0x0
        push 0x0
        push 0x2
        push edi
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_503395
    L_50336c:
        cmp eax, 0xc14
        jnz L_503395
        mov eax, dword ptr [ebp + 0xc]
        test eax, eax
        jnz L_503384
        push ebp
        push ebx
        call dword ptr [stss_set_terran_mode_51a9b0]
        add esp, 0x8
    L_503384:
        mov edx, dword ptr [ebp + 0x18]
        push edx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_503395:
        mov ecx, dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x1c]
        sub esp, 0xc
        mov eax, esp
        push edx
        push edi
        mov dword ptr [eax], ecx
        mov dword ptr [eax + 0x4], ebx
        mov dword ptr [eax + 0x8], ebp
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
RE_HOOK(0x503290, ssc1m6ss3_on_message_503290, "51 53 55 56 57 8b 7c 24 18");

// Rasterrückruf (text_45.cpp): Objekt mit Masse über 0 im Radius p+0x1a8 um p+0x19c: für jeden der 10 aktiven Einträge
// ab p+8 (40 Byte, Bit 0 in +0x1c) im Radius fn_4a5280(*p, obj, Abstand, obj+0x20, (0, 0, 0), 0). Rückgabe 1.
// FUNCTION: STTA 0x453d90
__declspec(naked) int __cdecl grid_apply_blasts_453d90(void* /*unused*/, uint8_t* /*obj*/, float* /*p*/) {
    __asm {
        sub esp, 0xc
        push ebx
        push ebp
        push edi
        mov edi, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0xc], 0x0
        mov dword ptr [esp + 0x10], 0x0
        fld dword ptr [edi + 0x84]
        fcomp dword ptr ds:[0x55c324]
        mov dword ptr [esp + 0x14], 0x0
        fnstsw ax
        test ah, 0x41
        jz L_453dd1
        pop edi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0xc
        ret
    L_453dd1:
        mov ebp, dword ptr [esp + 0x24]
        lea ebx, dword ptr [edi + 0x20]
        fld dword ptr [ebx]
        fsub dword ptr [ebp + 0x19c]
        fld dword ptr [edi + 0x24]
        fsub dword ptr [ebp + 0x1a0]
        fld dword ptr [edi + 0x28]
        fsub dword ptr [ebp + 0x1a4]
        fld dword ptr [ebp + 0x1a8]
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
        jz L_453e29
        pop edi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0xc
        ret
    L_453e29:
        push esi
        lea esi, dword ptr [ebp + 0x8]
        mov dword ptr [esp + 0x24], 0xa
    L_453e35:
        test byte ptr [esi + 0x1c], 0x1
        jz L_453ea3
        fld dword ptr [ebx]
        fsub dword ptr [esi]
        fld dword ptr [edi + 0x24]
        fsub dword ptr [esi + 0x4]
        fld dword ptr [edi + 0x28]
        fsub dword ptr [esi + 0x8]
        fld st
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fst dword ptr [esp + 0x28]
        fstp st(3)
        fstp st
        fstp st
        fld dword ptr [esi + 0xc]
        fld st
        fmul st, st(1)
        fxch st(1)
        fxch st(2)
        fcompp
        fnstsw ax
        test ah, 0x41
        fstp st
        jz L_453ea3
        mov eax, dword ptr [esp + 0x28]
        push eax
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esp + 0x2c]
        mov edx, dword ptr [esp + 0x2c]
        mov eax, dword ptr [ebp]
        lea ecx, dword ptr [esp + 0x14]
        push 0x0
        push ecx
        push ebx
        push edx
        push edi
        push eax
        call dword ptr [fn_4a5280]
        add esp, 0x1c
    L_453ea3:
        mov eax, dword ptr [esp + 0x24]
        add esi, 0x28
        dec eax
        mov dword ptr [esp + 0x24], eax
        jnz L_453e35
        pop esi
        pop edi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0xc
        ret
    }
}
RE_HOOK(0x453d90, grid_apply_blasts_453d90, "83 ec 0c 53 55 57");

// Rasterrückruf (text_47.cpp): Typen 0x39/0x3a bekommen Nachricht 0x1c16, sonst Richtung self -> obj (z angehoben)
// normalisieren wie 0x45b060 und fn_4a5280(self, obj, Abstand, obj+0x20, Richtung, 0). Rückgabe 1.
// FUNCTION: STTA 0x472190
__declspec(naked) int __cdecl grid_push_away_472190(uint8_t* /*self*/, uint8_t* /*obj*/) {
    __asm {
        sub esp, 0x18
        push esi
        mov esi, dword ptr [esp + 0x24]
        mov eax, dword ptr [esi + 0x1c]
        cmp eax, 0x39
        jc L_4721c7
        cmp eax, 0x3a
        ja L_4721c7
        mov eax, dword ptr [esi + 0xcc]
        push 0x0
        push 0x0
        push 0x1c16
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov eax, 0x1
        pop esi
        add esp, 0x18
        ret
    L_4721c7:
        fld dword ptr [esi + 0x20]
        fld dword ptr [esi + 0x28]
        push ebx
        lea ebx, dword ptr [esi + 0x20]
        fadd dword ptr ds:[0x55c358]
        push edi
        mov edi, dword ptr [esp + 0x28]
        mov ecx, dword ptr [esi + 0x24]
        mov dword ptr [esp + 0x1c], ecx
        fstp dword ptr [esp + 0x20]
        fcom dword ptr [edi + 0x20]
        fnstsw ax
        test ah, 0x40
        jz L_472223
        fld dword ptr [esp + 0x1c]
        fcomp dword ptr [edi + 0x24]
        fnstsw ax
        test ah, 0x40
        jz L_472223
        fstp st
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0xc], 0x0
        mov dword ptr [esp + 0x10], 0x0
        mov dword ptr [esp + 0x14], 0x3f800000
        jmp L_47229b
    L_472223:
        fsub dword ptr [edi + 0x20]
        push ecx
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x20]
        fsub dword ptr [edi + 0x24]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x24]
        fsub dword ptr [edi + 0x28]
        fst dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        faddp st(1), st
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x10]
        faddp st(1), st
        fstp dword ptr [esp]
        call dword ptr [sqrt_guarded_53c9f0]
        fst dword ptr [esp + 0x30]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jnz L_47229b
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [esp + 0x2c]
        fld st
        fmul dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0xc]
        fld st
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x14]
    L_47229b:
        mov eax, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0xc]
        push 0x0
        push edx
        push ebx
        push eax
        push esi
        push edi
        call dword ptr [fn_4a5280]
        add esp, 0x18
        mov eax, 0x1
        pop edi
        pop ebx
        pop esi
        add esp, 0x18
        ret
    }
}
RE_HOOK(0x472190, grid_push_away_472190, "83 ec 18 56 8b 74 24 24");

// Nachrichtenfunktion des Tabelleneintrags 0xac (text_49.cpp): ohne Daten (self+0x2c == 0) gleich weiter an
// message_on_2_release_notify_538140. Sonst 1 = a4 merken, 0x23c = Block 0x4c mit Position a4 und
// Richtung a5 über dispatch_113_49ade0, 0x216/0x241/0x244/0x24f = 0, 0x245 = 0xd6, sonst
// message_on_2_release_notify_538140.
// FUNCTION: STTA 0x45c490
__declspec(naked) int __cdecl entry_ac_on_message_45c490(uint8_t* /*self*/, int /*a2*/, uint32_t /*msg*/, int* /*a4*/,
                                                         int* /*a5*/) {
    __asm {
        sub esp, 0x40
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x4c]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        test eax, eax
        jnz L_45c4d1
        mov ecx, dword ptr [esp + 0x5c]
        mov edx, dword ptr [esp + 0x60]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x70]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0x64]
        push edx
        push ebp
        mov dword ptr [eax + 0x8], ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x40
        ret
    L_45c4d1:
        mov esi, dword ptr [esp + 0x5c]
        mov eax, dword ptr [eax + 0x8]
        mov ebx, dword ptr [esp + 0x64]
        mov edi, dword ptr [esp + 0x60]
        cmp esi, 0x241
        ja L_45c574
        cmp esi, 0x241
        jz L_45c5b5
        mov ecx, esi
        dec ecx
        jz L_45c570
        sub ecx, 0x215
        jz L_45c5b5
        sub ecx, 0x26
        jnz L_45c585
        mov eax, dword ptr [eax]
        mov edx, ebx
        push 0x0
        mov ecx, dword ptr [eax + 0x14]
        mov dword ptr [esp + 0x38], eax
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x18], ecx
        mov dword ptr [esp + 0x40], eax
        mov eax, edi
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x14], 0x4c
        mov dword ptr [esp + 0x44], ecx
        mov ecx, dword ptr [eax]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x1c], ecx
        mov dword ptr [esp + 0x48], edx
        mov edx, dword ptr [eax + 0x4]
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x34], 0x0
        mov eax, dword ptr [eax + 0x8]
        push ecx
        mov dword ptr [esp + 0x24], edx
        mov dword ptr [esp + 0x28], eax
        mov dword ptr [esp + 0x40], 0x1
        call dword ptr [dispatch_113_49ade0]
        add esp, 0x8
        jmp L_45c585
    L_45c570:
        mov dword ptr [eax], edi
        jmp L_45c585
    L_45c574:
        mov eax, esi
        sub eax, 0x244
        jz L_45c5b5
        dec eax
        jz L_45c5a8
        sub eax, 0xa
        jz L_45c5b5
    L_45c585:
        mov eax, dword ptr [esp + 0x58]
        sub esp, 0xc
        mov edx, esp
        push eax
        push ebp
        mov dword ptr [edx], esi
        mov dword ptr [edx + 0x4], edi
        mov dword ptr [edx + 0x8], ebx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x40
        ret
    L_45c5a8:
        mov eax, 0xd6
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x40
        ret
    L_45c5b5:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x40
        ret
    }
}
RE_HOOK(0x45c490, entry_ac_on_message_45c490, "83 ec 40 53 55 8b 6c 24 4c");

// Rückruf für 0x49c400 (text_49_w151.cpp): überlappen sich a und b (Radien +0x10) und ist b nicht ausgenommen (Bit 0x10
// in +0x7c, Nachricht 0x2f), dann Abstoßung ((d - ra - rb) * 0x55c308 / d) * Abstandsvektor auf *ctx addieren (z = 0
// bei Bit 0 in a+0x7c), ctx[1] = 1. Rückgabe 1.
// FUNCTION: STTA 0x49cb30
__declspec(naked) int __cdecl repel_accumulate_49cb30(uint8_t* /*a*/, uint8_t* /*b*/, int* /*ctx*/) {
    __asm {
        sub esp, 0x18
        push ebx
        mov ebx, dword ptr [esp + 0x28]
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x28]
        mov ebp, dword ptr [ebx]
        push edi
        mov edi, dword ptr [esp + 0x30]
        cmp edi, esi
        jz L_49cc53
        test byte ptr [edi + 0x7c], 0x10
        jnz L_49cc53
        fld dword ptr [edi + 0x1c]
        fsub dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [edi + 0x20]
        fsub dword ptr [esi + 0x20]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [edi + 0x24]
        fsub dword ptr [esi + 0x24]
        fst dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        faddp st(1), st
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x10]
        faddp st(1), st
        fst dword ptr [esp + 0x34]
        fld dword ptr [edi + 0x10]
        fadd dword ptr [esi + 0x10]
        fld st
        fmul st, st(1)
        fxch st(1)
        fxch st(2)
        fcompp
        fnstsw ax
        test ah, 0x1
        fstp st
        jz L_49cc53
        mov eax, dword ptr [esi + 0x8]
        mov eax, dword ptr [eax + 0x14]
        test eax, eax
        jz L_49cbd3
        push edi
        push esi
        push 0x2f
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_49cbd3
        test byte ptr [edi + 0x7c], 0x20
        jz L_49cc53
    L_49cbd3:
        mov ecx, dword ptr [esp + 0x34]
        push ecx
        call dword ptr [sqrt_guarded_53c9f0]
        fcom dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jz L_49cbfc
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        fstp st
        pop ebx
        add esp, 0x18
        ret
    L_49cbfc:
        fld st
        fsub dword ptr [esi + 0x10]
        test byte ptr [esi + 0x7c], 0x1
        fsub dword ptr [edi + 0x10]
        fmul dword ptr ds:[0x55c308]
        fdivrp st(1), st
        fld st
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x1c]
        fld st
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x20]
        fmul dword ptr [esp + 0x18]
        jz L_49cc32
        fstp st
        fld dword ptr ds:[0x55c324]
    L_49cc32:
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [ebp]
        fstp dword ptr [ebp]
        fld dword ptr [esp + 0x20]
        fadd dword ptr [ebp + 0x4]
        fstp dword ptr [ebp + 0x4]
        fadd dword ptr [ebp + 0x8]
        fstp dword ptr [ebp + 0x8]
        mov dword ptr [ebx + 0x4], 0x1
    L_49cc53:
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0x18
        ret
    }
}
RE_HOOK(0x49cb30, repel_accumulate_49cb30, "83 ec 18 53 8b 5c 24 28");
