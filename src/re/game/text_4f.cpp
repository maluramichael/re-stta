// Nachbauten aus dem Adressbereich 0x4f0000 bis 0x4fffff (Sound-Kanäle, Nachrichten an die Objekte aus
// global_5b7f00/global_5b7efc), Beleg ghidra/dump.py <adresse>.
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
auto* const global_5b7f00_get = re::orig<int __cdecl()>(0x4f0070);
auto* const global_5b7efc_get = re::orig<int __cdecl()>(0x4f0060);
auto* const global_5b7f28_addr = re::orig<void* __cdecl()>(0x4f00d0);
auto* const sound_set_volume_plain = re::orig<float __cdecl(float)>(0x4f5620);
auto* const sound_set_volume_channels = re::orig<float __cdecl(float)>(0x4f56a0);

int& g_sound_enabled = re::global<int>(0x5baf34);
int& g_counter_5b8370 = re::global<int>(0x5b8370);
int (&g_channel_flags)[30] = re::global<int[30]>(0x5baeb0);
int (&g_channel_ids)[30] = re::global<int[30]>(0x5bae2c);
float& g_volume_5ba070 = re::global<float>(0x5ba070);
float& g_volume_5baeac = re::global<float>(0x5baeac);

// Nachricht code an das Objekt aus getter, nur wenn es nicht 0 ist; sonst 0
int send_if_set(int obj, int code, int a, int b) { return obj ? input_dispatch(obj, code, a, b) : 0; }
}  // namespace

// FUNCTION: STTA 0x4f22a0
int __cdecl counter_below_field_9c_4f22a0() {
    return g_counter_5b8370 < at(global_5b7f28_addr(), 0x9c) ? 1 : 0;
}
RE_HOOK(0x4f22a0, counter_below_field_9c_4f22a0, "56 e8 2a de ff ff 8b 15 70 83 5b 00");

// Feld +0x9c minus Zähler, nach unten bei 0 begrenzt
// FUNCTION: STTA 0x4f22c0
int __cdecl field_9c_minus_counter_clamped_4f22c0() {
    const int d = at(global_5b7f28_addr(), 0x9c) - g_counter_5b8370;
    return d < 0 ? 0 : d;
}
RE_HOOK(0x4f22c0, field_9c_minus_counter_clamped_4f22c0, "e8 0b de ff ff 8b 80 9c 00 00 00");

// Setzt bei aktivem Sound den Vierer-Block auf 1,0,0,0. Rückgabe wie EAX: p oder 0.
// FUNCTION: STTA 0x4f4f40
int* __cdecl sound_init_block_4f4f40(int* p) {
    if (g_sound_enabled == 0) return nullptr;
    p[0] = 1;
    p[1] = 0;
    p[2] = 0;
    p[3] = 0;
    return p;
}
RE_HOOK(0x4f4f40, sound_init_block_4f4f40, "a1 34 af 5b 00 33 c9 3b c1 74 13");

// Kanal-ID zu Index, -1 bei ausgeschaltetem Sound oder unbelegtem Eintrag
// FUNCTION: STTA 0x4f5320
int __cdecl sound_channel_id_4f5320(int index) {
    if (g_sound_enabled == 0) return -1;
    if (g_channel_flags[index] == 0) return -1;
    return g_channel_ids[index];
}
RE_HOOK(0x4f5320, sound_channel_id_4f5320, "a1 34 af 5b 00 85 c0 75 04 83 c8 ff");

// Wert in Eintrag index (Schritt 19 Ints ab 0x5cdda8), nur für index >= 0
// FUNCTION: STTA 0x4f5410
int __cdecl sound_set_entry_value_4f5410(int index, int value) {
    if (index < 0) return 0;
    re::global<int>(0x5cdda8 + index * 19 * 4) = value;
    return 1;
}
RE_HOOK(0x4f5410, sound_set_entry_value_4f5410, "8b 44 24 04 85 c0 7c 17");

