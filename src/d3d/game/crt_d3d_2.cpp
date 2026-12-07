// CRT-Funktionen der D3D.dll aus 0x1001ae4a bis 0x1001d1a0, nachgebaut aus der Disassembly, Beleg ghidra/dump.py
// <adresse> --modul D3D. Enthalten: scanf-Kern mit Hilfen, strlen, strchr, strcpy, memmove, Doppelbyte-Hilfen
// (mbsdec, strncpy), isctype, Fehlerabbildung, x87-Hilfen der Mathe-Intrinsics (Fehlerbehandlung, pow-Sonderfälle),
// read, close, ftell, Datenstrom öffnen und anlegen, Puffer freigeben.
// Nicht nachgebaut: 0x1001ba94, 0x1001bc2d, 0x1001bc77, 0x1001bcaa, 0x1001bcd3, 0x1001be58 (Doppelbyte-Tabellen,
// nur aus _CRT_INIT 0x1001850b beim Laden), 0x1001bf65, 0x1001bfa3, 0x1001bfb2 (Start- und Exit-Code),
// 0x1001c1ce (springt nach 0x1001c180 vor den eigenen Anfang, arbeitet im Rahmen des Aufrufers), 0x1001c378
// (0x1001c382 springt nach 0x1001c37a mitten in die 5 Bytes, die der Hook überschreibt).
#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "../hook.h"

namespace {

template <class T = uint32_t>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

inline uint32_t u32(const void* p) {
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p));
}

// Originalfunktionen der DLL-CRT außerhalb dieser Datei (Namen wie die Nachbauten in src/d3d).
auto crt_filbuf_10017f8d() {
    return d3d::orig<int __cdecl(uint8_t*)>(0x10017f8d);
}  // Puffer nachfüllen (filbuf)
auto crt_isspace_1001808e() {
    return d3d::orig<int __cdecl(int)>(0x1001808e);
}  // isspace
auto fn_10018a43() {
    return d3d::orig<int __cdecl(void*)>(0x10018a43);
}  // free
auto crt_malloc_10018991() {
    return d3d::orig<void* __cdecl(uint32_t)>(0x10018991);
}
auto crt_strncpy_100179f0() {
    return d3d::orig<char* __cdecl(char*, const char*, uint32_t)>(0x100179f0);
}
auto crt_lseek_1001a912() {
    return d3d::orig<LONG __cdecl(int, LONG, int)>(0x1001a912);
}
auto crt_free_osfhnd_1001ea60() {
    return d3d::orig<int __cdecl(int)>(0x1001ea60);
}
auto crt_get_osfhandle_1001eada() {
    return d3d::orig<intptr_t __cdecl(unsigned)>(0x1001eada);
}
auto crt_ungetc_1001ec9f() {
    return d3d::orig<int __cdecl(int, void*)>(0x1001ec9f);
}
// Zeichenklassen über das Gebietsschema: (Art, Text, Länge, Ziel mit Länge Wörtern, Codepage, lcid, Fehlerflag)
auto crt_getstringtype_1001ef5c() {
    return d3d::orig<int __cdecl(int, const uint8_t*, int, uint16_t*, int, int, int)>(0x1001ef5c);
}
// Datei öffnen: (Name, Open-Flags, Freigabemodus, Rechte), Rückgabe Deskriptor oder < 0
auto fn_100200f3() {
    return d3d::orig<int __cdecl(const char*, int, int, int)>(0x100200f3);
}

// Zustand der DLL-CRT
int& g_errno_100cab64() {
    return d3d::global<int>(0x100cab64);
}
DWORD& g_doserrno_100cab68() {
    return d3d::global<DWORD>(0x100cab68);
}
int& g_buffers_allocated_100cab5c() {
    return d3d::global<int>(0x100cab5c);
}  // wird beim Öffnen eines Stroms erhöht
int& g_commode_100cad50() {
    return d3d::global<int>(0x100cad50);
}  // Vorgabe der Stromflags (commit-Modus)
int& g_mb_cur_max_1002b14c() {
    return d3d::global<int>(0x1002b14c);
}
uint8_t*& g_lead_table_1002af40() {
    return d3d::global<uint8_t*>(0x1002af40);
}  // 2 Byte je Zeichen, Index -1 gültig
int& g_mb_codepage_flag_100d242c() {
    return d3d::global<int>(0x100d242c);
}  // ungleich 0: Doppelbyte-Zeichensatz
// Doppelbyte-Klassen, Index Zeichen + 1, Bit 4 = Führungsbyte
uint8_t* g_mbctype_100d2540() {
    return &d3d::global<uint8_t>(0x100d2540);
}
bool is_lead_byte(uint8_t c) {
    return (g_mbctype_100d2540()[c + 1] & 4) != 0;
}

// Fehlerabbildung: 8-Byte-Einträge (Windows-Code, C-Fehler) von 0x1002ad38 bis 0x1002aea0.
uint32_t* g_errtab_1002ad38() {
    return &d3d::global<uint32_t>(0x1002ad38);
}
uint32_t* g_errtab_end_1002aea0() {
    return &d3d::global<uint32_t>(0x1002aea0);
}

// Handle-Tabelle: 32 Einträge zu 8 Byte je Block (+0 Win32-Handle, +4 Flags, +5 vorausgelesenes Zeichen),
// Blockzeiger ab 0x100d3680, Anzahl der Deskriptoren in 0x100d3780.
uint8_t** g_osfile_blocks_100d3680() {
    return &d3d::global<uint8_t*>(0x100d3680);
}
uint32_t& g_osfile_count_100d3780() {
    return d3d::global<uint32_t>(0x100d3780);
}
uint8_t* osfile_entry(unsigned fh) {
    return g_osfile_blocks_100d3680()[static_cast<int>(fh) >> 5] + (fh & 0x1f) * 8;
}

// Stromtabelle: Zeiger auf FILE-Blöcke zu 0x20 Byte, Anzahl in 0x100d3660.
uint8_t**& g_piob_100d2648() {
    return d3d::global<uint8_t**>(0x100d2648);
}
int& g_nstream_100d3660() {
    return d3d::global<int>(0x100d3660);
}

// Zellen für die naked-Rümpfe: jeder Zugriff des Originals auf eine absolute Adresse X der DLL geht über va_X =
// X + delta (fill_cells_dc2 vor dem Setzen der Hooks). Speicheroperanden als push r / mov r, va_X / Befehl mit
// [r] / pop r (r im Befehl unbenutzt; lädt mov ein 32-Bit-Register, direkt über dieses Register), push [X] über
// einen vorab reservierten Stapelplatz, Adressen als Direktwert als mov reg, [va_X], Aufrufe als call [va_X],
// Sprung in fremden Code als jmp [va_X]. mov/push/pop ändern weder Flags noch x87. Alle übrigen Befehle sind
// bytegleich mit dem Original (geprüft per dumpbin gegen die DLL).
uint32_t resolve_va(uint32_t a) {
    return u32(&d3d::global<char>(a));
}

uint32_t va_1001808e;
uint32_t va_100197b0;
uint32_t va_1001b86f;
uint32_t va_1001b8a6;
uint32_t va_1001b8c0;
uint32_t va_1001b8d7;
uint32_t va_1001c450;
uint32_t va_1001c467;
uint32_t va_1001c470;
uint32_t va_1001c76c;
uint32_t va_1001c9c7;
uint32_t va_1001eb6f;
uint32_t va_1001ec40;
uint32_t va_1001ec80;
uint32_t va_1001fe3b;
uint32_t va_1002004f;
uint32_t va_10020061;
uint32_t va_100231e0;
uint32_t va_10023358;
uint32_t va_10023360;
uint32_t va_10023450;
uint32_t va_10023464;
uint32_t va_1002346c;
uint32_t va_10023474;
uint32_t va_1002347c;
uint32_t va_10023484;
uint32_t va_1002348c;
uint32_t va_10028958;
uint32_t va_1002ac28;
uint32_t va_1002ac30;
uint32_t va_1002af40;
uint32_t va_1002b14c;
uint32_t va_1002b150;
uint32_t va_1002b380;
uint32_t va_1002b388;
uint32_t va_1002b3a0;

void fill_cells_dc2() {
    va_1001808e = resolve_va(0x1001808e);
    va_100197b0 = resolve_va(0x100197b0);
    va_1001b86f = resolve_va(0x1001b86f);
    va_1001b8a6 = resolve_va(0x1001b8a6);
    va_1001b8c0 = resolve_va(0x1001b8c0);
    va_1001b8d7 = resolve_va(0x1001b8d7);
    va_1001c450 = resolve_va(0x1001c450);
    va_1001c467 = resolve_va(0x1001c467);
    va_1001c470 = resolve_va(0x1001c470);
    va_1001c76c = resolve_va(0x1001c76c);
    va_1001c9c7 = resolve_va(0x1001c9c7);
    va_1001eb6f = resolve_va(0x1001eb6f);
    va_1001ec40 = resolve_va(0x1001ec40);
    va_1001ec80 = resolve_va(0x1001ec80);
    va_1001fe3b = resolve_va(0x1001fe3b);
    va_1002004f = resolve_va(0x1002004f);
    va_10020061 = resolve_va(0x10020061);
    va_100231e0 = resolve_va(0x100231e0);
    va_10023358 = resolve_va(0x10023358);
    va_10023360 = resolve_va(0x10023360);
    va_10023450 = resolve_va(0x10023450);
    va_10023464 = resolve_va(0x10023464);
    va_1002346c = resolve_va(0x1002346c);
    va_10023474 = resolve_va(0x10023474);
    va_1002347c = resolve_va(0x1002347c);
    va_10023484 = resolve_va(0x10023484);
    va_1002348c = resolve_va(0x1002348c);
    va_10028958 = resolve_va(0x10028958);
    va_1002ac28 = resolve_va(0x1002ac28);
    va_1002ac30 = resolve_va(0x1002ac30);
    va_1002af40 = resolve_va(0x1002af40);
    va_1002b14c = resolve_va(0x1002b14c);
    va_1002b150 = resolve_va(0x1002b150);
    va_1002b380 = resolve_va(0x1002b380);
    va_1002b388 = resolve_va(0x1002b388);
    va_1002b3a0 = resolve_va(0x1002b3a0);
}
D3D_INIT(fill_cells_dc2);

}  // namespace

