// Welle 23, Paket 1: Rückrufe bis etwa 150 Byte, die bisher nur als Direktwert vorkamen (table_entry_call,
// list_foreach_*, event_insert_*, grid_visit_cells, qsort, DLGPROC). Beleg ghidra/dump.py <adresse>, Rückgabe immer EAX
// beim RET; x87-Ketten als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
template <class T = int, class P>
T& at(P p, int offset) {
    return *reinterpret_cast<T*>((uintptr_t)(p) + offset);
}

const char* str(uint32_t addr) {
    return reinterpret_cast<const char*>(static_cast<uintptr_t>(addr));
}

auto* const input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
auto* const bt_log = re::orig<int __cdecl(const char*, ...)>(0x531e00);
auto* const bt_fatal = re::orig<int __cdecl(const char*, ...)>(0x531f30);
auto* const global_5b7ec8_get = re::orig<int __cdecl()>(0x4edae0);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const global_5b7e88_get = re::orig<int __cdecl()>(0x4effd0);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const global_5b7ff8_get = re::orig<int __cdecl()>(0x4f0ca0);
auto* const global_5b7ef8_get = re::orig<int __cdecl()>(0x4effc0);
auto* const global_5b1910_get = re::orig<int __cdecl()>(0x402da0);
auto* const global_5b859c_addr = re::orig<uint32_t* __cdecl()>(0x4f1e20);
auto* const display_get = re::orig<int __cdecl()>(0x402450);
auto* const locale_current_index = re::orig<int __cdecl()>(0x4017b0);
auto* const link_set_dir_488240 = re::orig<int __cdecl(int, int, int)>(0x488240);
auto* const link_set_bits22_488330 = re::orig<int __cdecl(int, int, int)>(0x488330);
auto* const strcmpi_crt = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
auto* const fn_55ba20 = re::orig<int __cdecl(const char*, const char*, int)>(0x55ba20);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(int, int, int, int, int, int, uint32_t)>(0x5405b0);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(int, int, float)>(0x5402d0);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(int)>(0x53f970);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(int, int, int, int, int)>(0x538140);
auto* const camera_control_setup_4f18b0 = re::orig<int __cdecl(int, int, int, int, int)>(0x4f18b0);
auto* const camera_control_end_4f1bc0 = re::orig<int __cdecl()>(0x4f1bc0);
auto* const camera_control_flag1_set_4f19e0 = re::orig<int __cdecl()>(0x4f19e0);
auto* const units_set_flag_800000_4f17d0 = re::orig<int __cdecl()>(0x4f17d0);
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const list_foreach_others_48d950 = re::orig<int __cdecl(int, int, int, int)>(0x48d950);
auto* const send_11a_49ad60 = re::orig<int __cdecl(int)>(0x49ad60);
auto* const send_11b_49adc0 = re::orig<int __cdecl()>(0x49adc0);
auto* const send_cmd_35fff_4cdac0 = re::orig<int __cdecl(int, int, int)>(0x4cdac0);
auto* const send_35fff_table560990_7_51d490 = re::orig<int __cdecl(int, int, int)>(0x51d490);
auto* const send_35fff_table560990_3_52ce00 = re::orig<int __cdecl(int, int, int)>(0x52ce00);
auto* const draw_bars_52cec0 = re::orig<int __cdecl(int)>(0x52cec0);
auto* const list58_call_53a780_53b030 = re::orig<int __cdecl(int, int, uint32_t, uint32_t, uint32_t)>(0x53b030);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, int)>(0x4f4870);
auto* const byte_table280_set = re::orig<int __cdecl(int, int, uint32_t)>(0x533570);
auto* const table280_byte_533550 = re::orig<uint32_t __cdecl(int, uint32_t)>(0x533550);
auto* const world_icon_add_4948e0 = re::orig<int __cdecl(int, int, int, const void*, int)>(0x4948e0);
auto* const id_in_set_41f9f0 = re::orig<int __cdecl(int)>(0x41f9f0);
auto* const tree_find_by_key_field_ec_54a410 = re::orig<int __cdecl(int, const char*)>(0x54a410);
auto* const obj_sphere_walk2_549650 = re::orig<int __cdecl(int, int, uint32_t, int, int)>(0x549650);
auto* const pos_quat_to_matrix4_53f580 = re::orig<int __cdecl(int, int)>(0x53f580);
auto* const inverse_pos_quat_to_matrix4_53f500 = re::orig<int __cdecl(int, int)>(0x53f500);
auto* const string_draw_minus_scaled_width_5386e0 =
    re::orig<int __cdecl(int, int, const char*, float, int, uint32_t, int)>(0x5386e0);
auto* const table_instance_new_5379f0 = re::orig<int __cdecl(int, int, int, const void*, int)>(0x5379f0);
auto* const node_foreach_others_set_flag31_4f15d0 = re::orig<int __cdecl(int, int)>(0x4f15d0);
auto* const c3m5_stampeding_bug_setup_4e20a0 = re::orig<int __cdecl(int, int)>(0x4e20a0);
auto* const c3m4_check_computer_units_4dfe70 = re::orig<int __cdecl(int)>(0x4dfe70);
auto* const unit_type_index_by_name_49b890 = re::orig<int __cdecl(const char*)>(0x49b890);
auto* const light_nodes_refresh_4943b0 = re::orig<int __cdecl(const void*)>(0x4943b0);
auto* const ai_edit_node_load_registry_485d00 = re::orig<int __cdecl(int, int, int, int)>(0x485d00);
auto* const limit_scale_439c20 = re::orig<int __cdecl(int*)>(0x439c20);
auto* const fn_4395c0 = re::orig<int __cdecl(int*, int)>(0x4395c0);
auto* const ray_vs_bounds_54a280 = re::orig<int __cdecl(int, int, int, float, float*, float*)>(0x54a280);
auto* const ray_sphere_tree_trace_549420 = re::orig<int __cdecl(int, int, int, float, float*, float*)>(0x549420);

int& g_node_5d20fc = re::global<int>(0x5d20fc);
int& g_5b2928 = re::global<int>(0x5b2928);
int& g_5b2474 = re::global<int>(0x5b2474);
int& g_dat_5bb4c0 = re::global<int>(0x5bb4c0);  // Tabelle, Index = Einheitenart (+0x1c)
int& g_dat_56a318 = re::global<int>(0x56a318);
int& g_dat_56a31c = re::global<int>(0x56a31c);
int& g_dat_56a320 = re::global<int>(0x56a320);
int& g_dat_5c6bc4 = re::global<int>(0x5c6bc4);
uint32_t& g_dat_5c6bac = re::global<uint32_t>(0x5c6bac);
uint32_t& g_dat_5c6bcc = re::global<uint32_t>(0x5c6bcc);
uint32_t& g_dat_5c6bd0 = re::global<uint32_t>(0x5c6bd0);
uint32_t& g_dat_5c6bd4 = re::global<uint32_t>(0x5c6bd4);
uint32_t& g_dat_5c6bf4 = re::global<uint32_t>(0x5c6bf4);
const float& g_volume_min = re::global<const float>(0x55c324);  // 0.0
const float& x7_const_55c308 = re::global<const float>(0x55c308);
const float& g_float_55c354 = re::global<const float>(0x55c354);
const float& g_float_55c358 = re::global<const float>(0x55c358);
const float& g_float_55c360 = re::global<const float>(0x55c360);
const float& const_55c55c = re::global<const float>(0x55c55c);
const float& g_float_55c62c = re::global<const float>(0x55c62c);
const float& g_float_55c638 = re::global<const float>(0x55c638);
const float& g_float_55c920 = re::global<const float>(0x55c920);
const float& k = re::global<const float>(0x55c944);
}  // namespace

// ---- Konstanten und kleine Felder

// Tabelleneintrag 0xe0 (text_47.cpp): Rückruf ohne Wirkung, Rückgabe 0. Drei Byte, danach Füll-Bytes 0x90.
// FUNCTION: STTA 0x472180
int __cdecl return_0_472180() {
    return 0;
}
RE_HOOK(0x472180, return_0_472180, "33 c0 c3 90 90");

// FUNCTION: STTA 0x402d00
int __cdecl return_1_402d00() {
    return 1;
}
RE_HOOK(0x402d00, return_1_402d00, "b8 01 00 00 00 c3");

// Ereignisrückruf "bugholeexplode": Bit 8 in (*ctx)+0x38 setzen. Rückgabe *ctx (EAX).
// FUNCTION: STTA 0x46f270
int __cdecl event_flag38_set8_46f270(int, int* ctx) {
    const int o = ctx[0];
    at<uint32_t>(o, 0x38) |= 8;
    return o;
}
RE_HOOK(0x46f270, event_flag38_set8_46f270, "8b 44 24 08 8b 00 83 48 38 08");

// C1M1A: Meldung "Bug cage opened". Rückgabe: Ergebnis von bt_log.
// FUNCTION: STTA 0x4e8670
int __cdecl c1m1a_log_bug_cage_opened_4e8670() {
    return bt_log(str(0x57b38c));
}
RE_HOOK(0x4e8670, c1m1a_log_bug_cage_opened_4e8670, "68 8c b3 57 00");

// Zählrückruf für 0x541970: *n += 1, Rückgabe 1.
// FUNCTION: STTA 0x449a20
int __cdecl count_cb_449a20(int, int, int* n) {
    ++*n;
    return 1;
}
RE_HOOK(0x449a20, count_cb_449a20, "8b 44 24 0c 8b 08 41 89 08");

// Ereignisrückruf "bugholeexplode": Bit 0x400 in (*ctx)+0x18 setzen. Rückgabe *ctx.
// FUNCTION: STTA 0x439540
int __cdecl event_flag18_set400_439540(int, int* ctx) {
    const int o = ctx[0];
    at<uint32_t>(o, 0x18) |= 0x400;
    return o;
}
RE_HOOK(0x439540, event_flag18_set400_439540, "8b 44 24 08 8b 00 8b 48 18");

// FUNCTION: STTA 0x4577e0
int __cdecl flag8_set4_4577e0(int, int, int, int d) {
    at<uint32_t>(d, 8) |= 4;
    return 0;
}
RE_HOOK(0x4577e0, flag8_set4_4577e0, "8b 44 24 10 8b 48 08");

// FUNCTION: STTA 0x458770
int __cdecl flag4_set4_458770(int, int, int, int d) {
    at<uint32_t>(d, 4) |= 4;
    return 0;
}
RE_HOOK(0x458770, flag4_set4_458770, "8b 44 24 10 8b 48 04");

// C1M1A: global_5b7ec8_get, dann Meldung "Move pressed". Rückgabe: Ergebnis von bt_log.
// FUNCTION: STTA 0x4e8380
int __cdecl c1m1a_log_move_pressed_4e8380() {
    global_5b7ec8_get();
    return bt_log(str(0x57b300));
}
RE_HOOK(0x4e8380, c1m1a_log_move_pressed_4e8380, "e8 5b 57 00 00");

// qsort-Vergleich (text_54.cpp): Feld +4 aufsteigend.
// FUNCTION: STTA 0x547610
int __cdecl cmp_field4_547610(int a, int b) {
    return at(a, 4) - at(b, 4);
}
RE_HOOK(0x547610, cmp_field4_547610, "8b 44 24 04 8b 4c 24 08");

// Kantenrückruf: c+8 = *d. Rückgabe 1.
// FUNCTION: STTA 0x488390
int __cdecl link_field8_set_488390(int, int, int c, int* d) {
    at(c, 8) = *d;
    return 1;
}
RE_HOOK(0x488390, link_field8_set_488390, "8b 44 24 10 8b 54 24 0c");

// Kantenrückruf (text_48.cpp, foreach_unvisited_48d810): Bit 0x40 in c+0x14 löschen. Rückgabe 1.
// FUNCTION: STTA 0x488400
int __cdecl link_flag14_clear40_488400(int, int, int c) {
    at<uint32_t>(c, 0x14) &= ~0x40u;
    return 1;
}
RE_HOOK(0x488400, link_flag14_clear40_488400, "8b 44 24 0c 8b 48 14");

// Sortiereintrag der Ansicht (text_53.cpp): 1, wenn (p+0x74)->+8 gesetzt ist, sonst -1.
// FUNCTION: STTA 0x534d00
int __cdecl view_field8_sign_534d00(int p) {
    return at(at(p, 0x74), 8) != 0 ? 1 : -1;
}
RE_HOOK(0x534d00, view_field8_sign_534d00, "8b 44 24 04 8b 48 74");

// Rückruf der Nachricht 0x12b (text_4a.cpp): p+0x150 = 0, Rückgabe 1.
// FUNCTION: STTA 0x4a7030
int __cdecl field150_clear_4a7030(int p) {
    at(p, 0x150) = 0;
    return 1;
}
RE_HOOK(0x4a7030, field150_clear_4a7030, "8b 44 24 04 c7 80 50 01 00 00 00 00 00 00");

// C2M2 "inFEN" (text_4c.cpp): d+0x1bc = b, Rückgabe 1.
// FUNCTION: STTA 0x4c4f50
int __cdecl field1bc_set_4c4f50(int, int b, int, int d) {
    at(d, 0x1bc) = b;
    return 1;
}
RE_HOOK(0x4c4f50, field1bc_set_4c4f50, "8b 44 24 10 8b 4c 24 08");

// Ereignisrückruf: bei Phase ctx[1] == 0 (*ctx)+0x14 = 1. Rückgabe EAX: *ctx bzw. ctx.
// FUNCTION: STTA 0x45bb30
int __cdecl event_end_set14_45bb30(int, int* ctx) {
    if (ctx[1] != 0) return reinterpret_cast<int>(ctx);
    const int o = ctx[0];
    at(o, 0x14) = 1;
    return o;
}
RE_HOOK(0x45bb30, event_end_set14_45bb30, "8b 44 24 08 8b 48 04");

// qsort-Vergleich (text_49.cpp): Feld +0x58 der Einheiten absteigend.
// FUNCTION: STTA 0x492370
int __cdecl cmp_unit58_desc_492370(int* a, int* b) {
    return at(*b, 0x58) - at(*a, 0x58);
}
RE_HOOK(0x492370, cmp_unit58_desc_492370, "8b 44 24 04 8b 54 24 08");

// Knotenrückruf (text_43.cpp): b != d[1] -> d[3] = b. Rückgabe 1.
// FUNCTION: STTA 0x43f9d0
int __cdecl node_other_store_43f9d0(int, int b, int, int d) {
    if (b != at(d, 4)) at(d, 0xc) = b;
    return 1;
}
RE_HOOK(0x43f9d0, node_other_store_43f9d0, "8b 4c 24 10 8b 44 24 08");

