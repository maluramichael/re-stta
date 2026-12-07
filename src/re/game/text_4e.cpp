// Nachbauten aus dem Adressbereich 0x4e0000 bis 0x4effff (Missionsskript-Schritte), Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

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

const char* str(uint32_t addr) {
    return reinterpret_cast<const char*>(addr);
}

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
void* __cdecl c1m1a_enable_major_reid_4e87f0(void* p) {
    return enable_major_reid(str(0x57b410), p, 0x64);
}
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
void* __cdecl c1m1d_enable_major_reid_4ecb20(void* p) {
    return enable_major_reid(str(0x57ca4c), p, 0x5c);
}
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
int __cdecl c3m5_find_special_units_4e16e0(void* p) {
    return find_special_units(str(0x579aa4), 0x4e1710, p);
}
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
int __cdecl c1m1c_find_special_units_4ea7f0(void* p) {
    return find_special_units(str(0x57be78), 0x4ea820, p);
}
RE_HOOK(0x4ea7f0, c1m1c_find_special_units_4ea7f0, "68 78 be 57 00 e8 06 76 04 00");

// FUNCTION: STTA 0x4ec3b0
int __cdecl c1m1d_find_special_units_4ec3b0(void* p) {
    return find_special_units(str(0x57c98c), 0x4ec3e0, p);
}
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

// Flag 0x40000 in +0xc: gesetzt: +0xc |= 0x100000 und +0x138 = v, sonst Meldung an global 0x5b82c8. Danach 0x40000
// setzen.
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

