// Nachbauten aus dem Adressbereich 0x470000 bis 0x47ffff (Welle 18, Paket w18_1), Beleg ghidra/dump.py <adresse>.
// Mauszeiger-Modus je Kommando (0x47e220) und Klick-Auswertung eines kleinen Auswahlrechtecks (0x47f4d0).
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

auto* const input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
auto* const input_dispatch_14_479fe0 = re::orig<int __cdecl(uint32_t)>(0x479fe0);
auto* const screen_point_test_4a72b0 = re::orig<int __cdecl(int, int)>(0x4a72b0);
auto* const view_hit_test_4f7790 = re::orig<int __cdecl(int, int)>(0x4f7790);
auto* const in_view_range_4f5900 = re::orig<int __cdecl(int, int)>(0x4f5900);
auto* const sub_47c8b0 = re::orig<int __cdecl(void*, int, int, int)>(0x47c8b0);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const entry_flag20000_check_4f2160 = re::orig<int __cdecl(int)>(0x4f2160);
auto* const owner_flags28_bit0_4ae480 = re::orig<uint32_t __cdecl()>(0x4ae480);
auto* const owner_flags28_bit4_4ae450 = re::orig<uint32_t __cdecl()>(0x4ae450);
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const slot_by_field40_164_4b03a0 = re::orig<void* __cdecl(int, int)>(0x4b03a0);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const c1m4_toggle_truck_flag_4ae500 = re::orig<int __cdecl()>(0x4ae500);
auto* const send_125_49ab80 = re::orig<int __cdecl(int, int, int)>(0x49ab80);
auto* const dispatch_125_49abe0 = re::orig<int __cdecl(int, int, int, int)>(0x49abe0);
auto* const dispatch_736_4ae0c0 = re::orig<int __cdecl()>(0x4ae0c0);
auto* const select_release_47fb50 = re::orig<void __cdecl(void*)>(0x47fb50);
auto* const min_dist_4811e0 = re::orig<float __cdecl()>(0x4811e0);
auto* const fn_48f060 = re::orig<int __cdecl(int, int, int, int, int, int, int, int)>(0x48f060);
auto* const active_pos_copy_4ae4a0 = re::orig<int __cdecl(float*)>(0x4ae4a0);
auto* const vec3_dist_sq_53c960 = re::orig<float __cdecl(const float*, const float*)>(0x53c960);

// Zeiger-Modus je Kommando +0x68 (0x22 Einträge): 0x566810 bei erlaubter, 0x566898 bei nicht erlaubter Aktion.
const int (&g_mode_table_566810)[0x22] = re::global<const int[0x22]>(0x566810);
const int (&g_mode_table_566898)[0x22] = re::global<const int[0x22]>(0x566898);
const float& x7_const_55c530 = re::global<const float>(0x55c530);
const float& g_float_55c318 = re::global<const float>(0x55c318);

// 12 Byte (drei dwords) kopieren wie die MOV-Folgen des Originals.
void copy3(void* dst, void* src) {
    at<uint32_t>(dst, 0) = at<uint32_t>(src, 0);
    at<uint32_t>(dst, 4) = at<uint32_t>(src, 4);
    at<uint32_t>(dst, 8) = at<uint32_t>(src, 8);
}

// *out auf v setzen, bei Änderung vorher input_dispatch_14_479fe0(v).
void mode_set_value(int* out, int v) {
    if (*out != v) input_dispatch_14_479fe0(static_cast<uint32_t>(v));
    *out = v;
}

// Wie mode_set_value mit tab[k]; das Original liest +0x68 nach dem Aufruf neu und speichert tab[+0x68].
void mode_set_from(void* a, int* out, const int* tab, int k) {
    const int v = tab[k];
    if (*out != v) input_dispatch_14_479fe0(static_cast<uint32_t>(v));
    *out = tab[at<int>(a, 0x68)];
}

// Ohne Kommando bzw. ohne passenden Fall: +0x108 == 1: 2, == 2: 3, sonst 0.
void mode_by_108(void* a, int* out) {
    const int v = at<int>(a, 0x108);
    if (v == 1) {
        mode_set_value(out, 2);
    } else if (v == 2) {
        mode_set_value(out, 3);
    } else {
        mode_set_value(out, 0);
    }
}

// +0x104 == 1: +0x10c == 0: 7, == 1: 6, sonst unverändert.
void mode_by_10c(void* a, int* out) {
    const int v = at<int>(a, 0x10c);
    if (v == 0) {
        mode_set_value(out, 7);
    } else if (v == 1) {
        mode_set_value(out, 6);
    }
}

