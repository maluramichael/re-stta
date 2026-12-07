// Welle 26 (#3170, #3174): toter CRT-Code der Exe, den Ghidra keiner Funktion zugeordnet hatte. Kein Verweis aus
// .text, .data, .rdata oder dem Nachbau (docs/frame.md, Welle 26): x87-Hilfen, die FDIV-/FPREM-Prüfungen für den
// Pentium-Divisionsfehler (Tabellen 0x5adc00, 0x5adc1c, 0x5adc5e), ein SEH-Prolog. naked asm 1:1 aus dem
// Maschinencode (work/w26/emit.py, mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen). Abweichend:
// Aufrufe und Sprünge auf andere Funktionen über re::orig-Zeiger, Ziele mitten in fremden Rümpfen als lokale Kopie
// (X_), Durchfall ans Rumpfende als Sprung, die Sprungtabelle 0x5adc5e als cmp/je-Kette.
#include "re.h"

namespace {
auto* const crt_acos_core_54e1dd = re::orig<void __cdecl()>(0x54e1dd);
auto* const crt_asin_core_54e3ad = re::orig<void __cdecl()>(0x54e3ad);
auto* const crt_two_arg_error_handling_552070 = re::orig<void __cdecl()>(0x552070);
auto* const crt_start_one_arg_error_552087 = re::orig<void __cdecl()>(0x552087);
auto* const __ctrandisp2 = re::orig<void __cdecl()>(0x5522d4);
auto* const crt_fprem_552ebc = re::orig<void __cdecl()>(0x552ebc);
}  // namespace

void crt_acos_stack_54e1d4();
void crt_ctrandisp2_stub_54e290();
void crt_asin_stack_54e3a4();
void crt_fp_mark_drop_551f93();
void crt_fp_mark_drop2_551f9d();
void crt_fp_drop2_one_551fab();
void crt_fp_round_add_const_551fb2();
void crt_fp_chs_if_cl_552063();
void crt_fp_pow2_5520d0();
void crt_fload_edx_552115();
void crt_fp_check_exit_5521a5();
void crt_fp_check_exit2_5521b9();
void crt_fdiv_chk_5524b0();
void crt_fdiv_dispatch_5525c7();
void crt_fdiv_entry_552a66();
void crt_fdiv_entry_552a79();
void crt_fdiv_entry_552a8c();
void crt_fdiv_entry_552ad8();
void crt_fdiv_entry_552b24();
void crt_fdiv_entry_552b58();
void crt_fdiv_entry_552b8c();
void crt_fdiv_entry_552bd8();
void crt_fdiv_entry_552c24();
void crt_fdiv_entry_552c58();
void crt_fdiv_entry_552c8c();
void crt_fdiv_entry_552ca1();
void crt_fprem_chk_552f6e();
void crt_fprem_chk2_553174();
void crt_fprem_call_553229();
void crt_fprem_call2_55322f();
void crt_fpatan_553235();
void crt_fptan_553238();
void crt_in_local_unwind_554412();
void crt_eh_prolog_55bb6c();

// acos mit double auf dem Stapel: laden über 0x552115, weiter im Kern 0x54e1dd.
// FUNCTION: STTA 0x54e1d4
__declspec(naked) void crt_acos_stack_54e1d4() {
    __asm {
        lea edx, [esp+4]
        call crt_fload_edx_552115
        jmp dword ptr [crt_acos_core_54e1dd]  // Durchfall nach 0x54e1dd
    }
}
RE_HOOK(0x54e1d4, crt_acos_stack_54e1d4, "8d 54 24 04 e8 38 3f 00");

// EDX = Tabelle 0x5ad780, weiter in __ctrandisp2 0x5522d4.
// FUNCTION: STTA 0x54e290
__declspec(naked) void crt_ctrandisp2_stub_54e290() {
    __asm {
        mov edx, 0x5ad780
        jmp dword ptr [__ctrandisp2]
    }
}
RE_HOOK(0x54e290, crt_ctrandisp2_stub_54e290, "ba 80 d7 5a 00 e9 3a 40");

// asin mit double auf dem Stapel: laden über 0x552115, weiter im Kern 0x54e3ad.
// FUNCTION: STTA 0x54e3a4
__declspec(naked) void crt_asin_stack_54e3a4() {
    __asm {
        lea edx, [esp+4]
        call crt_fload_edx_552115
        jmp dword ptr [crt_asin_core_54e3ad]  // Durchfall nach 0x54e3ad
    }
}
RE_HOOK(0x54e3a4, crt_asin_stack_54e3a4, "8d 54 24 04 e8 68 3d 00");

// Kennbyte [ebp-0x90] = 1 (Kopie aus 0x552059), ST1 verwerfen.
// FUNCTION: STTA 0x551f93
__declspec(naked) void crt_fp_mark_drop_551f93() {
    __asm {
        call X0_552059
        fxch st(1)
        fstp st(0)
        ret
    X0_552059:  // Kopie ab 0x552059
        mov byte ptr [ebp-0x90], 1
        or cl, cl
        ret
    }
}
RE_HOOK(0x551f93, crt_fp_mark_drop_551f93, "e8 c1 00 00 00 d9 c9 dd");

// wie 0x551f93, zweiter Eingang.
// FUNCTION: STTA 0x551f9d
__declspec(naked) void crt_fp_mark_drop2_551f9d() {
    __asm {
        call X0_552059
        jmp X1_551f9a
    X0_552059:  // Kopie ab 0x552059
        mov byte ptr [ebp-0x90], 1
        or cl, cl
        ret
    X1_551f9a:  // Kopie ab 0x551f9a
        fstp st(0)
        ret
    }
}
RE_HOOK(0x551f9d, crt_fp_mark_drop2_551f9d, "e8 b7 00 00 00 eb f6");

// ST0 und ST1 verwerfen, 1.0 laden.
// FUNCTION: STTA 0x551fab
__declspec(naked) void crt_fp_drop2_one_551fab() {
    __asm {
        fstp st(0)
        fstp st(0)
        fld1
        ret
    }
}
RE_HOOK(0x551fab, crt_fp_drop2_one_551fab, "dd d8 dd d8 d9 e8 c3");

// ST0 über [ebp-0x9e] runden, Kennbyte nach Bit 6, sonst Konstante 0x5adbe4 addieren.
// FUNCTION: STTA 0x551fb2
__declspec(naked) void crt_fp_round_add_const_551fb2() {
    __asm {
        fstp tbyte ptr [ebp-0x9e]
        fld tbyte ptr [ebp-0x9e]
        test byte ptr [ebp-0x97], 0x40
        je L_551fcf
        mov byte ptr [ebp-0x90], 7
        ret
    L_551fcf:
        mov byte ptr [ebp-0x90], 1
        fadd qword ptr ds:[0x005adbe4]
        ret
    }
}
RE_HOOK(0x551fb2, crt_fp_round_add_const_551fb2, "db bd 62 ff ff ff db ad");