// Typ-0x1c-Einheiten der Computer-Liste: Wert im Datenblock +0xc4/+0x44 und +0x90 mit Konstante 0x55c308
// multiplizieren.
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
        case 2:
            m &= 0xfffffff7;
            break;
        case 3:
            m &= 0xffffffdf;
            break;
        case 4:
            m &= 0xffffff7f;
            break;
        case 5:
            m &= 0xfffffeff;
            break;
        case 6:
        case 7:
            m &= 0xffe7fbff;
            break;
        case 8:
            m &= 0xffffefff;
            break;
        case 9:
            m &= 0xffffdfff;
            break;
        case 10:
            m &= 0xffffbfff;
            break;
        default:
            return m;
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
        case 1:
            at(p, 0x48) = 2;
            break;
        case 2:
        case 0xc:
            at(p, 0x48) = 3;
            break;
        case 3:
            at(p, 0x48) = 4;
            break;
        case 4:
        case 0xd:
            at(p, 0x48) = 5;
            break;
        case 5:
            at(p, 0x48) = 6;
            break;
        case 6:
        case 0xe:
            at(p, 0x48) = 7;
            break;
        case 7:
            at(p, 0x48) = 8;
            break;
        case 8:
            at(p, 0x48) = 9;
            break;
        default:
            break;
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
    if ((at<uint32_t>(p, 0x18) & 0x10000) &&
        strcmpi_crt(reinterpret_cast<const char*>(static_cast<uint8_t*>(p) + 0x100), str(0x57b2d8)) == 0) {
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
const float& g_const_55c3b8 = re::global<const float>(0x55c3b8);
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
    return !(d > g_const_55c3b8) ? 1 : 0;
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

// Nimmt owner_flags3060, löscht Bit 22 in *p und schaltet den Zustand +0x44 eins weiter (2..9 -> 3,4,5,6,8,8,9,10).
// Rückgabe p.
// FUNCTION: STTA 0x4ec9d0
void* __cdecl advance_state_44_4ec9d0(void* p) {
    owner_flags3060_take_4ae310();
    at<uint32_t>(p, 0) &= 0xffbfffff;
    switch (at(p, 0x44)) {
        case 2:
            at(p, 0x44) = 3;
            break;
        case 3:
            at(p, 0x44) = 4;
            break;
        case 4:
            at(p, 0x44) = 5;
            break;
        case 5:
            at(p, 0x44) = 6;
            break;
        case 6:
        case 7:
            at(p, 0x44) = 8;
            break;
        case 8:
            at(p, 0x44) = 9;
            break;
        case 9:
            at(p, 0x44) = 10;
            break;
        default:
            break;
    }
    return p;
}
RE_HOOK(0x4ec9d0, advance_state_44_4ec9d0, "e8 3b 19 fc ff 8b 44 24 04");

// Zeichnet ein Viereck aus vier transformierten Punkten (0x57c0c8, 0x57c0d4, 0x57c0e0, 0x57c0ec) über die
// Anzeige-Funktion bei +0xd4; Alpha aus (10 - (char)(x * 0x55c908)). Der Parameter x liegt auf dem Stapel (Ghidra:
// keiner). Rückgabe wie EAX.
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

// Missionsschritt C3M5 "Consort saved at pos": Position (+0x20), Daten +0x54 und Pfadknoten (0x324, 0x325) des Objekts
// +0x70 merken.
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

// Missionsschritt C3M5 "Open entrance to Queen's lair": Objekt +0x70 übernimmt +0x80/+0x84 und bekommt 0x32a, Objekt
// +0x74 bekommt 0x344, 0x342 und dreimal 0x341 (0x17). Rückgabe wie EAX (letzte Nachricht oder 0).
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

uint8_t* unit_table_base() {
    return reinterpret_cast<uint8_t*>(global_5b7e90_field_94_4f0290());
}

// Einheit (Id +0x40) aus dem Slot +off der Tabelle: ab Zustand 0xaa bis 0xad in +0x88/+0x8c als Id in p+0x60+n*4
// eintragen.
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
int __cdecl table_entry_init_id0d_4e27a0() {
    return table_entry_init(0x0d, 0x4e27f0, 0x140);
}
RE_HOOK(0x4e27a0, table_entry_init_id0d_4e27a0, "83 ec 34 56 57 83 ec 34");

// FUNCTION: STTA 0x4e05e0
int __cdecl table_entry_init_id1a_4e05e0() {
    return table_entry_init(0x1a, 0x4e0640, 0xac);
}
RE_HOOK(0x4e05e0, table_entry_init_id1a_4e05e0, "83 ec 34 56 57 83 ec 34");

// FUNCTION: STTA 0x4e3e80
int __cdecl table_entry_init_id1b_4e3e80() {
    return table_entry_init(0x1b, 0x4e3ee0, 0x2a8);
}
RE_HOOK(0x4e3e80, table_entry_init_id1b_4e3e80, "83 ec 34 56 57 83 ec 34");

// FUNCTION: STTA 0x4e55a0
int __cdecl table_entry_init_id1c_4e55a0() {
    return table_entry_init(0x1c, 0x4e5600, 0x2d4);
}
RE_HOOK(0x4e55a0, table_entry_init_id1c_4e55a0, "83 ec 34 56 57 83 ec 34");

// FUNCTION: STTA 0x4e6ac0
int __cdecl table_entry_init_id05_4e6ac0() {
    return table_entry_init(0x05, 0x4e6b20, 0x90);
}
RE_HOOK(0x4e6ac0, table_entry_init_id05_4e6ac0, "83 ec 34 56 57 83 ec 34");

// FUNCTION: STTA 0x4e8d90
int __cdecl table_entry_init_id06_4e8d90() {
    return table_entry_init(0x06, 0x4e8df0, 0x224);
}
RE_HOOK(0x4e8d90, table_entry_init_id06_4e8d90, "83 ec 34 56 57 83 ec 34");

// FUNCTION: STTA 0x4e9ab0
int __cdecl table_entry_init_id07_4e9ab0() {
    return table_entry_init(0x07, 0x4e9b10, 0x368);
}
RE_HOOK(0x4e9ab0, table_entry_init_id07_4e9ab0, "83 ec 34 56 57 83 ec 34");

// FUNCTION: STTA 0x4eb1b0
int __cdecl table_entry_init_id08_4eb1b0() {
    return table_entry_init(0x08, 0x4eb210, 0x74);
}
RE_HOOK(0x4eb1b0, table_entry_init_id08_4eb1b0, "83 ec 34 56 57 83 ec 34");

// FUNCTION: STTA 0x4ecbf0
int __cdecl table_entry_init_id1d_4ecbf0() {
    return table_entry_init(0x1d, 0x4ecc50, 0x48);
}
RE_HOOK(0x4ecbf0, table_entry_init_id1d_4ecbf0, "83 ec 34 56 57 83 ec 34");

// Die 18 Slots +0x1f4 bis +0x247 der Tabelle (global_5b7e90): Gruppe a belegt Slot a*6-6 bis a*6-1. Flag 0x800000 muss
// bei den Einheiten der Gruppe gesetzt, bei allen anderen gelöscht sein. Rückgabe 1/0 (Vergleich vorzeichenlos wie im
// Original).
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

// Missionsschritt C1M1A "Find Special Units": Callback 0x4e82a0, dann Ziele Rot/Grün/Blau (Typ 0x2c, 0x2b, 0x2a)
// zählen. Rückgabe wie EAX (Ergebnis des letzten send_242).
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

// Computer-Liste: Typ-0x22-Einheiten nach Antwort k (Nachricht 0x34e, 1 bis 6) in je drei Plätze ab p+(k+0x31)*12
// eintragen; Typ-0xd-Einheiten in p+0x240.. eintragen, wenn der Abstand^2 zu Punkt i der Tabelle 0x57a520 höchstens
// Schwelle ist (NaN: ja). Rückgabe immer 0.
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

// Missionsschritt C3M5: durchläuft die Tabelle aus global_5b8374 (Einträge ab +0x28, je 12 Byte: Id, Art). Art 1 bis 3:
// Callback 0x4e2070 per Nachricht 0x352; Art 5: Id nach p+0x74, Callback 0x4e21d0 per Nachricht 0x352. Rückgabe wie
// EAX: 0 ohne Tabelle, die Tabelle selbst bei Anzahl 0, sonst der Zähler.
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

// Missionsschritt C1M1A "Respawn Worker bug": löscht das Objekt zu p+0x6c und erzeugt ein neues vom Typ 0x1b an der
// Position 0x57a880 (Nachricht 0x113 über 0x49ade0), merkt dessen Id in p+0x6c und setzt +0x84 aus der Typtabelle *
// 0x55c34c. Rückgabe wie EAX: Zeiger aus send_122+0xa0, bei fehlendem Objekt 0.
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

// Computer-Liste: Typ-0x22-Einheiten nach Antwort der Nachricht 0x34e: 2 nach p+0x50.. (höchstens 5, Zähler +0xdc), 3
// nach p+0x64.. (höchstens 15, Zähler +0xe0), 4 nach p+0xa0 (höchstens 1, Zähler +0xe4). Danach bei allen Einträgen der
// send_11b-Liste vom Typ 0x41 die Bits 0x600000 in +0x18 löschen. Rückgabe immer 0.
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

// ---- Paket w10_7
namespace {
void*& g_node_5d20fc = re::global<void*>(0x5d20fc);
auto* const foreach_result_488110 = re::orig<uint8_t* __cdecl(void*, const void*)>(0x488110);
auto* const list_foreach_others_48d950 = re::orig<int __cdecl(void*, void*, void*, int)>(0x48d950);
auto* const global_5b7f14_get = re::orig<void* __cdecl()>(0x4f0080);
auto* const global_5b7f18_get = re::orig<uint8_t* __cdecl()>(0x4f0090);
auto* const tree_find_by_key_field_ec_54a410 = re::orig<uint8_t* __cdecl(void*, const void*)>(0x54a410);
auto* const table_add_entry_4f2a80 = re::orig<int __cdecl(void*, int, int)>(0x4f2a80);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(uint8_t*, uint32_t, float)>(0x5402d0);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(uint8_t*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const unit_count_flag_filter_497ba0 = re::orig<int __cdecl(int, uint32_t, uint32_t)>(0x497ba0);
auto* const field8_of_field2c_of_dispatch_43fb00 = re::orig<int __cdecl()>(0x43fb00);
auto* const array30_get_43fb10 = re::orig<int __cdecl(int*, int)>(0x43fb10);
auto* const flag7c_bit10_update_49ebc0 = re::orig<int __cdecl(void*, int)>(0x49ebc0);
auto* const flag7c_bit8_update_49eb90 = re::orig<int __cdecl(void*, int)>(0x49eb90);
auto* const handles_notify_5b8374_4f1880 = re::orig<unsigned __cdecl(int, int, int)>(0x4f1880);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const fpu_atan2 = re::orig<float __cdecl(float, float)>(0x53c590);
auto* const vec3_normalize_to_53cac0 = re::orig<float __cdecl(const float*, float*)>(0x53cac0);
auto* const euler_xyz_to_quat_53d170 = re::orig<void __cdecl(const float*, float*)>(0x53d170);

const float& g_float_55c418 = re::global<const float>(0x55c418);
const float& g_float_55c340 = re::global<const float>(0x55c340);
const float& g_float_55c360 = re::global<const float>(0x55c360);
const float& g_float_55c3a8 = re::global<const float>(0x55c3a8);
const float& g_float_55c3c0 = re::global<const float>(0x55c3c0);
const float& g_float_55c918 = re::global<const float>(0x55c918);
const float& g_float_55c91c = re::global<const float>(0x55c91c);
float& g_float_5b7b98 = re::global<float>(0x5b7b98);
float& g_float_584588 = re::global<float>(0x584588);
int& g_int_58458c = re::global<int>(0x58458c);
const float& g_float_57ca80 = re::global<const float>(0x57ca80);
const float& g_float_57ca84 = re::global<const float>(0x57ca84);
const float& g_float_57ca88 = re::global<const float>(0x57ca88);

void* const cb_4e8850 = reinterpret_cast<void*>(0x4e8850);
constexpr uint32_t cb_53f5d0 = 0x53f5d0;

int foreach_others_with(const void* key, void* cb, int arg) {
    uint8_t* const r = foreach_result_488110(g_node_5d20fc, key);
    return list_foreach_others_48d950(g_node_5d20fc, r, cb, arg);
}
// Feld setzen und Einträge mit fester Flagge und 1.0f umschreiben (Bug-Käfig, Spawner).
int spw_reset_entries(uint8_t* obj, uint32_t idx) {
    spw_field_set_float_scaled_5402d0(obj, idx, 0.0f);
    return spw_entries_set_fields_flags_5405b0(obj, static_cast<int>(idx), 0xffffffffu, cb_53f5d0, 0, 9, 0x3f800000u);
}
}  // namespace

// FUNCTION: STTA 0x4e8820
int __cdecl foreach_others_cb4e8850_1_4e8820() {
    return foreach_others_with(str(0x56fc48), cb_4e8850, 1);
}
RE_HOOK(0x4e8820, foreach_others_cb4e8850_1_4e8820, "a1 fc 20 5d 00 68 48 fc 56 00");

// FUNCTION: STTA 0x4e88b0
int __cdecl foreach_others_cb4e8850_0_4e88b0() {
    return foreach_others_with(str(0x56fc48), cb_4e8850, 0);
}
RE_HOOK(0x4e88b0, foreach_others_cb4e8850_0_4e88b0, "a1 fc 20 5d 00 68 48 fc 56 00");

// Setzt Bit 4 in +0x20 der Objekte, die unter den vier Namen in 0x584578 (Ship01, Ship02, ...) im Baum stehen.
// Rückgabe: letztes Suchergebnis wie EAX.
// FUNCTION: STTA 0x4ed6b0
void* __cdecl ships_set_flag4_4ed6b0() {
    const char* const* names = &re::global<const char*>(0x584578);
    uint8_t* r = nullptr;
    for (int i = 0; i < 4; ++i) {
        r = tree_find_by_key_field_ec_54a410(global_5b7f14_get(), names[i]);
        if (r) at<uint32_t>(r, 0x20) |= 4;
    }
    return r;
}
RE_HOOK(0x4ed6b0, ships_set_flag4_4ed6b0, "56 be 78 45 58 00 8b 06 50");

// Bei arg == 0 ist EAX im Original unbestimmt (hier 0).
// FUNCTION: STTA 0x4e8870
int __cdecl foreach_others_cb4e8850_4e8870(const void* key, int arg) {
    if (!arg) return 0;
    return foreach_others_with(key, cb_4e8850, arg);
}
RE_HOOK(0x4e8870, foreach_others_cb4e8850_4e8870, "56 8b 74 24 0c 85 f6 74 27");

// FUNCTION: STTA 0x4e5290
int __cdecl foreach_others_cb4d4c10_4e5290(const void* key) {
    uint8_t* const r = foreach_result_488110(g_node_5d20fc, key);
    if (r) list_foreach_others_48d950(g_node_5d20fc, r, reinterpret_cast<void*>(0x4d4c10), 0);
    return 1;
}
RE_HOOK(0x4e5290, foreach_others_cb4d4c10_4e5290, "8b 44 24 04 8b 0d fc 20 5d 00");

// FUNCTION: STTA 0x4e52d0
int __cdecl foreach_others_cb4d4c70_4e52d0(const void* key) {
    uint8_t* const r = foreach_result_488110(g_node_5d20fc, key);
    if (r) list_foreach_others_48d950(g_node_5d20fc, r, reinterpret_cast<void*>(0x4d4c70), 0);
    return 1;
}
RE_HOOK(0x4e52d0, foreach_others_cb4d4c70_4e52d0, "8b 44 24 04 8b 0d fc 20 5d 00");

// FUNCTION: STTA 0x4e1810
int __cdecl rdoor_entry_add_4e1810(void* p) {
    at(p, 0x60) = -1;
    uint8_t* const r = foreach_result_488110(g_node_5d20fc, str(0x56ef7c));
    const int e = list_entry_add_4f9b40(r + 0x10, 0, 0xf, 0x400, static_cast<int>(0xffffa800), 0);
    at(p, 0x60) = e;
    return e;
}
RE_HOOK(0x4e1810, rdoor_entry_add_4e1810, "56 8b 74 24 08 68 7c ef 56 00");

// FUNCTION: STTA 0x4e1850
int __cdecl c3m5_set_retrieval_zone_4e1850(void* p) {
    bt_log(str(0x579b20));
    uint8_t* const z = foreach_result_488110(g_node_5d20fc, str(0x56ddcc));
    at<void*>(p, 0xa8) = z;
    const int r = table_add_entry_4f2a80(z, 1, 0);
    at<float>(p, 0x38) = at<float>(z, 0x10);
    at<float>(p, 0x3c) = at<float>(z, 0x14);
    at<float>(p, 0x40) = at<float>(z, 0x18);
    return r;
}
RE_HOOK(0x4e1850, c3m5_set_retrieval_zone_4e1850, "56 57 68 20 9b 57 00");

// FUNCTION: STTA 0x4e8a90
int __cdecl c1m1a_close_bug_cage_4e8a90(void* p) {
    bt_log(str(0x57b454));
    uint8_t* const o = at<uint8_t*>(p, 0x78);
    if (!o) return 0;
    return spw_reset_entries(o, at<uint32_t>(p, 0x80));
}
RE_HOOK(0x4e8a90, c1m1a_close_bug_cage_4e8a90, "56 68 54 b4 57 00 e8 65 93 04 00");

// FUNCTION: STTA 0x4e8610
int __cdecl c1m1a_open_bug_cage_4e8610(void* p) {
    bt_log(str(0x57b374));
    uint8_t* const o = at<uint8_t*>(p, 0x78);
    if (!o) return 0;
    at<uint32_t>(o, 0xc) &= 0xffffffbfu;
    return spw_reset_entries(at<uint8_t*>(p, 0x78), at<uint32_t>(p, 0x7c));
}
RE_HOOK(0x4e8610, c1m1a_open_bug_cage_4e8610, "56 68 74 b3 57 00 e8 e5 97 04 00");

// Rückgabe: neuer Wert von obj+0xc (EAX).
// FUNCTION: STTA 0x4e66e0
uint32_t __cdecl spw_reset_obj1e8_4e66e0(void* p) {
    spw_reset_entries(at<uint8_t*>(p, 0x1e8), 0);
    at<uint32_t>(at<uint8_t*>(p, 0x1e8), 0xc) &= 0xffffffbfu;
    uint8_t* const o = at<uint8_t*>(p, 0x1e8);
    const uint32_t f = at<uint32_t>(o, 0xc) & 0xfffffdffu;
    at<uint32_t>(o, 0xc) = f;
    return f;
}
RE_HOOK(0x4e66e0, spw_reset_obj1e8_4e66e0, "56 8b 74 24 08 6a 00 6a 00");

// Rückgabe wie EAX: Zählergebnis, sonst b (Zeiger).
// FUNCTION: STTA 0x4e3db0
int __cdecl check_units_set_flag2000_4e3db0(int, void* b) {
    int* const r = reinterpret_cast<int*>(input_dispatch(global_5b7ec4_get(), 0x11b, 0, 0));
    if (r) {
        const int n = unit_count_flag_filter_497ba0(r[2], 0x1004000, 0x10000000);
        if (n) return n;
    } else {
        at(b, 0x114) = 0;
    }
    at<uint32_t>(b, 0xc) |= 0x2000;
    return reinterpret_cast<int>(b);
}
RE_HOOK(0x4e3db0, check_units_set_flag2000_4e3db0, "6a 00 6a 00 68 1b 01 00 00");

// Rückgabe wie EAX: Zählergebnis, ohne Treffer in der Liste p.
// FUNCTION: STTA 0x4e6360
int __cdecl check_units_set_state5_4e6360(void* p) {
    int* const r = reinterpret_cast<int*>(input_dispatch(global_5b7ec4_get(), 0x11b, 0, 0));
    if (!r) {
        at(p, 0x1b8) = 0;
        at(p, 0x2c) = 5;
        return reinterpret_cast<int>(p);
    }
    const int n = unit_count_flag_filter_497ba0(r[2], 0x1004000, 0x10000000);
    at(p, 0x1b8) = n;
    if (!n) at(p, 0x2c) = 5;
    return n;
}
RE_HOOK(0x4e6360, check_units_set_state5_4e6360, "6a 00 6a 00 68 1b 01 00 00");

// Rückgabe: Ergebnis des letzten Durchlaufs (0, wenn dessen Zeiger leer war).
// FUNCTION: STTA 0x4eae20
int __cdecl spw_entries_reset_5_4eae20(void* p) {
    int ret = 0;
    for (int i = 0; i < 5; ++i) {
        uint8_t* const o = at<uint8_t*>(p, 0x348 + i * 4);
        if (!o) {
            ret = 0;
            continue;
        }
        at<uint32_t>(o, 0xc) &= 0xffffffbfu;
        ret = spw_reset_entries(at<uint8_t*>(p, 0x348 + i * 4), at<uint32_t>(p, 0x35c));
    }
    return ret;
}
RE_HOOK(0x4eae20, spw_entries_reset_5_4eae20, "55 56 57 8b 7c 24 10 bd 05 00 00 00");

// FUNCTION: STTA 0x4e1a00
int __cdecl c3m5_start_consort_moving_4e1a00(void* p) {
    bt_log(str(0x579b60));
    uint8_t* const c = static_cast<uint8_t*>(send_11a_49ad60(at(p, 0x70)));
    if (!c) return 0;
    input_dispatch(at(c, 0xcc), 0x31b, 0, 0);
    const int a = array30_get_43fb10(reinterpret_cast<int*>(field8_of_field2c_of_dispatch_43fb00()), 0);
    return input_dispatch(at(c, 0xcc), 0x322, a, 0);
}
RE_HOOK(0x4e1a00, c3m5_start_consort_moving_4e1a00, "56 68 60 9b 57 00 e8 f5 03 05 00");

// Rückgabe: ohne Partner das Ergebnis des zweiten send_11a (EDI), sonst der Rückgabewert von handles_notify.
// FUNCTION: STTA 0x4e23d0
unsigned __cdecl consort_notify_4e23d0(void* p) {
    uint8_t* const a = static_cast<uint8_t*>(send_11a_49ad60(at(p, 0x70)));
    uint8_t* const b = static_cast<uint8_t*>(send_11a_49ad60(at(p, 0x6c)));
    if (!a || !b) return reinterpret_cast<unsigned>(b);
    input_dispatch(at(a, 0xcc), 0x329, 2, 0);
    input_dispatch(at(a, 0xcc), 0x266, reinterpret_cast<int>(b + 0x20), 0);
    return handles_notify_5b8374_4f1880(6, 0, 0x3f800000);
}
RE_HOOK(0x4e23d0, consort_notify_4e23d0, "56 57 8b 7c 24 0c 8b 47 70 50");

// FUNCTION: STTA 0x4e1a60
int __cdecl c3m5_restart_consort_moving_4e1a60(void* p) {
    bt_log(str(0x579b80));
    uint8_t* const c = static_cast<uint8_t*>(send_11a_49ad60(at(p, 0x70)));
    if (!c) return 0;
    if (at<void*>(c, 0xc4)) {
        flag7c_bit10_update_49ebc0(at<void*>(c, 0xc4), 0);
        flag7c_bit8_update_49eb90(at<void*>(c, 0xc4), 0);
    }
    input_dispatch(at(c, 0xcc), 0x340, 1, 0);
    input_dispatch(at(c, 0xcc), 0x31b, 0, 0);
    const int x = at(p, 0xa0);
    if (x) return input_dispatch(at(c, 0xcc), 0x322, x, at(p, 0xa4));
    const int a = array30_get_43fb10(reinterpret_cast<int*>(field8_of_field2c_of_dispatch_43fb00()), 0);
    return input_dispatch(at(c, 0xcc), 0x322, a, 0);
}
RE_HOOK(0x4e1a60, c3m5_restart_consort_moving_4e1a60, "56 57 68 80 9b 57 00 e8 94 03 05 00");

// b und c: Zeiger auf je drei 4-Byte-Werte oder 0, dann Standardwerte aus 0x579330 und 0x579340. Baut eine 0x40
// Byte große Nachricht (Typ 0x12) für dispatch_113 und merkt sich +0x10 des Ergebnisses in p+0x70.
// Rückgabe: Ergebnis von dispatch_113 (EAX).
// FUNCTION: STTA 0x4e2560
uint8_t* __cdecl c3m5_respawn_consort_4e2560(void* p, const uint32_t* b, const uint32_t* c) {
    bt_log(str(0x579dd4));
    void* const old = send_11a_49ad60(at(p, 0x70));
    if (old) {
        at(p, 0x70) = 0;
        send_114_49ae00(old);
    }
    uint8_t* const node = reinterpret_cast<uint8_t*>(input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0));
    uint32_t m[16] = {};
    const uint32_t* const s = b ? b : reinterpret_cast<const uint32_t*>(0x579330);
    m[2] = s[0];
    m[3] = s[1];
    m[4] = s[2];
    const uint32_t* const t = c ? c : reinterpret_cast<const uint32_t*>(0x579340);
    m[11] = t[0];
    m[12] = t[1];
    m[13] = t[2];
    m[1] = at<uint32_t>(node, 8);
    m[8] = reinterpret_cast<uint32_t>(node + 0xc);
    m[10] = 1;
    m[0] = 0x12;
    uint8_t* const r = dispatch_113_49ade0(m, 0);
    at(p, 0x70) = at(r, 0x10);
    return r;
}
RE_HOOK(0x4e2560, c3m5_respawn_consort_4e2560, "83 ec 40 53 56 68 d4 9d 57 00");

// FUNCTION: STTA 0x4e18a0
int __cdecl c3m5_set_consort_start_state_4e18a0(void* p) {
    bt_log(str(0x579b3c));
    uint8_t* const c = static_cast<uint8_t*>(send_11a_49ad60(at(p, 0x70)));
    if (!c) return 0;
    if (at<void*>(c, 0xc4)) {
        flag7c_bit10_update_49ebc0(at<void*>(c, 0xc4), 0);
        flag7c_bit8_update_49eb90(at<void*>(c, 0xc4), 0);
    }
    input_dispatch(at(c, 0xcc), 0x340, 1, 0);
    input_dispatch(at(c, 0xcc), 0x326, 0x4e1b30, 0);
    input_dispatch(at(c, 0xcc), 0x327, 1, 0);
    input_dispatch(at(c, 0xcc), 0x319, 1, 1);
    at(p, 0x80) = at(c, 0x90);
    at(p, 0x84) = at(at<uint8_t*>(c, 0xc4), 0x44);
    uint8_t* n = send_122_49ab00();
    at<float>(c, 0x90) = at<float>(at<uint8_t*>(n, 0xa0), 0x50 + at(c, 0x1c) * 0x9c) * g_float_55c418;
    uint8_t* const o = at<uint8_t*>(c, 0xc4);
    at<float>(o, 0x44) = at<float>(o, 0x44) * g_float_55c418;
    n = send_122_49ab00();
    at<float>(c, 0x84) = at<float>(at<uint8_t*>(n, 0xa0), 0x44 + at(c, 0x1c) * 0x9c) * g_float_55c340;
    n = send_122_49ab00();
    at<float>(c, 0x88) = at<float>(at<uint8_t*>(n, 0xa0), 0x48 + at(c, 0x1c) * 0x9c) * x7_const_55c308;
    return input_dispatch(at(c, 0xcc), 0x32a, 1, 0);
}
RE_HOOK(0x4e18a0, c3m5_set_consort_start_state_4e18a0, "56 57 68 3c 9b 57 00 e8 54 05 05 00");

// Kreisbahn: Winkel 5b7b98 wächst um frame_seconds_avg * 55c360, Radius 584588 pendelt (Richtung 58458c) zwischen
// 76 und 170, daraus Position und Ausrichtung (Euler nach Quaternion) des Objekts aus 0x4f0090. Zwischenwerte in
// double statt x87-Erweiterung; NaN-Verhalten der Vergleiche wie im Original.
// FUNCTION: STTA 0x4ed6e0
void __cdecl orbit_camera_update_4ed6e0() {
    const double d = static_cast<double>(frame_seconds_avg()) * g_float_55c360;
    g_float_5b7b98 = static_cast<float>(g_float_5b7b98 + d);
    const double e = d * x7_const_55c308;
    if (g_int_58458c == 0) {
        const double v = e + g_float_584588;
        g_float_584588 = static_cast<float>(v);
        if (v > g_float_55c918) {
            g_float_584588 = 170.0f;
            g_int_58458c = 1;
        }
    } else {
        const double v = g_float_584588 - e;
        g_float_584588 = static_cast<float>(v);
        if (!(v >= g_float_55c91c)) {
            g_float_584588 = 76.0f;
            g_int_58458c = 0;
        }
    }
    float in[3];
    in[0] = static_cast<float>(fpu_cos(g_float_5b7b98) * g_float_584588);
    in[1] = static_cast<float>(fpu_sin(g_float_5b7b98) * g_float_584588);
    in[2] = 76.0f;
    float out[3];
    vec3_normalize_to_53cac0(in, out);
    out[0] *= g_float_55c3a8;
    out[1] *= g_float_55c3a8;
    out[2] *= g_float_55c3a8;
    float ang[3];
    ang[0] = static_cast<float>(fpu_sin(out[2]) + g_float_55c3c0);
    ang[1] = 0.0f;
    ang[2] = static_cast<float>(fpu_atan2(out[1], out[0]) - g_float_55c3c0);
    uint8_t* const obj = global_5b7f18_get();
    if (obj) {
        at<float>(obj, 0x18) = g_float_57ca80 + in[0];
        at<float>(obj, 0x1c) = g_float_57ca84 + in[1];
        at<float>(obj, 0x20) = g_float_57ca88 + in[2];
        euler_xyz_to_quat_53d170(ang, reinterpret_cast<float*>(obj + 0x24));
    }
}
RE_HOOK(0x4ed6e0, orbit_camera_update_4ed6e0, "83 ec 24 e8 28 68 04 00");

// ---- Paket w11_4
namespace {
auto* const swap_5b1cd4_47a540 = re::orig<int __cdecl(int)>(0x47a540);
auto* const swap_5b1cd0_47a520 = re::orig<int __cdecl(int)>(0x47a520);
auto* const owner_flag40000_set_4ae280 = re::orig<int __cdecl(int)>(0x4ae280);
auto* const obj_set_flag40_4812c0 = re::orig<int __cdecl(int)>(0x4812c0);
auto* const send_b2c_then_b21_4f9f30 = re::orig<int __cdecl(int)>(0x4f9f30);
auto* const dispatch_d14_0_496ed0 = re::orig<int __cdecl()>(0x496ed0);
auto* const global_5b7ed0_get = re::orig<void* __cdecl()>(0x4f0040);
auto* const unit_send_263_clear_flags_4f3a40 = re::orig<int __cdecl(int)>(0x4f3a40);
auto* const send_1213_to_5b7ffc_52cf50 = re::orig<int __cdecl(int, int)>(0x52cf50);
auto* const list_remove_by_key_494b10 = re::orig<int __cdecl(int)>(0x494b10);
auto* const dispatch_723_if_marked_4a7270 = re::orig<int __cdecl()>(0x4a7270);
auto* const vec3_distance_53c990 = re::orig<double __cdecl(const float*, const float*)>(0x53c990);
auto* const register_entry_34_52b990 = re::orig<int __cdecl()>(0x52b990);
auto* const table_entry_register_35_530d20 = re::orig<int __cdecl()>(0x530d20);
auto* const register_entry_33_52ca20 = re::orig<int __cdecl()>(0x52ca20);
auto* const table_register_9_4b19d0 = re::orig<int __cdecl()>(0x4b19d0);
auto* const table_register_10_4b2f80 = re::orig<int __cdecl()>(0x4b2f80);
auto* const table_register_11_4b5400 = re::orig<int __cdecl()>(0x4b5400);
auto* const table_register_12_4b6cc0 = re::orig<int __cdecl()>(0x4b6cc0);
auto* const table_entry_set_0e_4cff50 = re::orig<int __cdecl()>(0x4cff50);
auto* const table_entry_set_0f_4caa40 = re::orig<int __cdecl()>(0x4caa40);
auto* const table_entry_set_10_4c2d50 = re::orig<int __cdecl()>(0x4c2d50);
auto* const table_register_17_4bae50 = re::orig<int __cdecl()>(0x4bae50);
auto* const table_entry_set_12_4c5290 = re::orig<int __cdecl()>(0x4c5290);
auto* const table_register_19_4bdba0 = re::orig<int __cdecl()>(0x4bdba0);
auto* const table_register_20_4b8290 = re::orig<int __cdecl()>(0x4b8290);
auto* const table_register_21_4bff30 = re::orig<int __cdecl()>(0x4bff30);
auto* const table_entry_set_16_4d3720 = re::orig<int __cdecl()>(0x4d3720);
auto* const table_entry_set_17_4d55a0 = re::orig<int __cdecl()>(0x4d55a0);
auto* const table_entry_set_18_4d77f0 = re::orig<int __cdecl()>(0x4d77f0);
auto* const table_entry_set_19_4dcc90 = re::orig<int __cdecl()>(0x4dcc90);
const float& g_volume_min = re::global<const float>(0x55c324);
const float& g_float_55c4d8 = re::global<const float>(0x55c4d8);
const float& g_float_55c6e8 = re::global<const float>(0x55c6e8);
const float& g_float_55c410 = re::global<const float>(0x55c410);
const uint32_t (&vec_57c0a8)[3] = re::global<const uint32_t[3]>(0x57c0a8);
const uint32_t (&vec_57c0b8)[3] = re::global<const uint32_t[3]>(0x57c0b8);
const uint32_t (&vec_5781e0)[3] = re::global<const uint32_t[3]>(0x5781e0);
const uint32_t (&vec_5781f0)[3] = re::global<const uint32_t[3]>(0x5781f0);
uint8_t*& g_5c7dc4 = re::global<uint8_t*>(0x5c7dc4);

int ptr_arg(const void* p) {
    return reinterpret_cast<int>(p);
}

// Stellt die sechs Einheiten eines Trupps (Slots ab slot_off der Tabelle) nebeneinander auf (C1M1D).
// Rückgabe wie EAX der letzten Runde.
int c1m1d_deploy_squad_units(const char* fmt, int slot_off, float (&pos)[3], const float (&dir)[3]) {
    int r = 0;
    for (uint32_t i = 0; i < 6; ++i) {
        r = 0;
        void* const tab = reinterpret_cast<void*>(global_5b7e90_field_94_4f0290());
        const int slot = at(tab, slot_off + static_cast<int>(i) * 4);
        if (!slot) continue;
        uint8_t* const u = static_cast<uint8_t*>(send_11a_49ad60(at(reinterpret_cast<void*>(slot), 0x40)));
        if (!u) continue;
        bt_log(fmt, at(u, 0x10));
        input_dispatch(at(u, 0xcc), 0x24b, ptr_arg(pos), ptr_arg(dir));
        r = input_dispatch(at(u, 0xcc), 0x423, 1, 0);
        at<uint32_t>(u, 0x18) |= 0x800000;
        const double w = at<float>(u, 0x2c);
        if (i == 0) pos[1] = static_cast<float>(w * g_float_55c6e8 + pos[1]);
        pos[0] = static_cast<float>(pos[0] - w * g_float_55c410);
    }
    return r;
}
}  // namespace

// Setzt Zustandswerte und Flags, löscht bei allen Einheiten der Liste die Bits 0x10800000. Rückgabe immer 0.
// FUNCTION: STTA 0x4ed860
int __cdecl set_flags_clear_unit_bits_4ed860() {
    swap_5b1cd4_47a540(1);
    owner_flag40000_set_4ae280(1);
    obj_set_flag40_4812c0(1);
    send_b2c_then_b21_4f9f30(1);
    dispatch_d14_0_496ed0();
    swap_5b1cd0_47a520(0);
    void* const g = global_5b7ed0_get();
    if (g) {
        void* const o = at<void*>(at<void*>(g, 0x2c), 8);
        if (o) at<uint32_t>(o, 0) |= 0x200;
    }
    uint8_t* const r = send_11b_49adc0();
    if (r) {
        void* const list = r + 0xc;
        for (uint8_t* n = list_first(list); n; n = list_next(list, n)) at<uint32_t>(n, 0x18) &= 0xef7fffff;
    }
    return 0;
}
RE_HOOK(0x4ed860, set_flags_clear_unit_bits_4ed860, "6a 01 e8 d9 cc f8 ff 6a 01");

// C3M5 "Resurrecting Colonel Cheng". Rückgabe wie EAX: p[0x50].
// FUNCTION: STTA 0x4e2490
int __cdecl c3m5_resurrect_cheng_4e2490(int /*a*/, void* p) {
    void* const e = send_11a_49ad60(at(p, 0x6c));
    if (e) {
        if (input_dispatch(at(e, 0xcc), 0x21c, 0, 0) == 1) {
            bt_log(str(0x579da4), at(e, 0x10));
            unit_send_263_clear_flags_4f3a40(at(p, 0x6c));
        }
    }
    const uint32_t f = at<uint32_t>(p, 0);
    if (f & 0x10000) {
        at<uint32_t>(p, 0) = f & 0xfffeffff;
        c3m5_respawn_consort_4e2560(p, &at<uint32_t>(p, 0x88), &at<uint32_t>(p, 0x94));
        c3m5_consort_respawn_state_4e2300(p, 1);
        c3m5_set_consort_start_state_4e18a0(p);
        at<uint32_t>(p, 0) |= 0x10;
        c3m5_restart_consort_moving_4e1a60(p);
    } else {
        c3m5_consort_respawn_state_4e2300(p, 1);
        at<uint32_t>(p, 0) |= 0x10;
        c3m5_restart_consort_moving_4e1a60(p);
    }
    at(p, 0x48) = at(p, 0x50);
    at(p, 0x54) = at(p, 0x58);
    return at(p, 0x50);
}
RE_HOOK(0x4e2490, c3m5_resurrect_cheng_4e2490, "56 8b 74 24 0c 57 8b 46 6c 50");

// C3M5 Sonderfiguren: a = Einheit, b = Missionsdaten. Rückgabe immer 1.
// FUNCTION: STTA 0x4e1710
int __cdecl c3m5_special_unit_check_4e1710(void* a, void* b) {
    const uint32_t f = at<uint32_t>(a, 0x18);
    if (f & 0x10000) {
        if (at(a, 0x1c) == 0x84) {
            bt_log(str(0x579ae4));
            at(b, 0x6c) = at(a, 0x10);
            input_dispatch(at(a, 0xcc), 0x225, 1, 0);
            input_dispatch(at(a, 0xcc), 0x41c, 0xc0000, 0);
            input_dispatch(at(a, 0xcc), 0x226, 0, 0);
        }
        return 1;
    }
    if ((f & 0x20000) && !(f & 0xc8)) {
        const int k = at(a, 0x1c);
        if (k == 0x12) {
            if (strcmpi_crt(reinterpret_cast<const char*>(static_cast<uint8_t*>(a) + 0x100), str(0x579adc)) == 0) {
                bt_log(str(0x579ac0));
                at(b, 0x70) = at(a, 0x10);
                c3m5_set_consort_start_state_4e18a0(b);
                return 1;
            }
        } else if (k == 0x15) {
            ++at(b, 0x7c);
        }
    }
    return 1;
}
RE_HOOK(0x4e1710, c3m5_special_unit_check_4e1710, "56 8b 74 24 08 8b 46 18");

// Setzt die 0x12 Slots (je 0x1c Byte ab +0x15c) zurück, stellt die Einheiten der Liste auf die Positionen ab +0x44,
// räumt die Einträge ab +0x150 auf. Rückgabe wie EAX von dispatch_723_if_marked.
// FUNCTION: STTA 0x4eafd0
int __cdecl deploy_units_from_slots_4eafd0(int /*a*/, void* p) {
    at<uint32_t>(p, 0) &= 0xffcfffff;
    at(p, 0x11c) = 0;
    for (int i = 0; i < 0x12; ++i) {
        uint8_t* const q = static_cast<uint8_t*>(p) + 0x15c + i * 0x1c;
        if (at(q, 8) != 1) at(q, 0) = -1;
    }
    at(p, 0x11c) = 0;
    uint8_t* const r = send_11b_49adc0();
    void* const list = r + 0xc;
    for (uint8_t* n = list_first(list); n; n = list_next(list, n)) {
        const int idx = at(p, 0x11c);
        const float dir[3] = {1.0f, 0.0f, 0.0f};
        float pos[3];
        pos[0] = static_cast<float>(static_cast<double>(at<float>(p, idx * 12 + 0x44)) + g_float_55c4d8);
        pos[1] = at<float>(p, idx * 12 + 0x48);
        pos[2] = at<float>(p, idx * 12 + 0x4c);
        at(p, 0x11c) = idx + 1;
        input_dispatch(at(n, 0xcc), 0x24b, ptr_arg(pos), ptr_arg(dir));
        input_dispatch(at(n, 0xcc), 0x423, 1, 0);
        at<uint32_t>(n, 0x18) |= 0x10600000;
        unit_send_263_clear_flags_4f3a40(at(n, 0x10));
    }
    send_1213_to_5b7ffc_52cf50(0, 0x3f000000);
    if (at(p, 0x344) > 0) {
        uint8_t* s = static_cast<uint8_t*>(p) + 0x150;
        int i = 0;
        do {
            list_remove_by_key_494b10(at(s, -4));
            at(s, 0) = 0;
            at(s, 4) = 0;
            at(s, 8) = 0;
            at(s, 0x10) = 0;
            ++i;
            s += 0x1c;
        } while (i < at(p, 0x344));
    }
    at(p, 0x344) = 0;
    return dispatch_723_if_marked_4a7270();
}
RE_HOOK(0x4eafd0, deploy_units_from_slots_4eafd0, "83 ec 18 b9 12 00 00 00 53 55");

// C1M1D "Deploy squad": Trupp 1 (Slots ab +0x1f4) und Trupp 2 (ab +0x20c) aufstellen.
// Rückgabe wie EAX der letzten Runde.
// FUNCTION: STTA 0x4ec690
int __cdecl c1m1d_deploy_squads_4ec690() {
    bt_log(str(0x57ca34));
    const float dir[3] = {0.0f, -1.0f, 0.0f};
    float pos[3];
    std::memcpy(pos, vec_57c0a8, sizeof(pos));
    c1m1d_deploy_squad_units(str(0x57ca0c), 0x1f4, pos, dir);
    std::memcpy(pos, vec_57c0b8, sizeof(pos));
    return c1m1d_deploy_squad_units(str(0x57c9e4), 0x20c, pos, dir);
}
RE_HOOK(0x4ec690, c1m1d_deploy_squads_4ec690, "83 ec 18 53 56 57 68 34 ca 57 00");

// Meldet alle Tabelleneinträge an (erster: Index 4, Rückruf 0x4edb00, Größe 0x814), bricht beim ersten Fehlschlag mit 0
// ab.
// FUNCTION: STTA 0x4ed8e0
int __cdecl tables_register_all_4ed8e0() {
    if (!table_entry_set_537960(4, 0x4edb00, 8, 0x814, 0, 0, 0, 0, 0, 0, 0, 0, 0)) return 0;
    if (!register_entry_34_52b990()) return 0;
    if (!table_entry_register_35_530d20()) return 0;
    if (!register_entry_33_52ca20()) return 0;
    if (!table_entry_init_id05_4e6ac0()) return 0;
    if (!table_entry_init_id06_4e8d90()) return 0;
    if (!table_entry_init_id07_4e9ab0()) return 0;
    if (!table_entry_init_id08_4eb1b0()) return 0;
    if (!table_register_9_4b19d0()) return 0;
    if (!table_register_10_4b2f80()) return 0;
    if (!table_register_11_4b5400()) return 0;
    if (!table_register_12_4b6cc0()) return 0;
    if (!table_entry_init_id0d_4e27a0()) return 0;
    if (!table_entry_set_0e_4cff50()) return 0;
    if (!table_entry_set_0f_4caa40()) return 0;
    if (!table_entry_set_10_4c2d50()) return 0;
    if (!table_register_17_4bae50()) return 0;
    if (!table_entry_set_12_4c5290()) return 0;
    if (!table_register_19_4bdba0()) return 0;
    if (!table_register_20_4b8290()) return 0;
    if (!table_register_21_4bff30()) return 0;
    if (!table_entry_set_16_4d3720()) return 0;
    if (!table_entry_set_17_4d55a0()) return 0;
    if (!table_entry_set_18_4d77f0()) return 0;
    if (!table_entry_set_19_4dcc90()) return 0;
    if (!table_entry_init_id1a_4e05e0()) return 0;
    if (!table_entry_init_id1b_4e3e80()) return 0;
    return table_entry_init_id1c_4e55a0() != 0;
}
RE_HOOK(0x4ed8e0, tables_register_all_4ed8e0, "83 ec 34 56 57 83 ec 34 33 c0");

// Zentriert und skaliert das Vertexfeld (Stride 0x14) des Objekts hinter g_5c7dc4 auf param/maxdist.
// Rückgabe: im Original ein Schleifenrest in EAX, ungenutzt, hier void.
// FUNCTION: STTA 0x4efa50
void __cdecl vertex_array_recenter_scale_4efa50(float param) {
    if (!g_5c7dc4) return;
    uint8_t* const S = at<uint8_t*>(at<uint8_t*>(g_5c7dc4, 0xb4), 0x64);
    uint32_t i = 0;
    const uint32_t n = at<uint32_t>(S, 4);
    float maxdist = 0.0f;
    float minv = 1000.0f;
    float l20 = 0.0f, l24 = 0.0f;
    uint32_t best = n;
    if (n != 0) {
        float cur = g_volume_min;
        uint8_t* v = at<uint8_t*>(S, 0x28) + 8;
        do {
            const float z = at<float>(v, 0);
            if (!(cur >= z)) {  // FCOM + TEST AH,1: kleiner oder unordentlich
                l20 = at<float>(v, 4);
                l24 = at<float>(v, 8);
                best = i;
                cur = z;
            }
            if (!(z >= minv)) minv = z;
            ++i;
            v += 0x14;
        } while (i < n);
    }
    if (best != n) {
        at<uint32_t>(at<uint8_t*>(S, 0x28), best * 0x14 + 0xc) = 0x3c000000;
        at<uint32_t>(at<uint8_t*>(S, 0x28), best * 0x14 + 0x10) = 0x3c000000;
        if (at<uint32_t>(S, 8) != 0) {
            uint32_t m = 0;
            int off = 0;
            do {
                const uint32_t k = at<uint32_t>(S, 0xc);
                uint32_t j = 0;
                if (k != 0) {
                    const int* idx = reinterpret_cast<const int*>(at<uint8_t*>(S, 0x2c) + off + 0x14);
                    uint8_t* const verts = at<uint8_t*>(S, 0x28);
                    do {
                        const float a = at<float>(verts, *idx * 0x14 + 0xc);
                        const float b = at<float>(verts, *idx * 0x14 + 0x10);
                        if (a < l20 || a > l20) break;  // TEST AH,0x40: gleich oder unordentlich weiter
                        if (b < l24 || b > l24) break;
                        ++j;
                        ++idx;
                    } while (j < k);
                }
                if (j == k) {
                    for (uint32_t c = 0; c < k;) {
                        const int id = at(at<uint8_t*>(S, 0x2c), off + 0x14 + static_cast<int>(c) * 4);
                        ++c;
                        at<uint32_t>(at<uint8_t*>(S, 0x28), id * 0x14 + 0xc) = 0x3c000000;
                        at<uint32_t>(at<uint8_t*>(S, 0x28), id * 0x14 + 0x10) = 0x3c000000;
                        if (!(c < at<uint32_t>(S, 0xc))) break;
                    }
                }
                ++m;
                off += 0x24;
            } while (m < at<uint32_t>(S, 8));
        }
    }
    float c3[3];
    c3[0] = at<float>(S, 0x14);
    c3[1] = at<float>(S, 0x18);
    c3[2] = minv;
    for (uint32_t q = 0; q < at<uint32_t>(S, 4); ++q) {
        const double d = vec3_distance_53c990(reinterpret_cast<const float*>(at<uint8_t*>(S, 0x28) + q * 0x14), c3);
        if (d > maxdist) maxdist = static_cast<float>(d);
    }
    param = static_cast<float>(static_cast<double>(param) / maxdist);
    if (at<uint32_t>(S, 4) != 0) {
        int off = 0;
        uint32_t c = 0;
        do {
            uint8_t* const v = at<uint8_t*>(S, 0x28) + off;
            ++c;
            const float t1 = static_cast<float>(static_cast<double>(at<float>(v, 4)) - c3[1]);
            const float t2 = static_cast<float>(static_cast<double>(at<float>(v, 8)) - c3[2]);
            at<float>(v, 0) = static_cast<float>((static_cast<double>(at<float>(v, 0)) - c3[0]) * param);
            at<float>(v, 4) = static_cast<float>(static_cast<double>(t1) * param);
            at<float>(v, 8) = static_cast<float>(static_cast<double>(t2) * param);
            at<float>(v, 8) = static_cast<float>(static_cast<double>(minv) + at<float>(v, 8));
            off += 0x14;
        } while (c < at<uint32_t>(S, 4));
    }
    at(S, 0x14) = 0;
    at(S, 0x18) = 0;
}
RE_HOOK(0x4efa50, vertex_array_recenter_scale_4efa50, "a1 c4 7d 5c 00 83 ec 30 55 33 ed");

// C3M4 "Respawn victorious consort": b = Position, c = Richtung (je 3 Wörter, sonst Vorgaben). Rückgabe wie EAX.
// FUNCTION: STTA 0x4e0140
int __cdecl c3m4_respawn_victorious_consort_4e0140(void* p, const uint32_t* b, const uint32_t* c) {
    bt_log(str(0x579170));
    void* const old = send_11a_49ad60(at(p, 0x1c4));
    if (old) {
        at(p, 0x1c4) = 0;
        send_114_49ae00(old);
    }
    const int r = input_dispatch(global_5b7ec4_get(), 0x124, ptr_arg(str(0x56107c)), 0);
    uint32_t W[16] = {};
    const uint32_t* const bp = b ? b : vec_5781e0;
    W[2] = bp[0];
    W[3] = bp[1];
    W[4] = bp[2];
    const uint32_t* const cp = c ? c : vec_5781f0;
    W[11] = cp[0];
    W[12] = cp[1];
    W[13] = cp[2];
    W[1] = at<uint32_t>(reinterpret_cast<void*>(r), 8);
    W[8] = static_cast<uint32_t>(r + 0xc);
    W[10] = 1;
    W[0] = 0x12;
    uint8_t* const u = dispatch_113_49ade0(W, 0);
    if (!u) return 0;
    at(p, 0x1c4) = at(u, 0x10);
    at<float>(u, 0xbc) = 5.0f;
    input_dispatch(at(u, 0xc8), 0x20, 5, 0);
    input_dispatch(at(u, 0xcc), 0x332, 0, 0);
    input_dispatch(at(u, 0xcc), 0x32a, 1, 0);
    uint8_t* g = send_122_49ab00();
    at<float>(u, 0x90) = at<float>(at<uint8_t*>(g, 0xa0) + at(u, 0x1c) * 0x9c, 0x50) * g_float_55c418;
    uint8_t* const c4 = at<uint8_t*>(u, 0xc4);
    at<float>(c4, 0x44) = at<float>(c4, 0x44) * g_float_55c418;
    g = send_122_49ab00();
    at<float>(u, 0x84) = at<float>(at<uint8_t*>(g, 0xa0) + at(u, 0x1c) * 0x9c, 0x44) * g_float_55c340;
    g = send_122_49ab00();
    at<float>(u, 0x88) = at<float>(at<uint8_t*>(g, 0xa0) + at(u, 0x1c) * 0x9c, 0x48) * x7_const_55c308;
    input_dispatch(at(u, 0xcc), 0x326, 0x4df2f0, 0);
    return input_dispatch(at(u, 0xcc), 0x327, 1, 0);
}
RE_HOOK(0x4e0140, c3m4_respawn_victorious_consort_4e0140, "83 ec 40 53 55 56 68 70 91 57 00");

// ---- Paket w13_4 ----------------------------------------------------------------------------------------------------
namespace {
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const global_5b7ee4_get = re::orig<int __cdecl()>(0x4eff80);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const table_instance_new_1f_51ba50 = re::orig<uint8_t* __cdecl(int, int, int)>(0x51ba50);
auto* const world_icon_add_4948e0 = re::orig<int __cdecl(uint32_t, const int*, const int*, const int*, int)>(0x4948e0);
const double& g_double_55c900 = re::global<const double>(0x55c900);
}  // namespace

// C1M1A: Event-Icon anlegen (Meldung 0x57b2e0), Handle nach +0x54. Rückgabe: Handle.
// FUNCTION: STTA 0x4e82f0
int __cdecl c1m1a_init_event_icons_4e82f0(void* p) {
    bt_log(str(0x57b2e0));
    at(p, 0x54) = -1;
    const int* const e = reinterpret_cast<const int*>(foreach_result_488110(g_node_5d20fc, str(0x5690b8)) + 0x10);
    const int r = world_icon_add_4948e0(0, nullptr, nullptr, e, 0);
    at(p, 0x54) = r;
    return r;
}
RE_HOOK(0x4e82f0, c1m1a_init_event_icons_4e82f0, "56 68 e0 b2 57 00");

// Boot "retBoat": Bedingungen prüfen, Zustand 5 setzen, Instanz anlegen und Baumeintrag mit Bit 4 versehen.
// FUNCTION: STTA 0x4eaef0
void __cdecl ret_boat_start_4eaef0(int a, uint32_t* o) {
    uint8_t* const t = reinterpret_cast<uint8_t*>(input_dispatch(global_5b7ec4_get(), 0x11b, 0, 0));
    if (!t || (*o & 0x100000)) return;
    if (static_cast<uint32_t>(unit_count_flag_filter_497ba0(at(t, 8), 0x1004000, 0x10000000)) != 0) return;
    if (!(*o & 0x800)) {
        at(o, 0x124) = 0;
        *o |= 0x800;
        set_flag1000_4ea8e0(a, o, 0x57ba90);
    }
    if (!(at<float>(o, 0x124) > g_double_55c900)) return;
    if (at(o, 0x128) == 5) return;
    at<uint8_t*>(o, 0x10) = table_instance_new_1f_51ba50(at(o, 8), 0, 0);
    at(o, 0x128) = 5;
    at(o, 0x124) = 0;
    uint8_t* const e = tree_find_by_key_field_ec_54a410(global_5b7f14_get(), str(0x57bf04));
    if (e) at<uint32_t>(e, 0x20) |= 4;
}
RE_HOOK(0x4eaef0, ret_boat_start_4eaef0, "56 6a 00 6a 00 68 1b 01 00 00");

// Effekt-Nachricht 0x1c13 mit Position aus Tabelle 0x57ca80 (12 Byte je Eintrag) an das Objekt von global_5b7ee4.
// FUNCTION: STTA 0x4ed5b0
int __cdecl dispatch_effect_1c13_4ed5b0(int idx) {
    const int* const v = reinterpret_cast<const int*>(0x57ca80) + idx * 3;
    uint32_t buf[29] = {};
    buf[1] = static_cast<uint32_t>(v[0]);
    buf[2] = static_cast<uint32_t>(v[1]);
    buf[3] = static_cast<uint32_t>(v[2]);
    uint32_t par = static_cast<uint32_t>(crt_rand_54e0bf()) & 0x80000001u;
    if (static_cast<int32_t>(par) < 0) par = ((par - 1) | 0xfffffffeu) + 1;
    const float f = static_cast<float>(static_cast<int32_t>(par)) + g_float_55c340;
    buf[0] = 0x2e2;
    buf[7] = 0;
    buf[8] = 0;
    buf[9] = 0x3f800000;
    buf[10] = 0x3dcccccd;
    buf[11] = 0x40accccd;
    buf[12] = 0x3ecccccd;
    at<float>(buf, 13 * 4) = f;
    buf[14] = 0x3e99999a;
    buf[16] = static_cast<uint32_t>(table_5bb148_int(6));
    buf[17] = 0x10;
    buf[18] = 0x41400000;
    buf[19] = 0x40c00000;
    buf[23] = 0x3ecccccd;
    buf[25] = 0xc0800000;
    buf[26] = 0x40800000;
    buf[27] = 0x3fb33333;
    return input_dispatch(global_5b7ee4_get(), 0x1c13, reinterpret_cast<int>(buf), 0);
}
RE_HOOK(0x4ed5b0, dispatch_effect_1c13_4ed5b0, "83 ec 78 8b 44 24 7c 8d 04 40");

// C3M5: "Setting stampeding bug" (Meldung 0x579d00). Modus 1 bis 3 wählt per Zufall einen Eintrag der Tabelle (43fb10).
// FUNCTION: STTA 0x4e20a0
int __cdecl c3m5_stampeding_bug_setup_4e20a0(void* p, uint32_t mode) {
    if (mode < 1 || mode > 3) return 0;
    bt_log(str(0x579d00), at(p, 0x1c));
    input_dispatch(at(p, 0xcc), 0x326, 0x4e21a0, 0);
    input_dispatch(at(p, 0xcc), 0x327, 1, 0);
    input_dispatch(at(p, 0xcc), 0x328, 1, 0);
    at<uint32_t>(p, 0xbc) = 0x40a00000;
    input_dispatch(at(p, 0xc8), 0x20, 5, 0);
    int idx;
    if (mode == 1) {
        uint32_t v = static_cast<uint32_t>(crt_rand_54e0bf()) & 0x80000001u;
        if (static_cast<int32_t>(v) < 0) v = ((v - 1) | 0xfffffffeu) + 1;
        idx = static_cast<int>(v) + 7;
    } else if (mode == 2) {
        idx = crt_rand_54e0bf() % 3 + 4;
    } else {
        idx = crt_rand_54e0bf() % 3 + 1;
    }
    const int arr = field8_of_field2c_of_dispatch_43fb00();
    const int v = array30_get_43fb10(reinterpret_cast<int*>(arr), idx);
    return input_dispatch(at(p, 0xcc), 0x322, v, 0);
}
RE_HOOK(0x4e20a0, c3m5_stampeding_bug_setup_4e20a0, "57 8b 7c 24 0c 83 ff 01");

// Pulsierender (cos) oder zufälliger Wert aus Zeitzähler +0x220 (Rückstellung bei +0x21c == 0 nach g_float_55c358),
// begrenzt, mal Wert aus Objekt(+0x218)->+0xdc->+0x144, nach Objekt+0x134; Bit 0x2000000 in +0xc. FCOS als x87.
// FUNCTION: STTA 0x4e5470
__declspec(naked) void __cdecl pulse_field134_by_cos_4e5470(void* p) {
    __asm {
        push esi
        mov esi,dword ptr [esp + 0x8]
        mov eax,dword ptr [esi + 0x218]
        test eax,eax
        jz L_end
        mov eax,0x533f10
        call eax
        fadd dword ptr [esi + 0x220]
        fstp dword ptr [esp + 0x8]
        mov eax,dword ptr [esp + 0x8]
        mov dword ptr [esi + 0x220],eax
        mov eax,dword ptr [esi + 0x21c]
        test eax,eax
        jz L_timer
        mov eax,0x54e0bf
        call eax
        mov dword ptr [esp + 0x8],eax
        fild dword ptr [esp + 0x8]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c5b8]
        jmp L_clamp
    L_timer:
        fld dword ptr [esp + 0x8]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah,0x41
        jnz L_cos
        fld dword ptr [esp + 0x8]
        fsub dword ptr ds:[0x55c358]
        fstp dword ptr [esi + 0x220]
    L_cos:
        fld dword ptr [esi + 0x220]
        fmul dword ptr ds:[0x55c308]
        fmul dword ptr ds:[0x55c47c]
        fcos
        fadd dword ptr ds:[0x55c30c]
        fmul dword ptr ds:[0x55c320]
        fsubr dword ptr ds:[0x55c5b8]
    L_clamp:
        fcom dword ptr ds:[0x55c5b8]
        fnstsw ax
        test ah,0x41
        jnz L_lower
        fstp st(0)
        fld dword ptr ds:[0x55c5b8]
    L_lower:
        mov eax,dword ptr [esi + 0x21c]
        test eax,eax
        jz L_lower_timer
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah,0x1
        jz L_store
        fstp st(0)
        fld dword ptr ds:[0x55c324]
        jmp L_store
    L_lower_timer:
        fcom dword ptr ds:[0x55c418]
        fnstsw ax
        test ah,0x1
        jz L_store
        fstp st(0)
        fld dword ptr ds:[0x55c418]
    L_store:
        mov eax,dword ptr [esi + 0x218]
        mov ecx,dword ptr [eax + 0xdc]
        fmul dword ptr [ecx + 0x144]
        fstp dword ptr [eax + 0x134]
        mov esi,dword ptr [esi + 0x218]
        or dword ptr [esi + 0xc],0x2000000
    L_end:
        pop esi
        ret
    }
}
RE_HOOK(0x4e5470, pulse_field134_by_cos_4e5470, "56 8b 74 24 08 8b 86 18 02 00 00");

