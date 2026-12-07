// Nachbau von 0x1000fd10 aus D3D.dll (Welle D5), Beleg ghidra/dump.py --modul D3D 0x1000fd10.
#include <cstdint>

#include "../hook.h"

namespace {

// Der Rumpf läuft 1:1 als naked asm. Jeder Zugriff des Originals auf eine absolute Adresse X der DLL geht über
// die Zelle va_X, die X + delta enthält (fill_va, einmalig): Speicheroperanden als push r / mov r, va_X /
// Befehl mit [r] / pop r (r im Befehl unbenutzt; lädt mov ein 32-Bit-Register, ohne push/pop über dieses
// Register), Adressen als Direktwert als push [va_X] bzw. mov reg, [va_X], Aufrufe als call [va_X]. Alle
// übrigen Befehle sind bytegleich mit dem Original (geprüft per dumpbin gegen die DLL).
bool g_va_ready = false;
uint32_t resolve_va(uint32_t a) {
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&d3d::global<char>(a)));
}

// Adressen der Original-DLL (Ghidra-Adresse + delta, gefüllt von fill_va()).
uint32_t va_10003800;
uint32_t va_1000eb00;
uint32_t va_1000ee60;
uint32_t va_1000f0c0;
uint32_t va_1000f270;
uint32_t va_1000f410;
uint32_t va_10011e40;
uint32_t va_10011e60;
uint32_t va_10016040;
uint32_t va_10016100;
uint32_t va_100163e0;
uint32_t va_10016440;
uint32_t va_10016450;
uint32_t va_10017aee;
uint32_t va_10017b7f;
uint32_t va_100180b6;
uint32_t va_10018244;
uint32_t va_1001834e;
uint32_t va_100183c4;
uint32_t va_10022b6e;
uint32_t va_10026ee0;
uint32_t va_10026ee4;
uint32_t va_10026ee8;
uint32_t va_10026eec;
uint32_t va_10028544;
uint32_t va_100285ac;
uint32_t va_100285b0;
uint32_t va_100285b4;
uint32_t va_100bb408;
uint32_t va_100bb40c;
uint32_t va_100bb410;
uint32_t va_100bb414;
uint32_t va_100bb418;
uint32_t va_100bb41c;
uint32_t va_100bb41d;
uint32_t va_100bb41e;
uint32_t va_100bb41f;
uint32_t va_100bb420;
uint32_t va_100bb424;
uint32_t va_100bb428;
uint32_t va_100bb42c;
uint32_t va_100bb430;
uint32_t va_100bb434;
uint32_t va_100bb454;
uint32_t va_100bb458;
uint32_t va_100bb45c;
uint32_t va_100bb460;
uint32_t va_100bb464;

void fill_va() {
    if (g_va_ready) return;
    va_10003800 = resolve_va(0x10003800);
    va_1000eb00 = resolve_va(0x1000eb00);
    va_1000ee60 = resolve_va(0x1000ee60);
    va_1000f0c0 = resolve_va(0x1000f0c0);
    va_1000f270 = resolve_va(0x1000f270);
    va_1000f410 = resolve_va(0x1000f410);
    va_10011e40 = resolve_va(0x10011e40);
    va_10011e60 = resolve_va(0x10011e60);
    va_10016040 = resolve_va(0x10016040);
    va_10016100 = resolve_va(0x10016100);
    va_100163e0 = resolve_va(0x100163e0);
    va_10016440 = resolve_va(0x10016440);
    va_10016450 = resolve_va(0x10016450);
    va_10017aee = resolve_va(0x10017aee);
    va_10017b7f = resolve_va(0x10017b7f);
    va_100180b6 = resolve_va(0x100180b6);
    va_10018244 = resolve_va(0x10018244);
    va_1001834e = resolve_va(0x1001834e);
    va_100183c4 = resolve_va(0x100183c4);
    va_10022b6e = resolve_va(0x10022b6e);
    va_10026ee0 = resolve_va(0x10026ee0);
    va_10026ee4 = resolve_va(0x10026ee4);
    va_10026ee8 = resolve_va(0x10026ee8);
    va_10026eec = resolve_va(0x10026eec);
    va_10028544 = resolve_va(0x10028544);
    va_100285ac = resolve_va(0x100285ac);
    va_100285b0 = resolve_va(0x100285b0);
    va_100285b4 = resolve_va(0x100285b4);
    va_100bb408 = resolve_va(0x100bb408);
    va_100bb40c = resolve_va(0x100bb40c);
    va_100bb410 = resolve_va(0x100bb410);
    va_100bb414 = resolve_va(0x100bb414);
    va_100bb418 = resolve_va(0x100bb418);
    va_100bb41c = resolve_va(0x100bb41c);
    va_100bb41d = resolve_va(0x100bb41d);
    va_100bb41e = resolve_va(0x100bb41e);
    va_100bb41f = resolve_va(0x100bb41f);
    va_100bb420 = resolve_va(0x100bb420);
    va_100bb424 = resolve_va(0x100bb424);
    va_100bb428 = resolve_va(0x100bb428);
    va_100bb42c = resolve_va(0x100bb42c);
    va_100bb430 = resolve_va(0x100bb430);
    va_100bb434 = resolve_va(0x100bb434);
    va_100bb454 = resolve_va(0x100bb454);
    va_100bb458 = resolve_va(0x100bb458);
    va_100bb45c = resolve_va(0x100bb45c);
    va_100bb460 = resolve_va(0x100bb460);
    va_100bb464 = resolve_va(0x100bb464);
    g_va_ready = true;
}