// ST0 negieren, wenn CL != 0.
// FUNCTION: STTA 0x552063
__declspec(naked) void crt_fp_chs_if_cl_552063() {
    __asm {
        or cl, cl
        je L_552069
        fchs
    L_552069:
        ret
    }
}
RE_HOOK(0x552063, crt_fp_chs_if_cl_552063, "0a c9 74 02 d9 e0 c3");

// 2 hoch ST0 über frndint, f2xm1 und fscale.
// FUNCTION: STTA 0x5520d0
__declspec(naked) void crt_fp_pow2_5520d0() {
    __asm {
        fld st(0)
        frndint
        fsubr st(1), st
        fxch st(1)
        fchs
        f2xm1
        fld1
        faddp st(1), st
        fscale
        fstp st(1)
        ret
    }
}
RE_HOOK(0x5520d0, crt_fp_pow2_5520d0, "d9 c0 d9 fc dc e1 d9 c9");

// double an [EDX] nach ST0, Inf/NaN als 80-Bit-Wert mit gleicher Mantisse.
// FUNCTION: STTA 0x552115
__declspec(naked) void crt_fload_edx_552115() {
    __asm {
        mov eax, dword ptr [edx+4]
        and eax, 0x7ff00000
        cmp eax, 0x7ff00000
        je L_552127
        fld qword ptr [edx]
        ret
    L_552127:
        mov eax, dword ptr [edx+4]
        sub esp, 0x0a
        or eax, 0x7fff0000
        mov dword ptr [esp+6], eax
        mov eax, dword ptr [edx+4]
        mov ecx, dword ptr [edx]
        shld eax, ecx, 0x0b
        shl ecx, 0x0b
        mov dword ptr [esp+4], eax
        mov dword ptr [esp], ecx
        fld tbyte ptr [esp]
        add esp, 0x0a
        test eax, 0
        mov eax, dword ptr [edx+4]
        ret
    }
}
RE_HOOK(0x552115, crt_fload_edx_552115, "8b 42 04 25 00 00 f0 7f");

// Ergebnis in ST0 prüfen (Überlauf), Fehlerbehandlung 0x552087/0x552070, Steuerwort zurück.
// FUNCTION: STTA 0x5521a5
__declspec(naked) void crt_fp_check_exit_5521a5() {
    __asm {
        sub esp, 8
        fst qword ptr [esp]
        mov eax, dword ptr [esp+4]
        add esp, 8
        and eax, 0x7ff00000
        jmp X0_5521cd
    X0_5521cd:  // Kopie ab 0x5521cd
        cmp eax, 0x7ff00000
        je X0_552233
        mov ax, word ptr [esp]
        cmp ax, 0x27f
        je X0_552208
        and ax, 0x20
        jne X0_552205
        wait
        fnstsw ax
        and ax, 0x20
        je X0_552205
        mov eax, 8
    X0_5521f2:
        cmp edx, 0x1d
        je X0_5521fe
        call dword ptr [crt_start_one_arg_error_552087]
        pop edx
        ret
    X0_5521fe:
        call dword ptr [crt_two_arg_error_handling_552070]
        pop edx
        ret
    X0_552205:
        fldcw word ptr [esp]
    X0_552208:
        pop edx
        ret
    X0_552233:
        fld qword ptr ds:[0x0055cb44]
        fxch st(1)
        fscale
        fstp st(1)
        fld st(0)
        fabs
        fcomp qword ptr ds:[0x0055cb34]
        wait
        fnstsw ax
        sahf
        mov eax, 3
        jbe X0_5521f2
        fmul qword ptr ds:[0x0055cb54]
        jmp X0_5521f2
    }
}
RE_HOOK(0x5521a5, crt_fp_check_exit_5521a5, "83 ec 08 dd 14 24 8b 44");

// wie 0x5521a5, zusätzlich Unterlauf.
// FUNCTION: STTA 0x5521b9
__declspec(naked) void crt_fp_check_exit2_5521b9() {
    __asm {
        sub esp, 8
        fst qword ptr [esp]
        mov eax, dword ptr [esp+4]
        add esp, 8
        and eax, 0x7ff00000
        je L_55220a
        cmp eax, 0x7ff00000
        je L_552233
        mov ax, word ptr [esp]
        cmp ax, 0x27f
        je L_552208
        and ax, 0x20
        jne L_552205
        wait
        fnstsw ax
        and ax, 0x20
        je L_552205
        mov eax, 8
    L_5521f2:
        cmp edx, 0x1d
        je L_5521fe
        call dword ptr [crt_start_one_arg_error_552087]
        pop edx
        ret
    L_5521fe:
        call dword ptr [crt_two_arg_error_handling_552070]
        pop edx
        ret
    L_552205:
        fldcw word ptr [esp]
    L_552208:
        pop edx
        ret
    L_55220a:
        fld qword ptr ds:[0x0055cb4c]
        fxch st(1)
        fscale
        fstp st(1)
        fld st(0)
        fabs
        fcomp qword ptr ds:[0x0055cb3c]
        wait
        fnstsw ax
        sahf
        mov eax, 4
        jae L_5521f2
        fmul qword ptr ds:[0x0055cb5c]
        jmp L_5521f2
    L_552233:
        fld qword ptr ds:[0x0055cb44]
        fxch st(1)
        fscale
        fstp st(1)
        fld st(0)
        fabs
        fcomp qword ptr ds:[0x0055cb34]
        wait
        fnstsw ax
        sahf
        mov eax, 3
        jbe L_5521f2
        fmul qword ptr ds:[0x0055cb54]
        jmp L_5521f2
    }
}
RE_HOOK(0x5521b9, crt_fp_check_exit2_5521b9, "83 ec 08 dd 14 24 8b 44");

