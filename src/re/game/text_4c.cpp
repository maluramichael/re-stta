// Nachbauten aus dem Adressbereich 0x4c0000 bis 0x4cffff, Beleg ghidra/dump.py <adresse>.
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
}  // namespace

// Sendet Nachricht 0x272 (Argumente 0, 2) an das Objekt in Feld +0xcc des zweiten Parameters
// FUNCTION: STTA 0x4c4630
int __cdecl send_272_to_field_cc_4c4630(int, void* b) {
    return input_dispatch(at(b, 0xcc), 0x272, 0, 2);
}
RE_HOOK(0x4c4630, send_272_to_field_cc_4c4630, "8b 44 24 08 6a 02 6a 00 68 72 02 00 00");

namespace {
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const bt_log = re::orig<int __cdecl(const char*, ...)>(0x531e00);
}  // namespace

// C2M7: Callback 0x4c27c0 an das Objekt aus global_5b7ec4 (Nachricht 0x12b), danach Logzeile mit Feld +0x108.
// Rückgabe wie EAX: Ergebnis von bt_log.
// FUNCTION: STTA 0x4c2780
int __cdecl c2m7_num_zombies_4c2780(void* p) {
    input_dispatch(global_5b7ec4_get(), 0x12b, 0x4c27c0, reinterpret_cast<int>(p));
    return bt_log(reinterpret_cast<const char*>(0x571b24), at(p, 0x108));
}
RE_HOOK(0x4c2780, c2m7_num_zombies_4c2780, "56 8b 74 24 08 56 68 c0 27 4c 00");

// Sucht unter 6 Einträgen (Größe 0xac ab +0x15c) den mit Feld +0x4c == v, setzt ihn zurück und markiert das
// Objekt aus +0x64 mit Bit 0x40. Der erste Parameter ist ungenutzt. Rückgabe wie EAX: Objekt aus +0x64 bzw. das
// Zeigerende nach der Schleife, wenn nichts gefunden wurde.
// FUNCTION: STTA 0x4c9810
void* __cdecl clear_entry_by_4c_4c9810(int, void* p, uint32_t v) {
    uint8_t* e = static_cast<uint8_t*>(p) + 0x15c;
    for (uint32_t i = 0; i < 6; ++i, e += 0xac) {
        if (at<uint32_t>(e, 0x4c) == v) {
            at(e, 0x4c) = -1;
            at<uint32_t>(e, 0) &= 0xffffafff;
            at(e, 0xc) = 0;
            void* o = at<void*>(e, 0x64);
            at<uint32_t>(o, 0xc) |= 0x40;
            return o;
        }
    }
    return e;
}
RE_HOOK(0x4c9810, clear_entry_by_4c_4c9810, "8b 44 24 08 8b 54 24 0c 33 c9");

// Missionsschritt C2M4 "Halt mission": merkt Felder +0xc4 und +0xd0, setzt +0xd0 auf 10. Rückgabe p (EAX).
// FUNCTION: STTA 0x4ca720
void* __cdecl c2m4_halt_mission_4ca720(void* p) {
    bt_log(reinterpret_cast<const char*>(0x573af0));
    const int a = at(p, 0xc4);
    const int b = at(p, 0xd0);
    at(p, 0xcc) = a;
    at(p, 0xd4) = b;
    at(p, 0xd0) = 10;
    return p;
}
RE_HOOK(0x4ca720, c2m4_halt_mission_4ca720, "68 f0 3a 57 00 e8 d6 76 06 00");

// ---- Paket w6_2
namespace {
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const send_11b_49adc0 = re::orig<uint8_t* __cdecl()>(0x49adc0);
auto* const global_5b8374_addr = re::orig<uint32_t* __cdecl()>(0x4f18a0);
const char* w_str(uint32_t a) {
    return reinterpret_cast<const char*>(a);
}
}  // namespace

// Zählt die Einheiten vom Typ 0x74 oder 0x75 in der Liste von send_11b (p+0x318).
// FUNCTION: STTA 0x4c4e90
int __cdecl count_units_74_75_4c4e90(void* p) {
    at(p, 0x318) = 0;
    uint8_t* q = send_11b_49adc0();
    if (!q) return 0;
    void* l = q + 0xc;
    for (void* n = list_first(l); n; n = list_next(l, n)) {
        const int t = at(n, 0x1c);
        if (t == 0x74 || t == 0x75) ++at(p, 0x318);
    }
    return 0;
}
RE_HOOK(0x4c4e90, count_units_74_75_4c4e90, "56 57 8b 7c 24 0c");

// FUNCTION: STTA 0x4c75a0
void __cdecl c2m4_airstrip_unit_id_4c75a0(void* p) {
    uint32_t* t = global_5b8374_addr();
    if (t) {
        const uint32_t n = t[0];
        for (uint32_t i = 0; i < n; ++i) {
            if (t[11 + i * 3] == 5) {
                at<uint32_t>(p, 0x150) = t[10 + i * 3];
                break;
            }
        }
    }
    bt_log(w_str(0x573428), at(p, 0x150));
}
RE_HOOK(0x4c75a0, c2m4_airstrip_unit_id_4c75a0, "56 57 e8 f9 a2 02 00");

// Wert v aus den sechs Gruppen (Größe 0xac ab +0x1ac, Anzahl bei Gruppe-0x20) streichen: auf -1 setzen, Zähler bei
// Gruppe-0x10 verringern. Rückgabe wie im Original der Gruppenzeiger.
// FUNCTION: STTA 0x4c9430
uint8_t* __cdecl group_remove_id_4c9430(void* p, int v) {
    uint8_t* g = static_cast<uint8_t*>(p) + 0x1ac;
    for (uint32_t i = 0; i < 6; ++i, g += 0xac) {
        const uint32_t n = at<uint32_t>(g, -0x20);
        for (uint32_t j = 0; j < n; ++j) {
            if (at(g, j * 4) == v) {
                at(g, j * 4) = -1;
                --at(g, -0x10);
                return g;
            }
        }
    }
    return g;
}
RE_HOOK(0x4c9430, group_remove_id_4c9430, "8b 44 24 04 53 56 57 8b 7c 24 14");

// Zählt Einheiten vom Typ 0x74/0x75, bei denen Nachricht 0x21c an +0xcc 0 ergibt.
// FUNCTION: STTA 0x4c9950
int __cdecl count_units_74_75_no_21c_4c9950() {
    int cnt = 0;
    uint8_t* q = send_11b_49adc0();
    if (!q) return 0;
    void* l = q + 0xc;
    for (void* n = list_first(l); n; n = list_next(l, n)) {
        const int t = at(n, 0x1c);
        if ((t == 0x74 || t == 0x75) && input_dispatch(at(n, 0xcc), 0x21c, 0, 0) == 0) ++cnt;
    }
    return cnt;
}
RE_HOOK(0x4c9950, count_units_74_75_no_21c_4c9950, "53 56 57 33 db e8 66 14 fd ff");

// FUNCTION: STTA 0x4ca2d0
int __cdecl c2m4_spawn_warriors_4ca2d0(void* p) {
    bt_log(w_str(0x573aa0));
    void* n = send_11a_49ad60(at(p, 0x150));
    if (!n) return 0;
    input_dispatch(at(n, 0xcc), 0x341, 0x1a, 0);
    return input_dispatch(at(n, 0xcc), 0x341, 0x1a, 0);
}
RE_HOOK(0x4ca2d0, c2m4_spawn_warriors_4ca2d0, "56 68 a0 3a 57 00 e8 25 7b 06 00");

// Typ-0xc7-Einheiten der send_11b-Liste: Feld +0x10 hinten an die Tabelle bei p+0x2d4 (Zähler p+0x2fc) anfügen.
// send_11b wird wie im Original nicht auf 0 geprüft.
// FUNCTION: STTA 0x4cea30
int __cdecl collect_units_c7_4cea30(void* p) {
    uint8_t* q = send_11b_49adc0();
    void* l = q + 0xc;
    for (void* n = list_first(l); n; n = list_next(l, n)) {
        if (at(n, 0x1c) == 0xc7) {
            const int idx = at(p, 0x2fc);
            at(p, 0x2d4 + idx * 4) = at(n, 0x10);
            at(p, 0x2fc) = at(p, 0x2fc) + 1;
        }
    }
    return 0;
}
RE_HOOK(0x4cea30, collect_units_c7_4cea30, "57 e8 8a c3 fc ff 8d 78 0c");

// ---- Paket w7_2
namespace {
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
uint8_t*& g_spw_types = re::global<uint8_t*>(0x869d24);

// Objekt zur Id aus +0x120 und danach alle Objekte der Liste ab +0x124 (Anzahl +0x130): f(Objekt) für jedes
// gefundene. Rückgabe wie EAX: die Anzahl.
template <class F>
uint32_t for_group_120(void* p, F f) {
    if (void* r = send_11a_49ad60(at(p, 0x120))) f(r);
    for (uint32_t i = 0; i < at<uint32_t>(p, 0x130); ++i)
        if (void* r = send_11a_49ad60(at(p, 0x124 + i * 4))) f(r);
    return at<uint32_t>(p, 0x130);
}
}  // namespace

// Bit 0x80 in +0x2e8 setzen (flag == 1) oder löschen, dazu Nachricht 0x277 an das Objekt zu id. Rückgabe: neue Flags.
// FUNCTION: STTA 0x4c2a20
int __cdecl c2m7_possess_toggle_4c2a20(void* p, int id, int flag) {
    void* r = send_11a_49ad60(id);
    if (!r) return 0;
    const int a = at(p, 0x128);
    if (flag == 1) {
        input_dispatch(at(r, 0xcc), 0x277, 0x14, a);
        const int v = at(p, 0x2e8) | 0x80;
        at(p, 0x2e8) = v;
        return v;
    }
    input_dispatch(at(r, 0xcc), 0x277, 0, a);
    const int v = at(p, 0x2e8) & 0xffffff7f;
    at(p, 0x2e8) = v;
    return v;
}
RE_HOOK(0x4c2a20, c2m7_possess_toggle_4c2a20, "8b 44 24 08 56 50 e8 35 83 fd ff");

// Wie 4c2a20, aber mit der Id aus +0x124 und Logzeile. Rückgabe wie EAX: Ergebnis von bt_log.
// FUNCTION: STTA 0x4c2aa0
int __cdecl c2m7_possess_bishop_4c2aa0(void* p, int flag) {
    void* r = send_11a_49ad60(at(p, 0x124));
    if (!r) return 0;
    const int a = at(p, 0x128);
    if (flag == 1) {
        input_dispatch(at(r, 0xcc), 0x277, 0x14, a);
        at(p, 0x2e8) = at(p, 0x2e8) | 0x80;
        return bt_log(reinterpret_cast<const char*>(0x571bd4));
    }
    input_dispatch(at(r, 0xcc), 0x277, 0, a);
    at(p, 0x2e8) = at(p, 0x2e8) & 0xffffff7f;
    return bt_log(reinterpret_cast<const char*>(0x571bb8));
}
RE_HOOK(0x4c2aa0, c2m7_possess_bishop_4c2aa0, "56 8b 74 24 08 8b 86 24 01 00 00");

// Hat p den Typ (+0x1c) 0x87 bis 0x8a: Nachrichten 0x225 und 0x228 an p, send_11a(q+0x124) (Ergebnis ungenutzt,
// das Original prüft stattdessen p auf 0) und Nachrichten 0x26d und 0x27d an p. Rückgabe immer 1.
// FUNCTION: STTA 0x4c2c90
int __cdecl activate_if_type_87_8a_4c2c90(void* p, void* q) {
    const uint32_t t = at<uint32_t>(p, 0x1c);
    if (t >= 0x87 && t <= 0x8a) {
        input_dispatch(at(p, 0xcc), 0x225, 0, 0);
        input_dispatch(at(p, 0xcc), 0x228, 1, 0);
        send_11a_49ad60(at(q, 0x124));
        if (p) {
            input_dispatch(at(p, 0xcc), 0x26d, 0, 0);
            input_dispatch(at(p, 0xcc), 0x27d, 2, 0);
        }
    }
    return 1;
}
RE_HOOK(0x4c2c90, activate_if_type_87_8a_4c2c90, "56 8b 74 24 08 8b 46 1c");

// C2M4 "Enable camera crew": Nachricht 0x228 (1) an die Gruppe. Rückgabe: Anzahl.
// FUNCTION: STTA 0x4c7a60
uint32_t __cdecl c2m4_enable_camera_crew_4c7a60(void* p) {
    bt_log(reinterpret_cast<const char*>(0x5734d8));
    return for_group_120(p, [](void* r) { input_dispatch(at(r, 0xcc), 0x228, 1, 0); });
}
RE_HOOK(0x4c7a60, c2m4_enable_camera_crew_4c7a60, "53 57 68 d8 34 57 00");

// C2M4 "Camera crew protection %s": Nachricht 0x423 (flag) an die Gruppe. Rückgabe: Anzahl.
// FUNCTION: STTA 0x4c7bb0
uint32_t __cdecl c2m4_camera_crew_protection_4c7bb0(void* p, int flag) {
    bt_log(reinterpret_cast<const char*>(0x57351c), reinterpret_cast<const char*>(flag == 1 ? 0x573544 : 0x573540));
    return for_group_120(p, [flag](void* r) { input_dispatch(at(r, 0xcc), 0x423, flag, 0); });
}
RE_HOOK(0x4c7bb0, c2m4_camera_crew_protection_4c7bb0, "53 55 8b 6c 24 10 57 83 fd 01");

// C2M4 "Settlers for farm %d protection %s": Nachricht 0x423 (flag) an die Siedler der Farm idx
// (Einträge zu 0xac Byte ab +0x15c, Anzahl +0x30, Ids ab +0x1c, 0 = leer). Rückgabe: Anzahl.
// FUNCTION: STTA 0x4c7c50
uint32_t __cdecl c2m4_settlers_for_farm_protection_4c7c50(void* p, int flag, int idx) {
    uint8_t* e = static_cast<uint8_t*>(p) + 0x15c + idx * 0xac;
    bt_log(reinterpret_cast<const char*>(0x573548), idx + 1,
           reinterpret_cast<const char*>(flag == 1 ? 0x573544 : 0x573540));
    for (uint32_t i = 0; i < at<uint32_t>(e, 0x30); ++i) {
        const int id = at(e, 0x1c + i * 4);
        if (id) {
            if (void* r = send_11a_49ad60(id)) input_dispatch(at(r, 0xcc), 0x423, flag, 0);
        }
    }
    return at<uint32_t>(e, 0x30);
}
RE_HOOK(0x4c7c50, c2m4_settlers_for_farm_protection_4c7c50, "8b 4c 24 0c 53 55 8b 6c 24 10");

// C2M4 "Settler killed for farm %d": sucht die Id v in den sechs Farm-Einträgen (0xac Byte ab +0x178, Anzahl +0x14,
// Rest +0x18), löscht sie und meldet, wenn kein Siedler übrig ist. Rückgabe: 1 gefunden, sonst 0.
// FUNCTION: STTA 0x4c91b0
int __cdecl c2m4_settler_killed_4c91b0(void* p, int v) {
    uint8_t* g = static_cast<uint8_t*>(p) + 0x178;
    for (uint32_t k = 0; k < 6; ++k, g += 0xac) {
        for (uint32_t i = 0; i < at<uint32_t>(g, 0x14); ++i) {
            if (at(g, i * 4) == v) {
                bt_log(reinterpret_cast<const char*>(0x573888), k + 1);
                at(g, i * 4) = 0;
                const int n = at(g, 0x18) - 1;
                at(g, 0x18) = n;
                if (n == 0) bt_log(reinterpret_cast<const char*>(0x573860), k + 1);
                return 1;
            }
        }
    }
    return 0;
}
RE_HOOK(0x4c91b0, c2m4_settler_killed_4c91b0, "8b 44 24 04 8b 54 24 08 53 56 57");

// Nachricht 0x227 (Adresse p+0x120, Anzahl+1) an die Gruppe. Rückgabe: Anzahl.
// FUNCTION: STTA 0x4c9c50
uint32_t __cdecl send_227_to_group_4c9c50(void* p) {
    return for_group_120(p, [p](void* r) {
        input_dispatch(at(r, 0xcc), 0x227, reinterpret_cast<int>(static_cast<uint8_t*>(p) + 0x120), at(p, 0x130) + 1);
    });
}
RE_HOOK(0x4c9c50, send_227_to_group_4c9c50, "55 56 8b 74 24 0c 57");

// Nachricht 0x262 (a) an die Gruppe. Rückgabe: Anzahl.
// FUNCTION: STTA 0x4ca450
uint32_t __cdecl send_262_to_group_4ca450(void* p, int a) {
    return for_group_120(p, [a](void* r) { input_dispatch(at(r, 0xcc), 0x262, a, 0); });
}
RE_HOOK(0x4ca450, send_262_to_group_4ca450, "53 8b 5c 24 08 55 57");

// Zieht dt * scale von Feld +0x20 (Abstand 0x24) aller Unterelemente der Einträge 1.. des Typs obj+0x14 in g_spw_types
// ab (Typeintrag 0x60 Byte ab +0x28, Einträge 0x7c Byte ab +0xc, Anzahl +0x34, Feldzeiger +0x64); Werte unter der
// Konstante 0x55c878 (NaN eingeschlossen) bekommen 0x55c524 dazu. Rechnung in double, das Original rechnet im
// x87-Register.
// FUNCTION: STTA 0x4ca820
void __cdecl spw_types_scroll_field20_4ca820(int, void* obj, float scale) {
    if (!obj) return;
    const float dt = frame_seconds_get();
    uint8_t* t = at<uint8_t*>(g_spw_types + at(obj, 0x14) * 0x60, 0x28);
    if (at<uint32_t>(t, 0) <= 1) return;
    const double x = static_cast<double>(dt) * static_cast<double>(scale);
    const double lo = re::global<float>(0x55c878);
    const float add = re::global<float>(0x55c524);
    for (uint32_t j = 1; j < at<uint32_t>(t, 0); ++j) {
        uint8_t* rec = at<uint8_t*>(t, 0xc) + j * 0x7c;
        for (uint32_t k = 0; k < at<uint32_t>(rec, 0x34); ++k) {
            float* f = reinterpret_cast<float*>(at<uint8_t*>(rec, 0x64) + k * 0x24 + 0x20);
            double v = static_cast<double>(*f) - x;
            if (!(v >= lo)) v += add;
            *f = static_cast<float>(v);
        }
    }
}
RE_HOOK(0x4ca820, spw_types_scroll_field20_4ca820, "51 53 56 8b 74 24 14 85 f6");

// Gibt es in den Listen der Objekte (global_5b7ec4, Nachricht 0x11b) ein Unterobjekt (Liste +0xd0) vom Typ 0x9e oder
// 0x9f?
// FUNCTION: STTA 0x4cfec0
int __cdecl has_unit_type_9e_9f_4cfec0() {
    const int q = input_dispatch(global_5b7ec4_get(), 0x11b, 0, 0);
    if (!q) return 0;
    void* l = reinterpret_cast<uint8_t*>(q) + 0xc;
    for (void* n = list_first(l); n; n = list_next(l, n)) {
        void* l2 = static_cast<uint8_t*>(n) + 0xd0;
        for (void* m = list_first(l2); m; m = list_next(l2, m)) {
            const int t = at(m, 0x1c);
            if (t == 0x9e || t == 0x9f) return 1;
        }
    }
    return 0;
}
RE_HOOK(0x4cfec0, has_unit_type_9e_9f_4cfec0, "53 56 57 6a 00 6a 00 68 1b 01 00 00");

// ---- Paket w8_5
namespace {
auto* const send_235_field_cc_4f0c50 = re::orig<int __cdecl(void*, int)>(0x4f0c50);
auto* const list_foreach_others_48d950 = re::orig<int __cdecl(void*, void*, void*, int)>(0x48d950);
auto* const vec3_dist_sq_53c960 = re::orig<double __cdecl(const float*, const float*)>(0x53c960);
auto* const list_set_flag1_5b7edc_494a90 = re::orig<void* __cdecl(int)>(0x494a90);
auto* const list_clear_flag1_5b7edc_494ad0 = re::orig<void* __cdecl(int)>(0x494ad0);
auto* const table_560990_entry = re::orig<void* __cdecl(int)>(0x403600);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const global_5b7ee4_get = re::orig<int __cdecl()>(0x4eff80);
void*& g_node_5d20fc = re::global<void*>(0x5d20fc);

inline void* ptr_of(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(static_cast<uint32_t>(v)));
}
inline const char* str_at(uint32_t a) {
    return reinterpret_cast<const char*>(a);
}

// out = b * Konstante 0x55c344 + a, je Komponente (x87, ein Rundungsschritt auf float).
__declspec(naked) void __cdecl scaled_offset_vec3_55c344(float* out, const float* a, const float* b) {
    __asm {
        mov edx, [esp + 4]
        mov ecx, [esp + 8]
        mov eax, [esp + 12]
        fld dword ptr [eax]
        fmul dword ptr ds:[0x55c344]
        fadd dword ptr [ecx]
        fstp dword ptr [edx]
        fld dword ptr [eax + 4]
        fmul dword ptr ds:[0x55c344]
        fadd dword ptr [ecx + 4]
        fstp dword ptr [edx + 4]
        fld dword ptr [eax + 8]
        fmul dword ptr ds:[0x55c344]
        fadd dword ptr [ecx + 8]
        fstp dword ptr [edx + 8]
        ret
    }
}
}  // namespace

// Nachricht 0x272 (0, 1) an das Objekt bei +0xcc, Bits 0x10e00000 in +0x18 löschen (Maske 0xef1fffff), dann send_235
// mit 100.
// FUNCTION: STTA 0x4c45f0
int __cdecl clear_flags_18_send_272_4c45f0(int, void* o) {
    input_dispatch(at(o, 0xcc), 0x272, 0, 1);
    at<uint32_t>(o, 0x18) &= 0xef1fffff;
    return send_235_field_cc_4f0c50(o, 0x64);
}
RE_HOOK(0x4c45f0, clear_flags_18_send_272_4c45f0, "56 8b 74 24 0c 6a 01 6a 00");

// C2M4: Zonen-Fähigkeit melden und den Callback 0x4c79c0 über die Liste g_node_5d20fc auf a anwenden (Datum: Zeiger auf
// b).
// FUNCTION: STTA 0x4c7980
int __cdecl c2m4_set_retrieval_zone_ability_4c7980(void* a, int b) {
    if (!a) return 0;
    bt_log(str_at(0x573494), static_cast<uint8_t*>(a) + 0x44, b);
    return list_foreach_others_48d950(g_node_5d20fc, a, reinterpret_cast<void*>(0x4c79c0), reinterpret_cast<int>(&b));
}
RE_HOOK(0x4c7980, c2m4_set_retrieval_zone_ability_4c7980, "56 8b 74 24 08 85 f6");

// 1, wenn die Entfernung (quadriert) des Objekts aus +0x120 zum Punkt 0x572680 nicht über der Grenze 0x55c318 liegt
// (auch bei NaN), sonst 0.
// FUNCTION: STTA 0x4caa00
int __cdecl obj_120_within_radius_4caa00(void* p) {
    uint8_t* o = static_cast<uint8_t*>(send_11a_49ad60(at(p, 0x120)));
    if (!o) return 0;
    const double d =
        vec3_dist_sq_53c960(reinterpret_cast<const float*>(0x572680), reinterpret_cast<const float*>(o + 0x20));
    return !(d > static_cast<double>(re::global<float>(0x55c318))) ? 1 : 0;
}
RE_HOOK(0x4caa00, obj_120_within_radius_4caa00, "8b 44 24 04 8b 88 20 01 00 00");

// C2M4: alle Kamera-Symbole (Tabelle +0x5d8, Anzahl +0x600) einblenden. Rückgabe wie EAX: Anzahl.
// FUNCTION: STTA 0x4ca0b0
unsigned __cdecl c2m4_show_camera_icons_4ca0b0(void* p) {
    bt_log(str_at(0x573a60));
    for (unsigned i = 0; i < at<unsigned>(p, 0x600); ++i) list_set_flag1_5b7edc_494a90(at(p, 0x5d8 + i * 4));
    return at<unsigned>(p, 0x600);
}
RE_HOOK(0x4ca0b0, c2m4_show_camera_icons_4ca0b0, "53 56 68 60 3a 57 00");

// C2M4: alle Kamera-Symbole ausblenden.
// FUNCTION: STTA 0x4ca100
unsigned __cdecl c2m4_hide_camera_icons_4ca100(void* p) {
    bt_log(str_at(0x573a80));
    for (unsigned i = 0; i < at<unsigned>(p, 0x600); ++i) list_clear_flag1_5b7edc_494ad0(at(p, 0x5d8 + i * 4));
    return at<unsigned>(p, 0x600);
}
RE_HOOK(0x4ca100, c2m4_hide_camera_icons_4ca100, "53 56 68 80 3a 57 00");

// Alle Einheiten (Typ +0x1c == 0x22) der Liste "Computer": Antwort s auf 0x34e als Index in die Tabelle +0x294
// eintragen, danach Nachricht 0x352 mit Callback 0x4ceaf0 (s == 2) bzw. 0x4cea90.
// FUNCTION: STTA 0x4ce980
int __cdecl computer_register_units_352_4ce980(void* p) {
    const int l = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);
    void* head = static_cast<uint8_t*>(ptr_of(l)) + 0xc;
    for (void* n = list_first(head); n; n = list_next(head, n)) {
        if (at(n, 0x1c) != 0x22) continue;
        const int s = input_dispatch(at(n, 0xcc), 0x34e, 0, 0);
        at<void*>(p, 0x294 + s * 4) = n;
        input_dispatch(at(n, 0xcc), 0x352, s == 2 ? 0x4ceaf0 : 0x4cea90, 0);
    }
    return 0;
}
RE_HOOK(0x4ce980, computer_register_units_352_4ce980, "53 56 6a 00 68 7c 10 56 00");

// Objekt aus +0x120: Bit 0x20000 in +0 und Nachricht 0x228 je nach Wert +0x20 gegen Grenze 0x55c874 umschalten
// (mode 1: immer löschen). Rückgabe: Ergebnis der Nachricht, sonst 0 (im Original unbestimmt, EAX = x87-Status).
// FUNCTION: STTA 0x4ca4e0
int __cdecl obj_120_toggle_20000_4ca4e0(void* p, int mode) {
    uint8_t* o = static_cast<uint8_t*>(send_11a_49ad60(at(p, 0x120)));
    if (!o) return 0;
    if (mode == 1) {
        at<uint32_t>(p, 0) &= 0xfffdffff;
        return input_dispatch(at(o, 0xcc), 0x228, 1, 0);
    }
    const float v = at<float>(o, 0x20);
    const float k = re::global<float>(0x55c874);
    if (!(at<uint32_t>(p, 0) & 0x20000)) {
        if (!(v >= k)) {
            at<uint32_t>(p, 0) |= 0x20000;
            return input_dispatch(at(o, 0xcc), 0x228, 0, 0);
        }
    } else if (v > k) {
        at<uint32_t>(p, 0) &= 0xfffdffff;
        return input_dispatch(at(o, 0xcc), 0x228, 1, 0);
    }
    return 0;
}
RE_HOOK(0x4ca4e0, obj_120_toggle_20000_4ca4e0, "56 8b 74 24 08 8b 86 20 01 00 00");

// C2M4: Kamera-Crew-Fähigkeit v setzen (Float +0xbc, Nachricht 0x20) beim Objekt +0x120 und allen aus der Tabelle
// +0x124 (Anzahl +0x130).
// FUNCTION: STTA 0x4c7af0
int __cdecl c2m4_set_camera_crew_ability_4c7af0(void* p, uint32_t v) {
    bt_log(str_at(0x5734f4), v);
    int ret = 0;
    uint8_t* o = static_cast<uint8_t*>(send_11a_49ad60(at(p, 0x120)));
    if (o) {
        at<float>(o, 0xbc) = static_cast<float>(static_cast<int64_t>(v));
        ret = input_dispatch(at(o, 0xc8), 0x20, static_cast<int>(v), 0);
    }
    if (at<uint32_t>(p, 0x130) != 0) {
        for (uint32_t i = 0; i < at<uint32_t>(p, 0x130); ++i) {
            o = static_cast<uint8_t*>(send_11a_49ad60(at(p, 0x124 + i * 4)));
            if (o) {
                at<float>(o, 0xbc) = static_cast<float>(static_cast<int64_t>(v));
                input_dispatch(at(o, 0xc8), 0x20, static_cast<int>(v), 0);
            }
        }
        ret = static_cast<int>(at<uint32_t>(p, 0x130));
    }
    return ret;
}
RE_HOOK(0x4c7af0, c2m4_set_camera_crew_ability_4c7af0, "83 ec 08 53 55 56 8b 74 24 1c");

