// Die letzten Stücke der Exe-CRT, die kein JMP-Hook allein ersetzen kann (Welle 25, docs/frame.md): kürzer als 5 Byte
// oder eine Tabelle zeigt mitten hinein. Statt des JMP biegt RE_REDIRECT die Tabellenzeiger auf den Nachbau um
// (Fundstellen per Suche über die ganze Exe: work/asm24/refs10.py). Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <cstdint>

namespace {
auto* const crt_abort = re::orig<void __cdecl()>(0x54ed94);
}  // namespace

// Leerer Rückruf (nur RET), eingetragen in den beiden Zeigern 0x5ad74c und 0x5ad750 in .data.
// FUNCTION: STTA 0x54d7bb
__declspec(naked) void crt_noop_54d7bb() {
    __asm {
        _emit 0xc3  // ret; MSVC übersetzt ret hier als ret 0 (c2 00 00)
    }
}
RE_HOOK(0x54d7bb, crt_noop_54d7bb, "c3");
RE_REDIRECT(0x5ad74c, crt_noop_54d7bb, 0x54d7bb, crt_noop_54d7bb);
RE_REDIRECT(0x5ad750, crt_noop_54d7bb, 0x54d7bb, crt_noop_54d7bb);

// __except-Filter EXCEPTION_EXECUTE_HANDLER (push 1 / pop eax / ret), je genau ein Eintrag in einer Scope-Tabelle
// (Feld filter: Tabelle + 4). Der Handler direkt dahinter ist schon nachgebaut (crt_w23.cpp).
// FUNCTION: STTA 0x55334b
__declspec(naked) int crt_except_filter_55334b() {
    __asm {
        push 1
        pop eax
        ret
    }
}
RE_HOOK(0x55334b, crt_except_filter_55334b, "6a 01 58 c3");
RE_REDIRECT(0x55cbac, crt_except_filter_55334b, 0x55334b, crt_except_filter_55334b);

// FUNCTION: STTA 0x5533ff
__declspec(naked) int crt_except_filter_5533ff() {
    __asm {
        push 1
        pop eax
        ret
    }
}
RE_HOOK(0x5533ff, crt_except_filter_5533ff, "6a 01 58 c3");
RE_REDIRECT(0x55cbb8, crt_except_filter_5533ff, 0x5533ff, crt_except_filter_5533ff);

// FUNCTION: STTA 0x55364d
__declspec(naked) int crt_except_filter_55364d() {
    __asm {
        push 1
        pop eax
        ret
    }
}
RE_HOOK(0x55364d, crt_except_filter_55364d, "6a 01 58 c3");
RE_REDIRECT(0x55cbc4, crt_except_filter_55364d, 0x55364d, crt_except_filter_55364d);

// FUNCTION: STTA 0x559386
__declspec(naked) int crt_except_filter_559386() {
    __asm {
        push 1
        pop eax
        ret
    }
}
RE_HOOK(0x559386, crt_except_filter_559386, "6a 01 58 c3");
RE_REDIRECT(0x55d03c, crt_except_filter_559386, 0x559386, crt_except_filter_559386);

// FUNCTION: STTA 0x5593f5
__declspec(naked) int crt_except_filter_5593f5() {
    __asm {
        push 1
        pop eax
        ret
    }
}
RE_HOOK(0x5593f5, crt_except_filter_5593f5, "6a 01 58 c3");
RE_REDIRECT(0x55d048, crt_except_filter_5593f5, 0x5593f5, crt_except_filter_5593f5);

// FUNCTION: STTA 0x55bc79
__declspec(naked) int crt_except_filter_55bc79() {
    __asm {
        push 1
        pop eax
        ret
    }
}
RE_HOOK(0x55bc79, crt_except_filter_55bc79, "6a 01 58 c3");
RE_REDIRECT(0x55e950, crt_except_filter_55bc79, 0x55bc79, crt_except_filter_55bc79);

