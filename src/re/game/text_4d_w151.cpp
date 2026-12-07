// Nachbauten aus dem Adressbereich 0x4d0000 bis 0x4dffff (Paket w15_7: Missionsschritte C3M3 und C3M4), Beleg
// ghidra/dump.py <adresse>. Eigene Datei neben text_4d.cpp, damit parallele Pakete sich nicht berühren.
#include "re.h"

#include <windows.h>

#include <bit>
#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
const char* str(uint32_t addr) {
    return reinterpret_cast<const char*>(addr);
}
int to_i32(const void* p) {
    return static_cast<int>(reinterpret_cast<uintptr_t>(p));
}

auto* const bt_log = re::orig<int __cdecl(const char*, ...)>(0x531e00);
auto* const input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const global_5b7e88_get = re::orig<int __cdecl()>(0x4effd0);
auto* const global_5b7ef0_get = re::orig<int __cdecl()>(0x4eff90);
auto* const global_5b7f14_get = re::orig<void* __cdecl()>(0x4f0080);
auto* const global_5b7f18_get = re::orig<uint8_t* __cdecl()>(0x4f0090);
auto* const global_5b859c_addr = re::orig<uint8_t* __cdecl()>(0x4f1e20);
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const list_first = re::orig<uint8_t* __cdecl(void*)>(0x53c140);
auto* const list_next = re::orig<uint8_t* __cdecl(void*, void*)>(0x53bf90);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const locale_get_string = re::orig<int __cdecl(int)>(0x401730);
auto* const send_72b_4add70 = re::orig<int __cdecl(int, int)>(0x4add70);
auto* const set_flag1_send_1713_4e8340 = re::orig<uint32_t* __cdecl(int, void*, int)>(0x4e8340);
auto* const set_view_params_4f9ce0 = re::orig<int __cdecl(int, int, int, int, int)>(0x4f9ce0);
auto* const send_b1d_via_5b7efc_4f9d90 = re::orig<int __cdecl()>(0x4f9d90);
auto* const send_b1e_via_5b7efc_4f9db0 = re::orig<int __cdecl()>(0x4f9db0);
auto* const sound_stream_close_if_enabled_4f51c0 = re::orig<void __cdecl(int)>(0x4f51c0);
auto* const sound_stream_close_all_4f5230 = re::orig<void __cdecl()>(0x4f5230);
auto* const sound_stream_play_4f5260 = re::orig<int __cdecl(int)>(0x4f5260);
auto* const sound_play_dialogue_4f4c30 = re::orig<int __cdecl(int)>(0x4f4c30);
auto* const sound_play_plain_volume_4f4c10 = re::orig<int __cdecl(int, const void*)>(0x4f4c10);
auto* const sound_set_entry_vec3_4f55d0 = re::orig<int* __cdecl(int, const void*)>(0x4f55d0);
auto* const handles_notify_5b8374_4f1880 = re::orig<unsigned __cdecl(int, int, int)>(0x4f1880);
auto* const units_set_flag_800000_4f17d0 = re::orig<void __cdecl()>(0x4f17d0);
auto* const camera_control_end_4f1bc0 = re::orig<int __cdecl()>(0x4f1bc0);
auto* const unit_send_263_clear_flags_4f3a40 = re::orig<int __cdecl(int)>(0x4f3a40);
auto* const set_string_copy_4f25b0 = re::orig<char* __cdecl(int)>(0x4f25b0);
auto* const c3m3_egg_fall_impact_4dba30 = re::orig<int __cdecl(int, void*)>(0x4dba30);
auto* const dispatch_c9_4dbe10 = re::orig<void* __cdecl(void*, const void*, const void*)>(0x4dbe10);
auto* const c3m3_truck_attach_4dc0e0 = re::orig<void* __cdecl(void*, int)>(0x4dc0e0);
auto* const c3m3_enable_truck_4dc540 = re::orig<int __cdecl(void*, int)>(0x4dc540);
auto* const c3m4_begin_mission_4dde00 = re::orig<int __cdecl(int, void*)>(0x4dde00);
auto* const fn_4dde50 = re::orig<int __cdecl(int, void*, int)>(0x4dde50);
auto* const c3m4_send_victor_consort_4dee50 = re::orig<int __cdecl(void*)>(0x4dee50);
auto* const c3m4_end_consort_battle = re::orig<int* __cdecl(void*)>(0x4df2d0);
auto* const c3m4_send_341_random_consort_4dfcd0 = re::orig<int __cdecl(void*)>(0x4dfcd0);
auto* const c3m4_halt_mission_4e0380 = re::orig<int __cdecl(void*)>(0x4e0380);
auto* const dist_le_578200_4e05a0 = re::orig<int __cdecl(void*)>(0x4e05a0);
auto* const pow_slot_set_first_free_4587e0 = re::orig<int __cdecl(int*, const void*, unsigned)>(0x4587e0);
auto* const tree_find_by_key_field_ec_54a410 = re::orig<uint8_t* __cdecl(void*, const char*)>(0x54a410);
auto* const matrix_to_quat_53cc50 = re::orig<void __cdecl(const float*, float*)>(0x53cc50);
auto* const file_load_dispatch_wrapper_545d20 = re::orig<int __cdecl(const char*, void*, int*, float)>(0x545d20);
auto* const dynamic_object_create_5400b0 = re::orig<uint8_t* __cdecl(void*, int, int, int, const void*, int)>(0x5400b0);
auto* const spw_find_trace_by_name_5401a0 = re::orig<int __cdecl(void*, const char*)>(0x5401a0);
auto* const event_insert_type_field_5421a0 = re::orig<int __cdecl(void*, int, int, uint32_t, void*)>(0x5421a0);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);