// Division ST1/ST0 mit Prüfung der Divisor-Mantisse (FDIV-Fehler), Tabelle 0x5adc00.
// FUNCTION: STTA 0x5524b0
__declspec(naked) void crt_fdiv_chk_5524b0() {
    __asm {
        fld tbyte ptr [esp+0x10]
        fld tbyte ptr [esp+4]
    L_5524b8:
        mov eax, dword ptr [esp+8]
        add eax, eax
        jae L_55254a
        xor eax, 0x0e000000
        test eax, 0x0e000000
        je L_5524d3
        fdivp st(1), st
        ret
    L_5524d3:
        shr eax, 0x1c
        cmp byte ptr [eax+0x005adc00], 0
        jne L_5524e2
        fdivp st(1), st
        ret
    L_5524e2:
        mov eax, dword ptr [esp+0x0c]
        and eax, 0x7fff
        je L_552554
        cmp eax, 0x7fff
        je L_552554
        fnstcw word ptr [esp+0x1c]
        mov eax, dword ptr [esp+0x1c]
        or eax, 0x33f
        and eax, 0x0f3ff
        mov dword ptr [esp+0x20], eax
        fldcw word ptr [esp+0x20]
        mov eax, dword ptr [esp+0x18]
        and eax, 0x7fff
        cmp eax, 1
        je L_552533
        fmul dword ptr ds:[0x005adc10]
        fxch st(1)
        fmul dword ptr ds:[0x005adc10]
        fxch st(1)
        fldcw word ptr [esp+0x1c]
        fdivp st(1), st
        ret
    L_552533:
        fmul dword ptr ds:[0x005adc14]
        fxch st(1)
        fmul dword ptr ds:[0x005adc14]
        fxch st(1)
        fldcw word ptr [esp+0x1c]
        fdivp st(1), st
        ret
    L_55254a:
        mov eax, dword ptr [esp+4]
        or eax, dword ptr [esp+8]
        jne L_552557
    L_552554:
        fdivp st(1), st
        ret
    L_552557:
        mov eax, dword ptr [esp+0x0c]
        and eax, 0x7fff
        jne L_552554
        fnstcw word ptr [esp+0x1c]
        mov eax, dword ptr [esp+0x1c]
        or eax, 0x33f
        and eax, 0x0f3ff
        mov dword ptr [esp+0x20], eax
        fldcw word ptr [esp+0x20]
        mov eax, dword ptr [esp+0x18]
        and eax, 0x7fff
        je L_552598
        cmp eax, 0x7fff
        je L_5525c0
        mov eax, dword ptr [esp+0x14]
        add eax, eax
        jae L_5525c0
        jmp L_5525a0
    L_552598:
        mov eax, dword ptr [esp+0x14]
        add eax, eax
        jb L_5525c0
    L_5525a0:
        fxch st(1)
        fstp st(0)
        fld st(0)
        fmul dword ptr ds:[0x005adc18]
        fstp tbyte ptr [esp+4]
        fld tbyte ptr [esp+0x10]
        fxch st(1)
        wait
        fldcw word ptr [esp+0x1c]
        jmp L_5524b8
    L_5525c0:
        fldcw word ptr [esp+0x1c]
        fdivp st(1), st
        ret
    }
}
RE_HOOK(0x5524b0, crt_fdiv_chk_5524b0, "db 6c 24 10 db 6c 24 04");