// Objekt +0x124: Nachrichten 0x225 (0), 0x228 (1), 0x11f, dann 0x24b mit Position a + b * Konstante 0x55c344.
// FUNCTION: STTA 0x4c2960
int __cdecl send_target_sequence_4c2960(void* p, float* a, float* b) {
    uint8_t* o = static_cast<uint8_t*>(send_11a_49ad60(at(p, 0x124)));
    if (!o) return 0;
    input_dispatch(at(o, 0xcc), 0x225, 0, 0);
    input_dispatch(at(o, 0xcc), 0x228, 1, 0);
    input_dispatch(global_5b7ec4_get(), 0x11f, reinterpret_cast<int>(o), 0);
    float v[3];
    scaled_offset_vec3_55c344(v, a, b);
    return input_dispatch(at(o, 0xcc), 0x24b, reinterpret_cast<int>(v), reinterpret_cast<int>(b));
}
RE_HOOK(0x4c2960, send_target_sequence_4c2960, "8b 44 24 04 83 ec 0c");

// Befehlsblock 0x35fff (Tabelle 0x560990 Eintrag 4, Felder 0..3, Skalare 1.0, b+0x14, b+0x18) über die Funktion +0x74
// der Tabelle hinter +0x50/+0x74/+8 an a senden. Rückgabe 1.
// FUNCTION: STTA 0x4cdac0
int __cdecl send_cmd_35fff_4cdac0(void* a, void* b) {
    uint8_t* vt = at<uint8_t*>(at<uint8_t*>(at<uint8_t*>(a, 0x50), 0x74), 8);
    const uint8_t* t = static_cast<const uint8_t*>(table_560990_entry(4));
    uint32_t blk[20] = {};
    blk[0] = 0x35fff;
    for (int i = 0; i < 4; ++i) blk[1 + i] = *reinterpret_cast<const uint32_t*>(t + i * 4);
    blk[5] = 0x3f800000;
    blk[6] = 0x3f800000;
    at<float>(blk, 0x1c) = at<float>(b, 0x14);
    at<float>(blk, 0x20) = at<float>(b, 0x18);
    reinterpret_cast<void(__cdecl*)(void*, void*)>(at<uint32_t>(vt, 0x74))(a, blk);
    return 1;
}
RE_HOOK(0x4cdac0, send_cmd_35fff_4cdac0, "83 ec 60 53 56 57 8b 7c 24 70");

// Effekt 0x2e2 (Position v, Parameter fest) über global_5b7ee4 anlegen (Nachricht 0x1c13) und das Ergebnis in Tabelle
// +0x2e0 an Index idx legen. Nur wenn table_5bb148_int(6) und v gesetzt sind.
// FUNCTION: STTA 0x4c5120
int __cdecl create_effect_1c13_4c5120(void* a, uint32_t* v, int idx) {
    const int t = table_5bb148_int(6);
    if (!t) return 0;
    if (!v) return t;
    uint32_t s[28] = {};
    s[0] = 0x2e2;
    s[1] = v[0];
    s[2] = v[1];
    s[3] = v[2];
    s[9] = 0x3f800000;
    s[10] = 0x3dcccccd;
    s[11] = 0x40accccd;
    s[12] = 0x3ecccccd;
    s[13] = 0x3f000000;
    s[14] = 0x3e99999a;
    s[16] = static_cast<uint32_t>(t);
    s[17] = 0x10;
    s[18] = 0x41c80000;
    s[19] = 0x3fc00000;
    s[23] = 0x3f800000;
    s[25] = 0xc0800000;
    s[26] = 0x40800000;
    s[27] = 0x3f4ccccd;
    const int r = input_dispatch(global_5b7ee4_get(), 0x1c13, reinterpret_cast<int>(s), 0);
    at(a, 0x2e0 + idx * 4) = r;
    return r;
}
RE_HOOK(0x4c5120, create_effect_1c13_4c5120, "83 ec 74 6a 06");

// C2M4: Sondereinheit (Bit 0x10000 in +0x18) eintragen: Munroe (Typ 0x85) nach b+0x120 oder Kameramann (0x8b) in die
// Tabelle b+0x124 (höchstens 3, Anzahl b+0x130), danach vier Nachrichten an das Objekt bei +0xcc. Rückgabe 1.
// FUNCTION: STTA 0x4c74a0
int __cdecl c2m4_special_unit_register_4c74a0(void* a, void* b) {
    if (at<uint32_t>(a, 0x18) & 0x10000) {
        const int t = at(a, 0x1c);
        if (t == 0x85) {
            bt_log(str_at(0x57340c));
            at(b, 0x120) = at(a, 0x10);
        } else {
            if (t != 0x8b) return 1;
            if (at<uint32_t>(b, 0x130) >= 3) {
                bt_log(str_at(0x5733e4));
                return 1;
            }
            bt_log(str_at(0x5733c4));
            at(b, 0x124 + at(b, 0x130) * 4) = at(a, 0x10);
            at(b, 0x130) = at(b, 0x130) + 1;
        }
        input_dispatch(at(a, 0xcc), 0x225, 1, 0);
        input_dispatch(at(a, 0xcc), 0x41c, 0xc0000, 0);
        input_dispatch(at(a, 0xcc), 0x226, 1, 0);
        input_dispatch(at(a, 0xcc), 0x228, 0, 0);
    }
    return 1;
}
RE_HOOK(0x4c74a0, c2m4_special_unit_register_4c74a0, "56 8b 74 24 08 57");

// ---- Funktionen bis 300 Byte (Paket w9_0) ------------------------------------------------------------------------
namespace {
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const sample_stop_4f4c70 = re::orig<void __cdecl(int)>(0x4f4c70);
auto* const display_get = re::orig<uint8_t* __cdecl()>(0x402450);
auto* const list_869d20_add_entry_539020 =
    re::orig<void* __cdecl(int, int, const int*, const int*, const int*, const int*, int)>(0x539020);
auto* const send_1713_530c70 = re::orig<int __cdecl(int, int)>(0x530c70);
auto* const global_5b82c8_get = re::orig<int __cdecl()>(0x4f0cc0);
const float& g_float_55c3ec = re::global<const float>(0x55c3ec);

struct TableEntry {
    int w[13];
};
auto* const table_entry_set_537960 = re::orig<int __cdecl(TableEntry)>(0x537960);

// Tabelleneintrag (Kennung, Callback, 4, Größe, 0, 0) über 0x537960 eintragen, Rückgabe: Ergebnis != 0.
int table_entry_call_nz(int id, uint32_t callback, int size) {
    TableEntry e = {};
    e.w[0] = id;
    e.w[1] = static_cast<int>(callback);
    e.w[2] = 4;
    e.w[3] = size;
    return table_entry_set_537960(e) != 0;
}
}  // namespace

// C2M4: Meldung loggen, Callback 0x4c74a0 an das Objekt aus global_5b7ec4 (Nachricht 0x12b), dann an die Gruppe senden.
// Rückgabe wie EAX: Ergebnis von send_227_to_group_4c9c50.
// FUNCTION: STTA 0x4c7460
uint32_t __cdecl c2m4_find_special_units_4c7460(void* p) {
    bt_log(str_at(0x5733a8));
    input_dispatch(global_5b7ec4_get(), 0x12b, 0x4c74a0, reinterpret_cast<int>(p));
    return send_227_to_group_4c9c50(p);
}
RE_HOOK(0x4c7460, c2m4_find_special_units_4c7460, "56 68 a8 33 57 00 e8 95 a9 06 00");

// Wert in a[0x2e0 + i * 4] (falls != 0) als Nachricht 0x1c14 in die Warteschlange, Feld danach 0.
// FUNCTION: STTA 0x4c5210
void __cdecl message_queue_clear_slot_1c14_4c5210(void* a, int i) {
    const int v = at(a, 0x2e0 + i * 4);
    if (v) {
        message_queue_add_norc_5381f0(global_5b7ee4_get(), 0x1c14, v, 1);
        at(a, 0x2e0 + i * 4) = 0;
    }
}
RE_HOOK(0x4c5210, message_queue_clear_slot_1c14_4c5210, "56 8b 74 24 08 57 8b 7c 24 10");

