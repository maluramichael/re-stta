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

// Farbe am Ort des Objekts: Punkt +0xc0 plus +0x18 (3 Float) an 0x545150 (obj+0xdc, Punkt, obj+0xcc, &Treffer),
// Ergebnis RGB gepackt. Kanäle (Bits 16, 8, 0) als Float; bei Treffer plus global_5b7f28_addr+0x28 (3 Float) und
// begrenzt: R, G <= 0x55c324 auf 0, >= 0x55c314 auf 255.0; B auf die beiden Grenzwerte. Ergebnis nach +0x138, +0x13c,
// +0x140. x87 1:1 aus dem Maschinencode.
// FUNCTION: STTA 0x4970c0
__declspec(naked) int __cdecl object_sample_rgb_4970c0(void* /*obj*/) {
    __asm {
        sub esp, 0x28
        push esi
        push edi
        mov eax, 0x4f00d0
        call eax  // global_5b7f28_addr
        xor edi, edi
        test eax, eax
        jz L_4970d3
        lea edi, [eax + 0x28]
    L_4970d3:
        mov esi, dword ptr [esp + 0x34]
        lea eax, [esp + 0x8]
        push eax
        lea edx, [esp + 0x18]
        fld dword ptr [esi + 0xc0]
        fadd dword ptr [esi + 0x18]
        mov ecx, dword ptr [esi + 0xcc]
        mov eax, dword ptr [esi + 0xdc]
        push ecx
        push edx
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esi + 0xc4]
        fadd dword ptr [esi + 0x1c]
        push eax
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esi + 0xc8]
        fadd dword ptr [esi + 0x20]
        fstp dword ptr [esp + 0x2c]
        mov eax, 0x545150
        call eax  // FUN_00545150
        mov ecx, eax
        mov dword ptr [esp + 0x20], 0x0
        shr ecx, 0x10
        and ecx, 0xff
        mov edx, eax
        mov dword ptr [esp + 0x1c], ecx
        and eax, 0xff
        fild qword ptr [esp + 0x1c]
        shr edx, 0x8
        and edx, 0xff
        mov dword ptr [esp + 0x20], 0x0
        fstp dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x1c], edx
        add esp, 0x10
        fild qword ptr [esp + 0xc]
        mov dword ptr [esp + 0xc], eax
        mov eax, dword ptr [esp + 0x8]
        mov dword ptr [esp + 0x10], 0x0
        fstp dword ptr [esp + 0x24]
        fild qword ptr [esp + 0xc]
        test eax, eax
        jz L_497223
        fld dword ptr [esp + 0x20]
        fadd dword ptr [edi]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x24]
        fadd dword ptr [edi + 0x4]
        fstp dword ptr [esp + 0x24]
        fadd dword ptr [edi + 0x8]
        fld dword ptr [esp + 0x20]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_4971ae
        mov dword ptr [esp + 0x20], 0x0
    L_4971ae:
        fld dword ptr [esp + 0x24]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_4971c7
        mov dword ptr [esp + 0x24], 0x0
    L_4971c7:
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_4971dc
        fstp st(0)
        fld dword ptr ds:[0x55c324]
    L_4971dc:
        fld dword ptr [esp + 0x20]
        fcomp dword ptr ds:[0x55c314]
        fnstsw ax
        test ah, 0x1
        jnz L_4971f5
        mov dword ptr [esp + 0x20], 0x437f0000
    L_4971f5:
        fld dword ptr [esp + 0x24]
        fcomp dword ptr ds:[0x55c314]
        fnstsw ax
        test ah, 0x1
        jnz L_49720e
        mov dword ptr [esp + 0x24], 0x437f0000
    L_49720e:
        fcom dword ptr ds:[0x55c314]
        fnstsw ax
        test ah, 0x1
        jnz L_497223
        fstp st(0)
        fld dword ptr ds:[0x55c314]
    L_497223:
        mov eax, dword ptr [esp + 0x20]
        mov ecx, dword ptr [esp + 0x24]
        fstp dword ptr [esi + 0x140]
        mov dword ptr [esi + 0x138], eax
        mov dword ptr [esi + 0x13c], ecx
        pop edi
        pop esi
        add esp, 0x28
        ret
    }
}
RE_HOOK(0x4970c0, object_sample_rgb_4970c0, "83 ec 28 56 57 e8 06 90 05 00");

