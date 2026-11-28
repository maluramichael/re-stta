// Spieloptionen (Registry-Wert "Options", 0x3c Byte). Beleg: ghidra/dump.py 0x402f90 0x402fe0,
// Beschreibung in docs/start-und-schleife.md (Abschnitt Optionen).
#include "re.h"

namespace {
int& g_sound_software_only = re::global<int>(0x5baf30);

// Liest eine Struktur aus der Registry, 1 bei Erfolg.
auto* const registry_read_struct = re::orig<int __cdecl(const char* name, void* data, int size)>(0x5317f0);
auto* const sub_403a00 = re::orig<int __cdecl(const void* reference, void* options)>(0x403a00);  // Prüfung
auto* const sub_402f10 = re::orig<void __cdecl(void* options)>(0x402f10);  // vermutlich Standardwerte
auto* const sub_402f70 = re::orig<void __cdecl(void* options)>(0x402f70);
auto* const sub_4f5620 = re::orig<void __cdecl(int)>(0x4f5620);  // bekommt Optionen +0x2c
auto* const sub_4f56a0 = re::orig<void __cdecl(int)>(0x4f56a0);  // bekommt Optionen +0x30
auto* const sub_4f5770 = re::orig<void __cdecl(int)>(0x4f5770);  // bekommt Optionen +0x34
auto* const options_get = re::orig<uint8_t* __cdecl()>(0x402fd0);

int field(const void* options, int offset) {
    return *reinterpret_cast<const int*>(static_cast<const uint8_t*>(options) + offset);
}
}  // namespace

// FUNCTION: STTA 0x402f90
void __cdecl options_read(void* options) {
    if (registry_read_struct("Options", options, 0x3c) == 1 && sub_403a00(reinterpret_cast<void*>(0x55c2f8), options)) {
        return;
    }
    sub_402f10(options);
    sub_402f70(options);
}
RE_HOOK(0x402f90, options_read, "56 8b 74 24 08 6a 3c");

// Optionen auf den Ton übertragen: +0x24 == 0 heißt nur Software-Ton; +0x2c, +0x30, +0x34 an drei Setter
// (vermutlich Lautstärken, nicht verifiziert).
// FUNCTION: STTA 0x402fe0
void __cdecl options_apply(void* options) {
    g_sound_software_only = field(options_get(), 0x24) == 0;
    sub_4f5620(field(options, 0x2c));
    sub_4f56a0(field(options, 0x30));
    sub_4f5770(field(options, 0x34));
}
RE_HOOK(0x402fe0, options_apply, "56 e8 ea ff ff ff 8b 50 24");
