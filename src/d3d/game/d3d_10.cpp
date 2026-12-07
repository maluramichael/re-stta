// Nachbauten aus D3D.dll, 0x10010000 bis 0x10017fff, Beleg ghidra/dump.py --modul D3D <adresse>.
// x87-Ketten (Zwischenwerte im Register) bitgleich als naked asm; wo das Original absolute Adressen liest, liest
// ein C++-Rahmen die Globals und reicht sie als Stapelargumente an einen naked Helfer weiter.
#include <cstdarg>
#include <cstdint>
#include <cstring>

#include "../hook.h"

namespace {

template <class T = uint32_t>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
template <class T = uint32_t>
T& at(const void* p, int offset) {
    return *reinterpret_cast<T*>(const_cast<uint8_t*>(static_cast<const uint8_t*>(p)) + offset);
}
// 32-Bit-Wort an Adresse addr + offset (Heap-Blöcke, Tabellen).
uint32_t& w(uint32_t addr, int offset) {
    return *reinterpret_cast<uint32_t*>(addr + offset);
}
uint8_t* ptr(uint32_t addr) {
    return reinterpret_cast<uint8_t*>(addr);
}

uint32_t& g_texture_preload_100284a8() {
    return d3d::global<uint32_t>(0x100284a8);
}
char* g_texture_comparison_extension_100bb868() {
    return &d3d::global<char>(0x100bb868);
}
char* g_texture_replace_extension_100bb96c() {
    return &d3d::global<char>(0x100bb96c);
}
float& g_float_round_magic_10028808() {
    return d3d::global<float>(0x10028808);
}
float* g_colour_scratch_100bc2a8() {
    return &d3d::global<float>(0x100bc2a8);
}
float& g_vec_bias_100bc2f8() {
    return d3d::global<float>(0x100bc2f8);
}
float& g_vec_scale_1002881c() {
    return d3d::global<float>(0x1002881c);
}
float* g_point_100bb274() {
    return &d3d::global<float>(0x100bb274);
}
uint32_t& g_100d2400() {
    return d3d::global<uint32_t>(0x100d2400);
}
uint16_t& g_100bb2da() {
    return d3d::global<uint16_t>(0x100bb2da);
}
uint32_t& g_100bb3bc() {
    return d3d::global<uint32_t>(0x100bb3bc);
}
uint32_t& g_100bb2d0() {
    return d3d::global<uint32_t>(0x100bb2d0);
}
uint32_t& g_100bb2cc() {
    return d3d::global<uint32_t>(0x100bb2cc);
}
uint32_t& g_100bb3d8() {
    return d3d::global<uint32_t>(0x100bb3d8);
}
uint32_t* g_100bc004() {
    return &d3d::global<uint32_t>(0x100bc004);
}
uint8_t* g_entries_100bbe60() {
    return &d3d::global<uint8_t>(0x100bbe60);
}
uint8_t* g_entries_100bbca8() {
    return &d3d::global<uint8_t>(0x100bbca8);
}
float* g_100286cc() {
    return &d3d::global<float>(0x100286cc);
}
float* g_10028730() {
    return &d3d::global<float>(0x10028730);
}
float& g_100bb3e0() {
    return d3d::global<float>(0x100bb3e0);
}
uint32_t& g_10028878() {
    return d3d::global<uint32_t>(0x10028878);
}
uint32_t& g_1002887c() {
    return d3d::global<uint32_t>(0x1002887c);
}
uint32_t& g_heap_alloc_flags_100bc410() {
    return d3d::global<uint32_t>(0x100bc410);
}
uint32_t& g_100bc458() {
    return d3d::global<uint32_t>(0x100bc458);
}
float& g_100bc460() {
    return d3d::global<float>(0x100bc460);
}
float& g_100bc464() {
    return d3d::global<float>(0x100bc464);
}
float& g_100bc440() {
    return d3d::global<float>(0x100bc440);
}
float& g_float_zero_100231b0() {
    return d3d::global<float>(0x100231b0);
}
float* g_plane_normals_100baaec() {
    return &d3d::global<float>(0x100baaec);
}
float* g_plane_dists_100bb16c() {
    return &d3d::global<float>(0x100bb16c);
}

// Adresse der Konstanten bei 0x100231b0 (0x100231c0 liegt 0x10 dahinter); für naked asm per CALL erreichbar.
const float* consts_100231b0() {
    return &g_float_zero_100231b0();
}

// COM-Release über Vtable-Slot 2 (__stdcall, this auf dem Stapel).
uint32_t com_release(uint32_t obj) {
    auto* vtbl = *reinterpret_cast<void***>(obj);
    return reinterpret_cast<uint32_t(__stdcall*)(uint32_t)>(vtbl[2])(obj);
}

// FILD a, FMUL s, FADD k, FSTP float: Bitmuster des Ergebnisses (Rundungstrick mit Magiekonstante).
__declspec(naked) uint32_t __cdecl fild_fmul_fadd_bits(int /*a*/, float /*s*/, float /*k*/) {
    __asm {
        fild dword ptr [esp + 4]
        fmul dword ptr [esp + 8]
        fadd dword ptr [esp + 0xc]
        fstp dword ptr [esp + 4]
        mov eax, [esp + 4]
        ret
    }
}

// FLD k, FADD a, FSTP float: Bitmuster des Ergebnisses (x87-Rundungsmodus wie im Original, nicht MXCSR).
__declspec(naked) uint32_t __cdecl fld_fadd_bits(float /*k*/, float /*a*/) {
    __asm {
        fld dword ptr [esp + 4]
        fadd dword ptr [esp + 8]
        fstp dword ptr [esp + 4]
        mov eax, [esp + 4]
        ret
    }
}

// Rumpf von 0x10015ca0, [0x100bc2f8] durch das Argument k ersetzt.
// Stapel nach push ebp/mov ebp,esp: [ebp+8] m, [ebp+0xc] v, [ebp+0x10] out, [ebp+0x14] k.
__declspec(naked) void __cdecl vec3_transform_bias_x87(const float* /*m*/, const float* /*v*/, float* /*out*/,
                                                       float /*k*/) {
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        mov ebx, [ebp + 8]
        mov ecx, [ebp + 0xc]
        mov edx, [ebp + 0x10]
        fld dword ptr [ecx]
        fmul dword ptr [ebx]
        fld dword ptr [ecx]
        fmul dword ptr [ebx + 4]
        fld dword ptr [ecx]
        fmul dword ptr [ebx + 8]
        fld dword ptr [ecx + 4]
        fmul dword ptr [ebx + 0x10]
        fld dword ptr [ecx + 4]
        fmul dword ptr [ebx + 0x14]
        fld dword ptr [ecx + 4]
        fmul dword ptr [ebx + 0x18]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fld dword ptr [ecx + 8]
        fmul dword ptr [ebx + 0x20]
        fld dword ptr [ecx + 8]
        fmul dword ptr [ebx + 0x24]
        fld dword ptr [ecx + 8]
        fmul dword ptr [ebx + 0x28]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fxch st(2)
        fadd dword ptr [ebp + 0x14]
        fxch st(1)
        fadd dword ptr [ebp + 0x14]
        fxch st(2)
        fadd dword ptr [ebp + 0x14]
        fxch st(1)
        fstp dword ptr [edx]
        fstp dword ptr [edx + 8]
        fstp dword ptr [edx + 4]
        pop ebx
        pop ebp
        ret
    }
}

// Rumpf von 0x10015db0, [0x1002881c] durch das Argument k ersetzt (Stapel wie oben).
__declspec(naked) void __cdecl vec3_transform_transposed_scaled_x87(const float* /*m*/, const float* /*v*/,
                                                                    float* /*out*/, float /*k*/) {
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        mov ebx, [ebp + 8]
        mov ecx, [ebp + 0xc]
        mov edx, [ebp + 0x10]
        fld dword ptr [ecx]
        fmul dword ptr [ebx]
        fld dword ptr [ecx]
        fmul dword ptr [ebx + 0x10]
        fld dword ptr [ecx]
        fmul dword ptr [ebx + 0x20]
        fld dword ptr [ecx + 4]
        fmul dword ptr [ebx + 4]
        fld dword ptr [ecx + 4]
        fmul dword ptr [ebx + 0x14]
        fld dword ptr [ecx + 4]
        fmul dword ptr [ebx + 0x24]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fld dword ptr [ecx + 8]
        fmul dword ptr [ebx + 8]
        fld dword ptr [ecx + 8]
        fmul dword ptr [ebx + 0x18]
        fld dword ptr [ecx + 8]
        fmul dword ptr [ebx + 0x28]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fxch st(2)
        fmul dword ptr [ebp + 0x14]
        fxch st(1)
        fmul dword ptr [ebp + 0x14]
        fxch st(2)
        fmul dword ptr [ebp + 0x14]
        fxch st(1)
        fstp dword ptr [edx]
        fstp dword ptr [edx + 8]
        fstp dword ptr [edx + 4]
        pop ebx
        pop ebp
        ret
    }
}

// Rumpf von 0x10013b80. Argumente: [esp+4] x, [esp+8] y, [esp+0xc] z, [esp+0x10] r (wie im Original),
// [esp+0x14..0x1c] Punkt aus 0x100bb274..0x100bb27c, [esp+0x20] Faktor aus [[0x100d2400]+0x1dd4].
// Kein push, die Offsets bleiben im ganzen Rumpf gleich. Schreibt wie das Original in die eigenen Argumentplätze.
__declspec(naked) int __cdecl point_distance_test_x87(float, float, float, float, float, float, float, float) {
    __asm {
        fld dword ptr [esp + 0x14]
        fsub dword ptr [esp + 4]
        fld dword ptr [esp + 0x18]
        fsub dword ptr [esp + 8]
        fstp dword ptr [esp + 4]
        fld dword ptr [esp + 0x1c]
        fsub dword ptr [esp + 0xc]
        fstp dword ptr [esp + 8]
        fld st(0)
        fmulp st(1), st
        fld dword ptr [esp + 4]
        fmul dword ptr [esp + 4]
        fld dword ptr [esp + 8]
        fmul dword ptr [esp + 8]
        fadd st, st(1)
        fadd st, st(2)
        fxch st(1)
        fadd st, st(2)
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x10]
        fmulp st(1), st
        fld st(1)
        fmul st, st(2)
        fmul dword ptr [esp + 0x20]
        fmul dword ptr [esp + 0x20]
        fcompp
        fnstsw ax
        fstp st(0)
        test ah, 1
        fstp st(0)
        jz not_less
        mov eax, 1
        ret
    not_less:
        xor eax, eax
        ret
    }
}

// Rumpf von 0x10011e90 (drei Komponenten s * n[i] + e[i] + g[i] im Register, als float gespeichert).
// Nach push esi: [esp+8] s, [esp+0xc] n, [esp+0x10] e, [esp+0x14] g, [esp+0x18] out.
__declspec(naked) void __cdecl scaled_offset_x87(float /*s*/, const float* /*n*/, const float* /*e*/,
                                                 const float* /*g*/, float* /*out*/) {
    __asm {
        push esi
        mov eax, [esp + 0xc]
        mov ecx, [esp + 0x10]
        mov edx, [esp + 0x14]
        mov esi, [esp + 0x18]
        fld dword ptr [esp + 8]
        fld st(0)
        fmul dword ptr [eax]
        fadd dword ptr [ecx]
        fadd dword ptr [edx]
        fstp dword ptr [esi]
        fld st(0)
        fmul dword ptr [eax + 4]
        fadd dword ptr [ecx + 4]
        fadd dword ptr [edx + 4]
        fstp dword ptr [esi + 4]
        fmul dword ptr [eax + 8]
        fadd dword ptr [ecx + 8]
        fadd dword ptr [edx + 8]
        fstp dword ptr [esi + 8]
        pop esi
        ret
    }
}

// Rumpf von 0x10016880. Nach sub esp,0x18: [esp+0x1c] x, [esp+0x20] y, [esp+0x24] r, [esp+0x28] ox,
// [esp+0x2c] oy, [esp+0x30] null (0x100231b0), [esp+0x34] limit (0x100bc440). Lokale wie im Original:
// [esp] x-r-ox, [esp+4] y-r-oy, [esp+0xc] r+x-ox, [esp+0x10] r+y-oy. Kein weiterer push.
__declspec(naked) int __cdecl square_circle_test_x87(float, float, float, float, float, float, float) {
    __asm {
        sub esp, 0x18
        fld dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x1c]
        fsub dword ptr [esp + 0x24]
        fsub dword ptr [esp + 0x28]
        fst dword ptr [esp]
        fld dword ptr [esp + 0x20]
        fsub dword ptr [esp + 0x24]
        fsub dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 4]
        fld dword ptr [esp + 0x24]
        fadd dword ptr [esp + 0x1c]
        fsub dword ptr [esp + 0x28]
        fstp dword ptr [esp + 0xc]
        fld dword ptr [esp + 0x24]
        fadd dword ptr [esp + 0x20]
        fsub dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x10]
        fcomp dword ptr [esp + 0x30]
        fnstsw ax
        test ah, 0x41
        jnz l_8f8
        fstp st(0)
        fld dword ptr [esp]
        fmul dword ptr [esp]
        jmp l_913
    l_8f8:
        fld dword ptr [esp + 0xc]
        fcomp dword ptr [esp + 0x30]
        fnstsw ax
        test ah, 1
        jz l_913
        fstp st(0)
        fld dword ptr [esp + 0xc]
        fmul dword ptr [esp + 0xc]
    l_913:
        fld dword ptr [esp + 4]
        fcomp dword ptr [esp + 0x30]
        fnstsw ax
        test ah, 0x41
        jnz l_92e
        fld dword ptr [esp + 4]
        fmul dword ptr [esp + 4]
        jmp l_947
    l_92e:
        fld dword ptr [esp + 0x10]
        fcomp dword ptr [esp + 0x30]
        fnstsw ax
        test ah, 1
        jz l_949
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x10]
    l_947:
        faddp st(1), st
    l_949:
        fcomp dword ptr [esp + 0x34]
        fnstsw ax
        test ah, 0x41
        jz l_95f
        mov eax, 1
        add esp, 0x18
        ret
    l_95f:
        xor eax, eax
        add esp, 0x18
        ret
    }
}

// Rumpf von 0x10013ff0. Argumente box, plane (Zeiger auf 3 floats), d (float) statt Index in die Tabellen.
// Nach sub esp,0x10 und zwei push: [esp+0x1c] box, [esp+0x20] plane, [esp+0x24] d (box wird schon nach dem
// ersten push als [esp+0x18] gelesen); Lokale wie im Original:
// [esp+8] d, [esp+0xc..0x14] box[0..2], [esp+0x1c]/[esp+0x20] Zwischenwerte (überschreiben box/plane, beide sind
// dann schon in esi/ecx geladen).
__declspec(naked) int __cdecl box_plane_side_x87(const float* /*box*/, const float* /*plane*/, float /*d*/) {
    __asm {
        sub esp, 0x10
        push esi
        mov esi, [esp + 0x18]
        push edi
        fld dword ptr [esp + 0x24]
        mov ecx, [esp + 0x20]
        mov eax, esi
        fstp dword ptr [esp + 8]
        mov edi, [eax]
        mov [esp + 0xc], edi
        xor edx, edx
        mov edi, [eax + 4]
        mov [esp + 0x10], edi
        mov eax, [eax + 8]
        mov [esp + 0x14], eax
        fld dword ptr [esp + 0x14]
        fmul dword ptr [ecx + 8]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [ecx + 4]
        fadd dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0xc]
        fmul dword ptr [ecx]
        fadd st, st(1)
        fcomp dword ptr [esp + 8]
        fnstsw ax
        test ah, 0x41
        jnz l_058
        mov edx, 1
    l_058:
        fld dword ptr [esi + 0xc]
        fmul dword ptr [ecx]
        fst dword ptr [esp + 0x20]
        fadd st, st(1)
        fcomp dword ptr [esp + 8]
        fnstsw ax
        test ah, 0x41
        fstp st(0)
        jnz l_08f
        inc edx
    l_071:
        fld dword ptr [esi + 0x10]
        fmul dword ptr [ecx + 4]
        fld dword ptr [esp + 0x20]
        fadd st, st(1)
        fadd dword ptr [esp + 0x1c]
        fcomp dword ptr [esp + 8]
        fnstsw ax
        test ah, 0x41
        jnz l_09c
        inc edx
        jmp l_0ab
    l_08f:
        test edx, edx
        jz l_071
        pop edi
        or eax, 0xffffffff
        pop esi
        add esp, 0x10
        ret
    l_09c:
        test edx, edx
        jz l_0ab
        pop edi
        or eax, 0xffffffff
        fstp st(0)
        pop esi
        add esp, 0x10
        ret
    l_0ab:
        fld dword ptr [esi + 0x14]
        fmul dword ptr [ecx + 8]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x20]
        fadd st, st(1)
        fadd dword ptr [esp + 0x1c]
        fcomp dword ptr [esp + 8]
        fnstsw ax
        test ah, 0x41
        fstp st(0)
        jnz l_0eb
        inc edx
    l_0cd:
        fld dword ptr [esi + 4]
        fmul dword ptr [ecx + 4]
        fadd dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x20]
        fadd st, st(1)
        fcomp dword ptr [esp + 8]
        fnstsw ax
        test ah, 0x41
        jnz l_0f8
        inc edx
        jmp l_107
    l_0eb:
        test edx, edx
        jz l_0cd
        pop edi
        or eax, 0xffffffff
        pop esi
        add esp, 0x10
        ret
    l_0f8:
        test edx, edx
        jz l_107
        pop edi
        or eax, 0xffffffff
        fstp st(0)
        pop esi
        add esp, 0x10
        ret
    l_107:
        fld dword ptr [esi]
        fmul dword ptr [ecx]
        fst dword ptr [esp + 0x20]
        fadd st, st(1)
        fcomp dword ptr [esp + 8]
        fnstsw ax
        test ah, 0x41
        fstp st(0)
        jnz l_13d
        inc edx
    l_11f:
        fld dword ptr [esi + 0x10]
        fmul dword ptr [ecx + 4]
        fld dword ptr [esp + 0x20]
        fadd st, st(1)
        fadd dword ptr [esp + 0x1c]
        fcomp dword ptr [esp + 8]
        fnstsw ax
        test ah, 0x41
        jnz l_14a
        inc edx
        jmp l_159
    l_13d:
        test edx, edx
        jz l_11f
        pop edi
        or eax, 0xffffffff
        pop esi
        add esp, 0x10
        ret
    l_14a:
        test edx, edx
        jz l_159
        pop edi
        or eax, 0xffffffff
        fstp st(0)
        pop esi
        add esp, 0x10
        ret
    l_159:
        fld dword ptr [esi + 8]
        fmul dword ptr [ecx + 8]
        fadd dword ptr [esp + 0x20]
        fadd st, st(1)
        fcomp dword ptr [esp + 8]
        fnstsw ax
        test ah, 0x41
        fstp st(0)
        jnz l_17f
        inc edx
        test edx, edx
        jnz l_18c
    l_177:
        pop edi
        xor eax, eax
        pop esi
        add esp, 0x10
        ret
    l_17f:
        test edx, edx
        jz l_177
        pop edi
        or eax, 0xffffffff
        pop esi
        add esp, 0x10
        ret
    l_18c:
        mov eax, edx
        pop edi
        sub eax, 8
        pop esi
        neg eax
        sbb eax, eax
        and al, 0xfe
        inc eax
        add esp, 0x10
        ret
    }
}

}  // namespace

// Gibt immer 0 zurück (einziger Aufrufer SPPD_StreamSurfacePause 0x10003060). 3 Byte, danach NOP-Füllung.
// FUNCTION: D3D 0x10015910
int __cdecl return_zero_10015910() {
    return 0;
}
D3D_HOOK(0x10015910, return_zero_10015910, "33 c0 c3 90 90");

// FUNCTION: D3D 0x10016820
int __cdecl return_0x10_10016820() {
    return 0x10;
}
D3D_HOOK(0x10016820, return_0x10_10016820, "b8 10 00 00 00");

// Ringliste aus Knoten {next, prev} mit Kopfknoten (0x10015e50 bis 0x10016000).
// FUNCTION: D3D 0x10015ff0
int __cdecl list_is_empty_10015ff0(uint32_t* head) {
    return reinterpret_cast<uint32_t*>(*head) == head ? 1 : 0;
}
D3D_HOOK(0x10015ff0, list_is_empty_10015ff0, "8b 44 24 04 33 c9 39 00");

// Setzt den Schalter für Textur-Vorladen und gibt den vorigen Wert zurück (Export SPPD_EnableTexturePreLoad).
// FUNCTION: D3D 0x100116c0
uint32_t __cdecl texture_set_preload_100116c0(uint32_t enable) {
    uint32_t old = g_texture_preload_100284a8();
    g_texture_preload_100284a8() = enable;
    return old;
}
D3D_HOOK(0x100116c0, texture_set_preload_100116c0, "8b 4c 24 04 a1 a8 84 02 10");

// FUNCTION: D3D 0x10015e30
int __cdecl set_field8_10015e30(uint8_t* obj, uint32_t value) {
    at(obj, 8) = value;
    return 1;
}
D3D_HOOK(0x10015e30, set_field8_10015e30, "8b 4c 24 04 8b 44 24 08");

// Erster Knoten oder 0, wenn die Liste leer ist.
// FUNCTION: D3D 0x10015fd0
uint32_t __cdecl list_first_10015fd0(uint32_t* head) {
    uint32_t first = *head;
    return first != reinterpret_cast<uint32_t>(head) ? first : 0;
}
D3D_HOOK(0x10015fd0, list_first_10015fd0, "8b 54 24 04 8b 0a 8b c1");

// FUNCTION: D3D 0x10015e50
int __cdecl list_init_10015e50(uint32_t* head) {
    if (!head) return 0;
    head[0] = reinterpret_cast<uint32_t>(head);
    head[1] = reinterpret_cast<uint32_t>(head);
    return 1;
}
D3D_HOOK(0x10015e50, list_init_10015e50, "8b 44 24 04 85 c0 74 0b");

