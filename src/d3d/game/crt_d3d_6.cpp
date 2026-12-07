// CRT-Funktionen der D3D.dll: Heap-Kern aus 0x1001752b (calloc) und 0x100189cf bis 0x1001a911 (malloc/free-Kern,
// Heap-Auswahl und -Einrichtung, Small-Block-Heap, Regionen des alten Kleinblock-Heaps), nachgebaut aus der
// Disassembly, Beleg ghidra/dump.py <adresse> --modul D3D. Vorlage: die Exe-Nachbauten in src/re/game/crt_rest_0.cpp
// bis crt_rest_4.cpp und crt_55c_w151.cpp (Gegenstück je Funktion im Kommentar), maßgeblich ist die DLL.
// Der Heap ist schon in Benutzung, wenn die Hooks greifen (im Hook-Betrieb nach dem Startcode der DLL). Alle Rümpfe
// sind darum naked asm 1:1 und arbeiten auf den Globals und Datenstrukturen der Original-DLL (Zellen, siehe unten).
// Nicht nachgebaut: keine.
#include "../hook.h"

#include <cstddef>
#include <cstdint>

// ---- Naked Rümpfe 1:1 aus der Disassembly (erzeugt, Befehl für Befehl gegen die DLL geprüft).
// Absolute Adressen X der Original-DLL gehen über die Zellen va_X (X + delta) bzw. iat_X (Inhalt der IAT):
// Speicheroperanden als push r / mov r, va_X / Befehl mit [r] / pop r, Laden eines 32-Bit-Registers als
// mov r, va_X / mov r, [r], push [X] als push eax / push eax / mov eax, va_X / mov eax, [eax] / mov [esp+4], eax /
// pop eax, Aufrufe als call [va_X] bzw. call [iat_X], Direktwerte als push va_X bzw. mov r, va_X, Vergleich mit
// einem Direktwert als push r / mov r, va_X / cmp reg, r / pop r. Alle übrigen Befehle sind bytegleich mit dem
// Original.

namespace {

uint32_t va_100175e0;  // Stapelprobe (_chkstk)
uint32_t va_10017930;  // strncmp
uint32_t va_10017970;  // strstr
uint32_t va_100197b0;  // memset
uint32_t va_10019808;  // new-Handler aufrufen
uint32_t va_10019823;  // Linker-Version des Programms
uint32_t va_10019850;
uint32_t va_10019a9d;
uint32_t va_10019ae5;
uint32_t va_10019b10;
uint32_t va_10019e39;
uint32_t va_1001a142;
uint32_t va_1001a1f3;
uint32_t va_1001a2ee;
uint32_t va_1001a432;
uint32_t va_1001a488;
uint32_t va_1001a54a;
uint32_t va_1001a5a1;
uint32_t va_1001a5e6;
uint32_t va_1001a7ee;
uint32_t va_1001b990;   // strchr
uint32_t va_1001e2a0;   // memmove
uint32_t va_1001e735;   // strtol
uint32_t va_1002341c;   // "__GLOBAL_HEAP_SELECTED"
uint32_t va_10023434;   // "__MSVCRT_HEAP_SELECT"
uint32_t va_10028978;   // statischer erster Regionskopf (alter Kleinblock-Heap)
uint32_t va_1002897c;   // Ringliste der Regionen (Zeiger im statischen Kopf)
uint32_t va_10028988;   // Adressraum des statischen Kopfes (-1 = unbenutzt)
uint32_t va_1002a998;   // Suchzeiger Region (alter Kleinblock-Heap)
uint32_t va_1002a99c;   // Grenze des alten Kleinblock-Heaps
uint32_t va_100cab54;   // new-Modus (malloc ruft new-Handler)
uint32_t va_100cab58;   // Zahl ganz freier Seiten (alter Kleinblock-Heap)
uint32_t va_100d3784;   // Kapazität der Regionstabelle
uint32_t va_100d3788;   // Gruppennummer der gemerkten freien Gruppe
uint32_t va_100d378c;   // Suchzeiger in der Regionstabelle
uint32_t va_100d3790;   // Region der gemerkten freien Gruppe
uint32_t va_100d3794;   // Zahl der Regionen
uint32_t va_100d3798;   // Regionstabelle (0x14 Byte je Eintrag)
uint32_t va_100d379c;   // Grenze des Small-Block-Heaps
uint32_t va_100d37a0;   // Heap-Handle der CRT
uint32_t va_100d37a4;   // Heap-Modus (1 System, 2 alter Kleinblock-Heap, 3 Small-Block-Heap)
uint32_t iat_10023078;  // GetVersionExA
uint32_t iat_10023094;  // HeapReAlloc
uint32_t iat_100230b0;  // GetModuleFileNameA
uint32_t iat_100230c4;  // HeapAlloc
uint32_t iat_100230d8;  // HeapFree
uint32_t iat_100230e0;  // GetEnvironmentVariableA
uint32_t iat_100230e4;  // HeapDestroy
uint32_t iat_100230e8;  // HeapCreate
uint32_t iat_100230ec;  // VirtualFree
uint32_t iat_100230f0;  // VirtualAlloc

void fill_cells_dc6() {
    const intptr_t d = d3d::delta();
    va_100175e0 = static_cast<uint32_t>(0x100175e0 + d);
    va_10017930 = static_cast<uint32_t>(0x10017930 + d);
    va_10017970 = static_cast<uint32_t>(0x10017970 + d);
    va_100197b0 = static_cast<uint32_t>(0x100197b0 + d);
    va_10019808 = static_cast<uint32_t>(0x10019808 + d);
    va_10019823 = static_cast<uint32_t>(0x10019823 + d);
    va_10019850 = static_cast<uint32_t>(0x10019850 + d);
    va_10019a9d = static_cast<uint32_t>(0x10019a9d + d);
    va_10019ae5 = static_cast<uint32_t>(0x10019ae5 + d);
    va_10019b10 = static_cast<uint32_t>(0x10019b10 + d);
    va_10019e39 = static_cast<uint32_t>(0x10019e39 + d);
    va_1001a142 = static_cast<uint32_t>(0x1001a142 + d);
    va_1001a1f3 = static_cast<uint32_t>(0x1001a1f3 + d);
    va_1001a2ee = static_cast<uint32_t>(0x1001a2ee + d);
    va_1001a432 = static_cast<uint32_t>(0x1001a432 + d);
    va_1001a488 = static_cast<uint32_t>(0x1001a488 + d);
    va_1001a54a = static_cast<uint32_t>(0x1001a54a + d);
    va_1001a5a1 = static_cast<uint32_t>(0x1001a5a1 + d);
    va_1001a5e6 = static_cast<uint32_t>(0x1001a5e6 + d);
    va_1001a7ee = static_cast<uint32_t>(0x1001a7ee + d);
    va_1001b990 = static_cast<uint32_t>(0x1001b990 + d);
    va_1001e2a0 = static_cast<uint32_t>(0x1001e2a0 + d);
    va_1001e735 = static_cast<uint32_t>(0x1001e735 + d);
    va_1002341c = static_cast<uint32_t>(0x1002341c + d);
    va_10023434 = static_cast<uint32_t>(0x10023434 + d);
    va_10028978 = static_cast<uint32_t>(0x10028978 + d);
    va_1002897c = static_cast<uint32_t>(0x1002897c + d);
    va_10028988 = static_cast<uint32_t>(0x10028988 + d);
    va_1002a998 = static_cast<uint32_t>(0x1002a998 + d);
    va_1002a99c = static_cast<uint32_t>(0x1002a99c + d);
    va_100cab54 = static_cast<uint32_t>(0x100cab54 + d);
    va_100cab58 = static_cast<uint32_t>(0x100cab58 + d);
    va_100d3784 = static_cast<uint32_t>(0x100d3784 + d);
    va_100d3788 = static_cast<uint32_t>(0x100d3788 + d);
    va_100d378c = static_cast<uint32_t>(0x100d378c + d);
    va_100d3790 = static_cast<uint32_t>(0x100d3790 + d);
    va_100d3794 = static_cast<uint32_t>(0x100d3794 + d);
    va_100d3798 = static_cast<uint32_t>(0x100d3798 + d);
    va_100d379c = static_cast<uint32_t>(0x100d379c + d);
    va_100d37a0 = static_cast<uint32_t>(0x100d37a0 + d);
    va_100d37a4 = static_cast<uint32_t>(0x100d37a4 + d);
    iat_10023078 = *reinterpret_cast<const uint32_t*>(0x10023078 + d);
    iat_10023094 = *reinterpret_cast<const uint32_t*>(0x10023094 + d);
    iat_100230b0 = *reinterpret_cast<const uint32_t*>(0x100230b0 + d);
    iat_100230c4 = *reinterpret_cast<const uint32_t*>(0x100230c4 + d);
    iat_100230d8 = *reinterpret_cast<const uint32_t*>(0x100230d8 + d);
    iat_100230e0 = *reinterpret_cast<const uint32_t*>(0x100230e0 + d);
    iat_100230e4 = *reinterpret_cast<const uint32_t*>(0x100230e4 + d);
    iat_100230e8 = *reinterpret_cast<const uint32_t*>(0x100230e8 + d);
    iat_100230ec = *reinterpret_cast<const uint32_t*>(0x100230ec + d);
    iat_100230f0 = *reinterpret_cast<const uint32_t*>(0x100230f0 + d);
}
D3D_INIT(fill_cells_dc6);

}  // namespace