// Verteiler der FDIV-Prüfung nach EAX & 0x3f (Tabelle 0x5adc5e als cmp/je-Kette).
// FUNCTION: STTA 0x5525c7
__declspec(naked) void crt_fdiv_dispatch_5525c7() {
    __asm {
        sub esp, 0x2c
        and eax, 0x3f
        cmp eax, 0
        je L_5525d4
        cmp eax, 1
        je L_5525da
        cmp eax, 2
        je L_5525df
        cmp eax, 3
        je L_5525e5
        cmp eax, 4
        je L_5525ea
        cmp eax, 5
        je L_5525f0
        cmp eax, 6
        je L_5525f6
        cmp eax, 7
        je L_5525fc
        cmp eax, 8
        je L_552602
        cmp eax, 9
        je L_55261e
        cmp eax, 10
        je L_552623
        cmp eax, 11
        je L_552639
        cmp eax, 12
        je L_55263e
        cmp eax, 13
        je L_55265a
        cmp eax, 14
        je L_55266a
        cmp eax, 15
        je L_55267e
        cmp eax, 16
        je L_55268e
        cmp eax, 17
        je L_5526ae
        cmp eax, 18
        je L_5526b3
        cmp eax, 19
        je L_5526cd
        cmp eax, 20
        je L_5526d2
        cmp eax, 21
        je L_5526f2
        cmp eax, 22
        je L_552706
        cmp eax, 23
        je L_55271e
        cmp eax, 24
        je L_552732
        cmp eax, 25
        je L_552752
        cmp eax, 26
        je L_552757
        cmp eax, 27
        je L_552771
        cmp eax, 28
        je L_552776
        cmp eax, 29
        je L_552796
        cmp eax, 30
        je L_5527aa
        cmp eax, 31
        je L_5527c2
        cmp eax, 32
        je L_5527d6
        cmp eax, 33
        je L_5527f6
        cmp eax, 34
        je L_5527fb
        cmp eax, 35
        je L_552815
        cmp eax, 36
        je L_55281a
        cmp eax, 37
        je L_55283a
        cmp eax, 38
        je L_55284e
        cmp eax, 39
        je L_552866
        cmp eax, 40
        je L_55287a
        cmp eax, 41
        je L_55289a
        cmp eax, 42
        je L_55289f
        cmp eax, 43
        je L_5528b9
        cmp eax, 44
        je L_5528be
        cmp eax, 45
        je L_5528de
        cmp eax, 46
        je L_5528f2
        cmp eax, 47
        je L_55290a
        cmp eax, 48
        je L_55291e
        cmp eax, 49
        je L_55293e
        cmp eax, 50
        je L_552943
        cmp eax, 51
        je L_55295d
        cmp eax, 52
        je L_552962
        cmp eax, 53
        je L_552982
        cmp eax, 54
        je L_552996
        cmp eax, 55
        je L_5529ae
        cmp eax, 56
        je L_5529c2
        cmp eax, 57
        je L_5529e2
        cmp eax, 58
        je L_5529e7
        cmp eax, 59
        je L_552a01
        cmp eax, 60
        je L_552a06
        cmp eax, 61
        je L_552a26
        cmp eax, 62
        je L_552a3a
        cmp eax, 63
        je L_552a52
        int 3  // Sprungtabelle 0x5adc5e (64 Einträge), EAX vorher mit 0x3f maskiert
    L_5525d4:
        _emit 0xd8  // fdiv st, st(0)
        _emit 0xf0
        add esp, 0x2c
        ret
    L_5525da:
        add esp, 0x2c
        int 6
    L_5525df:
        _emit 0xd8  // fdivr st, st(0)
        _emit 0xf8
        add esp, 0x2c
        ret
    L_5525e5:
        add esp, 0x2c
        int 6
    L_5525ea:
        _emit 0xd8  // fdiv st, st(0)
        _emit 0xf0
        add esp, 0x2c
        ret
    L_5525f0:
        fdivp st(0), st
        add esp, 0x2c
        ret
    L_5525f6:
        _emit 0xd8  // fdivr st, st(0)
        _emit 0xf8
        add esp, 0x2c
        ret
    L_5525fc:
        fdivrp st(0), st
        add esp, 0x2c
        ret
    L_552602:
        fstp tbyte ptr [esp+0x0c]
        fld st(0)
        fstp tbyte ptr [esp]
        fstp tbyte ptr [esp+0x20]
        call crt_fdiv_chk_5524b0
        fld tbyte ptr [esp+0x20]
        fxch st(1)
        add esp, 0x2c
        ret
    L_55261e:
        add esp, 0x2c
        int 6
    L_552623:
        fstp tbyte ptr [esp]
        fstp tbyte ptr [esp+0x0c]
        call crt_fdiv_chk_5524b0
        fld tbyte ptr [esp+0x0c]
        fxch st(1)
        add esp, 0x2c
        ret
    L_552639:
        add esp, 0x2c
        int 6
    L_55263e:
        fxch st(1)
        fstp tbyte ptr [esp+0x0c]
        fld st(0)
        fstp tbyte ptr [esp]
        fstp tbyte ptr [esp+0x20]
        call crt_fdiv_chk_5524b0
        fld tbyte ptr [esp+0x20]
        add esp, 0x2c
        ret
    L_55265a:
        fstp tbyte ptr [esp]
        fstp tbyte ptr [esp+0x0c]
        call crt_fdiv_chk_5524b0
        add esp, 0x2c
        ret
    L_55266a:
        fstp tbyte ptr [esp+0x0c]
        fstp tbyte ptr [esp]
        call crt_fdiv_chk_5524b0
        fld tbyte ptr [esp+0x0c]
        add esp, 0x2c
        ret
    L_55267e:
        fstp tbyte ptr [esp+0x0c]
        fstp tbyte ptr [esp]
        call crt_fdiv_chk_5524b0
        add esp, 0x2c
        ret
    L_55268e:
        fstp tbyte ptr [esp+0x0c]
        fxch st(1)
        fld st(0)
        fstp tbyte ptr [esp]
        fstp tbyte ptr [esp+0x20]
        call crt_fdiv_chk_5524b0
        fxch st(1)
        fld tbyte ptr [esp+0x20]
        fxch st(2)
        add esp, 0x2c
        ret
    L_5526ae:
        add esp, 0x2c
        int 6
    L_5526b3:
        fstp tbyte ptr [esp]
        fxch st(1)
        fstp tbyte ptr [esp+0x0c]
        call crt_fdiv_chk_5524b0
        fxch st(1)
        fld tbyte ptr [esp+0x0c]
        fxch st(2)
        add esp, 0x2c
        ret
    L_5526cd:
        add esp, 0x2c
        int 6
    L_5526d2:
        fxch st(2)
        fstp tbyte ptr [esp+0x0c]
        fxch st(1)
        fld st(0)
        fstp tbyte ptr [esp]
        fstp tbyte ptr [esp+0x20]
        call crt_fdiv_chk_5524b0
        fxch st(1)
        fld tbyte ptr [esp+0x20]
        add esp, 0x2c
        ret
    L_5526f2:
        fstp tbyte ptr [esp]
        fxch st(1)
        fstp tbyte ptr [esp+0x0c]
        call crt_fdiv_chk_5524b0
        fxch st(1)
        add esp, 0x2c
        ret
    L_552706:
        fstp tbyte ptr [esp+0x0c]
        fxch st(1)
        fstp tbyte ptr [esp]
        call crt_fdiv_chk_5524b0
        fxch st(1)
        fld tbyte ptr [esp+0x0c]
        add esp, 0x2c
        ret
    L_55271e:
        fstp tbyte ptr [esp+0x0c]
        fxch st(1)
        fstp tbyte ptr [esp]
        call crt_fdiv_chk_5524b0
        fxch st(1)
        add esp, 0x2c
        ret
    L_552732:
        fstp tbyte ptr [esp+0x0c]
        fxch st(2)
        fld st(0)
        fstp tbyte ptr [esp]
        fstp tbyte ptr [esp+0x20]
        call crt_fdiv_chk_5524b0
        fxch st(2)
        fld tbyte ptr [esp+0x20]
        fxch st(3)
        add esp, 0x2c
        ret
    L_552752:
        add esp, 0x2c
        int 6
    L_552757:
        fstp tbyte ptr [esp]
        fxch st(2)
        fstp tbyte ptr [esp+0x0c]
        call crt_fdiv_chk_5524b0
        fxch st(2)
        fld tbyte ptr [esp+0x0c]
        fxch st(3)
        add esp, 0x2c
        ret
    L_552771:
        add esp, 0x2c
        int 6
    L_552776:
        fxch st(3)
        fstp tbyte ptr [esp+0x0c]
        fxch st(2)
        fld st(0)
        fstp tbyte ptr [esp]
        fstp tbyte ptr [esp+0x20]
        call crt_fdiv_chk_5524b0
        fxch st(2)
        fld tbyte ptr [esp+0x20]
        add esp, 0x2c
        ret
    L_552796:
        fstp tbyte ptr [esp]
        fxch st(2)
        fstp tbyte ptr [esp+0x0c]
        call crt_fdiv_chk_5524b0
        fxch st(2)
        add esp, 0x2c
        ret
    L_5527aa:
        fstp tbyte ptr [esp+0x0c]
        fxch st(2)
        fstp tbyte ptr [esp]
        call crt_fdiv_chk_5524b0
        fxch st(2)
        fld tbyte ptr [esp+0x0c]
        add esp, 0x2c
        ret
    L_5527c2:
        fstp tbyte ptr [esp+0x0c]
        fxch st(2)
        fstp tbyte ptr [esp]
        call crt_fdiv_chk_5524b0
        fxch st(2)
        add esp, 0x2c
        ret
    L_5527d6:
        fstp tbyte ptr [esp+0x0c]
        fxch st(3)
        fld st(0)
        fstp tbyte ptr [esp]
        fstp tbyte ptr [esp+0x20]
        call crt_fdiv_chk_5524b0
        fxch st(3)
        fld tbyte ptr [esp+0x20]
        fxch st(4)
        add esp, 0x2c
        ret
    L_5527f6:
        add esp, 0x2c
        int 6
    L_5527fb:
        fstp tbyte ptr [esp]
        fxch st(3)
        fstp tbyte ptr [esp+0x0c]
        call crt_fdiv_chk_5524b0
        fxch st(3)
        fld tbyte ptr [esp+0x0c]
        fxch st(4)
        add esp, 0x2c
        ret
    L_552815:
        add esp, 0x2c
        int 6
    L_55281a:
        fxch st(4)
        fstp tbyte ptr [esp+0x0c]
        fxch st(3)
        fld st(0)
        fstp tbyte ptr [esp]
        fstp tbyte ptr [esp+0x20]
        call crt_fdiv_chk_5524b0
        fxch st(3)
        fld tbyte ptr [esp+0x20]
        add esp, 0x2c
        ret
    L_55283a:
        fstp tbyte ptr [esp]
        fxch st(3)
        fstp tbyte ptr [esp+0x0c]
        call crt_fdiv_chk_5524b0
        fxch st(3)
        add esp, 0x2c
        ret
    L_55284e:
        fstp tbyte ptr [esp+0x0c]
        fxch st(3)
        fstp tbyte ptr [esp]
        call crt_fdiv_chk_5524b0
        fxch st(3)
        fld tbyte ptr [esp+0x0c]
        add esp, 0x2c
        ret
    L_552866:
        fstp tbyte ptr [esp+0x0c]
        fxch st(3)
        fstp tbyte ptr [esp]
        call crt_fdiv_chk_5524b0
        fxch st(3)
        add esp, 0x2c
        ret
    L_55287a:
        fstp tbyte ptr [esp+0x0c]
        fxch st(4)
        fld st(0)
        fstp tbyte ptr [esp]
        fstp tbyte ptr [esp+0x20]
        call crt_fdiv_chk_5524b0
        fxch st(4)
        fld tbyte ptr [esp+0x20]
        fxch st(5)
        add esp, 0x2c
        ret
    L_55289a:
        add esp, 0x2c
        int 6
    L_55289f:
        fstp tbyte ptr [esp]
        fxch st(4)
        fstp tbyte ptr [esp+0x0c]
        call crt_fdiv_chk_5524b0
        fxch st(4)
        fld tbyte ptr [esp+0x0c]
        fxch st(5)
        add esp, 0x2c
        ret
    L_5528b9:
        add esp, 0x2c
        int 6
    L_5528be:
        fxch st(5)
        fstp tbyte ptr [esp+0x0c]
        fxch st(4)
        fld st(0)
        fstp tbyte ptr [esp]
        fstp tbyte ptr [esp+0x20]
        call crt_fdiv_chk_5524b0
        fxch st(4)
        fld tbyte ptr [esp+0x20]
        add esp, 0x2c
        ret
    L_5528de:
        fstp tbyte ptr [esp]
        fxch st(4)
        fstp tbyte ptr [esp+0x0c]
        call crt_fdiv_chk_5524b0
        fxch st(4)
        add esp, 0x2c
        ret
    L_5528f2:
        fstp tbyte ptr [esp+0x0c]
        fxch st(4)
        fstp tbyte ptr [esp]
        call crt_fdiv_chk_5524b0
        fxch st(4)
        fld tbyte ptr [esp+0x0c]
        add esp, 0x2c
        ret
    L_55290a:
        fstp tbyte ptr [esp+0x0c]
        fxch st(4)
        fstp tbyte ptr [esp]
        call crt_fdiv_chk_5524b0
        fxch st(4)
        add esp, 0x2c
        ret
    L_55291e:
        fstp tbyte ptr [esp+0x0c]
        fxch st(5)
        fld st(0)
        fstp tbyte ptr [esp]
        fstp tbyte ptr [esp+0x20]
        call crt_fdiv_chk_5524b0
        fxch st(5)
        fld tbyte ptr [esp+0x20]
        fxch st(6)
        add esp, 0x2c
        ret
    L_55293e:
        add esp, 0x2c
        int 6
    L_552943:
        fstp tbyte ptr [esp]
        fxch st(5)
        fstp tbyte ptr [esp+0x0c]
        call crt_fdiv_chk_5524b0
        fxch st(5)
        fld tbyte ptr [esp+0x0c]
        fxch st(6)
        add esp, 0x2c
        ret
    L_55295d:
        add esp, 0x2c
        int 6
    L_552962:
        fxch st(6)
        fstp tbyte ptr [esp+0x0c]
        fxch st(5)
        fld st(0)
        fstp tbyte ptr [esp]
        fstp tbyte ptr [esp+0x20]
        call crt_fdiv_chk_5524b0
        fxch st(5)
        fld tbyte ptr [esp+0x20]
        add esp, 0x2c
        ret
    L_552982:
        fstp tbyte ptr [esp]
        fxch st(5)
        fstp tbyte ptr [esp+0x0c]
        call crt_fdiv_chk_5524b0
        fxch st(5)
        add esp, 0x2c
        ret
    L_552996:
        fstp tbyte ptr [esp+0x0c]
        fxch st(5)
        fstp tbyte ptr [esp]
        call crt_fdiv_chk_5524b0
        fxch st(5)
        fld tbyte ptr [esp+0x0c]
        add esp, 0x2c
        ret
    L_5529ae:
        fstp tbyte ptr [esp+0x0c]
        fxch st(5)
        fstp tbyte ptr [esp]
        call crt_fdiv_chk_5524b0
        fxch st(5)
        add esp, 0x2c
        ret
    L_5529c2:
        fstp tbyte ptr [esp+0x0c]
        fxch st(6)
        fld st(0)
        fstp tbyte ptr [esp]
        fstp tbyte ptr [esp+0x20]
        call crt_fdiv_chk_5524b0
        fxch st(6)
        fld tbyte ptr [esp+0x20]
        fxch st(7)
        add esp, 0x2c
        ret
    L_5529e2:
        add esp, 0x2c
        int 6
    L_5529e7:
        fstp tbyte ptr [esp]
        fxch st(6)
        fstp tbyte ptr [esp+0x0c]
        call crt_fdiv_chk_5524b0
        fxch st(6)
        fld tbyte ptr [esp+0x0c]
        fxch st(7)
        add esp, 0x2c
        ret
    L_552a01:
        add esp, 0x2c
        int 6
    L_552a06:
        fxch st(7)
        fstp tbyte ptr [esp+0x0c]
        fxch st(6)
        fld st(0)
        fstp tbyte ptr [esp]
        fstp tbyte ptr [esp+0x20]
        call crt_fdiv_chk_5524b0
        fxch st(6)
        fld tbyte ptr [esp+0x20]
        add esp, 0x2c
        ret
    L_552a26:
        fstp tbyte ptr [esp]
        fxch st(6)
        fstp tbyte ptr [esp+0x0c]
        call crt_fdiv_chk_5524b0
        fxch st(6)
        add esp, 0x2c
        ret
    L_552a3a:
        fstp tbyte ptr [esp+0x0c]
        fxch st(6)
        fstp tbyte ptr [esp]
        call crt_fdiv_chk_5524b0
        fxch st(6)
        fld tbyte ptr [esp+0x0c]
        add esp, 0x2c
        ret
    L_552a52:
        fstp tbyte ptr [esp+0x0c]
        fxch st(6)
        fstp tbyte ptr [esp]
        call crt_fdiv_chk_5524b0
        fxch st(6)
        add esp, 0x2c
        ret
    }
}
RE_HOOK(0x5525c7, crt_fdiv_dispatch_5525c7, "83 ec 2c 83 e0 3f ff 24");

