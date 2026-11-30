// Nachbauten aus D3D.dll, 0x10000000 bis 0x10007fff, Beleg ghidra/dump.py --modul D3D <adresse>.
// Felder nach Offset, wo die Bedeutung offen ist. Die Gruppe 0x10007b20 bis 0x10007f60 arbeitet auf einem Netz
// aus 256 Einträgen zu je vier int (0x10038708) mit Häufigkeit, Bias, Index und Radiustabelle; vermutlich der
// Farbquantisierer NeuQuant (Dekker 1994), benannt ist sie nach dem, was der Code tut.
#include "../hook.h"

#include <objbase.h>

#include <cstdint>
#include <cstring>

#pragma comment(lib, "ole32.lib")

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

// Multiplikation wie IMUL (Überlauf läuft um).
int mul(int a, int b) { return static_cast<int>(static_cast<uint32_t>(a) * static_cast<uint32_t>(b)); }

// String bzw. GUID in den Daten der Original-DLL.
const char* str(uint32_t va) { return &d3d::global<const char>(va); }
const GUID& guid(uint32_t va) { return d3d::global<const GUID>(va); }

HRESULT& g_last_result() { return d3d::global<HRESULT>(0x10037ee4); }
int& g_debug_info_index() { return d3d::global<int>(0x10037244); }
uint8_t* g_debug_info() { return &d3d::global<uint8_t>(0x100372b0); }  // zwei Einträge zu 0x118 Byte
uint8_t* g_data_10037ce4() { return &d3d::global<uint8_t>(0x10037ce4); }
uint32_t* g_render_state() { return &d3d::global<uint32_t>(0x100baa80); }
void*& g_display_context() { return d3d::global<void*>(0x100380ec); }

using NetEntry = int[4];
NetEntry* g_colour_net() { return d3d::global<int[256][4]>(0x10038708); }
int* g_colour_net_freq() { return d3d::global<int[256]>(0x10038308); }
int* g_colour_net_bias() { return d3d::global<int[256]>(0x10039718); }
int* g_colour_net_index() { return d3d::global<int[256]>(0x10039b18); }
int* g_colour_net_radpower() { return &d3d::global<int>(0x10039f18); }
void*& g_colour_net_picture() { return d3d::global<void*>(0x10039708); }
int& g_colour_net_sample() { return d3d::global<int>(0x1003970c); }
int& g_colour_net_length() { return d3d::global<int>(0x10039710); }

// Display-Kontext des Anzeigeobjekts: [[obj + 0x74] + 8].
uint8_t* display_of(void* obj) { return at<uint8_t*>(at<void*>(obj, 0x74), 8); }

}  // namespace

// Gemeinsamer Rumpf mehrerer Exporte, die nur -1 liefern: SPPD_DrawIndexedPrimitive, SPPD_MaterialTouch,
// SPPD_MaterialUntouch, SPPD_PostRender, SPPD_SetBackground.
// FUNCTION: D3D 0x10003610
int __cdecl sppd_return_failure_10003610() { return -1; }
D3D_HOOK(0x10003610, sppd_return_failure_10003610, "83 c8 ff c3 90");

// FUNCTION: D3D 0x10002af0
void* __cdecl get_data_10037ce4_10002af0() { return g_data_10037ce4(); }
D3D_HOOK(0x10002af0, get_data_10037ce4_10002af0, "b8 e4 7c 03 10 c3");

// Gemeinsamer Rumpf der Exporte SPPD_PreRender und SPPD_VPSet: immer 1.
// FUNCTION: D3D 0x10003800
int __cdecl sppd_return_success_10003800() { return 1; }
D3D_HOOK(0x10003800, sppd_return_success_10003800, "b8 01 00 00 00 c3");

// Aktueller der beiden Debug-Info-Einträge.
// FUNCTION: D3D 0x10002010
void* __cdecl debug_info_current_10002010() { return g_debug_info() + g_debug_info_index() * 0x118; }
D3D_HOOK(0x10002010, debug_info_current_10002010, "8b 0d 44 72 03 10");

// Export SPPD_SetLowResEffectTextureState: setzt [display + 0x1bc], gibt den alten Wert zurück.
// FUNCTION: D3D 0x10002f90
uint32_t __cdecl set_low_res_effect_texture_state_10002f90(void* obj, uint32_t value) {
    uint32_t& field = at<uint32_t>(display_of(obj), 0x1bc);
    const uint32_t old = field;
    field = value;
    return old;
}
D3D_HOOK(0x10002f90, set_low_res_effect_texture_state_10002f90, "8b 44 24 04 8b 54 24 08");

// Export SPPD_SetLowResTextureState: setzt [display + 0x1b8], gibt den alten Wert zurück.
// FUNCTION: D3D 0x10002fb0
uint32_t __cdecl set_low_res_texture_state_10002fb0(void* obj, uint32_t value) {
    uint32_t& field = at<uint32_t>(display_of(obj), 0x1b8);
    const uint32_t old = field;
    field = value;
    return old;
}
D3D_HOOK(0x10002fb0, set_low_res_texture_state_10002fb0, "8b 44 24 04 8b 54 24 08");

// Export SPPD_EnableLayer: Ebene layer (Zeiger in [display + 0x13c + 4 * layer]) bekommt +0xc = enable.
// EAX beim RET ist der Ebenenzeiger (oder 0).
// FUNCTION: D3D 0x100030e0
void* __cdecl enable_layer_100030e0(void* obj, int layer, uint32_t enable) {
    void* entry = at<void*>(display_of(obj), 0x13c + layer * 4);
    if (entry) at<uint32_t>(entry, 0xc) = enable;
    return entry;
}
D3D_HOOK(0x100030e0, enable_layer_100030e0, "8b 44 24 04 8b 48 74");

// Export SPPD_GetRenderState: die ersten 0x18 Dwords des Render-Zustands nach out.
// FUNCTION: D3D 0x10003d80
int __cdecl get_render_state_10003d80(uint32_t* out) {
    if (!out) return -1;
    std::memcpy(out, g_render_state(), 0x18 * 4);
    return 1;
}
D3D_HOOK(0x10003d80, get_render_state_10003d80, "57 8b 7c 24 08 85 ff");

// Export SPPD_GetSystemRenderState: 0x200 Dwords ab derselben Adresse nach out.
// FUNCTION: D3D 0x10003db0
int __cdecl get_system_render_state_10003db0(uint32_t* out) {
    if (!out) return -1;
    std::memcpy(out, g_render_state(), 0x200 * 4);
    return 1;
}
D3D_HOOK(0x10003db0, get_system_render_state_10003db0, "57 8b 7c 24 08 85 ff");

// Export SPPD_GetDebugInfo: der andere Debug-Info-Eintrag, (Index + 1) % 2 mit Vorzeichen wie im Original.
// FUNCTION: D3D 0x10002220
void* __cdecl get_debug_info_10002220() {
    const int slot = static_cast<int>(static_cast<uint32_t>(g_debug_info_index()) + 1u) % 2;
    return g_debug_info() + slot * 0x118;
}
D3D_HOOK(0x10002220, get_debug_info_10002220, "a1 44 72 03 10 40");

// Schreibt die drei unteren Bytes jedes Netzeintrags hintereinander nach out (768 Byte).
// FUNCTION: D3D 0x10007bc0
void __cdecl colour_net_write_map_10007bc0(uint8_t* out) {
    NetEntry* net = g_colour_net();
    for (int i = 0; i < 256; ++i) {
        for (int k = 0; k < 3; ++k) *out++ = static_cast<uint8_t>(net[i][k]);
    }
}
D3D_HOOK(0x10007bc0, colour_net_write_map_10007bc0, "8b 4c 24 04 56 57");

// Summe der (vorzeichenbehafteten) Zeichen der ersten bis zu 16 Zeichen, & 0x7ff. Aufrufer: SPPD_MaterialDestroy,
// SPPD_MaterialDestroyByName, SPPD_MaterialGet.
// FUNCTION: D3D 0x10007780
uint32_t __cdecl material_name_hash_10007780(const char* name) {
    uint32_t sum = 0;
    for (int i = 0; name[i] != 0 && i != 16; ++i) {
        sum += static_cast<uint32_t>(static_cast<int>(static_cast<signed char>(name[i])));
    }
    return sum & 0x7ff;
}
D3D_HOOK(0x10007780, material_name_hash_10007780, "8b 54 24 04 53 33 c9");

// 0x10003ed0 (DllMain der Original-DLL) bleibt bewusst original: der Lader ruft sie unter dem Loader-Lock, auch
// beim Prozessende; ein Sprung in unsere DLL brächte dort nur Risiko.

// Schiebt die drei Farbwerte jedes Netzeintrags um 4 nach rechts und setzt Feld 3 auf den Index.
// FUNCTION: D3D 0x10007b90
void __cdecl colour_net_unbias_10007b90() {
    NetEntry* net = g_colour_net();
    for (int i = 0; i < 256; ++i) {
        for (int k = 0; k < 3; ++k) net[i][k] >>= 4;
        net[i][3] = i;
    }
}
D3D_HOOK(0x10007b90, colour_net_unbias_10007b90, "56 57 33 f6 b9 14 87 03 10");

// BeginScene des Geräts in +0x35c (IDirect3DDevice7, Vtable +0x14), wenn +0x1ac == 1; merkt die Szene in +0x1b4.
// Aufrufer: SPPD_BeginScene.
// FUNCTION: D3D 0x10004320
int __cdecl device_begin_scene_10004320(void* ctx) {
    if (at(ctx, 0x1ac) == 1) {
        if (vcall(at<void*>(ctx, 0x35c), 0x14) < 0) return -1;
        at(ctx, 0x1b4) = 1;
    }
    return 1;
}
D3D_HOOK(0x10004320, device_begin_scene_10004320, "56 8b 74 24 08 83 be ac 01 00 00 01");

// Sucht in der Modusliste des globalen Display-Kontexts (+0x388, verkettet über +0) den Eintrag mit
// Breite, Höhe und Farbtiefe (+4, +8, +0xc).
// FUNCTION: D3D 0x100066c0
uint32_t* __cdecl display_mode_find_100066c0(uint32_t width, uint32_t height, uint32_t bpp) {
    for (uint32_t* mode = at<uint32_t*>(g_display_context(), 0x388); mode;
         mode = reinterpret_cast<uint32_t*>(mode[0])) {
        if (mode[1] == width && mode[2] == height && mode[3] == bpp) return mode;
    }
    return nullptr;
}
D3D_HOOK(0x100066c0, display_mode_find_100066c0, "a1 ec 80 03 10 56");

// IDirectDraw7::SetDisplayMode (Vtable +0x54) mit Breite, Höhe, Farbtiefe aus +0x1c4/+0x1c8/+0x1cc; Ergebnis nach
// 0x10037ee4, Rückgabe immer 1.
// FUNCTION: D3D 0x10005000
int __cdecl set_display_mode_10005000(void* ctx) {
    g_last_result() = vcall(at<void*>(ctx, 0x354), 0x54, at<uint32_t>(ctx, 0x1c4), at<uint32_t>(ctx, 0x1c8),
                            at<uint32_t>(ctx, 0x1cc), 0u, 0u);
    return 1;
}
D3D_HOOK(0x10005000, set_display_mode_10005000, "8b 44 24 04 56 6a 00");

