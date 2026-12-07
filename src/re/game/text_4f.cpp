// Nachbauten aus dem Adressbereich 0x4f0000 bis 0x4fffff (Sound-Kanäle, Nachrichten an die Objekte aus
// global_5b7f00/global_5b7efc), Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
float& g_5b82b0 = re::global<float>(0x5b82b0);
const float& g_float_one = re::global<const float>(0x55c30c);
void*& g_records_869d5c = re::global<void*>(0x869d5c);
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
int (&g_channels)[30] = re::global<int[30]>(0x5bae2c);
float& g_volume_5ba070 = re::global<float>(0x5ba070);
float& g_volume_5baeac = re::global<float>(0x5baeac);

// Nachricht code an das Objekt aus getter, nur wenn es nicht 0 ist; sonst 0
int send_if_set(int obj, int code, int a, int b) {
    return obj ? input_dispatch(obj, code, a, b) : 0;
}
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
    return g_channels[index];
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
int __cdecl send_b14_via_5b7f00_4f5980() {
    return send_if_set(global_5b7f00_get(), 0xb14, 0, 0);
}
RE_HOOK(0x4f5980, send_b14_via_5b7f00_4f5980, "e8 eb a6 ff ff 85 c0 74 12");

// FUNCTION: STTA 0x4f59a0
int __cdecl send_b13_via_5b7f00_4f59a0() {
    return send_if_set(global_5b7f00_get(), 0xb13, 0, 0);
}
RE_HOOK(0x4f59a0, send_b13_via_5b7f00_4f59a0, "e8 cb a6 ff ff 85 c0 74 12");

// FUNCTION: STTA 0x4f59c0
int __cdecl send_b16_via_5b7f00_4f59c0() {
    return send_if_set(global_5b7f00_get(), 0xb16, 0, 0);
}
RE_HOOK(0x4f59c0, send_b16_via_5b7f00_4f59c0, "e8 ab a6 ff ff 85 c0 75 01");

// FUNCTION: STTA 0x4f59e0
int __cdecl send_b1c_via_5b7f00_4f59e0(int a, int b) {
    return send_if_set(global_5b7f00_get(), 0xb1c, a, b);
}
RE_HOOK(0x4f59e0, send_b1c_via_5b7f00_4f59e0, "e8 8b a6 ff ff 85 c0 74 18");

// FUNCTION: STTA 0x4f7710
int __cdecl send_b21_via_5b7f00_4f7710(int a) {
    return send_if_set(global_5b7f00_get(), 0xb21, a, 0);
}
RE_HOOK(0x4f7710, send_b21_via_5b7f00_4f7710, "e8 5b 89 ff ff 85 c0 74 15");

// FUNCTION: STTA 0x4f7870
int __cdecl send_b14_via_5b7efc_4f7870() {
    return send_if_set(global_5b7efc_get(), 0xb14, 0, 0);
}
RE_HOOK(0x4f7870, send_b14_via_5b7efc_4f7870, "e8 eb 87 ff ff 85 c0 74 12");

// FUNCTION: STTA 0x4f7890
int __cdecl send_b13_via_5b7efc_4f7890() {
    return send_if_set(global_5b7efc_get(), 0xb13, 0, 0);
}
RE_HOOK(0x4f7890, send_b13_via_5b7efc_4f7890, "e8 cb 87 ff ff 85 c0 74 12");

// FUNCTION: STTA 0x4f78b0
int __cdecl send_b2a_via_5b7efc_4f78b0(int a) {
    return send_if_set(global_5b7efc_get(), 0xb2a, a, 0);
}
RE_HOOK(0x4f78b0, send_b2a_via_5b7efc_4f78b0, "e8 ab 87 ff ff 85 c0 74 15");

// FUNCTION: STTA 0x4f78d0
int __cdecl send_b17_via_5b7efc_4f78d0() {
    return send_if_set(global_5b7efc_get(), 0xb17, 0, 0);
}
RE_HOOK(0x4f78d0, send_b17_via_5b7efc_4f78d0, "e8 8b 87 ff ff 85 c0 75 01");

// FUNCTION: STTA 0x4f9d90
int __cdecl send_b1d_via_5b7efc_4f9d90() {
    return send_if_set(global_5b7efc_get(), 0xb1d, 0, 0);
}
RE_HOOK(0x4f9d90, send_b1d_via_5b7efc_4f9d90, "e8 cb 62 ff ff 85 c0 74 12");

// FUNCTION: STTA 0x4f9db0
int __cdecl send_b1e_via_5b7efc_4f9db0() {
    return send_if_set(global_5b7efc_get(), 0xb1e, 0, 0);
}
RE_HOOK(0x4f9db0, send_b1e_via_5b7efc_4f9db0, "e8 ab 62 ff ff 85 c0 74 12");

// Ohne Objekt 1, sonst Ergebnis der Nachricht 0xb29
// FUNCTION: STTA 0x4f9f00
int __cdecl send_b29_via_5b7efc_4f9f00() {
    const int o = global_5b7efc_get();
    return o ? input_dispatch(o, 0xb29, 0, 0) : 1;
}
RE_HOOK(0x4f9f00, send_b29_via_5b7efc_4f9f00, "e8 5b 61 ff ff 85 c0 75 06");

