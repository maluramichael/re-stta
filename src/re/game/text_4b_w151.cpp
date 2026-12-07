// Nachbauten aus dem Adressbereich 0x4b0000 bis 0x4bffff (Missionsabläufe C2M3, C2M5, C2M6), Welle 15 Paket 6,
// Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
const char* cstr(uintptr_t a) {
    return reinterpret_cast<const char*>(a);
}

auto* const input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
auto* const bt_log = re::orig<int __cdecl(const char*, ...)>(0x531e00);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
auto* const locale_get_string_offset = re::orig<const char* __cdecl(int, int)>(0x401740);
auto* const send_11a_49ad60 = re::orig<uint8_t* __cdecl(int)>(0x49ad60);
auto* const send_11b_49adc0 = re::orig<uint8_t* __cdecl()>(0x49adc0);
auto* const unit_count_flag_filter_497ba0 = re::orig<int __cdecl(int, uint32_t, uint32_t)>(0x497ba0);
auto* const global_5b7f08_thunk_4a71c0 = re::orig<int __cdecl()>(0x4a71c0);
auto* const dispatch_723_if_marked_4a7270 = re::orig<int __cdecl()>(0x4a7270);
auto* const send_72b_4add70 = re::orig<int __cdecl(const char*, int)>(0x4add70);
auto* const c2m6_begin_mission_4b9530 = re::orig<int __cdecl(int, void*)>(0x4b9530);
auto* const c2m6_trigger_event_4b95c0 = re::orig<int __cdecl(int, void*, uint32_t)>(0x4b95c0);
auto* const c2m6_volcano_rumble_4b9fe0 = re::orig<int __cdecl(int, void*)>(0x4b9fe0);
auto* const zone_targets_near_4ba690 = re::orig<int __cdecl(void*)>(0x4ba690);
auto* const msgs_1914_1915_4baa80 = re::orig<int __cdecl(void*, int)>(0x4baa80);
auto* const c2m6_timer_stages_4bad10 = re::orig<void __cdecl(void*)>(0x4bad10);
auto* const spawn_effect_2e2_4bda70 = re::orig<int __cdecl(void*, const float*)>(0x4bda70);
auto* const global_5b7ecc_get = re::orig<int __cdecl()>(0x4f0030);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const global_5b7f18_get = re::orig<int __cdecl()>(0x4f0090);
auto* const global_5b82c8_get = re::orig<int __cdecl()>(0x4f0cc0);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const sound_play_plain_volume_4f4c10 = re::orig<int __cdecl(int, const void*)>(0x4f4c10);
auto* const sound_effect_slots_init_4fa6d0 = re::orig<int __cdecl(void*, uint32_t)>(0x4fa6d0);
auto* const sound_effect_slot_add_4fa750 =
    re::orig<void __cdecl(void*, uint32_t, const float*, const float*, float)>(0x4fa750);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const send_1713_530c70 = re::orig<int __cdecl(int, int)>(0x530c70);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, float, float, float, const int*, uint32_t)>(0x538f00);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const dynamic_object_create_5400b0 = re::orig<void* __cdecl(int, int, int, int, const void*, int)>(0x5400b0);
auto* const file_load_dispatch_wrapper_545d20 = re::orig<int __cdecl(const char*, void*, int*, float)>(0x545d20);
auto* const obj_nearest_by_name8_54ad00 = re::orig<int __cdecl(int, const char*, const float*, void**)>(0x54ad00);

const float& g_float_55c2f0 = re::global<const float>(0x55c2f0);
const float& g_float_one = re::global<const float>(0x55c30c);
const float& g_float_55c310 = re::global<const float>(0x55c310);
const float& g_float_55c340 = re::global<const float>(0x55c340);
const float& g_float_55c344 = re::global<const float>(0x55c344);
const float& g_float_55c4ac = re::global<const float>(0x55c4ac);
const float& g_float_55c4b0 = re::global<const float>(0x55c4b0);
const float& g_float_55c4e4 = re::global<const float>(0x55c4e4);
const float& g_scale_55c568 = re::global<const float>(0x55c568);
const float& g_float_55c570 = re::global<const float>(0x55c570);
const float& g_float_55c854 = re::global<const float>(0x55c854);
const float (&g_table_56f568)[54] = re::global<const float[54]>(0x56f568);