// Ziel-Vektor des Klicks melden: Entfernung min_dist_4811e0 unter x7_const_55c530 (oder NaN, FCOMP mit TEST AH,1) als
// Nachricht 0x251.
void report_min_dist() {
    float d = min_dist_4811e0();
    if (!(d >= x7_const_55c530)) send_125_49ab80(0x251, reinterpret_cast<int>(&d), 0);
}
}  // namespace

// Zeiger-Modus für das Kommando a+0x68 wählen (Aufrufer 0x47ed40, out = 0x568f20, view = Ansicht mit Mausposition
// +0x28c/+0x290): Maus über Bedienfeld (0x4a72b0) oder Ansicht (0x4f7790) ergibt 0; ohne aktives Kommando (+0x50 == 0)
// nach +0x104/+0x10c/+0x108; sonst je Kommando aus g_mode_table_566810 (erlaubt) oder g_mode_table_566898, abhängig von
// +0x104, +0x108, Sichtweite (0x4f5900) und Besitzer-Flags. Bei Kommando 2 danach Zielpunkt +0xf8 nach +0x114 und
// Nachricht 0x26e (0x47c8b0). Der einzige Aufrufer verwirft EAX.
// FUNCTION: STTA 0x47e220
void __cdecl mode_select_47e220(void* a, void* view, int* out) {
    const int hit = screen_point_test_4a72b0(at<int>(view, 0x28c), at<int>(view, 0x290));
    const int over = view_hit_test_4f7790(at<int>(view, 0x28c), at<int>(view, 0x290));
    const int in_range = in_view_range_4f5900(at<int>(view, 0x28c), at<int>(view, 0x290));
    const bool blocked = hit != 0 || over != 0;
    const int* const ok = g_mode_table_566810;
    const int* const no = g_mode_table_566898;

    if (at<int>(a, 0x50) == 0) {
        if (blocked) return mode_set_value(out, 0);
        const int s104 = at<int>(a, 0x104);
        if (s104 == 1) return mode_by_10c(a, out);
        if (s104 == 2) return mode_set_value(out, at<int>(a, 0x10c) == 9 ? 3 : 4);
        return mode_by_108(a, out);
    }

    const int k = at<int>(a, 0x68);
    switch (k) {
        case 1:
        case 0x18:
            if (blocked) break;
            return mode_set_from(a, out, at<int>(a, 0x108) == 1 ? ok : no, k);
        case 2:
            if (blocked) break;
            if (at<int>(a, 0x108) != 1) return mode_set_from(a, out, no, k);
            mode_set_from(a, out, ok, k);
            copy3(static_cast<uint8_t*>(a) + 0x114, static_cast<uint8_t*>(a) + 0xf8);
            sub_47c8b0(a, 0x26e, 0, 0);
            return;
        case 5:
        case 6:
        case 0xc:
            if (blocked) break;
            if (in_range) return mode_set_from(a, out, no, k);
            return mode_set_from(a, out, at<int>(a, 0x104) == 2 ? ok : no, k);
        case 8:
        case 9:
        case 10:
            if (screen_point_test_4a72b0(at<int>(view, 0x28c), at<int>(view, 0x290))) {
                const uint32_t f = owner_flags28_bit0_4ae480();
                return mode_set_from(a, out, f ? ok : no, at<int>(a, 0x68));
            }
            return mode_set_from(a, out, at<int>(a, 0x104) == 1 ? ok : no, at<int>(a, 0x68));
        case 0x10:
        case 0x21:
            if (blocked) break;
            return mode_set_from(a, out, at<int>(a, 0x108) == 1 ? ok : no, k);
        case 0x11: {
            if (screen_point_test_4a72b0(at<int>(view, 0x28c), at<int>(view, 0x290))) {
                const uint32_t f = owner_flags28_bit4_4ae450();
                return mode_set_from(a, out, f ? ok : no, at<int>(a, 0x68));
            }
            bool allowed = false;
            uint8_t* const t = at<uint8_t*>(a, 0xf4);
            if (at<int>(a, 0x104) == 1 && t && at<int>(t, 0xcc)) {
                const int id = at<int>(t, 0x10);
                uint8_t* const slot =
                    static_cast<uint8_t*>(slot_by_field40_164_4b03a0(global_5b7e90_field_94_4f0290(), id));
                if (slot && input_dispatch(at<int>(at<uint8_t*>(a, 0xf4), 0xcc), 0x21c, 0, 0) &&
                    !(at<uint8_t>(slot, 0x44) & 0x20)) {
                    allowed = true;
                }
            }
            return mode_set_from(a, out, allowed ? ok : no, at<int>(a, 0x68));
        }
        case 0x1c:
            if (blocked) break;
            return mode_set_from(a, out, at<int>(a, 0x108) == 1 || at<int>(a, 0x104) == 2 ? ok : no, k);
        case 0x1d:
            if (blocked) break;
            if (in_range) return mode_set_from(a, out, no, k);
            if (at<int>(a, 0x104) == 2) {
                uint8_t* const e = static_cast<uint8_t*>(send_11a_49ad60(at<int>(a, 0x6c)));
                if (e && entry_flag20000_check_4f2160(at<int>(e, 0x1c)) == 1) at<int>(a, 0x104) = 0;
                if (at<int>(a, 0x104) == 2) return mode_set_from(a, out, ok, at<int>(a, 0x68));
            }
            return mode_set_from(a, out, no, at<int>(a, 0x68));
        case 0x1f:
        case 0x20:
            if (blocked) break;
            if (in_range) return mode_set_from(a, out, no, k);
            if (at<int>(a, 0x108) == 1) {
                if (at<int>(a, 0x104) != 2) return mode_set_value(out, 0x1e);
                return mode_set_from(a, out, ok, k);
            }
            return mode_set_from(a, out, at<int>(a, 0x104) == 2 ? ok : no, k);
        default: {
            if (blocked) break;
            const int s104 = at<int>(a, 0x104);
            if (s104 == 1) return mode_by_10c(a, out);
            if (s104 == 2) return mode_set_value(out, 4);
            return mode_by_108(a, out);
        }
    }
    mode_set_value(out, 0);
}
RE_HOOK(0x47e220, mode_select_47e220, "53 55 56 57 8b 7c 24 18");

