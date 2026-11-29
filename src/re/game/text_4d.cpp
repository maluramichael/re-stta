// Nachbauten aus dem Adressbereich 0x4d0000 bis 0x4dffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
auto* const input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);

int in_table(void* p, int offset, int count, int value) {
    for (int i = 0; i < count; ++i)
        if (at(p, offset + i * 4) == value) return 1;
    return 0;
}
}  // namespace

// FUNCTION: STTA 0x4d0cd0
int __cdecl send_12b_callback_4d0cd0(int arg) { return input_dispatch(global_5b7ec4_get(), 0x12b, 0x4d0cf0, arg); }
RE_HOOK(0x4d0cd0, send_12b_callback_4d0cd0, "8b 44 24 04 50 68 f0 0c 4d 00");

// FUNCTION: STTA 0x4d35f0
int __cdecl in_table_a8_4d35f0(void* p, int value) { return in_table(p, 0xa8, 4, value); }
RE_HOOK(0x4d35f0, in_table_a8_4d35f0, "8b 4c 24 04 8b 54 24 08 33 c0");

// Missionsschritt C1M7 "Halt mission": merkt Felder +0x48 und +0x64, setzt +0x64 auf 7. Rückgabe p (EAX).
// FUNCTION: STTA 0x4d36f0
void* __cdecl c1m7_halt_mission_4d36f0(void* p) {
    bt_log(reinterpret_cast<const char*>(0x575b9c));
    const int a = at(p, 0x48);
    const int b = at(p, 0x64);
    at(p, 0x5c) = a;
    at(p, 0x68) = b;
    at(p, 0x64) = 7;
    return p;
}
RE_HOOK(0x4d36f0, c1m7_halt_mission_4d36f0, "68 9c 5b 57 00 e8 06 e7 05 00");

// FUNCTION: STTA 0x4da820
int __cdecl in_table_100_4da820(void* p, int value) { return in_table(p, 0x100, 5, value); }
RE_HOOK(0x4da820, in_table_100_4da820, "8b 4c 24 04 8b 54 24 08 33 c0");

// FUNCTION: STTA 0x4da850
int __cdecl in_table_120_4da850(void* p, int value) { return in_table(p, 0x120, 7, value); }
RE_HOOK(0x4da850, in_table_120_4da850, "8b 4c 24 04 8b 54 24 08 33 c0");

// Setzt Feld +0x204 auf 1, wenn value == 1, sonst 0. EAX bleibt 1.
// FUNCTION: STTA 0x4dc610
int __cdecl set_flag_204_4dc610(void* p, int value) {
    at(p, 0x204) = (value == 1) ? 1 : 0;
    return 1;
}
RE_HOOK(0x4dc610, set_flag_204_4dc610, "8b 4c 24 08 b8 01 00 00 00 3b c8");

// Codes 0x5c..0x5f, 0x62..0x65, 0x68..0x6b (Sprungtabelle bei 0x4dfbc4, Bytetabelle 0x4dfbcc)
// FUNCTION: STTA 0x4dfba0
int __cdecl is_code_in_set_4dfba0(unsigned code) {
    const unsigned i = code - 0x5c;
    if (i > 0xf) return 0;
    return (i <= 3 || (i >= 6 && i <= 9) || i >= 12) ? 1 : 0;
}
RE_HOOK(0x4dfba0, is_code_in_set_4dfba0, "8b 44 24 04 83 c0 a4 83 f8 0f");

namespace {
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const strcmpi_54e130 = re::orig<int __cdecl(const char*, const char*)>(0x54e130);

const char* str_4d(uint32_t addr) { return reinterpret_cast<const char*>(addr); }

// Sucht das Objekt zu id, loggt s und schickt ihm Nachricht 0x25b (Argumente a, 0). Rückgabe wie EAX.
int psi_switch(const char* s, void* p, int a) {
    void* r = send_11a_49ad60(at(p, 0xf0));
    if (!r) return 0;
    bt_log(s);
    return input_dispatch(at(r, 0xcc), 0x25b, a, 0);
}

// Hängt v an die Liste ab base_off an, Zähler bei cnt_off, Grenze max (Logzeile s bei Überlauf). Rückgabe: neuer Zähler.
int push_list(void* p, int cnt_off, int base_off, uint32_t max, const char* s, int v) {
    if (at<uint32_t>(p, cnt_off) >= max) bt_log(s);
    at(p, base_off + at(p, cnt_off) * 4) = v;
    const int n = at(p, cnt_off) + 1;
    at(p, cnt_off) = n;
    return n;
}
}  // namespace

// Missionsschritt C3M3 "Col Cheng activates his psi"
// FUNCTION: STTA 0x4db0e0
int __cdecl c3m3_cheng_activates_psi_4db0e0(void* p) { return psi_switch(str_4d(0x577d14), p, 1); }
RE_HOOK(0x4db0e0, c3m3_cheng_activates_psi_4db0e0, "8b 44 24 04 56 8b 88 f0 00 00 00");

