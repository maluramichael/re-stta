// Nachbauten aus dem Adressbereich 0x530000 bis 0x53ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
auto* const list_remove = re::orig<int __cdecl(void*)>(0x53c030);
auto* const list_push_front = re::orig<int __cdecl(void*, void*)>(0x53c0c0);
auto* const bt_fatal = re::orig<int __cdecl(const char*, ...)>(0x531f30);

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
}  // namespace

// Bit 7 des Bytes idx&0xff in der Tabelle bei +0x280.
// FUNCTION: STTA 0x533480
int __cdecl table280_bit7_533480(void* p, uint32_t idx) {
    return at<uint8_t*>(p, 0x280)[idx & 0xff] >> 7;
}
RE_HOOK(0x533480, table280_bit7_533480, "8b 4c 24 04 8b 44 24 08");

// Löscht das Byte idx&0xff in den Tabellen bei +0x284 und +0x280.
// FUNCTION: STTA 0x533500
int __cdecl table280_284_clear_533500(void* p, uint32_t idx) {
    idx &= 0xff;
    at<uint8_t*>(p, 0x284)[idx] = 0;
    at<uint8_t*>(p, 0x280)[idx] = 0;
    return idx;
}
RE_HOOK(0x533500, table280_284_clear_533500, "8b 4c 24 04 8b 44 24 08");

// Index des niedrigsten gesetzten Bits, -1 bei 0.
// FUNCTION: STTA 0x53c5e0
int __cdecl lowest_set_bit_53c5e0(uint32_t v) {
    if (v == 0) return -1;
    int n = 0;
    while (!(v & 1)) {
        v >>= 1;
        ++n;
    }
    return n;
}
RE_HOOK(0x53c5e0, lowest_set_bit_53c5e0, "8b 4c 24 04 85 c9 75 04");

// Zähler +0x190 erhöhen, Eintrag [idx] = f * Eintrag [idx-1] (float-Feld ab Objektanfang), Eintrag zurück.
// FUNCTION: STTA 0x53c910
float __cdecl float_stack_mul_push_53c910(void* p, float f) {
    int idx = ++at(p, 0x190);
    at<float>(p, idx * 4) = f * at<float>(p, idx * 4 - 4);
    return at<float>(p, at(p, 0x190) * 4);
}
RE_HOOK(0x53c910, float_stack_mul_push_53c910, "8b 44 24 04 d9 44 24 08");

// Wurzel, aber bei x < g_volume_min (und bei NaN) der Wert aus 0x55c3a8. FSQRT in x87, Ergebnis in ST0.
// FUNCTION: STTA 0x53c9f0
__declspec(naked) float __cdecl sqrt_guarded_53c9f0(float) {
    __asm {
        fld dword ptr [esp + 4]
        mov eax, 0x55c324
        fcomp dword ptr [eax]
        fnstsw ax
        test ah, 1
        jnz low_value
        fld dword ptr [esp + 4]
        fsqrt
        ret
    low_value:
        mov eax, 0x55c3a8
        fld dword ptr [eax]
        ret
    }
}
RE_HOOK(0x53c9f0, sqrt_guarded_53c9f0, "d9 44 24 04 d8 1d 24 c3 55 00");

// Skalarprodukt zweier 3er-Vektoren, Summation in x87-Erweiterung wie im Original (z, y, dann x).
// FUNCTION: STTA 0x53d450
__declspec(naked) float __cdecl vec3_dot_53d450(const float*, const float*) {
    __asm {
        mov eax, [esp + 4]
        mov ecx, [esp + 8]
        fld dword ptr [eax + 8]
        fmul dword ptr [ecx + 8]
        fld dword ptr [eax + 4]
        fmul dword ptr [ecx + 4]
        faddp st(1), st
        fld dword ptr [eax]
        fmul dword ptr [ecx]
        faddp st(1), st
        ret
    }
}
RE_HOOK(0x53d450, vec3_dot_53d450, "8b 44 24 04 8b 4c 24 08");

// Zähler um 1 senken, bei Unterlauf Fehlermeldung und auf 0 setzen.
// FUNCTION: STTA 0x53d750
int __cdecl tqs_stack_pop_53d750(int* count) {
    int v = *count - 1;
    *count = v;
    if (v >= 0) return v;
    int r = bt_fatal(&re::global<const char>(0x5ad05c));  // "TQS stack underflow!"
    *count = 0;
    return r;
}
RE_HOOK(0x53d750, tqs_stack_pop_53d750, "56 8b 74 24 08 8b 06 48");

// Knoten aus seiner Liste lösen und vorn in die Liste bei +0x128 einhängen.
// FUNCTION: STTA 0x53daf0
int __cdecl list_move_to_front_128_53daf0(void* p, void* node) {
    list_remove(node);
    return list_push_front(static_cast<uint8_t*>(p) + 0x128, node);
}
RE_HOOK(0x53daf0, list_move_to_front_128_53daf0, "56 8b 74 24 0c 56");

// Kopiert 3 Werte nach p+0x28, gibt p+0x28 zurück.
// FUNCTION: STTA 0x53f260
void* __cdecl copy3_to_28_53f260(void* p, const int* v) {
    int* d = reinterpret_cast<int*>(static_cast<uint8_t*>(p) + 0x28);
    d[0] = v[0];
    d[1] = v[1];
    d[2] = v[2];
    return d;
}
RE_HOOK(0x53f260, copy3_to_28_53f260, "8b 44 24 04 8b 4c 24 08");

// ---- Weitere Nachbauten (Paket w5_3)