// Kopiert 3 Ints nach Eintrag index (Schritt 19 Ints ab 0x5cdd6c). Rückgabe wie EAX: Zieladresse.
// FUNCTION: STTA 0x4f55d0
int* __cdecl sound_set_entry_vec3_4f55d0(int index, const int* src) {
    int* dst = &re::global<int>(0x5cdd6c + index * 19 * 4);
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    return dst;
}
RE_HOOK(0x4f55d0, sound_set_entry_vec3_4f55d0, "8b 44 24 04 8d 0c c0 8d 14 48");

// Setzt beide Lautstärken aus den gespeicherten Werten neu
// FUNCTION: STTA 0x4f5860
void __cdecl sound_apply_volumes_4f5860() {
    sound_set_volume_plain(g_volume_5ba070);
    sound_set_volume_channels(g_volume_5baeac);
}
RE_HOOK(0x4f5860, sound_apply_volumes_4f5860, "a1 70 a0 5b 00 50 e8 b5 fd ff ff");

// FUNCTION: STTA 0x4f5980
int __cdecl send_b14_via_5b7f00_4f5980() { return send_if_set(global_5b7f00_get(), 0xb14, 0, 0); }
RE_HOOK(0x4f5980, send_b14_via_5b7f00_4f5980, "e8 eb a6 ff ff 85 c0 74 12");

// FUNCTION: STTA 0x4f59a0
int __cdecl send_b13_via_5b7f00_4f59a0() { return send_if_set(global_5b7f00_get(), 0xb13, 0, 0); }
RE_HOOK(0x4f59a0, send_b13_via_5b7f00_4f59a0, "e8 cb a6 ff ff 85 c0 74 12");

// FUNCTION: STTA 0x4f59c0
int __cdecl send_b16_via_5b7f00_4f59c0() { return send_if_set(global_5b7f00_get(), 0xb16, 0, 0); }
RE_HOOK(0x4f59c0, send_b16_via_5b7f00_4f59c0, "e8 ab a6 ff ff 85 c0 75 01");

// FUNCTION: STTA 0x4f59e0
int __cdecl send_b1c_via_5b7f00_4f59e0(int a, int b) { return send_if_set(global_5b7f00_get(), 0xb1c, a, b); }
RE_HOOK(0x4f59e0, send_b1c_via_5b7f00_4f59e0, "e8 8b a6 ff ff 85 c0 74 18");

// FUNCTION: STTA 0x4f7710
int __cdecl send_b21_via_5b7f00_4f7710(int a) { return send_if_set(global_5b7f00_get(), 0xb21, a, 0); }
RE_HOOK(0x4f7710, send_b21_via_5b7f00_4f7710, "e8 5b 89 ff ff 85 c0 74 15");

// FUNCTION: STTA 0x4f7870
int __cdecl send_b14_via_5b7efc_4f7870() { return send_if_set(global_5b7efc_get(), 0xb14, 0, 0); }
RE_HOOK(0x4f7870, send_b14_via_5b7efc_4f7870, "e8 eb 87 ff ff 85 c0 74 12");

// FUNCTION: STTA 0x4f7890
int __cdecl send_b13_via_5b7efc_4f7890() { return send_if_set(global_5b7efc_get(), 0xb13, 0, 0); }
RE_HOOK(0x4f7890, send_b13_via_5b7efc_4f7890, "e8 cb 87 ff ff 85 c0 74 12");

// FUNCTION: STTA 0x4f78b0
int __cdecl send_b2a_via_5b7efc_4f78b0(int a) { return send_if_set(global_5b7efc_get(), 0xb2a, a, 0); }
RE_HOOK(0x4f78b0, send_b2a_via_5b7efc_4f78b0, "e8 ab 87 ff ff 85 c0 74 15");

// FUNCTION: STTA 0x4f78d0
int __cdecl send_b17_via_5b7efc_4f78d0() { return send_if_set(global_5b7efc_get(), 0xb17, 0, 0); }
RE_HOOK(0x4f78d0, send_b17_via_5b7efc_4f78d0, "e8 8b 87 ff ff 85 c0 75 01");

// FUNCTION: STTA 0x4f9d90
int __cdecl send_b1d_via_5b7efc_4f9d90() { return send_if_set(global_5b7efc_get(), 0xb1d, 0, 0); }
RE_HOOK(0x4f9d90, send_b1d_via_5b7efc_4f9d90, "e8 cb 62 ff ff 85 c0 74 12");

