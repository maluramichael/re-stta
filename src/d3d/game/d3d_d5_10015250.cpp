// Nachbau aus D3D.dll: 0x10015250, der Kern von SPPD_CreateVideoFrame (DirectShow-Videostrom auf eine
// DirectDraw-Oberfläche), Beleg work/d5_10015250.txt. Reines C++, keine x87-Befehle in der Funktion.
// GUIDs und Texte liegen in den Daten der Original-DLL und werden über d3d::global gelesen; die Namen der GUIDs
// stammen aus ihren Werten (Windows-SDK, uuids.h), 0x10023328 ist nach dem Wert IID_IBasicAudio (nicht im Spiel
// geprüft).
#include "../hook.h"

#include <objbase.h>

#include <cstdint>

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

uint32_t u(const void* p) {
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p));
}

// String bzw. GUID in den Daten der Original-DLL.
const char* str(uint32_t va) {
    return &d3d::global<const char>(va);
}
const GUID& guid(uint32_t va) {
    return d3d::global<const GUID>(va);
}

auto format_list_pick_1000eb00() {
    return d3d::orig<int __cdecl(uint32_t, uint32_t, uint8_t**, uint8_t**)>(0x1000eb00);
}
auto heap_alloc_zeroed_100165e0() {
    return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t)>(0x100165e0);
}
auto heap_free_10016620() {
    return d3d::orig<int __cdecl(uint32_t)>(0x10016620);
}
auto debug_printf_10016040() {
    return d3d::orig<int __cdecl(const char*, ...)>(0x10016040);
}
auto debug_fatal_10016100() {
    return d3d::orig<uint32_t __cdecl(const char*, ...)>(0x10016100);
}
auto mem_fill_100163b0() {
    return d3d::orig<uint8_t* __cdecl(uint8_t*, int, int)>(0x100163b0);
}
// CRT-Hülle: push [esp+4]; call [IAT InitializeCriticalSection]; ret.
auto crt_init_critsec_10017380() {
    return d3d::orig<void __cdecl(uint32_t)>(0x10017380);
}

// GUIDs in der Original-DLL (Werte geprüft am Datenabschnitt der Nvidia-D3D.dll).
constexpr uint32_t kClsidAMMultiMediaStream = 0x10023308;    // 49c47ce5-9ba4-11d0-8212-00c04fc32c45
constexpr uint32_t kIidIClassFactory = 0x10023218;           // 00000001-0000-0000-c000-000000000046
constexpr uint32_t kIidIAMMultiMediaStream = 0x10023318;     // bebe595c-9a6f-11d0-8fde-00c04fd9189d
constexpr uint32_t kMspidPrimaryVideo = 0x10023348;          // a35ff56a-9fda-11d0-8fdf-00c04fd9189d
constexpr uint32_t kMspidPrimaryAudio = 0x10023338;          // a35ff56b-9fda-11d0-8fdf-00c04fd9189d
constexpr uint32_t kIidIMultiMediaStream = 0x100232e8;       // b502d1bc-9a57-11d0-8fde-00c04fd9189d
constexpr uint32_t kIidIDirectDrawMediaStream = 0x100232f8;  // f4104fce-9a70-11d0-8fde-00c04fd9189d
constexpr uint32_t kIidIDirectDrawSurface7 = 0x10023298;     // 06675a80-3b9b-11d2-b92f-00609797ea5b
constexpr uint32_t kIidIBasicAudio = 0x10023328;             // 56a868b3-0ad4-11ce-b03a-0020af0ba770

constexpr uint32_t kStrFailedHresult = 0x100287e0;   // "failed with HRESULT(%d)\n"
constexpr uint32_t kStrNeedDirectShow = 0x100287c0;  // "DirectShow must be installed\n"
constexpr uint32_t kStrNoMemory = 0x10028794;        // "Not enough memory for semaphore creation"