// ---- Paket w14_8: Missionsschritte aus 0x4e0000 bis 0x4effff ----
namespace {
auto* const strcpy_at_100_49b310 = re::orig<int __cdecl(void*, const char*)>(0x49b310);
auto* const fn_4f2740 =
    re::orig<uint8_t* __cdecl(int, int, int, const char*, const void*, const void*, uint8_t*, int, int, int)>(0x4f2740);
auto* const send_72b_4add70 = re::orig<int __cdecl(int, int)>(0x4add70);
auto* const locale_get_string = re::orig<int __cdecl(int)>(0x401730);
auto* const sound_entry_find_play_4b48b0 = re::orig<int __cdecl(int, int, int, const char*, int, int)>(0x4b48b0);
auto* const unit_slot_assign_4f1fa0 = re::orig<int __cdecl(int)>(0x4f1fa0);
auto* const file_load_dispatch_wrapper_545d20 = re::orig<int __cdecl(const char*, void*, int*, uint32_t)>(0x545d20);
auto* const dynamic_object_create_5400b0 = re::orig<uint8_t* __cdecl(void*, int, int, int, const void*, int)>(0x5400b0);
auto* const spw_find_trace_by_name_5401a0 = re::orig<int __cdecl(void*, const char*)>(0x5401a0);
auto* const event_insert_type_field_5421a0 =
    re::orig<int __cdecl(void*, uint32_t, int, uint32_t, const uint32_t*)>(0x5421a0);
auto* const sound_play_plain_volume_4f4c10 = re::orig<int __cdecl(int, const void*)>(0x4f4c10);
auto* const global_5b7ecc_get = re::orig<int __cdecl()>(0x4f0030);
auto* const global_5b7ef0_get = re::orig<int __cdecl()>(0x4eff90);
auto* const global_5b7f08_get = re::orig<int __cdecl()>(0x4f0050);
auto* const global_5b859c_addr = re::orig<uint8_t* __cdecl()>(0x4f1e20);
auto* const obj_5b7f08_set3058 = re::orig<void __cdecl(int)>(0x4ae180);
auto* const obj_5b7f08_set305c = re::orig<void __cdecl(int)>(0x4ae1a0);
auto* const obj_value64_if_flags_481240 = re::orig<int __cdecl(int*)>(0x481240);
auto* const obj_flag8_set_481270 = re::orig<int __cdecl(int)>(0x481270);
auto* const c3m4_consort_respawn_state_4dff80 = re::orig<int __cdecl(void*, int)>(0x4dff80);
auto* const c3m4_resend_consort_to_ramp_4df050 = re::orig<int __cdecl(void*)>(0x4df050);
auto* const c3m4_send_341_random_consort_4dfcd0 = re::orig<int __cdecl(void*)>(0x4dfcd0);
auto* const dispatch_133_497b60 = re::orig<int __cdecl(const char*, void*, const float*)>(0x497b60);
auto* const owner_flag28_set_send_733_4ae210 = re::orig<int __cdecl()>(0x4ae210);
auto* const set_input_locked_52cfe0 = re::orig<int __cdecl(int)>(0x52cfe0);
auto* const prog0_setup_48ec20 = re::orig<int __cdecl(int)>(0x48ec20);
auto* const camera_control_setup_4f18b0 =
    re::orig<int __cdecl(const void*, const void*, const void*, const void*, float)>(0x4f18b0);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);

int to_i32(const void* p) {
    return static_cast<int>(reinterpret_cast<uintptr_t>(p));
}
const void* addr_ptr(uint32_t a) {
    return reinterpret_cast<const void*>(a);
}
}  // namespace

int __cdecl fn_4e35f0(void* p, int a);            // Nachbau weiter unten (Paket w18_3)
int __cdecl fn_4e8920(int ctx, void* p);          // Nachbau weiter unten (Paket w15_7)
int __cdecl fn_4e7bd0(int ctx, void* p, int ev);  // Nachbau weiter unten (Paket w17_5)

// C3M5: erzeugt Colonel Cheng (Typ 0x6b), merkt das Objekt in +0x78 und dessen Id in +0x6c und setzt den Namen "Cheng".
// Rückgabe wie EAX: 0 oder das Ergebnis von strcpy_at_100_49b310.
// FUNCTION: STTA 0x4e22a0
int __cdecl c3m5_spawn_cheng_4e22a0(void* p) {
    uint8_t* const r11b = send_11b_49adc0();
    uint8_t* const obj = fn_4f2740(0x84, 0x6b, 8, str(0x577f50), addr_ptr(0x579310), addr_ptr(0x579320), r11b, 0, 1, 0);
    at<uint8_t*>(p, 0x78) = obj;
    if (!obj) return 0;
    const int id = at(obj, 0x40);
    at(p, 0x6c) = id;
    void* const unit = send_11a_49ad60(id);
    if (!unit) return 0;
    return strcpy_at_100_49b310(unit, str(0x577f48));
}
RE_HOOK(0x4e22a0, c3m5_spawn_cheng_4e22a0, "e8 1b 8b fb ff 6a 00 6a 01 6a 00");

// FUNCTION: STTA 0x4e16c0
int __cdecl c3m5_create_in_game_units_4e16c0(void* p) {
    bt_log(str(0x579a88));
    return c3m5_spawn_cheng_4e22a0(p);
}
RE_HOOK(0x4e16c0, c3m5_create_in_game_units_4e16c0, "68 88 9a 57 00 e8 36 07 05 00");

// C1M6: Zustand setzen (Tabelle 0x579e84 liefert +8), Bit 0x8000 in +0xc löschen. Bei den Zuständen 5, 6, 0xa, 0xd und
// 0x11 kommt zusätzlich ein Text aus locale 0x2b1. Rückgabe wie EAX.
// FUNCTION: STTA 0x4e3580
int __cdecl c1m6_change_state_4e3580(void* p, int state, int arg) {
    bt_log(str(0x57a040), state);
    at(p, 0) = state;
    at<uint32_t>(p, 0xc) &= 0xffff7fff;
    at(p, 8) = re::global<int>(0x579e84 + state * 4);
    const int r = fn_4e35f0(p, arg);
    const int s = at(p, 0);
    if (s == 5 || s == 6 || s == 0xa || s == 0xd || s == 0x11)
        return send_72b_4add70(locale_get_string_offset(0x2b1, s), 1);
    return r;
}
RE_HOOK(0x4e3580, c1m6_change_state_4e3580, "56 57 8b 7c 24 10 57 68 40 a0 57 00");

// FUNCTION: STTA 0x4e3560
int __cdecl c1m6_change_state_1_4e3560(void* p, int arg) {
    at(p, 0xc) = 0;
    return c1m6_change_state_4e3580(p, 1, arg);
}
RE_HOOK(0x4e3560, c1m6_change_state_1_4e3560, "8b 4c 24 08 8b 44 24 04 51 6a 01 50");

// FUNCTION: STTA 0x4e8d50
int __cdecl reset_field74_after_4e8920_4e8d50(int ctx, void* p) {
    const int r = fn_4e8920(ctx, p);
    at(p, 0x74) = 0;
    return r;
}
RE_HOOK(0x4e8d50, reset_field74_after_4e8920_4e8d50, "8b 44 24 04 56 8b 74 24 0c 56 50");

// C1M1A: Käfig-Objekt ("c1m1_bugcage.pow") anlegen, in +0x78 merken, zwei Teile in +0x7c und +0x80 suchen, Ereignis und
// Felder setzen. Rückgabe wie EAX: 0 oder das Ergebnis von spw_field_set_float_scaled_5402d0.
// FUNCTION: STTA 0x4e84e0
int __cdecl c1m1a_create_bugcage_4e84e0(void* p) {
    uint32_t s[8] = {re::global<uint32_t>(0x57a870),
                     re::global<uint32_t>(0x57a874),
                     re::global<uint32_t>(0x57a878),
                     0,
                     0,
                     0,
                     0x3f800000,
                     0x3f800000};
    int handle = 0;
    file_load_dispatch_wrapper_545d20(str(0x57b354), display_get(), &handle, 0x3f800000);
    uint8_t* const obj = dynamic_object_create_5400b0(global_5b7f14_get(), handle, 0, 0, s, 0);
    at<uint8_t*>(p, 0x78) = obj;
    if (!obj) return 0;
    at<uint32_t>(obj, 0xc) &= 0xffffffbf;
    for (int i = 0; i < 2; ++i)
        at(p, 0x7c + i * 4) =
            spw_find_trace_by_name_5401a0(at<void*>(p, 0x78), re::global<const char*>(0x57a9b0 + i * 4));
    const uint32_t ctx[2] = {reinterpret_cast<uint32_t>(p), 0};
    event_insert_type_field_5421a0(at<void*>(p, 0x78), 0, at(p, 0x7c), 0x4e8670, ctx);
    spw_entries_set_fields_flags_5405b0(at<uint8_t*>(p, 0x78), at(p, 0x7c), 0xffffffff, 0x53f5d0, 0, 1, 0);
    return spw_field_set_float_scaled_5402d0(at<uint8_t*>(p, 0x78), at<uint32_t>(p, 0x7c), 0.0f);
}
RE_HOOK(0x4e84e0, c1m1a_create_bugcage_4e84e0, "83 ec 2c a1 70 a8 57 00");

// FUNCTION: STTA 0x4e8190
int __cdecl c1m1a_create_in_game_units_4e8190(void* p) {
    bt_log(str(0x57b214));
    c1m1a_create_bugcage_4e84e0(p);
    return c1m1a_respawn_worker_bug_4e8c30(p);
}
RE_HOOK(0x4e8190, c1m1a_create_in_game_units_4e8190, "56 68 14 b2 57 00 e8 65 9c 04 00");

// FUNCTION: STTA 0x4e2220
int __cdecl c3m5_start_homing_beacon_4e2220(int a, int b) {
    bt_log(str(0x579d38));
    return sound_entry_find_play_4b48b0(a, b, 0x31f, str(0x56ef7c), 0, 0);
}
RE_HOOK(0x4e2220, c3m5_start_homing_beacon_4e2220, "68 38 9d 57 00 e8 d6 fb 04 00");

// Setzt Bits 0xc00000 in +0x18 des Objekts zu +0x6c, schickt ihm Nachricht 0x225 und ruft mit +0x78
// unit_slot_assign_4f1fa0.
// FUNCTION: STTA 0x4e2250
int __cdecl c3m5_cheng_send_225_4e2250(void* p) {
    void* const u = send_11a_49ad60(at(p, 0x6c));
    if (!u) return 0;
    at<uint32_t>(u, 0x18) |= 0xc00000;
    input_dispatch(at(u, 0xcc), 0x225, 0, 0);
    const int h = at(p, 0x78);
    if (!h) return 0;
    return unit_slot_assign_4f1fa0(h);
}
RE_HOOK(0x4e2250, c3m5_cheng_send_225_4e2250, "56 8b 74 24 08 8b 46 6c 50");