// Rumpf des scanf-Kerns (Datenstrom, Format, Argumentliste) 1:1, absolute Adressen über Zellen. Der Call über den
// Datenzeiger 0x10028958 (Gleitkomma-Zuweisung, wird von der CRT umgesetzt) liest den Zeiger zur Laufzeit über EAX;
// EAX ist dort schon als Argument abgelegt und wird vom cdecl-Call ohnehin überschrieben.
// FUNCTION: D3D 0x1001ae4a
__declspec(naked) int __cdecl crt_input_1001ae4a(void*, const uint8_t*, char*) {
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x1c4
        and byte ptr [ebp - 0x15], 0x0
        push ebx
        push esi
        mov esi, dword ptr [ebp + 0xc]
        xor ebx, ebx
        push edi
        mov al, byte ptr [esi]
        mov dword ptr [ebp - 0x4], ebx
        test al, al
        mov dword ptr [ebp - 0x34], ebx
        jz l_1001b850
        mov edi, dword ptr [ebp + 0x8]
        jmp l_1001ae79
    l_1001ae74:
        mov edi, dword ptr [ebp + 0x8]
        xor ebx, ebx
    l_1001ae79:
        push eax
        mov eax, va_1002b14c
        cmp dword ptr [eax], 0x1
        pop eax
        jle l_1001ae91
        movzx eax, al
        push 0x8
        push eax
        call dword ptr [va_1001c9c7]
        pop ecx
        pop ecx
        jmp l_1001aea0
    l_1001ae91:
        mov ecx, va_1002af40
        mov ecx, dword ptr [ecx]
        movzx eax, al
        mov al, byte ptr [ecx + eax*0x2]
        and eax, 0x8
    l_1001aea0:
        cmp eax, ebx
        jz l_1001aeda
        dec dword ptr [ebp - 0x4]
        push edi
        lea eax, [ebp - 0x4]
        push edi
        push eax
        call dword ptr [va_1001b8d7]
        pop ecx
        pop ecx
        push eax
        call dword ptr [va_1001b8c0]
        movzx eax, byte ptr [esi + 0x1]
        inc esi
        push eax
        call dword ptr [va_1001808e]
        add esp, 0xc
    l_1001aec8:
        test eax, eax
        jz l_1001aeda
        movzx eax, byte ptr [esi + 0x1]
        inc esi
        push eax
        call dword ptr [va_1001808e]
        pop ecx
        jmp l_1001aec8
    l_1001aeda:
        cmp byte ptr [esi], 0x25
        jnz l_1001b7bc
        and byte ptr [ebp - 0x35], 0x0
        and byte ptr [ebp - 0x18], 0x0
        and byte ptr [ebp - 0x17], 0x0
        and byte ptr [ebp - 0xe], 0x0
        and byte ptr [ebp - 0xf], 0x0
        and byte ptr [ebp - 0x16], 0x0
        xor edi, edi
        and byte ptr [ebp - 0x5], 0x0
        mov dword ptr [ebp - 0x1c], ebx
        mov dword ptr [ebp - 0x20], ebx
        mov dword ptr [ebp - 0xc], ebx
        mov byte ptr [ebp - 0xd], 0x1
        mov dword ptr [ebp - 0x30], ebx
    l_1001af11:
        movzx ebx, byte ptr [esi + 0x1]
        inc esi
        push eax
        mov eax, va_1002b14c
        cmp dword ptr [eax], 0x1
        pop eax
        jle l_1001af2e
        movzx eax, bl
        push 0x4
        push eax
        call dword ptr [va_1001c9c7]
        pop ecx
        pop ecx
        jmp l_1001af3d
    l_1001af2e:
        mov ecx, va_1002af40
        mov ecx, dword ptr [ecx]
        movzx eax, bl
        mov al, byte ptr [ecx + eax*0x2]
        and eax, 0x4
    l_1001af3d:
        test eax, eax
        jz l_1001af53
        mov eax, dword ptr [ebp - 0xc]
        inc dword ptr [ebp - 0x20]
        lea eax, [eax + eax*0x4]
        lea eax, [ebx + eax*0x2 - 0x30]
        mov dword ptr [ebp - 0xc], eax
        jmp l_1001afb8
    l_1001af53:
        cmp ebx, 0x4e
        jg l_1001af96
        jz l_1001afb8
        cmp ebx, 0x2a
        jz l_1001af91
        cmp ebx, 0x46
        jz l_1001afb8
        cmp ebx, 0x49
        jz l_1001af73
        cmp ebx, 0x4c
        jnz l_1001afa5
        inc byte ptr [ebp - 0xd]
        jmp l_1001afb8
    l_1001af73:
        cmp byte ptr [esi + 0x1], 0x36
        jnz l_1001afa5
        cmp byte ptr [esi + 0x2], 0x34
        lea eax, [esi + 0x2]
        jnz l_1001afa5
        inc dword ptr [ebp - 0x30]
        and dword ptr [ebp - 0x28], 0x0
        and dword ptr [ebp - 0x24], 0x0
        mov esi, eax
        jmp l_1001afb8
    l_1001af91:
        inc byte ptr [ebp - 0xe]
        jmp l_1001afb8
    l_1001af96:
        cmp ebx, 0x68
        jz l_1001afb2
        cmp ebx, 0x6c
        jz l_1001afaa
        cmp ebx, 0x77
        jz l_1001afad
    l_1001afa5:
        inc byte ptr [ebp - 0xf]
        jmp l_1001afb8
    l_1001afaa:
        inc byte ptr [ebp - 0xd]
    l_1001afad:
        inc byte ptr [ebp - 0x5]
        jmp l_1001afb8
    l_1001afb2:
        dec byte ptr [ebp - 0xd]
        dec byte ptr [ebp - 0x5]
    l_1001afb8:
        cmp byte ptr [ebp - 0xf], 0x0
        jz l_1001af11
        cmp byte ptr [ebp - 0xe], 0x0
        mov dword ptr [ebp + 0xc], esi
        jnz l_1001afdd
        mov eax, dword ptr [ebp + 0x10]
        mov dword ptr [ebp - 0x44], eax
        add eax, 0x4
        mov dword ptr [ebp + 0x10], eax
        mov eax, dword ptr [eax - 0x4]
        mov dword ptr [ebp - 0x2c], eax
    l_1001afdd:
        and byte ptr [ebp - 0xf], 0x0
        cmp byte ptr [ebp - 0x5], 0x0
        jnz l_1001affb
        mov al, byte ptr [esi]
        cmp al, 0x53
        jz l_1001aff7
        cmp al, 0x43
        jz l_1001aff7
        or byte ptr [ebp - 0x5], 0xff
        jmp l_1001affb
    l_1001aff7:
        mov byte ptr [ebp - 0x5], 0x1
    l_1001affb:
        mov ebx, dword ptr [ebp + 0xc]
        movzx esi, byte ptr [ebx]
        or esi, 0x20
        cmp esi, 0x6e
        mov dword ptr [ebp - 0x3c], esi
        jz l_1001b034
        cmp esi, 0x63
        jz l_1001b025
        cmp esi, 0x7b
        jz l_1001b025
        push dword ptr [ebp + 0x8]
        lea eax, [ebp - 0x4]
        push eax
        call dword ptr [va_1001b8d7]
        pop ecx
        jmp l_1001b030
    l_1001b025:
        push dword ptr [ebp + 0x8]
        inc dword ptr [ebp - 0x4]
        call dword ptr [va_1001b8a6]
    l_1001b030:
        pop ecx
        mov dword ptr [ebp - 0x14], eax
    l_1001b034:
        xor eax, eax
        cmp dword ptr [ebp - 0x20], eax
        jz l_1001b044
        cmp dword ptr [ebp - 0xc], eax
        jz l_1001b820
    l_1001b044:
        cmp esi, 0x6f
        jg l_1001b2ab
        jz l_1001b55d
        cmp esi, 0x63
        jz l_1001b288
        cmp esi, 0x64
        jz l_1001b55d
        jle l_1001b2d5
        cmp esi, 0x67
        jle l_1001b0a8
        cmp esi, 0x69
        jz l_1001b090
        cmp esi, 0x6e
        jnz l_1001b2d5
        cmp byte ptr [ebp - 0xe], 0x0
        mov edi, dword ptr [ebp - 0x4]
        jz l_1001b78b
        jmp l_1001b7b1
    l_1001b090:
        push 0x64
        pop esi
    l_1001b093:
        mov ebx, dword ptr [ebp - 0x14]
        cmp ebx, 0x2d
        jnz l_1001b31d
        mov byte ptr [ebp - 0x17], 0x1
        jmp l_1001b322
    l_1001b0a8:
        mov ebx, dword ptr [ebp - 0x14]
        lea esi, [ebp + 0xfffffe3c]
        cmp ebx, 0x2d
        jnz l_1001b0c4
        mov byte ptr [ebp + 0xfffffe3c], bl
        lea esi, [ebp + 0xfffffe3d]
        jmp l_1001b0c9
    l_1001b0c4:
        cmp ebx, 0x2b
        jnz l_1001b0e0
    l_1001b0c9:
        mov edi, dword ptr [ebp + 0x8]
        dec dword ptr [ebp - 0xc]
        inc dword ptr [ebp - 0x4]
        push edi
        call dword ptr [va_1001b8a6]
        mov ebx, eax
        pop ecx
        mov dword ptr [ebp - 0x14], ebx
        jmp l_1001b0e3
    l_1001b0e0:
        mov edi, dword ptr [ebp + 0x8]
    l_1001b0e3:
        cmp dword ptr [ebp - 0x20], 0x0
        jz l_1001b0f2
        cmp dword ptr [ebp - 0xc], 0x15d
        jle l_1001b0f9
    l_1001b0f2:
        mov dword ptr [ebp - 0xc], 0x15d
    l_1001b0f9:
        push eax
        mov eax, va_1002b14c
        cmp dword ptr [eax], 0x1
        pop eax
        jle l_1001b10e
        push 0x4
        push ebx
        call dword ptr [va_1001c9c7]
        pop ecx
        pop ecx
        jmp l_1001b119
    l_1001b10e:
        mov eax, va_1002af40
        mov eax, [eax]
        mov al, byte ptr [eax + ebx*0x2]
        and eax, 0x4
    l_1001b119:
        test eax, eax
        jz l_1001b13e
        mov eax, dword ptr [ebp - 0xc]
        dec dword ptr [ebp - 0xc]
        test eax, eax
        jz l_1001b13e
        inc dword ptr [ebp - 0x1c]
        mov byte ptr [esi], bl
        inc esi
        inc dword ptr [ebp - 0x4]
        push edi
        call dword ptr [va_1001b8a6]
        mov ebx, eax
        pop ecx
        mov dword ptr [ebp - 0x14], ebx
        jmp l_1001b0f9
    l_1001b13e:
        push eax
        mov eax, va_1002b150
        cmp byte ptr [eax], bl
        pop eax
        jnz l_1001b1ac
        mov eax, dword ptr [ebp - 0xc]
        dec dword ptr [ebp - 0xc]
        test eax, eax
        jz l_1001b1ac
        inc dword ptr [ebp - 0x4]
        push edi
        call dword ptr [va_1001b8a6]
        mov ebx, eax
        push ecx
        mov ecx, va_1002b150
        mov al, [ecx]
        pop ecx
        mov byte ptr [esi], al
        pop ecx
        mov dword ptr [ebp - 0x14], ebx
        inc esi
    l_1001b167:
        push eax
        mov eax, va_1002b14c
        cmp dword ptr [eax], 0x1
        pop eax
        jle l_1001b17c
        push 0x4
        push ebx
        call dword ptr [va_1001c9c7]
        pop ecx
        pop ecx
        jmp l_1001b187
    l_1001b17c:
        mov eax, va_1002af40
        mov eax, [eax]
        mov al, byte ptr [eax + ebx*0x2]
        and eax, 0x4
    l_1001b187:
        test eax, eax
        jz l_1001b1ac
        mov eax, dword ptr [ebp - 0xc]
        dec dword ptr [ebp - 0xc]
        test eax, eax
        jz l_1001b1ac
        inc dword ptr [ebp - 0x1c]
        mov byte ptr [esi], bl
        inc esi
        inc dword ptr [ebp - 0x4]
        push edi
        call dword ptr [va_1001b8a6]
        mov ebx, eax
        pop ecx
        mov dword ptr [ebp - 0x14], ebx
        jmp l_1001b167
    l_1001b1ac:
        cmp dword ptr [ebp - 0x1c], 0x0
        jz l_1001b244
        cmp ebx, 0x65
        jz l_1001b1c4
        cmp ebx, 0x45
        jnz l_1001b244
    l_1001b1c4:
        mov eax, dword ptr [ebp - 0xc]
        dec dword ptr [ebp - 0xc]
        test eax, eax
        jz l_1001b244
        mov byte ptr [esi], 0x65
        inc esi
        inc dword ptr [ebp - 0x4]
        push edi
        call dword ptr [va_1001b8a6]
        mov ebx, eax
        pop ecx
        cmp ebx, 0x2d
        mov dword ptr [ebp - 0x14], ebx
        jnz l_1001b1eb
        mov byte ptr [esi], al
        inc esi
        jmp l_1001b1f0
    l_1001b1eb:
        cmp ebx, 0x2b
        jnz l_1001b20e
    l_1001b1f0:
        mov eax, dword ptr [ebp - 0xc]
        dec dword ptr [ebp - 0xc]
        test eax, eax
        jnz l_1001b1ff
        and dword ptr [ebp - 0xc], eax
        jmp l_1001b20e
    l_1001b1ff:
        inc dword ptr [ebp - 0x4]
        push edi
        call dword ptr [va_1001b8a6]
        mov ebx, eax
        pop ecx
        mov dword ptr [ebp - 0x14], ebx
    l_1001b20e:
        push eax
        mov eax, va_1002b14c
        cmp dword ptr [eax], 0x1
        pop eax
        jle l_1001b223
        push 0x4
        push ebx
        call dword ptr [va_1001c9c7]
        pop ecx
        pop ecx
        jmp l_1001b22e
    l_1001b223:
        mov eax, va_1002af40
        mov eax, [eax]
        mov al, byte ptr [eax + ebx*0x2]
        and eax, 0x4
    l_1001b22e:
        test eax, eax
        jz l_1001b244
        mov eax, dword ptr [ebp - 0xc]
        dec dword ptr [ebp - 0xc]
        test eax, eax
        jz l_1001b244
        inc dword ptr [ebp - 0x1c]
        mov byte ptr [esi], bl
        inc esi
        jmp l_1001b1ff
    l_1001b244:
        dec dword ptr [ebp - 0x4]
        push edi
        push ebx
        call dword ptr [va_1001b8c0]
        cmp dword ptr [ebp - 0x1c], 0x0
        pop ecx
        pop ecx
        jz l_1001b850
        cmp byte ptr [ebp - 0xe], 0x0
        jnz l_1001b7b1
        inc dword ptr [ebp - 0x34]
        and byte ptr [esi], 0x0
        lea eax, [ebp + 0xfffffe3c]
        push eax
        movsx eax, byte ptr [ebp - 0xd]
        push dword ptr [ebp - 0x2c]
        dec eax
        push eax
        mov eax, va_10028958
        call dword ptr [eax]
        add esp, 0xc
        jmp l_1001b7b1
    l_1001b288:
        cmp dword ptr [ebp - 0x20], eax
        jnz l_1001b297
        inc dword ptr [ebp - 0xc]
        mov dword ptr [ebp - 0x20], 0x1
    l_1001b297:
        cmp byte ptr [ebp - 0x5], 0x0
        jle l_1001b2a1
        mov byte ptr [ebp - 0x16], 0x1
    l_1001b2a1:
        mov edi, dword ptr [va_1002ac30]
        jmp l_1001b3b6
    l_1001b2ab:
        mov eax, esi
        sub eax, 0x70
        jz l_1001b559
        sub eax, 0x3
        jz l_1001b3a7
        dec eax
        dec eax
        jz l_1001b55d
        sub eax, 0x3
        jz l_1001b093
        sub eax, 0x3
        jz l_1001b2f9
    l_1001b2d5:
        movzx eax, byte ptr [ebx]
        cmp eax, dword ptr [ebp - 0x14]
        jnz l_1001b820
        dec byte ptr [ebp - 0x15]
        cmp byte ptr [ebp - 0xe], 0x0
        jnz l_1001b7b1
        mov eax, dword ptr [ebp - 0x44]
        mov dword ptr [ebp + 0x10], eax
        jmp l_1001b7b1
    l_1001b2f9:
        cmp byte ptr [ebp - 0x5], 0x0
        jle l_1001b303
        mov byte ptr [ebp - 0x16], 0x1
    l_1001b303:
        mov edi, dword ptr [ebp + 0xc]
        inc edi
        mov dword ptr [ebp + 0xc], edi
        cmp byte ptr [edi], 0x5e
        jnz l_1001b3ba
        mov eax, edi
        lea edi, [eax + 0x1]
        jmp l_1001b3b6
    l_1001b31d:
        cmp ebx, 0x2b
        jnz l_1001b344
    l_1001b322:
        dec dword ptr [ebp - 0xc]
        jnz l_1001b333
        cmp dword ptr [ebp - 0x20], 0x0
        jz l_1001b333
        mov byte ptr [ebp - 0xf], 0x1
        jmp l_1001b344
    l_1001b333:
        push dword ptr [ebp + 0x8]
        inc dword ptr [ebp - 0x4]
        call dword ptr [va_1001b8a6]
        mov ebx, eax
        pop ecx
        mov dword ptr [ebp - 0x14], ebx
    l_1001b344:
        cmp ebx, 0x30
        jnz l_1001b592
        push dword ptr [ebp + 0x8]
        inc dword ptr [ebp - 0x4]
        call dword ptr [va_1001b8a6]
        mov ebx, eax
        pop ecx
        cmp bl, 0x78
        mov dword ptr [ebp - 0x14], ebx
        jz l_1001b392
        cmp bl, 0x58
        jz l_1001b392
        cmp esi, 0x78
        mov dword ptr [ebp - 0x1c], 0x1
        jz l_1001b37c
        push 0x6f
    l_1001b376:
        pop esi
        jmp l_1001b592
    l_1001b37c:
        push dword ptr [ebp + 0x8]
        dec dword ptr [ebp - 0x4]
        push ebx
        call dword ptr [va_1001b8c0]
        pop ecx
        pop ecx
        push 0x30
        pop ebx
        jmp l_1001b58f
    l_1001b392:
        push dword ptr [ebp + 0x8]
        inc dword ptr [ebp - 0x4]
        call dword ptr [va_1001b8a6]
        pop ecx
        mov ebx, eax
        mov dword ptr [ebp - 0x14], ebx
        push 0x78
        jmp l_1001b376
    l_1001b3a7:
        cmp byte ptr [ebp - 0x5], 0x0
        jle l_1001b3b1
        mov byte ptr [ebp - 0x16], 0x1
    l_1001b3b1:
        mov edi, dword ptr [va_1002ac28]
    l_1001b3b6:
        or byte ptr [ebp - 0x18], 0xff
    l_1001b3ba:
        push 0x20
        lea eax, [ebp - 0x64]
        push 0x0
        push eax
        call dword ptr [va_100197b0]
        add esp, 0xc
        cmp dword ptr [ebp - 0x3c], 0x7b
        jnz l_1001b3de
        cmp byte ptr [edi], 0x5d
        jnz l_1001b3de
        mov dl, 0x5d
        inc edi
        mov byte ptr [ebp - 0x59], 0x20
        jmp l_1001b3e1
    l_1001b3de:
        mov dl, byte ptr [ebp - 0x35]
    l_1001b3e1:
        mov al, byte ptr [edi]
        cmp al, 0x5d
        jz l_1001b446
        inc edi
        cmp al, 0x2d
        jnz l_1001b42d
        test dl, dl
        jz l_1001b42d
        mov cl, byte ptr [edi]
        cmp cl, 0x5d
        jz l_1001b42d
        inc edi
        cmp dl, cl
        jae l_1001b400
        mov al, cl
        jmp l_1001b404
    l_1001b400:
        mov al, dl
        mov dl, cl
    l_1001b404:
        cmp dl, al
        ja l_1001b429
        movzx edx, dl
        movzx esi, al
        sub esi, edx
        inc esi
    l_1001b411:
        mov ecx, edx
        mov eax, edx
        and ecx, 0x7
        mov bl, 0x1
        shr eax, 0x3
        shl bl, cl
        lea eax, [ebp + eax*0x1 - 0x64]
        or byte ptr [eax], bl
        inc edx
        dec esi
        jnz l_1001b411
    l_1001b429:
        xor dl, dl
        jmp l_1001b3e1
    l_1001b42d:
        movzx ecx, al
        mov dl, al
        mov eax, ecx
        and ecx, 0x7
        mov bl, 0x1
        shr eax, 0x3
        shl bl, cl
        lea eax, [ebp + eax*0x1 - 0x64]
        or byte ptr [eax], bl
        jmp l_1001b3e1
    l_1001b446:
        cmp byte ptr [edi], 0x0
        jz l_1001b850
        cmp dword ptr [ebp - 0x3c], 0x7b
        jnz l_1001b458
        mov dword ptr [ebp + 0xc], edi
    l_1001b458:
        mov edi, dword ptr [ebp + 0x8]
        mov esi, dword ptr [ebp - 0x2c]
        dec dword ptr [ebp - 0x4]
        push edi
        push dword ptr [ebp - 0x14]
        mov dword ptr [ebp - 0x30], esi
        call dword ptr [va_1001b8c0]
        pop ecx
        pop ecx
    l_1001b46f:
        cmp dword ptr [ebp - 0x20], 0x0
        jz l_1001b483
        mov eax, dword ptr [ebp - 0xc]
        dec dword ptr [ebp - 0xc]
        test eax, eax
        jz l_1001b51f
    l_1001b483:
        inc dword ptr [ebp - 0x4]
        push edi
        call dword ptr [va_1001b8a6]
        cmp eax, -0x1
        pop ecx
        mov dword ptr [ebp - 0x14], eax
        jz l_1001b513
        mov ecx, eax
        push 0x1
        and ecx, 0x7
        pop edx
        movsx ebx, byte ptr [ebp - 0x18]
        shl edx, cl
        mov ecx, eax
        sar ecx, 0x3
        movsx ecx, byte ptr [ebp + ecx*0x1 - 0x64]
        xor ecx, ebx
        _emit 0x85
        _emit 0xd1
        jz l_1001b513
        cmp byte ptr [ebp - 0xe], 0x0
        jnz l_1001b50b
        cmp byte ptr [ebp - 0x16], 0x0
        jz l_1001b500
        mov ecx, va_1002af40
        mov ecx, dword ptr [ecx]
        mov byte ptr [ebp - 0x38], al
        movzx eax, al
        test byte ptr [ecx + eax*0x2 + 0x1], 0x80
        jz l_1001b4df
        inc dword ptr [ebp - 0x4]
        push edi
        call dword ptr [va_1001b8a6]
        pop ecx
        mov byte ptr [ebp - 0x37], al
    l_1001b4df:
        push eax
        push eax
        mov eax, va_1002b14c
        mov eax, dword ptr [eax]
        mov dword ptr [esp + 0x4], eax
        pop eax
        lea eax, [ebp - 0x38]
        push eax
        lea eax, [ebp - 0x3e]
        push eax
        call dword ptr [va_1001eb6f]
        mov ax, word ptr [ebp - 0x3e]
        add esp, 0xc
        mov word ptr [esi], ax
        inc esi
        inc esi
        jmp l_1001b503
    l_1001b500:
        mov byte ptr [esi], al
        inc esi
    l_1001b503:
        mov dword ptr [ebp - 0x2c], esi
        jmp l_1001b46f
    l_1001b50b:
        inc dword ptr [ebp - 0x30]
        jmp l_1001b46f
    l_1001b513:
        dec dword ptr [ebp - 0x4]
        push edi
        push eax
        call dword ptr [va_1001b8c0]
        pop ecx
        pop ecx
    l_1001b51f:
        cmp dword ptr [ebp - 0x30], esi
        jz l_1001b850
        cmp byte ptr [ebp - 0xe], 0x0
        jnz l_1001b7b1
        inc dword ptr [ebp - 0x34]
        cmp dword ptr [ebp - 0x3c], 0x63
        jz l_1001b7b1
        cmp byte ptr [ebp - 0x16], 0x0
        mov eax, dword ptr [ebp - 0x2c]
        jz l_1001b551
        and word ptr [eax], 0x0
        jmp l_1001b7b1
    l_1001b551:
        and byte ptr [eax], 0x0
        jmp l_1001b7b1
    l_1001b559:
        mov byte ptr [ebp - 0xd], 0x1
    l_1001b55d:
        mov ebx, dword ptr [ebp - 0x14]
        cmp ebx, 0x2d
        jnz l_1001b56b
        mov byte ptr [ebp - 0x17], 0x1
        jmp l_1001b570
    l_1001b56b:
        cmp ebx, 0x2b
        jnz l_1001b592
    l_1001b570:
        dec dword ptr [ebp - 0xc]
        jnz l_1001b581
        cmp dword ptr [ebp - 0x20], 0x0
        jz l_1001b581
        mov byte ptr [ebp - 0xf], 0x1
        jmp l_1001b592
    l_1001b581:
        push dword ptr [ebp + 0x8]
        inc dword ptr [ebp - 0x4]
        call dword ptr [va_1001b8a6]
        pop ecx
        mov ebx, eax
    l_1001b58f:
        mov dword ptr [ebp - 0x14], ebx
    l_1001b592:
        cmp dword ptr [ebp - 0x30], 0x0
        jz l_1001b6ab
        cmp byte ptr [ebp - 0xf], 0x0
        jnz l_1001b689
    l_1001b5a6:
        cmp esi, 0x78
        jnz l_1001b5fa
        push eax
        mov eax, va_1002b14c
        cmp dword ptr [eax], 0x1
        pop eax
        jle l_1001b5c3
        push 0x80
        push ebx
        call dword ptr [va_1001c9c7]
        pop ecx
        pop ecx
        jmp l_1001b5d0
    l_1001b5c3:
        mov eax, va_1002af40
        mov eax, [eax]
        mov al, byte ptr [eax + ebx*0x2]
        and eax, 0x80
    l_1001b5d0:
        test eax, eax
        jz l_1001b67b
        mov eax, dword ptr [ebp - 0x28]
        mov edx, dword ptr [ebp - 0x24]
        push 0x4
        pop ecx
        call dword ptr [va_1001ec80]
        push ebx
        mov dword ptr [ebp - 0x28], eax
        mov dword ptr [ebp - 0x24], edx
        call dword ptr [va_1001b86f]
        mov ebx, eax
        pop ecx
        mov dword ptr [ebp - 0x14], ebx
        jmp l_1001b64d
    l_1001b5fa:
        push eax
        mov eax, va_1002b14c
        cmp dword ptr [eax], 0x1
        pop eax
        jle l_1001b60f
        push 0x4
        push ebx
        call dword ptr [va_1001c9c7]
        pop ecx
        pop ecx
        jmp l_1001b61a
    l_1001b60f:
        mov eax, va_1002af40
        mov eax, [eax]
        mov al, byte ptr [eax + ebx*0x2]
        and eax, 0x4
    l_1001b61a:
        test eax, eax
        jz l_1001b67b
        cmp esi, 0x6f
        jnz l_1001b638
        cmp ebx, 0x38
        jge l_1001b67b
        mov eax, dword ptr [ebp - 0x28]
        mov edx, dword ptr [ebp - 0x24]
        push 0x3
        pop ecx
        call dword ptr [va_1001ec80]
        jmp l_1001b647
    l_1001b638:
        push 0x0
        push 0xa
        push dword ptr [ebp - 0x24]
        push dword ptr [ebp - 0x28]
        call dword ptr [va_1001ec40]
    l_1001b647:
        mov dword ptr [ebp - 0x28], eax
        mov dword ptr [ebp - 0x24], edx
    l_1001b64d:
        inc dword ptr [ebp - 0x1c]
        lea eax, [ebx - 0x30]
        cdq
        add dword ptr [ebp - 0x28], eax
        adc dword ptr [ebp - 0x24], edx
        cmp dword ptr [ebp - 0x20], 0x0
        jz l_1001b665
        dec dword ptr [ebp - 0xc]
        jz l_1001b689
    l_1001b665:
        push dword ptr [ebp + 0x8]
        inc dword ptr [ebp - 0x4]
        call dword ptr [va_1001b8a6]
        mov ebx, eax
        pop ecx
        mov dword ptr [ebp - 0x14], ebx
        jmp l_1001b5a6
    l_1001b67b:
        push dword ptr [ebp + 0x8]
        dec dword ptr [ebp - 0x4]
        push ebx
        call dword ptr [va_1001b8c0]
        pop ecx
        pop ecx
    l_1001b689:
        cmp byte ptr [ebp - 0x17], 0x0
        jz l_1001b76f
        mov eax, dword ptr [ebp - 0x28]
        mov ecx, dword ptr [ebp - 0x24]
        neg eax
        adc ecx, 0x0
        mov dword ptr [ebp - 0x28], eax
        neg ecx
        mov dword ptr [ebp - 0x24], ecx
        jmp l_1001b76f
    l_1001b6ab:
        cmp byte ptr [ebp - 0xf], 0x0
        jnz l_1001b767
    l_1001b6b5:
        cmp esi, 0x78
        jz l_1001b6f9
        cmp esi, 0x70
        jz l_1001b6f9
        push eax
        mov eax, va_1002b14c
        cmp dword ptr [eax], 0x1
        pop eax
        jle l_1001b6d4
        push 0x4
        push ebx
        call dword ptr [va_1001c9c7]
        pop ecx
        pop ecx
        jmp l_1001b6df
    l_1001b6d4:
        mov eax, va_1002af40
        mov eax, [eax]
        mov al, byte ptr [eax + ebx*0x2]
        and eax, 0x4
    l_1001b6df:
        test eax, eax
        jz l_1001b759
        cmp esi, 0x6f
        jnz l_1001b6f2
        cmp ebx, 0x38
        jge l_1001b759
        shl edi, 0x3
        jmp l_1001b731
    l_1001b6f2:
        lea edi, [edi + edi*0x4]
        shl edi, 0x1
        jmp l_1001b731
    l_1001b6f9:
        push eax
        mov eax, va_1002b14c
        cmp dword ptr [eax], 0x1
        pop eax
        jle l_1001b711
        push 0x80
        push ebx
        call dword ptr [va_1001c9c7]
        pop ecx
        pop ecx
        jmp l_1001b71e
    l_1001b711:
        mov eax, va_1002af40
        mov eax, [eax]
        mov al, byte ptr [eax + ebx*0x2]
        and eax, 0x80
    l_1001b71e:
        test eax, eax
        jz l_1001b759
        push ebx
        shl edi, 0x4
        call dword ptr [va_1001b86f]
        mov ebx, eax
        pop ecx
        mov dword ptr [ebp - 0x14], ebx
    l_1001b731:
        inc dword ptr [ebp - 0x1c]
        cmp dword ptr [ebp - 0x20], 0x0
        lea edi, [edi + ebx*0x1 - 0x30]
        jz l_1001b743
        dec dword ptr [ebp - 0xc]
        jz l_1001b767
    l_1001b743:
        push dword ptr [ebp + 0x8]
        inc dword ptr [ebp - 0x4]
        call dword ptr [va_1001b8a6]
        mov ebx, eax
        pop ecx
        mov dword ptr [ebp - 0x14], ebx
        jmp l_1001b6b5
    l_1001b759:
        push dword ptr [ebp + 0x8]
        dec dword ptr [ebp - 0x4]
        push ebx
        call dword ptr [va_1001b8c0]
        pop ecx
        pop ecx
    l_1001b767:
        cmp byte ptr [ebp - 0x17], 0x0
        jz l_1001b76f
        neg edi
    l_1001b76f:
        cmp esi, 0x46
        jnz l_1001b778
        and dword ptr [ebp - 0x1c], 0x0
    l_1001b778:
        cmp dword ptr [ebp - 0x1c], 0x0
        jz l_1001b850
        cmp byte ptr [ebp - 0xe], 0x0
        jnz l_1001b7b1
        inc dword ptr [ebp - 0x34]
    l_1001b78b:
        cmp dword ptr [ebp - 0x30], 0x0
        jz l_1001b7a1
        mov eax, dword ptr [ebp - 0x2c]
        mov ecx, dword ptr [ebp - 0x28]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [ebp - 0x24]
        mov dword ptr [eax + 0x4], ecx
        jmp l_1001b7b1
    l_1001b7a1:
        cmp byte ptr [ebp - 0xd], 0x0
        mov eax, dword ptr [ebp - 0x2c]
        jz l_1001b7ae
        mov dword ptr [eax], edi
        jmp l_1001b7b1
    l_1001b7ae:
        mov word ptr [eax], di
    l_1001b7b1:
        inc byte ptr [ebp - 0x15]
        inc dword ptr [ebp + 0xc]
        mov esi, dword ptr [ebp + 0xc]
        jmp l_1001b7fe
    l_1001b7bc:
        inc dword ptr [ebp - 0x4]
        push edi
        call dword ptr [va_1001b8a6]
        mov ebx, eax
        pop ecx
        movzx eax, byte ptr [esi]
        inc esi
        cmp eax, ebx
        mov dword ptr [ebp - 0x14], ebx
        mov dword ptr [ebp + 0xc], esi
        jnz l_1001b82b
        mov ecx, va_1002af40
        mov ecx, dword ptr [ecx]
        movzx eax, bl
        test byte ptr [ecx + eax*0x2 + 0x1], 0x80
        jz l_1001b7fe
        inc dword ptr [ebp - 0x4]
        push edi
        call dword ptr [va_1001b8a6]
        pop ecx
        movzx ecx, byte ptr [esi]
        inc esi
        cmp ecx, eax
        mov dword ptr [ebp + 0xc], esi
        jnz l_1001b839
        dec dword ptr [ebp - 0x4]
    l_1001b7fe:
        cmp dword ptr [ebp - 0x14], -0x1
        jnz l_1001b814
        cmp byte ptr [esi], 0x25
        jnz l_1001b856
        mov eax, dword ptr [ebp + 0xc]
        cmp byte ptr [eax + 0x1], 0x6e
        jnz l_1001b856
        mov esi, eax
    l_1001b814:
        mov al, byte ptr [esi]
        test al, al
        jnz l_1001ae74
        jmp l_1001b850
    l_1001b820:
        push dword ptr [ebp + 0x8]
        dec dword ptr [ebp - 0x4]
        push dword ptr [ebp - 0x14]
        jmp l_1001b830
    l_1001b82b:
        dec dword ptr [ebp - 0x4]
        push edi
        push ebx
    l_1001b830:
        call dword ptr [va_1001b8c0]
        pop ecx
        pop ecx
        jmp l_1001b850
    l_1001b839:
        dec dword ptr [ebp - 0x4]
        push edi
        push eax
        call dword ptr [va_1001b8c0]
        dec dword ptr [ebp - 0x4]
        push edi
        push ebx
        call dword ptr [va_1001b8c0]
        add esp, 0x10
    l_1001b850:
        cmp dword ptr [ebp - 0x14], -0x1
        jnz l_1001b867
    l_1001b856:
        mov eax, dword ptr [ebp - 0x34]
        test eax, eax
        jnz l_1001b86a
        cmp byte ptr [ebp - 0x15], al
        jnz l_1001b86a
        or eax, 0xffffffff
        jmp l_1001b86a
    l_1001b867:
        mov eax, dword ptr [ebp - 0x34]
    l_1001b86a:
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
D3D_HOOK(0x1001ae4a, crt_input_1001ae4a, "55 8b ec 81 ec c4 01 00 00");

int __cdecl crt_isctype_1001c9c7(int c, int mask);

// scanf-Hilfe: Hexziffer vorbereiten, Nicht-Dezimalziffern werden groß geschrieben und um 7 verschoben.
// FUNCTION: D3D 0x1001b86f
int __cdecl crt_hexdigit_1001b86f(int c) {
    int digit;
    if (g_mb_cur_max_1002b14c() > 1) {
        digit = crt_isctype_1001c9c7(c, 4);
    } else {
        digit = g_lead_table_1002af40()[c * 2] & 4;
    }
    if (digit == 0) c = (c & ~0x20) - 7;
    return c;
}
D3D_HOOK(0x1001b86f, crt_hexdigit_1001b86f, "83 3d 4c b1 02 10 01");

// getc: Zeichen aus dem Puffer (FILE: +0 Zeiger, +4 Restzahl), bei leerem Puffer über 0x10017f8d nachfüllen.
// FUNCTION: D3D 0x1001b8a6
int __cdecl crt_getc_1001b8a6(uint8_t* f) {
    if (--at<int>(f, 4) >= 0) {
        uint8_t* p = at<uint8_t*>(f, 0);
        const int c = *p;
        at<uint8_t*>(f, 0) = p + 1;
        return c;
    }
    return crt_filbuf_10017f8d()(f);
}
D3D_HOOK(0x1001b8a6, crt_getc_1001b8a6, "8b 54 24 04 ff 4a 04");

// scanf-Hilfe: ungetc außer bei -1. Bei -1 lässt das Original EAX unverändert, hier kommt -1 zurück.
// FUNCTION: D3D 0x1001b8c0
int __cdecl crt_ungetc_if_1001b8c0(int c, void* f) {
    if (c != -1) return crt_ungetc_1001ec9f()(c, f);
    return c;
}
D3D_HOOK(0x1001b8c0, crt_ungetc_if_1001b8c0, "83 7c 24 04 ff 74 0f");

// scanf-Hilfe: Zeichen lesen (Zähler je Zeichen erhöhen), solange 0x1001808e sie als Leerraum meldet.
// FUNCTION: D3D 0x1001b8d7
int __cdecl crt_skip_space_1001b8d7(int* count, uint8_t* f) {
    int c;
    do {
        ++*count;
        c = crt_getc_1001b8a6(f);
    } while (crt_isspace_1001808e()(c) != 0);
    return c;
}
D3D_HOOK(0x1001b8d7, crt_skip_space_1001b8d7, "56 8b 74 24 08 57");

// strlen: Anzahl der Zeichen bis zur ersten 0.
// FUNCTION: D3D 0x1001b900
size_t __cdecl crt_strlen_1001b900(const char* s) {
    const char* p = s;
    while (*p != 0) ++p;
    return static_cast<size_t>(p - s);
}
D3D_HOOK(0x1001b900, crt_strlen_1001b900, "8b 4c 24 04 f7 c1 03 00 00 00");

// strchr: Zeichen als Byte verglichen, die abschließende 0 zählt als Zeichen.
// FUNCTION: D3D 0x1001b990
char* __cdecl crt_strchr_1001b990(const char* s, int c) {
    const char ch = static_cast<char>(c);
    for (;; ++s) {
        if (*s == ch) return const_cast<char*>(s);
        if (*s == '\0') return nullptr;
    }
}
D3D_HOOK(0x1001b990, crt_strchr_1001b990, "33 c0 8a 44 24 08");

// Zeiger auf das Zeichen vor cur (Doppelbyte-Zeichen zählen als eins): 0, wenn cur nicht hinter start liegt. Ohne
// Doppelbyte-Zeichensatz cur - 1. Sonst zählt die Länge der Folge von Führungsbytes vor cur, ob cur - 1 oder cur - 2.
// FUNCTION: D3D 0x1001ba4c
const uint8_t* __cdecl crt_mbsdec_1001ba4c(const uint8_t* start, const uint8_t* cur) {
    if (u32(start) >= u32(cur)) return nullptr;
    if (g_mb_codepage_flag_100d242c() == 0) return cur - 1;
    const uint8_t* p = cur - 1;
    if (is_lead_byte(*p)) return cur - 2;
    do {
        --p;
    } while (u32(start) <= u32(p) && is_lead_byte(*p));
    return cur - (static_cast<uint32_t>(cur - p) & 1) - 1;
}
D3D_HOOK(0x1001ba4c, crt_mbsdec_1001ba4c, "8b 44 24 08 39 44 24 04");

// strncpy mit Doppelbyte-Zeichen: Führungs- und Folgebyte werden zusammen kopiert, ein abgeschnittenes Zeichen wird
// durch 0 ersetzt, der Rest mit 0 aufgefüllt. Ohne Doppelbyte-Zeichensatz strncpy 0x100179f0. Gibt dest zurück.
// FUNCTION: D3D 0x1001be74
char* __cdecl crt_mbs_strncpy_1001be74(char* dest, const char* src, unsigned count) {
    if (g_mb_codepage_flag_100d242c() == 0) return crt_strncpy_100179f0()(dest, src, count);

    char* d = dest;
    unsigned left = count;
    if (left != 0) {
        for (;;) {
            const uint8_t c = static_cast<uint8_t>(*src);
            --left;
            *d = static_cast<char>(c);
            if (is_lead_byte(c)) {
                ++d;
                ++src;
                if (left == 0) {
                    d[-1] = 0;
                    break;
                }
                const char trail = *src;
                --left;
                *d = trail;
                ++d;
                ++src;
                if (trail == 0) {
                    d[-2] = 0;
                    break;
                }
            } else {
                ++d;
                ++src;
                if (c == 0) break;
            }
            if (left == 0) break;
        }
    }
    for (; left != 0; --left) *d++ = 0;
    return dest;
}
D3D_HOOK(0x1001be74, crt_mbs_strncpy_1001be74, "55 8b ec 83 3d 2c 24 0d 10 00");

// Windows-Fehlercode nach doserrno und auf den C-Fehler (errno) abbilden: Tabelle bei 0x1002ad38, sonst Bereiche
// 0x13..0x24 -> 0xd, 0xbc..0xca -> 8, Rest 0x16. Die Rückgabe des Originals ist undefiniert.
// FUNCTION: D3D 0x1001befe
void __cdecl crt_map_oserr_1001befe(DWORD code) {
    g_doserrno_100cab68() = code;
    const uint32_t* tab = g_errtab_1002ad38();
    int index = 0;
    for (const uint32_t* e = tab; e < g_errtab_end_1002aea0(); e += 2, ++index) {
        if (code == *e) {
            g_errno_100cab64() = static_cast<int>(tab[index * 2 + 1]);
            return;
        }
    }
    if (code >= 0x13 && code <= 0x24) {
        g_errno_100cab64() = 0xd;
        return;
    }
    if (code < 0xbc) {
        g_errno_100cab64() = 0x16;
        return;
    }
    g_errno_100cab64() = code <= 0xca ? 8 : 0x16;
}
D3D_HOOK(0x1001befe, crt_map_oserr_1001befe, "8b 4c 24 04 33 d2");

// ST0 verwerfen und 0 laden.
// FUNCTION: D3D 0x1001c386
__declspec(naked) void crt_fp_zero_1001c386() {
    __asm {
        fstp st(0)
        fldz
        ret
    }
}
D3D_HOOK(0x1001c386, crt_fp_zero_1001c386, "dd d8 d9 ee c3");

// Wie 0x1001c467, zusätzlich das zweite Argument (EBP+0x18/0x1c) in den Rahmen; danach weiter im gemeinsamen
// Körper 0x1001c470 des Originals (der Hook auf 0x1001c467 überschreibt nur 0x1001c467 bis 0x1001c46b).
// FUNCTION: D3D 0x1001c450
__declspec(naked) void crt_two_arg_error_handling_1001c450() {
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x20
        mov dword ptr [ebp - 0x20], eax
        mov eax, dword ptr [ebp + 0x18]
        mov dword ptr [ebp - 0x10], eax
        mov eax, dword ptr [ebp + 0x1c]
        mov dword ptr [ebp - 0xc], eax
        jmp dword ptr [va_1001c470]
    }
}
D3D_HOOK(0x1001c450, crt_two_arg_error_handling_1001c450, "55 8b ec 83 c4 e0");