// x87-Hilfe der Gleitkomma-Ausnahmebehandlung mit zwei Eingängen in der Tabelle um 0x5ad790 (.data): +0 tauscht ST0/ST1
// (Zeiger 0x5ad7b0, 0x5ad7b4, 0x5ad7bc), +2 ohne Tausch (0x5ad798, 0x5ad7a8, 0x5ad7c8). Rundet ST0 über den 80-Bit-
// Platz [ebp-0x9e], setzt nach Bit 6 im Byte [ebp-0x97] das Kennbyte [ebp-0x90] auf 7 oder 1 und addiert ST0 auf ST1.
// EBP ist der Rahmen des Aufrufers. Der JMP-Hook liegt auf +0..+4, darum müssen die +2-Zeiger umgebogen sein; sie gehen
// mit diesem Hook zusammen aus (owner).
__declspec(naked) void crt_fp_round_add_noswap_551fdf() {
    __asm {
        fstp tbyte ptr [ebp - 0x9e]
        fld tbyte ptr [ebp - 0x9e]
        test byte ptr [ebp - 0x97], 0x40
        je L_1
        mov byte ptr [ebp - 0x90], 7
        jmp L_2
    L_1:
        mov byte ptr [ebp - 0x90], 1
    L_2:
        faddp st(1), st
        ret
    }
}
// FUNCTION: STTA 0x551fdd
__declspec(naked) void crt_fp_round_add_551fdd() {
    __asm {
        fxch st(1)
        jmp crt_fp_round_add_noswap_551fdf
    }
}
RE_HOOK(0x551fdd, crt_fp_round_add_551fdd, "d9 c9 db bd 62 ff ff ff");
RE_REDIRECT(0x5ad798, crt_fp_round_add_noswap_551fdf, 0x551fdf, crt_fp_round_add_551fdd);
RE_REDIRECT(0x5ad7a8, crt_fp_round_add_noswap_551fdf, 0x551fdf, crt_fp_round_add_551fdd);
RE_REDIRECT(0x5ad7c8, crt_fp_round_add_noswap_551fdf, 0x551fdf, crt_fp_round_add_551fdd);
RE_REDIRECT(0x5ad7b0, crt_fp_round_add_551fdd, 0x551fdd, crt_fp_round_add_551fdd);
RE_REDIRECT(0x5ad7b4, crt_fp_round_add_551fdd, 0x551fdd, crt_fp_round_add_551fdd);
RE_REDIRECT(0x5ad7bc, crt_fp_round_add_551fdd, 0x551fdd, crt_fp_round_add_551fdd);

// __except-Handler von crt_terminate_55bc3c (Scope-Tabelle 0x55e954): Stapel aus dem Rahmen zurück, Try-Ebene -1,
// dann abort. Der Sprung aus 0x55bc77 auf +3 gehört zum Original von crt_terminate_55bc3c, dessen Nachbau
// (crt_rest_4.cpp) eine eigene Kopie ab 0x55bc80 hat. Wer crt_terminate_55bc3c per STTA_RE_OFF ausschaltet, muss
// diesen Hook mit ausschalten. naked asm 1:1 bis auf den Aufruf über den Zeiger.
// FUNCTION: STTA 0x55bc7d
__declspec(naked) void crt_terminate_handler_55bc7d() {
    __asm {
        mov esp, dword ptr [ebp - 0x18]
        and dword ptr [ebp - 4], 0
        or dword ptr [ebp - 4], 0xffffffff
        call L_next
    L_next:
        jmp dword ptr [crt_abort]
    }
}
RE_HOOK(0x55bc7d, crt_terminate_handler_55bc7d, "8b 65 e8 83 65 fc 00");

// ---- Welle 26: Scope-Tabellen, die noch mitten in Originalrümpfe zeigten (work/reach.py, docs/frame.md).

namespace {
auto* const crt_exception_filter_553b82 = re::orig<int __cdecl(unsigned long, void*)>(0x553b82);
}  // namespace

// __except-Filter des Einsprungpunkts (Scope-Tabelle 0x55ca30, Feld filter 0x55ca34, Original 0x54ec11 mitten im
// Rumpf von crt_entry_54eb3a): Ausnahmecode aus dem EXCEPTION_POINTERS-Zeiger [ebp-0x14] nach [ebp-0x68], dann
// _XcptFilter(code, zeiger). EBP ist der Rahmen von crt_entry_54eb3a. naked asm 1:1 bis auf den Aufruf über den Zeiger.
__declspec(naked) int crt_entry_filter_54ec11() {
    __asm {
        mov eax, dword ptr [ebp - 0x14]
        mov ecx, dword ptr [eax]
        mov ecx, dword ptr [ecx]
        mov dword ptr [ebp - 0x68], ecx
        push eax
        push ecx
        call dword ptr [crt_exception_filter_553b82]
        pop ecx
        pop ecx
        ret
    }
}
RE_REDIRECT(0x55ca34, crt_entry_filter_54ec11, 0x54ec11, crt_entry_54eb3a);

// __finally-Block von crt_terminate_55bc3c (Scope-Tabelle 0x55e940, Feld handler 0x55e948, Original 0x55bc8d im Rumpf
// von crt_terminate_handler_55bc7d): nur jmp abort.
__declspec(naked) void crt_terminate_finally_55bc8d() {
    __asm {
        jmp dword ptr [crt_abort]
    }
}
RE_REDIRECT(0x55e948, crt_terminate_finally_55bc8d, 0x55bc8d, crt_terminate_handler_55bc7d);
