// Nachbauten aus dem Adressbereich 0x440000 bis 0x44ffff (Welle 16, Paket w16_2), Beleg ghidra/dump.py <adresse>.
// Ausrichtung und Treffer-Effekte, x87-lastig, darum als naked asm nach der Disassembly.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
}  // namespace

// Ausrichtung aus Zielpunkt (0x541a60) und Blickrichtung: Quaternion nach [p+0x1c]+0x24, Position aus [p+0x2c]+0x20;
// ohne Ziel 0x4340e0 (x87 bitgleich).
// FUNCTION: STTA 0x44ec70
__declspec(naked) int __cdecl orient_quat_update_44ec70(void* p) {
    __asm {
        sub esp, 0xcc
        push esi
        mov esi, dword ptr [esp + 0xd4]
        push 0x1
        mov dword ptr [esp + 0x58], 0x0
        mov eax, dword ptr [esi + 0x2c]
        mov dword ptr [esp + 0x5c], 0x0
        push eax
        mov dword ptr [esp + 0x64], 0x3f800000
        mov eax, 0x497250  // FUN_00497250
        call eax
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, [esp + 0x94]
        lea edx, [esp + 0x98]
        push ecx
        push edx
        push 0x563c90  // DAT_00563c90
        push eax
        mov eax, 0x541a60  // FUN_00541a60
        call eax
        add esp, 0x18
        test eax, eax
        jnz L_44ecd7
        push esi
        mov eax, 0x4340e0  // FUN_004340e0
        call eax
        add esp, 0x4
        pop esi
        add esp, 0xcc
        ret
    L_44ecd7:
        mov ecx, dword ptr [esp + 0xc0]
        mov edx, dword ptr [esp + 0xc4]
        mov eax, dword ptr [esp + 0xc8]
        mov dword ptr [esp + 0x28], ecx
        lea ecx, [esp + 0x28]
        push edi
        push ecx
        mov dword ptr [esp + 0x34], edx
        mov dword ptr [esp + 0x38], eax
        mov eax, 0x4f0080  // global_5b7f14_get
        call eax
        push eax
        mov eax, 0x544540  // FUN_00544540
        call eax
        mov eax, dword ptr [esi + 0x1c]
        lea edx, [esp + 0x1c]
        fld dword ptr [esp + 0x34]
        fsub dword ptr [eax + 0x18]
        push edx
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x3c]
        fsub dword ptr [eax + 0x1c]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x40]
        fsub dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x28]
        mov eax, 0x53ca50  // vec3_normalize_53ca50
        call eax
        mov ecx, dword ptr [esi + 0x2c]
        push 0x0
        fstp st(0)
        mov eax, dword ptr [ecx + 0xc4]
        push 0x0
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [eax + 0x74]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [eax + 0x70]
        push 0x1a
        fsubp st(1), st
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [eax + 0x6c]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [eax + 0x74]
        fsubp st(1), st
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [eax + 0x70]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [eax + 0x6c]
        mov eax, dword ptr [ecx + 0xc8]
        push eax
        fsubp st(1), st
        fstp dword ptr [esp + 0x5c]
        mov eax, 0x5381c0  // input_dispatch
        call eax
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x24], ecx
        mov ecx, dword ptr [esi + 0x2c]
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x28], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [ecx + 0xc4]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [eax + 0x5c]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [eax + 0x58]
        faddp st(1), st
        fld dword ptr [esp + 0x24]
        fmul dword ptr [eax + 0x54]
        faddp st(1), st
        fld st(0)
        fmul dword ptr [eax + 0x54]
        fstp dword ptr [esp + 0x80]
        fld st(0)
        fmul dword ptr [eax + 0x58]
        fstp dword ptr [esp + 0x84]
        lea edx, [esp + 0x24]
        fmul dword ptr [eax + 0x5c]
        fld dword ptr [esp + 0x24]
        fsub dword ptr [esp + 0x80]
        push edx
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x2c]
        fsub dword ptr [esp + 0x88]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x30]
        fsub st, st(1)
        fstp dword ptr [esp + 0x30]
        fstp st(0)
        mov eax, 0x53ca50  // vec3_normalize_53ca50
        call eax
        fstp st(0)
        fld dword ptr [esp + 0x28]
        fadd dword ptr [esp + 0x58]
        lea eax, [esp + 0x40]
        push eax
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0x60]
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [esp + 0x64]
        fstp dword ptr [esp + 0x4c]
        mov eax, 0x53ca50  // vec3_normalize_53ca50
        call eax
        fstp st(0)
        fld dword ptr [esp + 0x44]
        fadd dword ptr [esi + 0x20]
        lea edi, [esi + 0x20]
        push edi
        fstp dword ptr [edi]
        fld dword ptr [esp + 0x4c]
        fadd dword ptr [esi + 0x24]
        fstp dword ptr [esi + 0x24]
        fld dword ptr [esp + 0x50]
        fadd dword ptr [esi + 0x28]
        fstp dword ptr [esi + 0x28]
        mov eax, 0x53ca50  // vec3_normalize_53ca50
        call eax
        fstp st(0)
        fld dword ptr [esi + 0x28]
        fcomp dword ptr ds:[0x55c31c]  // DAT_0055c31c
        add esp, 0x28
        fnstsw ax
        test ah, 0x41
        jnz L_44ee97
        lea ecx, [esp + 0x48]
        lea edx, [esp + 0x58]
        push ecx
        push edi
        push edx
        mov eax, 0x53c310  // quat_from_vectors_53c310
        call eax
        add esp, 0xc
        jmp L_44eeb7
    L_44ee97:
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x54], 0x3f800000
    L_44eeb7:
        mov eax, dword ptr [esi + 0x2c]
        mov eax, dword ptr [eax + 0xc4]
        mov ecx, dword ptr [eax + 0x58]
        fld dword ptr [eax + 0x54]
        push ecx
        push ecx
        fchs
        fstp dword ptr [esp]
        mov eax, 0x53c590  // fpu_atan2
        call eax
        fadd dword ptr ds:[0x55c338]  // g_float_55c338
        mov dword ptr [esp + 0x78], 0x0
        mov dword ptr [esp + 0x7c], 0x0
        fmul dword ptr ds:[0x55c308]  // x7_const_55c308
        fstp dword ptr [esp + 0x4c]
        mov edi, dword ptr [esp + 0x4c]
        push edi
        mov eax, 0x53c9e0  // fpu_sin
        call eax
        fstp dword ptr [esp + 0x84]
        push edi
        mov eax, 0x53c9d0  // fpu_cos
        call eax
        fstp dword ptr [esp + 0x8c]
        lea edx, [esp + 0x90]
        lea eax, [esp + 0x80]
        push edx
        lea ecx, [esp + 0x5c]
        push eax
        push ecx
        mov eax, 0x53cef0  // quat_mul_53cef0
        call eax
        mov edx, dword ptr [esi + 0x1c]
        mov eax, dword ptr [esp + 0x9c]
        add edx, 0x24
        add esp, 0x1c
        mov dword ptr [edx], eax
        mov ecx, dword ptr [esp + 0x84]
        pop edi
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [esp + 0x84]
        mov dword ptr [edx + 0x8], eax
        mov ecx, dword ptr [esp + 0x88]
        mov dword ptr [edx + 0xc], ecx
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [esi + 0x1c]
        add edx, 0x20
        add eax, 0x18
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esi + 0x1c]
        pop esi
        mov dword ptr [eax + 0x34], 0x3f800000
        add esp, 0xcc
        ret
    }
}
RE_HOOK(0x44ec70, orient_quat_update_44ec70, "81 ec cc 00 00 00");