// Fehlerbehandlung mit einem Argument: EAX Fehlertyp, ECX Name, EDX Nummer, ST0 Ergebnis, Steuerwort auf dem
// Stapel; ruft 0x1001fe3b, lädt das Ergebnis zurück und stellt das Steuerwort wieder her.
// FUNCTION: D3D 0x1001c467
__declspec(naked) void crt_start_one_arg_error_1001c467() {
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x20
        mov dword ptr [ebp - 0x20], eax
        fstp qword ptr [ebp - 0x8]
        mov dword ptr [ebp - 0x1c], ecx
        mov eax, dword ptr [ebp + 0x10]
        mov ecx, dword ptr [ebp + 0x14]
        mov dword ptr [ebp - 0x18], eax
        mov dword ptr [ebp - 0x14], ecx
        lea eax, [ebp + 0x8]
        lea ecx, [ebp - 0x20]
        push eax
        push ecx
        push edx
        call dword ptr [va_1001fe3b]
        add esp, 0xc
        fld qword ptr [ebp - 0x8]
        cmp word ptr [ebp + 0x8], 0x27f
        jz l_1001c4a1
        fldcw word ptr [ebp + 0x8]
    l_1001c4a1:
        leave
        ret
    }
}
D3D_HOOK(0x1001c467, crt_start_one_arg_error_1001c467, "55 8b ec 83 c4 e0");