// FUNCTION: STTA 0x4f9db0
int __cdecl send_b1e_via_5b7efc_4f9db0() { return send_if_set(global_5b7efc_get(), 0xb1e, 0, 0); }
RE_HOOK(0x4f9db0, send_b1e_via_5b7efc_4f9db0, "e8 ab 62 ff ff 85 c0 74 12");

// Ohne Objekt 1, sonst Ergebnis der Nachricht 0xb29
// FUNCTION: STTA 0x4f9f00
int __cdecl send_b29_via_5b7efc_4f9f00() {
    const int o = global_5b7efc_get();
    return o ? input_dispatch(o, 0xb29, 0, 0) : 1;
}
RE_HOOK(0x4f9f00, send_b29_via_5b7efc_4f9f00, "e8 5b 61 ff ff 85 c0 75 06");

namespace {
auto* const strcmpi_54e130 = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
auto* const list_first_4f = re::orig<uint8_t* __cdecl(void*)>(0x53c140);
auto* const list_next_4f = re::orig<uint8_t* __cdecl(void*, void*)>(0x53bf90);
auto* const sample_entry_4f4850 = re::orig<uint8_t* __cdecl(int)>(0x4f4850);

int& g_table_count_5b8684 = re::global<int>(0x5b8684);
float& g_volume_min = re::global<float>(0x55c324);

// Tabelle ab 0x5b8620, Einträge zu 0x14 Byte: +0 Flags, +4 id, +8 Wert
uint8_t* table_entry(int i) { return reinterpret_cast<uint8_t*>(0x5b8620) + i * 0x14; }
// Index des Eintrags mit der id, sonst Anzahl (bzw. 0 bei Anzahl <= 0)
int table_find(int id) {
    int i = 0;
    if (g_table_count_5b8684 > 0) {
        while (at(table_entry(i), 4) != id)
            if (++i >= g_table_count_5b8684) break;
    }
    return i;
}
// Erster Eintrag mit gesetztem Bit 1 in den Flags, sonst nullptr
uint8_t* table_first_active() {
    for (int i = 0; i < g_table_count_5b8684; ++i)
        if (at<uint8_t>(table_entry(i), 0) & 1) return table_entry(i);
    return nullptr;
}

// _FSOUND_Sample_Free@4 über die Importtabelle (0x55c24c)
int sample_free(int s) { return (*reinterpret_cast<int(__stdcall**)(int)>(0x55c24c))(s); }

// Objekt aus global_5b7efc, davon Feld +0x2c, davon +0x8: Listenkopf bei +0x34
int search_list(int field_off, int value) {
    int g = global_5b7efc_get();
    if (!g) return 0;
    uint8_t* lst = at<uint8_t*>(at<uint8_t*>(reinterpret_cast<void*>(g), 0x2c), 8) + 0x34;
    uint8_t* e = list_first_4f(lst);
    while (e && at(e, field_off) != value) e = list_next_4f(lst, e);
    return reinterpret_cast<int>(e);
}
// Nachricht code (0, 0) an global_5b7efc, danach (code2, a2, 0) an global_5b7f00. Rückgabe wie EAX.
int send_sound_pair(int code, int code2, int a2) {
    const int g = global_5b7efc_get();
    if (!g) return 0;
    input_dispatch(g, code, 0, 0);
    const int h = global_5b7f00_get();
    if (!h) return 0;
    return input_dispatch(h, code2, a2, 0);
}
}  // namespace

// Index (0 bis 24) des Eintrags in der Tabelle ab 0x59647c (25 Einträge zu 0xc8 Byte), dessen erster Zeiger (Name)
// ohne Beachtung der Groß-/Kleinschreibung gleich s ist, sonst -1
// FUNCTION: STTA 0x4f0380
int __cdecl index_by_name_59647c_4f0380(const char* s) {
    for (int i = 0; i < 25; ++i)
        if (strcmpi_54e130(s, *reinterpret_cast<const char* const*>(0x59647c + i * 0xc8)) == 0) return i;
    return -1;
}
RE_HOOK(0x4f0380, index_by_name_59647c_4f0380, "53 8b 5c 24 08 56 57 33 ff");