// Liste +0x398 des globalen Display-Kontexts: Eintrag mit +0x2c == 1 und größtem +0x24 (vorzeichenlos), sonst 0.
// Keine Nebenwirkung, Ergebnis nur in EAX.
// FUNCTION: D3D 0x100069e0
uint32_t* __cdecl list398_pick_max_100069e0() {
    uint32_t* best = nullptr;
    for (uint32_t* e = at<uint32_t*>(g_display_context(), 0x398); e; e = reinterpret_cast<uint32_t*>(e[0])) {
        if ((!best || e[9] > best[9]) && e[11] == 1) best = e;
    }
    return best;
}
D3D_HOOK(0x100069e0, list398_pick_max_100069e0, "8b 0d ec 80 03 10 33 c0");

// Liste +0x398: erster Eintrag mit +0x2c != 0 und +0x10 == ctx+0x1d0, nach +0x39c; 1, wenn gefunden.
// FUNCTION: D3D 0x10005480
int __cdecl list398_select_10005480(void* ctx) {
    uint32_t* e = at<uint32_t*>(ctx, 0x398);
    for (; e; e = reinterpret_cast<uint32_t*>(e[0])) {
        if (e[11] != 0 && e[4] == at<uint32_t>(ctx, 0x1d0)) break;
    }
    at<uint32_t*>(ctx, 0x39c) = e;
    return e != nullptr;
}
D3D_HOOK(0x10005480, list398_select_10005480, "8b 4c 24 04 56 8b 81 98 03 00 00");

// EndScene (Vtable +0x18), wenn +0x1ac == 1 und eine Szene offen ist (+0x1b4 == 1). Aufrufer: SPPD_EndScene.
// FUNCTION: D3D 0x10004360
int __cdecl device_end_scene_10004360(void* ctx) {
    if (at(ctx, 0x1ac) == 1 && at(ctx, 0x1b4) == 1) {
        if (vcall(at<void*>(ctx, 0x35c), 0x18) < 0) return -1;
        at(ctx, 0x1b4) = 0;
    }
    return 1;
}
D3D_HOOK(0x10004360, device_end_scene_10004360, "56 8b 74 24 08 83 be ac 01 00 00 01");

// Farbtiefe in Bit -> DDBD_-Flag. Sprungtabelle 0x100043e8/0x10004408 aus der DLL gelesen: 1, 2, 4, 8, 16, 24, 32
// auf 0x4000 bis 0x100, alles andere 0.
// FUNCTION: D3D 0x100043a0
uint32_t __cdecl bpp_to_ddbd_100043a0(int bpp) {
    switch (bpp) {
        case 1: return 0x4000;
        case 2: return 0x2000;
        case 4: return 0x1000;
        case 8: return 0x800;
        case 16: return 0x400;
        case 24: return 0x200;
        case 32: return 0x100;
        default: return 0;
    }
}
D3D_HOOK(0x100043a0, bpp_to_ddbd_100043a0, "8b 44 24 04 48 83 f8 1f");

// Modusliste +0x388: Eintrag mit +0x1c4/+0x1c8/+0x1cc des Kontexts nach +0x38c; 1, wenn gefunden.
// FUNCTION: D3D 0x10004b30
int __cdecl display_mode_select_10004b30(void* ctx) {
    for (uint32_t* mode = at<uint32_t*>(ctx, 0x388); mode; mode = reinterpret_cast<uint32_t*>(mode[0])) {
        if (mode[3] == at<uint32_t>(ctx, 0x1cc) && mode[2] == at<uint32_t>(ctx, 0x1c8) &&
            mode[1] == at<uint32_t>(ctx, 0x1c4)) {
            at<uint32_t*>(ctx, 0x38c) = mode;
            return 1;
        }
    }
    return 0;
}
D3D_HOOK(0x10004b30, display_mode_select_10004b30, "8b 4c 24 04 56 57");

// Export SPPD_ClearScreen: Flags aus vp+0x34 (0x20 Ziel, 0x10 Z-Puffer, 0x40 Stencil), Farbe vp+0x58,
// IDirect3DDevice7::Clear (Vtable +0x28) mit z = 1.0. Ergebnis nach 0x10037ee4; 1 bei Erfolg, sonst -1.
// FUNCTION: D3D 0x100035a0
int __cdecl clear_screen_100035a0(void* vp, void* obj) {
    if (!vp || !obj) return -1;
    void* display = at<void*>(obj, 0x30);
    const uint32_t mode = at<uint32_t>(vp, 0x34);
    uint32_t flags = 0;
    if (mode & 0x20) flags = 1;
    if (mode & 0x10) flags |= 2;
    if (mode & 0x40) flags |= 4;
    if (!flags) return -1;
    const HRESULT hr = vcall(at<void*>(display, 0x35c), 0x28, 0u, static_cast<void*>(nullptr), flags,
                             at<uint32_t>(vp, 0x58), 1.0f, 0u);
    g_last_result() = hr;
    return hr >= 0 ? 1 : -1;
}
D3D_HOOK(0x100035a0, clear_screen_100035a0, "8b 54 24 04 56 57 83 cf ff");

// Setzt die Eingabe (Bild, Länge, Abtastschritt) und startet das Netz: Bias 0, Häufigkeit 0x100, die drei
// Farbwerte von Eintrag i auf (i << 12) / 256.
// FUNCTION: D3D 0x10007b20
void __cdecl colour_net_init_10007b20(void* picture, int length, int sample) {
    g_colour_net_picture() = picture;
    g_colour_net_length() = length;
    int* bias = g_colour_net_bias();
    for (int i = 0; i < 256; ++i) bias[i] = 0;
    g_colour_net_sample() = sample;
    int* freq = g_colour_net_freq();
    for (int i = 0; i < 256; ++i) freq[i] = 0x100;
    NetEntry* net = g_colour_net();
    for (int i = 0; i < 256; ++i) {
        const int v = (i << 12) / 256;
        net[i][2] = v;
        net[i][1] = v;
        net[i][0] = v;
    }
}
D3D_HOOK(0x10007b20, colour_net_init_10007b20, "8b 44 24 04 8b 4c 24 08");

// Export SPPD_GetDisplayMode: index-ter Modus der Modusliste (bei only_flagged == 1 nur Einträge mit +0x10 == 1)
// als Breite, Höhe, Farbtiefe und display+0x1d4 nach out. Rückgabe out, oder 0 ohne Treffer.
// FUNCTION: D3D 0x10003f00
uint32_t* __cdecl get_display_mode_10003f00(void* obj, int index, uint32_t* out, int only_flagged) {
    uint8_t* display = display_of(obj);
    int n = 0;
    for (uint32_t* mode = at<uint32_t*>(display, 0x388); mode; mode = reinterpret_cast<uint32_t*>(mode[0])) {
        const bool counts = only_flagged != 1 || mode[4] == 1;
        if (n == index && counts) {
            out[0] = mode[1];
            out[1] = mode[2];
            out[2] = mode[3];
            out[3] = at<uint32_t>(display, 0x1d4);
            return out;
        }
        if (counts) ++n;
    }
    return nullptr;
}
D3D_HOOK(0x10003f00, get_display_mode_10003f00, "8b 44 24 04 53 56");

// Liste +0x390: Eintrag, dessen 16 Byte bei +0xf8 gleich ctx+0x180 sind; sonst der erste, dessen 16 Byte dann nach
// ctx+0x180 kopiert werden. Ergebnis nach +0x394, Rückgabe 1 (leere Liste stürzt wie im Original ab).
// FUNCTION: D3D 0x10004f00
int __cdecl list390_select_by_guid_10004f00(void* ctx) {
    uint8_t* key = &at<uint8_t>(ctx, 0x180);
    uint8_t* e = at<uint8_t*>(ctx, 0x390);
    for (; e; e = at<uint8_t*>(e, 0)) {
        if (std::memcmp(e + 0xf8, key, 16) == 0) break;
    }
    if (!e) {
        e = at<uint8_t*>(ctx, 0x390);
        std::memcpy(key, e + 0xf8, 16);
    }
    at<uint8_t*>(ctx, 0x394) = e;
    return 1;
}
D3D_HOOK(0x10004f00, list390_select_by_guid_10004f00, "53 8b 5c 24 08 55 56");

// Zieht Eintrag i um alpha/1024 zu (b, g, r) hin (Division mit Vorzeichen, Richtung 0).
// FUNCTION: D3D 0x10007ee0
void __cdecl colour_net_alter_single_10007ee0(int alpha, int i, int b, int g, int r) {
    int* n = g_colour_net()[i];
    n[0] -= mul(n[0] - b, alpha) / 1024;
    n[1] -= mul(n[1] - g, alpha) / 1024;
    n[2] -= mul(n[2] - r, alpha) / 1024;
}
D3D_HOOK(0x10007ee0, colour_net_alter_single_10007ee0, "8b 4c 24 08 8b 54 24 0c");

// Stellt verlorene Oberflächen in +0x364/+0x368/+0x36c wieder her (IsLost +0x60 == DDERR_SURFACELOST, dann
// Restore +0x6c), nur wenn +0x1ac == 1. Aufrufer: SPPD_BeginScene. Immer 1.
// FUNCTION: D3D 0x10004280
int __cdecl restore_lost_surfaces_10004280(void* ctx) {
    if (at(ctx, 0x1ac) == 1) {
        for (int offset = 0x364; offset <= 0x36c; offset += 4) {
            void* surface = at<void*>(ctx, offset);
            if (surface && vcall(surface, 0x60) == static_cast<HRESULT>(0x887601c2)) {
                vcall(at<void*>(ctx, offset), 0x6c);
            }
        }
    }
    return 1;
}
D3D_HOOK(0x10004280, restore_lost_surfaces_10004280, "56 8b 74 24 08 83 be ac 01 00 00 01");

// Zeichenfläche: im Fenster (+0x1a0 == 0) Ursprung des Client-Bereichs (+0x3b4, POINT) und dessen Größe
// (+0x3a4/+0x3a8) aus dem Fenster +0x370, sonst Ursprung 0 und Größe aus +0x1c4/+0x1c8. Immer 1.
// FUNCTION: D3D 0x10004e20
int __cdecl update_client_area_10004e20(void* ctx) {
    at(ctx, 0x3b8) = 0;
    if (at(ctx, 0x1a0) == 0) {
        POINT* origin = &at<POINT>(ctx, 0x3b4);
        origin->x = 0;
        ClientToScreen(at<HWND>(ctx, 0x370), origin);
        RECT rc{};
        GetClientRect(at<HWND>(ctx, 0x370), &rc);
        at(ctx, 0x3a4) = rc.right;
        at(ctx, 0x3a8) = rc.bottom;
        return 1;
    }
    at(ctx, 0x3b4) = 0;
    at(ctx, 0x3a4) = at(ctx, 0x1c4);
    at(ctx, 0x3a8) = at(ctx, 0x1c8);
    return 1;
}
D3D_HOOK(0x10004e20, update_client_area_10004e20, "83 ec 10 33 c9 56");

