// erzeugt von tools/gen_d3d_def.py, nicht von Hand ändern
// Sprung-Thunks für Exporte, die noch nicht nachgebaut sind: beim ersten Aufruf D3D_orig.dll laden und alle
// Zeiger auflösen (pushad/popad, Register und Stapel bleiben unberührt), dann ins Original springen.
#include "hook.h"

namespace {
void* g_fwd[75];
const char* const kNames[75] = {
    nullptr,
    "?SPPD_RenderNodeClipped@@YAXPAUtag_spw_dobjnode@@PAMK@Z",
    "?SPPD_RenderNodeClippedAlwaysAlpha@@YAXPAUtag_spw_dobjnode@@PAMK@Z",
    "?SPPD_RenderNodeClippedNCVB@@YAXPAUtag_spw_dobjnode@@PAMK@Z",
    "?SPPD_RenderNodeNonClipped@@YAXPAUtag_spw_dobjnode@@PAM@Z",
    "?SPPD_RenderNodeNonClippedAlwaysAlpha@@YAXPAUtag_spw_dobjnode@@PAM@Z",
    "?SPPD_RenderNodeNonClippedNCVB@@YAXPAUtag_spw_dobjnode@@PAM@Z",
    "SPPD_BeginScene",
    "SPPD_ClearScreen",
    "SPPD_Configure",
    "SPPD_Create",
    "SPPD_CreateVideoFrame",
    "SPPD_D3D_DestroyAllMaterials",
    "SPPD_Destroy",
    "SPPD_DestroyVideoFrame",
    "SPPD_DoesSupport32BitTextures",
    "SPPD_DrawIndexedPrimitive",
    nullptr,
    "SPPD_EnableLayer",
    "SPPD_EnableTexturePreLoad",
    "SPPD_EndScene",
    "SPPD_Flush",
    "SPPD_FlushAlpha",
    "SPPD_FlushHUD",
    "SPPD_FlushNoHud",
    "SPPD_ForceTextureL2",
    nullptr,
    "SPPD_GetDebugInfo",
    "SPPD_GetDefaultMode",
    "SPPD_GetDisplayMode",
    "SPPD_GetLastErrorString",
    "SPPD_GetRenderState",
    nullptr,
    "SPPD_GetSystemRenderState",
    "SPPD_InitTerrain",
    "SPPD_MaterialDestroy",
    "SPPD_MaterialDestroyByName",
    "SPPD_MaterialGet",
    "SPPD_MaterialTouch",
    "SPPD_MaterialUntouch",
    "SPPD_Modify",
    "SPPD_PostRender",
    "SPPD_PreCacheCount",
    "SPPD_PreCacheTextures",
    "SPPD_PreRender",
    "SPPD_PurgeTextures",
    "SPPD_RenderFVFPolygon",
    "SPPD_RenderFVFPolygonAdditive",
    "SPPD_RenderFVFPolygonAlpha",
    "SPPD_RenderFVFPolygonLayer",
    "SPPD_RenderFVFPolygonNearBlend",
    "SPPD_RenderFVFPolygonPhysical",
    "SPPD_RenderFeatureNode",
    "SPPD_RenderLine",
    "SPPD_RenderLineV",
    "SPPD_RenderNode",
    "SPPD_SetBackground",
    "SPPD_SetL4Path",
    "SPPD_SetLowResEffectTextureState",
    "SPPD_SetLowResTextureState",
    "SPPD_SetRenderState",
    "SPPD_SetTerrainAmbientColour",
    "SPPD_SetTextureComparisonExtension",
    "SPPD_SetTextureReplaceExtension",
    "SPPD_StreamSurfacePause",
    "SPPD_StreamSurfacePlay",
    "SPPD_StreamSurfaceRestore",
    "SPPD_StreamSurfaceStop",
    "SPPD_TERRAIN_RenderTerrainData",
    "SPPD_TERRAIN_RenderTerrainDataSetup",
    "SPPD_TextureGetID",
    "SPPD_UninitTerrain",
    "SPPD_UpdateVideoFrame",
    "SPPD_VPGet",
    "SPPD_VPSet",
};
void __cdecl resolve_all() {
    HMODULE orig = d3d::ensure_orig();  // lädt D3D_orig.dll einmal und setzt die D3D_HOOKs
    for (int i = 0; i < 75; ++i) {
        if (kNames[i]) g_fwd[i] = reinterpret_cast<void*>(GetProcAddress(orig, kNames[i]));
    }
}
}  // namespace

