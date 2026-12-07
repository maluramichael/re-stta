// SEH der D3D.dll ohne Code aus der Original-DLL (#3175): _except_handler3 0x10020f00 und der Abwickel-Handler
// 0x10020e28 (beide Code ohne Ghidra-Funktion), dazu eigene Scope-Tabellen mit Filtern und __except-Blöcken für die
// drei naked-Nachbauten mit SEH-Rahmen (0x1001ed0d, 0x1001ef5c, 0x10022d7c). Die Originaltabellen 0x10023790,
// 0x100237a8 und 0x10023960 zeigen mitten in Originalrümpfe; die Zellen der Nachbauten zeigen jetzt hierher
// (crt_d3d_5.cpp, crt_d3d_7.cpp). Die __except-Blöcke springen im Original in den Rest ihrer Funktion; jeder Block
// hier enthält diesen Rest als eigene Kopie (wie crt_w23.cpp auf der Exe-Seite), naked asm 1:1 bis auf die
// Aufrufe über Zeiger. Vorlage der Exe: crt_except_handler3_554460, crt_unwind_handler_554388 (crt_w23.cpp).
// Die Rahmen tragen als Handler weiter die Originaladressen 0x10020f00/0x10020e28 ein (Zellen), deren D3D_HOOK in die
// Kopien hier springt: Unsere D3D.dll hat eine SafeSEH-Tabelle (18 Einträge), ein naked-Handler darin fehlt und würde
// von Windows abgewiesen; Code im selbst angelegten Original-Image gehört zu keinem Modul und wird nicht geprüft.
// Filter und Blöcke der Scope-Tabellen ruft _except_handler3 selbst, die prüft Windows nicht.
#include "../hook.h"

#include <cstdint>

#pragma warning(push)
#pragma warning(disable : 4733)

void __cdecl crt_global_unwind_10020e08(void*);
void __cdecl crt_local_unwind_10020e4a(void*, int);
void __stdcall crt_nlg_notify_10020ede(int);
void __cdecl crt_chkstk_100175e0();
void __cdecl fn_1001883b();

namespace {
auto* const p_global_unwind = &crt_global_unwind_10020e08;
auto* const p_local_unwind = &crt_local_unwind_10020e4a;
auto* const p_nlg_notify = &crt_nlg_notify_10020ede;
auto* const p_chkstk = &crt_chkstk_100175e0;
auto* const p_abort = &fn_1001883b;                        // 0x1001883b (abort)
auto* const p_MultiByteToWideChar = &MultiByteToWideChar;  // IAT 0x10023070
auto* const p_WideCharToMultiByte = &WideCharToMultiByte;  // IAT 0x10023028
auto* const p_LCMapStringW = &LCMapStringW;                // IAT 0x1002313c
auto* const p_GetStringTypeW = &GetStringTypeW;            // IAT 0x10023140
}  // namespace