// (r % 1000) * g_float_55c2f0 * (hi - lo) + lo, Reihenfolge wie im Original (x87, hier über double)
float rand_lerp(int r, float lo, float hi) {
    return static_cast<float>(static_cast<double>(r % 1000) * g_float_55c2f0 * (static_cast<double>(hi) - lo) + lo);
}
}  // namespace

// Mission C2M6: Zustandsmaschine über +0xac (0: Start, 1, 3, 4, 6: Schwellen auf +0x8c prüfen und Stufen über 0x4b95c0
// setzen, 5: nach 6). Danach Grollen: Zähler +0x94 um die Bildzeit erhöhen, ab +0x98 zurücksetzen, neue Schwelle
// 22.5 + rand * 0x55c4ac * 0x55c854 und 0x4b9fe0. Sprungtabelle 0x4b9510 (7 Einträge, Fall 2 ohne Wirkung).
// Rückgabe: EAX im Original je nach Pfad (Flags +0 oder Ergebnis von 0x4b9fe0), hier ebenso angenähert.
// FUNCTION: STTA 0x4b9270
int __cdecl c2m6_state_update_4b9270(int a, void* p) {
    uint32_t& f = at<uint32_t>(p, 0);
    switch (at<uint32_t>(p, 0xac)) {
        case 0:
            c2m6_begin_mission_4b9530(a, p);
            break;
        case 1:
            if (!(f & 8) && at<float>(p, 0x8c) > g_scale_55c568) c2m6_trigger_event_4b95c0(a, p, 8);
            if (!(f & 0x10) && (f & 0x8000000)) {
                const double t = static_cast<double>(frame_seconds_get()) + static_cast<double>(at<float>(p, 0xa8));
                at<float>(p, 0xa8) = static_cast<float>(t);
                if (t > g_float_55c4e4) f |= 0x10;
            }
            if (!(f & 0x21) && (f & 0x10) && (f & 8) && at<float>(p, 0x8c) > g_float_one)
                c2m6_trigger_event_4b95c0(a, p, 0x20);
            break;
        case 3:
            if (!(f & 0x1000) && (f & 0x400) && at<float>(p, 0x8c) > g_float_55c344)
                c2m6_trigger_event_4b95c0(a, p, 0x1000);
            if (!(f & 0x40000) && (f & 0x4000) && at<float>(p, 0x8c) > g_float_55c340)
                c2m6_trigger_event_4b95c0(a, p, 0x40000);
            break;
        case 4:
            if (!(f & 0x100000) && zone_targets_near_4ba690(p) == 1) {
                c2m6_trigger_event_4b95c0(a, p, 0x100000);
                if (!(f & 0x200000)) c2m6_trigger_event_4b95c0(a, p, 0x200000);
            }
            if (at<uint8_t>(p, 4) & 1) c2m6_timer_stages_4bad10(p);
            break;
        case 5:
            at<uint32_t>(p, 0xac) = 6;
            break;
        case 6:
            if (!(f & 0x2000000) && (f & 0x1000000)) {
                uint8_t* const u = send_11b_49adc0();
                if (u && unit_count_flag_filter_497ba0(at<int>(u, 8), 0x1004000, 0x10000000) == 0)
                    c2m6_trigger_event_4b95c0(a, p, 0x2000000);
            }
            {
                const uint32_t c = f;
                if (!(c & 0x10000) && (c & 0x2000000) && at<float>(p, 0x8c) > g_float_55c340) {
                    f = c | 0x10000;
                    msgs_1914_1915_4baa80(p, 1);
                }
            }
            if (!(f & 0x4000000) && (f & 0x2000000) && at<float>(p, 0x8c) > g_float_55c570)
                c2m6_trigger_event_4b95c0(a, p, 0x4000000);
            break;
        default:
            break;
    }
    const uint32_t g = f;
    if ((g & 0x8000) || !(g & 4)) return static_cast<int>(g);
    const double t = static_cast<double>(frame_seconds_get()) + static_cast<double>(at<float>(p, 0x94));
    at<float>(p, 0x94) = static_cast<float>(t);
    if (!(t > at<float>(p, 0x98))) return static_cast<int>(g);
    at<uint32_t>(p, 0x94) = 0;
    at<uint32_t>(p, 0x98) = 0x41b40000;
    const int r = crt_rand_54e0bf();
    at<float>(p, 0x98) =
        static_cast<float>(static_cast<double>(r) * g_float_55c4ac * g_float_55c854 + at<float>(p, 0x98));
    return c2m6_volcano_rumble_4b9fe0(a, p);
}
RE_HOOK(0x4b9270, c2m6_state_update_4b9270, "56 8b 74 24 0c 57 8b 7c 24 0c");