// Nimmt den ersten Knoten aus der Liste und gibt ihn zurück (seine Zeiger bleiben stehen), 0 wenn leer.
// FUNCTION: D3D 0x10015fb0
uint32_t __cdecl list_pop_front_10015fb0(uint32_t* head) {
    uint32_t first = *head;
    if (first == reinterpret_cast<uint32_t>(head)) return 0;
    w(w(first, 0), 4) = reinterpret_cast<uint32_t>(head);
    *head = w(first, 0);
    return first;
}
D3D_HOOK(0x10015fb0, list_pop_front_10015fb0, "8b 4c 24 04 8b 01 3b c1");

// Ersetzt '/' durch '\' bis zum Stringende.
// FUNCTION: D3D 0x100117b0
void __cdecl path_slashes_to_backslashes_100117b0(char* s) {
    for (; *s; ++s) {
        if (*s == '/') *s = '\\';
    }
}
D3D_HOOK(0x100117b0, path_slashes_to_backslashes_100117b0, "8b 4c 24 04 8a 01 84 c0");

// Hängt node direkt hinter head ein.
// FUNCTION: D3D 0x10015f90
int __cdecl list_push_front_10015f90(uint32_t* head, uint32_t* node) {
    uint32_t next = head[0];
    node[1] = reinterpret_cast<uint32_t>(head);
    node[0] = next;
    w(head[0], 4) = reinterpret_cast<uint32_t>(node);
    head[0] = reinterpret_cast<uint32_t>(node);
    return 1;
}
D3D_HOOK(0x10015f90, list_push_front_10015f90, "8b 44 24 04 8b 4c 24 08");

// Hängt node vor head ein (ans Ende der Liste).
// FUNCTION: D3D 0x10015ec0
int __cdecl list_push_back_10015ec0(uint32_t* head, uint32_t* node) {
    node[0] = reinterpret_cast<uint32_t>(head);
    node[1] = head[1];
    w(head[1], 0) = reinterpret_cast<uint32_t>(node);
    head[1] = reinterpret_cast<uint32_t>(node);
    return 1;
}
D3D_HOOK(0x10015ec0, list_push_back_10015ec0, "8b 4c 24 08 8b 44 24 04");

// Löst node aus seiner Liste und lässt ihn auf sich selbst zeigen.
// FUNCTION: D3D 0x10015f00
int __cdecl list_unlink_10015f00(uint32_t* node) {
    w(node[0], 4) = node[1];
    w(node[1], 0) = node[0];
    node[0] = reinterpret_cast<uint32_t>(node);
    node[1] = reinterpret_cast<uint32_t>(node);
    return 1;
}
D3D_HOOK(0x10015f00, list_unlink_10015f00, "8b 44 24 04 8b 08 8b 50 04");

// sqrt(x) für x >= [0x100231b0], sonst (auch NaN) [0x100231c0]. Ergebnis in ST0 ohne Rundung auf double,
// darum naked; die Konstantenadresse kommt per CALL aus C++ (ECX/EDX sind beim Aufrufer ohnehin flüchtig).
// FUNCTION: D3D 0x10015d20
__declspec(naked) double __cdecl sqrt_or_default_10015d20(float /*x*/) {
    __asm {
        call consts_100231b0
        mov ecx, eax
        fld dword ptr [esp + 4]
        fcomp dword ptr [ecx]
        fnstsw ax
        test ah, 1
        jnz use_default
        fld dword ptr [esp + 4]
        fsqrt
        ret
    use_default:
        fld dword ptr [ecx + 0x10]
        ret
    }
}
D3D_HOOK(0x10015d20, sqrt_or_default_10015d20, "d9 44 24 04 d8 1d b0 31 02 10");

// Nachfolger von node in der Liste head, 0 am Ende oder wenn ein Zeiger 0 ist.
// FUNCTION: D3D 0x10015ea0
uint32_t __cdecl list_next_10015ea0(uint32_t head, uint32_t* node) {
    if (!node || !head) return 0;
    uint32_t next = *node;
    return next != head ? next : 0;
}
D3D_HOOK(0x10015ea0, list_next_10015ea0, "8b 44 24 08 85 c0 74 15");

// Abstand der Punkte (x1, y1) und (x2, y2), FSQRT auf dem Registerwert: 1:1 aus dem Maschinencode.
// FUNCTION: D3D 0x10013540
__declspec(naked) double __cdecl distance_2d_10013540(float /*x1*/, float /*y1*/, float /*x2*/, float /*y2*/) {
    __asm {
        fld dword ptr [esp + 4]
        fsub dword ptr [esp + 0xc]
        fld dword ptr [esp + 8]
        fsub dword ptr [esp + 0x10]
        fld st(0)
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fsqrt
        fstp st(2)
        fstp st(0)
        ret
    }
}
D3D_HOOK(0x10013540, distance_2d_10013540, "d9 44 24 04 d8 64 24 0c");

// Füllt n Bytes ab p rückwärts mit value; gibt p zurück (0, wenn p 0 ist). n vorzeichenbehaftet.
// FUNCTION: D3D 0x100163b0
uint8_t* __cdecl mem_fill_100163b0(uint8_t* p, int value, int n) {
    if (!p) return nullptr;
    for (int i = n - 1; i >= 0; --i) p[i] = static_cast<uint8_t>(value);
    return p;
}
D3D_HOOK(0x100163b0, mem_fill_100163b0, "8b 44 24 04 33 c9 85 c0");

// Kopiert ext (mit Nullbyte) nach 0x100bb868 und gibt die kopierte Länge zurück (Export
// SPPD_SetTextureComparisonExtension; EAX beim RET = strlen + 1).
// FUNCTION: D3D 0x10011660
uint32_t __cdecl texture_set_comparison_extension_10011660(const char* ext) {
    const uint32_t n = static_cast<uint32_t>(std::strlen(ext)) + 1;
    std::memcpy(g_texture_comparison_extension_100bb868(), ext, n);
    return n;
}
D3D_HOOK(0x10011660, texture_set_comparison_extension_10011660, "56 57 8b 7c 24 0c 83 c9 ff");

// Wie 0x10011660, Ziel 0x100bb96c (Export SPPD_SetTextureReplaceExtension).
// FUNCTION: D3D 0x10011690
uint32_t __cdecl texture_set_replace_extension_10011690(const char* ext) {
    const uint32_t n = static_cast<uint32_t>(std::strlen(ext)) + 1;
    std::memcpy(g_texture_replace_extension_100bb96c(), ext, n);
    return n;
}
D3D_HOOK(0x10011690, texture_set_replace_extension_10011690, "56 57 8b 7c 24 0c 83 c9 ff");

// clamp(v, lo, hi): v < lo oder NaN -> lo, v > hi -> hi, sonst v. Ergebnis in ST0, 1:1 aus dem Maschinencode.
// FUNCTION: D3D 0x10013510
__declspec(naked) float __cdecl clamp_float_10013510(float /*lo*/, float /*v*/, float /*hi*/) {
    __asm {
        fld dword ptr [esp + 8]
        fcomp dword ptr [esp + 4]
        fnstsw ax
        test ah, 1
        jz not_below
        fld dword ptr [esp + 4]
        ret
    not_below:
        fld dword ptr [esp + 8]
        fcomp dword ptr [esp + 0xc]
        fnstsw ax
        test ah, 0x41
        jnz not_above
        fld dword ptr [esp + 0xc]
        ret
    not_above:
        fld dword ptr [esp + 8]
        ret
    }
}
D3D_HOOK(0x10013510, clamp_float_10013510, "d9 44 24 08 d8 5c 24 04");

// Tabelle bei [obj+0x8018], Einträge zu 12 Byte: COM-Objekt an +8 freigeben (Release), +8 und +0 nullen.
// Gibt das Ergebnis von Release zurück, 0 ohne Objekt (EAX beim RET).
// FUNCTION: D3D 0x10011120
uint32_t __cdecl slot_release_com_10011120(uint8_t* obj, int index) {
    const uint32_t entry = at(obj, 0x8018) + index * 12;
    uint32_t result = w(entry, 8);
    if (result) {
        result = com_release(w(entry, 8));
        w(entry, 8) = 0;
    }
    w(entry, 0) = 0;
    return result;
}
D3D_HOOK(0x10011120, slot_release_com_10011120, "8b 44 24 08 8b 4c 24 04");

// Summe der Zeichen (vorzeichenbehaftet, höchstens 0x104) & 0x7ff.
// FUNCTION: D3D 0x10011200
uint32_t __cdecl name_checksum_7ff_10011200(const char* s) {
    uint32_t sum = 0;
    for (int i = 0; i != 0x104 && s[i]; ++i) sum += static_cast<int8_t>(s[i]);
    return sum & 0x7ff;
}
D3D_HOOK(0x10011200, name_checksum_7ff_10011200, "56 8b 74 24 08 33 c9 33 c0");

// Wie 0x10011200, & 0xff.
// FUNCTION: D3D 0x100117d0
uint32_t __cdecl name_checksum_ff_100117d0(const char* s) {
    uint32_t sum = 0;
    for (int i = 0; i != 0x104 && s[i]; ++i) sum += static_cast<int8_t>(s[i]);
    return sum & 0xff;
}
D3D_HOOK(0x100117d0, name_checksum_ff_100117d0, "56 8b 74 24 08 33 c9 33 c0");

// Hängt alle Knoten von other ans Ende von head und leert other; gibt head zurück.
// FUNCTION: D3D 0x10016000
uint32_t* __cdecl list_splice_back_10016000(uint32_t* head, uint32_t* other) {
    if (other[0] == reinterpret_cast<uint32_t>(other)) return head;
    w(head[1], 0) = other[0];
    w(other[1], 0) = reinterpret_cast<uint32_t>(head);
    w(other[0], 4) = head[1];
    head[1] = other[1];
    other[1] = reinterpret_cast<uint32_t>(other);
    other[0] = reinterpret_cast<uint32_t>(other);
    return head;
}
D3D_HOOK(0x10016000, list_splice_back_10016000, "8b 4c 24 08 8b 11 3b d1");

// *dst = Farbe *src mit Alpha (src >> 24) * scale; das Alpha-Byte ist das untere Byte des Bitmusters von
// float(alpha * scale + [0x10028808]) (Rundungstrick, kein (int)-Cast). Gibt den geschriebenen Wert zurück.
// FUNCTION: D3D 0x10015bf0
uint32_t __cdecl colour_scale_alpha_10015bf0(const uint32_t* src, uint32_t* dst, float scale) {
    const uint32_t c = *src;
    const uint32_t bits = fild_fmul_fadd_bits(static_cast<int>(c >> 24), scale, g_float_round_magic_10028808());
    const uint32_t r = (c & 0xffffff) | (bits << 24);
    *dst = r;
    return r;
}
D3D_HOOK(0x10015bf0, colour_scale_alpha_10015bf0, "55 8b ec 51 53 8b 45 08");

// Wie 0x10011120, Tabelle aber über [[owner+0x178]+0x8018]; +0 bleibt stehen, Rückgabe immer 1.
// FUNCTION: D3D 0x10010e40
int __cdecl owner_slot_release_com_10010e40(uint8_t* owner, int index) {
    if (owner) {
        const uint32_t entry = w(at(owner, 0x178), 0x8018) + index * 12;
        if (w(entry, 8)) {
            com_release(w(entry, 8));
            w(entry, 8) = 0;
        }
    }
    return 1;
}
D3D_HOOK(0x10010e40, owner_slot_release_com_10010e40, "8b 44 24 04 56 85 c0 74 2b");

// 4x4-Einheitsmatrix (float), gibt m zurück (EAX beim RET).
// FUNCTION: D3D 0x10015a20
uint32_t* __cdecl matrix_set_identity_10015a20(uint32_t* m) {
    const uint32_t one = 0x3f800000;
    m[15] = one;
    m[10] = one;
    m[5] = one;
    m[0] = one;
    m[14] = 0;
    m[13] = 0;
    m[12] = 0;
    m[11] = 0;
    m[9] = 0;
    m[8] = 0;
    m[7] = 0;
    m[6] = 0;
    m[4] = 0;
    m[3] = 0;
    m[2] = 0;
    m[1] = 0;
    return m;
}
D3D_HOOK(0x10015a20, matrix_set_identity_10015a20, "8b 44 24 04 b9 00 00 80 3f");

// Kopiert n Bytes von src nach dst, byteweise von hinten; gibt dst zurück, 0 wenn ein Zeiger 0 ist.
// FUNCTION: D3D 0x10016360
uint8_t* __cdecl mem_copy_backward_10016360(uint8_t* dst, const uint8_t* src, int n) {
    if (!dst || !src) return nullptr;
    for (int i = n - 1; i >= 0; --i) dst[i] = src[i];
    return dst;
}
D3D_HOOK(0x10016360, mem_copy_backward_10016360, "8b 54 24 08 56 57 8b 7c 24 0c");

// Eintrag k = [0x100bb2da] (u16): 0x100bc004[k] = j; 0x100bbe60[k] (12 Byte) = {tab_286cc[i] + [[0x100bb3bc]+0x14],
// tab_28730[i] + [[0x100bb3bc]+0x18], dword [[0x100bb2d0] + j*16]}. Gibt [0x100bb2d0] zurück (EAX beim RET).
// FUNCTION: D3D 0x10012cb0
uint32_t __cdecl entry_set_from_tables_10012cb0(int i, int j) {
    const uint32_t k = g_100bb2da();
    const uint32_t ctx = g_100bb3bc();
    g_100bc004()[k] = static_cast<uint32_t>(j);
    uint8_t* e = g_entries_100bbe60() + k * 12;
    at<float>(e, 0) = g_100286cc()[i] + at<float>(ptr(ctx), 0x14);
    at<float>(e, 4) = g_10028730()[i] + at<float>(ptr(g_100bb3bc()), 0x18);
    const uint32_t base = g_100bb2d0();
    at(e, 8) = w(base, j * 16);
    return base;
}
D3D_HOOK(0x10012cb0, entry_set_from_tables_10012cb0, "8b 54 24 08 33 c0 66 a1 da b2 0b 10");

// memcmp über n Bytes (vorzeichenlose Differenz am ersten Unterschied), 0 wenn ein Zeiger 0 ist.
// FUNCTION: D3D 0x100163e0
int __cdecl mem_compare_100163e0(const uint8_t* a, const uint8_t* b, uint32_t n) {
    if (!a || !b) return 0;
    uint32_t i = 0;
    for (; i < n; ++i) {
        if (a[i] != b[i]) break;
    }
    if (i == n) return 0;
    return static_cast<int>(a[i]) - static_cast<int>(b[i]);
}
D3D_HOOK(0x100163e0, mem_compare_100163e0, "8b 54 24 08 53 56 8b 74 24 0c");

// strncmp (vorzeichenbehaftete Differenz, MOVSX), 0 wenn ein Zeiger 0 ist.
// FUNCTION: D3D 0x10016300
int __cdecl str_compare_n_10016300(const char* a, const char* b, uint32_t n) {
    if (!a || !b) return 0;
    uint32_t i = 0;
    for (; i < n; ++i) {
        const char c = a[i];
        if (c != b[i] || c == 0) break;
    }
    if (i == n) return 0;
    return static_cast<int>(static_cast<int8_t>(a[i])) - static_cast<int>(static_cast<int8_t>(b[i]));
}
D3D_HOOK(0x10016300, str_compare_n_10016300, "55 8b 6c 24 0c 56 57 8b 7c 24 10");

// out = v * M (Zeilen 0..2) + M[12..14]; Summen im Register, 1:1 aus dem Maschinencode.
// FUNCTION: D3D 0x10015c30
__declspec(naked) void __cdecl vec3_transform_affine_10015c30(const float* /*m*/, const float* /*v*/, float* /*out*/) {
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        mov ebx, [ebp + 8]
        mov ecx, [ebp + 0xc]
        mov edx, [ebp + 0x10]
        fld dword ptr [ecx]
        fmul dword ptr [ebx]
        fld dword ptr [ecx]
        fmul dword ptr [ebx + 4]
        fld dword ptr [ecx]
        fmul dword ptr [ebx + 8]
        fld dword ptr [ecx + 4]
        fmul dword ptr [ebx + 0x10]
        fld dword ptr [ecx + 4]
        fmul dword ptr [ebx + 0x14]
        fld dword ptr [ecx + 4]
        fmul dword ptr [ebx + 0x18]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fld dword ptr [ecx + 8]
        fmul dword ptr [ebx + 0x20]
        fld dword ptr [ecx + 8]
        fmul dword ptr [ebx + 0x24]
        fld dword ptr [ecx + 8]
        fmul dword ptr [ebx + 0x28]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fxch st(2)
        fadd dword ptr [ebx + 0x30]
        fxch st(1)
        fadd dword ptr [ebx + 0x34]
        fxch st(2)
        fadd dword ptr [ebx + 0x38]
        fxch st(1)
        fstp dword ptr [edx]
        fstp dword ptr [edx + 8]
        fstp dword ptr [edx + 4]
        pop ebx
        pop ebp
        ret
    }
}
D3D_HOOK(0x10015c30, vec3_transform_affine_10015c30, "55 8b ec 53 8b 5d 08");

// strncpy: kopiert bis zum Nullbyte, höchstens n, füllt den Rest ab dem Nullbyte mit 0; gibt dst zurück,
// 0 wenn ein Zeiger 0 ist.
// FUNCTION: D3D 0x10016290
char* __cdecl str_copy_n_10016290(char* dst, const char* src, uint32_t n) {
    if (!dst || !src) return nullptr;
    if (n == 0) return dst;
    uint32_t i = 0;
    for (;;) {
        dst[i] = src[i];
        if (src[i] == 0) break;
        ++i;
        if (i >= n) return dst;
    }
    if (i < n) std::memset(dst + i, 0, n - i);
    return dst;
}
D3D_HOOK(0x10016290, str_copy_n_10016290, "8b 44 24 08 53 8b 5c 24 08");

// Farbe aus float[4] (Kanäle 0..255): jeder Kanal + [0x10028808] als float in die Ablage 0x100bc2a8 (+0 <- c[2],
// +4 <- c[1], +8 <- c[0], +0xc <- c[3]), das untere Byte jedes Bitmusters wird B, G, R, A. Gibt c zurück.
// FUNCTION: D3D 0x10015a60
const float* __cdecl colour_float4_to_argb_10015a60(const float* c, uint32_t* out) {
    uint32_t* s = reinterpret_cast<uint32_t*>(g_colour_scratch_100bc2a8());
    const float k = g_float_round_magic_10028808();
    const uint32_t r0 = fld_fadd_bits(k, c[0]);
    const uint32_t r1 = fld_fadd_bits(k, c[1]);
    const uint32_t r2 = fld_fadd_bits(k, c[2]);
    const uint32_t r3 = fld_fadd_bits(k, c[3]);
    s[2] = r0;
    s[0] = r2;
    s[1] = r1;
    s[3] = r3;
    const uint32_t b[4] = {s[0], s[1], s[2], s[3]};
    *out = (b[0] & 0xff) | ((b[1] << 8) & 0xff00) | ((b[2] << 16) & 0xff0000) | (b[3] << 24);
    return c;
}
D3D_HOOK(0x10015a60, colour_float4_to_argb_10015a60, "55 8b ec 53 56 57 8b 45 08");

// out = v * M (Zeilen 0..2) + [0x100bc2f8] auf jeder Komponente; Summen im Register (naked Helfer).
// FUNCTION: D3D 0x10015ca0
void __cdecl vec3_transform_bias_10015ca0(const float* m, const float* v, float* out) {
    vec3_transform_bias_x87(m, v, out, g_vec_bias_100bc2f8());
}
D3D_HOOK(0x10015ca0, vec3_transform_bias_10015ca0, "55 8b ec 53 8b 5d 08");

// out = M (Spalten 0..2, also transponiert) * v, mal [0x1002881c]; Summen im Register (naked Helfer).
// FUNCTION: D3D 0x10015db0
void __cdecl vec3_transform_transposed_scaled_10015db0(const float* m, const float* v, float* out) {
    vec3_transform_transposed_scaled_x87(m, v, out, g_vec_scale_1002881c());
}
D3D_HOOK(0x10015db0, vec3_transform_transposed_scaled_10015db0, "55 8b ec 53 8b 5d 08");

// Abstandstest des Punkts (x, y, z) gegen den Punkt bei 0x100bb274 mit r und dem Faktor [[0x100d2400]+0x1dd4];
// 1 wenn der Vergleich "kleiner" (oder NaN) ergibt, sonst 0. Rechnung im naked Helfer.
// FUNCTION: D3D 0x10013b80
int __cdecl point_distance_test_10013b80(float x, float y, float z, float r) {
    const float* p = g_point_100bb274();
    const float k = at<float>(ptr(g_100d2400()), 0x1dd4);
    return point_distance_test_x87(x, y, z, r, p[0], p[1], p[2], k);
}
D3D_HOOK(0x10013b80, point_distance_test_10013b80, "d9 05 74 b2 0b 10 d8 64 24 04");

// Eintrag 0x100bbca8[[0x100bb2da]] (3 floats) = s * n + e + [0x100bb3e0..e8] mit s = float [[0x100bb2d0] + j*16],
// n = [0x100bb2cc] (Zeiger auf 3 floats), e = [0x100bb3d8] + i*0x1c + 8. Gibt die Eintragsadresse zurück.
// FUNCTION: D3D 0x10011e90
uint8_t* __cdecl entry_set_scaled_offset_10011e90(int i, int j) {
    const uint32_t e = g_100bb3d8() + i * 0x1c + 8;
    const float s = at<float>(ptr(g_100bb2d0()), j * 16);
    uint8_t* out = g_entries_100bbca8() + g_100bb2da() * 12;
    scaled_offset_x87(s, reinterpret_cast<const float*>(g_100bb2cc()), reinterpret_cast<const float*>(e), &g_100bb3e0(),
                      reinterpret_cast<float*>(out));
    return out;
}
D3D_HOOK(0x10011e90, entry_set_scaled_offset_10011e90, "8b 44 24 04 8b 15 d8 b3 0b 10");