// qsort-Vergleich (text_48_w151.cpp): Feld +0x10 der Einheiten aufsteigend.
// FUNCTION: STTA 0x48e870
int __cdecl cmp_unit10_48e870(int* a, int* b) {
    return at(*a, 0x10) - at(*b, 0x10);
}
RE_HOOK(0x48e870, cmp_unit10_48e870, "8b 44 24 04 8b 54 24 08");

// C1M1A (obj_5b7f08_set3058): Nachricht 0x93a an die Mission.
// FUNCTION: STTA 0x4e8360
int __cdecl c1m1a_dispatch_93a_4e8360() {
    return input_dispatch(global_5b7ec8_get(), 0x93a, 0, 0);
}
RE_HOOK(0x4e8360, c1m1a_dispatch_93a_4e8360, "6a 00 6a 00 68 3a 09 00 00");

// Knotenrückruf (text_47.cpp): *d = min(*d, c+8) (vorzeichenbehaftet). Rückgabe 1.
// FUNCTION: STTA 0x47dea0
int __cdecl link_min_field8_47dea0(int, int, int c, int* d) {
    const int v = at(c, 8);
    if (v < *d) *d = v;
    return 1;
}
RE_HOOK(0x47dea0, link_min_field8_47dea0, "8b 44 24 0c 8b 4c 24 10");

// Listeneintrag-Rückruf (text_4f.cpp): +0x10 Bit 0x40 löschen, Bit 0x80000 setzen. Rückgabe 1.
// FUNCTION: STTA 0x4fbf00
int __cdecl entry_flags10_hide_4fbf00(int p) {
    at<uint32_t>(p, 0x10) = (at<uint32_t>(p, 0x10) & ~0x40u) | 0x80000;
    return 1;
}
RE_HOOK(0x4fbf00, entry_flags10_hide_4fbf00, "8b 44 24 04 8b 48 10");

// Knotenrückrufe: link_set_dir_488240(a, c, 0 bzw. 1). Rückgabe 1.
// FUNCTION: STTA 0x4d4c10
int __cdecl link_dir0_cb_4d4c10(int a, int, int c) {
    link_set_dir_488240(a, c, 0);
    return 1;
}
RE_HOOK(0x4d4c10, link_dir0_cb_4d4c10, "8b 44 24 0c 8b 4c 24 04");

// FUNCTION: STTA 0x4d4c70
int __cdecl link_dir1_cb_4d4c70(int a, int, int c) {
    link_set_dir_488240(a, c, 1);
    return 1;
}
RE_HOOK(0x4d4c70, link_dir1_cb_4d4c70, "8b 44 24 0c 8b 4c 24 04");

// Ereignisrückruf: Sound 800 an (**ctx)+0x18. Rückgabe: Ergebnis von sound_play_slot_plain_4f4870.
// FUNCTION: STTA 0x500a00
int __cdecl event_sound_800_500a00(int, int* ctx) {
    return sound_play_slot_plain_4f4870(800, at(ctx[0], 0) + 0x18);
}
RE_HOOK(0x500a00, event_sound_800_500a00, "8b 44 24 08 8b 08 8b 11");

// qsort-Vergleich (text_54.cpp): Differenz der Gleitkommafelder +0x58, Bitmuster des float als int zurück.
// FUNCTION: STTA 0x540e90
int __cdecl cmp_float58_540e90(int* a, int* b) {
    const float d = at<float>(*a, 0x58) - at<float>(*b, 0x58);
    int r;
    std::memcpy(&r, &d, 4);
    return r;
}
RE_HOOK(0x540e90, cmp_float58_540e90, "8b 44 24 04 8b 54 24 08");

// Knotenrückrufe (text_43.cpp, text_47.cpp): erster Knoten ohne Art (+0xc Bits 16..23) -> *d bzw. d+0xc, Rückgabe 0
// (Abbruch), sonst 1.
// FUNCTION: STTA 0x438c70
int __cdecl node_find_untyped_438c70(int, int b, int, int* d) {
    if ((at<uint32_t>(b, 0xc) & 0xff0000) == 0) {
        *d = b;
        return 0;
    }
    return 1;
}
RE_HOOK(0x438c70, node_find_untyped_438c70, "8b 44 24 08 f7 40 0c 00 00 ff 00");

// FUNCTION: STTA 0x474870
int __cdecl node_find_untyped_c_474870(int, int b, int, int d) {
    if ((at<uint32_t>(b, 0xc) & 0xff0000) == 0) {
        at(d, 0xc) = b;
        return 0;
    }
    return 1;
}
RE_HOOK(0x474870, node_find_untyped_c_474870, "8b 44 24 08 f7 40 0c 00 00 ff 00");

// Weiterleitungen mit Rückgabe 1.
// FUNCTION: STTA 0x4b2ce0
int __cdecl send_cmd_35fff_cb_4b2ce0(int a, int b, int c) {
    send_cmd_35fff_4cdac0(a, b, c);
    return 1;
}
RE_HOOK(0x4b2ce0, send_cmd_35fff_cb_4b2ce0, "8b 44 24 0c 8b 4c 24 08");

// FUNCTION: STTA 0x4e8850
int __cdecl link_dir_cb_4e8850(int a, int, int c, int d) {
    link_set_dir_488240(a, c, d);
    return 1;
}
RE_HOOK(0x4e8850, link_dir_cb_4e8850, "8b 44 24 10 8b 4c 24 0c");

// FUNCTION: STTA 0x52b4e0
int __cdecl send_35fff_7_cb_52b4e0(int a, int b, int c) {
    send_35fff_table560990_7_51d490(a, b, c);
    return 1;
}
RE_HOOK(0x52b4e0, send_35fff_7_cb_52b4e0, "8b 44 24 0c 8b 4c 24 08");

// FUNCTION: STTA 0x4b6670
int __cdecl link_dir0_if_cb_4b6670(int a, int, int c) {
    if (c != 0) link_set_dir_488240(a, c, 0);
    return 1;
}
RE_HOOK(0x4b6670, link_dir0_if_cb_4b6670, "8b 44 24 0c 85 c0");

// FUNCTION: STTA 0x4b6690
int __cdecl link_dir1_if_cb_4b6690(int a, int, int c) {
    if (c != 0) link_set_dir_488240(a, c, 1);
    return 1;
}
RE_HOOK(0x4b6690, link_dir1_if_cb_4b6690, "8b 44 24 0c 85 c0");

// FUNCTION: STTA 0x488460
int __cdecl link_dir_ptr_cb_488460(int a, int, int c, int* d) {
    link_set_dir_488240(a, c, *d);
    return 1;
}
RE_HOOK(0x488460, link_dir_ptr_cb_488460, "8b 44 24 10 8b 54 24 0c");

// FUNCTION: STTA 0x4d3340
int __cdecl link_dir_ptr_cb_4d3340(int a, int, int c, int* d) {
    link_set_dir_488240(a, c, *d);
    return 1;
}
RE_HOOK(0x4d3340, link_dir_ptr_cb_4d3340, "8b 44 24 10 8b 54 24 0c");

// Zählrückruf für 0x541970: c[0] hochzählen, beim Erreichen von c[1] c[2] = b und 0 (Abbruch), sonst 1.
// FUNCTION: STTA 0x43b970
int __cdecl count_until_43b970(int, int b, int* c) {
    if (++c[0] == c[1]) {
        c[2] = b;
        return 0;
    }
    return 1;
}
RE_HOOK(0x43b970, count_until_43b970, "8b 44 24 0c 8b 08 8b 50 04");

// Wände (text_4f.cpp): link_dir0_cb_4d4c10 auf die anderen Knoten von b. Rückgabe 1.
// FUNCTION: STTA 0x4f0540
int __cdecl wall_links_dir0_4f0540(int, int b) {
    list_foreach_others_48d950(g_node_5d20fc, b, 0x4d4c10, 0);
    return 1;
}
RE_HOOK(0x4f0540, wall_links_dir0_4f0540, "8b 44 24 08 8b 0d fc 20 5d 00");

// Ereignisrückrufe "explode" (text_44.cpp): Meldung 0x361 bzw. 0x360 an ((*ctx)+0x2c)->+0xcc.
// FUNCTION: STTA 0x448e30
int __cdecl event_msg_361_448e30(int, int* ctx) {
    return message_queue_add_norc_5381f0(at(at(ctx[0], 0x2c), 0xcc), 0x361, 0, 0);
}
RE_HOOK(0x448e30, event_msg_361_448e30, "8b 44 24 08 6a 00 6a 00");

// FUNCTION: STTA 0x44dcd0
int __cdecl event_msg_360_44dcd0(int, int* ctx) {
    return message_queue_add_norc_5381f0(at(at(ctx[0], 0x2c), 0xcc), 0x360, 0, 0);
}
RE_HOOK(0x44dcd0, event_msg_360_44dcd0, "8b 44 24 08 6a 00 6a 00");

// link_dir_ptr_cb_4d3340 auf die anderen Knoten von b (Kontext d). Rückgabe 1.
// FUNCTION: STTA 0x4d3310
int __cdecl links_dir_ptr_4d3310(int a, int b, int, int d) {
    list_foreach_others_48d950(a, b, 0x4d3340, d);
    return 1;
}
RE_HOOK(0x4d3310, links_dir_ptr_4d3310, "8b 44 24 10 8b 4c 24 08");

// C3M3: Kamera auf Kraftwerk, Terraner, Trooper, Anzüge bzw. Bugs (bt_log, dann camera_control_setup_4f18b0).
// Rückgabe: Ergebnis von camera_control_setup_4f18b0.
// FUNCTION: STTA 0x4dadd0
int __cdecl c3m3_focus_power_station_4dadd0() {
    bt_log(str(0x577b40));
    return camera_control_setup_4f18b0(0x57662c, 0x576690, 0, 0, 0);
}
RE_HOOK(0x4dadd0, c3m3_focus_power_station_4dadd0, "68 40 7b 57 00");

// FUNCTION: STTA 0x4dae00
int __cdecl c3m3_focus_terrans_4dae00() {
    bt_log(str(0x577b60));
    return camera_control_setup_4f18b0(0x576638, 0x5766a0, 0, 0, 0);
}
RE_HOOK(0x4dae00, c3m3_focus_terrans_4dae00, "68 60 7b 57 00");

// FUNCTION: STTA 0x4dae30
int __cdecl c3m3_focus_troopers_4dae30() {
    bt_log(str(0x577b8c));
    return camera_control_setup_4f18b0(0x576638, 0x5766a0, 0, 0, 0);
}
RE_HOOK(0x4dae30, c3m3_focus_troopers_4dae30, "68 8c 7b 57 00");

// FUNCTION: STTA 0x4dae60
int __cdecl c3m3_focus_suits_4dae60() {
    bt_log(str(0x577ba8));
    return camera_control_setup_4f18b0(0x576638, 0x5766a0, 0, 0, 0);
}
RE_HOOK(0x4dae60, c3m3_focus_suits_4dae60, "68 a8 7b 57 00");

// FUNCTION: STTA 0x4dae90
int __cdecl c3m3_focus_bugs_4dae90() {
    bt_log(str(0x577bc0));
    return camera_control_setup_4f18b0(0x57665c, 0x5766d0, 0x576668, 0x5766e0, 0);
}
RE_HOOK(0x4dae90, c3m3_focus_bugs_4dae90, "68 c0 7b 57 00");

// Ereignisrückruf "tankergibs" (text_44.cpp): bei Phase 0 +0x60 = 12 und Bit 2 in +0x188 löschen. Rückgabe *ctx.
// FUNCTION: STTA 0x44dca0
int __cdecl event_tankergibs_end_44dca0(int, int* ctx) {
    const int o = ctx[0];
    if (ctx[1] == 0) {
        const uint32_t f = at<uint32_t>(o, 0x188);
        at(o, 0x60) = 0xc;
        at<uint32_t>(o, 0x188) = f & ~2u;
    }
    return o;
}
RE_HOOK(0x44dca0, event_tankergibs_end_44dca0, "8b 4c 24 08 8b 51 04");

// Rasterrückruf (text_4c.cpp): Nachricht 0x32c an b+0xcc. Rückgabe 1.
// FUNCTION: STTA 0x4cfe90
int __cdecl grid_dispatch_32c_4cfe90(int, int b) {
    if (b != 0) input_dispatch(at(b, 0xcc), 0x32c, 0, 0);
    return 1;
}
RE_HOOK(0x4cfe90, grid_dispatch_32c_4cfe90, "8b 44 24 08 85 c0");

// Ereignisrückruf "activate" (text_47.cpp): bei Phase 0 Bits 0x200 und 0x40 in ((*ctx)+0xbc)+0xc. Rückgabe EAX:
// (*ctx)+0xbc bzw. ctx.
// FUNCTION: STTA 0x475730
int __cdecl event_activate_475730(int, int* ctx) {
    if (ctx[1] != 0) return reinterpret_cast<int>(ctx);
    const int o = ctx[0];
    at<uint32_t>(at(o, 0xbc), 0xc) |= 0x200;
    const int t = at(o, 0xbc);
    at<uint32_t>(t, 0xc) |= 0x40;
    return t;
}
RE_HOOK(0x475730, event_activate_475730, "8b 44 24 08 8b 50 04");

// Knotenrückruf (text_4f.cpp): Knoten ohne Bit 0x4000000 in +0xc sammeln (d[0] Anzahl, höchstens 39). Rückgabe 1.
// FUNCTION: STTA 0x4f1300
int __cdecl node_collect_4f1300(int, int b, int, uint32_t* d) {
    if ((at<uint32_t>(b, 0xc) & 0x4000000) == 0 && d[0] < 0x27) {
        d[d[0] + 1] = static_cast<uint32_t>(b);
        d[0] += 1;
    }
    return 1;
}
RE_HOOK(0x4f1300, node_collect_4f1300, "8b 54 24 08 f7 42 0c 00 00 00 04");

// Knotenrückruf (text_43.cpp): erster Knoten der Art 9 ohne Bit 0x1000000 -> *d, Rückgabe 0, sonst 1.
// FUNCTION: STTA 0x43ce00
int __cdecl node_find_type9_43ce00(int, int b, int, int* d) {
    const uint32_t f = at<uint32_t>(b, 0xc);
    if ((f & 0x1000000) == 0 && (f & 0xff0000) == 0x90000) {
        *d = b;
        return 0;
    }
    return 1;
}
RE_HOOK(0x43ce00, node_find_type9_43ce00, "8b 4c 24 08 8b 41 0c");

