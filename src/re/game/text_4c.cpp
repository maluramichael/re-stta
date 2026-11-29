// Nachbauten aus dem Adressbereich 0x4c0000 bis 0x4cffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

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
auto* const w_list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const w_list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const w_send_11a = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const w_send_11b = re::orig<uint8_t* __cdecl()>(0x49adc0);
auto* const w_global_5b8374_addr = re::orig<uint32_t* __cdecl()>(0x4f18a0);
const char* w_str(uint32_t a) { return reinterpret_cast<const char*>(a); }
}  // namespace

// Zählt die Einheiten vom Typ 0x74 oder 0x75 in der Liste von send_11b (p+0x318).
// FUNCTION: STTA 0x4c4e90
int __cdecl count_units_74_75_4c4e90(void* p) {
    at(p, 0x318) = 0;
    uint8_t* q = w_send_11b();
    if (!q) return 0;
    void* l = q + 0xc;
    for (void* n = w_list_first(l); n; n = w_list_next(l, n)) {
        const int t = at(n, 0x1c);
        if (t == 0x74 || t == 0x75) ++at(p, 0x318);
    }
    return 0;
}
RE_HOOK(0x4c4e90, count_units_74_75_4c4e90, "56 57 8b 7c 24 0c");

// FUNCTION: STTA 0x4c75a0
void __cdecl c2m4_airstrip_unit_id_4c75a0(void* p) {
    uint32_t* t = w_global_5b8374_addr();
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
    uint8_t* q = w_send_11b();
    if (!q) return 0;
    void* l = q + 0xc;
    for (void* n = w_list_first(l); n; n = w_list_next(l, n)) {
        const int t = at(n, 0x1c);
        if ((t == 0x74 || t == 0x75) && input_dispatch(at(n, 0xcc), 0x21c, 0, 0) == 0) ++cnt;
    }
    return cnt;
}
RE_HOOK(0x4c9950, count_units_74_75_no_21c_4c9950, "53 56 57 33 db e8 66 14 fd ff");

// FUNCTION: STTA 0x4ca2d0
int __cdecl c2m4_spawn_warriors_4ca2d0(void* p) {
    bt_log(w_str(0x573aa0));
    void* n = w_send_11a(at(p, 0x150));
    if (!n) return 0;
    input_dispatch(at(n, 0xcc), 0x341, 0x1a, 0);
    return input_dispatch(at(n, 0xcc), 0x341, 0x1a, 0);
}
RE_HOOK(0x4ca2d0, c2m4_spawn_warriors_4ca2d0, "56 68 a0 3a 57 00 e8 25 7b 06 00");

// Typ-0xc7-Einheiten der send_11b-Liste: Feld +0x10 hinten an die Tabelle bei p+0x2d4 (Zähler p+0x2fc) anfügen.
// send_11b wird wie im Original nicht auf 0 geprüft.
// FUNCTION: STTA 0x4cea30
int __cdecl collect_units_c7_4cea30(void* p) {
    uint8_t* q = w_send_11b();
    void* l = q + 0xc;
    for (void* n = w_list_first(l); n; n = w_list_next(l, n)) {
        if (at(n, 0x1c) == 0xc7) {
            const int idx = at(p, 0x2fc);
            at(p, 0x2d4 + idx * 4) = at(n, 0x10);
            at(p, 0x2fc) = at(p, 0x2fc) + 1;
        }
    }
    return 0;
}
RE_HOOK(0x4cea30, collect_units_c7_4cea30, "57 e8 8a c3 fc ff 8d 78 0c");