namespace {
auto* const strcmpi_crt = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
auto* const list_first = re::orig<uint8_t* __cdecl(void*)>(0x53c140);
auto* const list_next = re::orig<uint8_t* __cdecl(void*, void*)>(0x53bf90);
auto* const sample_entry = re::orig<uint8_t* __cdecl(int)>(0x4f4850);

int& g_table_count_5b8684 = re::global<int>(0x5b8684);
float& g_volume_min = re::global<float>(0x55c324);

// Tabelle ab 0x5b8620, Einträge zu 0x14 Byte: +0 Flags, +4 id, +8 Wert
uint8_t* table_entry(int i) {
    return reinterpret_cast<uint8_t*>(0x5b8620) + i * 0x14;
}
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
int sample_free(int s) {
    return (*reinterpret_cast<int(__stdcall**)(int)>(0x55c24c))(s);
}

// Objekt aus global_5b7efc, davon Feld +0x2c, davon +0x8: Listenkopf bei +0x34
int search_list(int field_off, int value) {
    int g = global_5b7efc_get();
    if (!g) return 0;
    uint8_t* lst = at<uint8_t*>(at<uint8_t*>(reinterpret_cast<void*>(g), 0x2c), 8) + 0x34;
    uint8_t* e = list_first(lst);
    while (e && at(e, field_off) != value) e = list_next(lst, e);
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
        if (strcmpi_crt(s, *reinterpret_cast<const char* const*>(0x59647c + i * 0xc8)) == 0) return i;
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
    *f = g_5b82b0;
    return a;
}
RE_HOOK(0x4f12b0, copy_global_block_5b82a4_4f12b0, "8b 44 24 04 8b 0d a4 82 5b 00");

// Aufzählungs-Callback: Objekt mit Name (+0x44) "RZone" in *out ablegen (0), sonst 1
// FUNCTION: STTA 0x4f2c90
int __cdecl find_rzone_4f2c90(int, void* p, int, void** out) {
    if (strcmpi_crt(reinterpret_cast<const char*>(static_cast<uint8_t*>(p) + 0x44),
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
    if (counter && strcmpi_crt(reinterpret_cast<const char*>(static_cast<uint8_t*>(obj) + 0x44),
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
    uint8_t* e = sample_entry(id);
    if (!e) return 0;
    const int old = at(e, 0x38);
    at(e, 0x38) = v > 0xff ? 0xff : (v < 0 ? 0 : v);
    return old;
}
RE_HOOK(0x4f4d90, sample_set_volume_38_4f4d90, "8b 44 24 04 56 50 33 f6");

// Sucht in der Liste (+0x34 am Objekt aus global_5b7efc +0x2c +0x8) den Eintrag mit Feld +0xc == v. Rückgabe wie EAX.
// FUNCTION: STTA 0x4f9ac0
int __cdecl find_in_list_field_c_4f9ac0(int v) {
    return search_list(0xc, v);
}
RE_HOOK(0x4f9ac0, find_in_list_field_c_4f9ac0, "56 57 e8 99 65 ff ff");

// FUNCTION: STTA 0x4f9b00
int __cdecl find_in_list_field_8_4f9b00(int v) {
    return search_list(0x8, v);
}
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
int __cdecl send_b23_then_b1f_1_4f9e00() {
    return send_sound_pair(0xb23, 0xb1f, 1);
}
RE_HOOK(0x4f9e00, send_b23_then_b1f_1_4f9e00, "e8 5b 62 ff ff 85 c0");

// FUNCTION: STTA 0x4f9e40
int __cdecl send_b24_then_b1f_0_4f9e40() {
    return send_sound_pair(0xb24, 0xb1f, 0);
}
RE_HOOK(0x4f9e40, send_b24_then_b1f_0_4f9e40, "e8 1b 62 ff ff 85 c0");

// ---- Welle 6, Paket 3 (65 bis 100 Byte)
namespace {
auto* const list_delete = re::orig<int __cdecl(void*)>(0x53c010);
auto* const list_delete_safe = re::orig<int __cdecl(void*)>(0x539000);
auto* const list_remove = re::orig<int __cdecl(void*)>(0x53c030);
auto* const list_push_front = re::orig<int __cdecl(void*, void*)>(0x53c0c0);
auto* const bt_log = re::orig<int __cdecl(const char*, ...)>(0x531e00);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const fields58_5c_set_538ee0 = re::orig<void* __cdecl(void*, int, int)>(0x538ee0);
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
        if (!(flags & 0x2000000)) bt_log(reinterpret_cast<const char*>(0x5859e4));
        flags |= 0x2000000;
    } else if (_stricmp(name, "RWall") == 0) {
        if (!(flags & 0x2000000)) bt_log(reinterpret_cast<const char*>(0x5859a8));
        flags |= 0x2000000;
    }
    return 1;
}
RE_HOOK(0x4f2a10, zone_wall_set_flag_4f2a10, "56 8b 74 24 0c 57 68 cc dd 56 00");

// Bei Knoten RWall: Log, Zähler +4 erhöhen, +8 auf 1.
// FUNCTION: STTA 0x4f37c0
int __cdecl wall_connect_count_4f37c0(void*, uint8_t* node, int, int* counter) {
    if (counter && _stricmp(reinterpret_cast<const char*>(node + 0x44), "RWall") == 0) {
        bt_log(reinterpret_cast<const char*>(0x585c7c), node, counter[0]);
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
    int* ids = &g_channels[0];
    if (!flags[i]) return;
    fsound_stream_stop_w6(flags[i]);
    ids[i] = -1;
    fsound_stream_close_w6(flags[i]);
    flags[i] = 0;
}
RE_HOOK(0x4f51e0, sound_stream_close_4f51e0, "a1 34 af 5b 00 56 85 c0 57");

// SFX-Hauptlautstärke: v auf [min, max] klemmen (NaN wird min), * 0x5b92ac * 0x55c314, abgeschnitten (x87 wie im
// Original).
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
    uint8_t* list = reinterpret_cast<uint8_t*>(
        at<int>(reinterpret_cast<void*>(at<int>(reinterpret_cast<void*>(obj), 0x2c)), 8) + 0x34);
    uint8_t* n = list_first(list);
    if (!n) return;
    while (at<int>(n, 8) != key) {
        n = list_next(list, n);
        if (!n) return;
    }
    list_delete(n);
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

// Bei Zustand 1: Bilddauer (gemittelt) nach +0x14, Zustand 0. Dann Callback 0x4fa930 auf alle Einträge (0x1c Byte)
// eintragen.
// FUNCTION: STTA 0x4fa860
void __cdecl entries_set_callback_4fa860(int* p) {
    if (p[0] == 1) {
        *reinterpret_cast<float*>(&p[5]) = frame_seconds_avg();
        p[0] = 0;
    }
    for (uint32_t i = 0; i < static_cast<uint32_t>(p[1]); i++) {
        int e = *reinterpret_cast<int*>(p[2] + 4 + i * 0x1c);
        if (e) fields58_5c_set_538ee0(reinterpret_cast<void*>(e), 0x4fa930, 0);
    }
}
RE_HOOK(0x4fa860, entries_set_callback_4fa860, "53 56 8b 74 24 0c 83 3e 01");

// Hängt Knoten c aus seiner Liste um an die Liste a+0x10; bei d == 1 vorher Eintrag +8 löschen.
// FUNCTION: STTA 0x4fcac0
int __cdecl node_move_to_list_10_4fcac0(uint8_t* a, int b, uint8_t* c, int d) {
    if (!b || !c) return b;
    if (at<int>(c, 8) && d == 1) {
        list_delete_safe(at<void*>(c, 8));
        at<int>(c, 8) = 0;
    }
    list_remove(c);
    return list_push_front(a + 0x10, c);
}
RE_HOOK(0x4fcac0, node_move_to_list_10_4fcac0, "8b 44 24 08 56 85 c0");

// ---- Paket w7_2
namespace {
auto* const send_122_49ab00 = re::orig<uint8_t* __cdecl()>(0x49ab00);
auto* const global_5b7e90_addr = re::orig<uint8_t* __cdecl()>(0x4efff0);
auto* const heap_free = re::orig<void __cdecl(void*)>(0x532420);
auto* const heap_alloc = re::orig<void* __cdecl(uint32_t, uint32_t)>(0x532310);
auto* const strncmp_54e4b0 = re::orig<int __cdecl(const char*, const char*, uint32_t)>(0x54e4b0);
auto* const bt_message = re::orig<void __cdecl(const char*, ...)>(0x531e60);
auto* const display_get = re::orig<uint8_t* __cdecl()>(0x402450);
auto* const renderer_table = re::orig<uint8_t* __cdecl()>(0x402460);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);

// Objekt aus global_5b7efc, davon Feld +0x2c, davon +0x8
uint8_t* sound_obj_5b7efc() {
    const int g = global_5b7efc_get();
    return g ? at<uint8_t*>(at<uint8_t*>(reinterpret_cast<void*>(g), 0x2c), 8) : nullptr;
}

// buf = prefix + rel (zwei Zeichenketten hintereinander), Rückgabe buf
char* join_path(char* buf, const char* prefix, const char* rel) {
    std::memcpy(buf, prefix, std::strlen(prefix) + 1);
    std::memcpy(buf + std::strlen(buf), rel, std::strlen(rel) + 1);
    return buf;
}
}  // namespace

// Trägt für jeden benutzten Eintrag (Flag 1 in +0x3c, 0x70 Byte, Tabelle ab *0x869d5c, 0xdac0 Byte) den Wert aus
// der Klassentabelle (71 Einträge zu 0x18 Byte ab 0x5abd28, Name 0x14 Zeichen, Wert bei +0x14) für den Namen bei +0x1c
// nach +0x40 ein; ohne Treffer zweimal dieselbe Meldung "Feature object class has no ...".
// FUNCTION: STTA 0x4f2070
void __cdecl feature_class_lookup_4f2070() {
    uint32_t off = 0;
    do {
        uint8_t* rec = static_cast<uint8_t*>(g_records_869d5c) + off;
        if (at<uint8_t>(rec, 0x3c) & 1) {
            at(rec, 0x40) = 0;
            const char* name = reinterpret_cast<const char*>(rec + 0x1c);
            const char* s = reinterpret_cast<const char*>(0x5abd28);
            int idx = 0;
            do {
                if (strncmp_54e4b0(s, name, 0x14) == 0) {
                    at(rec, 0x40) = at(reinterpret_cast<void*>(0x5abd3c), idx * 0x18);
                    break;
                }
                s += 0x18;
                ++idx;
            } while (s < reinterpret_cast<const char*>(0x5ac3d0));
            if (idx == 0x47) {
                bt_message(reinterpret_cast<const char*>(0x585790), name);
                bt_message(reinterpret_cast<const char*>(0x585790), name);
            }
        }
        off += 0x70;
    } while (off < 0xdac0);
}
RE_HOOK(0x4f2070, feature_class_lookup_4f2070, "51 53 55 33 ed 56 57 89 6c 24 10");

// Prüft den Eintrag i (>0, 0x9c Byte) in der Tabelle +0xa0 des Objekts send_122: ohne Flag 0x20000 in +0x94 oder bei
// Wert +0x30 ungleich der Konstante 0x55c30c ist alles in Ordnung (1); bei Gleichheit (NaN zählt als gleich) nur,
// wenn i in einer der beiden Listen 0x5b8524 und 0x5b8560 (je 15 Einträge) steht, sonst 0.
// FUNCTION: STTA 0x4f2160
int __cdecl entry_flag20000_check_4f2160(int i) {
    if (i <= 0) return 1;
    const int off = i * 0x9c;
    if (!(at<uint32_t>(at<uint8_t*>(send_122_49ab00(), 0xa0), 0x94 + off) & 0x20000)) return 1;
    const float v = at<float>(at<uint8_t*>(send_122_49ab00(), 0xa0), 0x30 + off);
    const float mx = g_float_one;
    if (v < mx || v > mx) return 1;
    for (int k = 0; k < 15; ++k)
        if (re::global<int>(0x5b8524 + k * 4) == i || re::global<int>(0x5b8560 + k * 4) == i) return 1;
    return 0;
}
RE_HOOK(0x4f2160, entry_flag20000_check_4f2160, "56 57 8b 7c 24 0c 85 ff 7f 08");

// Ersetzt die Zeichenkette in global_5b7e90+0x780 durch eine Kopie von s (Heap g_main_heap). Rückgabe: die Kopie.
// FUNCTION: STTA 0x4f25b0
char* __cdecl set_string_copy_4f25b0(const char* s) {
    uint8_t* t = global_5b7e90_addr();
    if (at<void*>(t, 0x780)) {
        heap_free(at<void*>(t, 0x780));
        at<void*>(t, 0x780) = nullptr;
    }
    const uint32_t len = static_cast<uint32_t>(std::strlen(s)) + 1;
    void* m = heap_alloc(re::global<uint32_t>(0x869d3c), len);
    at<void*>(t, 0x780) = m;
    std::memcpy(m, s, len);
    return at<char*>(t, 0x780);
}
RE_HOOK(0x4f25b0, set_string_copy_4f25b0, "53 56 57 e8 38 da ff ff");

// Hängt einen Eintrag (Flags 1 bei b, 2 bei c, id a, Rest 0) an die Tabelle ab 0x5b8620 an. Rückgabe: 1, bei voller
// Tabelle (5 Einträge) 0.
// FUNCTION: STTA 0x4f2a80
int __cdecl table_add_entry_4f2a80(int a, int b, int c) {
    if (g_table_count_5b8684 >= 5) return 0;
    uint8_t* e = table_entry(g_table_count_5b8684);
    at(e, 8) = 0;
    at(e, 4) = a;
    at(e, 0) = 0;
    at(e, 0xc) = 0;
    if (b != 0) at<uint32_t>(e, 0) |= 1;
    if (c != 0) at<uint32_t>(e, 0) |= 2;
    ++g_table_count_5b8684;
    return 1;
}
RE_HOOK(0x4f2a80, table_add_entry_4f2a80, "a1 84 86 5b 00 83 f8 05 7c 03");

// Fehlertext zum Sound-Fehlercode (0 bis 18), sonst "Unknown error".
// FUNCTION: STTA 0x4f4050
const char* __cdecl sound_error_text_4f4050(uint32_t err) {
    static const uint32_t k[19] = {0x586a98, 0x586a50, 0x586a18, 0x5869d8, 0x58699c, 0x5869fc, 0x586940,
                                   0x586910, 0x5868e8, 0x5868d8, 0x5868c4, 0x5868b0, 0x58689c, 0x586864,
                                   0x586848, 0x586814, 0x5867d0, 0x586780, 0x58675c};
    return reinterpret_cast<const char*>(err > 0x12 ? 0x58674c : k[err]);
}
RE_HOOK(0x4f4050, sound_error_text_4f4050, "8b 44 24 04 83 f8 12 77 79");

// Voller Pfad zum Soundeintrag i (Tabelle ab 0x597c78, 0x20 Byte): CD-Pfad 0x5baf3c plus Name, Puffer 0x5b86e0; 0 ohne
// Namen.
// FUNCTION: STTA 0x4f4170
char* __cdecl sound_effect_path_4f4170(int i) {
    const uint32_t name = re::global<uint32_t>(0x597c78 + i * 0x20);
    if (!name) return nullptr;
    return join_path(reinterpret_cast<char*>(0x5b86e0), reinterpret_cast<const char*>(0x5baf3c),
                     reinterpret_cast<const char*>(name));
}
RE_HOOK(0x4f4170, sound_effect_path_4f4170, "8b 44 24 04 c1 e0 05");

// Wie 4f4170 für Eintrag i einer übergebenen Tabelle (0x20 Byte je Eintrag), Puffer 0x5b9f68.
// FUNCTION: STTA 0x4f41e0
char* __cdecl sound_path_from_table_4f41e0(uint8_t* table, int i) {
    const uint32_t name = at<uint32_t>(table, i * 0x20);
    if (!name) return nullptr;
    return join_path(reinterpret_cast<char*>(0x5b9f68), reinterpret_cast<const char*>(0x5baf3c),
                     reinterpret_cast<const char*>(name));
}
RE_HOOK(0x4f41e0, sound_path_from_table_4f41e0, "8b 44 24 08 8b 4c 24 04 c1 e0 05");

// Voller Pfad zum Musikeintrag i (Tabelle ab 0x59e218, 0x20 Byte): CD-Pfad 0x5bb040 plus Name, Puffer 0x5bad28.
// FUNCTION: STTA 0x4f4260
char* __cdecl music_path_4f4260(int i) {
    const uint32_t name = re::global<uint32_t>(0x59e218 + i * 0x20);
    if (!name) return nullptr;
    return join_path(reinterpret_cast<char*>(0x5bad28), reinterpret_cast<const char*>(0x5bb040),
                     reinterpret_cast<const char*>(name));
}
RE_HOOK(0x4f4260, music_path_4f4260, "8b 44 24 04 c1 e0 05");

// Liegt (a, b) im Bereich des Objekts aus global_5b7f00 (Feld +0x2c, +0x8): a >= min(Anzeigewert - 0x55c928,
// Wert +0x14e8) und b <= max(Wert +0x14ec + Wert +0x14e4, 0x51)? Ohne Objekt oder ohne +0x8c: 0. Rückgabe 1/0.
// FUNCTION: STTA 0x4f5900
int __cdecl in_view_range_4f5900(int a, int b) {
    const int g = global_5b7f00_get();
    if (!g) return 0;
    uint8_t* s = at<uint8_t*>(at<uint8_t*>(reinterpret_cast<void*>(g), 0x2c), 8);
    if (!at(s, 0x8c)) return 0;
    uint8_t* d = display_get();
    int lo =
        static_cast<int>(static_cast<double>(at<float>(d, 0x10)) - static_cast<double>(re::global<float>(0x55c928)));
    const int lo2 = static_cast<int>(at<float>(s, 0x14e8));
    if (lo > lo2) lo = lo2;
    int hi = static_cast<int>(static_cast<double>(at<float>(s, 0x14ec)) + static_cast<double>(at<float>(s, 0x14e4)));
    if (hi < 0x51) hi = 0x51;
    if (a < lo) return 0;
    if (b > hi) return 0;
    return 1;
}
RE_HOOK(0x4f5900, in_view_range_4f5900, "56 e8 6a a7 ff ff 85 c0");

// Setzt im Objekt aus global_5b7efc (Feld +0x2c, +0x8) die Felder +0x14ac = c, +0x14b0 und +0x14b8 = a, +0x14b4 = b,
// Bit 0x40 in +0x149c bei d und +0x14bc = e; schickt Nachricht 0xb1d (e) an global_5b7f00. Rückgabe 1, ohne Objekt 0.
// FUNCTION: STTA 0x4f9ce0
int __cdecl set_view_params_4f9ce0(int a, int b, int c, int d, int e) {
    uint8_t* o = sound_obj_5b7efc();
    if (!o) return 0;
    at(o, 0x14ac) = c;
    at(o, 0x14b8) = a;
    at(o, 0x14b0) = a;
    at(o, 0x14b4) = b;
    if (d != 0) at<uint32_t>(o, 0x149c) |= 0x40;
    at(o, 0x14bc) = e;
    if (const int h = global_5b7f00_get()) input_dispatch(h, 0xb1d, e, 0);
    return 1;
}
RE_HOOK(0x4f9ce0, set_view_params_4f9ce0, "e8 7b 63 ff ff 85 c0 75 01 c3");

// Pulsierender Farbwert: bei Modus +0xc == 1 wird die Zeit +0x10 um dt erhöht, daraus (sin + 0x55c30c) * 0x55c308 *
// 0x55c314 als Byte v berechnet; ist v größer als das Byte +0x2c, ruft renderer_table[0xd0] mit 0xffvvvvvv.
// Rechnung in double, das Original rechnet im x87-Register.
// FUNCTION: STTA 0x4fbfb0
void __cdecl pulse_color_4fbfb0(void* p) {
    if (at(p, 0xc) != 1) return;
    const float dt = frame_seconds_get();
    const float t = static_cast<float>(static_cast<double>(dt) + static_cast<double>(at<float>(p, 0x10)));
    at<float>(p, 0x10) = t;
    const float s = fpu_sin(t);
    const double val = (static_cast<double>(s) + static_cast<double>(re::global<float>(0x55c30c))) *
                       static_cast<double>(re::global<float>(0x55c308)) *
                       static_cast<double>(re::global<float>(0x55c314));
    const uint32_t v = static_cast<uint8_t>(static_cast<int64_t>(val));
    if (static_cast<uint8_t>(v) <= at<uint8_t>(p, 0x2c)) return;
    uint8_t* tbl = renderer_table();
    (*reinterpret_cast<void(__cdecl**)(uint32_t)>(tbl + 0xd0))(0xff000000u | (v << 16) | (v << 8) | v);
}
RE_HOOK(0x4fbfb0, pulse_color_4fbfb0, "56 8b 74 24 08 83 7e 0c 01");

// ---- Paket w8_7
namespace {
using Cb4 = int(__cdecl*)(void*, void*, int, int);
auto* const send_126_49ac20 = re::orig<int __cdecl(int, int, int)>(0x49ac20);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const find_slot_table164_4b0010 = re::orig<int __cdecl(void*, int)>(0x4b0010);
auto* const list_foreach_others_48d950 = re::orig<int __cdecl(void*, void*, Cb4, int)>(0x48d950);
auto* const list_foreach_named_488170 = re::orig<int __cdecl(void*, const char*, Cb4, int)>(0x488170);
auto* const table_596478_entry = re::orig<void* __cdecl(int)>(0x4f03c0);
auto* const bt_fatal = re::orig<void __cdecl(const char*, ...)>(0x531f30);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const global_5b7ee4_get = re::orig<int __cdecl()>(0x4eff80);
auto* const heap_alloc_zero = re::orig<void* __cdecl(void*, int)>(0x5323e0);
auto* const list_push_back = re::orig<void __cdecl(void*, void*)>(0x53c0e0);
auto* const sorted_entry_add_38_535c60 = re::orig<void* __cdecl(void*, int, int, int)>(0x535c60);

void*& g_main_heap = re::global<void*>(0x869d3c);
void*& g_node_5d20fc = re::global<void*>(0x5d20fc);

// _FSOUND_StopSound@4 über die Importtabelle (0x55c240)
int fsound_stop_sound(int ch) {
    return (*reinterpret_cast<int(__stdcall**)(int)>(0x55c240))(ch);
}

// Eintrag i (Schritt 0x4c ab 0x5cdd60)
uint8_t* sample_at(int i) {
    return reinterpret_cast<uint8_t*>(0x5cdd60) + i * 0x4c;
}

// Bei Knoten mit Namen RWall: Callback cb_addr auf die Gegenstellen anwenden. Rückgabe 1.
int rwall_foreach_others(int cb_addr, void* node) {
    if (strcmpi_crt(reinterpret_cast<const char*>(static_cast<uint8_t*>(node) + 0x44),
                    reinterpret_cast<const char*>(0x56ed5c)) == 0)
        list_foreach_others_48d950(g_node_5d20fc, node, reinterpret_cast<Cb4>(cb_addr), 0);
    return 1;
}
}  // namespace

// FUNCTION: STTA 0x4f0290
int __cdecl global_5b7e90_field_94_4f0290() {
    return at(global_5b7e90_addr(), 0x94);
}
RE_HOOK(0x4f0290, global_5b7e90_field_94_4f0290, "e8 5b fd ff ff 8b 80 94 00 00 00");

// FUNCTION: STTA 0x4f2580
int __cdecl global_5b7e90_field_77c_4f2580() {
    return at(global_5b7e90_addr(), 0x77c);
}
RE_HOOK(0x4f2580, global_5b7e90_field_77c_4f2580, "e8 6b da ff ff 8b 80 7c 07 00 00");

// FUNCTION: STTA 0x4f2630
int __cdecl global_5b7e90_field_780_4f2630() {
    return at(global_5b7e90_addr(), 0x780);
}
RE_HOOK(0x4f2630, global_5b7e90_field_780_4f2630, "e8 bb d9 ff ff 8b 80 80 07 00 00");

// Rückgabe wie EAX: Adresse von global_5b7e90
// FUNCTION: STTA 0x4f22f0
uint8_t* __cdecl global_5b7e90_set_field_410_4f22f0() {
    uint8_t* g = global_5b7e90_addr();
    at(g, 0x410) = 1;
    return g;
}
RE_HOOK(0x4f22f0, global_5b7e90_set_field_410_4f22f0, "e8 fb dc ff ff c7 80 10 04 00 00");

// FUNCTION: STTA 0x4f0c30
int __cdecl send_126_244_4f0c30(int a) {
    return send_126_49ac20(0x244, a, 0);
}
RE_HOOK(0x4f0c30, send_126_244_4f0c30, "8b 44 24 04 6a 00 50 68 44 02 00 00");

// FUNCTION: STTA 0x4f51c0
void __cdecl sound_stream_close_if_enabled_4f51c0(int i) {
    if (g_sound_enabled != 0) sound_stream_close_4f51e0(i);
}
RE_HOOK(0x4f51c0, sound_stream_close_if_enabled_4f51c0, "a1 34 af 5b 00 85 c0 74 0b");

// Setzt Bit 0x20 in +0x20 des Listeneintrags mit Feld +8 == key. Rückgabe wie EAX: der Eintrag oder 0.
// FUNCTION: STTA 0x4f9c70
int __cdecl list_entry_set_flag20_4f9c70(int key) {
    const int e = find_in_list_field_8_4f9b00(key);
    if (e) at<uint32_t>(reinterpret_cast<void*>(e), 0x20) |= 0x20;
    return e;
}
RE_HOOK(0x4f9c70, list_entry_set_flag20_4f9c70, "8b 44 24 04 50 e8 86 fe ff ff");

// FUNCTION: STTA 0x4f9c90
int __cdecl list_entry_clear_flag20_4f9c90(int key) {
    const int e = find_in_list_field_8_4f9b00(key);
    if (e) at<uint32_t>(reinterpret_cast<void*>(e), 0x20) &= 0xffffffdf;
    return e;
}
RE_HOOK(0x4f9c90, list_entry_clear_flag20_4f9c90, "8b 44 24 04 50 e8 66 fe ff ff");

// Lautstärke (+0x38) des Sample-Eintrags, 0 ohne Eintrag
// FUNCTION: STTA 0x4f4dd0
int __cdecl sample_volume_38_4f4dd0(int id) {
    uint8_t* e = sample_entry(id);
    return e ? at(e, 0x38) : 0;
}
RE_HOOK(0x4f4dd0, sample_volume_38_4f4dd0, "8b 44 24 04 50 e8 76 fa ff ff");

// Gibt bei aktivem Sound die Sample-Bereiche 0 bis 9 frei. Rückgabe wie EAX.
// FUNCTION: STTA 0x4f47f0
int __cdecl sample_free_ranges_0_to_9_4f47f0() {
    if (!g_sound_enabled) return 0;
    int r = 0;
    for (int i = 0; i < 10; ++i) r = sample_free_range_5b87e4_4f47b0(i);
    return r;
}
RE_HOOK(0x4f47f0, sample_free_ranges_0_to_9_4f47f0, "a1 34 af 5b 00 85 c0 74 13");

// Nachricht 0xb2c (a) an global_5b7efc, danach send_b21 an global_5b7f00. Rückgabe wie EAX.
// FUNCTION: STTA 0x4f9f30
int __cdecl send_b2c_then_b21_4f9f30(int a) {
    const int g = global_5b7efc_get();
    if (!g) return 0;
    input_dispatch(g, 0xb2c, a, 0);
    return send_b21_via_5b7f00_4f7710(a);
}
RE_HOOK(0x4f9f30, send_b2c_then_b21_4f9f30, "e8 2b 61 ff ff 85 c0 74 1d");

// Setzt oder löscht Bit 0x200 in +0x20 des Listeneintrags mit Feld +8 == key. Rückgabe wie EAX: Eintrag oder 0.
// FUNCTION: STTA 0x4f9cb0
int __cdecl list_entry_set_flag200_4f9cb0(int key, int on) {
    const int e = find_in_list_field_8_4f9b00(key);
    if (e) {
        uint32_t& f = at<uint32_t>(reinterpret_cast<void*>(e), 0x20);
        if (on)
            f |= 0x200;
        else
            f &= 0xfffffdff;
    }
    return e;
}
RE_HOOK(0x4f9cb0, list_entry_set_flag200_4f9cb0, "8b 44 24 04 50 e8 46 fe ff ff");

// FUNCTION: STTA 0x4f5230
void __cdecl sound_stream_close_all_4f5230() {
    if (!g_sound_enabled) return;
    for (int i = 0; i < 0x1e; ++i) sound_stream_close_4f51e0(i);
}
RE_HOOK(0x4f5230, sound_stream_close_all_4f5230, "a1 34 af 5b 00 85 c0 74 05");

// Nachricht 0xb27 (a, b) an global_5b7efc, danach send_b1c (a, b) an global_5b7f00. Rückgabe wie EAX.
// FUNCTION: STTA 0x4f9e80
int __cdecl send_b27_then_b1c_4f9e80(int a, int b) {
    const int g = global_5b7efc_get();
    if (!g) return 0;
    input_dispatch(g, 0xb27, a, b);
    return send_b1c_via_5b7f00_4f59e0(a, b);
}
RE_HOOK(0x4f9e80, send_b27_then_b1c_4f9e80, "e8 db 61 ff ff 85 c0 74 23");

// Eintrag der Tabelle 0x596478 zum Namen s, ohne Treffer Fehlermeldung und 0
// FUNCTION: STTA 0x4f03e0
void* __cdecl table_596478_entry_by_name_4f03e0(const char* s) {
    const int i = index_by_name_59647c_4f0380(s);
    if (i < 0) {
        bt_fatal(reinterpret_cast<const char*>(0x5854c8), s);
        return nullptr;
    }
    return table_596478_entry(i);
}
RE_HOOK(0x4f03e0, table_596478_entry_by_name_4f03e0, "56 8b 74 24 08 56 e8 95 ff ff ff");

// Gibt bei aktivem Sound alle Samples frei, deren Eintrag (Tabelle ab 0x597c80, 0x20 Byte) Bits der Maske hat.
// FUNCTION: STTA 0x4f4590
void __cdecl sample_free_by_mask_4f4590(uint32_t mask) {
    if (!g_sound_enabled) return;
    int i = 0;
    for (uint32_t a = 0x597c80; static_cast<int>(a) < 0x59e200; a += 0x20, ++i)
        if (re::global<uint32_t>(a) & mask) sample_free_5ba074_4f4520(i);
}
RE_HOOK(0x4f4590, sample_free_by_mask_4f4590, "a1 34 af 5b 00 85 c0 74 2a");

// Bei Knoten RWall: Callback 0x4d4c70 auf die Gegenstellen anwenden. Rückgabe 1.
// FUNCTION: STTA 0x4f2e20
int __cdecl rwall_foreach_others_4d4c70_4f2e20(int, void* node) {
    return rwall_foreach_others(0x4d4c70, node);
}
RE_HOOK(0x4f2e20, rwall_foreach_others_4d4c70_4f2e20, "56 8b 74 24 0c 68 5c ed 56 00");

// Wie 4f2e20 mit Callback 0x4d4c10.
// FUNCTION: STTA 0x4f3250
int __cdecl rwall_foreach_others_4d4c10_4f3250(int, void* node) {
    return rwall_foreach_others(0x4d4c10, node);
}
RE_HOOK(0x4f3250, rwall_foreach_others_4d4c10_4f3250, "56 8b 74 24 0c 68 5c ed 56 00");

// Kopiert bei freiem Knoten (Bit 4 in +0x44 nicht gesetzt) den 32-Byte-Block bei +0x158 des send_11a-Objekts in die
// Tabelle ab 0x5b7bdc (Index aus 0x4b0010 minus 0x24). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x4f2640
int __cdecl unit_copy_block_158_4f2640(void* a, uint8_t* node) {
    if (!(at<uint8_t>(node, 0x44) & 4)) {
        uint8_t* s = static_cast<uint8_t*>(send_11a_49ad60(at(node, 0x40)));
        if (s) {
            const int idx = find_slot_table164_4b0010(a, reinterpret_cast<int>(node));
            if (idx >= 0x24) {
                std::memcpy(reinterpret_cast<void*>(0x5b7bdc + (idx - 0x24) * 0x20), s + 0x158, 0x20);
                return 1;
            }
            bt_fatal(reinterpret_cast<const char*>(0x5858c0));
        }
    }
    return 0;
}
RE_HOOK(0x4f2640, unit_copy_block_158_4f2640, "56 57 8b 7c 24 10 f6 47 44 04");

// Meldet die RZones und zählt die RWalls (Zähler an Index 1 des lokalen Blocks). Rückgabe wie EAX (Ergebnis von
// bt_log).
// FUNCTION: STTA 0x4f36e0
int __cdecl validate_rzones_4f36e0() {
    bt_log(reinterpret_cast<const char*>(0x585c00));
    list_foreach_named_488170(g_node_5d20fc, reinterpret_cast<const char*>(0x56ddcc), reinterpret_cast<Cb4>(0x4f3750),
                              0);
    int local[3] = {0, 0, 0};
    list_foreach_named_488170(g_node_5d20fc, reinterpret_cast<const char*>(0x56ed5c),
                              reinterpret_cast<Cb4>(count_rwall_4f3810), reinterpret_cast<int>(local));
    return bt_log(reinterpret_cast<const char*>(0x585bdc), local[1]);
}
RE_HOOK(0x4f36e0, validate_rzones_4f36e0, "83 ec 0c 68 00 5c 58 00");

// a == nullptr oder b == nullptr: 0. Ist b gleich a+4: 1. Sonst bei RWall-Knoten b den Callback 0x4f36b0 auf die
// Gegenstellen laufen lassen (local[0] = a+4) und local[2] zurückgeben, sonst 0.
// FUNCTION: STTA 0x4f3620
int __cdecl rwall_check_4f3620(uint8_t* a, uint8_t* b) {
    if (!a) return 0;
    if (!b) return 0;
    if (at<uint8_t*>(a, 4) == b) return 1;
    if (strcmpi_crt(reinterpret_cast<const char*>(b + 0x44), reinterpret_cast<const char*>(0x56ed5c)) != 0) return 0;
    int local[3] = {at(a, 4), 0, 0};
    list_foreach_others_48d950(g_node_5d20fc, b, reinterpret_cast<Cb4>(0x4f36b0), reinterpret_cast<int>(local));
    return local[2];
}
RE_HOOK(0x4f3620, rwall_check_4f3620, "83 ec 0c 56 57 8b 7c 24 18 85 ff");

// Setzt die Globals ab 0x5b7ba0 und 0x5b86a4 (1.0 / f) und legt einen sortierten Eintrag (Callback 0x4f0750, 0x1a0) in
// global_5b7e90+4 an, dessen Ergebnis nach +0x28 geht. Rückgabe wie EAX: Adresse von global_5b7e90.
// FUNCTION: STTA 0x4f0b40
uint8_t* __cdecl init_globals_5b7ba0_4f0b40(int a, uint32_t b, int c, int d, int e, float f) {
    re::global<float>(0x5b86a4) = re::global<float>(0x55c30c) / f;
    re::global<int>(0x5b86c8) = 0;
    re::global<int>(0x5b86cc) = 0;
    re::global<int>(0x5b7bb0) = a;
    re::global<int>(0x5b86d0) = 0;
    re::global<int>(0x5b86d4) = 0;
    re::global<int>(0x5b7ba4) = c;
    re::global<float>(0x5b7e80) = f;
    re::global<uint32_t>(0x5b86b8) = b & 0xffffff;
    re::global<int>(0x5b7ba8) = d;
    re::global<int>(0x5b7ba0) = e;
    re::global<float>(0x5b7e7c) = static_cast<float>(static_cast<int>(b >> 24));
    void* r = sorted_entry_add_38_535c60(at<void*>(global_5b7e90_addr(), 4), 0x4f0750, 0x1a0, 0);
    uint8_t* g = global_5b7e90_addr();
    at<void*>(g, 0x28) = r;
    return g;
}
RE_HOOK(0x4f0b40, init_globals_5b7ba0_4f0b40, "d9 05 0c c3 55 00 d8 74 24 18");

// Reserviert den Eintrag i (0x9c Byte) der Tabelle +0xa0 von send_122 in der Tabelle ab 0x5b8560 (15 Einträge): nur mit
// Flag 0x20000 in +0x94 und Wert +0x30 gleich 1.0 (NaN zählt als gleich); schon in einer der beiden Tabellen: Log, 0.
// Ist keine Stelle frei, wird (wie im Original) an Index i geschrieben. 1 bei Erfolg.
// FUNCTION: STTA 0x4f21e0
int __cdecl sound_slot_reserve_4f21e0(int i) {
    if (i <= 0) return 0;
    const int off = i * 0x9c;
    if (!(at<uint32_t>(at<uint8_t*>(send_122_49ab00(), 0xa0), 0x94 + off) & 0x20000)) return 0;
    const float v = at<float>(at<uint8_t*>(send_122_49ab00(), 0xa0), 0x30 + off);
    const float mx = g_float_one;
    if (v < mx || v > mx) return 0;
    int slot = i;
    for (int k = 0; k < 15; ++k) {
        if (re::global<int>(0x5b8524 + k * 4) == i) {
            bt_log(reinterpret_cast<const char*>(0x585828));
            return 0;
        }
        const int c = re::global<int>(0x5b8560 + k * 4);
        if (c == i) {
            bt_log(reinterpret_cast<const char*>(0x5857d8));
            return 0;
        }
        if (c == 0) slot = k;
    }
    re::global<int>(0x5b8560 + slot * 4) = i;
    return 1;
}
RE_HOOK(0x4f21e0, sound_slot_reserve_4f21e0, "56 57 8b 7c 24 0c 85 ff 7f 05");

// Sperrt eine RZone: Log, Callbacks auf die Gegenstellen, setzt Bit 0x10 in den Tabelleneinträgen des Knotens.
// FUNCTION: STTA 0x4f3290
void __cdecl misscont_lock_rzone_4f3290(uint8_t* node) {
    if (!node) return;
    bt_log(reinterpret_cast<const char*>(0x585aa4));
    bt_log(reinterpret_cast<const char*>(0x585a4c), at(node, 8), node + 0x44);
    for (int i = 0; i < g_table_count_5b8684; ++i) {
        if (at<uint8_t*>(table_entry(i), 4) == node) {
            bt_log(reinterpret_cast<const char*>(0x585a20), at(table_entry(i), 8));
            break;
        }
    }
    list_foreach_others_48d950(g_node_5d20fc, node, reinterpret_cast<Cb4>(rwall_foreach_others_4d4c10_4f3250), 0);
    list_foreach_others_48d950(g_node_5d20fc, node, reinterpret_cast<Cb4>(0x4d4c10), 0);
    for (int i = 0; i < g_table_count_5b8684; ++i)
        if (at<uint8_t*>(table_entry(i), 4) == node) at<uint32_t>(table_entry(i), 0) |= 0x10;
}
RE_HOOK(0x4f3290, misscont_lock_rzone_4f3290, "56 8b 74 24 08 85 f6");

// Liest drei Floats (+0x1dbc) aus dem Objekt +0xe0 von global_5b7f14 nach a und rechnet daraus b (x, y: Wert +0x1d9c
// bzw. +0x1da0 als vorzeichenlose Zahl mal Float +0x1da8 plus a; z: a[2] plus Konstante 0x55c3e8). 1 bei Erfolg, sonst
// 0.
// FUNCTION: STTA 0x4f02a0
int __cdecl camera_points_4f02a0(float* a, float* b) {
    if (!a || !b) return 0;
    uint8_t* g = reinterpret_cast<uint8_t*>(global_5b7f14_get());
    if (!g) return 0;
    uint8_t* x = at<uint8_t*>(g, 0xe0);
    if (!x) return 0;
    a[0] = at<float>(x, 0x1dbc);
    a[1] = at<float>(x, 0x1dc0);
    a[2] = at<float>(x, 0x1dc4);
    const double sc = at<float>(x, 0x1da8);
    b[0] = static_cast<float>(static_cast<double>(at<uint32_t>(x, 0x1d9c)) * sc + static_cast<double>(a[0]));
    b[1] = static_cast<float>(static_cast<double>(at<uint32_t>(x, 0x1da0)) * sc + static_cast<double>(a[1]));
    b[2] = static_cast<float>(static_cast<double>(a[2]) + static_cast<double>(re::global<float>(0x55c3e8)));
    return 1;
}
RE_HOOK(0x4f02a0, camera_points_4f02a0, "83 ec 08 53 56 8b 74 24 14 33 db");

// Trefferprüfung (a, b) gegen die Ränder des Objekts aus global_5b7efc (+0x2c, +0x8). NaN zählt als kleiner (FCOMP/C0).
// FUNCTION: STTA 0x4f7790
int __cdecl view_hit_test_4f7790(int a, int b) {
    const int g = global_5b7efc_get();
    if (!g) return 0;
    uint8_t* o = at<uint8_t*>(at<uint8_t*>(reinterpret_cast<void*>(g), 0x2c), 8);
    if (!at(o, 0x148c)) return 0;
    const double fa = static_cast<double>(static_cast<float>(a));
    uint8_t* c = at<uint8_t*>(o, 8);
    if (at<uint8_t>(o, 0x149c) & 1) {
        uint8_t* s = at<uint8_t*>(at<uint8_t*>(c, 0xc), 4);
        const double t = static_cast<double>(at<float>(display_get(), 0x10)) - static_cast<double>(at(s, 0x4c));
        if (!(t >= fa) && b < at(s, 0x50)) return 1;
        return 0;
    }
    uint8_t* l = at<uint8_t*>(c, 0xc);
    uint8_t* s = at<uint8_t*>(l, 0);
    uint8_t* d = at<uint8_t*>(l, 4);
    double t = static_cast<double>(at<float>(display_get(), 0x10)) - static_cast<double>(at(s, 0x4c));
    if (!(t >= fa) && b < at(d, 0x50)) return 1;
    t = static_cast<double>(at<float>(display_get(), 0x10)) - static_cast<double>(at(s, 0x4c)) +
        static_cast<double>(re::global<float>(0x55c550));
    if (!(t >= fa) && b < at(s, 0x50)) return 1;
    return 0;
}
RE_HOOK(0x4f7790, view_hit_test_4f7790, "53 56 57 e8 c8 88 ff ff 85 c0");

// Legt einen Eintrag (0x28 Byte) in der Liste +0x34 des Objekts aus global_5b7efc an (a = Vektor, b = Schlüssel +0xc,
// c = Wert +0x1c (negativ: -1, ab 0x14 Fehler), d = Flags (0x400), e = +0x24, f != 0: Flags 0x220). Gibt es zu b schon
// einen Eintrag, kommt dessen Nummer (+8) zurück. Rückgabe sonst die neue Nummer (+8), bei Fehler -1.
// FUNCTION: STTA 0x4f9b40
int __cdecl list_entry_add_4f9b40(int* a, int b, int c, uint32_t d, int e, int f) {
    const int g = global_5b7efc_get();
    if (!g || !a || c >= 0x14) return -1;
    uint8_t* x = at<uint8_t*>(at<uint8_t*>(reinterpret_cast<void*>(g), 0x2c), 8);
    if (b) {
        const int p = find_in_list_field_c_4f9ac0(b);
        if (p) return at(reinterpret_cast<void*>(p), 8);
    }
    uint8_t* n = static_cast<uint8_t*>(heap_alloc_zero(g_main_heap, 0x28));
    if (!n) {
        bt_log(reinterpret_cast<const char*>(0x5871fc));
        return -1;
    }
    at(n, 8) = at(x, 0x3c);
    at(x, 0x3c) = at(x, 0x3c) + 1;
    at(n, 0xc) = b;
    at(n, 0x10) = a[0];
    at(n, 0x14) = a[1];
    at(n, 0x18) = a[2];
    at(n, 0x1c) = c < 0 ? -1 : c;
    if (f) at(n, 0x20) = 0x220;
    if (d & 0x400) at<uint32_t>(n, 0x20) |= 0x400;
    at(n, 0x24) = e;
    list_push_back(x + 0x34, n);
    return at(n, 8);
}
RE_HOOK(0x4f9b40, list_entry_add_4f9b40, "53 55 56 57 e8 17 65 ff ff 85 c0");

// Schickt Nachricht 0x1c13 mit einem 0x74 Byte großen Parameterblock (Typ 0xe2, Position aus pos) an global_5b7ee4 und
// legt das Ergebnis in +0x20 ab. Nur wenn +0x14 und pos gesetzt sind. Nicht gesetzte Blockbytes sind im Original
// Stapelmüll.
// FUNCTION: STTA 0x4fba10
void __cdecl send_1c13_via_5b7ee4_4fba10(uint8_t* obj, const int* pos) {
    if (!at(obj, 0x14) || !pos) return;
    int blk[0x1d] = {};
    blk[0x00 / 4] = 0xe2;
    blk[0x04 / 4] = pos[0];
    blk[0x08 / 4] = pos[1];
    blk[0x0c / 4] = pos[2];
    blk[0x1c / 4] = 0;
    blk[0x20 / 4] = 0;
    blk[0x24 / 4] = 0xbf800000;
    blk[0x28 / 4] = 0x3f800000;
    blk[0x2c / 4] = 0x3f800000;
    blk[0x30 / 4] = 0x3ecccccd;
    blk[0x34 / 4] = 0x3f800000;
    blk[0x38 / 4] = 0x3e99999a;
    blk[0x40 / 4] = at(obj, 0x14);
    blk[0x44 / 4] = 0x10;
    blk[0x48 / 4] = 0x42480000;
    blk[0x4c / 4] = 0x3fc00000;
    blk[0x5c / 4] = 0x3ecccccd;
    blk[0x64 / 4] = 0xc0800000;
    blk[0x68 / 4] = 0x40800000;
    blk[0x6c / 4] = 0x3fb33333;
    at(obj, 0x20) = input_dispatch(global_5b7ee4_get(), 0x1c13, reinterpret_cast<int>(blk), 0);
}
RE_HOOK(0x4fba10, send_1c13_via_5b7ee4_4fba10, "83 ec 74 56 8b 74 24 7c 8b 4e 14");

// Hält den Kanal i (0 bis 0x37) an, schreibt Log-Meldungen je nach Flags, meldet nicht passende Kanalnummern, sendet
// 0x1413 an das Objekt in +0x48 und gibt die Quelle (+8) frei (Zähler 0x5b92b0 je Quelle, nicht unter 0).
// FUNCTION: STTA 0x4f4c70
void __cdecl sample_stop_4f4c70(int i) {
    if (i < 0 || i >= 0x38) return;
    uint8_t* s = sample_at(i);
    const uint32_t flags = at<uint32_t>(s, 4);
    if (!(flags & 1)) return;
    at<uint32_t>(s, 4) = flags & 0xfffffffe;
    fsound_stop_sound(at(s, 0));
    if (at<uint8_t>(s, 4) & 8) bt_log(reinterpret_cast<const char*>(0x586ce0), at(s, 8), i, at(s, 0), at(s, 0) & 0xfff);
    if (at<uint8_t>(s, 4) & 4) bt_log(reinterpret_cast<const char*>(0x586c84), at(s, 8), i, at(s, 0));
    if (i != (at(s, 0) & 0xfff)) bt_fatal(reinterpret_cast<const char*>(0x586c28), i);
    const int src = at(s, 8);
    if (src < 0) return;
    if (at(s, 0x48)) {
        input_dispatch(at(s, 0x48), 0x1413, i, src);
        at(s, 0x48) = 0;
    }
    at(s, 8) = -1;
    int& cnt = (&re::global<int>(0x5b92b0))[src];
    cnt = cnt - 1;
    if (cnt < 0) cnt = 0;
}
RE_HOOK(0x4f4c70, sample_stop_4f4c70, "53 56 57 8b 7c 24 10 85 ff");

// ---- Paket w9_5
namespace {
auto* const handles_notify_49b700 = re::orig<unsigned __cdecl(void*, int)>(0x49b700);
auto* const table_entry_set_537960 =
    re::orig<int __cdecl(int, int, int, int, int, int, int, int, int, int, int, int, int)>(0x537960);
auto* const vec3_dist_sq_53c960 = re::orig<float __cdecl(const float*, const float*)>(0x53c960);
auto* const vec3_distance_53c990 = re::orig<float __cdecl(const float*, const float*)>(0x53c990);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const global_5b7f18_get = re::orig<int __cdecl()>(0x4f0090);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const slot_by_field40_164_4b03a0 = re::orig<int __cdecl(void*, int)>(0x4b03a0);
auto* const list_869d20_add_entry_539020 =
    re::orig<void* __cdecl(int, int, const int*, const int*, const int*, const int*, int)>(0x539020);
auto* const node_move_children_and_requeue_53f1f0 = re::orig<int __cdecl(void*)>(0x53f1f0);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const quat_mul_53cef0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53cef0);

auto& fsound_get_error = re::global<int(__stdcall*)()>(0x55c29c);
uint8_t& g_handles_5b8374 = re::global<uint8_t>(0x5b8374);
int& g_count_5b836c = re::global<int>(0x5b836c);
int (&g_ids_5b82cc)[40] = re::global<int[40]>(0x5b82cc);
int& g_sound_entry_5cdda8 = re::global<int>(0x5cdda8);
float& x7_const_55c308 = re::global<float>(0x55c308);
float& g_float_55c344 = re::global<float>(0x55c344);
float& g_float_55c3d0 = re::global<float>(0x55c3d0);
float& g_float_55c3a8 = re::global<float>(0x55c3a8);
float& g_float_55c43c = re::global<float>(0x55c43c);
float& g_float_55c360 = re::global<float>(0x55c360);
float& g_float_55c4e4 = re::global<float>(0x55c4e4);
uint8_t (&g_name_5872d0)[12] = re::global<uint8_t[12]>(0x5872d0);
uint8_t (&g_name_5872dc)[13] = re::global<uint8_t[13]>(0x5872dc);
uint8_t (&g_name_587398)[12] = re::global<uint8_t[12]>(0x587398);
uint8_t (&g_name_587408)[9] = re::global<uint8_t[9]>(0x587408);

// Die Tabelleneinträge werden über table_entry_set_537960 mit 13 Stapelwörtern angelegt: Nummer, Funktion, 4,
// Größe, 0, dann der Name (nicht benutzte Wörter sind im Original Stapelmüll, hier 0).
uint32_t name_dword(const uint8_t* p, int off) {
    return *reinterpret_cast<const uint32_t*>(p + off);
}
}  // namespace

// Fehlertext zum aktuellen FMOD-Fehler
// FUNCTION: STTA 0x4f4040
const char* __cdecl sound_error_text_current_4f4040() {
    return sound_error_text_4f4050(fsound_get_error());
}
RE_HOOK(0x4f4040, sound_error_text_current_4f4040, "ff 15 9c c2 55 00 50 e8 04 00 00 00");

// FUNCTION: STTA 0x4f1880
unsigned __cdecl handles_notify_5b8374_4f1880(int key) {
    return handles_notify_49b700(&g_handles_5b8374, key);
}
RE_HOOK(0x4f1880, handles_notify_5b8374_4f1880, "8b 44 24 04 50 68 74 83 5b 00");

// FUNCTION: STTA 0x4f78f0
int __cdecl list_entry_add_flags_400_4f78f0(int* a) {
    return list_entry_add_4f9b40(a, 0, 1, 0x400, 0xffffff00, 1);
}
RE_HOOK(0x4f78f0, list_entry_add_flags_400_4f78f0, "8b 44 24 04 6a 01 68 00 ff ff ff");

// Setzt alle 56 Sound-Einträge (Schritt 19 Ints ab 0x5cdda8) zurück und hält sie an
// FUNCTION: STTA 0x4f4d60
void __cdecl sample_stop_all_4f4d60() {
    for (int i = 0; i < 0x38; ++i) {
        (&g_sound_entry_5cdda8)[i * 19] = 0;
        sample_stop_4f4c70(i);
    }
}
RE_HOOK(0x4f4d60, sample_stop_all_4f4d60, "56 57 33 ff be a8 dd 5c 00");

// Kopiert für alle 21 Knoten ab +0x1f4 den Block (0x4f2640)
// FUNCTION: STTA 0x4f26b0
void __cdecl unit_copy_all_blocks_4f26b0(uint8_t* a) {
    for (int i = 0; i < 0x15; ++i) {
        uint8_t* n = at<uint8_t*>(a, 0x1f4 + i * 4);
        if (n) unit_copy_block_158_4f2640(a, n);
    }
}
RE_HOOK(0x4f26b0, unit_copy_all_blocks_4f26b0, "53 8b 5c 24 08 56 57");

// Sendet 0x114 an obj, wenn der Abstand (quadriert) zu p[0] nicht größer als p[1] ist (auch bei NaN). Rückgabe immer 1.
// FUNCTION: STTA 0x4f3420
int __cdecl dist_sq_notify_114_4f3420(int unused, uint8_t* obj, uint8_t* p) {
    const float d = vec3_dist_sq_53c960(at<const float*>(p, 0), reinterpret_cast<const float*>(obj + 0x20));
    if (!(d > at<float>(p, 4)))
        message_queue_add_norc_5381f0(global_5b7ec4_get(), 0x114, reinterpret_cast<int>(obj), 0);
    return 1;
}
RE_HOOK(0x4f3420, dist_sq_notify_114_4f3420, "56 8b 74 24 10 57 8b 7c 24 10");

// Löscht +0x7f4 und +0x78c, setzt über RZone/RWall-Knoten das Flag und meldet die Zonen. Rückgabe wie 0x4f36e0.
// FUNCTION: STTA 0x4f29c0
int __cdecl zone_reset_4f29c0(uint8_t* p) {
    at(p, 0x7f4) = 0;
    at(p, 0x78c) = 0;
    list_foreach_named_488170(g_node_5d20fc, reinterpret_cast<const char*>(0x56ddcc), reinterpret_cast<Cb4>(0x4f2a10),
                              0);
    list_foreach_named_488170(g_node_5d20fc, reinterpret_cast<const char*>(0x56ed5c), reinterpret_cast<Cb4>(0x4f2a10),
                              0);
    return validate_rzones_4f36e0();
}
RE_HOOK(0x4f29c0, zone_reset_4f29c0, "8b 44 24 04 6a 00 68 10 2a 4f 00");

// FUNCTION: STTA 0x4f58a0
int __cdecl table_entry_set_c7_4f58a0() {
    return table_entry_set_537960(0xc7, 0x4f5a10, 4, 0x14f0, 0, 0, 0, 0, 0, 0, 0, 0, 0) == 1 ? 1 : 0;
}
RE_HOOK(0x4f58a0, table_entry_set_c7_4f58a0, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x4f7730
int __cdecl table_entry_set_c6_4f7730() {
    return table_entry_set_537960(0xc6, 0x4f7c90, 4, 0x14d0, 0, 0, 0, 0, 0, 0, 0, 0, 0) == 1 ? 1 : 0;
}
RE_HOOK(0x4f7730, table_entry_set_c6_4f7730, "83 ec 34 56 57 83 ec 34 33 c0");

// Markiert den Knoten zu obj (Feld +0x10) als belegt, kopiert seinen Block und sendet 0x114. 0 bei obj == 0, sonst 1.
// FUNCTION: STTA 0x4f26e0
int __cdecl unit_mark_and_copy_4f26e0(uint8_t* obj) {
    if (!obj) return 0;
    const int owner = global_5b7e90_field_94_4f0290();
    uint8_t* slot =
        reinterpret_cast<uint8_t*>(slot_by_field40_164_4b03a0(reinterpret_cast<void*>(owner), at(obj, 0x10)));
    if (slot && !(at<uint32_t>(slot, 0x44) & 1)) {
        at<uint32_t>(slot, 0x44) |= 1;
        unit_copy_block_158_4f2640(reinterpret_cast<void*>(owner), slot);
        message_queue_add_norc_5381f0(global_5b7ec4_get(), 0x114, reinterpret_cast<int>(obj), 0);
    }
    return 1;
}
RE_HOOK(0x4f26e0, unit_mark_and_copy_4f26e0, "57 8b 7c 24 08 85 ff 74 4f 56");

// Sendet 0x263 an das Objekt zu id (Feld +0xcc), meldet sonst im Log, und löscht danach Bits im Knoten (+0x44).
// Rückgabe wie EAX: der Knoten oder 0.
// FUNCTION: STTA 0x4f3a40
int __cdecl unit_send_263_clear_flags_4f3a40(int id) {
    global_5b7e90_addr();
    uint8_t* o = static_cast<uint8_t*>(send_11a_49ad60(id));
    if (o)
        input_dispatch(at(o, 0xcc), 0x263, 0, 0);
    else
        bt_log(reinterpret_cast<const char*>(0x585cb8), id);
    const int slot = slot_by_field40_164_4b03a0(reinterpret_cast<void*>(global_5b7e90_field_94_4f0290()), id);
    if (slot && !(at<uint8_t>(reinterpret_cast<void*>(slot), 0x44) & 1))
        at<uint32_t>(reinterpret_cast<void*>(slot), 0x44) &= 0xffffff85;
    return slot;
}
RE_HOOK(0x4f3a40, unit_send_263_clear_flags_4f3a40, "56 e8 aa c5 ff ff 8b 74 24 08");

// Zähler +0x14 (Float): ab g_volume_min läuft er; über 0x55c344 wird der Kanal gestoppt und der Zähler auf -1 gesetzt,
// sonst die Lautstärke (+0x10 mal Rest) gesetzt und die Frame-Zeit aufaddiert.
// FUNCTION: STTA 0x4fa8b0
void __cdecl sample_fade_step_4fa8b0(uint8_t* p) {
    if (!(at<float>(p, 0x14) >= g_volume_min)) return;
    if (at<float>(p, 0x14) > g_float_55c344) {
        sample_stop_4f4c70(at(p, 0xc));
        at<uint32_t>(p, 0x14) = 0xbf800000;
        return;
    }
    const double v = (static_cast<double>(g_float_one) - static_cast<double>(at<float>(p, 0x14)) * g_float_55c3d0) *
                     static_cast<double>(at(p, 0x10));
    sample_set_volume_38_4f4d90(at(p, 0xc), static_cast<int>(v));
    const double t = static_cast<double>(frame_seconds_avg());
    at<float>(p, 0x14) = static_cast<float>(t + static_cast<double>(at<float>(p, 0x14)));
}
RE_HOOK(0x4fa8b0, sample_fade_step_4fa8b0, "56 8b 74 24 08 d9 46 14");

// FUNCTION: STTA 0x4fb2c0
int __cdecl table_entry_set_7c_4fb2c0() {
    return table_entry_set_537960(0x7c, 0x4fb6d0, 4, 0x30, 0, name_dword(g_name_5872d0, 0),
                                  name_dword(g_name_5872d0, 4), name_dword(g_name_5872d0, 8), 0, 0, 0, 0, 0) != 0
               ? 1
               : 0;
}
RE_HOOK(0x4fb2c0, table_entry_set_7c_4fb2c0, "83 ec 34 8b 0d d4 72 58 00");

// FUNCTION: STTA 0x4fc6e0
int __cdecl table_entry_set_81_4fc6e0() {
    return table_entry_set_537960(0x81, 0x4fc750, 4, 0x20, 0, name_dword(g_name_587398, 0),
                                  name_dword(g_name_587398, 4), name_dword(g_name_587398, 8), 0, 0, 0, 0, 0) != 0
               ? 1
               : 0;
}
RE_HOOK(0x4fc6e0, table_entry_set_81_4fc6e0, "83 ec 34 8b 0d 9c 73 58 00");

// Name "Windmill" (9 Byte: zwei Wörter und ein Byte)
// FUNCTION: STTA 0x4feb80
int __cdecl table_entry_set_84_4feb80() {
    return table_entry_set_537960(0x84, 0x4fec30, 4, 0x158, 0, name_dword(g_name_587408, 0),
                                  name_dword(g_name_587408, 4), g_name_587408[8], 0, 0, 0, 0, 0) != 0
               ? 1
               : 0;
}
RE_HOOK(0x4feb80, table_entry_set_84_4feb80, "83 ec 34 8b 0d 0c 74 58 00");

// Name "FlareEffect2" (13 Byte: drei Wörter und ein Byte)
// FUNCTION: STTA 0x4fb330
int __cdecl table_entry_set_7d_4fb330() {
    return table_entry_set_537960(0x7d, 0x4fb3b0, 4, 0x30, 0, name_dword(g_name_5872dc, 0),
                                  name_dword(g_name_5872dc, 4), name_dword(g_name_5872dc, 8), g_name_5872dc[12], 0, 0,
                                  0, 0) != 0
               ? 1
               : 0;
}
RE_HOOK(0x4fb330, table_entry_set_7d_4fb330, "83 ec 34 a1 dc 72 58 00");

// Beendet den Schlag (Zustand +0xc == 1): Zustand und +0x10 auf 0, Log, Knoten +0x30 freigeben, Renderer-Funktion +0xd0
// mit grauem Wert aus Byte +0x2c, Knoten +0x14 an 0x538ee0 mit Callback 0x4fbf00.
// FUNCTION: STTA 0x4fbf20
void __cdecl strike_stop_4fbf20(uint8_t* p) {
    if (at(p, 0xc) != 1) return;
    at(p, 0xc) = 0;
    at(p, 0x10) = 0;
    bt_log(reinterpret_cast<const char*>(0x587368), 0, 0);
    if (at(p, 0x30)) {
        node_move_children_and_requeue_53f1f0(at<void*>(p, 0x30));
        at(p, 0x30) = 0;
    }
    const uint32_t c = at<uint8_t>(p, 0x2c);
    typedef void(__cdecl * ColorFn)(uint32_t);
    at<ColorFn>(renderer_table(), 0xd0)((((c | 0xffffff00) << 8) | c) << 8 | c);
    void* n = at<void*>(p, 0x14);
    if (n) fields58_5c_set_538ee0(n, 0x4fbf00, 0);
}
RE_HOOK(0x4fbf20, strike_stop_4fbf20, "56 8b 74 24 08 83 7e 0c 01");

// Sammelt die Einheiten-IDs (+0x40) der 21 Knoten ab +0x1f4 nach 0x5b82cc, deren send_11a-Objekt Bit 0x800000 in +0x18
// hat, ein Ziel in +0xcc hat und bei 0x21c 0 antwortet. Rückgabe: Anzahl (0x5b836c).
// FUNCTION: STTA 0x4f1740
int __cdecl units_collect_21c_4f1740() {
    uint8_t* base = reinterpret_cast<uint8_t*>(global_5b7e90_field_94_4f0290());
    g_count_5b836c = 0;
    for (int i = 0; i < 0x15; ++i) {
        uint8_t* n = at<uint8_t*>(base, 0x1f4 + i * 4);
        if (!n) continue;
        uint8_t* o = static_cast<uint8_t*>(send_11a_49ad60(at(n, 0x40)));
        if (!o || !(at<uint32_t>(o, 0x18) & 0x800000)) continue;
        const int target = at(o, 0xcc);
        if (!target) continue;
        if (input_dispatch(target, 0x21c, 0, 0) == 0) g_ids_5b82cc[g_count_5b836c++] = at(n, 0x40);
    }
    return g_count_5b836c;
}
RE_HOOK(0x4f1740, units_collect_21c_4f1740, "53 56 57 e8 48 eb ff ff");

// Lädt sprites/effects/AlphaSmoke2.ppm über die Anzeige und legt einen Eintrag in der Liste 0x869d20 an (Ergebnis in
// +0x14)
// FUNCTION: STTA 0x4fb970
void* __cdecl smoke_sprite_add_4fb970(uint8_t* p) {
    typedef int(__cdecl * LoadFn)(void*, const char*, int*, int);
    uint8_t* obj = at<uint8_t*>(at<uint8_t*>(display_get(), 0x74), 8);
    int tex;
    at<LoadFn>(obj, 0x7c)(display_get(), reinterpret_cast<const char*>(0x5722d8), &tex, 1);
    const float q = 0.25f;
    const float off[2] = {q, q};
    const float x[2] = {q, q};
    const float sc[2] = {q, q};
    const float uv0[2] = {0.0f, 0.0f};
    void* r =
        list_869d20_add_entry_539020(tex, 0x666, reinterpret_cast<const int*>(uv0), reinterpret_cast<const int*>(sc),
                                     reinterpret_cast<const int*>(off), reinterpret_cast<const int*>(x), 0x41800000);
    at<void*>(p, 0x14) = r;
    return r;
}
RE_HOOK(0x4fb970, smoke_sprite_add_4fb970, "83 ec 24 56 e8 d7 6a f0 ff");

// Dreht die Quaternion in p+0x10 um die Achse p+4..p+0xc: Winkel (+0x20) wächst um Frame-Zeit mal a; q = (sin*Achse,
// cos), bei gesetztem Elternzeiger p[0] mit dessen Quaternion (+0x24) multipliziert.
// FUNCTION: STTA 0x4f1e30
void __cdecl quat_spin_4f1e30(uint8_t* p, float a) {
    const double s = static_cast<double>(frame_seconds_avg());
    if (!p) return;
    const double v = s * static_cast<double>(a) + static_cast<double>(at<float>(p, 0x20));
    at<float>(p, 0x20) = static_cast<float>(v);
    const double sn = static_cast<double>(fpu_sin(static_cast<float>(v * static_cast<double>(x7_const_55c308))));
    float q[4];
    q[0] = static_cast<float>(sn * static_cast<double>(at<float>(p, 4)));
    q[1] = static_cast<float>(sn * static_cast<double>(at<float>(p, 8)));
    q[2] = static_cast<float>(sn * static_cast<double>(at<float>(p, 0xc)));
    q[3] = fpu_cos(static_cast<float>(static_cast<double>(at<float>(p, 0x20)) * static_cast<double>(x7_const_55c308)));
    if (at<uint8_t*>(p, 0))
        quat_mul_53cef0(q, reinterpret_cast<const float*>(p + 0x10),
                        reinterpret_cast<float*>(at<uint8_t*>(p, 0) + 0x24));
    std::memcpy(p + 0x10, q, 16);
}
RE_HOOK(0x4f1e30, quat_spin_4f1e30, "83 ec 10 56 e8 d7 20 04 00");

// Hörbarkeit des Objekts p (zweiter Parameter) anhand des Abstands zur Kamera und der Ansichts-Ebenen: +0x84 = 0 wenn
// hinter einer Ebene, sonst Lautstärke-Faktor 1 / max(1, (Abstand - 0x55c4e4) * 0x55c360).
// FUNCTION: STTA 0x4fcb10
void __cdecl sound_distance_factor_4fcb10(int unused, uint8_t* p) {
    const float* pos = reinterpret_cast<const float*>(p + 0x14);
    const float d = vec3_distance_53c990(reinterpret_cast<const float*>(global_5b7f18_get() + 0x18), pos);
    if (d > g_float_55c43c) {
        // Der Treiber füllt 0x800 Byte (Original: SUB ESP,0x804). Mit 0x7f0 überschrieb er den Stack-Schutz, sobald
        // eine Geräuschquelle weit von der Kamera lag, und das Spiel endete beim Einsatzstart.
        uint8_t buf[0x800];
        typedef void(__cdecl * ViewFn)(void*);
        at<ViewFn>(at<uint8_t*>(at<uint8_t*>(display_get(), 0x74), 8), 0x8c)(buf);
        const uint32_t count = at<uint32_t>(buf, 0x2c);
        for (uint32_t i = 0; i < count; ++i) {
            const float* pl = reinterpret_cast<const float*>(buf + 0x6c + i * 12);
            const double val = (static_cast<double>(pl[0]) * pos[0] + static_cast<double>(pl[2]) * pos[2]) +
                               static_cast<double>(pl[1]) * pos[1] - static_cast<double>(at<float>(buf, 0x66c + i * 4));
            if (!(val >= static_cast<double>(g_float_55c3a8))) {
                at<uint32_t>(p, 0x84) = 0;
                return;
            }
        }
    }
    double v = (static_cast<double>(d) - static_cast<double>(g_float_55c4e4)) * static_cast<double>(g_float_55c360);
    if (!(v >= static_cast<double>(g_float_one))) v = static_cast<double>(g_float_one);
    at<float>(p, 0x84) = static_cast<float>(static_cast<double>(g_float_one) / v);
}
RE_HOOK(0x4fcb10, sound_distance_factor_4fcb10, "81 ec 04 08 00 00 53 55");

// Zeichnet ein Rechteck (4 Eckpunkte à 0x1c Byte, Farbe -1) über die Anzeige-Funktion +0xec des Objekts +0x50 von a;
// b liefert die Textur (+0x30). uv = Ursprung (u, v), wh = Breite und Höhe der Textur-Koordinaten.
// FUNCTION: STTA 0x4f7260
void __cdecl quad_draw_4f7260(uint8_t* a, uint8_t* b, float x, float y, int z, const float* uv, const float* wh) {
    if (!b) return;
    struct Vtx {
        uint32_t unused;
        int color;
        float x, y;
        int z;
        float u, v;
    };
    Vtx vt[4];
    const float v1 = static_cast<float>(static_cast<double>(g_float_one) - static_cast<double>(uv[1]));
    const float y2 = static_cast<float>(static_cast<double>(y) + static_cast<double>(wh[1]));
    const float u1 = static_cast<float>(static_cast<double>(g_float_one) - static_cast<double>(uv[0]));
    const float x2 = static_cast<float>(static_cast<double>(x) + static_cast<double>(wh[0]));
    vt[0] = {0, -1, x, y, z, uv[0], uv[1]};
    vt[1] = {0, -1, x, y2, z, uv[0], v1};
    vt[2] = {0, -1, x2, y2, z, u1, v1};
    vt[3] = {0, -1, x2, y, z, u1, uv[1]};
    uint8_t* disp = at<uint8_t*>(a, 0x50);
    typedef int(__cdecl * DrawFn)(void*, void*, int, int, int);
    at<DrawFn>(at<uint8_t*>(at<uint8_t*>(disp, 0x74), 8), 0xec)(disp, vt, 4, 1, at(b, 0x30));
}
RE_HOOK(0x4f7260, quad_draw_4f7260, "83 ec 78 56 8b b4 24 84 00 00 00");

// ---- Paket w10_8
namespace {
auto* const bug_holes_collect_49b5e0 = re::orig<int __cdecl(void*)>(0x49b5e0);
auto* const foreach_result_488110 = re::orig<int __cdecl(void*, int)>(0x488110);
auto* const set_flag_bit31_4884e0 = re::orig<void* __cdecl(void*, int)>(0x4884e0);
auto* const input_dispatch_1014_p4_404210 = re::orig<int __cdecl(int, int, int, int, int)>(0x404210);
auto* const global_5b7ecc_get = re::orig<int __cdecl()>(0x4f0030);
auto* const global_5b7f08_get = re::orig<int __cdecl()>(0x4f0050);
auto* const send_1213_to_5b7ffc_52cf50 = re::orig<int __cdecl(int, int)>(0x52cf50);

// FMOD-Importe (Zeiger in der Importtabelle)
auto& fsound_is_playing = re::global<char(__stdcall*)(int)>(0x55c23c);
auto& fsound_3d_set_attributes = re::global<int(__stdcall*)(int, const float*, const float*)>(0x55c25c);
auto& fsound_stream_open_mpeg = re::global<int(__stdcall*)(const char*, unsigned)>(0x55c298);
auto& fsound_stream_open_wav = re::global<int(__stdcall*)(const char*, unsigned)>(0x55c2a8);

int& g_5b7ec8 = re::global<int>(0x5b7ec8);
int& g_5b86a0 = re::global<int>(0x5b86a0);
int& g_5b8698 = re::global<int>(0x5b8698);
const float& g_float_55c51c = re::global<const float>(0x55c51c);
const float& g_float_55c688 = re::global<const float>(0x55c688);
const float& g_float_587000 = re::global<const float>(0x587000);
const float& g_float_587004 = re::global<const float>(0x587004);
}  // namespace

// Sammelt über 0x5b8374 (bug_holes_collect_49b5e0) und gibt dessen erstes Wort (Zähler) zurück.
// FUNCTION: STTA 0x4f1860
int __cdecl bug_holes_collect_5b8374_4f1860() {
    bug_holes_collect_49b5e0(&g_handles_5b8374);
    return at(&g_handles_5b8374, 0);
}
RE_HOOK(0x4f1860, bug_holes_collect_5b8374_4f1860, "68 74 83 5b 00 e8 76 9d fa ff");

// FUNCTION: STTA 0x4f2140
int __cdecl input_dispatch_1014_5b7e88_4f2140(int a) {
    return input_dispatch_1014_p4_404210(re::global<int>(0x5b7e88), 1, a, 0, re::global<int>(0x5b7f10));
}
RE_HOOK(0x4f2140, input_dispatch_1014_5b7e88_4f2140, "a1 10 7f 5b 00 8b 4c 24 04");

// Zum Knoten mit Namen "RZone": Callback 0x4d4c70 auf die Gegenstellen anwenden. Rückgabe: dessen Ergebnis, ohne Knoten
// 0.
// FUNCTION: STTA 0x4f0510
int __cdecl rzone_foreach_others_4d4c70_4f0510() {
    const int r = foreach_result_488110(g_node_5d20fc, 0x56ddcc);
    if (!r) return 0;
    return list_foreach_others_48d950(g_node_5d20fc, reinterpret_cast<void*>(r), reinterpret_cast<Cb4>(0x4d4c70), 0);
}
RE_HOOK(0x4f0510, rzone_foreach_others_4d4c70_4f0510, "a1 fc 20 5d 00 68 cc dd 56 00");

// Zum Knoten mit Namen b: Callback 0x4d4c10 auf die Gegenstellen, danach Bit 31 setzen. Rückgabe 1.
// FUNCTION: STTA 0x4f15d0
int __cdecl node_foreach_others_set_flag31_4f15d0(void* a, int b) {
    const int r = foreach_result_488110(a, b);
    if (r) {
        list_foreach_others_48d950(a, reinterpret_cast<void*>(r), reinterpret_cast<Cb4>(0x4d4c10), 0);
        set_flag_bit31_4884e0(reinterpret_cast<void*>(r), 1);
    }
    return 1;
}
RE_HOOK(0x4f15d0, node_foreach_others_set_flag31_4f15d0, "8b 44 24 08 56 57 8b 7c 24 0c");

// Liegt der Punkt (aus dem Knoten key, sonst pos) höchstens radius vom Objekt a (send_11a, +0x20) entfernt? Quadrat,
// NaN: 0.
// FUNCTION: STTA 0x4f16d0
int __cdecl target_in_range_4f16d0(int a, int key, const float* pos, float radius) {
    if (key) {
        const int n = foreach_result_488110(g_node_5d20fc, key);
        if (!n) return 0;
        pos = reinterpret_cast<const float*>(n + 0x10);
    }
    if (!pos) return 0;
    uint8_t* o = static_cast<uint8_t*>(send_11a_49ad60(a));
    if (!o) return 0;
    const float d = vec3_dist_sq_53c960(pos, reinterpret_cast<const float*>(o + 0x20));
    return static_cast<double>(d) <= static_cast<double>(radius) * static_cast<double>(radius) ? 1 : 0;
}
RE_HOOK(0x4f16d0, target_in_range_4f16d0, "8b 44 24 08 56 57 33 ff 85 c0");

// Öffnet den Musikstrom i (Tabelle ab 0x59e218, Schritt 0x20; Bits 0..1 von +8: 1 WAV, 2 MPEG) und legt das Handle in
// g_channel_flags[i] ab. Fehler: bt_fatal, Rückgabe 0. Ohne Sound 1.
// FUNCTION: STTA 0x4f50f0
int __cdecl sound_stream_open_4f50f0(int i) {
    if (g_sound_enabled == 0) return 1;
    const uint32_t kind = re::global<uint32_t>(0x59e220 + i * 0x20) & 3;
    const unsigned mode = re::global<uint32_t>(0x59e21c + i * 0x20);
    if (kind != 1 && kind != 2) {
        const char* bad = music_path_4f4260(i);
        bt_fatal(reinterpret_cast<const char*>(0x586d80), bad);
        return 0;
    }
    const char* path = music_path_4f4260(i);
    g_channel_flags[i] = (kind == 1 ? fsound_stream_open_wav : fsound_stream_open_mpeg)(path, mode);
    if (g_channel_flags[i] != 0) return 1;
    const char* err = sound_error_text_current_4f4040();
    path = music_path_4f4260(i);
    bt_fatal(reinterpret_cast<const char*>(0x586d50), path, err);
    return 0;
}
RE_HOOK(0x4f50f0, sound_stream_open_4f50f0, "a1 34 af 5b 00 56 85 c0");

// Setzt Bit 0x800000 in +0x18 des Objekts zu a2 (sonst des Objekts aus Nachricht 0x71d), sendet eine Reihe Nachrichten
// an 5b7ec4/5b7ecc und merkt a3 in 0x5b8698. Rückgabe: Ergebnis der letzten Nachricht (0x62d).
// FUNCTION: STTA 0x4f3840
int __cdecl units_flag_800000_dispatch_4f3840(int, int a2, int a3) {
    const int h_ecc = global_5b7ecc_get();
    const int h_ec4 = global_5b7ec4_get();
    send_1213_to_5b7ffc_52cf50(1, 0x3f000000);
    g_5b86a0 = 1;
    uint8_t* o = static_cast<uint8_t*>(send_11a_49ad60(a2));
    if (!o) o = static_cast<uint8_t*>(send_11a_49ad60(input_dispatch(global_5b7f08_get(), 0x71d, 0, 0)));
    units_collect_21c_4f1740();
    input_dispatch(h_ec4, 0x11e, 0, 0);
    at<uint32_t>(o, 0x18) |= 0x800000;
    const int r = input_dispatch(h_ecc, 0x63c, 0, 0);
    if (r && at(reinterpret_cast<void*>(r), 8) != at(o, 0x14)) {
        const int n = input_dispatch(global_5b7ec4_get(), 0x123, at(o, 0x14), 0);
        input_dispatch(h_ecc, 0x63b, n, 0);
    }
    input_dispatch(h_ecc, 0x62c, 0, 0);
    input_dispatch(global_5b7ecc_get(), 0x631, 7, 0);
    const int ret = input_dispatch(h_ecc, 0x62d, 0, 0);
    g_5b8698 = a3;
    return ret;
}
RE_HOOK(0x4f3840, units_flag_800000_dispatch_4f3840, "53 56 57 e8 e8 c7 ff ff");

// Aktualisiert die 3D-Attribute (Position mit negiertem x, Geschwindigkeit aus der Differenz zur letzten Position durch
// die Bilddauer) aller laufenden Samples (56 Einträge ab 0x5cdd60) relativ zu listener; beendet nicht mehr laufende.
// Das Ergebnis von sqrt_guarded im Original wird verworfen und ist hier weggelassen.
// FUNCTION: STTA 0x4f4df0
void __cdecl sound_3d_update_4f4df0(const float* listener) {
    if (g_sound_enabled == 0) return;
    for (int i = 0; i < 56; ++i) {
        uint8_t* e = sample_at(i);
        if (!(at<uint8_t>(e, 4) & 1)) continue;
        if (!fsound_is_playing(at(e, 0))) {
            sample_stop_4f4c70(i);
            continue;
        }
        const float vol = at<float>(e, 0x40);
        if (!(vol > g_volume_min || vol < g_volume_min)) continue;
        if (!listener) continue;
        const float px = at<float>(e, 0xc), py = at<float>(e, 0x10), pz = at<float>(e, 0x14);
        const float pos[3] = {-px, py, pz};
        float vel[3];
        float diff = static_cast<float>(static_cast<double>(px) - static_cast<double>(at<float>(e, 0x18)));
        vel[0] = static_cast<float>(-(static_cast<double>(diff) / static_cast<double>(frame_seconds_get())));
        diff = static_cast<float>(static_cast<double>(py) - static_cast<double>(at<float>(e, 0x1c)));
        vel[1] = static_cast<float>(static_cast<double>(diff) / static_cast<double>(frame_seconds_get()));
        diff = static_cast<float>(static_cast<double>(pz) - static_cast<double>(at<float>(e, 0x20)));
        vel[2] = static_cast<float>(static_cast<double>(diff) / static_cast<double>(frame_seconds_get()));
        fsound_3d_set_attributes(at(e, 0), pos, vel);
        at(e, 0x18) = at(e, 0xc);
        at(e, 0x1c) = at(e, 0x10);
        at(e, 0x20) = at(e, 0x14);
    }
}
RE_HOOK(0x4f4df0, sound_3d_update_4f4df0, "a1 34 af 5b 00 83 ec 18 85 c0");

// Zeichnet ein Rechteck mit Textur aus dem Objekt (a+0x2c)->8 (UV-Rahmen +0x4c..+0x58) über die Anzeige-Funktion +0xec.
// b liefert Anzeige (+0x50) und Verschiebung (+0x10/+0x14/+0x20/+0x24), c die Größe (+0xc/+0x10) und Textur (+0x30),
// x, y Versatz, z Tiefenwert (Bitmuster). Rückgabe wie EAX: Ergebnis des Zeichenaufrufs. Zwischenwerte in double.
// FUNCTION: STTA 0x4f9780
int __cdecl quad_draw_textured_4f9780(uint8_t* a, uint8_t* b, uint8_t* c, float x, float y, uint32_t z) {
    uint8_t* q = at<uint8_t*>(at<uint8_t*>(a, 0x2c), 8);
    const float ox = static_cast<float>(static_cast<double>(at<float>(b, 0x20)) +
                                        static_cast<double>(at<float>(b, 0x10)) + static_cast<double>(x));
    const double sum_y =
        static_cast<double>(at<float>(b, 0x24)) + static_cast<double>(at<float>(b, 0x14)) + static_cast<double>(y);
    const int w = at(c, 0xc);
    const int h = at(c, 0x10);
    const double wf = static_cast<float>(w);
    const double hf = static_cast<float>(h);
    const float x0 = static_cast<float>(static_cast<double>(w) + static_cast<double>(ox));
    const float y0 = static_cast<float>(static_cast<double>(h) + sum_y);
    const float y1 = static_cast<float>(sum_y + (hf + static_cast<double>(g_float_55c51c)));
    const float x2 = static_cast<float>((wf + static_cast<double>(g_float_55c688)) + static_cast<double>(ox));
    struct Vtx {
        uint32_t unused;
        int color;
        float x, y;
        uint32_t z;
        uint32_t u, v;
    };
    const uint32_t u0 = at<uint32_t>(q, 0x4c), v0 = at<uint32_t>(q, 0x50);
    const uint32_t u1 = at<uint32_t>(q, 0x54), v1 = at<uint32_t>(q, 0x58);
    const Vtx vt[4] = {
        {0, -1, x0, y0, z, u0, v0}, {0, -1, x0, y1, z, u0, v1}, {0, -1, x2, y1, z, u1, v1}, {0, -1, x2, y0, z, u1, v0}};
    uint8_t* disp = at<uint8_t*>(b, 0x50);
    typedef int(__cdecl * DrawFn)(void*, const void*, int, int, int);
    return at<DrawFn>(at<uint8_t*>(at<uint8_t*>(disp, 0x74), 8), 0xec)(disp, vt, 4, 1, at(c, 0x30));
}
RE_HOOK(0x4f9780, quad_draw_textured_4f9780, "83 ec 7c 8b 84 24 80 00 00 00");

// Zählt in der Tabelle ab 0x5b8620 (Schritt 0x14) den Wert (+8) der Zone (Knoten RZone, bei RWall die zugehörige) um
// +1 (add != 0) oder -1 und sendet bei passenden Flags (+0: Bit 2, dazu Bit 5 oder Bit 1 mit +0xc == 1) Meldungen
// für die Einheit unit (muss Bit 0x10000 in +0x18 haben, oder 0 sein).
// FUNCTION: STTA 0x4f2b10
void __cdecl rzone_table_update_4f2b10(uint8_t* node, uint8_t* unit, int add) {
    if (unit && !(at<uint32_t>(unit, 0x18) & 0x10000)) return;
    if (!node) return;
    void* zone = nullptr;
    int is_zone = 0;
    const char* name = reinterpret_cast<const char*>(node + 0x44);
    if (strcmpi_crt(name, reinterpret_cast<const char*>(0x56ddcc)) == 0) {
        zone = node;
        is_zone = 1;
    } else if (strcmpi_crt(name, reinterpret_cast<const char*>(0x56ed5c)) == 0) {
        list_foreach_others_48d950(g_node_5d20fc, node, reinterpret_cast<Cb4>(0x4f2c90), reinterpret_cast<int>(&zone));
    }
    if (!zone) return;
    for (int i = 0; i < g_table_count_5b8684; ++i) {
        uint8_t* e = table_entry(i);
        if (at(e, 4) != reinterpret_cast<int>(zone)) continue;
        at(e, 8) += add ? 1 : -1;
        const uint32_t fl = at<uint32_t>(e, 0);
        if (!(fl & 4) || is_zone != 1) continue;
        if (!((fl & 0x20) || ((fl & 2) && at(e, 0xc) == 1))) continue;
        if (add) at(e, 8) -= 1;
        const int r = input_dispatch(global_5b7ec4_get(), 0x11b, 0, 0);
        if (!r) continue;
        if (at(unit, 0x14) != at(reinterpret_cast<void*>(r), 8)) continue;
        const uint32_t fl2 = at<uint32_t>(e, 0);
        if (fl2 & 1) {
            unit_mark_and_copy_4f26e0(unit);
            continue;
        }
        if (fl2 & 0x80) continue;
        if (g_5b7ec8) input_dispatch(g_5b7ec8, 0x938, at(unit, 0x10), 0);
        message_queue_add_norc_5381f0(global_5b7ec4_get(), 0x114, reinterpret_cast<int>(unit), 0);
    }
}
RE_HOOK(0x4f2b10, rzone_table_update_4f2b10, "83 ec 08 53 55 8b 6c 24 18 33 db");

// Hängt einen Punkt an die Liste (Zähler +0xa8, höchstens 250 Einträge zu 0x14 Byte ab +0xac): x = v[0] * s, y = Höhe -
// v[1] * s (s in +0x1444, Höhe in +0x14e4), auf [0, +0x14e0] bzw. [0, +0x14e4] begrenzt, plus Versatz +0x14e8/+0x14ec;
// dazu c, d, e. Rückgabe 1.
// FUNCTION: STTA 0x4f7440
int __cdecl point_add_scaled_4f7440(uint8_t* p, const float* v, int c, int d, int e) {
    const int n = at(p, 0xa8);
    if (n >= 0xfa) return 1;
    uint8_t* en = p + 0xac + n * 0x14;
    at(en, 8) = c;
    const double s = at<float>(p, 0x1444);
    float x = static_cast<float>(static_cast<double>(v[0]) * s);
    float y = static_cast<float>(static_cast<double>(at<float>(p, 0x14e4)) - static_cast<double>(v[1]) * s);
    if (!(x >= g_volume_min)) x = 0.0f;
    if (x > at<float>(p, 0x14e0)) x = at<float>(p, 0x14e0);
    if (!(y >= g_volume_min)) y = 0.0f;
    if (y > at<float>(p, 0x14e4)) y = at<float>(p, 0x14e4);
    at<float>(en, 0) = static_cast<float>(static_cast<double>(at<float>(p, 0x14e8)) + static_cast<double>(x));
    at<float>(en, 4) = static_cast<float>(static_cast<double>(at<float>(p, 0x14ec)) + static_cast<double>(y));
    at(en, 0xc) = d;
    at(en, 0x10) = e;
    at(p, 0xa8) = n + 1;
    return 1;
}
RE_HOOK(0x4f7440, point_add_scaled_4f7440, "8b 4c 24 04 8b 81 a8 00 00 00");

// Wie 0x4f7440, aber nur für Punkte im Rechteck (+0x5c, +0x60) bis (+0x64, +0x68) (sonst 0); Liste ab +0x70, Zähler
// +0x6c. x = (v[0] - links) * s, y = (unten - v[1]) * s (s aus (+0x40)->0xe0 +0x1dac), begrenzt auf [0, 0x55c688] bzw.
// [0, 0x55c51c] (bei Überschreitung 160 bzw. 120), plus (0x587000 - 1) bzw. (0x587004 - 1).
// FUNCTION: STTA 0x4f7910
int __cdecl point_add_clipped_4f7910(uint8_t* p, const float* v, int c, int d, int e) {
    const int n = at(p, 0x6c);
    if (n >= 0xfa) return 1;
    if (!(v[0] >= at<float>(p, 0x5c))) return 0;
    if (v[0] > at<float>(p, 0x64)) return 0;
    if (!(v[1] >= at<float>(p, 0x60))) return 0;
    if (v[1] > at<float>(p, 0x68)) return 0;
    uint8_t* en = p + 0x70 + n * 0x14;
    at(en, 8) = c;
    const double s = at<float>(at<uint8_t*>(at<uint8_t*>(p, 0x40), 0xe0), 0x1dac);
    float x = static_cast<float>((static_cast<double>(v[0]) - static_cast<double>(at<float>(p, 0x5c))) * s);
    float y = static_cast<float>((static_cast<double>(at<float>(p, 0x68)) - static_cast<double>(v[1])) * s);
    if (!(x >= g_volume_min)) x = 0.0f;
    if (x > g_float_55c688) x = 160.0f;
    if (!(y >= g_volume_min)) y = 0.0f;
    if (y > g_float_55c51c) y = 120.0f;
    at<float>(en, 0) = static_cast<float>((static_cast<double>(g_float_587000) - static_cast<double>(g_float_one)) +
                                          static_cast<double>(x));
    at<float>(en, 4) = static_cast<float>((static_cast<double>(g_float_587004) - static_cast<double>(g_float_one)) +
                                          static_cast<double>(y));
    at(en, 0xc) = d;
    at(en, 0x10) = e;
    at(p, 0x6c) = n + 1;
    return 1;
}
RE_HOOK(0x4f7910, point_add_clipped_4f7910, "8b 4c 24 04 56 8b 71 6c");

// ---- Paket w11_11
namespace {
auto* const table_instance_new_5379f0 = re::orig<uint8_t* __cdecl(int, void*, int, int, int)>(0x5379f0);
auto* const tess_node_recycle_53e5b0 = re::orig<int __cdecl(uint8_t*)>(0x53e5b0);
auto* const global_5b82c8_get = re::orig<int __cdecl()>(0x4f0cc0);
auto* const input_dispatch_1718_530d00 = re::orig<int __cdecl(int)>(0x530d00);
auto* const input_dispatch_1715_if_1718_530cb0 = re::orig<int __cdecl(int)>(0x530cb0);
auto* const global_5b7e84_exchange = re::orig<int __cdecl(int)>(0x4f3a20);
auto* const engine_noop = re::orig<void __cdecl()>(0x53f5c0);
auto* const send_11b_49adc0 = re::orig<uint8_t* __cdecl()>(0x49adc0);
auto* const dispatch_113_49ade0 = re::orig<uint8_t* __cdecl(int*, int)>(0x49ade0);
auto* const last_not_minus1_of3_at48_4aea90 = re::orig<int __cdecl(int)>(0x4aea90);
auto* const add_slot_block_4b1470 = re::orig<int __cdecl(void*, float*)>(0x4b1470);
auto* const tree_call_by_name1c_field_ec_54ac20 =
    re::orig<int __cdecl(uint8_t*, const char*, void(__cdecl*)(void*, void*), void*)>(0x54ac20);

int (&g_5b86c8)[4] = re::global<int[4]>(0x5b86c8);
int& g_5b7bb0 = re::global<int>(0x5b7bb0);
int& g_5b7bac = re::global<int>(0x5b7bac);
int& g_5b7e88 = re::global<int>(0x5b7e88);

using Cb2 = void(__cdecl*)(void*, void*);
const char* str_at(uint32_t addr) {
    return reinterpret_cast<const char*>(addr);
}
}  // namespace

// Gibt die vier Knoten ab 0x5b86c8 frei (Slot auf 0) und setzt 0x5b7bb0 auf 0. Rückgabe wie EAX: letzter Slotwert bzw.
// Ergebnis.
// FUNCTION: STTA 0x4f0bf0
int __cdecl slots_5b86c8_recycle_4f0bf0() {
    int eax = 0;
    for (int* p = g_5b86c8; p < g_5b86c8 + 4; ++p) {
        eax = *p;
        if (eax != 0) {
            eax = tess_node_recycle_53e5b0(reinterpret_cast<uint8_t*>(eax));
            *p = 0;
        }
    }
    g_5b7bb0 = 0;
    return eax;
}
RE_HOOK(0x4f0bf0, slots_5b86c8_recycle_4f0bf0, "56 be c8 86 5b 00 8b 06 85 c0");

// Nachrichten 0x1718/0x1715 an global_5b82c8, Austausch von 0x5b7e84 gegen 0, Instanz 0x35 der Tabellenvorlage aus
// 5b7e88.
// FUNCTION: STTA 0x4f2100
uint8_t* __cdecl table_instance_new_35_4f2100(int a) {
    g_5b7bac = input_dispatch_1718_530d00(global_5b82c8_get());
    input_dispatch_1715_if_1718_530cb0(global_5b82c8_get());
    global_5b7e84_exchange(0);
    uint8_t* r = table_instance_new_5379f0(0x35, reinterpret_cast<void*>(g_5b7e88), 0, a, 0);
    engine_noop();
    return r;
}
RE_HOOK(0x4f2100, table_instance_new_35_4f2100, "e8 bb eb ff ff 50 e8 f5 eb 03 00");

// Gibt die bis zu +0x7f4 Knoten ab +0x7a0 (Schritt 0x14) aus global_5b7e90 frei. Rückgabe wie EAX: der Zähler +0x7f4.
// FUNCTION: STTA 0x4f2530
int __cdecl entries_7a0_recycle_4f2530() {
    uint8_t* b = global_5b7e90_addr();
    int i = 0;
    if (at(b, 0x7f4) > 0) {
        int* p = reinterpret_cast<int*>(b + 0x7a0);
        do {
            if (*p != 0) {
                tess_node_recycle_53e5b0(reinterpret_cast<uint8_t*>(*p));
                *p = 0;
            }
            ++i;
            p += 5;
        } while (i < at(b, 0x7f4));
    }
    return at(b, 0x7f4);
}
RE_HOOK(0x4f2530, entries_7a0_recycle_4f2530, "53 57 e8 b9 da ff ff 8b d8 33 ff");

// Tabelleneintrag mit der id suchen, Bit 2 der Flags löschen, die Knoten der Liste 0x5d20fc dazu durchgehen und, wenn
// kein Eintrag mehr aktiv ist, den Knoten +0x10 des Eintrags freigeben. Rückgabe wie EAX (ohne id undefiniert, hier 0).
// FUNCTION: STTA 0x4f2da0
int __cdecl table_entry_deactivate_4f2da0(int id) {
    if (id == 0) return 0;
    const int n = g_table_count_5b8684;
    int i = 0;
    if (n <= 0) return 0;
    while (at(table_entry(i), 4) != id) {
        ++i;
        if (i >= n) return i;
    }
    uint8_t* e = table_entry(i);
    at(e, 0) = at(e, 0) & ~4;
    list_foreach_others_48d950(g_node_5d20fc, reinterpret_cast<void*>(id),
                               reinterpret_cast<Cb4>(rwall_foreach_others_4d4c70_4f2e20), 0);
    int r = static_cast<int>(table_active_flag2_4f33b0());
    if (r != 0) return r;
    int node = at(table_entry(i), 0x10);
    if (node == 0) return 0;
    return tess_node_recycle_53e5b0(reinterpret_cast<uint8_t*>(node));
}
RE_HOOK(0x4f2da0, table_entry_deactivate_4f2da0, "56 57 8b 7c 24 0c 85 ff 74 66");

// Legt für die Einträge 0x24 bis 0x38 (Zeiger ab +0x1f4 von obj+0x94) je ein Objekt an ("MISSCONT: Creating Unit"),
// schickt die Slotblöcke und Nachrichten 0x233/0x23c/0x240 und meldet es mit 0x11f. Rückgabe: Feld obj+0x94.
// FUNCTION: STTA 0x4f00e0
int __cdecl misscont_create_units_4f00e0(uint8_t* obj) {
    const int mc = at(obj, 0x94);
    uint8_t* a = send_11b_49adc0();
    input_dispatch(global_5b7ec4_get(), 0x11e, 0, 0);
    int s[16] = {};
    s[1] = at(a, 8);
    s[8] = reinterpret_cast<int>(a + 0xc);
    s[10] = 1;
    s[12] = 0x3f800000;
    int* slot = reinterpret_cast<int*>(mc + 0x1f4);
    for (int ebx = 0x24; ebx < 0x39; ++ebx, ++slot) {
        void* const u = reinterpret_cast<void*>(*slot);
        if (u == nullptr) continue;
        s[0] = last_not_minus1_of3_at48_4aea90(*slot);
        bt_log(str_at(0x5854a0), ebx, *slot, at(u, 0x40));
        uint8_t* o = dispatch_113_49ade0(s, 0);
        float buf[7];
        add_slot_block_4b1470(u, buf);
        input_dispatch(at(o, 0xcc), 0x233, reinterpret_cast<int>(buf), 0);
        if (at(u, 0x88) != -1) input_dispatch(at(o, 0xcc), 0x23c, at(u, 0x88), 0);
        if (at(u, 0x8c) != -1) input_dispatch(at(o, 0xcc), 0x23c, at(u, 0x8c), 0);
        if (at(u, 0x90) != -1) input_dispatch(at(o, 0xcc), 0x240, at(u, 0x90), 0);
        if (at(u, 0x94) != -1) input_dispatch(at(o, 0xcc), 0x240, at(u, 0x94), 0);
        at(reinterpret_cast<void*>(*slot), 0x40) = at(o, 0x10);
        input_dispatch(global_5b7ec4_get(), 0x11f, reinterpret_cast<int>(o), at(o, 0x14));
    }
    return mc;
}
RE_HOOK(0x4f00e0, misscont_create_units_4f00e0, "83 ec 5c 8b 44 24 60 53 55 56");

// Lädt die drei Blitz-Sprites (LIGHTING1 bis 3) über den Grafiktreiber und legt je einen Eintrag (0x670) in der Liste
// 0x869d20 an, abgelegt in +0 / +4 / +8 des Objekts. Rückgabe: der letzte Eintrag.
// FUNCTION: STTA 0x4fbaf0
void* __cdecl lighting_sprites_load_4fbaf0(void* self) {
    at<float>(self, 0x10) = 1.5707964f;
    at(self, 0xc) = 0;
    at(self, 0x30) = 0;
    static const uint32_t names[3] = {0x587348, 0x587328, 0x587308};
    void* p = self;
    void* r = nullptr;
    for (int k = 0; k < 3; ++k) {
        uint8_t* inner = at<uint8_t*>(at<uint8_t*>(display_get(), 0x74), 8);
        auto load = at<int(__cdecl*)(uint8_t*, const char*, void**, int)>(inner, 0x7c);
        load(display_get(), str_at(names[k]), &p, 1);
        const int one[2] = {0x3f800000, 0x3f800000};
        const int zero[2] = {0, 0};
        r = list_869d20_add_entry_539020(reinterpret_cast<int>(p), 0x670, zero, one, one, one, 0x3f800000);
        at<void*>(self, k * 4) = r;
    }
    return r;
}
RE_HOOK(0x4fbaf0, lighting_sprites_load_4fbaf0, "83 ec 20 56 8b 74 24 28 33 c0");

// Hängt an die Objekte TelePort_Gate, Twin50_Base, Twin80_Base, GeoThermalGenerator, Target_Red/Green/Blue und
// WindMillShaft die Rückruffunktionen 0x4f0d40 (WindMillShaft: 0x4f0cf0) mit {id, 1, Objekt} als Argument. Rückgabe:
// Ergebnis des letzten Aufrufs.
// FUNCTION: STTA 0x4f0df0
int __cdecl mission_object_callbacks_register_4f0df0() {
    int l[3];
    const Cb2 cb = reinterpret_cast<Cb2>(0x4f0d40);
    l[1] = 1;
    l[2] = input_dispatch(global_5b7ec4_get(), 0x124, reinterpret_cast<int>(str_at(0x56107c)), 0);
    l[0] = 0x3f;
    tree_call_by_name1c_field_ec_54ac20(reinterpret_cast<uint8_t*>(global_5b7f14_get()), str_at(0x565b74), cb, l);
    l[1] = 1;
    l[0] = 0xc6;
    l[2] = reinterpret_cast<int>(send_11b_49adc0());
    tree_call_by_name1c_field_ec_54ac20(reinterpret_cast<uint8_t*>(global_5b7f14_get()), str_at(0x5855d4), cb, l);
    l[1] = 1;
    l[0] = 0xc7;
    l[2] = reinterpret_cast<int>(send_11b_49adc0());
    tree_call_by_name1c_field_ec_54ac20(reinterpret_cast<uint8_t*>(global_5b7f14_get()), str_at(0x5855c8), cb, l);
    l[0] = 0x47;
    tree_call_by_name1c_field_ec_54ac20(reinterpret_cast<uint8_t*>(global_5b7f14_get()), str_at(0x5855b4), cb, l);
    static const struct {
        int id;
        uint32_t name;
    } targets[3] = {{0x2c, 0x5855a8}, {0x2b, 0x585598}, {0x2a, 0x58558c}};
    for (const auto& t : targets) {
        l[1] = 1;
        l[2] = input_dispatch(global_5b7ec4_get(), 0x124, reinterpret_cast<int>(str_at(0x56107c)), 0);
        l[0] = t.id;
        tree_call_by_name1c_field_ec_54ac20(reinterpret_cast<uint8_t*>(global_5b7f14_get()), str_at(t.name), cb, l);
    }
    return tree_call_by_name1c_field_ec_54ac20(reinterpret_cast<uint8_t*>(global_5b7f14_get()), str_at(0x58557c),
                                               reinterpret_cast<Cb2>(0x4f0cf0), nullptr);
}
RE_HOOK(0x4f0df0, mission_object_callbacks_register_4f0df0, "83 ec 0c 56 6a 00 be 01 00 00 00");

// Vier Eckpunkte um (arg3, arg4) + Objektposition, gedreht um arg7 (sin/cos), als Polygon (4 Punkte, 1, Feld +0x30) an
// die Zeichenfunktion +0xec des Grafiktreibers von obj1+0x50. Wörtlich nachgebildet (x87 mit Zwischenwerten in ST).
// FUNCTION: STTA 0x4f98e0
__declspec(naked) void __cdecl rotated_quad_draw_4f98e0(int, int, float, float, int, int, float) {
    __asm {
        sub esp, 0x84
        push esi
        mov esi, [esp + 0x8c]
        push edi
        mov edi, [esp + 0xa8]
        fld dword ptr [esi + 0x20]
        fadd dword ptr [esi + 0x10]
        push edi
        fadd dword ptr [esp + 0x9c]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esi + 0x24]
        fadd dword ptr [esi + 0x14]
        fadd dword ptr [esp + 0xa0]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0xa0]
        mov eax, fpu_sin
        call eax
        fstp dword ptr [esp + 0xc]
        push edi
        mov eax, fpu_cos
        call eax
        mov eax, [esp + 0x9c]
        fild dword ptr [eax + 0x14]
        mov ecx, [eax + 0x20]
        mov edx, [eax + 0x24]
        mov [esp + 0x38], ecx
        mov ecx, [esp + 0xa8]
        fmul dword ptr ds:[0x55c308]
        fild dword ptr [eax + 0x18]
        mov [esp + 0x3c], edx
        mov edx, [eax + 0x20]
        mov [esp + 0x34], ecx
        mov ecx, [esp + 0xac]
        fmul dword ptr ds:[0x55c308]
        mov [esp + 0x54], edx
        mov edx, [esp + 0xa8]
        mov [esp + 0x28], ecx
        mov [esp + 0x50], edx
        mov [esp + 0x44], ecx
        fstp dword ptr [esp + 0x14]
        fld st(0)
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x18]
        fmul st(0), st(1)
        fstp dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0xa0]
        fsub dword ptr [esp + 0x10]
        fst dword ptr [esp + 0x14]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0xa4]
        fsub dword ptr [esp + 0x20]
        fst dword ptr [esp + 0x1c]
        fsub st(0), st(1)
        fstp dword ptr [esp + 0x30]
        fld dword ptr [eax + 0x2c]
        fadd dword ptr [eax + 0x24]
        fst dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x14]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x1c]
        fadd st(0), st(2)
        fstp dword ptr [esp + 0x4c]
        fld dword ptr [eax + 0x28]
        fadd dword ptr [eax + 0x20]
        fst dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x70]
        fstp dword ptr [esp + 0x74]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0xa0]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x64]
        fld st(0)
        fadd dword ptr [esp + 0x20]
        mov esi, [esi + 0x50]
        mov [esp + 0x6c], edx
        mov edx, [esp + 0x1c]
        mov [esp + 0x60], ecx
        fadd dword ptr [esp + 0xa4]
        mov [esp + 0x8c], edx
        mov edx, [eax + 0x24]
        mov eax, [eax + 0x30]
        mov [esp + 0x90], edx
        fstp dword ptr [esp + 0x68]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x18]
        mov edx, [esp + 0xa8]
        mov [esp + 0x7c], ecx
        mov [esp + 0x88], edx
        push eax
        fadd dword ptr [esp + 0xa4]
        push 1
        push 4
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [esp + 0xb0]
        fsub st(0), st(1)
        fstp dword ptr [esp + 0x90]
        mov ecx, [esi + 0x74]
        fstp st(0)
        mov edx, [ecx + 8]
        lea ecx, [esp + 0x30]
        push ecx
        push esi
        call dword ptr [edx + 0xec]
        add esp, 0x1c
        pop edi
        pop esi
        add esp, 0x84
        ret
    }
}
RE_HOOK(0x4f98e0, rotated_quad_draw_4f98e0, "81 ec 84 00 00 00 56");