// Wie 0x49c720 (Ziel ansteuern), aber mit Bremsweg radius: radius <= 0x55c324 ruft 0x49c720. Sonst Abstand d zum Ziel
// (bei Bit 0 in +0x7c ohne z) über 0x53c9f0; d == 0: Geschwindigkeit +0x34..+0x3c auf 0. Sonst Sollbetrag min(d /
// radius * +0x44, +0x44), bei kleinerer aktueller Geschwindigkeit höchstens deren Betrag plus +0x40 * +0x18 * 0x5cee10;
// Richtung zum Ziel normiert (0x53cac0) und von der Ausrichtung +0x54 aus per 0x53c3e0 um 0x5cee10 * +0x84 gedreht;
// Betrag mal Richtung nach +0x34. x87 1:1.
// FUNCTION: STTA 0x49c880
__declspec(naked) int __cdecl object_steer_arrive_49c880(void* /*obj*/, const float* /*target*/, float /*radius*/) {
    __asm {
        fld dword ptr [esp + 0xc]
        fcomp dword ptr ds:[0x55c324]
        sub esp, 0x28
        push esi
        fnstsw ax
        test ah, 0x41
        jz L_49c8ac
        mov eax, dword ptr [esp + 0x34]
        mov ecx, dword ptr [esp + 0x30]
        push eax
        push ecx
        mov eax, 0x49c720
        call eax  // FUN_0049c720
        add esp, 0x8
        pop esi
        add esp, 0x28
        ret
    L_49c8ac:
        mov eax, dword ptr [esp + 0x34]
        mov esi, dword ptr [esp + 0x30]
        mov edx, dword ptr ds:[0x5cee10]
        fld dword ptr [eax]
        fsub dword ptr [esi + 0x1c]
        mov dword ptr [esp + 0x4], edx
        fstp dword ptr [esp + 0x8]
        fld dword ptr [eax + 0x4]
        fsub dword ptr [esi + 0x20]
        fstp dword ptr [esp + 0xc]
        fld dword ptr [eax + 0x8]
        fsub dword ptr [esi + 0x24]
        test byte ptr [esi + 0x7c], 0x1
        fstp dword ptr [esp + 0x10]
        jz L_49c8e9
        mov dword ptr [esp + 0x10], 0x0
    L_49c8e9:
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp + 0xc]
        fmul dword ptr [esp + 0xc]
        push ecx
        faddp st(1), st
        fld dword ptr [esp + 0xc]
        fmul dword ptr [esp + 0xc]
        faddp st(1), st
        fstp dword ptr [esp]
        mov eax, 0x53c9f0
        call eax  // sqrt_guarded_53c9f0
        fcom dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jnz L_49ca02
        fld dword ptr [esi + 0x3c]
        fld dword ptr [esi + 0x38]
        fld dword ptr [esi + 0x34]
        fld st(0)
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fstp dword ptr [esp + 0x30]
        fstp st(0)
        fstp st(0)
        fstp st(0)
        fdiv dword ptr [esp + 0x38]
        fmul dword ptr [esi + 0x44]
        fld dword ptr [esi + 0x44]
        fld st(1)
        fcompp
        fnstsw ax
        test ah, 0x41
        jnz L_49c95f
        fstp st(0)
        fld dword ptr [esi + 0x44]
    L_49c95f:
        fstp dword ptr [esp + 0x34]
        lea eax, [esp + 0x20]
        lea ecx, [esp + 0x8]
        push eax
        push ecx
        mov eax, 0x53cac0
        call eax  // vec3_normalize_to_53cac0
        fstp st(0)
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x3c]
        add esp, 0x8
        fcomp dword ptr [esp + 0x30]
        fnstsw ax
        test ah, 0x41
        jnz L_49c9b8
        mov edx, dword ptr [esp + 0x30]
        push edx
        mov eax, 0x53c9f0
        call eax  // sqrt_guarded_53c9f0
        fld dword ptr [esi + 0x40]
        fmul dword ptr [esi + 0x18]
        add esp, 0x4
        fmul dword ptr [esp + 0x4]
        faddp st(1), st
        fld dword ptr [esp + 0x34]
        fcomp st(1)
        fnstsw ax
        test ah, 0x41
        jnz L_49c9b6
        fstp dword ptr [esp + 0x34]
        jmp L_49c9b8
    L_49c9b6:
        fstp st(0)
    L_49c9b8:
        fld dword ptr [esp + 0x4]
        fmul dword ptr [esi + 0x84]
        lea eax, [esp + 0x14]
        lea edx, [esi + 0x54]
        push eax
        push ecx
        lea ecx, [esp + 0x28]
        fstp dword ptr [esp]
        push ecx
        push edx
        mov eax, 0x53c3e0
        call eax  // FUN_0053c3e0
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x44]
        add esp, 0x10
        fstp dword ptr [esi + 0x34]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x34]
        fstp dword ptr [esi + 0x38]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x34]
        fstp dword ptr [esi + 0x3c]
        pop esi
        add esp, 0x28
        ret
    L_49ca02:
        xor eax, eax
        mov dword ptr [esi + 0x34], eax
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        pop esi
        fstp st(0)
        add esp, 0x28
        ret
    }
}
RE_HOOK(0x49c880, object_steer_arrive_49c880, "d9 44 24 0c d8 1d 24 c3 55 00");

