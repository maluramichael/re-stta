// CRT-Rest der Exe aus 0x55430b bis 0x554f2f (Heap-Init, SEH-Abwickeln, NLG-Meldungen, Small-Block-Heap), 1:1 aus
// der Disassembly, Beleg ghidra/dump.py <adresse>. Alle als naked asm Befehl für Befehl (mit cl übersetzt und gegen
// die Exe verglichen; abweichend nur DS-Präfix vor absoluten Adressen, Call-Kodierung und Sprunglängen). Die Hooks
// setzt stta.exe am Einsprungpunkt, bevor der Heap oder ein SEH-Rahmen existiert (work/brief_x.md).
#include "re.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace {
auto* const crt_heap_select_5541c3 = re::orig<int __cdecl()>(0x5541c3);
auto* const crt_region_new_555226 = re::orig<int __cdecl()>(0x555226);
auto* const crt_rtlunwind_559960 = re::orig<void __stdcall(void*, void*, void*, void*)>(0x559960);
auto* const crt_memmove_54dd80 = re::orig<void* __cdecl(void*, const void*, size_t)>(0x54dd80);
}  // namespace

// Vorwärtsdeklarationen für direkte Aufrufe innerhalb dieser Datei.
void __stdcall crt_nlg_notify_55443e(int /*code*/);
int __cdecl crt_sbh_heap_init_5546df(int /*threshold*/);
void* __cdecl crt_sbh_new_region_554d84();
int __cdecl crt_sbh_new_group_554e35(void* /*region*/);

// Heap der Exe-CRT anlegen: HeapCreate (Flag 1, wenn das Argument 0 ist), Handle nach 0x86afa0. Dann die Heap-Art
// von 0x5541c3 nach 0x86afa4: 3 = Small-Block-Heap (0x5546df mit Grenze 0x3f8), 2 = alter Heap (0x555226), sonst
// nichts weiter. Schlägt die Einrichtung fehl: HeapDestroy und 0, sonst 1.
// FUNCTION: STTA 0x55430b
__declspec(naked) int __cdecl crt_heap_init_55430b(int /*single_thread*/) {
    __asm {
        xor eax, eax
        push 0x0
        cmp dword ptr [esp + 0x8], eax
        push 0x1000
        setz al
        push eax
        call dword ptr ds:[0x55c0b0]
        test eax, eax
        mov dword ptr ds:[0x86afa0], eax
        jz L_554361
        call dword ptr [crt_heap_select_5541c3]
        cmp eax, 0x3
        mov dword ptr ds:[0x86afa4], eax
        jnz L_554347
        push 0x3f8
        call crt_sbh_heap_init_5546df
        pop ecx
        jmp L_554351
    L_554347:
        cmp eax, 0x2
        jnz L_554364
        call dword ptr [crt_region_new_555226]
    L_554351:
        test eax, eax
        jnz L_554364
        push dword ptr ds:[0x86afa0]
        call dword ptr ds:[0x55c0b4]
    L_554361:
        xor eax, eax
        ret
    L_554364:
        push 0x1
        pop eax
        ret
    }
}
RE_HOOK(0x55430b, crt_heap_init_55430b, "33 c0 6a 00 39 44 24 08 68 00 10 00");

// Alle SEH-Rahmen bis zum übergebenen Rahmen per RtlUnwind (Thunk 0x559960) abwickeln, EBX/ESI/EDI/EBP bleiben.
// PUSH 0x554380 (TargetIp) zeigt auf den Epilog des Originals (+0x18, vom Hook nicht berührt) und bleibt bewusst die
// Exe-Adresse: ob RtlUnwind dort oder hinter dem Call im Nachbau weitermacht, beide Epiloge sind bytegleich bei
// gleichem Stapel.
// FUNCTION: STTA 0x554368
__declspec(naked) void __cdecl crt_global_unwind_554368(void* /*frame*/) {
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push esi
        push edi
        push ebp
        push 0x0
        push 0x0
        push 0x554380
        push dword ptr [ebp + 0x8]
        call dword ptr [crt_rtlunwind_559960]
        pop ebp
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
    }
}
RE_HOOK(0x554368, crt_global_unwind_554368, "55 8b ec 53 56 57 55 6a 00");

