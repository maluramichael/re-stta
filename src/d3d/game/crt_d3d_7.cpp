// CRT-Funktionen der D3D.dll mit Registerkonventionen, Stapeltricks und SEH, nachgebaut aus der Disassembly, Beleg
// ghidra/dump.py <adresse> --modul D3D. Enthalten: Stapelprüfung (_alloca-Probe 0x100175e0), Kern von pow
// (0x10017d92), LCMapString-Hülle mit Stapelpuffern (0x1001ed0d), globales und lokales Abwickeln von SEH-Rahmen,
// NLG-Meldungen für Debugger, Abwickeln für longjmp, Aufruf eines Catch-/Unwind-Funclets (0x10022d30), terminate
// und der Unhandled-Exception-Filter für C++-Ausnahmen. Alle als naked asm 1:1 (Zellen für absolute Adressen, Init
// über D3D_INIT, Konvention wie in crt_d3d_4.cpp, Vorlagen der Exe: crt_rest_0.cpp, crt_rest_2.cpp, crt_rest_4.cpp,
// crt_w23.cpp).
// C4733 (FS:0 im Inline-asm): Die Rahmen registrieren Handler über Zellen; seit #3175 zeigen sie auf die eigenen
// Kopien von _except_handler3 0x10020f00 und dem Abwickel-Handler 0x10020e28 (crt_d3d_seh.cpp).
#include "../hook.h"

#include <cstdint>

#pragma warning(push)
#pragma warning(disable : 4733)

// Absolute Adressen X der Original-DLL gehen über die Zellen va_X (X + delta) bzw. iat_X (Inhalt der IAT):
// Speicheroperanden als push r / mov r, va_X / Befehl mit [r] / pop r, Laden eines 32-Bit-Registers als
// mov r, va_X / mov r, [r], Aufrufe als call [va_X], Direktwerte als push va_X bzw. mov r, va_X, Sprünge nach X als
// jmp [va_X] (bedingte über ein Sprungbrett X_<adr> am Ende der Funktion). Alle übrigen Befehle sind bytegleich.

// Eigene SEH-Teile (crt_d3d_seh.cpp), #3175.
struct ScopeEntry;
extern const ScopeEntry g_scope_1001ed0d[2];
extern const ScopeEntry g_scope_1001ef5c[1];
extern const ScopeEntry g_scope_10022d7c[2];
int __cdecl crt_except_handler3_10020f00(EXCEPTION_RECORD*, void*, CONTEXT*, void*);
int __cdecl crt_unwind_handler_10020e28(EXCEPTION_RECORD*, void*, CONTEXT*, void**);

