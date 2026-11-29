// Nachbauten aus dem Adressbereich 0x410000 bis 0x41ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
}  // namespace

// Die folgenden Prüfungen liefern 1 für eine feste Menge von Kennungen, sonst 0.
// FUNCTION: STTA 0x41f900
int __cdecl id_in_set_41f900(int id) {
    switch (id) {
        case 0x5d: case 0x5f: case 0x61: case 0x63: case 0x65: case 0x67: case 0x69: case 0x6b: case 0x6d:
        case 0x6f: case 0x71: case 0x73: case 0x75: case 0x79: case 0x7b: case 0x7d: case 0x7f: case 0x8d:
            return 1;
        default:
            return 0;
    }
}
RE_HOOK(0x41f900, id_in_set_41f900, "8b 44 24 04 83 c0 a3");

// FUNCTION: STTA 0x41f960
int __cdecl id_in_set_41f960(int id) {
    switch (id) {
        case 0x5c: case 0x5d: case 0x62: case 0x63: case 0x68: case 0x69: case 0x74: case 0x75:
            return 1;
        default:
            return 0;
    }
}
RE_HOOK(0x41f960, id_in_set_41f960, "8b 44 24 04 83 c0 a4");

// FUNCTION: STTA 0x41f9b0
int __cdecl id_in_set_41f9b0(int id) {
    switch (id) {
        case 0x5e: case 0x5f: case 0x64: case 0x65: case 0x6a: case 0x6b:
            return 1;
        default:
            return 0;
    }
}
RE_HOOK(0x41f9b0, id_in_set_41f9b0, "8b 44 24 04 83 c0 a2");

// FUNCTION: STTA 0x41f9f0
int __cdecl id_in_set_41f9f0(int id) {
    switch (id) {
        case 0x60: case 0x61: case 0x66: case 0x67: case 0x6c: case 0x6d: case 0x6e: case 0x6f: case 0x70:
        case 0x71: case 0x72: case 0x73: case 0x78: case 0x79: case 0x7a: case 0x7b: case 0x7c: case 0x7d:
        case 0x7e: case 0x7f: case 0x80: case 0x84: case 0x87: case 0x88: case 0x89: case 0x8a: case 0x8b:
        case 0x8c: case 0x8d: case 0x8e: case 0xd3: case 0xd4: case 0xd5:
            return 1;
        default:
            return 0;
    }
}
RE_HOOK(0x41f9f0, id_in_set_41f9f0, "8b 44 24 04 83 c0 a0");

// FUNCTION: STTA 0x41faa0
int __cdecl id_in_set_41faa0(int id) {
    switch (id) {
        case 0x60: case 0x61: case 0x66: case 0x67: case 0x6c: case 0x6d:
            return 1;
        default:
            return 0;
    }
}
RE_HOOK(0x41faa0, id_in_set_41faa0, "8b 44 24 04 83 c0 a0");

// FUNCTION: STTA 0x41fb40
int __cdecl id_in_set_41fb40(int id) {
    switch (id) {
        case 0x6e: case 0x6f: case 0x70: case 0x71: case 0x72: case 0x73: case 0x8b: case 0x8c: case 0x8d:
        case 0x8e:
            return 1;
        default:
            return 0;
    }
}
RE_HOOK(0x41fb40, id_in_set_41fb40, "8b 44 24 04 83 c0 92");

// FUNCTION: STTA 0x41fb90
int __cdecl id_in_set_41fb90(int id) {
    switch (id) {
        case 0x7a: case 0x7b: case 0x87: case 0x88:
            return 1;
        default:
            return 0;
    }
}
RE_HOOK(0x41fb90, id_in_set_41fb90, "8b 44 24 04 83 c0 86");

// Klasse 1, 2 oder 3 einer Kennung (0x5c bis 0x75 gruppiert, sonst 3).
// FUNCTION: STTA 0x41fae0
int __cdecl id_class_41fae0(int id) {
    switch (id) {
        case 0x5c: case 0x5d: case 0x62: case 0x63: case 0x68: case 0x69: case 0x74: case 0x75:
            return 1;
        case 0x5e: case 0x5f: case 0x64: case 0x65: case 0x6a: case 0x6b:
            return 2;
        default:
            return 3;
    }
}
RE_HOOK(0x41fae0, id_class_41fae0, "8b 44 24 04 83 c0 a4 83 f8 19");

namespace {
auto* const input_dispatch = re::orig<int __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
}  // namespace

// Nachricht 0x262 an das Ziel bei +0x26c/+0xcc; ist in +0x28 Bit 8 gesetzt, +0x314 = 1 und Nachricht 0x244.
// Ergebnis: Antwort der zweiten Nachricht, sonst der Wert aus +0x28.
// FUNCTION: STTA 0x416530
int __cdecl input_dispatch_262_416530(void* p) {
    input_dispatch(at<int>(at<void*>(p, 0x26c), 0xcc), 0x262, nullptr, nullptr);
    int r = at<int>(p, 0x28);
    if (r & 0x100) {
        at<int>(p, 0x314) = 1;
        r = input_dispatch(at<int>(at<void*>(p, 0x26c), 0xcc), 0x244, nullptr, nullptr);
    }
    return r;
}
RE_HOOK(0x416530, input_dispatch_262_416530, "56 8b 74 24 08 6a 00 6a 00");