// Lokales Abwickeln eines _except_handler3-Rahmens: Scope-Tabelle [frame+8] ab Ebene [frame+0xc] bis stop_level
// (oder -1) durchgehen, Ebene jeweils auf die äußere setzen, bei Einträgen ohne Filter (__finally) erst 0x55443e mit
// 0x101 melden, dann den Handler rufen. Eigener SEH-Rahmen mit Handler 0x554388: bewusst die Exe-Adresse (Code zwischen
// 0x554388 und 0x5543aa, in keinem Paket), der Rahmen ist identisch zum Original aufgebaut.
// C4733 (Handler nicht als SafeSEH registriert) trifft nicht zu: der Handler 0x554388 liegt in der Exe, die
// keine SafeSEH-Tabelle hat, nicht in dieser DLL.
#pragma warning(push)
#pragma warning(disable : 4733)
// FUNCTION: STTA 0x5543aa
__declspec(naked) void __cdecl crt_local_unwind_5543aa(void* /*frame*/, int /*stop_level*/) {
    __asm {
        push ebx
        push esi
        push edi
        mov eax, dword ptr [esp + 0x10]
        push eax
        push -0x2
        push 0x554388
        push dword ptr fs:[0x0]
        mov dword ptr fs:[0x0], esp
    L_5543c7:
        mov eax, dword ptr [esp + 0x20]
        mov ebx, dword ptr [eax + 0x8]
        mov esi, dword ptr [eax + 0xc]
        cmp esi, -0x1
        jz L_554404
        cmp esi, dword ptr [esp + 0x24]
        jz L_554404
        lea esi, dword ptr [esi + esi*2]
        mov ecx, dword ptr [ebx + esi*4]
        mov dword ptr [esp + 0x8], ecx
        mov dword ptr [eax + 0xc], ecx
        cmp dword ptr [ebx + esi*4 + 0x4], 0x0
        jnz L_554402
        push 0x101
        mov eax, dword ptr [ebx + esi*4 + 0x8]
        call crt_nlg_notify_55443e
        call dword ptr [ebx + esi*4 + 0x8]
    L_554402:
        jmp L_5543c7
    L_554404:
        pop dword ptr fs:[0x0]
        add esp, 0xc
        pop edi
        pop esi
        pop ebx
        ret
    }
}
#pragma warning(pop)
RE_HOOK(0x5543aa, crt_local_unwind_5543aa, "53 56 57 8b 44 24 10");

// Meldung für Debugger (NLG): ECX, EAX und EBP nach 0x5adeec/0x5adee8/0x5adef0, RET 4 (Argument wird nicht gelesen).
// Das Original hat nur 9 Byte und springt mit JMP 0x554448 in den Schwanz von 0x55443e (+0xa, hinter dessen Hook).
// Der Nachbau enthält diesen Schwanz als Kopie (Befehle 0x554448 bis 0x554453), kein Sprung zurück in die Exe.
// FUNCTION: STTA 0x554435
__declspec(naked) void __stdcall crt_nlg_notify1_554435(int /*code*/) {
    __asm {
        push ebx
        push ecx
        mov ebx, 0x5adee4
        mov dword ptr [ebx + 0x8], ecx
        mov dword ptr [ebx + 0x4], eax
        mov dword ptr [ebx + 0xc], ebp
        pop ecx
        pop ebx
        ret 0x4
    }
}
RE_HOOK(0x554435, crt_nlg_notify1_554435, "53 51 bb e4 de 5a 00");

// Wie 0x554435, aber ECX kommt aus [EBP+8] des Aufrufer-Rahmens: speichert [EBP+8], EAX und EBP nach
// 0x5adeec/0x5adee8/0x5adef0, RET 4. Auf +0xa (0x554448) springt das Original von 0x554435, die Bytes dort bleiben.
// FUNCTION: STTA 0x55443e
__declspec(naked) void __stdcall crt_nlg_notify_55443e(int /*code*/) {
    __asm {
        push ebx
        push ecx
        mov ebx, 0x5adee4
        mov ecx, dword ptr [ebp + 0x8]
        mov dword ptr [ebx + 0x8], ecx
        mov dword ptr [ebx + 0x4], eax
        mov dword ptr [ebx + 0xc], ebp
        pop ecx
        pop ebx
        ret 0x4
    }
}
RE_HOOK(0x55443e, crt_nlg_notify_55443e, "53 51 bb e4 de 5a 00 8b 4d 08");

// Abwickeln für longjmp über SEH-Rahmen: EBP aus jmp_buf[0], dann 0x5543aa mit Rahmen jmp_buf[0x18] und Ebene
// jmp_buf[0x1c], RET 4.
// FUNCTION: STTA 0x55451d
__declspec(naked) void __stdcall crt_longjmp_unwind_55451d(void* /*jmp_buf*/) {
    __asm {
        push ebp
        mov ecx, dword ptr [esp + 0x8]
        mov ebp, dword ptr [ecx]
        mov eax, dword ptr [ecx + 0x1c]
        push eax
        mov eax, dword ptr [ecx + 0x18]
        push eax
        call crt_local_unwind_5543aa
        add esp, 0x8
        pop ebp
        ret 0x4
    }
}
RE_HOOK(0x55451d, crt_longjmp_unwind_55451d, "55 8b 4c 24 08 8b 29");

// Small-Block-Heap einrichten: Regionstabelle mit 16 Einträgen zu 0x14 Byte (0x140) aus dem CRT-Heap, Zeiger nach
// 0x86af98 und 0x86af8c, 0x86af90/0x86af94 auf 0, Grenze nach 0x86af9c, Kapazität 0x10 nach 0x86af84.
// Ergebnis 1, bei fehlgeschlagenem HeapAlloc 0.
// FUNCTION: STTA 0x5546df
__declspec(naked) int __cdecl crt_sbh_heap_init_5546df(int /*threshold*/) {
    __asm {
        push 0x140
        push 0x0
        push dword ptr ds:[0x86afa0]
        call dword ptr ds:[0x55c11c]
        test eax, eax
        mov dword ptr ds:[0x86af98], eax
        jnz L_5546fc
        ret
    L_5546fc:
        mov ecx, dword ptr [esp + 0x4]
        and dword ptr ds:[0x86af90], 0x0
        and dword ptr ds:[0x86af94], 0x0
        push 0x1
        mov dword ptr ds:[0x86af8c], eax
        mov dword ptr ds:[0x86af9c], ecx
        mov dword ptr ds:[0x86af84], 0x10
        pop eax
        ret
    }
}
RE_HOOK(0x5546df, crt_sbh_heap_init_5546df, "68 40 01 00 00 6a 00");

