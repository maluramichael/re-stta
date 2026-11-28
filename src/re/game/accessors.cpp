// Triviale Zugriffsfunktionen (#3167): je ein Global lesen (mov eax,[g]; ret) oder schreiben, leere Funktionen,
// return 0 (nur mit Füll-NOPs dahinter, sonst überschriebe der 5-Byte-Sprung die nächste Funktion). Aus der
// Funktionsliste per Bytemuster erzeugt und einzeln per RE_HOOK mit allen Bytes geprüft. Namen nach dem Global
// (global_<adresse> = Bedeutung noch offen). Beleg: ghidra/dump.py <adresse>, docs/frame.md.
#include "re.h"

// FUNCTION: STTA 0x4014e0
int __cdecl terrain_render_setup_get() {
    return re::global<int>(0x5b1894);
}
RE_HOOK(0x4014e0, terrain_render_setup_get, "a1 94 18 5b 00 c3");

// FUNCTION: STTA 0x4014f0
int __cdecl terrain_render_get() {
    return re::global<int>(0x5b1890);
}
RE_HOOK(0x4014f0, terrain_render_get, "a1 90 18 5b 00 c3");

// FUNCTION: STTA 0x402470
void __cdecl unk_5b18a8_set(int value) {
    re::global<int>(0x5b18a8) = value;
}
RE_HOOK(0x402470, unk_5b18a8_set, "8b 44 24 04 a3 a8 18 5b 00 c3");

// FUNCTION: STTA 0x402d40
int __cdecl global_5b1908_get() {
    return re::global<int>(0x5b1908);
}
RE_HOOK(0x402d40, global_5b1908_get, "a1 08 19 5b 00 c3");

// FUNCTION: STTA 0x402da0
int __cdecl global_5b1910_get() {
    return re::global<int>(0x5b1910);
}
RE_HOOK(0x402da0, global_5b1910_get, "a1 10 19 5b 00 c3");

// FUNCTION: STTA 0x402db0
int __cdecl global_5b1b24_get() {
    return re::global<int>(0x5b1b24);
}
RE_HOOK(0x402db0, global_5b1b24_get, "a1 24 1b 5b 00 c3");

// FUNCTION: STTA 0x402e70
int __cdecl global_5b191c_get() {
    return re::global<int>(0x5b191c);
}
RE_HOOK(0x402e70, global_5b191c_get, "a1 1c 19 5b 00 c3");

// FUNCTION: STTA 0x403020
int __cdecl global_56078c_get() {
    return re::global<int>(0x56078c);
}
RE_HOOK(0x403020, global_56078c_get, "a1 8c 07 56 00 c3");

// FUNCTION: STTA 0x404190
int __cdecl global_5b1bb0_get() {
    return re::global<int>(0x5b1bb0);
}
RE_HOOK(0x404190, global_5b1bb0_get, "a1 b0 1b 5b 00 c3");

// FUNCTION: STTA 0x4042f0
int __cdecl global_5d2224_get() {
    return re::global<int>(0x5d2224);
}
RE_HOOK(0x4042f0, global_5d2224_get, "a1 24 22 5d 00 c3");

// FUNCTION: STTA 0x47a290
int __cdecl global_5b1c30_get() {
    return re::global<int>(0x5b1c30);
}
RE_HOOK(0x47a290, global_5b1c30_get, "a1 30 1c 5b 00 c3");

// FUNCTION: STTA 0x481b60
int __cdecl global_5d2220_get() {
    return re::global<int>(0x5d2220);
}
RE_HOOK(0x481b60, global_5d2220_get, "a1 20 22 5d 00 c3");

// FUNCTION: STTA 0x48b3b0
int __cdecl global_5b3140_get() {
    return re::global<int>(0x5b3140);
}
RE_HOOK(0x48b3b0, global_5b3140_get, "a1 40 31 5b 00 c3");

// FUNCTION: STTA 0x4b08d0
int __cdecl global_5b7b3c_get() {
    return re::global<int>(0x5b7b3c);
}
RE_HOOK(0x4b08d0, global_5b7b3c_get, "a1 3c 7b 5b 00 c3");

// FUNCTION: STTA 0x4c9850
void __cdecl noop_4c9850() {}
RE_HOOK(0x4c9850, noop_4c9850, "c3 90 90 90 90");

// FUNCTION: STTA 0x4edae0
int __cdecl global_5b7ec8_get() {
    return re::global<int>(0x5b7ec8);
}
RE_HOOK(0x4edae0, global_5b7ec8_get, "a1 c8 7e 5b 00 c3");

// FUNCTION: STTA 0x4eff40
int __cdecl global_5b7ed4_get() {
    return re::global<int>(0x5b7ed4);
}
RE_HOOK(0x4eff40, global_5b7ed4_get, "a1 d4 7e 5b 00 c3");