// ---- Paket w13_8
namespace {
auto* const global_5b7ff4_get = re::orig<int __cdecl()>(0x4f0370);
auto* const grid_visit_cells_4a6e40 =
    re::orig<int __cdecl(int(__cdecl*)(int, int, int), int, void*, int, const float*, float, uint32_t, uint32_t)>(
        0x4a6e40);
auto* const set_input_locked_52cfe0 = re::orig<int __cdecl(int)>(0x52cfe0);
auto* const global_5b7e88_get = re::orig<int __cdecl()>(0x4effd0);
auto* const world_icon_add_4948e0 = re::orig<int __cdecl(uint32_t, const int*, const int*, const int*, int)>(0x4948e0);
auto* const owner_flag28_bit8_4aded0 = re::orig<int __cdecl(int)>(0x4aded0);
auto* const owner_flag28_bit7_4adea0 = re::orig<int __cdecl(int)>(0x4adea0);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);

// FMOD-Importe (Zeiger in der Importtabelle)
auto& fsound_stream_play_attrib = re::global<int(__stdcall*)(int, int, int, int, int, int, int)>(0x55c284);
auto& fsound_set_volume = re::global<signed char(__stdcall*)(int, int)>(0x55c288);
auto& fsound_3d_listener_set_attributes =
    re::global<int(__stdcall*)(const float*, const float*, float, float, float, float, float, float)>(0x55c294);
