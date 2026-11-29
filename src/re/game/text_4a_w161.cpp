// Nachbauten aus dem Adressbereich 0x4a0000 bis 0x4affff (Paket w16_5): Anzeigeobjekte an +0x1648/+0x1790 aus
// Slotwerten füllen und das Panel an +0x1644 aufbauen, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const slot_by_field40_from_24_4b03e0 = re::orig<int __cdecl(int, int)>(0x4b03e0);
auto* const chain_405570 = re::orig<uint8_t* __cdecl(void*)>(0x405570);
auto* const global_5b7ff0_get = re::orig<int __cdecl()>(0x4f00c0);
auto* const entry52_unless_dead_4aead0 = re::orig<void* __cdecl(void*, int)>(0x4aead0);
auto* const obj_set_flag4_4056e0 = re::orig<uint32_t __cdecl(void*, int)>(0x4056e0);
auto* const send_11a_field40_4ae370 = re::orig<uint8_t* __cdecl(void*)>(0x4ae370);
auto* const obj_set_flag4_list_4056a0 = re::orig<int __cdecl(void*, int)>(0x4056a0);
auto* const input_dispatch_82f_all_4055b0 = re::orig<int __cdecl(void*, int)>(0x4055b0);
auto* const rect_update_all_405600 = re::orig<int __cdecl(void*, float, float)>(0x405600);
auto* const list_set_obj_48_405670 = re::orig<int __cdecl(void*, int)>(0x405670);
auto* const node_reparent_list_405710 = re::orig<int __cdecl(void*, int)>(0x405710);
auto* const find_next_by_key_405590 = re::orig<void* __cdecl(int, int)>(0x405590);
auto* const list_find_obj_by_10_405530 = re::orig<void* __cdecl(void*, int)>(0x405530);
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
float& g_float_5b7910 = re::global<float>(0x5b7910);
float& g_float_5b7914 = re::global<float>(0x5b7914);

// Eintrag (13 Dwords) aus 0x4aead0 über den Kettenblock +0x2c legen, +0x68 und +0x9c leeren
void chain_take_entry_w161(uint8_t* c, const void* e) {
    std::memcpy(c + 0x2c, e, 0x34);
    at(c, 0x68) = 0;
    at(c, 0x9c) = 0;
}

// Drei Blöcke zu 13 Dwords aus den Daten d (obj+0x64) in den Kettenblock ab +0x2c kopieren
void chain_from_data_w161(uint8_t* c, const uint8_t* d) {
    std::memcpy(c + 0x2c, d, 0x34);
    std::memcpy(c + 0x60, d + 0x34, 0x34);
    std::memcpy(c + 0x94, d + 0x68, 0x34);
}

// Objekt mit Kennung id aus der Liste +0x1644 holen, Datenblock d anhängen und mit dem Kettenblock füllen
// (Rückrichtung zu chain_from_data_w161), Farben 0xffc8c8c8/0xffc8c8ff, Bits 8 und 9 in +8 löschen.
uint8_t* panel_obj_init_w161(uint8_t* p, int slot, uint8_t* d, int id) {
    void* const obj = list_find_obj_by_10_405530(at<void*>(p, 0x1644), id);
    at<void*>(p, slot) = obj;
    at<uint8_t*>(obj, 0x64) = d;
    uint8_t* const c = chain_405570(at<void*>(p, slot));
    at(d, 0x9c) = -1;
    std::memcpy(d, c + 0x2c, 0x34);
    std::memcpy(d + 0x34, c + 0x60, 0x34);
    std::memcpy(d + 0x68, c + 0x94, 0x34);
    const uint32_t flags = at<uint32_t>(c, 8);
    at<uint32_t>(c, 0x24) = 0xffc8c8c8u;
    at<uint32_t>(c, 0x20) = 0xffc8c8ffu;
    at<uint32_t>(c, 8) = flags & 0xfffffcffu;
    return c;
}
}  // namespace