// Eingang der FDIV-Prüfung (Operand je nach Eingang), ruft 0x5524b0.
// FUNCTION: STTA 0x552a66
__declspec(naked) void crt_fdiv_entry_552a66() {
    __asm {
        sub esp, 0x2c
        fstp tbyte ptr [esp]
        fstp tbyte ptr [esp+0x0c]
        call crt_fdiv_chk_5524b0
        add esp, 0x2c
        ret
    }
}
RE_HOOK(0x552a66, crt_fdiv_entry_552a66, "83 ec 2c db 3c 24 db 7c");

// Eingang der FDIV-Prüfung (Operand je nach Eingang), ruft 0x5524b0.
// FUNCTION: STTA 0x552a79
__declspec(naked) void crt_fdiv_entry_552a79() {
    __asm {
        sub esp, 0x2c
        fstp tbyte ptr [esp+0x0c]
        fstp tbyte ptr [esp]
        call crt_fdiv_chk_5524b0
        add esp, 0x2c
        ret
    }
}
RE_HOOK(0x552a79, crt_fdiv_entry_552a79, "83 ec 2c db 7c 24 0c db");

// Eingang der FDIV-Prüfung (Operand je nach Eingang), ruft 0x5524b0.
// FUNCTION: STTA 0x552a8c
__declspec(naked) void crt_fdiv_entry_552a8c() {
    __asm {
        push eax
        mov eax, dword ptr [esp+8]
        and eax, 0x7f800000
        cmp eax, 0x7f800000
        je L_552ad0
        fnstsw ax
        and eax, 0x3800
        je L_552ab3
        fld dword ptr [esp+8]
        call crt_fdiv_entry_552a66
        pop eax
        ret 4
    L_552ab3:
        fxch st(1)
        sub esp, 0x0c
        fstp tbyte ptr [esp]
        fld dword ptr [esp+0x14]
        call crt_fdiv_entry_552a66
        fld tbyte ptr [esp]
        fxch st(1)
        add esp, 0x0c
        pop eax
        ret 4
    L_552ad0:
        fdiv dword ptr [esp+8]
        pop eax
        ret 4
    }
}
RE_HOOK(0x552a8c, crt_fdiv_entry_552a8c, "50 8b 44 24 08 25 00 00");

