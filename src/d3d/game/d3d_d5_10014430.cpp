// Nachbauten aus D3D.dll, Welle D5 (#3173): 0x10014430 und 0x10016d20, Beleg ghidra/dump.py --modul D3D <adresse>.
// Beide laufen 1:1 als naked Rumpf (x87-Werte im Register, Selbstaufruf), absolute Adressen über Zellen va_X.
#include <cstdint>

#include "../hook.h"

namespace {

inline uint32_t u32(const void* p) {
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p));
}

// Jeder Zugriff des Originals auf eine absolute Adresse X der DLL geht über die Zelle va_X = X + delta (fill_va,
// einmalig): Speicheroperanden als push r / mov r, va_X / Befehl mit [r] / pop r (r im Befehl unbenutzt; lädt
// mov ein 32-Bit-Register, direkt über dieses Register), Aufrufe als call [va_X], Adressen als Direktwert als
// push [va_X] bzw. mov reg, [va_X], Direktwert in den Speicher über ein gesichertes Register (ESP-Versatz +4).
// mov/push/pop ändern weder Flags noch x87. Alle übrigen Befehle sind bytegleich mit dem Original (dumpbin).
bool g_va_ready = false;
uint32_t resolve_va(uint32_t a) {
    return u32(&d3d::global<char>(a));
}

uint32_t va_10013ff0;
uint32_t va_100141a0;
uint32_t va_10014220;
uint32_t va_10014430;
uint32_t va_10015a60;
uint32_t va_10015ca0;
uint32_t va_10016100;
uint32_t va_100231b0;
uint32_t va_10028880;
uint32_t va_100baaac;
uint32_t va_100bb22c;
uint32_t va_100bb27c;
uint32_t va_100cb000;
uint32_t va_100cb800;
uint32_t va_100cc000;
uint32_t va_100cd000;
uint32_t va_100d2400;

void fill_va() {
    if (g_va_ready) return;
    va_10013ff0 = resolve_va(0x10013ff0);
    va_100141a0 = resolve_va(0x100141a0);
    va_10014220 = resolve_va(0x10014220);
    va_10014430 = resolve_va(0x10014430);
    va_10015a60 = resolve_va(0x10015a60);
    va_10015ca0 = resolve_va(0x10015ca0);
    va_10016100 = resolve_va(0x10016100);
    va_100231b0 = resolve_va(0x100231b0);
    va_10028880 = resolve_va(0x10028880);
    va_100baaac = resolve_va(0x100baaac);
    va_100bb22c = resolve_va(0x100bb22c);
    va_100bb27c = resolve_va(0x100bb27c);
    va_100cb000 = resolve_va(0x100cb000);
    va_100cb800 = resolve_va(0x100cb800);
    va_100cc000 = resolve_va(0x100cc000);
    va_100cd000 = resolve_va(0x100cd000);
    va_100d2400 = resolve_va(0x100d2400);
    g_va_ready = true;
}