// FUNCTION: STTA 0x4c2d50
int __cdecl table_entry_set_10_4c2d50() {
    return table_entry_call_nz(0x10, 0x4c2db0, 0x384);
}
RE_HOOK(0x4c2d50, table_entry_set_10_4c2d50, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x4c5290
int __cdecl table_entry_set_12_4c5290() {
    return table_entry_call_nz(0x12, 0x4c52f0, 0x630);
}
RE_HOOK(0x4c5290, table_entry_set_12_4c5290, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x4caa40
int __cdecl table_entry_set_0f_4caa40() {
    return table_entry_call_nz(0xf, 0x4caaa0, 0x480);
}
RE_HOOK(0x4caa40, table_entry_set_0f_4caa40, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x4cff50
int __cdecl table_entry_set_0e_4cff50() {
    return table_entry_call_nz(0xe, 0x4cffb0, 0x150);
}
RE_HOOK(0x4cff50, table_entry_set_0e_4cff50, "83 ec 34 56 57 83 ec 34 33 c0");

// Probe stoppen (Feld +0x11c, falls != -1), Nachricht 1713 mit global_5b82c8 und c, Bit 0 in *b setzen.
// Die Vergleiche von c mit 0x572308/0x572350/0x572380/0x5723d8 sind nie alle erfüllt, der Stopp läuft immer.
// Rückgabe wie EAX: der neue Wert von *b.
// FUNCTION: STTA 0x4c7800
uint32_t __cdecl sample_stop_send_1713_4c7800(int, void* b, int c) {
    if (at(b, 0x11c) != -1) {
        sample_stop_4f4c70(at(b, 0x11c));
        at(b, 0x11c) = -1;
    }
    send_1713_530c70(global_5b82c8_get(), c);
    const uint32_t f = at<uint32_t>(b, 0) | 1;
    at<uint32_t>(b, 0) = f;
    return f;
}
RE_HOOK(0x4c7800, sample_stop_send_1713_4c7800, "56 8b 74 24 0c 57 8b 7c 24 14");

// Sprite "AlphaSmoke2" laden (Aufruf des Slots +0x7c der Anzeige) und als Eintrag in die Liste 0x869d20 setzen,
// Ergebnis in p+0x1d0 ablegen. Rückgabe: der Eintrag.
// FUNCTION: STTA 0x4c4f70
void* __cdecl effect_alpha_smoke_create_4c4f70(void* p) {
    uint8_t* d = display_get();
    void* tab = at<void*>(at<void*>(d, 0x74), 8);
    int b[9] = {};
    b[1] = b[2] = b[3] = b[4] = b[5] = b[6] = 0x3e800000;
    reinterpret_cast<int(__cdecl*)(uint8_t*, const char*, int*, int)>(at<void*>(tab, 0x7c))(display_get(),
                                                                                            str_at(0x5722d8), b, 1);
    void* r = list_869d20_add_entry_539020(b[0], 0x666, &b[7], &b[5], &b[1], &b[3], 0x41800000);
    at<void*>(p, 0x1d0) = r;
    return r;
}
RE_HOOK(0x4c4f70, effect_alpha_smoke_create_4c4f70, "83 ec 24 56 e8 d7 d4 f3 ff");

// Staubeffekt (Nachricht 0x1c13, Kennung 0x2e2) an Position v (z + g_float_55c3ec), Tabelleneintrag 6 als Feld 16.
// Der Handle der Nachricht kommt in p[0x444 + n * 4], Zähler n in p+0x47c. v == 0: nichts.
// FUNCTION: STTA 0x4cf930
void __cdecl effect_dust_1c13_4cf930(void* p, const float* v) {
    if (!v) return;
    int s[29] = {};
    s[1] = at<int>(const_cast<float*>(v), 0);
    s[2] = at<int>(const_cast<float*>(v), 4);
    const float z = v[2] + g_float_55c3ec;
    memcpy(&s[3], &z, 4);
    s[13] = 0x40e00000;
    s[11] = 0x41666667;
    s[10] = 0x3dcccccd;
    s[14] = 0x3e99999a;
    s[12] = 0x3ecccccd;
    s[7] = 0;
    s[8] = 0;
    s[9] = 0x3f800000;
    s[16] = table_5bb148_int(6);
    s[17] = 0x10;
    s[18] = 0x41400000;
    s[19] = 0x40900000;
    s[25] = 0xc0800000;
    s[26] = 0x40800000;
    s[23] = 0x3ecccccd;
    s[27] = 0x3fb33333;
    s[0] = 0x2e2;
    const int h = input_dispatch(global_5b7ee4_get(), 0x1c13, reinterpret_cast<int>(s), 0);
    at(p, 0x444 + at(p, 0x47c) * 4) = h;
    at(p, 0x47c) = at(p, 0x47c) + 1;
}
RE_HOOK(0x4cf930, effect_dust_1c13_4cf930, "8b 44 24 08 83 ec 74 85 c0");

// Wie 0x4cf930, aber Feld 16 ist p+0x1d0 (muss != 0 sein), Handle nach p[0x278 + n * 4], Zähler p+0x2dc.
// FUNCTION: STTA 0x4c5010
void __cdecl effect_dust_1c13_4c5010(void* p, const float* v) {
    const int eff = at(p, 0x1d0);
    if (!eff || !v) return;
    int s[29] = {};
    s[16] = eff;
    s[1] = at<int>(const_cast<float*>(v), 0);
    s[2] = at<int>(const_cast<float*>(v), 4);
    const float z = v[2] + g_float_55c3ec;
    memcpy(&s[3], &z, 4);
    s[13] = 0x40e00000;
    s[11] = 0x41666667;
    s[10] = 0x3dcccccd;
    s[14] = 0x3e99999a;
    s[12] = 0x3ecccccd;
    s[7] = 0;
    s[8] = 0;
    s[9] = 0x3f800000;
    s[17] = 0x10;
    s[18] = 0x41400000;
    s[19] = 0x40900000;
    s[25] = 0xc0800000;
    s[26] = 0x40800000;
    s[23] = 0x3ecccccd;
    s[27] = 0x3fb33333;
    s[0] = 0x2e2;
    const int h = input_dispatch(global_5b7ee4_get(), 0x1c13, reinterpret_cast<int>(s), 0);
    at(p, 0x278 + at(p, 0x2dc) * 4) = h;
    at(p, 0x2dc) = at(p, 0x2dc) + 1;
}
RE_HOOK(0x4c5010, effect_dust_1c13_4c5010, "83 ec 74 56 8b 74 24 7c");

// C2M4: Wassereffekt (Nachricht 0x1c13, Kennung 0xf2) von Punkt a nach Punkt b. Ohne Tabelleneintrag 6: Logzeile.
// FUNCTION: STTA 0x4ca8f0
void __cdecl c2m4_create_water_4ca8f0(const float* a, const float* b) {
    if (!a || !b) return;
    int s[29] = {};
    s[16] = table_5bb148_int(6);
    if (!s[16]) {
        bt_log(str_at(0x573b44));
        return;
    }
    memcpy(&s[7], b, 12);
    memcpy(&s[1], a, 12);
    s[13] = 0x40c00000;
    s[11] = 0x41000000;
    s[10] = 0x3dcccccd;
    s[14] = 0x3e99999a;
    s[12] = 0x3ecccccd;
    s[17] = 0xe;
    s[18] = 0x41400000;
    s[19] = 0x40200000;
    s[25] = 0xc0800000;
    s[26] = 0x40800000;
    s[23] = 0x3f800000;
    s[27] = 0x3f4ccccd;
    s[0] = 0xf2;
    input_dispatch(global_5b7ee4_get(), 0x1c13, reinterpret_cast<int>(s), 0);
}
RE_HOOK(0x4ca8f0, c2m4_create_water_4ca8f0, "83 ec 74 53 8b 5c 24 7c 85 db 56");

// C2M4: Rauch an Position v (Logzeile mit den drei Koordinaten), Effekt 0x2e2 über Nachricht 0x1c13, Handle in p+0x624.
// FUNCTION: STTA 0x4ca330
void __cdecl c2m4_smoke_create_4ca330(void* p, const float* v) {
    const int tab = table_5bb148_int(6);
    if (!tab || !v) return;
    bt_log(str_at(0x573ab8), static_cast<double>(v[0]), static_cast<double>(v[1]), static_cast<double>(v[2]));
    int s[29] = {};
    memcpy(&s[1], v, 12);
    s[13] = 0x3fc00000;
    s[11] = 0x40accccd;
    s[10] = 0x3dcccccd;
    s[14] = 0x3e99999a;
    s[12] = 0x3ecccccd;
    s[7] = 0;
    s[8] = 0;
    s[9] = 0x3f800000;
    s[16] = tab;
    s[17] = 0x10;
    s[18] = 0x41c80000;
    s[19] = 0x3fc00000;
    s[25] = 0xc0800000;
    s[26] = 0x40800000;
    s[23] = 0x3f800000;
    s[27] = 0x3f4ccccd;
    s[0] = 0x2e2;
    at(p, 0x624) = input_dispatch(global_5b7ee4_get(), 0x1c13, reinterpret_cast<int>(s), 0);
}
RE_HOOK(0x4ca330, c2m4_smoke_create_4ca330, "83 ec 74 56 57 6a 06 e8 b4 48 03 00");

// ---- Paket w10_5
namespace {
auto* const unit_send_263_clear_flags_4f3a40 = re::orig<int __cdecl(int)>(0x4f3a40);
auto* const foreach_result_488110 = re::orig<uint8_t* __cdecl(void*, const void*)>(0x488110);
auto* const set_flag_bit31_4884e0 = re::orig<void* __cdecl(void*, int)>(0x4884e0);
auto* const global_5b7f14_get = re::orig<uint8_t* __cdecl()>(0x4f0080);
auto* const obj_nearest_by_name8_54ad00 = re::orig<int __cdecl(void*, const char*, const float*, void**)>(0x54ad00);
auto* const list_foreach_named_488170 = re::orig<int __cdecl(void*, const char*, void*, int)>(0x488170);
auto* const tree_find_by_key_field_ec_54a410 = re::orig<uint8_t* __cdecl(void*, const void*)>(0x54a410);
auto* const list_entry_add_4f9b40 = re::orig<int __cdecl(void*, int, int, uint32_t, uint32_t, int)>(0x4f9b40);
auto* const table_add_entry_4f2a80 = re::orig<int __cdecl(int, int, int)>(0x4f2a80);
auto* const send_127_49ad10 = re::orig<int __cdecl(int, int, int, int, int)>(0x49ad10);
auto* const va_format = re::orig<const char* __cdecl(const char*, ...)>(0x533ff0);
auto* const dispatch_113_49ade0 = re::orig<uint8_t* __cdecl(void*, int)>(0x49ade0);
const float& g_float_55c340 = re::global<const float>(0x55c340);

// Objekt zu name im Baum von global_5b7f14 suchen (Position 1,1,1) und Bit 4 in +0x20 seines Feldes +8 setzen
// bzw. löschen.
void nearest_flag4(const char* name, bool set) {
    struct {
        void* out;
        float pos[3];
    } l = {nullptr, {1.0f, 1.0f, 1.0f}};
    if (obj_nearest_by_name8_54ad00(global_5b7f14_get(), name, l.pos, &l.out) && l.out) {
        uint32_t& f = at<uint32_t>(at<void*>(l.out, 8), 0x20);
        if (set)
            f |= 4;
        else
            f &= 0xfffffffb;
    }
}

// C2M4: Farm-Schalter (Bit 0x2000000 in +0xc des Objekts zu Name tab[idx]) mit Logzeile. Rückgabe wie EAX: das Objekt.
void* farm_toggle(int idx, int flag, uint32_t fmt, uint32_t tab) {
    bt_log(str_at(fmt), idx + 1, str_at(flag ? 0x570324 : 0x570318));
    uint8_t* o = foreach_result_488110(g_node_5d20fc, ptr_of(at<int>(ptr_of(tab), idx * 4)));
    if (o) {
        uint32_t& f = at<uint32_t>(o, 0xc);
        if (flag == 1)
            f |= 0x2000000;
        else
            f &= 0xfdffffff;
    }
    return o;
}

// x87: Schwelle = (float)((f * K)^2) mit f = Feld +0x1c von node und K = Konstante 0x55c354 (ein Rundungsschritt).
float range_sq_thr(const void* node) {
    float thr;
    __asm {
        mov eax, node
        fld dword ptr [eax + 0x1c]
        fmul dword ptr ds:[0x55c354]
        fld st(0)
        fmul st(0), st(1)
        fstp thr
        fstp st(0)
    }
    return thr;
}

// vec3_dist_sq_53c960(a, b) <= thr (FCOMP + TEST AH,0x41: NaN zählt als wahr).
bool dist_sq_le(const float* a, const float* b, float thr) {
    int r;
    __asm {
        push b
        push a
        mov eax, 0x53c960
        call eax
        add esp, 8
        fcomp thr
        fnstsw ax
        test ah, 0x41
        setnz al
        movzx eax, al
        mov r, eax
    }
    return r != 0;
}
}  // namespace

// C2M4: ruft c2m4_create_water_4ca8f0 für die 9 Einträge ab 0x572580 (Schritt 0xc) mit dem Ziel 0x572570.
// FUNCTION: STTA 0x4ca8c0
void __cdecl c2m4_create_water_all_4ca8c0() {
    for (uint32_t e = 0x572580; e < 0x5725ec; e += 0xc)
        c2m4_create_water_4ca8f0(reinterpret_cast<const float*>(e), reinterpret_cast<const float*>(0x572570));
}
RE_HOOK(0x4ca8c0, c2m4_create_water_all_4ca8c0, "56 be 80 25 57 00 68 70 25 57 00 56");

// Zustand +0x100 = 2, Bit 15 in +0x2e8 löschen und dann 0x263 an +0x124 senden. Rückgabe wie EAX.
// FUNCTION: STTA 0x4c2d20
int __cdecl set_state_2_clear_flag_4c2d20(int, void* p) {
    const int f = at(p, 0x2e8);
    at(p, 0x100) = 2;
    if (f & 0x8000) {
        at(p, 0x2e8) = f & ~0x8000;
        return unit_send_263_clear_flags_4f3a40(at(p, 0x124));
    }
    return f;
}
RE_HOOK(0x4c2d20, set_state_2_clear_flag_4c2d20, "8b 4c 24 08 8b 81 e8 02 00 00");

// Wie 0x4c2d20 mit Zustand +0x14c, Bit 7 in +0x1b4, Senden an +0x150; zusätzlich +8 = 0. Rückgabe wie EAX.
// FUNCTION: STTA 0x4c5250
int __cdecl set_state_2_clear_flag_4c5250(int, void* p) {
    const int f = at(p, 0x1b4);
    at(p, 0x14c) = 2;
    at(p, 8) = 0;
    if (f & 0x80) {
        at(p, 0x1b4) = f & ~0x80;
        return unit_send_263_clear_flags_4f3a40(at(p, 0x150));
    }
    return reinterpret_cast<int>(p);
}
RE_HOOK(0x4c5250, set_state_2_clear_flag_4c5250, "8b 44 24 08 8b 88 b4 01 00 00");

// Objekt zu name suchen, die anderen Einträge mit Callback 0x4d4c10 bearbeiten und Bit 31 setzen. Rückgabe 1.
// FUNCTION: STTA 0x4cf470
int __cdecl node_flag31_set_by_name_4cf470(const void* name) {
    uint8_t* o = foreach_result_488110(g_node_5d20fc, name);
    if (o) {
        list_foreach_others_48d950(g_node_5d20fc, o, ptr_of(0x4d4c10), 0);
        set_flag_bit31_4884e0(o, 1);
    }
    return 1;
}
RE_HOOK(0x4cf470, node_flag31_set_by_name_4cf470, "8b 44 24 04 8b 0d fc 20 5d 00 56 50");

// Wie 0x4cf470 mit Callback 0x4d4c70 und Bit 31 löschen. Rückgabe 1.
// FUNCTION: STTA 0x4cf4c0
int __cdecl node_flag31_clear_by_name_4cf4c0(const void* name) {
    uint8_t* o = foreach_result_488110(g_node_5d20fc, name);
    if (o) {
        list_foreach_others_48d950(g_node_5d20fc, o, ptr_of(0x4d4c70), 0);
        set_flag_bit31_4884e0(o, 0);
    }
    return 1;
}
RE_HOOK(0x4cf4c0, node_flag31_clear_by_name_4cf4c0, "8b 44 24 04 8b 0d fc 20 5d 00 56 50");

// C2M4 "Set HeliPad ability": für die 6 Namen ab 0x572490 Callback 0x4c79c0 mit Argument 4 über die anderen Einträge.
// FUNCTION: STTA 0x4c7a00
void __cdecl c2m4_set_heli_pad_ability_4c7a00() {
    volatile int arg = 4;
    bt_log(str_at(0x5734bc));
    for (uint32_t t = 0x572490; t < 0x5724a8; t += 4) {
        uint8_t* o = foreach_result_488110(g_node_5d20fc, ptr_of(at<int>(ptr_of(t), 0)));
        if (o) list_foreach_others_48d950(g_node_5d20fc, o, ptr_of(0x4c79c0), reinterpret_cast<int>(&arg));
    }
}
RE_HOOK(0x4c7a00, c2m4_set_heli_pad_ability_4c7a00, "51 56 68 bc 34 57 00");

// C2M2: Bit 4 (+0x20 im Feld +8) der 44 Objekte mit den Namen ab 0x573e74 setzen.
// FUNCTION: STTA 0x4cfa30
void __cdecl c2m2_base_d_flag4_set_4cfa30() {
    for (uint32_t t = 0x573e74; t < 0x573f24; t += 4) nearest_flag4(str_at(at<uint32_t>(ptr_of(t), 0)), true);
}
RE_HOOK(0x4cfa30, c2m2_base_d_flag4_set_4cfa30, "83 ec 10 56 c7 44 24 08 00 00 80 3f");

// Zwei Namenslisten: je Index Bit 4 beim Objekt der ersten Liste setzen, beim Objekt der zweiten löschen.
// FUNCTION: STTA 0x4cfa90
void __cdecl c2m2_base_flag4_toggle_4cfa90() {
    for (uint32_t o = 0; o < 0xc; o += 4) {
        nearest_flag4(str_at(at<uint32_t>(ptr_of(0x573dc4 + o), 0)), true);
        nearest_flag4(str_at(at<uint32_t>(ptr_of(0x573e74 + o), 0)), false);
    }
}
RE_HOOK(0x4cfa90, c2m2_base_flag4_toggle_4cfa90, "83 ec 10 56 c7 44 24 08 00 00 80 3f");

// FUNCTION: STTA 0x4cfb20
void __cdecl c2m2_corridor18_flag4_toggle_4cfb20() {
    for (uint32_t o = 0; o < 0x38; o += 4) {
        nearest_flag4(str_at(at<uint32_t>(ptr_of(0x573dd0 + o), 0)), true);
        nearest_flag4(str_at(at<uint32_t>(ptr_of(0x573e80 + o), 0)), false);
    }
}
RE_HOOK(0x4cfb20, c2m2_corridor18_flag4_toggle_4cfb20, "83 ec 10 56 c7 44 24 08 00 00 80 3f");

// FUNCTION: STTA 0x4cfbb0
void __cdecl c2m2_corridor12_flag4_toggle_4cfbb0() {
    for (uint32_t o = 0; o < 0x24; o += 4) {
        nearest_flag4(str_at(at<uint32_t>(ptr_of(0x573e08 + o), 0)), true);
        nearest_flag4(str_at(at<uint32_t>(ptr_of(0x573eb8 + o), 0)), false);
    }
}
RE_HOOK(0x4cfbb0, c2m2_corridor12_flag4_toggle_4cfbb0, "83 ec 10 56 c7 44 24 08 00 00 80 3f");

// FUNCTION: STTA 0x4cfc40
void __cdecl c2m2_corridor01_flag4_toggle_4cfc40() {
    for (uint32_t o = 0; o < 0x48; o += 4) {
        nearest_flag4(str_at(at<uint32_t>(ptr_of(0x573e2c + o), 0)), true);
        nearest_flag4(str_at(at<uint32_t>(ptr_of(0x573edc + o), 0)), false);
    }
}
RE_HOOK(0x4cfc40, c2m2_corridor01_flag4_toggle_4cfc40, "83 ec 10 56 c7 44 24 08 00 00 80 3f");

// C2M2: Einträge "inFEN" mit Callback 0x4c4f50, die anderen zu +0x1bc mit 0x4d4c70, Sample +0x1b8 stoppen, dann Bit 4
// beim Objekt "c2m2Laser01" setzen. Rückgabe wie EAX: das Objekt oder 0.
// FUNCTION: STTA 0x4c4ee0
void* __cdecl c2m2_laser01_flag4_4c4ee0(void* p) {
    list_foreach_named_488170(g_node_5d20fc, str_at(0x5722d0), ptr_of(0x4c4f50), reinterpret_cast<int>(p));
    list_foreach_others_48d950(g_node_5d20fc, ptr_of(at(p, 0x1bc)), ptr_of(0x4d4c70), 0);
    sample_stop_4f4c70(at(p, 0x1b8));
    uint8_t* o = tree_find_by_key_field_ec_54a410(global_5b7f14_get(), str_at(0x5722c4));
    if (o) at<uint32_t>(o, 0x20) |= 4;
    return o;
}
RE_HOOK(0x4c4ee0, c2m2_laser01_flag4_4c4ee0, "a1 fc 20 5d 00 56 8b 74 24 08 56");

// C2M4 Farm-Trigger an/aus (Index, Flag).
// FUNCTION: STTA 0x4c8930
void* __cdecl c2m4_farm_trigger_toggle_4c8930(int idx, int flag) {
    return farm_toggle(idx, flag, 0x5737b0, 0x572460);
}
RE_HOOK(0x4c8930, c2m4_farm_trigger_toggle_4c8930, "57 8b 7c 24 0c 85 ff b8 24 03 57 00");

// C2M4 Farm-Beacon an/aus (Index, Flag).
// FUNCTION: STTA 0x4c89a0
void* __cdecl c2m4_farm_beacon_toggle_4c89a0(int idx, int flag) {
    return farm_toggle(idx, flag, 0x5737cc, 0x572478);
}
RE_HOOK(0x4c89a0, c2m4_farm_beacon_toggle_4c89a0, "57 8b 7c 24 0c 85 ff b8 24 03 57 00");

// C2M4 Farm-Landezone an/aus (Index, Flag).
// FUNCTION: STTA 0x4c8a10
void* __cdecl c2m4_farm_landing_zone_toggle_4c8a10(int idx, int flag) {
    return farm_toggle(idx, flag, 0x5737e8, 0x572490);
}
RE_HOOK(0x4c8a10, c2m4_farm_landing_zone_toggle_4c8a10, "57 8b 7c 24 0c 85 ff b8 24 03 57 00");

// Setzt +0x100, +0x104, +0x108 auf -1 und trägt je einen Listeneintrag für drei benannte Objekte ein (Ergebnis in
// +0x104, +0x108, +0x100). Rückgabe wie EAX: das letzte Ergebnis.
// FUNCTION: STTA 0x4c7750
int __cdecl c2m4_list_entries_add_4c7750(void* p) {
    at(p, 0x100) = -1;
    at(p, 0x104) = -1;
    at(p, 0x108) = -1;
    uint8_t* o = foreach_result_488110(g_node_5d20fc, ptr_of(0x56dd80));
    at(p, 0x104) = list_entry_add_4f9b40(o + 0x10, 0, 0x12, 0x400, 0xffff0000, 0);
    o = foreach_result_488110(g_node_5d20fc, ptr_of(0x56fc4c));
    at(p, 0x108) = list_entry_add_4f9b40(o + 0x10, 0, 0xf, 0x400, 0xffffa800, 0);
    o = foreach_result_488110(g_node_5d20fc, ptr_of(at<int>(ptr_of(0x572480), 0)));
    const int r = list_entry_add_4f9b40(o + 0x10, 0, 0xf, 0x400, 0xffffa800, 0);
    at(p, 0x100) = r;
    return r;
}
RE_HOOK(0x4c7750, c2m4_list_entries_add_4c7750, "56 8b 74 24 08 57 83 c8 ff");

// Gibt die Einheiten aus +0x120 und (wenn Bit 9 in +0 nicht gesetzt und keine 0x74/0x75-Einheit zählt) +0x14c frei,
// sofern Nachricht 0x21c an sie 1 ergibt; kopiert danach +0xcc nach +0xc4 und +0xd4 nach +0xd0. Rückgabe wie EAX:
// +0xcc.
// FUNCTION: STTA 0x4ca660
int __cdecl send_21c_release_units_4ca660(int, void* p) {
    void* o = send_11a_49ad60(at(p, 0x120));
    if (o && input_dispatch(at(o, 0xcc), 0x21c, 0, 0) == 1) unit_send_263_clear_flags_4f3a40(at(p, 0x120));
    if (!(at<uint32_t>(p, 0) & 0x200) && count_units_74_75_no_21c_4c9950() == 0) {
        o = send_11a_49ad60(at(p, 0x14c));
        if (o && input_dispatch(at(o, 0xcc), 0x21c, 0, 0) == 1) {
            unit_send_263_clear_flags_4f3a40(at(p, 0x14c));
            at(p, 0x14c) = 0;
        }
    }
    const int a = at(p, 0xcc);
    const int b = at(p, 0xd4);
    at(p, 0xc4) = a;
    at(p, 0xd0) = b;
    return a;
}
RE_HOOK(0x4ca660, send_21c_release_units_4ca660, "56 8b 74 24 0c 8b 86 20 01 00 00 50");

// C2M4 "Set retrieval zones": Objekte "RDoor" und "MDoor" suchen, jeweils per Callback 0x4b8230 den Knoten holen
// (+0x628 bzw. +0x62c), in die Tabelle eintragen; Position von RDoor nach +0xb4..+0xbc. Rückgabe: Ergebnis des
// letzten Tabelleneintrags.
// FUNCTION: STTA 0x4c78c0
int __cdecl c2m4_set_retrieval_zones_4c78c0(void* p) {
    volatile int node = 0;
    bt_log(str_at(0x573478));
    uint8_t* o = foreach_result_488110(g_node_5d20fc, ptr_of(0x56ef7c));
    list_foreach_others_48d950(g_node_5d20fc, o, ptr_of(0x4b8230), reinterpret_cast<int>(&node));
    int n = node;
    at(p, 0x628) = n;
    table_add_entry_4f2a80(n, 1, 0);
    n = node;
    at<float>(p, 0xb4) = at<float>(ptr_of(n), 0x10);
    at<float>(p, 0xb8) = at<float>(ptr_of(n), 0x14);
    at<float>(p, 0xbc) = at<float>(ptr_of(n), 0x18);
    o = foreach_result_488110(g_node_5d20fc, ptr_of(0x573470));
    node = 0;
    list_foreach_others_48d950(g_node_5d20fc, o, ptr_of(0x4b8230), reinterpret_cast<int>(&node));
    n = node;
    at(p, 0x62c) = n;
    return table_add_entry_4f2a80(n, 0, 0);
}
RE_HOOK(0x4c78c0, c2m4_set_retrieval_zones_4c78c0, "51 56 68 78 34 57 00");

// C2M4: sucht in Eintrag k (Größe 0xac ab +0x15c, Bit 0 gesetzt) die erste noch nicht markierte Einheit (Ids ab +0x1c,
// Anzahl +0x30, Maske +0x7c), deren Abstand² zum Farm-Objekt (Namen ab 0x572460) <= (Radiusfeld * K)² ist. Markiert sie
// und gibt ihre Id zurück, sonst 0.
// FUNCTION: STTA 0x4c9e60
int __cdecl c2m4_farm_find_unit_in_range_4c9e60(void* p, int k) {
    uint8_t* const e = static_cast<uint8_t*>(p) + 0x15c + k * 0xac;
    if (!(at<uint8_t>(e, 0) & 1)) return 0;
    uint8_t* const n = foreach_result_488110(g_node_5d20fc, ptr_of(at<int>(ptr_of(0x572460), k * 4)));
    if (!n) return 0;
    const float thr = range_sq_thr(n);
    if (at<uint32_t>(e, 0x30) == 0) return 0;
    uint32_t i = 0;
    do {
        const int id = at(e, 0x1c + i * 4);
        if (id && !(at<uint32_t>(e, 0x7c) & (1u << (i & 31)))) {
            uint8_t* const o = static_cast<uint8_t*>(send_11a_49ad60(id));
            if (o &&
                dist_sq_le(reinterpret_cast<const float*>(o + 0x20), reinterpret_cast<const float*>(n + 0x10), thr)) {
                at<uint32_t>(e, 0x7c) |= 1u << (i & 31);
                return at(e, 0x1c + i * 4);
            }
        }
        ++i;
    } while (i < at<uint32_t>(e, 0x30));
    return 0;
}
RE_HOOK(0x4c9e60, c2m4_farm_find_unit_in_range_4c9e60, "8b 4c 24 08 53 55 56");

// Computer-Einrichtung: Schlüssel (5 Byte, je nach Wert +0x1f4 aus 0x5746e4/0x574710/0x574718) suchen, +0x2cc/+0x2c8/
// +0x24/+0x18 setzen, Nachricht 0x124 "Computer" und send_127, danach 0x342 an die Objekte +0x298 und +0x29c.
// Rückgabe wie EAX.
// FUNCTION: STTA 0x4ceb50
int __cdecl c2_computer_setup_4ceb50(void* p) {
    uint8_t key[8] = {};
    const int16_t m = at<int16_t>(p, 0x1f4);
    if (m == 0) {
        memcpy(key, ptr_of(0x5746e4), 4);
        key[4] = at<uint8_t>(ptr_of(0x5746e8), 0);
    }
    if (m == 1) {
        memcpy(key, ptr_of(0x574710), 4);
        key[4] = at<uint8_t>(ptr_of(0x574714), 0);
    }
    if (m == 2) {
        memcpy(key, ptr_of(0x574718), 4);
        key[4] = at<uint8_t>(ptr_of(0x57471c), 0);
    }
    at(p, 0x2cc) = reinterpret_cast<int>(foreach_result_488110(g_node_5d20fc, key));
    at(p, 0x2c8) = 1;
    at(p, 0x24) = 5;
    at(p, 0x18) = 0;
    const int d = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);
    send_127_49ad10(0x1a, at(ptr_of(d), 8), 0x317, at(p, 0x2cc), 0);
    int r = at(p, 0x298);
    if (r) r = input_dispatch(at(ptr_of(r), 0xcc), 0x342, 0, 0);
    const int q = at(p, 0x29c);
    if (q) r = input_dispatch(at(ptr_of(q), 0xcc), 0x342, 0, 0);
    return r;
}
RE_HOOK(0x4ceb50, c2_computer_setup_4ceb50, "81 ec 00 01 00 00 56");

// C2M2: legt vier Objekte (Nachricht 0x72 an send_11b-Knoten, Position aus +0x30c plus 0/3/6/9) an, löscht Bits
// 0x10e00000 in +0x18 und merkt die Ids ab +0x1c0; setzt dann Bit 4 bei den Objekten "c2m2Nuked01".."c2m2Nuked08".
// Rückgabe wie EAX: das zuletzt gefundene Objekt oder 0.
// FUNCTION: STTA 0x4c4d50
void* __cdecl c2m2_nuked_setup_4c4d50(void* p) {
    uint8_t* const q = send_11b_49adc0();
    const float* const pa = reinterpret_cast<const float*>(static_cast<uint8_t*>(p) + 0x30c);
    uint32_t* pb = reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(p) + 0x1c0);
    for (int i = 0; i < 12; i += 3) {
        uint32_t s[16] = {};
        s[0] = 0x72;
        s[1] = at<uint32_t>(q, 8);
        s[8] = reinterpret_cast<uint32_t>(q + 0xc);
        s[10] = 1;
        s[12] = 0x3f800000;
        float x = pa[1];
        int j = i;
        if (i > 9) {
            x += g_float_55c340;
            j = i - 12;
        }
        const float z = static_cast<float>(j) + pa[0];
        memcpy(&s[2], &z, 4);
        memcpy(&s[3], &x, 4);
        memcpy(&s[4], pa + 2, 4);
        uint8_t* const r = dispatch_113_49ade0(s, 0);
        if (r) {
            at<uint32_t>(r, 0x18) &= 0xef1fffff;
            *pb = at<uint32_t>(r, 0x10);
        }
        ++pb;
    }
    uint8_t* r = nullptr;
    for (int n = 1; n <= 8; ++n) {
        r = tree_find_by_key_field_ec_54a410(global_5b7f14_get(), va_format(str_at(0x5718b4), str_at(0x572158), n));
        if (r) at<uint32_t>(r, 0x20) |= 4;
    }
    return r;
}
RE_HOOK(0x4c4d50, c2m2_nuked_setup_4c4d50, "83 ec 48 53 55 56 57");

// Drei Objekte (Nachricht 0x41 an send_11b-Knoten) an festen Positionen anlegen, Bit 0x400000 in +0x18 löschen
// und die Ids nach +0x204, +0x208, +0x20c schreiben (0 ohne Objekt). Rückgabe wie EAX: das dritte Objekt.
// FUNCTION: STTA 0x4cdb80
uint8_t* __cdecl spawn_three_units_4cdb80(void* p) {
    uint32_t s[16] = {};
    uint8_t* const q = send_11b_49adc0();
    static const uint32_t pos[3][3] = {{0x44226000, 0x44569333, 0x41a26666},
                                       {0x43ae6666, 0x44627333, 0x41a8cccd},
                                       {0x435b8000, 0x44725333, 0x41980000}};
    uint8_t* r = nullptr;
    for (int k = 0; k < 3; ++k) {
        s[2] = pos[k][0];
        s[3] = pos[k][1];
        s[4] = pos[k][2];
        s[9] = 0;
        s[1] = at<uint32_t>(q, 8);
        s[10] = 1;
        s[8] = 0;
        s[0] = 0x41;
        s[14] = 1;
        s[15] = 0;
        r = dispatch_113_49ade0(s, 0);
        at<uint32_t>(r, 0x18) &= 0xffbfffff;
        at(p, 0x204 + k * 4) = r ? at<int>(r, 0x10) : 0;
    }
    return r;
}
RE_HOOK(0x4cdb80, spawn_three_units_4cdb80, "83 ec 40 53 55 56 57 b9 10 00 00 00");

// ---- Welle 11, Paket 1 (Funktionen bis 600 Byte, Bereich 0x4c) ---------------------------------------------------
namespace {
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const quat_spin_4f1e30 = re::orig<void __cdecl(uint8_t*, float)>(0x4f1e30);
const float& const_55c55c = re::global<const float>(0x55c55c);
const float& const_55c660 = re::global<const float>(0x55c660);
const float& g_float_55c3f4 = re::global<const float>(0x55c3f4);
}  // namespace

// Gibt die sechs Objektzeiger ab +0x338 frei und nullt sie. Rückgabe wie EAX (Ergebnis des letzten Aufrufs, sonst 0).
// FUNCTION: STTA 0x4c4c00
int __cdecl spw_slots6_free_4c4c00(uint8_t* p) {
    int r = 0;
    for (int i = 0; i < 6; ++i) {
        void*& slot = at<void*>(p, 0x338 + i * 4);
        r = 0;
        if (slot) {
            r = spw_object_free_53f970(slot);
            slot = nullptr;
        }
    }
    return r;
}
RE_HOOK(0x4c4c00, spw_slots6_free_4c4c00, "8b 44 24 04 56 57 bf 06 00 00 00");

// Schritt eines Objekts mit Überblendwert +0x5d4 (0..1): Quaternion drehen; beim ersten Aufruf Flags setzen und die
// Felder +0x128..+0x134 des Objekts +0x5d0 nullen, danach Werte aus +0xdc (+0x138..) mal Überblendwert eintragen,
// Überblendwert um Frame-Zeit mal Konstante erhöhen (bei > Grenze auf 1.0 und Flag 4), ab der Schwelle Flag 2 und
// c2m4_create_water_all, zuletzt scrollen. Rückgabe im Original unbestimmt (kein Aufrufer), hier void.
// FUNCTION: STTA 0x4c9ae0
void __cdecl spw_types_blend_step_4c9ae0(uint8_t* p) {
    quat_spin_4f1e30(p + 0x564, 0.25f);
    uint8_t* obj = at<uint8_t*>(p, 0x5d0);
    if (!obj) return;
    uint32_t flags = at<uint32_t>(p, 4);
    if (!(flags & 1)) {
        at<uint32_t>(p, 4) = flags | 1;
        at<uint32_t>(obj, 0xc) &= 0xffffffbf;
        at<uint32_t>(obj, 0xc) |= 0x2000000;
        at<uint32_t>(obj, 0x128) = 0;
        at<uint32_t>(obj, 0x12c) = 0;
        at<uint32_t>(obj, 0x130) = 0;
        at<uint32_t>(obj, 0x134) = 0;
        return;
    }
    if (!(flags & 4)) {
        const float t = at<float>(p, 0x5d4);
        at<float>(obj, 0x128) = at<float>(at<uint8_t*>(obj, 0xdc), 0x138) * t;
        at<float>(obj, 0x12c) = at<float>(at<uint8_t*>(obj, 0xdc), 0x13c) * t;
        at<float>(obj, 0x130) = at<float>(at<uint8_t*>(obj, 0xdc), 0x140) * t;
        at<float>(obj, 0x134) = at<float>(at<uint8_t*>(obj, 0xdc), 0x144) * t;
        const double v = static_cast<double>(frame_seconds_get()) * static_cast<double>(const_55c55c) + t;
        at<float>(p, 0x5d4) = static_cast<float>(v);
        if (v > static_cast<double>(const_55c660)) {  // NaN: nicht
            at<float>(p, 0x5d4) = 1.0f;
            at<uint32_t>(p, 4) |= 4;
        }
        uint32_t f = at<uint32_t>(p, 4);
        if (!(f & 2) && at<float>(p, 0x5d4) > g_float_55c3f4) {
            at<uint32_t>(p, 4) = f | 2;
            c2m4_create_water_all_4ca8c0();
        }
    }
    const uint32_t k = 0x3e9eb852;
    float scale;
    memcpy(&scale, &k, 4);
    spw_types_scroll_field20_4ca820(static_cast<int>(reinterpret_cast<uintptr_t>(p)), at<uint8_t*>(p, 0x5d0), scale);
}
RE_HOOK(0x4c9ae0, spw_types_blend_step_4c9ae0, "56 8b 74 24 08 68 00 00 80 3e");

// ---- Paket w13_6
namespace {
auto* const global_5b7ff4_get = re::orig<int __cdecl()>(0x4f0370);
auto* const grid_visit_cells_4a6e40 =
    re::orig<int __cdecl(void*, void*, int, int, const void*, float, uint32_t, uint32_t)>(0x4a6e40);
auto* const table_instance_new_1f_51ba50 = re::orig<uint8_t* __cdecl(int, const int*, int)>(0x51ba50);
auto* const obj_inner_set_1c_51cb70 = re::orig<int __cdecl(void*, const int*)>(0x51cb70);
auto* const list_delete_by_key_4f9c20 = re::orig<int __cdecl(int)>(0x4f9c20);
auto* const world_icon_add_4948e0 = re::orig<int __cdecl(uint32_t, const int*, const int*, const int*, int)>(0x4948e0);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const target_in_range_4f16d0 = re::orig<int __cdecl(int, int, const float*, float)>(0x4f16d0);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
const float& g_float_one = re::global<const float>(0x55c30c);
const float& g_float_55c354 = re::global<const float>(0x55c354);
const float& g_float_55c4ac = re::global<const float>(0x55c4ac);

inline int i32_of(const void* p) {
    return static_cast<int>(reinterpret_cast<uintptr_t>(p));
}

// Boot aus Tabelle anlegen: Name, Position (3 Ints ab Feld pos_off) von p, Tabellenfeld tab_off; Instanz nach out_off.
// Gibt das Ergebnis von obj_inner_set zurück.
int make_boat(void* p, uint32_t name, int pos_off, int tab_off, int out_off) {
    int st[5] = {static_cast<int>(name), at(p, pos_off), at(p, pos_off + 4), at(p, pos_off + 8), 0};
    uint8_t* r = table_instance_new_1f_51ba50(at(p, tab_off), st, 0);
    at<uint8_t*>(p, out_off) = r;
    return obj_inner_set_1c_51cb70(r, &st[1]);
}

// Gemeinsamer Teil von 0x4c8790 und 0x4c8820: Objekt C2M4Ship01 an HPad idx anlegen.
int farm_ship_create(uint8_t* a, int idx, int tab_in, int tab_out) {
    uint8_t* n = foreach_result_488110(g_node_5d20fc, reinterpret_cast<const void* const*>(0x572490)[idx]);
    uint8_t* pos = n + 0x10;
    int st[5];
    st[4] = reinterpret_cast<const int*>(0x572538)[idx];
    st[1] = at(pos, 0);
    st[0] = reinterpret_cast<const int*>(0x5724a8)[idx];
    st[2] = at(pos, 4);
    st[3] = at(pos, 8);
    uint8_t* r = table_instance_new_1f_51ba50(at(a, tab_in + idx * 4), st, 0);
    at<uint8_t*>(a, tab_out + idx * 4) = r;
    return obj_inner_set_1c_51cb70(r, reinterpret_cast<const int*>(pos));
}
}  // namespace

// Gitterbesuch (Radius 150, Maske 0x400000, Skip 0xc8) um das Objekt a mit Rückruf 0x4cfd00.
// FUNCTION: STTA 0x4cfcd0
int __cdecl grid_visit_radius150_4cfcd0(void* a) {
    const int g = global_5b7ff4_get();
    return grid_visit_cells_4a6e40(reinterpret_cast<void*>(0x4cfd00), a, g, 0, a, 150.0f, 0x400000, 0xc8);
}
RE_HOOK(0x4cfcd0, grid_visit_radius150_4cfcd0, "56 8b 74 24 08 68 c8 00 00 00");

// Gitterbesuch (Radius 300, Maske 0x20000, Skip 0x100c8) um das Objekt a mit Rückruf 0x4cfe90.
// FUNCTION: STTA 0x4cfe60
int __cdecl grid_visit_radius300_4cfe60(void* a) {
    const int g = global_5b7ff4_get();
    return grid_visit_cells_4a6e40(reinterpret_cast<void*>(0x4cfe90), a, g, 0, a, 300.0f, 0x20000, 0x100c8);
}
RE_HOOK(0x4cfe60, grid_visit_radius300_4cfe60, "56 8b 74 24 08 68 c8 00 01 00");

// Legt "OilWorkersBoat" (Name 0x5722b4) an der Position ab +0x300 an (Tabellenfeld +0x114), Instanz nach +0x130.
// Rückgabe wie EAX: z-Komponente der Position (Ergebnis von obj_inner_set).
// FUNCTION: STTA 0x4c4c30
int __cdecl oilworkers_boat_create_114_4c4c30(void* p) {
    return make_boat(p, 0x5722b4, 0x300, 0x114, 0x130);
}
RE_HOOK(0x4c4c30, oilworkers_boat_create_114_4c4c30, "83 ec 14 56 8b 74 24 1c 6a 00");

// Wie 0x4c4c30 mit Tabellenfeld +0x118, Instanz nach +0x134.
// FUNCTION: STTA 0x4c4c90
int __cdecl oilworkers_boat_create_118_4c4c90(void* p) {
    return make_boat(p, 0x5722b4, 0x300, 0x118, 0x134);
}
RE_HOOK(0x4c4c90, oilworkers_boat_create_118_4c4c90, "83 ec 14 56 8b 74 24 1c 6a 00");

// Legt "ScientistsBoat" (Name 0x571bec) an der Position ab +0x2f8 an (Tabellenfeld +0x4c), Instanz nach +0x94,
// danach list_delete_by_key mit Feld +0x384. Rückgabe wie EAX (Rest von list_delete_by_key).
// FUNCTION: STTA 0x4c2bc0
int __cdecl scientists_boat_create_4c2bc0(void* p) {
    make_boat(p, 0x571bec, 0x2f8, 0x4c, 0x94);
    return list_delete_by_key_4f9c20(at(p, 0x384));
}
RE_HOOK(0x4c2bc0, scientists_boat_create_4c2bc0, "83 ec 14 56 8b 74 24 1c 6a 00");

// C2M4: Logzeile "Play_SSFarmIn", legt das Schiff an HPad idx an (Tabellenfeld +0x3c, Instanz nach +0x54).
// Rückgabe wie EAX: Ergebnis von obj_inner_set.
// FUNCTION: STTA 0x4c8790
int __cdecl c2m4_farm_ship_arrive_4c8790(void* a, int idx) {
    bt_log(str_at(0x573798), idx + 1);
    return farm_ship_create(static_cast<uint8_t*>(a), idx, 0x3c, 0x54);
}
RE_HOOK(0x4c8790, c2m4_farm_ship_arrive_4c8790, "83 ec 14 53 56 8b 74 24 24 57");

// C2M4: Logzeile "dropship_takeoff", wie 0x4c8790 mit Tabellenfeld +0x6c und Instanz nach +0x84.
// FUNCTION: STTA 0x4c8820
int __cdecl c2m4_farm_dropship_takeoff_4c8820(void* a, int idx) {
    bt_log(str_at(0x5736cc), idx + 1);
    return farm_ship_create(static_cast<uint8_t*>(a), idx, 0x6c, 0x84);
}
RE_HOOK(0x4c8820, c2m4_farm_dropship_takeoff_4c8820, "83 ec 14 53 56 8b 74 24 24 57");

// Legt "ScientistsBoat" an (Tabellenfeld +0x48, Instanz nach +0x90), löscht in den 5 Objekten ab +0x10c die Bits
// 0x10600000 aus +0x18 und setzt die Position der Instanz. Rückgabe wie EAX: Ergebnis von obj_inner_set.
// FUNCTION: STTA 0x4c2b30
int __cdecl scientists_boat_create_clear_flags_4c2b30(void* p) {
    int st[5] = {0x571bec, at(p, 0x2f8), at(p, 0x2fc), at(p, 0x300), 0};
    at<uint8_t*>(p, 0x90) = table_instance_new_1f_51ba50(at(p, 0x48), st, 0);
    for (int i = 0; i < 5; ++i) {
        uint8_t* o = static_cast<uint8_t*>(send_11a_49ad60(at(p, 0x10c + i * 4)));
        if (o) at<uint32_t>(o, 0x18) &= 0xef9fffff;
    }
    return obj_inner_set_1c_51cb70(at<void*>(p, 0x90), &st[1]);
}
RE_HOOK(0x4c2b30, scientists_boat_create_clear_flags_4c2b30, "83 ec 14 53 56 57 8b 7c 24 24");

// Objekt aus send_11a(Feld +0x120) bekommt Nachrichten 0x226 und 0x41c; an seiner Position (y plus 1.0, z plus
// 0x55c354) wird ein Weltsymbol (Index 0) angelegt, Handle nach +0xdc, dann list_set_flag1. Rückgabe wie EAX.
// FUNCTION: STTA 0x4c9ce0
int __cdecl world_icon_at_object_4c9ce0(void* p) {
    uint8_t* o = static_cast<uint8_t*>(send_11a_49ad60(at(p, 0x120)));
    if (!o) return 0;
    input_dispatch(at(o, 0xcc), 0x226, 0, 0);
    input_dispatch(at(o, 0xcc), 0x41c, 0x80000, 0);
    float v[3];
    v[0] = at<float>(o, 0x20);
    v[1] = at<float>(o, 0x24) + g_float_one;
    v[2] = at<float>(o, 0x28) + g_float_55c354;
    const int h = world_icon_add_4948e0(0, nullptr, nullptr, reinterpret_cast<const int*>(v), 1);
    at(p, 0xdc) = h;
    return i32_of(list_set_flag1_5b7edc_494a90(h));
}
RE_HOOK(0x4c9ce0, world_icon_at_object_4c9ce0, "83 ec 0c 56 57 8b 7c 24 18");

// Für Eintrag idx (Größe 0xac ab +0x15c): Objekte der Liste des "Computer"-Objekts (Nachricht 0x124) mit Flags &0xc8 ==
// 0, Bit 0x4000 nicht gesetzt und im Radius 60 um 0x5724f0 + idx*12 bekommen Nachricht 0x266 mit einem zufälligen Ziel
// aus der Liste ab +0x84, höchstens rand() % Anzahl(+0x80) Mal. Rückgabe wie EAX.
// FUNCTION: STTA 0x4c9860
int __cdecl computer_units_send_266_4c9860(uint8_t* a, int idx) {
    uint8_t* const e = a + 0x15c + idx * 0xac;
    uint32_t count = 0;
    const uint32_t limit = static_cast<uint32_t>(crt_rand_54e0bf()) % at<uint32_t>(e, 0x80);
    uint8_t* const o = reinterpret_cast<uint8_t*>(input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0));
    if (!o) return 0;
    void* const list = o + 0xc;
    uint8_t* it = static_cast<uint8_t*>(list_first(list));
    if (!it) return 0;
    do {
        const uint32_t f = at<uint32_t>(it, 0x18);
        if (!(f & 0xc8) && !(f & 0x4000) &&
            target_in_range_4f16d0(at(it, 0x10), 0, reinterpret_cast<const float*>(0x5724f0 + idx * 12), 60.0f) == 1) {
            const uint32_t k = static_cast<uint32_t>(crt_rand_54e0bf()) % at<uint32_t>(e, 0x80);
            input_dispatch(at(it, 0xcc), 0x266, at(e, 0x84 + k * 4) + 0x10, 0);
            ++count;
            if (count >= limit) return static_cast<int>(limit);
        }
        it = static_cast<uint8_t*>(list_next(list, it));
    } while (it);
    return 0;
}
RE_HOOK(0x4c9860, computer_units_send_266_4c9860, "53 8b 5c 24 0c 8b 54 24 08 55");