// Legt in [mem, mem+size) einen Heap an (auf 4 ausgerichtet): Kopf 0x48 Byte (+0 Größe, +4 sich selbst, +8 Größe,
// +0xc Freiliste, +0x10/+0x14 aus 0x10028878, +0x18 name), erster freier Block an +0x48, Endmarke mit Bit 1.
// Gibt den Kopf zurück, 0 bei Nullzeiger oder leerem Bereich. Gegenstücke: 0x10016510 (alloc), 0x10016620 (free).
// FUNCTION: D3D 0x10016460
uint32_t __cdecl heap_create_10016460(uint32_t mem, uint32_t size, const char* name) {
    if (!mem || !size) return 0;
    const uint32_t end = (size + mem) & ~3u;
    const uint32_t h = (mem + 3) & ~3u;
    const uint32_t len = end - h;
    if (!len) return 0;
    const uint32_t first = h + 0x48;
    w(h, 0) = len;
    w(h, 0xc) = first;
    w(first, 0) = 0;
    w(first, 8) = 0;
    w(first, 0xc) = 0;
    w(first, 4) = len - 0x68;
    w(h, static_cast<int>(len - 0x10)) = 0;
    w(h, static_cast<int>(len - 8)) = 0;
    w(h, static_cast<int>(len - 4)) = 0;
    w(h, static_cast<int>(len - 0xc)) = 1;
    w(h, 4) = h;
    w(h, 8) = len;
    w(h, 0x10) = g_10028878();
    w(h, 0x14) = g_1002887c();
    std::memcpy(ptr(h + 0x18), name, std::strlen(name) + 1);
    return h;
}
D3D_HOOK(0x10016460, heap_create_10016460, "8b 44 24 04 56 33 f6 3b c6");

// Gibt den Block p (Nutzzeiger, Kopf 0x10 Byte davor) frei und verschmilzt ihn mit freien Nachbarn.
// Blockkopf: +0 Heap bzw. nächster freier, +4 Größe | Bit 0 belegt, +8 voriger freier, +0xc vorheriger Block.
// Gibt 1 zurück, 0 bei Nullzeiger oder nicht auf 4 ausgerichtet.
// FUNCTION: D3D 0x10016620
int __cdecl heap_free_10016620(uint32_t p) {
    if ((p & 3) || !p) return 0;
    const uint32_t prev = w(p, -4);
    uint32_t blk = p - 0x10;
    const uint32_t size = w(blk, 4) & ~3u;
    const uint32_t heap = w(blk, 0);
    int merged = 0;
    w(blk, 4) = size;
    const uint32_t next = size + blk + 0x10;
    if (prev) {
        const uint32_t prev_size = w(prev, 4);
        if (!(prev_size & 1)) {
            merged = 1;
            w(prev, 4) = prev_size + size + 0x10;
            w(next, 0xc) = prev;
            blk = prev;
        }
    }
    if (!(*ptr(next + 4) & 1)) {
        if (w(next, 8)) {
            w(w(next, 8), 0) = w(next, 0);
        } else {
            w(heap, 0xc) = w(next, 0);
        }
        if (w(next, 0)) w(w(next, 0), 8) = w(next, 8);
        w(blk, 4) = w(blk, 4) + w(next, 4) + 0x10;
        w(next, static_cast<int>(w(next, 4) + 0x1c)) = blk;
    }
    if (!merged) {
        w(blk, 8) = 0;
        const uint32_t head = w(heap, 0xc);
        w(blk, 0) = head;
        if (head) w(head, 8) = blk;
        w(heap, 0xc) = blk;
    }
    return 1;
}
D3D_HOOK(0x10016620, heap_free_10016620, "8b 44 24 04 a8 03");

// Erster freier Block mit Größe >= (size+3)&~3 (first fit); ist er um mehr als 0x10 größer, wird der Rest als
// neuer freier Block vorn in die Freiliste gehängt. Größenfeld des belegten Blocks: Größe | [0x100bc410] | 1.
// Gibt den Nutzzeiger (Block + 0x10) zurück, 0 bei size 0 oder ohne passenden Block.
// FUNCTION: D3D 0x10016510
uint32_t __cdecl heap_alloc_10016510(uint32_t heap, uint32_t size) {
    if (!size) return 0;
    const uint32_t asize = (size + 3) & ~3u;
    const uint32_t need = asize + 0x10;
    uint32_t b = w(heap, 0xc);
    while (b && w(b, 4) < asize) b = w(b, 0);
    if (!b) return 0;
    if (w(b, 8)) {
        w(w(b, 8), 0) = w(b, 0);
    } else {
        w(heap, 0xc) = w(b, 0);
    }
    if (w(b, 0)) w(w(b, 0), 8) = w(b, 8);
    const uint32_t bsize = w(b, 4);
    if (bsize > need) {
        const uint32_t rest = b + need;
        w(b, 0) = heap;
        w(rest, 4) = bsize - need;
        w(b, 4) = g_heap_alloc_flags_100bc410() | asize | 1;
        w(rest, 0xc) = b;
        const uint32_t head = w(heap, 0xc);
        w(rest, 0) = head;
        if (head) w(head, 8) = rest;
        w(rest, 8) = 0;
        w(heap, 0xc) = rest;
        w(rest, static_cast<int>(w(rest, 4) + 0x1c)) = rest;
    } else {
        w(b, 0) = heap;
        w(b, 4) = bsize | (g_heap_alloc_flags_100bc410() | 1);
    }
    return b + 0x10;
}
D3D_HOOK(0x10016510, heap_alloc_10016510, "8b 44 24 08 56 85 c0 57");

// Quadrat um (node+0x14, node+0x18) mit halber Kantenlänge r = [[0x100bc458]+0x1db8] gegen den Punkt
// (0x100bc460, 0x100bc464): Summe der quadrierten Abstände außerhalb <= [0x100bc440] (oder NaN) -> 1, sonst 0.
// Zweck aus dem Rechenmuster geschlossen. Rechnung im naked Helfer.
// FUNCTION: D3D 0x10016880
int __cdecl square_circle_test_10016880(const uint8_t* node) {
    const float r = at<float>(ptr(g_100bc458()), 0x1db8);
    return square_circle_test_x87(at<float>(node, 0x14), at<float>(node, 0x18), r, g_100bc460(), g_100bc464(),
                                  g_float_zero_100231b0(), g_100bc440());
}
D3D_HOOK(0x10016880, square_circle_test_10016880, "83 ec 18 8b 44 24 1c");

// Füllt [obj+0x9c] Einträge zu 0x1c Byte in out: +4 Farbe aus [[obj+8]+0x48+i*4] (Flag 0x200) bzw. -1,
// +8..+0x10 Kopie von obj+0x20+i*0x1c, +0x14/+0x18 zwei floats, die um ein Rechteck laufen (Spiegelung über
// Flags 0x10/0x20). Summen im Register, 1:1 aus dem Maschinencode; schreibt in den eigenen Argumentplatz [esp+0x14].
// FUNCTION: D3D 0x100129d0
__declspec(naked) void __cdecl quad_fill_vertices_100129d0(uint8_t* /*obj*/, uint8_t* /*out*/) {
    __asm {
        push esi
        push edi
        mov edi, [esp + 0xc]
        mov esi, [edi + 8]
        mov eax, [esi + 8]
        mov edx, [esi + 0x10]
        test dl, 0x10
        fld dword ptr [eax + 0x28]
        fld dword ptr [eax + 0x2c]
        jz l_9f7
        fld st(1)
        fadd dword ptr [esi + 0x30]
        fxch st(2)
        fchs
        fxch st(2)
        jmp l_9fa
    l_9f7:
        fld dword ptr [esi + 0x30]
    l_9fa:
        test dl, 0x20
        jz l_a0c
        fld st(1)
        fadd dword ptr [esi + 0x34]
        fxch st(2)
        fchs
        fxch st(2)
        jmp l_a0f
    l_a0c:
        fld dword ptr [esi + 0x34]
    l_a0f:
        fld dword ptr [esi + 0x40]
        mov eax, [edi + 0x9c]
        xor ecx, ecx
        fchs
        fld dword ptr [esi + 0x44]
        test eax, eax
        fchs
        jbe l_ac8
        mov eax, edx
        mov edx, [esp + 0x10]
        and eax, 0x200
        push ebx
        push ebp
        mov [esp + 0x14], eax
        jmp l_a40
    l_a3c:
        mov eax, [esp + 0x14]
    l_a40:
        test eax, eax
        lea eax, [ecx * 8]
        jz l_a5a
        mov ebx, [esi + ecx * 4 + 0x48]
        sub eax, ecx
        shl eax, 2
        mov [eax + edx + 4], ebx
        jmp l_a67
    l_a5a:
        sub eax, ecx
        shl eax, 2
        mov dword ptr [eax + edx + 4], 0xffffffff
    l_a67:
        fld st(3)
        lea ebx, [eax + edi + 0x20]
        cmp ecx, 2
        fstp dword ptr [eax + edx + 0x14]
        fld st(2)
        fstp dword ptr [eax + edx + 0x18]
        mov ebp, [ebx]
        lea eax, [eax + edx + 8]
        mov [eax], ebp
        mov ebp, [ebx + 4]
        mov [eax + 4], ebp
        mov ebx, [ebx + 8]
        mov [eax + 8], ebx
        jnz l_a9c
        fxch st(5)
        fchs
        fxch st(5)
        fxch st(4)
        fchs
        fxch st(4)
    l_a9c:
        test cl, 1
        jz l_aaf
        fxch st(1)
        fchs
        fxch st(1)
        fxch st(3)
        fadd st, st(5)
        fxch st(3)
        jmp l_ab7
    l_aaf:
        fchs
        fxch st(2)
        fadd st, st(4)
        fxch st(2)
    l_ab7:
        mov eax, [edi + 0x9c]
        inc ecx
        cmp ecx, eax
        jb l_a3c
        pop ebp
        pop ebx
    l_ac8:
        fstp st(0)
        fstp st(0)
        fstp st(0)
        fstp st(0)
        fstp st(0)
        pop edi
        pop esi
        fstp st(0)
        ret
    }
}
D3D_HOOK(0x100129d0, quad_fill_vertices_100129d0, "56 57 8b 7c 24 0c");

// Lage der Box (box[0..5]: x0, y0, z0, x1, y1, z1) zur Ebene i (Normale 0x100baaec + i*12, Abstand
// 0x100bb16c[i]): 1 alle acht Ecken davor, 0 keine, -1 gemischt. Rechnung im naked Helfer.
// FUNCTION: D3D 0x10013ff0
int __cdecl box_plane_side_10013ff0(const float* box, int i) {
    return box_plane_side_x87(box, g_plane_normals_100baaec() + i * 3, g_plane_dists_100bb16c()[i]);
}
D3D_HOOK(0x10013ff0, box_plane_side_10013ff0, "83 ec 10 8b 44 24 18");

namespace {

uint32_t* up(uint32_t addr) {
    return reinterpret_cast<uint32_t*>(addr);
}
uint32_t u(const void* p) {
    return reinterpret_cast<uint32_t>(p);
}

uint32_t& g_100bc470() {
    return d3d::global<uint32_t>(0x100bc470);
}
uint32_t& g_plane_count_100baaac() {
    return d3d::global<uint32_t>(0x100baaac);
}
uint32_t& g_100bb21c() {
    return d3d::global<uint32_t>(0x100bb21c);
}
uint32_t& g_100bb220() {
    return d3d::global<uint32_t>(0x100bb220);
}
uint32_t& g_100bb224() {
    return d3d::global<uint32_t>(0x100bb224);
}

// COM-Methode ohne weitere Argumente über den Vtable-Offset off (__stdcall, this auf dem Stapel).
uint32_t com_call0(uint32_t obj, int off) {
    auto* vtbl = *reinterpret_cast<uint8_t**>(obj);
    return (*reinterpret_cast<uint32_t(__stdcall**)(uint32_t)>(vtbl + off))(obj);
}

// Rumpf von 0x10013570 1:1, die Absolutadressen durch Stapelargumente ersetzt. Nach sub esp,0x24 (L = esp):
// [L+0x28] node, [L+0x2c] out1, [L+0x30] out2 wie im Original, dazu [L+0x34] [0x100bb21c], [L+0x38] [0x100bb220],
// [L+0x3c] [0x100bb224], [L+0x40] [0x100d2400], [L+0x44] Adresse der Konstanten 0x100231b0 (0x10023208 = +0x58,
// double 0x10023210 = +0x60). Die Zugriffe darauf rechnen die jeweils gepushten Register und Argumente mit ein.
// EDX ist an allen eingefügten Stellen frei (wird im Original danach neu geladen oder nicht mehr gelesen).
__declspec(naked) void __cdecl terrain_node_metrics_x87(const uint8_t* /*node*/, float* /*out1*/, float* /*out2*/,
                                                        uint32_t, uint32_t, uint32_t, uint32_t, const float*) {
    __asm {
        sub esp, 0x24
        mov eax, dword ptr [esp + 0x34]
        mov ecx, dword ptr [esp + 0x38]
        mov dword ptr [esp + 0x4], eax
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [esp], ecx
        mov ecx, dword ptr [esp + 0x40]
        fld dword ptr [eax + 0x14]
        fadd dword ptr [ecx + 0x1db8]
        mov edx, dword ptr [esp + 0x3c]
        push ebx
        mov dword ptr [esp + 0x1c], edx
        mov edx, dword ptr [eax + 0x10]
        push esi
        push edi
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [eax + 0x18]
        fadd dword ptr [ecx + 0x1db8]
        mov dword ptr [esp + 0x28], edx
        fstp dword ptr [esp + 0x14]
        fld dword ptr [eax + 0x14]
        fsub dword ptr [ecx + 0x1db8]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [eax + 0x18]
        fsub dword ptr [ecx + 0x1db8]
        mov ecx, dword ptr [eax + 0xc]
        mov dword ptr [esp + 0x2c], ecx
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x10]
        fcomp dword ptr [esp + 0x20]
        fnstsw ax
        test ah, 0x1
        jz l_100136a1
        fld dword ptr [esp + 0xc]
        fcomp dword ptr [esp + 0x18]
        fnstsw ax
        test ah, 0x1
        jz l_1001363b
        mov eax, dword ptr [esp + 0x18]
        mov ecx, dword ptr [esp + 0x20]
        mov esi, dword ptr [esp + 0xc]
        mov edi, dword ptr [esp + 0x10]
        push eax
        push ecx
        push esi
        push edi
        call distance_2d_10013540
        mov edx, dword ptr [esp + 0x24]
        mov eax, dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x44]
        push edx
        push eax
        push esi
        push edi
        call distance_2d_10013540
        fstp dword ptr [esp + 0x30]
        add esp, 0x20
        jmp l_10013810
    l_1001363b:
        fld dword ptr [esp + 0xc]
        fcomp dword ptr [esp + 0x14]
        fnstsw ax
        test ah, 0x41
        jnz l_10013684
        mov ecx, dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x20]
        mov esi, dword ptr [esp + 0xc]
        mov edi, dword ptr [esp + 0x10]
        push ecx
        push edx
        push esi
        push edi
        call distance_2d_10013540
        mov eax, dword ptr [esp + 0x28]
        mov ecx, dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x44]
        push eax
        push ecx
        push esi
        push edi
        call distance_2d_10013540
        fstp dword ptr [esp + 0x30]
        add esp, 0x20
        jmp l_10013810
    l_10013684:
        fld dword ptr [esp + 0x20]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x1c]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x10]
        jmp l_10013810
    l_100136a1:
        fld dword ptr [esp + 0x10]
        fcomp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0xc]
        fnstsw ax
        fcomp dword ptr [esp + 0x14]
        test ah, 0x41
        fnstsw ax
        jnz l_10013763
        test ah, 0x41
        jnz l_100136fd
        mov edx, dword ptr [esp + 0x14]
        mov eax, dword ptr [esp + 0x1c]
        mov esi, dword ptr [esp + 0xc]
        mov edi, dword ptr [esp + 0x10]
        push edx
        push eax
        push esi
        push edi
        call distance_2d_10013540
        mov ecx, dword ptr [esp + 0x28]
        mov edx, dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x44]
        push ecx
        push edx
        push esi
        push edi
        call distance_2d_10013540
        fstp dword ptr [esp + 0x30]
        add esp, 0x20
        jmp l_10013810
    l_100136fd:
        fld dword ptr [esp + 0xc]
        fcomp dword ptr [esp + 0x18]
        fnstsw ax
        test ah, 0x1
        jz l_10013746
        mov eax, dword ptr [esp + 0x18]
        mov ecx, dword ptr [esp + 0x1c]
        mov esi, dword ptr [esp + 0xc]
        mov edi, dword ptr [esp + 0x10]
        push eax
        push ecx
        push esi
        push edi
        call distance_2d_10013540
        mov edx, dword ptr [esp + 0x24]
        mov eax, dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x44]
        push edx
        push eax
        push esi
        push edi
        call distance_2d_10013540
        fstp dword ptr [esp + 0x30]
        add esp, 0x20
        jmp l_10013810
    l_10013746:
        fld dword ptr [esp + 0x10]
        fsub dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x10]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x10]
        jmp l_10013810
    l_10013763:
        fld dword ptr [esp + 0xc]
        test ah, 0x41
        jnz l_10013785
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esp + 0xc]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x10]
        jmp l_10013810
    l_10013785:
        fcomp dword ptr [esp + 0x18]
        fnstsw ax
        test ah, 0x1
        jz l_100137aa
        fld dword ptr [esp + 0x18]
        fsub dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x14]
        fsub dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0x10]
        jmp l_10013810
    l_100137aa:
        fld dword ptr [esp + 0x1c]
        fsub dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x10]
        fsub dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x34], 0x0
        fstp dword ptr [esp + 0x20]
        fcom dword ptr [esp + 0x20]
        fnstsw ax
        test ah, 0x41
        jz l_100137d7
        fstp st(0)
        fld dword ptr [esp + 0x20]
    l_100137d7:
        fld dword ptr [esp + 0x14]
        fsub dword ptr [esp + 0xc]
        fld dword ptr [esp + 0xc]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x20]
        fcom dword ptr [esp + 0x20]
        fnstsw ax
        test ah, 0x41
        jz l_100137fc
        fstp st(0)
        fld dword ptr [esp + 0x20]
    l_100137fc:
        fld st(0)
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fsqrt
        fstp dword ptr [esp + 0x10]
        fstp st(0)
        fstp st(0)
    l_10013810:
        mov esi, dword ptr [esp + 0x2c]
        mov edi, dword ptr [esp + 0x24]
        mov ebx, dword ptr [esp + 0x28]
        push esi
        push edi
        push ebx
        call clamp_float_10013510
        fsubr dword ptr [esp + 0x30]
        add esp, 0xc
        mov edx, dword ptr [esp + 0x50]
        fcomp dword ptr [edx]
        push esi
        push edi
        push ebx
        fnstsw ax
        test ah, 0x1
        jnz l_10013849
        call clamp_float_10013510
        fsubr dword ptr [esp + 0x30]
        add esp, 0xc
        jmp l_10013857
    l_10013849:
        call clamp_float_10013510
        fsubr dword ptr [esp + 0x30]
        add esp, 0xc
        fchs
    l_10013857:
        mov ecx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x20]
        push ecx
        push edx
        push eax
        call clamp_float_10013510
        mov edx, dword ptr [esp + 0x5c]
        fcom dword ptr [edx]
        add esp, 0xc
        pop edi
        pop esi
        fnstsw ax
        pop ebx
        test ah, 0x40
        jz l_10013890
        mov ecx, dword ptr [esp + 0x2c]
        fstp st(0)
        mov dword ptr [ecx], 0x0
        jmp l_100138b4
    l_10013890:
        fld st(0)
        fmul st, st(1)
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        mov ecx, dword ptr [esp + 0x40]
        faddp st(1), st
        fmul dword ptr [ecx + 0x1dd4]
        mov ecx, dword ptr [esp + 0x2c]
        fdiv st, st(1)
        fstp dword ptr [ecx]
        fstp st(0)
    l_100138b4:
        fld dword ptr [ecx]
        mov edx, dword ptr [esp + 0x44]
        fcomp qword ptr [edx + 0x60]
        fnstsw ax
        test ah, 0x41
        jnz l_100138c9
        mov dword ptr [ecx], 0x41a00000
    l_100138c9:
        fld dword ptr [esp + 0x18]
        fsub dword ptr [esp + 0x1c]
        fcom dword ptr [edx]
        fld st(0)
        fnstsw ax
        test ah, 0x1
        jz l_100138e2
        fchs
    l_100138e2:
        fld dword ptr [esp + 0x18]
        fsub dword ptr [esp + 0x20]
        fcom dword ptr [edx]
        fst dword ptr [esp + 0x2c]
        fnstsw ax
        test ah, 0x1
        jz l_100138fd
        fchs
    l_100138fd:
        fxch st(1)
        fcomp st(1)
        fnstsw ax
        test ah, 0x41
        fstp st(0)
        jnz l_10013919
        fcom dword ptr [edx]
        fnstsw ax
        test ah, 0x1
        jz l_10013932
        jmp l_10013930
    l_10013919:
        fstp st(0)
        fld dword ptr [esp + 0x2c]
        fcomp dword ptr [edx]
        fld dword ptr [esp + 0x2c]
        fnstsw ax
        test ah, 0x1
        jz l_10013932
    l_10013930:
        fchs
    l_10013932:
        fld dword ptr [esp + 0x28]
        fcomp dword ptr [edx]
        fnstsw ax
        test ah, 0x40
        jz l_1001394d
        fstp st(0)
        fld dword ptr [edx + 0x58]
        jmp l_10013984
    l_1001394d:
        fld st(0)
        fmulp st(1), st
        fld dword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x28]
        fadd st, st(1)
        fdiv dword ptr [esp + 0x28]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x4]
        fmul dword ptr [esp + 0x4]
        faddp st(1), st
        fdiv dword ptr [esp + 0x4]
        fld dword ptr [esp + 0x2c]
        fcomp st(1)
        fnstsw ax
        test ah, 0x41
        jnz l_10013984
        fstp st(0)
        fld dword ptr [esp + 0x2c]
    l_10013984:
        mov edx, dword ptr [esp + 0x40]
        mov ecx, dword ptr [esp + 0x30]
        fmul dword ptr [edx + 0x1dd4]
        fld st(0)
        fstp dword ptr [ecx]
        mov edx, dword ptr [esp + 0x44]
        fcomp qword ptr [edx + 0x60]
        fnstsw ax
        test ah, 0x41
        jnz l_100139ab
        mov dword ptr [ecx], 0x41a00000
    l_100139ab:
        add esp, 0x24
        ret
    }
}

}  // namespace