// Treffer über 0x44f570/0x541430, Effekt 0x123 und Objekt 0x35 mit Zufallsdauer, dann Splitter 0x1c13 mit
// Zufallsdrehung (x87 bitgleich).
// FUNCTION: STTA 0x44f270
__declspec(naked) int __cdecl fn_44f270(void* p, int a) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        sub esp, 0xfc
        push ebx
        push esi
        mov esi, dword ptr [esp + 0x108]
        push eax
        push esi
        mov eax, 0x44f570  // FUN_0044f570
        call eax
        add esp, 0x8
        test eax, eax
        jz L_44f558
        lea ecx, [esp + 0x70]
        lea edx, [esp + 0xc4]
        push ecx
        push edx
        push -0x1
        push 0x0
        push eax
        mov eax, dword ptr [esi + 0x1c]
        push eax
        mov eax, 0x541430  // FUN_00541430
        call eax
        add esp, 0x18
        test eax, eax
        jz L_44f558
        mov ecx, dword ptr [esi + 0x2c]
        push 0x0
        mov edx, dword ptr [ecx + 0x14]
        push edx
        push 0x123
        mov eax, 0x4f0020  // global_5b7ec4_get
        call eax
        push eax
        mov eax, 0x5381c0  // input_dispatch
        call eax
        add esp, 0x10
        test eax, eax
        jz L_44f558
        mov ecx, dword ptr [esp + 0xf4]
        mov edx, dword ptr [esp + 0xf8]
        mov dword ptr [esp + 0x7c], ecx
        mov ecx, dword ptr [esp + 0xfc]
        mov dword ptr [esp + 0x80], edx
        mov edx, dword ptr [esi + 0x2c]
        mov dword ptr [esp + 0x84], ecx
        mov dword ptr [esp + 0x98], 0x0
        mov ecx, dword ptr [edx + 0x14]
        add eax, 0xc
        mov dword ptr [esp + 0x78], ecx
        mov dword ptr [esp + 0x9c], 0x1
        mov dword ptr [esp + 0x94], eax
        mov dword ptr [esp + 0x74], 0x35
        mov eax, 0x54e0bf  // FUN_0054e0bf
        call eax
        cdq
        mov ecx, 0x3c
        push 0x0
        idiv ecx
        mov dword ptr [esp + 0xb4], 0x0
        add edx, 0x14
        mov dword ptr [esp + 0xb0], edx
        lea edx, [esp + 0x78]
        push edx
        mov eax, 0x49ade0  // dispatch_113_49ade0
        call eax
        mov ebx, eax
        add esp, 0x8
        test ebx, ebx
        jz L_44f558
        mov eax, dword ptr [esp + 0xc4]
        mov ecx, dword ptr [esp + 0xc8]
        mov edx, dword ptr [esp + 0xcc]
        push edi
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x18], ecx
        mov dword ptr [esp + 0x1c], edx
        mov eax, 0x54e0bf  // FUN_0054e0bf
        call eax
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c4ac]  // DAT_0055c4ac
        fadd st(0), st
        fsub dword ptr ds:[0x55c30c]  // g_volume_max
        fmul dword ptr ds:[0x55c5b0]  // DAT_0055c5b0
        fstp dword ptr [esp + 0xc]
        mov eax, 0x54e0bf  // FUN_0054e0bf
        call eax
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c4ac]  // DAT_0055c4ac
        fadd st(0), st
        fsub dword ptr ds:[0x55c30c]  // g_volume_max
        fmul dword ptr ds:[0x55c5b0]  // DAT_0055c5b0
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0xc]
        fmul dword ptr ds:[0x55c308]  // x7_const_55c308
        fstp dword ptr [esp + 0xc]
        mov edi, dword ptr [esp + 0xc]
        push edi
        mov eax, 0x53c9e0  // fpu_sin
        call eax
        fstp dword ptr [esp + 0x34]
        push edi
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov eax, 0x53c9d0  // fpu_cos
        call eax
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c308]  // x7_const_55c308
        mov dword ptr [esp + 0x28], 0x0
        fstp dword ptr [esp + 0x14]
        mov edi, dword ptr [esp + 0x14]
        push edi
        mov eax, 0x53c9e0  // fpu_sin
        call eax
        fstp dword ptr [esp + 0x30]
        push edi
        mov dword ptr [esp + 0x38], 0x0
        mov eax, 0x53c9d0  // fpu_cos
        call eax
        fstp dword ptr [esp + 0x3c]
        lea eax, [esp + 0xc8]
        lea ecx, [esp + 0x30]
        push eax
        lea edx, [esp + 0x44]
        push ecx
        push edx
        mov eax, 0x53cef0  // quat_mul_53cef0
        call eax
        lea eax, [esp + 0x30]
        lea ecx, [esp + 0x30]
        push eax
        lea edx, [esp + 0xd8]
        push ecx
        push edx
        mov eax, 0x53d050  // quat_rotate_vec3_53d050
        call eax
        mov eax, 0x54e0bf  // FUN_0054e0bf
        call eax
        mov dword ptr [esp + 0x34], eax
        fild dword ptr [esp + 0x34]
        fmul dword ptr ds:[0x55c4ac]  // DAT_0055c4ac
        fmul dword ptr ds:[0x55c5ac]  // DAT_0055c5ac
        fadd dword ptr ds:[0x55c5a8]  // DAT_0055c5a8
        fld st(0)
        fmul dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x3c]
        fld st(0)
        fmul dword ptr [esp + 0x40]
        fstp dword ptr [esp + 0x40]
        lea eax, [esp + 0x3c]
        push 0x0
        fmul dword ptr [esp + 0x48]
        push eax
        push 0x1c13
        fstp dword ptr [esp + 0x50]
        mov ecx, dword ptr [ebx + 0xcc]
        push ecx
        mov eax, 0x5381c0  // input_dispatch
        call eax
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0x38
        mov dword ptr [esp + 0x64], eax
        add eax, 0x20
        mov dword ptr [esp + 0x68], 0x40e00000
        mov dword ptr [esp + 0x6c], 0x41a00000
        mov dword ptr [esp + 0x70], 0x3f800000
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x54], 0xbf800000
        mov edx, dword ptr [eax]
        mov esi, 0xa
        mov dword ptr [esp + 0x40], edx
        pop edi
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x40], ecx
        mov edx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x44], edx
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x3f800000
    L_44f53b:
        lea eax, [esp + 0x3c]
        push 0x0
        push eax
        push 0x1c13
        mov eax, 0x49ab20  // field260_of_dispatch_122_49ab20
        call eax
        push eax
        mov eax, 0x5381c0  // input_dispatch
        call eax
        add esp, 0x10
        dec esi
        jnz L_44f53b
    L_44f558:
        pop esi
        pop ebx
        add esp, 0xfc
        ret
    }
}
RE_HOOK(0x44f270, fn_44f270, "8b 44 24 08 81 ec fc 00 00 00");