namespace {

uint32_t va_100175e0;  // _alloca-Probe (Hook leitet auf crt_chkstk_100175e0)
uint32_t va_10017f65;  // Ganzzahl-/Paritätsprüfung von pow
uint32_t va_1001883b;  // abort
uint32_t va_1001c450;  // Fehlerbehandlung mit zwei Argumenten
uint32_t va_1001c4b0;  // 2^x
uint32_t va_1001c4c5;  // Steuerwort setzen
uint32_t va_1001c4f5;  // double laden mit Klassifizierung
uint32_t va_1001c54e;  // Ende ohne Fehlerprüfung (Steuerwort zurück)
uint32_t va_1001c599;  // Ende mit Bereichsprüfung
uint32_t va_1001c63c;  // Sonderfälle von pow (NaN/unendlich)
uint32_t va_1001ef31;  // strnlen
uint32_t va_10020e28;  // Handler des Rahmens von 0x10020e4a
uint32_t va_10020e4a;
uint32_t va_10020ed5;
uint32_t va_10020ede;
uint32_t va_10020f00;  // _except_handler3
uint32_t va_10022d7c;
uint32_t va_10022e36;  // Codezeiger gültig?
uint32_t va_10023784;  // "" (LCMapStringA-Probe)
uint32_t va_10023788;  // L"" (LCMapStringW-Probe)
uint32_t va_10023790;  // Scope-Tabelle von 0x1001ed0d
uint32_t va_10023960;  // Scope-Tabelle von 0x10022d7c
uint32_t va_10028928;  // "pow" (Name für die Fehlerbehandlung)
uint32_t va_1002aea0;  // 80 Bit +unendlich
uint32_t va_1002af10;  // 80 Bit QNaN (Indefinite)
uint32_t va_1002b54c;  // NLG-Block: +4 EAX, +8 Code, +0xc EBP
uint32_t va_100cab08;  // Fehlerprüfung der Mathe-Funktionen abgeschaltet
uint32_t va_100cad40;  // Codepage des Gebietsschemas
uint32_t va_100cad48;  // 0 unbekannt, 1 LCMapStringW geht, 2 nur LCMapStringA
uint32_t va_100caff4;  // terminate-Handler
uint32_t va_100caff8;  // vorheriger Unhandled-Exception-Filter
uint32_t iat_10023028;  // WideCharToMultiByte
uint32_t iat_10023070;  // MultiByteToWideChar
uint32_t iat_10023138;  // LCMapStringA
uint32_t iat_1002313c;  // LCMapStringW
uint32_t iat_10023144;  // RtlUnwind (Thunk 0x10021a50: jmp [0x10023144])

void fill_cells_dc7() {
    const intptr_t d = d3d::delta();
    va_100175e0 = static_cast<uint32_t>(0x100175e0 + d);
    va_10017f65 = static_cast<uint32_t>(0x10017f65 + d);
    va_1001883b = static_cast<uint32_t>(0x1001883b + d);
    va_1001c450 = static_cast<uint32_t>(0x1001c450 + d);
    va_1001c4b0 = static_cast<uint32_t>(0x1001c4b0 + d);
    va_1001c4c5 = static_cast<uint32_t>(0x1001c4c5 + d);
    va_1001c4f5 = static_cast<uint32_t>(0x1001c4f5 + d);
    va_1001c54e = static_cast<uint32_t>(0x1001c54e + d);
    va_1001c599 = static_cast<uint32_t>(0x1001c599 + d);
    va_1001c63c = static_cast<uint32_t>(0x1001c63c + d);
    va_1001ef31 = static_cast<uint32_t>(0x1001ef31 + d);
    va_10020e28 = reinterpret_cast<uint32_t>(&crt_unwind_handler_10020e28);  // eigener Handler (#3175)
    va_10020e4a = static_cast<uint32_t>(0x10020e4a + d);
    va_10020ed5 = static_cast<uint32_t>(0x10020ed5 + d);
    va_10020ede = static_cast<uint32_t>(0x10020ede + d);
    va_10020f00 = reinterpret_cast<uint32_t>(&crt_except_handler3_10020f00);  // eigener Handler (#3175)
    va_10022d7c = static_cast<uint32_t>(0x10022d7c + d);
    va_10022e36 = static_cast<uint32_t>(0x10022e36 + d);
    va_10023784 = static_cast<uint32_t>(0x10023784 + d);
    va_10023788 = static_cast<uint32_t>(0x10023788 + d);
    va_10023790 = reinterpret_cast<uint32_t>(g_scope_1001ed0d);  // eigene Scope-Tabelle (#3175)
    va_10023960 = reinterpret_cast<uint32_t>(g_scope_10022d7c);  // eigene Scope-Tabelle (#3175)
    va_10028928 = static_cast<uint32_t>(0x10028928 + d);
    va_1002aea0 = static_cast<uint32_t>(0x1002aea0 + d);
    va_1002af10 = static_cast<uint32_t>(0x1002af10 + d);
    va_1002b54c = static_cast<uint32_t>(0x1002b54c + d);
    va_100cab08 = static_cast<uint32_t>(0x100cab08 + d);
    va_100cad40 = static_cast<uint32_t>(0x100cad40 + d);
    va_100cad48 = static_cast<uint32_t>(0x100cad48 + d);
    va_100caff4 = static_cast<uint32_t>(0x100caff4 + d);
    va_100caff8 = static_cast<uint32_t>(0x100caff8 + d);
    iat_10023028 = *reinterpret_cast<const uint32_t*>(0x10023028 + d);
    iat_10023070 = *reinterpret_cast<const uint32_t*>(0x10023070 + d);
    iat_10023138 = *reinterpret_cast<const uint32_t*>(0x10023138 + d);
    iat_1002313c = *reinterpret_cast<const uint32_t*>(0x1002313c + d);
    iat_10023144 = *reinterpret_cast<const uint32_t*>(0x10023144 + d);
}
D3D_INIT(fill_cells_dc7);

}  // namespace