// Export SPPD_VPGet: 13 Dwords nach out: Breite und Höhe von rect, [2] (im Original nie gesetzt, siehe unten),
// rect.x0 + off.x, off.y + rect.y0, off (2), rect (4), 1, display des Objekts in obj+0x50.
// FUNCTION: D3D 0x10003770
void __cdecl vp_get_10003770(float* out, void* obj, const float* rect, const float* offset) {
    uint32_t bits[13];
    const float width = rect[2] - rect[0];
    const float height = rect[3] - rect[1];
    const float x = rect[0] + offset[0];
    const float y = offset[1] + rect[1];
    std::memcpy(&bits[0], &width, 4);
    std::memcpy(&bits[1], &height, 4);
    std::memcpy(&bits[3], &x, 4);
    std::memcpy(&bits[4], &y, 4);
    std::memcpy(&bits[5], offset, 8);
    std::memcpy(&bits[7], rect, 16);
    bits[11] = 1;
    bits[12] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(display_of(at<void*>(obj, 0x50))));
    // Das Original kopiert in out[2] ungesetzten Stapelinhalt; hier bleibt out[2] unverändert.
    std::memcpy(out, &bits[0], 8);
    std::memcpy(out + 3, &bits[3], 10 * 4);
}
D3D_HOOK(0x10003770, vp_get_10003770, "83 ec 34 8b 44 24 3c");

// Nächster Eintrag zu (b, g, r) nach Summe der Beträge, und der beste nach Abstand minus Bias >> 12. Häufigkeit
// und Bias aller Einträge altern (>> 10), der nächste bekommt Häufigkeit + 0x40 und Bias - 0x10000.
// Rückgabe: Index des besten nach Bias.
// FUNCTION: D3D 0x10007e00
int __cdecl colour_net_contest_10007e00(int b, int g, int r) {
    NetEntry* net = g_colour_net();
    int* freq = g_colour_net_freq();
    int* bias = g_colour_net_bias();
    int bestd = 0x7fffffff, bestbiasd = 0x7fffffff;
    int bestpos = -1, bestbiaspos = -1;
    for (int i = 0; i < 256; ++i) {
        int dist = net[i][0] - b;
        if (dist < 0) dist = -dist;
        int a = net[i][1] - g;
        if (a < 0) a = -a;
        dist += a;
        a = net[i][2] - r;
        if (a < 0) a = -a;
        dist += a;
        if (dist < bestd) {
            bestd = dist;
            bestpos = i;
        }
        const int biasdist = dist - (bias[i] >> 12);
        if (biasdist < bestbiasd) {
            bestbiasd = biasdist;
            bestbiaspos = i;
        }
        const int betafreq = freq[i] >> 10;
        freq[i] -= betafreq;
        bias[i] += betafreq << 10;
    }
    freq[bestpos] += 0x40;
    bias[bestpos] += static_cast<int>(0xffff0000u);
    return bestbiaspos;
}
D3D_HOOK(0x10007e00, colour_net_contest_10007e00, "83 ec 0c 53 55 56");

// Sucht ab dem Index für g nach oben und unten den Eintrag mit kleinster Summe der Beträge zu (b, g, r)
// (Startschranke 1000) und gibt dessen Feld 3 zurück, -1 ohne Treffer.
// FUNCTION: D3D 0x10007d00
int __cdecl colour_net_search_10007d00(int b, int g, int r) {
    NetEntry* net = g_colour_net();
    int bestd = 1000, best = -1;
    int i = g_colour_net_index()[g];
    int j = i - 1;
    while (i < 256 || j >= 0) {
        if (i < 256) {
            const int* p = net[i];
            int dist = p[1] - g;
            if (dist >= bestd) {
                i = 256;
            } else {
                ++i;
                if (dist < 0) dist = -dist;
                int a = p[0] - b;
                if (a < 0) a = -a;
                dist += a;
                if (dist < bestd) {
                    a = p[2] - r;
                    if (a < 0) a = -a;
                    dist += a;
                    if (dist < bestd) {
                        bestd = dist;
                        best = p[3];
                    }
                }
            }
        }
        if (j >= 0) {
            const int* p = net[j];
            int dist = g - p[1];
            if (dist >= bestd) {
                j = -1;
            } else {
                --j;
                if (dist < 0) dist = -dist;
                int a = p[0] - b;
                if (a < 0) a = -a;
                dist += a;
                if (dist < bestd) {
                    a = p[2] - r;
                    if (a < 0) a = -a;
                    dist += a;
                    if (dist < bestd) {
                        bestd = dist;
                        best = p[3];
                    }
                }
            }
        }
    }
    return best;
}
D3D_HOOK(0x10007d00, colour_net_search_10007d00, "51 8b 44 24 0c 53 55 56");

// Grundzustand des Geräts +0x35c per SetRenderState (Vtable +0x50): Nebel an (Farbe 0xca6138, Start 0.0, Ende und
// Dichte 0.3), Alpha-Blending, Culling, Z-Puffer nur bei Modus +0x394 -> +0x114 == 1, weitere Zustände. Immer 1.
// FUNCTION: D3D 0x100058d0
int __cdecl set_default_render_states_100058d0(void* ctx) {
    void* device = at<void*>(ctx, 0x35c);
    const auto set = [device](uint32_t state, uint32_t value) { vcall(device, 0x50, state, value); };
    set(0x1c, 1);
    set(0x23, 0);
    set(0x22, 0xca6138);
    set(0x24, 0);           // 0.0f
    set(0x25, 0x3e99999a);  // 0.3f
    set(0x26, 0x3e99999a);  // 0.3f
    set(0x1b, 1);
    set(0x16, 1);
    set(0x07, 0);
    if (at(at<void*>(ctx, 0x394), 0x114) == 1) set(0x07, 1);
    set(0x0e, 1);
    set(0x17, 4);
    set(0x2f, 0);
    set(0x88, 0);
    set(0x89, 0);
    set(0x8a, 0);
    return 1;
}
D3D_HOOK(0x100058d0, set_default_render_states_100058d0, "83 ec 08 56 57 8b 7c 24 14");

// Sortiert das Netz nach Feld 1 (Auswahl des Kleinsten, Tausch ganzer Einträge) und baut die Indextabelle
// 0x10039b18 für jeden Wert 0 bis 255.
// FUNCTION: D3D 0x10007bf0
void __cdecl colour_net_build_index_10007bf0() {
    NetEntry* net = g_colour_net();
    int* index = g_colour_net_index();
    int previouscol = 0, startpos = 0;
    for (int i = 0; i < 256; ++i) {
        int smallpos = i;
        int smallval = net[i][1];
        for (int j = i + 1; j < 256; ++j) {
            if (net[j][1] < smallval) {
                smallpos = j;
                smallval = net[j][1];
            }
        }
        if (i != smallpos) {
            for (int k = 0; k < 4; ++k) {
                const int t = net[smallpos][k];
                net[smallpos][k] = net[i][k];
                net[i][k] = t;
            }
        }
        if (smallval != previouscol) {
            index[previouscol] = (startpos + i) >> 1;
            for (int j = previouscol + 1; j < smallval; ++j) index[j] = i;
            previouscol = smallval;
            startpos = i;
        }
    }
    index[previouscol] = (startpos + 255) >> 1;
    for (int j = previouscol + 1; j < 256; ++j) index[j] = 255;
}
D3D_HOOK(0x10007bf0, colour_net_build_index_10007bf0, "83 ec 0c 53 55 33 c0");

// Zieht die Nachbarn von Eintrag i im Radius rad zu (b, g, r) hin, Gewicht aus der Radiustabelle 0x10039f18
// (ab Element 1), Division durch 2^18 mit Vorzeichen.
// FUNCTION: D3D 0x10007f60
void __cdecl colour_net_alter_neighbours_10007f60(int rad, int i, int b, int g, int r) {
    NetEntry* net = g_colour_net();
    int lo = i - rad;
    if (lo < -1) lo = -1;
    int hi = i + rad;
    if (hi > 256) hi = 256;
    int j = i + 1;
    int k = i - 1;
    const int* q = g_colour_net_radpower();
    while (j < hi || k > lo) {
        const int a = *++q;
        if (j < hi) {
            int* p = net[j];
            p[0] -= mul(p[0] - b, a) / 0x40000;
            p[1] -= mul(p[1] - g, a) / 0x40000;
            p[2] -= mul(p[2] - r, a) / 0x40000;
            ++j;
        }
        if (k > lo) {
            int* p = net[k];
            p[0] -= mul(p[0] - b, a) / 0x40000;
            p[1] -= mul(p[1] - g, a) / 0x40000;
            p[2] -= mul(p[2] - r, a) / 0x40000;
            --k;
        }
    }
}
D3D_HOOK(0x10007f60, colour_net_alter_neighbours_10007f60, "83 ec 0c 8b 4c 24 14");

