// Nachbauten aus dem Adressbereich 0x440000 bis 0x44ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
auto* const input_dispatch = re::orig<int __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
}  // namespace

// Ziel +0x308: Nachricht 0x415, bei Ergebnis 0 wird +0x308 gelöscht.
// FUNCTION: STTA 0x441240
int __cdecl dispatch_415_441240(void* p) {
    int r = 0;
    if (at<int>(p, 0x308) != 0) {
        void* t = send_11a_49ad60(at<int>(p, 0x308));
        if (t) {
            r = input_dispatch(at<int>(t, 0xcc), 0x415, nullptr, nullptr);
            if (r == 0) at<int>(p, 0x308) = 0;
        }
    }
    return r;
}
RE_HOOK(0x441240, dispatch_415_441240, "56 8b 74 24 08 8b 86 08 03 00 00");