// Verwaltungsaufwand eines Heaps: 2 * [0x10016820] (Blockköpfe) + 0x48 (Heapkopf) = 0x68, passt zu len - 0x68 in
// heap_create 0x10016460. Zweck daraus geschlossen.
// FUNCTION: D3D 0x10016830
int __cdecl heap_overhead_10016830() {
    return return_0x10_10016820() * 2 + 0x48;
}
D3D_HOOK(0x10016830, heap_overhead_10016830, "e8 eb ff ff ff 8d 44 00 48");

// Löst node aus seiner Liste (ohne ihn auf sich zeigen zu lassen) und gibt ihn frei; Ergebnis von heap_free.
// FUNCTION: D3D 0x10015ee0
int __cdecl list_remove_free_10015ee0(uint32_t* node) {
    w(node[0], 4) = node[1];
    w(node[1], 0) = node[0];
    return heap_free_10016620(u(node));
}
D3D_HOOK(0x10015ee0, list_remove_free_10015ee0, "8b 44 24 04 50 8b 08");

// Gibt node an die Freiliste obj+0x128 zurück (vorn eingehängt). Gegenstück zu 0x10016cb0.
// FUNCTION: D3D 0x10016d00
int __cdecl pool_release_node_10016d00(uint8_t* obj, uint32_t* node) {
    list_unlink_10015f00(node);
    return list_push_front_10015f90(reinterpret_cast<uint32_t*>(obj + 0x128), node);
}
D3D_HOOK(0x10016d00, pool_release_node_10016d00, "56 8b 74 24 0c 56");

// Gibt alle Knoten der Liste frei (bricht ab, sobald heap_free nicht 1 liefert) und leert den Kopf.
// Gibt das letzte Ergebnis von heap_free zurück, 1 bei leerer Liste (EAX beim RET).
// FUNCTION: D3D 0x10015e70
int __cdecl list_free_all_10015e70(uint32_t* head) {
    int r = 1;
    uint32_t n = head[0];
    while (n != u(head) && r == 1) {
        const uint32_t cur = n;
        n = w(cur, 0);
        r = heap_free_10016620(cur);
    }
    head[1] = u(head);
    head[0] = u(head);
    return r;
}
D3D_HOOK(0x10015e70, list_free_all_10015e70, "56 57 8b 7c 24 0c");

// heap_alloc und (size + 3) / 4 Worte nullen; gibt den Block zurück (0 ohne Speicher).
// FUNCTION: D3D 0x100165e0
uint32_t __cdecl heap_alloc_zeroed_100165e0(uint32_t heap, uint32_t size) {
    const uint32_t p = heap_alloc_10016510(heap, size);
    if (p) {
        const uint32_t n = (size + 3) >> 2;
        for (uint32_t i = 0; i < n; ++i) up(p)[i] = 0;
    }
    return p;
}
D3D_HOOK(0x100165e0, heap_alloc_zeroed_100165e0, "8b 44 24 04 56 8b 74 24 0c");

// Knoten aus der Freiliste [0x100bc458]+0x1dfc holen (ausgehängt), sonst 0x18 Byte aus dem Heap [0x100bc470].
// FUNCTION: D3D 0x10016840
uint32_t __cdecl node_acquire_10016840() {
    const uint32_t n = list_first_10015fd0(up(g_100bc458() + 0x1dfc));
    if (!n) return heap_alloc_10016510(g_100bc470(), 0x18);
    list_unlink_10015f00(up(n));
    return n;
}
D3D_HOOK(0x10016840, node_acquire_10016840, "a1 58 c4 0b 10 56");

// Knoten aus der Freiliste obj+0x128 holen, sonst 0xe0c Byte aus dem Heap [obj+0x100]; +8 = 0, ans Ende von head.
// Gibt den Knoten zurück, 0 ohne Speicher.
// FUNCTION: D3D 0x10016cb0
uint32_t __cdecl pool_acquire_node_10016cb0(uint8_t* obj, uint32_t* head) {
    uint32_t n = list_pop_front_10015fb0(reinterpret_cast<uint32_t*>(obj + 0x128));
    if (!n) {
        n = heap_alloc_10016510(at(obj, 0x100), 0xe0c);
        if (!n) return 0;
    }
    w(n, 8) = 0;
    list_push_back_10015ec0(head, up(n));
    return n;
}
D3D_HOOK(0x10016cb0, pool_acquire_node_10016cb0, "56 57 8b 7c 24 0c");

// Fügt node vor dem ersten Knoten mit größerem Feld +8 (vorzeichenlos) ein, sonst ans Ende. 0 bei Nullzeiger,
// sonst Ergebnis von list_push_back.
// FUNCTION: D3D 0x10015f20
int __cdecl list_insert_sorted_10015f20(uint32_t* head, uint32_t* node) {
    if (!head || !node) return 0;
    uint32_t p = list_first_10015fd0(head);
    if (p) {
        for (;;) {
            if (w(p, 8) > node[2]) return list_push_back_10015ec0(up(p), node);
            p = list_next_10015ea0(u(head), up(p));
            if (!p) return list_push_back_10015ec0(head, node);
        }
    }
    return list_push_back_10015ec0(head, node);
}
D3D_HOOK(0x10015f20, list_insert_sorted_10015f20, "56 8b 74 24 08 33 c0");

// Normiert v (3 floats) mit [0x100231b4] / Länge, Länge aus 0x10015d20 kommt in ST0 zurück; ist |v|² gleich
// [0x100231b0] (oder NaN), bleibt v und |v|² (als float) kommt zurück. 1:1 aus dem Maschinencode, schreibt |v|² wie
// das Original in den eigenen Argumentplatz; [0x100231b4] liegt während des Aufrufs auf dem Stapel.
// FUNCTION: D3D 0x10015d40
__declspec(naked) double __cdecl vec3_normalize_10015d40(float* /*v*/) {
    __asm {
        push esi
        mov esi, [esp + 8]
        fld dword ptr [esi + 8]
        fld dword ptr [esi + 4]
        fld dword ptr [esi]
        fld st(0)
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fstp dword ptr [esp + 8]
        fstp st(0)
        fstp st(0)
        fstp st(0)
        call consts_100231b0
        mov ecx, eax
        fld dword ptr [esp + 8]
        fcomp dword ptr [ecx]
        fnstsw ax
        test ah, 0x40
        jnz ret_len
        push dword ptr [ecx + 4]
        mov eax, [esp + 0xc]
        push eax
        call sqrt_or_default_10015d20
        add esp, 4
        fld st(0)
        fdivr dword ptr [esp]
        fld st(0)
        fmul dword ptr [esi]
        fstp dword ptr [esi]
        fld st(0)
        fmul dword ptr [esi + 4]
        fstp dword ptr [esi + 4]
        fmul dword ptr [esi + 8]
        fstp dword ptr [esi + 8]
        add esp, 4
        pop esi
        ret
    ret_len:
        fld dword ptr [esp + 8]
        pop esi
        ret
    }
}
D3D_HOOK(0x10015d40, vec3_normalize_10015d40, "56 8b 74 24 08 d9 46 08");

// Hängt alle Knoten der Liste obj+8 (Verkettung an Knoten+8) aus ihrer Liste an Knoten+0 und gibt sie an die
// Freiliste [0x100bc458]+0x1dfc zurück; wird die Liste an [Knoten+0x14]+0x64 leer, Bit 0x40 in [Knoten+0x14]+0x44
// löschen. Danach obj+8 leeren; gibt das Ergebnis von list_init zurück.
// FUNCTION: D3D 0x100169c0
int __cdecl node_list_release_all_100169c0(uint8_t* obj) {
    uint32_t* head = reinterpret_cast<uint32_t*>(obj + 8);
    for (uint32_t p = list_first_10015fd0(head); p; p = list_next_10015ea0(u(head), up(p))) {
        uint32_t* n = up(p - 8);
        list_unlink_10015f00(n);
        list_push_back_10015ec0(up(g_100bc458() + 0x1dfc), n);
        if (list_is_empty_10015ff0(up(n[5] + 0x64))) at(ptr(n[5]), 0x44) &= ~0x40u;
    }
    return list_init_10015e50(head);
}
D3D_HOOK(0x100169c0, node_list_release_all_100169c0, "8b 44 24 04 53 57");

// Prüft box gegen die Ebenen i < [0x100baaac], deren Bit in mask gesetzt ist (0x10013ff0): keine Ecke davor -> 0
// zurück, node bleibt draußen; ganz davor -> Bit in mask löschen. Sonst node+0x48 = Restmaske, node+0x44 |= 0x10,
// node ans Ende der Liste [0x100d2400]+0x1ddc (Rückgabe 1). Sichtbarkeitstest, Zweck aus dem Muster geschlossen.
// FUNCTION: D3D 0x100141a0
int __cdecl node_cull_planes_100141a0(uint8_t* node, const float* box, uint32_t mask) {
    uint32_t result = mask;
    uint32_t bits = mask;
    uint32_t bit = 1;
    for (uint32_t i = 0; i < g_plane_count_100baaac(); ++i) {
        if (bits & 1) {
            const int r = box_plane_side_10013ff0(box, static_cast<int>(i));
            if (r == 0) return 0;
            if (r == 1) result ^= bit;
        }
        bit <<= 1;
        bits >>= 1;
    }
    at(node, 0x48) = result;
    at(node, 0x44) |= 0x10;
    return list_push_back_10015ec0(up(g_100d2400() + 0x1ddc), reinterpret_cast<uint32_t*>(node));
}
D3D_HOOK(0x100141a0, node_cull_planes_100141a0, "a1 ac aa 0b 10 53");

// Alle Gruppen der Liste obj+0x8000 nach obj+0x8008 umhängen; von jeder Gruppe die Einträge der Liste Gruppe+8
// aushängen, ihren Tabellenplatz [Eintrag+0x34] freigeben (0x10011120), +0x34 = 0, Eintrag freigeben.
// Danach obj+0x8014 = 1. EAX beim RET: 0 (letztes list_first), ohne obj nicht gesetzt.
// FUNCTION: D3D 0x10011160
int __cdecl slot_groups_release_all_10011160(uint8_t* obj) {
    if (!obj) return 0;
    uint32_t* groups = reinterpret_cast<uint32_t*>(obj + 0x8000);
    uint32_t g;
    while ((g = list_first_10015fd0(groups)) != 0) {
        list_unlink_10015f00(up(g));
        list_push_back_10015ec0(reinterpret_cast<uint32_t*>(obj + 0x8008), up(g));
        uint32_t* items = up(g + 8);
        uint32_t e;
        while ((e = list_first_10015fd0(items)) != 0) {
            list_unlink_10015f00(up(e));
            slot_release_com_10011120(obj, static_cast<int>(w(e, 0x34)));
            w(e, 0x34) = 0;
            heap_free_10016620(e);
        }
    }
    at(obj, 0x8014) = 1;
    return 0;
}
D3D_HOOK(0x10011160, slot_groups_release_all_10011160, "53 8b 5c 24 08 55");

// Für jeden Knoten der Liste [s+4]+0x58: Oberfläche [Tabelle + [Knoten+0x30]*12 + 8] mit Tabelle
// [[[[s+8]+0x74]+8]+0x178]+0x8018; IsLost (Vtable +0x60) == DDERR_SURFACELOST -> Restore (+0x6c), dann Blt (+0x14)
// mit DDBLT_COLORFILL (0x400) und Farbe 0. Gibt immer 0 zurück. Das Original setzt in der DDBLTFX nur dwSize und
// dwFillColor (Rest Stapelinhalt), hier ist der Rest 0.
// FUNCTION: D3D 0x10015860
int __cdecl stream_surfaces_restore_clear_10015860(uint8_t* s) {
    const uint32_t owner = w(w(at(s, 8), 0x74), 8);
    uint32_t p = list_first_10015fd0(up(at(s, 4) + 0x58));
    if (!p) return 0;
    do {
        const uint32_t entry = w(w(owner, 0x178), 0x8018) + w(p, 0x30) * 12;
        if (w(entry, 8)) {
            if (com_call0(w(entry, 8), 0x60) == 0x887601c2u) com_call0(w(entry, 8), 0x6c);
            const uint32_t surf = w(entry, 8);
            uint32_t fx[25] = {};
            fx[0] = 0x64;
            fx[0x50 / 4] = 0;
            auto* vtbl = *reinterpret_cast<uint8_t**>(surf);
            using Blt = uint32_t(__stdcall*)(uint32_t, void*, uint32_t, void*, uint32_t, void*);
            (*reinterpret_cast<Blt*>(vtbl + 0x14))(surf, nullptr, 0, nullptr, 0x400, fx);
        }
        p = list_next_10015ea0(at(s, 4) + 0x58, up(p));
    } while (p);
    return 0;
}
D3D_HOOK(0x10015860, stream_surfaces_restore_clear_10015860, "83 ec 64 53 55 8b 6c 24 70");

// realloc im Heap von 0x10016510: 0 bei p == 0; size == 0 gibt p frei (Rückgabe 0); passt die neue Größe
// ((size+3)&~3) in den Block, p zurück. Sonst den freien Folgeblock anhängen (Rest > 0x10 wird neuer freier Block
// vorn in der Freiliste) oder neu belegen, kopieren und p freigeben. Der Zuwachs wird genullt.
// FUNCTION: D3D 0x100166d0
uint32_t __cdecl heap_realloc_100166d0(uint32_t p, uint32_t size) {
    if (!p) return 0;
    if (!size) {
        heap_free_10016620(p);
        return 0;
    }
    const uint32_t blk = p - 0x10;
    const uint32_t old_size = w(blk, 4) & ~3u;
    const uint32_t new_size = (size + 3) & ~3u;
    if (old_size >= new_size) return p;
    const uint32_t next = old_size + blk + 0x10;
    const uint32_t next_size = w(next, 4);
    const uint32_t heap = w(blk, 0);
    if (!(next_size & 1)) {
        const uint32_t total = next_size + old_size + 0x10;
        if (total >= new_size) {
            const uint32_t prev_free = w(next, 8);
            if (prev_free) {
                w(prev_free, 0) = w(next, 0);
            } else {
                w(heap, 0xc) = w(next, 0);
            }
            if (w(next, 0)) w(w(next, 0), 8) = w(next, 8);
            if (total - new_size > 0x10) {
                const uint32_t rest = blk + new_size + 0x10;
                w(rest, 4) = next_size - new_size + old_size;
                w(blk, 4) = g_heap_alloc_flags_100bc410() | new_size | 1;
                w(rest, 0xc) = blk;
                const uint32_t head = w(heap, 0xc);
                w(rest, 0) = head;
                if (head) w(head, 8) = rest;
                w(rest, 8) = 0;
                w(heap, 0xc) = rest;
                w(rest, static_cast<int>(w(rest, 4) + 0x1c)) = rest;
            } else {
                w(next, static_cast<int>(next_size + 0x1c)) = blk;
                w(blk, 4) = w(blk, 4) + next_size + 0x10;
            }
            mem_fill_100163b0(ptr(p + old_size), 0, static_cast<int>(new_size - old_size));
            return p;
        }
    }
    const uint32_t q = heap_alloc_10016510(heap, new_size);
    mem_copy_backward_10016360(ptr(q), ptr(p), static_cast<int>(old_size));
    mem_fill_100163b0(ptr(q + old_size), 0, static_cast<int>(new_size - old_size));
    heap_free_10016620(p);
    return q;
}
D3D_HOOK(0x100166d0, heap_realloc_100166d0, "53 55 8b 6c 24 0c");

// Aus Knoten (+0xc, +0x10: y-Bereich, +0x14/+0x18: Mitte, halbe Kante [[0x100d2400]+0x1db8]) und dem Punkt
// 0x100bb21c/0x100bb220/0x100bb224 zwei Werte (Faktor [[0x100d2400]+0x1dd4], über [0x10023210] -> 20.0) nach
// out1/out2. Bedeutung nicht belegt (Aufrufer SPPD_TERRAIN_RenderTerrainDataSetup). Rechnung im naked Helfer.
// FUNCTION: D3D 0x10013570
void __cdecl terrain_node_metrics_10013570(const uint8_t* node, float* out1, float* out2) {
    terrain_node_metrics_x87(node, out1, out2, g_100bb21c(), g_100bb220(), g_100bb224(), g_100d2400(),
                             consts_100231b0());
}
D3D_HOOK(0x10013570, terrain_node_metrics_10013570, "83 ec 24 a1 1c b2 0b 10");

