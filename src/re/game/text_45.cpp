// Nachbauten aus dem Adressbereich 0x450000 bis 0x45ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
}  // namespace

// FUNCTION: STTA 0x452650
int __cdecl obj_mark_flag40_452650(int* p) {
    int q = p[1];
    if (!q) return 0;
    p[0] = 0;
    at<uint32_t>(reinterpret_cast<void*>(q), 0xc) |= 0x40;
    return 1;
}
RE_HOOK(0x452650, obj_mark_flag40_452650, "8b 4c 24 04 8b 41 04");

// Drei Werte (12 Byte) von q nach p+0x14 kopieren.
// FUNCTION: STTA 0x4554b0
int __cdecl copy_vec3_to_14_4554b0(void* p, const int* q) {
    int* d = &at<int>(p, 0x14);
    d[0] = q[0];
    d[1] = q[1];
    d[2] = q[2];
    return 1;
}
RE_HOOK(0x4554b0, copy_vec3_to_14_4554b0, "8b 44 24 04 8b 4c 24 08");

// FUNCTION: STTA 0x4592c0
int __cdecl reset_fields_4592c0(void* p) {
    at<int>(p, 0x24) = 0;
    at<int>(p, 0x2c) = 0;
    at<int>(p, 0) = 0;
    at<uint32_t>(p, 0x3c) = 0x3f800000;  // 1.0f
    at<int>(p, 0x18) = 0;
    return 1;
}
RE_HOOK(0x4592c0, reset_fields_4592c0, "8b 44 24 04 33 c9");

// Wert je Kennung: 0x28 (0xd bis 0xf, 0x12, 0x13, 0x17, 0x1a), 0x14 (0x10, 0x11, 0x14, 0x18, 0x1b), sonst 0.
// FUNCTION: STTA 0x453770
int __cdecl id_value_453770(int id) {
    switch (id) {
        case 0xd: case 0xe: case 0xf: case 0x12: case 0x13: case 0x17: case 0x1a:
            return 0x28;
        case 0x10: case 0x11: case 0x14: case 0x18: case 0x1b:
            return 0x14;
        default:
            return 0;
    }
}
RE_HOOK(0x453770, id_value_453770, "8b 44 24 04 83 c0 f3 83 f8 0e");

// Skalarprodukt (a - c) * b >= Konstante bei 0x55c324 (x87 bitgleich; NaN ergibt 0).
// FUNCTION: STTA 0x45b210
__declspec(naked) int __cdecl dot_ge_45b210(const float* a, const float* b, const float* c) {
    __asm {
        mov eax, [esp + 4]
        mov ecx, [esp + 0xc]
        mov edx, [esp + 8]
        fld dword ptr [eax + 8]
        fsub dword ptr [ecx + 8]
        fmul dword ptr [edx + 8]
        fld dword ptr [eax + 4]
        fsub dword ptr [ecx + 4]
        fmul dword ptr [edx + 4]
        faddp st(1), st(0)
        fld dword ptr [eax]
        fsub dword ptr [ecx]
        fmul dword ptr [edx]
        faddp st(1), st(0)
        mov eax, 0x55c324
        fcomp dword ptr [eax]
        fnstsw ax
        test ah, 1
        jnz Lzero
        mov eax, 1
        ret
    Lzero:
        xor eax, eax
        ret
    }
}
RE_HOOK(0x45b210, dot_ge_45b210, "8b 44 24 04 8b 4c 24 0c 8b 54 24 08");

// Id aus q+0x10 in die Liste (bis 15 Einträge, Zähler +0x7c, Id-Feld ab +4, Zusatzfeld ab +0x40) aufnehmen.
// 0, wenn die Id schon drin ist, sonst 1 (auch wenn die Liste voll ist).
// FUNCTION: STTA 0x45b4a0
int __cdecl id_list_add_45b4a0(void* p, void* q) {
    int n = at<int>(p, 0x7c);
    int key = at<int>(q, 0x10);
    for (int i = 0; i < n; i++) {
        if (at<int>(p, 4 + i * 4) == key) return 0;
    }
    if (n < 15) {
        at<int>(p, 4 + n * 4) = key;
        at<int>(p, 0x40 + at<int>(p, 0x7c) * 4) = 0;
        at<int>(p, 0x7c) = at<int>(p, 0x7c) + 1;
    }
    return 1;
}
RE_HOOK(0x45b4a0, id_list_add_45b4a0, "8b 44 24 04 53 8b 5c 24 0c");