// Stapelprüfung für _alloca: Größe in EAX, berührt den neuen Stapelbereich seitenweise (4 KB), setzt ESP um EAX
// tiefer und springt per PUSH/RET zur Rücksprungadresse. ECX bleibt erhalten. Registerkonvention, darum naked 1:1
// (Vorlage fn_54e710 der Exe, bytegleich).
// FUNCTION: D3D 0x100175e0
__declspec(naked) void __cdecl crt_chkstk_100175e0() {
    __asm {
        push ecx
        cmp eax, 0x1000
        lea ecx, dword ptr [esp + 0x8]
        jc L_10017600
    L_100175ec:
        sub ecx, 0x1000
        sub eax, 0x1000
        test dword ptr [ecx], eax
        cmp eax, 0x1000
        jnc L_100175ec
    L_10017600:
        sub ecx, eax
        mov eax, esp
        test dword ptr [ecx], eax
        mov esp, ecx
        mov ecx, dword ptr [eax]
        mov eax, dword ptr [eax + 0x4]
        push eax
        ret
    }
}
D3D_HOOK(0x100175e0, crt_chkstk_100175e0, "51 3d 00 10 00 00");

// Kern von pow (aus 0x10017d70): Basis und Exponent als double auf dem Stapel des Aufrufers ([esp+4] Basis,
// [esp+0xc] Exponent nach dem Rücksprung), beide auch in ST1/ST0, EAX = obere Hälfte der Basis. Sichert das
// Steuerwort auf dem Stapel (setzt 0x27f über 0x1001c4c5), lädt über 0x1001c4f5 (ZF für 0/Sonderwerte), rechnet
// y*log2(x) und 2^ über 0x1001c4b0; negative Basis nur bei ganzzahligem Exponenten (Parität 0x10017f65, Vorzeichen
// bei ungerade), sonst QNaN 0x1002af10 mit Code 1. Basis 0: 0 bzw. unendlich 0x1002aea0 (Code 2) je Vorzeichen des
// Exponenten; Basis oder Exponent NaN/unendlich über 0x1001c63c. Ausgänge 0x1001c54e (ohne Fehlerprüfung,
// 0x100cab08 != 0) und 0x1001c599 bzw. 0x1001c450 (Fehlerbehandlung, ECX = "pow" 0x10028928, EDX = 0x1d).
// Registerkonvention und x87, darum naked 1:1; Sprünge in die Ausgänge über Zellen.
// FUNCTION: D3D 0x10017d92
__declspec(naked) void crt_pow_core_10017d92() {
    __asm {
        mov ecx, eax
        push eax
        fstcw word ptr [esp]
        cmp word ptr [esp], 0x27f
        jz L_10017da6
        call dword ptr [va_1001c4c5]
    L_10017da6:
        and ecx, 0x7ff00000
        lea edx, dword ptr [esp + 0x8]
        cmp ecx, 0x7ff00000
        jz L_10017e59
        call dword ptr [va_1001c4f5]
        jz L_10017e55
        test eax, 0x7ff00000
        jz L_10017ec8
    L_10017dd2:
        mov cl, byte ptr [esp + 0xf]
        and cl, 0x80
        jnz L_10017f40
    L_10017ddf:
        fyl2x
        call dword ptr [va_1001c4b0]
        cmp cl, 0x1
        jnz L_10017ded
        fchs
    L_10017ded:
        push eax
        mov eax, va_100cab08
        cmp dword ptr [eax], 0x0
        pop eax
        jnz X_1001c54e
        mov ecx, va_10028928
        mov edx, 0x1d
        jmp dword ptr [va_1001c599]
    L_10017e0a:
        push ecx
        mov ecx, va_100cab08
        cmp dword ptr [ecx], 0x0
        pop ecx
        jnz X_1001c54e
        mov ecx, va_10028928
        mov edx, 0x1d
        call dword ptr [va_1001c450]
        pop edx
        ret
    L_10017e29:
        lea edx, dword ptr [esp + 0x8]
        call dword ptr [va_1001c4f5]
        test byte ptr [esp + 0x16], 0x8
        jnz L_10017e3c
        inc ecx
        jmp L_10017e6f
    L_10017e3c:
        faddp st(1), st
        mov eax, 0x1
        jmp L_10017e0a
    L_10017e45:
        test byte ptr [esp + 0xe], 0x8
        jnz L_10017e3c
    L_10017e4c:
        faddp st(1), st
        mov eax, 0x7
        jmp L_10017e0a
    L_10017e55:
        xor ecx, ecx
        jmp L_10017e6f
    L_10017e59:
        xor ecx, ecx
        and eax, 0xfffff
        or eax, dword ptr [esp + 0x10]
        jnz L_10017e29
        lea edx, dword ptr [esp + 0x8]
        call dword ptr [va_1001c4f5]
    L_10017e6f:
        mov eax, dword ptr [esp + 0xc]
        mov edx, eax
        and eax, 0x7ff00000
        and edx, 0xfffff
        cmp eax, 0x7ff00000
        jnz L_10017e8d
        or edx, dword ptr [esp + 0x8]
        jnz L_10017e45
    L_10017e8d:
        test ecx, ecx
        jnz L_10017e4c
        sub esp, 0x74
        mov ecx, esp
        push ecx
        sub esp, 0x10
        fstp qword ptr [esp]
        fstp qword ptr [esp + 0x8]
        fsave [ecx + 0x8]
        call dword ptr [va_1001c63c]
        add esp, 0x10
        pop ecx
        frstor [ecx + 0x8]
        fld qword ptr [ecx]
        add esp, 0x74
        test eax, eax
        jz X_1001c54e
        mov eax, 0x1
        jmp L_10017e0a
    L_10017ec8:
        mov eax, dword ptr [esp + 0xc]
        and eax, 0xfffff
        or eax, dword ptr [esp + 0x8]
        jnz L_10017dd2
        fstp st(0)
        mov eax, dword ptr [esp + 0x14]
        test eax, 0x7ff00000
        jz L_10017f25
        call dword ptr [va_10017f65]
        mov ch, byte ptr [esp + 0xf]
        shr ch, 0x7
        test dword ptr [esp + 0x17], 0x80
        jz L_10017f14
        push eax
        mov eax, va_1002aea0
        fld tbyte ptr [eax]
        pop eax
        test cl, ch
        jz L_10017f0a
        fchs
    L_10017f0a:
        mov eax, 0x2
        jmp L_10017e0a
    L_10017f14:
        fldz
        test cl, ch
        jz X_1001c54e
        fchs
        jmp dword ptr [va_1001c54e]
    L_10017f25:
        fstp st(0)
        and eax, 0xfffff
        or eax, dword ptr [esp + 0x10]
        jnz L_10017f39
        fld1
        jmp dword ptr [va_1001c54e]
    L_10017f39:
        fldz
        jmp dword ptr [va_1001c54e]
    L_10017f40:
        fld st(1)
        call dword ptr [va_10017f65]
        fchs
        test cl, cl
        jnz L_10017ddf
        fstp st(0)
        fstp st(0)
        push eax
        mov eax, va_1002af10
        fld tbyte ptr [eax]
        pop eax
        mov eax, 0x1
        jmp L_10017e0a
    X_1001c54e:
        jmp dword ptr [va_1001c54e]
    }
}
D3D_HOOK(0x10017d92, crt_pow_core_10017d92, "8b c8 50 9b d9 3c 24");

