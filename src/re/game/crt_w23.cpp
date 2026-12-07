// CRT-Rest der Exe aus 0x54e2a4 bis 0x55bca9, 1:1 aus der Disassembly, Beleg ghidra/dump.py <adresse>.
// Funktionen, die Ghidra nicht angelegt hatte (nur per Direktwert erreichbar: Zeigertabellen, Scope-Tabellen,
// Initialisierer-Listen), Welle 23 Paket 0 (#3174). Naked asm Befehl für Befehl, mit cl übersetzt und gegen die Exe
// verglichen; abweichend nur DS-Präfix, Aufrufe über re::orig-Zeiger und Sprunglängen. Der Hook ist ein JMP, der
// Nachbau sieht denselben Stapel, dieselben Register und denselben x87-Stapel.
// Nicht enthalten: 0x54d7bb (1 Byte, direkt dahinter 0x54d7bc), die Filter 0x55334b, 0x5533ff, 0x55364d,
// 0x559386, 0x5593f5, 0x55bc79 (je 4 Byte, direkt dahinter der Handler), 0x551fdd (Tabelle zeigt auf +2),
// 0x55bc7d (0x55bc77 springt auf +3), 0x559970 und 0x5599e0 (Daten, kein Code).
#include "re.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

// C4733 (FS:0 im Inline-asm, __except-Blöcke): Der Block stellt den Rahmen der Elternfunktion wieder her wie das
// Original, kein Handler dieser DLL.
#pragma warning(disable : 4733)

namespace {
auto* const crt_fprem_552ebc = re::orig<void()>(0x552ebc);  // FPREM-Ersatz, x87-Konvention
auto* const __exit = re::orig<void __cdecl(int)>(0x54f178);
auto* const crt_flsall_54ee4b = re::orig<int __cdecl(int)>(0x54ee4b);
auto* const fn_54e710 = re::orig<void __cdecl()>(0x54e710);  // Stapelprobe, Größe in EAX, verschiebt ESP
auto* const crt_global_unwind_554368 = re::orig<void __cdecl(void*)>(0x554368);
auto* const crt_local_unwind_5543aa = re::orig<void __cdecl(void*, int)>(0x5543aa);
auto* const crt_nlg_notify_55443e = re::orig<void __stdcall(int)>(0x55443e);  // Adresse in EAX, sichert ECX
auto* const fn_557f18 = re::orig<void* __cdecl(size_t, size_t)>(0x557f18);    // calloc der Exe-CRT
auto* const crt_amsg_exit_54ec30 = re::orig<void __cdecl(int)>(0x54ec30);
auto* const crt_fclose = re::orig<int __cdecl(void*)>(0x54d5fe);
auto* const fn_54ed2b = re::orig<int __cdecl(void*)>(0x54ed2b);  // free der Exe-CRT
auto* const crt_terminate_55bc3c = re::orig<void __cdecl()>(0x55bc3c);
}  // namespace

// Vorausdeklaration für den Aufruf aus 0x55bb8b.
int __cdecl crt_is_code_ptr_55bc92(void* /*p*/);

// Rest von ST1 durch ST0 (x87-Konvention, Eintrag in der Tabelle 0x5ad790): FXCH, dann FPREM wiederholen, bis C2
// gelöscht ist; bei gesetztem 0x5ca980 (fehlerhafter Pentium-FPREM) statt FPREM die Ersatzroutine 0x552ebc.
// Am Ende FSTP ST1: ein Wert weniger auf dem x87-Stapel. Der JP auf +2 ist die eigene Schleife (im Nachbau Label).
// FUNCTION: STTA 0x54e2a4
__declspec(naked) void crt_fprem_loop_54e2a4() {
    __asm {
        fxch st(1)
    L_54e2a6:
        cmp dword ptr ds:[0x5ca980], 0x1
        jz L_54e2b3
        fprem
        jmp L_54e2b8
    L_54e2b3:
        call dword ptr [crt_fprem_552ebc]
    L_54e2b8:
        fstsw ax
        wait
        sahf
        jp L_54e2a6
        fstp st(1)
        ret
    }
}
RE_HOOK(0x54e2a4, crt_fprem_loop_54e2a4, "d9 c9 83 3d 80 a9 5c 00 01");