// Erster Wert ungleich 0 in Feld +0xc8 der Objekte der Liste (Zähler, dann Zeiger) hinter +0x28, sonst 0
// FUNCTION: STTA 0x4f0fc0
int __cdecl first_nonzero_field_c8_4f0fc0(void* p) {
    uint32_t* l = at<uint32_t*>(p, 0x28);
    if (!l) return 0;
    for (uint32_t i = 0; i < l[0]; ++i) {
        const int v = at(reinterpret_cast<void*>(l[1 + i]), 0xc8);
        if (v) return v;
    }
    return 0;
}
RE_HOOK(0x4f0fc0, first_nonzero_field_c8_4f0fc0, "8b 44 24 04 56 57 8b 48 28");

// Kopiert drei Ints ab 0x5b82a4 nach a und den Float bei 0x5b82b0 nach *f. Rückgabe a (EAX).
// FUNCTION: STTA 0x4f12b0
int* __cdecl copy_global_block_5b82a4_4f12b0(int* a, float* f) {
    a[0] = re::global<int>(0x5b82a4);
    a[1] = re::global<int>(0x5b82a8);
    a[2] = re::global<int>(0x5b82ac);
    *f = re::global<float>(0x5b82b0);
    return a;
}
RE_HOOK(0x4f12b0, copy_global_block_5b82a4_4f12b0, "8b 44 24 04 8b 0d a4 82 5b 00");

// Aufzählungs-Callback: Objekt mit Name (+0x44) "RZone" in *out ablegen (0), sonst 1
// FUNCTION: STTA 0x4f2c90
int __cdecl find_rzone_4f2c90(int, void* p, int, void** out) {
    if (strcmpi_54e130(reinterpret_cast<const char*>(static_cast<uint8_t*>(p) + 0x44),
                       reinterpret_cast<const char*>(0x56ddcc)) == 0) {
        *out = p;
        return 0;
    }
    return 1;
}
RE_HOOK(0x4f2c90, find_rzone_4f2c90, "56 8b 74 24 0c 68 cc dd 56 00");

// 0, wenn der Tabelleneintrag zu id einen Wert (+8) > 0 hat, sonst 1 (auch wenn nicht gefunden)
// FUNCTION: STTA 0x4f2cc0
int __cdecl table_value_not_positive_4f2cc0(int id) {
    const int i = table_find(id);
    if (g_table_count_5b8684 > 0 && i < g_table_count_5b8684 && at(table_entry(i), 8) > 0) return 0;
    return 1;
}
RE_HOOK(0x4f2cc0, table_value_not_positive_4f2cc0, "8b 15 84 86 5b 00 33 c0 56");

// Löscht Bit 4 in den Flags des Tabelleneintrags zu id (id 0 wird ignoriert)
// FUNCTION: STTA 0x4f2e60
void __cdecl table_clear_flag4_4f2e60(int id) {
    if (!id) return;
    const int i = table_find(id);
    if (g_table_count_5b8684 > 0 && i < g_table_count_5b8684) at<uint32_t>(table_entry(i), 0) &= 0xfffffffb;
}
RE_HOOK(0x4f2e60, table_clear_flag4_4f2e60, "56 8b 74 24 08 85 f6");

// id des ersten aktiven Eintrags (Flags Bit 1), sonst 0
// FUNCTION: STTA 0x4f3350
int __cdecl table_active_id_4f3350() {
    uint8_t* e = table_first_active();
    return e ? at(e, 4) : 0;
}
RE_HOOK(0x4f3350, table_active_id_4f3350, "8b 15 84 86 5b 00 33 c0 85 d2");

// Flags & 0x20 des ersten aktiven Eintrags, sonst 0
// FUNCTION: STTA 0x4f3380
uint32_t __cdecl table_active_flag20_4f3380() {
    uint8_t* e = table_first_active();
    return e ? at<uint32_t>(e, 0) & 0x20 : 0;
}
RE_HOOK(0x4f3380, table_active_flag20_4f3380, "8b 15 84 86 5b 00 33 c0 85 d2");