// LCMapString-Hülle (lcid, flags, src, srclen, dst, dstlen, codepage, fehler): stellt beim ersten Aufruf fest, ob
// LCMapStringW geht (0x100cad48 = 1) oder nur LCMapStringA (= 2). srclen > 0 wird über 0x1001ef31 begrenzt. Im A-Fall
// direkt LCMapStringA. Im W-Fall Quelle per MultiByteToWideChar (Codepage 0 = 0x100cad40, fehler != 0:
// MB_ERR_INVALID_CHARS) in einen Stapelpuffer (_alloca 0x100175e0), Länge per LCMapStringW; bei LCMAP_SORTKEY (0x400)
// direkt in dst (dstlen 0: nur Länge, zu klein: 0), sonst in einen zweiten Stapelpuffer und per WideCharToMultiByte
// (0x220) zurück. Rückgabe Länge bzw. 0.
// SEH-Rahmen mit _except_handler3 0x10020f00 und Scope-Tabelle 0x10023790 (über Zellen). Seit #3175 zeigen die
// Zellen auf die eigenen Gegenstücke in crt_d3d_seh.cpp (Filter und __except-Blöcke 0x1001ee21/0x1001eed5 mit dem
// Rest der Funktion als Kopie); die Sprünge über die Blöcke hinweg (jmp L_1001ee30, jmp L_1001eee3) bleiben stehen.
// FUNCTION: D3D 0x1001ed0d
__declspec(naked) int __cdecl crt_lcmap_string_1001ed0d(int /*lcid*/, int /*flags*/, const char* /*src*/, int /*srclen*/,
                                                       char* /*dst*/, int /*dstlen*/, int /*codepage*/, int /*fehler*/) {
    __asm {
        push ebp
        mov ebp, esp
        push -0x1
        push va_10023790
        push va_10020f00
        mov eax, dword ptr fs:[0x0]
        push eax
        mov dword ptr fs:[0x0], esp
        sub esp, 0x1c
        push ebx
        push esi
        push edi
        mov dword ptr [ebp - 0x18], esp
        xor edi, edi
        push eax
        mov eax, va_100cad48
        cmp dword ptr [eax], edi
        pop eax
        jnz L_1001ed83
        push edi
        push edi
        push 0x1
        pop ebx
        push ebx
        push va_10023788
        mov esi, 0x100
        push esi
        push edi
        call dword ptr [iat_1002313c]
        test eax, eax
        jz L_1001ed61
        push ecx
        mov ecx, va_100cad48
        mov dword ptr [ecx], ebx
        pop ecx
        jmp L_1001ed83
    L_1001ed61:
        push edi
        push edi
        push ebx
        push va_10023784
        push esi
        push edi
        call dword ptr [iat_10023138]
        test eax, eax
        jz L_1001ee9b
        push ecx
        mov ecx, va_100cad48
        mov dword ptr [ecx], 0x2
        pop ecx
    L_1001ed83:
        cmp dword ptr [ebp + 0x14], edi
        jle L_1001ed98
        push dword ptr [ebp + 0x14]
        push dword ptr [ebp + 0x10]
        call dword ptr [va_1001ef31]
        pop ecx
        pop ecx
        mov dword ptr [ebp + 0x14], eax
    L_1001ed98:
        mov eax, va_100cad48
        mov eax, dword ptr [eax]
        cmp eax, 0x2
        jnz L_1001edbf
        push dword ptr [ebp + 0x1c]
        push dword ptr [ebp + 0x18]
        push dword ptr [ebp + 0x14]
        push dword ptr [ebp + 0x10]
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        call dword ptr [iat_10023138]
        jmp L_1001ee9d
    L_1001edbf:
        cmp eax, 0x1
        jnz L_1001ee9b
        cmp dword ptr [ebp + 0x20], edi
        jnz L_1001edd5
        mov eax, va_100cad40
        mov eax, dword ptr [eax]
        mov dword ptr [ebp + 0x20], eax
    L_1001edd5:
        push edi
        push edi
        push dword ptr [ebp + 0x14]
        push dword ptr [ebp + 0x10]
        mov eax, dword ptr [ebp + 0x24]
        neg eax
        sbb eax, eax
        and eax, 0x8
        inc eax
        push eax
        push dword ptr [ebp + 0x20]
        call dword ptr [iat_10023070]
        mov ebx, eax
        mov dword ptr [ebp - 0x1c], ebx
        cmp ebx, edi
        jz L_1001ee9b
        mov dword ptr [ebp - 0x4], edi
        lea eax, dword ptr [ebx + ebx*1]
        add eax, 0x3
        and al, 0xfc
        call dword ptr [va_100175e0]
        mov dword ptr [ebp - 0x18], esp
        mov eax, esp
        mov dword ptr [ebp - 0x24], eax
        or dword ptr [ebp - 0x4], 0xffffffff
        jmp L_1001ee30
    L_1001ee30:
        cmp dword ptr [ebp - 0x24], edi
        jz L_1001ee9b
        push ebx
        push dword ptr [ebp - 0x24]
        push dword ptr [ebp + 0x14]
        push dword ptr [ebp + 0x10]
        push 0x1
        push dword ptr [ebp + 0x20]
        call dword ptr [iat_10023070]
        test eax, eax
        jz L_1001ee9b
        push edi
        push edi
        push ebx
        push dword ptr [ebp - 0x24]
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        call dword ptr [iat_1002313c]
        mov esi, eax
        mov dword ptr [ebp - 0x28], esi
        cmp esi, edi
        jz L_1001ee9b
        test byte ptr [ebp + 0xd], 0x4
        jz L_1001eeaf
        cmp dword ptr [ebp + 0x1c], edi
        jz L_1001ef2a
        cmp esi, dword ptr [ebp + 0x1c]
        jg L_1001ee9b
        push dword ptr [ebp + 0x1c]
        push dword ptr [ebp + 0x18]
        push ebx
        push dword ptr [ebp - 0x24]
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        call dword ptr [iat_1002313c]
        test eax, eax
        jnz L_1001ef2a
    L_1001ee9b:
        xor eax, eax
    L_1001ee9d:
        lea esp, dword ptr [ebp - 0x38]
        mov ecx, dword ptr [ebp - 0x10]
        mov dword ptr fs:[0x0], ecx
        pop edi
        pop esi
        pop ebx
        leave
        ret
    L_1001eeaf:
        mov dword ptr [ebp - 0x4], 0x1
        lea eax, dword ptr [esi + esi*1]
        add eax, 0x3
        and al, 0xfc
        call dword ptr [va_100175e0]
        mov dword ptr [ebp - 0x18], esp
        mov ebx, esp
        mov dword ptr [ebp - 0x20], ebx
        or dword ptr [ebp - 0x4], 0xffffffff
        jmp L_1001eee3
    L_1001eee3:
        cmp ebx, edi
        jz L_1001ee9b
        push esi
        push ebx
        push dword ptr [ebp - 0x1c]
        push dword ptr [ebp - 0x24]
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        call dword ptr [iat_1002313c]
        test eax, eax
        jz L_1001ee9b
        cmp dword ptr [ebp + 0x1c], edi
        push edi
        push edi
        jnz L_1001ef0a
        push edi
        push edi
        jmp L_1001ef10
    L_1001ef0a:
        push dword ptr [ebp + 0x1c]
        push dword ptr [ebp + 0x18]
    L_1001ef10:
        push esi
        push ebx
        push 0x220
        push dword ptr [ebp + 0x20]
        call dword ptr [iat_10023028]
        mov esi, eax
        cmp esi, edi
        jz L_1001ee9b
    L_1001ef2a:
        mov eax, esi
        jmp L_1001ee9d
    }
}
D3D_HOOK(0x1001ed0d, crt_lcmap_string_1001ed0d, "55 8b ec 6a ff 68 90 37 02 10");