// Knotenrückruf (text_4f.cpp): b == d[0] -> d[2] = 1, d[1] + 1, Rückgabe 0; sonst 1.
// FUNCTION: STTA 0x4f36b0
int __cdecl node_match_count_4f36b0(int, int b, int, int* d) {
    if (d != nullptr && b == d[0]) {
        d[2] = 1;
        d[1] += 1;
        return 0;
    }
    return 1;
}
RE_HOOK(0x4f36b0, node_match_count_4f36b0, "8b 44 24 10 85 c0");

// Sortiereintrag der Ansicht (text_53.cpp): Rückrufe +0x3c und +0x38 der Tabelle (p+0x74)->+8 mit p, ohne Tabelle -1.
// FUNCTION: STTA 0x534cd0
int __cdecl view_call_3c_38_534cd0(int p) {
    const int t = at(at(p, 0x74), 8);
    if (t == 0) return -1;
    reinterpret_cast<int(__cdecl*)(int)>(at(t, 0x3c))(p);
    reinterpret_cast<int(__cdecl*)(int)>(at(t, 0x38))(p);
    return 1;
}
RE_HOOK(0x534cd0, view_call_3c_38_534cd0, "56 57 8b 7c 24 0c");

// Listenrückruf (text_48.cpp): Eintrag mit Namen (+0x44) gleich g_5b2928 -> g_5b2474, Rückgabe 0; sonst 1.
// FUNCTION: STTA 0x488140
int __cdecl list_find_name_488140(int, int b) {
    if (strcmpi_crt(reinterpret_cast<const char*>(g_5b2928), reinterpret_cast<const char*>(b + 0x44)) == 0) {
        g_5b2474 = b;
        return 0;
    }
    return 1;
}
RE_HOOK(0x488140, list_find_name_488140, "8b 0d 28 29 5b 00");

// Einheitenrückruf: Art 0x22 bekommt Nachricht 0x350 (0x351). Rückgabe 1.
// FUNCTION: STTA 0x4b2d00
int __cdecl unit_type22_dispatch_350_4b2d00(int p) {
    if (at(p, 0x1c) == 0x22) input_dispatch(at(p, 0xcc), 0x350, 0x351, 0);
    return 1;
}
RE_HOOK(0x4b2d00, unit_type22_dispatch_350_4b2d00, "8b 44 24 04 83 78 1c 22");

// Tabelleneintrag 0xf6 (text_40.cpp): Nachricht (c, d, e) als 12-Byte-Block an message_on_2_release_notify_538140.
// FUNCTION: STTA 0x40e190
int __cdecl table_f6_message_40e190(int a, int b, int c, int d, int e) {
    return message_on_2_release_notify_538140(a, b, c, d, e);
}
RE_HOOK(0x40e190, table_f6_message_40e190, "8b 4c 24 0c 8b 54 24 10");

// Knotenrückruf (text_49.cpp): mit Daten in b+0xc4 Rückruf c[0](a+0xc4, b+0xc4, c[1]) und dessen Ergebnis, sonst 1.
// FUNCTION: STTA 0x49c440
int __cdecl node_pair_call_49c440(int a, int b, int* c) {
    if (at(b, 0xc4) == 0) return 1;
    return reinterpret_cast<int(__cdecl*)(int, int, int)>(c[0])(at(a, 0xc4), at(b, 0xc4), c[1]);
}
RE_HOOK(0x49c440, node_pair_call_49c440, "8b 44 24 08 8b 88 c4 00 00 00");

// C3M5, Rückruf der Nachricht 0x352 (text_4e.cpp): außer den Arten 0x17, 0x13, 0x12, 0x15 und 0x19 die Einheit c
// über 0x4e20a0 einrichten. Rückgabe: dessen Ergebnis bzw. die Art.
// FUNCTION: STTA 0x4e2070
int __cdecl c3m5_stampede_unit_4e2070(int, int b, int c) {
    const int t = at(c, 0x1c);
    if (t == 0x17 || t == 0x13 || t == 0x12 || t == 0x15 || t == 0x19) return t;
    return c3m5_stampeding_bug_setup_4e20a0(c, b);
}
RE_HOOK(0x4e2070, c3m5_stampede_unit_4e2070, "8b 4c 24 0c 8b 41 1c");

// Listeneintrag-Rückruf (text_40.cpp): p+0x40/+0x44 = q+0x20, Position p+0x14..+0x1c = q+0x14..+0x1c. Rückgabe 1.
// FUNCTION: STTA 0x408020
int __cdecl entry_copy_pos_size_408020(int p, int q) {
    at(p, 0x40) = at(q, 0x20);
    at(p, 0x44) = at(q, 0x20);
    at(p, 0x14) = at(q, 0x14);
    at(p, 0x18) = at(q, 0x18);
    at(p, 0x1c) = at(q, 0x1c);
    return 1;
}
RE_HOOK(0x408020, entry_copy_pos_size_408020, "8b 44 24 08 8b 4c 24 04");

// Größe je Art für find_and_update_439480 (text_43.cpp); Sprungtabelle 0x43d060/0x43d070 aus der Exe gelesen.
// FUNCTION: STTA 0x43d030
int __cdecl kind_size_43d030(int kind) {
    switch (kind) {
        case 0x14:
        case 0x1a:
        case 0x1c:
            return 4;
        case 0x1b:
            return 8;
        case 0x2b:
        case 0x2c:
            return 0xc;
        default:
            return 0;
    }
}
RE_HOOK(0x43d030, kind_size_43d030, "8b 44 24 04 83 c0 ec");

// Listeneintrag-Rückruf: p+0x20 += 0x55c360, Position p+0x14..+0x1c = q+0x20..+0x28. Rückgabe 1.
// FUNCTION: STTA 0x453390
int __cdecl entry_rise_copy_pos_453390(int p, int q) {
    at<float>(p, 0x20) = at<float>(p, 0x20) + g_float_55c360;
    at(p, 0x14) = at(q, 0x20);
    at(p, 0x18) = at(q, 0x24);
    at(p, 0x1c) = at(q, 0x28);
    return 1;
}
RE_HOOK(0x453390, entry_rise_copy_pos_453390, "8b 44 24 04 8b 4c 24 08");

// Knotenrückruf (text_4c.cpp): erster Knoten "RZone" -> *d, Rückgabe 0; sonst 1.
// FUNCTION: STTA 0x4b8230
int __cdecl node_find_rzone_4b8230(int, int b, int, int* d) {
    if (d != nullptr && strcmpi_crt(reinterpret_cast<const char*>(b + 0x44), str(0x56ddcc)) == 0) {
        *d = b;
        return 0;
    }
    return 1;
}
RE_HOOK(0x4b8230, node_find_rzone_4b8230, "56 57 8b 7c 24 18");

// Kugelsuche (text_54.cpp): Objekt nach 0x5c6bc4, Farben der Treffer über 0x545080 summieren. Rückgabe: weniger als
// 30 Summanden (0x5c6bac).
// FUNCTION: STTA 0x545110
int __cdecl sphere_color_sum_545110(int obj) {
    const uint32_t r = g_dat_5c6bf4;
    g_dat_5c6bc4 = obj;
    obj_sphere_walk2_549650(obj, 0x5c6ba0, r, 0x545080, 0);
    return g_dat_5c6bac < 0x1e ? 1 : 0;
}
RE_HOOK(0x545110, sphere_color_sum_545110, "8b 0d f4 6b 5c 00");

// Ereignisrückruf: passt ctx[1] zum Tabellenwert der Einheitenart (0x5bb4c0), Nachricht 0x1c17. Rückgabe EAX: deren
// Ergebnis bzw. die Einheit **ctx.
// FUNCTION: STTA 0x494cf0
int __cdecl event_unit_dispatch_1c17_494cf0(int, int* ctx) {
    const int o = at(ctx[0], 0);
    if (ctx[1] != (&g_dat_5bb4c0)[at(o, 0x1c)]) return o;
    return input_dispatch(at(o, 0xcc), 0x1c17, 0, 0);
}
RE_HOOK(0x494cf0, event_unit_dispatch_1c17_494cf0, "8b 4c 24 08 56 8b 01");

// Senden (Tabelle 0x560990, 7), dann 0x53b030 mit c+8 -> +0x14 und 2.0 bzw. 1.0. Rückgabe 1.
// FUNCTION: STTA 0x52d630
int __cdecl send_35fff_7_list58_2_52d630(int a, int b, int c) {
    const int t = at(c, 8);
    send_35fff_table560990_7_51d490(a, b, c);
    list58_call_53a780_53b030(a, at(t, 0x14), 0, 0, 0x40000000);
    return 1;
}
RE_HOOK(0x52d630, send_35fff_7_list58_2_52d630, "8b 44 24 0c 56 57");

// FUNCTION: STTA 0x531700
int __cdecl send_35fff_7_list58_1_531700(int a, int b, int c) {
    const int t = at(c, 8);
    send_35fff_table560990_7_51d490(a, b, c);
    list58_call_53a780_53b030(a, at(t, 0x14), 0, 0, 0x3f800000);
    return 1;
}
RE_HOOK(0x531700, send_35fff_7_list58_1_531700, "8b 44 24 0c 56 57");

// C3M5 (text_4d_w151.cpp): ist a das Objekt b+0x16c, Bit 4 in +0x20 von "c3m5HandFallen" löschen und Bit 0x40 in
// (b+0x16c)+0xc setzen. Rückgabe EAX: b+0x16c bzw. a.
// FUNCTION: STTA 0x4db6f0
int __cdecl c3m5_hand_fallen_4db6f0(int a, int b) {
    if (a != at(b, 0x16c)) return a;
    const int r = tree_find_by_key_field_ec_54a410(global_5b7f14_get(), str(0x577998));
    if (r != 0) at<uint32_t>(r, 0x20) &= ~4u;
    const int t = at(b, 0x16c);
    at<uint32_t>(t, 0xc) |= 0x40;
    return t;
}
RE_HOOK(0x4db6f0, c3m5_hand_fallen_4db6f0, "8b 44 24 04 56 8b 74 24 0c");

// Kantenrückruf (text_48.cpp): Kante zwischen d[0] und d[1] (beide Richtungen) bekommt Bit 0x100 in +0x14. Rückgabe 1.
// FUNCTION: STTA 0x488420
int __cdecl link_mark_pair_488420(int, int, int c, int* d) {
    const int x = at(c, 0xc);
    const int y = at(c, 0x10);
    if ((x == d[0] && y == d[1]) || (x == d[1] && y == d[0])) at<uint32_t>(c, 0x14) |= 0x100;
    return 1;
}
RE_HOOK(0x488420, link_mark_pair_488420, "8b 44 24 0c 8b 54 24 10");

// Knotenrückruf (text_4b.cpp): alles außer "RWall" bekommt link_set_bits22_488330(a, c, *d). Rückgabe 1.
// FUNCTION: STTA 0x4c79c0
int __cdecl link_bits22_except_rwall_4c79c0(int a, int b, int c, int* d) {
    const int v = *d;
    if (strcmpi_crt(reinterpret_cast<const char*>(b + 0x44), str(0x56ed5c)) != 0) link_set_bits22_488330(a, c, v);
    return 1;
}
RE_HOOK(0x4c79c0, link_bits22_except_rwall_4c79c0, "8b 4c 24 08 8b 44 24 10");

// Eingabegerät (text_40.cpp, Sprache 1): Bytes 0x2c und 0x15 der Tabelle +0x280 tauschen. Das Original legt das erste
// Byte im Stapelplatz von dev ab und reicht das ganze Wort weiter (obere Bytes = dev). Rückgabe EAX: Index - 1 bzw.
// Ergebnis des letzten Aufrufs.
// FUNCTION: STTA 0x401a90
int __cdecl input_swap_keys_2c_15_401a90(int dev) {
    const int r = locale_current_index() - 1;
    if (r != 0) return r;
    const uint32_t b2c = table280_byte_533550(dev, 0x2c);
    const uint32_t b15 = table280_byte_533550(dev, 0x15);
    byte_table280_set(dev, 0x2c, b15);
    return byte_table280_set(dev, 0x15, (static_cast<uint32_t>(dev) & 0xffffff00u) | (b2c & 0xff));
}
RE_HOOK(0x401a90, input_swap_keys_2c_15_401a90, "e8 1b fd ff ff");

// Knotenrückruf: Knoten mit Byte +0xe == *d über 0x485d00 mit den Werten 0x56a318..0x56a320 laden. Rückgabe 1.
// FUNCTION: STTA 0x4869c0
int __cdecl ai_node_load_if_kind_4869c0(int, int b, int, uint32_t* d) {
    if (b != 0 && at<uint8_t>(b, 0xe) == *d)
        ai_edit_node_load_registry_485d00(b, g_dat_56a318, g_dat_56a31c, g_dat_56a320);
    return 1;
}
RE_HOOK(0x4869c0, ai_node_load_if_kind_4869c0, "8b 44 24 08 85 c0");

// Text "ConfigTest" (global_5b1910_get) mit display+0x10 * 0.5 an p zeichnen. Rückgabe 1.
// FUNCTION: STTA 0x52de00
int __cdecl draw_config_test_52de00(int p) {
    global_5b1910_get();
    const int disp = display_get();
    const float f = at<float>(disp, 0x10) * x7_const_55c308;
    const int g = global_5b1910_get();
    string_draw_minus_scaled_width_5386e0(p, g, str(0x58cfbc), f, 0, 0x3f800000, -1);
    return 1;
}
RE_HOOK(0x52de00, draw_config_test_52de00, "e8 9b 4f ed ff");

// Sortiereintrag (text_53.cpp): Matrizen +0x1c und +0x5c aus (+0xac)+0x18 von (p+0x54)->+8. Rückgabe 1.
// FUNCTION: STTA 0x534d40
int __cdecl node_matrices_from_pq_534d40(int p) {
    const int t = at(at(p, 0x54), 8);
    if (at(t, 0xac) != 0) {
        pos_quat_to_matrix4_53f580(at(t, 0xac) + 0x18, t + 0x1c);
        inverse_pos_quat_to_matrix4_53f500(at(t, 0xac) + 0x18, t + 0x5c);
    }
    return 1;
}
RE_HOOK(0x534d40, node_matrices_from_pq_534d40, "8b 44 24 04 56 8b 48 54");

// qsort-Vergleich (text_49.cpp): Gleitkommafeld +0x88, -1/0/1; NaN (FCOM, C3 gesetzt) ergibt 0. Konstante 0x55c324 = 0.
// FUNCTION: STTA 0x492320
int __cdecl cmp_unit88_492320(int* a, int* b) {
    const float d = at<float>(*a, 0x88) - at<float>(*b, 0x88);
    if (d < g_volume_min) return -1;
    if (d > g_volume_min) return 1;
    return 0;
}
RE_HOOK(0x492320, cmp_unit88_492320, "8b 44 24 04 8b 54 24 08");

