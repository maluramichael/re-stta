// Nachbauten aus dem Adressbereich 0x508000 bis 0x50ffff (zweite Hälfte von Block 0x50, die erste steht in
// text_50.cpp), Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
auto* const table_entry_set_537960 =
    re::orig<int __cdecl(int, int, int, int, int, int, int, int, int, int, int, int, int)>(0x537960);
auto* const node_acquire_491fa0 =
    re::orig<void* __cdecl(int list, int a2, int* counter, int a4, uint32_t flags)>(0x491fa0);
auto* const node_release_492030 = re::orig<void __cdecl(void* n)>(0x492030);
auto* const global_5b7f1c_get = re::orig<int __cdecl()>(0x4f00b0);
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const send_11b_49adc0 = re::orig<uint8_t* __cdecl()>(0x49adc0);
auto* const list_first = re::orig<uint8_t* __cdecl(void* list)>(0x53c140);
auto* const list_next = re::orig<uint8_t* __cdecl(void* list, uint8_t* node)>(0x53bf90);
auto* const table70_contains_50fda0 = re::orig<int __cdecl(void* p, int v)>(0x50fda0);

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

// Die Registrierfunktionen unten bauen je einen Eintrag aus 13 Wörtern auf dem Stapel (Index, Callback, 4 oder 8,
// Größe, 0, dann ab Wort 5 der Name aus dem .data, len Byte) und übergeben ihn per Wert an table_entry_set_537960. 1,
// wenn das gelang. Die nicht belegten Wörter sind im Original Stapelinhalt, hier Null.
int register_table_entry(int id, int callback, int kind, int size, uint32_t name_addr, int name_len) {
    int a[13] = {id, callback, kind, size, 0};
    memcpy(&a[5], reinterpret_cast<const void*>(name_addr), name_len);
    return table_entry_set_537960(a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7], a[8], a[9], a[10], a[11], a[12]) != 0;
}
}  // namespace

// Gibt den Knoten in Slot idx (ab +0x3c) frei und setzt den Slot auf 0. Ist danach der andere Slot leer, wird +0x74
// gelöscht. Rückgabe: 1, wenn idx 0 ist.
// FUNCTION: STTA 0x50f670
int __cdecl slot3c_release_50f670(void* p, int idx) {
    void* n = at<void*>(p, 0x3c + idx * 4);
    if (n) {
        node_release_492030(n);
        at<void*>(p, 0x3c + idx * 4) = nullptr;
    }
    int other = (idx == 0);
    if (!at<void*>(p, 0x3c + other * 4)) at(p, 0x74) = 0;
    return other;
}
RE_HOOK(0x50f670, slot3c_release_50f670, "56 8b 74 24 08 57");

// Belegt Slot idx (ab +0x3c) per node_acquire, falls leer, und setzt je nach Slot +0x80 oder +0x84 auf 0.15, +0x74 auf
// 1, +0x6c auf 0.75. Rückgabe: Inhalt des Slots.
// FUNCTION: STTA 0x50f600
void* __cdecl slot3c_acquire_50f600(int a, void* p, int idx) {
    if (!at<void*>(p, 0x3c + idx * 4)) {
        int list = global_5b7f1c_get();
        at<void*>(p, 0x3c + idx * 4) = node_acquire_491fa0(list, a, nullptr, idx, 1);
    }
    if (idx == 0) {
        at<uint32_t>(p, 0x80) = 0x3e19999a;
    } else {
        at<uint32_t>(p, 0x84) = 0x3e19999a;
    }
    at(p, 0x74) = 1;
    at<uint32_t>(p, 0x6c) = 0x3f400000;
    return at<void*>(p, 0x3c + idx * 4);
}
RE_HOOK(0x50f600, slot3c_acquire_50f600, "56 8b 74 24 0c 57");

// Füllt die Tabelle ab +0x70 von p (Anzahl bei +0x6c, höchstens 0x18) mit Werten ohne Dubletten: je nach Bits in Byte
// +0x10 von q aus den 0x15 Zeigern ab +0x1f4 von global_5b7e90 (Feld +0x40), aus der Liste von send_11b (Feld +0x10)
// und aus dem Feld
// (+8, Anzahl +0xc) von q. 1, wenn die Tabelle nicht leer ist, 0 auch bei fehlender Quelle.
// FUNCTION: STTA 0x50fc80
int __cdecl table70_collect_50fc80(void* p, void* q) {
    at(p, 0x6c) = 0;
    if (at<uint8_t>(q, 0x10) & 1) {
        uint8_t* g = reinterpret_cast<uint8_t*>(global_5b7e90_field_94_4f0290());
        if (!g) return 0;
        uint8_t** e = reinterpret_cast<uint8_t**>(g + 0x1f4);
        for (int i = 0; i < 0x15; ++i, ++e) {
            if (*e && !table70_contains_50fda0(p, at(*e, 0x40))) {
                at(p, 0x70 + at(p, 0x6c) * 4) = at(*e, 0x40);
                at(p, 0x6c) = at(p, 0x6c) + 1;
            }
        }
    }
    if (at<uint8_t>(q, 0x10) & 2) {
        at(p, 0x6c) = 0;
        uint8_t* s = send_11b_49adc0();
        if (!s) return 0;
        void* list = s + 0xc;
        for (uint8_t* n = list_first(list); n && at<uint32_t>(p, 0x6c) < 0x18; n = list_next(list, n)) {
            if (!table70_contains_50fda0(p, at(n, 0x10))) {
                at(p, 0x70 + at(p, 0x6c) * 4) = at(n, 0x10);
                at(p, 0x6c) = at(p, 0x6c) + 1;
            }
        }
    }
    if ((at<uint8_t>(q, 0x10) & 4) && at<uint32_t>(q, 0xc) != 0) {
        uint32_t i = 0;
        do {
            if (at<uint32_t>(p, 0x6c) < 0x18 && !table70_contains_50fda0(p, at<int*>(q, 8)[i])) {
                at(p, 0x70 + at(p, 0x6c) * 4) = at<int*>(q, 8)[i];
                at(p, 0x6c) = at(p, 0x6c) + 1;
            }
            ++i;
        } while (i < at<uint32_t>(q, 0xc));
    }
    return at(p, 0x6c) != 0;
}
RE_HOOK(0x50fc80, table70_collect_50fc80, "53 55 8b 6c 24 10 56");

// ---- Tabelleneinträge registrieren (Aufrufer jeweils 0x51aa30); Name aus dem .data als Wörter 5 ff.

// FUNCTION: STTA 0x508250
int __cdecl table_entry_register_54_508250() {
    return register_table_entry(0x54, 0x5082d0, 4, 0x10, 0x588e20, 14);
}
RE_HOOK(0x508250, table_entry_register_54_508250, "83 ec 34 a1 20 8e 58 00");

// FUNCTION: STTA 0x5084b0
int __cdecl table_entry_register_62_5084b0() {
    return register_table_entry(0x62, 0x508520, 4, 0x20, 0x588e88, 10);
}
RE_HOOK(0x5084b0, table_entry_register_62_5084b0, "83 ec 34 8b 0d 8c 8e 58 00");

// FUNCTION: STTA 0x508660
int __cdecl table_entry_register_63_508660() {
    return register_table_entry(0x63, 0x5086d0, 4, 0x28, 0x588eec, 10);
}
RE_HOOK(0x508660, table_entry_register_63_508660, "83 ec 34 8b 0d f0 8e 58 00");

// FUNCTION: STTA 0x508880
int __cdecl table_entry_register_64_508880() {
    return register_table_entry(0x64, 0x5088f0, 4, 0x18, 0x588f5c, 10);
}
RE_HOOK(0x508880, table_entry_register_64_508880, "83 ec 34 8b 0d 60 8f 58 00");

// FUNCTION: STTA 0x508b70
int __cdecl table_entry_register_65_508b70() {
    return register_table_entry(0x65, 0x508be0, 4, 0x18, 0x588fb8, 10);
}
RE_HOOK(0x508b70, table_entry_register_65_508b70, "83 ec 34 8b 0d bc 8f 58 00");

// FUNCTION: STTA 0x508e20
int __cdecl table_entry_register_4d_508e20() {
    return register_table_entry(0x4d, 0x508ea0, 4, 0x14, 0x589024, 15);
}
RE_HOOK(0x508e20, table_entry_register_4d_508e20, "83 ec 34 a1 24 90 58 00");

// FUNCTION: STTA 0x509110
int __cdecl table_entry_register_4e_509110() {
    return register_table_entry(0x4e, 0x509190, 4, 0x24, 0x589090, 15);
}
RE_HOOK(0x509110, table_entry_register_4e_509110, "83 ec 34 a1 90 90 58 00");

// FUNCTION: STTA 0x5096f0
int __cdecl table_entry_register_4f_5096f0() {
    return register_table_entry(0x4f, 0x509760, 4, 0x18, 0x589128, 10);
}
RE_HOOK(0x5096f0, table_entry_register_4f_5096f0, "83 ec 34 8b 0d 2c 91 58 00");

// FUNCTION: STTA 0x509990
int __cdecl table_entry_register_52_509990() {
    return register_table_entry(0x52, 0x509a10, 4, 0x18, 0x5891a0, 15);
}
RE_HOOK(0x509990, table_entry_register_52_509990, "83 ec 34 a1 a0 91 58 00");

// FUNCTION: STTA 0x509c10
int __cdecl table_entry_register_4a_509c10() {
    return register_table_entry(0x4a, 0x509c80, 4, 0x1c, 0x589268, 10);
}
RE_HOOK(0x509c10, table_entry_register_4a_509c10, "83 ec 34 8b 0d 6c 92 58 00");

// FUNCTION: STTA 0x509ee0
int __cdecl table_entry_register_4b_509ee0() {
    return register_table_entry(0x4b, 0x509f50, 4, 0x18, 0x589310, 10);
}
RE_HOOK(0x509ee0, table_entry_register_4b_509ee0, "83 ec 34 8b 0d 14 93 58 00");

// FUNCTION: STTA 0x50a150
int __cdecl table_entry_register_4c_50a150() {
    return register_table_entry(0x4c, 0x50a1c0, 4, 0x30, 0x589340, 10);
}
RE_HOOK(0x50a150, table_entry_register_4c_50a150, "83 ec 34 8b 0d 44 93 58 00");