// SEH-Handler aller Rahmen mit Scope-Tabelle: Ausnahme: Einträge ab der aktuellen Ebene nach außen, Filter mit EBP
// des Rahmens. Positiv: global (0x10020e08) und lokal (0x10020e4a) abwickeln, 0x10020ede melden, Ebene setzen,
// __except-Block anspringen; negativ: 0 (fortsetzen); 0: nächste Ebene; keine mehr: 1. Abwickeln: lokal bis -1, 1.
// FUNCTION: D3D 0x10020f00
__declspec(naked) int __cdecl crt_except_handler3_10020f00(EXCEPTION_RECORD*, void*, CONTEXT*, void*) {
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x8
        push ebx
        push esi
        push edi
        push ebp
        cld
        mov ebx, dword ptr [ebp + 0xc]
        mov eax, dword ptr [ebp + 0x8]
        test dword ptr [eax + 0x4], 0x6
        jnz L_10020fa0
        mov dword ptr [ebp - 0x8], eax
        mov eax, dword ptr [ebp + 0x10]
        mov dword ptr [ebp - 0x4], eax
        lea eax, dword ptr [ebp - 0x8]
        mov dword ptr [ebx - 0x4], eax
        mov esi, dword ptr [ebx + 0xc]
        mov edi, dword ptr [ebx + 0x8]
    L_10020f33:
        cmp esi, -0x1
        jz L_10020f99
        lea ecx, dword ptr [esi + esi*2]
        cmp dword ptr [edi + ecx*4 + 0x4], 0x0
        jz L_10020f87
        push esi
        push ebp
        lea ebp, dword ptr [ebx + 0x10]
        call dword ptr [edi + ecx*4 + 0x4]
        pop ebp
        pop esi
        mov ebx, dword ptr [ebp + 0xc]
        or eax, eax
        jz L_10020f87
        js L_10020f92
        mov edi, dword ptr [ebx + 0x8]
        push ebx
        call dword ptr [p_global_unwind]
        add esp, 0x4
        lea ebp, dword ptr [ebx + 0x10]
        push esi
        push ebx
        call dword ptr [p_local_unwind]
        add esp, 0x8
        lea ecx, dword ptr [esi + esi*2]
        push 0x1
        mov eax, dword ptr [edi + ecx*4 + 0x8]
        call dword ptr [p_nlg_notify]
        mov eax, dword ptr [edi + ecx*4]
        mov dword ptr [ebx + 0xc], eax
        call dword ptr [edi + ecx*4 + 0x8]
    L_10020f87:
        mov edi, dword ptr [ebx + 0x8]
        lea ecx, dword ptr [esi + esi*2]
        mov esi, dword ptr [edi + ecx*4]
        jmp L_10020f33
    L_10020f92:
        mov eax, 0x0
        jmp L_10020fb5
    L_10020f99:
        mov eax, 0x1
        jmp L_10020fb5
    L_10020fa0:
        push ebp
        lea ebp, dword ptr [ebx + 0x10]
        push -0x1
        push ebx
        call dword ptr [p_local_unwind]
        add esp, 0x8
        pop ebp
        mov eax, 0x1
    L_10020fb5:
        pop ebp
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
    }
}
D3D_HOOK(0x10020f00, crt_except_handler3_10020f00, "55 8b ec 83 ec 08 53 56 57 55 fc");

// Handler des Rahmens, den das lokale Abwickeln 0x10020e4a setzt: beim Abwickeln (Flags 6) den eigenen Rahmen in
// *dispatcher eintragen und 3 (ExceptionCollidedUnwind), sonst 1.
// FUNCTION: D3D 0x10020e28
__declspec(naked) int __cdecl crt_unwind_handler_10020e28(EXCEPTION_RECORD*, void*, CONTEXT*, void**) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        test dword ptr [ecx + 0x4], 0x6
        mov eax, 0x1
        jz L_10020e49
        mov eax, dword ptr [esp + 0x8]
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [edx], eax
        mov eax, 0x3
    L_10020e49:
        ret
    }
}
D3D_HOOK(0x10020e28, crt_unwind_handler_10020e28, "8b 4c 24 04 f7 41 04 06 00 00 00");

// __except-Filter EXCEPTION_EXECUTE_HANDLER (push 1 / pop eax / ret), im Original je eine Kopie vor jedem Block
// (0x1001ee1d, 0x1001eed1, 0x1001f055, 0x10022db9).
// FUNCTION: D3D 0x1001ee1d
__declspec(naked) void __cdecl crt_seh_filter_execute_1001ee1d() {
    __asm {
        push 0x1
        pop eax
        ret
    }
}