const float& g_float_one = re::global<const float>(0x55c30c);
const float& g_volume_min = re::global<const float>(0x55c324);
const float& g_float_55c340 = re::global<const float>(0x55c340);
const float& g_float_55c344 = re::global<const float>(0x55c344);
const float& g_float_55c354 = re::global<const float>(0x55c354);
const float& g_float_55c358 = re::global<const float>(0x55c358);
const float& g_float_55c380 = re::global<const float>(0x55c380);
const float& g_float_55c4a8 = re::global<const float>(0x55c4a8);
const float& g_float_55c4b0 = re::global<const float>(0x55c4b0);
const float& g_float_55c51c = re::global<const float>(0x55c51c);
const float& g_float_55c858 = re::global<const float>(0x55c858);
const float& g_float_55c8d4 = re::global<const float>(0x55c8d4);
const float (&g_float_5763c0)[3] = re::global<const float[3]>(0x5763c0);  // Ausgangslage
const float (&g_float_5763e0)[3] = re::global<const float[3]>(0x5763e0);  // Richtung
const float& g_float_576820 = re::global<const float>(0x576820);
const int& g_int_576828 = re::global<const int>(0x576828);
int& g_5b7b6c = re::global<int>(0x5b7b6c);
const uint32_t (&g_consorts_per_wave_57820c)[3] = re::global<const uint32_t[3]>(0x57820c);
}  // namespace