// Flags & 0x2 des ersten aktiven Eintrags, sonst 0
// FUNCTION: STTA 0x4f33b0
uint32_t __cdecl table_active_flag2_4f33b0() {
    uint8_t* e = table_first_active();
    return e ? at<uint32_t>(e, 0) & 0x2 : 0;
}
RE_HOOK(0x4f33b0, table_active_flag2_4f33b0, "8b 15 84 86 5b 00 33 c0 85 d2");

// Setzt Bit 0x80 in den Flags des Tabelleneintrags zu id. Rückgabe wie EAX: 5 * Index, sonst der Schleifenzähler.
// FUNCTION: STTA 0x4f33e0
int __cdecl table_set_flag80_4f33e0(int id) {
    const int i = table_find(id);
    if (g_table_count_5b8684 > 0 && i < g_table_count_5b8684) {
        at<uint32_t>(table_entry(i), 0) |= 0x80;
        return i * 5;
    }
    return i;
}
RE_HOOK(0x4f33e0, table_set_flag80_4f33e0, "8b 15 84 86 5b 00 33 c0 56 85 d2");

// Aufzählungs-Callback: zählt Objekte mit Name "RWall" in counter[1] hoch (wenn counter != 0). Rückgabe 1.
// FUNCTION: STTA 0x4f3810
int __cdecl count_rwall_4f3810(int, void* obj, int, int* counter) {
    if (counter && strcmpi_54e130(reinterpret_cast<const char*>(static_cast<uint8_t*>(obj) + 0x44),
                                  reinterpret_cast<const char*>(0x56ed5c)) == 0)
        ++counter[1];
    return 1;
}
RE_HOOK(0x4f3810, count_rwall_4f3810, "56 8b 74 24 14 85 f6");

// Gibt das Sample Nr. i aus der Tabelle ab 0x5ba074 frei. Rückgabe wie EAX.
// FUNCTION: STTA 0x4f4520
int __cdecl sample_free_5ba074_4f4520(int i) {
    if (!g_sound_enabled) return 0;
    int& s = (&re::global<int>(0x5ba074))[i];
    if (!s) return 0;
    const int r = sample_free(s);
    s = 0;
    return r;
}
RE_HOOK(0x4f4520, sample_free_5ba074_4f4520, "a1 34 af 5b 00 56 85 c0");

// Gibt 0x44 Samples (Abstand 0x28 Byte, ab 0x5b87e4 + 4 * base) frei. Rückgabe wie EAX des letzten Durchlaufs.
// FUNCTION: STTA 0x4f47b0
int __cdecl sample_free_range_5b87e4_4f47b0(int base) {
    if (!g_sound_enabled) return 0;
    uint8_t* e = reinterpret_cast<uint8_t*>(0x5b87e4) + base * 4;
    int r = 0;
    for (int n = 0x44; n; --n, e += 0x28) {
        const int s = at(e, 0);
        r = s;
        if (s) {
            r = sample_free(s);
            at(e, 0) = 0;
        }
    }
    return r;
}
RE_HOOK(0x4f47b0, sample_free_range_5b87e4_4f47b0, "a1 34 af 5b 00 85 c0 74 31");

// Setzt die Lautstärke (+0x38) des Sample-Eintrags auf v (0 bis 255), Rückgabe der alten; 0 ohne Eintrag.
// FUNCTION: STTA 0x4f4d90
int __cdecl sample_set_volume_38_4f4d90(int id, int v) {
    uint8_t* e = sample_entry_4f4850(id);
    if (!e) return 0;
    const int old = at(e, 0x38);
    at(e, 0x38) = v > 0xff ? 0xff : (v < 0 ? 0 : v);
    return old;
}
RE_HOOK(0x4f4d90, sample_set_volume_38_4f4d90, "8b 44 24 04 56 50 33 f6");

