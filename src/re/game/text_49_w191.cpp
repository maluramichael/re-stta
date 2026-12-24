// Nachbauten aus dem Adressbereich 0x490000 bis 0x49ffff (Welle 19, Paket 2, große Funktionen), Beleg ghidra/dump.py
// <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

// Original code in the player's exe (RST-4031).
namespace {
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);
}  // namespace

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

auto* const list_find_by_field8_record_49ec80 = re::orig<int __cdecl(void* list, int key, int record)>(0x49ec80);
}  // namespace