// Ereignisrückruf: bei Phase 0 Bit 31 der anderen Knoten (0x574734), Bit 4 in ((s+0xc)+8)+0x20 löschen, Meldung 2 an
// s+8. Rückgabe EAX: deren Ergebnis bzw. ctx.
// FUNCTION: STTA 0x508200
int __cdecl event_release_508200(int, int* ctx) {
    const int s = ctx[0];
    if (ctx[1] != 0) return reinterpret_cast<int>(ctx);
    node_foreach_others_set_flag31_4f15d0(g_node_5d20fc, 0x574734);
    const int t = at(at(s, 0xc), 8);
    at<uint32_t>(t, 0x20) &= ~4u;
    return message_queue_add_norc_5381f0(at(s, 8), 2, 0, 0);
}
RE_HOOK(0x508200, event_release_508200, "8b 44 24 08 56 8b 48 04");

// Senden (Tabelle 0x560990, 3), dann Balken zeichnen, wenn (c+8)+0x10 ungleich 0 und kein NaN ist. Rückgabe 1.
// FUNCTION: STTA 0x52cdb0
int __cdecl send_35fff_3_bars_52cdb0(int a, int b, int c) {
    const int t = at(c, 8);
    global_5b7ff8_get();
    send_35fff_table560990_3_52ce00(a, b, c);
    const float v = at<float>(t, 0x10);
    if (v < g_volume_min || v > g_volume_min) draw_bars_52cec0(t);
    return 1;
}
RE_HOOK(0x52cdb0, send_35fff_3_bars_52cdb0, "56 57 8b 7c 24 14");

// Ereignisrückrufe der Animation: bei passender Phase Spur (+0x10/+0x14/+0x18 bzw. +0x23c) von +4 bzw. +0x230
// zurücksetzen und neu abspielen (0x5402d0, 0x5405b0 mit anim_track_sample_53f5d0). Rückgabe EAX: Ergebnis von
// 0x5405b0 bzw. der Phasenrest.
// FUNCTION: STTA 0x506a80
int __cdecl event_anim_restart_1_3_506a80(int, int* ctx) {
    const int s = ctx[0];
    const int ph = ctx[1];
    if (ph != 1 && ph != 3) return ph - 3;
    spw_field_set_float_scaled_5402d0(at(s, 4), at(s, 0x10), 0.0f);
    return spw_entries_set_fields_flags_5405b0(at(s, 4), at(s, 0x10), -1, 0x53f5d0, 0, 1, 0x3f800000);
}
RE_HOOK(0x506a80, event_anim_restart_1_3_506a80, "8b 44 24 08 56 8b 30");

// FUNCTION: STTA 0x506590
int __cdecl event_anim_restart_9_506590(int, int* ctx) {
    const int s = ctx[0];
    const int ph = ctx[1] - 1;
    if (ph != 0) return ph;
    if (at(s, 0x18) != 1) return 0;
    spw_field_set_float_scaled_5402d0(at(s, 4), at(s, 0x10), 0.0f);
    return spw_entries_set_fields_flags_5405b0(at(s, 4), at(s, 0x10), -1, 0x53f5d0, 0, 9, 0x3f800000);
}
RE_HOOK(0x506590, event_anim_restart_9_506590, "8b 44 24 08 56 8b 30");

// FUNCTION: STTA 0x4e6740
int __cdecl event_anim_restart_23c_4e6740(int, int* ctx) {
    const int s = ctx[0];
    const int ph = ctx[1] - 1;
    if (ph != 0) return ph;
    spw_field_set_float_scaled_5402d0(at(s, 0x230), at(s, 0x23c), 0.0f);
    return spw_entries_set_fields_flags_5405b0(at(s, 0x230), at(s, 0x23c), -1, 0x53f5d0, 0, 1, 0x3f800000);
}
RE_HOOK(0x4e6740, event_anim_restart_23c_4e6740, "8b 44 24 08 56 8b 30");

// FUNCTION: STTA 0x50a540
int __cdecl event_anim_restart_14_18_50a540(int, int* ctx) {
    const int s = ctx[0];
    const int ph = ctx[1];
    if (ph == 1) {
        spw_field_set_float_scaled_5402d0(at(s, 4), at(s, 0x14), 0.0f);
        spw_entries_set_fields_flags_5405b0(at(s, 4), at(s, 0x14), -1, 0x53f5d0, 0, 1, 0x3f800000);
    } else if (ph != 2) {
        return ph - 2;
    }
    spw_field_set_float_scaled_5402d0(at(s, 4), at(s, 0x18), 0.0f);
    return spw_entries_set_fields_flags_5405b0(at(s, 4), at(s, 0x18), -1, 0x53f5d0, 0, 1, 0x3f800000);
}
RE_HOOK(0x50a540, event_anim_restart_14_18_50a540, "8b 44 24 08 56 8b 30");

// C3M4, Rückruf der Nachricht 0x352 (text_4d.cpp): Art 0x12 (Consort) zählt die Mission +0x1b8 hoch und prüft die
// Computer-Einheiten. Rückgabe EAX auf jedem Weg wie im Original.
// FUNCTION: STTA 0x4e0550
int __cdecl c3m4_consort_created_4e0550(int, int, int c) {
    const int r = global_5b7ec8_get();
    if (r == 0) return 0;
    const int t = at(r, 0x2c);
    const int m = at(t, 8);
    if (m == 0) return t;
    if (c == 0) return 0;
    if (at(c, 0x1c) != 0x12) return c;
    bt_log(str(0x579220));
    at(m, 0x1b8) += 1;
    return c3m4_check_computer_units_4dfe70(m);
}
RE_HOOK(0x4e0550, c3m4_consort_created_4e0550, "56 e8 8a d5 00 00");

// Tabelleneintrag 0xb4 (text_49.cpp): Nachricht 1 schreibt d nach *((p+0x2c)+8), 0x24f wird verschluckt (0), sonst
// weiter an message_on_2_release_notify_538140.
// FUNCTION: STTA 0x46ced0
int __cdecl table_b4_message_46ced0(int p, int b, int c, int d, int e) {
    if (c == 1) {
        at(at(at(p, 0x2c), 8), 0) = d;
    } else if (c == 0x24f) {
        return 0;
    }
    return message_on_2_release_notify_538140(p, b, c, d, e);
}
RE_HOOK(0x46ced0, table_b4_message_46ced0, "8b 4c 24 0c 8b 54 24 10");

// Senden 0x35fff, dann 0x53b030 mit (*(c+8))+0x14 (160.0, 56.0, 1.0), wenn gesetzt. Rückgabe 1.
// FUNCTION: STTA 0x4cda70
int __cdecl send_cmd_35fff_list58_4cda70(int a, int b, int c) {
    const int s = at(at(c, 8), 0);
    send_cmd_35fff_4cdac0(a, b, c);
    const int t = at(s, 0x14);
    if (t != 0) list58_call_53a780_53b030(a, t, 0x43200000, 0x42600000, 0x3f800000);
    return 1;
}
RE_HOOK(0x4cda70, send_cmd_35fff_list58_4cda70, "8b 44 24 0c 8b 54 24 08");

// Knotenrückruf (text_4f.cpp): Knoten, deren Name nicht d ist, bekommen link_set_bits22_488330(a, c, 0) und
// link_set_dir_488240(a, c, 1). Rückgabe 1.
// FUNCTION: STTA 0x4f06f0
int __cdecl link_open_except_name_4f06f0(int a, int b, int c, const char* d) {
    if (strcmpi_crt(reinterpret_cast<const char*>(b + 0x44), d) != 0) {
        link_set_bits22_488330(a, c, 0);
        link_set_dir_488240(a, c, 1);
    }
    return 1;
}
RE_HOOK(0x4f06f0, link_open_except_name_4f06f0, "8b 4c 24 08 8b 44 24 10");

// WindMillShaft (text_4f.cpp): Instanz 0x83 an Position p+0xc..+0x14 (Höhe + 13.5). Rückgabe: die Instanz.
// FUNCTION: STTA 0x4f0cf0
int __cdecl windmill_shaft_spawn_4f0cf0(int p) {
    int v[3] = {at(p, 0xc), at(p, 0x10), 0};
    at<float>(v, 8) = at<float>(p, 0x14) + g_float_55c920;
    return table_instance_new_5379f0(0x83, global_5b7e88_get(), 0, v, 0);
}
RE_HOOK(0x4f0cf0, windmill_shaft_spawn_4f0cf0, "83 ec 0c 8b 44 24 10");

// Rückruf der Nachricht 0x352 (text_4e.cpp): mit Bit 0x40000 in der Mission Nachricht 0x266 (Position der Einheit
// +0x6c) an c+0xcc. Rückgabe EAX wie im Original.
// FUNCTION: STTA 0x4e21d0
int __cdecl mission_target_dispatch_266_4e21d0(int, int, int c) {
    const int r = global_5b7ec8_get();
    if (r == 0) return 0;
    const int m = at(at(r, 0x2c), 8);
    if (m == 0) return 0;
    if ((at<uint32_t>(m, 0) & 0x40000) == 0) return m;
    const int u = send_11a_49ad60(at(m, 0x6c));
    if (u == 0) return 0;
    return input_dispatch(at(c, 0xcc), 0x266, u + 0x20, 0);
}
RE_HOOK(0x4e21d0, mission_target_dispatch_266_4e21d0, "e8 0b b9 00 00");

// Listeneintrag-Rückruf (text_40.cpp): 16 Farbbytes p+0x48.. = q+8..+0xb (viermal), Position p+0x14.. = q+0xc...
// Rückgabe 1.
// FUNCTION: STTA 0x408050
int __cdecl entry_copy_color_pos_408050(int p, int q) {
    for (int i = 0; i < 4; ++i) {
        at<uint8_t>(p, 0x48 + i * 4) = at<uint8_t>(q, 8);
        at<uint8_t>(p, 0x49 + i * 4) = at<uint8_t>(q, 9);
        at<uint8_t>(p, 0x4a + i * 4) = at<uint8_t>(q, 0xa);
        at<uint8_t>(p, 0x4b + i * 4) = at<uint8_t>(q, 0xb);
    }
    at(p, 0x14) = at(q, 0xc);
    at(p, 0x18) = at(q, 0x10);
    at(p, 0x1c) = at(q, 0x14);
    return 1;
}
RE_HOOK(0x408050, entry_copy_color_pos_408050, "8b 4c 24 08 56 57");

// Kantenrückruf: Kante zwischen den Arten d[0] und d[1] (Bits 16..23 von ((c+0xc)+0xc) und Byte ((c+0x10)+0xe), beide
// Richtungen) bekommt c+8 = d[2]. Rückgabe 1.
// FUNCTION: STTA 0x4883b0
int __cdecl link_set_by_kinds_4883b0(int, int, int c, uint32_t* d) {
    const uint32_t x = (at<uint32_t>(at(c, 0xc), 0xc) >> 16) & 0xff;
    const uint32_t y = at<uint8_t>(at(c, 0x10), 0xe);
    if ((x == d[0] && y == d[1]) || (x == d[1] && y == d[0])) at(c, 8) = static_cast<int>(d[2]);
    return 1;
}
RE_HOOK(0x4883b0, link_set_by_kinds_4883b0, "8b 4c 24 0c 56 8b 74 24 14");

// Licht: Position ((a+0x54)+8)+0x4c..+0x54 an light_nodes_refresh_4943b0. Ohne a, b oder a+0x54: -1, sonst 1.
// FUNCTION: STTA 0x494480
int __cdecl light_refresh_at_node_494480(int a, int b) {
    if (a == 0 || b == 0 || at(a, 0x54) == 0) return -1;
    const int o = at(at(a, 0x54), 8);
    const int v[3] = {at(o, 0x4c), at(o, 0x50), at(o, 0x54)};
    light_nodes_refresh_4943b0(v);
    return 1;
}
RE_HOOK(0x494480, light_refresh_at_node_494480, "8b 44 24 04 83 ec 0c");

// Ereignisrückruf "plasmaxpldng" (text_44.cpp): Phase 0: +0x60 = 12, Bit 4 in +0x164 löschen (Rückgabe neuer Wert);
// Phase 2: Sound 0x23f + rand % 2 an (+0x2c)+0x20; sonst Phase - 2.
// FUNCTION: STTA 0x448dd0
int __cdecl event_plasma_explode_448dd0(int, int* ctx) {
    const int s = ctx[0];
    const int ph = ctx[1];
    if (ph == 0) {
        const int f = at(s, 0x164);
        at(s, 0x60) = 0xc;
        at(s, 0x164) = f & ~4;
        return f & ~4;
    }
    if (ph != 2) return ph - 2;
    const int r = crt_rand_54e0bf() % 2;
    return sound_play_slot_plain_4f4870(r + 0x23f, at(s, 0x2c) + 0x20);
}
RE_HOOK(0x448dd0, event_plasma_explode_448dd0, "8b 44 24 08 56 8b 30");

// Rückrufe der Nachricht 0x352 (text_4c.cpp): Art 0x1a bekommt 0x338 und 0x317 mit Mission +0x2cc bzw. +0x2d0.
// Rückgabe EAX wie im Original.
// FUNCTION: STTA 0x4cea90
int __cdecl mission_unit_dispatch_317_2cc_4cea90(int, int, int c) {
    const int r = global_5b7ec8_get();
    if (r == 0) return 0;
    const int t = at(r, 0x2c);
    const int m = at(t, 8);
    if (m == 0 || at(c, 0x1c) != 0x1a) return t;
    input_dispatch(at(c, 0xcc), 0x338, 0, 0);
    return input_dispatch(at(c, 0xcc), 0x317, at(m, 0x2cc), 0);
}
RE_HOOK(0x4cea90, mission_unit_dispatch_317_2cc_4cea90, "56 57 e8 49 f0 01 00");

// FUNCTION: STTA 0x4ceaf0
int __cdecl mission_unit_dispatch_317_2d0_4ceaf0(int, int, int c) {
    const int r = global_5b7ec8_get();
    if (r == 0) return 0;
    const int t = at(r, 0x2c);
    const int m = at(t, 8);
    if (m == 0 || at(c, 0x1c) != 0x1a) return t;
    input_dispatch(at(c, 0xcc), 0x338, 0, 0);
    return input_dispatch(at(c, 0xcc), 0x317, at(m, 0x2d0), 0);
}
RE_HOOK(0x4ceaf0, mission_unit_dispatch_317_2d0_4ceaf0, "56 57 e8 e9 ef 01 00");