namespace {
auto* const list_init_53bf30 = re::orig<int __cdecl(void*)>(0x53bf30);
auto* const list_next_53bf90 = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const list_delete_53c010 = re::orig<int __cdecl(void*)>(0x53c010);
auto* const list_first_53c140 = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_delete_safe_539000 = re::orig<int __cdecl(void*)>(0x539000);
auto* const heap_alloc_zero_5323e0 = re::orig<void* __cdecl(void*, int)>(0x5323e0);
auto* const heap_free_532420 = re::orig<int __cdecl(void*)>(0x532420);
auto* const strcmpi_54e130 = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
auto* const input_device_count_5337f0 = re::orig<int __cdecl()>(0x5337f0);
auto* const input_device_at_5337a0 = re::orig<uint32_t* __cdecl(int)>(0x5337a0);
auto* const time_ticks_531b70 = re::orig<int __cdecl()>(0x531b70);
auto* const time_total_swapped_5374a0 = re::orig<uint64_t __cdecl()>(0x5374a0);
}  // namespace

// Löscht alle 10 Listen bei (p->2c)->8 + 0x4694 (Abstand 0x24), nullt die Zeiger, und löscht Bit 14 in dem Wort bei +0x3c.
// FUNCTION: STTA 0x530500
int __cdecl clear_10_lists_4694_530500(void* p) {
    uint8_t* inner = at<uint8_t*>(at<void*>(p, 0x2c), 8);
    at<uint32_t>(inner, 0x3c) &= ~0x4000u;
    int r = 0;
    uint8_t* e = inner + 0x4694;
    for (int i = 0; i < 10; ++i, e += 0x24) {
        r = *reinterpret_cast<int*>(e);
        if (r) {
            r = list_delete_safe_539000(reinterpret_cast<void*>(r));
            *reinterpret_cast<int*>(e) = 0;
        }
    }
    return r;
}
RE_HOOK(0x530500, clear_10_lists_4694_530500, "8b 44 24 04 56 57 bf 0a 00 00 00");

// 1, wenn Byte idx&0xff der Tabelle bei +0x284 gesetzt ist und in der Tabelle bei +0x280 nicht (b284 & ~b280 != 0).
// FUNCTION: STTA 0x5334a0
int __cdecl table_284_not_280_5334a0(void* p, uint32_t idx) {
    idx &= 0xff;
    uint8_t cur = at<uint8_t*>(p, 0x284)[idx];
    uint8_t prev = at<uint8_t*>(p, 0x280)[idx];
    return ((prev ^ cur) & cur) != 0;
}
RE_HOOK(0x5334a0, table_284_not_280_5334a0, "8b 54 24 04 8b 44 24 08");

// 1, wenn Byte idx&0xff der Tabelle bei +0x280 gesetzt ist und in der Tabelle bei +0x284 nicht (b280 & ~b284 != 0).
// FUNCTION: STTA 0x5334d0
int __cdecl table_280_not_284_5334d0(void* p, uint32_t idx) {
    idx &= 0xff;
    uint8_t cur = at<uint8_t*>(p, 0x280)[idx];
    uint8_t prev = at<uint8_t*>(p, 0x284)[idx];
    return ((prev ^ cur) & cur) != 0;
}
RE_HOOK(0x5334d0, table_280_not_284_5334d0, "8b 54 24 04 8b 44 24 08");

// Erstes Eingabegerät, dessen erstes Wort mit der Maske mask Treffer hat, sonst 0.
// FUNCTION: STTA 0x5337b0
uint32_t* __cdecl input_device_find_by_mask_5337b0(uint32_t mask) {
    for (int i = 0; i < input_device_count_5337f0(); ++i) {
        uint32_t* d = input_device_at_5337a0(i);
        if (d && (*d & mask)) return d;
    }
    return nullptr;
}
RE_HOOK(0x5337b0, input_device_find_by_mask_5337b0, "56 57 33 f6 e8 37 00 00 00");

// Setzt vier Werte bei +0x2ac bis +0x2b8, wenn p gültig ist und sein erstes Feld 1 ist. Gibt p zurück.
// FUNCTION: STTA 0x533820
void* __cdecl set_4_fields_2ac_533820(void* p, int a, int b, int c, int d) {
    if (p && at(p, 0) == 1) {
        at(p, 0x2ac) = a;
        at(p, 0x2b0) = b;
        at(p, 0x2b4) = c;
        at(p, 0x2b8) = d;
    }
    return p;
}
RE_HOOK(0x533820, set_4_fields_2ac_533820, "8b 44 24 04 85 c0 74 2d");

// Kopiert g_working_dir (samt Nullbyte) nach 0x5bc944, gibt die Länge samt Nullbyte zurück.
// FUNCTION: STTA 0x533cd0
int __cdecl copy_working_dir_533cd0() {
    const char* src = &re::global<char>(0x5bc840);
    int n = static_cast<int>(strlen(src)) + 1;
    memcpy(&re::global<char>(0x5bc944), src, n);
    return n;
}
RE_HOOK(0x533cd0, copy_working_dir_533cd0, "56 57 bf 40 c8 5b 00 83 c9 ff");

// Wenn Bit 0 im Flagwort des Eintrags i (Größe 0xb4, ab +0xa4 in g_anim_table) gesetzt ist: löschen und den Block
// bei +0x5c im Eintrag i (Größe 0x60) von g_spw_types freigeben. Ohne Bit kommt das Flagwort zurück.
// FUNCTION: STTA 0x5346b0
int __cdecl anim_release_spw_block_5346b0(int i) {
    uint8_t* tbl = re::global<uint8_t*>(0x869d54);
    uint32_t& flags = at<uint32_t>(tbl, 0xa4 + i * 0xb4);
    uint32_t f = flags;
    if (!(f & 1)) return static_cast<int>(f);
    flags = f & ~1u;
    uint8_t* spw = re::global<uint8_t*>(0x869d24);
    return heap_free_532420(at<void*>(spw, i * 0x60 + 0x5c));
}
RE_HOOK(0x5346b0, anim_release_spw_block_5346b0, "8b 4c 24 04 8b 15 54 9d 86 00");