// x87 (FCOS): Eintrag idx (Größe 0xac ab +0x15c) vorrücken: Zeit +0xc += frame_seconds_avg, Lautstärke aus Zufall
// (Flags +0x2000/+0x4000) oder 0x55c5b8 - (cos(t * 0x55c308 * 0x55c47c) + 1.0) * 0x55c320, nach oben auf 0x55c5b8, nach
// unten auf 0x55c418 (bzw. 0x55c324 bei Flags &0x6000) begrenzt, mit Feld +0x144 des Objekts +0xdc multipliziert nach
// Objekt(+0x64)+0x134, Bit 0x2000000 in dessen +0xc gesetzt. Naked asm, Original wortgleich.
// FUNCTION: STTA 0x4c9560
__declspec(naked) void __cdecl entry_volume_update_4c9560(int a, int idx) {
    __asm {
        mov ecx,dword ptr [esp + 0x8]
        mov edx,dword ptr [esp + 0x4]
        push esi
        lea eax,[ecx*8]
        sub eax,ecx
        lea eax,[eax + eax*2]
        lea ecx,[ecx + eax*2]
        lea esi,[edx + ecx*4 + 0x15c]
        test esi,esi
        jz L_done
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0xc]
        fstp dword ptr [esp + 0xc]
        mov eax,dword ptr [esp + 0xc]
        mov dword ptr [esi + 0xc],eax
        mov eax,dword ptr [esi]
        test ah,0x20
        jz L_test40
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0xc],eax
        fild dword ptr [esp + 0xc]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c5b8]
        jmp L_clamp_hi
      L_test40:
        test ah,0x40
        jz L_cos
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0xc],eax
        fild dword ptr [esp + 0xc]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c5b8]
        jmp L_clamp_hi
      L_cos:
        fld dword ptr [esp + 0xc]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah,0x41
        jnz L_nowrap
        fld dword ptr [esp + 0xc]
        fsub dword ptr ds:[0x55c358]
        fstp dword ptr [esi + 0xc]
      L_nowrap:
        fld dword ptr [esi + 0xc]
        fmul dword ptr ds:[0x55c308]
        fmul dword ptr ds:[0x55c47c]
        fcos
        fadd dword ptr ds:[0x55c30c]
        fmul dword ptr ds:[0x55c320]
        fsubr dword ptr ds:[0x55c5b8]
      L_clamp_hi:
        fcom dword ptr ds:[0x55c5b8]
        fnstsw ax
        test ah,0x41
        jnz L_hi_ok
        fstp st(0)
        fld dword ptr ds:[0x55c5b8]
      L_hi_ok:
        mov eax,dword ptr [esi]
        test ah,0x60
        jnz L_lo_alt
        fcom dword ptr ds:[0x55c418]
        fnstsw ax
        test ah,0x1
        jz L_store
        fstp st(0)
        fld dword ptr ds:[0x55c418]
        jmp L_store
      L_lo_alt:
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah,0x1
        jz L_store
        fstp st(0)
        fld dword ptr ds:[0x55c324]
      L_store:
        mov eax,dword ptr [esi + 0x64]
        mov ecx,dword ptr [eax + 0xdc]
        fmul dword ptr [ecx + 0x144]
        fstp dword ptr [eax + 0x134]
        mov esi,dword ptr [esi + 0x64]
        or dword ptr [esi + 0xc],0x2000000
      L_done:
        pop esi
        ret
    }
}
RE_HOOK(0x4c9560, entry_volume_update_4c9560, "8b 4c 24 08 8b 54 24 04 56 8d 04 cd");

// C2M2: Bit 4 in +0x20 der 14 benannten Objekte (Tabelle ab 0x572224) setzen, bei c2m2Nuked01..08 löschen,
// dann Gitterbesuch (Radius 90, Maske 0x400000) um die Position des Knotens 0x5690b8 mit Rückruf 0x4c4870.
// Rückgabe wie EAX: Ergebnis des Gitterbesuchs.
// FUNCTION: STTA 0x4c4650
int __cdecl c2m2_hide_objects_visit_grid_4c4650(int a) {
    uint8_t* const n = foreach_result_488110(g_node_5d20fc, ptr_of(0x5690b8));
    int st[5];
    st[1] = a;
    st[2] = at(n, 0x10);
    st[3] = at(n, 0x14);
    st[4] = at(n, 0x18);
    st[0] = i32_of(send_11b_49adc0());
    static const uint32_t names[14] = {0x572224, 0x572214, 0x572204, 0x5721f8, 0x5721ec, 0x5721e0, 0x5721d0,
                                       0x5721c0, 0x5721b0, 0x57219c, 0x57218c, 0x572184, 0x572174, 0x572164};
    for (int i = 0; i < 14; ++i) {
        uint8_t* r = tree_find_by_key_field_ec_54a410(global_5b7f14_get(), str_at(names[i]));
        if (r) at<uint32_t>(r, 0x20) |= 4;
    }
    for (uint32_t k = 1; k <= 8; ++k) {
        const char* s = va_format(str_at(0x5718b4), str_at(0x572158), k);
        uint8_t* r = tree_find_by_key_field_ec_54a410(global_5b7f14_get(), s);
        if (r) at<uint32_t>(r, 0x20) &= 0xfffffffb;
    }
    const int g = global_5b7ff4_get();
    return grid_visit_cells_4a6e40(reinterpret_cast<void*>(0x4c4870), st, g, 0, &st[2], 90.0f, 0x400000, 0);
}
RE_HOOK(0x4c4650, c2m2_hide_objects_visit_grid_4c4650, "83 ec 14 a1 fc 20 5d 00 56 68 b8 90");

// C2M4: erzeugt 3 bis 5 Siedler (Logzeilen "creating settle", "creating settler type") am Knoten send_11b für
// Eintrag idx (Größe 0xac ab +0x15c); Typen aus Tabelle 0x572448 (6 Stück), 0x8e für die ersten k, bei idx 2 einmal
// 0x71. Rückgabe wie EAX: 0.
// FUNCTION: STTA 0x4c8a80
int __cdecl c2m4_farm_create_settlers_4c8a80(uint8_t* a, int idx) {
    int flag = 0;
    uint8_t* const e = a + 0x15c + idx * 0xac;
    uint8_t* const node = send_11b_49adc0();
    const int rem = crt_rand_54e0bf() % 3;
    uint32_t n = static_cast<uint32_t>(rem + 3);
    uint32_t k;
    if (static_cast<uint32_t>(rem + 1) != 0)
        k = static_cast<uint32_t>(crt_rand_54e0bf()) % (n - 1);
    else
        k = 0;
    bt_log(str_at(0x573828), idx + 1, n, k);
    const int* const types = reinterpret_cast<const int*>(0x572448);
    for (; n != 0; --n) {
        uint32_t s[16] = {};
        if (k) {
            s[0] = 0x8e;
            --k;
        } else if (idx == 2) {
            if (!flag) {
                flag = 1;
                s[0] = 0x71;
            } else {
                s[0] = types[crt_rand_54e0bf() % 6];
                if (s[0] == 0x71) s[0] = 0x6f;
            }
        } else {
            s[0] = types[crt_rand_54e0bf() % 6];
        }
        bt_log(str_at(0x573808), s[0]);
        s[1] = at<uint32_t>(node, 8);
        s[8] = static_cast<uint32_t>(i32_of(node + 0xc));
        s[10] = 1;
        s[12] = 0x3f800000;
        uint8_t* const o = dispatch_113_49ade0(s, 0);
        const uint32_t c = at<uint32_t>(e, 0x30);
        at<uint32_t>(e, 0x1c + c * 4) = at<uint32_t>(o, 0x10);
        at<uint32_t>(e, 0x30) = at<uint32_t>(e, 0x30) + 1;
        at<uint32_t>(o, 0x18) &= 0xef7fffff;
        at<uint32_t>(at<uint8_t*>(o, 0xc4), 0x7c) &= 0xffffff7f;
        at<uint32_t>(at<uint8_t*>(o, 0xc4), 0x7c) |= 8;
        input_dispatch(at(o, 0xcc), 0x225, 1, 0);
        input_dispatch(at(o, 0xcc), 0x228, 0, 0);
        at<uint32_t>(o, 0xbc) = 0x40800000;
        input_dispatch(at(o, 0xc8), 0x20, 4, 0);
    }
    return 0;
}
RE_HOOK(0x4c8a80, c2m4_farm_create_settlers_4c8a80, "83 ec 48 53 55 56 57 8b 7c 24 60");

// C2M4: nächsten belegten Siedler-Platz ab +0x44 (Liste ab +0x1c, Anzahl +0x30) von Eintrag idx (Größe 0xac ab +0x15c)
// freigeben (Zähler +0x38 bei kind 0, +0x3c bei kind 1) und ihn je nach mode (0 zum "Computer"-Objekt aus Feld +0x120
// mit zufälligem Versatz, 1 und 2 zwischen HPad und farmH1) losschicken. flag == 1 sendet vorher noch 0x24b.
// Rückgabe ungefähr wie EAX, siehe Zweige.
// FUNCTION: STTA 0x4c8ca0
int __cdecl c2m4_farm_release_settler_4c8ca0(uint8_t* a, int idx, int flag, int mode, int kind) {
    uint8_t* const e = a + 0x15c + idx * 0xac;
    if (at<int>(e, 0x34) == 0) return 0;
    uint32_t i = at<uint32_t>(e, 0x44) + 1;
    const uint32_t cnt = at<uint32_t>(e, 0x30);
    if (i >= cnt) return static_cast<int>(i);
    while (at<int>(e, 0x1c + i * 4) == 0) {
        if (++i >= cnt) return static_cast<int>(i);
    }
    at<uint32_t>(e, 0x44) = i;
    if (kind == 0)
        --at<int>(e, 0x38);
    else if (kind == 1)
        --at<int>(e, 0x3c);
    uint8_t* const o = static_cast<uint8_t*>(send_11a_49ad60(at(e, 0x1c + i * 4)));
    if (!o) return 0;
    at<uint32_t>(o, 0x18) |= 0x4000000;
    input_dispatch(at(o, 0xcc), 0x225, 0, 0);
    input_dispatch(at(o, 0xcc), 0x228, 1, 0);
    const char* const* const hpad = reinterpret_cast<const char* const*>(0x572490);
    const char* const* const farm = reinterpret_cast<const char* const*>(0x572460);
    if (mode == 1 || mode == 2) {
        const char* const first = mode == 1 ? hpad[idx] : farm[idx];
        const char* const second = mode == 1 ? farm[idx] : hpad[idx];
        at<uint32_t>(o, 0x18) &= 0xefffffff;
        if (flag == 1) {
            uint8_t* n = foreach_result_488110(g_node_5d20fc, first);
            input_dispatch(at(o, 0xcc), 0x24b, i32_of(n + 0x10), 0);
        }
        uint8_t* n = foreach_result_488110(g_node_5d20fc, second);
        return input_dispatch(at(o, 0xcc), 0x266, i32_of(n + 0x10), 1);
    }
    if (mode != 0) return mode - 2;
    uint8_t* const p = static_cast<uint8_t*>(send_11a_49ad60(at(a, 0x120)));
    at<uint32_t>(o, 0x18) &= 0xefbfffff;
    if (flag == 1) {
        uint8_t* n = foreach_result_488110(g_node_5d20fc, hpad[idx]);
        input_dispatch(at(o, 0xcc), 0x24b, i32_of(n + 0x10), 0);
    }
    float v[3] = {at<float>(p, 0x20), at<float>(p, 0x24), at<float>(p, 0x28)};
    for (int c = 0; c < 2; ++c) {
        const float sign = (crt_rand_54e0bf() & 1) ? -1.0f : 1.0f;
        const int r = crt_rand_54e0bf();
        const double t = static_cast<double>(r) * static_cast<double>(g_float_55c4ac) * static_cast<double>(sign) +
                         static_cast<double>(g_float_one);
        v[c] = static_cast<float>(t + t + static_cast<double>(v[c]));
    }
    input_dispatch(at(o, 0xcc), 0x266, i32_of(v), 1);
    input_dispatch(at(p, 0xc8), 0x17, 0, 0);
    input_dispatch(at(p, 0xc8), 0x1b, 0, 0);
    uint8_t* const q = at<uint8_t*>(p, 0xc4);
    at<float>(q, 0x54) = 1.0f;
    at<uint32_t>(q, 0x58) = 0;
    at<uint32_t>(q, 0x5c) = 0;
    return i32_of(q);
}
RE_HOOK(0x4c8ca0, c2m4_farm_release_settler_4c8ca0, "83 ec 0c 55 8b 6c 24 18 56 57");

// ---- Paket w14_6
// 0x4cf720 und 0x4c7e50 sind weiter unten nachgebaut (Paket w15_6), hier nur vorab deklariert.
int __cdecl fn_4cf720(int p, uint32_t idx);
int __cdecl fn_4c7e50(int, void* p, uint32_t idx, int flag);
namespace {
auto* const unit_slot_assign_4f1fa0 = re::orig<int __cdecl(int)>(0x4f1fa0);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const sound_play_plain_volume_4f4c10 = re::orig<int __cdecl(int, const void*)>(0x4f4c10);
auto* const sound_stream_close_then_play_8_4f2350 = re::orig<int __cdecl()>(0x4f2350);
auto* const fn_4f2740 =
    re::orig<uint8_t* __cdecl(int, int, int, const char*, const void*, const void*, const void*, int, int, int)>(
        0x4f2740);
auto* const send_72b_4add70 = re::orig<int __cdecl(const char*, int)>(0x4add70);
auto* const file_load_dispatch_wrapper_545d20 = re::orig<int __cdecl(const char*, const void*, int*, float)>(0x545d20);
auto* const dynamic_object_create_5400b0 =
    re::orig<uint8_t* __cdecl(const void*, int, int, int, const void*, int)>(0x5400b0);
auto* const fn_55ba20 = re::orig<int __cdecl(const char*, const char*, int)>(0x55ba20);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const sound_set_entry_value_4f5410 = re::orig<int __cdecl(int, int)>(0x4f5410);
auto* const global_5b859c_addr = re::orig<uint32_t* __cdecl()>(0x4f1e20);
auto* const units_collect_21c_4f1740 = re::orig<int __cdecl()>(0x4f1740);
auto* const camera_control_flag1_set_4f19e0 = re::orig<void __cdecl()>(0x4f19e0);
auto* const unit_count_flag_filter_497ba0 = re::orig<int __cdecl(int, uint32_t, uint32_t)>(0x497ba0);
auto* const list_28_find_by_name_542750 = re::orig<void* __cdecl(uint8_t*, const char*)>(0x542750);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);
auto* const spw_field_flags_or_540350 = re::orig<int __cdecl(void*, uint32_t, uint32_t)>(0x540350);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const table_entry_by_name_51bb70 = re::orig<char* __cdecl(uint8_t*, const char*)>(0x51bb70);
auto* const strcpy_at_100_49b310 = re::orig<int __cdecl(void*, const char*)>(0x49b310);
auto* const locale_get_string_offset = re::orig<const char* __cdecl(int, int)>(0x401740);
const float& g_float_55c3b0 = re::global<const float>(0x55c3b0);
int& g_dat_5cdd48 = re::global<int>(0x5cdd48);

inline uint32_t dword_at_4c(uint32_t a) {
    return *reinterpret_cast<const uint32_t*>(a);
}

// Boot (Name a) in der Liste von global_5b7f14 suchen, Felder setzen und 0x4f4870(0x303, p + off) aufrufen.
// Rückgabe wie EAX: Ergebnis des Aufrufs, sonst 0.
int boat_fields_apply(uint32_t name_addr, uint8_t* p, int off) {
    void* const o = list_28_find_by_name_542750(global_5b7f14_get(), str_at(name_addr));
    if (!o) return 0;
    spw_field_set_float_scaled_5402d0(o, g_dat_5cdd48, 0.0f);
    spw_entries_set_fields_flags_5405b0(o, g_dat_5cdd48, 0xffffffffu, 0x53f5d0, 0, 9, 0x3f800000);
    return sound_play_slot_plain_4f4870(0x303, p + off);
}
}  // namespace

// Ruft 0x4cf720 für 0 bis 8 auf. Rückgabe wie EAX: Ergebnis des letzten Aufrufs.
// FUNCTION: STTA 0x4cf700
int __cdecl call_4cf720_for_0_to_8_4cf700(int a) {
    int r = 0;
    for (uint32_t i = 0; i < 9; ++i) r = fn_4cf720(a, i);
    return r;
}
RE_HOOK(0x4cf700, call_4cf720_for_0_to_8_4cf700, "56 57 8b 7c 24 0c 33 f6 56 57");

// Startet den Sound a2 an der Position a4 (oder, wenn a3 != 0, an der Position des gleichnamigen Knotens +0x10) und
// belegt bei a5 == 1 den Sound-Eintrag mit a0. Der zweite Parameter ist ungenutzt. Rückgabe: Kanal oder -1.
// FUNCTION: STTA 0x4c7860
int __cdecl sound_start_at_node_4c7860(int a0, void*, int a2, const void* a3, const void* a4, int a5) {
    if (a3) {
        uint8_t* const n = foreach_result_488110(g_node_5d20fc, a3);
        if (n) a4 = n + 0x10;
    }
    const int r = sound_play_slot_plain_4f4870(a2, a4);
    if (r != -1 && a5 == 1) sound_set_entry_value_4f5410(r, a0);
    return r;
}
RE_HOOK(0x4c7860, sound_start_at_node_4c7860, "8b 44 24 10 56 8b 74 24 18 85 c0");

// C2M4: legt Einheit idx an (0 bis 2: Typ 0x8b, 3: Typ 0x85 mit Namen) und trägt Knoten und ID in p ein, dann Namen
// aus der Tabelle 0x572438 in die Einheit kopieren. Rückgabe wie EAX (Zeichenzahl, 0 oder bei idx > 3 der
// send_11b-Wert).
// FUNCTION: STTA 0x4ca590
int __cdecl c2m4_create_unit_4ca590(void* p, uint32_t idx) {
    uint8_t* const u = send_11b_49adc0();
    uint8_t* node;
    if (idx < 3) {
        node = fn_4f2740(0x8b, 0x72, 0, nullptr, ptr_of(0x5725f0 + idx * 12), ptr_of(0x572620 + idx * 12), u, 0, 1, 0);
        at<uint8_t*>(p, 0x13c + idx * 4) = node;
        if (!node) return 0;
        at<int>(p, 0x124 + idx * 4) = at<int>(node, 0x40);
    } else if (idx == 3) {
        node = fn_4f2740(0x85, 0x6f, 7, str_at(0x573ae4), ptr_of(0x572550), ptr_of(0x572560), u, 0, 1, 0);
        at<uint8_t*>(p, 0x138) = node;
        if (!node) return 0;
        at<int>(p, 0x120) = at<int>(node, 0x40);
    } else {
        return i32_of(u);
    }
    void* const o = send_11a_49ad60(at<int>(node, 0x40));
    if (!o) return 0;
    return strcpy_at_100_49b310(o, at<const char*>(ptr_of(0x572438), idx * 4));
}
RE_HOOK(0x4ca590, c2m4_create_unit_4ca590, "56 e8 2a 08 fd ff 8b 74 24 0c");

// C2M4: Einheiten 3, 0, 1, 2 anlegen. Rückgabe: Ergebnis des letzten Aufrufs.
// FUNCTION: STTA 0x4c7420
int __cdecl c2m4_create_ingame_units_4c7420(void* p) {
    bt_log(str_at(0x57338c));
    c2m4_create_unit_4ca590(p, 3);
    c2m4_create_unit_4ca590(p, 0);
    c2m4_create_unit_4ca590(p, 1);
    return c2m4_create_unit_4ca590(p, 2);
}
RE_HOOK(0x4c7420, c2m4_create_ingame_units_4c7420, "56 68 8c 33 57 00 e8 d5 a9 06 00");

// Setzt Bit 0x10600000 in +0x18 des Objekts +0x1c8, schickt +0x1d0 an 0x4f1fa0 und setzt +0x1dc = 1.
// Rückgabe wie EAX: Ergebnis von 0x4f1fa0, ohne Objekt 0.
// FUNCTION: STTA 0x4ce940
int __cdecl set_flags_and_1dc_4ce940(void* p) {
    uint8_t* const o = at<uint8_t*>(p, 0x1c8);
    if (!o) return 0;
    at<uint32_t>(o, 0x18) |= 0x10600000;
    const int r = unit_slot_assign_4f1fa0(at<int>(p, 0x1d0));
    at<int>(p, 0x1dc) = 1;
    return r;
}
RE_HOOK(0x4ce940, set_flags_and_1dc_4ce940, "56 8b 74 24 08 8b 86 c8 01 00 00");

// Füllt den Ereigniseintrag aus global_5b859c (Kennung 0xb2, Ziel a + 0x120, Konstanten) nach units_collect_21c und
// ruft camera_control_flag1_set. Rückgabe: Anzahl aus units_collect_21c (im Hauptpfad hängt EAX vom letzten Aufruf ab).
// FUNCTION: STTA 0x4c9f50
int __cdecl camera_event_init_4c9f50(int a) {
    uint32_t* const e = global_5b859c_addr();
    const int n = units_collect_21c_4f1740();
    if (!e) return n;
    e[0] = 0xb2;
    e[5] = 1;
    e[4] = a + 0x120;
    e[1] = 8;
    e[2] = 0;
    e[3] = 0x41f00000;
    camera_control_flag1_set_4f19e0();
    return n;
}
RE_HOOK(0x4c9f50, camera_event_init_4c9f50, "56 e8 ca 7e 02 00 8b f0");

// C2M4: Hydro-Wasser starten. Knoten 0x56dd80 suchen, Sound 0xf0 an dessen Position, Kanal in a1+0x110 merken und mit
// a0 belegen. Rückgabe wie EAX: 0 (kein Knoten), -1 (kein Kanal) oder Ergebnis von sound_set_entry_value.
// FUNCTION: STTA 0x4c9a90
int __cdecl c2m4_start_hydro_water_sound_4c9a90(int a0, void* a1) {
    bt_log(str_at(0x5739c4));
    uint8_t* const n = foreach_result_488110(g_node_5d20fc, ptr_of(0x56dd80));
    if (!n) return 0;
    const int r = sound_play_plain_volume_4f4c10(0xf0, n + 0x10);
    if (r == -1) return r;
    at<int>(a1, 0x110) = r;
    return sound_set_entry_value_4f5410(r, a0);
}
RE_HOOK(0x4c9a90, c2m4_start_hydro_water_sound_4c9a90, "68 c4 39 57 00 e8 66 83 06 00");

// C2M4: Angriffsknoten "farmA1" bis "farmA6" mit dem Rückruf 0x4c7dc0 suchen, danach je Farm die Zahl in +0x1dc loggen
// (Schritt 0xac). Rückgabe wie EAX: 6.
// FUNCTION: STTA 0x4c7d40
int __cdecl c2m4_find_attack_nodes_4c7d40(void* p) {
    bt_log(str_at(0x5735d4));
    char name[16];
    uint32_t i = 0;
    do {
        ++i;
        crt_sprintf(name, str_at(0x5735cc), i);
        list_foreach_named_488170(g_node_5d20fc, name, ptr_of(0x4c7dc0), i32_of(p));
    } while (i < 6);
    uint32_t n = 0;
    const uint8_t* e = static_cast<uint8_t*>(p) + 0x1dc;
    do {
        const uint32_t k = n + 1;
        bt_log(str_at(0x5735a0), k, *reinterpret_cast<const uint32_t*>(e));
        n = k;
        e += 0xac;
    } while (n < 6);
    return n;
}
RE_HOOK(0x4c7d40, c2m4_find_attack_nodes_4c7d40, "83 ec 10 56 57 68 d4 35 57 00");

// C2M4: Farmen initialisieren (6 Aufrufe von 0x4c7e50), ohne a2 danach die Angriffsknoten suchen. Rückgabe wie EAX.
// FUNCTION: STTA 0x4c7ce0
int __cdecl c2m4_init_farms_4c7ce0(int a0, void* a1, int a2) {
    bt_log(str_at(0x573574), a2 ? str_at(0x573590) : str_at(0x5b188c));
    int r = 0;
    for (uint32_t i = 0; i < 6; ++i) r = fn_4c7e50(a0, a1, i, a2);
    if (a2 == 0) r = c2m4_find_attack_nodes_4c7d40(a1);
    return r;
}
RE_HOOK(0x4c7ce0, c2m4_init_farms_4c7ce0, "53 55 8b 6c 24 14 56 85 ed 57");

// C2M4: legt für die Tabelle 0x5724d8 (6 Kuppeln) je ein Objekt an (Position 0, Skalierung 1), setzt Bit 0x40 und trägt
// es in p + 0x1c0 + n * 0xac ein. Rückgabe wie EAX: das zuletzt angelegte Objekt (oder 0).
// FUNCTION: STTA 0x4c9480
void* __cdecl c2m4_create_domes_4c9480(void* p) {
    uint32_t pos[8] = {0, 0, 0, 0, 0, 0, 0x3f800000, 0x3f800000};
    uint8_t* r = nullptr;
    uint8_t* slot = static_cast<uint8_t*>(p) + 0x1c0;
    for (uint32_t t = 0x5724d8; t < 0x5724f0; t += 4, slot += 0xac) {
        char name[80];
        crt_sprintf(name, str_at(0x570f18), at<const char*>(ptr_of(t), 0));
        bt_log(str_at(0x5738d4), name);
        int out;
        file_load_dispatch_wrapper_545d20(name, display_get(), &out, 1.0f);
        r = dynamic_object_create_5400b0(global_5b7f14_get(), out, 0, 0, pos, 0);
        if (r) {
            at<uint32_t>(r, 0xc) |= 0x40;
            at<uint8_t*>(slot, 0) = r;
        }
    }
    return r;
}
RE_HOOK(0x4c9480, c2m4_create_domes_4c9480, "83 ec 74 8b 44 24 78 56 57");

// C2M4: Missionsbeginn. Farmen, Kuppeln, Rauch (0x572650), Tabelleninstanz +0x28, +0xd0 = 1, dann Meldung 0x2f9.
// Rückgabe wie EAX: Ergebnis von 0x4add70.
// FUNCTION: STTA 0x4c6bd0
int __cdecl c2m4_begin_mission_4c6bd0(int a0, void* p) {
    bt_log(str_at(0x573014));
    c2m4_init_farms_4c7ce0(a0, p, 0);
    c2m4_create_domes_4c9480(p);
    c2m4_smoke_create_4ca330(p, reinterpret_cast<const float*>(0x572650));
    at<uint8_t*>(p, 0x28) = table_instance_new_1f_51ba50(at<int>(p, 0x10), nullptr, 0);
    at<int>(p, 0xd0) = 1;
    return send_72b_4add70(locale_get_string_offset(0x2f9, 1), 1);
}
RE_HOOK(0x4c6bd0, c2m4_begin_mission_4c6bd0, "56 68 14 30 57 00 e8 25 b2 06 00");