// Rumpf von 0x10014430 1:1, absolute Adressen über va_*.
__declspec(naked) uint32_t __cdecl asm_10014430(uint8_t* /*node*/, const float* /*box*/, uint32_t /*mask*/) {
    __asm {
        mov eax, va_100baaac
        mov eax, [eax]
        mov edx, dword ptr [esp + 0xc]
        sub esp, 0x30
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x44]
        push edi
        xor edi, edi
        test eax, eax
        mov ebx, edx
        mov ebp, 0x1
        jbe l_10014483
    l_10014451:
        test bl, 0x1
        jz l_10014471
        push edi
        push esi
        call dword ptr [va_10013ff0]
        add esp, 0x8
        test eax, eax
        jz l_100148d8
        cmp eax, 0x1
        jnz l_10014471
        xor dword ptr [esp + 0x4c], ebp
    l_10014471:
        mov eax, va_100baaac
        mov eax, [eax]
        shl ebp, 0x1
        shr ebx, 0x1
        inc edi
        cmp edi, eax
        jb l_10014451
        mov edx, dword ptr [esp + 0x4c]
    l_10014483:
        test edx, edx
        jnz l_1001449c
        mov eax, dword ptr [esp + 0x44]
        push eax
        call dword ptr [va_10014220]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x30
        ret
    l_1001449c:
        mov ebx, dword ptr [esp + 0x44]
        fld dword ptr [ebx + 0x8]
        push eax
        mov eax, va_100231b0
        fcomp dword ptr [eax]
        pop eax
        fnstsw ax
        test ah, 0x1
        jz l_10014738
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [esi + 0x4]
        push eax
        mov eax, va_100bb27c
        fld dword ptr [eax]
        pop eax
        mov dword ptr [esp + 0x1c], ecx
        lea eax, [esp + 0x10]
        lea ecx, [esp + 0x1c]
        push eax
        fchs
        fstp dword ptr [esp + 0x28]
        push ecx
        push dword ptr [va_100bb22c]
        mov dword ptr [esp + 0x2c], edx
        call dword ptr [va_10015ca0]
        mov eax, dword ptr [ebx + 0x14]
        add esp, 0xc
        test eax, eax
        jz l_1001455d
        mov ecx, dword ptr [esp + 0x10]
        lea edx, [eax + 0x4c]
        mov edi, dword ptr [esp + 0x4c]
        mov dword ptr [edx], ecx
        mov ecx, dword ptr [esp + 0x14]
        push edi
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0x1c]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esi]
        mov ecx, dword ptr [esi + 0x4]
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x30], ecx
        mov ecx, va_100d2400
        mov ecx, dword ptr [ecx]
        fld dword ptr [eax + 0xc]
        push eax
        mov eax, va_100bb27c
        fsub dword ptr [eax]
        pop eax
        lea edx, [esp + 0x2c]
        push edx
        push eax
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [ecx + 0x1db0]
        fadd dword ptr [esi]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [ecx + 0x1db0]
        fadd dword ptr [esi + 0x4]
        fstp dword ptr [esp + 0x44]
        fld dword ptr [eax + 0x10]
        push eax
        mov eax, va_100bb27c
        fsub dword ptr [eax]
        pop eax
        fstp dword ptr [esp + 0x48]
        call dword ptr [va_100141a0]
        add esp, 0xc
        jmp l_10014561
    l_1001455d:
        mov edi, dword ptr [esp + 0x4c]
    l_10014561:
        mov eax, dword ptr [ebx + 0x10]
        test eax, eax
        jz l_100145fc
        mov ecx, va_100d2400
        mov ecx, dword ptr [ecx]
        push edi
        fld dword ptr [esp + 0x14]
        fadd dword ptr [ecx + 0x1d58]
        fstp dword ptr [eax + 0x4c]
        mov edx, va_100d2400
        mov edx, dword ptr [edx]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [edx + 0x1d5c]
        fstp dword ptr [eax + 0x50]
        mov ecx, va_100d2400
        mov ecx, dword ptr [ecx]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [ecx + 0x1d60]
        fstp dword ptr [eax + 0x54]
        mov ecx, va_100d2400
        mov ecx, dword ptr [ecx]
        mov edx, dword ptr [esi + 0x4]
        fld dword ptr [esi + 0xc]
        fsub dword ptr [ecx + 0x1db0]
        mov dword ptr [esp + 0x30], edx
        mov edx, dword ptr [esi + 0xc]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [eax + 0xc]
        push eax
        mov eax, va_100bb27c
        fsub dword ptr [eax]
        pop eax
        mov dword ptr [esp + 0x38], edx
        fstp dword ptr [esp + 0x34]
        fld dword ptr [ecx + 0x1db0]
        fadd dword ptr [esi + 0x4]
        lea ecx, [esp + 0x2c]
        push ecx
        push eax
        fstp dword ptr [esp + 0x44]
        fld dword ptr [eax + 0x10]
        push eax
        mov eax, va_100bb27c
        fsub dword ptr [eax]
        pop eax
        fstp dword ptr [esp + 0x48]
        call dword ptr [va_100141a0]
        add esp, 0xc
    l_100145fc:
        mov eax, dword ptr [ebx + 0x18]
        test eax, eax
        jz l_10014695
        mov edx, va_100d2400
        mov edx, dword ptr [edx]
        push edi
        fld dword ptr [esp + 0x14]
        fadd dword ptr [edx + 0x1d70]
        fstp dword ptr [eax + 0x4c]
        mov ecx, va_100d2400
        mov ecx, dword ptr [ecx]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [ecx + 0x1d74]
        fstp dword ptr [eax + 0x50]
        mov edx, va_100d2400
        mov edx, dword ptr [edx]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [edx + 0x1d78]
        fstp dword ptr [eax + 0x54]
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [esi + 0x10]
        fld dword ptr [esi + 0x10]
        mov dword ptr [esp + 0x2c], ecx
        mov ecx, va_100d2400
        mov ecx, dword ptr [ecx]
        fsub dword ptr [ecx + 0x1db0]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [eax + 0xc]
        push eax
        mov eax, va_100bb27c
        fsub dword ptr [eax]
        pop eax
        fstp dword ptr [esp + 0x34]
        fld dword ptr [ecx + 0x1db0]
        fadd dword ptr [esi]
        mov dword ptr [esp + 0x3c], edx
        lea ecx, [esp + 0x2c]
        push ecx
        push eax
        fstp dword ptr [esp + 0x40]
        fld dword ptr [eax + 0x10]
        push eax
        mov eax, va_100bb27c
        fsub dword ptr [eax]
        pop eax
        fstp dword ptr [esp + 0x48]
        call dword ptr [va_100141a0]
        add esp, 0xc
    l_10014695:
        mov eax, dword ptr [ebx + 0x1c]
        test eax, eax
        jz l_100148d8
        mov edx, va_100d2400
        mov edx, dword ptr [edx]
        push edi
        fld dword ptr [esp + 0x14]
        fadd dword ptr [edx + 0x1d64]
        fstp dword ptr [eax + 0x4c]
        mov ecx, va_100d2400
        mov ecx, dword ptr [ecx]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [ecx + 0x1d68]
        fstp dword ptr [eax + 0x50]
        mov edx, va_100d2400
        mov edx, dword ptr [edx]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [edx + 0x1d6c]
        fstp dword ptr [eax + 0x54]
        mov ecx, va_100d2400
        mov ecx, dword ptr [ecx]
        mov edx, dword ptr [esi + 0x10]
        fld dword ptr [esi + 0xc]
        fsub dword ptr [ecx + 0x1db0]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esi + 0x10]
        fsub dword ptr [ecx + 0x1db0]
        mov ecx, dword ptr [esi + 0xc]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [eax + 0xc]
        push eax
        mov eax, va_100bb27c
        fsub dword ptr [eax]
        pop eax
        mov dword ptr [esp + 0x38], ecx
        mov dword ptr [esp + 0x3c], edx
        lea ecx, [esp + 0x2c]
        push ecx
        push eax
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [eax + 0x10]
        push eax
        mov eax, va_100bb27c
        fsub dword ptr [eax]
        pop eax
        fstp dword ptr [esp + 0x48]
        call dword ptr [va_100141a0]
        add esp, 0xc
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x30
        ret
    l_10014738:
        mov ecx, dword ptr [ebx + 0x14]
        test ecx, ecx
        jz l_1001479c
        fld dword ptr [ecx + 0x8]
        push eax
        mov eax, va_100231b0
        fcomp dword ptr [eax]
        pop eax
        fld dword ptr [esi]
        fnstsw ax
        test ah, 0x41
        jnz l_10014756
        fadd dword ptr [ecx + 0x8]
        jmp l_10014759
    l_10014756:
        fsub dword ptr [ecx + 0x8]
    l_10014759:
        fstp dword ptr [esp + 0x34]
        fld dword ptr [ecx + 0xc]
        fadd dword ptr [esi + 0x4]
        mov eax, dword ptr [esi]
        push edx
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [esi + 0x4]
        mov dword ptr [esp + 0x30], eax
        lea edx, [esp + 0x2c]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [ecx]
        push eax
        mov eax, va_100bb27c
        fsub dword ptr [eax]
        pop eax
        push edx
        push ecx
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [ecx + 0x4]
        push eax
        mov eax, va_100bb27c
        fsub dword ptr [eax]
        pop eax
        fstp dword ptr [esp + 0x48]
        call dword ptr [va_10014430]
        add esp, 0xc
    l_1001479c:
        mov ecx, dword ptr [ebx + 0x10]
        test ecx, ecx
        jz l_10014806
        fld dword ptr [ecx + 0x8]
        push eax
        mov eax, va_100231b0
        fcomp dword ptr [eax]
        pop eax
        fld dword ptr [esi + 0xc]
        fnstsw ax
        test ah, 0x41
        jnz l_100147bb
        fsub dword ptr [ecx + 0x8]
        jmp l_100147be
    l_100147bb:
        fadd dword ptr [ecx + 0x8]
    l_100147be:
        mov eax, dword ptr [esi + 0x4]
        mov edx, dword ptr [esi + 0xc]
        fstp dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [esp + 0x4c]
        fld dword ptr [ecx]
        push eax
        mov eax, va_100bb27c
        fsub dword ptr [eax]
        pop eax
        mov dword ptr [esp + 0x34], edx
        lea edx, [esp + 0x28]
        push eax
        push edx
        push ecx
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [ecx + 0xc]
        fadd dword ptr [esi + 0x4]
        fstp dword ptr [esp + 0x44]
        fld dword ptr [ecx + 0x4]
        push eax
        mov eax, va_100bb27c
        fsub dword ptr [eax]
        pop eax
        fstp dword ptr [esp + 0x48]
        call dword ptr [va_10014430]
        add esp, 0xc
    l_10014806:
        mov ecx, dword ptr [ebx + 0x18]
        test ecx, ecx
        jz l_1001486e
        fld dword ptr [ecx + 0x8]
        push eax
        mov eax, va_100231b0
        fcomp dword ptr [eax]
        pop eax
        fld dword ptr [esi]
        fnstsw ax
        test ah, 0x41
        jnz l_10014824
        fadd dword ptr [ecx + 0x8]
        jmp l_10014827
    l_10014824:
        fsub dword ptr [ecx + 0x8]
    l_10014827:
        fstp dword ptr [esp + 0x34]
        mov eax, dword ptr [esi]
        mov edx, dword ptr [esi + 0x10]
        fld dword ptr [esi + 0x10]
        mov dword ptr [esp + 0x28], eax
        mov eax, dword ptr [esp + 0x4c]
        fsub dword ptr [ecx + 0xc]
        push eax
        fstp dword ptr [esp + 0x30]
        fld dword ptr [ecx]
        push eax
        mov eax, va_100bb27c
        fsub dword ptr [eax]
        pop eax
        mov dword ptr [esp + 0x3c], edx
        lea edx, [esp + 0x2c]
        push edx
        push ecx
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [ecx + 0x4]
        push eax
        mov eax, va_100bb27c
        fsub dword ptr [eax]
        pop eax
        fstp dword ptr [esp + 0x48]
        call dword ptr [va_10014430]
        add esp, 0xc
    l_1001486e:
        mov ecx, dword ptr [ebx + 0x1c]
        test ecx, ecx
        jz l_100148d8
        fld dword ptr [ecx + 0x8]
        push eax
        mov eax, va_100231b0
        fcomp dword ptr [eax]
        pop eax
        fld dword ptr [esi + 0xc]
        fnstsw ax
        test ah, 0x41
        jnz l_1001488d
        fsub dword ptr [ecx + 0x8]
        jmp l_10014890
    l_1001488d:
        fadd dword ptr [ecx + 0x8]
    l_10014890:
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esi + 0x10]
        fsub dword ptr [ecx + 0xc]
        mov eax, dword ptr [esi + 0xc]
        mov edx, dword ptr [esi + 0x10]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [ecx]
        push eax
        mov eax, va_100bb27c
        fsub dword ptr [eax]
        pop eax
        mov dword ptr [esp + 0x34], eax
        mov eax, dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0x38], edx
        lea edx, [esp + 0x28]
        push eax
        push edx
        fstp dword ptr [esp + 0x38]
        fld dword ptr [ecx + 0x4]
        push eax
        mov eax, va_100bb27c
        fsub dword ptr [eax]
        pop eax
        push ecx
        fstp dword ptr [esp + 0x48]
        call dword ptr [va_10014430]
        add esp, 0xc
    l_100148d8:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x30
        ret
    }
}

