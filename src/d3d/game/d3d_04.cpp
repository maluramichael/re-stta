// Nachbauten aus D3D.dll, 0x10004000 bis 0x10007fff (Welle D3), Beleg ghidra/dump.py --modul D3D <adresse>.
// Einrichtung des Treibers auf dem Display-Kontext: DirectDraw-Treiber, D3D-Geräte, Anzeigemodi, Z-Puffer- und
// Texturformate aufzählen, filtern und anlegen. Ergebnis jedes DirectX-Aufrufs nach 0x10037ee4.
#include "../../re/game/display_window.h"
#include "../border_blur.h"
#include "../frame_dump.h"
#include "../hook.h"
#include "../letterbox.h"

#include <objbase.h>

#include <cstdint>
#include <cstring>

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "advapi32.lib")

namespace {

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

// Methode offset/4 der COM-Vtable von obj (__stdcall, this zuerst), wie im Original über [vtable + offset].
template <class R = HRESULT, class... A>
R vcall(void* obj, int offset, A... args) {
    using F = R(__stdcall*)(void*, A...);
    return (*reinterpret_cast<F*>(*static_cast<uint8_t**>(obj) + offset))(obj, args...);
}

// String, GUID bzw. Code (Rückruf) in der Original-DLL.
const char* str(uint32_t va) {
    return &d3d::global<const char>(va);
}
const GUID* guid(uint32_t va) {
    return &d3d::global<const GUID>(va);
}
void* code(uint32_t va) {
    return &d3d::global<uint8_t>(va);
}

HRESULT& g_last_result() {
    return d3d::global<HRESULT>(0x10037ee4);
}

auto dx_error_string_10002250() {
    return d3d::orig<const char* __cdecl(int)>(0x10002250);
}
auto driver_log_error_10002ac0() {
    return d3d::orig<int __cdecl(const char*, ...)>(0x10002ac0);
}
auto debug_printf_10016040() {
    return d3d::orig<int __cdecl(const char*, ...)>(0x10016040);
}
auto mem_alloc_10016440() {
    return d3d::orig<void* __cdecl(uint32_t)>(0x10016440);
}
auto mem_free_10016450() {
    return d3d::orig<int __cdecl(void*)>(0x10016450);
}
auto bpp_to_ddbd_100043a0() {
    return d3d::orig<uint32_t __cdecl(int)>(0x100043a0);
}
auto free_display_modes_10003ff0() {
    return d3d::orig<int __cdecl(void*)>(0x10003ff0);
}
auto free_driver_list_10003fa0() {
    return d3d::orig<int __cdecl(void*)>(0x10003fa0);
}
// Import-Thunks (JMP [IAT]) der DLL.
auto DirectDrawEnumerateExA() {
    return d3d::orig<HRESULT __stdcall(void*, void*, uint32_t)>(0x100159e0);
}
auto DirectDrawCreateEx() {
    return d3d::orig<HRESULT __stdcall(const GUID*, void**, const GUID*, void*)>(0x100159e6);
}

// Gemeinsames Ende der Aufzähl- und Anlegefunktionen: Fehlertext mit dem Text zum Code melden, 0 zurück.
int report_failure(uint32_t message, HRESULT hr) {
    driver_log_error_10002ac0()(str(message), dx_error_string_10002250()(hr));
    return 0;
}

// Verkettete Liste (Verweis auf den nächsten Eintrag in +0) freigeben.
void free_list(uint32_t* e) {
    while (e) {
        uint32_t* next = reinterpret_cast<uint32_t*>(e[0]);
        mem_free_10016450()(e);
        e = next;
    }
}

}  // namespace

int __cdecl present_10004110(void* ctx);  // weiter unten

// Fertiges Bild zeigen (Flip bzw. Blt, 0x10004110), wenn +0x1ac == 1, sonst 1. Aufrufer: SPPD_BeginScene.
// FUNCTION: D3D 0x10004300
int __cdecl device_begin_scene_10004300(void* ctx) {
    if (at(ctx, 0x1ac) == 1) return present_10004110(ctx);
    return 1;
}
D3D_HOOK(0x10004300, device_begin_scene_10004300, "8b 44 24 04 83 b8 ac 01 00 00 01");

// Texturformatliste +0x3a0 freigeben; der Kopf bleibt stehen. EAX ist am Ende immer 0.
// FUNCTION: D3D 0x100040e0
int __cdecl texture_format_list_free_100040e0(void* ctx) {
    free_list(at<uint32_t*>(ctx, 0x3a0));
    return 0;
}
D3D_HOOK(0x100040e0, texture_format_list_free_100040e0, "8b 44 24 04 8b 80 a0 03 00 00");

// Z-Pufferformatliste +0x398 freigeben, +0x39c (Auswahl) und +0x398 auf 0.
// FUNCTION: D3D 0x10004040
int __cdecl zbuffer_format_list_clear_10004040(void* ctx) {
    free_list(at<uint32_t*>(ctx, 0x398));
    at<uint32_t>(ctx, 0x39c) = 0;
    at<uint32_t>(ctx, 0x398) = 0;
    return 0;
}
D3D_HOOK(0x10004040, zbuffer_format_list_clear_10004040, "53 57 8b 7c 24 0c 33 db");

// Geräteliste +0x390 freigeben, +0x394 (Auswahl) und +0x390 auf 0.
// FUNCTION: D3D 0x10004090
int __cdecl device_list_clear_10004090(void* ctx) {
    free_list(at<uint32_t*>(ctx, 0x390));
    at<uint32_t>(ctx, 0x394) = 0;
    at<uint32_t>(ctx, 0x390) = 0;
    return 0;
}
D3D_HOOK(0x10004090, device_list_clear_10004090, "53 57 8b 7c 24 0c 33 db");

// IDirectDraw7 (+0x354) QueryInterface (Vtable +0) auf die IID bei 0x10023288 nach +0x358 (IDirect3D7).
// FUNCTION: D3D 0x10004b90
int __cdecl query_d3d7_interface_10004b90(void* ctx) {
    void* dd = at<void*>(ctx, 0x354);
    HRESULT hr = g_last_result() = vcall(dd, 0x0, guid(0x10023288), &at<void*>(ctx, 0x358));
    if (hr < 0) return report_failure(0x10027250, hr);  // "Unable to obtain a DX7 D3D interface..."
    return 1;
}
D3D_HOOK(0x10004b90, query_d3d7_interface_10004b90, "8b 4c 24 04 8b 81 54 03 00 00");

// Rückruf von IDirect3D7::EnumDevices (Code ohne Ghidra-Funktion, #3175): je Gerät einen Knoten vorn in die Liste
// ctx+0x390. Knoten: +0 next, +4 Beschreibung und +8 Name (Kopien hinter +0x130), +0xc D3DDEVICEDESC7 (0xec Byte),
// +0xf8 Geräte-GUID, +0x108 Hardware-Rasterung (dwDevCaps Bit 19), +0x10c Bit 16, +0x110 ctx+0x1e0 Bit 19,
// +0x114 ctx+0x344 Bit 17, +0x118 Desc+0x44 Bit 18, +0x11c/+0x11e Wörter aus Desc+0xb8/+0xba, +0x120..+0x12c Floats
// aus Desc+0x98, +0xa0, +0x9c, +0xa4. Hardware-Geräte schreiben eine Beschreibung ins Debug-Log. Kein Speicher: 0.
// FUNCTION: D3D 0x10004be0
HRESULT __stdcall d3d_device_callback_10004be0(const char* desc, const char* name, const void* dd, void* ctx) {
    const size_t desc_len = std::strlen(desc) + 1;
    const size_t name_len = std::strlen(name) + 1;
    auto* node =
        static_cast<uint8_t*>(d3d::orig<void* __cdecl(size_t, size_t)>(0x1001752b)(desc_len + name_len + 0x130, 1));
    if (!node) return 0;
    at<void*>(node, 0) = at<void*>(ctx, 0x390);
    at<void*>(ctx, 0x390) = node;
    std::memcpy(node + 0xc, dd, 0x3b * 4);
    std::memcpy(node + 0xf8, node + 0xd0, 16);
    char* desc_copy = reinterpret_cast<char*>(node + 0x130);
    at<char*>(node, 4) = desc_copy;
    at<char*>(node, 8) = desc_copy + desc_len;
    std::memcpy(desc_copy, desc, desc_len);
    std::memcpy(desc_copy + desc_len, name, name_len);
    const uint32_t caps = at<uint32_t>(node, 0xc);
    at<uint32_t>(node, 0x108) = (caps >> 19) & 1;
    at<uint32_t>(node, 0x10c) = (caps >> 16) & 1;
    at<uint32_t>(node, 0x114) = (at<uint32_t>(ctx, 0x344) >> 17) & 1;
    at<uint32_t>(node, 0x118) = (at<uint32_t>(node, 0x50) >> 18) & 1;
    at<uint32_t>(node, 0x110) = (at<uint32_t>(ctx, 0x1e0) >> 19) & 1;
    at<uint16_t>(node, 0x11c) = at<uint16_t>(node, 0xc4);
    at<uint16_t>(node, 0x11e) = at<uint16_t>(node, 0xc6);
    at<uint32_t>(node, 0x120) = at<uint32_t>(node, 0xa4);
    at<uint32_t>(node, 0x124) = at<uint32_t>(node, 0xac);
    at<uint32_t>(node, 0x128) = at<uint32_t>(node, 0xa8);
    at<uint32_t>(node, 0x12c) = at<uint32_t>(node, 0xb0);
    if (at<uint32_t>(node, 0x108)) {
        debug_printf_10016040()(str(0x10027360), at<char*>(node, 8), at<char*>(node, 4));
        if (at<uint32_t>(node, 0x10c)) debug_printf_10016040()(str(0x10027340));
        if (at<uint32_t>(node, 0x118)) debug_printf_10016040()(str(0x1002731c));
        debug_printf_10016040()(str(0x100272e0), static_cast<unsigned>(at<uint16_t>(node, 0x11c)),
                                static_cast<unsigned>(at<uint16_t>(node, 0x11e)));
        debug_printf_10016040()(
            str(0x100272a4), static_cast<double>(at<float>(node, 0x120)), static_cast<double>(at<float>(node, 0x124)),
            static_cast<double>(at<float>(node, 0x128)), static_cast<double>(at<float>(node, 0x12c)));
        debug_printf_10016040()(str(0x10027294));
    }
    return 1;
}
D3D_HOOK(0x10004be0, d3d_device_callback_10004be0, "51 53 57 8b 7c 24 10 83 c9 ff");

// Geräteliste leeren, dann IDirect3D7::EnumDevices (Vtable +0xc) mit dem Rückruf 0x10004be0.
// FUNCTION: D3D 0x10004eb0
int __cdecl enumerate_d3d_devices_10004eb0(void* ctx) {
    device_list_clear_10004090(ctx);
    HRESULT hr = g_last_result() = vcall(at<void*>(ctx, 0x358), 0xc, code(0x10004be0), ctx);
    if (hr < 0) return report_failure(0x10027384, hr);  // "Unable to enumerate DX7 D3D devices..."
    return 1;
}
D3D_HOOK(0x10004eb0, enumerate_d3d_devices_10004eb0, "56 8b 74 24 08 56");

// Breite des niedrigsten zusammenhängenden Bitblocks einer Farbmaske (Nullen unten überspringen, Einsen zählen).
static uint32_t mask_bits(uint32_t m) {
    if (!m) return 0;
    while (!(m & 1)) m >>= 1;
    uint32_t n = 0;
    for (; m & 1; m >>= 1) ++n;
    return n;
}

// Rückruf von EnumTextureFormats (Code ohne Ghidra-Funktion, #3175). Filter: Mit ctx+0x1b0 == 1 nur palettierte
// Formate (DDPF_PALETTEINDEXED8), sonst nur die Bittiefe ctx+0x1d4. Knoten (0x3c Byte, genullt) vorn in die Liste
// ctx+0x3a0: +4 DDPIXELFORMAT (0x20 Byte); palettiert +0x34 = 8, +0x38 = 1; RGB +0x24..+0x30 Bitbreiten von Rot,
// Grün, Blau, Alpha (Alpha nur mit DDPF_ALPHAPIXELS). Weder palettiert noch RGB: Knoten freigeben. Kein Speicher: 0.
// FUNCTION: D3D 0x100056a0
HRESULT __stdcall texture_format_callback_100056a0(const void* pf, void* ctx) {
    const uint32_t flags = at<uint32_t>(const_cast<void*>(pf), 4);
    if (at<uint32_t>(ctx, 0x1b0) == 1) {
        if (!(flags & 0x20)) return 1;
    } else if (at<uint32_t>(const_cast<void*>(pf), 0xc) != at<uint32_t>(ctx, 0x1d4)) {
        return 1;
    }
    auto* node = static_cast<uint8_t*>(mem_alloc_10016440()(0x3c));
    if (!node) return 0;
    std::memset(node, 0, 0x3c);
    std::memcpy(node + 4, pf, 0x20);
    if (flags & 0x20) {
        at<uint32_t>(node, 0x38) = 1;
        at<uint32_t>(node, 0x34) = 8;
        debug_printf_10016040()(str(0x10027b8c));
    } else if (flags & 0x40) {
        const uint32_t r = mask_bits(at<uint32_t>(node, 0x14));
        const uint32_t g = mask_bits(at<uint32_t>(node, 0x18));
        const uint32_t b = mask_bits(at<uint32_t>(node, 0x1c));
        const uint32_t a = (flags & 1) ? mask_bits(at<uint32_t>(node, 0x20)) : 0;
        at<uint32_t>(node, 0x24) = r;
        at<uint32_t>(node, 0x28) = g;
        at<uint32_t>(node, 0x2c) = b;
        at<uint32_t>(node, 0x30) = a;
        debug_printf_10016040()(str(0x10027b5c), r, g, b, a);
    } else {
        mem_free_10016450()(node);
        return 1;
    }
    at<void*>(node, 0) = at<void*>(ctx, 0x3a0);
    at<void*>(ctx, 0x3a0) = node;
    return 1;
}
D3D_HOOK(0x100056a0, texture_format_callback_100056a0, "8b 44 24 08 53 8b 5c 24 08");

