// Nachbauten aus dem Adressbereich 0x4d0000 bis 0x4dffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
auto* const input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const bt_log = re::orig<int __cdecl(const char*, ...)>(0x531e00);

int in_table(void* p, int offset, int count, int value) {
    for (int i = 0; i < count; ++i)
        if (at(p, offset + i * 4) == value) return 1;
    return 0;
}
}  // namespace

// FUNCTION: STTA 0x4d0cd0
int __cdecl send_12b_callback_4d0cd0(int arg) {
    return input_dispatch(global_5b7ec4_get(), 0x12b, 0x4d0cf0, arg);
}
RE_HOOK(0x4d0cd0, send_12b_callback_4d0cd0, "8b 44 24 04 50 68 f0 0c 4d 00");

// FUNCTION: STTA 0x4d35f0
int __cdecl in_table_a8_4d35f0(void* p, int value) {
    return in_table(p, 0xa8, 4, value);
}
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
int __cdecl in_table_100_4da820(void* p, int value) {
    return in_table(p, 0x100, 5, value);
}
RE_HOOK(0x4da820, in_table_100_4da820, "8b 4c 24 04 8b 54 24 08 33 c0");

// FUNCTION: STTA 0x4da850
int __cdecl in_table_120_4da850(void* p, int value) {
    return in_table(p, 0x120, 7, value);
}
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
auto* const strcmpi_crt = re::orig<int __cdecl(const char*, const char*)>(0x54e130);

const char* str_4d(uint32_t addr) {
    return reinterpret_cast<const char*>(addr);
}

// Sucht das Objekt zu id, loggt s und schickt ihm Nachricht 0x25b (Argumente a, 0). Rückgabe wie EAX.
int psi_switch(const char* s, void* p, int a) {
    void* r = send_11a_49ad60(at(p, 0xf0));
    if (!r) return 0;
    bt_log(s);
    return input_dispatch(at(r, 0xcc), 0x25b, a, 0);
}

// Hängt v an die Liste ab base_off an, Zähler bei cnt_off, Grenze max (Logzeile s bei Überlauf). Rückgabe: neuer
// Zähler.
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
int __cdecl c3m3_cheng_activates_psi_4db0e0(void* p) {
    return psi_switch(str_4d(0x577d14), p, 1);
}
RE_HOOK(0x4db0e0, c3m3_cheng_activates_psi_4db0e0, "8b 44 24 04 56 8b 88 f0 00 00 00");

// FUNCTION: STTA 0x4db120
int __cdecl c3m3_cheng_deactivates_psi_4db120(void* p) {
    return psi_switch(str_4d(0x577d44), p, 0);
}
RE_HOOK(0x4db120, c3m3_cheng_deactivates_psi_4db120, "8b 44 24 04 56 8b 88 f0 00 00 00");

// Nachricht 0x227 (Zeiger auf +0x144, Wert +0x164) an das Objekt zur id in +0x140. Rückgabe wie EAX.
// FUNCTION: STTA 0x4df480
int __cdecl send_227_to_object_4df480(void* p) {
    void* r = send_11a_49ad60(at(p, 0x140));
    if (!r) return 0;
    return input_dispatch(at(r, 0xcc), 0x227, reinterpret_cast<int>(static_cast<uint8_t*>(p) + 0x144), at(p, 0x164));
}
RE_HOOK(0x4df480, send_227_to_object_4df480, "56 8b 74 24 08 8b 86 40 01 00 00");

// Nachricht 0x272 (0, 1) an das Objekt zur id, danach Bits 0x600000 in +0x18 löschen. Rückgabe wie EAX: neue Flags oder
// 0.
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
int __cdecl c3m4_push_list_194_4dfa00(void* p, int v) {
    return push_list(p, 0x1b0, 0x194, 7, str_4d(0x578f24), v);
}
RE_HOOK(0x4dfa00, c3m4_push_list_194_4dfa00, "56 8b 74 24 08 83 be b0 01 00 00 07");

// wie oben, Liste ab +0x16c (höchstens 9), Zähler +0x190
// FUNCTION: STTA 0x4dfa40
int __cdecl c3m4_push_list_16c_4dfa40(void* p, int v) {
    return push_list(p, 0x190, 0x16c, 9, str_4d(0x578f58), v);
}
RE_HOOK(0x4dfa40, c3m4_push_list_16c_4dfa40, "56 8b 74 24 08 83 be 90 01 00 00 09");

// Aufzählungs-Callback: Objekt mit Name (+0x44) "RepDir" in *out ablegen (0), sonst 1
// FUNCTION: STTA 0x4dfb70
int __cdecl find_repdir_4dfb70(int, void* p, int, void** out) {
    if (strcmpi_crt(reinterpret_cast<const char*>(static_cast<uint8_t*>(p) + 0x44), str_4d(0x578ff4)) == 0) {
        *out = p;
        return 0;
    }
    return 1;
}
RE_HOOK(0x4dfb70, find_repdir_4dfb70, "56 8b 74 24 0c 68 f4 8f 57 00");

// ---- Paket w6_2
namespace {
auto* const global_5b7e88_get = re::orig<int __cdecl()>(0x4effd0);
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
        const int r = input_dispatch(global_5b7e88_get(), 0x924, 2, 0);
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
int __cdecl units7_dispatch_262_4dabc0(void* p, int v) {
    return send_to_units(p, 0x120, 7, 0x262, v);
}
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
int __cdecl unit_slot_stop_14c_4dca70(void* p, uint32_t idx) {
    return unit_slot_stop(p, idx, 0x14c);
}
RE_HOOK(0x4dca70, unit_slot_stop_14c_4dca70, "8b 44 24 08 56 83 f8 03");

// FUNCTION: STTA 0x4dcad0
int __cdecl unit_slot_stop_158_4dcad0(void* p, uint32_t idx) {
    return unit_slot_stop(p, idx, 0x158);
}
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

// ---- Paket w7_2
namespace {
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const global_5b8374_addr = re::orig<uint32_t* __cdecl()>(0x4f18a0);

// bt_log(s), dann Nachricht code (a, 0) an die Einheit zu +0x8c und die fünf zu +0x90.. (Sigma 5).
// Rückgabe wie EAX: Ergebnis der Nachricht an die letzte Einheit, 0 wenn sie fehlt.
int sigma5_send(const char* s, void* p, int code, int a) {
    bt_log(s);
    if (void* r = send_11a_49ad60(at(p, 0x8c))) input_dispatch(at(r, 0xcc), code, a, 0);
    int ret = 0;
    for (int i = 0; i < 5; ++i) {
        void* r = send_11a_49ad60(at(p, 0x90 + i * 4));
        ret = r ? input_dispatch(at(r, 0xcc), code, a, 0) : 0;
    }
    return ret;
}

// Nachricht 0x1c13 (a, Objekt) an das Unterobjekt +0xc8 der drei Objekte +0x50, +0x5c, +0x68. Rückgabe wie EAX.
int notify_three_1c13(void* p, int a) {
    int ret = 0;
    for (int off = 0x50; off <= 0x68; off += 0xc) {
        void* o = at<void*>(p, off);
        ret = reinterpret_cast<int>(o);
        if (o && at<void*>(o, 0xc8))
            ret = input_dispatch(at(at<void*>(o, 0xc8), 0xcc), 0x1c13, a, reinterpret_cast<int>(o));
    }
    return ret;
}

// Trägt id in das erste freie Feld (0) des Arrays ab arr_off (Anzahl bei cnt_off) ein und schickt dem Objekt zu id
// Nachricht code mit (Wert aus val_off + Index*4) + 0x10. Rückgabe wie EAX.
int assign_slot(void* p, int id, int cnt_off, int arr_off, int val_off, int code) {
    void* r = send_11a_49ad60(id);
    if (!r) return 0;
    const uint32_t n = at<uint32_t>(p, cnt_off);
    if (n == 0) return reinterpret_cast<int>(r);
    uint32_t i = 0;
    while (at(p, arr_off + i * 4) != 0) {
        if (++i >= n) return reinterpret_cast<int>(r);
    }
    at(p, arr_off + i * 4) = id;
    return input_dispatch(at(r, 0xcc), code, at(p, val_off + i * 4) + 0x10, 0);
}

// Einheit idx (< 3) aus dem Array ab arr_off: wenn 0x21c (0, 0) 0 liefert, count-mal Nachricht 0x341 (val, 0).
// Rückgabe wie EAX.
int repeat_341(void* p, uint32_t idx, int count, int val, int arr_off) {
    if (idx >= 3) return static_cast<int>(idx);
    const int e = at(p, arr_off + idx * 4);
    if (!e) return 0;
    void* r = send_11a_49ad60(e);
    if (!r) return 0;
    int res = input_dispatch(at(r, 0xcc), 0x21c, 0, 0);
    if (res != 0) return res;
    for (uint32_t n = static_cast<uint32_t>(count); n != 0; --n) res = input_dispatch(at(r, 0xcc), 0x341, val, 0);
    return res;
}
}  // namespace

// C1M7 "Protect Sigma 5": Nachricht 0x423 (1) an Sigma 5. Rückgabe wie EAX.
// FUNCTION: STTA 0x4d1d40
int __cdecl c1m7_protect_sigma5_4d1d40(void* p) {
    return sigma5_send(str_4d(0x575780), p, 0x423, 1);
}
RE_HOOK(0x4d1d40, c1m7_protect_sigma5_4d1d40, "56 57 68 80 57 57 00");

// C1M7 "Make Sigma5 non-passive": Nachricht 0x260 (0) an Sigma 5. Rückgabe wie EAX.
// FUNCTION: STTA 0x4d33e0
int __cdecl c1m7_make_sigma5_non_passive_4d33e0(void* p) {
    return sigma5_send(str_4d(0x575aac), p, 0x260, 0);
}
RE_HOOK(0x4d33e0, c1m7_make_sigma5_non_passive_4d33e0, "56 57 68 ac 5a 57 00");

// C3M1 "Activating Zombies": Hat p den Typ (+0x1c) 0x87 bis 0x8a, Nachrichten 0x225 (0) und 0x228 (1), Flags +0x18 |=
// 0x10600000 und q+0x194 erhöhen. Rückgabe immer 1.
// FUNCTION: STTA 0x4d4c90
int __cdecl c3m1_activate_zombies_4d4c90(void* p, void* q) {
    const uint32_t t = at<uint32_t>(p, 0x1c);
    if (t >= 0x87 && t <= 0x8a) {
        input_dispatch(at(p, 0xcc), 0x225, 0, 0);
        input_dispatch(at(p, 0xcc), 0x228, 1, 0);
        at<uint32_t>(p, 0x18) |= 0x10600000;
        bt_log(str_4d(0x575d2c));
        at(q, 0x194) = at(q, 0x194) + 1;
    }
    return 1;
}
RE_HOOK(0x4d4c90, c3m1_activate_zombies_4d4c90, "56 8b 74 24 08 8b 46 1c");

// Sind in +4 die Bits 4, 8 und 0x10 gesetzt: Nachricht 0x1c13 (1, Objekt) an die Objekte +0x50, +0x5c, +0x68.
// Rückgabe wie EAX.
// FUNCTION: STTA 0x4d6b00
int __cdecl notify_three_on_4d6b00(void* p) {
    const uint32_t f = at<uint32_t>(p, 4);
    if ((f & 4) && (f & 8) && (f & 0x10)) return notify_three_1c13(p, 1);
    return static_cast<int>(f);
}
RE_HOOK(0x4d6b00, notify_three_on_4d6b00, "56 8b 74 24 08 8b 46 04 a8 04");

// Wie 4d6b00 ohne Bedingung, Wert 0.
// FUNCTION: STTA 0x4d6ba0
int __cdecl notify_three_off_4d6ba0(void* p) {
    return notify_three_1c13(p, 0);
}
RE_HOOK(0x4d6ba0, notify_three_off_4d6ba0, "56 8b 74 24 08 8b 46 50 85 c0");

// Setzt Bit 0x20 in p+4, wenn in der Computer-Liste (global_5b7ec4, 0x124) keine Einheit mit Flag 0x400000 und Typ
// ungleich 0xf/0x13 (bei Flag 0x20000) bzw. Typ 0x21 (sonst) vorkommt. Rückgabe wie EAX: gefundene Einheit,
// sonst p, bei fehlender Liste 0.
// FUNCTION: STTA 0x4d6fa0
void* __cdecl set_flag20_if_no_blocker_4d6fa0(void* p) {
    const int q = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);
    if (!q) return nullptr;
    void* l = reinterpret_cast<uint8_t*>(q) + 0xc;
    for (void* n = list_first(l); n; n = list_next(l, n)) {
        const uint32_t f = at<uint32_t>(n, 0x18);
        const int t = at(n, 0x1c);
        if (f & 0x20000) {
            if ((f & 0x400000) && t != 0xf && t != 0x13) return n;
        } else if (t == 0x21 && (f & 0x400000)) {
            return n;
        }
    }
    at<uint32_t>(p, 4) |= 0x20;
    return p;
}
RE_HOOK(0x4d6fa0, set_flag20_if_no_blocker_4d6fa0, "56 6a 00 68 7c 10 56 00");

// C3M3 "Special unit Cheng": Hat p Flag 0x10000 und Typ 0x84, merkt q+0xf0 = p+0x10 und schickt 0x225 (1), 0x41c
// (0xc0000), 0x226 (1). Bei Typ 0x16 ohne Flag wird q+0x148 erhöht. Rückgabe immer 1.
// FUNCTION: STTA 0x4da4a0
int __cdecl c3m3_special_unit_cheng_4da4a0(void* p, void* q) {
    if (at<uint32_t>(p, 0x18) & 0x10000) {
        if (at(p, 0x1c) == 0x84) {
            bt_log(str_4d(0x5779c4));
            at(q, 0xf0) = at(p, 0x10);
            input_dispatch(at(p, 0xcc), 0x225, 1, 0);
            input_dispatch(at(p, 0xcc), 0x41c, 0xc0000, 0);
            input_dispatch(at(p, 0xcc), 0x226, 1, 0);
        }
    } else if (at(p, 0x1c) == 0x16) {
        at(q, 0x148) = at(q, 0x148) + 1;
    }
    return 1;
}
RE_HOOK(0x4da4a0, c3m3_special_unit_cheng_4da4a0, "56 8b 74 24 08 f7 46 18 00 00 01 00");

// C3M3 "Enable students": bei den sieben Studenten (+0x120..) Flags &= 0xef9fffff, Nachrichten 0x225 (0) und 0x228 (1).
// Rückgabe wie EAX: Ergebnis für den letzten Studenten, 0 wenn er fehlt.
// FUNCTION: STTA 0x4dab40
int __cdecl c3m3_enable_students_4dab40(void* p) {
    bt_log(str_4d(0x577aa0));
    int ret = 0;
    for (int i = 0; i < 7; ++i) {
        void* r = send_11a_49ad60(at(p, 0x120 + i * 4));
        ret = 0;
        if (r) {
            at<uint32_t>(r, 0x18) &= 0xef9fffff;
            input_dispatch(at(r, 0xcc), 0x225, 0, 0);
            ret = input_dispatch(at(r, 0xcc), 0x228, 1, 0);
        }
    }
    return ret;
}
RE_HOOK(0x4dab40, c3m3_enable_students_4dab40, "55 56 57 68 a0 7a 57 00");

// C3M3 "Send technicians to retrieve": bei den fünf Technikern (+0x100..), wenn p+0x1d0 gesetzt ist: +0xbc = 5.0f,
// Nachricht 0x20 (5) an +0xc8 und 0x266 (p[0x1d0] + 0x10) an +0xcc. Rückgabe immer 0.
// FUNCTION: STTA 0x4dac70
int __cdecl c3m3_send_technicians_4dac70(void* p) {
    bt_log(str_4d(0x577ad8));
    if (at(p, 0x1d0) == 0) return 0;
    for (int i = 0; i < 5; ++i) {
        void* r = send_11a_49ad60(at(p, 0x100 + i * 4));
        if (r) {
            at<uint32_t>(r, 0xbc) = 0x40a00000;
            input_dispatch(at(r, 0xc8), 0x20, 5, 0);
            input_dispatch(at(r, 0xcc), 0x266, at(p, 0x1d0) + 0x10, 0);
        }
    }
    return 0;
}
RE_HOOK(0x4dac70, c3m3_send_technicians_4dac70, "57 68 d8 7a 57 00");

// C3M3 "Send student %d to truck": nimmt den letzten Studenten (Zähler +0x144, Ids ab +0x120), setzt Flag 0x200000 und
// schickt 0x266 (p+0x1e0). Rückgabe wie EAX: Ergebnis der Nachricht, sonst 0.
// FUNCTION: STTA 0x4dad00
int __cdecl c3m3_send_student_to_truck_4dad00(void* p) {
    if (at<uint32_t>(p, 0x144) == 0) return 0;
    bt_log(str_4d(0x577b04), at(p, 0x144));
    const int n = at(p, 0x144) - 1;
    at(p, 0x144) = n;
    void* r = send_11a_49ad60(at(p, 0x120 + n * 4));
    if (!r) return 0;
    at<uint32_t>(r, 0x18) |= 0x200000;
    return input_dispatch(at(r, 0xcc), 0x266, reinterpret_cast<int>(static_cast<uint8_t*>(p) + 0x1e0), 0);
}
RE_HOOK(0x4dad00, c3m3_send_student_to_truck_4dad00, "56 8b 74 24 08 8b 86 44 01 00 00");

// Wiederholt Nachricht 0x341 (val) count-mal an die Einheit idx (< 3) aus dem Array ab +0x14c.
// FUNCTION: STTA 0x4dcb30
int __cdecl repeat_341_arr14c_4dcb30(void* p, uint32_t idx, int count, int val) {
    return repeat_341(p, idx, count, val, 0x14c);
}
RE_HOOK(0x4dcb30, repeat_341_arr14c_4dcb30, "8b 44 24 08 56 83 f8 03 57");

// Wie 4dcb30 mit dem Array ab +0x158.
// FUNCTION: STTA 0x4dcba0
int __cdecl repeat_341_arr158_4dcba0(void* p, uint32_t idx, int count, int val) {
    return repeat_341(p, idx, count, val, 0x158);
}
RE_HOOK(0x4dcba0, repeat_341_arr158_4dcba0, "8b 44 24 08 56 83 f8 03 57");

// Trägt die Einheit id in den ersten freien Platz des Arrays ab +0x294 (Anzahl +0x304) ein und schickt ihr 0x266.
// FUNCTION: STTA 0x4df690
int __cdecl assign_slot_294_4df690(void* p, int id) {
    return assign_slot(p, id, 0x304, 0x294, 0x228, 0x266);
}
RE_HOOK(0x4df690, assign_slot_294_4df690, "53 8b 5c 24 0c 56 57 53");

// Wie 4df690 mit Array +0x2bc (Anzahl +0x308, Werte +0x250).
// FUNCTION: STTA 0x4df700
int __cdecl assign_slot_2bc_4df700(void* p, int id) {
    return assign_slot(p, id, 0x308, 0x2bc, 0x250, 0x266);
}
RE_HOOK(0x4df700, assign_slot_2bc_4df700, "53 8b 5c 24 0c 56 57 53");

// Wie 4df690 mit Array +0x2e8 (Anzahl +0x310, Werte +0x27c), Nachricht 0x26e.
// FUNCTION: STTA 0x4df770
int __cdecl assign_slot_2e8_4df770(void* p, int id) {
    return assign_slot(p, id, 0x310, 0x2e8, 0x27c, 0x26e);
}
RE_HOOK(0x4df770, assign_slot_2e8_4df770, "53 8b 5c 24 0c 56 57 53");

// C3M4 "Consort bug holes": Nimmt die ersten Einträge vom Typ 5 aus der Tabelle global_5b8374 (Einträge zu 12 Byte ab
// +0x28) in die Liste ab +0x1d8 (Zähler +0x1e4, höchstens 3), schickt jeder Einheit 0x352 (Callback 0x4e0550).
// Rückgabe wie EAX: Ergebnis von bt_log.
// FUNCTION: STTA 0x4dfc30
int __cdecl c3m4_consort_bug_holes_4dfc30(void* p) {
    uint32_t* t = global_5b8374_addr();
    if (t && *t > 0) {
        uint32_t* e = t + 10;
        for (uint32_t i = 0; i < *t; ++i, e += 3) {
            if (e[1] == 5) {
                at(p, 0x1d8 + at(p, 0x1e4) * 4) = static_cast<int>(e[0]);
                at(p, 0x1e4) = at(p, 0x1e4) + 1;
                if (void* r = send_11a_49ad60(static_cast<int>(e[0]))) input_dispatch(at(r, 0xcc), 0x352, 0x4e0550, 0);
                if (at<uint32_t>(p, 0x1e4) >= 3) break;
            }
        }
    }
    return bt_log(str_4d(0x578ffc), at(p, 0x1e4));
}
RE_HOOK(0x4dfc30, c3m4_consort_bug_holes_4dfc30, "53 55 56 57 e8 67 1c 01 00");

// Zählt in der Computer-Liste (0x124) die Einheiten vom Typ 0x12, deren Nachricht 0x21c (0, 0) 0 liefert.
// FUNCTION: STTA 0x4dfeb0
int __cdecl count_computer_units_12_4dfeb0() {
    int count = 0;
    const int q = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);
    if (!q) return 0;
    void* l = reinterpret_cast<uint8_t*>(q) + 0xc;
    for (void* n = list_first(l); n; n = list_next(l, n))
        if (at(n, 0x1c) == 0x12 && input_dispatch(at(n, 0xcc), 0x21c, 0, 0) == 0) ++count;
    return count;
}
RE_HOOK(0x4dfeb0, count_computer_units_12_4dfeb0, "53 56 33 db 57 53 68 7c 10 56 00");

// ---- Paket w8_6
namespace {
auto* const list_foreach_named_488170 = re::orig<int __cdecl(int, const char*, int, int)>(0x488170);
auto* const list_foreach_others_48d950 = re::orig<int __cdecl(int, void*, int, int)>(0x48d950);
auto* const list_set_flag1_5b7edc_494a90 = re::orig<int __cdecl(int)>(0x494a90);
auto* const list_clear_flag1_5b7edc_494ad0 = re::orig<int __cdecl(int)>(0x494ad0);
auto* const send_b1e_via_5b7efc_4f9db0 = re::orig<int __cdecl()>(0x4f9db0);
auto* const table_entry_by_name_51bb70 = re::orig<char* __cdecl(uint8_t*, const char*)>(0x51bb70);
auto* const global_5b7f18_get = re::orig<int __cdecl()>(0x4f0090);
auto* const vec3_dist_sq_53c960 = re::orig<double __cdecl(const float*, const float*)>(0x53c960);
auto* const send_122_49ab00 = re::orig<uint8_t* __cdecl()>(0x49ab00);
auto* const field30_exchangef_51cbf0 = re::orig<float __cdecl(void*, int)>(0x51cbf0);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
int& g_node_5d20fc = re::global<int>(0x5d20fc);
const float& g_volume_min = re::global<const float>(0x55c324);
const float& x7_const_55c308 = re::global<const float>(0x55c308);
const float& const_55c384 = re::global<const float>(0x55c384);
const float& const_55c8b0 = re::global<const float>(0x55c8b0);
const float& const_55c8d8 = re::global<const float>(0x55c8d8);

// Callback-Adressen im Original (Objektliste durchlaufen)
const int cb_4d3200 = 0x4d3200;
const int cb_4d3310 = 0x4d3310;
const int cb_4c79c0 = 0x4c79c0;
}  // namespace

// Missionsschritt C1M7 "Find Drip Nodes": Callback 0x4d3200 für Einträge namens (0x575a3c) mit param. Rückgabe wie EAX.
// FUNCTION: STTA 0x4d31d0
int __cdecl c1m7_find_drip_nodes_4d31d0(int param) {
    bt_log(str_4d(0x575a44));
    return list_foreach_named_488170(g_node_5d20fc, str_4d(0x575a3c), cb_4d3200, param);
}
RE_HOOK(0x4d31d0, c1m7_find_drip_nodes_4d31d0, "68 44 5a 57 00 e8 26 ec 05 00");

// Setzt Bit 0 an den acht Listeneinträgen ab +0x98 (ungleich -1). Rückgabe: letzter Wert in EAX.
// FUNCTION: STTA 0x4de770
int __cdecl list_set_flag1_slots_98_4de770(void* p) {
    int r = 0;
    for (int i = 0; i < 8; ++i) {
        r = at(p, 0x98 + i * 4);
        if (r != -1) r = list_set_flag1_5b7edc_494a90(r);
    }
    return r;
}
RE_HOOK(0x4de770, list_set_flag1_slots_98_4de770, "8b 44 24 04 56 57 bf 08 00 00 00");

// wie 0x4de770, löscht Bit 0
// FUNCTION: STTA 0x4de7a0
int __cdecl list_clear_flag1_slots_98_4de7a0(void* p) {
    int r = 0;
    for (int i = 0; i < 8; ++i) {
        r = at(p, 0x98 + i * 4);
        if (r != -1) r = list_clear_flag1_5b7edc_494ad0(r);
    }
    return r;
}
RE_HOOK(0x4de7a0, list_clear_flag1_slots_98_4de7a0, "8b 44 24 04 56 57 bf 08 00 00 00");

// Abstand^2 zwischen global_5b7f18+0x18 und dem Vektor bei 0x574ab8 höchstens Schwelle (NaN zählt als wahr, wie im
// Original)
// FUNCTION: STTA 0x4d3360
int __cdecl near_574ab8_4d3360() {
    const int h = global_5b7f18_get();
    const float d = static_cast<float>(
        vec3_dist_sq_53c960(reinterpret_cast<const float*>(h + 0x18), reinterpret_cast<const float*>(0x574ab8)));
    return !(d > const_55c8b0) ? 1 : 0;
}
RE_HOOK(0x4d3360, near_574ab8_4d3360, "68 b8 4a 57 00 e8 26 cd 01 00");

// Missionsschritt C3M3 "Set retrieval zone ability"
// FUNCTION: STTA 0x4da7e0
int __cdecl c3m3_set_retrieval_zone_ability_4da7e0(void* p, int v) {
    if (!p) return 0;
    bt_log(str_4d(0x577a2c), reinterpret_cast<uint8_t*>(p) + 0x44, v);
    return list_foreach_others_48d950(g_node_5d20fc, p, cb_4c79c0, reinterpret_cast<int>(&v));
}
RE_HOOK(0x4da7e0, c3m3_set_retrieval_zone_ability_4da7e0, "56 8b 74 24 08 85 f6 74 2c");

// FUNCTION: STTA 0x4de650
int __cdecl c3m4_set_retrieval_zone_ability_4de650(void* p, int v) {
    if (!p) return 0;
    bt_log(str_4d(0x578a9c), reinterpret_cast<uint8_t*>(p) + 0x44, v);
    return list_foreach_others_48d950(g_node_5d20fc, p, cb_4c79c0, reinterpret_cast<int>(&v));
}
RE_HOOK(0x4de650, c3m4_set_retrieval_zone_ability_4de650, "56 8b 74 24 08 85 f6 74 2c");

// Missionsschritt C1M7 "Enabling/Disabling Wall links"
// FUNCTION: STTA 0x4d32d0
int __cdecl c1m7_wall_links_4d32d0(int enable) {
    bt_log(str_4d(0x575a7c), enable ? str_4d(0x575aa0) : str_4d(0x575a94));
    return list_foreach_named_488170(g_node_5d20fc, str_4d(0x575a74), cb_4d3310, reinterpret_cast<int>(&enable));
}
RE_HOOK(0x4d32d0, c1m7_wall_links_4d32d0, "8b 44 24 04 85 c0 b8 a0 5a 57 00");

// Truck-Eintrag (Tabelle zu +0x1c+i*4, i = 9 oder 10) freigeben: +0x90 = 0, Bits 0..2 in +0x40 löschen. Rückgabe wie
// EAX (Eintrag oder 0).
// FUNCTION: STTA 0x4dc160
void* __cdecl c3m3_truck_release_4dc160(void* p) {
    int i;
    if (at(p, 0x6c))
        i = 9;
    else if (at(p, 0x70))
        i = 10;
    else
        return nullptr;
    if (!send_11a_49ad60(at(p, 0xf4))) return nullptr;
    char* t = table_entry_by_name_51bb70(at<uint8_t*>(p, 0x1c + i * 4), str_4d(0x578000));
    if (!t) return nullptr;
    at(t, 0x90) = 0;
    at<uint32_t>(t, 0x40) &= 0xfffffff8;
    return t;
}
RE_HOOK(0x4dc160, c3m3_truck_release_4dc160, "56 8b 74 24 08 57 8b 46 6c");

// Missionsschritt C3M3 "Halt mission"
// FUNCTION: STTA 0x4dc070
int __cdecl c3m3_halt_mission_4dc070(void* p) {
    int r = bt_log(str_4d(0x577fec));
    if (at<uint8_t>(p, 0xc) & 2) {
        at(p, 0xbc) = at(p, 0xa0);
        send_b1e_via_5b7efc_4f9db0();
        r = bt_log(str_4d(0x577fc4), static_cast<double>(at<float>(p, 0xbc)));
    }
    at(p, 0xb8) = at(p, 0x9c);
    at(p, 0xc8) = at(p, 0xc4);
    at(p, 0xc4) = 8;
    return r;
}
RE_HOOK(0x4dc070, c3m3_halt_mission_4dc070, "56 68 ec 7f 57 00 e8 85 5d 05 00");

// Für vier Einheiten ab +0x1c8: Nachricht 0x332 mit 1, wenn Abstand^2 zu (0x5781c0) höchstens Schwelle (NaN: 1), sonst
// 0.
// FUNCTION: STTA 0x4dedd0
int __cdecl send_332_by_distance_4dedd0(void* p) {
    int rv = 0;
    for (int i = 0; i < 4; ++i) {
        rv = 0;
        const int id = at(p, 0x1c8 + i * 4);
        if (!id) continue;
        void* r = send_11a_49ad60(id);
        if (!r) continue;
        const float d = static_cast<float>(vec3_dist_sq_53c960(
            reinterpret_cast<const float*>(static_cast<uint8_t*>(r) + 0x20), reinterpret_cast<const float*>(0x5781c0)));
        rv = input_dispatch(at(r, 0xcc), 0x332, !(d > const_55c8d8) ? 1 : 0, 0);
    }
    return rv;
}
RE_HOOK(0x4dedd0, send_332_by_distance_4dedd0, "8b 44 24 04 53 56 57 8d b8 c8 01 00 00");

// Truck-Eintrag zu Slot i: +0x90 = Einheit, Bits 0..1 in +0x40 = 4. Rückgabe wie EAX (Eintrag oder 0).
// FUNCTION: STTA 0x4dc0e0
void* __cdecl c3m3_truck_attach_4dc0e0(void* p, int i) {
    if (!at(p, 0x48 + i * 4)) return nullptr;
    void* r = send_11a_49ad60(at(p, 0xf4));
    if (!r) return nullptr;
    input_dispatch(at(r, 0xcc), 0x225, 0, 0);
    input_dispatch(at(r, 0xcc), 0x228, 1, 0);
    char* t = table_entry_by_name_51bb70(at<uint8_t*>(p, 0x1c + i * 4), str_4d(0x578000));
    if (!t) return nullptr;
    at(t, 0x90) = reinterpret_cast<int>(r);
    at<uint32_t>(t, 0x40) = (at<uint32_t>(t, 0x40) & 0xfffffffc) | 4;
    return t;
}
RE_HOOK(0x4dc0e0, c3m3_truck_attach_4dc0e0, "53 8b 5c 24 0c 56 57 8b 7c 24 10");