// Missionsschritt C3M3: Ereignis code (Bitwert) auslösen, Bit in +0xc merken. Sprungtabelle 0x4d9f28 mit Bytetabelle
// 0x4d9f4c (Index code-1): 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, sonst nichts. Rückgabe wie EAX.
// FUNCTION: STTA 0x4d9d30
int __cdecl c3m3_trigger_4d9d30(int a, void* p, int code) {
    int dialogue;
    switch (code) {
        case 1: {
            bt_log(str(0x577898));
            at<uint32_t>(p, 0xc) |= 1;
            const int r = to_i32(set_flag1_send_1713_4e8340(a, p, 0x5762c8));
            at(p, 0xa0) = 0;
            return r;
        }
        case 2: {
            bt_log(str(0x577864));
            at<uint32_t>(p, 0xc) |= 2;
            set_view_params_4f9ce0(0x42fc0000, 0, 0, 1, static_cast<int>(0xffff0000));
            send_b1d_via_5b7efc_4f9d90();
            bt_log(str(0x57784c));
            sound_stream_close_if_enabled_4f51c0(0x19);
            const int r = sound_stream_play_4f5260(7);
            at(p, 0xa0) = 0;
            return r;
        }
        case 4:
            bt_log(str(0x577838));
            at<uint32_t>(p, 0xc) |= 4;
            bt_log(str(0x57781c));
            dialogue = 0x160;
            break;
        case 8:
            bt_log(str(0x5777fc));
            at<uint32_t>(p, 0xc) |= 8;
            bt_log(str(0x5777e0));
            dialogue = 0x161;
            break;
        case 0x10:
            bt_log(str(0x5777cc));
            at<uint32_t>(p, 0xc) |= 0x10;
            bt_log(str(0x5777b0));
            dialogue = 0x162;
            break;
        case 0x20:
            bt_log(str(0x577798));
            at<uint32_t>(p, 0xc) |= 0x20;
            bt_log(str(0x57777c));
            dialogue = 0x163;
            break;
        case 0x40: {
            bt_log(str(0x577764));
            // Nutzlast für 0x161d; das zweite Wort lässt das Original ungesetzt (hier 0).
            int payload[5] = {0, 0, 0x3f400000, 0x3f800000, 0x40000000};
            at<uint32_t>(p, 0xc) |= 0x40;
            input_dispatch(global_5b7ef0_get(), 0x161d, to_i32(payload), 0);
            const int r = sound_play_plain_volume_4f4c10(0x2b5, global_5b7f18_get() + 0x18);
            at(p, 0xec) = r;
            return r;
        }
        case 0x80:
            bt_log(str(0x577544));
            at<uint32_t>(p, 0xc) |= 0x80;
            return static_cast<int>(handles_notify_5b8374_4f1880(2, 0, 0x41200000));
        default:
            return code - 1;
    }
    const int r = sound_play_dialogue_4f4c30(dialogue);
    at(p, 0xa0) = 0;
    return r;
}
RE_HOOK(0x4d9d30, c3m3_trigger_4d9d30, "8b 44 24 0c 83 ec 18 48 83 f8 7f");

// Dynamisches Objekt "Export/Pows/hand.pow" an der Stelle des Knotens "c3m5Hand" anlegen (+0x16c), Spur "collapse"
// (+0x178) mit Rückruf 0x4db6f0 verknüpfen. Rückgabe wie EAX (0 ohne Objekt, sonst Ergebnis von 0x5402d0).
// FUNCTION: STTA 0x4db520
int __cdecl create_hand_object_4db520(void* p) {
    float place[8];  // Position, Quaternion, Maßstab (Stack ab esp+0x10 im Original)
    const uint8_t* node = tree_find_by_key_field_ec_54a410(global_5b7f14_get(), str(0x577e98));
    if (node) {
        matrix_to_quat_53cc50(reinterpret_cast<const float*>(node + 0x2c), &place[3]);
        place[0] = *reinterpret_cast<const float*>(node + 0x5c);
        place[1] = *reinterpret_cast<const float*>(node + 0x60);
        place[2] = *reinterpret_cast<const float*>(node + 0x64);
    } else {
        place[5] = 0.0f;
        place[4] = 0.0f;
        place[3] = 0.0f;
        place[6] = 1.0f;
        place[0] = 0.0f;
        place[1] = 0.0f;
        place[2] = 0.0f;
    }
    place[7] = 1.0f;
    int handle = 0;
    file_load_dispatch_wrapper_545d20(str(0x577e80), display_get(), &handle, 1.0f);
    uint8_t* const obj = dynamic_object_create_5400b0(global_5b7f14_get(), handle, 0, 0, place, 0);
    at<uint8_t*>(p, 0x16c) = obj;
    if (!obj) return 0;
    at<uint32_t>(obj, 0xc) |= 0x40;
    const int trace = spw_find_trace_by_name_5401a0(at<void*>(p, 0x16c), re::global<const char*>(0x576700));
    at(p, 0x178) = trace;
    int ctx[2] = {to_i32(p), 0};
    event_insert_type_field_5421a0(at<void*>(p, 0x16c), 0, trace, 0x4db6f0, ctx);
    spw_entries_set_fields_flags_5405b0(at<void*>(p, 0x16c), at(p, 0x178), 0xffffffff, 0x53f5d0, 0, 1, 0);
    return spw_field_set_float_scaled_5402d0(at<void*>(p, 0x16c), at<uint32_t>(p, 0x178), 0.0f);
}
RE_HOOK(0x4db520, create_hand_object_4db520, "83 ec 2c 56 68 98 7e 57 00");