// Texturformatliste freigeben, dann IDirect3DDevice7::EnumTextureFormats (Vtable +0x10) mit dem Rückruf
// 0x100056a0. Erfolg nur bei Ergebnis 0 (JZ, nicht JGE).
// FUNCTION: D3D 0x10005880
int __cdecl enumerate_texture_formats_10005880(void* ctx) {
    texture_format_list_free_100040e0(ctx);
    HRESULT hr = g_last_result() = vcall(at<void*>(ctx, 0x35c), 0x10, code(0x100056a0), ctx);
    if (hr != 0) return report_failure(0x10027bbc, hr);  // "Enumeration of texture formats failed..."
    return 1;
}
D3D_HOOK(0x10005880, enumerate_texture_formats_10005880, "56 8b 74 24 08 56");

// Rückruf von EnumDisplayModes (Code ohne Ghidra-Funktion, #3175): je Modus einen Knoten (0x14 Byte) vorn in die
// Liste ctx+0x388 hängen: +0 next, +4 Breite (DDSURFACEDESC2 +0xc), +8 Höhe (+8), +0xc Bittiefe (+0x54), +0x10 0.
// Kein Speicher: 0 (Aufzählung abbrechen), sonst 1.
// FUNCTION: D3D 0x100048f0
HRESULT __stdcall display_mode_callback_100048f0(void* desc, void* ctx) {
    auto* node = static_cast<uint32_t*>(mem_alloc_10016440()(0x14));
    if (!node) return 0;
    node[1] = at<uint32_t>(desc, 0xc);
    node[2] = at<uint32_t>(desc, 0x8);
    node[3] = at<uint32_t>(desc, 0x54);
    node[4] = 0;
    node[0] = at<uint32_t>(ctx, 0x388);
    at<uint32_t*>(ctx, 0x388) = node;
    return 1;
}
D3D_HOOK(0x100048f0, display_mode_callback_100048f0, "6a 14 e8 49 1b 01 00");

// Modusliste leeren (0x10003ff0), dann IDirectDraw7::EnumDisplayModes (Vtable +0x20) mit dem Rückruf 0x100048f0.
// FUNCTION: D3D 0x10004ae0
int __cdecl enumerate_display_modes_10004ae0(void* ctx) {
    free_display_modes_10003ff0()(ctx);
    HRESULT hr = g_last_result() =
        vcall(at<void*>(ctx, 0x354), 0x20, 0u, static_cast<void*>(nullptr), ctx, code(0x100048f0));
    if (hr < 0) return report_failure(0x10027204, hr);  // "Display enumeration failed (%s)..."
    d3d::add_scaled_modes(ctx);                         // ABWEICHUNG (#4022): Fenstermodi Fenster / k
    return 1;
}
D3D_HOOK(0x10004ae0, enumerate_display_modes_10004ae0, "56 8b 74 24 08 56");

// Rückruf von EnumZBufferFormats (Code ohne Ghidra-Funktion, #3175): je Format einen Knoten (0x30 Byte) vorn in die
// Liste ctx+0x398: +0 next, +4 DDPIXELFORMAT (0x20 Byte), +0x24 Z-Bits ohne Stencil (+0x10 minus +0x14), +0x28
// Stencil-Bits, +0x2c 0. Kein Speicher: 0, sonst 1.
// FUNCTION: D3D 0x100053c0
HRESULT __stdcall zbuffer_format_callback_100053c0(const void* pf, void* ctx) {
    auto* node = static_cast<uint8_t*>(mem_alloc_10016440()(0x30));
    if (!node) return 0;
    at<void*>(node, 0) = at<void*>(ctx, 0x398);
    at<void*>(ctx, 0x398) = node;
    std::memcpy(node + 4, pf, 0x20);
    at<uint32_t>(node, 0x2c) = 0;
    at<uint32_t>(node, 0x24) = at<uint32_t>(node, 0x10) - at<uint32_t>(node, 0x14);
    at<uint32_t>(node, 0x28) = at<uint32_t>(node, 0x14);
    return 1;
}
D3D_HOOK(0x100053c0, zbuffer_format_callback_100053c0, "6a 30 e8 79 10 01 00");

// Z-Pufferformatliste leeren, dann IDirect3D7::EnumZBufferFormats (Vtable +0x18) für das Gerät +0x180 mit dem
// Rückruf 0x100053c0.
// FUNCTION: D3D 0x10005420
int __cdecl enumerate_zbuffer_formats_10005420(void* ctx) {
    zbuffer_format_list_clear_10004040(ctx);
    HRESULT hr = g_last_result() = vcall(at<void*>(ctx, 0x358), 0x18, &at<uint8_t>(ctx, 0x180), code(0x100053c0), ctx);
    if (hr < 0) return report_failure(0x100278f8, hr);  // "Failure to enumerate z-buffer formats..."
    return 1;
}
D3D_HOOK(0x10005420, enumerate_zbuffer_formats_10005420, "56 8b 74 24 08 56");

// Rückruf von EnumTextureFormats (Code ohne Ghidra-Funktion, #3175): nicht palettiertes Format mit 32 Bit gefunden,
// dann *found = 1 und Aufzählung beenden (0), sonst weiter (1).
// FUNCTION: D3D 0x100076f0
HRESULT __stdcall texture_32bit_callback_100076f0(const void* pf, uint32_t* found) {
    if (!(at<uint8_t>(const_cast<void*>(pf), 4) & 0x20) && at<uint32_t>(const_cast<void*>(pf), 0xc) == 0x20) {
        *found = 1;
        return 0;
    }
    return 1;
}
D3D_HOOK(0x100076f0, texture_32bit_callback_100076f0, "8b 44 24 04 b9 20 00 00 00");

// IDirect3DDevice7::EnumTextureFormats (Vtable +0x10) mit dem Rückruf 0x100076f0, der einen Wert (Start 0) setzt;
// der Wert kommt nach +0x1c0 und in EAX. Bei Ergebnis != 0 Fehlermeldung und 0. Aufrufer u. a.
// SPPD_DoesSupport32BitTextures.
// FUNCTION: D3D 0x10007720
uint32_t __cdecl texture_format_probe_10007720(void* ctx) {
    uint32_t value = 0;
    HRESULT hr = g_last_result() = vcall(at<void*>(ctx, 0x35c), 0x10, code(0x100076f0), &value);
    if (hr != 0) return report_failure(0x10028310, hr);  // "Enumeration of texture formats failed..."
    at<uint32_t>(ctx, 0x1c0) = value;
    return value;
}
D3D_HOOK(0x10007720, texture_format_probe_10007720, "51 56 8b 74 24 0c 8d 54 24 04");

// Rückruf für DirectDrawEnumerateExA (DDENUMCALLBACKEXA, fünf Argumente, RET 0x14): legt einen Eintrag
// {next, GUID (NULL -> GUID bei 0x10026ef0), Beschreibung, Name, Texte} vorn in die Treiberliste +0x380.
// 0, wenn die Anforderung scheitert, sonst 1.
// FUNCTION: D3D 0x10004640
int __stdcall ddraw_enum_driver_callback_10004640(const GUID* id, const char* description, const char* name, void* ctx,
                                                  void* /*monitor*/) {
    const uint32_t desc_size = static_cast<uint32_t>(std::strlen(description)) + 1;
    const uint32_t name_size = static_cast<uint32_t>(std::strlen(name)) + 1;
    uint32_t* node = static_cast<uint32_t*>(mem_alloc_10016440()(name_size + desc_size + 0x1c));
    if (!node) return 0;
    std::memcpy(&node[1], id ? id : guid(0x10026ef0), 16);
    node[0] = at<uint32_t>(ctx, 0x380);
    at<uint32_t*>(ctx, 0x380) = node;
    char* text = reinterpret_cast<char*>(node) + 0x1c;
    node[6] = reinterpret_cast<uint32_t>(text + desc_size);
    node[5] = reinterpret_cast<uint32_t>(text);
    std::memcpy(text, description, desc_size);
    std::memcpy(reinterpret_cast<char*>(node[6]), name, name_size);
    return 1;
}
D3D_HOOK(0x10004640, ddraw_enum_driver_callback_10004640, "55 8b 6c 24 0c 56 57");

// IDirectDraw7 (+0x354) freigeben, Treiberliste leeren (0x10003fa0), dann DirectDrawEnumerateExA mit dem
// Rückruf 0x10004640 und Flags 7.
// FUNCTION: D3D 0x10004730
int __cdecl enumerate_ddraw_drivers_10004730(void* ctx) {
    if (void* dd = at<void*>(ctx, 0x354)) {
        vcall<ULONG>(dd, 0x8);
        at<void*>(ctx, 0x354) = nullptr;
    }
    free_driver_list_10003fa0()(ctx);
    HRESULT hr = g_last_result() = DirectDrawEnumerateExA()(code(0x10004640), ctx, 7);
    if (hr < 0) return report_failure(0x1002704c, hr);  // "Installation or setup failure (%s)..."
    return 1;
}
D3D_HOOK(0x10004730, enumerate_ddraw_drivers_10004730, "56 8b 74 24 08 8b 86 54 03 00 00");

// Z-Pufferformate +0x398 gegen die Z-Puffer-Tiefen des gewählten Geräts (+0x394, Maske +0x84) prüfen: +0x2c = 1,
// wenn die Tiefe +0x10 passt; jede Zeile ins Log. Liest nur das fünfte Stapelargument (cdecl, plain RET).
// 0 ohne gewähltes Gerät, sonst 1.
// FUNCTION: D3D 0x10004940
int __cdecl zbuffer_formats_validate_10004940(int, int, int, int, void* ctx) {
    uint8_t* device = at<uint8_t*>(ctx, 0x394);
    if (!device) return 0;
    const uint32_t depths = at<uint32_t>(device, 0x84);
    for (uint32_t* e = at<uint32_t*>(ctx, 0x398); e; e = reinterpret_cast<uint32_t*>(e[0])) {
        e[11] = 0;
        if (depths & bpp_to_ddbd_100043a0()(static_cast<int>(e[4]))) e[11] = 1;
        const char* label = e[11] == 1 ? str(0x1002718c) : str(0x1002717c);  // "Valid" / "Invalid depth!"
        debug_printf_10016040()(str(0x1002713c), label, e[4] - e[5], e[5]);  // "[D3D DRIVER]: ZBuffer depth[%s]: ..."
    }
    return 1;
}
D3D_HOOK(0x10004940, zbuffer_formats_validate_10004940, "8b 4c 24 14 8b 81 94 03 00 00");

// IDirectDraw7::SetCooperativeLevel (Vtable +0x50) für das Fenster +0x370: 0x11 (Vollbild, exklusiv), wenn
// +0x1a0 gesetzt ist, sonst 8 (normal).
// FUNCTION: D3D 0x10004f80
int __cdecl set_cooperative_level_10004f80(void* ctx) {
    void* dd = at<void*>(ctx, 0x354);
    if (at(ctx, 0x1a0) != 0) {
        HRESULT hr = g_last_result() = vcall(dd, 0x50, at<uint32_t>(ctx, 0x370), 0x11u);
        if (hr < 0) return report_failure(0x10027418, hr);  // "SetCooperativeLevel to fullscreen failed..."
    } else {
        HRESULT hr = g_last_result() = vcall(dd, 0x50, at<uint32_t>(ctx, 0x370), 8u);
        if (hr < 0) return report_failure(0x100273c8, hr);  // "SetCooperativeLevel to normal failed..."
    }
    return 1;
}
D3D_HOOK(0x10004f80, set_cooperative_level_10004f80, "8b 44 24 04 8b 88 a0 01 00 00");

// IDirectDraw7::GetDisplayMode (Vtable +0x30) in eine DDSURFACEDESC2 (0x7c Byte); Höhe (+8) nach +0x378,
// Breite (+0xc) nach +0x374, Farbtiefe (+0x54, dwRGBBitCount) nach +0x37c.
// FUNCTION: D3D 0x10004860
int __cdecl query_current_display_mode_10004860(void* ctx) {
    uint32_t desc[0x1f] = {};
    desc[0] = 0x7c;
    HRESULT hr = g_last_result() = vcall(at<void*>(ctx, 0x354), 0x30, desc);
    if (hr < 0) return report_failure(0x100270e0, hr);  // "Getting the current display mode failed..."
    at<uint32_t>(ctx, 0x378) = desc[2];
    at<uint32_t>(ctx, 0x374) = desc[3];
    at<uint32_t>(ctx, 0x37c) = desc[0x15];
    return 1;
}
D3D_HOOK(0x10004860, query_current_display_mode_10004860, "83 ec 7c 56 8b b4 24 84 00 00 00");

// Altes Gerät (+0x35c) freigeben, dann IDirect3D7::CreateDevice (Vtable +0x10) mit der Geräte-GUID des gewählten
// Geräts (+0x394, +0xf8) auf der Oberfläche +0x368 nach +0x35c. Bei Fehler zusätzlich eine MessageBox.
// FUNCTION: D3D 0x10005610
int __cdecl create_d3d_device_10005610(void* ctx) {
    if (void* old = at<void*>(ctx, 0x35c)) {
        vcall<ULONG>(old, 0x8);
        at<void*>(ctx, 0x35c) = nullptr;
    }
    HRESULT hr = g_last_result() = vcall(at<void*>(ctx, 0x358), 0x10, at<uint8_t*>(ctx, 0x394) + 0xf8,
                                         at<void*>(ctx, 0x368), &at<void*>(ctx, 0x35c));
    if (hr < 0) {
        report_failure(0x10027b18, hr);  // "Create D3D device failed (%s)..."
        // "Please set your desktop to 16 or ...", "Problem creating Direct3D device"
        MessageBoxA(at<HWND>(ctx, 0x370), str(0x10027acc), str(0x10027af4), 0);
        return 0;
    }
    return 1;
}
D3D_HOOK(0x10005610, create_d3d_device_10005610, "56 8b 74 24 08 57 8b 86 5c 03 00 00");