// Missionsschritt C1M7 "Enable escorts"
// FUNCTION: STTA 0x4d2180
int __cdecl c1m7_enable_escorts_4d2180(void* p) {
    bt_log(str_4d(0x5758a8));
    int rv = 0;
    if (at<uint32_t>(p, 0xb8) == 0) return 0;
    uint32_t i = 0;
    do {
        void* r = send_11a_49ad60(at(p, 0xa8 + i * 4));
        rv = 0;
        if (r) {
            at<uint32_t>(r, 0x18) = (at<uint32_t>(r, 0x18) & 0xefbfffff) | 0x200000;
            input_dispatch(at(r, 0xcc), 0x225, 0, 0);
            input_dispatch(at(r, 0xcc), 0x228, 1, 0);
            rv = input_dispatch(at(r, 0xcc), 0x266, 0x574ab8 + static_cast<int>(i) * 0xc, 0);
        }
        ++i;
    } while (i < at<uint32_t>(p, 0xb8));
    return rv;
}
RE_HOOK(0x4d2180, c1m7_enable_escorts_4d2180, "53 55 68 a8 58 57 00 e8 74 fc 05 00");

// Missionsschritt C3M4 "Set camera crew ability to v": Float +0xbc und Nachricht 0x20 an das Objekt +0x140 und die
// Liste ab +0x144 (Zähler +0x164)
// FUNCTION: STTA 0x4dfdb0
int __cdecl c3m4_set_camera_crew_ability_4dfdb0(void* p, uint32_t v) {
    bt_log(str_4d(0x579034), v);
    void* r = send_11a_49ad60(at(p, 0x140));
    int rv = static_cast<int>(reinterpret_cast<intptr_t>(r));
    if (r) {
        at<float>(r, 0xbc) = static_cast<float>(v);
        rv = input_dispatch(at(r, 0xc8), 0x20, static_cast<int>(v), 0);
    }
    if (at<uint32_t>(p, 0x164) == 0) return rv;
    uint32_t i = 0;
    do {
        r = send_11a_49ad60(at(p, 0x144 + i * 4));
        if (r) {
            at<float>(r, 0xbc) = static_cast<float>(v);
            input_dispatch(at(r, 0xc8), 0x20, static_cast<int>(v), 0);
        }
        rv = static_cast<int>(at<uint32_t>(p, 0x164));
        ++i;
    } while (i < at<uint32_t>(p, 0x164));
    return rv;
}
RE_HOOK(0x4dfdb0, c3m4_set_camera_crew_ability_4dfdb0, "83 ec 08 53 55 56 8b 74 24 1c");

// Blendet den Wert +0x208 (Lautstärke) in Richtung 0.5 (Zustand +0x204 == 1) oder 0 (Zustand 0) und gibt ihn an +0x70
// weiter. Rückgabe im Original nicht belegt (EAX zufällig), daher void.
// FUNCTION: STTA 0x4dc700
void __cdecl fade_field_208_4dc700(void* p) {
    if (!at(p, 0x70)) return;
    const int st = at(p, 0x204);
    if (st == 1) {
        const float v = at<float>(p, 0x208);
        if (!(v >= x7_const_55c308)) {
            const double e = static_cast<double>(frame_seconds_get()) + static_cast<double>(v);
            at<float>(p, 0x208) = static_cast<float>(e);
            if (e > static_cast<double>(x7_const_55c308)) at<float>(p, 0x208) = 0.5f;
            field30_exchangef_51cbf0(at<void*>(p, 0x70), at(p, 0x208));
        }
    } else if (st == 0) {
        const float v = at<float>(p, 0x208);
        if (v > g_volume_min) {
            const double e = static_cast<double>(v) - static_cast<double>(frame_seconds_get());
            at<float>(p, 0x208) = static_cast<float>(e);
            if (!(e >= static_cast<double>(g_volume_min))) at<float>(p, 0x208) = 0.0f;
            field30_exchangef_51cbf0(at<void*>(p, 0x70), at(p, 0x208));
        }
    }
}
RE_HOOK(0x4dc700, fade_field_208_4dc700, "56 8b 74 24 08 8b 46 70");

// Setzt mehrere Felder-Arrays im Block zurück (+0x208.., +0x228.., +0x250.., +0x270.., +0x27c.., +0x294.., +0x2bc..,
// +0x2dc.., +0x2e8.., +0x300..+0x310, +0x314.., +0x334.. (8 mal 6 Wörter), +0x3f4.. (8 mal 1.0, 0, 0)). Rückgabe
// p+0x300 (EAX).
// FUNCTION: STTA 0x4df4c0
void* __cdecl clear_state_arrays_4df4c0(void* p) {
    for (int i = 0; i < 8; ++i) {
        at(p, 0x208 + i * 4) = 0;
        at(p, 0x314 + i * 4) = 0;
        for (int j = 0; j < 6; ++j) at(p, 0x334 + i * 0x18 + j * 4) = 0;
    }
    for (int i = 0; i < 10; ++i) {
        at(p, 0x228 + i * 4) = 0;
        at(p, 0x294 + i * 4) = 0;
    }
    for (int i = 0; i < 8; ++i) {
        at(p, 0x250 + i * 4) = 0;
        at(p, 0x2bc + i * 4) = 0;
        at<float>(p, 0x3f4 + i * 12) = 1.0f;
        at(p, 0x3f8 + i * 12) = 0;
        at(p, 0x3fc + i * 12) = 0;
    }
    for (int i = 0; i < 3; ++i) {
        at(p, 0x270 + i * 4) = 0;
        at(p, 0x2dc + i * 4) = 0;
    }
    for (int i = 0; i < 6; ++i) {
        at(p, 0x27c + i * 4) = 0;
        at(p, 0x2e8 + i * 4) = 0;
    }
    for (int o = 0x300; o <= 0x310; o += 4) at(p, o) = 0;
    return static_cast<uint8_t*>(p) + 0x300;
}
RE_HOOK(0x4df4c0, clear_state_arrays_4df4c0, "8b 54 24 04 53 55 56 8d b2 34 03 00 00");

// Missionsschritt C3M4 "Consort respawn state set/cleared" (state == 1: setzen). Rückgabe wie EAX.
// FUNCTION: STTA 0x4dff80
int __cdecl c3m4_consort_respawn_state_4dff80(void* p, int state) {
    void* r = send_11a_49ad60(at(p, 0x1c4));
    if (!r) return 0;
    if (state == 1) {
        bt_log(str_4d(0x57911c));
        at(p, 0x80) = 0;
        at<uint32_t>(p, 0) |= 0x40000;
        input_dispatch(at(r, 0xcc), 0x260, 1, 0);
        at<float>(r, 0x88) = 1.0f;
        const uint32_t f = at<uint32_t>(r, 0x18) & 0xfebfffff;
        at<uint32_t>(r, 0x18) = f;
        return static_cast<int>(f);
    }
    bt_log(str_4d(0x5790f4));
    at<uint32_t>(p, 0) &= 0xfffbffff;
    input_dispatch(at(r, 0xcc), 0x260, 0, 0);
    at<uint32_t>(r, 0x18) |= 0x1400000;
    void* s = send_122_49ab00();
    uint8_t* t = at<uint8_t*>(s, 0xa0);
    at<float>(r, 0x88) = at<float>(t, 0x48 + at(r, 0x1c) * 0x9c) * x7_const_55c308;
    return reinterpret_cast<int>(t);
}
RE_HOOK(0x4dff80, c3m4_consort_respawn_state_4dff80, "56 57 8b 7c 24 0c 8b 87 c4 01 00 00");

// Missionsschritt C3M3 "Enable truck to take passengers". Rückgabe wie EAX (Bits des dritten Floats oder 0).
// FUNCTION: STTA 0x4dc7d0
int __cdecl c3m3_enable_truck_passengers_4dc7d0(void* p) {
    struct Arg {
        void* id;
        int seven;
        float f;
    } a;
    bt_log(str_4d(0x578054));
    void* r = send_11a_49ad60(at(p, 0xf4));
    if (!r) return 0;
    void* o = send_11a_49ad60(at(p, 0x120));
    a.id = static_cast<uint8_t*>(p) + 0x120;
    a.seven = 7;
    a.f = o ? at<float>(o, 0x2c) * const_55c384 : 2.0f;
    input_dispatch(at(r, 0xcc), 0x1c17, 1, reinterpret_cast<int>(&a));
    uint8_t* d = at<uint8_t*>(r, 0xc4);
    const double s = at<float>(r, 0x2c);
    at<float>(p, 0x1e0) =
        static_cast<float>(static_cast<double>(at<float>(r, 0x20)) - static_cast<double>(at<float>(d, 0x54)) * s);
    at<float>(p, 0x1e4) =
        static_cast<float>(static_cast<double>(at<float>(r, 0x24)) - static_cast<double>(at<float>(d, 0x58)) * s);
    at<float>(p, 0x1e8) =
        static_cast<float>(static_cast<double>(at<float>(r, 0x28)) - static_cast<double>(at<float>(d, 0x5c)) * s);
    return at(p, 0x1e8);
}
RE_HOOK(0x4dc7d0, c3m3_enable_truck_passengers_4dc7d0, "83 ec 1c 53 56 68 54 80 57 00");

// Missionsschritt C3M3 "Enable technician %d": letzten Eintrag der Liste (+0x100, Zähler +0x11c) freigeben und
// anweisen.
// FUNCTION: STTA 0x4daa50
int __cdecl c3m3_enable_technician_4daa50(void* p) {
    if (at<uint32_t>(p, 0x11c) == 0) return 0;
    bt_log(str_4d(0x577a84), at(p, 0x11c));
    const int n = at(p, 0x11c) - 1;
    at(p, 0x11c) = n;
    void* r = send_11a_49ad60(at(p, 0x100 + n * 4));
    if (!r) return 0;
    at<uint32_t>(r, 0x18) |= 0x600000;
    input_dispatch(at(r, 0xcc), 0x225, 0, 0);
    input_dispatch(at(r, 0xcc), 0x228, 1, 0);
    input_dispatch(at(r, 0xcc), 0x24b, (at<uint8_t>(p, 0x11c) & 1) ? 0x5763f0 : 0x576400, 0);
    return input_dispatch(at(r, 0xcc), 0x266, 0x576490 + at(p, 0x11c) * 12, 0);
}
RE_HOOK(0x4daa50, c3m3_enable_technician_4daa50, "56 57 8b 7c 24 0c 8b 87 1c 01 00 00");

// Läuft durch die Computer-Liste (0x124): Typ 0x3f: Einträge (Größe 0x18 ab +0x10, Index +0x14 in 0..11) nach
// +0x40+idx*4, Typ 0xd: Wert +0x10 der Reihe nach nach +0x70.., Typ 0x22: Wert +0x10 nach +0x31c. Rückgabe immer 0.
// FUNCTION: STTA 0x4d6c20
int __cdecl collect_computer_units_4d6c20(void* p) {
    const int c = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);
    if (!c) return 0;
    void* list = reinterpret_cast<uint8_t*>(c) + 0xc;
    void* n = list_first(list);
    if (!n) return 0;
    int* q = &at(p, 0x70);
    for (; n; n = list_next(list, n)) {
        const int t = at(n, 0x1c);
        if (t == 0x3f) {
            void* s = reinterpret_cast<void*>(input_dispatch(at(n, 0xcc), 0x1c15, 0, 0));
            if (s) {
                for (uint32_t i = 0; i < at<uint32_t>(s, 0x88); ++i) {
                    uint8_t* e = static_cast<uint8_t*>(s) + 0x10 + i * 0x18;
                    const int idx = at(e, 0x14);
                    if (idx >= 0 && idx < 12) at(p, 0x40 + idx * 4) = at(e, 0);
                }
            }
        } else if (t == 0xd) {
            *q++ = at(n, 0x10);
        } else if (t == 0x22) {
            at(p, 0x31c) = at(n, 0x10);
        }
    }
    return 0;
}
RE_HOOK(0x4d6c20, collect_computer_units_4d6c20, "51 55 57 6a 00 68 7c 10 56 00");

// ---- Paket w9_3
namespace {
auto* const sample_stop_4f4c70 = re::orig<void __cdecl(int)>(0x4f4c70);
auto* const list_entry_add_4f9b40 = re::orig<int __cdecl(int*, int, int, uint32_t, int, int)>(0x4f9b40);
auto* const list_delete_by_key_4f9c20 = re::orig<void __cdecl(int)>(0x4f9c20);
auto* const owner_set_mode_f70_4ade10 = re::orig<int __cdecl(int)>(0x4ade10);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const list_entry_clear_flag1_496e70 = re::orig<void* __cdecl(int)>(0x496e70);
auto* const vec3_normalize_53ca50 = re::orig<float __cdecl(float*)>(0x53ca50);
auto* const table_entry_set_537960 =
    re::orig<int __cdecl(int, int, int, int, int, int, int, int, int, int, int, int, int)>(0x537960);
auto* const list_869d20_add_entry_539020 =
    re::orig<void* __cdecl(int, int, const float*, const float*, const float*, const float*, int)>(0x539020);
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
auto* const send_11b_49adc0 = re::orig<uint8_t* __cdecl()>(0x49adc0);
auto* const dispatch_113_49ade0 = re::orig<int __cdecl(void*, int)>(0x49ade0);
const float& const_55c514 = re::global<const float>(0x55c514);
const float& const_55c55c = re::global<const float>(0x55c55c);
const float& g_scale_55c568 = re::global<const float>(0x55c568);
int& g_dat_575ca0 = re::global<int>(0x575ca0);
int& g_dat_575ca4 = re::global<int>(0x575ca4);
uint8_t& g_dat_575ca8 = re::global<uint8_t>(0x575ca8);

const int cb_4dfb70 = 0x4dfb70;
const int cb_4d4de0 = 0x4d4de0;

// Tabelleneintrag (Index id, Rückruf cb, Wert 4, Größe size, 0, drei weitere Felder) setzen; 1 bei Erfolg.
int table_entry_set_4(int id, int cb, int size, int w5, int w6, int w7) {
    return table_entry_set_537960(id, cb, 4, size, 0, w5, w6, w7, 0, 0, 0, 0, 0) != 0;
}

// Sprite laden über die Anzeige: Objekt +0x74 -> +8, Funktion +0x7c (display, Name, out, 1).
using SpriteLoadFn = int(__cdecl*)(void*, const char*, void*, int);
void sprite_load(uint32_t name, void* out) {
    uint8_t* d = static_cast<uint8_t*>(display_get());
    uint8_t* o = at<uint8_t*>(at<uint8_t*>(d, 0x74), 8);
    at<SpriteLoadFn>(o, 0x7c)(display_get(), str_4d(name), out, 1);
}
}  // namespace

// Stoppt das Sample in +0xe4 (falls gesetzt, danach -1) und setzt Bit 0x40 im Feld +0xc der Struktur +0x164. Rückgabe
// EAX.
// FUNCTION: STTA 0x4dbae0
int __cdecl stop_sample_e4_set_flag40_4dbae0(void* p) {
    if (at(p, 0xe4) != -1) {
        sample_stop_4f4c70(at(p, 0xe4));
        at(p, 0xe4) = -1;
    }
    void* q = at<void*>(p, 0x164);
    const int v = at(q, 0xc) | 0x40;
    at(q, 0xc) = v;
    return v;
}
RE_HOOK(0x4dbae0, stop_sample_e4_set_flag40_4dbae0, "56 8b 74 24 08 8b 86 e4 00 00 00");

// Gleicht +0x1b8 mit der Zahl der Computer-Einheiten ab, loggt bei Abweichung.
// FUNCTION: STTA 0x4dfe70
int __cdecl c3m4_check_computer_units_4dfe70(void* p) {
    const int n = count_computer_units_12_4dfeb0();
    if (at(p, 0x1b8) == n) return n;
    bt_log(str_4d(0x5790a4));
    const int old = at(p, 0x1b8);
    const int r = bt_log(str_4d(0x57905c), old, n);
    at(p, 0x1b8) = n;
    return r;
}
RE_HOOK(0x4dfe70, c3m4_check_computer_units_4dfe70, "56 57 e8 39 00 00 00 8b 7c 24 0c");

// FUNCTION: STTA 0x4d55a0
int __cdecl table_entry_set_17_4d55a0() {
    return table_entry_set_4(0x17, 0x4d5600, 0x32c, 0, 0, 0);
}
RE_HOOK(0x4d55a0, table_entry_set_17_4d55a0, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x4d77f0
int __cdecl table_entry_set_18_4d77f0() {
    return table_entry_set_4(0x18, 0x4d7850, 0x210, 0, 0, 0);
}
RE_HOOK(0x4d77f0, table_entry_set_18_4d77f0, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x4dcc90
int __cdecl table_entry_set_19_4dcc90() {
    return table_entry_set_4(0x19, 0x4dccf0, 0x458, 0, 0, 0);
}
RE_HOOK(0x4dcc90, table_entry_set_19_4dcc90, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x4d3720
int __cdecl table_entry_set_16_4d3720() {
    return table_entry_set_4(0x16, 0x4d3790, 0x380, g_dat_575ca0, g_dat_575ca4, g_dat_575ca8);
}
RE_HOOK(0x4d3720, table_entry_set_16_4d3720, "83 ec 34 8b 0d a4 5c 57 00");

// Missionsschritt C3M3 "Student truck retrieved". Rückgabe: neuer Wert von +0x10 (EAX).
// FUNCTION: STTA 0x4dac10
int __cdecl c3m3_student_truck_retrieved_4dac10(void* p) {
    bt_log(str_4d(0x577ab8));
    at(p, 0x10) |= 0x20;
    void* r = send_11a_49ad60(at(p, 0xf4));
    if (r) message_queue_add_norc_5381f0(global_5b7ec4_get(), 0x114, reinterpret_cast<int>(r), 0);
    owner_set_mode_f70_4ade10(0);
    const int v = at(p, 0x10) & ~1;
    at(p, 0x10) = v;
    return v;
}
RE_HOOK(0x4dac10, c3m3_student_truck_retrieved_4dac10, "56 68 b8 7a 57 00 e8 e5 71 05 00");

// Rückruf für Objektliste, Missionsschritt C3M1 "Flashing Zombies": Objekte mit Typ 0x87..0x8a (+0x1c) ohne
// Antwort 1 auf Nachricht 0x21c bekommen einen Listeneintrag, der in ctx+0x1b4[+0x208++] landet. Rückgabe immer 1.
// FUNCTION: STTA 0x4d4de0
int __cdecl c3m1_flash_zombies_cb_4d4de0(void* obj, void* ctx) {
    const uint32_t t = at<uint32_t>(obj, 0x1c);
    if (t >= 0x87 && t <= 0x8a) {
        bt_log(str_4d(0x575d48));
        if (input_dispatch(at(obj, 0xcc), 0x21c, 0, 0) != 1) {
            const int id =
                list_entry_add_4f9b40(reinterpret_cast<int*>(static_cast<uint8_t*>(obj) + 0x20), 0, 0x11, 0, 0, 1);
            at(ctx, 0x1b4 + at(ctx, 0x208) * 4) = id;
            at(ctx, 0x208) = at(ctx, 0x208) + 1;
        }
    }
    return 1;
}
RE_HOOK(0x4d4de0, c3m1_flash_zombies_cb_4d4de0, "57 8b 7c 24 08 8b 47 1c");

// Missionsschritt C3M4 "Enable Col Cheng's DropShip": Nachricht 0x228 an das Objekt zu +0x140 und an die
// +0x164 Objekte ab +0x144. Rückgabe: +0x164 (EAX).
// FUNCTION: STTA 0x4df3e0
int __cdecl c3m4_enable_dropship_4df3e0(void* p) {
    bt_log(str_4d(0x578e9c));
    void* r = send_11a_49ad60(at(p, 0x140));
    if (r) {
        list_entry_clear_flag1_496e70(at(p, 0x140));
        input_dispatch(at(r, 0xcc), 0x228, 1, 0);
    }
    for (uint32_t i = 0; i < at<uint32_t>(p, 0x164); ++i) {
        void* o = send_11a_49ad60(at(p, 0x144 + i * 4));
        if (o) input_dispatch(at(o, 0xcc), 0x228, 1, 0);
    }
    return at(p, 0x164);
}
RE_HOOK(0x4df3e0, c3m4_enable_dropship_4df3e0, "53 56 57 68 9c 8e 57 00");

// Lädt Sprite fx_01 nach +0x354 und legt Listeneintrag 0x668 an (Handle nach +0x358). Rückgabe: Eintrag.
// FUNCTION: STTA 0x4d5080
void* __cdecl load_fx01_sprite_354_4d5080(void* p) {
    sprite_load(0x561044, &at(p, 0x354));
    const float uv0[2] = {0.0f, 0.0f};
    const float sc[2] = {1.0f, 1.0f};
    const float off[2] = {0.5f, 0.5f};
    void* r = list_869d20_add_entry_539020(at(p, 0x354), 0x668, uv0, sc, off, off, 0x40000000);
    at<void*>(p, 0x358) = r;
    return r;
}
RE_HOOK(0x4d5080, load_fx01_sprite_354_4d5080, "83 ec 20 53 56 57 8b 7c 24 30");

// Lädt Sprite smoke, wenn a == 0 (sonst 0), und legt Listeneintrag 0x666 an. Rückgabe: Eintrag.
// FUNCTION: STTA 0x4d54f0
void* __cdecl load_smoke_sprite_4d54f0(int a) {
    if (a != 0) return nullptr;
    sprite_load(0x574768, &a);
    const float uv0[2] = {0.0f, 0.0f};
    const float half[2] = {0.5f, 0.5f};
    return list_869d20_add_entry_539020(a, 0x666, uv0, half, half, half, 0x3f800000);
}
RE_HOOK(0x4d54f0, load_smoke_sprite_4d54f0, "8b 44 24 04 83 ec 20 85 c0 74 06");

// Missionsschritt C3M3 "Enable Truck (user control)": v == 1 schaltet ein, sonst aus.
// Rückgabe: 0 ohne Objekt, sonst neuer Wert von +0x10 (EAX).
// FUNCTION: STTA 0x4dc540
int __cdecl c3m3_enable_truck_4dc540(void* p, int v) {
    bt_log(str_4d(0x57802c), v == 1 ? str_4d(0x573544) : str_4d(0x573540));
    void* r = send_11a_49ad60(at(p, 0xf4));
    if (!r) return 0;
    input_dispatch(at(r, 0xcc), 0x225, 0, 0);
    input_dispatch(at(r, 0xcc), 0x228, 1, 0);
    input_dispatch(at(r, 0xcc), 0x1c14, 0, v);
    int ret;
    if (v == 1) {
        at(r, 0x18) = at(r, 0x18) | 0x400000;
        owner_set_mode_f70_4ade10(1);
        ret = at(p, 0x10) | 1;
    } else {
        at(r, 0x18) = at(r, 0x18) & 0xffbfffff;
        owner_set_mode_f70_4ade10(0);
        ret = at(p, 0x10) & ~1;
    }
    at(p, 0x10) = ret;
    return ret;
}
RE_HOOK(0x4dc540, c3m3_enable_truck_4dc540, "53 8b 5c 24 0c 56 83 fb 01 57");

// Lädt Sprites rope (+0x118) und fx_01 (+0x11c), legt Listeneintrag 0x668 an (Handle nach +0x124). Rückgabe: Eintrag.
// FUNCTION: STTA 0x4d2c60
void* __cdecl load_rope_fx01_sprites_4d2c60(void* p) {
    sprite_load(0x575a20, &at(p, 0x118));
    sprite_load(0x561044, &at(p, 0x11c));
    const float uv0[2] = {0.0f, 0.0f};
    const float sc[2] = {1.0f, 1.0f};
    const float off[2] = {0.5f, 0.5f};
    void* r = list_869d20_add_entry_539020(at(p, 0x11c), 0x668, uv0, sc, off, off, 0x40000000);
    at<void*>(p, 0x124) = r;
    return r;
}
RE_HOOK(0x4d2c60, load_rope_fx01_sprites_4d2c60, "83 ec 20 53 56 57 e8 e5 f7 f2 ff");

// Schaltet um (+0x204): war es 0, werden Listeneinträge (Rückruf 0x4d4de0, Nachricht 0x12b, dann je belegtem
// Slot ab +0x210 im Abstand 0x10) angelegt und +0x198 = 1.0; sonst werden die 20 Einträge ab +0x1b4 gelöscht
// und +0x198 = 4.0. Rückgabe: alter Wert von +0x204.
// FUNCTION: STTA 0x4d4d00
int __cdecl toggle_flash_entries_4d4d00(void* p) {
    const int old = at(p, 0x204);
    if (old == 0) {
        at(p, 0x208) = 0;
        input_dispatch(global_5b7ec4_get(), 0x12b, cb_4d4de0, reinterpret_cast<int>(p));
        at<float>(p, 0x198) = 1.0f;
        for (int i = 0; i < at(p, 0x34c); ++i) {
            if (at(p, 0x20c + i * 0x10) != -1) {
                const int id = list_entry_add_4f9b40(&at(p, 0x210 + i * 0x10), 0, 0x11, 0, 0, 1);
                at(p, 0x1b4 + at(p, 0x208) * 4) = id;
                at(p, 0x208) = at(p, 0x208) + 1;
            }
        }
    } else {
        for (int i = 0; i < 0x14; ++i) {
            const int k = at(p, 0x1b4 + i * 4);
            if (k > 0) list_delete_by_key_4f9c20(k);
        }
        at<float>(p, 0x198) = 4.0f;
    }
    at(p, 0x204) = (at(p, 0x204) == 0) ? 1 : 0;
    return old;
}
RE_HOOK(0x4d4d00, toggle_flash_entries_4d4d00, "53 56 8b 74 24 0c 57");

// Missionsschritt C3M4: je Reparaturknoten (+0x250[i]) den "RepDir"-Knoten suchen und die normierte
// Richtung (x, y, 0) nach +0x3f4 + i*12 schreiben, dann loggen. Rückgabe: p, bei 0 Knoten 0 (EAX).
// FUNCTION: STTA 0x4dfa80
void* __cdecl c3m4_repair_node_directions_4dfa80(void* p) {
    if (at<uint32_t>(p, 0x308) == 0) return nullptr;
    for (uint32_t i = 0; i < at<uint32_t>(p, 0x308); ++i) {
        uint8_t* obj = at<uint8_t*>(p, 0x250 + i * 4);
        float* dir = &at<float>(p, 0x3f4 + i * 12);
        uint8_t* rep = nullptr;
        list_foreach_others_48d950(g_node_5d20fc, obj, cb_4dfb70, reinterpret_cast<int>(&rep));
        if (rep) {
            float v[3];
            v[0] = at<float>(rep, 0x10) - at<float>(obj, 0x10);
            v[1] = at<float>(rep, 0x14) - at<float>(obj, 0x14);
            v[2] = 0.0f;
            vec3_normalize_53ca50(v);
            dir[0] = v[0];
            dir[1] = v[1];
            dir[2] = v[2];
        } else {
            bt_log(str_4d(0x578fb8));
        }
        bt_log(str_4d(0x578f88), static_cast<double>(dir[0]), static_cast<double>(dir[1]), static_cast<double>(dir[2]));
    }
    return p;
}
RE_HOOK(0x4dfa80, c3m4_repair_node_directions_4dfa80, "55 8b ec 83 e4 f8 83 ec 14 53 56 57");

// Missionsschritt C1M7: für die 5 Einheiten (Ids ab +0x90) Geschwindigkeit (Quadratsumme +0x34..+0x3c des
// Blocks +0xc4) und Abstand zu den Punkten ab 0x574b28 loggen und prüfen. 0 bei Überschreitung, sonst 1.
// FUNCTION: STTA 0x4d2470
int __cdecl c1m7_check_velocity_distance_4d2470(void* p) {
    for (int i = 0; i < 5; ++i) {
        uint8_t* r = static_cast<uint8_t*>(send_11a_49ad60(at(p, 0x90 + i * 4)));
        if (!r) continue;
        const float* pt = reinterpret_cast<const float*>(0x574b28 + i * 12);
        uint8_t* b = at<uint8_t*>(r, 0xc4);
        const double x = at<float>(b, 0x34), y = at<float>(b, 0x38), z = at<float>(b, 0x3c);
        const double s = x * x + y * y + z * z;
        bt_log(str_4d(0x575948), i, s);
        if (s > static_cast<double>(const_55c55c)) return 0;
        const double d1 = vec3_dist_sq_53c960(reinterpret_cast<const float*>(r + 0x20), pt);
        bt_log(str_4d(0x57592c), i, d1);
        const double d2 = vec3_dist_sq_53c960(reinterpret_cast<const float*>(r + 0x20), pt);
        if (d2 > static_cast<double>(g_scale_55c568)) return 0;
    }
    return 1;
}
RE_HOOK(0x4d2470, c1m7_check_velocity_distance_4d2470, "55 8b ec 83 e4 f8 51 8b 45 08 53");

// Baut einen Auftrag (Typ 0xc9) mit den Vektoren a und b (oder Standardwerte bei 0), schickt ihn per 0x49ade0 ab,
// merkt die Id in p+0xf4 und setzt +0x84 des Ergebnisses. Das Original liest +0x10 des Ergebnisses ohne
// Nullprüfung. Rückgabe: Tabellenzeiger +0xa0 (EAX) bzw. 0.
// FUNCTION: STTA 0x4dbe10
void* __cdecl dispatch_c9_4dbe10(void* p, const int* a, const int* b) {
    uint8_t* q = send_11b_49adc0();
    int s[16] = {};
    if (a && b) {
        s[2] = a[0];
        s[3] = a[1];
        s[4] = a[2];
        s[11] = b[0];
        s[12] = b[1];
        s[13] = b[2];
    } else {
        s[2] = at(reinterpret_cast<void*>(0x576410), 0);
        s[3] = at(reinterpret_cast<void*>(0x576414), 0);
        s[4] = at(reinterpret_cast<void*>(0x576418), 0);
        s[11] = at(reinterpret_cast<void*>(0x576420), 0);
        s[12] = at(reinterpret_cast<void*>(0x576424), 0);
        s[13] = at(reinterpret_cast<void*>(0x576428), 0);
    }
    s[1] = at(q, 8);
    s[8] = reinterpret_cast<int>(q + 0xc);
    s[10] = 1;
    s[0] = 0xc9;
    uint8_t* r = reinterpret_cast<uint8_t*>(dispatch_113_49ade0(s, 0));
    at(p, 0xf4) = at(r, 0x10);
    if (!r) return nullptr;
    uint8_t* e = send_122_49ab00();
    uint8_t* tab = at<uint8_t*>(e, 0xa0);
    at<float>(r, 0x84) = at<float>(tab, 0x44 + at(r, 0x1c) * 0x9c) * const_55c514;
    return tab;
}
RE_HOOK(0x4dbe10, dispatch_c9_4dbe10, "83 ec 40 56 57 e8 a6 ef fb ff");

// Missionsschritt C3M3: lädt die HUD-Sprites 64truck_move (+0x1d8, Eintrag 0x69c1) und 64truck_stop
// (+0x1dc, Eintrag 0x69c2). 0 bei Ladefehler (geloggt), sonst 1.
// FUNCTION: STTA 0x4dc1c0
int __cdecl c3m3_load_truck_sprites_4dc1c0(void* p) {
    int handle = 0;
    sprite_load(0x56ed3c, &handle);
    if (handle == 0) {
        bt_log(str_4d(0x578008), str_4d(0x56ed3c));
        return 0;
    }
    const float uv0[2] = {0.0f, 0.0f};
    const float sc[2] = {1.0f, 1.0f};
    at<void*>(p, 0x1d8) = list_869d20_add_entry_539020(handle, 0x69c1, uv0, sc, sc, sc, 0x3f800000);
    sprite_load(0x56eccc, &handle);
    if (handle == 0) {
        bt_log(str_4d(0x578008), str_4d(0x56eccc));
        return 0;
    }
    at<void*>(p, 0x1dc) = list_869d20_add_entry_539020(handle, 0x69c2, uv0, sc, sc, sc, 0x3f800000);
    return 1;
}
RE_HOOK(0x4dc1c0, c3m3_load_truck_sprites_4dc1c0, "83 ec 1c 56 e8 87 62 f2 ff");

// Welle 10, Paket 6.
namespace {
auto* const unit_send_263_clear_flags_4f3a40 = re::orig<int __cdecl(int)>(0x4f3a40);
auto* const foreach_result_488110 = re::orig<int __cdecl(int, int)>(0x488110);
auto* const table_add_entry_4f2a80 = re::orig<int __cdecl(int, int, int)>(0x4f2a80);
auto* const unit_count_flag_filter_497ba0 = re::orig<int __cdecl(int, uint32_t, uint32_t)>(0x497ba0);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const tree_find_by_key_field_ec_54a410 = re::orig<void* __cdecl(int, const char*)>(0x54a410);
auto* const flag7c_bit10_update_49ebc0 = re::orig<int __cdecl(void*, int)>(0x49ebc0);
auto* const flag7c_bit8_update_49eb90 = re::orig<int __cdecl(void*, int)>(0x49eb90);
auto* const field8_of_field2c_of_dispatch_43fb00 = re::orig<int __cdecl()>(0x43fb00);
auto* const array30_get_43fb10 = re::orig<int __cdecl(int, int)>(0x43fb10);
auto* const table_set_flag80_4f33e0 = re::orig<int __cdecl(int)>(0x4f33e0);
auto* const global_5b7ee4_get = re::orig<int __cdecl()>(0x4eff80);
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const global_5b7f08_get = re::orig<int __cdecl()>(0x4f0050);
auto* const id_in_set_41f9f0 = re::orig<int __cdecl(int)>(0x41f9f0);
const float& g_float_55c3b0 = re::global<const float>(0x55c3b0);
const float& g_float_55c3bc = re::global<const float>(0x55c3bc);
const float& g_float_one = re::global<const float>(0x55c30c);
const float& const_55c8b4 = re::global<const float>(0x55c8b4);

void* ptr_4d(int v) {
    return reinterpret_cast<void*>(v);
}

// Knoten "RZone" suchen.
int rzone_node() {
    return foreach_result_488110(g_node_5d20fc, 0x56ddcc);
}

// Wie 4d4bd0/4d4c30: Knoten name suchen, Callback cb auf die anderen Knoten der Liste anwenden. Rückgabe immer 1.
int node_foreach_others(int name, int cb) {
    const int n = foreach_result_488110(g_node_5d20fc, name);
    if (n != 0) list_foreach_others_48d950(g_node_5d20fc, ptr_4d(n), cb, 0);
    return 1;
}

// Sigma5-Aufstellung: Flag 0x18 umsetzen, +0xbc = 4.0, Nachrichten 0x20 (an +0xc8), 0x225, 0x266 (pos), 0x260 (an
// +0xcc).
int sigma5_prep(void* u, int pos) {
    at<uint32_t>(u, 0x18) = (at<uint32_t>(u, 0x18) & 0xefbfffffu) | 0x200000u;
    at<uint32_t>(u, 0xbc) = 0x40800000u;
    input_dispatch(at(u, 0xc8), 0x20, 4, 0);
    input_dispatch(at(u, 0xcc), 0x225, 0, 0);
    input_dispatch(at(u, 0xcc), 0x266, pos, 0);
    return input_dispatch(at(u, 0xcc), 0x260, 0, 0);
}

// Leuchtsignal ("CreateFlare"): Ereignisblock (29 Dwords) mit Sprite, Positionen a/b und Konstanten, Nachricht 0x1c13.
int create_flare(const int* a, const int* b, uint32_t f2c, uint32_t f30, uint32_t err_null, uint32_t err_sprite) {
    if (!a || !b) return bt_log(str_4d(err_null));
    uint32_t buf[29] = {0};
    void* sprite = load_smoke_sprite_4d54f0(0);
    buf[0x40 / 4] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(sprite));
    if (!sprite) return bt_log(str_4d(err_sprite));
    buf[0x1c / 4] = static_cast<uint32_t>(b[0]);
    buf[0x20 / 4] = static_cast<uint32_t>(b[1]);
    buf[0x24 / 4] = static_cast<uint32_t>(b[2]);
    buf[0x04 / 4] = static_cast<uint32_t>(a[0]);
    buf[0x08 / 4] = static_cast<uint32_t>(a[1]);
    buf[0x0c / 4] = static_cast<uint32_t>(a[2]);
    buf[0x34 / 4] = 0x3f066666;
    buf[0x2c / 4] = f2c;
    buf[0x28 / 4] = 0x3dcccccd;
    buf[0x38 / 4] = 0x3e19999a;
    buf[0x30 / 4] = f30;
    buf[0x44 / 4] = 0xe;
    buf[0x48 / 4] = 0x41480000;
    buf[0x4c / 4] = 0x3fa00000;
    buf[0x64 / 4] = 0xc0800000;
    buf[0x68 / 4] = 0x40800000;
    buf[0x5c / 4] = 0x3f800000;
    buf[0x6c / 4] = 0x3f4ccccd;
    buf[0] = 0xf2;
    return input_dispatch(global_5b7ee4_get(), 0x1c13, static_cast<int>(reinterpret_cast<uintptr_t>(buf)), 0);
}

// Strike-Team-Plätze ab Offset off bis end (im Besitzer 0x4f0290): loggt "Slot=%d UnitID=%d" und schickt 0x260.
// Rückgabe wie EAX der letzten Runde.
int strike_team_non_passive(uint32_t off, uint32_t end, uint32_t fmt) {
    int ret = 0;
    int idx = 0;
    do {
        const int e = at(ptr_4d(global_5b7e90_field_94_4f0290()), static_cast<int>(off));
        ret = e;
        if (e != 0) {
            void* u = send_11a_49ad60(at(ptr_4d(e), 0x40));
            ret = static_cast<int>(reinterpret_cast<uintptr_t>(u));
            if (u) {
                bt_log(str_4d(fmt), idx, at(u, 0x10));
                ret = input_dispatch(at(u, 0xcc), 0x260, 0, 0);
            }
        }
        off += 4;
        ++idx;
    } while (off < end);
    return ret;
}
}  // namespace

// Ist Bit 0x200 in +0x28 gesetzt: Einheit +0x180 mit 0x263 bereinigen, Bit löschen. Rückgabe: Flags +0x28.
// FUNCTION: STTA 0x4d4fc0
uint32_t __cdecl unit_clear_flag200_send_263_4d4fc0(int, void* p) {
    uint32_t f = at<uint32_t>(p, 0x28);
    if (f & 0x200) {
        unit_send_263_clear_flags_4f3a40(at(p, 0x180));
        f = at<uint32_t>(p, 0x28) & 0xfffffdffu;
        at<uint32_t>(p, 0x28) = f;
    }
    return f;
}
RE_HOOK(0x4d4fc0, unit_clear_flag200_send_263_4d4fc0, "56 8b 74 24 0c 8b 46 28");

// FUNCTION: STTA 0x4de610
int __cdecl c3m4_set_retrieval_zone_4de610(void* p) {
    bt_log(str_4d(0x578a80));
    const int n = rzone_node();
    at(p, 0x454) = n;
    return table_add_entry_4f2a80(n, 0, 0);
}
RE_HOOK(0x4de610, c3m4_set_retrieval_zone_4de610, "68 80 8a 57 00 e8 e6 37 05 00");

// FUNCTION: STTA 0x4d4bd0
int __cdecl foreach_node_cb_4d4c10_4d4bd0(int name) {
    return node_foreach_others(name, 0x4d4c10);
}
RE_HOOK(0x4d4bd0, foreach_node_cb_4d4c10_4d4bd0, "8b 44 24 04 8b 0d fc 20 5d 00");

// FUNCTION: STTA 0x4d4c30
int __cdecl foreach_node_cb_4d4c70_4d4c30(int name) {
    return node_foreach_others(name, 0x4d4c70);
}
RE_HOOK(0x4d4c30, foreach_node_cb_4d4c70_4d4c30, "8b 44 24 04 8b 0d fc 20 5d 00");

// FUNCTION: STTA 0x4d0f30
int __cdecl c1m7_set_retrieval_zone_4d0f30(void* p) {
    bt_log(str_4d(0x575374));
    const int n = rzone_node();
    at(p, 0x13c) = n;
    const int ret = table_add_entry_4f2a80(n, 1, 1);
    at<float>(p, 0x38) = at<float>(ptr_4d(n), 0x10);
    at<float>(p, 0x3c) = at<float>(ptr_4d(n), 0x14);
    at<float>(p, 0x40) = at<float>(ptr_4d(n), 0x18);
    return ret;
}
RE_HOOK(0x4d0f30, c1m7_set_retrieval_zone_4d0f30, "56 57 68 74 53 57 00 e8 c4 0e 06 00");

// Ermittelt über Nachricht 0x11b die Zahl passender Einheiten nach +0x30; 0 setzt zusätzlich Bit 0x80 in +0x2c.
// Rückgabe wie EAX: Anzahl, bei 0 die neuen Flags, ohne Antwort p.
// FUNCTION: STTA 0x4d40d0
uint32_t __cdecl count_units_set_30_4d40d0(int, void* p) {
    const int r = input_dispatch(global_5b7ec4_get(), 0x11b, 0, 0);
    if (r == 0) {
        const uint32_t f = at<uint32_t>(p, 0x2c) | 0x80;
        at(p, 0x30) = 0;
        at<uint32_t>(p, 0x2c) = f;
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p));
    }
    const int n = unit_count_flag_filter_497ba0(at(ptr_4d(r), 8), 0, 0x10000000);
    at(p, 0x30) = n;
    if (n != 0) return static_cast<uint32_t>(n);
    const uint32_t f = at<uint32_t>(p, 0x2c) | 0x80;
    at<uint32_t>(p, 0x2c) = f;
    return f;
}
RE_HOOK(0x4d40d0, count_units_set_30_4d40d0, "6a 00 6a 00 68 1b 01 00 00");

