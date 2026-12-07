// Nachbauten aus dem Adressbereich 0x4f0000 bis 0x4fffff (Welle 15, Paket 8; die übrigen stehen in text_4f.cpp),
// Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const vec3_dist_sq_53c960 = re::orig<double __cdecl(const float*, const float*)>(0x53c960);  // Ergebnis in ST0
auto* const sample_stop_4f4c70 = re::orig<void __cdecl(int)>(0x4f4c70);
auto* const misscont_lock_rzone_4f3290 = re::orig<void __cdecl(uint8_t*)>(0x4f3290);
auto* const input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
auto* const global_5b7f18_get = re::orig<int __cdecl()>(0x4f0090);
auto* const sound_play_plain_volume_4f4c10 = re::orig<int __cdecl(int, const void*)>(0x4f4c10);
auto* const missioncont_count_unit_4f3470 = re::orig<int __cdecl(uint8_t*, int)>(0x4f3470);
auto* const owner_flag28_bit8_4aded0 = re::orig<int __cdecl(int)>(0x4aded0);
auto* const owner_flag28_bit7_4adea0 = re::orig<int __cdecl(int)>(0x4adea0);
auto* const locale_get_string = re::orig<const char* __cdecl(int)>(0x401730);
auto* const send_72b_4add70 = re::orig<int __cdecl(const char*, int)>(0x4add70);
auto* const bt_fatal = re::orig<void __cdecl(const char*, ...)>(0x531f30);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const sound_effect_path_4f4170 = re::orig<const char* __cdecl(int)>(0x4f4170);
auto* const sound_path_from_table_4f41e0 = re::orig<const char* __cdecl(uint8_t*, int)>(0x4f41e0);
auto* const locale_current = re::orig<const char** __cdecl()>(0x4017d0);  // erstes Feld: Endung der Sprache
auto* const locale_find_by_ext = re::orig<int __cdecl(const char*)>(0x401960);
// Pfad zerlegen (Pfad, Laufwerk, Ordner, Name, Endung) und wieder zusammensetzen (Ziel, Laufwerk, Ordner, Name, Endung)
auto* const crt_splitpath_54e9f3 = re::orig<void __cdecl(const char*, char*, char*, char*, char*)>(0x54e9f3);
auto* const crt_makepath_54d460 =
    re::orig<void __cdecl(char*, const char*, const char*, const char*, const char*)>(0x54d460);
auto* const va_format = re::orig<const char* __cdecl(const char*, ...)>(0x533ff0);
auto* const global_5b1910_get = re::orig<int __cdecl()>(0x402da0);
auto* const string_draw_5386a0 = re::orig<int __cdecl(int, int, const char*, float, float, float, uint32_t)>(0x5386a0);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const height_raise_z_4fc030 = re::orig<void __cdecl(float*)>(0x4fc030);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const light_entry_add_53ed30 = re::orig<void* __cdecl(int, const float*, float, uint32_t, int, int)>(0x53ed30);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const float*, uint32_t, uint32_t, uint32_t, const int*, uint32_t)>(0x538f00);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);

// FMOD über die Importtabelle
auto& fsound_sample_load_wav = re::global<int(__stdcall*)(int, const char*, uint32_t)>(0x55c250);
auto& fsound_sample_set_min_max_distance = re::global<signed char(__stdcall*)(int, uint32_t, uint32_t)>(0x55c254);
auto& fsound_sample_get_defaults = re::global<signed char(__stdcall*)(int, int*, int*, int*, int*)>(0x55c28c);
auto& fsound_sample_set_defaults = re::global<signed char(__stdcall*)(int, int, int, int, int)>(0x55c238);
auto& fsound_get_num_hardware_channels = re::global<int(__stdcall*)()>(0x55c2b4);
auto& fsound_is_playing = re::global<char(__stdcall*)(int)>(0x55c23c);
auto& fsound_get_priority = re::global<int(__stdcall*)(int)>(0x55c27c);
auto& fsound_get_volume = re::global<int(__stdcall*)(int)>(0x55c280);