// Mission C2M6 "Fire ball impact": Bit 0x20000 in +0 löschen, Objekt +0x124 mit Bit 0x40 markieren, Explosion
// (Tabelle 0x23 oder 0x24 zufällig) an Punkt +0x13c der Tabelle 0x56f568 in die Liste 0x5b7f14, Sound 0x315 oder 0x317,
// Nachricht 0x637 mit Position aus 0x5b7f18 +0x18 an 0x5b7ecc, +0x9c = 0, +0x138 = rand * 0x55c4ac * 0x55c344 +
// 0x55c344. Rückgabe wie EAX: Ergebnis des letzten rand. Name wie der Platzhalter beim Aufrufer 0x4ba3a0 in
// text_4b.cpp.
// FUNCTION: STTA 0x4ba4c0
int __cdecl fn_4ba4c0(int, void* p) {
    bt_log(cstr(0x57037c));
    at<uint32_t>(p, 0) &= 0xfffdffff;
    uint8_t* const o = at<uint8_t*>(p, 0x124);
    if (o) at<uint32_t>(o, 0xc) |= 0x40;
    const int idx = at<int>(p, 0x13c);
    int src[7];
    std::memcpy(src, &g_table_56f568[idx * 3], 12);
    src[3] = 0;
    src[4] = 0;
    src[5] = 0;
    src[6] = 0x3f800000;
    const int r0 = crt_rand_54e0bf();
    const float s = static_cast<float>(static_cast<double>(r0) * g_float_55c4ac * g_float_55c4e4 + g_float_55c310);
    const int r1 = crt_rand_54e0bf();
    const int tbl = table_5bb148_int(r1 % 2 == 0 ? 0x24 : 0x23);
    list_d0_add_entry_538f00(global_5b7f14_get(), tbl, src, s, s, 1.75f, nullptr, 0x180a88);
    const int r2 = crt_rand_54e0bf();
    sound_play_slot_plain_4f4870(r2 % 2 == 0 ? 0x317 : 0x315, &g_table_56f568[at<int>(p, 0x13c) * 3]);
    int buf[8] = {};
    buf[5] = 1;
    buf[4] = 0x3f800000;
    buf[3] = 0x3f800000;
    buf[6] = 0x43fa0000;
    buf[7] = 0x32;
    uint8_t* const g = reinterpret_cast<uint8_t*>(global_5b7f18_get());
    buf[0] = at<int>(g, 0x18);
    buf[1] = at<int>(g, 0x1c);
    buf[2] = at<int>(g, 0x20);
    input_dispatch(global_5b7ecc_get(), 0x637, reinterpret_cast<int>(buf), 0);
    const int r3 = crt_rand_54e0bf();
    at<uint32_t>(p, 0x9c) = 0;
    at<float>(p, 0x138) =
        static_cast<float>(static_cast<double>(r3) * g_float_55c4ac * g_float_55c344 + g_float_55c344);
    return r3;
}
RE_HOOK(0x4ba4c0, fn_4ba4c0, "83 ec 3c 56 57 68 7c 03 57 00");

