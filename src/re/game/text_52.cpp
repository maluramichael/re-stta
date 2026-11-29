// Nachbauten aus dem Adressbereich 0x520000 bis 0x52ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
auto* const input_dispatch = re::orig<int __cdecl(int target, int kind, int a, int b)>(0x5381c0);
auto* const global_5b191c_get = re::orig<int __cdecl()>(0x402e70);
auto* const global_5b7ffc_get_4f0cb0 = re::orig<int __cdecl()>(0x4f0cb0);

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
}  // namespace

// va_format(0x5610d4, ftol(x * g_55c3ec + g_55c308)), x87 wie im Original (Zwischenwerte in Erweiterung).
// FUNCTION: STTA 0x528680
__declspec(naked) const char* __cdecl format_scaled_int_528680(float) {
    __asm {
        fld dword ptr [esp + 4]
        mov eax, 0x55c3ec
        fmul dword ptr [eax]
        mov eax, 0x55c308
        fadd dword ptr [eax]
        mov eax, 0x54dd50
        call eax
        push eax
        push 0x5610d4
        mov eax, 0x533ff0
        call eax
        add esp, 8
        ret
    }
}
RE_HOOK(0x528680, format_scaled_int_528680, "d9 44 24 04 d8 0d ec c3 55 00");

// Eintrag i (Größe 0x1c) der Tabelle, nur wenn sein Feld +4 gleich 1 ist, sonst nullptr.
// FUNCTION: STTA 0x52b580
void* __cdecl entry1c_if_state1_52b580(uint8_t* base, int i) {
    uint8_t* e = base + i * 0x1c;
    return at(e, 4) == 1 ? e : nullptr;
}
RE_HOOK(0x52b580, entry1c_if_state1_52b580, "8b 44 24 08 8b 54 24 04");

// Feld +0x14 des Eintrags i (Größe 0x1c), 0 bei Index -1.
// FUNCTION: STTA 0x52b5b0
int __cdecl entry1c_field14_52b5b0(uint8_t* base, int i) {
    if (i == -1) return 0;
    return at(base + i * 0x1c, 0x14);
}
RE_HOOK(0x52b5b0, entry1c_field14_52b5b0, "8b 44 24 08 83 f8 ff");

// Nachricht 0x1115 an das Objekt aus 0x5b191c, falls vorhanden.
// FUNCTION: STTA 0x52c990
int __cdecl send_1115_to_5b191c_52c990(int a, int b) {
    int t = global_5b191c_get();
    if (!t) return 0;
    return input_dispatch(t, 0x1115, a, b);
}
RE_HOOK(0x52c990, send_1115_to_5b191c_52c990, "e8 db 64 ed ff 85 c0");

// Nachricht 0x1117 (a, 0) an das Objekt aus 0x5b191c, ohne Objekt kommt a zurück.
// FUNCTION: STTA 0x52c9c0
int __cdecl send_1117_to_5b191c_52c9c0(int a) {
    int t = global_5b191c_get();
    if (!t) return a;
    return input_dispatch(t, 0x1117, a, 0);
}
RE_HOOK(0x52c9c0, send_1117_to_5b191c_52c9c0, "e8 ab 64 ed ff 85 c0");

// Nachricht 0x1118 (a, 0) an das Objekt aus 0x5b191c, ohne Objekt kommt a zurück.
// FUNCTION: STTA 0x52c9f0
int __cdecl send_1118_to_5b191c_52c9f0(int a) {
    int t = global_5b191c_get();
    if (!t) return a;
    return input_dispatch(t, 0x1118, a, 0);
}
RE_HOOK(0x52c9f0, send_1118_to_5b191c_52c9f0, "e8 7b 64 ed ff 85 c0");

// Nächster Eintrag (Größe 0x1c, 0xd6 Stück) nach i, dessen erstes Feld 1 ist, sonst -1.
// FUNCTION: STTA 0x52b520
int __cdecl entry1c_next_state1_52b520(uint8_t* base, int i) {
    for (++i; i < 0xd6; ++i) {
        if (at(base + i * 0x1c, 0) == 1) return i;
    }
    return -1;
}
RE_HOOK(0x52b520, entry1c_next_state1_52b520, "8b 44 24 08 40 3d d6 00 00 00");

// Vorheriger Eintrag (Größe 0x1c) vor i, dessen erstes Feld 1 ist, sonst -1.
// FUNCTION: STTA 0x52b550
int __cdecl entry1c_prev_state1_52b550(uint8_t* base, int i) {
    for (--i; i >= 0; --i) {
        if (at(base + i * 0x1c, 0) == 1) return i;
    }
    return -1;
}
RE_HOOK(0x52b550, entry1c_prev_state1_52b550, "8b 44 24 08 48 85 c0");

