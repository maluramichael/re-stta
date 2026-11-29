// Nachbauten aus dem Adressbereich 0x4e0000 bis 0x4effff (Missionsskript-Schritte), Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
const float& x7_const_55c308 = re::global<const float>(0x55c308);
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
auto* const bt_log = re::orig<int __cdecl(const char*, ...)>(0x531e00);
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
auto* const input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const send_11b_49adc0 = re::orig<uint8_t* __cdecl()>(0x49adc0);
auto* const list_first = re::orig<uint8_t* __cdecl(void*)>(0x53c140);
auto* const list_next = re::orig<uint8_t* __cdecl(void*, void*)>(0x53bf90);

// bt_log(s), dann Callback cb als Nachricht 0x12b an das Objekt aus global_5b7ec4; Rückgabe wie EAX.
int find_special_units(const char* s, uint32_t cb, void* p) {
    bt_log(s);
    return input_dispatch(global_5b7ec4_get(), 0x12b, static_cast<int>(cb), reinterpret_cast<int>(p));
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
    return r ? input_dispatch(at(r, 0xcc), 0x21e, 0, 0) : 0;
}
RE_HOOK(0x4e1b70, c3m5_cheng_stealth_4e1b70, "68 a0 9b 57 00 e8 86 02 05 00");

// Setzt Bits 0x600000 in +0x18 bei allen Listeneinträgen (Liste ab +0xc des Objekts aus send_11b) mit Typ +0x1c == 0x41
// FUNCTION: STTA 0x4e3d70
int __cdecl flag_list_entries_41_4e3d70() {
    uint8_t* const list = send_11b_49adc0() + 0xc;
    for (uint8_t* e = list_first(list); e; e = list_next(list, e))
        if (at(e, 0x1c) == 0x41) at<uint32_t>(e, 0x18) |= 0x600000;
    return 0;
}
RE_HOOK(0x4e3d70, flag_list_entries_41_4e3d70, "56 e8 4a 70 fb ff 8d 70 0c");

// 1, wenn Nachricht 0x255 an das Objekt zur id in +0x68 den Wert expect liefert
// FUNCTION: STTA 0x4e88e0
int __cdecl send_255_equals_4e88e0(void* p, int expect) {
    void* r = send_11a_49ad60(at(p, 0x68));
    if (r && input_dispatch(at(r, 0xcc), 0x255, 0, 0) == expect) return 1;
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
auto* const global_5b7e88_get = re::orig<int __cdecl()>(0x4effd0);
auto* const strcmpi_crt = re::orig<int __cdecl(const char*, const char*)>(0x54e130);

// Alle Einträge der "Computer"-Liste (Nachricht 0x124): f(Eintrag) für Typ type.
template <class F>
void for_computer_units(int type, F f) {
    const int q = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);
    uint8_t* l = reinterpret_cast<uint8_t*>(q) + 0xc;
    for (uint8_t* n = list_first(l); n; n = list_next(l, n))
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
    for_computer_units(0x15, [](uint8_t* n) { input_dispatch(at(n, 0xcc), 0x360, 1, 0); });
    return 0;
}
RE_HOOK(0x4e5310, computer_units_15_dispatch_360_4e5310, "56 57 6a 00 68 7c 10 56 00");