namespace {
auto* const list_delete_safe = re::orig<int __cdecl(void*)>(0x539000);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
const float& g_volume_min = re::global<const float>(0x55c324);
const float& g_float_55c340 = re::global<const float>(0x55c340);
uint8_t* bytes_at(void* p, int offset) { return static_cast<uint8_t*>(p) + offset; }
}  // namespace

// Grundwert: Tabelleneintrag (g_spw_types bei 0x869d24, 0x60 Byte je Art, Art aus dem ersten Knoten der Liste +0x30,
// Feld +0x44) mal Konstante 0x55c4e0, ohne Knoten 10.0; je nach Typ (+0x1c) noch mal eine weitere Konstante
// (0xd, 0x12, 0x18: 0x55c398; 0x10: 0x55c5f0; 0x11: 0x55c5ec; 0x13: 0x55c3f4; 0x14: 0x55c354). Rückgabe in ST0.
// FUNCTION: STTA 0x4536a0
__declspec(naked) float __cdecl base_value_4536a0(void* p) {
    __asm {
        push ecx
        push esi
        mov esi, [esp + 0xc]
        mov dword ptr [esp + 4], 0x41200000
        lea eax, [esi + 0x30]
        push eax
        mov eax, 0x53c140
        call eax
        add esp, 4
        test eax, eax
        jz Lnone
        mov ecx, [eax + 8]
        mov eax, [ecx + 0x14]
        lea edx, [eax + eax * 2]
        mov eax, dword ptr ds:[0x869d24]
        shl edx, 5
        fld dword ptr [edx + eax + 0x44]
        fmul dword ptr ds:[0x55c4e0]
        jmp Lswitch
    Lnone:
        fld dword ptr [esp + 4]
    Lswitch:
        mov eax, [esi + 0x1c]
        pop esi
        add eax, -0xd
        cmp eax, 0xb
        ja Lend
        test eax, eax
        jz Lc398
        cmp eax, 3
        je Lc5f0
        cmp eax, 4
        je Lc5ec
        cmp eax, 5
        je Lc398
        cmp eax, 6
        je Lc3f4
        cmp eax, 7
        je Lc354
        cmp eax, 0xb
        je Lc398
        pop ecx
        ret
    Lc3f4:
        fmul dword ptr ds:[0x55c3f4]
        pop ecx
        ret
    Lc5f0:
        fmul dword ptr ds:[0x55c5f0]
        pop ecx
        ret
    Lc5ec:
        fmul dword ptr ds:[0x55c5ec]
        pop ecx
        ret
    Lc354:
        fmul dword ptr ds:[0x55c354]
        pop ecx
        ret
    Lc398:
        fmul dword ptr ds:[0x55c398]
    Lend:
        pop ecx
        ret
    }
}
RE_HOOK(0x4536a0, base_value_4536a0, "51 56 8b 74 24 0c c7 44 24 04 00 00 20 41");

// 10 Slots ab +0x18 (je 0x28 Byte): bei gesetztem Bit 0 in +0xc und Wert (+0) >= Untergrenze den Wert um die Frame-Zeit
// senken; erreicht er die Untergrenze, Slot freigeben (+0xc = 0, Zähler +0x198 senken, Liste +0x10 löschen).
// FUNCTION: STTA 0x453a90
void __cdecl slots_fade_453a90(void* p) {
    const float dt = frame_seconds_get();
    uint8_t* slot = bytes_at(p, 0x18);
    for (int i = 0; i < 10; ++i, slot += 0x28) {
        if ((at<uint8_t>(slot, 0xc) & 1) == 0) continue;
        const float v = at<float>(slot, 0);
        if (!(v >= g_volume_min)) continue;
        const float nv = v - dt;
        at<float>(slot, 0) = nv;
        if (nv > g_volume_min) continue;
        at<int>(slot, 0xc) = 0;
        at<int>(p, 0x198) -= 1;
        void* list = at<void*>(slot, 0x10);
        if (list) {
            list_delete_safe(list);
            at<void*>(slot, 0x10) = nullptr;
        }
    }
}
RE_HOOK(0x453a90, slots_fade_453a90, "51 53 55 56 57 e8 66 04 0e 00");