// FUNCTION: STTA 0x4e1220
int __cdecl c3m5_begin_mission_4e1220(int ctx, void* p) {
    bt_log(str(0x5798a8));
    input_dispatch(ctx, 0x915, 0x5792f0, 0x579300);
    at<uint8_t*>(p, 0x14) = table_instance_new_1f_51ba50(at(p, 8), 0, 0);
    const int r = send_72b_4add70(locale_get_string_offset(0x360, 0), 0);
    at(p, 0x54) = 1;
    return r;
}
RE_HOOK(0x4e1220, c3m5_begin_mission_4e1220, "56 68 a8 98 57 00 e8 d5 0b 05 00");

// C1M1A: Rechtsklick-Ereignis. Der Wert aus obj_value64_if_flags_481240 gilt als float (Hold). Rückgabe wie EAX.
// FUNCTION: STTA 0x4e8480
int __cdecl c1m1a_get_rmb_event_4e8480(int ctx, uint32_t* p) {
    int hold_bits = 0;
    const int rc = obj_value64_if_flags_481240(&hold_bits);
    if (rc != 1) return rc;
    float hold;
    std::memcpy(&hold, &hold_bits, sizeof hold);
    const int logged = bt_log(str(0x57b330), static_cast<double>(hold));
    if (p[0] & 1) return logged;
    fn_4e7bd0(ctx, p, 0x200);
    p[0] &= 0xffff7fff;
    return obj_flag8_set_481270(0);
}
RE_HOOK(0x4e8480, c1m1a_get_rmb_event_4e8480, "51 8d 44 24 00 56 50");

// FUNCTION: STTA 0x4ebe00
int __cdecl c1m1d_begin_mission_4ebe00(int ctx, void* p) {
    (void)ctx;
    bt_log(str(0x57c75c));
    c1m1d_deploy_squads_4ec690();
    collect_state_aa_ad_units_4ec460(p);
    c1m1d_enable_major_reid_4ecb20(p);
    owner_flag28_set_send_733_4ae210();
    set_input_locked_52cfe0(1);
    camera_control_setup_4f18b0(addr_ptr(0x57c0f8), addr_ptr(0x57c108), addr_ptr(0x57c0f8), addr_ptr(0x57c108), 1.0f);
    at(p, 0x44) = 1;
    return send_72b_4add70(locale_get_string_offset(0x283, 1), 1);
}
RE_HOOK(0x4ebe00, c1m1d_begin_mission_4ebe00, "56 68 5c c7 57 00 e8 f5 5f 04 00");

// C1M1A "Player stopped": +0x40/+0x44 löschen, Bits in +0 löschen, je nach Zähler +0x70 (0, 1, 2) Maske 0x10, 0x20,
// 0x80 an fn_4e7bd0 und danach das nächste Ziel. Bei Zähler >= 3 ist EAX im Original Zähler - 2.
// FUNCTION: STTA 0x4e83f0
int __cdecl c1m1a_player_stopped_4e83f0(int ctx, void* p) {
    bt_log(str(0x57b318));
    at(p, 0x40) = 0;
    at(p, 0x44) = 0;
    at<uint32_t>(p, 0) &= 0xaffeffff;
    const int n = at(p, 0x70);
    at(p, 0x70) = n + 1;
    int mask;
    if (n == 0)
        mask = 0x10;
    else if (n == 1)
        mask = 0x20;
    else if (n == 2)
        mask = 0x80;
    else
        return n - 2;
    fn_4e7bd0(ctx, p, mask);
    return c1m1a_next_objective_4e8710(p);
}
RE_HOOK(0x4e83f0, c1m1a_player_stopped_4e83f0, "56 68 18 b3 57 00 e8 05 9a 04 00");

// C1M1A "Player failed in objective": Maske 0x800, 0x1000, 0x2000 je nach Zähler +0x74, Zähler erhöhen, bei < 2 Ziel
// auf 0xb (altes Ziel nach +0x50), sonst auf 10. Rückgabe wie EAX.
// FUNCTION: STTA 0x4e8680
int __cdecl c1m1a_player_failed_objective_4e8680(int ctx, void* p) {
    bt_log(str(0x57b3a4), at(p, 0x48), locale_get_string_offset(0x261, at(p, 0x48)));
    int mask = 0;
    switch (at<uint32_t>(p, 0x74)) {
        case 0:
            mask = 0x800;
            break;
        case 1:
            mask = 0x1000;
            break;
        case 2:
            mask = 0x2000;
            break;
        default:
            break;
    }
    if (mask) fn_4e7bd0(ctx, p, mask);
    const uint32_t n = at<uint32_t>(p, 0x74);
    at<uint32_t>(p, 0x74) = n + 1;
    if (n >= 2) {
        at(p, 0x48) = 10;
        return static_cast<int>(n);
    }
    const int goal = at(p, 0x48);
    at(p, 0x48) = 0xb;
    at(p, 0x50) = goal;
    return goal;
}
RE_HOOK(0x4e8680, c1m1a_player_failed_objective_4e8680, "56 8b 74 24 0c 8b 46 48 50");

// FUNCTION: STTA 0x4e9760
int __cdecl c1m1b_launch_v_start_4e9760(int ctx, void* p) {
    const float dir[3] = {1.0f, 0.0f, 0.0f};
    dispatch_133_497b60(str(0x57513c), &at(p, 0x94), dir);
    owner_flag28_set_send_733_4ae210();
    at(p, 0xc4) = 1;
    send_72b_4add70(locale_get_string(0x273), 1);
    prog0_setup_48ec20(global_5b7ec4_get());
    for (int i = 0; i < 12; ++i) {
        at(p, 0x34 + i * 4) = 0;
        at(p, 4 + i * 4) = 0;
        at(p, 0x64 + i * 4) = 0;
    }
    at(p, 0) = 0;
    set_input_locked_52cfe0(1);
    return input_dispatch(ctx, 0x93b, 0, 0);
}
RE_HOOK(0x4e9760, c1m1b_launch_v_start_4e9760, "83 ec 0c 56 8b 74 24 18 8d 44 24 04");

// Zwei Nachrichten: 0x637 mit einer Nutzlast aus Position (global_5b7f18 + 0x18) und fünf Werten, danach 0x161d mit
// fünf Werten. Der Stapelrahmen des Originals ist ein Block aus 14 Dwords (Wörter 1 und 5 bleiben dort unbelegt, hier
// 0).
// FUNCTION: STTA 0x4e6a10
int __cdecl dispatch_637_161d_at_5b7f18_4e6a10() {
    uint32_t f[14] = {};
    f[9] = 0x40000000;
    f[10] = 0x40a00000;
    f[11] = 1;
    f[12] = 0x447a0000;
    f[13] = 0x32;
    std::memcpy(&f[6], global_5b7f18_get() + 0x18, 12);
    input_dispatch(global_5b7ecc_get(), 0x637, to_i32(&f[6]), 0);
    sound_play_plain_volume_4f4c10(0x2b5, global_5b7f18_get() + 0x18);
    f[0] = 0;
    f[2] = 0x3f400000;
    f[3] = 0x3fc00000;
    f[4] = 0x40400000;
    return input_dispatch(global_5b7ef0_get(), 0x161d, to_i32(&f[0]), 0);
}
RE_HOOK(0x4e6a10, dispatch_637_161d_at_5b7f18_4e6a10, "83 ec 38 c7 44 24 2c 01 00 00 00");

// Wie 0x4e6a10, mit Log vorweg und dem Ergebnis von sound_play_plain_volume_4f4c10 in +0x68 des Objekts.
// FUNCTION: STTA 0x4e1cb0
int __cdecl c3m5_start_nova_strike_4e1cb0(void* p) {
    bt_log(str(0x579bf0));
    uint32_t f[14] = {};
    f[9] = 0x40000000;
    f[10] = 0x40a00000;
    f[11] = 1;
    f[12] = 0x447a0000;
    f[13] = 0x32;
    std::memcpy(&f[6], global_5b7f18_get() + 0x18, 12);
    input_dispatch(global_5b7ecc_get(), 0x637, to_i32(&f[6]), 0);
    at(p, 0x68) = sound_play_plain_volume_4f4c10(0x2b5, global_5b7f18_get() + 0x18);
    f[0] = 0;
    f[2] = 0x3f400000;
    f[3] = 0x3fc00000;
    f[4] = 0x40400000;
    return input_dispatch(global_5b7ef0_get(), 0x161d, to_i32(&f[0]), 0);
}
RE_HOOK(0x4e1cb0, c3m5_start_nova_strike_4e1cb0, "83 ec 38 68 f0 9b 57 00");

// C3M4: Colonel Cheng wiederbeleben (Nachricht 0x21c), Consorts nachsetzen und Zustandsfelder zurückkopieren.
// Rückgabe wie EAX: +0x7c.
// FUNCTION: STTA 0x4e0060
int __cdecl c3m4_respawn_step_4e0060(int ctx, void* p) {
    (void)ctx;
    if (void* const u = send_11a_49ad60(at(p, 0x140))) {
        if (input_dispatch(at(u, 0xcc), 0x21c, 0, 0) == 1) {
            bt_log(str(0x579140), at(u, 0x10));
            unit_send_263_clear_flags_4f3a40(at(p, 0x140));
        }
    }
    if (at(p, 0x1b8) == 0) {
        const uint32_t fl = at<uint32_t>(p, 0);
        if (!(fl & 0x800)) {
            for (int i = 0; i < 6; ++i) c3m4_send_341_random_consort_4dfcd0(p);
        } else if (fl & 0x80000) {
            c3m4_respawn_victorious_consort_4e0140(p, &at<uint32_t>(p, 0x1e8), &at<uint32_t>(p, 0x1f4));
        }
    }
    if (at<uint32_t>(p, 0) & 0x2000) {
        c3m4_consort_respawn_state_4dff80(p, 1);
        if (!(at<uint32_t>(p, 0) & 0x4000)) c3m4_resend_consort_to_ramp_4df050(p);
    }
    at<uint32_t>(p, 0) &= 0xfff7ffff;
    at(p, 0x84) = at(p, 0x88);
    at(p, 0x60) = at(p, 0x7c);
    return at(p, 0x7c);
}
RE_HOOK(0x4e0060, c3m4_respawn_step_4e0060, "56 8b 74 24 0c 57 8b 86 40 01 00 00");

// C3M6: Kuppel ("c3m6shield.pow") anlegen, in +0x218 merken, Flags setzen und in +0x224 ein Objekt (Typ 0xd0) anlegen.
// Rückgabe wie EAX: 0 oder das Ergebnis von sound_play_plain_volume_4f4c10.
// FUNCTION: STTA 0x4e5370
int __cdecl c3m6_create_dome_4e5370(void* p) {
    uint32_t s[8] = {re::global<uint32_t>(0x57a060),
                     re::global<uint32_t>(0x57a064),
                     re::global<uint32_t>(0x57a068),
                     0,
                     0,
                     0,
                     0x3f800000,
                     0x3f800000};
    char name[80];
    crt_sprintf(name, str(0x570f18), str(0x57a470));
    bt_log(str(0x57a458), name);
    int handle = 0;
    file_load_dispatch_wrapper_545d20(str(0x57a43c), display_get(), &handle, 0x3f81eb85);
    uint8_t* const obj = dynamic_object_create_5400b0(global_5b7f14_get(), handle, 0, 0, s, 0);
    if (!obj) return 0;
    at<uint8_t*>(p, 0x218) = obj;
    at<uint32_t>(obj, 0xc) &= 0xffffffbf;
    at(at<uint8_t*>(p, 0x218), 0x134) = 0;
    at<uint32_t>(at<uint8_t*>(p, 0x218), 0xc) |= 0xa000008;
    const int r = sound_play_plain_volume_4f4c10(0xd0, s);
    at(p, 0x224) = r;
    return r;
}
RE_HOOK(0x4e5370, c3m6_create_dome_4e5370, "83 ec 74 a1 60 a0 57 00");

// FUNCTION: STTA 0x4e7ab0
int __cdecl c1m1a_begin_mission_4e7ab0(int ctx, void* p) {
    bt_log(str(0x57af70));
    uint8_t* const r = foreach_result_488110(g_node_5d20fc, str(0x5690b8));
    input_dispatch(ctx, 0x915, to_i32(r + 0x10), 0);
    const int id = input_dispatch(global_5b7f08_get(), 0x71d, 0, 0);
    at(p, 0x68) = id;
    if (void* const u = send_11a_49ad60(id)) input_dispatch(at(u, 0xcc), 0x423, 1, 0);
    c1m1a_enable_major_reid_4e87f0(p);
    foreach_others_cb4e8850_0_4e88b0();
    foreach_others_cb4e8850_4e8870(re::global<const char*>(0x57a910), 0);
    foreach_others_cb4e8850_4e8870(re::global<const char*>(0x57a914), 0);
    foreach_others_cb4e8850_4e8870(re::global<const char*>(0x57a918), 0);
    obj_5b7f08_set3058(0x4e8360);
    obj_5b7f08_set305c(0x4e8380);
    uint8_t* const g = global_5b859c_addr();
    at(g, 0x68) = 2;
    at(g, 0) = 0xc0;
    camera_control_setup_4f18b0(addr_ptr(0x57a938), addr_ptr(0x57a980), addr_ptr(0x57a944), addr_ptr(0x57a990), 10.0f);
    at(p, 0x48) = 1;
    return send_72b_4add70(locale_get_string_offset(0x261, 1), 1);
}
RE_HOOK(0x4e7ab0, c1m1a_begin_mission_4e7ab0, "56 68 70 af 57 00 e8 45 a3 04 00");

// ---- Paket w15_7: Missionsschritte und Objekte aus 0x4e0000 bis 0x4effff ----
namespace {
auto* const trace_point_move_4a0350 =
    re::orig<int __cdecl(void*, int, const float*, int, const float*, float*)>(0x4a0350);
auto* const message_deliver = re::orig<int __cdecl(int, int, int, int, int)>(0x537db0);
auto* const quat_from_vectors_fallback_53c220 =
    re::orig<void __cdecl(const float*, const float*, const float*, float*)>(0x53c220);
auto* const quat_to_matrix4_53cb90 = re::orig<void __cdecl(float*, const float*)>(0x53cb90);
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
auto* const obj_nearest_by_name1c_54aa40 = re::orig<int __cdecl(void*, const char*, const float*, void*)>(0x54aa40);
auto* const grid_tri_height_544540 = re::orig<int __cdecl(void*, float*)>(0x544540);
auto* const ray_sphere_tree_trace_549420 =
    re::orig<int __cdecl(void*, const float*, const float*, float, float*, float*)>(0x549420);
auto* const list_take_first_14_497330 = re::orig<void* __cdecl(void*)>(0x497330);
auto* const list_push_back = re::orig<void __cdecl(void*, void*)>(0x53c0e0);
auto* const entity_position_dir_set_497c80 = re::orig<void __cdecl(int, void*, const void*, const void*)>(0x497c80);
auto* const global_5b7e84_get = re::orig<int __cdecl()>(0x4f3a30);

const float& g_float_55c310 = re::global<const float>(0x55c310);
const float& g_float_55c344 = re::global<const float>(0x55c344);
const float& g_float_55c380 = re::global<const float>(0x55c380);
const float& g_float_55c3ec = re::global<const float>(0x55c3ec);
const float& g_float_55c4b0 = re::global<const float>(0x55c4b0);
const float& g_float_55c51c = re::global<const float>(0x55c51c);
const float& g_float_55c550 = re::global<const float>(0x55c550);
const float& g_float_55c8dc = re::global<const float>(0x55c8dc);
const float& g_float_55c8e0 = re::global<const float>(0x55c8e0);

int w157_fbits(float f) {
    int i;
    memcpy(&i, &f, 4);
    return i;
}
float w157_bitsf(int i) {
    float f;
    memcpy(&f, &i, 4);
    return f;
}
}  // namespace

int __cdecl fn_4e1280(int ctx, void* p, int ev);  // Nachbau weiter unten (Paket w17_5)

// C3M5 je Bild nach Zustand +0x54 (Sprungtabelle 0x4e1210, 0..3): Ereignisbits in +0 über 0x4e1280 setzen, wenn die
// Zeit +0x48 Schwellen überschreitet oder Bedingungen erfüllt sind. Rückgabe wie EAX nur auf Pfaden mit Aufruf belegt.
// FUNCTION: STTA 0x4e0ff0
int __cdecl c3m5_update_4e0ff0(int a, void* p) {
    const uint32_t& f = at<uint32_t>(p, 0);
    const uint32_t state = at<uint32_t>(p, 0x54);
    int r = 0;
    switch (state) {
        case 0:
            return c3m5_begin_mission_4e1220(a, p);
        case 1:
            if (!(f & 0x20) && (f & 0x10) &&
                (at<float>(p, 0x48) > g_float_55c8e0 || c3m5_cheng_perceives_stampeding_4e1ef0(p) == 1))
                r = fn_4e1280(a, p, 0x20);
            if (!(f & 0x80) && (f & 0x20) && at<float>(p, 0x48) > g_float_55c51c) r = fn_4e1280(a, p, 0x80);
            if (!(f & 0x100) && (f & 0x80) && at<float>(p, 0x48) > g_float_55c550) r = fn_4e1280(a, p, 0x100);
            if (!(f & 0x200) && (f & 0x100) && at<float>(p, 0x48) > g_float_55c310) r = fn_4e1280(a, p, 0x200);
            if (!(f & 0x400) && (f & 0x200) && at<float>(p, 0x48) > g_float_55c344) r = fn_4e1280(a, p, 0x400);
            if (!(f & 0x4000) && (f & 0x2000) && units_6c_70_close_4e1ea0(p) == 1) r = fn_4e1280(a, p, 0x4000);
            if (!(f & 0x40000) && (f & 0x4000) && at<float>(p, 0x48) > g_float_55c8dc) r = fn_4e1280(a, p, 0x40000);
            if (!(f & 0x80000) && (f & 0x8000) && at<float>(p, 0x48) > g_float_55c344) return fn_4e1280(a, p, 0x80000);
            return r;
        case 2:
            at(p, 0x54) = 3;
            return 2;
        case 3:
            if (!(f & 0x800000) && (f & 0x400000)) {
                const uint8_t* const u = send_11b_49adc0();
                if (u &&
                    unit_count_flag_filter_497ba0(*reinterpret_cast<const int*>(u + 8), 0x1004000, 0x10000000) == 0)
                    r = fn_4e1280(a, p, 0x800000);
            }
            if (!(f & 0x1000000) && (f & 0x800000) && at<float>(p, 0x48) > g_float_55c380)
                r = fn_4e1280(a, p, 0x1000000);
            return r;
        default:
            return static_cast<int>(state);
    }
}
RE_HOOK(0x4e0ff0, c3m5_update_4e0ff0, "56 8b 74 24 0c 57 8b 46 54");

// Pfadobjekt key (Nachricht 0x12f) nach Richtung dir drehen (Quaternion, Matrix), Objekt +0x1e8 auf pos setzen und
// die Einheiten +0x1ec.. auf die gedrehten Pfadpunkte (je 0x20 Byte, höchstens 11) schicken (Nachricht 0x266),
// Bodenhöhe über 0x4a0350. Rückgabe 1.
// FUNCTION: STTA 0x4e4fe0
int __cdecl units_follow_path_points_4e4fe0(void* p, int, int key, const int* pos, const float* dir) {
    uint8_t* const path = reinterpret_cast<uint8_t*>(input_dispatch(global_5b7ec4_get(), 0x12f, key, 0));
    if (!path) return 1;
    const float fallback[3] = {0.0f, 0.0f, 1.0f};
    float q[4];
    float m[16];
    quat_from_vectors_fallback_53c220(at<float*>(path, 0x48), dir, fallback, q);
    quat_to_matrix4_53cb90(m, q);
    uint8_t* o = at<uint8_t*>(p, 0x1e8);
    at(o, 0x20) = pos[0];
    at(o, 0x24) = pos[1];
    at(o, 0x28) = pos[2];
    int i = 1;
    for (int off = 0x20; off < 0x180; off += 0x20, ++i) {
        if (i == at(path, 0x68)) return 1;
        float a[3];
        float b[3];
        float c[3];
        matrix_transform_vec3_53c7d0(m, reinterpret_cast<const float*>(at<uint8_t*>(path, 0x48) + off), a);
        matrix_transform_vec3_53c7d0(m, reinterpret_cast<const float*>(at<uint8_t*>(path, 0x48) + off + 0xc), b);
        o = at<uint8_t*>(p, 0x1e8);
        const int r = input_dispatch(at(o, 0xc8), 0x21, 0, 0);
        void* const world = global_5b7f14_get();
        if (trace_point_move_4a0350(world, r, reinterpret_cast<const float*>(o + 0x20), at(at<uint8_t*>(o, 0xc4), 0x10),
                                    b, c) == 0) {
            o = at<uint8_t*>(p, 0x1e8);
            c[0] = b[0] + at<float>(o, 0x20);
            c[1] = b[1] + at<float>(o, 0x24);
            c[2] = b[2] + at<float>(o, 0x28);
        }
        uint8_t* const unit = at<uint8_t*>(p, 0x1ec + (i - 1) * 4);
        message_deliver(at(unit, 0xcc), 0, 0x266, to_i32(c), 0);
    }
    return 1;
}
RE_HOOK(0x4e4fe0, units_follow_path_points_4e4fe0, "8b 44 24 0c 81 ec 84 00 00 00");

// Teleporter-Effekt: nächstes "Teleport Gate" zur "RZone" suchen (+0x1f8), "Export/Pows/teleportereffect.pow"
// laden (+0x1ec) und als dynamisches Objekt (+0x1e8) auf Bodenhöhe am Tor anlegen (Strahl nach unten, 1000).
// Rückgabe wie EAX (Ergebnis von 0x5402d0).
// FUNCTION: STTA 0x4e64d0
int __cdecl create_teleporter_effect_4e64d0(void* p) {
    // Stack-Anordnung wie im Original (esp+0x0 bis esp+0x44).
    struct {
        float a[3];
        float d[3];
        float hit[3];
        int b[8];
    } s = {};  // a bleibt im Original ohne RZone ungesetzt
    if (const uint8_t* const zone = foreach_result_488110(g_node_5d20fc, str(0x56ddcc))) memcpy(s.a, zone + 0x10, 12);
    obj_nearest_by_name1c_54aa40(global_5b7f14_get(), str(0x57a6d0), s.a, static_cast<uint8_t*>(p) + 0x1f8);
    file_load_dispatch_wrapper_545d20(str(0x565d30), display_get(), &at(p, 0x1ec), 0x3f800000);
    uint8_t* const gate = at<uint8_t*>(p, 0x1f8);
    s.b[0] = at(at<uint8_t*>(gate, 8), 0x5c);
    s.b[1] = at(at<uint8_t*>(gate, 8), 0x60);
    s.b[2] = at(at<uint8_t*>(gate, 8), 0x64);
    grid_tri_height_544540(global_5b7f14_get(), reinterpret_cast<float*>(s.b));
    memcpy(&s.a[0], &s.b[0], 4);
    memcpy(&s.a[1], &s.b[1], 4);
    s.a[2] = w157_bitsf(s.b[2]) + g_float_55c4b0;
    s.d[0] = 0.0f;
    s.d[1] = 0.0f;
    s.d[2] = -1.0f;
    float nearest = 1000000.0f;  // 0x49742400, im Original im Argumentplatz von p
    if (ray_sphere_tree_trace_549420(global_5b7f14_get(), s.a, s.d, 1000.0f, s.hit, &nearest) &&
        s.hit[2] > w157_bitsf(s.b[2]))
        s.b[2] = w157_fbits(s.hit[2]);
    s.b[3] = 0;
    s.b[4] = 0;
    s.b[5] = 0;
    s.b[6] = 0x3f800000;
    s.b[7] = 0x3f800000;
    uint8_t* const obj = dynamic_object_create_5400b0(global_5b7f14_get(), at(p, 0x1ec), 0, 0, s.b, 0);
    at<uint8_t*>(p, 0x1e8) = obj;
    if (!obj) bt_log(str(0x565cf0));
    if (void* const e = list_take_first_14_497330(send_122_49ab00())) {
        at(e, 8) = at(p, 0x1e8);
        list_push_back(static_cast<uint8_t*>(p) + 0x1f0, e);
    }
    at<uint32_t>(at<uint8_t*>(p, 0x1e8), 0xc) |= 0x200;
    at<uint32_t>(at<uint8_t*>(p, 0x1e8), 0xc) |= 0x40;
    spw_entries_set_fields_flags_5405b0(at<uint8_t*>(p, 0x1e8), 0, 0xffffffff, 0x53f5d0, 0, 9, 0);
    return spw_field_set_float_scaled_5402d0(at<uint8_t*>(p, 0x1e8), 0, 0.0f);
}
RE_HOOK(0x4e64d0, create_teleporter_effect_4e64d0, "a1 fc 20 5d 00 83 ec 44");

