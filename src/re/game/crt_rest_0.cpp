// CRT-Rest der Exe aus 0x54d000 bis 0x553000, 1:1 aus der Disassembly, Beleg ghidra/dump.py <adresse>.
// Startcode, Exit-Pfade, _chkstk und der Kern von malloc/free als naked asm (Welle X, #3174): stta.exe setzt alle Hooks
// am Einsprungpunkt, bevor Startcode läuft. Je Funktion mit cl übersetzt und Befehl für Befehl gegen die Exe
// verglichen; abweichend nur DS-Präfix und Call/Endsprung über re::orig-Zeiger bzw. direkt auf den Nachbau in dieser
// Datei.
#include "re.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

// C4733 (FS:0 im Inline-asm, nur 0x54eb3a): Der Rahmen registriert den Exe-Handler 0x554460 wie das Original, kein
// Handler dieser DLL.
#pragma warning(disable : 4733)

namespace {
auto* const crt_heap_init_55430b = re::orig<int __cdecl(int)>(0x55430b);
auto* const crt_fn_554064 = re::orig<char* __cdecl()>(0x554064);
auto* const crt_setup_argv_553e17 = re::orig<int __cdecl()>(0x553e17);
auto* const crt_setup_environ_553d5e = re::orig<void __cdecl()>(0x553d5e);
auto* const crt_cmdline_args_553d06 = re::orig<char* __cdecl()>(0x553d06);
auto* const game_winmain = re::orig<int __stdcall(HINSTANCE, HINSTANCE, LPSTR, int)>(0x401b10);
auto* const crt_exception_filter_553b82 = re::orig<int __cdecl(unsigned long, void*)>(0x553b82);
auto* const crt_fn_554538 = re::orig<void __cdecl()>(0x554538);
auto* const crt_fn_554571 = re::orig<void __cdecl(int)>(0x554571);
auto* const crt_fn_554a7b = re::orig<void* __cdecl(size_t)>(0x554a7b);
auto* const crt_fn_55551e = re::orig<void* __cdecl(size_t)>(0x55551e);
auto* const crt_fn_554727 = re::orig<void* __cdecl(void*)>(0x554727);
auto* const crt_fn_554752 = re::orig<void __cdecl(void*, void*)>(0x554752);
auto* const crt_fn_555482 = re::orig<uint8_t* __cdecl(void*, void**, void**)>(0x555482);
auto* const crt_fn_5554d9 = re::orig<void __cdecl(void*, void*, uint8_t*)>(0x5554d9);
auto* const crt_raise_5558f3 = re::orig<int __cdecl(int)>(0x5558f3);
auto* const crt_set_control_word_masked_55697e = re::orig<uint32_t __cdecl(uint32_t, uint32_t)>(0x55697e);
auto* const crt_fn_550c12 = re::orig<int __cdecl()>(0x550c12);
auto* const crt_malloc = re::orig<void* __cdecl(size_t)>(0x54ec79);  // malloc der Exe-CRT
}  // namespace

// Vorausdeklarationen für Aufrufe zwischen den Nachbauten dieser Datei.
void __cdecl crt_fp_init_54d7a4();
void __cdecl crt_set_fp_handlers_54d7bc();
void __cdecl fn_54e710();
void __cdecl crt_entry_54eb3a();
void __cdecl crt_amsg_exit_54ec30(int);
void __cdecl crt_fatal_error_exit_54ec55(int);
void* __cdecl fn_54ecb7(size_t);
int __cdecl fn_54ed2b(void*);
void __cdecl crt_abort();
void __cdecl crt_run_initializers_54f13a();
void __cdecl crt_exit_54f167(int);
void __cdecl __exit(int);
void __cdecl crt_do_exit_54f189(int, int, int);
void __cdecl crt_call_table_54f222(void**, void**);
void __cdecl crt_set_default_fpcw_550c00();
int __cdecl crt_fp_errata_check_550c50();
void __cdecl crt_init_handles_551446();