// 0x10015336 bis 0x100154b2: Ströme anlegen, Datei öffnen, Format setzen, Sample und Oberfläche holen. Liefert das
// HRESULT des ersten fehlgeschlagenen Aufrufs (Sprung nach 0x100154b4) oder das des letzten QueryInterface.
HRESULT video_stream_setup(uint8_t* obj, uint8_t* ctx, const char* path, uint8_t* fmt_a) {
    // IAMMultiMediaStream (+0x20): AddMediaStream (Vtable +0x3c) Video mit IDirectDraw7 (ctx+0x354) nach +0x14,
    // dann Audio ohne Objekt mit AMMSF_ADDDEFAULTRENDERER (1).
    HRESULT hr =
        vcall(at<void*>(obj, 0x20), 0x3c, at<void*>(ctx, 0x354), &guid(kMspidPrimaryVideo), 0u, &at<void*>(obj, 0x14));
    if (hr < 0) return hr;
    hr = vcall(at<void*>(obj, 0x20), 0x3c, static_cast<void*>(nullptr), &guid(kMspidPrimaryAudio), 1u,
               static_cast<void**>(nullptr));
    if (hr < 0) return hr;
    WCHAR wide[0x104];
    MultiByteToWideChar(0, 0, path, -1, wide, 0x104);
    hr = vcall(at<void*>(obj, 0x20), 0x40, static_cast<WCHAR*>(wide), 0u);  // OpenFile
    if (hr < 0) return hr;
    hr = vcall(at<void*>(obj, 0x20), 0x00, &guid(kIidIMultiMediaStream), &at<void*>(obj, 0x10));
    if (hr < 0) return hr;
    hr = vcall(at<void*>(obj, 0x14), 0x00, &guid(kIidIDirectDrawMediaStream), &at<void*>(obj, 0x1c));
    if (hr < 0) return hr;

    // DDSURFACEDESC (0x6c Byte): GetFormat (+0x24, Ergebnis ungeprüft), Pixelformat (+0x48, 8 Worte) aus
    // fmt_a+4, DDSD_PIXELFORMAT (0x1000) in dwFlags, SetFormat (+0x28).
    uint8_t ddsd[0x6c];
    mem_fill_100163b0()(ddsd, 0, 0x6c);
    at<uint32_t>(ddsd, 0) = 0x6c;
    uint32_t flags = 6;  // so im Original vor GetFormat gesetzt (MOV [ESP+0x24],0x6 bei 0x10015420)
    vcall(at<void*>(obj, 0x1c), 0x24, static_cast<uint8_t*>(ddsd), static_cast<void*>(nullptr),
          static_cast<void*>(nullptr), &flags);
    for (int i = 0; i < 8; ++i) at<uint32_t>(ddsd, 0x48 + 4 * i) = at<uint32_t>(fmt_a, 4 + 4 * i);
    at<uint32_t>(ddsd, 4) |= 0x1000;
    hr = vcall(at<void*>(obj, 0x1c), 0x28, static_cast<uint8_t*>(ddsd), static_cast<void*>(nullptr));
    if (hr < 0) return hr;

    // CreateSample (+0x34) nach +0x2c, GetSurface (+0x20) mit Rechteck nach +0x34, SetState(0) (+0x1c) auf dem
    // IMultiMediaStream (+0x10), QueryInterface der Oberfläche auf IDirectDrawSurface7 nach +0x28.
    hr = vcall(at<void*>(obj, 0x1c), 0x34, static_cast<void*>(nullptr), static_cast<void*>(nullptr), 0u,
               &at<void*>(obj, 0x2c));
    if (hr < 0) return hr;
    void* surface;
    hr = vcall(at<void*>(obj, 0x2c), 0x20, &surface, obj + 0x34);
    if (hr < 0) return hr;
    hr = vcall(at<void*>(obj, 0x10), 0x1c, 0u);
    if (hr < 0) return hr;
    return vcall(surface, 0x00, &guid(kIidIDirectDrawSurface7), &at<void*>(obj, 0x28));
}

}  // namespace