// Region eines Small-Block-Zeigers suchen: Regionstabelle 0x86af98 (0x86af94 Einträge zu 0x14 Byte) durchgehen, der
// erste Eintrag mit block - [eintrag+0xc] < 0x100000 (unsigned) ist das Ergebnis, sonst 0.
// FUNCTION: STTA 0x554727
__declspec(naked) void* __cdecl crt_fn_554727(void* /*block*/) {
    __asm {
        mov eax, dword ptr ds:[0x86af94]
        lea ecx, dword ptr [eax + eax*4]
        mov eax, dword ptr ds:[0x86af98]
        lea ecx, dword ptr [eax + ecx*4]
    L_554737:
        cmp eax, ecx
        jnc L_55474f
        mov edx, dword ptr [esp + 0x4]
        sub edx, dword ptr [eax + 0xc]
        cmp edx, 0x100000
        jc L_554751
        add eax, 0x14
        jmp L_554737
    L_55474f:
        xor eax, eax
    L_554751:
        ret
    }
}
RE_HOOK(0x554727, crt_fn_554727, "a1 94 af 86 00 8d 0c 80");

// Small-Block freigeben: mit freien Nachbarn verschmelzen, in die passende Freiliste der Gruppe hängen, Belegungsbits
// nachführen. Wird die Gruppe ganz frei, gibt sie die zuvor gemerkte freie Gruppe (0x86af90/0x86af88) per VirtualFree
// (MEM_DECOMMIT) zurück, bei ganz freier Region auch Region und Kopf (Tabelle per 0x54dd80 nachgeschoben),
// und merkt sich die neue Gruppe (0x86af90/0x86af88).
// FUNCTION: STTA 0x554752
__declspec(naked) void __cdecl crt_fn_554752(void* /*region*/, void* /*block*/) {
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x10
        mov ecx, dword ptr [ebp + 0x8]
        push ebx
        push esi
        mov esi, dword ptr [ebp + 0xc]
        mov eax, dword ptr [ecx + 0x10]
        push edi
        mov edi, esi
        add esi, -0x4
        sub edi, dword ptr [ecx + 0xc]
        shr edi, 0xf
        mov ecx, edi
        imul ecx, ecx, 0x204
        lea ecx, dword ptr [ecx + eax*1 + 0x144]
        mov dword ptr [ebp - 0x10], ecx
        mov ecx, dword ptr [esi]
        dec ecx
        test cl, 0x1
        mov dword ptr [ebp - 0x4], ecx
        jnz L_554a76
        mov edx, dword ptr [ecx + esi*1]
        lea ebx, dword ptr [ecx + esi*1]
        mov dword ptr [ebp - 0xc], edx
        mov edx, dword ptr [esi - 0x4]
        mov dword ptr [ebp - 0x8], edx
        mov edx, dword ptr [ebp - 0xc]
        test dl, 0x1
        mov dword ptr [ebp + 0xc], ebx
        jnz L_554828
        sar edx, 0x4
        dec edx
        cmp edx, 0x3f
        jbe L_5547b6
        push 0x3f
        pop edx
    L_5547b6:
        mov ecx, dword ptr [ebx + 0x4]
        cmp ecx, dword ptr [ebx + 0x8]
        jnz L_55480a
        cmp edx, 0x20
        jnc L_5547e1
        mov ebx, 0x80000000
        mov ecx, edx
        shr ebx, cl
        lea ecx, dword ptr [edx + eax*1 + 0x4]
        not ebx
        and dword ptr [eax + edi*4 + 0x44], ebx
        dec byte ptr [ecx]
        jnz L_554802
        mov ecx, dword ptr [ebp + 0x8]
        and dword ptr [ecx], ebx
        jmp L_554802
    L_5547e1:
        lea ecx, dword ptr [edx - 0x20]
        mov ebx, 0x80000000
        shr ebx, cl
        lea ecx, dword ptr [edx + eax*1 + 0x4]
        not ebx
        and dword ptr [eax + edi*4 + 0xc4], ebx
        dec byte ptr [ecx]
        jnz L_554802
        mov ecx, dword ptr [ebp + 0x8]
        and dword ptr [ecx + 0x4], ebx
    L_554802:
        mov ecx, dword ptr [ebp - 0x4]
        mov ebx, dword ptr [ebp + 0xc]
        jmp L_55480d
    L_55480a:
        mov ecx, dword ptr [ebp - 0x4]
    L_55480d:
        mov edx, dword ptr [ebx + 0x8]
        mov ebx, dword ptr [ebx + 0x4]
        add ecx, dword ptr [ebp - 0xc]
        mov dword ptr [edx + 0x4], ebx
        mov edx, dword ptr [ebp + 0xc]
        mov dword ptr [ebp - 0x4], ecx
        mov ebx, dword ptr [edx + 0x4]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [ebx + 0x8], edx
    L_554828:
        mov edx, ecx
        sar edx, 0x4
        dec edx
        cmp edx, 0x3f
        jbe L_554836
        push 0x3f
        pop edx
    L_554836:
        mov ebx, dword ptr [ebp - 0x8]
        and ebx, 0x1
        mov dword ptr [ebp - 0xc], ebx
        jnz L_5548d9
        sub esi, dword ptr [ebp - 0x8]
        mov ebx, dword ptr [ebp - 0x8]
        sar ebx, 0x4
        push 0x3f
        mov dword ptr [ebp + 0xc], esi
        dec ebx
        pop esi
        cmp ebx, esi
        jbe L_55485b
        mov ebx, esi
    L_55485b:
        add ecx, dword ptr [ebp - 0x8]
        mov edx, ecx
        mov dword ptr [ebp - 0x4], ecx
        sar edx, 0x4
        dec edx
        cmp edx, esi
        jbe L_55486d
        mov edx, esi
    L_55486d:
        cmp ebx, edx
        jz L_5548d4
        mov ecx, dword ptr [ebp + 0xc]
        mov esi, dword ptr [ecx + 0x4]
        cmp esi, dword ptr [ecx + 0x8]
        jnz L_5548bc
        cmp ebx, 0x20
        jnc L_55489d
        mov esi, 0x80000000
        mov ecx, ebx
        shr esi, cl
        not esi
        and dword ptr [eax + edi*4 + 0x44], esi
        dec byte ptr [ebx + eax*1 + 0x4]
        jnz L_5548bc
        mov ecx, dword ptr [ebp + 0x8]
        and dword ptr [ecx], esi
        jmp L_5548bc
    L_55489d:
        lea ecx, dword ptr [ebx - 0x20]
        mov esi, 0x80000000
        shr esi, cl
        not esi
        and dword ptr [eax + edi*4 + 0xc4], esi
        dec byte ptr [ebx + eax*1 + 0x4]
        jnz L_5548bc
        mov ecx, dword ptr [ebp + 0x8]
        and dword ptr [ecx + 0x4], esi
    L_5548bc:
        mov ecx, dword ptr [ebp + 0xc]
        mov esi, dword ptr [ecx + 0x8]
        mov ecx, dword ptr [ecx + 0x4]
        mov dword ptr [esi + 0x4], ecx
        mov ecx, dword ptr [ebp + 0xc]
        mov esi, dword ptr [ecx + 0x4]
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esi + 0x8], ecx
    L_5548d4:
        mov esi, dword ptr [ebp + 0xc]
        jmp L_5548dc
    L_5548d9:
        mov ebx, dword ptr [ebp + 0x8]
    L_5548dc:
        cmp dword ptr [ebp - 0xc], 0x0
        jnz L_5548ea
        cmp ebx, edx
        jz L_55496b
    L_5548ea:
        mov ecx, dword ptr [ebp - 0x10]
        mov ebx, dword ptr [ecx + edx*8 + 0x4]
        lea ecx, dword ptr [ecx + edx*8]
        mov dword ptr [esi + 0x4], ebx
        mov dword ptr [esi + 0x8], ecx
        mov dword ptr [ecx + 0x4], esi
        mov ecx, dword ptr [esi + 0x4]
        mov dword ptr [ecx + 0x8], esi
        mov ecx, dword ptr [esi + 0x4]
        cmp ecx, dword ptr [esi + 0x8]
        jnz L_55496b
        mov cl, byte ptr [edx + eax*1 + 0x4]
        cmp edx, 0x20
        mov byte ptr [ebp + 0xf], cl
        inc cl
        mov byte ptr [edx + eax*1 + 0x4], cl
        jnc L_554942
        cmp byte ptr [ebp + 0xf], 0x0
        jnz L_554931
        mov ebx, 0x80000000
        mov ecx, edx
        shr ebx, cl
        mov ecx, dword ptr [ebp + 0x8]
        or dword ptr [ecx], ebx
    L_554931:
        mov ebx, 0x80000000
        mov ecx, edx
        shr ebx, cl
        lea eax, dword ptr [eax + edi*4 + 0x44]
        or dword ptr [eax], ebx
        jmp L_55496b
    L_554942:
        cmp byte ptr [ebp + 0xf], 0x0
        jnz L_554958
        lea ecx, dword ptr [edx - 0x20]
        mov ebx, 0x80000000
        shr ebx, cl
        mov ecx, dword ptr [ebp + 0x8]
        or dword ptr [ecx + 0x4], ebx
    L_554958:
        lea ecx, dword ptr [edx - 0x20]
        mov edx, 0x80000000
        shr edx, cl
        lea eax, dword ptr [eax + edi*4 + 0xc4]
        or dword ptr [eax], edx
    L_55496b:
        mov eax, dword ptr [ebp - 0x4]
        mov dword ptr [esi], eax
        mov dword ptr [eax + esi*1 - 0x4], eax
        mov eax, dword ptr [ebp - 0x10]
        dec dword ptr [eax]
        jnz L_554a76
        mov eax, dword ptr ds:[0x86af90]
        test eax, eax
        jz L_554a68
        mov ecx, dword ptr ds:[0x86af88]
        mov esi, dword ptr ds:[0x55c120]
        shl ecx, 0xf
        add ecx, dword ptr [eax + 0xc]
        mov ebx, 0x8000
        push 0x4000
        push ebx
        push ecx
        call esi
        mov ecx, dword ptr ds:[0x86af88]
        mov eax, dword ptr ds:[0x86af90]
        mov edx, 0x80000000
        shr edx, cl
        or dword ptr [eax + 0x8], edx
        mov eax, dword ptr ds:[0x86af90]
        mov ecx, dword ptr ds:[0x86af88]
        mov eax, dword ptr [eax + 0x10]
        and dword ptr [eax + ecx*4 + 0xc4], 0x0
        mov eax, dword ptr ds:[0x86af90]
        mov eax, dword ptr [eax + 0x10]
        dec byte ptr [eax + 0x43]
        mov eax, dword ptr ds:[0x86af90]
        mov ecx, dword ptr [eax + 0x10]
        cmp byte ptr [ecx + 0x43], 0x0
        jnz L_5549f9
        and dword ptr [eax + 0x4], 0xfffffffe
        mov eax, dword ptr ds:[0x86af90]
    L_5549f9:
        cmp dword ptr [eax + 0x8], -0x1
        jnz L_554a68
        push ebx
        push 0x0
        push dword ptr [eax + 0xc]
        call esi
        mov eax, dword ptr ds:[0x86af90]
        push dword ptr [eax + 0x10]
        push 0x0
        push dword ptr ds:[0x86afa0]
        call dword ptr ds:[0x55c118]
        mov eax, dword ptr ds:[0x86af94]
        mov edx, dword ptr ds:[0x86af98]
        lea eax, dword ptr [eax + eax*4]
        shl eax, 0x2
        mov ecx, eax
        mov eax, dword ptr ds:[0x86af90]
        sub ecx, eax
        lea ecx, dword ptr [ecx + edx*1 - 0x14]
        push ecx
        lea ecx, dword ptr [eax + 0x14]
        push ecx
        push eax
        call dword ptr [crt_memmove_54dd80]
        mov eax, dword ptr [ebp + 0x8]
        add esp, 0xc
        dec dword ptr ds:[0x86af94]
        cmp eax, dword ptr ds:[0x86af90]
        jbe L_554a5e
        sub dword ptr [ebp + 0x8], 0x14
    L_554a5e:
        mov eax, dword ptr ds:[0x86af98]
        mov dword ptr ds:[0x86af8c], eax
    L_554a68:
        mov eax, dword ptr [ebp + 0x8]
        mov dword ptr ds:[0x86af88], edi
        mov dword ptr ds:[0x86af90], eax
    L_554a76:
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
RE_HOOK(0x554752, crt_fn_554752, "55 8b ec 83 ec 10");