int& g_sound_enabled = re::global<int>(0x5baf34);
int& g_table_count_5b8684 = re::global<int>(0x5b8684);
int& g_5b8688 = re::global<int>(0x5b8688);  // Kanal des Sounds 0x32b, -1 ohne
int& g_5b7ec8 = re::global<int>(0x5b7ec8);
int& g_5ba074 = re::global<int>(0x5ba074);  // Samples der Soundeffekte, 0x32c Stück
uint8_t& g_597c7c =
    re::global<uint8_t>(0x597c7c);          // je Soundeffekt 0x20 Byte: +0 Flags, +8 Priorität, +0x10 Mindestabstand
int& g_5b87e4 = re::global<int>(0x5b87e4);  // Sprach-Samples, Abstand 0x28 Byte je Eintrag der Tabelle
uint8_t*& g_5a3398 = re::global<uint8_t*>(0x5a3398);  // Zeiger auf die Sprachtabellen (je Eintrag 0x20 Byte, +4 Flags)
const float& const_55c8b0 = re::global<const float>(0x55c8b0);
const float& g_5b92ac = re::global<const float>(0x5b92ac);
const float& g_volume_plain = re::global<const float>(0x5b86d8);
const float& g_volume_flag4 = re::global<const float>(0x5b86dc);
const float& g_volume_channels = re::global<const float>(0x5b9f64);
const float& g_float_55c4ac = re::global<const float>(0x55c4ac);
const float& g_float_55c47c = re::global<const float>(0x55c47c);
const float& add = re::global<const float>(0x55c524);
const float& const_55c52c = re::global<const float>(0x55c52c);
const float& g_float_55c43c = re::global<const float>(0x55c43c);

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
const char* str(uintptr_t a) {
    return reinterpret_cast<const char*>(a);
}
void append(char* d, const char* s) {
    memcpy(d + strlen(d), s, strlen(s) + 1);
}

// Tabelle ab 0x5b8620, Einträge zu 0x14 Byte: +0 Flags, +4 Knoten, +8 Wert, +0xc Zustand
uint8_t* table_entry_5b8620(int i) {
    return reinterpret_cast<uint8_t*>(0x5b8620) + i * 0x14;
}

// x87 wie im Original (Zwischenwerte in Erweiterung, eine Rundung beim FSTP)
float x87_int_mul2(int v, float a, float b) {  // v * a * b
    float r;
    __asm {
        fild dword ptr [v]
        fmul a
        fmul b
        fstp r
    }
    return r;
}
float x87_int_add_mul(int v, float a, float m) {  // (v + a) * m
    float r;
    __asm {
        fild dword ptr [v]
        fadd a
        fmul m
        fstp r
    }
    return r;
}
float x87_int_add(int v, float a) {  // v + a
    float r;
    __asm {
        fild dword ptr [v]
        fadd a
        fstp r
    }
    return r;
}

// Name eines Sounds auf die Sprache umstellen: Endung der Sprache an den Dateinamen hängen (0x561040 dazwischen), über
// va_format
const char* localized_sound_path(const char* name) {
    char drive[16], dir[256], fname[256], ext[256], out[260];
    crt_splitpath_54e9f3(name, drive, dir, fname, ext);
    append(fname, str(0x561040));
    append(fname, *locale_current());
    crt_makepath_54d460(out, drive, dir, fname, ext);
    return va_format(out);
}
}  // namespace

