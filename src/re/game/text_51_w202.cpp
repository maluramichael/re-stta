// Nachbauten aus dem Adressbereich 0x510000 bis 0x51ffff (Welle 20, Paket 7, große Funktionen), Beleg ghidra/dump.py
// <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

auto* const stack_top_53c8f0 = re::orig<void* __cdecl(void*)>(0x53c8f0);
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const spw_find_named_child_then_541430_541a60 = re::orig<int __cdecl(int, const char*, void*, int*)>(0x541a60);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const light_entry_add_53ed30 = re::orig<void* __cdecl(int, const uint32_t*, float, uint32_t, int, int)>(0x53ed30);
auto* const field8c_set_53f0b0 = re::orig<void* __cdecl(void*, float, int)>(0x53f0b0);
auto* const copy3_to_28_53f260 = re::orig<void* __cdecl(void*, const int*)>(0x53f260);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);  // Länge in ST0
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const field70_set_reciprocal_53f2c0 = re::orig<void __cdecl(void*, float)>(0x53f2c0);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
}  // namespace

// Triebwerksflammen eines Objekts zeichnen (Zeichenfunktion über Zeiger, kein direkter Aufrufer): Animationszähler
// obj+0x54/+0x50 (0 bis 5), Matrix vom Stapel 0x5d0760/0x5cee40. mode 0: Knoten thrustbrake2 und Folgeeintrag (Tabelle
// 0x58a7ec), Zeit obj+0x74, Licht obj+0x6c über 0x53ed30/0x53f0b0, Leuchtwert über fpu_cos; mode 1: Knotenpaare
// ThrustMain1/ThrustMain02 ... (0x58a7f4/0x58a800), Zeit obj+0x78. Je Knoten Vierecke aus 4 Ecken (Zufallsbreite über
// crt_rand) über vec3_transform und Gerätemethode +0xf0. Rückgabe: EAX wie im Original. x87/Ablauf als naked asm 1:1
// (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call über Zeiger).
// FUNCTION: STTA 0x5195e0
__declspec(naked) int __cdecl thrust_flames_draw_5195e0(void* /*scene*/, void* /*obj*/, int /*mode*/) {
    __asm {
        sub esp, 0x140
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x154]
        push edi
        mov edx, dword ptr [esi + 0x54]
        inc edx
        mov eax, edx
        mov dword ptr [esi + 0x54], edx
        cmp eax, 0x2
        jnz L_51960d
        mov eax, dword ptr [esi + 0x50]
        inc eax
        xor ebp, ebp
        mov dword ptr [esi + 0x50], eax
        mov dword ptr [esi + 0x54], ebp
        jmp L_51960f
    L_51960d:
        xor ebp, ebp
    L_51960f:
        cmp dword ptr [esi + 0x50], 0x6
        jnz L_519618
        mov dword ptr [esi + 0x50], ebp
    L_519618:
        mov eax, dword ptr [esp + 0x154]
        push 0x5d0760
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [ecx + 0x10]
        mov eax, dword ptr [edx + 0x50]
        mov dword ptr [esp + 0xd8], eax
        mov eax, dword ptr [eax + 0x74]
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x108], 0x0
        mov dword ptr [esp + 0xe0], ecx
        mov dword ptr [esp + 0x10c], 0x0
        mov dword ptr [esp + 0x110], 0xbf800000
        call dword ptr [stack_top_53c8f0]
        push 0x5cee40
        mov edi, eax
        call dword ptr [stack_top_53c8f0]
        mov dword ptr [esp + 0xe0], eax
        lea edx, dword ptr [esp + 0x3c]
        lea eax, dword ptr [esp + 0x10c]
        push edx
        push eax
        push edi
        call dword ptr [matrix_transform_vec3_53c7d0]
        mov eax, dword ptr [esp + 0x170]
        add esp, 0x14
        cmp eax, ebp
        jnz L_519e9d
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [esi + 0x74]
        fcom dword ptr ds:[0x55c324]
        fst dword ptr [esi + 0x74]
        fnstsw ax
        test ah, 0x1
        jz L_5196ca
        fstp st
        mov dword ptr [esi + 0x74], 0x3e19999a
        mov dword ptr [esp + 0x44], 0x1
        jmp L_5196e3
    L_5196ca:
        fcomp dword ptr ds:[0x55c628]
        mov dword ptr [esp + 0x44], 0x1
        fnstsw ax
        test ah, 0x1
        jnz L_5196e3
        mov dword ptr [esp + 0x44], ebp
    L_5196e3:
        lea edi, dword ptr [esi + 0x6c]
        lea ebx, dword ptr [esi + 0x38]
        mov dword ptr [esp + 0xe0], 0x58a7ec
        mov dword ptr [esp + 0x48], edi
    L_5196f8:
        mov eax, dword ptr [esp + 0xe0]
        lea ecx, dword ptr [esp + 0xec]
        lea edx, dword ptr [esp + 0x110]
        push ecx
        mov ecx, dword ptr [eax]
        push edx
        mov edx, dword ptr [esi + 0x14]
        push ecx
        push edx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_51973f
        mov eax, dword ptr [esp + 0x140]
        mov ecx, dword ptr [esp + 0x144]
        mov edx, dword ptr [esp + 0x148]
        mov dword ptr [ebx], eax
        mov dword ptr [esi + 0x3c], ecx
        mov dword ptr [esi + 0x40], edx
    L_51973f:
        fld dword ptr [esp + 0x148]
        fsub dword ptr ds:[0x55c3b0]
        mov eax, dword ptr [esp + 0x140]
        mov ecx, dword ptr [esp + 0x144]
        mov dword ptr [esi + 0x44], eax
        mov dword ptr [esi + 0x48], ecx
        fstp dword ptr [esi + 0x4c]
        cmp dword ptr [edi], ebp
        jnz L_51979c
        push ebp
        push 0x1
        push 0xff88ccff
        push 0x41200000
        push ebx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [light_entry_add_53ed30]
        add esp, 0x18
        cmp eax, ebp
        mov dword ptr [edi], eax
        jz L_51979c
        push 0x497050
        push 0x41200000
        push eax
        call dword ptr [field8c_set_53f0b0]
        add esp, 0xc
    L_51979c:
        mov eax, dword ptr [edi]
        cmp eax, ebp
        jz L_519850
        push ebx
        push eax
        call dword ptr [copy3_to_28_53f260]
        fld dword ptr [esi + 0x44]
        fsub dword ptr [ebx]
        lea edx, dword ptr [esp + 0x100]
        push edx
        fstp dword ptr [esp + 0x104]
        fld dword ptr [esi + 0x48]
        fsub dword ptr [esi + 0x3c]
        fstp dword ptr [esp + 0x108]
        fld dword ptr [esi + 0x4c]
        fsub dword ptr [esi + 0x40]
        fstp dword ptr [esp + 0x10c]
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0xc
        fnstsw ax
        test ah, 0x41
        jnz L_519812
        mov eax, dword ptr [edi]
        mov ecx, dword ptr [esp + 0xf8]
        add eax, 0x1c
        mov dword ptr [eax], ecx
        mov edx, dword ptr [esp + 0xfc]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [esp + 0x100]
        mov dword ptr [eax + 0x8], ecx
    L_519812:
        fld dword ptr ds:[0x5bb19c]
        fadd dword ptr ds:[0x55c31c]
        fstp dword ptr ds:[0x5bb19c]
        mov edx, dword ptr ds:[0x5bb19c]
        push edx
        call dword ptr [fpu_cos]
        fadd dword ptr ds:[0x55c354]
        mov eax, dword ptr [edi]
        fmul dword ptr ds:[0x55c344]
        fadd dword ptr ds:[0x55c3ec]
        fstp dword ptr [esp]
        push eax
        call dword ptr [field70_set_reciprocal_53f2c0]
        add esp, 0x8
    L_519850:
        fld dword ptr [esi + 0x44]
        fsub dword ptr [ebx]
        lea ecx, dword ptr [esp + 0x1c]
        push ecx
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esi + 0x48]
        fsub dword ptr [esi + 0x3c]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esi + 0x4c]
        fsub dword ptr [esi + 0x40]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x1c]
        fsubp st(1), st
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x14]
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x18]
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jnz L_519b5c
        mov edx, ebx
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x60], eax
        mov eax, ebx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x64], ecx
        mov ecx, dword ptr [eax]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x7c], ecx
        mov dword ptr [esp + 0x68], edx
        mov edx, dword ptr [eax + 0x4]
        lea ecx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x80], edx
        mov eax, dword ptr [eax + 0x8]
        push ecx
        mov dword ptr [esp + 0x88], eax
        call dword ptr [vec3_normalize_53ca50]
        add esp, 0x4
        fstp st
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_51991f
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_51991f:
        mov dword ptr [esp + 0x40], eax
        fild dword ptr [esp + 0x40]
        fsubr dword ptr ds:[0x55c3b0]
        fmul dword ptr [esi + 0x60]
        fld dword ptr [esp + 0x10]
        fmul st, st(1)
        fstp dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x14]
        fmul st, st(1)
        fstp dword ptr [esp + 0x50]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x64]
        fadd dword ptr [esp + 0x50]
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0x68]
        fadd st, st(1)
        fstp dword ptr [esp + 0xa0]
        fld dword ptr [esp + 0x7c]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0x80]
        fadd dword ptr [esp + 0x50]
        fstp dword ptr [esp + 0xb8]
        fadd dword ptr [esp + 0x84]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x64]
        fadd dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x68]
        fadd dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x68]
        fld dword ptr [esp + 0x7c]
        fsub dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x84]
        fsub dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x84]
        fld dword ptr [esp + 0x98]
        fsub dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x9c]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0xa0]
        fsub dword ptr [esp + 0x24]
        mov eax, dword ptr [esi + 0x50]
        mov dword ptr [esp + 0xf4], ebp
        mov edx, eax
        mov dword ptr [esp + 0xe8], ebp
        fstp dword ptr [esp + 0xa0]
        fld dword ptr [esp + 0xb4]
        fadd dword ptr [esp + 0x1c]
        and edx, 0x1
        lea edi, dword ptr [esp + 0x60]
        mov dword ptr [esp + 0xf0], edx
        mov ebp, 0x4
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0xb8]
        fadd dword ptr [esp + 0x20]
        shr eax, 0x1
        mov dword ptr [esp + 0xe4], eax
        fstp dword ptr [esp + 0xb8]
        fadd dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0xbc]
        fild qword ptr [esp + 0xf0]
        fmul dword ptr ds:[0x55c458]
        fmul dword ptr ds:[0x55c454]
        fst dword ptr [esp + 0x88]
        fst dword ptr [esp + 0x6c]
        fadd dword ptr ds:[0x55c450]
        fst dword ptr [esp + 0xc0]
        fstp dword ptr [esp + 0xa4]
        fild qword ptr [esp + 0xe4]
        fmul dword ptr ds:[0x55c44c]
        fmul dword ptr ds:[0x55c454]
        fst dword ptr [esp + 0xc4]
        fst dword ptr [esp + 0x70]
        fadd dword ptr ds:[0x55c448]
        fst dword ptr [esp + 0xa8]
        fstp dword ptr [esp + 0x8c]
    L_519b11:
        mov ecx, dword ptr [esp + 0xd8]
        lea eax, dword ptr [esp + 0xc8]
        push eax
        push edi
        push ecx
        call dword ptr [vec3_transform]
        mov eax, dword ptr [esp + 0xd4]
        mov ecx, dword ptr [esp + 0xd8]
        mov edx, edi
        add esp, 0xc
        add edi, 0x1c
        dec ebp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0xd0]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
        mov dword ptr [edi - 0x20], 0xffffffff
        jnz L_519b11
        mov edi, dword ptr [esp + 0x48]
        xor ebp, ebp
    L_519b5c:
        mov edx, dword ptr [esi + 0x34]
        lea ecx, dword ptr [esp + 0x34]
        push -0x1
        push ecx
        mov ecx, dword ptr [esp + 0xdc]
        push edx
        mov edx, dword ptr [esp + 0xe8]
        push 0x1
        lea eax, dword ptr [esp + 0x68]
        push 0x4
        push eax
        push ecx
        call dword ptr [edx + 0xf0]
        mov eax, dword ptr [esp + 0x60]
        add esp, 0x1c
        cmp eax, 0x1
        jnz L_519e6f
        fld dword ptr [esi + 0x40]
        fadd dword ptr ds:[0x55c30c]
        mov eax, dword ptr [esp + 0x140]
        mov ecx, dword ptr [esp + 0x144]
        mov dword ptr [esi + 0x44], eax
        mov eax, ebx
        mov edx, dword ptr [esp + 0x148]
        mov dword ptr [esi + 0x48], ecx
        fst dword ptr [esi + 0x40]
        fld dword ptr [esp + 0x140]
        fsub dword ptr [ebx]
        mov ecx, dword ptr [eax]
        mov dword ptr [esi + 0x4c], edx
        mov dword ptr [esp + 0x60], ecx
        mov ecx, ebx
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x144]
        fsub dword ptr [esi + 0x3c]
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x64], edx
        mov edx, dword ptr [ecx]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x148]
        fsub st, st(1)
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x7c], edx
        mov dword ptr [esp + 0x68], eax
        mov eax, dword ptr [ecx + 0x4]
        fstp dword ptr [esp + 0x18]
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x80], eax
        fstp st
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x84], ecx
        fsubp st(1), st
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x10]
        fsubp st(1), st
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x14]
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c354]
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c354]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c354]
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x60]
        fadd st, st(1)
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x64]
        fadd dword ptr [esp + 0x50]
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0x68]
        fadd dword ptr [esp + 0x54]
        fstp dword ptr [esp + 0xa0]
        fadd dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fadd dword ptr [esp + 0x50]
        mov dword ptr [esp + 0x88], 0x0
        mov dword ptr [esp + 0x6c], 0x0
        mov dword ptr [esp + 0xc0], 0x3f000000
        mov dword ptr [esp + 0xa4], 0x3f000000
        fstp dword ptr [esp + 0xb8]
        fld dword ptr [esp + 0x84]
        fadd dword ptr [esp + 0x54]
        mov dword ptr [esp + 0xc4], 0x0
        mov dword ptr [esp + 0x70], 0x0
        mov dword ptr [esp + 0xa8], 0x3f000000
        mov dword ptr [esp + 0x8c], 0x3f000000
        fstp dword ptr [esp + 0xbc]
        fld dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x30]
        lea edi, dword ptr [esp + 0x60]
        mov ebp, 0x4
        fld st
        fadd dword ptr [esp + 0x60]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [esp + 0x64]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0x68]
        fstp dword ptr [esp + 0x68]
        fld dword ptr [esp + 0x7c]
        fsub st, st(1)
        fstp dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fsub dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x84]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x84]
        fld dword ptr [esp + 0x98]
        fsub st, st(1)
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x9c]
        fsub dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0xa0]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0xa0]
        fadd st, st(1)
        fstp dword ptr [esp + 0xb4]
        fstp st
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [esp + 0xb8]
        fstp dword ptr [esp + 0xb8]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0xbc]
        fstp dword ptr [esp + 0xbc]
    L_519df8:
        mov eax, dword ptr [esp + 0xd8]
        lea edx, dword ptr [esp + 0xc8]
        push edx
        push edi
        push eax
        call dword ptr [vec3_transform]
        mov edx, dword ptr [esp + 0xd4]
        mov eax, dword ptr [esp + 0xd8]
        mov ecx, edi
        add esp, 0xc
        add edi, 0x1c
        dec ebp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0xd0]
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], edx
        mov dword ptr [edi - 0x20], 0xffffffff
        jnz L_519df8
        mov ecx, dword ptr [esi + 0x58]
        lea eax, dword ptr [esp + 0x34]
        push -0x1
        push eax
        mov eax, dword ptr [esp + 0xdc]
        push ecx
        mov ecx, dword ptr [esp + 0xe8]
        push 0x1
        lea edx, dword ptr [esp + 0x68]
        push 0x4
        push edx
        push eax
        call dword ptr [ecx + 0xf0]
        mov edi, dword ptr [esp + 0x64]
        add esp, 0x1c
        xor ebp, ebp
    L_519e6f:
        mov eax, dword ptr [esp + 0xe0]
        add edi, 0x4
        add eax, 0x4
        mov dword ptr [esp + 0x48], edi
        cmp eax, 0x58a7f4
        mov dword ptr [esp + 0xe0], eax
        jc L_5196f8
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x140
        ret
    L_519e9d:
        mov edi, 0x1
        cmp eax, edi
        jnz L_51a5bf
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [esi + 0x78]
        fcom dword ptr ds:[0x55c324]
        fst dword ptr [esi + 0x78]
        fnstsw ax
        test ah, 0x1
        jz L_519ed1
        fstp st
        mov dword ptr [esi + 0x78], 0x3e19999a
        mov dword ptr [esp + 0x44], edi
        jmp L_519ee6
    L_519ed1:
        fcomp dword ptr ds:[0x55c628]
        mov dword ptr [esp + 0x44], edi
        fnstsw ax
        test ah, 0x1
        jnz L_519ee6
        mov dword ptr [esp + 0x44], ebp
    L_519ee6:
        mov edi, 0x58a800
        lea ebx, dword ptr [esi + 0x38]
        mov dword ptr [esp + 0x48], edi
    L_519ef2:
        mov ecx, dword ptr [edi - 0xc]
        lea edx, dword ptr [esp + 0xec]
        lea eax, dword ptr [esp + 0x110]
        push edx
        mov edx, dword ptr [esi + 0x14]
        push eax
        push ecx
        push edx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_519f33
        mov eax, dword ptr [esp + 0x140]
        mov ecx, dword ptr [esp + 0x144]
        mov edx, dword ptr [esp + 0x148]
        mov dword ptr [ebx], eax
        mov dword ptr [esi + 0x3c], ecx
        mov dword ptr [esi + 0x40], edx
    L_519f33:
        mov edx, dword ptr [edi]
        lea eax, dword ptr [esp + 0xec]
        lea ecx, dword ptr [esp + 0x110]
        push eax
        mov eax, dword ptr [esi + 0x14]
        push ecx
        push edx
        push eax
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_519f74
        mov ecx, dword ptr [esp + 0x140]
        mov edx, dword ptr [esp + 0x144]
        mov eax, dword ptr [esp + 0x148]
        mov dword ptr [esi + 0x44], ecx
        mov dword ptr [esi + 0x48], edx
        mov dword ptr [esi + 0x4c], eax
    L_519f74:
        fld dword ptr [esi + 0x44]
        fsub dword ptr [ebx]
        lea ecx, dword ptr [esp + 0x1c]
        push ecx
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esi + 0x48]
        fsub dword ptr [esi + 0x3c]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esi + 0x4c]
        fsub dword ptr [esi + 0x40]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x1c]
        fsubp st(1), st
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x14]
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x18]
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jnz L_51a2ad
        mov edx, ebx
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x60], eax
        mov eax, ebx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x64], ecx
        mov ecx, dword ptr [eax]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x7c], ecx
        mov dword ptr [esp + 0x68], edx
        mov edx, dword ptr [eax + 0x4]
        lea ecx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x80], edx
        mov eax, dword ptr [eax + 0x8]
        push ecx
        mov dword ptr [esp + 0x88], eax
        call dword ptr [vec3_normalize_53ca50]
        add esp, 0x4
        fstp st
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_51a043
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_51a043:
        mov dword ptr [esp + 0x40], eax
        fild dword ptr [esp + 0x40]
        fadd dword ptr ds:[0x55c570]
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x4c]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_51a06a
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_51a06a:
        mov dword ptr [esp + 0x40], eax
        fild dword ptr [esp + 0x40]
        fadd dword ptr ds:[0x55c570]
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x50]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_51a091
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_51a091:
        mov dword ptr [esp + 0x40], eax
        fild dword ptr [esp + 0x40]
        fadd dword ptr ds:[0x55c570]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x64]
        fadd dword ptr [esp + 0x50]
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0x68]
        fadd st, st(1)
        fstp dword ptr [esp + 0xa0]
        fld dword ptr [esp + 0x7c]
        fadd dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0x80]
        fadd dword ptr [esp + 0x50]
        fstp dword ptr [esp + 0xb8]
        fadd dword ptr [esp + 0x84]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c330]
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c330]
        fstp dword ptr [esp + 0x30]
        fld st
        fadd dword ptr [esp + 0x60]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [esp + 0x64]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0x68]
        fstp dword ptr [esp + 0x68]
        fld dword ptr [esp + 0x7c]
        fsub st, st(1)
        fstp dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fsub dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x84]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x84]
        fld dword ptr [esp + 0x98]
        fsub st, st(1)
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x9c]
        fsub dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0xa0]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0xa0]
        fadd dword ptr [esp + 0xb4]
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [esp + 0xb8]
        mov eax, dword ptr [esi + 0x50]
        mov dword ptr [esp + 0xe8], ebp
        fstp dword ptr [esp + 0xb8]
        fld dword ptr [esp + 0x30]
        fadd st, st(1)
        mov edx, eax
        mov dword ptr [esp + 0xf4], ebp
        and edx, 0x1
        lea edi, dword ptr [esp + 0x60]
        fstp dword ptr [esp + 0xbc]
        mov dword ptr [esp + 0xe4], edx
        mov ebp, 0x4
        fstp st
        fild qword ptr [esp + 0xe4]
        shr eax, 0x1
        mov dword ptr [esp + 0xf0], eax
        fmul dword ptr ds:[0x55c458]
        fmul dword ptr ds:[0x55c454]
        fst dword ptr [esp + 0x88]
        fst dword ptr [esp + 0x6c]
        fadd dword ptr ds:[0x55c450]
        fst dword ptr [esp + 0xc0]
        fstp dword ptr [esp + 0xa4]
        fild qword ptr [esp + 0xf0]
        fmul dword ptr ds:[0x55c44c]
        fmul dword ptr ds:[0x55c454]
        fst dword ptr [esp + 0xc4]
        fst dword ptr [esp + 0x70]
        fadd dword ptr ds:[0x55c448]
        fst dword ptr [esp + 0xa8]
        fstp dword ptr [esp + 0x8c]
    L_51a262:
        mov ecx, dword ptr [esp + 0xd8]
        lea eax, dword ptr [esp + 0xc8]
        push eax
        push edi
        push ecx
        call dword ptr [vec3_transform]
        mov eax, dword ptr [esp + 0xd4]
        mov ecx, dword ptr [esp + 0xd8]
        mov edx, edi
        add esp, 0xc
        add edi, 0x1c
        dec ebp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0xd0]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
        mov dword ptr [edi - 0x20], 0xffffffff
        jnz L_51a262
        mov edi, dword ptr [esp + 0x48]
        xor ebp, ebp
    L_51a2ad:
        mov edx, dword ptr [esi + 0x34]
        lea ecx, dword ptr [esp + 0x34]
        push -0x1
        push ecx
        mov ecx, dword ptr [esp + 0xdc]
        push edx
        mov edx, dword ptr [esp + 0xe8]
        push 0x1
        lea eax, dword ptr [esp + 0x68]
        push 0x4
        push eax
        push ecx
        call dword ptr [edx + 0xf0]
        mov eax, dword ptr [esp + 0x60]
        add esp, 0x1c
        cmp eax, 0x1
        jnz L_51a5ac
        fld dword ptr [esi + 0x40]
        fadd dword ptr ds:[0x55c30c]
        mov ecx, ebx
        lea eax, dword ptr [esi + 0x44]
        mov edx, eax
        mov edi, dword ptr [ecx]
        mov dword ptr [edx], edi
        mov edi, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], edi
        mov ecx, dword ptr [ecx + 0x8]
        fst dword ptr [esi + 0x40]
        mov dword ptr [edx + 0x8], ecx
        mov edx, ebx
        fld dword ptr [eax]
        fsub dword ptr [ebx]
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x60], eax
        mov eax, ebx
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esi + 0x48]
        fsub dword ptr [esi + 0x3c]
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x64], ecx
        mov ecx, dword ptr [eax]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esi + 0x4c]
        fsub st, st(1)
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x7c], ecx
        mov dword ptr [esp + 0x68], edx
        mov edx, dword ptr [eax + 0x4]
        fstp dword ptr [esp + 0x18]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x80], edx
        fstp st
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x84], eax
        fsubp st(1), st
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x10]
        fsubp st(1), st
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x14]
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c354]
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c354]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c354]
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x60]
        fadd st, st(1)
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x64]
        fadd dword ptr [esp + 0x50]
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0x68]
        fadd dword ptr [esp + 0x54]
        fstp dword ptr [esp + 0xa0]
        mov dword ptr [esp + 0x88], 0x0
        mov dword ptr [esp + 0x6c], 0x0
        fadd dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fadd dword ptr [esp + 0x50]
        mov dword ptr [esp + 0xc0], 0x3f000000
        mov dword ptr [esp + 0xa4], 0x3f000000
        mov dword ptr [esp + 0xc4], 0x0
        mov dword ptr [esp + 0x70], 0x0
        fstp dword ptr [esp + 0xb8]
        fld dword ptr [esp + 0x84]
        fadd dword ptr [esp + 0x54]
        mov dword ptr [esp + 0xa8], 0x3f000000
        mov dword ptr [esp + 0x8c], 0x3f000000
        lea edi, dword ptr [esp + 0x60]
        mov ebp, 0x4
        fstp dword ptr [esp + 0xbc]
        fld dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x30]
        fld st
        fadd dword ptr [esp + 0x60]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [esp + 0x64]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0x68]
        fstp dword ptr [esp + 0x68]
        fld dword ptr [esp + 0x7c]
        fsub st, st(1)
        fstp dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fsub dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x84]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x84]
        fld dword ptr [esp + 0x98]
        fsub st, st(1)
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x9c]
        fsub dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0xa0]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0xa0]
        fadd st, st(1)
        fstp dword ptr [esp + 0xb4]
        fstp st
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [esp + 0xb8]
        fstp dword ptr [esp + 0xb8]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0xbc]
        fstp dword ptr [esp + 0xbc]
    L_51a535:
        mov edx, dword ptr [esp + 0xd8]
        lea ecx, dword ptr [esp + 0xc8]
        push ecx
        push edi
        push edx
        call dword ptr [vec3_transform]
        mov ecx, dword ptr [esp + 0xd4]
        mov edx, dword ptr [esp + 0xd8]
        mov eax, edi
        add esp, 0xc
        add edi, 0x1c
        dec ebp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0xd0]
        mov dword ptr [eax + 0x4], edx
        mov dword ptr [eax + 0x8], ecx
        mov dword ptr [edi - 0x20], 0xffffffff
        jnz L_51a535
        mov eax, dword ptr [esi + 0x58]
        lea edx, dword ptr [esp + 0x34]
        push -0x1
        push edx
        mov edx, dword ptr [esp + 0xdc]
        push eax
        mov eax, dword ptr [esp + 0xe8]
        push 0x1
        lea ecx, dword ptr [esp + 0x68]
        push 0x4
        push ecx
        push edx
        call dword ptr [eax + 0xf0]
        mov edi, dword ptr [esp + 0x64]
        add esp, 0x1c
        xor ebp, ebp
    L_51a5ac:
        add edi, 0x4
        cmp edi, 0x58a80c
        mov dword ptr [esp + 0x48], edi
        jc L_519ef2
    L_51a5bf:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x140
        ret
    }
}
RE_HOOK(0x5195e0, thrust_flames_draw_5195e0, "81 ec 40 01 00 00 53 55 56");