// Eingang der FDIV-Prüfung (Operand je nach Eingang), ruft 0x5524b0.
// FUNCTION: STTA 0x552ad8
__declspec(naked) void crt_fdiv_entry_552ad8() {
    __asm {
        push eax
        mov eax, dword ptr [esp+0x0c]
        and eax, 0x7ff00000
        cmp eax, 0x7ff00000
        je L_552b1c
        fnstsw ax
        and eax, 0x3800
        je L_552aff
        fld qword ptr [esp+8]
        call crt_fdiv_entry_552a66
        pop eax
        ret 8
    L_552aff:
        fxch st(1)
        sub esp, 0x0c
        fstp tbyte ptr [esp]
        fld qword ptr [esp+0x14]
        call crt_fdiv_entry_552a66
        fld tbyte ptr [esp]
        fxch st(1)
        add esp, 0x0c
        pop eax
        ret 8
    L_552b1c:
        fdiv qword ptr [esp+8]
        pop eax
        ret 8
    }
}
RE_HOOK(0x552ad8, crt_fdiv_entry_552ad8, "50 8b 44 24 0c 25 00 00");

// Eingang der FDIV-Prüfung (Operand je nach Eingang), ruft 0x5524b0.
// FUNCTION: STTA 0x552b24
__declspec(naked) void crt_fdiv_entry_552b24() {
    __asm {
        push eax
        fnstsw ax
        and eax, 0x3800
        je L_552b3b
        fild word ptr [esp+8]
        call crt_fdiv_entry_552a66
        pop eax
        ret 4
    L_552b3b:
        fxch st(1)
        sub esp, 0x0c
        fstp tbyte ptr [esp]
        fild word ptr [esp+0x14]
        call crt_fdiv_entry_552a66
        fld tbyte ptr [esp]
        fxch st(1)
        add esp, 0x0c
        pop eax
        ret 4
    }
}
RE_HOOK(0x552b24, crt_fdiv_entry_552b24, "50 df e0 25 00 38 00 00");

// Eingang der FDIV-Prüfung (Operand je nach Eingang), ruft 0x5524b0.
// FUNCTION: STTA 0x552b58
__declspec(naked) void crt_fdiv_entry_552b58() {
    __asm {
        push eax
        fnstsw ax
        and eax, 0x3800
        je L_552b6f
        fild dword ptr [esp+8]
        call crt_fdiv_entry_552a66
        pop eax
        ret 4
    L_552b6f:
        fxch st(1)
        sub esp, 0x0c
        fstp tbyte ptr [esp]
        fild dword ptr [esp+0x14]
        call crt_fdiv_entry_552a66
        fld tbyte ptr [esp]
        fxch st(1)
        add esp, 0x0c
        pop eax
        ret 4
    }
}
RE_HOOK(0x552b58, crt_fdiv_entry_552b58, "50 df e0 25 00 38 00 00");

// Eingang der FDIV-Prüfung (Operand je nach Eingang), ruft 0x5524b0.
// FUNCTION: STTA 0x552b8c
__declspec(naked) void crt_fdiv_entry_552b8c() {
    __asm {
        push eax
        mov eax, dword ptr [esp+8]
        and eax, 0x7f800000
        cmp eax, 0x7f800000
        je L_552bd0
        fnstsw ax
        and eax, 0x3800
        je L_552bb3
        fld dword ptr [esp+8]
        call crt_fdiv_entry_552a79
        pop eax
        ret 4
    L_552bb3:
        fxch st(1)
        sub esp, 0x0c
        fstp tbyte ptr [esp]
        fld dword ptr [esp+0x14]
        call crt_fdiv_entry_552a79
        fld tbyte ptr [esp]
        fxch st(1)
        add esp, 0x0c
        pop eax
        ret 4
    L_552bd0:
        fdivr dword ptr [esp+8]
        pop eax
        ret 4
    }
}
RE_HOOK(0x552b8c, crt_fdiv_entry_552b8c, "50 8b 44 24 08 25 00 00");

// Eingang der FDIV-Prüfung (Operand je nach Eingang), ruft 0x5524b0.
// FUNCTION: STTA 0x552bd8
__declspec(naked) void crt_fdiv_entry_552bd8() {
    __asm {
        push eax
        mov eax, dword ptr [esp+0x0c]
        and eax, 0x7ff00000
        cmp eax, 0x7ff00000
        je L_552c1c
        fnstsw ax
        and eax, 0x3800
        je L_552bff
        fld qword ptr [esp+8]
        call crt_fdiv_entry_552a79
        pop eax
        ret 8
    L_552bff:
        fxch st(1)
        sub esp, 0x0c
        fstp tbyte ptr [esp]
        fld qword ptr [esp+0x14]
        call crt_fdiv_entry_552a79
        fld tbyte ptr [esp]
        fxch st(1)
        add esp, 0x0c
        pop eax
        ret 8
    L_552c1c:
        fdivr qword ptr [esp+8]
        pop eax
        ret 8
    }
}
RE_HOOK(0x552bd8, crt_fdiv_entry_552bd8, "50 8b 44 24 0c 25 00 00");