namespace {
// HRESULT -> Text in der Original-DLL. Erzeugt aus den Vergleichen und den sechs Sprungtabellen von 0x10002250
// (Bytes der DLL nachgerechnet, mit dem Decompilat abgeglichen: 114 Fälle gleich, dazu 0, E_OUTOFMEMORY wie
// DDERR_OUTOFMEMORY und Fall 0x8876017c).
struct DxErrorText {
    uint32_t hr;
    uint32_t text;
};
constexpr DxErrorText kDxErrorTexts[] = {
    {0x00000000, 0x10025074}, {0x80004001, 0x10026d08}, {0x80004005, 0x10026d20}, {0x8007000e, 0x10026d34},
    {0x80070057, 0x10026cc0}, {0x88760005, 0x10026c1c}, {0x8876000a, 0x10026c44}, {0x88760014, 0x10026c80},
    {0x88760028, 0x10026bf4}, {0x88760037, 0x10026bac}, {0x8876005a, 0x10026b68}, {0x8876005f, 0x10026b14},
    {0x88760064, 0x10026ad0}, {0x8876006e, 0x10026a9c}, {0x88760078, 0x10026a68}, {0x88760082, 0x10026a20},
    {0x88760091, 0x100269f4}, {0x88760096, 0x100269d0}, {0x887600a0, 0x10026980}, {0x887600aa, 0x10026964},
    {0x887600b4, 0x100268f8}, {0x887600cd, 0x100268e0}, {0x887600d2, 0x10026878}, {0x887600d4, 0x10026788},
    {0x887600d7, 0x1002684c}, {0x887600dc, 0x100267e4}, {0x887600e1, 0x10026718}, {0x887600e6, 0x100266e8},
    {0x887600f0, 0x100266cc}, {0x887600fa, 0x10026674}, {0x887600ff, 0x10026654}, {0x88760104, 0x100265f4},
    {0x88760118, 0x10026584}, {0x88760122, 0x10026524}, {0x88760136, 0x100264c8}, {0x8876013c, 0x1002645c},
    {0x8876013d, 0x100263e4}, {0x88760140, 0x10026384}, {0x8876014a, 0x1002631c}, {0x8876014f, 0x100262a4},
    {0x88760154, 0x10026244}, {0x8876015e, 0x100261c4}, {0x88760168, 0x10026174}, {0x8876017c, 0x10026d34},
    {0x8876017e, 0x10026140}, {0x88760180, 0x10026100}, {0x88760183, 0x1002606c}, {0x88760190, 0x100260d0},
    {0x8876019a, 0x10026020}, {0x887601a4, 0x10025fc8}, {0x887601ae, 0x10025f64}, {0x887601b8, 0x10025f28},
    {0x887601c2, 0x10025e80}, {0x887601cc, 0x10025e58}, {0x887601d6, 0x10025e28}, {0x887601e0, 0x10025dd0},
    {0x887601ea, 0x10025da0}, {0x887601fe, 0x10025d68}, {0x88760208, 0x10025d20}, {0x88760219, 0x10025d00},
    {0x8876021c, 0x100254c0}, {0x88760230, 0x10025428}, {0x88760231, 0x100259d4}, {0x88760232, 0x10025b6c},
    {0x88760233, 0x10025868}, {0x88760234, 0x1002556c}, {0x88760235, 0x10025844}, {0x88760236, 0x10025534},
    {0x88760237, 0x10025bc8}, {0x88760238, 0x1002591c}, {0x88760239, 0x100257dc}, {0x8876023a, 0x10025a28},
    {0x8876023b, 0x10025a98}, {0x8876023c, 0x10025728}, {0x8876023d, 0x100256f4}, {0x8876023e, 0x10025ca4},
    {0x8876023f, 0x1002594c}, {0x88760240, 0x100258d0}, {0x88760241, 0x100255a4}, {0x88760242, 0x10025758},
    {0x88760243, 0x1002596c}, {0x88760244, 0x100256ac}, {0x88760245, 0x10025b14}, {0x88760246, 0x10025668},
    {0x88760247, 0x10025c28}, {0x88760248, 0x100255e8}, {0x88760249, 0x10025c7c}, {0x8876024a, 0x100258f0},
    {0x8876024b, 0x10025470}, {0x8876024c, 0x100253d8}, {0x8876024d, 0x100253a0}, {0x887602bc, 0x10025388},
    {0x887602bd, 0x10025370}, {0x887602c6, 0x1002531c}, {0x887602c7, 0x100252fc}, {0x887602c8, 0x100252e0},
    {0x887602c9, 0x100252c0}, {0x887602ca, 0x10025358}, {0x887602cb, 0x1002533c}, {0x887602cc, 0x100252a8},
    {0x887602cd, 0x10025288}, {0x887602d0, 0x1002526c}, {0x887602d1, 0x1002524c}, {0x887602d2, 0x1002522c},
    {0x887602d3, 0x10025210}, {0x887602d4, 0x100251bc}, {0x887602d5, 0x100251a0}, {0x887602d7, 0x100251dc},
    {0x887602d8, 0x100251f4}, {0x887602da, 0x10025180}, {0x887602db, 0x10025160}, {0x887602dc, 0x10025140},
    {0x887602de, 0x10025120}, {0x887602e4, 0x10025100}, {0x887602e5, 0x100250e0}, {0x887602e6, 0x100250c0},
    {0x887602ee, 0x100250a4},
};
}  // namespace

// Text zu einem DirectDraw/Direct3D-Fehlercode (Zeiger in die Daten der Original-DLL), sonst
// "Unrecognized error value." (0x10025088). 18 Aufrufer in der DLL.
// FUNCTION: D3D 0x10002250
const char* __cdecl dx_error_string_10002250(int hr) {
    for (const DxErrorText& e : kDxErrorTexts) {
        if (e.hr == static_cast<uint32_t>(hr)) return str(e.text);
    }
    return str(0x10025088);
}
D3D_HOOK(0x10002250, dx_error_string_10002250, "8b 44 24 04 3d 19 02 76 88");

// Ermittelt Plattform (1 Windows 9x, 2 NT) und DirectX-Version (0, 0x100 bis 0x700) durch Laden von DDRAW.DLL,
// DINPUT.DLL und Abfragen der Schnittstellen, wie GetDXVersion aus dem DirectX-SDK. Verhält sich wie das Original
// samt dessen Eigenheiten: FreeLibrary(NULL), wenn DDRAW.DLL fehlt; die per QueryInterface geholten
// Oberflächen-Schnittstellen werden nie freigegeben; kein CoUninitialize, wenn CoCreateInstance scheitert;
// NT ab Version 5 behält Plattform 2. Texte und GUIDs aus der Original-DLL. Aufrufer: 0x10006ec0.
// FUNCTION: D3D 0x10002b00
void __cdecl get_dx_version_10002b00(DWORD* version, DWORD* platform) {
    void* ddraw = nullptr;
    void* surface = nullptr;
    void* ddraw2 = nullptr;
    void* music = nullptr;
    void* surface3 = nullptr;
    void* ddraw7 = nullptr;
    void* surface4 = nullptr;
    OSVERSIONINFOA osvi;
    osvi.dwOSVersionInfoSize = 0x94;
#pragma warning(push)
#pragma warning(disable : 4996)  // GetVersionExA ist veraltet, das Original ruft es so
    if (!GetVersionExA(&osvi)) {
        *platform = 0;
        *version = 0;
        return;
    }
#pragma warning(pop)
    if (osvi.dwPlatformId == 2) {
        *platform = 2;
        if (osvi.dwMajorVersion < 4) {
            *version = 0;
            return;
        }
        if (osvi.dwMajorVersion == 4) {
            *version = 0x200;
            HMODULE dinput = LoadLibraryA(str(0x10026ed0));  // "DINPUT.DLL"
            if (!dinput) {
                OutputDebugStringA(str(0x10026eb0));
                return;
            }
            FARPROC create = GetProcAddress(dinput, str(0x10026e9c));  // "DirectInputCreateA"
            FreeLibrary(dinput);
            if (!create) {
                OutputDebugStringA(str(0x10026e74));
                return;
            }
            *version = 0x300;
            return;
        }
    } else {
        *platform = 1;
    }

    HMODULE dd = LoadLibraryA(str(0x10026e68));  // "DDRAW.DLL"
    if (!dd) {
        *version = 0;
        *platform = 0;
        FreeLibrary(nullptr);
        return;
    }
    using DirectDrawCreateFn = HRESULT(WINAPI*)(GUID*, void**, void*);
    auto create = reinterpret_cast<DirectDrawCreateFn>(GetProcAddress(dd, str(0x10026e54)));  // "DirectDrawCreate"
    if (!create) {
        *version = 0;
        *platform = 0;
        FreeLibrary(dd);
        OutputDebugStringA(str(0x10026e34));
        return;
    }
    if (create(nullptr, &ddraw, nullptr) < 0) {
        *version = 0;
        *platform = 0;
        FreeLibrary(dd);
        OutputDebugStringA(str(0x10026e1c));
        return;
    }
    *version = 0x100;
    if (vcall(ddraw, 0x00, &guid(0x100232d8), &ddraw2) < 0) {  // QueryInterface
        vcall<ULONG>(ddraw, 0x08);                              // Release
        FreeLibrary(dd);
        OutputDebugStringA(str(0x10026e04));
        return;
    }
    vcall<ULONG>(ddraw2, 0x08);
    *version = 0x200;
    HMODULE dinput = LoadLibraryA(str(0x10026ed0));
    if (!dinput) {
        OutputDebugStringA(str(0x10026eb0));
        vcall<ULONG>(ddraw, 0x08);
        FreeLibrary(dd);
        return;
    }
    if (!GetProcAddress(dinput, str(0x10026e9c))) {
        FreeLibrary(dinput);
        FreeLibrary(dd);
        vcall<ULONG>(ddraw, 0x08);
        OutputDebugStringA(str(0x10026e74));
        return;
    }
    *version = 0x300;
    FreeLibrary(dinput);

    uint32_t desc[0x1b] = {};  // DDSURFACEDESC, 0x6c Byte
    desc[0] = 0x6c;            // dwSize
    desc[1] = 1;               // DDSD_CAPS
    desc[0x1a] = 0x200;        // ddsCaps: DDSCAPS_PRIMARYSURFACE
    if (vcall(ddraw, 0x50, static_cast<HWND>(nullptr), DWORD{8}) < 0) {  // SetCooperativeLevel(NULL, DDSCL_NORMAL)
        vcall<ULONG>(ddraw, 0x08);
        FreeLibrary(dd);
        *version = 0;
        OutputDebugStringA(str(0x10026de8));
        return;
    }
    if (vcall(ddraw, 0x18, static_cast<void*>(desc), &surface, static_cast<void*>(nullptr)) < 0) {  // CreateSurface
        vcall<ULONG>(ddraw, 0x08);
        FreeLibrary(dd);
        *version = 0;
        OutputDebugStringA(str(0x10026dcc));
        return;
    }
    if (vcall(surface, 0x00, &guid(0x100232b8), &surface3) < 0) {
        vcall<ULONG>(ddraw, 0x08);
        FreeLibrary(dd);
        return;
    }
    *version = 0x500;
    if (vcall(surface, 0x00, &guid(0x100232a8), &surface4) < 0) {
        vcall<ULONG>(ddraw, 0x08);
        FreeLibrary(dd);
        return;
    }
    *version = 0x600;
    vcall<ULONG>(surface, 0x08);
    vcall<ULONG>(ddraw, 0x08);

    music = nullptr;
    CoInitialize(nullptr);
    if (CoCreateInstance(guid(0x10023238), nullptr, 1, guid(0x10023228), &music) < 0) {
        OutputDebugStringA(str(0x10026da8));
        FreeLibrary(dd);
        return;
    }
    *version = 0x601;
    vcall<ULONG>(music, 0x08);
    CoUninitialize();
    using DirectDrawCreateExFn = HRESULT(WINAPI*)(GUID*, void**, const GUID*, void*);
    auto create_ex =
        reinterpret_cast<DirectDrawCreateExFn>(GetProcAddress(dd, str(0x10026d94)));  // "DirectDrawCreateEx"
    if (create_ex && create_ex(nullptr, &ddraw7, &guid(0x100232c8), nullptr) >= 0) {
        *version = 0x700;
        vcall<ULONG>(ddraw7, 0x08);
    }
    FreeLibrary(dd);
}
D3D_HOOK(0x10002b00, get_dx_version_10002b00, "81 ec 1c 01 00 00 53 55 56");