// Alle SEH-Rahmen bis zum übergebenen Rahmen per RtlUnwind abwickeln (IAT 0x10023144, im Original über den Thunk
// 0x10021a50), EBX/ESI/EDI/EBP bleiben. TargetIp ist im Original 0x10020e20, der Epilog hinter dem Call; hier die
// Adresse des bytegleichen Epilogs im Nachbau (push offset), damit sie auch im Image mit gelöschten Rümpfen gilt.
// FUNCTION: D3D 0x10020e08
__declspec(naked) void __cdecl crt_global_unwind_10020e08(void* /*frame*/) {
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push esi
        push edi
        push ebp
        push 0x0
        push 0x0
        push offset L_10020e20
        push dword ptr [ebp + 0x8]
        call dword ptr [iat_10023144]
    L_10020e20:
        pop ebp
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
    }
}
D3D_HOOK(0x10020e08, crt_global_unwind_10020e08, "55 8b ec 53 56 57 55 6a 00");

// Lokales Abwickeln eines _except_handler3-Rahmens: Scope-Tabelle [frame+8] ab Ebene [frame+0xc] bis stop_level
// (oder -1) durchgehen, Ebene jeweils auf die äußere setzen, bei Einträgen ohne Filter (__finally) erst 0x10020ede
// mit 0x101 melden, dann den Handler rufen. Eigener SEH-Rahmen mit dem Handler 0x10020e28 der Original-DLL (Zelle;
// Code zwischen 0x10020e28 und 0x10020e4a, in keinem Paket), aufgebaut wie im Original.
// FUNCTION: D3D 0x10020e4a
__declspec(naked) void __cdecl crt_local_unwind_10020e4a(void* /*frame*/, int /*stop_level*/) {
    __asm {
        push ebx
        push esi
        push edi
        mov eax, dword ptr [esp + 0x10]
        push eax
        push -0x2
        push va_10020e28
        push dword ptr fs:[0x0]
        mov dword ptr fs:[0x0], esp
    L_10020e67:
        mov eax, dword ptr [esp + 0x20]
        mov ebx, dword ptr [eax + 0x8]
        mov esi, dword ptr [eax + 0xc]
        cmp esi, -0x1
        jz L_10020ea4
        cmp esi, dword ptr [esp + 0x24]
        jz L_10020ea4
        lea esi, dword ptr [esi + esi*2]
        mov ecx, dword ptr [ebx + esi*4]
        mov dword ptr [esp + 0x8], ecx
        mov dword ptr [eax + 0xc], ecx
        cmp dword ptr [ebx + esi*4 + 0x4], 0x0
        jnz L_10020ea2
        push 0x101
        mov eax, dword ptr [ebx + esi*4 + 0x8]
        call dword ptr [va_10020ede]
        call dword ptr [ebx + esi*4 + 0x8]
    L_10020ea2:
        jmp L_10020e67
    L_10020ea4:
        pop dword ptr fs:[0x0]
        add esp, 0xc
        pop edi
        pop esi
        pop ebx
        ret
    }
}
D3D_HOOK(0x10020e4a, crt_local_unwind_10020e4a, "53 56 57 8b 44 24 10");