// FUNCTION: STTA 0x4e82a0
int __cdecl c1m1a_special_unit_reid_4e82a0(void* a, void* b) {
    if ((at<uint32_t>(a, 0x18) & 0x10000) && strcmpi_crt(&at<char>(a, 0x100), str(0x57b2d8)) == 0) {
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
    input_dispatch(global_5b7e88_get(), 0x924, 1, 0);
    at(p, 0xc4) = 3;
    at(p, 0xbc) = 0;
    at<uint32_t>(p, 0) |= 0x80;
    return reinterpret_cast<int>(p);
}
RE_HOOK(0x4e9930, c1m1b_mission_completed_4e9930, "81 7c 24 0c 80 00 00 00");

// Typ-0x1c-Einheiten der Computer-Liste: Wert im Datenblock +0xc4/+0x44 und +0x90 mit Konstante 0x55c308 multiplizieren.
// FUNCTION: STTA 0x4eae80
int __cdecl computer_units_1c_scale_4eae80() {
    const float k = x7_const_55c308;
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
    if ((at<uint32_t>(a, 0x18) & 0x10000) && strcmpi_crt(&at<char>(a, 0x100), str(0x57b2d8)) == 0) {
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

// ---- Paket w7_2
namespace {
auto* const locale_get_string_offset = re::orig<int __cdecl(int, int)>(0x401740);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const field70_set_reciprocal_53f2c0 = re::orig<int __cdecl(int, int)>(0x53f2c0);

// Block aus vier Wörtern, damit ein Zeiger auf den Parameter auf die Stack-Argumente des Aufrufers zeigt.
struct Words4 {
    int w[4];
};

// Objekt zur Id aus +off_id und alle Objekte der Liste ab +off_list (Anzahl +off_cnt): f(Objekt) für jedes
// gefundene. Rückgabe wie EAX: die Anzahl.
template <class F>
uint32_t for_group_w7(void* p, int off_id, int off_list, int off_cnt, F f) {
    if (void* r = send_11a_49ad60(at(p, off_id))) f(r);
    for (uint32_t i = 0; i < at<uint32_t>(p, off_cnt); ++i)
        if (void* r = send_11a_49ad60(at(p, off_list + i * 4))) f(r);
    return at<uint32_t>(p, off_cnt);
}

// Alle Einheiten der Computer-Liste (global_5b7ec4, Nachricht 0x124) mit Typ +0x1c == type: f(Einheit).
template <class F>
void for_computer_type_w7(int type, F f) {
    const int q = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);
    if (!q) return;
    void* l = reinterpret_cast<uint8_t*>(q) + 0xc;
    for (uint8_t* n = list_first(l); n; n = list_next(l, n))
        if (at(n, 0x1c) == type) f(n);
}
}  // namespace

// Nachricht 0x262 (a) an die Gruppe (Id +0x140, Liste +0x144, Anzahl +0x164). Rückgabe: Anzahl.
// FUNCTION: STTA 0x4e04c0
uint32_t __cdecl send_262_to_group_4e04c0(void* p, int a) {
    return for_group_w7(p, 0x140, 0x144, 0x164, [a](void* r) { input_dispatch(at(r, 0xcc), 0x262, a, 0); });
}
RE_HOOK(0x4e04c0, send_262_to_group_4e04c0, "53 8b 5c 24 08 55 57");

// C3M5 "Cheng perceives stampeding": sucht in der Liste (+0xf0, Anzahl +0xf4) der Einheit zu +0x6c ein Objekt ohne die
// Flags 0xc8 und 0x4000, mit Flag 0x20000 und Typ ungleich 0x12. Rückgabe: 1 gefunden, sonst 0.
// FUNCTION: STTA 0x4e1ef0
int __cdecl c3m5_cheng_perceives_stampeding_4e1ef0(void* p) {
    void* r = send_11a_49ad60(at(p, 0x6c));
    if (!r) return 0;
    const uint32_t n = at<uint32_t>(r, 0xf4);
    if (n == 0) return 0;
    uint8_t* arr = at<uint8_t*>(r, 0xf0);
    for (uint32_t i = 0; i < n; ++i) {
        uint8_t* o = reinterpret_cast<uint8_t**>(arr)[i];
        if (!o) continue;
        const uint32_t f = at<uint32_t>(o, 0x18);
        if ((f & 0xc8) == 0 && (f & 0x4000) == 0 && (f & 0x20000) != 0 && at(o, 0x1c) != 0x12) {
            bt_log(str(0x579c3c), at(o, 0x1c));
            return 1;
        }
    }
    return 0;
}
RE_HOOK(0x4e1ef0, c3m5_cheng_perceives_stampeding_4e1ef0, "8b 44 24 04 56 57 8b 48 6c");

// Zählt in allen Listen (+0xe8) der Objekte aus send_11b die Einträge vom Typ 0xc4 nach p+0x2a8. Rückgabe immer 0.
// FUNCTION: STTA 0x4e6910
int __cdecl count_type_c4_to_2a8_4e6910(void* p) {
    uint8_t* q = send_11b_49adc0();
    at(p, 0x2a8) = 0;
    void* l = q + 0xc;
    for (uint8_t* n = list_first(l); n; n = list_next(l, n)) {
        void* l2 = n + 0xe8;
        for (uint8_t* m = list_first(l2); m; m = list_next(l2, m))
            if (at(m, 0x1c) == 0xc4) at(p, 0x2a8) = at(p, 0x2a8) + 1;
    }
    return 0;
}
RE_HOOK(0x4e6910, count_type_c4_to_2a8_4e6910, "53 55 56 e8 a8 44 fb ff");

// Drei Zeitgeber (Id +0x2b0.., Wert +0x2bc.., Richtung +0x2c8.. als 0/1, Grenzen ab 0x57a4a4 in 8-Byte-Schritten):
// Wert um dt * 0x55c310 verringern (Richtung 0) oder erhöhen (Richtung 1); wird die untere bzw. obere Grenze
// erreicht (NaN gilt als unter der unteren), kippt die Richtung. Danach field70_set_reciprocal(Id, Wert).
// Rechnung in double, das Original rechnet im x87-Register. Rückgabe wie EAX.
// FUNCTION: STTA 0x4e6980
int __cdecl timers_pulse_4e6980(void* p) {
    const float dt = frame_seconds_avg();
    const float x = static_cast<float>(static_cast<double>(dt) * static_cast<double>(re::global<float>(0x55c310)));
    int ret = 0;
    for (int i = 0; i < 3; ++i) {
        uint8_t* c = reinterpret_cast<uint8_t*>(0x57a4a4) + i * 8;
        const int id = at(p, 0x2b0 + i * 4);
        ret = id;
        if (!id) continue;
        float& v = at<float>(p, 0x2bc + i * 4);
        int& dir = at(p, 0x2c8 + i * 4);
        bool toggle;
        if (dir != 0) {
            const double sum = static_cast<double>(x) + static_cast<double>(v);
            v = static_cast<float>(sum);
            toggle = sum > static_cast<double>(at<float>(c, 4));
        } else {
            const double sum = static_cast<double>(v) - static_cast<double>(x);
            v = static_cast<float>(sum);
            toggle = !(sum >= static_cast<double>(at<float>(c, 0)));
        }
        if (toggle) dir = dir == 0 ? 1 : 0;
        ret = field70_set_reciprocal_53f2c0(id, at(p, 0x2bc + i * 4));
    }
    return ret;
}
RE_HOOK(0x4e6980, timers_pulse_4e6980, "51 56 57 e8 88 d5 04 00");

// C1M1A: loggt das aktuelle Ziel (+0x48) mit Text aus locale 0x261, schaltet es weiter (1 bis 8 auf +1, 12 auf 3,
// 13 auf 5, 14 auf 7, sonst unverändert) und loggt das nächste. Rückgabe wie EAX: Ergebnis des zweiten bt_log.
// FUNCTION: STTA 0x4e8710
int __cdecl c1m1a_next_objective_4e8710(void* p) {
    int s = locale_get_string_offset(0x261, at(p, 0x48));
    bt_log(str(0x57b3f0), at(p, 0x48), s);
    switch (at(p, 0x48)) {
        case 1: at(p, 0x48) = 2; break;
        case 2:
        case 0xc: at(p, 0x48) = 3; break;
        case 3: at(p, 0x48) = 4; break;
        case 4:
        case 0xd: at(p, 0x48) = 5; break;
        case 5: at(p, 0x48) = 6; break;
        case 6:
        case 0xe: at(p, 0x48) = 7; break;
        case 7: at(p, 0x48) = 8; break;
        case 8: at(p, 0x48) = 9; break;
        default: break;
    }
    s = locale_get_string_offset(0x261, at(p, 0x48));
    return bt_log(str(0x57b3d0), at(p, 0x48), s);
}
RE_HOOK(0x4e8710, c1m1a_next_objective_4e8710, "56 8b 74 24 08 8b 46 48 50");

// Nachricht 0x23b (val) an alle Computer-Einheiten vom Typ id. Rückgabe immer 0.
// FUNCTION: STTA 0x4e8ae0
int __cdecl send_23b_to_computer_type_4e8ae0(int, int id, int val) {
    for_computer_type_w7(id, [val](uint8_t* n) { input_dispatch(at(n, 0xcc), 0x23b, val, 0); });
    return 0;
}
RE_HOOK(0x4e8ae0, send_23b_to_computer_type_4e8ae0, "56 57 6a 00 68 7c 10 56 00");

// Nachricht 0x241 (val) an alle Computer-Einheiten vom Typ id. Rückgabe immer 0.
// FUNCTION: STTA 0x4e8b50
int __cdecl send_241_to_computer_type_4e8b50(int, int id, int val) {
    for_computer_type_w7(id, [val](uint8_t* n) { input_dispatch(at(n, 0xcc), 0x241, val, 0); });
    return 0;
}
RE_HOOK(0x4e8b50, send_241_to_computer_type_4e8b50, "56 57 6a 00 68 7c 10 56 00");

// Nachricht 0x242 an alle Computer-Einheiten vom Typ id; als Argument dient die Adresse des dritten Stack-Arguments des
// Aufrufers (v, danach beliebig viele Wörter). Rückgabe immer 0.
// FUNCTION: STTA 0x4e8bc0
int __cdecl send_242_to_computer_type_4e8bc0(int, int id, Words4 v) {
    for_computer_type_w7(id, [&v](uint8_t* n) { input_dispatch(at(n, 0xcc), 0x242, reinterpret_cast<int>(&v), 0); });
    return 0;
}
RE_HOOK(0x4e8bc0, send_242_to_computer_type_4e8bc0, "56 57 6a 00 68 7c 10 56 00");

// C1M1C "Special unit Reid": Hat p Flag 0x10000 und den Namen (+0x100) aus 0x57b2d8, merkt q+0x13c = p+0x10 und
// schickt 0x225 (1), 0x226 (0), 0x41c (0x80000). Rückgabe immer 1.
// FUNCTION: STTA 0x4ea820
int __cdecl c1m1c_special_unit_reid_4ea820(void* p, void* q) {
    if ((at<uint32_t>(p, 0x18) & 0x10000) && strcmpi_crt(reinterpret_cast<const char*>(static_cast<uint8_t*>(p) + 0x100), str(0x57b2d8)) == 0) {
        bt_log(str(0x57be94));
        at(q, 0x13c) = at(p, 0x10);
        input_dispatch(at(p, 0xcc), 0x225, 1, 0);
        input_dispatch(at(p, 0xcc), 0x226, 0, 0);
        input_dispatch(at(p, 0xcc), 0x41c, 0x80000, 0);
    }
    return 1;
}
RE_HOOK(0x4ea820, c1m1c_special_unit_reid_4ea820, "56 8b 74 24 08 f7 46 18 00 00 01 00");

// Haben die drei Einheiten (+0x60..) alle das Flag 0x800000 und gibt es in send_11b genau drei Einheiten mit Flag
// 0x10000 und 0x800000, ohne 0x1004000 und 0xc8? Rückgabe 1/0.
// FUNCTION: STTA 0x4ec550
int __cdecl three_units_flag_800000_4ec550(void* p) {
    int found = 0;
    for (int i = 0; i < 3; ++i) {
        if (void* r = send_11a_49ad60(at(p, 0x60 + i * 4))) {
            if (!(at<uint32_t>(r, 0x18) & 0x800000)) return 0;
            ++found;
        }
    }
    if (found != 3) return 0;
    uint8_t* q = send_11b_49adc0();
    void* l = q + 0xc;
    uint8_t* n = list_first(l);
    if (!n) return 0;
    int c = 0;
    do {
        const uint32_t f = at<uint32_t>(n, 0x18);
        if ((f & 0x10000) && !(f & 0x1004000) && !(f & 0xc8) && (f & 0x800000)) ++c;
        n = list_next(l, n);
    } while (n);
    return c == 3 ? 1 : 0;
}
RE_HOOK(0x4ec550, three_units_flag_800000_4ec550, "8b 44 24 04 53 56 57 33 db 33 ff");

// Liegen die Positionen (+0x20, +0x24) der drei Einheiten (+0x60..) alle im Rechteck 0x57c0c8/0x57c0cc bis
// 0x57c0e0/0x57c0e4 (Grenzen eingeschlossen, NaN außerhalb)? Fehlende Einheiten zählen nicht, es müssen aber drei
// im Rechteck sein. Rückgabe 1/0.
// FUNCTION: STTA 0x4ec5f0
int __cdecl three_units_in_rect_4ec5f0(void* p) {
    int found = 0;
    for (int i = 0; i < 3; ++i) {
        void* r = send_11a_49ad60(at(p, 0x60 + i * 4));
        if (!r) continue;
        const float x = at<float>(r, 0x20);
        const float y = at<float>(r, 0x24);
        if (!(x >= re::global<float>(0x57c0c8)) || x > re::global<float>(0x57c0e0)) return 0;
        if (!(y >= re::global<float>(0x57c0cc)) || y > re::global<float>(0x57c0e4)) return 0;
        ++found;
    }
    return found == 3 ? 1 : 0;
}
RE_HOOK(0x4ec5f0, three_units_in_rect_4ec5f0, "8b 44 24 04 83 ec 0c 53 56 57");

// ---- Paket w8_6
namespace {
auto* const send_122_49ab00 = re::orig<uint8_t* __cdecl()>(0x49ab00);
auto* const global_5b7ec8_get = re::orig<int __cdecl()>(0x4edae0);
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
auto* const stack_top_53c8f0 = re::orig<void* __cdecl(void*)>(0x53c8f0);
auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
auto* const vec3_dist_sq_53c960 = re::orig<float __cdecl(const float*, const float*)>(0x53c960);
auto* const owner_flags3060_take_4ae310 = re::orig<int __cdecl()>(0x4ae310);
const float& const_55c3b8 = re::global<const float>(0x55c3b8);
const float& const_55c8e4 = re::global<const float>(0x55c8e4);
const float& const_55c908 = re::global<const float>(0x55c908);

// Eckpunkt zu 28 Byte: +4 Farbe (Bytes), +8 Position (3 Floats)
struct Vtx28 {
    int a;
    uint8_t c[4];
    float p[3];
    int pad[2];
};
}  // namespace

// Ruft send_11b auf und löscht Bit 21 in +0xc des zweiten Arguments. Rückgabe: b (EAX).
// FUNCTION: STTA 0x4e3e60
void* __cdecl clear_flag200000_4e3e60(int, void* b) {
    send_11b_49adc0();
    at<uint32_t>(b, 0xc) &= 0xffdfffff;
    return b;
}
RE_HOOK(0x4e3e60, clear_flag200000_4e3e60, "e8 5b 6f fb ff 8b 44 24 08");

// Missionsschritt C1M1C "Create in game units". Rückgabe wie EAX.
// FUNCTION: STTA 0x4ea7d0
int __cdecl c1m1c_create_in_game_units_4ea7d0() {
    send_11b_49adc0();
    return bt_log(str(0x57be58));
}
RE_HOOK(0x4ea7d0, c1m1c_create_in_game_units_4ea7d0, "e8 eb 05 fb ff 68 58 be 57 00");

// slot_state_4eb130 mit dem Wert aus global_5b7ec8 und dem Argument. Rückgabe wie EAX.
// FUNCTION: STTA 0x4eb190
int __cdecl slot_state_global_5b7ec8_4eb190(int arg) {
    return slot_state_4eb130(reinterpret_cast<void*>(global_5b7ec8_get()), arg);
}
RE_HOOK(0x4eb190, slot_state_global_5b7ec8_4eb190, "8b 44 24 04 50 e8 46 29 00 00");

// Nachricht 1713 mit global_5b82c8 und c, dann Bit 0 in *b setzen. Rückgabe b (EAX).
// FUNCTION: STTA 0x4e8340
uint32_t* __cdecl set_flag1_send_1713_4e8340(int, uint32_t* b, int c) {
    send_1713_530c70(global_5b82c8_get(), c);
    *b |= 1;
    return b;
}
RE_HOOK(0x4e8340, set_flag1_send_1713_4e8340, "8b 44 24 0c 50 e8 76 89 00 00");

// wie 0x4e8340, andere Argumentreihenfolge
// FUNCTION: STTA 0x4e9980
uint32_t* __cdecl set_flag1_send_1713_4e9980(uint32_t* a, int b) {
    send_1713_530c70(global_5b82c8_get(), b);
    *a |= 1;
    return a;
}
RE_HOOK(0x4e9980, set_flag1_send_1713_4e9980, "8b 44 24 08 50 e8 36 73 00 00");

// Objekt zu +0x140: Abstand^2 zu (0x578200) höchstens Schwelle (NaN: 1), sonst 0; ohne Objekt 0.
// FUNCTION: STTA 0x4e05a0
int __cdecl dist_le_578200_4e05a0(void* p) {
    void* r = send_11a_49ad60(at(p, 0x140));
    if (!r) return 0;
    const float d = vec3_dist_sq_53c960(reinterpret_cast<const float*>(0x578200),
                                        reinterpret_cast<const float*>(static_cast<uint8_t*>(r) + 0x20));
    return !(d > const_55c3b8) ? 1 : 0;
}
RE_HOOK(0x4e05a0, dist_le_578200_4e05a0, "8b 44 24 04 8b 88 40 01 00 00");

// Beide Objekte (+0x6c, +0x70) vorhanden und Abstand^2 höchstens Schwelle (NaN: 1).
// FUNCTION: STTA 0x4e1ea0
int __cdecl units_6c_70_close_4e1ea0(void* p) {
    void* a = send_11a_49ad60(at(p, 0x6c));
    void* b = send_11a_49ad60(at(p, 0x70));
    if (!a || !b) return 0;
    const float d = vec3_dist_sq_53c960(reinterpret_cast<const float*>(static_cast<uint8_t*>(a) + 0x20),
                                        reinterpret_cast<const float*>(static_cast<uint8_t*>(b) + 0x20));
    return !(d > const_55c8e4) ? 1 : 0;
}
RE_HOOK(0x4e1ea0, units_6c_70_close_4e1ea0, "56 57 8b 7c 24 0c 8b 47 6c");

// Nimmt owner_flags3060, löscht Bit 22 in *p und schaltet den Zustand +0x44 eins weiter (2..9 -> 3,4,5,6,8,8,9,10). Rückgabe p.
// FUNCTION: STTA 0x4ec9d0
void* __cdecl advance_state_44_4ec9d0(void* p) {
    owner_flags3060_take_4ae310();
    at<uint32_t>(p, 0) &= 0xffbfffff;
    switch (at(p, 0x44)) {
        case 2: at(p, 0x44) = 3; break;
        case 3: at(p, 0x44) = 4; break;
        case 4: at(p, 0x44) = 5; break;
        case 5: at(p, 0x44) = 6; break;
        case 6:
        case 7: at(p, 0x44) = 8; break;
        case 8: at(p, 0x44) = 9; break;
        case 9: at(p, 0x44) = 10; break;
        default: break;
    }
    return p;
}
RE_HOOK(0x4ec9d0, advance_state_44_4ec9d0, "e8 3b 19 fc ff 8b 44 24 04");

// Zeichnet ein Viereck aus vier transformierten Punkten (0x57c0c8, 0x57c0d4, 0x57c0e0, 0x57c0ec) über die Anzeige-Funktion
// bei +0xd4; Alpha aus (10 - (char)(x * 0x55c908)). Der Parameter x liegt auf dem Stapel (Ghidra: keiner). Rückgabe wie EAX.
// FUNCTION: STTA 0x4eca50
int __cdecl draw_quad_4eca50(float x) {
    Vtx28 v[4] = {};
    uint8_t* dev = at<uint8_t*>(at<uint8_t*>(display_get(), 0x74), 8);
    void* m = stack_top_53c8f0(reinterpret_cast<void*>(0x5cee40));
    vec3_transform(static_cast<const float*>(m), reinterpret_cast<const float*>(0x57c0c8), v[0].p);
    vec3_transform(static_cast<const float*>(m), reinterpret_cast<const float*>(0x57c0d4), v[1].p);
    vec3_transform(static_cast<const float*>(m), reinterpret_cast<const float*>(0x57c0e0), v[2].p);
    vec3_transform(static_cast<const float*>(m), reinterpret_cast<const float*>(0x57c0ec), v[3].p);
    const int t = static_cast<int>(static_cast<double>(x) * static_cast<double>(const_55c908));
    const uint8_t a = static_cast<uint8_t>(10 - static_cast<int8_t>(t));
    for (int i = 0; i < 4; ++i) {
        v[i].c[0] = 0;
        v[i].c[1] = 0x96;
        v[i].c[2] = 0;
        v[i].c[3] = a;
    }
    typedef int(__cdecl * Fn)(void*, void*, int, int, int, int, int);
    return reinterpret_cast<Fn>(at<uintptr_t>(dev, 0xd4))(display_get(), v, 4, 1, 0, 0, -1);
}
RE_HOOK(0x4eca50, draw_quad_4eca50, "83 ec 70 b9 1c 00 00 00");

// Missionsschritt C3M5 "Consort respawn state set/cleared" (state == 1: setzen). Rückgabe wie EAX.
// FUNCTION: STTA 0x4e2300
int __cdecl c3m5_consort_respawn_state_4e2300(void* p, int state) {
    void* r = send_11a_49ad60(at(p, 0x70));
    if (!r) return 0;
    if (state == 1) {
        bt_log(str(0x579d80));
        at(p, 0x4c) = 0;
        at<uint32_t>(p, 0) |= 0x20000;
        input_dispatch(at(r, 0xcc), 0x260, 1, 0);
        at<float>(r, 0x88) = 1.0f;
        const uint32_t f = at<uint32_t>(r, 0x18) & 0xfebfffff;
        at<uint32_t>(r, 0x18) = f;
        return static_cast<int>(f);
    }
    bt_log(str(0x579d58));
    at<uint32_t>(p, 0) &= 0xfffdffff;
    input_dispatch(at(r, 0xcc), 0x260, 0, 0);
    at<uint32_t>(r, 0x18) |= 0x1400000;
    void* s = send_122_49ab00();
    uint8_t* t = at<uint8_t*>(s, 0xa0);
    at<float>(r, 0x88) = at<float>(t, 0x48 + at(r, 0x1c) * 0x9c) * x7_const_55c308;
    return reinterpret_cast<int>(t);
}
RE_HOOK(0x4e2300, c3m5_consort_respawn_state_4e2300, "56 57 8b 7c 24 0c 8b 47 70");

// Missionsschritt C3M5 "Consort saved at pos": Position (+0x20), Daten +0x54 und Pfadknoten (0x324, 0x325) des Objekts +0x70 merken.
// FUNCTION: STTA 0x4e26c0
int __cdecl c3m5_save_consort_4e26c0(void* p) {
    uint8_t* r = static_cast<uint8_t*>(send_11a_49ad60(at(p, 0x70)));
    if (!r) return 0;
    at(p, 0x88) = at(r, 0x20);
    at(p, 0x8c) = at(r, 0x24);
    at(p, 0x90) = at(r, 0x28);
    uint8_t* d = at<uint8_t*>(r, 0xc4);
    at(p, 0x94) = at(d, 0x54);
    at(p, 0x98) = at(d, 0x58);
    at(p, 0x9c) = at(d, 0x5c);
    at(p, 0xa0) = input_dispatch(at(r, 0xcc), 0x324, 0, 0);
    at(p, 0xa4) = input_dispatch(at(r, 0xcc), 0x325, 0, 0);
    bt_log(str(0x579e48), static_cast<double>(at<float>(p, 0x88)), static_cast<double>(at<float>(p, 0x8c)),
              static_cast<double>(at<float>(p, 0x90)));
    bt_log(str(0x579e24), at(p, 0xa0));
    return bt_log(str(0x579e00), at(p, 0xa4));
}
RE_HOOK(0x4e26c0, c3m5_save_consort_4e26c0, "56 8b 74 24 08 57 8b 46 70");

// Wie 0x4e26c0 für C3M4 (Objekt +0x1c4, Ziel +0x1e8..+0x204)
// FUNCTION: STTA 0x4e03d0
int __cdecl c3m4_save_consort_4e03d0(void* p) {
    uint8_t* r = static_cast<uint8_t*>(send_11a_49ad60(at(p, 0x1c4)));
    if (!r) return 0;
    at(p, 0x1e8) = at(r, 0x20);
    at(p, 0x1ec) = at(r, 0x24);
    at(p, 0x1f0) = at(r, 0x28);
    uint8_t* d = at<uint8_t*>(r, 0xc4);
    at(p, 0x1f4) = at(d, 0x54);
    at(p, 0x1f8) = at(d, 0x58);
    at(p, 0x1fc) = at(d, 0x5c);
    at(p, 0x200) = input_dispatch(at(r, 0xcc), 0x324, 0, 0);
    at(p, 0x204) = input_dispatch(at(r, 0xcc), 0x325, 0, 0);
    bt_log(str(0x5791f0), static_cast<double>(at<float>(p, 0x1e8)), static_cast<double>(at<float>(p, 0x1ec)),
              static_cast<double>(at<float>(p, 0x1f0)));
    bt_log(str(0x5791cc), at(p, 0x200));
    return bt_log(str(0x5791a8), at(p, 0x204));
}
RE_HOOK(0x4e03d0, c3m4_save_consort_4e03d0, "56 8b 74 24 08 57 8b 86 c4 01 00 00");

// Missionsschritt C3M5 "End stampede": in der Computer-Liste (0x124) Typ-0x22-Einheiten außer +0x74 mit 0x352 anweisen,
// andere (nicht Typ 0x17/0x13/0x12/0x15/0x19, Flags & 0x40c8 == 0) mit 0x327, 0x328, 0x322. Rückgabe immer 0.
// FUNCTION: STTA 0x4e1da0
int __cdecl c3m5_end_stampede_4e1da0(void* p) {
    bt_log(str(0x579c24));
    const int c = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);
    if (!c) return 0;
    void* list = reinterpret_cast<uint8_t*>(c) + 0xc;
    for (uint8_t* n = list_first(list); n; n = list_next(list, n)) {
        const int t = at(n, 0x1c);
        if (t == 0x22 && at(n, 0x10) != at(p, 0x74)) {
            input_dispatch(at(n, 0xcc), 0x352, 0, 0);
            continue;
        }
        if (t == 0x17 || t == 0x13 || t == 0x12 || t == 0x15 || t == 0x19) continue;
        const uint32_t f = at<uint32_t>(n, 0x18);
        if ((f & 0xc8) || (f & 0x4000)) continue;
        input_dispatch(at(n, 0xcc), 0x327, 0, 0);
        input_dispatch(at(n, 0xcc), 0x328, 0, 0);
        input_dispatch(at(n, 0xcc), 0x322, 0, 0);
    }
    return 0;
}
RE_HOOK(0x4e1da0, c3m5_end_stampede_4e1da0, "56 57 68 24 9c 57 00 e8 54 00 05 00");

// Missionsschritt C3M5 "Open entrance to Queen's lair": Objekt +0x70 übernimmt +0x80/+0x84 und bekommt 0x32a, Objekt +0x74 bekommt
// 0x344, 0x342 und dreimal 0x341 (0x17). Rückgabe wie EAX (letzte Nachricht oder 0).
// FUNCTION: STTA 0x4e1bb0
int __cdecl c3m5_open_queens_lair_entrance_4e1bb0(void* p) {
    uint8_t* r = static_cast<uint8_t*>(send_11a_49ad60(at(p, 0x70)));
    if (r) {
        at(r, 0x90) = at(p, 0x80);
        at(at<uint8_t*>(r, 0xc4), 0x44) = at(p, 0x84);
        uint8_t* s = send_122_49ab00();
        at(r, 0x84) = at(at<uint8_t*>(s, 0xa0), 0x44 + at(r, 0x1c) * 0x9c);
        input_dispatch(at(r, 0xcc), 0x32a, 0, 0);
    }
    bt_log(str(0x579bc8));
    uint8_t* q = static_cast<uint8_t*>(send_11a_49ad60(at(p, 0x74)));
    if (!q) return 0;
    input_dispatch(at(q, 0xcc), 0x344, 0, 0);
    input_dispatch(at(q, 0xcc), 0x342, 0, 0);
    input_dispatch(at(q, 0xcc), 0x341, 0x17, 0);
    input_dispatch(at(q, 0xcc), 0x341, 0x17, 0);
    return input_dispatch(at(q, 0xcc), 0x341, 0x17, 0);
}
RE_HOOK(0x4e1bb0, c3m5_open_queens_lair_entrance_4e1bb0, "56 57 8b 7c 24 0c 8b 47 70");

// ---- Paket w9_4
namespace {
auto* const table_entry_set_537960 =
    re::orig<int __cdecl(int, int, int, int, int, int, int, int, int, int, int, int, int)>(0x537960);
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const list_entry_add_4f9b40 = re::orig<int __cdecl(void*, int, int, int, int, int)>(0x4f9b40);
auto* const dispatch_113_49ade0 = re::orig<uint8_t* __cdecl(void*, int)>(0x49ade0);
auto* const send_114_49ae00 = re::orig<int __cdecl(void*)>(0x49ae00);
auto* const global_5b8374_addr = re::orig<uint32_t* __cdecl()>(0x4f18a0);
const float& const_55c52c = re::global<const float>(0x55c52c);
const float& const_55c34c = re::global<const float>(0x55c34c);
const int (&tab_57a070)[36] = re::global<const int[36]>(0x57a070);
const int (&tab_57a100)[36] = re::global<const int[36]>(0x57a100);
const int (&tab_57a190)[12] = re::global<const int[12]>(0x57a190);
const int (&tab_57a1c0)[12] = re::global<const int[12]>(0x57a1c0);
const float (&tab_57a520)[18] = re::global<const float[18]>(0x57a520);
const int (&vec_57a880)[3] = re::global<const int[3]>(0x57a880);

// Legt einen Tabelleneintrag an: Index id, Rückruf cb, 4, Größe size, Rest 0. 1, wenn table_entry_set etwas liefert.
int table_entry_init(int id, uint32_t cb, int size) {
    return table_entry_set_537960(id, static_cast<int>(cb), 4, size, 0, 0, 0, 0, 0, 0, 0, 0, 0) != 0;
}

uint8_t* unit_table_base() { return reinterpret_cast<uint8_t*>(global_5b7e90_field_94_4f0290()); }

// Einheit (Id +0x40) aus dem Slot +off der Tabelle: ab Zustand 0xaa bis 0xad in +0x88/+0x8c als Id in p+0x60+n*4 eintragen.
void pick_state_units(void* p, int& n, uint32_t off) {
    uint8_t* e = at<uint8_t*>(unit_table_base(), off);
    if (!e) return;
    if (!send_11a_49ad60(at(e, 0x40))) return;
    for (int k = 0; k < 2; ++k) {
        const int v = at(e, 0x88 + k * 4);
        if (v >= 0xaa && v <= 0xad) {
            at(p, 0x60 + n * 4) = at(e, 0x40);
            ++n;
        }
    }
}
}  // namespace

// FUNCTION: STTA 0x4e1d80
int __cdecl c3m5_end_nova_strike_4e1d80(void* p) {
    bt_log(str(0x579c0c));
    return c3m5_end_stampede_4e1da0(p);
}
RE_HOOK(0x4e1d80, c3m5_end_nova_strike_4e1d80, "68 0c 9c 57 00 e8 76 00 05 00");

// FUNCTION: STTA 0x4e2690
int __cdecl c3m5_halt_mission_4e2690(void* p) {
    bt_log(str(0x579dec));
    at(p, 0x50) = at(p, 0x48);
    const int r = c3m5_save_consort_4e26c0(p);
    at(p, 0x58) = at(p, 0x54);
    at(p, 0x54) = 4;
    return r;
}
RE_HOOK(0x4e2690, c3m5_halt_mission_4e2690, "56 68 ec 9d 57 00 e8 65 f7 04 00");

// Rückgabe wie EAX: Ergebnis von c3m4_save_consort, sonst 0 (das gelesene +0x1c4)
// FUNCTION: STTA 0x4e0380
int __cdecl c3m4_halt_mission_4e0380(void* p) {
    bt_log(str(0x579194));
    at(p, 0x7c) = at(p, 0x60);
    int r = 0;
    if (at(p, 0x1c4)) r = c3m4_save_consort_4e03d0(p);
    const int old = at(p, 0x84);
    at(p, 0x84) = 6;
    at(p, 0x88) = old;
    return r;
}
RE_HOOK(0x4e0380, c3m4_halt_mission_4e0380, "56 68 94 91 57 00 e8 75 1a 05 00");

// Tabelleneinträge (Index, Rückruf, 4, Größe), 1 wenn angelegt
// FUNCTION: STTA 0x4e27a0
int __cdecl table_entry_init_id0d_4e27a0() { return table_entry_init(0x0d, 0x4e27f0, 0x140); }
RE_HOOK(0x4e27a0, table_entry_init_id0d_4e27a0, "83 ec 34 56 57 83 ec 34");

// FUNCTION: STTA 0x4e05e0
int __cdecl table_entry_init_id1a_4e05e0() { return table_entry_init(0x1a, 0x4e0640, 0xac); }
RE_HOOK(0x4e05e0, table_entry_init_id1a_4e05e0, "83 ec 34 56 57 83 ec 34");

// FUNCTION: STTA 0x4e3e80
int __cdecl table_entry_init_id1b_4e3e80() { return table_entry_init(0x1b, 0x4e3ee0, 0x2a8); }
RE_HOOK(0x4e3e80, table_entry_init_id1b_4e3e80, "83 ec 34 56 57 83 ec 34");

// FUNCTION: STTA 0x4e55a0
int __cdecl table_entry_init_id1c_4e55a0() { return table_entry_init(0x1c, 0x4e5600, 0x2d4); }
RE_HOOK(0x4e55a0, table_entry_init_id1c_4e55a0, "83 ec 34 56 57 83 ec 34");

// FUNCTION: STTA 0x4e6ac0
int __cdecl table_entry_init_id05_4e6ac0() { return table_entry_init(0x05, 0x4e6b20, 0x90); }
RE_HOOK(0x4e6ac0, table_entry_init_id05_4e6ac0, "83 ec 34 56 57 83 ec 34");

// FUNCTION: STTA 0x4e8d90
int __cdecl table_entry_init_id06_4e8d90() { return table_entry_init(0x06, 0x4e8df0, 0x224); }
RE_HOOK(0x4e8d90, table_entry_init_id06_4e8d90, "83 ec 34 56 57 83 ec 34");

// FUNCTION: STTA 0x4e9ab0
int __cdecl table_entry_init_id07_4e9ab0() { return table_entry_init(0x07, 0x4e9b10, 0x368); }
RE_HOOK(0x4e9ab0, table_entry_init_id07_4e9ab0, "83 ec 34 56 57 83 ec 34");

// FUNCTION: STTA 0x4eb1b0
int __cdecl table_entry_init_id08_4eb1b0() { return table_entry_init(0x08, 0x4eb210, 0x74); }
RE_HOOK(0x4eb1b0, table_entry_init_id08_4eb1b0, "83 ec 34 56 57 83 ec 34");

// FUNCTION: STTA 0x4ecbf0
int __cdecl table_entry_init_id1d_4ecbf0() { return table_entry_init(0x1d, 0x4ecc50, 0x48); }
RE_HOOK(0x4ecbf0, table_entry_init_id1d_4ecbf0, "83 ec 34 56 57 83 ec 34");

// Die 18 Slots +0x1f4 bis +0x247 der Tabelle (global_5b7e90): Gruppe a belegt Slot a*6-6 bis a*6-1. Flag 0x800000 muss bei
// den Einheiten der Gruppe gesetzt, bei allen anderen gelöscht sein. Rückgabe 1/0 (Vergleich vorzeichenlos wie im Original).
// FUNCTION: STTA 0x4ec850
int __cdecl group_flag_800000_consistent_4ec850(int a) {
    const uint32_t lo = static_cast<uint32_t>(a) * 6 - 6;
    int ret = 1;
    uint32_t i = 0;
    for (uint32_t off = 0x1f4; off < 0x248; off += 4, ++i) {
        uint8_t* e = at<uint8_t*>(unit_table_base(), off);
        if (!e) continue;
        void* r = send_11a_49ad60(at(e, 0x40));
        if (!r) continue;
        const bool has = (at<uint32_t>(r, 0x18) & 0x800000) != 0;
        if (i >= lo && i < lo + 6) {
            if (!has) ret = 0;
        } else if (has) {
            ret = 0;
        }
    }
    return ret;
}
RE_HOOK(0x4ec850, group_flag_800000_consistent_4ec850, "8b 44 24 04 53 55 56 8d 04 40");

// Trägt aus den Slots der Tabelle (+0x20c, dann +0x1f4 bis +0x20b, dann +0x20c bis +0x223) die Ids der Einheiten mit
// Zustand 0xaa bis 0xad nach p+0x60.. ein. Rückgabe im Original nicht belegt (EAX bleibt Rest der Schleife).
// FUNCTION: STTA 0x4ec460
void __cdecl collect_state_aa_ad_units_4ec460(void* p) {
    int n = 0;
    if (uint8_t* e = at<uint8_t*>(unit_table_base(), 0x20c)) {
        at(p, 0x60) = at(e, 0x40);
        n = 1;
    }
    for (uint32_t off = 0x1f4; off < 0x20c; off += 4) pick_state_units(p, n, off);
    for (uint32_t off = 0x20c; off < 0x224; off += 4) pick_state_units(p, n, off);
}
RE_HOOK(0x4ec460, collect_state_aa_ad_units_4ec460, "53 55 56 57 33 ff e8 25 3e 00 00");

// Missionsschritt C1M1A "Find Special Units": Callback 0x4e82a0, dann Ziele Rot/Grün/Blau (Typ 0x2c, 0x2b, 0x2a) zählen.
// Rückgabe wie EAX (Ergebnis des letzten send_242).
// FUNCTION: STTA 0x4e81b0
int __cdecl c1m1a_find_special_units_4e81b0(void* p) {
    find_special_units(str(0x57b2a0), 0x4e82a0, p);
    at(p, 0x84) = input_dispatch(global_5b7ec4_get(), 0x135, 0x2c, 0);
    at(p, 0x88) = input_dispatch(global_5b7ec4_get(), 0x135, 0x2b, 0);
    at(p, 0x8c) = input_dispatch(global_5b7ec4_get(), 0x135, 0x2a, 0);
    bt_log(str(0x57b27c), at(p, 0x84));
    bt_log(str(0x57b258), at(p, 0x88));
    bt_log(str(0x57b234), at(p, 0x8c));
    const int ip = reinterpret_cast<int>(p);
    send_241_to_computer_type_4e8b50(ip, 0x2c, 0);
    send_241_to_computer_type_4e8b50(ip, 0x2a, 0);
    send_242_to_computer_type_4e8bc0(ip, 0x2c, Words4{{0x3da3d70a, 0, 0, 0}});
    return send_242_to_computer_type_4e8bc0(ip, 0x2a, Words4{{0x3d851eb8, 0, 0, 0}});
}
RE_HOOK(0x4e81b0, c1m1a_find_special_units_4e81b0, "56 68 a0 b2 57 00 e8 45 9c 04 00");

// Erzeugt über Nachricht 0x113 zwei Objekte vom Typ 0x19 (Beschreibung: Typ, +8 und +0xc des "Computer"-Objekts, drei
// Vektorwörter, 2) und merkt sie in p+0x228 und p+0x22c. Rückgabe wie EAX (zweites Objekt).
// FUNCTION: STTA 0x4e5190
int __cdecl spawn_type_19_pair_4e5190(void* p) {
    const int q = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);
    uint32_t s[16] = {};
    s[2] = 0x448c0dfd;
    s[3] = 0x42f814b0;
    s[4] = 0x4262d286;
    s[0xb] = 0xbf5db2d5;
    s[0xc] = 0xbf0001b4;
    s[0xd] = 0;
    s[0xe] = 2;
    s[0xf] = 0;
    s[1] = at<uint32_t>(reinterpret_cast<void*>(q), 8);
    s[0xa] = 1;
    s[0] = 0x19;
    s[8] = static_cast<uint32_t>(q + 0xc);
    int r = input_dispatch(global_5b7ec4_get(), 0x113, reinterpret_cast<int>(s), 0);
    s[2] = 0x448a6627;
    at(p, 0x228) = r;
    s[3] = 0x4312ae62;
    s[4] = 0x42607d76;
    s[0xb] = 0xbf366f3f;
    s[0xc] = 0xbf3397cc;
    s[0xd] = 0;
    r = input_dispatch(global_5b7ec4_get(), 0x113, reinterpret_cast<int>(s), 0);
    at(p, 0x22c) = r;
    return r;
}
RE_HOOK(0x4e5190, spawn_type_19_pair_4e5190, "83 ec 40 56 57 6a 00 68 7c 10 56 00");