// FUNCTION: STTA 0x50a4b0
int __cdecl table_entry_register_e7_50a4b0() {
    return register_table_entry(0xe7, 0x50a5c0, 4, 0x24, 0x589400, 15);
}
RE_HOOK(0x50a4b0, table_entry_register_e7_50a4b0, "83 ec 34 8b 0d 04 94 58 00");

// FUNCTION: STTA 0x50aa00
int __cdecl table_entry_register_69_50aa00() {
    return register_table_entry(0x69, 0x50aa70, 4, 0x10, 0x5895a8, 10);
}
RE_HOOK(0x50aa00, table_entry_register_69_50aa00, "83 ec 34 8b 0d ac 95 58 00");

// FUNCTION: STTA 0x50aca0
int __cdecl table_entry_register_6a_50aca0() {
    return register_table_entry(0x6a, 0x50ad10, 4, 0x20, 0x5895f8, 10);
}
RE_HOOK(0x50aca0, table_entry_register_6a_50aca0, "83 ec 34 8b 0d fc 95 58 00");

// FUNCTION: STTA 0x50b130
int __cdecl table_entry_register_6c_50b130() {
    return register_table_entry(0x6c, 0x50b1a0, 4, 0x24, 0x5896e8, 10);
}
RE_HOOK(0x50b130, table_entry_register_6c_50b130, "83 ec 34 8b 0d ec 96 58 00");

// FUNCTION: STTA 0x50b370
int __cdecl table_entry_register_f9_50b370() {
    return register_table_entry(0xf9, 0x50b490, 4, 0x44, 0x5897c4, 18);
}
RE_HOOK(0x50b370, table_entry_register_f9_50b370, "83 ec 34 8b 0d c8 97 58 00");

// FUNCTION: STTA 0x50b400
int __cdecl table_entry_register_fa_50b400() {
    return register_table_entry(0xfa, 0x50b790, 4, 0x44, 0x5897d8, 19);
}
RE_HOOK(0x50b400, table_entry_register_fa_50b400, "83 ec 34 8b 0d dc 97 58 00");

// FUNCTION: STTA 0x50bf10
int __cdecl table_entry_register_70_50bf10() {
    return register_table_entry(0x70, 0x50bf90, 4, 0x14, 0x589a24, 15);
}
RE_HOOK(0x50bf10, table_entry_register_70_50bf10, "83 ec 34 a1 24 9a 58 00");

// FUNCTION: STTA 0x50c0a0
int __cdecl table_entry_register_71_50c0a0() {
    return register_table_entry(0x71, 0x50c110, 4, 0x10, 0x589a60, 10);
}
RE_HOOK(0x50c0a0, table_entry_register_71_50c0a0, "83 ec 34 8b 0d 64 9a 58 00");

// FUNCTION: STTA 0x50c300
int __cdecl table_entry_register_6d_50c300() {
    return register_table_entry(0x6d, 0x50c370, 4, 0x30, 0x589b64, 10);
}
RE_HOOK(0x50c300, table_entry_register_6d_50c300, "83 ec 34 8b 0d 68 9b 58 00");

// FUNCTION: STTA 0x50cb90
int __cdecl table_entry_register_6e_50cb90() {
    return register_table_entry(0x6e, 0x50cc00, 4, 0x38, 0x589c50, 10);
}
RE_HOOK(0x50cb90, table_entry_register_6e_50cb90, "83 ec 34 8b 0d 54 9c 58 00");

// FUNCTION: STTA 0x50d0a0
int __cdecl table_entry_register_6f_50d0a0() {
    return register_table_entry(0x6f, 0x50d110, 4, 0x1c, 0x589d10, 10);
}
RE_HOOK(0x50d0a0, table_entry_register_6f_50d0a0, "83 ec 34 8b 0d 14 9d 58 00");

// FUNCTION: STTA 0x50d340
int __cdecl table_entry_register_79_50d340() {
    return register_table_entry(0x79, 0x50d3b0, 4, 0x38, 0x589d9c, 8);
}
RE_HOOK(0x50d340, table_entry_register_79_50d340, "83 ec 34 8b 0d a0 9d 58 00");

// FUNCTION: STTA 0x50ddc0
int __cdecl table_entry_register_ba_50ddc0() {
    return register_table_entry(0xba, 0x50de30, 4, 0x88, 0x589ea0, 12);
}
RE_HOOK(0x50ddc0, table_entry_register_ba_50ddc0, "83 ec 34 8b 0d a4 9e 58 00");

// FUNCTION: STTA 0x50f6b0
int __cdecl table_entry_register_f4_50f6b0() {
    return register_table_entry(0xf4, 0x50f730, 4, 0xf4, 0x589f08, 16);
}
RE_HOOK(0x50f6b0, table_entry_register_f4_50f6b0, "83 ec 34 8b 0d 0c 9f 58 00");

// FUNCTION: STTA 0x50fdd0
int __cdecl table_entry_register_77_50fdd0() {
    return register_table_entry(0x77, 0x50fec0, 8, 0xa0, 0x58a068, 13);
}
RE_HOOK(0x50fdd0, table_entry_register_77_50fdd0, "83 ec 34 a1 68 a0 58 00");

// FUNCTION: STTA 0x50fe50
int __cdecl table_entry_register_76_50fe50() {
    return register_table_entry(0x76, 0x510080, 8, 0xa0, 0x58a078, 12);
}
RE_HOOK(0x50fe50, table_entry_register_76_50fe50, "83 ec 34 8b 0d 7c a0 58 00");

// ---- Paket w10_8
namespace {
auto* const input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const quat_rotate_vec3_53d050 = re::orig<float* __cdecl(const float*, const float*, float*)>(0x53d050);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const cast_vector_set_4942c0 = re::orig<void __cdecl(void*, const float*)>(0x4942c0);
const float& g_volume_min = re::global<const float>(0x55c324);  // 0.0
}  // namespace

// Dreht (0, -1, 0) mit dem Quaternion bei (+8)+0x24, setzt z auf 0, normiert; ist die Länge > 0, geht der Vektor an
// cast_vector_set_4942c0 des Objekts +0x34. Ohne +8 oder +0x34 nichts.
// FUNCTION: STTA 0x50dd40
void __cdecl cast_vector_from_quat_50dd40(uint8_t* p) {
    uint8_t* a = at<uint8_t*>(p, 8);
    if (!a || !at<void*>(p, 0x34)) return;
    const float in[3] = {0.0f, -1.0f, 0.0f};
    float out[3];
    quat_rotate_vec3_53d050(reinterpret_cast<const float*>(a + 0x24), in, out);
    out[2] = 0.0f;
    const double len = vec3_normalize_53ca50(out);
    if (!(len > g_volume_min)) return;
    cast_vector_set_4942c0(at<void*>(p, 0x34), out);
}
RE_HOOK(0x50dd40, cast_vector_from_quat_50dd40, "83 ec 18 56 8b 74 24 20 8b 46 08");

// Legt über Nachricht 0x113 an 5b7ec4 drei Objekte an (Block aus 16 Wörtern: Art 0x19, Eigentümer und Zeiger aus dem
// "Computer"-Eintrag, Position und Richtung als Float-Bitmuster) und trägt sie in p+0x2c, +0x30, +0x34 ein; je Objekt
// danach Nachricht 0x319 (4, 4) an dessen +0xcc. Rückgabe: Ergebnis der letzten Nachricht.
// FUNCTION: STTA 0x50cf10
int __cdecl objects_create_3_50cf10(uint8_t* p) {
    const int comp = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);
    uint32_t m[16] = {};
    m[2] = 0x4484b336;
    m[3] = 0x430eaf06;
    m[4] = 0x426157e2;
    m[11] = 0xbecbd35f;
    m[12] = 0xbf6ad6fe;
    m[13] = 0;
    m[14] = 2;
    m[15] = 0;
    m[1] = at<uint32_t>(reinterpret_cast<void*>(comp), 8);
    m[10] = 1;
    m[0] = 0x19;
    m[8] = static_cast<uint32_t>(comp + 0xc);
    int o = input_dispatch(global_5b7ec4_get(), 0x113, reinterpret_cast<int>(m), 0);
    at(p, 0x2c) = o;
    input_dispatch(at(reinterpret_cast<void*>(o), 0xcc), 0x319, 4, 4);
    m[2] = 0x447f992f;
    m[3] = 0x42cf4e94;
    m[4] = 0x42663154;
    m[11] = 0x3f57fc11;
    m[12] = 0x3f096dc2;
    m[13] = 0;
    o = input_dispatch(global_5b7ec4_get(), 0x113, reinterpret_cast<int>(m), 0);
    at(p, 0x30) = o;
    input_dispatch(at(reinterpret_cast<void*>(o), 0xcc), 0x319, 4, 4);
    m[2] = 0x4488dda1;
    m[3] = 0x42b2fc10;
    m[4] = 0x4268f0f0;
    m[11] = 0xbf62a1d7;
    m[12] = 0x3eee1b8f;
    m[13] = 0;
    o = input_dispatch(global_5b7ec4_get(), 0x113, reinterpret_cast<int>(m), 0);
    at(p, 0x34) = o;
    return input_dispatch(at(reinterpret_cast<void*>(o), 0xcc), 0x319, 4, 4);
}
RE_HOOK(0x50cf10, objects_create_3_50cf10, "83 ec 40 56 57 6a 00 68 7c 10 56 00");

// ---- Paket w11_11
namespace {
auto* const entry_create_493ca0 =
    re::orig<void* __cdecl(int, int, uint32_t, int, int, int, int, int, int, const int*)>(0x493ca0);
}  // namespace

// Legt (falls +0x8 gesetzt und +0x34 leer) per entry_create je nach Modus (0: Typ 9, 1: Typ 5, sonst 4) einen Eintrag
// an und speichert ihn in +0x34. Rückgabe wie EAX: Ergebnis des Aufrufs, sonst +0x8.
// FUNCTION: STTA 0x50dc40
void* __cdecl entry_create_by_mode_50dc40(void* p, int mode) {
    void* const a = at<void*>(p, 8);
    if (!a || at(p, 0x34) != 0) return a;
    const int local[2] = {0, static_cast<int>(0xbf800000)};
    const int type = mode == 0 ? 9 : mode == 1 ? 5 : 4;
    void* e = entry_create_493ca0(type, reinterpret_cast<int>(a), 0x701, 0x41000000, 0x3dcccccd, 0x41700000, 0x431b0000,
                                  0, 0, local);
    at<void*>(p, 0x34) = e;
    return e;
}
RE_HOOK(0x50dc40, entry_create_by_mode_50dc40, "83 ec 08 56 8b 74 24 10 8b 46 08");

