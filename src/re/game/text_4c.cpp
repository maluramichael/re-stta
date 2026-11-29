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
int __cdecl send_272_to_field_cc_4c4630(int, void* b) { return input_dispatch(at(b, 0xcc), 0x272, 0, 2); }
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
const char* w_str(uint32_t a) { return reinterpret_cast<const char*>(a); }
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

// Zieht dt * scale von Feld +0x20 (Abstand 0x24) aller Unterelemente der Einträge 1.. des Typs obj+0x14 in g_spw_types ab
// (Typeintrag 0x60 Byte ab +0x28, Einträge 0x7c Byte ab +0xc, Anzahl +0x34, Feldzeiger +0x64); Werte unter der Konstante
// 0x55c878 (NaN eingeschlossen) bekommen 0x55c524 dazu. Rechnung in double, das Original rechnet im x87-Register.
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

// Gibt es in den Listen der Objekte (global_5b7ec4, Nachricht 0x11b) ein Unterobjekt (Liste +0xd0) vom Typ 0x9e oder 0x9f?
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

inline void* ptr_of(int v) { return reinterpret_cast<void*>(static_cast<uintptr_t>(static_cast<uint32_t>(v))); }
inline const char* str_at(uint32_t a) { return reinterpret_cast<const char*>(a); }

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

// Nachricht 0x272 (0, 1) an das Objekt bei +0xcc, Bits 0x10e00000 in +0x18 löschen (Maske 0xef1fffff), dann send_235 mit 100.
// FUNCTION: STTA 0x4c45f0
int __cdecl clear_flags_18_send_272_4c45f0(int, void* o) {
    input_dispatch(at(o, 0xcc), 0x272, 0, 1);
    at<uint32_t>(o, 0x18) &= 0xef1fffff;
    return send_235_field_cc_4f0c50(o, 0x64);
}
RE_HOOK(0x4c45f0, clear_flags_18_send_272_4c45f0, "56 8b 74 24 0c 6a 01 6a 00");

// C2M4: Zonen-Fähigkeit melden und den Callback 0x4c79c0 über die Liste g_node_5d20fc auf a anwenden (Datum: Zeiger auf b).
// FUNCTION: STTA 0x4c7980
int __cdecl c2m4_set_retrieval_zone_ability_4c7980(void* a, int b) {
    if (!a) return 0;
    bt_log(str_at(0x573494), static_cast<uint8_t*>(a) + 0x44, b);
    return list_foreach_others_48d950(g_node_5d20fc, a, reinterpret_cast<void*>(0x4c79c0), reinterpret_cast<int>(&b));
}
RE_HOOK(0x4c7980, c2m4_set_retrieval_zone_ability_4c7980, "56 8b 74 24 08 85 f6");

// 1, wenn die Entfernung (quadriert) des Objekts aus +0x120 zum Punkt 0x572680 nicht über der Grenze 0x55c318 liegt (auch bei NaN), sonst 0.
// FUNCTION: STTA 0x4caa00
int __cdecl obj_120_within_radius_4caa00(void* p) {
    uint8_t* o = static_cast<uint8_t*>(send_11a_49ad60(at(p, 0x120)));
    if (!o) return 0;
    const double d = vec3_dist_sq_53c960(reinterpret_cast<const float*>(0x572680), reinterpret_cast<const float*>(o + 0x20));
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

// Alle Einheiten (Typ +0x1c == 0x22) der Liste "Computer": Antwort s auf 0x34e als Index in die Tabelle +0x294 eintragen,
// danach Nachricht 0x352 mit Callback 0x4ceaf0 (s == 2) bzw. 0x4cea90.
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

// C2M4: Kamera-Crew-Fähigkeit v setzen (Float +0xbc, Nachricht 0x20) beim Objekt +0x120 und allen aus der Tabelle +0x124 (Anzahl +0x130).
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

// Befehlsblock 0x35fff (Tabelle 0x560990 Eintrag 4, Felder 0..3, Skalare 1.0, b+0x14, b+0x18) über die Funktion +0x74 der
// Tabelle hinter +0x50/+0x74/+8 an a senden. Rückgabe 1.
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

// Effekt 0x2e2 (Position v, Parameter fest) über global_5b7ee4 anlegen (Nachricht 0x1c13) und das Ergebnis in Tabelle +0x2e0 an Index idx legen.
// Nur wenn table_5bb148_int(6) und v gesetzt sind.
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

// C2M4: Sondereinheit (Bit 0x10000 in +0x18) eintragen: Munroe (Typ 0x85) nach b+0x120 oder Kameramann (0x8b) in die Tabelle b+0x124
// (höchstens 3, Anzahl b+0x130), danach vier Nachrichten an das Objekt bei +0xcc. Rückgabe 1.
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
int __cdecl table_entry_set_10_4c2d50() { return table_entry_call_nz(0x10, 0x4c2db0, 0x384); }
RE_HOOK(0x4c2d50, table_entry_set_10_4c2d50, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x4c5290
int __cdecl table_entry_set_12_4c5290() { return table_entry_call_nz(0x12, 0x4c52f0, 0x630); }
RE_HOOK(0x4c5290, table_entry_set_12_4c5290, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x4caa40
int __cdecl table_entry_set_0f_4caa40() { return table_entry_call_nz(0xf, 0x4caaa0, 0x480); }
RE_HOOK(0x4caa40, table_entry_set_0f_4caa40, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x4cff50
int __cdecl table_entry_set_0e_4cff50() { return table_entry_call_nz(0xe, 0x4cffb0, 0x150); }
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
    reinterpret_cast<int(__cdecl*)(uint8_t*, const char*, int*, int)>(at<void*>(tab, 0x7c))(
        display_get(), str_at(0x5722d8), b, 1);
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