// Sucht in der Liste (+0x34 am Objekt aus global_5b7efc +0x2c +0x8) den Eintrag mit Feld +0xc == v. Rückgabe wie EAX.
// FUNCTION: STTA 0x4f9ac0
int __cdecl find_in_list_field_c_4f9ac0(int v) { return search_list(0xc, v); }
RE_HOOK(0x4f9ac0, find_in_list_field_c_4f9ac0, "56 57 e8 99 65 ff ff");

// FUNCTION: STTA 0x4f9b00
int __cdecl find_in_list_field_8_4f9b00(int v) { return search_list(0x8, v); }
RE_HOOK(0x4f9b00, find_in_list_field_8_4f9b00, "56 57 e8 59 65 ff ff");

// Liefert in *out den Listenkopf (+0x34), wenn das Objekt Bit 0x800 in +0x149c hat. 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x4f9d60
int __cdecl get_list_head_if_flag800_4f9d60(int* out) {
    const int g = global_5b7efc_get();
    if (!g) return 0;
    uint8_t* x = at<uint8_t*>(at<uint8_t*>(reinterpret_cast<void*>(g), 0x2c), 8);
    if (!x || !(at<uint32_t>(x, 0x149c) & 0x800)) return 0;
    *out = reinterpret_cast<int>(x + 0x34);
    return 1;
}
RE_HOOK(0x4f9d60, get_list_head_if_flag800_4f9d60, "e8 fb 62 ff ff 85 c0");

// Lautstärke: Nachricht 0xb21 an global_5b7efc, Ergebnis als Float; ohne Objekt der Mindestwert
// FUNCTION: STTA 0x4f9dd0
double __cdecl sound_get_volume_4f9dd0() {  // ST0 wie FILD, ohne Rundung auf float
    const int g = global_5b7efc_get();
    if (!g) return g_volume_min;
    return static_cast<double>(input_dispatch(g, 0xb21, 0, 0));
}
RE_HOOK(0x4f9dd0, sound_get_volume_4f9dd0, "51 e8 8a 62 ff ff 85 c0");

// FUNCTION: STTA 0x4f9e00
int __cdecl send_b23_then_b1f_1_4f9e00() { return send_sound_pair(0xb23, 0xb1f, 1); }
RE_HOOK(0x4f9e00, send_b23_then_b1f_1_4f9e00, "e8 5b 62 ff ff 85 c0");

// FUNCTION: STTA 0x4f9e40
int __cdecl send_b24_then_b1f_0_4f9e40() { return send_sound_pair(0xb24, 0xb1f, 0); }
RE_HOOK(0x4f9e40, send_b24_then_b1f_0_4f9e40, "e8 1b 62 ff ff 85 c0");

// ---- Welle 6, Paket 3 (65 bis 100 Byte)
namespace {
auto* const list_delete_w6 = re::orig<int __cdecl(void*)>(0x53c010);
auto* const list_delete_safe_w6 = re::orig<int __cdecl(void*)>(0x539000);
auto* const list_remove_w6 = re::orig<int __cdecl(void*)>(0x53c030);
auto* const list_push_front_w6 = re::orig<int __cdecl(void*, void*)>(0x53c0c0);
auto* const list_first_w6 = re::orig<uint8_t* __cdecl(void*)>(0x53c140);
auto* const list_next_w6 = re::orig<uint8_t* __cdecl(void*, void*)>(0x53bf90);
auto* const bt_log_w6 = re::orig<int __cdecl(const char*, ...)>(0x531e00);
auto* const frame_seconds_avg_w6 = re::orig<float __cdecl()>(0x533f10);
auto* const fields58_5c_set_w6 = re::orig<void* __cdecl(void*, int, int)>(0x538ee0);
auto& fsound_stream_stop_w6 = re::global<int(__stdcall*)(int)>(0x55c2a0);
auto& fsound_stream_close_w6 = re::global<int(__stdcall*)(int)>(0x55c2a4);
}  // namespace

// Schickt Nachricht 0x235 mit einem 32-Byte-Block (Feld +0x14 = v) an das Objekt bei +0xcc.
// FUNCTION: STTA 0x4f0c50
int __cdecl send_235_field_cc_4f0c50(int* obj, int v) {
    if (!obj) return 0;
    int target = obj[0xcc / 4];
    if (!target) return reinterpret_cast<int>(obj);
    int block[8] = {};
    block[5] = v;
    return input_dispatch(target, 0x235, reinterpret_cast<int>(block), 0);
}
RE_HOOK(0x4f0c50, send_235_field_cc_4f0c50, "8b 44 24 04 83 ec 20 85 c0");