// Eingang der FDIV-Prüfung (Operand je nach Eingang), ruft 0x5524b0.
// FUNCTION: STTA 0x552c24
__declspec(naked) void crt_fdiv_entry_552c24() {
    __asm {
        push eax
        fnstsw ax
        and eax, 0x3800
        je L_552c3b
        fild word ptr [esp+8]
        call crt_fdiv_entry_552a79
        pop eax
        ret 4
    L_552c3b:
        fxch st(1)
        sub esp, 0x0c
        fstp tbyte ptr [esp]
        fild word ptr [esp+0x14]
        call crt_fdiv_entry_552a79
        fld tbyte ptr [esp]
        fxch st(1)
        add esp, 0x0c
        pop eax
        ret 4
    }
}
RE_HOOK(0x552c24, crt_fdiv_entry_552c24, "50 df e0 25 00 38 00 00");

// Eingang der FDIV-Prüfung (Operand je nach Eingang), ruft 0x5524b0.
// FUNCTION: STTA 0x552c58
__declspec(naked) void crt_fdiv_entry_552c58() {
    __asm {
        push eax
        fnstsw ax
        and eax, 0x3800
        je L_552c6f
        fild dword ptr [esp+8]
        call crt_fdiv_entry_552a79
        pop eax
        ret 4
    L_552c6f:
        fxch st(1)
        sub esp, 0x0c
        fstp tbyte ptr [esp]
        fild dword ptr [esp+0x14]
        call crt_fdiv_entry_552a79
        fld tbyte ptr [esp]
        fxch st(1)
        add esp, 0x0c
        pop eax
        ret 4
    }
}
RE_HOOK(0x552c58, crt_fdiv_entry_552c58, "50 df e0 25 00 38 00 00");

// Eingang der FDIV-Prüfung (Operand je nach Eingang), ruft 0x5524b0.
// FUNCTION: STTA 0x552c8c
__declspec(naked) void crt_fdiv_entry_552c8c() {
    __asm {
        push eax
        sub esp, 0x2c
        fstp tbyte ptr [esp]
        fstp tbyte ptr [esp+0x0c]
        call crt_fdiv_chk_5524b0
        add esp, 0x2c
        pop eax
        ret
    }
}
RE_HOOK(0x552c8c, crt_fdiv_entry_552c8c, "50 83 ec 2c db 3c 24 db");

// Eingang der FDIV-Prüfung (Operand je nach Eingang), ruft 0x5524b0.
// FUNCTION: STTA 0x552ca1
__declspec(naked) void crt_fdiv_entry_552ca1() {
    __asm {
        push eax
        sub esp, 0x2c
        fstp tbyte ptr [esp+0x0c]
        fstp tbyte ptr [esp]
        call crt_fdiv_chk_5524b0
        add esp, 0x2c
        pop eax
        ret
    }
}
RE_HOOK(0x552ca1, crt_fdiv_entry_552ca1, "50 83 ec 2c db 7c 24 0c");

// FPREM mit Prüfung der Divisor-Mantisse (Tabelle 0x5adc1c).
// FUNCTION: STTA 0x552f6e
__declspec(naked) void crt_fprem_chk_552f6e() {
    __asm {
        push eax
        push ebx
        push ecx
        mov eax, dword ptr [esp+0x16]
        xor eax, 0x700
        test eax, 0x700
        jne L_553108
        shr eax, 0x0b
        and eax, 0x0f
        cmp byte ptr [eax+0x005adc1c], 0
        je L_553108
        mov eax, dword ptr [esp+0x16]
        and eax, 0x7fff0000
        cmp eax, 0x7fff0000
        je L_553108
        mov eax, dword ptr [esp+0x2e]
        and eax, 0x7fff0000
        je L_553108
        cmp eax, 0x7fff0000
        je L_553108
        mov eax, dword ptr [esp+0x2c]
        add eax, eax
        jne L_553108
        mov eax, dword ptr [esp+0x14]
        add eax, eax
        jne L_553108
        mov eax, dword ptr [esp+0x18]
        and eax, 0x7fff
        add eax, 0x3f
        mov ebx, dword ptr [esp+0x30]
        and ebx, 0x7fff
        sub ebx, eax
        ja L_553056
    L_552ff8:
        mov eax, dword ptr [esp+0x18]
        and eax, 0x7fff
        add eax, 0x0a
        mov ebx, dword ptr [esp+0x30]
        and ebx, 0x7fff
        sub ebx, eax
        js L_553108
        fld tbyte ptr [esp+0x28]
        mov eax, dword ptr [esp+0x18]
        mov ebx, dword ptr [esp+0x30]
        and ebx, 0x7fff
        mov ecx, ebx
        sub ebx, eax
        and ebx, 7
        or ebx, 4
        sub ecx, ebx
        mov ebx, eax
        and ebx, 0x8000
        or ecx, ebx
        mov dword ptr [esp+0x18], ecx
        fld tbyte ptr [esp+0x10]
        mov dword ptr [esp+0x18], eax
        fxch st(1)
        fprem
        fstp tbyte ptr [esp+0x28]
        fstp st(0)
        jmp L_552ff8
    L_553056:
        test ebx, 2
        jne L_553066
        fld tbyte ptr [esp+0x10]
        fstp tbyte ptr [esp+0x1c]
    L_553066:
        fnstcw word ptr [esp+0x34]
        mov eax, dword ptr [esp+0x34]
        or eax, 0x33f
        mov dword ptr [esp+0x38], eax
        fldcw word ptr [esp+0x38]
        mov eax, dword ptr [esp+0x18]
        and eax, 0x7fff
        mov ebx, dword ptr [esp+0x30]
        and ebx, 0x7fff
        sub ebx, eax
        and ebx, 0x3f
        or ebx, 0x20
        add ebx, 1
        mov ecx, ebx
        mov eax, dword ptr [esp+0x18]
        mov ebx, dword ptr [esp+0x30]
        and ebx, 0x7fff
        and eax, 0x8000
        or ebx, eax
        mov dword ptr [esp+0x18], ebx
        fld tbyte ptr [esp+0x10]
        fabs
        fld tbyte ptr [esp+0x28]
        fabs
    L_5530c0:
        fcom st(1)
        fnstsw ax
        and eax, 0x100
        jne L_5530cd
        fsub st, st(1)
    L_5530cd:
        fxch st(1)
        fmul qword ptr ds:[0x005adc4c]
        fxch st(1)
        sub ecx, 1
        jne L_5530c0
        mov ebx, dword ptr [esp+0x30]
        fstp tbyte ptr [esp+0x28]
        fstp st(0)
        fld tbyte ptr [esp+0x1c]
        fld tbyte ptr ds:[0x005adc54]
        fprem1
        fstp st(0)
        fld tbyte ptr [esp+0x28]
        fldcw word ptr [esp+0x34]
        and ebx, 0x8000
        je L_553112
        fchs
        jmp L_553112
    L_553108:
        fld tbyte ptr [esp+0x10]
        fld tbyte ptr [esp+0x28]
        fprem1
    L_553112:
        test edx, 3
        je L_553170
        fnstsw word ptr [esp+0x3c]
        test edx, 1
        je L_553145
        fnstcw word ptr [esp+0x34]
        mov eax, dword ptr [esp+0x34]
        or eax, 0x300
        mov dword ptr [esp+0x38], eax
        fldcw word ptr [esp+0x38]
        fmul qword ptr ds:[0x005adc3c]
        fldcw word ptr [esp+0x34]
    L_553145:
        mov eax, dword ptr [esp+0x3c]
        fxch st(1)
        fstp st(0)
        fld tbyte ptr [esp+0x1c]
        fxch st(1)
        and eax, 0x4300
        sub esp, 0x1c
        fnstenv [esp]
        and dword ptr [esp+4], 0x0bcff
        or dword ptr [esp+4], eax
        fldenv [esp]
        add esp, 0x1c
    L_553170:
        pop ecx
        pop ebx
        pop eax
        ret
    }
}
RE_HOOK(0x552f6e, crt_fprem_chk_552f6e, "50 53 51 8b 44 24 16 35");