// Bits der Maske *flags löschen, wenn der Zustand in a sie überflüssig macht: Bit 0 und 4 immer; Bit 1 bei +0x80 == 1;
// Bit 6 bei +0x5c == 1; Bit 3 bei +0x2c == +0x24; Bit 5 bei +0 == 0; Bit 8 bei g_volume_min < +0x3c < +0x4.
// FUNCTION: STTA 0x458f50
void __cdecl flags_clear_458f50(void* a, uint32_t* flags) {
    *flags &= ~0x11u;
    if ((*flags & 2) && at<int>(a, 0x80) == 1) *flags &= ~2u;
    if ((*flags & 0x40) && at<int>(a, 0x5c) == 1) *flags &= ~0x40u;
    if ((*flags & 8) && at<int>(a, 0x2c) == at<int>(a, 0x24)) *flags &= ~8u;
    if ((*flags & 0x20) && at<int>(a, 0) == 0) *flags &= ~0x20u;
    if ((*flags & 0x100) && at<float>(a, 0x3c) > g_volume_min && at<float>(a, 4) > at<float>(a, 0x3c)) {
        *flags &= ~0x100u;
    }
}
RE_HOOK(0x458f50, flags_clear_458f50, "8b 4c 24 08 ba 01 00 00 00 8b 01");

// Drehung aus dem Vektor v (x, y) berechnen: Winkel = atan2(-x, y) mal Konstante 0x55c308 plus 0x55c338, Sinus und
// Kosinus nach +0x2c/+0x30 des Eintrags base[0xf4/4 + index], +0x24/+0x28 = 0. x87 bitgleich.
// FUNCTION: STTA 0x45b190
__declspec(naked) void __cdecl dir_sincos_set_45b190(void* base, int index, float* v) {
    __asm {
        mov eax, [esp + 0xc]
        push ebx
        push esi
        push edi
        mov ecx, [eax + 4]
        fld dword ptr [eax]
        push ecx
        push ecx
        fchs
        fstp dword ptr [esp]
        mov eax, 0x53c590
        call eax
        fmul dword ptr ds:[0x55c308]
        mov esi, [esp + 0x18]
        mov edi, [esp + 0x1c]
        xor eax, eax
        fadd dword ptr ds:[0x55c338]
        mov edx, [esi + edi * 4 + 0xf4]
        mov [edx + 0x24], eax
        mov ecx, [esi + edi * 4 + 0xf4]
        fstp dword ptr [esp + 0x20]
        mov ebx, [esp + 0x20]
        mov [ecx + 0x28], eax
        push ebx
        mov eax, 0x53c9e0
        call eax
        mov edx, [esi + edi * 4 + 0xf4]
        push ebx
        fstp dword ptr [edx + 0x2c]
        mov eax, 0x53c9d0
        call eax
        mov eax, [esi + edi * 4 + 0xf4]
        add esp, 0x10
        fstp dword ptr [eax + 0x30]
        pop edi
        pop esi
        pop ebx
        ret
    }
}
RE_HOOK(0x45b190, dir_sincos_set_45b190, "8b 44 24 0c 53 56 57 8b 48 04 d9 00");