namespace {
// Welle D2: Originalfunktionen (Namen wie in src/d3d/game/d3d_10.cpp) und Globals.
auto return_zero_10015910() { return d3d::orig<int __cdecl(int, int)>(0x10015910); }
auto list_init_10015e50() { return d3d::orig<int __cdecl(uint32_t*)>(0x10015e50); }
auto list_push_back_10015ec0() { return d3d::orig<int __cdecl(uint32_t*, uint32_t*)>(0x10015ec0); }
auto list_unlink_10015f00() { return d3d::orig<int __cdecl(uint32_t*)>(0x10015f00); }
auto list_is_empty_10015ff0() { return d3d::orig<int __cdecl(uint32_t*)>(0x10015ff0); }
auto list_first_10015fd0() { return d3d::orig<uint32_t __cdecl(uint32_t*)>(0x10015fd0); }
auto list_next_10015ea0() { return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t*)>(0x10015ea0); }
auto heap_alloc_10016510() { return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t)>(0x10016510); }
auto heap_free_10016620() { return d3d::orig<int __cdecl(uint32_t)>(0x10016620); }
auto str_compare_n_10016300() { return d3d::orig<int __cdecl(const char*, const char*, uint32_t)>(0x10016300); }
auto str_copy_n_10016290() { return d3d::orig<char* __cdecl(char*, const char*, uint32_t)>(0x10016290); }
auto mem_copy_backward_10016360() { return d3d::orig<uint8_t* __cdecl(uint8_t*, const uint8_t*, int)>(0x10016360); }
auto matrix_set_identity_10015a20() { return d3d::orig<uint32_t* __cdecl(uint32_t*)>(0x10015a20); }
auto colour_float4_to_argb_10015a60() { return d3d::orig<const float* __cdecl(const float*, uint32_t*)>(0x10015a60); }
auto vec3_transform_affine_10015c30() {
    return d3d::orig<void __cdecl(const float*, const float*, float*)>(0x10015c30);
}
auto vec3_transform_bias_10015ca0() {
    return d3d::orig<void __cdecl(const float*, const float*, float*)>(0x10015ca0);
}

char* g_data_10037140() { return &d3d::global<char>(0x10037140); }
uint32_t& g_10037248() { return d3d::global<uint32_t>(0x10037248); }
uint32_t& g_1003724c() { return d3d::global<uint32_t>(0x1003724c); }
uint8_t* g_debug_info_text_100374e0() { return &d3d::global<uint8_t>(0x100374e0); }  // 0x401 Byte je Eintrag
float& g_float_zero_100231b0() { return d3d::global<float>(0x100231b0); }
float* g_view_origin_10039fc0() { return &d3d::global<float>(0x10039fc0); }

// Clipping: Ebenen aus SPPD_SetRenderState (Anzahl 0x100baaac, Normalen 0x100bac6c je 3 floats, Abstände 0x100bb16c).
uint32_t& g_plane_count_100baaac() { return d3d::global<uint32_t>(0x100baaac); }
float* g_plane_normals_in_100bac6c() { return &d3d::global<float>(0x100bac6c); }
float* g_plane_dists_100bb16c() { return &d3d::global<float>(0x100bb16c); }
// Eintrag der Clip-Listen: Zeiger auf den Vertex und auf seine Farbe als vier floats.
struct ClipRef {
    uint32_t v;
    uint32_t col;
};
ClipRef* g_clip_list_a_10033528() { return &d3d::global<ClipRef>(0x10033528); }
ClipRef* g_clip_list_b_10032d28() { return &d3d::global<ClipRef>(0x10032d28); }
uint8_t* g_clip_new_verts_1002c928() { return &d3d::global<uint8_t>(0x1002c928); }  // neue Schnittpunkt-Vertices
float* g_clip_colours_10031d28() { return &d3d::global<float>(0x10031d28); }        // Farben, 4 floats je Vertex
float* g_clip_line_10033d28() { return &d3d::global<float>(0x10033d28); }           // Strecke: 2 x 3 floats

// Felder des System-Render-Zustands 0x100baa80 (0x200 Dwords, Index = (Adresse - 0x100baa80) / 4). Die Struktur,
// die SPPD_SetRenderState bekommt, hat in den ersten 0x18 Dwords dieselbe Aufteilung.
constexpr int kRsPlaneCount = 11;       // 0x100baaac
constexpr int kRsPlaneNormalsOut = 27;  // 0x100baaec, 32 x 3 floats
constexpr int kRsPlaneNormalsIn = 123;  // 0x100bac6c
constexpr int kRsPlanePointsIn = 219;   // 0x100badec
constexpr int kRsPlanePointsOut = 315;  // 0x100baf6c
constexpr int kRsPlaneDistsOut = 411;   // 0x100bb0ec
constexpr int kRsPlaneDistsIn = 443;    // 0x100bb16c
constexpr int kRsMatrixModel = 475;     // 0x100bb1ec, 4 x 4 floats
constexpr int kRsMatrixView = 491;      // 0x100bb22c
constexpr int kRsRgb = 507;             // 0x100bb26c
constexpr int kRsAlpha = 508;           // 0x100bb270
constexpr int kRsCameraPos = 509;       // 0x100bb274

uint32_t u32(const void* p) { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p)); }
float* fptr(uint32_t a) { return reinterpret_cast<float*>(static_cast<uintptr_t>(a)); }
uint32_t* uptr(uint32_t a) { return reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(a)); }
uint32_t& w(uint32_t addr, int offset) { return *reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(addr) + offset); }

// Farbe BGRA (4 Bytes) als floats R, G, B, A (FILD, FSTP: exakt).
void bgra_to_floats(const uint8_t* c, float* col) {
    col[0] = static_cast<float>(c[2]);
    col[1] = static_cast<float>(c[1]);
    col[2] = static_cast<float>(c[0]);
    col[3] = static_cast<float>(c[3]);
}

// *out = ((n[1] * p[1]) + (p[0] * n[0])) + (p[2] * n[2]) - *d, Kette im Register, eine Rundung beim FSTP.
// Abstand eines Vertex (p = Vertex + 8) zur Ebene in 0x10001320 und 0x10001700.
__declspec(naked) void __cdecl plane_dist_x87(const float* /*p*/, const float* /*n*/, const float* /*d*/,
                                              float* /*out*/) {
    __asm {
        mov eax, [esp + 4]
        mov ecx, [esp + 8]
        mov edx, [esp + 0xc]
        fld dword ptr [ecx + 4]
        fmul dword ptr [eax + 4]
        fld dword ptr [eax]
        fmul dword ptr [ecx]
        faddp st(1), st
        fld dword ptr [eax + 8]
        fmul dword ptr [ecx + 8]
        faddp st(1), st
        fsub dword ptr [edx]
        mov edx, [esp + 0x10]
        fstp dword ptr [edx]
        ret
    }
}

// *out = *a / (*a - *b) (FLD, FSUB, FDIVR wie im Original), eine Rundung beim FSTP.
__declspec(naked) void __cdecl clip_t_x87(const float* /*a*/, const float* /*b*/, float* /*out*/) {
    __asm {
        mov eax, [esp + 4]
        mov ecx, [esp + 8]
        mov edx, [esp + 0xc]
        fld dword ptr [eax]
        fsub dword ptr [ecx]
        fdivr dword ptr [eax]
        fstp dword ptr [edx]
        ret
    }
}

// *out = (*c - *p) * *t + *p, eine Rundung beim FSTP (gleich FLD p, FSUBR c, FMUL t, FADD p im Original).
__declspec(naked) void __cdecl lerp_x87(const float* /*p*/, const float* /*c*/, const float* /*t*/, float* /*out*/) {
    __asm {
        mov eax, [esp + 4]
        mov ecx, [esp + 8]
        mov edx, [esp + 0xc]
        fld dword ptr [ecx]
        fsub dword ptr [eax]
        fmul dword ptr [edx]
        fadd dword ptr [eax]
        mov edx, [esp + 0x10]
        fstp dword ptr [edx]
        ret
    }
}

// Nebelwerte aus SPPD_SetRenderState: in = 0x100baa84 (vier floats a, b, c, d), out = 0x100baae0:
// out[0] = (d - c) * (b / (b - a)) als Kette im Register, out[1] = c + out[0], out[2] = a * out[0].
__declspec(naked) void __cdecl fog_terms_x87(const float* /*in*/, float* /*out*/) {
    __asm {
        mov eax, [esp + 4]
        mov ecx, [esp + 8]
        fld dword ptr [eax + 4]
        fsub dword ptr [eax]
        fdivr dword ptr [eax + 4]
        fld dword ptr [eax + 0xc]
        fsub dword ptr [eax + 8]
        fmulp st(1), st
        fstp dword ptr [ecx]
        fld dword ptr [eax + 8]
        fadd dword ptr [ecx]
        fstp dword ptr [ecx + 4]
        fld dword ptr [eax]
        fmul dword ptr [ecx]
        fstp dword ptr [ecx + 8]
        ret
    }
}

// *out = ((a[0] * b[0]) + (a[1] * b[1])) + (a[2] * b[2]), Kette im Register.
__declspec(naked) void __cdecl dot3_012_x87(const float* /*a*/, const float* /*b*/, float* /*out*/) {
    __asm {
        mov eax, [esp + 4]
        mov ecx, [esp + 8]
        mov edx, [esp + 0xc]
        fld dword ptr [eax]
        fmul dword ptr [ecx]
        fld dword ptr [eax + 4]
        fmul dword ptr [ecx + 4]
        faddp st(1), st
        fld dword ptr [eax + 8]
        fmul dword ptr [ecx + 8]
        faddp st(1), st
        fstp dword ptr [edx]
        ret
    }
}

// *out = ((a[2] * b[2]) + (a[1] * b[1])) + (a[0] * b[0]), Kette im Register.
__declspec(naked) void __cdecl dot3_210_x87(const float* /*a*/, const float* /*b*/, float* /*out*/) {
    __asm {
        mov eax, [esp + 4]
        mov ecx, [esp + 8]
        mov edx, [esp + 0xc]
        fld dword ptr [eax + 8]
        fmul dword ptr [ecx + 8]
        fld dword ptr [eax + 4]
        fmul dword ptr [ecx + 4]
        faddp st(1), st
        fld dword ptr [eax]
        fmul dword ptr [ecx]
        faddp st(1), st
        fstp dword ptr [edx]
        ret
    }
}

