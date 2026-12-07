// Nachbauten aus dem Adressbereich 0x500000 bis 0x50ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
auto* const heap_alloc_zero = re::orig<void* __cdecl(void* heap, int size)>(0x5323e0);
void*& g_main_heap = re::global<void*>(0x869d3c);

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
}  // namespace

// Legt einen 0x18 Byte großen Block aus dem Haupt-Heap an und hängt ihn bei +4 ein, 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x500800
int __cdecl alloc_block_field4_500800(void* p) {
    void* n = heap_alloc_zero(g_main_heap, 0x18);
    at<void*>(p, 4) = n;
    if (!n) return 0;
    at(n, 0) = 0;
    at(p, 0) = 0;
    return 1;
}
RE_HOOK(0x500800, alloc_block_field4_500800, "a1 3c 9d 86 00 6a 18 50");

// Index von v in der Tabelle ab +0x30 (Anzahl bei +0x80), sonst -1 wenn v dem Feld +0x14 entspricht, sonst -2.
// FUNCTION: STTA 0x503740
int __cdecl table30_index_of_503740(void* p, int v) {
    int n = at(p, 0x80);
    int i = 0;
    if (n > 0) {
        const int* t = reinterpret_cast<const int*>(static_cast<uint8_t*>(p) + 0x30);
        do {
            if (*t == v) return i;
            ++i;
            ++t;
        } while (i < n);
    }
    return (at(p, 0x14) == v) - 2;
}
RE_HOOK(0x503740, table30_index_of_503740, "56 8b 74 24 08 33 c0 57");

// 1, wenn v in der Tabelle ab +0x70 (Anzahl bei +0x6c, ohne Vorzeichen) steht.
// FUNCTION: STTA 0x50fda0
int __cdecl table70_contains_50fda0(void* p, int v) {
    uint32_t n = at<uint32_t>(p, 0x6c);
    const int* t = reinterpret_cast<const int*>(static_cast<uint8_t*>(p) + 0x70);
    for (uint32_t i = 0; i < n; ++i) {
        if (t[i] == v) return 1;
    }
    return 0;
}
RE_HOOK(0x50fda0, table70_contains_50fda0, "8b 4c 24 04 33 c0 56 8b 51 6c");

// ---- Welle 6, Paket 3 (65 bis 100 Byte)
namespace {
auto* const unit_type_entry = re::orig<char** __cdecl(int)>(0x49b770);
}  // namespace

// Index (0 bis 0xd5) des Eintrags in der Einheitentabelle, dessen Name gleich name ist; sonst -1.
// FUNCTION: STTA 0x5036e0
int __cdecl unit_type_index_by_name_5036e0(const char* name) {
    for (uint32_t i = 0; i < 0xd6; i++) {
        const char* entry = *unit_type_entry(static_cast<int>(i));
        if (strcmp(entry, name) == 0) return static_cast<int>(i);
    }
    return -1;
}
RE_HOOK(0x5036e0, unit_type_index_by_name_5036e0, "53 55 8b 6c 24 0c 56 57 33 ff");

// Richtung aus dem Vektor v (atan2(-x, y) * k + c) als Sinus und Kosinus in das Objekt +0x1c (+0x2c, +0x30),
// +0x24/+0x28 auf 0.
// FUNCTION: STTA 0x50bc20
__declspec(naked) void __cdecl set_heading_sin_cos_50bc20(void*, const float*) {
    __asm {
        push esi
        mov esi, [esp + 8]
        push edi
        xor edi, edi
        cmp [esi + 0x1c], edi
        jz done
        mov eax, [esp + 0x10]
        mov ecx, [eax + 4]
        fld dword ptr [eax]
        push ecx
        push ecx
        fchs
        fstp dword ptr [esp]
        mov eax, 0x53c590
        call eax
        mov eax, 0x55c308
        fmul dword ptr [eax]
        mov edx, [esi + 0x1c]
        mov eax, 0x55c338
        fadd dword ptr [eax]
        mov [edx + 0x24], edi
        mov eax, [esi + 0x1c]
        mov [eax + 0x28], edi
        fstp dword ptr [esp + 0x14]
        mov edi, [esp + 0x14]
        push edi
        mov eax, 0x53c9e0
        call eax
        mov ecx, [esi + 0x1c]
        push edi
        fstp dword ptr [ecx + 0x2c]
        mov eax, 0x53c9d0
        call eax
        mov edx, [esi + 0x1c]
        add esp, 0x10
        fstp dword ptr [edx + 0x30]
    done:
        pop edi
        pop esi
        ret
    }
}
RE_HOOK(0x50bc20, set_heading_sin_cos_50bc20, "56 8b 74 24 08 57 33 ff 39 7e 1c");

// ---- Welle 7, Paket 3 (101 bis 160 Byte)

// Zieht 16 Bytes ab +0x48 je 15 ab (nur wenn +0x4b != 0), skaliert die Floats +0x40, +0x44, +0x1c mit 0x55c944
// und setzt bei +0x4b < 2 Bit 0x80000 und löscht Bit 6 in +0x10. Gibt 1 zurück.
// FUNCTION: STTA 0x500910
int __cdecl bytes48_sub15_scale_floats_500910(uint8_t* p) {
    if (p[0x4b] != 0) {
        for (int i = 0x48; i < 0x58; ++i) p[i] = static_cast<uint8_t>(p[i] + 0xf1);
    }
    const float& k = re::global<const float>(0x55c944);
    at<float>(p, 0x40) = at<float>(p, 0x40) * k;
    at<float>(p, 0x44) = at<float>(p, 0x44) * k;
    at<float>(p, 0x1c) = at<float>(p, 0x1c) * k;
    if (p[0x4b] < 2) at<uint32_t>(p, 0x10) = (at<uint32_t>(p, 0x10) & 0xffffffbfu) | 0x80000u;
    return 1;
}
RE_HOOK(0x500910, bytes48_sub15_scale_floats_500910, "56 8b 74 24 08 8a 46 4b 84 c0");

// ---- Welle 9, Paket 6 (bis 300 Byte, 0x500000 bis 0x507fff)
namespace {
auto* const table_entry_set_537960 =
    re::orig<int __cdecl(int, int, int, int, int, int, int, int, int, int, int, int, int)>(0x537960);
auto* const node_acquire_491fa0 =
    re::orig<void* __cdecl(int list, int a2, int* counter, int a4, uint32_t flags)>(0x491fa0);
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const global_5b7f1c_get = re::orig<int __cdecl()>(0x4f00b0);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const global_5b7ee4_get = re::orig<int __cdecl()>(0x4eff80);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const fields58_5c_set_538ee0 = re::orig<void* __cdecl(void*, int, int)>(0x538ee0);
auto* const bt_log = re::orig<int __cdecl(const char*, ...)>(0x531e00);
auto* const input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);

// Ruft table_entry_set_537960 mit den 13 Stapelwörtern der Originale auf: Index, Rückruf, 4, Größe, 0, danach der Name
// (name_len Bytes ab name_addr, aus dem Datenbereich der Exe). 1, wenn der Eintrag angelegt wurde.
int table_entry_init(int id, uint32_t callback, int size, uint32_t name_addr, int name_len) {
    int w[13] = {};
    w[0] = id;
    w[1] = static_cast<int>(callback);
    w[2] = 4;
    w[3] = size;
    w[4] = 0;
    memcpy(&w[5], reinterpret_cast<const void*>(name_addr), static_cast<size_t>(name_len));
    return table_entry_set_537960(w[0], w[1], w[2], w[3], w[4], w[5], w[6], w[7], w[8], w[9], w[10], w[11], w[12]) != 0;
}
}  // namespace

// Gibt den Knoten in p[0x14 + idx * 4] frei und löscht ihn; fehlt der andere Knoten (Index 1 - idx), wird +0x4c auf 0
// gesetzt. Gibt idx == 0 zurück (EAX nach SETZ).
// FUNCTION: STTA 0x506000
int __cdecl node_slot_release_506000(uint8_t* p, int idx) {
    void*& slot = at<void*>(p, 0x14 + idx * 4);
    if (slot) {
        node_release_492030(slot);
        slot = nullptr;
    }
    int other = (idx == 0);
    if (!at<void*>(p, 0x14 + other * 4)) at(p, 0x4c) = 0;
    return other;
}
RE_HOOK(0x506000, node_slot_release_506000, "56 8b 74 24 08 57 8b 7c 24 10");

// Legt, falls leer, den Knoten in p[0x14 + idx * 4] an (Liste aus 0x5b7f1c, Flags 1) und setzt je nach idx (0 oder 1)
// +0x58 oder +0x5c auf 0.15f, +0x4c auf 1 und +0x44 auf 0.75f. Gibt den Knoten zurück.
// FUNCTION: STTA 0x505f90
void* __cdecl node_slot_acquire_505f90(int a, uint8_t* p, int idx) {
    void*& slot = at<void*>(p, 0x14 + idx * 4);
    if (!slot) slot = node_acquire_491fa0(global_5b7f1c_get(), a, 0, idx, 1);
    at<uint32_t>(p, idx == 0 ? 0x58 : 0x5c) = 0x3e19999a;
    at(p, 0x4c) = 1;
    at<uint32_t>(p, 0x44) = 0x3f400000;
    return slot;
}
RE_HOOK(0x505f90, node_slot_acquire_505f90, "56 8b 74 24 0c 57 8b 7c 24 14");

