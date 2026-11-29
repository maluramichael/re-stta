// Nachbauten aus dem Adressbereich 0x4e0000 bis 0x4effff (Missionsskript-Schritte), Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const global_5b82c8_get = re::orig<int __cdecl()>(0x4f0cc0);
auto* const send_1713_530c70 = re::orig<int __cdecl(int, int)>(0x530c70);

const char* str(uint32_t addr) { return reinterpret_cast<const char*>(addr); }

void* enable_major_reid(const char* s, void* p, int offset) {
    bt_log(s);
    void* r = send_11a_49ad60(at(p, offset));
    if (r) at<uint32_t>(r, 0x18) &= 0xef3fffff;
    return r;
}
}  // namespace

// FUNCTION: STTA 0x4e5580
void* __cdecl clear_and_flag40_4e5580(void* p) {
    at(p, 0x220) = 0;
    at(p, 0x21c) = 0;
    void* o = at<void*>(p, 0x218);
    at<uint32_t>(o, 0xc) |= 0x40;
    return o;
}
RE_HOOK(0x4e5580, clear_and_flag40_4e5580, "8b 44 24 04 33 c9 89 88 20 02 00 00");

// C1M1A "Enable Major Reid": Rückgabe wie EAX (Objekt oder 0)
// FUNCTION: STTA 0x4e87f0
void* __cdecl c1m1a_enable_major_reid_4e87f0(void* p) { return enable_major_reid(str(0x57b410), p, 0x64); }
RE_HOOK(0x4e87f0, c1m1a_enable_major_reid_4e87f0, "68 10 b4 57 00 e8 06 96 04 00");

// FUNCTION: STTA 0x4e8d70
void* __cdecl c1m1a_halt_mission_4e8d70(void* p) {
    bt_log(str(0x57b488));
    at(p, 0x48) = 10;
    at(p, 0x4c) = at(p, 0x50);
    return p;
}
RE_HOOK(0x4e8d70, c1m1a_halt_mission_4e8d70, "68 88 b4 57 00 e8 86 90 04 00");

// FUNCTION: STTA 0x4ea8b0
void* __cdecl c1m1c_init_event_icons_4ea8b0(void* p) {
    bt_log(str(0x57beb0));
    at(p, 0x12c) = -1;
    return p;
}
RE_HOOK(0x4ea8b0, c1m1c_init_event_icons_4ea8b0, "68 b0 be 57 00 e8 46 75 04 00");

// Ruft send_1713 mit global_5b82c8 und c, setzt in *flags Bit 0x2000 zurück und Bit 0x1000 an. Rückgabe flags.
// FUNCTION: STTA 0x4ea8e0
uint32_t* __cdecl set_flag1000_4ea8e0(int, uint32_t* flags, int c) {
    send_1713_530c70(global_5b82c8_get(), c);
    *flags = (*flags & 0xffffdfff) | 0x1000;
    return flags;
}
RE_HOOK(0x4ea8e0, set_flag1000_4ea8e0, "8b 44 24 0c 50 e8 d6 63 00 00");

// FUNCTION: STTA 0x4ecb20
void* __cdecl c1m1d_enable_major_reid_4ecb20(void* p) { return enable_major_reid(str(0x57ca4c), p, 0x5c); }
RE_HOOK(0x4ecb20, c1m1d_enable_major_reid_4ecb20, "68 4c ca 57 00 e8 d6 52 04 00");

// FUNCTION: STTA 0x4ecbd0
void* __cdecl c1m1d_halt_mission_4ecbd0(void* p) {
    bt_log(str(0x57ca68));
    const int old = at(p, 0x44);
    at(p, 0x44) = 0xb;
    at(p, 0x48) = old;
    return p;
}
RE_HOOK(0x4ecbd0, c1m1d_halt_mission_4ecbd0, "68 68 ca 57 00 e8 26 52 04 00");

namespace {
auto* const input_dispatch_4e = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const send_11b_49adc0 = re::orig<uint8_t* __cdecl()>(0x49adc0);
auto* const list_first_4e = re::orig<uint8_t* __cdecl(void*)>(0x53c140);
auto* const list_next_4e = re::orig<uint8_t* __cdecl(void*, void*)>(0x53bf90);

// bt_log(s), dann Callback cb als Nachricht 0x12b an das Objekt aus global_5b7ec4; Rückgabe wie EAX.
int find_special_units(const char* s, uint32_t cb, void* p) {
    bt_log(s);
    return input_dispatch_4e(global_5b7ec4_get(), 0x12b, static_cast<int>(cb), reinterpret_cast<int>(p));
}
}  // namespace