// Mission C2M3 "Create dome": Knoten "c2m3Shield" (Format 0x56477c) im Baum 0x5b7f14 suchen, Pow-Datei
// Export/Pows/c2m3shield.pow laden und an dessen Position (Feld +8, +0x5c bis +0x64) als Objekt anlegen; Objekt nach
// +0x208 (Bit 0x40 aus, +0x134 = 0, Bits 0x2000008 an), Sound 0xd0 an der Position nach +0x214.
// Rückgabe wie EAX: Sound-Kanal bzw. 0, wenn kein Objekt entstand.
// FUNCTION: STTA 0x4bcdb0
int __cdecl c2m3_create_dome_4bcdb0(void* p) {
    char name[40];
    char path[80];
    crt_sprintf(name, cstr(0x56477c), cstr(0x570ed8));
    const float pos[3] = {1.0f, 0.0f, 0.0f};
    void* node = nullptr;
    obj_nearest_by_name8_54ad00(global_5b7f14_get(), name, pos, &node);
    uint8_t* const n8 = at<uint8_t*>(node, 8);
    int xf[8];
    xf[0] = at<int>(n8, 0x5c);
    xf[1] = at<int>(n8, 0x60);
    xf[2] = at<int>(n8, 0x64);
    xf[3] = 0;
    xf[4] = 0;
    xf[5] = 0;
    xf[6] = 0x3f800000;
    xf[7] = 0x3f800000;
    crt_sprintf(path, cstr(0x570f18), cstr(0x570f28));
    bt_log(cstr(0x570f00), path);
    int out;
    file_load_dispatch_wrapper_545d20(cstr(0x570ee4), display_get(), &out, 1.0f);
    uint8_t* const o = static_cast<uint8_t*>(dynamic_object_create_5400b0(global_5b7f14_get(), out, 0, 0, xf, 0));
    if (!o) return 0;
    at<uint8_t*>(p, 0x208) = o;
    at<uint32_t>(o, 0xc) &= 0xffffffbf;
    at<uint32_t>(at<uint8_t*>(p, 0x208), 0x134) = 0;
    at<uint32_t>(at<uint8_t*>(p, 0x208), 0xc) |= 0x2000008;
    const int s = sound_play_plain_volume_4f4c10(0xd0, xf);
    at<int>(p, 0x214) = s;
    return s;
}
RE_HOOK(0x4bcdb0, c2m3_create_dome_4bcdb0, "81 ec ac 00 00 00 68 d8 0e 57 00");

// Sechs Sound-Effekt-Gruppen (je 0x18 Byte ab +0x368, je 22 Plätze): wenn 0x4fa6d0 die Gruppe neu anlegt (1), zwei
// Plätze an festen Punkten (Tabelle 0x57050c, z + 0x55c4b0, Größe 10 x 6, je mit Effekt 0x4bda70) und 20 Plätze an
// Zufallspunkten im Quader der Tabelle 0x57047c füllen. Rückgabe: EAX im Original nicht belegt.
// FUNCTION: STTA 0x4bd840
void __cdecl sound_effect_groups_fill_4bd840(void* p) {
    for (uint32_t off = 0; off < 0x90; off += 0x18) {
        uint8_t* const grp = static_cast<uint8_t*>(p) + 0x368 + off;
        if (sound_effect_slots_init_4fa6d0(grp, 0x16) != 1) continue;
        float v[5];  // Größe (2), Position (3), Lage wie im Original
        const float* t = reinterpret_cast<const float*>(0x570510 + off);
        for (uint32_t i = 0; i < 2; ++i, t += 3) {
            v[2] = t[-1];
            v[3] = t[0];
            v[4] = t[1] + g_float_55c4b0;
            v[0] = 10.0f;
            v[1] = 6.0f;
            const int r = crt_rand_54e0bf();
            sound_effect_slot_add_4fa750(grp, i, v + 2, v, static_cast<float>(r % 16));
            spawn_effect_2e2_4bda70(p, v + 2);
        }
        const float* const b = reinterpret_cast<const float*>(0x57047c + off);
        for (uint32_t i = 2; i < 0x16; ++i) {
            const float lo0 = b[0], lo1 = b[1], lo2 = b[2], hi0 = b[3], hi1 = b[4], hi2 = b[5];
            v[2] = rand_lerp(crt_rand_54e0bf(), lo0, hi0);
            v[3] = rand_lerp(crt_rand_54e0bf(), lo1, hi1);
            v[4] = rand_lerp(crt_rand_54e0bf(), lo2, hi2);
            const int r0 = crt_rand_54e0bf();
            v[0] =
                static_cast<float>(static_cast<double>(r0 % 1000) * g_float_55c2f0 * g_float_55c310 + g_float_55c570);
            const int r1 = crt_rand_54e0bf();
            const double h = static_cast<double>(r1 % 1000) * g_float_55c2f0 * g_float_55c310 + g_float_55c344;
            v[1] = static_cast<float>(h);
            v[4] = static_cast<float>(h + v[4]);
            const int r2 = crt_rand_54e0bf();
            sound_effect_slot_add_4fa750(grp, i, v + 2, v, static_cast<float>(r2 % 16));
        }
    }
}
RE_HOOK(0x4bd840, sound_effect_groups_fill_4bd840, "8b 44 24 04 83 ec 30 53 55 56 57");