// ---- Paket w13_8
namespace {
auto* const node_recycle_to_pool_493de0 = re::orig<int __cdecl(void*)>(0x493de0);
auto* const global_5b7ff4_get = re::orig<int __cdecl()>(0x4f0370);
auto* const grid_visit_cells_4a6e40 =
    re::orig<int __cdecl(int(__cdecl*)(int, int, int), int, void*, int, const float*, float, uint32_t, uint32_t)>(
        0x4a6e40);
}  // namespace

// Gibt den Knoten in +0x34 über node_recycle_to_pool frei und löscht das Feld. Rückgabe wie EAX: Ergebnis des Aufrufs,
// sonst 0.
// FUNCTION: STTA 0x50dd20
int __cdecl node_recycle_field_34_50dd20(void* p) {
    void* const n = at<void*>(p, 0x34);
    if (!n) return 0;
    const int r = node_recycle_to_pool_493de0(n);
    at(p, 0x34) = 0;
    return r;
}
RE_HOOK(0x50dd20, node_recycle_field_34_50dd20, "56 8b 74 24 08 8b 46 34");

// Rasterabfrage um pos (Radius 150.0, Maske 0x400000 / 0xc8) mit dem Rückruf 0x50ca30 und pos als Ergebnisblock (a2).
// Rückgabe: Ergebnis von grid_visit_cells_4a6e40.
// FUNCTION: STTA 0x50ca00
int __cdecl grid_visit_at_pos_50ca00(const float* pos) {
    return grid_visit_cells_4a6e40(reinterpret_cast<int(__cdecl*)(int, int, int)>(0x50ca30), reinterpret_cast<int>(pos),
                                   reinterpret_cast<void*>(global_5b7ff4_get()), 0, pos, 150.0f, 0x400000, 0xc8);
}
RE_HOOK(0x50ca00, grid_visit_at_pos_50ca00, "56 8b 74 24 08 68 c8 00 00 00");

// ---- Paket w14_6
namespace {
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const ray_sphere_tree_trace_549420 =
    re::orig<int __cdecl(int, const float*, const float*, float, float*, float*)>(0x549420);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const event_insert_type_field_5421a0 =
    re::orig<int __cdecl(uint8_t*, uint32_t, int, uint32_t, const uint32_t*)>(0x5421a0);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
int& g_dat_5cdd28 = re::global<int>(0x5cdd28);
int& g_dat_5cdd2c = re::global<int>(0x5cdd2c);

// Objekt +0x1c (falls vorhanden): Feld idx auf 0.0, Felder setzen (Bits 9, Wert 1.0) und 0x4f4870(snd, Objekt + 0x18).
// Danach Bit flag im ersten Wort von p setzen. Rückgabe wie EAX: die neuen Flags.
uint32_t spw_fields_init_and_flag(uint8_t* p, const int& idx, int snd, uint32_t flag) {
    if (at<void*>(p, 0x1c)) {
        spw_field_set_float_scaled_5402d0(at<void*>(p, 0x1c), idx, 0.0f);
        spw_entries_set_fields_flags_5405b0(at<void*>(p, 0x1c), idx, 0xffffffffu, 0x53f5d0, 0, 9, 0x3f800000);
        sound_play_slot_plain_4f4870(snd, at<uint8_t*>(p, 0x1c) + 0x18);
    }
    const uint32_t f = at<uint32_t>(p, 0) | flag;
    at<uint32_t>(p, 0) = f;
    return f;
}
}  // namespace

// Ist Bit 8 in +4 gesetzt, wird 0x5421a0 mit Objekt +0x1c, Index aus 0x5cdd28, Rückruf 0x50bd80 und {p, 2} aufgerufen.
// Rückgabe wie EAX: dessen Ergebnis, sonst p.
// FUNCTION: STTA 0x50bd40
int __cdecl event_insert_if_flag8_50bd40(uint8_t* p) {
    if (!(p[4] & 8)) return reinterpret_cast<int>(p);
    const uint32_t src[2] = {reinterpret_cast<uint32_t>(p), 2};
    return event_insert_type_field_5421a0(at<uint8_t*>(p, 0x1c), 0, g_dat_5cdd28, 0x50bd80, src);
}
RE_HOOK(0x50bd40, event_insert_if_flag8_50bd40, "8b 44 24 04 83 ec 08 f6 40 04 08");

// Felder von Objekt +0x1c mit Index 0x5cdd28 setzen, 0x4f4870(0x2fd, ...) und Bit 8 in p setzen. Rückgabe: neue Flags.
// FUNCTION: STTA 0x50bc80
uint32_t __cdecl spw_fields_init_flag8_50bc80(uint8_t* p) {
    return spw_fields_init_and_flag(p, g_dat_5cdd28, 0x2fd, 8);
}
RE_HOOK(0x50bc80, spw_fields_init_flag8_50bc80, "56 8b 74 24 08 8b 46 1c 85 c0 74 43");

// Wie 0x50bc80 mit Index 0x5cdd2c, 0x4f4870(0x2fe, ...) und Bit 0x10.
// FUNCTION: STTA 0x50bce0
uint32_t __cdecl spw_fields_init_flag10_50bce0(uint8_t* p) {
    return spw_fields_init_and_flag(p, g_dat_5cdd2c, 0x2fe, 0x10);
}
RE_HOOK(0x50bce0, spw_fields_init_flag10_50bce0, "56 8b 74 24 08 8b 46 1c 85 c0 74 43");

// Bodenhöhe unter dem Punkt p (wie 0x5061e0): größere von Gitterhöhe und Strahltreffer (z = 600 nach unten, Länge
// 1000).
// FUNCTION: STTA 0x50ba30
float __cdecl ground_height_max_50ba30(const float* p) {
    float v[3] = {p[0], p[1], p[2]};
    grid_tri_height_544540(global_5b7f14_get(), v);
    const float h = v[2];
    const float org[3] = {p[0], p[1], 600.0f};
    const float dir[3] = {0.0f, 0.0f, -1.0f};
    float dist = 1000000.0f;
    float hit[3];
    if (ray_sphere_tree_trace_549420(global_5b7f14_get(), org, dir, 1000.0f, hit, &dist) != 0 && h < hit[2])
        return hit[2];
    return h;
}
RE_HOOK(0x50ba30, ground_height_max_50ba30, "83 ec 28 56 8b 74 24 30 8b c6 8b 08");

// ---- Welle 15, Paket 8

namespace {
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const sound_effect_slots_init_4fa6d0 = re::orig<int __cdecl(void*, uint32_t)>(0x4fa6d0);
auto* const sound_effect_slot_add_4fa750 =
    re::orig<void __cdecl(void*, uint32_t, const float*, const float*, float)>(0x4fa750);
const float& g_float_55c2f0 = re::global<const float>(0x55c2f0);
const float& g_float_55c310 = re::global<const float>(0x55c310);
const float& g_float_55c344 = re::global<const float>(0x55c344);
const float& g_float_55c358 = re::global<const float>(0x55c358);
const float& g_float_55c4b0 = re::global<const float>(0x55c4b0);
const float& g_float_55c570 = re::global<const float>(0x55c570);

// x87 wie im Original (Zwischenwerte in Erweiterung, eine Rundung beim FSTP)
float x87_lerp_50b(int r, float c, float lo, float hi) {  // r * c * (hi - lo) + lo
    float res;
    __asm {
        fild dword ptr [r]
        fmul c
        fld hi
        fsub lo
        fmulp st(1), st
        fadd lo
        fstp res
    }
    return res;
}
float x87_mul2_add_50b(int r, float c, float m, float a) {  // r * c * m + a
    float res;
    __asm {
        fild dword ptr [r]
        fmul c
        fmul m
        fadd a
        fstp res
    }
    return res;
}
// v = r * c * m + a gerundet nach *first, Rückgabe v (ungerundet) + z
float x87_mul2_add_then_add_50b(int r, float c, float m, float a, float* first, float z) {
    float res, f1;
    __asm {
        fild dword ptr [r]
        fmul c
        fmul m
        fadd a
        fst f1
        fadd z
        fstp res
    }
    *first = f1;
    return res;
}

// Gruppe von 22 Sound-Effekt-Plätzen (0x4fa6d0) füllen, wenn sie neu angelegt wird (1): zwei Plätze an festen Punkten
// (Tabelle fixed, z + z_add, Größe w x h), 20 an Zufallspunkten im Quader box (lo xyz, hi xyz); Größe dort
// rand % 1000 * 0x55c2f0 * m + add_w bzw. + add_h, z um die Höhe angehoben; Marke je Platz rand % 16.
void sound_effect_slots_fill_50b(uint8_t* grp, uintptr_t fixed, float z_add, float w, float h, uintptr_t box, float m,
                                 float add_w, float add_h) {
    if (sound_effect_slots_init_4fa6d0(grp, 0x16) != 1) return;
    float v[5];  // Größe (2), Position (3), Lage wie im Original
    const float* t = reinterpret_cast<const float*>(fixed);
    for (uint32_t i = 0; i < 2; ++i, t += 3) {
        v[2] = t[0];
        v[3] = t[1];
        v[4] = t[2] + z_add;
        v[0] = w;
        v[1] = h;
        const int r = crt_rand_54e0bf();
        sound_effect_slot_add_4fa750(grp, i, v + 2, v, static_cast<float>(r % 16));
    }
    const float* b = reinterpret_cast<const float*>(box);
    for (uint32_t i = 2; i < 0x16; ++i) {
        const float lo0 = b[0], lo1 = b[1], lo2 = b[2], hi0 = b[3], hi1 = b[4], hi2 = b[5];
        v[2] = x87_lerp_50b(crt_rand_54e0bf() % 1000, g_float_55c2f0, lo0, hi0);
        v[3] = x87_lerp_50b(crt_rand_54e0bf() % 1000, g_float_55c2f0, lo1, hi1);
        v[4] = x87_lerp_50b(crt_rand_54e0bf() % 1000, g_float_55c2f0, lo2, hi2);
        v[0] = x87_mul2_add_50b(crt_rand_54e0bf() % 1000, g_float_55c2f0, m, add_w);
        const int rh = crt_rand_54e0bf() % 1000;
        v[4] = x87_mul2_add_then_add_50b(rh, g_float_55c2f0, m, add_h, &v[1], v[4]);
        const int r = crt_rand_54e0bf();
        sound_effect_slot_add_4fa750(grp, i, v + 2, v, static_cast<float>(r % 16));
    }
}
}  // namespace