// FUNCTION: STTA 0x4db120
int __cdecl c3m3_cheng_deactivates_psi_4db120(void* p) { return psi_switch(str_4d(0x577d44), p, 0); }
RE_HOOK(0x4db120, c3m3_cheng_deactivates_psi_4db120, "8b 44 24 04 56 8b 88 f0 00 00 00");

// Nachricht 0x227 (Zeiger auf +0x144, Wert +0x164) an das Objekt zur id in +0x140. Rückgabe wie EAX.
// FUNCTION: STTA 0x4df480
int __cdecl send_227_to_object_4df480(void* p) {
    void* r = send_11a_49ad60(at(p, 0x140));
    if (!r) return 0;
    return input_dispatch(at(r, 0xcc), 0x227, reinterpret_cast<int>(static_cast<uint8_t*>(p) + 0x144), at(p, 0x164));
}
RE_HOOK(0x4df480, send_227_to_object_4df480, "56 8b 74 24 08 8b 86 40 01 00 00");

// Nachricht 0x272 (0, 1) an das Objekt zur id, danach Bits 0x600000 in +0x18 löschen. Rückgabe wie EAX: neue Flags oder 0.
// FUNCTION: STTA 0x4df970
uint32_t __cdecl send_272_clear_flags_4df970(int id) {
    void* r = send_11a_49ad60(id);
    if (!r) return 0;
    input_dispatch(at(r, 0xcc), 0x272, 0, 1);
    const uint32_t f = at<uint32_t>(r, 0x18) & 0xff9fffff;
    at<uint32_t>(r, 0x18) = f;
    return f;
}
RE_HOOK(0x4df970, send_272_clear_flags_4df970, "8b 44 24 04 56 50");

// Hängt v an die Liste (ab +0x194, höchstens 7) an, Zähler +0x1b0; Logzeile bei Überlauf. Rückgabe neuer Zähler.
// FUNCTION: STTA 0x4dfa00
int __cdecl c3m4_push_list_194_4dfa00(void* p, int v) { return push_list(p, 0x1b0, 0x194, 7, str_4d(0x578f24), v); }
RE_HOOK(0x4dfa00, c3m4_push_list_194_4dfa00, "56 8b 74 24 08 83 be b0 01 00 00 07");

// wie oben, Liste ab +0x16c (höchstens 9), Zähler +0x190
// FUNCTION: STTA 0x4dfa40
int __cdecl c3m4_push_list_16c_4dfa40(void* p, int v) { return push_list(p, 0x190, 0x16c, 9, str_4d(0x578f58), v); }
RE_HOOK(0x4dfa40, c3m4_push_list_16c_4dfa40, "56 8b 74 24 08 83 be 90 01 00 00 09");

// Aufzählungs-Callback: Objekt mit Name (+0x44) "RepDir" in *out ablegen (0), sonst 1
// FUNCTION: STTA 0x4dfb70
int __cdecl find_repdir_4dfb70(int, void* p, int, void** out) {
    if (strcmpi_54e130(reinterpret_cast<const char*>(static_cast<uint8_t*>(p) + 0x44), str_4d(0x578ff4)) == 0) {
        *out = p;
        return 0;
    }
    return 1;
}
RE_HOOK(0x4dfb70, find_repdir_4dfb70, "56 8b 74 24 0c 68 f4 8f 57 00");

// ---- Paket w6_2
namespace {
auto* const w_global_5b7e88_get = re::orig<int __cdecl()>(0x4effd0);
}  // namespace

// Flags &= 0xee7fffff bei der Einheit zu +0x8c und den fünf zu +0x90..+0xa0. Rückgabe: letzte gefundene Einheit.
// FUNCTION: STTA 0x4d1bb0
void* __cdecl clear_unit_flags_ee7fffff_4d1bb0(void* p) {
    void* n = send_11a_49ad60(at(p, 0x8c));
    if (n) at<uint32_t>(n, 0x18) &= 0xee7fffff;
    for (int i = 0; i < 5; ++i) {
        n = send_11a_49ad60(at(p, 0x90 + i * 4));
        if (n) at<uint32_t>(n, 0x18) &= 0xee7fffff;
    }
    return n;
}
RE_HOOK(0x4d1bb0, clear_unit_flags_ee7fffff_4d1bb0, "56 8b 74 24 08 57");

// Nachricht an die vier Einheiten ab +off: (msg, a, 0). Rückgabe wie EAX am Ende (letzte Einheit oder Ergebnis).
int send_to_units(void* p, int off, int count, int msg, int a) {
    int r = 0;
    for (int i = 0; i < count; ++i) {
        void* n = send_11a_49ad60(at(p, off + i * 4));
        r = reinterpret_cast<int>(n);
        if (n) r = input_dispatch(at(n, 0xcc), msg, a, 0);
    }
    return r;
}

// FUNCTION: STTA 0x4d1dc0
int __cdecl c1m7_protect_escorts_4d1dc0(void* p) {
    bt_log(str_4d(0x575798));
    return send_to_units(p, 0xa8, 4, 0x423, 1);
}
RE_HOOK(0x4d1dc0, c1m7_protect_escorts_4d1dc0, "56 57 68 98 57 57 00");

