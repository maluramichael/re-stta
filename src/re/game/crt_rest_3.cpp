// CRT-Rest der Exe aus 0x554f30 bis 0x555725, 1:1 aus der Disassembly, Beleg ghidra/dump.py <adresse>.
// Heap-Interna: Größenänderung in der Gruppen-Heapverwaltung (0x554f30) und die Kleinblock-Verwaltung mit Regionen
// (Kopf 0x5adf88, Suchzeiger 0x5affa8, Zähler freier Seiten 0x5cab98). Alles als naked asm mit denselben Globals,
// damit die übrigen Heapfunktionen der Exe-CRT dieselben Datenstrukturen sehen (Hooks greifen vor dem Startcode).
// Befehl für Befehl mit cl übersetzt und gegen die Exe verglichen; abweichend nur DS-Präfix und Call-Kodierung.
#include "re.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace {
auto* const crt_memset_5563b0 = re::orig<void* __cdecl(void*, int, size_t)>(0x5563b0);
auto* const crt_heap_page_alloc_555726 = re::orig<void* __cdecl(void*, int, size_t)>(0x555726);
}  // namespace

// Ändert die Größe eines belegten Blocks der Gruppen-Heapverwaltung an Ort und Stelle (Header h, Block p, neue
// Nutzgröße n plus 8 Byte Kopf, auf 16 Byte aufgerundet). Wachsen nur, wenn der Folgeblock frei ist und reicht;
// ein Rest geht in die passende der 64 Freilisten (Bitmasken h+0/h+4 und je Gruppe im Bereich h+0x10 bei
// +0x44/+0xc4, Zähler je Liste ab +4).
// Rückgabe EAX: 1 erfolgreich, 0 nicht möglich.
// FUNCTION: STTA 0x554f30
__declspec(naked) int __cdecl crt_fn_554f30(void* /*h*/, void* /*p*/, size_t /*n*/) {
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0xc
        mov ecx, dword ptr [ebp + 0x8]
        mov eax, dword ptr [ebp + 0x10]
        push ebx
        push esi
        push edi
        mov edi, dword ptr [ebp + 0xc]
        mov edx, edi
        lea esi, dword ptr [eax + 0x17]
        sub edx, dword ptr [ecx + 0xc]
        mov eax, dword ptr [ecx + 0x10]
        and esi, 0xfffffff0
        shr edx, 0xf
        mov ecx, edx
        imul ecx, ecx, 0x204
        lea ecx, dword ptr [ecx + eax*1 + 0x144]
        mov dword ptr [ebp - 0xc], ecx
        mov ecx, dword ptr [edi - 0x4]
        dec ecx
        cmp esi, ecx
        mov dword ptr [ebp + 0x10], ecx
        mov ebx, dword ptr [ecx + edi*1 - 0x4]
        lea edi, dword ptr [ecx + edi*1 - 0x4]
        mov dword ptr [ebp - 0x4], ebx
        jle L_5550de
        test bl, 0x1
        jnz L_5550d7
        add ebx, ecx
        cmp esi, ebx
        jg L_5550d7
        mov ecx, dword ptr [ebp - 0x4]
        sar ecx, 0x4
        dec ecx
        cmp ecx, 0x3f
        mov dword ptr [ebp - 0x8], ecx
        jbe L_554fa7
        push 0x3f
        pop ecx
        mov dword ptr [ebp - 0x8], ecx
    L_554fa7:
        mov ebx, dword ptr [edi + 0x4]
        cmp ebx, dword ptr [edi + 0x8]
        jnz L_554ff7
        cmp ecx, 0x20
        jnc L_554fd3
        mov ebx, 0x80000000
        shr ebx, cl
        mov ecx, dword ptr [ebp - 0x8]
        lea ecx, dword ptr [ecx + eax*1 + 0x4]
        not ebx
        and dword ptr [eax + edx*4 + 0x44], ebx
        dec byte ptr [ecx]
        jnz L_554ff7
        mov ecx, dword ptr [ebp + 0x8]
        and dword ptr [ecx], ebx
        jmp L_554ff7
    L_554fd3:
        add ecx, -0x20
        mov ebx, 0x80000000
        shr ebx, cl
        mov ecx, dword ptr [ebp - 0x8]
        lea ecx, dword ptr [ecx + eax*1 + 0x4]
        not ebx
        and dword ptr [eax + edx*4 + 0xc4], ebx
        dec byte ptr [ecx]
        jnz L_554ff7
        mov ecx, dword ptr [ebp + 0x8]
        and dword ptr [ecx + 0x4], ebx
    L_554ff7:
        mov ecx, dword ptr [edi + 0x8]
        mov ebx, dword ptr [edi + 0x4]
        mov dword ptr [ecx + 0x4], ebx
        mov ecx, dword ptr [edi + 0x4]
        mov edi, dword ptr [edi + 0x8]
        mov dword ptr [ecx + 0x8], edi
        mov ecx, dword ptr [ebp + 0x10]
        sub ecx, esi
        add dword ptr [ebp - 0x4], ecx
        cmp dword ptr [ebp - 0x4], 0x0
        jle L_5550c5
        mov edi, dword ptr [ebp - 0x4]
        mov ecx, dword ptr [ebp + 0xc]
        sar edi, 0x4
        dec edi
        lea ecx, dword ptr [ecx + esi*1 - 0x4]
        cmp edi, 0x3f
        jbe L_555031
        push 0x3f
        pop edi
    L_555031:
        mov ebx, dword ptr [ebp - 0xc]
        lea ebx, dword ptr [ebx + edi*8]
        mov dword ptr [ebp + 0x10], ebx
        mov ebx, dword ptr [ebx + 0x4]
        mov dword ptr [ecx + 0x4], ebx
        mov ebx, dword ptr [ebp + 0x10]
        mov dword ptr [ecx + 0x8], ebx
        mov dword ptr [ebx + 0x4], ecx
        mov ebx, dword ptr [ecx + 0x4]
        mov dword ptr [ebx + 0x8], ecx
        mov ebx, dword ptr [ecx + 0x4]
        cmp ebx, dword ptr [ecx + 0x8]
        jnz L_5550b3
        mov cl, byte ptr [edi + eax*1 + 0x4]
        cmp edi, 0x20
        mov byte ptr [ebp + 0x13], cl
        inc cl
        mov byte ptr [edi + eax*1 + 0x4], cl
        jnc L_55508a
        cmp byte ptr [ebp + 0x13], 0x0
        jnz L_55507d
        mov ebx, 0x80000000
        mov ecx, edi
        shr ebx, cl
        mov ecx, dword ptr [ebp + 0x8]
        or dword ptr [ecx], ebx
    L_55507d:
        lea eax, dword ptr [eax + edx*4 + 0x44]
        mov edx, 0x80000000
        mov ecx, edi
        jmp L_5550af
    L_55508a:
        cmp byte ptr [ebp + 0x13], 0x0
        jnz L_5550a0
        lea ecx, dword ptr [edi - 0x20]
        mov ebx, 0x80000000
        shr ebx, cl
        mov ecx, dword ptr [ebp + 0x8]
        or dword ptr [ecx + 0x4], ebx
    L_5550a0:
        lea eax, dword ptr [eax + edx*4 + 0xc4]
        lea ecx, dword ptr [edi - 0x20]
        mov edx, 0x80000000
    L_5550af:
        shr edx, cl
        or dword ptr [eax], edx
    L_5550b3:
        mov edx, dword ptr [ebp + 0xc]
        mov ecx, dword ptr [ebp - 0x4]
        lea eax, dword ptr [edx + esi*1 - 0x4]
        mov dword ptr [eax], ecx
        mov dword ptr [ecx + eax*1 - 0x4], ecx
        jmp L_5550c8
    L_5550c5:
        mov edx, dword ptr [ebp + 0xc]
    L_5550c8:
        lea eax, dword ptr [esi + 0x1]
        mov dword ptr [edx - 0x4], eax
        mov dword ptr [edx + esi*1 - 0x8], eax
        jmp L_55521e
    L_5550d7:
        xor eax, eax
        jmp L_555221
    L_5550de:
        jge L_55521e
        mov ebx, dword ptr [ebp + 0xc]
        sub dword ptr [ebp + 0x10], esi
        lea ecx, dword ptr [esi + 0x1]
        mov dword ptr [ebx - 0x4], ecx
        lea ebx, dword ptr [ebx + esi*1 - 0x4]
        mov esi, dword ptr [ebp + 0x10]
        mov dword ptr [ebp + 0xc], ebx
        sar esi, 0x4
        dec esi
        mov dword ptr [ebx - 0x4], ecx
        cmp esi, 0x3f
        jbe L_555109
        push 0x3f
        pop esi
    L_555109:
        test byte ptr [ebp - 0x4], 0x1
        jnz L_555198
        mov esi, dword ptr [ebp - 0x4]
        sar esi, 0x4
        dec esi
        cmp esi, 0x3f
        jbe L_555122
        push 0x3f
        pop esi
    L_555122:
        mov ecx, dword ptr [edi + 0x4]
        cmp ecx, dword ptr [edi + 0x8]
        jnz L_555171
        cmp esi, 0x20
        jnc L_55514d
        mov ebx, 0x80000000
        mov ecx, esi
        shr ebx, cl
        lea esi, dword ptr [esi + eax*1 + 0x4]
        not ebx
        and dword ptr [eax + edx*4 + 0x44], ebx
        dec byte ptr [esi]
        jnz L_55516e
        mov ecx, dword ptr [ebp + 0x8]
        and dword ptr [ecx], ebx
        jmp L_55516e
    L_55514d:
        lea ecx, dword ptr [esi - 0x20]
        mov ebx, 0x80000000
        shr ebx, cl
        lea ecx, dword ptr [esi + eax*1 + 0x4]
        not ebx
        and dword ptr [eax + edx*4 + 0xc4], ebx
        dec byte ptr [ecx]
        jnz L_55516e
        mov ecx, dword ptr [ebp + 0x8]
        and dword ptr [ecx + 0x4], ebx
    L_55516e:
        mov ebx, dword ptr [ebp + 0xc]
    L_555171:
        mov ecx, dword ptr [edi + 0x8]
        mov esi, dword ptr [edi + 0x4]
        mov dword ptr [ecx + 0x4], esi
        mov ecx, dword ptr [edi + 0x4]
        mov esi, dword ptr [edi + 0x8]
        mov dword ptr [ecx + 0x8], esi
        mov esi, dword ptr [ebp + 0x10]
        add esi, dword ptr [ebp - 0x4]
        mov dword ptr [ebp + 0x10], esi
        sar esi, 0x4
        dec esi
        cmp esi, 0x3f
        jbe L_555198
        push 0x3f
        pop esi
    L_555198:
        mov ecx, dword ptr [ebp - 0xc]
        mov edi, dword ptr [ecx + esi*8 + 0x4]
        lea ecx, dword ptr [ecx + esi*8]
        mov dword ptr [ebx + 0x4], edi
        mov dword ptr [ebx + 0x8], ecx
        mov dword ptr [ecx + 0x4], ebx
        mov ecx, dword ptr [ebx + 0x4]
        mov dword ptr [ecx + 0x8], ebx
        mov ecx, dword ptr [ebx + 0x4]
        cmp ecx, dword ptr [ebx + 0x8]
        jnz L_555215
        mov cl, byte ptr [esi + eax*1 + 0x4]
        cmp esi, 0x20
        mov byte ptr [ebp + 0xf], cl
        inc cl
        mov byte ptr [esi + eax*1 + 0x4], cl
        jnc L_5551ec
        cmp byte ptr [ebp + 0xf], 0x0
        jnz L_5551df
        mov edi, 0x80000000
        mov ecx, esi
        shr edi, cl
        mov ecx, dword ptr [ebp + 0x8]
        or dword ptr [ecx], edi
    L_5551df:
        lea eax, dword ptr [eax + edx*4 + 0x44]
        mov edx, 0x80000000
        mov ecx, esi
        jmp L_555211
    L_5551ec:
        cmp byte ptr [ebp + 0xf], 0x0
        jnz L_555202
        lea ecx, dword ptr [esi - 0x20]
        mov edi, 0x80000000
        shr edi, cl
        mov ecx, dword ptr [ebp + 0x8]
        or dword ptr [ecx + 0x4], edi
    L_555202:
        lea eax, dword ptr [eax + edx*4 + 0xc4]
        lea ecx, dword ptr [esi - 0x20]
        mov edx, 0x80000000
    L_555211:
        shr edx, cl
        or dword ptr [eax], edx
    L_555215:
        mov eax, dword ptr [ebp + 0x10]
        mov dword ptr [ebx], eax
        mov dword ptr [eax + ebx*1 - 0x4], eax
    L_55521e:
        push 0x1
        pop eax
    L_555221:
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
RE_HOOK(0x554f30, crt_fn_554f30, "55 8b ec 83 ec 0c");

// Legt eine neue Region der Kleinblock-Verwaltung an: Kopf 0x2020 Byte (beim ersten Mal der statische Kopf 0x5adf88,
// sonst HeapAlloc auf 0x86afa0), 4 MB Adressraum reservieren (0x400000 ist hier eine Größe, kein Codeverweis),
// die ersten 64 KB festlegen, nullen und als freie Seiten (0xf0 Absätze) eintragen, Kopf in die Ringliste einhängen.
// Rückgabe EAX: Regionskopf oder 0.
// FUNCTION: STTA 0x555226
__declspec(naked) void* __cdecl crt_region_new_555226() {
    __asm {
        cmp dword ptr ds:[0x5adf98], -0x1
        push ebx
        push ebp
        push esi
        push edi
        jnz L_55523a
        mov esi, 0x5adf88
        jmp L_555257
    L_55523a:
        push 0x2020
        push 0x0
        push dword ptr ds:[0x86afa0]
        call dword ptr ds:[0x55c11c]
        mov esi, eax
        test esi, esi
        jz L_555363
    L_555257:
        mov ebp, dword ptr ds:[0x55c124]
        push 0x4
        push 0x2000
        push 0x400000
        push 0x0
        call ebp
        mov edi, eax
        test edi, edi
        jz L_55534c
        push 0x4
        mov ebx, 0x10000
        push 0x1000
        push ebx
        push edi
        call ebp
        test eax, eax
        jz L_55533e
        mov eax, 0x5adf88
        cmp esi, eax
        jnz L_5552b6
        cmp dword ptr ds:[0x5adf88], 0x0
        jnz L_5552a6
        mov dword ptr ds:[0x5adf88], eax
    L_5552a6:
        cmp dword ptr ds:[0x5adf8c], 0x0
        jnz L_5552cb
        mov dword ptr ds:[0x5adf8c], eax
        jmp L_5552cb
    L_5552b6:
        mov dword ptr [esi], eax
        mov eax, dword ptr ds:[0x5adf8c]
        mov dword ptr [esi + 0x4], eax
        mov dword ptr ds:[0x5adf8c], esi
        mov eax, dword ptr [esi + 0x4]
        mov dword ptr [eax], esi
    L_5552cb:
        lea eax, dword ptr [edi + 0x400000]
        lea ecx, dword ptr [esi + 0x98]
        mov dword ptr [esi + 0x14], eax
        lea eax, dword ptr [esi + 0x18]
        mov dword ptr [esi + 0xc], ecx
        mov dword ptr [esi + 0x10], edi
        mov dword ptr [esi + 0x8], eax
        xor ebp, ebp
        mov ecx, 0xf1
    L_5552ed:
        xor edx, edx
        cmp ebp, 0x10
        setge dl
        dec edx
        and edx, ecx
        dec edx
        inc ebp
        mov dword ptr [eax], edx
        mov dword ptr [eax + 0x4], ecx
        add eax, 0x8
        cmp ebp, 0x400
        jl L_5552ed
        push ebx
        push 0x0
        push edi
        call dword ptr [crt_memset_5563b0]
        add esp, 0xc
    L_555316:
        mov eax, dword ptr [esi + 0x10]
        add eax, ebx
        cmp edi, eax
        jnc L_55533a
        or byte ptr [edi + 0xf8], 0xff
        lea eax, dword ptr [edi + 0x8]
        mov dword ptr [edi], eax
        mov dword ptr [edi + 0x4], 0xf0
        add edi, 0x1000
        jmp L_555316
    L_55533a:
        mov eax, esi
        jmp L_555365
    L_55533e:
        push 0x8000
        push 0x0
        push edi
        call dword ptr ds:[0x55c120]
    L_55534c:
        cmp esi, 0x5adf88
        jz L_555363
        push esi
        push 0x0
        push dword ptr ds:[0x86afa0]
        call dword ptr ds:[0x55c118]
    L_555363:
        xor eax, eax
    L_555365:
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
}
RE_HOOK(0x555226, crt_region_new_555226, "83 3d 98 df 5a 00 ff");

// Gibt eine Region frei: Adressraum per VirtualFree(MEM_RELEASE), Suchzeiger 0x5affa8 weiterrücken, Kopf aus der
// Ringliste lösen und per HeapFree freigeben; der statische Kopf 0x5adf88 wird nur als leer markiert (+0x10 = -1).
// FUNCTION: STTA 0x55536a
__declspec(naked) void __cdecl crt_region_release_55536a(void* /*region*/) {
    __asm {
        push esi
        mov esi, dword ptr [esp + 0x8]
        push 0x8000
        push 0x0
        push dword ptr [esi + 0x10]
        call dword ptr ds:[0x55c120]
        cmp dword ptr ds:[0x5affa8], esi
        jnz L_55538f
        mov eax, dword ptr [esi + 0x4]
        mov dword ptr ds:[0x5affa8], eax
    L_55538f:
        cmp esi, 0x5adf88
        jz L_5553b7
        mov eax, dword ptr [esi + 0x4]
        mov ecx, dword ptr [esi]
        push esi
        push 0x0
        mov dword ptr [eax], ecx
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [esi + 0x4]
        mov dword ptr [eax + 0x4], ecx
        push dword ptr ds:[0x86afa0]
        call dword ptr ds:[0x55c118]
        pop esi
        ret
    L_5553b7:
        or dword ptr ds:[0x5adf98], 0xffffffff
        pop esi
        ret
    }
}
RE_HOOK(0x55536a, crt_region_release_55536a, "56 8b 74 24 08 68 00 80 00 00");

// Gibt bis zu count vollständig freie Seiten (Eintrag 0xf0) aller Regionen per VirtualFree(MEM_DECOMMIT) zurück,
// von hinten nach vorn, zählt 0x5cab98 herunter und merkt die erste freie Seite in +0xc; ist danach eine Region
// ganz leer, wird sie über 0x55536a freigegeben.
// FUNCTION: STTA 0x5553c0
__declspec(naked) void __cdecl crt_region_decommit_5553c0(int /*count*/) {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        push ebx
        push esi
        mov esi, dword ptr ds:[0x5adf8c]
        push edi
    L_5553cd:
        cmp dword ptr [esi + 0x10], -0x1
        jz L_55546b
        and dword ptr [ebp - 0x4], 0x0
        lea edi, dword ptr [esi + 0x2010]
        mov ebx, 0x3ff000
    L_5553e6:
        cmp dword ptr [edi], 0xf0
        jnz L_555427
        mov eax, ebx
        push 0x4000
        add eax, dword ptr [esi + 0x10]
        push 0x1000
        push eax
        call dword ptr ds:[0x55c120]
        test eax, eax
        jz L_555427
        or dword ptr [edi], 0xffffffff
        dec dword ptr ds:[0x5cab98]
        mov eax, dword ptr [esi + 0xc]
        test eax, eax
        jz L_55541c
        cmp eax, edi
        jbe L_55541f
    L_55541c:
        mov dword ptr [esi + 0xc], edi
    L_55541f:
        inc dword ptr [ebp - 0x4]
        dec dword ptr [ebp + 0x8]
        jz L_555434
    L_555427:
        sub ebx, 0x1000
        sub edi, 0x8
        test ebx, ebx
        jge L_5553e6
    L_555434:
        cmp dword ptr [ebp - 0x4], 0x0
        mov ecx, esi
        mov esi, dword ptr [esi + 0x4]
        jz L_55546b
        cmp dword ptr [ecx + 0x18], -0x1
        jnz L_55546b
        push 0x1
        lea eax, dword ptr [ecx + 0x20]
        pop edx
    L_55544b:
        cmp dword ptr [eax], -0x1
        jnz L_55545c
        inc edx
        add eax, 0x8
        cmp edx, 0x400
        jl L_55544b
    L_55545c:
        cmp edx, 0x400
        jnz L_55546b
        push ecx
        call crt_region_release_55536a
        pop ecx
    L_55546b:
        cmp esi, dword ptr ds:[0x5adf8c]
        jz L_55547d
        cmp dword ptr [ebp + 0x8], 0x0
        jg L_5553cd
    L_55547d:
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
RE_HOOK(0x5553c0, crt_region_decommit_5553c0, "55 8b ec 51 53 56");

// Sucht zu einem Zeiger p die Region der Kleinblock-Verwaltung, in deren Adressraum er liegt. Nur gültig bei
// 16-Byte-Ausrichtung und Seitenoffset ab 0x100: dann *region und *page setzen und die Adresse des Belegungsbytes
// in der Seite zurückgeben (EAX), sonst 0.
// FUNCTION: STTA 0x555482
__declspec(naked) uint8_t* __cdecl crt_fn_555482(void* /*p*/, void** /*region*/, void** /*page*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        mov edx, 0x5adf88
        push esi
        mov ecx, edx
    L_55548e:
        cmp eax, dword ptr [ecx + 0x10]
        jbe L_555498
        cmp eax, dword ptr [ecx + 0x14]
        jc L_5554a0
    L_555498:
        mov ecx, dword ptr [ecx]
        cmp ecx, edx
        jz L_5554d5
        jmp L_55548e
    L_5554a0:
        test al, 0xf
        jnz L_5554d5
        mov esi, eax
        mov edx, 0x100
        and esi, 0xfff
        cmp esi, edx
        jc L_5554d5
        mov esi, dword ptr [esp + 0xc]
        mov dword ptr [esi], ecx
        mov esi, dword ptr [esp + 0x10]
        mov ecx, eax
        and cx, 0xf000
        sub eax, ecx
        mov dword ptr [esi], ecx
        sub eax, edx
        pop esi
        sar eax, 0x4
        lea eax, dword ptr [eax + ecx*1 + 0x8]
        ret
    L_5554d5:
        xor eax, eax
        pop esi
        ret
    }
}
RE_HOOK(0x555482, crt_fn_555482, "8b 44 24 04 ba 88 df 5a 00");

// Gibt einen Kleinblock frei: die Absatzzahl aus dem Belegungsbyte geht zurück in den Seiteneintrag der Region,
// das Byte wird 0, der Größenhinweis +4 auf 0xf1. Wird die Seite ganz frei, zählt 0x5cab98 hoch; bei 32 freien
// Seiten werden 16 davon über 0x5553c0 zurückgegeben.
// FUNCTION: STTA 0x5554d9
__declspec(naked) void __cdecl crt_fn_5554d9(void* /*region*/, void* /*page*/, uint8_t* /*map*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        mov ecx, dword ptr [esp + 0x8]
        sub ecx, dword ptr [eax + 0x10]
        sar ecx, 0xc
        lea eax, dword ptr [eax + ecx*8 + 0x18]
        mov ecx, dword ptr [esp + 0xc]
        movzx edx, byte ptr [ecx]
        add dword ptr [eax], edx
        and byte ptr [ecx], 0x0
        cmp dword ptr [eax], 0xf0
        mov dword ptr [eax + 0x4], 0xf1
        jnz L_55551d
        inc dword ptr ds:[0x5cab98]
        cmp dword ptr ds:[0x5cab98], 0x20
        jnz L_55551d
        push 0x10
        call crt_region_decommit_5553c0
        pop ecx
    L_55551d:
        ret
    }
}
RE_HOOK(0x5554d9, crt_fn_5554d9, "8b 44 24 04 8b 4c 24 08");

// Belegt n Absätze (16 Byte) in der Kleinblock-Verwaltung: ab Region 0x5affa8 erst ab dem Merker +8, dann von
// vorn jede Seite mit genug freien Absätzen über 0x555726 probieren; sonst reservierte Seiten nachfestlegen
// (bis 16 am Stück) oder eine neue Region über 0x555226 anlegen. Rückgabe EAX: Blockadresse oder 0.
// FUNCTION: STTA 0x55551e
__declspec(naked) void* __cdecl crt_fn_55551e(size_t /*n*/) {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        push ecx
        push ebx
        push esi
        mov esi, dword ptr ds:[0x5affa8]
        push edi
    L_55552c:
        mov edx, dword ptr [esi + 0x10]
        cmp edx, -0x1
        jz L_5555d7
        mov edi, dword ptr [esi + 0x8]
        lea ecx, dword ptr [esi + 0x2018]
        mov eax, edi
        sub eax, esi
        sub eax, 0x18
        sar eax, 0x3
        shl eax, 0xc
        add eax, edx
        cmp edi, ecx
        mov dword ptr [ebp - 0x4], eax
        jnc L_555591
    L_555557:
        mov ecx, dword ptr [edi]
        mov ebx, dword ptr [ebp + 0x8]
        cmp ecx, ebx
        jl L_55557a
        cmp dword ptr [edi + 0x4], ebx
        jbe L_55557a
        push ebx
        push ecx
        push eax
        call dword ptr [crt_heap_page_alloc_555726]
        add esp, 0xc
        test eax, eax
        jnz L_5555e9
        mov eax, dword ptr [ebp - 0x4]
        mov dword ptr [edi + 0x4], ebx
    L_55557a:
        add edi, 0x8
        lea ecx, dword ptr [esi + 0x2018]
        add eax, 0x1000
        cmp edi, ecx
        mov dword ptr [ebp - 0x4], eax
        jc L_555557
        jmp L_555594
    L_555591:
        mov ebx, dword ptr [ebp + 0x8]
    L_555594:
        mov eax, dword ptr [esi + 0x8]
        mov ecx, dword ptr [esi + 0x10]
        lea edi, dword ptr [esi + 0x18]
        mov dword ptr [ebp - 0x8], eax
        cmp edi, eax
        mov dword ptr [ebp - 0x4], ecx
        jnc L_5555da
    L_5555a7:
        mov eax, dword ptr [edi]
        cmp eax, ebx
        jl L_5555c6
        cmp dword ptr [edi + 0x4], ebx
        jbe L_5555c6
        push ebx
        push eax
        push dword ptr [ebp - 0x4]
        call dword ptr [crt_heap_page_alloc_555726]
        add esp, 0xc
        test eax, eax
        jnz L_5555e9
        mov dword ptr [edi + 0x4], ebx
    L_5555c6:
        add dword ptr [ebp - 0x4], 0x1000
        add edi, 0x8
        cmp edi, dword ptr [ebp - 0x8]
        jc L_5555a7
        jmp L_5555da
    L_5555d7:
        mov ebx, dword ptr [ebp + 0x8]
    L_5555da:
        mov esi, dword ptr [esi]
        cmp esi, dword ptr ds:[0x5affa8]
        jz L_5555f9
        jmp L_55552c
    L_5555e9:
        mov dword ptr ds:[0x5affa8], esi
        sub dword ptr [edi], ebx
        mov dword ptr [esi + 0x8], edi
        jmp L_555721
    L_5555f9:
        mov eax, 0x5adf88
        mov edi, eax
    L_555600:
        cmp dword ptr [edi + 0x10], -0x1
        jz L_55560c
        cmp dword ptr [edi + 0xc], 0x0
        jnz L_555618
    L_55560c:
        mov edi, dword ptr [edi]
        cmp edi, eax
        jz L_5556ed
        jmp L_555600
    L_555618:
        mov ebx, dword ptr [edi + 0xc]
        and dword ptr [ebp - 0x4], 0x0
        mov esi, ebx
        mov eax, ebx
        sub esi, edi
        sub esi, 0x18
        sar esi, 0x3
        shl esi, 0xc
        add esi, dword ptr [edi + 0x10]
        cmp dword ptr [ebx], -0x1
        jnz L_555647
    L_555636:
        cmp dword ptr [ebp - 0x4], 0x10
        jge L_555647
        add eax, 0x8
        inc dword ptr [ebp - 0x4]
        cmp dword ptr [eax], -0x1
        jz L_555636
    L_555647:
        mov eax, dword ptr [ebp - 0x4]
        push 0x4
        shl eax, 0xc
        push 0x1000
        push eax
        push esi
        mov dword ptr [ebp - 0x8], eax
        call dword ptr ds:[0x55c124]
        cmp eax, esi
        jnz L_55571f
        push 0x0
        push dword ptr [ebp - 0x8]
        push esi
        call dword ptr [crt_memset_5563b0]
        mov edx, dword ptr [ebp - 0x4]
        add esp, 0xc
        test edx, edx
        mov ecx, ebx
        jle L_5556ae
        lea eax, dword ptr [esi + 0x4]
        mov dword ptr [ebp - 0x4], edx
    L_555684:
        or byte ptr [eax + 0xf4], 0xff
        lea edx, dword ptr [eax + 0x4]
        mov dword ptr [eax - 0x4], edx
        mov edx, 0xf0
        mov dword ptr [eax], edx
        mov dword ptr [ecx], edx
        mov dword ptr [ecx + 0x4], 0xf1
        add eax, 0x1000
        add ecx, 0x8
        dec dword ptr [ebp - 0x4]
        jnz L_555684
    L_5556ae:
        mov dword ptr ds:[0x5affa8], edi
        lea eax, dword ptr [edi + 0x2018]
    L_5556ba:
        cmp ecx, eax
        jnc L_5556ca
        cmp dword ptr [ecx], -0x1
        jz L_5556c8
        add ecx, 0x8
        jmp L_5556ba
    L_5556c8:
        cmp ecx, eax
    L_5556ca:
        sbb eax, eax
        and eax, ecx
        mov dword ptr [edi + 0xc], eax
        mov eax, dword ptr [ebp + 0x8]
        mov byte ptr [esi + 0x8], al
        mov dword ptr [edi + 0x8], ebx
        sub dword ptr [ebx], eax
        sub dword ptr [esi + 0x4], eax
        lea ecx, dword ptr [esi + eax*1 + 0x8]
        lea eax, dword ptr [esi + 0x100]
        mov dword ptr [esi], ecx
        jmp L_555721
    L_5556ed:
        call crt_region_new_555226
        test eax, eax
        jz L_55571f
        mov ecx, dword ptr [eax + 0x10]
        mov byte ptr [ecx + 0x8], bl
        lea edx, dword ptr [ecx + ebx*1 + 0x8]
        mov dword ptr ds:[0x5affa8], eax
        mov dword ptr [ecx], edx
        mov edx, 0xf0
        sub edx, ebx
        mov dword ptr [ecx + 0x4], edx
        movzx edx, bl
        sub dword ptr [eax + 0x18], edx
        lea eax, dword ptr [ecx + 0x100]
        jmp L_555721
    L_55571f:
        xor eax, eax
    L_555721:
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
RE_HOOK(0x55551e, crt_fn_55551e, "55 8b ec 51 51 53 56");