// calloc: n = num * size; bis 0xffffffe0 auf 16 Byte gerundet (0 wird 1). Heap-Modus 0x100d37a4 == 3 und
// ungerundetes n <= 0x100d379c: Small-Block 0x10019e39, Treffer mit memset (ungerundete Länge) nullen; Modus 2 und
// gerundetes n <= 0x1002a99c: 0x1001a5e6 mit n / 16, Treffer nullen. Sonst HeapAlloc(0x100d37a0, HEAP_ZERO_MEMORY).
// Ohne Speicher: ist der new-Modus 0x100cab54 gesetzt und liefert der new-Handler 0x10019808 ungleich 0, erneut
// ab 0x1001754c (die Größe bleibt gerundet), sonst 0. Gegenstück in der Exe: 0x557f18.
// FUNCTION: D3D 0x1001752b
__declspec(naked) void* __cdecl crt_calloc_1001752b(size_t /*num*/, size_t /*size*/) {
    __asm {
        push ebp
        mov ebp, esp
        push esi
        mov esi, dword ptr [ebp + 0x8]
        imul esi, dword ptr [ebp + 0xc]
        cmp esi, -0x20
        push edi
        mov dword ptr [ebp + 0x8], esi
        ja L_1001754c
        test esi, esi
        jnz L_10017546
        push 0x1
        pop esi
    L_10017546:
        add esi, 0xf
        and esi, 0xfffffff0
    L_1001754c:
        xor edi, edi
        cmp esi, -0x20
        ja L_100175ab
        mov eax, va_100d37a4
        mov eax, dword ptr [eax]
        cmp eax, 0x3
        jnz L_10017577
        mov eax, dword ptr [ebp + 0x8]
        push ecx
        mov ecx, va_100d379c
        cmp eax, dword ptr [ecx]
        pop ecx
        ja L_10017596
        push eax
        call dword ptr [va_10019e39]
        mov edi, eax
        pop ecx
        test edi, edi
        jnz L_100175c1
        jmp L_10017596
    L_10017577:
        cmp eax, 0x2
        jnz L_10017596
        push eax
        mov eax, va_1002a99c
        cmp esi, dword ptr [eax]
        pop eax
        ja L_10017596
        mov eax, esi
        shr eax, 0x4
        push eax
        call dword ptr [va_1001a5e6]
        mov edi, eax
        pop ecx
        test edi, edi
        jnz L_100175d5
    L_10017596:
        push esi
        push 0x8
        push eax
        push eax
        mov eax, va_100d37a0
        mov eax, dword ptr [eax]
        mov dword ptr [esp + 0x4], eax
        pop eax
        call dword ptr [iat_100230c4]
        mov edi, eax
        test edi, edi
        jnz L_100175cf
    L_100175ab:
        push eax
        mov eax, va_100cab54
        cmp dword ptr [eax], 0x0
        pop eax
        jz L_100175cf
        push esi
        call dword ptr [va_10019808]
        test eax, eax
        pop ecx
        jz L_100175d8
        jmp L_1001754c
    L_100175c1:
        push dword ptr [ebp + 0x8]
    L_100175c4:
        push 0x0
        push edi
        call dword ptr [va_100197b0]
        add esp, 0xc
    L_100175cf:
        mov eax, edi
    L_100175d1:
        pop edi
        pop esi
        pop ebp
        ret
    L_100175d5:
        push esi
        jmp L_100175c4
    L_100175d8:
        xor eax, eax
        jmp L_100175d1
    }
}
D3D_HOOK(0x1001752b, crt_calloc_1001752b, "55 8b ec 56 8b 75 08");

// malloc-Kern: Modus 0x100d37a4 == 3 und size <= 0x100d379c: Small-Block 0x10019e39. Modus 2: auf 16 runden
// (0 wird 16), bis 0x1002a99c über 0x1001a5e6 (in 16-Byte-Einheiten). Sonst oder bei Fehlschlag
// HeapAlloc(0x100d37a0, 0) mit auf 16 gerundeter Größe (mindestens 1). Exe: 0x54ecb7.
// FUNCTION: D3D 0x100189cf
__declspec(naked) void* __cdecl crt_heap_alloc_100189cf(size_t /*size*/) {
    __asm {
        mov eax, va_100d37a4
        mov eax, dword ptr [eax]
        push esi
        mov esi, dword ptr [esp + 0x8]
        cmp eax, 0x3
        jnz L_100189f3
        push eax
        mov eax, va_100d379c
        cmp esi, dword ptr [eax]
        pop eax
        ja L_10018a25
        push esi
        call dword ptr [va_10019e39]
        test eax, eax
        pop ecx
        jz L_10018a25
        pop esi
        ret
    L_100189f3:
        cmp eax, 0x2
        jnz L_10018a25
        mov eax, dword ptr [esp + 0x8]
        test eax, eax
        jz L_10018a08
        lea esi, [eax + 0xf]
        and esi, 0xfffffff0
        jmp L_10018a0b
    L_10018a08:
        push 0x10
        pop esi
    L_10018a0b:
        push eax
        mov eax, va_1002a99c
        cmp esi, dword ptr [eax]
        pop eax
        ja L_10018a32
        mov eax, esi
        shr eax, 0x4
        push eax
        call dword ptr [va_1001a5e6]
        test eax, eax
        pop ecx
        jnz L_10018a41
        jmp L_10018a32
    L_10018a25:
        test esi, esi
        jnz L_10018a2c
        push 0x1
        pop esi
    L_10018a2c:
        add esi, 0xf
        and esi, 0xfffffff0
    L_10018a32:
        push esi
        push 0x0
        push eax
        push eax
        mov eax, va_100d37a0
        mov eax, dword ptr [eax]
        mov dword ptr [esp + 0x4], eax
        pop eax
        call dword ptr [iat_100230c4]
    L_10018a41:
        pop esi
        ret
    }
}
D3D_HOOK(0x100189cf, crt_heap_alloc_100189cf, "a1 a4 37 0d 10 56");

// free-Kern: NULL ignorieren. Modus 3: Region über 0x10019ae5 suchen, gefunden 0x10019b10; Modus 2: 0x1001a54a sucht
// Region und Seite, gefunden 0x1001a5a1. Sonst HeapFree(0x100d37a0). EAX beim RET wie im Original. Exe: 0x54ed2b.
// In crt_d3d_0.cpp und crt_d3d_4.cpp heißt der Zugriff auf diese Adresse fn_10018a43.
// FUNCTION: D3D 0x10018a43
__declspec(naked) void __cdecl crt_free_10018a43(void* /*p*/) {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        push esi
        mov esi, dword ptr [ebp + 0x8]
        test esi, esi
        jz L_10018aa9
        mov eax, va_100d37a4
        mov eax, dword ptr [eax]
        cmp eax, 0x3
        jnz L_10018a6f
        push esi
        call dword ptr [va_10019ae5]
        pop ecx
        test eax, eax
        push esi
        jz L_10018a9b
        push eax
        call dword ptr [va_10019b10]
        pop ecx
        pop ecx
        jmp L_10018aa9
    L_10018a6f:
        cmp eax, 0x2
        jnz L_10018a9a
        lea eax, [ebp + 0x8]
        push eax
        lea eax, [ebp - 0x4]
        push eax
        push esi
        call dword ptr [va_1001a54a]
        add esp, 0xc
        test eax, eax
        jz L_10018a9a
        push eax
        push dword ptr [ebp + 0x8]
        push dword ptr [ebp - 0x4]
        call dword ptr [va_1001a5a1]
        add esp, 0xc
        jmp L_10018aa9
    L_10018a9a:
        push esi
    L_10018a9b:
        push 0x0
        push eax
        push eax
        mov eax, va_100d37a0
        mov eax, dword ptr [eax]
        mov dword ptr [esp + 0x4], eax
        pop eax
        call dword ptr [iat_100230d8]
    L_10018aa9:
        pop esi
        leave
        ret
    }
}
D3D_HOOK(0x10018a43, crt_free_10018a43, "55 8b ec 51 56 8b 75 08");

// Heap-Modus wählen: unter NT ab Version 5 (GetVersionExA) 1. Sonst Umgebungsvariable __MSVCRT_HEAP_SELECT
// (0x10023434, großgeschrieben): beginnt sie mit __GLOBAL_HEAP_SELECTED (0x1002341c, strncmp 0x10017930) oder
// enthält sie den großgeschriebenen Programmpfad (0x10017970), gilt die Zahl hinter dem nächsten Komma (0x1001b990,
// bis ';', strtol 0x1001e735 Basis 10), wenn sie 1, 2 oder 3 ist. Sonst über 0x10019823: Linker-Version unter 6
// ergibt 2, sonst 3. Rahmen 0x122c Byte über die Stapelprobe 0x100175e0. Exe: 0x5541c3.
// FUNCTION: D3D 0x10019850
__declspec(naked) int __cdecl crt_heap_select_10019850() {
    __asm {
        push ebp
        mov ebp, esp
        mov eax, 0x122c
        call dword ptr [va_100175e0]
        lea eax, [ebp + 0xffffff68]
        push ebx
        push eax
        mov dword ptr [ebp + 0xffffff68], 0x94
        call dword ptr [iat_10023078]
        test eax, eax
        jz L_10019893
        cmp dword ptr [ebp + 0xffffff78], 0x2
        jnz L_10019893
        cmp dword ptr [ebp + 0xffffff6c], 0x5
        jb L_10019893
        push 0x1
        pop eax
        jmp L_10019995
    L_10019893:
        lea eax, [ebp + 0xffffedd4]
        push 0x1090
        push eax
        push va_10023434
        call dword ptr [iat_100230e0]
        test eax, eax
        jz L_10019982
        xor ebx, ebx
        lea ecx, [ebp + 0xffffedd4]
        cmp byte ptr [ebp + 0xffffedd4], bl
        jz L_100198d5
    L_100198c2:
        mov al, byte ptr [ecx]
        cmp al, 0x61
        jl L_100198d0
        cmp al, 0x7a
        jg L_100198d0
        sub al, 0x20
        mov byte ptr [ecx], al
    L_100198d0:
        inc ecx
        cmp byte ptr [ecx], bl
        jnz L_100198c2
    L_100198d5:
        lea eax, [ebp + 0xffffedd4]
        push 0x16
        push eax
        push va_1002341c
        call dword ptr [va_10017930]
        add esp, 0xc
        test eax, eax
        jnz L_100198f7
        lea eax, [ebp + 0xffffedd4]
        jmp L_10019940
    L_100198f7:
        lea eax, [ebp + 0xfffffe64]
        push 0x104
        push eax
        push ebx
        call dword ptr [iat_100230b0]
        cmp byte ptr [ebp + 0xfffffe64], bl
        lea ecx, [ebp + 0xfffffe64]
        jz L_1001992b
    L_10019918:
        mov al, byte ptr [ecx]
        cmp al, 0x61
        jl L_10019926
        cmp al, 0x7a
        jg L_10019926
        sub al, 0x20
        mov byte ptr [ecx], al
    L_10019926:
        inc ecx
        cmp byte ptr [ecx], bl
        jnz L_10019918
    L_1001992b:
        lea eax, [ebp + 0xfffffe64]
        push eax
        lea eax, [ebp + 0xffffedd4]
        push eax
        call dword ptr [va_10017970]
        pop ecx
        pop ecx
    L_10019940:
        cmp eax, ebx
        jz L_10019982
        push 0x2c
        push eax
        call dword ptr [va_1001b990]
        pop ecx
        cmp eax, ebx
        pop ecx
        jz L_10019982
        inc eax
        mov ecx, eax
        cmp byte ptr [eax], bl
        jz L_10019967
    L_10019959:
        cmp byte ptr [ecx], 0x3b
        jnz L_10019962
        mov byte ptr [ecx], bl
        jmp L_10019963
    L_10019962:
        inc ecx
    L_10019963:
        cmp byte ptr [ecx], bl
        jnz L_10019959
    L_10019967:
        push 0xa
        push ebx
        push eax
        call dword ptr [va_1001e735]
        add esp, 0xc
        cmp eax, 0x2
        jz L_10019995
        cmp eax, 0x3
        jz L_10019995
        cmp eax, 0x1
        jz L_10019995
    L_10019982:
        lea eax, [ebp - 0x4]
        push eax
        call dword ptr [va_10019823]
        cmp byte ptr [ebp - 0x4], 0x6
        pop ecx
        sbb eax, eax
        add eax, 0x3
    L_10019995:
        pop ebx
        leave
        ret
    }
}
D3D_HOOK(0x10019850, crt_heap_select_10019850, "55 8b ec b8 2c 12 00 00");