// Zustand s des Eintrags i (+0xc) setzen. Bei Änderung und aktivem Eintrag (Bit 0): Besitzerbits 8/7 setzen, Sound
// 0x32b starten oder stoppen und den Text 0x1dc + (s - 1) über send_72b_4add70 zeigen (s 1 bis 5; s 0 nur die Bits).
// Rückgabe wie EAX: i, bei s 0 das Ergebnis von owner_flag28_bit7_4adea0, sonst das von send_72b_4add70.
// FUNCTION: STTA 0x4f3020
int __cdecl table_entry_set_state_4f3020(int i, int s) {
    uint8_t* e = table_entry_5b8620(i);
    if (at(e, 0xc) == s) return i;
    int r = i;
    if ((at<uint8_t>(e, 0) & 1) && static_cast<uint32_t>(s) <= 5) {
        int text = 0;
        switch (s) {
            case 0:
                owner_flag28_bit8_4aded0(0);
                r = owner_flag28_bit7_4adea0(0);
                break;
            case 1:
                owner_flag28_bit8_4aded0(0);
                owner_flag28_bit7_4adea0(1);
                if (g_5b8688 != -1) {
                    sample_stop_4f4c70(g_5b8688);
                    g_5b8688 = -1;
                }
                text = 0x1dc;
                break;
            case 2:
                owner_flag28_bit8_4aded0(0);
                owner_flag28_bit7_4adea0(1);
                g_5b8688 =
                    sound_play_plain_volume_4f4c10(0x32b, reinterpret_cast<const void*>(global_5b7f18_get() + 0x18));
                text = 0x1dd;
                break;
            case 3:
                owner_flag28_bit8_4aded0(1);
                owner_flag28_bit7_4adea0(1);
                if (g_5b8688 != -1) {
                    sample_stop_4f4c70(g_5b8688);
                    g_5b8688 = -1;
                }
                text = 0x1de;
                break;
            case 4:
                owner_flag28_bit8_4aded0(0);
                owner_flag28_bit7_4adea0(0);
                text = 0x1df;
                break;
            default:  // 5
                owner_flag28_bit8_4aded0(0);
                owner_flag28_bit7_4adea0(1);
                text = 0x1e0;
                break;
        }
        if (text) r = send_72b_4add70(locale_get_string(text), 1);
    }
    at(e, 0xc) = s;
    return r;
}
RE_HOOK(0x4f3020, table_entry_set_state_4f3020, "8b 44 24 04 56 57 8b 7c 24 10");

// Alle Einträge der Tabelle ab 0x5b8620 mit Knoten (+4) und Bit 2 durchgehen. Aktive (Bit 0): ohne Bit 1 Bit 3 je nach
// Abstand der Einheit (send_11a_49ad60 auf global_5b7e90 +0x1f4 +0x40) zum Knoten +0x10 (> 0x55c8b0: löschen, sonst
// setzen, NaN setzt), dann Zustand über Bit 5/4/3 und Wert +8 wählen (5, 4, 2/3, sonst 1). Inaktive: Wert > 0 startet
// Sound 0x32b, sonst einmalig (Bit 6) Sound stoppen, Zone sperren und 0x937 an g_5b7ec8 schicken. Rückgabe wie EAX:
// Anzahl.
// FUNCTION: STTA 0x4f2ea0
int __cdecl table_entries_update_4f2ea0() {
    for (int i = 0; i < g_table_count_5b8684; ++i) {
        uint8_t* e = table_entry_5b8620(i);
        if (!at(e, 4)) continue;
        const uint32_t fl = at<uint32_t>(e, 0);
        if (!(fl & 4)) continue;
        if (fl & 1) {
            if (fl & 2) {
                table_entry_set_state_4f3020(i, 1);
                continue;
            }
            const int g = global_5b7e90_field_94_4f0290();
            uint8_t* u =
                static_cast<uint8_t*>(send_11a_49ad60(at(at<uint8_t*>(reinterpret_cast<void*>(g), 0x1f4), 0x40)));
            if (u) {
                const double d = vec3_dist_sq_53c960(reinterpret_cast<const float*>(u + 0x20),
                                                     reinterpret_cast<const float*>(at<uint8_t*>(e, 4) + 0x10));
                if (d > const_55c8b0)
                    at<uint32_t>(e, 0) &= ~8u;
                else
                    at<uint32_t>(e, 0) |= 8;
            }
            const uint32_t f2 = at<uint32_t>(e, 0);
            if (f2 & 0x20) {
                table_entry_set_state_4f3020(i, 5);
                missioncont_count_unit_4f3470(at<uint8_t*>(e, 4), 1);
            } else if (f2 & 0x10) {
                table_entry_set_state_4f3020(i, 4);
            } else if (f2 & 8) {
                table_entry_set_state_4f3020(i, at(e, 8) > 0 ? 2 : 3);
            } else {
                table_entry_set_state_4f3020(i, 1);
            }
        } else if (at(e, 8) > 0) {
            if (g_5b8688 == -1)
                g_5b8688 =
                    sound_play_plain_volume_4f4c10(0x32b, reinterpret_cast<const void*>(global_5b7f18_get() + 0x18));
        } else if (!(fl & 0x40)) {
            if (g_5b8688 != -1) {
                sample_stop_4f4c70(g_5b8688);
                g_5b8688 = -1;
            }
            at<uint32_t>(e, 0) |= 0x40;
            misscont_lock_rzone_4f3290(at<uint8_t*>(e, 4));
            if (g_5b7ec8) input_dispatch(g_5b7ec8, 0x937, at(e, 4), 0);
        }
    }
    return g_table_count_5b8684;
}
RE_HOOK(0x4f2ea0, table_entries_update_4f2ea0, "a1 84 86 5b 00 57 33 ff");