// 2 hoch ST0 (F2XM1 auf den Bruchteil, FSCALE mit dem ganzzahligen Teil), Ergebnis in ST0.
// FUNCTION: D3D 0x1001c4b0
__declspec(naked) void crt_fp_pow2_1001c4b0() {
    __asm {
        fld st(0)
        frndint
        fsubr st(1), st(0)
        fxch st(1)
        fchs
        f2xm1
        fld1
        faddp st(1), st(0)
        fscale
        fstp st(1)
        ret
    }
}
D3D_HOOK(0x1001c4b0, crt_fp_pow2_1001c4b0, "d9 c0 d9 fc dc e1");

// Rechenwerk-Steuerwort laden: Rundungsbits (0x300) des Arguments, alle Ausnahmen maskiert (0x7f).
// FUNCTION: D3D 0x1001c4c5
__declspec(naked) void crt_fpu_set_control_1001c4c5() {
    __asm {
        mov edx, dword ptr [esp + 0x4]
        and edx, 0x300
        or edx, 0x7f
        mov word ptr [esp + 0x6], dx
        fldcw word ptr [esp + 0x6]
        ret
    }
}
D3D_HOOK(0x1001c4c5, crt_fpu_set_control_1001c4c5, "8b 54 24 04 81 e2 00 03 00 00");