// Heap der DLL-CRT anlegen: HeapCreate (Flag 1, wenn das Argument 0 ist), Handle nach 0x100d37a0. Heap-Modus von
// 0x10019850 nach 0x100d37a4: 3 = Small-Block-Heap (0x10019a9d mit Grenze 0x3f8), 2 = alter Kleinblock-Heap
// (0x1001a2ee), sonst nichts weiter. Schlägt die Einrichtung fehl: HeapDestroy und 0, sonst 1. Exe: 0x55430b.
// FUNCTION: D3D 0x10019998
__declspec(naked) int __cdecl crt_heap_init_10019998(int /*single_thread*/) {
    __asm {
        xor eax, eax
        push 0x0
        cmp dword ptr [esp + 0x8], eax
        push 0x1000
        setz al
        push eax
        call dword ptr [iat_100230e8]
        test eax, eax
        push ecx
        mov ecx, va_100d37a0
        mov dword ptr [ecx], eax
        pop ecx
        jz L_100199ee
        call dword ptr [va_10019850]
        cmp eax, 0x3
        push ecx
        mov ecx, va_100d37a4
        mov dword ptr [ecx], eax
        pop ecx
        jnz L_100199d4
        push 0x3f8
        call dword ptr [va_10019a9d]
        pop ecx
        jmp L_100199de
    L_100199d4:
        cmp eax, 0x2
        jnz L_100199f1
        call dword ptr [va_1001a2ee]
    L_100199de:
        test eax, eax
        jnz L_100199f1
        push eax
        push eax
        mov eax, va_100d37a0
        mov eax, dword ptr [eax]
        mov dword ptr [esp + 0x4], eax
        pop eax
        call dword ptr [iat_100230e4]
    L_100199ee:
        xor eax, eax
        ret
    L_100199f1:
        push 0x1
        pop eax
        ret
    }
}
D3D_HOOK(0x10019998, crt_heap_init_10019998, "33 c0 6a 00 39 44 24 08");

// Small-Block-Heap einrichten: Regionstabelle mit 16 Einträgen zu 0x14 Byte (0x140) aus dem CRT-Heap, Zeiger nach
// 0x100d3798 und 0x100d378c, 0x100d3790/0x100d3794 auf 0, Grenze nach 0x100d379c, Kapazität 0x10 nach 0x100d3784.
// Ergebnis 1, bei fehlgeschlagenem HeapAlloc 0. Exe: 0x5546df.
// FUNCTION: D3D 0x10019a9d
__declspec(naked) int __cdecl crt_sbh_heap_init_10019a9d(int /*threshold*/) {
    __asm {
        push 0x140
        push 0x0
        push eax
        push eax
        mov eax, va_100d37a0
        mov eax, dword ptr [eax]
        mov dword ptr [esp + 0x4], eax
        pop eax
        call dword ptr [iat_100230c4]
        test eax, eax
        push ecx
        mov ecx, va_100d3798
        mov dword ptr [ecx], eax
        pop ecx
        jnz L_10019aba
        ret
    L_10019aba:
        mov ecx, dword ptr [esp + 0x4]
        push eax
        mov eax, va_100d3790
        and dword ptr [eax], 0x0
        pop eax
        push eax
        mov eax, va_100d3794
        and dword ptr [eax], 0x0
        pop eax
        push 0x1
        push ecx
        mov ecx, va_100d378c
        mov dword ptr [ecx], eax
        pop ecx
        push eax
        mov eax, va_100d379c
        mov dword ptr [eax], ecx
        pop eax
        push eax
        mov eax, va_100d3784
        mov dword ptr [eax], 0x10
        pop eax
        pop eax
        ret
    }
}
D3D_HOOK(0x10019a9d, crt_sbh_heap_init_10019a9d, "68 40 01 00 00 6a 00");

// Region eines Small-Block-Zeigers: Regionstabelle 0x100d3798 (0x100d3794 Einträge zu 0x14 Byte) durchgehen, der
// erste Eintrag mit block - [eintrag+0xc] < 0x100000 (vorzeichenlos) ist das Ergebnis, sonst 0. Exe: 0x554727.
// FUNCTION: D3D 0x10019ae5
__declspec(naked) void* __cdecl crt_sbh_find_region_10019ae5(void* /*block*/) {
    __asm {
        mov eax, va_100d3794
        mov eax, dword ptr [eax]
        lea ecx, [eax + eax*0x4]
        mov eax, va_100d3798
        mov eax, dword ptr [eax]
        lea ecx, [eax + ecx*0x4]
    L_10019af5:
        cmp eax, ecx
        jae L_10019b0d
        mov edx, dword ptr [esp + 0x4]
        sub edx, dword ptr [eax + 0xc]
        cmp edx, 0x100000
        jb L_10019b0f
        add eax, 0x14
        jmp L_10019af5
    L_10019b0d:
        xor eax, eax
    L_10019b0f:
        ret
    }
}
D3D_HOOK(0x10019ae5, crt_sbh_find_region_10019ae5, "a1 94 37 0d 10 8d 0c 80");