// C3M7: "Export/Pows/queen.pow" laden (+0x1ec), Königin als dynamisches Objekt (+0x230) an +0x210 anlegen, die drei
// Spuren aus 0x57a4c8 ("Breathe", "wakeup", ...) nach +0x234 holen und mit Rückruf 0x4e6740 verknüpfen.
// Rückgabe wie EAX (Ergebnis von 0x5405b0).
// FUNCTION: STTA 0x4e6790
int __cdecl c3m7_create_queen_4e6790(void* p) {
    file_load_dispatch_wrapper_545d20(str(0x57a710), display_get(), &at(p, 0x1ec), 0x3f800000);
    at(p, 0x204) = at(p, 0x210);
    at(p, 0x208) = at(p, 0x214);
    at(p, 0x20c) = at(p, 0x218);
    struct {
        int ctx[2];
        int place[8];
    } s;  // Stack-Anordnung wie im Original (esp+0x10 bis esp+0x38)
    memcpy(s.place, static_cast<uint8_t*>(p) + 0x210, sizeof s.place);
    s.place[7] = 0x3f800000;
    uint8_t* const obj = dynamic_object_create_5400b0(global_5b7f14_get(), at(p, 0x1ec), 0, 0, s.place, 0);
    at<uint8_t*>(p, 0x230) = obj;
    if (!obj) bt_log(str(0x57a6e0));
    if (void* const e = list_take_first_14_497330(send_122_49ab00())) {
        at(e, 8) = at(p, 0x230);
        list_push_back(static_cast<uint8_t*>(p) + 0x1f0, e);
    }
    at<uint32_t>(at<uint8_t*>(p, 0x230), 0xc) &= 0xfffffdff;
    at<uint32_t>(at<uint8_t*>(p, 0x230), 0xc) &= 0xffffffbf;
    for (int i = 0; i < 3; ++i)
        at(p, 0x234 + i * 4) =
            spw_find_trace_by_name_5401a0(at<void*>(p, 0x230), re::global<const char*>(0x57a4c8 + i * 4));
    s.ctx[0] = to_i32(p);
    for (int i = 0; i < 3; ++i) {
        s.ctx[1] = i;
        event_insert_type_field_5421a0(at<void*>(p, 0x230), 0, at(p, 0x234 + i * 4), 0x4e6740,
                                       reinterpret_cast<const uint32_t*>(s.ctx));
    }
    spw_field_set_float_scaled_5402d0(at<uint8_t*>(p, 0x230), at<uint32_t>(p, 0x234), 0.0f);
    return spw_entries_set_fields_flags_5405b0(at<uint8_t*>(p, 0x230), at(p, 0x234), 0xffffffff, 0x53f5d0, 0, 9,
                                               0x3f800000);
}
RE_HOOK(0x4e6790, c3m7_create_queen_4e6790, "83 ec 28 53 8b 5c 24 30");

// C1M1A letztes Ziel +0x50 neu starten (Sprungtabelle 0x4e8a78, Ziele 3 bis 8 paarweise): Figur +0x68 an Start und
// Richtung setzen, Kamerapunkt, Wand schließen, Bits in +0 löschen, +0x70 und +0x48 setzen. Rückgabe wie EAX
// (Ergebnis von 0x4add70).
// FUNCTION: STTA 0x4e8920
int __cdecl fn_4e8920(int, void* p) {
    auto* const set_vec3 = reinterpret_cast<void(__cdecl*)(void*, int)>(&dispatch_629_set_vec3_4e2440);
    bt_log(str(0x57b42c), at(p, 0x50), locale_get_string_offset(0x261, at(p, 0x50)));
    void* const fig = send_11a_49ad60(at(p, 0x68));
    switch (at<uint32_t>(p, 0x50)) {
        case 3:
        case 4:
            entity_position_dir_set_497c80(global_5b7ec4_get(), fig, addr_ptr(0x57a8ac), addr_ptr(0x57a8dc));
            set_vec3(nullptr, re::global<int>(0x57a904));
            foreach_others_cb4e8850_4e8870(re::global<const char*>(0x57a910), 0);
            at<uint32_t>(p, 0) &= 0xafddffff;
            at(p, 0x70) = 0;
            at(p, 0x48) = 0xc;
            break;
        case 5:
        case 6:
            entity_position_dir_set_497c80(global_5b7ec4_get(), fig, addr_ptr(0x57a8b8), addr_ptr(0x57a8e8));
            set_vec3(nullptr, re::global<int>(0x57a908));
            foreach_others_cb4e8850_4e8870(re::global<const char*>(0x57a914), 0);
            at<uint32_t>(p, 0) &= 0xa7bbffff;
            at(p, 0x70) = 1;
            at(p, 0x48) = 0xd;
            break;
        case 7:
        case 8:
            entity_position_dir_set_497c80(global_5b7ec4_get(), fig, addr_ptr(0x57a8c4), addr_ptr(0x57a8f4));
            set_vec3(nullptr, re::global<int>(0x57a90c));
            foreach_others_cb4e8850_4e8870(re::global<const char*>(0x57a918), 0);
            at<uint32_t>(p, 0) &= 0xa76fffff;
            c1m1a_close_bug_cage_4e8a90(p);
            c1m1a_respawn_worker_bug_4e8c30(p);
            at(p, 0x70) = 2;
            at(p, 0x48) = 0xe;
            break;
        default:
            break;
    }
    return send_72b_4add70(locale_get_string_offset(0x261, 1), 1);
}
RE_HOOK(0x4e8920, fn_4e8920, "56 8b 74 24 0c 8b 46 50 50");

// Missionsablauf nach Zustand +0x128 (Sprungtabelle 0x4ea7b8, 0..5; 2 und 3 ohne Wirkung): Start schickt die 21
// Einheiten aus field94+0x1f4 an ihre Punkte (+0x44, je 12 Byte, Nachrichten 0x24b und 0x423) und setzt die
// Kamera, danach Zeitschwellen über +0x124. Rückgabe wie EAX nur auf Pfaden mit Aufruf belegt.
// FUNCTION: STTA 0x4ea5d0
int __cdecl mission_update_4ea5d0(int a, void* p) {
    const uint32_t state = at<uint32_t>(p, 0x128);
    switch (state) {
        case 0: {
            struct {
                int v1[3];
                int v2[3];
            } s;  // Stack-Anordnung wie im Original (esp+0x10 bis esp+0x24)
            s.v2[0] = 0x3f800000;
            s.v2[1] = 0;
            s.v2[2] = 0;
            at(p, 0x11c) = 0;
            int* const units = reinterpret_cast<int*>(global_5b7e90_field_94_4f0290() + 0x1f4);
            for (int k = 0; k < 0x15; ++k) {
                if (!units[k]) continue;
                void* const u = send_11a_49ad60(at(reinterpret_cast<void*>(static_cast<uintptr_t>(units[k])), 0x40));
                const int i = at(p, 0x11c);
                s.v1[0] = w157_fbits(at<float>(p, 0x44 + i * 12) + g_float_55c4d8);
                s.v1[1] = at(p, 0x48 + i * 12);
                s.v1[2] = at(p, 0x4c + i * 12);
                input_dispatch(at(u, 0xcc), 0x24b, to_i32(s.v1), to_i32(s.v2));
                input_dispatch(at(u, 0xcc), 0x423, 1, 0);
                ++at(p, 0x11c);
            }
            at(p, 0x11c) = 0;
            s.v1[0] = 0x42bf4fdf;
            s.v1[1] = 0x43006625;
            s.v1[2] = 0x408bae14;
            s.v2[0] = 0x42bfd375;
            s.v2[1] = 0x43413439;
            s.v2[2] = 0x408bae14;
            camera_control_setup_4f18b0(s.v1, addr_ptr(0x57b980), s.v2, addr_ptr(0x57b990), 25.0f);
            const int r = owner_flag28_set_send_733_4ae210();
            at(p, 0x128) = 1;
            at(p, 0x124) = 0;
            return r;
        }
        case 1: {
            const uint32_t f = at<uint32_t>(p, 0);
            if (!(f & 2) && at<float>(p, 0x124) > g_float_55c344) {
                at<uint32_t>(p, 0) = f | 2;
                return to_i32(set_flag1000_4ea8e0(a, static_cast<uint32_t*>(p), 0x57b9a0));
            }
            return 0;
        }
        case 4:
            if (global_5b7e84_get()) ret_boat_start_4eaef0(a, static_cast<uint32_t*>(p));
            return 0;
        case 5:
            if (at<float>(p, 0x124) > g_float_55c3ec) return input_dispatch(global_5b7e88_get(), 0x924, 1, 0);
            return 0;
        default:
            return static_cast<int>(state);
    }
}
RE_HOOK(0x4ea5d0, mission_update_4ea5d0, "83 ec 18 56 8b 74 24 24");

namespace {
auto* const bt_malloc = re::orig<void* __cdecl(int)>(0x531de0);
auto* const bt_free_531df0 = re::orig<int __cdecl(void*)>(0x531df0);
auto* const bt_fatal = re::orig<void __cdecl(const char*, ...)>(0x531f30);
auto* const heap_init = re::orig<void* __cdecl(void*, uint32_t, const char*)>(0x532210);
auto* const heap_alloc_zero = re::orig<void* __cdecl(void*, int)>(0x5323e0);
auto* const heap_free = re::orig<void __cdecl(void*)>(0x532420);
auto* const renderer_table = re::orig<uint8_t* __cdecl()>(0x402460);
auto* const crt_fopen = re::orig<void* __cdecl(const char*, const char*)>(0x54d674);
auto* const crt_fscanf = re::orig<int __cdecl(void*, const char*, ...)>(0x54e84a);
auto* const crt_fread = re::orig<size_t __cdecl(void*, size_t, size_t, void*)>(0x54dbd7);
auto* const crt_fclose = re::orig<int __cdecl(void*)>(0x54d5fe);
auto* const pow_open_record_54cb50 = re::orig<void* __cdecl(const char*, void*)>(0x54cb50);
auto* const pow_close_54cde0 = re::orig<int __cdecl(void*)>(0x54cde0);
auto* const fn_545d60 = re::orig<int __cdecl(void*, const char*, int*, void*)>(0x545d60);
auto* const fn_546480 = re::orig<int __cdecl(void*, int, void*)>(0x546480);
auto* const fn_544720 = re::orig<int __cdecl(int*, void*, const char*, void*, int, int, void*)>(0x544720);
auto* const sphere_tree_build_and_store_54a970 = re::orig<int __cdecl(uint8_t*)>(0x54a970);

const float& g_float_one = re::global<const float>(0x55c30c);
int& g_5b86bc = re::global<int>(0x5b86bc);

// Methode +0x9c des Objekts display+0x74 -> +8 (Aufruf mit display und Wert, cdecl).
int display_method_9c(int v) {
    typedef int(__cdecl * Fn)(void*, int);
    uint8_t* const obj = at<uint8_t*>(at<uint8_t*>(display_get(), 0x74), 8);
    return at<Fn>(obj, 0x9c)(display_get(), v);
}
}  // namespace

// Gelände laden: "Export/Terrain/<+0x9c>/terrain.ter" als POW in einen eigenen Heap (6000000 Byte), Höhenmuster aus
// "dobjsample.dat" (Breite, Höhe, dann 3 Byte je Punkt) lesen, Gelände +0x84 aufbauen, Kugelbaum, Skalierung
// (+0xf0 - 1), Zeichenobjekt +0x84->+0xe0 anlegen und beim Renderer anmelden. Rückgabe 1.
// FUNCTION: STTA 0x4efc80
int __cdecl terrain_load_4efc80(void* p) {
    struct {
        int w;           // esp+0x10
        int h;           // esp+0x14
        void* pow;       // esp+0x18
        void* mem;       // esp+0x1c
        void* heap;      // esp+0x20
        int info[9];     // esp+0x24, von 0x545d60 gefüllt (Byte 0 Stufe, +4 und +8 Größe, +0x1c und +0x20 Speicher)
        char ter[260];   // esp+0x48
        char dobj[260];  // esp+0x14c
    } s;                 // Stack-Anordnung wie im Original
    crt_sprintf(s.ter, str(0x585480), at<const char*>(p, 0x9c));
    crt_sprintf(s.dobj, str(0x58545c), at<const char*>(p, 0x9c));
    bt_log(str(0x585440), s.ter);
    s.mem = bt_malloc(6000000);
    s.heap = heap_init(s.mem, 6000000, str(0x585424));
    s.pow = pow_open_record_54cb50(s.ter, s.heap);
    if (!s.pow) bt_fatal(str(0x5853fc), s.ter);
    if (!fn_545d60(s.pow, s.ter, s.info, display_get())) bt_fatal(str(0x5853d4), s.ter);
    s.w = 0;
    s.h = 0;
    void* const fh = crt_fopen(s.dobj, str(0x560a74));
    const uint32_t side = 1u << (s.info[0] & 0x1f);
    uint32_t n = (side * static_cast<uint32_t>(s.info[2]) + 1) * (side * static_cast<uint32_t>(s.info[1]) + 1);
    void* buf = nullptr;
    if (fh) {
        buf = heap_alloc_zero(s.heap, static_cast<int>(n * 3));
        if (buf) {
            crt_fscanf(fh, str(0x5853cc), &s.w, &s.h);
            const uint32_t wh = static_cast<uint32_t>(s.h) * static_cast<uint32_t>(s.w);
            if (!(n < wh)) n = wh;
            crt_fread(buf, n * 3, 1, fh);
        }
        crt_fclose(fh);
    }
    const int keep = g_5b86bc ? display_method_9c(1) : to_i32(s.mem);
    fn_546480(s.pow, at(p, 0x84), display_get());
    if (g_5b86bc) {
        display_method_9c(keep);
        if (g_5b86bc) display_method_9c(keep);
    }
    if (sphere_tree_build_and_store_54a970(at<uint8_t*>(p, 0x84)) != 1) bt_fatal(str(0x585394), s.ter);
    vertex_array_recenter_scale_4efa50(at<float>(p, 0xf0) - g_float_one);
    at(at<uint8_t*>(p, 0x84), 0xe0) =
        fn_544720(s.info, display_get(), s.ter, buf, s.w, s.h, static_cast<uint8_t*>(p) + 0xc0);
    typedef int(__cdecl * RegFn)(void*, int);
    uint8_t* const rt = renderer_table();
    const int obj = at(at<uint8_t*>(p, 0x84), 0xe0);
    at<RegFn>(rt, 0xc8)(display_get(), obj);
    heap_free(reinterpret_cast<void*>(static_cast<uintptr_t>(s.info[7])));
    heap_free(reinterpret_cast<void*>(static_cast<uintptr_t>(s.info[8])));
    pow_close_54cde0(s.pow);
    bt_free_531df0(s.mem);
    return 1;
}
RE_HOOK(0x4efc80, terrain_load_4efc80, "81 ec 40 02 00 00 55 56 57");

// ---- Paket w16_6
namespace {
auto* const font_get_402d70 = re::orig<int* __cdecl(int)>(0x402d70);
auto* const string_glyphs_draw_minus_scaled_width_538e70 =
    re::orig<int __cdecl(int, int, int, float, float, float, float, uint32_t, void*)>(0x538e70);
const float& g_scale_55c568 = re::global<const float>(0x55c568);
const float& g_float_55c75c = re::global<const float>(0x55c75c);
const float& g_float_55c90c = re::global<const float>(0x55c90c);
const float& g_float_55c914 = re::global<const float>(0x55c914);
// 80 Gruppen zu 0x61 Wörtern: [0] Locale-Kennung der Überschrift, danach Indizes in g_names_57cabc, Ende mit < 0.
// Die Gruppen enden bei 0x584578.
const int (&g_name_groups_57cc38)[7760] = re::global<const int[7760]>(0x57cc38);
const char* const (&g_names_57cabc)[95] = re::global<const char* const[95]>(0x57cabc);

// Text in Schrift 3 an ctx+8 -> +0x10 zeichnen (Skalierung 1, 1), Clip-Rechteck rect.
int glyphs_draw_4ed240(void* ctx, int text, float x, float y, uint32_t color, float* rect) {
    const int font = to_i32(font_get_402d70(3));
    return string_glyphs_draw_minus_scaled_width_538e70(at(at<void*>(ctx, 8), 0x10), font, text, x, y, 1.0f, 1.0f,
                                                        color, rect);
}
}  // namespace

// Namensliste zeichnen (Tabelle 0x57cabc beginnt mit "Chris Mosely"). Flag 0x10 in st+8: ab Gruppe st+0x20, Eintrag
// st+0x28
// (-1 = Überschrift aus Locale) und Höhe st+0x40 nach unten, bis die Bildschirmhöhe erreicht ist; jede Zeile erst
// schwarz um (-1, +1) versetzt, dann farbig. Flag 0x40: nur Locale 0x3e9 mit Alpha st+0x24 * 0x55c914.
// Rückgabe wie EAX: bei 0x40 das Ergebnis des letzten Zeichnens, ohne Flag die Flags; bei 0x10 steht im Original ein
// Rest von FNSTSW in EAX, hier 0.
// FUNCTION: STTA 0x4ed240
int __cdecl name_list_draw_4ed240(void* ctx, void* st) {
    int idx = at(st, 0x28);
    float y = at<float>(st, 0x40);
    const int group = at(st, 0x20);
    const uint32_t flags = at<uint32_t>(st, 8);
    if (flags & 0x10) {
        const float x = at<float>(display_get(), 0x10) * x7_const_55c308;
        const float h = at<float>(display_get(), 0x14);
        float rect[4] = {0.0f, 0.0f, x + x, h};
        if (y >= h) return 0;
        const int* const tab = g_name_groups_57cc38;
        int base = group * 0x61;
        do {
            if (idx < 0) {
                glyphs_draw_4ed240(ctx, locale_get_string(tab[base]), x - g_float_one, y + g_float_one, 0, rect);
                glyphs_draw_4ed240(ctx, locale_get_string(tab[base]), x, y, 0xffff3030, rect);
                y = y + g_scale_55c568;
            } else {
                glyphs_draw_4ed240(ctx, to_i32(g_names_57cabc[tab[base + 1 + idx]]), x - g_float_one, y + g_float_one,
                                   0, rect);
                glyphs_draw_4ed240(ctx, to_i32(g_names_57cabc[tab[base + 1 + idx]]), x, y, 0xe0ffffff, rect);
            }
            y = y + g_float_55c75c;
            ++idx;
            if (idx >= 0 && tab[base + 1 + idx] < 0) {
                y = y + g_float_55c90c;
                base += 0x61;
                idx = -1;
                if (base >= 7760) y = h + y;
            }
        } while (!(y >= h));
        return 0;
    }
    if (flags & 0x40) {
        const float x = at<float>(display_get(), 0x10) * x7_const_55c308;
        const float h = at<float>(display_get(), 0x14);
        float rect[4] = {0.0f, 0.0f, x + x, h};
        const float y1 = h * x7_const_55c308 + g_float_one;
        const uint32_t alpha = static_cast<uint32_t>(static_cast<int>(at<float>(st, 0x24) * g_float_55c914)) << 24;
        glyphs_draw_4ed240(ctx, locale_get_string(0x3e9), x - g_float_one, y1 + g_float_one, alpha, rect);
        return glyphs_draw_4ed240(ctx, locale_get_string(0x3e9), x, y1, alpha + 0xff3030, rect);
    }
    return static_cast<int>(flags);
}
RE_HOOK(0x4ed240, name_list_draw_4ed240, "83 ec 1c 56 57 8b 7c 24 2c");

// ---- Paket w17_5: Missionsereignisse und Zustandsmaschinen C3M5, C1M1A, C1M1C, C1M1D ----
namespace {
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const owner_flags3060_test_4ae2e0 = re::orig<int __cdecl(uint32_t)>(0x4ae2e0);
auto* const global_5b7f08_thunk_4a71c0 = re::orig<int __cdecl()>(0x4a71c0);
auto* const set_string_copy_4f25b0 = re::orig<char* __cdecl(int)>(0x4f25b0);
auto* const table_entry_flag4_set_4f2d00 = re::orig<int __cdecl(int)>(0x4f2d00);
auto* const missioncont_unlock_rzone_4f3180 = re::orig<int __cdecl(int)>(0x4f3180);
auto* const sound_stream_close_then_play_8_4f2350 = re::orig<int __cdecl()>(0x4f2350);
const float& g_float_55c358 = re::global<const float>(0x55c358);
const float& g_float_55c3f0 = re::global<const float>(0x55c3f0);
const float& g_float_55c3bc = re::global<const float>(0x55c3bc);

// bt_log(s), *p = (*p & keep) | set, set_flag1_send_1713(ctx, p, data), Zeitzähler p+timer = 0.
// Rückgabe wie EAX: Ergebnis von set_flag1_send_1713.
int log_flag_send(const char* s, int ctx, uint32_t* p, uint32_t keep, uint32_t set, int data, int timer) {
    bt_log(s);
    p[0] = (p[0] & keep) | set;
    uint32_t* const r = set_flag1_send_1713_4e8340(ctx, p, data);
    at(p, timer) = 0;
    return reinterpret_cast<int>(r);
}

// C1M1D: bt_log(s), Bit 22 löschen und set setzen, owner_flags3060 nehmen, set_flag1_send_1713(ctx, p, data), dann Text
// 0x283 + Zustand +0x44 über Nachricht 0x72b; Zeitzähler +0x3c = 0. Rückgabe wie EAX: Ergebnis von send_72b.
int c1m1d_log_take_text(const char* s, int ctx, uint32_t* p, uint32_t set, int data) {
    bt_log(s);
    p[0] = (p[0] & 0xffbfffff) | set;
    owner_flags3060_take_4ae310();
    set_flag1_send_1713_4e8340(ctx, p, data);
    const int r = send_72b_4add70(locale_get_string_offset(0x283, at(p, 0x44)), 1);
    at(p, 0x3c) = 0;
    return r;
}

// Zeitzähler p+0x44 um frame_seconds weiterzählen (als float speichern); Vergleich mit dem ungerundeten Wert wie FCOMP.
bool c1m1a_timer_over(uint32_t* p, float limit) {
    const double s = static_cast<double>(frame_seconds_get()) + static_cast<double>(at<float>(p, 0x44));
    at<float>(p, 0x44) = static_cast<float>(s);
    return s > static_cast<double>(limit);
}
}  // namespace
int __cdecl c1m1d_stage_advance_4ec8c0(int, void*);  // Nachbau weiter unten (0x4ec8c0)