// Erzeugt zwölf Objekte (Beschreibung aus den Tabellen 0x57a070, 0x57a100, 0x57a190, Nachricht 0x113 über 0x49ade0),
// merkt sie in p+0x1e8.., setzt Flags +0x18 (0x600000, ohne 0x10000000) und schickt 0x23c, 0x13 und 0x27d.
// Rückgabe wie EAX (letztes input_dispatch).
// FUNCTION: STTA 0x4e4ed0
int __cdecl spawn_12_objects_4e4ed0(void* p) {
    uint8_t* r = send_11b_49adc0();
    int s[16] = {};
    s[1] = at(r, 8);
    s[0xa] = 1;
    int ret = 0;
    for (int i = 0; i < 12; ++i) {
        const int j = i * 3;
        s[8] = 0;
        s[2] = tab_57a070[j];
        s[0] = tab_57a190[i];
        s[3] = tab_57a070[j + 1];
        s[4] = tab_57a070[j + 2];
        s[0xb] = tab_57a100[j];
        s[0xc] = tab_57a100[j + 1];
        s[0xd] = tab_57a100[j + 2];
        uint8_t* o = dispatch_113_49ade0(s, 0);
        at<uint8_t*>(p, 0x1e8 + i * 4) = o;
        input_dispatch(at(o, 0xcc), 0x23c, tab_57a1c0[i], 0);
        at<uint32_t>(o, 0x18) = (at<uint32_t>(o, 0x18) & 0xefffffff) | 0x600000;
        input_dispatch(at(o, 0xc8), 0x13, reinterpret_cast<int>(&s[2]), 0);
        ret = input_dispatch(at(at<uint8_t*>(p, 0x1e8 + i * 4), 0xcc), 0x27d, 2, 0);
    }
    return ret;
}
RE_HOOK(0x4e4ed0, spawn_12_objects_4e4ed0, "83 ec 40 53 55 56 57 e8 e4 5e fb ff");