// Register-Konvention: EAX = Statuswort-Bits. Ergebnis 7, wenn Bit 0x80000 gesetzt, sonst 1 und ST0 += Konstante
// 0x10023450.
// FUNCTION: D3D 0x1001c4dc
__declspec(naked) void crt_fn_1001c4dc() {
    __asm {
        test eax, 0x80000
        jz l_1001c4e9
        mov eax, 0x7
        ret
    l_1001c4e9:
        push eax
        mov eax, va_10023450
        fadd qword ptr [eax]
        pop eax
        mov eax, 0x1
        ret
    }
}
D3D_HOOK(0x1001c4dc, crt_fn_1001c4dc, "a9 00 00 08 00 74 06");

// double an EDX nach ST0 laden; Unendlich und NaN als 80-Bit-Wert mit gleicher Mantisse. EAX = obere Hälfte, ZF = 1
// auf dem NaN/Inf-Weg (TEST EAX,0), sonst EAX = Exponentenbits.
// FUNCTION: D3D 0x1001c4f5
__declspec(naked) void crt_fload_withfb_1001c4f5() {
    __asm {
        mov eax, dword ptr [edx + 0x4]
        and eax, 0x7ff00000
        cmp eax, 0x7ff00000
        jz l_1001c507
        fld qword ptr [edx]
        ret
    l_1001c507:
        mov eax, dword ptr [edx + 0x4]
        sub esp, 0xa
        or eax, 0x7fff0000
        mov dword ptr [esp + 0x6], eax
        mov eax, dword ptr [edx + 0x4]
        mov ecx, dword ptr [edx]
        shld eax, ecx, 0xb
        shl ecx, 0xb
        mov dword ptr [esp + 0x4], eax
        mov dword ptr [esp], ecx
        fld tbyte ptr [esp]
        add esp, 0xa
        test eax, 0x0
        mov eax, dword ptr [edx + 0x4]
        ret
    }
}
D3D_HOOK(0x1001c4f5, crt_fload_withfb_1001c4f5, "8b 42 04 25 00 00 f0 7f");