// Meldung für Debugger (NLG): ECX, EAX und EBP nach 0x1002b554/0x1002b550/0x1002b558, RET 4 (Argument wird nicht
// gelesen). Das Original hat nur 9 Byte und springt mit JMP 0x10020ee8 in den Schwanz von 0x10020ede (dessen Rumpf im
// Image gelöscht wird). Der Nachbau enthält diesen Schwanz als Kopie (0x10020ee8 bis 0x10020ef3).
// FUNCTION: D3D 0x10020ed5
__declspec(naked) void __stdcall crt_nlg_notify1_10020ed5(int /*code*/) {
    __asm {
        push ebx
        push ecx
        mov ebx, va_1002b54c
        mov dword ptr [ebx + 0x8], ecx
        mov dword ptr [ebx + 0x4], eax
        mov dword ptr [ebx + 0xc], ebp
        pop ecx
        pop ebx
        ret 0x4
    }
}
D3D_HOOK(0x10020ed5, crt_nlg_notify1_10020ed5, "53 51 bb 4c b5 02 10");

// Wie 0x10020ed5, aber der Code kommt aus [EBP+8] des Aufrufer-Rahmens: speichert [EBP+8], EAX und EBP nach
// 0x1002b554/0x1002b550/0x1002b558, RET 4.
// FUNCTION: D3D 0x10020ede
__declspec(naked) void __stdcall crt_nlg_notify_10020ede(int /*code*/) {
    __asm {
        push ebx
        push ecx
        mov ebx, va_1002b54c
        mov ecx, dword ptr [ebp + 0x8]
        mov dword ptr [ebx + 0x8], ecx
        mov dword ptr [ebx + 0x4], eax
        mov dword ptr [ebx + 0xc], ebp
        pop ecx
        pop ebx
        ret 0x4
    }
}
D3D_HOOK(0x10020ede, crt_nlg_notify_10020ede, "53 51 bb 4c b5 02 10 8b 4d 08");