// Zeiten ab +0x40 (Zähler +0x7c) um die Frame-Zeit erhöhen; Einträge über der Konstante 0x55c340 entfernen und die
// folgenden in beiden Tabellen (+0 und +0x40) nachrücken lassen.
// FUNCTION: STTA 0x45b500
void __cdecl timers_age_45b500(void* p) {
    const float dt = frame_seconds_avg();
    if (at<int>(p, 0x7c) <= 0) return;
    int i = 1;
    uint8_t* e = bytes_at(p, 0x40);
    do {
        const float v = dt + at<float>(e, 0);
        at<float>(e, 0) = v;
        if (!(v > g_float_55c340)) {
            e += 4;
            ++i;
        } else {
            int j = i;
            if (i < at<int>(p, 0x7c)) {
                uint8_t* c = e + 4;
                do {
                    if (j > 0) {
                        at<int>(c, -0x40) = at<int>(c, -0x3c);
                        at<int>(c, -4) = at<int>(c, 0);
                    }
                    ++j;
                    c += 4;
                } while (j < at<int>(p, 0x7c));
            }
            at<int>(p, 0x7c) -= 1;
        }
    } while (i - 1 < at<int>(p, 0x7c));
}
RE_HOOK(0x45b500, timers_age_45b500, "51 e8 0a 8a 0d 00 8b 54 24 08");

// Abstand p->+0x20/24/28 zu p->+8/c/10 mal Konstante 0x55c604 nach +0x26c; +0x268 = 0x55c30c / Abstand, bei Abstand gleich g_volume_min (auch NaN) 1000.0.
// FUNCTION: STTA 0x455ae0
__declspec(naked) int __cdecl dist_inv_set_455ae0(void* p) {
    __asm {
        push esi
        mov esi, dword ptr [esp + 0x8]
        push ecx
        fld dword ptr [esi + 0x20]
        fsub dword ptr [esi + 0x8]
        fld dword ptr [esi + 0x24]
        fsub dword ptr [esi + 0xc]
        fld dword ptr [esi + 0x28]
        fsub dword ptr [esi + 0x10]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st(0)
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st(0)
        fstp dword ptr [esp]
        fstp st(0)
        fstp st(0)
        fstp st(0)
        mov eax, 0x53c9f0
        call eax
        fmul dword ptr ds:[0x55c604]
        add esp, 0x4
        fcom dword ptr ds:[0x55c324]
        fst dword ptr [esi + 0x26c]
        fnstsw ax
        test ah, 0x40
        jnz L455b44
        fld dword ptr ds:[0x55c30c]
        fdiv st(0), st(1)
        fstp dword ptr [esi + 0x268]
        pop esi
        fstp st(0)
        ret
    L455b44:
        mov dword ptr [esi + 0x268], 0x447a0000
        pop esi
        fstp st(0)
        ret
    }
}
RE_HOOK(0x455ae0, dist_inv_set_455ae0, "56 8b 74 24 08 51 d9 46 20 d8 66 08");

// Wurfbahn zum Ziel target: Start = Position des Objekts *p (+0x20..0x28), Dauer +0x1c, Geschwindigkeit +0x2c..0x34.
// FUNCTION: STTA 0x4561e0
__declspec(naked) int __cdecl launch_init_4561e0(int* p, const float* target) {
    __asm {
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x10]
        push edi
        mov edi, dword ptr [esp + 0x18]
        xor eax, eax
        push ecx
        mov dword ptr [esi + 0x18], eax
        mov dword ptr [esi + 0x44], eax
        mov eax, dword ptr [esi]
        fld dword ptr [edi]
        fsub dword ptr [eax + 0x20]
        fld dword ptr [edi + 0x4]
        fsub dword ptr [eax + 0x24]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st(0)
        fstp dword ptr [esp]
        fstp st(0)
        fstp st(0)
        mov eax, 0x53c9f0
        call eax
        mov eax, dword ptr [esi]
        lea ecx, [esi + 0x20]
        add eax, 0x20
        mov ebx, ecx
        mov edx, eax
        add esp, 0x4
        mov ebp, dword ptr [edx]
        mov dword ptr [ebx], ebp
        mov ebp, dword ptr [edx + 0x4]
        mov dword ptr [ebx + 0x4], ebp
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [ebx + 0x8], edx
        mov ebx, dword ptr [eax]
        fmul dword ptr ds:[0x55c3d4]
        lea edx, [esi + 0x38]
        mov dword ptr [esi + 0x38], ebx
        mov ebx, dword ptr [eax + 0x4]
        mov dword ptr [edx + 0x4], ebx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [edx + 0x8], eax
        fld dword ptr [edi]
        fsub dword ptr [ecx]
        fdiv st(0), st(1)
        fstp dword ptr [esi + 0x2c]
        fld dword ptr [edi + 0x4]
        fsub dword ptr [esi + 0x24]
        fdiv st(0), st(1)
        fstp dword ptr [esi + 0x30]
        fld dword ptr [edi + 0x8]
        fsub dword ptr [esi + 0x28]
        pop edi
        fdiv st(0), st(1)
        fld st(1)
        fmul dword ptr ds:[0x55c60c]
        fsubp st(1), st(0)
        fstp dword ptr [esi + 0x34]
        fstp dword ptr [esi + 0x1c]
        pop esi
        pop ebp
        pop ebx
        ret
    }
}
RE_HOOK(0x4561e0, launch_init_4561e0, "53 55 56 8b 74 24 10 57 8b 7c 24 18");