// Legt das Videoobjekt (0x5c Byte aus dem Heap ctx+0x10c, ctx = [[owner+0x74]+8]) für die Datei path an:
// Kritischer Abschnitt (+0x58), zwei Events (+0x44 manuell, +0x48 automatisch), AMMultiMediaStream mit Video auf
// einer DirectDraw-Oberfläche im ersten Format aus 0x1000eb00 und Audio über den Standard-Renderer, Filtergraph
// (+0x30) und IBasicAudio (+0x24). Gibt das Objekt zurück, 0 bei frühem Fehler; Fehler nach dem Anlegen der
// Oberfläche geben das Objekt halb fertig zurück (wie im Original, die Class Factory bleibt dann offen).
// FUNCTION: D3D 0x10015250
uint8_t* __cdecl video_stream_open_10015250(uint8_t* owner, uint32_t arg2, const char* path, uint32_t arg4) {
    uint8_t* ctx = at<uint8_t*>(at<uint8_t*>(owner, 0x74), 0x8);
    uint8_t* fmt_a;
    uint8_t* fmt_b;
    if (format_list_pick_1000eb00()(at<uint32_t>(ctx, 0x3a0), 0, &fmt_a, &fmt_b) != 1) return nullptr;
    uint8_t* obj = reinterpret_cast<uint8_t*>(
        static_cast<uintptr_t>(heap_alloc_zeroed_100165e0()(at<uint32_t>(ctx, 0x10c), 0x5c)));
    if (!obj) return nullptr;
    const uint32_t cs = heap_alloc_zeroed_100165e0()(at<uint32_t>(ctx, 0x10c), 0x18);
    at<uint32_t>(obj, 0x58) = cs;
    if (!cs) {
        debug_printf_10016040()(str(kStrNoMemory));
        heap_free_10016620()(u(obj));
        return nullptr;
    }
    crt_init_critsec_10017380()(cs);
    at<uint8_t*>(obj, 0x8) = owner;
    at<uint32_t>(obj, 0x0) = 0x5c;
    at<uint32_t>(obj, 0x4) = arg2;
    at<uint32_t>(obj, 0xc) = arg4;
    at<HANDLE>(obj, 0x44) = CreateEventA(nullptr, TRUE, FALSE, nullptr);
    at<HANDLE>(obj, 0x48) = CreateEventA(nullptr, FALSE, FALSE, nullptr);

    void* factory = nullptr;
    if (CoGetClassObject(guid(kClsidAMMultiMediaStream), 1, nullptr, guid(kIidIClassFactory), &factory) >= 0) {
        // IClassFactory::CreateInstance (+0x0c) auf IAMMultiMediaStream nach +0x20.
        HRESULT hr =
            vcall(factory, 0x0c, static_cast<void*>(nullptr), &guid(kIidIAMMultiMediaStream), &at<void*>(obj, 0x20));
        if (hr >= 0) {
            hr = video_stream_setup(obj, ctx, path, fmt_a);
            if (hr < 0) {  // 0x100154b4: nur den AMMultiMediaStream freigeben, Factory bleibt offen
                debug_printf_10016040()(str(kStrFailedHresult), hr);
                if (void* mms = at<void*>(obj, 0x20)) {
                    vcall<ULONG>(mms, 0x08);
                    at<void*>(obj, 0x20) = nullptr;
                }
                heap_free_10016620()(u(obj));
                return nullptr;
            }
            hr = vcall(at<void*>(obj, 0x20), 0x34, &at<void*>(obj, 0x30));  // GetFilterGraph
            if (hr < 0) {
                debug_printf_10016040()(str(kStrFailedHresult), hr);
                return obj;
            }
            hr = vcall(at<void*>(obj, 0x30), 0x00, &guid(kIidIBasicAudio), &at<void*>(obj, 0x24));
            if (hr < 0) {
                debug_printf_10016040()(str(kStrFailedHresult), hr);
                return obj;
            }
        }
        vcall<ULONG>(factory, 0x08);  // 0x10015531: Release der Class Factory
        if (hr >= 0) return obj;
    }
    debug_fatal_10016100()(str(kStrNeedDirectShow));
    heap_free_10016620()(u(obj));
    return nullptr;
}
D3D_HOOK(0x10015250, video_stream_open_10015250, "81 ec 88 02 00 00 8d 4c 24 10");
