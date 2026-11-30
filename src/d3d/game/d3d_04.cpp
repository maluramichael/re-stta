// Nachbauten aus D3D.dll, 0x10004000 bis 0x10007fff (Welle D3), Beleg ghidra/dump.py --modul D3D <adresse>.
// Einrichtung des Treibers auf dem Display-Kontext: DirectDraw-Treiber, D3D-Geräte, Anzeigemodi, Z-Puffer- und
// Texturformate aufzählen, filtern und anlegen. Ergebnis jedes DirectX-Aufrufs nach 0x10037ee4.
#include "../hook.h"

#include <cstdint>
#include <cstring>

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
const char* str(uint32_t va) { return &d3d::global<const char>(va); }
const GUID* guid(uint32_t va) { return &d3d::global<const GUID>(va); }
void* code(uint32_t va) { return &d3d::global<uint8_t>(va); }

HRESULT& g_last_result() { return d3d::global<HRESULT>(0x10037ee4); }

auto dx_error_string_10002250() { return d3d::orig<const char* __cdecl(int)>(0x10002250); }
auto driver_log_error_10002ac0() { return d3d::orig<int __cdecl(const char*, ...)>(0x10002ac0); }
auto debug_printf_10016040() { return d3d::orig<int __cdecl(const char*, ...)>(0x10016040); }
auto mem_alloc_10016440() { return d3d::orig<void* __cdecl(uint32_t)>(0x10016440); }
auto mem_free_10016450() { return d3d::orig<int __cdecl(void*)>(0x10016450); }
auto bpp_to_ddbd_100043a0() { return d3d::orig<uint32_t __cdecl(int)>(0x100043a0); }
auto fn_10004110() { return d3d::orig<int __cdecl(void*)>(0x10004110); }
auto free_display_modes_10003ff0() { return d3d::orig<int __cdecl(void*)>(0x10003ff0); }
auto free_driver_list_10003fa0() { return d3d::orig<int __cdecl(void*)>(0x10003fa0); }
// Import-Thunks (JMP [IAT]) der DLL.
auto DirectDrawEnumerateExA() { return d3d::orig<HRESULT __stdcall(void*, void*, uint32_t)>(0x100159e0); }
auto DirectDrawCreateEx() { return d3d::orig<HRESULT __stdcall(const GUID*, void**, const GUID*, void*)>(0x100159e6); }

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

// BeginScene des Geräts (0x10004110), wenn +0x1ac == 1, sonst 1. Aufrufer: SPPD_BeginScene.
// FUNCTION: D3D 0x10004300
int __cdecl device_begin_scene_10004300(void* ctx) {
    if (at(ctx, 0x1ac) == 1) return fn_10004110()(ctx);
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

// Geräteliste leeren, dann IDirect3D7::EnumDevices (Vtable +0xc) mit dem Rückruf 0x10004be0.
// FUNCTION: D3D 0x10004eb0
int __cdecl enumerate_d3d_devices_10004eb0(void* ctx) {
    device_list_clear_10004090(ctx);
    HRESULT hr = g_last_result() = vcall(at<void*>(ctx, 0x358), 0xc, code(0x10004be0), ctx);
    if (hr < 0) return report_failure(0x10027384, hr);  // "Unable to enumerate DX7 D3D devices..."
    return 1;
}
D3D_HOOK(0x10004eb0, enumerate_d3d_devices_10004eb0, "56 8b 74 24 08 56");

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

// Modusliste leeren (0x10003ff0), dann IDirectDraw7::EnumDisplayModes (Vtable +0x20) mit dem Rückruf 0x100048f0.
// FUNCTION: D3D 0x10004ae0
int __cdecl enumerate_display_modes_10004ae0(void* ctx) {
    free_display_modes_10003ff0()(ctx);
    HRESULT hr = g_last_result() = vcall(at<void*>(ctx, 0x354), 0x20, 0u, static_cast<void*>(nullptr), ctx,
                                         code(0x100048f0));
    if (hr < 0) return report_failure(0x10027204, hr);  // "Display enumeration failed (%s)..."
    return 1;
}
D3D_HOOK(0x10004ae0, enumerate_display_modes_10004ae0, "56 8b 74 24 08 56");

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
int __stdcall ddraw_enum_driver_callback_10004640(const GUID* id, const char* description, const char* name,
                                                  void* ctx, void* /*monitor*/) {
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