// FUNCTION: STTA 0x4e16e0
int __cdecl c3m5_find_special_units_4e16e0(void* p) { return find_special_units(str(0x579aa4), 0x4e1710, p); }
RE_HOOK(0x4e16e0, c3m5_find_special_units_4e16e0, "68 a4 9a 57 00 e8 16 07 05 00");

// Missionsschritt C3M5 "Cheng switches to stealth mode": Nachricht 0x21e (0, 0) an das Objekt zur id in +0x6c.
// Rückgabe wie EAX.
// FUNCTION: STTA 0x4e1b70
int __cdecl c3m5_cheng_stealth_4e1b70(void* p) {
    bt_log(str(0x579ba0));
    void* r = send_11a_49ad60(at(p, 0x6c));
    return r ? input_dispatch_4e(at(r, 0xcc), 0x21e, 0, 0) : 0;
}
RE_HOOK(0x4e1b70, c3m5_cheng_stealth_4e1b70, "68 a0 9b 57 00 e8 86 02 05 00");

// Setzt Bits 0x600000 in +0x18 bei allen Listeneinträgen (Liste ab +0xc des Objekts aus send_11b) mit Typ +0x1c == 0x41
// FUNCTION: STTA 0x4e3d70
int __cdecl flag_list_entries_41_4e3d70() {
    uint8_t* const list = send_11b_49adc0() + 0xc;
    for (uint8_t* e = list_first_4e(list); e; e = list_next_4e(list, e))
        if (at(e, 0x1c) == 0x41) at<uint32_t>(e, 0x18) |= 0x600000;
    return 0;
}
RE_HOOK(0x4e3d70, flag_list_entries_41_4e3d70, "56 e8 4a 70 fb ff 8d 70 0c");

// 1, wenn Nachricht 0x255 an das Objekt zur id in +0x68 den Wert expect liefert
// FUNCTION: STTA 0x4e88e0
int __cdecl send_255_equals_4e88e0(void* p, int expect) {
    void* r = send_11a_49ad60(at(p, 0x68));
    if (r && input_dispatch_4e(at(r, 0xcc), 0x255, 0, 0) == expect) return 1;
    return 0;
}
RE_HOOK(0x4e88e0, send_255_equals_4e88e0, "8b 44 24 04 8b 48 68 51");

// FUNCTION: STTA 0x4ea7f0
int __cdecl c1m1c_find_special_units_4ea7f0(void* p) { return find_special_units(str(0x57be78), 0x4ea820, p); }
RE_HOOK(0x4ea7f0, c1m1c_find_special_units_4ea7f0, "68 78 be 57 00 e8 06 76 04 00");

// FUNCTION: STTA 0x4ec3b0
int __cdecl c1m1d_find_special_units_4ec3b0(void* p) { return find_special_units(str(0x57c98c), 0x4ec3e0, p); }
RE_HOOK(0x4ec3b0, c1m1d_find_special_units_4ec3b0, "68 8c c9 57 00 e8 46 5a 04 00");

// ---- Paket w6_2
namespace {
auto* const w_global_5b7e88_get = re::orig<int __cdecl()>(0x4effd0);
auto* const w_strcmpi = re::orig<int __cdecl(const char*, const char*)>(0x54e130);

// Alle Einträge der "Computer"-Liste (Nachricht 0x124): f(Eintrag) für Typ type.
template <class F>
void for_computer_units(int type, F f) {
    const int q = input_dispatch_4e(global_5b7ec4_get(), 0x124, 0x56107c, 0);
    uint8_t* l = reinterpret_cast<uint8_t*>(q) + 0xc;
    for (uint8_t* n = list_first_4e(l); n; n = list_next_4e(l, n))
        if (at(n, 0x1c) == type) f(n);
}
}  // namespace

