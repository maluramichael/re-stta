// Nachbau aus D3D.dll: 0x1000f5a0 (Welle D5), Beleg ghidra/dump.py --modul D3D 0x1000f5a0.
#include <cstdint>

#include "../hook.h"

namespace {

// Zeiger als 32-Bit-Wert (Win32).
inline uint32_t u32(const void* p) {
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p));
}

// Der Rumpf läuft 1:1 als naked asm. Jeder Zugriff des Originals auf eine absolute Adresse X der DLL geht über
// die Zelle va_X, die X + delta enthält (fill_va, einmalig): CALL X als call [va_X], Direktwert X als
// push [va_X] bzw. mov r, [va_X], Speicheroperand [X] beim Laden von r als mov r, [va_X] / mov r, [r]
// (mov ändert keine Flags). Alle übrigen Befehle sind bytegleich mit dem Original (per dumpbin geprüft).
bool g_va_ready = false;
uint32_t resolve_va(uint32_t a) {
    return u32(&d3d::global<char>(a));
}

uint32_t va_10003800;  // SPPD_PreRender (sppd_return_success_10003800)
uint32_t va_1000eb00;  // format_list_pick_1000eb00
uint32_t va_1000ee60;  // pnm_load_1000ee60
uint32_t va_1000f0c0;  // image_quantize_8bit_1000f0c0
uint32_t va_1000f270;  // convert_rgb32_1000f270
uint32_t va_1000f410;  // convert_rgb24_1000f410
uint32_t va_10016040;  // debug_printf_10016040
uint32_t va_10016100;  // debug_fatal_10016100
uint32_t va_100163e0;  // dem Gebrauch nach Speichervergleich (a, b, n), 0 bei Gleichheit (nicht belegt)
uint32_t va_10016440;  // mem_alloc_10016440
uint32_t va_10016450;  // mem_free_10016450
uint32_t va_10017aee;  // dem Gebrauch nach Pfad zusammensetzen (nicht belegt)
uint32_t va_10017b7f;  // dem Gebrauch nach Pfad zerlegen (nicht belegt)
uint32_t va_10017cc6;  // dem Gebrauch nach String kopieren (dst, src, n) (nicht belegt)
uint32_t va_100180b6;  // dem Gebrauch nach fread (nicht belegt)
uint32_t va_10018244;  // dem Gebrauch nach fwrite (nicht belegt)
uint32_t va_1001834e;  // dem Gebrauch nach fclose (nicht belegt)
uint32_t va_100183c4;  // dem Gebrauch nach fopen (nicht belegt)
uint32_t va_10022b6e;  // dem Gebrauch nach Verzeichnis anlegen (nicht belegt)
uint32_t va_10026ee0;  // GUID der Cachedatei, 16 Byte bis 0x10026eef
uint32_t va_10026ee4;  // GUID, zweites Dword
uint32_t va_10026ee8;  // GUID, drittes Dword
uint32_t va_10026eec;  // GUID, viertes Dword
uint32_t va_10028400;  // "txf"
uint32_t va_10028404;  // "tcache"
uint32_t va_10028544;  // "Unable to open source file: [%s]\n"
uint32_t va_10028568;  // "Unable to open destination file: [%s]\n"
uint32_t va_10028590;  // "unable to open source file"
uint32_t va_100285ac;  // "wb"
uint32_t va_100285b0;  // "rb"

void fill_va() {
    if (g_va_ready) return;
    va_10003800 = resolve_va(0x10003800);
    va_1000eb00 = resolve_va(0x1000eb00);
    va_1000ee60 = resolve_va(0x1000ee60);
    va_1000f0c0 = resolve_va(0x1000f0c0);
    va_1000f270 = resolve_va(0x1000f270);
    va_1000f410 = resolve_va(0x1000f410);
    va_10016040 = resolve_va(0x10016040);
    va_10016100 = resolve_va(0x10016100);
    va_100163e0 = resolve_va(0x100163e0);
    va_10016440 = resolve_va(0x10016440);
    va_10016450 = resolve_va(0x10016450);
    va_10017aee = resolve_va(0x10017aee);
    va_10017b7f = resolve_va(0x10017b7f);
    va_10017cc6 = resolve_va(0x10017cc6);
    va_100180b6 = resolve_va(0x100180b6);
    va_10018244 = resolve_va(0x10018244);
    va_1001834e = resolve_va(0x1001834e);
    va_100183c4 = resolve_va(0x100183c4);
    va_10022b6e = resolve_va(0x10022b6e);
    va_10026ee0 = resolve_va(0x10026ee0);
    va_10026ee4 = resolve_va(0x10026ee4);
    va_10026ee8 = resolve_va(0x10026ee8);
    va_10026eec = resolve_va(0x10026eec);
    va_10028400 = resolve_va(0x10028400);
    va_10028404 = resolve_va(0x10028404);
    va_10028544 = resolve_va(0x10028544);
    va_10028568 = resolve_va(0x10028568);
    va_10028590 = resolve_va(0x10028590);
    va_100285ac = resolve_va(0x100285ac);
    va_100285b0 = resolve_va(0x100285b0);
    g_va_ready = true;
}

