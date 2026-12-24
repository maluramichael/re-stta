// Nachbauten aus dem Adressbereich 0x490000 bis 0x49ffff (Welle 19, Paket w19_1), Beleg ghidra/dump.py <adresse>.
// Bildschirm-Einblendung eines Objekts (0x495ea0): x87 mit Zwischenwerten im Register, darum 1:1 aus dem Maschinencode
// als naked asm (Aufrufe über die Originaladressen, Namen im Kommentar).
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
}  // namespace