// __except-Block des Einsprungpunkts (Scope-Tabelle 0x55ca30 der Exe): ESP aus dem Rahmen zurück, dann _exit mit
// dem Ausnahmecode aus [EBP-0x68]. Kehrt nicht zurück.
// FUNCTION: STTA 0x54ec25
__declspec(naked) void crt_entry_except_54ec25() {
    __asm {
        mov esp, dword ptr [ebp - 0x18]
        push dword ptr [ebp - 0x68]
        call dword ptr [__exit]
    }
}
RE_HOOK(0x54ec25, crt_entry_except_54ec25, "8b 65 e8 ff 75 98");

// Alle Streams leeren: 0x54ee4b mit Modus 1, Rückgabe dessen Ergebnis. Aufrufer 0x555b61.
// FUNCTION: STTA 0x54ee42
__declspec(naked) int __cdecl crt_flushall_54ee42() {
    __asm {
        push 0x1
        call dword ptr [crt_flsall_54ee4b]
        pop ecx
        ret
    }
}
RE_HOOK(0x54ee42, crt_flushall_54ee42, "6a 01 e8 02 00 00 00");

// Schneidet in einer formatierten Zahl die Nullen am Ende der Nachkommastellen ab (vor einem e/E bleibt der
// Exponent stehen), steht danach der Dezimalpunkt (0x5ad9f0) am Ende, auch ihn. Ohne Dezimalpunkt unverändert.
// Als Zeiger in 0x5ada44 abgelegt (0x54d7bc).
// FUNCTION: STTA 0x550cd3
__declspec(naked) void __cdecl crt_cropzeros_550cd3(char* /*s*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        mov dl, byte ptr ds:[0x5ad9f0]
        mov cl, byte ptr [eax]
        test cl, cl
        jz L_550cef
    L_550ce3:
        cmp cl, dl
        jz L_550cef
        mov cl, byte ptr [eax + 0x1]
        inc eax
        test cl, cl
        jnz L_550ce3
    L_550cef:
        mov cl, byte ptr [eax]
        inc eax
        test cl, cl
        jz L_550d20
    L_550cf6:
        mov cl, byte ptr [eax]
        test cl, cl
        jz L_550d09
        cmp cl, 0x65
        jz L_550d09
        cmp cl, 0x45
        jz L_550d09
        inc eax
        jmp L_550cf6
    L_550d09:
        mov ecx, eax
    L_550d0b:
        dec eax
        cmp byte ptr [eax], 0x30
        jz L_550d0b
        cmp byte ptr [eax], dl
        jnz L_550d16
        dec eax
    L_550d16:
        mov dl, byte ptr [ecx]
        inc eax
        inc ecx
        test dl, dl
        mov byte ptr [eax], dl
        jnz L_550d16
    L_550d20:
        ret
    }
}
RE_HOOK(0x550cd3, crt_cropzeros_550cd3, "8b 44 24 04 8a 15 f0 d9 5a 00");

// 1, wenn *x >= 0.0 (Konstante 0x55c590), sonst 0; NaN ergibt 0 (FCOMP setzt C0, JC). Als Zeiger in 0x5ada50.
// FUNCTION: STTA 0x550d21
__declspec(naked) int __cdecl crt_is_nonnegative_550d21(const double* /*x*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        fld qword ptr [eax]
        fcomp qword ptr ds:[0x55c590]
        fnstsw ax
        sahf
        jc L_550d36
        push 0x1
        pop eax
        ret
    L_550d36:
        xor eax, eax
        ret
    }
}
RE_HOOK(0x550d21, crt_is_nonnegative_550d21, "8b 44 24 04 dd 00");

// x87-Konvention (Tabelle 0x5ad790): beide Operanden verwerfen, 0.0 laden.
// FUNCTION: STTA 0x551fa4
__declspec(naked) void crt_fp_drop2_zero_551fa4() {
    __asm {
        fstp st
        fstp st
        fldz
        ret
    }
}
RE_HOOK(0x551fa4, crt_fp_drop2_zero_551fa4, "dd d8 dd d8 d9 ee");

// x87-Konvention (Tabelle 0x5ad790), arbeitet im Rahmen des Aufrufers: ST0 und ST1 über [EBP-0x9e] als 80-Bit-Wert
// prüfen (Bit 0x40 in [EBP-0x97], höchstes Bit unter dem Integer-Bit). Beide gesetzt: [EBP-0x90] = 7, sonst 1;
// dann FADDP. Die Nachbarfunktion 0x551fdd (Einsprung auch auf +2) fehlt, siehe Kopf.
// FUNCTION: STTA 0x552007
__declspec(naked) void crt_fp_nan_add_552007() {
    __asm {
        fstp tbyte ptr [ebp - 0x9e]
        fld tbyte ptr [ebp - 0x9e]
        test byte ptr [ebp - 0x97], 0x40
        jz L_55203c
        fxch st(1)
        fstp tbyte ptr [ebp - 0x9e]
        fld tbyte ptr [ebp - 0x9e]
        test byte ptr [ebp - 0x97], 0x40
        jz L_55203c
        mov byte ptr [ebp - 0x90], 0x7
        jmp L_552043
    L_55203c:
        mov byte ptr [ebp - 0x90], 0x1
    L_552043:
        faddp st(1), st
        ret
    }
}
RE_HOOK(0x552007, crt_fp_nan_add_552007, "db bd 62 ff ff ff");

// x87-Konvention (Tabelle 0x5ad790), Rahmen des Aufrufers: beide Operanden verwerfen, den 80-Bit-Wert 0x5adbd0
// (negatives unbestimmtes NaN) laden, [EBP-0x90] auf mindestens 1 setzen. Ergebnis zusätzlich im Flag (OR CL,CL).
// FUNCTION: STTA 0x552046
__declspec(naked) void crt_fp_drop2_indefinite_552046() {
    __asm {
        fstp st
        fstp st
        fld tbyte ptr ds:[0x5adbd0]
        cmp byte ptr [ebp - 0x90], 0x0
        jg L_552060
        mov byte ptr [ebp - 0x90], 0x1
    L_552060:
        or cl, cl
        ret
    }
}
RE_HOOK(0x552046, crt_fp_drop2_indefinite_552046, "dd d8 dd d8 db 2d d0 db 5a 00");

// __except-Block 1 der LCMapString-Hülle 0x55323b (Scope-Tabelle 0x55cba8): Ausnahme in der ersten Stapelprobe.
// ESP aus [EBP-0x18], Puffer 0, damit Rückgabe 0 über den Epilog (übrige Pfade 1:1). Enthält als eigene Kopie den Rest
// ab 0x553411 (Teil von 0x553403), in den der Block springt; kein Sprung zurück in die Exe. Wird vom Handler 0x554460
// mit dem Rahmen des Nachbaus von 0x55323b aufgerufen, der Rahmen ist identisch zum Original.
// FUNCTION: STTA 0x55334f
__declspec(naked) void crt_lcmapstring_except1_55334f() {
    __asm {
        mov esp, dword ptr [ebp - 0x18]
        xor edi, edi
        mov dword ptr [ebp - 0x24], edi
        or dword ptr [ebp - 0x4], 0xffffffff
        mov ebx, dword ptr [ebp - 0x1c]
        cmp dword ptr [ebp - 0x24], edi
        jz L_5533c9
        push ebx
        push dword ptr [ebp - 0x24]
        push dword ptr [ebp + 0x14]
        push dword ptr [ebp + 0x10]
        push 0x1
        push dword ptr [ebp + 0x20]
        call dword ptr ds:[0x55c15c]
        test eax, eax
        jz L_5533c9
        push edi
        push edi
        push ebx
        push dword ptr [ebp - 0x24]
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        call dword ptr ds:[0x55c0e4]
        mov esi, eax
        mov dword ptr [ebp - 0x28], esi
        cmp esi, edi
        jz L_5533c9
        test byte ptr [ebp + 0xd], 0x4
        jz L_5533dd
        cmp dword ptr [ebp + 0x1c], edi
        jz L_553458
        cmp esi, dword ptr [ebp + 0x1c]
        jg L_5533c9
        push dword ptr [ebp + 0x1c]
        push dword ptr [ebp + 0x18]
        push ebx
        push dword ptr [ebp - 0x24]
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        call dword ptr ds:[0x55c0e4]
        test eax, eax
        jnz L_553458
    L_5533c9:
        xor eax, eax
    L_5533cb:
        lea esp, dword ptr [ebp - 0x38]
        mov ecx, dword ptr [ebp - 0x10]
        mov dword ptr fs:[0x0], ecx
        pop edi
        pop esi
        pop ebx
        leave
        ret
    L_5533dd:
        mov dword ptr [ebp - 0x4], 0x1
        lea eax, dword ptr [esi + esi*1]
        add eax, 0x3
        and al, 0xfc
        call dword ptr [fn_54e710]
        mov dword ptr [ebp - 0x18], esp
        mov ebx, esp
        mov dword ptr [ebp - 0x20], ebx
        or dword ptr [ebp - 0x4], 0xffffffff
        jmp L_553411
    L_553411:
        cmp ebx, edi
        jz L_5533c9
        push esi
        push ebx
        push dword ptr [ebp - 0x1c]
        push dword ptr [ebp - 0x24]
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        call dword ptr ds:[0x55c0e4]
        test eax, eax
        jz L_5533c9
        cmp dword ptr [ebp + 0x1c], edi
        push edi
        push edi
        jnz L_553438
        push edi
        push edi
        jmp L_55343e
    L_553438:
        push dword ptr [ebp + 0x1c]
        push dword ptr [ebp + 0x18]
    L_55343e:
        push esi
        push ebx
        push 0x220
        push dword ptr [ebp + 0x20]
        call dword ptr ds:[0x55c034]
        mov esi, eax
        cmp esi, edi
        jz L_5533c9
    L_553458:
        mov eax, esi
        jmp L_5533cb
    }
}
RE_HOOK(0x55334f, crt_lcmapstring_except1_55334f, "8b 65 e8 33 ff 89 7d dc");

// __except-Block 2 der LCMapString-Hülle 0x55323b: Ausnahme in der zweiten Stapelprobe, Zielpuffer 0, damit
// Rückgabe 0. Der Epilog 0x5533c9 bis 0x5533dc (Teil von 0x55334f) steht als eigene Kopie am Ende.
// FUNCTION: STTA 0x553403
__declspec(naked) void crt_lcmapstring_except2_553403() {
    __asm {
        mov esp, dword ptr [ebp - 0x18]
        xor edi, edi
        xor ebx, ebx
        or dword ptr [ebp - 0x4], 0xffffffff
        mov esi, dword ptr [ebp - 0x28]
        cmp ebx, edi
        jz L_5533c9
        push esi
        push ebx
        push dword ptr [ebp - 0x1c]
        push dword ptr [ebp - 0x24]
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        call dword ptr ds:[0x55c0e4]
        test eax, eax
        jz L_5533c9
        cmp dword ptr [ebp + 0x1c], edi
        push edi
        push edi
        jnz L_553438
        push edi
        push edi
        jmp L_55343e
    L_553438:
        push dword ptr [ebp + 0x1c]
        push dword ptr [ebp + 0x18]
    L_55343e:
        push esi
        push ebx
        push 0x220
        push dword ptr [ebp + 0x20]
        call dword ptr ds:[0x55c034]
        mov esi, eax
        cmp esi, edi
        jz L_5533c9
        mov eax, esi
        jmp L_5533cb
    L_5533c9:
        xor eax, eax
    L_5533cb:
        lea esp, dword ptr [ebp - 0x38]
        mov ecx, dword ptr [ebp - 0x10]
        mov dword ptr fs:[0x0], ecx
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
RE_HOOK(0x553403, crt_lcmapstring_except2_553403, "8b 65 e8 33 ff 33 db");

// __except-Block der GetStringType-Hülle 0x553554 (Scope-Tabelle 0x55cbc0): Ausnahme in der Stapelprobe, Puffer 0,
// Rückgabe 0 über den Epilog der Elternfunktion (SEH-Rahmen aus [EBP-0x10] zurück).
// FUNCTION: STTA 0x553651
__declspec(naked) void crt_getstringtype_except_553651() {
    __asm {
        mov esp, dword ptr [ebp - 0x18]
        xor ebx, ebx
        xor esi, esi
        or dword ptr [ebp - 0x4], 0xffffffff
        cmp esi, ebx
        jz L_553689
        push dword ptr [ebp - 0x20]
        push esi
        push dword ptr [ebp + 0x10]
        push dword ptr [ebp + 0xc]
        push 0x1
        push dword ptr [ebp + 0x18]
        call dword ptr ds:[0x55c15c]
        cmp eax, ebx
        jz L_553689
        push dword ptr [ebp + 0x14]
        push eax
        push esi
        push dword ptr [ebp + 0x8]
        call dword ptr ds:[0x55c0dc]
        jmp L_55368b
    L_553689:
        xor eax, eax
    L_55368b:
        lea esp, dword ptr [ebp - 0x34]
        mov ecx, dword ptr [ebp - 0x10]
        mov dword ptr fs:[0x0], ecx
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
RE_HOOK(0x553651, crt_getstringtype_except_553651, "8b 65 e8 33 db 33 f6");

// SEH-Handler des Rahmens, den das lokale Abwickeln 0x5543aa setzt (PUSH 0x554388 bleibt dort Exe-Adresse): beim
// Abwickeln (Flags 6 im Record) den eigenen Rahmen in *dispatcher eintragen und 3 (ExceptionCollidedUnwind)
// liefern, sonst 1 (weitersuchen).
// FUNCTION: STTA 0x554388
__declspec(naked) int __cdecl crt_unwind_handler_554388(EXCEPTION_RECORD* /*rec*/, void* /*frame*/, CONTEXT* /*ctx*/,
                                                        void** /*dispatcher*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        test dword ptr [ecx + 0x4], 0x6
        mov eax, 0x1
        jz L_5543a9
        mov eax, dword ptr [esp + 0x8]
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [edx], eax
        mov eax, 0x3
    L_5543a9:
        ret
    }
}
RE_HOOK(0x554388, crt_unwind_handler_554388, "8b 4c 24 04 f7 41 04 06 00 00 00");

// SEH-Handler aller CRT-Rahmen mit Scope-Tabelle (Exe-Adresse in den PUSHes der Rahmen, z.B. 0x54eb3a, 0x55323b).
// Ausnahme: Scope-Einträge ab der aktuellen Ebene nach außen durchgehen, Filter mit EBP des Rahmens rufen. Positiv:
// global (0x554368) und lokal (0x5543aa) abwickeln, 0x55443e melden, Ebene setzen, __except-Block anspringen;
// negativ: Rückgabe 0 (Ausführung fortsetzen); 0: nächste Ebene; keine Ebene mehr: 1 (weitersuchen).
// Abwickeln (Flags 6 im Record): lokal bis Ebene -1, Rückgabe 1.
// Nach dem Aufruf von 0x55443e liest der Code ECX: 0x55443e sichert ECX (push/pop), der Aufruf über den Zeiger
// ändert keine Register (flow.py meldet das, erwartet).
// FUNCTION: STTA 0x554460
__declspec(naked) int __cdecl crt_except_handler3_554460(EXCEPTION_RECORD* /*rec*/, void* /*frame*/, CONTEXT* /*ctx*/,
                                                         void* /*dispatcher*/) {
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x8
        push ebx
        push esi
        push edi
        push ebp
        cld
        mov ebx, dword ptr [ebp + 0xc]
        mov eax, dword ptr [ebp + 0x8]
        test dword ptr [eax + 0x4], 0x6
        jnz L_554500
        mov dword ptr [ebp - 0x8], eax
        mov eax, dword ptr [ebp + 0x10]
        mov dword ptr [ebp - 0x4], eax
        lea eax, dword ptr [ebp - 0x8]
        mov dword ptr [ebx - 0x4], eax
        mov esi, dword ptr [ebx + 0xc]
        mov edi, dword ptr [ebx + 0x8]
    L_554493:
        cmp esi, -0x1
        jz L_5544f9
        lea ecx, dword ptr [esi + esi*2]
        cmp dword ptr [edi + ecx*4 + 0x4], 0x0
        jz L_5544e7
        push esi
        push ebp
        lea ebp, dword ptr [ebx + 0x10]
        call dword ptr [edi + ecx*4 + 0x4]
        pop ebp
        pop esi
        mov ebx, dword ptr [ebp + 0xc]
        or eax, eax
        jz L_5544e7
        js L_5544f2
        mov edi, dword ptr [ebx + 0x8]
        push ebx
        call dword ptr [crt_global_unwind_554368]
        add esp, 0x4
        lea ebp, dword ptr [ebx + 0x10]
        push esi
        push ebx
        call dword ptr [crt_local_unwind_5543aa]
        add esp, 0x8
        lea ecx, dword ptr [esi + esi*2]
        push 0x1
        mov eax, dword ptr [edi + ecx*4 + 0x8]
        call dword ptr [crt_nlg_notify_55443e]
        mov eax, dword ptr [edi + ecx*4]
        mov dword ptr [ebx + 0xc], eax
        call dword ptr [edi + ecx*4 + 0x8]
    L_5544e7:
        mov edi, dword ptr [ebx + 0x8]
        lea ecx, dword ptr [esi + esi*2]
        mov esi, dword ptr [edi + ecx*4]
        jmp L_554493
    L_5544f2:
        mov eax, 0x0
        jmp L_554515
    L_5544f9:
        mov eax, 0x1
        jmp L_554515
    L_554500:
        push ebp
        lea ebp, dword ptr [ebx + 0x10]
        push -0x1
        push ebx
        call dword ptr [crt_local_unwind_5543aa]
        add esp, 0x8
        pop ebp
        mov eax, 0x1
    L_554515:
        pop ebp
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
    }
}
RE_HOOK(0x554460, crt_except_handler3_554460, "55 8b ec 83 ec 08");