// Listeneintrag-Rückrufe (text_4d.cpp): 16 Farbbytes p+0x48.. um 0xf1 (-15) verschieben, p+0x20 += 0x55c62c,
// p+0x40/+0x44 = p+0x40 + 0x55c638 bzw. + 0x55c55c. Rückgabe 1.
// FUNCTION: STTA 0x4d4aa0
int __cdecl entry_fade_rise_4d4aa0(int p) {
    for (int i = 0; i < 16; ++i) at<uint8_t>(p, 0x48 + i) = static_cast<uint8_t>(at<uint8_t>(p, 0x48 + i) + 0xf1);
    at<float>(p, 0x20) = at<float>(p, 0x20) + g_float_55c62c;
    const float v = at<float>(p, 0x40) + g_float_55c638;
    at<float>(p, 0x40) = v;
    at<float>(p, 0x44) = v;
    return 1;
}
RE_HOOK(0x4d4aa0, entry_fade_rise_4d4aa0, "53 56 8b 74 24 0c");

// FUNCTION: STTA 0x4fc680
int __cdecl entry_fade_rise_4fc680(int p) {
    for (int i = 0; i < 16; ++i) at<uint8_t>(p, 0x48 + i) = static_cast<uint8_t>(at<uint8_t>(p, 0x48 + i) + 0xf1);
    at<float>(p, 0x20) = at<float>(p, 0x20) + g_float_55c62c;
    const float v = at<float>(p, 0x40) + const_55c55c;
    at<float>(p, 0x40) = v;
    at<float>(p, 0x44) = v;
    return 1;
}
RE_HOOK(0x4fc680, entry_fade_rise_4fc680, "53 56 8b 74 24 0c");

// C3M3: Kamera zurück, Bit 0x8000 in p+8, Einheiten-Bit 0x800000, Col. Cheng (p+0xf0) bekommt 0x27f und 0x260.
// Rückgabe EAX: Ergebnis des letzten input_dispatch bzw. 0.
// FUNCTION: STTA 0x4db4c0
int __cdecl c3m3_camera_end_cheng_4db4c0(int p) {
    camera_control_end_4f1bc0();
    at<uint32_t>(p, 8) |= 0x8000;
    units_set_flag_800000_4f17d0();
    const int u = send_11a_49ad60(at(p, 0xf0));
    if (u == 0) return 0;
    input_dispatch(at(u, 0xcc), 0x27f, 0, 0);
    return input_dispatch(at(u, 0xcc), 0x260, 0, 0);
}
RE_HOOK(0x4db4c0, c3m3_camera_end_cheng_4db4c0, "56 e8 fa 66 01 00");

// C3M3: Kamera auf Col. Cheng (p+0xf0): Block 0x5b859c (50, 8, 0, 60.0, &p+0xf0, 1), dann 0x4f19e0. Rückgabe EAX:
// dessen Ergebnis bzw. 0.
// FUNCTION: STTA 0x4dad70
int __cdecl c3m3_focus_cheng_4dad70(int p) {
    uint32_t* const cam = global_5b859c_addr();
    if (send_11a_49ad60(at(p, 0xf0)) == 0) return 0;
    bt_log(str(0x577b24));
    cam[0] = 0x32;
    cam[4] = static_cast<uint32_t>(p + 0xf0);
    cam[5] = 1;
    cam[1] = 8;
    cam[2] = 0;
    cam[3] = 0x42700000;
    return camera_control_flag1_set_4f19e0();
}
RE_HOOK(0x4dad70, c3m3_focus_cheng_4dad70, "56 57 e8 a9 70 01 00");

// Dialogfunktion: WM_INITDIALOG setzt Text 0x42c aus 0x5b2350; WM_COMMAND IDOK/IDCANCEL schließt mit 1.
// FUNCTION: STTA 0x486190
INT_PTR __stdcall dlg_text_42c_486190(HWND dlg, UINT msg, WPARAM wp, LPARAM) {
    if (msg == WM_INITDIALOG) {
        SetDlgItemTextA(dlg, 0x42c, str(0x5b2350));
    } else if (msg == WM_COMMAND) {
        const int id = LOWORD(wp);
        if (id == 1 || id == 2) {
            EndDialog(dlg, 1);
            return 1;
        }
    }
    return 0;
}
RE_HOOK(0x486190, dlg_text_42c_486190, "8b 44 24 08 2d 10 01 00 00");

// Dialogfunktion (text_48.cpp, Ressource 0x92): Texte 0x424/0x425 aus 0x5b2090/0x5b1f8c; 0x422 schließt mit 1, 0x423
// mit 0.
// FUNCTION: STTA 0x4851e0
INT_PTR __stdcall dlg_yes_no_4851e0(HWND dlg, UINT msg, WPARAM wp, LPARAM) {
    if (msg == WM_INITDIALOG) {
        SetDlgItemTextA(dlg, 0x424, str(0x5b2090));
        SetDlgItemTextA(dlg, 0x425, str(0x5b1f8c));
    } else if (msg == WM_COMMAND) {
        const int id = LOWORD(wp);
        if (id == 0x422) {
            EndDialog(dlg, 1);
            return 1;
        }
        if (id == 0x423) {
            EndDialog(dlg, 0);
            return 1;
        }
    }
    return 0;
}
RE_HOOK(0x4851e0, dlg_yes_no_4851e0, "8b 44 24 08 2d 10 01 00 00");

// Dialogfunktion (text_48.cpp): wie 0x4851e0 mit Texten aus 0x5b2350/0x5b21f4; nach WM_INITDIALOG prüft das Original
// ebenfalls LOWORD(wParam) auf 0x422/0x423.
// FUNCTION: STTA 0x486200
INT_PTR __stdcall dlg_yes_no_486200(HWND dlg, UINT msg, WPARAM wp, LPARAM) {
    if (msg == WM_INITDIALOG) {
        SetDlgItemTextA(dlg, 0x424, str(0x5b2350));
        SetDlgItemTextA(dlg, 0x425, str(0x5b21f4));
    } else if (msg != WM_COMMAND) {
        return 0;
    }
    const int id = LOWORD(wp);
    if (id == 0x422) {
        EndDialog(dlg, 1);
        return 1;
    }
    if (id == 0x423) {
        EndDialog(dlg, 0);
        return 1;
    }
    return 0;
}
RE_HOOK(0x486200, dlg_yes_no_486200, "8b 44 24 08 56 8b 74 24 08");

// C3M4, Rückruf der Nachricht 0x352 (text_4d.cpp): Art 0x12 bekommt +0xbc = 0, Nachricht 0x20 an +0xc8 und 0x32a (1)
// an +0xcc; Mission +0x1b8 hochzählen. Rückgabe EAX: neuer Zähler bzw. wie im Original.
// FUNCTION: STTA 0x4df370
int __cdecl c3m4_unit_arrived_4df370(int, int, int c) {
    const int r = global_5b7ec8_get();
    if (r == 0) return 0;
    const int t = at(r, 0x2c);
    const int m = at(t, 8);
    if (m == 0 || at(c, 0x1c) != 0x12) return t;
    const int target = at(c, 0xc8);
    at(c, 0xbc) = 0;
    input_dispatch(target, 0x20, 0, 0);
    input_dispatch(at(c, 0xcc), 0x32a, 1, 0);
    return at(m, 0x1b8) += 1;
}
RE_HOOK(0x4df370, c3m4_unit_arrived_4df370, "56 57 e8 69 e7 00 00");

// C1M3, Rückruf der Nachricht 0x12b (text_4b.cpp): Plasmabug (Art 0x15) mit Id +0x10 in q+0x10c.. eintragen (höchstens
// 3, Zähler q+0x104). Rückgabe 1.
// FUNCTION: STTA 0x4b4200
int __cdecl c1m3_found_plasma_bug_4b4200(int p, int q) {
    if (at(p, 0x1c) != 0x15) return 1;
    if (at<uint32_t>(q, 0x104) >= 3) {
        bt_log(str(0x56e820));
        return 1;
    }
    bt_log(str(0x56e7fc), at(p, 0x10));
    at(q, 0x10c + at(q, 0x104) * 4) = at(p, 0x10);
    at(q, 0x104) += 1;
    return 1;
}
RE_HOOK(0x4b4200, c1m3_found_plasma_bug_4b4200, "56 57 8b 7c 24 0c");

// Ereignisrückruf: Phase 0: Nachricht 0x921 (+4)+0x10, 1 an global_5b7e88 und Knoten +0x44 per link_set_dir_488240
// öffnen; Phase 1: 0x921 mit 0. Rückgabe EAX: Ergebnis des letzten Aufrufs bzw. Phase - 1.
// FUNCTION: STTA 0x46f500
int __cdecl event_door_921_46f500(int, int* ctx) {
    const int s = ctx[0];
    const int ph = ctx[1];
    if (ph == 0) {
        const int id = at(at(s, 4), 0x10);
        const int r = input_dispatch(global_5b7e88_get(), 0x921, id, 1);
        const int n = at(s, 0x44);
        if (n == 0) return r;
        return link_set_dir_488240(g_node_5d20fc, n, 1);
    }
    if (ph != 1) return ph - 1;
    const int id = at(at(s, 4), 0x10);
    return input_dispatch(global_5b7e88_get(), 0x921, id, 0);
}
RE_HOOK(0x46f500, event_door_921_46f500, "8b 44 24 08 56 8b 30");

// C1M7 "Find Drip Nodes" (text_4d.cpp): Knoten mit Namen 0x575a3c melden und Sound 0x329 an seiner Position (Höhe +
// 1.5) spielen. Rückgabe 1.
// FUNCTION: STTA 0x4d3200
int __cdecl c1m7_drip_node_found_4d3200(int, int b) {
    if (strcmpi_crt(reinterpret_cast<const char*>(b + 0x44), str(0x575a3c)) == 0) {
        bt_log(str(0x575a5c));
        int v[3] = {at(b, 0x10), at(b, 0x14), 0};
        at<float>(v, 8) = at<float>(b, 0x18) + g_float_55c354;
        sound_play_slot_plain_4f4870(0x329, reinterpret_cast<int>(v));
    }
    return 1;
}
RE_HOOK(0x4d3200, c1m7_drip_node_found_4d3200, "83 ec 0c 56 8b 74 24 18");

// C3M3: Anzüge bzw. Trooper zurück auf normal: Einheiten der Liste send_11b_49adc0()+0xc ohne Bits 0xc8/0x4000, deren
// Art (+0x1c) id_in_set_41f9f0 0 bzw. 1 liefert, bekommen 0x27f. Rückgabe 0 (EAX nach list_next).
// FUNCTION: STTA 0x4db3d0
int __cdecl c3m3_restore_suits_4db3d0() {
    bt_log(str(0x577e40));
    void* const lst = reinterpret_cast<void*>(send_11b_49adc0() + 0xc);
    for (void* e = list_first(lst); e != nullptr; e = list_next(lst, e)) {
        const uint32_t f = at<uint32_t>(e, 0x18);
        if ((f & 0xc8) == 0 && (f & 0x4000) == 0 && id_in_set_41f9f0(at(e, 0x1c)) == 0)
            input_dispatch(at(e, 0xcc), 0x27f, 0, 0);
    }
    return 0;
}
RE_HOOK(0x4db3d0, c3m3_restore_suits_4db3d0, "56 57 68 40 7e 57 00");

// FUNCTION: STTA 0x4db360
int __cdecl c3m3_restore_troopers_4db360() {
    bt_log(str(0x577e1c));
    void* const lst = reinterpret_cast<void*>(send_11b_49adc0() + 0xc);
    for (void* e = list_first(lst); e != nullptr; e = list_next(lst, e)) {
        const uint32_t f = at<uint32_t>(e, 0x18);
        if ((f & 0xc8) == 0 && (f & 0x4000) == 0 && id_in_set_41f9f0(at(e, 0x1c)) == 1)
            input_dispatch(at(e, 0xcc), 0x27f, 0, 0);
    }
    return 0;
}
RE_HOOK(0x4db360, c3m3_restore_troopers_4db360, "56 57 68 1c 7e 57 00");

// C3M3: Einheiten der Liste (Nachricht 0x124 mit 0x56107c an global_5b7ec4)+0xc mit Bit 0x20000, ohne 0xc8/0x4000
// bekommen 0x319 (9, 9) bzw. (1, 1). Rückgabe 0.
// FUNCTION: STTA 0x4db2e0
int __cdecl c3m3_units_319_9_4db2e0() {
    bt_log(str(0x577e08));
    void* const lst = reinterpret_cast<void*>(input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0) + 0xc);
    for (void* e = list_first(lst); e != nullptr; e = list_next(lst, e)) {
        const uint32_t f = at<uint32_t>(e, 0x18);
        if ((f & 0x20000) != 0 && (f & 0xc8) == 0 && (f & 0x4000) == 0) input_dispatch(at(e, 0xcc), 0x319, 9, 9);
    }
    return 0;
}
RE_HOOK(0x4db2e0, c3m3_units_319_9_4db2e0, "56 57 68 08 7e 57 00");

// FUNCTION: STTA 0x4db440
int __cdecl c3m3_units_319_1_4db440() {
    bt_log(str(0x577e60));
    void* const lst = reinterpret_cast<void*>(input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0) + 0xc);
    for (void* e = list_first(lst); e != nullptr; e = list_next(lst, e)) {
        const uint32_t f = at<uint32_t>(e, 0x18);
        if ((f & 0x20000) != 0 && (f & 0xc8) == 0 && (f & 0x4000) == 0) input_dispatch(at(e, 0xcc), 0x319, 1, 1);
    }
    return 0;
}
RE_HOOK(0x4db440, c3m3_units_319_1_4db440, "56 57 68 60 7e 57 00");

// C2M3-Türen (text_50.cpp): Knoten mit Namen "D" (0x560c38) lösen Nachricht 0x23d (c) an (d+0x14/+0x20/+0x18)+0xcc aus.
// Rückgabe 1.
// FUNCTION: STTA 0x5031b0
int __cdecl door_d_dispatch_14_5031b0(int, int b, int c, int d) {
    if (std::strcmp(reinterpret_cast<const char*>(b + 0x44), str(0x560c38)) == 0)
        input_dispatch(at(at(d, 0x14), 0xcc), 0x23d, c, 0);
    return 1;
}
RE_HOOK(0x5031b0, door_d_dispatch_14_5031b0, "8b 44 24 08 53 56 be 38 0c 56 00");

// FUNCTION: STTA 0x504610
int __cdecl door_d_dispatch_20_504610(int, int b, int c, int d) {
    if (std::strcmp(reinterpret_cast<const char*>(b + 0x44), str(0x560c38)) == 0)
        input_dispatch(at(at(d, 0x20), 0xcc), 0x23d, c, 0);
    return 1;
}
RE_HOOK(0x504610, door_d_dispatch_20_504610, "8b 44 24 08 53 56 be 38 0c 56 00");