struct tag_spw_dobjnode;
extern "C" {
// ?SPPD_RenderNodeClipped@@YAXPAUtag_spw_dobjnode@@PAMK@Z
}  // extern "C"
__declspec(naked) void __cdecl SPPD_RenderNodeClipped(tag_spw_dobjnode*, float*, unsigned long) {
    __asm {
        cmp dword ptr [g_fwd + 4], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 4]
    }
}
extern "C" {
// ?SPPD_RenderNodeClippedAlwaysAlpha@@YAXPAUtag_spw_dobjnode@@PAMK@Z
}  // extern "C"
__declspec(naked) void __cdecl SPPD_RenderNodeClippedAlwaysAlpha(tag_spw_dobjnode*, float*, unsigned long) {
    __asm {
        cmp dword ptr [g_fwd + 8], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 8]
    }
}
extern "C" {
// ?SPPD_RenderNodeClippedNCVB@@YAXPAUtag_spw_dobjnode@@PAMK@Z
}  // extern "C"
__declspec(naked) void __cdecl SPPD_RenderNodeClippedNCVB(tag_spw_dobjnode*, float*, unsigned long) {
    __asm {
        cmp dword ptr [g_fwd + 12], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 12]
    }
}
extern "C" {
// ?SPPD_RenderNodeNonClipped@@YAXPAUtag_spw_dobjnode@@PAM@Z
}  // extern "C"
__declspec(naked) void __cdecl SPPD_RenderNodeNonClipped(tag_spw_dobjnode*, float*) {
    __asm {
        cmp dword ptr [g_fwd + 16], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 16]
    }
}
extern "C" {
// ?SPPD_RenderNodeNonClippedAlwaysAlpha@@YAXPAUtag_spw_dobjnode@@PAM@Z
}  // extern "C"
__declspec(naked) void __cdecl SPPD_RenderNodeNonClippedAlwaysAlpha(tag_spw_dobjnode*, float*) {
    __asm {
        cmp dword ptr [g_fwd + 20], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 20]
    }
}
extern "C" {
// ?SPPD_RenderNodeNonClippedNCVB@@YAXPAUtag_spw_dobjnode@@PAM@Z
}  // extern "C"
__declspec(naked) void __cdecl SPPD_RenderNodeNonClippedNCVB(tag_spw_dobjnode*, float*) {
    __asm {
        cmp dword ptr [g_fwd + 24], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 24]
    }
}
extern "C" {
// SPPD_BeginScene
__declspec(naked) void fwd_7() {
    __asm {
        cmp dword ptr [g_fwd + 28], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 28]
    }
}
// SPPD_ClearScreen
__declspec(naked) void fwd_8() {
    __asm {
        cmp dword ptr [g_fwd + 32], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 32]
    }
}
// SPPD_Configure
__declspec(naked) void fwd_9() {
    __asm {
        cmp dword ptr [g_fwd + 36], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 36]
    }
}
// SPPD_Create
__declspec(naked) void fwd_10() {
    __asm {
        cmp dword ptr [g_fwd + 40], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 40]
    }
}
// SPPD_CreateVideoFrame
__declspec(naked) void fwd_11() {
    __asm {
        cmp dword ptr [g_fwd + 44], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 44]
    }
}
// SPPD_D3D_DestroyAllMaterials
__declspec(naked) void fwd_12() {
    __asm {
        cmp dword ptr [g_fwd + 48], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 48]
    }
}
// SPPD_Destroy
__declspec(naked) void fwd_13() {
    __asm {
        cmp dword ptr [g_fwd + 52], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 52]
    }
}
// SPPD_DestroyVideoFrame
__declspec(naked) void fwd_14() {
    __asm {
        cmp dword ptr [g_fwd + 56], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 56]
    }
}
// SPPD_DoesSupport32BitTextures
__declspec(naked) void fwd_15() {
    __asm {
        cmp dword ptr [g_fwd + 60], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 60]
    }
}
// SPPD_DrawIndexedPrimitive
__declspec(naked) void fwd_16() {
    __asm {
        cmp dword ptr [g_fwd + 64], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 64]
    }
}
// SPPD_EnableLayer
__declspec(naked) void fwd_18() {
    __asm {
        cmp dword ptr [g_fwd + 72], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 72]
    }
}
// SPPD_EnableTexturePreLoad
__declspec(naked) void fwd_19() {
    __asm {
        cmp dword ptr [g_fwd + 76], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 76]
    }
}
// SPPD_EndScene
__declspec(naked) void fwd_20() {
    __asm {
        cmp dword ptr [g_fwd + 80], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 80]
    }
}
// SPPD_Flush
__declspec(naked) void fwd_21() {
    __asm {
        cmp dword ptr [g_fwd + 84], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 84]
    }
}
// SPPD_FlushAlpha
__declspec(naked) void fwd_22() {
    __asm {
        cmp dword ptr [g_fwd + 88], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 88]
    }
}
// SPPD_FlushHUD
__declspec(naked) void fwd_23() {
    __asm {
        cmp dword ptr [g_fwd + 92], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 92]
    }
}
// SPPD_FlushNoHud
__declspec(naked) void fwd_24() {
    __asm {
        cmp dword ptr [g_fwd + 96], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 96]
    }
}
// SPPD_ForceTextureL2
__declspec(naked) void fwd_25() {
    __asm {
        cmp dword ptr [g_fwd + 100], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 100]
    }
}
// SPPD_GetDebugInfo
__declspec(naked) void fwd_27() {
    __asm {
        cmp dword ptr [g_fwd + 108], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 108]
    }
}
// SPPD_GetDefaultMode
__declspec(naked) void fwd_28() {
    __asm {
        cmp dword ptr [g_fwd + 112], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 112]
    }
}
// SPPD_GetDisplayMode
__declspec(naked) void fwd_29() {
    __asm {
        cmp dword ptr [g_fwd + 116], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 116]
    }
}
// SPPD_GetLastErrorString
__declspec(naked) void fwd_30() {
    __asm {
        cmp dword ptr [g_fwd + 120], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 120]
    }
}
// SPPD_GetRenderState
__declspec(naked) void fwd_31() {
    __asm {
        cmp dword ptr [g_fwd + 124], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 124]
    }
}
// SPPD_GetSystemRenderState
__declspec(naked) void fwd_33() {
    __asm {
        cmp dword ptr [g_fwd + 132], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 132]
    }
}
// SPPD_InitTerrain
__declspec(naked) void fwd_34() {
    __asm {
        cmp dword ptr [g_fwd + 136], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 136]
    }
}
// SPPD_MaterialDestroy
__declspec(naked) void fwd_35() {
    __asm {
        cmp dword ptr [g_fwd + 140], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 140]
    }
}
// SPPD_MaterialDestroyByName
__declspec(naked) void fwd_36() {
    __asm {
        cmp dword ptr [g_fwd + 144], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 144]
    }
}
// SPPD_MaterialGet
__declspec(naked) void fwd_37() {
    __asm {
        cmp dword ptr [g_fwd + 148], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 148]
    }
}
// SPPD_MaterialTouch
__declspec(naked) void fwd_38() {
    __asm {
        cmp dword ptr [g_fwd + 152], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 152]
    }
}
// SPPD_MaterialUntouch
__declspec(naked) void fwd_39() {
    __asm {
        cmp dword ptr [g_fwd + 156], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 156]
    }
}
// SPPD_Modify
__declspec(naked) void fwd_40() {
    __asm {
        cmp dword ptr [g_fwd + 160], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 160]
    }
}
// SPPD_PostRender
__declspec(naked) void fwd_41() {
    __asm {
        cmp dword ptr [g_fwd + 164], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 164]
    }
}
// SPPD_PreCacheCount
__declspec(naked) void fwd_42() {
    __asm {
        cmp dword ptr [g_fwd + 168], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 168]
    }
}
// SPPD_PreCacheTextures
__declspec(naked) void fwd_43() {
    __asm {
        cmp dword ptr [g_fwd + 172], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 172]
    }
}
// SPPD_PreRender
__declspec(naked) void fwd_44() {
    __asm {
        cmp dword ptr [g_fwd + 176], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 176]
    }
}
// SPPD_PurgeTextures
__declspec(naked) void fwd_45() {
    __asm {
        cmp dword ptr [g_fwd + 180], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 180]
    }
}
// SPPD_RenderFVFPolygon
__declspec(naked) void fwd_46() {
    __asm {
        cmp dword ptr [g_fwd + 184], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 184]
    }
}
// SPPD_RenderFVFPolygonAdditive
__declspec(naked) void fwd_47() {
    __asm {
        cmp dword ptr [g_fwd + 188], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 188]
    }
}
// SPPD_RenderFVFPolygonAlpha
__declspec(naked) void fwd_48() {
    __asm {
        cmp dword ptr [g_fwd + 192], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 192]
    }
}
// SPPD_RenderFVFPolygonLayer
__declspec(naked) void fwd_49() {
    __asm {
        cmp dword ptr [g_fwd + 196], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 196]
    }
}
// SPPD_RenderFVFPolygonNearBlend
__declspec(naked) void fwd_50() {
    __asm {
        cmp dword ptr [g_fwd + 200], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 200]
    }
}
// SPPD_RenderFVFPolygonPhysical
__declspec(naked) void fwd_51() {
    __asm {
        cmp dword ptr [g_fwd + 204], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 204]
    }
}
// SPPD_RenderFeatureNode
__declspec(naked) void fwd_52() {
    __asm {
        cmp dword ptr [g_fwd + 208], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 208]
    }
}
// SPPD_RenderLine
__declspec(naked) void fwd_53() {
    __asm {
        cmp dword ptr [g_fwd + 212], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 212]
    }
}
// SPPD_RenderLineV
__declspec(naked) void fwd_54() {
    __asm {
        cmp dword ptr [g_fwd + 216], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 216]
    }
}
// SPPD_RenderNode
__declspec(naked) void fwd_55() {
    __asm {
        cmp dword ptr [g_fwd + 220], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 220]
    }
}
// SPPD_SetBackground
__declspec(naked) void fwd_56() {
    __asm {
        cmp dword ptr [g_fwd + 224], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 224]
    }
}
// SPPD_SetL4Path
__declspec(naked) void fwd_57() {
    __asm {
        cmp dword ptr [g_fwd + 228], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 228]
    }
}
// SPPD_SetLowResEffectTextureState
__declspec(naked) void fwd_58() {
    __asm {
        cmp dword ptr [g_fwd + 232], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 232]
    }
}
// SPPD_SetLowResTextureState
__declspec(naked) void fwd_59() {
    __asm {
        cmp dword ptr [g_fwd + 236], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 236]
    }
}
// SPPD_SetRenderState
__declspec(naked) void fwd_60() {
    __asm {
        cmp dword ptr [g_fwd + 240], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 240]
    }
}
// SPPD_SetTerrainAmbientColour
__declspec(naked) void fwd_61() {
    __asm {
        cmp dword ptr [g_fwd + 244], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 244]
    }
}
// SPPD_SetTextureComparisonExtension
__declspec(naked) void fwd_62() {
    __asm {
        cmp dword ptr [g_fwd + 248], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 248]
    }
}
// SPPD_SetTextureReplaceExtension
__declspec(naked) void fwd_63() {
    __asm {
        cmp dword ptr [g_fwd + 252], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 252]
    }
}
// SPPD_StreamSurfacePause
__declspec(naked) void fwd_64() {
    __asm {
        cmp dword ptr [g_fwd + 256], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 256]
    }
}
// SPPD_StreamSurfacePlay
__declspec(naked) void fwd_65() {
    __asm {
        cmp dword ptr [g_fwd + 260], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 260]
    }
}
// SPPD_StreamSurfaceRestore
__declspec(naked) void fwd_66() {
    __asm {
        cmp dword ptr [g_fwd + 264], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 264]
    }
}
// SPPD_StreamSurfaceStop
__declspec(naked) void fwd_67() {
    __asm {
        cmp dword ptr [g_fwd + 268], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 268]
    }
}
// SPPD_TERRAIN_RenderTerrainData
__declspec(naked) void fwd_68() {
    __asm {
        cmp dword ptr [g_fwd + 272], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 272]
    }
}
// SPPD_TERRAIN_RenderTerrainDataSetup
__declspec(naked) void fwd_69() {
    __asm {
        cmp dword ptr [g_fwd + 276], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 276]
    }
}
// SPPD_TextureGetID
__declspec(naked) void fwd_70() {
    __asm {
        cmp dword ptr [g_fwd + 280], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 280]
    }
}
// SPPD_UninitTerrain
__declspec(naked) void fwd_71() {
    __asm {
        cmp dword ptr [g_fwd + 284], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 284]
    }
}
// SPPD_UpdateVideoFrame
__declspec(naked) void fwd_72() {
    __asm {
        cmp dword ptr [g_fwd + 288], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 288]
    }
}
// SPPD_VPGet
__declspec(naked) void fwd_73() {
    __asm {
        cmp dword ptr [g_fwd + 292], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 292]
    }
}
// SPPD_VPSet
__declspec(naked) void fwd_74() {
    __asm {
        cmp dword ptr [g_fwd + 296], 0
        jne go
        pushad
        call resolve_all
        popad
    go:
        jmp dword ptr [g_fwd + 296]
    }
}
}  // extern "C"