// Treiber mit der GUID +0x190 in der Treiberliste +0x380 suchen (0, wenn keiner), DirectDrawCreateEx mit dieser
// GUID (NULL, wenn sie der GUID bei 0x10026ef0 gleicht) und der IID bei 0x100232c8 nach +0x354. Bei Erfolg
// GetCaps (Vtable +0x2c) nach +0x1d8 (dwSize 0x17c) und der Treibereintrag nach +0x384, sonst +0x384 = 0.
// FUNCTION: D3D 0x10004790
int __cdecl create_ddraw_for_driver_10004790(void* ctx) {
    uint32_t* driver = at<uint32_t*>(ctx, 0x380);
    while (driver && std::memcmp(&at<uint8_t>(ctx, 0x190), &driver[1], 16) != 0) {
        driver = reinterpret_cast<uint32_t*>(driver[0]);
    }
    if (!driver) return 0;
    const GUID* id = reinterpret_cast<const GUID*>(&driver[1]);
    if (std::memcmp(id, guid(0x10026ef0), 16) == 0) id = nullptr;
    HRESULT hr = g_last_result() = DirectDrawCreateEx()(id, &at<void*>(ctx, 0x354), guid(0x100232c8), nullptr);
    if (hr != 0) {
        report_failure(0x10027098, hr);  // "Unable to obtain a IDirectDraw7 interface..."
        at<uint32_t>(ctx, 0x384) = 0;
        return 0;
    }
    void* dd = at<void*>(ctx, 0x354);
    at<uint32_t>(ctx, 0x1d8) = 0x17c;
    vcall(dd, 0x2c, &at<uint8_t>(ctx, 0x1d8), static_cast<void*>(nullptr));
    at<uint32_t*>(ctx, 0x384) = driver;
    return 1;
}
D3D_HOOK(0x10004790, create_ddraw_for_driver_10004790, "8b 54 24 04 53 55 56");

// Modusliste +0x388 nach den Render-Tiefen des gewählten Geräts (+0x394, Maske +0x80) filtern: 32/24/16 Bit nur
// mit Bit 0x100/0x200/0x400, verworfene Einträge ins Log und freigeben. +0x10 = 1, wenn die Tiefe zur Maske passt
// (bei Farbtiefe +0x1cc 16 bzw. 32 nur Bit 0x400 bzw. 0x100). Die Liste wird dabei umgedreht. Liest nur das fünfte
// Stapelargument (cdecl, plain RET). 0 ohne gewähltes Gerät, sonst 1.
// FUNCTION: D3D 0x100049c0
int __cdecl display_modes_filter_100049c0(int, int, int, int, void* ctx) {
    uint8_t* device = at<uint8_t*>(ctx, 0x394);
    if (!device) return 0;
    const uint32_t depths = at<uint32_t>(device, 0x80);
    uint32_t valid = depths;
    if (at(ctx, 0x1cc) == 0x10) {
        valid &= 0x400;
    } else if (at(ctx, 0x1cc) == 0x20) {
        valid &= 0x100;
    }
    uint32_t* kept = nullptr;
    uint32_t* mode = at<uint32_t*>(ctx, 0x388);
    while (mode) {
        at<uint32_t>(ctx, 0x388) = mode[0];
        const uint32_t bpp = mode[3];
        bool supported = false;
        if (bpp == 0x20 && (depths & 0x100)) supported = true;
        if (bpp == 0x18 && (depths & 0x200)) supported = true;
        if ((bpp == 0x10 && (depths & 0x400)) || supported) {
            mode[4] = 0;
            if (valid & bpp_to_ddbd_100043a0()(static_cast<int>(bpp))) mode[4] = 1;
            const char* label = mode[4] == 1 ? str(0x1002718c) : str(0x1002717c);  // "Valid" / "Invalid depth!"
            // "[D3D DRIVER]: Display mode[%s]: [..."
            debug_printf_10016040()(str(0x100271d8), label, mode[1], mode[2], mode[3]);
            mode[0] = reinterpret_cast<uint32_t>(kept);
            kept = mode;
        } else {
            debug_printf_10016040()(str(0x10027194), mode[1], mode[2], bpp);  // "[D3D DRIVER]: Display mode can't ..."
            mem_free_10016450()(mode);
        }
        mode = at<uint32_t*>(ctx, 0x388);
    }
    at<uint32_t*>(ctx, 0x388) = kept;
    return 1;
}
D3D_HOOK(0x100049c0, display_modes_filter_100049c0, "57 8b 7c 24 18 8b 87 94 03 00 00");

// Welle D4: Anlegen und Freigeben des Treibers (SPPD_Create, SPPD_Destroy, SPPD_Configure), Oberflächen und
// Einstellungen in der Registry.
namespace {

void*& g_display_context() {
    return d3d::global<void*>(0x100380ec);
}
int& g_surface_error_count_10038300() {
    return d3d::global<int>(0x10038300);
}
uint32_t& g_driver_heap_10038304() {
    return d3d::global<uint32_t>(0x10038304);
}

auto get_dx_version_10002b00() {
    return d3d::orig<void __cdecl(DWORD*, DWORD*)>(0x10002b00);
}
auto purge_textures_100032d0() {
    return d3d::orig<int __cdecl(void*)>(0x100032d0);
}
auto display_mode_select_10004b30() {
    return d3d::orig<int __cdecl(void*)>(0x10004b30);
}
auto update_client_area_10004e20() {
    return d3d::orig<int __cdecl(void*)>(0x10004e20);
}
auto list390_select_by_guid_10004f00() {
    return d3d::orig<int __cdecl(void*)>(0x10004f00);
}
auto set_display_mode_10005000() {
    return d3d::orig<int __cdecl(void*)>(0x10005000);
}
auto list398_select_10005480() {
    return d3d::orig<int __cdecl(void*)>(0x10005480);
}
auto set_default_render_states_100058d0() {
    return d3d::orig<int __cdecl(void*)>(0x100058d0);
}
auto texture_table_free_10011390() {
    return d3d::orig<int __cdecl(uint32_t)>(0x10011390);
}
auto texture_set_preload_100116c0() {
    return d3d::orig<uint32_t __cdecl(uint32_t)>(0x100116c0);
}
auto list_init_10015e50() {
    return d3d::orig<int __cdecl(uint32_t*)>(0x10015e50);
}
auto list_free_all_10015e70() {
    return d3d::orig<int __cdecl(uint32_t*)>(0x10015e70);
}
auto heap_create_10016460() {
    return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t, const char*)>(0x10016460);
}
auto heap_alloc_10016510() {
    return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t)>(0x10016510);
}
auto return_0x10_10016820() {
    return d3d::orig<int __cdecl()>(0x10016820);
}
auto heap_overhead_10016830() {
    return d3d::orig<int __cdecl()>(0x10016830);
}

constexpr HRESULT kSurfaceLost = static_cast<HRESULT>(0x887601c2);       // DDERR_SURFACELOST
constexpr HRESULT kOutOfMemory = static_cast<HRESULT>(0x8007000e);       // E_OUTOFMEMORY
constexpr HRESULT kOutOfVideoMemory = static_cast<HRESULT>(0x8876017c);  // DDERR_OUTOFVIDEOMEMORY
constexpr HRESULT kWasStillDrawing = static_cast<HRESULT>(0x8876021c);   // DDERR_WASSTILLDRAWING
constexpr HRESULT kBltStatusBusy = static_cast<HRESULT>(0x887601ae);

// Display-Kontext des Anzeigeobjekts: [[obj + 0x74] + 8].
uint8_t* display_of(void* obj) {
    return at<uint8_t*>(at<void*>(obj, 0x74), 8);
}

// COM-Zeiger im Feld offset freigeben (Release, Vtable +8) und das Feld auf 0.
void release_field(void* obj, int offset) {
    if (void* p = at<void*>(obj, offset)) {
        vcall<ULONG>(p, 0x8);
        at<void*>(obj, offset) = nullptr;
    }
}

// Fehler beim Anlegen einer Oberfläche: bei E_OUTOFMEMORY und DDERR_OUTOFVIDEOMEMORY nur der Speichertext, sonst
// der Fehlertext mit dem Text zum Code. Immer 0.
int create_surface_failure(HRESULT hr, uint32_t message, uint32_t out_of_memory) {
    if (hr == kOutOfMemory || hr == kOutOfVideoMemory) {
        driver_log_error_10002ac0()(str(out_of_memory));
        return 0;
    }
    return report_failure(message, hr);
}

// Fehler in 0x10004430: Zähler 0x10038300 hochzählen, der alte Stand und der Text zum Code in die Meldung. 0.
int surface_failure(uint32_t message, HRESULT hr) {
    const int n = g_surface_error_count_10038300()++;
    const char* text = dx_error_string_10002250()(hr);
    driver_log_error_10002ac0()(str(message), n, text);
    return 0;
}

// Ruft fn mit der GUID +0x180 (vier Dwords, als Wert auf dem Stapel) und ctx, wie 0x100049c0 und 0x10004940
// aufgerufen werden.
int call_with_device_guid(int(__cdecl* fn)(int, int, int, int, void*), void* ctx) {
    const int* g = &at<int>(ctx, 0x180);
    return fn(g[0], g[1], g[2], g[3], ctx);
}

}  // namespace

// Vorder- (+0x364) und Rückpuffer (+0x368) schwarz füllen: verlorene Oberfläche wiederherstellen (IsLost +0x60,
// Restore +0x6c), GetSurfaceDesc (+0x58) in eine DDSURFACEDESC2 und Blt (+0x14) mit DDBLT_COLORFILL | DDBLT_WAIT über
// Breite x Höhe. Fehler zählen 0x10038300 hoch und geben 0, sonst 1. Aufrufer: 0x10004110, 0x10005040.
// FUNCTION: D3D 0x10004430
int __cdecl clear_surfaces_10004430(void* ctx) {
    uint32_t desc[0x1f] = {};
    desc[0] = 0x7c;
    const int fields[2] = {0x364, 0x368};
    const uint32_t desc_failed[2] = {0x10026fd0,
                                     0x10026f50};  // "[%d] Failure getting the surface ...", "... while ..."
    for (int k = 0; k < 2; ++k) {
        const int field = fields[k];
        if (!at<void*>(ctx, field)) continue;
        if (vcall(at<void*>(ctx, field), 0x60) == kSurfaceLost) vcall(at<void*>(ctx, field), 0x6c);
        HRESULT hr = g_last_result() = vcall(at<void*>(ctx, field), 0x58, desc);
        if (hr < 0) return surface_failure(desc_failed[k], hr);
        uint32_t fx[0x19] = {};  // DDBLTFX, Füllfarbe 0
        fx[0] = 0x64;
        RECT rect;
        SetRect(&rect, 0, 0, static_cast<int>(desc[3]), static_cast<int>(desc[2]));
        hr = g_last_result() = vcall(at<void*>(ctx, field), 0x14, &rect, static_cast<void*>(nullptr),
                                     static_cast<void*>(nullptr), 0x1000400u, fx);
        if (hr < 0) return surface_failure(0x10026f00, hr);  // "[%d] Clearing the front buffer f..."
    }
    return 1;
}
D3D_HOOK(0x10004430, clear_surfaces_10004430, "81 ec f0 00 00 00 53 56");

// ---- ABWEICHUNG (#3248): Menü ohne Strecken. Verlangt das Spiel im Vollbild einen kleineren Modus mit
// anderem Seitenverhältnis als der Desktop (das Front End stellt fest 640x480 ein, SPPD_Modify), bleibt der Bildschirm
// in der Desktop-Auflösung: set_display_mode_10005000 setzt sie, create_surfaces_10005040 legt wie im Fenster einen
// Vorderpuffer ohne Flip-Kette und einen Rückpuffer in Spielgröße an, present_10004110 kopiert ihn per Blt mittig mit
// schwarzem Rand (d3d::letterbox). Der Mausfix (src/re/game/input.cpp) holt das Rechteck über den Export
// restta_letterbox. STTA_D3D_OFF schaltet mit den Nachbauten auch das ab (Original: Monitor streckt).

namespace {
bool g_box_active = false;
d3d::Box g_box{};

// Wie display_mode_find_100066c0, aber in der Modusliste +0x388 von ctx: Der globale Display-Kontext 0x100380ec ist
// beim ersten Setzen des Modus noch 0 (Absturz auf dem XP-Testrechner, 30.11.).
bool mode_listed(void* ctx, uint32_t width, uint32_t height, uint32_t bpp) {
    for (uint32_t* mode = at<uint32_t*>(ctx, 0x388); mode; mode = reinterpret_cast<uint32_t*>(mode[0])) {
        if (mode[1] == width && mode[2] == height && mode[3] == bpp) return true;
    }
    return false;
}

// DirectDraw-Wrapper im Spielordner (dgVoodoo2, vom Setup ab Windows 7 mitgeliefert,
// docs/archiv/installer-hook-nachbau.md)? Dann skaliert der Wrapper das Bild selbst (ScalingMode stretched_ar). Der
// eigene Rand käme dazu: dgVoodoo sähe einen Modus in Desktop-Größe und stauchte das schon gerahmte Bild noch einmal
// (Build-Rechner, 3.12.2026, Launcher mit "Full screen").
bool ddraw_wrapper() {
    static int wrapper = -1;
    if (wrapper < 0) {
        char ddraw[MAX_PATH] = {}, game[MAX_PATH] = {};
        HMODULE m = GetModuleHandleA("ddraw.dll");
        wrapper = 0;
        if (m && GetModuleFileNameA(m, ddraw, MAX_PATH) && GetModuleFileNameA(nullptr, game, MAX_PATH)) {
            char* a = strrchr(ddraw, '\\');
            char* b = strrchr(game, '\\');
            if (a && b) {
                *a = *b = 0;
                wrapper = _stricmp(ddraw, game) == 0;
            }
        }
    }
    return wrapper == 1;
}

// Desktop-Auflösung aus der Registry (nicht der gerade gesetzte Modus), einmal gelesen.
bool desktop_size(int* w, int* h) {
    static int dw = -1, dh = 0;
    if (dw < 0) {
        DEVMODEA dm{};
        dm.dmSize = sizeof dm;
        dw = EnumDisplaySettingsA(nullptr, ENUM_REGISTRY_SETTINGS, &dm) ? static_cast<int>(dm.dmPelsWidth) : 0;
        dh = dw ? static_cast<int>(dm.dmPelsHeight) : 0;
    }
    *w = dw;
    *h = dh;
    return dw > 0 && dh > 0;
}
}  // namespace