// Typ 0x2a, 0x2b, 0x2c in der Computer-Liste: Eintrag in der Liste (0x4f9b40) anlegen und nach p+0xdc.. merken, die
// Position (+0x20) nach p+0x12c.. kopieren. Rückgabe immer 0.
// FUNCTION: STTA 0x4e99a0
int __cdecl computer_types_2a_2c_collect_4e99a0(void* p) {
    const int q = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);
    if (!q) return 0;
    uint8_t* const l = reinterpret_cast<uint8_t*>(q) + 0xc;
    uint8_t* e = list_first(l);
    if (!e) return 0;
    int off_a = 0xdc;
    int off_b = 0x12c;
    do {
        const int t = at(e, 0x1c);
        if (t == 0x2c || t == 0x2a || t == 0x2b) {
            at(p, off_a) = list_entry_add_4f9b40(e + 0x20, 0, 0xe, 0, 0, 1);
            at(p, off_b) = at(e, 0x20);
            at(p, off_b + 4) = at(e, 0x24);
            at(p, off_b + 8) = at(e, 0x28);
            off_a += 4;
            off_b += 12;
        }
        e = list_next(l, e);
    } while (e);
    return 0;
}
RE_HOOK(0x4e99a0, computer_types_2a_2c_collect_4e99a0, "51 55 6a 00 68 7c 10 56 00");