// C2M4: Boot "Scientists" suchen, Felder setzen, 0x4f4870(0x303, p + 0x2ec). Rückgabe wie EAX.
// FUNCTION: STTA 0x4c2c30
int __cdecl c2m4_scientists_boat_init_4c2c30(uint8_t* p) {
    return boat_fields_apply(0x571bec, p, 0x2ec);
}
RE_HOOK(0x4c2c30, c2m4_scientists_boat_init_4c2c30, "56 68 ec 1b 57 00 e8 45 d4 02 00 50");

// C2M4: wie 0x4c2c30 für das Boot der Ölarbeiter, Ziel p + 0x300.
// FUNCTION: STTA 0x4c4cf0
int __cdecl c2m4_oil_workers_boat_init_4c4cf0(uint8_t* p) {
    return boat_fields_apply(0x5722b4, p, 0x300);
}
RE_HOOK(0x4c4cf0, c2m4_oil_workers_boat_init_4c4cf0, "56 68 b4 22 57 00 e8 85 b3 02 00 50");

// C2M4: Kameraknoten "cam1" bis "cam10" mit dem Rückruf 0x4ca010 suchen, Anzahl (+0x600) loggen. Rückgabe: Ergebnis von
// bt_log.
// FUNCTION: STTA 0x4c9fa0
int __cdecl c2m4_find_camera_nodes_4c9fa0(void* p) {
    bt_log(str_at(0x573a38));
    char name[16];
    uint32_t i = 0;
    do {
        ++i;
        crt_sprintf(name, str_at(0x573a30), i);
        list_foreach_named_488170(g_node_5d20fc, name, ptr_of(0x4ca010), i32_of(p));
    } while (i < 10);
    return bt_log(str_at(0x573a10), at<int>(p, 0x600));
}
RE_HOOK(0x4c9fa0, c2m4_find_camera_nodes_4c9fa0, "83 ec 10 56 57 68 38 3a 57 00");

// C2M4: Kuppel idx abschalten (Bit 0x4000, Kanal +0x4c stoppen, Sound 0xf4 an Tabellenposition 0x5724f0 + idx * 12 neu
// starten). Rückgabe: Ergebnis des letzten bt_log.
// FUNCTION: STTA 0x4c9730
int __cdecl c2m4_farm_dome_disable_4c9730(int a0, void* p, uint32_t idx) {
    uint8_t* const e = static_cast<uint8_t*>(p) + 0x15c + idx * 0xac;
    bt_log(str_at(0x573960), idx + 1);
    at<uint32_t>(e, 0) |= 0x4000;
    sample_stop_4f4c70(at<int>(e, 0x4c));
    const int r = sound_start_at_node_4c7860(a0, p, 0xf4, nullptr, ptr_of(0x5724f0 + idx * 12), 1);
    at<int>(e, 0x4c) = r;
    return bt_log(str_at(0x573934), idx + 1, r);
}
RE_HOOK(0x4c9730, c2m4_farm_dome_disable_4c9730, "53 55 56 8b 74 24 18 8b 6c 24 14 57");

// C2M4: Kuppel idx einschalten (Bit 0x2000, Sound 0xf2), Objekt +0x64: Bit 0x40 löschen, +0x134 = 0, Bit 0x2000000
// setzen. Rückgabe wie EAX: die neuen Flags (+0xc) des Objekts.
// FUNCTION: STTA 0x4c9690
uint32_t __cdecl c2m4_farm_dome_enable_4c9690(int a0, void* p, uint32_t idx) {
    uint8_t* const e = static_cast<uint8_t*>(p) + 0x15c + idx * 0xac;
    bt_log(str_at(0x573918), idx + 1);
    at<uint32_t>(e, 0) |= 0x2000;
    const int r = sound_start_at_node_4c7860(a0, p, 0xf2, nullptr, ptr_of(0x5724f0 + idx * 12), 1);
    at<int>(e, 0x4c) = r;
    bt_log(str_at(0x5738ec), idx + 1, r);
    uint8_t* const o = at<uint8_t*>(e, 0x64);
    at<uint32_t>(o, 0xc) &= 0xffffffbf;
    at<uint32_t>(o, 0x134) = 0;
    at<uint32_t>(o, 0xc) |= 0x2000000;
    return at<uint32_t>(o, 0xc);
}
RE_HOOK(0x4c9690, c2m4_farm_dome_enable_4c9690, "53 55 56 57 8b 7c 24 1c 8b 6c 24 18");

// C2M4: Sucht unter 6 Farmen (Schritt 0xac ab +0x15c) die mit Kanal +0x4c == v, löscht Bit 0x2000 und startet den Sound
// 0xf3 neu. Rückgabe wie EAX: neuer Kanal, 6 wenn nichts gefunden wurde.
// FUNCTION: STTA 0x4c97b0
int __cdecl c2m4_farm_dome_restart_sound_4c97b0(int a0, void* p, uint32_t v) {
    uint8_t* e = static_cast<uint8_t*>(p) + 0x15c;
    for (uint32_t i = 0; i < 6; ++i, e += 0xac) {
        if (at<uint32_t>(e, 0x4c) == v) {
            at<uint32_t>(e, 0) &= 0xffffdfff;
            const int r = sound_start_at_node_4c7860(a0, p, 0xf3, nullptr, ptr_of(0x5724f0 + i * 12), 0);
            at<int>(e, 0x4c) = r;
            return r;
        }
    }
    return 6;
}
RE_HOOK(0x4c97b0, c2m4_farm_dome_restart_sound_4c97b0, "8b 4c 24 08 8b 54 24 0c 56 57 33 c0");

// C2M4: Knoten "HPad<n>" und das gleichnamige Schiff (Tabellen 0x572490 / 0x5724a8) suchen, Felder setzen und
// 0x4f4870(0x303, Knoten + 0x10) aufrufen. Rückgabe wie EAX: Ergebnis des Aufrufs, sonst 0.
// FUNCTION: STTA 0x4c88b0
int __cdecl c2m4_ship_pad_init_4c88b0(int, uint32_t idx) {
    uint8_t* const pad = foreach_result_488110(g_node_5d20fc, at<const void*>(ptr_of(0x572490), idx * 4));
    void* const o = list_28_find_by_name_542750(global_5b7f14_get(), at<const char*>(ptr_of(0x5724a8), idx * 4));
    if (!o) return 0;
    spw_field_set_float_scaled_5402d0(o, g_dat_5cdd48, 0.0f);
    spw_entries_set_fields_flags_5405b0(o, g_dat_5cdd48, 0xffffffffu, 0x53f5d0, 0, 9, 0x3f800000);
    return sound_play_slot_plain_4f4870(0x303, pad + 0x10);
}
RE_HOOK(0x4c88b0, c2m4_ship_pad_init_4c88b0, "8b 0d fc 20 5d 00 56 8b 74 24 0c 57");

// C2M2: Staubeffekt (0x4cf930) an 14 Punkten ab 0x573d1c (Schritt 12, z um g_float_55c3b0 gesenkt), nach je zwei
// Punkten 0x4f4c10(0xc3) mit dem ersten Punkt des Paares. Rückgabe wie EAX: Ergebnis des letzten 0x4f4c10.
// FUNCTION: STTA 0x4cf8b0
int __cdecl c2m2_dust_effects_at_points_4cf8b0(void* p) {
    uint32_t base = 0x573d20;
    uint32_t next;
    int r;
    do {
        next = base;
        for (int n = 2; n; --n) {
            const float* const e = reinterpret_cast<const float*>(next - 4);
            const float t[3] = {e[0], e[1], e[2] - g_float_55c3b0};
            effect_dust_1c13_4cf930(p, t);
            next += 12;
        }
        const float* const e = reinterpret_cast<const float*>(base - 4);
        const float t[3] = {e[0], e[1], e[2]};
        r = sound_play_plain_volume_4f4c10(0xc3, t);
        base = next;
    } while (next < 0x573dc8);
    return r;
}
RE_HOOK(0x4cf8b0, c2m2_dust_effects_at_points_4cf8b0, "83 ec 0c 53 55 8b 6c 24 18 56 57");

// Fragt global_5b7ec4 mit 0x11b ab und zählt die Einheiten (Filter 0x1004000 / 0x10000000) in dessen +8; Ergebnis in
// +0x1b0. Bei 0 Einheiten: Tabelleninstanz aus +0xb4 nach +0xf8, +0x110 = 6, 0x4f2350 aufrufen. Ohne Antwort: +0x1b0 =
// 0, +0x24 = 0xd. Rückgabe wie EAX: Zahl, bzw. p, bzw. Ergebnis von 0x4f2350.
// FUNCTION: STTA 0x4cf3f0
int __cdecl unit_check_11b_count_4cf3f0(void* p) {
    const int r = input_dispatch(global_5b7ec4_get(), 0x11b, 0, 0);
    if (!r) {
        at<int>(p, 0x1b0) = 0;
        at<int>(p, 0x24) = 0xd;
        return i32_of(p);
    }
    const int n = unit_count_flag_filter_497ba0(at<int>(ptr_of(r), 8), 0x1004000, 0x10000000);
    at<int>(p, 0x1b0) = n;
    if (n) return n;
    at<uint8_t*>(p, 0xf8) = table_instance_new_1f_51ba50(at<int>(p, 0xb4), nullptr, 0);
    at<int>(p, 0x110) = 6;
    return sound_stream_close_then_play_8_4f2350();
}
RE_HOOK(0x4cf3f0, unit_check_11b_count_4cf3f0, "56 6a 00 6a 00 68 1b 01 00 00");

// Wie 0x4cf3f0 mit anderen Feldern (Instanz aus +0x124 nach +0x140, +0x154 = 5, bei 0 Einheiten +0x14c = 6 und +4 = 0).
// FUNCTION: STTA 0x4c4a50
int __cdecl unit_check_11b_count_4c4a50(void* p) {
    const int r = input_dispatch(global_5b7ec4_get(), 0x11b, 0, 0);
    if (!r) {
        at<int>(p, 0x2fc) = 0;
        uint8_t* const t = table_instance_new_1f_51ba50(at<int>(p, 0x124), nullptr, 0);
        at<uint8_t*>(p, 0x140) = t;
        at<int>(p, 0x154) = 5;
        return i32_of(t);
    }
    const int n = unit_count_flag_filter_497ba0(at<int>(ptr_of(r), 8), 0x1004000, 0x10000000);
    if (n) return n;
    at<int>(p, 0x14c) = 6;
    at<int>(p, 4) = 0;
    at<uint8_t*>(p, 0x140) = table_instance_new_1f_51ba50(at<int>(p, 0x124), nullptr, 0);
    at<int>(p, 0x154) = 5;
    return sound_stream_close_then_play_8_4f2350();
}
RE_HOOK(0x4c4a50, unit_check_11b_count_4c4a50, "56 6a 00 6a 00 68 1b 01 00 00");

// Legt per 0x4f2740 (Typ 0x80, 0x6e, Name, Position und Richtung als Konstanten) eine benannte Einheit an und trägt
// Knoten (+0x1d0), Objekt (+0x1c8, +0x1cc = dessen +0x10) ein, Bits 0x10c00000 in +0x18 werden gelöscht.
// Rückgabe wie EAX: das Objekt.
// FUNCTION: STTA 0x4ce8a0
void* __cdecl unit_spawn_named_npc_4ce8a0(void* p) {
    uint8_t* const u = send_11b_49adc0();
    const uint32_t pos[3] = {0x4475fefa, 0x42ceeb85, 0x40f9999a};
    const uint32_t dir[3] = {0, 0x3f800000, 0};
    uint8_t* const n = fn_4f2740(0x80, 0x6e, 7, str_at(0x570394), pos, dir, u, 0, 1, 0);
    at<uint8_t*>(p, 0x1d0) = n;
    void* const o = send_11a_49ad60(at<int>(n, 0x40));
    at<void*>(p, 0x1c8) = o;
    at<int>(p, 0x1cc) = at<int>(o, 0x10);
    at<uint32_t>(o, 0x18) &= 0xef3fffff;
    return o;
}
RE_HOOK(0x4ce8a0, unit_spawn_named_npc_4ce8a0, "83 ec 18 56 e8 17 c5 fc ff 6a 00");

// C2M4: Eintrag v aus der Liste ab +0x124 (Anzahl +0x130) löschen; ist kein Sound aktiv (Bit 0 in +0, +0x11c == -1),
// den nächsten Kommentar-Sound (0xea + Zähler +0x60c, Zähler läuft 0 bis 3) starten. Rückgabe: 1 gefunden, sonst 0.
// FUNCTION: STTA 0x4ca220
int __cdecl c2m4_comment_clear_4ca220(int a0, void* p, int v) {
    const uint32_t n = at<uint32_t>(p, 0x130);
    for (uint32_t i = 0; i < n; ++i) {
        if (at<int>(p, 0x124 + i * 4) != v) continue;
        at<int>(p, 0x124 + i * 4) = 0;
        if (!(at<uint8_t>(p, 0) & 1) && at<int>(p, 0x11c) == -1) {
            const int r = sound_start_at_node_4c7860(a0, p, at<int>(p, 0x60c) + 0xea, nullptr, nullptr, 1);
            const uint32_t k = at<uint32_t>(p, 0x60c) + 1;
            at<int>(p, 0x11c) = r;
            at<uint32_t>(p, 0x60c) = k;
            if (k > 3) at<uint32_t>(p, 0x60c) = 0;
            bt_log(str_at(0x5730e0), r);
        }
        return 1;
    }
    return 0;
}
RE_HOOK(0x4ca220, c2m4_comment_clear_4ca220, "56 8b 74 24 0c 33 c0 57");

// C2M4: Name der Form "cam<n>" (Vergleich der ersten 3 Zeichen mit 0x573a5c): Bit n-1 in +0x604 setzen, Liste aus
// +0x5d8 + (n-1) * 4 leeren und den nächsten Kommentar-Sound (0xe6 + Zähler +0x608, Zähler 0 bis 3) starten.
// Rückgabe wie EAX nicht belegt (Mischwert), daher ohne Rückgabe.
// FUNCTION: STTA 0x4ca150
void __cdecl c2m4_camera_comment_4ca150(int a0, void* p, const char* name) {
    if (fn_55ba20(name, str_at(0x573a5c), 3) != 0) return;
    int cam = i32_of(name);
    crt_sscanf_54d6d9(name, str_at(0x573a54), &cam);
    cam -= 1;
    const uint32_t bit = 1u << (cam & 31);
    const uint32_t mask = at<uint32_t>(p, 0x604);
    if (bit & mask) return;
    at<uint32_t>(p, 0x604) = mask | bit;
    list_clear_flag1_5b7edc_494ad0(at<int>(p, 0x5d8 + cam * 4));
    if (!(at<uint8_t>(p, 0) & 1) && at<int>(p, 0x11c) == -1) {
        const int r = sound_start_at_node_4c7860(a0, p, at<int>(p, 0x608) + 0xe6, nullptr, nullptr, 1);
        const uint32_t k = at<uint32_t>(p, 0x608) + 1;
        at<int>(p, 0x11c) = r;
        at<uint32_t>(p, 0x608) = k;
        if (k >= 4) at<uint32_t>(p, 0x608) = 0;
        bt_log(str_at(0x5730e0), r);
    }
}
RE_HOOK(0x4ca150, c2m4_camera_comment_4ca150, "56 8b 74 24 10 6a 03 68 5c 3a 57 00");

// C2M4: Wasserfall am Damm: Pow-Datei laden (0x545d20), Objekt anlegen (0x5400b0, Position/Drehung aus 0x572660 bis
// 0x57267c, Skalierung 1), Bits 0x48 setzen und in +0x5d0 ablegen. Rückgabe wie EAX: neue Flags, ohne Objekt 0.
// FUNCTION: STTA 0x4ca760
uint32_t __cdecl c2m4_dam_waterfall_create_4ca760(void* p) {
    int out;
    file_load_dispatch_wrapper_545d20(str_at(0x573b24), display_get(), &out, 1.0f);
    uint32_t pos[8] = {dword_at_4c(0x572660), dword_at_4c(0x572664), dword_at_4c(0x572668), dword_at_4c(0x572670),
                       dword_at_4c(0x572674), dword_at_4c(0x572678), dword_at_4c(0x57267c), 0x3f800000};
    uint8_t* const r = dynamic_object_create_5400b0(global_5b7f14_get(), out, 0, 0, pos, 0);
    if (!r) return 0;
    bt_log(str_at(0x573b04));
    const uint32_t f = at<uint32_t>(r, 0xc) | 0x48;
    at<uint32_t>(r, 0xc) = f;
    at<uint8_t*>(p, 0x5d0) = r;
    return f;
}
RE_HOOK(0x4ca760, c2m4_dam_waterfall_create_4ca760, "83 ec 24 56 8d 44 24 04");

// C2M4: Kameracrew für den Streik: Bits 0xc00000 in +0x18 des Objekts zu +0x120 und der Objekte zu +0x124 + i * 4
// (Anzahl +0x130), 0x4f1fa0 auf die Knoten +0x138 bzw. +0x13c + i * 4, Bit 3 bzw. i in +8 merken, 0x225 an +0xcc der
// Objekte. Rückgabe wie EAX: Anzahl +0x130.
// FUNCTION: STTA 0x4c9d90
int __cdecl c2m4_camera_crew_strike_4c9d90(void* p) {
    bt_log(str_at(0x5739e0));
    uint8_t* const o = static_cast<uint8_t*>(send_11a_49ad60(at<int>(p, 0x120)));
    if (o) {
        at<uint32_t>(o, 0x18) |= 0xc00000;
        const int t = at<int>(p, 0x138);
        if (t) {
            unit_slot_assign_4f1fa0(t);
            at<uint32_t>(p, 8) |= 8;
        }
    }
    for (uint32_t i = 0; i < at<uint32_t>(p, 0x130); ++i) {
        uint8_t* const q = static_cast<uint8_t*>(send_11a_49ad60(at<int>(p, 0x124 + i * 4)));
        if (!q) continue;
        at<uint32_t>(q, 0x18) |= 0xc00000;
        input_dispatch(at<int>(q, 0xcc), 0x225, 0, 0);
        const int t = at<int>(p, 0x13c + i * 4);
        if (t) {
            unit_slot_assign_4f1fa0(t);
            at<uint32_t>(p, 8) |= 1u << (i & 31);
        }
    }
    return at<int>(p, 0x130);
}
RE_HOOK(0x4c9d90, c2m4_camera_crew_strike_4c9d90, "53 56 68 e0 39 57 00 e8 64 80 06 00");

// C2M4: Wasserfass: Instanz +0xc nach +0x24, Tabelleneintrag "waterDrum" suchen, Pow-Datei laden und Objekt anlegen, in
// +0x564 ablegen, +0x584 = 0, Werte (Eintrag +0x50 bis +0x5c) nach +0x574 bis +0x580, +0x568 = 1.0, +0x56c, +0x570 = 0.
// Rückgabe wie EAX: Eintrag +0x58 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x4c99b0
uint32_t __cdecl c2m4_water_drum_create_4c99b0(void* p) {
    at<uint8_t*>(p, 0x24) = table_instance_new_1f_51ba50(at<int>(p, 0xc), nullptr, 0);
    uint8_t* const e = reinterpret_cast<uint8_t*>(table_entry_by_name_51bb70(at<uint8_t*>(p, 0xc), str_at(0x5739b8)));
    if (!e) return 0;
    int out;
    file_load_dispatch_wrapper_545d20(str_at(0x573998), display_get(), &out, 1.0f);
    uint8_t* const r = dynamic_object_create_5400b0(global_5b7f14_get(), out, 0, 0, e + 0x44, 0);
    if (!r) return 0;
    bt_log(str_at(0x57397c));
    at<uint8_t*>(p, 0x564) = r;
    at<uint32_t>(p, 0x584) = 0;
    at<uint32_t>(p, 0x574) = at<uint32_t>(e, 0x50);
    at<uint32_t>(p, 0x578) = at<uint32_t>(e, 0x54);
    at<uint32_t>(p, 0x57c) = at<uint32_t>(e, 0x58);
    at<uint32_t>(p, 0x568) = 0x3f800000;
    at<uint32_t>(p, 0x56c) = 0;
    at<uint32_t>(p, 0x580) = at<uint32_t>(e, 0x5c);
    at<uint32_t>(p, 0x570) = 0;
    return at<uint32_t>(e, 0x58);
}
RE_HOOK(0x4c99b0, c2m4_water_drum_create_4c99b0, "53 56 8b 74 24 0c 57 6a 00 6a 00");

// C2M4: 6 Ausleger (Tabelle 0x571ec8, Einträge der Instanz +0x128): Objekt anlegen, Bit 0x8000000 setzen, in +0x338 + i
// * 4 ablegen und Felder setzen (Index 0; Wert 70.0 für i == 4, sonst 0.0; Bits 3). Instanz +0x128 nach +0x144.
// Rückgabe wie EAX: Ergebnis des letzten 0x5405b0, bzw. 0.
// FUNCTION: STTA 0x4c4b00
int __cdecl derrick_swing_arms_create_4c4b00(void* p) {
    at<uint8_t*>(p, 0x144) = table_instance_new_1f_51ba50(at<int>(p, 0x128), nullptr, 0);
    int ret = 0;
    for (uint32_t i = 0; i < 6; ++i) {
        char* const e = table_entry_by_name_51bb70(at<uint8_t*>(p, 0x128), at<const char*>(ptr_of(0x571ec8), i * 4));
        int out;
        file_load_dispatch_wrapper_545d20(str_at(0x572294), display_get(), &out, 1.0f);
        uint8_t* o = dynamic_object_create_5400b0(global_5b7f14_get(), out, 0, 0, e + 0x44, 0);
        at<uint8_t*>(p, 0x338 + i * 4) = o;
        at<uint32_t>(o, 0xc) |= 0x8000000;
        o = at<uint8_t*>(p, 0x338 + i * 4);
        ret = 0;
        if (o) {
            spw_field_set_float_scaled_5402d0(i == 4 ? at<uint8_t*>(p, 0x348) : o, 0, i == 4 ? 70.0f : 0.0f);
            spw_field_flags_or_540350(o, 0, 3);
            ret = spw_entries_set_fields_flags_5405b0(o, 0, 0xffffffffu, 0x53f5d0, 0, 3, 0x3f800000);
        }
    }
    return ret;
}
RE_HOOK(0x4c4b00, derrick_swing_arms_create_4c4b00, "53 56 57 8b 7c 24 10 6a 00 6a 00");

// ---- Paket w15_6: C2M4 (Farmen, Siedler, Ausleger, Ereignissymbole), C2M1 (Schneehügel), Schmelzbrücke
namespace {
auto* const locale_get_string = re::orig<const char* __cdecl(int)>(0x401730);
auto* const list_take_first_14_497330 = re::orig<void* __cdecl(void*)>(0x497330);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const slot_default_ac_4b1650 = re::orig<int __cdecl(int)>(0x4b1650);
auto* const noop_4c9850 = re::orig<void __cdecl(void*, uint32_t)>(0x4c9850);
auto* const global_5b7ec8_get = re::orig<int __cdecl()>(0x4edae0);
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const sound_effect_slots_init_4fa6d0 = re::orig<int __cdecl(void*, uint32_t)>(0x4fa6d0);
auto* const sound_effect_slot_add_4fa750 =
    re::orig<void __cdecl(void*, uint32_t, const float*, const float*, float)>(0x4fa750);
auto* const entries_set_callback_4fa860 = re::orig<void __cdecl(void*)>(0x4fa860);
auto* const list_push_back = re::orig<int __cdecl(void*, void*)>(0x53c0e0);
auto* const event_insert_type_field_5421a0 =
    re::orig<int __cdecl(void*, uint32_t, int, uint32_t, const void*)>(0x5421a0);
const float& g_float_55c2f0 = re::global<const float>(0x55c2f0);
const float& g_float_55c310 = re::global<const float>(0x55c310);
const float& g_volume_min = re::global<const float>(0x55c324);
const float& g_float_55c344 = re::global<const float>(0x55c344);
const float& g_scale_55c568 = re::global<const float>(0x55c568);
const float& g_float_55c570 = re::global<const float>(0x55c570);

// (r % 1000) * g_float_55c2f0 * (hi - lo) + lo, Reihenfolge wie im Original (x87, hier über double)
float rand_lerp_w156(int r, float lo, float hi) {
    return static_cast<float>(static_cast<double>(r % 1000) * g_float_55c2f0 * (static_cast<double>(hi) - lo) + lo);
}

// Ereignissymbol am Knoten name (Position +0x10, z + 0x55c354) über 0x4948e0 anlegen
int icon_at_node_w156(const void* name, uint32_t kind) {
    uint8_t* const n = foreach_result_488110(g_node_5d20fc, name);
    int v[3];
    v[0] = at<int>(n, 0x10);
    v[1] = at<int>(n, 0x14);
    const float z = at<float>(n, 0x18) + g_float_55c354;
    std::memcpy(&v[2], &z, 4);
    return world_icon_add_4948e0(kind, nullptr, nullptr, v, 0);
}
}  // namespace