// __except-Block 1 der LCMapString-Hülle 0x1001ed0d (Ausnahme in der ersten Stapelprobe): Puffer 0, Rückgabe 0
// über den Epilog. Enthält als eigene Kopie den Rest ab 0x1001ee30 bis 0x1001ef2c.
// FUNCTION: D3D 0x1001ee21
__declspec(naked) void __cdecl crt_lcmap_string_except1_1001ee21() {
    __asm {
        mov esp, dword ptr [ebp - 0x18]
        xor edi, edi
        mov dword ptr [ebp - 0x24], edi
        or dword ptr [ebp - 0x4], 0xffffffff
        mov ebx, dword ptr [ebp - 0x1c]
        cmp dword ptr [ebp - 0x24], edi
        jz L_1001ee9b
        push ebx
        push dword ptr [ebp - 0x24]
        push dword ptr [ebp + 0x14]
        push dword ptr [ebp + 0x10]
        push 0x1
        push dword ptr [ebp + 0x20]
        call dword ptr [p_MultiByteToWideChar]
        test eax, eax
        jz L_1001ee9b
        push edi
        push edi
        push ebx
        push dword ptr [ebp - 0x24]
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        call dword ptr [p_LCMapStringW]
        mov esi, eax
        mov dword ptr [ebp - 0x28], esi
        cmp esi, edi
        jz L_1001ee9b
        test byte ptr [ebp + 0xd], 0x4
        jz L_1001eeaf
        cmp dword ptr [ebp + 0x1c], edi
        jz L_1001ef2a
        cmp esi, dword ptr [ebp + 0x1c]
        jg L_1001ee9b
        push dword ptr [ebp + 0x1c]
        push dword ptr [ebp + 0x18]
        push ebx
        push dword ptr [ebp - 0x24]
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        call dword ptr [p_LCMapStringW]
        test eax, eax
        jnz L_1001ef2a
    L_1001ee9b:
        xor eax, eax
    L_1001ee9d:
        lea esp, dword ptr [ebp - 0x38]
        mov ecx, dword ptr [ebp - 0x10]
        mov dword ptr fs:[0x0], ecx
        pop edi
        pop esi
        pop ebx
        leave
        ret
    L_1001eeaf:
        mov dword ptr [ebp - 0x4], 0x1
        lea eax, dword ptr [esi + esi*1]
        add eax, 0x3
        and al, 0xfc
        call dword ptr [p_chkstk]
        mov dword ptr [ebp - 0x18], esp
        mov ebx, esp
        mov dword ptr [ebp - 0x20], ebx
        or dword ptr [ebp - 0x4], 0xffffffff
        jmp L_1001eee3
    L_1001eee3:
        cmp ebx, edi
        jz L_1001ee9b
        push esi
        push ebx
        push dword ptr [ebp - 0x1c]
        push dword ptr [ebp - 0x24]
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        call dword ptr [p_LCMapStringW]
        test eax, eax
        jz L_1001ee9b
        cmp dword ptr [ebp + 0x1c], edi
        push edi
        push edi
        jnz L_1001ef0a
        push edi
        push edi
        jmp L_1001ef10
    L_1001ef0a:
        push dword ptr [ebp + 0x1c]
        push dword ptr [ebp + 0x18]
    L_1001ef10:
        push esi
        push ebx
        push 0x220
        push dword ptr [ebp + 0x20]
        call dword ptr [p_WideCharToMultiByte]
        mov esi, eax
        cmp esi, edi
        jz L_1001ee9b
    L_1001ef2a:
        mov eax, esi
        jmp L_1001ee9d
    }
}