// FUNCTION: STTA 0x4d0ec0
int __cdecl c1m7_init_list_entries_74_4d0ec0(void* p) {
    at(p, 0x74) = -1;
    at(p, 0x78) = -1;
    const int n = foreach_result_488110(g_node_5d20fc, 0x570d4c);
    at(p, 0x74) = list_entry_add_4f9b40(reinterpret_cast<int*>(n + 0x10), 0, 0x11, 0x400, 0xffff0000, 0);
    const int r = list_entry_add_4f9b40(reinterpret_cast<int*>(0x574ca8), 0, 0xf, 0x400, 0xffffa800, 0);
    at(p, 0x78) = r;
    return r;
}
RE_HOOK(0x4d0ec0, c1m7_init_list_entries_74_4d0ec0, "56 57 8b 7c 24 0c 83 c8 ff");

// Rückgabe wie EAX: je nach Pfad 0, Ergebnis der Nachricht 0x21c oder von 0x4f3a40.
// FUNCTION: STTA 0x4d3680
int __cdecl c1m7_resurrect_ensign_4d3680(int, void* p) {
    int ret = 0;
    void* u = send_11a_49ad60(at(p, 0x88));
    if (u) {
        ret = input_dispatch(at(u, 0xcc), 0x21c, 0, 0);
        if (ret == 1) {
            bt_log(str_4d(0x575b6c), at(u, 0x10));
            ret = unit_send_263_clear_flags_4f3a40(at(p, 0x88));
        }
    }
    at(p, 0x48) = at(p, 0x5c);
    at(p, 0x64) = at(p, 0x68);
    return ret;
}
RE_HOOK(0x4d3680, c1m7_resurrect_ensign_4d3680, "56 57 8b 7c 24 10 8b 87 88 00 00 00");

// FUNCTION: STTA 0x4de5a0
int __cdecl c3m4_init_list_entries_b8_4de5a0(void* p) {
    at(p, 0xb8) = -1;
    at(p, 0xbc) = -1;
    const int n = foreach_result_488110(g_node_5d20fc, 0x56fc4c);
    at(p, 0xb8) = list_entry_add_4f9b40(reinterpret_cast<int*>(n + 0x10), 0, 0xf, 0x400, 0xffffa800, 0);
    const int r = list_entry_add_4f9b40(reinterpret_cast<int*>(0x578200), 0, 0xf, 0x400, 0xffffa800, 0);
    at(p, 0xbc) = r;
    return r;
}
RE_HOOK(0x4de5a0, c3m4_init_list_entries_b8_4de5a0, "56 57 8b 7c 24 0c 83 c8 ff");

// FUNCTION: STTA 0x4da660
int __cdecl c3m3_init_list_entries_d8_4da660(void* p) {
    at(p, 0xd8) = -1;
    at(p, 0xdc) = -1;
    const int n = foreach_result_488110(g_node_5d20fc, 0x56fc48);
    at(p, 0xd8) = list_entry_add_4f9b40(reinterpret_cast<int*>(n + 0x10), 0, 0xf, 0x400, 0xffffa800, 0);
    const int r = list_entry_add_4f9b40(reinterpret_cast<int*>(at(p, 0x1cc) + 0x10), 0, 0xf, 0x400, 0xffffa800, 0);
    at(p, 0xdc) = r;
    return r;
}
RE_HOOK(0x4da660, c3m3_init_list_entries_d8_4da660, "56 8b 74 24 08 57 83 c8 ff");

// Hat +0x16c: Flag 0x40 in +0xc löschen, Feld +0x178 auf 0 setzen, Einträge setzen. Danach Bit 4 in +0x20 des
// Knotens "c3m5Hand". Rückgabe: gefundener Knoten oder 0.
// FUNCTION: STTA 0x4db680
void* __cdecl c3m3_hand_node_setup_4db680(void* p) {
    void* q = at<void*>(p, 0x16c);
    if (q) {
        at<uint32_t>(q, 0xc) &= 0xffffffbfu;
        spw_field_set_float_scaled_5402d0(at<void*>(p, 0x16c), at<uint32_t>(p, 0x178), 0.0f);
        spw_entries_set_fields_flags_5405b0(at<void*>(p, 0x16c), at(p, 0x178), 0xffffffffu, 0x53f5d0, 0, 9,
                                            0x3f800000u);
    }
    void* r = tree_find_by_key_field_ec_54a410(global_5b7f14_get(), str_4d(0x577e98));
    if (r) at<uint32_t>(r, 0x20) |= 4;
    return r;
}
RE_HOOK(0x4db680, c3m3_hand_node_setup_4db680, "56 8b 74 24 08 8b 86 6c 01 00 00");

// FUNCTION: STTA 0x4d2230
int __cdecl c1m7_send_escorts_to_retrieval_zone_4d2230(void* p) {
    bt_log(str_4d(0x5758c0));
    const int z = rzone_node();
    for (uint32_t i = 0; at<uint32_t>(p, 0xb8) > 0 && i < at<uint32_t>(p, 0xb8); ++i) {
        void* u = send_11a_49ad60(at(p, 0xa8 + static_cast<int>(i) * 4));
        if (u) input_dispatch(at(u, 0xcc), 0x266, z + 0x10, 0);
    }
    return at(p, 0xb8);
}
RE_HOOK(0x4d2230, c1m7_send_escorts_to_retrieval_zone_4d2230, "53 55 56 68 c0 58 57 00");

// FUNCTION: STTA 0x4de220
int __cdecl c3m4_find_special_units_4de220(void* p) {
    bt_log(str_4d(0x5789e4));
    input_dispatch(global_5b7ec4_get(), 0x12b, 0x4de2b0, reinterpret_cast<int>(p));
    bt_log(str_4d(0x5789cc), at(p, 0x1b4));
    bt_log(str_4d(0x5789b4), at(p, 0x1b8));
    bt_log(str_4d(0x578984), at(p, 0x190));
    bt_log(str_4d(0x578954), at(p, 0x1b0));
    bt_log(str_4d(0x578924), at(p, 0x164));
    c3m4_check_computer_units_4dfe70(p);
    return send_227_to_object_4df480(p);
}
RE_HOOK(0x4de220, c3m4_find_special_units_4de220, "56 68 e4 89 57 00 e8 d5 3b 05 00");

// Rückgabe wie EAX: Ergebnis des letzten Knotensuchens.
// FUNCTION: STTA 0x4da400
void* __cdecl c3m3_find_special_units_4da400(void* p) {
    bt_log(str_4d(0x5779a8));
    input_dispatch(global_5b7ec4_get(), 0x12b, 0x4da4a0, reinterpret_cast<int>(p));
    void* r = nullptr;
    static const uint32_t names[4] = {0x577998, 0x57798c, 0x577980, 0x577970};
    for (int i = 0; i < 4; ++i) {
        r = tree_find_by_key_field_ec_54a410(global_5b7f14_get(), str_4d(names[i]));
        if (r) at<uint32_t>(r, 0x20) |= 4;
    }
    return r;
}
RE_HOOK(0x4da400, c3m3_find_special_units_4da400, "56 68 a8 79 57 00 e8 f5 79 05 00");

// FUNCTION: STTA 0x4df050
int __cdecl c3m4_resend_consort_to_ramp_4df050(void* p) {
    bt_log(str_4d(0x578df8));
    void* u = send_11a_49ad60(at(p, 0x1c4));
    if (!u) return 0;
    if (at(u, 0xc4) != 0) {
        flag7c_bit10_update_49ebc0(at<void*>(u, 0xc4), 0);
        flag7c_bit8_update_49eb90(at<void*>(u, 0xc4), 0);
    }
    input_dispatch(at(u, 0xcc), 0x340, 1, 0);
    input_dispatch(at(u, 0xcc), 0x31b, 0, 0);
    const int a = at(p, 0x200);
    if (a != 0) return input_dispatch(at(u, 0xcc), 0x322, a, at(p, 0x204));
    const int v = array30_get_43fb10(field8_of_field2c_of_dispatch_43fb00(), 0);
    return input_dispatch(at(u, 0xcc), 0x322, v, 0);
}
RE_HOOK(0x4df050, c3m4_resend_consort_to_ramp_4df050, "56 57 68 f8 8d 57 00 e8 a4 2d 05 00");

// FUNCTION: STTA 0x4de7d0
void* __cdecl c3m4_find_user_nodes_4de7d0(void* p) {
    bt_log(str_4d(0x578bb4));
    static const uint32_t names[5] = {0x578bac, 0x578ba4, 0x578688, 0x578b9c, 0x578b94};
    for (int i = 0; i < 5; ++i)
        list_foreach_named_488170(g_node_5d20fc, str_4d(names[i]), 0x4de8c0, reinterpret_cast<int>(p));
    bt_log(str_4d(0x578b74), at(p, 0x300));
    bt_log(str_4d(0x578b54), at(p, 0x304));
    bt_log(str_4d(0x578b34), at(p, 0x308));
    bt_log(str_4d(0x578b14), at(p, 0x30c));
    bt_log(str_4d(0x578af4), at(p, 0x310));
    return c3m4_repair_node_directions_4dfa80(p);
}
RE_HOOK(0x4de7d0, c3m4_find_user_nodes_4de7d0, "56 68 b4 8b 57 00 e8 25 36 05 00");

// Mit mode == 1: Eskorte zum Knoten (0x56fc4c) schicken (0x266, Position mit z - 55c3b0), dann jeden Eintrag ab +0x144
// (Anzahl +0x164) einem Slot-Array zuordnen. Rückgabe wie EAX: mode, bei mode 1 die Anzahl +0x164.
// FUNCTION: STTA 0x4df590
int __cdecl c3m4_assign_slots_4df590(void* p, int mode) {
    if (mode != 1) return mode;
    void* u = send_11a_49ad60(at(p, 0x140));
    if (u) {
        const int n = foreach_result_488110(g_node_5d20fc, 0x56fc4c);
        int loc[3];
        loc[0] = at(ptr_4d(n), 0x10);
        loc[1] = at(ptr_4d(n), 0x14);
        at<float>(loc, 8) = at<float>(ptr_4d(n), 0x18) - g_float_55c3b0;
        input_dispatch(at(u, 0xcc), 0x266, static_cast<int>(reinterpret_cast<uintptr_t>(loc)), 0);
    }
    for (uint32_t i = 0; at<uint32_t>(p, 0x164) > 0 && i < at<uint32_t>(p, 0x164); ++i) {
        const int id = at(p, 0x144 + static_cast<int>(i) * 4);
        void* e = send_11a_49ad60(id);
        if (!e) continue;
        const int code = at(e, 0x1c);
        if (code == 0x74 || code == 0x75) {
            assign_slot_2bc_4df700(p, id);
        } else if (is_code_in_set_4dfba0(code) == 1 && at(p, 0x310) != 0) {
            assign_slot_2e8_4df770(p, id);
        } else {
            assign_slot_294_4df690(p, id);
        }
    }
    return at(p, 0x164);
}
RE_HOOK(0x4df590, c3m4_assign_slots_4df590, "8b 44 24 08 83 ec 0c 83 f8 01");

// C1M7: Einträge vom Typ 0x18 in der Liste des Besitzers 0x124 (Name "Computer") nahe 0x574c98 bekommen 0x317 mit
// dem Knoten links oder rechts. Rückgabe wie EAX: Ergebnis des letzten bt_log.
// FUNCTION: STTA 0x4d34f0
int __cdecl c1m7_spitters_attack_sigma_4d34f0() {
    int nl = 0, nr = 0;
    const int left = foreach_result_488110(g_node_5d20fc, 0x575b4c);
    const int right = foreach_result_488110(g_node_5d20fc, 0x575b44);
    const int owner = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);
    void* head = ptr_4d(owner + 0xc);
    const float* ref = reinterpret_cast<const float*>(0x574c98);
    for (void* e = list_first(head); e; e = list_next(head, e)) {
        if (at(e, 0x1c) != 0x18) continue;
        const double d = vec3_dist_sq_53c960(ref, &at<float>(e, 0x20));
        if (d > static_cast<double>(const_55c8b4)) continue;
        if (at<float>(e, 0x20) > *ref) {
            ++nr;
            input_dispatch(at(e, 0xcc), 0x317, right, 0);
        } else {
            ++nl;
            input_dispatch(at(e, 0xcc), 0x317, left, 0);
        }
    }
    bt_log(str_4d(0x575b18), nl);
    return bt_log(str_4d(0x575aec), nr);
}
RE_HOOK(0x4d34f0, c1m7_spitters_attack_sigma_4d34f0, "83 ec 0c a1 fc 20 5d 00 53 55 56");

// FUNCTION: STTA 0x4da6d0
int __cdecl c3m3_set_retrieval_zones_4da6d0(void* p) {
    bt_log(str_4d(0x577a10));
    int local = 0;
    list_foreach_others_48d950(g_node_5d20fc, ptr_4d(foreach_result_488110(g_node_5d20fc, 0x56ef7c)), 0x4b8230,
                               reinterpret_cast<int>(&local));
    at(p, 0x1c8) = local;
    table_add_entry_4f2a80(local, 1, 0);
    at<float>(p, 0x8c) = at<float>(ptr_4d(local), 0x10);
    at<float>(p, 0x90) = at<float>(ptr_4d(local), 0x14);
    at<float>(p, 0x94) = at<float>(ptr_4d(local), 0x18);
    local = 0;
    list_foreach_others_48d950(g_node_5d20fc, ptr_4d(foreach_result_488110(g_node_5d20fc, 0x577a08)), 0x4b8230,
                               reinterpret_cast<int>(&local));
    at(p, 0x1cc) = local;
    table_add_entry_4f2a80(local, 0, 0);
    table_set_flag80_4f33e0(at(p, 0x1cc));
    local = 0;
    list_foreach_others_48d950(g_node_5d20fc, ptr_4d(foreach_result_488110(g_node_5d20fc, 0x577a00)), 0x4b8230,
                               reinterpret_cast<int>(&local));
    at(p, 0x1d0) = local;
    return table_add_entry_4f2a80(local, 0, 0);
}
RE_HOOK(0x4da6d0, c3m3_set_retrieval_zones_4da6d0, "51 56 68 10 7a 57 00 e8 24 77 05 00");

// FUNCTION: STTA 0x4d29d0
int __cdecl c1m7_create_flare_4d29d0(const int* a, const int* b) {
    return create_flare(a, b, 0x40600000, 0x3da3d70b, 0x57597c, 0x5759c8);
}
RE_HOOK(0x4d29d0, c1m7_create_flare_4d29d0, "83 ec 74 53 8b 5c 24 7c 85 db");

// FUNCTION: STTA 0x4d53d0
int __cdecl c3m1_create_flare_4d53d0(const int* a, const int* b) {
    return create_flare(a, b, 0x40a00000, 0x3dcccccd, 0x575d6c, 0x575db8);
}
RE_HOOK(0x4d53d0, c3m1_create_flare_4d53d0, "83 ec 74 53 8b 5c 24 7c 85 db");

// FUNCTION: STTA 0x4d1c00
int __cdecl c1m7_enable_sigma5_4d1c00(void* p) {
    bt_log(str_4d(0x575768));
    void* u = send_11a_49ad60(at(p, 0x8c));
    if (u) sigma5_prep(u, 0x574be8);
    int ret = 0;
    uint32_t pos = 0x574b28;
    int off = 0x90;
    do {
        u = send_11a_49ad60(at(p, off));
        ret = u ? sigma5_prep(u, static_cast<int>(pos)) : 0;
        pos += 0xc;
        off += 4;
    } while (pos < 0x574b64);
    return ret;
}
RE_HOOK(0x4d1c00, c1m7_enable_sigma5_4d1c00, "53 56 57 68 68 57 57 00");

// FUNCTION: STTA 0x4d1e10
int __cdecl c1m7_make_strike_team_non_passive_4d1e10() {
    bt_log(str_4d(0x575884));
    strike_team_non_passive(0x1f4, 0x20c, 0x575850);
    strike_team_non_passive(0x20c, 0x224, 0x57581c);
    strike_team_non_passive(0x224, 0x23c, 0x5757e8);
    return strike_team_non_passive(0x23c, 0x248, 0x5757b0);
}
RE_HOOK(0x4d1e10, c1m7_make_strike_team_non_passive_4d1e10, "53 56 57 68 84 58 57 00");

// Egg-Cluster-Schaden: jeder Eintrag mit Bit 0x10000 (außer p+0xf0) bekommt 0x219 mit Kraft aus +0x84 und 0x27e (7, 7);
// der Eintrag, der dem Ergebnis von 0x71d entspricht, nur 0x27e. Rückgabe immer 0.
// FUNCTION: STTA 0x4db160
int __cdecl c3m3_knock_terrans_4db160(void* p) {
    bt_log(str_4d(0x577df0));
    const int major = input_dispatch(global_5b7f08_get(), 0x71d, 0, 0);
    void* head = send_11b_49adc0() + 0xc;
    for (void* e = list_first(head); e; e = list_next(head, e)) {
        if (!(at<uint32_t>(e, 0x18) & 0x10000)) continue;
        if (at(e, 0x10) == at(p, 0xf0)) continue;
        if (at(e, 0x10) == major) {
            bt_log(str_4d(0x577dc0));
            input_dispatch(at(e, 0xcc), 0x27e, 7, 7);
            continue;
        }
        float v;
        if (id_in_set_41f9f0(at(e, 0x1c)) == 1) {
            v = 30.0f;
        } else {
            const double d = static_cast<double>(at<float>(e, 0x84)) - static_cast<double>(g_float_one);
            if (!(d >= static_cast<double>(g_float_55c3bc)))
                v = static_cast<float>(d);
            else
                v = 30.0f;
        }
        bt_log(str_4d(0x577d74), static_cast<double>(v), static_cast<double>(at<float>(e, 0x84)));
        int w[16] = {0};
        at<float>(w, 0) = -v;
        at<uint32_t>(w, 4) = 0xc1200000u;
        w[12] = -1;
        input_dispatch(at(e, 0xcc), 0x219, at(e, 0x10), static_cast<int>(reinterpret_cast<uintptr_t>(w)));
        input_dispatch(at(e, 0xcc), 0x27e, 7, 7);
    }
    return 0;
}
RE_HOOK(0x4db160, c3m3_knock_terrans_4db160, "55 8b ec 83 e4 f8 83 ec 40");

// ---- Welle 11, Paket 3 (419 bis 580 Byte)
namespace {
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const fields58_5c_set_538ee0 = re::orig<void* __cdecl(void*, int, int)>(0x538ee0);
auto* const list_entry_set_flag1_496e90 = re::orig<void* __cdecl(int)>(0x496e90);
const float& g_float_55c340 = re::global<const float>(0x55c340);
const float& g_float_55c318 = re::global<const float>(0x55c318);
const float& g_float_55c418 = re::global<const float>(0x55c418);
const float& g_float_55c380 = re::global<const float>(0x55c380);

// Trägt obj in die Tabelle ab arr_off ein (Zähler bei cnt_off, höchstens max Einträge), sonst Logzeile.
void c3m4_table_add(void* ctx, int cnt_off, int arr_off, uint32_t max, uint32_t err, void* obj) {
    const uint32_t n = at<uint32_t>(ctx, cnt_off);
    if (n >= max) {
        bt_log(str_4d(err));
        return;
    }
    at(ctx, arr_off + static_cast<int>(n) * 4) = reinterpret_cast<int>(obj);
    at<uint32_t>(ctx, cnt_off) = at<uint32_t>(ctx, cnt_off) + 1;
}
}  // namespace

// Aufzählungs-Callback (C3M4): sortiert das Objekt nach Name (+0x44) in die Tabellen von ctx ein. Rückgabe immer 1.
// FUNCTION: STTA 0x4de8c0
int __cdecl c3m4_collect_by_name_4de8c0(int, void* obj, int, void* ctx) {
    const char* name = static_cast<const char*>(obj) + 0x44;
    if (strcmpi_crt(name, str_4d(0x578bac)) == 0) {
        c3m4_table_add(ctx, 0x300, 0x208, 8, 0x578c8c, obj);
        return 1;
    }
    if (strcmpi_crt(name, str_4d(0x578ba4)) == 0) {
        c3m4_table_add(ctx, 0x304, 0x228, 10, 0x578c5c, obj);
        return 1;
    }
    if (strcmpi_crt(name, str_4d(0x578688)) == 0) {
        c3m4_table_add(ctx, 0x308, 0x250, 8, 0x578c2c, obj);
        return 1;
    }
    if (strcmpi_crt(name, str_4d(0x578b9c)) != 0) {
        if (strcmpi_crt(name, str_4d(0x578b94)) == 0) c3m4_table_add(ctx, 0x310, 0x27c, 6, 0x578bcc, obj);
        return 1;
    }
    c3m4_table_add(ctx, 0x30c, 0x270, 3, 0x578bfc, obj);
    return 1;
}
RE_HOOK(0x4de8c0, c3m4_collect_by_name_4de8c0, "56 8b 74 24 0c 57 68 ac 8b 57 00");