// C2M4: fünf Feuer-Effektgruppen (je 0x18 Byte ab +0x200, je 25 Plätze): wenn 0x4fa6d0 die Gruppe neu anlegt (1), fünf
// Plätze an festen Punkten (Tabelle 0x571c78, Größe aus 0x571da4, z + Größe[1], je mit Staubeffekt 0x4c5010) und 20
// Plätze an Zufallspunkten im Quader der Tabelle 0x571c00 füllen. Rückgabe: EAX im Original nicht belegt.
// FUNCTION: STTA 0x4c4150
void __cdecl c2m4_fire_effect_groups_fill_4c4150(void* p) {
    for (uint32_t g = 0; g < 5; ++g) {
        uint8_t* const grp = static_cast<uint8_t*>(p) + 0x200 + g * 0x18;
        if (sound_effect_slots_init_4fa6d0(grp, 0x19) != 1) continue;
        float v[5];  // Größe (2), Position (3), Lage wie im Original
        const float* t = reinterpret_cast<const float*>(0x571c7c + g * 0x3c);
        const float* s = reinterpret_cast<const float*>(0x571da8 + g * 0x28);
        for (uint32_t i = 0; i < 5; ++i, t += 3, s += 2) {
            v[2] = t[-1];
            v[3] = t[0];
            std::memcpy(&v[0], s - 1, 4);
            std::memcpy(&v[1], s, 4);
            v[4] = t[1] + s[0];
            const int r = crt_rand_54e0bf();
            sound_effect_slot_add_4fa750(grp, i, v + 2, v, static_cast<float>(r % 16));
            effect_dust_1c13_4c5010(p, v + 2);
        }
        const float* const b = reinterpret_cast<const float*>(0x571c00 + g * 0x18);
        for (uint32_t i = 5; i < 0x19; ++i) {
            const float lo0 = b[0], lo1 = b[1], lo2 = b[2], hi0 = b[3], hi1 = b[4], hi2 = b[5];
            v[2] = rand_lerp_w156(crt_rand_54e0bf(), lo0, hi0);
            v[3] = rand_lerp_w156(crt_rand_54e0bf(), lo1, hi1);
            v[4] = rand_lerp_w156(crt_rand_54e0bf(), lo2, hi2);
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
RE_HOOK(0x4c4150, c2m4_fire_effect_groups_fill_4c4150, "83 ec 3c 8b 44 24 40 53 55 56 57");

// C2M4: fünf Ausleger-Zeitgeber (+0x180 aktiv, +0x194 Restzeit). Läuft einer ab: +0x158 = 1, Einheit +0x16c (0x11a)
// befreien (0x272, Sound 0x192, Bits 0x10e00000), Sprachmeldung je nach Zähler +0x1b0, fünf Nachrichten 0x1c14 aus
// +0x278, 0x936 an 0x5b7ec8, Effektgruppe abschalten, Zähler +0x1b0 verringern und als "%d %s" melden (bei 0: +0x154 =
// 2, Text, Bit 0x10 in +0x1b4), Sound +0x320 (bei 3 auch +0x334) stoppen, Ausleger aus Tabelle 0x571ee0 (bei 3 auch
// +0x348) mit Bit 8. Rückgabe: EAX im Original nicht belegt.
// FUNCTION: STTA 0x4c43a0
void __cdecl c2m4_derrick_timers_tick_4c43a0(void* p) {
    for (uint32_t i = 0; i < 5; ++i) {
        if (at<int>(p, 0x180 + i * 4) != 1) continue;
        const double t = static_cast<double>(at<float>(p, 0x194 + i * 4)) - static_cast<double>(frame_seconds_avg());
        at<float>(p, 0x194 + i * 4) = static_cast<float>(t);
        if (t >= g_volume_min) continue;  // NaN läuft wie im Original durch
        at<int>(p, 0x158 + i * 4) = 1;
        at<int>(p, 0x180 + i * 4) = 0;
        uint8_t* const u =
            static_cast<uint8_t*>(ptr_of(input_dispatch(global_5b7ec4_get(), 0x11a, at<int>(p, 0x16c + i * 4), 0)));
        if (u) {
            send_272_to_field_cc_4c4630(reinterpret_cast<int>(p), u);
            sound_play_slot_plain_4f4870(0x192, u + 0x20);
        }
        at<uint32_t>(u, 0x18) |= 0x10e00000;
        static const uint32_t speech[5] = {0x571f40, 0x571f58, 0x571f70, 0x571f88, 0x571fa0};
        const int k = 5 - at<int>(p, 0x1b0);
        if (k >= 0 && k < 5) send_1713_530c70(global_5b82c8_get(), static_cast<int>(speech[k]));
        for (uint32_t j = 0; j < 5; ++j) {
            int& m = at<int>(p, 0x278 + i * 0x14 + j * 4);
            message_queue_add_norc_5381f0(global_5b7ee4_get(), 0x1c14, m, 1);
            m = 0;
        }
        input_dispatch(global_5b7ec8_get(), 0x936, 0, 0);
        entries_set_callback_4fa860(static_cast<uint8_t*>(p) + 0x200 + i * 0x18);
        --at<int>(p, 0x1b0);
        const char* const word = locale_get_string(0x2e4);
        char* const text = static_cast<char*>(p) + 0x10;
        crt_sprintf(text, str_at(0x572150), at<int>(p, 0x1b0), word);
        send_72b_4add70(text, 1);
        if (at<int>(p, 0x1b0) == 0) {
            at<int>(p, 0x154) = 2;
            send_72b_4add70(locale_get_string_offset(0x2dd, 2), 1);
            at<uint32_t>(p, 0x1b4) |= 0x10;
        }
        const int ch = at<int>(p, 0x320 + i * 4);
        if (ch >= 0) {
            sample_stop_4f4c70(ch);
            at<int>(p, 0x320 + i * 4) = -1;
            if (i == 3 && at<int>(p, 0x334) >= 0) {
                sample_stop_4f4c70(at<int>(p, 0x334));
                at<int>(p, 0x334) = -1;
            }
        }
        if (at<int>(p, 0x338 + i * 4)) {
            const int arm = reinterpret_cast<const int*>(0x571ee0)[i];
            spw_field_flags_or_540350(at<void*>(p, 0x338 + arm * 4), 0, 8);
            if (i == 3 && at<void*>(p, 0x348)) spw_field_flags_or_540350(at<void*>(p, 0x348), 0, 8);
        }
    }
}
RE_HOOK(0x4c43a0, c2m4_derrick_timers_tick_4c43a0, "53 55 56 8b 74 24 10 57 33 ff");

// C2M4 "Initialise Event icons": +0xd8 bis +0xfc und +0x5d8 bis +0x5fc auf -1, Symbole an den Knoten SS3 (Art 4, nach
// +0xe0), SS5 (nach +0xe4) und den sechs HPad-Knoten (Zeigertabelle 0x572478, nach +0xe8), +0x600 und +0x604 = 0, dann
// 0x4c9fa0. Rückgabe wie EAX: Ergebnis von 0x4c9fa0.
// FUNCTION: STTA 0x4c75f0
int __cdecl c2m4_init_event_icons_4c75f0(void* p) {
    bt_log(str_at(0x573450));
    for (uint32_t k = 0; k < 10; ++k) at<int>(p, 0xd8 + k * 4) = -1;
    at<int>(p, 0xe0) = icon_at_node_w156(ptr_of(0x56dd80), 4);
    at<int>(p, 0xe4) = icon_at_node_w156(ptr_of(0x56fc4c), 0);
    for (uint32_t i = 0; i < 6; ++i)
        at<int>(p, 0xe8 + i * 4) = icon_at_node_w156(reinterpret_cast<const char* const*>(0x572478)[i], 0);
    for (uint32_t k = 0; k < 10; ++k) at<int>(p, 0x5d8 + k * 4) = -1;
    at<int>(p, 0x600) = 0;
    at<int>(p, 0x604) = 0;
    return c2m4_find_camera_nodes_4c9fa0(p);
}
RE_HOOK(0x4c75f0, c2m4_init_event_icons_4c75f0, "83 ec 0c 53 56 57 68 50 34 57 00");

// C2M4 "Initialising farm %d%s": Farmeintrag idx (0xac Byte ab +0x15c). flag == 1 (Abholung): Zustand 3, Bit 0x1000
// behalten, Beacon +0xe8 + idx * 4 markieren und 0x4c89a0(idx, 1). Sonst Eintrag leeren, Siedler anlegen (0x4c8a80),
// Zähler aus +0x30 übernehmen, 0x4c9850. Rückgabe wie EAX: Ergebnis von 0x4c89a0 bzw. 0. Name wie der Platzhalter beim
// Aufrufer 0x4c7ce0.
// FUNCTION: STTA 0x4c7e50
int __cdecl fn_4c7e50(int, void* p, uint32_t idx, int flag) {
    uint8_t* const e = static_cast<uint8_t*>(p) + 0x15c + idx * 0xac;
    bt_log(str_at(0x573628), idx + 1, flag ? str_at(0x573590) : str_at(0x5b188c));
    if (flag == 1) {
        const uint32_t f = (at<uint32_t>(e, 0) & 0x1000) | 1;
        at<int>(e, 4) = 0;
        at<uint32_t>(e, 0) = f;
        at<int>(e, 0x10) = 0;
        at<uint32_t>(e, 0x14) = 0x3fc00000;
        at<int>(e, 0x18) = 3;
        at<int>(e, 0x48) = -1;
        at<int>(e, 0x38) = at<int>(e, 0x34);
        at<int>(e, 0x3c) = 0;
        at<int>(e, 0x44) = -1;
        at<int>(e, 0x7c) = 0;
        list_set_flag1_5b7edc_494a90(at<int>(p, 0xe8 + idx * 4));
        return reinterpret_cast<int>(c2m4_farm_beacon_toggle_4c89a0(static_cast<int>(idx), 1));
    }
    at<int>(e, 0x18) = 1;
    at<int>(e, 0) = 0;
    at<int>(e, 4) = 0;
    at<int>(e, 8) = 0;
    at<int>(e, 0xc) = 0;
    at<int>(e, 0x10) = 0;
    at<uint32_t>(e, 0x14) = 0x3fc00000;
    at<int>(e, 0x48) = -1;
    at<int>(e, 0x4c) = -1;
    for (uint32_t k = 0; k < 5; ++k) {
        at<int>(e, 0x1c + k * 4) = 0;
        at<int>(e, 0x50 + k * 4) = -1;
    }
    at<int>(e, 0x30) = 0;
    at<int>(e, 0x34) = 0;
    at<int>(e, 0x38) = 0;
    at<int>(e, 0x3c) = 0;
    at<int>(e, 0x40) = 0;
    at<int>(e, 0x44) = -1;
    at<int>(e, 0x68) = 0;
    c2m4_farm_create_settlers_4c8a80(static_cast<uint8_t*>(p), static_cast<int>(idx));
    const int n = at<int>(e, 0x30);
    at<int>(e, 0x64) = 0;
    at<int>(e, 0x34) = n;
    at<int>(e, 0x3c) = n;
    at<int>(e, 0x6c) = 0;
    at<int>(e, 0x70) = 0;
    at<int>(e, 0x74) = 0;
    at<int>(e, 0x78) = 0;
    at<int>(e, 0x68) = 0;
    at<int>(e, 0x7c) = 0;
    at<int>(e, 0x80) = 0;
    for (uint32_t k = 0; k < 10; ++k) at<int>(e, 0x84 + k * 4) = 0;
    noop_4c9850(p, idx);
    return 0;
}
RE_HOOK(0x4c7e50, fn_4c7e50, "53 8b 5c 24 10 55 8b 6c 24 10");

// C2M4: Siedler id in Farm idx (Liste +0x1c, Anzahl +0x30) suchen; nicht gefunden: 0. Gefunden: Einheit (0x11a) zur
// Ruhe bringen (Bit 0x4000000 aus, 0x27b, 0x24b mit Nullvektor, 0x17, 0x1b, Feld +0xc4 auf 1/0/0, 0x225, 0x228). mode 2
// zählt +0x38, mode 3 zählt +0x3c (je bis +0x34, dann +4 = 0); bei 3 zusätzlich Sprachsound je Einheitentyp 0x6e bis
// 0x73 (Tabellen 0x572418/0x572430 im Wechsel) und 0x4b1650. Rückgabe 1.
// FUNCTION: STTA 0x4c8f90
int __cdecl c2m4_farm_settler_done_4c8f90(void* p, uint32_t idx, int id, int mode) {
    uint8_t* const e = static_cast<uint8_t*>(p) + 0x15c + idx * 0xac;
    const uint32_t n = at<uint32_t>(e, 0x30);
    uint32_t i = 0;
    while (i < n && at<int>(e, 0x1c + i * 4) != id) ++i;
    if (i >= n) return 0;
    uint8_t* const u = static_cast<uint8_t*>(send_11a_49ad60(id));
    int buf[6];  // Nullvektor (0x24b), Position der Einheit (Sound)
    if (u) {
        buf[3] = at<int>(u, 0x20);
        buf[4] = at<int>(u, 0x24);
        buf[5] = at<int>(u, 0x28);
        buf[0] = 0;
        buf[1] = 0;
        buf[2] = 0;
        at<uint32_t>(u, 0x18) &= 0xfbffffff;
        input_dispatch(at<int>(u, 0xcc), 0x27b, 0, 0);
        input_dispatch(at<int>(u, 0xcc), 0x24b, reinterpret_cast<int>(buf), 0);
        input_dispatch(at<int>(u, 0xc8), 0x17, 0, 0);
        input_dispatch(at<int>(u, 0xc8), 0x1b, 0, 0);
        at<uint32_t>(at<uint8_t*>(u, 0xc4), 0x54) = 0x3f800000;
        at<uint32_t>(at<uint8_t*>(u, 0xc4), 0x58) = 0;
        at<uint32_t>(at<uint8_t*>(u, 0xc4), 0x5c) = 0;
        input_dispatch(at<int>(u, 0xcc), 0x225, 1, 0);
        input_dispatch(at<int>(u, 0xcc), 0x228, 0, 0);
    }
    if (mode == 2) {
        const int c = ++at<int>(e, 0x38);
        if (c == at<int>(e, 0x34)) at<int>(e, 4) = 0;
        return 1;
    }
    if (mode != 3) return 1;
    const int c = ++at<int>(e, 0x3c);
    if (c == at<int>(e, 0x34)) at<int>(e, 4) = 0;
    int snd = -1;
    bool play = true;
    switch (at<int>(u, 0x1c)) {  // wie im Original ohne Prüfung auf u
        case 0x6e:
        case 0x70:
        case 0x72: {
            const uint32_t k = at<uint32_t>(p, 0x61c);
            snd = reinterpret_cast<const int*>(0x572418)[k];
            at<uint32_t>(p, 0x61c) = k + 1 >= 2 ? 0 : k + 1;
            break;
        }
        case 0x6f:
        case 0x71:
        case 0x73: {
            const uint32_t k = at<uint32_t>(p, 0x620);
            snd = reinterpret_cast<const int*>(0x572430)[k];
            at<uint32_t>(p, 0x620) = k + 1 >= 2 ? 0 : k + 1;
            break;
        }
        default:
            play = false;
            break;
    }
    if (play && snd != -1) sound_play_slot_plain_4f4870(snd, buf + 3);
    slot_default_ac_4b1650(global_5b7e90_field_94_4f0290());
    return 1;
}
RE_HOOK(0x4c8f90, c2m4_farm_settler_done_4c8f90, "8b 4c 24 08 83 ec 18");

// C2M4 "Settler %d screaming for farm %d": für den ersten Siedler der Farm idx ohne Ruf (+0x50 == -1) mit lebender
// Einheit einen Ruf (Tabellen 0x572408/0x572420 im Viererwechsel je Einheitentyp 0x6e bis 0x73) über 0x4c7860 starten,
// bei mode 1 an einem zufällig verschobenen Punkt der Tabelle 0x5724f0, sonst an der Einheit. Bei Erfolg +0x40 erhöhen
// und melden. Rückgabe wie EAX: Ergebnis von bt_log bzw. der Schleifenzähler.
// FUNCTION: STTA 0x4c9230
int __cdecl c2m4_settler_scream_4c9230(int a0, void* p, uint32_t idx, int mode) {
    uint8_t* const e = static_cast<uint8_t*>(p) + 0x15c + idx * 0xac;
    if (at<uint32_t>(e, 0x30) == 0) return 0;
    uint32_t i = 0;
    do {
        int& slot = at<int>(e, 0x50 + i * 4);
        const int id = at<int>(e, 0x1c + i * 4);
        uint8_t* u = nullptr;
        if (slot == -1 && id != 0 && (u = static_cast<uint8_t*>(send_11a_49ad60(id))) != nullptr) {
            const void* pos = u + 0x20;
            float v[3];
            if (mode == 1) {
                const float* const t = reinterpret_cast<const float*>(0x5724f0 + idx * 12);
                const float sx = (crt_rand_54e0bf() & 1) ? -1.0f : 1.0f;
                const int r0 = crt_rand_54e0bf();
                v[0] = static_cast<float>(static_cast<double>(r0) * g_float_55c4ac * sx * g_scale_55c568 + t[0]);
                const float sy = (crt_rand_54e0bf() & 1) ? -1.0f : 1.0f;
                const int r1 = crt_rand_54e0bf();
                std::memcpy(&v[2], &t[2], 4);
                v[1] = static_cast<float>(static_cast<double>(r1) * g_float_55c4ac * sy * g_scale_55c568 + t[1]);
                pos = v;
            }
            int snd = -1;
            bool play = true;
            switch (at<int>(u, 0x1c)) {
                case 0x6e:
                case 0x70:
                case 0x72: {
                    const uint32_t k = at<uint32_t>(p, 0x614);
                    snd = reinterpret_cast<const int*>(0x572408)[k];
                    at<uint32_t>(p, 0x614) = k + 1 >= 4 ? 0 : k + 1;
                    break;
                }
                case 0x6f:
                case 0x71:
                case 0x73: {
                    const uint32_t k = at<uint32_t>(p, 0x618);
                    snd = reinterpret_cast<const int*>(0x572420)[k];
                    at<uint32_t>(p, 0x618) = k + 1 >= 4 ? 0 : k + 1;
                    break;
                }
                default:
                    play = false;
                    break;
            }
            if (play && snd != -1) slot = sound_start_at_node_4c7860(a0, p, snd, nullptr, pos, 1);
            if (slot != -1) {
                ++at<int>(e, 0x40);
                return bt_log(str_at(0x5738ac), i + 1, idx + 1);
            }
        }
        ++i;
    } while (i < at<uint32_t>(e, 0x30));
    return static_cast<int>(i);
}
RE_HOOK(0x4c9230, c2m4_settler_scream_4c9230, "83 ec 1c 8b 4c 24 28 53 55 56");

// Schmelzbrücke which (0/1): Pow-Datei MeltingBridge1/2 laden, Objekt mit Lage aus +0x210 bzw. +0x230 (8 Werte)
// anlegen, nach +0x278 + which * 4, +0x280 = 0, Ereignis mit Rückruf 0x4cf510 und Kontext (p, +0x250 bzw. +0x254)
// eintragen, Bits 0x8000000, 0x40, 0x200, 0x2000000 setzen. Rückgabe wie EAX: neue Flags des Objekts.
// FUNCTION: STTA 0x4cf5b0
uint32_t __cdecl melting_bridge_create_4cf5b0(void* p, int which) {
    int xf[8] = {0, 0, 0, 0, 0, 0x3f800000, 0, 0x3f800000};
    int out;
    const uint8_t* src;
    if (which == 0) {
        file_load_dispatch_wrapper_545d20(str_at(0x574900), display_get(), &out, 1.0f);
        src = static_cast<uint8_t*>(p) + 0x210;
    } else {
        file_load_dispatch_wrapper_545d20(str_at(0x5748e0), display_get(), &out, 1.0f);
        src = static_cast<uint8_t*>(p) + 0x230;
    }
    std::memcpy(xf, src, sizeof xf);
    at<uint8_t*>(p, 0x278 + which * 4) = dynamic_object_create_5400b0(global_5b7f14_get(), out, 0, 0, xf, 0);
    at<int>(p, 0x280) = 0;
    int ctx[2];
    ctx[0] = reinterpret_cast<int>(p);
    ctx[1] = which == 0 ? at<int>(p, 0x250) : at<int>(p, 0x254);
    event_insert_type_field_5421a0(at<void*>(p, 0x278 + which * 4), 0, at<int>(p, 0x280), 0x4cf510, ctx);
    at<uint32_t>(at<uint8_t*>(p, 0x278 + which * 4), 0xc) |= 0x8000000;
    at<uint32_t>(at<uint8_t*>(p, 0x278 + which * 4), 0xc) |= 0x40;
    at<uint32_t>(at<uint8_t*>(p, 0x278 + which * 4), 0xc) |= 0x200;
    return at<uint32_t>(at<uint8_t*>(p, 0x278 + which * 4), 0xc) |= 0x2000000;
}
RE_HOOK(0x4cf5b0, melting_bridge_create_4cf5b0, "83 ec 28 53 55 8b 6c 24 38");

// C2M1: Schneehügel idx (0 bis 8): Pow-Datei ice1-01 bis ice4-01 (Sprungtabelle 0x4cf88c) laden, Objekt am Ursprung
// anlegen und nach +0x300 + idx * 4; Fehler: Logzeile. Sonst Listeneintrag aus 0x122 mit dem Objekt an die Liste +0x324
// hängen und Bits 0x200, 0x40, 0x8000000 setzen. Rückgabe wie EAX: neue Flags bzw. Ergebnis von bt_log. Name wie der
// Platzhalter beim Aufrufer 0x4cf700.
// FUNCTION: STTA 0x4cf720
int __cdecl fn_4cf720(int pi, uint32_t idx) {
    uint8_t* const p = static_cast<uint8_t*>(ptr_of(pi));
    at<int>(p, 0x300 + idx * 4) = 0;
    static const uint32_t names[9] = {0x57499c, 0x57499c, 0x57499c, 0x574984, 0x574984,
                                      0x57496c, 0x57496c, 0x574954, 0x574954};
    char path[100];
    if (idx <= 8)
        std::memcpy(path, str_at(names[idx]), 24);
    else
        path[0] = 0;  // im Original uninitialisiert, kommt beim Aufrufer 0x4cf700 nicht vor
    int out;
    file_load_dispatch_wrapper_545d20(path, display_get(), &out, 1.0f);
    const int xf[8] = {0, 0, 0, 0, 0, 0, 0x3f800000, 0x3f800000};
    uint8_t* const o = dynamic_object_create_5400b0(global_5b7f14_get(), out, 0, 0, xf, 0);
    at<uint8_t*>(p, 0x300 + idx * 4) = o;
    if (!o) return bt_log(str_at(0x574920));
    void* const n = list_take_first_14_497330(send_122_49ab00());
    if (n) {
        at<uint8_t*>(n, 8) = at<uint8_t*>(p, 0x300 + idx * 4);
        list_push_back(p + 0x324, n);
    }
    at<uint32_t>(at<uint8_t*>(p, 0x300 + idx * 4), 0xc) |= 0x200;
    at<uint32_t>(at<uint8_t*>(p, 0x300 + idx * 4), 0xc) |= 0x40;
    return static_cast<int>(at<uint32_t>(at<uint8_t*>(p, 0x300 + idx * 4), 0xc) |= 0x8000000);
}
RE_HOOK(0x4cf720, fn_4cf720, "81 ec 88 00 00 00 53");

// ---- Paket w16_5: C2M4-Farmereignisse, Eisblöcke, Effekt an Tabelle 0x573be0, Requisiten zurücksetzen
namespace {
auto* const grid_visit_collect_4f1610 = re::orig<int __cdecl(const float*, float, uint32_t, uint32_t, int)>(0x4f1610);
auto* const pow_slot_set_first_free_4587e0 = re::orig<int __cdecl(int, const void*, unsigned)>(0x4587e0);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(uint8_t*, uint8_t*, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const global_5b7ecc_get = re::orig<int __cdecl()>(0x4f0030);
const float& const_55c514 = re::global<const float>(0x55c514);
const float& g_float_55c358 = re::global<const float>(0x55c358);
}  // namespace

// Ereignis ev für Farm idx (Block p+0x15c + idx * 0xac): Leuchtfeuer (2), Dialog SS8 (8), Landungsschiff Start,
// gelandet, Tür, Abflug (0x20/0x40/0x80/0x100), Kuppel an/aus (0x400/0x800), Nähe-Prüfung (0x8000, setzt Bit
// 0x10000), Siedlerschrei (0x20000, neue Wartezeit +0x14). Bytetabelle 0x4c8708 und Sprungtabelle 0x4c86f0 aus der
// Exe gelesen. Rückgabe EAX wie im Original je Zweig (Ergebnis des letzten Aufrufs, alter Zustand +0x18, ev - 2
// oder ev).
// FUNCTION: STTA 0x4c83f0
int __cdecl c2m4_farm_event_4c83f0(int a0, uint8_t* p, uint32_t ev, int idx) {
    uint32_t* const f = reinterpret_cast<uint32_t*>(p + 0x15c + idx * 0xac);
    int r;
    switch (ev) {
        case 2: {
            bt_log(w_str(0x573778), idx + 1);
            f[0] |= 2;
            const int ch = sound_start_at_node_4c7860(a0, p, 0x31f, reinterpret_cast<const void* const*>(0x572478)[idx],
                                                      nullptr, 0);
            f[0x12] = ch;
            bt_log(w_str(0x57374c), idx + 1, ch);
            list_clear_flag1_5b7edc_494ad0(at(p, 0xe8 + idx * 4));
            r = static_cast<int>(f[6]);
            if (r == 3) f[6] = 2;
            f[1] = 0;
            return r;
        }
        case 8:
            bt_log(w_str(0x5736ec));
            f[0] |= 8;
            sample_stop_send_1713_4c7800(a0, p, 0x5723b0);
            r = camera_event_init_4c9f50(reinterpret_cast<int>(p));
            f[1] = 0;
            return r;
        case 0x20:
            bt_log(w_str(0x57372c), idx + 1);
            f[0] |= 0x20;
            r = c2m4_farm_ship_arrive_4c8790(p, idx);
            f[1] = 0;
            return r;
        case 0x40:
            bt_log(w_str(0x572bc0), idx + 1);
            f[0] |= 0x40;
            if (f[0x12] != 0xffffffffu) {
                sample_stop_4f4c70(static_cast<int>(f[0x12]));
                f[0x12] = 0xffffffffu;
            }
            r = static_cast<int>(f[6]);
            if (r == 0 || r == 1) r = reinterpret_cast<int>(c2m4_farm_trigger_toggle_4c8930(idx, 1));
            f[1] = 0;
            return r;
        case 0x80:
            bt_log(w_str(0x573708), idx + 1);
            f[0] |= 0x80;
            r = c2m4_ship_pad_init_4c88b0(reinterpret_cast<int>(p), idx);
            f[1] = 0;
            return r;
        case 0x100:
            bt_log(w_str(0x5736cc), idx + 1);
            f[0] |= 0x100;
            r = c2m4_farm_dropship_takeoff_4c8820(p, idx);
            f[1] = 0;
            return r;
        case 0x400:
            bt_log(w_str(0x57368c), idx + 1);
            f[0] |= 0x1400;
            c2m4_farm_dome_enable_4c9690(a0, p, idx);
            c2m4_farm_trigger_toggle_4c8930(idx, 0);
            r = reinterpret_cast<int>(c2m4_farm_landing_zone_toggle_4c8a10(idx, 0));
            f[1] = 0;
            return r;
        case 0x800:
            bt_log(w_str(0x5736ac), idx + 1);
            f[0] |= 0x800;
            c2m4_farm_dome_disable_4c9730(a0, p, idx);
            r = reinterpret_cast<int>(c2m4_farm_landing_zone_toggle_4c8a10(idx, 1));
            f[1] = 0;
            return r;
        case 0x8000: {
            const int hit = grid_visit_collect_4f1610(reinterpret_cast<const float*>(0x5724f0 + idx * 12), 30.0f,
                                                      0x400000, 0x10140cc, 1);
            uint32_t v = f[0];
            v = hit == 1 ? (v | 0x10000u) : (v & 0xfffeffffu);
            f[1] = 0;
            f[0] = v;
            return static_cast<int>(v);
        }
        case 0x20000:
            c2m4_settler_scream_4c9230(a0, p, idx, 1);
            f[4] = 0;
            r = crt_rand_54e0bf();
            reinterpret_cast<float*>(f)[5] = static_cast<float>(r) * g_float_55c4ac * const_55c514 + g_float_55c354;
            return r;
        default:
            return static_cast<int>(ev < 0x100 ? ev - 2 : ev);
    }
}
RE_HOOK(0x4c83f0, c2m4_farm_event_4c83f0, "53 55 56 57 8b 7c 24 20");

// Neun Eisblöcke "IceBlock1-01" bis "IceBlock4-02" (0x5748d0 abwärts in 0x10-Schritten) suchen und die Position
// (0x1c1b) in die Objekte p+0x300 + i * 4 an +0x18 schreiben. Suchvektor und Fund bleiben über die Aufrufe stehen
// wie im Original. Rückgabe EAX des letzten Blocks: 0 oder die z-Koordinate (Bits).
// FUNCTION: STTA 0x4cdd00
int __cdecl ice_blocks_update_pos_4cdd00(uint8_t* p) {
    void* found = nullptr;
    float scale[3] = {1.0f, 1.0f, 1.0f};
    int r = 0;
    for (int i = 0; i < 9; ++i) {
        r = obj_nearest_by_name8_54ad00(global_5b7f14_get(), w_str(0x5748d0 - i * 0x10), scale, &found);
        if (!r) continue;
        r = reinterpret_cast<int>(found);
        if (!r) continue;
        uint8_t* const o = at<uint8_t*>(at<uint8_t*>(found, 8), 0xc8);
        r = reinterpret_cast<int>(o);
        if (!o) continue;
        const int* const v = reinterpret_cast<const int*>(input_dispatch(at(o, 0xcc), 0x1c1b, 0, 0));
        uint8_t* const dst = at<uint8_t*>(p, 0x300 + i * 4);
        at(dst, 0x18) = v[0];
        at(dst, 0x1c) = v[1];
        r = v[2];
        at(dst, 0x20) = r;
    }
    return r;
}
RE_HOOK(0x4cdd00, ice_blocks_update_pos_4cdd00, "83 ec 10 8d 44 24 00 56");

// Effekt an Punkt idx der Tabelle 0x573be0: zufälliger Ton 0x315 bis 0x319 (crt_rand modulo 5, Sprungtabelle
// 0x4ce424 aus der Exe), drei Einträge über 0x4587e0 an p+0x354, drei Listeneinträge (p+0x368, p+0x360) und
// Nachricht 0x637. Nicht geschriebene Felder der Stapelblöcke sind im Original uninitialisiert, hier 0. Rückgabe
// EAX = input_dispatch.
// FUNCTION: STTA 0x4ce0d0
int __cdecl effect_spawn_at_573be0_4ce0d0(uint8_t* p, int idx, uint32_t power) {
    const int rnd = crt_rand_54e0bf() % 5;
    if (static_cast<uint32_t>(rnd) <= 4)
        sound_play_slot_plain_4f4870(0x315 + rnd, reinterpret_cast<const void*>(0x573be0 + idx * 12));
    const float* const t = reinterpret_cast<const float*>(0x573be0 + idx * 12);
    int s[21] = {};
    s[0] = at(p, 0x74);
    s[1] = 3;
    s[3] = 0x3f99999a;  // 1.2f
    s[5] = 0x3fc00000;  // 1.5f
    s[7] = 10;
    s[8] = 0x40200000;   // 2.5f
    s[9] = 0x41c80000;   // 25.0f
    s[10] = 0x42c80000;  // 100.0f
    s[11] = 0xef;
    std::memcpy(&s[16], t, 8);
    at<float>(s, 0x48) = t[2] + g_float_55c354;
    s[19] = static_cast<int>(power);
    s[20] = 0;
    at<float>(s, 8) = static_cast<float>(power);  // FILD qword (power, 0)
    pow_slot_set_first_free_4587e0(at(p, 0x354), s, 5);
    s[7] = 0x1e;
    s[11] = 0x208;
    s[9] = 0x41700000;  // 15.0f
    std::memcpy(&s[16], t, 8);
    s[8] = 0x40400000;  // 3.0f
    at<float>(s, 0x48) = t[2] - g_float_55c358;
    pow_slot_set_first_free_4587e0(at(p, 0x354), s, 5);
    s[7] = 0x1e;
    s[11] = 0x208;
    s[9] = 0x41700000;  // 15.0f
    std::memcpy(&s[16], t, 8);
    s[8] = 0x3f800000;  // 1.0f
    at<float>(s, 0x48) = t[2] + g_float_55c358;
    pow_slot_set_first_free_4587e0(at(p, 0x354), s, 5);
    int e[7] = {};
    std::memcpy(e, t, 8);
    at<float>(e, 8) = t[2] + g_float_55c344;
    e[6] = 0x3f800000;  // 1.0f
    // 20.0f, 20.0f, 1.0f, ohne Farbe, Flags 0x180888
    list_d0_add_entry_538f00(global_5b7f14_get(), at<uint8_t*>(p, 0x368), e, 0x41a00000, 0x41a00000, 0x3f800000,
                             nullptr, 0x180888);
    list_d0_add_entry_538f00(global_5b7f14_get(), at<uint8_t*>(p, 0x360), e, 0x41a00000, 0x41a00000, 0x3f800000,
                             nullptr, 0x180888);
    at<float>(e, 8) = at<float>(e, 8) + g_float_55c340;
    list_d0_add_entry_538f00(global_5b7f14_get(), at<uint8_t*>(p, 0x360), e, 0x41c80000, 0x41c80000, 0x3f800000,
                             nullptr, 0x180888);
    int g[8] = {};
    std::memcpy(g, t, 12);
    g[3] = 0x3f333333;  // 0.7f
    g[4] = 0x3f800000;  // 1.0f
    g[5] = 1;
    g[6] = 0x42c80000;  // 100.0f
    g[7] = 0x32;
    return input_dispatch(global_5b7ecc_get(), 0x637, reinterpret_cast<int>(g), 0);
}
RE_HOOK(0x4ce0d0, effect_spawn_at_573be0_4ce0d0, "81 ec 90 00 00 00 56 57");

// Variante +0x1f4 (0, 1, 2) wählt den Knotennamen "SS11"/"SS12"/"SS13" (0x5746e4/0x574710/0x574718) und speichert
// den Fund an +0x2cc; setzt +0x2c8 = 1, +0x24 = 6, +0x18 = 0, schickt 0x342/0x346/0x345/0x344 an die Objekte
// +0x298 bis +0x2a4 und 0x344/0x342 an +0x2bc bis +0x2c4, zuletzt 0x317 über 0x49ad10. Bei anderer Variante ist
// der Name im Original uninitialisiert, hier leer. Rückgabe EAX = send_127_49ad10.
// FUNCTION: STTA 0x4cec70
int __cdecl props_reset_by_variant_4cec70(uint8_t* p) {
    char name[0x100] = {};
    const int16_t v = at<int16_t>(p, 0x1f4);
    if (v == 0) {
        std::memcpy(name, reinterpret_cast<const void*>(0x5746e4), 4);
        name[4] = *reinterpret_cast<const char*>(0x5746e8);
    }
    if (v == 1) {
        std::memcpy(name, reinterpret_cast<const void*>(0x574710), 4);
        name[4] = *reinterpret_cast<const char*>(0x574714);
    }
    if (v == 2) {
        std::memcpy(name, reinterpret_cast<const void*>(0x574718), 4);
        name[4] = *reinterpret_cast<const char*>(0x57471c);
    }
    at<uint8_t*>(p, 0x2cc) = foreach_result_488110(g_node_5d20fc, name);
    at(p, 0x2c8) = 1;
    at(p, 0x24) = 6;
    at(p, 0x18) = 0;
    const int comp = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);  // "Computer"
    for (int i = 0; i < 4; ++i) {
        const int off = 0x298 + i * 4;
        if (!at(p, off)) continue;
        input_dispatch(at(at<uint8_t*>(p, off), 0xcc), 0x342, 0, 0);
        input_dispatch(at(at<uint8_t*>(p, off), 0xcc), 0x346, 0x14, 2);
        input_dispatch(at(at<uint8_t*>(p, off), 0xcc), 0x345, 1000, 2);
        input_dispatch(at(at<uint8_t*>(p, off), 0xcc), 0x344, 0, 0);
    }
    for (int i = 0; i < 3; ++i) {
        const int off = 0x2bc + i * 4;
        if (!at(p, off)) continue;
        input_dispatch(at(at<uint8_t*>(p, off), 0xcc), 0x344, 0, 0);
        input_dispatch(at(at<uint8_t*>(p, off), 0xcc), 0x342, 0, 0);
    }
    return send_127_49ad10(0x1a, at(reinterpret_cast<uint8_t*>(comp), 8), 0x317, at(p, 0x2cc), 0);
}
RE_HOOK(0x4cec70, props_reset_by_variant_4cec70, "81 ec 00 01 00 00 56");

namespace {
auto* const list_entry_clear_flag20_4f9c90 = re::orig<int __cdecl(int)>(0x4f9c90);
auto* const height_raise_z_4fc030 = re::orig<void __cdecl(float*)>(0x4fc030);
const float& g_float_55c380 = re::global<const float>(0x55c380);
const float& g_float_55c3bc = re::global<const float>(0x55c3bc);
const float& g_float_55c4e4 = re::global<const float>(0x55c4e4);
const float& g_float_55c550 = re::global<const float>(0x55c550);
const float& g_float_55c564 = re::global<const float>(0x55c564);
}  // namespace
int __cdecl fn_4c6c40(int, void*, uint32_t);  // Nachbau unten (Welle 19)

// C2M4: Missionsablauf nach Zustand +0xd0 (0: Start 0x4c6bd0; 1 bis 7 und 9: Ereignisse über 0x4c6c40 nach Flags in *p,
// Zeit +0xc4, Nähe 0x4f1610/0x4caa00, Farmen +0x15c (Bit 0 je 0xac Byte), Zeit +0xc8 und Truppenzählung; 8: Zustand 9).
// Sprungtabelle 0x4c6ba8 aus der Exe gelesen. Rückgabe: Ergebnis des letzten Aufrufs, sonst 0 (im Original Restwert in
// EAX).
// FUNCTION: STTA 0x4c6760
int __cdecl c2m4_update_4c6760(int a, uint32_t* p) {
    uint8_t* const b = reinterpret_cast<uint8_t*>(p);
    auto t = [b] { return at<float>(b, 0xc4); };
    auto ev = [a, p](uint32_t e) { return fn_4c6c40(a, p, e); };
    const uint32_t state = p[0x34];
    int r = 0;
    uint32_t f;
    switch (state) {
        case 0:
            return c2m4_begin_mission_4c6bd0(a, p);
        case 1:
            f = p[0];
            if (!(f & 8) && (f & 0x10) && (f & 4) && t() > g_float_55c344 &&
                grid_visit_collect_4f1610(reinterpret_cast<const float*>(b + 0x9c), 40.0f, 0x400000, 0x10140cc, 1) == 0)
                return ev(8);
            return 0;
        case 2:
            f = p[0];
            if (!(f & 0x40) && (f & 0x20) && t() > g_float_55c3bc) return ev(0x40);
            return 0;
        case 3:
            f = p[0];
            if (!(f & 0x200) && (f & 0x100) && t() > g_float_55c3ec) r = ev(0x200);
            f = p[0];
            if (!(f & 0x1000) && (f & 0x200) && t() > g_float_55c380) return ev(0x1000);
            return r;
        case 4:
            f = p[0];
            if (!(f & 0xc00) && (f & 0x200) && t() > g_float_55c3b0) r = ev(0x400);
            f = p[0];
            if (!(f & 0x2000) && t() > g_float_55c310) r = ev(0x2000);
            f = p[0];
            if (!(f & 0x4000) && (f & 0x200) && obj_120_within_radius_4caa00(p) == 1) r = ev(0x4000);
            f = p[0];
            if (!(f & 0x80000) && (f & 0x8000) && t() > g_float_55c550) r = ev(0x80000);
            f = p[0];
            if (!(f & 1) && !(f & 0x100000) && (f & 0x80000) && t() > g_float_55c344) r = ev(0x100000);
            f = p[0];
            if ((f & 0x8000) && !(f & 0x10000)) return obj_120_toggle_20000_4ca4e0(p, 0);
            return r;
        case 5:
            if (!(p[0] & 0x200000) && t() > g_float_55c310) return ev(0x200000);
            return 0;
        case 6:
            f = p[0];
            if (!(f & 0x1000000) && at(b, 0x154) == 6 && t() > g_float_55c344) r = ev(0x1000000);
            f = p[0];
            if (!(f & 0x2000000) && (f & 0x1000000) && t() > g_float_55c310) r = ev(0x2000000);
            f = p[0];
            if (!(f & 1) && !(f & 0x400000) && (f & 0x2000000) && t() > g_float_55c344) return ev(0x400000);
            return r;
        case 7:
        case 9:
            if (!(p[0] & 0x800000)) {
                int n = 0;
                for (int i = 0; i < 6; ++i)
                    if (!(at<uint8_t>(b, 0x15c + i * 0xac) & 1)) ++n;
                if (n == 6) r = ev(0x800000);
            }
            if (at<uint32_t>(b, 0x158) != 0) {
                const float s = frame_seconds_get() + at<float>(b, 0xc8);
                at<float>(b, 0xc8) = s;
                if (!(p[0] & 1) && at(b, 0x11c) == -1 && s > g_float_55c564) r = ev(0x4000000);
            }
            f = p[0];
            if (!(f & 0x40000000) && (f & 0x20000000)) {
                uint8_t* const s = send_11b_49adc0();
                if (s && unit_count_flag_filter_497ba0(at(s, 8), 0x1004000, 0x10000000) == 0) r = ev(0x40000000);
            }
            f = p[0];
            if (!(f & 0x80000000) && (f & 0x40000000) && t() > g_float_55c570) return ev(0x80000000);
            return r;
        case 8:
            p[0x34] = 9;
            return 8;
        default:
            return static_cast<int>(state);
    }
}
RE_HOOK(0x4c6760, c2m4_update_4c6760, "56 8b 74 24 0c 57 8b 86 d0 00 00 00");

// C2M4: Farm idx (Block f = p+0x15c + idx * 0xac) fortschreiben: Zeit f+4 um die Bildzeit erhöhen, dann nach Zustand
// f+0x18 Ereignisse 0x4c83f0 (0x8 bis 0x20000) und Siedlerfreigaben 0x4c8ca0 auslösen (Zähler f+0x34 gesamt,
// f+0x38/f+0x3c freigegeben, Grenze 0x55c358 beim letzten, sonst 1.0); Zustand 4: Farm abgeschaltet (Bit 0 löschen);
// ungültiger Zustand: Fehlerlog. Sprungtabelle 0x4c83d0 aus der Exe gelesen. Rückgabe EAX: Ergebnis des letzten Aufrufs
// bzw. neue Flags.
// FUNCTION: STTA 0x4c7f90
int __cdecl c2m4_farm_update_4c7f90(int a0, uint8_t* p, int idx) {
    uint32_t* const f = reinterpret_cast<uint32_t*>(p + 0x15c + idx * 0xac);
    float* const ff = reinterpret_cast<float*>(f);
    const float t = frame_seconds_get() + ff[1];
    ff[1] = t;
    // FLD Grenze, FCOMP Zeit, TEST AH,1: auch bei NaN wahr
    auto due = [f, ff](uint32_t n) {
        const float lim = n == f[0xd] ? g_float_55c358 : g_float_one;
        return !(lim >= ff[1]);
    };
    auto ev = [a0, p, idx](uint32_t e) { return c2m4_farm_event_4c83f0(a0, p, e, idx); };
    int r = 0;
    switch (f[6]) {
        case 0: {
            if (!(f[0] & 4) && (f[0] & 0x40) &&
                target_in_range_4f16d0(at(p, 0x120), reinterpret_cast<const int*>(0x572478)[idx], nullptr, 20.0f) ==
                    1) {
                list_clear_flag1_5b7edc_494ad0(at(p, 0xe8 + idx * 4));
                list_entry_clear_flag20_4f9c90(at(p, 0x100));
                ev(0x80);
                f[0] |= 4;
            }
            const uint32_t fl = f[0];
            if (!(fl & 0x10) && f[0xf] != 0 && (fl & 0x80) && due(f[0xf])) {
                r = c2m4_farm_release_settler_4c8ca0(p, idx, 1, 0, 1);
                f[1] = 0;
            }
            if (!(f[0] & 8) && f[0xf] == 0 && ff[1] > g_float_55c358) {
                ev(8);
                r = reinterpret_cast<int>(c2m4_farm_trigger_toggle_4c8930(idx, 1));
            }
            if (f[0xf] != 0 && (f[0] & 0x10) && ff[1] > g_float_one) {
                r = c2m4_farm_release_settler_4c8ca0(p, idx, 0, 1, 1);
                f[1] = 0;
            }
            if (!(f[0] & 0x100) && f[0xf] == 0 && ff[1] > g_float_55c344) r = ev(0x100);
            break;
        }
        case 1:
            if (!(f[0] & 0x20) && (f[0] & 2) && t > g_float_55c3ec) r = ev(0x20);
            if (!(f[0] & 0x80) && (f[0] & 0x40) && ff[1] > g_float_55c358) r = ev(0x80);
            if (f[0xf] != 0 && (f[0] & 0x80) && due(f[0xf])) {
                r = c2m4_farm_release_settler_4c8ca0(p, idx, 1, 1, 1);
                f[1] = 0;
            }
            if (!(f[0] & 0x100) && f[0xf] == 0 && ff[1] > g_float_55c344) r = ev(0x100);
            break;
        case 2: {
            if (!(f[0] & 0x20) && (f[0] & 2) && t > g_float_55c3ec) r = ev(0x20);
            if (!(f[0] & 0x80) && (f[0] & 0x40) && ff[1] > g_float_55c358) r = ev(0x80);
            if (!(f[0] & 0x800) && (f[0] & 0x80) && ff[1] > g_float_55c358) r = ev(0x800);
            const uint32_t n = f[0xe];
            if (n != 0 && !(f[0] & 0x1000) && (f[0] & 0x80) && due(n)) {
                r = c2m4_farm_release_settler_4c8ca0(p, idx, 1, 2, 0);
                f[1] = 0;
            }
            if (!(f[0] & 0x100) && f[0xf] == f[0xd] && ff[1] > g_float_55c344) {
                ev(0x100);
                f[0] |= 0x40000;
                f[6] = 4;
                return static_cast<int>(f[0]);
            }
            return r;
        }
        case 3:
            ff[4] = frame_seconds_get() + ff[4];
            if (ff[1] > g_float_55c4e4) r = ev(0x8000);
            if (f[0x10] < f[0xd] && (at<uint32_t>(p, 0) & 0x10000) && ff[4] > ff[5]) return ev(0x20000);
            return r;
        case 4:
            bt_log(w_str(0x573674), idx + 1);  // "C2M4: Farm %d disabled"
            f[0] &= ~1u;
            return static_cast<int>(f[0]);
        default:
            return bt_log(w_str(0x573648), f[6]);  // "C2M4: ERROR - Invalid Farm object state ..."
    }
    // Zustände 0 und 1: alle Siedler freigegeben, Zeit abgelaufen -> Kuppel (0x400, nur mit Siedlern), Zustand 4
    const uint32_t total = f[0xd];
    if (!(f[0] & 0x400) && f[0xe] == total && ff[1] > g_float_55c358) {
        if (total != 0) r = ev(0x400);
        f[6] = 4;
    }
    return r;
}
RE_HOOK(0x4c7f90, c2m4_farm_update_4c7f90, "53 55 56 57 8b 7c 24 1c");

// Effekte am Punkt idx der Tabelle 0x573c20 (12 Byte je Punkt): Objekt 0x4f mit Besitzer "Computer" über Nachricht
// 0x113 anlegen (Höhe per 0x4fc030), acht Nachrichten 0x1c13 mit zufällig versetzten Punkten an dessen +0xcc, vier
// list_d0-Einträge auf o+0x368/o+0x360 (Größe 20, dann 25 mit z + 0x55c358) und Sound 0x2c0. Rückgabe EAX = Ergebnis
// von 0x4f4870.
// FUNCTION: STTA 0x4ce440
int __cdecl effects_at_point_573c20_4ce440(uint8_t* o, int idx) {
    const int comp = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);  // "Computer"
    const int* const pt = reinterpret_cast<const int*>(0x573c20 + idx * 12);
    const float* const ptf = reinterpret_cast<const float*>(pt);
    int msg[16] = {};
    msg[0] = 0x4f;
    msg[1] = at(reinterpret_cast<void*>(comp), 8);
    msg[2] = pt[0];
    msg[3] = pt[1];
    msg[4] = pt[2];
    msg[8] = comp + 0xc;
    msg[10] = 1;
    msg[11] = 0x3f800000;  // 1.0
    height_raise_z_4fc030(reinterpret_cast<float*>(&msg[2]));
    uint8_t* const obj = dispatch_113_49ade0(msg, 0);
    int m[10] = {};
    float* const mf = reinterpret_cast<float*>(m);
    m[0] = pt[0];
    m[1] = pt[1];
    m[2] = pt[2];
    mf[4] = 1000.0f;
    mf[5] = 50.0f;
    mf[6] = 10.0f;
    auto send = [obj, &m] { input_dispatch(at(obj, 0xcc), 0x1c13, reinterpret_cast<int>(m), 0); };
    mf[0] = static_cast<float>(crt_rand_54e0bf() % 6) + ptf[0];
    mf[3] = 5.0f;
    send();
    mf[0] = ptf[0] - static_cast<float>(crt_rand_54e0bf() % 6);
    mf[3] = 8.0f;
    send();
    mf[1] = static_cast<float>(crt_rand_54e0bf() % 6) + ptf[1];
    mf[3] = 5.0f;
    send();
    mf[1] = ptf[1] - static_cast<float>(crt_rand_54e0bf() % 6);
    mf[3] = 5.0f;
    send();
    mf[0] = static_cast<float>(crt_rand_54e0bf() % 4) + ptf[0];
    mf[1] = ptf[1] - static_cast<float>(crt_rand_54e0bf() % 6);
    mf[3] = 5.0f;
    send();
    mf[0] = static_cast<float>(crt_rand_54e0bf() % 4) + ptf[0];
    mf[1] = static_cast<float>(crt_rand_54e0bf() % 6) + ptf[1];
    mf[3] = 8.0f;
    send();
    mf[0] = ptf[0] - static_cast<float>(crt_rand_54e0bf() % 4);
    mf[1] = static_cast<float>(crt_rand_54e0bf() % 6) + ptf[1];
    mf[3] = 8.0f;
    send();
    mf[0] = ptf[0] - static_cast<float>(crt_rand_54e0bf() % 4);
    mf[3] = 5.0f;
    send();
    int v[7] = {pt[0], pt[1], pt[2], 0, 0, 0, 0x3f800000};  // Punkt, drei Nullen, 1.0
    // Größe als Bitmuster: 20.0f = 0x41a00000, 25.0f = 0x41c80000; 1.0f, ohne Farbe, Flags 0x180888
    auto add = [&v](uint8_t* tex, int size) {
        list_d0_add_entry_538f00(global_5b7f14_get(), tex, v, size, size, 0x3f800000, nullptr, 0x180888);
    };
    add(at<uint8_t*>(o, 0x368), 0x41a00000);
    add(at<uint8_t*>(o, 0x360), 0x41a00000);
    at<float>(v, 8) = at<float>(v, 8) + g_float_55c358;
    add(at<uint8_t*>(o, 0x360), 0x41c80000);
    add(at<uint8_t*>(o, 0x368), 0x41c80000);
    return sound_play_slot_plain_4f4870(0x2c0, pt);
}
RE_HOOK(0x4ce440, effects_at_point_573c20_4ce440, "81 ec 88 00 00 00 53 56 57");

// Zwei Einheiten vom Typ 0x19 (Besitzer "Computer", Nachricht 0x113) an festen Punkten mit Blickrichtung anlegen,
// Kennungen nach +0x26c/+0x270, je Nachricht 0x319 (4, 4); +0x2c8 = 1, +0x18 = 0. Danach Nachrichten
// 0x342/0x344/0x345/0x346 an die Objekte +0x298 bis +0x2b8 (für +0x2b0 gehen sie wie im Original an +0x2ac). Rückgabe
// EAX: letzte Nachricht an +0x2b8, sonst 0.
// FUNCTION: STTA 0x4cefe0
int __cdecl spawn_two_units_set_2c8_4cefe0(uint8_t* p) {
    const int comp = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);  // "Computer"
    int msg[16] = {};
    msg[1] = at(reinterpret_cast<void*>(comp), 8);
    msg[14] = 2;
    msg[10] = 1;
    msg[0] = 0x19;
    msg[8] = comp + 0xc;
    at(p, 0x2c8) = 1;
    at(p, 0x18) = 0;
    static constexpr uint32_t place[2][5] = {{0x43c4fcb5, 0x43a48f8e, 0x425abf6d, 0xbf5dff0d, 0x3efefac6},
                                             {0x44330d28, 0x440f4e80, 0x4230ae44, 0xbf4a05de, 0x3f1d3c15}};
    for (int i = 0; i < 2; ++i) {
        msg[2] = static_cast<int>(place[i][0]);
        msg[3] = static_cast<int>(place[i][1]);
        msg[4] = static_cast<int>(place[i][2]);
        msg[11] = static_cast<int>(place[i][3]);
        msg[12] = static_cast<int>(place[i][4]);
        msg[13] = 0;
        uint8_t* const u =
            reinterpret_cast<uint8_t*>(input_dispatch(global_5b7ec4_get(), 0x113, reinterpret_cast<int>(msg), 0));
        at(p, 0x26c + i * 4) = at(u, 0x10);
        input_dispatch(at(u, 0xcc), 0x319, 4, 4);
    }
    auto send = [p](int off, int kind, int x, int y) {
        return input_dispatch(at(at<uint8_t*>(p, off), 0xcc), kind, x, y);
    };
    static constexpr int offs[2] = {0x298, 0x29c};
    for (const int off : offs) {
        if (!at(p, off)) continue;
        send(off, 0x342, 0, 0);
        send(off, 0x346, 0xf, 2);
        send(off, 0x345, 0xfa0, 2);
        send(off, 0x344, 0, 0);
    }
    if (at(p, 0x2a0)) send(0x2a0, 0x342, 0, 0);
    if (at(p, 0x2a4)) send(0x2a4, 0x342, 0, 0);
    if (at(p, 0x2a8)) {
        send(0x2a8, 0x344, 0, 0);
        send(0x2a8, 0x342, 0, 0);
    }
    if (at(p, 0x2ac)) {
        send(0x2ac, 0x344, 0, 0);
        send(0x2ac, 0x342, 0, 0);
    }
    if (at(p, 0x2b0)) {
        send(0x2ac, 0x344, 0, 0);
        send(0x2ac, 0x342, 0, 0);
    }
    if (at(p, 0x2b4)) {
        send(0x2b4, 0x344, 0, 0);
        send(0x2b4, 0x342, 0, 0);
    }
    if (at(p, 0x2b8)) {
        send(0x2b8, 0x344, 0, 0);
        return send(0x2b8, 0x342, 0, 0);
    }
    return 0;
}
RE_HOOK(0x4cefe0, spawn_two_units_set_2c8_4cefe0, "83 ec 40 56 57 6a 00");

// ---- Welle 18, Paket 2: Missionsaufbau als naked asm 1:1 (Bytes gegen die Exe geprüft) ----
namespace {
auto* const dispatch_723_if_marked_4a7270 = re::orig<int __cdecl()>(0x4a7270);
}  // namespace

// Missionsaufbau: Spieler "Computer" (input_dispatch 0x124), fünf Objekte über dispatch_113_49ade0 (Typ 0x11, feste
// Positionen, Ids nach mission+0x150..0x160, je Nachricht 0x225), ein Objekt Typ 0x44 nach mission+0x120, fünf Objekte
// in Dreierschritten (Typ 0x8c oder 0x8d nach crt_rand_54e0bf, Ids ab mission+0x10c) und "Alexander Bishop" über
// fn_4f2740 nach mission+0x3ac/+0x124. Liefert dispatch_113_49ade0 in der Fünferschleife 0, liest das Original trotzdem
// [0+0x84] (wie dort). 1:1 aus der Disassembly.
// FUNCTION: STTA 0x4c2160
__declspec(naked) void __cdecl mission_setup_computer_bishop_4c2160(void* /*mission*/) {
    __asm {
        sub esp, 0x60
        push ebx
        push ebp
        push esi
        xor esi, esi
        push edi
        push esi
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov ebx, eax
        call dword ptr [send_11b_49adc0]
        mov dword ptr [esp + 0x24], eax
        mov ecx, 0x10
        xor eax, eax
        lea edi, [esp + 0x40]
        rep stosd
        mov dword ptr [esp + 0x48], 0x4455eccd
        mov dword ptr [esp + 0x4c], 0x42b9cccd
        mov dword ptr [esp + 0x50], 0x41280000
        mov dword ptr [esp + 0x6c], eax
        mov dword ptr [esp + 0x70], 0x3f800000
        mov dword ptr [esp + 0x74], eax
        mov dword ptr [esp + 0x54], eax
        mov dword ptr [esp + 0x58], eax
        mov dword ptr [esp + 0x5c], eax
        mov dword ptr [esp + 0x64], esi
        mov eax, dword ptr [ebx + 0x8]
        lea ecx, [esp + 0x40]
        lea ebp, [ebx + 0xc]
        push esi
        push ecx
        mov dword ptr [esp + 0x4c], eax
        mov dword ptr [esp + 0x70], 0x1
        mov dword ptr [esp + 0x68], ebp
        mov dword ptr [esp + 0x48], 0x11
        mov dword ptr [esp + 0x80], esi
        mov dword ptr [esp + 0x84], esi
        call dword ptr [dispatch_113_49ade0]
        mov edi, eax
        mov eax, dword ptr [esp + 0x8c]
        push esi
        push 0x1
        mov edx, dword ptr [edi + 0x10]
        push 0x225
        mov dword ptr [eax + 0x150], edx
        mov ecx, dword ptr [edi + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [edi + 0xc4]
        mov ecx, 0x10
        xor eax, eax
        push esi
        mov dword ptr [edx + 0x44], esi
        mov dword ptr [edi + 0x90], esi
        lea edi, [esp + 0x5c]
        rep stosd
        mov dword ptr [esp + 0x64], 0x4455eccd
        mov dword ptr [esp + 0x68], 0x42adcccd
        mov dword ptr [esp + 0x6c], 0x41280000
        mov dword ptr [esp + 0x88], eax
        mov dword ptr [esp + 0x8c], 0x3f800000
        mov dword ptr [esp + 0x90], eax
        mov dword ptr [esp + 0x70], eax
        mov dword ptr [esp + 0x74], eax
        mov dword ptr [esp + 0x78], eax
        mov dword ptr [esp + 0x80], esi
        mov eax, dword ptr [ebx + 0x8]
        lea ecx, [esp + 0x5c]
        push ecx
        mov dword ptr [esp + 0x64], eax
        mov dword ptr [esp + 0x88], 0x1
        mov dword ptr [esp + 0x80], ebp
        mov dword ptr [esp + 0x60], 0x11
        mov dword ptr [esp + 0x98], esi
        mov dword ptr [esp + 0x9c], esi
        call dword ptr [dispatch_113_49ade0]
        mov edi, eax
        mov eax, dword ptr [esp + 0xa4]
        mov edx, dword ptr [edi + 0x10]
        mov dword ptr [eax + 0x154], edx
        mov ecx, dword ptr [edi + 0xcc]
        push esi
        push 0x1
        push 0x225
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [edi + 0xc4]
        mov ecx, 0x10
        xor eax, eax
        add esp, 0x40
        mov dword ptr [edx + 0x44], esi
        mov dword ptr [edi + 0x90], esi
        lea edi, [esp + 0x30]
        push esi
        rep stosd
        mov dword ptr [esp + 0x3c], 0x445a6ccd
        mov dword ptr [esp + 0x40], 0x42b9cccd
        mov dword ptr [esp + 0x44], 0x41280000
        mov dword ptr [esp + 0x60], eax
        mov dword ptr [esp + 0x64], 0x3f800000
        mov dword ptr [esp + 0x68], eax
        mov dword ptr [esp + 0x48], eax
        mov dword ptr [esp + 0x4c], eax
        mov dword ptr [esp + 0x50], eax
        mov dword ptr [esp + 0x58], esi
        mov eax, dword ptr [ebx + 0x8]
        lea ecx, [esp + 0x34]
        push ecx
        mov dword ptr [esp + 0x3c], eax
        mov dword ptr [esp + 0x60], 0x1
        mov dword ptr [esp + 0x58], ebp
        mov dword ptr [esp + 0x38], 0x11
        mov dword ptr [esp + 0x70], esi
        mov dword ptr [esp + 0x74], esi
        call dword ptr [dispatch_113_49ade0]
        mov edi, eax
        mov eax, dword ptr [esp + 0x7c]
        push esi
        push 0x1
        mov edx, dword ptr [edi + 0x10]
        push 0x225
        mov dword ptr [eax + 0x158], edx
        mov ecx, dword ptr [edi + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [edi + 0xc4]
        mov ecx, 0x10
        xor eax, eax
        push esi
        mov dword ptr [edx + 0x44], esi
        mov dword ptr [edi + 0x90], esi
        lea edi, [esp + 0x4c]
        rep stosd
        mov dword ptr [esp + 0x54], 0x445a6ccd
        mov dword ptr [esp + 0x58], 0x42afcccd
        mov dword ptr [esp + 0x5c], 0x41280000
        mov dword ptr [esp + 0x78], eax
        mov dword ptr [esp + 0x7c], 0x3f800000
        mov dword ptr [esp + 0x80], eax
        mov dword ptr [esp + 0x60], eax
        mov dword ptr [esp + 0x64], eax
        mov dword ptr [esp + 0x68], eax
        mov dword ptr [esp + 0x70], esi
        mov eax, dword ptr [ebx + 0x8]
        lea ecx, [esp + 0x4c]
        push ecx
        mov dword ptr [esp + 0x54], eax
        mov dword ptr [esp + 0x78], 0x1
        mov dword ptr [esp + 0x70], ebp
        mov dword ptr [esp + 0x50], 0x11
        mov dword ptr [esp + 0x88], esi
        mov dword ptr [esp + 0x8c], esi
        call dword ptr [dispatch_113_49ade0]
        mov edi, eax
        mov eax, dword ptr [esp + 0x94]
        push esi
        push 0x1
        mov edx, dword ptr [edi + 0x10]
        push 0x225
        mov dword ptr [eax + 0x15c], edx
        mov ecx, dword ptr [edi + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [edi + 0xc4]
        mov ecx, 0x10
        xor eax, eax
        push esi
        mov dword ptr [edx + 0x44], esi
        mov dword ptr [edi + 0x90], esi
        lea edi, [esp + 0x64]
        rep stosd
        mov dword ptr [esp + 0x6c], 0x44586ccd
        mov dword ptr [esp + 0x70], 0x42b40000
        mov dword ptr [esp + 0x74], 0x41280000
        mov dword ptr [esp + 0x90], eax
        mov dword ptr [esp + 0x94], 0x3f800000
        mov dword ptr [esp + 0x98], eax
        mov dword ptr [esp + 0x78], eax
        mov dword ptr [esp + 0x7c], eax
        mov dword ptr [esp + 0x80], eax
        mov dword ptr [esp + 0x88], esi
        mov eax, dword ptr [ebx + 0x8]
        lea ecx, [esp + 0x64]
        push ecx
        mov dword ptr [esp + 0x6c], eax
        mov dword ptr [esp + 0x90], 0x1
        mov dword ptr [esp + 0x88], ebp
        mov dword ptr [esp + 0x68], 0x11
        mov dword ptr [esp + 0xa0], esi
        mov dword ptr [esp + 0xa4], esi
        call dword ptr [dispatch_113_49ade0]
        mov ebx, dword ptr [esp + 0xac]
        mov edi, eax
        push esi
        push 0x1
        mov edx, dword ptr [edi + 0x10]
        push 0x225
        mov dword ptr [ebx + 0x160], edx
        mov eax, dword ptr [edi + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [edi + 0xc4]
        mov ebp, dword ptr [esp + 0x5c]
        xor eax, eax
        add esp, 0x48
        mov dword ptr [ecx + 0x44], esi
        mov dword ptr [edi + 0x90], esi
        mov ecx, 0x10
        lea edi, [esp + 0x30]
        rep stosd
        mov dword ptr [esp + 0x44], eax
        mov dword ptr [esp + 0x48], eax
        mov dword ptr [esp + 0x4c], eax
        mov dword ptr [esp + 0x5c], eax
        mov dword ptr [esp + 0x64], eax
        mov dword ptr [esp + 0x38], 0x444b0000
        mov dword ptr [esp + 0x3c], 0x42c00000
        mov dword ptr [esp + 0x40], 0x41000000
        mov dword ptr [esp + 0x60], 0x3f800000
        mov dword ptr [esp + 0x54], esi
        mov edx, dword ptr [ebp + 0x8]
        lea eax, [ebp + 0xc]
        mov dword ptr [esp + 0x50], eax
        lea eax, [esp + 0x30]
        push esi
        push eax
        mov dword ptr [esp + 0x3c], edx
        mov dword ptr [esp + 0x60], 0x1
        mov dword ptr [esp + 0x38], 0x44
        mov dword ptr [esp + 0x70], esi
        mov dword ptr [esp + 0x74], esi
        call dword ptr [dispatch_113_49ade0]
        add esp, 0x8
        cmp eax, esi
        jz L_4c25a6
        mov ecx, dword ptr [eax + 0x10]
        mov dword ptr [ebx + 0x120], ecx
        jmp L_4c25ac
    L_4c25a6:
        mov dword ptr [ebx + 0x120], esi
    L_4c25ac:
        mov edx, dword ptr [esp + 0x74]
        xor ebx, ebx
        add edx, 0x10c
        mov dword ptr [esp + 0x14], ebx
        mov dword ptr [esp + 0x10], edx
    L_4c25c0:
        mov ecx, 0x10
        xor eax, eax
        lea edi, [esp + 0x30]
        rep stosd
        mov dword ptr [esp + 0x54], esi
        mov eax, dword ptr [ebp + 0x8]
        mov dword ptr [esp + 0x34], eax
        lea eax, [ebp + 0xc]
        mov dword ptr [esp + 0x58], 0x1
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x64], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x60], 0x3f800000
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x50], eax
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4c2640
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4c2640:
        mov ecx, dword ptr [esp + 0x74]
        neg eax
        sbb eax, eax
        neg eax
        add eax, 0x8c
        cmp ebx, 0x6
        mov dword ptr [esp + 0x30], eax
        lea eax, [ecx + 0x2ec]
        mov edx, dword ptr [ecx + 0x2ec]
        mov dword ptr [esp + 0x38], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x3c], ecx
        mov edx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x40], edx
        jge L_4c267c
        fild dword ptr [esp + 0x14]
        jmp L_4c2695
    L_4c267c:
        fld dword ptr [esp + 0x3c]
        fadd dword ptr ds:[0x55c340]
        lea eax, [ebx + -6]
        mov dword ptr [esp + 0x14], eax
        fstp dword ptr [esp + 0x3c]
        fild dword ptr [esp + 0x14]
    L_4c2695:
        fadd dword ptr [esp + 0x38]
        lea ecx, [esp + 0x30]
        push esi
        push ecx
        fstp dword ptr [esp + 0x40]
        call dword ptr [dispatch_113_49ade0]
        mov edi, eax
        add esp, 0x8
        cmp edi, esi
        jz L_4c26d1
        mov edx, dword ptr [edi + 0x18]
        mov ecx, dword ptr [esp + 0x10]
        mov eax, dword ptr [edi + 0x10]
        and edx, 0xef7fffff
        or edx, 0x600000
        mov dword ptr [edi + 0x18], edx
        mov dword ptr [ecx], eax
        call dword ptr [dispatch_723_if_marked_4a7270]
    L_4c26d1:
        fld dword ptr [edi + 0x84]
        fmul dword ptr ds:[0x55c340]
        mov edx, dword ptr [esp + 0x10]
        add ebx, 0x3
        add edx, 0x4
        cmp ebx, 0xf
        mov dword ptr [esp + 0x10], edx
        mov dword ptr [esp + 0x14], ebx
        fstp dword ptr [edi + 0x84]
        jl L_4c25c0
        push esi
        push 0x1
        push 0x1
        lea edx, [esp + 0x24]
        push ebp
        lea eax, [esp + 0x34]
        push edx
        push eax
        push 0x570394
        push 0x7
        push 0x6e
        push 0x80
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x3f800000
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x54], 0x0
        call dword ptr [fn_4f2740]
        mov ecx, dword ptr [esp + 0x9c]
        add esp, 0x28
        mov dword ptr [ecx + 0x3ac], eax
        mov edx, dword ptr [eax + 0x40]
        pop edi
        pop esi
        pop ebp
        mov dword ptr [ecx + 0x124], edx
        pop ebx
        add esp, 0x60
        ret
    }
}
RE_HOOK(0x4c2160, mission_setup_computer_bishop_4c2160, "83 ec 60 53 55 56 33 f6 57");