// 2 * atan(p->10 / p->14 * tan(tan(x * k))), k aus 0x55c308. fpu_tan (0x53c5b0) und fpu_atan (0x53c5a0), x87 wie im Original.
// FUNCTION: STTA 0x535640
__declspec(naked) float __cdecl atan_ratio_tan_tan_535640(int, float) {
    __asm {
        fld dword ptr [esp + 8]
        mov eax, 0x55c308
        fmul dword ptr [eax]
        push ecx
        fstp dword ptr [esp]
        mov eax, 0x53c5b0
        call eax
        fstp dword ptr [esp + 0xc]
        mov eax, dword ptr [esp + 0xc]
        push eax
        mov eax, 0x53c5b0
        call eax
        mov eax, dword ptr [esp + 0xc]
        add esp, 4
        fld dword ptr [eax + 0x10]
        fdiv dword ptr [eax + 0x14]
        fmulp st(1), st
        fstp dword ptr [esp]
        mov eax, 0x53c5a0
        call eax
        add esp, 4
        fadd st(0), st(0)
        ret
    }
}
RE_HOOK(0x535640, atan_ratio_tan_tan_535640, "d9 44 24 08 d8 0d 08 c3 55 00");

// Setzt die Zeitwerte zurück: Summen auf 0, jetzt/vorher auf time_ticks, letzte Zeit auf time_total_swapped.
// FUNCTION: STTA 0x537460
int __cdecl time_reset_537460() {
    re::global<int>(0x869f4c) = 0;
    re::global<int>(0x869f58) = 0;
    int t = time_ticks_531b70();
    re::global<int>(0x869f54) = t;
    re::global<int>(0x869f70) = t;
    re::global<int>(0x869f40) = 0;
    uint64_t r = time_total_swapped_5374a0();
    re::global<uint32_t>(0x869f60) = static_cast<uint32_t>(r);
    re::global<uint32_t>(0x869f64) = static_cast<uint32_t>(r >> 32);
    return static_cast<int>(static_cast<uint32_t>(r));
}
RE_HOOK(0x537460, time_reset_537460, "c7 05 4c 9f 86 00 00 00 00 00");

// Sucht in der Tabelle (500 Zeiger, 0x869f3c) den Eintrag, dessen Name bei +0x14 (ohne Groß/Klein) name entspricht.
// FUNCTION: STTA 0x538280
void* __cdecl table_500_find_by_name_538280(const char* name) {
    for (int i = 0; i < 500; ++i) {
        uint8_t* e = re::global<uint8_t**>(0x869f3c)[i];
        if (e && strcmpi_54e130(reinterpret_cast<const char*>(e + 0x14), name) == 0) {
            return re::global<void**>(0x869f3c)[i];
        }
    }
    return nullptr;
}
RE_HOOK(0x538280, table_500_find_by_name_538280, "56 57 8b 7c 24 0c 33 f6");

// Sucht in der Tabelle (500 Zeiger, 0x869f3c) den Eintrag, dessen erstes Feld key ist, sonst 0.
// FUNCTION: STTA 0x5382c0
void* __cdecl table_500_find_by_key_5382c0(int key) {
    void** tbl = re::global<void**>(0x869f3c);
    for (int i = 0; i < 500; ++i) {
        void* e = tbl[i];
        if (e && at(e, 0) == key) return tbl[i];
    }
    return nullptr;
}
RE_HOOK(0x5382c0, table_500_find_by_key_5382c0, "56 8b 74 24 08 57");

// Summe der Werte bei +0x1c + c*0x34 für jedes Zeichen c der Zeichenkette s. Ohne p oder s kommt p zurück.
// FUNCTION: STTA 0x5384b0
int __cdecl string_sum_table_1c_5384b0(int p, const uint8_t* s) {
    if (!p || !s) return p;
    int sum = 0;
    for (; *s; ++s) {
        sum += *reinterpret_cast<int*>(p + 0x1c + *s * 0x34);
    }
    return sum;
}
RE_HOOK(0x5384b0, string_sum_table_1c_5384b0, "56 8b 74 24 08 85 f6");

// Knoten der Liste in 0x869d20, dessen Feld +0xc v ist, sonst 0.
// FUNCTION: STTA 0x539110
void* __cdecl list_869d20_find_c_539110(int v) {
    void* list = re::global<void*>(0x869d20);
    void* n = list_first_53c140(list);
    while (n) {
        if (at(n, 0xc) == v) return n;
        n = list_next_53bf90(re::global<void*>(0x869d20), n);
    }
    return nullptr;
}
RE_HOOK(0x539110, list_869d20_find_c_539110, "a1 20 9d 86 00 56 50");

// Löscht alle Knoten der Liste bei +0xd0 (list_delete_safe).
// FUNCTION: STTA 0x5391b0
int __cdecl list_d0_delete_all_5391b0(void* p) {
    void* l = static_cast<uint8_t*>(p) + 0xd0;
    void* n = list_first_53c140(l);
    while (n) {
        list_delete_safe_539000(n);
        n = list_first_53c140(l);
    }
    return 0;
}
RE_HOOK(0x5391b0, list_d0_delete_all_5391b0, "8b 44 24 04 56 8d b0 d0 00 00 00");

// Löscht alle Knoten der Liste bei +0x58 und dann p selbst (list_delete).
// FUNCTION: STTA 0x539c60
int __cdecl list_58_delete_all_and_self_539c60(void* p) {
    void* l = static_cast<uint8_t*>(p) + 0x58;
    void* n = list_first_53c140(l);
    while (n) {
        list_delete_53c010(n);
        n = list_first_53c140(l);
    }
    return list_delete_53c010(p);
}
RE_HOOK(0x539c60, list_58_delete_all_and_self_539c60, "56 57 8b 7c 24 0c 8d 77 58");

// Knoten der Liste bei +0xc, dessen Feld +0xc v ist, sonst 0.
// FUNCTION: STTA 0x539d40
void* __cdecl list_c_find_c_539d40(void* p, int v) {
    void* l = static_cast<uint8_t*>(p) + 0xc;
    void* n = list_first_53c140(l);
    while (n) {
        if (at(n, 0xc) == v) return n;
        n = list_next_53bf90(l, n);
    }
    return nullptr;
}
RE_HOOK(0x539d40, list_c_find_c_539d40, "8b 44 24 04 56 57 8d 70 0c");