// Soundeffekt id (unter 0x32c) laden, falls noch nicht geschehen: zuerst die Sprachfassung (wenn es zur Sprache eine
// Endung gibt), sonst der normale Pfad; Flags +0 des Eintrags 0x597c7c. Mit Flag 0x1000 Mindest-/Höchstabstand
// (+0x10, 1e9) und Vorgaben (Priorität 0xe6 bei Flag 2, sonst +8) setzen. 0 bei ungültiger id oder Ladefehler
// (bt_fatal), sonst 1 (auch ohne Sound).
// FUNCTION: STTA 0x4f42d0
int __cdecl sound_effect_load_4f42d0(int id) {
    if (!g_sound_enabled) return 1;
    if (id >= 0x32c) {
        bt_fatal(str(0x586b38), id);
        return 0;
    }
    int* const slot = &g_5ba074 + id;
    if (*slot) return 1;
    const char* name = sound_effect_path_4f4170(id);
    if (locale_find_by_ext(*locale_current())) name = localized_sound_path(name);
    uint8_t* const d = &g_597c7c + id * 0x20;
    *slot = fsound_sample_load_wav(-1, name, at<uint32_t>(d, 0));
    if (!*slot) {
        const uint32_t fl = at<uint32_t>(d, 0);
        const char* path = sound_effect_path_4f4170(id);
        *slot = fsound_sample_load_wav(-1, path, fl);
        if (!*slot) {
            bt_fatal(str(0x586b0c), sound_effect_path_4f4170(id));
            return 0;
        }
    }
    if (!(at<uint32_t>(d, 0) & 0x1000)) return 1;
    fsound_sample_set_min_max_distance(*slot, at<uint32_t>(d, 0x10), 0x4e6e6b28);
    int freq = 0, vol = 0, pan = 0, pri = 0;
    if (!fsound_sample_get_defaults(*slot, &freq, &vol, &pan, &pri)) {
        bt_log(str(0x586ad8), sound_effect_path_4f4170(id));
        return 1;
    }
    const int prio = (at<uint8_t>(d, 0) & 2) ? 0xe6 : at(d, 8);
    if (!fsound_sample_set_defaults(*slot, freq, vol, pan, prio)) bt_log(str(0x586aa4), sound_effect_path_4f4170(id));
    return 1;
}
RE_HOOK(0x4f42d0, sound_effect_load_4f42d0, "a1 34 af 5b 00 81 ec 14 04 00 00");

