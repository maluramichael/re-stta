// Nachbauten aus dem Adressbereich 0x490000 bis 0x49ffff (Welle 19, Paket w19_1), Beleg ghidra/dump.py <adresse>.
// Bildschirm-Einblendung eines Objekts (0x495ea0): x87 mit Zwischenwerten im Register, darum 1:1 aus dem Maschinencode
// als naked asm (Aufrufe über die Originaladressen, Namen im Kommentar).
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
}  // namespace

// Einblendung zu Objekt obj (Kennung obj+8) zeichnen: Eintrag über send_11a_49ad60(obj+8), Punkt Eintrag+0x20 mit z +
// g_float_55c3b0 durch die Matrix 0x5cee40; ist z nicht kleiner als -(view+0x54 -> +8 -> +0x14) (oder NaN), nichts.
// Bildschirmpunkt x, y über -1/z und 0x5b3c2c..0x5b3c38 (je __ftol). index -1 oder 0xe..0x10 ohne Balken, sonst Balken
// und Werte je nach Eintrag+0x18 Bit 0x800000 (Antwort 0x247 der Einheit, 0x53bc60, 0x53b3e0, 0x53b920,
// "flash"-Protokoll). Danach Symbol je Kennung: gleich 0x4f0290 -> +0x1f4 -> +0x40: Symbol style+0x14; gleich
// style+0x68 bzw. index 9..0x10: Symbol style+0x18 + index * 4, bei 0xf vorher die Zahl obj+0x10 / 3 (0x5610d4). x87
// 1:1 aus dem Maschinencode.
// FUNCTION: STTA 0x495ea0
__declspec(naked) int __cdecl object_overlay_draw_495ea0(void* /*view*/, void* /*style*/, void* /*obj*/,
                                                         int /*index*/) {
    __asm {
        sub esp, 0x50
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x64]
        push esi
        push edi
        mov dword ptr [esp + 0x14], 0x0
        mov eax, dword ptr [ebp + 0x8]
        push eax
        mov eax, 0x49ad60
        call eax  // send_11a_49ad60
        mov ebx, eax
        add esp, 0x4
        test ebx, ebx
        mov dword ptr [esp + 0x18], ebx
        jz L_4966b2
        lea ecx, [ebx + 0x20]
        mov edi, dword ptr [esp + 0x64]
        push 0x5cee40
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x30], edx
        mov edx, dword ptr [edi + 0x54]
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x34], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x38], ecx
        fld dword ptr [esp + 0x38]
        fadd dword ptr ds:[0x0055c3b0]
        fstp dword ptr [esp + 0x38]
        mov esi, dword ptr [edx + 0x8]
        mov eax, 0x53c8f0
        call eax  // stack_top_53c8f0
        lea ecx, [esp + 0x3c]
        lea edx, [esp + 0x30]
        push ecx
        push edx
        push eax
        mov eax, 0x53c760
        call eax  // vec3_transform
        fld dword ptr [esi + 0x14]
        fchs
        fcomp dword ptr [esp + 0x50]
        add esp, 0x10
        fnstsw ax
        test ah, 0x41
        jnz L_4966b2
        fld dword ptr ds:[0x0055c3a8]
        fdiv dword ptr [esp + 0x40]
        fld dword ptr ds:[0x005b3c2c]
        fmul dword ptr [esp + 0x38]
        fmul st, st(1)
        fadd dword ptr ds:[0x005b3c34]
        mov eax, 0x54dd50
        call eax  // __ftol
        mov dword ptr [esp + 0x64], eax
        fild dword ptr [esp + 0x64]
        fstp dword ptr [esp + 0x64]
        fld dword ptr ds:[0x005b3c30]
        fmul dword ptr [esp + 0x3c]
        fmul st, st(1)
        fadd dword ptr ds:[0x005b3c38]
        mov eax, 0x54dd50
        call eax  // __ftol
        fstp st(0)
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x10]
        mov eax, 0x4f0290
        call eax  // global_5b7e90_field_94_4f0290
        test eax, eax
        jz L_495f99
        mov eax, dword ptr [eax + 0x1f4]
        test eax, eax
        jz L_495f99
        mov eax, dword ptr [eax + 0x40]
        mov dword ptr [esp + 0x14], eax
    L_495f99:
        mov eax, dword ptr [esp + 0x70]
        mov esi, dword ptr [esp + 0x68]
        cmp eax, -1
        jz L_496492
        cmp eax, 0xd
        jle L_495fb8
        cmp eax, 0x10
        jle L_496492
    L_495fb8:
        test dword ptr [ebx + 0x18], 0x800000
        jz L_49635c
        mov ecx, dword ptr [ebp + 0x8]
        push ecx
        mov eax, 0x4f0290
        call eax  // global_5b7e90_field_94_4f0290
        push eax
        mov eax, 0x4b03a0
        call eax  // slot_by_field40_164_4b03a0
        add esp, 0x8
        test eax, eax
        jz L_496492
        lea edx, [esp + 0x44]
        push edx
        push eax
        mov eax, 0x4b1470
        call eax  // add_slot_block_4b1470
        mov dword ptr [esp + 0x28], 0x3f800000
        mov eax, dword ptr [ebx + 0xcc]
        push -1
        push -1
        push 0x247
        push eax
        mov eax, 0x5381c0
        call eax  // input_dispatch
        mov ebp, eax
        mov eax, 0xbf800000
        add esp, 0x18
        cmp dword ptr [ebp + 0x14], eax
        jz L_49602f
        fld dword ptr [ebp + 0x14]
        fcomp dword ptr ds:[0x0055c324]
        fnstsw ax
        test ah, 0x41
        jnz L_496092
        fld dword ptr [ebp + 0x14]
        lea ecx, [esi + 0x78]
        push ecx
        jmp L_49604f
    L_49602f:
        cmp dword ptr [ebp + 0x18], eax
        jz L_4960c9
        fld dword ptr [ebp + 0x18]
        fcomp dword ptr ds:[0x0055c324]
        fnstsw ax
        test ah, 0x41
        jnz L_496092
        fld dword ptr [ebp + 0x18]
        lea ecx, [esi + 0x78]
        push ecx
    L_49604f:
        fmul dword ptr ds:[0x0055c318]
        mov eax, 0x54dd50
        call eax  // __ftol
        or dl, 0xff
        sub dl, al
        fld dword ptr [esp + 0x14]
        movsx eax, dl
        fsub dword ptr ds:[0x0055c30c]
        or eax, 0xffffff00
        shl eax, 0x8
        push eax
        push 0x40000000
        push ecx
        fstp dword ptr [esp]
        fld dword ptr [esp + 0x74]
        fadd dword ptr ds:[0x0055c3f0]
        push ecx
        mov ecx, dword ptr [esi + 0x8]
        fstp dword ptr [esp]
        push ecx
        jmp L_4960c0
    L_496092:
        fld dword ptr [esp + 0x10]
        fsub dword ptr ds:[0x0055c30c]
        lea edx, [esi + 0x78]
        mov eax, dword ptr [esi + 0x8]
        push edx
        push 0xffffff00
        push 0x40000000
        push ecx
        fstp dword ptr [esp]
        fld dword ptr [esp + 0x74]
        fadd dword ptr ds:[0x0055c3f0]
        push ecx
        fstp dword ptr [esp]
        push eax
    L_4960c0:
        push edi
        mov eax, 0x53bc60
        call eax  // fn_53bc60
        add esp, 0x1c
    L_4960c9:
        mov eax, 0x4b08d0
        call eax  // global_5b7b3c_get
        mov ecx, dword ptr [ebx + 0x1c]
        lea edx, [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        lea eax, [eax + edx*4]
        test eax, eax
        jz L_4961c8
        test byte ptr [eax + 0x94], 0x10
        jz L_4961c8
        mov eax, dword ptr [eax]
        cmp eax, 0x7e
        jc L_4961c8
        cmp eax, 0x7f
        jbe L_49610c
        cmp eax, 0x84
        jnz L_4961c8
    L_49610c:
        fld dword ptr [esp + 0x58]
        fcomp dword ptr ds:[0x0055c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4961c8
        fld dword ptr [ebx + 0x8c]
        fdiv dword ptr [esp + 0x58]
        fcom dword ptr ds:[0x0055c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4961c6
        fcom dword ptr ds:[0x0055c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_496151
        fstp st(0)
        fld dword ptr ds:[0x0055c30c]
    L_496151:
        fld st(0)
        fmul dword ptr ds:[0x0055c7b0]
        lea eax, [esi + 0x78]
        push eax
        fadd dword ptr ds:[0x0055c7ac]
        mov eax, 0x54dd50
        call eax  // __ftol
        fmul dword ptr ds:[0x0055c7a8]
        mov bl, al
        and ebx, 0xff
        fadd dword ptr ds:[0x0055c7a4]
        or ebx, 0xffffff00
        shl ebx, 0x10
        mov eax, 0x54dd50
        call eax  // __ftol
        fld dword ptr [esp + 0x14]
        fsub dword ptr ds:[0x0055c30c]
        and eax, 0xff
        or ebx, eax
        push ebx
        push 0x40000000
        push ecx
        fstp dword ptr [esp]
        fld dword ptr [esp + 0x74]
        fsub dword ptr ds:[0x0055c434]
        push ecx
        mov ecx, dword ptr [esi + 0x8]
        fstp dword ptr [esp]
        push ecx
        push edi
        mov eax, 0x53bc60
        call eax  // fn_53bc60
        mov ebx, dword ptr [esp + 0x34]
        add esp, 0x1c
        jmp L_4961c8
    L_4961c6:
        fstp st(0)
    L_4961c8:
        mov edx, dword ptr [esp + 0x64]
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x24], edx
        mov dword ptr [esp + 0x28], eax
        fld dword ptr [ebx + 0x80]
        fcomp dword ptr ds:[0x0055c31c]
        fnstsw ax
        test ah, 0x41
        jnz L_49623a
        fld dword ptr [ebx + 0x80]
        fdiv dword ptr [esp + 0x5c]
        fst dword ptr [esp + 0x1c]
        fcomp dword ptr ds:[0x0055c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_49620e
        mov dword ptr [esp + 0x1c], 0x3f800000
    L_49620e:
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [esp + 0x64]
        mov eax, dword ptr [esi + 0x10]
        lea ebx, [esi + 0x78]
        push ebx
        push -1
        push 0x40000000
        push ecx
        push edx
        push eax
        push edi
        mov eax, 0x53b3e0
        call eax  // fn_53b3e0
        lea ecx, [esp + 0x38]
        push ebx
        push ecx
        push 0xffffff00
        jmp L_4962a2
    L_49623a:
        fld dword ptr [esp + 0x50]
        fcomp dword ptr ds:[0x0055c324]
        fnstsw ax
        test ah, 0x41
        jnz L_496270
        fld dword ptr [ebx + 0x84]
        fdiv dword ptr [esp + 0x50]
        fst dword ptr [esp + 0x1c]
        fcomp dword ptr ds:[0x0055c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_496278
        mov dword ptr [esp + 0x1c], 0x3f800000
        jmp L_496278
    L_496270:
        mov dword ptr [esp + 0x1c], 0x0
    L_496278:
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [esp + 0x64]
        mov eax, dword ptr [esi + 0x10]
        lea ebx, [esi + 0x78]
        push ebx
        push -1
        push 0x40000000
        push ecx
        push edx
        push eax
        push edi
        mov eax, 0x53b3e0
        call eax  // fn_53b3e0
        lea ecx, [esp + 0x38]
        push ebx
        push ecx
        push 0xffd40000
    L_4962a2:
        mov eax, dword ptr [esi + 0xc]
        lea edx, [esp + 0x4c]
        push 0x3fd9999a
        push edx
        push eax
        push edi
        mov eax, 0x53b920
        call eax  // fn_53b920
        fld dword ptr [esp + 0x48]
        fadd dword ptr ds:[0x0055c340]
        mov ecx, dword ptr [esp + 0x9c]
        add esp, 0x38
        test ebp, ebp
        mov dword ptr [esp + 0x24], ecx
        fstp dword ptr [esp + 0x28]
        jz L_49648e
        mov eax, dword ptr [ebp + 0x24]
        test al, 0x2
        jz L_4962eb
        mov dword ptr [esp + 0x1c], 0x0
        jmp L_4962ff
    L_4962eb:
        test al, 0x1
        jz L_4962f8
        mov edx, dword ptr [ebp + 0xc]
        mov dword ptr [esp + 0x1c], edx
        jmp L_4962ff
    L_4962f8:
        mov eax, dword ptr [ebp + 0x8]
        mov dword ptr [esp + 0x1c], eax
    L_4962ff:
        mov ecx, dword ptr [esp + 0x28]
        mov edx, dword ptr [esp + 0x64]
        mov eax, dword ptr [esi + 0x10]
        push ebx
        push -1
        push 0x40000000
        push ecx
        push edx
        push eax
        push edi
        mov eax, 0x53b3e0
        call eax  // fn_53b3e0
        mov ecx, dword ptr [esp + 0x88]
        add esp, 0x1c
        test byte ptr [ecx + 0xc], 0x8
        jz L_496335
        test byte ptr [esi + 0x60], 0x10
        jz L_49648e
    L_496335:
        mov ecx, dword ptr [esi + 0xc]
        lea edx, [esp + 0x1c]
        push ebx
        push edx
        push 0xff79bafd
        lea eax, [esp + 0x30]
        push 0x3fd9999a
        push eax
        push ecx
        push edi
        mov eax, 0x53b920
        call eax  // fn_53b920
        add esp, 0x1c
        jmp L_49648e
    L_49635c:
        test byte ptr [ebp + 0xc], 0x8
        jz L_496492
        mov eax, dword ptr [ebx + 0xcc]
        test eax, eax
        jz L_496492
        mov edx, dword ptr [ebp + 0x8]
        push edx
        mov eax, 0x4f0290
        call eax  // global_5b7e90_field_94_4f0290
        push eax
        mov eax, 0x4b03a0
        call eax  // slot_by_field40_164_4b03a0
        add esp, 0x8
        test eax, eax
        jz L_496492
        lea ecx, [esp + 0x44]
        push ecx
        push eax
        mov eax, 0x4b1470
        call eax  // add_slot_block_4b1470
        mov edx, dword ptr [ebx + 0xcc]
        push -1
        push -1
        push 0x247
        push edx
        mov eax, 0x5381c0
        call eax  // input_dispatch
        add esp, 0x18
        test eax, eax
        jz L_496492
        fld dword ptr [esp + 0x10]
        fadd dword ptr ds:[0x0055c340]
        mov ecx, dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x24], ecx
        fstp dword ptr [esp + 0x28]
        mov ecx, dword ptr [eax + 0x24]
        test cl, 0x2
        jz L_4963e1
        mov dword ptr [esp + 0x1c], 0x0
        jmp L_4963f6
    L_4963e1:
        test cl, 0x1
        jz L_4963ef
        mov edx, dword ptr [eax + 0xc]
        mov dword ptr [esp + 0x1c], edx
        jmp L_4963f6
    L_4963ef:
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x1c], eax
    L_4963f6:
        mov ecx, dword ptr [esp + 0x28]
        mov edx, dword ptr [esp + 0x64]
        mov eax, dword ptr [esi + 0x10]
        lea ebx, [esi + 0x78]
        push ebx
        push -1
        push 0x40000000
        push ecx
        push edx
        push eax
        push edi
        mov eax, 0x53b3e0
        call eax  // fn_53b3e0
        mov al, byte ptr [esi + 0x60]
        add esp, 0x1c
        fld dword ptr [esp + 0x28]
        test al, 0x10
        jz L_496469
        mov ecx, dword ptr [esp + 0x6c]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [esp + 0x2c]
        mov edx, dword ptr [ecx + 0x8]
        sub esp, 0x8
        fstp qword ptr [esp]
        push edx
        push 0x56b590
        mov eax, 0x531e00
        call eax  // bt_log
        mov edx, dword ptr [esi + 0xc]
        lea eax, [esp + 0x34]
        push ebx
        push eax
        push 0xff79bafd
        lea ecx, [esp + 0x48]
        push 0x3fd9999a
        push ecx
        push edx
        push edi
        mov eax, 0x53b920
        call eax  // fn_53b920
        add esp, 0x34
        jmp L_49648e
    L_496469:
        mov eax, dword ptr [esp + 0x6c]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [esp + 0x2c]
        mov ecx, dword ptr [eax + 0x8]
        sub esp, 0x8
        fstp qword ptr [esp]
        push ecx
        push 0x56b574
        mov eax, 0x531e00
        call eax  // bt_log
        add esp, 0x18
    L_49648e:
        mov ebp, dword ptr [esp + 0x6c]
    L_496492:
        mov eax, dword ptr [ebp + 0x8]
        mov ecx, dword ptr [esp + 0x14]
        cmp eax, ecx
        jnz L_4964e2
        cmp dword ptr [esp + 0x70], -1
        jz L_4966b2
        fld dword ptr [esp + 0x10]
        fsub dword ptr ds:[0x0055c7a0]
        lea ebx, [esi + 0x78]
        mov edx, dword ptr [esi + 0x14]
        push ebx
        push -1
        push 0x40000000
        push ecx
        fstp dword ptr [esp]
        fld dword ptr [esp + 0x74]
        fsub dword ptr ds:[0x0055c568]
        push ecx
        fstp dword ptr [esp]
        push edx
        push edi
        mov eax, 0x53bc60
        call eax  // fn_53bc60
        add esp, 0x1c
        push ebx
        jmp L_49667a
    L_4964e2:
        cmp eax, dword ptr [esi + 0x68]
        jnz L_4965b0
        mov eax, dword ptr [esp + 0x70]
        cmp eax, -1
        jz L_4966b2
        cmp eax, 0xf
        jnz L_49656f
        test byte ptr [esi + 0x60], 0x4
        jnz L_49656f
        fld dword ptr [ebp + 0x10]
        fcomp dword ptr ds:[0x0055c324]
        fnstsw ax
        test ah, 0x1
        jnz L_49656f
        fld dword ptr [ebp + 0x10]
        mov eax, 0x54dd50
        call eax  // __ftol
        mov ecx, eax
        mov eax, 0x55555556
        imul ecx
        fld dword ptr [esp + 0x10]
        fsub dword ptr ds:[0x0055c4d8]
        lea ecx, [esi + 0x78]
        mov eax, edx
        push ecx
        push 0xff0000ff
        push 0x40000000
        push 0x40000000
        shr eax, 0x1f
        push ecx
        add edx, eax
        mov eax, dword ptr [esp + 0x78]
        fstp dword ptr [esp]
        push eax
        push edx
        push 0x5610d4
        mov eax, 0x533ff0
        call eax  // va_format
        add esp, 0x8
        push eax
        mov eax, 0x402da0
        call eax  // global_5b1910_get
        push eax
        push edi
        mov eax, 0x538e70
        call eax  // string_glyphs_draw_minus_scaled_width_538e70
        add esp, 0x24
    L_49656f:
        fld dword ptr [esp + 0x10]
        fsub dword ptr ds:[0x0055c43c]
        lea ecx, [esi + 0x78]
        mov edx, dword ptr [esp + 0x70]
        push ecx
        push -1
        push 0x40000000
        push ecx
        mov eax, dword ptr [esi + edx*4 + 0x18]
        fstp dword ptr [esp]
        fld dword ptr [esp + 0x74]
        fsub dword ptr ds:[0x0055c728]
        push ecx
        fstp dword ptr [esp]
        push eax
        push edi
        mov eax, 0x53bc60
        call eax  // fn_53bc60
        add esp, 0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4965b0:
        mov ecx, dword ptr [esp + 0x70]
        lea eax, [ecx - 0x9]
        cmp eax, 0x7
        ja L_4966b2
        cmp eax, 0x6  // Sprungtabelle 0x4966bc: nur Index 6 (Fall 0xf) nach 0x496604, alle anderen 0x4965c7
        je L_496604
        jmp L_4965c7
    L_4965c7:
        fld dword ptr [esp + 0x10]
        fsub dword ptr ds:[0x0055c43c]
        lea edx, [esi + 0x78]
        mov eax, dword ptr [esi + ecx*4 + 0x18]
        push edx
        push -1
        push 0x40000000
        push ecx
        fstp dword ptr [esp]
        fld dword ptr [esp + 0x74]
        fsub dword ptr ds:[0x0055c728]
        push ecx
        fstp dword ptr [esp]
        push eax
        push edi
        mov eax, 0x53bc60
        call eax  // fn_53bc60
        add esp, 0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_496604:
        test byte ptr [esi + 0x60], 0x4
        jnz L_496676
        fld dword ptr [ebp + 0x10]
        fcomp dword ptr ds:[0x0055c324]
        fnstsw ax
        test ah, 0x1
        jnz L_496676
        fld dword ptr [ebp + 0x10]
        mov eax, 0x54dd50
        call eax  // __ftol
        mov ecx, eax
        mov eax, 0x55555556
        imul ecx
        fld dword ptr [esp + 0x10]
        fsub dword ptr ds:[0x0055c4d8]
        lea eax, [esi + 0x78]
        mov ecx, edx
        push eax
        push 0xff0000ff
        shr ecx, 0x1f
        push 0x40000000
        push 0x40000000
        push ecx
        add edx, ecx
        mov ecx, dword ptr [esp + 0x78]
        fstp dword ptr [esp]
        push ecx
        push edx
        push 0x5610d4
        mov eax, 0x533ff0
        call eax  // va_format
        add esp, 0x8
        push eax
        mov eax, 0x402da0
        call eax  // global_5b1910_get
        push eax
        push edi
        mov eax, 0x538e70
        call eax  // string_glyphs_draw_minus_scaled_width_538e70
        add esp, 0x24
    L_496676:
        lea edx, [esi + 0x78]
        push edx
    L_49667a:
        fld dword ptr [esp + 0x14]
        fsub dword ptr ds:[0x0055c43c]
        push -1
        push 0x40000000
        push ecx
        mov eax, dword ptr [esp + 0x80]
        fstp dword ptr [esp]
        fld dword ptr [esp + 0x74]
        fsub dword ptr ds:[0x0055c728]
        push ecx
        mov ecx, dword ptr [esi + eax*4 + 0x18]
        fstp dword ptr [esp]
        push ecx
        push edi
        mov eax, 0x53bc60
        call eax  // fn_53bc60
        add esp, 0x1c
    L_4966b2:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    }
}
RE_HOOK(0x495ea0, object_overlay_draw_495ea0, "83 ec 50 53 55 8b 6c 24 64");