// Sound-Effekt-Gruppe an p + 0x18: feste Punkte 0x589aa8 (z + 0x55c358, Größe 2 x 2), Quader 0x589a90, Größe mit
// 0x55c344 skaliert plus 0x55c358. Rückgabe: EAX im Original nicht belegt.
// FUNCTION: STTA 0x50c800
void __cdecl sound_effect_slots_setup_50c800(uint8_t* p) {
    sound_effect_slots_fill_50b(p + 0x18, 0x589aa8, g_float_55c358, 2.0f, 2.0f, 0x589a90, g_float_55c344,
                                g_float_55c358, g_float_55c358);
}
RE_HOOK(0x50c800, sound_effect_slots_setup_50c800, "8b 44 24 04 83 ec 2c 53 8d 58 18");

// Wie 0x50c800 an p + 0x14: feste Punkte 0x589ba0 (z + 0x55c4b0, Größe 10 x 6), Quader 0x589b88, Größe mit 0x55c310
// skaliert plus 0x55c570 (Breite) bzw. 0x55c344 (Höhe).
// FUNCTION: STTA 0x50cd10
void __cdecl sound_effect_slots_setup_50cd10(uint8_t* p) {
    sound_effect_slots_fill_50b(p + 0x14, 0x589ba0, g_float_55c4b0, 10.0f, 6.0f, 0x589b88, g_float_55c310,
                                g_float_55c570, g_float_55c344);
}
RE_HOOK(0x50cd10, sound_effect_slots_setup_50cd10, "8b 44 24 04 83 ec 2c 53 8d 58 14");

// ---- Paket w16_6
namespace {
auto* const bt_log = re::orig<int __cdecl(const char*, ...)>(0x531e00);
auto* const timer_delete = re::orig<int __cdecl(int)>(0x537560);
auto* const timer_add_537610 = re::orig<int __cdecl(int, int, int, int)>(0x537610);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, uint32_t, int*, int)>(0x538140);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const frame_stats_warmup = re::orig<void __cdecl()>(0x533f50);
auto* const quat_mul_53cef0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53cef0);
auto* const cast_vector_from_quat_4704a0 = re::orig<void __cdecl(void*, void*)>(0x4704a0);
auto* const node_recycle_by_key_511d90 = re::orig<int __cdecl(int)>(0x511d90);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
const float& g_float_one = re::global<const float>(0x55c30c);
const float& g_float_55c63c = re::global<const float>(0x55c63c);
const float& g_float_55c94c = re::global<const float>(0x55c94c);

const char* str(uint32_t addr) {
    return reinterpret_cast<const char*>(addr);
}
int to_i32(const void* p) {
    return static_cast<int>(reinterpret_cast<uintptr_t>(p));
}
}  // namespace
int __cdecl c3m4_dropship_create_50baf0(void*, float*, int);  // Nachbau weiter unten (0x50baf0)

// Nachrichtenempfänger des Landungsschiffs in C3M4 (Zustand st = (obj+0x2c) -> +8, 0x44 Byte): 1 legt an (Flags a3[0],
// Wert a3[1], Landepunkt a3[2..4], Drehung a3[5]; Höhe über 0x50ba30, Start 0x55c63c darüber, Schiff über 0x50baf0,
// Timer); 2 gibt Schiff st+0x1c und Timer frei und meldet 0x1813 an obj+0x14; 8 senkt das Schiff je Bild um
// Bildzeit * 0x55c94c bis zur Landehöhe (dann Bit 1), dreht es um st+0x28, nach über 1 s gelandet 0x50bc80 und reiht
// Nachricht 2 ein, sobald die Bedingungen aus st+4 (Bit 2: Bit 8 in st, Bit 8: Bits 0x20 und 0x40) erfüllt sind;
// 0xc1c setzt Bit 0x40 (Absetzen fertig). Danach weiter an 0x538140, Rückgabe dessen Ergebnis.
// FUNCTION: STTA 0x50b490
int __cdecl c3m4_dropship_on_message_50b490(uint8_t* obj, int a1, uint32_t msg, int* a3, int a4) {
    uint8_t* const st = at<uint8_t*>(at<void*>(obj, 0x2c), 8);
    if (msg > 8) {
        if (msg == 0xc1c) {
            bt_log(str(0x5897ec));
            at<uint32_t>(st, 0) |= 0x40;
        }
    } else if (msg == 8) {
        at<float>(st, 0xc) = frame_seconds_get() + at<float>(st, 0xc);
        uint8_t* const ship = at<uint8_t*>(st, 0x1c);
        if (!(at<uint8_t>(st, 0) & 1) && ship) {
            const float d = frame_seconds_get() * g_float_55c94c;
            at<float>(at<uint8_t*>(st, 0x1c), 0x20) = at<float>(ship, 0x20) - d;
            uint8_t* const s2 = at<uint8_t*>(st, 0x1c);
            if (!(at<float>(s2, 0x20) >= at<float>(st, 0x24))) {
                at(s2, 0x20) = at(st, 0x24);
                const uint32_t f = at<uint32_t>(st, 0) | 1;
                at(st, 0xc) = 0;
                at<uint32_t>(st, 0) = f;
            }
            float* const q = reinterpret_cast<float*>(at<uint8_t*>(st, 0x1c) + 0x24);
            quat_mul_53cef0(q, reinterpret_cast<const float*>(st + 0x28), q);
        }
        cast_vector_from_quat_4704a0(at<void*>(st, 0x1c), at<void*>(st, 0x40));
        uint32_t f = at<uint32_t>(st, 0);
        if (!(f & 8) && (f & 1) && at<float>(st, 0xc) > g_float_one) {
            spw_fields_init_flag8_50bc80(st);
            at(st, 0xc) = 0;
        }
        f = at<uint32_t>(st, 0);
        if (!(f & 0x80) && (f & 1)) {
            const uint32_t m = at<uint32_t>(st, 4);
            uint32_t ok = 1;
            if (m & 2) ok = (f >> 3) & 1;
            if (m & 8) ok &= (f >> 6) & (f >> 5) & 1;
            if (ok) {
                at<uint32_t>(st, 0) = f | 0x80;
                message_queue_add_norc_5381f0(to_i32(obj), 2, 0, 0);
            }
        }
    } else if (msg == 1) {
        bt_log(str(0x5898e4));
        for (int k = 0; k < 0x44; k += 4) at(st, k) = 0;
        at<uint8_t*>(st, 0x3c) = obj;
        at(st, 4) = a3[0];
        at(st, 0x20) = a3[1];
        const float* const pos = reinterpret_cast<const float*>(a3 + 2);
        const float h = ground_height_max_50ba30(pos);
        at<float>(st, 0x24) = h;
        if (at<uint32_t>(st, 4) & 8) at<uint32_t>(st, 4) |= 2;
        float start[3] = {pos[0], pos[1], h + g_float_55c63c};
        c3m4_dropship_create_50baf0(st, start, a3[5]);
        bt_log(str(0x5898a8), static_cast<double>(pos[0]), static_cast<double>(pos[1]), static_cast<double>(pos[2]));
        bt_log(str(0x589878), static_cast<double>(reinterpret_cast<const float*>(a3)[5]));
        bt_log(str(0x589848), static_cast<double>(at<float>(st, 0x24)));
        bt_log(str(0x58980c), static_cast<double>(start[0]), static_cast<double>(start[1]),
               static_cast<double>(start[2]));
        event_insert_if_flag8_50bd40(st);
        at(st, 8) = timer_add_537610(to_i32(obj), 1, 0, 1);
        frame_stats_warmup();
    } else if (msg == 2) {
        bt_log(str(0x589930));
        if (at(st, 0x1c) != 0 && (at<uint8_t>(st, 4) & 1)) {
            bt_log(str(0x589904), at<uint8_t*>(st, 0x1c) + 0x148);
            node_recycle_by_key_511d90(at(st, 0x1c));
            spw_object_free_53f970(at<void*>(st, 0x1c));
            at(st, 0x1c) = 0;
            at(st, 0x40) = 0;
        }
        if (at(st, 8) != 0) {
            timer_delete(at(st, 8));
            at(st, 8) = 0;
        }
        input_dispatch(at(obj, 0x14), 0x1813, to_i32(obj), 0);
    }
    return message_on_2_release_notify_538140(obj, a1, msg, a3, a4);
}
RE_HOOK(0x50b490, c3m4_dropship_on_message_50b490, "55 8b ec 83 e4 f8 83 ec 0c 8b 45 08");

// ---- Paket w17_6
namespace {
auto* const table_entry_by_name_51bb70 = re::orig<char* __cdecl(uint8_t*, const char*)>(0x51bb70);
auto* const send_11a_49ad60 = re::orig<uint8_t* __cdecl(int)>(0x49ad60);
auto* const global_5b7ec8_get = re::orig<int __cdecl()>(0x4edae0);
auto* const entries_resolve_type8_pairs_51ca70 = re::orig<int __cdecl(int, uint32_t, int)>(0x51ca70);
auto* const obj_inner_get_14_18_51cb40 = re::orig<int __cdecl(void*, int*, int*)>(0x51cb40);
auto* const dispatch_113_49ade0 = re::orig<uint8_t* __cdecl(int*, int)>(0x49ade0);
auto* const stss_set_terran_mode_51a9b0 = re::orig<int __cdecl(void*, void*)>(0x51a9b0);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const fn_4f2740 =
    re::orig<uint8_t* __cdecl(int, int, int, const char*, const void*, const void*, uint8_t*, int, int, int)>(0x4f2740);

void log_unit_pos_w17(uint32_t fmt, uint8_t* u) {
    bt_log(str(fmt), static_cast<double>(at<float>(u, 0x20)), static_cast<double>(at<float>(u, 0x24)),
           static_cast<double>(at<float>(u, 0x28)));
}
}  // namespace