// Legt einen Knoten (n + 0x35 Byte, aus dem Heap 0x869d34) an, initialisiert ihn und hängt ihn vorn in die Liste bei +0x58.
// FUNCTION: STTA 0x539e90
void* __cdecl list_58_new_node_539e90(void* p, int n) {
    void* node = heap_alloc_zero_5323e0(re::global<void*>(0x869d34), n + 0x35);
    if (node) {
        list_init_53bf30(node);
        list_push_front(static_cast<uint8_t*>(p) + 0x58, node);
    }
    return node;
}
RE_HOOK(0x539e90, list_58_new_node_539e90, "8b 44 24 08 8b 0d 34 9d 86 00");

// Läuft n Knoten in der Liste bei +0x58 vor (ab dem ersten), gibt den erreichten Knoten zurück.
// FUNCTION: STTA 0x539fe0
void* __cdecl list_58_advance_539fe0(void* p, int n) {
    void* l = static_cast<uint8_t*>(p) + 0x58;
    void* node = list_first_53c140(l);
    for (; n > 0; --n) node = list_next_53bf90(l, node);
    return node;
}
RE_HOOK(0x539fe0, list_58_advance_539fe0, "8b 44 24 04 56 57 8d 70 58");

// Aufrunden: __ftol (abgeschnitten) und eins dazu, wenn der Wert als int64 mit Null-Erweiterung nicht gleich x ist.
// Die Null-Erweiterung (FILD qword mit hohem Wort 0) steckt im Original, darum x87 wie dort.
// FUNCTION: STTA 0x53c1f0
__declspec(naked) int __cdecl ceil_to_int_53c1f0(float) {
    __asm {
        sub esp, 8
        fld dword ptr [esp + 0xc]
        mov eax, 0x54dd50
        call eax
        mov ecx, eax
        mov dword ptr [esp + 4], 0
        mov dword ptr [esp], ecx
        fild qword ptr [esp]
        fcomp dword ptr [esp + 0xc]
        fnstsw ax
        test ah, 0x40
        jnz equal
        inc ecx
    equal:
        mov eax, ecx
        add esp, 8
        ret
    }
}
RE_HOOK(0x53c1f0, ceil_to_int_53c1f0, "83 ec 08 d9 44 24 0c");

// 4x4-Einheitsmatrix (16 Floats). Gibt p zurück.
// FUNCTION: STTA 0x53c600
void* __cdecl matrix4_identity_53c600(void* p) {
    uint32_t* m = static_cast<uint32_t*>(p);
    m[0xf] = 0x3f800000;
    m[0xa] = 0x3f800000;
    m[5] = 0x3f800000;
    m[0] = 0x3f800000;
    m[0xe] = 0;
    m[0xd] = 0;
    m[0xc] = 0;
    m[0xb] = 0;
    m[9] = 0;
    m[8] = 0;
    m[7] = 0;
    m[6] = 0;
    m[4] = 0;
    m[3] = 0;
    m[2] = 0;
    m[1] = 0;
    return p;
}
RE_HOOK(0x53c600, matrix4_identity_53c600, "8b 44 24 04 b9 00 00 80 3f");

// Vektor (4 Floats, in) mal Matrix (4x4, zeilenweise) nach out, Summenreihenfolge und x87-Zwischenwerte wie im Original.
// FUNCTION: STTA 0x53c720
__declspec(naked) int __cdecl vec4_mul_matrix4_53c720(const float* m, const float* in, float* out) {
    __asm {
        mov eax, [esp + 4]
        mov ecx, [esp + 8]
        mov edx, [esp + 0xc]
        push esi
        add eax, 0x20
        mov esi, 4
    again:
        fld dword ptr [eax - 0x20]
        fmul dword ptr [ecx]
        fld dword ptr [eax - 0x10]
        fmul dword ptr [ecx + 4]
        add eax, 4
        add edx, 4
        dec esi
        faddp st(1), st(0)
        fld dword ptr [eax + 0xc]
        fmul dword ptr [ecx + 0xc]
        faddp st(1), st(0)
        fld dword ptr [ecx + 8]
        fmul dword ptr [eax - 4]
        faddp st(1), st(0)
        fstp dword ptr [edx - 4]
        jnz again
        pop esi
        ret
    }
}
RE_HOOK(0x53c720, vec4_mul_matrix4_53c720, "8b 44 24 04 8b 4c 24 08 8b 54 24 0c");

// Quadrat des Abstands zweier 3er-Vektoren (b - a), Summe in x87-Erweiterung: (dz*dz + dy*dy) + dx*dx.
// FUNCTION: STTA 0x53c960
__declspec(naked) float __cdecl vec3_dist_sq_53c960(const float* a, const float* b) {
    __asm {
        mov eax, [esp + 8]
        mov ecx, [esp + 4]
        fld dword ptr [eax]
        fsub dword ptr [ecx]
        fld dword ptr [eax + 4]
        fsub dword ptr [ecx + 4]
        fld dword ptr [eax + 8]
        fsub dword ptr [ecx + 8]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st(0)
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st(0)
        fstp st(3)
        fstp st(0)
        fstp st(0)
        ret
    }
}
RE_HOOK(0x53c960, vec3_dist_sq_53c960, "8b 44 24 08 8b 4c 24 04 d9 00");

