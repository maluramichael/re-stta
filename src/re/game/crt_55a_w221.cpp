// CRT-Funktionen der Exe aus 0x550000 bis 0x550fff (Welle 22, Paket w22_0), nachgebaut aus der Disassembly, Beleg
// ghidra/dump.py <adresse>. Enthalten: strlen und die Zuweisung eines gelesenen Gleitkommawerts für scanf.
#include "re.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace {
auto* const crt_str_to_double_556e41 = re::orig<int __cdecl(uint32_t*, const char*)>(0x556e41);
auto* const crt_str_to_float_556e6e = re::orig<int __cdecl(uint32_t*, const char*)>(0x556e6e);
}  // namespace

// strlen: Anzahl der Zeichen bis zur ersten 0
// FUNCTION: STTA 0x550920
size_t __cdecl crt_strlen_550920(const char* s) {
    const char* p = s;
    while (*p != 0) ++p;
    return static_cast<size_t>(p - s);
}
RE_HOOK(0x550920, crt_strlen_550920, "8b 4c 24 04 f7 c1 03 00 00 00");

// Gelesenen Zahlentext für scanf zuweisen (Zeiger in 0x5ada48): flag != 0 als double (8 Byte), sonst als float
// (4 Byte) nach argument. EAX ist am Ende argument.
// FUNCTION: STTA 0x550d39
char* __cdecl __fassign(int flag, char* argument, char* number) {
    if (flag != 0) {
        uint32_t d[2];
        crt_str_to_double_556e41(d, number);
        memcpy(argument, d, sizeof d);
        return argument;
    }
    uint32_t v;
    crt_str_to_float_556e6e(&v, number);
    memcpy(argument, &v, sizeof v);
    return argument;
}
RE_HOOK(0x550d39, __fassign, "55 8b ec 51 51 83 7d 08 00");