namespace {

uint32_t& g_debug_enabled_100bc404() {
    return d3d::global<uint32_t>(0x100bc404);
}
uint32_t& g_log_file_100bc408() {
    return d3d::global<uint32_t>(0x100bc408);
}
char* g_log_path_100bc300() {
    return &d3d::global<char>(0x100bc300);
}
const char* g_log_open_mode_1002886c() {
    return &d3d::global<char>(0x1002886c);
}
const char* g_str_log_file_error_1002885c() {
    return &d3d::global<char>(0x1002885c);
}
const char* g_str_unable_to_create_logfile_1002883c() {
    return &d3d::global<char>(0x1002883c);
}
const char* g_str_btlog_10028830() {
    return &d3d::global<char>(0x10028830);
}
const char* g_log_ext_10028838() {
    return &d3d::global<char>(0x10028838);
}
const char* g_str_debug_message_10028820() {
    return &d3d::global<char>(0x10028820);
}
uint32_t& g_100bc428() {
    return d3d::global<uint32_t>(0x100bc428);
}
uint32_t& g_100bc42c() {
    return d3d::global<uint32_t>(0x100bc42c);
}
uint32_t& g_100bc468() {
    return d3d::global<uint32_t>(0x100bc468);
}
uint32_t& g_100bb3b8() {
    return d3d::global<uint32_t>(0x100bb3b8);
}
uint32_t& g_100bc250() {
    return d3d::global<uint32_t>(0x100bc250);
}
uint32_t& g_100bbe40() {
    return d3d::global<uint32_t>(0x100bbe40);
}
uint32_t& g_100bbc78() {
    return d3d::global<uint32_t>(0x100bbc78);
}
uint16_t& g_100bbc7c() {
    return d3d::global<uint16_t>(0x100bbc7c);
}
uint32_t& g_100bbc8c() {
    return d3d::global<uint32_t>(0x100bbc8c);
}
uint16_t& g_100bbc98() {
    return d3d::global<uint16_t>(0x100bbc98);
}
uint32_t& g_100bbca0() {
    return d3d::global<uint32_t>(0x100bbca0);
}
uint32_t& g_100bbe50() {
    return d3d::global<uint32_t>(0x100bbe50);
}
uint16_t& g_100bbe54() {
    return d3d::global<uint16_t>(0x100bbe54);
}
uint32_t& g_100bbffc() {
    return d3d::global<uint32_t>(0x100bbffc);
}
uint16_t& g_100bc094() {
    return d3d::global<uint16_t>(0x100bc094);
}
uint32_t& g_100bc09c() {
    return d3d::global<uint32_t>(0x100bc09c);
}
uint32_t& g_100bc238() {
    return d3d::global<uint32_t>(0x100bc238);
}
uint32_t& g_100bbe48() {
    return d3d::global<uint32_t>(0x100bbe48);
}
uint32_t& g_100bbc88() {
    return d3d::global<uint32_t>(0x100bbc88);
}
uint32_t& g_100bbc80() {
    return d3d::global<uint32_t>(0x100bbc80);
}
uint32_t& g_100bbc90() {
    return d3d::global<uint32_t>(0x100bbc90);
}
uint16_t& g_100bb3c0() {
    return d3d::global<uint16_t>(0x100bb3c0);
}
float& g_100231bc() {
    return d3d::global<float>(0x100231bc);
}

// 0x10018a43 dem Code nach CRT free, 0x10018852/0x1001834e fflush/fclose, 0x100183c4 fopen, 0x1001895f fprintf,
// 0x10017460 _vsnprintf, 0x1001883b abort (vgl. src/re/game/btlog.cpp); nicht von Function ID benannt.
auto fn_10018a43() {
    return d3d::orig<int __cdecl(void*)>(0x10018a43);
}
auto crt_malloc_10018991() {
    return d3d::orig<void* __cdecl(uint32_t)>(0x10018991);
}
auto crt_fprintf_1001895f() {
    return d3d::orig<int __cdecl(uint32_t, const char*)>(0x1001895f);
}
auto crt_fflush_10018852() {
    return d3d::orig<int __cdecl(uint32_t)>(0x10018852);
}
auto crt_fclose_1001834e() {
    return d3d::orig<int __cdecl(uint32_t)>(0x1001834e);
}
auto crt_fopen_100183c4() {
    return d3d::orig<uint32_t __cdecl(const char*, const char*)>(0x100183c4);
}
auto format_static_100173e0() {
    return d3d::orig<const char* __cdecl(const char*, const char*)>(0x100173e0);
}
auto get_dword_100bdab8_100173d0() {
    return d3d::orig<uint32_t __cdecl()>(0x100173d0);
}
auto crt_vsnprintf_10017460() {
    return d3d::orig<int __cdecl(char*, uint32_t, const char*, va_list)>(0x10017460);
}
auto fn_1001883b() {
    return d3d::orig<void __cdecl()>(0x1001883b);
}
auto crt_splitpath_10017b7f() {
    return d3d::orig<void __cdecl(const char*, char*, char*, char*, char*)>(0x10017b7f);
}
auto crt_makepath_10017aee() {
    return d3d::orig<void __cdecl(char*, const char*, const char*, const char*, const char*)>(0x10017aee);
}
auto crt_enter_critsec_100173b0() {
    return d3d::orig<int __cdecl(uint32_t)>(0x100173b0);
}
auto crt_leave_critsec_100173c0() {
    return d3d::orig<int __cdecl(uint32_t)>(0x100173c0);
}
auto crt_delete_critsec_10017390() {
    return d3d::orig<int __cdecl(uint32_t)>(0x10017390);
}
auto fn_10015040() {
    return d3d::orig<DWORD __stdcall(void*)>(0x10015040);
}
auto list_drain_10017200() {
    return d3d::orig<int __cdecl(uint32_t, uint32_t)>(0x10017200);
}
// hooked_X: Aufruf über die Originaladresse, landet über den Hook im Nachbau X (bei STTA_D3D_OFF im Original).
auto hooked_patch_emit_node_10012ae0() {
    return d3d::orig<int __cdecl(uint32_t)>(0x10012ae0);
}
auto node_detach_10017230() {
    return d3d::orig<int __cdecl(uint32_t, uint32_t)>(0x10017230);
}
auto hooked_node_draw_triangles_10013300() {
    return d3d::orig<int __cdecl(uint32_t, int, uint32_t)>(0x10013300);
}
auto hooked_terrain_cell_update_10013c00() {
    return d3d::orig<uint32_t __cdecl(uint32_t, int, uint32_t)>(0x10013c00);
}
auto hooked_terrain_cell_propagate_100139b0() {
    return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(0x100139b0);
}
auto terrain_tree_cull_10014430() {
    return d3d::orig<uint32_t __cdecl(uint32_t, float*, uint32_t)>(0x10014430);
}
auto patch_tri_emit_projected_10011f10() {
    return d3d::orig<uint32_t __cdecl(int, uint32_t)>(0x10011f10);
}
auto hooked_patch_edge_subdivide_10012630() {
    return d3d::orig<uint32_t __cdecl(int, uint32_t, uint32_t, int)>(0x10012630);
}
auto hooked_patch_vertex_plane_10012d10() {
    return d3d::orig<uint32_t __cdecl(int, uint32_t)>(0x10012d10);
}
auto hooked_patch_edge_subdivide_alt_10013130() {
    return d3d::orig<uint32_t __cdecl(int, uint32_t, uint32_t, int)>(0x10013130);
}
auto hooked_sphere_cells_link_10016a30() {
    return d3d::orig<uint32_t __cdecl()>(0x10016a30);
}

// COM-Methode mit einem bzw. vier Argumenten über den Vtable-Offset off (__stdcall, this auf dem Stapel).
uint32_t com_call1(uint32_t obj, int off, uint32_t a) {
    auto* vtbl = *reinterpret_cast<uint8_t**>(obj);
    return (*reinterpret_cast<uint32_t(__stdcall**)(uint32_t, uint32_t)>(vtbl + off))(obj, a);
}
uint32_t com_call4(uint32_t obj, int off, uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    auto* vtbl = *reinterpret_cast<uint8_t**>(obj);
    using F = uint32_t(__stdcall*)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
    return (*reinterpret_cast<F*>(vtbl + off))(obj, a, b, c, d);
}

// FLD float, Abschneiden wie __ftol (Rundungsmodus kurz auf "chop", FISTP qword); unteres Dword.
__declspec(naked) uint32_t __cdecl x87_ftol_low(float /*x*/) {
    __asm {
        fld dword ptr [esp + 4]
        sub esp, 0xc
        fnstcw word ptr [esp]
        mov ax, word ptr [esp]
        or ah, 0xc
        mov word ptr [esp + 2], ax
        fldcw word ptr [esp + 2]
        fistp qword ptr [esp + 4]
        fldcw word ptr [esp]
        mov eax, [esp + 4]
        add esp, 0xc
        ret
    }
}

// FILD qword a, FILD qword b, FMULP, FMUL float *k, dann wie __ftol abgeschnitten; unteres Dword (0x10015ae0).
__declspec(naked) uint32_t __cdecl x87_mul_mul_ftol_low(uint32_t /*a*/, uint32_t /*b*/, const float* /*k*/) {
    __asm {
        push 0
        push dword ptr [esp + 8]
        fild qword ptr [esp]
        mov eax, [esp + 0x10]
        mov [esp], eax
        fild qword ptr [esp]
        fmulp st(1), st
        mov eax, [esp + 0x14]
        fmul dword ptr [eax]
        sub esp, 4
        fnstcw word ptr [esp]
        mov ax, word ptr [esp]
        or ah, 0xc
        mov word ptr [esp + 2], ax
        fldcw word ptr [esp + 2]
        fistp qword ptr [esp + 4]
        fldcw word ptr [esp]
        mov eax, [esp + 4]
        add esp, 0xc
        ret
    }
}

// r * r im Register, als float gespeichert; Bitmuster (0x10016b90).
__declspec(naked) uint32_t __cdecl x87_square_bits(float /*r*/) {
    __asm {
        fld dword ptr [esp + 4]
        fld st(0)
        fmul st, st(1)
        fstp dword ptr [esp + 4]
        fstp st(0)
        mov eax, [esp + 4]
        ret
    }
}

// Ebenentest aus der Schleife von 0x10016b90: e zeigt auf den Ebenenpunkt + 4 (Punkt e-4..e+4, Normale
// e-0x484..e-0x47c), Kugel s+0x28..0x30 mit Radius s+0x70. 1 wenn Abstand + Radius < *zero (oder NaN).
__declspec(naked) int __cdecl sphere_plane_behind_x87(const uint8_t* /*s*/, const uint8_t* /*e*/,
                                                      const float* /*zero*/) {
    __asm {
        mov edx, [esp + 4]
        mov ecx, [esp + 8]
        mov eax, [esp + 0xc]
        fld dword ptr [edx + 0x28]
        fsub dword ptr [ecx - 4]
        fld dword ptr [edx + 0x2c]
        fsub dword ptr [ecx]
        fld dword ptr [edx + 0x30]
        fsub dword ptr [ecx + 4]
        fmul dword ptr [ecx - 0x47c]
        fxch st(1)
        fmul dword ptr [ecx - 0x480]
        faddp st(1), st
        fxch st(1)
        fmul dword ptr [ecx - 0x484]
        faddp st(1), st
        fadd dword ptr [edx + 0x70]
        fcomp dword ptr [eax]
        fnstsw ax
        test ah, 1
        jnz behind
        xor eax, eax
        ret
    behind:
        mov eax, 1
        ret
    }
}

// Box aus 0x100148e0: q = t+0x1dbc (2 floats), c = [t+0x18] (4 floats), p = Punkt 0x100bb274 (3 floats).
// out = {q0-p0, q1-p1, c0-p2, c2+q0-p0, c3+q1-p1, c1-p2}, jede Kette im Register, als float gespeichert.
__declspec(naked) void __cdecl box_relative_x87(const float* /*q*/, const float* /*c*/, const float* /*p*/,
                                                float* /*out*/) {
    __asm {
        push esi
        mov eax, [esp + 8]
        mov ecx, [esp + 0xc]
        mov edx, [esp + 0x10]
        mov esi, [esp + 0x14]
        fld dword ptr [eax]
        fsub dword ptr [edx]
        fstp dword ptr [esi]
        fld dword ptr [eax + 4]
        fsub dword ptr [edx + 4]
        fstp dword ptr [esi + 4]
        fld dword ptr [ecx]
        fsub dword ptr [edx + 8]
        fstp dword ptr [esi + 8]
        fld dword ptr [ecx + 8]
        fadd dword ptr [eax]
        fsub dword ptr [edx]
        fstp dword ptr [esi + 0xc]
        fld dword ptr [ecx + 0xc]
        fadd dword ptr [eax + 4]
        fsub dword ptr [edx + 4]
        fstp dword ptr [esi + 0x10]
        fld dword ptr [ecx + 4]
        fsub dword ptr [edx + 8]
        fstp dword ptr [esi + 0x14]
        pop esi
        ret
    }
}

}  // namespace

// Wrapper um 0x10018a43 (dem Code nach CRT free); EAX beim RET ist dessen Ergebnis.
// FUNCTION: D3D 0x10016450
int __cdecl mem_free_10016450(void* p) {
    return fn_10018a43()(p);
}
D3D_HOOK(0x10016450, mem_free_10016450, "8b 44 24 04 50 e8 e9 25 00 00");

// Wrapper um crt_malloc_10018991 (0x10018991).
// FUNCTION: D3D 0x10016440
void* __cdecl mem_alloc_10016440(uint32_t size) {
    return crt_malloc_10018991()(size);
}
D3D_HOOK(0x10016440, mem_alloc_10016440, "8b 44 24 04 50 e8 47 25 00 00");

// Pfad der Logdatei: Laufwerk und Ordner der Exe (GetModuleFileNameA(0)), Name "btlog", Endung aus 0x10028838,
// zusammengesetzt in 0x100bc300 (0x10017b7f/0x10017aee dem Muster nach _splitpath/_makepath). Gibt 0x100bc300 zurück.
// FUNCTION: D3D 0x10016160
char* __cdecl log_file_path_10016160() {
    char* path = g_log_path_100bc300();
    char drive[4];
    char dir[256];
    char ext[256];
    char fname[256];
    GetModuleFileNameA(nullptr, path, 0x104);
    crt_splitpath_10017b7f()(path, drive, dir, fname, ext);
    crt_makepath_10017aee()(path, drive, dir, g_str_btlog_10028830(), g_log_ext_10028838());
    return path;
}
D3D_HOOK(0x10016160, log_file_path_10016160, "81 ec 04 03 00 00 68 04 01 00 00");

// Öffnet die Logdatei nach 0x100bc408 (Modus aus 0x1002886c), falls noch nicht offen. Fehler: MessageBox
// "Unable to create logfile [%s]!" und 0, sonst 1.
// FUNCTION: D3D 0x100161d0
int __cdecl log_open_100161d0() {
    const char* path = log_file_path_10016160();
    if (g_log_file_100bc408()) return 1;
    const char* mode = g_log_open_mode_1002886c();
    g_log_file_100bc408() = crt_fopen_100183c4()(log_file_path_10016160(), mode);
    if (g_log_file_100bc408()) return 1;
    MessageBoxA(nullptr, format_static_100173e0()(g_str_unable_to_create_logfile_1002883c(), path),
                g_str_log_file_error_1002885c(), 0x30);
    return 0;
}
D3D_HOOK(0x100161d0, log_open_100161d0, "56 e8 8a ff ff ff 8b f0");

// Schließt die Logdatei (erst 0x10018852, dann 0x1001834e) und nullt 0x100bc408. EAX: 0 ohne Datei, sonst das
// Ergebnis von 0x1001834e.
// FUNCTION: D3D 0x10016230
int __cdecl log_close_10016230() {
    const uint32_t f = g_log_file_100bc408();
    if (!f) return 0;
    crt_fflush_10018852()(f);
    const int r = crt_fclose_1001834e()(g_log_file_100bc408());
    g_log_file_100bc408() = 0;
    return r;
}
D3D_HOOK(0x10016230, log_close_10016230, "a1 08 c4 0b 10 85 c0");

// Öffnet die Logdatei, schreibt text (wie im Original als Format an 0x1001895f) und schließt sie wieder.
// EAX: Ergebnis von log_close, ohne Datei das von log_open.
// FUNCTION: D3D 0x10016260
int __cdecl log_append_10016260(const char* text) {
    const int r = log_open_100161d0();
    if (r != 1) return r;
    crt_fprintf_1001895f()(g_log_file_100bc408(), text);
    return log_close_10016230();
}
D3D_HOOK(0x10016260, log_append_10016260, "e8 6b ff ff ff 83 f8 01");

// Nur wenn [0x100bc404] == 1: printf in einen Puffer von 0x400 Byte, OutputDebugStringA und in die Logdatei.
// EAX: sonst [0x100bc404].
// FUNCTION: D3D 0x10016040
uint32_t __cdecl debug_printf_10016040(const char* fmt, ...) {
    const uint32_t enabled = g_debug_enabled_100bc404();
    if (enabled != 1) return enabled;
    char buf[0x400];
    va_list ap;
    va_start(ap, fmt);
    crt_vsnprintf_10017460()(buf, 0x400, fmt, ap);
    va_end(ap);
    OutputDebugStringA(buf);
    return static_cast<uint32_t>(log_append_10016260(buf));
}
D3D_HOOK(0x10016040, debug_printf_10016040, "a1 04 c4 0b 10 81 ec 00 04 00 00");

// Wie 0x10016040, aber MessageBox "Debug Message" (Fenster aus 0x100173d0) statt OutputDebugStringA.
// FUNCTION: D3D 0x100160a0
uint32_t __cdecl debug_message_box_100160a0(const char* fmt, ...) {
    const uint32_t enabled = g_debug_enabled_100bc404();
    if (enabled != 1) return enabled;
    char buf[0x400];
    va_list ap;
    va_start(ap, fmt);
    crt_vsnprintf_10017460()(buf, 0x400, fmt, ap);
    va_end(ap);
    MessageBoxA(reinterpret_cast<HWND>(static_cast<uintptr_t>(get_dword_100bdab8_100173d0()())), buf,
                g_str_debug_message_10028820(), 0x30);
    return static_cast<uint32_t>(log_append_10016260(buf));
}
D3D_HOOK(0x100160a0, debug_message_box_100160a0, "a1 04 c4 0b 10 81 ec 00 04 00 00");

// Fataler Fehler: nur wenn [0x100bc404] == 1 Text formatieren, über 0x10016040 und 0x100160a0 ausgeben (der Text
// wird dort wie im Original erneut als Format benutzt) und 0x1001883b (abort, kehrt nicht zurück). Sonst EAX =
// [0x100bc404].
// FUNCTION: D3D 0x10016100
uint32_t __cdecl debug_fatal_10016100(const char* fmt, ...) {
    const uint32_t enabled = g_debug_enabled_100bc404();
    if (enabled != 1) return enabled;
    char buf[0x400];
    va_list ap;
    va_start(ap, fmt);
    crt_vsnprintf_10017460()(buf, 0x400, fmt, ap);
    va_end(ap);
    debug_printf_10016040(buf);
    debug_message_box_100160a0(buf);
    fn_1001883b()();
    return 0;
}
D3D_HOOK(0x10016100, debug_fatal_10016100, "a1 04 c4 0b 10 81 ec 00 04 00 00");

// Aufrunden: n = x abgeschnitten (wie __ftol, unteres Dword); ist n (vorzeichenlos gelesen) != x, n + 1.
// Bei NaN (FCOMP ungeordnet, C3 gesetzt) bleibt n.
// FUNCTION: D3D 0x100159f0
uint32_t __cdecl ceil_to_int_100159f0(float x) {
    uint32_t n = x87_ftol_low(x);
    const double v = static_cast<double>(n);
    const double xd = x;
    if (v != xd && xd == xd) ++n;
    return n;
}
D3D_HOOK(0x100159f0, ceil_to_int_100159f0, "83 ec 08 d9 44 24 0c");

// Knoten holen (0x10016840) und zweifach einhängen: Knoten+8 vorn in [0x100bc428]+8, Knoten vorn in obj+0x64;
// obj+0x44 |= 0x40, Knoten+0x14 = obj, Knoten+0x10 = [0x100bc428]. EAX: [0x100bc428], 0 ohne Knoten.
// FUNCTION: D3D 0x10016970
uint32_t __cdecl node_link_10016970(uint8_t* obj) {
    const uint32_t n = node_acquire_10016840();
    if (!n) return 0;
    list_push_front_10015f90(up(g_100bc428() + 8), up(n + 8));
    list_push_front_10015f90(reinterpret_cast<uint32_t*>(obj + 0x64), up(n));
    at(obj, 0x44) |= 0x40;
    const uint32_t cur = g_100bc428();
    w(n, 0x14) = u(obj);
    w(n, 0x10) = cur;
    return cur;
}
D3D_HOOK(0x10016970, node_link_10016970, "56 e8 ca fe ff ff 8b f0");

// Gibt die Knotenliste von s frei (0x100169c0) und prüft die Kugel s+0x28 (Radius s+0x70) gegen die [planes+0x2c]
// Ebenen ab planes+0x4ec (Normalen ab planes+0x6c). Liegt sie vor keiner Ebene dahinter: Radius², Mitte, Radius,
// s und [ctx+0xe0] in die Globals 0x100bc440..0x100bc468, 0x100bc428, 0x100bc458, 0x10016a30 aufrufen,
// s+0x14 |= 4; sonst s+0x14 &= ~4. EAX: neuer Wert von s+0x14. Zweck aus dem Rechenmuster geschlossen.
// FUNCTION: D3D 0x10016b90
uint32_t __cdecl sphere_cull_dispatch_10016b90(uint8_t* ctx, uint8_t* planes, uint8_t* s) {
    node_list_release_all_100169c0(s);
    const uint32_t cnt = at(planes, 0x2c);
    uint32_t i = 0;
    if (cnt) {
        const uint8_t* e = planes + 0x4f0;
        do {
            if (sphere_plane_behind_x87(s, e, &g_float_zero_100231b0())) break;
            ++i;
            e += 12;
        } while (i < cnt);
    }
    if (i != cnt) return at(s, 0x14) &= ~4u;
    reinterpret_cast<uint32_t&>(g_100bc440()) = x87_square_bits(at<float>(s, 0x70));
    reinterpret_cast<uint32_t&>(g_100bc460()) = at(s, 0x28);
    reinterpret_cast<uint32_t&>(g_100bc464()) = at(s, 0x2c);
    g_100bc468() = at(s, 0x30);
    g_100bc42c() = at(s, 0x70);
    g_100bc428() = u(s);
    g_100bc458() = at(ctx, 0xe0);
    hooked_sphere_cells_link_10016a30()();
    return at(s, 0x14) |= 4;
}
D3D_HOOK(0x10016b90, sphere_cull_dispatch_10016b90, "56 8b 74 24 10 57 56");

// [0x100bc470] = heap (Heap von 0x10016840), dann 0x10016b90 für jeden Knoten der Liste ctx+0xf0.
// EAX: 0 (letztes list_next bzw. list_first).
// FUNCTION: D3D 0x10016c60
uint32_t __cdecl sphere_list_cull_10016c60(uint8_t* ctx, uint8_t* planes, uint32_t heap) {
    g_100bc470() = heap;
    uint32_t* head = reinterpret_cast<uint32_t*>(ctx + 0xf0);
    uint32_t n = list_first_10015fd0(head);
    while (n) {
        sphere_cull_dispatch_10016b90(ctx, planes, ptr(n));
        n = list_next_10015ea0(u(head), up(n));
    }
    return n;
}
D3D_HOOK(0x10016c60, sphere_list_cull_10016c60, "8b 44 24 0c 53 8b 5c 24 08");

// Stoppt einen laufenden Stream (Bit 2 in s+0xc): unter dem Lock s+0x58 (0x100173b0/0x100173c0) SetState(0)
// auf dem IMultiMediaStream s+0x10 (Vtable +0x1c), Bit löschen, CoFreeUnusedLibraries, danach SetEvent(s+0x44).
// 1 zurück, 0 bei s == 0 (Aufrufer SPPD_StreamSurfaceStop).
// FUNCTION: D3D 0x10015800
int __cdecl stream_surface_stop_10015800(uint8_t* s) {
    if (!s) return 0;
    if (at<uint8_t>(s, 0xc) & 2) {
        crt_enter_critsec_100173b0()(at(s, 0x58));
        com_call1(at(s, 0x10), 0x1c, 0);
        at(s, 0xc) &= ~2u;
        CoFreeUnusedLibraries();
        crt_leave_critsec_100173c0()(at(s, 0x58));
        SetEvent(reinterpret_cast<HANDLE>(static_cast<uintptr_t>(at(s, 0x44))));
    }
    return 1;
}
D3D_HOOK(0x10015800, stream_surface_stop_10015800, "56 8b 74 24 08 85 f6 74 44");

