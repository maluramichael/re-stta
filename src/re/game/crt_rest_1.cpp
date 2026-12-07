// CRT-Rest der Exe aus 0x55323b bis 0x55430a, 1:1 aus der Disassembly, Beleg ghidra/dump.py <adresse>.
// Naked asm Befehl für Befehl (mit cl übersetzt und gegen die Exe verglichen; abweichend nur DS-Präfix, Aufrufe über
// re::orig-Zeiger bzw. direkt auf Nachbauten dieser Datei, Sprunglängen). Der Hook ist ein JMP, der Nachbau sieht
// denselben Stapel und dieselben Register. Aufrufe der Stapelprobe 0x54e710 immer über den Zeiger (Größe in EAX).
#include "re.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

// C4733 (FS:0 im Inline-asm): Der Rahmen registriert den Exe-Handler 0x554460 wie das Original, kein Handler dieser
// DLL.
#pragma warning(disable : 4733)

namespace {
auto* const crt_strstr_54d710 = re::orig<char* __cdecl(const char*, const char*)>(0x54d710);
auto* const strncmp_54e4b0 = re::orig<int __cdecl(const char*, const char*, int)>(0x54e4b0);
auto* const fn_54e710 = re::orig<void __cdecl()>(0x54e710);  // Stapelprobe, Größe in EAX, verschiebt ESP
auto* const crt_amsg_exit_54ec30 = re::orig<void __cdecl(int)>(0x54ec30);
auto* const crt_malloc = re::orig<void* __cdecl(size_t)>(0x54ec79);  // malloc der Exe-CRT
auto* const fn_54ed2b = re::orig<int __cdecl(void*)>(0x54ed2b);      // free der Exe-CRT
auto* const crt_strlen_550920 = re::orig<size_t __cdecl(const char*)>(0x550920);
auto* const crt_strchr_5509b0 = re::orig<char* __cdecl(const char*, int)>(0x5509b0);
auto* const crt_strnlen_55345f = re::orig<int __cdecl(const unsigned char*, int)>(0x55345f);
auto* const crt_resolve_codepage_5538b1 = re::orig<int __cdecl(int)>(0x5538b1);
auto* const crt_codepage_to_langid_5538fb = re::orig<int __cdecl(int)>(0x5538fb);
auto* const crt_table_find_553cc3 = re::orig<int* __cdecl(int)>(0x553cc3);
auto* const crt_strcpy_555b80 = re::orig<char* __cdecl(char*, const char*)>(0x555b80);
auto* const crt_memset_5563b0 = re::orig<void* __cdecl(void*, int, size_t)>(0x5563b0);
auto* const crt_is_lead_byte_557c2e = re::orig<int __cdecl(int)>(0x557c2e);
auto* const crt_strtol_557c70 = re::orig<long __cdecl(const char*, const char**, unsigned)>(0x557c70);
}  // namespace

int __cdecl fn_55323b(int /*lcid*/, unsigned /*flags*/, const char* /*src*/, int /*srclen*/, char* /*dst*/,
                      int /*dstlen*/, int /*cp*/, int /*err*/);
int __cdecl crt_getstringtype_553554(unsigned /*type*/, const uint8_t* /*src*/, int /*n*/, uint16_t* /*out*/,
                                     int /*cp*/, int /*lcid*/, int /*err*/);
int __cdecl crt_setmbcp_553718(int /*codepage*/);
void __cdecl crt_mbctype_clear_55392e();
void __cdecl crt_mbctype_case_tables_553957();
void __cdecl crt_mbctype_init_once_553adc();
int __cdecl crt_exception_filter_553b82(unsigned long /*code*/, void* /*pointers*/);
char* __cdecl crt_cmdline_args_553d06();
void __cdecl crt_setup_environ_553d5e();
int __cdecl crt_setup_argv_553e17();
void __cdecl crt_parse_cmdline_553eb0(const char* /*cmd*/, char** /*argv*/, char* /*args*/, int* /*numargs*/,
                                      int* /*numchars*/);
void __cdecl crt_linker_version_554196(void* /*out*/);
int __cdecl crt_heap_select_5541c3();