// Nachrichtenempfänger C3M1SS2 (Zustand st = (obj+0x2c) -> +8, Dwords): 1 merkt a3 in st[1], Timer in st[0], a4[0] in
// st[2], löst die Tabelle 0x5895c8 auf (4 Einträge), setzt den Leutnant (zweiter Aufruf von 0x51cb40, Kennung st[6],
// Einheit st[3]) an Point01 und legt Sgt Peatree (Art 0x81, z -100) über 0x49ade0 an (st[4]); 2 meldet 0x27f an die
// Einheit von Point1 (sonst an die Einheit zu st[6]), löscht den Timer, entfernt Peatree (0x114 an 0x5b7ec4), legt
// "Kevin_Peatree" über 0x4f2740 neu an und meldet 0x93d; 0xc13 reiht Nachricht 2 ein; 0xc14 (Art a4+0xc, Sprungtabelle
// 0x50b11c): 0 Terraner-Modus (0x51a9b0) bei gebundener Einheit, 2 STSS_MESS_SETPEATREEMODE (0x1c13 mit dem Text),
// 3 Meldung 0x940, dann Logzeile mit a4[6]. Danach weiter an 0x538140, Rückgabe dessen Ergebnis.
// FUNCTION: STTA 0x50ad10
int __cdecl c3m1_ss2_on_message_50ad10(uint8_t* obj, int a1, uint32_t msg, int a3, int* a4) {
    int* const st = at<int*>(at<void*>(obj, 0x2c), 8);
    if (msg > 0xc13) {
        if (msg == 0xc14) {
            switch (static_cast<uint32_t>(a4[3])) {
                case 0: {
                    uint8_t* const e = reinterpret_cast<uint8_t*>(a3);
                    if (e && (at<uint8_t>(e, 0x40) & 4) && at(e, 0x90) != 0) stss_set_terran_mode_51a9b0(e, a4);
                    break;
                }
                case 2: {
                    char mode[64];
                    if (crt_sscanf_54d6d9(reinterpret_cast<const char*>(a4[6]), str(0x56477c), mode) == 1) {
                        void* const u = at<void*>(reinterpret_cast<void*>(a3), 0x90);
                        if (u) {
                            const int target = at(u, 0xcc);
                            if (target) input_dispatch(target, 0x1c13, to_i32(mode), 0);
                        }
                    }
                    bt_log(str(0x589604));
                    break;
                }
                case 3:
                    input_dispatch(global_5b7ec8_get(), 0x940, 0, 0);
                    break;
                default:
                    break;
            }
            bt_log(str(0x5872a0), a4[6]);
        }
    } else if (msg == 0xc13) {
        message_queue_add_norc_5381f0(to_i32(obj), 2, 0, 0);
    } else if (msg == 1) {
        st[1] = a3;
        st[0] = timer_add_537610(to_i32(obj), 1, 0, 1);
        st[2] = a4[0];
        entries_resolve_type8_pairs_51ca70(st[1], 0x5895c8, 4);
        int a = 0, b = 0, c = 0, d = 0;
        obj_inner_get_14_18_51cb40(at<void*>(obj, 0x14), &a, &b);
        obj_inner_get_14_18_51cb40(at<void*>(obj, 0x14), &c, &d);
        st[6] = c;
        st[3] = to_i32(send_11a_49ad60(c));
        char* ent = table_entry_by_name_51bb70(reinterpret_cast<uint8_t*>(st[1]), str(0x5890c0));
        at<uint32_t>(ent, 0x40) = (at<uint32_t>(ent, 0x40) & ~3u) | 4;
        at(ent, 0x90) = st[3];
        log_unit_pos_w17(0x589650, reinterpret_cast<uint8_t*>(st[3]));
        uint8_t* const comp = send_11b_49adc0();
        ent = table_entry_by_name_51bb70(reinterpret_cast<uint8_t*>(st[1]), str(0x5896a0));
        int s[16] = {};
        s[0] = 0x81;
        s[1] = at(comp, 8);
        s[4] = static_cast<int>(0xc2c80000u);  // -100.0f
        s[10] = 1;
        s[12] = 0x3f800000;  // 1.0f
        uint8_t* const sgt = dispatch_113_49ade0(s, 0);
        st[4] = to_i32(sgt);
        at<uint32_t>(at<void*>(sgt, 0xc4), 0x7c) &= ~0x80u;
        at<uint32_t>(at<void*>(reinterpret_cast<void*>(st[4]), 0xc4), 0x7c) |= 8;
        at<uint32_t>(reinterpret_cast<void*>(st[4]), 0x18) &= 0xff7fffffu;
        at<uint32_t>(reinterpret_cast<void*>(st[4]), 0x18) &= 0xef9fffffu;
        at<uint32_t>(ent, 0x40) = (at<uint32_t>(ent, 0x40) & ~3u) | 4;
        at(ent, 0x90) = st[4];
        log_unit_pos_w17(0x589620, reinterpret_cast<uint8_t*>(st[4]));
    } else if (msg == 2) {
        char* const e = table_entry_by_name_51bb70(reinterpret_cast<uint8_t*>(st[1]), str(0x5896ac));
        int target = 0;
        bool send = false;
        if (e && at(e, 0x90) != 0 && (target = at(at<void*>(e, 0x90), 0xcc)) != 0) {
            send = true;
        } else {
            uint8_t* const u = send_11a_49ad60(st[6]);
            if (u) {
                target = at(u, 0xcc);
                send = true;
            }
        }
        if (send) input_dispatch(target, 0x27f, 0, 0);
        if (st[0] != 0) {
            timer_delete(st[0]);
            st[0] = 0;
        }
        if (st[4] != 0) message_queue_add_norc_5381f0(global_5b7ec4_get(), 0x114, st[4], 0);
        const float dir[3] = {0.0f, -1.0f, 0.0f};
        char* const sgt = table_entry_by_name_51bb70(reinterpret_cast<uint8_t*>(st[1]), str(0x5896a0));
        uint8_t* const team = send_11b_49adc0();
        uint8_t* const kevin = fn_4f2740(0x7a, 0x70, 3, str(0x589690), sgt + 0x44, dir, team, 1, 1, 0);
        input_dispatch(global_5b7ec8_get(), 0x93d, at(kevin, 0x40), 0);
        bt_log(str(0x58967c));
    }
    return message_on_2_release_notify_538140(obj, a1, msg, reinterpret_cast<int*>(a3), to_i32(a4));
}
RE_HOOK(0x50ad10, c3m1_ss2_on_message_50ad10, "55 8b ec 83 e4 f8 83 ec 64 53");

// ---- Welle 20, Paket 4: große Funktionen als naked asm 1:1 ----
namespace {
auto* const stack_top_53c8f0 = re::orig<void* __cdecl(void*)>(0x53c8f0);
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const spw_find_named_child_then_541430_541a60 = re::orig<int __cdecl(int, const char*, void*, int*)>(0x541a60);
auto* const light_entry_add_53ed30 = re::orig<void* __cdecl(int, const uint32_t*, float, uint32_t, int, int)>(0x53ed30);
auto* const copy3_to_28_53f260 = re::orig<void* __cdecl(void*, const int*)>(0x53f260);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const field70_set_reciprocal_53f2c0 = re::orig<void __cdecl(void*, float)>(0x53f2c0);
auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
}  // namespace

