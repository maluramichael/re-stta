// Nachbauten aus dem Adressbereich 0x490000 bis 0x49ffff (Welle 19, Paket 2, große Funktionen), Beleg ghidra/dump.py
// <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

auto* const list_find_by_field8_record_49ec80 = re::orig<int __cdecl(void* list, int key, int record)>(0x49ec80);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);  // Rückgabe in ST0
}  // namespace

// Kantentest für den Knoten e (Bit 0 in e+0xc wird gesetzt): Für jede der e+0x2c Kanten ab Index e+0x30 in den Tabellen
// *(0x5b46fc)+0x14/+0x18 Abstands- und Schnitttests gegen die Punkte 0x5b4688 und 0x5b4698 (Richtung 0x5b4678, Faktor
// 0x5b46b4), Nachbarknoten über 0x49ec80 (rekursiv). Bei Treffer: Ergebnis in 0x5b46a8 bis 0x5b46f8 (+ Zähler
// 0x5b46e4), Rückgabe 1, sonst 0. x87/Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe
// verglichen; abweichend nur DS-Präfix und call über Zeiger).
// FUNCTION: STTA 0x49ed70
__declspec(naked) int __cdecl fn_49ed70(void* /*e*/) {
    __asm {
        sub esp, 0x58
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x6c]
        xor esi, esi
        mov dword ptr [esp + 0x2c], esi
        mov ebp, dword ptr [edi + 0xc]
        or ebp, 0x1
        mov dword ptr [edi + 0xc], ebp
        mov dword ptr ds:[0x5b46c4], esi
        mov eax, dword ptr [edi + 0x30]
        lea ecx, dword ptr [eax*4]
        mov eax, dword ptr ds:[0x5b46fc]
        mov edx, dword ptr [eax + 0x14]
        mov eax, dword ptr [eax + 0x18]
        add edx, ecx
        add eax, ecx
        mov ecx, dword ptr [edi + 0x2c]
        mov dword ptr [esp + 0x30], edx
        cmp ecx, esi
        jbe L_49f40c
        mov ebp, edx
        lea ecx, dword ptr [ecx*4 - 0x4]
        sub ebp, eax
        mov ebx, eax
        mov dword ptr [esp + 0x34], ebp
        jmp L_49edd3
    L_49edcb:
        mov edx, dword ptr [esp + 0x30]
        mov ebp, dword ptr [esp + 0x34]
    L_49edd3:
        mov esi, dword ptr [ecx + edx*1]
        mov ecx, dword ptr [ebx + ebp*1]
        add ecx, 0x10
        add esi, 0x10
        fld dword ptr [ecx]
        fsub dword ptr [esi]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [ecx + 0x4]
        fsub dword ptr [esi + 0x4]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x38]
        fchs
        fstp dword ptr [esp + 0x54]
        fld dword ptr ds:[0x5b467c]
        fmul dword ptr [esp + 0x54]
        fld dword ptr ds:[0x5b4678]
        fmul dword ptr [esp + 0x3c]
        mov eax, dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x50], eax
        faddp st(1), st
        fst dword ptr [esp + 0x24]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_49f3ee
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x38]
        faddp st(1), st
        fstp dword ptr [esp + 0x20]
        fld dword ptr ds:[0x5b4688]
        fsub dword ptr [esi]
        fstp dword ptr [esp + 0x44]
        fld dword ptr ds:[0x5b468c]
        fsub dword ptr [esi + 0x4]
        fstp dword ptr [esp + 0x48]
        fld dword ptr ds:[0x5b4698]
        fsub dword ptr [esi]
        fld dword ptr ds:[0x5b469c]
        fsub dword ptr [esi + 0x4]
        fld dword ptr [esp + 0x48]
        fmul dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x44]
        fmul dword ptr [esp + 0x3c]
        faddp st(1), st
        fstp dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x54]
        fxch st(1)
        fmul dword ptr [esp + 0x3c]
        faddp st(1), st
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x10]
        fld dword ptr ds:[0x5b46b4]
        fmul dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x6c]
        fcom dword ptr [esp + 0x6c]
        fnstsw ax
        test ah, 0x1
        jnz L_49eee1
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x18]
        fcomp dword ptr [esp + 0x6c]
        fnstsw ax
        test ah, 0x1
        jnz L_49eee1
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_49f3ec
    L_49eee1:
        fld dword ptr ds:[0x5b4688]
        fsub dword ptr [ecx]
        fld dword ptr ds:[0x5b468c]
        fsub dword ptr [ecx + 0x4]
        fld dword ptr ds:[0x5b6c94]
        fmul dword ptr [esp + 0x48]
        fld dword ptr ds:[0x5b6c90]
        fmul dword ptr [esp + 0x44]
        faddp st(1), st
        fstp dword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x5b6c94]
        fxch st(1)
        fmul dword ptr ds:[0x5b6c90]
        faddp st(1), st
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x1c]
        fcomp dword ptr ds:[0x5b46b4]
        fnstsw ax
        test ah, 0x1
        jnz L_49ef63
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        fcomp dword ptr ds:[0x5b46b4]
        fnstsw ax
        test ah, 0x1
        jnz L_49ef63
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x1c]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_49f3ec
    L_49ef63:
        fld dword ptr [esp + 0x48]
        fmul dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x44]
        fmul dword ptr [esp + 0x44]
        faddp st(1), st
        fstp dword ptr [esp + 0x28]
        fcomp dword ptr [esp + 0x6c]
        fnstsw ax
        test ah, 0x1
        jz L_49f11b
        fld dword ptr [esp + 0x48]
        fmul dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x44]
        fmul dword ptr [esp + 0x38]
        faddp st(1), st
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_49f061
        fcomp dword ptr [esp + 0x20]
        fnstsw ax
        test ah, 0x1
        jz L_49f063
        mov ecx, dword ptr [ebx]
        mov ebp, dword ptr ds:[0x56a858]
        mov edx, ecx
        and edx, ebp
        test dl, 0x3
        jnz L_49f416
        mov edx, dword ptr ds:[0x5b46f4]
        mov eax, ecx
        shr eax, 0x16
        and eax, 0xf
        cmp eax, edx
        ja L_49f416
    L_49efe5:
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x1c]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_49f0f9
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_49f0f9
    L_49f017:
        mov eax, dword ptr ds:[0x5b46d0]
        mov ecx, dword ptr [esp + 0x3c]
        mov edx, dword ptr [esp + 0x54]
        push 0x1
        shl eax, 0x5
        mov dword ptr [eax + 0x5b4714], ecx
        mov dword ptr [eax + 0x5b4718], edx
        mov ecx, dword ptr [esi]
        mov dword ptr [eax + 0x5b4708], ecx
        mov edx, dword ptr [esi + 0x4]
        mov ecx, dword ptr [esp + 0x14]
        mov dword ptr [eax + 0x5b470c], edx
        mov dword ptr [eax + 0x5b4724], ecx
        mov edx, dword ptr [ebx]
        shr edx, 0x2
        and edx, 0xfffff
        push edx
        jmp L_49f105
    L_49f061:
        fstp st
    L_49f063:
        fld dword ptr [esp + 0x28]
        fcomp dword ptr ds:[0x5b46b4]
        fnstsw ax
        test ah, 0x1
        jz L_49f11b
        mov ecx, dword ptr [ebx]
        mov ebp, dword ptr ds:[0x56a858]
        mov eax, ecx
        and eax, ebp
        test al, 0x3
        jnz L_49f4a8
        mov eax, dword ptr ds:[0x5b46f4]
        mov edx, ecx
        shr edx, 0x16
        and edx, 0xf
        cmp edx, eax
        ja L_49f4a8
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x1c]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_49f0cf
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jnz L_49f017
    L_49f0cf:
        fld dword ptr [esp + 0x18]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jnz L_49f017
        fld dword ptr [esp + 0x14]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jnz L_49f017
    L_49f0f9:
        shr ecx, 0x2
        and ecx, 0xfffff
        push 0x0
        push ecx
    L_49f105:
        push edi
        call dword ptr [list_find_by_field8_record_49ec80]
        add esp, 0xc
        test eax, eax
        jnz L_49f49b
        jmp L_49f3ee
    L_49f11b:
        fld dword ptr [esp + 0x24]
        fst dword ptr [esp + 0x6c]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_49f1ef
        mov eax, dword ptr [esp + 0x20]
        push eax
        call dword ptr [sqrt_guarded_53c9f0]
        fmul dword ptr ds:[0x5b7480]
        add esp, 0x4
        fsub dword ptr [esp + 0x10]
        fdiv dword ptr [esp + 0x6c]
        fst dword ptr [esp + 0x6c]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jnz L_49f1ef
        fld dword ptr [esp + 0x6c]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jz L_49f1ef
        fld dword ptr [esp + 0x6c]
        fcomp dword ptr ds:[0x5b46f8]
        fnstsw ax
        test ah, 0x1
        jz L_49f1ef
        fld dword ptr [esp + 0x6c]
        fmul dword ptr ds:[0x5b4678]
        fld dword ptr [esp + 0x6c]
        fmul dword ptr ds:[0x5b467c]
        fstp dword ptr [esp + 0x60]
        fadd dword ptr ds:[0x5b4688]
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x60]
        fadd dword ptr ds:[0x5b468c]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x5c]
        fsub dword ptr [esi]
        fld dword ptr [esp + 0x60]
        fsub dword ptr [esi + 0x4]
        fmul dword ptr [esp + 0x3c]
        fxch st(1)
        fmul dword ptr [esp + 0x38]
        faddp st(1), st
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jnz L_49f1ed
        fcomp dword ptr [esp + 0x20]
        fnstsw ax
        test ah, 0x41
        jnz L_49f34b
        jmp L_49f1ef
    L_49f1ed:
        fstp st
    L_49f1ef:
        fld dword ptr ds:[0x5b467c]
        fmul dword ptr [esp + 0x48]
        fld dword ptr ds:[0x5b4678]
        fmul dword ptr [esp + 0x44]
        faddp st(1), st
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x28]
        fsub dword ptr ds:[0x5b46b4]
        fld dword ptr [esp + 0x6c]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_49f263
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_49f3ec
        fld dword ptr [esp + 0x6c]
        fmul dword ptr [esp + 0x6c]
        fxch st(1)
        fmul dword ptr ds:[0x5b6c88]
        fsubp st(1), st
        fst dword ptr [esp + 0x20]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jnz L_49f3ee
        mov ecx, dword ptr [esp + 0x20]
        push ecx
        jmp L_49f29c
    L_49f263:
        fld dword ptr [esp + 0x6c]
        fmul dword ptr [esp + 0x6c]
        fld st(1)
        fmul dword ptr ds:[0x5b6c88]
        fsubp st(1), st
        fst dword ptr [esp + 0x20]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jnz L_49f3ec
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_49f2c5
        mov edx, dword ptr [esp + 0x20]
        push edx
    L_49f29c:
        call dword ptr [sqrt_guarded_53c9f0]
        fsub dword ptr [esp + 0x70]
        add esp, 0x4
        fmul dword ptr ds:[0x5b46cc]
        fst dword ptr [esp + 0x6c]
        fcomp dword ptr ds:[0x5b46f8]
        fnstsw ax
        test ah, 0x1
        jz L_49f3ee
        jmp L_49f2fb
    L_49f2c5:
        fld dword ptr [esp + 0x6c]
        mov eax, dword ptr [esp + 0x20]
        fchs
        fstp dword ptr [esp + 0x6c]
        push eax
        call dword ptr [sqrt_guarded_53c9f0]
        fsubr dword ptr [esp + 0x70]
        add esp, 0x4
        fmul dword ptr ds:[0x5b46cc]
        fst dword ptr [esp + 0x6c]
        fcomp dword ptr ds:[0x5b46f8]
        fnstsw ax
        test ah, 0x1
        jz L_49f3ee
    L_49f2fb:
        fld dword ptr [esp + 0x6c]
        fmul dword ptr ds:[0x5b4678]
        fld dword ptr [esp + 0x6c]
        fmul dword ptr ds:[0x5b467c]
        mov ebp, 0x1
        fstp dword ptr [esp + 0x60]
        fadd dword ptr ds:[0x5b4688]
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x60]
        fadd dword ptr ds:[0x5b468c]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x5c]
        fsub dword ptr [esi]
        fstp dword ptr ds:[0x5b46a8]
        fld dword ptr [esp + 0x60]
        fsub dword ptr [esi + 0x4]
        fstp dword ptr ds:[0x5b46ac]
        jmp L_49f34d
    L_49f34b:
        xor ebp, ebp
    L_49f34d:
        mov ecx, dword ptr [ebx]
        mov eax, dword ptr ds:[0x56a858]
        mov edx, ecx
        and edx, eax
        test dl, 0x3
        jnz L_49f373
        mov edx, dword ptr ds:[0x5b46f4]
        mov eax, ecx
        shr eax, 0x16
        and eax, 0xf
        cmp eax, edx
        jbe L_49efe5
    L_49f373:
        mov eax, dword ptr [esp + 0x5c]
        mov ecx, dword ptr [esp + 0x60]
        mov edx, dword ptr [esp + 0x64]
        mov dword ptr ds:[0x5b46e8], eax
        mov eax, dword ptr [esp + 0x6c]
        mov dword ptr ds:[0x5b46ec], ecx
        mov ecx, dword ptr [esp + 0x50]
        mov dword ptr ds:[0x5b46f8], eax
        mov eax, dword ptr ds:[0x5b46e4]
        mov dword ptr ds:[0x5b46f0], edx
        mov edx, dword ptr [esp + 0x54]
        inc eax
        mov dword ptr ds:[0x5b46e4], eax
        mov eax, dword ptr [esp + 0x58]
        mov dword ptr ds:[0x5b46c4], 0x0
        mov dword ptr ds:[0x5b46b8], ecx
        mov dword ptr ds:[0x5b46bc], edx
        mov dword ptr ds:[0x5b46c0], eax
        mov ecx, dword ptr [esi]
        mov dword ptr ds:[0x5b46d8], ecx
        mov edx, dword ptr [esi + 0x4]
        mov dword ptr ds:[0x5b46dc], edx
        mov eax, dword ptr [esi + 0x8]
        mov dword ptr ds:[0x5b46e0], eax
        mov dword ptr ds:[0x5b46c8], ebp
        jmp L_49f3ee
    L_49f3ec:
        fstp st
    L_49f3ee:
        mov eax, dword ptr [esp + 0x2c]
        mov edx, dword ptr [edi + 0x2c]
        add ebx, 0x4
        lea ecx, dword ptr [eax*4]
        inc eax
        cmp eax, edx
        mov dword ptr [esp + 0x2c], eax
        jc L_49edcb
    L_49f40c:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x58
        ret
    L_49f416:
        mov eax, dword ptr ds:[0x5b4690]
        mov ecx, dword ptr ds:[0x5b4688]
        mov edx, dword ptr ds:[0x5b468c]
        mov dword ptr ds:[0x5b46f0], eax
        mov eax, dword ptr ds:[0x5b46e4]
        mov dword ptr ds:[0x5b46e8], ecx
        mov ecx, dword ptr [esp + 0x50]
        inc eax
        mov dword ptr ds:[0x5b46ec], edx
        mov edx, dword ptr [esp + 0x54]
        mov dword ptr ds:[0x5b46e4], eax
        mov dword ptr ds:[0x5b46b8], ecx
        mov ecx, dword ptr [esp + 0x58]
        xor eax, eax
        mov dword ptr ds:[0x5b46f8], 0x0
        mov dword ptr ds:[0x5b46c4], 0x1
        mov dword ptr ds:[0x5b46c8], eax
        mov dword ptr ds:[0x5b46bc], edx
        mov dword ptr ds:[0x5b46c0], ecx
        mov edx, dword ptr [esi]
        mov dword ptr ds:[0x5b46d8], edx
        mov ecx, dword ptr [esi + 0x4]
        mov dword ptr ds:[0x5b46dc], ecx
        mov edx, dword ptr [esi + 0x8]
        mov dword ptr ds:[0x5b46e0], edx
        mov dword ptr ds:[0x5b46d0], eax
    L_49f49b:
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0x58
        ret
    L_49f4a8:
        mov ecx, dword ptr ds:[0x5b468c]
        mov edx, dword ptr ds:[0x5b4690]
        mov eax, dword ptr ds:[0x5b4688]
        mov dword ptr ds:[0x5b46ec], ecx
        mov ecx, dword ptr [esp + 0x44]
        mov dword ptr ds:[0x5b46f0], edx
        mov edx, dword ptr [esp + 0x48]
        mov dword ptr ds:[0x5b46e8], eax
        mov eax, dword ptr ds:[0x5b46e4]
        mov dword ptr ds:[0x5b46a8], ecx
        mov ecx, dword ptr [esp + 0x4c]
        mov dword ptr ds:[0x5b46ac], edx
        mov edx, dword ptr [esp + 0x50]
        inc eax
        mov dword ptr ds:[0x5b46e4], eax
        mov dword ptr ds:[0x5b46b0], ecx
        mov ecx, dword ptr [esp + 0x54]
        mov dword ptr ds:[0x5b46b8], edx
        mov edx, dword ptr [esp + 0x58]
        mov eax, 0x1
        mov dword ptr ds:[0x5b46f8], 0x0
        mov dword ptr ds:[0x5b46c4], eax
        mov dword ptr ds:[0x5b46c8], eax
        mov dword ptr ds:[0x5b46bc], ecx
        mov dword ptr ds:[0x5b46c0], edx
        mov ecx, dword ptr [esi]
        mov dword ptr ds:[0x5b46d8], ecx
        mov edx, dword ptr [esi + 0x4]
        mov dword ptr ds:[0x5b46dc], edx
        mov ecx, dword ptr [esi + 0x8]
        pop edi
        pop esi
        pop ebp
        mov dword ptr ds:[0x5b46e0], ecx
        mov dword ptr ds:[0x5b46d0], 0x0
        pop ebx
        add esp, 0x58
        ret
    }
}
RE_HOOK(0x49ed70, fn_49ed70, "83 ec 58 53 55 56 57");