// Rumpf von 0x10016d20 1:1, absolute Adressen über va_*.
__declspec(naked) uint32_t __cdecl asm_10016d20(uint8_t* /*verts*/, uint32_t /*extra*/, uint32_t* /*count*/,
                                                const float* const* /*bound*/, uint32_t /*nbound*/, uint32_t /*flags*/,
                                                float /*scale_rgb*/, float /*scale_a*/) {
    __asm {
        mov edx, dword ptr [esp + 0x14]
        sub esp, 0xb4
        cmp edx, 0xa
        jbe l_10016d48
        push 0xa
        push edx
        push dword ptr [va_10028880]
        call dword ptr [va_10016100]
        add esp, 0xc
        xor eax, eax
        add esp, 0xb4
        ret
    l_10016d48:
        mov eax, dword ptr [esp + 0xbc]
        push ebx
        push ebp
        push esi
        lea ecx, [eax*0x8 + 0x14]
        mov eax, dword ptr [esp + 0xcc]
        push edi
        mov dword ptr [esp + 0x30], ecx
        mov esi, dword ptr [eax]
        mov edi, dword ptr [va_100cb800]
        mov ecx, dword ptr [va_100cc000]
        mov dword ptr [esp + 0x24], edi
        test esi, esi
        push eax
        mov eax, va_100cb000
        mov dword ptr [esp + 0x38], eax
        pop eax
        mov dword ptr [esp + 0x1c], ecx
        push eax
        mov eax, va_100cd000
        mov dword ptr [esp + 0x2c], eax
        pop eax
        mov dword ptr [esp + 0x40], esi
        mov dword ptr [esp + 0x18], 0x0
        mov eax, edi
        jbe l_10016e43
        mov ebp, dword ptr [esp + 0xc8]
        mov dword ptr [esp + 0x20], esi
    l_10016daa:
        xor edx, edx
        mov dword ptr [eax], ebp
        mov dword ptr [eax + 0x4], ecx
        mov dl, byte ptr [ebp + 0x6]
        mov dword ptr [esp + 0x14], edx
        xor ebx, ebx
        fild dword ptr [esp + 0x14]
        add ecx, 0x10
        add eax, 0x8
        fmul dword ptr [esp + 0xe0]
        fstp dword ptr [ecx - 0x10]
        mov edx, dword ptr [eax - 0x8]
        mov bl, byte ptr [edx + 0x5]
        mov edx, dword ptr [eax - 0x4]
        mov dword ptr [esp + 0x14], ebx
        xor ebx, ebx
        fild dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0xe0]
        fstp dword ptr [edx + 0x4]
        mov edx, dword ptr [eax - 0x8]
        mov bl, byte ptr [edx + 0x4]
        mov edx, dword ptr [eax - 0x4]
        mov dword ptr [esp + 0x14], ebx
        xor ebx, ebx
        fild dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0xe0]
        fstp dword ptr [edx + 0x8]
        mov edx, dword ptr [eax - 0x8]
        mov bl, byte ptr [edx + 0x7]
        mov edx, dword ptr [eax - 0x4]
        mov dword ptr [esp + 0x14], ebx
        fild dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0xe4]
        fstp dword ptr [edx + 0xc]
        mov edx, dword ptr [esp + 0x30]
        add ebp, edx
        mov edx, dword ptr [esp + 0x20]
        dec edx
        mov dword ptr [esp + 0x20], edx
        jnz l_10016daa
        mov edx, dword ptr [esp + 0xd8]
        mov dword ptr [esp + 0x1c], ecx
    l_10016e43:
        xor eax, eax
        test edx, edx
        jbe l_10016e8d
        lea ebx, [edx*0x4 + 0xfffffffc]
        lea ecx, [esp + 0x50]
    l_10016e54:
        mov ebp, dword ptr [esp + 0xd4]
        lea edx, [eax*0x4 + 0x0]
        inc eax
        add ecx, 0xc
        mov esi, dword ptr [edx + ebp*0x1]
        mov ebx, dword ptr [ebx + ebp*0x1]
        fld dword ptr [esi]
        fsub dword ptr [ebx]
        fstp dword ptr [ecx - 0x10]
        fld dword ptr [esi + 0x4]
        fsub dword ptr [ebx + 0x4]
        mov ebx, edx
        mov edx, dword ptr [esp + 0xd8]
        cmp eax, edx
        fstp dword ptr [ecx - 0xc]
        jb l_10016e54
        mov esi, dword ptr [esp + 0x40]
    l_10016e8d:
        xor eax, eax
        xor ecx, ecx
        cmp edx, eax
        mov dword ptr [esp + 0x14], ecx
        jbe l_10017014
        lea ebx, [edx*0x4 + 0xfffffffc]
        mov dword ptr [esp + 0x30], ebx
        lea ebx, [esp + 0x50]
        mov dword ptr [esp + 0x20], ebx
    l_10016eb0:
        cmp esi, eax
        mov dword ptr [esp + 0x3c], eax
        jbe l_10016fd5
        mov eax, dword ptr [esp + 0x28]
        mov ebp, dword ptr [esp + 0x34]
        lea ebx, [eax + 0x14]
        lea eax, [esi*0x8 + 0xfffffff8]
        mov dword ptr [esp + 0x44], ebx
    l_10016ed2:
        mov ecx, dword ptr [esp + 0x3c]
        mov esi, dword ptr [eax + edi*0x1 + 0x4]
        mov dword ptr [esp + 0x2c], 0x1
        lea edx, [ecx*0x8 + 0x0]
        mov ecx, dword ptr [edx + edi*0x1 + 0x4]
        mov edx, dword ptr [edx + edi*0x1]
        mov dword ptr [esp + 0x38], ecx
        mov ecx, dword ptr [eax + edi*0x1]
        fld dword ptr [edx + 0x8]
        fsub dword ptr [ecx + 0x8]
        mov eax, dword ptr [esp + 0x30]
        mov edi, dword ptr [esp + 0xd4]
        fld dword ptr [edx + 0xc]
        fsub dword ptr [ecx + 0xc]
        mov eax, dword ptr [eax + edi*0x1]
        fld dword ptr [ecx + 0x8]
        fsub dword ptr [eax]
        fld dword ptr [ecx + 0xc]
        fsub dword ptr [eax + 0x4]
        mov eax, dword ptr [esp + 0x20]
        mov edi, dword ptr [eax]
        fmul dword ptr [eax - 0x4]
        mov dword ptr [esp + 0x48], edi
        fld dword ptr [esp + 0x48]
        fmul st(0), st(2)
        fsubp st(1), st(0)
        fstp dword ptr [esp + 0x10]
        fstp st(0)
        fmul dword ptr [eax - 0x4]
        fld dword ptr [esp + 0x48]
        fmul st(0), st(2)
        fsubp st(1), st(0)
        fstp st(1)
        fld st(0)
        fadd dword ptr [esp + 0x10]
        push eax
        mov eax, va_100231b0
        fcomp dword ptr [eax]
        pop eax
        fnstsw ax
        test ah, 0x41
        jz l_10016f5f
        mov dword ptr [esp + 0x2c], 0x0
    l_10016f5f:
        fld dword ptr [esp + 0x10]
        push eax
        mov eax, va_100231b0
        fcomp dword ptr [eax]
        pop eax
        fnstsw ax
        test ah, 0x41
        jnz l_10016f77
        mov edi, 0x1
        jmp l_10016f79
    l_10016f77:
        xor edi, edi
    l_10016f79:
        mov eax, dword ptr [esp + 0x2c]
        add eax, eax
        or eax, edi
        dec eax
        jz l_10017070
        dec eax
        jz l_1001704a
        dec eax
        fstp st(0)
        jnz l_10016faa
        mov ecx, dword ptr [esp + 0x38]
        mov dword ptr [ebp], edx
        mov dword ptr [ebp + 0x4], ecx
        mov ecx, dword ptr [esp + 0x18]
        inc ecx
        add ebp, 0x8
        mov dword ptr [esp + 0x18], ecx
    l_10016faa:
        mov edi, dword ptr [esp + 0x24]
    l_10016fae:
        mov ecx, dword ptr [esp + 0x3c]
        mov edx, dword ptr [esp + 0x40]
        lea eax, [ecx*0x8 + 0x0]
        inc ecx
        cmp ecx, edx
        mov dword ptr [esp + 0x3c], ecx
        jb l_10016ed2
        mov edx, dword ptr [esp + 0xd8]
        mov ecx, dword ptr [esp + 0x14]
    l_10016fd5:
        mov ebp, dword ptr [esp + 0x20]
        mov esi, dword ptr [esp + 0x18]
        mov eax, edi
        mov edi, dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x34], eax
        xor eax, eax
        lea ebx, [ecx*0x4 + 0x0]
        inc ecx
        add ebp, 0xc
        cmp ecx, edx
        mov dword ptr [esp + 0x24], edi
        mov dword ptr [esp + 0x40], esi
        mov dword ptr [esp + 0x18], eax
        mov dword ptr [esp + 0x30], ebx
        mov dword ptr [esp + 0x14], ecx
        mov dword ptr [esp + 0x20], ebp
        jb l_10016eb0
    l_10017014:
        cmp esi, eax
        jbe l_10017034
        mov ebx, edi
        mov ebp, esi
    l_1001701c:
        mov edx, dword ptr [ebx]
        mov eax, dword ptr [ebx + 0x4]
        add edx, 0x4
        push edx
        push eax
        call dword ptr [va_10015a60]
        add esp, 0x8
        add ebx, 0x8
        dec ebp
        jnz l_1001701c
    l_10017034:
        mov ecx, dword ptr [esp + 0xd0]
        mov eax, edi
        pop edi
        mov dword ptr [ecx], esi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb4
        ret
    l_1001704a:
        mov eax, dword ptr [esp + 0x28]
        mov edi, dword ptr [esp + 0x18]
        mov dword ptr [ebp], eax
        mov eax, dword ptr [esp + 0x1c]
        mov dword ptr [ebp + 0x4], eax
        inc edi
        add ebp, 0x8
        mov dword ptr [esp + 0x18], edi
        mov edi, dword ptr [esp + 0x38]
        mov dword ptr [ebp], edx
        mov dword ptr [ebp + 0x4], edi
        jmp l_1001707e
    l_10017070:
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [ebp], eax
        mov eax, dword ptr [esp + 0x1c]
        mov dword ptr [ebp + 0x4], eax
    l_1001707e:
        fld dword ptr [esp + 0x10]
        fdiv st(0), st(1)
        mov edi, dword ptr [esp + 0x18]
        add ebp, 0x8
        inc edi
        test byte ptr [esp + 0xdc], 0x1
        mov dword ptr [esp + 0x18], edi
        fchs
        fstp dword ptr [esp + 0x10]
        fstp st(0)
        fld dword ptr [edx + 0x8]
        fsub dword ptr [ecx + 0x8]
        fmul dword ptr [esp + 0x10]
        fadd dword ptr [ecx + 0x8]
        fstp dword ptr [ebx - 0xc]
        fld dword ptr [edx + 0xc]
        fsub dword ptr [ecx + 0xc]
        fmul dword ptr [esp + 0x10]
        fadd dword ptr [ecx + 0xc]
        fstp dword ptr [ebx - 0x8]
        fld dword ptr [edx + 0x10]
        fsub dword ptr [ecx + 0x10]
        fmul dword ptr [esp + 0x10]
        fadd dword ptr [ecx + 0x10]
        fstp dword ptr [ebx - 0x4]
        jz l_10017114
        mov edi, dword ptr [esp + 0x38]
        fld dword ptr [edi]
        fsub dword ptr [esi]
        fmul dword ptr [esp + 0x10]
        fadd dword ptr [esi]
        fstp dword ptr [eax]
        fld dword ptr [edi + 0x4]
        fsub dword ptr [esi + 0x4]
        fmul dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x4]
        fstp dword ptr [eax + 0x4]
        fld dword ptr [edi + 0x8]
        fsub dword ptr [esi + 0x8]
        fmul dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x8]
        fstp dword ptr [eax + 0x8]
        fld dword ptr [edi + 0xc]
        fsub dword ptr [esi + 0xc]
        fmul dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0xc]
        fstp dword ptr [eax + 0xc]
        jmp l_1001712e
    l_10017114:
        mov edi, dword ptr [esi]
        mov dword ptr [eax], edi
        mov edi, dword ptr [esi + 0x4]
        mov dword ptr [eax + 0x4], edi
        mov edi, dword ptr [esi + 0x8]
        mov dword ptr [eax + 0x8], edi
        mov esi, dword ptr [esi + 0xc]
        mov dword ptr [eax + 0xc], esi
        mov eax, dword ptr [esp + 0x1c]
    l_1001712e:
        lea esi, [ecx + 0x14]
        mov ecx, dword ptr [esp + 0xcc]
        add edx, 0x14
        test ecx, ecx
        mov dword ptr [esp + 0x2c], edx
        jbe l_10017194
        mov edi, ebx
        lea eax, [esi + 0x4]
        sub edx, esi
        sub edi, esi
        mov esi, dword ptr [esp + 0x2c]
        mov ecx, ebx
        sub esi, ebx
        mov ebx, dword ptr [esp + 0xcc]
    l_1001715b:
        fld dword ptr [esi + ecx*0x1]
        fsub dword ptr [eax - 0x4]
        add eax, 0x8
        add ecx, 0x8
        dec ebx
        fmul dword ptr [esp + 0x10]
        fadd dword ptr [eax - 0xc]
        fstp dword ptr [ecx - 0x8]
        fld dword ptr [edx + eax*0x1 - 0x8]
        fsub dword ptr [eax - 0x8]
        fmul dword ptr [esp + 0x10]
        fadd dword ptr [eax - 0x8]
        fstp dword ptr [edi + eax*0x1 - 0x8]
        jnz l_1001715b
        mov edi, dword ptr [esp + 0x24]
        mov ebx, dword ptr [esp + 0x44]
        mov eax, dword ptr [esp + 0x1c]
        jmp l_10017198
    l_10017194:
        mov edi, dword ptr [esp + 0x24]
    l_10017198:
        mov ecx, dword ptr [esp + 0xcc]
        mov esi, dword ptr [esp + 0x28]
        lea ecx, [ecx*0x8 + 0x14]
        add esi, ecx
        add ebx, ecx
        add eax, 0x10
        mov dword ptr [esp + 0x28], esi
        mov dword ptr [esp + 0x44], ebx
        mov dword ptr [esp + 0x1c], eax
        jmp l_10016fae
    }
}

}  // namespace