// Computer-Liste: Typ-0x22-Einheiten nach Antwort k (Nachricht 0x34e, 1 bis 6) in je drei Plätze ab p+(k+0x31)*12 eintragen;
// Typ-0xd-Einheiten in p+0x240.. eintragen, wenn der Abstand^2 zu Punkt i der Tabelle 0x57a520 höchstens Schwelle ist (NaN:
// ja). Rückgabe immer 0.
// FUNCTION: STTA 0x4e63c0
int __cdecl computer_collect_types_22_0d_4e63c0(void* p) {
    uint32_t cnt[7] = {};
    const int q = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);
    if (!q) return 0;
    uint8_t* const l = reinterpret_cast<uint8_t*>(q) + 0xc;
    for (uint8_t* e = list_first(l); e; e = list_next(l, e)) {
        const int t = at(e, 0x1c);
        if (t == 0x22) {
            const int k = input_dispatch(at(e, 0xcc), 0x34e, 0, 0);
            if (k != 0 && static_cast<uint32_t>(k) < 7) {
                const uint32_t c = cnt[k];
                if (c < 3) {
                    at(p, static_cast<int>((c + (k + 0x31) * 3) * 4)) = at(e, 0x10);
                    cnt[k] = c + 1;
                }
            }
        } else if (t == 0xd) {
            for (int i = 0; i < 6; ++i) {
                const float d = vec3_dist_sq_53c960(&tab_57a520[i * 3], reinterpret_cast<const float*>(e + 0x20));
                if (!(d > const_55c52c)) at(p, 0x240 + i * 4) = at(e, 0x10);
            }
        }
    }
    return 0;
}
RE_HOOK(0x4e63c0, computer_collect_types_22_0d_4e63c0, "83 ec 1c 33 c0 56 89 44 24 0c");