// Sucht in der Liste "Computer" den Eintrag vom Typ 0x22 mit Antwort 2 auf Nachricht 0x34e und legt an seiner Position
// drei Listeneinträge (über 0x538f00) an. Rückgabe wie EAX (0, wenn nichts gefunden).
// FUNCTION: STTA 0x4d48f0
int __cdecl computer_spawn_markers_4d48f0(void* p) {
    uint8_t* head = reinterpret_cast<uint8_t*>(input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0)) + 0xc;
    void* e = list_first(head);
    if (!e) return 0;
    while (!(at(e, 0x1c) == 0x22 && input_dispatch(at(e, 0xcc), 0x34e, 0, 0) == 2)) {
        e = list_next(head, e);
        if (!e) return 0;
    }
    int v[7];
    v[0] = at(e, 0x20);
    v[1] = at(e, 0x24);
    v[2] = at(e, 0x28);
    v[3] = 0;
    v[4] = 0;
    v[5] = 0;
    v[6] = 0x3f800000;
    list_d0_add_entry_538f00(global_5b7f14_get(), at(p, 0x18c), v, 0x41700000, 0x41700000, 0x3f800000, nullptr,
                             0x180a88);
    at<float>(v, 8) = at<float>(v, 8) + g_float_55c380;
    void* r = list_d0_add_entry_538f00(global_5b7f14_get(), at(p, 0x188), v, 0x41200000, 0x41200000, 0x3f800000,
                                       nullptr, 0x180a88);
    at<float>(v, 0) = at<float>(v, 0) + g_float_55c340;
    at<float>(v, 4) = at<float>(v, 4) - g_float_55c340;
    list_d0_add_entry_538f00(global_5b7f14_get(), at(p, 0x18c), v, 0x41500000, 0x41500000, 0x3f800000, nullptr,
                             0x180a88);
    if (r) fields58_5c_set_538ee0(r, 0x4d4aa0, 0);
    input_dispatch(at(e, 0xcc), 0x342, 0, 0);
    return input_dispatch(at(e, 0xcc), 0x344, 0, 0);
}
RE_HOOK(0x4d48f0, computer_spawn_markers_4d48f0, "83 ec 1c 53 56 57 6a 00");

// C3M3: weist jedem Eintrag der Tabelle (global_5b8374) einen freien Bug-Hole-Platz zu, erst Student (Positionen ab
// 0x576528, Slots +0x14c), sonst Retrieval (ab 0x576550, Slots +0x158), je nach Abstand. Rückgabe wie EAX (letztes
// bt_log).
// FUNCTION: STTA 0x4dc8b0
int __cdecl c3m3_assign_bug_holes_4dc8b0(void* p) {
    uint32_t* t = global_5b8374_addr();
    int students = 0;
    int retrievals = 0;
    if (t && *t != 0) {
        uint32_t* slot = t + 0xb;
        for (uint32_t n = 0; n < *t; ++n, slot += 3) {
            void* o = send_11a_49ad60(static_cast<int>(slot[-1]));
            if (!o) continue;
            const float* pos = reinterpret_cast<const float*>(static_cast<uint8_t*>(o) + 0x20);
            bool done = false;
            for (int i = 0, a = 0x576528; a < 0x57654c; a += 0xc, ++i) {
                if (at(p, 0x14c + i * 4) == 0 &&
                    !(vec3_dist_sq_53c960(pos, reinterpret_cast<const float*>(a)) > g_float_55c318)) {
                    bt_log(str_4d(0x5780fc), at(o, 0x10));
                    at(p, 0x14c + i * 4) = at(o, 0x10);
                    *slot = 5;
                    input_dispatch(at(o, 0xcc), 0x352, 0x4dcc10, 0);
                    ++students;
                    done = true;
                    break;
                }
            }
            if (done) continue;
            for (int i = 0, a = 0x576550; a < 0x576574; a += 0xc, ++i) {
                if (at(p, 0x158 + i * 4) == 0 &&
                    !(vec3_dist_sq_53c960(pos, reinterpret_cast<const float*>(a)) > g_float_55c318)) {
                    bt_log(str_4d(0x5780cc), at(o, 0x10));
                    at(p, 0x158 + i * 4) = at(o, 0x10);
                    *slot = 5;
                    input_dispatch(at(o, 0xcc), 0x352, 0x4dcc50, 0);
                    ++retrievals;
                    break;
                }
            }
        }
    }
    bt_log(str_4d(0x5780a4), students);
    return bt_log(str_4d(0x57807c), retrievals);
}
RE_HOOK(0x4dc8b0, c3m3_assign_bug_holes_4dc8b0, "83 ec 14 e8 e8 4f 01 00 33 c9");

// Legt für das Objekt (+0xc0) an der Position pos einen Listeneintrag über 0x538f00 an, Farbe nach kind (0 bis 8, sonst
// weiß, vier gleiche RGBA-Werte). Der Eintrag bekommt Callback 0x4d75d0 und &kind als Datenzeiger (+0x58/+0x5c).
// FUNCTION: STTA 0x4d73c0
void* __cdecl marker_spawn_color_4d73c0(void* obj, const int* pos, uint32_t kind) {
    static const uint8_t colors[9][4] = {{0xff, 0x00, 0xff, 0xff}, {0x00, 0x00, 0xff, 0xff}, {0x00, 0xff, 0x00, 0xff},
                                         {0xff, 0x00, 0x00, 0xff}, {0xff, 0xff, 0x00, 0xff}, {0x2d, 0x2d, 0xeb, 0xff},
                                         {0xeb, 0x2d, 0x2d, 0xff}, {0xeb, 0x2d, 0xff, 0xff}, {0x2d, 0xeb, 0x2d, 0xff}};
    int v[7];
    v[0] = pos[0];
    v[1] = pos[1];
    v[2] = pos[2];
    v[3] = 0;
    v[4] = 0;
    v[5] = 0;
    v[6] = 0x3f800000;
    uint8_t col[16];
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) col[i * 4 + j] = kind > 8 ? 0xff : colors[kind][j];
    }
    void* e = list_d0_add_entry_538f00(global_5b7f14_get(), at(obj, 0xc0), v, 0x3f800000, 0x3f800000, 0x3f800000,
                                       reinterpret_cast<const int*>(col), 0x8ac8);
    return fields58_5c_set_538ee0(e, 0x4d75d0, reinterpret_cast<int>(&kind));
}
RE_HOOK(0x4d73c0, marker_spawn_color_4d73c0, "83 ec 2c 8b 44 24 34 56");

// C3M4: nimmt den ersten Eintrag aus der Tabelle +0x1c8 (4 Plätze) als Sieger-Consort nach +0x1c4 und schickt ihn mit
// einer Reihe von Nachrichten zur Rampe, Werte +0x90/+0x84/+0x88 aus der Tabelle von send_122 (Stride 0x9c).
// Rückgabe wie EAX (0, wenn kein Consort oder Objekt fehlt, sonst Ergebnis der letzten Nachricht).
// FUNCTION: STTA 0x4dee50
int __cdecl c3m4_send_victor_consort_4dee50(void* p) {
    at(p, 0x1c4) = 0;
    for (int i = 0; i < 4; ++i) {
        if (at(p, 0x1c8 + i * 4) != 0) {
            bt_log(str_4d(0x578dd4));
            at(p, 0x1c4) = at(p, 0x1c8 + i * 4);
            at(p, 0x1c8 + i * 4) = 0;
            at(p, 0x1bc) = 0;
            break;
        }
    }
    if (at(p, 0x1c4) == 0) return 0;
    bt_log(str_4d(0x578db8));
    at<uint32_t>(p, 0) |= 0x2000;
    void* o = send_11a_49ad60(at(p, 0x1c4));
    if (!o) return 0;
    at(o, 0xbc) = 0x40a00000;
    input_dispatch(at(o, 0xc8), 0x20, 5, 0);
    if (at(o, 0xc4)) {
        flag7c_bit10_update_49ebc0(at<void*>(o, 0xc4), 0);
        flag7c_bit8_update_49eb90(at<void*>(o, 0xc4), 0);
    }
    input_dispatch(at(o, 0xcc), 0x340, 1, 0);
    input_dispatch(at(o, 0xcc), 0x332, 0, 0);
    input_dispatch(at(o, 0xcc), 0x32a, 1, 0);
    uint8_t* g = send_122_49ab00();
    at<float>(o, 0x90) = at<float>(at<uint8_t*>(g, 0xa0), 0x50 + at(o, 0x1c) * 0x9c) * g_float_55c418;
    at<float>(at<void*>(o, 0xc4), 0x44) = at<float>(at<void*>(o, 0xc4), 0x44) * g_float_55c418;
    g = send_122_49ab00();
    at<float>(o, 0x84) = at<float>(at<uint8_t*>(g, 0xa0), 0x44 + at(o, 0x1c) * 0x9c) * g_float_55c340;
    g = send_122_49ab00();
    at<float>(o, 0x88) = at<float>(at<uint8_t*>(g, 0xa0), 0x48 + at(o, 0x1c) * 0x9c) * x7_const_55c308;
    input_dispatch(at(o, 0xcc), 0x326, 0x4df2f0, 0);
    input_dispatch(at(o, 0xcc), 0x327, 1, 0);
    const int a = array30_get_43fb10(field8_of_field2c_of_dispatch_43fb00(), 0);
    return input_dispatch(at(o, 0xcc), 0x322, a, 0);
}
RE_HOOK(0x4dee50, c3m4_send_victor_consort_4dee50, "56 8b 74 24 08 57 33 ff");

// Aufzählungs-Callback (C3M4, Nachricht 0x12b aus c3m4_find_special_units_4de220): verteilt Objekte nach Typ (+0x1c)
// und Flag 0x10000 (+0x18) auf Zähler und Listen von ctx. Rückgabe immer 1.
// FUNCTION: STTA 0x4de2b0
int __cdecl c3m4_find_special_units_cb_4de2b0(void* obj, void* ctx) {
    const int type = at(obj, 0x1c);
    if (!(at<uint32_t>(obj, 0x18) & 0x10000)) {
        if (type == 0x15) {
            at(ctx, 0x1b4) = at(ctx, 0x1b4) + 1;
            return 1;
        }
        if (type == 0x12) {
            at(obj, 0xbc) = 0;
            input_dispatch(at(obj, 0xc8), 0x20, 0, 0);
            input_dispatch(at(obj, 0xcc), 0x32a, 1, 0);
            at(ctx, 0x1b8) += 1;
            c3m4_check_computer_units_4dfe70(ctx);
            return 1;
        }
        if (type == 0x22) input_dispatch(at(obj, 0xcc), 0x352, 0x4df370, 0);
        return 1;
    }
    if (type == 0x84) {
        bt_log(str_4d(0x578a44));
        const int id = at(obj, 0x10);
        at(ctx, 0x140) = id;
        list_entry_set_flag1_496e90(id);
    } else {
        const char* name = static_cast<const char*>(obj) + 0x100;
        if (strcmpi_crt(name, str_4d(0x578a3c)) == 0) {
            if (at<uint32_t>(ctx, 0x164) >= 8) bt_log(str_4d(0x578a08));
            at(ctx, 0x144 + at(ctx, 0x164) * 4) = at(obj, 0x10);
            at(ctx, 0x164) = at(ctx, 0x164) + 1;
            if (at(obj, 0x1c) == 0x74 || at(obj, 0x1c) == 0x75) {
                list_entry_set_flag1_496e90(at(obj, 0x10));
                c3m4_push_list_194_4dfa00(ctx, at(obj, 0x10));
            } else {
                c3m4_push_list_16c_4dfa40(ctx, at(obj, 0x10));
            }
        } else {
            if (strcmpi_crt(name, str_4d(0x578a00)) != 0) return 1;
            if (at(obj, 0x1c) != 0x74 && at(obj, 0x1c) != 0x75)
                c3m4_push_list_16c_4dfa40(ctx, at(obj, 0x10));
            else
                c3m4_push_list_194_4dfa00(ctx, at(obj, 0x10));
            return 1;
        }
    }
    input_dispatch(at(obj, 0xcc), 0x225, 1, 0);
    input_dispatch(at(obj, 0xcc), 0x41c, 0xc0000, 0);
    input_dispatch(at(obj, 0xcc), 0x228, 0, 0);
    input_dispatch(at(obj, 0xcc), 0x423, 1, 0);
    input_dispatch(at(obj, 0xcc), 0x226, 1, 0);
    return 1;
}
RE_HOOK(0x4de2b0, c3m4_find_special_units_cb_4de2b0, "56 8b 74 24 08 57");

// C3M3 "Destroy PowerStation": setzt Bit 4 in +0x20 der 18 Kraftwerk-Knoten (per Name), löscht Bit 0x40 in +0xc des
// Objekts p+0x168 und Bit 4 beim Knoten "Eggfall01", dann Einrichtung der Hand. Rückgabe wie EAX (Knoten oder 0).
// FUNCTION: STTA 0x4daec0
void* __cdecl c3m3_destroy_power_station_4daec0(void* p) {
    static const uint32_t names[18] = {0x577ce8, 0x577cd4, 0x577cc4, 0x577cb4, 0x577ca4, 0x577c94,
                                       0x577c84, 0x577c74, 0x577c64, 0x577c54, 0x577c44, 0x577c34,
                                       0x577c24, 0x577c14, 0x577c04, 0x577bf4, 0x577be4, 0x577bd8};
    bt_log(str_4d(0x577cf8));
    for (int i = 0; i < 18; ++i) {
        void* n = tree_find_by_key_field_ec_54a410(global_5b7f14_get(), str_4d(names[i]));
        if (n) at<uint32_t>(n, 0x20) |= 4;
    }
    if (at(p, 0x168)) at<uint32_t>(at<void*>(p, 0x168), 0xc) &= 0xffffffbfu;
    void* n = tree_find_by_key_field_ec_54a410(global_5b7f14_get(), str_4d(0x57798c));
    if (n) at<uint32_t>(n, 0x20) &= 0xfffffffbu;
    return c3m3_hand_node_setup_4db680(p);
}
RE_HOOK(0x4daec0, c3m3_destroy_power_station_4daec0, "56 68 f8 7c 57 00 e8 35 6f 05 00");

// Zeichnet ein Viereck (vier Eckpunkte à 0x1c Byte) um die Projektion der Position von Objekt +0xf4 auf den Bildschirm,
// zum Knoten +0x1d8 bzw. +0x1dc (je nach +0x204); Ausgabe über Slot +0xd4 der Tabelle bei g+0x50->+0x74->+8.
// x87 bitgleich (Zwischenwerte bleiben auf dem FPU-Stapel), darum Assembler mit den Originalbefehlen.
// FUNCTION: STTA 0x4dc2f0
__declspec(naked) void __cdecl draw_quad_at_object_4dc2f0(void*) {
    __asm {
        sub esp, 0xa4
        push ebx
        push esi
        mov esi, [esp + 0xb0]
        push edi
        mov eax, [esi + 0xf4]
        push eax
        mov eax, 0x49ad60
        call eax
        add esp, 4
        test eax, eax
        jz Lend
        cmp dword ptr [esi + 0x204], 1
        jnz L1
        mov esi, [esi + 0x1d8]
        jmp L2
    L1:
        mov esi, [esi + 0x1dc]
    L2:
        test esi, esi
        jz Lend
        add eax, 0x20
        mov ecx, [eax]
        mov [esp + 0x18], ecx
        mov edx, [eax + 4]
        mov [esp + 0x1c], edx
        mov eax, [eax + 8]
        mov [esp + 0x20], eax
        fld dword ptr [esp + 0x20]
        fadd dword ptr ds:[0x55c3ec]
        fstp dword ptr [esp + 0x20]
        mov eax, 0x4f0000
        call eax
        mov edi, eax
        push 0x5cee40
        mov [esp + 0x40], edi
        mov ecx, [edi + 0x54]
        mov ebx, [ecx + 8]
        mov eax, 0x53c8f0
        call eax
        lea edx, [esp + 0x28]
        lea ecx, [esp + 0x1c]
        push edx
        push ecx
        push eax
        mov eax, 0x53c760
        call eax
        fld dword ptr [ebx + 0x14]
        fchs
        fcomp dword ptr [esp + 0x3c]
        add esp, 0x10
        fnstsw ax
        test ah, 0x41
        jnz Lend
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [ebx + 0x14]
        mov eax, [edi + 0x50]
        push ebp
        fchs
        fld st(0)
        fmul dword ptr [eax + 0x18]
        fstp dword ptr [esp + 0x18]
        fmul dword ptr [eax + 0x1c]
        fld dword ptr [esp + 0x28]
        fdiv dword ptr [esp + 0x18]
        mov eax, 0x54dd50
        call eax
        mov [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x2c]
        fdiv st(0), st(1)
        mov eax, 0x54dd50
        call eax
        mov [esp + 0x10], eax
        mov edx, [esp + 0x30]
        fild dword ptr [esp + 0x10]
        mov [esp + 0x3c], edx
        lea eax, [esp + 0x48]
        mov edx, 4
        mov cl, 0xff
        fmul st(0), st(1)
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c568]
        mov edi, [esp + 0x38]
        fstp dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c3f0]
    Lloop:
        mov ebp, [esp + 0x34]
        lea ebx, [eax + 4]
        add eax, 0x1c
        dec edx
        mov [ebx], ebp
        mov ebp, [esp + 0x3c]
        mov [ebx + 4], edi
        mov [ebx + 8], ebp
        mov byte ptr [eax - 0x1c], cl
        mov byte ptr [eax - 0x1b], cl
        mov byte ptr [eax - 0x1a], cl
        mov byte ptr [eax - 0x19], cl
        jnz Lloop
        fld dword ptr [esp + 0x4c]
        fsub dword ptr [esp + 0x10]
        push -1
        push 0
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x58]
        fadd st(0), st(1)
        fstp dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x70]
        fsub dword ptr [esp + 0x18]
        mov eax, [esi + 0x10]
        mov [esp + 0x60], eax
        mov ecx, [esi + 0x14]
        mov [esp + 0x64], ecx
        mov ecx, [esp + 0x48]
        fstp dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x74]
        fsub st(0), st(1)
        fstp dword ptr [esp + 0x74]
        mov edx, [esi + 0x10]
        mov [esp + 0x7c], edx
        fld dword ptr [esi + 0x14]
        fadd dword ptr [esi + 0x2c]
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x8c]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0x90]
        fsub st(0), st(1)
        fstp dword ptr [esp + 0x90]
        fld dword ptr [esi + 0x28]
        fadd dword ptr [esi + 0x10]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esi + 0x14]
        fadd dword ptr [esi + 0x2c]
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0xa8]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0xa8]
        fld dword ptr [esp + 0xac]
        fadd st(0), st(1)
        fstp dword ptr [esp + 0xac]
        fstp st(0)
        fld dword ptr [esi + 0x28]
        fadd dword ptr [esi + 0x10]
        fstp dword ptr [esp + 0xb4]
        mov eax, [esi + 0x14]
        mov [esp + 0xb8], eax
        mov eax, [ecx + 0x50]
        mov edx, [eax + 0x74]
        mov ecx, [edx + 8]
        mov edx, [esi + 8]
        push edx
        push 1
        lea edx, [esp + 0x54]
        push 4
        push edx
        push eax
        call dword ptr [ecx + 0xd4]
        add esp, 0x1c
        pop ebp
    Lend:
        pop edi
        pop esi
        pop ebx
        add esp, 0xa4
        ret
    }
}
RE_HOOK(0x4dc2f0, draw_quad_at_object_4dc2f0, "81 ec a4 00 00 00 53 56");

// ---- Paket w13_7
namespace {
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const world_icon_add_4948e0 = re::orig<int __cdecl(int, int, int, int, int)>(0x4948e0);
auto* const global_5b7ff4_get = re::orig<int __cdecl()>(0x4f0370);
auto* const grid_visit_cells_4a6e40 =
    re::orig<void __cdecl(int, int, int, int, int, float, uint32_t, uint32_t)>(0x4a6e40);
auto* const table_instance_new_1f_51ba50 = re::orig<void* __cdecl(int, int, int)>(0x51ba50);

// Wählt aus count Punkten (12 Byte je Punkt) ab tab zufällig einen und schickt ihn p->+0xcc mit Nachricht 0x266.
// Bei p == 0 ist EAX im Original unbestimmt, hier 0.
int send_266_random_point(void* p, uint32_t tab, int count) {
    if (!p) return 0;
    const int r = crt_rand_54e0bf() % count;
    return input_dispatch(at(p, 0xcc), 0x266, static_cast<int>(tab) + (r + r * 2) * 4, 0);
}

// Zufälliger belegter Platz im Array ab arr_off (Anzahl bei cnt_off), Log, assign(p, Wert), danach Platz leeren.
template <class F>
int free_random_slot(void* p, int cnt_off, int arr_off, uint32_t fmt, F assign) {
    const uint32_t n = at<uint32_t>(p, cnt_off);
    if (!n) return 0;
    uint32_t i = static_cast<uint32_t>(crt_rand_54e0bf()) % n;
    uint32_t k = 0;
    while (at(p, arr_off + i * 4) == 0 && k < n) {
        ++k;
        if (++i >= n) i = 0;
    }
    if (!at(p, arr_off + i * 4)) return 0;
    bt_log(str_4d(fmt), i);
    const int r = assign(p, at(p, arr_off + i * 4));
    at(p, arr_off + i * 4) = 0;
    return r;
}
}  // namespace

// Schickt p3->+0xcc die Nachricht 0x266 mit einem zufälligen von 7 Punkten ab 0x576578 (12 Byte je Punkt).
// FUNCTION: STTA 0x4dcc10
int __cdecl send_266_random_point7_4dcc10(int, int, void* p) {
    return send_266_random_point(p, 0x576578, 7);
}
RE_HOOK(0x4dcc10, send_266_random_point7_4dcc10, "56 8b 74 24 10 85 f6 74 2e");

// Wie 4dcc10 mit 3 Punkten ab 0x5765d0.
// FUNCTION: STTA 0x4dcc50
int __cdecl send_266_random_point3_4dcc50(int, int, void* p) {
    return send_266_random_point(p, 0x5765d0, 3);
}
RE_HOOK(0x4dcc50, send_266_random_point3_4dcc50, "56 8b 74 24 10 85 f6 74 2e");

// C3M4 "Spawn consort": schickt einem zufälligen Eintrag aus +0x1d8 (Anzahl +0x1e4) die Nachricht 0x341 (0x12).
// FUNCTION: STTA 0x4dfcd0
int __cdecl c3m4_send_341_random_consort_4dfcd0(void* p) {
    uint32_t* g = global_5b8374_addr();
    const int r = bt_log(str_4d(0x57901c));
    if (!g) return r;
    const uint32_t i = static_cast<uint32_t>(crt_rand_54e0bf()) % at<uint32_t>(p, 0x1e4);
    void* o = send_11a_49ad60(at(p, 0x1d8 + i * 4));
    if (!o) return 0;
    return input_dispatch(at(o, 0xcc), 0x341, 0x12, 0);
}
RE_HOOK(0x4dfcd0, c3m4_send_341_random_consort_4dfcd0, "56 e8 ca 1b 01 00 68 1c 90 57 00");

// C1M7 "Initialise Event icons": +0x6c/+0x70 = -1, dann zwei Weltsymbole (Knoten 0x570d4c bzw. "RZone").
// FUNCTION: STTA 0x4d0e50
int __cdecl c1m7_init_event_icons_4d0e50(void* p) {
    bt_log(str_4d(0x575354));
    at(p, 0x6c) = -1;
    at(p, 0x70) = -1;
    at(p, 0x6c) = world_icon_add_4948e0(2, 0, 0, foreach_result_488110(g_node_5d20fc, 0x570d4c) + 0x10, 0);
    const int r = world_icon_add_4948e0(0, 0, 0, foreach_result_488110(g_node_5d20fc, 0x56ddcc) + 0x10, 0);
    at(p, 0x70) = r;
    return r;
}
RE_HOOK(0x4d0e50, c1m7_init_event_icons_4d0e50, "56 57 68 54 53 57 00 e8 a4 0f 06 00");

// C3M4: freien Patrouillenknoten aus dem Array +0x294 (Anzahl +0x304) zufällig zuweisen und den Platz leeren.
// FUNCTION: STTA 0x4df7e0
int __cdecl c3m4_free_random_patrol_node_4df7e0(void* p) {
    return free_random_slot(p, 0x304, 0x294, 0x578ec4, assign_slot_294_4df690);
}
RE_HOOK(0x4df7e0, c3m4_free_random_patrol_node_4df7e0, "56 57 8b 7c 24 0c 8b 87 04 03 00 00");

// C3M4: wie 4df7e0 für Bounce-Knoten (Array +0x2e8, Anzahl +0x310).
// FUNCTION: STTA 0x4df8f0
int __cdecl c3m4_free_random_bounce_node_4df8f0(void* p) {
    return free_random_slot(p, 0x310, 0x2e8, 0x578f04, assign_slot_2e8_4df770);
}
RE_HOOK(0x4df8f0, c3m4_free_random_bounce_node_4df8f0, "56 57 8b 7c 24 0c 8b 87 10 03 00 00");

// C3M4 "Update battle nodes": die vier Einträge ab +0x1c8 bekommen je einen zufälligen Knoten aus +0x208 (Anzahl
// +0x300). Rückgabe 0 (EAX = Schleifenzähler am Ende).
// FUNCTION: STTA 0x4ded30
int __cdecl c3m4_update_battle_nodes_4ded30(void* p) {
    bt_log(str_4d(0x578d9c));
    for (int k = 0; k < 4; ++k) {
        const int id = at(p, 0x1c8 + k * 4);
        if (!id) continue;
        void* o = send_11a_49ad60(id);
        if (!o) continue;
        const uint32_t i = static_cast<uint32_t>(crt_rand_54e0bf()) % at<uint32_t>(p, 0x300);
        input_dispatch(at(o, 0xcc), 0x266, at(p, 0x208 + i * 4) + 0x10, 0);
        input_dispatch(at(o, 0xcc), 0x361, static_cast<int>(i), 0);
        bt_log(str_4d(0x578cbc), at(o, 0x10), i);
    }
    return 0;
}
RE_HOOK(0x4ded30, c3m4_update_battle_nodes_4ded30, "53 55 56 57 68 9c 8d 57 00");

// Zwei Rasterabfragen (Rückrufe 0x4d2040 und 0x4d20e0) um Punkt 0x574c68 bzw. 0x574c78, Radius 40.0, an Einheit +0x8c.
// Kontext {p, Ergebnis}. Rückgabe: Ergebnis, bei 1 nur wenn +0xc4 != 0.
// FUNCTION: STTA 0x4d1f90
int __cdecl grid_zone_query_4d1f90(void* p) {
    void* o = send_11a_49ad60(at(p, 0x8c));
    if (!o) return 0;
    int ctx[2] = {reinterpret_cast<int>(p), 0};
    at(p, 0xc4) = 0;
    grid_visit_cells_4a6e40(0x4d2040, reinterpret_cast<int>(ctx), global_5b7ff4_get(), reinterpret_cast<int>(o),
                            0x574c68, 40.0f, 0x400000, 0x10140cc);
    grid_visit_cells_4a6e40(0x4d20e0, reinterpret_cast<int>(ctx), global_5b7ff4_get(), reinterpret_cast<int>(o),
                            0x574c78, 40.0f, 0x400000, 0x10140cc);
    if (ctx[1] != 1) return ctx[1];
    return at(p, 0xc4) != 0 ? 1 : 0;
}
RE_HOOK(0x4d1f90, grid_zone_query_4d1f90, "83 ec 08 56 57 8b 7c 24 14");

// C3M4 "Initialise Event icons": Felder ab +0x8c auf -1, zwei Weltsymbole, danach die Liste 0x56dd80 durchlaufen
// (Rückruf 0x4de690).
// FUNCTION: STTA 0x4de4d0
int __cdecl c3m4_init_event_icons_4de4d0(void* p) {
    bt_log(str_4d(0x578a60));
    at(p, 0x8c) = -1;
    at(p, 0x90) = -1;
    at(p, 0x94) = -1;
    for (int i = 0; i < 8; ++i) at(p, 0x98 + i * 4) = -1;
    for (int i = 0; i < 8; ++i) at(p, 0xc4 + i * 4) = -1;
    for (int i = 0; i < 10; ++i) at(p, 0xe8 + i * 4) = -1;
    for (int i = 0; i < 8; ++i) at(p, 0x114 + i * 4) = -1;
    at(p, 0x90) = world_icon_add_4948e0(0, 0, 0, foreach_result_488110(g_node_5d20fc, 0x56fc4c) + 0x10, 0);
    at(p, 0x94) = world_icon_add_4948e0(0, 0, 0, 0x578200, 0);
    return list_foreach_named_488170(g_node_5d20fc, str_4d(0x56dd80), 0x4de690, reinterpret_cast<int>(p));
}
RE_HOOK(0x4de4d0, c3m4_init_event_icons_4de4d0, "56 57 68 60 8a 57 00 e8 24 39 05 00");

// C3M3 Truck-Ereignis (code 2: zum Abholen der Studenten, 4: bereit, 0x10: zur Rückholung). Sonst Rückgabe code - 0x10.
// FUNCTION: STTA 0x4d9fd0
int __cdecl c3m3_truck_event_4d9fd0(int, void* p, int code) {
    if (code == 2) {
        bt_log(str_4d(0x5778b4));
        at<uint32_t>(p, 0x10) |= 2;
        void* e = table_instance_new_1f_51ba50(at(p, 0x40), 0, 0);
        at(p, 0x6c) = reinterpret_cast<int>(e);
        field30_exchangef_51cbf0(e, 0x3f200000);
        c3m3_truck_attach_4dc0e0(p, 9);
        const int r = c3m3_enable_truck_4dc540(p, 0);
        at(p, 0x9c) = 0;
        return r;
    }
    if (code == 4) {
        bt_log(str_4d(0x5778dc));
        at<uint32_t>(p, 0x10) |= 4;
        c3m3_truck_release_4dc160(p);
        const int r = c3m3_enable_truck_passengers_4dc7d0(p);
        at(p, 0x9c) = 0;
        return r;
    }
    if (code != 0x10) return code - 0x10;
    bt_log(str_4d(0x577904));
    at<uint32_t>(p, 0x10) |= 0x10;
    void* e = table_instance_new_1f_51ba50(at(p, 0x44), 0, 0);
    at(p, 0x70) = reinterpret_cast<int>(e);
    field30_exchangef_51cbf0(e, 0);
    c3m3_truck_attach_4dc0e0(p, 10);
    const int r = c3m3_enable_truck_4dc540(p, 1);
    at(p, 0x9c) = 0;
    return r;
}
RE_HOOK(0x4d9fd0, c3m3_truck_event_4d9fd0, "8b 44 24 0c 56 83 e8 02 74 78");

// Ab hier x87 bitgleich als Assembler (Zwischenwerte im FPU-Stapel, Argumentslots werden überschrieben).

// Zeitgeber +0x50 (Schwelle 0x55c780): bei Ablauf für vier Einträge ab +0xc8 (nicht 0) Wert +0xd8.. = 15.0 + rand *
// Faktoren, dann field70_set_reciprocal_53f2c0(Eintrag, Wert).
// FUNCTION: STTA 0x4d2950
__declspec(naked) void __cdecl icon_timers_tick_4_4d2950(void*) {
    __asm {
        push esi
        mov esi, [esp + 8]
        mov eax, 0x533f00
        call eax
        fadd dword ptr [esi + 0x50]
        fst dword ptr [esi + 0x50]
        fcomp dword ptr ds:[0x55c780]
        fnstsw ax
        test ah, 1
        jnz Lend
        push edi
        mov dword ptr [esi + 0x50], 0
        add esi, 0xd8
        mov edi, 4
    L1:
        mov eax, [esi - 0x10]
        test eax, eax
        jz L3
        mov dword ptr [esi], 0x41700000
        mov eax, 0x54e0bf
        call eax
        mov [esp + 0xc], eax
        fild dword ptr [esp + 0xc]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c564]
        fadd dword ptr [esi]
        fst dword ptr [esp + 0xc]
        fstp dword ptr [esi]
        mov eax, [esp + 0xc]
        mov ecx, [esi - 0x10]
        push eax
        push ecx
        mov eax, 0x53f2c0
        call eax
        add esp, 8
    L3:
        add esi, 4
        dec edi
        jnz L1
        pop edi
    Lend:
        pop esi
        ret
    }
}
RE_HOOK(0x4d2950, icon_timers_tick_4_4d2950, "56 8b 74 24 08 e8 a6 15 06 00");