auto& fsound_3d_update = re::global<int(__stdcall*)()>(0x55c260);

const float& g_float_55c4ac = re::global<const float>(0x55c4ac);
const float& g_float_55c47c = re::global<const float>(0x55c47c);
const float& g_float_55c418 = re::global<const float>(0x55c418);
const float& g_volume_scale = re::global<const float>(0x55c314);
float& g_volume_channels = re::global<float>(0x5b9f64);

uint32_t& g_5b859c = re::global<uint32_t>(0x5b859c);
int& g_5b85a0 = re::global<int>(0x5b85a0);
int*& g_5b85ac = re::global<int*>(0x5b85ac);
uint32_t& g_5b85b0 = re::global<uint32_t>(0x5b85b0);
float (&g_5b85b4)[7] = re::global<float[7]>(0x5b85b4);
float (&g_5b85d0)[3] = re::global<float[3]>(0x5b85d0);
float (&g_5b85ec)[3] = re::global<float[3]>(0x5b85ec);
float& g_5b85f8 = re::global<float>(0x5b85f8);
int& g_5b85fc = re::global<int>(0x5b85fc);
float& g_5b8600 = re::global<float>(0x5b8600);
}  // namespace

// Beendet die Kamerasteuerung ("MC: Camera Control End"): Nachrichten 0x636 und 0x640 an global_5b7ecc, Eingabesperre
// an, Nachricht 1213 (0, 0.5) und Bit 0 in 0x5b859c löschen. Rückgabe: neuer Wert von 0x5b859c.
// FUNCTION: STTA 0x4f1bc0
int __cdecl camera_control_end_4f1bc0() {
    bt_log(reinterpret_cast<const char*>(0x585720));
    input_dispatch(global_5b7ecc_get(), 0x636, 0, 0);
    input_dispatch(global_5b7ecc_get(), 0x640, 0, 0);
    set_input_locked_52cfe0(1);
    send_1213_to_5b7ffc_52cf50(0, 0x3f000000);
    g_5b859c &= 0xfffffffe;
    return static_cast<int>(g_5b859c);
}
RE_HOOK(0x4f1bc0, camera_control_end_4f1bc0, "68 20 57 58 00 e8 36 02 04 00");

// Bit 0 in 0x5b859c setzen, 0x5b85fc löschen, Eingabesperre aus, Nachricht 1213 (1, 0.5). Bei Bit 1: Nachricht 0x11e
// und je Id der Liste (0x5b85ac, Anzahl 0x5b85b0) 0x11f an global_5b7ec4, dann 0x636, 0x62d, 0x62c (und bei Bit 5
// 0x631) an global_5b7ecc. Bei Bit 2: Vektor 0x5b85ec = 0x5b85d0 - 0x5b85b4 normieren (Länge 0x5b85f8), Bit 3 setzen,
// wenn Länge und 0x5b8600 über 0 liegen, sonst löschen; das Objekt global_5b7f18 bekommt Nachricht 0x636 (1) und die 7
// Wörter ab 0x5b85b4 in +0x18 bis +0x30. Rückgabe im Original ohne Bedeutung.
// FUNCTION: STTA 0x4f19e0
void __cdecl camera_control_flag1_set_4f19e0() {
    g_5b859c |= 1;
    g_5b85fc = 0;
    set_input_locked_52cfe0(0);
    send_1213_to_5b7ffc_52cf50(1, 0x3f000000);
    if (g_5b859c & 2) {
        input_dispatch(global_5b7ec4_get(), 0x11e, 0, 0);
        for (uint32_t i = 0; i < g_5b85b0; ++i) {
            void* obj = send_11a_49ad60(g_5b85ac[i]);
            if (obj) input_dispatch(global_5b7ec4_get(), 0x11f, reinterpret_cast<int>(obj), 0);
        }
        const int h = global_5b7ecc_get();
        if (!h) return;
        input_dispatch(h, 0x636, 0, 0);
        input_dispatch(h, 0x62d, 0, 0);
        input_dispatch(h, 0x62c, 0, 0);
        if (g_5b859c & 0x20) input_dispatch(h, 0x631, g_5b85a0, 0);
        return;
    }
    if (!(g_5b859c & 4)) return;
    for (int i = 0; i < 3; ++i)
        g_5b85ec[i] = static_cast<float>(static_cast<double>(g_5b85d0[i]) - static_cast<double>(g_5b85b4[i]));
    const double len = vec3_normalize_53ca50(g_5b85ec);
    g_5b85f8 = static_cast<float>(len);
    if (len > static_cast<double>(g_volume_min) && g_5b8600 > g_volume_min)
        g_5b859c |= 8;
    else
        g_5b859c &= 0xfffffff7;
    uint8_t* o = reinterpret_cast<uint8_t*>(global_5b7f18_get());
    if (!o) return;
    input_dispatch(global_5b7ecc_get(), 0x636, 1, 0);
    memcpy(o + 0x18, &g_5b85b4[0], 28);
}
RE_HOOK(0x4f19e0, camera_control_flag1_set_4f19e0, "56 8b 35 9c 85 5b 00 83 ce 01");