// FUNCTION: STTA 0x4d2900
int __cdecl c1m7_send_zim_to_exit_4d2900(void* p) {
    bt_log(str_4d(0x575964));
    at<uint32_t>(p, 0) |= 0x10000;
    void* n = send_11a_49ad60(at(p, 0x8c));
    if (!n) return 0;
    return input_dispatch(at(n, 0xcc), 0x266, 0x574bf8, 0);
}
RE_HOOK(0x4d2900, c1m7_send_zim_to_exit_4d2900, "68 64 59 57 00 e8 f6 f4 05 00");

// FUNCTION: STTA 0x4d34a0
int __cdecl c1m7_escorts_non_passive_4d34a0(void* p) {
    bt_log(str_4d(0x575acc));
    return send_to_units(p, 0xa8, 4, 0x260, 0);
}
RE_HOOK(0x4d34a0, c1m7_escorts_non_passive_4d34a0, "56 57 68 cc 5a 57 00");

// Stimmt v mit +0x74 überein: Nachricht 0x924 (2, 0) an global 0x5b7e88, +0x74 = 0, +0x6c = 1. Sonst +0x18 = +0x1c,
// +0x24 und +0x64 löschen, +0x28 aus der Tabelle bei 0x575c08 (Index +0x1c).
// FUNCTION: STTA 0x4d4b70
int __cdecl mission_state_reset_4d4b70(int unused, void* p, int v) {
    if (v == at(p, 0x74)) {
        const int r = input_dispatch(w_global_5b7e88_get(), 0x924, 2, 0);
        at(p, 0x74) = 0;
        at(p, 0x6c) = 1;
        return r;
    }
    const int k = at(p, 0x1c);
    at(p, 0x24) = 0;
    at(p, 0x64) = 0;
    at(p, 0x18) = k;
    at(p, 0x28) = reinterpret_cast<const int*>(0x575c08)[k];
    return k;
}
RE_HOOK(0x4d4b70, mission_state_reset_4d4b70, "8b 44 24 0c 56 8b 74 24 0c");

// Nachricht 0x262 (v, 0) an die sieben Einheiten ab +0x120.
// FUNCTION: STTA 0x4dabc0
int __cdecl units7_dispatch_262_4dabc0(void* p, int v) { return send_to_units(p, 0x120, 7, 0x262, v); }
RE_HOOK(0x4dabc0, units7_dispatch_262_4dabc0, "8b 44 24 04 53 56 57 8b 7c 24 14");

// Einheit idx (< 3) aus der Tabelle ab off: Nachrichten 0x344 und 0x342. Rückgabe wie EAX am Ende.
int unit_slot_stop(void* p, uint32_t idx, int off) {
    if (idx >= 3) return static_cast<int>(idx);
    const int id = at(p, off + idx * 4);
    if (!id) return 0;
    void* n = send_11a_49ad60(id);
    if (!n) return 0;
    input_dispatch(at(n, 0xcc), 0x344, 0, 0);
    return input_dispatch(at(n, 0xcc), 0x342, 0, 0);
}

// FUNCTION: STTA 0x4dca70
int __cdecl unit_slot_stop_14c_4dca70(void* p, uint32_t idx) { return unit_slot_stop(p, idx, 0x14c); }
RE_HOOK(0x4dca70, unit_slot_stop_14c_4dca70, "8b 44 24 08 56 83 f8 03");

// FUNCTION: STTA 0x4dcad0
int __cdecl unit_slot_stop_158_4dcad0(void* p, uint32_t idx) { return unit_slot_stop(p, idx, 0x158); }
RE_HOOK(0x4dcad0, unit_slot_stop_158_4dcad0, "8b 44 24 08 56 83 f8 03");

// Bei mode == 1: Einheit +0x140 bekommt 0x226 (0, 0) und 0x41c (0xc0000, 0).
// FUNCTION: STTA 0x4de710
int __cdecl unit_dispatch_226_41c_4de710(void* p, int mode) {
    if (mode != 1) return mode;
    void* n = send_11a_49ad60(at(p, 0x140));
    if (!n) return 0;
    input_dispatch(at(n, 0xcc), 0x226, 0, 0);
    return input_dispatch(at(n, 0xcc), 0x41c, 0xc0000, 0);
}
RE_HOOK(0x4de710, unit_dispatch_226_41c_4de710, "8b 44 24 08 56 83 f8 01");

// Index i < p+0x308 mit Tabelle(+0x250)[i] == a und Tabelle(+0x2bc)[i] == b, sonst -1.
// FUNCTION: STTA 0x4dfbe0
int __cdecl find_pair_index_4dfbe0(void* p, int a, int b) {
    const uint32_t n = at<uint32_t>(p, 0x308);
    for (uint32_t i = 0; i < n; ++i)
        if (at(p, 0x250 + i * 4) == a) return at(p, 0x2bc + i * 4) == b ? static_cast<int>(i) : -1;
    return -1;
}
RE_HOOK(0x4dfbe0, find_pair_index_4dfbe0, "56 8b 74 24 08 33 c0 57");
