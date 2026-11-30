// Nachbauten aus D3D.dll, 0x10010000 bis 0x10017fff, Beleg ghidra/dump.py --modul D3D <adresse>.
// x87-Ketten (Zwischenwerte im Register) bitgleich als naked asm; wo das Original absolute Adressen liest, liest
// ein C++-Rahmen die Globals und reicht sie als Stapelargumente an einen naked Helfer weiter.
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
uint32_t& w(uint32_t addr, int offset) { return *reinterpret_cast<uint32_t*>(addr + offset); }
uint8_t* ptr(uint32_t addr) { return reinterpret_cast<uint8_t*>(addr); }

uint32_t& g_texture_preload_100284a8() { return d3d::global<uint32_t>(0x100284a8); }
char* g_texture_comparison_extension_100bb868() { return &d3d::global<char>(0x100bb868); }
char* g_texture_replace_extension_100bb96c() { return &d3d::global<char>(0x100bb96c); }
float& g_float_round_magic_10028808() { return d3d::global<float>(0x10028808); }
float* g_colour_scratch_100bc2a8() { return &d3d::global<float>(0x100bc2a8); }
float& g_vec_bias_100bc2f8() { return d3d::global<float>(0x100bc2f8); }
float& g_vec_scale_1002881c() { return d3d::global<float>(0x1002881c); }
float* g_point_100bb274() { return &d3d::global<float>(0x100bb274); }
uint32_t& g_100d2400() { return d3d::global<uint32_t>(0x100d2400); }
uint16_t& g_100bb2da() { return d3d::global<uint16_t>(0x100bb2da); }
uint32_t& g_100bb3bc() { return d3d::global<uint32_t>(0x100bb3bc); }
uint32_t& g_100bb2d0() { return d3d::global<uint32_t>(0x100bb2d0); }
uint32_t& g_100bb2cc() { return d3d::global<uint32_t>(0x100bb2cc); }
uint32_t& g_100bb3d8() { return d3d::global<uint32_t>(0x100bb3d8); }
uint32_t* g_100bc004() { return &d3d::global<uint32_t>(0x100bc004); }
uint8_t* g_entries_100bbe60() { return &d3d::global<uint8_t>(0x100bbe60); }
uint8_t* g_entries_100bbca8() { return &d3d::global<uint8_t>(0x100bbca8); }
float* g_100286cc() { return &d3d::global<float>(0x100286cc); }
float* g_10028730() { return &d3d::global<float>(0x10028730); }
float& g_100bb3e0() { return d3d::global<float>(0x100bb3e0); }
uint32_t& g_10028878() { return d3d::global<uint32_t>(0x10028878); }
uint32_t& g_1002887c() { return d3d::global<uint32_t>(0x1002887c); }
uint32_t& g_heap_alloc_flags_100bc410() { return d3d::global<uint32_t>(0x100bc410); }
uint32_t& g_100bc458() { return d3d::global<uint32_t>(0x100bc458); }
float& g_100bc460() { return d3d::global<float>(0x100bc460); }
float& g_100bc464() { return d3d::global<float>(0x100bc464); }
float& g_100bc440() { return d3d::global<float>(0x100bc440); }
float& g_float_zero_100231b0() { return d3d::global<float>(0x100231b0); }
float* g_plane_normals_100baaec() { return &d3d::global<float>(0x100baaec); }
float* g_plane_dists_100bb16c() { return &d3d::global<float>(0x100bb16c); }

// Adresse der Konstanten bei 0x100231b0 (0x100231c0 liegt 0x10 dahinter); für naked asm per CALL erreichbar.
const float* consts_100231b0() { return &g_float_zero_100231b0(); }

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
int __cdecl return_zero_10015910() { return 0; }
D3D_HOOK(0x10015910, return_zero_10015910, "33 c0 c3 90 90");

// FUNCTION: D3D 0x10016820
int __cdecl return_0x10_10016820() { return 0x10; }
D3D_HOOK(0x10016820, return_0x10_10016820, "b8 10 00 00 00");

// Ringliste aus Knoten {next, prev} mit Kopfknoten (0x10015e50 bis 0x10016000).
// FUNCTION: D3D 0x10015ff0
int __cdecl list_is_empty_10015ff0(uint32_t* head) { return reinterpret_cast<uint32_t*>(*head) == head ? 1 : 0; }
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
__declspec(naked) void __cdecl vec3_transform_affine_10015c30(const float* /*m*/, const float* /*v*/,
                                                             float* /*out*/) {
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
    scaled_offset_x87(s, reinterpret_cast<const float*>(g_100bb2cc()), reinterpret_cast<const float*>(e),
                      &g_100bb3e0(), reinterpret_cast<float*>(out));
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

uint32_t* up(uint32_t addr) { return reinterpret_cast<uint32_t*>(addr); }
uint32_t u(const void* p) { return reinterpret_cast<uint32_t>(p); }

uint32_t& g_100bc470() { return d3d::global<uint32_t>(0x100bc470); }
uint32_t& g_plane_count_100baaac() { return d3d::global<uint32_t>(0x100baaac); }
uint32_t& g_100bb21c() { return d3d::global<uint32_t>(0x100bb21c); }
uint32_t& g_100bb220() { return d3d::global<uint32_t>(0x100bb220); }
uint32_t& g_100bb224() { return d3d::global<uint32_t>(0x100bb224); }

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
int __cdecl heap_overhead_10016830() { return return_0x10_10016820() * 2 + 0x48; }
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