// Rasterabfrage um pos mit Radius (Maske want/skip) mit dem Rückruf 0x4f1680 und einem Ergebnisblock {0, a5, pos,
// Radius^2}; Rückgabe: erstes Wort des Blocks nach dem Durchlauf.
// FUNCTION: STTA 0x4f1610
int __cdecl grid_visit_collect_4f1610(const float* pos, float radius, uint32_t want, uint32_t skip, int a5) {
    int s[6];
    s[0] = 0;
    s[1] = a5;
    memcpy(&s[2], pos, 12);
    const float r2 = static_cast<float>(static_cast<double>(radius) * static_cast<double>(radius));
    memcpy(&s[5], &r2, 4);
    grid_visit_cells_4a6e40(reinterpret_cast<int(__cdecl*)(int, int, int)>(0x4f1680), reinterpret_cast<int>(s),
                            reinterpret_cast<void*>(global_5b7ff4_get()), 0, pos, radius, want, skip);
    return s[0];
}
RE_HOOK(0x4f1610, grid_visit_collect_4f1610, "83 ec 18 8b 44 24 2c 8b 54 24 28");

// Für alle Einträge der Liste ab +0x34 mit Bit 0x20 in +0x20: Punkt (Eintrag +0x10, oder bei gesetztem +0xc das
// Ergebnis von send_11a(+0xc) + 0x20) mit +0x1c, +0x20, +0x24 an point_add_clipped_4f7910. Rückgabe 0.
// FUNCTION: STTA 0x4f7c10
int __cdecl list_points_add_clipped_4f7c10(uint8_t* p) {
    uint8_t* const list = p + 0x34;
    for (uint8_t* n = list_first(list); n; n = list_next(list, n)) {
        if (!(at<uint32_t>(n, 0x20) & 0x20)) continue;
        const float* v = reinterpret_cast<const float*>(n + 0x10);
        if (at(n, 0xc)) {
            uint8_t* o = static_cast<uint8_t*>(send_11a_49ad60(at(n, 0xc)));
            if (o) v = reinterpret_cast<const float*>(o + 0x20);
        }
        point_add_clipped_4f7910(p, v, at(n, 0x1c), at(n, 0x20), at(n, 0x24));
    }
    return 0;
}
RE_HOOK(0x4f7c10, list_points_add_clipped_4f7c10, "53 56 57 8b 7c 24 10 8d 5f 34");

// Wie list_points_add_clipped_4f7c10, aber mit point_add_scaled_4f7440 und der Liste aus
// get_list_head_if_flag800_4f9d60. Rückgabe 0.
// FUNCTION: STTA 0x4f75c0
int __cdecl list_points_add_scaled_4f75c0(uint8_t* p) {
    int list = 0;
    if (!get_list_head_if_flag800_4f9d60(&list)) return 0;
    void* const l = reinterpret_cast<void*>(list);
    for (uint8_t* n = list_first(l); n; n = list_next(l, n)) {
        if (!(at<uint32_t>(n, 0x20) & 0x20)) continue;
        const float* v = reinterpret_cast<const float*>(n + 0x10);
        if (at(n, 0xc)) {
            uint8_t* o = static_cast<uint8_t*>(send_11a_49ad60(at(n, 0xc)));
            if (o) v = reinterpret_cast<const float*>(o + 0x20);
        }
        point_add_scaled_4f7440(p, v, at(n, 0x1c), at(n, 0x20), at(n, 0x24));
    }
    return 0;
}
RE_HOOK(0x4f75c0, list_points_add_scaled_4f75c0, "51 8d 44 24 00 56 50");

// Setzt Zähler +0x6c und +0x13f8 zurück, schickt Nachricht 0x638 (p + 0x13fc) an global_5b7ecc und legt für die 3
// Einträge (Schritt 0x24 ab +0x13fc) mit gesetztem Wort +0x1418 (und bei Bit 3 in +0x149c auch gesetztem Wort +0x141c +
// i*0x24) Punkte an; bricht bei 250 Punkten ab. Rückgabe wie EAX im Original (letzter Zwischenwert).
// FUNCTION: STTA 0x4f7b80
int __cdecl slots_points_add_clipped_4f7b80(uint8_t* p) {
    at(p, 0x13f8) = 0;
    at(p, 0x6c) = 0;
    if (!global_5b7ecc_get()) return 0;
    int r = input_dispatch(global_5b7ecc_get(), 0x638, reinterpret_cast<int>(p + 0x13fc), 0);
    uint8_t* e = p + 0x141c;
    for (int i = 0; i < 3; ++i, e += 0x24) {
        if (at(p, 0x6c) >= 0xfa) return r;
        r = at(e, -4);
        if (r != 0 && (!(at<uint8_t>(p, 0x149c) & 8) || at(e, 0) != 0))
            r = point_add_clipped_4f7910(p, reinterpret_cast<const float*>(e - 0x20), 6, 0, -1);
    }
    at(p, 0x13f8) = at(p, 0x6c);
    return r;
}
RE_HOOK(0x4f7b80, slots_points_add_clipped_4f7b80, "55 56 57 8b 7c 24 10");

// Wie slots_points_add_clipped_4f7b80 mit point_add_scaled_4f7440 und den Feldern +0x1460, +0xa8, +0x1464, +0x1484 und
// Bit 1 in +0x1434.
// FUNCTION: STTA 0x4f7670
int __cdecl slots_points_add_scaled_4f7670(uint8_t* p) {
    at(p, 0x1460) = 0;
    at(p, 0xa8) = 0;
    if (!global_5b7ecc_get()) return 0;
    int r = input_dispatch(global_5b7ecc_get(), 0x638, reinterpret_cast<int>(p + 0x1464), 0);
    uint8_t* e = p + 0x1484;
    for (int i = 0; i < 3; ++i, e += 0x24) {
        if (at(p, 0xa8) >= 0xfa) return r;
        r = at(e, -4);
        if (r != 0 && (!(at<uint8_t>(p, 0x1434) & 2) || at(e, 0) != 0))
            r = point_add_scaled_4f7440(p, reinterpret_cast<const float*>(e - 0x20), 6, 0, -1);
    }
    at(p, 0x1460) = at(p, 0xa8);
    return r;
}
RE_HOOK(0x4f7670, slots_points_add_scaled_4f7670, "55 56 57 8b 7c 24 10");

// Eintrag mit der Id id in der Tabelle ab 0x5b8620: Bit 2 in den Flags setzen. War Bit 0 gesetzt:
// list_entry_add_flags_400 (id + 0x10), owner_flag28_bit8 und bit7 (0). Ohne Bit 1: Nachricht 0x933 (id) an
// global_5b7e88, sonst world_icon_add. Rückgabe wie EAX: Ergebnis des letzten Aufrufs, bei nicht gefundenem Eintrag die
// Anzahl, bei Anzahl <= 0 sowie id 0: 0.
// FUNCTION: STTA 0x4f2d00
int __cdecl table_entry_flag4_set_4f2d00(uint8_t* id) {
    if (!id) return 0;
    const int cnt = g_table_count_5b8684;
    if (cnt <= 0) return 0;
    const int idx = table_find(reinterpret_cast<int>(id));
    if (idx >= cnt) return cnt;
    uint8_t* e = table_entry(idx);
    at<uint32_t>(e, 0) |= 4;
    if (at<uint8_t>(e, 0) & 1) {
        list_entry_add_flags_400_4f78f0(reinterpret_cast<int*>(id + 0x10));
        owner_flag28_bit8_4aded0(0);
        owner_flag28_bit7_4adea0(0);
    }
    if (!(at<uint8_t>(e, 0) & 2)) return input_dispatch(global_5b7e88_get(), 0x933, reinterpret_cast<int>(id), 0);
    return world_icon_add_4948e0(0, nullptr, nullptr, reinterpret_cast<const int*>(id + 0x10), 1);
}
RE_HOOK(0x4f2d00, table_entry_flag4_set_4f2d00, "56 57 8b 7c 24 0c 85 ff");

// Zufallswerte für die Felder ab +0x414: Winkel +0x424 (rand * 0x55c4ac * 0x55c47c) mit Kosinus +0x414 und Sinus
// +0x418, +0x41c = 0, Wert +0x420 zufällig zwischen +0x13c und +0x140, Modi +0x428 und +0x42c je rand % 3. Rückgabe:
// letzte rand / 3 (EAX nach IDIV). Rechnung in double, das Original rechnet im x87-Register.
// FUNCTION: STTA 0x4f1000
int __cdecl random_angle_init_4f1000(void* p) {
    const float a = static_cast<float>(static_cast<double>(crt_rand_54e0bf()) * static_cast<double>(g_float_55c4ac) *
                                       static_cast<double>(g_float_55c47c));
    at<float>(p, 0x424) = a;
    at<float>(p, 0x414) = fpu_cos(a);
    at<float>(p, 0x418) = fpu_sin(at<float>(p, 0x424));
    at(p, 0x41c) = 0;
    const double t = static_cast<double>(crt_rand_54e0bf()) * static_cast<double>(g_float_55c4ac);
    at<float>(p, 0x420) =
        static_cast<float>(((static_cast<double>(at<float>(p, 0x140)) - static_cast<double>(at<float>(p, 0x13c))) * t) +
                           static_cast<double>(at<float>(p, 0x13c)));
    at(p, 0x428) = crt_rand_54e0bf() % 3;
    const int r = crt_rand_54e0bf();
    at(p, 0x42c) = r % 3;
    return r / 3;
}
RE_HOOK(0x4f1000, random_angle_init_4f1000, "51 56 e8 b8 d0 05 00 89 44 24 04");

// Fortschreibung der Felder von random_angle_init_4f1000: Winkel +0x424 und Wert +0x420 ändern sich je nach Modus
// (+0x428 / +0x42c: 0 plus, 1 minus, 2 plus mit Abzug) um Bilddauer * Zufallsrate; die Modi werden mit
// Wahrscheinlichkeit ~dt neu gewürfelt. Winkel in [0, 0x55c47c] gehalten, Wert in [+0x13c, +0x140]; Kosinus und Sinus
// neu. Rechnung in double.
// FUNCTION: STTA 0x4f10b0
void __cdecl random_angle_update_4f10b0(void* p) {
    float& ang = at<float>(p, 0x424);
    float& val = at<float>(p, 0x420);
    const double c4ac = g_float_55c4ac;
    const double x7 = x7_const_55c308;
    const float f1 = static_cast<float>(static_cast<double>(crt_rand_54e0bf()) * c4ac * x7);
    const float f2 = static_cast<float>(static_cast<double>(crt_rand_54e0bf()) * c4ac);
    const float f3 = static_cast<float>(static_cast<double>(crt_rand_54e0bf()) * c4ac);
    if (static_cast<double>(frame_seconds_avg()) * x7 > static_cast<double>(f3)) at(p, 0x428) = crt_rand_54e0bf() % 3;
    switch (at(p, 0x428)) {
        case 0:
            ang = static_cast<float>(static_cast<double>(frame_seconds_avg()) * static_cast<double>(f1) +
                                     static_cast<double>(ang));
            break;
        case 1:
            ang = static_cast<float>(static_cast<double>(ang) -
                                     static_cast<double>(frame_seconds_avg()) * static_cast<double>(f1));
            break;
        case 2:
            ang = static_cast<float>((static_cast<double>(f1) - static_cast<double>(g_float_55c418)) *
                                         static_cast<double>(frame_seconds_avg()) +
                                     static_cast<double>(ang));
            break;
        default:
            break;
    }
    if (ang > g_float_55c47c) ang = static_cast<float>(static_cast<double>(ang) - static_cast<double>(g_float_55c47c));
    if (!(ang >= g_volume_min))
        ang = static_cast<float>(static_cast<double>(ang) + static_cast<double>(g_float_55c47c));
    at<float>(p, 0x414) = fpu_cos(ang);
    at<float>(p, 0x418) = fpu_sin(ang);
    const float f4 = static_cast<float>(static_cast<double>(crt_rand_54e0bf()) * c4ac);
    if (frame_seconds_avg() > f4) at(p, 0x42c) = crt_rand_54e0bf() % 3;
    switch (at(p, 0x42c)) {
        case 0:
            val = static_cast<float>(static_cast<double>(frame_seconds_avg()) * static_cast<double>(f2) +
                                     static_cast<double>(val));
            break;
        case 1:
            val = static_cast<float>(static_cast<double>(val) -
                                     static_cast<double>(frame_seconds_avg()) * static_cast<double>(f2));
            break;
        case 2:
            val = static_cast<float>((static_cast<double>(f2) - x7) * static_cast<double>(frame_seconds_avg()) +
                                     static_cast<double>(val));
            break;
        default:
            break;
    }
    if (val > at<float>(p, 0x140)) at<uint32_t>(p, 0x420) = at<uint32_t>(p, 0x140);
    if (!(val >= at<float>(p, 0x13c))) at<uint32_t>(p, 0x420) = at<uint32_t>(p, 0x13c);
}
RE_HOOK(0x4f10b0, random_angle_update_4f10b0, "83 ec 0c 56 e8 06 d0 05 00");

// Startet Musikstrom i (nur bei eingeschaltetem Ton): alten schließen, öffnen, mit FSOUND_Stream_PlayAttrib abspielen
// (Flags aus g_channel_flags, Lautstärke (int)(Wert +0x59e228+i*0x20 * g_volume_channels)) und Lautstärke
// g_volume_channels * 255 setzen. Rückgabe 1, bei i < 0, Öffnen fehlgeschlagen oder Abspielfehler (bt_fatal) 0.
// FUNCTION: STTA 0x4f5260
int __cdecl sound_stream_play_4f5260(int i) {
    if (g_sound_enabled == 0) return 1;
    if (i < 0) return 0;
    sound_stream_close_4f51e0(i);
    if (!sound_stream_open_4f50f0(i)) return 0;
    const int base_vol = re::global<int>(0x59e228 + i * 0x20);
    const int vol = static_cast<int>(static_cast<double>(base_vol) * static_cast<double>(g_volume_channels));
    const int ch = fsound_stream_play_attrib(-1, g_channel_flags[i], -1, vol, -1, 0, 0);
    g_channels[i] = ch;
    if (ch == -1) {
        const char* err = sound_error_text_current_4f4040();
        const char* path = music_path_4f4260(i);
        bt_fatal(reinterpret_cast<const char*>(0x586da8), path, err);
        return 0;
    }
    fsound_set_volume(ch,
                      static_cast<int>(static_cast<double>(g_volume_channels) * static_cast<double>(g_volume_scale)));
    return 1;
}
RE_HOOK(0x4f5260, sound_stream_play_4f5260, "a1 34 af 5b 00 56 85 c0 57");

// Setzt den Listener (3D-Ton) aus der Matrix m: Blickrichtung (0,0,-1) und Oben (0,1,0) durch die Matrix, x negiert,
// Position aus m + 0x30 (x negiert). state[0] == 1: state[0] = 0 und state[1..3] = Position. sound_3d_update_4f4df0 mit
// der Position, state[1..3] = Position; bei flag == 1 FSOUND_3D_Listener_SetAttributes (Geschwindigkeit 0) und
// FSOUND_3D_Update. Die im Original berechnete Geschwindigkeit wird vor dem Aufruf überschrieben und fehlt hier.
// Rückgabe wie EAX.
// FUNCTION: STTA 0x4f4f60
int __cdecl sound_listener_update_4f4f60(int* state, const float* m, int flag) {
    if (g_sound_enabled == 0) return 0;
    float fwd[3] = {0.0f, 0.0f, -1.0f};
    float up[3] = {0.0f, 1.0f, 0.0f};
    matrix_transform_vec3_53c7d0(m, fwd, fwd);
    matrix_transform_vec3_53c7d0(m, up, up);
    fwd[0] = -fwd[0];
    up[0] = -up[0];
    const float pos_src[3] = {m[12], m[13], m[14]};
    const float pos[3] = {-pos_src[0], pos_src[1], pos_src[2]};
    if (state[0] == 1) {
        state[0] = 0;
        memcpy(&state[1], pos_src, 12);
    }
    const float vel[3] = {0.0f, 0.0f, 0.0f};
    sound_3d_update_4f4df0(pos_src);
    memcpy(&state[1], pos_src, 12);
    if (flag != 1) return flag;
    fsound_3d_listener_set_attributes(pos, vel, fwd[0], fwd[1], fwd[2], up[0], up[1], up[2]);
    return fsound_3d_update();
}
RE_HOOK(0x4f4f60, sound_listener_update_4f4f60, "a1 34 af 5b 00 83 ec 3c 85 c0");

// Für den Eintrag n (Flags +0x18, Maske +0x40 gegen p+0x1468, Bit 2 in p+0x149c): wählt je nach Flags (0x10000, 0x4000,
// 0xc0, +0x84 > 0, 0x20000 + 0x80000, p+0x14a0 Bits 0 und 3) einen Modus und ruft point_add_clipped_4f7910 (p, n +
// 0x20, Modus, 0, -1). Bei Typ +0x1c == 0x22 zusätzlich list_entry_add (n + 0x20, +0x10, 5, 0, 0, 1). Der Vorgabemodus
// ist im Original der Zeiger p selbst (Argument unverändert übernommen). Rückgabe 1.
// FUNCTION: STTA 0x4f7aa0
int __cdecl point_add_for_entry_4f7aa0(uint8_t* n, uint8_t* p) {
    if (!(at<uint32_t>(n, 0x40) & at<uint32_t>(p, 0x1468)) && !(at<uint8_t>(p, 0x149c) & 4)) return 1;
    bool add = false;
    const uint32_t fl = at<uint32_t>(n, 0x18);
    int mode = reinterpret_cast<int>(p);
    if (fl & 0x10000) {
        if (fl & 0x4000) {
            mode = 0;
        } else if (!(fl & 0xc0) && at<float>(n, 0x84) > g_volume_min) {
            mode = 2;
            if (at<uint8_t>(p, 0x14a0) & 1) add = true;
        }
    }
    if ((fl & 0x20000) && (fl & 0x80000)) {
        mode = 4;
        if (at<uint8_t>(p, 0x14a0) & 8) add = true;
    }
    if (at(n, 0x1c) == 0x22) {
        mode = 5;
        list_entry_add_4f9b40(reinterpret_cast<int*>(n + 0x20), at(n, 0x10), 5, 0, 0, 1);
    }
    if (add && !(at<uint32_t>(n, 0x18) & 0x1000000))
        point_add_clipped_4f7910(p, reinterpret_cast<const float*>(n + 0x20), mode, 0, -1);
    return 1;
}
RE_HOOK(0x4f7aa0, point_add_for_entry_4f7aa0, "53 8b 5c 24 0c 55 56 8b 74 24 10");

// MISSCONT: Zählt (und bei a2 == 1 entfernt) für die Zone rz (Eintrag in der Tabelle ab 0x5b8620, Bit 0 gesetzt, sonst
// 0) die 21 Einheiten ab global_5b7e90->+0x94 + 0x1f4, die nicht tot sind und deren Zone (+0xc4 -> +0x9c) rwall_check
// besteht; mit bt_log je Fund. Danach Rasterabfrage um rz + 0x10 (Radius 2.0) mit dem Rückruf 0x4f3420. Rückgabe:
// Anzahl.
// FUNCTION: STTA 0x4f3470
int __cdecl missioncont_count_unit_4f3470(uint8_t* rz, int a2) {
    int count = 0;
    bt_log(reinterpret_cast<const char*>(0x585bb0));
    bt_log(reinterpret_cast<const char*>(0x585b80), at(rz, 8), rz + 0x44);
    strcmpi_crt(reinterpret_cast<const char*>(rz + 0x44), reinterpret_cast<const char*>(0x56ddcc));
    if (g_table_count_5b8684 > 0) {
        const int idx = table_find(reinterpret_cast<int>(rz));
        if (idx < g_table_count_5b8684) {
            uint8_t* ent = table_entry(idx);
            if (!(at<uint8_t>(ent, 0) & 1)) return 0;
            for (int off = 0x1f4; off < 0x248; off += 4) {
                const int item = at(reinterpret_cast<void*>(global_5b7e90_field_94_4f0290() + off), 0);
                if (!item) continue;
                uint8_t* unit = static_cast<uint8_t*>(send_11a_49ad60(at(reinterpret_cast<void*>(item), 0x40)));
                if (!unit) continue;
                if (input_dispatch(at(unit, 0xcc), 0x21c, 0, 0) != 0) {
                    bt_log(reinterpret_cast<const char*>(0x585ac8));
                    continue;
                }
                uint8_t* a = at<uint8_t*>(unit, 0xc4);
                if (!a) continue;
                uint8_t* z = at<uint8_t*>(a, 0x9c);
                if (!z) continue;
                if (!rwall_check_4f3620(ent, z)) continue;
                bt_log(reinterpret_cast<const char*>(0x585b40));
                bt_log(reinterpret_cast<const char*>(0x585aec), at(z, 8), z + 0x44,
                       static_cast<double>(at<float>(unit, 0x20)), static_cast<double>(at<float>(unit, 0x24)));
                ++count;
                if (a2 == 1) {
                    --at(ent, 8);
                    unit_mark_and_copy_4f26e0(unit);
                }
            }
        }
    }
    int local[2] = {reinterpret_cast<int>(rz + 0x10), 0x43c80000};
    grid_visit_cells_4a6e40(reinterpret_cast<int(__cdecl*)(int, int, int)>(0x4f3420), reinterpret_cast<int>(local),
                            reinterpret_cast<void*>(global_5b7ff4_get()), 0, reinterpret_cast<const float*>(rz + 0x10),
                            2.0f, 0x20000, 0x4088);
    return count;
}
RE_HOOK(0x4f3470, missioncont_count_unit_4f3470, "55 8b ec 83 e4 f8 83 ec 14 53 56 57");

// Füllt die Parameterwörter des Eintrags p je nach Typ idx (0 bis 9, sonst nichts): +0x40 aus table_5bb148_int (9, 15
// oder 6), Kennung +0 (0xf2, 0x20e2, 0x2f2 oder 0x96) und Gleitkommawerte; die Typen 0, 8 und 9 teilen den Schluss.
// Rückgabe wie EAX im Original.
// FUNCTION: STTA 0x4fe3f0
int __cdecl params_init_by_type_4fe3f0(void* p, unsigned idx) {
    auto w = [p](int off, uint32_t v) { at<uint32_t>(p, off) = v; };
    switch (idx) {
        case 0:
        case 8:
        case 9:
            w(0x40, static_cast<uint32_t>(table_5bb148_int(9)));
            w(0x1c, 0);
            w(0x20, 0);
            w(0x34, 0x3f333333);
            w(0x2c, 0x41200000);
            w(0x28, 0x3dcccccd);
            w(0x38, 0x3e99999a);
            w(0x30, 0x3ecccccd);
            w(0x24, 0x3f800000);
            w(0x44, 0xe);
            w(0x48, idx == 0 ? 0x41a00000 : 0x41c80000);
            w(0x4c, 0x40200000);
            w(0x64, 0xc0800000);
            w(0x68, 0x40800000);
            w(0x5c, 0x3f800000);
            w(0x6c, 0x3f4ccccd);
            w(0, 0xf2);
            return 0x3f800000;
        case 1:
        case 2:
        case 3:
            w(0x40, static_cast<uint32_t>(table_5bb148_int(0xf)));
            w(0x2c, 0x40000000);
            w(0x58, 0x40000000);
            w(0x28, 0x3ecccccd);
            w(0x30, 0x3ecccccd);
            w(0x34, 0x3f333333);
            w(0x60, 0x3f333333);
            w(0x38, 0x3dcccccd);
            w(0x3c, 0x3dcccccd);
            w(0x1c, 0);
            w(0x20, 0);
            w(0x24, 0x3f800000);
            w(0x44, 0x10);
            w(0x48, 0x41a00000);
            w(0x4c, 0x40200000);
            w(0x64, 0xc0400000);
            w(0x68, 0x40400000);
            w(0x5c, 0x3dcccccd);
            w(0x6c, 0x3f4ccccd);
            w(0x50, 0);
            w(0x54, 0);
            w(0, 0x20e2);
            return 0;
        case 4:
        case 5:
            w(0x40, static_cast<uint32_t>(table_5bb148_int(6)));
            w(0x1c, 0);
            w(0x20, 0);
            w(0x34, 0x3fc00000);
            w(0x2c, 0x41100000);
            w(0x28, 0x3dcccccd);
            w(0x38, 0x3e99999a);
            w(0x30, 0x3ecccccd);
            w(0x24, 0x3f800000);
            w(0x44, 0x10);
            w(0x48, 0x41c80000);
            w(0x4c, 0x3fc00000);
            w(0x64, 0xc0800000);
            w(0x68, 0x40800000);
            w(0x5c, 0x3f800000);
            w(0x6c, 0x3f4ccccd);
            w(0, 0x2f2);
            return 0x3f800000;
        case 6:
            w(0x40, static_cast<uint32_t>(table_5bb148_int(9)));
            w(0x34, 0x3f666666);
            w(0x2c, 0x41700000);
            w(0x28, 0x3dcccccd);
            w(0x38, 0x3f000000);
            w(0x30, 0x40a00000);
            w(0x1c, 0);
            w(0x20, 0);
            w(0x24, 0x3f800000);
            w(0x44, 0xe);
            w(0x48, 0x41c80000);
            w(0x4c, 0x40200000);
            w(0x5c, 0x3ecccccd);
            w(0, 0x96);
            return 0;
        case 7:
            w(0x40, static_cast<uint32_t>(table_5bb148_int(9)));
            w(0x28, 0x3ecccccd);
            w(0x5c, 0x3ecccccd);
            w(0x34, 0x3f666666);
            w(0x2c, 0x41400000);
            w(0x38, 0x3f000000);
            w(0x30, 0x40a00000);
            w(0x1c, 0);
            w(0x20, 0);
            w(0x24, 0x3f800000);
            w(0x44, 0xe);
            w(0x48, 0x41c80000);
            w(0x4c, 0x40200000);
            w(0, 0x96);
            return 0;
        default:
            return static_cast<int>(idx);
    }
}
RE_HOOK(0x4fe3f0, params_init_by_type_4fe3f0, "8b 44 24 08 53 56 83 f8 09 57");

// ---- Paket w14_9
int __cdecl sound_sample_play_4f4910(int, int, int, void*, int, int);  // Nachbau weiter unten (0x4f4910)
namespace {
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const global_5b861c_get = re::orig<int __cdecl()>(0x4f0740);
auto* const voice_samples_load_4f45d0 = re::orig<int __cdecl(int)>(0x4f45d0);
auto* const sound_effect_load_4f42d0 = re::orig<int __cdecl(int)>(0x4f42d0);
auto* const table_592488_entry = re::orig<uint8_t* __cdecl(int)>(0x4b0040);
auto* const find_free_slot_table23c_4b01b0 = re::orig<int __cdecl(void*)>(0x4b01b0);
auto* const find_free_slot_36_4b0050 = re::orig<int __cdecl(void*, int)>(0x4b0050);
auto* const slots_swap_best_count6_all_4b0850 = re::orig<int __cdecl(int)>(0x4b0850);
auto* const unit_reset_fields50_4c_notify_4b13c0 = re::orig<int __cdecl(int, int)>(0x4b13c0);
auto* const prog0_setup_48ec20 = re::orig<int __cdecl(int)>(0x48ec20);
auto* const dispatch_723_if_marked_4a7270 = re::orig<int __cdecl()>(0x4a7270);
auto* const list_entry_delete_496ef0 = re::orig<int __cdecl(int)>(0x496ef0);
auto* const icon_add_496d70 = re::orig<void* __cdecl(int, uint32_t)>(0x496d70);
auto* const list_find_byte_e_488520 = re::orig<void* __cdecl(void*, uint32_t)>(0x488520);
auto* const next_same_byte_488560 = re::orig<void* __cdecl(void*, void*)>(0x488560);
auto* const call_53a030_zero_53a010 = re::orig<uint8_t* __cdecl(const char*, uint32_t)>(0x53a010);
auto* const list_4_find_by_name_539ed0 = re::orig<void* __cdecl(void*, const char*)>(0x539ed0);
auto* const object_with_children_free_539ca0 = re::orig<void __cdecl(void*)>(0x539ca0);
auto* const find_next_by_key_405590 = re::orig<void* __cdecl(int, int)>(0x405590);
auto* const list_find_obj_by_10_405530 = re::orig<void* __cdecl(void*, int)>(0x405530);
auto* const chain_405570 = re::orig<uint8_t* __cdecl(void*)>(0x405570);
auto* const va_format = re::orig<const char* __cdecl(const char*, ...)>(0x533ff0);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const ray_sphere_tree_trace_549420 =
    re::orig<int __cdecl(int, const float*, const float*, float, float*, float*)>(0x549420);
auto* const fn_4a59c0 =
    re::orig<int __cdecl(const float*, const float*, float, float*, float*, int, int, int)>(0x4a59c0);
auto* const quat_from_vectors_53c310 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c310);
auto* const file_load_dispatch_wrapper_545d20 = re::orig<int __cdecl(const char*, void*, void**, float)>(0x545d20);
auto* const dynamic_object_create_5400b0 = re::orig<uint8_t* __cdecl(int, void*, int, int, float*, int)>(0x5400b0);
auto* const spw_find_trace_by_name_5401a0 = re::orig<uint32_t __cdecl(void*, const char*)>(0x5401a0);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);