// Wie 4d2950 mit Zeitgeber +0x364, zwei Einträgen ab +0x368 und Werten ab +0x370.
// FUNCTION: STTA 0x4d4ff0
__declspec(naked) void __cdecl icon_timers_tick_2_4d4ff0(void*) {
    __asm {
        push esi
        mov esi, [esp + 8]
        mov eax, 0x533f00
        call eax
        fadd dword ptr [esi + 0x364]
        fst dword ptr [esi + 0x364]
        fcomp dword ptr ds:[0x55c780]
        fnstsw ax
        test ah, 1
        jnz Lend
        push edi
        mov dword ptr [esi + 0x364], 0
        add esi, 0x370
        mov edi, 2
    L1:
        mov eax, [esi - 8]
        test eax, eax
        jz L3
        mov dword ptr [esi], 0x41700000
        mov eax, 0x54e0bf
        call eax
        mov [esp + 0xc], eax
        fild dword ptr [esp + 0xc]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c564]
        fadd dword ptr [esi]
        fst dword ptr [esp + 0xc]
        fstp dword ptr [esi]
        mov eax, [esp + 0xc]
        mov ecx, [esi - 8]
        push eax
        push ecx
        mov eax, 0x53f2c0
        call eax
        add esp, 8
    L3:
        add esi, 4
        dec edi
        jnz L1
        pop edi
    Lend:
        pop esi
        ret
    }
}
RE_HOOK(0x4d4ff0, icon_timers_tick_2_4d4ff0, "56 8b 74 24 08 e8 06 ef 05 00");

// Legt für drei Punkte ab 0x574a88 (12 Byte, z + 0x55c384) je einen Effekt an (global_5b7f14_get, Größe rand-abhängig),
// trägt ihn in die Liste ein (list_d0_add_entry_538f00, Ergebnis nach +0x128..) und setzt den Rückruf 0x4d3160.
// Nur für Einträge, deren Vorbedingung bei +0xc8.. nicht 0 ist.
// FUNCTION: STTA 0x4d3070
__declspec(naked) void __cdecl spawn_effects_table_4d3070(void*) {
    __asm {
        sub esp, 0x1c
        push ebx
        mov ebx, [esp + 0x24]
        push esi
        push edi
        mov dword ptr [esp + 0x18], 0
        mov dword ptr [esp + 0x1c], 0
        mov dword ptr [esp + 0x20], 0
        mov dword ptr [esp + 0x24], 0x3f800000
        mov esi, 0x574a88
        lea edi, [ebx + 0x128]
    L1:
        mov eax, [edi - 0x60]
        test eax, eax
        jz L3
        mov eax, esi
        mov ecx, [eax]
        mov [esp + 0xc], ecx
        mov edx, [eax + 4]
        mov [esp + 0x10], edx
        mov eax, [eax + 8]
        mov [esp + 0x14], eax
        fld dword ptr [esp + 0x14]
        fadd dword ptr ds:[0x55c384]
        fstp dword ptr [esp + 0x14]
        mov eax, 0x54e0bf
        call eax
        mov [esp + 0x2c], eax
        mov edx, [ebx + 0x124]
        fild dword ptr [esp + 0x2c]
        push 0x180a88
        push 0
        push 0x3f800000
        lea ecx, [esp + 0x18]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c308]
        fadd dword ptr ds:[0x55c3f4]
        fstp dword ptr [esp + 0x38]
        mov eax, [esp + 0x38]
        push eax
        push eax
        push ecx
        push edx
        mov eax, 0x4f0080
        call eax
        push eax
        mov eax, 0x538f00
        call eax
        add esp, 0x20
        mov [edi], eax
        test eax, eax
        jz L3
        push ebx
        push 0x4d3160
        push eax
        mov eax, 0x538ee0
        call eax
        add esp, 0xc
    L3:
        add esi, 0xc
        add edi, 4
        cmp esi, 0x574ab8
        jb L1
        pop edi
        pop esi
        pop ebx
        add esp, 0x1c
        ret
    }
}
RE_HOOK(0x4d3070, spawn_effects_table_4d3070, "83 ec 1c 53 8b 5c 24 24 56 57");

// Wie 4d3070 mit Punkten ab 0x575bb0 (bis 0x575bc8), Ziel +0x35c.., Vorbedingung +0x368.., Rückruf 0x4d5220, Basis
// +0x358.
// FUNCTION: STTA 0x4d5130
__declspec(naked) void __cdecl spawn_effects_table_4d5130(void*) {
    __asm {
        sub esp, 0x1c
        push ebx
        mov ebx, [esp + 0x24]
        push esi
        push edi
        mov dword ptr [esp + 0x18], 0
        mov dword ptr [esp + 0x1c], 0
        mov dword ptr [esp + 0x20], 0
        mov dword ptr [esp + 0x24], 0x3f800000
        mov esi, 0x575bb0
        lea edi, [ebx + 0x35c]
    L1:
        mov eax, [edi + 0xc]
        test eax, eax
        jz L3
        mov eax, esi
        mov ecx, [eax]
        mov [esp + 0xc], ecx
        mov edx, [eax + 4]
        mov [esp + 0x10], edx
        mov eax, [eax + 8]
        mov [esp + 0x14], eax
        fld dword ptr [esp + 0x14]
        fadd dword ptr ds:[0x55c384]
        fstp dword ptr [esp + 0x14]
        mov eax, 0x54e0bf
        call eax
        mov [esp + 0x2c], eax
        mov edx, [ebx + 0x358]
        fild dword ptr [esp + 0x2c]
        push 0x180a88
        push 0
        push 0x3f800000
        lea ecx, [esp + 0x18]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c308]
        fadd dword ptr ds:[0x55c3f4]
        fstp dword ptr [esp + 0x38]
        mov eax, [esp + 0x38]
        push eax
        push eax
        push ecx
        push edx
        mov eax, 0x4f0080
        call eax
        push eax
        mov eax, 0x538f00
        call eax
        add esp, 0x20
        mov [edi], eax
        test eax, eax
        jz L3
        push ebx
        push 0x4d5220
        push eax
        mov eax, 0x538ee0
        call eax
        add esp, 0xc
    L3:
        add esi, 0xc
        add edi, 4
        cmp esi, 0x575bc8
        jb L1
        pop edi
        pop esi
        pop ebx
        add esp, 0x1c
        ret
    }
}
RE_HOOK(0x4d5130, spawn_effects_table_4d5130, "83 ec 1c 53 8b 5c 24 24 56 57");

// Pulsierende Helligkeit des Objekts +0x164 (Zeit +0xa8; bei Bit 0x80 in +8 Zufall, sonst Kosinus), nach oben und unten
// begrenzt, mal Wert +0x144 der Vorlage (+0xdc) nach +0x134, Bit 0x2000000 in +0xc gesetzt.
// FUNCTION: STTA 0x4da940
__declspec(naked) void __cdecl light_pulse_update_4da940(void*) {
    __asm {
        push esi
        mov esi, [esp + 8]
        mov eax, [esi + 0x164]
        test eax, eax
        jz Lend
        mov eax, 0x533f10
        call eax
        fadd dword ptr [esi + 0xa8]
        fstp dword ptr [esp + 8]
        mov eax, [esp + 8]
        mov [esi + 0xa8], eax
        mov al, byte ptr [esi + 8]
        test al, 0x80
        jz Lb
        mov eax, 0x54e0bf
        call eax
        mov [esp + 8], eax
        fild dword ptr [esp + 8]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c5b8]
        jmp Lc
    Lb:
        fld dword ptr [esp + 8]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 0x41
        jnz Ld
        fld dword ptr [esp + 8]
        fsub dword ptr ds:[0x55c358]
        fstp dword ptr [esi + 0xa8]
    Ld:
        fld dword ptr [esi + 0xa8]
        fmul dword ptr ds:[0x55c308]
        fmul dword ptr ds:[0x55c47c]
        fcos
        fadd dword ptr ds:[0x55c30c]
        fmul dword ptr ds:[0x55c320]
        fsubr dword ptr ds:[0x55c5b8]
    Lc:
        fcom dword ptr ds:[0x55c5b8]
        fnstsw ax
        test ah, 0x41
        jnz Lend2
        fstp st(0)
        fld dword ptr ds:[0x55c5b8]
    Lend2:
        test byte ptr [esi + 8], 0x80
        jz Lf
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 1
        jz Lh
        fstp st(0)
        fld dword ptr ds:[0x55c324]
        jmp Lh
    Lf:
        fcom dword ptr ds:[0x55c418]
        fnstsw ax
        test ah, 1
        jz Lh
        fstp st(0)
        fld dword ptr ds:[0x55c418]
    Lh:
        mov eax, [esi + 0x164]
        mov ecx, [eax + 0xdc]
        fmul dword ptr [ecx + 0x144]
        fstp dword ptr [eax + 0x134]
        mov esi, [esi + 0x164]
        or dword ptr [esi + 0xc], 0x2000000
    Lend:
        pop esi
        ret
    }
}
RE_HOOK(0x4da940, light_pulse_update_4da940, "56 8b 74 24 08 8b 86 64 01 00 00");

// C3M3 "Create egg fall explosion": baut aus Position p3 (3 Floats) und Skalierung f einen 0x44-Byte-Block auf
// (Typ 0x47, 0x2d, 2, zufällige Streuung) und schickt ihn über global_5b7ef8_get mit Nachricht 0x1c13.
// FUNCTION: STTA 0x4dbca0
__declspec(naked) void __cdecl c3m3_egg_fall_explosion_4dbca0(int, int, void*, float) {
    __asm {
        fld dword ptr [esp + 0x10]
        sub esp, 0x44
        push esi
        sub esp, 8
        fstp qword ptr [esp]
        push 0x577f14
        mov eax, 0x531e00
        call eax
        mov esi, [esp + 0x60]
        add esp, 0xc
        test esi, esi
        jz Lend
        fld dword ptr [esp + 0x58]
        fmul dword ptr ds:[0x55c554]
        push edi
        mov ecx, 0x11
        xor eax, eax
        lea edi, [esp + 8]
        rep stosd
        fstp dword ptr [esp + 0x14]
        mov dword ptr [esp + 8], 0x47
        mov dword ptr [esp + 0xc], 0x2d
        mov dword ptr [esp + 0x10], 2
        mov eax, 0x54e0bf
        call eax
        cdq
        mov ecx, 0x64
        mov dword ptr [esp + 0x20], 0x40400000
        idiv ecx
        mov eax, [esi + 4]
        mov ecx, [esi + 8]
        mov dword ptr [esp + 0x18], 0x3f000000
        mov dword ptr [esp + 0x1c], 0x3f800000
        mov [esp + 0x38], eax
        mov [esp + 0x3c], ecx
        mov [esp + 0x58], edx
        mov edx, [esi]
        fild dword ptr [esp + 0x58]
        mov [esp + 0x34], edx
        fmul dword ptr ds:[0x55c370]
        fadd dword ptr ds:[0x55c30c]
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x14]
        mov eax, 0x54e0bf
        call eax
        cdq
        mov ecx, 0x64
        push 0
        idiv ecx
        lea eax, [esp + 0xc]
        mov dword ptr [esp + 0x34], 0x3f000000
        push eax
        push 0x1c13
        mov [esp + 0x64], edx
        mov edx, [esp + 0x68]
        fild dword ptr [esp + 0x64]
        mov [esp + 0x38], edx
        fmul dword ptr ds:[0x55c370]
        fadd dword ptr ds:[0x55c30c]
        fadd st(0), st(0)
        fadd dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0x48]
        mov eax, 0x4effc0
        call eax
        push eax
        mov eax, 0x5381c0
        call eax
        add esp, 0x10
        pop edi
    Lend:
        pop esi
        add esp, 0x44
        ret
    }
}
RE_HOOK(0x4dbca0, c3m3_egg_fall_explosion_4dbca0, "d9 44 24 10 83 ec 44 56 83 ec 08");

// C3M3 "Initialise Event icons": +0xcc/+0xd0/+0xd4 = -1, dann je ein Weltsymbol an Knoten 0x5690b8 (Flag 1),
// 0x5746e4 und 0x56fc48 (Position, z + 0x55c30c).
// FUNCTION: STTA 0x4da540
__declspec(naked) void __cdecl c3m3_init_event_icons_4da540(void*) {
    __asm {
        sub esp, 0xc
        push esi
        push edi
        push 0x5779e0
        mov eax, 0x531e00
        call eax
        mov esi, [esp + 0x1c]
        or eax, 0xffffffff
        push 0x5690b8
        lea edi, [esi + 0xcc]
        mov ecx, edi
        mov [ecx], eax
        mov [ecx + 4], eax
        mov [ecx + 8], eax
        mov edx, dword ptr ds:[0x5d20fc]
        push edx
        mov eax, 0x488110
        call eax
        add eax, 0x10
        push 1
        mov ecx, [eax]
        mov [esp + 0x18], ecx
        lea ecx, [esp + 0x18]
        mov edx, [eax + 4]
        push ecx
        mov [esp + 0x20], edx
        push 0
        mov eax, [eax + 8]
        push 0
        mov [esp + 0x2c], eax
        push 0
        fld dword ptr [esp + 0x30]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x30]
        mov eax, 0x4948e0
        call eax
        mov [edi], eax
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x5746e4
        push edx
        mov eax, 0x488110
        call eax
        add eax, 0x10
        push 0
        mov ecx, [eax]
        mov [esp + 0x34], ecx
        lea ecx, [esp + 0x34]
        mov edx, [eax + 4]
        push ecx
        mov [esp + 0x3c], edx
        push 0
        mov eax, [eax + 8]
        push 0
        mov [esp + 0x48], eax
        push 0
        fld dword ptr [esp + 0x4c]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x4c]
        mov eax, 0x4948e0
        call eax
        mov [esi + 0xd0], eax
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x56fc48
        push edx
        mov eax, 0x488110
        call eax
        add eax, 0x10
        add esp, 0x44
        mov ecx, [eax]
        push 0
        mov [esp + 0xc], ecx
        lea ecx, [esp + 0xc]
        mov edx, [eax + 4]
        push ecx
        mov [esp + 0x14], edx
        push 0
        mov eax, [eax + 8]
        push 0
        mov [esp + 0x20], eax
        push 0
        fld dword ptr [esp + 0x24]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x24]
        mov eax, 0x4948e0
        call eax
        add esp, 0x14
        mov [esi + 0xd4], eax
        pop edi
        pop esi
        add esp, 0xc
        ret
    }
}
RE_HOOK(0x4da540, c3m3_init_event_icons_4da540, "83 ec 0c 56 57 68 e0 79 57 00");

// C1M7: Licht +0xf8 ausblenden: Zeit +0x1c += dt, Höhe z über grid_tri_height_544540, Helligkeit (0x55c8a4 - Zeit) *
// 0x55c8a0, nach unten auf g_volume_min begrenzt, in +0x114 und (mal Werte +0x138..0x144 der Vorlage) nach
// +0x128..0x134; ist Bit 0x10000 in *p nicht gesetzt: c1m7_send_zim_to_exit_4d2900.
// FUNCTION: STTA 0x4d27d0
__declspec(naked) void __cdecl c1m7_light_fade_4d27d0(void*, float) {
    __asm {
        sub esp, 0xc
        push esi
        mov esi, [esp + 0x14]
        mov eax, [esi + 0xf8]
        test eax, eax
        jz Lend
        fld dword ptr [esp + 0x18]
        fadd dword ptr [eax + 0x1c]
        fstp dword ptr [eax + 0x1c]
        mov eax, [esi + 0xf8]
        add eax, 0x18
        mov ecx, [eax]
        mov [esp + 4], ecx
        lea ecx, [esp + 4]
        mov edx, [eax + 4]
        push ecx
        mov [esp + 0xc], edx
        mov eax, [eax + 8]
        mov [esp + 0x10], eax
        mov eax, 0x4f0080
        call eax
        push eax
        mov eax, 0x544540
        call eax
        mov edx, [esi + 0xf8]
        mov eax, [esp + 0x14]
        fld dword ptr ds:[0x55c8a4]
        mov [edx + 0x20], eax
        mov ecx, [esi + 0xf8]
        add esp, 8
        fsub dword ptr [ecx + 0x1c]
        fcom dword ptr ds:[0x55c6b8]
        fnstsw ax
        test ah, 1
        jz Lpop
        fmul dword ptr ds:[0x55c8a0]
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 1
        jz L2
        fstp st(0)
        fld dword ptr ds:[0x55c324]
    L2:
        fst dword ptr [esi + 0x114]
        mov edx, [ecx + 0xdc]
        fld st(0)
        fmul dword ptr [edx + 0x138]
        fstp dword ptr [ecx + 0x128]
        mov eax, [esi + 0xf8]
        fld st(0)
        mov ecx, [eax + 0xdc]
        fmul dword ptr [ecx + 0x13c]
        fstp dword ptr [eax + 0x12c]
        mov eax, [esi + 0xf8]
        fld st(0)
        mov edx, [eax + 0xdc]
        fmul dword ptr [edx + 0x140]
        fstp dword ptr [eax + 0x130]
        mov eax, [esi + 0xf8]
        mov ecx, [eax + 0xdc]
        fmul dword ptr [ecx + 0x144]
        fstp dword ptr [eax + 0x134]
        mov eax, [esi + 0xf8]
        mov ecx, [eax + 0xc]
        or ecx, 0x2000000
        mov [eax + 0xc], ecx
        mov eax, [esi]
        test eax, 0x10000
        jnz Lend
        push esi
        mov eax, 0x4d2900
        call eax
        add esp, 4
        pop esi
        add esp, 0xc
        ret
    Lpop:
        fstp st(0)
    Lend:
        pop esi
        add esp, 0xc
        ret
    }
}
RE_HOOK(0x4d27d0, c1m7_light_fade_4d27d0, "83 ec 0c 56 8b 74 24 14");

// ---- Paket w14_7: Missionsschritte C1M7, C3M2, C3M3, C3M4 (Anlegen und Entfernen von Einheiten, Zustandswechsel)
// 0x4d2330 und 0x4d6d70 sind weiter unten nachgebaut (Paket w15_6), hier nur vorab deklariert.
int __cdecl fn_4d2330(void* p, int lo, int hi);
int __cdecl fn_4d6d70(void* p, int arg);
namespace {
auto* const global_5b859c_addr = re::orig<uint8_t* __cdecl()>(0x4f1e20);
auto* const global_5b7ef0_get = re::orig<int __cdecl()>(0x4eff90);
auto* const locale_get_string_offset = re::orig<const char* __cdecl(int, int)>(0x401740);
auto* const camera_control_setup_4f18b0 =
    re::orig<int __cdecl(const void*, const void*, const void*, const void*, float)>(0x4f18b0);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const send_72b_4add70 = re::orig<int __cdecl(const char*, int)>(0x4add70);
auto* const fn_4f2740 =
    re::orig<void* __cdecl(int, int, int, const char*, const void*, const void*, void*, int, int, int)>(0x4f2740);
auto* const strcpy_at_100_49b310 = re::orig<int __cdecl(void*, const char*)>(0x49b310);
auto* const sound_stream_close_then_play_8_4f2350 = re::orig<int __cdecl(int, void*)>(0x4f2350);
auto* const unit_slot_assign_4f1fa0 = re::orig<int __cdecl(int)>(0x4f1fa0);
auto* const fn_4dbb60 = re::orig<int __cdecl(int, void*, const void*, float)>(0x4dbb60);
auto* const c3m3_egg_fall_explosion_4dbca0_p =
    reinterpret_cast<decltype(re::orig<int __cdecl(int, void*, const void*, float)>(0))>(0x4dbca0);
auto* const c3m3_destroy_power_station_4daec0_p = reinterpret_cast<decltype(re::orig<int __cdecl(void*)>(0))>(0x4daec0);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const file_load_dispatch_wrapper_545d20 = re::orig<int __cdecl(const char*, void*, int*, float)>(0x545d20);
auto* const dynamic_object_create_5400b0 = re::orig<void* __cdecl(int, int, int, int, const void*, int)>(0x5400b0);
auto* const units_collect_21c_4f1740 = re::orig<int __cdecl()>(0x4f1740);
auto* const sound_play_plain_volume_4f4c10 = re::orig<int __cdecl(int, const void*)>(0x4f4c10);
auto* const fn_48f060 = re::orig<int __cdecl(int, int, int, int, int, int, int, int)>(0x48f060);
auto* const c1m7_make_strike_team_non_passive_4d1e10_p =
    reinterpret_cast<decltype(re::orig<int __cdecl(void*)>(0))>(0x4d1e10);
auto* const timer_ms_add_e0_537530 = re::orig<void* __cdecl(int, int, int*, int)>(0x537530);
const float& g_float_576824 = re::global<const float>(0x576824);
const float& const_55c34c = re::global<const float>(0x55c34c);

const void* addr_4d(uint32_t a) {
    return reinterpret_cast<const void*>(a);
}
uint32_t u32_4d(uint32_t a) {
    return *reinterpret_cast<const uint32_t*>(a);
}

// Legt eine Figur an (0x4f2740 mit Name und zwei Werten), merkt Objekt in +off_obj und Kennung in +off_id und setzt
// den Kurznamen (0x49b310). Rückgabe wie EAX: 0 oder Ergebnis von strcpy_at_100.
int create_npc_4d(void* p, int a, int b, int c, uint32_t name, uint32_t s1, uint32_t s2, int off_obj, int off_id,
                  uint32_t nick) {
    void* o = fn_4f2740(a, b, c, str_4d(name), addr_4d(s1), addr_4d(s2), send_11b_49adc0(), 0, 1, 0);
    at<void*>(p, off_obj) = o;
    if (!o) return 0;
    const int id = at(o, 0x40);
    at(p, off_id) = id;
    void* r = send_11a_49ad60(id);
    if (!r) return 0;
    return strcpy_at_100_49b310(r, str_4d(nick));
}

// Entfernt eine angelegte Figur: Flags +0x18 |= 0xc00000, Nachricht 0x225, Objekt freigeben, Bit 0 in p[off_flags]
// setzen. Rückgabe wie EAX: 0 oder die neuen Flags.
int release_npc_4d(void* p, int off_id, int off_obj, int off_flags) {
    uint8_t* r = static_cast<uint8_t*>(send_11a_49ad60(at(p, off_id)));
    if (!r) return 0;
    at<uint32_t>(r, 0x18) |= 0xc00000;
    input_dispatch(at(r, 0xcc), 0x225, 0, 0);
    const int o = at(p, off_obj);
    if (!o) return 0;
    unit_slot_assign_4f1fa0(o);
    const int f = at(p, off_flags) | 1;
    at(p, off_flags) = f;
    return f;
}
}  // namespace
int __cdecl fn_4d4170(int a, void* p);  // Nachbau unten (Paket w18_3)

// C3M4: Figur "Cheng" anlegen (Objekt +0x168, Kennung +0x140).
// FUNCTION: STTA 0x4dff20
int __cdecl c3m4_create_cheng_4dff20(void* p) {
    return create_npc_4d(p, 0x84, 0x6b, 8, 0x577f50, 0x5b7b60, 0x5781d0, 0x168, 0x140, 0x577f48);
}
RE_HOOK(0x4dff20, c3m4_create_cheng_4dff20, "e8 9b ae fb ff 6a 00 6a 01 6a 00 50");

// FUNCTION: STTA 0x4de200
int __cdecl c3m4_create_in_game_units_4de200(void* p) {
    bt_log(str_4d(0x578908));
    return c3m4_create_cheng_4dff20(p);
}
RE_HOOK(0x4de200, c3m4_create_in_game_units_4de200, "68 08 89 57 00 e8 f6 3b 05 00");

// C3M3: Figur "Cheng" anlegen (Objekt +0xfc, Kennung +0xf0).
// FUNCTION: STTA 0x4dbdb0
int __cdecl c3m3_create_cheng_4dbdb0(void* p) {
    return create_npc_4d(p, 0x84, 0x6b, 8, 0x577f50, 0x576340, 0x576350, 0xfc, 0xf0, 0x577f48);
}
RE_HOOK(0x4dbdb0, c3m3_create_cheng_4dbdb0, "e8 0b f0 fb ff 6a 00 6a 01 6a 00 50");

// C1M7: Figur "Naomi DeSilva" anlegen (Objekt +0xc0, Kennung +0x88).
// FUNCTION: STTA 0x4d3620
int __cdecl c1m7_create_naomi_desilva_4d3620(void* p) {
    return create_npc_4d(p, 0x86, 0x6d, 0, 0x575b5c, 0x574ba8, 0x574bb8, 0xc0, 0x88, 0x575b54);
}
RE_HOOK(0x4d3620, c1m7_create_naomi_desilva_4d3620, "e8 9b 77 fc ff 6a 00 6a 01 6a 00 50");

// FUNCTION: STTA 0x4d3270
int __cdecl release_npc_88_c0_4d3270(void* p) {
    return release_npc_4d(p, 0x88, 0xc0, 4);
}
RE_HOOK(0x4d3270, release_npc_88_c0_4d3270, "56 8b 74 24 08 8b 86 88 00 00 00 50");

// FUNCTION: STTA 0x4db730
int __cdecl release_npc_f0_fc_4db730(void* p) {
    return release_npc_4d(p, 0xf0, 0xfc, 0x18);
}
RE_HOOK(0x4db730, release_npc_f0_fc_4db730, "56 8b 74 24 08 8b 86 f0 00 00 00 50");

// C3M4: wie release_npc, dazu Nachricht 0x423 und danach c3m4_set_camera_crew_ability(p, 1). Kennung +0x140, Objekt
// +0x168.
// FUNCTION: STTA 0x4dfd30
int __cdecl release_npc_140_168_4dfd30(void* p) {
    uint8_t* r = static_cast<uint8_t*>(send_11a_49ad60(at(p, 0x140)));
    if (r) {
        at<uint32_t>(r, 0x18) |= 0xc00000;
        input_dispatch(at(r, 0xcc), 0x225, 0, 0);
        input_dispatch(at(r, 0xcc), 0x423, 0, 0);
        const int o = at(p, 0x168);
        if (o) {
            unit_slot_assign_4f1fa0(o);
            at<uint32_t>(p, 4) |= 1;
        }
    }
    return c3m4_set_camera_crew_ability_4dfdb0(p, 1);
}
RE_HOOK(0x4dfd30, release_npc_140_168_4dfd30, "56 57 8b 7c 24 0c 8b 87 40 01 00 00");

// 7.0f als letztes Argument von 0x4f18b0 (0x40e00000)
// FUNCTION: STTA 0x4d3460
int __cdecl c1m7_set_5b859c_mode80_4d3460(void* p) {
    uint8_t* q = global_5b859c_addr();
    at(q, 0x68) = 0;
    at(q, 0) = 0x80;
    camera_control_setup_4f18b0(addr_4d(0x574cec), addr_4d(0x574d40), nullptr, nullptr, 7.0f);
    return c1m7_escorts_non_passive_4d34a0(p);
}
RE_HOOK(0x4d3460, c1m7_set_5b859c_mode80_4d3460, "e8 bb e9 01 00 68 00 00 e0 40");

// Tabellen ab 0x574cc8 (je 12 Byte) und 0x574d10 (je 16 Byte), Eintrag idx.
// FUNCTION: STTA 0x4d3390
int __cdecl c1m7_set_5b859c_mode80_idx_4d3390(void* p, int idx) {
    uint8_t* q = global_5b859c_addr();
    at(q, 0x68) = 0;
    at(q, 0) = 0x80;
    camera_control_setup_4f18b0(addr_4d(0x574cc8 + idx * 12), addr_4d(0x574d10 + idx * 16), nullptr, nullptr, 7.0f);
    return c1m7_make_sigma5_non_passive_4d33e0(p);
}
RE_HOOK(0x4d3390, c1m7_set_5b859c_mode80_idx_4d3390, "e8 8b ea 01 00 c7 40 68 00 00 00 00");

// Tabellen ab 0x576620 (je 12 Byte) und 0x576680 (je 16 Byte), Eintrag idx. Erstes Argument ungenutzt.
// FUNCTION: STTA 0x4dbb20
int __cdecl c3m3_set_5b859c_mode80_idx_4dbb20(void*, int idx) {
    uint8_t* q = global_5b859c_addr();
    at(q, 0x68) = 0;
    at(q, 0) = 0x80;
    return camera_control_setup_4f18b0(addr_4d(0x576620 + idx * 12), addr_4d(0x576680 + idx * 16), nullptr, nullptr,
                                       7.0f);
}
RE_HOOK(0x4dbb20, c3m3_set_5b859c_mode80_idx_4dbb20, "e8 fb 62 01 00 c7 40 68 00 00 00 00");

// C3M2: Zustand wechseln. Logzeile mit Zustandsname (Zeigertabelle 0x575e10), Zustand nach p[0], Bit 0 in p[1] löschen,
// dann 0x4d6d70.
// FUNCTION: STTA 0x4d6d30
int __cdecl c3m2_change_state_4d6d30(void* p, int state, int arg) {
    bt_log(str_4d(0x576174), reinterpret_cast<const char* const*>(0x575e10)[state]);
    at(p, 0) = state;
    at<uint32_t>(p, 4) &= ~1u;
    return fn_4d6d70(p, arg);
}
RE_HOOK(0x4d6d30, c3m2_change_state_4d6d30, "56 8b 74 24 0c 8b 04 b5 10 5e 57 00");

// FUNCTION: STTA 0x4d6d10
int __cdecl c3m2_enter_state0_4d6d10(void* p, int arg) {
    at(p, 4) = 0;
    return c3m2_change_state_4d6d30(p, 0, arg);
}
RE_HOOK(0x4d6d10, c3m2_enter_state0_4d6d10, "8b 4c 24 08 8b 44 24 04 51 6a 00 50");

// Ruft 0x4d4170 wiederholt, solange es 1 liefert; danach Zähler +0x64 erhöhen. Rückgabe: neuer Zähler.
// FUNCTION: STTA 0x4d4130
int __cdecl repeat_4d4170_while_1_4d4130(int a, void* b) {
    while (fn_4d4170(a, b) == 1) {
    }
    const int n = at(b, 0x64) + 1;
    at(b, 0x64) = n;
    return n;
}
RE_HOOK(0x4d4130, repeat_4d4170_while_1_4d4130, "56 8b 74 24 0c 57 8b 7c 24 0c 56 57");

// Phase idx betreten: Dauer aus Tabelle 0x575bd4; ungleich 0: Timer starten (+0x24) und Bit 0 in +0x28 setzen; sonst
// Merker +0x18 / +0x28 (Tabelle 0x575c08) setzen, Text 0x32f einblenden und +0x64 auf 0 setzen.
// FUNCTION: STTA 0x4d4b00
int __cdecl phase_enter_set_timer_4d4b00(int a, void* p, int idx) {
    const int ms = reinterpret_cast<const int*>(0x575bd4)[idx];
    at(p, 0x1c) = idx;
    if (ms != 0) {
        at<uint32_t>(p, 0x28) |= 1;
        void* t = timer_ms_add_e0_537530(a, ms, nullptr, 0);
        at<void*>(p, 0x24) = t;
        return reinterpret_cast<int>(t);
    }
    at(p, 0x18) = idx;
    at(p, 0x28) = reinterpret_cast<const int*>(0x575c08)[idx];
    const int r = send_72b_4add70(locale_get_string_offset(0x32f, idx), 1);
    at(p, 0x64) = 0;
    return r;
}
RE_HOOK(0x4d4b00, phase_enter_set_timer_4d4b00, "8b 44 24 0c 56 8b 74 24 0c");