// C3M3 Eierfall je Bild: Zeit +0xb4 fortschreiben, Objekt +0x168 entlang 0x5763c0 + Richtung 0x5763e0 * +0x1d4 * v
// bewegen (v = 1 - (T - t) / T, T = 0x576820, auf 0..1 begrenzt), ab Schwellen Meldung 0x161d (Bit 0x4000 in +8) und
// Aufprall 0x4dba30, Ton +0xe8 nachführen; nach 0x55c4b0 Sekunden Kamera zurück (Bit 0x8000).
// FUNCTION: STTA 0x4db860
int __cdecl c3m3_update_egg_fall_4db860(int a, void* p) {
    global_5b859c_addr();
    float t = frame_seconds_get() + at<float>(p, 0xb4);
    at<float>(p, 0xb4) = t;
    if (!(at<uint8_t>(p, 8) & 4) && at<uint8_t*>(p, 0x168)) {
        uint8_t* const egg = at<uint8_t*>(p, 0x168);
        if (t > g_float_576820) t = g_float_576820;
        float v = g_float_one - (g_float_576820 - t) / g_float_576820;
        if (!(v >= g_volume_min))
            v = 0.0f;
        else if (v > g_float_one)
            v = 1.0f;
        at<float>(egg, 0x18) = g_float_5763e0[0] * at<float>(p, 0x1d4) * v + g_float_5763c0[0];
        at<float>(at<uint8_t*>(p, 0x168), 0x1c) = g_float_5763e0[1] * at<float>(p, 0x1d4) * v + g_float_5763c0[1];
        at<float>(at<uint8_t*>(p, 0x168), 0x20) = g_float_5763e0[2] * at<float>(p, 0x1d4) * v + g_float_5763c0[2];
        const uint32_t f = at<uint32_t>(p, 8);
        if (!(f & 0x4000) && v > g_float_55c4a8) {
            at<uint32_t>(p, 8) = f | 0x4000;
            // Nutzlast für 0x161d; das zweite Wort lässt das Original ungesetzt (hier 0).
            int payload[5] = {0, 0, 0x3e000000, 0x3e000000, 0x3e000000};
            input_dispatch(global_5b7ef0_get(), 0x161d, to_i32(payload), 0);
        }
        if (v > g_float_55c858) c3m3_egg_fall_impact_4dba30(a, p);
        if (at<uint8_t*>(p, 0x168) && at(p, 0xe8) != -1)
            sound_set_entry_vec3_4f55d0(at(p, 0xe8), at<uint8_t*>(p, 0x168) + 0x18);
    }
    const uint32_t f = at<uint32_t>(p, 8);
    if (!(f & 0x8000) && at<float>(p, 0xb4) > g_float_55c4b0) {
        at<uint32_t>(p, 8) = f | 0x8000;
        units_set_flag_800000_4f17d0();
        const int r = camera_control_end_4f1bc0();
        at(p, 0x9c) = 0;
        return r;
    }
    return 0;  // EAX hier ohne Bedeutung (FNSTSW-Reste)
}
RE_HOOK(0x4db860, c3m3_update_egg_fall_4db860, "83 ec 18 56 e8 b7 65 01 00");

// C3M3 Explosion des Eierfalls an Position v: zwei Einträge (Struktur aus 19 Worten) über 0x4587e0 in die Liste
// +0x17c. Rückgabe wie EAX (bt_log ohne Position, sonst zweiter Eintrag).
// FUNCTION: STTA 0x4dbb60
int __cdecl fn_4dbb60(int a, void* p, const int* v, float size) {
    const int r = bt_log(str(0x577ee4), static_cast<double>(size));
    if (!v) return r;
    int s[19] = {};
    s[2] = std::bit_cast<int>(size + size);
    s[0] = a;
    s[3] = g_int_576828;
    s[6] = g_int_576828;
    s[5] = std::bit_cast<int>(size * g_float_55c340);
    s[16] = v[0];
    s[17] = v[1];
    s[18] = std::bit_cast<int>(std::bit_cast<float>(v[2]) + g_float_55c354);
    s[7] = 10;
    s[11] = 0x8ce;
    s[1] = 3;
    s[9] = 0x41c80000;
    s[10] = 0;
    s[8] = 0x40000000;
    pow_slot_set_first_free_4587e0(at<int*>(p, 0x17c), s, 2);
    s[16] = v[0];
    s[17] = v[1];
    s[18] = std::bit_cast<int>(std::bit_cast<float>(v[2]) + g_float_55c358);
    s[7] = 0x14;
    s[11] = 8;
    s[9] = 0x41200000;
    s[10] = 0;
    s[8] = 0x3f800000;
    return pow_slot_set_first_free_4587e0(at<int*>(p, 0x17c), s, 2);
}
RE_HOOK(0x4dbb60, fn_4dbb60, "d9 44 24 10 83 ec 4c 56");

