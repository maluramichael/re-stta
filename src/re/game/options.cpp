// Spieloptionen (Registry-Wert "Options", 0x3c Byte). Beleg: ghidra/dump.py 0x402f90 0x402fe0 0x402f10 0x403a00
// 0x5317f0, Beschreibung in docs/start-und-schleife.md (Abschnitt Optionen).
#include "re.h"

#include <windows.h>
#include <rpc.h>

#include <cstring>

#pragma comment(lib, "rpcrt4.lib")

namespace {
int& g_sound_software_only = re::global<int>(0x5baf30);
const GUID& g_options_guid = re::global<const GUID>(0x55c2f8);  // Kennung am Anfang gültiger Optionen

auto* const sub_402f70 = re::orig<void __cdecl(void* options)>(0x402f70);
// Lautstärken 0..1, siehe sound.cpp
auto* const sound_set_volume_plain = re::orig<float __cdecl(float)>(0x4f5620);
auto* const sound_set_volume_channels = re::orig<float __cdecl(float)>(0x4f56a0);
auto* const sound_set_volume_flag4 = re::orig<float __cdecl(float)>(0x4f5770);
auto* const options_get = re::orig<uint8_t* __cdecl()>(0x402fd0);

template <class T>
T field(const void* options, int offset) {
    T v;
    std::memcpy(&v, static_cast<const uint8_t*>(options) + offset, sizeof v);
    return v;
}
}  // namespace

// Liest einen Binärwert aus HKLM\software\BTS\Stuff (Schlüssel wird bei Bedarf angelegt): 1 bei Erfolg, sonst -1.
// FUNCTION: STTA 0x5317f0
int __cdecl registry_read_struct(const char* name, void* data, DWORD size) {
    HKEY software = nullptr, stuff = nullptr;
    DWORD disposition = 0, type = 0;
    int result = -1;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "software", 0, 0x2001f, &software) == ERROR_SUCCESS &&
        RegCreateKeyExA(software, "BTS\\Stuff", 0, nullptr, 0, 0x2001f, nullptr, &stuff, &disposition) ==
            ERROR_SUCCESS &&
        RegQueryValueExA(stuff, name, nullptr, &type, static_cast<BYTE*>(data), &size) == ERROR_SUCCESS) {
        result = 1;
    }
    if (stuff) RegCloseKey(stuff);
    if (software) RegCloseKey(software);
    return result;
}
RE_HOOK(0x5317f0, registry_read_struct, "83 ec 14 56 8d 44 24 08 57 50");

// UuidCompare(a, b) == 0.
// FUNCTION: STTA 0x403a00
int __cdecl uuid_equal(const GUID* a, const GUID* b) {
    RPC_STATUS status;
    return UuidCompare(const_cast<GUID*>(a), const_cast<GUID*>(b), &status) == 0;
}
RE_HOOK(0x403a00, uuid_equal, "8b 4c 24 08 8b 54 24 04 8d 44 24 08");

// Standardwerte: Kennung, +0x10/+0x18/+0x1c = 2, +0x14/+0x20/+0x24 = 1, +0x28/+0x2c = 1.0, +0x30 = 0.3,
// +0x34 = 0.8. +0x38 bleibt unberührt.
// FUNCTION: STTA 0x402f10
void __cdecl options_defaults(void* options) {
    auto* o = static_cast<uint8_t*>(options);
    auto set = [o](int offset, auto v) { std::memcpy(o + offset, &v, sizeof v); };
    std::memcpy(o, &g_options_guid, sizeof(GUID));
    set(0x10, 2);
    set(0x14, 1);
    set(0x18, 2);
    set(0x1c, 2);
    set(0x20, 1);
    set(0x24, 1);
    set(0x28, 1.0f);
    set(0x2c, 1.0f);
    set(0x30, 0.3f);
    set(0x34, 0.8f);
}
RE_HOOK(0x402f10, options_defaults, "8b 44 24 04 8b 15 f8 c2 55 00");

// FUNCTION: STTA 0x402f90
void __cdecl options_read(void* options) {
    if (registry_read_struct("Options", options, 0x3c) == 1 &&
        uuid_equal(&g_options_guid, static_cast<GUID*>(options))) {
        return;
    }
    options_defaults(options);
    sub_402f70(options);
}
RE_HOOK(0x402f90, options_read, "56 8b 74 24 08 6a 3c");

// Optionen auf den Ton übertragen: +0x24 == 0 heißt nur Software-Ton; +0x2c, +0x30, +0x34 sind Lautstärken.
// FUNCTION: STTA 0x402fe0
void __cdecl options_apply(void* options) {
    g_sound_software_only = field<int>(options_get(), 0x24) == 0;
    sound_set_volume_plain(field<float>(options, 0x2c));
    sound_set_volume_channels(field<float>(options, 0x30));
    sound_set_volume_flag4(field<float>(options, 0x34));
}
RE_HOOK(0x402fe0, options_apply, "56 e8 ea ff ff ff 8b 50 24");