float& g_volume_plain = re::global<float>(0x5b86d8);
float& g_volume_flag4 = re::global<float>(0x5b86dc);
int& g_5b861c = re::global<int>(0x5b861c);
int& g_5b85a4 = re::global<int>(0x5b85a4);
int& g_5b85a8 = re::global<int>(0x5b85a8);
float (&g_5b85dc)[4] = re::global<float[4]>(0x5b85dc);
uint8_t*& g_spw_types = re::global<uint8_t*>(0x869d24);
const float& g_float_55c338 = re::global<const float>(0x55c338);
const float& g_float_55c4b0 = re::global<const float>(0x55c4b0);
const float& g_float_55c31c = re::global<const float>(0x55c31c);
const float& g_float_55c724 = re::global<const float>(0x55c724);

// Bitmuster eines Floats (das Original schiebt g_volume_plain als rohes Stapelwort)
int float_bits(const float& f) {
    int v;
    std::memcpy(&v, &f, sizeof v);
    return v;
}

// Wie das Original per x87: FILD qword, FMUL float, Ergebnis als float
float u32_times_float(uint32_t v, float k) {
    uint64_t q = v;
    float r;
    __asm {
        fild qword ptr [q]
        fmul dword ptr [k]
        fstp dword ptr [r]
    }
    return r;
}

// Gemeinsamer Rumpf von 0x4f4b70 (flag 0) und 0x4f4870 (flag 1): Kanal für Sample id öffnen, Zähler und Tabelle
// pflegen. Rückgabe: Kanalnummer oder -1.
int sound_play_slot(int id, int a, int flag, int vol) {
    if (g_sound_enabled == 0) return -1;
    const int sample = re::global<int>(0x5ba074 + id * 4);
    if (sample == 0) {
        bt_fatal(reinterpret_cast<const char*>(0x586b88), sound_effect_path_4f4170(id));
        return -1;
    }
    int& used = re::global<int>(0x5b92b0 + id * 4);
    int result = -1;
    if (used < re::global<int>(0x597c94 + id * 0x20)) {
        result = sound_sample_play_4f4910(sample, a, re::global<int>(0x597c90 + id * 0x20),
                                          reinterpret_cast<void*>(0x597c78 + id * 0x20), flag, vol);
        if (result >= 0) {
            re::global<int>(0x5cdd68 + result * 19 * 4) = id;
            used = used + 1;
        }
    }
    return result;
}
}  // namespace

int __cdecl fn_4f0590(const char* name);               // Nachbau weiter unten (Paket w15_7)
void* __cdecl fn_4fcd20(uint8_t* owner, uint8_t* em);  // Nachbau weiter unten (Paket w16_6)

// Gruppen-Ereignis mit Präfix prefix: wenn der Name des Knotens "<prefix>Zone" oder "<prefix>Wall" ist und c gesetzt
// ist, dann Einheit a markieren, falls ihr Feld +0x14 dem Feld +8 der Antwort auf Nachricht 0x11b entspricht.
// FUNCTION: STTA 0x4f0430
void __cdecl zone_wall_mark_4f0430(uint8_t* a, uint8_t* node, int c, const char* prefix) {
    char* const zone = reinterpret_cast<char*>(0x5b86a8);
    char* const wall = reinterpret_cast<char*>(0x5b7bc4);
    crt_sprintf(zone, reinterpret_cast<const char*>(0x585500), prefix);
    crt_sprintf(wall, reinterpret_cast<const char*>(0x5854f8), prefix);
    const char* const name = reinterpret_cast<const char*>(node + 0x44);
    if (std::strcmp(name, zone) != 0 && std::strcmp(name, wall) != 0) return;
    if (c == 0) return;
    const int r = input_dispatch(global_5b7ec4_get(), 0x11b, 0, 0);
    if (r != 0 && at<int>(a, 0x14) == at<int>(reinterpret_cast<void*>(r), 8)) unit_mark_and_copy_4f26e0(a);
}
RE_HOOK(0x4f0430, zone_wall_mark_4f0430, "53 56 8b 74 24 18 57 56");

// FUNCTION: STTA 0x4f0410
void __cdecl zone_wall_mark_by_5b861c_4f0410(uint8_t* a, uint8_t* node) {
    zone_wall_mark_4f0430(a, node, global_5b861c_get(), reinterpret_cast<const char*>(0x56344c));
}
RE_HOOK(0x4f0410, zone_wall_mark_by_5b861c_4f0410, "68 4c 34 56 00 e8 26 03 00 00");

// FUNCTION: STTA 0x4f0570
int __cdecl global_5b861c_init_4f0570() {
    g_5b861c = fn_4f0590(reinterpret_cast<const char*>(0x56344c));
    return g_5b861c;
}
RE_HOOK(0x4f0570, global_5b861c_init_4f0570, "68 4c 34 56 00 e8 16 00 00 00");

// FUNCTION: STTA 0x4f2350
int __cdecl sound_stream_close_then_play_8_4f2350() {
    sound_stream_close_all_4f5230();
    return sound_stream_play_4f5260(8);
}
RE_HOOK(0x4f2350, sound_stream_close_then_play_8_4f2350, "e8 db 2e 00 00 6a 08 e8 04 2f 00 00");

// FUNCTION: STTA 0x4f2330
int __cdecl sound_stream_close_then_play_field_74_4f2330() {
    sound_stream_close_all_4f5230();
    return sound_stream_play_4f5260(at<int>(global_5b7f28_addr(), 0x74));
}
RE_HOOK(0x4f2330, sound_stream_close_then_play_field_74_4f2330, "e8 fb 2e 00 00 e8 96 dd ff ff");

// Nur wenn Feld +0x410 von global_5b7e90 gleich 1 ist; sonst Rückgabe wie EAX (Zeiger auf global_5b7e90).
// FUNCTION: STTA 0x4f2300
int __cdecl sound_stream_close_then_play_field_70_4f2300() {
    uint8_t* const p = global_5b7e90_addr();
    if (at<int>(p, 0x410) != 1) return reinterpret_cast<int>(p);
    sound_stream_close_all_4f5230();
    return sound_stream_play_4f5260(at<int>(global_5b7f28_addr(), 0x70));
}
RE_HOOK(0x4f2300, sound_stream_close_then_play_field_70_4f2300, "e8 eb dc ff ff 83 b8 10 04 00 00 01");

// Kanal für Sample id öffnen, vol ist das rohe Bitmuster des Lautstärke-Floats.
// FUNCTION: STTA 0x4f4b70
int __cdecl sound_play_slot_4f4b70(int id, int a, int vol) {
    return sound_play_slot(id, a, 0, vol);
}
RE_HOOK(0x4f4b70, sound_play_slot_4f4b70, "8b 0d 34 af 5b 00 83 c8 ff 85 c9 56");

// Wie 0x4f4b70, aber mit g_volume_plain und Flag 1 für 0x4f4910.
// FUNCTION: STTA 0x4f4870
int __cdecl sound_play_slot_plain_4f4870(int id, int a) {
    return sound_play_slot(id, a, 1, float_bits(g_volume_plain));
}
RE_HOOK(0x4f4870, sound_play_slot_plain_4f4870, "8b 0d 34 af 5b 00 83 c8 ff 85 c9 56");

// FUNCTION: STTA 0x4f4c10
int __cdecl sound_play_plain_volume_4f4c10(int id, int a) {
    return sound_play_slot_4f4b70(id, a, float_bits(g_volume_plain));
}
RE_HOOK(0x4f4c10, sound_play_plain_volume_4f4c10, "a1 d8 86 5b 00 8b 4c 24 08");

// Dialogkanal: Sample id mit g_volume_flag4 öffnen, im Sample-Eintrag Bit 2 setzen. Rückgabe: Kanalnummer.
// FUNCTION: STTA 0x4f4c30
int __cdecl sound_play_dialogue_4f4c30(int id) {
    const int ch = sound_play_slot_4f4b70(id, 0, float_bits(g_volume_flag4));
    uint8_t* const e = sample_entry(ch);
    bt_log(reinterpret_cast<const char*>(0x586bfc), ch);
    if (e) at<uint32_t>(e, 4) |= 4;
    return ch;
}
RE_HOOK(0x4f4c30, sound_play_dialogue_4f4c30, "a1 dc 86 5b 00 8b 4c 24 04 56 57");

// Alle Einträge der Tabelle ab 0x592498 (Schritt 0x14) über 0x4f45d0 behandeln, bei aktivem Sound
// FUNCTION: STTA 0x4f4810
int __cdecl sound_table_592498_each_4f4810() {
    if (g_sound_enabled == 0) return 1;
    for (uintptr_t p = 0x592498; p < 0x592dbc; p += 0x14) voice_samples_load_4f45d0(*reinterpret_cast<int*>(p));
    return 1;
}
RE_HOOK(0x4f4810, sound_table_592498_each_4f4810, "a1 34 af 5b 00 85 c0 75 06");

// Einträge der Tabelle ab 0x597c80 (Schritt 0x20), deren Wort +0 die Maske mask schneidet, über 0x4f42d0 behandeln
// FUNCTION: STTA 0x4f4550
int __cdecl sound_table_597c80_by_mask_4f4550(uint32_t mask) {
    if (g_sound_enabled == 0) return 1;
    int i = 0;
    for (uintptr_t p = 0x597c80; p < 0x59e200; p += 0x20, ++i) {
        if (*reinterpret_cast<uint32_t*>(p) & mask) sound_effect_load_4f42d0(i);
    }
    return 1;
}
RE_HOOK(0x4f4550, sound_table_597c80_by_mask_4f4550, "a1 34 af 5b 00 85 c0 75 06");

// Sprachkanal (SAY): Sample aus Tabelle 0x5b87e4 [a + b*10], Eintrag b*0x20 in der Tabelle 0x5a3398[a]. Rückgabe: Kanal
// oder -1.
// FUNCTION: STTA 0x4f5350
int __cdecl sound_say_channel_4f5350(int a, int b, int c) {
    const int sample = re::global<int>(0x5b87e4 + (a + b * 10) * 4);
    if (sample == 0) return -1;
    const int base = re::global<int>(0x5a3398 + a * 4) + b * 0x20;
    const int ch = sound_sample_play_4f4910(sample, c, at<int>(reinterpret_cast<void*>(base), 0x18),
                                            reinterpret_cast<void*>(base), 1, float_bits(g_volume_plain));
    bt_log(reinterpret_cast<const char*>(0x586dd8), ch);
    if (ch >= 0) re::global<int>(0x5cdd68 + ch * 19 * 4) = a;
    return ch;
}
RE_HOOK(0x4f5350, sound_say_channel_4f5350, "8b 44 24 08 57 8b 7c 24 08 8d 0c 80");

// FUNCTION: STTA 0x4f53c0
int __cdecl sound_say_for_unit_4f53c0(uint8_t* p1, int p2) {
    if (g_sound_enabled == 0) return 0;
    const int slot =
        slot_by_field40_164_4b03a0(reinterpret_cast<void*>(global_5b7e90_field_94_4f0290()), at<int>(p1, 0x10));
    if (slot == 0) return -1;
    uint8_t* const entry = table_592488_entry(at<int>(reinterpret_cast<void*>(slot), 0x84));
    return sound_say_channel_4f5350(at<int>(entry, 0x10), p2, reinterpret_cast<int>(p1 + 0x20));
}
RE_HOOK(0x4f53c0, sound_say_for_unit_4f53c0, "a1 34 af 5b 00 56 85 c0 75 04 33 c0");

// Setzt in allen Einheiten der Liste 0x5b82cc (Anzahl 0x5b836c), die Nachricht 0x21c mit 0 beantworten, Bit 0x800000 in
// +0x18. Danach Zähler auf 0; wenn nicht alle markiert wurden, Nachricht an global_5b7ec4 über 0x48ec20.
// FUNCTION: STTA 0x4f17d0
void __cdecl units_set_flag_800000_4f17d0() {
    uint32_t marked = 0;
    uint32_t i = 0;
    if (static_cast<uint32_t>(g_count_5b836c) != 0) {
        do {
            uint8_t* const u = static_cast<uint8_t*>(send_11a_49ad60(g_ids_5b82cc[i]));
            if (u && !(at<uint32_t>(u, 0x18) & 0x800000)) {
                const int target = at<int>(u, 0xcc);
                if (target != 0 && input_dispatch(target, 0x21c, 0, 0) == 0) {
                    at<uint32_t>(u, 0x18) |= 0x800000;
                    ++marked;
                }
            }
            ++i;
        } while (i < static_cast<uint32_t>(g_count_5b836c));
        if (static_cast<uint32_t>(g_count_5b836c) != marked) prog0_setup_48ec20(global_5b7ec4_get());
    }
    g_count_5b836c = 0;
}
RE_HOOK(0x4f17d0, units_set_flag_800000_4f17d0, "a1 6c 83 5b 00 55 57 33 ff 33 ed");

// "replace the old Unit with new": die Ids a und b tauschen ihre Listeneinträge, Slot-Felder +0x88..+0x94 auf -1.
// FUNCTION: STTA 0x4f1ee0
void __cdecl unit_replace_ids_4f1ee0(int a, int b) {
    const int grp = global_5b7e90_field_94_4f0290();
    bt_log(reinterpret_cast<const char*>(0x585738), a, b);
    if (grp == 0) return;
    const int slot = slot_by_field40_164_4b03a0(reinterpret_cast<void*>(grp), a);
    uint8_t* const oa = static_cast<uint8_t*>(send_11a_49ad60(a));
    uint8_t* const ob = static_cast<uint8_t*>(send_11a_49ad60(b));
    if (slot == 0 || oa == nullptr || ob == nullptr) return;
    list_entry_delete_496ef0(a);
    list_entry_delete_496ef0(b);
    at<int>(oa, 0x10) = b;
    at<int>(ob, 0x10) = a;
    uint8_t* const s = reinterpret_cast<uint8_t*>(slot);
    at<uint32_t>(s, 0x44) &= 0xfffffffd;
    unit_reset_fields50_4c_notify_4b13c0(global_5b7e90_field_94_4f0290(), slot);
    for (int i = 0; i < 4; ++i) at<int>(s, 0x88 + i * 4) = -1;
    icon_add_496d70(at<int>(ob, 0x10), at<uint32_t>(ob, 0x14));
    dispatch_723_if_marked_4a7270();
}
RE_HOOK(0x4f1ee0, unit_replace_ids_4f1ee0, "53 55 56 57 e8 a7 e3 ff ff");

// Einheit u in einen freien Slot der Gruppe global_5b7e90+0x164 eintragen. Je nach Typ (+0x1c der Antwort auf 0x11a
// minus 0x74, Sprungtabelle 0x4f204c/0x4f2054) Slot aus Tabelle 0x23c oder aus den 36er Slots. Rückgabe 1 bei Erfolg.
// FUNCTION: STTA 0x4f1fa0
int __cdecl unit_slot_assign_4f1fa0(uint8_t* u) {
    const int grp = global_5b7e90_field_94_4f0290();
    if (u == nullptr || grp == 0) return 0;
    uint8_t* const info = static_cast<uint8_t*>(send_11a_49ad60(at<int>(u, 0x40)));
    if (info == nullptr) return 0;
    void* const g = reinterpret_cast<void*>(grp);
    const uint32_t k = static_cast<uint32_t>(at<int>(info, 0x1c) - 0x74);
    // Bit k gesetzt: Byte 0 der Tabelle 0x4f2054, also Fall 0x4f1fea (Tabelle 0x23c)
    constexpr uint32_t kTable23c = 0x10f33;
    const int slot =
        (k <= 0x10 && ((kTable23c >> k) & 1)) ? find_free_slot_table23c_4b01b0(g) : find_free_slot_36_4b0050(g, 1);
    if (slot == -1) return 0;
    at<int>(g, 0x164 + slot * 4) = reinterpret_cast<int>(u);
    slots_swap_best_count6_all_4b0850(grp);
    input_dispatch(global_5b7ec4_get(), 0x11f, reinterpret_cast<int>(info), at<int>(info, 0x14));
    prog0_setup_48ec20(global_5b7ec4_get());
    dispatch_723_if_marked_4a7270();
    return 1;
}
RE_HOOK(0x4f1fa0, unit_slot_assign_4f1fa0, "53 56 57 e8 e8 e2 ff ff 8b 5c 24 10");

// RZ-Knoten rz freigeben (MISSCONT): Einheiten zählen, Wall-Knoten bearbeiten, Tabelleneinträge mit rz markieren (Bit
// 0x20)
// FUNCTION: STTA 0x4f3180
void __cdecl missioncont_unlock_rzone_4f3180(uint8_t* rz) {
    if (rz == nullptr) return;
    bt_log(reinterpret_cast<const char*>(0x585a78));
    bt_log(reinterpret_cast<const char*>(0x585a4c), at<int>(rz, 8), reinterpret_cast<int>(rz + 0x44));
    const int n = g_table_count_5b8684;
    for (int i = 0; i < n; ++i) {
        if (re::global<uint8_t*>(0x5b8624 + i * 0x14) == rz) {
            bt_log(reinterpret_cast<const char*>(0x585a20), re::global<int>(0x5b8628 + i * 0x14));
            break;
        }
    }
    missioncont_count_unit_4f3470(rz, 1);
    list_foreach_others_48d950(g_node_5d20fc, rz, reinterpret_cast<Cb4>(0x4f3250), 0);
    list_foreach_others_48d950(g_node_5d20fc, rz, reinterpret_cast<Cb4>(0x4f06f0), 0x56ed5c);
    for (int i = 0; i < g_table_count_5b8684; ++i) {
        if (re::global<uint8_t*>(0x5b8624 + i * 0x14) == rz) re::global<uint32_t>(0x5b8620 + i * 0x14) |= 0x20;
    }
}
RE_HOOK(0x4f3180, missioncont_unlock_rzone_4f3180, "56 8b 74 24 08 85 f6");

// Kamerasteuerung mit Zeitlimit: Zeit +0x80c läuft bis +0x808, dann Ende (Flag +0x810 aus, Nachrichten 0x11b/0x63b);
// danach immer Nachricht 0x627 mit zwei lokalen Werten (1, 0).
// FUNCTION: STTA 0x4f3950
void __cdecl camera_control_timer_4f3950(int /*unused*/, uint8_t* p) {
    int a = 0;
    int b = 1;
    if (at<int>(p, 0x810) != 0) {
        const float t = frame_seconds_get() + at<float>(p, 0x80c);
        at<float>(p, 0x80c) = t;
        send_1213_to_5b7ffc_52cf50(1, 0x3f000000);
        if (at<float>(p, 0x80c) > at<float>(p, 0x808)) {
            at<int>(p, 0x80c) = 0;
            send_1213_to_5b7ffc_52cf50(0, 0x3f000000);
            at<int>(p, 0x810) = 0;
            units_set_flag_800000_4f17d0();
            const int r = input_dispatch(global_5b7ec4_get(), 0x11b, 0, 0);
            input_dispatch(global_5b7ecc_get(), 0x63b, r, 0);
        }
        input_dispatch(global_5b7ecc_get(), 0x627, reinterpret_cast<int>(&b), reinterpret_cast<int>(&a));
    }
}
RE_HOOK(0x4f3950, camera_control_timer_4f3950, "83 ec 08 56 8b 74 24 14");

// Kamerasteuerung vorbereiten: Zustandswörter ab 0x5b859c/0x5b85a0 setzen (Positionen und Quaternionen aus p1 bis p4,
// p3/p4 ersatzweise p1/p2), danach wie 0x4f19e0. Die Kopien sind Bitkopien (das Original nutzt teils FLD/FSTP).
// FUNCTION: STTA 0x4f18b0
void __cdecl camera_control_setup_4f18b0(const int* p1, const int* p2, const int* p3, const int* p4, int p5) {
    g_5b85ac = nullptr;
    g_5b859c = (g_5b859c & 0xfffffffdu) | 4;
    g_5b85b0 = 0;
    g_5b85a0 = 0;
    g_5b85a4 = 0;
    g_5b85a8 = 0;
    g_5b85fc = 0;
    std::memcpy(&g_5b8600, &p5, sizeof p5);
    std::memcpy(&g_5b85b4[0], p1, 12);
    std::memcpy(&g_5b85b4[3], p2, 16);
    std::memcpy(&g_5b85d0[0], p3 ? p3 : p1, 12);
    std::memcpy(&g_5b85dc[0], p4 ? p4 : p2, 16);
    camera_control_flag1_set_4f19e0();
}
RE_HOOK(0x4f18b0, camera_control_setup_4f18b0, "a1 9c 85 5b 00 8b 4c 24 04 24 fd");

// Taktische Karte laden: Interface/FrontEndTacMaps.b2d, Eintrag "tacmap_<Name>" (mit second "_b"), in p ab +0x14
// eintragen.
// FUNCTION: STTA 0x4f9280
void __cdecl tacmap_load_4f9280(uint8_t* p, int second) {
    uint8_t* const b2d =
        call_53a030_zero_53a010(reinterpret_cast<const char*>(0x586fb4), reinterpret_cast<uint32_t>(display_get()));
    if (b2d == nullptr) return;
    char buf[256];
    crt_sprintf(buf, reinterpret_cast<const char*>(second ? 0x586fe8 : 0x586fa8), at<int>(global_5b7f28_addr(), 4));
    void* const node = list_4_find_by_name_539ed0(b2d, buf);
    if (node == nullptr) {
        object_with_children_free_539ca0(b2d);
        return;
    }
    if (at<void*>(p, 0x14)) {
        object_with_children_free_539ca0(at<void*>(p, 0x14));
        at<int>(p, 0x14) = 0;
    }
    at<void*>(p, 0x14) = b2d;
    at<void*>(p, 0x18) = node;
    at<void*>(p, 0x1c) = find_next_by_key_405590(reinterpret_cast<int>(node), 0);
}
RE_HOOK(0x4f9280, tacmap_load_4f9280, "81 ec 00 01 00 00 53 57");

// Wie 0x4f9280 (Felder ab +0x10), danach die 13 Wörter des Kartenstücks in das Objekt der Kette ab +0x2c kopieren,
// +0x68 und +0x9c auf 0.
// FUNCTION: STTA 0x4f6bb0
void __cdecl tacmap_load_and_copy_4f6bb0(uint8_t* p, int second) {
    uint8_t* const b2d =
        call_53a030_zero_53a010(reinterpret_cast<const char*>(0x586fb4), reinterpret_cast<uint32_t>(display_get()));
    if (b2d == nullptr) return;
    const char* const name =
        va_format(reinterpret_cast<const char*>(second ? 0x586fe8 : 0x586fa8), at<int>(global_5b7f28_addr(), 4));
    void* const node = list_4_find_by_name_539ed0(b2d, name);
    if (node == nullptr) {
        object_with_children_free_539ca0(b2d);
        return;
    }
    if (at<void*>(p, 0x10)) {
        object_with_children_free_539ca0(at<void*>(p, 0x10));
        at<int>(p, 0x10) = 0;
    }
    at<void*>(p, 0x10) = b2d;
    at<void*>(p, 0x14) = node;
    at<void*>(p, 0x18) = find_next_by_key_405590(reinterpret_cast<int>(node), 0);
    uint8_t* const c = chain_405570(list_find_obj_by_10_405530(at<void*>(p, 0xc), 0));
    std::memcpy(c + 0x2c, at<void*>(p, 0x18), 0xd * 4);
    at<int>(c, 0x68) = 0;
    at<int>(c, 0x9c) = 0;
}
RE_HOOK(0x4f6bb0, tacmap_load_and_copy_4f6bb0, "53 57 e8 99 b8 f0 ff 50");

// Tabelle von n Einträgen zu je 0x1c Byte anlegen (in p+8), Zähler in p+4. Rückgabe 1, bei Fehlschlag 0.
// FUNCTION: STTA 0x4fa6d0
int __cdecl sound_effect_slots_init_4fa6d0(uint8_t* p, uint32_t n) {
    at<int>(p, 4) = 0;
    void* const mem = heap_alloc_zero(g_main_heap, static_cast<int>((n * 8 - n) << 2));
    at<void*>(p, 8) = mem;
    if (mem == nullptr) return 0;
    at<uint32_t>(p, 4) = n;
    sound_effect_load_4f42d0(0xc3);
    for (uint32_t k = 0; k < n; ++k) at<int>(at<uint8_t*>(p, 8), 4 + k * 0x1c) = 0;
    at<int>(p, 0) = 0;
    at<uint32_t>(p, 0x14) = 0xbf800000;
    return 1;
}
RE_HOOK(0x4fa6d0, sound_effect_slots_init_4fa6d0, "56 8b 74 24 08 57 8b 7c 24 10");

// Eintrag idx der Tabelle aus 0x4fa6d0 füllen: Position pos, Wert p4[0..1], Listenknoten über 0x538f00, Feld +0x38 =
// tag. Beim ersten Aufruf wird der Kanal 0xc3 geöffnet (Felder +0xc, +0x10, +0 = 1).
// FUNCTION: STTA 0x4fa750
void __cdecl sound_effect_slot_add_4fa750(uint8_t* p, uint32_t idx, const int* pos, const int* p4, int tag) {
    if (idx >= at<uint32_t>(p, 4)) return;
    if (at<int>(p, 0) == 0) {
        const int ch = sound_play_plain_volume_4f4c10(0xc3, reinterpret_cast<int>(pos));
        at<int>(p, 0xc) = ch;
        at<int>(p, 0x10) = sample_volume_38_4f4dd0(ch);
        at<int>(p, 0) = 1;
    }
    const int off = static_cast<int>((idx * 8 - idx) << 2);
    uint8_t* e = at<uint8_t*>(p, 8) + off;
    at<int>(e, 8) = pos[0];
    at<int>(e, 0xc) = pos[1];
    at<int>(e, 0x10) = pos[2];
    e = at<uint8_t*>(p, 8) + off;
    at<int>(e, 0x14) = p4[0];
    at<int>(e, 0x18) = p4[1];
    const int vec[7] = {pos[0], pos[1], pos[2], 0, 0, 0, 0x3f800000};  // 0x538f00 kopiert 7 Dwords
    const int a0 = p4[0];
    const int a1 = p4[1];
    const int tbl = table_5bb148_int(0x10);
    void* const node = list_d0_add_entry_538f00(global_5b7f14_get(), tbl, vec, a0, a1, 0x3f800000, nullptr, 0x100ac8);
    at<void*>(at<uint8_t*>(p, 8) + off, 4) = node;
    uint8_t* const n2 = at<uint8_t*>(at<uint8_t*>(p, 8) + off, 4);
    if (n2) at<int>(n2, 0x38) = tag;
}
RE_HOOK(0x4fa750, sound_effect_slot_add_4fa750, "83 ec 1c 55 8b 6c 24 28 56 57");