// Locale-Hülle um LCMapString: stellt beim ersten Aufruf fest, ob LCMapStringW geht (0x5caa6c = 1) oder nur
// LCMapStringA (= 2). Quelllänge > 0 vorher über 0x55345f begrenzen. W-Fall: Quelle per MultiByteToWideChar
// (Codepage Argument 7, sonst 0x5caa58) in einen Stapelpuffer (0x54e710), abbilden; bei Flag 0x400 Ergebnis direkt,
// sonst über einen zweiten Stapelpuffer und WideCharToMultiByte zurück. Rückgabe: Länge, 0 bei Fehler.
// SEH-Rahmen mit Handler 0x554460 und Scope-Tabelle 0x55cba8 (Direktwerte bleiben Exe-Adressen). Die Tabelle zeigt
// auf Filter/Handler 0x55334b/0x55334f und 0x5533ff/0x553403 im Original; die laufen bei einer Ausnahme in der
// Stapelprobe dort und springen in den Originalrest ab 0x55335e bzw. 0x553411 (Originalbytes ab +5 unverändert,
// gleicher Rahmen einschließlich [ebp-0x18]). Darum fehlen sie hier.
// FUNCTION: STTA 0x55323b
__declspec(naked) int __cdecl fn_55323b(int /*lcid*/, unsigned /*flags*/, const char* /*src*/, int /*srclen*/,
                                        char* /*dst*/, int /*dstlen*/, int /*cp*/, int /*err*/) {
    __asm {
        push ebp
        mov ebp, esp
        push -0x1
        push 0x55cba8
        push 0x554460
        mov eax, fs:[0x0]
        push eax
        mov dword ptr fs:[0x0], esp
        sub esp, 0x1c
        push ebx
        push esi
        push edi
        mov dword ptr [ebp - 0x18], esp
        xor edi, edi
        cmp dword ptr ds:[0x5caa6c], edi
        jnz L_5532b1
        push edi
        push edi
        push 0x1
        pop ebx
        push ebx
        push 0x55cba4
        mov esi, 0x100
        push esi
        push edi
        call dword ptr ds:[0x55c0e4]
        test eax, eax
        jz L_55328f
        mov dword ptr ds:[0x5caa6c], ebx
        jmp L_5532b1
    L_55328f:
        push edi
        push edi
        push ebx
        push 0x55cba0
        push esi
        push edi
        call dword ptr ds:[0x55c0e8]
        test eax, eax
        jz L_5533c9
        mov dword ptr ds:[0x5caa6c], 0x2
    L_5532b1:
        cmp dword ptr [ebp + 0x14], edi
        jle L_5532c6
        push dword ptr [ebp + 0x14]
        push dword ptr [ebp + 0x10]
        call dword ptr [crt_strnlen_55345f]
        pop ecx
        pop ecx
        mov dword ptr [ebp + 0x14], eax
    L_5532c6:
        mov eax, dword ptr ds:[0x5caa6c]
        cmp eax, 0x2
        jnz L_5532ed
        push dword ptr [ebp + 0x1c]
        push dword ptr [ebp + 0x18]
        push dword ptr [ebp + 0x14]
        push dword ptr [ebp + 0x10]
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        call dword ptr ds:[0x55c0e8]
        jmp L_5533cb
    L_5532ed:
        cmp eax, 0x1
        jnz L_5533c9
        cmp dword ptr [ebp + 0x20], edi
        jnz L_553303
        mov eax, dword ptr ds:[0x5caa58]
        mov dword ptr [ebp + 0x20], eax
    L_553303:
        push edi
        push edi
        push dword ptr [ebp + 0x14]
        push dword ptr [ebp + 0x10]
        mov eax, dword ptr [ebp + 0x24]
        neg eax
        sbb eax, eax
        and eax, 0x8
        inc eax
        push eax
        push dword ptr [ebp + 0x20]
        call dword ptr ds:[0x55c15c]
        mov ebx, eax
        mov dword ptr [ebp - 0x1c], ebx
        cmp ebx, edi
        jz L_5533c9
        mov dword ptr [ebp - 0x4], edi
        lea eax, dword ptr [ebx + ebx*1]
        add eax, 0x3
        and al, 0xfc
        call dword ptr [fn_54e710]
        mov dword ptr [ebp - 0x18], esp
        mov eax, esp
        mov dword ptr [ebp - 0x24], eax
        or dword ptr [ebp - 0x4], 0xffffffff
        jmp L_55335e
    L_55335e:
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
RE_HOOK(0x55323b, fn_55323b, "55 8b ec 6a ff 68 a8 cb 55 00");

// Locale-Hülle um GetStringType: beim ersten Aufruf Test, ob GetStringTypeW geht (0x5caa78 = 1) oder nur
// GetStringTypeA (= 2). A-Fall: GetStringTypeA mit LCID aus Argument 6 (sonst 0x5caa48). W-Fall: Quelle per
// MultiByteToWideChar in einen genullten Stapelpuffer (0x54e710, 0x5563b0), dann GetStringTypeW. Rückgabe wie
// GetStringType, 0 bei Fehler.
// SEH-Rahmen mit Handler 0x554460 und Scope-Tabelle 0x55cbc0 (Direktwerte bleiben Exe-Adressen). Die Tabelle zeigt
// auf Filter/Handler 0x55364d/0x553651 im Original; die laufen bei einer Ausnahme in der Stapelprobe dort und springen
// in den Originalrest ab 0x553658 (Originalbytes ab +5 unverändert, gleicher Rahmen einschließlich [ebp-0x18]). Darum
// fehlen sie hier.
// FUNCTION: STTA 0x553554
__declspec(naked) int __cdecl crt_getstringtype_553554(unsigned /*type*/, const uint8_t* /*src*/, int /*n*/,
                                                       uint16_t* /*out*/, int /*cp*/, int /*lcid*/, int /*err*/) {
    __asm {
        push ebp
        mov ebp, esp
        push -0x1
        push 0x55cbc0
        push 0x554460
        mov eax, fs:[0x0]
        push eax
        mov dword ptr fs:[0x0], esp
        sub esp, 0x18
        push ebx
        push esi
        push edi
        mov dword ptr [ebp - 0x18], esp
        mov eax, dword ptr ds:[0x5caa78]
        xor ebx, ebx
        cmp eax, ebx
        jnz L_5535c3
        lea eax, dword ptr [ebp - 0x1c]
        push eax
        push 0x1
        pop esi
        push esi
        push 0x55cba4
        push esi
        call dword ptr ds:[0x55c0dc]
        test eax, eax
        jz L_5535a1
        mov eax, esi
        jmp L_5535be
    L_5535a1:
        lea eax, dword ptr [ebp - 0x1c]
        push eax
        push esi
        push 0x55cba0
        push esi
        push ebx
        call dword ptr ds:[0x55c0e0]
        test eax, eax
        jz L_553689
        push 0x2
        pop eax
    L_5535be:
        mov dword ptr ds:[0x5caa78], eax
    L_5535c3:
        cmp eax, 0x2
        jnz L_5535ec
        mov eax, dword ptr [ebp + 0x1c]
        cmp eax, ebx
        jnz L_5535d4
        mov eax, dword ptr ds:[0x5caa48]
    L_5535d4:
        push dword ptr [ebp + 0x14]
        push dword ptr [ebp + 0x10]
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        push eax
        call dword ptr ds:[0x55c0e0]
        jmp L_55368b
    L_5535ec:
        cmp eax, 0x1
        jnz L_553689
        cmp dword ptr [ebp + 0x18], ebx
        jnz L_553602
        mov eax, dword ptr ds:[0x5caa58]
        mov dword ptr [ebp + 0x18], eax
    L_553602:
        push ebx
        push ebx
        push dword ptr [ebp + 0x10]
        push dword ptr [ebp + 0xc]
        mov eax, dword ptr [ebp + 0x20]
        neg eax
        sbb eax, eax
        and eax, 0x8
        inc eax
        push eax
        push dword ptr [ebp + 0x18]
        call dword ptr ds:[0x55c15c]
        mov dword ptr [ebp - 0x20], eax
        cmp eax, ebx
        jz L_553689
        mov dword ptr [ebp - 0x4], ebx
        lea edi, dword ptr [eax + eax*1]
        mov eax, edi
        add eax, 0x3
        and al, 0xfc
        call dword ptr [fn_54e710]
        mov dword ptr [ebp - 0x18], esp
        mov esi, esp
        mov dword ptr [ebp - 0x24], esi
        push edi
        push ebx
        push esi
        call dword ptr [crt_memset_5563b0]
        add esp, 0xc
        jmp L_553658
    L_553658:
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
RE_HOOK(0x553554, crt_getstringtype_553554, "55 8b ec 6a ff 68 c0 cb 55 00");

// Setzt die Multibyte-Codepage: Argument über 0x5538b1 auflösen, gleich der aktuellen (0x86afa8): 0 zurück. Codepage
// aus der Tabelle 0x5add68 (je 0x30 Byte): deren Lead-Byte-Bereiche als Bits in 0x86b0c1, sonst über GetCPInfo
// (Lead-Bytes Bit 4, bei MaxCharSize > 1 alle Bytes 1 bis 0xfe Bit 8). Danach LCID 0x86b1c4 (0x5538fb) und 0x553957.
// Codepage 0 oder GetCPInfo scheitert bei 0x5caa7c != 0: 0x55392e und 0x553957, Rückgabe 0; sonst bei Fehler -1.
// FUNCTION: STTA 0x553718
__declspec(naked) int __cdecl crt_setmbcp_553718(int /*codepage*/) {
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x18
        push ebx
        push esi
        push edi
        push dword ptr [ebp + 0x8]
        call dword ptr [crt_resolve_codepage_5538b1]
        mov esi, eax
        pop ecx
        cmp esi, dword ptr ds:[0x86afa8]
        mov dword ptr [ebp + 0x8], esi
        jz L_5538a5
        xor ebx, ebx
        cmp esi, ebx
        jz L_55389b
        xor edx, edx
        mov eax, 0x5add68
    L_55374c:
        cmp dword ptr [eax], esi
        jz L_5537c2
        add eax, 0x30
        inc edx
        cmp eax, 0x5ade58
        jc L_55374c
        lea eax, dword ptr [ebp - 0x18]
        push eax
        push esi
        call dword ptr ds:[0x55c0d8]
        cmp eax, 0x1
        jnz L_553893
        push 0x40
        xor eax, eax
        pop ecx
        mov edi, 0x86b0c0
        cmp dword ptr [ebp - 0x18], 0x1
        mov dword ptr ds:[0x86afa8], esi
        rep stosd
        stosb
        mov dword ptr ds:[0x86b1c4], ebx
        jbe L_553881
        cmp byte ptr [ebp - 0x12], 0x0
        jz L_553857
        lea ecx, dword ptr [ebp - 0x11]
    L_55379f:
        mov dl, byte ptr [ecx]
        test dl, dl
        jz L_553857
        movzx eax, byte ptr [ecx - 0x1]
        movzx edx, dl
    L_5537b0:
        cmp eax, edx
        ja L_55384b
        or byte ptr [eax + 0x86b0c1], 0x4
        inc eax
        jmp L_5537b0
    L_5537c2:
        push 0x40
        xor eax, eax
        pop ecx
        mov edi, 0x86b0c0
        rep stosd
        lea esi, dword ptr [edx + edx*2]
        mov dword ptr [ebp - 0x4], ebx
        shl esi, 0x4
        stosb
        lea ebx, dword ptr [esi + 0x5add78]
    L_5537de:
        cmp byte ptr [ebx], 0x0
        mov ecx, ebx
        jz L_553811
    L_5537e5:
        mov dl, byte ptr [ecx + 0x1]
        test dl, dl
        jz L_553811
        movzx eax, byte ptr [ecx]
        movzx edi, dl
        cmp eax, edi
        ja L_55380a
        mov edx, dword ptr [ebp - 0x4]
        mov dl, byte ptr [edx + 0x5add60]
    L_5537ff:
        or byte ptr [eax + 0x86b0c1], dl
        inc eax
        cmp eax, edi
        jbe L_5537ff
    L_55380a:
        inc ecx
        inc ecx
        cmp byte ptr [ecx], 0x0
        jnz L_5537e5
    L_553811:
        inc dword ptr [ebp - 0x4]
        add ebx, 0x8
        cmp dword ptr [ebp - 0x4], 0x4
        jc L_5537de
        mov eax, dword ptr [ebp + 0x8]
        mov dword ptr ds:[0x86afbc], 0x1
        push eax
        mov dword ptr ds:[0x86afa8], eax
        call dword ptr [crt_codepage_to_langid_5538fb]
        lea esi, dword ptr [esi + 0x5add6c]
        mov edi, 0x86afb0
        movsd
        movsd
        pop ecx
        mov dword ptr ds:[0x86b1c4], eax
        movsd
        jmp L_5538a0
    L_55384b:
        inc ecx
        inc ecx
        cmp byte ptr [ecx - 0x1], 0x0
        jnz L_55379f
    L_553857:
        push 0x1
        pop eax
    L_55385a:
        or byte ptr [eax + 0x86b0c1], 0x8
        inc eax
        cmp eax, 0xff
        jc L_55385a
        push esi
        call dword ptr [crt_codepage_to_langid_5538fb]
        pop ecx
        mov dword ptr ds:[0x86b1c4], eax
        mov dword ptr ds:[0x86afbc], 0x1
        jmp L_553887
    L_553881:
        mov dword ptr ds:[0x86afbc], ebx
    L_553887:
        xor eax, eax
        mov edi, 0x86afb0
        stosd
        stosd
        stosd
        jmp L_5538a0
    L_553893:
        cmp dword ptr ds:[0x5caa7c], ebx
        jz L_5538a9
    L_55389b:
        call crt_mbctype_clear_55392e
    L_5538a0:
        call crt_mbctype_case_tables_553957
    L_5538a5:
        xor eax, eax
        jmp L_5538ac
    L_5538a9:
        or eax, 0xffffffff
    L_5538ac:
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
RE_HOOK(0x553718, crt_setmbcp_553718, "55 8b ec 83 ec 18");

// Setzt die Multibyte-Tabelle 0x86b0c0 (257 Byte) und die Codepage-Globals 0x86afa8, 0x86afbc, 0x86b1c4 sowie
// 0x86afb0 bis 0x86afb8 auf 0 (Einzelbyte-Zustand).
// FUNCTION: STTA 0x55392e
__declspec(naked) void __cdecl crt_mbctype_clear_55392e() {
    __asm {
        push edi
        push 0x40
        pop ecx
        xor eax, eax
        mov edi, 0x86b0c0
        rep stosd
        stosb
        xor eax, eax
        mov edi, 0x86afb0
        mov dword ptr ds:[0x86afa8], eax
        mov dword ptr ds:[0x86afbc], eax
        mov dword ptr ds:[0x86b1c4], eax
        stosd
        stosd
        stosd
        pop edi
        ret
    }
}
RE_HOOK(0x55392e, crt_mbctype_clear_55392e, "57 6a 40 59 33 c0");

// Baut für die aktuelle Codepage die Umsetztabelle 0x86afc0 und die Bits 0x10 (groß) und 0x20 (klein) in 0x86b0c1.
// Mit GetCPInfo: 256 Bytes (Lead-Byte-Bereiche und Byte 0 als Leerzeichen) über 0x553554 klassifizieren und zweimal
// über 0x55323b abbilden (0x100 klein, 0x200 groß). Ohne CPInfo nur A bis Z und a bis z.
// FUNCTION: STTA 0x553957
__declspec(naked) void __cdecl crt_mbctype_case_tables_553957() {
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x514
        lea eax, dword ptr [ebp - 0x14]
        push esi
        push eax
        push dword ptr ds:[0x86afa8]
        call dword ptr ds:[0x55c0d8]
        cmp eax, 0x1
        jnz L_553a90
        xor eax, eax
        mov esi, 0x100
    L_553981:
        mov byte ptr [ebp + eax*1 - 0x114], al
        inc eax
        cmp eax, esi
        jc L_553981
        mov al, byte ptr [ebp - 0xe]
        mov byte ptr [ebp - 0x114], 0x20
        test al, al
        jz L_5539d2
        push ebx
        push edi
        lea edx, dword ptr [ebp - 0xd]
    L_5539a0:
        movzx ecx, byte ptr [edx]
        movzx eax, al
        cmp eax, ecx
        ja L_5539c7
        sub ecx, eax
        lea edi, dword ptr [ebp + eax*1 - 0x114]
        inc ecx
        mov eax, 0x20202020
        mov ebx, ecx
        shr ecx, 0x2
        rep stosd
        mov ecx, ebx
        and ecx, 0x3
        rep stosb
    L_5539c7:
        inc edx
        inc edx
        mov al, byte ptr [edx - 0x1]
        test al, al
        jnz L_5539a0
        pop edi
        pop ebx
    L_5539d2:
        push 0x0
        lea eax, dword ptr [ebp - 0x514]
        push dword ptr ds:[0x86b1c4]
        push dword ptr ds:[0x86afa8]
        push eax
        lea eax, dword ptr [ebp - 0x114]
        push esi
        push eax
        push 0x1
        call crt_getstringtype_553554
        push 0x0
        lea eax, dword ptr [ebp - 0x214]
        push dword ptr ds:[0x86afa8]
        push esi
        push eax
        lea eax, dword ptr [ebp - 0x114]
        push esi
        push eax
        push esi
        push dword ptr ds:[0x86b1c4]
        call fn_55323b
        push 0x0
        lea eax, dword ptr [ebp - 0x314]
        push dword ptr ds:[0x86afa8]
        push esi
        push eax
        lea eax, dword ptr [ebp - 0x114]
        push esi
        push eax
        push 0x200
        push dword ptr ds:[0x86b1c4]
        call fn_55323b
        add esp, 0x5c
        xor eax, eax
        lea ecx, dword ptr [ebp - 0x514]
    L_553a4d:
        mov dx, word ptr [ecx]
        test dl, 0x1
        jz L_553a6b
        or byte ptr [eax + 0x86b0c1], 0x10
        mov dl, byte ptr [ebp + eax*1 - 0x214]
    L_553a63:
        mov byte ptr [eax + 0x86afc0], dl
        jmp L_553a87
    L_553a6b:
        test dl, 0x2
        jz L_553a80
        or byte ptr [eax + 0x86b0c1], 0x20
        mov dl, byte ptr [ebp + eax*1 - 0x314]
        jmp L_553a63
    L_553a80:
        and byte ptr [eax + 0x86afc0], 0x0
    L_553a87:
        inc eax
        inc ecx
        inc ecx
        cmp eax, esi
        jc L_553a4d
        jmp L_553ad9
    L_553a90:
        xor eax, eax
        mov esi, 0x100
    L_553a97:
        cmp eax, 0x41
        jc L_553ab5
        cmp eax, 0x5a
        ja L_553ab5
        or byte ptr [eax + 0x86b0c1], 0x10
        mov cl, al
        add cl, 0x20
    L_553aad:
        mov byte ptr [eax + 0x86afc0], cl
        jmp L_553ad4
    L_553ab5:
        cmp eax, 0x61
        jc L_553acd
        cmp eax, 0x7a
        ja L_553acd
        or byte ptr [eax + 0x86b0c1], 0x20
        mov cl, al
        sub cl, 0x20
        jmp L_553aad
    L_553acd:
        and byte ptr [eax + 0x86afc0], 0x0
    L_553ad4:
        inc eax
        cmp eax, esi
        jc L_553a97
    L_553ad9:
        pop esi
        leave
        ret
    }
}
RE_HOOK(0x553957, crt_mbctype_case_tables_553957, "55 8b ec 81 ec 14 05 00 00");

// Einmalige Initialisierung der Multibyte-Codepage: ist 0x86b2e8 noch 0, 0x553718(-3) aufrufen (Sonderwert,
// aufgelöst in 0x5538b1) und 0x86b2e8 = 1.
// FUNCTION: STTA 0x553adc
__declspec(naked) void __cdecl crt_mbctype_init_once_553adc() {
    __asm {
        cmp dword ptr ds:[0x86b2e8], 0x0
        jnz L_553af7
        push -0x3
        call crt_setmbcp_553718
        pop ecx
        mov dword ptr ds:[0x86b2e8], 0x1
    L_553af7:
        ret
    }
}
RE_HOOK(0x553adc, crt_mbctype_init_once_553adc, "83 3d e8 b2 86 00 00");

// Ausnahmefilter des Startcodes (Filter in entry 0x54eb3a): Eintrag zum Ausnahmecode über 0x553cc3 suchen. Kein
// Eintrag oder Aktion 0: UnhandledExceptionFilter. Aktion 5: löschen, Rückgabe 1. Aktion 1: Rückgabe -1. Sonst
// Aktion aufrufen, Ausnahmezeiger solange in 0x5caa80; bei Signal 8 vorher Tabelle 0x5ade60 ab Index 0x5aded0
// leeren und Untercode 0x81 bis 0x8a nach 0x5adedc, Aufruf (8, Untercode); sonst Aktion löschen, Aufruf (Signal). -1.
// FUNCTION: STTA 0x553b82
__declspec(naked) int __cdecl crt_exception_filter_553b82(unsigned long /*code*/, void* /*pointers*/) {
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push dword ptr [ebp + 0x8]
        call dword ptr [crt_table_find_553cc3]
        test eax, eax
        pop ecx
        jz L_553cb7
        mov ebx, dword ptr [eax + 0x8]
        test ebx, ebx
        jz L_553cb7
        cmp ebx, 0x5
        jnz L_553bb3
        and dword ptr [eax + 0x8], 0x0
        push 0x1
        pop eax
        jmp L_553cc0
    L_553bb3:
        cmp ebx, 0x1
        jz L_553cb2
        mov ecx, dword ptr ds:[0x5caa80]
        mov dword ptr [ebp + 0x8], ecx
        mov ecx, dword ptr [ebp + 0xc]
        mov dword ptr ds:[0x5caa80], ecx
        mov ecx, dword ptr [eax + 0x4]
        cmp ecx, 0x8
        jnz L_553ca2
        mov ecx, dword ptr ds:[0x5aded0]
        mov edx, dword ptr ds:[0x5aded4]
        add edx, ecx
        push esi
        cmp ecx, edx
        jge L_553c02
        lea esi, dword ptr [ecx + ecx*2]
        sub edx, ecx
        lea esi, dword ptr [esi*4 + 0x5ade60]
    L_553bf9:
        and dword ptr [esi], 0x0
        add esi, 0xc
        dec edx
        jnz L_553bf9
    L_553c02:
        mov eax, dword ptr [eax]
        mov esi, dword ptr ds:[0x5adedc]
        cmp eax, 0xc000008e
        jnz L_553c1d
        mov dword ptr ds:[0x5adedc], 0x83
        jmp L_553c8d
    L_553c1d:
        cmp eax, 0xc0000090
        jnz L_553c30
        mov dword ptr ds:[0x5adedc], 0x81
        jmp L_553c8d
    L_553c30:
        cmp eax, 0xc0000091
        jnz L_553c43
        mov dword ptr ds:[0x5adedc], 0x84
        jmp L_553c8d
    L_553c43:
        cmp eax, 0xc0000093
        jnz L_553c56
        mov dword ptr ds:[0x5adedc], 0x85
        jmp L_553c8d
    L_553c56:
        cmp eax, 0xc000008d
        jnz L_553c69
        mov dword ptr ds:[0x5adedc], 0x82
        jmp L_553c8d
    L_553c69:
        cmp eax, 0xc000008f
        jnz L_553c7c
        mov dword ptr ds:[0x5adedc], 0x86
        jmp L_553c8d
    L_553c7c:
        cmp eax, 0xc0000092
        jnz L_553c8d
        mov dword ptr ds:[0x5adedc], 0x8a
    L_553c8d:
        push dword ptr ds:[0x5adedc]
        push 0x8
        call ebx
        pop ecx
        mov dword ptr ds:[0x5adedc], esi
        pop ecx
        pop esi
        jmp L_553caa
    L_553ca2:
        and dword ptr [eax + 0x8], 0x0
        push ecx
        call ebx
        pop ecx
    L_553caa:
        mov eax, dword ptr [ebp + 0x8]
        mov dword ptr ds:[0x5caa80], eax
    L_553cb2:
        or eax, 0xffffffff
        jmp L_553cc0
    L_553cb7:
        push dword ptr [ebp + 0xc]
        call dword ptr ds:[0x55c0cc]
    L_553cc0:
        pop ebx
        pop ebp
        ret
    }
}
RE_HOOK(0x553b82, crt_exception_filter_553b82, "55 8b ec 53 ff 75 08");

// Liefert den Teil der Kommandozeile 0x86b2f4 hinter dem Programmnamen: Name in Anführungszeichen (Lead-Bytes über
// 0x557c2e mit Folgebyte) oder bis zum ersten Zeichen <= 0x20, danach Zeichen 1 bis 0x20 überspringen.
// Vorher einmalige Codepage-Initialisierung über 0x553adc.
// FUNCTION: STTA 0x553d06
__declspec(naked) char* __cdecl crt_cmdline_args_553d06() {
    __asm {
        cmp dword ptr ds:[0x86b2e8], 0x0
        jnz L_553d14
        call crt_mbctype_init_once_553adc
    L_553d14:
        push esi
        mov esi, dword ptr ds:[0x86b2f4]
        mov al, byte ptr [esi]
        cmp al, 0x22
        jnz L_553d46
    L_553d21:
        mov al, byte ptr [esi + 0x1]
        inc esi
        cmp al, 0x22
        jz L_553d3e
        test al, al
        jz L_553d3e
        movzx eax, al
        push eax
        call dword ptr [crt_is_lead_byte_557c2e]
        test eax, eax
        pop ecx
        jz L_553d21
        inc esi
        jmp L_553d21
    L_553d3e:
        cmp byte ptr [esi], 0x22
        jnz L_553d50
    L_553d43:
        inc esi
        jmp L_553d50
    L_553d46:
        cmp al, 0x20
        jbe L_553d50
    L_553d4a:
        inc esi
        cmp byte ptr [esi], 0x20
        ja L_553d4a
    L_553d50:
        mov al, byte ptr [esi]
        test al, al
        jz L_553d5a
        cmp al, 0x20
        jbe L_553d43
    L_553d5a:
        mov eax, esi
        pop esi
        ret
    }
}
RE_HOOK(0x553d06, crt_cmdline_args_553d06, "83 3d e8 b2 86 00 00");

// Baut aus dem Umgebungsblock 0x5ca9a0 (nullgetrennte Einträge) das Zeigerfeld 0x5ca9d4: Einträge ohne führendes
// '=' zählen, Feld und Kopien mit malloc der Exe-CRT (Fehler: __amsg_exit(9)), Block danach freigeben,
// 0x5ca9a0 = 0, 0x86b2e4 = 1. Vorher 0x553adc.
// FUNCTION: STTA 0x553d5e
__declspec(naked) void __cdecl crt_setup_environ_553d5e() {
    __asm {
        push ebx
        xor ebx, ebx
        cmp dword ptr ds:[0x86b2e8], ebx
        push esi
        push edi
        jnz L_553d70
        call crt_mbctype_init_once_553adc
    L_553d70:
        mov esi, dword ptr ds:[0x5ca9a0]
        xor edi, edi
    L_553d78:
        mov al, byte ptr [esi]
        cmp al, bl
        jz L_553d90
        cmp al, 0x3d
        jz L_553d83
        inc edi
    L_553d83:
        push esi
        call dword ptr [crt_strlen_550920]
        pop ecx
        lea esi, dword ptr [esi + eax*1 + 0x1]
        jmp L_553d78
    L_553d90:
        lea eax, dword ptr [edi*4 + 0x4]
        push eax
        call dword ptr [crt_malloc]
        mov esi, eax
        pop ecx
        cmp esi, ebx
        mov dword ptr ds:[0x5ca9d4], esi
        jnz L_553db2
        push 0x9
        call dword ptr [crt_amsg_exit_54ec30]
        pop ecx
    L_553db2:
        mov edi, dword ptr ds:[0x5ca9a0]
        cmp byte ptr [edi], bl
        jz L_553df5
        push ebp
    L_553dbd:
        push edi
        call dword ptr [crt_strlen_550920]
        mov ebp, eax
        pop ecx
        inc ebp
        cmp byte ptr [edi], 0x3d
        jz L_553dee
        push ebp
        call dword ptr [crt_malloc]
        cmp eax, ebx
        pop ecx
        mov dword ptr [esi], eax
        jnz L_553de1
        push 0x9
        call dword ptr [crt_amsg_exit_54ec30]
        pop ecx
    L_553de1:
        push edi
        push dword ptr [esi]
        call dword ptr [crt_strcpy_555b80]
        pop ecx
        add esi, 0x4
        pop ecx
    L_553dee:
        add edi, ebp
        cmp byte ptr [edi], bl
        jnz L_553dbd
        pop ebp
    L_553df5:
        push dword ptr ds:[0x5ca9a0]
        call dword ptr [fn_54ed2b]
        pop ecx
        mov dword ptr ds:[0x5ca9a0], ebx
        mov dword ptr [esi], ebx
        pop edi
        pop esi
        mov dword ptr ds:[0x86b2e4], 0x1
        pop ebx
        ret
    }
}
RE_HOOK(0x553d5e, crt_setup_environ_553d5e, "53 33 db 39 1d e8 b2 86 00");

// Baut argv: Programmpfad über GetModuleFileNameA nach 0x5caa84 (Zeiger 0x5ca9e4), Kommandozeile 0x86b2f4 (leer:
// der Pfad) zweimal über 0x553eb0 zerlegen, erst zählen, dann in einen malloc-Block schreiben (Fehler:
// __amsg_exit(8)). argv nach 0x5ca9cc, argc nach 0x5ca9c8 (auch Rückgabe in EAX). Vorher 0x553adc.
// FUNCTION: STTA 0x553e17
__declspec(naked) int __cdecl crt_setup_argv_553e17() {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        push ecx
        push ebx
        xor ebx, ebx
        cmp dword ptr ds:[0x86b2e8], ebx
        push esi
        push edi
        jnz L_553e2e
        call crt_mbctype_init_once_553adc
    L_553e2e:
        mov esi, 0x5caa84
        push 0x104
        push esi
        push ebx
        call dword ptr ds:[0x55c170]
        mov eax, dword ptr ds:[0x86b2f4]
        mov dword ptr ds:[0x5ca9e4], esi
        mov edi, esi
        cmp byte ptr [eax], bl
        jz L_553e53
        mov edi, eax
    L_553e53:
        lea eax, dword ptr [ebp - 0x8]
        push eax
        lea eax, dword ptr [ebp - 0x4]
        push eax
        push ebx
        push ebx
        push edi
        call crt_parse_cmdline_553eb0
        mov eax, dword ptr [ebp - 0x8]
        mov ecx, dword ptr [ebp - 0x4]
        lea eax, dword ptr [eax + ecx*4]
        push eax
        call dword ptr [crt_malloc]
        mov esi, eax
        add esp, 0x18
        cmp esi, ebx
        jnz L_553e83
        push 0x8
        call dword ptr [crt_amsg_exit_54ec30]
        pop ecx
    L_553e83:
        lea eax, dword ptr [ebp - 0x8]
        push eax
        lea eax, dword ptr [ebp - 0x4]
        push eax
        mov eax, dword ptr [ebp - 0x4]
        lea eax, dword ptr [esi + eax*4]
        push eax
        push esi
        push edi
        call crt_parse_cmdline_553eb0
        mov eax, dword ptr [ebp - 0x4]
        add esp, 0x14
        dec eax
        mov dword ptr ds:[0x5ca9cc], esi
        pop edi
        pop esi
        mov dword ptr ds:[0x5ca9c8], eax
        pop ebx
        leave
        ret
    }
}
RE_HOOK(0x553e17, crt_setup_argv_553e17, "55 8b ec 51 51 53");

// Zerlegt die Kommandozeile: Programmname bis zum schließenden Anführungszeichen bzw. Leerzeichen/Tab, dann
// Argumente getrennt durch Leerzeichen/Tab; Anführungszeichen schalten den Zitiermodus ("" darin ergibt "),
// Backslashes vor einem Anführungszeichen werden halbiert, Lead-Bytes (Bit 4 in 0x86b0c1) samt Folgebyte. Mit
// argv/args = 0 nur zählen: Zeiger (Argument 4, mit abschließender Null) und Zeichen (Argument 5).
// FUNCTION: STTA 0x553eb0
__declspec(naked) void __cdecl crt_parse_cmdline_553eb0(const char* /*cmd*/, char** /*argv*/, char* /*args*/,
                                                        int* /*numargs*/, int* /*numchars*/) {
    __asm {
        push ebp
        mov ebp, esp
        mov ecx, dword ptr [ebp + 0x18]
        mov eax, dword ptr [ebp + 0x14]
        push ebx
        push esi
        and dword ptr [ecx], 0x0
        mov esi, dword ptr [ebp + 0x10]
        push edi
        mov edi, dword ptr [ebp + 0xc]
        mov dword ptr [eax], 0x1
        mov eax, dword ptr [ebp + 0x8]
        test edi, edi
        jz L_553eda
        mov dword ptr [edi], esi
        add edi, 0x4
        mov dword ptr [ebp + 0xc], edi
    L_553eda:
        cmp byte ptr [eax], 0x22
        jnz L_553f23
    L_553edf:
        mov dl, byte ptr [eax + 0x1]
        inc eax
        cmp dl, 0x22
        jz L_553f11
        test dl, dl
        jz L_553f11
        movzx edx, dl
        test byte ptr [edx + 0x86b0c1], 0x4
        jz L_553f04
        inc dword ptr [ecx]
        test esi, esi
        jz L_553f04
        mov dl, byte ptr [eax]
        mov byte ptr [esi], dl
        inc esi
        inc eax
    L_553f04:
        inc dword ptr [ecx]
        test esi, esi
        jz L_553edf
        mov dl, byte ptr [eax]
        mov byte ptr [esi], dl
        inc esi
        jmp L_553edf
    L_553f11:
        inc dword ptr [ecx]
        test esi, esi
        jz L_553f1b
        and byte ptr [esi], 0x0
        inc esi
    L_553f1b:
        cmp byte ptr [eax], 0x22
        jnz L_553f66
        inc eax
        jmp L_553f66
    L_553f23:
        inc dword ptr [ecx]
        test esi, esi
        jz L_553f2e
        mov dl, byte ptr [eax]
        mov byte ptr [esi], dl
        inc esi
    L_553f2e:
        mov dl, byte ptr [eax]
        inc eax
        movzx ebx, dl
        test byte ptr [ebx + 0x86b0c1], 0x4
        jz L_553f49
        inc dword ptr [ecx]
        test esi, esi
        jz L_553f48
        mov bl, byte ptr [eax]
        mov byte ptr [esi], bl
        inc esi
    L_553f48:
        inc eax
    L_553f49:
        cmp dl, 0x20
        jz L_553f57
        test dl, dl
        jz L_553f5b
        cmp dl, 0x9
        jnz L_553f23
    L_553f57:
        test dl, dl
        jnz L_553f5e
    L_553f5b:
        dec eax
        jmp L_553f66
    L_553f5e:
        test esi, esi
        jz L_553f66
        and byte ptr [esi - 0x1], 0x0
    L_553f66:
        and dword ptr [ebp + 0x18], 0x0
    L_553f6a:
        cmp byte ptr [eax], 0x0
        jz L_554053
    L_553f73:
        mov dl, byte ptr [eax]
        cmp dl, 0x20
        jz L_553f7f
        cmp dl, 0x9
        jnz L_553f82
    L_553f7f:
        inc eax
        jmp L_553f73
    L_553f82:
        cmp byte ptr [eax], 0x0
        jz L_554053
        test edi, edi
        jz L_553f97
        mov dword ptr [edi], esi
        add edi, 0x4
        mov dword ptr [ebp + 0xc], edi
    L_553f97:
        mov edx, dword ptr [ebp + 0x14]
        inc dword ptr [edx]
    L_553f9c:
        mov dword ptr [ebp + 0x8], 0x1
        xor ebx, ebx
    L_553fa5:
        cmp byte ptr [eax], 0x5c
        jnz L_553fae
        inc eax
        inc ebx
        jmp L_553fa5
    L_553fae:
        cmp byte ptr [eax], 0x22
        jnz L_553fdf
        test bl, 0x1
        jnz L_553fdd
        xor edi, edi
        cmp dword ptr [ebp + 0x18], edi
        jz L_553fcc
        cmp byte ptr [eax + 0x1], 0x22
        lea edx, dword ptr [eax + 0x1]
        jnz L_553fcc
        mov eax, edx
        jmp L_553fcf
    L_553fcc:
        mov dword ptr [ebp + 0x8], edi
    L_553fcf:
        mov edi, dword ptr [ebp + 0xc]
        xor edx, edx
        cmp dword ptr [ebp + 0x18], edx
        setz dl
        mov dword ptr [ebp + 0x18], edx
    L_553fdd:
        shr ebx, 0x1
    L_553fdf:
        mov edx, ebx
        dec ebx
        test edx, edx
        jz L_553ff4
        inc ebx
    L_553fe7:
        test esi, esi
        jz L_553fef
        mov byte ptr [esi], 0x5c
        inc esi
    L_553fef:
        inc dword ptr [ecx]
        dec ebx
        jnz L_553fe7
    L_553ff4:
        mov dl, byte ptr [eax]
        test dl, dl
        jz L_554044
        cmp dword ptr [ebp + 0x18], 0x0
        jnz L_55400a
        cmp dl, 0x20
        jz L_554044
        cmp dl, 0x9
        jz L_554044
    L_55400a:
        cmp dword ptr [ebp + 0x8], 0x0
        jz L_55403e
        test esi, esi
        jz L_55402d
        movzx ebx, dl
        test byte ptr [ebx + 0x86b0c1], 0x4
        jz L_554026
        mov byte ptr [esi], dl
        inc esi
        inc eax
        inc dword ptr [ecx]
    L_554026:
        mov dl, byte ptr [eax]
        mov byte ptr [esi], dl
        inc esi
        jmp L_55403c
    L_55402d:
        movzx edx, dl
        test byte ptr [edx + 0x86b0c1], 0x4
        jz L_55403c
        inc eax
        inc dword ptr [ecx]
    L_55403c:
        inc dword ptr [ecx]
    L_55403e:
        inc eax
        jmp L_553f9c
    L_554044:
        test esi, esi
        jz L_55404c
        and byte ptr [esi], 0x0
        inc esi
    L_55404c:
        inc dword ptr [ecx]
        jmp L_553f6a
    L_554053:
        test edi, edi
        jz L_55405a
        and dword ptr [edi], 0x0
    L_55405a:
        mov eax, dword ptr [ebp + 0x14]
        pop edi
        pop esi
        pop ebx
        inc dword ptr [eax]
        pop ebp
        ret
    }
}
RE_HOOK(0x553eb0, crt_parse_cmdline_553eb0, "55 8b ec 8b 4d 18");

// Schreibt die Linker-Version aus dem PE-Kopf des Hauptmoduls (Bytes +0x1a und +0x1b des NT-Kopfs) in die ersten
// zwei Bytes von *out (vorher *out = 0; ohne MZ-Kopf bleibt es 0).
// FUNCTION: STTA 0x554196
__declspec(naked) void __cdecl crt_linker_version_554196(void* /*out*/) {
    __asm {
        push esi
        mov esi, dword ptr [esp + 0x8]
        push 0x0
        and dword ptr [esi], 0x0
        call dword ptr ds:[0x55c038]
        cmp word ptr [eax], 0x5a4d
        jnz L_5541c1
        mov ecx, dword ptr [eax + 0x3c]
        test ecx, ecx
        jz L_5541c1
        add eax, ecx
        mov cl, byte ptr [eax + 0x1a]
        mov byte ptr [esi], cl
        mov al, byte ptr [eax + 0x1b]
        mov byte ptr [esi + 0x1], al
    L_5541c1:
        pop esi
        ret
    }
}
RE_HOOK(0x554196, crt_linker_version_554196, "56 8b 74 24 08 6a 00");

// Wählt den Heap-Modus: unter NT ab Version 5 (GetVersionExA) 1. Sonst Umgebungsvariable __MSVCRT_HEAP_SELECT
// (großgeschrieben): beginnt sie mit __GLOBAL_HEAP_SELECTED oder enthält sie den Programmpfad, gilt die Zahl hinter
// dem folgenden Komma (bis ';', strtol Basis 10), wenn sie 1, 2 oder 3 ist. Sonst über 0x554196: Linker-Version
// unter 6 ergibt 2, sonst 3. Rahmen 0x122c Byte über die Stapelprobe 0x54e710.
// FUNCTION: STTA 0x5541c3
__declspec(naked) int __cdecl crt_heap_select_5541c3() {
    __asm {
        push ebp
        mov ebp, esp
        mov eax, 0x122c
        call dword ptr [fn_54e710]
        lea eax, dword ptr [ebp - 0x98]
        push ebx
        push eax
        mov dword ptr [ebp - 0x98], 0x94
        call dword ptr ds:[0x55c0ac]
        test eax, eax
        jz L_554206
        cmp dword ptr [ebp - 0x88], 0x2
        jnz L_554206
        cmp dword ptr [ebp - 0x94], 0x5
        jc L_554206
        push 0x1
        pop eax
        jmp L_554308
    L_554206:
        lea eax, dword ptr [ebp - 0x122c]
        push 0x1090
        push eax
        push 0x55cbe4
        call dword ptr ds:[0x55c0b8]
        test eax, eax
        jz L_5542f5
        xor ebx, ebx
        lea ecx, dword ptr [ebp - 0x122c]
        cmp byte ptr [ebp - 0x122c], bl
        jz L_554248
    L_554235:
        mov al, byte ptr [ecx]
        cmp al, 0x61
        jl L_554243
        cmp al, 0x7a
        jg L_554243
        sub al, 0x20
        mov byte ptr [ecx], al
    L_554243:
        inc ecx
        cmp byte ptr [ecx], bl
        jnz L_554235
    L_554248:
        lea eax, dword ptr [ebp - 0x122c]
        push 0x16
        push eax
        push 0x55cbcc
        call dword ptr [strncmp_54e4b0]
        add esp, 0xc
        test eax, eax
        jnz L_55426a
        lea eax, dword ptr [ebp - 0x122c]
        jmp L_5542b3
    L_55426a:
        lea eax, dword ptr [ebp - 0x19c]
        push 0x104
        push eax
        push ebx
        call dword ptr ds:[0x55c170]
        cmp byte ptr [ebp - 0x19c], bl
        lea ecx, dword ptr [ebp - 0x19c]
        jz L_55429e
    L_55428b:
        mov al, byte ptr [ecx]
        cmp al, 0x61
        jl L_554299
        cmp al, 0x7a
        jg L_554299
        sub al, 0x20
        mov byte ptr [ecx], al
    L_554299:
        inc ecx
        cmp byte ptr [ecx], bl
        jnz L_55428b
    L_55429e:
        lea eax, dword ptr [ebp - 0x19c]
        push eax
        lea eax, dword ptr [ebp - 0x122c]
        push eax
        call dword ptr [crt_strstr_54d710]
        pop ecx
        pop ecx
    L_5542b3:
        cmp eax, ebx
        jz L_5542f5
        push 0x2c
        push eax
        call dword ptr [crt_strchr_5509b0]
        pop ecx
        cmp eax, ebx
        pop ecx
        jz L_5542f5
        inc eax
        mov ecx, eax
        cmp byte ptr [eax], bl
        jz L_5542da
    L_5542cc:
        cmp byte ptr [ecx], 0x3b
        jnz L_5542d5
        mov byte ptr [ecx], bl
        jmp L_5542d6
    L_5542d5:
        inc ecx
    L_5542d6:
        cmp byte ptr [ecx], bl
        jnz L_5542cc
    L_5542da:
        push 0xa
        push ebx
        push eax
        call dword ptr [crt_strtol_557c70]
        add esp, 0xc
        cmp eax, 0x2
        jz L_554308
        cmp eax, 0x3
        jz L_554308
        cmp eax, 0x1
        jz L_554308
    L_5542f5:
        lea eax, dword ptr [ebp - 0x4]
        push eax
        call crt_linker_version_554196
        cmp byte ptr [ebp - 0x4], 0x6
        pop ecx
        sbb eax, eax
        add eax, 0x3
    L_554308:
        pop ebx
        leave
        ret
    }
}
RE_HOOK(0x5541c3, crt_heap_select_5541c3, "55 8b ec b8 2c 12 00 00");