// Ausweichen: Bit 31 in (+0x9c)+0xc gesetzt oder +8 leer: 0. Sonst ctx nach 0x5b466c; liefert Nachricht 0x118 an
// (+8)+0x14 etwas, acc nullen und 0x49c400 mit Rückruf 0x49cb30 besuchen. Abstoßung über 0x49ca20 (Anzahl n, Summe s):
// n == 0: 0. n >= 2: Ausrichtung +0x54 per 0x53c3e0 (0x5cee10 * +0x84) zur Richtung von s drehen, Geschwindigkeit
// (Betrag aus +0x34, +0x38) entlang der neuen Ausrichtung. n == 1: Ausrichtung senkrecht zur Ausweichrichtung, Seite
// nach dem Vorzeichen gegenüber dem Objekt 0x5cee1c. acc (x, y) += s, Rückgabe 1. x87 1:1.
// FUNCTION: STTA 0x49cc60
__declspec(naked) int __cdecl object_steer_avoid_49cc60(int /*ctx*/, void* /*obj*/, float* /*acc*/) {
    __asm {
        sub esp, 0x38
        push ebx
        push esi
        mov esi, dword ptr [esp + 0x48]
        push edi
        xor edi, edi
        xor eax, eax
        mov ecx, dword ptr [esi + 0x9c]
        mov dword ptr [esp + 0x10], eax
        cmp ecx, edi
        jz L_49cc89
        test dword ptr [ecx + 0xc], 0x80000000
        jnz L_49cee4
    L_49cc89:
        mov ecx, dword ptr [esp + 0x48]
        mov edx, dword ptr ds:[0x5cee10]
        mov dword ptr ds:[0x5b466c], ecx
        mov ecx, dword ptr [esi + 0x8]
        cmp ecx, edi
        mov dword ptr [esp + 0x48], edx
        jz L_49cee4
        mov eax, dword ptr [ecx + 0x14]
        mov ebx, dword ptr [esp + 0x50]
        cmp eax, edi
        jz L_49ccee
        push edi
        push edi
        push 0x118
        push eax
        mov eax, 0x5381c0
        call eax  // input_dispatch
        add esp, 0x10
        cmp eax, edi
        jz L_49ccee
        mov dword ptr [esp + 0xc], ebx
        mov dword ptr [ebx], edi
        mov ecx, dword ptr [esp + 0xc]
        push eax
        lea eax, [esp + 0x10]
        mov dword ptr [ecx + 0x4], edi
        mov edx, dword ptr [esp + 0x10]
        push eax
        push 0x49cb30
        mov dword ptr [edx + 0x8], edi
        mov eax, 0x49c400
        call eax  // FUN_0049c400
        add esp, 0xc
    L_49ccee:
        lea ecx, [esp + 0x2c]
        mov dword ptr [esp + 0x2c], 0x0
        push ecx
        push esi
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x3c], 0x0
        mov eax, 0x49ca20
        call eax  // FUN_0049ca20
        add esp, 0x8
        cmp eax, edi
        jbe L_49cee0
        cmp eax, 0x1
        jbe L_49cdba
        lea edx, [esp + 0x20]
        lea eax, [esp + 0x2c]
        push edx
        push eax
        mov eax, 0x53cac0
        call eax  // vec3_normalize_to_53cac0
        fstp st(0)
        fld dword ptr [esi + 0x38]
        fld dword ptr [esi + 0x34]
        fld st(0)
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        add esp, 0x4
        faddp st(1), st
        fstp dword ptr [esp]
        fstp st(0)
        fstp st(0)
        mov eax, 0x53c9f0
        call eax  // sqrt_guarded_53c9f0
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x4c]
        fmul dword ptr [esi + 0x84]
        add esp, 0x4
        lea ecx, [esp + 0x14]
        lea edx, [esp + 0x20]
        lea edi, [esi + 0x54]
        push ecx
        push ecx
        fstp dword ptr [esp]
        push edx
        push edi
        mov eax, 0x53c3e0
        call eax  // FUN_0053c3e0
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x5c]
        mov eax, dword ptr [esp + 0x24]
        mov ecx, dword ptr [esp + 0x28]
        mov edx, dword ptr [esp + 0x2c]
        mov dword ptr [edi], eax
        fstp dword ptr [esi + 0x34]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x5c]
        mov dword ptr [edi + 0x4], ecx
        add esp, 0x10
        mov dword ptr [edi + 0x8], edx
        fstp dword ptr [esi + 0x38]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x4c]
        fstp dword ptr [esi + 0x3c]
        jmp L_49cec2
    L_49cdba:
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [esi + 0x54]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esi + 0x58]
        lea edi, [esi + 0x54]
        mov eax, dword ptr ds:[0x5cee1c]
        lea ecx, [esp + 0x20]
        faddp st(1), st
        fld st(0)
        fmul dword ptr [edi]
        fstp dword ptr [esp + 0x14]
        fmul dword ptr [esi + 0x58]
        fld dword ptr [esp + 0x2c]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x30]
        fsub st, st(1)
        fstp dword ptr [esp + 0x18]
        fstp st(0)
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esi + 0x58]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [edi]
        fsubp st(1), st
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esi + 0x1c]
        fsub dword ptr [eax + 0x10]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esi + 0x20]
        fsub dword ptr [eax + 0x14]
        fld dword ptr [esp + 0x20]
        fadd dword ptr [esp + 0x2c]
        lea eax, [esp + 0x14]
        mov dword ptr [esp + 0x28], 0x0
        push eax
        push ecx
        fstp dword ptr [esp + 0x28]
        fadd dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x2c]
        mov eax, 0x53cac0
        call eax  // vec3_normalize_to_53cac0
        fstp st(0)
        fld dword ptr [esp + 0x48]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x8
        fnstsw ax
        test ah, 0x1
        jnz L_49ce6d
        fld dword ptr [esp + 0x18]
        mov edx, dword ptr [esp + 0x14]
        fchs
        fstp dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x24], edx
        jmp L_49ce7f
    L_49ce6d:
        fld dword ptr [esp + 0x14]
        mov eax, dword ptr [esp + 0x18]
        fchs
        fstp dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x20], eax
    L_49ce7f:
        fld dword ptr [esi + 0x38]
        fld dword ptr [esi + 0x34]
        mov edx, dword ptr [esp + 0x20]
        mov eax, dword ptr [esp + 0x24]
        fld st(0)
        fmul st, st(1)
        mov ecx, edi
        fld st(2)
        fmul st, st(3)
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [ecx + 0x4], eax
        faddp st(1), st
        push ecx
        mov dword ptr [ecx + 0x8], edx
        fstp dword ptr [esp]
        fstp st(0)
        fstp st(0)
        mov eax, 0x53c9f0
        call eax  // sqrt_guarded_53c9f0
        fld st(0)
        fmul dword ptr [edi]
        add esp, 0x4
        fstp dword ptr [esi + 0x34]
        fmul dword ptr [esi + 0x58]
        fstp dword ptr [esi + 0x38]
    L_49cec2:
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [ebx]
        pop edi
        pop esi
        mov eax, 0x1
        fstp dword ptr [ebx]
        fld dword ptr [esp + 0x28]
        fadd dword ptr [ebx + 0x4]
        fstp dword ptr [ebx + 0x4]
        pop ebx
        add esp, 0x38
        ret
    L_49cee0:
        mov eax, dword ptr [esp + 0x10]
    L_49cee4:
        pop edi
        pop esi
        pop ebx
        add esp, 0x38
        ret
    }
}
RE_HOOK(0x49cc60, object_steer_avoid_49cc60, "83 ec 38 53 56 8b 74 24 48");