// Rumpf von 0x1000fd10 1:1, absolute Adressen über va_*. 0x10011e40 und 0x10011e60 bauen ihr Stapelargument
// selbst ab (RET 4), darum fehlt dort das ADD ESP.
__declspec(naked) int __cdecl asm_1000fd10(uint8_t* /*owner*/, int /*index*/, uint32_t /*mode*/, int* /*out_hdr*/,
                                           uint32_t* /*out_buf*/, int* /*out_pal*/) {
    __asm {
        sub esp, 0x438
        mov eax, dword ptr [esp + 0x44c]
        mov dword ptr [esp + 0x18], 0xffffffff
        test eax, eax
        jz l_1000fd3c
        mov dword ptr [eax], 0x0
        mov eax, dword ptr [esp + 0x448]
        push ecx
        mov ecx, va_100bb408
        mov dword ptr [eax], ecx
        pop ecx
    l_1000fd3c:
        mov eax, dword ptr [esp + 0x450]
        test eax, eax
        jz l_1000fd52
        mov dword ptr [esp + 0x450], 0x0
    l_1000fd52:
        mov eax, dword ptr [esp + 0x43c]
        push ebx
        push ebp
        push esi
        test eax, eax
        push edi
        jz l_10010530
        mov ebp, dword ptr [eax + 0x384]
        test ebp, ebp
        jz l_10010530
        mov ecx, dword ptr [eax + 0x3a0]
        test ecx, ecx
        mov dword ptr [esp + 0x18], ecx
        jz l_10010530
        mov eax, dword ptr [eax + 0x178]
        test eax, eax
        jz l_10010530
        mov edx, dword ptr [eax + 0x8018]
        test edx, edx
        jz l_10010530
        mov ecx, dword ptr [esp + 0x450]
        lea ecx, [ecx + ecx*0x2]
        mov ebx, dword ptr [edx + ecx*0x4 + 0x4]
        test ebx, ebx
        jz l_10010530
        mov ecx, dword ptr [eax + 0x8028]
        push ebx
        add ebp, 0x4
        call dword ptr [va_10011e40]
        mov edi, eax
        or ecx, 0xffffffff
        xor eax, eax
        lea edx, [esp + 0x13c]
        repne scasb
        not ecx
        sub edi, ecx
        push ebx
        mov eax, ecx
        mov esi, edi
        mov edi, edx
        shr ecx, 0x2
        rep movsd
        mov ecx, eax
        and ecx, 0x3
        rep movsb
        mov ecx, dword ptr [esp + 0x450]
        mov edx, dword ptr [ecx + 0x178]
        mov ecx, dword ptr [edx + 0x8028]
        call dword ptr [va_10011e60]
        mov edi, eax
        or ecx, 0xffffffff
        xor eax, eax
        lea edx, [esp + 0x38]
        repne scasb
        not ecx
        sub edi, ecx
        push dword ptr [va_100285b0]
        mov eax, ecx
        mov esi, edi
        mov edi, edx
        shr ecx, 0x2
        rep movsd
        mov ecx, eax
        and ecx, 0x3
        rep movsb
        lea ecx, [esp + 0x140]
        push ecx
        call dword ptr [va_100183c4]
        lea edx, [esp + 0x40]
        mov esi, eax
        push dword ptr [va_100285b0]
        push edx
        mov dword ptr [esp + 0x40], esi
        call dword ptr [va_100183c4]
        xor edi, edi
        add esp, 0x10
        cmp esi, edi
        mov ebx, eax
        jz l_10010516
        mov edx, dword ptr [esp + 0x454]
        lea eax, [esp + 0x2c]
        lea ecx, [esp + 0x20]
        push eax
        mov eax, dword ptr [esp + 0x1c]
        push ecx
        push edx
        push eax
        call dword ptr [va_1000eb00]
        add esp, 0x10
        cmp eax, 0x1
        mov dword ptr [esp + 0x28], eax
        jnz l_1001034c
        cmp ebx, edi
        mov dword ptr [esp + 0x14], edi
        mov dword ptr [esp + 0x10], edi
        mov dword ptr [esp + 0x24], edi
        jz l_1000ff7f
        push ebx
        push eax
        push 0x2c
        push dword ptr [va_100bb408]
        call dword ptr [va_100180b6]
        add esp, 0x10
        test eax, eax
        jz l_1000ff72
        push 0x10
        push dword ptr [va_10026ee0]
        push dword ptr [va_100bb424]
        call dword ptr [va_100163e0]
        add esp, 0xc
        test eax, eax
        jnz l_1000ff72
        push ebx
        push 0x1
        push 0x30
        push dword ptr [va_100bb434]
        call dword ptr [va_100180b6]
        add esp, 0x10
        test eax, eax
        jz l_1000ff72
        mov ecx, dword ptr [esp + 0x20]
        push 0x20
        add ecx, 0x4
        push ecx
        push dword ptr [va_100bb434]
        call dword ptr [va_100163e0]
        mov edx, dword ptr [esp + 0x38]
        mov esi, eax
        neg esi
        sbb esi, esi
        add edx, 0x4
        push 0x20
        push edx
        push dword ptr [va_100bb434]
        inc esi
        call dword ptr [va_100163e0]
        mov edi, eax
        mov eax, dword ptr [esp + 0x464]
        neg edi
        mov ecx, dword ptr [eax + 0x384]
        push 0x10
        sbb edi, edi
        add ecx, 0x4
        push ecx
        push dword ptr [va_100bb454]
        inc edi
        call dword ptr [va_100163e0]
        add esp, 0x24
        test eax, eax
        jnz l_1000ff72
        test esi, esi
        jnz l_1000ff4f
        test edi, edi
        jz l_1000ff72
    l_1000ff4f:
        push ebx
        call dword ptr [va_1001834e]
        mov edx, dword ptr [esp + 0x34]
        push edx
        call dword ptr [va_1001834e]
        add esp, 0x8
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x438
        ret
    l_1000ff72:
        push ebx
        call dword ptr [va_1001834e]
        mov esi, dword ptr [esp + 0x34]
        add esp, 0x4
    l_1000ff7f:
        push 0x0
        lea eax, [esp + 0x244]
        push 0x0
        lea ecx, [esp + 0x3c]
        push eax
        lea edx, [esp + 0x44]
        push ecx
        push edx
        call dword ptr [va_10017b7f]
        push 0x0
        lea eax, [esp + 0x258]
        push 0x0
        lea ecx, [esp + 0x50]
        push eax
        lea edx, [esp + 0x360]
        push ecx
        push edx
        call dword ptr [va_10017aee]
        lea eax, [esp + 0x368]
        push eax
        call dword ptr [va_10022b6e]
        lea ecx, [esp + 0x64]
        push dword ptr [va_100285ac]
        push ecx
        call dword ptr [va_100183c4]
        add esp, 0x34
        mov dword ptr [esp + 0x1c], eax
        test eax, eax
        jnz l_1000fff1
        lea edx, [esp + 0x38]
        push edx
        push dword ptr [va_100285b4]
        call dword ptr [va_10016040]
        add esp, 0x8
    l_1000fff1:
        lea eax, [esp + 0x24]
        lea ecx, [esp + 0x14]
        push eax
        lea edx, [esp + 0x14]
        push ecx
        push edx
        push esi
        call dword ptr [va_1000ee60]
        add esp, 0x10
        cmp eax, 0x6
        jnz l_10010375
        mov eax, dword ptr [esp + 0x20]
        test eax, eax
        jz l_10010337
        mov ecx, dword ptr [eax + 0x38]
        test ecx, ecx
        jz l_100101a8
        mov eax, dword ptr [esp + 0x14]
        imul eax, dword ptr [esp + 0x10]
        push eax
        call dword ptr [va_10016440]
        mov ebx, eax
        mov eax, dword ptr [esp + 0x460]
        add esp, 0x4
        test eax, eax
        jz l_10010057
        mov ecx, dword ptr [esp + 0x458]
        mov dword ptr [eax], ebx
        push eax
        mov eax, va_100bb408
        mov dword ptr [ecx], eax
        pop eax
    l_10010057:
        mov eax, dword ptr [esp + 0x460]
        test eax, eax
        jz l_10010068
        push ecx
        mov ecx, va_100bb464
        mov dword ptr [eax], ecx
        pop ecx
    l_10010068:
        test ebx, ebx
        jz l_10010337
        mov edx, dword ptr [esp + 0x14]
        mov eax, dword ptr [esp + 0x10]
        mov ecx, dword ptr [esp + 0x24]
        push ebx
        push dword ptr [va_100bb464]
        push edx
        push eax
        push ecx
        call dword ptr [va_1000f0c0]
        mov ecx, dword ptr [esp + 0x28]
        mov edx, dword ptr [esp + 0x24]
        mov eax, ecx
        push eax
        mov eax, va_100bb414
        mov dword ptr [eax], ecx
        pop eax
        mov ecx, 0x1
        imul eax, edx
        push eax
        mov eax, va_100bb418
        mov dword ptr [eax], ecx
        pop eax
        push eax
        mov eax, va_100bb420
        mov dword ptr [eax], ecx
        pop eax
        mov ecx, va_10026ee0
        mov ecx, dword ptr [ecx]
        push eax
        mov eax, va_100bb410
        mov dword ptr [eax], edx
        pop eax
        mov edx, va_10026ee4
        mov edx, dword ptr [edx]
        push eax
        mov eax, va_100bb424
        mov dword ptr [eax], ecx
        pop eax
        mov ecx, va_10026ee8
        mov ecx, dword ptr [ecx]
        push eax
        mov eax, va_100bb428
        mov dword ptr [eax], edx
        pop eax
        mov edx, va_10026eec
        mov edx, dword ptr [edx]
        push eax
        mov eax, va_100bb42c
        mov dword ptr [eax], ecx
        pop eax
        mov ecx, dword ptr [esp + 0x34]
        add eax, 0x45c
        mov edi, dword ptr [va_100bb434]
        push ecx
        mov ecx, va_100bb408
        mov [ecx], eax
        pop ecx
        lea esi, [ecx + 0x4]
        mov ecx, 0x8
        push eax
        mov eax, va_100bb40c
        mov dword ptr [eax], 0x5c
        pop eax
        push eax
        mov eax, va_100bb41c
        mov byte ptr [eax], 0x0
        pop eax
        push eax
        mov eax, va_100bb41d
        mov byte ptr [eax], 0x0
        pop eax
        push eax
        mov eax, va_100bb41e
        mov byte ptr [eax], 0x0
        pop eax
        push eax
        mov eax, va_100bb41f
        mov byte ptr [eax], 0x0
        pop eax
        push eax
        mov eax, va_100bb430
        mov dword ptr [eax], edx
        pop eax
        rep movsd
        mov edx, dword ptr [ebp]
        push eax
        push eax
        mov eax, va_100bb454
        mov dword ptr [eax], edx
        pop eax
        mov ecx, dword ptr [ebp + 0x4]
        push eax
        mov eax, va_100bb458
        mov dword ptr [eax], ecx
        pop eax
        mov edx, dword ptr [ebp + 0x8]
        push eax
        mov eax, va_100bb45c
        mov dword ptr [eax], edx
        pop eax
        mov ecx, dword ptr [ebp + 0xc]
        push eax
        mov eax, va_100bb460
        mov dword ptr [eax], ecx
        pop eax
        call dword ptr [va_10003800]
        add esp, 0x18
        test eax, eax
        jz l_10010193
        mov esi, dword ptr [esp + 0x1c]
        push esi
        push 0x1
        push 0x5c
        push dword ptr [va_100bb408]
        call dword ptr [va_10018244]
        push esi
        push 0x1
        push 0x400
        push dword ptr [va_100bb464]
        call dword ptr [va_10018244]
        mov edx, dword ptr [esp + 0x34]
        push esi
        imul edx, dword ptr [esp + 0x34]
        push 0x1
        push edx
        push ebx
        call dword ptr [va_10018244]
        add esp, 0x30
    l_10010193:
        mov eax, dword ptr [esp + 0x45c]
        test eax, eax
        jnz l_1001032f
        push ebx
        jmp l_10010327
    l_100101a8:
        mov ecx, dword ptr [eax + 0x30]
        mov esi, dword ptr [eax + 0x2c]
        mov edx, dword ptr [eax + 0x28]
        add ecx, esi
        add ecx, edx
        mov edx, dword ptr [eax + 0x24]
        lea ebx, [ecx + edx*0x1 + 0x7]
        shr ebx, 0x3
        mov eax, ebx
        imul eax, dword ptr [esp + 0x14]
        imul eax, dword ptr [esp + 0x10]
        push eax
        call dword ptr [va_10016440]
        mov ecx, dword ptr [esp + 0x460]
        add esp, 0x4
        test ecx, ecx
        mov dword ptr [esp + 0x18], eax
        jz l_100101f2
        mov dword ptr [ecx], eax
        mov ecx, dword ptr [esp + 0x458]
        push eax
        mov eax, va_100bb408
        mov dword ptr [ecx], eax
        pop eax
    l_100101f2:
        test eax, eax
        jz l_10010337
        mov edx, dword ptr [esp + 0x20]
        mov ecx, dword ptr [esp + 0x10]
        push eax
        mov eax, dword ptr [esp + 0x18]
        push edx
        mov edx, dword ptr [esp + 0x2c]
        push ebx
        push eax
        push ecx
        push edx
        call dword ptr [va_1000f410]
        mov eax, dword ptr [esp + 0x2c]
        mov edx, ebx
        imul edx, eax
        mov ecx, dword ptr [esp + 0x28]
        push ecx
        mov ecx, va_100bb414
        mov [ecx], eax
        pop ecx
        imul edx, ecx
        mov eax, dword ptr [esp + 0x38]
        add edx, 0x5c
        push eax
        mov eax, va_100bb408
        mov dword ptr [eax], edx
        pop eax
        push eax
        mov eax, va_100bb40c
        mov dword ptr [eax], 0x5c
        pop eax
        push eax
        mov eax, va_100bb410
        mov dword ptr [eax], ecx
        pop eax
        push eax
        mov eax, va_100bb418
        mov dword ptr [eax], ebx
        pop eax
        mov cl, byte ptr [eax + 0x30]
        lea esi, [eax + 0x4]
        push eax
        mov eax, va_100bb41c
        mov byte ptr [eax], cl
        pop eax
        mov cl, byte ptr [eax + 0x24]
        push eax
        mov eax, va_100bb41d
        mov byte ptr [eax], cl
        pop eax
        mov cl, byte ptr [eax + 0x28]
        push eax
        mov eax, va_100bb41e
        mov byte ptr [eax], cl
        pop eax
        mov cl, byte ptr [eax + 0x2c]
        push eax
        mov eax, va_100bb41f
        mov byte ptr [eax], cl
        pop eax
        mov ecx, va_10026ee0
        mov ecx, dword ptr [ecx]
        push eax
        mov eax, va_100bb424
        mov dword ptr [eax], ecx
        pop eax
        mov ecx, va_10026ee4
        mov ecx, dword ptr [ecx]
        push eax
        mov eax, va_100bb428
        mov dword ptr [eax], ecx
        pop eax
        mov ecx, va_10026ee8
        mov ecx, dword ptr [ecx]
        push eax
        mov eax, va_100bb42c
        mov dword ptr [eax], ecx
        pop eax
        mov ecx, va_10026eec
        mov ecx, dword ptr [ecx]
        push eax
        mov eax, va_100bb430
        mov dword ptr [eax], ecx
        pop eax
        mov ecx, 0x8
        mov edi, dword ptr [va_100bb434]
        push eax
        mov eax, va_100bb420
        mov dword ptr [eax], 0x0
        pop eax
        rep movsd
        mov eax, dword ptr [ebp]
        push edx
        push ecx
        mov ecx, va_100bb454
        mov [ecx], eax
        pop ecx
        mov ecx, dword ptr [ebp + 0x4]
        push eax
        mov eax, va_100bb458
        mov dword ptr [eax], ecx
        pop eax
        mov eax, dword ptr [ebp + 0x8]
        push ecx
        mov ecx, va_100bb45c
        mov [ecx], eax
        pop ecx
        mov ecx, dword ptr [ebp + 0xc]
        push eax
        mov eax, va_100bb460
        mov dword ptr [eax], ecx
        pop eax
        call dword ptr [va_10003800]
        add esp, 0x1c
        test eax, eax
        jz l_10010317
        mov esi, dword ptr [esp + 0x1c]
        push esi
        push 0x1
        push 0x5c
        push dword ptr [va_100bb408]
        call dword ptr [va_10018244]
        imul ebx, dword ptr [esp + 0x24]
        imul ebx, dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x28]
        push esi
        push 0x1
        push ebx
        push edx
        call dword ptr [va_10018244]
        add esp, 0x20
    l_10010317:
        mov eax, dword ptr [esp + 0x45c]
        test eax, eax
        jnz l_1001032f
        mov eax, dword ptr [esp + 0x18]
        push eax
    l_10010327:
        call dword ptr [va_10016450]
        add esp, 0x4
    l_1001032f:
        mov dword ptr [esp + 0x28], 0x1
    l_10010337:
        mov eax, dword ptr [esp + 0x24]
        test eax, eax
        jz l_10010348
        push eax
        call dword ptr [va_10016450]
        add esp, 0x4
    l_10010348:
        mov ebx, dword ptr [esp + 0x1c]
    l_1001034c:
        mov edx, dword ptr [esp + 0x30]
        push edx
        call dword ptr [va_1001834e]
        add esp, 0x4
    l_10010359:
        test ebx, ebx
        jz l_10010366
        push ebx
        call dword ptr [va_1001834e]
        add esp, 0x4
    l_10010366:
        mov eax, dword ptr [esp + 0x28]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x438
        ret
    l_10010375:
        cmp eax, 0x7
        jnz l_10010348
        mov eax, dword ptr [esp + 0x2c]
        test eax, eax
        jz l_10010348
        mov ecx, dword ptr [eax + 0x30]
        mov esi, dword ptr [eax + 0x2c]
        mov edx, dword ptr [eax + 0x28]
        add ecx, esi
        add ecx, edx
        mov edx, dword ptr [eax + 0x24]
        lea ebx, [ecx + edx*0x1 + 0x7]
        shr ebx, 0x3
        mov eax, ebx
        imul eax, dword ptr [esp + 0x14]
        imul eax, dword ptr [esp + 0x10]
        push eax
        call dword ptr [va_10016440]
        mov ecx, dword ptr [esp + 0x460]
        add esp, 0x4
        test ecx, ecx
        mov dword ptr [esp + 0x18], eax
        jz l_100103cc
        mov dword ptr [ecx], eax
        mov ecx, dword ptr [esp + 0x458]
        push eax
        mov eax, va_100bb408
        mov dword ptr [ecx], eax
        pop eax
    l_100103cc:
        test eax, eax
        jz l_10010348
        mov edx, dword ptr [esp + 0x2c]
        mov ecx, dword ptr [esp + 0x10]
        push eax
        mov eax, dword ptr [esp + 0x18]
        push edx
        mov edx, dword ptr [esp + 0x2c]
        push ebx
        push eax
        push ecx
        push edx
        call dword ptr [va_1000f270]
        mov eax, dword ptr [esp + 0x2c]
        mov edx, ebx
        imul edx, eax
        mov ecx, dword ptr [esp + 0x28]
        push ecx
        mov ecx, va_100bb414
        mov [ecx], eax
        pop ecx
        imul edx, ecx
        mov eax, dword ptr [esp + 0x44]
        add edx, 0x5c
        push eax
        mov eax, va_100bb408
        mov dword ptr [eax], edx
        pop eax
        push eax
        mov eax, va_100bb40c
        mov dword ptr [eax], 0x5c
        pop eax
        push eax
        mov eax, va_100bb410
        mov dword ptr [eax], ecx
        pop eax
        push eax
        mov eax, va_100bb418
        mov dword ptr [eax], ebx
        pop eax
        mov cl, byte ptr [eax + 0x30]
        lea esi, [eax + 0x4]
        push eax
        mov eax, va_100bb41c
        mov byte ptr [eax], cl
        pop eax
        mov cl, byte ptr [eax + 0x24]
        push eax
        mov eax, va_100bb41d
        mov byte ptr [eax], cl
        pop eax
        mov cl, byte ptr [eax + 0x28]
        push eax
        mov eax, va_100bb41e
        mov byte ptr [eax], cl
        pop eax
        mov cl, byte ptr [eax + 0x2c]
        push eax
        mov eax, va_100bb41f
        mov byte ptr [eax], cl
        pop eax
        mov ecx, va_10026ee0
        mov ecx, dword ptr [ecx]
        push eax
        mov eax, va_100bb424
        mov dword ptr [eax], ecx
        pop eax
        mov ecx, va_10026ee4
        mov ecx, dword ptr [ecx]
        push eax
        mov eax, va_100bb428
        mov dword ptr [eax], ecx
        pop eax
        mov ecx, va_10026ee8
        mov ecx, dword ptr [ecx]
        push eax
        mov eax, va_100bb42c
        mov dword ptr [eax], ecx
        pop eax
        mov ecx, va_10026eec
        mov ecx, dword ptr [ecx]
        push eax
        mov eax, va_100bb430
        mov dword ptr [eax], ecx
        pop eax
        mov ecx, 0x8
        mov edi, dword ptr [va_100bb434]
        push eax
        mov eax, va_100bb420
        mov dword ptr [eax], 0x0
        pop eax
        rep movsd
        mov eax, dword ptr [ebp]
        push edx
        push ecx
        mov ecx, va_100bb454
        mov [ecx], eax
        pop ecx
        mov ecx, dword ptr [ebp + 0x4]
        push eax
        mov eax, va_100bb458
        mov dword ptr [eax], ecx
        pop eax
        mov eax, dword ptr [ebp + 0x8]
        push ecx
        mov ecx, va_100bb45c
        mov [ecx], eax
        pop ecx
        mov ecx, dword ptr [ebp + 0xc]
        push eax
        mov eax, va_100bb460
        mov dword ptr [eax], ecx
        pop eax
        call dword ptr [va_10003800]
        add esp, 0x1c
        test eax, eax
        jz l_100104f1
        mov esi, dword ptr [esp + 0x1c]
        push esi
        push 0x1
        push 0x5c
        push dword ptr [va_100bb408]
        call dword ptr [va_10018244]
        imul ebx, dword ptr [esp + 0x24]
        imul ebx, dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x28]
        push esi
        push 0x1
        push ebx
        push edx
        call dword ptr [va_10018244]
        add esp, 0x20
    l_100104f1:
        mov eax, dword ptr [esp + 0x45c]
        test eax, eax
        jnz l_10010509
        mov eax, dword ptr [esp + 0x18]
        push eax
        call dword ptr [va_10016450]
        add esp, 0x4
    l_10010509:
        mov dword ptr [esp + 0x28], 0x1
        jmp l_10010348
    l_10010516:
        lea ecx, [esp + 0x13c]
        push ecx
        push dword ptr [va_10028544]
        call dword ptr [va_10016100]
        add esp, 0x8
        jmp l_10010359
    l_10010530:
        pop edi
        pop esi
        pop ebp
        or eax, 0xffffffff
        pop ebx
        add esp, 0x438
        ret
    }
}

}  // namespace

// Textur index von owner als Cachedatei bereitstellen: passt der Kopf der Zieldatei (0x10011e60) zu GUID, Format
// (0x1000eb00) und Kennung [owner+0x384]+4, 1 ohne Neubau. Sonst PNM der Quelle (0x10011e40, 0x1000ee60) laden,
// P6 per 0x1000f0c0 (8 Bit + Palette) bzw. 0x1000f410, P7 per 0x1000f270 umsetzen und mit Kopf schreiben. *out_hdr =
// 0x100bb408, *out_buf = Pixelblock, -1 bei fehlendem Zeiger; *out_pal wird nie beschrieben (Fehler im Original, 1:1).
// FUNCTION: D3D 0x1000fd10
int __cdecl texture_cache_convert_1000fd10(uint8_t* owner, int index, uint32_t mode, int* out_hdr, uint32_t* out_buf,
                                           int* out_pal) {
    fill_va();
    return asm_1000fd10(owner, index, mode, out_hdr, out_buf, out_pal);
}
D3D_HOOK(0x1000fd10, texture_cache_convert_1000fd10, "81 ec 38 04 00 00");