// Stream-Tabelle anlegen (Initialisierer, Zeiger in 0x560010): Anzahl 0x86af80 auf 0x200 bzw. mindestens 20,
// Tabelle 0x869f74 per calloc 0x557f18 (Fallback 20, sonst Abbruch 0x1a), die ersten 20 Einträge auf die festen
// FILE-Blöcke ab 0x5affb0 (je 0x20 Byte); bei den ersten drei (stdin, stdout, stderr) den Dateiindex auf -1, wenn
// das Handle in der Handle-Tabelle 0x86b1e0 -1 oder 0 ist.
// FUNCTION: STTA 0x555abc
__declspec(naked) void __cdecl crt_initstdio_555abc() {
    __asm {
        mov eax, dword ptr ds:[0x86af80]
        push esi
        push 0x14
        test eax, eax
        pop esi
        jnz L_555ad0
        mov eax, 0x200
        jmp L_555ad6
    L_555ad0:
        cmp eax, esi
        jge L_555adb
        mov eax, esi
    L_555ad6:
        mov dword ptr ds:[0x86af80], eax
    L_555adb:
        push 0x4
        push eax
        call dword ptr [fn_557f18]
        pop ecx
        mov dword ptr ds:[0x869f74], eax
        test eax, eax
        pop ecx
        jnz L_555b0f
        push 0x4
        push esi
        mov dword ptr ds:[0x86af80], esi
        call dword ptr [fn_557f18]
        pop ecx
        mov dword ptr ds:[0x869f74], eax
        test eax, eax
        pop ecx
        jnz L_555b0f
        push 0x1a
        call dword ptr [crt_amsg_exit_54ec30]
        pop ecx
    L_555b0f:
        xor ecx, ecx
        mov eax, 0x5affb0
    L_555b16:
        mov edx, dword ptr ds:[0x869f74]
        mov dword ptr [ecx + edx*1], eax
        add eax, 0x20
        add ecx, 0x4
        cmp eax, 0x5b0230
        jl L_555b16
        xor edx, edx
        mov ecx, 0x5affc0
    L_555b33:
        mov eax, edx
        mov esi, edx
        sar eax, 0x5
        and esi, 0x1f
        mov eax, dword ptr [eax*4 + 0x86b1e0]
        mov eax, dword ptr [eax + esi*8]
        cmp eax, -0x1
        jz L_555b50
        test eax, eax
        jnz L_555b53
    L_555b50:
        or dword ptr [ecx], 0xffffffff
    L_555b53:
        add ecx, 0x20
        inc edx
        cmp ecx, 0x5b0020
        jl L_555b33
        pop esi
        ret
    }
}
RE_HOOK(0x555abc, crt_initstdio_555abc, "a1 80 af 86 00 56");