// Setzt Bit 0x2000000 in +0xc bei Knoten namens RZone oder RWall, meldet fehlendes Bit im Log.
// FUNCTION: STTA 0x4f2a10
int __cdecl zone_wall_set_flag_4f2a10(void*, uint8_t* node) {
    uint32_t& flags = at<uint32_t>(node, 0xc);
    const char* name = reinterpret_cast<const char*>(node + 0x44);
    if (_stricmp(name, "RZone") == 0) {
        if (!(flags & 0x2000000)) bt_log_w6(reinterpret_cast<const char*>(0x5859e4));
        flags |= 0x2000000;
    } else if (_stricmp(name, "RWall") == 0) {
        if (!(flags & 0x2000000)) bt_log_w6(reinterpret_cast<const char*>(0x5859a8));
        flags |= 0x2000000;
    }
    return 1;
}
RE_HOOK(0x4f2a10, zone_wall_set_flag_4f2a10, "56 8b 74 24 0c 57 68 cc dd 56 00");

// Bei Knoten RWall: Log, Zähler +4 erhöhen, +8 auf 1.
// FUNCTION: STTA 0x4f37c0
int __cdecl wall_connect_count_4f37c0(void*, uint8_t* node, int, int* counter) {
    if (counter && _stricmp(reinterpret_cast<const char*>(node + 0x44), "RWall") == 0) {
        bt_log_w6(reinterpret_cast<const char*>(0x585c7c), node, counter[0]);
        counter[1] = counter[1] + 1;
        counter[2] = 1;
    }
    return 1;
}
RE_HOOK(0x4f37c0, wall_connect_count_4f37c0, "56 8b 74 24 14 85 f6 57");

// Stoppt und schließt den Stream in Kanal i.
// FUNCTION: STTA 0x4f51e0
void __cdecl sound_stream_close_4f51e0(int i) {
    if (!g_sound_enabled || i < 0) return;
    int* flags = &g_channel_flags[0];
    int* ids = &g_channel_ids[0];
    if (!flags[i]) return;
    fsound_stream_stop_w6(flags[i]);
    ids[i] = -1;
    fsound_stream_close_w6(flags[i]);
    flags[i] = 0;
}
RE_HOOK(0x4f51e0, sound_stream_close_4f51e0, "a1 34 af 5b 00 56 85 c0 57");

// SFX-Hauptlautstärke: v auf [min, max] klemmen (NaN wird min), * 0x5b92ac * 0x55c314, abgeschnitten (x87 wie im Original).
// FUNCTION: STTA 0x4f5720
__declspec(naked) int __cdecl sound_set_sfx_master_volume_4f5720(float) {
    __asm {
        fld dword ptr [esp + 4]
        mov eax, 0x55c324
        fcom dword ptr [eax]
        fnstsw ax
        test ah, 1
        jz above_min
        fstp st(0)
        mov eax, 0x55c324
        fld dword ptr [eax]
        jmp clamped
    above_min:
        mov eax, 0x55c30c
        fcom dword ptr [eax]
        fnstsw ax
        test ah, 0x41
        jnz clamped
        fstp st(0)
        mov eax, 0x55c30c
        fld dword ptr [eax]
    clamped:
        mov eax, 0x5b92ac
        fld dword ptr [eax]
        fmul st(0), st(1)
        mov eax, 0x55c314
        fmul dword ptr [eax]
        mov eax, 0x54dd50
        call eax
        push eax
        fstp st(0)
        mov eax, 0x55c278
        call dword ptr [eax]
        ret
    }
}
RE_HOOK(0x4f5720, sound_set_sfx_master_volume_4f5720, "d9 44 24 04 d8 15 24 c3 55 00");