// Rekursiver Sichtbarkeitstest des Terrainbaums: box gegen die Ebenen in mask (0x10013ff0, ganz dahinter -> Ende,
// ganz davor -> Bit löschen); bleibt keine, sammelt 0x10014220 den Teilbaum. Mit n+8 >= 0 (geordnet) rekursiv in die
// Kinder +0x14, +0x10, +0x18, +0x1c mit Teilbox, sonst je Kind c+0x4c aus Punkt (x0, y0, -[0x100bb27c]) über die
// Matrix 0x100bb22c (0x10015ca0) plus Versatz aus [0x100d2400], dann 0x100141a0. EAX wie im Original, Rumpf naked.
// FUNCTION: D3D 0x10014430
uint32_t __cdecl terrain_tree_cull_10014430(uint8_t* node, const float* box, uint32_t mask) {
    fill_va();
    return asm_10014430(node, box, mask);
}
D3D_HOOK(0x10014430, terrain_tree_cull_10014430, "a1 ac aa 0b 10 8b 54 24 0c");

// Schneidet ein Polygon aus *count Ecken (Abstand extra*8 + 0x14, Farbbytes mal scale_rgb/scale_a als float4) an
// den nbound <= 10 Kanten des 2D-Randpolygons bound zu (sonst 0x10016100 und 0). Paarlisten {Ecke, Farbe} wechseln
// zwischen 0x100cb800 und 0x100cb000, neue Ecken ab 0x100cd000, Farben nur mit Bit 0 in flags interpoliert, danach
// über 0x10015a60 nach Ecke+4. *count = neue Anzahl, EAX = Paarliste. Rumpf naked.
// FUNCTION: D3D 0x10016d20
uint32_t __cdecl polygon_clip_to_boundary_10016d20(uint8_t* verts, uint32_t extra, uint32_t* count,
                                                   const float* const* bound, uint32_t nbound, uint32_t flags,
                                                   float scale_rgb, float scale_a) {
    fill_va();
    return asm_10016d20(verts, extra, count, bound, nbound, flags, scale_rgb, scale_a);
}
D3D_HOOK(0x10016d20, polygon_clip_to_boundary_10016d20, "8b 54 24 14 81 ec b4 00 00 00");