// Kreuzprodukt a x b nach out, x87-Zwischenwerte wie im Original. Gibt a zurück.
// FUNCTION: STTA 0x53ca10
__declspec(naked) void* __cdecl vec3_cross_53ca10(const float* a, const float* b, float* out) {
    __asm {
        mov ecx, [esp + 8]
        mov eax, [esp + 4]
        mov edx, [esp + 0xc]
        fld dword ptr [ecx + 8]
        fmul dword ptr [eax + 4]
        fld dword ptr [eax + 8]
        fmul dword ptr [ecx + 4]
        fsubp st(1), st(0)
        fstp dword ptr [edx]
        fld dword ptr [eax + 8]
        fmul dword ptr [ecx]
        fld dword ptr [eax]
        fmul dword ptr [ecx + 8]
        fsubp st(1), st(0)
        fstp dword ptr [edx + 4]
        fld dword ptr [eax]
        fmul dword ptr [ecx + 4]
        fld dword ptr [ecx]
        fmul dword ptr [eax + 4]
        fsubp st(1), st(0)
        fstp dword ptr [edx + 8]
        ret
    }
}
RE_HOOK(0x53ca10, vec3_cross_53ca10, "8b 4c 24 08 8b 44 24 04 8b 54 24 0c");

// Speichert v bei +0x9c und legt die vier Bytes davon als Floats bei +0xa0 bis +0xac ab. Gibt 4 zurück.
// FUNCTION: STTA 0x53f280
int __cdecl set_packed_bytes_to_floats_9c_53f280(void* p, uint32_t v) {
    at<uint32_t>(p, 0x9c) = v;
    for (int i = 0; i < 4; ++i) {
        at<float>(p, 0xa0 + i * 4) = static_cast<float>(at<uint8_t>(p, 0x9c + i));
    }
    return 4;
}
RE_HOOK(0x53f280, set_packed_bytes_to_floats_9c_53f280, "8b 44 24 08 56 8b 74 24 08");

// ---- Welle 6, Paket 3 (65 bis 100 Byte)
namespace {
auto* const heap_alloc_w6 = re::orig<void* __cdecl(void*, int)>(0x532310);
auto* const list_push_back_w6 = re::orig<int __cdecl(void*, void*)>(0x53c0e0);
auto* const list_insert_sorted_w6 = re::orig<int __cdecl(void*, void*)>(0x53c050);
auto* const list_is_empty_w6 = re::orig<int __cdecl(void*)>(0x53c1a0);
auto* const list_take_first_w6 = re::orig<void* __cdecl(void*)>(0x53c100);
auto* const field8_set_w6 = re::orig<int __cdecl(void*, int)>(0x53bee0);
auto* const object_item_delete_w6 = re::orig<int __cdecl(void*)>(0x536bb0);
auto* const timer_delete_w6 = re::orig<int __cdecl(void*)>(0x537560);
auto* const return_zero_53f4f0_w6 = re::orig<int __cdecl(void*)>(0x53f4f0);
void*& g_main_heap_w6 = re::global<void*>(0x869d3c);
void*& g_heap_869f18_w6 = re::global<void*>(0x869f18);
void*& g_heap_869d34_w6 = re::global<void*>(0x869d34);
void*& g_heap_869f30_w6 = re::global<void*>(0x869f30);
void*& g_timers_ms_w6 = re::global<void*>(0x869f48);
void*& g_timers_w6 = re::global<void*>(0x869f2c);
void*& g_message_queue_w6 = re::global<void*>(0x869f20);
void*& g_list_869f24_w6 = re::global<void*>(0x869f24);

// Alle Zeitgeber der Liste list mit Feld +8 == key löschen, Anzahl zurück.
int timers_delete_by_key(void* list, int key) {
    int count = 0;
    void* n = list_first_53c140(list);
    if (!n) return 0;
    do {
        void* next = list_next_53bf90(list, n);
        if (at<int>(n, 8) == key) {
            count++;
            timer_delete_w6(n);
        }
        n = next;
    } while (n);
    return count;
}
}  // namespace

// Neuer Eintrag (0x14 Byte, genullt) in der Liste g_input_listeners (0x5bc1f0), Felder +8, +0xc, +0x10 = a, b, c.
// FUNCTION: STTA 0x533730
void* __cdecl input_listener_add_533730(int a, int b, int c) {
    void* n = heap_alloc_zero_5323e0(g_main_heap_w6, 0x14);
    if (n) {
        list_init_53bf30(n);
        list_push_front(&re::global<uint8_t>(0x5bc1f0), n);
        at(n, 8) = a;
        at(n, 0xc) = b;
        at(n, 0x10) = c;
    }
    return n;
}
RE_HOOK(0x533730, input_listener_add_533730, "a1 3c 9d 86 00 56 6a 14 50");

// Eintrag (0x18 Byte) mit Feld +0x10 = a, +0x14 = c, +0xc = 1, field8 = b in die sortierte Liste p+0x40.
// FUNCTION: STTA 0x535b80
void* __cdecl sorted_entry_add_40_535b80(uint8_t* p, int a, int b, int c) {
    if (!p) return nullptr;
    void* n = heap_alloc_w6(g_heap_869f18_w6, 0x18);
    if (n) {
        at(n, 0x10) = a;
        at(n, 0x14) = c;
        at(n, 0xc) = 1;
        field8_set_w6(n, b);
        list_insert_sorted_w6(p + 0x40, n);
    }
    return n;
}
RE_HOOK(0x535b80, sorted_entry_add_40_535b80, "56 57 8b 7c 24 0c 33 c0 85 ff");

// Zählerblock +0x14 um 1 verringern, bei 0 Block (+8) und Block freigeben; dann Knoten aus der Liste löschen.
// FUNCTION: STTA 0x535be0
void __cdecl entry_release_535be0(uint8_t* p) {
    if (!p) return;
    int* q = at<int*>(p, 0x14);
    if (q) {
        *q = *q - 1;
        if (*at<int*>(p, 0x14) == 0) {
            heap_free_532420(reinterpret_cast<void*>(at<int*>(p, 0x14)[2]));
            heap_free_532420(at<void*>(p, 0x14));
            at<int>(p, 0x14) = 0;
        }
    }
    list_delete_53c010(p);
}
RE_HOOK(0x535be0, entry_release_535be0, "56 8b 74 24 08 85 f6 74 39");