// C3M5: Ereignis ev (ein Bit) in *p setzen und die Aktion dazu ausführen (Dialoge, Nova-Schlag, Rückholung,
// Missionsende). Sprungtabelle 0x4e1688/0x4e169c für 4, 8, 0x10, 0x20. Rückgabe wie EAX: Ergebnis des letzten Aufrufs,
// bei 4 p, bei unbekanntem ev ev - 4 (ev < 0x40, nach ADD EAX,-4) bzw. ev.
// FUNCTION: STTA 0x4e1280
int __cdecl fn_4e1280(int ctx, void* pv, int evi) {
    uint32_t* const p = static_cast<uint32_t*>(pv);
    const uint32_t ev = static_cast<uint32_t>(evi);
    int r;
    switch (ev) {
        case 0x4:
            bt_log(str(0x579a70));
            at(p, 0x48) = 0;
            p[0] |= 4;
            return reinterpret_cast<int>(p);
        case 0x8:
            return log_flag_send(str(0x579a54), ctx, p, 0xffffffff, 0x8, 0x579238, 0x48);
        case 0x10:
            p[0] |= 0x10;
            return c3m5_start_consort_moving_4e1a00(p);
        case 0x20:
            return log_flag_send(str(0x579a38), ctx, p, 0xffffffff, 0x20, 0x579250, 0x48);
        case 0x40:
            r = c3m5_cheng_stealth_4e1b70(p);
            at(p, 0x48) = 0;
            return r;
        case 0x80:
            return log_flag_send(str(0x579a00), ctx, p, 0xffffffff, 0x80, 0x579268, 0x48);
        case 0x100:
            return log_flag_send(str(0x579a1c), ctx, p, 0xffffffff, 0x100, 0x579290, 0x48);
        case 0x200:
            p[0] |= 0x200;
            r = c3m5_start_nova_strike_4e1cb0(p);
            at(p, 0x48) = 0;
            return r;
        case 0x400:
            p[0] |= 0x400;
            r = c3m5_end_nova_strike_4e1d80(p);
            at(p, 0x48) = 0;
            return r;
        case 0x1000:
            return log_flag_send(str(0x5799e4), ctx, p, 0xffffffff, 0x1000, 0x5792a8, 0x48);
        case 0x2000:
            bt_log(str(0x5799a8));
            p[0] |= 0x2000;
            r = c3m5_open_queens_lair_entrance_4e1bb0(p);
            at(p, 0x48) = 0;
            return r;
        case 0x4000:
            return log_flag_send(str(0x5799c8), ctx, p, 0xffffffff, 0x4000, 0x5792c0, 0x48);
        case 0x40000:
            bt_log(str(0x579990));
            p[0] |= 0x40000;
            r = static_cast<int>(consort_notify_4e23d0(p));
            at(p, 0x48) = 0;
            return r;
        case 0x80000:
            bt_log(str(0x579974));
            p[0] |= 0x80000;
            set_flag1_send_1713_4e8340(ctx, p, 0x5792d8);
            r = c3m5_start_homing_beacon_4e2220(ctx, reinterpret_cast<int>(p));
            at(p, 0x48) = 0;
            return r;
        case 0x100000:
            bt_log(str(0x579954));
            p[0] |= 0x100000;
            r = table_entry_flag4_set_4f2d00(at(p, 0xa8));
            at(p, 0x48) = 0;
            return r;
        case 0x200000:
            bt_log(str(0x579914));
            p[0] |= 0x200000;
            r = reinterpret_cast<int>(table_instance_new_1f_51ba50(at(p, 0xc), 0, 0));
            at(p, 0x18) = r;
            return r;
        case 0x400000:
            bt_log(str(0x579934));
            p[0] |= 0x400000;
            return missioncont_unlock_rzone_4f3180(at(p, 0xa8));
        case 0x800000:
            bt_log(str(0x5798f8));
            p[0] |= 0x800000;
            at(p, 0x1c) = reinterpret_cast<int>(table_instance_new_1f_51ba50(at(p, 0x10), 0, 0));
            bt_log(str(0x5798dc));
            r = sound_stream_close_then_play_8_4f2350();
            at(p, 0x48) = 0;
            return r;
        case 0x1000000:
            bt_log(str(0x5798c0));
            p[0] |= 0x1000000;
            r = input_dispatch(global_5b7e88_get(), 0x924, 1, 5);
            at(p, 0x54) = 4;
            at(p, 0x48) = 0;
            return r;
        default:
            return ev < 0x40 ? evi - 4 : evi;
    }
}
RE_HOOK(0x4e1280, fn_4e1280, "8b 44 24 0c 56 3d 00 10 00 00");

// C1M1A: Ereignis ev (ein Bit) in *p setzen und die Aktion dazu ausführen (Dialoge, Text 0x261, Schießstand, Modi,
// Missionsende). Sprungtabelle 0x4e80f8/0x4e8110 für 4, 8, 0x10, 0x20, 0x80. Rückgabe wie EAX: Ergebnis des letzten
// Aufrufs, bei den Modi p, bei unbekanntem ev ev - 4 (ev < 0x100, nach ADD EAX,-4) bzw. ev.
// FUNCTION: STTA 0x4e7bd0
int __cdecl fn_4e7bd0(int ctx, void* pv, int evi) {
    uint32_t* const p = static_cast<uint32_t*>(pv);
    const uint32_t ev = static_cast<uint32_t>(evi);
    int r;
    switch (ev) {
        case 0x4:
            return log_flag_send(str(0x57b1f8), ctx, p, 0xffffffff, 0x4, 0x57a728, 0x40);
        case 0x8:
            return log_flag_send(str(0x57b1dc), ctx, p, 0xbfffffff, 0x8, 0x57a740, 0x40);
        case 0x10:
            return log_flag_send(str(0x57b1c0), ctx, p, 0xbfffffff, 0x10, 0x57a770, 0x40);
        case 0x20:
            return log_flag_send(str(0x57b1a4), ctx, p, 0xbfffffff, 0x20, 0x57a788, 0x40);
        case 0x80:
            return log_flag_send(str(0x57b188), ctx, p, 0xbfffffff, 0x80, 0x57a7a0, 0x40);
        case 0x100:
            return log_flag_send(str(0x57b16c), ctx, p, 0xbfffffff, 0x100, 0x57a7b8, 0x40);
        case 0x200:
            return log_flag_send(str(0x57b134), ctx, p, 0xefffffff, 0x200, 0x57a7d0, 0x40);
        case 0x400:
            return log_flag_send(str(0x57b150), ctx, p, 0xefffffff, 0x400, 0x57a7e8, 0x40);
        case 0x800:
            return log_flag_send(str(0x57b118), ctx, p, 0xffffffff, 0x800, 0x57a800, 0x40);
        case 0x1000:
            return log_flag_send(str(0x57b0fc), ctx, p, 0xffffffff, 0x1000, 0x57a818, 0x40);
        case 0x2000:
            return log_flag_send(str(0x57b0e0), ctx, p, 0xffffffff, 0x2000, 0x57a830, 0x40);
        case 0x4000:
            return log_flag_send(str(0x57b094), ctx, p, 0xffffffff, 0x4000, 0x57a848, 0x40);
        case 0x20000:
            bt_log(str(0x57b0b0));
            p[0] = (p[0] & 0xbfffffff) | 0x30000;
            set_flag1_send_1713_4e8340(ctx, p, 0x57a758);
            r = send_72b_4add70(locale_get_string_offset(0x261, 3), 1);
            at(p, 0x40) = 0;
            return r;
        case 0x40000:
            bt_log(str(0x57b064));
            p[0] = (p[0] & 0xbfffffff) | 0x50000;
            set_flag1_send_1713_4e8340(ctx, p, 0x57a758);
            send_72b_4add70(locale_get_string_offset(0x261, 5), 1);
            r = send_241_to_computer_type_4e8b50(reinterpret_cast<int>(p), 0x2a, 1);
            at(p, 0x40) = 0;
            return r;
        case 0x100000:
            bt_log(str(0x57b01c));
            p[0] = (p[0] & 0xbfffffff) | 0x110000;
            set_flag1_send_1713_4e8340(ctx, p, 0x57a758);
            r = send_72b_4add70(locale_get_string_offset(0x261, 7), 1);
            at(p, 0x40) = 0;
            return r;
        case 0x200000:
            bt_log(str(0x57b04c));
            p[0] |= 0x40200000;
            return reinterpret_cast<int>(p);
        case 0x400000:
            bt_log(str(0x57b004));
            p[0] |= 0x40400000;
            return reinterpret_cast<int>(p);
        case 0x800000:
            bt_log(str(0x57afc8));
            p[0] |= 0x40800000;
            return reinterpret_cast<int>(p);
        case 0x1000000:
            bt_log(str(0x57afe0));
            p[0] |= 0x5000000;
            r = send_23b_to_computer_type_4e8ae0(reinterpret_cast<int>(p), 0x2c, 1);
            at(p, 0x40) = 0;
            return r;
        case 0x2000000:
            bt_log(str(0x57afa4));
            p[0] |= 0xa000000;
            send_241_to_computer_type_4e8b50(reinterpret_cast<int>(p), 0x2a, 0);
            r = send_23b_to_computer_type_4e8ae0(reinterpret_cast<int>(p), 0x2a, 0);
            at(p, 0x40) = 0;
            return r;
        case 0x80000000:
            bt_log(str(0x57af88));
            p[0] |= 0x80000000;
            r = input_dispatch(global_5b7e88_get(), 0x924, 1, 0);
            at(p, 0x48) = 10;
            at(p, 0x40) = 0;
            return r;
        default:
            return ev < 0x100 ? evi - 4 : evi;
    }
}
RE_HOOK(0x4e7bd0, fn_4e7bd0, "8b 44 24 0c 56 3d 00 20 00 00");

// C1M1A je Bild nach Zustand +0x48 (Sprungtabelle 0x4e7a88, 0..9): Zeitzähler +0x44, Ziele über send_255 prüfen und
// Ereignisse über fn_4e7bd0 auslösen. Rückgabe wie EAX; wo das Original den FNSTSW-Wert in EAX stehen lässt, hier 0.
// FUNCTION: STTA 0x4e7680
int __cdecl c1m1a_update_4e7680(int ctx, void* pv) {
    uint32_t* const p = static_cast<uint32_t*>(pv);
    const uint32_t state = at<uint32_t>(p, 0x48);
    int eax = 0;
    switch (state) {
        case 0:
            return c1m1a_begin_mission_4e7ab0(ctx, p);
        case 1:
            if (p[0] & 4) return 1;
            if (!(at<float>(p, 0x40) > g_float_one)) return 0;
            return fn_4e7bd0(ctx, p, 4);
        case 2:
            if (!(p[0] & 0x8000)) return static_cast<int>(p[0]);
            return c1m1a_get_rmb_event_4e8480(ctx, p);
        case 3:
        case 5:
        case 7:
            // Zustand 7 prüft Bit 0x10000000 nicht
            eax = static_cast<int>(p[0]);
            if ((p[0] & 0x10000) && (state == 7 || (p[0] & 0x10000000))) {
                if (c1m1a_timer_over(p, g_float_55c4b0)) {
                    at(p, 0x44) = 0;
                    eax = c1m1a_player_failed_objective_4e8680(ctx, p);
                } else if (p[0] & 0x40000000) {
                    eax = c1m1a_player_stopped_4e83f0(ctx, p);
                } else {
                    eax = 0;
                }
            }
            if (!(p[0] & 0x10000)) return eax;
            eax = speed_sq_below_limit_4e83a0(ctx, p);
            if (eax != 1) return eax;
            p[0] |= 0x40000000;
            return static_cast<int>(p[0]);
        case 4:
        case 6:
        case 8: {
            const uint32_t mask = state == 4 ? 0x200 : state == 6 ? 0x400 : 0x200;
            const uint32_t bit1 = state == 4 ? 1 : state == 6 ? 2 : 4;
            const uint32_t goal = state == 4 ? 0x200000 : state == 6 ? 0x400000 : 0x800000;
            const int target = state == 4 ? 0 : state == 6 ? 2 : 3;
            if (p[0] & 0x10000000) {
                if (c1m1a_timer_over(p, g_float_55c3ec)) {
                    at(p, 0x44) = 0;
                    c1m1a_player_failed_objective_4e8680(ctx, p);
                } else if (p[0] & 0x40000000) {
                    fn_4e7bd0(ctx, p, static_cast<int>(mask));
                    p[1] |= bit1;
                }
            }
            if (!(p[0] & goal) && send_255_equals_4e88e0(p, target) == 1) fn_4e7bd0(ctx, p, static_cast<int>(goal));
            if (state == 8) {
                eax = static_cast<int>(p[0]);
                if ((p[0] & 0x10000000) || !(p[0] & 0x800000)) return eax;
                eax = send_255_equals_4e88e0(p, 3);
                if (eax != 0) return eax;
                return c1m1a_player_failed_objective_4e8680(ctx, p);
            }
            const uint32_t busy = state == 4 ? 0x14000000 : 0x18000000;
            const uint32_t next = state == 4 ? 0x1000000 : 0x2000000;
            const uint32_t done = state == 4 ? 0x4000000 : 0x8000000;
            eax = static_cast<int>(p[0]);
            if (!(p[0] & busy) && (p[0] & goal)) {
                eax = send_255_equals_4e88e0(p, target);
                if (eax == 0) eax = fn_4e7bd0(ctx, p, static_cast<int>(next));
            }
            if (!(p[0] & done)) return eax;
            if (!(at<float>(p, 0x40) > g_float_55c358)) return 0;
            return c1m1a_player_failed_objective_4e8680(ctx, p);
        }
        case 9:
            eax = static_cast<int>(p[0]);
            if ((p[0] & 1) || !(p[1] & 8) || (p[0] & 0x100) || !(p[0] & 0x4000)) return eax;
            return fn_4e7bd0(ctx, p, 0x100);
        default:
            return static_cast<int>(state);
    }
}
RE_HOOK(0x4e7680, c1m1a_update_4e7680, "56 8b 74 24 0c 57 8b 46 48");

// C1M1C (Callback ohne direkte Aufrufer): für jede Einheit der Liste send_11b (Typ 0x5c bis 0x8e, sonst Ende) die
// Markierungen p+0x150 (je 0x1c Byte, Anzahl +0x344) in der Nähe anderer Einheiten aufheben. Ist die Einheit noch nicht
// markiert (18 Ids ab +0x15c) und berührt sie ein Terraner der Liste "Computer" (Typ 0xd bis 0x1c, Nachricht 0x21c ==
// 0), dann: bei der Einheit aus Nachricht 0x71d Text 0x282 bzw. Missionsende (Zähler +0x148) und alle Einheiten auf die
// Punkte +0x44 schicken, sonst Dialog nach Zustand +0x140 (Zufall), die Einheit auf den nächsten Punkt schicken und
// markieren (Weltsymbol). Rückgabe wie EAX.
// FUNCTION: STTA 0x4ea910
int __cdecl c1m1c_units_touched_4ea910(int ctx, void* pv) {
    uint32_t* const p = static_cast<uint32_t*>(pv);
    uint8_t* const pb = reinterpret_cast<uint8_t*>(p);
    uint8_t* const units = send_11b_49adc0();
    const int computer = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);
    const int special = input_dispatch(global_5b7f08_thunk_4a71c0(), 0x71d, 0, 0);
    if (!units) return special;
    uint8_t* const list = units + 0xc;
    uint8_t* u = list_first(list);
    if (!u) return 0;
    do {
        const uint32_t type = at<uint32_t>(u, 0x1c);
        if (type < 0x5c || type > 0x8e) return static_cast<int>(type);
        for (int i = 0; i < at(p, 0x344); ++i) {
            uint8_t* const m = pb + 0x150 + i * 0x1c;
            if (!(vec3_distance_53c990(reinterpret_cast<const float*>(m), &at<float>(u, 0x20)) >= g_float_55c358) &&
                at(m, 0xc) != at(u, 0x10)) {
                list_remove_by_key_494b10(at(m, -4));
                at(m, 0) = 0;
                at(m, 4) = 0;
                at(m, 8) = 0;
                at(m, 0x10) = 1;
                dispatch_723_if_marked_4a7270();
            }
        }
        int unmarked = 1;
        int k = 0;
        for (; k < 0x12; ++k) {
            if (at(p, 0x15c + k * 0x1c) == at(u, 0x10)) {
                unmarked = 0;
                break;
            }
        }
        uint8_t* const clist = reinterpret_cast<uint8_t*>(computer) + 0xc;
        for (uint8_t* t = list_first(clist); t && unmarked; t = list_next(clist, t)) {
            if (input_dispatch(at(t, 0xcc), 0x21c, 0, 0) != 0) continue;
            const uint32_t tt = at<uint32_t>(t, 0x1c);
            if (tt < 0xd || tt > 0x1c) continue;
            if (vec3_distance_53c990(&at<float>(t, 0x20), &at<float>(u, 0x20)) >= g_float_55c340) continue;
            bt_log(str(0x57bed0), at(u, 0x10), at(t, 0x10));
            const uint32_t f = p[0];
            if (at(u, 0x10) == special) {
                if (!(f & 0x80)) {
                    p[0] = f | 0x80;
                    set_flag1000_4ea8e0(ctx, p, 0x57ba30);
                }
                send_1213_to_5b7ffc_52cf50(1, 0x3f000000);
                const uint32_t n = at<uint32_t>(p, 0x148) + 1;
                const uint32_t g = p[0] | 0x100000;
                at<uint32_t>(p, 0x148) = n;
                p[0] = g;
                if (n != 1 && n >= 2) {
                    p[0] = g | 0x100000;
                    set_string_copy_4f25b0(locale_get_string(0x282));
                    input_dispatch(global_5b7e88_get(), 0x924, 2, 0);
                }
                at(p, 0x15c + at(p, 0x344) * 0x1c) = at(u, 0x10);
                at(p, 0x160 + k * 0x1c) = 0;
                at(p, 0x11c) = 0;
                for (uint8_t* e = list_first(list); e; e = list_next(list, e)) {
                    const int i = at(p, 0x11c);
                    float v[3];
                    v[0] = at<float>(p, 0x44 + i * 0xc) + g_float_55c4d8;
                    v[1] = at<float>(p, 0x48 + i * 0xc);
                    v[2] = at<float>(p, 0x4c + i * 0xc);
                    at(p, 0x11c) = i + 1;
                    at<uint32_t>(e, 0x18) &= 0xef1fffff;
                    input_dispatch(at(e, 0xcc), 0x266, reinterpret_cast<int>(v), 1);
                }
                return dispatch_723_if_marked_4a7270();
            }
            if (!(f & 0x1000)) {
                switch (at(p, 0x140)) {
                    case 4:
                        if (crt_rand_54e0bf() % 2 == 0) {
                            set_flag1000_4ea8e0(ctx, p, 0x57ba18);
                            at(p, 0x140) = 6;
                        } else {
                            set_flag1000_4ea8e0(ctx, p, 0x57ba00);
                            at(p, 0x140) = 5;
                        }
                        break;
                    case 5:
                        if (crt_rand_54e0bf() % 2 == 0) {
                            set_flag1000_4ea8e0(ctx, p, 0x57ba18);
                            at(p, 0x140) = 6;
                        } else {
                            set_flag1000_4ea8e0(ctx, p, 0x57b9e8);
                            at(p, 0x140) = 4;
                        }
                        break;
                    case 6:
                        if (crt_rand_54e0bf() % 2 == 0) {
                            set_flag1000_4ea8e0(ctx, p, 0x57ba00);
                            at(p, 0x140) = 5;
                        } else {
                            set_flag1000_4ea8e0(ctx, p, 0x57b9e8);
                            at(p, 0x140) = 4;
                        }
                        break;
                    default:
                        break;
                }
            }
            input_dispatch(at(u, 0xcc), 0x266, reinterpret_cast<int>(pb + 0x44 + at(p, 0x11c) * 0xc), 1);
            at(p, 0x11c) = at(p, 0x11c) + 1;
            at<uint32_t>(u, 0x18) &= 0xef1fffff;
            prog0_setup_48ec20(global_5b7ec4_get());
            dispatch_723_if_marked_4a7270();
            uint8_t* const e = pb + 0x150 + at(p, 0x344) * 0x1c;
            at(e, 0) = at(u, 0x20);
            at(e, 4) = at(u, 0x24);
            at(e, 8) = at(u, 0x28);
            float v[3] = {at<float>(u, 0x20), at<float>(u, 0x24), at<float>(u, 0x28) + g_float_55c358};
            const int icon = world_icon_add_4948e0(6, nullptr, nullptr, reinterpret_cast<const int*>(v), 1);
            unmarked = 0;
            at(p, 0x14c + at(p, 0x344) * 0x1c) = icon;
            at(p, 0x15c + at(p, 0x344) * 0x1c) = at(u, 0x10);
            at(p, 0x160 + k * 0x1c) = 0;
            at(p, 0x344) = at(p, 0x344) + 1;
            dispatch_723_if_marked_4a7270();
        }
        u = list_next(list, u);
    } while (u);
    return 0;
}
RE_HOOK(0x4ea910, c1m1c_units_touched_4ea910, "83 ec 28 53 55 56 57");

// C1M1D: Ereignis ev (ein Bit) in *p setzen und die Aktion dazu ausführen (Dialoge mit Text 0x283 + Zustand,
// Missionsende). Sprungtabelle 0x4ec368/0x4ec37c für 4, 8, 0x10, 0x20. Rückgabe wie EAX: Ergebnis des letzten Aufrufs,
// bei unbekanntem ev ev - 4 (ev < 0x40, nach ADD EAX,-4) bzw. ev.
// FUNCTION: STTA 0x4ebe80
int __cdecl c1m1d_event_4ebe80(int ctx, void* pv, int evi) {
    uint32_t* const p = static_cast<uint32_t*>(pv);
    const uint32_t ev = static_cast<uint32_t>(evi);
    int r;
    switch (ev) {
        case 0x4:
            return log_flag_send(str(0x57c950), ctx, p, 0xffffffff, 0x4, 0x57bf10, 0x3c);
        case 0x8:
            return c1m1d_log_take_text(str(0x57c934), ctx, p, 0x8, 0x57bf28);
        case 0x10:
            return log_flag_send(str(0x57c918), ctx, p, 0xffdfffff, 0x10, 0x57bf40, 0x3c);
        case 0x20:
            return c1m1d_log_take_text(str(0x57c8fc), ctx, p, 0x20, 0x57bf58);
        case 0x40:
            return log_flag_send(str(0x57c8e0), ctx, p, 0xffdfffff, 0x40, 0x57bf70, 0x3c);
        case 0x80:
            return c1m1d_log_take_text(str(0x57c8a8), ctx, p, 0x80, 0x57bf88);
        case 0x100:
            return c1m1d_log_take_text(str(0x57c8c4), ctx, p, 0x100, 0x57bfa0);
        case 0x200:
            return log_flag_send(str(0x57c88c), ctx, p, 0xffdfffff, 0x200, 0x57bfb8, 0x3c);
        case 0x400:
            return c1m1d_log_take_text(str(0x57c870), ctx, p, 0x400, 0x57bfd0);
        case 0x800:
            return log_flag_send(str(0x57c854), ctx, p, 0xffdfffff, 0x800, 0x57bfe8, 0x3c);
        case 0x1000:
            return c1m1d_log_take_text(str(0x57c81c), ctx, p, 0x1000, 0x57c000);
        case 0x2000:
            return c1m1d_log_take_text(str(0x57c838), ctx, p, 0x2000, 0x57c018);
        case 0x4000:
            return c1m1d_log_take_text(str(0x57c800), ctx, p, 0x4000, 0x57c030);
        case 0x8000:
            return log_flag_send(str(0x57c7e4), ctx, p, 0xffdfffff, 0x8000, 0x57c048, 0x3c);
        case 0x10000:
            return log_flag_send(str(0x57c7c8), ctx, p, 0xffffffff, 0x10000, 0x57c060, 0x3c);
        case 0x20000:
            return log_flag_send(str(0x57c774), ctx, p, 0xffffffff, 0x20000, 0x57c078, 0x3c);
        case 0x40000:
            return log_flag_send(str(0x57c790), ctx, p, 0xffffffff, 0x40000, 0x57c090, 0x3c);
        case 0x10000000:
            bt_log(str(0x57c7ac));
            p[0] |= 0x10000000;
            r = input_dispatch(global_5b7e88_get(), 0x924, 1, 0);
            at(p, 0x44) = 0xb;
            at(p, 0x3c) = 0;
            return r;
        default:
            return ev < 0x40 ? evi - 4 : evi;
    }
}
RE_HOOK(0x4ebe80, c1m1d_event_4ebe80, "8b 44 24 0c 56 3d 00 08 00 00");

namespace {
// C1M1D Zustände 2 bis 10: Ereignis bit auslösen, wenn noch nicht gesetzt und Zeit +0x3c > 0x55c358 (eax wie im
// Original, FNSTSW-Wert als 0).
void c1m1d_step_event(int ctx, uint32_t* p, uint32_t bit, int& eax) {
    if (p[0] & bit) return;
    if (!(at<float>(p, 0x3c) > g_float_55c358)) {
        eax = 0;
        return;
    }
    eax = c1m1d_event_4ebe80(ctx, p, static_cast<int>(bit));
}

// Bei Bit 0x200000 im Stand f: Zeit +0x3c > limit -> c1m1d_stage_advance_4ec8c0, sonst bei Bit 0x400000 Ereignis ev.
void c1m1d_step_timeout(int ctx, uint32_t* p, uint32_t f, float limit, uint32_t ev, int& eax) {
    if (!(f & 0x200000)) return;
    if (at<float>(p, 0x3c) > limit) {
        eax = c1m1d_stage_advance_4ec8c0(ctx, p);
        return;
    }
    eax = 0;
    if (f & 0x400000) eax = c1m1d_event_4ebe80(ctx, p, static_cast<int>(ev));
}

// 0x4eb965: Gruppe konsistent -> Bit 22 setzen, sonst löschen; Rückgabe der neue Wert von *p.
int c1m1d_group_bit22(uint32_t* p, int group) {
    if (group_flag_800000_consistent_4ec850(group) == 1)
        p[0] |= 0x400000;
    else
        p[0] &= 0xffbfffff;
    return static_cast<int>(p[0]);
}

// 0x4ebdad: bei r == 1 Bit 22 setzen und *p liefern, sonst r.
int c1m1d_bit22_if_one(uint32_t* p, int r) {
    if (r != 1) return r;
    p[0] |= 0x400000;
    return static_cast<int>(p[0]);
}

// 0x4eba01: Bit 22 löschen, owner_flags3060 nehmen.
int c1m1d_clear_take(uint32_t* p) {
    p[0] &= 0xffbfffff;
    return owner_flags3060_take_4ae310();
}
}  // namespace