// Exponentenbits der oberen Hälfte eines double, bei NaN/Inf die ganze obere Hälfte; ZF = 1 bei NaN/Inf.
// FUNCTION: D3D 0x1001c538
__declspec(naked) void crt_fn_1001c538() {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        and eax, 0x7ff00000
        cmp eax, 0x7ff00000
        jz l_1001c549
        ret
    l_1001c549:
        mov eax, dword ptr [esp + 0x8]
        ret
    }
}
D3D_HOOK(0x1001c538, crt_fn_1001c538, "8b 44 24 08 25 00 00 f0 7f");

// Ende eines Mathe-Intrinsics ohne Fehlerprüfung: gesichertes Steuerwort auf dem Stapel zurückladen (außer 0x27f)
// und vom Stapel nehmen.
// FUNCTION: D3D 0x1001c54e
__declspec(naked) void crt_fpu_restore_control_1001c54e() {
    __asm {
        cmp word ptr [esp], 0x27f
        jz l_1001c559
        fldcw word ptr [esp]
    l_1001c559:
        pop edx
        ret
    }
}
D3D_HOOK(0x1001c54e, crt_fpu_restore_control_1001c54e, "66 81 3c 24 7f 02");

// Ende eines Mathe-Intrinsics: bei Genauigkeitsfehler (0x20 im gesicherten Steuerwort und im Statuswort)
// Fehlerbehandlung 0x1001c467, sonst Steuerwort zurück; nimmt das Steuerwort vom Stapel.
// FUNCTION: D3D 0x1001c55b
__declspec(naked) void crt_math_exit_1001c55b() {
    __asm {
        mov ax, word ptr [esp]
        cmp ax, 0x27f
        jz l_1001c583
        and ax, 0x20
        jz l_1001c580
        wait
        fnstsw ax
        and ax, 0x20
        jz l_1001c580
        mov eax, 0x8
        call dword ptr [va_1001c467]
        pop edx
        ret
    l_1001c580:
        fldcw word ptr [esp]
    l_1001c583:
        pop edx
        ret
    }
}
D3D_HOOK(0x1001c55b, crt_math_exit_1001c55b, "66 8b 04 24 66 3d 7f 02");

// Ende eines Mathe-Intrinsics mit Bereichsprüfung: Unterlauf (Exponent 0) oder Überlauf (Exponent voll) skaliert
// ST0 mit den Konstanten ab 0x10023464 und meldet Fehler 4 bzw. 3; Fehler 8, wenn Bit 0x20 im gesicherten
// Steuerwort 0 und im Statuswort 1 ist. EDX = 0x1d geht an 0x1001c450 (zwei Argumente), sonst 0x1001c467.
// Ohne Fehler Steuerwort zurück (außer 0x27f). Nimmt das Steuerwort vom Stapel.
// FUNCTION: D3D 0x1001c599
__declspec(naked) void crt_math_exit_range_1001c599() {
    __asm {
        sub esp, 0x8
        fst qword ptr [esp]
        mov eax, dword ptr [esp + 0x4]
        add esp, 0x8
        and eax, 0x7ff00000
        jz l_1001c5ea
        cmp eax, 0x7ff00000
        jz l_1001c613
        mov ax, word ptr [esp]
        cmp ax, 0x27f
        jz l_1001c5e8
        and ax, 0x20
        jnz l_1001c5e5
        wait
        fnstsw ax
        and ax, 0x20
        jz l_1001c5e5
        mov eax, 0x8
    l_1001c5d2:
        cmp edx, 0x1d
        jz l_1001c5de
        call dword ptr [va_1001c467]
        pop edx
        ret
    l_1001c5de:
        call dword ptr [va_1001c450]
        pop edx
        ret
    l_1001c5e5:
        fldcw word ptr [esp]
    l_1001c5e8:
        pop edx
        ret
    l_1001c5ea:
        push eax
        mov eax, va_1002347c
        fld qword ptr [eax]
        pop eax
        fxch st(1)
        fscale
        fstp st(1)
        fld st(0)
        fabs
        push eax
        mov eax, va_1002346c
        fcomp qword ptr [eax]
        pop eax
        wait
        fnstsw ax
        sahf
        mov eax, 0x4
        jae l_1001c5d2
        push eax
        mov eax, va_1002348c
        fmul qword ptr [eax]
        pop eax
        jmp l_1001c5d2
    l_1001c613:
        push eax
        mov eax, va_10023474
        fld qword ptr [eax]
        pop eax
        fxch st(1)
        fscale
        fstp st(1)
        fld st(0)
        fabs
        push eax
        mov eax, va_10023464
        fcomp qword ptr [eax]
        pop eax
        wait
        fnstsw ax
        sahf
        mov eax, 0x3
        jbe l_1001c5d2
        push eax
        mov eax, va_10023484
        fmul qword ptr [eax]
        pop eax
        jmp l_1001c5d2
    }
}
D3D_HOOK(0x1001c599, crt_math_exit_range_1001c599, "83 ec 08 dd 14 24");