// __except-Block 2 der LCMapString-Hülle 0x1001ed0d (Ausnahme in der zweiten Stapelprobe): Zielpuffer 0, Rückgabe 0.
// Rest ab 0x1001eee3 und der Epilog 0x1001ee9b bis 0x1001eeae als eigene Kopie.
// FUNCTION: D3D 0x1001eed5
__declspec(naked) void __cdecl crt_lcmap_string_except2_1001eed5() {
    __asm {
        mov esp, dword ptr [ebp - 0x18]
        xor edi, edi
        xor ebx, ebx
        or dword ptr [ebp - 0x4], 0xffffffff
        mov esi, dword ptr [ebp - 0x28]
        cmp ebx, edi
        jz L_1001ee9b
        push esi
        push ebx
        push dword ptr [ebp - 0x1c]
        push dword ptr [ebp - 0x24]
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        call dword ptr [p_LCMapStringW]
        test eax, eax
        jz L_1001ee9b
        cmp dword ptr [ebp + 0x1c], edi
        push edi
        push edi
        jnz L_1001ef0a
        push edi
        push edi
        jmp L_1001ef10
    L_1001ef0a:
        push dword ptr [ebp + 0x1c]
        push dword ptr [ebp + 0x18]
    L_1001ef10:
        push esi
        push ebx
        push 0x220
        push dword ptr [ebp + 0x20]
        call dword ptr [p_WideCharToMultiByte]
        mov esi, eax
        cmp esi, edi
        jz L_1001ee9b
        mov eax, esi
        jmp L_1001ee9d
    L_1001ee9b:
        xor eax, eax
    L_1001ee9d:
        lea esp, dword ptr [ebp - 0x38]
        mov ecx, dword ptr [ebp - 0x10]
        mov dword ptr fs:[0x0], ecx
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}

// __except-Block der GetStringType-Hülle 0x1001ef5c (Ausnahme in der Stapelprobe): Puffer 0, Rückgabe 0 über den
// Epilog der Elternfunktion (SEH-Rahmen aus [EBP-0x10] zurück).
// FUNCTION: D3D 0x1001f059
__declspec(naked) void __cdecl crt_getstringtype_except_1001f059() {
    __asm {
        mov esp, dword ptr [ebp - 0x18]
        xor ebx, ebx
        xor esi, esi
        or dword ptr [ebp - 0x4], 0xffffffff
        cmp esi, ebx
        jz L_1001f091
        push dword ptr [ebp - 0x20]
        push esi
        push dword ptr [ebp + 0x10]
        push dword ptr [ebp + 0xc]
        push 0x1
        push dword ptr [ebp + 0x18]
        call dword ptr [p_MultiByteToWideChar]
        cmp eax, ebx
        jz L_1001f091
        push dword ptr [ebp + 0x14]
        push eax
        push esi
        push dword ptr [ebp + 0x8]
        call dword ptr [p_GetStringTypeW]
        jmp L_1001f093
    L_1001f091:
        xor eax, eax
    L_1001f093:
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

// Abschlussblock von 0x10022d7c (Ebene 0, __finally): jmp abort.
// FUNCTION: D3D 0x10022dcd
__declspec(naked) void __cdecl crt_terminate_finally_10022dcd() {
    __asm {
        jmp dword ptr [p_abort]
    }
}

// __except-Block von 0x10022d7c (Ebene 1, Ausnahme im terminate-Rückruf): ESP aus dem Rahmen, Ebene 0, dann -1 und
// der Abschlussblock (abort), wie ab 0x10022dbd.
// FUNCTION: D3D 0x10022dbd
__declspec(naked) void __cdecl crt_terminate_except_10022dbd() {
    __asm {
        mov esp, dword ptr [ebp - 0x18]
        and dword ptr [ebp - 0x4], 0x0
        or dword ptr [ebp - 0x4], 0xffffffff
        call crt_terminate_finally_10022dcd
    }
}

// Scope-Tabellen {Ebene außen, Filter (0 = __finally), Block}, Gegenstücke zu 0x10023790, 0x100237a8, 0x10023960.
struct ScopeEntry {
    int32_t enclosing;
    void(__cdecl* filter)();
    void(__cdecl* handler)();
};
extern const ScopeEntry g_scope_1001ed0d[2] = {
    {-1, crt_seh_filter_execute_1001ee1d, crt_lcmap_string_except1_1001ee21},
    {-1, crt_seh_filter_execute_1001ee1d, crt_lcmap_string_except2_1001eed5},
};
extern const ScopeEntry g_scope_1001ef5c[1] = {
    {-1, crt_seh_filter_execute_1001ee1d, crt_getstringtype_except_1001f059},
};
extern const ScopeEntry g_scope_10022d7c[2] = {
    {-1, nullptr, crt_terminate_finally_10022dcd},
    {0, crt_seh_filter_execute_1001ee1d, crt_terminate_except_10022dbd},
};

#pragma warning(pop)
