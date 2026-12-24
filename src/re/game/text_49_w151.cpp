// Nachbauten aus dem Adressbereich 0x490000 bis 0x49ffff (Welle 15, Paket 5: Steuerung entlang Routen, Ausweichen,
// Farbe am Ort), Beleg ghidra/dump.py <adresse>. Alle Funktionen x87-lastig und darum 1:1 aus dem Maschinencode als
// naked asm.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
template <class T = int>
T& at(int p, int offset) {
    return at<T>(reinterpret_cast<void*>(p), offset);
}
}  // namespace