bool d3d::letterbox_screen(void* ctx, int* screen_w, int* screen_h) {
    const int w = at(ctx, 0x1c4), h = at(ctx, 0x1c8);
    int dw = 0, dh = 0;
    desktop_size(&dw, &dh);
    const char* why = nullptr;
    if (at(ctx, 0x1a0) != 1)
        why = "kein Vollbild";
    else if (ddraw_wrapper())
        why = "DirectDraw-Wrapper im Spielordner skaliert selbst";
    else if (dw <= 0 || w <= 0 || h <= 0 || w > dw || h > dh)
        why = "Modus nicht kleiner als der Desktop";
    else if (static_cast<long long>(w) * dh == static_cast<long long>(h) * dw)
        why = "gleiches Seitenverhältnis";
    else if (!mode_listed(ctx, static_cast<uint32_t>(dw), static_cast<uint32_t>(dh), at<uint32_t>(ctx, 0x1cc)))
        why = "Desktop-Auflösung in dieser Farbtiefe nicht in der Modusliste";  // dann wie im Original strecken
    static int last = -1;                                                       // Entscheidung nur bei Wechsel ins Log
    const int key = why ? 0 : 1;
    if (key != last) {
        d3d::log("Menü mit Rand: %s (Modus %dx%d, Desktop %dx%d)\n", why ? why : "an", w, h, dw, dh);
        last = key;
    }
    if (why) return false;
    *screen_w = dw;
    *screen_h = dh;
    return true;
}

// ---- ABWEICHUNG (#3311, #3312, #3314, 05.12.2026): Fenster und randlos. Im Fenstermodus (+0x1a0 == 0) legt
// das erste driver_create das Fenster einmal an: Fenster mit Rahmen und Client exakt in der Launcher-Auflösung (passend
// in die Arbeitsfläche des Monitors, sonst mit gleichem Seitenverhältnis kleiner) oder randlos über den ganzen Monitor
// (HKCU\Software\re-stta DisplayMode = 1). Danach bleibt die Größe beim Spieler: Moduswechsel (Menü 640x480, Einsatz)
// fassen das Fenster nicht mehr an, das Fenster ist frei skalierbar. present_10004110 passt das Bild per d3d::fit
// (Seitenverhältnis, ganzzahlig nach der 10-%-Regel) mittig in den Client ein und füllt den Rest schwarz. Der Mausfix
// holt das Bildrechteck über restta_view.
namespace {
bool g_window_done = false;      // Fenster einmal angelegt
bool g_view_active = false;      // present zeigt im Fenster mit fit, g_view gilt
int g_super = 1;                 // Überabtastfaktor des Rückpuffers (#4022), gesetzt in create_surfaces
int g_back_w = 0, g_back_h = 0;  // Größe des Rückpuffers im Fenster (restta_set_mode darf sie nicht überschreiten)
d3d::Box g_view{};               // Bildrechteck im Client

DWORD own_setting(const char* name, DWORD fallback) {
    DWORD v = fallback, size = sizeof v;
    HKEY k;
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\re-stta", 0, KEY_READ, &k) == ERROR_SUCCESS) {
        if (RegQueryValueExA(k, name, nullptr, nullptr, reinterpret_cast<BYTE*>(&v), &size) != ERROR_SUCCESS)
            v = fallback;
        RegCloseKey(k);
    }
    return v;
}

}  // namespace

int d3d::super_factor() {
    return g_super;
}

namespace {
// Größe einer Fläche (Rückpuffer, Z-Puffer) im Fenster: Spielmodus mal Überabtastfaktor, bei Überabtastung mindestens
// die Client-Größe, damit ein Wechsel des Faktors im Einsatz (restta_set_mode) keine neue Fläche braucht (#4022).
uint32_t surface_size(void* ctx, int mode_field, int client_field) {
    const uint32_t s = at<uint32_t>(ctx, mode_field) * static_cast<uint32_t>(g_super);
    return g_super > 1 ? std::max(s, at<uint32_t>(ctx, client_field)) : s;
}
}  // namespace

// ABWEICHUNG (#4022): Im Fenster kommen zur Modusliste die Modi Fenster / 2 bis 4 (aus WindowWidth/WindowHeight des
// Launchers, ab 640x480) in 16 und 32 Bit. Das Spiel rendert dann in dieser Größe, create_surfaces legt den
// Rückpuffer mal Faktor an.
void d3d::add_scaled_modes(void* ctx) {
    if (at(ctx, 0x1a0) != 0) return;
    const int ww = static_cast<int>(own_setting("WindowWidth", 0)),
              wh = static_cast<int>(own_setting("WindowHeight", 0));
    if (ww <= 0 || wh <= 0 || ww > 16384 || wh > 16384) return;
    for (int k = 2; k <= 4; ++k) {
        const uint32_t w = static_cast<uint32_t>(ww / k), h = static_cast<uint32_t>(wh / k);
        if (w < 640 || h < 480) break;
        for (const uint32_t bpp : {16u, 32u}) {
            if (mode_listed(ctx, w, h, bpp)) continue;
            auto* node = static_cast<uint32_t*>(mem_alloc_10016440()(0x14));
            if (!node) return;
            node[1] = w;
            node[2] = h;
            node[3] = bpp;
            node[4] = 0;
            // Die Kette ist absteigend nach (Tiefe, Breite, Höhe) sortiert (Aufzählung vorn eingehängt, der Filter
            // dreht sie um): sortiert einfügen, damit der Eintrag in der Optionsliste an seiner Stelle steht, nicht am
            // Ende.
            const auto key = [](uint32_t b, uint32_t x, uint32_t y) {
                return (static_cast<uint64_t>(b) << 40) | (static_cast<uint64_t>(x) << 20) | y;
            };
            uint32_t** link = &at<uint32_t*>(ctx, 0x388);
            while (*link && key((*link)[3], (*link)[1], (*link)[2]) > key(bpp, w, h))
                link = reinterpret_cast<uint32_t**>(*link);
            node[0] = reinterpret_cast<uint32_t>(*link);
            *link = node;
            d3d::log("Fenstermodus %ux%u (%u Bit) ergänzt (Fenster / %d)\n", w, h, bpp, k);
        }
    }
}

namespace {
void window_first_setup(HWND hwnd, int w, int h) {
    if (g_window_done || !hwnd) return;
    g_window_done = true;
    const MONITORINFO mi = re::display::monitor_of(hwnd);
    const bool borderless = own_setting("DisplayMode", 0) == 1 && !d3d::background_mode();
    if (borderless) {
        re::display::set_borderless(hwnd, mi.rcMonitor);
        const RECT& m = mi.rcMonitor;
        d3d::log("Fenster: randlos %ldx%ld\n", m.right - m.left, m.bottom - m.top);
        return;
    }
    // #3313: Fenstergröße aus dem Launcher (WindowWidth/WindowHeight), das Spiel rendert in w x h = Fenster / UI-Faktor
    // und present skaliert ganzzahlig hoch. Ohne die Werte (älterer Launcher) ist das Fenster so groß wie der Modus.
    const DWORD ww = own_setting("WindowWidth", 0), wh = own_setting("WindowHeight", 0);
    if (ww >= static_cast<DWORD>(w) && wh >= static_cast<DWORD>(h) && ww <= 16384 && wh <= 16384) {
        w = static_cast<int>(ww);
        h = static_cast<int>(wh);
    }
    const SIZE c = re::display::set_windowed(hwnd, w, h, mi.rcWork);
    d3d::log("Fenster: Client %ldx%ld (gewählt %dx%d)\n", c.cx, c.cy, w, h);
}
}  // namespace

// Unscharfe Ränder (#3321, Vorgabe 05.12.2026, schwarz mit HKCU\Software\re-stta Borders = 1): Rückpuffer
// per Blt auf 160x120 (Systemspeicher), auf der CPU auf 32x24 mitteln und bilinear auf ein Achtel der Client-Größe,
// abgedunkelt (d3d::blur, border_blur.h); present streckt daraus die Randflächen. DirectDraw filtert beim Strecken
// nicht, die Stufen von 8 Pixeln fallen auf dem weichen Bild nicht auf.
namespace {
struct BlurSurfaces {
    void* ddraw = nullptr;
    void* low = nullptr;  // 160x120
    void* big = nullptr;  // Client / 8
    int big_w = 0, big_h = 0;
    bool failed = false;
};
BlurSurfaces g_blur;

void* create_sysmem_surface(void* ddraw, int w, int h) {
    uint32_t desc[0x1f] = {};  // DDSURFACEDESC2, Format wie der Bildschirm
    desc[0] = 0x7c;
    desc[1] = 7;  // DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH
    desc[2] = static_cast<uint32_t>(h);
    desc[3] = static_cast<uint32_t>(w);
    desc[0x1a] = 0x840;  // DDSCAPS_OFFSCREENPLAIN | DDSCAPS_SYSTEMMEMORY
    void* s = nullptr;
    return vcall(ddraw, 0x18, desc, &s, static_cast<void*>(nullptr)) < 0 ? nullptr : s;
}

// Füllt g_blur.big aus dem Rückpuffer back (Ausschnitt src); true, wenn die Fläche bereit ist.
bool blur_update(void* ctx, void* back, const RECT& src, int cw, int ch) {
    void* dd = at<void*>(ctx, 0x354);
    // ponytail: Nach einem Moduswechsel gehören die alten Flächen zur freigegebenen DirectDraw und werden nur
    // vergessen (zwei kleine Flächen je Wechsel); sauber wäre ein Freigeben in driver_destroy.
    if (g_blur.ddraw != dd) g_blur = BlurSurfaces{dd};
    if (g_blur.failed) return false;
    const int bw = (cw + 7) / 8, bh = (ch + 7) / 8;
    if (!g_blur.low) g_blur.low = create_sysmem_surface(dd, 160, 120);
    if (g_blur.big && (g_blur.big_w != bw || g_blur.big_h != bh)) {
        vcall<ULONG>(g_blur.big, 0x8);
        g_blur.big = nullptr;
    }
    // Nur jedes vierte Bild neu rechnen (Messung 05.12.2026: rund 3 ms je Neuberechnung bei 2560x1440 unter
    // dgVoodoo, das Zurücklesen vom Grafikchip kostet); dazwischen streckt present die vorige Fläche.
    static int frame = 0;
    if (g_blur.low && g_blur.big && ++frame % 4 != 0) return true;
    if (!g_blur.big) {
        g_blur.big = create_sysmem_surface(dd, bw, bh);
        g_blur.big_w = bw;
        g_blur.big_h = bh;
    }
    if (!g_blur.low || !g_blur.big) {
        g_blur.failed = true;
        d3d::log("Ränder: Flächen nicht angelegt, schwarz\n");
        return false;
    }
    RECT small_rect;
    SetRect(&small_rect, 0, 0, 160, 120);
    if (vcall(g_blur.low, 0x14, &small_rect, back, &src, 0x1000000u, static_cast<void*>(nullptr)) < 0) return false;
    uint32_t d[0x1f] = {};
    d[0] = 0x7c;
    if (vcall(g_blur.low, 0x64, static_cast<void*>(nullptr), d, 0x11u, static_cast<void*>(nullptr)) < 0) return false;
    if (d[0x15] != 16 && d[0x15] != 32) {  // nur RGB mit 16 oder 32 Bit
        vcall(g_blur.low, 0x80, static_cast<void*>(nullptr));
        g_blur.failed = true;
        d3d::log("Ränder: %u Bit je Pixel, schwarz\n", d[0x15]);
        return false;
    }
    const d3d::blur::Format f(d[0x16], d[0x17], d[0x18], static_cast<int>(d[0x15]));
    static d3d::blur::Grid grid;
    d3d::blur::downsample(reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(d[9])), 160, 120,
                          static_cast<int>(d[4]), f, grid);
    vcall(g_blur.low, 0x80, static_cast<void*>(nullptr));
    uint32_t e[0x1f] = {};
    e[0] = 0x7c;
    if (vcall(g_blur.big, 0x64, static_cast<void*>(nullptr), e, 0x21u, static_cast<void*>(nullptr)) < 0) return false;
    d3d::blur::upsample_dark(grid, reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(e[9])), bw, bh,
                             static_cast<int>(e[4]), f);
    vcall(g_blur.big, 0x80, static_cast<void*>(nullptr));
    return true;
}
}  // namespace

// Bildrechteck im Client, solange present im Fenster oder randlos einpasst: 1 und *r, sonst 0.
extern "C" __declspec(dllexport) int __cdecl restta_view(RECT* r) {
    if (!g_view_active || !r) return 0;
    SetRect(r, g_view.x, g_view.y, g_view.x + g_view.w, g_view.y + g_view.h);
    return 1;
}

int __cdecl prefs_save_100059d0(void* ctx);

// Spielmodus im laufenden Einsatz auf w x h setzen (UI-Skalierung wechseln, #4022), ohne Treiber, Flächen und Texturen
// neu anzulegen (SPPD_Modify wirft alle Texturen weg, das Bild bleibt danach weiß): Modus im Kontext und in der
// Registry (wie SPPD_Modify), Fließkommagrößen des Anzeigeobjekts obj, Überabtastfaktor. Nur im Fenster mit
// Überabtastung. 1 bei Erfolg.
extern "C" __declspec(dllexport) int __cdecl restta_set_mode(void* obj, int w, int h) {
    uint8_t* ctx = display_of(obj);
    if (!ctx || at(ctx, 0x1a0) != 0 || g_box_active || w < 1 || h < 1) return 0;
    const int f = d3d::super_factor_for(at(ctx, 0x3a4), at(ctx, 0x3a8), w, h);
    if (f < 1 || w * f > g_back_w || h * f > g_back_h) return 0;
    at<uint32_t>(ctx, 0x1c4) = w;
    at<uint32_t>(ctx, 0x1c8) = h;
    at<uint32_t>(ctx, 0x3ac) = w;
    at<uint32_t>(ctx, 0x3b0) = h;
    prefs_save_100059d0(ctx);
    at<float>(obj, 0x10) = static_cast<float>(w);
    at<float>(obj, 0x14) = static_cast<float>(h);
    at<float>(obj, 0x18) = 1.0f / static_cast<float>(w);
    at<float>(obj, 0x1c) = 1.0f / static_cast<float>(h);
    g_super = f;
    d3d::log("Spielmodus im Einsatz: %dx%d, Faktor %d\n", w, h, f);
    return 1;
}