// Abwickeln für longjmp über SEH-Rahmen: EBP aus jmp_buf[0], dann 0x10020e4a mit Rahmen jmp_buf[0x18] und Ebene
// jmp_buf[0x1c], RET 4.
// FUNCTION: D3D 0x10020fbd
__declspec(naked) void __stdcall crt_longjmp_unwind_10020fbd(void* /*jmp_buf*/) {
    __asm {
        push ebp
        mov ecx, dword ptr [esp + 0x8]
        mov ebp, dword ptr [ecx]
        mov eax, dword ptr [ecx + 0x1c]
        push eax
        mov eax, dword ptr [ecx + 0x18]
        push eax
        call dword ptr [va_10020e4a]
        add esp, 0x8
        pop ebp
        ret 0x4
    }
}
D3D_HOOK(0x10020fbd, crt_longjmp_unwind_10020fbd, "55 8b 4c 24 08 8b 29");

// Funclet aufrufen (Catch-Block oder Unwind-Aktion der C++-Ausnahmebehandlung): EAX = Adresse, EBP = Rahmen+0xc,
// vorher und nachher Meldung über 0x10020ed5 (Code; 0x100 wird nachher zu 2). Ergebnis des Funclets in EAX, RET 0xc.
// FUNCTION: D3D 0x10022d30
__declspec(naked) void __stdcall crt_call_setting_frame_10022d30(void* /*funclet*/, void* /*frame*/, int /*code*/) {
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x4
        push ebx
        push ecx
        mov eax, dword ptr [ebp + 0xc]
        add eax, 0xc
        mov dword ptr [ebp - 0x4], eax
        mov eax, dword ptr [ebp + 0x8]
        push ebp
        push dword ptr [ebp + 0x10]
        mov ecx, dword ptr [ebp + 0x10]
        mov ebp, dword ptr [ebp - 0x4]
        call dword ptr [va_10020ed5]
        push esi
        push edi
        call eax
        pop edi
        pop esi
        mov ebx, ebp
        pop ebp
        mov ecx, dword ptr [ebp + 0x10]
        push ebp
        mov ebp, ebx
        cmp ecx, 0x100
        jnz L_10022d6f
        mov ecx, 0x2
    L_10022d6f:
        push ecx
        call dword ptr [va_10020ed5]
        pop ebp
        pop ecx
        pop ebx
        leave
        ret 0xc
    }
}
D3D_HOOK(0x10022d30, crt_call_setting_frame_10022d30, "55 8b ec 83 ec 04");