// Lage des Effekts am Boden unter from: Strahl (0,0,-1) bis 1000, daraus Quaternion (aus Ebenennormale, zufällige
// Drehung um z), in out: +0xc Quaternion, +0x1c = 1.0.
// FUNCTION: STTA 0x4fa9b0
void __cdecl effect_orientation_4fa9b0(const float* from, float* out) {
    const float ray[6] = {0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 1.0f};
    float hit[3] = {};
    float q1[4];
    fn_4a59c0(from, ray, 1000.0f, out, hit, 0, 0, 0);
    if (hit[2] > g_float_55c31c) {
        quat_from_vectors_53c310(&ray[3], hit, q1);
    } else {
        q1[0] = 0.0f;
        q1[1] = 0.0f;
        q1[2] = 0.0f;
        q1[3] = 1.0f;
    }
    const int r = crt_rand_54e0bf();
    const float c1 = g_float_55c4ac;
    const float c2 = g_float_55c47c;
    const float c3 = g_float_55c338;
    const float c4 = x7_const_55c308;
    float angle;
    __asm {
        fild dword ptr [r]
        fmul dword ptr [c1]
        fmul dword ptr [c2]
        fsub dword ptr [c3]
        fmul dword ptr [c4]
        fstp dword ptr [angle]
    }
    float q2[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    q2[2] = fpu_sin(angle);
    q2[3] = fpu_cos(angle);
    quat_mul_53cef0(q1, q2, out + 3);
    out[7] = 1.0f;
}
RE_HOOK(0x4fa9b0, effect_orientation_4fa9b0, "83 ec 44 8b 54 24 48 56 8b 74 24 50");

// Effekt "cwarm.pow" an pos erzeugen und eine der Animationen death1..death3 (zufällig) starten. Rückgabe: Wort +0xc
// des Effekt-Objekts wie im Original (EAX).
// FUNCTION: STTA 0x4faad0
int __cdecl pow_cwarm_death_spawn_4faad0(float* pos) {
    float st[8];
    effect_orientation_4fa9b0(pos, st);
    void* slot = pos;
    file_load_dispatch_wrapper_545d20(reinterpret_cast<const char*>(0x5650c8), display_get(), &slot, 1.0f);
    uint8_t* const h = dynamic_object_create_5400b0(global_5b7f14_get(), slot, 0, 0, st, 0);
    uint32_t d[3];
    d[0] = spw_find_trace_by_name_5401a0(h, reinterpret_cast<const char*>(0x564a10));
    d[1] = spw_find_trace_by_name_5401a0(h, reinterpret_cast<const char*>(0x5649d0));
    d[2] = spw_find_trace_by_name_5401a0(h, reinterpret_cast<const char*>(0x564dd8));
    const uint32_t e = d[crt_rand_54e0bf() % 3];
    uint8_t* const tbl = at<uint8_t*>(g_spw_types + at<int>(h, 0x14) * 0x60, 0x2c);
    const uint32_t v = at<uint32_t>(tbl, e * 0x24 + 0x1c);
    spw_field_set_float_scaled_5402d0(h, e, u32_times_float(v, g_float_55c724));
    spw_entries_set_fields_flags_5405b0(h, e, 0xffffffffu, 0x53f5d0, 0, 3, 0);
    at<uint32_t>(h, 0xc) |= 0x200;
    return static_cast<int>(at<uint32_t>(h, 0xc));
}
RE_HOOK(0x4faad0, pow_cwarm_death_spawn_4faad0, "83 ec 2c 8b 4c 24 30 56 8d 44 24 10");

// Für alle Knoten vom Typ 0xc, deren Name an +0x44 dem String 0x587244 entspricht (ohne Groß/Klein), 0x4faad0 mit
// +0x10. Rückgabe 0 wie EAX am Ende.
// FUNCTION: STTA 0x4fabd0
int __cdecl nodes_type_c_cwarm_spawn_4fabd0() {
    for (void* n = list_find_byte_e_488520(g_node_5d20fc, 0xc); n; n = next_same_byte_488560(g_node_5d20fc, n)) {
        uint8_t* const obj = at<uint8_t*>(n, 8);
        if (strcmpi_crt(reinterpret_cast<const char*>(obj + 0x44), reinterpret_cast<const char*>(0x587244)) == 0)
            pow_cwarm_death_spawn_4faad0(reinterpret_cast<float*>(obj + 0x10));
    }
    return 0;
}
RE_HOOK(0x4fabd0, nodes_type_c_cwarm_spawn_4fabd0, "a1 fc 20 5d 00 56 6a 0c 50");

// z von p auf die Bodenhöhe darunter anheben: Strahl von (x, y, z + 0x55c4b0) nach unten (Länge 1e6), Höhe aus dem
// Treffer.
// FUNCTION: STTA 0x4fc030
void __cdecl height_raise_z_4fc030(float* p) {
    grid_tri_height_544540(global_5b7f14_get(), p);
    const float origin[3] = {p[0], p[1], p[2] + g_float_55c4b0};
    const float dir[3] = {0.0f, 0.0f, -1.0f};
    float out[3] = {};
    float dist = 1000000.0f;
    if (ray_sphere_tree_trace_549420(global_5b7f14_get(), origin, dir, 1000.0f, out, &dist)) {
        if (out[2] > p[2]) p[2] = out[2];
    }
}
RE_HOOK(0x4fc030, height_raise_z_4fc030, "83 ec 24 56 8b 74 24 2c");

// Zeitschritt eines Emitters e (Quelle a): Periode aus Rate (+0x84, ggf. hochgefahren über +0x88/+0x8c), +0x58 und
// a+0x1c, in e+0x5c Zeit sammeln und je Periode 0x4fcd20 aufrufen. Rechnet wie der x87 mit erweiterter Genauigkeit
// (hier double).
// FUNCTION: STTA 0x4fcc00
void __cdecl emitter_tick_4fcc00(uint8_t* a, uint8_t* e) {
    const float dt = frame_seconds_avg();
    const uint32_t flags = at<uint32_t>(e, 0x10);
    if (flags & 0x8000) {
        if (list_first(e + 8) == nullptr)
            message_queue_add_norc_5381f0(global_5b7ee4_get(), 0x1c14, reinterpret_cast<int>(e), 1);
        return;
    }
    const float m = g_volume_min;
    const float f58 = at<float>(e, 0x58);
    if (!(f58 < m || f58 > m)) return;
    const float f1c = at<float>(a, 0x1c);
    if (!(f1c < m || f1c > m)) return;
    const float f84 = at<float>(e, 0x84);
    if (!(f84 < m || f84 > m)) return;
    double rate;
    if (flags & 0x1000) {
        const double t = static_cast<double>(dt) + static_cast<double>(at<float>(e, 0x8c));
        at<float>(e, 0x8c) = static_cast<float>(t);
        if (t >= static_cast<double>(at<float>(e, 0x88))) {
            at<uint32_t>(e, 0x10) = flags | 0x8000;
            return;
        }
        rate = t / static_cast<double>(at<float>(e, 0x88)) * static_cast<double>(f84);
    } else {
        rate = static_cast<double>(f84);
    }
    const float period = static_cast<float>(static_cast<double>(g_float_one) /
                                            (rate * static_cast<double>(f58) * static_cast<double>(f1c)));
    double acc = static_cast<double>(dt) + static_cast<double>(at<float>(e, 0x5c));
    at<float>(e, 0x5c) = static_cast<float>(acc);
    if (!(acc >= static_cast<double>(period))) return;
    do {
        fn_4fcd20(a, e);
        acc = static_cast<double>(at<float>(e, 0x5c)) - static_cast<double>(period);
        at<float>(e, 0x5c) = static_cast<float>(acc);
    } while (acc >= static_cast<double>(period));
}
RE_HOOK(0x4fcc00, emitter_tick_4fcc00, "51 56 57 e8 08 73 03 00 8b 74 24 14");

// Zufälliger Ton nahe dem Spieler (global_5b7f18 +0x18, je Achse + zufällig 0..69): Zufall mod 6, bei 0 bis 3 Kanal
// 0x324 bis 0x327 öffnen und in p+8 ablegen. Rückgabe wie EAX (Kanal bzw. Zufall / 6).
// FUNCTION: STTA 0x4fea60
int __cdecl sound_random_near_player_4fea60(uint8_t* p) {
    uint8_t* const obj = reinterpret_cast<uint8_t*>(global_5b7f18_get());
    const float bx = at<float>(obj, 0x18);
    const float by = at<float>(obj, 0x1c);
    const float bz = at<float>(obj, 0x20);
    float v[3];
    v[0] = static_cast<float>(crt_rand_54e0bf() % 0x46) + bx;
    v[1] = static_cast<float>(crt_rand_54e0bf() % 0x46) + by;
    v[2] = static_cast<float>(crt_rand_54e0bf() % 0x46) + bz;
    const int r = crt_rand_54e0bf();
    const int sel = r % 6;
    if (static_cast<uint32_t>(sel) > 3) return r / 6;
    const int ch = sound_play_plain_volume_4f4c10(0x324 + sel, reinterpret_cast<int>(v));
    at<int>(p, 8) = ch;
    return ch;
}
RE_HOOK(0x4fea60, sound_random_near_player_4fea60, "83 ec 1c e8 28 16 ff ff 83 c0 18");

// Alle Knoten vom Typ 8 ohne Bit 0 in +0xc: mit Kindern die Callback 0x4fe320, sonst aus dem Namen (+0x44, Format
// 0x563e9c) einen Typ lesen, 0x4fe3f0 füllen und bei gesetztem +0x48 Nachricht 0x1c13 senden; Bit 0 setzen. Danach
// Bit 0 bei allen löschen. Rückgabe 0 wie EAX. Im Original bleibt der Parameterblock bei unbekanntem Typ unbelegt
// (Stapelmüll), hier mit 0 vorbelegt.
// FUNCTION: STTA 0x4fe6e0
int __cdecl nodes_type_8_params_msg_4fe6e0() {
    for (void* n = list_find_byte_e_488520(g_node_5d20fc, 8); n; n = next_same_byte_488560(g_node_5d20fc, n)) {
        uint8_t* const obj = at<uint8_t*>(n, 8);
        if (at<uint8_t>(obj, 0xc) & 1) continue;
        if (list_first(obj) != nullptr) {
            list_foreach_others_48d950(g_node_5d20fc, obj, reinterpret_cast<Cb4>(0x4fe320), reinterpret_cast<int>(obj));
            continue;
        }
        int type = 0;
        if (crt_sscanf_54d6d9(reinterpret_cast<const char*>(obj + 0x44), reinterpret_cast<const char*>(0x563e9c),
                              &type) == 1) {
            uint8_t params[0x74] = {};
            params_init_by_type_4fe3f0(params, static_cast<unsigned>(type));
            if (at<int>(params, 0x40) != 0) {  // Original: [ESP+0x58] nach zwei PUSHes, also params+0x40
                at<int>(params, 4) = at<int>(obj, 0x10);
                at<int>(params, 8) = at<int>(obj, 0x14);
                at<int>(params, 0xc) = at<int>(obj, 0x18);
                at<uint32_t>(params, 0) |= 0x400;
                input_dispatch(global_5b7ee4_get(), 0x1c13, reinterpret_cast<int>(params), 0);
            }
        }
        at<uint32_t>(obj, 0xc) |= 1;
    }
    for (void* n = list_find_byte_e_488520(g_node_5d20fc, 8); n; n = next_same_byte_488560(g_node_5d20fc, n))
        at<uint32_t>(at<uint8_t*>(n, 8), 0xc) &= 0xfffffffeu;
    return 0;
}
RE_HOOK(0x4fe6e0, nodes_type_8_params_msg_4fe6e0, "a1 fc 20 5d 00 83 ec 78 56 57 6a 08");

// ---- Paket w15_7: Missionssteuerung aus 0x4f0000 bis 0x4fffff ----
namespace {
auto* const field9c_of_c4_if_flag80000_4972e0 = re::orig<int __cdecl(void*)>(0x4972e0);
auto* const quat_nlerp_53cde0 = re::orig<void __cdecl(const float*, const float*, float*, float)>(0x53cde0);
auto* const tess_object_create_53e340 =
    re::orig<int __cdecl(int, const void*, int, int, float, int, int, int, int, float, int, int, float, float)>(
        0x53e340);
auto* const random_name_4b0280 = re::orig<char* __cdecl(int)>(0x4b0280);
auto* const unit_new_named_4aeff0 = re::orig<void* __cdecl(int, int, int, const char*)>(0x4aeff0);
auto* const slots88_revalidate_4b1560 = re::orig<int __cdecl(void*, void*)>(0x4b1560);
auto* const record_with_flags_9_4b0c70 = re::orig<uint8_t* __cdecl(int)>(0x4b0c70);
auto* const row_check_4b1050 = re::orig<int __cdecl(void*, void*)>(0x4b1050);
auto* const global_5b7b3c_get = re::orig<uint8_t* __cdecl()>(0x4b08d0);

const float& g_float_55c3ec = re::global<const float>(0x55c3ec);
int& g_5b8604 = re::global<int>(0x5b8604);

int w157_i32(const void* p) {
    return static_cast<int>(reinterpret_cast<uintptr_t>(p));
}
}  // namespace

// Gruppe name öffnen: Namen "<name>Zone", "<name>Wall", "<name>Door" nach 0x5b86a8, 0x5b7bc4, 0x5b7bb4 schreiben,
// Wände per Rückruf 0x4f0540 und 0x4f06f0 bearbeiten, dann bei allen passenden Einheiten (Bit 0x10000, nicht 0xc8,
// nicht 0x4000 in +0x18) den Wert +0xbc als Ganzzahl melden (Nachricht 0x20) und Einheiten in Zone oder Wand
// markieren (0x4f26e0). Rückgabe 1.
// FUNCTION: STTA 0x4f0590
int __cdecl fn_4f0590(const char* name) {
    char* const zone = reinterpret_cast<char*>(0x5b86a8);
    char* const wall = reinterpret_cast<char*>(0x5b7bc4);
    char* const door = reinterpret_cast<char*>(0x5b7bb4);
    crt_sprintf(zone, str_at(0x585500), name);
    crt_sprintf(wall, str_at(0x5854f8), name);
    crt_sprintf(door, str_at(0x585508), name);
    list_foreach_named_488170(g_node_5d20fc, wall, reinterpret_cast<Cb4>(0x4f0540), 0);
    if (const int z = foreach_result_488110(g_node_5d20fc, w157_i32(zone)))
        list_foreach_others_48d950(g_node_5d20fc, reinterpret_cast<void*>(static_cast<uintptr_t>(z)),
                                   reinterpret_cast<Cb4>(0x4f06f0), w157_i32(wall));
    const int l = input_dispatch(global_5b7ec4_get(), 0x11b, 0, 0);
    if (!l) return 1;
    uint8_t* const list = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(l)) + 0xc;
    for (uint8_t* u = list_first(list); u; u = list_next(list, u)) {
        const uint32_t f = at<uint32_t>(u, 0x18);
        if (!(f & 0x10000) || (f & 0xc8) || (f & 0x4000)) continue;
        if (const int h = at(u, 0xc8)) {
            const int v = static_cast<int>(at<float>(u, 0xbc));  // __ftol
            input_dispatch(h, 0x20, v, 0);
            bt_log(str_at(0x585510), v);
        }
        if (const int r = field9c_of_c4_if_flag80000_4972e0(u)) {
            const char* const nm = reinterpret_cast<const char*>(static_cast<uintptr_t>(r)) + 0x44;
            if (strcmpi_crt(nm, zone) == 0 || strcmpi_crt(nm, wall) == 0) unit_mark_and_copy_4f26e0(u);
        }
    }
    return 1;
}
RE_HOOK(0x4f0590, fn_4f0590, "55 56 8b 74 24 0c 56");

// Missionssteuerung: für alle Knoten mit Byte 9 (Wanzenlöcher) mit Bit 0x1000000 in obj+0xc eine Einheit anlegen
// (Nachricht 0x113, Typ 0x22, Besitzer "Computer"); mit Bit 0x4000000 ein Uber-Wanzenloch, dessen Name "%d %d %d" die
// Anzahl (zweite Zahl) angibt, Kandidaten per Rückruf 0x4f1300, zufällig ausgewählt. Rückgabe 0 (EAX).
// FUNCTION: STTA 0x4f1330
int __cdecl misscont_spawn_uber_bugholes_4f1330() {
    uint8_t* const comp =
        reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0)));
    void* n = list_find_byte_e_488520(g_node_5d20fc, 9);
    if (!n) return 0;
    // Stack-Anordnung wie im Original (esp+0x1c bis esp+0x10c). Nicht gesetzte Felder der Nachricht 0x113 behält
    // das Original vom vorigen Durchlauf bzw. vom Stack, hier anfangs 0.
    struct {
        int k;
        int msg[16];
        int x;
        int y;
        uint32_t holes[41];  // Anzahl, dann Einträge
    } s = {};
    const auto spawn = [&](uint8_t* obj) {
        s.msg[2] = at(obj, 0x10);
        s.msg[3] = at(obj, 0x14);
        s.msg[10] = 1;
        s.msg[4] = at(obj, 0x18);
        s.msg[9] = 0;
        s.msg[0] = 0x22;
        s.msg[1] = at(comp, 8);
        s.msg[8] = 0;
        s.msg[14] = w157_i32(obj);
        return input_dispatch(global_5b7ec4_get(), 0x113, w157_i32(s.msg), 0);
    };
    do {
        uint8_t* const obj = at<uint8_t*>(n, 8);
        const uint32_t f = at<uint32_t>(obj, 0xc);
        if (f & 0x1000000) {
            if (!(f & 0x4000000)) {
                if (!spawn(obj)) bt_log(str_at(0x5856d4));
            } else {
                memset(s.holes, 0, sizeof s.holes);
                const char* const name = reinterpret_cast<const char*>(obj + 0x44);
                if (crt_sscanf_54d6d9(name, str_at(0x585714), &s.x, &s.k, &s.y) != 3) {
                    bt_log(str_at(0x58564c));
                    bt_message(str_at(0x5855e0), name);
                } else {
                    const uint32_t k = static_cast<uint32_t>(s.k);
                    list_foreach_others_48d950(g_node_5d20fc, obj, reinterpret_cast<Cb4>(0x4f1300), w157_i32(s.holes));
                    if (s.holes[0] < k) {
                        bt_log(str_at(0x58568c));
                    } else {
                        for (uint32_t left = k; left != 0; --left) {
                            const uint32_t idx = static_cast<uint32_t>(crt_rand_54e0bf()) % s.holes[0];
                            if (!spawn(obj)) bt_log(str_at(0x5856d4));
                            --s.holes[0];
                            for (uint32_t i = idx; i < s.holes[0]; ++i) s.holes[1 + i] = s.holes[2 + i];
                        }
                    }
                }
            }
        }
        n = next_same_byte_488560(g_node_5d20fc, n);
    } while (n);
    return 0;
}
RE_HOOK(0x4f1330, misscont_spawn_uber_bugholes_4f1330, "81 ec fc 00 00 00 53 55 33 ed");

// Kamerasteuerung je Bild (Zustand 0x5b859c): Bit 2 meldet Bildzeit-Anteile (0x627, 0x62c, 0x62e); Bit 4 und 8 fährt
// die Kamera über die Zeit 0x5b8600 von 0x5b85b4 entlang 0x5b85ec (Länge 0x5b85f8) und dreht per nlerp zu 0x5b85dc;
// am Ende Bit 8 löschen, ggf. Meldung 0x931 und Kamerasteuerung beenden. Rückgabe wie EAX nur bei Aufruf belegt.
// FUNCTION: STTA 0x4f1c20
int __cdecl camera_control_update_4f1c20() {
    float& elapsed = reinterpret_cast<float&>(g_5b85fc);
    uint32_t c = g_5b859c;
    if (c & 2) {
        int t[2];                                                                           // esp+0, esp+4
        t[0] = static_cast<int>(frame_seconds_avg() * reinterpret_cast<float&>(g_5b85a4));  // __ftol
        t[1] = static_cast<int>(frame_seconds_avg() * reinterpret_cast<float&>(g_5b85a8));
        input_dispatch(global_5b7ecc_get(), 0x627, w157_i32(&t[1]), w157_i32(&t[0]));
        const int r = input_dispatch(global_5b7ecc_get(), 0x62c, 0, 0);
        if (static_cast<uint8_t>(g_5b859c) & 0x10) return input_dispatch(global_5b7ecc_get(), 0x62e, 0, 0);
        return r;
    }
    if (!(c & 4)) return 0;
    if (c & 8) {
        elapsed = frame_seconds_avg() + elapsed;
        float v = g_float_one - (g_5b8600 - elapsed) / g_5b8600;
        if (!(v >= g_volume_min))
            v = 0.0f;
        else if (v > g_float_one)
            v = 1.0f;
        float cam[7];  // Position, Quaternion (esp+8 bis esp+0x24)
        quat_nlerp_53cde0(&g_5b85b4[3], g_5b85dc, &cam[3], v);
        cam[0] = g_5b85ec[0] * g_5b85f8 * v + g_5b85b4[0];
        cam[1] = g_5b85ec[1] * g_5b85f8 * v + g_5b85b4[1];
        cam[2] = g_5b85ec[2] * g_5b85f8 * v + g_5b85b4[2];
        if (const int o = global_5b7f18_get())
            memcpy(reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(o)) + 0x18, cam, 28);
        c = g_5b859c;
    }
    if (elapsed >= g_5b8600) {
        c &= 0xfffffff7;
        g_5b859c = c;
        if (c & 0x40) {
            input_dispatch(g_5b7ec8, 0x931, g_5b8604, 0);
            c = g_5b859c;
        }
        if (!(c & 0x80)) return camera_control_end_4f1bc0();
    }
    return 0;
}
RE_HOOK(0x4f1c20, camera_control_update_4f1c20, "8b 0d 9c 85 5b 00 83 ec 24");

// Missionssteuerung: Rückholpunkt unit loggen, Symbol "Sprites/Icons/retrieval.ppm" laden und als Quadrat (Seite
// 2 * 0x55c3ec, Farbe 0xff64ff64) an der Position anlegen (0x53e340); Ergebnis in den Eintrag der Einheit in der
// Tabelle mc+0x794 (je 0x14 Byte, Feld +0xc). Rückgabe 1.
// FUNCTION: STTA 0x4f2360
int __cdecl misscont_add_retrieval_icon_4f2360(int, void* unit, void* mc) {
    int idx = -1;
    const int count = at(mc, 0x7f4);
    for (int i = 0; i < count; ++i)
        if (at<void*>(mc, 0x794 + i * 0x14) == unit) {
            idx = i;
            break;
        }
    bt_log(str_at(0x585888), static_cast<uint8_t*>(unit) + 0x44, static_cast<double>(at<float>(unit, 0x10)),
           static_cast<double>(at<float>(unit, 0x14)), static_cast<double>(at<float>(unit, 0x18)));
    // Stack-Anordnung wie im Original: Handle (esp+0x18), dann 4 Ecken zu je 7 Worten (erstes Wort im Original
    // ungesetzt, hier 0; Farbe, x, y, z, u, v).
    struct {
        int h;
        int v[28];
    } s = {};
    typedef int(__cdecl * LoadFn)(void*, const char*, int*, int);
    uint8_t* const loader = at<uint8_t*>(at<uint8_t*>(display_get(), 0x74), 8);
    at<LoadFn>(loader, 0x7c)(display_get(), str_at(0x58586c), &s.h, 1);
    const float c = g_float_55c3ec;
    const float x0 = at<float>(unit, 0x10) - c;
    const float y1 = at<float>(unit, 0x14) + c;
    const float y0 = at<float>(unit, 0x14) - c;
    const float x1 = at<float>(unit, 0x10) + c;
    const int z = at(unit, 0x18);
    const float corners[4][4] = {
        {x0, y1, 0.0f, 0.0f}, {x0, y0, 0.0f, 1.0f}, {x1, y0, 1.0f, 1.0f}, {x1, y1, 1.0f, 0.0f}};
    for (int k = 0; k < 4; ++k) {
        int* const e = &s.v[k * 7];
        e[1] = static_cast<int>(0xff64ff64);
        memcpy(&e[2], &corners[k][0], 4);
        memcpy(&e[3], &corners[k][1], 4);
        e[4] = z;
        memcpy(&e[5], &corners[k][2], 4);
        memcpy(&e[6], &corners[k][3], 4);
    }
    const int r =
        tess_object_create_53e340(global_5b7f14_get(), s.v, 4, s.h, 20.0f, 0x110, 2, -1, 0, 20.0f, 0, 0, 1.0f, 1.0f);
    at(mc, 0x7a0 + idx * 0x14) = r;
    return 1;
}
RE_HOOK(0x4f2360, misscont_add_retrieval_icon_4f2360, "83 ec 7c 33 c0 53");

// Missionssteuerung "CreateUnit": Einheit anlegen (0x4aeff0, Name sonst zufällig), bei body == 1 Körper über
// Nachricht 0x113 an pos/dir für Besitzer owner erzeugen, Plätze und Rekord rec (0x23c/0x240) übertragen; bei
// create == 1 in einen freien Platz der Tabelle field94+0x164 eintragen. Rückgabe die Einheit (EAX).
// FUNCTION: STTA 0x4f2740
void* __cdecl fn_4f2740(int type, int b, int c, const char* name, const int* pos, const int* dir, uint8_t* owner,
                        int create, int body, int rec) {
    uint8_t* const slots = at<uint8_t*>(global_5b7e90_addr(), 0x94);
    if (!name) name = random_name_4b0280(b);
    uint8_t* const u = static_cast<uint8_t*>(unit_new_named_4aeff0(type, c, b, name));
    slots88_revalidate_4b1560(reinterpret_cast<void*>(static_cast<uintptr_t>(global_5b7e90_field_94_4f0290())), u);
    if (u) at<uint32_t>(u, 0x44) |= 4;
    if (body == 1) {
        int m[16] = {};
        m[10] = 1;
        m[2] = pos[0];
        m[7] = 0;
        m[6] = 0;
        m[3] = pos[1];
        m[5] = 0;
        m[4] = pos[2];
        m[11] = dir[0];
        m[9] = 0;
        m[0] = type;
        m[12] = dir[1];
        m[13] = dir[2];
        m[1] = at(owner, 8);
        m[8] = w157_i32(owner + 0xc);
        uint8_t* const body_obj = dispatch_113_49ade0(m, 0);
        at(u, 0x40) = at(body_obj, 0x10);
        float block[7];
        add_slot_block_4b1470(u, block);
        input_dispatch(at(body_obj, 0xcc), 0x233, w157_i32(block), 0);
        if (rec) {
            if (row_check_4b1050(u, record_with_flags_9_4b0c70(rec))) {
                bt_log(str_at(0x585968));
            } else {
                at(u, 0x88) = rec;
                at(u, 0x8c) = -1;
            }
        }
        if (at(u, 0x88) != -1) input_dispatch(at(body_obj, 0xcc), 0x23c, at(u, 0x88), 0);
        if (at(u, 0x8c) != -1) input_dispatch(at(body_obj, 0xcc), 0x23c, at(u, 0x8c), 0);
        if (at(u, 0x90) != -1) input_dispatch(at(body_obj, 0xcc), 0x240, at(u, 0x90), 0);
        if (at(u, 0x94) != -1) input_dispatch(at(body_obj, 0xcc), 0x240, at(u, 0x94), 0);
    }
    if (create == 1) {
        if (body != 1) {
            bt_fatal(str_at(0x5858ec));
            return u;
        }
        const uint8_t* const table = global_5b7b3c_get();
        const int s = (table[0x94 + type * 0x9c] & 0x10) ? find_free_slot_table23c_4b01b0(slots)
                                                         : find_free_slot_36_4b0050(slots, 0);
        if (s != -1)
            at<uint8_t*>(slots, 0x164 + s * 4) = u;
        else
            bt_fatal(str_at(0x585934));
    }
    return u;
}
RE_HOOK(0x4f2740, fn_4f2740, "83 ec 60 55 56 57");

// ---- Paket w16_6
namespace {
auto* const options_get = re::orig<uint8_t* __cdecl()>(0x402fd0);
auto* const list_init = re::orig<int __cdecl(void*)>(0x53bf30);
auto* const list_free_all = re::orig<int __cdecl(void*)>(0x53bf50);
auto* const list_take_first = re::orig<void* __cdecl(void*)>(0x53c100);
auto* const timer_delete = re::orig<int __cdecl(int)>(0x537560);
auto* const timer_add_537610 = re::orig<int __cdecl(void*, int, int, int)>(0x537610);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, uint32_t, void*, void*)>(0x538140);
auto* const quat_rotate_vec3_53d050 = re::orig<float* __cdecl(const float*, const float*, float*)>(0x53d050);
auto* const quat_to_matrix4_53cb90 = re::orig<void __cdecl(float*, const float*)>(0x53cb90);
auto* const matrix_stack_push_mul_53c870 = re::orig<void* __cdecl(void*, const void*)>(0x53c870);
auto* const stack_top_53c8f0 = re::orig<void* __cdecl(void*)>(0x53c8f0);
auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
auto* const stack64_pop_53c8d0 = re::orig<int __cdecl(void*)>(0x53c8d0);
const float& g_float_55c93c = re::global<const float>(0x55c93c);

int to_i32(const void* p) {
    return static_cast<int>(reinterpret_cast<uintptr_t>(p));
}
float float_from_bits(uint32_t b) {
    float f;
    std::memcpy(&f, &b, sizeof f);
    return f;
}

// fpu_cos(a) * m und fpu_sin(a) * m wie im Original: das x87-Ergebnis wird ungerundet multipliziert.
__declspec(naked) float __cdecl cos_times_4f9f60(float, float) {
    __asm {
        push dword ptr [esp + 4]
        mov eax, 0x53c9d0
        call eax
        add esp, 4
        fmul dword ptr [esp + 8]
        ret
    }
}
__declspec(naked) float __cdecl sin_times_4f9f60(float, float) {
    __asm {
        push dword ptr [esp + 4]
        mov eax, 0x53c9e0
        call eax
        add esp, 4
        fmul dword ptr [esp + 8]
        ret
    }
}