// C3M3 Zustand wiederherstellen (Neustart): laufenden Nova-Countdown mit Restzeit +0xbc (mindestens 95) neu starten,
// Colonel Cheng (+0xf0) wiederbeleben, Lastwagen neu anhängen (Bit 0x40 in +0x10), Felder zurückkopieren.
// Rückgabe +0xc8 (EAX).
// FUNCTION: STTA 0x4dbf30
int __cdecl c3m3_restore_state_4dbf30(int, void* p) {
    const uint32_t f = at<uint32_t>(p, 0xc);
    if (f & 2) {
        float rest = 95.0f;
        if (at<float>(p, 0xbc) > g_float_55c8d4) {
            rest = at<float>(p, 0xbc);
            if (rest > g_float_55c51c) at<uint32_t>(p, 0xc) = f & 0xfffffffb;
        }
        at<uint32_t>(p, 0xc) &= 0xffffffc7;
        bt_log(str(0x577f90), static_cast<double>(rest));
        send_b1e_via_5b7efc_4f9db0();
        set_view_params_4f9ce0(std::bit_cast<int>(rest), 0, 0, 1, static_cast<int>(0xffff0000));
        send_b1d_via_5b7efc_4f9d90();
        sound_stream_close_all_4f5230();
        sound_stream_play_4f5260(7);
    }
    if (void* const cheng = send_11a_49ad60(at(p, 0xf0))) {
        if (input_dispatch(at(cheng, 0xcc), 0x21c, 0, 0) == 1) {
            bt_log(str(0x577f60), at(cheng, 0x10));
            unit_send_263_clear_flags_4f3a40(at(p, 0xf0));
        }
    }
    const uint32_t g = at<uint32_t>(p, 0x10);
    if (g & 0x40) {
        at<uint32_t>(p, 0x10) = g & 0xffffffbf;
        dispatch_c9_4dbe10(p, static_cast<uint8_t*>(p) + 0x1ec, static_cast<uint8_t*>(p) + 0x1f8);
        c3m3_truck_attach_4dc0e0(p, 10);
        c3m3_enable_truck_4dc540(p, 1);
    }
    at(p, 0x9c) = at(p, 0xb8);
    const int r = at(p, 0xc8);
    at(p, 0xc4) = r;
    return r;
}
RE_HOOK(0x4dbf30, c3m3_restore_state_4dbf30, "56 8b 74 24 0c 57 8b 4e 0c");