// ---- Welle 19, Paket 2: große Funktionen als naked asm 1:1 ----
namespace {
auto* const sound_stream_close_then_play_field_74_4f2330 = re::orig<int __cdecl()>(0x4f2330);
auto* const handles_notify_5b8374_4f1880 = re::orig<unsigned __cdecl(int, int, int)>(0x4f1880);
auto* const table_entry_flag4_set_4f2d00 = re::orig<int __cdecl(int)>(0x4f2d00);
auto* const missioncont_unlock_rzone_4f3180 = re::orig<int __cdecl(int)>(0x4f3180);
auto* const global_5b7e88_get = re::orig<void* __cdecl()>(0x4effd0);
}  // namespace

// C2M4: Ereignis ev (Bitmaske) für die Mission p ausführen: Meldung über bt_log, Bit ev in *p setzen, je Ereignis
// Dialog/Sound, Einheiten, Kamerateam und Farmen (0x4c7800, 0x4ca2d0, 0x4c7af0, 0x4c9d90 ...), in den meisten Zweigen
// danach p+0xc4 = 0. Rückgabe: EAX wie im Original (Ergebnis des letzten Aufrufs). x87/Ablauf als naked asm 1:1 (mit cl
// übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call über Zeiger).
// FUNCTION: STTA 0x4c6c40
__declspec(naked) int __cdecl fn_4c6c40(int /*a*/, void* /*p*/, uint32_t /*ev*/) {
    __asm {
        mov eax, dword ptr [esp + 0xc]
        push ebp
        push esi
        cmp eax, 0x100000
        push edi
        ja L_4c70a8
        jz L_4c706f
        cmp eax, 0x400
        ja L_4c6ed6
        jz L_4c6eba
        cmp eax, 0x80
        ja L_4c6d89
        jz L_4c6d2e
        cmp eax, 0x4
        jz L_4c6cf7
        cmp eax, 0x8
        jz L_4c6cc2
        cmp eax, 0x40
        jnz L_4c7415
        push 0x573364
        call dword ptr [bt_log]
        mov esi, dword ptr [esp + 0x18]
        push 0x0
        push 0x0
        mov eax, dword ptr [esi]
        or al, 0x40
        mov dword ptr [esi], eax
        mov eax, dword ptr [esi + 0x14]
        push eax
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0x10
        mov dword ptr [esi + 0x2c], eax
        mov dword ptr [esi + 0xc4], 0x0
        pop edi
        pop esi
        pop ebp
        ret
    L_4c6cc2:
        push 0x573348
        call dword ptr [bt_log]
        mov esi, dword ptr [esp + 0x18]
        mov ecx, dword ptr [esp + 0x14]
        push 0x572308
        push esi
        mov eax, dword ptr [esi]
        push ecx
        or al, 0x8
        mov dword ptr [esi], eax
        call sample_stop_send_1713_4c7800
        add esp, 0x10
        mov dword ptr [esi + 0xc4], 0x0
        pop edi
        pop esi
        pop ebp
        ret
    L_4c6cf7:
        push 0x573330
        call dword ptr [bt_log]
        mov esi, dword ptr [esp + 0x18]
        push 0x573314
        or dword ptr [esi], 0x4
        call dword ptr [bt_log]
        call dword ptr [sound_stream_close_then_play_field_74_4f2330]
        push esi
        call c2m4_spawn_warriors_4ca2d0
        add esp, 0xc
        mov dword ptr [esi + 0xc4], 0x0
        pop edi
        pop esi
        pop ebp
        ret
    L_4c6d2e:
        push 0x5732f8
        call dword ptr [bt_log]
        mov esi, dword ptr [esp + 0x18]
        mov ebp, dword ptr [esi]
        mov edx, dword ptr [esi + 0xdc]
        or ebp, 0x80
        push edx
        mov dword ptr [esi], ebp
        call dword ptr [list_clear_flag1_5b7edc_494ad0]
        mov eax, dword ptr [esp + 0x18]
        push 0x572320
        push esi
        push eax
        call sample_stop_send_1713_4c7800
        push 0x1
        push esi
        call c2m4_set_camera_crew_ability_4c7af0
        push esi
        call c2m4_camera_crew_strike_4c9d90
        push 0x0
        push esi
        call c2m4_camera_crew_protection_4c7bb0
        add esp, 0x28
        mov dword ptr [esi + 0xc4], 0x0
        pop edi
        pop esi
        pop ebp
        ret
    L_4c6d89:
        cmp eax, 0x100
        jz L_4c6e43
        cmp eax, 0x200
        jnz L_4c7415
        push 0x5732d0
        call dword ptr [bt_log]
        mov esi, dword ptr [esp + 0x18]
        mov edi, dword ptr [esi]
        mov ecx, dword ptr [esi + 0x148]
        or edi, 0x200
        push ecx
        mov dword ptr [esi], edi
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        add esp, 0x8
        test edi, edi
        jz L_4c6e07
        mov edx, dword ptr [edi + 0xcc]
        push 0x2
        push 0x0
        push 0x272
        push edx
        call dword ptr [input_dispatch]
        lea eax, dword ptr [edi + 0x20]
        push eax
        push 0x192
        call dword ptr [sound_play_slot_plain_4f4870]
        mov eax, dword ptr [edi + 0x18]
        add esp, 0x18
        or eax, 0x600000
        mov dword ptr [edi + 0x18], eax
        mov dword ptr [esi + 0x148], 0x0
    L_4c6e07:
        mov eax, dword ptr [esi + 0x624]
        test eax, eax
        jz L_4c6e27
        push 0x0
        push eax
        push 0x1c14
        call dword ptr [global_5b7ee4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4c6e27:
        mov ecx, dword ptr [esp + 0x10]
        push esi
        push ecx
        call c2m4_start_hydro_water_sound_4c9a90
        add esp, 0x8
        mov dword ptr [esi + 0xc4], 0x0
        pop edi
        pop esi
        pop ebp
        ret
    L_4c6e43:
        push 0x5732a8
        call dword ptr [bt_log]
        mov edi, dword ptr [esp + 0x18]
        mov edx, dword ptr [edi + 0x148]
        push edx
        call dword ptr [send_11a_49ad60]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jz L_4c6e91
        mov eax, dword ptr [esi + 0xcc]
        push 0x1
        push 0x0
        push 0x272
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x18]
        add esp, 0x10
        and ecx, 0xff9fffff
        mov dword ptr [esi + 0x18], ecx
        mov eax, dword ptr [edi]
        or ah, 0x1
        mov dword ptr [edi], eax
    L_4c6e91:
        mov ecx, dword ptr [edi + 0xe0]
        push ecx
        call dword ptr [list_clear_flag1_5b7edc_494ad0]
        mov edx, dword ptr [edi + 0x104]
        push edx
        call dword ptr [list_entry_clear_flag20_4f9c90]
        add esp, 0x8
        mov dword ptr [edi + 0xc4], 0x0
        pop edi
        pop esi
        pop ebp
        ret
    L_4c6eba:
        push 0x573284
        call dword ptr [bt_log]
        mov eax, dword ptr [esp + 0x18]
        add esp, 0x4
        mov ecx, dword ptr [eax]
        pop edi
        or ch, 0x4
        pop esi
        mov dword ptr [eax], ecx
        pop ebp
        ret
    L_4c6ed6:
        cmp eax, 0x4000
        ja L_4c6fc7
        jz L_4c6f76
        cmp eax, 0x1000
        jz L_4c6f40
        cmp eax, 0x2000
        jnz L_4c7415
        push 0x573268
        call dword ptr [bt_log]
        mov esi, dword ptr [esp + 0x18]
        mov eax, dword ptr [esp + 0x14]
        push 0x572350
        push esi
        mov ebp, dword ptr [esi]
        push eax
        or ebp, 0x2000
        mov dword ptr [esi], ebp
        call sample_stop_send_1713_4c7800
        push 0x41200000
        push 0x0
        push 0x1
        call dword ptr [handles_notify_5b8374_4f1880]
        add esp, 0x1c
        mov dword ptr [esi + 0xc4], 0x0
        pop edi
        pop esi
        pop ebp
        ret
    L_4c6f40:
        push 0x57324c
        call dword ptr [bt_log]
        mov esi, dword ptr [esp + 0x18]
        mov ecx, dword ptr [esp + 0x14]
        push 0x572338
        push esi
        mov eax, dword ptr [esi]
        push ecx
        or ah, 0x10
        mov dword ptr [esi], eax
        call sample_stop_send_1713_4c7800
        add esp, 0x10
        mov dword ptr [esi + 0xc4], 0x0
        pop edi
        pop esi
        pop ebp
        ret
    L_4c6f76:
        push 0x573230
        call dword ptr [bt_log]
        mov esi, dword ptr [esp + 0x18]
        mov edx, dword ptr [esp + 0x14]
        push 0x572368
        push esi
        mov ebp, dword ptr [esi]
        push edx
        or ebp, 0x4000
        mov dword ptr [esi], ebp
        call sample_stop_send_1713_4c7800
        mov eax, dword ptr [esi + 0xe4]
        push eax
        call dword ptr [list_clear_flag1_5b7edc_494ad0]
        mov ecx, dword ptr [esi + 0x108]
        push ecx
        call dword ptr [list_entry_clear_flag20_4f9c90]
        add esp, 0x18
        mov dword ptr [esi + 0xc4], 0x0
        pop edi
        pop esi
        pop ebp
        ret
    L_4c6fc7:
        cmp eax, 0x8000
        jz L_4c7020
        cmp eax, 0x80000
        jnz L_4c7415
        push 0x573214
        call dword ptr [bt_log]
        mov esi, dword ptr [esp + 0x18]
        mov edx, dword ptr [esp + 0x14]
        push 0x572380
        push esi
        mov edi, dword ptr [esi]
        push edx
        or edi, 0x80000
        mov dword ptr [esi], edi
        call sample_stop_send_1713_4c7800
        push 0x41200000
        push 0x0
        push 0x2
        call dword ptr [handles_notify_5b8374_4f1880]
        add esp, 0x1c
        mov dword ptr [esi + 0xc4], 0x0
        pop edi
        pop esi
        pop ebp
        ret
    L_4c7020:
        push 0x5731e8
        call dword ptr [bt_log]
        mov esi, dword ptr [esp + 0x18]
        mov ebp, dword ptr [esi]
        mov eax, dword ptr [esi + 0x120]
        or ebp, 0x8000
        push eax
        mov dword ptr [esi], ebp
        call dword ptr [send_11a_49ad60]
        add esp, 0x8
        test eax, eax
        jz L_4c740b
        mov ecx, dword ptr [esi + 0x18]
        push 0x0
        push eax
        push ecx
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0xc
        mov dword ptr [esi + 0x30], eax
        mov dword ptr [esi + 0xc4], 0x0
        pop edi
        pop esi
        pop ebp
        ret
    L_4c706f:
        push 0x5731cc
        call dword ptr [bt_log]
        mov esi, dword ptr [esp + 0x18]
        mov edx, dword ptr [esp + 0x14]
        push 0x572398
        push esi
        mov ebp, dword ptr [esi]
        push edx
        or ebp, 0x100000
        mov dword ptr [esi], ebp
        call sample_stop_send_1713_4c7800
        add esp, 0x10
        mov dword ptr [esi + 0xc4], 0x0
        pop edi
        pop esi
        pop ebp
        ret
    L_4c70a8:
        cmp eax, 0x4000000
        ja L_4c72c9
        jz L_4c725a
        cmp eax, 0x800000
        ja L_4c71dc
        jz L_4c7193
        cmp eax, 0x200000
        jz L_4c7115
        cmp eax, 0x400000
        jnz L_4c7415
        push 0x5731b0
        call dword ptr [bt_log]
        mov esi, dword ptr [esp + 0x18]
        mov eax, dword ptr [esp + 0x14]
        push 0x5723f0
        push esi
        mov ebp, dword ptr [esi]
        push eax
        or ebp, 0x400000
        mov dword ptr [esi], ebp
        call sample_stop_send_1713_4c7800
        add esp, 0x10
        mov dword ptr [esi + 0xc4], 0x0
        pop edi
        pop esi
        pop ebp
        ret
    L_4c7115:
        push 0x573188
        call dword ptr [bt_log]
        mov esi, dword ptr [esp + 0x18]
        push 0x2
        push 0x1
        push esi
        mov eax, dword ptr [esi]
        mov ebp, dword ptr [esi + 0x2b4]
        or eax, 0x200000
        or ebp, 0x1
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x2b4], ebp
        mov dword ptr [esi + 0x2cc], 0x0
        call c2m4_settlers_for_farm_protection_4c7c50
        mov edi, dword ptr [esp + 0x20]
        push 0x2
        push 0x2
        push esi
        push edi
        call c2m4_farm_event_4c83f0
        push 0x2
        push 0x20
        push esi
        push edi
        call c2m4_farm_event_4c83f0
        mov edi, dword ptr [esi + 0x154]
        mov ecx, dword ptr [esi + 0xf0]
        inc edi
        push ecx
        mov dword ptr [esi + 0x154], edi
        call dword ptr [list_set_flag1_5b7edc_494a90]
        add esp, 0x34
        mov dword ptr [esi + 0xc4], 0x0
        pop edi
        pop esi
        pop ebp
        ret
    L_4c7193:
        push 0x57316c
        call dword ptr [bt_log]
        mov edi, dword ptr [esp + 0x18]
        add esp, 0x4
        mov eax, dword ptr [edi]
        lea ebp, dword ptr [edi + 0x190]
        or eax, 0x800000
        xor esi, esi
        mov dword ptr [edi], eax
    L_4c71b5:
        cmp dword ptr [ebp], 0x0
        jbe L_4c71cc
        mov edx, dword ptr [esp + 0x10]
        push 0x1
        push esi
        push edi
        push edx
        call fn_4c7e50
        add esp, 0x10
    L_4c71cc:
        inc esi
        add ebp, 0xac
        cmp esi, 0x6
        jc L_4c71b5
        pop edi
        pop esi
        pop ebp
        ret
    L_4c71dc:
        cmp eax, 0x1000000
        jz L_4c7227
        cmp eax, 0x2000000
        jnz L_4c7415
        push 0x573150
        call dword ptr [bt_log]
        mov esi, dword ptr [esp + 0x18]
        mov eax, dword ptr [esp + 0x14]
        push 0x5723d8
        push esi
        mov ebp, dword ptr [esi]
        push eax
        or ebp, 0x2000000
        mov dword ptr [esi], ebp
        call sample_stop_send_1713_4c7800
        add esp, 0x10
        mov dword ptr [esi + 0xc4], 0x0
        pop edi
        pop esi
        pop ebp
        ret
    L_4c7227:
        push 0x57312c
        call dword ptr [bt_log]
        mov esi, dword ptr [esp + 0x18]
        push 0x41200000
        push 0x0
        push 0x3
        or dword ptr [esi], 0x1000000
        call dword ptr [handles_notify_5b8374_4f1880]
        add esp, 0x10
        mov dword ptr [esi + 0xc4], 0x0
        pop edi
        pop esi
        pop ebp
        ret
    L_4c725a:
        push 0x57310c
        call dword ptr [bt_log]
        mov esi, dword ptr [esp + 0x18]
        mov edx, dword ptr [esp + 0x14]
        push 0x1
        push 0x0
        mov ecx, dword ptr [esi + 0x610]
        push 0x0
        add ecx, 0xed
        push ecx
        push esi
        push edx
        call sound_start_at_node_4c7860
        mov edx, dword ptr [esi + 0x610]
        add esp, 0x1c
        inc edx
        mov dword ptr [esi + 0x11c], eax
        mov ecx, edx
        mov dword ptr [esi + 0x610], edx
        cmp ecx, 0x3
        jc L_4c72ad
        mov dword ptr [esi + 0x610], 0x0
    L_4c72ad:
        push eax
        push 0x5730e0
        call dword ptr [bt_log]
        add esp, 0x8
        mov dword ptr [esi + 0xc8], 0x0
        pop edi
        pop esi
        pop ebp
        ret
    L_4c72c9:
        cmp eax, 0x20000000
        ja L_4c7376
        jz L_4c734b
        cmp eax, 0x8000000
        jz L_4c7316
        cmp eax, 0x10000000
        jnz L_4c7415
        push 0x5730c0
        call dword ptr [bt_log]
        mov esi, dword ptr [esp + 0x18]
        push 0x0
        push 0x0
        mov eax, dword ptr [esi]
        or eax, 0x10000000
        mov dword ptr [esi], eax
        mov eax, dword ptr [esi + 0x1c]
        push eax
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0x10
        mov dword ptr [esi + 0x34], eax
        pop edi
        pop esi
        pop ebp
        ret
    L_4c7316:
        push 0x5730a0
        call dword ptr [bt_log]
        mov esi, dword ptr [esp + 0x18]
        mov edi, dword ptr [esi]
        mov ecx, dword ptr [esi + 0x628]
        or edi, 0x8000000
        push ecx
        mov dword ptr [esi], edi
        call dword ptr [table_entry_flag4_set_4f2d00]
        add esp, 0x8
        mov dword ptr [esi + 0xc4], 0x0
        pop edi
        pop esi
        pop ebp
        ret
    L_4c734b:
        push 0x573080
        call dword ptr [bt_log]
        mov eax, dword ptr [esp + 0x18]
        mov edx, dword ptr [eax]
        or edx, 0x20000000
        mov dword ptr [eax], edx
        mov edx, dword ptr [eax + 0x628]
        push edx
        call dword ptr [missioncont_unlock_rzone_4f3180]
        add esp, 0x8
        pop edi
        pop esi
        pop ebp
        ret
    L_4c7376:
        cmp eax, 0x40000000
        jz L_4c73d1
        cmp eax, 0x80000000
        jnz L_4c7415
        push 0x573064
        call dword ptr [bt_log]
        mov esi, dword ptr [esp + 0x18]
        add esp, 0x4
        mov eax, dword ptr [esi]
        push 0x5
        or eax, 0x80000000
        push 0x1
        push 0x924
        mov dword ptr [esi], eax
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0xd0], 0xa
        mov dword ptr [esi + 0xc4], 0x0
        pop edi
        pop esi
        pop ebp
        ret
    L_4c73d1:
        push 0x573048
        call dword ptr [bt_log]
        mov esi, dword ptr [esp + 0x18]
        push 0x0
        push 0x0
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esi + 0x20]
        or ecx, 0x40000000
        push eax
        mov dword ptr [esi], ecx
        call dword ptr [table_instance_new_1f_51ba50]
        push 0x57302c
        mov dword ptr [esi + 0x38], eax
        call dword ptr [bt_log]
        add esp, 0x14
        call dword ptr [sound_stream_close_then_play_8_4f2350]
    L_4c740b:
        mov dword ptr [esi + 0xc4], 0x0
    L_4c7415:
        pop edi
        pop esi
        pop ebp
        ret
    }
}
RE_HOOK(0x4c6c40, fn_4c6c40, "8b 44 24 0c 55 56");