// Listen-Callback: merkt in ctx den Eintrag mit dem kleinsten Abstandsquadrat unter der Schwelle ctx[1]; liefert immer 1.
// FUNCTION: STTA 0x45c700
__declspec(naked) int __cdecl nearest_unit_cb_45c700(int, void* e, int* ctx) {
    __asm {
        push esi
        mov esi, dword ptr [esp + 0x10]
        mov edx, dword ptr [esp + 0xc]
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ecx]
        cmp edx, dword ptr [eax + 0xf8]
        jz L45c79c
        mov eax, dword ptr [edx + 0x18]
        test al, 0xc8
        jnz L45c79c
        test ah, 0x40
        jnz L45c79c
        fld dword ptr [edx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L45c79c
        xor eax, eax
        add ecx, 0x30
    L45c73d:
        cmp edx, dword ptr [ecx]
        jz L45c79c
        inc eax
        add ecx, 0x4
        cmp eax, 0x4
        jl L45c73d
        fld dword ptr [edx + 0x20]
        fsub dword ptr [esi + 0x8]
        fld dword ptr [edx + 0x24]
        fsub dword ptr [esi + 0xc]
        fld dword ptr [edx + 0x28]
        fsub dword ptr [esi + 0x10]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st(0)
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st(0)
        fstp st(3)
        fstp st(0)
        fstp st(0)
        fcom dword ptr [esi + 0x4]
        fnstsw ax
        test ah, 0x41
        jz L45c79a
        mov eax, dword ptr [esi + 0x14]
        test eax, eax
        jz L45c78d
        fcom dword ptr [esi + 0x18]
        fnstsw ax
        test ah, 0x1
        jz L45c79a
    L45c78d:
        fstp dword ptr [esi + 0x18]
        mov dword ptr [esi + 0x14], edx
        mov eax, 0x1
        pop esi
        ret
    L45c79a:
        fstp st(0)
    L45c79c:
        mov eax, 0x1
        pop esi
        ret
    }
}
RE_HOOK(0x45c700, nearest_unit_cb_45c700, "56 8b 74 24 10 8b 54 24 0c 8b 0e");