// Gleitkomma-Start der CRT (über den Zeiger 0x5ad748 aus 0x54f13a gerufen): Konvertierungszeiger setzen (0x54d7bc),
// Ergebnis der Prozessorfehler-Prüfung 0x550c50 nach 0x5ca980, Steuerwort 0x10000 mit Maske 0x30000 (0x550c00),
// danach FNCLEX.
// FUNCTION: STTA 0x54d7a4
__declspec(naked) void __cdecl crt_fp_init_54d7a4() {
    __asm {
        call crt_set_fp_handlers_54d7bc
        call crt_fp_errata_check_550c50
        mov dword ptr ds:[0x5ca980], eax
        call crt_set_default_fpcw_550c00
        fnclex
        ret
    }
}
RE_HOOK(0x54d7a4, crt_fp_init_54d7a4, "e8 13 00 00 00 e8 a2 34 00 00");

// Füllt die Zeigertabelle 0x5ada40 bis 0x5ada54 mit Gleitkomma-Konvertierungsroutinen (0x55103e zweimal, 0x550cd3,
// 0x550d39, 0x550c79, 0x550d21). Die Werte bleiben Exe-Adressen, wie im Original.
// FUNCTION: STTA 0x54d7bc
__declspec(naked) void __cdecl crt_set_fp_handlers_54d7bc() {
    __asm {
        mov eax, 0x55103e
        mov dword ptr ds:[0x5ada44], 0x550cd3
        mov dword ptr ds:[0x5ada40], eax
        mov dword ptr ds:[0x5ada48], 0x550d39
        mov dword ptr ds:[0x5ada4c], 0x550c79
        mov dword ptr ds:[0x5ada50], 0x550d21
        mov dword ptr ds:[0x5ada54], eax
        ret
    }
}
RE_HOOK(0x54d7bc, crt_set_fp_handlers_54d7bc, "b8 3e 10 55 00");