// Gegenstück zu 0x505050 (Triebwerksflammen) mit Feldern +0x64/+0x60 (Zähler), +0x80/+0x84 und Knotentabellen 0x589da8
// (thrustbrake2) und 0x589db0 (ThrustMain1 ...); Befehle bis auf Feldversätze und Tabellen gleich. Im Dump kein
// Aufrufer. x87/Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend
// nur DS-Präfix, call über Zeiger, Sprungtabellen als cmp/je-Kette).
// FUNCTION: STTA 0x50e6b0
__declspec(naked) int __cdecl thrust_effects_50e6b0(int /*a*/, uint8_t* /*p*/, int /*b*/) {
    __asm {
        sub esp, 0x134
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x148]
        push edi
        mov edx, dword ptr [esi + 0x64]
        inc edx
        mov eax, edx
        mov dword ptr [esi + 0x64], edx
        cmp eax, 0x2
        jnz L_50e6dd
        mov eax, dword ptr [esi + 0x60]
        inc eax
        xor ebx, ebx
        mov dword ptr [esi + 0x60], eax
        mov dword ptr [esi + 0x64], ebx
        jmp L_50e6df
    L_50e6dd:
        xor ebx, ebx
    L_50e6df:
        cmp dword ptr [esi + 0x60], 0x6
        jnz L_50e6e8
        mov dword ptr [esi + 0x60], ebx
    L_50e6e8:
        mov eax, dword ptr [esp + 0x148]
        push 0x5d0760
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [ecx + 0x10]
        mov eax, dword ptr [edx + 0x50]
        mov dword ptr [esp + 0xe4], eax
        mov eax, dword ptr [eax + 0x74]
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0xfc], 0x0
        mov dword ptr [esp + 0xe0], ecx
        mov dword ptr [esp + 0x100], 0x0
        mov dword ptr [esp + 0x104], 0xbf800000
        call dword ptr [stack_top_53c8f0]
        push 0x5cee40
        mov edi, eax
        call dword ptr [stack_top_53c8f0]
        mov dword ptr [esp + 0xe0], eax
        lea edx, dword ptr [esp + 0x40]
        lea eax, dword ptr [esp + 0x100]
        push edx
        push eax
        push edi
        call dword ptr [matrix_transform_vec3_53c7d0]
        mov eax, dword ptr [esp + 0x164]
        add esp, 0x14
        cmp eax, ebx
        jnz L_50eee6
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [esi + 0x80]
        fcom dword ptr ds:[0x55c324]
        fst dword ptr [esi + 0x80]
        fnstsw ax
        test ah, 0x1
        jz L_50e7a3
        fstp st
        mov dword ptr [esi + 0x80], 0x3e19999a
        mov dword ptr [esp + 0x44], 0x1
        jmp L_50e7bc
    L_50e7a3:
        fcomp dword ptr ds:[0x55c628]
        mov dword ptr [esp + 0x44], 0x1
        fnstsw ax
        test ah, 0x1
        jnz L_50e7bc
        mov dword ptr [esp + 0x44], ebx
    L_50e7bc:
        lea ebp, dword ptr [esi + 0x78]
        mov dword ptr [esp + 0xc4], 0x589da8
        mov dword ptr [esp + 0xc8], ebp
    L_50e7d1:
        mov eax, dword ptr [esp + 0xc4]
        lea ecx, dword ptr [esp + 0xf4]
        lea edx, dword ptr [esp + 0x104]
        push ecx
        mov ecx, dword ptr [eax]
        push edx
        mov edx, dword ptr [esi + 0xc]
        push ecx
        push edx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_50e819
        mov eax, dword ptr [esp + 0x134]
        mov ecx, dword ptr [esp + 0x138]
        mov edx, dword ptr [esp + 0x13c]
        mov dword ptr [esi + 0x48], eax
        mov dword ptr [esi + 0x4c], ecx
        mov dword ptr [esi + 0x50], edx
    L_50e819:
        fld dword ptr [esp + 0x13c]
        fsub dword ptr ds:[0x55c3b0]
        mov eax, dword ptr [esp + 0x134]
        mov ecx, dword ptr [esp + 0x138]
        mov dword ptr [esi + 0x54], eax
        mov dword ptr [esi + 0x58], ecx
        fstp dword ptr [esi + 0x5c]
        mov eax, dword ptr [ebp]
        lea edi, dword ptr [esi + 0x48]
        cmp eax, ebx
        jnz L_50e868
        push ebx
        push 0x1
        push 0xff88ccff
        push 0x41200000
        push edi
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [light_entry_add_53ed30]
        add esp, 0x18
        mov dword ptr [ebp], eax
        jmp L_50e8b1
    L_50e868:
        push edi
        push eax
        call dword ptr [copy3_to_28_53f260]
        fld dword ptr ds:[0x5bb180]
        fadd dword ptr ds:[0x55c31c]
        fstp dword ptr ds:[0x5bb180]
        mov edx, dword ptr ds:[0x5bb180]
        push edx
        call dword ptr [fpu_cos]
        fadd dword ptr ds:[0x55c354]
        mov eax, dword ptr [ebp]
        add esp, 0x8
        fmul dword ptr ds:[0x55c344]
        fadd dword ptr ds:[0x55c3ec]
        fstp dword ptr [esp]
        push eax
        call dword ptr [field70_set_reciprocal_53f2c0]
        add esp, 0x8
    L_50e8b1:
        fld dword ptr [esi + 0x54]
        fsub dword ptr [edi]
        lea ecx, dword ptr [esp + 0x1c]
        push ecx
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esi + 0x58]
        fsub dword ptr [esi + 0x4c]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esi + 0x5c]
        fsub dword ptr [esi + 0x50]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x44]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x1c]
        fsubp st(1), st
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x44]
        fmul dword ptr [esp + 0x14]
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x18]
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jnz L_50ebb4
        mov edx, edi
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x5c], eax
        mov eax, edi
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x60], ecx
        mov ecx, dword ptr [eax]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x78], ecx
        mov dword ptr [esp + 0x64], edx
        mov edx, dword ptr [eax + 0x4]
        lea ecx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x7c], edx
        mov eax, dword ptr [eax + 0x8]
        push ecx
        mov dword ptr [esp + 0x84], eax
        call dword ptr [vec3_normalize_53ca50]
        add esp, 0x4
        fstp st
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_50e97d
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_50e97d:
        mov dword ptr [esp + 0x28], eax
        fild dword ptr [esp + 0x28]
        fsubr dword ptr ds:[0x55c3b0]
        fmul dword ptr [esi + 0x70]
        fld dword ptr [esp + 0x10]
        fmul st, st(1)
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x14]
        fmul st, st(1)
        fstp dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x5c]
        fadd dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x64]
        fadd st, st(1)
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0x78]
        fadd dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0xb0]
        fld dword ptr [esp + 0x7c]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0xb4]
        fadd dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x5c]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x64]
        fadd dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x78]
        fsub dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x7c]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fsub dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x94]
        fsub dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x98]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x9c]
        fsub dword ptr [esp + 0x24]
        mov eax, dword ptr [esi + 0x60]
        mov dword ptr [esp + 0xf0], ebx
        mov edx, eax
        mov dword ptr [esp + 0xe8], ebx
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0xb0]
        fadd dword ptr [esp + 0x1c]
        and edx, 0x1
        lea ebx, dword ptr [esp + 0x5c]
        mov dword ptr [esp + 0xec], edx
        mov ebp, 0x4
        fstp dword ptr [esp + 0xb0]
        fld dword ptr [esp + 0xb4]
        fadd dword ptr [esp + 0x20]
        shr eax, 0x1
        mov dword ptr [esp + 0xe4], eax
        fstp dword ptr [esp + 0xb4]
        fadd dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0xb8]
        fild qword ptr [esp + 0xec]
        fmul dword ptr ds:[0x55c458]
        fmul dword ptr ds:[0x55c454]
        fst dword ptr [esp + 0x84]
        fst dword ptr [esp + 0x68]
        fadd dword ptr ds:[0x55c450]
        fst dword ptr [esp + 0xbc]
        fstp dword ptr [esp + 0xa0]
        fild qword ptr [esp + 0xe4]
        fmul dword ptr ds:[0x55c44c]
        fmul dword ptr ds:[0x55c454]
        fst dword ptr [esp + 0xc0]
        fst dword ptr [esp + 0x6c]
        fadd dword ptr ds:[0x55c448]
        fst dword ptr [esp + 0xa4]
        fstp dword ptr [esp + 0x88]
    L_50eb66:
        mov ecx, dword ptr [esp + 0xd8]
        lea eax, dword ptr [esp + 0xcc]
        push eax
        push ebx
        push ecx
        call dword ptr [vec3_transform]
        mov eax, dword ptr [esp + 0xd8]
        mov ecx, dword ptr [esp + 0xdc]
        mov edx, ebx
        add esp, 0xc
        add ebx, 0x1c
        dec ebp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0xd4]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
        mov dword ptr [ebx - 0x20], 0xffffffff
        jnz L_50eb66
        mov ebp, dword ptr [esp + 0xc8]
        xor ebx, ebx
    L_50ebb4:
        mov edx, dword ptr [esi + 0x44]
        lea ecx, dword ptr [esp + 0x38]
        push -0x1
        push ecx
        mov ecx, dword ptr [esp + 0xe8]
        push edx
        mov edx, dword ptr [esp + 0xe8]
        push 0x1
        lea eax, dword ptr [esp + 0x64]
        push 0x4
        push eax
        push ecx
        call dword ptr [edx + 0xf0]
        mov eax, dword ptr [esp + 0x60]
        add esp, 0x1c
        cmp eax, 0x1
        jnz L_50eeb5
        fld dword ptr [esi + 0x50]
        fadd dword ptr ds:[0x55c30c]
        mov eax, dword ptr [esp + 0x134]
        mov ecx, dword ptr [esp + 0x138]
        mov dword ptr [esi + 0x54], eax
        mov eax, edi
        mov edx, dword ptr [esp + 0x13c]
        mov dword ptr [esi + 0x58], ecx
        fst dword ptr [esi + 0x50]
        fld dword ptr [esp + 0x134]
        fsub dword ptr [edi]
        mov ecx, dword ptr [eax]
        mov dword ptr [esi + 0x5c], edx
        mov dword ptr [esp + 0x5c], ecx
        mov ecx, dword ptr [edi]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x138]
        fsub dword ptr [esi + 0x4c]
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x78], ecx
        mov dword ptr [esp + 0x60], edx
        mov edx, dword ptr [edi + 0x4]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x13c]
        fsub st, st(1)
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x7c], edx
        mov dword ptr [esp + 0x64], eax
        mov eax, dword ptr [edi + 0x8]
        fstp dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x80], eax
        fstp st
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x18]
        fsubp st(1), st
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x10]
        fsubp st(1), st
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x14]
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c354]
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c354]
        fstp dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c354]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x5c]
        fadd st, st(1)
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x64]
        fadd dword ptr [esp + 0x50]
        fstp dword ptr [esp + 0x9c]
        fadd dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x7c]
        fadd dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0x84], 0x0
        mov dword ptr [esp + 0x68], 0x0
        mov dword ptr [esp + 0xbc], 0x3f000000
        mov dword ptr [esp + 0xa0], 0x3f000000
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0x80]
        fadd dword ptr [esp + 0x50]
        mov dword ptr [esp + 0xc0], 0x0
        mov dword ptr [esp + 0x6c], 0x0
        mov dword ptr [esp + 0xa4], 0x3f000000
        mov dword ptr [esp + 0x88], 0x3f000000
        fstp dword ptr [esp + 0xb8]
        fld dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x34]
        lea edi, dword ptr [esp + 0x5c]
        mov ebx, 0x4
        fld st
        fadd dword ptr [esp + 0x5c]
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0x60]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [esp + 0x64]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x78]
        fsub st, st(1)
        fstp dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x7c]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fsub dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x94]
        fsub st, st(1)
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x98]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x9c]
        fsub dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x9c]
        fadd st, st(1)
        fstp dword ptr [esp + 0xb0]
        fstp st
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0xb4]
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [esp + 0xb8]
        fstp dword ptr [esp + 0xb8]
    L_50ee42:
        mov edx, dword ptr [esp + 0xd8]
        lea ecx, dword ptr [esp + 0xcc]
        push ecx
        push edi
        push edx
        call dword ptr [vec3_transform]
        mov ecx, dword ptr [esp + 0xd8]
        mov edx, dword ptr [esp + 0xdc]
        mov eax, edi
        add esp, 0xc
        add edi, 0x1c
        dec ebx
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0xd4]
        mov dword ptr [eax + 0x4], edx
        mov dword ptr [eax + 0x8], ecx
        mov dword ptr [edi - 0x20], 0xffffffff
        jnz L_50ee42
        mov eax, dword ptr [esi + 0x68]
        lea edx, dword ptr [esp + 0x38]
        push -0x1
        push edx
        mov edx, dword ptr [esp + 0xe8]
        push eax
        mov eax, dword ptr [esp + 0xe8]
        push 0x1
        lea ecx, dword ptr [esp + 0x64]
        push 0x4
        push ecx
        push edx
        call dword ptr [eax + 0xf0]
        add esp, 0x1c
        xor ebx, ebx
    L_50eeb5:
        mov eax, dword ptr [esp + 0xc4]
        add ebp, 0x4
        add eax, 0x4
        mov dword ptr [esp + 0xc8], ebp
        cmp eax, 0x589db0
        mov dword ptr [esp + 0xc4], eax
        jc L_50e7d1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x134
        ret
    L_50eee6:
        mov edi, 0x1
        cmp eax, edi
        jnz L_50f5ec
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [esi + 0x84]
        fcom dword ptr ds:[0x55c324]
        fst dword ptr [esi + 0x84]
        fnstsw ax
        test ah, 0x1
        jz L_50ef23
        fstp st
        mov dword ptr [esi + 0x84], 0x3e19999a
        mov dword ptr [esp + 0x44], edi
        jmp L_50ef38
    L_50ef23:
        fcomp dword ptr ds:[0x55c628]
        mov dword ptr [esp + 0x44], edi
        fnstsw ax
        test ah, 0x1
        jnz L_50ef38
        mov dword ptr [esp + 0x44], ebx
    L_50ef38:
        mov eax, 0x589db0
        lea ebx, dword ptr [esi + 0x48]
        mov dword ptr [esp + 0xc8], eax
    L_50ef47:
        mov eax, dword ptr [eax]
        lea ecx, dword ptr [esp + 0xf4]
        lea edx, dword ptr [esp + 0x104]
        push ecx
        mov ecx, dword ptr [esi + 0xc]
        push edx
        push eax
        push ecx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_50ef87
        mov edx, dword ptr [esp + 0x134]
        mov eax, dword ptr [esp + 0x138]
        mov ecx, dword ptr [esp + 0x13c]
        mov dword ptr [ebx], edx
        mov dword ptr [esi + 0x4c], eax
        mov dword ptr [esi + 0x50], ecx
    L_50ef87:
        fld dword ptr [esp + 0x134]
        fadd dword ptr [ebx]
        fst dword ptr [esi + 0x54]
        fld dword ptr [esp + 0x138]
        fadd dword ptr [esi + 0x4c]
        lea edx, dword ptr [esp + 0x1c]
        fst dword ptr [esp + 0x28]
        fstp dword ptr [esi + 0x58]
        fld dword ptr [esp + 0x13c]
        fadd dword ptr [esi + 0x50]
        push edx
        fst dword ptr [esp + 0xc8]
        fstp dword ptr [esi + 0x5c]
        fsub dword ptr [ebx]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x2c]
        fsub dword ptr [esi + 0x4c]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0xc8]
        fsub dword ptr [esi + 0x50]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x44]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x1c]
        fsubp st(1), st
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x44]
        fmul dword ptr [esp + 0x14]
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x18]
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jnz L_50f2e3
        mov eax, ebx
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x5c], ecx
        mov ecx, ebx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x60], edx
        mov edx, dword ptr [ecx]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x78], edx
        mov dword ptr [esp + 0x64], eax
        mov eax, dword ptr [ecx + 0x4]
        lea edx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x7c], eax
        mov ecx, dword ptr [ecx + 0x8]
        push edx
        mov dword ptr [esp + 0x84], ecx
        call dword ptr [vec3_normalize_53ca50]
        add esp, 0x4
        fstp st
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_50f086
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_50f086:
        mov dword ptr [esp + 0x28], eax
        fild dword ptr [esp + 0x28]
        fadd dword ptr ds:[0x55c570]
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x48]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_50f0ad
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_50f0ad:
        mov dword ptr [esp + 0x28], eax
        fild dword ptr [esp + 0x28]
        fadd dword ptr ds:[0x55c570]
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x4c]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_50f0d4
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_50f0d4:
        mov dword ptr [esp + 0x28], eax
        fild dword ptr [esp + 0x28]
        fadd dword ptr ds:[0x55c570]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x5c]
        fadd dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x64]
        fadd st, st(1)
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0x78]
        fadd dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0xb0]
        fld dword ptr [esp + 0x7c]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0xb4]
        fadd dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c330]
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x34]
        fld st
        fadd dword ptr [esp + 0x5c]
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0x60]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [esp + 0x64]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x78]
        fsub st, st(1)
        fstp dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x7c]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fsub dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x94]
        fsub st, st(1)
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x98]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x9c]
        fsub dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x9c]
        fadd dword ptr [esp + 0xb0]
        fstp dword ptr [esp + 0xb0]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0xb4]
        mov eax, dword ptr [esi + 0x60]
        lea edi, dword ptr [esp + 0x5c]
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0x34]
        fadd st, st(1)
        mov ecx, eax
        mov ebp, 0x4
        and ecx, 0x1
        fstp dword ptr [esp + 0xb8]
        mov dword ptr [esp + 0xe4], ecx
        xor ecx, ecx
        fstp st
        mov dword ptr [esp + 0xe8], ecx
        mov dword ptr [esp + 0xf0], ecx
        fild qword ptr [esp + 0xe4]
        shr eax, 0x1
        mov dword ptr [esp + 0xec], eax
        fmul dword ptr ds:[0x55c458]
        fmul dword ptr ds:[0x55c454]
        fst dword ptr [esp + 0x84]
        fst dword ptr [esp + 0x68]
        fadd dword ptr ds:[0x55c450]
        fst dword ptr [esp + 0xbc]
        fstp dword ptr [esp + 0xa0]
        fild qword ptr [esp + 0xec]
        fmul dword ptr ds:[0x55c44c]
        fmul dword ptr ds:[0x55c454]
        fst dword ptr [esp + 0xc0]
        fst dword ptr [esp + 0x6c]
        fadd dword ptr ds:[0x55c448]
        fst dword ptr [esp + 0xa4]
        fstp dword ptr [esp + 0x88]
    L_50f29e:
        mov eax, dword ptr [esp + 0xd8]
        lea edx, dword ptr [esp + 0xcc]
        push edx
        push edi
        push eax
        call dword ptr [vec3_transform]
        mov edx, dword ptr [esp + 0xd8]
        mov eax, dword ptr [esp + 0xdc]
        mov ecx, edi
        add esp, 0xc
        add edi, 0x1c
        dec ebp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0xd4]
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], edx
        mov dword ptr [edi - 0x20], 0xffffffff
        jnz L_50f29e
    L_50f2e3:
        mov ecx, dword ptr [esi + 0x44]
        lea eax, dword ptr [esp + 0x38]
        push -0x1
        push eax
        mov eax, dword ptr [esp + 0xe8]
        push ecx
        mov ecx, dword ptr [esp + 0xe8]
        push 0x1
        lea edx, dword ptr [esp + 0x64]
        push 0x4
        push edx
        push eax
        call dword ptr [ecx + 0xf0]
        mov eax, dword ptr [esp + 0x60]
        add esp, 0x1c
        cmp eax, 0x1
        jnz L_50f5d0
        fld dword ptr [esi + 0x50]
        fadd dword ptr ds:[0x55c30c]
        lea eax, dword ptr [esi + 0x54]
        mov edx, ebx
        mov ecx, eax
        mov edi, dword ptr [edx]
        mov dword ptr [ecx], edi
        mov edi, dword ptr [edx + 0x4]
        mov dword ptr [ecx + 0x4], edi
        mov edx, dword ptr [edx + 0x8]
        fst dword ptr [esi + 0x50]
        mov dword ptr [ecx + 0x8], edx
        fld dword ptr [eax]
        fsub dword ptr [ebx]
        mov eax, ebx
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esi + 0x58]
        fsub dword ptr [esi + 0x4c]
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x5c], ecx
        mov ecx, ebx
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esi + 0x5c]
        fsub st, st(1)
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x60], edx
        mov edx, dword ptr [ecx]
        fstp dword ptr [esp + 0x18]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x78], edx
        fstp st
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x64], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x7c], eax
        fsubp st(1), st
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x80], ecx
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x10]
        fsubp st(1), st
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x14]
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c354]
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c354]
        fstp dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c354]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x5c]
        fadd st, st(1)
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x64]
        fadd dword ptr [esp + 0x50]
        fstp dword ptr [esp + 0x9c]
        mov dword ptr [esp + 0x84], 0x0
        mov dword ptr [esp + 0x68], 0x0
        fadd dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x7c]
        fadd dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0xbc], 0x3f000000
        mov dword ptr [esp + 0xa0], 0x3f000000
        mov dword ptr [esp + 0xc0], 0x0
        mov dword ptr [esp + 0x6c], 0x0
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0x80]
        fadd dword ptr [esp + 0x50]
        mov dword ptr [esp + 0xa4], 0x3f000000
        mov dword ptr [esp + 0x88], 0x3f000000
        lea edi, dword ptr [esp + 0x5c]
        mov ebp, 0x4
        fstp dword ptr [esp + 0xb8]
        fld dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x34]
        fld st
        fadd dword ptr [esp + 0x5c]
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0x60]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [esp + 0x64]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x78]
        fsub st, st(1)
        fstp dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x7c]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fsub dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x94]
        fsub st, st(1)
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x98]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x9c]
        fsub dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x9c]
        fadd st, st(1)
        fstp dword ptr [esp + 0xb0]
        fstp st
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0xb4]
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [esp + 0xb8]
        fstp dword ptr [esp + 0xb8]
    L_50f55f:
        mov eax, dword ptr [esp + 0xd8]
        lea edx, dword ptr [esp + 0xcc]
        push edx
        push edi
        push eax
        call dword ptr [vec3_transform]
        mov edx, dword ptr [esp + 0xd8]
        mov eax, dword ptr [esp + 0xdc]
        mov ecx, edi
        add esp, 0xc
        add edi, 0x1c
        dec ebp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0xd4]
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], edx
        mov dword ptr [edi - 0x20], 0xffffffff
        jnz L_50f55f
        mov ecx, dword ptr [esi + 0x68]
        lea eax, dword ptr [esp + 0x38]
        push -0x1
        push eax
        mov eax, dword ptr [esp + 0xe8]
        push ecx
        mov ecx, dword ptr [esp + 0xe8]
        push 0x1
        lea edx, dword ptr [esp + 0x64]
        push 0x4
        push edx
        push eax
        call dword ptr [ecx + 0xf0]
        add esp, 0x1c
    L_50f5d0:
        mov eax, dword ptr [esp + 0xc8]
        add eax, 0x4
        cmp eax, 0x589dbc
        mov dword ptr [esp + 0xc8], eax
        jc L_50ef47
    L_50f5ec:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x134
        ret
    }
}
RE_HOOK(0x50e6b0, thrust_effects_50e6b0, "81 ec 34 01 00 00 53 55 56");