// FUNCTION: STTA 0x504680
int __cdecl door_d_dispatch_18_504680(int, int b, int c, int d) {
    if (std::strcmp(reinterpret_cast<const char*>(b + 0x44), str(0x560c38)) == 0)
        input_dispatch(at(at(d, 0x18), 0xcc), 0x23d, c, 0);
    return 1;
}
RE_HOOK(0x504680, door_d_dispatch_18_504680, "8b 44 24 08 53 56 be 38 0c 56 00");

// Ereignisrückruf (text_43.cpp): Phase 0: +0xc = 2, +0x38 = 0, ohne Bit 0x10000000 in +0x18 Bit 0x400000 in (*s)+0x18
// (Rückgabe altes +0x18); Phase 3: limit_scale_439c20, dann fn_4395c0(s, 0) bis zu +0xc4 Mal (Abbruch bei 0).
// FUNCTION: STTA 0x439550
int __cdecl event_bug_spawn_439550(int, int* ctx) {
    int* const s = reinterpret_cast<int*>(ctx[0]);
    const int ph = ctx[1];
    if (ph == 0) {
        const int f = s[6];
        s[3] = 2;
        s[0xe] = 0;
        if ((f & 0x10000000) == 0) at<uint32_t>(s[0], 0x18) |= 0x400000;
        return f;
    }
    if (ph != 3) return ph;
    limit_scale_439c20(s);
    int n = s[0x31];
    if (n <= 0) return n;
    for (int i = 0;;) {
        if (fn_4395c0(s, 0) == 0) return 0;
        n = s[0x31];
        if (++i >= n) return n;
    }
}
RE_HOOK(0x439550, event_bug_spawn_439550, "8b 44 24 08 56 57 8b 30");

// MISSCONT (text_4f.cpp): Knoten "RZone" melden und die Wände (wall_connect_count_4f37c0) zählen. Rückgabe 1.
// FUNCTION: STTA 0x4f3750
int __cdecl misscont_rzone_found_4f3750(int, int b) {
    if (strcmpi_crt(reinterpret_cast<const char*>(b + 0x44), str(0x56ddcc)) != 0) return 1;
    bt_log(str(0x585c54), b);
    int ctx[3] = {b, 0, 0};
    list_foreach_others_48d950(g_node_5d20fc, b, 0x4f37c0, reinterpret_cast<int>(ctx));
    bt_log(str(0x585c20), b, ctx[1]);
    return 1;
}
RE_HOOK(0x4f3750, misscont_rzone_found_4f3750, "83 ec 0c 56 8b 74 24 18");

// Ereignisrückruf: Nachricht 0x1c13 an global_5b7ef8 mit Block (4, 0x2d, 3, 3.0, 0.09, 0.2, 3.0, ..., Position *pos an
// Wort 11..13); die übrigen Worte bleiben wie im Original ungesetzt. Rückgabe: Ergebnis von input_dispatch.
// FUNCTION: STTA 0x455a70
int __cdecl event_effect_1c13_455a70(int, const int* pos) {
    int blk[17];
    blk[0] = 4;
    blk[1] = 0x2d;
    blk[2] = 3;
    blk[3] = 0x40400000;
    blk[4] = 0x3db851ec;
    blk[5] = 0x3e4ccccd;
    blk[6] = 0x40400000;
    blk[11] = pos[0];
    blk[12] = pos[1];
    blk[13] = pos[2];
    return input_dispatch(global_5b7ef8_get(), 0x1c13, reinterpret_cast<int>(blk), 0);
}
RE_HOOK(0x455a70, event_effect_1c13_455a70, "83 ec 44 8b 44 24 4c");

// Sichtstrahl (text_40.cpp, text_51.cpp): von a in Richtung b über die Länge c erst ray_vs_bounds_54a280, dann
// ray_sphere_tree_trace_549420 (Baum global_5b7f14, Abstandsquadrat c * c ein/aus). 1 bei Treffer, sonst 0.
// FUNCTION: STTA 0x497050
int __cdecl ray_hit_any_497050(int a, int b, float c) {
    float d2 = c * c;
    float out[3];
    if (ray_vs_bounds_54a280(global_5b7f14_get(), a, b, c, out, &d2) != 0) return 1;
    if (ray_sphere_tree_trace_549420(global_5b7f14_get(), a, b, c, out, &d2) != 0) return 1;
    return 0;
}
RE_HOOK(0x497050, ray_hit_any_497050, "83 ec 10 d9 44 24 1c");

// Listeneintrag-Rückruf (text_4f.cpp): bei Byte +0x4b > 0 alle 16 Farbbytes um 1 verringern, +0x40/+0x44/+0x1c mal k;
// ist +0x4b danach kleiner 2, Bit 0x40 in +0x10 löschen und 0x80000 setzen. Rückgabe 1.
// FUNCTION: STTA 0x4fa930
int __cdecl entry_fade_out_4fa930(int p) {
    if (at<uint8_t>(p, 0x4b) != 0) {
        for (int i = 0; i < 16; ++i) at<uint8_t>(p, 0x48 + i) = static_cast<uint8_t>(at<uint8_t>(p, 0x48 + i) - 1);
    }
    const bool done = at<uint8_t>(p, 0x4b) < 2;
    at<float>(p, 0x40) = at<float>(p, 0x40) * k;
    at<float>(p, 0x44) = at<float>(p, 0x44) * k;
    at<float>(p, 0x1c) = at<float>(p, 0x1c) * k;
    if (done) at<uint32_t>(p, 0x10) = (at<uint32_t>(p, 0x10) & ~0x40u) | 0x80000;
    return 1;
}
RE_HOOK(0x4fa930, entry_fade_out_4fa930, "8b 4c 24 04 8a 41 4b");

// C3M4 "Initialise Event icons" (text_4d.cpp): Weltsymbol an der Knotenposition (Höhe + 2.0) nach d+0x98.. (Zähler
// d+0xc0, ab 8 nur Meldung, eingetragen wird trotzdem). Rückgabe 1.
// FUNCTION: STTA 0x4de690
int __cdecl c3m4_event_icon_add_4de690(int, int b, int, int d) {
    if (at<uint32_t>(d, 0xc0) >= 8) bt_log(str(0x578ac4));
    int v[3] = {at(b, 0x10), at(b, 0x14), 0};
    at<float>(v, 8) = at<float>(b, 0x18) + g_float_55c358;
    const int icon = world_icon_add_4948e0(0, 0, 0, v, 0);
    at(d, 0x98 + at(d, 0xc0) * 4) = icon;
    at(d, 0xc0) += 1;
    return 1;
}
RE_HOOK(0x4de690, c3m4_event_icon_add_4de690, "83 ec 0c 56 8b 74 24 20");

// Briefing-Zeile (text_52.cpp, ini_read_section): "%s %d" lesen, Einheitenart suchen und Eintrag d + Art * 28 setzen
// (+4 = 1, +8 = Zahl). Unbekannte Art: bt_fatal und 0, leere Zeile 0, sonst 1.
// FUNCTION: STTA 0x52b720
int __cdecl briefing_unit_line_52b720(const char* line, int d) {
    char name[0x100];
    int n;
    if (*line == 0) return 0;
    crt_sscanf_54d6d9(line, str(0x58cc24), name, &n);
    const int idx = unit_type_index_by_name_49b890(name);
    if (idx == -1) {
        bt_fatal(str(0x58cbe0), line);
        return 0;
    }
    const int e = d + idx * 28;
    at(e, 4) = 1;
    at(e, 8) = n;
    return 1;
}
RE_HOOK(0x52b720, briefing_unit_line_52b720, "81 ec 04 01 00 00 56");

// C2M4 (text_4c.cpp): Angriffsknoten "farmA<i>" in die Liste der Farm i (q + 0xb0 + i * 0xac, Zähler +0x80, höchstens
// 10) eintragen. sscanf schreibt im Original in den Stapelplatz des Knotenzeigers; schlägt es fehl, gilt der
// Zeiger als i, darum hier derselbe Startwert. Rückgabe 1.
// FUNCTION: STTA 0x4c7dc0
int __cdecl c2m4_farm_attack_node_4c7dc0(int, int obj, int, int q) {
    const char* const name = reinterpret_cast<const char*>(obj + 0x44);
    if (fn_55ba20(name, str(0x573620), 5) != 0) return 1;
    int i = obj;
    crt_sscanf_54d6d9(name, str(0x573618), &i);
    const int e = q + i * 0xac + 0xb0;
    const uint32_t n = at<uint32_t>(e, 0x80);
    if (n >= 10) {
        bt_log(str(0x5735f0), i);
        return 1;
    }
    at(e, static_cast<int>(n) * 4 + 0x84) = obj;
    at(e, 0x80) += 1;
    return 1;
}
RE_HOOK(0x4c7dc0, c2m4_farm_attack_node_4c7dc0, "56 57 8b 7c 24 10");

// Kugelsuche-Rückruf (zu 0x545110): Farben (Tabelle ((0x5c6bc4)+0xc4)->+0) der drei Ecken b+0x14/+0x18/+0x1c kanalweise
// in 0x5c6bcc/0x5c6bd0/0x5c6bd4 summieren, 0x5c6bac += 3. Ab 30 Summanden 0.
// FUNCTION: STTA 0x545080
int __cdecl sphere_color_add_545080(int, int b) {
    if (g_dat_5c6bac >= 0x1e) return 0;
    const uint32_t* const tab = reinterpret_cast<const uint32_t*>(at(at(g_dat_5c6bc4, 0xc4), 0));
    const uint32_t c1 = tab[at(b, 0x14)];
    const uint32_t c2 = tab[at(b, 0x18)];
    const uint32_t c3 = tab[at(b, 0x1c)];
    g_dat_5c6bcc += (c1 >> 16) & 0xff;
    g_dat_5c6bd0 += (c2 >> 8) & 0xff;
    g_dat_5c6bd4 += c3 & 0xff;
    g_dat_5c6bac += 3;
    return 1;
}
RE_HOOK(0x545080, sphere_color_add_545080, "a1 ac 6b 5c 00");

// C2M4 (text_4c.cpp): Kameraknoten "cam<i>" als Weltsymbol (Art 5, Höhe + 1.5) nach q+0x5d8.. (Zähler q+0x600). Die
// gelesene Zahl nutzt das Original nicht. Rückgabe 1.
// FUNCTION: STTA 0x4ca010
int __cdecl c2m4_camera_node_4ca010(int, int obj, int, int q) {
    const char* const name = reinterpret_cast<const char*>(obj + 0x44);
    if (fn_55ba20(name, str(0x573a5c), 3) != 0) return 1;
    int i = obj;
    crt_sscanf_54d6d9(name, str(0x573a54), &i);
    int v[3] = {at(obj, 0x10), at(obj, 0x14), 0};
    at<float>(v, 8) = at<float>(obj, 0x18) + g_float_55c354;
    const int icon = world_icon_add_4948e0(5, 0, 0, v, 0);
    at(q, 0x5d8 + at(q, 0x600) * 4) = icon;
    at(q, 0x600) += 1;
    return 1;
}
RE_HOOK(0x4ca010, c2m4_camera_node_4ca010, "83 ec 0c 56 57 8b 7c 24 1c");

// Ereignisrückruf (text_4c.cpp): Phase 1 löst Objekt +0x288 (Bit 4 in (+8)+0x20 löschen, (+8)+0xc8 = 0) und gibt das
// spw-Objekt +0x278 frei, sonst dasselbe mit +0x290/+0x27c. Rückgabe EAX: Ergebnis von spw_object_free_53f970 bzw. 0.
// FUNCTION: STTA 0x4cf510
int __cdecl event_release_spw_4cf510(int, int* ctx) {
    const int s = ctx[0];
    const int obj_off = ctx[1] == 1 ? 0x288 : 0x290;
    const int spw_off = ctx[1] == 1 ? 0x278 : 0x27c;
    if (at(s, obj_off) == 0) return 0;
    at<uint32_t>(at(at(s, obj_off), 8), 0x20) &= ~4u;
    at(at(at(s, obj_off), 8), 0xc8) = 0;
    const int r = spw_object_free_53f970(at(s, spw_off));
    at(s, spw_off) = 0;
    return r;
}
RE_HOOK(0x4cf510, event_release_spw_4cf510, "8b 44 24 08 56 8b 48 04");

// ---- x87-Ketten und EAX-Sonderfälle als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe
// verglichen; abweichend nur DS-Präfix und call über Zeiger). Gleitkomma-Rückgaben der Aufgerufenen in ST0.
namespace {
auto* const vec3_dist_sq_53c960 = re::orig<double __cdecl(const float*, const float*)>(0x53c960);
auto* const vec3_distance_53c990 = re::orig<double __cdecl(const float*, const float*)>(0x53c990);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const clamp_dist_489350 = re::orig<double __cdecl(void*, float)>(0x489350);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);  // nimmt ST0
auto* const fn_4a5280 = re::orig<int __cdecl(void*, void*, uint32_t, const void*, const void*, int)>(0x4a5280);
auto* const fn_541430 = re::orig<int __cdecl(int, int, int, int, void*, void*)>(0x541430);
}  // namespace

// Rückruf der Nachricht 0x326 (text_4e.cpp): bei Bit 0 in flags Nachricht 0x93b an die Mission (global_5b7ec8)
// und 0x327 an unit+0xcc. Ohne Bit 0 bleibt EAX wie beim Aufrufer, darum asm.
// FUNCTION: STTA 0x4e1b30
__declspec(naked) int __cdecl unit_dispatch_93b_327_4e1b30(void* /*unit*/, int /*flags*/) {
    __asm {
        test byte ptr [esp + 0x8], 0x1
        jz L_4e1b67
        push 0x0
        push 0x0
        push 0x93b
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esp + 0x14]
        push 0x0
        push 0x0
        push 0x327
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x20
    L_4e1b67:
        ret
    }
}
RE_HOOK(0x4e1b30, unit_dispatch_93b_327_4e1b30, "f6 44 24 08 01 74 30");

// Rückruf der Nachricht 0x326: bei Bit 0 Meldung 0x114 (unit) an global_5b7ec4. Ohne Bit 0 bleibt EAX wie beim
// Aufrufer, darum asm.
// FUNCTION: STTA 0x4e21a0
__declspec(naked) int __cdecl unit_msg_114_4e21a0(void* /*unit*/, int /*flags*/) {
    __asm {
        test byte ptr [esp + 0x8], 0x1
        jz L_4e21c1
        mov eax, dword ptr [esp + 0x4]
        push 0x0
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4e21c1:
        ret
    }
}
RE_HOOK(0x4e21a0, unit_msg_114_4e21a0, "f6 44 24 08 01 74 1a");