// C1M1D je Bild nach Zustand +0x44 (Sprungtabelle 0x4ebdd0, 0..10): Ereignisse über c1m1d_event_4ebe80 nach Zeit +0x3c,
// Trupps und Gruppenflags prüfen, Bit 22 in *p führen. Rückgabe wie EAX; FNSTSW-Werte in EAX hier 0.
// FUNCTION: STTA 0x4eb8a0
int __cdecl c1m1d_update_4eb8a0(int ctx, void* pv) {
    uint32_t* const p = static_cast<uint32_t*>(pv);
    const uint32_t state = at<uint32_t>(p, 0x44);
    int eax = 0;
    uint32_t f;
    switch (state) {
        case 0:
            return c1m1d_begin_mission_4ebe00(ctx, p);
        case 1:
            if (p[0] & 4) return 1;
            if (!(at<float>(p, 0x3c) > g_float_one)) return 0;
            return c1m1d_event_4ebe80(ctx, p, 4);
        case 2:
            eax = static_cast<int>(p[0] & 0xff);
            c1m1d_step_event(ctx, p, 0x8, eax);
            f = p[0];
            if (!(f & 0x8)) return eax;
            c1m1d_step_timeout(ctx, p, f, g_float_55c3f0, 0x10, eax);
            return c1m1d_group_bit22(p, 1);
        case 3:
            eax = static_cast<int>(p[0] & 0xff);
            c1m1d_step_event(ctx, p, 0x20, eax);
            f = p[0];
            if (!(f & 0x20)) return eax;
            c1m1d_step_timeout(ctx, p, f, g_float_55c3f0, 0x40, eax);
            if (group_flag_800000_consistent_4ec850(1) != 1) return c1m1d_clear_take(p);
            return c1m1d_bit22_if_one(p, owner_flags3060_test_4ae2e0(8));
        case 4:
            eax = static_cast<int>(p[0] & 0xff);
            c1m1d_step_event(ctx, p, 0x80, eax);
            f = p[0];
            if (!(f & 0x80)) return eax;
            c1m1d_step_timeout(ctx, p, f, g_float_55c3f0, 0x10, eax);
            return c1m1d_group_bit22(p, 2);
        case 5:
            eax = static_cast<int>(p[0]);
            c1m1d_step_event(ctx, p, 0x100, eax);
            f = p[0];
            if (!(f & 0x100)) return eax;
            c1m1d_step_timeout(ctx, p, f, g_float_55c3f0, 0x200, eax);
            if (group_flag_800000_consistent_4ec850(2) != 1) return c1m1d_clear_take(p);
            return c1m1d_bit22_if_one(p, owner_flags3060_test_4ae2e0(1));
        case 6:
        case 7:
            eax = static_cast<int>(p[0]);
            c1m1d_step_event(ctx, p, 0x400, eax);
            f = p[0];
            if (!(f & 0x400)) return eax;
            if (f & 0x200000) {
                if (at<float>(p, 0x3c) > g_float_55c3f0) {
                    eax = c1m1d_stage_advance_4ec8c0(ctx, p);
                } else {
                    eax = 0;
                    if ((f & 0x80000) && (f & 0x100000) && !(f & 0x800)) eax = c1m1d_event_4ebe80(ctx, p, 0x800);
                }
            }
            if (!(p[0] & 0x80000)) {
                eax = group_flag_800000_consistent_4ec850(1);
                if (eax == 1) {
                    eax = owner_flags3060_test_4ae2e0(1);
                    if (eax == 1) {
                        bt_log(str(0x57c748));
                        p[0] |= 0x80000;
                        eax = static_cast<int>(p[0]);
                    }
                }
            }
            if (p[0] & 0x100000) return eax;
            eax = group_flag_800000_consistent_4ec850(2);
            if (eax != 1) return eax;
            eax = owner_flags3060_test_4ae2e0(8);
            if (eax != 1) return eax;
            bt_log(str(0x57c734));
            p[0] |= 0x100000;
            return static_cast<int>(p[0]);
        case 8:
            eax = static_cast<int>(p[0]);
            c1m1d_step_event(ctx, p, 0x1000, eax);
            f = p[0];
            if (!(f & 0x1000)) return eax;
            c1m1d_step_timeout(ctx, p, f, g_float_55c3bc, 0x10, eax);
            p[0] &= 0xffbfffff;
            return c1m1d_bit22_if_one(p, three_units_in_rect_4ec5f0(p));
        case 9:
        case 10: {
            const uint32_t bit = state == 9 ? 0x2000 : 0x4000;
            eax = static_cast<int>(p[0]);
            c1m1d_step_event(ctx, p, bit, eax);
            f = p[0];
            if (!(f & bit)) return eax;
            c1m1d_step_timeout(ctx, p, f, g_float_55c3f0, state == 9 ? 0x40 : 0x8000, eax);
            if (three_units_flag_800000_4ec550(p) == 1)
                return c1m1d_bit22_if_one(p, owner_flags3060_test_4ae2e0(state == 9 ? 0x4000 : 4));
            p[0] &= 0xffbfffff;
            return static_cast<int>(p[0]);
        }
        default:
            return static_cast<int>(state);
    }
}
RE_HOOK(0x4eb8a0, c1m1d_update_4eb8a0, "56 8b 74 24 0c 57 8b 46 44");

// ---- Paket w18_3: C1M6-Ablauf
namespace {
auto* const timer_ms_add_e0_537530 = re::orig<void* __cdecl(int, int, int*, int)>(0x537530);
auto* const list_entry_set_flag20_4f9c70 = re::orig<int __cdecl(int)>(0x4f9c70);
auto* const list_entry_set_flag200_4f9cb0 = re::orig<int __cdecl(int, int)>(0x4f9cb0);
auto* const sound_stream_close_all_4f5230 = re::orig<void __cdecl()>(0x4f5230);
auto* const sound_play_dialogue_4f4c30 = re::orig<int __cdecl(int)>(0x4f4c30);
auto* const sample_stop_4f4c70 = re::orig<void __cdecl(int)>(0x4f4c70);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const table_value_not_positive_4f2cc0 = re::orig<int __cdecl(int)>(0x4f2cc0);
auto* const table_active_id_4f3350 = re::orig<int __cdecl()>(0x4f3350);
auto* const misscont_lock_rzone_4f3290 = re::orig<void __cdecl(uint8_t*)>(0x4f3290);
auto* const slot_default_ac_4b1650 = re::orig<int __cdecl(int)>(0x4b1650);
const float& g_float_55c564 = re::global<const float>(0x55c564);
const float& g_float_55c864 = re::global<const float>(0x55c864);
}  // namespace

// C1M6: Ablauf nach Zustand *p (0 bis 0x14, Sprungtabelle 0x4e3d14 aus der Exe gelesen). Je nach Bits in +0xc
// Zustandswechsel 0x4e3580, Timer +0x4c (15 s, 9 s, 23,3 s, 120 s, 20 s), Tabellenobjekte 0x51ba50 (+0x30 bis +0x44),
// Dialoge 0x4e3e10, Nachrichten 0x936, 0x93a, 0x93b, 0x93c; Zustand 0: Niederlage (0x924, 2), 0x13/0x14: Sieg nach
// Zeit +0xf8 (0x924, 1). Rückgabe 1 in den Zuständen 1 und 2, sonst 0.
// FUNCTION: STTA 0x4e35f0
int __cdecl fn_4e35f0(void* pv, int a) {
    uint8_t* const p = static_cast<uint8_t*>(pv);
    auto f = [p] { return at<uint32_t>(p, 0xc); };
    auto state = [pv, a](int s) { c1m6_change_state_4e3580(pv, s, a); };
    auto timer = [p, a](int ms) {
        if (at(p, 0x4c) == 0) at<void*>(p, 0x4c) = timer_ms_add_e0_537530(a, ms, nullptr, 0);
    };
    switch (at<uint32_t>(p, 0)) {
        case 0:
            if (!(f() & 0x200000)) {
                input_dispatch(global_5b7e88_get(), 0x924, 2, 0);
                at(p, 0) = at(p, 4);
                at<uint32_t>(p, 0xc) = f() | 0x200000;
            }
            return 0;
        case 1:
            at<uint8_t*>(p, 0x30) = table_instance_new_1f_51ba50(at(p, 0x14), 0, 0);
            state(2);
            return 1;
        case 2:
            if (f() & 1) state(3);
            return 1;
        case 3:
            if (f() & 2) {
                flag_40000_set_138_4e3e10(a, p, 0x579ed8);
                state(4);
            }
            return 0;
        case 4:
            if (f() & 0x8000) {
                state(5);
                return 0;
            }
            timer(15000);
            return 0;
        case 5:
            if (f() & 4) {
                list_entry_set_flag20_4f9c70(at(p, 0x12c));
                list_entry_set_flag200_4f9cb0(at(p, 0x12c), 1);
                flag_40000_set_138_4e3e10(a, p, 0x579f50);
                input_dispatch(global_5b7ec8_get(), 0x936, 0, 0);
                state(6);
            }
            if (f() & 8) {
                at<uint32_t>(p, 0xc) = f() | 0x400000;
                state(7);
            }
            if (f() & 0x20) {
                input_dispatch(global_5b7ec8_get(), 0x936, 0, 0);
                at<uint8_t*>(p, 0x38) = table_instance_new_1f_51ba50(at(p, 0x1c), at(p, 0x108), a);
                sound_stream_close_all_4f5230();
                sound_play_dialogue_4f4c30(0x9f);
                state(9);
            }
            if (f() & 0x80) {
                input_dispatch(global_5b7ec8_get(), 0x936, 0, 0);
                sample_stop_4f4c70(at(p, 0x118));
                at<uint8_t*>(p, 0x3c) = table_instance_new_1f_51ba50(at(p, 0x20), at(p, 0x10c), a);
                state(0xc);
            }
            return 0;
        case 6:
            if (f() & 8) {
                at<uint32_t>(p, 0xc) = f() | 0x400000;
                state(7);
            }
            [[fallthrough]];
        case 7:
            if (f() & 0x10) {
                at<uint32_t>(p, 0xc) = f() | 0x400000;
                flag_40000_set_138_4e3e10(a, p, 0x579f68);
                list_entry_set_flag20_4f9c70(at(p, 0x12c));
                list_entry_set_flag200_4f9cb0(at(p, 0x12c), 1);
                send_72b_4add70(locale_get_string(0x2b9), 1);
                state(8);
            }
            [[fallthrough]];
        case 8:
            if (f() & 0x20) {
                at<uint8_t*>(p, 0x38) = table_instance_new_1f_51ba50(at(p, 0x1c), at(p, 0x108), a);
                state(9);
                return 0;
            }
            if (f() & 0x80) {
                at<uint8_t*>(p, 0x3c) = table_instance_new_1f_51ba50(at(p, 0x20), at(p, 0x10c), a);
                state(0xc);
            }
            return 0;
        case 9:
            if (f() & 0x40) state(10);
            return 0;
        case 10:
            if (f() & 0x8000) {
                void* const u = at<void*>(p, 0x110);
                if (u) input_dispatch(at(u, 0xcc), 0x27f, 0, 0);
                at(p, 0x118) = sound_play_slot_plain_4f4870(0x9e, reinterpret_cast<const void*>(0x579e78));
                state(0xb);
                return 0;
            }
            timer(9000);
            return 0;
        case 0xb:
            if (f() & 0x80) {
                sample_stop_4f4c70(at(p, 0x118));
                at<uint8_t*>(p, 0x3c) = table_instance_new_1f_51ba50(at(p, 0x20), at(p, 0x10c), a);
                state(0xc);
            }
            return 0;
        case 0xc:
            if (f() & 0x100) state(0xd);
            return 0;
        case 0xd:
            if (f() & 0x8000) {
                input_dispatch(a, 0x93a, 0, 0);
                at(p, 0xf8) = 0;
                state(0xe);
                return 0;
            }
            timer(0x5b04);
            return 0;
        case 0xe:
            if (f() & 0x200) {
                flag_40000_set_138_4e3e10(a, p, 0x579f08);
                at(p, 0xf8) = 0;
                state(0xf);
                at<uint32_t>(p, 0xc) = f() & 0xffff7fffu;
                return 0;
            }
            if (f() & 0x10000) {
                flag_list_entries_41_4e3d70();  // Original übergibt (a, p), der Nachbau liest sie nicht
                flag_40000_set_138_4e3e10(a, p, 0x579f08);
                input_dispatch(a, 0x93b, 0, 0);
                state(0x10);
            }
            return 0;
        case 0xf:
            if (at<float>(p, 0xf8) > g_float_55c564) {
                send_1713_530c70(global_5b82c8_get(), 0x579f20);
                void* const u = send_11a_49ad60(at(p, 0xf0));
                if (u) input_dispatch(at(u, 0xcc), 0x277, 0x28, at(p, 0xf0));
                flag_list_entries_41_4e3d70();
                input_dispatch(a, 0x93b, 0, 0);
                state(0x10);
                return 0;
            }
            if (f() & 0x10000) {
                flag_list_entries_41_4e3d70();
                input_dispatch(a, 0x93b, 0, 0);
                state(0x10);
            }
            return 0;
        case 0x10:
            if (f() & 0x8000) {
                flag_40000_set_138_4e3e10(a, p, 0x579f38);
                at<uint32_t>(p, 0xc) = f() & 0xffff7fffu;
                table_entry_flag4_set_4f2d00(at(p, 0x13c));
                state(0x11);
                return 0;
            }
            timer(120000);
            return 0;
        case 0x11:
            if (f() & 0x8000) {
                if (table_value_not_positive_4f2cc0(at(p, 0x13c))) {
                    misscont_lock_rzone_4f3290(reinterpret_cast<uint8_t*>(table_active_id_4f3350()));
                    at<uint8_t*>(p, 0x40) = table_instance_new_1f_51ba50(at(p, 0x24), at(p, 0x108), a);
                    input_dispatch(a, 0x93c, 0, 0);
                    state(0x12);
                }
                return 0;
            }
            timer(20000);
            return 0;
        case 0x12:
            if (global_5b7e84_get()) {
                check_units_set_flag2000_4e3db0(a, p);
                const uint32_t v = f();
                if (v & 0x2000) {
                    if (!(v & 0x10000)) slot_default_ac_4b1650(global_5b7e90_field_94_4f0290());
                    at(p, 0xf8) = 0;
                    at<uint8_t*>(p, 0x44) = table_instance_new_1f_51ba50(at(p, 0x28), 0, 0);
                    state(0x13);
                    sound_stream_close_then_play_8_4f2350();
                }
            }
            return 0;
        case 0x13:
        case 0x14:
            if (at<float>(p, 0xf8) > g_float_55c864 && !(f() & 0x200000)) {
                input_dispatch(global_5b7e88_get(), 0x924, 1, 0);
                at<uint32_t>(p, 0xc) = f() | 0x200000;
            }
            return 0;
        default:
            return 0;
    }
}
RE_HOOK(0x4e35f0, fn_4e35f0, "56 8b 74 24 08 57 8b 06 83 f8 14");

// ---- Welle 19, Paket 2: große Funktionen als naked asm 1:1 ----
namespace {
auto* const camera_control_update_4f1c20 = re::orig<int __cdecl()>(0x4f1c20);
auto* const sample_free_by_mask_4f4590 = re::orig<void __cdecl(uint32_t)>(0x4f4590);
auto* const free_entries_and_self_51b960 = re::orig<int __cdecl(void*)>(0x51b960);
auto* const list_delete_by_key_4f9c20 = re::orig<int __cdecl(int)>(0x4f9c20);
auto* const timer_delete = re::orig<void __cdecl(void* timer)>(0x537560);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const vec4_normalize_53cd80 = re::orig<void __cdecl(float*)>(0x53cd80);
auto* const sound_buffer_get = re::orig<int __cdecl()>(0x4f4f20);
auto* const sound_init_block_4f4f40 = re::orig<int* __cdecl(int)>(0x4f4f40);
auto* const sound_table_597c80_by_mask_4f4550 = re::orig<int __cdecl(uint32_t)>(0x4f4550);
auto* const timer_add_537610 = re::orig<int __cdecl(void*, int, int, int)>(0x537610);
auto* const sound_stream_close_then_play_field_74_4f2330 = re::orig<int __cdecl()>(0x4f2330);
auto* const frame_stats_warmup = re::orig<void __cdecl()>(0x533f50);
auto* const field58_reset_4e8330 = re::orig<void* __cdecl(void* p)>(0x4e8330);
auto* const owner_flag80000_set_4ae340 = re::orig<int __cdecl(int)>(0x4ae340);
auto* const owner_flag28_bit7_4adea0 = re::orig<int __cdecl(int)>(0x4adea0);
auto* const owner_flag28_bit8_4aded0 = re::orig<int __cdecl(int)>(0x4aded0);
auto* const dispatch_737_d15_4ae0e0 = re::orig<int __cdecl(int)>(0x4ae0e0);
auto* const dispatch_738_then_723_4ae120 = re::orig<int __cdecl(int)>(0x4ae120);
auto* const dispatch_739_then_723_4ae140 = re::orig<int __cdecl(int)>(0x4ae140);
auto* const camera_control_end_4f1bc0 = re::orig<int __cdecl()>(0x4f1bc0);
}  // namespace