// Stapelprüfung (_chkstk): Größe in EAX, berührt den neuen Stapelbereich seitenweise (4 KB), setzt ESP um EAX tiefer
// und springt per PUSH/RET zur Rücksprungadresse. ECX bleibt erhalten. Registerkonvention, darum nur naked 1:1.
// FUNCTION: STTA 0x54e710
__declspec(naked) void __cdecl fn_54e710() {
    __asm {
        push ecx
        cmp eax, 0x1000
        lea ecx, dword ptr [esp + 0x8]
        jc L_54e730
    L_54e71c:
        sub ecx, 0x1000
        sub eax, 0x1000
        test dword ptr [ecx], eax
        cmp eax, 0x1000
        jnc L_54e71c
    L_54e730:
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
RE_HOOK(0x54e710, fn_54e710, "51 3d 00 10 00 00");

// Einsprungpunkt der Exe: SEH-Rahmen (Handler 0x554460, Scope-Tabelle 0x55ca30), GetVersion nach 0x5ca9b8 bis 0x5ca9c4,
// Heap 0x55430b (sonst Abbruch 0x1c), Handle-Tabelle, Kommandozeile, Umgebung, Initialisierer, dann game_winmain
// mit SW-Wert aus GetStartupInfoA und exit(Ergebnis). Wirksam nur mit dem Launcher, der die Hooks vor dem Start setzt.
// Ab 0x54ec11 folgt der __except-Filter (ruft 0x553b82); die Scope-Tabelle 0x55ca30 zeigt auf Filter 0x54ec11 und
// Handler 0x54ec25. Das stimmt weiter, weil der Nachbau denselben Rahmen aufbaut; die Filterbefehle hier sind toter
// Code (1:1 mitgenommen), den Filter stellt crt_entry_filter_54ec11 (crt_w25.cpp, Zeiger 0x55ca34 umgebogen).
// PUSH 0x55ca30 und PUSH 0x554460 bleiben Exe-Adressen.
// FUNCTION: STTA 0x54eb3a
__declspec(naked) void __cdecl crt_entry_54eb3a() {
    __asm {
        push ebp
        mov ebp, esp
        push -0x1
        push 0x55ca30
        push 0x554460
        mov eax, fs:[0x0]
        push eax
        mov dword ptr fs:[0x0], esp
        sub esp, 0x58
        push ebx
        push esi
        push edi
        mov dword ptr [ebp - 0x18], esp
        call dword ptr ds:[0x55c12c]
        xor edx, edx
        mov dl, ah
        mov dword ptr ds:[0x5ca9c4], edx
        mov ecx, eax
        and ecx, 0xff
        mov dword ptr ds:[0x5ca9c0], ecx
        shl ecx, 0x8
        add ecx, edx
        mov dword ptr ds:[0x5ca9bc], ecx
        shr eax, 0x10
        mov dword ptr ds:[0x5ca9b8], eax
        xor esi, esi
        push esi
        call dword ptr [crt_heap_init_55430b]
        pop ecx
        test eax, eax
        jnz L_54eba6
        push 0x1c
        call crt_fatal_error_exit_54ec55
        pop ecx
    L_54eba6:
        mov dword ptr [ebp - 0x4], esi
        call crt_init_handles_551446
        call dword ptr ds:[0x55c130]
        mov dword ptr ds:[0x86b2f4], eax
        call dword ptr [crt_fn_554064]
        mov dword ptr ds:[0x5ca9a0], eax
        call dword ptr [crt_setup_argv_553e17]
        call dword ptr [crt_setup_environ_553d5e]
        call crt_run_initializers_54f13a
        mov dword ptr [ebp - 0x30], esi
        lea eax, dword ptr [ebp - 0x5c]
        push eax
        call dword ptr ds:[0x55c03c]
        call dword ptr [crt_cmdline_args_553d06]
        mov dword ptr [ebp - 0x64], eax
        test byte ptr [ebp - 0x30], 0x1
        jz L_54ebf3
        movzx eax, word ptr [ebp - 0x2c]
        jmp L_54ebf6
    L_54ebf3:
        push 0xa
        pop eax
    L_54ebf6:
        push eax
        push dword ptr [ebp - 0x64]
        push esi
        push esi
        call dword ptr ds:[0x55c038]
        push eax
        call dword ptr [game_winmain]
        mov dword ptr [ebp - 0x60], eax
        push eax
        call crt_exit_54f167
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
RE_HOOK(0x54eb3a, crt_entry_54eb3a, "55 8b ec 6a ff 68 30 ca 55 00");

// Laufzeitfehler melden und beenden: bei 0x5ca9a8 == 1 erst 0x554538, Meldung 0x554571(code), dann _exit(255) über
// den Zeiger 0x5ada00. Kehrt nicht zurück (kein RET im Original).
// FUNCTION: STTA 0x54ec30
__declspec(naked) void __cdecl crt_amsg_exit_54ec30(int) {
    __asm {
        cmp dword ptr ds:[0x5ca9a8], 0x1
        jnz L_54ec3e
        call dword ptr [crt_fn_554538]
    L_54ec3e:
        push dword ptr [esp + 0x4]
        call dword ptr [crt_fn_554571]
        push 0xff
        call dword ptr ds:[0x5ada00]
    }
}
RE_HOOK(0x54ec30, crt_amsg_exit_54ec30, "83 3d a8 a9 5c 00 01");

// Wie 0x54ec30, aber ohne Exit-Routinen: Meldung 0x554571(code), dann direkt ExitProcess(255). Nur vom Startcode bei
// fehlgeschlagener Heap-Anlage gerufen. Kein RET.
// FUNCTION: STTA 0x54ec55
__declspec(naked) void __cdecl crt_fatal_error_exit_54ec55(int) {
    __asm {
        cmp dword ptr ds:[0x5ca9a8], 0x1
        jnz L_54ec63
        call dword ptr [crt_fn_554538]
    L_54ec63:
        push dword ptr [esp + 0x4]
        call dword ptr [crt_fn_554571]
        pop ecx
        push 0xff
        call dword ptr ds:[0x55c128]
    }
}
RE_HOOK(0x54ec55, crt_fatal_error_exit_54ec55, "83 3d a8 a9 5c 00 01");

// malloc-Kern: Heap-Modus 0x86afa4 == 3 und Größe <= 0x86af9c: Small-Block 0x554a7b; Modus 2: auf 16 runden
// (0 wird 16), bis 0x5affac über 0x55551e (in 16-Byte-Einheiten). Sonst oder bei Fehlschlag HeapAlloc(0x86afa0)
// mit auf 16 gerundeter Größe (mindestens 1).
// FUNCTION: STTA 0x54ecb7
__declspec(naked) void* __cdecl fn_54ecb7(size_t) {
    __asm {
        mov eax, dword ptr ds:[0x86afa4]
        push esi
        mov esi, dword ptr [esp + 0x8]
        cmp eax, 0x3
        jnz L_54ecdb
        cmp esi, dword ptr ds:[0x86af9c]
        ja L_54ed0d
        push esi
        call dword ptr [crt_fn_554a7b]
        test eax, eax
        pop ecx
        jz L_54ed0d
        pop esi
        ret
    L_54ecdb:
        cmp eax, 0x2
        jnz L_54ed0d
        mov eax, dword ptr [esp + 0x8]
        test eax, eax
        jz L_54ecf0
        lea esi, dword ptr [eax + 0xf]
        and esi, 0xfffffff0
        jmp L_54ecf3
    L_54ecf0:
        push 0x10
        pop esi
    L_54ecf3:
        cmp esi, dword ptr ds:[0x5affac]
        ja L_54ed1a
        mov eax, esi
        shr eax, 0x4
        push eax
        call dword ptr [crt_fn_55551e]
        test eax, eax
        pop ecx
        jnz L_54ed29
        jmp L_54ed1a
    L_54ed0d:
        test esi, esi
        jnz L_54ed14
        push 0x1
        pop esi
    L_54ed14:
        add esi, 0xf
        and esi, 0xfffffff0
    L_54ed1a:
        push esi
        push 0x0
        push dword ptr ds:[0x86afa0]
        call dword ptr ds:[0x55c11c]
    L_54ed29:
        pop esi
        ret
    }
}
RE_HOOK(0x54ecb7, fn_54ecb7, "a1 a4 af 86 00 56");

// free-Kern: NULL ignorieren. Modus 3: Block über 0x554727 suchen, gefunden 0x554752; Modus 2: 0x555482 sucht Region
// und Seite, gefunden 0x5554d9. Sonst HeapFree(0x86afa0). EAX beim RET wie im Original.
// FUNCTION: STTA 0x54ed2b
__declspec(naked) int __cdecl fn_54ed2b(void*) {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        push esi
        mov esi, dword ptr [ebp + 0x8]
        test esi, esi
        jz L_54ed91
        mov eax, dword ptr ds:[0x86afa4]
        cmp eax, 0x3
        jnz L_54ed57
        push esi
        call dword ptr [crt_fn_554727]
        pop ecx
        test eax, eax
        push esi
        jz L_54ed83
        push eax
        call dword ptr [crt_fn_554752]
        pop ecx
        pop ecx
        jmp L_54ed91
    L_54ed57:
        cmp eax, 0x2
        jnz L_54ed82
        lea eax, dword ptr [ebp + 0x8]
        push eax
        lea eax, dword ptr [ebp - 0x4]
        push eax
        push esi
        call dword ptr [crt_fn_555482]
        add esp, 0xc
        test eax, eax
        jz L_54ed82
        push eax
        push dword ptr [ebp + 0x8]
        push dword ptr [ebp - 0x4]
        call dword ptr [crt_fn_5554d9]
        add esp, 0xc
        jmp L_54ed91
    L_54ed82:
        push esi
    L_54ed83:
        push 0x0
        push dword ptr ds:[0x86afa0]
        call dword ptr ds:[0x55c118]
    L_54ed91:
        pop esi
        leave
        ret
    }
}
RE_HOOK(0x54ed2b, fn_54ed2b, "55 8b ec 51 56 8b 75 08");

// abort: Meldung 0x554571(10), Signal 0x5558f3(22), dann _exit(3). Kein RET.
// FUNCTION: STTA 0x54ed94
__declspec(naked) void __cdecl crt_abort() {
    __asm {
        push 0xa
        call dword ptr [crt_fn_554571]
        push 0x16
        call dword ptr [crt_raise_5558f3]
        pop ecx
        pop ecx
        push 0x3
        call __exit
    }
}
RE_HOOK(0x54ed94, crt_abort, "6a 0a e8 d6 57 00 00");

// Initialisierung beim Start: Zeiger 0x5ad748 (Gleitkomma-Start 0x54d7a4) aufrufen, wenn gesetzt, dann die
// Funktionstabellen 0x560008 bis 0x560018 und 0x560000 bis 0x560004 über 0x54f222.
// FUNCTION: STTA 0x54f13a
__declspec(naked) void __cdecl crt_run_initializers_54f13a() {
    __asm {
        mov eax, dword ptr ds:[0x5ad748]
        test eax, eax
        jz L_54f145
        call eax
    L_54f145:
        push 0x560018
        push 0x560008
        call crt_call_table_54f222
        push 0x560004
        push 0x560000
        call crt_call_table_54f222
        add esp, 0x10
        ret
    }
}
RE_HOOK(0x54f13a, crt_run_initializers_54f13a, "a1 48 d7 5a 00 85 c0");

// exit(code): 0x54f189(code, 0, 0), also mit atexit-Liste und Abschlusstabellen.
// FUNCTION: STTA 0x54f167
__declspec(naked) void __cdecl crt_exit_54f167(int) {
    __asm {
        push 0x0
        push 0x0
        push dword ptr [esp + 0xc]
        call crt_do_exit_54f189
        add esp, 0xc
        ret
    }
}
RE_HOOK(0x54f167, crt_exit_54f167, "6a 00 6a 00 ff 74 24 0c");

// _exit(code): 0x54f189(code, 1, 0), nur die letzte Abschlusstabelle.
// FUNCTION: STTA 0x54f178
__declspec(naked) void __cdecl __exit(int) {
    __asm {
        push 0x0
        push 0x1
        push dword ptr [esp + 0xc]
        call crt_do_exit_54f189
        add esp, 0xc
        ret
    }
}
RE_HOOK(0x54f178, __exit, "6a 00 6a 01 ff 74 24 0c");

// Gemeinsamer Exit-Pfad (code, quick, keep): läuft er schon (0x5ca9f4 == 1), TerminateProcess. Setzt 0x5ca9f0 = 1,
// 0x5ca9ec = keep. Ohne quick: atexit-Liste 0x86b2f0 bis 0x86b2ec rückwärts, Tabelle 0x56001c bis 0x560024; immer
// Tabelle 0x560028 bis 0x560030. Ohne keep: 0x5ca9f4 = 1 und ExitProcess(code), sonst Rückkehr.
// FUNCTION: STTA 0x54f189
__declspec(naked) void __cdecl crt_do_exit_54f189(int, int, int) {
    __asm {
        push edi
        push 0x1
        pop edi
        cmp dword ptr ds:[0x5ca9f4], edi
        jnz L_54f1a6
        push dword ptr [esp + 0x8]
        call dword ptr ds:[0x55c100]
        push eax
        call dword ptr ds:[0x55c104]
    L_54f1a6:
        cmp dword ptr [esp + 0xc], 0x0
        push ebx
        mov ebx, dword ptr [esp + 0x14]
        mov dword ptr ds:[0x5ca9f0], edi
        mov byte ptr ds:[0x5ca9ec], bl
        jnz L_54f1fa
        mov eax, dword ptr ds:[0x86b2f0]
        test eax, eax
        jz L_54f1e9
        mov ecx, dword ptr ds:[0x86b2ec]
        push esi
        lea esi, dword ptr [ecx - 0x4]
        cmp esi, eax
        jc L_54f1e8
    L_54f1d5:
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_54f1dd
        call eax
    L_54f1dd:
        sub esi, 0x4
        cmp esi, dword ptr ds:[0x86b2f0]
        jnc L_54f1d5
    L_54f1e8:
        pop esi
    L_54f1e9:
        push 0x560024
        push 0x56001c
        call crt_call_table_54f222
        pop ecx
        pop ecx
    L_54f1fa:
        push 0x560030
        push 0x560028
        call crt_call_table_54f222
        pop ecx
        pop ecx
        test ebx, ebx
        pop ebx
        jnz L_54f220
        push dword ptr [esp + 0x8]
        mov dword ptr ds:[0x5ca9f4], edi
        call dword ptr ds:[0x55c128]
    L_54f220:
        pop edi
        ret
    }
}
RE_HOOK(0x54f189, crt_do_exit_54f189, "57 6a 01 5f 39 3d f4 a9 5c 00");

// Ruft jeden Funktionszeiger ungleich 0 im Bereich [begin, end) der Reihe nach auf.
// FUNCTION: STTA 0x54f222
__declspec(naked) void __cdecl crt_call_table_54f222(void**, void**) {
    __asm {
        push esi
        mov esi, dword ptr [esp + 0x8]
    L_54f227:
        cmp esi, dword ptr [esp + 0xc]
        jnc L_54f23a
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_54f235
        call eax
    L_54f235:
        add esi, 0x4
        jmp L_54f227
    L_54f23a:
        pop esi
        ret
    }
}
RE_HOOK(0x54f222, crt_call_table_54f222, "56 8b 74 24 08 3b 74 24 0c");

// Steuerwort setzen: 0x55697e(0x10000, Maske 0x30000).
// FUNCTION: STTA 0x550c00
__declspec(naked) void __cdecl crt_set_default_fpcw_550c00() {
    __asm {
        push 0x30000
        push 0x10000
        call dword ptr [crt_set_control_word_masked_55697e]
        pop ecx
        pop ecx
        ret
    }
}
RE_HOOK(0x550c00, crt_set_default_fpcw_550c00, "68 00 00 03 00 68 00 00 01 00");

// Prüft den Gleitkomma-Fehler des Prozessors: IsProcessorFeaturePresent(0) aus KERNEL32, wenn vorhanden, sonst
// Endsprung auf die Rechenprüfung 0x550c12 (über den Zeiger, EAX ist dort wie im Original 0).
// FUNCTION: STTA 0x550c50
__declspec(naked) int __cdecl crt_fp_errata_check_550c50() {
    __asm {
        push 0x55cb04
        call dword ptr ds:[0x55c038]
        test eax, eax
        jz L_550c74
        push 0x55cae8
        push eax
        call dword ptr ds:[0x55c074]
        test eax, eax
        jz L_550c74
        push 0x0
        call eax
        ret
    L_550c74:
        jmp dword ptr [crt_fn_550c12]
    }
}
RE_HOOK(0x550c50, crt_fp_errata_check_550c50, "68 04 cb 55 00 ff 15 38 c0 55 00");

// Dateihandle-Tabelle anlegen: erster Block mit 32 Einträgen (8 Byte, Handle -1, Flags 0, 0x0a) nach 0x86b1e0, weitere
// Blöcke für geerbte Handles aus STARTUPINFO.lpReserved2 (höchstens 0x800), Standardhandles 0 bis 2 über GetStdHandle
// und GetFileType einordnen, SetHandleCount(0x86b2e0). Ohne Speicher Abbruch über 0x54ec30 (0x1b).
// FUNCTION: STTA 0x551446
__declspec(naked) void __cdecl crt_init_handles_551446() {
    __asm {
        sub esp, 0x44
        push ebx
        push ebp
        push esi
        push edi
        push 0x100
        call dword ptr [crt_malloc]
        mov esi, eax
        pop ecx
        test esi, esi
        jnz L_551466
        push 0x1b
        call crt_amsg_exit_54ec30
        pop ecx
    L_551466:
        mov dword ptr ds:[0x86b1e0], esi
        mov dword ptr ds:[0x86b2e0], 0x20
        lea eax, dword ptr [esi + 0x100]
    L_55147c:
        cmp esi, eax
        jnc L_55149a
        and byte ptr [esi + 0x4], 0x0
        or dword ptr [esi], 0xffffffff
        mov byte ptr [esi + 0x5], 0xa
        mov eax, dword ptr ds:[0x86b1e0]
        add esi, 0x8
        add eax, 0x100
        jmp L_55147c
    L_55149a:
        lea eax, dword ptr [esp + 0x10]
        push eax
        call dword ptr ds:[0x55c03c]
        cmp word ptr [esp + 0x42], 0x0
        jz L_551576
        mov eax, dword ptr [esp + 0x44]
        test eax, eax
        jz L_551576
        mov esi, dword ptr [eax]
        lea ebp, dword ptr [eax + 0x4]
        mov eax, 0x800
        cmp esi, eax
        lea ebx, dword ptr [esi + ebp*1]
        jl L_5514d0
        mov esi, eax
    L_5514d0:
        cmp dword ptr ds:[0x86b2e0], esi
        jge L_55152a
        mov edi, 0x86b1e4
    L_5514dd:
        push 0x100
        call dword ptr [crt_malloc]
        test eax, eax
        pop ecx
        jz L_551524
        add dword ptr ds:[0x86b2e0], 0x20
        mov dword ptr [edi], eax
        lea ecx, dword ptr [eax + 0x100]
    L_5514fb:
        cmp eax, ecx
        jnc L_551517
        and byte ptr [eax + 0x4], 0x0
        or dword ptr [eax], 0xffffffff
        mov byte ptr [eax + 0x5], 0xa
        mov ecx, dword ptr [edi]
        add eax, 0x8
        add ecx, 0x100
        jmp L_5514fb
    L_551517:
        add edi, 0x4
        cmp dword ptr ds:[0x86b2e0], esi
        jl L_5514dd
        jmp L_55152a
    L_551524:
        mov esi, dword ptr ds:[0x86b2e0]
    L_55152a:
        xor edi, edi
        test esi, esi
        jle L_551576
    L_551530:
        mov eax, dword ptr [ebx]
        cmp eax, -0x1
        jz L_55156d
        mov cl, byte ptr [ebp]
        test cl, 0x1
        jz L_55156d
        test cl, 0x8
        jnz L_55154f
        push eax
        call dword ptr ds:[0x55c054]
        test eax, eax
        jz L_55156d
    L_55154f:
        mov eax, edi
        mov ecx, edi
        sar eax, 0x5
        and ecx, 0x1f
        mov eax, dword ptr [eax*4 + 0x86b1e0]
        lea eax, dword ptr [eax + ecx*8]
        mov ecx, dword ptr [ebx]
        mov dword ptr [eax], ecx
        mov cl, byte ptr [ebp]
        mov byte ptr [eax + 0x4], cl
    L_55156d:
        inc edi
        inc ebp
        add ebx, 0x4
        cmp edi, esi
        jl L_551530
    L_551576:
        xor ebx, ebx
    L_551578:
        mov eax, dword ptr ds:[0x86b1e0]
        cmp dword ptr [eax + ebx*8], -0x1
        lea esi, dword ptr [eax + ebx*8]
        jnz L_5515d3
        test ebx, ebx
        mov byte ptr [esi + 0x4], 0x81
        jnz L_551593
        push -0xa
        pop eax
        jmp L_55159d
    L_551593:
        mov eax, ebx
        dec eax
        neg eax
        sbb eax, eax
        add eax, -0xb
    L_55159d:
        push eax
        call dword ptr ds:[0x55c058]
        mov edi, eax
        cmp edi, -0x1
        jz L_5515c2
        push edi
        call dword ptr ds:[0x55c054]
        test eax, eax
        jz L_5515c2
        and eax, 0xff
        mov dword ptr [esi], edi
        cmp eax, 0x2
        jnz L_5515c8
    L_5515c2:
        or byte ptr [esi + 0x4], 0x40
        jmp L_5515d7
    L_5515c8:
        cmp eax, 0x3
        jnz L_5515d7
        or byte ptr [esi + 0x4], 0x8
        jmp L_5515d7
    L_5515d3:
        or byte ptr [esi + 0x4], 0x80
    L_5515d7:
        inc ebx
        cmp ebx, 0x3
        jl L_551578
        push dword ptr ds:[0x86b2e0]
        call dword ptr ds:[0x55c0f8]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    }
}
RE_HOOK(0x551446, crt_init_handles_551446, "83 ec 44 53 55 56 57");