// Small-Block freigeben: mit freien Nachbarn verschmelzen, in die passende Freiliste der Gruppe hängen, Belegungsbits
// nachführen. Wird die Gruppe ganz frei, gibt sie die zuvor gemerkte freie Gruppe (0x100d3790/0x100d3788) per
// VirtualFree (MEM_DECOMMIT) zurück, bei ganz freier Region auch Region und Kopf (Tabelle per memmove 0x1001e2a0
// nachgeschoben, Suchzeiger 0x100d378c auf den Anfang), und merkt sich die neue Gruppe. Exe: 0x554752.
// FUNCTION: D3D 0x10019b10
__declspec(naked) void __cdecl crt_sbh_free_block_10019b10(void* /*region*/, void* /*block*/) {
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
        lea ecx, [ecx + eax*0x1 + 0x144]
        mov dword ptr [ebp - 0x10], ecx
        mov ecx, dword ptr [esi]
        dec ecx
        test cl, 0x1
        mov dword ptr [ebp - 0x4], ecx
        jnz L_10019e34
        mov edx, dword ptr [ecx + esi*0x1]
        lea ebx, [ecx + esi*0x1]
        mov dword ptr [ebp - 0xc], edx
        mov edx, dword ptr [esi - 0x4]
        mov dword ptr [ebp - 0x8], edx
        mov edx, dword ptr [ebp - 0xc]
        test dl, 0x1
        mov dword ptr [ebp + 0xc], ebx
        jnz L_10019be6
        sar edx, 0x4
        dec edx
        cmp edx, 0x3f
        jbe L_10019b74
        push 0x3f
        pop edx
    L_10019b74:
        mov ecx, dword ptr [ebx + 0x4]
        cmp ecx, dword ptr [ebx + 0x8]
        jnz L_10019bc8
        cmp edx, 0x20
        jae L_10019b9f
        mov ebx, 0x80000000
        mov ecx, edx
        shr ebx, cl
        lea ecx, [edx + eax*0x1 + 0x4]
        not ebx
        and dword ptr [eax + edi*0x4 + 0x44], ebx
        dec byte ptr [ecx]
        jnz L_10019bc0
        mov ecx, dword ptr [ebp + 0x8]
        and dword ptr [ecx], ebx
        jmp L_10019bc0
    L_10019b9f:
        lea ecx, [edx - 0x20]
        mov ebx, 0x80000000
        shr ebx, cl
        lea ecx, [edx + eax*0x1 + 0x4]
        not ebx
        and dword ptr [eax + edi*0x4 + 0xc4], ebx
        dec byte ptr [ecx]
        jnz L_10019bc0
        mov ecx, dword ptr [ebp + 0x8]
        and dword ptr [ecx + 0x4], ebx
    L_10019bc0:
        mov ecx, dword ptr [ebp - 0x4]
        mov ebx, dword ptr [ebp + 0xc]
        jmp L_10019bcb
    L_10019bc8:
        mov ecx, dword ptr [ebp - 0x4]
    L_10019bcb:
        mov edx, dword ptr [ebx + 0x8]
        mov ebx, dword ptr [ebx + 0x4]
        add ecx, dword ptr [ebp - 0xc]
        mov dword ptr [edx + 0x4], ebx
        mov edx, dword ptr [ebp + 0xc]
        mov dword ptr [ebp - 0x4], ecx
        mov ebx, dword ptr [edx + 0x4]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [ebx + 0x8], edx
    L_10019be6:
        mov edx, ecx
        sar edx, 0x4
        dec edx
        cmp edx, 0x3f
        jbe L_10019bf4
        push 0x3f
        pop edx
    L_10019bf4:
        mov ebx, dword ptr [ebp - 0x8]
        and ebx, 0x1
        mov dword ptr [ebp - 0xc], ebx
        jnz L_10019c97
        sub esi, dword ptr [ebp - 0x8]
        mov ebx, dword ptr [ebp - 0x8]
        sar ebx, 0x4
        push 0x3f
        mov dword ptr [ebp + 0xc], esi
        dec ebx
        pop esi
        cmp ebx, esi
        jbe L_10019c19
        mov ebx, esi
    L_10019c19:
        add ecx, dword ptr [ebp - 0x8]
        mov edx, ecx
        mov dword ptr [ebp - 0x4], ecx
        sar edx, 0x4
        dec edx
        cmp edx, esi
        jbe L_10019c2b
        mov edx, esi
    L_10019c2b:
        cmp ebx, edx
        jz L_10019c92
        mov ecx, dword ptr [ebp + 0xc]
        mov esi, dword ptr [ecx + 0x4]
        cmp esi, dword ptr [ecx + 0x8]
        jnz L_10019c7a
        cmp ebx, 0x20
        jae L_10019c5b
        mov esi, 0x80000000
        mov ecx, ebx
        shr esi, cl
        not esi
        and dword ptr [eax + edi*0x4 + 0x44], esi
        dec byte ptr [ebx + eax*0x1 + 0x4]
        jnz L_10019c7a
        mov ecx, dword ptr [ebp + 0x8]
        and dword ptr [ecx], esi
        jmp L_10019c7a
    L_10019c5b:
        lea ecx, [ebx - 0x20]
        mov esi, 0x80000000
        shr esi, cl
        not esi
        and dword ptr [eax + edi*0x4 + 0xc4], esi
        dec byte ptr [ebx + eax*0x1 + 0x4]
        jnz L_10019c7a
        mov ecx, dword ptr [ebp + 0x8]
        and dword ptr [ecx + 0x4], esi
    L_10019c7a:
        mov ecx, dword ptr [ebp + 0xc]
        mov esi, dword ptr [ecx + 0x8]
        mov ecx, dword ptr [ecx + 0x4]
        mov dword ptr [esi + 0x4], ecx
        mov ecx, dword ptr [ebp + 0xc]
        mov esi, dword ptr [ecx + 0x4]
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esi + 0x8], ecx
    L_10019c92:
        mov esi, dword ptr [ebp + 0xc]
        jmp L_10019c9a
    L_10019c97:
        mov ebx, dword ptr [ebp + 0x8]
    L_10019c9a:
        cmp dword ptr [ebp - 0xc], 0x0
        jnz L_10019ca8
        cmp ebx, edx
        jz L_10019d29
    L_10019ca8:
        mov ecx, dword ptr [ebp - 0x10]
        mov ebx, dword ptr [ecx + edx*0x8 + 0x4]
        lea ecx, [ecx + edx*0x8]
        mov dword ptr [esi + 0x4], ebx
        mov dword ptr [esi + 0x8], ecx
        mov dword ptr [ecx + 0x4], esi
        mov ecx, dword ptr [esi + 0x4]
        mov dword ptr [ecx + 0x8], esi
        mov ecx, dword ptr [esi + 0x4]
        cmp ecx, dword ptr [esi + 0x8]
        jnz L_10019d29
        mov cl, byte ptr [edx + eax*0x1 + 0x4]
        cmp edx, 0x20
        mov byte ptr [ebp + 0xf], cl
        inc cl
        mov byte ptr [edx + eax*0x1 + 0x4], cl
        jae L_10019d00
        cmp byte ptr [ebp + 0xf], 0x0
        jnz L_10019cef
        mov ebx, 0x80000000
        mov ecx, edx
        shr ebx, cl
        mov ecx, dword ptr [ebp + 0x8]
        or dword ptr [ecx], ebx
    L_10019cef:
        mov ebx, 0x80000000
        mov ecx, edx
        shr ebx, cl
        lea eax, [eax + edi*0x4 + 0x44]
        or dword ptr [eax], ebx
        jmp L_10019d29
    L_10019d00:
        cmp byte ptr [ebp + 0xf], 0x0
        jnz L_10019d16
        lea ecx, [edx - 0x20]
        mov ebx, 0x80000000
        shr ebx, cl
        mov ecx, dword ptr [ebp + 0x8]
        or dword ptr [ecx + 0x4], ebx
    L_10019d16:
        lea ecx, [edx - 0x20]
        mov edx, 0x80000000
        shr edx, cl
        lea eax, [eax + edi*0x4 + 0xc4]
        or dword ptr [eax], edx
    L_10019d29:
        mov eax, dword ptr [ebp - 0x4]
        mov dword ptr [esi], eax
        mov dword ptr [eax + esi*0x1 - 0x4], eax
        mov eax, dword ptr [ebp - 0x10]
        dec dword ptr [eax]
        jnz L_10019e34
        mov eax, va_100d3790
        mov eax, dword ptr [eax]
        test eax, eax
        jz L_10019e26
        mov ecx, va_100d3788
        mov ecx, dword ptr [ecx]
        mov esi, iat_100230ec
        shl ecx, 0xf
        add ecx, dword ptr [eax + 0xc]
        mov ebx, 0x8000
        push 0x4000
        push ebx
        push ecx
        call esi
        mov ecx, va_100d3788
        mov ecx, dword ptr [ecx]
        mov eax, va_100d3790
        mov eax, dword ptr [eax]
        mov edx, 0x80000000
        shr edx, cl
        or dword ptr [eax + 0x8], edx
        mov eax, va_100d3790
        mov eax, dword ptr [eax]
        mov ecx, va_100d3788
        mov ecx, dword ptr [ecx]
        mov eax, dword ptr [eax + 0x10]
        and dword ptr [eax + ecx*0x4 + 0xc4], 0x0
        mov eax, va_100d3790
        mov eax, dword ptr [eax]
        mov eax, dword ptr [eax + 0x10]
        dec byte ptr [eax + 0x43]
        mov eax, va_100d3790
        mov eax, dword ptr [eax]
        mov ecx, dword ptr [eax + 0x10]
        cmp byte ptr [ecx + 0x43], 0x0
        jnz L_10019db7
        and dword ptr [eax + 0x4], 0xfffffffe
        mov eax, va_100d3790
        mov eax, dword ptr [eax]
    L_10019db7:
        cmp dword ptr [eax + 0x8], -0x1
        jnz L_10019e26
        push ebx
        push 0x0
        push dword ptr [eax + 0xc]
        call esi
        mov eax, va_100d3790
        mov eax, dword ptr [eax]
        push dword ptr [eax + 0x10]
        push 0x0
        push eax
        push eax
        mov eax, va_100d37a0
        mov eax, dword ptr [eax]
        mov dword ptr [esp + 0x4], eax
        pop eax
        call dword ptr [iat_100230d8]
        mov eax, va_100d3794
        mov eax, dword ptr [eax]
        mov edx, va_100d3798
        mov edx, dword ptr [edx]
        lea eax, [eax + eax*0x4]
        shl eax, 0x2
        mov ecx, eax
        mov eax, va_100d3790
        mov eax, dword ptr [eax]
        sub ecx, eax
        lea ecx, [ecx + edx*0x1 - 0x14]
        push ecx
        lea ecx, [eax + 0x14]
        push ecx
        push eax
        call dword ptr [va_1001e2a0]
        mov eax, dword ptr [ebp + 0x8]
        add esp, 0xc
        push eax
        mov eax, va_100d3794
        dec dword ptr [eax]
        pop eax
        push ecx
        mov ecx, va_100d3790
        cmp eax, dword ptr [ecx]
        pop ecx
        jbe L_10019e1c
        sub dword ptr [ebp + 0x8], 0x14
    L_10019e1c:
        mov eax, va_100d3798
        mov eax, dword ptr [eax]
        push ecx
        mov ecx, va_100d378c
        mov dword ptr [ecx], eax
        pop ecx
    L_10019e26:
        mov eax, dword ptr [ebp + 0x8]
        push eax
        mov eax, va_100d3788
        mov dword ptr [eax], edi
        pop eax
        push ecx
        mov ecx, va_100d3790
        mov dword ptr [ecx], eax
        pop ecx
    L_10019e34:
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
D3D_HOOK(0x10019b10, crt_sbh_free_block_10019b10, "55 8b ec 83 ec 10");