// Rumpf von 0x1000f5a0 1:1, absolute Adressen über va_*.
__declspec(naked) int __cdecl asm_1000f5a0(uint8_t* /*dev*/, const char* /*path*/, uint32_t /*mode*/, int /*force*/) {
    __asm {
        sub esp, 0x98c
        mov eax, dword ptr [esp + 0x990]
        push ebx
        push ebp
        push esi
        test eax, eax
        push edi
        mov dword ptr [esp + 0x28], 0xffffffff
        jz l_1000fcf7
        mov ebp, dword ptr [eax + 0x384]
        test ebp, ebp
        jz l_1000fcf7
        mov ecx, dword ptr [eax + 0x3a0]
        test ecx, ecx
        mov dword ptr [esp + 0x1c], ecx
        jz l_1000fcf7
        mov ecx, dword ptr [eax + 0x178]
        test ecx, ecx
        jz l_1000fcf7
        mov ebx, dword ptr [esp + 0x9a4]
        push 0x104
        lea eax, dword ptr [esp + 0x194]
        push ebx
        push eax
        add ebp, 0x4
        call dword ptr [va_10017cc6]
        lea ecx, dword ptr [esp + 0x4a8]
        lea edx, dword ptr [esp + 0x3a8]
        push ecx
        lea eax, dword ptr [esp + 0xa0]
        push edx
        lea ecx, dword ptr [esp + 0x2c]
        push eax
        lea edx, dword ptr [esp + 0x1a8]
        push ecx
        push edx
        call dword ptr [va_10017b7f]
        mov edi, dword ptr [va_10028404]
        or ecx, 0xffffffff
        xor eax, eax
        lea edx, dword ptr [esp + 0xb0]
        repne scasb
        not ecx
        sub edi, ecx
        push eax
        mov esi, edi
        mov edi, edx
        mov edx, ecx
        or ecx, 0xffffffff
        repne scasb
        mov ecx, edx
        dec edi
        shr ecx, 0x2
        rep movsd
        mov ecx, edx
        push eax
        and ecx, 0x3
        lea eax, dword ptr [esp + 0xb8]
        rep movsb
        lea ecx, dword ptr [esp + 0x40]
        push eax
        lea edx, dword ptr [esp + 0x1bc]
        push ecx
        push edx
        call dword ptr [va_10017aee]
        lea eax, dword ptr [esp + 0x1c4]
        push eax
        call dword ptr [va_10022b6e]
        lea ecx, dword ptr [esp + 0x3d4]
        push dword ptr [va_10028400]
        lea edx, dword ptr [esp + 0xcc]
        push ecx
        lea eax, dword ptr [esp + 0x58]
        push edx
        lea ecx, dword ptr [esp + 0x2dc]
        push eax
        push ecx
        call dword ptr [va_10017aee]
        add esp, 0x4c
        push dword ptr [va_100285b0]
        push ebx
        call dword ptr [va_100183c4]
        lea edx, dword ptr [esp + 0x2a0]
        mov edi, eax
        push dword ptr [va_100285b0]
        push edx
        mov dword ptr [esp + 0x40], edi
        call dword ptr [va_100183c4]
        add esp, 0x10
        mov esi, eax
        test edi, edi
        mov dword ptr [esp + 0x18], esi
        jz l_1000fce4
        mov edx, dword ptr [esp + 0x9a8]
        lea eax, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x20]
        push eax
        mov eax, dword ptr [esp + 0x20]
        push ecx
        push edx
        push eax
        call dword ptr [va_1000eb00]
        add esp, 0x10
        cmp eax, 0x1
        mov dword ptr [esp + 0x28], eax
        jnz l_1000fb59
        mov eax, dword ptr [esp + 0x9ac]
        xor ebx, ebx
        cmp eax, ebx
        mov dword ptr [esp + 0x10], ebx
        mov dword ptr [esp + 0x14], ebx
        mov dword ptr [esp + 0x24], ebx
        jnz l_1000f81f
        cmp esi, ebx
        jz l_1000f832
        push esi
        push 0x1
        lea ecx, dword ptr [esp + 0x3c]
        push 0x2c
        push ecx
        call dword ptr [va_100180b6]
        add esp, 0x10
        test eax, eax
        jz l_1000f81f
        push 0x10
        lea edx, dword ptr [esp + 0x54]
        push dword ptr [va_10026ee0]
        push edx
        call dword ptr [va_100163e0]
        add esp, 0xc
        test eax, eax
        jnz l_1000f81f
        push esi
        push 0x1
        lea eax, dword ptr [esp + 0x68]
        push 0x30
        push eax
        call dword ptr [va_100180b6]
        add esp, 0x10
        test eax, eax
        jz l_1000f81f
        mov ecx, dword ptr [esp + 0x20]
        push 0x20
        add ecx, 0x4
        lea edx, dword ptr [esp + 0x64]
        push ecx
        push edx
        call dword ptr [va_100163e0]
        mov esi, eax
        mov eax, dword ptr [esp + 0x38]
        neg esi
        sbb esi, esi
        add eax, 0x4
        push 0x20
        lea ecx, dword ptr [esp + 0x70]
        push eax
        push ecx
        inc esi
        call dword ptr [va_100163e0]
        mov edx, dword ptr [esp + 0x9b8]
        mov edi, eax
        neg edi
        mov eax, dword ptr [edx + 0x384]
        push 0x10
        sbb edi, edi
        add eax, 0x4
        lea ecx, dword ptr [esp + 0x9c]
        push eax
        push ecx
        inc edi
        call dword ptr [va_100163e0]
        add esp, 0x24
        test eax, eax
        jnz l_1000f81b
        test esi, esi
        jnz l_1000f7f4
        test edi, edi
        jz l_1000f81b
    l_1000f7f4:
        mov edx, dword ptr [esp + 0x18]
        push edx
        call dword ptr [va_1001834e]
        mov eax, dword ptr [esp + 0x34]
        push eax
        call dword ptr [va_1001834e]
        add esp, 0x8
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x98c
        ret
    l_1000f81b:
        mov esi, dword ptr [esp + 0x18]
    l_1000f81f:
        xor ebx, ebx
        cmp esi, ebx
        jz l_1000f82e
        push esi
        call dword ptr [va_1001834e]
        add esp, 0x4
    l_1000f82e:
        mov edi, dword ptr [esp + 0x30]
    l_1000f832:
        lea ecx, dword ptr [esp + 0x298]
        push dword ptr [va_100285ac]
        push ecx
        call dword ptr [va_100183c4]
        add esp, 0x8
        cmp eax, ebx
        mov dword ptr [esp + 0x18], eax
        jnz l_1000f887
        push dword ptr [va_10028590]
        call dword ptr [va_10016100]
        add esp, 0x4
        lea edx, dword ptr [esp + 0x298]
        push edx
        push dword ptr [va_10028568]
        call dword ptr [va_10016040]
        push edi
        call dword ptr [va_1001834e]
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x98c
        ret
    l_1000f887:
        lea eax, dword ptr [esp + 0x24]
        lea ecx, dword ptr [esp + 0x10]
        push eax
        lea edx, dword ptr [esp + 0x18]
        push ecx
        push edx
        push edi
        call dword ptr [va_1000ee60]
        add esp, 0x10
        cmp eax, 0x6
        jnz l_1000fb82
        mov eax, dword ptr [esp + 0x20]
        cmp eax, ebx
        jz l_1000fb44
        cmp dword ptr [eax + 0x38], ebx
        jz l_1000f9f0
        mov eax, dword ptr [esp + 0x10]
        imul eax, dword ptr [esp + 0x14]
        push eax
        call dword ptr [va_10016440]
        mov ebx, eax
        add esp, 0x4
        test ebx, ebx
        jz l_1000fb44
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x14]
        lea ecx, dword ptr [esp + 0x59c]
        push ebx
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        push edx
        push eax
        push ecx
        call dword ptr [va_1000f0c0]
        mov ecx, dword ptr [esp + 0x24]
        mov edx, dword ptr [esp + 0x28]
        mov eax, ecx
        mov dword ptr [esp + 0x54], ecx
        mov ecx, 0x1
        imul eax, edx
        mov dword ptr [esp + 0x58], ecx
        mov dword ptr [esp + 0x60], ecx
        mov ecx, dword ptr [va_10026ee0]
        mov ecx, dword ptr [ecx]
        mov dword ptr [esp + 0x50], edx
        mov edx, dword ptr [va_10026ee4]
        mov edx, dword ptr [edx]
        mov dword ptr [esp + 0x64], ecx
        mov ecx, dword ptr [va_10026ee8]
        mov ecx, dword ptr [ecx]
        mov dword ptr [esp + 0x68], edx
        mov edx, dword ptr [va_10026eec]
        mov edx, dword ptr [edx]
        mov dword ptr [esp + 0x6c], ecx
        mov ecx, dword ptr [esp + 0x34]
        add eax, 0x45c
        lea edi, dword ptr [esp + 0x74]
        mov dword ptr [esp + 0x48], eax
        lea esi, dword ptr [ecx + 0x4]
        mov ecx, 0x8
        mov dword ptr [esp + 0x4c], 0x5c
        mov byte ptr [esp + 0x5c], 0x0
        mov byte ptr [esp + 0x5d], 0x0
        mov byte ptr [esp + 0x5e], 0x0
        mov byte ptr [esp + 0x5f], 0x0
        mov dword ptr [esp + 0x70], edx
        rep movsd
        mov edx, dword ptr [ebp]
        push eax
        mov dword ptr [esp + 0x98], edx
        mov ecx, dword ptr [ebp + 0x4]
        mov dword ptr [esp + 0x9c], ecx
        mov edx, dword ptr [ebp + 0x8]
        mov dword ptr [esp + 0xa0], edx
        mov ecx, dword ptr [ebp + 0xc]
        mov dword ptr [esp + 0xa4], ecx
        call dword ptr [va_10003800]
        add esp, 0x18
        test eax, eax
        jz l_1000f9ea
        mov esi, dword ptr [esp + 0x18]
        lea edx, dword ptr [esp + 0x34]
        push esi
        push 0x1
        push 0x5c
        push edx
        call dword ptr [va_10018244]
        push esi
        push 0x1
        lea eax, dword ptr [esp + 0x5b4]
        push 0x400
        push eax
        call dword ptr [va_10018244]
        mov ecx, dword ptr [esp + 0x30]
        push esi
        imul ecx, dword ptr [esp + 0x38]
        push 0x1
        push ecx
        push ebx
        call dword ptr [va_10018244]
        add esp, 0x30
    l_1000f9ea:
        push ebx
        jmp l_1000fb34
    l_1000f9f0:
        mov edx, dword ptr [eax + 0x30]
        mov ecx, dword ptr [eax + 0x2c]
        mov ebx, dword ptr [eax + 0x28]
        mov eax, dword ptr [eax + 0x24]
        add edx, ecx
        add edx, ebx
        lea ebx, dword ptr [edx + eax*1 + 0x7]
        shr ebx, 0x3
        mov ecx, ebx
        imul ecx, dword ptr [esp + 0x10]
        imul ecx, dword ptr [esp + 0x14]
        push ecx
        call dword ptr [va_10016440]
        add esp, 0x4
        mov dword ptr [esp + 0x1c], eax
        test eax, eax
        jz l_1000fb44
        mov edx, dword ptr [esp + 0x20]
        mov ecx, dword ptr [esp + 0x14]
        push eax
        mov eax, dword ptr [esp + 0x14]
        push edx
        mov edx, dword ptr [esp + 0x2c]
        push ebx
        push eax
        push ecx
        push edx
        call dword ptr [va_1000f410]
        mov eax, dword ptr [esp + 0x28]
        mov edx, ebx
        imul edx, eax
        mov ecx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x58], eax
        imul edx, ecx
        mov eax, dword ptr [esp + 0x38]
        add edx, 0x5c
        mov dword ptr [esp + 0x4c], edx
        mov dword ptr [esp + 0x50], 0x5c
        mov dword ptr [esp + 0x54], ecx
        mov dword ptr [esp + 0x5c], ebx
        mov cl, byte ptr [eax + 0x30]
        lea esi, dword ptr [eax + 0x4]
        mov byte ptr [esp + 0x60], cl
        mov cl, byte ptr [eax + 0x24]
        mov byte ptr [esp + 0x61], cl
        mov cl, byte ptr [eax + 0x28]
        mov byte ptr [esp + 0x62], cl
        mov cl, byte ptr [eax + 0x2c]
        mov byte ptr [esp + 0x63], cl
        mov ecx, dword ptr [va_10026ee0]
        mov ecx, dword ptr [ecx]
        mov dword ptr [esp + 0x68], ecx
        mov ecx, dword ptr [va_10026ee4]
        mov ecx, dword ptr [ecx]
        mov dword ptr [esp + 0x6c], ecx
        mov ecx, dword ptr [va_10026ee8]
        mov ecx, dword ptr [ecx]
        mov dword ptr [esp + 0x70], ecx
        mov ecx, dword ptr [va_10026eec]
        mov ecx, dword ptr [ecx]
        mov dword ptr [esp + 0x74], ecx
        mov ecx, 0x8
        lea edi, dword ptr [esp + 0x78]
        mov dword ptr [esp + 0x64], 0x0
        rep movsd
        mov eax, dword ptr [ebp]
        push edx
        mov dword ptr [esp + 0x9c], eax
        mov ecx, dword ptr [ebp + 0x4]
        mov dword ptr [esp + 0xa0], ecx
        mov eax, dword ptr [ebp + 0x8]
        mov dword ptr [esp + 0xa4], eax
        mov ecx, dword ptr [ebp + 0xc]
        mov dword ptr [esp + 0xa8], ecx
        call dword ptr [va_10003800]
        add esp, 0x1c
        test eax, eax
        jz l_1000fb2f
        mov esi, dword ptr [esp + 0x18]
        lea edx, dword ptr [esp + 0x34]
        push esi
        push 0x1
        push 0x5c
        push edx
        call dword ptr [va_10018244]
        imul ebx, dword ptr [esp + 0x20]
        imul ebx, dword ptr [esp + 0x24]
        mov eax, dword ptr [esp + 0x2c]
        push esi
        push 0x1
        push ebx
        push eax
        call dword ptr [va_10018244]
        add esp, 0x20
    l_1000fb2f:
        mov ecx, dword ptr [esp + 0x1c]
        push ecx
    l_1000fb34:
        call dword ptr [va_10016450]
        add esp, 0x4
        mov dword ptr [esp + 0x28], 0x1
    l_1000fb44:
        mov eax, dword ptr [esp + 0x24]
        test eax, eax
        jz l_1000fb55
        push eax
        call dword ptr [va_10016450]
        add esp, 0x4
    l_1000fb55:
        mov esi, dword ptr [esp + 0x18]
    l_1000fb59:
        mov edx, dword ptr [esp + 0x30]
        push edx
        call dword ptr [va_1001834e]
        add esp, 0x4
    l_1000fb66:
        test esi, esi
        jz l_1000fb73
        push esi
        call dword ptr [va_1001834e]
        add esp, 0x4
    l_1000fb73:
        mov eax, dword ptr [esp + 0x28]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x98c
        ret
    l_1000fb82:
        cmp eax, 0x7
        jnz l_1000fb55
        mov eax, dword ptr [esp + 0x2c]
        cmp eax, ebx
        jz l_1000fb55
        mov edx, dword ptr [eax + 0x30]
        mov ecx, dword ptr [eax + 0x2c]
        mov ebx, dword ptr [eax + 0x28]
        mov eax, dword ptr [eax + 0x24]
        add edx, ecx
        add edx, ebx
        lea ebx, dword ptr [edx + eax*1 + 0x7]
        shr ebx, 0x3
        mov ecx, ebx
        imul ecx, dword ptr [esp + 0x10]
        imul ecx, dword ptr [esp + 0x14]
        push ecx
        call dword ptr [va_10016440]
        add esp, 0x4
        mov dword ptr [esp + 0x1c], eax
        test eax, eax
        jz l_1000fb55
        mov edx, dword ptr [esp + 0x2c]
        mov ecx, dword ptr [esp + 0x14]
        push eax
        mov eax, dword ptr [esp + 0x14]
        push edx
        mov edx, dword ptr [esp + 0x2c]
        push ebx
        push eax
        push ecx
        push edx
        call dword ptr [va_1000f270]
        mov eax, dword ptr [esp + 0x28]
        mov edx, ebx
        imul edx, eax
        mov ecx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x58], eax
        imul edx, ecx
        mov eax, dword ptr [esp + 0x44]
        add edx, 0x5c
        mov dword ptr [esp + 0x4c], edx
        mov dword ptr [esp + 0x50], 0x5c
        mov dword ptr [esp + 0x54], ecx
        mov dword ptr [esp + 0x5c], ebx
        mov cl, byte ptr [eax + 0x30]
        lea esi, dword ptr [eax + 0x4]
        mov byte ptr [esp + 0x60], cl
        mov cl, byte ptr [eax + 0x24]
        mov byte ptr [esp + 0x61], cl
        mov cl, byte ptr [eax + 0x28]
        mov byte ptr [esp + 0x62], cl
        mov cl, byte ptr [eax + 0x2c]
        mov byte ptr [esp + 0x63], cl
        mov ecx, dword ptr [va_10026ee0]
        mov ecx, dword ptr [ecx]
        mov dword ptr [esp + 0x68], ecx
        mov ecx, dword ptr [va_10026ee4]
        mov ecx, dword ptr [ecx]
        mov dword ptr [esp + 0x6c], ecx
        mov ecx, dword ptr [va_10026ee8]
        mov ecx, dword ptr [ecx]
        mov dword ptr [esp + 0x70], ecx
        mov ecx, dword ptr [va_10026eec]
        mov ecx, dword ptr [ecx]
        mov dword ptr [esp + 0x74], ecx
        mov ecx, 0x8
        lea edi, dword ptr [esp + 0x78]
        mov dword ptr [esp + 0x64], 0x0
        rep movsd
        mov eax, dword ptr [ebp]
        push edx
        mov dword ptr [esp + 0x9c], eax
        mov ecx, dword ptr [ebp + 0x4]
        mov dword ptr [esp + 0xa0], ecx
        mov eax, dword ptr [ebp + 0x8]
        mov dword ptr [esp + 0xa4], eax
        mov ecx, dword ptr [ebp + 0xc]
        mov dword ptr [esp + 0xa8], ecx
        call dword ptr [va_10003800]
        add esp, 0x1c
        test eax, eax
        jz l_1000fcca
        mov esi, dword ptr [esp + 0x18]
        lea edx, dword ptr [esp + 0x34]
        push esi
        push 0x1
        push 0x5c
        push edx
        call dword ptr [va_10018244]
        imul ebx, dword ptr [esp + 0x20]
        imul ebx, dword ptr [esp + 0x24]
        mov eax, dword ptr [esp + 0x2c]
        push esi
        push 0x1
        push ebx
        push eax
        call dword ptr [va_10018244]
        add esp, 0x20
    l_1000fcca:
        mov ecx, dword ptr [esp + 0x1c]
        push ecx
        call dword ptr [va_10016450]
        add esp, 0x4
        mov dword ptr [esp + 0x28], 0x1
        jmp l_1000fb55
    l_1000fce4:
        push ebx
        push dword ptr [va_10028544]
        call dword ptr [va_10016100]
        add esp, 0x8
        jmp l_1000fb66
    l_1000fcf7:
        pop edi
        pop esi
        pop ebp
        or eax, 0xffffffff
        pop ebx
        add esp, 0x98c
        ret
    }
}

}  // namespace

// Texturcache für eine .ppm-Datei: Ziel <Laufwerk><Verzeichnis>tcache\<Name>.txf. Ohne force und mit passendem Kopf
// (GUID 0x10026ee0, 32 Byte ab +4 eines der zwei Formate aus format_list_pick_1000eb00, Gerätekennung [dev+0x384]+4)
// bleibt die Datei, Rückgabe 1. Sonst PNM laden (6 RGB, 7 RGBA), auf 8 Bit mit Palette bzw. ins Format wandeln und
// mit Kopf (0x5c Byte) neu schreiben. -1 ohne Gerät, Format oder Quelldatei, sonst Ergebnis der Formatwahl bzw. 1.
// FUNCTION: D3D 0x1000f5a0
int __cdecl texture_cache_update_txf_1000f5a0(uint8_t* dev, const char* path, uint32_t mode, int force) {
    fill_va();
    return asm_1000f5a0(dev, path, mode, force);
}
D3D_HOOK(0x1000f5a0, texture_cache_update_txf_1000f5a0, "81 ec 8c 09 00 00");