// Missionsschritt C3M5: durchläuft die Tabelle aus global_5b8374 (Einträge ab +0x28, je 12 Byte: Id, Art). Art 1 bis 3: Callback
// 0x4e2070 per Nachricht 0x352; Art 5: Id nach p+0x74, Callback 0x4e21d0 per Nachricht 0x352.
// Rückgabe wie EAX: 0 ohne Tabelle, die Tabelle selbst bei Anzahl 0, sonst der Zähler.
// FUNCTION: STTA 0x4e1f60
uint32_t __cdecl c3m5_set_create_callbacks_4e1f60(void* p) {
    uint32_t* a = global_5b8374_addr();
    if (!a) return 0;
    if (*a == 0) return reinterpret_cast<uint32_t>(a);
    uint32_t* e = a + 10;
    uint32_t i = 0;
    do {
        const uint32_t kind = e[1];
        if (kind == 1 || kind == 2 || kind == 3) {
            if (uint8_t* r = static_cast<uint8_t*>(send_11a_49ad60(static_cast<int>(e[0])))) {
                bt_log(str(0x579c94), at(r, 0x10));
                bt_log(str(0x579c6c), static_cast<double>(at<float>(r, 0x20)), static_cast<double>(at<float>(r, 0x24)),
                       static_cast<double>(at<float>(r, 0x28)));
                input_dispatch(at(r, 0xcc), 0x352, 0x4e2070, 0);
            }
        } else if (kind == 5) {
            if (uint8_t* r = static_cast<uint8_t*>(send_11a_49ad60(static_cast<int>(e[0])))) {
                bt_log(str(0x579ccc));
                at<uint32_t>(p, 0x74) = e[0];
                input_dispatch(at(r, 0xcc), 0x352, 0x4e21d0, 0);
            }
        }
        ++i;
        e += 3;
    } while (i < *a);
    return i;
}
RE_HOOK(0x4e1f60, c3m5_set_create_callbacks_4e1f60, "55 8b ec 83 e4 f8 83 ec 0c 53 56 57");