// Klick ohne Aufziehen (Aufrufer 0x47f090, Fläche nicht größer als g_scale_55c568) für den Zustand s auswerten. Mit
// Ziel s+0xf4: je nach Modus +0x10c Nachricht 0x22d/0x22f an das Ziel, Lkw-Flag (0x4ae500), sonst nach Kommando +0x50
// Ziel nach +0x6c übernehmen (Kommandos 8, 9, 0xa, 0xd), Nachrichten 0x270/0x271 (Kommando +0x68 9/10) oder bei +0x104
// 1/2 Auswahl (0x47fb50), Angriff 0x264 oder Bewegung 0x266/0x283. Ohne Ziel: Wegpunkt +0xf8 nach +0x74 bzw. in die
// Liste +0xd4 (Kommando 5, bis 8 Punkte), sonst Bewegung zum Klickpunkt. Am Ende meist +0x50 = 0. Der einzige Aufrufer
// verwirft EAX.
// FUNCTION: STTA 0x47f4d0
void __cdecl rect_click_apply_47f4d0(uint8_t* s) {
    if (at<int>(s, 0x13c) == 0) return;
    uint8_t* const t = at<uint8_t*>(s, 0xf4);
    if (t) {
        const int mode = at<int>(s, 0x10c);
        if (mode == 5) {
            input_dispatch(at<int>(t, 0xcc), 0x22d, at<int>(s, 0x110), 0);
            return;
        }
        if (mode == 3 || mode == 4) {
            input_dispatch(at<int>(t, 0xcc), 0x22f, 0, 0);
            return;
        }
        if (mode == 8 && at<int>(s, 0x68) != 8 && (at<uint32_t>(s, 0x5c) & 0x100)) {
            c1m4_toggle_truck_flag_4ae500();
            return;
        }
        const int st = at<int>(s, 0x50);
        switch (st) {
            case 1: {
                const int k = at<int>(s, 0x68);
                if (k == 9 || k == 10) {
                    int id = at<int>(t, 0x10);
                    send_125_49ab80(k == 9 ? 0x270 : 0x271, 1, reinterpret_cast<int>(&id));
                    return;
                }
                if (at<int>(s, 0x104) != 1) break;
                const int id = at<int>(t, 0x10);
                at<int>(s, 0x50) = 8;
                at<int>(s, 0x6c) = id;
                return;
            }
            case 2:
                if (at<int>(s, 0x104) != 2) break;
                {
                    const int id = at<int>(t, 0x10);
                    at<int>(s, 0x50) = 9;
                    at<int>(s, 0x6c) = id;
                }
                return;
            case 3: {
                const int s104 = at<int>(s, 0x104);
                if (s104 != 2 && s104 != 1) break;
                const int id = at<int>(t, 0x10);
                at<int>(s, 0x50) = 0xa;
                at<int>(s, 0x6c) = id;
                return;
            }
            case 6:
                if (at<int>(s, 0x104) != 2) break;
                {
                    const int id = at<int>(t, 0x10);
                    at<int>(s, 0x50) = 0xd;
                    at<int>(s, 0x6c) = id;
                }
                return;
            default: {
                const int s104 = at<int>(s, 0x104);
                if (s104 == 1) {
                    if (at<uint8_t>(s, 0) & 2) {
                        const int flag = dispatch_736_4ae0c0() <= 1 ? 0 : 2;
                        uint8_t* const r =
                            reinterpret_cast<uint8_t*>(input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0));
                        dispatch_125_49abe0(at<int>(r, 8), 0x264, at<int>(at<uint8_t*>(s, 0xf4), 0x10), flag);
                    } else {
                        switch (mode) {
                            case 1:
                            case 2:
                            case 4:
                                select_release_47fb50(t);
                                break;
                            case 6: {
                                report_min_dist();
                                uint8_t* const t2 = at<uint8_t*>(s, 0xf4);
                                if (t2) {
                                    fn_48f060(global_5b7ec4_get(), 0x266, reinterpret_cast<int>(t2 + 0x20), 0, 0, 1, 0,
                                              0);
                                    send_125_49ab80(0x283, 2, 0);
                                }
                                break;
                            }
                            case 7:
                                send_125_49ab80(0x27d, 0x12, at<int>(t, 0x10));
                                break;
                            case 8:
                                if (at<uint32_t>(s, 0x5c) & 0x100) c1m4_toggle_truck_flag_4ae500();
                                break;
                            default:
                                break;
                        }
                    }
                } else if (s104 == 2) {
                    if (at<int>(s, 0x68) == 0x1c) {
                        if (st == 0) at<int>(s, 0x68) = 0;
                    } else {
                        const int flag = dispatch_736_4ae0c0() <= 1 ? 0 : 2;
                        report_min_dist();
                        send_125_49ab80(0x264, at<int>(at<uint8_t*>(s, 0xf4), 0x10), flag);
                    }
                }
                if (at<int>(s, 0x68) == 0x1c) return;
                break;
            }
        }
        at<int>(s, 0x50) = 0;
        return;
    }

    switch (at<int>(s, 0x50)) {
        case 1: {
            const uint32_t k = at<uint32_t>(s, 0x68);
            if (k >= 9 && (k <= 10 || k == 0x11)) {
                at<int>(s, 0x68) = 0;
                at<int>(s, 0x50) = 0;
                return;
            }
            break;
        }
        case 2:
        case 3:
        case 6: {
            const uint32_t k = at<uint32_t>(s, 0x68);
            if (k == 5 || (k > 0x1e && k <= 0x20)) {
                at<int>(s, 0x50) = 0xb;
                copy3(s + 0x74, s + 0xf8);
                return;
            }
            break;
        }
        case 4:
            if (at<int>(s, 0x108) != 1) break;
            at<int>(s, 0x50) = 0xb;
            copy3(s + 0x74, s + 0xf8);
            return;
        case 5: {
            if (at<int>(s, 0x108) != 1) break;
            const int n = at<int>(s, 0x70);
            if (n >= 8) {
                at<int>(s, 0x50) = 0xc;
                return;
            }
            copy3(at<uint8_t*>(s, 0xd4 + n * 4) + 0x18, s + 0xf8);
            at<uint32_t>(at<uint8_t*>(s, 0xd4 + at<int>(s, 0x70) * 4), 0xc) &= 0xffffffbf;
            copy3(s + 0x74 + at<int>(s, 0x70) * 0xc, s + 0xf8);
            at<int>(s, 0x70) = at<int>(s, 0x70) + 1;
            return;
        }
        default:
            if (at<uint8_t>(s, 0) & 2) {
                uint8_t* const r = reinterpret_cast<uint8_t*>(input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0));
                dispatch_125_49abe0(at<int>(r, 8), 0x266, reinterpret_cast<int>(s + 0xf8), 0);
                return;
            }
            if (at<int>(s, 0x108) != 1) return;
            {
                float pos[3];
                if (active_pos_copy_4ae4a0(pos) == 1 &&
                    !(vec3_dist_sq_53c960(pos, reinterpret_cast<const float*>(s + 0xf8)) >= g_float_55c318)) {
                    report_min_dist();
                    send_125_49ab80(0x266, reinterpret_cast<int>(pos), 0);
                    return;
                }
                report_min_dist();
                fn_48f060(global_5b7ec4_get(), 0x266, reinterpret_cast<int>(s + 0xf8), 0, 0, 1, 0, 0);
                send_125_49ab80(0x283, 2, 0);
            }
            return;
    }
    at<int>(s, 0x50) = 0;
}
RE_HOOK(0x47f4d0, rect_click_apply_47f4d0, "83 ec 0c 53 56 8b 74 24 18");