// Thread des Video-Streams s (Code ohne Ghidra-Funktion, #3175, gestartet von 0x10015920): wartet auf die Events
// s+0x44 (Ende) und s+0x48 (Bild fertig). Je Bild unter dem Lock s+0x58, wenn Bit 2 in s+0xc gesetzt ist: Hüllrechteck
// aller Einträge der Liste [s+4]+0x58 (x +0xc, y +0x10, Breite +0x14, Höhe +0x18, vorzeichenbehaftet), dann je
// Eintrag mit Zieloberfläche ([[owner+0x178]+0x8018] + [e+0x30] * 12)+8 verlorene Oberflächen wiederherstellen und
// 0x10014cb0 (owner, [s+0x28], Ziel, e, Rechteck, Bit 2 von s+0xc). Danach Update(1, [s+0x48], 0, 0) auf s+0x2c; am
// Stream-Ende (MS_S_ENDOFSTREAM 0x40003) mit Bit 0 Seek(0) und erneutes Update, ohne Bit 0 Stopp (0x10015800) nach
// dem Freigeben des Locks. Beim Ende-Event: s+0x50 = 0, ResetEvent(s+0x44), Rückgabe 1.
// FUNCTION: D3D 0x10015040
DWORD __stdcall stream_surface_thread_10015040(void* param) {
    auto* s = static_cast<uint8_t*>(param);
    auto events = reinterpret_cast<const HANDLE*>(&at(s, 0x44));
    while (WaitForMultipleObjects(2, events, FALSE, INFINITE) != WAIT_OBJECT_0) {
        crt_enter_critsec_100173b0()(at(s, 0x58));
        if (!(at<uint8_t>(s, 0xc) & 2)) {
            crt_leave_critsec_100173c0()(at(s, 0x58));
            continue;
        }
        int32_t rc[4];  // links, oben, rechts, unten (im Original ohne ersten Eintrag ungesetzt)
        uint32_t e = list_first_10015fd0(up(at(s, 4) + 0x58));
        if (e) {
            rc[0] = static_cast<int32_t>(w(e, 0xc));
            rc[1] = static_cast<int32_t>(w(e, 0x10));
            rc[2] = static_cast<int32_t>(w(e, 0x14) + w(e, 0xc));
            rc[3] = static_cast<int32_t>(w(e, 0x18) + w(e, 0x10));
            do {
                const int32_t x = static_cast<int32_t>(w(e, 0xc));
                const int32_t y = static_cast<int32_t>(w(e, 0x10));
                const int32_t right = static_cast<int32_t>(w(e, 0x14) + w(e, 0xc));
                const int32_t bottom = static_cast<int32_t>(w(e, 0x18) + w(e, 0x10));
                if (x < rc[0]) rc[0] = x;
                if (right > rc[2]) rc[2] = right;
                if (y < rc[1]) rc[1] = y;
                if (bottom > rc[3]) rc[3] = bottom;
                e = list_next_10015ea0(at(s, 4) + 0x58, up(e));
            } while (e);
        }
        const uint32_t owner = w(w(at(s, 8), 0x74), 8);
        for (e = list_first_10015fd0(up(at(s, 4) + 0x58)); e; e = list_next_10015ea0(at(s, 4) + 0x58, up(e))) {
            const uint32_t entry = w(w(owner, 0x178), 0x8018) + w(e, 0x30) * 12;
            if (!w(entry, 8)) continue;
            if (com_call0(w(entry, 8), 0x60) == 0x887601c2u) com_call0(w(entry, 8), 0x6c);
            if (at(s, 0x28) && com_call0(at(s, 0x28), 0x60) == 0x887601c2u) com_call0(at(s, 0x28), 0x6c);
            d3d::orig<uint32_t __cdecl(uint32_t, uint32_t, uint32_t, uint32_t, int32_t*, uint32_t)>(0x10014cb0)(
                owner, at(s, 0x28), w(entry, 8), e, rc, (at(s, 0xc) >> 2) & 1);
        }
        if (com_call4(at(s, 0x2c), 0x18, 1, at(s, 0x48), 0, 0) == 0x40003) {
            if (at<uint8_t>(s, 0xc) & 1) {
                const uint32_t ms = at(s, 0x10);  // IMultiMediaStream::Seek(0), Zeit als 64 Bit
                (*reinterpret_cast<uint32_t(__stdcall**)(uint32_t, uint32_t, uint32_t)>(*up(ms) + 0x28))(ms, 0, 0);
                com_call4(at(s, 0x2c), 0x18, 1, at(s, 0x48), 0, 0);
            } else {
                crt_leave_critsec_100173c0()(at(s, 0x58));
                stream_surface_stop_10015800(s);
                continue;
            }
        }
        crt_leave_critsec_100173c0()(at(s, 0x58));
    }
    at(s, 0x50) = 0;
    ResetEvent(reinterpret_cast<HANDLE>(static_cast<uintptr_t>(at(s, 0x44))));
    return 1;
}
D3D_HOOK(0x10015040, stream_surface_thread_10015040, "83 ec 10 56 8b 74 24 18 57");

// Stoppt (0x10015800) und zerstört den Stream: Release auf s+0x24, +0x30, +0x14, +0x1c, +0x2c, +0x10, +0x20 (je
// genullt), CloseHandle s+0x44 und s+0x48, Lock s+0x58 freigeben (0x10017390), s im Heap freigeben (0x10016620).
// EAX: Ergebnis von heap_free; bei s == 0 im Original unverändert (hier 0). Aufrufer SPPD_DestroyVideoFrame.
// FUNCTION: D3D 0x10015740
int __cdecl video_frame_destroy_10015740(uint8_t* s) {
    if (!s) return 0;
    stream_surface_stop_10015800(s);
    static const int kComFields[] = {0x24, 0x30, 0x14, 0x1c, 0x2c, 0x10, 0x20};
    for (const int off : kComFields) {
        if (at(s, off)) {
            com_release(at(s, off));
            at(s, off) = 0;
        }
    }
    CloseHandle(reinterpret_cast<HANDLE>(static_cast<uintptr_t>(at(s, 0x44))));
    CloseHandle(reinterpret_cast<HANDLE>(static_cast<uintptr_t>(at(s, 0x48))));
    crt_delete_critsec_10017390()(at(s, 0x58));
    at(s, 0x58) = 0;
    return heap_free_10016620(u(s));
}
D3D_HOOK(0x10015740, video_frame_destroy_10015740, "56 8b 74 24 08 57 33 ff");

// Startet den Stream, falls er nicht läuft: unter dem Lock SetState(1) (Vtable +0x1c auf s+0x10), s+0xc = Bit 2 |
// (loop != 0) | (alt & ~1), beide Events zurücksetzen; ohne Bit 8 Thread 0x10015040 mit Priorität 15 starten (Handle
// nach s+0x50). Danach ohne Bit 8 Update(1, [s+0x48], 0, 0) auf dem Sample s+0x2c (Vtable +0x18). Immer 1
// (Aufrufer SPPD_StreamSurfacePlay). Die Thread-ID landet hier in einer lokalen Variable statt im Argumentplatz.
// FUNCTION: D3D 0x10015920
int __cdecl stream_surface_play_10015920(uint8_t* s, int loop) {
    if (!s) return 1;
    int started = 0;
    crt_enter_critsec_100173b0()(at(s, 0x58));
    if (!(at<uint8_t>(s, 0xc) & 2)) {
        com_call1(at(s, 0x10), 0x1c, 1);
        at(s, 0xc) = (loop != 0 ? 1u : 0u) | (at(s, 0xc) & ~1u) | 2u;
        ResetEvent(reinterpret_cast<HANDLE>(static_cast<uintptr_t>(at(s, 0x44))));
        ResetEvent(reinterpret_cast<HANDLE>(static_cast<uintptr_t>(at(s, 0x48))));
        if (!(at<uint8_t>(s, 0xc) & 8)) {
            DWORD tid = 0;
            const HANDLE h = CreateThread(nullptr, 0, fn_10015040(), s, 0, &tid);
            at(s, 0x50) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(h));
            SetThreadPriority(h, 0xf);
        }
        started = 1;
    }
    crt_leave_critsec_100173c0()(at(s, 0x58));
    if (started && !(at<uint8_t>(s, 0xc) & 8)) com_call4(at(s, 0x2c), 0x18, 1, at(s, 0x48), 0, 0);
    return 1;
}
D3D_HOOK(0x10015920, stream_surface_play_10015920, "56 8b 74 24 08 57 33 ff");

// Für jeden Knoten der Liste obj+0x6c: mit Bit 0 in +0x18 erst 0x10017200([0x100bb3b8], Knoten+0x10) und
// 0x10012ae0(Knoten); liefert das 0, Knoten über 0x10017230 entfernen und weiter. Sonst 0x10013300(Knoten, a, b).
// EAX: 0. Bedeutung nicht belegt (Aufrufer 0x1000e180).
// FUNCTION: D3D 0x10013490
uint32_t __cdecl node_list_update_10013490(uint8_t* obj, int a, uint32_t b) {
    uint32_t* head = reinterpret_cast<uint32_t*>(obj + 0x6c);
    uint32_t n = list_first_10015fd0(head);
    while (n) {
        if (*ptr(n + 0x18) & 1) {
            list_drain_10017200()(g_100bb3b8(), n + 0x10);
            if (hooked_patch_emit_node_10012ae0()(n) == 0) {
                const uint32_t next = list_next_10015ea0(u(head), up(n));
                node_detach_10017230()(g_100bb3b8(), n);
                n = next;
                continue;
            }
        }
        hooked_node_draw_triangles_10013300()(n, a, b);
        n = list_next_10015ea0(u(head), up(n));
    }
    return n;
}
D3D_HOOK(0x10013490, node_list_update_10013490, "8b 44 24 04 56 57 8d 78 6c");

// Zelle idx (16 Byte ab [[0x100d2400]+0x1dcc], Flags +8): nur wenn idx < [[0x100d2400]+0x1da4], keine Bits 0x2f und
// genau eins von 0x80/0x10 gesetzt, Bit 0x80 umschalten; dann in Gruppe group (0x40 Byte ab [0x100d2400]+0x1c)
// Bit 0x100 in [0x100bc250] + k*0x74 + 0x44 für jedes k der Liste setzen und zweimal 0x100139b0 aufrufen, wenn
// das Maskenbyte der Gruppe (+0x1c bzw. +0x3c) mask nicht enthält. EAX wie im Original (Flags im unteren Byte,
// [0x100d2400] oder Ergebnis von 0x100139b0).
// FUNCTION: D3D 0x10013d40
uint32_t __cdecl terrain_cell_toggle_10013d40(uint32_t idx, int group, uint32_t mask) {
    const uint32_t t = g_100d2400();
    uint8_t* e = ptr(w(t, 0x1dcc) + idx * 16);
    const uint8_t f = e[8];
    const uint32_t early = ((idx << 4) & ~0xffu) | f;
    if (idx >= w(t, 0x1da4)) return early;
    if (f & 0x2f) return early;
    const uint8_t hi = f & 0x80;
    if (hi && (f & 0x10)) return early;
    if (!hi && !(f & 0x10)) return early;
    e[8] = static_cast<uint8_t>(f ^ 0x80);
    uint32_t g = g_100d2400();
    const uint32_t off = static_cast<uint32_t>(group) << 6;
    const uint32_t rec = off + g + 0x1c;
    if (static_cast<int>(w(rec, 8)) > 0) {
        int i = 0;
        uint32_t p = rec + 0xc;
        do {
            const uint32_t k = w(p, 0);
            p += 4;
            w(g_100bc250() + k * 0x74, 0x44) |= 0x100;
            ++i;
        } while (i < static_cast<int>(w(rec, 8)));
        g = g_100d2400();
    }
    const uint8_t m = static_cast<uint8_t>(mask);
    if (!(m & *ptr(rec + 0x1c))) {
        hooked_terrain_cell_propagate_100139b0()(w(rec, 4) + idx, *reinterpret_cast<uint16_t*>(rec),
                                                 *reinterpret_cast<uint16_t*>(rec + 2),
                                                 static_cast<uint32_t>(e[8] >> 7), mask);
        g = g_100d2400();
    }
    const uint32_t q = off + g;
    if (*ptr(q + 0x58) & m) return g;
    return hooked_terrain_cell_propagate_100139b0()(w(q, 0x40) + idx, *reinterpret_cast<uint16_t*>(q + 0x3c),
                                                    *reinterpret_cast<uint16_t*>(q + 0x3e),
                                                    static_cast<uint32_t>(e[8] >> 7), mask);
}
D3D_HOOK(0x10013d40, terrain_cell_toggle_10013d40, "8b 0d 00 24 0d 10 53 55 56");

// [0x100bc250] = cell; Höhe cells[idx]+4 <= cell+0x34 (oder NaN): Flag 0x10 löschen und 0x10013d40, > cell+0x38:
// Flag 0x10 setzen und 0x10013d40, sonst 0x10013c00. EAX: Ergebnis des Aufgerufenen.
// FUNCTION: D3D 0x10013e50
uint32_t __cdecl terrain_cell_classify_10013e50(uint8_t* cells, uint8_t* cell, uint32_t idx, int group, uint32_t mask) {
    g_100bc250() = u(cell);
    uint8_t* e = cells + idx * 16;
    const float f = at<float>(e, 4);
    if (!(f > at<float>(cell, 0x34))) {
        e[8] &= 0xef;
        return terrain_cell_toggle_10013d40(idx, group, mask);
    }
    if (f > at<float>(cell, 0x38)) {
        e[8] |= 0x10;
        return terrain_cell_toggle_10013d40(idx, group, mask);
    }
    return hooked_terrain_cell_update_10013c00()(idx, group, mask);
}
D3D_HOOK(0x10013e50, terrain_cell_classify_10013e50, "8b 4c 24 04 8b 54 24 08");

// [0x100d2400] = t, dann für jede Zeile < [t+0x1da0] und Spalte < [t+0x1d9c] 0x10013e50 mit dem Block
// (Zeile/4, Spalte/4, am Rand eins zurück) aus [t+0x1dd8] (0x74 Byte), laufendem Index und der Gruppe aus der
// Rechnung des Originals; mask = unteres Nibble von Block+0x44, die oberen 24 Bit wie im Original aus [t+0x1dd8].
// EAX: [t+0x1da0]. Aufrufer SPPD_InitTerrain.
// FUNCTION: D3D 0x10013ee0
uint32_t __cdecl terrain_init_cells_10013ee0(uint8_t* t) {
    g_100d2400() = u(t);
    uint32_t idx = 0;
    const int w4 = static_cast<int>(at(t, 0x1d94) * 4 - 4);
    const int h4 = static_cast<int>(at(t, 0x1d98) * 4 - 4);
    uint32_t rows = at(t, 0x1da0);
    if (static_cast<int>(rows) <= 0) return rows;
    int row = 0;
    do {
        int col = 0;
        if (static_cast<int>(at(t, 0x1d9c)) > 0) {
            do {
                const int cx = col + (col < w4 ? 0 : -1);
                const int ry = row + (row < h4 ? 0 : -1);
                const int by = ry / 4;
                const int bx = cx / 4;
                const uint32_t cell = static_cast<uint32_t>(by) * at(t, 0x1d94) + static_cast<uint32_t>(bx);
                const uint32_t base = at(t, 0x1dd8);
                const uint32_t cellp = base + cell * 0x74;
                const uint32_t group = (static_cast<uint32_t>(bx) * 0x1c71c71cu + static_cast<uint32_t>(row)) * 9 -
                                       static_cast<uint32_t>(by) * 36 + static_cast<uint32_t>(col) + 0x14;
                const uint32_t mask = (base & 0xffffff00u) | (*ptr(cellp + 0x44) & 0xfu);
                terrain_cell_classify_10013e50(ptr(at(t, 0x1dcc)), ptr(cellp), idx, static_cast<int>(group), mask);
                ++col;
                ++idx;
            } while (col < static_cast<int>(at(t, 0x1d9c)));
        }
        rows = at(t, 0x1da0);
        ++row;
    } while (row < static_cast<int>(rows));
    return rows;
}
D3D_HOOK(0x10013ee0, terrain_init_cells_10013ee0, "83 ec 08 55 57 8b 7c 24 14");

// Box relativ zum Punkt 0x100bb274 aus t+0x1dbc und [t+0x18] (naked Helfer), dann 0x10014430([t+0x18], box,
// 2^depth - 1). Nutzt nur das 1. und 9. Argument. EAX: Ergebnis von 0x10014430. Aufrufer
// SPPD_TERRAIN_RenderTerrainDataSetup, Bedeutung nicht belegt.
// FUNCTION: D3D 0x100148e0
uint32_t __cdecl terrain_box_query_100148e0(uint8_t* t, int, int, int, int, int, int, int, uint32_t depth) {
    const uint32_t c = at(t, 0x18);
    float box[6];
    box_relative_x87(&at<float>(t, 0x1dbc), reinterpret_cast<const float*>(c), g_point_100bb274(), box);
    uint32_t m = 1;
    for (uint32_t k = depth; k; --k) m += m;
    return terrain_tree_cull_10014430()(c, box, m - 1);
}
D3D_HOOK(0x100148e0, terrain_box_query_100148e0, "83 ec 18 8b 44 24 1c");

// Ohne keep zuerst 0x10011f10(i, [[0x100d2400]+0x1470+i*0x1c] + [[0x100bb3bc]+8]). Ist Bit 0 von [0x100bbe40]
// frei: 0x100bbc78 = [0x100bbca0], 0x100bbc7c = [0x100bbc98] (u16), [0x100bbc8c] ^= 1. Dann 0x100bbc98 = Zähler
// [0x100bb2da] (danach +1), [0x100bbe40] = n, [0x100bbca0] = i und 0x10012630(i, a, b, n - 1).
// EAX: dessen Ergebnis. Bedeutung nicht belegt (Aufrufer 0x100128b0).
// FUNCTION: D3D 0x10012800
uint32_t __cdecl patch_edge_emit_10012800(int i, uint32_t a, uint32_t b, int n, int keep) {
    if (keep == 0) patch_tri_emit_projected_10011f10()(i, w(g_100d2400(), 0x1470 + i * 0x1c) + w(g_100bb3bc(), 8));
    if (!(g_100bbe40() & 1)) {
        g_100bbc78() = g_100bbca0();
        g_100bbc7c() = g_100bbc98();
        g_100bbc8c() ^= 1;
    }
    const uint16_t v = g_100bb2da();
    g_100bbc98() = v;
    g_100bb2da() = static_cast<uint16_t>(v + 1);
    g_100bbe40() = static_cast<uint32_t>(n);
    g_100bbca0() = static_cast<uint32_t>(i);
    return hooked_patch_edge_subdivide_10012630()(i, a, b, n - 1);
}
D3D_HOOK(0x10012800, patch_edge_emit_10012800, "8b 44 24 14 56 8b 74 24 08");

// Wie 0x10012800 mit 0x10012d10, den Globals 0x100bc238/0x100bbe50/0x100bbe54/0x100bbffc/0x100bc094/0x100bc09c
// und 0x10013130. Aufrufer 0x10012ae0.
// FUNCTION: D3D 0x10013080
uint32_t __cdecl patch_edge_emit_alt_10013080(int i, uint32_t a, uint32_t b, int n, int keep) {
    if (keep == 0) hooked_patch_vertex_plane_10012d10()(i, w(g_100d2400(), 0x1470 + i * 0x1c) + w(g_100bb3bc(), 8));
    if (!(g_100bc238() & 1)) {
        g_100bbe50() = g_100bc09c();
        g_100bbe54() = g_100bc094();
        g_100bbffc() ^= 1;
    }
    const uint16_t v = g_100bb2da();
    g_100bc094() = v;
    g_100bb2da() = static_cast<uint16_t>(v + 1);
    g_100bc238() = static_cast<uint32_t>(n);
    g_100bc09c() = static_cast<uint32_t>(i);
    return hooked_patch_edge_subdivide_alt_10013130()(i, a, b, n - 1);
}
D3D_HOOK(0x10013080, patch_edge_emit_alt_10013080, "8b 44 24 14 56 8b 74 24 08");

// Setzt den Zustand für 0x10012800 (Globals aus a1, p, a3..a5 und [0x100d2400]), Eintrag 4 über 0x10011e90,
// vier Kanten (4, 0, 0x14, 0x18) über 0x10012800, dann 0x10011f10(4, [p+8] + 4) und Zähler [0x100bb2da] + 1.
// EAX: Ergebnis von 0x10011f10. Bedeutung nicht belegt (Aufrufer 0x1000e180).
// FUNCTION: D3D 0x100128b0
uint32_t __cdecl patch_emit_100128b0(uint32_t a1, uint8_t* p, uint32_t a3, uint32_t a4, uint32_t a5) {
    g_100bbe48() = a5;
    g_100bbc88() = a4;
    g_100bbc80() = a1;
    g_100bb2da() = 0;
    g_100bb3c0() = 0;
    g_100bb3bc() = u(p);
    g_100bbc8c() = 1;
    uint32_t* dst = reinterpret_cast<uint32_t*>(&g_100bb3e0());
    dst[0] = at(p, 0x4c);
    dst[1] = at(p, 0x50);
    dst[2] = at(p, 0x54);
    const uint32_t t = g_100d2400();
    g_100bb3d8() = t + 0x145c;
    g_100bb2d0() = w(t, 0x1dcc);
    g_100bbc90() = a3;
    g_100bbe40() = 0;
    g_100bbca0() = 4;
    entry_set_scaled_offset_10011e90(4, static_cast<int>(w(t, 0x14e0) + at(p, 8)));
    g_100bbc98() = g_100bb2da();
    patch_edge_emit_10012800(4, 0xc, 0, 5, 1);
    patch_edge_emit_10012800(0, 0xc, 0x14, 5, 0);
    patch_edge_emit_10012800(0x14, 0xc, 0x18, 5, 0);
    patch_edge_emit_10012800(0x18, 0xc, 4, 5, 0);
    const uint32_t r = patch_tri_emit_projected_10011f10()(4, at(p, 8) + 4);
    ++g_100bb2da();
    return r;
}
D3D_HOOK(0x100128b0, patch_emit_100128b0, "8b 44 24 14 8b 4c 24 10");

// Farben a und b kanalweise multiplizieren: c = (a_k * b_k) * [0x100231bc], abgeschnitten wie __ftol (x87).
// Die Kanäle werden wie im Original vorzeichenerweitert (MOVSX) verodert: ((R | A << 8) << 8 | G) << 8 | B; ein
// Kanal >= 0x80 setzt damit alle höheren Bits. Schreibt nach *out, EAX = out.
// FUNCTION: D3D 0x10015ae0
uint32_t* __cdecl colour_modulate_10015ae0(uint32_t a, uint32_t b, uint32_t* out) {
    const float* k = &g_100231bc();
    const auto chan = [k](uint32_t x, uint32_t y) {
        return static_cast<uint32_t>(static_cast<int32_t>(static_cast<int8_t>(x87_mul_mul_ftol_low(x, y, k))));
    };
    const uint32_t r = chan((a >> 16) & 0xff, (b >> 16) & 0xff);
    const uint32_t al = chan(a >> 24, b >> 24);
    const uint32_t g = chan((a >> 8) & 0xff, (b >> 8) & 0xff);
    const uint32_t bl = chan(a & 0xff, b & 0xff);
    uint32_t v = r | (al << 8);
    v = (v << 8) | g;
    v = (v << 8) | bl;
    *out = v;
    return out;
}
D3D_HOOK(0x10015ae0, colour_modulate_10015ae0, "83 ec 08 53 55 56 8b 74 24 18");