// Wie 0x535b80, aber in die sortierte Liste p+0x38.
// FUNCTION: STTA 0x535c60
void* __cdecl sorted_entry_add_38_535c60(uint8_t* p, int a, int b, int c) {
    if (!p) return nullptr;
    void* n = heap_alloc_w6(g_heap_869f18_w6, 0x18);
    if (n) {
        at(n, 0x10) = a;
        at(n, 0x14) = c;
        at(n, 0xc) = 1;
        field8_set_w6(n, b);
        list_insert_sorted_w6(p + 0x38, n);
    }
    return n;
}
RE_HOOK(0x535c60, sorted_entry_add_38_535c60, "56 57 8b 7c 24 0c 33 c0 85 ff");

// Knoten aus seiner Liste nehmen, field8 neu setzen, in die sortierte Liste des Eigners (+0x48 -> +0x40, sonst +0x50 -> +0x48) einfügen; gibt altes +8 zurück.
// FUNCTION: STTA 0x5365e0
int __cdecl entry_resort_5365e0(uint8_t* p, int x) {
    const int old = at<int>(p, 8);
    list_remove(p);
    field8_set_w6(p, x);
    if (at<int>(p, 0x48)) {
        list_insert_sorted_w6(at<uint8_t*>(p, 0x48) + 0x40, p);
    } else {
        list_insert_sorted_w6(at<uint8_t*>(p, 0x50) + 0x48, p);
    }
    return old;
}
RE_HOOK(0x5365e0, entry_resort_5365e0, "56 8b 74 24 08 57 56 8b 7e 08");

// Löscht alle Einträge der Liste p+0xd8; 1 wenn alle Löschungen gelungen sind.
// FUNCTION: STTA 0x536c20
int __cdecl object_items_delete_all_536c20(uint8_t* p) {
    int ok = 1;
    void* list = p + 0xd8;
    while (!list_is_empty_w6(list)) {
        if (!object_item_delete_w6(list_first_53c140(list))) ok = 0;
    }
    return ok;
}
RE_HOOK(0x536c20, object_items_delete_all_536c20, "8b 44 24 04 56 57 bf 01 00 00 00");

// Neuer Zeitgeber (0x20 Byte) in g_timers_ms (0x869f48): +8 = a, +0x10/+0x14 = b, +0xc = c (Zähler, wird erhöht), +0x18 = d, +0x1c = e.
// FUNCTION: STTA 0x5374d0
void* __cdecl timer_ms_add_5374d0(int a, int b, int* c, int d, int e) {
    void* n = heap_alloc_w6(g_heap_869f18_w6, 0x20);
    if (n) {
        at(n, 8) = a;
        at(n, 0x10) = b;
        at(n, 0x14) = b;
        at<int*>(n, 0xc) = c;
        at(n, 0x18) = d;
        at(n, 0x1c) = e;
        list_push_back_w6(g_timers_ms_w6, n);
        if (at<int*>(n, 0xc)) ++*at<int*>(n, 0xc);
    }
    return n;
}
RE_HOOK(0x5374d0, timer_ms_add_5374d0, "a1 18 9f 86 00 56 6a 20 50");

// Löscht alle Zeitgeber in g_timers_ms mit Feld +8 == key, Anzahl zurück.
// FUNCTION: STTA 0x5375b0
int __cdecl timers_ms_delete_by_key_5375b0(int key) { return timers_delete_by_key(g_timers_ms_w6, key); }
RE_HOOK(0x5375b0, timers_ms_delete_by_key_5375b0, "a1 48 9f 86 00 53 56 50");

// Neuer Zeitgeber (0x20 Byte) in g_timers (0x869f2c): +8 = a, +0xc = c (Zähler, wird erhöht), +0x10/+0x14 = b, +0x18 = d.
// FUNCTION: STTA 0x537610
void* __cdecl timer_add_537610(int a, int b, int* c, int d) {
    void* n = heap_alloc_w6(g_heap_869f18_w6, 0x20);
    if (n) {
        at(n, 8) = a;
        at<int*>(n, 0xc) = c;
        at(n, 0x10) = b;
        at(n, 0x14) = b;
        at(n, 0x18) = d;
        list_push_back_w6(g_timers_w6, n);
        if (c) ++*c;
    }
    return n;
}
RE_HOOK(0x537610, timer_add_537610, "a1 18 9f 86 00 56 57 6a 20 50");

// Löscht alle Zeitgeber in g_timers mit Feld +8 == key, Anzahl zurück.
// FUNCTION: STTA 0x537670
int __cdecl timers_delete_by_key_537670(int key) { return timers_delete_by_key(g_timers_w6, key); }
RE_HOOK(0x537670, timers_delete_by_key_537670, "a1 2c 9f 86 00 53 56 50");

// Referenzblock (0xc Byte: +0 = 1, +4 = size, +8 = Zeiger); p == 0 legt den Puffer der Größe size im Haupt-Heap an.
// FUNCTION: STTA 0x537910
void* __cdecl ref_block_new_537910(void* p, int size) {
    if (!p) p = heap_alloc_w6(g_main_heap_w6, size);
    void* q = heap_alloc_w6(g_heap_869f18_w6, 0xc);
    if (q) {
        at<void*>(q, 8) = p;
        at(q, 0) = 1;
        at(q, 4) = size;
    }
    return q;
}
RE_HOOK(0x537910, ref_block_new_537910, "56 8b 74 24 08 57 8b 7c 24 10 85 f6");

// Ruft fn(knoten, ctx) für alle Knoten der Liste und rekursiv ihrer Unterlisten (+0x18); bricht ab, wenn fn oder ein Unteraufruf nicht 1 liefert.
// FUNCTION: STTA 0x537b60
int __cdecl list_walk_recursive_537b60(void* list, int(__cdecl* fn)(void*, void*), void* ctx) {
    void* n = list_first_53c140(list);
    while (n) {
        int r = fn(n, ctx);
        if (r != 1) return r;
        r = list_walk_recursive_537b60(static_cast<uint8_t*>(n) + 0x18, fn, ctx);
        if (r != 1) return r;
        n = list_next_53bf90(list, n);
    }
    return 1;
}
RE_HOOK(0x537b60, list_walk_recursive_537b60, "53 55 8b 6c 24 0c 56 57 55");