// Legt für Zeiger p (p[1] = Block) einen Listeneintrag an (Typ 0x15 der Tabelle 0x5bb148, Flags 0x100ac8), trägt die
// Vektoren a (3 Werte) und b (2 Werte) in den Block ein und hängt scale_floats_500910 als Rückruf an. Gibt den Eintrag
// zurück.
// FUNCTION: STTA 0x500830
void* __cdecl block_entry_create_500830(int* p, const int* a, const int* b) {
    if (p[0] == 0) p[0] = 1;
    int* blk = reinterpret_cast<int*>(p[1]);
    blk[1] = a[0];
    blk[2] = a[1];
    blk[3] = a[2];
    int* blk2 = reinterpret_cast<int*>(p[1]);
    blk2[4] = b[0];
    blk2[5] = b[1];
    int src7[7] = {a[0], a[1], a[2], 0, 0, 0, 0x3f800000};
    int q = table_5bb148_int(0x15);
    void* e = list_d0_add_entry_538f00(global_5b7f14_get(), q, src7, b[0], b[1], 0x3f800000, nullptr, 0x100ac8);
    *reinterpret_cast<void**>(p[1]) = e;
    e = *reinterpret_cast<void**>(p[1]);
    if (e) e = fields58_5c_set_538ee0(e, reinterpret_cast<int>(&bytes48_sub15_scale_floats_500910), 0);
    return e;
}
RE_HOOK(0x500830, block_entry_create_500830, "83 ec 1c 56 8b 74 24 24 57 83 3e 00");

// Rauchwolke "C1M2: Smoke created": bei vorhandener Tabelle 6 und Position p (3 Floats) Log und Nachricht 0x1c13 an das
// Ziel 0x5b7ee4 mit einem Parameterblock (Kennung 0x2e2, Position, Farb- und Größenwerte).
// FUNCTION: STTA 0x501250
int __cdecl smoke_created_501250(const float* p) {
    int t = table_5bb148_int(6);
    if (!t || !p) return t;
    bt_log(reinterpret_cast<const char*>(0x58784c), static_cast<double>(p[0]), static_cast<double>(p[1]),
           static_cast<double>(p[2]));
    uint32_t b[0x1c] = {};
    b[0x00 / 4] = 0x2e2;
    memcpy(&b[1], p, 12);
    b[0x1c / 4] = 0;
    b[0x20 / 4] = 0;
    b[0x24 / 4] = 0x3f800000;
    b[0x28 / 4] = 0x3e19999a;
    b[0x2c / 4] = 0x40accccd;
    b[0x30 / 4] = 0x3ecccccd;
    b[0x34 / 4] = 0x3fc00000;
    b[0x38 / 4] = 0x3e99999a;
    b[0x40 / 4] = static_cast<uint32_t>(t);
    b[0x44 / 4] = 0x10;
    b[0x48 / 4] = 0x41c80000;
    b[0x4c / 4] = 0x3fe66666;
    b[0x5c / 4] = 0x3f4ccccd;
    b[0x64 / 4] = 0xc0800000;
    b[0x68 / 4] = 0x40800000;
    b[0x6c / 4] = 0x3f666666;
    return input_dispatch(global_5b7ee4_get(), 0x1c13, static_cast<int>(reinterpret_cast<intptr_t>(b)), 0);
}
RE_HOOK(0x501250, smoke_created_501250, "83 ec 74 56 57 6a 06");

// Trägt Tabelleneintrag 0x83 ein (Rückruf 0x500a20, Größe 0x8, Name 9 Bytes ab 0x587408). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x500990
int __cdecl table_entry_init_id83_500990() {
    return table_entry_init(0x83, 0x500a20, 0x8, 0x587408, 9);
}
RE_HOOK(0x500990, table_entry_init_id83_500990, "83 ec 34 8b 0d 0c 74 58 00");

// Trägt Tabelleneintrag 0x40 ein (Rückruf 0x500c90, Größe 0x20, Name 10 Bytes ab 0x5877c4). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x500c20
int __cdecl table_entry_init_id40_500c20() {
    return table_entry_init(0x40, 0x500c90, 0x20, 0x5877c4, 10);
}
RE_HOOK(0x500c20, table_entry_init_id40_500c20, "83 ec 34 8b 0d c8 77 58 00");

// Trägt Tabelleneintrag 0x41 ein (Rückruf 0x501120, Größe 0x10, Name 10 Bytes ab 0x58782c). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x5010b0
int __cdecl table_entry_init_id41_5010b0() {
    return table_entry_init(0x41, 0x501120, 0x10, 0x58782c, 10);
}
RE_HOOK(0x5010b0, table_entry_init_id41_5010b0, "83 ec 34 8b 0d 30 78 58 00");

// Trägt Tabelleneintrag 0x42 ein (Rückruf 0x5013d0, Größe 0x10, Name 10 Bytes ab 0x587908). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x501360
int __cdecl table_entry_init_id42_501360() {
    return table_entry_init(0x42, 0x5013d0, 0x10, 0x587908, 10);
}
RE_HOOK(0x501360, table_entry_init_id42_501360, "83 ec 34 8b 0d 0c 79 58 00");

// Trägt Tabelleneintrag 0x5c ein (Rückruf 0x501610, Größe 0x1c, Name 10 Bytes ab 0x58796c). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x5015a0
int __cdecl table_entry_init_id5c_5015a0() {
    return table_entry_init(0x5c, 0x501610, 0x1c, 0x58796c, 10);
}
RE_HOOK(0x5015a0, table_entry_init_id5c_5015a0, "83 ec 34 8b 0d 70 79 58 00");

// Trägt Tabelleneintrag 0x5e ein (Rückruf 0x501bc0, Größe 0xc, Name 10 Bytes ab 0x587dd8). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x501b50
int __cdecl table_entry_init_id5e_501b50() {
    return table_entry_init(0x5e, 0x501bc0, 0xc, 0x587dd8, 10);
}
RE_HOOK(0x501b50, table_entry_init_id5e_501b50, "83 ec 34 8b 0d dc 7d 58 00");

// Trägt Tabelleneintrag 0x5f ein (Rückruf 0x501d10, Größe 0x14, Name 10 Bytes ab 0x587e24). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x501ca0
int __cdecl table_entry_init_id5f_501ca0() {
    return table_entry_init(0x5f, 0x501d10, 0x14, 0x587e24, 10);
}
RE_HOOK(0x501ca0, table_entry_init_id5f_501ca0, "83 ec 34 8b 0d 28 7e 58 00");

// Trägt Tabelleneintrag 0x60 ein (Rückruf 0x501ec0, Größe 0x10, Name 10 Bytes ab 0x587e94). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x501e50
int __cdecl table_entry_init_id60_501e50() {
    return table_entry_init(0x60, 0x501ec0, 0x10, 0x587e94, 10);
}
RE_HOOK(0x501e50, table_entry_init_id60_501e50, "83 ec 34 8b 0d 98 7e 58 00");

// Trägt Tabelleneintrag 0x61 ein (Rückruf 0x5020a0, Größe 0x14, Name 10 Bytes ab 0x587ec8). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x502030
int __cdecl table_entry_init_id61_502030() {
    return table_entry_init(0x61, 0x5020a0, 0x14, 0x587ec8, 10);
}
RE_HOOK(0x502030, table_entry_init_id61_502030, "83 ec 34 8b 0d cc 7e 58 00");

// Trägt Tabelleneintrag 0x44 ein (Rückruf 0x502480, Größe 0x20, Name 10 Bytes ab 0x587f64). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x502410
int __cdecl table_entry_init_id44_502410() {
    return table_entry_init(0x44, 0x502480, 0x20, 0x587f64, 10);
}
RE_HOOK(0x502410, table_entry_init_id44_502410, "83 ec 34 8b 0d 68 7f 58 00");

// Trägt Tabelleneintrag 0x45 ein (Rückruf 0x5028d0, Größe 0x38, Name 10 Bytes ab 0x588090). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x502860
int __cdecl table_entry_init_id45_502860() {
    return table_entry_init(0x45, 0x5028d0, 0x38, 0x588090, 10);
}
RE_HOOK(0x502860, table_entry_init_id45_502860, "83 ec 34 8b 0d 94 80 58 00");

// Trägt Tabelleneintrag 0x48 ein (Rückruf 0x503290, Größe 0x1c, Name 10 Bytes ab 0x588270). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x503220
int __cdecl table_entry_init_id48_503220() {
    return table_entry_init(0x48, 0x503290, 0x1c, 0x588270, 10);
}
RE_HOOK(0x503220, table_entry_init_id48_503220, "83 ec 34 8b 0d 74 82 58 00");

// Trägt Tabelleneintrag 0x49 ein (Rückruf 0x503430, Größe 0x38, Name 10 Bytes ab 0x5882c4). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x5033c0
int __cdecl table_entry_init_id49_5033c0() {
    return table_entry_init(0x49, 0x503430, 0x38, 0x5882c4, 10);
}
RE_HOOK(0x5033c0, table_entry_init_id49_5033c0, "83 ec 34 8b 0d c8 82 58 00");