// ---- Welle 21, Paket 0: Funktionen mit Sprungtabellen als naked asm 1:1 ----
namespace {
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
auto* const file_load_dispatch_wrapper_545d20 =
    re::orig<int __cdecl(const char* path, void* display, int* out, int a)>(0x545d20);
auto* const euler_xyz_to_quat_53d170 = re::orig<void __cdecl(const float*, float*)>(0x53d170);
auto* const vec4_normalize_53cd80 = re::orig<void __cdecl(float*)>(0x53cd80);
auto* const dynamic_object_create_5400b0 = re::orig<int __cdecl(int, int, int, int, int, int)>(0x5400b0);
auto* const set_name_field_148_542720 = re::orig<char* __cdecl(int, const char*)>(0x542720);
auto* const set_heading_sin_cos_50bc20 = re::orig<void __cdecl(void*, const float*)>(0x50bc20);
auto* const spw_find_trace_by_name_5401a0 = re::orig<int __cdecl(void*, const char*)>(0x5401a0);
auto* const entry_find_or_create_511c10 = re::orig<int __cdecl(int, int*, int)>(0x511c10);
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);  // Argument in ST0, Ergebnis in EDX:EAX
auto* const global_5b7ef4_get = re::orig<int __cdecl()>(0x4effb0);
auto* const node_add_pos_pair_4a46f0 = re::orig<int __cdecl(void*, const int*, const int*)>(0x4a46f0);
}  // namespace

