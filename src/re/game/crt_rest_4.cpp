// CRT-Rest der Exe aus 0x555700 bis 0x55c000, 1:1 aus der Disassembly, Beleg ghidra/dump.py <adresse>.
// Naked asm Befehl für Befehl (mit cl übersetzt und gegen die Exe verglichen; abweichend nur DS-Präfix, Aufrufe über
// re::orig-Zeiger und Sprunglängen). Der Hook ist ein JMP, der Nachbau sieht denselben Stapel und dieselben Register.
// Nicht enthalten: das Fragment 0x558e5d (nicht in diesem Paket).
#include "re.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

// C4733 (FS:0 im Inline-asm): Der Rahmen registriert den Exe-Handler 0x554460 wie das Original, kein Handler dieser
// DLL.
#pragma warning(disable : 4733)

namespace {
auto* const crt_strnlen_55345f = re::orig<int __cdecl(const unsigned char*, int)>(0x55345f);
auto* const fn_54e710 = re::orig<void __cdecl()>(0x54e710);          // Stapelprobe, Größe in EAX, verschiebt ESP
auto* const crt_malloc = re::orig<void* __cdecl(size_t)>(0x54ec79);  // malloc der Exe-CRT
auto* const fn_54ed2b = re::orig<int __cdecl(void*)>(0x54ed2b);      // free der Exe-CRT
auto* const crt_fn_554727 = re::orig<void* __cdecl(void*)>(0x554727);
auto* const crt_fn_554f30 = re::orig<int __cdecl(void*, void*, size_t)>(0x554f30);
auto* const crt_fn_554a7b = re::orig<void* __cdecl(size_t)>(0x554a7b);
auto* const crt_memmove_5517a0 = re::orig<void* __cdecl(void*, const void*, size_t)>(0x5517a0);
auto* const crt_fn_554752 = re::orig<void __cdecl(void*, void*)>(0x554752);
auto* const crt_call_new_handler_5546c4 = re::orig<int __cdecl(size_t)>(0x5546c4);
auto* const crt_fn_555482 = re::orig<uint8_t* __cdecl(void*, void**, void**)>(0x555482);
auto* const crt_fn_55551e = re::orig<void* __cdecl(size_t)>(0x55551e);
auto* const crt_fn_5554d9 = re::orig<void __cdecl(void*, void*, uint8_t*)>(0x5554d9);
auto* const crt_nlg_notify1_554435 =
    re::orig<void __cdecl()>(0x554435);  // Notify-Haken für den Debugger, Register-Konvention
auto* const crt_abort = re::orig<void __cdecl()>(0x54ed94);
}  // namespace