// Rechteck des Spielbilds auf dem Bildschirm, solange das Menü mit Rand läuft: 1 und *r, sonst 0.
extern "C" __declspec(dllexport) int __cdecl restta_letterbox(RECT* r) {
    if (!g_box_active || !r) return 0;
    SetRect(r, g_box.x, g_box.y, g_box.x + g_box.w, g_box.y + g_box.h);
    return 1;
}

// Bild zeigen: im Vollbild (+0x1a0) Flip (+0x2c) des Vorderpuffers +0x364 mit dem Rückpuffer +0x368 und DDFLIP_WAIT,
// im Fenster Blt (+0x14) des Rückpuffers (Größe aus dem Modus +0x38c: +4, +8) in die Client-Fläche des Fensters +0x370
// in Bildschirmkoordinaten, dann warten, solange GetBltStatus (+0x34) WASSTILLDRAWING oder 0x887601ae liefert.
// Bei DDERR_SURFACELOST beide wiederherstellen (+0x6c), leeren (0x10004430) und 1. Sonst 1 bei Erfolg, 0 ohne
// Gerät (+0x1ac) oder bei Fehler.
// FUNCTION: D3D 0x10004110
int __cdecl present_10004110(void* ctx) {
    if (at(ctx, 0x1ac) == 0) return 0;
    HRESULT hr;
    g_view_active = false;                   // nur der Fensterzweig setzt es (ABWEICHUNG #3311)
    d3d::frame_dump(at<void*>(ctx, 0x368));  // ABWEICHUNG nur im Testmodus (#3581): Bild aus dem Rückpuffer
    if (g_box_active) {
        RECT src;
        SetRect(&src, 0, 0, at(ctx, 0x3ac), at(ctx, 0x3b0));
        RECT dst;
        SetRect(&dst, g_box.x, g_box.y, g_box.x + g_box.w, g_box.y + g_box.h);
        g_last_result() = vcall(at<void*>(ctx, 0x364), 0x14, &dst, at<void*>(ctx, 0x368), &src, 0x1000000u,
                                static_cast<void*>(nullptr));  // DDBLT_WAIT
        hr = g_last_result();
    } else if (at(ctx, 0x1a0) != 0) {
        hr = g_last_result() = vcall(at<void*>(ctx, 0x364), 0x2c, at<void*>(ctx, 0x368), 8u);
    } else {
        RECT src;  // Größe aus dem Kontext (+0x1c4/+0x1c8), nicht aus dem Moduseintrag +0x38c: restta_set_mode (#4022)
        SetRect(&src, 0, 0, at(ctx, 0x1c4) * g_super,
                at(ctx, 0x1c8) * g_super);  // Rückpuffer mal Überabtastfaktor (#4022)
        RECT client;
        GetClientRect(at<HWND>(ctx, 0x370), &client);
        POINT origin;
        origin.y = 0;
        origin.x = 0;
        ClientToScreen(at<HWND>(ctx, 0x370), &origin);
        // ABWEICHUNG (#3311, #3312): statt auf den ganzen Client strecken mit d3d::fit einpassen, Rest schwarz.
        g_view = d3d::fit(client.right, client.bottom, src.right, src.bottom);
        g_view_active = true;
        static int last_key = 0;  // Änderung ins Log
        if (const int key = client.right * 7919 + client.bottom * 31 + src.right; key != last_key) {
            last_key = key;
            d3d::log("Fenster: Bild %ldx%ld in Client %ldx%ld bei %d,%d als %dx%d\n", src.right, src.bottom,
                     client.right, client.bottom, g_view.x, g_view.y, g_view.w, g_view.h);
        }
        RECT dst;
        SetRect(&dst, g_view.x, g_view.y, g_view.x + g_view.w, g_view.y + g_view.h);
        uint32_t fx[0x19] = {};  // DDBLTFX, Füllfarbe 0
        fx[0] = 0x64;
        d3d::Rect bars[4];
        d3d::bars(client.right, client.bottom, g_view, bars);  // dieselbe Rechnung wie in tests/tests.cpp
        static const bool black = own_setting("Borders", 0) == 1;
        bool any_bar = false;
        for (const d3d::Rect& b : bars) any_bar = any_bar || !b.empty();
        LARGE_INTEGER t0, t1;
        QueryPerformanceCounter(&t0);
        const bool blurred =
            any_bar && !black && blur_update(ctx, at<void*>(ctx, 0x368), src, client.right, client.bottom);
        static bool timed = false;
        if (blurred && !timed) {  // Kosten der Ränder: einmal das Mittel über die ersten 300 Bilder ins Log
            static long long sum = 0;
            static int n = 0;
            QueryPerformanceCounter(&t1);
            sum += t1.QuadPart - t0.QuadPart;
            if (++n == 300) {
                timed = true;
                LARGE_INTEGER freq;
                QueryPerformanceFrequency(&freq);
                d3d::log("Ränder: unscharf, im Mittel %.2f ms je Bild\n", 1000.0 * sum / n / freq.QuadPart);
                sum = 0;
                n = 0;
            }
        }
        for (const d3d::Rect& b : bars) {
            if (b.empty()) continue;
            RECT bar{b.left, b.top, b.right, b.bottom};
            RECT from;  // derselbe Ausschnitt in der Achtel-Fläche
            SetRect(&from, bar.left / 8, bar.top / 8, (bar.right + 7) / 8, (bar.bottom + 7) / 8);
            OffsetRect(&bar, origin.x, origin.y);
            if (blurred)
                vcall(at<void*>(ctx, 0x364), 0x14, &bar, g_blur.big, &from, 0x1000000u, static_cast<void*>(nullptr));
            else
                vcall(at<void*>(ctx, 0x364), 0x14, &bar, static_cast<void*>(nullptr), static_cast<void*>(nullptr),
                      0x1000400u, fx);  // DDBLT_COLORFILL | DDBLT_WAIT
        }
        OffsetRect(&dst, origin.x, origin.y);
        g_last_result() = vcall(at<void*>(ctx, 0x364), 0x14, &dst, at<void*>(ctx, 0x368), &src, 0x1000000u,
                                static_cast<void*>(nullptr));
        for (;;) {
            const HRESULT status = vcall(at<void*>(ctx, 0x364), 0x34, 2u);
            if (status != kWasStillDrawing && status != kBltStatusBusy) break;
            Sleep(1);
        }
        hr = g_last_result();
    }
    if (hr == kSurfaceLost) {
        vcall(at<void*>(ctx, 0x364), 0x6c);
        vcall(at<void*>(ctx, 0x368), 0x6c);
        clear_surfaces_10004430(ctx);
        return 1;
    }
    return hr >= 0 ? 1 : 0;
}
D3D_HOOK(0x10004110, present_10004110, "83 ec 28 56 8b 74 24 30");

// Oberflächen neu anlegen: Clipper +0x360, Rückpuffer +0x368 und Vorderpuffer +0x364 freigeben, Größe +0x1c4/+0x1c8
// nach +0x3ac/+0x3b0. Vollbild (+0x1a0 == 1): Primary mit Flip-Kette und einem Rückpuffer (Caps 0x2218), Rückpuffer
// über GetAttachedSurface (Caps DDSCAPS_BACKBUFFER). Fenster: Primary (Caps 0x200), Rückpuffer als Offscreen-Fläche
// Breite x Höhe (Caps 0x2040), Clipper (CreateClipper +0x10) am Fenster +0x370 (SetHWnd +0x20) und am Vorderpuffer
// (SetClipper +0x70). Danach leeren (0x10004430). 0 bei Fehler, sonst 1.
// FUNCTION: D3D 0x10005040
int __cdecl create_surfaces_10005040(void* ctx) {
    release_field(ctx, 0x360);
    release_field(ctx, 0x368);
    release_field(ctx, 0x364);
    const uint32_t width = at<uint32_t>(ctx, 0x1c4);
    const uint32_t height = at<uint32_t>(ctx, 0x1c8);
    at<uint32_t>(ctx, 0x3ac) = width;
    at<uint32_t>(ctx, 0x3b0) = height;
    void** front = &at<void*>(ctx, 0x364);
    uint32_t desc[0x1f] = {};  // DDSURFACEDESC2
    HRESULT hr;
    int screen_w = 0, screen_h = 0;
    g_box_active = d3d::letterbox_screen(ctx, &screen_w, &screen_h);
    // ABWEICHUNG (#4022): im Fenster den Rückpuffer so groß wie der Client (ganzzahlig mal Modus), nicht in Modusgröße
    // Das Front End (Modus 640x480) zeichnet an der Projektion vorbei, dort bleibt es bei Faktor 1 (fit streckt)
    // HKCU\Software\re-stta Supersample = 0 schaltet die Überabtastung ab (Rückpuffer in Modusgröße, wie vor #4022).
    static const bool supersample = own_setting("Supersample", 1) != 0;
    g_super =
        (supersample && !g_box_active && at(ctx, 0x1a0) == 0 && !(width == 640 && height == 480))
            ? d3d::super_factor_for(at(ctx, 0x3a4), at(ctx, 0x3a8), static_cast<int>(width), static_cast<int>(height))
            : 1;
    if (g_super > 1)
        d3d::log("Überabtastung: Modus %ux%u, Rückpuffer %ux%u (mal %d)\n", width, height, width * g_super,
                 height * g_super, g_super);
    if (g_box_active) {
        // Menü mit Rand (ABWEICHUNG oben): Vorderpuffer ohne Flip-Kette, Rückpuffer Spielgröße mit 3D-Gerät.
        g_box = d3d::letterbox(screen_w, screen_h, static_cast<int>(width), static_cast<int>(height));
        desc[0] = 0x7c;
        desc[1] = 1;         // DDSD_CAPS
        desc[0x1a] = 0x200;  // DDSCAPS_PRIMARYSURFACE
        hr = g_last_result() = vcall(at<void*>(ctx, 0x354), 0x18, desc, front, static_cast<void*>(nullptr));
        if (hr < 0) return create_surface_failure(hr, 0x10027764, 0x1002768c);
        desc[2] = height;
        desc[3] = width;
        desc[1] = 7;          // DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH
        desc[0x1a] = 0x2040;  // DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE
        hr = g_last_result() =
            vcall(at<void*>(ctx, 0x354), 0x18, desc, &at<void*>(ctx, 0x368), static_cast<void*>(nullptr));
        if (hr < 0) return create_surface_failure(hr, 0x10027634, 0x10027550);
    } else if (at(ctx, 0x1a0) == 1) {
        desc[0] = 0x7c;
        desc[1] = 0x21;  // DDSD_CAPS | DDSD_BACKBUFFERCOUNT
        desc[0x1a] = 0x2218;
        desc[5] = 1;
        desc[3] = width;
        desc[2] = height;
        hr = g_last_result() = vcall(at<void*>(ctx, 0x354), 0x18, desc, front, static_cast<void*>(nullptr));
        // "CreateSurface for fullscreen fli...", "There was not enough video memor..."
        if (hr < 0) return create_surface_failure(hr, 0x10027898, 0x100277f0);
        uint32_t caps[4] = {4, 0, 0, 0};
        hr = g_last_result() = vcall(*front, 0x30, caps, &at<void*>(ctx, 0x368));
        if (hr < 0) return report_failure(0x100277bc, hr);  // "GetAttachedSurface failed to get..."
    } else {
        desc[0] = 0x7c;
        desc[1] = 1;  // DDSD_CAPS
        desc[0x1a] = 0x200;
        hr = g_last_result() = vcall(at<void*>(ctx, 0x354), 0x18, desc, front, static_cast<void*>(nullptr));
        // "CreateSurface for window front b...", "There was not enough video memor..."
        if (hr < 0) return create_surface_failure(hr, 0x10027764, 0x1002768c);
        desc[2] = surface_size(ctx, 0x1c8, 0x3a8);
        desc[3] = surface_size(ctx, 0x1c4, 0x3a4);
        g_back_w = static_cast<int>(desc[3]);
        g_back_h = static_cast<int>(desc[2]);
        desc[1] = 7;  // DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH
        desc[0x1a] = 0x2040;
        hr = g_last_result() =
            vcall(at<void*>(ctx, 0x354), 0x18, desc, &at<void*>(ctx, 0x368), static_cast<void*>(nullptr));
        // "CreateSurface for window back bu...", "There was not enough video memor..."
        if (hr < 0) return create_surface_failure(hr, 0x10027634, 0x10027550);
        void** clipper = &at<void*>(ctx, 0x360);
        hr = g_last_result() = vcall(at<void*>(ctx, 0x354), 0x10, 0u, clipper, static_cast<void*>(nullptr));
        if (hr < 0) return report_failure(0x10027510, hr);  // "CreateClipper failed (%s) in(man..."
        hr = g_last_result() = vcall(*clipper, 0x20, 0u, at<uint32_t>(ctx, 0x370));
        if (hr < 0) return report_failure(0x100274c0, hr);  // "Attaching clipper to window fail..."
        hr = g_last_result() = vcall(*front, 0x70, *clipper);
        if (hr < 0) return report_failure(0x1002746c, hr);  // "Attaching clipper to front buffe..."
    }
    clear_surfaces_10004430(ctx);
    return 1;
}
D3D_HOOK(0x10005040, create_surfaces_10005040, "81 ec 8c 00 00 00 53 55 56");