// Nachricht 0x1213 mit Zeiger auf (a, b) an das Objekt aus 0x5b7ffc.
// FUNCTION: STTA 0x52cf50
int __cdecl send_1213_to_5b7ffc_52cf50(int a, int b) {
    int v[2];
    v[0] = a;
    v[1] = b;
    int t = global_5b7ffc_get_4f0cb0();
    return input_dispatch(t, 0x1213, reinterpret_cast<int>(v), 0);
}
RE_HOOK(0x52cf50, send_1213_to_5b7ffc_52cf50, "83 ec 08 8b 44 24 0c 8b 4c 24 10");

// Setzt drei Felder (+0x2c, +0x30, +0x34) auf Konstanten (Float-Bitmuster), +0x28 auf 0 und 0x5ad10c auf 1. Gibt p zurück.
// FUNCTION: STTA 0x52d6d0
void* __cdecl set_defaults_2c_30_34_52d6d0(void* p) {
    at<uint32_t>(p, 0x2c) = 0xbe900000;
    at<uint32_t>(p, 0x30) = 0xc118c000;
    at<uint32_t>(p, 0x34) = 0x421d2000;
    at(p, 0x28) = 0;
    re::global<int>(0x5ad10c) = 1;
    return p;
}
RE_HOOK(0x52d6d0, set_defaults_2c_30_34_52d6d0, "8b 44 24 04 c7 40 2c 00 00 90 be");

// ---- Welle 6, Paket 3 (65 bis 100 Byte)
namespace {
auto* const locale_text_1bc_w6 = re::orig<const char* __cdecl(int)>(0x4aed30);
auto* const locale_get_string_w6 = re::orig<const char* __cdecl(int)>(0x401730);
auto* const bt_fatal_w6 = re::orig<int __cdecl(const char*, ...)>(0x531f30);
}  // namespace

// Zähler +0x98 in 0 bis 8 umlaufen lassen (>= 9 gibt 0, < 0 gibt 8), Text locale_text_1bc davon an das Objekt (+0xa0)->+0xc (Nachricht 0x8a5).
// FUNCTION: STTA 0x527010
int __cdecl cycle_text_send_8a5_527010(uint8_t* p) {
    if (at<int>(p, 0x98) >= 9) at<int>(p, 0x98) = 0;
    if (at<int>(p, 0x98) < 0) at<int>(p, 0x98) = 8;
    const char* s = locale_text_1bc_w6(at<int>(p, 0x98));
    return input_dispatch(at<int>(at<uint8_t*>(p, 0xa0), 0xc), 0x8a5, reinterpret_cast<int>(s), 0);
}
RE_HOOK(0x527010, cycle_text_send_8a5_527010, "56 8b 74 24 08 83 be 98 00 00 00 09");

// Qualitätsstufe 0 bis 2 als Menütext (0x400 + q); sonst bt_fatal und 0.
// FUNCTION: STTA 0x528630
const char* __cdecl quality_text_528630(int q) {
    if (q == 0) return locale_get_string_w6(0x400);
    if (q == 1) return locale_get_string_w6(0x401);
    if (q == 2) return locale_get_string_w6(0x402);
    bt_fatal_w6(reinterpret_cast<const char*>(0x58b790));
    return nullptr;
}
RE_HOOK(0x528630, quality_text_528630, "8b 44 24 04 83 e8 00 74 32");

// Winkel x und y (Grad) im Objekt (+0x54)->+8 ablegen (+0x9c, +0xa0) und tan(x * k), tan(y * k) in +0xa4, +0xa8.
// FUNCTION: STTA 0x52cf80
__declspec(naked) void __cdecl store_angles_tan_52cf80(void*, float, float) {
    __asm {
        push esi
        mov eax, [esp + 8]
        mov edx, [esp + 0xc]
        mov ecx, [eax + 0x54]
        mov esi, [ecx + 8]
        mov eax, [esp + 0x10]
        mov [esi + 0x9c], edx
        mov [esi + 0xa0], eax
        mov ecx, 0x55c308
        fld dword ptr [esp + 0xc]
        fmul dword ptr [ecx]
        push ecx
        fstp dword ptr [esp]
        mov eax, 0x53c5b0
        call eax
        fstp dword ptr [esi + 0xa4]
        mov ecx, 0x55c308
        fld dword ptr [esp + 0x14]
        fmul dword ptr [ecx]
        fstp dword ptr [esp]
        mov eax, 0x53c5b0
        call eax
        fstp dword ptr [esi + 0xa8]
        add esp, 4
        pop esi
        ret
    }
}
RE_HOOK(0x52cf80, store_angles_tan_52cf80, "8b 44 24 04 8b 54 24 08 d9 44 24 08");