// Setzt Vec3 aus *v (12 Byte) als global(0x5b7f18)+0x18. Davor Nachricht 0x629 (Adresse des zweiten Stack-Arguments, 0)
// an global(0x5b7ecc). Naked, weil das Original die Stack-Adresse [esp+8] weitergibt.
// FUNCTION: STTA 0x4e2440
__declspec(naked) void __cdecl dispatch_629_set_vec3_4e2440(void* v) {
    __asm {
        mov eax, 0x4f0030
        call eax
        test eax, eax
        jz L1
        lea ecx, [esp + 8]
        push 0
        push ecx
        push 0x629
        push eax
        mov eax, 0x5381c0
        call eax
        add esp, 0x10
    L1:
        mov eax, 0x4f0090
        call eax
        test eax, eax
        jz Lend
        mov ecx, [esp + 4]
        test ecx, ecx
        jz Lend
        mov edx, [ecx]
        add eax, 0x18
        mov [eax], edx
        mov edx, [ecx + 4]
        mov [eax + 4], edx
        mov ecx, [ecx + 8]
        mov [eax + 8], ecx
    Lend:
        ret
    }
}
RE_HOOK(0x4e2440, dispatch_629_set_vec3_4e2440, "e8 eb db 00 00 85 c0");

// Flag 0x40000 in +0xc: gesetzt: +0xc |= 0x100000 und +0x138 = v, sonst Meldung an global 0x5b82c8. Danach 0x40000 setzen.
// FUNCTION: STTA 0x4e3e10
uint32_t __cdecl flag_40000_set_138_4e3e10(int unused, void* p, int v) {
    const uint32_t f = at<uint32_t>(p, 0xc);
    if (f & 0x40000) {
        at<uint32_t>(p, 0xc) = f | 0x100000;
        at(p, 0x138) = v;
    } else {
        send_1713_530c70(global_5b82c8_get(), v);
    }
    const uint32_t n = at<uint32_t>(p, 0xc) | 0x40000;
    at<uint32_t>(p, 0xc) = n;
    return n;
}
RE_HOOK(0x4e3e10, flag_40000_set_138_4e3e10, "56 8b 74 24 0c 8b 46 0c");

// Typ-0x15-Einheiten der Computer-Liste: Nachricht 0x360 (1, 0).
// FUNCTION: STTA 0x4e5310
int __cdecl computer_units_15_dispatch_360_4e5310() {
    for_computer_units(0x15, [](uint8_t* n) { input_dispatch_4e(at(n, 0xcc), 0x360, 1, 0); });
    return 0;
}
RE_HOOK(0x4e5310, computer_units_15_dispatch_360_4e5310, "56 57 6a 00 68 7c 10 56 00");

// FUNCTION: STTA 0x4e82a0
int __cdecl c1m1a_special_unit_reid_4e82a0(void* a, void* b) {
    if ((at<uint32_t>(a, 0x18) & 0x10000) && w_strcmpi(&at<char>(a, 0x100), str(0x57b2d8)) == 0) {
        bt_log(str(0x57b2bc));
        at(b, 0x64) = at(a, 0x10);
    }
    return 1;
}
RE_HOOK(0x4e82a0, c1m1a_special_unit_reid_4e82a0, "56 8b 74 24 08 f7 46 18 00 00 01 00");

// Quadratsumme (+0x34, +0x38, +0x3c) des Datenblocks (+0xc4) der Einheit zu b+0x68 kleiner als Konstante 0x55c55c?
// x87 wie im Original (a*a + b*b) + c*c in Reihenfolge; NaN ergibt 1 (TEST AH,1 nach FCOMP).
// FUNCTION: STTA 0x4e83a0
__declspec(naked) int __cdecl speed_sq_below_limit_4e83a0(int a, void* b) {
    __asm {
        mov eax, [esp + 8]
        mov ecx, [eax + 0x68]
        push ecx
        mov eax, 0x49ad60
        call eax
        add esp, 4
        test eax, eax
        jz Lzero
        mov eax, [eax + 0xc4]
        fld dword ptr [eax + 0x3c]
        fld dword ptr [eax + 0x38]
        fld dword ptr [eax + 0x34]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st(0)
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st(0)
        mov edx, 0x55c55c
        fcomp dword ptr [edx]
        fstp st(0)
        fnstsw ax
        fstp st(0)
        test ah, 1
        fstp st(0)
        jz Lzero
        mov eax, 1
        ret
    Lzero:
        xor eax, eax
        ret
    }
}
RE_HOOK(0x4e83a0, speed_sq_below_limit_4e83a0, "8b 44 24 08 8b 48 68 51");