// Eckpunkt der Zeichenfunktion in Tabelle +0xf0 (7 Wörter): 0, Farbe, x, y, z, u, v
struct SphereVertex {
    uint32_t w0;
    uint32_t color;
    float x, y, z, u, v;
};
using QuadDrawFn = int(__cdecl*)(void*, void*, int, int, int, int, int);
}  // namespace

// Ellipsoid aus Vierecken zeichnen: Matrix aus Quaternion (obj+0x2c -> +8) +0x8c und Lage +0x80 auf den Stapel mstack,
// n_rings/2 Ringe ab Breite -1.4907963 (Radius rx * cos, Höhe rz * sin), je n_around Segmente; Texturkoordinate u
// läuft rückwärts, v aufwärts. Jedes Viereck geht transformiert an die Funktion in (dev+0x74 -> +8) +0xf0. Rückgabe wie
// EAX: Ergebnis von stack64_pop_53c8d0.
// FUNCTION: STTA 0x4f9f60
int __cdecl sphere_quads_draw_4f9f60(uint8_t* dev, void* mstack, uint8_t* obj, int, int, int, float rx, float rz,
                                     uint32_t n_around, uint32_t n_rings, int a10, uint32_t color) {
    const float s8 = g_float_one / static_cast<float>(n_around);
    const uint32_t half = n_rings >> 1;
    uint8_t* const table = at<uint8_t*>(at<void*>(dev, 0x74), 8);
    const float s9 = g_float_one / static_cast<float>(half);
    const float d8 = s8 * g_float_55c47c;
    const float d9 = s9 * g_float_55c93c;
    float m[16];
    quat_to_matrix4_53cb90(m, reinterpret_cast<const float*>(at<uint8_t*>(at<void*>(obj, 0x2c), 8) + 0x8c));
    uint8_t* const o = at<uint8_t*>(at<void*>(obj, 0x2c), 8);
    m[12] = at<float>(o, 0x80);
    m[13] = at<float>(o, 0x84);
    m[14] = at<float>(o, 0x88);
    matrix_stack_push_mul_53c870(mstack, m);
    SphereVertex vtx[4];
    for (SphereVertex& p : vtx) {
        p.color = color;
        p.w0 = 0;
    }
    // Das Original hat Platz für 101 Einträge je Tabelle.
    float ring_r[256], ring_z[256], seg_c[256], seg_s[256];
    float ang = float_from_bits(0xbfbed26a);  // -1.4907963
    for (uint32_t i = 0; i < half + 1; ++i) {
        ring_r[i] = cos_times_4f9f60(ang, rx);
        ring_z[i] = sin_times_4f9f60(ang, rz);
        ang = ang + d9;
    }
    ang = 0.0f;
    uint32_t i = 0;
    do {
        seg_c[i] = fpu_cos(ang);
        seg_s[i] = fpu_sin(ang);
        ang = ang + d8;
        ++i;
    } while (i <= n_around);
    float v = 0.0f;
    for (uint32_t j = 0; j < half; ++j) {
        const float r0 = ring_r[j];
        const float z0 = ring_z[j];
        const float r1 = ring_r[j + 1];
        const float z1 = ring_z[j + 1];
        float u = 0.0f;
        if (n_around != 0) {
            const float v1 = v + s9;
            for (uint32_t k = 0; k < n_around; ++k) {
                const float c0 = seg_c[k];
                const float s0 = seg_s[k];
                const float c1 = seg_c[k + 1];
                const float s1 = seg_s[k + 1];
                vtx[0].z = z0;
                vtx[3].z = z1;
                vtx[2].z = z1;
                vtx[1].z = z0;
                vtx[0].v = v;
                vtx[1].v = v;
                vtx[2].v = v1;
                vtx[3].v = v1;
                vtx[0].x = c0 * r0;
                vtx[0].y = s0 * r0;
                vtx[3].x = c0 * r1;
                vtx[3].y = s0 * r1;
                vtx[1].x = c1 * r0;
                vtx[1].y = s1 * r0;
                vtx[2].x = c1 * r1;
                vtx[2].y = s1 * r1;
                const float u_next = u + s8;
                vtx[0].u = g_float_one - u;
                vtx[1].u = g_float_one - u_next;
                vtx[2].u = vtx[1].u;
                vtx[3].u = vtx[0].u;
                for (SphereVertex& p : vtx)
                    vec3_transform(static_cast<const float*>(stack_top_53c8f0(mstack)), &p.x, &p.x);
                at<QuadDrawFn>(table, 0xf0)(dev, vtx, 4, 1, a10, 0, -1);
                u = u_next;
            }
        }
        v = v + s9;
    }
    return stack64_pop_53c8d0(mstack);
}
RE_HOOK(0x4f9f60, sphere_quads_draw_4f9f60, "81 ec 4c 07 00 00 53 55");

// Nachrichtenempfänger der Partikel-Emitter (Zustand st = (obj+0x2c) -> +8: Liste +0 aktiv, +8 frei, +0x10 Partikel
// frei, Timer +0x18, Faktor +0x1c). 1 legt an, 2 räumt ab, 8 setzt den Faktor nach Detailstufe (options+0x18: 0.3, 0.6,
// 1) und ruft für jeden Emitter 0x4fcb10 und 0x4fcc00; 0x1c13 legt einen Emitter (0x94 Byte) aus der Vorlage p4 an und
// gibt ihn zurück; 0x1c14 gibt Emitter p4 frei; 0x1c15 gibt alle mit Flag 0x400 frei; 0x1c16 setzt die Lage p4+0x14 =
// p5. Sonst weiter an 0x538140, Rückgabe dessen Ergebnis.
// FUNCTION: STTA 0x4fc750
int __cdecl emitter_mgr_on_message_4fc750(uint8_t* obj, int a1, uint32_t msg, uint8_t* p4, uint8_t* p5) {
    uint8_t* const st = at<uint8_t*>(at<void*>(obj, 0x2c), 8);
    if (msg > 0x1c13) {
        if (msg == 0x1c14) {
            if (p4) {
                for (uint8_t* n = list_first(p4 + 8); n; n = list_first(p4 + 8))
                    node_move_to_list_10_4fcac0(st, to_i32(p4), n, to_i32(p5));
                list_remove(p4);
                list_push_front(st + 8, p4);
            }
        } else if (msg == 0x1c15) {
            uint8_t* prev = nullptr;
            uint8_t* n = list_first(st);
            while (n) {
                if (at<uint32_t>(n, 0x10) & 0x400) {
                    input_dispatch(to_i32(obj), 0x1c14, to_i32(n), 1);
                    n = prev ? list_next(st, prev) : list_first(st);
                } else {
                    prev = n;
                    n = list_next(st, n);
                }
            }
        } else if (msg == 0x1c16) {
            at(p4, 0x14) = at(p5, 0);
            at(p4, 0x18) = at(p5, 4);
            at(p4, 0x1c) = at(p5, 8);
        }
    } else if (msg == 0x1c13) {
        if (!p4) return 0;
        uint8_t* e = static_cast<uint8_t*>(list_take_first(st + 8));
        if (!e) {
            e = static_cast<uint8_t*>(
                heap_alloc(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(g_main_heap)), 0x94));
            if (!e) return 0;
        }
        list_push_back(st, e);
        for (int k = 0; k < 0x4c; k += 4) at(e, 0x10 + k) = at(p4, k);
        for (int k = 0x4c; k < 0x70; k += 4) at(e, 0x14 + k) = at(p4, k);
        at(e, 0x88) = at(p4, 0x70);
        at(e, 0x5c) = 0;
        at<uint32_t>(e, 0x84) = 0x3f800000;
        at<uint8_t*>(e, 0x90) = st;
        at(e, 0x8c) = 0;
        list_init(e + 8);
        return to_i32(e);
    } else if (msg == 1) {
        list_init(st);
        list_init(st + 8);
        list_init(st + 0x10);
        at<uint32_t>(st, 0x1c) = 0x3f800000;
        at(st, 0x18) = timer_add_537610(obj, 1, 0, 1);
    } else if (msg == 2) {
        for (uint8_t* n = list_first(st); n; n = list_first(st)) input_dispatch(to_i32(obj), 0x1c14, to_i32(n), 1);
        list_free_all(st + 8);
        list_free_all(st + 0x10);
        if (at(st, 0x18) != 0) {
            timer_delete(at(st, 0x18));
            at(st, 0x18) = 0;
        }
    } else if (msg == 8) {
        const int level = at(options_get(), 0x18);
        if (level == 0)
            at<uint32_t>(st, 0x1c) = 0x3e99999a;
        else if (level == 1)
            at<uint32_t>(st, 0x1c) = 0x3f19999a;
        else if (level == 2)
            at<uint32_t>(st, 0x1c) = 0x3f800000;
        for (uint8_t* n = list_first(st); n; n = list_next(st, n)) {
            sound_distance_factor_4fcb10(to_i32(st), n);
            emitter_tick_4fcc00(st, n);
        }
    }
    return message_on_2_release_notify_538140(obj, a1, msg, p4, p5);
}
RE_HOOK(0x4fc750, emitter_mgr_on_message_4fc750, "53 8b 5c 24 08 55 8b 6c 24 14");

// Ein Partikel für Emitter em anlegen (Knoten 0x24 Byte aus owner+0x10 oder dem Heap, hinten an em+8): Lage em+0x14
// (Flag 0x4000: zufällig zwischen +0x14 und +0x20), Werte +0x44 mit Streuung +0x48 und +0x4c, Eintrag über 0x538f00
// (Lage plus Einheitsquaternion), Geschwindigkeit em+0x2c um zufällige Winkel (Streuung +0x38) gedreht und mit +0x3c
// (Streuung +0x40) skaliert, bei Flag 0x20 Feld +0x20 zufällig zwischen +0x78 und +0x7c; Rückruf 0x4fd080. Ohne Eintrag
// geht der Knoten über 0x4fcac0 zurück. Rückgabe wie EAX.
// FUNCTION: STTA 0x4fcd20
void* __cdecl fn_4fcd20(uint8_t* owner, uint8_t* em) {
    uint8_t* p = static_cast<uint8_t*>(list_take_first(owner + 0x10));
    if (!p) {
        p = static_cast<uint8_t*>(heap_alloc(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(g_main_heap)), 0x24));
        if (!p) return nullptr;
    }
    list_push_back(em + 8, p);
    float xf[7] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};  // Lage, Quaternion (0, 0, 0, 1)
    if (at<uint32_t>(em, 0x10) & 0x4000) {
        const float t = static_cast<float>(crt_rand_54e0bf()) * g_float_55c4ac;
        xf[0] = (at<float>(em, 0x20) - at<float>(em, 0x14)) * t + at<float>(em, 0x14);
        xf[1] = (at<float>(em, 0x24) - at<float>(em, 0x18)) * t + at<float>(em, 0x18);
        xf[2] = (at<float>(em, 0x28) - at<float>(em, 0x1c)) * t + at<float>(em, 0x1c);
    } else {
        xf[0] = at<float>(em, 0x14);
        xf[1] = at<float>(em, 0x18);
        xf[2] = at<float>(em, 0x1c);
    }
    float a = at<float>(em, 0x44);
    float b = a;
    if (at<float>(em, 0x48) > g_volume_min) {
        const float t = static_cast<float>(crt_rand_54e0bf()) * g_float_55c4ac;
        a = ((t + t) - g_float_one) * at<float>(em, 0x48) + a;
    }
    if (at<float>(em, 0x4c) > g_volume_min) {
        if (at<uint32_t>(em, 0x10) & 0x100) {
            const float t = static_cast<float>(crt_rand_54e0bf()) * g_float_55c4ac;
            b = ((t + t) - g_float_one) * at<float>(em, 0x4c) + b;
        } else {
            b = a;
        }
    }
    const uint32_t flags = (at<uint32_t>(em, 0x10) & 0x200) ? 0xac8u : 0x100ac8u;
    void* const entry = list_d0_add_entry_538f00(global_5b7f14_get(), at(em, 0x50), reinterpret_cast<const int*>(xf),
                                                 float_bits(a), float_bits(b), 0x3f800000, nullptr, flags);
    at<void*>(p, 8) = entry;
    if (!entry)
        return reinterpret_cast<void*>(static_cast<intptr_t>(node_move_to_list_10_4fcac0(owner, to_i32(em), p, 0)));
    at<uint8_t*>(p, 0x18) = em;
    at(p, 0x1c) = 0;
    float* const vel = reinterpret_cast<float*>(p + 0xc);
    if (at<float>(em, 0x38) > g_volume_min) {
        const float t1 = static_cast<float>(crt_rand_54e0bf()) * g_float_55c4ac;
        const float r1 = ((t1 + t1) - g_float_one) * (at<float>(em, 0x38) * g_float_55c338);
        const float t2 = static_cast<float>(crt_rand_54e0bf()) * g_float_55c4ac;
        const float r2 = ((t2 + t2) - g_float_one) * (at<float>(em, 0x38) * g_float_55c338);
        const float a1 = r1 * x7_const_55c308;
        float qa[4];
        qa[0] = fpu_sin(a1);
        qa[1] = 0.0f;
        qa[2] = 0.0f;
        qa[3] = fpu_cos(a1);
        const float a2 = r2 * x7_const_55c308;
        float qb[4];
        qb[0] = 0.0f;
        qb[1] = fpu_sin(a2);
        qb[2] = 0.0f;
        qb[3] = fpu_cos(a2);
        float q[4];
        quat_mul_53cef0(qa, qb, q);
        quat_rotate_vec3_53d050(q, reinterpret_cast<const float*>(em + 0x2c), vel);
    } else {
        at(p, 0xc) = at(em, 0x2c);
        at(p, 0x10) = at(em, 0x30);
        at(p, 0x14) = at(em, 0x34);
    }
    float s = at<float>(em, 0x3c);
    if (at<float>(em, 0x40) > g_volume_min) {
        const float t = static_cast<float>(crt_rand_54e0bf()) * g_float_55c4ac;
        s = ((t + t) - g_float_one) * at<float>(em, 0x40) + s;
    }
    vel[0] = s * vel[0];
    vel[1] = s * vel[1];
    vel[2] = s * vel[2];
    if (at<uint8_t>(em, 0x10) & 0x20) {
        const float t = static_cast<float>(crt_rand_54e0bf()) * g_float_55c4ac;
        at<float>(p, 0x20) = (at<float>(em, 0x7c) - at<float>(em, 0x78)) * t + at<float>(em, 0x78);
    }
    return fields58_5c_set_538ee0(at<void*>(p, 8), 0x4fd080, to_i32(p));
}
RE_HOOK(0x4fcd20, fn_4fcd20, "83 ec 50 53 8b 5c 24 58 56 57");

// ---- Paket w17_5 ----
namespace {
auto* const ray_vs_bounds_54a280 =
    re::orig<int __cdecl(int g, const float* origin, const float* dir, float dist, void* out, float* d2)>(0x54a280);
const float& g_5b7ba0 = re::global<const float>(0x5b7ba0);
const float& g_5b7ba4 = re::global<const float>(0x5b7ba4);
const float& g_5b7ba8 = re::global<const float>(0x5b7ba8);
const float& g_5b86a4 = re::global<const float>(0x5b86a4);
const float& g_5b7e80 = re::global<const float>(0x5b7e80);
const float& g_5b7e7c = re::global<const float>(0x5b7e7c);
const uint32_t& g_5b86b8 = re::global<const uint32_t>(0x5b86b8);

// Ruft 0x54e29a (CRT-Intrinsic über __cintrindisp2, x87-Operanden ST1 = a, ST0 = b) und liefert ST0 als float.
float call_cintrindisp2_54e29a(float a, float b) {
    float r;
    __asm {
        fld a
        fld b
        mov eax, 0x54e29a
        call eax
        fstp r
    }
    return r;
}

// Eckpunkt für tess_object_create_53e340 (0x1c Byte).
struct DecalVertex {
    uint32_t zero;
    uint32_t color;
    float x, y, z, u, v;
};
}  // namespace

// Callback 0x4f0750 (eingetragen von init_globals_5b7ba0_4f0b40): die vier Dreiecke in 0x5b86c8 freigeben und vom
// Objekt (self+0x54 -> +8, Matrix +0x1c, Winkel +0xa0) einen Strahl der Länge 0x5b7ba0 werfen (0x54a280). Bei Treffer
// ein Quadrat der halben Kantenlänge 0x5b7ba4 um den Trefferpunkt als vier Dreiecke mit der Mitte anlegen (Textur
// 0x5b7bb0, UV aus 0x54e29a mit 0x5b7e80, mal 0x5b86a4, Alpha der Mitte nach Abstand zwischen 0x5b7ba8 und 0x5b7ba0).
// Rückgabe 1. x87-Zwischenwerte als double (entspricht 53-Bit-Genauigkeit).
// FUNCTION: STTA 0x4f0750
int __cdecl ground_decal_update_4f0750(void* self) {
    for (int* s = g_5b86c8; s < g_5b86c8 + 4; ++s) {
        if (*s != 0) {
            tess_node_recycle_53e5b0(reinterpret_cast<uint8_t*>(*s));
            *s = 0;
        }
    }
    uint8_t* const o = at<uint8_t*>(at<uint8_t*>(self, 0x54), 8);
    const float* const mat = reinterpret_cast<const float*>(o + 0x1c);
    const float ang = at<float>(o, 0xa0);
    float dir_local[3];
    dir_local[0] = 0.0f;
    dir_local[1] = -fpu_sin(ang);
    dir_local[2] = -fpu_cos(ang);
    const float zero[3] = {0.0f, 0.0f, 0.0f};
    float dir[3];
    float origin[3];
    matrix_transform_vec3_53c7d0(mat, dir_local, dir);
    vec3_transform(mat, zero, origin);
    const float range = g_5b7ba0;
    float d2 = static_cast<float>(static_cast<double>(range) * static_cast<double>(range));
    float hit[3];
    if (!ray_vs_bounds_54a280(global_5b7f14_get(), origin, dir, range, hit, &d2)) return 1;

    // Ecken V0..V3 und Mitte (Stapel 0x18 bis 0x50 im Original)
    const double c = g_5b7ba4;
    const double hx = hit[0];
    const double hy = hit[1];
    float v[4][3] = {
        {static_cast<float>(hx + c), static_cast<float>(hy - c), hit[2]},
        {static_cast<float>(hx + c), static_cast<float>(hy + c), hit[2]},
        {static_cast<float>(hx - c), static_cast<float>(hy + c), hit[2]},
        {static_cast<float>(hx - c), static_cast<float>(hy - c), hit[2]},
    };
    // UV: V0 über 0x54e29a, die anderen um denselben Versatz verschoben (du bleibt ungerundet, dv als float)
    const float f = g_5b7e80;
    float uv[5][2];
    uv[0][0] = call_cintrindisp2_54e29a(v[0][0], f);
    uv[0][1] = call_cintrindisp2_54e29a(v[0][1], f);
    const double du = static_cast<double>(v[0][0]) - static_cast<double>(uv[0][0]);
    const float dv = static_cast<float>(static_cast<double>(v[0][1]) - static_cast<double>(uv[0][1]));
    for (int i = 1; i < 4; ++i) {
        uv[i][0] = static_cast<float>(static_cast<double>(v[i][0]) - du);
        uv[i][1] = static_cast<float>(static_cast<double>(v[i][1]) - static_cast<double>(dv));
    }
    uv[4][0] = static_cast<float>(static_cast<double>(hit[0]) - du);
    uv[4][1] = static_cast<float>(static_cast<double>(hit[1]) - static_cast<double>(dv));
    for (int i = 0; i < 5; ++i) {
        uv[i][0] = static_cast<float>(static_cast<double>(g_5b86a4) * static_cast<double>(uv[i][0]));
        uv[i][1] = static_cast<float>(static_cast<double>(g_5b86a4) * static_cast<double>(uv[i][1]));
    }
    // Alpha: Abstand^2 auf [0x5b7ba8^2, 0x5b7ba0^2] abbilden (unter der Untergrenze oder NaN: Untergrenze)
    const double rmin2 = static_cast<double>(g_5b7ba8) * static_cast<double>(g_5b7ba8);
    if (!(static_cast<double>(d2) >= rmin2)) d2 = static_cast<float>(rmin2);
    const double rmax2 = static_cast<double>(g_5b7ba0) * static_cast<double>(g_5b7ba0);
    const float t = static_cast<float>((static_cast<double>(d2) - rmin2) / (rmax2 - rmin2));
    const int alpha =
        static_cast<int>((static_cast<double>(g_float_one) - static_cast<double>(t)) * static_cast<double>(g_5b7e7c));
    const uint32_t rgb = g_5b86b8;
    DecalVertex tri[3];
    tri[0] = {0, (static_cast<uint32_t>(alpha) << 24) | rgb, hit[0], hit[1], hit[2], uv[4][0], uv[4][1]};
    tri[1].zero = 0;
    tri[1].color = rgb;
    tri[2].zero = 0;
    tri[2].color = rgb;
    // Dreiecke (Mitte, V3, V0), (Mitte, V0, V1), (Mitte, V1, V2), (Mitte, V2, V3)
    for (int i = 0; i < 4; ++i) {
        const int a = (i + 3) & 3;
        tri[1].x = v[a][0];
        tri[1].y = v[a][1];
        tri[1].z = v[a][2];
        tri[1].u = uv[a][0];
        tri[1].v = uv[a][1];
        tri[2].x = v[i][0];
        tri[2].y = v[i][1];
        tri[2].z = v[i][2];
        tri[2].u = uv[i][0];
        tri[2].v = uv[i][1];
        g_5b86c8[i] = tess_object_create_53e340(global_5b7f14_get(), tri, 3, g_5b7bb0, 0.0f, 0x10, 2, -1, 0, 1000.0f, 0,
                                                0, 1.0f, 1.0f);
    }
    return 1;
}
RE_HOOK(0x4f0750, ground_decal_update_4f0750, "55 8b ec 83 e4 f8 81 ec 1c 01 00 00");

// ---- Welle 21, Paket 0: Funktionen mit Sprungtabellen als naked asm 1:1 ----
namespace {
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);  // Argument in ST0, Ergebnis in EDX:EAX
auto* const global_5b7e88_nonzero = re::orig<int __cdecl()>(0x4effe0);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);
}  // namespace

// FSOUND-Sample abspielen: Standardwerte holen, Lautstärke = Eintrag +0x10 mal Faktor (__ftol), bei Position 3D
// (Abstand zum Hörer 0x4f0090 gegen Reichweite) sonst 2D; Kanal in g_samples eintragen. Rückgabe: Kanal, -1 oder 1 (Ton
// aus). Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur
// DS-Präfix, call über Zeiger bzw. direkt und Sprungtabellen als cmp/je-Kette).
// FUNCTION: STTA 0x4f4910
__declspec(naked) int __cdecl sound_sample_play_4f4910(int, int, int, void*, int, int) {
    __asm {
        sub esp, 0x34
        mov eax, dword ptr ds:[0x5baf34]
        push ebx
        push ebp
        push esi
        push edi
        mov edi, 0x1
        test eax, eax
        mov dword ptr [esp + 0x10], edi
        jnz L_4f4933
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x34
        ret
    L_4f4933:
        mov ebx, dword ptr [esp + 0x48]
        lea eax, dword ptr [esp + 0x18]
        lea ecx, dword ptr [esp + 0x48]
        push eax
        lea edx, dword ptr [esp + 0x20]
        push ecx
        lea eax, dword ptr [esp + 0x1c]
        push edx
        push eax
        push ebx
        call dword ptr ds:[0x55c28c]
        mov esi, dword ptr [esp + 0x54]
        fild dword ptr [esi + 0x10]
        fmul dword ptr [esp + 0x5c]
        call dword ptr [__ftol]
        fld dword ptr [esp + 0x50]
        fcomp dword ptr ds:[0x55c324]
        mov ebp, eax
        mov dword ptr [esp + 0x20], 0x0
        mov dword ptr [esp + 0x24], 0x0
        mov dword ptr [esp + 0x28], 0x0
        fnstsw ax
        test ah, 0x40
        jnz L_4f4a4a
        call dword ptr [global_5b7e88_nonzero]
        cmp eax, edi
        jnz L_4f4a3d
        mov eax, dword ptr [esp + 0x58]
        cmp eax, edi
        mov edi, dword ptr [esp + 0x4c]
        jnz L_4f4a1b
        test edi, edi
        jz L_4f4a1b
        call dword ptr [global_5b7f18_get]
        test eax, eax
        jz L_4f4a1b
        call dword ptr [global_5b7f18_get]
        fld dword ptr [eax + 0x18]
        fsub dword ptr [edi]
        fstp dword ptr [esp + 0x38]
        call dword ptr [global_5b7f18_get]
        fld dword ptr [eax + 0x1c]
        fsub dword ptr [edi + 0x4]
        fstp dword ptr [esp + 0x3c]
        call dword ptr [global_5b7f18_get]
        fld dword ptr [eax + 0x20]
        fsub dword ptr [edi + 0x8]
        fld st
        fmul st, st(1)
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x3c]
        push ecx
        faddp st(1), st
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x3c]
        faddp st(1), st
        fstp dword ptr [esp]
        fstp st
        call dword ptr [sqrt_guarded_53c9f0]
        fcomp dword ptr [esp + 0x54]
        add esp, 0x4
        fnstsw ax
        test ah, 0x41
        jnz L_4f4a1b
        pop edi
        pop esi
        pop ebp
        or eax, 0xffffffff
        pop ebx
        add esp, 0x34
        ret
    L_4f4a1b:
        mov dword ptr [esp + 0x20], 0x0
        mov dword ptr [esp + 0x24], 0x0
        mov dword ptr [esp + 0x28], 0x0
        mov dword ptr [esp + 0x10], 0x0
        jmp L_4f4a4e
    L_4f4a3d:
        push 0x586bb4
        call dword ptr [bt_fatal]
        add esp, 0x4
    L_4f4a4a:
        mov edi, dword ptr [esp + 0x4c]
    L_4f4a4e:
        test edi, edi
        jz L_4f4aeb
        fld dword ptr [edi]
        mov ecx, dword ptr [edi + 0x4]
        mov edx, dword ptr [edi + 0x8]
        fchs
        fstp dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], ecx
        mov dword ptr [esp + 0x34], edx
    L_4f4a6c:
        mov ecx, dword ptr [esp + 0x48]
        lea edx, dword ptr [esp + 0x20]
        lea eax, dword ptr [esp + 0x2c]
        push edx
        mov edx, dword ptr [esp + 0x18]
        push eax
        push ecx
        push ebp
        push edx
        push ebx
        push -0x1
        call dword ptr ds:[0x55c244]
    L_4f4a8a:
        mov ebp, eax
        test ebp, ebp
        jl L_4f4b66
        mov edi, ebp
        and ebp, 0xfff
        push ebp
        lea eax, dword ptr [ebp + ebp*8]
        lea ecx, dword ptr [ebp + eax*2]
        lea ebx, dword ptr [ecx*4 + 0x5cdd60]
        call sample_stop_4f4c70
        mov dword ptr [ebx], edi
        lea edi, dword ptr [ebx + 0x28]
        mov ecx, 0x8
        mov dword ptr [ebx + 0x24], esi
        rep movsd
        mov ecx, dword ptr [esp + 0x50]
        xor edx, edx
        add esp, 0x4
        cmp ecx, edx
        mov dword ptr [ebx + 0x4], 0x1
        lea eax, dword ptr [ebx + 0xc]
        jz L_4f4b41
        mov edi, dword ptr [ecx]
        mov esi, eax
        mov dword ptr [esi], edi
        mov edi, dword ptr [ecx + 0x4]
        mov dword ptr [esi + 0x4], edi
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esi + 0x8], ecx
        jmp L_4f4b49
    L_4f4aeb:
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x2c], 0x0
        cmp eax, 0x1
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x20], 0x0
        mov dword ptr [esp + 0x24], 0x0
        mov dword ptr [esp + 0x28], 0x0
        jnz L_4f4a6c
        mov eax, dword ptr [esp + 0x48]
        mov ecx, dword ptr [esp + 0x14]
        push eax
        push ebp
        push ecx
        push ebx
        push -0x1
        call dword ptr ds:[0x55c248]
        jmp L_4f4a8a
    L_4f4b41:
        mov dword ptr [eax], edx
        mov dword ptr [ebx + 0x10], edx
        mov dword ptr [ebx + 0x14], edx
    L_4f4b49:
        mov esi, dword ptr [eax]
        lea ecx, dword ptr [ebx + 0x18]
        mov dword ptr [ebx + 0x8], 0xffffffff
        mov dword ptr [ebx + 0x48], edx
        mov dword ptr [ecx], esi
        mov esi, dword ptr [eax + 0x4]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x4], esi
        mov dword ptr [ecx + 0x8], eax
    L_4f4b66:
        pop edi
        mov eax, ebp
        pop esi
        pop ebp
        pop ebx
        add esp, 0x34
        ret
    }
}
RE_HOOK(0x4f4910, sound_sample_play_4f4910, "83 ec 34 a1 34 af 5b 00");