// C3M4 je Bild nach Zustand +0x84 (Sprungtabelle 0x4ddde4, 0..5): Ereignisbits in +0 über 0x4dde50 setzen, wenn die
// Zeit +0x60 Schwellen überschreitet. Rückgabe wie EAX nur auf Pfaden mit Aufruf belegt (sonst 0).
// FUNCTION: STTA 0x4ddc50
int __cdecl c3m4_update_4ddc50(int a, void* p) {
    const uint32_t state = at<uint32_t>(p, 0x84);
    const float t = at<float>(p, 0x60);
    int r = 0;
    switch (state) {
        case 0:
            return c3m4_begin_mission_4dde00(a, p);
        case 1:
            if (g_5b7b6c == 1) {
                if (!(at<uint32_t>(p, 0) & 0x10000)) fn_4dde50(a, p, 0x10000);
                g_5b7b6c = 0;
            }
            {
                const uint32_t f = at<uint32_t>(p, 0);
                if (!(f & 8) && (f & 4) && at<float>(p, 0x60) > g_float_55c344) r = fn_4dde50(a, p, 8);
            }
            if (!(at<uint8_t>(p, 0) & 0x10) && at(p, 0x1b4) == 0 && at<float>(p, 0x60) > g_float_55c340)
                return fn_4dde50(a, p, 0x10);
            return r;
        case 2: {
            uint32_t f = at<uint32_t>(p, 0);
            if (!(f & 0x20) && (f & 0x10) && at<float>(p, 0x60) > g_float_55c340) r = fn_4dde50(a, p, 0x20);
            f = at<uint32_t>(p, 0);
            if (!(f & 0x80) && (f & 0x40) && at<float>(p, 0x60) > g_float_55c354) return fn_4dde50(a, p, 0x80);
            return r;
        }
        case 3: {
            const uint32_t f = at<uint32_t>(p, 0);
            if (!(f & 0x10000) && (f & 0x4000) && dist_le_578200_4e05a0(p) == 1) return fn_4dde50(a, p, 0x10000);
            return r;
        }
        case 4:
            at(p, 0x84) = 5;
            return 4;
        case 5: {
            const uint32_t f = at<uint32_t>(p, 0);
            if (!(f & 0x2000000) && (f & 0x20000) && t > g_float_55c380) r = fn_4dde50(a, p, 0x2000000);
            return r;
        }
        default:
            return static_cast<int>(state);
    }
}
RE_HOOK(0x4ddc50, c3m4_update_4ddc50, "56 8b 74 24 0c 57 8b 86 84 00 00 00");

namespace {
// Kennung in die erste freie Kampfstelle +0x1c8 (4 Plätze) eintragen bzw. dort austragen, Zähler +0x1bc nachführen.
void consort_slot_take(void* p, int id) {
    for (unsigned i = 0; i < 4; ++i)
        if (at(p, 0x1c8 + static_cast<int>(i) * 4) == 0) {
            at(p, 0x1c8 + static_cast<int>(i) * 4) = id;
            ++at(p, 0x1bc);
            return;
        }
}
}  // namespace

// C3M4 Gemahlin id getötet: aus den Kampfplätzen austragen, Stand loggen; bei einer übrigen Gemahlin Kampf beenden,
// bei keiner Mission anhalten, sonst neue Gemahlinnen (Typ 0x12, nicht kämpfend) auf zufällige Knoten schicken.
// Rückgabe wie EAX.
// FUNCTION: STTA 0x4dea70
int __cdecl c3m4_consort_killed_4dea70(void* p, int id) {
    void* const dead = send_11a_49ad60(id);
    if (!dead) return bt_log(str(0x578d68));
    for (unsigned i = 0; i < 4; ++i)
        if (at(p, 0x1c8 + static_cast<int>(i) * 4) == id) {
            at(p, 0x1c8 + static_cast<int>(i) * 4) = 0;
            --at(p, 0x1bc);
            break;
        }
    const int fighting = input_dispatch(at(dead, 0xcc), 0x362, 0, 0) != -1 ? 1 : 0;
    bt_log(str(0x578d38), fighting ? str(0x5b188c) : str(0x578d60));
    bt_log(str(0x578d20), at(p, 0x1b8));
    bt_log(str(0x578d04), at(p, 0x1bc));
    const uint32_t left = at<uint32_t>(p, 0x1b8);
    if (left == 1) {
        if (!(at<uint32_t>(p, 0) & 0x800)) return at(p, 0);
        c3m4_end_consort_battle(p);
        c3m4_send_victor_consort_4dee50(p);
        return send_72b_4add70(locale_get_string(0x357), 1);
    }
    if (left == 0) {
        if (!(at<uint32_t>(p, 0) & 0x800)) return at(p, 0);
        bt_log(str(0x578564));
        at<uint32_t>(p, 0) |= 0x80000;
        set_string_copy_4f25b0(locale_get_string(0x35f));
        input_dispatch(global_5b7e88_get(), 0x924, 2, 0);
        return c3m4_halt_mission_4e0380(p);
    }
    if (fighting != 1) return static_cast<int>(left);
    const uint32_t idle = left - at<uint32_t>(p, 0x1bc);
    uint32_t n = g_consorts_per_wave_57820c[at(p, 0x1c0)] - at<uint32_t>(p, 0x1bc);
    if (!(n < idle)) n = idle;
    bt_log(str(0x578ce4), n);
    uint8_t* const list = reinterpret_cast<uint8_t*>(input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0)) + 0xc;
    for (uint8_t* u = list_first(list); u && n != 0; u = list_next(list, u)) {
        if (at(u, 0x1c) != 0x12 || input_dispatch(at(u, 0xcc), 0x362, 0, 0) != -1) continue;
        const uint32_t k = static_cast<uint32_t>(crt_rand_54e0bf()) % at<uint32_t>(p, 0x300);
        input_dispatch(at(u, 0xcc), 0x317, at(p, 0x208 + static_cast<int>(k) * 4), 0);
        input_dispatch(at(u, 0xcc), 0x361, static_cast<int>(k), 0);
        input_dispatch(at(u, 0xcc), 0x332, 1, 0);
        bt_log(str(0x578cbc), at(u, 0x10), k);
        consort_slot_take(p, at(u, 0x10));
        --n;
    }
    const int wave = at(p, 0x1c0) + 1;
    at(p, 0x1c0) = wave;
    if (static_cast<uint32_t>(wave) >= 3) at(p, 0x1c0) = 0;
    return wave;
}
RE_HOOK(0x4dea70, c3m4_consort_killed_4dea70, "53 55 56 8b 74 24 14 57");