// Rumpf der Ebenenschleife von 0x10001000 (0x100010f6 bis 0x100012b3) für eine Ebene, Globals als Zeiger:
// pts = Strecke A (pts[0..2]) und B (pts[3..5]), n = Normale, d = Abstand, zero = 0x100231b0, col = Farben von A
// (col[0..3]) und B (col[4..7]). dA und dB bleiben im Register, Fall = (dB < 0) * 2 | (dA < 0), NaN zählt als < 0.
// Fall 1 ersetzt A, Fall 2 B durch den Schnittpunkt, t = dA / (dA - dB) im Register (FDIVP ST2 als Bytes DE FA
// wie im Original); bei colour != 0 ebenso die Farben. Rückgabe: Fall (0 bis 3).
__declspec(naked) int __cdecl clip_line_plane_x87(float* /*pts*/, const float* /*n*/, const float* /*d*/,
                                                  const float* /*zero*/, float* /*col*/, int /*colour*/) {
    __asm {
        push ebx
        push esi
        push edi
        mov esi, [esp + 0x10]
        mov ebx, [esp + 0x14]
        mov eax, [esp + 0x18]
        mov edx, [esp + 0x1c]
        mov ecx, [esp + 0x20]
        lea edi, [ecx + 0x10]
        fld dword ptr [esi + 8]
        fmul dword ptr [ebx + 8]
        fld dword ptr [esi + 4]
        fmul dword ptr [ebx + 4]
        faddp st(1), st
        fld dword ptr [esi]
        fmul dword ptr [ebx]
        faddp st(1), st
        fsub dword ptr [eax]
        fld dword ptr [esi + 0x14]
        fmul dword ptr [ebx + 8]
        fld dword ptr [esi + 0x10]
        fmul dword ptr [ebx + 4]
        faddp st(1), st
        fld dword ptr [esi + 0xc]
        fmul dword ptr [ebx]
        faddp st(1), st
        fsub dword ptr [eax]
        fld st(1)
        fcomp dword ptr [edx]
        fnstsw ax
        xor ebx, ebx
        test ah, 1
        jz l_a_inside
        mov ebx, 1
    l_a_inside:
        fcom dword ptr [edx]
        fnstsw ax
        test ah, 1
        jz l_b_inside
        or ebx, 2
    l_b_inside:
        cmp ebx, 1
        je l_clip_a
        cmp ebx, 2
        je l_clip_b
        fstp st(0)
        fstp st(0)
        jmp l_done
    l_clip_b:
        fld st(1)
        fsub st, st(1)
        _emit 0xde
        _emit 0xfa
        fstp st(0)
        fld dword ptr [esi + 0xc]
        fsub dword ptr [esi]
        fmul st, st(1)
        fadd dword ptr [esi]
        fstp dword ptr [esi + 0xc]
        fld dword ptr [esi + 0x10]
        fsub dword ptr [esi + 4]
        fmul st, st(1)
        fadd dword ptr [esi + 4]
        fstp dword ptr [esi + 0x10]
        fld dword ptr [esi + 0x14]
        fsub dword ptr [esi + 8]
        fmul st, st(1)
        fadd dword ptr [esi + 8]
        fstp dword ptr [esi + 0x14]
        cmp dword ptr [esp + 0x24], 0
        je l_pop
        fld dword ptr [edi]
        fsub dword ptr [ecx]
        fmul st, st(1)
        fadd dword ptr [ecx]
        fstp dword ptr [edi]
        fld dword ptr [edi + 4]
        fsub dword ptr [ecx + 4]
        fmul st, st(1)
        fadd dword ptr [ecx + 4]
        fstp dword ptr [edi + 4]
        fld dword ptr [edi + 8]
        fsub dword ptr [ecx + 8]
        fmul st, st(1)
        fadd dword ptr [ecx + 8]
        fstp dword ptr [edi + 8]
        fld dword ptr [edi + 0xc]
        fsub dword ptr [ecx + 0xc]
        fmul st, st(1)
        fadd dword ptr [ecx + 0xc]
        fstp dword ptr [edi + 0xc]
        jmp l_pop
    l_clip_a:
        fld st(1)
        fsub st, st(1)
        _emit 0xde
        _emit 0xfa
        fstp st(0)
        fld dword ptr [esi + 0xc]
        fsub dword ptr [esi]
        fmul st, st(1)
        fadd dword ptr [esi]
        fstp dword ptr [esi]
        fld dword ptr [esi + 0x10]
        fsub dword ptr [esi + 4]
        fmul st, st(1)
        fadd dword ptr [esi + 4]
        fstp dword ptr [esi + 4]
        fld dword ptr [esi + 0x14]
        fsub dword ptr [esi + 8]
        fmul st, st(1)
        fadd dword ptr [esi + 8]
        fstp dword ptr [esi + 8]
        cmp dword ptr [esp + 0x24], 0
        je l_pop
        fld dword ptr [edi]
        fsub dword ptr [ecx]
        fmul st, st(1)
        fadd dword ptr [ecx]
        fstp dword ptr [ecx]
        fld dword ptr [edi + 4]
        fsub dword ptr [ecx + 4]
        fmul st, st(1)
        fadd dword ptr [ecx + 4]
        fstp dword ptr [ecx + 4]
        fld dword ptr [edi + 8]
        fsub dword ptr [ecx + 8]
        fmul st, st(1)
        fadd dword ptr [ecx + 8]
        fstp dword ptr [ecx + 8]
        fld dword ptr [edi + 0xc]
        fsub dword ptr [ecx + 0xc]
        fmul st, st(1)
        fadd dword ptr [ecx + 0xc]
        fstp dword ptr [ecx + 0xc]
    l_pop:
        fstp st(0)
    l_done:
        mov eax, ebx
        pop edi
        pop esi
        pop ebx
        ret
    }
}

// Schnittpunkt der Kante prev -> cur mit t (float im Speicher): Position (+8..+0x10) nach newv.
void clip_lerp_position(uint32_t prev, uint32_t cur, const float* t, uint32_t newv) {
    for (int k = 0; k < 3; ++k) lerp_x87(fptr(prev + 8) + k, fptr(cur + 8) + k, t, fptr(newv + 8) + k);
}

}  // namespace

// Export SPPD_StreamSurfacePause: reicht beide Argumente an 0x10015910 weiter (liefert immer 0).
// FUNCTION: D3D 0x10003060
int __cdecl stream_surface_pause_10003060(int a, int b) { return return_zero_10015910()(a, b); }
D3D_HOOK(0x10003060, stream_surface_pause_10003060, "8b 44 24 08 8b 4c 24 04");

// Reserviert size + 9 Byte im Textpuffer des Debug-Info-Eintrags (0x401 Byte je Eintrag ab 0x100374e0, Index des
// Eintrags in +0, belegt in +0x114) und hängt den Block an die Liste +0x10c. 0, wenn er nicht mehr in 0x400 Byte
// passt (Vergleich mit Vorzeichen). Aufrufer: 0x10002110.
// FUNCTION: D3D 0x100020b0
uint8_t* __cdecl debug_info_alloc_100020b0(uint8_t* info, int size) {
    const uint32_t need = static_cast<uint32_t>(size) + 9;
    const uint32_t used = at<uint32_t>(info, 0x114);
    if (static_cast<int>(used + need) > 0x400) return nullptr;
    const uint32_t block = u32(g_debug_info_text_100374e0()) + at<uint32_t>(info, 0) * 0x401u + used;
    list_push_back_10015ec0()(reinterpret_cast<uint32_t*>(info + 0x10c), uptr(block));
    at<uint32_t>(info, 0x114) += need;
    return reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(block));
}
D3D_HOOK(0x100020b0, debug_info_alloc_100020b0, "8b 44 24 08 53 56");

// Export SPPD_MaterialDestroy: Material (Datenblock aus SPPD_MaterialGet, +0xc = Listenknoten) aus seinem Hash-Eimer
// (Tabelle [display + 0x17c], 16 Byte je Eimer, Liste ab +8) lösen; wird der Eimer leer, wandert er in die Liste
// +0x8008 der Tabelle. Gibt nur den Knoten frei, nicht den Datenblock (wie im Original). EAX beim RET: Ergebnis von
// heap_free, 0 bei fehlendem Objekt oder Material, material selbst bei Knoten 0.
// FUNCTION: D3D 0x10007860
uint32_t __cdecl material_destroy_10007860(void* obj, void* material) {
    if (!obj || !at<void*>(obj, 0x74)) return 0;
    uint8_t* table = at<uint8_t*>(display_of(obj), 0x17c);
    if (!material) return 0;
    uint32_t* node = at<uint32_t*>(material, 0xc);
    if (!node) return u32(material);
    list_unlink_10015f00()(node);
    uint8_t* bucket = table + material_name_hash_10007780(reinterpret_cast<const char*>(node + 2)) * 16;
    if (list_is_empty_10015ff0()(reinterpret_cast<uint32_t*>(bucket + 8))) {
        list_unlink_10015f00()(reinterpret_cast<uint32_t*>(bucket));
        list_push_back_10015ec0()(reinterpret_cast<uint32_t*>(table + 0x8008), reinterpret_cast<uint32_t*>(bucket));
    }
    return static_cast<uint32_t>(heap_free_10016620()(u32(node)));
}
D3D_HOOK(0x10007860, material_destroy_10007860, "8b 44 24 04 53 85 c0");

// Wechselt auf den anderen Debug-Info-Eintrag ((Index + 1) % 2 mit Vorzeichen) und leert ihn: +0 Index, Liste +0x10c,
// +0x114 = 0, Text +4 aus 0x10037140; 0x10037248 und 0x1003724c = 0. Aufrufer: SPPD_EndScene, 0x10001fe0.
// EAX beim RET: Länge des kopierten Texts samt Nullbyte.
// FUNCTION: D3D 0x10002030
uint32_t __cdecl debug_info_flip_10002030() {
    g_debug_info_index() = static_cast<int>(static_cast<uint32_t>(g_debug_info_index()) + 1u) % 2;
    uint8_t* info = static_cast<uint8_t*>(debug_info_current_10002010());
    at<int>(info, 0) = g_debug_info_index();
    list_init_10015e50()(reinterpret_cast<uint32_t*>(info + 0x10c));
    at<int>(info, 0x114) = 0;
    const char* text = g_data_10037140();
    const uint32_t len = static_cast<uint32_t>(std::strlen(text)) + 1;
    std::memcpy(info + 4, text, len);
    g_10037248() = 0;
    g_1003724c() = 0;
    return len;
}
D3D_HOOK(0x10002030, debug_info_flip_10002030, "a1 44 72 03 10 53");

// Export SPPD_D3D_DestroyAllMaterials: table = Materialtabelle. Jeder Eimer aus der Liste +0x8000 wandert nach
// +0x8008, alle Knoten seiner Liste (+8) und deren Datenblöcke (+0x18) werden freigegeben; danach +0x8010 = 0.
// EAX beim RET immer 0.
// FUNCTION: D3D 0x100077b0
int __cdecl material_destroy_all_100077b0(uint8_t* table) {
    uint32_t* used = reinterpret_cast<uint32_t*>(table + 0x8000);
    for (uint32_t bucket = list_first_10015fd0()(used); bucket; bucket = list_first_10015fd0()(used)) {
        list_unlink_10015f00()(uptr(bucket));
        list_push_back_10015ec0()(reinterpret_cast<uint32_t*>(table + 0x8008), uptr(bucket));
        uint32_t* head = uptr(bucket + 8);
        for (uint32_t m = list_first_10015fd0()(head); m; m = list_first_10015fd0()(head)) {
            list_unlink_10015f00()(uptr(m));
            if (w(m, 0x18)) {
                heap_free_10016620()(w(m, 0x18));
                w(m, 0x18) = 0;
            }
            heap_free_10016620()(m);
        }
    }
    at<uint32_t>(table, 0x8010) = 0;
    return 0;
}
D3D_HOOK(0x100077b0, material_destroy_all_100077b0, "53 55 8b 6c 24 0c 56");