// Small-Block anfordern: Größe samt Kopf auf 16 Byte runden, ab dem Suchzeiger 0x86af8c eine Region mit passender
// Freiliste suchen (Bitmasken), sonst eine Region mit freier Gruppe, sonst neue Region (0x554d84) und Gruppe
// (0x554e35). Block aus der Freiliste lösen, teilen, Kopf und Belegungsbits setzen, Zeiger hinter dem Kopf liefern.
// FUNCTION: STTA 0x554a7b
__declspec(naked) void* __cdecl crt_fn_554a7b(size_t /*size*/) {
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x14
        mov eax, dword ptr ds:[0x86af94]
        mov edx, dword ptr ds:[0x86af98]
        push ebx
        push esi
        lea eax, dword ptr [eax + eax*4]
        push edi
        lea edi, dword ptr [edx + eax*4]
        mov eax, dword ptr [ebp + 0x8]
        mov dword ptr [ebp - 0x4], edi
        lea ecx, dword ptr [eax + 0x17]
        and ecx, 0xfffffff0
        mov dword ptr [ebp - 0x10], ecx
        sar ecx, 0x4
        dec ecx
        cmp ecx, 0x20
        jge L_554abb
        or esi, 0xffffffff
        shr esi, cl
        or dword ptr [ebp - 0x8], 0xffffffff
        mov dword ptr [ebp - 0xc], esi
        jmp L_554acb
    L_554abb:
        add ecx, -0x20
        or eax, 0xffffffff
        xor esi, esi
        shr eax, cl
        mov dword ptr [ebp - 0xc], esi
        mov dword ptr [ebp - 0x8], eax
    L_554acb:
        mov eax, dword ptr ds:[0x86af8c]
        mov ebx, eax
        cmp ebx, edi
        mov dword ptr [ebp + 0x8], ebx
        jnc L_554af2
    L_554ad9:
        mov ecx, dword ptr [ebx + 0x4]
        mov edi, dword ptr [ebx]
        and ecx, dword ptr [ebp - 0x8]
        and edi, esi
        or ecx, edi
        jnz L_554af2
        add ebx, 0x14
        cmp ebx, dword ptr [ebp - 0x4]
        mov dword ptr [ebp + 0x8], ebx
        jc L_554ad9
    L_554af2:
        cmp ebx, dword ptr [ebp - 0x4]
        jnz L_554b70
        mov ebx, edx
    L_554af9:
        cmp ebx, eax
        mov dword ptr [ebp + 0x8], ebx
        jnc L_554b15
        mov ecx, dword ptr [ebx + 0x4]
        mov edi, dword ptr [ebx]
        and ecx, dword ptr [ebp - 0x8]
        and edi, esi
        or ecx, edi
        jnz L_554b13
        add ebx, 0x14
        jmp L_554af9
    L_554b13:
        cmp ebx, eax
    L_554b15:
        jnz L_554b70
    L_554b17:
        cmp ebx, dword ptr [ebp - 0x4]
        jnc L_554b2d
        cmp dword ptr [ebx + 0x8], 0x0
        jnz L_554b2a
        add ebx, 0x14
        mov dword ptr [ebp + 0x8], ebx
        jmp L_554b17
    L_554b2a:
        cmp ebx, dword ptr [ebp - 0x4]
    L_554b2d:
        jnz L_554b55
        mov ebx, edx
    L_554b31:
        cmp ebx, eax
        mov dword ptr [ebp + 0x8], ebx
        jnc L_554b45
        cmp dword ptr [ebx + 0x8], 0x0
        jnz L_554b43
        add ebx, 0x14
        jmp L_554b31
    L_554b43:
        cmp ebx, eax
    L_554b45:
        jnz L_554b55
        call crt_sbh_new_region_554d84
        mov ebx, eax
        test ebx, ebx
        mov dword ptr [ebp + 0x8], ebx
        jz L_554b69
    L_554b55:
        push ebx
        call crt_sbh_new_group_554e35
        pop ecx
        mov ecx, dword ptr [ebx + 0x10]
        mov dword ptr [ecx], eax
        mov eax, dword ptr [ebx + 0x10]
        cmp dword ptr [eax], -0x1
        jnz L_554b70
    L_554b69:
        xor eax, eax
        jmp L_554d7f
    L_554b70:
        mov dword ptr ds:[0x86af8c], ebx
        mov eax, dword ptr [ebx + 0x10]
        mov edx, dword ptr [eax]
        cmp edx, -0x1
        mov dword ptr [ebp - 0x4], edx
        jz L_554b97
        mov ecx, dword ptr [eax + edx*4 + 0xc4]
        mov edi, dword ptr [eax + edx*4 + 0x44]
        and ecx, dword ptr [ebp - 0x8]
        and edi, esi
        or ecx, edi
        jnz L_554bce
    L_554b97:
        mov edx, dword ptr [eax + 0xc4]
        mov esi, dword ptr [eax + 0x44]
        and edx, dword ptr [ebp - 0x8]
        and esi, dword ptr [ebp - 0xc]
        and dword ptr [ebp - 0x4], 0x0
        lea ecx, dword ptr [eax + 0x44]
        or edx, esi
        mov esi, dword ptr [ebp - 0xc]
        jnz L_554bcb
    L_554bb4:
        mov edx, dword ptr [ecx + 0x84]
        inc dword ptr [ebp - 0x4]
        and edx, dword ptr [ebp - 0x8]
        add ecx, 0x4
        mov edi, esi
        and edi, dword ptr [ecx]
        or edx, edi
        jz L_554bb4
    L_554bcb:
        mov edx, dword ptr [ebp - 0x4]
    L_554bce:
        mov ecx, edx
        xor edi, edi
        imul ecx, ecx, 0x204
        lea ecx, dword ptr [ecx + eax*1 + 0x144]
        mov dword ptr [ebp - 0xc], ecx
        mov ecx, dword ptr [eax + edx*4 + 0x44]
        and ecx, esi
        jnz L_554bf7
        mov ecx, dword ptr [eax + edx*4 + 0xc4]
        push 0x20
        and ecx, dword ptr [ebp - 0x8]
        pop edi
    L_554bf7:
        test ecx, ecx
        jl L_554c00
        shl ecx, 0x1
        inc edi
        jmp L_554bf7
    L_554c00:
        mov ecx, dword ptr [ebp - 0xc]
        mov edx, dword ptr [ecx + edi*8 + 0x4]
        mov ecx, dword ptr [edx]
        sub ecx, dword ptr [ebp - 0x10]
        mov esi, ecx
        mov dword ptr [ebp - 0x8], ecx
        sar esi, 0x4
        dec esi
        cmp esi, 0x3f
        jle L_554c1d
        push 0x3f
        pop esi
    L_554c1d:
        cmp esi, edi
        jz L_554d32
        mov ecx, dword ptr [edx + 0x4]
        cmp ecx, dword ptr [edx + 0x8]
        jnz L_554c8e
        cmp edi, 0x20
        jge L_554c5d
        mov ebx, 0x80000000
        mov ecx, edi
        shr ebx, cl
        mov ecx, dword ptr [ebp - 0x4]
        lea edi, dword ptr [eax + edi*1 + 0x4]
        not ebx
        mov dword ptr [ebp - 0x14], ebx
        and ebx, dword ptr [eax + ecx*4 + 0x44]
        mov dword ptr [eax + ecx*4 + 0x44], ebx
        dec byte ptr [edi]
        jnz L_554c8b
        mov ebx, dword ptr [ebp + 0x8]
        mov ecx, dword ptr [ebp - 0x14]
        and dword ptr [ebx], ecx
        jmp L_554c8e
    L_554c5d:
        lea ecx, dword ptr [edi - 0x20]
        mov ebx, 0x80000000
        shr ebx, cl
        mov ecx, dword ptr [ebp - 0x4]
        lea edi, dword ptr [eax + edi*1 + 0x4]
        lea ecx, dword ptr [eax + ecx*4 + 0xc4]
        not ebx
        and dword ptr [ecx], ebx
        dec byte ptr [edi]
        mov dword ptr [ebp - 0x14], ebx
        jnz L_554c8b
        mov ebx, dword ptr [ebp + 0x8]
        mov ecx, dword ptr [ebp - 0x14]
        and dword ptr [ebx + 0x4], ecx
        jmp L_554c8e
    L_554c8b:
        mov ebx, dword ptr [ebp + 0x8]
    L_554c8e:
        mov ecx, dword ptr [edx + 0x8]
        mov edi, dword ptr [edx + 0x4]
        cmp dword ptr [ebp - 0x8], 0x0
        mov dword ptr [ecx + 0x4], edi
        mov ecx, dword ptr [edx + 0x4]
        mov edi, dword ptr [edx + 0x8]
        mov dword ptr [ecx + 0x8], edi
        jz L_554d3e
        mov ecx, dword ptr [ebp - 0xc]
        mov edi, dword ptr [ecx + esi*8 + 0x4]
        lea ecx, dword ptr [ecx + esi*8]
        mov dword ptr [edx + 0x4], edi
        mov dword ptr [edx + 0x8], ecx
        mov dword ptr [ecx + 0x4], edx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [edx + 0x4]
        cmp ecx, dword ptr [edx + 0x8]
        jnz L_554d2f
        mov cl, byte ptr [esi + eax*1 + 0x4]
        cmp esi, 0x20
        mov byte ptr [ebp + 0xb], cl
        jge L_554d00
        inc cl
        cmp byte ptr [ebp + 0xb], 0x0
        mov byte ptr [esi + eax*1 + 0x4], cl
        jnz L_554cee
        mov edi, 0x80000000
        mov ecx, esi
        shr edi, cl
        or dword ptr [ebx], edi
    L_554cee:
        mov edi, 0x80000000
        mov ecx, esi
        shr edi, cl
        mov ecx, dword ptr [ebp - 0x4]
        or dword ptr [eax + ecx*4 + 0x44], edi
        jmp L_554d2f
    L_554d00:
        inc cl
        cmp byte ptr [ebp + 0xb], 0x0
        mov byte ptr [esi + eax*1 + 0x4], cl
        jnz L_554d19
        lea ecx, dword ptr [esi - 0x20]
        mov edi, 0x80000000
        shr edi, cl
        or dword ptr [ebx + 0x4], edi
    L_554d19:
        mov ecx, dword ptr [ebp - 0x4]
        lea edi, dword ptr [eax + ecx*4 + 0xc4]
        lea ecx, dword ptr [esi - 0x20]
        mov esi, 0x80000000
        shr esi, cl
        or dword ptr [edi], esi
    L_554d2f:
        mov ecx, dword ptr [ebp - 0x8]
    L_554d32:
        test ecx, ecx
        jz L_554d41
        mov dword ptr [edx], ecx
        mov dword ptr [ecx + edx*1 - 0x4], ecx
        jmp L_554d41
    L_554d3e:
        mov ecx, dword ptr [ebp - 0x8]
    L_554d41:
        mov esi, dword ptr [ebp - 0x10]
        add edx, ecx
        lea ecx, dword ptr [esi + 0x1]
        mov dword ptr [edx], ecx
        mov dword ptr [edx + esi*1 - 0x4], ecx
        mov esi, dword ptr [ebp - 0xc]
        mov ecx, dword ptr [esi]
        test ecx, ecx
        lea edi, dword ptr [ecx + 0x1]
        mov dword ptr [esi], edi
        jnz L_554d77
        cmp ebx, dword ptr ds:[0x86af90]
        jnz L_554d77
        mov ecx, dword ptr [ebp - 0x4]
        cmp ecx, dword ptr ds:[0x86af88]
        jnz L_554d77
        and dword ptr ds:[0x86af90], 0x0
    L_554d77:
        mov ecx, dword ptr [ebp - 0x4]
        mov dword ptr [eax], ecx
        lea eax, dword ptr [edx + 0x4]
    L_554d7f:
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
RE_HOOK(0x554a7b, crt_fn_554a7b, "55 8b ec 83 ec 14");

// Neue Small-Block-Region: ist die Tabelle voll (0x86af94 == 0x86af84), per HeapReAlloc um 16 Einträge vergrößern.
// Dann Kopf mit 0x41c4 Byte (HeapAlloc, genullt) und 1 MB Adressraum (VirtualAlloc MEM_RESERVE) holen, Eintrag
// füllen, Zähler erhöhen und den Eintrag liefern; bei Fehler den Kopf zurückgeben und 0.
// FUNCTION: STTA 0x554d84
__declspec(naked) void* __cdecl crt_sbh_new_region_554d84() {
    __asm {
        mov eax, dword ptr ds:[0x86af94]
        mov ecx, dword ptr ds:[0x86af84]
        push esi
        push edi
        xor edi, edi
        cmp eax, ecx
        jnz L_554dc7
        lea eax, dword ptr [ecx + ecx*4 + 0x50]
        shl eax, 0x2
        push eax
        push dword ptr ds:[0x86af98]
        push edi
        push dword ptr ds:[0x86afa0]
        call dword ptr ds:[0x55c134]
        cmp eax, edi
        jz L_554e17
        add dword ptr ds:[0x86af84], 0x10
        mov dword ptr ds:[0x86af98], eax
        mov eax, dword ptr ds:[0x86af94]
    L_554dc7:
        mov ecx, dword ptr ds:[0x86af98]
        push 0x41c4
        push 0x8
        lea eax, dword ptr [eax + eax*4]
        push dword ptr ds:[0x86afa0]
        lea esi, dword ptr [ecx + eax*4]
        call dword ptr ds:[0x55c11c]
        cmp eax, edi
        mov dword ptr [esi + 0x10], eax
        jz L_554e17
        push 0x4
        push 0x2000
        push 0x100000
        push edi
        call dword ptr ds:[0x55c124]
        cmp eax, edi
        mov dword ptr [esi + 0xc], eax
        jnz L_554e1b
        push dword ptr [esi + 0x10]
        push edi
        push dword ptr ds:[0x86afa0]
        call dword ptr ds:[0x55c118]
    L_554e17:
        xor eax, eax
        jmp L_554e32
    L_554e1b:
        or dword ptr [esi + 0x8], 0xffffffff
        mov dword ptr [esi], edi
        mov dword ptr [esi + 0x4], edi
        inc dword ptr ds:[0x86af94]
        mov eax, dword ptr [esi + 0x10]
        or dword ptr [eax], 0xffffffff
        mov eax, esi
    L_554e32:
        pop edi
        pop esi
        ret
    }
}
RE_HOOK(0x554d84, crt_sbh_new_region_554d84, "a1 94 af 86 00 8b 0d 84 af 86 00");

// Erste freie Gruppe einer Region (höchstes gesetztes Bit in [region+8]) einrichten: 63 leere Freilisten, 32 KB per
// VirtualAlloc (MEM_COMMIT) festlegen, die acht Seiten als je einen freien Block verketten, Bits nachführen.
// Liefert die Gruppennummer, -1 wenn VirtualAlloc scheitert.
// FUNCTION: STTA 0x554e35
__declspec(naked) int __cdecl crt_sbh_new_group_554e35(void* /*region*/) {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        mov ecx, dword ptr [ebp + 0x8]
        push ebx
        push esi
        push edi
        mov esi, dword ptr [ecx + 0x10]
        mov eax, dword ptr [ecx + 0x8]
        xor ebx, ebx
    L_554e47:
        test eax, eax
        jl L_554e50
        shl eax, 0x1
        inc ebx
        jmp L_554e47
    L_554e50:
        mov eax, ebx
        push 0x3f
        imul eax, eax, 0x204
        pop edx
        lea eax, dword ptr [eax + esi*1 + 0x144]
        mov dword ptr [ebp - 0x4], eax
    L_554e65:
        mov dword ptr [eax + 0x8], eax
        mov dword ptr [eax + 0x4], eax
        add eax, 0x8
        dec edx
        jnz L_554e65
        mov edi, ebx
        push 0x4
        shl edi, 0xf
        add edi, dword ptr [ecx + 0xc]
        push 0x1000
        push 0x8000
        push edi
        call dword ptr ds:[0x55c124]
        test eax, eax
        jnz L_554e98
        or eax, 0xffffffff
        jmp L_554f2b
    L_554e98:
        lea edx, dword ptr [edi + 0x7000]
        cmp edi, edx
        ja L_554ede
        lea eax, dword ptr [edi + 0x10]
    L_554ea5:
        or dword ptr [eax - 0x8], 0xffffffff
        or dword ptr [eax + 0xfec], 0xffffffff
        lea ecx, dword ptr [eax + 0xffc]
        mov dword ptr [eax - 0x4], 0xff0
        mov dword ptr [eax], ecx
        lea ecx, dword ptr [eax - 0x1004]
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [eax + 0xfe8], 0xff0
        add eax, 0x1000
        lea ecx, dword ptr [eax - 0x10]
        cmp ecx, edx
        jbe L_554ea5
    L_554ede:
        mov eax, dword ptr [ebp - 0x4]
        lea ecx, dword ptr [edi + 0xc]
        add eax, 0x1f8
        push 0x1
        pop edi
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [ecx + 0x8], eax
        lea ecx, dword ptr [edx + 0xc]
        mov dword ptr [eax + 0x8], ecx
        mov dword ptr [ecx + 0x4], eax
        and dword ptr [esi + ebx*4 + 0x44], 0x0
        mov dword ptr [esi + ebx*4 + 0xc4], edi
        mov al, byte ptr [esi + 0x43]
        mov cl, al
        inc cl
        test al, al
        mov eax, dword ptr [ebp + 0x8]
        mov byte ptr [esi + 0x43], cl
        jnz L_554f1b
        or dword ptr [eax + 0x4], edi
    L_554f1b:
        mov edx, 0x80000000
        mov ecx, ebx
        shr edx, cl
        not edx
        and dword ptr [eax + 0x8], edx
        mov eax, ebx
    L_554f2b:
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
RE_HOOK(0x554e35, crt_sbh_new_group_554e35, "55 8b ec 51 8b 4d 08");