// Nachricht (0x1c Byte) in g_message_queue (0x869f20): +8 = a, +0xc = rc (Zähler, wird erhöht), +0x10/+0x14/+0x18 = c, d, e.
// FUNCTION: STTA 0x537e20
int __cdecl message_queue_add_537e20(int a, int* rc, int c, int d, int e) {
    void* n = heap_alloc_w6(g_heap_869f30_w6, 0x1c);
    at(n, 0x10) = c;
    at(n, 0x14) = d;
    at(n, 0x18) = e;
    at(n, 8) = a;
    at<int*>(n, 0xc) = rc;
    if (rc) ++*rc;
    return list_push_back_w6(g_message_queue_w6, n);
}
RE_HOOK(0x537e20, message_queue_add_537e20, "a1 30 9f 86 00 6a 1c 50");

// Knoten p in die Liste q+0x18 umhängen (q == 0: Liste 0x869f24), +0x14 = q; gibt den alten Eigner zurück.
// FUNCTION: STTA 0x537f10
int __cdecl node_reparent_537f10(uint8_t* p, uint8_t* q) {
    const int old = at<int>(p, 0x14);
    list_remove(p);
    if (q) {
        list_push_back_w6(q + 0x18, p);
    } else {
        list_push_back_w6(g_list_869f24_w6, p);
    }
    at<uint8_t*>(p, 0x14) = q;
    return old;
}
RE_HOOK(0x537f10, node_reparent_537f10, "53 56 8b 74 24 0c 57 56 8b 5e 14");

// Summe der Tabellenwerte (Eintrag 0x34 Byte, Feld +0x1c) über die Zeichen von str, höchstens n Zeichen. base oder str == 0 gibt base.
// FUNCTION: STTA 0x5384f0
int __cdecl char_table_sum_5384f0(uint8_t* base, const uint8_t* str, int n) {
    if (!base || !str) return reinterpret_cast<int>(base);
    int sum = 0;
    if (str[0] == 0) return 0;
    for (int i = 0; i < n; i++) {
        sum += at<int>(base, 0x1c + str[i] * 0x34);
        if (str[i + 1] == 0) break;
    }
    return sum;
}
RE_HOOK(0x5384f0, char_table_sum_5384f0, "53 55 56 57 8b 7c 24 14 85 ff");

// Löscht aus der Liste p+0xd0 alle Knoten, deren Eintrag (+8)->+0xc gleich key ist (nach jeder gelungenen Löschung von vorn).
// FUNCTION: STTA 0x539150
int __cdecl list_d0_delete_by_key_539150(uint8_t* p, int key) {
    void* list = p + 0xd0;
    void* n = list_first_53c140(list);
    while (n) {
        if (at<int>(at<void*>(n, 8), 0xc) == key && list_delete_safe_539000(n) == 1) {
            n = list_first_53c140(list);
        } else {
            n = list_next_53bf90(list, n);
        }
    }
    return 0;
}
RE_HOOK(0x539150, list_d0_delete_by_key_539150, "8b 44 24 04 56 57 8d b8 d0 00 00 00");

// Block (0x1c Byte, genullt): +0 = a, Listen bei +4 und +0xc, +0x14 und +0x18 auf 0.
// FUNCTION: STTA 0x539c10
void* __cdecl block_with_two_lists_539c10(int a) {
    void* n = heap_alloc_zero_5323e0(g_heap_869d34_w6, 0x1c);
    if (n) {
        at(n, 0) = a;
        list_init_53bf30(static_cast<uint8_t*>(n) + 4);
        list_init_53bf30(static_cast<uint8_t*>(n) + 0xc);
        at(n, 0x14) = 0;
        at(n, 0x18) = 0;
    }
    return n;
}
RE_HOOK(0x539c10, block_with_two_lists_539c10, "a1 34 9d 86 00 56 6a 1c 50");

// Knoten der Liste p+4 mit Namen (+0xc) gleich name.
// FUNCTION: STTA 0x539ed0
void* __cdecl list_4_find_by_name_539ed0(uint8_t* p, const char* name) {
    void* n = list_first_53c140(p + 4);
    while (n) {
        if (_stricmp(reinterpret_cast<const char*>(static_cast<uint8_t*>(n) + 0xc), name) == 0) return n;
        n = list_next_53bf90(p + 4, n);
    }
    return nullptr;
}
RE_HOOK(0x539ed0, list_4_find_by_name_539ed0, "8b 44 24 04 53 56 57 8d 78 04");

// Nächster Knoten der Liste p+0x58 (nach after, bei 0 ab dem ersten) mit Feld +8 == key.
// FUNCTION: STTA 0x539f20
void* __cdecl list_58_find_next_by_key_539f20(uint8_t* p, void* after, int key) {
    void* list = p + 0x58;
    void* n = after ? list_next_53bf90(list, after) : list_first_53c140(list);
    while (n) {
        if (at<int>(n, 8) == key) return n;
        n = list_next_53bf90(list, n);
    }
    return nullptr;
}
RE_HOOK(0x539f20, list_58_find_next_by_key_539f20, "8b 44 24 08 56 85 c0 57");