// C1M1A: Nachrichtenfunktion des Tabelleneintrags 0x05 (0x4e6ac0, Daten in self+0x2c -> +0x8): verzweigt nach msg
// (u. a. 8: Zeit +0x40/+0x5c weiterzählen und 0x4e7680; 1, 2, 0x913, 0x927 und weitere), Meldungen über bt_log.
// Rückgabe: EAX wie im Original.
// x87/Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur
// DS-Präfix und call über Zeiger).
// FUNCTION: STTA 0x4e6b20
__declspec(naked) int __cdecl c1m1a_message_4e6b20(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                   int /*a5*/) {
    __asm {
        push ebp
        mov ebp, esp
        and esp, 0xfffffff8
        sub esp, 0x14
        push ebx
        push esi
        push edi
        mov edi, dword ptr [ebp + 0x8]
        mov ebx, dword ptr [ebp + 0x14]
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [ebp + 0x10]
        cmp eax, 0x927
        ja L_4e7294
        cmp eax, 0x927
        jz L_4e7281
        cmp eax, 0x913
        ja L_4e715a
        jz L_4e6eb4
        dec eax
        jz L_4e6d62
        dec eax
        jz L_4e6ca4
        sub eax, 0x6
        jnz L_4e6d38
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x40]
        mov al, byte ptr [esi]
        xor edi, edi
        test al, 0x2
        fstp dword ptr [esi + 0x40]
        jz L_4e6bba
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x5c]
        fst dword ptr [esi + 0x5c]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_4e6bba
        push 0x57af50
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        and al, 0xfc
        mov dword ptr [esi + 0x5c], edi
        mov dword ptr [esi], eax
    L_4e6bba:
        mov ecx, dword ptr [ebp + 0x8]
        push esi
        push ecx
        call c1m1a_update_4e7680
        mov eax, dword ptr [esi]
        add esp, 0x8
        test eax, 0x20000000
        jz L_4e6bed
        push edi
        and eax, 0xdfffffff
        push 0x2
        push 0x924
        mov dword ptr [esi], eax
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4e6bed:
        call dword ptr [global_5b859c_addr]
        cmp eax, edi
        jz L_4e6c00
        test byte ptr [eax], 0x1
        jz L_4e6c00
        call dword ptr [camera_control_update_4f1c20]
    L_4e6c00:
        cmp dword ptr ds:[0x5b7b8c], edi
        jz L_4e6c69
        call dword ptr [global_5b7f18_get]
        mov esi, eax
        cmp esi, edi
        jz L_4e6c69
        fld dword ptr [esi + 0x20]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [esi + 0x1c]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [esi + 0x18]
        sub esp, 0x8
        fstp qword ptr [esp]
        push 0x57af38
        call dword ptr [bt_log]
        fld dword ptr [esi + 0x30]
        add esp, 0x14
        fstp qword ptr [esp]
        fld dword ptr [esi + 0x2c]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [esi + 0x28]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [esi + 0x24]
        sub esp, 0x8
        fstp qword ptr [esp]
        push 0x57af18
        call dword ptr [bt_log]
        add esp, 0x24
    L_4e6c69:
        mov eax, dword ptr ds:[0x5b7b90]
        mov ecx, dword ptr ds:[0x5b7b94]
        cmp eax, ecx
        jz L_4e6d38
        cmp eax, 0x1
        push 0x3f000000
        jnz L_4e6c8a
        push 0x1
        jmp L_4e6c8b
    L_4e6c8a:
        push edi
    L_4e6c8b:
        call dword ptr [send_1213_to_5b7ffc_52cf50]
        mov edx, dword ptr ds:[0x5b7b90]
        add esp, 0x8
        mov dword ptr ds:[0x5b7b94], edx
        jmp L_4e6d38
    L_4e6ca4:
        push 0x57af08
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x60]
        add esp, 0x4
        cmp eax, -0x1
        jz L_4e6cc2
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
    L_4e6cc2:
        push 0x4000000
        call dword ptr [sample_free_by_mask_4f4590]
        add esp, 0x4
        call dword ptr [sound_stream_close_all_4f5230]
        lea ebx, dword ptr [esi + 0x8]
        mov dword ptr [esp + 0x10], 0x2
        xor edi, edi
    L_4e6ce1:
        mov eax, dword ptr [ebx]
        cmp eax, edi
        jz L_4e6cf2
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [ebx], edi
    L_4e6cf2:
        mov eax, dword ptr [esp + 0x10]
        add ebx, 0x4
        dec eax
        mov dword ptr [esp + 0x10], eax
        jnz L_4e6ce1
        mov eax, dword ptr [esi + 0x54]
        cmp eax, -0x1
        jz L_4e6d11
        push eax
        call dword ptr [list_remove_by_key_494b10]
        add esp, 0x4
    L_4e6d11:
        mov eax, dword ptr [esi + 0x58]
        cmp eax, -0x1
        jz L_4e6d22
        push eax
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x4
    L_4e6d22:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, edi
        jz L_4e6d35
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x3c], edi
    L_4e6d35:
        mov ebx, dword ptr [ebp + 0x14]
    L_4e6d38:
        mov edx, dword ptr [ebp + 0x10]
        sub esp, 0xc
        mov eax, dword ptr [ebp + 0x18]
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [ebp + 0x8]
        mov dword ptr [ecx + 0x4], ebx
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [ebp + 0xc]
        push ecx
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
    L_4e6d62:
        push 0x57aef8
        call dword ptr [bt_log]
        mov ecx, 0x24
        xor eax, eax
        mov edi, esi
        push 0x56ddcc
        rep stosd
        xor edi, edi
        mov dword ptr [esi], edi
        mov dword ptr [esi + 0x4], edi
        mov dword ptr [esi + 0x18], edi
        mov dword ptr [esi + 0x1c], edi
        mov dword ptr [esi + 0x20], edi
        mov dword ptr [esi + 0x24], edi
        mov dword ptr [esi + 0x28], edi
        mov dword ptr [esi + 0x2c], edi
        mov dword ptr [esi + 0x30], edi
        mov dword ptr [esi + 0x34], edi
        mov dword ptr [esi + 0x38], edi
        mov eax, dword ptr ds:[0x5d20fc]
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0xc
        cmp eax, edi
        jz L_4e6dc2
        fld dword ptr [eax + 0x10]
        fstp dword ptr [esi + 0x30]
        fld dword ptr [eax + 0x14]
        fstp dword ptr [esi + 0x34]
        fld dword ptr [eax + 0x18]
        fstp dword ptr [esi + 0x38]
    L_4e6dc2:
        mov dword ptr [esi + 0x3c], edi
        mov dword ptr [esi + 0x40], edi
        mov dword ptr [esi + 0x44], edi
        mov dword ptr [esi + 0x48], edi
        mov dword ptr [esi + 0x50], 0xb
        mov dword ptr [esi + 0x4c], edi
        mov dword ptr [esi + 0x5c], edi
        mov dword ptr [esi + 0x60], 0xffffffff
        mov dword ptr [esi + 0x64], edi
        mov dword ptr [esi + 0x68], edi
        mov dword ptr [esi + 0x6c], edi
        mov ebx, 0x57a960
    L_4e6df0:
        push ebx
        call dword ptr [vec4_normalize_53cd80]
        add ebx, 0x10
        add esp, 0x4
        cmp ebx, 0x57a9b0
        jl L_4e6df0
        mov dword ptr [esi + 0x70], edi
        mov dword ptr [esi + 0x74], edi
        mov dword ptr [esi + 0x78], edi
        mov dword ptr [esi + 0x84], edi
        mov dword ptr [esi + 0x88], edi
        mov dword ptr [esi + 0x8c], edi
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x4000000
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        mov ecx, dword ptr [ebp + 0x8]
        push 0x1
        push edi
        push 0x1
        push ecx
        call dword ptr [timer_add_537610]
        mov dword ptr [esi + 0x3c], eax
        add esp, 0x18
        lea eax, dword ptr [esi + 0x8]
        mov ecx, 0x2
    L_4e6e50:
        mov dword ptr [eax + 0x8], edi
        mov dword ptr [eax], edi
        add eax, 0x4
        dec ecx
        jnz L_4e6e50
        push 0x57aedc
        call dword ptr [bt_log]
        call dword ptr [sound_stream_close_then_play_field_74_4f2330]
        call dword ptr [frame_stats_warmup]
        push esi
        call c1m1a_create_in_game_units_4e8190
        push esi
        call c1m1a_find_special_units_4e81b0
        push esi
        call c1m1a_init_event_icons_4e82f0
        push esi
        call dword ptr [field58_reset_4e8330]
        push 0x1
        call dword ptr [owner_flag80000_set_4ae340]
        push edi
        call dword ptr [owner_flag28_bit7_4adea0]
        push edi
        call dword ptr [owner_flag28_bit8_4aded0]
        push edi
        call dword ptr [dispatch_737_d15_4ae0e0]
        push edi
        call dword ptr [dispatch_738_then_723_4ae120]
        push edi
        call dword ptr [dispatch_739_then_723_4ae140]
        add esp, 0x2c
        jmp L_4e6d35
    L_4e6eb4:
        mov eax, dword ptr [ebp + 0x18]
        test eax, eax
        jnz L_4e6ec7
        mov eax, 0x1
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
    L_4e6ec7:
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4e6d38
        mov edx, dword ptr [ebp + 0x18]
        test dword ptr [edx + 0x18], 0x10000
        jz L_4e714e
        call dword ptr [send_11b_49adc0]
        test eax, eax
        jz L_4e714e
        mov eax, dword ptr [ebp + 0x18]
        mov ecx, dword ptr [eax + 0x10]
        mov eax, dword ptr [esi + 0x68]
        cmp ecx, eax
        jnz L_4e714e
        mov edx, dword ptr [ebp + 0x14]
        push 0x56ddb8
        lea edi, dword ptr [edx + 0x44]
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4e6f51
        cmp dword ptr [esi + 0x48], 0x2
        jnz L_4e714e
        mov eax, dword ptr [esi]
        test al, 0x8
        jnz L_4e714e
        test al, 0x4
        jz L_4e714e
        mov eax, dword ptr [ebp + 0x8]
        push 0x8
        push esi
        push eax
        call fn_4e7bd0
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
    L_4e6f51:
        push 0x56dd68
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4e6fb5
        mov eax, dword ptr [esi + 0x48]
        cmp eax, 0x2
        jz L_4e6f74
        cmp eax, 0xc
        jnz L_4e714e
    L_4e6f74:
        mov eax, dword ptr [esi]
        test al, 0x1
        jnz L_4e714e
        test eax, 0x20000
        jnz L_4e714e
        test al, 0x8
        jz L_4e714e
        mov ecx, dword ptr [ebp + 0x8]
        push 0x20000
        push esi
        push ecx
        call fn_4e7bd0
        push esi
        call c1m1a_next_objective_4e8710
        add esp, 0x10
        mov eax, 0x1
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
    L_4e6fb5:
        push 0x56fc4c
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4e7023
        test byte ptr [esi + 0x4], 0x1
        jz L_4e714e
        mov eax, dword ptr [esi + 0x48]
        cmp eax, 0x4
        jz L_4e6fe2
        cmp eax, 0xd
        jnz L_4e714e
    L_4e6fe2:
        mov eax, dword ptr [esi]
        test al, 0x1
        jnz L_4e714e
        test eax, 0x40000
        jnz L_4e714e
        test al, 0x10
        jz L_4e714e
        mov edx, dword ptr [ebp + 0x8]
        push 0x40000
        push esi
        push edx
        call fn_4e7bd0
        push esi
        call c1m1a_next_objective_4e8710
        add esp, 0x10
        mov eax, 0x1
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
    L_4e7023:
        push 0x56dd50
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4e7091
        test byte ptr [esi + 0x4], 0x2
        jz L_4e714e
        mov eax, dword ptr [esi + 0x48]
        cmp eax, 0x6
        jz L_4e7050
        cmp eax, 0xe
        jnz L_4e714e
    L_4e7050:
        mov eax, dword ptr [esi]
        test al, 0x1
        jnz L_4e714e
        test eax, 0x100000
        jnz L_4e714e
        test al, 0x20
        jz L_4e714e
        mov eax, dword ptr [ebp + 0x8]
        push 0x100000
        push esi
        push eax
        call fn_4e7bd0
        push esi
        call c1m1a_next_objective_4e8710
        add esp, 0x10
        mov eax, 0x1
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
    L_4e7091:
        push 0x56fc48
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4e70c9
        mov eax, dword ptr [esi + 0x4]
        test al, 0x4
        jz L_4e714e
        cmp dword ptr [esi + 0x48], 0x9
        jnz L_4e714e
        or al, 0x8
        mov dword ptr [esi + 0x4], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
    L_4e70c9:
        push 0x57aed4
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4e711b
        cmp dword ptr [esi + 0x48], 0x2
        jnz L_4e714e
        push 0x57aeac
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        and ah, 0x7f
        push 0x1
        push 0x1
        push 0x261
        mov dword ptr [esi], eax
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        mov eax, 0x1
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
    L_4e711b:
        push 0x57aea4
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4e714e
        cmp dword ptr [esi + 0x48], 0x2
        jnz L_4e714e
        push 0x57ae80
        call dword ptr [bt_log]
        push 0x1
        call dword ptr [obj_flag8_set_481270]
        mov eax, dword ptr [esi]
        add esp, 0x8
        or ah, 0x80
        mov dword ptr [esi], eax
    L_4e714e:
        pop edi
        pop esi
        mov eax, 0x1
        pop ebx
        mov esp, ebp
        pop ebp
        ret
    L_4e715a:
        sub eax, 0x915
        jz L_4e71ef
        sub eax, 0x5
        jz L_4e71dc
        sub eax, 0x2
        jnz L_4e6d38
        cmp dword ptr [ebp + 0x18], 0x1b
        jnz L_4e6d38
        cmp dword ptr [esi + 0x48], 0x8
        jnz L_4e6d38
        push ebx
        push 0x57ae60
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x8
        test ah, 0x40
        jnz L_4e71b2
        test al, 0x80
        jz L_4e71b2
        mov ecx, dword ptr [ebp + 0x8]
        push 0x4000
        push esi
        push ecx
        call fn_4e7bd0
        add esp, 0xc
    L_4e71b2:
        push esi
        call c1m1a_next_objective_4e8710
        mov edx, dword ptr [esi + 0x48]
        add esp, 0x4
        push 0x1
        push edx
        push 0x261
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        jmp L_4e6d38
    L_4e71dc:
        push ebx
        push 0x57ae38
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_4e6d38
    L_4e71ef:
        push 0x57ae20
        call dword ptr [bt_log]
        fld dword ptr [ebx + 0x8]
        push ecx
        fstp qword ptr [esp]
        fld dword ptr [ebx + 0x4]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [ebx]
        sub esp, 0x8
        fstp qword ptr [esp]
        push 0x57adf8
        call dword ptr [bt_log]
        mov eax, dword ptr [ebp + 0x18]
        add esp, 0x1c
        test eax, eax
        jz L_4e724c
        fld dword ptr [eax + 0x8]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [eax + 0x4]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [eax]
        sub esp, 0x8
        fstp qword ptr [esp]
        push 0x57add0
        call dword ptr [bt_log]
        add esp, 0x1c
    L_4e724c:
        lea eax, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x14], 0x0
        push eax
        push ebx
        push 0x57513c
        mov dword ptr [esp + 0x24], 0x3f800000
        mov dword ptr [esp + 0x28], 0x0
        call dword ptr [dispatch_133_497b60]
        add esp, 0xc
        call dword ptr [owner_flag28_set_send_733_4ae210]
        jmp L_4e6d38
    L_4e7281:
        push ebx
        push 0x57adb0
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_4e6d38
    L_4e7294:
        cmp eax, 0xc13
        ja L_4e735d
        jz L_4e7346
        sub eax, 0x931
        jz L_4e72f7
        sub eax, 0x8
        jz L_4e72de
        dec eax
        jnz L_4e6d38
        push 0x57ad98
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test eax, 0x10000
        jz L_4e6d38
        or eax, 0x40000000
        mov dword ptr [esi], eax
        jmp L_4e6d38
    L_4e72de:
        push 0x57ad84
        call dword ptr [bt_log]
        push esi
        push edi
        call reset_field74_after_4e8920_4e8d50
        add esp, 0xc
        jmp L_4e6d38
    L_4e72f7:
        push ebx
        push 0x57ad64
        call dword ptr [bt_log]
        add esp, 0x8
        cmp ebx, 0x2
        jnz L_4e6d38
        call dword ptr [global_5b859c_addr]
        push 0x40800000
        push 0x57a9a0
        push 0x57a950
        push 0x57a990
        push 0x57a944
        mov dword ptr [eax + 0x68], 0x3
        mov dword ptr [eax], 0xc0
        call dword ptr [camera_control_setup_4f18b0]
        add esp, 0x14
        jmp L_4e6d38
    L_4e7346:
        mov ecx, dword ptr [ebp + 0x18]
        push ecx
        push ebx
        push 0x57ad24
        call dword ptr [bt_log]
        add esp, 0xc
        jmp L_4e6d38
    L_4e735d:
        cmp eax, 0x1413
        jz L_4e7660
        cmp eax, 0x1717
        jnz L_4e6d38
        mov edx, dword ptr [ebp + 0x18]
        push ebx
        push edx
        push 0x57ace0
        call dword ptr [bt_log]
        add esp, 0xc
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4e6d38
        xor edi, edi
        cmp ebx, 0x57a728
        jnz L_4e73f7
        push 0x57acb4
        call dword ptr [bt_log]
        call dword ptr [camera_control_end_4f1bc0]
        mov eax, dword ptr [esi + 0x68]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x8
        cmp eax, edi
        jz L_4e73d0
        push edi
        push eax
        push 0x11f
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4e73d0:
        mov ecx, dword ptr ds:[0x57a900]
        push ecx
        push edi
        call dispatch_629_set_vec3_4e2440
        push esi
        call c1m1a_next_objective_4e8710
        mov eax, dword ptr [esi]
        add esp, 0xc
        or al, 0x2
        mov dword ptr [esi + 0x40], edi
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x5c], edi
        jmp L_4e6d38
    L_4e73f7:
        cmp ebx, 0x57a740
        jnz L_4e7436
        push 0x57ac88
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + 0x48]
        add esp, 0x4
        push 0x1
        push edx
        push 0x261
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        mov eax, dword ptr [esi]
        add esp, 0x8
        or al, 0x2
        mov dword ptr [esi + 0x5c], edi
        mov dword ptr [esi], eax
        jmp L_4e6d38
    L_4e7436:
        cmp ebx, 0x57a758
        jnz L_4e7463
        push 0x57ac58
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        or eax, 0x10000000
        mov dword ptr [esi + 0x44], edi
        mov dword ptr [esi], eax
        or al, 0x2
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x5c], edi
        jmp L_4e6d38
    L_4e7463:
        cmp ebx, 0x57a770
        jnz L_4e74b9
        push 0x57ac20
        call dword ptr [bt_log]
        mov eax, dword ptr ds:[0x57a910]
        push 0x1
        push eax
        call foreach_others_cb4e8850_4e8870
        mov ecx, dword ptr [esi + 0x48]
        add esp, 0xc
        push 0x1
        push ecx
    L_4e748b:
        push 0x261
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        mov eax, dword ptr [esi]
        add esp, 0x8
        or eax, 0x10000000
        mov dword ptr [esi + 0x44], edi
        mov dword ptr [esi], eax
        or al, 0x2
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x5c], edi
        jmp L_4e6d38
    L_4e74b9:
        cmp ebx, 0x57a788
        jnz L_4e74e4
        push 0x57abec
        call dword ptr [bt_log]
        mov edx, dword ptr ds:[0x57a914]
        push 0x1
        push edx
        call foreach_others_cb4e8850_4e8870
        mov eax, dword ptr [esi + 0x48]
        add esp, 0xc
        push 0x1
        push eax
        jmp L_4e748b
    L_4e74e4:
        cmp ebx, 0x57a7a0
        jnz L_4e751d
        push 0x57abb4
        call dword ptr [bt_log]
        push esi
        call c1m1a_open_bug_cage_4e8610
        call foreach_others_cb4e8850_1_4e8820
        mov ecx, dword ptr ds:[0x57a918]
        push 0x1
        push ecx
        call foreach_others_cb4e8850_4e8870
        mov edx, dword ptr [esi + 0x48]
        add esp, 0x10
        push 0x1
        push edx
        jmp L_4e748b
    L_4e751d:
        cmp ebx, 0x57a7b8
        jnz L_4e755f
        push 0x57ab68
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test eax, 0x80000000
        jnz L_4e7652
        mov eax, dword ptr [ebp + 0x8]
        push 0x80000000
        push esi
        push eax
        call fn_4e7bd0
        mov eax, dword ptr [esi]
        add esp, 0xc
        or al, 0x2
        mov dword ptr [esi + 0x5c], edi
        mov dword ptr [esi], eax
        jmp L_4e6d38
    L_4e755f:
        cmp ebx, 0x57a7d0
        jnz L_4e7571
        push 0x57ab38
        jmp L_4e764a
    L_4e7571:
        cmp ebx, 0x57a7e8
        jnz L_4e7583
        push 0x57ab04
        jmp L_4e764a
    L_4e7583:
        cmp ebx, 0x57a800
        jnz L_4e75d0
        push 0x57aac4
        call dword ptr [bt_log]
        mov ecx, dword ptr [ebp + 0x8]
        push esi
        push ecx
    L_4e759a:
        call fn_4e8920
        mov eax, dword ptr [esi]
        add esp, 0xc
        test eax, 0x4000000
        jz L_4e7652
        push edi
        push 0x2c
        push esi
        call send_23b_to_computer_type_4e8ae0
        mov eax, dword ptr [esi]
        add esp, 0xc
        and eax, 0xfbffffff
        mov dword ptr [esi + 0x5c], edi
        mov dword ptr [esi], eax
        or al, 0x2
        mov dword ptr [esi], eax
        jmp L_4e6d38
    L_4e75d0:
        cmp ebx, 0x57a818
        jnz L_4e75e9
        push 0x57aa7c
        call dword ptr [bt_log]
        mov edx, dword ptr [ebp + 0x8]
        push esi
        push edx
        jmp L_4e759a
    L_4e75e9:
        cmp ebx, 0x57a830
        jnz L_4e763d
        push 0x57aa2c
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test eax, 0x4000000
        jz L_4e761c
        push edi
        push 0x2c
        push esi
        call send_23b_to_computer_type_4e8ae0
        mov eax, dword ptr [esi]
        add esp, 0xc
        and eax, 0xfbffffff
        mov dword ptr [esi], eax
    L_4e761c:
        mov edx, dword ptr [esi]
        push esi
        or edx, 0x20000000
        mov dword ptr [esi], edx
        call c1m1a_halt_mission_4e8d70
        mov eax, dword ptr [esi]
        add esp, 0x4
        or al, 0x2
        mov dword ptr [esi + 0x5c], edi
        mov dword ptr [esi], eax
        jmp L_4e6d38
    L_4e763d:
        cmp ebx, 0x57a848
        jnz L_4e7652
        push 0x57aa00
    L_4e764a:
        call dword ptr [bt_log]
        add esp, 0x4
    L_4e7652:
        mov eax, dword ptr [esi]
        mov dword ptr [esi + 0x5c], edi
        or al, 0x2
        mov dword ptr [esi], eax
        jmp L_4e6d38
    L_4e7660:
        mov eax, dword ptr [ebp + 0x18]
        push eax
        push ebx
        push 0x57a9d0
        call dword ptr [bt_log]
        add esp, 0xc
        jmp L_4e6d38
    }
}
RE_HOOK(0x4e6b20, c1m1a_message_4e6b20, "55 8b ec 83 e4 f8 83 ec 14");

// ---- Welle 21, Paket 0: Funktionen mit Sprungtabellen als naked asm 1:1 ----
namespace {
auto* const sound_get_volume_4f9dd0 = re::orig<double __cdecl()>(0x4f9dd0);
}  // namespace

// Ablauf c1m1b nach Zustand p+0xc4 (Tabelle 0x4e991c): 0 Start (0x4e9760), 1 Lautstärkeschwellen 0x55c8f8/f0/e8 je
// einmal melden (0x4e9980), 2 Abschluss bei Flag 0x80, 4 Text 0x276 zeigen und Zustand 3. Rückgabe: EAX wie im
// Original. Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur
// DS-Präfix, call über Zeiger bzw. direkt und Sprungtabellen als cmp/je-Kette).
// FUNCTION: STTA 0x4e9810
__declspec(naked) int __cdecl c1m1b_state_step_4e9810(int /*ctx*/, void* /*p*/) {
    __asm {
        push esi
        mov esi, dword ptr [esp + 0xc]
        mov eax, dword ptr [esi + 0xc4]
        cmp eax, 0x4
        ja L_4e9917
        cmp eax, 0
        je L_4e982b
        cmp eax, 1
        je L_4e983b
        cmp eax, 2
        je L_4e98ff
        cmp eax, 3
        je L_4e9917
        cmp eax, 4
        je L_4e98c9
        int 3  // Sprungtabelle 0x4e991c (5 Einträge), eax vorher geprüft
    L_4e982b:
        mov eax, dword ptr [esp + 0x8]
        push esi
        push eax
        call c1m1b_launch_v_start_4e9760
        add esp, 0x8
        pop esi
        ret
    L_4e983b:
        call dword ptr [sound_get_volume_4f9dd0]
        fst dword ptr [esp + 0x8]
        fcomp qword ptr ds:[0x55c8f8]
        fnstsw ax
        test ah, 0x41
        jz L_4e986d
        mov eax, dword ptr [esi + 0x6c]
        test eax, eax
        jnz L_4e986d
        push 0x57b4d0
        push esi
        mov dword ptr [esi + 0x6c], 0x1
        call set_flag1_send_1713_4e9980
        add esp, 0x8
    L_4e986d:
        fld dword ptr [esp + 0x8]
        fcomp qword ptr ds:[0x55c8f0]
        fnstsw ax
        test ah, 0x41
        jz L_4e989a
        mov eax, dword ptr [esi + 0x70]
        test eax, eax
        jnz L_4e989a
        push 0x57b4e8
        push esi
        mov dword ptr [esi + 0x70], 0x1
        call set_flag1_send_1713_4e9980
        add esp, 0x8
    L_4e989a:
        fld dword ptr [esp + 0x8]
        fcomp qword ptr ds:[0x55c8e8]
        fnstsw ax
        test ah, 0x41
        jz L_4e9917
        mov eax, dword ptr [esi + 0x74]
        test eax, eax
        jnz L_4e9917
        push 0x57b500
        push esi
        mov dword ptr [esi + 0x74], 0x1
        call set_flag1_send_1713_4e9980
        add esp, 0x8
        pop esi
        ret
    L_4e98c9:
        push 0x276
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        add esp, 0x8
        push 0x0
        push 0x2
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0xc4], 0x3
        pop esi
        ret
    L_4e98ff:
        test byte ptr [esi], 0x80
        jz L_4e9917
        mov ecx, dword ptr [esp + 0x8]
        push 0x80
        push esi
        push ecx
        call c1m1b_mission_completed_4e9930
        add esp, 0xc
    L_4e9917:
        pop esi
        ret
    }
}
RE_HOOK(0x4e9810, c1m1b_state_step_4e9810, "56 8b 74 24 0c 8b 86 c4 00 00 00");

// c1m1d: Ereignis für Stufe p[0x1b] (0x10000/0x20000/0x40000), Stufe erhöhen, unter 2 je nach p[0x11] (Tabelle
// 0x4ec9a4) ein Flagbit in p[0] löschen; p[0xf] = 0. Rückgabe: EAX wie im Original.
// Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix,
// call über Zeiger bzw. direkt und Sprungtabellen als cmp/je-Kette).
// FUNCTION: STTA 0x4ec8c0
__declspec(naked) int __cdecl c1m1d_stage_advance_4ec8c0(int, void*) {
    __asm {
        push esi
        call dword ptr [owner_flags3060_take_4ae310]
        mov esi, dword ptr [esp + 0xc]
        mov eax, dword ptr [esi + 0x6c]
        sub eax, 0x0
        jz L_4ec8f2
        dec eax
        jz L_4ec8e5
        dec eax
        jnz L_4ec905
        mov eax, dword ptr [esp + 0x8]
        push 0x40000
        push esi
        push eax
        jmp L_4ec8fd
    L_4ec8e5:
        mov ecx, dword ptr [esp + 0x8]
        push 0x20000
        push esi
        push ecx
        jmp L_4ec8fd
    L_4ec8f2:
        mov edx, dword ptr [esp + 0x8]
        push 0x10000
        push esi
        push edx
    L_4ec8fd:
        call c1m1d_event_4ebe80
        add esp, 0xc
    L_4ec905:
        mov eax, dword ptr [esi + 0x6c]
        cmp eax, 0x2
        lea ecx, dword ptr [eax + 0x1]
        mov dword ptr [esi + 0x6c], ecx
        jnc L_4ec998
        mov ecx, dword ptr [esi + 0x44]
        mov eax, dword ptr [esi]
        add ecx, -0x2
        and eax, 0xff9fffff
        cmp ecx, 0x8
        mov dword ptr [esi], eax
        ja L_4ec998
        cmp ecx, 0
        je L_4ec932
        cmp ecx, 1
        je L_4ec93f
        cmp ecx, 2
        je L_4ec94c
        cmp ecx, 3
        je L_4ec959
        cmp ecx, 4
        je L_4ec967
        cmp ecx, 5
        je L_4ec967
        cmp ecx, 6
        je L_4ec977
        cmp ecx, 7
        je L_4ec985
        cmp ecx, 8
        je L_4ec993
        int 3  // Sprungtabelle 0x4ec9a4 (9 Einträge), ecx vorher geprüft
    L_4ec932:
        and al, 0xf7
        mov dword ptr [esi + 0x3c], 0x0
        mov dword ptr [esi], eax
        pop esi
        ret
    L_4ec93f:
        and al, 0xdf
        mov dword ptr [esi + 0x3c], 0x0
        mov dword ptr [esi], eax
        pop esi
        ret
    L_4ec94c:
        and al, 0x7f
        mov dword ptr [esi + 0x3c], 0x0
        mov dword ptr [esi], eax
        pop esi
        ret
    L_4ec959:
        and ah, 0xfe
        mov dword ptr [esi + 0x3c], 0x0
        mov dword ptr [esi], eax
        pop esi
        ret
    L_4ec967:
        and eax, 0xffe7fbff
        mov dword ptr [esi + 0x3c], 0x0
        mov dword ptr [esi], eax
        pop esi
        ret
    L_4ec977:
        and ah, 0xef
        mov dword ptr [esi + 0x3c], 0x0
        mov dword ptr [esi], eax
        pop esi
        ret
    L_4ec985:
        and ah, 0xdf
        mov dword ptr [esi + 0x3c], 0x0
        mov dword ptr [esi], eax
        pop esi
        ret
    L_4ec993:
        and ah, 0xbf
        mov dword ptr [esi], eax
    L_4ec998:
        mov dword ptr [esi + 0x3c], 0x0
        pop esi
        ret
    }
}
RE_HOOK(0x4ec8c0, c1m1d_stage_advance_4ec8c0, "56 e8 4a 1a fc ff 8b 74 24 0c");