// Bogenflug des Objekts p[1]: Zeit +0x34 um die Bildzeit erhöhen, Position und Drehung setzen; 0 ohne Objekt.
// FUNCTION: STTA 0x452580
__declspec(naked) int __cdecl arc_move_update_452580(float* p) {
    __asm {
        push esi
        mov esi, dword ptr [esp + 0x8]
        mov eax, dword ptr [esi + 0x4]
        test eax, eax
        jnz L452590
        xor eax, eax
        pop esi
        ret
    L452590:
        mov eax, 0x533f00
        call eax
        fadd dword ptr [esi + 0x34]
        fcom dword ptr [esi + 0x30]
        fst dword ptr [esi + 0x34]
        fnstsw ax
        test ah, 0x41
        jnz L4525b7
        push esi
        fstp st(0)
        mov eax, 0x452650
        call eax
        add esp, 0x4
        mov eax, 0x1
        pop esi
        ret
    L4525b7:
        fld st(0)
        fmul dword ptr [esi + 0x20]
        mov eax, dword ptr [esi + 0x4]
        fadd dword ptr [esi + 0x8]
        fst dword ptr [esi + 0x14]
        fld st(1)
        fmul dword ptr [esi + 0x24]
        fadd dword ptr [esi + 0xc]
        fstp dword ptr [esi + 0x18]
        fld st(1)
        fmul dword ptr ds:[0x55c5dc]
        fsubr dword ptr [esi + 0x28]
        fmul st(0), st(2)
        fadd dword ptr [esi + 0x10]
        fstp dword ptr [esi + 0x1c]
        fstp dword ptr [eax + 0x18]
        mov ecx, dword ptr [esi + 0x4]
        fstp st(0)
        fld dword ptr [esi + 0x18]
        fstp dword ptr [ecx + 0x1c]
        fld dword ptr [esi + 0x1c]
        mov edx, dword ptr [esi + 0x4]
        fstp dword ptr [edx + 0x20]
        fld dword ptr [esi + 0x2c]
        fadd dword ptr ds:[0x55c5d8]
        fst dword ptr [esp + 0x8]
        mov eax, dword ptr [esp + 0x8]
        fstp dword ptr [esi + 0x2c]
        push eax
        mov eax, 0x53c9d0
        call eax
        mov ecx, dword ptr [esi + 0x4]
        fstp dword ptr [ecx + 0x24]
        mov edx, dword ptr [esi + 0x4]
        mov dword ptr [edx + 0x28], 0x0
        mov eax, dword ptr [esi + 0x2c]
        push eax
        mov eax, 0x53c9e0
        call eax
        mov ecx, dword ptr [esi + 0x4]
        add esp, 0x8
        mov eax, 0x1
        fstp dword ptr [ecx + 0x2c]
        mov edx, dword ptr [esi + 0x4]
        pop esi
        mov dword ptr [edx + 0x30], 0x0
        ret
    }
}
RE_HOOK(0x452580, arc_move_update_452580, "56 8b 74 24 08 8b 46 04 85 c0 75 04");


// ---- Runde w9_12 (Adressen 0x45xxxx)

#include <cstring>

namespace {
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);  // Länge in ST0
const float& g_float_55c3b4 = re::global<const float>(0x55c3b4);
uint8_t& g_5b188c = re::global<uint8_t>(0x5b188c);

struct TableEntry {
    int w[13];
};
auto* const table_entry_set_537960 = re::orig<int __cdecl(TableEntry)>(0x537960);

// Tabelleneintrag (Kennung, Callback, w2, Größe, 0) vorbereiten; der Rest bleibt 0.
TableEntry table_entry_base(int id, uint32_t callback, int w2, int size) {
    TableEntry e = {};
    e.w[0] = id;
    e.w[1] = static_cast<int>(callback);
    e.w[2] = w2;
    e.w[3] = size;
    return e;
}
}  // namespace

// Grundwert (0x4536a0) mal Konstante 0x55c5e0 mal Konstante 0x55c424, Rückgabe in ST0 (x87 ohne Zwischenrundung).
// FUNCTION: STTA 0x453750
__declspec(naked) float __cdecl base_value_scaled_453750(void* p) {
    __asm {
        mov eax, dword ptr [esp + 4]
        push eax
        call base_value_4536a0
        fmul dword ptr ds:[0x55c5e0]
        add esp, 4
        fmul dword ptr ds:[0x55c424]
        ret
    }
}
RE_HOOK(0x453750, base_value_scaled_453750, "8b 44 24 04 50");

// Knoten +0x48 freigeben, Puffer +0x28 mit heap_free freigeben, beide Felder auf 0. Rückgabe 1.
// FUNCTION: STTA 0x459280
int __cdecl release_node_and_buffer_459280(void* p) {
    if (at<int>(p, 0x48) != 0) {
        node_release_492030(at<void*>(p, 0x48));
        at<int>(p, 0x48) = 0;
    }
    if (at<int>(p, 0x28) != 0) {
        heap_free(at<void*>(p, 0x28));
        at<int>(p, 0x28) = 0;
    }
    return 1;
}
RE_HOOK(0x459280, release_node_and_buffer_459280, "56 8b 74 24 08 8b 46 48 85 c0");