// 4x4-Matrixprodukt (float, x87) wie im Original.
// FUNCTION: STTA 0x53c6c0
__declspec(naked) void __cdecl matrix4_multiply_53c6c0(const float*, const float*, float*) {
    __asm {
        mov eax, [esp + 4]
        push ebx
        mov ebx, [esp + 0xc]
        push ebp
        push esi
        push edi
        mov edi, [esp + 0x1c]
        lea ecx, [eax + 0x20]
        mov ebp, 4
    outer:
        lea eax, [ebx + 8]
        mov edx, edi
        mov esi, 4
    inner:
        fld dword ptr [eax - 4]
        fmul dword ptr [ecx - 0x10]
        fld dword ptr [eax - 8]
        fmul dword ptr [ecx - 0x20]
        add eax, 0x10
        add edx, 0x10
        dec esi
        faddp st(1), st(0)
        fld dword ptr [eax - 0xc]
        fmul dword ptr [ecx + 0x10]
        faddp st(1), st(0)
        fld dword ptr [ecx]
        fmul dword ptr [eax - 0x10]
        faddp st(1), st(0)
        fstp dword ptr [edx - 0x10]
        jnz inner
        add ecx, 4
        add edi, 4
        dec ebp
        jnz outer
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
}
RE_HOOK(0x53c6c0, matrix4_multiply_53c6c0, "8b 44 24 04 53 8b 5c 24 0c 55 56 57");

// 4x4-Drehmatrix für Winkel a nach m: cos, sin, -sin, cos, Rest Einheitsmatrix (cos und sin über 0x53c9d0, 0x53c9e0).
// FUNCTION: STTA 0x53cb30
__declspec(naked) void __cdecl matrix4_rotation_53cb30(float, float*) {
    __asm {
        push esi
        mov esi, [esp + 8]
        push esi
        mov eax, 0x53c9d0
        call eax
        fstp dword ptr [esp + 0xc]
        push esi
        mov eax, 0x53c9e0
        call eax
        fld dword ptr [esp + 0x10]
        mov eax, [esp + 0x14]
        mov edx, [esp + 0x10]
        add esp, 8
        xor ecx, ecx
        fstp dword ptr [eax]
        mov [eax + 0x14], edx
        mov edx, 0x3f800000
        fst dword ptr [eax + 4]
        fchs
        fstp dword ptr [eax + 0x10]
        mov [eax + 8], ecx
        mov [eax + 0x18], ecx
        mov [eax + 0x20], ecx
        mov [eax + 0x24], ecx
        mov [eax + 0x28], edx
        mov [eax + 0x30], ecx
        mov [eax + 0x34], ecx
        mov [eax + 0x38], ecx
        mov [eax + 0xc], ecx
        mov [eax + 0x1c], ecx
        mov [eax + 0x2c], ecx
        mov [eax + 0x3c], edx
        pop esi
        ret
    }
}
RE_HOOK(0x53cb30, matrix4_rotation_53cb30, "56 8b 74 24 08 56 e8 95 fe ff ff");

// Vierervektor normieren: Länge aus Summe der Quadrate (Start g_volume_min), > g_volume_min: auf Länge g_volume_max skalieren, sonst alle 0.
// FUNCTION: STTA 0x53cd80
__declspec(naked) void __cdecl vec4_normalize_53cd80(float*) {
    __asm {
        mov edx, [esp + 4]
        mov ecx, 4
        mov eax, 0x55c324
        fld dword ptr [eax]
        mov eax, edx
    sum_loop:
        fld dword ptr [eax]
        fld st(0)
        fmul st(0), st(1)
        add eax, 4
        dec ecx
        faddp st(2), st(0)
        fstp st(0)
        jnz sum_loop
        fsqrt
        mov eax, 0x55c324
        fcom dword ptr [eax]
        fnstsw ax
        test ah, 0x41
        jnz zero
        mov eax, 0x55c30c
        fdivr dword ptr [eax]
        mov eax, edx
        mov ecx, 4
    scale_loop:
        fld st(0)
        fmul dword ptr [eax]
        add eax, 4
        dec ecx
        fstp dword ptr [eax - 4]
        jnz scale_loop
        fstp st(0)
        ret
    zero:
        xor eax, eax
        mov [edx], eax
        mov [edx + 4], eax
        mov [edx + 8], eax
        fstp st(0)
        mov [edx + 0xc], eax
        ret
    }
}
RE_HOOK(0x53cd80, vec4_normalize_53cd80, "8b 54 24 04 b9 04 00 00 00");

// Setzt +0x100 = x und initialisiert die sechs Listen bei +0x108, +0x110, +0x130, +0x120, +0x118, +0x128.
// FUNCTION: STTA 0x53d9c0
int __cdecl six_lists_init_53d9c0(uint8_t* p, int x) {
    at(p, 0x100) = x;
    list_init_53bf30(p + 0x108);
    list_init_53bf30(p + 0x110);
    list_init_53bf30(p + 0x130);
    list_init_53bf30(p + 0x120);
    list_init_53bf30(p + 0x118);
    return list_init_53bf30(p + 0x128);
}
RE_HOOK(0x53d9c0, six_lists_init_53d9c0, "8b 44 24 08 56 8b 74 24 08");

// Block (0xe0c Byte) aus der Freiliste p+0x128 oder dem Heap p+0x100, +8 = 0, an list anhängen.
// FUNCTION: STTA 0x53daa0
void* __cdecl pooled_block_to_list_53daa0(uint8_t* p, void* list) {
    void* n = list_take_first_w6(p + 0x128);
    if (!n) {
        n = heap_alloc_w6(at<void*>(p, 0x100), 0xe0c);
        if (!n) return nullptr;
    }
    at(n, 8) = 0;
    list_push_back_w6(list, n);
    return n;
}
RE_HOOK(0x53daa0, pooled_block_to_list_53daa0, "56 57 8b 7c 24 0c 8d 87 28 01 00 00");

// Ruft return_zero_53f4f0 auf das erste Element der Liste p+0x54, bis sie leer ist; ein Ergebnis 0 macht den Rückgabewert 0.
// FUNCTION: STTA 0x53eb90
int __cdecl list_54_drain_53eb90(uint8_t* p) {
    int result = reinterpret_cast<int>(p);
    void* list = p + 0x54;
    void* n = list_first_53c140(list);
    if (!n) return result;
    do {
        if (!return_zero_53f4f0_w6(n)) result = 0;
        n = list_first_53c140(list);
    } while (n);
    return result;
}
RE_HOOK(0x53eb90, list_54_drain_53eb90, "8b 44 24 04 56 8d 70 54 56");