// Die 0x44 Sprach-Samples der Gruppe k laden (Tabelle 0x5a3398[k], Slots ab 0x5b87e4 + 4 * k im Abstand 0x28), soweit
// noch leer und mit Pfad; Sprachfassung wie bei 0x4f42d0. Mit Flag 0x1000 Abstand 10 bis 1e9. 0 bei Ladefehler,
// sonst 1.
// FUNCTION: STTA 0x4f45d0
int __cdecl voice_samples_load_4f45d0(int k) {
    if (!g_sound_enabled) return 1;
    int* slot = &g_5b87e4 + k;
    for (int j = 0; j < 0x44; ++j, slot += 10) {
        if (*slot) continue;
        uint8_t* const tbl = (&g_5a3398)[k];
        if (!sound_path_from_table_4f41e0(tbl, j)) continue;
        const char* name = sound_path_from_table_4f41e0(tbl, j);
        if (locale_find_by_ext(*locale_current())) name = localized_sound_path(name);
        *slot = fsound_sample_load_wav(-1, name, at<uint32_t>(tbl, j * 0x20 + 4));
        if (!*slot) {
            const uint32_t fl = at<uint32_t>(tbl, j * 0x20 + 4);
            const char* path = sound_path_from_table_4f41e0(tbl, j);
            *slot = fsound_sample_load_wav(-1, path, fl);
            if (!*slot) {
                bt_fatal(str(0x586b5c), sound_path_from_table_4f41e0(tbl, j));
                return 0;
            }
        }
        if (at<uint32_t>(tbl, j * 0x20 + 4) & 0x1000) fsound_sample_set_min_max_distance(*slot, 0x41200000, 0x4e6e6b28);
    }
    return 1;
}
RE_HOOK(0x4f45d0, voice_samples_load_4f45d0, "a1 34 af 5b 00 81 ec 10 04 00 00");

// Sound-Debuganzeige: Lautstärken MASTER/SFX/MUSIC/DIALOGUE und für 32 Kanäle ab der Zahl der Hardwarekanäle Zustand,
// Lautstärke und Priorität, je eine Zeile (Höhe aus global_5b1910). Rückgabe: Ergebnis der letzten Zeichenfunktion.
// FUNCTION: STTA 0x4f5440
int __cdecl sound_debug_draw_4f5440(int target) {
    const float h = static_cast<float>(*reinterpret_cast<int*>(global_5b1910_get()));
    int ch = fsound_get_num_hardware_channels();
    const char* s = va_format(str(0x586e4c), static_cast<double>(g_5b92ac));
    string_draw_5386a0(target, global_5b1910_get(), s, 0.0f, 0.0f, 1.0f, 0xffffffff);
    s = va_format(str(0x586e40), static_cast<double>(g_volume_plain));
    string_draw_5386a0(target, global_5b1910_get(), s, 0.0f, h, 1.0f, 0xffffffff);
    float y = h + h;
    s = va_format(str(0x586e30), static_cast<double>(g_volume_channels));
    string_draw_5386a0(target, global_5b1910_get(), s, 0.0f, y, 1.0f, 0xffffffff);
    y = y + h;
    s = va_format(str(0x586e20), static_cast<double>(g_volume_flag4));
    string_draw_5386a0(target, global_5b1910_get(), s, 0.0f, y, 1.0f, 0xffffffff);
    y = y + h;
    int r = 0;
    for (int n = 0x20; n; --n, ++ch) {
        const char* state = fsound_is_playing(ch) ? str(0x586e1c) : str(0x586e18);
        const int pri = fsound_get_priority(ch);
        const int vol = fsound_get_volume(ch);
        s = va_format(str(0x586e00), ch, state, vol, pri);
        r = string_draw_5386a0(target, global_5b1910_get(), s, 0.0f, y, 1.0f, 0xffffffff);
        y = y + h;
    }
    return r;
}
RE_HOOK(0x4f5440, sound_debug_draw_4f5440, "51 53 55 56 57 e8 56 d9 f0 ff");

