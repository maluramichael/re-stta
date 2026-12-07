// Nachbauten aus D3D.dll, Welle D5 (#3173): 0x10011f10 und 0x10014cb0, Beleg ghidra/dump.py --modul D3D <adresse>.
// Beide laufen 1:1 als naked Rumpf (x87-Werte im Register), absolute Adressen über Zellen va_X.
#include <cstdint>

#include "../hook.h"

namespace {

inline uint32_t u32(const void* p) {
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p));
}

// Jeder Zugriff des Originals auf eine absolute Adresse X der DLL geht über die Zelle va_X = X + delta (fill_va,
// einmalig): Speicheroperanden als push r / mov r, va_X / Befehl mit [r] / pop r (r im Befehl unbenutzt; lädt
// mov ein 32-Bit-Register, direkt über dieses Register), Aufrufe als call [va_X]. mov/push/pop/lea ändern weder
// Flags noch x87. Alle übrigen Befehle sind bytegleich mit dem Original (dumpbin gegen die Original-DLL).
bool g_va_ready = false;
uint32_t resolve_va(uint32_t a) {
    return u32(&d3d::global<char>(a));
}

uint32_t va_1000aa00;
uint32_t va_10011e90;
uint32_t va_10015a60;
uint32_t va_10015d20;
uint32_t va_10015d40;
uint32_t va_100172d0;
uint32_t va_10017504;
uint32_t va_100231b0;
uint32_t va_100231b4;
uint32_t va_100231c4;
uint32_t va_100bb290;
uint32_t va_100bb294;
uint32_t va_100bb298;
uint32_t va_100bb2c0;
uint32_t va_100bb2c4;
uint32_t va_100bb2c8;
uint32_t va_100bb2da;
uint32_t va_100bb3c8;
uint32_t va_100bb3cc;
uint32_t va_100bb3d0;
uint32_t va_100bb3d4;
uint32_t va_100bb3f0;
uint32_t va_100bbc78;
uint32_t va_100bbc7c;
uint32_t va_100bbc80;
uint32_t va_100bbc88;
uint32_t va_100bbc8c;
uint32_t va_100bbc90;
uint32_t va_100bbc98;
uint32_t va_100bbca0;
uint32_t va_100bbca8;
uint32_t va_100bbcac;
uint32_t va_100bbcb0;
uint32_t va_100bbe48;

void fill_va() {
    if (g_va_ready) return;
    va_1000aa00 = resolve_va(0x1000aa00);
    va_10011e90 = resolve_va(0x10011e90);
    va_10015a60 = resolve_va(0x10015a60);
    va_10015d20 = resolve_va(0x10015d20);
    va_10015d40 = resolve_va(0x10015d40);
    va_100172d0 = resolve_va(0x100172d0);
    va_10017504 = resolve_va(0x10017504);
    va_100231b0 = resolve_va(0x100231b0);
    va_100231b4 = resolve_va(0x100231b4);
    va_100231c4 = resolve_va(0x100231c4);
    va_100bb290 = resolve_va(0x100bb290);
    va_100bb294 = resolve_va(0x100bb294);
    va_100bb298 = resolve_va(0x100bb298);
    va_100bb2c0 = resolve_va(0x100bb2c0);
    va_100bb2c4 = resolve_va(0x100bb2c4);
    va_100bb2c8 = resolve_va(0x100bb2c8);
    va_100bb2da = resolve_va(0x100bb2da);
    va_100bb3c8 = resolve_va(0x100bb3c8);
    va_100bb3cc = resolve_va(0x100bb3cc);
    va_100bb3d0 = resolve_va(0x100bb3d0);
    va_100bb3d4 = resolve_va(0x100bb3d4);
    va_100bb3f0 = resolve_va(0x100bb3f0);
    va_100bbc78 = resolve_va(0x100bbc78);
    va_100bbc7c = resolve_va(0x100bbc7c);
    va_100bbc80 = resolve_va(0x100bbc80);
    va_100bbc88 = resolve_va(0x100bbc88);
    va_100bbc8c = resolve_va(0x100bbc8c);
    va_100bbc90 = resolve_va(0x100bbc90);
    va_100bbc98 = resolve_va(0x100bbc98);
    va_100bbca0 = resolve_va(0x100bbca0);
    va_100bbca8 = resolve_va(0x100bbca8);
    va_100bbcac = resolve_va(0x100bbcac);
    va_100bbcb0 = resolve_va(0x100bbcb0);
    va_100bbe48 = resolve_va(0x100bbe48);
    g_va_ready = true;
}

