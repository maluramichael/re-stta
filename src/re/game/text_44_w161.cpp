// Nachbauten aus dem Adressbereich 0x440000 bis 0x44ffff (Welle 16, Paket w16_2), Beleg ghidra/dump.py <adresse>.
// Ausrichtung und Treffer-Effekte, x87-lastig, darum als naked asm nach der Disassembly.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
}  // namespace