// FUNCTION: STTA 0x4e9930
int __cdecl c1m1b_mission_completed_4e9930(int unused, void* p, int v) {
    if (v != 0x80) return 0;
    bt_log(str(0x57b964));
    input_dispatch_4e(w_global_5b7e88_get(), 0x924, 1, 0);
    at(p, 0xc4) = 3;
    at(p, 0xbc) = 0;
    at<uint32_t>(p, 0) |= 0x80;
    return reinterpret_cast<int>(p);
}
RE_HOOK(0x4e9930, c1m1b_mission_completed_4e9930, "81 7c 24 0c 80 00 00 00");

// Typ-0x1c-Einheiten der Computer-Liste: Wert im Datenblock +0xc4/+0x44 und +0x90 mit Konstante 0x55c308 multiplizieren.
// FUNCTION: STTA 0x4eae80
int __cdecl computer_units_1c_scale_4eae80() {
    const float k = re::global<const float>(0x55c308);
    for_computer_units(0x1c, [k](uint8_t* n) {
        uint8_t* d = reinterpret_cast<uint8_t*>(at(n, 0xc4));
        at<float>(d, 0x44) = at<float>(d, 0x44) * k;
        at<float>(n, 0x90) = at<float>(n, 0x90) * k;
    });
    return 0;
}
RE_HOOK(0x4eae80, computer_units_1c_scale_4eae80, "56 6a 00 68 7c 10 56 00");

// Liste von 18 Einträgen (28 Byte ab +0x15c im Datenblock von a->+0x2c->+8): Eintrag mit Schlüssel b liefert 4, wenn
// Feld +0x160 == 1, sonst 2. Nicht gefunden oder Zeiger fehlen: 1.
// FUNCTION: STTA 0x4eb130
int __cdecl slot_state_4eb130(void* a, int b) {
    if (a) {
        void* m = at<void*>(a, 0x2c);
        if (m) {
            void* o = at<void*>(m, 8);
            if (o) {
                for (int i = 0; i < 0x12; ++i)
                    if (at(o, 0x15c + i * 0x1c) == b) return at(o, 0x160 + i * 0x1c) != 1 ? 2 : 4;
            }
        }
    }
    return 1;
}
RE_HOOK(0x4eb130, slot_state_4eb130, "8b 44 24 04 56 85 c0 74 27");

// FUNCTION: STTA 0x4ec3e0
int __cdecl c1m1d_special_unit_reid_4ec3e0(void* a, void* b) {
    if ((at<uint32_t>(a, 0x18) & 0x10000) && w_strcmpi(&at<char>(a, 0x100), str(0x57b2d8)) == 0) {
        bt_log(str(0x57c9a8));
        at(b, 0x5c) = at(a, 0x10);
        at<uint32_t>(a, 0x18) &= 0xef1fffff;
    }
    return 1;
}
RE_HOOK(0x4ec3e0, c1m1d_special_unit_reid_4ec3e0, "56 8b 74 24 08 f7 46 18 00 00 01 00");

// Zustand +0x48 nach +0x44, +0x6c = 0, Flags (+0) ohne 0x600000 und je nach Zustand 2..10 ein weiteres Bit weniger.
// FUNCTION: STTA 0x4ecb50
uint32_t __cdecl clear_state_bits_4ecb50(int unused, void* p) {
    const int v = at(p, 0x48);
    uint32_t m = at<uint32_t>(p, 0) & 0xff9fffff;
    at(p, 0x44) = v;
    at(p, 0x6c) = 0;
    at<uint32_t>(p, 0) = m;
    switch (v) {
        case 2: m &= 0xfffffff7; break;
        case 3: m &= 0xffffffdf; break;
        case 4: m &= 0xffffff7f; break;
        case 5: m &= 0xfffffeff; break;
        case 6:
        case 7: m &= 0xffe7fbff; break;
        case 8: m &= 0xffffefff; break;
        case 9: m &= 0xffffdfff; break;
        case 10: m &= 0xffffbfff; break;
        default: return m;
    }
    at<uint32_t>(p, 0) = m;
    return m;
}
RE_HOOK(0x4ecb50, clear_state_bits_4ecb50, "8b 4c 24 08 8b 51 48 8b 01 89 51 44");