// pow-Sonderfälle (x, y, out) bei unendlichem y oder x: schreibt das Ergebnis nach *out (Konstanten 0x1002b380,
// 0x1002b388, 0x1002b3a0, 0 oder 1, Auswahl über Vergleiche von |x| mit 0x100231e0 und von y mit 0x10023358 sowie
// die Parität aus 0x1001c76c). Rückgabe 1 nur auf dem Weg mit 0x1002b388 (y unendlich, |x| gleich 0x100231e0),
// sonst 0. Vergleiche per FCOMP/SAHF wie im Original (NaN-Verhalten), darum 1:1.
// FUNCTION: D3D 0x1001c63c
__declspec(naked) int __cdecl crt_pow_special_1001c63c(double, double, double*) {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        push ecx
        fld qword ptr [ebp + 0x8]
        push eax
        mov eax, va_10023358
        fcomp qword ptr [eax]
        pop eax
        fld qword ptr [ebp + 0x8]
        push esi
        xor edx, edx
        xor esi, esi
        fnstsw ax
        sahf
        jae l_1001c659
        fchs
    l_1001c659:
        fstp qword ptr [ebp - 0x8]
        mov eax, 0x7ff00000
        mov ecx, 0xfff00000
        cmp dword ptr [ebp + 0x14], eax
        jnz l_1001c69f
        cmp dword ptr [ebp + 0x10], edx
        jnz l_1001c6c7
        fld qword ptr [ebp - 0x8]
        push eax
        mov eax, va_100231e0
        fcomp qword ptr [eax]
        pop eax
        fnstsw ax
        sahf
        ja l_1001c6e3
        fld qword ptr [ebp - 0x8]
        push eax
        mov eax, va_100231e0
        fcomp qword ptr [eax]
        pop eax
        fnstsw ax
        sahf
        jb l_1001c6f9
    l_1001c68c:
        push eax
        mov eax, va_1002b388
        fld qword ptr [eax]
        pop eax
        mov eax, dword ptr [ebp + 0x18]
        push 0x1
        pop esi
        fstp qword ptr [eax]
        jmp l_1001c767
    l_1001c69f:
        cmp dword ptr [ebp + 0x14], ecx
        jnz l_1001c6c7
        cmp dword ptr [ebp + 0x10], edx
        jnz l_1001c6c7
        fld qword ptr [ebp - 0x8]
        push eax
        mov eax, va_100231e0
        fcomp qword ptr [eax]
        pop eax
        fnstsw ax
        sahf
        ja l_1001c6f9
        fld qword ptr [ebp - 0x8]
        push eax
        mov eax, va_100231e0
        fcomp qword ptr [eax]
        pop eax
        fnstsw ax
        sahf
        jae l_1001c68c
        jmp l_1001c6e3
    l_1001c6c7:
        cmp dword ptr [ebp + 0xc], eax
        jnz l_1001c6fd
        cmp dword ptr [ebp + 0x8], edx
        jnz l_1001c767
        fld qword ptr [ebp + 0x10]
        push eax
        mov eax, va_10023358
        fcomp qword ptr [eax]
        pop eax
        fnstsw ax
        sahf
        jbe l_1001c6eb
    l_1001c6e3:
        push eax
        mov eax, va_1002b380
        fld qword ptr [eax]
        pop eax
        jmp l_1001c762
    l_1001c6eb:
        fld qword ptr [ebp + 0x10]
        push eax
        mov eax, va_10023358
        fcomp qword ptr [eax]
        pop eax
        fnstsw ax
        sahf
        jae l_1001c760
    l_1001c6f9:
        fldz
        jmp l_1001c762
    l_1001c6fd:
        cmp dword ptr [ebp + 0xc], ecx
        jnz l_1001c767
        cmp dword ptr [ebp + 0x8], edx
        jnz l_1001c767
        fld qword ptr [ebp + 0x10]
        push ecx
        push ecx
        fstp qword ptr [esp]
        call dword ptr [va_1001c76c]
        fld qword ptr [ebp + 0x10]
        push eax
        mov eax, va_10023358
        fcomp qword ptr [eax]
        pop eax
        pop ecx
        pop ecx
        mov ecx, eax
        fnstsw ax
        sahf
        jbe l_1001c73b
        push eax
        mov eax, va_1002b380
        fld qword ptr [eax]
        pop eax
        cmp ecx, 0x1
        jnz l_1001c733
        fchs
    l_1001c733:
        fstp qword ptr [ebp + 0x10]
        fld qword ptr [ebp + 0x10]
        jmp l_1001c762
    l_1001c73b:
        fld qword ptr [ebp + 0x10]
        push eax
        mov eax, va_10023358
        fcomp qword ptr [eax]
        pop eax
        fnstsw ax
        sahf
        jae l_1001c760
        cmp ecx, 0x1
        jnz l_1001c756
        push eax
        mov eax, va_1002b3a0
        fld qword ptr [eax]
        pop eax
        jmp l_1001c758
    l_1001c756:
        fldz
    l_1001c758:
        fstp qword ptr [ebp + 0x10]
        fld qword ptr [ebp + 0x10]
        jmp l_1001c762
    l_1001c760:
        fld1
    l_1001c762:
        mov eax, dword ptr [ebp + 0x18]
        fstp qword ptr [eax]
    l_1001c767:
        mov eax, esi
        pop esi
        leave
        ret
    }
}
D3D_HOOK(0x1001c63c, crt_pow_special_1001c63c, "55 8b ec 51 51 dd 45 08");

// Ganzzahl-Prüfung eines double: 0, wenn 0x10020061 eine der Klassen 0x90 meldet oder __frnd (0x1002004f) den
// Wert ändert; sonst 2, wenn auch die Hälfte (Teiler 0x10023360) ganzzahlig ist, und 1, wenn nicht.
// FUNCTION: D3D 0x1001c76c
__declspec(naked) int __cdecl crt_int_parity_1001c76c(double) {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        push ecx
        fld qword ptr [ebp + 0x8]
        push ecx
        push ecx
        fstp qword ptr [esp]
        call dword ptr [va_10020061]
        pop ecx
        test al, 0x90
        pop ecx
        jnz l_1001c7cd
        fld qword ptr [ebp + 0x8]
        push ecx
        push ecx
        fstp qword ptr [esp]
        call dword ptr [va_1002004f]
        fstp qword ptr [ebp - 0x8]
        fld qword ptr [ebp - 0x8]
        fcomp qword ptr [ebp + 0x8]
        pop ecx
        pop ecx
        fnstsw ax
        sahf
        jnz l_1001c7cd
        fld qword ptr [ebp + 0x8]
        push eax
        mov eax, va_10023360
        fdiv qword ptr [eax]
        pop eax
        push ecx
        push ecx
        fstp qword ptr [ebp + 0x8]
        fld qword ptr [ebp + 0x8]
        fstp qword ptr [esp]
        call dword ptr [va_1002004f]
        fcomp qword ptr [ebp + 0x8]
        pop ecx
        pop ecx
        fnstsw ax
        sahf
        jnz l_1001c7c8
        push 0x2
        jmp l_1001c7ca
    l_1001c7c8:
        push 0x1
    l_1001c7ca:
        pop eax
        leave
        ret
    l_1001c7cd:
        xor eax, eax
        leave
        ret
    }
}
D3D_HOOK(0x1001c76c, crt_int_parity_1001c76c, "55 8b ec 51 51 dd 45 08");

// read: bis cnt Byte vom Deskriptor. Vorausgelesenes Zeichen (+5) zuerst; Textmodus (Flag 0x80): CR LF -> LF,
// 0x1a beendet (Flag 2 = Dateiende, außer bei Geräten 0x40), CR am Pufferende per Nachlesen eines Bytes klären.
// Fehler: errno 9 (ungültig, Zugriff verweigert), 0 bei gebrochener Pipe (0x6d), sonst Abbildung über 0x1001befe.
// FUNCTION: D3D 0x1001c7d1
int __cdecl crt_read_1001c7d1(unsigned fh, char* buf, unsigned cnt) {
    if (fh >= g_osfile_count_100d3780() || (osfile_entry(fh)[4] & 1) == 0) {
        g_doserrno_100cab68() = 0;
        g_errno_100cab64() = 9;
        return -1;
    }
    const uint8_t flags = osfile_entry(fh)[4];
    int bytesread = 0;
    char* p = buf;
    if (cnt == 0 || (flags & 2) != 0) return 0;
    if ((flags & 0x48) != 0 && static_cast<char>(osfile_entry(fh)[5]) != '\n') {
        --cnt;
        *buf = static_cast<char>(osfile_entry(fh)[5]);
        p = buf + 1;
        bytesread = 1;
        osfile_entry(fh)[5] = '\n';
    }
    DWORD os_read;
    HANDLE h = reinterpret_cast<HANDLE>(at<intptr_t>(osfile_entry(fh), 0));
    if (!ReadFile(h, p, cnt, &os_read, nullptr)) {
        const DWORD err = GetLastError();
        if (err == 5) {
            g_errno_100cab64() = 9;
            g_doserrno_100cab68() = 5;
            return -1;
        }
        if (err == 0x6d) return 0;
        crt_map_oserr_1001befe(err);
        return -1;
    }
    bytesread += static_cast<int>(os_read);
    uint8_t& fl = osfile_entry(fh)[4];
    if ((fl & 0x80) == 0) return bytesread;
    if (os_read != 0 && *buf == '\n') {
        fl = static_cast<uint8_t>(fl | 4);
    } else {
        fl = static_cast<uint8_t>(fl & ~4);
    }

    char* q = buf;
    char* const end = buf + bytesread;
    char* d = buf;
    while (u32(q) < u32(end)) {
        const char c = *q;
        if (c == 0x1a) {
            uint8_t& f2 = osfile_entry(fh)[4];
            if ((f2 & 0x40) == 0) f2 = static_cast<uint8_t>(f2 | 2);
            break;
        }
        if (c != '\r') {
            *d++ = c;
            ++q;
            continue;
        }
        if (u32(q) < u32(end - 1)) {
            if (q[1] == '\n') {
                q += 2;
                *d++ = '\n';
            } else {
                *d++ = '\r';
                ++q;
            }
            continue;
        }
        ++q;
        char peek;
        const HANDLE h2 = reinterpret_cast<HANDLE>(at<intptr_t>(osfile_entry(fh), 0));
        if ((!ReadFile(h2, &peek, 1, &os_read, nullptr) && GetLastError() != 0) || os_read == 0) {
            *d++ = '\r';
            continue;
        }
        if ((osfile_entry(fh)[4] & 0x48) != 0) {
            if (peek == '\n') {
                *d++ = '\n';
            } else {
                *d++ = '\r';
                osfile_entry(fh)[5] = static_cast<uint8_t>(peek);
            }
            continue;
        }
        if (d == buf && peek == '\n') {
            *d++ = '\n';
            continue;
        }
        crt_lseek_1001a912()(static_cast<int>(fh), -1, 1);
        if (peek != '\n') *d++ = '\r';
    }
    return static_cast<int>(d - buf);
}
D3D_HOOK(0x1001c7d1, crt_read_1001c7d1, "55 8b ec 83 ec 0c");

// isctype: Zeichen -1..255 über die Worttabelle (Zeiger 0x1002af40), sonst ein- oder zweibytig über
// 0x1001ef5c. Das Original lässt dessen Ergebnis über die obere Hälfte des Zeichenarguments schreiben; bei zwei
// Byte landet das zweite Wort über der unteren Hälfte von mask, die danach zum Ausmaskieren dient. Nachgebildet.
// FUNCTION: D3D 0x1001c9c7
int __cdecl crt_isctype_1001c9c7(int c, int mask) {
    if (static_cast<unsigned>(c + 1) <= 0x100) {
        return *reinterpret_cast<const uint16_t*>(g_lead_table_1002af40() + c * 2) & mask;
    }
    const uint8_t hi = static_cast<uint8_t>(c >> 8);
    uint8_t buf[4] = {};
    int n;
    if (g_lead_table_1002af40()[hi * 2 + 1] & 0x80) {
        buf[0] = hi;
        buf[1] = static_cast<uint8_t>(c);
        buf[2] = 0;
        n = 2;
    } else {
        buf[0] = static_cast<uint8_t>(c);
        buf[1] = 0;
        n = 1;
    }
    uint16_t slot[3] = {static_cast<uint16_t>(static_cast<uint32_t>(c) >> 16), static_cast<uint16_t>(mask),
                        static_cast<uint16_t>(static_cast<uint32_t>(mask) >> 16)};
    if (crt_getstringtype_1001ef5c()(1, buf, n, slot, 0, 0, 1) == 0) return 0;
    return slot[0] & static_cast<int>(slot[1] | static_cast<uint32_t>(slot[2]) << 16);
}
D3D_HOOK(0x1001c9c7, crt_isctype_1001c9c7, "55 8b ec 51 8b 45 08");