// Mission C2M5 "RequestSelectedVolunteer": zählt markierte Einheiten (Bit 0x800000 in +0x18) der Spielerliste
// (0x11b, +0xc). Zustand +0x94 == 8: genau eine markierte, gleich +0x114, prüft Nachricht 0x71d/0x21c und schickt je
// nach Ergebnis Sounds (0x571068/0x571080), 0x940 an den Aufrufer oder setzt auf Zustand 7 zurück. Sonst: genau zwei
// markierte, davon eine mit +0x1c == 0x80, dann Zustand 8, Text, Sound 0x571050, Markierungen löschen, 0x4a7270.
// Rückgabe wie EAX: Ergebnis von bt_log bzw. der Listenknoten bei vorzeitigem Abbruch.
// FUNCTION: STTA 0x4bfc60
int __cdecl c2m5_request_selected_volunteer_4bfc60(void* self) {
    uint8_t* const s = at<uint8_t*>(at<uint8_t*>(self, 0x2c), 8);
    int count = 0;
    void* const list = send_11b_49adc0() + 0xc;
    uint8_t* n = static_cast<uint8_t*>(list_first(list));
    if (at<int>(s, 0x94) == 8) {
        if (!n) return bt_log(cstr(0x571420));
        uint8_t* sel = static_cast<uint8_t*>(self);
        do {
            if (at<uint32_t>(n, 0x18) & 0x800000) {
                sel = n;
                ++count;
            }
            if (count > 1) return reinterpret_cast<int>(n);
            n = static_cast<uint8_t*>(list_next(list, n));
        } while (n);
        int text = 7;
        if (count != 1) {
            if (count == 0) return bt_log(cstr(0x571420));
            at<int>(s, 0x94) = 7;
            at<int>(s, 0x114) = 0;
        } else if (at<uint8_t*>(s, 0x114) != sel) {
            at<int>(s, 0x94) = 7;
            at<int>(s, 0x114) = 0;
        } else if (const int id71d = input_dispatch(global_5b7f08_thunk_4a71c0(), 0x71d, 0, 0);
                   at<int>(sel, 0x10) == id71d) {
            send_1713_530c70(global_5b82c8_get(), 0x571068);
            at<int>(s, 0x94) = 7;
            at<int>(s, 0x114) = 0;
        } else if (input_dispatch(at<int>(at<uint8_t*>(s, 0x114), 0xcc), 0x21c, 0, 0) == 0) {
            input_dispatch(reinterpret_cast<int>(self), 0x940, at<int>(sel, 0x10), 0);
            return bt_log(cstr(0x571420));
        } else {
            send_1713_530c70(global_5b82c8_get(), 0x571080);
            const uint32_t b = at<uint32_t>(s, 0x12c) & 0xfffffffe;
            const int id = at<int>(s, 0xdc);
            at<int>(s, 0x94) = 7;
            at<uint32_t>(s, 0x12c) = b;
            uint8_t* const u = send_11a_49ad60(id);
            at<uint32_t>(u, 0x18) |= 0x10e00000;
            text = at<int>(s, 0x94);
            at<int>(s, 0x114) = 0;
        }
        send_72b_4add70(locale_get_string_offset(0x30a, text), 1);
        return bt_log(cstr(0x571420));
    }
    if (!n) return bt_log(cstr(0x571420));
    int found = 0;
    void* other = self;
    do {
        if (at<uint32_t>(n, 0x18) & 0x800000) {
            if (at<int>(n, 0x1c) == 0x80) {
                found = 1;
                at<int>(s, 0xa0) = at<int>(n, 0x10);
            } else {
                other = n;
            }
            ++count;
        }
        if (count > 2) return reinterpret_cast<int>(n);
        n = static_cast<uint8_t*>(list_next(list, n));
    } while (n);
    if (count != 2 || found != 1) return bt_log(cstr(0x571420));
    at<int>(s, 0x94) = 8;
    send_72b_4add70(locale_get_string_offset(0x30a, 8), 1);
    send_1713_530c70(global_5b82c8_get(), 0x571050);
    at<void*>(s, 0x114) = other;
    for (n = static_cast<uint8_t*>(list_first(list)); n; n = static_cast<uint8_t*>(list_next(list, n))) {
        const uint32_t fl = at<uint32_t>(n, 0x18);
        if (fl & 0x800000) at<uint32_t>(n, 0x18) = fl & 0xff7fffff;
    }
    dispatch_723_if_marked_4a7270();
    return bt_log(cstr(0x571420));
}
RE_HOOK(0x4bfc60, c2m5_request_selected_volunteer_4bfc60, "8b 44 24 04 53 55 56 8b 48 2c");