// Sucht in einer Heap-Seite p (Zeiger p+0, Rest p+4, Ende p+0xf8) eine freie Folge von n Einheiten (Nullbytes) und
// belegt sie (Längenbyte n), zuerst ab dem gemerkten Zeiger, dann ab p+8; zweites Argument begrenzt die Suche.
// Rückgabe: Adresse des Blocks (Seite + 16 * (Index des Längenbytes + 8)), 0 wenn nichts passt. Aufrufer 0x55551e.
// FUNCTION: STTA 0x555726
__declspec(naked) int __cdecl crt_heap_page_alloc_555726(void* /*page*/, unsigned /*limit*/, unsigned /*n*/) {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        mov ecx, dword ptr [ebp + 0x8]
        mov edx, dword ptr [ebp + 0x10]
        push ebx
        push esi
        mov esi, dword ptr [ecx + 0x4]
        push edi
        mov edi, dword ptr [ecx]
        lea ebx, dword ptr [ecx + 0xf8]
        cmp esi, edx
        mov dword ptr [ebp - 0x4], edi
        mov eax, edi
        mov dword ptr [ebp + 0x8], ebx
        jc L_55576b
        lea eax, dword ptr [edi + edx*1]
        mov byte ptr [edi], dl
        cmp eax, ebx
        jnc L_55575a
        add dword ptr [ecx], edx
        sub dword ptr [ecx + 0x4], edx
        jmp L_555763
    L_55575a:
        and dword ptr [ecx + 0x4], 0x0
        lea eax, dword ptr [ecx + 0x8]
        mov dword ptr [ecx], eax
    L_555763:
        lea eax, dword ptr [edi + 0x8]
        jmp L_555839
    L_55576b:
        add esi, edi
        cmp byte ptr [esi], 0x0
        jz L_555774
        mov eax, esi
    L_555774:
        lea esi, dword ptr [eax + edx*1]
        cmp esi, ebx
        jnc L_5557be
    L_55577b:
        mov bl, byte ptr [eax]
        test bl, bl
        jnz L_5557b1
        push 0x1
        lea ebx, dword ptr [eax + 0x1]
        pop esi
    L_555787:
        cmp byte ptr [ebx], 0x0
        jnz L_555790
        inc ebx
        inc esi
        jmp L_555787
    L_555790:
        cmp esi, edx
        jnc L_5557e2
        cmp eax, dword ptr [ebp - 0x4]
        jnz L_55579e
        mov dword ptr [ecx + 0x4], esi
        jmp L_5557aa
    L_55579e:
        sub dword ptr [ebp + 0xc], esi
        cmp dword ptr [ebp + 0xc], edx
        jc L_555843
    L_5557aa:
        mov edi, dword ptr [ebp - 0x4]
        mov eax, ebx
        jmp L_5557b6
    L_5557b1:
        movzx esi, bl
        add eax, esi
    L_5557b6:
        lea esi, dword ptr [eax + edx*1]
        cmp esi, dword ptr [ebp + 0x8]
        jc L_55577b
    L_5557be:
        lea esi, dword ptr [ecx + 0x8]
    L_5557c1:
        cmp esi, edi
        jnc L_555843
        lea eax, dword ptr [esi + edx*1]
        cmp eax, dword ptr [ebp + 0x8]
        jnc L_555843
        mov al, byte ptr [esi]
        test al, al
        jnz L_555813
        push 0x1
        lea ebx, dword ptr [esi + 0x1]
        pop eax
    L_5557d9:
        cmp byte ptr [ebx], 0x0
        jnz L_555803
        inc ebx
        inc eax
        jmp L_5557d9
    L_5557e2:
        lea ebx, dword ptr [eax + edx*1]
        cmp ebx, dword ptr [ebp + 0x8]
        jnc L_5557f3
        sub esi, edx
        mov dword ptr [ecx], ebx
        mov dword ptr [ecx + 0x4], esi
        jmp L_5557fc
    L_5557f3:
        and dword ptr [ecx + 0x4], 0x0
        lea esi, dword ptr [ecx + 0x8]
        mov dword ptr [ecx], esi
    L_5557fc:
        mov byte ptr [eax], dl
        add eax, 0x8
        jmp L_555839
    L_555803:
        cmp eax, edx
        jnc L_55581a
        sub dword ptr [ebp + 0xc], eax
        cmp dword ptr [ebp + 0xc], edx
        jc L_555843
        mov esi, ebx
        jmp L_5557c1
    L_555813:
        movzx eax, al
        add esi, eax
        jmp L_5557c1
    L_55581a:
        lea ebx, dword ptr [esi + edx*1]
        cmp ebx, dword ptr [ebp + 0x8]
        jnc L_55582b
        sub eax, edx
        mov dword ptr [ecx], ebx
        mov dword ptr [ecx + 0x4], eax
        jmp L_555834
    L_55582b:
        and dword ptr [ecx + 0x4], 0x0
        lea eax, dword ptr [ecx + 0x8]
        mov dword ptr [ecx], eax
    L_555834:
        mov byte ptr [esi], dl
        lea eax, dword ptr [esi + 0x8]
    L_555839:
        imul ecx, ecx, 0xf
        shl eax, 0x4
        sub eax, ecx
        jmp L_555845
    L_555843:
        xor eax, eax
    L_555845:
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
RE_HOOK(0x555726, crt_heap_page_alloc_555726, "55 8b ec 51 8b 4d 08");

// Ändert die Länge eines Blocks in einer Heap-Seite auf n Einheiten: verkleinern immer, vergrößern nur, wenn die
// folgenden Einheiten frei sind; passt den Zähler im Regionseintrag und den gemerkten Zeiger der Seite an.
// Rückgabe 1 bei Erfolg, sonst 0. Aufrufer realloc 0x559692.
// FUNCTION: STTA 0x55584a
__declspec(naked) int __cdecl crt_fn_55584a(void* /*region*/, void* /*page*/, uint8_t* /*block*/, unsigned /*n*/) {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        mov edx, dword ptr [ebp + 0x10]
        push ebx
        mov ebx, dword ptr [ebp + 0xc]
        push esi
        movzx ecx, byte ptr [edx]
        push edi
        mov edi, dword ptr [ebp + 0x8]
        and dword ptr [ebp - 0x4], 0x0
        mov eax, ebx
        sub eax, dword ptr [edi + 0x10]
        sar eax, 0xc
        cmp ecx, dword ptr [ebp + 0x14]
        lea edi, dword ptr [edi + eax*8 + 0x18]
        jbe L_555884
        mov eax, dword ptr [ebp + 0x14]
        sub ecx, eax
        mov byte ptr [edx], al
        add dword ptr [edi], ecx
        mov dword ptr [edi + 0x4], 0xf1
        jmp L_5558e4
    L_555884:
        jnc L_5558eb
        mov eax, dword ptr [ebp + 0x14]
        lea esi, dword ptr [edx + eax*1]
        lea eax, dword ptr [ebx + 0xf8]
        cmp esi, eax
        ja L_5558eb
        lea eax, dword ptr [ecx + edx*1]
    L_555899:
        cmp eax, esi
        jnc L_5558a7
        cmp byte ptr [eax], 0x0
        jnz L_5558a5
        inc eax
        jmp L_555899
    L_5558a5:
        cmp eax, esi
    L_5558a7:
        jnz L_5558eb
        mov al, byte ptr [ebp + 0x14]
        mov byte ptr [edx], al
        mov eax, dword ptr [ebx]
        cmp edx, eax
        ja L_5558df
        cmp esi, eax
        jbe L_5558df
        lea eax, dword ptr [ebx + 0xf8]
        cmp esi, eax
        jnc L_5558d6
        xor eax, eax
        mov dword ptr [ebx], esi
        cmp byte ptr [esi], al
        jnz L_5558d1
    L_5558ca:
        inc eax
        cmp byte ptr [esi + eax*1], 0x0
        jz L_5558ca
    L_5558d1:
        mov dword ptr [ebx + 0x4], eax
        jmp L_5558df
    L_5558d6:
        and dword ptr [ebx + 0x4], 0x0
        lea eax, dword ptr [ebx + 0x8]
        mov dword ptr [ebx], eax
    L_5558df:
        sub ecx, dword ptr [ebp + 0x14]
        add dword ptr [edi], ecx
    L_5558e4:
        mov dword ptr [ebp - 0x4], 0x1
    L_5558eb:
        mov eax, dword ptr [ebp - 0x4]
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
RE_HOOK(0x55584a, crt_fn_55584a, "55 8b ec 51 8b 55 10");

// Locale-Hülle um CompareString: stellt beim ersten Aufruf fest, ob CompareStringW geht (0x5cacdc = 1) oder nur
// CompareStringA (= 2). Im W-Fall beide Zeichenketten per MultiByteToWideChar in Puffer auf dem Stapel (0x54e710)
// umwandeln; leere Zeichenketten über GetCPInfo und Lead-Byte-Bereiche entscheiden. Rückgabe wie CompareString.
// SEH-Rahmen mit Handler 0x554460 und Scope-Tabelle 0x55d038 (Direktwerte bleiben Exe-Adressen). Die Tabelle zeigt
// auf Filter/Handler 0x559386/0x55938a und 0x5593f5/0x5593f9 im Original; die laufen bei einer Ausnahme dort und
// springen in den Originalrest ab 0x55939c bzw. 0x559407 (Originalbytes ab +5 unverändert). Darum fehlen sie hier.
// FUNCTION: STTA 0x5591cf
__declspec(naked) int __cdecl fn_5591cf(int /*lcid*/, int /*flags*/, const unsigned char* /*a*/, int /*na*/,
                                        const unsigned char* /*b*/, int /*nb*/, int /*cp*/) {
    __asm {
        push ebp
        mov ebp, esp
        push -0x1
        push 0x55d038
        push 0x554460
        mov eax, fs:[0x0]
        push eax
        mov dword ptr fs:[0x0], esp
        sub esp, 0x30
        push ebx
        push esi
        push edi
        mov dword ptr [ebp - 0x18], esp
        xor ebx, ebx
        cmp dword ptr ds:[0x5cacdc], ebx
        push 0x1
        pop edi
        jnz L_559242
        push edi
        mov eax, 0x55cba4
        push eax
        push edi
        push eax
        push ebx
        push ebx
        call dword ptr ds:[0x55c140]
        test eax, eax
        jz L_55921f
        mov dword ptr ds:[0x5cacdc], edi
        jmp L_559242
    L_55921f:
        push edi
        mov eax, 0x55cba0
        push eax
        push edi
        push eax
        push ebx
        push ebx
        call dword ptr ds:[0x55c144]
        test eax, eax
        jz L_559438
        mov dword ptr ds:[0x5cacdc], 0x2
    L_559242:
        mov esi, dword ptr [ebp + 0x14]
        cmp esi, ebx
        jle L_559259
        push esi
        push dword ptr [ebp + 0x10]
        call dword ptr [crt_strnlen_55345f]
        pop ecx
        pop ecx
        mov esi, eax
        mov dword ptr [ebp + 0x14], esi
    L_559259:
        cmp dword ptr [ebp + 0x1c], ebx
        jle L_55926e
        push dword ptr [ebp + 0x1c]
        push dword ptr [ebp + 0x18]
        call dword ptr [crt_strnlen_55345f]
        pop ecx
        pop ecx
        mov dword ptr [ebp + 0x1c], eax
    L_55926e:
        mov eax, dword ptr ds:[0x5cacdc]
        cmp eax, 0x2
        jnz L_559293
        push dword ptr [ebp + 0x1c]
        push dword ptr [ebp + 0x18]
        push esi
        push dword ptr [ebp + 0x10]
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        call dword ptr ds:[0x55c144]
        jmp L_55943a
    L_559293:
        cmp eax, edi
        jnz L_559438
        cmp dword ptr [ebp + 0x20], ebx
        jnz L_5592a8
        mov eax, dword ptr ds:[0x5caa58]
        mov dword ptr [ebp + 0x20], eax
    L_5592a8:
        cmp esi, ebx
        jz L_5592b5
        cmp dword ptr [ebp + 0x1c], ebx
        jnz L_55934d
    L_5592b5:
        cmp esi, dword ptr [ebp + 0x1c]
        jnz L_5592c2
    L_5592ba:
        push 0x2
    L_5592bc:
        pop eax
        jmp L_55943a
    L_5592c2:
        cmp dword ptr [ebp + 0x1c], edi
        jle L_5592ce
    L_5592c7:
        mov eax, edi
        jmp L_55943a
    L_5592ce:
        cmp esi, edi
        jg L_559313
        lea eax, dword ptr [ebp - 0x3c]
        push eax
        push dword ptr [ebp + 0x20]
        call dword ptr ds:[0x55c0d8]
        test eax, eax
        jz L_559438
        cmp esi, ebx
        jle L_559317
        cmp dword ptr [ebp - 0x3c], 0x2
        jc L_559313
        lea eax, dword ptr [ebp - 0x36]
        cmp byte ptr [ebp - 0x36], bl
        jz L_559313
    L_5592f9:
        mov dl, byte ptr [eax + 0x1]
        cmp dl, bl
        jz L_559313
        mov ecx, dword ptr [ebp + 0x10]
        mov cl, byte ptr [ecx]
        cmp cl, byte ptr [eax]
        jc L_55930d
        cmp cl, dl
        jbe L_5592ba
    L_55930d:
        inc eax
        inc eax
        cmp byte ptr [eax], bl
        jnz L_5592f9
    L_559313:
        push 0x3
        jmp L_5592bc
    L_559317:
        cmp dword ptr [ebp + 0x1c], ebx
        jle L_55934d
        cmp dword ptr [ebp - 0x3c], 0x2
        jc L_5592c7
        lea eax, dword ptr [ebp - 0x36]
        cmp byte ptr [ebp - 0x36], bl
        jz L_5592c7
    L_55932a:
        mov dl, byte ptr [eax + 0x1]
        cmp dl, bl
        jz L_5592c7
        mov ecx, dword ptr [ebp + 0x18]
        mov cl, byte ptr [ecx]
        cmp cl, byte ptr [eax]
        jc L_559342
        cmp cl, dl
        jbe L_5592ba
    L_559342:
        inc eax
        inc eax
        cmp byte ptr [eax], bl
        jnz L_55932a
        jmp L_5592c7
    L_55934d:
        push ebx
        push ebx
        push esi
        push dword ptr [ebp + 0x10]
        push 0x9
        push dword ptr [ebp + 0x20]
        call dword ptr ds:[0x55c15c]
        mov dword ptr [ebp - 0x1c], eax
        cmp eax, ebx
        jz L_559438
        mov dword ptr [ebp - 0x4], ebx
        add eax, eax
        add eax, 0x3
        and al, 0xfc
        call dword ptr [fn_54e710]
        mov dword ptr [ebp - 0x18], esp
        mov eax, esp
        mov dword ptr [ebp - 0x24], eax
        or dword ptr [ebp - 0x4], 0xffffffff
        jmp L_55939c
    L_55939c:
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
RE_HOOK(0x5591cf, fn_5591cf, "55 8b ec 6a ff 68 38 d0 55 00");

// realloc der Exe-CRT: ohne Zeiger malloc, mit Größe 0 free. Sonst je Heap-Modus (0x86afa4): 3 und 2 versuchen
// erst im Block selbst zu wachsen (0x554f30 bzw. 0x55584a), dann neuen Block anlegen, kopieren, alten freigeben,
// sonst HeapAlloc/HeapReAlloc auf 0x86afa0; bei Fehlschlag Neuversuch über den new-Handler 0x5546c4, wenn 0x5cab90.
// FUNCTION: STTA 0x559692
__declspec(naked) void* __cdecl crt_realloc_559692(void* /*p*/, size_t /*size*/) {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        cmp dword ptr [ebp + 0x8], 0x0
        push ebx
        push esi
        push edi
        jnz L_5596ad
        push dword ptr [ebp + 0xc]
        call dword ptr [crt_malloc]
        pop ecx
        jmp L_55992d
    L_5596ad:
        mov esi, dword ptr [ebp + 0xc]
        test esi, esi
        jnz L_5596c2
        push dword ptr [ebp + 0x8]
        call dword ptr [fn_54ed2b]
        pop ecx
        jmp L_55992b
    L_5596c2:
        mov eax, dword ptr ds:[0x86afa4]
        cmp eax, 0x3
        jnz L_5597d2
    L_5596d0:
        xor edi, edi
        cmp esi, -0x20
        ja L_5597ae
        push dword ptr [ebp + 0x8]
        call dword ptr [crt_fn_554727]
        mov ebx, eax
        pop ecx
        test ebx, ebx
        jz L_559789
        cmp esi, dword ptr ds:[0x86af9c]
        ja L_559742
        mov edi, dword ptr [ebp + 0x8]
        push esi
        push edi
        push ebx
        call dword ptr [crt_fn_554f30]
        add esp, 0xc
        test eax, eax
        jnz L_55973e
        push esi
        call dword ptr [crt_fn_554a7b]
        mov edi, eax
        pop ecx
        test edi, edi
        jz L_559742
        mov ebx, dword ptr [ebp + 0x8]
        mov eax, dword ptr [ebx - 0x4]
        dec eax
        cmp eax, esi
        jc L_559722
        mov eax, esi
    L_559722:
        push eax
        push ebx
        push edi
        call dword ptr [crt_memmove_5517a0]
        push ebx
        call dword ptr [crt_fn_554727]
        push dword ptr [ebp + 0x8]
        mov ebx, eax
        push ebx
        call dword ptr [crt_fn_554752]
        add esp, 0x18
    L_55973e:
        test edi, edi
        jnz L_559785
    L_559742:
        test esi, esi
        jnz L_559749
        push 0x1
        pop esi
    L_559749:
        add esi, 0xf
        and esi, 0xfffffff0
        push esi
        push 0x0
        push dword ptr ds:[0x86afa0]
        call dword ptr ds:[0x55c11c]
        mov edi, eax
        test edi, edi
        jz L_559785
        mov ecx, dword ptr [ebp + 0x8]
        mov eax, dword ptr [ecx - 0x4]
        dec eax
        cmp eax, esi
        jc L_559771
        mov eax, esi
    L_559771:
        push eax
        push ecx
        push edi
        call dword ptr [crt_memmove_5517a0]
        push dword ptr [ebp + 0x8]
        push ebx
        call dword ptr [crt_fn_554752]
        add esp, 0x14
    L_559785:
        test ebx, ebx
        jnz L_5597aa
    L_559789:
        test esi, esi
        jnz L_559790
        push 0x1
        pop esi
    L_559790:
        add esi, 0xf
        and esi, 0xfffffff0
        push esi
        push dword ptr [ebp + 0x8]
        push 0x0
        push dword ptr ds:[0x86afa0]
        call dword ptr ds:[0x55c134]
        mov edi, eax
    L_5597aa:
        test edi, edi
        jnz L_5597cb
    L_5597ae:
        cmp dword ptr ds:[0x5cab90], 0x0
        jz L_5597cb
        push esi
        call dword ptr [crt_call_new_handler_5546c4]
        test eax, eax
        pop ecx
        jnz L_5596d0
        jmp L_55992b
    L_5597cb:
        mov eax, edi
        jmp L_55992d
    L_5597d2:
        cmp eax, 0x2
        jnz L_5598ed
        cmp esi, -0x20
        ja L_5597ef
        test esi, esi
        jbe L_5597ec
        add esi, 0xf
        and esi, 0xfffffff0
        jmp L_5597ef
    L_5597ec:
        push 0x10
        pop esi
    L_5597ef:
        xor edi, edi
        cmp esi, -0x20
        ja L_5598cf
        lea eax, dword ptr [ebp + 0xc]
        push eax
        lea eax, dword ptr [ebp - 0x4]
        push eax
        push dword ptr [ebp + 0x8]
        call dword ptr [crt_fn_555482]
        mov ebx, eax
        add esp, 0xc
        test ebx, ebx
        jz L_5598b3
        cmp esi, dword ptr ds:[0x5affac]
        jnc L_559877
        mov edi, esi
        shr edi, 0x4
        push edi
        push ebx
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp - 0x4]
        call crt_fn_55584a
        add esp, 0x10
        test eax, eax
        jz L_55983d
        mov edi, dword ptr [ebp + 0x8]
        jmp L_55986f
    L_55983d:
        push edi
        call dword ptr [crt_fn_55551e]
        mov edi, eax
        pop ecx
        test edi, edi
        jz L_559877
        movzx eax, byte ptr [ebx]
        shl eax, 0x4
        cmp eax, esi
        jc L_559856
        mov eax, esi
    L_559856:
        push eax
        push dword ptr [ebp + 0x8]
        push edi
        call dword ptr [crt_memmove_5517a0]
        push ebx
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp - 0x4]
        call dword ptr [crt_fn_5554d9]
        add esp, 0x18
    L_55986f:
        test edi, edi
        jnz L_5597cb
    L_559877:
        push esi
        push 0x0
        push dword ptr ds:[0x86afa0]
        call dword ptr ds:[0x55c11c]
        mov edi, eax
        test edi, edi
        jz L_5598cf
        movzx eax, byte ptr [ebx]
        shl eax, 0x4
        cmp eax, esi
        jc L_559898
        mov eax, esi
    L_559898:
        push eax
        push dword ptr [ebp + 0x8]
        push edi
        call dword ptr [crt_memmove_5517a0]
        push ebx
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp - 0x4]
        call dword ptr [crt_fn_5554d9]
        add esp, 0x18
        jmp L_5598c7
    L_5598b3:
        push esi
        push dword ptr [ebp + 0x8]
        push 0x0
        push dword ptr ds:[0x86afa0]
        call dword ptr ds:[0x55c134]
        mov edi, eax
    L_5598c7:
        test edi, edi
        jnz L_5597cb
    L_5598cf:
        cmp dword ptr ds:[0x5cab90], 0x0
        jz L_5597cb
        push esi
        call dword ptr [crt_call_new_handler_5546c4]
        test eax, eax
        pop ecx
        jnz L_5597ef
        jmp L_55992b
    L_5598ed:
        xor eax, eax
        cmp esi, -0x20
        ja L_559917
        test esi, esi
        jnz L_5598fb
        push 0x1
        pop esi
    L_5598fb:
        add esi, 0xf
        and esi, 0xfffffff0
        push esi
        push dword ptr [ebp + 0x8]
        push 0x0
        push dword ptr ds:[0x86afa0]
        call dword ptr ds:[0x55c134]
        test eax, eax
        jnz L_55992d
    L_559917:
        cmp dword ptr ds:[0x5cab90], 0x0
        jz L_55992d
        push esi
        call dword ptr [crt_call_new_handler_5546c4]
        test eax, eax
        pop ecx
        jnz L_5598ed
    L_55992b:
        xor eax, eax
    L_55992d:
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
RE_HOOK(0x559692, crt_realloc_559692, "55 8b ec 51 83 7d 08 00");

// Import-Thunk RtlUnwind: springt über den IAT-Eintrag 0x55c048 der Exe.
// FUNCTION: STTA 0x559960
__declspec(naked) void __stdcall crt_rtlunwind_559960(void* /*frame*/, void* /*ip*/, void* /*record*/,
                                                      void* /*value*/) {
    __asm {
        jmp dword ptr ds:[0x55c048]
    }
}
RE_HOOK(0x559960, crt_rtlunwind_559960, "ff 25 48 c0 55 00");

// Ruft ein Funclet (erstes Argument) mit EBP = zweites Argument + 0xc auf, vorher und nachher Meldung über 0x554435
// (Code drittes Argument, 0x100 wird nachher zu 2). Rückgabe EAX des Funclets. Ghidra-FID: __CallSettingFrame@12.
// FUNCTION: STTA 0x55bbf0
__declspec(naked) void* __stdcall crt_call_setting_frame_55bbf0(void* /*funclet*/, void* /*frame*/, int /*code*/) {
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
        call dword ptr [crt_nlg_notify1_554435]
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
        jnz L_55bc2f
        mov ecx, 0x2
    L_55bc2f:
        push ecx
        call dword ptr [crt_nlg_notify1_554435]
        pop ebp
        pop ecx
        pop ebx
        leave
        ret 0xc
    }
}
RE_HOOK(0x55bbf0, crt_call_setting_frame_55bbf0, "55 8b ec 83 ec 04");

// Abbruch: ruft den Handler aus 0x5cb018 (falls gesetzt) unter einem SEH-Rahmen auf, danach abort 0x54ed94.
// Handler 0x554460 und Scope-Tabelle 0x55e940 bleiben Exe-Adressen. Die Tabelle zeigt auf Filter/Handler
// 0x55bc79/0x55bc7d (laufen im Original, weiter im Originalrest ab 0x55bc80, darum fehlen sie hier) und auf den
// Abschlussblock 0x55bc8d (jmp abort), den der Code auch selbst per call anspringt; hier als eigene Kopie.
// Als Zeiger in 0x5b1760/0x5b1764 abgelegt (Ziel +0, unkritisch).
// FUNCTION: STTA 0x55bc3c
__declspec(naked) void __cdecl crt_terminate_55bc3c() {
    __asm {
        push ebp
        mov ebp, esp
        push -0x1
        push 0x55e940
        push 0x554460
        mov eax, fs:[0x0]
        push eax
        mov dword ptr fs:[0x0], esp
        push ecx
        push ecx
        push ebx
        push esi
        push edi
        mov dword ptr [ebp - 0x18], esp
        and dword ptr [ebp - 0x4], 0x0
        mov eax, dword ptr ds:[0x5cb018]
        test eax, eax
        jz L_55bc84
        mov dword ptr [ebp - 0x4], 0x1
        call eax
        jmp L_55bc80
    L_55bc80:
        and dword ptr [ebp - 0x4], 0x0
    L_55bc84:
        or dword ptr [ebp - 0x4], 0xffffffff
        call L_55bc8d
    L_55bc8d:
        jmp dword ptr [crt_abort]
    }
}
RE_HOOK(0x55bc3c, crt_terminate_55bc3c, "55 8b ec 6a ff 68 40 e9 55 00");