// Small-Block anfordern: Größe samt Kopf auf 16 Byte runden, ab dem Suchzeiger 0x100d378c eine Region mit passender
// Freiliste suchen (Bitmasken), sonst eine Region mit freier Gruppe, sonst neue Region (0x1001a142) und Gruppe
// (0x1001a1f3). Block aus der Freiliste lösen, teilen, Kopf und Belegungsbits setzen, Zeiger hinter dem Kopf liefern.
// Exe: 0x554a7b.
// FUNCTION: D3D 0x10019e39
__declspec(naked) void* __cdecl crt_sbh_alloc_block_10019e39(size_t /*size*/) {
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x14
        mov eax, va_100d3794
        mov eax, dword ptr [eax]
        mov edx, va_100d3798
        mov edx, dword ptr [edx]
        push ebx
        push esi
        lea eax, [eax + eax*0x4]
        push edi
        lea edi, [edx + eax*0x4]
        mov eax, dword ptr [ebp + 0x8]
        mov dword ptr [ebp - 0x4], edi
        lea ecx, [eax + 0x17]
        and ecx, 0xfffffff0
        mov dword ptr [ebp - 0x10], ecx
        sar ecx, 0x4
        dec ecx
        cmp ecx, 0x20
        jge L_10019e79
        or esi, 0xffffffff
        shr esi, cl
        or dword ptr [ebp - 0x8], 0xffffffff
        mov dword ptr [ebp - 0xc], esi
        jmp L_10019e89
    L_10019e79:
        add ecx, -0x20
        or eax, 0xffffffff
        xor esi, esi
        shr eax, cl
        mov dword ptr [ebp - 0xc], esi
        mov dword ptr [ebp - 0x8], eax
    L_10019e89:
        mov eax, va_100d378c
        mov eax, dword ptr [eax]
        mov ebx, eax
        cmp ebx, edi
        mov dword ptr [ebp + 0x8], ebx
        jae L_10019eb0
    L_10019e97:
        mov ecx, dword ptr [ebx + 0x4]
        mov edi, dword ptr [ebx]
        and ecx, dword ptr [ebp - 0x8]
        and edi, esi
        or ecx, edi
        jnz L_10019eb0
        add ebx, 0x14
        cmp ebx, dword ptr [ebp - 0x4]
        mov dword ptr [ebp + 0x8], ebx
        jb L_10019e97
    L_10019eb0:
        cmp ebx, dword ptr [ebp - 0x4]
        jnz L_10019f2e
        mov ebx, edx
    L_10019eb7:
        cmp ebx, eax
        mov dword ptr [ebp + 0x8], ebx
        jae L_10019ed3
        mov ecx, dword ptr [ebx + 0x4]
        mov edi, dword ptr [ebx]
        and ecx, dword ptr [ebp - 0x8]
        and edi, esi
        or ecx, edi
        jnz L_10019ed1
        add ebx, 0x14
        jmp L_10019eb7
    L_10019ed1:
        cmp ebx, eax
    L_10019ed3:
        jnz L_10019f2e
    L_10019ed5:
        cmp ebx, dword ptr [ebp - 0x4]
        jae L_10019eeb
        cmp dword ptr [ebx + 0x8], 0x0
        jnz L_10019ee8
        add ebx, 0x14
        mov dword ptr [ebp + 0x8], ebx
        jmp L_10019ed5
    L_10019ee8:
        cmp ebx, dword ptr [ebp - 0x4]
    L_10019eeb:
        jnz L_10019f13
        mov ebx, edx
    L_10019eef:
        cmp ebx, eax
        mov dword ptr [ebp + 0x8], ebx
        jae L_10019f03
        cmp dword ptr [ebx + 0x8], 0x0
        jnz L_10019f01
        add ebx, 0x14
        jmp L_10019eef
    L_10019f01:
        cmp ebx, eax
    L_10019f03:
        jnz L_10019f13
        call dword ptr [va_1001a142]
        mov ebx, eax
        test ebx, ebx
        mov dword ptr [ebp + 0x8], ebx
        jz L_10019f27
    L_10019f13:
        push ebx
        call dword ptr [va_1001a1f3]
        pop ecx
        mov ecx, dword ptr [ebx + 0x10]
        mov dword ptr [ecx], eax
        mov eax, dword ptr [ebx + 0x10]
        cmp dword ptr [eax], -0x1
        jnz L_10019f2e
    L_10019f27:
        xor eax, eax
        jmp L_1001a13d
    L_10019f2e:
        push eax
        mov eax, va_100d378c
        mov dword ptr [eax], ebx
        pop eax
        mov eax, dword ptr [ebx + 0x10]
        mov edx, dword ptr [eax]
        cmp edx, -0x1
        mov dword ptr [ebp - 0x4], edx
        jz L_10019f55
        mov ecx, dword ptr [eax + edx*0x4 + 0xc4]
        mov edi, dword ptr [eax + edx*0x4 + 0x44]
        and ecx, dword ptr [ebp - 0x8]
        and edi, esi
        or ecx, edi
        jnz L_10019f8c
    L_10019f55:
        mov edx, dword ptr [eax + 0xc4]
        mov esi, dword ptr [eax + 0x44]
        and edx, dword ptr [ebp - 0x8]
        and esi, dword ptr [ebp - 0xc]
        and dword ptr [ebp - 0x4], 0x0
        lea ecx, [eax + 0x44]
        or edx, esi
        mov esi, dword ptr [ebp - 0xc]
        jnz L_10019f89
    L_10019f72:
        mov edx, dword ptr [ecx + 0x84]
        inc dword ptr [ebp - 0x4]
        and edx, dword ptr [ebp - 0x8]
        add ecx, 0x4
        mov edi, esi
        and edi, dword ptr [ecx]
        or edx, edi
        jz L_10019f72
    L_10019f89:
        mov edx, dword ptr [ebp - 0x4]
    L_10019f8c:
        mov ecx, edx
        xor edi, edi
        imul ecx, ecx, 0x204
        lea ecx, [ecx + eax*0x1 + 0x144]
        mov dword ptr [ebp - 0xc], ecx
        mov ecx, dword ptr [eax + edx*0x4 + 0x44]
        and ecx, esi
        jnz L_10019fb5
        mov ecx, dword ptr [eax + edx*0x4 + 0xc4]
        push 0x20
        and ecx, dword ptr [ebp - 0x8]
        pop edi
    L_10019fb5:
        test ecx, ecx
        jl L_10019fbe
        shl ecx, 0x1
        inc edi
        jmp L_10019fb5
    L_10019fbe:
        mov ecx, dword ptr [ebp - 0xc]
        mov edx, dword ptr [ecx + edi*0x8 + 0x4]
        mov ecx, dword ptr [edx]
        sub ecx, dword ptr [ebp - 0x10]
        mov esi, ecx
        mov dword ptr [ebp - 0x8], ecx
        sar esi, 0x4
        dec esi
        cmp esi, 0x3f
        jle L_10019fdb
        push 0x3f
        pop esi
    L_10019fdb:
        cmp esi, edi
        jz L_1001a0f0
        mov ecx, dword ptr [edx + 0x4]
        cmp ecx, dword ptr [edx + 0x8]
        jnz L_1001a04c
        cmp edi, 0x20
        jge L_1001a01b
        mov ebx, 0x80000000
        mov ecx, edi
        shr ebx, cl
        mov ecx, dword ptr [ebp - 0x4]
        lea edi, [eax + edi*0x1 + 0x4]
        not ebx
        mov dword ptr [ebp - 0x14], ebx
        and ebx, dword ptr [eax + ecx*0x4 + 0x44]
        mov dword ptr [eax + ecx*0x4 + 0x44], ebx
        dec byte ptr [edi]
        jnz L_1001a049
        mov ebx, dword ptr [ebp + 0x8]
        mov ecx, dword ptr [ebp - 0x14]
        and dword ptr [ebx], ecx
        jmp L_1001a04c
    L_1001a01b:
        lea ecx, [edi - 0x20]
        mov ebx, 0x80000000
        shr ebx, cl
        mov ecx, dword ptr [ebp - 0x4]
        lea edi, [eax + edi*0x1 + 0x4]
        lea ecx, [eax + ecx*0x4 + 0xc4]
        not ebx
        and dword ptr [ecx], ebx
        dec byte ptr [edi]
        mov dword ptr [ebp - 0x14], ebx
        jnz L_1001a049
        mov ebx, dword ptr [ebp + 0x8]
        mov ecx, dword ptr [ebp - 0x14]
        and dword ptr [ebx + 0x4], ecx
        jmp L_1001a04c
    L_1001a049:
        mov ebx, dword ptr [ebp + 0x8]
    L_1001a04c:
        mov ecx, dword ptr [edx + 0x8]
        mov edi, dword ptr [edx + 0x4]
        cmp dword ptr [ebp - 0x8], 0x0
        mov dword ptr [ecx + 0x4], edi
        mov ecx, dword ptr [edx + 0x4]
        mov edi, dword ptr [edx + 0x8]
        mov dword ptr [ecx + 0x8], edi
        jz L_1001a0fc
        mov ecx, dword ptr [ebp - 0xc]
        mov edi, dword ptr [ecx + esi*0x8 + 0x4]
        lea ecx, [ecx + esi*0x8]
        mov dword ptr [edx + 0x4], edi
        mov dword ptr [edx + 0x8], ecx
        mov dword ptr [ecx + 0x4], edx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [edx + 0x4]
        cmp ecx, dword ptr [edx + 0x8]
        jnz L_1001a0ed
        mov cl, byte ptr [esi + eax*0x1 + 0x4]
        cmp esi, 0x20
        mov byte ptr [ebp + 0xb], cl
        jge L_1001a0be
        inc cl
        cmp byte ptr [ebp + 0xb], 0x0
        mov byte ptr [esi + eax*0x1 + 0x4], cl
        jnz L_1001a0ac
        mov edi, 0x80000000
        mov ecx, esi
        shr edi, cl
        or dword ptr [ebx], edi
    L_1001a0ac:
        mov edi, 0x80000000
        mov ecx, esi
        shr edi, cl
        mov ecx, dword ptr [ebp - 0x4]
        or dword ptr [eax + ecx*0x4 + 0x44], edi
        jmp L_1001a0ed
    L_1001a0be:
        inc cl
        cmp byte ptr [ebp + 0xb], 0x0
        mov byte ptr [esi + eax*0x1 + 0x4], cl
        jnz L_1001a0d7
        lea ecx, [esi - 0x20]
        mov edi, 0x80000000
        shr edi, cl
        or dword ptr [ebx + 0x4], edi
    L_1001a0d7:
        mov ecx, dword ptr [ebp - 0x4]
        lea edi, [eax + ecx*0x4 + 0xc4]
        lea ecx, [esi - 0x20]
        mov esi, 0x80000000
        shr esi, cl
        or dword ptr [edi], esi
    L_1001a0ed:
        mov ecx, dword ptr [ebp - 0x8]
    L_1001a0f0:
        test ecx, ecx
        jz L_1001a0ff
        mov dword ptr [edx], ecx
        mov dword ptr [ecx + edx*0x1 - 0x4], ecx
        jmp L_1001a0ff
    L_1001a0fc:
        mov ecx, dword ptr [ebp - 0x8]
    L_1001a0ff:
        mov esi, dword ptr [ebp - 0x10]
        add edx, ecx
        lea ecx, [esi + 0x1]
        mov dword ptr [edx], ecx
        mov dword ptr [edx + esi*0x1 - 0x4], ecx
        mov esi, dword ptr [ebp - 0xc]
        mov ecx, dword ptr [esi]
        test ecx, ecx
        lea edi, [ecx + 0x1]
        mov dword ptr [esi], edi
        jnz L_1001a135
        push eax
        mov eax, va_100d3790
        cmp ebx, dword ptr [eax]
        pop eax
        jnz L_1001a135
        mov ecx, dword ptr [ebp - 0x4]
        push eax
        mov eax, va_100d3788
        cmp ecx, dword ptr [eax]
        pop eax
        jnz L_1001a135
        push eax
        mov eax, va_100d3790
        and dword ptr [eax], 0x0
        pop eax
    L_1001a135:
        mov ecx, dword ptr [ebp - 0x4]
        mov dword ptr [eax], ecx
        lea eax, [edx + 0x4]
    L_1001a13d:
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
D3D_HOOK(0x10019e39, crt_sbh_alloc_block_10019e39, "55 8b ec 83 ec 14");

// Neue Small-Block-Region: ist die Tabelle voll (0x100d3794 == 0x100d3784), per HeapReAlloc um 16 Einträge
// vergrößern. Dann Kopf mit 0x41c4 Byte (HeapAlloc, genullt) und 1 MB Adressraum (VirtualAlloc MEM_RESERVE) holen,
// Eintrag füllen, Zähler erhöhen und den Eintrag liefern; bei Fehler den Kopf zurückgeben und 0. Exe: 0x554d84.
// FUNCTION: D3D 0x1001a142
__declspec(naked) void* __cdecl crt_sbh_new_region_1001a142() {
    __asm {
        mov eax, va_100d3794
        mov eax, dword ptr [eax]
        mov ecx, va_100d3784
        mov ecx, dword ptr [ecx]
        push esi
        push edi
        xor edi, edi
        cmp eax, ecx
        jnz L_1001a185
        lea eax, [ecx + ecx*0x4 + 0x50]
        shl eax, 0x2
        push eax
        push eax
        push eax
        mov eax, va_100d3798
        mov eax, dword ptr [eax]
        mov dword ptr [esp + 0x4], eax
        pop eax
        push edi
        push eax
        push eax
        mov eax, va_100d37a0
        mov eax, dword ptr [eax]
        mov dword ptr [esp + 0x4], eax
        pop eax
        call dword ptr [iat_10023094]
        cmp eax, edi
        jz L_1001a1d5
        push eax
        mov eax, va_100d3784
        add dword ptr [eax], 0x10
        pop eax
        push ecx
        mov ecx, va_100d3798
        mov dword ptr [ecx], eax
        pop ecx
        mov eax, va_100d3794
        mov eax, dword ptr [eax]
    L_1001a185:
        mov ecx, va_100d3798
        mov ecx, dword ptr [ecx]
        push 0x41c4
        push 0x8
        lea eax, [eax + eax*0x4]
        push eax
        push eax
        mov eax, va_100d37a0
        mov eax, dword ptr [eax]
        mov dword ptr [esp + 0x4], eax
        pop eax
        lea esi, [ecx + eax*0x4]
        call dword ptr [iat_100230c4]
        cmp eax, edi
        mov dword ptr [esi + 0x10], eax
        jz L_1001a1d5
        push 0x4
        push 0x2000
        push 0x100000
        push edi
        call dword ptr [iat_100230f0]
        cmp eax, edi
        mov dword ptr [esi + 0xc], eax
        jnz L_1001a1d9
        push dword ptr [esi + 0x10]
        push edi
        push eax
        push eax
        mov eax, va_100d37a0
        mov eax, dword ptr [eax]
        mov dword ptr [esp + 0x4], eax
        pop eax
        call dword ptr [iat_100230d8]
    L_1001a1d5:
        xor eax, eax
        jmp L_1001a1f0
    L_1001a1d9:
        or dword ptr [esi + 0x8], 0xffffffff
        mov dword ptr [esi], edi
        mov dword ptr [esi + 0x4], edi
        push eax
        mov eax, va_100d3794
        inc dword ptr [eax]
        pop eax
        mov eax, dword ptr [esi + 0x10]
        or dword ptr [eax], 0xffffffff
        mov eax, esi
    L_1001a1f0:
        pop edi
        pop esi
        ret
    }
}
D3D_HOOK(0x1001a142, crt_sbh_new_region_1001a142, "a1 94 37 0d 10 8b 0d 84 37 0d 10");

// Erste freie Gruppe einer Region (höchstes gesetztes Bit in [region+8]) einrichten: 63 leere Freilisten, 32 KB per
// VirtualAlloc (MEM_COMMIT) festlegen, die acht Seiten als je einen freien Block verketten, Bits nachführen.
// Liefert die Gruppennummer, -1 wenn VirtualAlloc scheitert. Exe: 0x554e35.
// FUNCTION: D3D 0x1001a1f3
__declspec(naked) int __cdecl crt_sbh_new_group_1001a1f3(void* /*region*/) {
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
    L_1001a205:
        test eax, eax
        jl L_1001a20e
        shl eax, 0x1
        inc ebx
        jmp L_1001a205
    L_1001a20e:
        mov eax, ebx
        push 0x3f
        imul eax, eax, 0x204
        pop edx
        lea eax, [eax + esi*0x1 + 0x144]
        mov dword ptr [ebp - 0x4], eax
    L_1001a223:
        mov dword ptr [eax + 0x8], eax
        mov dword ptr [eax + 0x4], eax
        add eax, 0x8
        dec edx
        jnz L_1001a223
        mov edi, ebx
        push 0x4
        shl edi, 0xf
        add edi, dword ptr [ecx + 0xc]
        push 0x1000
        push 0x8000
        push edi
        call dword ptr [iat_100230f0]
        test eax, eax
        jnz L_1001a256
        or eax, 0xffffffff
        jmp L_1001a2e9
    L_1001a256:
        lea edx, [edi + 0x7000]
        cmp edi, edx
        ja L_1001a29c
        lea eax, [edi + 0x10]
    L_1001a263:
        or dword ptr [eax - 0x8], 0xffffffff
        or dword ptr [eax + 0xfec], 0xffffffff
        lea ecx, [eax + 0xffc]
        mov dword ptr [eax - 0x4], 0xff0
        mov dword ptr [eax], ecx
        lea ecx, [eax + 0xffffeffc]
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [eax + 0xfe8], 0xff0
        add eax, 0x1000
        lea ecx, [eax - 0x10]
        cmp ecx, edx
        jbe L_1001a263
    L_1001a29c:
        mov eax, dword ptr [ebp - 0x4]
        lea ecx, [edi + 0xc]
        add eax, 0x1f8
        push 0x1
        pop edi
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [ecx + 0x8], eax
        lea ecx, [edx + 0xc]
        mov dword ptr [eax + 0x8], ecx
        mov dword ptr [ecx + 0x4], eax
        and dword ptr [esi + ebx*0x4 + 0x44], 0x0
        mov dword ptr [esi + ebx*0x4 + 0xc4], edi
        mov al, byte ptr [esi + 0x43]
        mov cl, al
        inc cl
        test al, al
        mov eax, dword ptr [ebp + 0x8]
        mov byte ptr [esi + 0x43], cl
        jnz L_1001a2d9
        or dword ptr [eax + 0x4], edi
    L_1001a2d9:
        mov edx, 0x80000000
        mov ecx, ebx
        shr edx, cl
        not edx
        and dword ptr [eax + 0x8], edx
        mov eax, ebx
    L_1001a2e9:
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
D3D_HOOK(0x1001a1f3, crt_sbh_new_group_1001a1f3, "55 8b ec 51 8b 4d 08");

// Neue Region des alten Kleinblock-Heaps: Kopf 0x2020 Byte (beim ersten Mal der statische Kopf 0x10028978, sonst
// HeapAlloc auf 0x100d37a0), 4 MB Adressraum reservieren (0x400000 ist hier eine Größe), die ersten 64 KB festlegen,
// nullen und als freie Seiten (0xf0 Absätze) eintragen, Kopf in die Ringliste einhängen. Rückgabe: Regionskopf
// oder 0. Exe: 0x555226.
// FUNCTION: D3D 0x1001a2ee
__declspec(naked) void* __cdecl crt_region_new_1001a2ee() {
    __asm {
        push eax
        mov eax, va_10028988
        cmp dword ptr [eax], -0x1
        pop eax
        push ebx
        push ebp
        push esi
        push edi
        jnz L_1001a302
        mov esi, va_10028978
        jmp L_1001a31f
    L_1001a302:
        push 0x2020
        push 0x0
        push eax
        push eax
        mov eax, va_100d37a0
        mov eax, dword ptr [eax]
        mov dword ptr [esp + 0x4], eax
        pop eax
        call dword ptr [iat_100230c4]
        mov esi, eax
        test esi, esi
        jz L_1001a42b
    L_1001a31f:
        mov ebp, iat_100230f0
        push 0x4
        push 0x2000
        push 0x400000
        push 0x0
        call ebp
        mov edi, eax
        test edi, edi
        jz L_1001a414
        push 0x4
        mov ebx, 0x10000
        push 0x1000
        push ebx
        push edi
        call ebp
        test eax, eax
        jz L_1001a406
        mov eax, va_10028978
        cmp esi, eax
        jnz L_1001a37e
        push eax
        mov eax, va_10028978
        cmp dword ptr [eax], 0x0
        pop eax
        jnz L_1001a36e
        push ecx
        mov ecx, va_10028978
        mov dword ptr [ecx], eax
        pop ecx
    L_1001a36e:
        push eax
        mov eax, va_1002897c
        cmp dword ptr [eax], 0x0
        pop eax
        jnz L_1001a393
        push ecx
        mov ecx, va_1002897c
        mov dword ptr [ecx], eax
        pop ecx
        jmp L_1001a393
    L_1001a37e:
        mov dword ptr [esi], eax
        mov eax, va_1002897c
        mov eax, dword ptr [eax]
        mov dword ptr [esi + 0x4], eax
        push eax
        mov eax, va_1002897c
        mov dword ptr [eax], esi
        pop eax
        mov eax, dword ptr [esi + 0x4]
        mov dword ptr [eax], esi
    L_1001a393:
        lea eax, [edi + 0x400000]
        lea ecx, [esi + 0x98]
        mov dword ptr [esi + 0x14], eax
        lea eax, [esi + 0x18]
        mov dword ptr [esi + 0xc], ecx
        mov dword ptr [esi + 0x10], edi
        mov dword ptr [esi + 0x8], eax
        xor ebp, ebp
        mov ecx, 0xf1
    L_1001a3b5:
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
        jl L_1001a3b5
        push ebx
        push 0x0
        push edi
        call dword ptr [va_100197b0]
        add esp, 0xc
    L_1001a3de:
        mov eax, dword ptr [esi + 0x10]
        add eax, ebx
        cmp edi, eax
        jae L_1001a402
        or byte ptr [edi + 0xf8], 0xff
        lea eax, [edi + 0x8]
        mov dword ptr [edi], eax
        mov dword ptr [edi + 0x4], 0xf0
        add edi, 0x1000
        jmp L_1001a3de
    L_1001a402:
        mov eax, esi
        jmp L_1001a42d
    L_1001a406:
        push 0x8000
        push 0x0
        push edi
        call dword ptr [iat_100230ec]
    L_1001a414:
        push eax
        mov eax, va_10028978
        cmp esi, eax
        pop eax
        jz L_1001a42b
        push esi
        push 0x0
        push eax
        push eax
        mov eax, va_100d37a0
        mov eax, dword ptr [eax]
        mov dword ptr [esp + 0x4], eax
        pop eax
        call dword ptr [iat_100230d8]
    L_1001a42b:
        xor eax, eax
    L_1001a42d:
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
}
D3D_HOOK(0x1001a2ee, crt_region_new_1001a2ee, "83 3d 88 89 02 10 ff");

// Region freigeben: Adressraum per VirtualFree (MEM_RELEASE), Suchzeiger 0x1002a998 weiterrücken, Kopf aus der
// Ringliste lösen und per HeapFree freigeben; der statische Kopf 0x10028978 wird nur als leer markiert
// (+0x10 = -1). Exe: 0x55536a.
// FUNCTION: D3D 0x1001a432
__declspec(naked) void __cdecl crt_region_release_1001a432(void* /*region*/) {
    __asm {
        push esi
        mov esi, dword ptr [esp + 0x8]
        push 0x8000
        push 0x0
        push dword ptr [esi + 0x10]
        call dword ptr [iat_100230ec]
        push eax
        mov eax, va_1002a998
        cmp dword ptr [eax], esi
        pop eax
        jnz L_1001a457
        mov eax, dword ptr [esi + 0x4]
        push ecx
        mov ecx, va_1002a998
        mov dword ptr [ecx], eax
        pop ecx
    L_1001a457:
        push eax
        mov eax, va_10028978
        cmp esi, eax
        pop eax
        jz L_1001a47f
        mov eax, dword ptr [esi + 0x4]
        mov ecx, dword ptr [esi]
        push esi
        push 0x0
        mov dword ptr [eax], ecx
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [esi + 0x4]
        mov dword ptr [eax + 0x4], ecx
        push eax
        push eax
        mov eax, va_100d37a0
        mov eax, dword ptr [eax]
        mov dword ptr [esp + 0x4], eax
        pop eax
        call dword ptr [iat_100230d8]
        pop esi
        ret
    L_1001a47f:
        push eax
        mov eax, va_10028988
        or dword ptr [eax], 0xffffffff
        pop eax
        pop esi
        ret
    }
}
D3D_HOOK(0x1001a432, crt_region_release_1001a432, "56 8b 74 24 08 68 00 80 00 00");

// Bis zu count ganz freie Seiten (Eintrag 0xf0) aller Regionen per VirtualFree (MEM_DECOMMIT) zurückgeben, von
// hinten nach vorn, 0x100cab58 herunterzählen und die erste freie Seite in +0xc merken; ist danach eine Region
// ganz leer, wird sie über 0x1001a432 freigegeben. Exe: 0x5553c0.
// FUNCTION: D3D 0x1001a488
__declspec(naked) void __cdecl crt_region_decommit_1001a488(int /*count*/) {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        push ebx
        push esi
        mov esi, va_1002897c
        mov esi, dword ptr [esi]
        push edi
    L_1001a495:
        cmp dword ptr [esi + 0x10], -0x1
        jz L_1001a533
        and dword ptr [ebp - 0x4], 0x0
        lea edi, [esi + 0x2010]
        mov ebx, 0x3ff000
    L_1001a4ae:
        cmp dword ptr [edi], 0xf0
        jnz L_1001a4ef
        mov eax, ebx
        push 0x4000
        add eax, dword ptr [esi + 0x10]
        push 0x1000
        push eax
        call dword ptr [iat_100230ec]
        test eax, eax
        jz L_1001a4ef
        or dword ptr [edi], 0xffffffff
        push eax
        mov eax, va_100cab58
        dec dword ptr [eax]
        pop eax
        mov eax, dword ptr [esi + 0xc]
        test eax, eax
        jz L_1001a4e4
        cmp eax, edi
        jbe L_1001a4e7
    L_1001a4e4:
        mov dword ptr [esi + 0xc], edi
    L_1001a4e7:
        inc dword ptr [ebp - 0x4]
        dec dword ptr [ebp + 0x8]
        jz L_1001a4fc
    L_1001a4ef:
        sub ebx, 0x1000
        sub edi, 0x8
        test ebx, ebx
        jge L_1001a4ae
    L_1001a4fc:
        cmp dword ptr [ebp - 0x4], 0x0
        mov ecx, esi
        mov esi, dword ptr [esi + 0x4]
        jz L_1001a533
        cmp dword ptr [ecx + 0x18], -0x1
        jnz L_1001a533
        push 0x1
        lea eax, [ecx + 0x20]
        pop edx
    L_1001a513:
        cmp dword ptr [eax], -0x1
        jnz L_1001a524
        inc edx
        add eax, 0x8
        cmp edx, 0x400
        jl L_1001a513
    L_1001a524:
        cmp edx, 0x400
        jnz L_1001a533
        push ecx
        call dword ptr [va_1001a432]
        pop ecx
    L_1001a533:
        push eax
        mov eax, va_1002897c
        cmp esi, dword ptr [eax]
        pop eax
        jz L_1001a545
        cmp dword ptr [ebp + 0x8], 0x0
        jg L_1001a495
    L_1001a545:
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
D3D_HOOK(0x1001a488, crt_region_decommit_1001a488, "55 8b ec 51 53 56");

// Region des alten Kleinblock-Heaps zu p suchen (Ringliste ab 0x10028978). Nur bei 16-Byte-Ausrichtung und
// Seitenoffset ab 0x100: *region und *page setzen und die Adresse des Belegungsbytes liefern, sonst 0.
// Exe: 0x555482.
// FUNCTION: D3D 0x1001a54a
__declspec(naked) uint8_t* __cdecl crt_region_find_1001a54a(void* /*p*/, void** /*region*/, void** /*page*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        mov edx, va_10028978
        push esi
        mov ecx, edx
    L_1001a556:
        cmp eax, dword ptr [ecx + 0x10]
        jbe L_1001a560
        cmp eax, dword ptr [ecx + 0x14]
        jb L_1001a568
    L_1001a560:
        mov ecx, dword ptr [ecx]
        cmp ecx, edx
        jz L_1001a59d
        jmp L_1001a556
    L_1001a568:
        test al, 0xf
        jnz L_1001a59d
        mov esi, eax
        mov edx, 0x100
        and esi, 0xfff
        cmp esi, edx
        jb L_1001a59d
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
        lea eax, [eax + ecx*0x1 + 0x8]
        ret
    L_1001a59d:
        xor eax, eax
        pop esi
        ret
    }
}
D3D_HOOK(0x1001a54a, crt_region_find_1001a54a, "8b 44 24 04 ba 78 89 02 10");

// Kleinblock freigeben: die Absatzzahl aus dem Belegungsbyte geht zurück in den Seiteneintrag der Region, das Byte
// wird 0, der Größenhinweis +4 auf 0xf1. Wird die Seite ganz frei, zählt 0x100cab58 hoch; bei 32 freien Seiten
// werden 16 davon über 0x1001a488 zurückgegeben. Exe: 0x5554d9.
// FUNCTION: D3D 0x1001a5a1
__declspec(naked) void __cdecl crt_region_free_block_1001a5a1(void* /*region*/, void* /*page*/, uint8_t* /*map*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        mov ecx, dword ptr [esp + 0x8]
        sub ecx, dword ptr [eax + 0x10]
        sar ecx, 0xc
        lea eax, [eax + ecx*0x8 + 0x18]
        mov ecx, dword ptr [esp + 0xc]
        movzx edx, byte ptr [ecx]
        add dword ptr [eax], edx
        and byte ptr [ecx], 0x0
        cmp dword ptr [eax], 0xf0
        mov dword ptr [eax + 0x4], 0xf1
        jnz L_1001a5e5
        push eax
        mov eax, va_100cab58
        inc dword ptr [eax]
        pop eax
        push eax
        mov eax, va_100cab58
        cmp dword ptr [eax], 0x20
        pop eax
        jnz L_1001a5e5
        push 0x10
        call dword ptr [va_1001a488]
        pop ecx
    L_1001a5e5:
        ret
    }
}
D3D_HOOK(0x1001a5a1, crt_region_free_block_1001a5a1, "8b 44 24 04 8b 4c 24 08");

// n Absätze (16 Byte) im alten Kleinblock-Heap belegen: ab Region 0x1002a998 erst ab dem Merker +8, dann von vorn
// jede Seite mit genug freien Absätzen über 0x1001a7ee probieren; sonst reservierte Seiten nachfestlegen (bis 16
// am Stück) oder eine neue Region über 0x1001a2ee anlegen. Rückgabe: Blockadresse oder 0. Exe: 0x55551e.
// FUNCTION: D3D 0x1001a5e6
__declspec(naked) void* __cdecl crt_region_alloc_1001a5e6(size_t /*n*/) {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        push ecx
        push ebx
        push esi
        mov esi, va_1002a998
        mov esi, dword ptr [esi]
        push edi
    L_1001a5f4:
        mov edx, dword ptr [esi + 0x10]
        cmp edx, -0x1
        jz L_1001a69f
        mov edi, dword ptr [esi + 0x8]
        lea ecx, [esi + 0x2018]
        mov eax, edi
        sub eax, esi
        sub eax, 0x18
        sar eax, 0x3
        shl eax, 0xc
        add eax, edx
        cmp edi, ecx
        mov dword ptr [ebp - 0x4], eax
        jae L_1001a659
    L_1001a61f:
        mov ecx, dword ptr [edi]
        mov ebx, dword ptr [ebp + 0x8]
        cmp ecx, ebx
        jl L_1001a642
        cmp dword ptr [edi + 0x4], ebx
        jbe L_1001a642
        push ebx
        push ecx
        push eax
        call dword ptr [va_1001a7ee]
        add esp, 0xc
        test eax, eax
        jnz L_1001a6b1
        mov eax, dword ptr [ebp - 0x4]
        mov dword ptr [edi + 0x4], ebx
    L_1001a642:
        add edi, 0x8
        lea ecx, [esi + 0x2018]
        add eax, 0x1000
        cmp edi, ecx
        mov dword ptr [ebp - 0x4], eax
        jb L_1001a61f
        jmp L_1001a65c
    L_1001a659:
        mov ebx, dword ptr [ebp + 0x8]
    L_1001a65c:
        mov eax, dword ptr [esi + 0x8]
        mov ecx, dword ptr [esi + 0x10]
        lea edi, [esi + 0x18]
        mov dword ptr [ebp - 0x8], eax
        cmp edi, eax
        mov dword ptr [ebp - 0x4], ecx
        jae L_1001a6a2
    L_1001a66f:
        mov eax, dword ptr [edi]
        cmp eax, ebx
        jl L_1001a68e
        cmp dword ptr [edi + 0x4], ebx
        jbe L_1001a68e
        push ebx
        push eax
        push dword ptr [ebp - 0x4]
        call dword ptr [va_1001a7ee]
        add esp, 0xc
        test eax, eax
        jnz L_1001a6b1
        mov dword ptr [edi + 0x4], ebx
    L_1001a68e:
        add dword ptr [ebp - 0x4], 0x1000
        add edi, 0x8
        cmp edi, dword ptr [ebp - 0x8]
        jb L_1001a66f
        jmp L_1001a6a2
    L_1001a69f:
        mov ebx, dword ptr [ebp + 0x8]
    L_1001a6a2:
        mov esi, dword ptr [esi]
        push eax
        mov eax, va_1002a998
        cmp esi, dword ptr [eax]
        pop eax
        jz L_1001a6c1
        jmp L_1001a5f4
    L_1001a6b1:
        push eax
        mov eax, va_1002a998
        mov dword ptr [eax], esi
        pop eax
        sub dword ptr [edi], ebx
        mov dword ptr [esi + 0x8], edi
        jmp L_1001a7e9
    L_1001a6c1:
        mov eax, va_10028978
        mov edi, eax
    L_1001a6c8:
        cmp dword ptr [edi + 0x10], -0x1
        jz L_1001a6d4
        cmp dword ptr [edi + 0xc], 0x0
        jnz L_1001a6e0
    L_1001a6d4:
        mov edi, dword ptr [edi]
        cmp edi, eax
        jz L_1001a7b5
        jmp L_1001a6c8
    L_1001a6e0:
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
        jnz L_1001a70f
    L_1001a6fe:
        cmp dword ptr [ebp - 0x4], 0x10
        jge L_1001a70f
        add eax, 0x8
        inc dword ptr [ebp - 0x4]
        cmp dword ptr [eax], -0x1
        jz L_1001a6fe
    L_1001a70f:
        mov eax, dword ptr [ebp - 0x4]
        push 0x4
        shl eax, 0xc
        push 0x1000
        push eax
        push esi
        mov dword ptr [ebp - 0x8], eax
        call dword ptr [iat_100230f0]
        cmp eax, esi
        jnz L_1001a7e7
        push 0x0
        push dword ptr [ebp - 0x8]
        push esi
        call dword ptr [va_100197b0]
        mov edx, dword ptr [ebp - 0x4]
        add esp, 0xc
        test edx, edx
        mov ecx, ebx
        jle L_1001a776
        lea eax, [esi + 0x4]
        mov dword ptr [ebp - 0x4], edx
    L_1001a74c:
        or byte ptr [eax + 0xf4], 0xff
        lea edx, [eax + 0x4]
        mov dword ptr [eax - 0x4], edx
        mov edx, 0xf0
        mov dword ptr [eax], edx
        mov dword ptr [ecx], edx
        mov dword ptr [ecx + 0x4], 0xf1
        add eax, 0x1000
        add ecx, 0x8
        dec dword ptr [ebp - 0x4]
        jnz L_1001a74c
    L_1001a776:
        push eax
        mov eax, va_1002a998
        mov dword ptr [eax], edi
        pop eax
        lea eax, [edi + 0x2018]
    L_1001a782:
        cmp ecx, eax
        jae L_1001a792
        cmp dword ptr [ecx], -0x1
        jz L_1001a790
        add ecx, 0x8
        jmp L_1001a782
    L_1001a790:
        cmp ecx, eax
    L_1001a792:
        sbb eax, eax
        and eax, ecx
        mov dword ptr [edi + 0xc], eax
        mov eax, dword ptr [ebp + 0x8]
        mov byte ptr [esi + 0x8], al
        mov dword ptr [edi + 0x8], ebx
        sub dword ptr [ebx], eax
        sub dword ptr [esi + 0x4], eax
        lea ecx, [esi + eax*0x1 + 0x8]
        lea eax, [esi + 0x100]
        mov dword ptr [esi], ecx
        jmp L_1001a7e9
    L_1001a7b5:
        call dword ptr [va_1001a2ee]
        test eax, eax
        jz L_1001a7e7
        mov ecx, dword ptr [eax + 0x10]
        mov byte ptr [ecx + 0x8], bl
        lea edx, [ecx + ebx*0x1 + 0x8]
        push ecx
        mov ecx, va_1002a998
        mov dword ptr [ecx], eax
        pop ecx
        mov dword ptr [ecx], edx
        mov edx, 0xf0
        sub edx, ebx
        mov dword ptr [ecx + 0x4], edx
        movzx edx, bl
        sub dword ptr [eax + 0x18], edx
        lea eax, [ecx + 0x100]
        jmp L_1001a7e9
    L_1001a7e7:
        xor eax, eax
    L_1001a7e9:
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
D3D_HOOK(0x1001a5e6, crt_region_alloc_1001a5e6, "55 8b ec 51 51 53");

// In einer Seite p (Zeiger p+0, Rest p+4, Ende p+0xf8) eine freie Folge von n Einheiten (Nullbytes) suchen und
// belegen (Längenbyte n), zuerst ab dem gemerkten Zeiger, dann ab p+8; das zweite Argument begrenzt die Suche.
// Rückgabe: Blockadresse (Seite + 16 * (Index des Längenbytes + 8)), 0 wenn nichts passt. Exe: 0x555726.
// FUNCTION: D3D 0x1001a7ee
__declspec(naked) int __cdecl crt_heap_page_alloc_1001a7ee(void* /*page*/, unsigned /*limit*/, unsigned /*n*/) {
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
        lea ebx, [ecx + 0xf8]
        cmp esi, edx
        mov dword ptr [ebp - 0x4], edi
        mov eax, edi
        mov dword ptr [ebp + 0x8], ebx
        jb L_1001a833
        lea eax, [edi + edx*0x1]
        mov byte ptr [edi], dl
        cmp eax, ebx
        jae L_1001a822
        add dword ptr [ecx], edx
        sub dword ptr [ecx + 0x4], edx
        jmp L_1001a82b
    L_1001a822:
        and dword ptr [ecx + 0x4], 0x0
        lea eax, [ecx + 0x8]
        mov dword ptr [ecx], eax
    L_1001a82b:
        lea eax, [edi + 0x8]
        jmp L_1001a901
    L_1001a833:
        add esi, edi
        cmp byte ptr [esi], 0x0
        jz L_1001a83c
        mov eax, esi
    L_1001a83c:
        lea esi, [eax + edx*0x1]
        cmp esi, ebx
        jae L_1001a886
    L_1001a843:
        mov bl, byte ptr [eax]
        test bl, bl
        jnz L_1001a879
        push 0x1
        lea ebx, [eax + 0x1]
        pop esi
    L_1001a84f:
        cmp byte ptr [ebx], 0x0
        jnz L_1001a858
        inc ebx
        inc esi
        jmp L_1001a84f
    L_1001a858:
        cmp esi, edx
        jae L_1001a8aa
        cmp eax, dword ptr [ebp - 0x4]
        jnz L_1001a866
        mov dword ptr [ecx + 0x4], esi
        jmp L_1001a872
    L_1001a866:
        sub dword ptr [ebp + 0xc], esi
        cmp dword ptr [ebp + 0xc], edx
        jb L_1001a90b
    L_1001a872:
        mov edi, dword ptr [ebp - 0x4]
        mov eax, ebx
        jmp L_1001a87e
    L_1001a879:
        movzx esi, bl
        add eax, esi
    L_1001a87e:
        lea esi, [eax + edx*0x1]
        cmp esi, dword ptr [ebp + 0x8]
        jb L_1001a843
    L_1001a886:
        lea esi, [ecx + 0x8]
    L_1001a889:
        cmp esi, edi
        jae L_1001a90b
        lea eax, [esi + edx*0x1]
        cmp eax, dword ptr [ebp + 0x8]
        jae L_1001a90b
        mov al, byte ptr [esi]
        test al, al
        jnz L_1001a8db
        push 0x1
        lea ebx, [esi + 0x1]
        pop eax
    L_1001a8a1:
        cmp byte ptr [ebx], 0x0
        jnz L_1001a8cb
        inc ebx
        inc eax
        jmp L_1001a8a1
    L_1001a8aa:
        lea ebx, [eax + edx*0x1]
        cmp ebx, dword ptr [ebp + 0x8]
        jae L_1001a8bb
        sub esi, edx
        mov dword ptr [ecx], ebx
        mov dword ptr [ecx + 0x4], esi
        jmp L_1001a8c4
    L_1001a8bb:
        and dword ptr [ecx + 0x4], 0x0
        lea esi, [ecx + 0x8]
        mov dword ptr [ecx], esi
    L_1001a8c4:
        mov byte ptr [eax], dl
        add eax, 0x8
        jmp L_1001a901
    L_1001a8cb:
        cmp eax, edx
        jae L_1001a8e2
        sub dword ptr [ebp + 0xc], eax
        cmp dword ptr [ebp + 0xc], edx
        jb L_1001a90b
        mov esi, ebx
        jmp L_1001a889
    L_1001a8db:
        movzx eax, al
        add esi, eax
        jmp L_1001a889
    L_1001a8e2:
        lea ebx, [esi + edx*0x1]
        cmp ebx, dword ptr [ebp + 0x8]
        jae L_1001a8f3
        sub eax, edx
        mov dword ptr [ecx], ebx
        mov dword ptr [ecx + 0x4], eax
        jmp L_1001a8fc
    L_1001a8f3:
        and dword ptr [ecx + 0x4], 0x0
        lea eax, [ecx + 0x8]
        mov dword ptr [ecx], eax
    L_1001a8fc:
        mov byte ptr [esi], dl
        lea eax, [esi + 0x8]
    L_1001a901:
        imul ecx, ecx, 0xf
        shl eax, 0x4
        sub eax, ecx
        jmp L_1001a90d
    L_1001a90b:
        xor eax, eax
    L_1001a90d:
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
D3D_HOOK(0x1001a7ee, crt_heap_page_alloc_1001a7ee, "55 8b ec 51 8b 4d 08");