// Z-Puffer +0x36c freigeben und neu anlegen: 0 ohne gewähltes Gerät (+0x394); nur wenn das Gerät +0x114 und ein
// Z-Pufferformat (+0x39c) hat: Oberfläche Breite x Höhe mit Caps DDSCAPS_ZBUFFER | VIDEOMEMORY, Pixelformat
// DDPF_ZBUFFER mit Tiefe (+0x10) und Maske (+0x18) des Formats, dann AddAttachedSurface (+0xc) am Rückpuffer +0x368.
// 0 bei Fehler, sonst 1.
// FUNCTION: D3D 0x100054c0
int __cdecl create_zbuffer_100054c0(void* ctx) {
    release_field(ctx, 0x36c);
    uint8_t* device = at<uint8_t*>(ctx, 0x394);
    if (!device) return 0;
    uint8_t* format = at<uint8_t*>(ctx, 0x39c);
    if (at(device, 0x114) == 0 || !format) return 1;
    uint32_t desc[0x1f] = {};
    desc[2] = surface_size(ctx, 0x1c8, 0x3a8);  // wie der Rückpuffer (#4022)
    desc[3] = surface_size(ctx, 0x1c4, 0x3a4);
    desc[0] = 0x7c;
    desc[1] = 0x1007;  // DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT
    desc[0x1a] = 0x24000;
    desc[0x13] = 0x400;  // ddpfPixelFormat.dwFlags = DDPF_ZBUFFER
    desc[0x12] = 0x20;
    desc[0x15] = at<uint32_t>(format, 0x10);
    desc[0x17] = at<uint32_t>(format, 0x18);
    void** zbuffer = &at<void*>(ctx, 0x36c);
    HRESULT hr = g_last_result() = vcall(at<void*>(ctx, 0x354), 0x18, desc, zbuffer, static_cast<void*>(nullptr));
    // "CreateSurface for Z-buffer faile...", "There was not enough video memor..."
    if (hr < 0) return create_surface_failure(hr, 0x10027a7c, 0x1002799c);
    hr = g_last_result() = vcall(at<void*>(ctx, 0x368), 0xc, *zbuffer);
    if (hr < 0) return report_failure(0x10027948, hr);  // "AddAttachedBuffer failed for Z-B..."
    return 1;
}
D3D_HOOK(0x100054c0, create_zbuffer_100054c0, "83 ec 7c 53 56 8b b4 24 88 00 00 00");

// Einstellungen in die Registry: HKLM\software\BTS\SPPD\v1.00.000\Display\<SPPD_GUID>\Preferences, Dwords
// "Full Screen" (+0x1a0), "Width" (+0x1c4), "Height" (+0x1c8), 0x10027c48 (+0x1cc), 0x10027c40 (+0x1d4), "Z Depth"
// (+0x1d0), "Palette" (+0x1b0), "AutoMipMap" (+0x1a4), dazu die GUIDs +0x190 ("DirectDraw") und +0x180 ("D3D Driver")
// als Text (Länge = Zeichen samt Null aus StringFromGUID2). 1, wenn alles bis dahin klappt, sonst -1.
// FUNCTION: D3D 0x100059d0
namespace {
// ABWEICHUNG nur im Testmodus (STTA_RE_BACKGROUND): Die Einstellungen sind auch der Weg der Moduswechsel
// (SPPD_Modify speichert den Modus, driver_create liest ihn zurück). Im Testmodus bleiben sie im Speicher statt in
// der Registry, damit Testläufe die Einstellungen des Spielers nicht ändern.
constexpr int kPrefFields[8] = {0x1a0, 0x1c4, 0x1c8, 0x1cc, 0x1d4, 0x1d0, 0x1b0, 0x1a4};
uint32_t g_test_prefs[8];
bool g_test_prefs_set = false;
}  // namespace

int __cdecl prefs_save_100059d0(void* ctx) {
    if (d3d::background_mode()) {
        for (int i = 0; i < 8; ++i) g_test_prefs[i] = at<uint32_t>(ctx, kPrefFields[i]);
        g_test_prefs_set = true;
        return 1;
    }
    HKEY prefs = nullptr;
    HKEY guid_key = nullptr;
    HKEY display = nullptr;
    HKEY software = nullptr;
    int result = -1;
    DWORD disposition;
    char text[0x800];
    wchar_t wide_dd[0x800];
    wchar_t wide_d3d[0x800];
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, str(0x10027c90), 0, 0x2001f, &software) == 0 &&
        RegCreateKeyExA(software, str(0x10027c74), 0, nullptr, 0, 0x2001f, nullptr, &display, &disposition) == 0 &&
        StringFromGUID2(*guid(0x10026ee0), wide_dd, 0x800) != 0) {
        WideCharToMultiByte(0, 0, wide_dd, -1, text, 0x800, nullptr, nullptr);
        if (RegCreateKeyExA(display, text, 0, nullptr, 0, 0x2001f, nullptr, &guid_key, &disposition) == 0 &&
            RegCreateKeyExA(guid_key, str(0x10027c68), 0, nullptr, 0, 0x2001f, nullptr, &prefs, &disposition) == 0) {
            const int dd_len = StringFromGUID2(at<GUID>(ctx, 0x190), wide_dd, 0x800);
            if (dd_len != 0) {
                const int d3d_len = StringFromGUID2(at<GUID>(ctx, 0x180), wide_d3d, 0x800);
                if (d3d_len != 0) {
                    const uint32_t values[8][2] = {{0x10027c5c, 0x1a0}, {0x10027c54, 0x1c4}, {0x10027c4c, 0x1c8},
                                                   {0x10027c48, 0x1cc}, {0x10027c40, 0x1d4}, {0x10027c38, 0x1d0},
                                                   {0x10027c30, 0x1b0}, {0x10027c24, 0x1a4}};
                    for (const auto& v : values) {
                        RegSetValueExA(prefs, str(v[0]), 0, REG_DWORD, &at<BYTE>(ctx, static_cast<int>(v[1])), 4);
                    }
                    WideCharToMultiByte(0, 0, wide_dd, -1, text, 0x800, nullptr, nullptr);
                    RegSetValueExA(prefs, str(0x10027c18), 0, REG_SZ, reinterpret_cast<const BYTE*>(text),
                                   static_cast<DWORD>(dd_len));
                    WideCharToMultiByte(0, 0, wide_d3d, -1, text, 0x800, nullptr, nullptr);
                    RegSetValueExA(prefs, str(0x10027c0c), 0, REG_SZ, reinterpret_cast<const BYTE*>(text),
                                   static_cast<DWORD>(d3d_len));
                    result = 1;
                }
            }
        }
    }
    if (prefs) RegCloseKey(prefs);
    if (guid_key) RegCloseKey(guid_key);
    if (display) RegCloseKey(display);
    if (software) RegCloseKey(software);
    return result;
}
D3D_HOOK(0x100059d0, prefs_save_100059d0, "b8 1c 28 00 00 e8 06 1c 01 00");

// Einstellungen aus der Registry (Schlüssel und Werte wie 0x100059d0), jeder Wert samt Ergebnis ins Log. Fehlt ein
// Wert, bleibt das Feld und das Ergebnis wird -1; die GUIDs per CLSIDFromString nach +0x190 und +0x180. -1, wenn ein
// Schlüssel fehlt oder ein Wert nicht gelesen werden konnte, sonst 1. Aufrufer: 0x10007020, SPPD_GetDefaultMode.
// FUNCTION: D3D 0x10005cc0
int __cdecl prefs_load_10005cc0(void* ctx) {
    HKEY prefs = nullptr;
    HKEY guid_key = nullptr;
    HKEY display = nullptr;
    HKEY software = nullptr;
    int result = -1;
    DWORD disposition;
    DWORD type;
    DWORD size;
    char text[0x800];
    wchar_t wide[0x800];
    debug_printf_10016040()(str(0x10027e48));  // "[D3D]: Reading Preferences from r..."
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, str(0x10027c90), 0, 0x2001f, &software) == 0) {
        debug_printf_10016040()(str(0x10027e28), str(0x10027c90));  // "[D3D]: SPW_PATH_SOFTWARE: [%s]"
        if (RegCreateKeyExA(software, str(0x10027c74), 0, nullptr, 0, 0x2001f, nullptr, &display, &disposition) == 0) {
            debug_printf_10016040()(str(0x10027e08), str(0x10027c74));  // "[D3D]: SPW_PATH_DISPLAY: [%s]"
            if (StringFromGUID2(*guid(0x10026ee0), wide, 0x800) != 0) {
                WideCharToMultiByte(0, 0, wide, -1, text, 0x800, nullptr, nullptr);
                debug_printf_10016040()(str(0x10027dec), text);  // "[D3D]: Driver GUID: [%s]"
                if (RegCreateKeyExA(display, text, 0, nullptr, 0, 0x2001f, nullptr, &guid_key, &disposition) == 0 &&
                    RegCreateKeyExA(guid_key, str(0x10027c68), 0, nullptr, 0, 0x2001f, nullptr, &prefs, &disposition) ==
                        0) {
                    int r = 1;
                    // Name, Feld, Logzeile ("[D3D]: REG> FULLSCREEN: [%d]" usw.)
                    const uint32_t values[8][3] = {{0x10027c5c, 0x1a0, 0x10027dcc}, {0x10027c54, 0x1c4, 0x10027db0},
                                                   {0x10027c4c, 0x1c8, 0x10027d94}, {0x10027c48, 0x1cc, 0x10027d7c},
                                                   {0x10027c40, 0x1d4, 0x10027d64}, {0x10027c38, 0x1d0, 0x10027d48},
                                                   {0x10027c30, 0x1b0, 0x10027d2c}, {0x10027c24, 0x1a4, 0x10027d0c}};
                    for (const auto& v : values) {
                        size = 4;
                        if (RegQueryValueExA(prefs, str(v[0]), nullptr, &type, &at<BYTE>(ctx, static_cast<int>(v[1])),
                                             &size) != 0) {
                            r = -1;
                        }
                        debug_printf_10016040()(str(v[2]), at(ctx, static_cast<int>(v[1])));
                    }
                    size = 0x800;
                    if (RegQueryValueExA(prefs, str(0x10027c18), nullptr, &type, reinterpret_cast<BYTE*>(text),
                                         &size) == 0) {
                        MultiByteToWideChar(0, 0, text, -1, wide, 0x800);
                        CLSIDFromString(wide, &at<CLSID>(ctx, 0x190));
                        debug_printf_10016040()(str(0x10027cec), text);  // "[D3D]: REG> DirectDraw: [%s]"
                    } else {
                        r = -1;
                    }
                    size = 0x800;
                    if (RegQueryValueExA(prefs, str(0x10027c0c), nullptr, &type, reinterpret_cast<BYTE*>(text),
                                         &size) == 0) {
                        MultiByteToWideChar(0, 0, text, -1, wide, 0x800);
                        CLSIDFromString(wide, &at<CLSID>(ctx, 0x180));
                        debug_printf_10016040()(str(0x10027ccc), text);  // "[D3D]: REG> D3D Driver: [%s]"
                    } else {
                        r = -1;
                    }
                    result = r;
                }
            }
        }
    }
    if (d3d::background_mode() && g_test_prefs_set)  // ABWEICHUNG nur im Testmodus, siehe prefs_save_100059d0
        for (int i = 0; i < 8; ++i) at<uint32_t>(ctx, kPrefFields[i]) = g_test_prefs[i];
    debug_printf_10016040()(str(0x10027c9c));  // "[D3D]: ~Reading Preferences from..."
    if (prefs) RegCloseKey(prefs);
    if (guid_key) RegCloseKey(guid_key);
    if (display) RegCloseKey(display);
    if (software) RegCloseKey(software);
    return result;
}
D3D_HOOK(0x10005cc0, prefs_load_10005cc0, "b8 20 18 00 00 e8 16 19 01 00");

// Dialogprozeduren von SPPD_Configure (Code ohne Ghidra-Funktion, #3175). Gemeinsam: Listenfeld füllen (LB_ADDSTRING
// mit laufendem Index als wParam, wie im Original), erste Zeile wählen; OK (1) übernimmt die gewählte Zeile, Abbruch
// (2) beendet mit 0; Befehl 3 setzt LB_SETCURSEL 3 und meldet 0 (nicht behandelt), wie im Original.
namespace {

auto crt_sprintf_100174b0() {
    return d3d::orig<int __cdecl(char*, const char*, ...)>(0x100174b0);
}
auto display_mode_find_100066c0() {
    return d3d::orig<uint32_t* __cdecl(uint32_t, uint32_t, uint32_t)>(0x100066c0);
}
auto list398_pick_max_100069e0() {
    return d3d::orig<uint32_t* __cdecl()>(0x100069e0);
}
auto crt_qsort_1001760f() {
    return d3d::orig<void __cdecl(void*, size_t, size_t, int(__cdecl*)(const void*, const void*))>(0x1001760f);
}

// Eintrag Nummer sel der Liste ab head; mit flag_off >= 0 zählen nur Einträge, deren Wort +flag_off nicht 0 ist.
uint8_t* list_nth(void* head, LRESULT sel, int flag_off) {
    LRESULT i = 0;
    for (auto* e = static_cast<uint8_t*>(head); e; e = at<uint8_t*>(e, 0)) {
        if (flag_off >= 0 && !at<uint32_t>(e, flag_off)) continue;
        if (i == sel) return e;
        ++i;
    }
    return nullptr;
}

// OK im Dialog: gewählte Zeile des Listenfelds item, dann Eintrag dazu (nullptr: nichts gewählt).
uint8_t* selected_entry(HWND dlg, int item, int list_off, int flag_off) {
    HWND box = GetDlgItem(dlg, item);
    if (!box) return nullptr;
    const LRESULT sel = SendMessageA(box, LB_GETCURSEL, 0, 0);
    if (sel == -1) return nullptr;
    return list_nth(at<void*>(g_display_context(), list_off), sel, flag_off);
}

// Befehl 3: LB_SETCURSEL 3 auf das Listenfeld, Nachricht als nicht behandelt melden.
INT_PTR select_third(HWND dlg, int item) {
    if (HWND box = GetDlgItem(dlg, item)) SendMessageA(box, LB_SETCURSEL, 3, 0);
    return 0;
}

// Zeile "Breite x Höhe x Tiefe" bzw. "Tiefe-Bit-Z-Puffer" mit drei Formaten je nach Tiefe (> 16, == 16, < 16).
const char* depth_format(uint32_t depth, uint32_t above, uint32_t equal, uint32_t below) {
    return str(depth > 16 ? above : depth == 16 ? equal : below);
}

// Vergleich für qsort der Moduszeiger: Tiefe (+0xc), dann Breite (+4), dann Höhe (+8), vorzeichenlos.
// FUNCTION: D3D 0x10006670
int __cdecl display_mode_compare_10006670(const void* a, const void* b) {
    const auto* x = *static_cast<uint32_t* const*>(a);
    const auto* y = *static_cast<uint32_t* const*>(b);
    static const int order[] = {3, 1, 2};
    for (int k : order) {
        if (x[k] != y[k]) return x[k] < y[k] ? -1 : 1;
    }
    return 0;
}
D3D_HOOK(0x10006670, display_mode_compare_10006670, "8b 44 24 04 8b 4c 24 08 56");

}  // namespace