// Missionsschritt C1M1A "Respawn Worker bug": löscht das Objekt zu p+0x6c und erzeugt ein neues vom Typ 0x1b an der Position
// 0x57a880 (Nachricht 0x113 über 0x49ade0), merkt dessen Id in p+0x6c und setzt +0x84 aus der Typtabelle * 0x55c34c.
// Rückgabe wie EAX: Zeiger aus send_122+0xa0, bei fehlendem Objekt 0.
// FUNCTION: STTA 0x4e8c30
int __cdecl c1m1a_respawn_worker_bug_4e8c30(void* p) {
    bt_log(str(0x57b46c));
    if (void* r = send_11a_49ad60(at(p, 0x6c))) {
        at(p, 0x6c) = 0;
        send_114_49ae00(r);
    }
    const int q = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);
    int s[16] = {};
    s[2] = vec_57a880[0];
    s[3] = vec_57a880[1];
    s[4] = vec_57a880[2];
    s[0xb] = 0;
    s[0xc] = 0x3f800000;
    s[0xd] = 0;
    s[1] = at(reinterpret_cast<void*>(q), 8);
    s[8] = q + 0xc;
    s[0xa] = 1;
    s[0] = 0x1b;
    uint8_t* e = dispatch_113_49ade0(s, 0);
    at(p, 0x6c) = at(e, 0x10);
    if (!e) return 0;
    uint8_t* t = at<uint8_t*>(send_122_49ab00(), 0xa0);
    at<float>(e, 0x84) = at<float>(t, 0x44 + at(e, 0x1c) * 0x9c) * const_55c34c;
    return reinterpret_cast<int>(t);
}
RE_HOOK(0x4e8c30, c1m1a_respawn_worker_bug_4e8c30, "83 ec 40 53 55 56 57 68 6c b4 57 00");