// Streams am Ende (Zeiger in 0x560020): alle leeren (0x54ee42); wenn 0x5ca9ec gesetzt ist, alle Streams ab Index 3
// schließen und die ab Index 20 freigeben. Der Schließteil 0x557fc9 (nur per JMP von hier erreichbar) steht als
// eigene Kopie im Nachbau; Rückgabe dann die Zahl der geschlossenen Streams.
// FUNCTION: STTA 0x555b61
__declspec(naked) int __cdecl crt_endstdio_555b61() {
    __asm {
        call crt_flushall_54ee42
        cmp byte ptr ds:[0x5ca9ec], 0x0
        jz L_555b74
        jmp L_557fc9
    L_555b74:
        ret
    L_557fc9:
        push esi
        push edi
        push 0x3
        xor edi, edi
        pop esi
        cmp dword ptr ds:[0x86af80], esi
        jle L_55801c
    L_557fd8:
        mov eax, dword ptr ds:[0x869f74]
        mov eax, dword ptr [eax + esi*4]
        test eax, eax
        jz L_558013
        test byte ptr [eax + 0xc], 0x83
        jz L_557ff7
        push eax
        call dword ptr [crt_fclose]
        cmp eax, -0x1
        pop ecx
        jz L_557ff7
        inc edi
    L_557ff7:
        cmp esi, 0x14
        jl L_558013
        mov eax, dword ptr ds:[0x869f74]
        push dword ptr [eax + esi*4]
        call dword ptr [fn_54ed2b]
        mov eax, dword ptr ds:[0x869f74]
        pop ecx
        and dword ptr [eax + esi*4], 0x0
    L_558013:
        inc esi
        cmp esi, dword ptr ds:[0x86af80]
        jl L_557fd8
    L_55801c:
        mov eax, edi
        pop edi
        pop esi
        ret
    }
}
RE_HOOK(0x555b61, crt_endstdio_555b61, "e8 dc 92 ff ff 80 3d ec a9 5c 00 00");