// Export SPPD_MaterialDestroyByName. Das Original ist hier fehlerhaft und wird so nachgebildet: findet es den Namen
// im Eimer, kehrt es ohne Wirkung zurück (EAX 0); findet es ihn nicht, ruft es list_unlink(0) und stürzt ab. Die
// Zeilen danach (Eimer leer -> Liste +0x8008, heap_free(0)) stehen nur der Vollständigkeit halber da.
// EAX beim RET bei name == 0: der Display-Kontext.
// FUNCTION: D3D 0x100078e0
uint32_t __cdecl material_destroy_by_name_100078e0(void* obj, const char* name) {
    if (!obj || !at<void*>(obj, 0x74)) return 0;
    uint8_t* display = display_of(obj);
    uint8_t* table = at<uint8_t*>(display, 0x17c);
    if (!name) return u32(display);
    uint8_t* bucket = table + material_name_hash_10007780(name) * 16;
    uint32_t* head = reinterpret_cast<uint32_t*>(bucket + 8);
    for (uint32_t m = list_first_10015fd0()(head); m; m = list_next_10015ea0()(u32(head), uptr(m))) {
        if (str_compare_n_10016300()(reinterpret_cast<const char*>(static_cast<uintptr_t>(m + 8)), name, 0x10) == 0) {
            return 0;
        }
    }
    list_unlink_10015f00()(nullptr);
    if (list_is_empty_10015ff0()(head)) {
        list_unlink_10015f00()(reinterpret_cast<uint32_t*>(bucket));
        list_push_back_10015ec0()(reinterpret_cast<uint32_t*>(table + 0x8008), reinterpret_cast<uint32_t*>(bucket));
    }
    return static_cast<uint32_t>(heap_free_10016620()(0));
}
D3D_HOOK(0x100078e0, material_destroy_by_name_100078e0, "8b 44 24 04 53 55 56");

// Export SPPD_MaterialGet: sucht name (16 Zeichen) im Hash-Eimer der Materialtabelle und gibt den Datenblock (+0x18
// des Knotens) zurück. Das Original prüft created verkehrt herum (JNZ): created != 0 liefert sofort 0, created == 0
// schreibt über den Nullzeiger und stürzt ab; nachgebildet mit einem volatile-Zugriff. Der Rest (Suche, Anlegen von
// Knoten 0x1c Byte aus Heap +0x8018 und Datenblock size Byte aus Heap +0x801c) ist damit nie erreichbar und steht
// der Vollständigkeit halber da; das Anlegen bliebe auch dann aus, weil *created gerade auf 0 gesetzt wurde.
// FUNCTION: D3D 0x100079a0
void* __cdecl material_get_100079a0(void* obj, const char* name, int* created, uint32_t size) {
    if (!obj || !at<void*>(obj, 0x74) || created) return nullptr;
    volatile int* const flag = created;
    *flag = 0;
    uint8_t* table = at<uint8_t*>(display_of(obj), 0x17c);
    if (!name) return nullptr;
    uint8_t* bucket = table + material_name_hash_10007780(name) * 16;
    uint32_t* head = reinterpret_cast<uint32_t*>(bucket + 8);
    for (uint32_t m = list_first_10015fd0()(head); m; m = list_next_10015ea0()(u32(head), uptr(m))) {
        if (str_compare_n_10016300()(reinterpret_cast<const char*>(static_cast<uintptr_t>(m + 8)), name, 0x10) == 0) {
            return reinterpret_cast<void*>(static_cast<uintptr_t>(w(m, 0x18)));
        }
    }
    if (*flag == 0) return nullptr;
    const uint32_t node = heap_alloc_10016510()(at<uint32_t>(table, 0x8018), 0x1c);
    const uint32_t data = heap_alloc_10016510()(at<uint32_t>(table, 0x801c), size);
    if (!node) {
        if (data) heap_free_10016620()(data);
        return nullptr;
    }
    if (!data) {
        heap_free_10016620()(node);
        return nullptr;
    }
    if (list_is_empty_10015ff0()(head)) {
        list_unlink_10015f00()(reinterpret_cast<uint32_t*>(bucket));
        list_push_back_10015ec0()(reinterpret_cast<uint32_t*>(table + 0x8000), reinterpret_cast<uint32_t*>(bucket));
    }
    list_push_back_10015ec0()(head, uptr(node));
    str_copy_n_10016290()(reinterpret_cast<char*>(static_cast<uintptr_t>(node + 8)), name, 0x10);
    w(node, 0x18) = data;
    w(data, 8) = 0;
    w(data, 0) = 0;
    w(data, 0x10) = 0;
    w(data, 4) = size;
    w(data, 0xc) = node;
    *flag = 1;
    return reinterpret_cast<void*>(static_cast<uintptr_t>(data));
}
D3D_HOOK(0x100079a0, material_get_100079a0, "51 8b 44 24 08 53 55 56");

// Schneidet die Strecke p0-p1 an den Ebenen, deren Bit in planes gesetzt ist (Ebene i: Normale 0x100bac6c + 12 * i,
// Abstand 0x100bb16c[i]). Bei flags & 1 werden die Farben colours[0..3] und colours[4..7] (BGRA) mitgeschnitten und
// am Ende nach out_colours[0..1] geschrieben. Rückgabe: die Strecke in 0x10033d28 (6 floats), 0 wenn sie ganz
// außerhalb einer Ebene liegt. Aufrufer: SPPD_RenderLine, SPPD_RenderLineV.
// FUNCTION: D3D 0x10001000
float* __cdecl clip_line_10001000(const uint32_t* p0, const uint32_t* p1, uint32_t planes, uint32_t flags,
                                  const uint8_t* colours, uint32_t* out_colours) {
    float* pts = g_clip_line_10033d28();
    uint32_t* bits = reinterpret_cast<uint32_t*>(pts);
    bits[0] = p0[0];
    bits[1] = p0[1];
    bits[2] = p0[2];
    bits[3] = p1[0];
    bits[4] = p1[1];
    bits[5] = p1[2];
    const uint32_t colour = flags & 1;
    float* col = g_clip_colours_10031d28();
    if (colour) {
        bgra_to_floats(colours, col);
        bgra_to_floats(colours + 4, col + 4);
    }
    uint32_t bit = 1;
    for (uint32_t i = 0; i < g_plane_count_100baaac(); ++i, bit <<= 1) {
        if (!(planes & bit)) continue;
        if (clip_line_plane_x87(pts, g_plane_normals_in_100bac6c() + i * 3, g_plane_dists_100bb16c() + i,
                                &g_float_zero_100231b0(), col, static_cast<int>(colour)) == 3) {
            return nullptr;
        }
    }
    if (colour) {
        colour_float4_to_argb_10015a60()(col, out_colours);
        colour_float4_to_argb_10015a60()(col + 4, out_colours + 1);
    }
    return pts;
}
D3D_HOOK(0x10001000, clip_line_10001000, "51 8b 44 24 08 53 55 56");

// Sutherland-Hodgman-Clipping des Polygons aus *count Vertices ab verts (Abstand ntex * 8 + 0x14: +4 Farbe BGRA,
// +8 Position, +0x14 ntex Texturkoordinatenpaare) an den Ebenen in planes. Die Listen 0x10033528/0x10032d28 wechseln
// je Ebene; Schnittpunkte landen in 0x1002c928, Farben als floats in 0x10031d28 (bei flags & 1 geschnitten, sonst
// die des vorigen Vertex). Abstände und t als float im Speicher wie im Original. Fehler des Originals, nachgebildet:
// alle Texturkoordinatenpaare eines Schnittpunkts kommen aus dem ersten Paar. Am Ende wird die Farbe jedes Eintrags
// nach Vertex +4 zurückgeschrieben (auch in die Eingabe). *count = Anzahl, Rückgabe: Liste.
// Aufrufer: SPPD_RenderFVFPolygon und Verwandte, 0x1000aa00.
// FUNCTION: D3D 0x10001320
ClipRef* __cdecl clip_polygon_10001320(uint8_t* verts, uint32_t ntex, uint32_t* count, uint32_t planes,
                                       uint8_t flags) {
    const uint32_t stride = ntex * 8 + 0x14;
    ClipRef* cur = g_clip_list_a_10033528();
    ClipRef* other = g_clip_list_b_10032d28();
    uint32_t newv = u32(g_clip_new_verts_1002c928());
    float* newcol = g_clip_colours_10031d28();
    uint32_t n = *count;
    uint32_t out_n = 0;
    for (uint32_t k = 0; k < n; ++k) {
        cur[k].v = u32(verts);
        cur[k].col = u32(newcol);
        bgra_to_floats(verts + 4, newcol);
        verts += stride;
        newcol += 4;
    }
    const float zero = g_float_zero_100231b0();
    uint32_t bit = 1;
    for (uint32_t i = 0; i < g_plane_count_100baaac(); ++i, bit <<= 1) {
        if (!(planes & bit)) continue;
        const float* nrm = g_plane_normals_in_100bac6c() + i * 3;
        const float* d = g_plane_dists_100bb16c() + i;
        ClipRef* out = other;
        for (uint32_t j = 0; j < n; ++j) {
            const ClipRef prev = cur[j ? j - 1 : n - 1];
            const ClipRef c = cur[j];
            float dp, dc;
            plane_dist_x87(fptr(prev.v + 8), nrm, d, &dp);
            plane_dist_x87(fptr(c.v + 8), nrm, d, &dc);
            const int side = (!(dc >= zero) ? 2 : 0) | (!(dp >= zero) ? 1 : 0);  // FCOMP, C0: NaN zählt als < 0
            if (side == 3) continue;
            if (side == 0) {
                *out++ = c;
                ++out_n;
                continue;
            }
            *out++ = ClipRef{newv, u32(newcol)};
            ++out_n;
            if (side == 1) {
                *out++ = c;
                ++out_n;
            }
            float t;
            clip_t_x87(&dp, &dc, &t);
            clip_lerp_position(prev.v, c.v, &t, newv);
            if (flags & 1) {
                for (int k = 0; k < 4; ++k) lerp_x87(fptr(prev.col) + k, fptr(c.col) + k, &t, newcol + k);
            } else {
                std::memcpy(newcol, fptr(prev.col), 16);
            }
            for (uint32_t k = 0; k < ntex; ++k) {
                lerp_x87(fptr(prev.v + 0x18), fptr(c.v + 0x18), &t, fptr(newv + 0x18 + k * 8));
                lerp_x87(fptr(prev.v + 0x14), fptr(c.v + 0x14), &t, fptr(newv + 0x14 + k * 8));
            }
            newv += stride;
            newcol += 4;
        }
        ClipRef* swap = cur;
        cur = other;
        other = swap;
        n = out_n;
        out_n = 0;
    }
    for (uint32_t k = 0; k < n; ++k) colour_float4_to_argb_10015a60()(fptr(cur[k].col), uptr(cur[k].v + 4));
    *count = n;
    return cur;
}
D3D_HOOK(0x10001320, clip_polygon_10001320, "55 8b ec 83 ec 44");