// Je zwei Objekte an +0x1648 und +0x1790 aus dem Slot (0x4b03e0 mit p+0x30) füllen: Slotwert +0x88/+0x90 nach
// Daten+0x9c, -1 = Grundzustand aus den Daten, sonst Eintrag aus 0x4aead0. Ohne Slot oder mit Slot-Bit 0x44&1
// alle vier auf -1. Danach bei Art 0x74/0x75 (0x4ae370) Eintrag 200 auf das erste Objekt. Rückgabe EAX: 0, die
// Art, oder der Eintrag.
// FUNCTION: STTA 0x4ab3c0
int __cdecl panel_slots_refresh_4ab3c0(int, int, uint8_t* p) {
    uint8_t* const slot =
        reinterpret_cast<uint8_t*>(slot_by_field40_from_24_4b03e0(global_5b7e90_field_94_4f0290(), at(p, 0x30)));
    if (!slot || (at<uint8_t>(slot, 0x44) & 1)) {
        for (int j = 0; j < 2; ++j) {
            const int base = j ? 0x1790 : 0x1648;
            for (int k = 0; k < 2; ++k) {
                void* const obj = at<void*>(p, base + k * 4);
                uint8_t* const c = chain_405570(obj);
                uint8_t* const d = at<uint8_t*>(obj, 0x64);
                at(d, 0x9c) = -1;
                chain_from_data_w161(c, d);
                obj_set_flag4_4056e0(obj, 0);
            }
        }
        return 0;
    }
    for (int k = 0; k < 2; ++k) {
        void* const obj = at<void*>(p, 0x1648 + k * 4);
        uint8_t* const c = chain_405570(obj);
        uint8_t* const d = at<uint8_t*>(obj, 0x64);
        const int v = at(slot, 0x88 + k * 4);
        at(d, 0x9c) = v;
        int flag;
        if (v == -1) {
            chain_from_data_w161(c, d);
            flag = 0;
        } else {
            const void* const e = entry52_unless_dead_4aead0(reinterpret_cast<void*>(global_5b7ff0_get()), v);
            if (e) chain_take_entry_w161(c, e);
            flag = 1;
        }
        obj_set_flag4_4056e0(obj, flag);
    }
    for (int k = 0; k < 2; ++k) {
        void* const obj = at<void*>(p, 0x1790 + k * 4);
        uint8_t* const c = chain_405570(obj);
        uint8_t* const d = at<uint8_t*>(obj, 0x64);
        const int v = at(slot, 0x90 + k * 4);
        at(d, 0x9c) = v;
        int flag;
        if (v == -1) {
            chain_from_data_w161(c, d);
            flag = 0;
        } else {
            const void* const e = entry52_unless_dead_4aead0(reinterpret_cast<void*>(global_5b7ff0_get()), v);
            if (e) chain_take_entry_w161(c, e);
            flag = at(d, 0x9c) != -1 ? 1 : 0;
        }
        obj_set_flag4_4056e0(obj, flag);
    }
    uint8_t* const s = send_11a_field40_4ae370(slot);
    if (!s) return 0;
    const int kind = at(s, 0x1c);
    if (kind != 0x74 && kind != 0x75) return kind;
    uint8_t* const c = chain_405570(at<void*>(p, 0x1648));
    void* const e = entry52_unless_dead_4aead0(reinterpret_cast<void*>(global_5b7ff0_get()), 200);
    if (!e) return 0;
    chain_take_entry_w161(c, e);
    return reinterpret_cast<int>(e);
}
RE_HOOK(0x4ab3c0, panel_slots_refresh_4ab3c0, "83 ec 14 53 55 8b 6c 24 28");

// Panel an +0x1644 (Liste aus p+0x10 -> +0x10 -> +0x14) einrichten: Flags, Rechtecke, Wert 1.5 an +0x48, unter
// parent hängen, Mittelpunkt von Element 1000 nach 0x5b7910/0x5b7914, Objekte 0x2a/0x2b (+0x1648), 0x2c/0x2d
// (+0x1790) und 0x2e bis 0x31 (+0x18d8) mit Datenblöcken verbinden, acht Einträge ab +0x1b70 füllen. Rückgabe
// EAX = 9 (letztes LEA 3 * 3 der Schleife).
// FUNCTION: STTA 0x4ad520
int __cdecl panel_init_1644_4ad520(uint8_t* p, int parent) {
    uint8_t* const m = at<uint8_t*>(p, 0x10);
    void* const list = at<void*>(at<uint8_t*>(m, 0x10), 0x14);
    const int src = at(at<uint8_t*>(m, 0xc), 0x14);
    at<void*>(p, 0x1644) = list;
    obj_set_flag4_list_4056a0(list, 1);
    input_dispatch_82f_all_4055b0(at<void*>(p, 0x1644), 1);
    rect_update_all_405600(at<void*>(p, 0x1644), 0.0f, 0.0f);
    list_set_obj_48_405670(at<void*>(p, 0x1644), 0x3fc00000);  // 1.5f
    node_reparent_list_405710(at<void*>(p, 0x1644), parent);
    uint8_t* const r = static_cast<uint8_t*>(find_next_by_key_405590(src, 1000));
    // FILD + FIADD: exakte Ganzzahlsumme, einmal auf float gerundet
    g_float_5b7910 = static_cast<float>(static_cast<int64_t>(at(r, 0x14) / 2) + at(r, 0xc));
    g_float_5b7914 = static_cast<float>(static_cast<int64_t>(at(r, 0x18) / 2) + at(r, 0x10));
    for (int i = 0; i < 2; ++i) panel_obj_init_w161(p, 0x1648 + i * 4, p + 0x1650 + i * 0xa0, i + 0x2a);
    for (int i = 0; i < 2; ++i) panel_obj_init_w161(p, 0x1790 + i * 4, p + 0x1798 + i * 0xa0, i + 0x2c);
    at<void*>(p, 0x1b68) = list_first(at<uint8_t*>(at<uint8_t*>(m, 0xc), 0x20) + 0x58);
    at<void*>(p, 0x1b6c) = list_first(at<uint8_t*>(at<uint8_t*>(m, 0xc), 0x24) + 0x58);
    const int keys = at(at<uint8_t*>(m, 0xc), 0x38);
    for (int i = 0; i < 8; ++i) {
        uint8_t* const e = p + 0x1b70 + i * 0x34;
        std::memcpy(e, find_next_by_key_405590(keys, i), 0x34);
        at(e, 8) = 100;
        at(e, 0x10) = 0;
        at(e, 0xc) = 0;
    }
    for (int k = 0; k < 4; ++k) {
        uint8_t* const c = panel_obj_init_w161(p, 0x18d8 + k * 4, p + 0x18e8 + k * 0xa0, k + 0x2e);
        std::memcpy(c + 0x2c, k == 1 ? p + 0x1c74 : p + 0x1b70 + k * 0x34, 0x34);
    }
    return 9;
}
RE_HOOK(0x4ad520, panel_init_1644_4ad520, "51 53 8b 5c 24 0c 55 56");