// C3M3: Beginn der Mission: Tabelle (0x51ba50) nach +0x48, Flag +0xc4, Text 0x343.
// FUNCTION: STTA 0x4d9510
int __cdecl c3m3_begin_mission_4d9510(void*, void* p) {
    bt_log(str_4d(0x577248));
    at<void*>(p, 0x48) = table_instance_new_1f_51ba50(at(p, 0x1c), 0, 0);
    at(p, 0xc4) = 1;
    return send_72b_4add70(locale_get_string_offset(0x343, 1), 1);
}
RE_HOOK(0x4d9510, c3m3_begin_mission_4d9510, "56 68 48 72 57 00 e8 e5 88 05 00");

// C3M4: Beginn der Mission: Tabelle (0x51ba50) aus +8 nach +0x18, Flag +0x84, Text 0x352.
// FUNCTION: STTA 0x4dde00
int __cdecl c3m4_begin_mission_4dde00(void*, void* p) {
    bt_log(str_4d(0x578770));
    at<void*>(p, 0x18) = table_instance_new_1f_51ba50(at(p, 8), 0, 0);
    at(p, 0x84) = 1;
    return send_72b_4add70(locale_get_string_offset(0x352, 1), 1);
}
RE_HOOK(0x4dde00, c3m4_begin_mission_4dde00, "56 68 70 87 57 00 e8 f5 3f 05 00");

// Nachricht 0x272 (0, 2) an die Figur zur Kennung id, Bits 0x600000 in +0x18 setzen, 0x4f4870(0x192, Position +0x20).
// FUNCTION: STTA 0x4df9b0
int __cdecl send_272_set_flags_4df9b0(int id) {
    uint8_t* r = static_cast<uint8_t*>(send_11a_49ad60(id));
    if (!r) return 0;
    input_dispatch(at(r, 0xcc), 0x272, 0, 2);
    at<uint32_t>(r, 0x18) |= 0x600000;
    return sound_play_slot_plain_4f4870(0x192, r + 0x20);
}
RE_HOOK(0x4df9b0, send_272_set_flags_4df9b0, "8b 44 24 04 56 50 e8 a5 b3 fb ff");

// C3M4: zufälligen belegten Reparaturknoten (Tabelle +0x2bc, Anzahl +0x308) wählen, bearbeiten und leeren.
// Rückgabe: Ergebnis von assign_slot_2bc oder 0.
// FUNCTION: STTA 0x4df860
int __cdecl c3m4_change_repair_node_4df860(void* p) {
    const uint32_t n = at<uint32_t>(p, 0x308);
    if (n == 0) return 0;
    uint32_t i = static_cast<uint32_t>(crt_rand_54e0bf()) % n;
    uint32_t tries = 0;
    while (at(p, 0x2bc + i * 4) == 0 && tries < n) {
        ++tries;
        ++i;
        if (i >= n) i = 0;
    }
    if (at(p, 0x2bc + i * 4) == 0) return 0;
    bt_log(str_4d(0x578ee4), i);
    send_272_set_flags_4df9b0(at(p, 0x2bc + i * 4));
    const int r = assign_slot_2bc_4df700(p, at(p, 0x2bc + i * 4));
    at(p, 0x2bc + i * 4) = 0;
    return r;
}
RE_HOOK(0x4df860, c3m4_change_repair_node_4df860, "56 57 8b 7c 24 0c 8b 87 08 03 00 00");

// C1M7: für die fünf Figuren ab +0x90 Nachricht 0x232 (0, 0x574bc8); Figur 0 und 1 bekommen zusätzlich 0x4f4870
// (0x183 bzw. 0x18c, Position +0x20), bei Figur 1 wird +0x24 nach +0xfc gemerkt. Rückgabe wie EAX der letzten Runde.
// FUNCTION: STTA 0x4d22b0
int __cdecl c1m7_sigma5_begins_hauling_brain_4d22b0(void* p) {
    bt_log(str_4d(0x5758e8));
    int ret = 0;
    for (uint32_t i = 0; i < 5; ++i) {
        uint8_t* r = static_cast<uint8_t*>(send_11a_49ad60(at(p, 0x90 + i * 4)));
        if (!r) {
            ret = 0;
            continue;
        }
        ret = input_dispatch(at(r, 0xcc), 0x232, 0, 0x574bc8);
        if (i == 1) {
            at(p, 0xfc) = at(r, 0x24);
            ret = sound_play_slot_plain_4f4870(0x18c, r + 0x20);
        } else if (i == 0) {
            ret = sound_play_slot_plain_4f4870(0x183, r + 0x20);
        }
    }
    return ret;
}
RE_HOOK(0x4d22b0, c1m7_sigma5_begins_hauling_brain_4d22b0, "53 56 57 68 e8 58 57 00");

// C3M3: Ei schlägt auf. Rückgabe wie EAX: die Flags +8 (Bit 0x40 schon gesetzt) oder das Ergebnis von 0x4dbae0.
// FUNCTION: STTA 0x4dba30
int __cdecl c3m3_egg_fall_impact_4dba30(int a, void* p) {
    bt_log(str_4d(0x577ecc));
    void* o = at<void*>(p, 0x168);
    at<uint32_t>(p, 8) |= 4;
    if (o) {
        at<uint32_t>(o, 0xc) |= 0x40;
        spw_object_free_53f970(at<void*>(p, 0x168));
        at(p, 0x168) = 0;
    }
    if (!(at<uint32_t>(p, 8) & 8)) {
        at<uint32_t>(p, 8) |= 8;
        fn_4dbb60(a, p, addr_4d(0x5763d0), g_float_576824);
        c3m3_egg_fall_explosion_4dbca0_p(a, p, addr_4d(0x5763d0), g_float_576824 * const_55c384);
    }
    const uint32_t f = at<uint32_t>(p, 8);
    if (f & 0x40) return static_cast<int>(f);
    at<uint32_t>(p, 8) = f | 0x40;
    c3m3_destroy_power_station_4daec0_p(p);
    return stop_sample_e4_set_flag40_4dbae0(p);
}
RE_HOOK(0x4dba30, c3m3_egg_fall_impact_4dba30, "56 68 cc 7e 57 00 e8 c5 63 05 00");

// C3M3: Truck-Figur (Kennung +0xf4) zurücksetzen: Bit 0 in +0x10 löschen, Nachricht 0x1c15, 0x4f4870(0x30e, Position),
// Truck freigeben, Positionen nach +0x1ec und +0x1f8 kopieren; danach +0x204/+0x208 leeren und Feld +0x70 auf 0 setzen.
// Rückgabewert (EAX) bleibt im Original unbestimmt, deshalb void.
// FUNCTION: STTA 0x4dc640
void __cdecl c3m3_truck_unit_reset_4dc640(void* p) {
    uint8_t* r = static_cast<uint8_t*>(send_11a_49ad60(at(p, 0xf4)));
    if (r) {
        at<uint32_t>(p, 0x10) &= ~1u;
        input_dispatch(at(r, 0xcc), 0x1c15, 0, 0);
        sound_play_slot_plain_4f4870(0x30e, r + 0x20);
        c3m3_truck_release_4dc160(p);
        at(p, 0x1ec) = at(r, 0x20);
        at(p, 0x1f0) = at(r, 0x24);
        at(p, 0x1f4) = at(r, 0x28);
        uint8_t* q = at<uint8_t*>(r, 0xc4);
        at(p, 0x1f8) = at(q, 0x54);
        at(p, 0x1fc) = at(q, 0x58);
        at(p, 0x200) = at(q, 0x5c);
    }
    at(p, 0x204) = 0;
    at(p, 0x208) = 0;
    void* t = at<void*>(p, 0x70);
    if (t) field30_exchangef_51cbf0(t, 0);
}
RE_HOOK(0x4dc640, c3m3_truck_unit_reset_4dc640, "53 56 8b 74 24 0c 8b 86 f4 00 00 00");

// C3M3: Kuppel (c3m3shield.pow) anlegen: Modell laden (0x545d20), Objekt erzeugen (0x5400b0), Bit 0x40 in +0xc löschen,
// nach +0x164 merken, 0x4f4870(0x168, 0x576360) nach +0xe4. Rückgabe wie EAX.
// FUNCTION: STTA 0x4da880
int __cdecl c3m3_create_dome_4da880(void* p) {
    bt_log(str_4d(0x577a70));
    int handle = 0;
    const uint32_t rec[8] = {0, 0, 0, 0, 0, 0, 0x3f800000, 0x3f800000};
    file_load_dispatch_wrapper_545d20(str_4d(0x577a54), display_get(), &handle, 1.0f);
    uint8_t* o = static_cast<uint8_t*>(dynamic_object_create_5400b0(global_5b7f14_get(), handle, 0, 0, rec, 0));
    if (!o) return 0;
    at<uint32_t>(o, 0xc) &= ~0x40u;
    at<void*>(p, 0x164) = o;
    const int r = sound_play_slot_plain_4f4870(0x168, addr_4d(0x576360));
    at(p, 0xe4) = r;
    return r;
}
RE_HOOK(0x4da880, c3m3_create_dome_4da880, "83 ec 24 68 70 7a 57 00");

// C3M3: gewählte Einheiten merken; Richtung 0x5763e0 = 0x5763d0 - 0x5763c0 normalisieren, Länge nach +0x1d4; Objekt
// +0x168 einblenden und auf 0x5763c0 setzen; 0x4f4c10(0x167, 0x5763c0) nach +0xe8; +0x19c und +0xb4 leeren; Modus
// Eintrag 7.
// FUNCTION: STTA 0x4db790
int __cdecl c3m3_pushed_units_selection_4db790(int, void* p) {
    const int n = units_collect_21c_4f1740();
    bt_log(str_4d(0x577ea4), n);
    float* c0 = reinterpret_cast<float*>(0x5763c0);
    float* d0 = reinterpret_cast<float*>(0x5763d0);
    float* e0 = reinterpret_cast<float*>(0x5763e0);
    e0[0] = d0[0] - c0[0];
    e0[1] = d0[1] - c0[1];
    e0[2] = d0[2] - c0[2];
    const float len = vec3_normalize_53ca50(e0);
    uint8_t* o = at<uint8_t*>(p, 0x168);
    at<float>(p, 0x1d4) = len;
    if (o) {
        at<uint32_t>(o, 0xc) &= ~0x40u;
        uint8_t* o2 = at<uint8_t*>(p, 0x168);
        at<float>(o2, 0x18) = c0[0];
        at<float>(o2, 0x1c) = c0[1];
        at<float>(o2, 0x20) = c0[2];
    }
    at(p, 0xe8) = sound_play_plain_volume_4f4c10(0x167, c0);
    at(p, 0x19c) = 0;
    at(p, 0xb4) = 0;
    return c3m3_set_5b859c_mode80_idx_4dbb20(p, 7);
}
RE_HOOK(0x4db790, c3m3_pushed_units_selection_4db790, "56 e8 aa 5f 01 00 50 68 a4 7e 57 00");

// C1M7: Gehirn-Objekt (capturedbrain.pow) am Spieler anlegen; Skalierung aus dem Feld bei (*(r+0xa0) + 0x850) mal
// 0x55c34c. Objekt nach +0xf8, Bit 0x40 in +0xc löschen und Bit 0x20000000 setzen. Rückgabe: Objekt oder 0.
// FUNCTION: STTA 0x4d26f0
void* __cdecl c1m7_create_captured_brain_4d26f0(void* p) {
    uint8_t* r = send_122_49ab00();
    if (!r) return nullptr;
    const uint32_t base = at<uint32_t>(r, 0xa0) + 0x7f8;
    if (base == 0) return nullptr;
    const uint32_t rec[8] = {u32_4d(0x574c08), u32_4d(0x574c0c), u32_4d(0x574c10), 0, 0, 0, 0x3f800000, 0x3f800000};
    int handle = 0;
    const float scale = at<float>(reinterpret_cast<void*>(base), 0x58) * const_55c34c;
    file_load_dispatch_wrapper_545d20(str_4d(0x564a20), display_get(), &handle, scale);
    uint8_t* o = static_cast<uint8_t*>(dynamic_object_create_5400b0(global_5b7f14_get(), handle, 0, 0, rec, 0));
    at<void*>(p, 0xf8) = o;
    if (!o) return nullptr;
    at<uint32_t>(o, 0xc) &= ~0x40u;
    at<uint32_t>(at<uint8_t*>(p, 0xf8), 0xc) |= 0x20000000;
    return at<void*>(p, 0xf8);
}
RE_HOOK(0x4d26f0, c1m7_create_captured_brain_4d26f0, "83 ec 24 e8 08 84 fc ff 85 c0");

// C1M7: Einheiten anlegen: Naomi DeSilva, Computer-Objekt (Nachricht 0x124) in 0x49ade0 einreihen (Kennung nach +0x84),
// 0x4d2330(p, 0, 1), dann das Gehirn-Objekt. Rückgabe wie EAX.
// FUNCTION: STTA 0x4d0bc0
void* __cdecl c1m7_create_in_game_units_4d0bc0(void* p) {
    bt_log(str_4d(0x5752c8));
    c1m7_create_naomi_desilva_4d3620(p);
    const int ev = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);
    if (ev) {
        uint32_t rec[16] = {};
        rec[0] = 0x45;
        rec[1] = at<uint32_t>(reinterpret_cast<void*>(ev), 8);
        rec[2] = u32_4d(0x574c28);
        rec[3] = u32_4d(0x574c2c);
        rec[4] = u32_4d(0x574c30);
        rec[8] = static_cast<uint32_t>(ev) + 0xc;
        rec[10] = 1;
        rec[11] = u32_4d(0x574c38);
        rec[12] = u32_4d(0x574c3c);
        rec[13] = u32_4d(0x574c40);
        const int obj = dispatch_113_49ade0(rec, 0);
        if (obj) at(p, 0x84) = at(reinterpret_cast<void*>(obj), 0x10);
    }
    fn_4d2330(p, 0, 1);
    return c1m7_create_captured_brain_4d26f0(p);
}
RE_HOOK(0x4d0bc0, c1m7_create_in_game_units_4d0bc0, "83 ec 40 56 68 c8 52 57 00");

// C1M7: Beginn der Mission. a ist das Ziel der Nachricht 0x915 (Knoten aus der Liste 0x5d20fc plus 0x10).
// FUNCTION: STTA 0x4d1380
int __cdecl c1m7_begin_mission_4d1380(int a, void* p) {
    bt_log(str_4d(0x5753e4));
    const int n = foreach_result_488110(g_node_5d20fc, 0x5753e0);
    input_dispatch(a, 0x915, n + 0x10, 0);
    sound_play_slot_plain_4f4870(0x32a, nullptr);
    c1m7_find_drip_nodes_4d31d0(reinterpret_cast<int>(p));
    const uint32_t rec[5] = {1, 0, 0x3f000000, 0x3f400000, 0x3fc00000};
    input_dispatch(global_5b7ef0_get(), 0x161d, reinterpret_cast<int>(rec), 0);
    fn_48f060(global_5b7ec4_get(), 0x266, 0x574cb8, 0, 0, 1, 0, 1);
    uint8_t* q = global_5b859c_addr();
    at(q, 0) = 0;
    at(q, 0x68) = 4;
    camera_control_setup_4f18b0(addr_4d(0x574cf8), addr_4d(0x574d50), addr_4d(0x574cf8), addr_4d(0x574d50), 4.0f);
    return c1m7_make_strike_team_non_passive_4d1e10_p(p);
}
RE_HOOK(0x4d1380, c1m7_begin_mission_4d1380, "83 ec 18 56 68 e4 53 57 00");

// C3M2: Einheitengruppe (Nachricht 0x11b) prüfen: Anzahl nach +0x3c; keine Gruppe oder Anzahl 0: Bit 0x400 in +4
// setzen. Rückgabe wie EAX: Anzahl, p (keine Gruppe) oder Ergebnis von 0x4f2350 (Aufruf mit den eigenen Argumenten).
// FUNCTION: STTA 0x4d7020
int __cdecl c3m2_check_unit_group_4d7020(int a, void* p) {
    const int ev = input_dispatch(global_5b7ec4_get(), 0x11b, 0, 0);
    if (!ev) {
        at(p, 0x3c) = 0;
        at<uint32_t>(p, 4) |= 0x400;
        return reinterpret_cast<int>(p);
    }
    const int n = unit_count_flag_filter_497ba0(at(reinterpret_cast<void*>(ev), 8), 0x1004000, 0x10000000);
    at(p, 0x3c) = n;
    if (n) return n;
    at<uint32_t>(p, 4) |= 0x400;
    return sound_stream_close_then_play_8_4f2350(a, p);
}
RE_HOOK(0x4d7020, c3m2_check_unit_group_4d7020, "6a 00 6a 00 68 1b 01 00 00");

// ---- Paket w15_6: C1M7 (Trooper suchen, Leuchtfeuer, Höhenblende), C3M1, C3M2 (Zustände, neue Bugs), Markierungen
namespace {
auto* const locale_get_string = re::orig<const char* __cdecl(int)>(0x401730);
auto* const list_remove_by_key_494b10 = re::orig<int __cdecl(int)>(0x494b10);
auto* const global_5b7ec8_get = re::orig<int __cdecl()>(0x4edae0);
auto* const global_5b82c8_get = re::orig<int __cdecl()>(0x4f0cc0);
auto* const global_5b7e90_set_field_410_4f22f0 = re::orig<uint8_t* __cdecl()>(0x4f22f0);
auto* const table_entry_flag4_set_4f2d00 = re::orig<int __cdecl(int)>(0x4f2d00);
auto* const missioncont_unlock_rzone_4f3180 = re::orig<void __cdecl(int)>(0x4f3180);
auto* const list_entry_add_flags_400_4f78f0 = re::orig<int __cdecl(int)>(0x4f78f0);
auto* const block_entry_create_500830 = re::orig<void* __cdecl(void*, const void*, const void*)>(0x500830);
auto* const send_1713_530c70 = re::orig<int __cdecl(int, int)>(0x530c70);
auto* const vec3_distance_53c990 = re::orig<double __cdecl(const float*, const float*)>(0x53c990);
auto* const light_entry_add_53ed30 = re::orig<uint8_t* __cdecl(int, const void*, float, uint32_t, int, int)>(0x53ed30);
auto* const spw_find_named_child_then_541430_541a60 = re::orig<int __cdecl(int, const char*, void*, void*)>(0x541a60);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const fn_55ba20 = re::orig<int __cdecl(const char*, const char*, int)>(0x55ba20);
const float& g_float_55c344 = re::global<const float>(0x55c344);
const float& g_float_55c3ec = re::global<const float>(0x55c3ec);
const float& g_float_55c4ac = re::global<const float>(0x55c4ac);
const float& g_float_55c4b0 = re::global<const float>(0x55c4b0);
const float& g_float_55c4e4 = re::global<const float>(0x55c4e4);
const float& g_float_55c6d4 = re::global<const float>(0x55c6d4);
const float& g_float_55c894 = re::global<const float>(0x55c894);
const float& g_float_55c898 = re::global<const float>(0x55c898);
const float& g_float_55c89c = re::global<const float>(0x55c89c);

// Leuchtfeuer lo bis hi an den Punkten der Tabelle tbl (12 Byte je Punkt): Pow-Datei flare.pow (Skala 2.0) laden, je
// Punkt Objekt (Slot + obj_off, Bit 0x40 aus), Licht (Slot + 0, Radius 60.0 nach Slot + rad_off) und Leuchtfeuer
// flare(Punkt mit z + 0x55c894, flare_arg). Slots ab p + slot_base, 4 Byte je Punkt. Rückgabe wie EAX: letztes flare
// bzw. lo.
int flares_create_w156(uint8_t* p, uint32_t lo, uint32_t hi, uint32_t tbl, int slot_base, int obj_off, int rad_off,
                       int(__cdecl* flare)(const int*, const int*), uint32_t flare_arg) {
    int xf[8] = {0, 0, 0, 0, 0, 0, 0x3f800000, 0x3f800000};
    int out;
    file_load_dispatch_wrapper_545d20(str_4d(0x575914), display_get(), &out, 2.0f);
    if (lo > hi) return static_cast<int>(lo);
    int r = 0;
    const int* t = reinterpret_cast<const int*>(tbl + lo * 12);
    uint8_t* s = p + slot_base + lo * 4;
    for (uint32_t c = hi - lo + 1; c != 0; --c, s += 4, t += 3) {
        xf[0] = t[0];
        xf[1] = t[1];
        xf[2] = t[2];
        uint8_t* const o = static_cast<uint8_t*>(dynamic_object_create_5400b0(global_5b7f14_get(), out, 0, 0, xf, 0));
        at<uint8_t*>(s, obj_off) = o;
        if (o) at<uint32_t>(o, 0xc) &= 0xffffffbf;
        at<uint8_t*>(s, 0) = light_entry_add_53ed30(global_5b7f14_get(), t, 60.0f, 0xffffc8ff, 1, 0);
        at<uint32_t>(s, rad_off) = 0x42700000;
        int v[3];
        v[0] = t[0];
        v[1] = t[1];
        const float z = *reinterpret_cast<const float*>(t + 2) + g_float_55c894;
        std::memcpy(&v[2], &z, 4);
        r = flare(v, reinterpret_cast<const int*>(flare_arg));
    }
    return r;
}
}  // namespace
int __cdecl fn_4d1470(int a, void* p, uint32_t e);  // Nachbau unten (Paket w18_3)
int __cdecl fn_4d2d30(void* p, int q, const int* a, const int* b, int alpha0, int alpha1);  // Nachbau unten (w16_5)

// C1M7: Rückruf je Einheit (nur mit Bit 0x10000 in +0x18). Typ 0x86: Kennung nach ctx +0x88 und Nachrichten 0x225,
// 0x41c, 0x226, 0x228. Sonst nach Name +0x100: "Zim" nach +0x8c, "Troop%i" nach +0x8c + i * 4, "Escort" an die Liste
// +0xa8 (Zähler +0xb8). Rückgabe 1.
// FUNCTION: STTA 0x4d0cf0
int __cdecl c1m7_find_troopers_cb_4d0cf0(void* u, void* ctx) {
    if (!(at<uint32_t>(u, 0x18) & 0x10000)) return 1;
    if (at<int>(u, 0x1c) == 0x86) {
        at<int>(ctx, 0x88) = at<int>(u, 0x10);
        input_dispatch(at<int>(u, 0xcc), 0x225, 1, 0);
        input_dispatch(at<int>(u, 0xcc), 0x41c, 0xc0000, 0);
        input_dispatch(at<int>(u, 0xcc), 0x226, 1, 0);
        input_dispatch(at<int>(u, 0xcc), 0x228, 0, 0);
        return 1;
    }
    const char* const name = static_cast<const char*>(u) + 0x100;
    if (strcmpi_crt(name, str_4d(0x575350)) == 0) {
        at<int>(ctx, 0x8c) = at<int>(u, 0x10);
        return 1;
    }
    if (fn_55ba20(name, str_4d(0x575348), 5) == 0) {
        int n = reinterpret_cast<int>(u);  // Ausgabe landet im Original im Platz des ersten Parameters
        crt_sscanf_54d6d9(name, str_4d(0x575340), &n);
        bt_log(str_4d(0x575314), name, at<int>(u, 0x10));
        at<int>(ctx, 0x8c + n * 4) = at<int>(u, 0x10);
        return 1;
    }
    if (strcmpi_crt(name, str_4d(0x57530c)) == 0) {
        at<int>(ctx, 0xa8 + at<int>(ctx, 0xb8) * 4) = at<int>(u, 0x10);
        at<int>(ctx, 0xb8) = at<int>(ctx, 0xb8) + 1;
        bt_log(str_4d(0x5752e4), at<int>(u, 0x10));
    }
    return 1;
}
RE_HOOK(0x4d0cf0, c1m7_find_troopers_cb_4d0cf0, "56 8b 74 24 08 57");

// C1M7: Leuchtfeuer lo bis hi (Tabelle 0x574a88, Slots ab +0xc8, Objekt +0x20, Radius +0x10, 0x4d29d0 mit 0x574c58).
// Rückgabe wie EAX: letztes 0x4d29d0 bzw. lo. Name wie der Platzhalter bei den Aufrufern.
// FUNCTION: STTA 0x4d2330
int __cdecl fn_4d2330(void* p, int lo, int hi) {
    return flares_create_w156(static_cast<uint8_t*>(p), static_cast<uint32_t>(lo), static_cast<uint32_t>(hi), 0x574a88,
                              0xc8, 0x20, 0x10, &c1m7_create_flare_4d29d0, 0x574c58);
}
RE_HOOK(0x4d2330, fn_4d2330, "83 ec 30 8d 44 24 00 68 00 00 00 40");

// C1M7: für die Einheit +0x8c und die fünf Einheiten ab +0x90 Abstand d = 0x55c89c - y (+0x24); unter 0x55c4e4 Wert
// d * 0x55c6d4 (unter 0x55c324 als 0) per 0x421 schicken (bei den fünf auch nach +0x100 + i * 4). Für +0x8c: bei Wert 0
// und ohne Bit 0x40000 0x4d1470(a, p, 0x40000); über 0x55c898 einmalig Bit 0x40000000 und Sound 0x183. Zum Schluss
// 0x4d27d0 mit der Höhenänderung der zweiten Einheit gegenüber +0xfc, neue Höhe nach +0xfc. Rückgabe wie EAX: Ergebnis
// von 0x4d27d0.
// FUNCTION: STTA 0x4d2570
int __cdecl c1m7_units_fade_421_4d2570(int a, void* p) {
    uint32_t last = 0;
    uint8_t* const u = static_cast<uint8_t*>(send_11a_49ad60(at<int>(p, 0x8c)));
    if (u) {
        const double d = static_cast<double>(g_float_55c89c) - static_cast<double>(at<float>(u, 0x24));
        if (!(d >= g_float_55c4e4)) {
            const double m = d * g_float_55c6d4;
            float v = static_cast<float>(m);
            if (!(m >= g_volume_min)) {
                v = 0.0f;
                if (!(at<uint32_t>(p, 0) & 0x40000)) fn_4d1470(a, p, 0x40000);
            }
            input_dispatch(at<int>(u, 0xcc), 0x421, reinterpret_cast<int>(&v), 0);
        }
        const uint32_t f = at<uint32_t>(p, 0);
        if (!(f & 0x40000000) && at<float>(u, 0x24) > g_float_55c898) {
            at<uint32_t>(p, 0) = f | 0x40000000;
            sound_play_slot_plain_4f4870(0x183, u + 0x20);
        }
    }
    for (uint32_t i = 0; i < 5; ++i) {
        uint8_t* const w = static_cast<uint8_t*>(send_11a_49ad60(at<int>(p, 0x90 + i * 4)));
        if (!w) continue;
        const double d = static_cast<double>(g_float_55c89c) - static_cast<double>(at<float>(w, 0x24));
        if (!(d >= g_float_55c4e4)) {
            const double m = d * g_float_55c6d4;
            float v = static_cast<float>(m);
            if (!(m >= g_volume_min)) v = 0.0f;
            at<float>(p, 0x100 + i * 4) = v;
            input_dispatch(at<int>(w, 0xcc), 0x421, reinterpret_cast<int>(&v), 1);
        }
        if (i == 1) last = at<uint32_t>(w, 0x24);
    }
    float y;
    std::memcpy(&y, &last, 4);
    const float delta = static_cast<float>(static_cast<double>(y) - static_cast<double>(at<float>(p, 0xfc)));
    const int r = reinterpret_cast<int(__cdecl*)(void*, float)>(&c1m7_light_fade_4d27d0)(p, delta);
    at<uint32_t>(p, 0xfc) = last;
    return r;
}
RE_HOOK(0x4d2570, c1m7_units_fade_421_4d2570, "51 53 8b 5c 24 10 56 57");

// C1M7: wenn +0xf8 gesetzt ist, für fünf Knoten "0" bis "4" unter +0xf8 den Zielpunkt bestimmen (mit Bit 0x8000 in +0:
// Knoten "p" der Einheit +0x90 + i * 4 über 0x422, sonst deren Position; ohne Bit: Tabelle 0x574b68) und 0x4d2d30(p,
// +0x138, Knotenposition, Zielpunkt, +0x114, +0x100 + i * 4) aufrufen. Rückgabe wie EAX: Ergebnis des letzten
// Durchlaufs.
// FUNCTION: STTA 0x4d2af0
int __cdecl c1m7_nodes_aim_at_units_4d2af0(void* p) {
    if (!at<int>(p, 0xf8)) return 0;
    int r = 0;
    int pos[3] = {0, 0, 0};  // im Original ohne Startwert
    int scratch = 0;
    uint8_t mat[0x40];
    char name[8];
    for (uint32_t i = 0; i < 5; ++i) {
        if (at<uint32_t>(p, 0) & 0x8000) {
            uint8_t* const u = static_cast<uint8_t*>(send_11a_49ad60(at<int>(p, 0x90 + i * 4)));
            if (u) {
                const int h = input_dispatch(at<int>(u, 0xcc), 0x422, 0, 0);
                if (h && spw_find_named_child_then_541430_541a60(h, str_4d(0x561258), mat, &scratch))
                    std::memcpy(pos, mat + 0x30, 12);
                else
                    std::memcpy(pos, u + 0x20, 12);
            }
        } else {
            std::memcpy(pos, reinterpret_cast<const void*>(0x574b68 + i * 12), 12);
        }
        crt_sprintf(name, str_4d(0x5610d4), i);
        r = spw_find_named_child_then_541430_541a60(at<int>(p, 0xf8), name, mat, &scratch);
        if (r) {
            int npos[3];
            std::memcpy(npos, mat + 0x30, 12);
            r = fn_4d2d30(p, at<int>(p, 0x138), npos, pos, at<int>(p, 0x114), at<int>(p, 0x100 + i * 4));
        }
    }
    return r;
}
RE_HOOK(0x4d2af0, c1m7_nodes_aim_at_units_4d2af0, "83 ec 64 55 8b 6c 24 6c");

// Rückruf: für jede Einheit der Spielerliste (0x11b, +0xc) und jede Markierung (+0x34c Stück, 0x10 Byte ab +0x20c) mit
// Abstand unter 0x55c340: Markierung entfernen (0x494b10, Punkt auf FLT_MAX, Kennung -1), Zähler +0x194 verringern und
// als
// "%s (%d %s)" melden; bei 0 Nachricht 0x936 an 0x5b7ec8 und Bit 0x40 in +0x2c. Rückgabe wie EAX: 0.
// FUNCTION: STTA 0x4d4e70
int __cdecl markers_reached_by_units_4d4e70(int, void* p) {
    uint8_t* const pl = send_11b_49adc0();
    if (!pl) return 0;
    void* const list = pl + 0xc;
    for (uint8_t* n = static_cast<uint8_t*>(list_first(list)); n; n = static_cast<uint8_t*>(list_next(list, n))) {
        for (int j = 0; j < at<int>(p, 0x34c); ++j) {
            uint8_t* const m = static_cast<uint8_t*>(p) + 0x210 + j * 0x10;
            const double d =
                vec3_distance_53c990(reinterpret_cast<const float*>(m), reinterpret_cast<const float*>(n + 0x20));
            if (d >= g_float_55c340) continue;  // NaN läuft wie im Original durch
            list_remove_by_key_494b10(at<int>(m, -4));
            at<uint32_t>(m, 0) = 0x7f7fffff;
            at<uint32_t>(m, 4) = 0x7f7fffff;
            at<uint32_t>(m, 8) = 0x7f7fffff;
            at<int>(m, -4) = -1;
            --at<int>(p, 0x194);
            const char* const s1 = locale_get_string(0x33e);
            const int cnt = at<int>(p, 0x194);
            const char* const s2 = locale_get_string(0x33d);
            char* const text = static_cast<char*>(p) + 0x7c;
            crt_sprintf(text, str_4d(0x56e440), s2, cnt, s1);
            send_72b_4add70(text, 1);
            if (at<int>(p, 0x194) <= 0) {
                input_dispatch(global_5b7ec8_get(), 0x936, 0, 0);
                at<uint32_t>(p, 0x2c) |= 0x40;
            }
        }
    }
    return 0;
}
RE_HOOK(0x4d4e70, markers_reached_by_units_4d4e70, "83 ec 08 57 e8 47 5f fc ff");