// ---- Welle D4, Paket d4_5: größere Funktionen aus 0x10012000 bis 0x10017fff (auch Nicht-Blätter).
namespace {

float& g_100bc248() {
    return d3d::global<float>(0x100bc248);
}
float& g_100bc24c() {
    return d3d::global<float>(0x100bc24c);
}
uint32_t& g_100bb3f0() {
    return d3d::global<uint32_t>(0x100bb3f0);
}
uint32_t& g_100bbe58() {
    return d3d::global<uint32_t>(0x100bbe58);
}
uint32_t& g_100bc090() {
    return d3d::global<uint32_t>(0x100bc090);
}
uint32_t& g_100bc240() {
    return d3d::global<uint32_t>(0x100bc240);
}
uint32_t& g_100bbff8() {
    return d3d::global<uint32_t>(0x100bbff8);
}
uint32_t& g_100bc000() {
    return d3d::global<uint32_t>(0x100bc000);
}
uint32_t& g_100bc244() {
    return d3d::global<uint32_t>(0x100bc244);
}
uint32_t& g_100bc098() {
    return d3d::global<uint32_t>(0x100bc098);
}
float* g_matrix_100bb22c() {
    return &d3d::global<float>(0x100bb22c);
}

auto render_polygon_biased_1000aa00() {
    return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(
        0x1000aa00);
}

uint16_t& h(uint32_t addr, int offset) {
    return *reinterpret_cast<uint16_t*>(addr + offset);
}

// COM-Methode mit zwei Argumenten über den Vtable-Offset off (__stdcall, this auf dem Stapel).
uint32_t com_call2(uint32_t obj, int off, uint32_t a, uint32_t b) {
    auto* vtbl = *reinterpret_cast<uint8_t**>(obj);
    return (*reinterpret_cast<uint32_t(__stdcall**)(uint32_t, uint32_t, uint32_t)>(vtbl + off))(obj, a, b);
}

// Grenzen aus 0x10016a30 mit Mitte (c, d), Radius r und Maßstab k, jede Kette im Register wie im Original:
// out[0] = ftol((c - r) * k) ohne Zwischenrundung, out[1] = ftol(float(d - r) * k), out[2] = float(float(r + c) * k),
// out[3] = float(float(d + r) * k) (Bitmuster). ftol wie __ftol: Rundungsmodus "chop", FISTP qword, unteres Dword.
__declspec(naked) void __cdecl sphere_cell_bounds_x87(float /*c*/, float /*d*/, float /*r*/, float /*k*/,
                                                      uint32_t* /*out*/) {
    __asm {
        push esi
        mov esi, [esp + 0x18]
        sub esp, 0xc
        fnstcw word ptr [esp]
        mov ax, word ptr [esp]
        or ah, 0xc
        mov word ptr [esp + 2], ax
        fld dword ptr [esp + 0x14]
        fsub dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x20]
        fldcw word ptr [esp + 2]
        fistp qword ptr [esp + 4]
        fldcw word ptr [esp]
        mov eax, [esp + 4]
        mov [esi], eax
        fld dword ptr [esp + 0x18]
        fsub dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 4]
        fld dword ptr [esp + 4]
        fmul dword ptr [esp + 0x20]
        fldcw word ptr [esp + 2]
        fistp qword ptr [esp + 4]
        fldcw word ptr [esp]
        mov eax, [esp + 4]
        mov [esi + 4], eax
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 4]
        fld dword ptr [esp + 4]
        fmul dword ptr [esp + 0x20]
        fstp dword ptr [esi + 8]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 4]
        fld dword ptr [esp + 4]
        fmul dword ptr [esp + 0x20]
        fstp dword ptr [esi + 0xc]
        add esp, 0xc
        pop esi
        ret
    }
}

// FLD a, FADD b, FSUB c, FSTP float: Bitmuster (beide Schritte im Register, 0x10014970).
__declspec(naked) uint32_t __cdecl x87_add_sub_bits(float /*a*/, float /*b*/, float /*c*/) {
    __asm {
        fld dword ptr [esp + 4]
        fadd dword ptr [esp + 8]
        fsub dword ptr [esp + 0xc]
        fstp dword ptr [esp + 4]
        mov eax, [esp + 4]
        ret
    }
}

// FLD a, FSUB b, FADD c, FSTP float: Bitmuster (0x10014970).
__declspec(naked) uint32_t __cdecl x87_sub_add_bits(float /*a*/, float /*b*/, float /*c*/) {
    __asm {
        fld dword ptr [esp + 4]
        fsub dword ptr [esp + 8]
        fadd dword ptr [esp + 0xc]
        fstp dword ptr [esp + 4]
        mov eax, [esp + 4]
        ret
    }
}

// Ein Eintrag des Kantenstapels von 0x10012630/0x10013130 (0x14 Byte wie im Original).
struct EdgeRec {
    int32_t a;
    int32_t b;
    int32_t mid;
    uint32_t vtx;
    int32_t depth;
};

// Globals und Ausgabefunktion, in denen sich 0x10012630 und 0x10013130 unterscheiden.
struct EdgeTarget {
    uint32_t& last;
    uint32_t& cur;
    uint32_t& depth;
    uint16_t& cur_vtx;
    uint16_t& last_vtx;
    uint32_t& parity;
    uint32_t(__cdecl* emit)(int, uint32_t);
};

// Gemeinsamer Rumpf von 0x10012630 und 0x10013130: Kante (a, b) mit Spitze apex bis zur Tiefe depth teilen,
// solange das Zellbit 0x80 ([[0x100d2400]+0x1dcc] + vtx*16 + 8) gesetzt ist; jede Spitze einmal ausgeben.
// t, Zellbasis und [[0x100bb3bc]+8] werden an denselben Stellen gelesen wie im Original. EAX beim RET im Original:
// Adresse des ersten Stapeleintrags (zeigt auf freigegebenen Stapel, kein Aufrufer liest sie), hier 0.
uint32_t edge_subdivide(const EdgeTarget& g, int a, int apex, int b, int depth) {
    EdgeRec st[500];
    uint32_t t = g_100d2400();
    const uint8_t* cells = ptr(w(t, 0x1dcc));
    uint32_t base = w(g_100bb3bc(), 8);
    st[0].a = a;
    st[0].b = b;
    st[0].mid = apex;
    st[0].vtx = w(t, 0x1470 + apex * 0x1c) + base;
    st[0].depth = depth;
    EdgeRec* r = &st[0];
    EdgeRec* top = r + 1;
    const auto marked = [cells](uint32_t v) { return (cells[v * 16 + 8] & 0x80) != 0; };
    for (;;) {
        bool process = marked(r->vtx);
        if (process) {
            while (r->depth > 1) {
                EdgeRec* n = top;
                n->a = r->a;
                n->b = r->mid;
                const int m = (r->b + r->a) >> 1;
                n->mid = m;
                n->depth = r->depth - 1;
                n->vtx = w(t, 0x1470 + m * 0x1c) + base;
                r = n;
                ++top;
                if (!marked(n->vtx)) {
                    process = false;
                    break;
                }
            }
        }
        for (;;) {
            if (process) {
                const int m = r->mid;
                if (g.last != static_cast<uint32_t>(m) && g.cur != static_cast<uint32_t>(m)) {
                    g.emit(m, r->vtx);
                    if ((static_cast<uint32_t>(r->depth) + g.depth) & 1) {
                        g.last = g.cur;
                        g.last_vtx = g.cur_vtx;
                        g.parity ^= 1;
                    }
                    t = g_100d2400();
                    const uint16_t v = g_100bb2da();
                    g.cur_vtx = v;
                    g_100bb2da() = static_cast<uint16_t>(v + 1);
                    g.cur = static_cast<uint32_t>(m);
                    g.depth = static_cast<uint32_t>(r->depth);
                }
                if (r->depth > 1) break;
            }
            --top;
            if (top == &st[0]) return 0;
            r = top - 1;
            process = true;
        }
        const int m = (r->b + r->a) >> 1;
        r->a = r->mid;
        base = w(g_100bb3bc(), 8);
        --r->depth;
        r->mid = m;
        r->vtx = w(t, 0x1470 + m * 0x1c) + base;
    }
}

}  // namespace

// Zelle idx abwärts durch die Gruppen (0x40 Byte ab [0x100d2400]+0x1c) verfolgen: Bit "bit" in den Flags (+8) setzen
// bzw. löschen; ohne Bit 0x20 je nach unterem Nibble Bit 0x80 löschen (Nibble 0, nur ohne 0x10) oder setzen (nur
// wenn noch frei), dann Bit 0x100 in [0x100bc250] + k*0x74 + 0x44 für die Liste der Gruppe, rekursiv in die erste
// Untergruppe (+0x1c, falls ihr Maskenbyte mask nicht enthält) und mit der zweiten (+0x3c) weiter. EAX wie im
// Original: Zellzahl, 0, group oder mask je nach Ausstieg. Bedeutung nicht belegt.
// FUNCTION: D3D 0x100139b0
uint32_t __cdecl terrain_cell_propagate_100139b0(uint32_t idx, uint32_t group, uint32_t bit, uint32_t set,
                                                 uint32_t mask) {
    uint32_t t = g_100d2400();
    if (idx >= w(t, 0x1da4)) return w(t, 0x1da4);
    const uint8_t m = static_cast<uint8_t>(mask);
    for (;;) {
        if (group == 0) return 0;
        uint8_t* e = ptr(w(t, 0x1dcc) + idx * 16);
        const uint8_t b = static_cast<uint8_t>(1u << (bit & 0x1f));
        const uint8_t f = static_cast<uint8_t>(set ? (e[8] | b) : (e[8] & ~b));
        e[8] = f;
        if (f & 0x20) return group;
        uint32_t nset;
        if (!(f & 0xf)) {
            if (f & 0x10) return group;
            e[8] = static_cast<uint8_t>(f & 0x7f);
            nset = 0;
        } else {
            if (f & 0x80) return group;
            e[8] = static_cast<uint8_t>(f | 0x80);
            nset = 1;
        }
        const uint32_t off = group << 6;
        t = g_100d2400();
        const uint32_t rec = t + off + 0x1c;
        if (static_cast<int>(w(rec, 8)) > 0) {
            int i = 0;
            uint32_t p = rec + 0xc;
            do {
                const uint32_t k = w(p, 0);
                p += 4;
                w(g_100bc250() + k * 0x74, 0x44) |= 0x100;
                ++i;
            } while (i < static_cast<int>(w(rec, 8)));
            t = g_100d2400();
        }
        if (!(m & *ptr(rec + 0x1c))) {
            terrain_cell_propagate_100139b0(w(rec, 4) + idx, h(rec, 0), h(rec, 2), nset, mask);
            t = g_100d2400();
        }
        if (*ptr(t + off + 0x58) & m) return mask;
        bit = h(t + off, 0x3e);
        idx += w(t + off, 0x40);
        group = h(t + off, 0x3c);
        set = nset;
        if (idx >= w(t, 0x1da4)) return group;
    }
}
D3D_HOOK(0x100139b0, terrain_cell_propagate_100139b0, "8b 15 00 24 0d 10 53 8b 5c 24 08");

// Wie 0x10013d40, aber Flag 0x10 der Zelle idx erst neu aus dem Abstandstest 0x10013b80 (Punkt [0x100bc248],
// [0x100bc24c], Zelle +0/+4) gesetzt; nur ohne Bits 0x2f. EAX wie im Original ([0x100d2400], Flags im unteren Byte
// über dem Testergebnis oder Ergebnis von 0x100139b0).
// FUNCTION: D3D 0x10013c00
uint32_t __cdecl terrain_cell_update_10013c00(uint32_t idx, int group, uint32_t mask) {
    const uint32_t t = g_100d2400();
    if (idx >= w(t, 0x1da4)) return t;
    uint8_t* e = ptr(w(t, 0x1dcc) + idx * 16);
    if (e[8] & 0x2f) return t;
    const int hit = point_distance_test_10013b80(g_100bc248(), g_100bc24c(), at<float>(e, 0), at<float>(e, 4));
    const uint8_t f = static_cast<uint8_t>(hit ? (e[8] | 0x10) : (e[8] & 0xef));
    e[8] = f;
    const uint32_t early = (static_cast<uint32_t>(hit) & ~0xffu) | f;
    const uint8_t hi = f & 0x80;
    if (hi && (f & 0x10)) return early;
    if (!hi && !(f & 0x10)) return early;
    e[8] = static_cast<uint8_t>(f ^ 0x80);
    uint32_t g = g_100d2400();
    const uint32_t off = static_cast<uint32_t>(group) << 6;
    const uint32_t rec = off + g + 0x1c;
    if (static_cast<int>(w(rec, 8)) > 0) {
        int i = 0;
        uint32_t p = rec + 0xc;
        do {
            const uint32_t k = w(p, 0);
            p += 4;
            w(g_100bc250() + k * 0x74, 0x44) |= 0x100;
            ++i;
        } while (i < static_cast<int>(w(rec, 8)));
        g = g_100d2400();
    }
    const uint8_t m = static_cast<uint8_t>(mask);
    if (!(m & *ptr(rec + 0x1c))) {
        terrain_cell_propagate_100139b0(w(rec, 4) + idx, h(rec, 0), h(rec, 2), static_cast<uint32_t>(e[8] >> 7), mask);
        g = g_100d2400();
    }
    const uint32_t q = off + g;
    if (*ptr(q + 0x58) & m) return g;
    return terrain_cell_propagate_100139b0(w(q, 0x40) + idx, h(q, 0x3c), h(q, 0x3e), static_cast<uint32_t>(e[8] >> 7),
                                           mask);
}
D3D_HOOK(0x10013c00, terrain_cell_update_10013c00, "a1 00 24 0d 10 53 55 56");

// Kugel aus 0x10016b90 (Mitte [0x100bc460]/[0x100bc464], Radius [0x100bc42c]) auf das Blockraster von
// s = [0x100bc458] (Maßstab s+0x1db4, Breite s+0x1d94, Höhe s+0x1d98, Blöcke 0x74 Byte ab [s+0x1dd8]) abbilden und
// jeden Block im Rechteck, der den Kreistest 0x10016880 besteht, mit 0x10016970 einhängen. EAX: laufender
// Blockindex am Ende wie im Original.
// FUNCTION: D3D 0x10016a30
uint32_t __cdecl sphere_cells_link_10016a30() {
    const uint32_t s0 = g_100bc458();
    uint32_t lim[4];
    sphere_cell_bounds_x87(g_100bc460(), g_100bc464(), reinterpret_cast<float&>(g_100bc42c()),
                           at<float>(ptr(s0), 0x1db4), lim);
    const uint32_t x0 = lim[0];
    const uint32_t y0 = lim[1];
    const uint32_t x1 = ceil_to_int_100159f0(reinterpret_cast<const float&>(lim[2]));
    const uint32_t y1 = ceil_to_int_100159f0(reinterpret_cast<const float&>(lim[3]));
    const uint32_t width = w(g_100bc458(), 0x1d94);
    const uint32_t stride = width - x1 + x0;
    uint32_t idx = width * y0 + x0;
    for (uint32_t y = y0; y < y1; ++y) {
        if (x0 < x1) {
            uint32_t off = idx * 0x74;
            idx += x1 - x0;
            for (uint32_t x = x0; x < x1; ++x, off += 0x74) {
                const uint32_t s = g_100bc458();
                if (y < w(s, 0x1d98) && x < w(s, 0x1d94)) {
                    uint8_t* cell = ptr(w(s, 0x1dd8) + off);
                    if (square_circle_test_10016880(cell)) node_link_10016970(cell);
                }
            }
        }
        idx += stride;
    }
    return idx;
}
D3D_HOOK(0x10016a30, sphere_cells_link_10016a30, "83 ec 2c d9 05 60 c4 0b 10");

// Für jeden Knoten der Liste node+0x10: je drei Einträge (0x1c Byte ab Knoten+0xc) zu Ecken umrechnen (Punkt +8
// mit der Matrix [[a+0x54]+8]+0x5c über 0x10015c30, Farbe +4 je nach Flag 0x100 von [node+0xc] um [p+0xdc]
// gemindert bzw. auf 24 Bit gekürzt, UV +0x14/+0x18 mit Flag 0x80 um p+0xd4/+0xd8 verschoben) und je nach Modus
// [p+0x14] (1, 3: Textur [[0x100bb3f0]+0x140], 2: +0x148) über 0x1000aa00 zeichnen. EAX: 0. Bedeutung aus den
// Aufgerufenen geschlossen, nicht belegt.
// FUNCTION: D3D 0x10013300
uint32_t __cdecl node_draw_triangles_10013300(uint8_t* node, uint8_t* a, uint32_t b) {
    const uint32_t ctx = at(a, 0x50);
    const float* m = reinterpret_cast<const float*>(w(at(a, 0x54), 8) + 0x5c);
    uint32_t* head = reinterpret_cast<uint32_t*>(node + 0x10);
    uint32_t item = list_first_10015fd0(head);
    uint8_t* p = ptr(at(node, 0xc));
    const uint32_t tex_arg = at(p, 0xa0);
    if (!item) return 0;
    do {
        uint8_t* src = ptr(item + 0xc);
        for (uint32_t j = 0; j < w(item, 8); j += 3) {
            uint8_t verts[3 * 0x1c];
            for (int k = 0; k < 3; ++k) {
                uint8_t* v = verts + k * 0x1c;
                vec3_transform_affine_10015c30(m, reinterpret_cast<const float*>(src + 8),
                                               reinterpret_cast<float*>(v + 8));
                at(v, 0x14) = at(src, 0x14);
                at(v, 0x18) = at(src, 0x18);
                if (at<uint8_t>(p, 0xc) & 0x80) {
                    at<float>(v, 0x14) = at<float>(p, 0xd4) + at<float>(v, 0x14);
                    at<float>(v, 0x18) = at<float>(p, 0xd8) + at<float>(v, 0x18);
                }
                if (at(p, 0xc) & 0x100) {
                    const uint32_t c = at(src, 4);
                    const uint32_t d = at(p, 0xdc);
                    at(v, 4) = c > d ? c - d : (c & 0xffffff);
                } else {
                    at(v, 4) = at(src, 4);
                }
                at(v, 0) = at(src, 0);
                src += 0x1c;
            }
            const uint32_t mode = at(p, 0x14);
            if (mode == 1 || mode == 3) {
                render_polygon_biased_1000aa00()(ctx, w(g_100bb3f0(), 0x140), u(verts), 3, 1, tex_arg, 0, b);
            } else if (mode == 2) {
                render_polygon_biased_1000aa00()(ctx, w(g_100bb3f0(), 0x148), u(verts), 3, 1, tex_arg, 0, b);
            }
        }
        item = list_next_10015ea0(u(head), up(item));
    } while (item);
    return 0;
}
D3D_HOOK(0x10013300, node_draw_triangles_10013300, "83 ec 64 8b 44 24 6c");

// Kante (a, b) mit Spitze apex teilen und die Spitzen über 0x10011f10 ausgeben (Globals 0x100bbc78, 0x100bbca0,
// 0x100bbe40, 0x100bbc98, 0x100bbc7c, 0x100bbc8c); Rumpf in edge_subdivide. Aufrufer 0x10012800.
// FUNCTION: D3D 0x10012630
uint32_t __cdecl patch_edge_subdivide_10012630(int a, int apex, int b, int depth) {
    const EdgeTarget g{g_100bbc78(),
                       g_100bbca0(),
                       g_100bbe40(),
                       g_100bbc98(),
                       g_100bbc7c(),
                       g_100bbc8c(),
                       patch_tri_emit_projected_10011f10()};
    return edge_subdivide(g, a, apex, b, depth);
}
D3D_HOOK(0x10012630, patch_edge_subdivide_10012630, "b8 14 27 00 00 e8 a6 4f 00 00");

// Wie 0x10012630 mit 0x10012d10 und den Globals 0x100bbe50, 0x100bc09c, 0x100bc238, 0x100bc094, 0x100bbe54,
// 0x100bbffc. Aufrufer 0x10013080.
// FUNCTION: D3D 0x10013130
uint32_t __cdecl patch_edge_subdivide_alt_10013130(int a, int apex, int b, int depth) {
    const EdgeTarget g{g_100bbe50(),
                       g_100bc09c(),
                       g_100bc238(),
                       g_100bc094(),
                       g_100bbe54(),
                       g_100bbffc(),
                       hooked_patch_vertex_plane_10012d10()};
    return edge_subdivide(g, a, apex, b, depth);
}
D3D_HOOK(0x10013130, patch_edge_subdivide_alt_10013130, "b8 14 27 00 00 e8 a6 44 00 00");