// Rumpf von 0x10011f10 1:1, absolute Adressen über va_*.
__declspec(naked) uint32_t __cdecl asm_10011f10(int /*i*/, uint32_t /*v*/) {
    __asm {
        mov eax, va_100bbc78
        mov eax, [eax]
        mov ecx, va_100bbca0
        mov ecx, dword ptr [ecx]
        sub esp, 0xa0
        cmp eax, ecx
        jnz l_10011f44
        mov ecx, dword ptr [esp + 0xa8]
        mov edx, dword ptr [esp + 0xa4]
        push ecx
        push edx
        call dword ptr [va_10011e90]
        add esp, 0x8
        add esp, 0xa0
        ret
    l_10011f44:
        mov eax, dword ptr [esp + 0xa8]
        mov ecx, dword ptr [esp + 0xa4]
        push eax
        push ecx
        call dword ptr [va_10011e90]
        mov eax, va_100bb3cc
        mov eax, [eax]
        mov ecx, va_100bb3d0
        mov ecx, dword ptr [ecx]
        mov edx, va_100bb3c8
        mov edx, dword ptr [edx]
        mov dword ptr [esp + 0x18], eax
        mov eax, va_100bb2c4
        mov eax, [eax]
        mov dword ptr [esp + 0x1c], ecx
        mov ecx, va_100bb2c8
        mov ecx, dword ptr [ecx]
        mov dword ptr [esp + 0x30], eax
        xor eax, eax
        mov dword ptr [esp + 0x14], edx
        push ecx
        mov ecx, va_100bb2da
        mov ax, [ecx]
        pop ecx
        mov edx, va_100bb2c0
        mov edx, dword ptr [edx]
        mov dword ptr [esp + 0x34], ecx
        mov ecx, va_100bbc90
        mov ecx, dword ptr [ecx]
        lea eax, [eax + eax*0x2]
        mov dword ptr [esp + 0x2c], edx
        fld dword ptr [ecx]
        shl eax, 0x2
        add esp, 0x8
        push ecx
        mov ecx, va_100bbca8
        fsub dword ptr [ecx + eax]
        pop ecx
        fld dword ptr [ecx + 0x4]
        push ecx
        mov ecx, va_100bbcac
        fsub dword ptr [ecx + eax]
        pop ecx
        fld dword ptr [ecx + 0x8]
        push ecx
        mov ecx, va_100bbcb0
        fsub dword ptr [ecx + eax]
        pop ecx
        fld dword ptr [esp + 0x14]
        fmul st(0), st(1)
        fld dword ptr [esp + 0x10]
        fmul st(0), st(3)
        mov eax, va_100bbc98
        mov eax, [eax]
        and eax, 0xffff
        faddp st(1), st(0)
        fld dword ptr [esp + 0xc]
        fmul st(0), st(4)
        lea eax, [eax + eax*0x2]
        shl eax, 0x2
        faddp st(1), st(0)
        _emit 0xd9  // fstp dword ptr [esp] (Originalbytes d9 5c 24 00)
        _emit 0x5c
        _emit 0x24
        _emit 0x00
        fstp st(0)
        fstp st(0)
        fstp st(0)
        fld dword ptr [ecx]
        push ecx
        mov ecx, va_100bbca8
        fsub dword ptr [ecx + eax]
        pop ecx
        fld dword ptr [ecx + 0x4]
        push ecx
        mov ecx, va_100bbcac
        fsub dword ptr [ecx + eax]
        pop ecx
        fld dword ptr [ecx + 0x8]
        push ecx
        mov ecx, va_100bbcb0
        fsub dword ptr [ecx + eax]
        pop ecx
        fld dword ptr [esp + 0x14]
        fmul st(0), st(1)
        fld dword ptr [esp + 0x10]
        fmul st(0), st(3)
        faddp st(1), st(0)
        fld dword ptr [esp + 0xc]
        fmul st(0), st(4)
        faddp st(1), st(0)
        fstp st(3)
        fstp st(0)
        fstp st(0)
        _emit 0xd8  // fcom dword ptr [esp] (Originalbytes d8 54 24 00)
        _emit 0x54
        _emit 0x24
        _emit 0x00
        fnstsw ax
        test ah, 0x1
        jz l_1001203b
        _emit 0xd9  // fstp dword ptr [esp] (Originalbytes d9 5c 24 00)
        _emit 0x5c
        _emit 0x24
        _emit 0x00
        jmp l_1001203d
    l_1001203b:
        fstp st(0)
    l_1001203d:
        mov eax, va_100bbc7c
        mov eax, [eax]
        fld dword ptr [ecx]
        and eax, 0xffff
        lea eax, [eax + eax*0x2]
        shl eax, 0x2
        push ecx
        mov ecx, va_100bbca8
        fsub dword ptr [ecx + eax]
        pop ecx
        fld dword ptr [ecx + 0x4]
        push ecx
        mov ecx, va_100bbcac
        fsub dword ptr [ecx + eax]
        pop ecx
        fld dword ptr [ecx + 0x8]
        push ecx
        mov ecx, va_100bbcb0
        fsub dword ptr [ecx + eax]
        pop ecx
        fld dword ptr [esp + 0x14]
        fmul st(0), st(1)
        fld dword ptr [esp + 0x10]
        fmul st(0), st(3)
        faddp st(1), st(0)
        fld dword ptr [esp + 0xc]
        fmul st(0), st(4)
        faddp st(1), st(0)
        fstp st(3)
        fstp st(0)
        fstp st(0)
        _emit 0xd8  // fcom dword ptr [esp] (Originalbytes d8 54 24 00)
        _emit 0x54
        _emit 0x24
        _emit 0x00
        fnstsw ax
        test ah, 0x1
        jz l_10012094
        _emit 0xd9  // fstp dword ptr [esp] (Originalbytes d9 5c 24 00)
        _emit 0x5c
        _emit 0x24
        _emit 0x00
        jmp l_10012096
    l_10012094:
        fstp st(0)
    l_10012096:
        mov eax, va_100bbc80
        mov eax, [eax]
        test byte ptr [eax + 0x14], 0x1
        jz l_100120a9
        push eax
        mov eax, va_100231b0
        fld dword ptr [eax]
        pop eax
        jmp l_100120ae
    l_100120a9:
        fld dword ptr [eax + 0x70]
        fchs
    l_100120ae:
        _emit 0xd9  // fld dword ptr [esp] (Originalbytes d9 44 24 00)
        _emit 0x44
        _emit 0x24
        _emit 0x00
        fcomp dword ptr [eax + 0x70]
        fnstsw ax
        test ah, 0x1
        jz l_10012625
        _emit 0xd9  // fld dword ptr [esp] (Originalbytes d9 44 24 00)
        _emit 0x44
        _emit 0x24
        _emit 0x00
        fcomp st(1)
        fnstsw ax
        test ah, 0x41
        fstp st(0)
        jnz l_10012627
        push ebx
        push esi
        lea edx, [esp + 0x2c]
        push edi
        push edx
        call dword ptr [va_10015d40]
        mov eax, va_100bb290
        mov eax, [eax]
        mov ecx, va_100bb294
        mov ecx, dword ptr [ecx]
        fstp st(0)
        fld dword ptr [esp + 0x10]
        fchs
        fld st(0)
        fmul dword ptr [esp + 0x1c]
        mov edx, va_100bb298
        mov edx, dword ptr [edx]
        mov dword ptr [esp + 0x40], eax
        mov eax, va_100bbc8c
        mov eax, [eax]
        mov dword ptr [esp + 0x44], ecx
        fstp dword ptr [esp + 0x28]
        lea ecx, [eax*0x8 + 0x0]
        mov dword ptr [esp + 0x48], edx
        sub ecx, eax
        xor eax, 0x1
        fld st(0)
        fmul dword ptr [esp + 0x20]
        lea edx, [eax*0x8 + 0x0]
        lea edi, [esp + ecx*0x4 + 0x5c]
        sub edx, eax
        mov eax, va_100bbc80
        mov eax, [eax]
        fstp dword ptr [esp + 0x2c]
        mov ecx, dword ptr [eax + 0x78]
        mov eax, va_100bbc90
        mov eax, [eax]
        fmul dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x28]
        fadd dword ptr [eax]
        mov dword ptr [esp + 0x14], ecx
        mov ecx, va_100bbc98
        mov ecx, dword ptr [ecx]
        and ecx, 0xffff
        lea ebx, [esp + edx*0x4 + 0x5c]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [eax + 0x4]
        lea edx, [ecx + ecx*0x2]
        fstp dword ptr [esp + 0x2c]
        push eax
        mov eax, va_100bbca8
        lea esi, [eax + edx*0x4]
        pop eax
        fadd dword ptr [eax + 0x8]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [eax]
        fsub dword ptr [esi]
        fld dword ptr [eax + 0x4]
        fsub dword ptr [esi + 0x4]
        fld dword ptr [eax + 0x8]
        fsub dword ptr [esi + 0x8]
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
        call dword ptr [va_10015d20]
        mov ecx, va_100bbc80
        mov ecx, dword ptr [ecx]
        add esp, 0x4
        fmul dword ptr [ecx + 0x78]
        push eax
        mov eax, va_100231b4
        fsubr dword ptr [eax]
        pop eax
        push eax
        mov eax, va_100231b0
        fcom dword ptr [eax]
        pop eax
        fnstsw ax
        test ah, 0x1
        jz l_100121d7
        fstp st(0)
        push eax
        mov eax, va_100231b0
        fld dword ptr [eax]
        pop eax
    l_100121d7:
        fld st(0)
        fmul dword ptr [ecx + 0xa0]
        lea eax, [esp + 0x14]
        push eax
        fstp dword ptr [esp + 0x4c]
        fld st(0)
        fmul dword ptr [ecx + 0xa4]
        fstp dword ptr [esp + 0x50]
        fld st(0)
        fmul dword ptr [ecx + 0xa8]
        fstp dword ptr [esp + 0x54]
        fmul dword ptr [ecx + 0xac]
        lea ecx, [esp + 0x4c]
        push ecx
        fstp dword ptr [esp + 0x5c]
        call dword ptr [va_10015a60]
        fld dword ptr [esi]
        fsub dword ptr [esp + 0x2c]
        fld dword ptr [esi + 0x4]
        fsub dword ptr [esp + 0x30]
        fld dword ptr [esi + 0x8]
        fsub dword ptr [esp + 0x34]
        fld st(0)
        fmul dword ptr [esp + 0x4c]
        fld st(2)
        fmul dword ptr [esp + 0x48]
        add edi, 0x8
        faddp st(1), st(0)
        fld st(3)
        fmul dword ptr [esp + 0x44]
        faddp st(1), st(0)
        fmul dword ptr [esp + 0x18]
        push eax
        mov eax, va_100231c4
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [edi + 0xc]
        fxch st(2)
        fmul dword ptr [esp + 0x38]
        fxch st(2)
        fmul dword ptr [esp + 0x40]
        faddp st(2), st(0)
        fmul dword ptr [esp + 0x3c]
        mov dword ptr [edi - 0x8], 0x0
        faddp st(1), st(0)
        fmul dword ptr [esp + 0x18]
        push eax
        mov eax, va_100231c4
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [edi + 0x10]
        mov edx, dword ptr [esp + 0x1c]
        mov dword ptr [edi - 0x4], edx
        mov eax, va_100bbc98
        mov eax, [eax]
        and eax, 0xffff
        lea eax, [eax + eax*0x2]
        push edx
        mov edx, va_100bbca8
        lea ecx, [edx + eax*0x4]
        pop edx
        mov edx, va_100bbca8
        mov edx, dword ptr [edx + eax*0x4]
        mov dword ptr [edi], edx
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edi + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edi + 0x8], ecx
        mov eax, va_100bbc7c
        mov eax, [eax]
        and eax, 0xffff
        lea edx, [eax + eax*0x2]
        mov eax, va_100bbc90
        mov eax, [eax]
        fld dword ptr [eax]
        push eax
        mov eax, va_100bbca8
        fsub dword ptr [eax + edx*0x4]
        pop eax
        fld dword ptr [eax + 0x4]
        push eax
        mov eax, va_100bbcac
        fsub dword ptr [eax + edx*0x4]
        pop eax
        fld dword ptr [eax + 0x8]
        push eax
        mov eax, va_100bbca8
        lea esi, [eax + edx*0x4]
        pop eax
        fsub dword ptr [esi + 0x8]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        add esp, 0x4
        faddp st(1), st(0)
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st(0)
        fstp dword ptr [esp]
        fstp st(0)
        fstp st(0)
        fstp st(0)
        call dword ptr [va_10015d20]
        mov ecx, va_100bbc80
        mov ecx, dword ptr [ecx]
        add esp, 0x4
        fmul dword ptr [ecx + 0x78]
        push eax
        mov eax, va_100231b4
        fsubr dword ptr [eax]
        pop eax
        push eax
        mov eax, va_100231b0
        fcom dword ptr [eax]
        pop eax
        fnstsw ax
        test ah, 0x1
        jz l_10012320
        fstp st(0)
        push eax
        mov eax, va_100231b0
        fld dword ptr [eax]
        pop eax
    l_10012320:
        fld st(0)
        fmul dword ptr [ecx + 0xa0]
        lea eax, [esp + 0x14]
        push eax
        fstp dword ptr [esp + 0x4c]
        fld st(0)
        fmul dword ptr [ecx + 0xa4]
        fstp dword ptr [esp + 0x50]
        fld st(0)
        fmul dword ptr [ecx + 0xa8]
        fstp dword ptr [esp + 0x54]
        fmul dword ptr [ecx + 0xac]
        lea ecx, [esp + 0x4c]
        push ecx
        fstp dword ptr [esp + 0x5c]
        call dword ptr [va_10015a60]
        fld dword ptr [esi]
        fsub dword ptr [esp + 0x2c]
        fld dword ptr [esi + 0x4]
        fsub dword ptr [esp + 0x30]
        fld dword ptr [esi + 0x8]
        fsub dword ptr [esp + 0x34]
        fld st(0)
        fmul dword ptr [esp + 0x4c]
        fld st(2)
        fmul dword ptr [esp + 0x48]
        add ebx, 0x8
        faddp st(1), st(0)
        fld st(3)
        fmul dword ptr [esp + 0x44]
        faddp st(1), st(0)
        fmul dword ptr [esp + 0x18]
        push eax
        mov eax, va_100231c4
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [ebx + 0xc]
        fxch st(2)
        fmul dword ptr [esp + 0x38]
        fxch st(2)
        fmul dword ptr [esp + 0x40]
        faddp st(2), st(0)
        fmul dword ptr [esp + 0x3c]
        mov dword ptr [ebx - 0x8], 0x0
        faddp st(1), st(0)
        fmul dword ptr [esp + 0x18]
        push eax
        mov eax, va_100231c4
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [ebx + 0x10]
        mov edx, dword ptr [esp + 0x1c]
        mov dword ptr [ebx - 0x4], edx
        mov eax, va_100bbc7c
        mov eax, [eax]
        and eax, 0xffff
        lea eax, [eax + eax*0x2]
        push edx
        mov edx, va_100bbca8
        lea ecx, [edx + eax*0x4]
        pop edx
        mov edx, va_100bbca8
        mov edx, dword ptr [edx + eax*0x4]
        mov dword ptr [ebx], edx
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [ebx + 0x4], eax
        xor eax, eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [ebx + 0x8], ecx
        push ecx
        mov ecx, va_100bb2da
        mov ax, [ecx]
        pop ecx
        lea edx, [eax + eax*0x2]
        mov eax, va_100bbc90
        mov eax, [eax]
        fld dword ptr [eax]
        push eax
        mov eax, va_100bbca8
        fsub dword ptr [eax + edx*0x4]
        pop eax
        fld dword ptr [eax + 0x4]
        push eax
        mov eax, va_100bbcac
        fsub dword ptr [eax + edx*0x4]
        pop eax
        fld dword ptr [eax + 0x8]
        push eax
        mov eax, va_100bbca8
        lea esi, [eax + edx*0x4]
        pop eax
        fsub dword ptr [esi + 0x8]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        add esp, 0x4
        faddp st(1), st(0)
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st(0)
        fstp dword ptr [esp]
        fstp st(0)
        fstp st(0)
        fstp st(0)
        call dword ptr [va_10015d20]
        mov ecx, va_100bbc80
        mov ecx, dword ptr [ecx]
        add esp, 0x4
        fmul dword ptr [ecx + 0x78]
        push eax
        mov eax, va_100231b4
        fsubr dword ptr [eax]
        pop eax
        push eax
        mov eax, va_100231b0
        fcom dword ptr [eax]
        pop eax
        fnstsw ax
        test ah, 0x1
        jz l_10012467
        fstp st(0)
        push eax
        mov eax, va_100231b0
        fld dword ptr [eax]
        pop eax
    l_10012467:
        fld st(0)
        fmul dword ptr [ecx + 0xa0]
        lea eax, [esp + 0x14]
        push eax
        fstp dword ptr [esp + 0x4c]
        fld st(0)
        fmul dword ptr [ecx + 0xa4]
        fstp dword ptr [esp + 0x50]
        fld st(0)
        fmul dword ptr [ecx + 0xa8]
        fstp dword ptr [esp + 0x54]
        fmul dword ptr [ecx + 0xac]
        lea ecx, [esp + 0x4c]
        push ecx
        fstp dword ptr [esp + 0x5c]
        call dword ptr [va_10015a60]
        fld dword ptr [esi]
        fsub dword ptr [esp + 0x2c]
        fld dword ptr [esi + 0x4]
        fsub dword ptr [esp + 0x30]
        fld dword ptr [esi + 0x8]
        fsub dword ptr [esp + 0x34]
        fld st(0)
        fmul dword ptr [esp + 0x4c]
        fld st(2)
        fmul dword ptr [esp + 0x48]
        mov edx, dword ptr [esp + 0x1c]
        xor eax, eax
        push ecx
        mov ecx, va_100bb2da
        mov ax, [ecx]
        pop ecx
        mov dword ptr [esp + 0x9c], edx
        faddp st(1), st(0)
        fld st(3)
        fmul dword ptr [esp + 0x44]
        lea eax, [eax + eax*0x2]
        add esp, 0x8
        mov dword ptr [esp + 0x90], 0x0
        faddp st(1), st(0)
        push edx
        mov edx, va_100bbca8
        lea ecx, [edx + eax*0x4]
        pop edx
        pop edi
        pop esi
        pop ebx
        fmul dword ptr [esp + 0x4]
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x8c], edx
        mov edx, va_100bbc80
        mov edx, dword ptr [edx]
        push eax
        mov eax, va_100231c4
        fadd dword ptr [eax]
        pop eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x90], eax
        mov ecx, dword ptr [ecx + 0x8]
        fstp dword ptr [esp + 0x98]
        fxch st(2)
        fmul dword ptr [esp + 0x24]
        fxch st(2)
        fmul dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x94], ecx
        faddp st(2), st(0)
        fmul dword ptr [esp + 0x28]
        faddp st(1), st(0)
        fmul dword ptr [esp + 0x4]
        push eax
        mov eax, va_100231c4
        fadd dword ptr [eax]
        pop eax
        fstp dword ptr [esp + 0x9c]
        mov eax, dword ptr [edx + 0x94]
        dec eax
        jz l_100125e7
        dec eax
        jz l_100125a9
        dec eax
        jnz l_10012627
        mov eax, va_100bbe48
        mov eax, [eax]
        mov edx, va_100bbc88
        mov edx, dword ptr [edx]
        lea ecx, [esp + 0xc]
        push eax
        push ecx
        mov ecx, va_100bb3f0
        mov ecx, dword ptr [ecx]
        push edx
        push 0x1
        mov edx, dword ptr [ecx + 0x140]
        lea eax, [esp + 0x5c]
        push 0x3
        push eax
        mov eax, va_100bb3d4
        mov eax, [eax]
        push edx
        push eax
        call dword ptr [va_1000aa00]
        add esp, 0x20
        add esp, 0xa0
        ret
    l_100125a9:
        mov ecx, va_100bbe48
        mov ecx, dword ptr [ecx]
        mov eax, va_100bbc88
        mov eax, [eax]
        lea edx, [esp + 0xc]
        push ecx
        push edx
        mov edx, va_100bb3f0
        mov edx, dword ptr [edx]
        push eax
        push 0x1
        mov eax, dword ptr [edx + 0x148]
        lea ecx, [esp + 0x5c]
        push 0x3
        push ecx
        mov ecx, va_100bb3d4
        mov ecx, dword ptr [ecx]
        push eax
        push ecx
        call dword ptr [va_1000aa00]
        add esp, 0x20
        add esp, 0xa0
        ret
    l_100125e7:
        mov edx, va_100bbe48
        mov edx, dword ptr [edx]
        mov ecx, va_100bbc88
        mov ecx, dword ptr [ecx]
        lea eax, [esp + 0xc]
        push edx
        push eax
        mov eax, va_100bb3f0
        mov eax, [eax]
        push ecx
        push 0x1
        mov ecx, dword ptr [eax + 0x140]
        lea edx, [esp + 0x5c]
        push 0x3
        push edx
        mov edx, va_100bb3d4
        mov edx, dword ptr [edx]
        push ecx
        push edx
        call dword ptr [va_1000aa00]
        add esp, 0x20
        add esp, 0xa0
        ret
    l_10012625:
        fstp st(0)
    l_10012627:
        add esp, 0xa0
        ret
    }
}