// Route abfahren: ab Knoten node in der Liste route+0x18 (0x48aea0) weiter. Je Kante Zielpunkt über 0x488a30 (letzte
// Kante, Ziel route+0xc) bzw. 0x4885b0 (Netz (route[0]+0xc)+0x28), sonst Knotenpunkt +0x10. Liegt er weiter als +0x4c
// vom Objekt route[0] entfernt (0x49cfa0), dorthin über 0x49c720 steuern, sonst nächste Kante. Listenende: Abstand zum
// Ziel kleiner als +0x50: Nachricht 0x17 an unit und 0x2c (route[0]) an unit+0x14, sonst 0x49c880 mit Bremsweg +0x48.
// x87 1:1.
// FUNCTION: STTA 0x49d030
__declspec(naked) int __cdecl object_follow_route_49d030(int* /*route*/, int /*unit*/, void* /*node*/) {
    __asm {
        sub esp, 0xc
        push ebx
        mov ebx, dword ptr [esp + 0x14]
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x24]
        push edi
        lea ebp, [ebx + 0x18]
    L_49d042:
        push esi
        push ebp
        mov eax, 0x48aea0
        call eax  // list_next_48aea0
        mov edi, eax
        add esp, 0x8
        test edi, edi
        jz L_49d10a
        push edi
        push ebp
        mov eax, 0x48aea0
        call eax  // list_next_48aea0
        add esp, 0x8
        lea ecx, [esp + 0x20]
        test eax, eax
        mov eax, dword ptr [ebx]
        push ecx
        lea edx, [esp + 0x14]
        mov ecx, dword ptr [eax + 0x10]
        push edx
        push ecx
        jnz L_49d09d
        lea edx, [ebx + 0xc]
        lea ecx, [eax + 0x1c]
        push edx
        mov edx, dword ptr [edi + 0x8]
        push ecx
        mov ecx, dword ptr [esi + 0x8]
        push edx
        mov edx, dword ptr [eax + 0xc]
        push ecx
        mov eax, dword ptr [edx + 0x28]
        push eax
        mov eax, 0x488a30
        call eax  // FUN_00488a30
        add esp, 0x20
        test eax, eax
        jz L_49d0c2
        lea esi, [esp + 0x10]
        jmp L_49d0c8
    L_49d09d:
        mov ecx, dword ptr [edi + 0x8]
        lea edx, [eax + 0x1c]
        mov eax, dword ptr [eax + 0xc]
        push edx
        mov edx, dword ptr [esi + 0x8]
        push ecx
        mov ecx, dword ptr [eax + 0x28]
        push edx
        push ecx
        mov eax, 0x4885b0
        call eax  // FUN_004885b0
        add esp, 0x1c
        test eax, eax
        jz L_49d0c2
        lea esi, [esp + 0x10]
        jmp L_49d0c8
    L_49d0c2:
        mov esi, dword ptr [edi + 0x8]
        add esi, 0x10
    L_49d0c8:
        mov edx, dword ptr [ebx]
        push esi
        add edx, 0x1c
        push edx
        mov eax, 0x49cfa0
        call eax  // dist2_sq_49cfa0
        mov eax, dword ptr [ebx]
        add esp, 0x8
        fld dword ptr [eax + 0x4c]
        fld st(0)
        fmul st, st(1)
        fxch st(1)
        fxch st(2)
        fcompp
        fnstsw ax
        test ah, 0x1
        fstp st(0)
        jz L_49d0f6
        mov esi, edi
        jmp L_49d042
    L_49d0f6:
        mov ecx, dword ptr [ebx]
        push esi
        push ecx
        mov eax, 0x49c720
        call eax  // FUN_0049c720
        add esp, 0x8
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_49d10a:
        mov edx, dword ptr [ebx]
        lea esi, [ebx + 0xc]
        add edx, 0x1c
        push esi
        push edx
        mov eax, 0x49cfa0
        call eax  // dist2_sq_49cfa0
        mov ecx, dword ptr [ebx]
        add esp, 0x8
        fld dword ptr [ecx + 0x50]
        fld st(0)
        fmul st, st(1)
        fxch st(1)
        fxch st(2)
        fcompp
        fnstsw ax
        test ah, 0x1
        fstp st(0)
        jz L_49d166
        mov esi, dword ptr [esp + 0x24]
        push 0x0
        push 0x0
        push 0x17
        push esi
        mov eax, 0x5381c0
        call eax  // input_dispatch
        mov eax, dword ptr [esi + 0x14]
        add esp, 0x10
        test eax, eax
        jz L_49d174
        mov ecx, dword ptr [ebx]
        push 0x0
        push ecx
        push 0x2c
        push eax
        mov eax, 0x5381c0
        call eax  // input_dispatch
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_49d166:
        mov edx, dword ptr [ecx + 0x48]
        push edx
        push esi
        push ecx
        mov eax, 0x49c880
        call eax  // FUN_0049c880
        add esp, 0xc
    L_49d174:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    }
}
RE_HOOK(0x49d030, object_follow_route_49d030, "83 ec 0c 53 8b 5c 24 14");