// Für jeden Eintrag (0x94 Byte, n Stück) mit Zustand +0 == 1 die Bits aus *out über flags_clear_458f50 bereinigen und
// die Ergebnisse verodern; ohne Liste *out = 0.
// FUNCTION: STTA 0x458940
void __cdecl flags_clear_all_458940(uint8_t* a, uint32_t n, uint32_t* out) {
    if (!a) {
        *out = 0;
        return;
    }
    uint32_t acc = 0;
    for (; n != 0; --n) {
        if (at<int>(a, 0) == 1) {
            uint32_t f = *out;
            flags_clear_458f50(a, &f);
            acc |= f;
        }
        a += 0x94;
    }
    *out = acc;
}
RE_HOOK(0x458940, flags_clear_all_458940, "56 8b 74 24 08 85 f6 75 08");

// Tabelleneintrag 0xea (Rückruf 0x454b10, 4, 0x2a4) setzen. Rückgabe: Ergebnis von 0x537960.
// FUNCTION: STTA 0x455450
int __cdecl table_entry_ea_455450() { return table_entry_set_537960(table_entry_base(0xea, 0x454b10, 4, 0x2a4)); }
RE_HOOK(0x455450, table_entry_ea_455450, "83 ec 34 56 57 b8 34 00 00 00");

// Tabelleneintrag 0xee (Rückruf 0x459ea0, 4, 0x540) setzen. Rückgabe: Ergebnis von 0x537960.
// FUNCTION: STTA 0x45a820
int __cdecl table_entry_ee_45a820() { return table_entry_set_537960(table_entry_base(0xee, 0x459ea0, 4, 0x540)); }
RE_HOOK(0x45a820, table_entry_ee_45a820, "83 ec 34 56 57 b8 34 00 00 00");

// Tabelleneintrag 0xa3 (Rückruf 0x45ee40, 4, 0x3c, Byte aus 0x5b188c) setzen. Rückgabe: Ergebnis != 0.
// FUNCTION: STTA 0x45ede0
int __cdecl table_entry_a3_45ede0() {
    TableEntry e = table_entry_base(0xa3, 0x45ee40, 4, 0x3c);
    *reinterpret_cast<uint8_t*>(&e.w[5]) = g_5b188c;
    return table_entry_set_537960(e) != 0;
}
RE_HOOK(0x45ede0, table_entry_a3_45ede0, "83 ec 34 a0 8c 18 5b 00");