// Computer-Liste: Typ-0x22-Einheiten nach Antwort der Nachricht 0x34e: 2 nach p+0x50.. (höchstens 5, Zähler +0xdc), 3 nach
// p+0x64.. (höchstens 15, Zähler +0xe0), 4 nach p+0xa0 (höchstens 1, Zähler +0xe4). Danach bei allen Einträgen der send_11b-Liste
// vom Typ 0x41 die Bits 0x600000 in +0x18 löschen. Rückgabe immer 0.
// FUNCTION: STTA 0x4e3430
int __cdecl collect_type_22_by_34e_4e3430(void* p) {
    const int q = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);
    uint8_t* const l = reinterpret_cast<uint8_t*>(q) + 0xc;
    at(p, 0xdc) = 0;
    at(p, 0xe0) = 0;
    for (uint8_t* e = list_first(l); e; e = list_next(l, e)) {
        if (at(e, 0x1c) != 0x22) continue;
        const int k = input_dispatch(at(e, 0xcc), 0x34e, 0, 0);
        if (k == 2) {
            const uint32_t n = at<uint32_t>(p, 0xdc);
            if (n < 5) {
                at(p, 0x50 + n * 4) = at(e, 0x10);
                at(p, 0xdc) = at(p, 0xdc) + 1;
            }
        } else if (k == 3) {
            const uint32_t n = at<uint32_t>(p, 0xe0);
            if (n < 0xf) {
                at(p, 0x64 + n * 4) = at(e, 0x10);
                at(p, 0xe0) = at(p, 0xe0) + 1;
            }
        } else if (k == 4) {
            const uint32_t n = at<uint32_t>(p, 0xe4);
            if (n < 1) {
                at(p, 0xa0 + n * 4) = at(e, 0x10);
                at(p, 0xe4) = at(p, 0xe4) + 1;
            }
        }
    }
    uint8_t* const l2 = send_11b_49adc0() + 0xc;
    for (uint8_t* e = list_first(l2); e; e = list_next(l2, e))
        if (at(e, 0x1c) == 0x41) at<uint32_t>(e, 0x18) &= 0xff9fffff;
    return 0;
}
RE_HOOK(0x4e3430, collect_type_22_by_34e_4e3430, "53 56 57 6a 00 68 7c 10 56 00");