// Dialog 0x65: Vollbild (Knopf 0x3e9) und 32 Bit (0x3f0). lParam 0 übernimmt ohne Anzeige die Vorgaben
// (+0x1a0 = 1, +0x1a4 = 1, +0x1a8 = 0, +0x1b0 = 0, +0x1d4 = 16 Bit). OK schreibt die Häkchen, löscht 0x100382f4.
// FUNCTION: D3D 0x10006160
INT_PTR __stdcall configure_mode_dialog_10006160(HWND dlg, UINT msg, WPARAM wparam, LPARAM lparam) {
    void* ctx = g_display_context();
    if (msg == WM_INITDIALOG) {
        if (lparam == 0) {
            at<uint32_t>(ctx, 0x1a0) = 1;
            at<uint32_t>(ctx, 0x1d4) = 0x10;
            at<uint32_t>(ctx, 0x1b0) = 0;
            at<uint32_t>(ctx, 0x1a4) = 1;
            at<uint32_t>(ctx, 0x1a8) = 0;
            EndDialog(dlg, 1);
            return 1;
        }
        SendMessageA(GetDlgItem(dlg, 0x3e9), BM_SETCHECK, 1, 0);
        return 1;
    }
    if (msg != WM_COMMAND) return 0;
    switch (LOWORD(wparam)) {
        case 1:
            at<uint32_t>(ctx, 0x1a0) = 1;
            at<uint32_t>(ctx, 0x1a4) = SendMessageA(GetDlgItem(dlg, 0x3e9), BM_GETCHECK, 0, 0) != 0;
            at<uint32_t>(ctx, 0x1a8) = 0;
            d3d::global<uint32_t>(0x100382f4) = 0;
            at<uint32_t>(ctx, 0x1d4) = SendMessageA(GetDlgItem(dlg, 0x3f0), BM_GETCHECK, 0, 0) ? 0x20 : 0x10;
            at<uint32_t>(ctx, 0x1b0) = 0;
            EndDialog(dlg, 1);
            return 1;
        case 2:
            EndDialog(dlg, 0);
            return 1;
        default:
            return 0;
    }
}
D3D_HOOK(0x10006160, configure_mode_dialog_10006160, "8b 44 24 08 55 2d 10 01 00 00");

// Dialog 0x66: DirectDraw-Treiber (Liste +0x380, Name +0x14) im Listenfeld 0x3ec. OK kopiert die GUID (+4) nach
// +0x190; ist es nicht der primäre Treiber (GUID 0x10026ef0), fragt ein Ja/Nein-Fenster, ob Vollbild (+0x1a4).
// FUNCTION: D3D 0x100062d0
INT_PTR __stdcall configure_driver_dialog_100062d0(HWND dlg, UINT msg, WPARAM wparam, LPARAM /*lparam*/) {
    void* ctx = g_display_context();
    if (msg == WM_INITDIALOG) {
        if (HWND box = GetDlgItem(dlg, 0x3ec)) {
            WPARAM i = 0;
            for (auto* e = at<uint8_t*>(ctx, 0x380); e; e = at<uint8_t*>(e, 0))
                SendMessageA(box, LB_ADDSTRING, i++, reinterpret_cast<LPARAM>(at<char*>(e, 0x14)));
            SendMessageA(box, LB_SETCURSEL, 0, 0);
        }
        return 1;
    }
    if (msg != WM_COMMAND) return 0;
    switch (LOWORD(wparam)) {
        case 1: {
            uint8_t* e = selected_entry(dlg, 0x3ec, 0x380, -1);
            if (!e) {
                EndDialog(dlg, 0);
                return 1;
            }
            std::memcpy(&at<uint8_t>(ctx, 0x190), e + 4, 16);
            if (std::memcmp(&at<uint8_t>(ctx, 0x190), guid(0x10026ef0), 16) != 0) {
                const int answer = MessageBoxA(dlg, str(0x10027e78), str(0x10027edc), MB_YESNO | MB_ICONQUESTION);
                at<uint32_t>(g_display_context(), 0x1a4) = answer == IDYES;
            }
            EndDialog(dlg, 1);
            return 1;
        }
        case 2:
            EndDialog(dlg, 0);
            return 1;
        case 3:
            return select_third(dlg, 0x3ec);
        default:
            return 0;
    }
}
D3D_HOOK(0x100062d0, configure_driver_dialog_100062d0, "8b 44 24 08 53 56 2d 10 01 00 00");

// Dialog 0x67: Direct3D-Gerät (Liste +0x390, nur Hardware-Geräte +0x108 == 1, Name +8) im Listenfeld 0x3ed. lParam 0
// nimmt ohne Anzeige das erste Hardware-Gerät ohne Bit +0x10c; fehlt es, Warnung und Liste. OK kopiert die
// Geräte-GUID (+0xf8) nach +0x180; die gewählte Zeile zählt dabei alle Geräte, nicht nur die angezeigten (Original).
// FUNCTION: D3D 0x100064a0
INT_PTR __stdcall configure_device_dialog_100064a0(HWND dlg, UINT msg, WPARAM wparam, LPARAM lparam) {
    void* ctx = g_display_context();
    if (msg == WM_INITDIALOG) {
        if (lparam == 0) {
            for (auto* e = at<uint8_t*>(ctx, 0x390); e; e = at<uint8_t*>(e, 0)) {
                if (at<uint32_t>(e, 0x108) == 1 && at<uint32_t>(e, 0x10c) == 0) {
                    std::memcpy(&at<uint8_t>(ctx, 0x180), e + 0xf8, 16);
                    EndDialog(dlg, 1);
                    return 1;
                }
            }
            MessageBoxA(dlg, str(0x10027efc), str(0x10027f50), MB_ICONEXCLAMATION);
        }
        if (HWND box = GetDlgItem(dlg, 0x3ed)) {
            WPARAM i = 0;
            for (auto* e = at<uint8_t*>(g_display_context(), 0x390); e; e = at<uint8_t*>(e, 0)) {
                if (at<uint32_t>(e, 0x108) == 1)
                    SendMessageA(box, LB_ADDSTRING, i++, reinterpret_cast<LPARAM>(at<char*>(e, 8)));
            }
            SendMessageA(box, LB_SETCURSEL, 0, 0);
        }
        return 1;
    }
    if (msg != WM_COMMAND) return 0;
    switch (LOWORD(wparam)) {
        case 1: {
            uint8_t* e = selected_entry(dlg, 0x3ed, 0x390, -1);
            if (!e) {
                EndDialog(dlg, 0);
                return 1;
            }
            std::memcpy(&at<uint8_t>(g_display_context(), 0x180), e + 0xf8, 16);
            EndDialog(dlg, 1);
            return 1;
        }
        case 2:
            EndDialog(dlg, 0);
            return 1;
        case 3:
            return select_third(dlg, 0x3ed);
        default:
            return 0;
    }
}
D3D_HOOK(0x100064a0, configure_device_dialog_100064a0, "8b 44 24 08 56 2d 10 01 00 00");

// Dialog 0x68: Anzeigemodus (Liste +0x388, nur Einträge mit +0x10 != 0) im Listenfeld 0x3ee, Zeilen per sprintf in
// den Puffer 0x10037eec. lParam 0 nimmt ohne Anzeige 640x480 in der Tiefe +0x1d4, sonst 640x480x16. Sonst wird die
// Liste vorher nach Tiefe, Breite, Höhe sortiert (Zeigerfeld bleibt wie im Original belegt). OK schreibt Breite,
// Höhe, Tiefe nach +0x1c4/+0x1c8/+0x1cc.
// FUNCTION: D3D 0x10006700
INT_PTR __stdcall configure_display_mode_dialog_10006700(HWND dlg, UINT msg, WPARAM wparam, LPARAM lparam) {
    void* ctx = g_display_context();
    auto take = [](const uint32_t* m) {
        at<uint32_t>(g_display_context(), 0x1c4) = m[1];
        at<uint32_t>(g_display_context(), 0x1c8) = m[2];
        at<uint32_t>(g_display_context(), 0x1cc) = m[3];
    };
    if (msg == WM_INITDIALOG) {
        auto* head = at<uint32_t*>(ctx, 0x388);
        if (lparam == 0) {
            uint32_t* m = display_mode_find_100066c0()(640, 480, at<uint32_t>(ctx, 0x1d4));
            if (!m) m = display_mode_find_100066c0()(640, 480, 16);
            if (m) {
                take(m);
                EndDialog(dlg, 1);
                return 1;
            }
        } else if (head) {
            size_t n = 0;
            for (auto* e = head; e; e = reinterpret_cast<uint32_t*>(e[0])) ++n;
            auto** arr = n > 1 ? static_cast<uint32_t**>(mem_alloc_10016440()(static_cast<uint32_t>(n * 4))) : nullptr;
            if (arr) {
                size_t k = 0;
                for (auto* e = at<uint32_t*>(g_display_context(), 0x388); e; e = reinterpret_cast<uint32_t*>(e[0]))
                    arr[k++] = e;
                crt_qsort_1001760f()(arr, k, 4, display_mode_compare_10006670);
                at<uint32_t*>(g_display_context(), 0x388) = arr[0];
                for (size_t j = 0; j + 1 < k; ++j) arr[j][0] = reinterpret_cast<uint32_t>(arr[j + 1]);
                arr[k - 1][0] = 0;
            }
        }
        if (HWND box = GetDlgItem(dlg, 0x3ee)) {
            char* buf = &d3d::global<char>(0x10037eec);
            WPARAM i = 0;
            for (auto* e = at<uint32_t*>(g_display_context(), 0x388); e; e = reinterpret_cast<uint32_t*>(e[0])) {
                if (!e[4]) continue;
                crt_sprintf_100174b0()(buf, depth_format(e[3], 0x10027f98, 0x10027f7c, 0x10027f60), e[1], e[2], e[3]);
                SendMessageA(box, LB_ADDSTRING, i++, reinterpret_cast<LPARAM>(buf));
            }
            SendMessageA(box, LB_SETCURSEL, 0, 0);
        }
        return 1;
    }
    if (msg != WM_COMMAND) return 0;
    switch (LOWORD(wparam)) {
        case 1: {
            uint8_t* e = selected_entry(dlg, 0x3ee, 0x388, 0x10);
            if (!e) {
                EndDialog(dlg, 0);
                return 1;
            }
            take(reinterpret_cast<uint32_t*>(e));
            EndDialog(dlg, 1);
            return 1;
        }
        case 2:
            EndDialog(dlg, 0);
            return 1;
        case 3:
            return select_third(dlg, 0x3ee);
        default:
            return 0;
    }
}
D3D_HOOK(0x10006700, configure_display_mode_dialog_10006700, "8b 44 24 08 53 56 2d 10 01 00 00");

// Dialog 0x69: Z-Pufferformat (Liste +0x398, nur Einträge mit +0x2c != 0, Tiefe +0x10) im Listenfeld 0x3ef, Zeilen
// per sprintf in den Puffer 0x100380f4. lParam 0 nimmt ohne Anzeige das Format von 0x100069e0. OK schreibt die
// Tiefe nach +0x1d0.
// FUNCTION: D3D 0x10006a20
INT_PTR __stdcall configure_zbuffer_dialog_10006a20(HWND dlg, UINT msg, WPARAM wparam, LPARAM lparam) {
    if (msg == WM_INITDIALOG) {
        if (lparam == 0) {
            if (uint32_t* z = list398_pick_max_100069e0()()) {
                at<uint32_t>(g_display_context(), 0x1d0) = z[4];
                EndDialog(dlg, 1);
                return 1;
            }
        }
        if (HWND box = GetDlgItem(dlg, 0x3ef)) {
            char* buf = &d3d::global<char>(0x100380f4);
            WPARAM i = 0;
            for (auto* e = at<uint32_t*>(g_display_context(), 0x398); e; e = reinterpret_cast<uint32_t*>(e[0])) {
                if (!e[11]) continue;
                crt_sprintf_100174b0()(buf, depth_format(e[4], 0x10027fe8, 0x10027fcc, 0x10027fb4), e[4]);
                SendMessageA(box, LB_ADDSTRING, i++, reinterpret_cast<LPARAM>(buf));
            }
            SendMessageA(box, LB_SETCURSEL, 0, 0);
        }
        return 1;
    }
    if (msg != WM_COMMAND) return 0;
    switch (LOWORD(wparam)) {
        case 1: {
            uint8_t* e = selected_entry(dlg, 0x3ef, 0x398, 0x2c);
            if (!e) {
                EndDialog(dlg, 0);
                return 1;
            }
            at<uint32_t>(g_display_context(), 0x1d0) = at<uint32_t>(e, 0x10);
            EndDialog(dlg, 1);
            return 1;
        }
        case 2:
            EndDialog(dlg, 0);
            return 1;
        case 3:
            return select_third(dlg, 0x3ef);
        default:
            return 0;
    }
}
D3D_HOOK(0x10006a20, configure_zbuffer_dialog_10006a20, "8b 44 24 08 53 56 2d 10 01 00 00");