// C3M1: Leuchtfeuer lo bis hi (Tabelle 0x575bb0, Slots ab +0x368, Objekt +0x10, Radius +8, 0x4d53d0 mit 0x575bc8).
// Rückgabe wie EAX: letztes 0x4d53d0 bzw. lo.
// FUNCTION: STTA 0x4d5290
int __cdecl c3m1_create_flares_4d5290(void* p, uint32_t lo, uint32_t hi) {
    return flares_create_w156(static_cast<uint8_t*>(p), lo, hi, 0x575bb0, 0x368, 0x10, 8, &c3m1_create_flare_4d53d0,
                              0x575bc8);
}
RE_HOOK(0x4d5290, c3m1_create_flares_4d5290, "83 ec 30 8d 44 24 00 68 00 00 00 40");

// C3M2: Zustandsschritt nach p[0] (Sprungtabelle 0x4d6f74, 11 Einträge, 3 bis 5 ohne Wirkung): 0 Start (Knoten DZ an
// arg, Instanz +8 nach +0x14, 0x4f22f0, Zustand 1), 1 bei Bit 2 Text 0x341, Sound, Wartezeit +0x174, Zustand 2; 2 nach
// 0x4d6fa0 bei Bit 0x20 Sound, Text 0x342, RZone eintragen, 0x4f2d00, Zustand 6; 6 bei Bit 0x200 0x4f3180, Zustand 7; 7
// nach 0x4d7020 bei Bit 0x400 Instanz +0x10 nach +0x1c, Zustand 8; 8 bei Bit 0x800 Zustand 9; 9 und 10 Nachricht 0x924
// (1 bzw. 2). Rückgabe: 1 in den Zuständen 0 und 1, sonst 0. Name wie der Platzhalter beim Aufrufer 0x4d6d30.
// FUNCTION: STTA 0x4d6d70
int __cdecl fn_4d6d70(void* p, int arg) {
    switch (at<uint32_t>(p, 0)) {
        case 0: {
            const int n = foreach_result_488110(g_node_5d20fc, 0x576190);
            if (n) input_dispatch(arg, 0x915, n + 0x10, 0);
            at<void*>(p, 0x14) = table_instance_new_1f_51ba50(at<int>(p, 8), 0, 0);
            global_5b7e90_set_field_410_4f22f0();
            c3m2_change_state_4d6d30(p, 1, arg);
            return 1;
        }
        case 1:
            if (at<uint8_t>(p, 4) & 2) {
                send_72b_4add70(locale_get_string(0x341), 1);
                send_1713_530c70(global_5b82c8_get(), 0x575e90);
                const int r = crt_rand_54e0bf();
                at<int>(p, 0x170) = 0;
                at<float>(p, 0x174) =
                    static_cast<float>(static_cast<double>(r) * g_float_55c4ac * g_float_55c3ec + g_float_55c344);
                c3m2_change_state_4d6d30(p, 2, arg);
            }
            return 1;
        case 2: {
            set_flag20_if_no_blocker_4d6fa0(p);
            if (!(at<uint8_t>(p, 4) & 0x20)) return 0;
            send_1713_530c70(global_5b82c8_get(), 0x575ea8);
            send_72b_4add70(locale_get_string(0x342), 1);
            const int n = foreach_result_488110(g_node_5d20fc, 0x56ddcc);
            if (n) list_entry_add_flags_400_4f78f0(n + 0x10);
            table_entry_flag4_set_4f2d00(at<int>(p, 0x38));
            c3m2_change_state_4d6d30(p, 6, arg);
            return 0;
        }
        case 6:
            if (!(at<uint32_t>(p, 4) & 0x200)) return 0;
            missioncont_unlock_rzone_4f3180(at<int>(p, 0x38));
            c3m2_change_state_4d6d30(p, 7, arg);
            return 0;
        case 7:
            c3m2_check_unit_group_4d7020(arg, p);
            if (!(at<uint32_t>(p, 4) & 0x400)) return 0;
            at<void*>(p, 0x1c) = table_instance_new_1f_51ba50(at<int>(p, 0x10), 0, 0);
            c3m2_change_state_4d6d30(p, 8, arg);
            return 0;
        case 8:
            if (at<uint32_t>(p, 4) & 0x800) c3m2_change_state_4d6d30(p, 9, arg);
            return 0;
        case 9:
            input_dispatch(global_5b7e88_get(), 0x924, 1, 0);
            return 0;
        case 10:
            input_dispatch(global_5b7e88_get(), 0x924, 2, 0);
            return 0;
        default:
            return 0;
    }
}
RE_HOOK(0x4d6d70, fn_4d6d70, "56 8b 74 24 08 57 8b 06 83 f8 0a");

// C3M2: neuen Bug (Art kind) am Punkt pos (x und y zufällig um rand * 0x55c4ac verschoben) über 0x113 mit Besitzer
// "Computer" anlegen; Fehler: Logzeile. Sonst 0x13 mit dem Punkt, Sound 0x147, Block (Größe 2.5 für Art 0x1a,
// sonst 1.0, x 6.0) über +0x164 an der Einheit (z + 0x55c4b0) und Nachricht 0x317 mit a4. Rückgabe wie EAX: Ergebnis
// der letzten Nachricht.
// FUNCTION: STTA 0x4d7610
int __cdecl c3m2_generate_bug_4d7610(void* p, const float* pos, int kind, int a4) {
    uint8_t* const comp = static_cast<uint8_t*>(
        ptr_4d(input_dispatch(global_5b7ec4_get(), 0x124, reinterpret_cast<int>(str_4d(0x56107c)), 0)));
    int arr[16] = {};
    float x, y;
    std::memcpy(&x, &pos[0], 4);
    std::memcpy(&y, &pos[1], 4);
    std::memcpy(&arr[4], &pos[2], 4);
    if (crt_rand_54e0bf() % 2 != 0) {
        const int r = crt_rand_54e0bf();
        x = static_cast<float>(static_cast<double>(r) * g_float_55c4ac + x);
    } else {
        const int r = crt_rand_54e0bf();
        x = static_cast<float>(static_cast<double>(x) - static_cast<double>(r) * g_float_55c4ac);
    }
    if (crt_rand_54e0bf() % 2 != 0) {
        const int r = crt_rand_54e0bf();
        y = static_cast<float>(static_cast<double>(r) * g_float_55c4ac + y);
    } else {
        const int r = crt_rand_54e0bf();
        y = static_cast<float>(static_cast<double>(y) - static_cast<double>(r) * g_float_55c4ac);
    }
    std::memcpy(&arr[2], &x, 4);
    std::memcpy(&arr[3], &y, 4);
    arr[11] = 0;
    arr[12] = 0x3f800000;
    arr[13] = 0;
    arr[1] = at<int>(comp, 8);
    arr[10] = 1;
    arr[8] = reinterpret_cast<int>(comp + 0xc);
    arr[14] = 1;
    arr[0] = kind;
    uint8_t* const u = static_cast<uint8_t*>(ptr_4d(dispatch_113_49ade0(arr, 0)));
    if (!u) return bt_log(str_4d(0x576194));
    input_dispatch(at<int>(u, 0xc8), 0x13, reinterpret_cast<int>(&arr[2]), 0);
    sound_play_slot_plain_4f4870(0x147, u + 0x20);
    float v[5];  // Größe (2), Position (3), Lage wie im Original
    v[0] = kind == 0x1a ? 2.5f : 1.0f;
    std::memcpy(&v[2], u + 0x20, 8);
    v[4] = at<float>(u, 0x28) + g_float_55c4b0;
    v[1] = 6.0f;
    block_entry_create_500830(static_cast<uint8_t*>(p) + 0x164, v + 2, v);
    return input_dispatch(at<int>(u, 0xcc), 0x317, a4, 0);
}
RE_HOOK(0x4d7610, c3m2_generate_bug_4d7610, "83 ec 54 53 56 57 6a 00");

// ---- Paket w16_5: Band zeichnen, Streuung 0x1c13 um eine Computer-Einheit, C3M3 Einheiten anlegen
namespace {
auto* const stack_top_53c8f0 = re::orig<void* __cdecl(void*)>(0x53c8f0);
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
auto* const create_hand_object_4db520 = re::orig<int __cdecl(void*)>(0x4db520);
const float& g_float_55c360 = re::global<const float>(0x55c360);
const float& g_volume_scale = re::global<const float>(0x55c314);
const float& g_float_55c398 = re::global<const float>(0x55c398);

float bits_to_float_w165(int v) {
    float f;
    std::memcpy(&f, &v, 4);
    return f;
}
}  // namespace

// Band von a nach b als Viereck zeichnen: Blickrichtung (0, 0, -1) über Matrix 0x5d0760 drehen, Kreuzprodukt mit
// b - a normieren (bei Länge gleich 0x55c324 oder NaN keine Ecken) und mit 0x55c360 skalieren, Ecken a + c, a - c,
// b' - c, b' + c (b' = a + (b - a)) über Matrix 0x5cee40 transformieren, Farbe c8c8c8 mit Alpha alpha0 (Ecken 0, 1)
// bzw. alpha1 (Ecken 2, 3) * 0x55c314, u/v (0,0) (0,1) (16,1) (16,0). Zeichnen über die Funktionstabelle des Geräts
// (+0xd8). Ecken zu 7 Dwords, das erste Dword je Ecke ist im Original uninitialisiert, hier 0. Rückgabe EAX = Aufruf.
// FUNCTION: STTA 0x4d2d30
int __cdecl fn_4d2d30(void* p, int q, const int* a, const int* b, int alpha0, int alpha1) {
    uint8_t* const dev = at<uint8_t*>(at<uint8_t*>(at<uint8_t*>(reinterpret_cast<void*>(q), 8), 0x10), 0x50);
    uint8_t* const fns = at<uint8_t*>(at<uint8_t*>(dev, 0x74), 8);
    const float look[3] = {0.0f, 0.0f, -1.0f};
    const float* const m1 = static_cast<const float*>(stack_top_53c8f0(reinterpret_cast<void*>(0x5d0760)));
    const float* const m2 = static_cast<const float*>(stack_top_53c8f0(reinterpret_cast<void*>(0x5cee40)));
    float v[3];
    matrix_transform_vec3_53c7d0(m1, look, v);
    const float* const fa = reinterpret_cast<const float*>(a);
    const float* const fb = reinterpret_cast<const float*>(b);
    const float d[3] = {fb[0] - fa[0], fb[1] - fa[1], fb[2] - fa[2]};
    float c[3];
    c[0] = v[2] * d[1] - v[1] * d[2];
    c[1] = v[0] * d[2] - v[2] * d[0];
    c[2] = v[1] * d[0] - v[0] * d[1];
    int verts[28] = {};
    const float len = vec3_normalize_53ca50(c);
    // FCOMP + TEST AH,0x40: gleich oder ungeordnet überspringt
    if (len < g_volume_min || len > g_volume_min) {
        c[0] = c[0] * g_float_55c360;
        c[1] = c[1] * g_float_55c360;
        c[2] = c[2] * g_float_55c360;
        for (int k = 0; k < 3; ++k) {
            const float e = fa[k] + d[k];
            at<float>(verts, 0x08 + k * 4) = fa[k] + c[k];
            at<float>(verts, 0x24 + k * 4) = fa[k] - c[k];
            at<float>(verts, 0x40 + k * 4) = e - c[k];
            at<float>(verts, 0x5c + k * 4) = e + c[k];
        }
        verts[5] = 0;  // u, v Ecke 0
        verts[6] = 0;
        verts[12] = 0;           // Ecke 1
        verts[13] = 0x3f800000;  // 1.0f
        verts[19] = 0x41800000;  // Ecke 2: 16.0f, 1.0f
        verts[20] = 0x3f800000;
        verts[26] = 0x41800000;  // Ecke 3: 16.0f, 0
        verts[27] = 0;
        for (int i = 0; i < 4; ++i) {
            float* const pos = reinterpret_cast<float*>(verts + i * 7 + 2);
            float out[3];
            vec3_transform(m2, pos, out);
            pos[0] = out[0];
            pos[1] = out[1];
            pos[2] = out[2];
            uint8_t* const col = reinterpret_cast<uint8_t*>(verts + i * 7 + 1);
            col[0] = 0xc8;
            col[1] = 0xc8;
            col[2] = 0xc8;
            const float alpha = bits_to_float_w165(i > 1 ? alpha1 : alpha0);
            col[3] = static_cast<uint8_t>(static_cast<int64_t>(alpha * g_volume_scale));  // __ftol
        }
    }
    using draw_fn = int(__cdecl*)(void*, void*, int, int, int, const float*, int);
    return at<draw_fn>(fns, 0xd8)(dev, verts, 4, 1, at(p, 0x118), v, -1);
}
RE_HOOK(0x4d2d30, fn_4d2d30, "81 ec b4 00 00 00");

// Computer-Einheit 0x4f am Punkt pos anlegen (0x49ade0) und ihr achtmal 0x1c13 mit einem um Zufallswerte
// (crt_rand * 0x55c4ac * 0x55c308) versetzten Punkt schicken: +x, -x, +y, -y, dann die vier Diagonalen. Zwei Dwords
// des Blocks sind im Original uninitialisiert, hier 0. Rückgabe EAX = letztes input_dispatch.
// FUNCTION: STTA 0x4d7080
int __cdecl spawn_4f_scatter_1c13_4d7080(const float* pos) {
    const float x = pos[0], y = pos[1], z = pos[2];
    const int comp = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);  // "Computer"
    int msg[16] = {};
    msg[0] = 0x4f;
    msg[1] = at(reinterpret_cast<void*>(comp), 8);
    std::memcpy(&msg[2], pos, 12);
    msg[8] = comp + 0xc;
    msg[10] = 1;
    msg[11] = 0x3f800000;  // 1.0f
    uint8_t* const o = reinterpret_cast<uint8_t*>(dispatch_113_49ade0(msg, 0));
    int blk[10] = {};
    at<float>(blk, 0) = x;
    at<float>(blk, 4) = y;
    at<float>(blk, 8) = z + g_float_55c398;
    blk[3] = 0x3f99999a;                     // 1.2f
    blk[4] = static_cast<int>(0xbf800000u);  // -1.0f
    blk[5] = 0x42480000;                     // 50.0f
    blk[6] = 0x41200000;                     // 10.0f
    blk[9] = 2;
    float* const bx = reinterpret_cast<float*>(blk);
    float* const by = bx + 1;
    auto rnd = [] { return static_cast<float>(crt_rand_54e0bf()) * g_float_55c4ac * x7_const_55c308; };
    auto send = [&] { return input_dispatch(at(o, 0xcc), 0x1c13, reinterpret_cast<int>(blk), 0); };
    *bx = rnd() + x;
    send();
    *bx = x - rnd();
    send();
    *by = rnd() + y;
    send();
    *by = y - rnd();
    send();
    *bx = rnd() + x;
    *by = y - rnd();
    send();
    *bx = rnd() + x;
    *by = rnd() + y;
    send();
    *bx = x - rnd();
    *by = rnd() + y;
    send();
    *bx = x - rnd();
    *by = y - rnd();
    return send();
}
RE_HOOK(0x4d7080, spawn_4f_scatter_1c13_4d7080, "83 ec 78 8b 44 24 7c 53");

// C3M3: Einheiten anlegen. Cheng (0x4dbdb0), fünf Einheiten mit Zufallstyp aus 0x576328 (crt_rand modulo 6) an den
// Punkten 0x576450 (Kennungen nach +0x100), sieben Einheiten Typ 0x7e/0x7f an 0x5764d0 mit z + 0x55c3b0 (nach
// +0x120), Zähler +0x114/+0x11c = 5 und +0x13c/+0x144 = 7, 0x4dbe10, Objekt +0xf4 freigeben, Kuppel (0x4da880),
// Modell eggfallprojectile.pow (Skala 1.25) als Objekt nach +0x168 (Bit 0x40 in +0xc), zuletzt 0x4db520. Der
// Ladeaufruf schreibt im Original in den Parameterplatz; hier eine Kopie des Parameters. Rückgabe EAX = 0x4db520.
// FUNCTION: STTA 0x4da0b0
int __cdecl c3m3_create_in_game_units_4da0b0(uint8_t* p) {
    bt_log(reinterpret_cast<const char*>(0x577954));
    c3m3_create_cheng_4dbdb0(p);
    uint8_t* const sel = send_11b_49adc0();
    int msg[16] = {};
    msg[1] = at(sel, 8);
    msg[10] = 1;
    msg[12] = 0x3f800000;  // 1.0f
    for (int i = 0; i < 5; ++i) {
        const int* const src = reinterpret_cast<const int*>(0x576450 + i * 12);
        const int r = crt_rand_54e0bf() % 6;
        msg[2] = src[0];
        msg[3] = src[1];
        msg[0] = reinterpret_cast<const int*>(0x576328)[r];
        msg[4] = src[2];
        uint8_t* const u = reinterpret_cast<uint8_t*>(dispatch_113_49ade0(msg, 0));
        at(p, 0x100 + i * 4) = at(u, 0x10);
        at<uint32_t>(u, 0x18) &= 0xef9fffffu;
        at<uint32_t>(at<uint8_t*>(u, 0xc4), 0x7c) &= 0xffffff7fu;
        at<uint32_t>(at<uint8_t*>(u, 0xc4), 0x7c) |= 8u;
        input_dispatch(at(u, 0xcc), 0x225, 1, 0);
        input_dispatch(at(u, 0xcc), 0x228, 0, 0);
    }
    at(p, 0x114) = 5;
    at(p, 0x11c) = 5;
    std::memset(msg, 0, sizeof msg);
    msg[1] = at(sel, 8);
    msg[10] = 1;
    msg[12] = 0x3f800000;  // 1.0f
    for (int i = 0; i < 7; ++i) {
        const int* const src = reinterpret_cast<const int*>(0x5764d0 + i * 12);
        at<float>(msg, 0xc) = *reinterpret_cast<const float*>(src + 1) + g_float_55c3b0;
        msg[0] = (static_cast<int8_t>(i) & 1) | 0x7e;
        msg[2] = src[0];
        msg[4] = src[2];
        uint8_t* const u = reinterpret_cast<uint8_t*>(dispatch_113_49ade0(msg, 0));
        at(p, 0x120 + i * 4) = at(u, 0x10);
        at<uint32_t>(u, 0x18) &= 0xef9fffffu;
        at<uint32_t>(at<uint8_t*>(u, 0xc4), 0x7c) &= 0xffffff7fu;
        at<uint32_t>(at<uint8_t*>(u, 0xc4), 0x7c) |= 8u;
        input_dispatch(at(u, 0xcc), 0x225, 1, 0);
        input_dispatch(at(u, 0xcc), 0x228, 0, 0);
    }
    at(p, 0x13c) = 7;
    at(p, 0x144) = 7;
    dispatch_c9_4dbe10(p, reinterpret_cast<const int*>(0x576410), reinterpret_cast<const int*>(0x576420));
    uint8_t* const w = static_cast<uint8_t*>(send_11a_49ad60(at(p, 0xf4)));
    if (w) {
        at<uint32_t>(w, 0x18) &= 0xefbfffffu;
        input_dispatch(at(w, 0xcc), 0x1c14, 0, 0);
        input_dispatch(at(w, 0xcc), 0x228, 0, 0);
    }
    c3m3_create_dome_4da880(p);
    int model = reinterpret_cast<int>(p);
    const int xf[8] = {0, 0, 0, 0, 0, 0, 0x3f800000, 0x3f800000};
    file_load_dispatch_wrapper_545d20(reinterpret_cast<const char*>(0x577930), display_get(), &model, 1.25f);
    uint8_t* const obj = static_cast<uint8_t*>(dynamic_object_create_5400b0(global_5b7f14_get(), model, 0, 0, xf, 0));
    at<uint8_t*>(p, 0x168) = obj;
    if (obj) at<uint32_t>(obj, 0xc) |= 0x40u;
    return create_hand_object_4db520(p);
}
RE_HOOK(0x4da0b0, c3m3_create_in_game_units_4da0b0, "83 ec 64 53 55 56 57");

namespace {
auto* const camera_control_end_4f1bc0 = re::orig<int __cdecl()>(0x4f1bc0);
const float& g_float_55c310 = re::global<const float>(0x55c310);
const float& g_float_55c4c4 = re::global<const float>(0x55c4c4);
const float& g_float_55c4e0 = re::global<const float>(0x55c4e0);
const float& g_float_55c6b8 = re::global<const float>(0x55c6b8);
const float& g_float_55c890 = re::global<const float>(0x55c890);
}  // namespace

// C1M7: Missionsablauf nach Zustand +0x64 (0: Start 0x4d1380; 1: nach Zeit +0x60 Kamerafahrt 0x574d04/0x574d60 mit
// Strike Team 0x4d1e10, später Kameraende 0x4f1bc0; 1 bis 3, 5, 6: Ereignisse über 0x4d1470 nach Flags in *p, Zeit
// +0x48, Zonenprüfung 0x4d1f90, Geschwindigkeit 0x4d2470, Nähe 0x4d3360 und Truppenzählung; 4: Zustand 5; 5: Bergung,
// Zustand 6). Sprungtabelle 0x4d1364 aus der Exe gelesen. Rückgabe: Ergebnis des letzten Aufrufs, sonst 0 (im Original
// Restwert in EAX).
// FUNCTION: STTA 0x4d0f80
int __cdecl c1m7_update_4d0f80(int a, uint32_t* p) {
    uint8_t* const b = reinterpret_cast<uint8_t*>(p);
    auto t48 = [b] { return at<float>(b, 0x48); };
    auto ev = [a, p](uint32_t e) { return fn_4d1470(a, p, e); };
    const uint32_t state = p[0x19];
    int r = 0;
    uint32_t f;
    switch (state) {
        case 0:
            return c1m7_begin_mission_4d1380(a, p);
        case 1:
            if (!(p[0] & 0x20000000)) {
                const float t = frame_seconds_get() + at<float>(b, 0x60);
                at<float>(b, 0x60) = t;
                if (t > g_float_55c3b0) {
                    f = p[0];
                    if (!(f & 0x10000000)) {
                        p[0] = f | 0x10000000;
                        uint8_t* const g = global_5b859c_addr();
                        at(g, 0) = 0;
                        at(g, 0x68) = 5;
                        const void* const from = reinterpret_cast<const void*>(0x574d04);
                        const void* const to = reinterpret_cast<const void*>(0x574d60);
                        camera_control_setup_4f18b0(from, to, from, to, 1.0f);
                        r = c1m7_make_strike_team_non_passive_4d1e10_p(p);
                    } else if (t > g_float_55c890) {
                        p[0] = f | 0x20000000;
                        r = camera_control_end_4f1bc0();
                    }
                }
            }
            f = p[0];
            if (!(f & 4) && (f & 0x20000000) && t48() > g_float_55c4e0) r = ev(4);
            f = p[0];
            if (!(f & 9) && (f & 4) && t48() > g_float_55c310) return ev(8);
            return r;
        case 2:
            f = p[0];
            if (!(f & 0x11) && (f & 8) && t48() > g_float_55c310) r = ev(0x10);
            f = p[0];
            if (!(f & 0x20) && (f & 0x10) && t48() > g_float_55c4e4) r = ev(0x20);
            f = p[0];
            if (!(f & 0x400) && (f & 0x200) && t48() > g_float_55c4c4) r = ev(0x400);
            f = p[0];
            if (!(f & 0x800) && (f & 0x400) && t48() > g_float_55c6b8) return ev(0x800);
            return r;
        case 3:
            f = p[0];
            if (!(f & 0x4000) && (f & 0x400) && (f & 0x1000)) {
                at<float>(b, 0x58) = frame_seconds_get() + at<float>(b, 0x58);
                if (grid_zone_query_4d1f90(p) == 0) r = ev(0x4000);
                if (at<float>(b, 0x58) > g_float_one) at(b, 0x58) = 0;
            }
            f = p[0];
            if (!(f & 0x2000) && (f & 0x4000)) r = ev(0x2000);
            f = p[0];
            if (!(f & 0x8000) && (f & 0x4000) && c1m7_check_velocity_distance_4d2470(p) == 1) r = ev(0x8000);
            f = p[0];
            if (!(f & 0x100000) && (f & 0x8000) && t48() > g_float_55c6b8) return ev(0x100000);
            return r;
        case 4:
            p[0x19] = 5;
            return 4;
        case 5:
            if (!(p[0] & 0x80000)) {
                const float t = frame_seconds_get() + at<float>(b, 0x4c);
                at<float>(b, 0x4c) = t;
                if (t > g_float_55c344) r = ev(0x80000);
            }
            f = p[0];
            if (!(f & 0x200000) && (f & 0x80000) && near_574ab8_4d3360() == 1) r = ev(0x200000);
            f = p[0];
            if (!(f & 0x1000000) && (f & 0x800000)) {
                uint8_t* const s = send_11b_49adc0();
                if (s && unit_count_flag_filter_497ba0(at(s, 8), 0x1004000, 0x10000000) == 0) {
                    bt_log(reinterpret_cast<const char*>(0x5753bc));  // "C1M7: Player troopers retrieved"
                    f = p[0];
                    r = (f & 0x2000000) ? static_cast<int>(f) : ev(0x2000000);
                    p[0x19] = 6;
                    return r;
                }
            }
            return r;
        case 6:
            f = p[0];
            if (!(f & 0x4000000) && (f & 0x2000000) && at(b, 0xbc) == 4) {
                bt_log(reinterpret_cast<const char*>(0x575390));  // "C1M7: Retrieval escort troopers r..."
                p[0] |= 0x5000000;
            }
            f = p[0];
            if (!(f & 0x8000000) && (f & 0x1000000) && t48() > g_float_55c3b0) return ev(0x8000000);
            return r;
        default:
            return static_cast<int>(state);
    }
}
RE_HOOK(0x4d0f80, c1m7_update_4d0f80, "56 8b 74 24 0c 57 8b 46 64");

// ---- Paket w18_3: C1M7-Ereignisse, Phasen 0x4d4170, C3M3-Ablauf und C3M3-Ereignisse
namespace {
auto* const set_flag1_send_1713_4e8340 = re::orig<uint32_t* __cdecl(int, void*, int)>(0x4e8340);
auto* const global_5b7ecc_get = re::orig<int __cdecl()>(0x4f0030);
auto* const list_entry_clear_flag20_4f9c90 = re::orig<int __cdecl(int)>(0x4f9c90);
auto* const units_set_flag_800000_4f17d0 = re::orig<void __cdecl()>(0x4f17d0);
auto* const net_object_add_489930 = re::orig<void* __cdecl(void*, const void*, float, const void*)>(0x489930);
auto* const tree_rebuild_4897a0 = re::orig<void __cdecl(void*)>(0x4897a0);
auto* const table_entry_deactivate_4f2da0 = re::orig<int __cdecl(int)>(0x4f2da0);
auto* const sound_stream_close_then_play_field_74_4f2330 = re::orig<int __cdecl()>(0x4f2330);
auto* const handles_notify_5b8374_4f1880 = re::orig<unsigned __cdecl(int, int, int)>(0x4f1880);
auto* const sound_stream_close_if_enabled_4f51c0 = re::orig<int __cdecl(int)>(0x4f51c0);
auto* const c3m3_update_egg_fall_4db860 = re::orig<int __cdecl(int, void*)>(0x4db860);
auto* const c3m3_trigger_4d9d30 = re::orig<int __cdecl(int, void*, int)>(0x4d9d30);
auto* const sound_get_volume_4f9dd0 = re::orig<double __cdecl()>(0x4f9dd0);
auto* const global_5b7e84_get = re::orig<int __cdecl()>(0x4f3a30);
auto* const global_5b4634_exchange = re::orig<int __cdecl(int)>(0x4972d0);
auto* const list_entry_set_flag20_4f9c70 = re::orig<int __cdecl(int)>(0x4f9c70);
auto* const list_entry_set_flag200_4f9cb0 = re::orig<int __cdecl(int, int)>(0x4f9cb0);
auto* const obj_nearest_by_name1c_54aa40 = re::orig<int __cdecl(void*, const char*, const float*, void*)>(0x54aa40);
auto* const table_instance_new_5379f0 = re::orig<void* __cdecl(int, void*, int, void*, int)>(0x5379f0);
uint8_t& g_5b188c = re::global<uint8_t>(0x5b188c);
const float& g_float_55c358 = re::global<const float>(0x55c358);
const float& g_float_55c404 = re::global<const float>(0x55c404);
const float& g_float_55c51c = re::global<const float>(0x55c51c);
const float& g_float_55c550 = re::global<const float>(0x55c550);
const float& g_float_55c564 = re::global<const float>(0x55c564);
const float& g_float_55c66c = re::global<const float>(0x55c66c);
const float& g_float_55c840 = re::global<const float>(0x55c840);
const float& g_float_55c8c8 = re::global<const float>(0x55c8c8);
const float& g_float_55c8cc = re::global<const float>(0x55c8cc);
const float& g_float_55c8d0 = re::global<const float>(0x55c8d0);

void log_w183(uint32_t s) {
    bt_log(reinterpret_cast<const char*>(s));
}
}  // namespace