// Effekt an einer Zufallsposition um die Kamera (global_5b7f18 +0x18): Winkel rand * 0x55c4ac * 0x55c47c, Abstand
// rand % 50 + 0x55c524, auf Bodenhöhe; Licht (30, 0xff647dff) in +0x30, Listeneintrag mit einer von drei Arten
// (+0/+4/+8 zufällig) in +0x14; Position in +0x18 (z + 0x55c52c - 0x55c43c), +0x24 = 15, +0x28 = 50, +0xc = 1. Rückgabe
// wie EAX.
// FUNCTION: STTA 0x4fbcc0
void* __cdecl effect_spawn_near_camera_4fbcc0(uint8_t* p) {
    struct {
        float pos[3];
        float q[4];
    } loc = {{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 1.0f}};
    at(p, 0x10) = 0;
    int kind;
    switch (crt_rand_54e0bf() % 3) {
        case 1:
            kind = at(p, 4);
            break;
        case 2:
            kind = at(p, 8);
            break;
        default:
            kind = at(p, 0);
            break;
    }
    const float* g = reinterpret_cast<const float*>(global_5b7f18_get() + 0x18);
    const float gx = g[0], gy = g[1];
    const float a = x87_int_mul2(crt_rand_54e0bf(), g_float_55c4ac, g_float_55c47c);
    float d[3] = {fpu_cos(a), fpu_sin(a), 0.0f};
    d[0] = x87_int_add_mul(crt_rand_54e0bf() % 50, add, d[0]);
    d[1] = x87_int_add_mul(crt_rand_54e0bf() % 50, add, d[1]);
    d[2] = x87_int_add_mul(crt_rand_54e0bf() % 50, add, d[2]);
    d[0] = gx + d[0];
    d[1] = gy + d[1];
    height_raise_z_4fc030(d);
    d[2] = d[2] + const_55c52c;
    float e[3] = {d[0], d[1], 0.0f};
    height_raise_z_4fc030(e);
    at(p, 0x30) = 0;
    at<void*>(p, 0x30) = light_entry_add_53ed30(global_5b7f14_get(), e, 30.0f, 0xff647dff, 1, 0);
    at<uint32_t>(p, 0x24) = 0x41700000;
    at<float>(p, 0x18) = d[0];
    at<float>(p, 0x1c) = d[1];
    at<float>(p, 0x20) = d[2];
    at<uint32_t>(p, 0x28) = 0x42480000;
    at<float>(p, 0x20) = at<float>(p, 0x20) - g_float_55c43c;
    loc.pos[0] = at<float>(p, 0x18);
    loc.pos[1] = at<float>(p, 0x1c);
    loc.pos[2] = at<float>(p, 0x20);
    void* r = list_d0_add_entry_538f00(global_5b7f14_get(), kind, loc.pos, 0x41700000, 0x42480000, 0x3f800000, nullptr,
                                       0x100ac8);
    at<void*>(p, 0x14) = r;
    at(p, 0xc) = 1;
    return r;
}
RE_HOOK(0x4fbcc0, effect_spawn_near_camera_4fbcc0, "83 ec 40 53 55 56 8b 74 24 50");

// Einen von zehn Sounds (rand % 10) an einer Zufallsposition bei der Kamera abspielen: 0x2c5, 0x2c3, 0x2c4, 0x2b7,
// 0x2c6 bei Versatz 35 bis 64, 0x315 bis 0x319 bei 85 bis 114 je Achse. Kanal nach +8 und als Rückgabe.
// FUNCTION: STTA 0x4fe810
int __cdecl sound_play_random_near_camera_4fe810(uint8_t* p) {
    const float* g = reinterpret_cast<const float*>(global_5b7f18_get() + 0x18);
    const float gx = g[0], gy = g[1], gz = g[2];
    float near_pos[3], far_pos[3];
    near_pos[0] = x87_int_add(crt_rand_54e0bf() % 30 + 0x23, gx);
    near_pos[1] = x87_int_add(crt_rand_54e0bf() % 30 + 0x23, gy);
    near_pos[2] = x87_int_add(crt_rand_54e0bf() % 30 + 0x23, gz);
    far_pos[0] = x87_int_add(crt_rand_54e0bf() % 30 + 0x55, gx);
    far_pos[1] = x87_int_add(crt_rand_54e0bf() % 30 + 0x55, gy);
    far_pos[2] = x87_int_add(crt_rand_54e0bf() % 30 + 0x55, gz);
    static const int ids[10] = {0x2c5, 0x2c3, 0x2c4, 0x2b7, 0x2c6, 0x315, 0x316, 0x317, 0x318, 0x319};
    const int r = crt_rand_54e0bf();
    const int m = r % 10;
    if (static_cast<uint32_t>(m) > 9) return r / 10;  // EAX nach IDIV
    const int s = sound_play_slot_plain_4f4870(ids[m], m < 5 ? near_pos : far_pos);
    at(p, 8) = s;
    return s;
}
RE_HOOK(0x4fe810, sound_play_random_near_camera_4fe810, "83 ec 28 e8 78 18 ff ff");