// __except-Block 1 der CompareString-Hülle 0x5591cf (Scope-Tabelle 0x55d038): Ausnahme in der ersten Stapelprobe,
// Puffer 0, damit Rückgabe 0. Der Rest ab 0x559407 (Teil von 0x5593f9) steht als eigene Kopie im Nachbau.
// Die Scan-Treffer auf +2 (0x5593a6) und auf 0x559386+1 (0x5593a9) liegen mitten in PUSH-Befehlen, keine Sprünge.
// FUNCTION: STTA 0x55938a
__declspec(naked) void crt_comparestring_except1_55938a() {
    __asm {
        mov esp, dword ptr [ebp - 0x18]
        xor ebx, ebx
        mov dword ptr [ebp - 0x24], ebx
        or dword ptr [ebp - 0x4], 0xffffffff
        mov esi, dword ptr [ebp + 0x14]
        push 0x1
        pop edi
        cmp dword ptr [ebp - 0x24], ebx
        jz L_559438
        push dword ptr [ebp - 0x1c]
        push dword ptr [ebp - 0x24]
        push esi
        push dword ptr [ebp + 0x10]
        push edi
        push dword ptr [ebp + 0x20]
        mov esi, dword ptr ds:[0x55c15c]
        call esi
        test eax, eax
        jz L_559438
        push ebx
        push ebx
        push dword ptr [ebp + 0x1c]
        push dword ptr [ebp + 0x18]
        push 0x9
        push dword ptr [ebp + 0x20]
        call esi
        mov esi, eax
        mov dword ptr [ebp - 0x20], esi
        cmp esi, ebx
        jz L_559438
        mov dword ptr [ebp - 0x4], edi
        lea eax, dword ptr [esi + esi*1]
        add eax, 0x3
        and al, 0xfc
        call dword ptr [fn_54e710]
        mov dword ptr [ebp - 0x18], esp
        mov edi, esp
        mov dword ptr [ebp - 0x28], edi
        or dword ptr [ebp - 0x4], 0xffffffff
        jmp L_559407
    L_559407:
        cmp edi, ebx
        jz L_559438
        push esi
        push edi
        push dword ptr [ebp + 0x1c]
        push dword ptr [ebp + 0x18]
        push 0x1
        push dword ptr [ebp + 0x20]
        call dword ptr ds:[0x55c15c]
        test eax, eax
        jz L_559438
        push esi
        push edi
        push dword ptr [ebp - 0x1c]
        push dword ptr [ebp - 0x24]
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        call dword ptr ds:[0x55c140]
        jmp L_55943a
    L_559438:
        xor eax, eax
    L_55943a:
        lea esp, dword ptr [ebp - 0x4c]
        mov ecx, dword ptr [ebp - 0x10]
        mov dword ptr fs:[0x0], ecx
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
RE_HOOK(0x55938a, crt_comparestring_except1_55938a, "8b 65 e8 33 db 89 5d dc");

// __except-Block 2 der CompareString-Hülle 0x5591cf: Ausnahme in der zweiten Stapelprobe, Rückgabe 0 über den
// Epilog der Elternfunktion.
// FUNCTION: STTA 0x5593f9
__declspec(naked) void crt_comparestring_except2_5593f9() {
    __asm {
        mov esp, dword ptr [ebp - 0x18]
        xor ebx, ebx
        xor edi, edi
        or dword ptr [ebp - 0x4], 0xffffffff
        mov esi, dword ptr [ebp - 0x20]
        cmp edi, ebx
        jz L_559438
        push esi
        push edi
        push dword ptr [ebp + 0x1c]
        push dword ptr [ebp + 0x18]
        push 0x1
        push dword ptr [ebp + 0x20]
        call dword ptr ds:[0x55c15c]
        test eax, eax
        jz L_559438
        push esi
        push edi
        push dword ptr [ebp - 0x1c]
        push dword ptr [ebp - 0x24]
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        call dword ptr ds:[0x55c140]
        jmp L_55943a
    L_559438:
        xor eax, eax
    L_55943a:
        lea esp, dword ptr [ebp - 0x4c]
        mov ecx, dword ptr [ebp - 0x10]
        mov dword ptr fs:[0x0], ecx
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
RE_HOOK(0x5593f9, crt_comparestring_except2_5593f9, "8b 65 e8 33 db 33 ff");

// Unhandled-Exception-Filter (gesetzt von 0x55bbd1): C++-Ausnahme (0xe06d7363, 3 Parameter, Magic 0x19930520)
// geht an terminate 0x55bc3c. Sonst den vorher gesetzten Filter 0x5cb008 rufen, wenn er gültiger Code ist
// (0x55bc92), sonst 0. RET 4.
// FUNCTION: STTA 0x55bb8b
__declspec(naked) long __stdcall crt_cxx_unhandled_filter_55bb8b(EXCEPTION_POINTERS* /*ep*/) {
    __asm {
        push esi
        mov esi, dword ptr [esp + 0x8]
        mov eax, dword ptr [esi]
        cmp dword ptr [eax], 0xe06d7363
        jnz L_55bbae
        cmp dword ptr [eax + 0x10], 0x3
        jnz L_55bbae
        cmp dword ptr [eax + 0x14], 0x19930520
        jnz L_55bbae
        jmp dword ptr [crt_terminate_55bc3c]
    L_55bbae:
        mov eax, dword ptr ds:[0x5cb008]
        test eax, eax
        jz L_55bbcb
        push eax
        call crt_is_code_ptr_55bc92
        test eax, eax
        pop ecx
        jz L_55bbcb
        push esi
        call dword ptr ds:[0x5cb008]
        jmp L_55bbcd
    L_55bbcb:
        xor eax, eax
    L_55bbcd:
        pop esi
        ret 0x4
    }
}
RE_HOOK(0x55bb8b, crt_cxx_unhandled_filter_55bb8b, "56 8b 74 24 08 8b 06");

// Initialisierer (Zeiger in 0x560014): 0x55bb8b als Unhandled-Exception-Filter setzen, den alten nach 0x5cb008.
// PUSH 0x55bb8b bleibt die Exe-Adresse; der Hook dort leitet auf den Nachbau.
// FUNCTION: STTA 0x55bbd1
__declspec(naked) void __cdecl crt_set_unhandled_filter_55bbd1() {
    __asm {
        push 0x55bb8b
        call dword ptr ds:[0x55c050]
        mov dword ptr ds:[0x5cb008], eax
        ret
    }
}
RE_HOOK(0x55bbd1, crt_set_unhandled_filter_55bbd1, "68 8b bb 55 00 ff 15 50 c0 55 00");

// Abschluss (Zeiger in 0x56002c): den in 0x5cb008 gemerkten Unhandled-Exception-Filter wieder setzen.
// FUNCTION: STTA 0x55bbe2
__declspec(naked) void __cdecl crt_restore_unhandled_filter_55bbe2() {
    __asm {
        push dword ptr ds:[0x5cb008]
        call dword ptr ds:[0x55c050]
        ret
    }
}
RE_HOOK(0x55bbe2, crt_restore_unhandled_filter_55bbe2, "ff 35 08 b0 5c 00");

// 1, wenn IsBadCodePtr(p) 0 liefert (gültiger Code), sonst 0. Aufrufer 0x55bb8b.
// FUNCTION: STTA 0x55bc92
__declspec(naked) int __cdecl crt_is_code_ptr_55bc92(void* /*p*/) {
    __asm {
        push esi
        push 0x1
        pop esi
        push dword ptr [esp + 0x8]
        call dword ptr ds:[0x55c04c]
        test eax, eax
        jz L_55bca6
        xor esi, esi
    L_55bca6:
        mov eax, esi
        pop esi
        ret
    }
}
RE_HOOK(0x55bc92, crt_is_code_ptr_55bc92, "56 6a 01 5e ff 74 24 08");