// Schwerpunkt (+0x19c bis +0x1a4) der markierten (Bit 0 in +0x1c) zehn Punkte (0x28 Byte je Eintrag ab +8, x/y/z) und
// +0x1a8 = Wurzel des größten Werts w*w + Abstand^2 zum Schwerpunkt (w aus +0xc). x87 bitgleich.
// FUNCTION: STTA 0x453b10
__declspec(naked) void __cdecl centroid_radius_453b10(void* p) {
    __asm {
        sub esp, 8
        fld dword ptr ds:[0x55c324]
        push ebx
        push esi
        mov esi, dword ptr [esp + 0x14]
        xor eax, eax
        mov dword ptr [esp + 8], 0
        mov edx, 0xa
        lea ecx, [esi + 8]
        mov dword ptr [esi + 0x19c], eax
        mov dword ptr [esi + 0x1a0], eax
        mov dword ptr [esi + 0x1a4], eax
        mov eax, ecx
        mov bl, 1
    sum_loop:
        test byte ptr [eax + 0x1c], bl
        jz sum_next
        fld dword ptr [eax]
        fadd dword ptr [esi + 0x19c]
        fstp dword ptr [esi + 0x19c]
        fld dword ptr [eax + 4]
        fadd dword ptr [esi + 0x1a0]
        fstp dword ptr [esi + 0x1a0]
        fld dword ptr [eax + 8]
        fadd dword ptr [esi + 0x1a4]
        fstp dword ptr [esi + 0x1a4]
        fadd dword ptr ds:[0x55c30c]
    sum_next:
        add eax, 0x28
        dec edx
        jnz sum_loop
        fdivr dword ptr ds:[0x55c30c]
        mov edx, 0xa
        fld st(0)
        fmul dword ptr [esi + 0x19c]
        fst dword ptr [esp + 0x14]
        fstp dword ptr [esi + 0x19c]
        fld st(0)
        fmul dword ptr [esi + 0x1a0]
        fst dword ptr [esp + 0xc]
        fstp dword ptr [esi + 0x1a0]
        fmul dword ptr [esi + 0x1a4]
        fst dword ptr [esi + 0x1a4]
    max_loop:
        test byte ptr [ecx + 0x1c], bl
        jz max_next
        fld dword ptr [ecx]
        fsub dword ptr [esp + 0x14]
        fld dword ptr [ecx + 4]
        fsub dword ptr [esp + 0xc]
        fld dword ptr [ecx + 8]
        fsub st(0), st(3)
        fld dword ptr [ecx + 0xc]
        fld st(1)
        fmul st(0), st(2)
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st(0)
        fld st(4)
        fmul st(0), st(5)
        faddp st(1), st(0)
        fld st(1)
        fmul st(0), st(2)
        faddp st(1), st(0)
        fstp st(4)
        fstp st(0)
        fstp st(0)
        fstp st(0)
        fcom dword ptr [esp + 8]
        fnstsw ax
        test ah, 0x41
        jnz max_skip
        fstp dword ptr [esp + 8]
        jmp max_next
    max_skip:
        fstp st(0)
    max_next:
        add ecx, 0x28
        dec edx
        jnz max_loop
        mov eax, dword ptr [esp + 8]
        fstp st(0)
        push eax
        mov eax, 0x53c9f0
        call eax
        fstp dword ptr [esi + 0x1a8]
        add esp, 4
        pop esi
        pop ebx
        add esp, 8
        ret
    }
}
RE_HOOK(0x453b10, centroid_radius_453b10, "83 ec 08 d9 05 24 c3 55 00 53 56");

// Zustand setzen: nur mit Zeiger +4 (sonst 0). +0 = 1, +0x34 = +0x2c = 0, +8..+0x10 und +0x14..+0x1c = q+8..q+0x10,
// +0x20..+0x28 = normalisierter Vektor (g_volume_min - q+0x18, q+0x14 - g_volume_min, 0) mal Konstante 0x55c340; im
// Objekt +4: +0x18..+0x20 = q+8..q+0x10, +0x20 += Konstante 0x55c3b4, Bit 6 in +0xc löschen. Rückgabe 1.
// FUNCTION: STTA 0x452480
int __cdecl obj_init_452480(void* p, void* q) {
    if (at<int>(p, 4) == 0) return 0;
    at<int>(p, 0) = 1;
    at<int>(p, 0x34) = 0;
    at<int>(p, 0x2c) = 0;
    for (int i = 0; i < 3; ++i) {
        at<uint32_t>(p, 8 + i * 4) = at<uint32_t>(q, 8 + i * 4);
        at<uint32_t>(p, 0x14 + i * 4) = at<uint32_t>(q, 8 + i * 4);
    }
    float v[3];
    v[0] = g_volume_min - at<float>(q, 0x18);
    v[2] = 0.0f;
    v[1] = at<float>(q, 0x14) - g_volume_min;
    vec3_normalize_53ca50(v);
    at<float>(p, 0x20) = v[0] * g_float_55c340;
    at<float>(p, 0x24) = v[1] * g_float_55c340;
    at<float>(p, 0x28) = v[2] * g_float_55c340;
    void* o = at<void*>(p, 4);
    for (int i = 0; i < 3; ++i) at<uint32_t>(o, 0x18 + i * 4) = at<uint32_t>(q, 8 + i * 4);
    at<float>(o, 0x20) = at<float>(o, 0x20) + g_float_55c3b4;
    at<uint32_t>(o, 0xc) &= 0xffffffbf;
    return 1;
}
RE_HOOK(0x452480, obj_init_452480, "83 ec 0c 33 c0 56 8b 74 24 14");