// C3M4 Gemahlinnenkampf beginnen: Bits 0x1800 in +0, auf 6 Gemahlinnen auffüllen (0x4dfcd0), dann Gemahlinnen (Typ
// 0x12) reihum auf die Knoten +0x208 verteilen (Liste je Knoten +0x334, Zähler +0x314), bis die Welle +0x1c0 laut
// Tabelle 0x57820c voll ist. Rückgabe wie EAX.
// FUNCTION: STTA 0x4df120
int __cdecl c3m4_start_consort_battle_4df120(void* p) {
    uint32_t node = 0;
    bt_log(str(0x578e64));
    bt_log(str(0x578e40), at(p, 0x1b8));
    at<uint32_t>(p, 0) |= 0x1800;
    if (at<uint32_t>(p, 0x1b8) < 6)
        for (uint32_t i = 0; i < 6 - at<uint32_t>(p, 0x1b8); ++i) c3m4_send_341_random_consort_4dfcd0(p);
    uint32_t remaining = at<uint32_t>(p, 0x1b8);
    at(p, 0x1bc) = 0;
    uint8_t* const list = reinterpret_cast<uint8_t*>(input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0)) + 0xc;
    uint8_t* u = list_first(list);
    if (!u) return 0;
    for (;;) {
        if (remaining == 0) return to_i32(u);
        if (at(u, 0x1c) == 0x12) {
            const int ni = static_cast<int>(node);
            const int cnt = at(p, 0x314 + ni * 4);
            at(p, 0x334 + (cnt + ni * 6) * 4) = at(u, 0x10);
            ++at(p, 0x314 + ni * 4);
            input_dispatch(at(u, 0xcc), 0x317, at(p, 0x208 + ni * 4), 0);
            input_dispatch(at(u, 0xcc), 0x361, ni, 0);
            input_dispatch(at(u, 0xcc), 0x332, 1, 0);
            bt_log(str(0x578e18), at<uint32_t>(p, 0x1b8) - remaining, node);
            --remaining;
            at(p, 0x1c8 + at(p, 0x1bc) * 4) = at(u, 0x10);
            const uint32_t fighting = static_cast<uint32_t>(++at(p, 0x1bc));
            if (fighting >= g_consorts_per_wave_57820c[at(p, 0x1c0)]) {
                const int wave = at(p, 0x1c0) + 1;
                at(p, 0x1c0) = wave;
                if (static_cast<uint32_t>(wave) >= 3) at(p, 0x1c0) = 0;
                return wave;
            }
            if (++node >= at<uint32_t>(p, 0x300)) node = 0;
        }
        u = list_next(list, u);
        if (!u) return 0;
    }
}
RE_HOOK(0x4df120, c3m4_start_consort_battle_4df120, "53 55 56 57 68 64 8e 57 00");