// Trägt Tabelleneintrag 0x55 ein (Rückruf 0x507350, Größe 0x1c, Name 10 Bytes ab 0x588c00). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x5072e0
int __cdecl table_entry_init_id55_5072e0() {
    return table_entry_init(0x55, 0x507350, 0x1c, 0x588c00, 10);
}
RE_HOOK(0x5072e0, table_entry_init_id55_5072e0, "83 ec 34 8b 0d 04 8c 58 00");

// Trägt Tabelleneintrag 0x56 ein (Rückruf 0x507640, Größe 0x18, Name 10 Bytes ab 0x588c50). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x5075d0
int __cdecl table_entry_init_id56_5075d0() {
    return table_entry_init(0x56, 0x507640, 0x18, 0x588c50, 10);
}
RE_HOOK(0x5075d0, table_entry_init_id56_5075d0, "83 ec 34 8b 0d 54 8c 58 00");

// Trägt Tabelleneintrag 0x57 ein (Rückruf 0x5079d0, Größe 0x14, Name 10 Bytes ab 0x588ce8). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x507960
int __cdecl table_entry_init_id57_507960() {
    return table_entry_init(0x57, 0x5079d0, 0x14, 0x588ce8, 10);
}
RE_HOOK(0x507960, table_entry_init_id57_507960, "83 ec 34 8b 0d ec 8c 58 00");

// Trägt Tabelleneintrag 0x58 ein (Rückruf 0x507c60, Größe 0x14, Name 10 Bytes ab 0x588d38). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x507bf0
int __cdecl table_entry_init_id58_507bf0() {
    return table_entry_init(0x58, 0x507c60, 0x14, 0x588d38, 10);
}
RE_HOOK(0x507bf0, table_entry_init_id58_507bf0, "83 ec 34 8b 0d 3c 8d 58 00");

// Trägt Tabelleneintrag 0x5b ein (Rückruf 0x506320, Größe 0x18, Name 16 Bytes ab 0x588924). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x5062a0
int __cdecl table_entry_init_id5b_5062a0() {
    return table_entry_init(0x5b, 0x506320, 0x18, 0x588924, 16);
}
RE_HOOK(0x5062a0, table_entry_init_id5b_5062a0, "83 ec 34 a1 24 89 58 00");

// Trägt Tabelleneintrag 0x43 ein (Rückruf 0x502300, Größe 0x10, Name 11 Bytes ab 0x587f00). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x502280
int __cdecl table_entry_init_id43_502280() {
    return table_entry_init(0x43, 0x502300, 0x10, 0x587f00, 11);
}
RE_HOOK(0x502280, table_entry_init_id43_502280, "83 ec 34 a1 00 7f 58 00");

// Trägt Tabelleneintrag 0x47 ein (Rückruf 0x502e40, Größe 0x1c, Name 11 Bytes ab 0x588230). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x502dc0
int __cdecl table_entry_init_id47_502dc0() {
    return table_entry_init(0x47, 0x502e40, 0x1c, 0x588230, 11);
}
RE_HOOK(0x502dc0, table_entry_init_id47_502dc0, "83 ec 34 a1 30 82 58 00");

// Trägt Tabelleneintrag 0x66 ein (Rückruf 0x503800, Größe 0xd8, Name 11 Bytes ab 0x58844c). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x503780
int __cdecl table_entry_init_id66_503780() {
    return table_entry_init(0x66, 0x503800, 0xd8, 0x58844c, 11);
}
RE_HOOK(0x503780, table_entry_init_id66_503780, "83 ec 34 a1 4c 84 58 00");

// Trägt Tabelleneintrag 0x67 ein (Rückruf 0x5040a0, Größe 0x24, Name 11 Bytes ab 0x5884c8). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x504020
int __cdecl table_entry_init_id67_504020() {
    return table_entry_init(0x67, 0x5040a0, 0x24, 0x5884c8, 11);
}
RE_HOOK(0x504020, table_entry_init_id67_504020, "83 ec 34 a1 c8 84 58 00");

// Trägt Tabelleneintrag 0x50 ein (Rückruf 0x5060c0, Größe 0x84, Name 14 Bytes ab 0x5888f8). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x506040
int __cdecl table_entry_init_id50_506040() {
    return table_entry_init(0x50, 0x5060c0, 0x84, 0x5888f8, 14);
}
RE_HOOK(0x506040, table_entry_init_id50_506040, "83 ec 34 a1 f8 88 58 00");

// Trägt Tabelleneintrag 0x53 ein (Rückruf 0x506fb0, Größe 0x20, Name 11 Bytes ab 0x588b80). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x506f30
int __cdecl table_entry_init_id53_506f30() {
    return table_entry_init(0x53, 0x506fb0, 0x20, 0x588b80, 11);
}
RE_HOOK(0x506f30, table_entry_init_id53_506f30, "83 ec 34 a1 80 8b 58 00");

// Trägt Tabelleneintrag 0x59 ein (Rückruf 0x507f00, Größe 0x18, Name 11 Bytes ab 0x588d90). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x507e80
int __cdecl table_entry_init_id59_507e80() {
    return table_entry_init(0x59, 0x507f00, 0x18, 0x588d90, 11);
}
RE_HOOK(0x507e80, table_entry_init_id59_507e80, "83 ec 34 a1 90 8d 58 00");

// Trägt Tabelleneintrag 0x5d ein (Rückruf 0x501850, Größe 0x44, Name 17 Bytes ab 0x587d9c). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x5017c0
int __cdecl table_entry_init_id5d_5017c0() {
    return table_entry_init(0x5d, 0x501850, 0x44, 0x587d9c, 17);
}
RE_HOOK(0x5017c0, table_entry_init_id5d_5017c0, "83 ec 34 8b 0d a0 7d 58 00");

// Trägt Tabelleneintrag 0x51 ein (Rückruf 0x504780, Größe 0x84, Name 15 Bytes ab 0x5887e0). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x5046f0
int __cdecl table_entry_init_id51_5046f0() {
    return table_entry_init(0x51, 0x504780, 0x84, 0x5887e0, 15);
}
RE_HOOK(0x5046f0, table_entry_init_id51_5046f0, "83 ec 34 8b 0d e4 87 58 00");

// Trägt Tabelleneintrag 0xe6 ein (Rückruf 0x5065e0, Größe 0x1c, Name 15 Bytes ab 0x588a04). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x506500
int __cdecl table_entry_init_ide6_506500() {
    return table_entry_init(0xe6, 0x5065e0, 0x1c, 0x588a04, 15);
}
RE_HOOK(0x506500, table_entry_init_ide6_506500, "83 ec 34 8b 0d 08 8a 58 00");

// Trägt Tabelleneintrag 0xe8 ein (Rückruf 0x506ad0, Größe 0x1c, Name 18 Bytes ab 0x588ae8). 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x5069f0
int __cdecl table_entry_init_ide8_5069f0() {
    return table_entry_init(0xe8, 0x506ad0, 0x1c, 0x588ae8, 18);
}
RE_HOOK(0x5069f0, table_entry_init_ide8_5069f0, "83 ec 34 8b 0d ec 8a 58 00");

// ---- Welle 11, Paket 1 (Funktionen bis 600 Byte, Bereich 0x50) ---------------------------------------------------
namespace {
auto* const table_entry_set_81_4fc6e0 = re::orig<int __cdecl()>(0x4fc6e0);
auto* const table_entry_set_7d_4fb330 = re::orig<int __cdecl()>(0x4fb330);
auto* const table_entry_ef_470370 = re::orig<int __cdecl()>(0x470370);
auto* const table_entry_set_7c_4fb2c0 = re::orig<int __cdecl()>(0x4fb2c0);
}  // namespace

// Trägt die Tabelleneinträge 0x7a, 0x78, 0x7b, 0x7e (Namen ab 0x587780, 0x58776c, 0x587758, 0x587744) ein, danach
// 0x81, 0x7d, 0xef, 0x7c über deren Einträge. 1 bei Erfolg, beim ersten Fehlschlag 0.
// FUNCTION: STTA 0x5005e0
int __cdecl table_entries_init_5005e0() {
    if (!table_entry_init(0x7a, 0x4fac30, 0x1c, 0x587780, 16)) return 0;
    if (!table_entry_init(0x78, 0x4fd430, 0x84, 0x58776c, 18)) return 0;
    if (!table_entry_init(0x7b, 0x4fd8a0, 0x84, 0x587758, 17)) return 0;
    if (!table_entry_init(0x7e, 0x4fc0d0, 0x30, 0x587744, 17)) return 0;
    if (!table_entry_set_81_4fc6e0()) return 0;
    if (!table_entry_set_7d_4fb330()) return 0;
    if (!table_entry_ef_470370()) return 0;
    return table_entry_set_7c_4fb2c0() != 0;
}
RE_HOOK(0x5005e0, table_entries_init_5005e0, "83 ec 34 a1 80 77 58 00");

// ---- Paket w14_6
namespace {
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const ray_sphere_tree_trace_549420 =
    re::orig<int __cdecl(int, const float*, const float*, float, float*, float*)>(0x549420);
auto* const entries_resolve_type8_pairs_51ca70 = re::orig<int __cdecl(int, uint32_t, int)>(0x51ca70);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, uint32_t, int, int)>(0x538140);
}  // namespace