// FUNCTION: STTA 0x4eff50
int __cdecl global_5b7ed8_get() {
    return re::global<int>(0x5b7ed8);
}
RE_HOOK(0x4eff50, global_5b7ed8_get, "a1 d8 7e 5b 00 c3");

// FUNCTION: STTA 0x4eff60
int __cdecl global_5b7edc_get() {
    return re::global<int>(0x5b7edc);
}
RE_HOOK(0x4eff60, global_5b7edc_get, "a1 dc 7e 5b 00 c3");

// FUNCTION: STTA 0x4eff70
int __cdecl global_5b7ee0_get() {
    return re::global<int>(0x5b7ee0);
}
RE_HOOK(0x4eff70, global_5b7ee0_get, "a1 e0 7e 5b 00 c3");

// FUNCTION: STTA 0x4eff80
int __cdecl global_5b7ee4_get() {
    return re::global<int>(0x5b7ee4);
}
RE_HOOK(0x4eff80, global_5b7ee4_get, "a1 e4 7e 5b 00 c3");

// FUNCTION: STTA 0x4eff90
int __cdecl global_5b7ef0_get() {
    return re::global<int>(0x5b7ef0);
}
RE_HOOK(0x4eff90, global_5b7ef0_get, "a1 f0 7e 5b 00 c3");

// FUNCTION: STTA 0x4effa0
int __cdecl global_5b7f04_get() {
    return re::global<int>(0x5b7f04);
}
RE_HOOK(0x4effa0, global_5b7f04_get, "a1 04 7f 5b 00 c3");

// FUNCTION: STTA 0x4effb0
int __cdecl global_5b7ef4_get() {
    return re::global<int>(0x5b7ef4);
}
RE_HOOK(0x4effb0, global_5b7ef4_get, "a1 f4 7e 5b 00 c3");

// FUNCTION: STTA 0x4effc0
int __cdecl global_5b7ef8_get() {
    return re::global<int>(0x5b7ef8);
}
RE_HOOK(0x4effc0, global_5b7ef8_get, "a1 f8 7e 5b 00 c3");

// FUNCTION: STTA 0x4effd0
int __cdecl global_5b7e88_get() {
    return re::global<int>(0x5b7e88);
}
RE_HOOK(0x4effd0, global_5b7e88_get, "a1 88 7e 5b 00 c3");

// FUNCTION: STTA 0x4f0000
int __cdecl global_5b7e94_get() {
    return re::global<int>(0x5b7e94);
}
RE_HOOK(0x4f0000, global_5b7e94_get, "a1 94 7e 5b 00 c3");

// FUNCTION: STTA 0x4f0010
int __cdecl global_5b7eac_get() {
    return re::global<int>(0x5b7eac);
}
RE_HOOK(0x4f0010, global_5b7eac_get, "a1 ac 7e 5b 00 c3");

// FUNCTION: STTA 0x4f0020
int __cdecl global_5b7ec4_get() {
    return re::global<int>(0x5b7ec4);
}
RE_HOOK(0x4f0020, global_5b7ec4_get, "a1 c4 7e 5b 00 c3");

// FUNCTION: STTA 0x4f0030
int __cdecl global_5b7ecc_get() {
    return re::global<int>(0x5b7ecc);
}
RE_HOOK(0x4f0030, global_5b7ecc_get, "a1 cc 7e 5b 00 c3");

// FUNCTION: STTA 0x4f0040
int __cdecl global_5b7ed0_get() {
    return re::global<int>(0x5b7ed0);
}
RE_HOOK(0x4f0040, global_5b7ed0_get, "a1 d0 7e 5b 00 c3");

// FUNCTION: STTA 0x4f0050
int __cdecl global_5b7f08_get() {
    return re::global<int>(0x5b7f08);
}
RE_HOOK(0x4f0050, global_5b7f08_get, "a1 08 7f 5b 00 c3");

// FUNCTION: STTA 0x4f0060
int __cdecl global_5b7efc_get() {
    return re::global<int>(0x5b7efc);
}
RE_HOOK(0x4f0060, global_5b7efc_get, "a1 fc 7e 5b 00 c3");

// FUNCTION: STTA 0x4f0070
int __cdecl global_5b7f00_get() {
    return re::global<int>(0x5b7f00);
}
RE_HOOK(0x4f0070, global_5b7f00_get, "a1 00 7f 5b 00 c3");

// FUNCTION: STTA 0x4f0080
int __cdecl global_5b7f14_get() {
    return re::global<int>(0x5b7f14);
}
RE_HOOK(0x4f0080, global_5b7f14_get, "a1 14 7f 5b 00 c3");