// Wie 0x100128b0 für den Knoten obj (Globals 0x100bbe58, 0x100bc090 = Poolknoten aus 0x10016cb0 für obj+0x10,
// 0x100bc240, 0x100bbff8, 0x100bc000, 0x100bc244, 0x100bc098), Ecken über 0x100129d0, Eintrag 4 über 0x10012cb0,
// vier Kanten über 0x10013080, dann 0x10012d10(4, [[0x100bb3bc]+8] + 4). Ohne Flag 8 in [obj+0xc]+0xc: Bit 0 von
// obj+0x18 löschen und 0 zurück, wenn die Liste obj+0x10 leer ist; sonst 1. Aufrufer 0x10013490.
// FUNCTION: D3D 0x10012ae0
int __cdecl patch_emit_node_10012ae0(uint8_t* obj) {
    g_100bbe58() = u(obj);
    uint32_t* head = reinterpret_cast<uint32_t*>(obj + 0x10);
    g_100bc090() = pool_acquire_node_10016cb0(ptr(g_100bb3b8()), head);
    if (!g_100bc090()) return 1;
    g_100bc240() = 1;
    g_100bbff8() = w(at(obj, 0xc), 0xa0);
    g_100bc000() = w(at(obj, 0xc), 8);
    g_100bb2da() = 0;
    g_100bb3c0() = 0;
    const uint32_t p = at(obj, 8);
    g_100bb3bc() = p;
    g_100bbffc() = 1;
    uint32_t* dst = reinterpret_cast<uint32_t*>(&g_100bb3e0());
    dst[0] = w(p, 0x4c);
    dst[1] = w(p, 0x50);
    dst[2] = w(p, 0x54);
    uint32_t t = g_100d2400();
    g_100bb3d8() = t + 0x145c;
    g_100bb2d0() = w(t, 0x1dcc);
    g_100bc244() = w(at(obj, 0xc), 0x14);
    uint8_t* q = ptr(at(obj, 0xc));
    g_100bc098() = u(q + 0x18);
    uint32_t pp = p;
    if (at(q, 8)) {
        quad_fill_vertices_100129d0(q, q + 0x18);
        pp = g_100bb3bc();
        t = g_100d2400();
    }
    g_100bc238() = 0;
    g_100bc09c() = 4;
    entry_set_from_tables_10012cb0(4, static_cast<int>(w(t, 0x14e0) + w(pp, 8)));
    g_100bc094() = g_100bb2da();
    patch_edge_emit_alt_10013080(4, 0xc, 0, 5, 1);
    patch_edge_emit_alt_10013080(0, 0xc, 0x14, 5, 0);
    patch_edge_emit_alt_10013080(0x14, 0xc, 0x18, 5, 0);
    patch_edge_emit_alt_10013080(0x18, 0xc, 4, 5, 0);
    hooked_patch_vertex_plane_10012d10()(4, w(g_100bb3bc(), 8) + 4);
    if (!(at<uint8_t>(q, 0xc) & 8)) at<uint8_t>(obj, 0x18) &= 0xfe;
    ++g_100bb2da();
    const uint32_t n = g_100bc090();
    if (n && w(n, 8) == 0) pool_release_node_10016d00(ptr(g_100bb3b8()), up(n));
    if (q && !(at<uint8_t>(q, 0xc) & 8)) {
        if (list_is_empty_10015ff0(head)) return 0;
    }
    return 1;
}
D3D_HOOK(0x10012ae0, patch_emit_node_10012ae0, "56 57 8b 7c 24 0c");

// Baumknoten n: ist n+8 > [0x100231b0] (geordnet), rekursiv in die Kinder +0x10, +0x14, +0x1c, +0x18; sonst jedes
// vorhandene Kind c (+0x14, +0x10, +0x18, +0x1c): Punkt (c+0x14 - k, c+0x18 - k, 0) mit k = [[0x100d2400]+0x1db8]
// über die Matrix 0x100bb22c nach c+0x4c (0x10015c30), c+0x48 = 0, c+0x44 |= 0x10, hinten an [0x100d2400]+0x1ddc
// hängen. EAX wie im Original: Ergebnis des letzten Aufrufs bzw. 0; ohne jedes Kind im Blattzweig steht im Original
// das FNSTSW-Ergebnis in EAX (hier 0).
// FUNCTION: D3D 0x10014220
uint32_t __cdecl terrain_tree_collect_10014220(uint8_t* n) {
    if (at<float>(n, 8) > g_float_zero_100231b0()) {
        uint32_t r = 0;
        if (at(n, 0x10)) r = terrain_tree_collect_10014220(ptr(at(n, 0x10)));
        if (at(n, 0x14)) r = terrain_tree_collect_10014220(ptr(at(n, 0x14)));
        r = at(n, 0x1c);
        if (r) r = terrain_tree_collect_10014220(ptr(at(n, 0x1c)));
        if (at(n, 0x18)) r = terrain_tree_collect_10014220(ptr(at(n, 0x18)));
        return r;
    }
    uint32_t r = 0;
    static const int kChildren[] = {0x14, 0x10, 0x18, 0x1c};
    for (const int off : kChildren) {
        uint8_t* c = ptr(at(n, off));
        if (!c) continue;
        const float k = at<float>(ptr(g_100d2400()), 0x1db8);
        float v[3];
        v[0] = at<float>(c, 0x14) - k;
        v[1] = at<float>(c, 0x18) - k;
        reinterpret_cast<uint32_t&>(v[2]) = 0;
        vec3_transform_affine_10015c30(g_matrix_100bb22c(), v, reinterpret_cast<float*>(c + 0x4c));
        at(c, 0x48) = 0;
        at(c, 0x44) |= 0x10;
        r = static_cast<uint32_t>(list_push_back_10015ec0(reinterpret_cast<uint32_t*>(g_100d2400() + 0x1ddc),
                                                          reinterpret_cast<uint32_t*>(c)));
    }
    return r;
}
D3D_HOOK(0x10014220, terrain_tree_collect_10014220, "83 ec 0c 55 56 57 8b 7c 24 1c");

namespace {

auto video_frame_blit_entry_10014cb0() {
    return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t, uint32_t, uint32_t, int32_t*, uint32_t)>(0x10014cb0);
}

// Höhe f = e+4 einer Zelle gegen die Schwellen c+0x34, +0x3c, +0x40, +0x38 des Blocks c (Verzweigung aus 0x10014970,
// NaN wie im Original: jedes "f > x" ist bei NaN falsch). Flag 0x10 in e+8 löschen bzw. setzen, dann 0x10013d40,
// oder 0x10013c00.
void terrain_cell_classify_height(const uint8_t* c, uint8_t* e, uint32_t idx, int grp, uint32_t mask) {
    const float f = at<float>(e, 4);
    if (f > at<float>(c, 0x34)) {
        if (!(f > at<float>(c, 0x3c))) {
            e[8] &= 0xef;
            terrain_cell_toggle_10013d40(idx, grp, mask);
        } else if (!(f > at<float>(c, 0x40))) {
            terrain_cell_update_10013c00(idx, grp, mask);
        } else if (!(f > at<float>(c, 0x38))) {
            e[8] |= 0x10;
            terrain_cell_toggle_10013d40(idx, grp, mask);
        }
    } else if (f > at<float>(c, 0x3c)) {
        terrain_cell_update_10013c00(idx, grp, mask);
    }
}

}  // namespace

// Block c (0x74 Byte, [0x100bc250] = c): die 4x4 Zellen ab Index c+8 (Zeilenlänge [t+0x1d9c], t = [0x100d2400],
// Zellen 16 Byte ab [t+0x1dcc]) mit den Gruppen 0x14.. nach Höhe einordnen; dabei [0x100bc248]/[0x100bc24c] als
// Zellposition (Start c+0x14/c+0x18 - [t+0x1db8], Schritt [t+0x1da8]) mitführen. Ohne Bit 2 in c+0x44 und mit Bit 0x10
// im Block eine Zeile tiefer ([t+0x1d94] Blöcke) entfällt die 5. Zeile (3 Zellen), ohne Bit 4 und mit Bit 0x10 in
// c+0xb8 die 5. Spalte (3 Zellen ab Gruppe 0x21). mask = c+0x44 & 0xf. EAX wie im Original ([0x100d2400], 0 oder
// 29 * [t+0x1d94]). Aufrufer SPPD_TERRAIN_RenderTerrainDataSetup, Bedeutung nicht belegt.
// FUNCTION: D3D 0x10014970
uint32_t __cdecl terrain_block_classify_10014970(uint8_t* c) {
    g_100bc250() = u(c);
    uint32_t t = g_100d2400();
    g_100bc248() = at<float>(c, 0x14) - at<float>(ptr(t), 0x1db8);
    const uint32_t cells = w(t, 0x1dcc);
    int grp = 0x14;
    g_100bc24c() = at<float>(c, 0x18) - at<float>(ptr(t), 0x1db8);
    uint32_t idx = at(c, 8);
    const uint32_t mask = at<uint8_t>(c, 0x44) & 0xfu;
    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            terrain_cell_classify_height(c, ptr(cells + idx * 16), idx, grp, mask);
            t = g_100d2400();
            g_100bc248() = g_100bc248() + at<float>(ptr(t), 0x1da8);
            ++idx;
            ++grp;
        }
        g_100bc24c() = g_100bc24c() + at<float>(ptr(t), 0x1da8);
        grp += 5;
        g_100bc248() = at<float>(c, 0x14) - at<float>(ptr(t), 0x1db8);
        idx = idx + w(t, 0x1d9c) - 4;
    }
    uint32_t eax;
    if ((at<uint8_t>(c, 0x44) & 2) || !(at<uint8_t>(c, static_cast<int>(w(t, 0x1d94) * 0x74 + 0x44)) & 0x10)) {
        g_100bc248() = g_100bc248() + at<float>(ptr(t), 0x1da8);
        ++idx;
        ++grp;
        for (int k = 0; k < 3; ++k) {
            terrain_cell_classify_height(c, ptr(cells + idx * 16), idx, grp, mask);
            t = g_100d2400();
            g_100bc248() = g_100bc248() + at<float>(ptr(t), 0x1da8);
            ++idx;
            ++grp;
        }
        eax = 0;
    } else {
        eax = w(t, 0x1d94) * 29;
    }
    if (!(at<uint8_t>(c, 0x44) & 4) && (at<uint8_t>(c, 0xb8) & 0x10)) return eax;
    reinterpret_cast<uint32_t&>(g_100bc248()) =
        x87_add_sub_bits(at<float>(c, 0x14), at<float>(ptr(t), 0x1db8), at<float>(ptr(t), 0x1da8));
    idx = w(t, 0x1d9c) + at(c, 8) + 4;
    grp = 0x21;
    reinterpret_cast<uint32_t&>(g_100bc24c()) =
        x87_sub_add_bits(at<float>(c, 0x18), at<float>(ptr(t), 0x1db8), at<float>(ptr(t), 0x1da8));
    for (int k = 0; k < 3; ++k) {
        terrain_cell_classify_height(c, ptr(cells + idx * 16), idx, grp, mask);
        t = g_100d2400();
        grp += 9;
        g_100bc24c() = g_100bc24c() + at<float>(ptr(t), 0x1da8);
        idx += w(t, 0x1d9c);
    }
    return t;
}
D3D_HOOK(0x10014970, terrain_block_classify_10014970, "83 ec 0c 8b 4c 24 10");

// Export-Rumpf von SPPD_UpdateVideoFrame: läuft der Stream (Bit 2 in s+0xc), unter dem Lock s+0x58 das Sample s+0x2c
// aktualisieren (Update, Vtable +0x18); am Streamende (MS_S_ENDOFSTREAM 0x40003) mit Bit 0 zurückspulen (Seek(0) auf
// s+0x10, Vtable +0x28) und erneut Update, sonst 0x10015800 und Ende. Dann das umschließende Rechteck aller Einträge
// der Liste [s+4]+0x58 (+0xc/+0x10 Ecke, +0x14/+0x18 Größe) bilden und für jeden Eintrag mit Oberfläche
// [[[ctx+0x178]+0x8018] + [e+0x30]*12 + 8] (ctx = [[s+8]+0x74]+8) verlorene Oberflächen (DDERR_SURFACELOST) wieder
// herstellen und 0x10014cb0(ctx, [s+0x28], Oberfläche, e, Rechteck, Bit 2 von s+0xc) aufrufen. EAX: Ergebnis von
// 0x100173c0; ohne Bit 2 im Original unverändert (aus SPPD_UpdateVideoFrame: s).
// FUNCTION: D3D 0x10015580
uint32_t __cdecl video_frame_update_10015580(uint8_t* s) {
    if (!(at<uint8_t>(s, 0xc) & 2)) return u(s);
    crt_enter_critsec_100173b0()(at(s, 0x58));
    if (com_call4(at(s, 0x2c), 0x18, 0, 0, 0, 0) == 0x40003) {
        if (!(at<uint8_t>(s, 0xc) & 1)) {
            stream_surface_stop_10015800(s);
            return static_cast<uint32_t>(crt_leave_critsec_100173c0()(at(s, 0x58)));
        }
        com_call2(at(s, 0x10), 0x28, 0, 0);
        com_call4(at(s, 0x2c), 0x18, 0, 0, 0, 0);
    }
    int32_t rc[4];
    uint32_t* head = reinterpret_cast<uint32_t*>(at(s, 4) + 0x58);
    uint32_t e = list_first_10015fd0(head);
    if (e) {
        rc[1] = static_cast<int32_t>(w(e, 0x10));
        rc[0] = static_cast<int32_t>(w(e, 0xc));
        rc[3] = static_cast<int32_t>(w(e, 0x18) + w(e, 0x10));
        rc[2] = static_cast<int32_t>(w(e, 0x14) + w(e, 0xc));
        do {
            const int32_t top = static_cast<int32_t>(w(e, 0x10));
            const int32_t left = static_cast<int32_t>(w(e, 0xc));
            const int32_t bottom = static_cast<int32_t>(w(e, 0x18)) + top;
            const int32_t right = static_cast<int32_t>(w(e, 0x14)) + left;
            if (left < rc[0]) rc[0] = left;
            if (right > rc[2]) rc[2] = right;
            if (top < rc[1]) rc[1] = top;
            if (bottom > rc[3]) rc[3] = bottom;
            e = list_next_10015ea0(at(s, 4) + 0x58, up(e));
        } while (e);
    }
    const uint32_t ctx = w(w(at(s, 8), 0x74), 8);
    e = list_first_10015fd0(reinterpret_cast<uint32_t*>(at(s, 4) + 0x58));
    while (e) {
        const uint32_t slot = w(w(ctx, 0x178), 0x8018) + w(e, 0x30) * 12;
        const uint32_t surf = w(slot, 8);
        if (surf) {
            if (com_call0(surf, 0x60) == 0x887601c2) com_call0(w(slot, 8), 0x6c);
            const uint32_t dst = at(s, 0x28);
            if (dst && com_call0(dst, 0x60) == 0x887601c2) com_call0(at(s, 0x28), 0x6c);
            video_frame_blit_entry_10014cb0()(ctx, at(s, 0x28), w(slot, 8), e, rc, (at(s, 0xc) >> 2) & 1);
        }
        e = list_next_10015ea0(at(s, 4) + 0x58, up(e));
    }
    return static_cast<uint32_t>(crt_leave_critsec_100173c0()(at(s, 0x58)));
}
D3D_HOOK(0x10015580, video_frame_update_10015580, "83 ec 10 56 8b 74 24 18");

namespace {

auto polygon_clip_to_boundary_10016d20() {
    return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t, uint32_t*, uint32_t*, uint32_t, uint32_t, uint32_t,
                                      uint32_t)>(0x10016d20);
}

// Ebene durch die Punkte p0, p1, p2 (je 3 floats) aus 0x10012d10, 1:1 aus dem Maschinencode (Zwischenwerte im
// Register, e0/e1 als float auf dem Stapel). out[0] = a, out[1] = b, out[2] = *k / c (c ungerundet aus dem Register),
// out[3] = a*p0x + c*p0z + b*p0y.
__declspec(naked) void __cdecl plane_from_points_x87(const float* /*p0*/, const float* /*p1*/, const float* /*p2*/,
                                                     const float* /*k*/, float* /*out*/) {
    __asm {
        push esi
        push edi
        sub esp, 8
        mov eax, [esp + 0x14]
        mov edx, [esp + 0x18]
        mov ecx, [esp + 0x1c]
        mov esi, [esp + 0x20]
        mov edi, [esp + 0x24]
        fld dword ptr [edx]
        fsub dword ptr [eax]
        fld dword ptr [edx + 4]
        fsub dword ptr [eax + 4]
        fld dword ptr [edx + 8]
        fsub dword ptr [eax + 8]
        fld dword ptr [ecx]
        fsub dword ptr [eax]
        fstp dword ptr [esp]
        fld dword ptr [ecx + 4]
        fsub dword ptr [eax + 4]
        fstp dword ptr [esp + 4]
        fld dword ptr [ecx + 8]
        fsub dword ptr [eax + 8]
        fld st(0)
        fmul st, st(3)
        fld dword ptr [esp + 4]
        fmul st, st(3)
        fsubp st(1), st
        fstp dword ptr [edi]
        fld dword ptr [esp]
        fmul st, st(2)
        fxch st(1)
        fmul st, st(4)
        fsubp st(1), st
        fstp dword ptr [edi + 4]
        fstp st(0)
        fld dword ptr [esp + 4]
        fmulp st(2), st
        fld dword ptr [esp]
        fmul st, st(1)
        fsubp st(2), st
        fstp st(0)
        fld dword ptr [esi]
        fdiv st, st(1)
        fstp dword ptr [edi + 8]
        fld dword ptr [edi]
        fmul dword ptr [eax]
        fxch st(1)
        fmul dword ptr [eax + 8]
        faddp st(1), st
        fld dword ptr [edi + 4]
        fmul dword ptr [eax + 4]
        faddp st(1), st
        fstp dword ptr [edi + 0xc]
        add esp, 8
        pop edi
        pop esi
        ret
    }
}

// (pl[3] - (pl[1] * v[0xc] + pl[0] * v[8])) * pl[2] im Register, als float gespeichert; Bitmuster (0x10012d10).
__declspec(naked) uint32_t __cdecl plane_eval_bits(const float* /*pl*/, const uint8_t* /*v*/) {
    __asm {
        mov eax, [esp + 4]
        mov ecx, [esp + 8]
        fld dword ptr [eax + 4]
        fmul dword ptr [ecx + 0xc]
        fld dword ptr [eax]
        fmul dword ptr [ecx + 8]
        faddp st(1), st
        fsubr dword ptr [eax + 0xc]
        fmul dword ptr [eax + 8]
        fstp dword ptr [esp + 4]
        mov eax, [esp + 4]
        ret
    }
}

// 0x1c Byte von src an den Poolknoten [0x100bc090] anhängen (Knoten+0xc + n*0x1c, n = Knoten+8, danach n + 1).
void pool_node_append(uint32_t src) {
    const uint32_t node = g_100bc090();
    std::memcpy(ptr(node + 0xc + w(node, 8) * 0x1c), ptr(src), 0x1c);
    ++w(g_100bc090(), 8);
}

}  // namespace

// Wie 0x10012cb0(i, j); ist dabei [0x100bbe50] != [0x100bc09c], zusätzlich aus den Ecken 0x100bbe60 + k*12 der
// Einträge [0x100bbe54]/[0x100bc094] (Reihenfolge nach [0x100bbffc]) und [0x100bb2da] eine Ebene bilden, damit
// Feld +0x10 der [[[0x100bbe58]+0xc]+0x9c] Ecken ab [0x100bc098] (0x1c Byte) setzen, mit [q+0xbc] != -1 die Farben
// +4 vorübergehend über 0x10015ae0 modulieren, das Ergebnis über 0x10016d20 zuschneiden und als Dreiecksfächer an den
// Poolknoten [0x100bc090] hängen (neuer Knoten über 0x10016cb0, wenn mehr als 0x80 Ecken). Die gesicherten Farben
// liegen wie im Original direkt vor den drei Eckzeigern (ab der 5. Ecke überschreiben sie diese). EAX: Ergebnis von
// 0x10012cb0, [[0x100bbe58]+0xc] oder wie im Original eine Stapeladresse hinter den gesicherten Farben.
// FUNCTION: D3D 0x10012d10
uint32_t __cdecl patch_vertex_plane_10012d10(int i, uint32_t j) {
    if (g_100bbe50() == g_100bc09c()) return entry_set_from_tables_10012cb0(i, static_cast<int>(j));
    entry_set_from_tables_10012cb0(i, static_cast<int>(j));
    uint8_t* tab = g_entries_100bbe60();
    uint32_t i0;
    uint32_t i1;
    if (g_100bbffc()) {
        i0 = g_100bbe54();
        i1 = g_100bc094();
    } else {
        i0 = g_100bc094();
        i1 = g_100bbe54();
    }
    uint32_t area[7];
    area[4] = u(tab + i0 * 12);
    area[5] = u(tab + i1 * 12);
    area[6] = u(tab + g_100bb2da() * 12u);
    const uint32_t q = w(g_100bbe58(), 0xc);
    uint32_t count = w(q, 0x9c);
    float pl[4];
    plane_from_points_x87(reinterpret_cast<const float*>(area[4]), reinterpret_cast<const float*>(area[5]),
                          reinterpret_cast<const float*>(area[6]), consts_100231b0() + 1, pl);
    if (w(q, 0xbc) != 0xffffffffu) {
        for (uint32_t k = 0; k < count; ++k) {
            const uint32_t v = g_100bc098() + k * 0x1c;
            w(v, 0x10) = plane_eval_bits(pl, ptr(v));
            const uint32_t v2 = g_100bc098() + k * 0x1c;
            const uint32_t c = w(v2, 4);
            if (k < 7) area[k] = c;
            colour_modulate_10015ae0(c, w(w(g_100bbe58(), 0xc), 0xbc), up(v2 + 4));
        }
    } else {
        for (uint32_t k = 0; k < count; ++k) {
            const uint32_t v = g_100bc098() + k * 0x1c;
            w(v, 0x10) = plane_eval_bits(pl, ptr(v));
        }
    }
    const uint32_t res = polygon_clip_to_boundary_10016d20()(g_100bc098(), 1, &count, &area[4], 3, g_100bc240(),
                                                             0x3f800000u, 0x3f800000u);
    if (count > 2) {
        uint32_t node = g_100bc090();
        if (w(node, 8) + count * 3 - 6 > 0x80) {
            node = pool_acquire_node_10016cb0(ptr(g_100bb3b8()), up(g_100bbe58() + 0x10));
            g_100bc090() = node;
        }
        if (node) {
            for (uint32_t k = 2; k < count; ++k) {
                pool_node_append(w(res, 0));
                pool_node_append(w(res, static_cast<int>((k - 1) * 8)));
                pool_node_append(w(res, static_cast<int>(k * 8)));
            }
        }
    }
    const uint32_t q2 = w(g_100bbe58(), 0xc);
    if (w(q2, 0xbc) == 0xffffffffu) return q2;
    for (uint32_t k = 0; k < count && k < 7; ++k) w(g_100bc098() + k * 0x1c, 4) = area[k];
    return u(area) + count * 4;
}
D3D_HOOK(0x10012d10, patch_vertex_plane_10012d10, "a1 50 be 0b 10 8b 0d 9c c0 0b 10");