// zweiter Eingang der FPREM-Prüfung.
// FUNCTION: STTA 0x553174
__declspec(naked) void crt_fprem_chk2_553174() {
    __asm {
        push edx
        sub esp, 0x30
        fstp tbyte ptr [esp+0x18]
        fstp tbyte ptr [esp]
        mov edx, 0
        mov eax, dword ptr [esp+6]
        test eax, 0x7fff0000
        je L_553199
        call crt_fprem_chk_552f6e
        add esp, 0x30
        pop edx
        ret
    L_553199:
        fld tbyte ptr [esp]
        fld tbyte ptr [esp+0x18]
        mov eax, dword ptr [esp]
        or eax, dword ptr [esp+4]
        je L_553222
        fxch st(1)
        fstp tbyte ptr [esp+0x0c]
        fld tbyte ptr [esp]
        fxch st(1)
        or edx, 2
        fnstcw word ptr [esp+0x24]
        mov eax, dword ptr [esp+0x24]
        or eax, 0x33f
        mov dword ptr [esp+0x28], eax
        fldcw word ptr [esp+0x28]
        mov eax, dword ptr [esp+0x20]
        and eax, 0x7fff
        cmp eax, 0x7fbe
        ja L_5531f4
        or edx, 1
        fmul qword ptr ds:[0x005adc34]
        fstp tbyte ptr [esp+0x18]
        fmul qword ptr ds:[0x005adc34]
        fstp tbyte ptr [esp]
        jmp L_553214
    L_5531f4:
        fnstcw word ptr [esp+0x24]
        mov eax, dword ptr [esp+0x24]
        or eax, 0x300
        mov dword ptr [esp+0x28], eax
        fldcw word ptr [esp+0x28]
        fstp st(0)
        fmul qword ptr ds:[0x005adc34]
        fstp tbyte ptr [esp]
    L_553214:
        fldcw word ptr [esp+0x24]
        call crt_fprem_chk_552f6e
        add esp, 0x30
        pop edx
        ret
    L_553222:
        fprem
        add esp, 0x30
        pop edx
        ret
    }
}
RE_HOOK(0x553174, crt_fprem_chk2_553174, "52 83 ec 30 db 7c 24 18");

// ruft 0x552ebc.
// FUNCTION: STTA 0x553229
__declspec(naked) void crt_fprem_call_553229() {
    __asm {
        call dword ptr [crt_fprem_552ebc]
        ret
    }
}
RE_HOOK(0x553229, crt_fprem_call_553229, "e8 8e fc ff ff c3");

// ruft 0x553174.
// FUNCTION: STTA 0x55322f
__declspec(naked) void crt_fprem_call2_55322f() {
    __asm {
        call crt_fprem_chk2_553174
        ret
    }
}
RE_HOOK(0x55322f, crt_fprem_call2_55322f, "e8 40 ff ff ff c3");

// nur fpatan.
// FUNCTION: STTA 0x553235
__declspec(naked) void crt_fpatan_553235() {
    __asm {
        fpatan
        ret
    }
}
RE_HOOK(0x553235, crt_fpatan_553235, "d9 f3 c3");

// nur fptan.
// FUNCTION: STTA 0x553238
__declspec(naked) void crt_fptan_553238() {
    __asm {
        fptan
        ret
    }
}
RE_HOOK(0x553238, crt_fptan_553238, "d9 f2 c3");

// 1, wenn der oberste SEH-Rahmen der von 0x554388 ist und zur Ebene passt, sonst 0.
// FUNCTION: STTA 0x554412
__declspec(naked) void crt_in_local_unwind_554412() {
    __asm {
        xor eax, eax
        mov ecx, dword ptr fs:[0x00000000]
        cmp dword ptr [ecx+4], 0x554388
        jne L_554434
        mov edx, dword ptr [ecx+0x0c]
        mov edx, dword ptr [edx+0x0c]
        cmp dword ptr [ecx+8], edx
        jne L_554434
        mov eax, 1
    L_554434:
        ret
    }
}
RE_HOOK(0x554412, crt_in_local_unwind_554412, "33 c0 64 8b 0d 00 00 00");

// SEH-Rahmen mit Handler EAX anlegen, EBP setzen, zurück zum Aufrufer.
// C4733 (Handler nicht als sicher eingetragen): der Rahmen mit dem Handler aus EAX ist der Zweck der Funktion, und das
// Image läuft wie das Original ohne SafeSEH.
// FUNCTION: STTA 0x55bb6c
#pragma warning(suppress : 4733)
__declspec(naked) void crt_eh_prolog_55bb6c() {
    __asm {
        push 0x0ffffffff
        push eax
        mov eax, dword ptr fs:[0x00000000]
        push eax
        mov eax, dword ptr [esp+0x0c]
        mov dword ptr fs:[0x00000000], esp
        mov dword ptr [esp+0x0c], ebp
        lea ebp, [esp+0x0c]
        push eax
        ret
    }
}
RE_HOOK(0x55bb6c, crt_eh_prolog_55bb6c, "6a ff 50 64 a1 00 00 00");