// Rumpf von 0x10014cb0 1:1, absolute Adressen über va_*.
__declspec(naked) uint32_t __cdecl asm_10014cb0(uint32_t, uint32_t, uint32_t, uint32_t, int32_t*, uint32_t) {
    __asm {
        sub esp, 0x164
        push ebx
        mov ebx, dword ptr [esp + 0x174]
        push ebp
        mov eax, 0x7c
        push esi
        lea ecx, [esp + 0xf4]
        push edi
        mov dword ptr [esp + 0x7c], eax
        mov dword ptr [esp + 0xf8], eax
        mov eax, dword ptr [ebx]
        push ecx
        push ebx
        mov dword ptr [esp + 0x20], 0x3f800000
        call dword ptr [eax + 0x58]
        mov eax, dword ptr [esp + 0x17c]
        lea ecx, [esp + 0x7c]
        push ecx
        push eax
        mov edx, dword ptr [eax]
        call dword ptr [edx + 0x58]
        mov eax, dword ptr [esp + 0x18c]
        mov edi, dword ptr [esp + 0x188]
        mov ecx, dword ptr [esp + 0x84]
        mov edx, dword ptr [esp + 0x88]
        xor ebp, ebp
        cmp eax, ebp
        jz l_10014d75
        mov eax, dword ptr [edi + 0x8]
        mov esi, dword ptr [edi]
        sub eax, esi
        mov dword ptr [esp + 0x14], ebp
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [edi + 0xc]
        fild dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], edx
        mov esi, dword ptr [edi + 0x4]
        fild qword ptr [esp + 0x10]
        sub eax, esi
        mov dword ptr [esp + 0x14], ebp
        fdivp st(1), st(0)
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], ecx
        fild qword ptr [esp + 0x10]
        fdivp st(1), st(0)
        fstp dword ptr [esp + 0x1c]
        fcom dword ptr [esp + 0x1c]
        fnstsw ax
        test ah, 0x41
        jnz l_10014d71
        mov eax, dword ptr [esp + 0x1c]
        fstp st(0)
        mov dword ptr [esp + 0x18], eax
        jmp l_10014d75
    l_10014d71:
        fstp dword ptr [esp + 0x18]
    l_10014d75:
        mov eax, dword ptr [edi + 0x8]
        mov esi, dword ptr [edi]
        add eax, esi
        mov dword ptr [esp + 0x14], ebp
        mov dword ptr [esp + 0x10], eax
        mov esi, dword ptr [edi + 0xc]
        fild dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], edx
        mov edx, dword ptr [edi + 0x4]
        fild qword ptr [esp + 0x10]
        add edx, esi
        mov dword ptr [esp + 0x1c], ecx
        mov dword ptr [esp + 0x10], edx
        mov dword ptr [esp + 0x20], ebp
        fmul dword ptr [esp + 0x18]
        fld st(1)
        push eax
        mov eax, va_100231c4
        fmul dword ptr [eax]
        pop eax
        fld st(1)
        push eax
        mov eax, va_100231c4
        fmul dword ptr [eax]
        pop eax
        mov esi, dword ptr [esp + 0x184]
        lea eax, [esp + 0x3c]
        lea ecx, [esp + 0x2c]
        push eax
        fsubp st(1), st(0)
        lea edx, [esp + 0x60]
        push ecx
        push edx
        fstp dword ptr [esp + 0x68]
        fild dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x1c]
        fild qword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x1c]
        push eax
        mov eax, va_100231c4
        fmul dword ptr [eax]
        pop eax
        fld dword ptr [esp + 0x28]
        push eax
        mov eax, va_100231c4
        fmul dword ptr [eax]
        pop eax
        fsubp st(1), st(0)
        fstp dword ptr [esp + 0x6c]
        fadd st(0), st(1)
        push eax
        mov eax, va_100231c4
        fmul dword ptr [eax]
        pop eax
        fstp dword ptr [esp + 0x70]
        fstp st(0)
        fld dword ptr [esp + 0x28]
        fadd dword ptr [esp + 0x1c]
        push eax
        mov eax, va_100231c4
        fmul dword ptr [eax]
        pop eax
        fstp dword ptr [esp + 0x74]
        fild dword ptr [esi + 0x10]
        fst dword ptr [esp + 0x3c]
        fild dword ptr [esi + 0xc]
        fst dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x38]
        fild dword ptr [esi + 0x18]
        fadd st(0), st(1)
        fstp dword ptr [esp + 0x44]
        fstp st(0)
        fild dword ptr [esi + 0x14]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x40]
        call dword ptr [va_100172d0]
        add esp, 0xc
        cmp eax, 0x1
        jnz l_10015031
        fld dword ptr [esp + 0x34]
        fsub dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x3c]
        fsub dword ptr [esp + 0x2c]
        mov eax, dword ptr [esp + 0x100]
        mov dword ptr [esp + 0x14], ebp
        mov dword ptr [esp + 0x10], eax
        mov ecx, dword ptr [esp + 0x104]
        fdiv st(0), st(1)
        fmul dword ptr [esi + 0x28]
        fadd dword ptr [esi + 0x20]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x44]
        fsub dword ptr [esp + 0x34]
        fdivrp st(1), st(0)
        push eax
        mov eax, va_100231b4
        fadd dword ptr [eax]
        pop eax
        fmul dword ptr [esi + 0x28]
        fadd dword ptr [esi + 0x20]
        fld dword ptr [esp + 0x38]
        fsub dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x40]
        fsub dword ptr [esp + 0x30]
        fdiv st(0), st(1)
        fmul dword ptr [esi + 0x2c]
        fadd dword ptr [esi + 0x24]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x48]
        fsub dword ptr [esp + 0x38]
        fdivrp st(1), st(0)
        push eax
        mov eax, va_100231b4
        fadd dword ptr [eax]
        pop eax
        fmul dword ptr [esi + 0x2c]
        fadd dword ptr [esi + 0x24]
        fild qword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], ecx
        mov dword ptr [esp + 0x14], ebp
        fld st(0)
        fmul dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x20]
        fild qword ptr [esp + 0x10]
        fst dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x1c]
        fmul st(0), st(1)
        fstp dword ptr [esp + 0x28]
        fstp st(0)
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x20]
        call dword ptr [va_10017504]
        fld dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x50], eax
        call dword ptr [va_10017504]
        fld dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x4c], eax
        call dword ptr [va_10017504]
        mov dword ptr [esp + 0x58], eax
        call dword ptr [va_10017504]
        mov edx, dword ptr [edi + 0x8]
        mov dword ptr [esp + 0x54], eax
        mov eax, dword ptr [edi]
        mov dword ptr [esp + 0x14], ebp
        add edx, eax
        mov eax, dword ptr [esp + 0x88]
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], eax
        push eax
        mov eax, va_100231c4
        fmul dword ptr [eax]
        pop eax
        fild qword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x18]
        push eax
        mov eax, va_100231c4
        fmul dword ptr [eax]
        pop eax
        fsubp st(1), st(0)
        fld dword ptr [esp + 0x3c]
        mov ecx, dword ptr [edi + 0x4]
        mov esi, dword ptr [edi + 0xc]
        fsub st(0), st(1)
        mov edx, dword ptr [esp + 0x84]
        add ecx, esi
        mov dword ptr [esp + 0x10], ecx
        mov dword ptr [esp + 0x14], ebp
        fstp dword ptr [esp + 0x1c]
        fsubr dword ptr [esp + 0x44]
        fild dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], edx
        push eax
        mov eax, va_100231c4
        fmul dword ptr [eax]
        pop eax
        fild qword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x18]
        push eax
        mov eax, va_100231c4
        fmul dword ptr [eax]
        pop eax
        fsubp st(1), st(0)
        fld dword ptr [esp + 0x40]
        fsub st(0), st(1)
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x48]
        fsub st(0), st(1)
        fstp dword ptr [esp + 0x28]
        fstp st(0)
        fld dword ptr [esp + 0x1c]
        fdiv dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x1c]
        fdiv dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x20]
        fdiv dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x28]
        fdiv dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x28]
        call dword ptr [va_10017504]
        fld dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x70], eax
        call dword ptr [va_10017504]
        fld dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x6c], eax
        call dword ptr [va_10017504]
        mov dword ptr [esp + 0x78], eax
        call dword ptr [va_10017504]
        mov edx, dword ptr [esp + 0x17c]
        push ebp
        lea ecx, [esp + 0x70]
        push ebp
        push ecx
        lea ecx, [esp + 0x58]
        mov dword ptr [esp + 0x80], eax
        mov eax, dword ptr [ebx]
        push edx
        push ecx
        push ebx
        call dword ptr [eax + 0x14]
    l_10015031:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x164
        ret
    }
}

}  // namespace