// terminate: ruft den Handler aus 0x100caff4 (falls gesetzt) unter einem SEH-Rahmen auf, danach abort 0x1001883b.
// _except_handler3 0x10020f00 und Scope-Tabelle 0x10023960 über Zellen. Die Tabelle zeigt auf den Abschlussblock
// 0x10022dcd (jmp abort, Ebene 0), den der Code auch selbst per call anspringt (hier als eigene Kopie), und auf
// Filter/Handler 0x10022db9/0x10022dbd (Ebene 1). Seit #3175 zeigen die Zellen auf die eigenen Gegenstücke in
// crt_d3d_seh.cpp (Tabelle, Abschlussblock und __except-Block als Kopie).
// FUNCTION: D3D 0x10022d7c
__declspec(naked) void __cdecl crt_terminate_10022d7c() {
    __asm {
        push ebp
        mov ebp, esp
        push -0x1
        push va_10023960
        push va_10020f00
        mov eax, dword ptr fs:[0x0]
        push eax
        mov dword ptr fs:[0x0], esp
        push ecx
        push ecx
        push ebx
        push esi
        push edi
        mov dword ptr [ebp - 0x18], esp
        and dword ptr [ebp - 0x4], 0x0
        mov eax, va_100caff4
        mov eax, dword ptr [eax]
        test eax, eax
        jz L_10022dc4
        mov dword ptr [ebp - 0x4], 0x1
        call eax
        jmp L_10022dc0
    L_10022dc0:
        and dword ptr [ebp - 0x4], 0x0
    L_10022dc4:
        or dword ptr [ebp - 0x4], 0xffffffff
        call L_10022dcd
    L_10022dcd:
        jmp dword ptr [va_1001883b]
    }
}
D3D_HOOK(0x10022d7c, crt_terminate_10022d7c, "55 8b ec 6a ff 68 60 39 02 10");

// Unhandled-Exception-Filter: C++-Ausnahme (0xe06d7363, 3 Parameter, Magic 0x19930520) geht an terminate
// 0x10022d7c (Sprung über die Zelle). Sonst den vorherigen Filter aus 0x100caff8 rufen, wenn er gesetzt ist und
// 0x10022e36 ihn als Code bestätigt, sonst 0. Der Aufruf call [0x100caff8] liest den Zeiger wie im Original erst beim
// Aufruf: mov ecx, va_100caff8 / mov ecx, [ecx] / call ecx (ECX hält im Original an dieser Stelle schon denselben
// Wert aus pop ecx).
// FUNCTION: D3D 0x10022dd2
__declspec(naked) long __stdcall crt_cxx_unhandled_filter_10022dd2(EXCEPTION_POINTERS* /*ep*/) {
    __asm {
        push esi
        mov esi, dword ptr [esp + 0x8]
        mov eax, dword ptr [esi]
        cmp dword ptr [eax], 0xe06d7363
        jnz L_10022df5
        cmp dword ptr [eax + 0x10], 0x3
        jnz L_10022df5
        cmp dword ptr [eax + 0x14], 0x19930520
        jnz L_10022df5
        jmp dword ptr [va_10022d7c]
    L_10022df5:
        mov eax, va_100caff8
        mov eax, dword ptr [eax]
        test eax, eax
        jz L_10022e12
        push eax
        call dword ptr [va_10022e36]
        test eax, eax
        pop ecx
        jz L_10022e12
        push esi
        mov ecx, va_100caff8
        mov ecx, dword ptr [ecx]
        call ecx
        jmp L_10022e14
    L_10022e12:
        xor eax, eax
    L_10022e14:
        pop esi
        ret 0x4
    }
}
D3D_HOOK(0x10022dd2, crt_cxx_unhandled_filter_10022dd2, "56 8b 74 24 08 8b 06");

#pragma warning(pop)