// C1M7: Ereignis e (ein Bit) auslösen: Log-Text, Bit e in *p setzen und die Aktion dazu (Dialog 0x4e8340 mit Tabelle
// 0x5749c8 ff., Absturzgeräusch 0x30f, Tabellenobjekte 0x51ba50, DeSilva und Zim schalten Leuchtfeuer ab, Gehirn
// abtransportieren, Leuchtfeuer 0x4d2330, Rückzug, Sieg 0x924). Meist danach +0x48 = 0. Sprungtabelle 0x4d1a98/0x4d1ab0
// aus der Exe gelesen (4, 8, 0x10, 0x20, 0x100). Rückgabe wie EAX (nach sample_stop und tree_rebuild hier 0).
// FUNCTION: STTA 0x4d1470
int __cdecl fn_4d1470(int a, void* pv, uint32_t e) {
    uint32_t* const p = static_cast<uint32_t*>(pv);
    auto dialog = [a, p](uint32_t bit, uint32_t tbl) {
        p[0] |= bit;
        return reinterpret_cast<int>(set_flag1_send_1713_4e8340(a, p, static_cast<int>(tbl)));
    };
    auto tbl_new = [](uint32_t x, uint32_t y, int z) {
        return reinterpret_cast<int>(table_instance_new_1f_51ba50(static_cast<int>(x), static_cast<int>(y), z));
    };
    int r;
    switch (e) {
        case 4:
            log_w183(0x57574c);  // "C1M7: Play SS1 dialogue"
            r = dialog(4, 0x5749c8);
            break;
        case 8:
            log_w183(0x575730);
            r = dialog(8, 0x5749e0);
            break;
        case 0x10: {
            log_w183(0x575714);  // "C1M7: Play SS3 crash sound"
            p[0] |= 0x10;
            sound_play_slot_plain_4f4870(0x30f, reinterpret_cast<const void*>(global_5b7f18_get() + 0x18));
            uint32_t s[8] = {0, 0, 0, 0x3fc00000, 0x40000000, 1, 0x437a0000, 0x32};
            const uint32_t* const g = reinterpret_cast<const uint32_t*>(global_5b7f18_get() + 0x18);
            s[0] = g[0];
            s[1] = g[1];
            s[2] = g[2];
            r = input_dispatch(global_5b7ecc_get(), 0x637, reinterpret_cast<int>(s), 0);
            break;
        }
        case 0x20: {
            log_w183(0x5756f8);
            dialog(0x20, 0x5749f8);
            void* const u = send_11a_49ad60(static_cast<int>(p[0x22]));
            r = u ? input_dispatch(at(u, 0xcc), 0x228, 1, 0) : 0;
            break;
        }
        case 0x100:
            log_w183(0x5756d8);  // "C1M7: Tanker triggered (SS5)"
            p[0] |= 0x100;
            c1m7_wall_links_4d32d0(1);
            r = tbl_new(p[3], p[0x21], a);
            p[6] = static_cast<uint32_t>(r);
            break;
        case 0x200:
            log_w183(0x5756b0);  // "C1M7: Rescue DeSilva triggered"
            p[0] |= 0x200;
            p[7] = static_cast<uint32_t>(tbl_new(p[4], p[0x22], a));
            r = -1;
            if (p[0x1d] != 0xffffffffu) {
                log_w183(0x57568c);  // "C1M7: DeSilva deactivates beacon"
                list_clear_flag1_5b7edc_494ad0(static_cast<int>(p[0x1b]));
                list_entry_clear_flag20_4f9c90(static_cast<int>(p[0x1d]));
                if (p[0x20] != 0xffffffffu) {
                    sample_stop_4f4c70(static_cast<int>(p[0x20]));
                    p[0x20] = 0xffffffffu;
                    r = 0;
                }
            }
            break;
        case 0x400:
            log_w183(0x575618);
            dialog(0x400, 0x574a28);
            r = reinterpret_cast<int>(clear_unit_flags_ee7fffff_4d1bb0(p));
            break;
        case 0x800:
            log_w183(0x575648);
            r = dialog(0x800, 0x574a40);
            break;
        case 0x1000:
            log_w183(0x5755ec);  // "C1M7: Spitters attacking Sigma5"
            p[0] |= 0x1000;
            return c1m7_spitters_attack_sigma_4d34f0();
        case 0x2000:
            log_w183(0x5755c4);  // "C1M7: Found Zim and Sigma5 troopers"
            p[0] |= 0x2000;
            if (p[0x1e] == 0xffffffffu) return -1;
            log_w183(0x5755a4);
            return list_entry_clear_flag20_4f9c90(static_cast<int>(p[0x1e]));
        case 0x4000:
            log_w183(0x575584);  // "C1M7: Prepare to haul brain"
            p[0] |= 0x4000;
            units_collect_21c_4f1740();
            c1m7_set_5b859c_mode80_idx_4d3390(p, 1);
            r = c1m7_enable_sigma5_4d1c00(p);
            break;
        case 0x8000:
            log_w183(0x575530);
            p[0] |= 0x8000;
            r = c1m7_sigma5_begins_hauling_brain_4d22b0(p);
            break;
        case 0x20000:
            log_w183(0x575554);
            p[0] |= 0x20000;
            return c1m7_set_5b859c_mode80_idx_4d3390(p, 2);
        case 0x40000:
            log_w183(0x5754fc);
            p[0] |= 0x40000;
            units_set_flag_800000_4f17d0();
            return camera_control_end_4f1bc0();
        case 0x80000:
            log_w183(0x5754d8);  // "C1M7: Create flares for retrieval"
            p[0] |= 0x80000;
            fn_4d2330(p, 2, 3);
            p[0x52] = reinterpret_cast<uint32_t>(net_object_add_489930(
                reinterpret_cast<void*>(g_node_5d20fc), reinterpret_cast<const void*>(0x574aa0), 2.0f, &g_5b188c));
            p[0x53] = reinterpret_cast<uint32_t>(net_object_add_489930(
                reinterpret_cast<void*>(g_node_5d20fc), reinterpret_cast<const void*>(0x574aac), 2.0f, &g_5b188c));
            tree_rebuild_4897a0(reinterpret_cast<void*>(g_node_5d20fc));
            return 0;
        case 0x100000:
            log_w183(0x5754a4);
            dialog(0x100000, 0x574a58);
            r = table_entry_flag4_set_4f2d00(static_cast<int>(p[0x4f]));
            break;
        case 0x200000:
            log_w183(0x575454);
            return dialog(0x200000, 0x574a70);
        case 0x800000:
            log_w183(0x575484);  // "C1M7: Retrieval boat landed"
            p[0] |= 0x800000;
            return reinterpret_cast<int>(p);
        case 0x2000000:
            log_w183(0x575434);  // "C1M7: Retrieval escort leave"
            p[0] |= 0x2000000;
            table_entry_deactivate_4f2da0(static_cast<int>(p[0x4f]));
            c1m7_set_5b859c_mode80_4d3460(p);
            c1m7_send_escorts_to_retrieval_zone_4d2230(p);
            log_w183(0x575418);                                     // "C1M7: Play victory music"
            r = sound_stream_close_then_play_8_4f2350(0, nullptr);  // Nachbau liest keine Argumente
            break;
        case 0x8000000:
            log_w183(0x5753fc);  // "C1M7: Mission completed"
            p[0] |= 0x8000000;
            r = input_dispatch(global_5b7e88_get(), 0x924, 1, 3);
            p[0x19] = 7;
            break;
        default:
            return static_cast<int>(e < 0x200 ? e - 4 : e);  // EAX nach dem Vergleich (unter 0x200: e - 4)
    }
    p[0x12] = 0;
    return r;
}
RE_HOOK(0x4d1470, fn_4d1470, "8b 44 24 0c 83 ec 20 3d 00 40 00 00");

// Missionsphasen (Phase +0x18, Merker +0x28, Freigaben +0x2c): nichts bei Bit 0 in +0x28 oder bei Bit 4 ohne Bit 2;
// sonst je Phase 1 bis 12 die Aktion und Wechsel per 0x4d4b00 in die nächste (Rückgabe 1), sonst 0. Phase 3: Explosion
// (Nachricht 0x637, Sprite airexplode.ppm, zwei Effekte 0xf1 am Objekt "Blast", drei Einträge 0x538f00), "Building"
// bekommt Bit 4, "Horizontal Gate" verliert es. Sprungtabelle 0x4d4828 aus der Exe gelesen.
// FUNCTION: STTA 0x4d4170
int __cdecl fn_4d4170(int a, void* pv) {
    uint8_t* const p = static_cast<uint8_t*>(pv);
    const uint32_t f = at<uint32_t>(p, 0x28);
    if (f & 1) return 0;
    if (!(f & 2) && (f & 4)) return 0;
    auto unlocked = [p](uint8_t bit) { return (at<uint8_t>(p, 0x2c) & bit) != 0; };
    switch (at<uint32_t>(p, 0x18)) {
        case 1: {
            int t[5] = {1, 0, 0x3f000000, 0x40800000, 0x40800000};  // t[1] setzt das Original nicht
            input_dispatch(global_5b7ef0_get(), 0x161d, reinterpret_cast<int>(t), 0);
            at(p, 0x4c) = 0;
            at<uint32_t>(p, 0x50) = 0x3f800000;
            at(p, 0x54) = 0;
            at(p, 0x70) = 1;
            at<void*>(p, 0xc) = table_instance_new_1f_51ba50(at(p, 0), 0, 0);
            phase_enter_set_timer_4d4b00(a, p, 2);
            return 1;
        }
        case 2:
            if (!unlocked(1)) return 0;
            list_set_flag1_5b7edc_494a90(at(p, 0x1a0));
            phase_enter_set_timer_4d4b00(a, p, 3);
            return 1;
        case 3: {
            if (!unlocked(2)) return 0;
            int s8[8] = {0, 0, 0, 0x40000000, 0x40000000, 1, 0x447a0000, 0x32};
            const int* const g = reinterpret_cast<const int*>(global_5b7f18_get() + 0x18);
            s8[0] = g[0];
            s8[1] = g[1];
            s8[2] = g[2];
            input_dispatch(global_5b7ecc_get(), 0x637, reinterpret_cast<int>(s8), 0);
            uint32_t s[26];
            uint8_t* const disp = static_cast<uint8_t*>(display_get());
            uint8_t* const rt = at<uint8_t*>(at<void*>(disp, 0x74), 8);
            using LoadFn = int(__cdecl*)(void* display, const char* name, void* dst, int flag);
            reinterpret_cast<LoadFn>(at<uintptr_t>(rt, 0x7c))(display_get(), reinterpret_cast<const char*>(0x5651b0),
                                                              &s[13], 1);
            s[0] = 0x40a00000;
            s[1] = 0x41c80000;
            s[2] = 0x41c80000;
            s[3] = 0x41000000;
            s[15] = 0x1e;
            s[4] = 0x437f0000;
            s[5] = 0x437f0000;
            s[6] = 0x437f0000;
            s[7] = 0x437f0000;
            s[8] = 0;
            s[9] = 0;
            s[10] = 0x43000000;
            s[11] = 0;
            s[24] = 0x4d4860;  // Rückruf im Original
            s[25] = 3;
            s[14] = 0x3b83126f;
            s[12] = 0x3f333333;
            s[23] = 0x3f800000;
            s[19] = 0;
            s[20] = 0;
            s[21] = 0;
            s[22] = 0x3f800000;
            const uint32_t* const blast =
                reinterpret_cast<const uint32_t*>(foreach_result_488110(g_node_5d20fc, 0x575ccc) + 0x10);
            s[16] = blast[0];
            s[17] = blast[1];
            s[18] = blast[2];
            sound_play_slot_plain_4f4870(0x2bc, &s[16]);
            table_instance_new_5379f0(0xf1, nullptr, 0, s, 0);
            s[0] = 0x41c80000;
            s[1] = 0x40a00000;
            s[2] = 0x41000000;
            s[3] = 0x41c80000;
            table_instance_new_5379f0(0xf1, nullptr, 0, s, 0);
            float v[7];
            std::memcpy(&v[0], &s[16], 4);
            std::memcpy(&v[1], &s[17], 4);
            float z;
            std::memcpy(&z, &s[18], 4);
            v[2] = z + g_float_55c3ec;
            v[3] = 0.0f;
            v[4] = 0.0f;
            v[5] = 0.0f;
            v[6] = 1.0f;
            const int* const vi = reinterpret_cast<const int*>(v);
            list_d0_add_entry_538f00(global_5b7f14_get(), at(p, 0x18c), vi, 0x41700000, 0x41700000, 0x3f800000, nullptr,
                                     0x180a88);
            v[2] = v[2] + g_float_55c380;
            void* const e2 = list_d0_add_entry_538f00(global_5b7f14_get(), at(p, 0x188), vi, 0x41200000, 0x41200000,
                                                      0x3f800000, nullptr, 0x180a88);
            v[0] = v[0] + g_float_55c340;
            v[1] = v[1] - g_float_55c340;
            list_d0_add_entry_538f00(global_5b7f14_get(), at(p, 0x18c), vi, 0x41500000, 0x41500000, 0x3f800000, nullptr,
                                     0x180a88);
            if (e2) fields58_5c_set_538ee0(e2, 0x4d4aa0, 0);
            uint32_t w[3] = {0x446a4000, 0x42a20000, 0x41700000};  // 937, 81, 15
            uint8_t* obj = nullptr;
            obj_nearest_by_name1c_54aa40(reinterpret_cast<void*>(global_5b7f14_get()),
                                         reinterpret_cast<const char*>(0x56bcf8), reinterpret_cast<const float*>(w),
                                         &obj);  // "Building"
            at<uint32_t>(at<uint8_t*>(obj, 8), 0x20) |= 4;
            w[0] = 0x446a4000;
            w[1] = 0x42a20000;
            w[2] = 0x41700000;
            obj_nearest_by_name1c_54aa40(reinterpret_cast<void*>(global_5b7f14_get()),
                                         reinterpret_cast<const char*>(0x575cd4), reinterpret_cast<const float*>(w),
                                         &obj);  // "Horizontal Gate"
            at<uint32_t>(at<uint8_t*>(obj, 8), 0x20) &= 0xfffffffbu;
            foreach_node_cb_4d4c70_4d4c30(0x575ce4);
            computer_spawn_markers_4d48f0(p);
            phase_enter_set_timer_4d4b00(a, p, 4);
            return 1;
        }
        case 4:
            if (!unlocked(4)) return 0;
            phase_enter_set_timer_4d4b00(a, p, 5);
            return 1;
        case 5:
            send_72b_4add70(locale_get_string_offset(0x32f, 5), 1);
            send_1713_530c70(global_5b82c8_get(), 0x575c40);
            list_entry_set_flag20_4f9c70(at(p, 0x1b0));
            list_entry_set_flag200_4f9cb0(at(p, 0x1b0), 1);
            phase_enter_set_timer_4d4b00(a, p, 6);
            return 1;
        case 6:
            if (!unlocked(0x10)) return 0;
            list_remove_by_key_494b10(at(p, 0x1a4));
            list_delete_by_key_4f9c20(at(p, 0x1b0));
            global_5b4634_exchange(1);
            at<void*>(p, 0x14) = table_instance_new_1f_51ba50(at(p, 8), at(at<uint8_t*>(p, 0x184), 0x10), 0);
            phase_enter_set_timer_4d4b00(a, p, 7);
            return 1;
        case 7:
            if (!unlocked(0x20)) return 0;
            phase_enter_set_timer_4d4b00(a, p, 8);
            return 1;
        case 8:
            phase_enter_set_timer_4d4b00(a, p, 9);
            return 1;
        case 9:
            if (at<float>(p, 0x78) > at<float>(p, 0x198)) {
                at(p, 0x78) = 0;
                toggle_flash_entries_4d4d00(p);
            }
            if (!unlocked(0x40)) return 0;
            send_1713_530c70(global_5b82c8_get(), 0x575c88);
            phase_enter_set_timer_4d4b00(a, p, 10);
            return 1;
        case 10:
            global_5b4634_exchange(0);
            table_entry_flag4_set_4f2d00(at(p, 0x350));
            c3m1_create_flares_4d5290(p, 0, 1);
            phase_enter_set_timer_4d4b00(a, p, 0xb);
            return 1;
        case 11:
            count_units_set_30_4d40d0(a, p);
            if (!unlocked(0x80)) return 0;
            sound_stream_close_then_play_8_4f2350(0, nullptr);  // Nachbau liest keine Argumente
            phase_enter_set_timer_4d4b00(a, p, 0xc);
            return 1;
        case 12:
            input_dispatch(global_5b7e88_get(), 0x924, 1, 10);
            return 0;
        default:
            return 0;
    }
}
RE_HOOK(0x4d4170, fn_4d4170, "81 ec c0 00 00 00 53 56");

// C3M3: Ereignis e (ein Bit) auslösen: Log-Text, Bit e in *p setzen und die Aktion dazu (Dialoge 0x4e8340 mit Tabelle
// 0x5761c8 ff., Bugloch-Wellen 0x4f1880, Bergungsboote und -zonen, Techniker, Sieg 0x924). Meist danach +0x9c = 0.
// Sprungtabelle 0x4d9c88/0x4d9ca4 aus der Exe gelesen (4 bis 0x80). Rückgabe wie EAX (nach 0x4f3180 hier 0).
// FUNCTION: STTA 0x4d9560
int __cdecl c3m3_mission_event_4d9560(int a, void* pv, uint32_t e) {
    uint32_t* const p = static_cast<uint32_t*>(pv);
    auto dialog = [a, p](uint32_t tbl) {
        return reinterpret_cast<int>(set_flag1_send_1713_4e8340(a, p, static_cast<int>(tbl)));
    };
    auto tbl_new = [](uint32_t x) {
        return reinterpret_cast<int>(table_instance_new_1f_51ba50(static_cast<int>(x), 0, 0));
    };
    int r;
    switch (e) {
        case 4:
            log_w183(0x57774c);  // "C3M3: Dropship clear"
            p[0] |= 4;
            log_w183(0x577730);  // "C3M3: Play battle music"
            r = sound_stream_close_then_play_field_74_4f2330();
            break;
        case 8:
            log_w183(0x577710);  // "C3M3: Found Col Cheng (SS1)"
            p[0] |= 8;
            log_w183(0x5776f4);
            dialog(0x5761c8);
            c3m3_cheng_deactivates_psi_4db120(p);
            release_npc_f0_fc_4db730(p);
            r = list_clear_flag1_5b7edc_494ad0(static_cast<int>(p[0x33]));
            break;
        case 0x10:
            log_w183(0x5776c4);
            p[0] |= 0x10;
            log_w183(0x5776a8);
            r = dialog(0x5761e0);
            break;
        case 0x20:
            log_w183(0x577680);
            p[0] |= 0x20;
            log_w183(0x577664);
            r = dialog(0x5761f8);
            break;
        case 0x40:
            log_w183(0x577640);
            p[0] |= 0x40;
            log_w183(0x577624);
            r = dialog(0x576210);
            break;
        case 0x80:
            log_w183(0x577600);
            p[0] |= 0x80;
            log_w183(0x5775e4);
            r = dialog(0x576228);
            break;
        case 0x100:
            log_w183(0x5775c8);
            p[0] |= 0x100;
            r = dialog(0x576240);
            break;
        case 0x200:
            log_w183(0x57752c);  // "C3M3: Egg Fall (SS6)"
            p[0] |= 0x200;
            r = c3m3_pushed_units_selection_4db790(a, p);
            break;
        case 0x400:
            log_w183(0x577568);
            p[0] |= 0x400;
            dialog(0x576258);
            log_w183(0x577544);  // "C3M3: 2nd wave bugholes triggered"
            r = static_cast<int>(handles_notify_5b8374_4f1880(2, 0, 0x41200000));
            break;
        case 0x800:
            log_w183(0x5775a0);  // "C3M3: Arrive at Psychic Academy"
            p[0] |= 0x800;
            log_w183(0x577584);
            dialog(0x576280);
            list_clear_flag1_5b7edc_494ad0(static_cast<int>(p[0x35]));
            r = list_entry_clear_flag20_4f9c90(static_cast<int>(p[0x36]));
            break;
        case 0x1000: {
            log_w183(0x577510);
            p[0] |= 0x1000;
            r = dialog(0x5762b0);
            uint32_t f1 = p[1];
            if (!(f1 & 8)) {
                p[1] = f1 | 8;
                r = unit_slot_stop_14c_4dca70(p, 0);
            }
            f1 = p[1];
            if (!(f1 & 0x10)) {
                p[1] = f1 | 0x10;
                r = unit_slot_stop_14c_4dca70(p, 1);
            }
            f1 = p[1];
            if (f1 & 0x20) {
                r = static_cast<int>(f1);
            } else {
                p[1] = f1 | 0x20;
                r = unit_slot_stop_14c_4dca70(p, 2);
            }
            break;
        }
        case 0x2000:
            log_w183(0x5774d4);  // "C3M3: Found Technicians (SS11)"
            p[0] |= 0x2000;
            log_w183(0x5774b8);
            dialog(0x5762e0);
            r = list_clear_flag1_5b7edc_494ad0(static_cast<int>(p[0x34]));
            p[0x29] = 0;
            return r;
        case 0x4000:
            log_w183(0x5774f4);
            p[0] |= 0x4000;
            return dialog(0x5762f8);
        case 0x8000:
            log_w183(0x57749c);
            p[0] |= 0x8000;
            return dialog(0x576310);
        case 0x10000:
            log_w183(0x5773fc);
            p[0] |= 0x10000;
            r = tbl_new(p[0xc]);
            p[0x17] = static_cast<uint32_t>(r);
            return r;
        case 0x20000:
            log_w183(0x57744c);
            p[0] |= 0x20000;
            log_w183(0x577424);
            missioncont_unlock_rzone_4f3180(static_cast<int>(p[0x73]));
            return c3m3_set_retrieval_zone_ability_4da7e0(reinterpret_cast<void*>(p[0x73]), 5);
        case 0x40000:
            log_w183(0x577474);
            p[0] |= 0x40000;
            list_entry_clear_flag20_4f9c90(static_cast<int>(p[0x37]));
            r = tbl_new(p[0xd]);
            p[0x18] = static_cast<uint32_t>(r);
            return r;
        case 0x200000:
            log_w183(0x5773d0);
            p[0] |= 0x200000;
            r = tbl_new(p[0xa]);
            p[0x15] = static_cast<uint32_t>(r);
            return r;
        case 0x400000:
            log_w183(0x577378);
            p[0] |= 0x400000;
            log_w183(0x57734c);
            missioncont_unlock_rzone_4f3180(static_cast<int>(p[0x74]));
            c3m3_set_retrieval_zone_ability_4da7e0(reinterpret_cast<void*>(p[0x74]), 5);
            r = c3m3_send_technicians_4dac70(p);
            p[0x29] = 0;
            return r;
        case 0x800000:
            log_w183(0x5773a4);
            p[0] |= 0x800000;
            r = tbl_new(p[0xb]);
            p[0x16] = static_cast<uint32_t>(r);
            return r;
        case 0x2000000:
            log_w183(0x577314);  // "C3M3: 4th wave bugholes triggered"
            p[0] |= 0x2000000;
            return static_cast<int>(handles_notify_5b8374_4f1880(4, 0, 0x40a00000));
        case 0x8000000:
            log_w183(0x5772d4);  // "C3M3: Cleared for retrieval"
            p[0] |= 0x8000000;
            r = table_entry_flag4_set_4f2d00(static_cast<int>(p[0x72]));
            break;
        case 0x10000000:
            log_w183(0x5772f4);
            p[0] |= 0x10000000;
            r = tbl_new(p[0xe]);
            p[0x19] = static_cast<uint32_t>(r);
            return r;
        case 0x20000000:
            log_w183(0x5772b4);  // "C3M3: Retrieval boat landed"
            p[0] |= 0x20000000;
            missioncont_unlock_rzone_4f3180(static_cast<int>(p[0x72]));
            return 0;
        case 0x40000000:
            log_w183(0x57727c);  // "C3M3: Play retrieval out"
            p[0] |= 0x40000000;
            p[0x1a] = static_cast<uint32_t>(tbl_new(p[0xf]));
            log_w183(0x577260);  // "C3M3: Play victory music"
            sound_stream_close_if_enabled_4f51c0(7);
            r = sound_stream_close_then_play_8_4f2350(0, nullptr);  // Nachbau liest keine Argumente
            break;
        case 0x80000000:
            log_w183(0x577298);  // "C3M3: Mission completed"
            p[0] |= 0x80000000;
            r = input_dispatch(global_5b7e88_get(), 0x924, 1, 5);
            p[0x31] = 8;
            break;
        default:
            return static_cast<int>(e < 0x100 ? e - 4 : e);  // EAX nach dem Vergleich (unter 0x100: e - 4)
    }
    p[0x27] = 0;
    return r;
}
RE_HOOK(0x4d9560, c3m3_mission_event_4d9560, "8b 44 24 0c 56 3d 00 80 00 00");

// C3M3: Missionsablauf nach Zustand +0xc4 (0: Start 0x4d9510; 2, 3, 5, 7: Ereignisse 0x4d9560 nach Bits in *p, +4, +8,
// +0x10, +0x14 und Zeit +0x9c, Lastwagen 0x4d9fd0, Eierfall 0x4db860, Auslöser 0x4d9d30 nach Zeit +0xa0 und Lautstärke,
// Truppen 0x4dcb30/0x4dcba0/0x4dcad0 nach Zeit +0xc0; 6: Zustand 7). Danach bei global_5b7e84 == 1 die Bergung (Zeit
// +0xa4). Sprungtabelle 0x4d94e4 aus der Exe gelesen. Rückgabe: global_5b7e84 bzw. letzter Aufruf im Bergungsteil,
// sonst 1 (im Original Restwert in EAX, teils das Statuswort aus FNSTSW).
// FUNCTION: STTA 0x4d8e00
int __cdecl c3m3_update_4d8e00(int a, void* pv) {
    uint8_t* const b = static_cast<uint8_t*>(pv);
    uint32_t* const p = static_cast<uint32_t*>(pv);
    auto ev = [a, pv](uint32_t e) { return c3m3_mission_event_4d9560(a, pv, e); };
    auto trig = [a, pv](int code) { return c3m3_trigger_4d9d30(a, pv, code); };
    auto t9c = [b] { return at<float>(b, 0x9c); };
    auto tick = [b](int off) {
        const float t = frame_seconds_get() + at<float>(b, off);
        at<float>(b, off) = t;
        return t;
    };
    uint32_t f;
    switch (p[0x31]) {
        case 0:
            c3m3_begin_mission_4d9510(reinterpret_cast<void*>(a), pv);
            break;
        case 2:
            if (!(p[0] & 0x40) && (p[1] & 4) && t9c() > g_float_55c4b0) ev(0x40);
            break;
        case 3:
            f = p[0];
            if (!(f & 0x80) && (f & 0x40) && t9c() > g_float_55c8d0) ev(0x80);
            f = p[0];
            if (!(f & 0x100) && (f & 0x80) && t9c() > g_float_55c3bc) ev(0x100);
            if ((p[0] & 0x200) && !(p[2] & 0x8000)) c3m3_update_egg_fall_4db860(a, pv);
            if (!(p[0] & 0x400) && (p[2] & 0x8000) && t9c() > g_float_55c344) ev(0x400);
            break;
        case 5:
            if (!(p[4] & 2) && (p[0] & 0x800) && t9c() > g_float_one) c3m3_truck_event_4d9fd0(a, pv, 2);
            if (!(p[0] & 0x1000) && (p[4] & 4) && t9c() > g_float_55c344) ev(0x1000);
            f = p[4];
            if (!(f & 0x10) && (f & 8) && (p[5] & 2)) c3m3_truck_event_4d9fd0(a, pv, 0x10);
            if (p[4] & 0x10) {
                f = p[1];
                if (!(f & 0x40) && (f & 8) && tick(0xc0) > g_float_55c344) {
                    at(b, 0xc0) = 0;
                    p[1] |= 0x40;
                    repeat_341_arr14c_4dcb30(p, 0, 2, 0x1a);
                    repeat_341_arr14c_4dcb30(p, 1, 2, 0x1a);
                    repeat_341_arr14c_4dcb30(p, 1, 1, 0x11);
                    repeat_341_arr14c_4dcb30(p, 2, 1, 0x1a);
                    repeat_341_arr14c_4dcb30(p, 2, 2, 0x11);
                }
                f = p[1];
                if (!(f & 0x2000) && (f & 0x40) && tick(0xc0) > g_float_55c3b0) {
                    at(b, 0xc0) = 0;
                    p[1] |= 0x2000;
                    handles_notify_5b8374_4f1880(3, 0, 0x40a00000);
                }
                f = p[1];
                if (!(f & 0x80) && (f & 0x2000) && tick(0xc0) > g_float_55c344) {
                    at(b, 0xc0) = 0;
                    p[1] |= 0x80;
                    repeat_341_arr14c_4dcb30(p, 1, 2, 0x1a);
                    repeat_341_arr14c_4dcb30(p, 2, 1, 0x1a);
                    repeat_341_arr14c_4dcb30(p, 2, 2, 0x11);
                }
            }
            f = p[0];
            if ((f & 0x20000) && !(f & 0x40000) && (p[4] & 0x20)) ev(0x40000);
            break;
        case 6:
            p[0x31] = 7;
            break;
        case 7:
            if (!(p[3] & 1) && (p[0] & 0x100000)) trig(1);
            if ((p[3] & 1) && (p[5] & 0x10)) {
                const float t = tick(0xa0);
                if (!(p[3] & 2) && t > g_float_55c404) trig(2);
                if (p[3] & 2) {
                    const float vol = static_cast<float>(sound_get_volume_4f9dd0());
                    // TEST AH,0x41 / JZ: weiter bei vol <= Grenze oder NaN
                    if (!(p[3] & 4) && !(vol > g_float_55c51c)) trig(4);
                    f = p[1];
                    if (!(f & 0x400) && !(vol > g_float_55c8cc)) {
                        p[1] = f | 0x400;
                        unit_slot_stop_158_4dcad0(p, 2);
                    }
                    f = p[1];
                    if (!(f & 0x100) && !(vol > g_float_55c8cc)) {
                        p[1] = f | 0x100;
                        unit_slot_stop_158_4dcad0(p, 0);
                    }
                    f = p[1];
                    if (!(f & 0x800) && !(vol > g_float_55c840)) {
                        p[1] = f | 0x800;
                        repeat_341_arr158_4dcba0(p, 0, 2, 0x1a);
                        repeat_341_arr158_4dcba0(p, 0, 2, 0x11);
                        repeat_341_arr158_4dcba0(p, 2, 2, 0x1a);
                        repeat_341_arr158_4dcba0(p, 2, 1, 0x11);
                    }
                    if (!(p[3] & 8) && !(vol > g_float_55c4e0)) trig(8);
                    if (!(p[3] & 0x10) && !(vol > g_float_55c550)) trig(0x10);
                    f = p[1];
                    if (!(f & 0x200) && !(vol > g_float_55c564)) {
                        p[1] = f | 0x200;
                        unit_slot_stop_158_4dcad0(p, 1);
                    }
                    if (!(p[0] & 0x10000000) && !(vol > g_float_55c4c4)) ev(0x10000000);
                    f = p[1];
                    if (!(f & 0x1000) && !(vol > g_float_55c8c8)) {
                        p[1] = f | 0x1000;
                        repeat_341_arr158_4dcba0(p, 0, 2, 0x1a);
                        repeat_341_arr158_4dcba0(p, 0, 1, 0x11);
                        repeat_341_arr158_4dcba0(p, 1, 2, 0x1a);
                        repeat_341_arr158_4dcba0(p, 1, 1, 0x11);
                        repeat_341_arr158_4dcba0(p, 2, 2, 0x1a);
                    }
                    if (!(p[3] & 0x20) && !(vol > g_float_55c3bc)) trig(0x20);
                }
            }
            f = p[0];
            if (!(f & 0x40000000) && (f & 0x20000000)) {
                uint8_t* const s = send_11b_49adc0();
                if (s && unit_count_flag_filter_497ba0(at(s, 8), 0x1004000, 0x10000000) == 0) ev(0x40000000);
            }
            f = p[0];
            if (!(f & 0x80000000) && (f & 0x40000000) && t9c() > g_float_55c380) ev(0x80000000);
            break;
        default:
            break;
    }
    int r = global_5b7e84_get();
    if (r != 1) return r;
    if (!(p[5] & 4) && (p[0] & 0x2000)) {
        if (tick(0xa4) > g_float_55c66c) {
            at(b, 0xa4) = 0;
            log_w183(0x57721c);  // "C3M3: Technician retrieval zone e..."
            p[5] |= 4;
            r = table_entry_flag4_set_4f2d00(static_cast<int>(p[0x74]));
        }
        if (!(p[0] & 0x2000000) && at<float>(b, 0xa4) > g_float_55c4c4) r = ev(0x2000000);
    }
    if (!(p[0] & 0x200000) && (p[5] & 8)) r = ev(0x200000);
    if (p[0x45] == 0 && (p[0] & 0x400000)) {
        if (tick(0xa4) > g_float_55c358) {
            at(b, 0xa4) = 0;
            if (!(p[0] & 0x800000)) r = ev(0x800000);
        }
    }
    if (!(p[0] & 0x10000) && (p[5] & 2)) r = ev(0x10000);
    return r;
}
RE_HOOK(0x4d8e00, c3m3_update_4d8e00, "55 8b 6c 24 08 56 8b 74 24 10");