// Bodenhöhe unter dem Punkt p (x, y): Höhe aus dem Gitter (0x544540), dann ein Strahl von z = 600 nach unten (0x549420,
// Länge 1000). Rückgabe (ST0): die größere von Gitterhöhe und Treffer-z (Treffer nur, wenn er höher ist).
// FUNCTION: STTA 0x5061e0
float __cdecl ground_height_max_5061e0(const float* p) {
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
RE_HOOK(0x5061e0, ground_height_max_5061e0, "83 ec 28 56 8b 74 24 30 8b c6 8b 08");

// Nachrichtenempfänger C2M6SS3 (Zustand in (+0x2c)+8): 1 setzt Feld +4 und löst die Tabelle 0x587dc8 auf, meldet 0xc16
// (1) an +0x14 und löscht den Zustand; 2 löscht ihn mit Logzeile; 8 löscht ihn; 0xc13 reiht Nachricht 2 ein; 0xc19
// meldet 0xc16 (0). Danach weiter an 0x538140. Rückgabe wie EAX: dessen Ergebnis.
// FUNCTION: STTA 0x501bc0
int __cdecl c2m6_ss3_on_message_501bc0(void* a0, int a1, uint32_t code, int a3, int a4) {
    int* const st = at<int*>(at<void*>(a0, 0x2c), 8);
    if (code > 0xc13) {
        if (code == 0xc19) input_dispatch(at<int>(a0, 0x14), 0xc16, 0, 0);
    } else if (code == 0xc13) {
        message_queue_add_norc_5381f0(reinterpret_cast<int>(a0), 2, 0, 0);
    } else if (code == 1) {
        st[1] = a3;
        entries_resolve_type8_pairs_51ca70(a3, 0x587dc8, 1);
        input_dispatch(at<int>(a0, 0x14), 0xc16, 1, 0);
        st[0] = 0;
    } else if (code == 2) {
        if (st[0] != 0) st[0] = 0;
        bt_log(reinterpret_cast<const char*>(0x587de4));
    } else if (code == 8) {
        st[0] = 0;
    }
    return message_on_2_release_notify_538140(a0, a1, code, a3, a4);
}
RE_HOOK(0x501bc0, c2m6_ss3_on_message_501bc0, "53 8b 5c 24 10 55 56 8b 6c 24 1c 57");

// ---- Paket w16_6
namespace {
auto* const obj_inner_get_14_18_51cb40 = re::orig<int __cdecl(void*, int*, int*)>(0x51cb40);
auto* const table_entry_by_name_51bb70 = re::orig<char* __cdecl(uint8_t*, const char*)>(0x51bb70);
auto* const send_11a_49ad60 = re::orig<uint8_t* __cdecl(int)>(0x49ad60);
auto* const global_5b7ec8_get = re::orig<int __cdecl()>(0x4edae0);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const state_name_index_427880 = re::orig<int __cdecl(const char*)>(0x427880);
auto* const anim_name_index_427990 = re::orig<int __cdecl(const char*)>(0x427990);
int& g_c1m5_ss2_obj_5bb154 = re::global<int>(0x5bb154);
int& g_c2m5_ss4_obj_5bb164 = re::global<int>(0x5bb164);
int& g_c2m5_ss6b_obj_5bb170 = re::global<int>(0x5bb170);

const char* str(uint32_t addr) {
    return reinterpret_cast<const char*>(addr);
}
int to_i32(const void* p) {
    return static_cast<int>(reinterpret_cast<uintptr_t>(p));
}

// Einheit u (Ergebnis von 0x49ad60) an den Tabelleneintrag ent hängen: Meldung 0x13 an u+0xc8 mit Ziel (st+0xc)+0x44,
// ent+0x40 Bits 0..2 = 4, ent+0x90 = u.
void unit_attach(uint8_t* st, char* ent, uint8_t* u) {
    input_dispatch(at(u, 0xc8), 0x13, at(st, 0xc) + 0x44, 0);
    at<uint8_t*>(ent, 0x90) = u;
    at<uint32_t>(ent, 0x40) = (at<uint32_t>(ent, 0x40) & ~3u) | 4;
}
void unit_detach(char* ent) {
    at<uint32_t>(ent, 0x40) &= ~4u;
    at(ent, 0x90) = 0;
}
void log_unit_pos(uint32_t fmt, uint8_t* u) {
    bt_log(str(fmt), static_cast<double>(at<float>(u, 0x20)), static_cast<double>(at<float>(u, 0x24)),
           static_cast<double>(at<float>(u, 0x28)));
}

// STSS_MESS_SETUNITMODE (Art 0 in a4+0xc): Text a4+0x18 "Zustand Animation" an die Einheit (a3+0x90) melden (0x27e).
void set_unit_mode(int a3, const int* a4) {
    char state[64], anim[64];
    if (crt_sscanf_54d6d9(reinterpret_cast<const char*>(a4[6]), str(0x56c64c), state, anim) == 2) {
        const int s = state_name_index_427880(state);
        const int an = anim_name_index_427990(anim);
        if (s >= 0 && an >= 0) input_dispatch(at(at<void*>(reinterpret_cast<void*>(a3), 0x90), 0xcc), 0x27e, s, an);
    }
}

// Gemeinsamer Rumpf der Skripte mit zwei Einheiten (0x507640, 0x507f00).
struct TwoUnitScript {
    int* obj_global;
    uint32_t table;  // Tabelle für 0x51ca70
    int table_count;
    uint32_t killed;  // Logzeile bei 2
    uint32_t name1, fmt1, name2, fmt2;
    uint32_t mode_log;  // Logzeile bei Art 1
    int kind2_msg;      // Meldung an 0x4edae0 bei Art 2, 0 = keine
};
int two_unit_script(const TwoUnitScript& s, uint8_t* obj, int a1, uint32_t msg, int a3, int* a4) {
    uint8_t* const st = at<uint8_t*>(at<void*>(obj, 0x2c), 8);
    if (msg > 0xc13) {
        if (msg == 0xc14) {
            const int kind = a4[3];
            if (kind == 0) {
                set_unit_mode(a3, a4);
                bt_log(str(0x587940));
            } else if (kind == 1) {
                char mode[64];
                if (crt_sscanf_54d6d9(reinterpret_cast<const char*>(a4[6]), str(0x56477c), mode) == 1) {
                    void* const u = at<void*>(reinterpret_cast<void*>(a3), 0x90);
                    if (u) {
                        const int target = at(u, 0xcc);
                        if (target) input_dispatch(target, 0x1c13, to_i32(mode), 0);
                    }
                }
                bt_log(str(s.mode_log));
            } else if (kind == 2 && s.kind2_msg != 0) {
                input_dispatch(global_5b7ec8_get(), s.kind2_msg, 0, 0);
            }
            bt_log(str(0x5872a0), a4[6]);
        }
    } else if (msg == 0xc13) {
        input_dispatch(at(at<void*>(st, 0x10), 0xcc), 0x27f, 0, 0);
        unit_detach(table_entry_by_name_51bb70(at<uint8_t*>(st, 8), str(s.name1)));
        unit_detach(table_entry_by_name_51bb70(at<uint8_t*>(st, 8), str(s.name2)));
        message_queue_add_norc_5381f0(to_i32(obj), 2, 0, 0);
    } else if (msg == 1) {
        *s.obj_global = to_i32(obj);
        at(st, 8) = a3;
        at(st, 0xc) = a4[0];
        entries_resolve_type8_pairs_51ca70(a3, s.table, s.table_count);
        int u1 = 0, u2 = 0;
        obj_inner_get_14_18_51cb40(at<void*>(obj, 0x14), &u1, &u2);
        char* ent = table_entry_by_name_51bb70(at<uint8_t*>(st, 8), str(s.name1));
        at<uint8_t*>(st, 0x10) = send_11a_49ad60(u1);
        unit_attach(st, ent, at<uint8_t*>(st, 0x10));
        log_unit_pos(s.fmt1, at<uint8_t*>(st, 0x10));
        ent = table_entry_by_name_51bb70(at<uint8_t*>(st, 8), str(s.name2));
        at<uint8_t*>(st, 0x14) = send_11a_49ad60(u2);
        unit_attach(st, ent, at<uint8_t*>(st, 0x14));
        log_unit_pos(s.fmt2, at<uint8_t*>(st, 0x14));
    } else if (msg == 2) {
        *s.obj_global = 0;
        bt_log(str(s.killed));
    }
    return message_on_2_release_notify_538140(obj, a1, msg, a3, to_i32(a4));
}
}  // namespace

// Nachrichtenempfänger C1M5SS2 (Zustand st = (obj+0x2c) -> +8): 1 merkt das Objekt in 0x5bb154, löst die Tabelle
// 0x587f30 auf und setzt die drei Pioniere Eng01..Eng03 (st+0x10..+0x18) und die Kapseltür (st+0x1c); 2 löscht
// 0x5bb154; 0xc13 meldet 0x27f an die Pioniere, löst sie von den Einträgen und reiht Nachricht 2 ein; 0xc14 (Art
// a4+0xc): 0 Einheitenmodus setzen, 1 Tür öffnen (0x23b), 2 Meldung 0x93a. Danach weiter an 0x538140, Rückgabe dessen
// Ergebnis.
// FUNCTION: STTA 0x502480
int __cdecl c1m5_ss2_on_message_502480(uint8_t* obj, int a1, uint32_t msg, int a3, int* a4) {
    uint8_t* const st = at<uint8_t*>(at<void*>(obj, 0x2c), 8);
    if (msg > 0xc13) {
        if (msg == 0xc14) {
            const int kind = a4[3];
            if (kind == 0) {
                set_unit_mode(a3, a4);
                bt_log(str(0x587f70), at(at<void*>(reinterpret_cast<void*>(a3), 0x90), 0x10));
            } else if (kind == 1) {
                uint8_t* const door = at<uint8_t*>(st, 0x1c);
                if (door) input_dispatch(at(door, 0xcc), 0x23b, 1, 0);
            } else if (kind == 2) {
                input_dispatch(global_5b7ec8_get(), 0x93a, 0, 0);
            }
            bt_log(str(0x5872a0), a4[6]);
        }
    } else if (msg == 0xc13) {
        for (int k = 0; k < 3; ++k) input_dispatch(at(at<void*>(st, 0x10 + k * 4), 0xcc), 0x27f, 0, 0);
        unit_detach(table_entry_by_name_51bb70(at<uint8_t*>(st, 8), str(0x56ee70)));
        unit_detach(table_entry_by_name_51bb70(at<uint8_t*>(st, 8), str(0x56ee68)));
        unit_detach(table_entry_by_name_51bb70(at<uint8_t*>(st, 8), str(0x56ee60)));
        message_queue_add_norc_5381f0(to_i32(obj), 2, 0, 0);
    } else if (msg == 1) {
        g_c1m5_ss2_obj_5bb154 = to_i32(obj);
        at(st, 8) = a3;
        at(st, 0xc) = a4[0];
        entries_resolve_type8_pairs_51ca70(a3, 0x587f30, 3);
        int units = 0, door = 0;
        obj_inner_get_14_18_51cb40(at<void*>(obj, 0x14), &units, &door);
        const int* const ids = reinterpret_cast<const int*>(units);
        static const uint32_t names[3] = {0x56ee70, 0x56ee68, 0x56ee60};
        static const uint32_t fmts[3] = {0x588018, 0x587fe8, 0x587fb8};
        for (int k = 0; k < 3; ++k) {
            char* const ent = table_entry_by_name_51bb70(at<uint8_t*>(st, 8), str(names[k]));
            uint8_t* const u = send_11a_49ad60(ids[k]);
            at<uint8_t*>(st, 0x10 + k * 4) = u;
            unit_attach(st, ent, u);
            log_unit_pos(fmts[k], u);
        }
        uint8_t* const d = send_11a_49ad60(door);
        at<uint8_t*>(st, 0x1c) = d;
        log_unit_pos(0x587f8c, d);
    } else if (msg == 2) {
        g_c1m5_ss2_obj_5bb154 = 0;
        bt_log(str(0x588048));
    }
    return message_on_2_release_notify_538140(obj, a1, msg, a3, to_i32(a4));
}
RE_HOOK(0x502480, c1m5_ss2_on_message_502480, "55 8b ec 83 e4 f8 83 ec 5c 53 56 57");

// Nachrichtenempfänger C2M5SS4: wie 0x502480 mit zwei Einheiten Bishop und ColShimdt (Tabelle 0x588c20, 3 Einträge,
// Objekt in 0x5bb164); Art 1 setzt den Modus (STSS_MESS_SETSCHMIDTMODE, Meldung 0x1c13), Art 2 meldet 0x941.
// FUNCTION: STTA 0x507640
int __cdecl c2m5_ss4_on_message_507640(uint8_t* obj, int a1, uint32_t msg, int a3, int* a4) {
    const TwoUnitScript s = {
        &g_c2m5_ss4_obj_5bb164, 0x588c20, 3, 0x588ccc, 0x571948, 0x588ca4, 0x588b98, 0x588c78, 0x588c5c, 0x941};
    return two_unit_script(s, obj, a1, msg, a3, a4);
}
RE_HOOK(0x507640, c2m5_ss4_on_message_507640, "55 8b ec 83 e4 f8 83 ec 5c 53");

// Nachrichtenempfänger C2M5SS6B: Bishop und CondemendTrooper (Tabelle 0x588d80, 2 Einträge, Objekt in 0x5bb170); Art 1
// setzt den Modus (STSS_MESS_SETVOLUNTEERMODE), Art 2 gibt es hier nicht.
// FUNCTION: STTA 0x507f00
int __cdecl c2m5_ss6b_on_message_507f00(uint8_t* obj, int a1, uint32_t msg, int a3, int* a4) {
    const TwoUnitScript s = {
        &g_c2m5_ss6b_obj_5bb170, 0x588d80, 2, 0x588e08, 0x571948, 0x588ddc, 0x588dc8, 0x588d9c, 0x588934, 0};
    return two_unit_script(s, obj, a1, msg, a3, a4);
}
RE_HOOK(0x507f00, c2m5_ss6b_on_message_507f00, "55 8b ec 83 e4 f8 83 ec 5c 53");

// ---- Paket w17_6
namespace {
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const dispatch_113_49ade0 = re::orig<uint8_t* __cdecl(int*, int)>(0x49ade0);
auto* const foreach_result_488110 = re::orig<int __cdecl(void*, int)>(0x488110);
auto* const list_foreach_others_48d950 = re::orig<int __cdecl(void*, int, void*, void*)>(0x48d950);
auto* const stss_set_terran_mode_51a9b0 = re::orig<int __cdecl(void*, void*)>(0x51a9b0);
void*& g_node_5d20fc = re::global<void*>(0x5d20fc);

// Eine Tür für C2M3INIT: Bauplan s (Art kind, Besitzer comp) über 0x49ade0 anlegen und in st+slot merken,
// Tabelleneintrag name mit 0xc15 an die Tür melden, Lage loggen (fmt), 0x23f an die Tür, 0x93c (Tür, arg) an st+0x10,
// optional die Knoten des Listennamens list mit Rückruf cb durchlaufen, zuletzt 0x23c an die Tür. Der Bauplan s wird
// wie im Original über alle Türen weiterverwendet (nur die gleichen Felder neu gesetzt).
void c2m3_door(uint8_t* st, int* s, int comp, int slot, uint32_t name, int kind, uint32_t fmt, int arg, int list,
               uint32_t cb) {
    char* const ent = table_entry_by_name_51bb70(at<uint8_t*>(st, 8), str(name));
    s[11] = 0;
    s[12] = 0x3f800000;
    s[13] = 0;
    s[9] = 0;
    s[1] = at(reinterpret_cast<void*>(comp), 8);
    s[10] = 1;
    s[15] = 1;
    s[8] = comp + 0xc;
    s[0] = 0x24;
    s[14] = kind;
    uint8_t* d = dispatch_113_49ade0(s, 0);
    at<uint8_t*>(st, slot) = d;
    input_dispatch(at(d, 0xcc), 0xc15, to_i32(ent), 0);
    d = at<uint8_t*>(st, slot);
    bt_log(str(fmt), at(d, 0x10), static_cast<double>(at<float>(d, 0x20)), static_cast<double>(at<float>(d, 0x24)),
           static_cast<double>(at<float>(d, 0x28)));
    input_dispatch(at(at<void*>(st, slot), 0xcc), 0x23f, 0, 0);
    input_dispatch(at(st, 0x10), 0x93c, at(st, slot), arg);
    if (list != 0) {
        const int r = foreach_result_488110(g_node_5d20fc, list);
        list_foreach_others_48d950(g_node_5d20fc, r, reinterpret_cast<void*>(cb), st);
    }
    input_dispatch(at(at<void*>(st, slot), 0xcc), 0x23c, 0, 0);
}
}  // namespace

// Nachrichtenempfänger C2M3INIT (Zustand st = (obj+0x2c) -> +8): 1 merkt a3 und a4[0], löst die Tabelle 0x5884b8 auf
// (2 Einträge), merkt das zweite Ergebnis von 0x51cb40 in st+0x10, holt den Spieler "Computer" (0x124 an 0x5b7ec4) und
// legt die Türen GenericDoor_1..3 (Art 6) und PowerStationDoor_1 (Art 5) in st+0x14..+0x20 an; 2 loggt "killed", 0xc13
// reiht Nachricht 2 ein, 0xc14 (Art a4+0xc): 0 Terraner-Modus (0x51a9b0), 1 Meldung 0x266 an die Einheit des Eintrags,
// dann Logzeile mit a4[6]. Danach weiter an 0x538140, Rückgabe dessen Ergebnis.
// FUNCTION: STTA 0x5040a0
int __cdecl c2m3_init_on_message_5040a0(uint8_t* obj, int a1, uint32_t msg, int a3, int* a4) {
    uint8_t* const st = at<uint8_t*>(at<void*>(obj, 0x2c), 8);
    if (msg > 0xc13) {
        if (msg == 0xc14) {
            const int kind = a4[3];
            if (kind == 0) {
                stss_set_terran_mode_51a9b0(reinterpret_cast<void*>(a3), a4);
            } else if (kind == 1) {
                input_dispatch(at(at<void*>(reinterpret_cast<void*>(a3), 0x90), 0xcc), 0x266, a3 + 0x44, 0);
            }
            bt_log(str(0x5872a0), a4[6]);
        }
    } else if (msg == 0xc13) {
        message_queue_add_norc_5381f0(to_i32(obj), 2, 0, 0);
    } else if (msg == 1) {
        at(st, 8) = a3;
        at(st, 0xc) = a4[0];
        entries_resolve_type8_pairs_51ca70(a3, 0x5884b8, 2);
        int first = 0, second = 0;
        obj_inner_get_14_18_51cb40(at<void*>(obj, 0x14), &first, &second);
        at(st, 0x10) = second;
        const int comp = input_dispatch(global_5b7ec4_get(), 0x124, to_i32(str(0x56107c)), 0);
        int s[16] = {};
        c2m3_door(st, s, comp, 0x14, 0x5885dc, 6, 0x5885a8, 0, 0, 0);
        c2m3_door(st, s, comp, 0x18, 0x588598, 6, 0x588564, 0, 0x56dd50, 0x504680);
        c2m3_door(st, s, comp, 0x1c, 0x588554, 6, 0x588520, 0, 0, 0);
        c2m3_door(st, s, comp, 0x20, 0x58850c, 5, 0x5884d4, 1, 0x56dd68, 0x504610);
    } else if (msg == 2) {
        bt_log(str(0x5885ec));
    }
    return message_on_2_release_notify_538140(obj, a1, msg, a3, to_i32(a4));
}
RE_HOOK(0x5040a0, c2m3_init_on_message_5040a0, "55 8b ec 83 e4 f8 83 ec 4c 53");

// ---- Welle 19, Paket 3 (große Funktionen, 0x500000 bis 0x507fff)
namespace {
auto* const spw_find_named_child_then_541430_541a60 = re::orig<int __cdecl(int, const char*, void*, int*)>(0x541a60);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const cast_vector_from_quat_4704a0 = re::orig<void __cdecl(int, int)>(0x4704a0);
auto* const sample_stop_4f4c70 = re::orig<void __cdecl(int)>(0x4f4c70);
auto* const node_move_children_and_requeue_53f1f0 = re::orig<int __cdecl(int)>(0x53f1f0);
auto* const timer_delete = re::orig<int __cdecl(int)>(0x537560);
auto* const display_get = re::orig<int __cdecl()>(0x402450);
auto* const timer_add_537610 = re::orig<int __cdecl(int, int, int, int)>(0x537610);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(int, int, float)>(0x5402d0);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(int, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const global_5b7e88_get = re::orig<int __cdecl()>(0x4effd0);
auto* const list_28_find_by_name_542750 = re::orig<void* __cdecl(uint8_t*, const char*)>(0x542750);
auto* const file_load_dispatch_wrapper_545d20 = re::orig<int __cdecl(const char*, int, int*, float)>(0x545d20);
auto* const dynamic_object_create_5400b0 = re::orig<uint8_t* __cdecl(int, int, int, int, const float*, int)>(0x5400b0);
auto* const set_name_field_148_542720 = re::orig<char* __cdecl(int, const char*)>(0x542720);
auto* const spw_find_trace_by_name_5401a0 = re::orig<int __cdecl(int, const char*)>(0x5401a0);
auto* const entry_find_or_create_511c10 = re::orig<int __cdecl(int, int*, int)>(0x511c10);
auto* const entries_clear_bit1_by_key_51cba0 = re::orig<int __cdecl(int, int)>(0x51cba0);
auto* const node_recycle_by_key_511d90 = re::orig<int __cdecl(int)>(0x511d90);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(int)>(0x53f970);
const char* const& g_thrustbrake2_name_588614 = re::global<const char* const>(0x588614);
const char* const (&g_retboat_trace_names_588600)[5] =
    re::global<const char* const[5]>(0x588600);  // geardown, gearup, ...
int (&g_retboat_traces_5cdd40)[5] = re::global<int[5]>(0x5cdd40);

// Sprite name über die Ladefunktion der Anzeige (Tabelle +0x74, +8, Eintrag +0x7c) nach dst laden.
void display_load_sprite_5048a0(const char* name, void* dst) {
    uint8_t* const vt = at<uint8_t*>(at<uint8_t*>(reinterpret_cast<uint8_t*>(display_get()), 0x74), 8);
    reinterpret_cast<int(__cdecl*)(int, const char*, void*, int)>(at<void*>(vt, 0x7c))(display_get(), name, dst, 1);
}

// d = *a - *b (x87), bei d < 0.0 (oder NaN) Vorzeichen umdrehen; ist d < 0x55c3b0 (oder NaN), *dst = (d - 1.0) *
// 0x55c418.
__declspec(naked) void __cdecl brake_volume_5048a0(const float* a, const float* b, float* dst) {
    __asm {
        mov eax, [esp + 4]
        mov ecx, [esp + 8]
        fld dword ptr [eax]
        fsub dword ptr [ecx]
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 1
        jz not_negative
        fchs
    not_negative:
        fcom dword ptr ds:[0x55c3b0]
        fnstsw ax
        test ah, 1
        jz keep
        fsub dword ptr ds:[0x55c30c]
        fmul dword ptr ds:[0x55c418]
        mov ecx, [esp + 12]
        fstp dword ptr [ecx]
        ret
    keep:
        fstp st(0)
        ret
    }
}

// *acc += frame_seconds_avg() (Summe ungerundet verglichen wie im Original); 1, wenn sie größer als 0x55c424 ist (NaN:
// 0).
__declspec(naked) int __cdecl frame_accum_gt_55c424_5048a0(float* acc) {
    __asm {
        mov eax, 0x533f10  // frame_seconds_avg
        call eax
        mov ecx, [esp + 4]
        fadd dword ptr [ecx]
        fst dword ptr [ecx]
        fcomp dword ptr ds:[0x55c424]
        fnstsw ax
        test ah, 0x41
        jnz not_greater
        mov eax, 1
        ret
    not_greater:
        xor eax, eax
        ret
    }
}

// Spur g_retboat_traces_5cdd40[i] am Objekt +0x64 starten (0x5402d0 mit 0.0, danach 0x5405b0 mit Rückruf 0x53f5d0).
void retboat_trace_start_5048a0(uint8_t* p, int i, uint32_t flags, uint32_t scale) {
    spw_field_set_float_scaled_5402d0(at<int>(p, 0x64), g_retboat_traces_5cdd40[i], 0.0f);
    spw_entries_set_fields_flags_5405b0(at<int>(p, 0x64), g_retboat_traces_5cdd40[i], 0xffffffffu, 0x53f5d0, 0, flags,
                                        scale);
}

// Meldung fmt mit der Position (+0x18, +0x1c, +0x20) des Objekts q als double.
void retboat_log_pos_5048a0(uint32_t fmt, uint8_t* q) {
    bt_log(str(fmt), static_cast<double>(at<float>(q, 0x18)), static_cast<double>(at<float>(q, 0x1c)),
           static_cast<double>(at<float>(q, 0x20)));
}
}  // namespace

int __cdecl fn_505050(int, uint8_t*, int);  // Nachbau unten (Welle 20)

// Nachrichten des Rückholboots (Meldungen STSS_MESS_RETRIEVALBOAT_*): 1 Init (Sprites, Zeitgeber), 2 Abbau, 8
// Triebwerkslautstärke über den Knoten thrustbrake2 und die Bodenhöhe, 0x10 weiter an 0x505050, 0xc13 Nachricht 2,
// 0xc14 Skriptbefehl a5[3] (0 bis 13: Slots, Fahrwerk, Tür, Flug, Landung, Anlegen/Entfernen des Objekts retboat.pow).
// Rückgabe immer 0.
// FUNCTION: STTA 0x5048a0
int __cdecl retrievalboat_on_message_5048a0(uint8_t* obj, int a2, uint32_t msg, int a4, int* a5) {
    (void)a2;
    uint8_t* const p = at<uint8_t*>(at<uint8_t*>(obj, 0x2c), 8);
    const int self = to_i32(obj);
    if (msg > 0x10) {
        if (msg == 0xc13) {
            message_queue_add_norc_5381f0(self, 2, 0, 0);
            return 0;
        }
        if (msg != 0xc14) return 0;
        switch (static_cast<uint32_t>(a5[3])) {
            case 0:
                node_slot_acquire_505f90(self, p, 1);
                break;
            case 1:
                node_slot_release_506000(p, 1);
                break;
            case 2:
                node_slot_acquire_505f90(self, p, 0);
                break;
            case 3:
                node_slot_release_506000(p, 0);
                for (int i = 0; i < 2; i++) {
                    int& n = at<int>(p, 0x50 + i * 4);
                    if (n) node_move_children_and_requeue_53f1f0(n);
                    n = 0;
                }
                break;
            case 4:
                retboat_trace_start_5048a0(p, 0, 9, 0x3f800000);
                sound_play_slot_plain_4f4870(0x300, at<uint8_t*>(p, 0x64) + 0x18);
                bt_log(str(0x5888b0));
                break;
            case 5:
                retboat_trace_start_5048a0(p, 1, 9, 0x3f800000);
                sound_play_slot_plain_4f4870(0x2ff, at<uint8_t*>(p, 0x64) + 0x18);
                bt_log(str(0x5888d4));
                break;
            case 6:
                retboat_trace_start_5048a0(p, 2, 9, 0x3f800000);
                sound_play_slot_plain_4f4870(0x303, at<uint8_t*>(p, 0x64) + 0x18);
                bt_log(str(0x58888c));
                break;
            case 7:
                retboat_trace_start_5048a0(p, 3, 9, 0x3f800000);
                sound_play_slot_plain_4f4870(0x304, at<uint8_t*>(p, 0x64) + 0x18);
                retboat_log_pos_5048a0(0x58885c, at<uint8_t*>(p, 0x64));
                break;
            case 8:
                retboat_trace_start_5048a0(p, 4, 1, 0);
                bt_log(str(0x58883c));
                break;
            case 9:
                retboat_log_pos_5048a0(0x588810, at<uint8_t*>(p, 0x64));
                input_dispatch(global_5b7e88_get(), 0x917, at<int>(p, 0x64) + 0x18, 0);
                break;
            case 10:
                message_queue_add_norc_5381f0(self, 2, 0, 0);
                at<int>(p, 0x64) = 0;
                break;
            case 11: {
                at<void*>(p, 0x64) = list_28_find_by_name_542750(reinterpret_cast<uint8_t*>(global_5b7f14_get()),
                                                                 at<const char*>(p, 0x68));
                if (!at<void*>(p, 0x64)) {
                    int h = 0;
                    file_load_dispatch_wrapper_545d20(str(0x56de48), display_get(), &h,
                                                      1.0f);  // Export/Pows/retboat.pow
                    const float t[8] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f};
                    uint8_t* const r = dynamic_object_create_5400b0(global_5b7f14_get(), h, 0, 0, t, 0);
                    at<uint8_t*>(p, 0x64) = r;
                    if (r) at<uint32_t>(r, 0xc) |= 0x8000000;
                    spw_entries_set_fields_flags_5405b0(at<int>(p, 0x64), 0, 0xffffffffu, 0x53f5d0, 0, 1, 0x3f800000);
                    set_name_field_148_542720(at<int>(p, 0x64), at<const char*>(p, 0x68));
                    bt_log(str(0x5887f0), at<int>(p, 0x64));
                }
                for (int i = 0; i < 5; i++)
                    g_retboat_traces_5cdd40[i] =
                        spw_find_trace_by_name_5401a0(at<int>(p, 0x64), g_retboat_trace_names_588600[i]);
                char nm[256];
                crt_sscanf_54d6d9(reinterpret_cast<const char*>(a5[6]), str(0x56477c), nm);
                char* const e = table_entry_by_name_51bb70(at<uint8_t*>(p, 0xc), nm);
                at<uint32_t>(e, 0x40) = (at<uint32_t>(e, 0x40) & ~5u) | 2u;
                at<int>(e, 0x8c) = at<int>(p, 0x64);
                entry_find_or_create_511c10(at<int>(p, 0x64), &at<int>(p, 0x80), 2);
                break;
            }
            case 12: {
                void* const q = list_28_find_by_name_542750(reinterpret_cast<uint8_t*>(global_5b7f14_get()),
                                                            at<const char*>(p, 0x68));
                if (q) {
                    entries_clear_bit1_by_key_51cba0(at<int>(obj, 0x14), to_i32(q));
                    node_recycle_by_key_511d90(to_i32(q));
                    spw_object_free_53f970(to_i32(q));
                }
                at<int>(p, 0x64) = 0;
                at<int>(p, 0x80) = 0;
                break;
            }
            case 13: {
                void* const q = list_28_find_by_name_542750(reinterpret_cast<uint8_t*>(global_5b7f14_get()),
                                                            at<const char*>(p, 0x68));
                if (q) entries_clear_bit1_by_key_51cba0(at<int>(obj, 0x14), to_i32(q));
                break;
            }
            default:
                break;
        }
        bt_log(str(0x5872a0), a5[6]);  // "[%s]"
        return 0;
    }
    if (msg == 0x10) {
        if (at<int>(p, 0x64) == 0) return 0;
        const int k = at<int>(reinterpret_cast<uint8_t*>(a4), 0x10);
        if (k == 0) {
            if (at<int>(p, 0x14)) fn_505050(a4, p, 0);
        } else if (k == 1) {
            if (at<int>(p, 0x18)) fn_505050(a4, p, 1);
        }
        return 0;
    }
    if (msg == 1) {
        at<int>(p, 0xc) = a4;
        at<int>(p, 0x10) = *a5;
        entries_resolve_type8_pairs_51ca70(a4, 0x588628, 0xe);  // StartBackThrusters ...
        at<int>(p, 0x64) = 0;
        at<int>(p, 0x4c) = 0;
        at<int>(p, 0x14) = 0;
        at<int>(p, 0x18) = 0;
        at<int>(p, 0x38) = 0;
        at<int>(p, 0x3c) = 0;
        at<uint32_t>(p, 0x48) = 0x3f800000;
        at<int>(p, 0x50) = 0;
        at<int>(p, 0x54) = 0;
        display_load_sprite_5048a0(str(0x561218), p + 0x1c);  // sprites/effects/thrusters2.ppm
        display_load_sprite_5048a0(str(0x561044), p + 0x40);  // sprites/effects/fx_01.ppm
        at<int>(p, 0) = timer_add_537610(self, 1, 0, 1);
        at<int>(p, 0x60) = -1;
        return 0;
    }
    if (msg == 2) {
        if (at<int>(p, 0x60) >= 0) {
            sample_stop_4f4c70(at<int>(p, 0x60));
            at<int>(p, 0x60) = -1;
        }
        for (int i = 0; i < 2; i++) {
            if (at<int>(p, 0x50 + i * 4)) node_move_children_and_requeue_53f1f0(at<int>(p, 0x50 + i * 4));
        }
        for (int i = 0; i < 2; i++) node_slot_release_506000(p, i);
        if (at<int>(p, 0) == 0) return 0;
        timer_delete(at<int>(p, 0));
        at<int>(p, 0) = 0;
        return 0;
    }
    if (msg == 8) {
        if (at<int>(p, 0x64) == 0) return 0;
        uint32_t m[16];
        int scratch;
        if (!spw_find_named_child_then_541430_541a60(at<int>(p, 0x64), g_thrustbrake2_name_588614, m, &scratch)) {
            at<uint32_t>(p, 0x48) = 0x3f800000;
            return 0;
        }
        uint32_t a[3] = {m[12], m[13], m[14]};
        uint32_t b[3] = {m[12], m[13], m[14]};
        if (!grid_tri_height_544540(global_5b7f14_get(), reinterpret_cast<float*>(b)))
            at<uint32_t>(p, 0x48) = 0x3f800000;
        brake_volume_5048a0(reinterpret_cast<const float*>(&a[2]), reinterpret_cast<const float*>(&b[2]),
                            &at<float>(p, 0x48));
        if (at<int>(p, 0x4c) == 1 && frame_accum_gt_55c424_5048a0(&at<float>(p, 0x44))) {
            at<int>(p, 0x44) = 0;
            if (at<int>(p, 0x60) == -1) at<int>(p, 0x60) = sound_play_slot_plain_4f4870(0x301, a);
        }
        cast_vector_from_quat_4704a0(at<int>(p, 0x64), at<int>(p, 0x80));
        return 0;
    }
    return 0;
}
RE_HOOK(0x5048a0, retrievalboat_on_message_5048a0, "81 ec 5c 01 00 00 53 55 56 57");

// ---- Welle 20, Paket 4: große Funktionen als naked asm 1:1 ----
namespace {
auto* const stack_top_53c8f0 = re::orig<void* __cdecl(void*)>(0x53c8f0);
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const light_entry_add_53ed30 = re::orig<void* __cdecl(int, const uint32_t*, float, uint32_t, int, int)>(0x53ed30);
auto* const copy3_to_28_53f260 = re::orig<void* __cdecl(void*, const int*)>(0x53f260);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const field70_set_reciprocal_53f2c0 = re::orig<void __cdecl(void*, float)>(0x53f2c0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
}  // namespace

// Triebwerksflammen des Rückholboots p (zweites Argument) für Fall b (drittes Argument), Aufrufer 0x5048a0: Zähler
// +0x3c/+0x38 (Phase 0 bis 5) weiterzählen, Richtung aus dem Matrixstapel 0x5d0760. b == 0: Wert +0x58 um
// frame_seconds_avg senken, Knoten aus 0x588614 (thrustbrake2) über 0x541a60, Licht über 0x53ed30; b == 1: Wert +0x5c,
// Knoten ThrustMain1 ... (0x58861c bis 0x588628); Flammen mit Zufallsversatz (crt_rand) über den Zeichenaufruf
// *(Anzeige)+0xf0; anderes b: nichts weiter. x87/Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen
// die Exe verglichen; abweichend nur DS-Präfix, call über Zeiger, Sprungtabellen als cmp/je-Kette).
// FUNCTION: STTA 0x505050
__declspec(naked) int __cdecl fn_505050(int /*a*/, uint8_t* /*p*/, int /*b*/) {
    __asm {
        sub esp, 0x134
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x148]
        push edi
        mov edx, dword ptr [esi + 0x3c]
        inc edx
        mov eax, edx
        mov dword ptr [esi + 0x3c], edx
        cmp eax, 0x2
        jnz L_50507d
        mov eax, dword ptr [esi + 0x38]
        inc eax
        xor ebx, ebx
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], ebx
        jmp L_50507f
    L_50507d:
        xor ebx, ebx
    L_50507f:
        cmp dword ptr [esi + 0x38], 0x6
        jnz L_505088
        mov dword ptr [esi + 0x38], ebx
    L_505088:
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
        jnz L_50587d
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [esi + 0x58]
        fcom dword ptr ds:[0x55c324]
        fst dword ptr [esi + 0x58]
        fnstsw ax
        test ah, 0x1
        jz L_50513a
        fstp st
        mov dword ptr [esi + 0x58], 0x3e19999a
        mov dword ptr [esp + 0x44], 0x1
        jmp L_505153
    L_50513a:
        fcomp dword ptr ds:[0x55c628]
        mov dword ptr [esp + 0x44], 0x1
        fnstsw ax
        test ah, 0x1
        jnz L_505153
        mov dword ptr [esp + 0x44], ebx
    L_505153:
        lea ebp, dword ptr [esi + 0x50]
        mov dword ptr [esp + 0xc4], 0x588614
        mov dword ptr [esp + 0xc8], ebp
    L_505168:
        mov eax, dword ptr [esp + 0xc4]
        lea ecx, dword ptr [esp + 0xf4]
        lea edx, dword ptr [esp + 0x104]
        push ecx
        mov ecx, dword ptr [eax]
        push edx
        mov edx, dword ptr [esi + 0x64]
        push ecx
        push edx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_5051b0
        mov eax, dword ptr [esp + 0x134]
        mov ecx, dword ptr [esp + 0x138]
        mov edx, dword ptr [esp + 0x13c]
        mov dword ptr [esi + 0x20], eax
        mov dword ptr [esi + 0x24], ecx
        mov dword ptr [esi + 0x28], edx
    L_5051b0:
        fld dword ptr [esp + 0x13c]
        fsub dword ptr ds:[0x55c3b0]
        mov eax, dword ptr [esp + 0x134]
        mov ecx, dword ptr [esp + 0x138]
        mov dword ptr [esi + 0x2c], eax
        mov dword ptr [esi + 0x30], ecx
        fstp dword ptr [esi + 0x34]
        mov eax, dword ptr [ebp]
        lea edi, dword ptr [esi + 0x20]
        cmp eax, ebx
        jnz L_5051ff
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
        jmp L_505248
    L_5051ff:
        push edi
        push eax
        call dword ptr [copy3_to_28_53f260]
        fld dword ptr ds:[0x5bb15c]
        fadd dword ptr ds:[0x55c31c]
        fstp dword ptr ds:[0x5bb15c]
        mov edx, dword ptr ds:[0x5bb15c]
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
    L_505248:
        fld dword ptr [esi + 0x2c]
        fsub dword ptr [edi]
        lea ecx, dword ptr [esp + 0x1c]
        push ecx
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esi + 0x30]
        fsub dword ptr [esi + 0x24]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esi + 0x34]
        fsub dword ptr [esi + 0x28]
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
        jnz L_50554b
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
        jns L_505314
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_505314:
        mov dword ptr [esp + 0x28], eax
        fild dword ptr [esp + 0x28]
        fsubr dword ptr ds:[0x55c3b0]
        fmul dword ptr [esi + 0x48]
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
        mov eax, dword ptr [esi + 0x38]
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
    L_5054fd:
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
        jnz L_5054fd
        mov ebp, dword ptr [esp + 0xc8]
        xor ebx, ebx
    L_50554b:
        mov edx, dword ptr [esi + 0x1c]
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
        jnz L_50584c
        fld dword ptr [esi + 0x28]
        fadd dword ptr ds:[0x55c30c]
        mov eax, dword ptr [esp + 0x134]
        mov ecx, dword ptr [esp + 0x138]
        mov dword ptr [esi + 0x2c], eax
        mov eax, edi
        mov edx, dword ptr [esp + 0x13c]
        mov dword ptr [esi + 0x30], ecx
        fst dword ptr [esi + 0x28]
        fld dword ptr [esp + 0x134]
        fsub dword ptr [edi]
        mov ecx, dword ptr [eax]
        mov dword ptr [esi + 0x34], edx
        mov dword ptr [esp + 0x5c], ecx
        mov ecx, dword ptr [edi]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x138]
        fsub dword ptr [esi + 0x24]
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
    L_5057d9:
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
        jnz L_5057d9
        mov eax, dword ptr [esi + 0x40]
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
    L_50584c:
        mov eax, dword ptr [esp + 0xc4]
        add ebp, 0x4
        add eax, 0x4
        mov dword ptr [esp + 0xc8], ebp
        cmp eax, 0x58861c
        mov dword ptr [esp + 0xc4], eax
        jc L_505168
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x134
        ret
    L_50587d:
        mov edi, 0x1
        cmp eax, edi
        jnz L_505f7a
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [esi + 0x5c]
        fcom dword ptr ds:[0x55c324]
        fst dword ptr [esi + 0x5c]
        fnstsw ax
        test ah, 0x1
        jz L_5058b1
        fstp st
        mov dword ptr [esi + 0x5c], 0x3e19999a
        mov dword ptr [esp + 0x44], edi
        jmp L_5058c6
    L_5058b1:
        fcomp dword ptr ds:[0x55c628]
        mov dword ptr [esp + 0x44], edi
        fnstsw ax
        test ah, 0x1
        jnz L_5058c6
        mov dword ptr [esp + 0x44], ebx
    L_5058c6:
        mov eax, 0x58861c
        lea ebx, dword ptr [esi + 0x20]
        mov dword ptr [esp + 0xc8], eax
    L_5058d5:
        mov eax, dword ptr [eax]
        lea ecx, dword ptr [esp + 0xf4]
        lea edx, dword ptr [esp + 0x104]
        push ecx
        mov ecx, dword ptr [esi + 0x64]
        push edx
        push eax
        push ecx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_505915
        mov edx, dword ptr [esp + 0x134]
        mov eax, dword ptr [esp + 0x138]
        mov ecx, dword ptr [esp + 0x13c]
        mov dword ptr [ebx], edx
        mov dword ptr [esi + 0x24], eax
        mov dword ptr [esi + 0x28], ecx
    L_505915:
        fld dword ptr [esp + 0x134]
        fadd dword ptr [ebx]
        fst dword ptr [esi + 0x2c]
        fld dword ptr [esp + 0x138]
        fadd dword ptr [esi + 0x24]
        lea edx, dword ptr [esp + 0x1c]
        fst dword ptr [esp + 0x28]
        fstp dword ptr [esi + 0x30]
        fld dword ptr [esp + 0x13c]
        fadd dword ptr [esi + 0x28]
        push edx
        fst dword ptr [esp + 0xc8]
        fstp dword ptr [esi + 0x34]
        fsub dword ptr [ebx]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x2c]
        fsub dword ptr [esi + 0x24]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0xc8]
        fsub dword ptr [esi + 0x28]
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
        jnz L_505c71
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
        jns L_505a14
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_505a14:
        mov dword ptr [esp + 0x28], eax
        fild dword ptr [esp + 0x28]
        fadd dword ptr ds:[0x55c570]
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x48]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_505a3b
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_505a3b:
        mov dword ptr [esp + 0x28], eax
        fild dword ptr [esp + 0x28]
        fadd dword ptr ds:[0x55c570]
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x4c]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_505a62
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_505a62:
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
        mov eax, dword ptr [esi + 0x38]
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
    L_505c2c:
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
        jnz L_505c2c
    L_505c71:
        mov ecx, dword ptr [esi + 0x1c]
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
        jnz L_505f5e
        fld dword ptr [esi + 0x28]
        fadd dword ptr ds:[0x55c30c]
        lea eax, dword ptr [esi + 0x2c]
        mov edx, ebx
        mov ecx, eax
        mov edi, dword ptr [edx]
        mov dword ptr [ecx], edi
        mov edi, dword ptr [edx + 0x4]
        mov dword ptr [ecx + 0x4], edi
        mov edx, dword ptr [edx + 0x8]
        fst dword ptr [esi + 0x28]
        mov dword ptr [ecx + 0x8], edx
        fld dword ptr [eax]
        fsub dword ptr [ebx]
        mov eax, ebx
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esi + 0x30]
        fsub dword ptr [esi + 0x24]
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x5c], ecx
        mov ecx, ebx
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esi + 0x34]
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
    L_505eed:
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
        jnz L_505eed
        mov ecx, dword ptr [esi + 0x40]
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
    L_505f5e:
        mov eax, dword ptr [esp + 0xc8]
        add eax, 0x4
        cmp eax, 0x588628
        mov dword ptr [esp + 0xc8], eax
        jc L_5058d5
    L_505f7a:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x134
        ret
    }
}
RE_HOOK(0x505050, fn_505050, "81 ec 34 01 00 00 53 55 56");