// memmove: bei überlappendem Ziel hinter der Quelle rückwärts, sonst vorwärts. Gibt dest zurück.
// FUNCTION: D3D 0x1001ca40
void* __cdecl crt_memmove_1001ca40(void* dest, const void* src, size_t count) {
    uint8_t* d = static_cast<uint8_t*>(dest);
    const uint8_t* s = static_cast<const uint8_t*>(src);
    if (u32(d) <= u32(s) || u32(d) >= u32(s) + count) {
        for (size_t i = 0; i < count; ++i) d[i] = s[i];
    } else {
        for (size_t i = count; i != 0; --i) d[i - 1] = s[i - 1];
    }
    return dest;
}
D3D_HOOK(0x1001ca40, crt_memmove_1001ca40, "55 8b ec 57 56 8b 75 0c");

// ftell: Dateiposition über lseek 0x1001a912 minus der gepufferten Restzahl. Im Textmodus zählt jedes LF im Puffer
// doppelt (CR LF auf der Platte); beim Lesen wird die Länge des zuletzt gelesenen Blocks abgezogen.
// FILE: +0 Zeiger, +4 Restzahl, +8 Puffer, +0xc Flags, +0x10 Deskriptor, +0x18 Puffergröße.
// FUNCTION: D3D 0x1001cd75
int __cdecl crt_ftell_1001cd75(uint8_t* f) {
    const int fh = at<int>(f, 0x10);
    if (at<int>(f, 4) < 0) at<int>(f, 4) = 0;
    LONG pos = crt_lseek_1001a912()(fh, 0, 1);
    if (pos < 0) return -1;
    const uint32_t flag = at<uint32_t>(f, 0xc);
    if ((flag & 0x108) == 0) return pos - at<int>(f, 4);
    char* const ptr = at<char*>(f, 0);
    char* const base = at<char*>(f, 8);
    int offset = static_cast<int>(ptr - base);
    if ((flag & 3) != 0) {
        if (osfile_entry(static_cast<unsigned>(fh))[4] & 0x80) {
            for (char* p = base; u32(p) < u32(ptr); ++p) {
                if (*p == '\n') ++offset;
            }
        }
    } else if ((flag & 0x80) == 0) {
        g_errno_100cab64() = 0x16;
        return -1;
    }
    if (pos == 0) return offset;
    if ((at<uint8_t>(f, 0xc) & 1) == 0) return offset + pos;
    const int cnt = at<int>(f, 4);
    if (cnt == 0) return 0 + pos;
    uint32_t rdcnt = static_cast<uint32_t>(ptr - base) + static_cast<uint32_t>(cnt);
    if (osfile_entry(static_cast<unsigned>(fh))[4] & 0x80) {
        if (crt_lseek_1001a912()(fh, 0, 2) == pos) {
            char* p = at<char*>(f, 8);
            char* const stop = p + rdcnt;
            for (; u32(p) < u32(stop); ++p) {
                if (*p == '\n') ++rdcnt;
            }
            if (at<uint8_t>(f, 0xd) & 0x20) ++rdcnt;
        } else {
            crt_lseek_1001a912()(fh, pos, 0);
            const uint32_t fl = at<uint32_t>(f, 0xc);
            uint32_t n = 0x200;
            if (rdcnt > 0x200 || (fl & 8) == 0 || (fl & 0x400) != 0) n = at<uint32_t>(f, 0x18);
            rdcnt = n;
            if (osfile_entry(static_cast<unsigned>(fh))[4] & 4) ++rdcnt;
        }
    }
    pos -= static_cast<LONG>(rdcnt);
    return offset + pos;
}
D3D_HOOK(0x1001cd75, crt_ftell_1001cd75, "55 8b ec 83 ec 0c");

// close: Win32-Handle schließen (nicht, wenn Deskriptor 1 und 2 dasselbe Handle haben), Tabelleneintrag über
// 0x1001ea60 freigeben, Flags löschen. Fehler: errno 9 bei ungültigem Deskriptor, sonst Abbildung über 0x1001befe.
// FUNCTION: D3D 0x1001cecd
int __cdecl crt_close_1001cecd(unsigned fh) {
    if (fh >= g_osfile_count_100d3780() || (osfile_entry(fh)[4] & 1) == 0) {
        g_doserrno_100cab68() = 0;
        g_errno_100cab64() = 9;
        return -1;
    }
    DWORD err = 0;
    if (crt_get_osfhandle_1001eada()(fh) != -1) {
        bool skip = false;
        if (fh == 1 || fh == 2) {
            const intptr_t h2 = crt_get_osfhandle_1001eada()(2);
            skip = crt_get_osfhandle_1001eada()(1) == h2;
        }
        if (!skip) {
            const HANDLE h = reinterpret_cast<HANDLE>(crt_get_osfhandle_1001eada()(fh));
            if (!CloseHandle(h)) err = GetLastError();
        }
    }
    crt_free_osfhnd_1001ea60()(static_cast<int>(fh));
    osfile_entry(fh)[4] = 0;
    if (err != 0) {
        crt_map_oserr_1001befe(err);
        return -1;
    }
    return 0;
}
D3D_HOOK(0x1001cecd, crt_close_1001cecd, "53 55 56 57 8b 7c 24 14");

// Puffer eines Stroms freigeben, wenn er offen ist (Flags 0x83) und einen eigenen Puffer hat (0x8); Flags 0x8 und
// 0x400 löschen, Zeiger und Zähler auf 0. EAX bleibt sonst das Flagwort.
// FUNCTION: D3D 0x1001cf80
int __cdecl crt_freebuf_1001cf80(uint8_t* f) {
    const int flag = at<int>(f, 0xc);
    if ((flag & 0x83) == 0 || (flag & 8) == 0) return flag;
    fn_10018a43()(at<void*>(f, 8));
    at<uint16_t>(f, 0xc) &= 0xfbf7;
    at<void*>(f, 0) = nullptr;
    at<void*>(f, 8) = nullptr;
    at<int>(f, 4) = 0;
    return 0;
}
D3D_HOOK(0x1001cf80, crt_freebuf_1001cf80, "56 8b 74 24 08 8b 46 0c");

// Strom öffnen: Modus "r"/"w"/"a" mit den Zusätzen + t b c n S R T D in Open-Flags und Stromflags übersetzen
// (ungültiger oder doppelter Zusatz beendet die Auswertung), Datei über 0x100200f3 öffnen, FILE-Block füllen.
// Gibt stream oder 0 zurück.
// FUNCTION: D3D 0x1001cfab
uint8_t* __cdecl crt_openfile_1001cfab(const char* name, const char* mode, int shflag, uint8_t* stream) {
    uint32_t sflag = static_cast<uint32_t>(g_commode_100cad50());
    uint32_t oflag;
    bool seen_cn = false;
    bool seen_rs = false;
    switch (*mode) {
        case 'a':
            oflag = 0x109;
            sflag |= 2;
            break;
        case 'r':
            oflag = 0;
            sflag |= 1;
            break;
        case 'w':
            oflag = 0x301;
            sflag |= 2;
            break;
        default:
            return nullptr;
    }
    bool valid = true;
    for (;;) {
        const signed char c = static_cast<signed char>(*++mode);
        if (c == 0 || !valid) break;
        switch (c) {
            case 'T':
                if (oflag & 0x1000)
                    valid = false;
                else
                    oflag |= 0x1000;
                break;
            case '+':
                if (oflag & 2) {
                    valid = false;
                } else {
                    oflag = (oflag & ~1u) | 2;
                    sflag = (sflag & ~3u) | 0x80;
                }
                break;
            case 'D':
                if (oflag & 0x40)
                    valid = false;
                else
                    oflag |= 0x40;
                break;
            case 'R':
                if (seen_rs) {
                    valid = false;
                } else {
                    seen_rs = true;
                    oflag |= 0x10;
                }
                break;
            case 'S':
                if (seen_rs) {
                    valid = false;
                } else {
                    seen_rs = true;
                    oflag |= 0x20;
                }
                break;
            case 'b':
                if (oflag & 0xc000)
                    valid = false;
                else
                    oflag |= 0x8000;
                break;
            case 'c':
                if (seen_cn) {
                    valid = false;
                } else {
                    seen_cn = true;
                    sflag |= 0x4000;
                }
                break;
            case 'n':
                if (seen_cn) {
                    valid = false;
                } else {
                    seen_cn = true;
                    sflag &= ~0x4000u;
                }
                break;
            case 't':
                if (oflag & 0xc000)
                    valid = false;
                else
                    oflag |= 0x4000;
                break;
            default:
                valid = false;
                break;
        }
    }
    const int fh = fn_100200f3()(name, static_cast<int>(oflag), shflag, 0x1a4);
    if (fh < 0) return nullptr;
    ++g_buffers_allocated_100cab5c();
    at<uint32_t>(stream, 0xc) = sflag;
    at<uint32_t>(stream, 4) = 0;
    at<uint32_t>(stream, 0) = 0;
    at<uint32_t>(stream, 8) = 0;
    at<uint32_t>(stream, 0x1c) = 0;
    at<int>(stream, 0x10) = fh;
    return stream;
}
D3D_HOOK(0x1001cfab, crt_openfile_1001cfab, "55 8b ec 51 51 53");

// Freien FILE-Block suchen: erster leerer Tabellenplatz (dann 0x20 Byte per malloc) oder erster Block ohne die
// Flags 0x83; Felder zurücksetzen (Deskriptor -1). 0, wenn keiner frei ist oder malloc scheitert.
// FUNCTION: D3D 0x1001d11b
uint8_t* __cdecl crt_getstream_1001d11b() {
    const int n = g_nstream_100d3660();
    if (n <= 0) return nullptr;
    uint8_t** const tab = g_piob_100d2648();
    uint8_t* s = nullptr;
    int i = 0;
    for (;; ++i) {
        if (i >= n) return nullptr;
        if (tab[i] == nullptr) {
            g_piob_100d2648()[i] = static_cast<uint8_t*>(crt_malloc_10018991()(0x20));
            s = g_piob_100d2648()[i];
            if (s == nullptr) return nullptr;
            break;
        }
        if ((at<uint8_t>(tab[i], 0xc) & 0x83) == 0) {
            s = tab[i];
            break;
        }
    }
    if (s == nullptr) return nullptr;
    at<int>(s, 0x10) = -1;
    at<uint32_t>(s, 4) = 0;
    at<uint32_t>(s, 0xc) = 0;
    at<uint32_t>(s, 8) = 0;
    at<uint32_t>(s, 0) = 0;
    at<uint32_t>(s, 0x1c) = 0;
    return s;
}
D3D_HOOK(0x1001d11b, crt_getstream_1001d11b, "8b 15 60 36 0d 10");

// strcpy (das Original springt nach 2 Befehlen in den Kopierteil von strcat 0x1001d1b0). Gibt dst zurück.
// FUNCTION: D3D 0x1001d1a0
char* __cdecl crt_strcpy_1001d1a0(char* dst, const char* src) {
    char* d = dst;
    while ((*d++ = *src++) != 0) {
    }
    return dst;
}
D3D_HOOK(0x1001d1a0, crt_strcpy_1001d1a0, "57 8b 7c 24 08 eb 6a");