// Rückruf der Nachricht 0x326 (text_4d.cpp, text_4e.cpp): bei Bit 0 Nachricht 0x327 an unit+0xcc, 0x93a an die
// Mission, dann 0x33f (1, 30) und 0x319 (1, 1) an unit+0xcc. Ohne Bit 0 ist nur AL gesetzt, darum asm.
// FUNCTION: STTA 0x4df2f0
__declspec(naked) int __cdecl unit_dispatch_327_93a_4df2f0(void* /*unit*/, int /*flags*/) {
    __asm {
        mov al, byte ptr [esp + 0x8]
        push esi
        test al, 0x1
        jz L_4df361
        mov esi, dword ptr [esp + 0x8]
        push 0x0
        push 0x0
        push 0x327
        mov eax, dword ptr [esi + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        push 0x0
        push 0x0
        push 0x93a
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test esi, esi
        jz L_4df361
        mov eax, dword ptr [esi + 0xcc]
        test eax, eax
        jz L_4df361
        push 0x1e
        push 0x1
        push 0x33f
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0xcc]
        push 0x1
        push 0x1
        push 0x319
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x20
    L_4df361:
        pop esi
        ret
    }
}
RE_HOOK(0x4df2f0, unit_dispatch_327_93a_4df2f0, "8a 44 24 08 56 a8 01");

// Rasterrückruf (text_49.cpp): Abstandsquadrat a+0x20 zu b+0x20 höchstens 0x55c318 (oder NaN): *result = 1,
// Rückgabe -1 (Abbruch), sonst 1.
// FUNCTION: STTA 0x495850
__declspec(naked) int __cdecl grid_near_mark_495850(void* /*a*/, void* /*b*/, int* /*result*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        mov ecx, dword ptr [esp + 0x4]
        add eax, 0x20
        add ecx, 0x20
        push eax
        push ecx
        call dword ptr [vec3_dist_sq_53c960]
        fcomp dword ptr ds:[0x55c318]
        add esp, 0x8
        fnstsw ax
        test ah, 0x41
        jz L_495883
        mov edx, dword ptr [esp + 0xc]
        or eax, 0xffffffff
        mov dword ptr [edx], 0x1
        ret
    L_495883:
        mov eax, 0x1
        ret
    }
}
RE_HOOK(0x495850, grid_near_mark_495850, "8b 44 24 08 8b 4c 24 04");

// Listeneintrag-Rückruf (text_4d.cpp): +0x40/+0x44 mal 0x55c4a8; liegt das ungerundete Produkt von +0x40 unter dem
// double 0x55c8c0 (oder NaN), beide auf 1.0. Rückgabe 1.
// FUNCTION: STTA 0x4d75d0
__declspec(naked) int __cdecl entry_shrink_4d75d0(void* /*e*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        fld dword ptr [ecx + 0x40]
        fmul dword ptr ds:[0x55c4a8]
        fst dword ptr [ecx + 0x40]
        fld dword ptr [ecx + 0x44]
        fmul dword ptr ds:[0x55c4a8]
        fstp dword ptr [ecx + 0x44]
        fcomp qword ptr ds:[0x55c8c0]
        fnstsw ax
        test ah, 0x1
        jz L_4d7604
        mov eax, 0x3f800000
        mov dword ptr [ecx + 0x44], eax
        mov dword ptr [ecx + 0x40], eax
    L_4d7604:
        mov eax, 0x1
        ret
    }
}
RE_HOOK(0x4d75d0, entry_shrink_4d75d0, "8b 4c 24 04 d9 41 40");

// Listeneintrag-Rückruf: e+0x20 += 0x55c34c; ist q+0x30 * 0x55c380 <= e+0x40 (oder NaN), e+0x40/+0x44 =
// q+0x24 - e+0x38 * q+0x30. Rückgabe 1.
// FUNCTION: STTA 0x4fd860
__declspec(naked) int __cdecl entry_rise_limit_4fd860(void* /*e*/, void* /*q*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        mov edx, dword ptr [esp + 0x8]
        fld dword ptr [ecx + 0x20]
        fadd dword ptr ds:[0x55c34c]
        fstp dword ptr [ecx + 0x20]
        fld dword ptr [edx + 0x30]
        fmul dword ptr ds:[0x55c380]
        fcomp dword ptr [ecx + 0x40]
        fnstsw ax
        test ah, 0x41
        jz L_4fd896
        fld dword ptr [ecx + 0x38]
        fmul dword ptr [edx + 0x30]
        fsubr dword ptr [edx + 0x24]
        fst dword ptr [ecx + 0x40]
        fstp dword ptr [ecx + 0x44]
    L_4fd896:
        mov eax, 0x1
        ret
    }
}
RE_HOOK(0x4fd860, entry_rise_limit_4fd860, "8b 4c 24 04 8b 54 24 08");

// Rasterrückruf (text_4f.cpp): außer Art 0x1b bei ctx[1] == 1 Abstandsquadrat ctx+8 zu b+0x20 höchstens ctx[5]
// (oder NaN): ctx[0] = 1, Rückgabe -1, sonst 1.
// FUNCTION: STTA 0x4f1680
__declspec(naked) int __cdecl grid_find_near_4f1680(int /*a*/, void* /*b*/, int* /*ctx*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        push esi
        mov esi, dword ptr [esp + 0x10]
        cmp dword ptr [eax + 0x1c], 0x1b
        jnz L_4f1695
        cmp dword ptr [esi + 0x4], 0x1
        jz L_4f16ba
    L_4f1695:
        add eax, 0x20
        push eax
        lea eax, dword ptr [esi + 0x8]
        push eax
        call dword ptr [vec3_dist_sq_53c960]
        fcomp dword ptr [esi + 0x14]
        add esp, 0x8
        fnstsw ax
        test ah, 0x41
        jz L_4f16ba
        mov dword ptr [esi], 0x1
        or eax, 0xffffffff
        pop esi
        ret
    L_4f16ba:
        mov eax, 0x1
        pop esi
        ret
    }
}
RE_HOOK(0x4f1680, grid_find_near_4f1680, "8b 44 24 08 56 8b 74 24 10");

// Kantenrückruf: Abstand vom anderen Ende (ctx+0xc bzw. +0x10) zu node (je +0x10) nach ctx[1] (ohne Bit 0 in
// ctx[5]) und ctx[0] (ohne Bit 1). Rückgabe 1.
// FUNCTION: STTA 0x481d50
__declspec(naked) int __cdecl link_length_481d50(int /*a*/, void* /*node*/, float* /*ctx*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x8]
        push esi
        mov esi, dword ptr [esp + 0x10]
        mov eax, dword ptr [esi + 0xc]
        cmp eax, ecx
        jnz L_481d63
        mov eax, dword ptr [esi + 0x10]
    L_481d63:
        add ecx, 0x10
        add eax, 0x10
        push ecx
        push eax
        call dword ptr [vec3_distance_53c990]
        mov eax, dword ptr [esi + 0x14]
        add esp, 0x8
        test al, 0x1
        jnz L_481d7d
        fst dword ptr [esi + 0x4]
    L_481d7d:
        test al, 0x2
        jnz L_481d8a
        fstp dword ptr [esi]
        mov eax, 0x1
        pop esi
        ret
    L_481d8a:
        fstp st
        mov eax, 0x1
        pop esi
        ret
    }
}
RE_HOOK(0x481d50, link_length_481d50, "8b 4c 24 08 56 8b 74 24 10");

// qsort-Vergleich (text_48.cpp): clamp_dist_489350 beider Einträge zu (g_5b3124)+8, Differenz der float-Bitmuster
// als int.
// FUNCTION: STTA 0x4893c0
__declspec(naked) int __cdecl cmp_clamp_dist_4893c0(void** /*a*/, void** /*b*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x8]
        mov edx, dword ptr ds:[0x5b3124]
        mov eax, dword ptr [esp + 0x4]
        push esi
        mov esi, dword ptr [ecx]
        mov ecx, dword ptr [edx + 0x8]
        mov eax, dword ptr [eax]
        push ecx
        push eax
        call dword ptr [clamp_dist_489350]
        mov edx, dword ptr ds:[0x5b3124]
        fstp dword ptr [esp + 0x10]
        mov eax, dword ptr [edx + 0x8]
        push eax
        push esi
        call dword ptr [clamp_dist_489350]
        fstp dword ptr [esp + 0x1c]
        mov eax, dword ptr [esp + 0x18]
        mov ecx, dword ptr [esp + 0x1c]
        add esp, 0x10
        sub eax, ecx
        pop esi
        ret
    }
}
RE_HOOK(0x4893c0, cmp_clamp_dist_4893c0, "8b 4c 24 08 8b 15 24 31 5b 00");

// Listeneintrag-Rückruf: mit vel Position e+0x14..+0x1c += Bilddauer * vel, e+0x40/+0x44 = e+0x40 * 0x55c5d4.
// Rückgabe 1.
// FUNCTION: STTA 0x4521b0
__declspec(naked) int __cdecl entry_move_4521b0(void* /*e*/, float* /*vel*/) {
    __asm {
        call dword ptr [frame_seconds_avg]
        mov ecx, dword ptr [esp + 0x8]
        test ecx, ecx
        jz L_4521f4
        mov eax, dword ptr [esp + 0x4]
        fld st
        fmul dword ptr [ecx]
        fadd dword ptr [eax + 0x14]
        fstp dword ptr [eax + 0x14]
        fld st
        fmul dword ptr [ecx + 0x4]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [eax + 0x18]
        fmul dword ptr [ecx + 0x8]
        fadd dword ptr [eax + 0x1c]
        fstp dword ptr [eax + 0x1c]
        fld dword ptr [eax + 0x40]
        fmul dword ptr ds:[0x55c5d4]
        fst dword ptr [eax + 0x40]
        fstp dword ptr [eax + 0x44]
        mov eax, 0x1
        ret
    L_4521f4:
        fstp st
        mov eax, 0x1
        ret
    }
}
RE_HOOK(0x4521b0, entry_move_4521b0, "e8 5b 1d 0e 00 8b 4c 24 08");

// Listeneintrag-Rückruf: Position der Einheit id (+0x20) nach e+0x14 (Höhe + 2.0), e+0x40/+0x44 je um die
// Bilddauer weiter. Rückgabe 1.
// FUNCTION: STTA 0x41b480
__declspec(naked) int __cdecl entry_follow_unit_41b480(void* /*e*/, int /*id*/) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        push esi
        push eax
        call dword ptr [send_11a_49ad60]
        mov esi, dword ptr [esp + 0xc]
        add esp, 0x4
        test eax, eax
        jz L_41b4b8
        add eax, 0x20
        lea ecx, dword ptr [esi + 0x14]
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        fld dword ptr [esi + 0x1c]
        fadd dword ptr ds:[0x55c358]
        fstp dword ptr [esi + 0x1c]
    L_41b4b8:
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x40]
        fstp dword ptr [esi + 0x40]
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x44]
        mov eax, 0x1
        fstp dword ptr [esi + 0x44]
        pop esi
        ret
    }
}
RE_HOOK(0x41b480, entry_follow_unit_41b480, "8b 44 24 08 56 50");

// Rasterrückruf: passt obj+0x14 zur Maske (ctx[5])+0x18 und ist das Abstandsquadrat zu ctx[0..2] kleiner als ctx[4]
// (oder NaN), ctx[4] = Abstand, ctx[3] = obj. Rückgabe 1.
// FUNCTION: STTA 0x4ad190
__declspec(naked) int __cdecl nearest_by_mask_4ad190(int /*a*/, void* /*obj*/, float* /*ctx*/) {
    __asm {
        mov ecx, dword ptr [esp + 0xc]
        mov edx, dword ptr [esp + 0x8]
        push esi
        mov eax, dword ptr [ecx + 0x14]
        mov esi, dword ptr [edx + 0x14]
        mov eax, dword ptr [eax + 0x18]
        _emit 0x85  // test esi, eax in der Kodierung des Originals (cl wählt sonst 85 f0)
        _emit 0xc6
        pop esi
        jz L_4ad1e6
        fld dword ptr [ecx]
        fsub dword ptr [edx + 0x20]
        fld dword ptr [ecx + 0x4]
        fsub dword ptr [edx + 0x24]
        fld dword ptr [ecx + 0x8]
        fsub dword ptr [edx + 0x28]
        fld st
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fstp st(3)
        fstp st
        fstp st
        fcom dword ptr [ecx + 0x10]
        fnstsw ax
        test ah, 0x1
        jz L_4ad1e4
        fstp dword ptr [ecx + 0x10]
        mov dword ptr [ecx + 0xc], edx
        mov eax, 0x1
        ret
    L_4ad1e4:
        fstp st
    L_4ad1e6:
        mov eax, 0x1
        ret
    }
}
RE_HOOK(0x4ad190, nearest_by_mask_4ad190, "8b 4c 24 0c 8b 54 24 08");

// Rasterrückruf (text_43.cpp): Einheit der Gruppe ctx[1], die 0x21c mit 0 beantwortet, mit Abstandsquadrat
// (ctx[0])+0x10 zu unit+0x20 kleiner ctx[2] (oder NaN): ctx[2] = Abstand. Rückgabe 1.
// FUNCTION: STTA 0x431c60
__declspec(naked) int __cdecl ambush_nearest_431c60(int /*a*/, void* /*unit*/, int* /*ctx*/) {
    __asm {
        push esi
        push edi
        mov edi, dword ptr [esp + 0x10]
        mov eax, dword ptr [edi + 0xcc]
        test eax, eax
        jz L_431cbb
        mov esi, dword ptr [esp + 0x14]
        mov ecx, dword ptr [edi + 0x14]
        cmp ecx, dword ptr [esi + 0x4]
        jnz L_431cbb
        push 0x0
        push 0x0
        push 0x21c
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_431cbb
        mov edx, dword ptr [esi]
        add edi, 0x20
        add edx, 0x10
        push edi
        push edx
        call dword ptr [vec3_dist_sq_53c960]
        fcom dword ptr [esi + 0x8]
        add esp, 0x8
        fnstsw ax
        test ah, 0x1
        jz L_431cb9
        fstp dword ptr [esi + 0x8]
        pop edi
        mov eax, 0x1
        pop esi
        ret
    L_431cb9:
        fstp st
    L_431cbb:
        pop edi
        mov eax, 0x1
        pop esi
        ret
    }
}
RE_HOOK(0x431c60, ambush_nearest_431c60, "56 57 8b 7c 24 10");