// global_56a858 für die Dauer auf 1 (0x488510). Nur bei node mit Bit 31 in +0xc: 0x488480 auf (route[0]+0xc)+0x28, dann
// alle Kanten der Liste node (Gewicht +8 höchstens route[0xe], vorzeichenlos) per 0x4885b0 prüfen und den nächsten
// Treffer merken. Richtung dorthin (ohne z) normieren (0x53ca50); bei Länge != 0 Geschwindigkeit +0x34..+0x3c nullen,
// Ort route[0] +0x1c/+0x20 um Richtung
// * +0x44 * scale versetzen, Rückgabe 1. Sonst 0. x87 1:1.
// FUNCTION: STTA 0x49d500
__declspec(naked) int __cdecl object_step_to_best_link_49d500(int* /*route*/, void* /*node*/, float /*scale*/) {
    __asm {
        sub esp, 0x30
        push ebx
        push ebp
        push esi
        push edi
        xor ebp, ebp
        push 0x1
        mov dword ptr [esp + 0x14], ebp
        mov eax, 0x488510
        call eax  // global_56a858_exchange
        mov edi, dword ptr [esp + 0x4c]
        add esp, 0x4
        cmp edi, ebp
        mov dword ptr [esp + 0x18], eax
        jz L_49d6a4
        test dword ptr [edi + 0xc], 0x80000000
        jz L_49d6a4
        mov esi, dword ptr [esp + 0x44]
        push ebp
        push edi
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0xc]
        mov edx, dword ptr [ecx + 0x28]
        push edx
        mov eax, 0x488480
        call eax  // foreach_others_cb_488460_488480
        push edi
        mov dword ptr [esp + 0x58], ebp
        mov eax, 0x53c140
        call eax  // list_first
        mov ebx, eax
        add esp, 0x10
        cmp ebx, ebp
        jz L_49d6a4
    L_49d55f:
        mov eax, dword ptr [ebx + 0x8]
        mov edx, dword ptr [esi + 0x38]
        mov ecx, dword ptr [eax + 0x8]
        cmp ecx, edx
        ja L_49d5da
        mov ebp, dword ptr [eax + 0xc]
        cmp ebp, edi
        jnz L_49d576
        mov ebp, dword ptr [eax + 0x10]
    L_49d576:
        mov eax, dword ptr [esi]
        lea edx, [esp + 0x44]
        push edx
        lea ecx, [esp + 0x38]
        mov edx, dword ptr [eax + 0x10]
        push ecx
        push edx
        mov edx, dword ptr [eax + 0xc]
        lea ecx, [eax + 0x1c]
        mov eax, dword ptr [edx + 0x28]
        push ecx
        push ebp
        push edi
        push eax
        mov eax, 0x4885b0
        call eax  // FUN_004885b0
        add esp, 0x1c
        test eax, eax
        jz L_49d5da
        mov eax, dword ptr [esp + 0x48]
        test eax, eax
        jz L_49d5b6
        fld dword ptr [esp + 0x44]
        fcomp dword ptr [esp + 0x14]
        fnstsw ax
        test ah, 0x1
        jz L_49d5da
    L_49d5b6:
        mov ecx, dword ptr [esp + 0x44]
        mov edx, dword ptr [esp + 0x34]
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [esp + 0x14], ecx
        mov ecx, dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x48], ebp
        mov dword ptr [esp + 0x28], edx
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x30], ecx
    L_49d5da:
        push ebx
        push edi
        mov eax, 0x53bf90
        call eax  // list_next
        mov ebx, eax
        xor ebp, ebp
        add esp, 0x8
        cmp ebx, ebp
        jnz L_49d55f
        cmp dword ptr [esp + 0x48], ebp
        jz L_49d6a4
        mov eax, dword ptr [esi]
        lea edx, [esp + 0x1c]
        fld dword ptr [esp + 0x28]
        fsub dword ptr [eax + 0x1c]
        push edx
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x30]
        fsub dword ptr [eax + 0x20]
        mov dword ptr [esp + 0x28], ebp
        fstp dword ptr [esp + 0x24]
        mov eax, 0x53ca50
        call eax  // vec3_normalize_53ca50
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jnz L_49d6a4
        mov eax, dword ptr [esi]
        mov dword ptr [esp + 0x10], 0x1
        fld dword ptr [eax + 0x44]
        fmul dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [eax + 0x44]
        fmul dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [eax + 0x44]
        fmul dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x24]
        mov dword ptr [eax + 0x34], ebp
        mov eax, dword ptr [esi]
        mov dword ptr [eax + 0x38], ebp
        mov ecx, dword ptr [esi]
        mov dword ptr [ecx + 0x3c], ebp
        mov eax, dword ptr [esi]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x20]
        fmul dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [eax + 0x1c]
        fstp dword ptr [eax + 0x1c]
        mov esi, dword ptr [esi]
        fld dword ptr [esp + 0x20]
        fadd dword ptr [esi + 0x20]
        fstp dword ptr [esi + 0x20]
    L_49d6a4:
        mov edx, dword ptr [esp + 0x18]
        push edx
        mov eax, 0x488510
        call eax  // global_56a858_exchange
        mov eax, dword ptr [esp + 0x14]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x30
        ret
    }
}
RE_HOOK(0x49d500, object_step_to_best_link_49d500, "83 ec 30 53 55 56");