// Liest beide Lautstärken in die Globals und setzt sie (* 0x55c33c) neu.
// FUNCTION: STTA 0x4f5810
__declspec(naked) void __cdecl sound_volumes_reapply_4f5810() {
    __asm {
        mov eax, 0x4f5600
        call eax
        mov ecx, 0x5ba070
        fstp dword ptr [ecx]
        mov eax, 0x4f5610
        call eax
        mov ecx, 0x5baeac
        fstp dword ptr [ecx]
        mov ecx, 0x5ba070
        fld dword ptr [ecx]
        mov ecx, 0x55c33c
        fmul dword ptr [ecx]
        push ecx
        fstp dword ptr [esp]
        mov eax, 0x4f5620
        call eax
        fstp st(0)
        mov ecx, 0x5baeac
        fld dword ptr [ecx]
        mov ecx, 0x55c33c
        fmul dword ptr [ecx]
        fstp dword ptr [esp]
        mov eax, 0x4f56a0
        call eax
        fstp st(0)
        pop ecx
        ret
    }
}
RE_HOOK(0x4f5810, sound_volumes_reapply_4f5810, "e8 eb fd ff ff d9 1d 70 a0 5b 00");

// Löscht den Listeneintrag mit Feld +8 == key aus der Liste (+0x34) des Objekts aus global_5b7efc.
// FUNCTION: STTA 0x4f9c20
void __cdecl list_delete_by_key_4f9c20(int key) {
    const int obj = global_5b7efc_get();
    if (!obj) return;
    uint8_t* list = reinterpret_cast<uint8_t*>(at<int>(reinterpret_cast<void*>(at<int>(reinterpret_cast<void*>(obj), 0x2c)), 8) + 0x34);
    uint8_t* n = list_first_w6(list);
    if (!n) return;
    while (at<int>(n, 8) != key) {
        n = list_next_w6(list, n);
        if (!n) return;
    }
    list_delete_w6(n);
}
RE_HOOK(0x4f9c20, list_delete_by_key_4f9c20, "56 57 e8 39 64 ff ff");

// Nachricht 0xb28 an das Objekt aus global_5b7efc, danach 0xb1e an das aus global_5b7f00.
// FUNCTION: STTA 0x4f9eb0
void __cdecl send_b28_then_b1e_4f9eb0(int v) {
    const int a = global_5b7efc_get();
    const int b = global_5b7f00_get();
    if (!a) return;
    input_dispatch(a, 0xb28, v, 0);
    if (b) input_dispatch(b, 0xb1e, v, 0);
}
RE_HOOK(0x4f9eb0, send_b28_then_b1e_4f9eb0, "53 56 57 e8 a8 61 ff ff");

// Bei Zustand 1: Bilddauer (gemittelt) nach +0x14, Zustand 0. Dann Callback 0x4fa930 auf alle Einträge (0x1c Byte) eintragen.
// FUNCTION: STTA 0x4fa860
void __cdecl entries_set_callback_4fa860(int* p) {
    if (p[0] == 1) {
        *reinterpret_cast<float*>(&p[5]) = frame_seconds_avg_w6();
        p[0] = 0;
    }
    for (uint32_t i = 0; i < static_cast<uint32_t>(p[1]); i++) {
        int e = *reinterpret_cast<int*>(p[2] + 4 + i * 0x1c);
        if (e) fields58_5c_set_w6(reinterpret_cast<void*>(e), 0x4fa930, 0);
    }
}
RE_HOOK(0x4fa860, entries_set_callback_4fa860, "53 56 8b 74 24 0c 83 3e 01");

// Hängt Knoten c aus seiner Liste um an die Liste a+0x10; bei d == 1 vorher Eintrag +8 löschen.
// FUNCTION: STTA 0x4fcac0
int __cdecl node_move_to_list_10_4fcac0(uint8_t* a, int b, uint8_t* c, int d) {
    if (!b || !c) return b;
    if (at<int>(c, 8) && d == 1) {
        list_delete_safe_w6(at<void*>(c, 8));
        at<int>(c, 8) = 0;
    }
    list_remove_w6(c);
    return list_push_front_w6(a + 0x10, c);
}
RE_HOOK(0x4fcac0, node_move_to_list_10_4fcac0, "8b 44 24 08 56 85 c0");