// 0x10011e90(i, v), dann (wenn [0x100bbc78] != [0x100bbca0]) kleinster Abstand der Ecken [0x100bb2da], [0x100bbc98],
// [0x100bbc7c] (Tabelle 0x100bbca8) zum Punkt [0x100bbc90] längs der Normale 0x100bb3c8; liegt er in (0 bzw. -[L+0x70],
// [L+0x70]), L = [0x100bbc80]: Dreieck mit Farbe max(1 - Abstand * [L+0x78], 0) * L+0xa0 (0x10015a60) und uv aus den
// Achsen 0x100bb290/0x100bb2c0 über 0x1000aa00, Textur [0x100bb3f0]+0x140/+0x148 nach [L+0x94]. Rumpf naked (x87).
// FUNCTION: D3D 0x10011f10
uint32_t __cdecl patch_tri_emit_projected_10011f10(int i, uint32_t v) {
    fill_va();
    return asm_10011f10(i, v);
}
D3D_HOOK(0x10011f10, patch_tri_emit_projected_10011f10, "a1 78 bc 0b 10 8b 0d a0 bc 0b 10");

// Blittet den Teil des Videobilds src, der auf den Eintrag e fällt (Rechteck e+0xc..+0x18), in die Oberfläche dst:
// Bild mittig in rc, Maßstab 1.0 bzw. bei fit das kleinere Verhältnis rc zu Bildgröße (GetSurfaceDesc); Schnitt über
// 0x100172d0, bei Ergebnis 1 Blt mit Ziel e+0x20 + Anteil * e+0x28 (mal Größe von dst). ctx unbenutzt. Rumpf naked
// (x87, __ftol). EAX: Ergebnis von Blt bzw. 0x100172d0.
// FUNCTION: D3D 0x10014cb0
uint32_t __cdecl video_frame_blit_entry_10014cb0(uint32_t ctx, uint32_t src, uint32_t dst, uint32_t e, int32_t* rc,
                                                 uint32_t fit) {
    fill_va();
    return asm_10014cb0(ctx, src, dst, e, rc, fit);
}
D3D_HOOK(0x10014cb0, video_frame_blit_entry_10014cb0, "81 ec 64 01 00 00 53");