// FUNCTION: STTA 0x4f0090
int __cdecl global_5b7f18_get() {
    return re::global<int>(0x5b7f18);
}
RE_HOOK(0x4f0090, global_5b7f18_get, "a1 18 7f 5b 00 c3");

// FUNCTION: STTA 0x4f00a0
int __cdecl global_5b7f20_get() {
    return re::global<int>(0x5b7f20);
}
RE_HOOK(0x4f00a0, global_5b7f20_get, "a1 20 7f 5b 00 c3");

// FUNCTION: STTA 0x4f00b0
int __cdecl global_5b7f1c_get() {
    return re::global<int>(0x5b7f1c);
}
RE_HOOK(0x4f00b0, global_5b7f1c_get, "a1 1c 7f 5b 00 c3");

// FUNCTION: STTA 0x4f00c0
int __cdecl global_5b7ff0_get() {
    return re::global<int>(0x5b7ff0);
}
RE_HOOK(0x4f00c0, global_5b7ff0_get, "a1 f0 7f 5b 00 c3");

// FUNCTION: STTA 0x4f0370
int __cdecl global_5b7ff4_get() {
    return re::global<int>(0x5b7ff4);
}
RE_HOOK(0x4f0370, global_5b7ff4_get, "a1 f4 7f 5b 00 c3");

// FUNCTION: STTA 0x4f0740
int __cdecl global_5b861c_get() {
    return re::global<int>(0x5b861c);
}
RE_HOOK(0x4f0740, global_5b861c_get, "a1 1c 86 5b 00 c3");

// FUNCTION: STTA 0x4f0ca0
int __cdecl global_5b7ff8_get() {
    return re::global<int>(0x5b7ff8);
}
RE_HOOK(0x4f0ca0, global_5b7ff8_get, "a1 f8 7f 5b 00 c3");

// FUNCTION: STTA 0x4f0cb0
int __cdecl global_5b7ffc_get() {
    return re::global<int>(0x5b7ffc);
}
RE_HOOK(0x4f0cb0, global_5b7ffc_get, "a1 fc 7f 5b 00 c3");

// FUNCTION: STTA 0x4f0cc0
int __cdecl global_5b82c8_get() {
    return re::global<int>(0x5b82c8);
}
RE_HOOK(0x4f0cc0, global_5b82c8_get, "a1 c8 82 5b 00 c3");

// FUNCTION: STTA 0x4f3a30
int __cdecl global_5b7e84_get() {
    return re::global<int>(0x5b7e84);
}
RE_HOOK(0x4f3a30, global_5b7e84_get, "a1 84 7e 5b 00 c3");

// FUNCTION: STTA 0x51ac80
int __cdecl global_5bb1a0_get() {
    return re::global<int>(0x5bb1a0);
}
RE_HOOK(0x51ac80, global_5bb1a0_get, "a1 a0 b1 5b 00 c3");

// FUNCTION: STTA 0x52b8f0
int __cdecl global_5bb1a4_get() {
    return re::global<int>(0x5bb1a4);
}
RE_HOOK(0x52b8f0, global_5bb1a4_get, "a1 a4 b1 5b 00 c3");

// FUNCTION: STTA 0x533eb0
int __cdecl frame_start_ms_get() {
    return re::global<int>(0x5bc310);
}
RE_HOOK(0x533eb0, frame_start_ms_get, "a1 10 c3 5b 00 c3");

// FUNCTION: STTA 0x5383c0
int __cdecl global_5bcaf8_get() {
    return re::global<int>(0x5bcaf8);
}
RE_HOOK(0x5383c0, global_5bcaf8_get, "a1 f8 ca 5b 00 c3");

// FUNCTION: STTA 0x538540
void __cdecl global_5bcb18_set(int value) {
    re::global<int>(0x5bcb18) = value;
}
RE_HOOK(0x538540, global_5bcb18_set, "8b 44 24 04 a3 18 cb 5b 00 c3");

// FUNCTION: STTA 0x53f4f0
int __cdecl return_zero_53f4f0() {
    return 0;
}
RE_HOOK(0x53f4f0, return_zero_53f4f0, "33 c0 c3 90 90");


// game_shutdown: Empfänger 0x5b1b24 bekommt Nachricht 2 (die einzige Art, die message_deliver auch gesperrten
// Empfängern zustellt; vermutlich Zerstören, nicht verifiziert), dann Zeiger nullen.
// FUNCTION: STTA 0x402d10
void __cdecl global_5b1b24_release() {
    auto*& to = re::global<void*>(0x5b1b24);
    if (!to) return;
    re::orig<int __cdecl(void*, int, int, int)>(0x5381c0)(to, 2, 0, 0);  // input_dispatch
    to = nullptr;
}
RE_HOOK(0x402d10, global_5b1b24_release, "a1 24 1b 5b 00 85 c0 74 19");