// C3M4: Landungsschiff aus Pows_DS10.pow laden und bei pos mit Drehung erzeugen, Namen setzen, fünf Spuren
// (Namen 0x589788) nach 0x5cdd20 suchen, Eintrag über 0x511c10. Rückgabe: EAX wie im Original.
// Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix,
// call über Zeiger bzw. direkt und Sprungtabellen als cmp/je-Kette).
// FUNCTION: STTA 0x50baf0
__declspec(naked) int __cdecl c3m4_dropship_create_50baf0(void*, float*, int) {
    __asm {
        sub esp, 0x38
        push esi
        push edi
        mov edi, dword ptr [esp + 0x44]
        push 0x3f800000
        lea esi, dword ptr [edi + 0x38]
        push esi
        call dword ptr [display_get]
        push eax
        push 0x5657dc
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov eax, dword ptr [esp + 0x5c]
        lea ecx, dword ptr [edi + 0x28]
        lea edx, dword ptr [esp + 0x18]
        push ecx
        push edx
        mov dword ptr [esp + 0x20], 0x0
        mov dword ptr [esp + 0x24], 0x0
        mov dword ptr [esp + 0x28], eax
        call dword ptr [euler_xyz_to_quat_53d170]
        lea eax, dword ptr [esp + 0x44]
        push eax
        call dword ptr [vec4_normalize_53cd80]
        mov ecx, dword ptr [esp + 0x64]
        add esp, 0x1c
        mov dword ptr [esp + 0x3c], 0x3f800000
        mov edx, dword ptr [ecx]
        push 0x0
        mov dword ptr [esp + 0x24], edx
        lea edx, dword ptr [esp + 0x24]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [ecx + 0x8]
        push 0x0
        push 0x0
        push eax
        mov dword ptr [esp + 0x3c], ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        add esp, 0x18
        mov dword ptr [edi + 0x1c], eax
        test eax, eax
        jz L_50bc0c
        mov ecx, dword ptr [edi + 0x20]
        push ecx
        push 0x5899f4
        call dword ptr [bt_log]
        mov eax, dword ptr [edi + 0x20]
        add esp, 0x8
        test eax, eax
        jz L_50bbb1
        mov edx, dword ptr [edi + 0x1c]
        push eax
        push edx
        call dword ptr [set_name_field_148_542720]
        add esp, 0x8
    L_50bbb1:
        lea eax, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x14], 0xbf800000
        push eax
        push edi
        mov dword ptr [esp + 0x20], 0x0
        mov dword ptr [esp + 0x24], 0x0
        call dword ptr [set_heading_sin_cos_50bc20]
        add esp, 0x8
        xor esi, esi
    L_50bbd9:
        mov ecx, dword ptr [esi + 0x589788]
        mov edx, dword ptr [edi + 0x1c]
        push ecx
        push edx
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [esi + 0x5cdd20], eax
        add esi, 0x4
        add esp, 0x8
        cmp esi, 0x14
        jc L_50bbd9
        mov ecx, dword ptr [edi + 0x1c]
        lea eax, dword ptr [edi + 0x40]
        push 0x1
        push eax
        push ecx
        call dword ptr [entry_find_or_create_511c10]
        add esp, 0xc
    L_50bc0c:
        pop edi
        pop esi
        add esp, 0x38
        ret
    }
}
RE_HOOK(0x50baf0, c3m4_dropship_create_50baf0, "83 ec 38 56 57 8b 7c 24 44");

// Wenn obj+8 gesetzt: Richtung aus der Drehung (quat_rotate_vec3_53d050), Versatz +0x1c..+0x30, Farbe per __ftol,
// zwei Effekte 0x1313 nebeneinander erzeugen (+0x10/+0x14, node_add_pos_pair_4a46f0), Flag 8 in +0xc. Rückgabe wie EAX.
// Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix,
// call über Zeiger bzw. direkt und Sprungtabellen als cmp/je-Kette).
// FUNCTION: STTA 0x50d940
__declspec(naked) int __cdecl fx_1313_pair_spawn_50d940(void*, float*) {
    __asm {
        sub esp, 0x9c
        push ebp
        push esi
        push edi
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x3c], 0xbf800000
        mov dword ptr [esp + 0x40], 0x0
        call dword ptr [global_5b7f14_get]
        mov esi, dword ptr [esp + 0xac]
        mov ebp, eax
        xor edi, edi
        cmp dword ptr [esi + 0x8], edi
        jz L_50dc2e
        push ebx
        mov ebx, dword ptr [esp + 0xb4]
        lea eax, dword ptr [esp + 0x24]
        lea ecx, dword ptr [esp + 0x3c]
        push eax
        lea edx, dword ptr [ebx + 0xc]
        push ecx
        push edx
        call dword ptr [quat_rotate_vec3_53d050]
        fld dword ptr [esp + 0x30]
        fmul dword ptr ds:[0x55c66c]
        fld dword ptr [esp + 0x34]
        fmul dword ptr ds:[0x55c66c]
        mov dword ptr [esp + 0x24], edi
        add esp, 0xc
        fstp dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c66c]
        mov dword ptr [esi + 0x18], edi
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x28]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr ds:[0x55c324]
        fld dword ptr [esp + 0x28]
        fsub st, st(1)
        fstp dword ptr [esp + 0x10]
        fsub dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c3ec]
        fstp dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c3ec]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c3ec]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c678]
        fst dword ptr [esp + 0x34]
        fstp dword ptr [esi + 0x1c]
        fld st
        fmul dword ptr ds:[0x55c678]
        fst dword ptr [esp + 0x30]
        fstp dword ptr [esi + 0x20]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c678]
        fadd dword ptr ds:[0x55c670]
        fst dword ptr [esp + 0x38]
        fstp dword ptr [esi + 0x24]
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c674]
        fstp dword ptr [esi + 0x28]
        fmul dword ptr ds:[0x55c674]
        fstp dword ptr [esi + 0x2c]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c674]
        fstp dword ptr [esi + 0x30]
        fld dword ptr [ebp + 0x138]
        call dword ptr [__ftol]
        add eax, 0x1fe
        mov dword ptr [esp + 0x20], edi
        mov dword ptr [esp + 0x1c], eax
        fild qword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c40c]
        call dword ptr [__ftol]
        fld dword ptr [ebp + 0x13c]
        mov edi, eax
        call dword ptr [__ftol]
        add eax, 0x1fe
        mov dword ptr [esp + 0x20], 0x0
        mov dword ptr [esp + 0x1c], eax
        fild qword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c40c]
        call dword ptr [__ftol]
        fld dword ptr [ebp + 0x140]
        mov dword ptr [esp + 0x1c], eax
        call dword ptr [__ftol]
        add eax, 0x1fe
        mov dword ptr [esp + 0x14], 0x0
        mov dword ptr [esp + 0x10], eax
        fild qword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c40c]
        call dword ptr [__ftol]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [ebx]
        mov ecx, dword ptr [esp + 0x1c]
        mov edx, edi
        or edx, 0xffffdc00
        mov ebp, 0x2
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [ebx + 0x4]
        shl edx, 0x8
        shl edi, 0x8
        fstp dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x38]
        fadd dword ptr [ebx + 0x8]
        or edx, ecx
        or edi, ecx
        shl edx, 0x8
        fstp dword ptr [esp + 0x5c]
        shl edi, 0x8
        fmul dword ptr ds:[0x55c388]
        or edx, eax
        or edi, eax
        lea ebx, dword ptr [esi + 0x10]
        mov dword ptr [esp + 0x90], edi
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x4c]
        fmul dword ptr ds:[0x55c388]
        mov dword ptr [esp + 0x8c], edx
        mov dword ptr [esp + 0x7c], ebp
        mov dword ptr [esp + 0x80], 0x40800000
        mov dword ptr [esp + 0x6c], 0x3d99999a
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x50]
        fmul dword ptr ds:[0x55c388]
        mov dword ptr [esp + 0x70], 0x3ecccccd
        mov dword ptr [esp + 0x84], 0x3f2b851f
        mov dword ptr [esp + 0xa8], 0xc0e4
        mov dword ptr [esp + 0x9c], 0x3
        fstp dword ptr [esp + 0x68]
        mov dword ptr [esp + 0xa0], 0x6
        mov edi, ebx
    L_50dbcb:
        lea eax, dword ptr [esp + 0x54]
        push 0x0
        push eax
        push 0x1313
        call dword ptr [global_5b7ef4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [edi], eax
        test ebx, ebx
        jz L_50dbfe
        lea ecx, dword ptr [esp + 0x60]
        lea edx, dword ptr [esp + 0x54]
        push ecx
        push edx
        push eax
        call dword ptr [node_add_pos_pair_4a46f0]
        add esp, 0xc
    L_50dbfe:
        fld dword ptr [esp + 0x54]
        fadd dword ptr [esi + 0x28]
        add edi, 0x4
        dec ebp
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x58]
        fadd dword ptr [esi + 0x2c]
        fstp dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x5c]
        fadd dword ptr [esi + 0x30]
        fstp dword ptr [esp + 0x5c]
        jnz L_50dbcb
        mov eax, dword ptr [esi + 0xc]
        pop ebx
        or al, 0x8
        mov dword ptr [esi + 0xc], eax
    L_50dc2e:
        pop edi
        pop esi
        pop ebp
        add esp, 0x9c
        ret
    }
}
RE_HOOK(0x50d940, fx_1313_pair_spawn_50d940, "81 ec 9c 00 00 00 55 56");