// Rasterrückruf (text_4a.cpp): Art der Einheit in der Nullliste ctx[2] und Abstandsquadrat ctx[1] zu unit+0x20
// höchstens ctx[0] (oder NaN): Meldung 0x114 (unit) an global_5b7ec4. Rückgabe 1.
// FUNCTION: STTA 0x4a6900
__declspec(naked) int __cdecl grid_kinds_in_range_4a6900(int /*a*/, void* /*unit*/, float* /*ctx*/) {
    __asm {
        push esi
        push edi
        mov edi, dword ptr [esp + 0x14]
        mov ecx, dword ptr [edi + 0x8]
        mov eax, dword ptr [ecx]
        test eax, eax
        jz L_4a695b
        mov esi, dword ptr [esp + 0x10]
        mov edx, dword ptr [esi + 0x1c]
    L_4a6916:
        cmp edx, eax
        jz L_4a692c
        mov eax, dword ptr [ecx + 0x4]
        add ecx, 0x4
        test eax, eax
        jnz L_4a6916
        pop edi
        mov eax, 0x1
        pop esi
        ret
    L_4a692c:
        mov ecx, dword ptr [edi + 0x4]
        lea eax, dword ptr [esi + 0x20]
        push eax
        push ecx
        call dword ptr [vec3_dist_sq_53c960]
        fcomp dword ptr [edi]
        add esp, 0x8
        fnstsw ax
        test ah, 0x41
        jz L_4a695b
        push 0x0
        push esi
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4a695b:
        pop edi
        mov eax, 0x1
        pop esi
        ret
    }
}
RE_HOOK(0x4a6900, grid_kinds_in_range_4a6900, "56 57 8b 7c 24 14");

// Listeneintrag-Rückruf (text_4d.cpp): Index von e in q+0x128..(4 Einträge), Pegel q+0xd8 + 4i über 0x55c8ac,
// 0x55c418, 0x55c8a8 und 0x55c314 per __ftol in alle 16 Farbbytes e+0x48... Rückgabe 1.
// FUNCTION: STTA 0x4d3160
__declspec(naked) int __cdecl entry_level_color_4d3160(void* /*e*/, void* /*q*/) {
    __asm {
        mov edx, dword ptr [esp + 0x8]
        push esi
        mov esi, dword ptr [esp + 0x8]
        xor eax, eax
        lea ecx, dword ptr [edx + 0x128]
    L_4d3171:
        cmp dword ptr [ecx], esi
        jz L_4d3185
        inc eax
        add ecx, 0x4
        cmp eax, 0x4
        jc L_4d3171
        mov eax, 0x1
        pop esi
        ret
    L_4d3185:
        fld dword ptr [edx + eax*4 + 0xd8]
        fmul dword ptr ds:[0x55c8ac]
        fsub dword ptr ds:[0x55c418]
        fmul dword ptr ds:[0x55c8a8]
        fmul dword ptr ds:[0x55c314]
        call dword ptr [__ftol]
        lea ecx, dword ptr [esi + 0x49]
        mov edx, 0x4
    L_4d31b1:
        mov byte ptr [ecx - 0x1], al
        mov byte ptr [ecx], al
        mov byte ptr [ecx + 0x1], al
        mov byte ptr [ecx + 0x2], al
        add ecx, 0x4
        dec edx
        jnz L_4d31b1
        mov eax, 0x1
        pop esi
        ret
    }
}
RE_HOOK(0x4d3160, entry_level_color_4d3160, "8b 54 24 08 56 8b 74 24 08");

// Wie 0x4d3160 mit q+0x35c.. (2 Einträge) und Pegel q+0x370 + 4i. Rückgabe 1.
// FUNCTION: STTA 0x4d5220
__declspec(naked) int __cdecl entry_level_color_4d5220(void* /*e*/, void* /*q*/) {
    __asm {
        mov edx, dword ptr [esp + 0x8]
        push esi
        mov esi, dword ptr [esp + 0x8]
        xor eax, eax
        lea ecx, dword ptr [edx + 0x35c]
    L_4d5231:
        cmp dword ptr [ecx], esi
        jz L_4d5245
        inc eax
        add ecx, 0x4
        cmp eax, 0x2
        jc L_4d5231
        mov eax, 0x1
        pop esi
        ret
    L_4d5245:
        fld dword ptr [edx + eax*4 + 0x370]
        fmul dword ptr ds:[0x55c8ac]
        fsub dword ptr ds:[0x55c418]
        fmul dword ptr ds:[0x55c8a8]
        fmul dword ptr ds:[0x55c314]
        call dword ptr [__ftol]
        lea ecx, dword ptr [esi + 0x49]
        mov edx, 0x4
    L_4d5271:
        mov byte ptr [ecx - 0x1], al
        mov byte ptr [ecx], al
        mov byte ptr [ecx + 0x1], al
        mov byte ptr [ecx + 0x2], al
        add ecx, 0x4
        dec edx
        jnz L_4d5271
        mov eax, 0x1
        pop esi
        ret
    }
}
RE_HOOK(0x4d5220, entry_level_color_4d5220, "8b 54 24 08 56 8b 74 24 08");

// Rasterrückruf: ist r * r >= Abstandsquadrat a+0x20 zu b+0x20 (FCOMPP, NaN schließt aus):
// fn_4a5280(a, b, 0, b+0x20, blk, blk) mit blk = {0, 0, 1.0}. Rückgabe 1.
// FUNCTION: STTA 0x4641f0
__declspec(naked) int __cdecl grid_in_range_4641f0(void* /*a*/, void* /*b*/, float* /*radius*/) {
    __asm {
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x18]
        push ebx
        mov ebx, dword ptr [esp + 0x14]
        push esi
        mov ecx, dword ptr [eax]
        push edi
        mov edi, dword ptr [esp + 0x20]
        lea edx, dword ptr [ebx + 0x20]
        mov dword ptr [esp + 0xc], 0x0
        mov dword ptr [esp + 0x10], 0x0
        lea esi, dword ptr [edi + 0x20]
        mov dword ptr [esp + 0x14], 0x3f800000
        push esi
        push edx
        mov dword ptr [esp + 0x28], ecx
        call dword ptr [vec3_dist_sq_53c960]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x28]
        add esp, 0x8
        fcompp
        fnstsw ax
        test ah, 0x1
        jnz L_464258
        lea eax, dword ptr [esp + 0xc]
        lea ecx, dword ptr [esp + 0xc]
        push eax
        push ecx
        push esi
        push 0x0
        push edi
        push ebx
        call dword ptr [fn_4a5280]
        add esp, 0x18
    L_464258:
        pop edi
        pop esi
        mov eax, 0x1
        pop ebx
        add esp, 0xc
        ret
    }
}
RE_HOOK(0x4641f0, grid_in_range_4641f0, "83 ec 0c 8b 44 24 18");

// Kegel (text_4d.cpp, Rückruf im Block): angle * 0x55c33c, sin/cos davon, out = Position ((p+0x2c)+8)+0x40..
// (z + sin * 0x55c310), out[5] = sin, out[6] = cos, out[7] = 1.0, out[3]/out[4] = 0. Rückgabe 1.
// FUNCTION: STTA 0x4d4860
__declspec(naked) int __cdecl cone_setup_4d4860(void* /*p*/, float /*angle*/, float* /*out*/) {
    __asm {
        fld dword ptr [esp + 0x8]
        fmul dword ptr ds:[0x55c33c]
        push esi
        fstp dword ptr [esp + 0xc]
        mov esi, dword ptr [esp + 0xc]
        push esi
        call dword ptr [fpu_sin]
        fstp dword ptr [esp + 0x10]
        push esi
        call dword ptr [fpu_cos]
        mov eax, dword ptr [esp + 0x18]
        mov edx, dword ptr [esp + 0x14]
        xor ecx, ecx
        add esp, 0x8
        fstp dword ptr [eax + 0x18]
        fld dword ptr [esp + 0xc]
        fmul dword ptr ds:[0x55c310]
        fst dword ptr [eax + 0x8]
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr [eax + 0x10], ecx
        mov dword ptr [eax], ecx
        mov dword ptr [eax + 0x4], ecx
        mov ecx, dword ptr [esp + 0x8]
        mov dword ptr [eax + 0x14], edx
        mov dword ptr [eax + 0x1c], 0x3f800000
        pop esi
        mov edx, dword ptr [ecx + 0x2c]
        mov edx, dword ptr [edx + 0x8]
        fld dword ptr [edx + 0x40]
        fstp dword ptr [eax]
        mov edx, dword ptr [ecx + 0x2c]
        mov edx, dword ptr [edx + 0x8]
        fld dword ptr [edx + 0x44]
        fstp dword ptr [eax + 0x4]
        mov ecx, dword ptr [ecx + 0x2c]
        mov edx, dword ptr [ecx + 0x8]
        fadd dword ptr [edx + 0x48]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        ret
    }
}
RE_HOOK(0x4d4860, cone_setup_4d4860, "d9 44 24 08 d8 0d 3c c3 55 00");

// Rasterrückruf (text_4d.cpp): Art 0x18 zählt (*ctx)+0xc4 hoch, ctx[1] = 1; mit Bit 0x1000 in **ctx, Abstandsquadrat
// 0x574c88 zu unit+0x20 <= 0x55c740 und (*ctx)+0x58 > 1.0: Nachricht 0x33d mit Text 0x574d70 + 12 * (rand % 5).
// FUNCTION: STTA 0x4d2040
__declspec(naked) int __cdecl grid_unit18_near_a_4d2040(int /*a*/, void* /*unit*/, int* /*ctx*/) {
    __asm {
        mov eax, dword ptr [esp + 0xc]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x10]
        mov esi, dword ptr [eax]
        cmp dword ptr [edi + 0x1c], 0x18
        jnz L_4d20c9
        mov ecx, dword ptr [esi + 0xc4]
        inc ecx
        mov dword ptr [esi + 0xc4], ecx
        mov dword ptr [eax + 0x4], 0x1
        mov eax, dword ptr [esi]
        test ah, 0x10
        jz L_4d20c9
        lea eax, dword ptr [edi + 0x20]
        push eax
        push 0x574c88
        call dword ptr [vec3_dist_sq_53c960]
        fcomp dword ptr ds:[0x55c740]
        add esp, 0x8
        fnstsw ax
        test ah, 0x41
        jz L_4d20c9
        fld dword ptr [esi + 0x58]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_4d20c9
        push 0x0
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        mov ecx, dword ptr [edi + 0xcc]
        lea edx, dword ptr [edx + edx*2]
        lea eax, dword ptr [edx*4 + 0x574d70]
        push eax
        push 0x33d
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4d20c9:
        pop edi
        mov eax, 0x1
        pop esi
        ret
    }
}
RE_HOOK(0x4d2040, grid_unit18_near_a_4d2040, "8b 44 24 0c 56 57");

// Wie 0x4d2040 mit Texten ab 0x574db0.
// FUNCTION: STTA 0x4d20e0
__declspec(naked) int __cdecl grid_unit18_near_b_4d20e0(int /*a*/, void* /*unit*/, int* /*ctx*/) {
    __asm {
        mov eax, dword ptr [esp + 0xc]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x10]
        mov esi, dword ptr [eax]
        cmp dword ptr [edi + 0x1c], 0x18
        jnz L_4d2169
        mov ecx, dword ptr [esi + 0xc4]
        inc ecx
        mov dword ptr [esi + 0xc4], ecx
        mov dword ptr [eax + 0x4], 0x1
        mov eax, dword ptr [esi]
        test ah, 0x10
        jz L_4d2169
        lea eax, dword ptr [edi + 0x20]
        push eax
        push 0x574c88
        call dword ptr [vec3_dist_sq_53c960]
        fcomp dword ptr ds:[0x55c740]
        add esp, 0x8
        fnstsw ax
        test ah, 0x41
        jz L_4d2169
        fld dword ptr [esi + 0x58]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_4d2169
        push 0x0
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        mov ecx, dword ptr [edi + 0xcc]
        lea edx, dword ptr [edx + edx*2]
        lea eax, dword ptr [edx*4 + 0x574db0]
        push eax
        push 0x33d
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4d2169:
        pop edi
        mov eax, 0x1
        pop esi
        ret
    }
}
RE_HOOK(0x4d20e0, grid_unit18_near_b_4d20e0, "8b 44 24 0c 56 57");

// Rückruf für 0x541970 (text_4a.cpp): höchstens 20 Treffer (ctx[21]); fn_541430(a, b, 0, -1, Block, &b) und
// Skalarprodukt (Punkt - *ctx[0]) mit der negierten Normalen < 0 (oder NaN): b nach ctx[1 + n]. Rückgabe 1 bzw. 0.
// FUNCTION: STTA 0x4a5780
__declspec(naked) int __cdecl collect_facing_4a5780(int /*a*/, int /*b*/, int* /*ctx*/) {
    __asm {
        sub esp, 0x40
        push esi
        mov esi, dword ptr [esp + 0x50]
        cmp dword ptr [esi + 0x54], 0x14
        jc L_4a5795
        xor eax, eax
        pop esi
        add esp, 0x40
        ret
    L_4a5795:
        mov edx, dword ptr [esp + 0x48]
        lea eax, dword ptr [esp + 0x50]
        push edi
        mov edi, dword ptr [esp + 0x50]
        lea ecx, dword ptr [esp + 0x8]
        push eax
        push ecx
        push -0x1
        push 0x0
        push edi
        push edx
        call dword ptr [fn_541430]
        add esp, 0x18
        test eax, eax
        jz L_4a5811
        fld dword ptr [esp + 0x18]
        mov eax, dword ptr [esi]
        fchs
        fld dword ptr [esp + 0x1c]
        fchs
        fld dword ptr [esp + 0x20]
        fchs
        fld dword ptr [esp + 0x38]
        fsub dword ptr [eax]
        fld dword ptr [esp + 0x3c]
        fsub dword ptr [eax + 0x4]
        fld dword ptr [esp + 0x40]
        fsub dword ptr [eax + 0x8]
        fmul st, st(3)
        fxch st(1)
        fmul st, st(4)
        faddp st(1), st
        fxch st(1)
        fmul st, st(4)
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fstp st
        fnstsw ax
        fstp st
        test ah, 0x1
        fstp st
        jz L_4a5811
        mov eax, dword ptr [esi + 0x54]
        mov dword ptr [esi + eax*4 + 0x4], edi
        mov eax, dword ptr [esi + 0x54]
        inc eax
        mov dword ptr [esi + 0x54], eax
    L_4a5811:
        pop edi
        mov eax, 0x1
        pop esi
        add esp, 0x40
        ret
    }
}
RE_HOOK(0x4a5780, collect_facing_4a5780, "83 ec 40 56 8b 74 24 50");
