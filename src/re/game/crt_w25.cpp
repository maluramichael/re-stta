// Die letzten Stücke der Exe-CRT, die kein JMP-Hook allein ersetzen kann (Welle 25, docs/frame.md): kürzer als 5 Byte
// oder eine Tabelle zeigt mitten hinein. Statt des JMP biegt RE_REDIRECT die Tabellenzeiger auf den Nachbau um
// (Fundstellen per Suche über die ganze Exe: work/asm24/refs10.py). Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <cstdint>

// Original code in the player's exe (RST-4031).
namespace {
auto* const crt_abort = re::orig<void __cdecl()>(0x54ed94);
}  // namespace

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