// Treiber per Dialogen einrichten (Export SPPD_Configure über 0x10002f50): Bit 0 von options[1] löschen, einen
// leeren Display-Kontext (0x3bc Byte) auf dem Stapel nach 0x100380ec (zeigt nach der Rückkehr ins Leere, wie im
// Original), dann Dialoge 0x65 bis 0x69 (Rückrufe 0x10006160, 0x100062d0, 0x100064a0, 0x10006700, 0x10006a20) im
// Wechsel mit Aufzählen und Auswählen von Treiber, Modi, Gerät und Z-Pufferformat. Danach Gerät, D3D und DirectDraw
// freigeben, Listen leeren und die Auswahl speichern (0x100059d0, dessen Ergebnis). -1, wenn ein Schritt scheitert.
// FUNCTION: D3D 0x10006be0
int __cdecl configure_driver_dialogs_10006be0(HINSTANCE instance, uint32_t /*unused*/, uint32_t* options) {
    if (options && (options[1] & 1)) options[1] &= ~1u;
    uint32_t context[0xef] = {};
    g_display_context() = context;
    auto dialog = [instance](int id, uint32_t proc) {
        return DialogBoxParamA(instance, MAKEINTRESOURCEA(id), nullptr, reinterpret_cast<DLGPROC>(code(proc)), 0);
    };
    if (dialog(0x65, 0x10006160) == 0) return -1;
    if (!enumerate_ddraw_drivers_10004730(g_display_context())) return -1;
    if (dialog(0x66, 0x100062d0) == 0) return -1;
    if (!create_ddraw_for_driver_10004790(g_display_context())) return -1;
    if (!enumerate_display_modes_10004ae0(g_display_context())) return -1;
    if (!query_d3d7_interface_10004b90(g_display_context())) return -1;
    if (!enumerate_d3d_devices_10004eb0(g_display_context())) return -1;
    if (dialog(0x67, 0x100064a0) == 0) return -1;
    if (!list390_select_by_guid_10004f00()(g_display_context())) return -1;
    if (!call_with_device_guid(display_modes_filter_100049c0, g_display_context())) return -1;
    if (dialog(0x68, 0x10006700) == 0) return -1;
    if (!enumerate_zbuffer_formats_10005420(g_display_context())) return -1;
    if (!call_with_device_guid(zbuffer_formats_validate_10004940, g_display_context())) return -1;
    if (dialog(0x69, 0x10006a20) == 0) return -1;
    release_field(g_display_context(), 0x35c);
    release_field(g_display_context(), 0x358);
    release_field(g_display_context(), 0x354);
    free_display_modes_10003ff0()(g_display_context());
    zbuffer_format_list_clear_10004040(g_display_context());
    device_list_clear_10004090(g_display_context());
    free_driver_list_10003fa0()(g_display_context());
    return prefs_save_100059d0(g_display_context());
}
D3D_HOOK(0x10006be0, configure_driver_dialogs_10006be0, "8b 4c 24 0c 81 ec bc 03 00 00");

// Betriebssystem und DirectX-Version (0x10002b00) als Text ins Log. Rückgabe: Ergebnis des letzten Log-Aufrufs.
// FUNCTION: D3D 0x10006ec0
int __cdecl log_dx_version_10006ec0() {
    DWORD version = 0;
    DWORD platform = 0;
    get_dx_version_10002b00()(&version, &platform);
    // "OS: Windows 9x", "OS: Windows NT", "Error!"
    const char* os = str(platform == 1 ? 0x100280fc : platform == 2 ? 0x1002810c : 0x1002811c);
    uint32_t dx;
    switch (version) {
        case 0:
            dx = 0x100280d0;
            break;  // "Dx: No DirectX installed"
        case 0x100:
            dx = 0x100280ec;
            break;  // "Dx: DirectX 1"
        case 0x200:
            dx = 0x100280c0;
            break;
        case 0x300:
            dx = 0x100280b0;
            break;
        case 0x500:
            dx = 0x100280a0;
            break;
        case 0x600:
            dx = 0x10028040;
            break;
        case 0x601:
            dx = 0x10028050;
            break;  // "Dx: DirectX 6.1"
        case 0x700:
            dx = 0x10028060;
            break;  // "Dx: DirectX 7 or better"
        default:
            dx = 0x10028078;
            break;  // "Unknown version of DirectX insta..."
    }
    char text[0x100];
    const size_t os_len = std::strlen(os);
    std::memcpy(text, os, os_len + 1);
    std::memcpy(text + os_len, str(dx), std::strlen(str(dx)) + 1);
    debug_printf_10016040()(str(0x1002801c), version, platform);  // "[D3D] DirectX Version [%X : %X]:"
    debug_printf_10016040()(str(0x10028018), text);
    return debug_printf_10016040()(str(0x10028000));  // "[D3D] ~DirectX Version"
}
D3D_HOOK(0x10006ec0, log_dx_version_10006ec0, "81 ec 08 01 00 00 8d 44 24 04");

// Treiber anlegen (aus SPPD_Create): Version ins Log, Kontextfelder +0x108 bis +0x3bb auf 0, Heaps anlegen (Treiber
// 0x387520 + Verwaltung in mem_alloc, darin General, TextureNames und Texture nach +0x10c/+0x110/+0x114; der Haupt-Heap
// auch nach 0x10038304), Vorgaben (Vollbild, 640 x 480, 16 Bit, Texturen 32 Bit, Z 16 Bit), fünf Listen, dann
// Einstellungen laden und DirectDraw, Modus, D3D, Gerät, Oberflächen, Z-Puffer und Texturformate einrichten. Im
// Fenster wird das Fenster vorher auf die Modusgröße samt Rahmen gebracht; eine Z-Tiefe über der Farbtiefe des
// Desktops wird gekürzt; ohne 32-Bit-Texturen (0x10007720) werden 16 Bit gespeichert. 1 bei Erfolg, 0 wenn
// GetDisplayMode scheitert, sonst -1.
// FUNCTION: D3D 0x10007020
int __cdecl driver_create_10007020(void* obj, uint32_t window) {
    log_dx_version_10006ec0();
    uint8_t* ctx = display_of(obj);
    if (!ctx) return -1;
    std::memset(ctx + 0x108, 0, 0xad * 4);
    const int overhead = heap_overhead_10016830()();
    const int unit = return_0x10_10016820()();
    const uint32_t driver_size = static_cast<uint32_t>(unit * 3 + overhead * 4 + 0x387520);
    const uint32_t driver_mem = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(mem_alloc_10016440()(driver_size)));
    at<uint32_t>(ctx, 0x108) =
        heap_create_10016460()(driver_mem, driver_size, str(0x10028270));  // "SPPDD3D_DriverBlock"
    const uint32_t blocks[3][3] = {{0x927c0, 0x10028258, 0x10c},           // "SPPDD3D_GeneralBlock"
                                   {0x186a0, 0x1002823c, 0x110},           // "SPPDD3D_TextureNamesBlock"
                                   {0x2dc6c0, 0x10028224, 0x114}};         // "SPPDD3D_TextureBlock"
    for (const auto& b : blocks) {
        const uint32_t size = static_cast<uint32_t>(heap_overhead_10016830()()) + b[0];
        const uint32_t alloc_size = static_cast<uint32_t>(heap_overhead_10016830()()) + b[0];
        const uint32_t mem = heap_alloc_10016510()(at<uint32_t>(ctx, 0x108), alloc_size);
        at<uint32_t>(ctx, static_cast<int>(b[2])) = heap_create_10016460()(mem, size, str(b[1]));
    }
    g_driver_heap_10038304() = at<uint32_t>(ctx, 0x108);
    if (at<uint32_t>(ctx, 0x108) == 0) {
        driver_log_error_10002ac0()(str(0x100281b8), 0x1e8480);  // "Failed to allocate the %d bytes o..."
        return -1;
    }
    at<uint32_t>(ctx, 0x370) = window;
    at<uint32_t>(ctx, 0x1a0) = 1;
    at<uint32_t>(ctx, 0x1c4) = 0x280;
    at<uint32_t>(ctx, 0x1c8) = 0x1e0;
    at<uint32_t>(ctx, 0x1cc) = 0x10;
    at<uint32_t>(ctx, 0x1d4) = 0x20;
    at<uint32_t>(ctx, 0x1d0) = 0x10;
    at<uint32_t>(ctx, 0x1a4) = 0;
    at<uint32_t>(ctx, 0x1a8) = 0;
    at<uint32_t>(ctx, 0x1b4) = 0;
    list_init_10015e50()(&at<uint32_t>(ctx, 0x118));
    list_init_10015e50()(&at<uint32_t>(ctx, 0x120));
    list_init_10015e50()(&at<uint32_t>(ctx, 0x128));
    list_init_10015e50()(&at<uint32_t>(ctx, 0x130));
    list_init_10015e50()(&at<uint32_t>(ctx, 0x170));
    at<uint32_t*>(ctx, 0x138) = &at<uint32_t>(ctx, 0x130);
    if (prefs_load_10005cc0(ctx) != 1) return -1;
    if (d3d::test_forces_window()) at<uint32_t>(ctx, 0x1a0) = 0;  // ABWEICHUNG nur im Testmodus: nie Vollbild
    at<uint32_t>(ctx, 0x1ac) = 1;
    if (!enumerate_ddraw_drivers_10004730(ctx)) return -1;
    if (!create_ddraw_for_driver_10004790(ctx)) return -1;
    if (!query_current_display_mode_10004860(ctx)) return -1;
    if (!enumerate_display_modes_10004ae0(ctx)) return -1;
    if (!display_mode_select_10004b30()(ctx)) return -1;
    if (!query_d3d7_interface_10004b90(ctx)) return -1;
    if (!enumerate_d3d_devices_10004eb0(ctx)) return -1;
    if (!list390_select_by_guid_10004f00()(ctx)) return -1;
    if (!call_with_device_guid(display_modes_filter_100049c0, ctx)) return -1;
    if (at(at<uint8_t*>(ctx, 0x38c), 0x10) == 0) return -1;
    if (!update_client_area_10004e20()(ctx)) return -1;
    if (at(ctx, 0x1a0) == 0) {
        // ABWEICHUNG (#3311): Das Original setzte hier bei jedem Anlegen die Fenstergröße auf Modus plus Rahmen,
        // Menüleiste und Titel (SM_CXFRAME * 2 + Breite, SM_CYFRAME * 2 + SM_CYMENU + SM_CYCAPTION + Höhe), auch für
        // das randlose WS_POPUP-Fenster; bei 2560x1440 und 150 % Skalierung ragte es unten aus dem Bildschirm (HUD
        // abgeschnitten, 05.12.). Jetzt legt das erste Anlegen das Fenster an (oben), danach bleibt es.
        window_first_setup(at<HWND>(ctx, 0x370), at(ctx, 0x1c4), at(ctx, 0x1c8));
        if (!update_client_area_10004e20()(ctx)) return -1;
        if (!set_cooperative_level_10004f80(ctx)) return -1;
    } else {
        if (!set_cooperative_level_10004f80(ctx)) return -1;
        if (!set_display_mode_10005000()(ctx)) return -1;
    }
    if (!create_surfaces_10005040(ctx)) return -1;
    uint32_t desc[0x1f] = {};
    desc[0] = 0x7c;
    const HRESULT hr = g_last_result() = vcall(at<void*>(ctx, 0x354), 0x30, desc);
    if (hr < 0) return report_failure(0x100270e0, hr);  // "Getting the current display mode...", Ergebnis 0
    const uint32_t bpp = desc[0x15];
    if (at<uint32_t>(ctx, 0x1d0) > bpp) {
        debug_printf_10016040()(str(0x10028124), at<uint32_t>(ctx, 0x1d0), bpp, bpp);  // "[D3D DRIVER][WARNING:] ..."
        at<uint32_t>(ctx, 0x1d0) = bpp;
    }
    if (!enumerate_zbuffer_formats_10005420(ctx)) return -1;
    if (!call_with_device_guid(zbuffer_formats_validate_10004940, ctx)) return -1;
    if (!list398_select_10005480()(ctx)) return -1;
    if (!create_zbuffer_100054c0(ctx)) return -1;
    if (!create_d3d_device_10005610(ctx)) return -1;
    if (at(ctx, 0x394) != 0) {
        if (texture_format_probe_10007720(ctx) == 0 && at<uint32_t>(ctx, 0x1d4) > 0x10) {
            at<uint32_t>(ctx, 0x1d4) = 0x10;
            prefs_save_100059d0(ctx);
        }
        if (!enumerate_texture_formats_10005880(ctx)) return -1;
    }
    at<uint32_t>(ctx, 0x1ac) = 1;
    if (!set_default_render_states_100058d0()(ctx)) return -1;
    texture_set_preload_100116c0()(1);
    return 1;
}
D3D_HOOK(0x10007020, driver_create_10007020, "83 ec 7c 53 55 56 57");

// Treiber freigeben (SPPD_Destroy, Fehlerpfad von SPPD_Create): -1 ohne Display-Kontext. Texturen leeren
// (SPPD_PurgeTextures), Texturtabelle +0x178, Gerät, Z-Puffer, Clipper, Rück- und Vorderpuffer freigeben; im Vollbild
// RestoreDisplayMode (+0x4c) und SetCooperativeLevel normal (+0x50, 8), Fehler dort ergeben -1. Dann D3D und DirectDraw
// freigeben, alle Listen leeren und den Treiber-Heap +0x108 freigeben. 1, sonst -1.
// FUNCTION: D3D 0x10007560
int __cdecl driver_release_10007560(void* obj) {
    uint8_t* ctx = display_of(obj);
    if (!ctx) return -1;
    purge_textures_100032d0()(obj);
    if (const uint32_t table = at<uint32_t>(ctx, 0x178)) {
        texture_table_free_10011390()(table);
        at<uint32_t>(ctx, 0x178) = 0;
    }
    int result = 1;
    release_field(ctx, 0x35c);
    release_field(ctx, 0x36c);
    release_field(ctx, 0x360);
    release_field(ctx, 0x368);
    release_field(ctx, 0x364);
    if (at(ctx, 0x1a0) != 0) {
        HRESULT hr = g_last_result() = vcall(at<void*>(ctx, 0x354), 0x4c);
        if (hr < 0) {
            report_failure(0x100282d0, hr);  // "RestoreDisplayMode failed (%s) i..."
            result = -1;
        } else {
            hr = g_last_result() = vcall(at<void*>(ctx, 0x354), 0x50, at<uint32_t>(ctx, 0x370), 8u);
            if (hr < 0) {
                report_failure(0x10028284, hr);  // "SetCooperativeLevel to normal fa..."
                result = -1;
            }
        }
    }
    release_field(ctx, 0x358);
    release_field(ctx, 0x354);
    free_display_modes_10003ff0()(ctx);
    zbuffer_format_list_clear_10004040(ctx);
    device_list_clear_10004090(ctx);
    texture_format_list_free_100040e0(ctx);
    free_driver_list_10003fa0()(ctx);
    list_free_all_10015e70()(&at<uint32_t>(ctx, 0x128));
    if (void* heap = at<void*>(ctx, 0x108)) {
        mem_free_10016450()(heap);
        at<void*>(ctx, 0x108) = nullptr;
    }
    return result;
}
D3D_HOOK(0x10007560, driver_release_10007560, "8b 44 24 04 56 57 33 ff");