// Wie 0x10001320, aber die Vertices kommen über 16-Bit-Indizes (verts + index * Abstand). Farben nur bei flags & 1:
// dann als floats geschnitten und am Ende nach Vertex +4 zurückgeschrieben, sonst übernimmt ein Schnittpunkt das
// Farb-Dword des vorigen Vertex (der Farbzeiger der Einträge zählt dann ab 0 hoch, wie im Original).
// Texturkoordinaten paarweise (ohne den Fehler von 0x10001320). *count = Anzahl, Rückgabe: Liste.
// Aufrufer: 0x1000d4a0.
// FUNCTION: D3D 0x10001700
ClipRef* __cdecl clip_indexed_polygon_10001700(uint8_t* verts, const uint16_t* indices, uint32_t ntex,
                                               uint32_t* count, uint32_t planes, uint32_t flags) {
    const uint32_t stride = ntex * 8 + 0x14;
    const uint32_t colour = flags & 1;
    ClipRef* cur = g_clip_list_a_10033528();
    ClipRef* other = g_clip_list_b_10032d28();
    uint32_t newv = u32(g_clip_new_verts_1002c928());
    uint32_t n = *count;
    uint32_t out_n = 0;
    uint32_t newcol = 0;
    if (colour) {
        float* col = g_clip_colours_10031d28();
        for (uint32_t k = 0; k < n; ++k) {
            const uint32_t v = u32(verts) + static_cast<uint32_t>(indices[k]) * stride;
            cur[k].v = v;
            cur[k].col = u32(col);
            bgra_to_floats(reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(v + 4)), col);
            col += 4;
        }
        newcol = u32(col);
    } else {
        for (uint32_t k = 0; k < n; ++k) {
            cur[k].v = u32(verts) + static_cast<uint32_t>(indices[k]) * stride;
            cur[k].col = 0;
        }
    }
    const float zero = g_float_zero_100231b0();
    uint32_t bit = 1;
    for (uint32_t i = 0; i < g_plane_count_100baaac(); ++i, bit <<= 1) {
        if (!(planes & bit)) continue;
        const float* nrm = g_plane_normals_in_100bac6c() + i * 3;
        const float* d = g_plane_dists_100bb16c() + i;
        ClipRef* out = other;
        for (uint32_t j = 0; j < n; ++j) {
            const ClipRef prev = cur[j ? j - 1 : n - 1];
            const ClipRef c = cur[j];
            float dp, dc;
            plane_dist_x87(fptr(prev.v + 8), nrm, d, &dp);
            plane_dist_x87(fptr(c.v + 8), nrm, d, &dc);
            const int side = (!(dc >= zero) ? 2 : 0) | (!(dp >= zero) ? 1 : 0);
            if (side == 3) continue;
            if (side == 0) {
                *out++ = c;
                ++out_n;
                continue;
            }
            *out++ = ClipRef{newv, newcol};
            ++out_n;
            if (side == 1) {
                *out++ = c;
                ++out_n;
            }
            float t;
            clip_t_x87(&dp, &dc, &t);
            clip_lerp_position(prev.v, c.v, &t, newv);
            if (colour) {
                for (int k = 0; k < 4; ++k) lerp_x87(fptr(prev.col) + k, fptr(c.col) + k, &t, fptr(newcol) + k);
            } else {
                w(newv, 4) = w(prev.v, 4);
            }
            for (uint32_t k = 0; k < ntex; ++k) {
                lerp_x87(fptr(prev.v + 0x18 + k * 8), fptr(c.v + 0x18 + k * 8), &t, fptr(newv + 0x18 + k * 8));
                lerp_x87(fptr(prev.v + 0x14 + k * 8), fptr(c.v + 0x14 + k * 8), &t, fptr(newv + 0x14 + k * 8));
            }
            newv += stride;
            newcol += 0x10;
        }
        ClipRef* swap = cur;
        cur = other;
        other = swap;
        n = out_n;
        out_n = 0;
    }
    if (colour) {
        for (uint32_t k = 0; k < n; ++k) colour_float4_to_argb_10015a60()(fptr(cur[k].col), uptr(cur[k].v + 4));
    }
    *count = n;
    return cur;
}
D3D_HOOK(0x10001700, clip_indexed_polygon_10001700, "55 8b ec 83 ec 40");

// Export SPPD_SetRenderState: übernimmt Felder aus state in den System-Render-Zustand 0x100baa80 (rs, gleiche
// Aufteilung), gesteuert von den Bits in state[0]: 0x01 bis 0x80 je ein Dword state[1..8]; 0x200 Clip-Ebenen
// (Anzahl state[0xb], Normalen state[0xc], Punkte state[0xd]); 0x100 Modell- und Kameramatrix (state[9], state[10],
// sonst Einheitsmatrizen); 0x400 state[0x13]; 0x800/0x1000 RGB bzw. Alpha von state[0x14]; 0x4000 bis 0x400000
// Schalter in rs[0] samt rs[21]; bei 0x303 die Ebenen mit der Modellmatrix umgerechnet. Ohne 0x4000 setzt es
// state[0x16] am Gerät (SetRenderState 0x22, Nebelfarbe). Zum Schluss 0x10039fc0 = Kameramatrix * -Position aus
// obj+0x54 (Typ 0xbc); obj == 0 stürzt dort wie im Original ab. Immer 1.
// FUNCTION: D3D 0x10003810
int __cdecl set_render_state_10003810(void* obj, const uint32_t* state) {
    if (!state) return 1;
    uint32_t* rs = g_render_state();
    float* rsf = reinterpret_cast<float*>(rs);
    rs[23] = u32(obj);
    if (obj && !(state[0] & 0x4000)) {
        rs[22] = state[0x16];
        void* device = at<void*>(display_of(at<void*>(obj, 0x50)), 0x35c);
        vcall(device, 0x50, 0x22u, state[0x16]);
    }
    for (int k = 0; k < 8; ++k) {
        if (state[0] & (1u << k)) rs[1 + k] = state[1 + k];
    }
    if (state[0] & 0x200) {
        if (state[0xc]) {
            mem_copy_backward_10016360()(reinterpret_cast<uint8_t*>(rs + kRsPlaneNormalsIn),
                                         reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(state[0xc])),
                                         static_cast<int>(state[0xb] * 12));
        }
        if (state[0xd]) {
            mem_copy_backward_10016360()(reinterpret_cast<uint8_t*>(rs + kRsPlanePointsIn),
                                         reinterpret_cast<const uint8_t*>(static_cast<uintptr_t>(state[0xd])),
                                         static_cast<int>(state[0xb] * 12));
        }
        rs[12] = u32(rs + kRsPlaneNormalsIn);
        rs[kRsPlaneCount] = state[0xb];
    }
    if (state[0] & 0x100) {
        if (state[9] && state[10]) {
            std::memcpy(rs + kRsMatrixModel, uptr(state[9]), 0x40);
            std::memcpy(rs + kRsMatrixView, uptr(state[10]), 0x40);
        } else {
            matrix_set_identity_10015a20()(rs + kRsMatrixModel);
            matrix_set_identity_10015a20()(rs + kRsMatrixView);
        }
        rs[9] = u32(rs + kRsMatrixModel);
        rs[10] = u32(rs + kRsMatrixView);
    }
    if (state[0] & 0x400) rs[19] = state[0x13];
    uint32_t colour = rs[20];
    if (state[0] & 0x800) {
        colour ^= (state[0x14] ^ colour) & 0xffffff;
        rs[20] = colour;
    }
    if (state[0] & 0x1000) {
        colour = ((state[0x14] ^ colour) & 0xffffff) ^ state[0x14];
        rs[20] = colour;
    }
    uint32_t f = rs[0];
    if (state[0] & 0x4000) {
        f = (f & 0xfffeffff) | 0x4000;
        rs[0] = f;
    }
    if (state[0] & 0x10000) {
        f = (f | 0x10000) & ~0x4000u;
        rs[0] = f;
    }
    if (state[0] & 0x8000) {
        f = (f & 0xfffdffff) | 0x8000;
        rs[0] = f;
    }
    if (state[0] & 0x20000) {
        f = (f | 0x20000) & ~0x8000u;
        rs[0] = f;
    }
    if (state[0] & 0x100000) {
        f |= 0x100000;
        rs[21] = 0;
        f &= 0xffdfffff;
        f &= 0xffbfffff;
        rs[0] = f;
    }
    if (state[0] & 0x200000) {
        f |= 0x200000;
        rs[21] = 0x3f800000;  // 1.0f
        f &= 0xffefffff;
        f &= 0xffbfffff;
        rs[0] = f;
    }
    if (!(state[0] & 0x400000) && (f & 0x700000)) {
        if (state[0] & 0x2000) rs[21] = state[0x15];
    } else {
        if (!(f & 0x2000)) rs[21] = 0x3f3851ec;  // 0.72f
        if (state[0] & 0x2000) rs[21] = state[0x15];
        f |= 0x2000;
        f &= 0xffdfffff;
        f &= 0xffefffff;
        f |= 0x400000;
        rs[0] = f;
    }
    f |= state[0] & 0x7fff;
    rs[0] = f;
    if (state[0] & 0xf) fog_terms_x87(rsf + 1, rsf + 24);
    rs[15] = state[0xf];
    rs[16] = state[0x10];
    rs[17] = state[0x11];
    rs[18] = state[0x12];
    if (state[0] & 0x303) {
        const float* model = rsf + kRsMatrixModel;
        if (state[0] & 0x100) {
            const float origin[3] = {0.0f, 0.0f, 0.0f};
            vec3_transform_affine_10015c30()(model, origin, rsf + kRsCameraPos);
        }
        for (uint32_t i = 0; i < rs[kRsPlaneCount]; ++i) {
            vec3_transform_bias_10015ca0()(model, rsf + kRsPlaneNormalsIn + i * 3, rsf + kRsPlaneNormalsOut + i * 3);
            vec3_transform_affine_10015c30()(model, rsf + kRsPlanePointsIn + i * 3, rsf + kRsPlanePointsOut + i * 3);
        }
        for (uint32_t i = 0; i < rs[kRsPlaneCount]; ++i) {
            dot3_012_x87(rsf + kRsPlaneNormalsIn + i * 3, rsf + kRsPlanePointsIn + i * 3, rsf + kRsPlaneDistsIn + i);
            dot3_210_x87(rsf + kRsPlaneNormalsOut + i * 3, rsf + kRsPlanePointsOut + i * 3,
                         rsf + kRsPlaneDistsOut + i);
        }
        rs[12] = u32(rs + kRsPlaneNormalsIn);
        rs[13] = u32(rs + kRsPlanePointsIn);
        rs[14] = state[0xe];
    }
    if (f & 0x4000) rs[kRsRgb] = colour & 0xffffff;
    if (f & 0x10000) rs[kRsRgb] = 0xffffff;
    if (f & 0x8000) {
        rs[kRsAlpha] = colour & 0xff000000;  // sofort überschrieben, wie im Original
        rs[kRsAlpha] = 0xff000000;
    }
    if (state[0] & 0x40000) {
        f = (f | 0x40000) & 0xfff7ffff;
        rs[0] = f;
    }
    if (state[0] & 0x80000) {
        f = (f | 0x80000) & 0xfffbffff;
        rs[0] = f;
    }
    void* camera = at<void*>(obj, 0x54);
    if (camera && at<uint32_t>(camera, 4) == 0xbc) {
        const float* pos = reinterpret_cast<const float*>(at<uint8_t*>(at<void*>(camera, 8), 0) + 0x158);
        const float v[3] = {-pos[0], -pos[1], -pos[2]};
        vec3_transform_bias_10015ca0()(rsf + kRsMatrixView, v, g_view_origin_10039fc0());
    }
    return 1;
}
D3D_HOOK(0x10003810, set_render_state_10003810, "83 ec 18 53 8b 5c 24 24");
