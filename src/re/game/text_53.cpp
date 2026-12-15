// Nachbauten aus dem Adressbereich 0x530000 bis 0x53ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdarg>
#include <cstdint>
#include <cstring>

namespace {
uint8_t*& g_spw_types = re::global<uint8_t*>(0x869d24);
uint8_t*& g_anim_table = re::global<uint8_t*>(0x869d54);
uint8_t**& g_table_869f3c = re::global<uint8_t**>(0x869f3c);
void*& g_list_869d20 = re::global<void*>(0x869d20);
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
auto* const list_init = re::orig<int __cdecl(void*)>(0x53bf30);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const list_delete = re::orig<int __cdecl(void*)>(0x53c010);
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_delete_safe = re::orig<int __cdecl(void*)>(0x539000);
auto* const heap_alloc_zero = re::orig<void* __cdecl(void*, int)>(0x5323e0);
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
auto* const strcmpi_crt = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
auto* const input_device_count = re::orig<int __cdecl()>(0x5337f0);
auto* const input_device_at = re::orig<uint32_t* __cdecl(int)>(0x5337a0);
auto* const time_ticks = re::orig<int __cdecl()>(0x531b70);
auto* const time_total_swapped = re::orig<uint64_t __cdecl()>(0x5374a0);
}  // namespace

// Löscht alle 10 Listen bei (p->2c)->8 + 0x4694 (Abstand 0x24), nullt die Zeiger, und löscht Bit 14 in dem Wort bei
// +0x3c.
// FUNCTION: STTA 0x530500
int __cdecl clear_10_lists_4694_530500(void* p) {
    uint8_t* inner = at<uint8_t*>(at<void*>(p, 0x2c), 8);
    at<uint32_t>(inner, 0x3c) &= ~0x4000u;
    int r = 0;
    uint8_t* e = inner + 0x4694;
    for (int i = 0; i < 10; ++i, e += 0x24) {
        r = *reinterpret_cast<int*>(e);
        if (r) {
            r = list_delete_safe(reinterpret_cast<void*>(r));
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
    for (int i = 0; i < input_device_count(); ++i) {
        uint32_t* d = input_device_at(i);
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
    uint8_t* tbl = g_anim_table;
    uint32_t& flags = at<uint32_t>(tbl, 0xa4 + i * 0xb4);
    uint32_t f = flags;
    if (!(f & 1)) return static_cast<int>(f);
    flags = f & ~1u;
    uint8_t* spw = g_spw_types;
    return heap_free(at<void*>(spw, i * 0x60 + 0x5c));
}
RE_HOOK(0x5346b0, anim_release_spw_block_5346b0, "8b 4c 24 04 8b 15 54 9d 86 00");

// 2 * atan(p->10 / p->14 * tan(tan(x * k))), k aus 0x55c308. fpu_tan (0x53c5b0) und fpu_atan (0x53c5a0), x87 wie im
// Original.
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
    int t = time_ticks();
    re::global<int>(0x869f54) = t;
    re::global<int>(0x869f70) = t;
    re::global<int>(0x869f40) = 0;
    uint64_t r = time_total_swapped();
    re::global<uint32_t>(0x869f60) = static_cast<uint32_t>(r);
    re::global<uint32_t>(0x869f64) = static_cast<uint32_t>(r >> 32);
    return static_cast<int>(static_cast<uint32_t>(r));
}
RE_HOOK(0x537460, time_reset_537460, "c7 05 4c 9f 86 00 00 00 00 00");

// Sucht in der Tabelle (500 Zeiger, 0x869f3c) den Eintrag, dessen Name bei +0x14 (ohne Groß/Klein) name entspricht.
// FUNCTION: STTA 0x538280
void* __cdecl table_500_find_by_name_538280(const char* name) {
    for (int i = 0; i < 500; ++i) {
        uint8_t* e = g_table_869f3c[i];
        if (e && strcmpi_crt(reinterpret_cast<const char*>(e + 0x14), name) == 0) {
            return re::global<void**>(0x869f3c)[i];
        }
    }
    return nullptr;
}
RE_HOOK(0x538280, table_500_find_by_name_538280, "56 57 8b 7c 24 0c 33 f6");

// Sucht in der Tabelle (500 Zeiger, 0x869f3c) den Eintrag, dessen erstes Feld key ist, sonst 0.
// FUNCTION: STTA 0x5382c0
void* __cdecl table_500_find_by_key_5382c0(int key) {
    void** tbl = reinterpret_cast<void**>(g_table_869f3c);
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
    void* list = g_list_869d20;
    void* n = list_first(list);
    while (n) {
        if (at(n, 0xc) == v) return n;
        n = list_next(re::global<void*>(0x869d20), n);
    }
    return nullptr;
}
RE_HOOK(0x539110, list_869d20_find_c_539110, "a1 20 9d 86 00 56 50");

// Löscht alle Knoten der Liste bei +0xd0 (list_delete_safe).
// FUNCTION: STTA 0x5391b0
int __cdecl list_d0_delete_all_5391b0(void* p) {
    void* l = static_cast<uint8_t*>(p) + 0xd0;
    void* n = list_first(l);
    while (n) {
        list_delete_safe(n);
        n = list_first(l);
    }
    return 0;
}
RE_HOOK(0x5391b0, list_d0_delete_all_5391b0, "8b 44 24 04 56 8d b0 d0 00 00 00");

// Löscht alle Knoten der Liste bei +0x58 und dann p selbst (list_delete).
// FUNCTION: STTA 0x539c60
int __cdecl list_58_delete_all_and_self_539c60(void* p) {
    void* l = static_cast<uint8_t*>(p) + 0x58;
    void* n = list_first(l);
    while (n) {
        list_delete(n);
        n = list_first(l);
    }
    return list_delete(p);
}
RE_HOOK(0x539c60, list_58_delete_all_and_self_539c60, "56 57 8b 7c 24 0c 8d 77 58");

// Knoten der Liste bei +0xc, dessen Feld +0xc v ist, sonst 0.
// FUNCTION: STTA 0x539d40
void* __cdecl list_c_find_c_539d40(void* p, int v) {
    void* l = static_cast<uint8_t*>(p) + 0xc;
    void* n = list_first(l);
    while (n) {
        if (at(n, 0xc) == v) return n;
        n = list_next(l, n);
    }
    return nullptr;
}
RE_HOOK(0x539d40, list_c_find_c_539d40, "8b 44 24 04 56 57 8d 70 0c");

// Legt einen Knoten (n + 0x35 Byte, aus dem Heap 0x869d34) an, initialisiert ihn und hängt ihn vorn in die Liste bei
// +0x58.
// FUNCTION: STTA 0x539e90
void* __cdecl list_58_new_node_539e90(void* p, int n) {
    void* node = heap_alloc_zero(re::global<void*>(0x869d34), n + 0x35);
    if (node) {
        list_init(node);
        list_push_front(static_cast<uint8_t*>(p) + 0x58, node);
    }
    return node;
}
RE_HOOK(0x539e90, list_58_new_node_539e90, "8b 44 24 08 8b 0d 34 9d 86 00");

// Läuft n Knoten in der Liste bei +0x58 vor (ab dem ersten), gibt den erreichten Knoten zurück.
// FUNCTION: STTA 0x539fe0
void* __cdecl list_58_advance_539fe0(void* p, int n) {
    void* l = static_cast<uint8_t*>(p) + 0x58;
    void* node = list_first(l);
    for (; n > 0; --n) node = list_next(l, node);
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

// Vektor (4 Floats, in) mal Matrix (4x4, zeilenweise) nach out, Summenreihenfolge und x87-Zwischenwerte wie im
// Original.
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
auto* const heap_alloc = re::orig<void* __cdecl(void*, int)>(0x532310);
auto* const list_push_back = re::orig<int __cdecl(void*, void*)>(0x53c0e0);
auto* const list_insert_sorted = re::orig<int __cdecl(void*, void*)>(0x53c050);
auto* const list_is_empty = re::orig<int __cdecl(void*)>(0x53c1a0);
auto* const list_take_first = re::orig<void* __cdecl(void*)>(0x53c100);
auto* const field8_set_53bee0 = re::orig<int __cdecl(void*, int)>(0x53bee0);
auto* const object_item_delete = re::orig<int __cdecl(void*)>(0x536bb0);
auto* const timer_delete = re::orig<int __cdecl(void*)>(0x537560);
auto* const return_zero_53f4f0 = re::orig<int __cdecl(void*)>(0x53f4f0);
void*& g_main_heap = re::global<void*>(0x869d3c);
void*& g_heap_869f18_w6 = re::global<void*>(0x869f18);
void*& g_heap_869d34_w6 = re::global<void*>(0x869d34);
void*& g_heap_869f30_w6 = re::global<void*>(0x869f30);
void*& g_timers_ms = re::global<void*>(0x869f48);
void*& g_timers = re::global<void*>(0x869f2c);
void*& g_message_queue = re::global<void*>(0x869f20);
void*& g_list_869f24_w6 = re::global<void*>(0x869f24);

// Alle Zeitgeber der Liste list mit Feld +8 == key löschen, Anzahl zurück.
int timers_delete_by_key(void* list, int key) {
    int count = 0;
    void* n = list_first(list);
    if (!n) return 0;
    do {
        void* next = list_next(list, n);
        if (at<int>(n, 8) == key) {
            count++;
            timer_delete(n);
        }
        n = next;
    } while (n);
    return count;
}
}  // namespace

// Neuer Eintrag (0x14 Byte, genullt) in der Liste g_input_listeners (0x5bc1f0), Felder +8, +0xc, +0x10 = a, b, c.
// FUNCTION: STTA 0x533730
void* __cdecl input_listener_add_533730(int a, int b, int c) {
    void* n = heap_alloc_zero(g_main_heap, 0x14);
    if (n) {
        list_init(n);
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
    void* n = heap_alloc(g_heap_869f18_w6, 0x18);
    if (n) {
        at(n, 0x10) = a;
        at(n, 0x14) = c;
        at(n, 0xc) = 1;
        field8_set_53bee0(n, b);
        list_insert_sorted(p + 0x40, n);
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
            heap_free(reinterpret_cast<void*>(at<int*>(p, 0x14)[2]));
            heap_free(at<void*>(p, 0x14));
            at<int>(p, 0x14) = 0;
        }
    }
    list_delete(p);
}
RE_HOOK(0x535be0, entry_release_535be0, "56 8b 74 24 08 85 f6 74 39");

// Wie 0x535b80, aber in die sortierte Liste p+0x38.
// FUNCTION: STTA 0x535c60
void* __cdecl sorted_entry_add_38_535c60(uint8_t* p, int a, int b, int c) {
    if (!p) return nullptr;
    void* n = heap_alloc(g_heap_869f18_w6, 0x18);
    if (n) {
        at(n, 0x10) = a;
        at(n, 0x14) = c;
        at(n, 0xc) = 1;
        field8_set_53bee0(n, b);
        list_insert_sorted(p + 0x38, n);
    }
    return n;
}
RE_HOOK(0x535c60, sorted_entry_add_38_535c60, "56 57 8b 7c 24 0c 33 c0 85 ff");

// Knoten aus seiner Liste nehmen, field8 neu setzen, in die sortierte Liste des Eigners (+0x48 -> +0x40, sonst +0x50 ->
// +0x48) einfügen; gibt altes +8 zurück.
// FUNCTION: STTA 0x5365e0
int __cdecl entry_resort_5365e0(uint8_t* p, int x) {
    const int old = at<int>(p, 8);
    list_remove(p);
    field8_set_53bee0(p, x);
    if (at<int>(p, 0x48)) {
        list_insert_sorted(at<uint8_t*>(p, 0x48) + 0x40, p);
    } else {
        list_insert_sorted(at<uint8_t*>(p, 0x50) + 0x48, p);
    }
    return old;
}
RE_HOOK(0x5365e0, entry_resort_5365e0, "56 8b 74 24 08 57 56 8b 7e 08");

// Löscht alle Einträge der Liste p+0xd8; 1 wenn alle Löschungen gelungen sind.
// FUNCTION: STTA 0x536c20
int __cdecl object_items_delete_all_536c20(uint8_t* p) {
    int ok = 1;
    void* list = p + 0xd8;
    while (!list_is_empty(list)) {
        if (!object_item_delete(list_first(list))) ok = 0;
    }
    return ok;
}
RE_HOOK(0x536c20, object_items_delete_all_536c20, "8b 44 24 04 56 57 bf 01 00 00 00");

// Neuer Zeitgeber (0x20 Byte) in g_timers_ms (0x869f48): +8 = a, +0x10/+0x14 = b, +0xc = c (Zähler, wird erhöht), +0x18
// = d, +0x1c = e.
// FUNCTION: STTA 0x5374d0
void* __cdecl timer_ms_add_5374d0(int a, int b, int* c, int d, int e) {
    void* n = heap_alloc(g_heap_869f18_w6, 0x20);
    if (n) {
        at(n, 8) = a;
        at(n, 0x10) = b;
        at(n, 0x14) = b;
        at<int*>(n, 0xc) = c;
        at(n, 0x18) = d;
        at(n, 0x1c) = e;
        list_push_back(g_timers_ms, n);
        if (at<int*>(n, 0xc)) ++*at<int*>(n, 0xc);
    }
    return n;
}
RE_HOOK(0x5374d0, timer_ms_add_5374d0, "a1 18 9f 86 00 56 6a 20 50");

// Löscht alle Zeitgeber in g_timers_ms mit Feld +8 == key, Anzahl zurück.
// FUNCTION: STTA 0x5375b0
int __cdecl timers_ms_delete_by_key_5375b0(int key) {
    return timers_delete_by_key(g_timers_ms, key);
}
RE_HOOK(0x5375b0, timers_ms_delete_by_key_5375b0, "a1 48 9f 86 00 53 56 50");

// Neuer Zeitgeber (0x20 Byte) in g_timers (0x869f2c): +8 = a, +0xc = c (Zähler, wird erhöht), +0x10/+0x14 = b, +0x18 =
// d.
// FUNCTION: STTA 0x537610
void* __cdecl timer_add_537610(int a, int b, int* c, int d) {
    void* n = heap_alloc(g_heap_869f18_w6, 0x20);
    if (n) {
        at(n, 8) = a;
        at<int*>(n, 0xc) = c;
        at(n, 0x10) = b;
        at(n, 0x14) = b;
        at(n, 0x18) = d;
        list_push_back(g_timers, n);
        if (c) ++*c;
    }
    return n;
}
RE_HOOK(0x537610, timer_add_537610, "a1 18 9f 86 00 56 57 6a 20 50");

// Löscht alle Zeitgeber in g_timers mit Feld +8 == key, Anzahl zurück.
// FUNCTION: STTA 0x537670
int __cdecl timers_delete_by_key_537670(int key) {
    return timers_delete_by_key(g_timers, key);
}
RE_HOOK(0x537670, timers_delete_by_key_537670, "a1 2c 9f 86 00 53 56 50");

// Referenzblock (0xc Byte: +0 = 1, +4 = size, +8 = Zeiger); p == 0 legt den Puffer der Größe size im Haupt-Heap an.
// FUNCTION: STTA 0x537910
void* __cdecl ref_block_new_537910(void* p, int size) {
    if (!p) p = heap_alloc(g_main_heap, size);
    void* q = heap_alloc(g_heap_869f18_w6, 0xc);
    if (q) {
        at<void*>(q, 8) = p;
        at(q, 0) = 1;
        at(q, 4) = size;
    }
    return q;
}
RE_HOOK(0x537910, ref_block_new_537910, "56 8b 74 24 08 57 8b 7c 24 10 85 f6");

// Ruft fn(knoten, ctx) für alle Knoten der Liste und rekursiv ihrer Unterlisten (+0x18); bricht ab, wenn fn oder ein
// Unteraufruf nicht 1 liefert.
// FUNCTION: STTA 0x537b60
int __cdecl list_walk_recursive_537b60(void* list, int(__cdecl* fn)(void*, void*), void* ctx) {
    void* n = list_first(list);
    while (n) {
        int r = fn(n, ctx);
        if (r != 1) return r;
        r = list_walk_recursive_537b60(static_cast<uint8_t*>(n) + 0x18, fn, ctx);
        if (r != 1) return r;
        n = list_next(list, n);
    }
    return 1;
}
RE_HOOK(0x537b60, list_walk_recursive_537b60, "53 55 8b 6c 24 0c 56 57 55");

// Nachricht (0x1c Byte) in g_message_queue (0x869f20): +8 = a, +0xc = rc (Zähler, wird erhöht), +0x10/+0x14/+0x18 = c,
// d, e.
// FUNCTION: STTA 0x537e20
int __cdecl message_queue_add_537e20(int a, int* rc, int c, int d, int e) {
    void* n = heap_alloc(g_heap_869f30_w6, 0x1c);
    at(n, 0x10) = c;
    at(n, 0x14) = d;
    at(n, 0x18) = e;
    at(n, 8) = a;
    at<int*>(n, 0xc) = rc;
    if (rc) ++*rc;
    return list_push_back(g_message_queue, n);
}
RE_HOOK(0x537e20, message_queue_add_537e20, "a1 30 9f 86 00 6a 1c 50");

// Knoten p in die Liste q+0x18 umhängen (q == 0: Liste 0x869f24), +0x14 = q; gibt den alten Eigner zurück.
// FUNCTION: STTA 0x537f10
int __cdecl node_reparent_537f10(uint8_t* p, uint8_t* q) {
    const int old = at<int>(p, 0x14);
    list_remove(p);
    if (q) {
        list_push_back(q + 0x18, p);
    } else {
        list_push_back(g_list_869f24_w6, p);
    }
    at<uint8_t*>(p, 0x14) = q;
    return old;
}
RE_HOOK(0x537f10, node_reparent_537f10, "53 56 8b 74 24 0c 57 56 8b 5e 14");

// Summe der Tabellenwerte (Eintrag 0x34 Byte, Feld +0x1c) über die Zeichen von str, höchstens n Zeichen. base oder str
// == 0 gibt base.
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

// Löscht aus der Liste p+0xd0 alle Knoten, deren Eintrag (+8)->+0xc gleich key ist (nach jeder gelungenen Löschung von
// vorn).
// FUNCTION: STTA 0x539150
int __cdecl list_d0_delete_by_key_539150(uint8_t* p, int key) {
    void* list = p + 0xd0;
    void* n = list_first(list);
    while (n) {
        if (at<int>(at<void*>(n, 8), 0xc) == key && list_delete_safe(n) == 1) {
            n = list_first(list);
        } else {
            n = list_next(list, n);
        }
    }
    return 0;
}
RE_HOOK(0x539150, list_d0_delete_by_key_539150, "8b 44 24 04 56 57 8d b8 d0 00 00 00");

// Block (0x1c Byte, genullt): +0 = a, Listen bei +4 und +0xc, +0x14 und +0x18 auf 0.
// FUNCTION: STTA 0x539c10
void* __cdecl block_with_two_lists_539c10(int a) {
    void* n = heap_alloc_zero(g_heap_869d34_w6, 0x1c);
    if (n) {
        at(n, 0) = a;
        list_init(static_cast<uint8_t*>(n) + 4);
        list_init(static_cast<uint8_t*>(n) + 0xc);
        at(n, 0x14) = 0;
        at(n, 0x18) = 0;
    }
    return n;
}
RE_HOOK(0x539c10, block_with_two_lists_539c10, "a1 34 9d 86 00 56 6a 1c 50");

// Knoten der Liste p+4 mit Namen (+0xc) gleich name.
// FUNCTION: STTA 0x539ed0
void* __cdecl list_4_find_by_name_539ed0(uint8_t* p, const char* name) {
    void* n = list_first(p + 4);
    while (n) {
        if (_stricmp(reinterpret_cast<const char*>(static_cast<uint8_t*>(n) + 0xc), name) == 0) return n;
        n = list_next(p + 4, n);
    }
    return nullptr;
}
RE_HOOK(0x539ed0, list_4_find_by_name_539ed0, "8b 44 24 04 53 56 57 8d 78 04");

// Nächster Knoten der Liste p+0x58 (nach after, bei 0 ab dem ersten) mit Feld +8 == key.
// FUNCTION: STTA 0x539f20
void* __cdecl list_58_find_next_by_key_539f20(uint8_t* p, void* after, int key) {
    void* list = p + 0x58;
    void* n = after ? list_next(list, after) : list_first(list);
    while (n) {
        if (at<int>(n, 8) == key) return n;
        n = list_next(list, n);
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

// Vierervektor normieren: Länge aus Summe der Quadrate (Start g_volume_min), > g_volume_min: auf Länge g_float_one
// skalieren, sonst alle 0.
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
    list_init(p + 0x108);
    list_init(p + 0x110);
    list_init(p + 0x130);
    list_init(p + 0x120);
    list_init(p + 0x118);
    return list_init(p + 0x128);
}
RE_HOOK(0x53d9c0, six_lists_init_53d9c0, "8b 44 24 08 56 8b 74 24 08");

// Block (0xe0c Byte) aus der Freiliste p+0x128 oder dem Heap p+0x100, +8 = 0, an list anhängen.
// FUNCTION: STTA 0x53daa0
void* __cdecl pooled_block_to_list_53daa0(uint8_t* p, void* list) {
    void* n = list_take_first(p + 0x128);
    if (!n) {
        n = heap_alloc(at<void*>(p, 0x100), 0xe0c);
        if (!n) return nullptr;
    }
    at(n, 8) = 0;
    list_push_back(list, n);
    return n;
}
RE_HOOK(0x53daa0, pooled_block_to_list_53daa0, "56 57 8b 7c 24 0c 8d 87 28 01 00 00");

// Ruft return_zero_53f4f0 auf das erste Element der Liste p+0x54, bis sie leer ist; ein Ergebnis 0 macht den
// Rückgabewert 0.
// FUNCTION: STTA 0x53eb90
int __cdecl list_54_drain_53eb90(uint8_t* p) {
    int result = reinterpret_cast<int>(p);
    void* list = p + 0x54;
    void* n = list_first(list);
    if (!n) return result;
    do {
        if (!return_zero_53f4f0(n)) result = 0;
        n = list_first(list);
    } while (n);
    return result;
}
RE_HOOK(0x53eb90, list_54_drain_53eb90, "8b 44 24 04 56 8d 70 54 56");

// ---- Welle 7, Paket 3 (101 bis 160 Byte)
namespace {
auto* const heap_reset = re::orig<int __cdecl(void*)>(0x5322c0);
auto* const fields4_8_get_5322f0 = re::orig<void* __cdecl(void*, void**)>(0x5322f0);
auto* const heap_init = re::orig<void* __cdecl(void*, void*, const char*)>(0x532210);
auto* const message_deliver = re::orig<int __cdecl(void*, void*, int, int, int)>(0x537db0);
void*& g_heap_869f10_w7 = re::global<void*>(0x869f10);
void*& g_records_869d5c = re::global<void*>(0x869d5c);
}  // namespace

// Baut den Heap "SPW_FObjsMem_ReCreated" neu: altes Feld (56000 Byte, 500 Einträge à 0x70) freigeben, Heap
// zurücksetzen und neu anlegen, Feld neu belegen und bei allen Einträgen Bit 0 in +0x3c löschen.
// FUNCTION: STTA 0x532c10
void* __cdecl fobjs_heap_recreate_532c10() {
    heap_free(g_records_869d5c);
    heap_reset(g_heap_869f10_w7);
    void* size = nullptr;
    void* mem = fields4_8_get_5322f0(g_heap_869f10_w7, &size);
    g_heap_869f10_w7 = heap_init(mem, size, reinterpret_cast<const char*>(0x5ac644));
    g_records_869d5c = heap_alloc_zero(g_heap_869f10_w7, 0xdac0);
    for (uint32_t off = 0; off < 0xdac0; off += 0x70) {
        at<uint32_t>(g_records_869d5c, off + 0x3c) &= 0xfffffffeu;
    }
    return g_records_869d5c;
}
RE_HOOK(0x532c10, fobjs_heap_recreate_532c10, "51 a1 5c 9d 86 00 56 50");

// Stellt die Nachricht (a, b, c) allen Empfängern der Liste bei obj+0x18 zu. Die Nachrichtendaten msg (Zähler bei +0)
// werden je Zustellung gehalten und beim Zähler 0 freigegeben. Gibt 1 zurück.
// FUNCTION: STTA 0x537e70
int __cdecl message_send_to_list_537e70(void* obj, int* msg, int a, int b, int c) {
    if (obj) {
        void* list = static_cast<uint8_t*>(obj) + 0x18;
        if (!list_is_empty(list)) {
            void* n = list_first(list);
            while (n) {
                if (msg) ++msg[0];
                message_deliver(n, msg, a, b, c);
                if (msg && --msg[0] == 0) {
                    heap_free(reinterpret_cast<void*>(msg[2]));
                    heap_free(msg);
                    msg = nullptr;
                }
                n = list_next(list, n);
            }
        }
    }
    return 1;
}
RE_HOOK(0x537e70, message_send_to_list_537e70, "8b 44 24 04 53 55 56 85 c0 57");

// Löscht alle Nachrichten aus g_message_queue, deren Feld +8 gleich key ist (Daten bei +0xc mit Zähler freigeben).
// FUNCTION: STTA 0x538000
void __cdecl message_queue_remove_by_key_538000(int key) {
    void* n = list_first(g_message_queue);
    while (n) {
        void* next = list_next(g_message_queue, n);
        if (at<int>(n, 8) == key) {
            int* data = at<int*>(n, 0xc);
            if (data) {
                data[0]--;
                if (*at<int*>(n, 0xc) == 0) {
                    heap_free(reinterpret_cast<void*>(at<int*>(n, 0xc)[2]));
                    heap_free(at<int*>(n, 0xc));
                    at<int*>(n, 0xc) = nullptr;
                }
            }
            list_delete(n);
        }
        n = next;
    }
}
RE_HOOK(0x538000, message_queue_remove_by_key_538000, "a1 20 9f 86 00 56 50");

// Sucht das erste Wort in s: *start = erstes Zeichen ungleich ' ' (oder der erste '\n'), *count = Anzahl der Zeichen
// des Worts. Rückgabe: Zeiger hinter dem Wort (am trennenden Zeichen), 0 wenn kein Wort gefunden.
// FUNCTION: STTA 0x5389b0
char* __cdecl text_first_word_5389b0(char* s, char** start, int* count) {
    const int len = static_cast<int>(strlen(s));
    int i = 0;
    *start = nullptr;
    *count = 0;
    if (len > 0) {
        do {
            const char c = s[i];
            if (c == '\n') {
                if (*start) return s + i;
                *start = s + i;
                ++i;
                break;
            }
            if (c == ' ') {
                if (*start) return s + i;
            } else {
                ++*count;
                if (!*start) *start = s + i;
            }
            ++i;
        } while (i < len);
    }
    if (!*start) return nullptr;
    return s + i;
}
RE_HOOK(0x5389b0, text_first_word_5389b0, "53 8b 5c 24 08 55 56 57 8b fb");

// Löscht ein Objekt: die Kindliste bei +4 (jedes Kind mit Unterliste bei +0x58) und die Liste bei +0xc leeren,
// dann den Block freigeben. 0 wird übergangen.
// FUNCTION: STTA 0x539ca0
void __cdecl object_with_children_free_539ca0(void* p) {
    if (!p) return;
    void* child_list = static_cast<uint8_t*>(p) + 4;
    void* n = list_first(child_list);
    while (n) {
        void* next = list_next(child_list, n);
        void* sub = static_cast<uint8_t*>(n) + 0x58;
        while (void* x = list_first(sub)) list_delete(x);
        list_delete(n);
        n = next;
    }
    void* list = static_cast<uint8_t*>(p) + 0xc;
    while (void* x = list_first(list)) list_delete(x);
    heap_free(p);
}
RE_HOOK(0x539ca0, object_with_children_free_539ca0, "57 8b 7c 24 08 85 ff");

// Neuer Eintrag (0x10 Byte) in der Liste bei owner+0xc: +0xc = value, +8 per Methode 0x7c des Objekts
// (*owner)->0x74->8 (name, +8, 1) gefüllt, wenn value >= 0 und name != 0, sonst 0.
// FUNCTION: STTA 0x539d80
void* __cdecl owner_entry_add_539d80(void* owner, int value, int name) {
    void* n = heap_alloc_zero(g_heap_869d34_w6, 0x10);
    if (!n) return nullptr;
    list_init(n);
    list_push_back(static_cast<uint8_t*>(owner) + 0xc, n);
    if (value >= 0 && name != 0) {
        void* obj = at<void*>(owner, 0);
        void* vt = at<void*>(at<void*>(obj, 0x74), 8);
        auto fn = at<int(__cdecl*)(void*, int, void*, int)>(vt, 0x7c);
        fn(obj, name, static_cast<uint8_t*>(n) + 8, 1);
        at<int>(n, 0xc) = value;
        return n;
    }
    at<int>(n, 0xc) = value;
    at<int>(n, 8) = 0;
    return n;
}
RE_HOOK(0x539d80, owner_entry_add_539d80, "a1 34 9d 86 00 56 6a 10 50");

// Neuer Knoten (0x60 Byte): in die Liste parent+4 einhängen (+8 = parent), Name nach +0xc kopieren, +0x4c = a,
// +0x50 = b, +0x54 = -1, Unterliste bei +0x58 anlegen.
// FUNCTION: STTA 0x539e00
void* __cdecl named_node_add_539e00(void* parent, const char* name, int a, int b) {
    void* n = heap_alloc_zero(g_heap_869d34_w6, 0x60);
    if (!n) return nullptr;
    list_init(n);
    if (parent) {
        list_push_back(static_cast<uint8_t*>(parent) + 4, n);
        at<void*>(n, 8) = parent;
    }
    strcpy(reinterpret_cast<char*>(static_cast<uint8_t*>(n) + 0xc), name);
    at<int>(n, 0x50) = b;
    at<int>(n, 0x4c) = a;
    at<int>(n, 0x54) = -1;
    list_init(static_cast<uint8_t*>(n) + 0x58);
    return n;
}
RE_HOOK(0x539e00, named_node_add_539e00, "a1 34 9d 86 00 53 6a 60 50");

// Sucht in der Liste obj+0x58 den Knoten, dessen Name bei +0x34 (ohne Groß/Klein) name entspricht. *out_index =
// Position (oder -1), falls out_index != 0. Rückgabe: Knoten oder 0.
// FUNCTION: STTA 0x539f70
void* __cdecl child_find_by_name_539f70(void* obj, const char* name, int* out_index) {
    void* list = static_cast<uint8_t*>(obj) + 0x58;
    int idx = 0;
    void* n = list_first(list);
    while (n) {
        if (strcmpi_crt(reinterpret_cast<const char*>(static_cast<uint8_t*>(n) + 0x34), name) == 0) {
            if (out_index) *out_index = idx;
            return n;
        }
        n = list_next(list, n);
        ++idx;
    }
    if (out_index) *out_index = -1;
    return nullptr;
}
RE_HOOK(0x539f70, child_find_by_name_539f70, "8b 44 24 04 53 55 56 57 8d 78 58");

// Addiert die Konstante 0x5ad044 (Rundungstrick) auf vier Floats in[0..3], legt sie als in[2], in[1], in[0], in[3] in
// die Globals 0x5be610 bis 0x5be61c und packt deren unterste Bytes (Byte 0 = in[2], 1 = in[1], 2 = in[0], 3 = in[3]) in
// *out.
// FUNCTION: STTA 0x53c640
__declspec(naked) void __cdecl pack_floats_to_rgba_53c640(const float*, uint32_t*) {
    __asm {
        push ebp
        mov ebp, esp
        push ebx
        push esi
        push edi
        mov eax, [ebp + 8]
        mov ebx, 0x5be610
        mov ecx, [ebp + 0xc]
        fld dword ptr ds:[0x5ad044]
        fadd dword ptr [eax]
        fld dword ptr ds:[0x5ad044]
        fadd dword ptr [eax + 4]
        fld dword ptr ds:[0x5ad044]
        fadd dword ptr [eax + 8]
        fld dword ptr ds:[0x5ad044]
        fadd dword ptr [eax + 0xc]
        fxch st(3)
        fstp dword ptr [ebx + 8]
        fstp dword ptr [ebx]
        fstp dword ptr [ebx + 4]
        fstp dword ptr [ebx + 0xc]
        mov esi, [ebx]
        mov edi, [ebx + 4]
        shl edi, 8
        and esi, 0xff
        mov edx, [ebx + 8]
        and edi, 0xff00
        shl edx, 0x10
        or esi, edi
        mov edi, [ebx + 0xc]
        and edx, 0xff0000
        shl edi, 0x18
        or esi, edx
        or esi, edi
        mov [ecx], esi
        pop edi
        pop esi
        pop ebx
        pop ebp
        ret
    }
}
RE_HOOK(0x53c640, pack_floats_to_rgba_53c640, "55 8b ec 53 56 57 8b 45 08");

// Transformiert den Vektor v (3 Floats) mit der Matrix m (Zeilenstrid 4 Floats), plus Konstante 0x5be660 auf jede
// Komponente; Ergebnis nach out. x87-Reihenfolge wie im Original.
// FUNCTION: STTA 0x53c7d0
__declspec(naked) void __cdecl matrix_transform_vec3_53c7d0(const float* m, const float* v, float* out) {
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
        fadd dword ptr ds:[0x5be660]
        fxch st(1)
        fadd dword ptr ds:[0x5be660]
        fxch st(2)
        fadd dword ptr ds:[0x5be660]
        fxch st(1)
        fstp dword ptr [edx]
        fstp dword ptr [edx + 8]
        fstp dword ptr [edx + 4]
        pop ebx
        pop ebp
        ret
    }
}
RE_HOOK(0x53c7d0, matrix_transform_vec3_53c7d0, "55 8b ec 53 8b 5d 08 8b 4d 0c");

// Quaternionenprodukt zweier Vierer-Floats a, b nach out, als Bytes des Originals (x87-Reihenfolge, die Kodierung
// der FSUBP-Befehle bleibt so unverändert, Assemblerschreibweisen für FSUBP sind uneinheitlich).
// FUNCTION: STTA 0x53cef0
__declspec(naked) void __cdecl quat_mul_53cef0(const float* a, const float* b, float* out) {
    __asm {
        _emit 0x55  // PUSH EBP
        _emit 0x8b  // MOV EBP,ESP
        _emit 0xec
        _emit 0x53  // PUSH EBX
        _emit 0x8b  // MOV EBX,dword ptr [EBP + 0x8]
        _emit 0x5d
        _emit 0x08
        _emit 0x8b  // MOV ECX,dword ptr [EBP + 0xc]
        _emit 0x4d
        _emit 0x0c
        _emit 0x8b  // MOV EDX,dword ptr [EBP + 0x10]
        _emit 0x55
        _emit 0x10
        _emit 0xd9  // FLD dword ptr [EBX]
        _emit 0x03
        _emit 0xd8  // FMUL dword ptr [ECX + 0xc]
        _emit 0x49
        _emit 0x0c
        _emit 0xd9  // FLD dword ptr [EBX]
        _emit 0x03
        _emit 0xd8  // FMUL dword ptr [ECX + 0x8]
        _emit 0x49
        _emit 0x08
        _emit 0xd9  // FLD dword ptr [EBX + 0x4]
        _emit 0x43
        _emit 0x04
        _emit 0xd8  // FMUL dword ptr [ECX + 0x8]
        _emit 0x49
        _emit 0x08
        _emit 0xd9  // FLD dword ptr [EBX + 0x4]
        _emit 0x43
        _emit 0x04
        _emit 0xd8  // FMUL dword ptr [ECX + 0xc]
        _emit 0x49
        _emit 0x0c
        _emit 0xd9  // FLD dword ptr [EBX + 0x8]
        _emit 0x43
        _emit 0x08
        _emit 0xd8  // FMUL dword ptr [ECX + 0x4]
        _emit 0x49
        _emit 0x04
        _emit 0xd9  // FLD dword ptr [EBX + 0x8]
        _emit 0x43
        _emit 0x08
        _emit 0xd8  // FMUL dword ptr [ECX]
        _emit 0x09
        _emit 0xd9  // FLD dword ptr [EBX + 0xc]
        _emit 0x43
        _emit 0x0c
        _emit 0xd8  // FMUL dword ptr [ECX]
        _emit 0x09
        _emit 0xd9  // FLD dword ptr [EBX + 0xc]
        _emit 0x43
        _emit 0x0c
        _emit 0xd8  // FMUL dword ptr [ECX + 0x4]
        _emit 0x49
        _emit 0x04
        _emit 0xd9  // FXCH ST3
        _emit 0xcb
        _emit 0xde  // FSUBP ST7,ST0
        _emit 0xef
        _emit 0xde  // FADDP ST4,ST0
        _emit 0xc4
        _emit 0xde  // FSUBP ST4,ST0
        _emit 0xec
        _emit 0xde  // FADDP
        _emit 0xc1
        _emit 0xd9  // FXCH
        _emit 0xc9
        _emit 0xde  // FADDP ST3,ST0
        _emit 0xc3
        _emit 0xd9  // FLD dword ptr [EBX]
        _emit 0x03
        _emit 0xd8  // FMUL dword ptr [ECX + 0x4]
        _emit 0x49
        _emit 0x04
        _emit 0xd9  // FLD dword ptr [EBX + 0x4]
        _emit 0x43
        _emit 0x04
        _emit 0xd8  // FMUL dword ptr [ECX]
        _emit 0x09
        _emit 0xd9  // FLD dword ptr [EBX]
        _emit 0x03
        _emit 0xd8  // FMUL dword ptr [ECX]
        _emit 0x09
        _emit 0xd9  // FLD dword ptr [EBX + 0x4]
        _emit 0x43
        _emit 0x04
        _emit 0xd8  // FMUL dword ptr [ECX + 0x4]
        _emit 0x49
        _emit 0x04
        _emit 0xd9  // FXCH ST2
        _emit 0xca
        _emit 0xde  // FSUBP ST3,ST0
        _emit 0xeb
        _emit 0xd9  // FLD dword ptr [EBX + 0x8]
        _emit 0x43
        _emit 0x08
        _emit 0xd8  // FMUL dword ptr [ECX + 0x8]
        _emit 0x49
        _emit 0x08
        _emit 0xd9  // FXCH
        _emit 0xc9
        _emit 0xde  // FADDP ST2,ST0
        _emit 0xc2
        _emit 0xd9  // FLD dword ptr [EBX + 0xc]
        _emit 0x43
        _emit 0x0c
        _emit 0xd8  // FMUL dword ptr [ECX + 0xc]
        _emit 0x49
        _emit 0x0c
        _emit 0xd9  // FLD dword ptr [EBX + 0x8]
        _emit 0x43
        _emit 0x08
        _emit 0xd8  // FMUL dword ptr [ECX + 0xc]
        _emit 0x49
        _emit 0x0c
        _emit 0xd9  // FXCH ST2
        _emit 0xca
        _emit 0xde  // FSUBP
        _emit 0xe9
        _emit 0xd9  // FXCH
        _emit 0xc9
        _emit 0xd9  // FLD dword ptr [EBX + 0xc]
        _emit 0x43
        _emit 0x0c
        _emit 0xd8  // FMUL dword ptr [ECX + 0x8]
        _emit 0x49
        _emit 0x08
        _emit 0xd9  // FXCH ST3
        _emit 0xcb
        _emit 0xde  // FSUBP ST2,ST0
        _emit 0xea
        _emit 0xde  // FADDP ST3,ST0
        _emit 0xc3
        _emit 0xd9  // FXCH
        _emit 0xc9
        _emit 0xde  // FADDP ST2,ST0
        _emit 0xc2
        _emit 0xd9  // FXCH ST3
        _emit 0xcb
        _emit 0xde  // FSUBP ST2,ST0
        _emit 0xea
        _emit 0xd9  // FXCH ST3
        _emit 0xcb
        _emit 0xd9  // FSTP dword ptr [EDX]
        _emit 0x1a
        _emit 0xd9  // FSTP dword ptr [EDX + 0x4]
        _emit 0x5a
        _emit 0x04
        _emit 0xd9  // FSTP dword ptr [EDX + 0xc]
        _emit 0x5a
        _emit 0x0c
        _emit 0xd9  // FSTP dword ptr [EDX + 0x8]
        _emit 0x5a
        _emit 0x08
        _emit 0x5b  // POP EBX
        _emit 0x5d  // POP EBP
        _emit 0xc3  // RET
    }
}
RE_HOOK(0x53cef0, quat_mul_53cef0, "55 8b ec 53 8b 5d 08 8b 4d 0c");

// Negiert den Vierer-Vektor (vec4_negate 0x53cf90), wenn die höchste von w nach x gesehen erste Komponente ungleich
// g_volume_min (0x55c324) kleiner ist als diese (NaN gilt als kleiner, wie im Original über C0).
// FUNCTION: STTA 0x53cfb0
__declspec(naked) void __cdecl vec4_negate_if_leading_below_53cfb0(float*) {
    __asm {
        mov ecx, [esp + 4]
        fld dword ptr [ecx + 0xc]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 1
        jz L1
        push ecx
        mov eax, 0x53cf90
        call eax
        add esp, 4
        ret
    L1:
        fld dword ptr [ecx + 0xc]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz Lend
        fld dword ptr [ecx + 8]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 1
        jz L2
        push ecx
        mov eax, 0x53cf90
        call eax
        add esp, 4
        ret
    L2:
        fld dword ptr [ecx + 8]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz Lend
        fld dword ptr [ecx + 4]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 1
        jz L3
        push ecx
        mov eax, 0x53cf90
        call eax
        add esp, 4
        ret
    L3:
        fld dword ptr [ecx + 4]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz Lend
        fld dword ptr [ecx]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 1
        jz Lend
        push ecx
        mov eax, 0x53cf90
        call eax
        pop ecx
    Lend:
        ret
    }
}
RE_HOOK(0x53cfb0, vec4_negate_if_leading_below_53cfb0, "8b 4c 24 04 d9 41 0c");

// Dreht den Vektor v (3 Floats) mit der Matrix m rückwärts (Spalten statt Zeilen, transponierte Anwendung) und skaliert
// jede Komponente mit der Konstante 0x5ad058. x87-Reihenfolge wie im Original.
// FUNCTION: STTA 0x53d6a0
__declspec(naked) void __cdecl matrix_transform_vec3_transposed_53d6a0(const float* m, const float* v, float* out) {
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
        fmul dword ptr ds:[0x5ad058]
        fxch st(1)
        fmul dword ptr ds:[0x5ad058]
        fxch st(2)
        fmul dword ptr ds:[0x5ad058]
        fxch st(1)
        fstp dword ptr [edx]
        fstp dword ptr [edx + 8]
        fstp dword ptr [edx + 4]
        pop ebx
        pop ebp
        ret
    }
}
RE_HOOK(0x53d6a0, matrix_transform_vec3_transposed_53d6a0, "55 8b ec 53 8b 5d 08 8b 4d 0c");

// Hängt den Knoten n aus seiner Liste aus, verschiebt alle Einträge seiner Unterliste (+8, Einträge liegen 8 Byte vor
// dem Listenknoten) an den Anfang der Liste bei (n->0x10)->0xe0 + 0x1dfc und fügt n hinten in die Liste (n->0x10) +
// 0xf8 ein.
// FUNCTION: STTA 0x53f1f0
int __cdecl node_move_children_and_requeue_53f1f0(void* n) {
    list_remove(n);
    void* sub = static_cast<uint8_t*>(n) + 8;
    if (!list_is_empty(sub)) {
        do {
            uint8_t* item = static_cast<uint8_t*>(list_take_first(sub)) - 8;
            list_remove(item);
            uint8_t* owner = at<uint8_t*>(n, 0x10);
            list_push_front(at<uint8_t*>(owner, 0xe0) + 0x1dfc, item);
        } while (!list_is_empty(sub));
    }
    return list_push_back(at<uint8_t*>(n, 0x10) + 0xf8, n);
}
RE_HOOK(0x53f1f0, node_move_children_and_requeue_53f1f0, "53 8b 5c 24 08 57 53 e8 34 ce ff ff");

// ---- Welle 8, Paket 9 (10 bis 250 Byte)
namespace {
auto* const return_16_532850 = re::orig<int __cdecl()>(0x532850);
auto* const input_dispatch = re::orig<int __cdecl(void*, int, int, int)>(0x5381c0);
auto* const receiver_block_1 = re::orig<int __cdecl(void*, void*)>(0x538350);
auto* const receiver_unblock_1 = re::orig<int __cdecl(void*, void*)>(0x5383a0);
auto* const memcpy_backward_545550 = re::orig<void* __cdecl(void*, const void*, int)>(0x545550);
auto* const strcpy_5453b0 = re::orig<void* __cdecl(void*, const char*)>(0x5453b0);
void*& g_objects = re::global<void*>(0x869d58);
void*& g_views = re::global<void*>(0x869f50);
void*& g_heap_869f28 = re::global<void*>(0x869f28);
const float& g_volume_min = re::global<const float>(0x55c324);
const float& g_float_one = re::global<const float>(0x55c30c);

// Rumpf von table_entry_set_537960: args zeigt auf die 13 Stapelwörter des Aufrufs (Index + 12 Werte).
int table_entry_set_impl(const int* args) {
    uint8_t** slot = &re::global<uint8_t**>(0x869f3c)[args[0]];
    uint8_t* e = *slot;
    if (!e) {
        e = static_cast<uint8_t*>(heap_alloc(g_heap_869f28, 0x34));
        if (!e) return 0;
        *slot = e;
    } else {
        int* rc = at<int*>(e, 0x10);
        if (rc) {
            --*rc;
            if (*rc == 0) {
                heap_free(reinterpret_cast<void*>(rc[2]));
                heap_free(rc);
                at<int*>(e, 0x10) = nullptr;
            }
        }
    }
    memcpy_backward_545550(e, args, 0x34);
    int* rc = at<int*>(e, 0x10);
    if (rc) ++*rc;
    return 1;
}
}  // namespace

// return_16 * 2 + 0x48.
// FUNCTION: STTA 0x532860
int __cdecl return16_double_plus_48_532860() {
    return return_16_532850() * 2 + 0x48;
}
RE_HOOK(0x532860, return16_double_plus_48_532860, "e8 eb ff ff ff 8d 44 00 48");

// Zähler +0x1900 des Matrixstapels auf 0, Matrix 0 (am Anfang) auf Einheitsmatrix. Gibt p zurück.
// FUNCTION: STTA 0x53c850
void* __cdecl matrix_stack_reset_53c850(uint8_t* p) {
    at(p, 0x1900) = 0;
    return matrix4_identity_53c600(p);
}
RE_HOOK(0x53c850, matrix_stack_reset_53c850, "8b 44 24 04 50");

// FUNCTION: STTA 0x530c90
int __cdecl input_dispatch_1714_530c90(void* a) {
    return input_dispatch(a, 0x1714, 0, 0);
}
RE_HOOK(0x530c90, input_dispatch_1714_530c90, "8b 44 24 04 6a 00 6a 00");

// FUNCTION: STTA 0x530ce0
int __cdecl input_dispatch_1716_530ce0(void* a) {
    return input_dispatch(a, 0x1716, 0, 0);
}
RE_HOOK(0x530ce0, input_dispatch_1716_530ce0, "8b 44 24 04 6a 00 6a 00");

// FUNCTION: STTA 0x530d00
int __cdecl input_dispatch_1718_530d00(void* a) {
    return input_dispatch(a, 0x1718, 0, 0);
}
RE_HOOK(0x530d00, input_dispatch_1718_530d00, "8b 44 24 04 6a 00 6a 00");

// Byte idx&0xff der Tabelle bei +0x280 (nullerweitert).
// FUNCTION: STTA 0x533550
uint32_t __cdecl table280_byte_533550(void* p, uint32_t idx) {
    return at<uint8_t*>(p, 0x280)[idx & 0xff];
}
RE_HOOK(0x533550, table280_byte_533550, "8b 4c 24 04 8b 44 24 08");

// Wie timer_ms_add_5374d0 mit letztem Argument 0.
// FUNCTION: STTA 0x537530
void* __cdecl timer_ms_add_e0_537530(int a, int b, int* c, int d) {
    return timer_ms_add_5374d0(a, b, c, d, 0);
}
RE_HOOK(0x537530, timer_ms_add_e0_537530, "8b 44 24 10 8b 4c 24 0c 8b 54 24 08");

// receiver_block_1 auf p und rekursiv auf alle Einträge der Liste p+0x18 anwenden, Ergebnis des Durchlaufs zurück.
// FUNCTION: STTA 0x538320
int __cdecl receivers_block_538320(void* p) {
    receiver_block_1(p, nullptr);
    return list_walk_recursive_537b60(static_cast<uint8_t*>(p) + 0x18, receiver_block_1, nullptr);
}
RE_HOOK(0x538320, receivers_block_538320, "56 8b 74 24 08 6a 00 56");

// Wie 0x538320 mit receiver_unblock_1.
// FUNCTION: STTA 0x538370
int __cdecl receivers_unblock_538370(void* p) {
    receiver_unblock_1(p, nullptr);
    return list_walk_recursive_537b60(static_cast<uint8_t*>(p) + 0x18, receiver_unblock_1, nullptr);
}
RE_HOOK(0x538370, receivers_unblock_538370, "56 8b 74 24 08 6a 00 56");

// Wie message_queue_add_537e20 ohne Zähler (Argument 2 = 0).
// FUNCTION: STTA 0x5381f0
int __cdecl message_queue_add_norc_5381f0(int a, int c, int d, int e) {
    return message_queue_add_537e20(a, nullptr, c, d, e);
}
RE_HOOK(0x5381f0, message_queue_add_norc_5381f0, "8b 44 24 08 56 8b 4c 24 10 83 ec 0c");

// Verschiebt alle Knoten der Liste list vorn in die Freiliste p+0x128. Rückgabe 0.
// FUNCTION: STTA 0x53e490
void* __cdecl list_move_all_to_front_128_53e490(void* p, void* list) {
    void* n = list_first(list);
    while (n) {
        list_move_to_front_128_53daf0(p, n);
        n = list_first(list);
    }
    return n;
}
RE_HOOK(0x53e490, list_move_all_to_front_128_53e490, "56 8b 74 24 0c 56");

// Matrixstapel: Matrix n (p + n*0x40) mal m nach Matrix n+1, Zähler +0x1900 erhöhen, Matrix n+1 zurück.
// FUNCTION: STTA 0x53c870
float* __cdecl matrix_stack_push_mul_53c870(uint8_t* p, const float* m) {
    int n = at(p, 0x1900);
    at(p, 0x1900) = n + 1;
    float* cur = reinterpret_cast<float*>(p + (n << 6));
    float* next = cur + 0x10;
    matrix4_multiply_53c6c0(cur, m, next);
    return next;
}
RE_HOOK(0x53c870, matrix_stack_push_mul_53c870, "8b 4c 24 04 56 8b 91 00 19 00 00");

// Wie 0x53c870, aber m mal Matrix n (Reihenfolge der Faktoren vertauscht).
// FUNCTION: STTA 0x53c8a0
float* __cdecl matrix_stack_push_mul_rev_53c8a0(uint8_t* p, const float* m) {
    int n = at(p, 0x1900);
    at(p, 0x1900) = n + 1;
    float* cur = reinterpret_cast<float*>(p + (n << 6));
    float* next = cur + 0x10;
    matrix4_multiply_53c6c0(m, cur, next);
    return next;
}
RE_HOOK(0x53c8a0, matrix_stack_push_mul_rev_53c8a0, "8b 4c 24 04 56 8b 91 00 19 00 00");

// Taste 0x2a oder 0x36 gedrückt (Bit 7 in table280; DirectInput-Scancodes Shift links/rechts, Vermutung).
// FUNCTION: STTA 0x533860
int __cdecl shift_down_533860(void* p) {
    return table280_bit7_533480(p, 0x2a) == 1 || table280_bit7_533480(p, 0x36) == 1;
}
RE_HOOK(0x533860, shift_down_533860, "56 8b 74 24 08 6a 2a 56");

// Taste 0x1d oder 0x9d gedrückt (Strg links/rechts, Vermutung).
// FUNCTION: STTA 0x533890
int __cdecl ctrl_down_533890(void* p) {
    return table280_bit7_533480(p, 0x1d) == 1 || table280_bit7_533480(p, 0x9d) == 1;
}
RE_HOOK(0x533890, ctrl_down_533890, "56 8b 74 24 08 6a 1d 56");

// Taste 0x38 oder 0xb8 gedrückt (Alt links/rechts, Vermutung).
// FUNCTION: STTA 0x5338d0
int __cdecl alt_down_5338d0(void* p) {
    return table280_bit7_533480(p, 0x38) == 1 || table280_bit7_533480(p, 0xb8) == 1;
}
RE_HOOK(0x5338d0, alt_down_5338d0, "56 8b 74 24 08 6a 38 56");

// 3x3-Einheitsmatrix (9 Floats) bei p, danach 4x4-Einheitsmatrix bei p+0x24. Gibt p+0x24 zurück.
// FUNCTION: STTA 0x53d720
void* __cdecl matrix3_matrix4_identity_53d720(uint32_t* p) {
    p[0] = 0;
    p[6] = 0;
    p[5] = 0;
    p[4] = 0;
    p[7] = 0x3f800000;
    p[1] = 0;
    p[2] = 0;
    p[3] = 0;
    p[8] = 0x3f800000;
    return matrix4_identity_53c600(p + 9);
}
RE_HOOK(0x53d720, matrix3_matrix4_identity_53d720, "8b 44 24 04 33 c9 ba 00 00 80 3f");

// Abstand zweier 3er-Vektoren: Quadratsumme (x87 wie vec3_dist_sq_53c960) durch sqrt_guarded_53c9f0.
// FUNCTION: STTA 0x53c990
__declspec(naked) float __cdecl vec3_distance_53c990(const float* a, const float* b) {
    __asm {
        mov eax, [esp + 8]
        mov ecx, [esp + 4]
        push ecx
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
        fstp dword ptr [esp]
        fstp st(0)
        fstp st(0)
        fstp st(0)
        call sqrt_guarded_53c9f0
        pop ecx
        ret
    }
}
RE_HOOK(0x53c990, vec3_distance_53c990, "8b 44 24 08 8b 4c 24 04 51 d9 00");

// Löscht aus allen Objekten in g_objects die Einträge mit Schlüssel key (0x539150), dann den Knoten von key in der
// Liste 0x869d20 (sonst 0). Gibt das Ergebnis von list_delete zurück.
// FUNCTION: STTA 0x5391e0
int __cdecl object_remove_by_key_5391e0(int key) {
    for (void* n = list_first(g_objects); n; n = list_next(g_objects, n)) {
        list_d0_delete_by_key_539150(static_cast<uint8_t*>(n), key);
    }
    void* found = list_869d20_find_c_539110(key);
    if (!found) return 0;
    return list_delete(found);
}
RE_HOOK(0x5391e0, object_remove_by_key_5391e0, "a1 58 9d 86 00 56 57 50");

// Vektor v (3 Floats) normieren: Länge aus der Quadratsumme über sqrt_guarded, v *= g_float_one / Länge. Ist die
// Quadratsumme gleich g_volume_min (oder NaN), bleibt v unverändert und die Summe kommt zurück, sonst die Länge (ST0).
// FUNCTION: STTA 0x53ca50
__declspec(naked) float __cdecl vec3_normalize_53ca50(float*) {
    __asm {
        push esi
        mov esi, [esp + 8]
        fld dword ptr [esi + 8]
        fld dword ptr [esi + 4]
        fld dword ptr [esi]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st(0)
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st(0)
        fstp dword ptr [esp + 8]
        fstp st(0)
        fstp st(0)
        fstp st(0)
        fld dword ptr [esp + 8]
        mov eax, 0x55c324
        fcomp dword ptr [eax]
        fnstsw ax
        test ah, 0x40
        jnz skip
        mov eax, [esp + 8]
        push eax
        call sqrt_guarded_53c9f0
        fld st(0)
        mov eax, 0x55c30c
        fdivr dword ptr [eax]
        add esp, 4
        fld st(0)
        fmul dword ptr [esi]
        fstp dword ptr [esi]
        fld st(0)
        fmul dword ptr [esi + 4]
        fstp dword ptr [esi + 4]
        fmul dword ptr [esi + 8]
        fstp dword ptr [esi + 8]
        pop esi
        ret
    skip:
        fld dword ptr [esp + 8]
        pop esi
        ret
    }
}
RE_HOOK(0x53ca50, vec3_normalize_53ca50, "56 8b 74 24 08 d9 46 08");

// Wie 0x53ca50, aber das Ergebnis (v * g_float_one / Länge) kommt nach out, v bleibt unverändert.
// FUNCTION: STTA 0x53cac0
__declspec(naked) float __cdecl vec3_normalize_to_53cac0(const float*, float*) {
    __asm {
        push esi
        mov esi, [esp + 8]
        fld dword ptr [esi + 8]
        fld dword ptr [esi + 4]
        fld dword ptr [esi]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st(0)
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st(0)
        fstp dword ptr [esp + 8]
        fstp st(0)
        fstp st(0)
        fstp st(0)
        fld dword ptr [esp + 8]
        mov eax, 0x55c324
        fcomp dword ptr [eax]
        fnstsw ax
        test ah, 0x40
        jnz skip
        mov eax, [esp + 8]
        push eax
        call sqrt_guarded_53c9f0
        fld st(0)
        mov eax, 0x55c30c
        fdivr dword ptr [eax]
        mov eax, [esp + 0x10]
        add esp, 4
        fld st(0)
        fmul dword ptr [esi]
        fstp dword ptr [eax]
        fld st(0)
        fmul dword ptr [esi + 4]
        fstp dword ptr [eax + 4]
        fmul dword ptr [esi + 8]
        pop esi
        fstp dword ptr [eax + 8]
        ret
    skip:
        fld dword ptr [esp + 8]
        pop esi
        ret
    }
}
RE_HOOK(0x53cac0, vec3_normalize_to_53cac0, "56 8b 74 24 08 d9 46 08");

// Eintrag idx der Zeigertabelle (0x869f3c) belegen (0x34 Byte aus dem Heap 0x869f28 oder den alten Eintrag
// weiterverwenden: dessen Zähler bei +0x10 senken und den Block bei Null freigeben), die 13 Stapelwörter des Aufrufs
// (Index + 12 Werte) in den Eintrag kopieren, den Zähler des neuen Blocks bei +0x10 erhöhen. 1 bei Erfolg, 0 wenn die
// Belegung scheitert.
// FUNCTION: STTA 0x537960
__declspec(naked) int __cdecl table_entry_set_537960(int, int, int, int, int, int, int, int, int, int, int, int, int) {
    __asm {
        lea eax, [esp + 4]
        push eax
        call table_entry_set_impl
        add esp, 4
        ret
    }
}
RE_HOOK(0x537960, table_entry_set_537960, "8b 44 24 04 8b 0d 3c 9f 86 00 56");

// Schreibt den Binärwert (data, size) unter dem Namen name nach HKLM\software\BTS\Stuff. 1 bei Aufruf von
// RegSetValueExA, sonst -1.
// FUNCTION: STTA 0x531740
int __cdecl registry_set_binary_bts_531740(const char* name, const uint8_t* data, uint32_t size) {
    HKEY key_c = nullptr;
    HKEY key_8 = nullptr;
    DWORD disposition;
    int result = -1;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, &re::global<const char>(0x560054), 0, 0x2001f, &key_8) == 0) {
        if (RegCreateKeyExA(key_8, &re::global<const char>(0x5ac444), 0, nullptr, 0, 0x2001f, nullptr, &key_c,
                            &disposition) == 0) {
            RegSetValueExA(key_c, name, 0, REG_BINARY, data, size);
            result = 1;
        }
    }
    if (key_c) RegCloseKey(key_c);
    if (key_8) RegCloseKey(key_8);
    return result;
}
RE_HOOK(0x531740, registry_set_binary_bts_531740, "83 ec 0c 56 8d 44 24 08 57");

// Punkt pt in das Rechteck p (x0 +0x10, y0 +0x14, x1 +0x18, y1 +0x1c) prüfen, out = pt + Versatz (+0x20, +0x24); dann
// mit out gegen den Elter (+0x48) weiter, bis keiner mehr da ist; zuletzt gegen die Grenzen 0..(+0x50)->(+0x10, +0x14).
// 1 = innerhalb. Ungleichungen wie im Original (NaN zählt bei "kleiner als" als wahr).
// FUNCTION: STTA 0x5359a0
int __cdecl view_point_to_root_5359a0(uint8_t* p, const float* pt, float* out) {
    if (!(pt[0] >= at<float>(p, 0x10))) return 0;
    for (;;) {
        if (pt[0] >= at<float>(p, 0x18)) return 0;
        if (!(pt[1] >= at<float>(p, 0x14))) return 0;
        if (pt[1] >= at<float>(p, 0x1c)) return 0;
        out[0] = at<float>(p, 0x20) + pt[0];
        float y = at<float>(p, 0x24) + pt[1];
        out[1] = y;
        uint8_t* parent = at<uint8_t*>(p, 0x48);
        if (!parent) {
            if (!(out[0] >= g_volume_min)) return 0;
            uint8_t* root = at<uint8_t*>(p, 0x50);
            if (out[0] >= at<float>(root, 0x10)) return 0;
            if (!(y >= g_volume_min)) return 0;
            if (y >= at<float>(root, 0x14)) return 0;
            return 1;
        }
        p = parent;
        pt = out;
        if (!(out[0] >= at<float>(p, 0x10))) return 0;
    }
}
RE_HOOK(0x5359a0, view_point_to_root_5359a0, "8b 54 24 08 8b 4c 24 04 56 d9 02");

// Addiert aus Winkel angle (cos, sin über 0x53c9d0, 0x53c9e0) und den zwei Floats a, b acht Beiträge auf die Floats bei
// p+8, +0xc, +0x24, +0x28, +0x40, +0x44, +0x5c, +0x60 (Eckpunkte eines gedrehten Rechtecks). x87-Zwischenwerte wie im
// Original.
// FUNCTION: STTA 0x53e280
__declspec(naked) void __cdecl rotated_quad_add_53e280(float* p, float angle, float a, float b) {
    __asm {
        sub esp, 8
        push esi
        mov esi, [esp + 0x14]
        push esi
        mov eax, 0x53c9d0
        call eax
        fstp dword ptr [esp + 0xc]
        push esi
        mov eax, 0x53c9e0
        call eax
        fld st(0)
        fmul dword ptr [esp + 0x20]
        mov eax, [esp + 0x18]
        add esp, 8
        pop esi
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 4]
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp]
        fld dword ptr [esp + 4]
        fmul dword ptr [esp + 0x18]
        fchs
        fstp dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x10]
        fchs
        fsub dword ptr [esp + 0x14]
        fadd dword ptr [eax + 8]
        fstp dword ptr [eax + 8]
        fld dword ptr [esp]
        fchs
        fsub st(0), st(1)
        fadd dword ptr [eax + 0xc]
        fstp dword ptr [eax + 0xc]
        fld dword ptr [esp + 0x10]
        fsub dword ptr [esp + 0x14]
        fadd dword ptr [eax + 0x24]
        fstp dword ptr [eax + 0x24]
        fld dword ptr [esp]
        fsub st(0), st(1)
        fadd dword ptr [eax + 0x28]
        fstp dword ptr [eax + 0x28]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [esp + 0x10]
        fadd dword ptr [eax + 0x40]
        fstp dword ptr [eax + 0x40]
        fld st(0)
        fadd dword ptr [esp]
        fadd dword ptr [eax + 0x44]
        fstp dword ptr [eax + 0x44]
        fld dword ptr [esp + 0x14]
        fsub dword ptr [esp + 0x10]
        fadd dword ptr [eax + 0x5c]
        fstp dword ptr [eax + 0x5c]
        fsub dword ptr [esp]
        fadd dword ptr [eax + 0x60]
        fstp dword ptr [eax + 0x60]
        add esp, 8
        ret
    }
}
RE_HOOK(0x53e280, rotated_quad_add_53e280, "83 ec 08 56 8b 74 24 14 56");

// Nachricht an p zustellen (message_deliver 0x537db0) und rekursiv an alle Einträge der Liste p+0x18. Die
// Nachrichtendaten msg (Zähler bei +0) werden für die Dauer gehalten und beim Zähler 0 freigegeben. 0, wenn ein
// Unteraufruf 0 lieferte, sonst 1.
// FUNCTION: STTA 0x537c50
int __cdecl message_deliver_recursive_537c50(void* p, int* msg, int a, int b, int c) {
    if (!p) return 1;
    if (msg) ++msg[0];
    int result = 1;
    message_deliver(p, msg, a, b, c);
    void* list = static_cast<uint8_t*>(p) + 0x18;
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        if (!message_deliver_recursive_537c50(n, msg, a, b, c)) result = 0;
    }
    if (msg && --msg[0] == 0) {
        heap_free(reinterpret_cast<void*>(msg[2]));
        heap_free(msg);
    }
    return result;
}
RE_HOOK(0x537c50, message_deliver_recursive_537c50, "53 55 56 8b 74 24 10 85 f6");

// Quaternion q (x, y, z, w) in eine 4x4-Matrix m (16 Floats) umrechnen; Faktor 0x5ad03c und Konstante 0x5ad040 aus dem
// Exe-Datenbereich. Bytes des Originals (x87-Reihenfolge, FSUBRP-Schreibweisen uneinheitlich), ohne Aufrufe.
// FUNCTION: STTA 0x53cb90
__declspec(naked) void __cdecl quat_to_matrix4_53cb90(float* m, const float* q) {
    __asm {
        _emit 0x55  // PUSH EBP
        _emit 0x8b  // MOV EBP,ESP
        _emit 0xec
        _emit 0x53  // PUSH EBX
        _emit 0x8b  // MOV EBX,dword ptr [EBP + 0xc]
        _emit 0x5d
        _emit 0x0c
        _emit 0x8b  // MOV ECX,dword ptr [EBP + 0x8]
        _emit 0x4d
        _emit 0x08
        _emit 0xb8  // MOV EAX,0x3f800000
        _emit 0x00
        _emit 0x00
        _emit 0x80
        _emit 0x3f
        _emit 0xd9  // FLD float ptr [EBX + 0x8]
        _emit 0x43
        _emit 0x08
        _emit 0xd8  // FMUL float ptr [0x005ad03c]
        _emit 0x0d
        _emit 0x3c
        _emit 0xd0
        _emit 0x5a
        _emit 0x00
        _emit 0xd9  // FLD float ptr [EBX + 0x4]
        _emit 0x43
        _emit 0x04
        _emit 0xd8  // FMUL float ptr [0x005ad03c]
        _emit 0x0d
        _emit 0x3c
        _emit 0xd0
        _emit 0x5a
        _emit 0x00
        _emit 0xd9  // FLD float ptr [EBX]
        _emit 0x03
        _emit 0xd8  // FMUL float ptr [0x005ad03c]
        _emit 0x0d
        _emit 0x3c
        _emit 0xd0
        _emit 0x5a
        _emit 0x00
        _emit 0xd9  // FLD float ptr [EBX + 0xc]
        _emit 0x43
        _emit 0x0c
        _emit 0xd8  // FMUL ST3
        _emit 0xcb
        _emit 0xd9  // FLD float ptr [EBX]
        _emit 0x03
        _emit 0xd8  // FMUL ST3
        _emit 0xcb
        _emit 0xd9  // FLD float ptr [EBX + 0xc]
        _emit 0x43
        _emit 0x0c
        _emit 0xd8  // FMUL ST4
        _emit 0xcc
        _emit 0xd9  // FXCH ST2
        _emit 0xca
        _emit 0xd9  // FLD ST1
        _emit 0xc1
        _emit 0xd8  // FADD ST0,ST1
        _emit 0xc1
        _emit 0xd9  // FXCH
        _emit 0xc9
        _emit 0xde  // FSUBP ST2,ST0
        _emit 0xea
        _emit 0xd9  // FLD float ptr [EBX]
        _emit 0x03
        _emit 0xd8  // FMUL ST6
        _emit 0xce
        _emit 0xd9  // FXCH ST2
        _emit 0xca
        _emit 0xd9  // FSTP float ptr [ECX + 0x10]
        _emit 0x59
        _emit 0x10
        _emit 0x89  // MOV dword ptr [ECX + 0x3c],EAX
        _emit 0x41
        _emit 0x3c
        _emit 0x33  // XOR EAX,EAX
        _emit 0xc0
        _emit 0xd9  // FSTP float ptr [ECX + 0x4]
        _emit 0x59
        _emit 0x04
        _emit 0x89  // MOV dword ptr [ECX + 0x34],EAX
        _emit 0x41
        _emit 0x34
        _emit 0x89  // MOV dword ptr [ECX + 0x38],EAX
        _emit 0x41
        _emit 0x38
        _emit 0xd9  // FLD ST0
        _emit 0xc0
        _emit 0xd8  // FADD ST0,ST2
        _emit 0xc2
        _emit 0xd9  // FXCH ST2
        _emit 0xca
        _emit 0xde  // FSUBP
        _emit 0xe9
        _emit 0xd9  // FLD float ptr [EBX + 0x4]
        _emit 0x43
        _emit 0x04
        _emit 0xd8  // FMUL ST5
        _emit 0xcd
        _emit 0xd9  // FLD float ptr [EBX + 0xc]
        _emit 0x43
        _emit 0x0c
        _emit 0xd8  // FMUL ST4
        _emit 0xcc
        _emit 0xd9  // FXCH ST4
        _emit 0xcc
        _emit 0xd8  // FMUL float ptr [EBX]
        _emit 0x0b
        _emit 0xd9  // FXCH ST5
        _emit 0xcd
        _emit 0xd8  // FMUL float ptr [EBX + 0x4]
        _emit 0x4b
        _emit 0x04
        _emit 0xd9  // FXCH ST6
        _emit 0xce
        _emit 0xd8  // FMUL float ptr [EBX + 0x8]
        _emit 0x4b
        _emit 0x08
        _emit 0xd9  // FXCH ST4
        _emit 0xcc
        _emit 0xd9  // FLD ST1
        _emit 0xc1
        _emit 0xd8  // FSUB ST0,ST1
        _emit 0xe1
        _emit 0xd9  // FXCH
        _emit 0xc9
        _emit 0xde  // FADDP ST2,ST0
        _emit 0xc2
        _emit 0xd9  // FLD ST5
        _emit 0xc5
        _emit 0xd8  // FADD ST0,ST5
        _emit 0xc5
        _emit 0xd9  // FXCH ST6
        _emit 0xce
        _emit 0xd8  // FADD ST0,ST7
        _emit 0xc7
        _emit 0xd9  // FXCH ST7
        _emit 0xcf
        _emit 0xde  // FADDP ST5,ST0
        _emit 0xc5
        _emit 0xd9  // FLD float ptr [0x005ad040]
        _emit 0x05
        _emit 0x40
        _emit 0xd0
        _emit 0x5a
        _emit 0x00
        _emit 0xdc  // FSUBR ST7,ST0
        _emit 0xe7
        _emit 0xdc  // FSUBR ST6,ST0
        _emit 0xe6
        _emit 0xde  // FSUBRP ST5,ST0
        _emit 0xe5
        _emit 0xd9  // FSTP float ptr [ECX + 0x24]
        _emit 0x59
        _emit 0x24
        _emit 0x89  // MOV dword ptr [ECX + 0x30],EAX
        _emit 0x41
        _emit 0x30
        _emit 0x89  // MOV dword ptr [ECX + 0xc],EAX
        _emit 0x41
        _emit 0x0c
        _emit 0xd9  // FSTP float ptr [ECX + 0x18]
        _emit 0x59
        _emit 0x18
        _emit 0x89  // MOV dword ptr [ECX + 0x1c],EAX
        _emit 0x41
        _emit 0x1c
        _emit 0x89  // MOV dword ptr [ECX + 0x2c],EAX
        _emit 0x41
        _emit 0x2c
        _emit 0xd9  // FSTP float ptr [ECX + 0x8]
        _emit 0x59
        _emit 0x08
        _emit 0xd9  // FSTP float ptr [ECX + 0x20]
        _emit 0x59
        _emit 0x20
        _emit 0xd9  // FSTP float ptr [ECX]
        _emit 0x19
        _emit 0xd9  // FSTP float ptr [ECX + 0x14]
        _emit 0x59
        _emit 0x14
        _emit 0xd9  // FSTP float ptr [ECX + 0x28]
        _emit 0x59
        _emit 0x28
        _emit 0x5b  // POP EBX
        _emit 0x5d  // POP EBP
        _emit 0xc3  // RET
    }
}
RE_HOOK(0x53cb90, quat_to_matrix4_53cb90, "55 8b ec 53 8b 5d 0c 8b 4d 08");

// Neue Ansicht (0x78 Byte, genullt): +0x10/+0x14 = (float)w/(float)h, +0x18/+0x1c = g_float_one / w bzw. / h, +0x3c =
// 0x600, +0x50 = d, +0x54 = e, +0x74 = rc (Zähler wird erhöht), +0xc = Zeiger auf sich selbst, drei Listen (+0x48,
// +0x40, +0x68), field8 = a, einsortiert in g_views.
// FUNCTION: STTA 0x535ab0
void* __cdecl view_create_535ab0(int a, uint32_t w, uint32_t h, int d, int e, int* rc) {
    uint8_t* v = static_cast<uint8_t*>(heap_alloc_zero(g_heap_869f18_w6, 0x78));
    if (v) {
        at<float>(v, 0x10) = static_cast<float>(w);
        at(v, 0x54) = e;
        at<void*>(v, 0xc) = v;
        float fh = static_cast<float>(h);
        at<float>(v, 0x14) = fh;
        at<float>(v, 0x18) = g_float_one / static_cast<float>(w);
        at(v, 0x3c) = 0x600;
        at(v, 0x50) = d;
        at<int*>(v, 0x74) = rc;
        at<float>(v, 0x1c) = g_float_one / fh;
        if (rc) ++*rc;
        list_init(v + 0x48);
        list_init(v + 0x40);
        list_init(v + 0x68);
        field8_set_53bee0(v, a);
        list_insert_sorted(g_views, v);
    }
    return v;
}
RE_HOOK(0x535ab0, view_create_535ab0, "a1 18 9f 86 00 83 ec 08 56");

// Quaternion aus zwei Vektoren a und b (3 Floats, Einheitslänge angenommen): d = a . b, c = a x b. Ist d (als int
// gelesen)
// >= 0x3f7ff959 (fast 1) oder <= etwa -0.99999: out = (0, 0, 0, 1). Sonst w = Wurzel(d * K1 + K1), out = (c * (K3 / (w
// * K2)), w) mit den Konstanten 0x5ad038, 0x5ad03c, 0x5ad040 (vermutlich 0.5, 2.0, 1.0, nicht geprüft). Bytes des
// Originals, ohne Aufrufe.
// FUNCTION: STTA 0x53c310
__declspec(naked) void __cdecl quat_from_vectors_53c310(const float* a, const float* b, float* out) {
    __asm {
        _emit 0x55  // PUSH EBP
        _emit 0x8b  // MOV EBP,ESP
        _emit 0xec
        _emit 0x51  // PUSH ECX
        _emit 0x53  // PUSH EBX
        _emit 0x8b  // MOV EBX,dword ptr [EBP + 0x8]
        _emit 0x5d
        _emit 0x08
        _emit 0x8b  // MOV ECX,dword ptr [EBP + 0xc]
        _emit 0x4d
        _emit 0x0c
        _emit 0xd9  // FLD float ptr [EBX + 0x4]
        _emit 0x43
        _emit 0x04
        _emit 0xd8  // FMUL float ptr [ECX + 0x8]
        _emit 0x49
        _emit 0x08
        _emit 0xd9  // FLD float ptr [EBX + 0x8]
        _emit 0x43
        _emit 0x08
        _emit 0xd8  // FMUL float ptr [ECX + 0x4]
        _emit 0x49
        _emit 0x04
        _emit 0xd9  // FLD float ptr [EBX + 0x8]
        _emit 0x43
        _emit 0x08
        _emit 0xd8  // FMUL float ptr [ECX]
        _emit 0x09
        _emit 0xd9  // FLD float ptr [EBX]
        _emit 0x03
        _emit 0xd8  // FMUL float ptr [ECX + 0x8]
        _emit 0x49
        _emit 0x08
        _emit 0xd9  // FLD float ptr [EBX]
        _emit 0x03
        _emit 0xd8  // FMUL float ptr [ECX + 0x4]
        _emit 0x49
        _emit 0x04
        _emit 0xd9  // FLD float ptr [EBX + 0x4]
        _emit 0x43
        _emit 0x04
        _emit 0xd8  // FMUL float ptr [ECX]
        _emit 0x09
        _emit 0xd9  // FXCH ST2
        _emit 0xca
        _emit 0xde  // FSUBP ST3,ST0
        _emit 0xeb
        _emit 0xd9  // FXCH ST3
        _emit 0xcb
        _emit 0xde  // FSUBP ST4,ST0
        _emit 0xec
        _emit 0xde  // FSUBP ST2,ST0
        _emit 0xea
        _emit 0xd9  // FLD float ptr [EBX]
        _emit 0x03
        _emit 0xd8  // FMUL float ptr [ECX]
        _emit 0x09
        _emit 0xd9  // FLD float ptr [EBX + 0x4]
        _emit 0x43
        _emit 0x04
        _emit 0xd8  // FMUL float ptr [ECX + 0x4]
        _emit 0x49
        _emit 0x04
        _emit 0xd9  // FLD float ptr [EBX + 0x8]
        _emit 0x43
        _emit 0x08
        _emit 0xd8  // FMUL float ptr [ECX + 0x8]
        _emit 0x49
        _emit 0x08
        _emit 0xd9  // FXCH
        _emit 0xc9
        _emit 0xde  // FADDP ST2,ST0
        _emit 0xc2
        _emit 0xde  // FADDP
        _emit 0xc1
        _emit 0xd9  // FST float ptr [EBP + -0x4]
        _emit 0x55
        _emit 0xfc
        _emit 0x8b  // MOV EDX,dword ptr [EBP + -0x4]
        _emit 0x55
        _emit 0xfc
        _emit 0x81  // CMP EDX,0x3f7ff959
        _emit 0xfa
        _emit 0x59
        _emit 0xf9
        _emit 0x7f
        _emit 0x3f
        _emit 0x7d  // JGE 0x0053c3ac
        _emit 0x43
        _emit 0x83  // CMP EDX,0x0
        _emit 0xfa
        _emit 0x00
        _emit 0x7d  // JGE 0x0053c376
        _emit 0x08
        _emit 0x81  // CMP EDX,0xbf7ff959
        _emit 0xfa
        _emit 0x59
        _emit 0xf9
        _emit 0x7f
        _emit 0xbf
        _emit 0x7d  // JGE 0x0053c3ac
        _emit 0x36
        _emit 0xd8  // FMUL float ptr [0x005ad038]
        _emit 0x0d
        _emit 0x38
        _emit 0xd0
        _emit 0x5a
        _emit 0x00
        _emit 0xd8  // FADD float ptr [0x005ad038]
        _emit 0x05
        _emit 0x38
        _emit 0xd0
        _emit 0x5a
        _emit 0x00
        _emit 0x8b  // MOV EDX,dword ptr [EBP + 0x10]
        _emit 0x55
        _emit 0x10
        _emit 0xd9  // FSQRT
        _emit 0xfa
        _emit 0xd9  // FST float ptr [EDX + 0xc]
        _emit 0x52
        _emit 0x0c
        _emit 0xd8  // FMUL float ptr [0x005ad03c]
        _emit 0x0d
        _emit 0x3c
        _emit 0xd0
        _emit 0x5a
        _emit 0x00
        _emit 0xd8  // FDIVR float ptr [0x005ad040]
        _emit 0x3d
        _emit 0x40
        _emit 0xd0
        _emit 0x5a
        _emit 0x00
        _emit 0xd9  // FXCH ST3
        _emit 0xcb
        _emit 0xd8  // FMUL ST3
        _emit 0xcb
        _emit 0xd9  // FXCH
        _emit 0xc9
        _emit 0xd8  // FMUL ST3
        _emit 0xcb
        _emit 0xd9  // FXCH ST3
        _emit 0xcb
        _emit 0xde  // FMULP ST2
        _emit 0xca
        _emit 0xd9  // FSTP float ptr [EDX]
        _emit 0x1a
        _emit 0xd9  // FSTP float ptr [EDX + 0x8]
        _emit 0x5a
        _emit 0x08
        _emit 0xd9  // FSTP float ptr [EDX + 0x4]
        _emit 0x5a
        _emit 0x04
        _emit 0xeb  // JMP 0x0053c3d2
        _emit 0x26
        _emit 0xdd  // FFREE ST3
        _emit 0xc3
        _emit 0xdd  // FFREE ST2
        _emit 0xc2
        _emit 0xdd  // FFREE ST1
        _emit 0xc1
        _emit 0xdd  // FFREE ST0
        _emit 0xc0
        _emit 0x8b  // MOV EDX,dword ptr [EBP + 0x10]
        _emit 0x55
        _emit 0x10
        _emit 0xc7  // MOV dword ptr [EDX],0x0
        _emit 0x02
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0xc7  // MOV dword ptr [EDX + 0x4],0x0
        _emit 0x42
        _emit 0x04
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0xc7  // MOV dword ptr [EDX + 0x8],0x0
        _emit 0x42
        _emit 0x08
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0xc7  // MOV dword ptr [EDX + 0xc],0x3f800000
        _emit 0x42
        _emit 0x0c
        _emit 0x00
        _emit 0x00
        _emit 0x80
        _emit 0x3f
        _emit 0x5b  // POP EBX
        _emit 0x8b  // MOV ESP,EBP
        _emit 0xe5
        _emit 0x5d  // POP EBP
        _emit 0xc3  // RET
    }
}
RE_HOOK(0x53c310, quat_from_vectors_53c310, "55 8b ec 51 53 8b 5d 08 8b 4d 0c");

// Tesselierungs-Verbindung anlegen: Knoten aus den Freilisten p+0x108 (0xc Byte) und p+0x120 (0x1c Byte) oder neu aus
// dem Heap bei p+0x100; verknüpft a (+0x6c, setzt Bit 7 in a+0x44) mit b (+0x88). Bei Fehler "Create tessellation
// failed" (bt_fatal), 0.
// FUNCTION: STTA 0x53e5f0
void* __cdecl tess_link_create_53e5f0(uint8_t* p, uint8_t* a, uint8_t* b) {
    void* list_a = p + 0x108;
    void* list_b = p + 0x120;
    void* link = list_take_first(list_a);
    void* node = list_take_first(list_b);
    if (!link) link = heap_alloc(at<void*>(p, 0x100), 0xc);
    if (!node) {
        node = heap_alloc(at<void*>(p, 0x100), 0x1c);
        if (!node) {
            if (link) list_push_back(list_a, link);
            bt_fatal(&re::global<const char>(0x5ad0c4));
            return nullptr;
        }
    }
    if (link) {
        uint8_t* n = static_cast<uint8_t*>(node);
        at<void*>(link, 8) = node;
        at<void*>(n, 0xc) = b;  // [ESP+0x1c] nach den vier Pushes ist das dritte Argument
        at<uint8_t*>(n, 8) = a;
        at(n, 0x18) = 1;
        at<uint32_t>(a, 0x44) |= 0x80;
        list_push_back(a + 0x6c, node);
        list_push_back(b + 0x88, link);
        list_init(n + 0x10);
        return node;
    }
    list_push_back(list_b, node);
    bt_fatal(&re::global<const char>(0x5ad0c4));
    return nullptr;
}
RE_HOOK(0x53e5f0, tess_link_create_53e5f0, "53 8b 5c 24 08 55 56");

// Stufe 0 bis 6 nach der Größe t = ((view->0x54->8->0xa8 * K1)^2 * x): Schwellen 0x55c9dc, 0x55c740, 0x55c9d8,
// 0x55c9d4, 0x55c9d0, 0x55c9cc (t darunter: Stufe 0, 1, 2, ..., sonst 6), höchstens count (vorzeichenlos); count 0 gibt
// 0. NaN zählt als "unter der Schwelle", wie im Original (C0).
// FUNCTION: STTA 0x535860
__declspec(naked) uint32_t __cdecl level_by_threshold_535860(void* view, float x, uint32_t count) {
    __asm {
        mov ecx, [esp + 0xc]
        xor eax, eax
        test ecx, ecx
        jbe done
        mov eax, [esp + 4]
        mov edx, [eax + 0x54]
        mov eax, [edx + 8]
        fld dword ptr [eax + 0xa8]
        fmul dword ptr ds:[0x55c9e0]
        fld st(0)
        fmul st(0), st(1)
        fmul dword ptr [esp + 8]
        fstp dword ptr [esp + 8]
        fstp st(0)
        fld dword ptr [esp + 8]
        fcomp dword ptr ds:[0x55c9dc]
        fnstsw ax
        test ah, 1
        jz l1
        xor eax, eax
        ret
    l1:
        fld dword ptr [esp + 8]
        fcomp dword ptr ds:[0x55c740]
        fnstsw ax
        test ah, 1
        jz l2
        cmp ecx, 1
        jbe use_count
        mov eax, 1
        ret
    l2:
        fld dword ptr [esp + 8]
        fcomp dword ptr ds:[0x55c9d8]
        fnstsw ax
        test ah, 1
        jz l3
        cmp ecx, 2
        jbe use_count
        mov eax, 2
        ret
    l3:
        fld dword ptr [esp + 8]
        fcomp dword ptr ds:[0x55c9d4]
        fnstsw ax
        test ah, 1
        jz l4
        cmp ecx, 3
        jbe use_count
        mov eax, 3
        ret
    l4:
        fld dword ptr [esp + 8]
        fcomp dword ptr ds:[0x55c9d0]
        fnstsw ax
        test ah, 1
        jz l5
        cmp ecx, 4
        jbe use_count
        mov eax, 4
        ret
    l5:
        fld dword ptr [esp + 8]
        fcomp dword ptr ds:[0x55c9cc]
        fnstsw ax
        test ah, 1
        jz l6
        cmp ecx, 5
        jbe use_count
        mov eax, 5
        ret
    l6:
        cmp ecx, 6
        mov eax, 6
        ja done
    use_count:
        mov eax, ecx
    done:
        ret
    }
}
RE_HOOK(0x535860, level_by_threshold_535860, "8b 4c 24 0c 33 c0 85 c9");

// Baut die Artentabelle (0x869d24, 0x10680 Byte = 0x2bc Einträge à 0x60) neu: alte freigeben, neu anlegen (genullt),
// Bit 0 in +0x38 aller Einträge löschen, dann die Einträge 0x2bb ("Camera", +0x38 = 0x647) und 0x2ba ("DLight", +0x38 =
// 0x3c7) füllen. Gibt das Ergebnis des letzten Namenskopierens zurück.
// FUNCTION: STTA 0x532c90
void* __cdecl spw_types_recreate_532c90() {
    heap_free(g_spw_types);
    g_spw_types = static_cast<uint8_t*>(heap_alloc_zero(g_main_heap, 0x10680));
    for (uint32_t off = 0; off < 0x10680; off += 0x60) {
        at<uint32_t>(g_spw_types, off + 0x38) &= ~1u;
    }
    uint8_t* e = g_spw_types + 0x10620;
    at(e, 4) = 0x2bb;
    at<void*>(e, 0) = e;
    strcpy_5453b0(e + 8, &re::global<const char>(0x58a344));
    at(e, 0x1c) = 0;
    at(e, 0x20) = 0;
    at(e, 0x28) = 0;
    at(e, 0x34) = 0;
    at(e, 0x38) = 0x647;
    at(e, 0x3c) = 0;
    at(e, 0x44) = 0;
    at(e, 0x48) = 0;
    at(e, 0x4c) = 0;
    at(e, 0x50) = 0;
    at(e, 0x54) = 0;
    e = g_spw_types + 0x105c0;
    at(e, 4) = 0x2ba;
    at<void*>(e, 0) = e;
    void* r = strcpy_5453b0(e + 8, &re::global<const char>(0x5ac5e0));
    at(e, 0x1c) = 0;
    at(e, 0x20) = 0;
    at(e, 0x28) = 0;
    at(e, 0x34) = 0;
    at(e, 0x3c) = 0;
    at(e, 0x44) = 0;
    at(e, 0x48) = 0;
    at(e, 0x4c) = 0;
    at(e, 0x50) = 0;
    at(e, 0x54) = 0;
    at(e, 0x38) = 0x3c7;
    return r;
}
RE_HOOK(0x532c90, spw_types_recreate_532c90, "a1 24 9d 86 00 56 57 50");

// Neuer Eintrag (0x34 Byte, Heap 0x869d34): +8 = a, +0xc = b, +0x30 = g, Wertepaare bei +0x10 (uv0, Vorgabe 0 0), +0x18
// (Vorgabe 1.0 1.0), +0x20 (Vorgabe 0 0), +0x28 (Vorgabe 1.0 1.0) aus den Zeigern, vorn in die Liste 0x869d20. Gibt den
// Eintrag zurück.
// FUNCTION: STTA 0x539020
void* __cdecl list_869d20_add_entry_539020(int a, int b, const int* uv0, const int* sc, const int* off, const int* x,
                                           int g) {
    uint8_t* n = static_cast<uint8_t*>(heap_alloc(g_heap_869d34_w6, 0x34));
    if (!n) return nullptr;
    at(n, 8) = a;
    at(n, 0xc) = b;
    at(n, 0x30) = g;
    at(n, 0x10) = uv0 ? uv0[0] : 0;
    at(n, 0x14) = uv0 ? uv0[1] : 0;
    at(n, 0x18) = sc ? sc[0] : 0x3f800000;
    at(n, 0x1c) = sc ? sc[1] : 0x3f800000;
    at(n, 0x20) = off ? off[0] : 0;
    at(n, 0x24) = off ? off[1] : 0;
    at(n, 0x28) = x ? x[0] : 0x3f800000;
    at(n, 0x2c) = x ? x[1] : 0x3f800000;
    list_push_front(g_list_869d20, n);
    return n;
}
RE_HOOK(0x539020, list_869d20_add_entry_539020, "83 ec 10 a1 34 9d 86 00 56");

// Wie 0x53c310 (a, b, out), aber bei d fast -1 (gegenläufige Vektoren) wird out = (fallback, 0) mit der Drehachse
// fallback (3 Floats) gesetzt. Bytes des Originals, ohne Aufrufe.
// FUNCTION: STTA 0x53c220
__declspec(naked) void __cdecl quat_from_vectors_fallback_53c220(const float* a, const float* b, const float* fallback,
                                                                 float* out) {
    __asm {
        _emit 0x55  // PUSH EBP
        _emit 0x8b  // MOV EBP,ESP
        _emit 0xec
        _emit 0x51  // PUSH ECX
        _emit 0x53  // PUSH EBX
        _emit 0x8b  // MOV EBX,dword ptr [EBP + 0x8]
        _emit 0x5d
        _emit 0x08
        _emit 0x8b  // MOV ECX,dword ptr [EBP + 0xc]
        _emit 0x4d
        _emit 0x0c
        _emit 0xd9  // FLD float ptr [EBX + 0x4]
        _emit 0x43
        _emit 0x04
        _emit 0xd8  // FMUL float ptr [ECX + 0x8]
        _emit 0x49
        _emit 0x08
        _emit 0xd9  // FLD float ptr [EBX + 0x8]
        _emit 0x43
        _emit 0x08
        _emit 0xd8  // FMUL float ptr [ECX + 0x4]
        _emit 0x49
        _emit 0x04
        _emit 0xd9  // FLD float ptr [EBX + 0x8]
        _emit 0x43
        _emit 0x08
        _emit 0xd8  // FMUL float ptr [ECX]
        _emit 0x09
        _emit 0xd9  // FLD float ptr [EBX]
        _emit 0x03
        _emit 0xd8  // FMUL float ptr [ECX + 0x8]
        _emit 0x49
        _emit 0x08
        _emit 0xd9  // FLD float ptr [EBX]
        _emit 0x03
        _emit 0xd8  // FMUL float ptr [ECX + 0x4]
        _emit 0x49
        _emit 0x04
        _emit 0xd9  // FLD float ptr [EBX + 0x4]
        _emit 0x43
        _emit 0x04
        _emit 0xd8  // FMUL float ptr [ECX]
        _emit 0x09
        _emit 0xd9  // FXCH ST2
        _emit 0xca
        _emit 0xde  // FSUBP ST3,ST0
        _emit 0xeb
        _emit 0xd9  // FXCH ST3
        _emit 0xcb
        _emit 0xde  // FSUBP ST4,ST0
        _emit 0xec
        _emit 0xde  // FSUBP ST2,ST0
        _emit 0xea
        _emit 0xd9  // FLD float ptr [EBX]
        _emit 0x03
        _emit 0xd8  // FMUL float ptr [ECX]
        _emit 0x09
        _emit 0xd9  // FLD float ptr [EBX + 0x4]
        _emit 0x43
        _emit 0x04
        _emit 0xd8  // FMUL float ptr [ECX + 0x4]
        _emit 0x49
        _emit 0x04
        _emit 0xd9  // FLD float ptr [EBX + 0x8]
        _emit 0x43
        _emit 0x08
        _emit 0xd8  // FMUL float ptr [ECX + 0x8]
        _emit 0x49
        _emit 0x08
        _emit 0xd9  // FXCH
        _emit 0xc9
        _emit 0xde  // FADDP ST2,ST0
        _emit 0xc2
        _emit 0xde  // FADDP
        _emit 0xc1
        _emit 0xd9  // FST float ptr [EBP + -0x4]
        _emit 0x55
        _emit 0xfc
        _emit 0x8b  // MOV EDX,dword ptr [EBP + -0x4]
        _emit 0x55
        _emit 0xfc
        _emit 0x81  // CMP EDX,0x3f7ff959
        _emit 0xfa
        _emit 0x59
        _emit 0xf9
        _emit 0x7f
        _emit 0x3f
        _emit 0x7d  // JGE 0x0053c2e3
        _emit 0x6a
        _emit 0x83  // CMP EDX,0x0
        _emit 0xfa
        _emit 0x00
        _emit 0x7d  // JGE 0x0053c286
        _emit 0x08
        _emit 0x81  // CMP EDX,0xbf7ff959
        _emit 0xfa
        _emit 0x59
        _emit 0xf9
        _emit 0x7f
        _emit 0xbf
        _emit 0x7d  // JGE 0x0053c2bc
        _emit 0x36
        _emit 0xd8  // FMUL float ptr [0x005ad038]
        _emit 0x0d
        _emit 0x38
        _emit 0xd0
        _emit 0x5a
        _emit 0x00
        _emit 0xd8  // FADD float ptr [0x005ad038]
        _emit 0x05
        _emit 0x38
        _emit 0xd0
        _emit 0x5a
        _emit 0x00
        _emit 0x8b  // MOV EDX,dword ptr [EBP + 0x14]
        _emit 0x55
        _emit 0x14
        _emit 0xd9  // FSQRT
        _emit 0xfa
        _emit 0xd9  // FST float ptr [EDX + 0xc]
        _emit 0x52
        _emit 0x0c
        _emit 0xd8  // FMUL float ptr [0x005ad03c]
        _emit 0x0d
        _emit 0x3c
        _emit 0xd0
        _emit 0x5a
        _emit 0x00
        _emit 0xd8  // FDIVR float ptr [0x005ad040]
        _emit 0x3d
        _emit 0x40
        _emit 0xd0
        _emit 0x5a
        _emit 0x00
        _emit 0xd9  // FXCH ST3
        _emit 0xcb
        _emit 0xd8  // FMUL ST3
        _emit 0xcb
        _emit 0xd9  // FXCH
        _emit 0xc9
        _emit 0xd8  // FMUL ST3
        _emit 0xcb
        _emit 0xd9  // FXCH ST3
        _emit 0xcb
        _emit 0xde  // FMULP ST2
        _emit 0xca
        _emit 0xd9  // FSTP float ptr [EDX]
        _emit 0x1a
        _emit 0xd9  // FSTP float ptr [EDX + 0x8]
        _emit 0x5a
        _emit 0x08
        _emit 0xd9  // FSTP float ptr [EDX + 0x4]
        _emit 0x5a
        _emit 0x04
        _emit 0xeb  // JMP 0x0053c309
        _emit 0x4d
        _emit 0xdd  // FFREE ST3
        _emit 0xc3
        _emit 0xdd  // FFREE ST2
        _emit 0xc2
        _emit 0xdd  // FFREE ST1
        _emit 0xc1
        _emit 0xdd  // FFREE ST0
        _emit 0xc0
        _emit 0x8b  // MOV ECX,dword ptr [EBP + 0x10]
        _emit 0x4d
        _emit 0x10
        _emit 0x8b  // MOV EDX,dword ptr [EBP + 0x14]
        _emit 0x55
        _emit 0x14
        _emit 0x8b  // MOV EAX,dword ptr [ECX]
        _emit 0x01
        _emit 0x8b  // MOV EBX,dword ptr [ECX + 0x4]
        _emit 0x59
        _emit 0x04
        _emit 0x8b  // MOV ECX,dword ptr [ECX + 0x8]
        _emit 0x49
        _emit 0x08
        _emit 0x89  // MOV dword ptr [EDX],EAX
        _emit 0x02
        _emit 0x89  // MOV dword ptr [EDX + 0x4],EBX
        _emit 0x5a
        _emit 0x04
        _emit 0x89  // MOV dword ptr [EDX + 0x8],ECX
        _emit 0x4a
        _emit 0x08
        _emit 0xc7  // MOV dword ptr [EDX + 0xc],0x0
        _emit 0x42
        _emit 0x0c
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0xeb  // JMP 0x0053c309
        _emit 0x26
        _emit 0xdd  // FFREE ST3
        _emit 0xc3
        _emit 0xdd  // FFREE ST2
        _emit 0xc2
        _emit 0xdd  // FFREE ST1
        _emit 0xc1
        _emit 0xdd  // FFREE ST0
        _emit 0xc0
        _emit 0x8b  // MOV EDX,dword ptr [EBP + 0x14]
        _emit 0x55
        _emit 0x14
        _emit 0xc7  // MOV dword ptr [EDX],0x0
        _emit 0x02
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0xc7  // MOV dword ptr [EDX + 0x4],0x0
        _emit 0x42
        _emit 0x04
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0xc7  // MOV dword ptr [EDX + 0x8],0x0
        _emit 0x42
        _emit 0x08
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0x00
        _emit 0xc7  // MOV dword ptr [EDX + 0xc],0x3f800000
        _emit 0x42
        _emit 0x0c
        _emit 0x00
        _emit 0x00
        _emit 0x80
        _emit 0x3f
        _emit 0x5b  // POP EBX
        _emit 0x8b  // MOV ESP,EBP
        _emit 0xe5
        _emit 0x5d  // POP EBP
        _emit 0xc3  // RET
    }
}
RE_HOOK(0x53c220, quat_from_vectors_fallback_53c220, "55 8b ec 51 53 8b 5d 08 8b 4d 0c");

// Neuer Eintrag (0x60 Byte, Heap 0x869d34) für q in der Liste p+0xd0: +0xc = p, +0x10 = flags, 7 Werte aus src7 nach
// +0x14, +0x30/+0x34 = q->0x10/0x14, +0x3c = a6, +0x40 = a4, +0x44 = a5, +0x38/+0x58/+0x5c = 0, +8 = q. Farbe +0x48 bis
// +0x57: ohne col alles 0xff, mit col bei flags & 0x8000 vier Werte, sonst das erste Wort viermal. Gibt den Eintrag
// zurück, 0 ohne p oder q.
// FUNCTION: STTA 0x538f00
void* __cdecl list_d0_add_entry_538f00(uint8_t* p, uint8_t* q, const int* src7, int a4, int a5, int a6, const int* col,
                                       uint32_t flags) {
    if (!q || !p) return nullptr;
    uint8_t* n = static_cast<uint8_t*>(heap_alloc(g_heap_869d34_w6, 0x60));
    if (!n) return nullptr;
    at<uint8_t*>(n, 0xc) = p;
    at<uint32_t>(n, 0x10) = flags;
    for (int i = 0; i < 7; ++i) at(n, 0x14 + i * 4) = src7[i];
    at(n, 0x30) = at<int>(q, 0x10);
    at(n, 0x34) = at<int>(q, 0x14);
    at(n, 0x3c) = a6;
    at(n, 0x40) = a4;
    at(n, 0x38) = 0;
    at(n, 0x44) = a5;
    at(n, 0x58) = 0;
    at(n, 0x5c) = 0;
    if (col) {
        if (flags & 0x8000) {
            for (int i = 0; i < 4; ++i) at(n, 0x48 + i * 4) = col[i];
        } else {
            for (int i = 0; i < 4; ++i) at(n, 0x48 + i * 4) = col[0];
        }
    } else {
        memset(n + 0x48, 0xff, 16);
    }
    at<uint8_t*>(n, 8) = q;
    list_push_front(p + 0xd0, n);
    return n;
}
RE_HOOK(0x538f00, list_d0_add_entry_538f00, "8b 4c 24 08 33 c0 53 56");

// ---- Welle 9, Paket 10 (16 bis 291 Byte)
namespace {
auto* const list_pop_front = re::orig<void __cdecl(void*)>(0x53c120);
auto* const unk_5b18a8_set = re::orig<void __cdecl(int)>(0x402470);
auto* const global_5b7f14_get = re::orig<uint8_t* __cdecl()>(0x4f0080);
auto* const rect_intersect = re::orig<int __cdecl(const float*, const float*, float*)>(0x536130);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
const float& x7_const_55c308 = re::global<const float>(0x55c308);
const float& g_const_55c4cc = re::global<const float>(0x55c4cc);
uint32_t& g_dat_864900 = re::global<uint32_t>(0x864900);
}  // namespace

// Entfernt die Nachrichten mit Schlüssel key aus der Warteschlange, wenn key != 0.
// FUNCTION: STTA 0x538110
void __cdecl message_queue_remove_if_key_538110(int key) {
    if (key) message_queue_remove_by_key_538000(key);
}
RE_HOOK(0x538110, message_queue_remove_if_key_538110, "8b 44 24 04 85 c0 74 07");

// Entfernt Nachrichten, Millisekunden-Zeitgeber und Zeitgeber mit Schlüssel key (wenn != 0). Gibt die Zahl der
// gelöschten Zeitgeber zurück.
// FUNCTION: STTA 0x538120
int __cdecl object_cleanup_by_key_538120(int key) {
    if (!key) return 0;
    message_queue_remove_by_key_538000(key);
    timers_ms_delete_by_key_5375b0(key);
    return timers_delete_by_key_537670(key);
}
RE_HOOK(0x538120, object_cleanup_by_key_538120, "56 8b 74 24 08 85 f6 74 15");

// Schickt 0x1715 an a, wenn input_dispatch_1718 den Wert 1 liefert; gibt das letzte Ergebnis zurück.
// FUNCTION: STTA 0x530cb0
int __cdecl input_dispatch_1715_if_1718_530cb0(void* a) {
    int r = input_dispatch_1718_530d00(a);
    if (r == 1) r = input_dispatch(a, 0x1715, 0, 0);
    return r;
}
RE_HOOK(0x530cb0, input_dispatch_1715_if_1718_530cb0, "56 8b 74 24 08 56 e8 45 00 00 00");

// Wie message_send_to_list_537e70 ohne Nachrichtendaten (Argument 2 = 0).
// FUNCTION: STTA 0x538220
int __cdecl message_send_to_list_nodata_538220(void* obj, int a, int b, int c) {
    return message_send_to_list_537e70(obj, nullptr, a, b, c);
}
RE_HOOK(0x538220, message_send_to_list_nodata_538220, "8b 44 24 08 56 8b 4c 24 10 83 ec 0c");

// Wie message_deliver_recursive_537c50 ohne Nachrichtendaten (Argument 2 = 0).
// FUNCTION: STTA 0x538250
int __cdecl message_deliver_recursive_nodata_538250(void* p, int a, int b, int c) {
    return message_deliver_recursive_537c50(p, nullptr, a, b, c);
}
RE_HOOK(0x538250, message_deliver_recursive_nodata_538250, "8b 44 24 08 56 8b 4c 24 10 83 ec 0c");

// unk_5b18a8 = 0, Empfänger des Objekts (p->0x24)->0x14 freigeben, Nachricht 2 (msg, 0) an p->0x24 in die
// Warteschlange.
// FUNCTION: STTA 0x531390
int __cdecl obj24_unblock_and_queue_531390(void* p, int msg) {
    unk_5b18a8_set(0);
    void* o = at<void*>(p, 0x24);
    receivers_unblock_538370(at<void*>(o, 0x14));
    return message_queue_add_norc_5381f0(reinterpret_cast<int>(o), 2, msg, 0);
}
RE_HOOK(0x531390, obj24_unblock_and_queue_531390, "56 6a 00 e8 d8 10 ed ff");

// out = (p->0x20, p->0x24) + in (2 Floats); danach out über die Elternkette (p->0x48) zum Wurzelbereich prüfen. Gibt
// dessen Ergebnis zurück, 0 ohne Eltern.
// FUNCTION: STTA 0x536100
int __cdecl view_offset_to_root_536100(uint8_t* p, const float* in, float* out) {
    out[0] = at<float>(p, 0x20) + in[0];
    out[1] = at<float>(p, 0x24) + in[1];
    uint8_t* parent = at<uint8_t*>(p, 0x48);
    if (!parent) return 0;
    return view_point_to_root_5359a0(parent, out, out);
}
RE_HOOK(0x536100, view_offset_to_root_536100, "8b 44 24 04 8b 54 24 08 8b 4c 24 0c");

// Matrix m aus Position (pq[0..2]) und Quaternion (pq[3..6]): Drehteil über quat_to_matrix4, Verschiebung nach +0x30,
// letzte Spalte 0, 0, 0, 1. Gibt 0 zurück.
// FUNCTION: STTA 0x53f580
int __cdecl pos_quat_to_matrix4_53f580(const float* pq, float* m) {
    quat_to_matrix4_53cb90(m, pq + 3);
    at<int>(m, 0x30) = at<int>(const_cast<float*>(pq), 0);
    at<int>(m, 0x34) = at<int>(const_cast<float*>(pq), 4);
    at<int>(m, 0x38) = at<int>(const_cast<float*>(pq), 8);
    at<int>(m, 0xc) = 0;
    at<int>(m, 0x1c) = 0;
    at<int>(m, 0x2c) = 0;
    at<int>(m, 0x3c) = 0x3f800000;
    return 0;
}
RE_HOOK(0x53f580, pos_quat_to_matrix4_53f580, "56 8b 74 24 0c 57 8b 7c 24 0c");

// Entfernt der Reihe nach die Objekte der Liste g_list_869d20 (über ihr Feld +0xc); 0, sobald ein Entfernen scheitert,
// sonst 1.
// FUNCTION: STTA 0x539b00
int __cdecl objects_remove_all_539b00() {
    int ok = 1;
    void* n = list_first(g_list_869d20);
    while (n) {
        ok = object_remove_by_key_5391e0(at<int>(n, 0xc));
        if (!ok) return 0;
        n = list_first(g_list_869d20);
    }
    return ok;
}
RE_HOOK(0x539b00, objects_remove_all_539b00, "a1 20 9d 86 00 56 50 be 01 00 00 00");

// Neuer Listeneintrag (538f00) für den Eintrag p->0x4854, Größe 1,1,1, Flags 0x809680; Eintrag nach +0x4858, +0x485c =
// 120.0f. Gibt den Eintrag zurück.
// FUNCTION: STTA 0x530540
void* __cdecl view_entry_add_4854_530540(void* unused, uint8_t* p) {
    const int src7[7] = {};
    void* e = list_d0_add_entry_538f00(global_5b7f14_get(), at<uint8_t*>(p, 0x4854), src7, 0x3f800000, 0x3f800000,
                                       0x3f800000, nullptr, 0x809680);
    at<void*>(p, 0x4858) = e;
    at<int>(p, 0x485c) = 0x42f00000;
    return e;
}
RE_HOOK(0x530540, view_entry_add_4854_530540, "83 ec 1c 8d 44 24 00 56 8b 74 24 28");

// Punkt in der Eingabe in das Koordinatensystem der Ansicht p umrechnen: Elterncursor abziehen (p, p->0x48, ...), dann
// view_point_to_root. Gibt dessen Ergebnis zurück.
// FUNCTION: STTA 0x535a60
int __cdecl view_point_from_root_535a60(uint8_t* p, const float* in, float* out) {
    float tmp[2];
    at<int>(out, 0) = at<int>(const_cast<float*>(in), 0);
    at<int>(out, 4) = at<int>(const_cast<float*>(in), 4);
    for (uint8_t* v = p; v; v = at<uint8_t*>(v, 0x48)) {
        out[0] = out[0] - at<float>(v, 0x20);
        out[1] = out[1] - at<float>(v, 0x24);
    }
    return view_point_to_root_5359a0(p, out, tmp);
}
RE_HOOK(0x535a60, view_point_from_root_535a60, "8b 54 24 08 8b 44 24 0c 83 ec 08 56");

// Tabelleneintrag 0x20 (Rückruf 0x530700, 8, 0x48) setzen. 1, wenn table_entry_set gelang.
// FUNCTION: STTA 0x5306a0
int __cdecl table_entry_register_20_5306a0() {
    return table_entry_set_537960(0x20, 0x530700, 8, 0x48, 0, 0, 0, 0, 0, 0, 0, 0, 0) != 0;
}
RE_HOOK(0x5306a0, table_entry_register_20_5306a0, "83 ec 34 56 57 83 ec 34 33 c0");

// Tabelleneintrag 0x35 (Rückruf 0x530d80, 8, 0x804) setzen. 1, wenn table_entry_set gelang.
// FUNCTION: STTA 0x530d20
int __cdecl table_entry_register_35_530d20() {
    return table_entry_set_537960(0x35, 0x530d80, 8, 0x804, 0, 0, 0, 0, 0, 0, 0, 0, 0) != 0;
}
RE_HOOK(0x530d20, table_entry_register_35_530d20, "83 ec 34 56 57 83 ec 34 33 c0");

// Tabelleneintrag 0xfb (Rückruf 0x531420, 8, 0x1c) setzen. 1, wenn table_entry_set gelang.
// FUNCTION: STTA 0x5313c0
int __cdecl table_entry_register_fb_5313c0() {
    return table_entry_set_537960(0xfb, 0x531420, 8, 0x1c, 0, 0, 0, 0, 0, 0, 0, 0, 0) != 0;
}
RE_HOOK(0x5313c0, table_entry_register_fb_5313c0, "83 ec 34 56 57 83 ec 34 33 c0");

// Umkehr von 0x53f580: Quaternion aus -pq[3..5] und pq[6], Matrix daraus, Verschiebung = -(Matrix * pq[0..2]). Gibt 0
// zurück.
// FUNCTION: STTA 0x53f500
int __cdecl inverse_pos_quat_to_matrix4_53f500(const float* pq, float* m) {
    float q[4];
    float t[3];
    q[0] = -pq[3];
    q[1] = -pq[4];
    q[2] = -pq[5];
    at<int>(q, 12) = at<int>(const_cast<float*>(pq), 0x18);
    quat_to_matrix4_53cb90(m, q);
    matrix_transform_vec3_53c7d0(m, pq, t);
    m[12] = -t[0];
    m[13] = -t[1];
    m[14] = -t[2];
    m[15] = 1.0f;
    at<int>(m, 0xc) = 0;
    at<int>(m, 0x1c) = 0;
    at<int>(m, 0x2c) = 0;
    return 0;
}
RE_HOOK(0x53f500, inverse_pos_quat_to_matrix4_53f500, "83 ec 1c 56 57 8b 7c 24 28");

// Leert die Nachrichtenwarteschlange: je Knoten Schlüssel aus der Queue entfernen (538000), Datenblock +0xc mit Zähler
// freigeben. Gibt das letzte Ergebnis von list_is_empty zurück (ungleich 0).
// FUNCTION: STTA 0x538080
int __cdecl message_queue_clear_538080() {
    int empty = list_is_empty(g_message_queue);
    while (!empty) {
        uint32_t node[7];
        memcpy(node, list_first(g_message_queue), sizeof(node));
        list_pop_front(g_message_queue);
        message_queue_remove_by_key_538000(static_cast<int>(node[2]));
        int* data = reinterpret_cast<int*>(node[3]);
        if (data && --data[0] == 0) {
            heap_free(reinterpret_cast<void*>(data[2]));
            heap_free(data);
        }
        empty = list_is_empty(g_message_queue);
    }
    return empty;
}
RE_HOOK(0x538080, message_queue_clear_538080, "a1 20 9f 86 00 83 ec 1c 50");

// Vektor v (3 Floats) mit dem Quaternion q drehen: q * (v, 0) * conj(q), Ergebnis nach out. Gibt out zurück.
// FUNCTION: STTA 0x53d050
float* __cdecl quat_rotate_vec3_53d050(const float* q, const float* v, float* out) {
    float vq[4];
    float conj[4];
    float t[4];
    float r[4];
    at<int>(vq, 0) = at<int>(const_cast<float*>(v), 0);
    at<int>(vq, 4) = at<int>(const_cast<float*>(v), 4);
    at<int>(vq, 8) = at<int>(const_cast<float*>(v), 8);
    at<int>(vq, 12) = 0;
    conj[0] = -q[0];
    conj[1] = -q[1];
    conj[2] = -q[2];
    at<int>(conj, 12) = at<int>(const_cast<float*>(q), 12);
    quat_mul_53cef0(q, vq, t);
    quat_mul_53cef0(t, conj, r);
    out[0] = r[0];
    at<int>(out, 4) = at<int>(r, 4);
    at<int>(out, 8) = at<int>(r, 8);
    return out;
}
RE_HOOK(0x53d050, quat_rotate_vec3_53d050, "83 ec 40 8b 44 24 48");

// Quaternion aus zwei Winkeln: Drehung um x (ang[0] * 0x55c4cc) und um z (ang[2] * 0x55c308), Ergebnis z * x nach out.
// FUNCTION: STTA 0x53d0e0
void __cdecl euler_xz_to_quat_53d0e0(const float* ang, float* out) {
    float a = ang[0] * g_const_55c4cc;
    float x[4];
    x[0] = fpu_sin(a);
    x[1] = 0.0f;
    x[2] = 0.0f;
    x[3] = fpu_cos(a);
    float b = ang[2] * x7_const_55c308;
    float z[4];
    z[0] = 0.0f;
    z[1] = 0.0f;
    z[2] = fpu_sin(b);
    z[3] = fpu_cos(b);
    quat_mul_53cef0(z, x, out);
}
RE_HOOK(0x53d0e0, euler_xz_to_quat_53d0e0, "83 ec 20 56 8b 74 24 28 57 d9 06");

// Quaternion aus drei Winkeln (ang[0] um x, ang[1] um y, ang[2] um z, je mal 0x55c308): (z * y) * x nach out.
// FUNCTION: STTA 0x53d170
void __cdecl euler_xyz_to_quat_53d170(const float* ang, float* out) {
    float a = ang[0] * x7_const_55c308;
    float x[4];
    x[0] = fpu_sin(a);
    x[1] = 0.0f;
    x[2] = 0.0f;
    x[3] = fpu_cos(a);
    float b = ang[1] * x7_const_55c308;
    float y[4];
    y[0] = 0.0f;
    y[1] = fpu_sin(b);
    y[2] = 0.0f;
    y[3] = fpu_cos(b);
    float c = ang[2] * x7_const_55c308;
    float z[4];
    z[0] = 0.0f;
    z[1] = 0.0f;
    z[2] = fpu_sin(c);
    z[3] = fpu_cos(c);
    float t[4];
    quat_mul_53cef0(z, y, t);
    quat_mul_53cef0(t, x, out);
}
RE_HOOK(0x53d170, euler_xyz_to_quat_53d170, "83 ec 40 56 8b 74 24 48 57 d9 06");

// Eintrag des TQS-Stapels (Zähler stack[0], Einträge zu 0x60 Byte ab +4) anlegen: Quaternion = vorheriges * node+0xc,
// Matrix daraus, Position = vorherige + Matrix(vorherig) * node, Kopie der Position nach +0x50. Gibt den neuen Eintrag
// zurück.
// FUNCTION: STTA 0x53d780
float* __cdecl tqs_stack_push_53d780(int* stack, const float* node) {
    int n = *stack + 1;
    *stack = n;
    if (n >= 100) {
        bt_fatal(&re::global<const char>(0x5ad074));  // "TQS stack overflow!"
        *stack = 100;
    }
    float* c = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(stack) + 4 + *stack * 0x60);
    float* prev = c - 24;
    quat_mul_53cef0(prev + 3, node + 3, c + 3);
    quat_to_matrix4_53cb90(c + 8, c + 3);
    matrix_transform_vec3_53c7d0(prev + 8, node, c);
    c[0] = prev[0] + c[0];
    c[1] = prev[1] + c[1];
    c[2] = prev[2] + c[2];
    at<int>(c, 0x50) = at<int>(c, 0);
    at<int>(c, 0x54) = at<int>(c, 4);
    at<int>(c, 0x58) = at<int>(c, 8);
    return c;
}
RE_HOOK(0x53d780, tqs_stack_push_53d780, "53 56 8b 74 24 0c 57 8b 16 42 8b c2");

// Stellt die Nachricht (a, b, c) allen Einträgen der Liste obj+0x18 rekursiv zu (message_deliver_recursive); die
// Nachrichtendaten msg werden für die Dauer gehalten. 1, wenn alle Zustellungen 1 lieferten (und bei obj == 0), sonst
// 0.
// FUNCTION: STTA 0x537d10
int __cdecl message_deliver_children_537d10(void* obj, int* msg, int a, int b, int c) {
    if (!obj) return 1;
    if (msg) ++msg[0];
    void* list = static_cast<uint8_t*>(obj) + 0x18;
    int result = 1;
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        if (!message_deliver_recursive_537c50(n, msg, a, b, c)) result = 0;
    }
    if (msg && --msg[0] == 0) {
        heap_free(reinterpret_cast<void*>(msg[2]));
        heap_free(msg);
    }
    return result;
}
RE_HOOK(0x537d10, message_deliver_children_537d10, "8b 44 24 04 53 55 56 85 c0 57");

// Verschiebt alle Knoten der Listen p2+0x88 und p2+0x90 samt ihrer Unterliste (+0x10) in die Freilisten von p1 (+0x120
// bzw. +0x118), die Listenknoten nach p1+0x108.
// FUNCTION: STTA 0x53e4c0
void* __cdecl tess_lists_release_53e4c0(uint8_t* p1, uint8_t* p2) {
    void* l88 = p2 + 0x88;
    void* node = list_take_first(l88);
    while (node) {
        uint8_t* e = at<uint8_t*>(node, 8);
        list_move_all_to_front_128_53e490(p1, e + 0x10);
        list_remove(e);
        if (list_is_empty(at<uint8_t*>(e, 8) + 0x6c)) {
            at<uint32_t>(at<void*>(e, 8), 0x44) &= 0xffffff7fu;
        }
        at<int>(e, 8) = 0;
        at<int>(e, 0xc) = 0;
        list_push_back(p1 + 0x120, e);
        list_push_back(p1 + 0x108, node);
        node = list_take_first(l88);
    }
    void* l90 = p2 + 0x90;
    node = list_take_first(l90);
    while (node) {
        uint8_t* e = at<uint8_t*>(node, 8);
        list_move_all_to_front_128_53e490(p1, e + 0x10);
        list_remove(e);
        at<int>(e, 8) = 0;
        at<int>(e, 0xc) = 0;
        list_push_back(p1 + 0x118, e);
        list_push_back(p1 + 0x108, node);
        node = list_take_first(l90);
    }
    return node;
}
RE_HOOK(0x53e4c0, tess_lists_release_53e4c0, "8b 44 24 08 53 55 56");

// Neuer Knoten (0x68 Byte, Heap 0x869f18) für die Ansicht: Rechteck r4 (+0x10), Versatz p2d (+0x20), a5 (+0x28), rc6
// (+0x30, Zähler +1), a9 (+0x34), parent8 (+0x48), owner7 (+0x50), rc10 (+0x54, Zähler +1), Farbe 0xff000000 (+0x58),
// a2 (+0x5c); Listen +0x38 und +0x40 anlegen, field8 = a1 und in die sortierte Liste parent8+0x40 (sonst owner7+0x48)
// einhängen. 0 ohne owner7 oder wenn rc6 == 0 bei a5 != 0.
// FUNCTION: STTA 0x535ce0
void* __cdecl view_node_create_535ce0(int a1, int a2, const int* r4, const int* p2d, int a5, int* rc6, uint8_t* owner7,
                                      uint8_t* parent8, int a9, int* rc10) {
    if (!owner7) return nullptr;
    if (!(rc6 || a5 == 0)) return nullptr;
    uint8_t* n = static_cast<uint8_t*>(heap_alloc_zero(g_heap_869f18_w6, 0x68));
    if (!n) return nullptr;
    at<void*>(n, 0xc) = n;
    if (r4) {
        at(n, 0x10) = r4[0];
        at(n, 0x14) = r4[1];
        at(n, 0x18) = r4[2];
        at(n, 0x1c) = r4[3];
    }
    if (p2d) {
        at(n, 0x20) = p2d[0];
        at(n, 0x24) = p2d[1];
    }
    at(n, 0x28) = a5;
    at(n, 0x34) = a9;
    at<int*>(n, 0x30) = rc6;
    at<int*>(n, 0x54) = rc10;
    at<uint8_t*>(n, 0x48) = parent8;
    at<uint8_t*>(n, 0x50) = owner7;
    at<uint32_t>(n, 0x58) = 0xff000000u;
    at(n, 0x5c) = a2;
    if (rc6) ++*rc6;
    if (rc10) ++*rc10;
    list_init(n + 0x40);
    list_init(n + 0x38);
    field8_set_53bee0(n, a1);
    if (parent8) {
        list_insert_sorted(parent8 + 0x40, n);
    } else {
        list_insert_sorted(owner7 + 0x48, n);
    }
    return n;
}
RE_HOOK(0x535ce0, view_node_create_535ce0, "53 55 8b 6c 24 24 33 c0 56 57");

namespace {
// Knoten, dessen Rechteck +-alt/2 und Versatz alt/2 ist (bildschirmgroß), auf neu/2 setzen; Kinder folgen.
void view_nodes_resize_walk(void* list, float ow, float oh, float nw, float nh, int* changed) {
    auto is_close = [](float a, float b) { return a - b < 0.01f && b - a < 0.01f; };
    for (void* it = list_first(list); it; it = list_next(list, it)) {
        uint8_t* n = static_cast<uint8_t*>(it);
        if (is_close(at<float>(n, 0x10), -ow * 0.5f) && is_close(at<float>(n, 0x14), -oh * 0.5f) &&
            is_close(at<float>(n, 0x18), ow * 0.5f) && is_close(at<float>(n, 0x1c), oh * 0.5f) &&
            is_close(at<float>(n, 0x20), ow * 0.5f) && is_close(at<float>(n, 0x24), oh * 0.5f)) {
            at<float>(n, 0x10) = -nw * 0.5f;
            at<float>(n, 0x14) = -nh * 0.5f;
            at<float>(n, 0x18) = nw * 0.5f;
            at<float>(n, 0x1c) = nh * 0.5f;
            at<float>(n, 0x20) = nw * 0.5f;
            at<float>(n, 0x24) = nh * 0.5f;
            ++*changed;
        }
        view_nodes_resize_walk(n + 0x40, ow, oh, nw, nh, changed);
    }
}
}  // namespace

// ABWEICHUNG (#4022): Ansichtsknoten (Weltkamera, Zeiger, Bildschirmebenen) halten Größe und Mitte vom Anlegen an.
// Nach einem Moduswechsel im Einsatz alle bildschirmgroßen Knoten des Anzeigeobjekts auf die neue Größe setzen.
int re::view_nodes_resize(void* display, float ow, float oh, float nw, float nh) {
    int changed = 0;
    view_nodes_resize_walk(static_cast<uint8_t*>(display) + 0x48, ow, oh, nw, nh, &changed);
    return changed;
}

// Gibt eine Ansicht samt Unteransichten frei: Zählerblöcke +0x30 und +0x54 senken (bei 0 freigeben), Liste +0x38
// (Einträge mit Zählerblock +0x14) leeren, Unteransichten der Liste +0x40 rekursiv freigeben, dann den Knoten löschen.
// Gibt immer 0 zurück.
// FUNCTION: STTA 0x535f00
int __cdecl view_node_destroy_535f00(uint8_t* p) {
    if (!p) return 0;
    int* rc = at<int*>(p, 0x30);
    if (rc) {
        --*rc;
        if (*at<int*>(p, 0x30) == 0) {
            heap_free(reinterpret_cast<void*>(at<int*>(p, 0x30)[2]));
            heap_free(at<void*>(p, 0x30));
            at<int>(p, 0x30) = 0;
        }
    }
    rc = at<int*>(p, 0x54);
    if (rc) {
        --*rc;
        if (*at<int*>(p, 0x54) == 0) {
            heap_free(reinterpret_cast<void*>(at<int*>(p, 0x54)[2]));
            heap_free(at<void*>(p, 0x54));
            at<int>(p, 0x54) = 0;
        }
    }
    void* l38 = p + 0x38;
    while (!list_is_empty(l38)) {
        uint8_t* n = static_cast<uint8_t*>(list_first(l38));
        rc = at<int*>(n, 0x14);
        if (rc) {
            --*rc;
            if (*at<int*>(n, 0x14) == 0) {
                heap_free(reinterpret_cast<void*>(at<int*>(n, 0x14)[2]));
                heap_free(at<void*>(n, 0x14));
                at<int>(n, 0x14) = 0;
            }
        }
        list_delete(n);
    }
    void* l40 = p + 0x40;
    while (!list_is_empty(l40)) {
        view_node_destroy_535f00(static_cast<uint8_t*>(list_first(l40)));
    }
    list_delete(p);
    return 0;
}
RE_HOOK(0x535f00, view_node_destroy_535f00, "55 57 8b 7c 24 0c 33 ed 33 c0");

// Sichtbares Rechteck der Ansicht v nach out: Start mit v+0x10 (4 Floats), dann gegen die Rechtecke der Eltern
// (v->0x48, ...) im Koordinatensystem von v geschnitten (Versatz +0x20/+0x24 aufsummiert), zuletzt gegen die Grenzen
// 0..(+0x50)->(+0x10, +0x14). Gibt das Ergebnis des letzten Schnitts zurück, 0 bei leerem Schnitt unterwegs.
// FUNCTION: STTA 0x536000
int __cdecl view_clip_rect_536000(uint8_t* v, float* out) {
    at<int>(out, 0) = at<int>(v, 0x10);
    at<int>(out, 4) = at<int>(v, 0x14);
    at<int>(out, 8) = at<int>(v, 0x18);
    at<int>(out, 12) = at<int>(v, 0x1c);
    float ox = at<float>(v, 0x20);
    float oy = at<float>(v, 0x24);
    uint8_t* cur = v;
    uint8_t* parent = at<uint8_t*>(v, 0x48);
    while (parent) {
        cur = parent;
        float r[4];
        r[0] = at<float>(cur, 0x10) - ox;
        r[2] = at<float>(cur, 0x18) - ox;
        r[1] = at<float>(cur, 0x14) - oy;
        r[3] = at<float>(cur, 0x1c) - oy;
        if (!rect_intersect(out, r, out)) return 0;
        ox = ox + at<float>(cur, 0x20);
        oy = oy + at<float>(cur, 0x24);
        parent = at<uint8_t*>(cur, 0x48);
    }
    uint8_t* t = at<uint8_t*>(cur, 0x50);
    float r[4];
    r[0] = -ox;
    int ix = static_cast<int>(at<float>(t, 0x10));
    r[2] = static_cast<float>(static_cast<double>(ix) - ox);
    r[1] = -oy;
    int iy = static_cast<int>(at<float>(t, 0x14));
    r[3] = static_cast<float>(static_cast<double>(iy) - oy);
    return rect_intersect(out, r, out);
}
RE_HOOK(0x536000, view_clip_rect_536000, "83 ec 18 56 8b 74 24 20 57");

// Statistik eines Heaps (Blöcke ab heap+0x48, Kopf je 0x10 Byte, Größenwort bei +4 mit Bit 0 = belegt): out[0] =
// heap[0], [1] Summe frei, [2] Summe belegt, [3] Zahl frei, [4] Zahl belegt, [5] größter freier, [6] größter belegter,
// [7] kleinster freier (0, wenn keiner), [8] kleinster belegter (-1, wenn keiner). Ohne Heap alles 0. Gibt out zurück.
// FUNCTION: STTA 0x532750
uint32_t* __cdecl heap_stats_532750(uint32_t* out, uint8_t* heap) {
    uint32_t L[9] = {};
    if (!heap) {
        memcpy(out, L, sizeof(L));
        return out;
    }
    L[0] = at<uint32_t>(heap, 0);
    L[8] = 0xffffffffu;
    uint32_t mn_used = 0xffffffffu, mn_free = 0xffffffffu, mx_used = 0, mx_free = 0;
    uint8_t* c = heap + 0x48;
    uint32_t w = at<uint32_t>(c, 4);
    if ((w & 0xfffffffcu) != 0) {
        do {
            if (w & 1) {
                w &= 0xfffffffcu;
                ++L[4];
                L[2] += w;
                if (w > mx_used) mx_used = w;
                if (w < mn_used) mn_used = w;
            } else {
                ++L[3];
                L[1] += w;
                if (w > mx_free) mx_free = w;
                if (w < mn_free) mn_free = w;
            }
            c = c + w + 0x10;
            w = at<uint32_t>(c, 4);
        } while ((w & 0xfffffffcu) != 0);
        L[7] = mn_free;
        L[5] = mx_free;
        L[6] = mx_used;
        L[8] = mn_used;
        if (mn_free == 0xffffffffu) L[7] = 0;
    } else {
        L[7] = 0;
    }
    memcpy(out, L, sizeof(L));
    return out;
}
RE_HOOK(0x532750, heap_stats_532750, "83 ec 24 8b 44 24 2c 33 d2 56 3b c2");

// Bindet das Objekt p2 an p1 (Tessellation): wenn p2->0x10 & (p1->0xb4)->0x40, einen Knoten (0xc Byte) und einen
// Eintrag (0x1c Byte) aus den Freilisten (p2->0x98 +0x108/+0x118) oder dem Heap nehmen, verknüpfen und in die Listen
// p1+0xbc und p2+0x90 einhängen. Scheitert das: Meldung "Create tessellation failed", 0. Sonst (g_dat_864900 <
// p2->0xb8) als 0/1.
// FUNCTION: STTA 0x53e6d0
int __cdecl tess_bind_53e6d0(uint8_t* p1, uint8_t* p2) {
    uint32_t mask = at<uint32_t>(p2, 0x10);
    if (mask & at<uint32_t>(at<void*>(p1, 0xb4), 0x40)) {
        uint8_t* s = at<uint8_t*>(p2, 0x98);
        void* l108 = s + 0x108;
        void* l118 = s + 0x118;
        void* node = list_take_first(l108);
        void* entry = list_take_first(l118);
        if (!node) node = heap_alloc(at<void*>(s, 0x100), 0xc);
        if (!entry) {
            entry = heap_alloc(at<void*>(s, 0x100), 0x1c);
            if (!entry) {
                if (node) list_push_back(l108, node);
                bt_fatal(&re::global<const char>(0x5ad0c4));  // "Create tessellation failed"
                return 0;
            }
        }
        if (!node) {
            list_push_back(l118, entry);
            bt_fatal(&re::global<const char>(0x5ad0c4));
            return 0;
        }
        at<void*>(node, 8) = entry;
        at<void*>(entry, 8) = p1;
        at<void*>(entry, 0xc) = p2;
        at<int>(entry, 0x18) = 1;
        list_push_back(p1 + 0xbc, entry);
        list_push_back(p2 + 0x90, node);
        list_init(static_cast<uint8_t*>(entry) + 0x10);
    }
    return g_dat_864900 < at<uint32_t>(p2, 0xb8);
}
RE_HOOK(0x53e6d0, tess_bind_53e6d0, "51 8b 44 24 08 53 55 8b 6c 24 14");

// Neuer Eintrag (538f00, Größe 1,1,1) für p->(0x486c bei Modus 0, 0x4854 bei Modus 1); Farbbytes +0x48 bis +0x57 des
// Eintrags auf 0, +0x4880 und +0x4890 auf 0. Modus steht in p->0x487c. Gibt 0x10 zurück (Modus 0 und 1), sonst den
// Modus.
// FUNCTION: STTA 0x530590
int __cdecl view_entry_add_by_mode_530590(void* unused, uint8_t* p) {
    const int src7[7] = {};
    int mode = at<int>(p, 0x487c);
    if (mode == 0) {
        void* e = list_d0_add_entry_538f00(global_5b7f14_get(), at<uint8_t*>(p, 0x486c), src7, 0x3f800000, 0x3f800000,
                                           0x3f800000, nullptr, 0x108680);
        at<void*>(p, 0x4864) = e;
        memset(static_cast<uint8_t*>(e) + 0x48, 0, 16);
        at<int>(p, 0x4880) = 0;
        at<int>(p, 0x4890) = 0;
        return 0x10;
    }
    if (mode == 1) {
        void* e = list_d0_add_entry_538f00(global_5b7f14_get(), at<uint8_t*>(p, 0x4854), src7, 0x3f800000, 0x3f800000,
                                           0x3f800000, nullptr, 0x8680);
        at<void*>(p, 0x4868) = e;
        memset(static_cast<uint8_t*>(e) + 0x48, 0, 16);
        at<int>(p, 0x4880) = 0;
        at<int>(p, 0x4890) = 0;
        return 0x10;
    }
    return mode;
}
RE_HOOK(0x530590, view_entry_add_by_mode_530590, "83 ec 1c 53 56 8b 74 24 2c 33 db");

// Quaternion-Interpolation: out = normalize(a + (b' - a) * t), t auf 0..g_float_one begrenzt; ist das Skalarprodukt a.b
// negativ, wird b zuerst negiert (vec4_negate 0x53cf90); Länge auf 0x5ad054 gebracht, danach
// vec4_negate_if_leading_below (0x53cfb0) auf out. x87 wie im Original, die Register-Befehle (FXCH, FMUL ST, FADDP,
// FDIVRP) als Bytes. Parameter (a, b, out, t) über EBP.
// FUNCTION: STTA 0x53cde0
__declspec(naked) void __cdecl quat_nlerp_53cde0(const float* a, float* b, float* out, float t) {
    __asm {
        push ebp
        mov ebp, esp
        fld dword ptr ds:[0x55c324]
        fld dword ptr [ebp + 0x14]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 1
        jz t_not_low
        mov dword ptr [ebp + 0x14], 0
        jmp t_done
    t_not_low:
        fld dword ptr [ebp + 0x14]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz t_done
        mov dword ptr [ebp + 0x14], 0x3f800000
    t_done:
        mov ecx, dword ptr [ebp + 8]
        push ebx
        push esi
        mov esi, dword ptr [ebp + 0xc]
        mov eax, esi
        sub ecx, esi
        mov edx, 4
    dot_loop:
        fld dword ptr [ecx + eax]
        fmul dword ptr [eax]
        add eax, 4
        dec edx
        faddp st(1), st(0)
        jnz dot_loop
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 1
        jz no_neg
        push esi
        mov eax, 0x53cf90
        call eax
        add esp, 4
    no_neg:
        mov ecx, dword ptr [ebp + 8]
        mov edx, dword ptr [ebp + 0xc]
        mov ebx, dword ptr [ebp + 0x10]
        fld dword ptr [ecx]
        fld dword ptr [ecx + 4]
        fld dword ptr [ecx + 8]
        fld dword ptr [ecx + 0xc]
        fsubr dword ptr [edx + 0xc]
        _emit 0xd9
        _emit 0xc9  // FXCH
        fsubr dword ptr [edx + 8]
        _emit 0xd9
        _emit 0xca  // FXCH ST2
        fsubr dword ptr [edx + 4]
        _emit 0xd9
        _emit 0xcb  // FXCH ST3
        fsubr dword ptr [edx]
        _emit 0xd9
        _emit 0xc9  // FXCH
        fmul dword ptr [ebp + 0x14]
        _emit 0xd9
        _emit 0xca  // FXCH ST2
        fmul dword ptr [ebp + 0x14]
        _emit 0xd9
        _emit 0xcb  // FXCH ST3
        fmul dword ptr [ebp + 0x14]
        _emit 0xd9
        _emit 0xc9  // FXCH
        fmul dword ptr [ebp + 0x14]
        _emit 0xd9
        _emit 0xca  // FXCH ST2
        fadd dword ptr [ecx + 0xc]
        _emit 0xd9
        _emit 0xcb  // FXCH ST3
        fadd dword ptr [ecx + 8]
        _emit 0xd9
        _emit 0xc9  // FXCH
        fadd dword ptr [ecx + 4]
        _emit 0xd9
        _emit 0xca  // FXCH ST2
        fadd dword ptr [ecx]
        _emit 0xd9
        _emit 0xcb  // FXCH ST3
        _emit 0xd9
        _emit 0xc0  // FLD ST0
        _emit 0xd9
        _emit 0xc2  // FLD ST2
        _emit 0xd9
        _emit 0xc4  // FLD ST4
        _emit 0xd9
        _emit 0xc6  // FLD ST6
        _emit 0xd8
        _emit 0xcf  // FMUL ST0,ST7
        _emit 0xd9
        _emit 0xc9  // FXCH
        _emit 0xd8
        _emit 0xce  // FMUL ST0,ST6
        _emit 0xd9
        _emit 0xca  // FXCH ST2
        _emit 0xd8
        _emit 0xcd  // FMUL ST0,ST5
        _emit 0xd9
        _emit 0xcb  // FXCH ST3
        _emit 0xd8
        _emit 0xcc  // FMUL ST0,ST4
        _emit 0xd9
        _emit 0xc9  // FXCH
        _emit 0xde
        _emit 0xc2  // FADDP ST2,ST0
        _emit 0xde
        _emit 0xc2  // FADDP ST2,ST0
        _emit 0xde
        _emit 0xc1  // FADDP ST1,ST0
        _emit 0xd9
        _emit 0xfa  // FSQRT
        fld dword ptr ds:[0x5ad054]
        _emit 0xde
        _emit 0xf1  // FDIVRP ST1,ST0
        _emit 0xdc
        _emit 0xc9  // FMUL ST1,ST0
        _emit 0xdc
        _emit 0xca  // FMUL ST2,ST0
        _emit 0xdc
        _emit 0xcb  // FMUL ST3,ST0
        _emit 0xde
        _emit 0xcc  // FMULP ST4,ST0
        fstp dword ptr [ebx + 0xc]
        fstp dword ptr [ebx + 8]
        fstp dword ptr [ebx + 4]
        fstp dword ptr [ebx]
        mov eax, dword ptr [ebp + 0x10]
        push eax
        mov eax, 0x53cfb0
        call eax
        add esp, 4
        pop esi
        pop ebx
        pop ebp
        ret
    }
}
RE_HOOK(0x53cde0, quat_nlerp_53cde0, "55 8b ec d9 05 24 c3 55 00 d9 45 14");

// Schwerpunkt der Eckpunkte (n = obj->0x9c, je 0x1c Byte ab +0x20, 3 Floats) nach +0xa4/+0xa8/+0xac (Summe mal 1/n, bei
// n = 3 und 4 Konstanten 0x55c4f8 und 0x55c418), danach größter Abstandsquadrat (vec3_dist_sq 0x53c960) zum
// Schwerpunkt, Wurzel über sqrt_guarded nach +0xb0. x87 wie im Original: die Skalierung bleibt in erweiterter
// Genauigkeit und die Abstände werden ungerundet verglichen.
// FUNCTION: STTA 0x53dfc0
__declspec(naked) void __cdecl centroid_radius_53dfc0(void*) {
    __asm {
        sub esp, 8
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x14]
        push edi
        xor edi, edi
        mov ecx, dword ptr [esi + 0x9c]
        mov dword ptr [esi + 0xa4], edi
        cmp ecx, edi
        mov dword ptr [esi + 0xa8], edi
        mov dword ptr [esi + 0xac], edi
        jbe after_sum
        lea eax, [esi + 0x24]
        mov edx, ecx
    sum_loop:
        fld dword ptr [eax - 4]
        fadd dword ptr [esi + 0xa4]
        add eax, 0x1c
        dec edx
        fstp dword ptr [esi + 0xa4]
        fld dword ptr [eax - 0x1c]
        fadd dword ptr [esi + 0xa8]
        fstp dword ptr [esi + 0xa8]
        fld dword ptr [eax - 0x18]
        fadd dword ptr [esi + 0xac]
        fstp dword ptr [esi + 0xac]
        jnz sum_loop
    after_sum:
        mov eax, ecx
        sub eax, 3
        jz n_is_3
        dec eax
        jz n_is_4
        mov dword ptr [esp + 0xc], ecx
        mov dword ptr [esp + 0x10], edi
        fild qword ptr [esp + 0xc]
        fdivr dword ptr ds:[0x55c30c]
        jmp scale
    n_is_4:
        fld dword ptr ds:[0x55c418]
        jmp scale
    n_is_3:
        fld dword ptr ds:[0x55c4f8]
    scale:
        lea ebp, [esi + 0xa4]
        cmp ecx, edi
        fld st(0)
        fmul dword ptr [ebp]
        mov dword ptr [esp + 0x18], 0
        fstp dword ptr [ebp]
        fld st(0)
        fmul dword ptr [esi + 0xa8]
        fstp dword ptr [esi + 0xa8]
        fmul dword ptr [esi + 0xac]
        fstp dword ptr [esi + 0xac]
        jbe radius_done
        push ebx
        lea ebx, [esi + 0x20]
    dist_loop:
        push ebp
        push ebx
        mov eax, 0x53c960
        call eax
        fcom dword ptr [esp + 0x24]
        add esp, 8
        fnstsw ax
        test ah, 0x41
        jnz not_larger
        fstp dword ptr [esp + 0x1c]
        jmp next_vertex
    not_larger:
        fstp st(0)
    next_vertex:
        mov eax, dword ptr [esi + 0x9c]
        inc edi
        add ebx, 0x1c
        cmp edi, eax
        jc dist_loop
        pop ebx
    radius_done:
        mov eax, dword ptr [esp + 0x18]
        push eax
        mov eax, 0x53c9f0
        call eax
        fstp dword ptr [esi + 0xb0]
        add esp, 4
        pop edi
        pop esi
        pop ebp
        add esp, 8
        ret
    }
}
RE_HOOK(0x53dfc0, centroid_radius_53dfc0, "83 ec 08 55 56 8b 74 24 14 57 33 ff");

// Rotationsmatrix m (4x4, Zeilenstrid 4, Elemente 0..2, 4..6, 8..10) in ein Quaternion (x, y, z, w) nach q. Bei Spur >
// Schwelle (0x55c590, double) aus der Spur, sonst über das größte Diagonalelement (Indextabelle bei 0x5ad048); Wurzel
// über sqrt_guarded, x87 wie im Original.
// FUNCTION: STTA 0x53cc50
__declspec(naked) void __cdecl matrix_to_quat_53cc50(const float* m, float* q) {
    __asm {
        push esi
        mov esi, dword ptr [esp + 8]
        fld dword ptr [esi + 0x14]
        fadd dword ptr [esi]
        fadd dword ptr [esi + 0x28]
        fcom qword ptr ds:[0x55c590]
        fnstsw ax
        test ah, 0x41
        jnz by_diagonal
        fadd dword ptr ds:[0x55c30c]
        push ecx
        fstp dword ptr [esp]
        mov eax, 0x53c9f0
        call eax
        mov eax, dword ptr [esp + 0x10]
        add esp, 4
        fld st(0)
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [eax + 0xc]
        fdivr dword ptr ds:[0x55c308]
        fld dword ptr [esi + 0x18]
        fsub dword ptr [esi + 0x24]
        fmul st(0), st(1)
        fstp dword ptr [eax]
        fld dword ptr [esi + 0x20]
        fsub dword ptr [esi + 8]
        fmul st(0), st(1)
        fstp dword ptr [eax + 4]
        fld dword ptr [esi + 4]
        fsub dword ptr [esi + 0x10]
        pop esi
        fmul st(0), st(1)
        fstp dword ptr [eax + 8]
        fstp st(0)
        ret
    by_diagonal:
        fstp st(0)
        fld dword ptr [esi + 0x14]
        fcomp dword ptr [esi]
        push ebx
        push ebp
        push edi
        xor edi, edi
        fnstsw ax
        test ah, 0x41
        jnz first_set
        mov edi, 1
    first_set:
        fld dword ptr [esi + 0x28]
        lea eax, [edi + edi * 4]
        fcomp dword ptr [esi + eax * 4]
        fnstsw ax
        test ah, 0x41
        jnz second_set
        mov edi, 2
    second_set:
        mov ebx, dword ptr [edi * 4 + 0x5ad048]
        lea ecx, [edi + edi * 4]
        push ecx
        mov ebp, dword ptr [ebx * 4 + 0x5ad048]
        lea eax, [ebx + ebx * 4]
        lea edx, [ebp + ebp * 4]
        fld dword ptr [esi + edx * 4]
        fadd dword ptr [esi + eax * 4]
        fsubr dword ptr [esi + ecx * 4]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esp]
        mov eax, 0x53c9f0
        call eax
        mov ecx, dword ptr [esp + 0x1c]
        add esp, 4
        fld st(0)
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [ecx + edi * 4]
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jnz skip_div
        fdivr dword ptr ds:[0x55c308]
    skip_div:
        lea edx, [ebp + ebx * 4]
        lea eax, [ebx + ebp * 4]
        fld dword ptr [esi + edx * 4]
        fsub dword ptr [esi + eax * 4]
        lea edx, [edi + ebx * 4]
        lea eax, [ebx + edi * 4]
        fmul st(0), st(1)
        fstp dword ptr [ecx + 0xc]
        fld dword ptr [esi + edx * 4]
        fadd dword ptr [esi + eax * 4]
        lea edx, [edi + ebp * 4]
        lea eax, [ebp + edi * 4]
        pop edi
        fmul st(0), st(1)
        fstp dword ptr [ecx + ebx * 4]
        fld dword ptr [esi + edx * 4]
        fadd dword ptr [esi + eax * 4]
        fmul st(0), st(1)
        fstp dword ptr [ecx + ebp * 4]
        pop ebp
        pop ebx
        fstp st(0)
        pop esi
        ret
    }
}
RE_HOOK(0x53cc50, matrix_to_quat_53cc50, "56 8b 74 24 08 d9 46 14 d8 06");

// ---- Welle 10, Paket 10 (36 bis 399 Byte)
namespace {
auto* const partner_release_541ac0 = re::orig<void __cdecl(void*)>(0x541ac0);
auto* const partners_release_all_541ba0 = re::orig<void __cdecl(void*)>(0x541ba0);
auto* const clear_all_slots_542250 = re::orig<int __cdecl(void*)>(0x542250);
auto* const fill_bytes_backward_5455a0 = re::orig<void* __cdecl(void*, int, int)>(0x5455a0);
auto* const global_5ad720_exchange = re::orig<int __cdecl(int)>(0x54a4a0);
auto* const obj_sphere_walk_549800 = re::orig<int __cdecl(void*, void*, int, void*, void*)>(0x549800);
uint32_t& g_heap_tag = re::global<uint32_t>(0x5bc1c8);
int& g_dat_5bcaf8 = re::global<int>(0x5bcaf8);
uint32_t& g_dat_5be668 = re::global<uint32_t>(0x5be668);

// Division im x87 wie im Original (Genauigkeit nach Steuerwort), Ergebnis als float.
float fdiv_x87(float a, float b) {
    float r;
    __asm {
        fld a
        fdiv b
        fstp r
    }
    return r;
}
}  // namespace

// Zählt die Felder +0x20/+0x24 zurück und löscht den Knoten samt Nachrichten mit Schlüssel p.
// FUNCTION: STTA 0x537c20
int __cdecl list_delete_clear_queue_537c20(uint8_t* p) {
    at(p, 0x20) = 0;
    at(p, 0x24) = 0;
    int r = list_delete(p);
    message_queue_remove_if_key_538110(reinterpret_cast<int>(p));
    return r;
}
RE_HOOK(0x537c20, list_delete_clear_queue_537c20, "56 8b 74 24 08 57 33 c0 56");

// Teil-Freigabe eines Objekts: Listen der Tessellierung lösen, Knoten umhängen in die Liste bei +0x110 des Besitzers
// (+0x98).
// FUNCTION: STTA 0x53e5b0
int __cdecl tess_node_recycle_53e5b0(uint8_t* p) {
    if (!p) return 0;
    uint8_t* owner = at<uint8_t*>(p, 0x98);
    tess_lists_release_53e4c0(owner, p);
    list_remove(p);
    return list_push_back(owner + 0x110, p);
}
RE_HOOK(0x53e5b0, tess_node_recycle_53e5b0, "56 8b 74 24 08 85 f6 74 25");

// Läuft mit Maske g_dat_864900 = 0 und vertauschtem Wert 0x5ad720 (aus b +0x10) die Kugel (b +0xa4, Radius b +0xb0) ab,
// Rückruf tess_bind_53e6d0.
// FUNCTION: STTA 0x53e7e0
int __cdecl tess_sphere_walk_53e7e0(void* a, uint8_t* b) {
    g_dat_864900 = 0;
    int saved = global_5ad720_exchange(at(b, 0x10));
    obj_sphere_walk_549800(a, b + 0xa4, at(b, 0xb0), reinterpret_cast<void*>(&tess_bind_53e6d0), b);
    return global_5ad720_exchange(saved);
}
RE_HOOK(0x53e7e0, tess_sphere_walk_53e7e0, "56 8b 74 24 0c");

// Zählt den Verweiszähler bei +0x54 herunter (gibt bei 0 beide Blöcke frei), zerstört dann den Knoten.
// FUNCTION: STTA 0x535950
int __cdecl view_node_release_535950(uint8_t* p) {
    if (p) {
        int* rc = at<int*>(p, 0x54);
        if (rc) {
            --*rc;
            rc = at<int*>(p, 0x54);
            if (*rc == 0) {
                heap_free(reinterpret_cast<void*>(rc[2]));
                heap_free(at<void*>(p, 0x54));
                at<void*>(p, 0x54) = nullptr;
            }
        }
        view_node_destroy_535f00(p);
    }
    return 0;
}
RE_HOOK(0x535950, view_node_release_535950, "56 8b 74 24 08 85 f6 74 39");

// Leert die Listen +0x48 (Knoten zerstören), +0x40 (Verweiszähler bei +0x14 lösen), +0x68 (Block +0x18 freigeben, wenn
// Bit 0 von +0x14 fehlt), gibt +0x74 frei und löscht den Knoten.
// FUNCTION: STTA 0x535de0
int __cdecl view_node_free_535de0(uint8_t* p) {
    if (!p) return 0;
    uint8_t* l48 = p + 0x48;
    while (!list_is_empty(l48)) view_node_destroy_535f00(static_cast<uint8_t*>(list_first(l48)));
    uint8_t* l40 = p + 0x40;
    while (!list_is_empty(l40)) {
        uint8_t* n = static_cast<uint8_t*>(list_first(l40));
        int* rc = at<int*>(n, 0x14);
        if (rc) {
            --*rc;
            rc = at<int*>(n, 0x14);
            if (*rc == 0) {
                heap_free(reinterpret_cast<void*>(rc[2]));
                heap_free(at<void*>(n, 0x14));
                at<void*>(n, 0x14) = nullptr;
            }
        }
        list_delete(n);
    }
    uint8_t* l68 = p + 0x68;
    while (!list_is_empty(l68)) {
        uint8_t* n = static_cast<uint8_t*>(list_first(l68));
        if (n) {
            if (!(at<uint8_t>(n, 0x14) & 1)) heap_free(at<void*>(n, 0x18));
            list_delete(n);
        }
    }
    int* rc = at<int*>(p, 0x74);
    if (rc) {
        --*rc;
        rc = at<int*>(p, 0x74);
        if (*rc == 0) {
            heap_free(reinterpret_cast<void*>(rc[2]));
            heap_free(at<void*>(p, 0x74));
            at<void*>(p, 0x74) = nullptr;
        }
    }
    list_delete(p);
    return 0;
}
RE_HOOK(0x535de0, view_node_free_535de0, "55 8b 6c 24 08 85 ed");

// Heap-Block vergrößern (Größe auf 4 aufgerundet): erst im folgenden freien Block, sonst neu anlegen und kopieren. ptr
// == 0 gibt 0, size == 0 gibt den Block frei und 0.
// FUNCTION: STTA 0x5324d0
void* __cdecl heap_realloc_5324d0(uint8_t* ptr, int size) {
    if (!ptr) return nullptr;
    if (!size) {
        heap_free(ptr);
        return nullptr;
    }
    uint8_t* hdr = ptr - 0x10;
    uint32_t cur = at<uint32_t>(hdr, 4) & ~3u;
    uint32_t want = (static_cast<uint32_t>(size) + 3) & ~3u;
    if (cur >= want) return ptr;
    uint8_t* arena = at<uint8_t*>(hdr, 0);
    uint8_t* next = hdr + cur + 0x10;
    uint32_t nsz = at<uint32_t>(next, 4);
    if (!(nsz & 1) && nsz + cur + 0x10 >= want) {
        uint32_t rest = nsz + cur + 0x10 - want;
        // folgenden freien Block aus der Freiliste lösen
        if (uint32_t* prev = at<uint32_t*>(next, 8))
            *prev = at<uint32_t>(next, 0);
        else
            at<uint32_t>(arena, 0xc) = at<uint32_t>(next, 0);
        if (uint8_t* nxt = at<uint8_t*>(next, 0)) at<uint32_t>(nxt, 8) = at<uint32_t>(next, 8);
        if (rest <= 0x10) {
            at<uint8_t*>(next + nsz, 0x1c) = hdr;
            at<uint32_t>(hdr, 4) += nsz + 0x10;
            return ptr;
        }
        uint8_t* nb = hdr + want + 0x10;
        at<uint32_t>(nb, 4) = nsz - want + cur;
        at<uint32_t>(hdr, 4) = g_heap_tag | want | 1;
        at<uint8_t*>(nb, 0xc) = hdr;
        uint8_t* head = at<uint8_t*>(arena, 0xc);
        at<uint8_t*>(nb, 0) = head;
        if (head) at<uint8_t*>(head, 8) = nb;
        at<uint32_t>(nb, 8) = 0;
        at<uint8_t*>(arena, 0xc) = nb;
        at<uint8_t*>(nb + at<uint32_t>(nb, 4), 0x1c) = nb;
        return ptr;
    }
    void* n = heap_alloc(arena, static_cast<int>(want));
    memcpy_backward_545550(n, ptr, static_cast<int>(cur));
    heap_free(ptr);
    return n;
}
RE_HOOK(0x5324d0, heap_realloc_5324d0, "53 55 8b 6c 24 0c 56 85 ed 57");

// Wie heap_realloc_5324d0, aber der neu hinzugekommene Teil wird mit 0 gefüllt.
// FUNCTION: STTA 0x532600
void* __cdecl heap_realloc_zero_532600(uint8_t* ptr, int size) {
    if (!ptr) return nullptr;
    if (!size) {
        heap_free(ptr);
        return nullptr;
    }
    uint8_t* hdr = ptr - 0x10;
    uint32_t cur = at<uint32_t>(hdr, 4) & ~3u;
    uint32_t want = (static_cast<uint32_t>(size) + 3) & ~3u;
    if (cur >= want) return ptr;
    uint8_t* arena = at<uint8_t*>(hdr, 0);
    uint8_t* next = hdr + cur + 0x10;
    uint32_t nsz = at<uint32_t>(next, 4);
    if (!(nsz & 1) && nsz + cur + 0x10 >= want) {
        uint32_t rest = nsz + cur + 0x10 - want;
        if (uint32_t* prev = at<uint32_t*>(next, 8))
            *prev = at<uint32_t>(next, 0);
        else
            at<uint32_t>(arena, 0xc) = at<uint32_t>(next, 0);
        if (uint8_t* nxt = at<uint8_t*>(next, 0)) at<uint32_t>(nxt, 8) = at<uint32_t>(next, 8);
        if (rest <= 0x10) {
            at<uint8_t*>(next + nsz, 0x1c) = hdr;
            at<uint32_t>(hdr, 4) += nsz + 0x10;
        } else {
            uint8_t* nb = hdr + want + 0x10;
            at<uint32_t>(nb, 4) = nsz - want + cur;
            at<uint32_t>(hdr, 4) = g_heap_tag | want | 1;
            at<uint8_t*>(nb, 0xc) = hdr;
            uint8_t* head = at<uint8_t*>(arena, 0xc);
            at<uint8_t*>(nb, 0) = head;
            if (head) at<uint8_t*>(head, 8) = nb;
            at<uint32_t>(nb, 8) = 0;
            at<uint8_t*>(arena, 0xc) = nb;
            at<uint8_t*>(nb + at<uint32_t>(nb, 4), 0x1c) = nb;
        }
        fill_bytes_backward_5455a0(ptr + cur, 0, static_cast<int>(want - cur));
        return ptr;
    }
    uint8_t* n = static_cast<uint8_t*>(heap_alloc(arena, static_cast<int>(want)));
    memcpy_backward_545550(n, ptr, static_cast<int>(cur));
    fill_bytes_backward_5455a0(n + cur, 0, static_cast<int>(want - cur));
    heap_free(ptr);
    return n;
}
RE_HOOK(0x532600, heap_realloc_zero_532600, "53 55 8b 6c 24 0c 56 85 ed 57");

// Gibt Partner, Speicher und Listen eines Objekts frei (rekursiv für die Liste bei +0xac), zählt den Zähler bei Typ
// +0x54 herunter und löscht das Objekt.
// FUNCTION: STTA 0x53f970
int __cdecl spw_object_free_53f970(uint8_t* p) {
    if (!p) return 0;
    partner_release_541ac0(p);
    partners_release_all_541ba0(p);
    heap_free(at<void*>(p, 0xe4));
    uint32_t i = 0;
    if (at<uint32_t>(g_spw_types + at(p, 0x14) * 0x60, 0x1c) != 0) {
        int off = 0;
        do {
            heap_free(at<void*>(at<uint8_t*>(p, 0xe0), off + 4));
            ++i;
            off += 0x14;
        } while (i < at<uint32_t>(g_spw_types + at(p, 0x14) * 0x60, 0x1c));
    }
    heap_free(at<void*>(p, 0xe0));
    clear_all_slots_542250(p);
    if (at(p, 0xd8)) {
        heap_free(at<void*>(p, 0xd8));
        at(p, 0xd8) = 0;
    }
    if (at(p, 0xd4)) {
        heap_free(at<void*>(p, 0xd4));
        at(p, 0xd4) = 0;
    }
    heap_free(at<void*>(p, 0xf0));
    heap_free(at<void*>(p, 0xf4));
    uint8_t* list = p + 0xac;
    at<int>(g_spw_types + at(p, 0x14) * 0x60, 0x54) -= 1;
    while (!list_is_empty(list)) spw_object_free_53f970(static_cast<uint8_t*>(list_first(list)));
    list_remove(p);
    return heap_free(p);
}
RE_HOOK(0x53f970, spw_object_free_53f970, "56 8b 74 24 08 85 f6");

// Holt einen Eintrag (0xb0 Byte) aus der Freiliste bei a +0xf8 oder legt ihn neu an und füllt ihn: pos (3 Floats) bei
// +0x28, Radius r (+0x70, +0x8c, r*r bei +0x74), Kehrwert (g_float_one / r) bei +0x78 mit Quadrat bei +0x7c, Farbbytes
// aus color bei +0x9c, als Floats bei +0xa0..+0xac; hängt ihn hinten in die Liste a +0xf0.
// FUNCTION: STTA 0x53ed30
uint8_t* __cdecl light_entry_add_53ed30(uint8_t* a, const uint32_t* pos, float r, uint32_t color, int user, int kind) {
    uint8_t* e = static_cast<uint8_t*>(list_first(a + 0xf8));
    if (!e)
        e = static_cast<uint8_t*>(heap_alloc(g_main_heap, 0xb0));
    else
        list_remove(e);
    if (!e) return e;
    at<float>(e, 0x78) = fdiv_x87(g_float_one, r);
    at<uint32_t>(e, 0x28) = pos[0];
    at<uint32_t>(e, 0x2c) = pos[1];
    uint32_t z = pos[2];
    at<int>(e, 0x94) = user;
    at<uint32_t>(e, 0x30) = z;
    at<uint8_t*>(e, 0x10) = a;
    at<int>(e, 0x98) = 0;
    list_init(e + 8);
    at<int>(e, 0x14) = kind;
    at<uint32_t>(e, 0x18) = g_dat_5be668;
    at<float>(e, 0x74) = r * r;
    at<uint32_t>(e, 0x9c) = color;
    at<float>(e, 0x70) = r;
    at<float>(e, 0x7c) = at<float>(e, 0x78) * at<float>(e, 0x78);
    at<float>(e, 0xa8) = static_cast<float>(color & 0xff);
    at<float>(e, 0xa4) = static_cast<float>(at<uint8_t>(e, 0x9d));
    at<float>(e, 0x8c) = r;
    at<int>(e, 0x90) = 0;
    at<float>(e, 0xa0) = static_cast<float>(at<uint8_t>(e, 0x9e));
    at<float>(e, 0xac) = static_cast<float>(at<uint8_t>(e, 0x9f));
    list_push_back(a + 0xf0, e);
    return e;
}
RE_HOOK(0x53ed30, light_entry_add_53ed30, "56 57 8b 7c 24 0c 8d 87 f8 00 00 00");

// Legt ein Spielobjekt (0x164 Byte, genullt) an: Felder, 14 leere Listen, trägt es in g_objects ein und initialisiert
// die sechs Listen (six_lists_init_53d9c0).
// FUNCTION: STTA 0x53ea20
uint8_t* __cdecl object_create_53ea20(int a, int b, int c, int d) {
    uint8_t* o = static_cast<uint8_t*>(heap_alloc_zero(g_main_heap, 0x164));
    if (!o) return o;
    field8_set_53bee0(o, c);
    at<int>(o, 0x64) = b;
    at<int>(o, 0x68) = a;
    at<uint32_t>(o, 0x138) = 0x42a00000;
    at<uint32_t>(o, 0x13c) = 0x42a00000;
    at<uint32_t>(o, 0x140) = 0x42a00000;
    at<uint8_t*>(o, 0xc) = o;
    at<int>(o, 0x10) = 0;
    at<int>(o, 0x14) = 0;
    at<int>(o, 0x74) = d;
    at<int>(o, 0x60) = 0;
    at<int>(o, 0x50) = 0;
    at<int>(o, 0x4c) = 0;
    at<int>(o, 0x5c) = 0;
    at<int>(o, 0x48) = 0;
    at<int>(o, 0xe0) = 0;
    at<uint32_t>(o, 0x144) = 0x437f0000;
    at<uint32_t>(o, 0x148) = 0x437f0000;
    at<uint32_t>(o, 0x14c) = 0x437f0000;
    at<uint32_t>(o, 0x150) = 0x437f0000;
    at<uint32_t>(o, 0x154) = 0x437f0000;
    at<uint32_t>(o, 0x158) = 0xbf800000;
    at<int>(o, 0x15c) = 0;
    at<int>(o, 0x160) = 0;
    static const int lists[] = {0x38, 0x20, 0x28, 0x30, 0xd0, 0x18, 0x54, 0x6c, 0xbc, 0xf0, 0xf8, 0x40, 0xd8, 0xe4};
    for (int off : lists) list_init(o + off);
    list_insert_sorted(g_objects, o);
    at<int>(o, 0xec) = 0;
    six_lists_init_53d9c0(o, reinterpret_cast<int>(g_main_heap));
    return o;
}
RE_HOOK(0x53ea20, object_create_53ea20, "a1 3c 9d 86 00 56 57 68 64 01 00 00");

// Legt Instanz der Tabellenvorlage idx an (0x50 Byte, mit Referenzblock der Daten), hängt sie an parent+0x18 oder
// g_list_869f24 und liefert sie per message_deliver aus. Der Kopierzweig bei Vorlagenbit 2 hat im Original keine
// Abbruchbedingung (Index zählt endlos abwärts), hier genauso nachgebildet.
// FUNCTION: STTA 0x5379f0
uint8_t* __cdecl table_instance_new_5379f0(int idx, uint8_t* parent, int a3, int a4, int a5) {
    uint8_t* n = nullptr;
    uint8_t* t = g_table_869f3c[idx];
    if (t) {
        n = static_cast<uint8_t*>(heap_alloc(g_heap_869f18_w6, 0x50));
        if (n) {
            at<int>(n, 0xc) = idx;
            at<uint32_t>(n, 8) = at<uint32_t>(t, 4);
            at<uint8_t*>(n, 0x14) = parent;
            at<uint32_t>(n, 0x10) = at<uint32_t>(t, 8);
            at<int>(n, 0x28) = 0;
            at<uint8_t*>(n, 0x2c) = at<uint8_t*>(t, 0x10);
            at<uint8_t>(n, 0x30) = 0;
            list_init(n + 0x18);
            int* rc = at<int*>(t, 0x10);
            bool failed = false;
            if (!rc) {
                uint32_t flags = at<uint32_t>(t, 8);
                if (flags & 0xc) {
                    void* buf = (flags & 8) ? heap_alloc_zero(g_heap_869f18_w6, at<int>(t, 0xc))
                                            : heap_alloc(g_heap_869f18_w6, at<int>(t, 0xc));
                    void* nb = ref_block_new_537910(buf, at<int>(t, 0xc));
                    at<void*>(n, 0x2c) = nb;
                    if (!nb) failed = true;
                }
            } else if (at<uint8_t>(t, 8) & 2) {
                void* buf = heap_alloc(g_heap_869f18_w6, rc[1]);
                void* nb = ref_block_new_537910(buf, at<int*>(t, 0x10)[1]);
                at<void*>(n, 0x2c) = nb;
                if (!nb) {
                    failed = true;
                } else {
                    int i = at<int*>(t, 0x10)[1];
                    for (;;) {
                        --i;
                        at<uint8_t*>(at<uint8_t*>(n, 0x2c), 8)[i] = at<uint8_t*>(at<uint8_t*>(t, 0x10), 8)[i];
                    }
                }
            } else {
                ++*rc;
            }
            if (failed) {
                heap_free(n);
                ++g_dat_5bcaf8;
                return nullptr;
            }
            void* list = parent ? static_cast<void*>(parent + 0x18) : g_list_869f24_w6;
            list_push_back(list, n);
            at<uint32_t>(n, 0x20) = 0xababcdcd;
            at<uint32_t>(n, 0x24) = 0xefefdead;
            message_deliver(n, reinterpret_cast<void*>(a3), 1, a4, a5);
        }
    }
    ++g_dat_5bcaf8;
    return n;
}
RE_HOOK(0x5379f0, table_instance_new_5379f0, "a1 3c 9f 86 00 55 8b 6c 24 08");

// Baut vier Eckpunkte (je 7 Wörter, Farbe, x, y, z, u, v) für ein Rechteck aus Objekt a (+0x10/+0x14/+0x20/+0x24,
// Zeichner +0x50) und Bild b (+0x14/+0x18 Größe, +0x20..+0x2c UV, +0x30 Flags) und übergibt sie an die Methode +0xec
// der Zeichnertabelle (4 Eckpunkte, 1).
// FUNCTION: STTA 0x53a900
__declspec(naked) int __cdecl quad_submit_53a900(void*, void*, float, float, uint32_t, uint32_t) {
    __asm {
        sub esp, 0x7c
        mov ecx, dword ptr [esp + 0x80]
        mov eax, dword ptr [esp + 0x84]
        push esi
        fld dword ptr [ecx + 0x20]
        fadd dword ptr [ecx + 0x10]
        fadd dword ptr [esp + 0x8c]
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [ecx + 0x24]
        fadd dword ptr [ecx + 0x14]
        mov edx, dword ptr [esp + 0x8c]
        mov ecx, dword ptr [ecx + 0x50]
        mov dword ptr [esp + 0x18], edx
        mov edx, dword ptr [esp + 0x94]
        fadd dword ptr [esp + 0x90]
        fld dword ptr [eax + 0x20]
        fld dword ptr [eax + 0x24]
        mov dword ptr [esp + 0x20], edx
        mov edx, dword ptr [esp + 0x98]
        fst dword ptr [esp + 0xc]
        fld dword ptr [eax + 0x28]
        fadd dword ptr [eax + 0x20]
        mov dword ptr [esp + 0x14], edx
        mov dword ptr [esp + 0x30], edx
        mov dword ptr [esp + 0x4c], edx
        mov dword ptr [esp + 0x68], edx
        fstp dword ptr [esp + 0x8]
        fld dword ptr [eax + 0x2c]
        fadd dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x4]
        fld st(1)
        mov esi, dword ptr [esp + 0x4]
        fstp dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x44], esi
        mov esi, dword ptr [esp + 0x8c]
        fstp dword ptr [esp + 0x28]
        fld st(1)
        mov dword ptr [esp + 0x34], esi
        mov esi, dword ptr [esp + 0x94]
        fstp dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x3c], esi
        mov esi, dword ptr [esp + 0x8]
        fstp dword ptr [esp + 0x40]
        fild dword ptr [eax + 0x18]
        mov dword ptr [esp + 0x5c], esi
        mov esi, dword ptr [esp + 0x4]
        mov dword ptr [esp + 0x60], esi
        mov esi, dword ptr [esp + 0x94]
        fadd st(0), st(1)
        mov dword ptr [esp + 0x58], esi
        mov esi, dword ptr [esp + 0x8]
        mov dword ptr [esp + 0x78], esi
        mov esi, dword ptr [esp + 0xc]
        mov dword ptr [esp + 0x7c], esi
        fst dword ptr [esp + 0x38]
        fild dword ptr [eax + 0x14]
        mov eax, dword ptr [eax + 0x30]
        push eax
        push 0x1
        fadd dword ptr [esp + 0x94]
        lea eax, [esp + 0x18]
        push 0x4
        push eax
        push ecx
        fst dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x64]
        mov esi, dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x68]
        mov dword ptr [esp + 0x80], esi
        mov esi, dword ptr [esp + 0xa8]
        fstp dword ptr [esp + 0x84]
        mov dword ptr [esp + 0x88], esi
        mov edx, dword ptr [ecx + 0x74]
        mov edx, dword ptr [edx + 0x8]
        call dword ptr [edx + 0xec]
        add esp, 0x14
        pop esi
        add esp, 0x7c
        ret
    }
}
RE_HOOK(0x53a900, quad_submit_53a900, "83 ec 7c 8b 8c 24 80 00 00 00");

// Wie quad_submit_53a900, aber Breite und Höhe des Vierecks kommen als Floats aus den Argumenten.
// FUNCTION: STTA 0x53ad60
__declspec(naked) int __cdecl quad_submit_offset_53ad60(void*, void*, float, float, uint32_t, float, float, uint32_t) {
    __asm {
        sub esp, 0x7c
        mov ecx, dword ptr [esp + 0x80]
        mov eax, dword ptr [esp + 0x84]
        push esi
        fld dword ptr [ecx + 0x20]
        fadd dword ptr [ecx + 0x10]
        fadd dword ptr [esp + 0x8c]
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [ecx + 0x24]
        fadd dword ptr [ecx + 0x14]
        mov edx, dword ptr [esp + 0x8c]
        mov ecx, dword ptr [ecx + 0x50]
        mov dword ptr [esp + 0x18], edx
        mov edx, dword ptr [esp + 0x94]
        fadd dword ptr [esp + 0x90]
        fld dword ptr [eax + 0x20]
        fld dword ptr [eax + 0x24]
        mov dword ptr [esp + 0x20], edx
        mov edx, dword ptr [esp + 0xa0]
        fst dword ptr [esp + 0xc]
        fld dword ptr [eax + 0x28]
        fadd dword ptr [eax + 0x20]
        mov dword ptr [esp + 0x14], edx
        mov dword ptr [esp + 0x30], edx
        mov dword ptr [esp + 0x4c], edx
        mov dword ptr [esp + 0x68], edx
        fstp dword ptr [esp + 0x8]
        fld dword ptr [eax + 0x2c]
        fadd dword ptr [eax + 0x24]
        mov eax, dword ptr [eax + 0x30]
        push eax
        push 0x1
        lea eax, [esp + 0x18]
        push 0x4
        fstp dword ptr [esp + 0x10]
        fld st(1)
        mov esi, dword ptr [esp + 0x10]
        push eax
        fstp dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x54], esi
        mov esi, dword ptr [esp + 0x9c]
        fstp dword ptr [esp + 0x38]
        fld st(1)
        mov dword ptr [esp + 0x44], esi
        mov esi, dword ptr [esp + 0xa4]
        fstp dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x4c], esi
        mov esi, dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x50]
        mov dword ptr [esp + 0x6c], esi
        mov esi, dword ptr [esp + 0x14]
        fld st(0)
        fadd dword ptr [esp + 0xac]
        mov dword ptr [esp + 0x70], esi
        mov esi, dword ptr [esp + 0xa4]
        mov dword ptr [esp + 0x68], esi
        mov esi, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x88], esi
        mov esi, dword ptr [esp + 0x1c]
        fst dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x9c]
        fadd dword ptr [esp + 0xa8]
        mov dword ptr [esp + 0x8c], esi
        push ecx
        fst dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x64]
        mov esi, dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x68]
        mov dword ptr [esp + 0x80], esi
        mov esi, dword ptr [esp + 0xa8]
        fstp dword ptr [esp + 0x84]
        mov dword ptr [esp + 0x88], esi
        mov edx, dword ptr [ecx + 0x74]
        mov edx, dword ptr [edx + 0x8]
        call dword ptr [edx + 0xec]
        add esp, 0x14
        pop esi
        add esp, 0x7c
        ret
    }
}
RE_HOOK(0x53ad60, quad_submit_offset_53ad60, "83 ec 7c 8b 8c 24 80 00 00 00");

// Wie quad_submit_53a900, aber mit Versatz und Größe aus b +0xc/+0x10/+0x14/+0x18 (ganze Zahlen).
// FUNCTION: STTA 0x53aeb0
__declspec(naked) int __cdecl quad_submit_rect_53aeb0(void*, void*, float, float, uint32_t, uint32_t) {
    __asm {
        sub esp, 0x84
        mov edx, dword ptr [esp + 0x88]
        mov eax, dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0x90]
        fadd dword ptr [edx + 0x20]
        mov ecx, dword ptr [esp + 0x9c]
        push esi
        mov dword ptr [esp + 0x1c], ecx
        mov dword ptr [esp + 0x38], ecx
        mov dword ptr [esp + 0x54], ecx
        mov dword ptr [esp + 0x70], ecx
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x98]
        fadd dword ptr [edx + 0x24]
        fld dword ptr [eax + 0x20]
        fld dword ptr [eax + 0x24]
        mov ecx, dword ptr [eax + 0xc]
        mov esi, dword ptr [eax + 0x10]
        fst dword ptr [esp + 0x14]
        fld dword ptr [eax + 0x28]
        fadd dword ptr [eax + 0x20]
        mov dword ptr [esp + 0x8], ecx
        push edi
        mov edi, dword ptr [esp + 0xa0]
        mov edx, dword ptr [edx + 0x50]
        mov dword ptr [esp + 0x2c], edi
        fstp dword ptr [esp + 0x10]
        fld dword ptr [eax + 0x2c]
        fadd dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x14]
        fld st(1)
        mov edi, dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x50], edi
        fstp dword ptr [esp + 0x34]
        fild dword ptr [esp + 0xc]
        mov dword ptr [esp + 0xc], esi
        fadd dword ptr [esp + 0x98]
        fst dword ptr [esp + 0x8]
        fstp dword ptr [esp + 0x24]
        fild dword ptr [esp + 0xc]
        mov edi, dword ptr [esp + 0x8]
        mov dword ptr [esp + 0x40], edi
        mov edi, dword ptr [eax + 0x18]
        fadd st(0), st(2)
        add edi, esi
        mov esi, dword ptr [esp + 0xa0]
        mov dword ptr [esp + 0x48], esi
        mov esi, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x8], edi
        mov dword ptr [esp + 0x68], esi
        fst dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0x28]
        mov esi, dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0x6c], esi
        mov esi, dword ptr [eax + 0x14]
        fiadd dword ptr [esp + 0x8]
        add esi, ecx
        mov ecx, dword ptr [esp + 0xa0]
        mov dword ptr [esp + 0x8], esi
        mov dword ptr [esp + 0x64], ecx
        mov ecx, dword ptr [esp + 0x10]
        mov eax, dword ptr [eax + 0x30]
        mov dword ptr [esp + 0x84], ecx
        mov ecx, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x88], ecx
        push eax
        fst dword ptr [esp + 0x48]
        fild dword ptr [esp + 0xc]
        fadd dword ptr [esp + 0x9c]
        fst dword ptr [esp + 0xc]
        mov ecx, dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0x60]
        mov dword ptr [esp + 0x7c], ecx
        mov ecx, dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x80], ecx
        mov ecx, dword ptr [esp + 0xa4]
        mov dword ptr [esp + 0x84], ecx
        mov ecx, dword ptr [edx + 0x74]
        mov ecx, dword ptr [ecx + 0x8]
        push 0x1
        lea eax, [esp + 0x24]
        push 0x4
        push eax
        push edx
        call dword ptr [ecx + 0xec]
        add esp, 0x14
        pop edi
        pop esi
        add esp, 0x84
        ret
    }
}
RE_HOOK(0x53aeb0, quad_submit_rect_53aeb0, "81 ec 84 00 00 00 8b 94 24 88 00 00 00");

// Wie quad_submit_53a900, aber Größe und UV-Ausdehnung mit zwei Skalierungsfaktoren.
// FUNCTION: STTA 0x53abe0
__declspec(naked) int __cdecl quad_submit_scaled_53abe0(void*, void*, float, float, uint32_t, uint32_t, float, float) {
    __asm {
        sub esp, 0x84
        mov ecx, dword ptr [esp + 0x88]
        mov eax, dword ptr [esp + 0x8c]
        push esi
        fld dword ptr [ecx + 0x20]
        fadd dword ptr [ecx + 0x10]
        fadd dword ptr [esp + 0x94]
        fstp dword ptr [esp + 0x94]
        fld dword ptr [ecx + 0x24]
        fadd dword ptr [ecx + 0x14]
        mov edx, dword ptr [esp + 0x94]
        mov ecx, dword ptr [ecx + 0x50]
        mov dword ptr [esp + 0x20], edx
        mov edx, dword ptr [esp + 0x9c]
        fadd dword ptr [esp + 0x98]
        fld dword ptr [eax + 0x20]
        fld dword ptr [eax + 0x24]
        mov dword ptr [esp + 0x28], edx
        mov edx, dword ptr [esp + 0xa0]
        fst dword ptr [esp + 0x14]
        fld dword ptr [esp + 0xa4]
        fmul dword ptr [eax + 0x28]
        mov dword ptr [esp + 0x1c], edx
        mov dword ptr [esp + 0x38], edx
        mov dword ptr [esp + 0x54], edx
        mov dword ptr [esp + 0x70], edx
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x8]
        fld dword ptr [esp + 0xa8]
        fmul dword ptr [eax + 0x2c]
        fadd dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0xc]
        fild dword ptr [eax + 0x14]
        mov esi, dword ptr [esp + 0xc]
        mov dword ptr [esp + 0x4c], esi
        mov esi, dword ptr [esp + 0x94]
        fmul dword ptr [esp + 0xa4]
        mov dword ptr [esp + 0x3c], esi
        mov esi, dword ptr [esp + 0x9c]
        mov dword ptr [esp + 0x44], esi
        mov esi, dword ptr [esp + 0x8]
        mov dword ptr [esp + 0x64], esi
        mov esi, dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0x4]
        fild dword ptr [eax + 0x18]
        mov dword ptr [esp + 0x68], esi
        mov esi, dword ptr [esp + 0x9c]
        mov dword ptr [esp + 0x60], esi
        mov esi, dword ptr [esp + 0x8]
        fmul dword ptr [esp + 0xa8]
        mov eax, dword ptr [eax + 0x30]
        mov dword ptr [esp + 0x80], esi
        mov esi, dword ptr [esp + 0x14]
        push eax
        mov dword ptr [esp + 0x88], esi
        push 0x1
        fstp dword ptr [esp + 0x18]
        fld st(1)
        lea eax, [esp + 0x20]
        push 0x4
        fstp dword ptr [esp + 0x38]
        push eax
        push ecx
        fstp dword ptr [esp + 0x44]
        fld st(1)
        fstp dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x24]
        fadd st(0), st(1)
        fst dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [esp + 0xa8]
        fst dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x6c]
        mov esi, dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x70]
        mov dword ptr [esp + 0x88], esi
        mov esi, dword ptr [esp + 0xb0]
        fstp dword ptr [esp + 0x8c]
        mov dword ptr [esp + 0x90], esi
        mov edx, dword ptr [ecx + 0x74]
        mov edx, dword ptr [edx + 0x8]
        call dword ptr [edx + 0xec]
        add esp, 0x14
        pop esi
        add esp, 0x84
        ret
    }
}
RE_HOOK(0x53abe0, quad_submit_scaled_53abe0, "81 ec 84 00 00 00 8b 8c 24 88 00 00 00");

// Wie quad_submit_rect_53aeb0, Variante mit anderer Stapelnutzung (gleiche Eckpunkte).
// FUNCTION: STTA 0x53a780
__declspec(naked) int __cdecl quad_submit_rect_53a780(void*, void*, float, float, uint32_t, uint32_t) {
    __asm {
        sub esp, 0x84
        mov ecx, dword ptr [esp + 0x88]
        mov eax, dword ptr [esp + 0x8c]
        push ebx
        push esi
        fld dword ptr [ecx + 0x20]
        fadd dword ptr [ecx + 0x10]
        mov esi, dword ptr [eax + 0xc]
        push edi
        mov dword ptr [esp + 0x10], esi
        mov edi, dword ptr [eax + 0x10]
        fadd dword ptr [esp + 0x9c]
        mov edx, dword ptr [esp + 0xa4]
        mov dword ptr [esp + 0x30], edx
        mov edx, dword ptr [esp + 0xa8]
        mov dword ptr [esp + 0x24], edx
        mov dword ptr [esp + 0x40], edx
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [ecx + 0x24]
        fadd dword ptr [ecx + 0x14]
        mov ecx, dword ptr [ecx + 0x50]
        mov dword ptr [esp + 0x5c], edx
        mov dword ptr [esp + 0x78], edx
        fadd dword ptr [esp + 0xa0]
        fld dword ptr [eax + 0x20]
        fld dword ptr [eax + 0x24]
        fst dword ptr [esp + 0x1c]
        fld dword ptr [eax + 0x28]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [eax + 0x2c]
        fadd dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x18]
        fld st(1)
        mov ebx, dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x54], ebx
        fstp dword ptr [esp + 0x38]
        fild dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], edi
        fadd dword ptr [esp + 0x9c]
        fst dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0x28]
        fild dword ptr [esp + 0x10]
        mov ebx, dword ptr [esp + 0xc]
        mov dword ptr [esp + 0x44], ebx
        mov ebx, dword ptr [eax + 0x18]
        fadd st(0), st(2)
        add ebx, edi
        mov edi, dword ptr [esp + 0xa4]
        mov dword ptr [esp + 0x4c], edi
        mov edi, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0xc], ebx
        mov dword ptr [esp + 0x6c], edi
        fst dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x2c]
        mov edi, dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x50]
        mov dword ptr [esp + 0x70], edi
        mov edi, dword ptr [eax + 0x14]
        fiadd dword ptr [esp + 0xc]
        add edi, esi
        mov esi, dword ptr [esp + 0xa4]
        mov dword ptr [esp + 0xc], edi
        mov dword ptr [esp + 0x68], esi
        mov esi, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x88], esi
        mov esi, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x8c], esi
        fst dword ptr [esp + 0x48]
        fild dword ptr [esp + 0xc]
        fadd dword ptr [esp + 0x9c]
        fst dword ptr [esp + 0xc]
        mov esi, dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0x60]
        mov dword ptr [esp + 0x7c], esi
        mov esi, dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x80], esi
        mov esi, dword ptr [esp + 0xa4]
        mov dword ptr [esp + 0x84], esi
        mov edx, dword ptr [ecx + 0x74]
        mov eax, dword ptr [eax + 0x30]
        mov edx, dword ptr [edx + 0x8]
        push eax
        push 0x1
        lea eax, [esp + 0x28]
        push 0x4
        push eax
        push ecx
        call dword ptr [edx + 0xec]
        add esp, 0x14
        pop edi
        pop esi
        pop ebx
        add esp, 0x84
        ret
    }
}
RE_HOOK(0x53a780, quad_submit_rect_53a780, "81 ec 84 00 00 00 8b 8c 24 88 00 00 00");

// Dreht a in Richtung b um höchstens den Winkel (auf -pi..pi begrenzt) nach out; reicht der Winkel bis b (cos(Winkel)
// <= a·b), wird b kopiert.
// FUNCTION: STTA 0x53c3e0
__declspec(naked) void __cdecl vec3_rotate_toward_53c3e0(const float*, const float*, float, float*) {
    __asm {
        sub esp, 0x18
        push ebx
        push esi
        mov esi, dword ptr [esp + 0x24]
        push edi
        mov edi, dword ptr [esp + 0x2c]
        fld dword ptr [esi + 0x4]
        fmul dword ptr [edi + 0x4]
        fld dword ptr [edi + 0x8]
        fmul dword ptr [esi + 0x8]
        faddp st(1), st(0)
        fld dword ptr [esi]
        fmul dword ptr [edi]
        faddp st(1), st(0)
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x30]
        mov eax, 0x55c4e8
        fcomp dword ptr [eax]
        fnstsw ax
        test ah, 0x41
        jnz L_53c43c
        fld dword ptr [esp + 0x30]
        mov eax, 0x55c338
        fcomp dword ptr [eax]
        fnstsw ax
        test ah, 0x1
        jz L_53c432
        mov eax, dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x30], eax
        jmp L_53c444
    L_53c432:
        mov dword ptr [esp + 0x30], 0x40490fdb
        jmp L_53c444
    L_53c43c:
        mov dword ptr [esp + 0x30], 0xc0490fdb
    L_53c444:
        mov ebx, dword ptr [esp + 0x30]
        push ebx
        mov eax, 0x53c9d0
        call eax
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x2c]
        fcomp dword ptr [esp + 0x34]
        add esp, 0x4
        fnstsw ax
        test ah, 0x1
        jz L_53c554
        push ebx
        mov eax, 0x53c9e0
        call eax
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esi + 0x8]
        fmul dword ptr [edi + 0x4]
        fld dword ptr [esi + 0x4]
        fmul dword ptr [edi + 0x8]
        lea ecx, [esp + 0x10]
        push ecx
        fsubp st(1), st(0)
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esi]
        fmul dword ptr [edi + 0x8]
        fld dword ptr [edi]
        fmul dword ptr [esi + 0x8]
        fsubp st(1), st(0)
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esi + 0x4]
        fmul dword ptr [edi]
        fld dword ptr [esi]
        fmul dword ptr [edi + 0x4]
        fsubp st(1), st(0)
        fstp dword ptr [esp + 0x1c]
        mov eax, 0x53ca50
        call eax
        fstp st(0)
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esi + 0x4]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esi + 0x8]
        mov eax, dword ptr [esp + 0x3c]
        add esp, 0x8
        fsubp st(1), st(0)
        fld dword ptr [esp + 0xc]
        fmul dword ptr [esi + 0x8]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esi]
        fsubp st(1), st(0)
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi]
        fld dword ptr [esp + 0xc]
        fmul dword ptr [esi + 0x4]
        fsubp st(1), st(0)
        fstp dword ptr [esp + 0x20]
        fmul dword ptr [esp + 0x28]
        fld st(0)
        fstp dword ptr [eax]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x28]
        fst dword ptr [esp + 0x34]
        fstp dword ptr [eax + 0x4]
        fld dword ptr [esp + 0x20]
        fmul dword ptr [esp + 0x28]
        fst dword ptr [esp + 0x28]
        fstp dword ptr [eax + 0x8]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esi]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esi + 0x4]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esi + 0x8]
        fstp dword ptr [esp + 0x20]
        fxch st(1)
        fadd st(0), st(1)
        fstp dword ptr [eax]
        fstp st(0)
        fld dword ptr [esp + 0x34]
        fadd dword ptr [esp + 0x1c]
        pop edi
        pop esi
        pop ebx
        fstp dword ptr [eax + 0x4]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [eax + 0x8]
        add esp, 0x18
        ret
    L_53c554:
        mov edx, dword ptr [esp + 0x34]
        mov eax, dword ptr [edi]
        mov dword ptr [edx], eax
        mov ecx, dword ptr [edi + 0x4]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [edi + 0x8]
        pop edi
        pop esi
        mov dword ptr [edx + 0x8], eax
        pop ebx
        add esp, 0x18
        ret
    }
}
RE_HOOK(0x53c3e0, vec3_rotate_toward_53c3e0, "83 ec 18 53 56 8b 74 24 24");

// ---- Paket w11_6 (Funktionen bis 600 Byte)
namespace {
void*& g_list_pool = re::global<void*>(0x869f34);
void*& g_dat_869f6c = re::global<void*>(0x869f6c);
void*& g_dat_869f44 = re::global<void*>(0x869f44);
void*& g_dat_869f38 = re::global<void*>(0x869f38);
int& g_dat_869f68 = re::global<int>(0x869f68);
int& g_dat_869f1c = re::global<int>(0x869f1c);
int& g_dat_869f14 = re::global<int>(0x869f14);
float& g_float_55c474 = re::global<float>(0x55c474);
const float& g_dat_55ca08 = re::global<const float>(0x55ca08);  // 1.0001
const float& g_dat_55ca04 = re::global<const float>(0x55ca04);  // -1.0001
const float& g_dat_55ca00 = re::global<const float>(0x55ca00);  // -0.0001
const float& g_dat_55c9fc = re::global<const float>(0x55c9fc);  // 0.9999
const float& g_dat_55c9f8 = re::global<const float>(0x55c9f8);  // -0.9999
const float& g_dat_55c408 = re::global<const float>(0x55c408);  // 0.35
auto* const bt_malloc = re::orig<void* __cdecl(int)>(0x531de0);
auto* const list_create = re::orig<void* __cdecl()>(0x53bf10);
auto* const list_free_all = re::orig<int __cdecl(void*)>(0x53bf50);
auto* const float_to_int = re::orig<int __cdecl(float)>(0x53e5e0);
auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
auto* const fpu_tan = re::orig<float __cdecl(float)>(0x53c5b0);

// Eckpunkt der Quad-Zeichenfunktionen: 0x1c Byte, das erste Dword bleibt wie im Original unbelegt.
struct TlVert {
    uint32_t pad;
    uint32_t color;
    float x, y, z, u, v;
};
static_assert(sizeof(TlVert) == 0x1c);

// Gemeinsamer Schluss von 0x539920, 0x539710 und 0x5394c0: Zeichenfunktion der Ansicht, Slot je nach Bit 0x800000
// (0xd8) oder 0x100000 (0xf0) in +0x10 des Knotens, sonst 0xd4. Argumente: Gerät (view+0x50), 4 Ecken, 1, Textur, 0,
// -1.
int quad_submit(uint8_t* view, uint8_t* n, TlVert* vs) {
    uint8_t* dev = at<uint8_t*>(view, 0x50);
    uint8_t* tab = at<uint8_t*>(at<uint8_t*>(dev, 0x74), 8);
    int tex = at<int>(at<uint8_t*>(n, 8), 8);
    uint32_t flags = at<uint32_t>(n, 0x10);
    int slot = (flags & 0x800000) ? 0xd8 : (flags & 0x100000) ? 0xf0 : 0xd4;
    auto fn = at<int(__cdecl*)(void*, void*, int, int, int, int, int)>(tab, slot);
    return fn(dev, vs, 4, 1, tex, 0, -1);
}
}  // namespace

// Ruft den Eintrag +0x20 der Tabelle bei [[p+0x74]+8] mit p auf und danach 0x535de0; ohne Tabelle 0.
// FUNCTION: STTA 0x534d20
int __cdecl release_slot20_534d20(uint8_t* p) {
    uint8_t* tab = at<uint8_t*>(at<uint8_t*>(p, 0x74), 8);
    if (!tab) return 0;
    at<void(__cdecl*)(void*)>(tab, 0x20)(p);
    return view_node_free_535de0(p);
}
RE_HOOK(0x534d20, release_slot20_534d20, "56 8b 74 24 08 8b 46 74");

// Hauptspeicher der Engine (Namen "SGE_SysGlobalBlock" und die Teilheaps) anlegen, Listen und Tabelle erzeugen.
// size 0: Größe aus return16_double_plus_48 und return_16. Gibt 1 zurück, wenn alle Teile da sind.
// FUNCTION: STTA 0x531b90
int __cdecl sge_memory_init_531b90(int size) {
    if (size == 0) {
        int a = return16_double_plus_48_532860();
        int b = return_16_532850();
        size = (a + b) * 11;
        int c = return16_double_plus_48_532860();
        size = size + c + 0x1e9cea0;
    }
    g_dat_869f6c = bt_malloc(size);
    g_dat_869f44 = heap_init(g_dat_869f6c, reinterpret_cast<void*>(size), &re::global<const char>(0x5ac4d8));
    if (g_dat_869f44) {
        auto sub_heap = [](const char* name, int extra) {
            int s1 = return16_double_plus_48_532860() + extra;
            int s2 = return16_double_plus_48_532860() + extra;
            void* blk = heap_alloc(g_dat_869f44, s2);
            return heap_init(blk, reinterpret_cast<void*>(s1), name);
        };
        g_list_pool = sub_heap(&re::global<const char>(0x5ac4c8), 0x30d40);
        g_heap_869f18_w6 = sub_heap(&re::global<const char>(0x5ac4bc), 0xf4240);
        g_heap_869f30_w6 = sub_heap(&re::global<const char>(0x5ac4b0), 0x186a0);
        g_heap_869f28 = sub_heap(&re::global<const char>(0x5ac4a4), 0x186a0);
        g_dat_869f38 = sub_heap(&re::global<const char>(0x5ac498), 0x30d40);
        g_list_869f24_w6 = list_create();
        g_message_queue = list_create();
        g_timers = list_create();
        g_timers_ms = list_create();
        g_views = list_create();
        g_dat_869f68 = 1;
        g_dat_869f1c = 1;
        g_table_869f3c = static_cast<uint8_t**>(heap_alloc_zero(g_heap_869f28, 2000));
        g_dat_869f14 = 0;
        time_reset_537460();
    }
    return (g_list_pool && g_heap_869f18_w6 && g_heap_869f30_w6 && g_table_869f3c && g_heap_869f28) ? 1 : 0;
}
RE_HOOK(0x531b90, sge_memory_init_531b90, "56 8b 74 24 08 85 f6 75 20");

// Ruft table_instance_new_5379f0 mit (0x20, a, 0, b, 0).
// FUNCTION: STTA 0x530c30
uint8_t* __cdecl table_instance_new_20_530c30(uint8_t* a, int b) {
    return table_instance_new_5379f0(0x20, a, 0, b, 0);
}
RE_HOOK(0x530c30, table_instance_new_20_530c30, "8b 44 24 08 33 c9 51 50");

// Leert die Liste bei +0x28: erstes Element nach 0x53f970 geben, bis sie leer ist. Gibt 1 zurück.
// FUNCTION: STTA 0x53ec20
int __cdecl list28_drain_53ec20(uint8_t* p) {
    while (void* n = list_first(p + 0x28)) spw_object_free_53f970(static_cast<uint8_t*>(n));
    return 1;
}
RE_HOOK(0x53ec20, list28_drain_53ec20, "8b 44 24 04 56 8d 70 28");

// Referenzblock bei +0x2c: Zähler senken, bei 0 beide Heapblöcke (Daten +8 und Block) freigeben, Zeiger löschen und
// den Zähler 0x5bcaf8 senken; danach 0x537c20. p == 0: 1.
// FUNCTION: STTA 0x537bc0
int __cdecl ref_release_2c_537bc0(uint8_t* p) {
    if (!p) return 1;
    int* r = at<int*>(p, 0x2c);
    if (r) {
        *r = *r - 1;
        r = at<int*>(p, 0x2c);
        if (*r == 0) {
            heap_free(at<void*>(r, 8));
            heap_free(at<void*>(p, 0x2c));
            at<int>(p, 0x2c) = 0;
            g_dat_5bcaf8 = g_dat_5bcaf8 - 1;
        }
    }
    return list_delete_clear_queue_537c20(p);
}
RE_HOOK(0x537bc0, ref_release_2c_537bc0, "56 8b 74 24 08 85 f6 75 07");

// Alle Einträge der Liste b+0x58 mit gesetztem +0x30 an quad_submit_rect_53a780 (0x53a780) geben (a, Eintrag, c, d, e,
// b+0x54). Gibt 0 zurück.
// FUNCTION: STTA 0x53b030
int __cdecl list58_call_53a780_53b030(void* a, uint8_t* b, float c, float d, uint32_t e) {
    for (void* n = list_first(b + 0x58); n; n = list_next(b + 0x58, n)) {
        if (at<int>(n, 0x30)) quad_submit_rect_53a780(a, n, c, d, e, at<uint32_t>(b, 0x54));
    }
    return 0;
}
RE_HOOK(0x53b030, list58_call_53a780_53b030, "56 57 8b 7c 24 10 8d 47 58");

// Wie 0x53b030, aber mit quad_submit_offset_53ad60 (0x53ad60): Position ((x + Eintrag+0xc) * sx, (y + Eintrag+0x10) *
// sy), Größe (+0x14 * sx, +0x18 * sy).
// FUNCTION: STTA 0x53b090
int __cdecl list58_call_53ad60_scaled_53b090(void* a, uint8_t* b, float x, float y, uint32_t e, float sx, float sy) {
    for (void* n = list_first(b + 0x58); n; n = list_next(b + 0x58, n)) {
        if (at<int>(n, 0x30)) {
            float h = static_cast<float>(at<int>(n, 0x18)) * sy;
            float w = static_cast<float>(at<int>(n, 0x14)) * sx;
            float py = (static_cast<float>(at<int>(n, 0x10)) + y) * sy;
            float px = (static_cast<float>(at<int>(n, 0xc)) + x) * sx;
            quad_submit_offset_53ad60(a, n, px, py, e, w, h, at<uint32_t>(b, 0x54));
        }
    }
    return 0;
}
RE_HOOK(0x53b090, list58_call_53ad60_scaled_53b090, "53 8b 5c 24 0c 56 57 8d 7b 58");

// Alle Elemente der Liste p+0x130 an 0x53e5b0 geben, dann die Listen +0x108, +0x110, +0x130, +0x120, +0x118, +0x128
// freigeben und +0x100 auf 0. Gibt das Ergebnis des letzten list_free_all zurück.
// FUNCTION: STTA 0x53da20
int __cdecl lists_free_all_53da20(uint8_t* p) {
    uint8_t* l = p + 0x130;
    while (void* n = list_first(l)) tess_node_recycle_53e5b0(static_cast<uint8_t*>(n));
    list_free_all(p + 0x108);
    list_free_all(p + 0x110);
    list_free_all(l);
    list_free_all(p + 0x120);
    list_free_all(p + 0x118);
    int r = list_free_all(p + 0x128);
    at<int>(p, 0x100) = 0;
    return r;
}
RE_HOOK(0x53da20, lists_free_all_53da20, "56 8b 74 24 08 57 8d be 30 01 00 00");

// Umschließendes Rechteck der Eckpunkte von c (Zähler +0x9c, ab +0x20, Abstand 0x1c), mal Skalierung b+0x1db4 in
// Rasterzellen (b+0x1d94 breit, b+0x1d98 hoch, Zellen 0x74 Byte ab b+0x1dd8) umgerechnet; je Zelle 0x53e5f0 (a, Zelle,
// c).
// FUNCTION: STTA 0x53e830
void __cdecl tess_bounds_link_53e830(uint8_t* a, uint8_t* b, uint8_t* c) {
    float xmax = at<float>(c, 0x20), ymax = at<float>(c, 0x24);
    float xmin = xmax, ymin = ymax;
    uint32_t cnt = at<uint32_t>(c, 0x9c);
    if (cnt > 1) {
        const uint8_t* v = c + 0x3c;
        for (uint32_t i = cnt - 1; i != 0; --i, v += 0x1c) {
            float vx = *reinterpret_cast<const float*>(v);
            float vy = *reinterpret_cast<const float*>(v + 4);
            if (vx > xmax) xmax = vx;
            if (!(vx >= xmin)) xmin = vx;
            if (vy > ymax) ymax = vy;
            if (ymin > vy) ymin = vy;
        }
    }
    uint32_t ix0 = static_cast<uint32_t>(float_to_int(xmin * at<float>(b, 0x1db4)));
    uint32_t iy0 = static_cast<uint32_t>(float_to_int(ymin * at<float>(b, 0x1db4)));
    uint32_t ix1 = static_cast<uint32_t>(ceil_to_int_53c1f0(xmax * at<float>(b, 0x1db4)));
    uint32_t iy1 = static_cast<uint32_t>(ceil_to_int_53c1f0(ymax * at<float>(b, 0x1db4)));
    uint32_t w = at<uint32_t>(b, 0x1d94);
    uint32_t idx = w * iy0 + ix0;
    uint32_t skip = w - ix1 + ix0;
    uint32_t y = iy0;
    if (y >= iy1) return;
    for (;;) {
        if (ix0 < ix1) {
            uint32_t off = idx * 0x74;
            idx = idx + (ix1 - ix0);
            for (uint32_t x = ix0; x < ix1; ++x, off += 0x74) {
                if (y < at<uint32_t>(b, 0x1d98) && x < at<uint32_t>(b, 0x1d94))
                    tess_link_create_53e5f0(a, at<uint8_t*>(b, 0x1dd8) + off, c);
            }
        }
        idx += skip;
        if (++y >= iy1) break;
    }
}
RE_HOOK(0x53e830, tess_bounds_link_53e830, "83 ec 28 8b 44 24 34 8b 48 20");

// Bilinear gemischte RGB-Farbe aus vier Farben (a, b oben, c, d unten) mit Gewichten t (waagrecht) und u (senkrecht),
// je Kanal ((a*(1-t) + b*t) * (1-u) + (c*(1-t) + d*t) * u) über __ftol abgeschnitten. x87 wie im Original; Alpha
// entfällt.
// FUNCTION: STTA 0x53d820
__declspec(naked) uint32_t __cdecl color_bilerp_53d820(uint32_t, uint32_t, uint32_t, uint32_t, float, float) {
    __asm {
        sub esp, 8
        mov eax, 0x55c30c
        fld dword ptr [eax]
        push ebx
        push ebp
        fsub dword ptr [esp + 0x24]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x1c]
        mov ebx, dword ptr [esp + 0x20]
        mov eax, 0x55c30c
        fld dword ptr [eax]
        fsub dword ptr [esp + 0x30]
        mov eax, edi
        xor esi, esi
        shr eax, 0x10
        and eax, 0xff
        mov dword ptr [esp + 0x14], esi
        mov dword ptr [esp + 0x10], eax
        mov ecx, ebx
        fild qword ptr [esp + 0x10]
        shr ecx, 0x10
        and ecx, 0xff
        mov dword ptr [esp + 0x14], esi
        fmul st(0), st(2)
        mov dword ptr [esp + 0x10], ecx
        mov ebp, dword ptr [esp + 0x24]
        fild qword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x28]
        mov edx, ebp
        shr edx, 0x10
        fmul dword ptr [esp + 0x2c]
        and edx, 0xff
        mov dword ptr [esp + 0x14], esi
        mov dword ptr [esp + 0x10], edx
        faddp st(1), st(0)
        shr eax, 0x10
        and eax, 0xff
        fmul st(0), st(1)
        fild qword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], eax
        mov dword ptr [esp + 0x14], esi
        fmul st(0), st(3)
        fild qword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x2c]
        faddp st(1), st(0)
        fmul dword ptr [esp + 0x30]
        faddp st(1), st(0)
        mov eax, 0x54dd50
        call eax
        mov ecx, edi
        mov edx, eax
        shr ecx, 8
        and ecx, 0xff
        mov dword ptr [esp + 0x14], esi
        mov dword ptr [esp + 0x10], ecx
        mov eax, ebx
        fild qword ptr [esp + 0x10]
        shr eax, 8
        and eax, 0xff
        mov dword ptr [esp + 0x14], esi
        fmul st(0), st(2)
        mov dword ptr [esp + 0x10], eax
        mov ecx, dword ptr [esp + 0x28]
        fild qword ptr [esp + 0x10]
        shr ebp, 8
        shl edx, 8
        fmul dword ptr [esp + 0x2c]
        and ebp, 0xff
        mov dword ptr [esp + 0x14], esi
        mov dword ptr [esp + 0x10], ebp
        faddp st(1), st(0)
        fmul st(0), st(1)
        fild qword ptr [esp + 0x10]
        fmul st(0), st(3)
        shr ecx, 8
        and ecx, 0xff
        mov dword ptr [esp + 0x14], esi
        mov dword ptr [esp + 0x10], ecx
        mov ebp, edx
        fild qword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x2c]
        faddp st(1), st(0)
        fmul dword ptr [esp + 0x30]
        faddp st(1), st(0)
        mov eax, 0x54dd50
        call eax
        and edi, 0xff
        mov dword ptr [esp + 0x14], esi
        mov dword ptr [esp + 0x10], edi
        and ebx, 0xff
        fild qword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], ebx
        mov dword ptr [esp + 0x14], esi
        fmul st(0), st(2)
        fild qword ptr [esp + 0x10]
        or ebp, eax
        mov eax, dword ptr [esp + 0x24]
        and eax, 0xff
        mov dword ptr [esp + 0x14], esi
        fmul dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [esp + 0x28]
        and eax, 0xff
        faddp st(1), st(0)
        shl ebp, 8
        fmul st(0), st(1)
        fild qword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], eax
        mov dword ptr [esp + 0x14], esi
        fmul st(0), st(3)
        fild qword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x2c]
        faddp st(1), st(0)
        fmul dword ptr [esp + 0x30]
        faddp st(1), st(0)
        mov eax, 0x54dd50
        call eax
        pop edi
        or eax, ebp
        fstp st(0)
        pop esi
        pop ebp
        fstp st(0)
        pop ebx
        add esp, 8
        ret
    }
}
RE_HOOK(0x53d820, color_bilerp_53d820, "83 ec 08 d9 05 0c c3 55 00");

// Textur-Quad mit Drehung: Eckpunkte aus Objekt a (+0x10/+0x20, +0x14/+0x24 plus px, py) und Ausschnitt b (Größe
// +0x14/+0x18, UV +0x20..+0x2c), mit 4x4-Drehmatrix um winkel gedreht, um (tx, ty) verschoben, an Zeichenfunktion
// [Gerät a+0x50 +0xec].
// FUNCTION: STTA 0x53aa40
int __cdecl quad_rotated_draw_53aa40(uint8_t* a, uint8_t* b, float px, float py, float z, uint32_t color, float angle,
                                     float tx, float ty) {
    TlVert vs[4];
    float x0 = at<float>(a, 0x20) + at<float>(a, 0x10) + px;
    float y0 = at<float>(a, 0x24) + at<float>(a, 0x14) + py;
    float u0 = at<float>(b, 0x20);
    float v0 = at<float>(b, 0x24);
    float u1 = at<float>(b, 0x28) + u0;
    float v1 = at<float>(b, 0x2c) + v0;
    float y1 = static_cast<float>(at<int>(b, 0x18)) + y0;
    float x1 = static_cast<float>(at<int>(b, 0x14)) + x0;
    vs[0] = {0, color, x0, y0, z, u0, v0};
    vs[1] = {0, color, x0, y1, z, u0, v1};
    vs[2] = {0, color, x1, y1, z, u1, v1};
    vs[3] = {0, color, x1, y0, z, u1, v0};
    float m[16];
    matrix4_rotation_53cb30(angle, m);
    for (int i = 0; i < 4; ++i) {
        matrix_transform_vec3_53c7d0(m, &vs[i].x, &vs[i].x);
        vs[i].x = tx + vs[i].x;
        vs[i].y = ty + vs[i].y;
    }
    uint8_t* dev = at<uint8_t*>(a, 0x50);
    auto fn = at<int(__cdecl*)(void*, void*, int, int, int)>(at<uint8_t*>(at<uint8_t*>(dev, 0x74), 8), 0xec);
    return fn(dev, vs, 4, 1, at<int>(b, 0x30));
}
RE_HOOK(0x53aa40, quad_rotated_draw_53aa40, "81 ec bc 00 00 00 53");

// Sprite-Quad (Knoten n, Ansicht view): Halbgröße aus +0x28/+0x2c des Bildes [n+8], Spiegelung per Bit 0x10/0x20 in
// +0x10, Mittelpunkt +0x14 über Matrix [[view+0x54]+8]+0x5c, Versatz -(+0x40), -(+0x44), Farben ab +0x48 bei Bit 0x200.
// FUNCTION: STTA 0x539920
int __cdecl quad_draw_539920(uint8_t* n, uint8_t* view) {
    TlVert vs[4];
    uint32_t flags = at<uint32_t>(n, 0x10);
    uint8_t* spr = at<uint8_t*>(n, 8);
    float hw = at<float>(spr, 0x28);
    float hh = at<float>(spr, 0x2c);
    float u0, v0;
    if (flags & 0x10) {
        u0 = hw + at<float>(n, 0x30);
        hw = -hw;
    } else {
        u0 = at<float>(n, 0x30);
    }
    if (flags & 0x20) {
        v0 = hh + at<float>(n, 0x34);
        hh = -hh;
    } else {
        v0 = at<float>(n, 0x34);
    }
    float dx = -at<float>(n, 0x40);
    float dy = -at<float>(n, 0x44);
    float p[3];
    vec3_transform(reinterpret_cast<const float*>(at<uint8_t*>(at<uint8_t*>(view, 0x54), 8) + 0x5c),
                   reinterpret_cast<const float*>(n + 0x14), p);
    for (uint32_t i = 0; i < 4; ++i) {
        vs[i].color = (flags & 0x200) ? at<uint32_t>(n, 0x48 + i * 4) : 0xffffffffu;
        vs[i].u = u0;
        vs[i].v = v0;
        vs[i].x = p[0] + dx;
        vs[i].y = p[1] - dy;
        vs[i].z = p[2];
        if (i == 2) {
            hw = -hw;
            hh = -hh;
        }
        if (i & 1) {
            dx = -dx;
            u0 = u0 + hw;
        } else {
            dy = -dy;
            v0 = v0 + hh;
        }
    }
    return quad_submit(view, n, vs);
}
RE_HOOK(0x539920, quad_draw_539920, "81 ec 98 00 00 00 53 55 56");

// Wie 0x539920, aber um den Winkel +0x20 des Knotens gedreht (cos/sin über 0x53c9d0/0x53c9e0).
// FUNCTION: STTA 0x539710
int __cdecl quad_draw_rot_539710(uint8_t* n, uint8_t* view) {
    TlVert vs[4];
    uint32_t flags = at<uint32_t>(n, 0x10);
    uint8_t* spr = at<uint8_t*>(n, 8);
    float hw = at<float>(spr, 0x28);
    float hh = at<float>(spr, 0x2c);
    float u0, v0;
    if (flags & 0x10) {
        u0 = hw + at<float>(n, 0x30);
        hw = -hw;
    } else {
        u0 = at<float>(n, 0x30);
    }
    if (flags & 0x20) {
        v0 = hh + at<float>(n, 0x34);
        hh = -hh;
    } else {
        v0 = at<float>(n, 0x34);
    }
    float dx = -at<float>(n, 0x40);
    float dy = -at<float>(n, 0x44);
    float p[3];
    vec3_transform(reinterpret_cast<const float*>(at<uint8_t*>(at<uint8_t*>(view, 0x54), 8) + 0x5c),
                   reinterpret_cast<const float*>(n + 0x14), p);
    float cs = fpu_cos(at<float>(n, 0x20));
    float sn = fpu_sin(at<float>(n, 0x20));
    for (uint32_t i = 0; i < 4; ++i) {
        vs[i].color = (flags & 0x200) ? at<uint32_t>(n, 0x48 + i * 4) : 0xffffffffu;
        vs[i].u = u0;
        vs[i].v = v0;
        vs[i].x = (cs * dx + sn * dy) + p[0];
        vs[i].y = p[1] - (cs * dy - sn * dx);
        vs[i].z = p[2];
        if (i == 2) {
            hw = -hw;
            hh = -hh;
        }
        if (i & 1) {
            dx = -dx;
            u0 = u0 + hw;
        } else {
            dy = -dy;
            v0 = v0 + hh;
        }
    }
    return quad_submit(view, n, vs);
}
RE_HOOK(0x539710, quad_draw_rot_539710, "81 ec a0 00 00 00 53 55 56");

// Wie 0x539920, Größe und Versatz aber mit dem Bildschirmmaßstab ([view+0x50]+0x18/+0x1c mal
// [[view+0x54]+8]+0xa4/+0xa8/+0x10, verdoppelt); Mittelpunkt bei Bit 0x4000 in +0x10 über 0x535a60 in
// Ansichtskoordinaten, z aus +0x1c.
// FUNCTION: STTA 0x5394c0
int __cdecl quad_draw_scaled_5394c0(uint8_t* n, uint8_t* view) {
    TlVert vs[4];
    uint32_t flags = at<uint32_t>(n, 0x10);
    uint8_t* spr = at<uint8_t*>(n, 8);
    float hw = at<float>(spr, 0x28);
    float hh = at<float>(spr, 0x2c);
    float u0, v0;
    if (flags & 0x10) {
        u0 = hw + at<float>(n, 0x30);
        hw = -hw;
    } else {
        u0 = at<float>(n, 0x30);
    }
    if (flags & 0x20) {
        v0 = hh + at<float>(n, 0x34);
        hh = -hh;
    } else {
        v0 = at<float>(n, 0x34);
    }
    uint8_t* dev = at<uint8_t*>(view, 0x50);
    uint8_t* cam = at<uint8_t*>(at<uint8_t*>(view, 0x54), 8);
    float f4 = at<float>(dev, 0x18) * at<float>(cam, 0xa4) * at<float>(cam, 0x10);
    f4 = f4 + f4;
    float f5 = at<float>(dev, 0x1c) * at<float>(cam, 0xa8) * at<float>(cam, 0x10);
    float z = at<float>(n, 0x1c);
    f5 = f5 + f5;
    float f6 = -(at<float>(n, 0x40) * at<float>(n, 0x2c) * f4);
    float f7 = -(at<float>(n, 0x44) * at<float>(n, 0x2c) * f5);
    float px, py;
    if (flags & 0x4000) {
        float in[2] = {at<float>(n, 0x14), at<float>(n, 0x18)};
        float out[2];
        view_point_from_root_535a60(view, in, out);
        px = out[0] * f4;
        py = out[1] * f5;
    } else {
        px = f4 * at<float>(n, 0x14);
        py = f5 * at<float>(n, 0x18);
    }
    for (uint32_t i = 0; i < 4; ++i) {
        vs[i].color = (flags & 0x200) ? at<uint32_t>(n, 0x48 + i * 4) : 0xffffffffu;
        vs[i].u = u0;
        vs[i].v = v0;
        vs[i].x = px + f6;
        vs[i].y = -(py + f7);
        vs[i].z = z;
        if (i == 2) {
            hw = -hw;
            hh = -hh;
        }
        if (i & 1) {
            f6 = -f6;
            u0 = u0 + hw;
        } else {
            f7 = -f7;
            v0 = v0 + hh;
        }
    }
    return quad_submit(view, n, vs);
}
RE_HOOK(0x5394c0, quad_draw_scaled_5394c0, "81 ec a4 00 00 00 53 55 56");

// Neue Ansicht im Elternobjekt a (Tabelle [[a+0x74]+8]): Referenzblock 0xbc Byte (Heap 0x869f18), Knoten über 0x535ce0,
// Blockfelder (u.a. 1/p12 nach +0x14, tan(p17*k) nach +0xa4, tan(p18*k) nach +0xa8, 1/(p13-p12) nach +0x18, bei p13 <=
// p12 Fehlermeldung und 1.0), zwei Einheitsmatrizen (+0x1c, +0x5c) und fünf sortierte Einträge (100, 200, 300, 400,
// 600).
// FUNCTION: STTA 0x535680
void* __cdecl view_create_535680(uint8_t* a, int p2, int p3, uint8_t* p4, int p5, const int* p6, const int* p7, int p8,
                                 int p9, int p10, int* p11, float p12, float p13, int p14, int p15, int p16, float p17,
                                 float p18, int p19) {
    uint8_t* tab = at<uint8_t*>(at<uint8_t*>(a, 0x74), 8);
    if (!tab) return nullptr;
    void* blk = heap_alloc(g_heap_869f18_w6, 0xbc);
    void* ref = ref_block_new_537910(blk, 0xbc);
    if (!ref) return nullptr;
    uint8_t* node =
        static_cast<uint8_t*>(view_node_create_535ce0(p5, 0, p6, p7, p10, p11, a, p4, p14, static_cast<int*>(ref)));
    if (!node) {
        heap_free(ref);
        return nullptr;
    }
    uint8_t* d = at<uint8_t*>(ref, 8);
    float k = g_float_one / p12;
    at<float>(d, 0xc) = p13;
    at<int>(d, 8) = p16;
    at<int>(d, 0) = p2;
    at<float>(d, 0x9c) = p17;
    at<float>(d, 0x10) = p12;
    at<int>(d, 4) = p15;
    at<int>(d, 0xb0) = p8;
    at<int>(d, 0xb4) = p9;
    at<float>(d, 0xa0) = p18;
    at<int>(d, 0xac) = p3;
    at<int>(d, 0xb8) = p19;
    at<float>(d, 0x14) = k;
    at<float>(d, 0xa4) = fpu_tan(p17 * x7_const_55c308);
    at<float>(d, 0xa8) = fpu_tan(p18 * x7_const_55c308);
    if (p13 > p12) {
        at<float>(d, 0x18) = g_float_one / (p13 - p12);
    } else {
        bt_fatal(&re::global<const char>(0x5acf78));
        at<uint32_t>(d, 0x18) = 0x3f800000;
    }
    matrix4_identity_53c600(d + 0x1c);
    matrix4_identity_53c600(d + 0x5c);
    sorted_entry_add_38_535c60(node, 0x534d40, 100, 0);
    sorted_entry_add_38_535c60(node, 0x534d80, 200, 0);
    sorted_entry_add_38_535c60(node, at<int>(tab, 0x58), 300, 0);
    sorted_entry_add_38_535c60(node, at<int>(tab, 0x50), 400, 0);
    sorted_entry_add_38_535c60(node, at<int>(tab, 0x54), 600, 0);
    return node;
}
RE_HOOK(0x535680, view_create_535680, "53 55 56 57 8b 7c 24 14 33 ed");

// Prüft 3 Zeilen zu je 3 Floats (Abstand 4 Floats) auf Betrag bis 1.0001, paarweise Skalarprodukte in [-0.0001, 0.0001]
// und die drei Dreifachprodukte (Kreuzprodukt mal dritte Zeile) auf [0.9999, 1.0001] bzw. [-1.0001, -0.9999]. NaN fällt
// durch.
// FUNCTION: STTA 0x53d470
int __cdecl basis_orthonormal_check_53d470(const float* m) {
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            float v = m[i * 4 + j];
            if (v > g_dat_55ca08) return 0;
            if (!(v >= g_dat_55ca04)) return 0;
        }
    }
    const float* r1 = m + 4;
    const float* r2 = m + 8;
    auto dot_ok = [](float d) {
        if (d > g_float_55c474) return false;
        return d >= g_dat_55ca00;
    };
    auto triple_ok = [](float d) {
        if (!(d > g_volume_min)) {
            if (d > g_dat_55c9f8) return false;
            return d >= g_dat_55ca04;
        }
        if (d > g_dat_55ca08) return false;
        return d >= g_dat_55c9fc;
    };
    if (!dot_ok(vec3_dot_53d450(m, r1))) return 0;
    if (!dot_ok(vec3_dot_53d450(r1, r2))) return 0;
    if (!dot_ok(vec3_dot_53d450(r2, m))) return 0;
    float t[3];
    vec3_cross_53ca10(m, r1, t);
    if (!triple_ok(vec3_dot_53d450(t, r2))) return 0;
    vec3_cross_53ca10(r1, r2, t);
    if (!triple_ok(vec3_dot_53d450(t, m))) return 0;
    vec3_cross_53ca10(r2, m, t);
    if (!triple_ok(vec3_dot_53d450(t, r1))) return 0;
    return 1;
}
RE_HOOK(0x53d470, basis_orthonormal_check_53d470, "83 ec 10 53 8b 5c 24 18");

// Partikel/Sprite e in der Ansicht v als Quad q (4 Ecken, Abstand 0x1c ab q+8) projizieren: nur wenn e vor der Ansicht
// liegt (Skalarprodukt v+0x3c..0x44 mit e+0x1c..0x24 > 0) und die Tiefe zwischen v+0x10 und v+0xc; optional Rückruf
// [e+0x90] (Position, Richtung, Abstand; Rückgabe ungleich 0 verwirft). Größe 1/z * e+0x8c, Farbe aus e+0xa0..0xa8 mal
// d*d*0.35. 1 bei Erfolg.
// FUNCTION: STTA 0x53ee70
int __cdecl sprite_project_quad_53ee70(uint8_t* e, uint8_t* v, int, uint8_t* q) {
    float d = at<float>(v, 0x44) * at<float>(e, 0x24);
    d = d + at<float>(v, 0x40) * at<float>(e, 0x20);
    d = d + at<float>(e, 0x1c) * at<float>(v, 0x3c);
    if (!(d > g_volume_min)) return 0;
    float pos[3] = {at<float>(e, 0x28), at<float>(e, 0x2c), at<float>(e, 0x30)};
    float f2 = d * d * g_dat_55c408;
    float out[3];
    vec3_transform(reinterpret_cast<const float*>(v + 0x5c), pos, out);
    float zz = -out[2];
    if (!(zz > at<float>(v, 0x10))) return 0;
    if (zz >= at<float>(v, 0xc)) return 0;
    if (auto cb = at<int(__cdecl*)(float*, float*, float)>(e, 0x90)) {
        float diff[3] = {at<float>(v, 0x4c) - pos[0], at<float>(v, 0x50) - pos[1], at<float>(v, 0x54) - pos[2]};
        float normal[3];
        float len = vec3_normalize_to_53cac0(diff, normal);
        if (cb(pos, normal, len)) return 0;
    }
    float k = g_float_one / zz;
    float xk = out[0] * k;
    float yk = out[1] * k;
    float zk = -at<float>(v, 0x10);
    float f3 = k * at<float>(e, 0x8c);
    float f4 = -f3;
    at<float>(q, 0x8) = xk;
    at<float>(q, 0xc) = yk;
    at<float>(q, 0x10) = zk;
    at<float>(q, 0x24) = xk;
    at<float>(q, 0x28) = yk;
    at<float>(q, 0x2c) = zk;
    at<float>(q, 0x40) = xk;
    at<float>(q, 0x44) = yk;
    at<float>(q, 0x48) = zk;
    at<float>(q, 0x5c) = xk;
    at<float>(q, 0x60) = yk;
    at<float>(q, 0x64) = zk;
    at<float>(q, 0x8) = xk - f3;
    at<float>(q, 0xc) = yk - f4;
    at<float>(q, 0x40) = f3 + xk;
    at<float>(q, 0x44) = f4 + yk;
    at<float>(q, 0x5c) = xk - f3;
    at<float>(q, 0x60) = f4 + yk;
    at<float>(q, 0x24) = f3 + xk;
    at<float>(q, 0x28) = yk - f4;
    float c3[4] = {f2 * at<float>(e, 0xa0), f2 * at<float>(e, 0xa4), f2 * at<float>(e, 0xa8), 255.0f};
    uint32_t col;
    pack_floats_to_rgba_53c640(c3, &col);
    at<uint32_t>(q, 0x4) = col;
    at<uint32_t>(q, 0x20) = col;
    at<uint32_t>(q, 0x3c) = col;
    at<uint32_t>(q, 0x58) = col;
    return 1;
}
RE_HOOK(0x53ee70, sprite_project_quad_53ee70, "83 ec 50 53 56 8b 74 24 60");

// ---- Welle 13, Paket 9 (54 bis 764 Byte)
namespace {
auto* const matrix_euler_54d260 = re::orig<float* __cdecl(float*, const float*, unsigned)>(0x54d260);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
int& g_dat_869d28 = re::global<int>(0x869d28);
float& g_time_scale = re::global<float>(0x869d50);
void*& g_event_heap = re::global<void*>(0x869d30);
void*& g_869d64 = re::global<void*>(0x869d64);
void*& g_dat_869d48 = re::global<void*>(0x869d48);
void*& g_dat_869d2c = re::global<void*>(0x869d2c);
void*& g_dat_869d44 = re::global<void*>(0x869d44);
void*& g_dat_869d60 = re::global<void*>(0x869d60);
void*& g_dat_869d4c = re::global<void*>(0x869d4c);
void*& g_dat_869d40 = re::global<void*>(0x869d40);
void*& g_dat_869d38 = re::global<void*>(0x869d38);
uint8_t& g_dat_869d80 = re::global<uint8_t>(0x869d80);
const char& s_SPW_ObjsMem_005ac638 = re::global<const char>(0x5ac638);
const char& s_SPW_SpritesMem_005ac628 = re::global<const char>(0x5ac628);
const char& s_SPW_FObjsMem_005ac618 = re::global<const char>(0x5ac618);
const char& s_SPW_BrkPtsMem_005ac608 = re::global<const char>(0x5ac608);
const char& s_SPW_FractMem_005ac5f8 = re::global<const char>(0x5ac5f8);
const char& s_SPW_DObjectMem_005ac5e8 = re::global<const char>(0x5ac5e8);
const char& s_Camera_0058a344 = re::global<const char>(0x58a344);
const char& s_DLight_005ac5e0 = re::global<const char>(0x5ac5e0);
const char& s_sprites_effects_generalGlow_ppm_005ad0e0 = re::global<const char>(0x5ad0e0);

// Legt einen Pool (Name name, Nutzgröße 0x68 + extra) im Spiel-Speicher 0x869f44 an.
void* spw_pool_create(const char* name, int extra) {
    void* mem = heap_alloc(g_dat_869f44, return16_double_plus_48_532860() + extra);
    return heap_init(mem, reinterpret_cast<void*>(return16_double_plus_48_532860() + extra), name);
}

// Eintrag in der SPW-Typtabelle (0x60 Byte, Basis g_spw_types + 0x105c0 und 0x10620): Selbstverweis, Kennung, Name,
// Rest 0.
void* spw_type_entry_init(uint8_t* e, int id, const char* name, int field38) {
    at<int>(e, 4) = id;
    at<uint8_t*>(e, 0) = e;
    void* r = strcpy_5453b0(e + 8, name);
    at<int>(e, 0x1c) = 0;
    at<int>(e, 0x20) = 0;
    at<int>(e, 0x28) = 0;
    at<int>(e, 0x34) = 0;
    at<int>(e, 0x3c) = 0;
    at<int>(e, 0x44) = 0;
    at<int>(e, 0x48) = 0;
    at<int>(e, 0x4c) = 0;
    at<int>(e, 0x50) = 0;
    at<int>(e, 0x54) = 0;
    at<int>(e, 0x38) = field38;
    return r;
}
}  // namespace

// Legt die sieben Speicherpools (SPW_ObjsMem, SpritesMem, FObjsMem, BrkPtsMem, FractMem, DObjectMem) und die Listen,
// Tabellen für Animationen, Typen und Datensätze an und trägt die Typen "Camera" und "DLight" ein. Rückgabe wie im
// Original das Ergebnis des letzten strcpy.
// FUNCTION: STTA 0x532870
void* __cdecl heap_pools_init() {
    g_dat_869d28 = 0;
    g_time_scale = 1.0f;
    g_main_heap = spw_pool_create(&s_SPW_ObjsMem_005ac638, 0xf7f490);
    g_heap_869d34_w6 = spw_pool_create(&s_SPW_SpritesMem_005ac628, 0x7a120);
    g_heap_869f10_w7 = spw_pool_create(&s_SPW_FObjsMem_005ac618, 0x1e8480);
    g_event_heap = spw_pool_create(&s_SPW_BrkPtsMem_005ac608, 0x7a120);
    g_869d64 = spw_pool_create(&s_SPW_FractMem_005ac5f8, 0x30d40);
    g_dat_869d48 = spw_pool_create(&s_SPW_DObjectMem_005ac5e8, 0xa7d8c0);
    g_anim_table = static_cast<uint8_t*>(heap_alloc(g_main_heap, 0x1ec30));
    g_spw_types = static_cast<uint8_t*>(heap_alloc_zero(g_main_heap, 0x10680));
    g_records_869d5c = heap_alloc_zero(g_heap_869f10_w7, 56000);
    g_objects = list_create();
    g_dat_869d2c = list_create();
    g_dat_869d44 = list_create();
    g_dat_869d60 = list_create();
    g_list_869d20 = list_create();
    g_dat_869d4c = list_create();
    g_dat_869d40 = list_create();
    g_dat_869d38 = heap_alloc_zero(g_main_heap, 12000);
    fill_bytes_backward_5455a0(&g_dat_869d80, 0, 100);
    // Bit 0 (belegt) in den Einträgen der Animationstabelle (0xb4 Byte, Feld +0xa4) und der Typtabelle (0x60 Byte, Feld
    // +0x38) löschen.
    for (uint32_t a = 0, c = 0; a < 0x1ec30; a += 0xb4, c += 0x60) {
        at<uint32_t>(g_anim_table, a + 0xa4) &= ~1u;
        at<uint32_t>(g_spw_types, c + 0x38) &= ~1u;
    }
    // Dasselbe für die Datensätze (0x70 Byte, Feld +0x3c).
    for (uint32_t a = 0; a < 0xdac0; a += 0x70) at<uint32_t>(g_records_869d5c, a + 0x3c) &= ~1u;
    spw_type_entry_init(g_spw_types + 0x10620, 0x2bb, &s_Camera_0058a344, 0x647);
    return spw_type_entry_init(g_spw_types + 0x105c0, 0x2ba, &s_DLight_005ac5e0, 0x3c7);
}

RE_HOOK(0x532870, heap_pools_init, "53 56 57 33 ff 68 38 c6 5a 00");

// Gibt die Listen des Objekts frei und baut sie neu auf, wenn das Objekt den Knoten +0xe0 hat (Flags in +0xc: 0x20 und
// 0x10 schalten die beiden Schritte ab). Rückgabe nicht belegt (das Original lässt EAX unbestimmt zurück).
// FUNCTION: STTA 0x53e9d0
void __cdecl tess_object_rebuild_53e9d0(uint8_t* p) {
    uint8_t* dev = at<uint8_t*>(p, 0x98);
    tess_lists_release_53e4c0(dev, p);
    uint8_t* e0 = at<uint8_t*>(dev, 0xe0);
    if (!e0) return;
    if (!(at<uint8_t>(p, 0xc) & 0x20)) tess_bounds_link_53e830(dev, e0, p);
    if (!(at<uint8_t>(p, 0xc) & 0x10)) tess_sphere_walk_53e7e0(dev, p);
}

RE_HOOK(0x53e9d0, tess_object_rebuild_53e9d0, "56 8b 74 24 08 57");

// Nachrichtenempfänger: nur Typ 2 wird bearbeitet. Hat das Objekt Empfänger (Liste +0x18), geht die Nachricht an sie;
// danach wird es freigegeben (0x537bc0) und der Elter (+0x14) bekommt Typ 5 mit dem Objekt. Rückgabe immer 0.
// FUNCTION: STTA 0x538140
int __cdecl message_on_2_release_notify_538140(uint8_t* p, int, int type, int a, int b) {
    if (type == 2) {
        if (!list_is_empty(p + 0x18)) message_send_to_list_537e70(p, nullptr, 2, a, b);
        void* parent = at<void*>(p, 0x14);
        ref_release_2c_537bc0(p);
        if (parent) message_deliver(parent, nullptr, 5, reinterpret_cast<int>(p), a);
    }
    return 0;
}

RE_HOOK(0x538140, message_on_2_release_notify_538140, "53 56 57 8b 7c 24 18");

// Legt für die zehn Zeiger ab +0x10 des Objekts (+0x2c)->+8 je einen Listeneintrag über 0x538f00 an (Farbe weiß, Flags
// 0x108680) und trägt ihn ab +0x4694 im Abstand 0x24 ein; setzt Bit 0x4000 in +0x3c. Vor jedem Eintrag wird ein
// Zufallswert gezogen (0x54e0bf, Ergebnis unbenutzt, verschiebt aber den Zufallszustand). Rückgabe: letzter Eintrag.
// FUNCTION: STTA 0x530460
void* __cdecl object_init_10_list_entries_530460(uint8_t* p) {
    uint8_t* o = at<uint8_t*>(at<uint8_t*>(p, 0x2c), 8);
    int pos[7] = {};
    at<uint32_t>(o, 0x3c) |= 0x4000;
    uint8_t* src = o + 0x10;
    uint8_t* dst = o + 0x4694;
    void* r = nullptr;
    for (int i = 0; i < 10; ++i) {
        crt_rand_54e0bf();
        r = list_d0_add_entry_538f00(global_5b7f14_get(), at<uint8_t*>(src, 0), pos, 0x3f800000, 0x3f800000, 0x3f800000,
                                     nullptr, 0x108680);
        at<void*>(dst, 0) = r;
        src += 4;
        dst += 0x24;
    }
    return r;
}

RE_HOOK(0x530460, object_init_10_list_entries_530460, "83 ec 1c 8b 44 24 20");

// 4x4-Matrix m (16 Werte) in lokale Kopie, Winkel über 0x54d260 (Flags 0) berechnen, die ersten drei nach out. Rückgabe
// out.
// FUNCTION: STTA 0x53d3b0
float* __cdecl matrix4_euler_xyz_53d3b0(const float* m, float* out) {
    float local[16];
    float angles[4];
    std::memcpy(local, m, sizeof(local));
    const float* r = matrix_euler_54d260(angles, local, 0);
    std::memcpy(out, r, 3 * sizeof(float));
    return out;
}

RE_HOOK(0x53d3b0, matrix4_euler_xyz_53d3b0, "83 ec 60 53 56 8b 74 24 6c");

// Zeichnet für jeden Knoten mit Bit 2 in +0x14 der Liste (*Objekt)+0xf0 ein Glühsprite (Textur "generalGlow", über die
// Gerätefunktion +0x7c geladen): Ecken über 0x53ee70 berechnen, dann Gerätefunktion +0xf0 mit Viereck, Textur, 0, -4.
// Zuerst fragt die Gerätefunktion +0x78 (96 Byte Puffer) ab, ob gezeichnet werden darf (Ergebnis 1). Rückgabe: deren
// Ergebnis, wenn es nicht 1 ist, sonst 0.
// FUNCTION: STTA 0x53f0d0
int __cdecl glow_sprites_draw_53f0d0(uint8_t* p) {
    TlVert quad[4] = {};
    quad[1].v = 1.0f;
    quad[2].u = 1.0f;
    quad[2].v = 1.0f;
    quad[3].u = 1.0f;
    uint8_t* dev = at<uint8_t*>(p, 0x50);
    uint8_t* inner = at<uint8_t*>(at<uint8_t*>(p, 0x54), 8);
    uint8_t* obj = at<uint8_t*>(inner, 0);
    uint8_t* tab = at<uint8_t*>(at<uint8_t*>(dev, 0x74), 8);
    uint8_t buf[0x60];
    const int r = at<int(__cdecl*)(void*)>(tab, 0x78)(buf);
    if (r != 1) return r;
    int tex;
    at<void(__cdecl*)(void*, const char*, int*, int)>(tab, 0x7c)(dev, &s_sprites_effects_generalGlow_ppm_005ad0e0, &tex,
                                                                 1);
    void* list = obj + 0xf0;
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        if (!(at<uint8_t>(n, 0x14) & 2)) continue;
        if (sprite_project_quad_53ee70(static_cast<uint8_t*>(n), inner, reinterpret_cast<int>(buf),
                                       reinterpret_cast<uint8_t*>(quad))) {
            at<int(__cdecl*)(void*, void*, int, int, int, int, int)>(tab, 0xf0)(dev, quad, 4, 1, tex, 0, -4);
        }
    }
    return 0;
}

RE_HOOK(0x53f0d0, glow_sprites_draw_53f0d0, "81 ec d8 00 00 00");

// Rechteck-Sprite zeichnen, an den Rahmen (4 Gleitkommawerte, Argument 7) beschnitten: Position aus Ansicht (+0x10 plus
// +0x20, +0x14 plus +0x24) plus x/y, Ecken und Texturkoordinaten des sichtbaren Teils in 4 Eckpunkte (0x1c Byte) auf
// dem Stapel, Zeichenfunktion +0xec der Gerätetabelle. 1:1 aus dem Maschinencode (x87, Reihenfolge der Rundungen).
// Größe aus Sprite +0x14/+0x18. Zweck aus dem Rechenmuster geschlossen, nicht belegt.
// FUNCTION: STTA 0x53bc60
__declspec(naked) int __cdecl sprite_quad_clipped_53bc60(void* /*view*/, void* /*sprite*/, float /*x*/, float /*y*/,
                                                         int /*color_a*/, int /*color_b*/, const float* /*clip*/) {
    __asm {
        sub esp, 0x8c
        push edi
        mov edi, dword ptr [esp + 0x94]
        mov ecx, dword ptr [esp + 0x98]
        fld dword ptr [edi + 0x20]
        fadd dword ptr [edi + 0x10]
        mov edx, dword ptr [ecx + 0x24]
        mov eax, dword ptr [ecx + 0x20]
        mov dword ptr [esp + 0x1c], edx
        mov edx, dword ptr [esp + 0xac]
        fadd dword ptr [esp + 0x9c]
        mov dword ptr [esp + 0x10], eax
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [edi + 0x24]
        fadd dword ptr [edi + 0x14]
        fadd dword ptr [esp + 0xa0]
        fstp dword ptr [esp + 0xa0]
        fld dword ptr [ecx + 0x28]
        fadd dword ptr [ecx + 0x20]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [ecx + 0x24]
        fadd dword ptr [ecx + 0x2c]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x9c]
        fcomp dword ptr [edx + 0x8]
        fnstsw ax
        test ah, 0x41
        jz L_53beca
        fild dword ptr [ecx + 0x14]
        fst dword ptr [esp + 0xc]
        fadd dword ptr [esp + 0x9c]
        fst dword ptr [esp + 0x4]
        fcomp dword ptr [edx]
        fnstsw ax
        test ah, 0x1
        jnz L_53beca
        fld dword ptr [esp + 0xa0]
        fcomp dword ptr [edx + 0xc]
        fnstsw ax
        test ah, 0x41
        jz L_53beca
        fild dword ptr [ecx + 0x18]
        fst dword ptr [esp + 0x8]
        fadd dword ptr [esp + 0xa0]
        fcom dword ptr [edx + 0x4]
        fnstsw ax
        test ah, 0x1
        jnz L_53bec8
        fld dword ptr [esp + 0x9c]
        fcomp dword ptr [edx]
        fnstsw ax
        test ah, 0x1
        jz L_53bd57
        fld dword ptr [edx]
        fsub dword ptr [esp + 0x9c]
        mov eax, dword ptr [edx]
        fmul dword ptr [ecx + 0x28]
        fdiv dword ptr [esp + 0xc]
        fadd dword ptr [esp + 0x10]
        fst dword ptr [esp + 0x34]
        jmp L_53bd66
    L_53bd57:
        fld dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x9c]
        fst dword ptr [esp + 0x34]
    L_53bd66:
        fld dword ptr [esp + 0xa0]
        fcomp dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x28], eax
        fnstsw ax
        test ah, 0x1
        jz L_53bd99
        fld dword ptr [edx + 0x4]
        fsub dword ptr [esp + 0xa0]
        mov eax, dword ptr [edx + 0x4]
        fmul dword ptr [ecx + 0x2c]
        fdiv dword ptr [esp + 0x8]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x38]
        jmp L_53bda8
    L_53bd99:
        mov eax, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x38], eax
        mov eax, dword ptr [esp + 0xa0]
    L_53bda8:
        fstp dword ptr [esp + 0x50]
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [esp + 0xa4]
        fcom dword ptr [edx + 0xc]
        mov dword ptr [esp + 0x30], eax
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x44], eax
        push esi
        mov esi, dword ptr [esp + 0xac]
        fnstsw ax
        mov dword ptr [esp + 0x28], esi
        test ah, 0x41
        jnz L_53bdf0
        fsub dword ptr [edx + 0xc]
        fmul dword ptr [ecx + 0x2c]
        fdiv dword ptr [esp + 0xc]
        fsubr dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x58]
        fld dword ptr [edx + 0xc]
        jmp L_53bdf8
    L_53bdf0:
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x58], eax
    L_53bdf8:
        fst dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x8]
        fcomp dword ptr [edx + 0x8]
        mov eax, dword ptr [esp + 0xa8]
        mov dword ptr [esp + 0x44], esi
        mov dword ptr [esp + 0x50], eax
        fnstsw ax
        test ah, 0x41
        jnz L_53be38
        fld dword ptr [esp + 0x8]
        fsub dword ptr [edx + 0x8]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x64], edx
        fmul dword ptr [ecx + 0x28]
        fdiv dword ptr [esp + 0x10]
        fsubr dword ptr [esp + 0x1c]
        fst dword ptr [esp + 0x70]
        jmp L_53be48
    L_53be38:
        fld dword ptr [esp + 0x1c]
        mov eax, dword ptr [esp + 0x8]
        fst dword ptr [esp + 0x70]
        mov dword ptr [esp + 0x64], eax
    L_53be48:
        mov eax, dword ptr [esp + 0xa8]
        mov edx, dword ptr [esp + 0x58]
        mov dword ptr [esp + 0x6c], eax
        mov eax, dword ptr [esp + 0x64]
        mov ecx, dword ptr [ecx + 0x30]
        mov dword ptr [esp + 0x74], edx
        mov edx, dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x80], eax
        mov eax, dword ptr [esp + 0xa8]
        mov dword ptr [esp + 0x90], edx
        mov edx, dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x88], eax
        mov eax, dword ptr [edi + 0x50]
        mov dword ptr [esp + 0x60], esi
        _emit 0xd9  // fxch
        _emit 0xc9
        fstp dword ptr [esp + 0x68]
        mov dword ptr [esp + 0x84], edx
        mov dword ptr [esp + 0x7c], esi
        fstp dword ptr [esp + 0x8c]
        mov edx, dword ptr [eax + 0x74]
        push ecx
        push 0x1
        lea ecx, [esp + 0x2c]
        mov edx, dword ptr [edx + 0x8]
        push 0x4
        push ecx
        push eax
        call dword ptr [edx + 0xec]
        add esp, 0x14
        pop esi
        pop edi
        add esp, 0x8c
        ret
    L_53bec8:
        _emit 0xdd  // fstp st0
        _emit 0xd8
    L_53beca:
        pop edi
        add esp, 0x8c
        ret
    }
}
RE_HOOK(0x53bc60, sprite_quad_clipped_53bc60, "81 ec 8c 00 00 00");

// Wie sprite_quad_clipped_53bc60, aber um die halbe Spritegröße (ganzzahlig durch 2) nach links oben verschoben. 1:1
// aus dem Maschinencode (x87).
// FUNCTION: STTA 0x53b3e0
__declspec(naked) int __cdecl sprite_quad_clipped_centered_53b3e0(void* /*view*/, void* /*sprite*/, float /*x*/,
                                                                  float /*y*/, int /*color_a*/, int /*color_b*/,
                                                                  const float* /*clip*/) {
    __asm {
        sub esp, 0x8c
        mov ecx, dword ptr [esp + 0x94]
        push esi
        mov esi, dword ptr [esp + 0x94]
        mov eax, dword ptr [ecx + 0x14]
        fld dword ptr [esi + 0x20]
        fadd dword ptr [esi + 0x10]
        mov dword ptr [esp + 0xc], eax
        cdq
        sub eax, edx
        sar eax, 0x1
        mov dword ptr [esp + 0x4], eax
        mov eax, dword ptr [ecx + 0x18]
        fisub dword ptr [esp + 0x4]
        mov dword ptr [esp + 0x8], eax
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0x24]
        sar eax, 0x1
        mov dword ptr [esp + 0x4], eax
        mov eax, dword ptr [ecx + 0x20]
        fadd dword ptr [esp + 0x9c]
        mov dword ptr [esp + 0x18], edx
        mov edx, dword ptr [esp + 0xac]
        mov dword ptr [esp + 0x14], eax
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esi + 0x24]
        fadd dword ptr [esi + 0x14]
        fisub dword ptr [esp + 0x4]
        fadd dword ptr [esp + 0xa0]
        fstp dword ptr [esp + 0xa0]
        fld dword ptr [ecx + 0x28]
        fadd dword ptr [ecx + 0x20]
        fstp dword ptr [esp + 0x4]
        fld dword ptr [ecx + 0x24]
        fadd dword ptr [ecx + 0x2c]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x9c]
        fcomp dword ptr [edx + 0x8]
        fnstsw ax
        test ah, 0x41
        jz L_53b674
        fild dword ptr [esp + 0xc]
        fst dword ptr [esp + 0xc]
        fadd dword ptr [esp + 0x9c]
        fst dword ptr [esp + 0x10]
        fcomp dword ptr [edx]
        fnstsw ax
        test ah, 0x1
        jnz L_53b674
        fld dword ptr [esp + 0xa0]
        fcomp dword ptr [edx + 0xc]
        fnstsw ax
        test ah, 0x41
        jz L_53b674
        fild dword ptr [esp + 0x8]
        fst dword ptr [esp + 0x8]
        fadd dword ptr [esp + 0xa0]
        fcom dword ptr [edx + 0x4]
        fnstsw ax
        test ah, 0x1
        jnz L_53b672
        fld dword ptr [esp + 0x9c]
        fcomp dword ptr [edx]
        fnstsw ax
        test ah, 0x1
        jz L_53b501
        fld dword ptr [edx]
        fsub dword ptr [esp + 0x9c]
        mov eax, dword ptr [edx]
        fmul dword ptr [ecx + 0x28]
        fdiv dword ptr [esp + 0xc]
        fadd dword ptr [esp + 0x14]
        fst dword ptr [esp + 0x34]
        jmp L_53b510
    L_53b501:
        fld dword ptr [esp + 0x14]
        mov eax, dword ptr [esp + 0x9c]
        fst dword ptr [esp + 0x34]
    L_53b510:
        fld dword ptr [esp + 0xa0]
        fcomp dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x28], eax
        fnstsw ax
        test ah, 0x1
        jz L_53b543
        fld dword ptr [edx + 0x4]
        fsub dword ptr [esp + 0xa0]
        mov eax, dword ptr [edx + 0x4]
        fmul dword ptr [ecx + 0x2c]
        fdiv dword ptr [esp + 0x8]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x38]
        jmp L_53b552
    L_53b543:
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x38], eax
        mov eax, dword ptr [esp + 0xa0]
    L_53b552:
        fstp dword ptr [esp + 0x50]
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [esp + 0xa4]
        fcom dword ptr [edx + 0xc]
        mov dword ptr [esp + 0x30], eax
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x44], eax
        push edi
        mov edi, dword ptr [esp + 0xac]
        fnstsw ax
        mov dword ptr [esp + 0x28], edi
        test ah, 0x41
        jnz L_53b59a
        fsub dword ptr [edx + 0xc]
        fmul dword ptr [ecx + 0x2c]
        fdiv dword ptr [esp + 0xc]
        fsubr dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x58]
        fld dword ptr [edx + 0xc]
        jmp L_53b5a2
    L_53b59a:
        mov eax, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x58], eax
    L_53b5a2:
        fst dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x14]
        fcomp dword ptr [edx + 0x8]
        mov eax, dword ptr [esp + 0xa8]
        mov dword ptr [esp + 0x44], edi
        mov dword ptr [esp + 0x50], eax
        fnstsw ax
        test ah, 0x41
        jnz L_53b5e2
        fld dword ptr [esp + 0x14]
        fsub dword ptr [edx + 0x8]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x64], edx
        fmul dword ptr [ecx + 0x28]
        fdiv dword ptr [esp + 0x10]
        fsubr dword ptr [esp + 0x8]
        fst dword ptr [esp + 0x70]
        jmp L_53b5f2
    L_53b5e2:
        fld dword ptr [esp + 0x8]
        mov eax, dword ptr [esp + 0x14]
        fst dword ptr [esp + 0x70]
        mov dword ptr [esp + 0x64], eax
    L_53b5f2:
        mov edx, dword ptr [esp + 0x58]
        mov eax, dword ptr [esp + 0xa8]
        mov esi, dword ptr [esi + 0x50]
        mov dword ptr [esp + 0x74], edx
        mov edx, dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x6c], eax
        mov eax, dword ptr [esp + 0x64]
        mov ecx, dword ptr [ecx + 0x30]
        _emit 0xd9  // fxch
        _emit 0xc9
        fstp dword ptr [esp + 0x68]
        mov dword ptr [esp + 0x90], edx
        mov edx, dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x8c]
        mov dword ptr [esp + 0x80], eax
        mov eax, dword ptr [esp + 0xa8]
        mov dword ptr [esp + 0x60], edi
        mov dword ptr [esp + 0x84], edx
        mov dword ptr [esp + 0x88], eax
        mov dword ptr [esp + 0x7c], edi
        mov edx, dword ptr [esi + 0x74]
        push ecx
        push 0x1
        push 0x4
        mov eax, dword ptr [edx + 0x8]
        lea edx, [esp + 0x30]
        push edx
        push esi
        call dword ptr [eax + 0xec]
        add esp, 0x14
        pop edi
        pop esi
        add esp, 0x8c
        ret
    L_53b672:
        _emit 0xdd  // fstp st0
        _emit 0xd8
    L_53b674:
        pop esi
        add esp, 0x8c
        ret
    }
}
RE_HOOK(0x53b3e0, sprite_quad_clipped_centered_53b3e0, "81 ec 8c 00 00 00");

// Wie sprite_quad_clipped_53bc60 mit Skalierung scale (Argument 8): Größe = Sprite +0x14/+0x18 mal scale, Versatz um
// die Hälfte (Konstante 0x55c308). 1:1 aus dem Maschinencode (x87).
// FUNCTION: STTA 0x53b680
__declspec(naked) int __cdecl sprite_quad_clipped_scaled_53b680(void* /*view*/, void* /*sprite*/, float /*x*/,
                                                                float /*y*/, int /*color_a*/, int /*color_b*/,
                                                                const float* /*clip*/, float /*scale*/) {
    __asm {
        sub esp, 0x8c
        mov ecx, dword ptr [esp + 0x94]
        push edi
        mov edi, dword ptr [esp + 0x94]
        fild dword ptr [ecx + 0x14]
        mov edx, dword ptr [ecx + 0x24]
        mov eax, dword ptr [ecx + 0x20]
        mov dword ptr [esp + 0x1c], edx
        mov edx, dword ptr [esp + 0xac]
        fmul dword ptr [esp + 0xb0]
        mov dword ptr [esp + 0x10], eax
        fstp dword ptr [esp + 0x4]
        fld dword ptr [edi + 0x20]
        fadd dword ptr [edi + 0x10]
        fld dword ptr [esp + 0x4]
        _emit 0xd8  // fmul float ptr [0x0055c308]
        _emit 0x0d
        _emit 0x08
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        _emit 0xde  // fsubp
        _emit 0xe9
        fadd dword ptr [esp + 0x9c]
        fstp dword ptr [esp + 0x9c]
        fild dword ptr [ecx + 0x18]
        fmul dword ptr [esp + 0xb0]
        fstp dword ptr [esp + 0x8]
        fld dword ptr [edi + 0x24]
        fadd dword ptr [edi + 0x14]
        fld dword ptr [esp + 0x8]
        _emit 0xd8  // fmul float ptr [0x0055c308]
        _emit 0x0d
        _emit 0x08
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        _emit 0xde  // fsubp
        _emit 0xe9
        fadd dword ptr [esp + 0xa0]
        fstp dword ptr [esp + 0xa0]
        fld dword ptr [ecx + 0x20]
        fadd dword ptr [ecx + 0x28]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [ecx + 0x24]
        fadd dword ptr [ecx + 0x2c]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x9c]
        fcomp dword ptr [edx + 0x8]
        fnstsw ax
        test ah, 0x41
        jz L_53b918
        fld dword ptr [esp + 0x4]
        fadd dword ptr [esp + 0x9c]
        fst dword ptr [esp + 0xc]
        fcomp dword ptr [edx]
        fnstsw ax
        test ah, 0x1
        jnz L_53b918
        fld dword ptr [esp + 0xa0]
        fcomp dword ptr [edx + 0xc]
        fnstsw ax
        test ah, 0x41
        jz L_53b918
        fld dword ptr [esp + 0x8]
        fadd dword ptr [esp + 0xa0]
        fcom dword ptr [edx + 0x4]
        fnstsw ax
        test ah, 0x1
        jnz L_53b916
        fld dword ptr [esp + 0x9c]
        fcomp dword ptr [edx]
        fnstsw ax
        test ah, 0x1
        jz L_53b7a5
        fld dword ptr [edx]
        fsub dword ptr [esp + 0x9c]
        mov eax, dword ptr [edx]
        fmul dword ptr [ecx + 0x28]
        fdiv dword ptr [esp + 0x4]
        fadd dword ptr [esp + 0x10]
        fst dword ptr [esp + 0x34]
        jmp L_53b7b4
    L_53b7a5:
        fld dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x9c]
        fst dword ptr [esp + 0x34]
    L_53b7b4:
        fld dword ptr [esp + 0xa0]
        fcomp dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x28], eax
        fnstsw ax
        test ah, 0x1
        jz L_53b7e7
        fld dword ptr [edx + 0x4]
        fsub dword ptr [esp + 0xa0]
        mov eax, dword ptr [edx + 0x4]
        fmul dword ptr [ecx + 0x2c]
        fdiv dword ptr [esp + 0x8]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x38]
        jmp L_53b7f6
    L_53b7e7:
        mov eax, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x38], eax
        mov eax, dword ptr [esp + 0xa0]
    L_53b7f6:
        fstp dword ptr [esp + 0x50]
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [esp + 0xa4]
        fcom dword ptr [edx + 0xc]
        mov dword ptr [esp + 0x30], eax
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x44], eax
        push esi
        mov esi, dword ptr [esp + 0xac]
        fnstsw ax
        mov dword ptr [esp + 0x28], esi
        test ah, 0x41
        jnz L_53b83e
        fsub dword ptr [edx + 0xc]
        fmul dword ptr [ecx + 0x2c]
        fdiv dword ptr [esp + 0xc]
        fsubr dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x58]
        fld dword ptr [edx + 0xc]
        jmp L_53b846
    L_53b83e:
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x58], eax
    L_53b846:
        fst dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x10]
        fcomp dword ptr [edx + 0x8]
        mov eax, dword ptr [esp + 0xa8]
        mov dword ptr [esp + 0x44], esi
        mov dword ptr [esp + 0x50], eax
        fnstsw ax
        test ah, 0x41
        jnz L_53b886
        fld dword ptr [esp + 0x10]
        fsub dword ptr [edx + 0x8]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x64], edx
        fmul dword ptr [ecx + 0x28]
        fdiv dword ptr [esp + 0x8]
        fsubr dword ptr [esp + 0x1c]
        fst dword ptr [esp + 0x70]
        jmp L_53b896
    L_53b886:
        fld dword ptr [esp + 0x1c]
        mov eax, dword ptr [esp + 0x10]
        fst dword ptr [esp + 0x70]
        mov dword ptr [esp + 0x64], eax
    L_53b896:
        mov eax, dword ptr [esp + 0xa8]
        mov edx, dword ptr [esp + 0x58]
        mov dword ptr [esp + 0x6c], eax
        mov eax, dword ptr [esp + 0x64]
        mov ecx, dword ptr [ecx + 0x30]
        mov dword ptr [esp + 0x74], edx
        mov edx, dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x80], eax
        mov eax, dword ptr [esp + 0xa8]
        mov dword ptr [esp + 0x90], edx
        mov edx, dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x88], eax
        mov eax, dword ptr [edi + 0x50]
        mov dword ptr [esp + 0x60], esi
        _emit 0xd9  // fxch
        _emit 0xc9
        fstp dword ptr [esp + 0x68]
        mov dword ptr [esp + 0x84], edx
        mov dword ptr [esp + 0x7c], esi
        fstp dword ptr [esp + 0x8c]
        mov edx, dword ptr [eax + 0x74]
        push ecx
        push 0x1
        lea ecx, [esp + 0x2c]
        mov edx, dword ptr [edx + 0x8]
        push 0x4
        push ecx
        push eax
        call dword ptr [edx + 0xec]
        add esp, 0x14
        pop esi
        pop edi
        add esp, 0x8c
        ret
    L_53b916:
        _emit 0xdd  // fstp st0
        _emit 0xd8
    L_53b918:
        pop edi
        add esp, 0x8c
        ret
    }
}
RE_HOOK(0x53b680, sprite_quad_clipped_scaled_53b680, "81 ec 8c 00 00 00");

// Wie sprite_quad_clipped_53bc60, aber der Rahmen (Argument 7) ist relativ zur Ansichtsposition angegeben. 1:1 aus dem
// Maschinencode (x87).
// FUNCTION: STTA 0x53b120
__declspec(naked) int __cdecl sprite_quad_clipped_in_rect_53b120(void* /*view*/, void* /*sprite*/, float /*x*/,
                                                                 float /*y*/, int /*color_a*/, int /*color_b*/,
                                                                 const float* /*rect*/) {
    __asm {
        sub esp, 0x9c
        mov edx, dword ptr [esp + 0xa0]
        mov eax, dword ptr [esp + 0xb8]
        mov ecx, dword ptr [esp + 0xa4]
        fld dword ptr [edx + 0x20]
        fadd dword ptr [edx + 0x10]
        fld dword ptr [edx + 0x24]
        fadd dword ptr [edx + 0x14]
        fstp dword ptr [esp]
        _emit 0xd9  // fld st0
        _emit 0xc0
        fadd dword ptr [esp + 0xa8]
        fstp dword ptr [esp + 0xa8]
        fld dword ptr [esp]
        fadd dword ptr [esp + 0xac]
        fstp dword ptr [esp + 0xac]
        _emit 0xd9  // fld st0
        _emit 0xc0
        fadd dword ptr [eax]
        fstp dword ptr [esp + 0x4]
        fadd dword ptr [eax + 0x8]
        fstp dword ptr [esp + 0xc]
        fld dword ptr [esp]
        fadd dword ptr [eax + 0x4]
        fstp dword ptr [esp + 0x8]
        fld dword ptr [esp]
        fadd dword ptr [eax + 0xc]
        mov eax, dword ptr [ecx + 0x20]
        mov dword ptr [esp + 0x24], eax
        mov eax, dword ptr [ecx + 0x24]
        mov dword ptr [esp + 0x1c], eax
        fstp dword ptr [esp + 0x10]
        fld dword ptr [ecx + 0x20]
        fadd dword ptr [ecx + 0x28]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [ecx + 0x24]
        fadd dword ptr [ecx + 0x2c]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0xa8]
        fcomp dword ptr [esp + 0xc]
        fnstsw ax
        test ah, 0x41
        jz L_53b3cd
        fild dword ptr [ecx + 0x14]
        fst dword ptr [esp + 0x18]
        fadd dword ptr [esp + 0xa8]
        fst dword ptr [esp]
        fcomp dword ptr [esp + 0x4]
        fnstsw ax
        test ah, 0x1
        jnz L_53b3cd
        fld dword ptr [esp + 0xac]
        fcomp dword ptr [esp + 0x10]
        fnstsw ax
        test ah, 0x41
        jz L_53b3cd
        fild dword ptr [ecx + 0x18]
        fst dword ptr [esp + 0x14]
        fadd dword ptr [esp + 0xac]
        fcom dword ptr [esp + 0x8]
        fnstsw ax
        test ah, 0x1
        jnz L_53b3cb
        fld dword ptr [esp + 0xa8]
        fcomp dword ptr [esp + 0x4]
        fnstsw ax
        test ah, 0x1
        jz L_53b250
        fld dword ptr [esp + 0x4]
        fsub dword ptr [esp + 0xa8]
        mov eax, dword ptr [esp + 0x4]
        fmul dword ptr [ecx + 0x28]
        fdiv dword ptr [esp + 0x18]
        fadd dword ptr [esp + 0x24]
        fst dword ptr [esp + 0x40]
        jmp L_53b25f
    L_53b250:
        fld dword ptr [esp + 0x24]
        mov eax, dword ptr [esp + 0xa8]
        fst dword ptr [esp + 0x40]
    L_53b25f:
        fld dword ptr [esp + 0xac]
        fcomp dword ptr [esp + 0x8]
        mov dword ptr [esp + 0x34], eax
        fnstsw ax
        test ah, 0x1
        jz L_53b295
        fld dword ptr [esp + 0x8]
        fsub dword ptr [esp + 0xac]
        mov eax, dword ptr [esp + 0x8]
        fmul dword ptr [ecx + 0x2c]
        fdiv dword ptr [esp + 0x14]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x44]
        jmp L_53b2a4
    L_53b295:
        mov eax, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x44], eax
        mov eax, dword ptr [esp + 0xac]
    L_53b2a4:
        fstp dword ptr [esp + 0x5c]
        mov dword ptr [esp + 0x38], eax
        mov eax, dword ptr [esp + 0xb0]
        fcom dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x3c], eax
        mov eax, dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x50], eax
        push esi
        mov esi, dword ptr [esp + 0xb8]
        fnstsw ax
        mov dword ptr [esp + 0x34], esi
        test ah, 0x41
        jnz L_53b2ef
        fsub dword ptr [esp + 0x14]
        fmul dword ptr [ecx + 0x2c]
        fdiv dword ptr [esp + 0x18]
        fsubr dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x14]
        jmp L_53b2f7
    L_53b2ef:
        mov eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x64], eax
    L_53b2f7:
        fst dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x4]
        fcomp dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0xb4]
        mov dword ptr [esp + 0x50], esi
        mov dword ptr [esp + 0x5c], eax
        fnstsw ax
        test ah, 0x41
        jnz L_53b336
        fld dword ptr [esp + 0x4]
        fsub dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x10]
        fmul dword ptr [ecx + 0x28]
        fdiv dword ptr [esp + 0x1c]
        fsubr dword ptr [esp + 0x24]
        fst dword ptr [esp + 0x7c]
        jmp L_53b342
    L_53b336:
        fld dword ptr [esp + 0x24]
        mov eax, dword ptr [esp + 0x4]
        fst dword ptr [esp + 0x7c]
    L_53b342:
        mov dword ptr [esp + 0x70], eax
        mov eax, dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x80], eax
        mov eax, dword ptr [esp + 0xb4]
        mov dword ptr [esp + 0x78], eax
        mov eax, dword ptr [esp + 0x48]
        mov dword ptr [esp + 0x9c], eax
        mov eax, dword ptr [esp + 0x70]
        mov dword ptr [esp + 0x8c], eax
        mov eax, dword ptr [esp + 0x3c]
        mov ecx, dword ptr [ecx + 0x30]
        mov dword ptr [esp + 0x90], eax
        mov eax, dword ptr [esp + 0xb4]
        mov dword ptr [esp + 0x6c], esi
        _emit 0xd9  // fxch
        _emit 0xc9
        fstp dword ptr [esp + 0x74]
        mov dword ptr [esp + 0x94], eax
        mov eax, dword ptr [edx + 0x50]
        fstp dword ptr [esp + 0x98]
        mov dword ptr [esp + 0x88], esi
        mov edx, dword ptr [eax + 0x74]
        push ecx
        push 0x1
        mov edx, dword ptr [edx + 0x8]
        lea ecx, [esp + 0x38]
        push 0x4
        push ecx
        push eax
        call dword ptr [edx + 0xec]
        add esp, 0x14
        pop esi
        add esp, 0x9c
        ret
    L_53b3cb:
        _emit 0xdd  // fstp st0
        _emit 0xd8
    L_53b3cd:
        add esp, 0x9c
        ret
    }
}
RE_HOOK(0x53b120, sprite_quad_clipped_in_rect_53b120, "81 ec 9c 00 00 00");

// Gedrehtes Viereck eines Knotens zeichnen: Ecken aus Größe (+0x14/+0x18), Drehwinkel (+0x20, fpu_cos/fpu_sin), Versatz
// (+0x30/+0x34), Spiegelung (Bits 0x10/0x20 in +0x10), Farben (+0x48, Bit 0x200), Zeichenfunktion +0xd4/+0xd8/+0xf0 je
// nach Bits 0x800000/0x100000. 1:1 aus dem Maschinencode (x87, Aufrufe über EAX).
// FUNCTION: STTA 0x539240
__declspec(naked) int __cdecl sprite_quad_rotated_draw_539240(void* /*node*/, void* /*view*/) {
    __asm {
        sub esp, 0xac
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0xc4]
        mov esi, dword ptr [esp + 0xc0]
        mov eax, dword ptr [edi + 0x54]
        mov ecx, dword ptr [edi + 0x50]
        mov ebx, dword ptr [esi + 0x10]
        mov eax, dword ptr [eax + 0x8]
        fld dword ptr [ecx + 0x18]
        fmul dword ptr [eax + 0xa4]
        test bl, 0x10
        fmul dword ptr [eax + 0x10]
        _emit 0xdc  // fadd st0,st0
        _emit 0xc0
        fstp dword ptr [esp + 0x18]
        fld dword ptr [ecx + 0x1c]
        fmul dword ptr [eax + 0xa8]
        fmul dword ptr [eax + 0x10]
        mov eax, dword ptr [esi + 0x8]
        mov ecx, dword ptr [eax + 0x28]
        mov edx, dword ptr [eax + 0x2c]
        _emit 0xdc  // fadd st0,st0
        _emit 0xc0
        mov dword ptr [esp + 0x14], ecx
        mov dword ptr [esp + 0x10], edx
        fstp dword ptr [esp + 0x1c]
        jz L_5392b5
        fld dword ptr [esp + 0x14]
        fadd dword ptr [esi + 0x30]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x14]
        fchs
        fstp dword ptr [esp + 0x14]
        jmp L_5392bc
    L_5392b5:
        mov eax, dword ptr [esi + 0x30]
        mov dword ptr [esp + 0x24], eax
    L_5392bc:
        test bl, 0x20
        jz L_5392d8
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x34]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x10]
        fchs
        fstp dword ptr [esp + 0x10]
        jmp L_5392df
    L_5392d8:
        mov ecx, dword ptr [esi + 0x34]
        mov dword ptr [esp + 0x28], ecx
    L_5392df:
        fld dword ptr [esi + 0x40]
        fmul dword ptr [esi + 0x2c]
        mov edx, dword ptr [esi + 0x20]
        push edx
        fmul dword ptr [esp + 0x1c]
        fchs
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esi + 0x44]
        fmul dword ptr [esi + 0x2c]
        fmul dword ptr [esp + 0x20]
        fchs
        fstp dword ptr [esp + 0x38]
        mov eax, 0x53c9d0
        call eax
        mov eax, dword ptr [esi + 0x20]
        fstp dword ptr [esp + 0x30]
        push eax
        mov eax, 0x53c9e0
        call eax
        mov ecx, dword ptr [esi + 0x1c]
        add esp, 0x8
        fstp dword ptr [esp + 0x20]
        test bh, 0x40
        mov dword ptr [esp + 0x38], ecx
        jz L_53935b
        mov edx, dword ptr [esi + 0x14]
        mov eax, dword ptr [esi + 0x18]
        mov dword ptr [esp + 0x3c], edx
        lea ecx, [esp + 0x44]
        lea edx, [esp + 0x3c]
        push ecx
        push edx
        push edi
        mov dword ptr [esp + 0x4c], eax
        mov eax, 0x535a60
        call eax
        fld dword ptr [esp + 0x50]
        fmul dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x54]
        fmul dword ptr [esp + 0x28]
        add esp, 0xc
        jmp L_539369
    L_53935b:
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esi + 0x14]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esi + 0x18]
    L_539369:
        fld dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x24]
        xor ecx, ecx
        and ebx, 0x200
        or edx, 0xffffffff
    L_539384:
        test ebx, ebx
        lea eax, [ecx*8 + 0x0]
        jz L_53939e
        mov ebp, dword ptr [esi + ecx*4 + 0x48]
        sub eax, ecx
        shl eax, 0x2
        mov dword ptr [esp + eax*1 + 0x50], ebp
        jmp L_5393a7
    L_53939e:
        sub eax, ecx
        shl eax, 0x2
        mov dword ptr [esp + eax*1 + 0x50], edx
    L_5393a7:
        fst dword ptr [esp + eax*1 + 0x60]
        _emit 0xd9  // fld st2
        _emit 0xc2
        cmp ecx, 0x2
        fstp dword ptr [esp + eax*1 + 0x64]
        fld dword ptr [esp + 0x20]
        _emit 0xd8  // fmul st4
        _emit 0xcc
        fld dword ptr [esp + 0x2c]
        _emit 0xd8  // fmul st3
        _emit 0xcb
        _emit 0xde  // faddp
        _emit 0xc1
        _emit 0xd8  // fadd st0,st6
        _emit 0xc6
        fstp dword ptr [esp + eax*1 + 0x54]
        fld dword ptr [esp + 0x2c]
        _emit 0xd8  // fmul st4
        _emit 0xcc
        fld dword ptr [esp + 0x20]
        _emit 0xd8  // fmul st3
        _emit 0xcb
        _emit 0xde  // fsubp
        _emit 0xe9
        _emit 0xd8  // fadd st0,st5
        _emit 0xc5
        fchs
        fstp dword ptr [esp + eax*1 + 0x58]
        fld dword ptr [esp + 0x38]
        fstp dword ptr [esp + eax*1 + 0x5c]
        jnz L_5393fc
        fld dword ptr [esp + 0x14]
        fchs
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x10]
        fchs
        fstp dword ptr [esp + 0x10]
    L_5393fc:
        test cl, 0x1
        jz L_53940d
        _emit 0xd9  // fxch
        _emit 0xc9
        fchs
        _emit 0xd9  // fxch
        _emit 0xc9
        fadd dword ptr [esp + 0x14]
        jmp L_53941b
    L_53940d:
        _emit 0xd9  // fxch st3
        _emit 0xcb
        fchs
        _emit 0xd9  // fxch st3
        _emit 0xcb
        _emit 0xd9  // fxch st2
        _emit 0xca
        fadd dword ptr [esp + 0x10]
        _emit 0xd9  // fxch st2
        _emit 0xca
    L_53941b:
        inc ecx
        cmp ecx, 0x4
        jc L_539384
        mov eax, dword ptr [esi + 0x10]
        _emit 0xdd  // fstp st0
        _emit 0xd8
        _emit 0xdd  // fstp st0
        _emit 0xd8
        _emit 0xdd  // fstp st0
        _emit 0xd8
        _emit 0xdd  // fstp st0
        _emit 0xd8
        _emit 0xdd  // fstp st0
        _emit 0xd8
        test eax, 0x800000
        _emit 0xdd  // fstp st0
        _emit 0xd8
        jz L_53946c
        mov eax, dword ptr [edi + 0x50]
        push edx
        mov edx, dword ptr [esi + 0x8]
        push 0x0
        mov ecx, dword ptr [eax + 0x74]
        mov edx, dword ptr [edx + 0x8]
        mov ecx, dword ptr [ecx + 0x8]
        push edx
        push 0x1
        lea edx, [esp + 0x5c]
        push 0x4
        push edx
        push eax
        call dword ptr [ecx + 0xd8]
        add esp, 0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xac
        ret
    L_53946c:
        push edx
        mov edx, dword ptr [esi + 0x8]
        test eax, 0x100000
        mov eax, dword ptr [edi + 0x50]
        mov edx, dword ptr [edx + 0x8]
        push 0x0
        push edx
        mov ecx, dword ptr [eax + 0x74]
        push 0x1
        lea edx, [esp + 0x5c]
        push 0x4
        mov ecx, dword ptr [ecx + 0x8]
        push edx
        push eax
        jz L_5394a4
        call dword ptr [ecx + 0xf0]
        add esp, 0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xac
        ret
    L_5394a4:
        call dword ptr [ecx + 0xd4]
        add esp, 0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xac
        ret
    }
}
RE_HOOK(0x539240, sprite_quad_rotated_draw_539240, "81 ec ac 00 00 00");

// ---- Paket w14_10 (Funktionen bis 300 Byte)

namespace {
using u32 = uint32_t;
auto* const heap_free_4aee60 = re::orig<int __cdecl(void*)>(0x4aee60);
auto* const crt_fopen = re::orig<void* __cdecl(const char*, const char*)>(0x54d674);
auto* const crt_fread = re::orig<size_t __cdecl(void*, size_t, size_t, void*)>(0x54dbd7);
auto* const crt_fclose = re::orig<int __cdecl(void*)>(0x54d5fe);
auto* const crt_vsnprintf = re::orig<int __cdecl(char*, size_t, const char*, va_list)>(0x54e45b);
auto* const crt_strstr_54d710 = re::orig<char* __cdecl(const char*, const char*)>(0x54d710);
auto* const get_main_window = re::orig<HWND __cdecl()>(0x533af0);
auto* const log_write = re::orig<void __cdecl(const char*)>(0x5321a0);
auto* const set_working_directory = re::orig<void __cdecl(const char*)>(0x533b60);
auto* const workdir_restore = re::orig<void __cdecl()>(0x533d00);
auto* const fn_54ed2b = re::orig<int __cdecl(void*)>(0x54ed2b);
auto* const fn_54f059 = re::orig<int __cdecl(char*, int, int)>(0x54f059);
auto* const fn_55bacd = re::orig<char* __cdecl(char*)>(0x55bacd);
auto* const fn_53f2e0 = re::orig<int __cdecl(void*)>(0x53f2e0);
auto* const sub_538550 = re::orig<int __cdecl(u32, u32, u32, u32, u32, u32, u32, u32)>(0x538550);
auto* const fn_538a30 = re::orig<int __cdecl(int, int*, int, int, u32, u32, u32, u32)>(0x538a30);
auto* const sub_534d80 = re::orig<int __cdecl(void*, void*, int)>(0x534d80);
auto* const free_list_and_two_blocks_543c20 = re::orig<void __cdecl(uint8_t*)>(0x543c20);
auto* const tree_free_54c7d0 = re::orig<void __cdecl(uint8_t**)>(0x54c7d0);
int& g_log_enabled = re::global<int>(0x5bc1bc);
void*& g_dat_5bc1cc = re::global<void*>(0x5bc1cc);
void*& g_dat_5bc1d0 = re::global<void*>(0x5bc1d0);
void*& g_dat_5bc1d4 = re::global<void*>(0x5bc1d4);

float bits_f(u32 v) {
    float f;
    memcpy(&f, &v, 4);
    return f;
}
u32 f_bits(float f) {
    u32 v;
    memcpy(&v, &f, 4);
    return v;
}

// x87-Rechnung wie im Original (FILD/FMUL/FADD/FSUBR, ein Rundungsschritt beim FSTP), unabhängig von der
// FPU-Genauigkeit.
float x87_add(float a, float b) {
    float r;
    __asm {
        fld a
        fadd b
        fstp r
    }
    return r;
}
float x87_sub(float a, float b) {
    float r;
    __asm {
        fld a
        fsub b
        fstp r
    }
    return r;
}
// v + acc
float x87_add_int(int v, float acc) {
    float r;
    __asm {
        fild dword ptr [v]
        fadd acc
        fstp r
    }
    return r;
}
// v + a + b
float x87_add_int2(int v, float a, float b) {
    float r;
    __asm {
        fild dword ptr [v]
        fadd a
        fadd b
        fstp r
    }
    return r;
}
// a - n
float x87_sub_int(float a, int n) {
    float r;
    __asm {
        fild dword ptr [n]
        fsubr a
        fstp r
    }
    return r;
}
// a - n * m
float x87_sub_int_mul(float a, int n, float m) {
    float r;
    __asm {
        fild dword ptr [n]
        fmul m
        fsubr a
        fstp r
    }
    return r;
}
// a - n * m1 * m2
float x87_sub_int_mul2(float a, int n, float m1, float m2) {
    float r;
    __asm {
        fild dword ptr [n]
        fmul m1
        fmul m2
        fsubr a
        fstp r
    }
    return r;
}
// w * scale * c + x
float x87_scaled_add(int w, float scale, float c, float x) {
    float r;
    __asm {
        fild dword ptr [w]
        fmul scale
        fmul c
        fadd x
        fstp r
    }
    return r;
}
// w * scale + x
float x87_scaled_add_noc(int w, float scale, float x) {
    float r;
    __asm {
        fild dword ptr [w]
        fmul scale
        fadd x
        fstp r
    }
    return r;
}
}  // namespace
uint8_t* __cdecl fn_53a030(const char* path, u32 owner, u32 with_text);  // nachgebaut weiter unten

// Importthunk: springt über den IAT-Eintrag 0x55c21c nach ReleaseCapture.
// FUNCTION: STTA 0x533b20
BOOL __stdcall release_capture_thunk_533b20() {
    return (*reinterpret_cast<BOOL(__stdcall**)()>(0x55c21c))();
}
RE_HOOK(0x533b20, release_capture_thunk_533b20, "ff 25 1c c2 55 00");

// FLD des Arguments nach ST0, danach Sprung nach 0x54e390 (x87-Eingabe, Ergebnis dort in ST0).
// FUNCTION: STTA 0x53c570
__declspec(naked) float __cdecl fld_arg_jump_54e390_53c570(float) {
    __asm {
        fld dword ptr [esp + 4]
        push 0x54e390
        ret
    }
}
RE_HOOK(0x53c570, fld_arg_jump_54e390_53c570, "d9 44 24 04 e9 17 1e 01 00");

// Wie 0x53c570, Ziel 0x54e1c0.
// FUNCTION: STTA 0x53c580
__declspec(naked) float __cdecl fld_arg_jump_54e1c0_53c580(float) {
    __asm {
        fld dword ptr [esp + 4]
        push 0x54e1c0
        ret
    }
}
RE_HOOK(0x53c580, fld_arg_jump_54e1c0_53c580, "d9 44 24 04 e9 37 1c 01 00");

// Gegenstück zu bt_malloc (0x531de0): gibt den Block über die CRT (0x54ed2b) frei.
// FUNCTION: STTA 0x531df0
int __cdecl bt_free_531df0(void* p) {
    return fn_54ed2b(p);
}
RE_HOOK(0x531df0, bt_free_531df0, "8b 44 24 04 50 e8 31 cf 01 00");

// Setzt die Pools g_dat_869f44 (heap_reset) und g_dat_869f6c (bt_free) zurück und löscht die Zeiger.
// FUNCTION: STTA 0x531da0
int __cdecl pools_release_531da0() {
    if (g_dat_869f44) {
        heap_reset(g_dat_869f44);
        g_dat_869f44 = nullptr;
    }
    int r = reinterpret_cast<int>(g_dat_869f6c);
    if (g_dat_869f6c) {
        r = bt_free_531df0(g_dat_869f6c);
        g_dat_869f6c = nullptr;
    }
    return r;
}
RE_HOOK(0x531da0, pools_release_531da0, "a1 44 9f 86 00 85 c0 74 13 50");

// Ruft 0x53a030 mit dritten Argument 0 auf.
// FUNCTION: STTA 0x53a010
uint8_t* __cdecl call_53a030_zero_53a010(const char* a, u32 b) {
    return fn_53a030(a, b, 0);
}
RE_HOOK(0x53a010, call_53a030_zero_53a010, "8b 44 24 08 8b 4c 24 04 6a 00 50 51");

// Liest eine Datei (Modus 0x560a74) mit Längenwort am Anfang: Block der Größe Länge-4 aus dem Hauptheap, mit dem Rest
// der Datei gefüllt. 0 bei Fehler. Das Längenwort selbst geht nicht in den Block.
// FUNCTION: STTA 0x534780
void* __cdecl file_load_sized_534780(const char* path) {
    void* buf = nullptr;
    void* f = crt_fopen(path, &re::global<const char>(0x560a74));
    if (f) {
        int size;
        if (crt_fread(&size, 4, 1, f) != 0) {
            buf = heap_alloc(g_main_heap, size - 4);
            if (buf) {
                if (crt_fread(buf, size - 4, 1, f) == 0) {
                    heap_free(buf);
                    buf = nullptr;
                }
            }
        }
        crt_fclose(f);
    }
    return buf;
}
RE_HOOK(0x534780, file_load_sized_534780, "8b 44 24 04 56 57 68 74 0a 56 00");

// Wie 0x534780, prüft die Lesungen aber auf genau 1 statt auf ungleich 0.
// FUNCTION: STTA 0x5346f0
void* __cdecl file_load_sized_strict_5346f0(const char* path) {
    void* buf = nullptr;
    void* f = crt_fopen(path, &re::global<const char>(0x560a74));
    if (f) {
        int size;
        if (crt_fread(&size, 4, 1, f) == 1) {
            buf = heap_alloc(g_main_heap, size - 4);
            if (buf) {
                if (crt_fread(buf, size - 4, 1, f) != 1) {
                    heap_free(buf);
                    buf = nullptr;
                }
            }
        }
        crt_fclose(f);
    }
    return buf;
}
RE_HOOK(0x5346f0, file_load_sized_strict_5346f0, "8b 44 24 04 56 57 68 74 0a 56 00");

// Mit Pfad: Datei laden (0x534780) und in g_dat_5bc1cc ablegen. Ohne Pfad: den Block über 0x4aee60 freigeben und den
// Zeiger löschen.
// FUNCTION: STTA 0x534020
int __cdecl loaded_block_5bc1cc_set_534020(const char* path) {
    if (path) {
        void* b = file_load_sized_534780(path);
        g_dat_5bc1cc = b;
        return reinterpret_cast<int>(b);
    }
    int r = reinterpret_cast<int>(g_dat_5bc1cc);
    if (r) {
        r = heap_free_4aee60(g_dat_5bc1cc);
        g_dat_5bc1cc = nullptr;
    }
    return r;
}
RE_HOOK(0x534020, loaded_block_5bc1cc_set_534020, "8b 44 24 04 85 c0 74 0f 50");

// Wie 0x534020 für g_dat_5bc1d0.
// FUNCTION: STTA 0x534060
int __cdecl loaded_block_5bc1d0_set_534060(const char* path) {
    if (path) {
        void* b = file_load_sized_534780(path);
        g_dat_5bc1d0 = b;
        return reinterpret_cast<int>(b);
    }
    int r = reinterpret_cast<int>(g_dat_5bc1d0);
    if (r) {
        r = heap_free_4aee60(g_dat_5bc1d0);
        g_dat_5bc1d0 = nullptr;
    }
    return r;
}
RE_HOOK(0x534060, loaded_block_5bc1d0_set_534060, "8b 44 24 04 85 c0 74 0f 50");

// Wie 0x534020 für g_dat_5bc1d4, geladen wird mit der strengeren Variante 0x5346f0.
// FUNCTION: STTA 0x5340a0
int __cdecl loaded_block_5bc1d4_set_5340a0(const char* path) {
    if (path) {
        void* b = file_load_sized_strict_5346f0(path);
        g_dat_5bc1d4 = b;
        return reinterpret_cast<int>(b);
    }
    int r = reinterpret_cast<int>(g_dat_5bc1d4);
    if (r) {
        r = heap_free_4aee60(g_dat_5bc1d4);
        g_dat_5bc1d4 = nullptr;
    }
    return r;
}
RE_HOOK(0x5340a0, loaded_block_5bc1d4_set_5340a0, "8b 44 24 04 85 c0 74 0f 50");

// Ruft 0x538a30 mit dem Rest (cur) so lange, bis es 0 liefert; gibt die Zahl der Aufrufe zurück. Ohne cur sofort 0.
// FUNCTION: STTA 0x538d30
int __cdecl repeat_538a30_until_done_538d30(int* font, int cur, int a3) {
    int n = 0;
    if (!cur) return 0;
    do {
        cur = fn_538a30(0, font, cur, a3, 0, 0, 0, 0);
        ++n;
    } while (cur);
    return n;
}
RE_HOOK(0x538d30, repeat_538a30_until_done_538d30, "8b 44 24 08 56 33 f6 85 c0");

// Zeichnet die Zeichenkette s mit ihrer Länge über 0x538550; die Argumente 4 bis 7 gehen unverändert durch.
// FUNCTION: STTA 0x5386a0
int __cdecl string_draw_5386a0(u32 a1, u32 a2, const char* s, u32 a4, u32 a5, u32 a6, u32 a7) {
    return sub_538550(a1, a2, reinterpret_cast<u32>(s), static_cast<u32>(strlen(s)), a4, a5, a6, a7);
}
RE_HOOK(0x5386a0, string_draw_5386a0, "8b 44 24 1c 8b 4c 24 18 8b 54 24 14");

// Zerstört alle Elemente der Liste p+0x20 mit 0x53f2e0; 1, wenn alle gelungen sind.
// FUNCTION: STTA 0x53ebe0
int __cdecl list20_destroy_all_53ebe0(uint8_t* p) {
    int r = 1;
    void* n = list_first(p + 0x20);
    while (n) {
        if (!fn_53f2e0(n)) r = 0;
        n = list_first(p + 0x20);
    }
    return r;
}
RE_HOOK(0x53ebe0, list20_destroy_all_53ebe0, "8b 44 24 04 56 57 bf 01 00 00 00");

// Wie list20_destroy_all_53ebe0 für die Liste p+0xa8 (Schleife bis list_is_empty).
// FUNCTION: STTA 0x53f4a0
int __cdecl lista8_destroy_all_53f4a0(uint8_t* p) {
    int r = 1;
    void* l = p + 0xa8;
    while (!list_is_empty(l)) {
        if (!fn_53f2e0(list_first(l))) r = 0;
    }
    return r;
}
RE_HOOK(0x53f4a0, lista8_destroy_all_53f4a0, "8b 44 24 04 56 57 bf 01 00 00 00");

// string_draw_5386a0 mit x (Argument 4) minus der Summe der Zeichenbreiten (0x5384b0).
// FUNCTION: STTA 0x538730
int __cdecl string_draw_minus_width_538730(u32 a1, int a2, const char* s, u32 x, u32 a5, u32 a6, u32 a7) {
    int sum = string_sum_table_1c_5384b0(a2, reinterpret_cast<const uint8_t*>(s));
    return string_draw_5386a0(a1, a2, s, f_bits(x87_sub_int(bits_f(x), sum)), a5, a6, a7);
}
RE_HOOK(0x538730, string_draw_minus_width_538730, "56 8b 74 24 10 57 8b 7c 24 10");

// Wie 0x538730, zieht aber die Breitensumme mal Konstante 0x55c308 ab.
// FUNCTION: STTA 0x5386e0
int __cdecl string_draw_minus_scaled_width_5386e0(u32 a1, int a2, const char* s, u32 x, u32 a5, u32 a6, u32 a7) {
    int sum = string_sum_table_1c_5384b0(a2, reinterpret_cast<const uint8_t*>(s));
    return string_draw_5386a0(a1, a2, s, f_bits(x87_sub_int_mul(bits_f(x), sum, x7_const_55c308)), a5, a6, a7);
}
RE_HOOK(0x5386e0, string_draw_minus_scaled_width_5386e0, "56 8b 74 24 10 57 8b 7c 24 10");

// Solange cur nicht 0 ist und die Summe der bisherigen Breiten (je *font) unter limit liegt: 0x538a30 aufrufen. NaN
// gilt als darunter. Gibt die Zahl der Aufrufe zurück.
// FUNCTION: STTA 0x538d70
int __cdecl text_lines_while_below_538d70(int* font, int cur, int a3, float limit) {
    int n = 0;
    float acc = 0.0f;
    if (cur) {
        for (;;) {
            if (acc >= limit) break;
            cur = fn_538a30(0, font, cur, a3, 0, 0, 0, 0);
            ++n;
            acc = x87_add_int(*font, acc);
            if (!cur) break;
        }
    }
    return n;
}
RE_HOOK(0x538d70, text_lines_while_below_538d70, "8b 4c 24 08 53 56 57 33 ff");

// Zeichnet count Einträge (je 16 Byte ab a3, Felder bei -4, 0, +8 als Argumente für 0x538550) untereinander:
// y wächst je Eintrag um Feld +4 plus a5. Gibt das Ergebnis des letzten Aufrufs zurück (0 ohne Einträge).
// FUNCTION: STTA 0x538950
int __cdecl text_lines_draw_538950(u32 a1, u32 a2, uint8_t* a3, int count, float a5, float y, u32 a7, u32 a8) {
    int r = 0;
    if (count > 0) {
        uint8_t* e = a3 + 4;
        do {
            r = sub_538550(a1, a2, at<u32>(e, -4), at<u32>(e, 0), f_bits(y), a7, a8, at<u32>(e, 8));
            y = x87_add_int2(at<int>(e, 4), a5, y);
            e += 0x10;
            --count;
        } while (count);
    }
    return r;
}
RE_HOOK(0x538950, text_lines_draw_538950, "57 8b 7c 24 14 85 ff 7e 4e");

// Wie 0x538d30 mit Abbruch nach count Aufrufen: y (Argument 6 von 0x538a30) wächst um *font plus Argument 6 (float).
// Gibt den Rest cur des letzten Aufrufs zurück (cur selbst, wenn nichts gezeichnet wurde).
// FUNCTION: STTA 0x538cd0
int __cdecl text_lines_draw_limited_538cd0(int* font, int cur, int a3, int /*a4*/, u32 a5, float y, int count) {
    float acc = 0.0f;
    int i = 0;
    if (cur) {
        while (i < count) {
            cur = fn_538a30(0, font, cur, a3, a5, f_bits(x87_add(acc, y)), 0, 0);
            acc = x87_add_int(*font, acc);
            ++i;
            if (!cur) break;
        }
    }
    return cur;
}
RE_HOOK(0x538cd0, text_lines_draw_limited_538cd0, "8b 44 24 08 53 55 56 57 33 ff");

// Zeichnet die len Zeichen s[i] aus der Tabelle font (je 0x34 Byte): Zeichen mit Feld +0x10 und +0x38 ungleich 0 gehen
// über 0x53b680 (Position x + Breite(+0x1c) mal scale mal Konstante 0x55c308), danach wächst x um Breite mal scale.
// Gibt len zurück.
// FUNCTION: STTA 0x538dd0
int __cdecl glyphs_draw_538dd0(void* view, uint8_t* font, const uint8_t* s, int len, float x, float y, int color_a,
                               float scale, int color_b, const float* clip) {
    for (int i = 0; i < len; ++i) {
        uint8_t* e = font + s[i] * 0x34;
        if (at<int>(e, 0x10) && at<int>(e, 0x38)) {
            float px = x87_scaled_add(at<int>(e, 0x1c), scale, x7_const_55c308, x);
            sprite_quad_clipped_scaled_53b680(view, e + 8, px, y, color_a, color_b, clip, scale);
        }
        x = x87_scaled_add_noc(at<int>(font + s[i] * 0x34, 0x1c), scale, x);
    }
    return len;
}
RE_HOOK(0x538dd0, glyphs_draw_538dd0, "8b 44 24 10 56 33 f6 85 c0");

// Wie 0x538730 mit Breitensumme mal scale (Argument 7) mal Konstante 0x55c308; die Zeichen gehen über 0x538dd0.
// FUNCTION: STTA 0x538e70
int __cdecl string_glyphs_draw_minus_scaled_width_538e70(void* view, int font, const char* s, float x, float y,
                                                         int color_a, float scale, int color_b, const float* clip) {
    int sum = string_sum_table_1c_5384b0(font, reinterpret_cast<const uint8_t*>(s));
    float nx = x87_sub_int_mul2(x, sum, scale, x7_const_55c308);
    return glyphs_draw_538dd0(view, reinterpret_cast<uint8_t*>(font), reinterpret_cast<const uint8_t*>(s),
                              static_cast<int>(strlen(s)), nx, y, color_a, scale, color_b, clip);
}
RE_HOOK(0x538e70, string_glyphs_draw_minus_scaled_width_538e70, "53 8b 5c 24 0c 56 8b 74 24 14 57");

// Kopiert g_working_dir nach dst (Vorgabe 0x5bc31c), danach 0x54f059(dst, a3, 0x104). Mit dir wird vorher das
// Arbeitsverzeichnis auf dir gesetzt (der alte Wert sichert 0x533cd0) und danach wiederhergestellt. Gibt dst zurück.
// FUNCTION: STTA 0x533c60
char* __cdecl working_dir_copy_533c60(char* dst, const char* dir, int a3) {
    if (!dst) dst = &re::global<char>(0x5bc31c);
    if (dir) {
        copy_working_dir_533cd0();
        set_working_directory(dir);
    }
    const char* src = &re::global<char>(0x5bc840);
    memcpy(dst, src, strlen(src) + 1);
    fn_54f059(dst, a3, 0x104);
    if (dir) workdir_restore();
    return dst;
}
RE_HOOK(0x533c60, working_dir_copy_533c60, "53 8b 5c 24 08 85 db 75 05");

// Zeichnet s zweimal: normal und als Schatten (x - 1.0, y + 1.0, Argument 6 + Konstante 0x55c308, Farbe 0xff000000).
// FUNCTION: STTA 0x538780
int __cdecl string_draw_with_shadow_538780(u32 a1, u32 a2, const char* s, u32 a4, u32 a5, u32 a6, u32 a7) {
    string_draw_5386a0(a1, a2, s, a4, a5, a6, a7);
    return string_draw_5386a0(a1, a2, s, f_bits(x87_sub(bits_f(a4), g_float_one)),
                              f_bits(x87_add(bits_f(a5), g_float_one)), f_bits(x87_add(bits_f(a6), x7_const_55c308)),
                              0xff000000);
}
RE_HOOK(0x538780, string_draw_with_shadow_538780, "8b 44 24 1c 8b 4c 24 18 8b 54 24 14");

// Wie 0x538780 über string_draw_minus_scaled_width_5386e0.
// FUNCTION: STTA 0x5387f0
int __cdecl string_draw_minus_scaled_width_shadow_5387f0(u32 a1, int a2, const char* s, u32 a4, u32 a5, u32 a6,
                                                         u32 a7) {
    string_draw_minus_scaled_width_5386e0(a1, a2, s, a4, a5, a6, a7);
    return string_draw_minus_scaled_width_5386e0(a1, a2, s, f_bits(x87_sub(bits_f(a4), g_float_one)),
                                                 f_bits(x87_add(bits_f(a5), g_float_one)),
                                                 f_bits(x87_add(bits_f(a6), x7_const_55c308)), 0xff000000);
}
RE_HOOK(0x5387f0, string_draw_minus_scaled_width_shadow_5387f0, "8b 44 24 1c 8b 4c 24 18 8b 54 24 14");

// Wie 0x538780 über string_draw_minus_width_538730.
// FUNCTION: STTA 0x538860
int __cdecl string_draw_minus_width_shadow_538860(u32 a1, int a2, const char* s, u32 a4, u32 a5, u32 a6, u32 a7) {
    string_draw_minus_width_538730(a1, a2, s, a4, a5, a6, a7);
    return string_draw_minus_width_538730(a1, a2, s, f_bits(x87_sub(bits_f(a4), g_float_one)),
                                          f_bits(x87_add(bits_f(a5), g_float_one)),
                                          f_bits(x87_add(bits_f(a6), x7_const_55c308)), 0xff000000);
}
RE_HOOK(0x538860, string_draw_minus_width_shadow_538860, "8b 44 24 1c 8b 4c 24 18 8b 54 24 14");

// Fragt bei aktivem Log (g_log_enabled == 1) mit einer Meldung (printf-Format) per MessageBox (Ja/Nein, Stopp-Symbol)
// nach und schreibt den Text ins Log. 1 bei Ja (IDYES) und bei ausgeschaltetem Log, sonst 0.
// FUNCTION: STTA 0x531ec0
int __cdecl debug_message_box_531ec0(const char* fmt, ...) {
    if (g_log_enabled != 1) return 1;
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    crt_vsnprintf(buf, 0x400, fmt, ap);
    va_end(ap);
    int r = MessageBoxA(get_main_window(), buf, &re::global<const char>(0x5ac4ec), 0x24);
    log_write(buf);
    return r == IDYES;
}
RE_HOOK(0x531ec0, debug_message_box_531ec0, "8b 0d bc c1 5b 00 b8 01 00 00 00");

// Wie 0x538950, aber y wächst je Eintrag um die ganze Zahl (Feld +4 plus Wert +0x69c der Schrift a2). Gibt die letzte
// Summe zurück (ohne Einträge a2 selbst).
// FUNCTION: STTA 0x5388d0
int __cdecl text_lines_draw_spaced_5388d0(u32 a1, uint8_t* a2, uint8_t* a3, int count, float y, u32 a6, u32 a7) {
    int spacing = at<int>(a2, 0x69c);
    int r = reinterpret_cast<int>(a2);
    if (count > 0) {
        uint8_t* e = a3 + 4;
        do {
            sub_538550(a1, reinterpret_cast<u32>(a2), at<u32>(e, -4), at<u32>(e, 0), f_bits(y), a6, a7, at<u32>(e, 8));
            r = at<int>(e, 4) + spacing;
            e += 0x10;
            --count;
            y = x87_add_int(r, y);
        } while (count);
    }
    return r;
}
RE_HOOK(0x5388d0, text_lines_draw_spaced_5388d0, "51 8b 44 24 0c 57 8b 7c 24 18");

// Zeichnet Zeilen über 0x538a30, solange (Breite *font + bisherige Summe) unter dem Grenzwert (Argument 5) liegt.
// Argument 9 geht in die Globals 0x5bcb00 und 0x5acfa4 und als letztes Argument an 0x538a30. 1:1 aus dem Maschinencode:
// Die Schleife springt hinter das erste FILD (0x538c74) und rechnet mit der Zeilenhöhe weiter, die FILD/FLD ST0 am
// Schleifenende liegen lassen; der x87-Stapel bleibt ausgeglichen. Gibt 0 zurück.
// FUNCTION: STTA 0x538c40
__declspec(naked) int __cdecl text_draw_until_width_538c40(void*, int*, int, int, float, int, float, int, float) {
    __asm {
        mov ecx, dword ptr [esp + 0xc]
        mov eax, dword ptr [esp + 0x24]
        push ebx
        push ebp
        push esi
        push edi
        test ecx, ecx
        mov dword ptr ds:[0x5bcb00], eax
        mov dword ptr ds:[0x5acfa4], eax
        mov dword ptr [esp + 0x34], 0
        jz done
        mov esi, dword ptr [esp + 0x18]
        mov edi, dword ptr [esp + 0x30]
        mov ebx, dword ptr [esp + 0x28]
        mov ebp, dword ptr [esp + 0x20]
        fild dword ptr [esi]
    top:
        fadd dword ptr [esp + 0x34]
        fcomp dword ptr [esp + 0x24]
        fnstsw ax
        test ah, 1
        jz done
        mov eax, dword ptr ds:[0x5bcb00]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [esp + 0x2c]
        push eax
        push edi
        push ecx
        fstp dword ptr [esp]
        push ebx
        push ebp
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        push esi
        push ecx
        mov eax, 0x538a30
        call eax
        fild dword ptr [esi]
        mov ecx, eax
        add esp, 0x20
        test ecx, ecx
        fld st(0)
        fadd dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x34]
        jnz top
        fstp st(0)
    done:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        ret
    }
}
RE_HOOK(0x538c40, text_draw_until_width_538c40, "8b 4c 24 0c 8b 44 24 24 53 55 56 57");

// Sichtbares Rechteck (0x536000) und Versatz zur Wurzel (0x536100) der Ansicht bestimmen, dann über die Funktion +0x64
// der Tabelle
// [[[view+0x50]+0x74]+8] eine 52-Byte-Struktur holen, kopieren und an 0x534d80 geben. -1, wenn das Rechteck leer ist.
// FUNCTION: STTA 0x535150
int __cdecl view_vfunc_64_call_535150(uint8_t* view) {
    struct Locals {
        float off_in[2];
        float off_out[2];
        float rect[4];
    } l;
    struct Bufs {
        u32 copy[13];
        u32 ret[13];
    } b;
    if (!view_clip_rect_536000(view, l.rect)) return -1;
    l.off_in[0] = 0;
    l.off_in[1] = 0;
    view_offset_to_root_536100(view, l.off_in, l.off_out);
    using VFn = u32* __cdecl(u32*, uint8_t*, float*, float*);
    VFn* fn = at<VFn*>(at<uint8_t*>(at<uint8_t*>(at<uint8_t*>(view, 0x50), 0x74), 8), 0x64);
    const u32* src = fn(b.ret, view, l.rect, l.off_out);
    memcpy(b.copy, src, sizeof b.copy);
    return sub_534d80(view, b.copy, 0);
}
RE_HOOK(0x535150, view_vfunc_64_call_535150, "81 ec 88 00 00 00 8d 44 24 10");

// Zeichnet alle Knoten der Liste [[[view+0x54]+8]]+0xd0, die Bit 0x1000 nicht haben: Bit 0x400 wählt zwischen den
// Zeichnern 0x539240/0x5394c0 (gesetzt) und 0x539710/0x539920, ein Wert +0x20 gleich g_volume_min (oder NaN) zwischen
// der zweiten und ersten Variante. Danach glow_sprites_draw_53f0d0. -1 ohne Zielliste, sonst 1; ohne view oder a2 -1
// ohne weiteres.
// FUNCTION: STTA 0x539b50
int __cdecl view_nodes_draw_539b50(uint8_t* view, uint8_t* a2) {
    int result = -1;
    if (!view || !a2) return result;
    uint8_t* p = at<uint8_t*>(view, 0x54);
    if (p) {
        result = 1;
        void* list = at<uint8_t*>(at<uint8_t*>(p, 8), 0) + 0xd0;
        for (void* n = list_first(list); n; n = list_next(list, n)) {
            uint32_t fl = at<uint32_t>(n, 0x10);
            if (fl & 0x1000) continue;
            float v = at<float>(n, 0x20);
            bool eq = !(v < g_volume_min || v > g_volume_min);
            uint8_t* node = static_cast<uint8_t*>(n);
            if (!(fl & 0x400)) {
                if (eq)
                    quad_draw_539920(node, view);
                else
                    quad_draw_rot_539710(node, view);
            } else {
                if (eq)
                    quad_draw_scaled_5394c0(node, view);
                else
                    sprite_quad_rotated_draw_539240(node, view);
            }
        }
    }
    glow_sprites_draw_53f0d0(view);
    return result;
}
RE_HOOK(0x539b50, view_nodes_draw_539b50, "53 56 57 8b 7c 24 10 83 ce ff");

// Kopiert aus dem Objekt 0x53a010(a1, a3) die Einträge der Liste +0x58 des Rahmens a2 (Index < 0x100, je 0x34 Byte) in
// eine neue Tabelle (0x3408 Byte: +0 größtes Feld +0x18, +4 größtes Feld +0x14, ab +8 die Einträge), gibt das Objekt
// frei und liefert die Tabelle.
// FUNCTION: STTA 0x5383e0
void* __cdecl font_frames_copy_5383e0(const char* a1, const char* a2, u32 a3) {
    uint8_t* obj = call_53a030_zero_53a010(a1, a3);
    uint8_t* frame = static_cast<uint8_t*>(list_4_find_by_name_539ed0(obj, a2));
    if (!frame) bt_fatal(&re::global<const char>(0x5acfcc), a2, a1);
    uint8_t* out = static_cast<uint8_t*>(heap_alloc_zero(g_main_heap, 0x3408));
    at(out, 4) = 0;
    at(out, 0) = 0;
    void* list = frame + 0x58;
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        uint8_t* e = static_cast<uint8_t*>(n);
        if (at<uint32_t>(e, 8) < 0x100) {
            int v = at(out, 0);
            int w = at(e, 0x18);
            at(out, 0) = v > w ? v : w;
            v = at(out, 4);
            w = at(e, 0x14);
            at(out, 4) = v > w ? v : w;
            memcpy(out + 8 + at<uint32_t>(e, 8) * 0x34, e, 0x34);
        }
    }
    object_with_children_free_539ca0(obj);
    return out;
}
RE_HOOK(0x5383e0, font_frames_copy_5383e0, "8b 44 24 0c 53 55 56 57 8b 7c 24 14");

// Baut ein Objekt ab (nicht, wenn Bit 0 in +0x68 gesetzt ist): Listen und Einträge leeren, Listen
// +0xe0/+0xec/+0xf0/+0xf8 freigeben. 1, wenn alle Teilschritte gelungen sind, sonst 0 (ohne p oder bei Bit 0: 1).
// FUNCTION: STTA 0x53ec50
int __cdecl object_destroy_53ec50(uint8_t* p) {
    int r = 1;
    if (!p || (at<uint8_t>(p, 0x68) & 1)) return r;
    lists_free_all_53da20(p);
    if (!object_items_delete_all_536c20(p)) r = 0;
    if (!list20_destroy_all_53ebe0(p)) r = 0;
    if (!list28_drain_53ec20(p)) r = 0;
    if (!list_54_drain_53eb90(p)) r = 0;
    list_d0_delete_all_5391b0(p);
    if (!list_delete(p)) r = 0;
    if (at<void*>(p, 0xe0)) free_list_and_two_blocks_543c20(at<uint8_t*>(p, 0xe0));
    if (at<void*>(p, 0xec)) {
        tree_free_54c7d0(&at<uint8_t*>(p, 0xec));
        at<void*>(p, 0xec) = nullptr;
        fobjs_heap_recreate_532c10();
    }
    if (!list_free_all(p + 0xf0)) r = 0;
    if (!list_free_all(p + 0xf8)) return 0;
    return r;
}
RE_HOOK(0x53ec50, object_destroy_53ec50, "56 8b 74 24 08 57 bf 01 00 00 00");

// Sucht im Arbeitsverzeichnis die erste "*.dll" (ohne "_debug" und "_release" im Namen), deren Export "SPPD_GUID" auf
// die 16 Byte guid zeigt, und gibt das Modul in *out. 1 bei Treffer, sonst -1 (auch ohne guid/out oder ohne Datei).
// FUNCTION: STTA 0x531a30
int __cdecl driver_load(const void* guid, HMODULE* out) {
    if (!guid || !out) return -1;
    WIN32_FIND_DATAA fd;
    int result = -1;
    HANDLE h = FindFirstFileA(&re::global<const char>(0x56026c), &fd);
    if (h == INVALID_HANDLE_VALUE) return -1;
    HMODULE mod = reinterpret_cast<HMODULE>(-1);
    do {
        fn_55bacd(fd.cFileName);
        if (!crt_strstr_54d710(fd.cFileName, &re::global<const char>(0x5ac488)) &&
            !crt_strstr_54d710(fd.cFileName, &re::global<const char>(0x5ac47c))) {
            mod = LoadLibraryExA(fd.cFileName, nullptr, 0);
            if (mod) {
                FARPROC proc = GetProcAddress(mod, &re::global<const char>(0x560248));
                if (proc && memcmp(guid, reinterpret_cast<const void*>(proc), 16) == 0) {
                    result = 1;
                    break;
                }
                FreeLibrary(mod);
            }
        }
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    if (result == 1) *out = mod;
    return result;
}
RE_HOOK(0x531a30, driver_load, "8b 44 24 04 81 ec 48 01 00 00");

// ---- Welle 15, Paket 8

namespace {
// Win32 über die Importtabelle
auto& reg_open_key_ex_a = re::global<LONG(__stdcall*)(HKEY, const char*, DWORD, DWORD, HKEY*)>(0x55c000);
auto& reg_close_key = re::global<LONG(__stdcall*)(HKEY)>(0x55c004);
auto& reg_query_value_ex_a = re::global<LONG(__stdcall*)(HKEY, const char*, DWORD*, DWORD*, BYTE*, DWORD*)>(0x55c008);
auto& reg_create_key_ex_a =
    re::global<LONG(__stdcall*)(HKEY, const char*, DWORD, char*, DWORD, DWORD, void*, HKEY*, DWORD*)>(0x55c00c);
auto& multi_byte_to_wide_char = re::global<int(__stdcall*)(UINT, DWORD, const char*, int, wchar_t*, int)>(0x55c15c);
auto& clsid_from_string = re::global<long(__stdcall*)(const wchar_t*, void*)>(0x55c2d8);
// Pfad zerlegen (Pfad, Laufwerk, Ordner, Name, Endung) und wieder zusammensetzen (Ziel, Laufwerk, Ordner, Name, Endung)
auto* const crt_splitpath_54e9f3 = re::orig<void __cdecl(const char*, char*, char*, char*, char*)>(0x54e9f3);
auto* const crt_makepath_54d460 =
    re::orig<void __cdecl(char*, const char*, const char*, const char*, const char*)>(0x54d460);
auto* const spw_find_type_by_name_5456e0 = re::orig<int __cdecl(const char*, int*)>(0x5456e0);
auto* const sub_5340e0 = re::orig<int __cdecl(void*, uint8_t*, void*, void*, int)>(0x5340e0);
auto* const bt_message = re::orig<void __cdecl(const char*, ...)>(0x531e60);
int& g_5bca60 = re::global<int>(0x5bca60);
const float& g_5bcb08 = re::global<const float>(0x5bcb08);  // Rahmen (4 Floats) für 0x53b120
const float& g_5bcb10 = re::global<const float>(0x5bcb10);
const float& g_5bcb18 = re::global<const float>(0x5bcb18);  // Drehwinkel, 0 ohne Drehung
}  // namespace

// Gespeicherte Treiber-GUID aus HKLM\software\BTS\SPPD\v1.00.000\Display\General, Wert "Driver" (Text, über
// MultiByteToWideChar und CLSIDFromString). guid wird zuerst genullt. 1 bei Erfolg (*created = 0), -1 ohne guid, bei
// Fehlern oder wenn der Schlüssel "General" neu angelegt wurde (dann *created = 1). Schlüssel werden geschlossen.
// FUNCTION: STTA 0x5318b0
int __cdecl registry_driver_guid_read_5318b0(void* guid, int* created) {
    HKEY display = nullptr;
    HKEY general = nullptr;
    HKEY software = nullptr;
    if (!guid) return -1;
    memset(guid, 0, 16);
    int result = -1;
    DWORD disposition = 0;
    if (reg_open_key_ex_a(reinterpret_cast<HKEY>(static_cast<uintptr_t>(0x80000002)),
                          reinterpret_cast<const char*>(0x560054), 0, 0x2001f, &software) == 0 &&
        reg_create_key_ex_a(software, reinterpret_cast<const char*>(0x5ac450), 0, nullptr, 0, 0x2001f, nullptr,
                            &display, &disposition) == 0 &&
        reg_create_key_ex_a(display, reinterpret_cast<const char*>(0x5ac474), 0, nullptr, 0, 0x2001f, nullptr, &general,
                            &disposition) == 0) {
        if (disposition == 1) {
            if (created) *created = 1;
            result = -1;
        } else {
            char buf[0x800];
            wchar_t wbuf[0x800];
            DWORD type = 0;
            DWORD size = 0x800;
            if (reg_query_value_ex_a(general, reinterpret_cast<const char*>(0x5ac46c), nullptr, &type,
                                     reinterpret_cast<BYTE*>(buf), &size) == 0) {
                multi_byte_to_wide_char(0, 0, buf, -1, wbuf, 0x800);
                clsid_from_string(wbuf, guid);
                if (created) *created = 0;
                result = 1;
            }
        }
    }
    if (display) reg_close_key(display);
    if (general) reg_close_key(general);
    if (software) reg_close_key(software);
    return result;
}
RE_HOOK(0x5318b0, registry_driver_guid_read_5318b0, "b8 18 18 00 00 e8 56 ce 01 00");

// SPW_PACKDOBJ_LoadObjectFile: Objektart zum Dateinamen von path suchen (0x5456e0, Index nach *out_idx; gefunden: 1).
// Sonst Datei mit Endung 0x5aca0c öffnen, Größe (4 Byte) und Rest in einen Block aus g_main_heap lesen, freien Platz
// in g_spw_types (von 699 abwärts, Bit 0 in +0x38) belegen (g_anim_table +0xa4 Bit 0) und über 0x5340e0 aufbauen.
// Rückgabe: Ergebnis des letzten fread (1/0), 0 ohne Datei (Meldung). Mit g_5bca60 wird die Methode +0x9c des
// Zeichners (obj +0x74 +8) davor mit 1 und danach mit ihrem alten Wert aufgerufen.
// FUNCTION: STTA 0x5344a0
int __cdecl spw_object_file_load_5344a0(const char* path, uint8_t* obj, int* out_idx, int a4) {
    using LockFn = int __cdecl(void*, int);
    uint8_t* const drv = at<uint8_t*>(at<uint8_t*>(obj, 0x74), 8);
    int saved = 0;
    if (g_5bca60) saved = at<LockFn*>(drv, 0x9c)(obj, 1);
    int result = 0;
    char drive[260], dir[260], fname[260], full[260];
    crt_splitpath_54e9f3(path, drive, dir, fname, nullptr);
    if (spw_find_type_by_name_5456e0(fname, out_idx)) {
        result = 1;
    } else {
        crt_makepath_54d460(full, drive, dir, fname, reinterpret_cast<const char*>(0x5aca0c));
        void* const fp = crt_fopen(full, reinterpret_cast<const char*>(0x560a74));
        if (!fp) {
            bt_message(reinterpret_cast<const char*>(0x5ac9d4), full);
        } else {
            bool closed = false;
            int size = 0;
            result = crt_fread(&size, 4, 1, fp) == 1;
            if (result) {
                int* const mem = static_cast<int*>(heap_alloc(g_main_heap, size));
                if (mem) {
                    uint32_t i = 699;
                    const uint8_t* f = g_spw_types + 0x10658;
                    for (;;) {
                        if (!(*f & 1)) break;
                        --i;
                        f -= 0x60;
                        if (i == 0) break;
                    }
                    if (i < 700) {
                        *out_idx = static_cast<int>(i);
                        at<uint32_t>(g_anim_table, static_cast<int>(0xa4 + i * 0xb4)) |= 1;
                        uint8_t* const type = g_spw_types + i * 0x60;
                        mem[0] = size;
                        result = crt_fread(mem + 1, size - 4, 1, fp) == 1;
                        if (result) {
                            sub_5340e0(obj, type, mem, g_dat_5bc1d4, a4);
                            crt_fclose(fp);
                            closed = true;
                        } else {
                            heap_free(mem);
                        }
                    }
                }
            }
            if (!closed) crt_fclose(fp);
        }
    }
    if (g_5bca60) at<LockFn*>(drv, 0x9c)(obj, saved);
    return result;
}
RE_HOOK(0x5344a0, spw_object_file_load_5344a0, "81 ec 1c 04 00 00 8b 0d 60 ca 5b 00");

// Zeichnet count Zeichen von s mit der Schrift font (je Zeichen 0x34 Byte, Bild ab +8, nur mit +0x10 und +0x38), x
// rückt um die Breite +0x1c vor. Rahmen 0x5bcb08..0x5bcb14 mit Breite ungleich 0 (NaN zählt als 0): 0x53b120; sonst
// ohne Drehwinkel g_5bcb18 0x53a900, mit Drehwinkel 0x53aa40, wobei (x, y) dann der Drehpunkt ist und die Zeichen ab 0
// laufen. Rückgabe wie EAX: 13 * letztes Zeichen, count bei count <= 0.
// FUNCTION: STTA 0x538550
int __cdecl glyphs_draw_538550(uint8_t* view, uint8_t* font, const uint8_t* s, int count, float x, float y, uint32_t a7,
                               uint32_t a8) {
    float tx = 0.0f;
    float ty = 0.0f;
    if (g_5bcb18 < g_volume_min || g_5bcb18 > g_volume_min) {
        tx = x;
        ty = y;
        x = 0.0f;
        y = 0.0f;
    }
    if (count <= 0) return count;
    int r = 0;
    for (int i = 0; i < count;) {
        uint8_t* const g = font + s[i] * 0x34;
        if (at(g, 0x10) && at(g, 0x38)) {
            const float w = g_5bcb10 - g_5bcb08;
            if (w < g_volume_min || w > g_volume_min)
                sprite_quad_clipped_in_rect_53b120(view, g + 8, x, y, static_cast<int>(a7), static_cast<int>(a8),
                                                   &g_5bcb08);
            else if (!(g_5bcb18 < g_volume_min || g_5bcb18 > g_volume_min))
                quad_submit_53a900(view, g + 8, x, y, a7, a8);
            else
                quad_rotated_draw_53aa40(view, g + 8, x, y, bits_f(a7), a8, g_5bcb18, tx, ty);
        }
        const int c = s[i];
        ++i;
        r = c * 13;
        x = x87_add_int(at(font, c * 0x34 + 0x1c), x);
    }
    return r;
}
RE_HOOK(0x538550, glyphs_draw_538550, "d9 05 18 cb 5b 00 d8 1d 24 c3 55 00");

// ---- Welle 16, Paket 7

namespace {
auto& get_private_profile_string_a =
    re::global<DWORD(__stdcall*)(const char*, const char*, const char*, char*, DWORD, const char*)>(0x55c08c);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);

const char* str_w161(u32 addr) {
    return reinterpret_cast<const char*>(static_cast<uintptr_t>(addr));
}
// (time - k) * m, ein Rundungsschritt wie im Original
float x87_sub_mul_w161(float time, float k, float m) {
    float r;
    __asm {
        fld time
        fsub k
        fmul m
        fstp r
    }
    return r;
}
// ((n - a) * t + a) * s, Zwischenwerte in Erweiterung wie im Original
float x87_lerp_scale_w161(float a, float n, float t, float s) {
    float r;
    __asm {
        fld n
        fsub a
        fmul t
        fadd a
        fmul s
        fstp r
    }
    return r;
}
// Schlüssel der Animationsspur: Drehung (4 Floats, Zeit +0x10, Kehrwert der Dauer +0x14) aus g_dat_5bc1d0 (je 0x18
// Byte), Position (3 Floats) aus g_dat_5bc1cc, beide über das gepackte Wort.
const float* rot_key_w161(u32 packed) {
    return reinterpret_cast<const float*>(static_cast<uint8_t*>(g_dat_5bc1d0) + (packed & 0xffff) * 0x18);
}
const float* pos_key_w161(u32 packed) {
    const u32 off = (packed >> 13) & 0x7fff8;
    return reinterpret_cast<const float*>(static_cast<uint8_t*>(g_dat_5bc1cc) + (off >> 1) + off);
}
}  // namespace

// Objektart t aus dem geladenen Block m aufbauen (SPW_PACKDOBJ, Aufrufer 0x5344a0): Index, Kopfwerte (+0x18.. aus m),
// Name m+4 nach t+8, Maße mal scale, dann alle Zeiger im Block um m verschieben (Teile ab m+0x44: Gruppen zu 0x24 Byte
// mit Paaren (Anzahl, Zeiger), Abschnitte zu 0x10 Byte, je Abschnitt Datensätze zu 0x7c Byte mit Eckpunkten (mal scale)
// und Einträgen, deren Index über die Treiberfunktion +0x7c mit names + Index * 0x104 aufgelöst wird). Zum Schluss die
// Elternverweise (+0x20) der Datensätze setzen. Rückgabe: Länge des verarbeiteten Blocks.
// FUNCTION: STTA 0x5340e0
int __cdecl spw_type_build_5340e0(uint8_t* obj, uint8_t* t, uint8_t* m, uint8_t* names, float scale) {
    using ResolveFn = int __cdecl(uint8_t*, uint8_t*, u32*, int);
    uint8_t* const drv = at<uint8_t*>(at<uint8_t*>(obj, 0x74), 8);
    const u32 mb = static_cast<u32>(reinterpret_cast<uintptr_t>(m));
    at<int>(t, 0x30) = 1;
    at<int>(t, 0x54) = 0;
    at<int>(t, 0) = static_cast<int>(t - g_spw_types) / 0x60;
    at<int>(t, 4) = static_cast<int>(t - g_spw_types) / 0x60;
    at<u32>(t, 0x1c) = at<u32>(m, 0x18);
    at<u32>(t, 0x20) = at<u32>(m, 0x1c);
    at<u32>(t, 0x24) = at<u32>(m, 0x20);
    at<u32>(t, 0x34) = at<u32>(m, 0x24);
    at<u32>(t, 0x38) = at<u32>(m, 0x28);
    at<float>(t, 0x44) = scale * at<float>(m, 0x34);
    at<u32>(t, 0x3c) = at<u32>(m, 0x2c);
    at<u32>(t, 0x40) = at<u32>(m, 0x30);
    at<float>(t, 0x58) = scale;
    strcpy(reinterpret_cast<char*>(t + 8), reinterpret_cast<const char*>(m + 4));
    at<float>(t, 0x48) = scale * at<float>(m, 0x38);
    at<float>(t, 0x4c) = scale * at<float>(m, 0x3c);
    at<float>(t, 0x50) = scale * at<float>(m, 0x40);
    at<u32>(t, 0x28) = 0;
    uint8_t* const groups = m + 0x44;
    at<uint8_t*>(t, 0x5c) = m;
    at<uint8_t*>(t, 0x2c) = groups;
    uint8_t* p = groups;
    for (u32 i = 0; i < at<u32>(t, 0x1c); ++i, p += 0x24) at<u32>(p, 0x20) += mb;
    for (u32 i = 0; i < at<u32>(t, 0x1c); ++i) {
        uint8_t* const pairs = p;
        for (u32 j = 0; j < at<u32>(t, 0x24); ++j, p += 8) {
            if (at<u32>(p, 0))
                at<u32>(p, 4) += mb;
            else
                at<u32>(p, 4) = 0;
        }
        const u32 n = at<u32>(t, 0x24);
        for (u32 j = 0; j < n; ++j) {
            const u32 c = at<u32>(pairs, static_cast<int>(j * 8));
            if (c) p += c * 4;
        }
    }
    uint8_t* const sections = p;
    for (u32 i = 0; i < at<u32>(t, 0x20); ++i, p += 0x10) at<u32>(p, 0xc) += mb;
    u32 out = 0;
    if (at<u32>(t, 0x20)) {
        uint8_t* sec = sections + 0xc;
        for (u32 k = 0; k < at<u32>(t, 0x20); ++k, sec += 0x10) {
            uint8_t* const blk = p;
            for (u32 j = 0; j < at<u32>(t, 0x24); ++j, p += 0x7c) {
                at<u32>(p, 0x64) += mb;
                at<u32>(p, 0x68) += mb;
                uint8_t* const parent = blk + at<u32>(p, 0x24) * 0x7c;
                at<uint8_t*>(p, 0x24) = parent == p ? nullptr : parent;
            }
            u32 jo = 0;
            for (u32 j = 0; j < at<u32>(t, 0x24); ++j, jo += 0x7c) {
                for (u32 v = 0; v < at<u32>(at<uint8_t*>(sec, 0) + jo, 0x34); ++v, p += 0x24) {
                    at<float>(p, 0) = scale * at<float>(p, 0);
                    at<float>(p, 4) = scale * at<float>(p, 4);
                    at<float>(p, 8) = scale * at<float>(p, 8);
                }
                for (u32 v = 0; v < at<u32>(at<uint8_t*>(sec, 0) + jo, 0x38); ++v, p += 0x24) {
                    const int r = at<ResolveFn*>(drv, 0x7c)(obj, names + at<u32>(p, 0) * 0x104, &out, 1);
                    at<u32>(p, 0) = r == 1 ? out : 0;
                }
            }
        }
        sec = sections + 0xc;
        for (u32 k = 0; k < at<u32>(t, 0x20); ++k, sec += 0x10) {
            u32 jo = 0;
            for (u32 j = 0; j < at<u32>(t, 0x24); ++j, jo += 0x7c) {
                uint8_t* const blk = at<uint8_t*>(sec, 0);
                uint8_t* const rec = blk + jo;
                u32 cnt = at<u32>(rec, 0);
                if (!cnt) continue;
                const u32 n = at<u32>(t, 0x24);
                u32 best = n;
                for (u32 i = 0; i < n; ++i) {
                    if (!cnt) break;
                    if (at<uint8_t*>(blk + i * 0x7c, 0x24) == rec) {
                        --cnt;
                        if (i < best) best = i;
                    }
                }
                if (best < n) at<uint8_t*>(rec, 0x20) = blk + best * 0x7c;
            }
        }
    }
    at<uint8_t*>(t, 0x2c) = groups;
    at<uint8_t*>(t, 0x28) = sections;
    return static_cast<int>(p - m);
}
RE_HOOK(0x5340e0, spw_type_build_5340e0, "83 ec 18 8b 44 24 1c 53");

// Ansicht an den Treiber geben (Funktion +0x74 von [[view+0x50]+0x74]+8, Rückruf 0x535150 und Eintrag mit Rang 200):
// aus dem Objekt [view+0x54]+8 die Winkel +0x9c/+0xa0 (mal 0x55c308, fpu_tan), Größe der Ansicht und die Werte
// +0x10/+0x0c/+0x54 (sqrt_guarded) einen Parameterblock (0x31fff, Ebenen aus dem Rechteck desc +0x14..+0x28, Farbe aus
// view+0x58 über sqrt(c * 0x55c9c8) * 255) bauen, die Globals 0x5bca80..0x5bca94 setzen. Gibt 1 zurück. x87-Ketten mit
// Zwischenwerten in Erweiterung, darum 1:1 aus dem Maschinencode (Aufrufe über EAX, das an diesen Stellen frei ist).
// FUNCTION: STTA 0x534d80
__declspec(naked) int __cdecl view_driver_call_74_534d80(void*, void*) {
    __asm {
        sub esp, 0xec
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x100]
        mov eax, dword ptr [edi + 0x54]
        mov ecx, dword ptr [edi + 0x50]
        push ecx
        mov esi, dword ptr [eax + 0x8]
        mov edx, dword ptr [ecx + 0x74]
        fld dword ptr [esi + 0xa0]
        fmul dword ptr ds:[0x55c308]
        mov ebp, dword ptr [edx + 0x8]
        fstp dword ptr [esp]
        mov eax, 0x53c5b0  // fpu_tan
        call eax
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esi + 0x9c]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp]
        mov eax, 0x53c5b0  // fpu_tan
        call eax
        mov eax, dword ptr [edi + 0x50]
        lea ecx, [esi + 0x5c]
        fld st(0)
        fadd st(0), st(0)
        lea edx, [esp + 0x88]
        mov ebx, dword ptr [esp + 0x108]
        fdivr dword ptr [eax + 0x10]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x14]
        fadd st(0), st(0)
        fdivr dword ptr [eax + 0x14]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        _emit 0xd8  // FDIV ST0,ST1
        _emit 0xf1
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        lea eax, [esi + 0x1c]
        mov dword ptr [esp + 0x50], ecx
        mov dword ptr [esp + 0x4c], eax
        mov dword ptr [esp + 0x5c], 0x5bca80
        fdiv dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x58], edx
        mov eax, dword ptr [esp + 0x14]
        fchs
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esi + 0x9c]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esi + 0xa0]
        fmul dword ptr ds:[0x55c308]
        mov dword ptr [esp + 0x70], eax
        fstp dword ptr [esp + 0x68]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [ebx + 0x14]
        fstp dword ptr [esp + 0x44]
        fld dword ptr [ebx + 0x18]
        fstp dword ptr [esp + 0x48]
        mov ecx, dword ptr [esi + 0x10]
        mov dword ptr [esp + 0x2c], ecx
        mov edx, dword ptr [esi + 0xc]
        mov dword ptr [esp + 0x30], edx
        fld dword ptr [esi + 0x54]
        fld st(0)
        fmul st(0), st(1)
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x30]
        faddp st(1), st(0)
        fstp dword ptr [esp]
        fstp st(0)
        mov eax, 0x53c9f0  // sqrt_guarded_53c9f0
        call eax
        fstp dword ptr [esp + 0x30]
        mov eax, dword ptr [esi + 0xb0]
        mov dword ptr [esp + 0x34], eax
        fld dword ptr ds:[0x55c324]
        mov ecx, dword ptr [esi + 0xb4]
        xor esi, esi
        fst dword ptr ds:[0x5bca80]
        fstp dword ptr ds:[0x5bca84]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c3a8]
        mov dword ptr [esp + 0x38], ecx
        mov dword ptr [esp + 0x60], 0x3f
        mov dword ptr [esp + 0x54], 0x6
        mov dword ptr [esp + 0x74], esi
        fstp dword ptr ds:[0x5bca88]
        fld dword ptr ds:[0x55c324]
        mov dword ptr [esp + 0x28], 0x31fff
        mov dword ptr [esp + 0x88], esi
        fst dword ptr ds:[0x5bca8c]
        fstp dword ptr ds:[0x5bca90]
        fld dword ptr [esp + 0x30]
        fmul dword ptr ds:[0x55c3a8]
        mov dword ptr [esp + 0x8c], esi
        mov dword ptr [esp + 0x90], 0xbf800000
        mov dword ptr [esp + 0x94], esi
        mov dword ptr [esp + 0x98], esi
        fstp dword ptr ds:[0x5bca94]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x24]
        mov edx, dword ptr [ebx + 0x1c]
        mov dword ptr [esp + 0x9c], 0x3f800000
        mov dword ptr [esp + 0x14], edx
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp]
        mov eax, 0x53c9f0  // sqrt_guarded_53c9f0
        call eax
        fld dword ptr [esp + 0x24]
        _emit 0xd8  // FDIV ST0,ST1
        _emit 0xf1
        mov eax, dword ptr [ebx + 0x24]
        mov dword ptr [esp + 0xa4], esi
        fstp dword ptr [esp + 0xa0]
        fld dword ptr [esp + 0x14]
        _emit 0xd8  // FDIV ST0,ST1
        _emit 0xf1
        mov dword ptr [esp + 0x14], eax
        fstp dword ptr [esp + 0xa8]
        fstp st(0)
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp]
        mov eax, 0x53c9f0  // sqrt_guarded_53c9f0
        call eax
        fld dword ptr [esp + 0x24]
        _emit 0xd8  // FDIV ST0,ST1
        _emit 0xf1
        mov ecx, dword ptr [ebx + 0x20]
        mov dword ptr [esp + 0xb0], esi
        fchs
        fstp dword ptr [esp + 0xac]
        fld dword ptr [esp + 0x14]
        _emit 0xd8  // FDIV ST0,ST1
        _emit 0xf1
        mov dword ptr [esp + 0x14], ecx
        fchs
        fstp dword ptr [esp + 0xb4]
        fstp st(0)
        fld dword ptr [esp + 0x20]
        fmul dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp]
        mov eax, 0x53c9f0  // sqrt_guarded_53c9f0
        call eax
        fld dword ptr [esp + 0x14]
        _emit 0xd8  // FDIV ST0,ST1
        _emit 0xf1
        mov dword ptr [esp + 0xb8], esi
        fld dword ptr [esp + 0x20]
        _emit 0xd8  // FDIV ST0,ST2
        _emit 0xf2
        mov edx, dword ptr [ebx + 0x28]
        fchs
        fstp dword ptr [esp + 0xbc]
        mov dword ptr [esp + 0x14], edx
        fstp dword ptr [esp + 0xc0]
        fstp st(0)
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp]
        mov eax, 0x53c9f0  // sqrt_guarded_53c9f0
        call eax
        fld dword ptr [esp + 0x14]
        _emit 0xd8  // FDIV ST0,ST1
        _emit 0xf1
        mov eax, dword ptr [edi + 0x58]
        mov dword ptr [esp + 0x1c], esi
        and eax, 0xff
        mov dword ptr [esp + 0xc4], esi
        mov dword ptr [esp + 0x18], eax
        fchs
        fld dword ptr [esp + 0x20]
        _emit 0xd8  // FDIV ST0,ST2
        _emit 0xf2
        fstp dword ptr [esp + 0xc8]
        fstp dword ptr [esp + 0xcc]
        fstp st(0)
        fild qword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c9c8]
        fstp dword ptr [esp + 0x14]
        mov ecx, dword ptr [esp + 0x14]
        push ecx
        mov eax, 0x53c9f0  // sqrt_guarded_53c9f0
        call eax
        fmul dword ptr ds:[0x55c314]
        mov eax, 0x54dd50  // __ftol
        call eax
        mov edx, dword ptr [edi + 0x58]
        mov dword ptr [esp + 0x20], esi
        shr edx, 0x8
        and edx, 0xff
        mov dword ptr [esp + 0x84], eax
        mov dword ptr [esp + 0x1c], edx
        fild qword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c9c8]
        fstp dword ptr [esp + 0x18]
        mov eax, dword ptr [esp + 0x18]
        push eax
        mov eax, 0x53c9f0  // sqrt_guarded_53c9f0
        call eax
        fmul dword ptr ds:[0x55c314]
        mov eax, 0x54dd50  // __ftol
        call eax
        mov ecx, dword ptr [esp + 0x88]
        mov dword ptr [esp + 0x24], esi
        shl eax, 0x8
        or ecx, eax
        mov dword ptr [esp + 0x88], ecx
        mov ecx, dword ptr [edi + 0x58]
        shr ecx, 0x10
        and ecx, 0xff
        mov dword ptr [esp + 0x20], ecx
        fild qword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c9c8]
        fstp dword ptr [esp + 0x1c]
        mov edx, dword ptr [esp + 0x1c]
        push edx
        mov eax, 0x53c9f0  // sqrt_guarded_53c9f0
        call eax
        fmul dword ptr ds:[0x55c314]
        mov eax, 0x54dd50  // __ftol
        call eax
        mov esi, dword ptr [esp + 0x8c]
        shl eax, 0x10
        or esi, eax
        lea eax, [esp + 0x34]
        push eax
        push edi
        mov dword ptr [esp + 0x94], esi
        call dword ptr [ebp + 0x74]
        add esp, 0x18
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xec
        ret
    }
}
RE_HOOK(0x534d80, view_driver_call_74_534d80, "81 ec ec 00 00 00 53 55 56 57");

// Benannten Knoten aus der INI-Datei (Pfad über 0x533c60 aus dir) laden: Abschnitte nach Format 0x560c3c (0, 1, ...),
// Schlüssel 0x560c38 mit Name in Anführungszeichen und zwei Zahlen; beim Abschnitt mit diesem Namen == name (ohne
// Groß/Klein) Knoten über 0x539e00 anlegen und je Schlüssel nach Format 0x5ad028 (0, 1, ...) einen Unterknoten
// (0x539e90) mit 12 Zahlen (+0x08..+0x2c, zwei Werte ungenutzt, +0x30 = 0) und bei with_text == 1 dem Text nach +0x34.
// Arbeitsverzeichnis wird gesetzt und wiederhergestellt. Rückgabe: der Knoten, sonst 0.
// FUNCTION: STTA 0x53a460
void* __cdecl named_node_load_ini_53a460(const char* dir, const char* name, int with_text) {
    char ini[0x105] = {};
    char sect[0x104];
    char key[0x64];
    char line[0x400];
    char nm[0x400];
    char text[0x400];
    working_dir_copy_533c60(ini, nullptr, static_cast<int>(reinterpret_cast<uintptr_t>(dir)));
    copy_working_dir_533cd0();
    set_working_directory(dir);
    const char* const def = str_w161(0x5b188c);
    int i = 0;
    crt_sprintf(sect, str_w161(0x560c3c), 0);
    void* node = nullptr;
    if (get_private_profile_string_a(sect, str_w161(0x560c38), def, line, 0x400, ini)) {
        for (;;) {
            int a = 0;
            int b = 0;
            if (crt_sscanf_54d6d9(line, str_w161(0x560c28), nm, &a, &b) != 3) break;
            if (strcmpi_crt(name, nm) == 0) {
                node = named_node_add_539e00(nullptr, nm, a, b);
                if (node) {
                    int j = 0;
                    crt_sprintf(key, str_w161(0x5ad028), 0);
                    if (get_private_profile_string_a(sect, key, def, line, 0x400, ini)) {
                        for (;;) {
                            int v[12] = {};
                            if (crt_sscanf_54d6d9(line, str_w161(0x5acffc), text, &v[0], &v[1], &v[2], &v[3], &v[4],
                                                  &v[5], &v[6], &v[7], &v[8], &v[9], &v[10], &v[11]) != 13)
                                break;
                            const int len = with_text == 1 ? static_cast<int>(strlen(text)) : 0;
                            uint8_t* const n = static_cast<uint8_t*>(list_58_new_node_539e90(node, len));
                            if (n) {
                                at<int>(n, 0x08) = v[1];
                                at<int>(n, 0x0c) = v[2];
                                at<int>(n, 0x10) = v[3];
                                at<int>(n, 0x14) = v[4];
                                at<int>(n, 0x18) = v[5];
                                at<int>(n, 0x20) = v[8];
                                at<int>(n, 0x24) = v[9];
                                at<int>(n, 0x28) = v[10];
                                at<int>(n, 0x2c) = v[11];
                                at<int>(n, 0x1c) = v[0];
                                at<int>(n, 0x30) = 0;
                                if (with_text == 1) strcpy(reinterpret_cast<char*>(n + 0x34), text);
                            }
                            ++j;
                            crt_sprintf(key, str_w161(0x5ad028), j);
                            if (!get_private_profile_string_a(sect, key, def, line, 0x400, ini)) break;
                        }
                    }
                }
                break;
            }
            ++i;
            crt_sprintf(sect, str_w161(0x560c3c), i);
            if (!get_private_profile_string_a(sect, str_w161(0x560c38), def, line, 0x400, ini)) break;
        }
    }
    workdir_restore();
    return node;
}
RE_HOOK(0x53a460, named_node_load_ini_53a460, "81 ec 2c 07 00 00 53 55 56");

// Bild e (Breite +0x14, Höhe +0x18, Texturbereich +0x20..+0x2c) um pos zentriert (plus view +0x20/+0x10 und
// +0x24/+0x14), mit scale[0]/scale[1] skaliert, am Rechteck clip (x0, y0, x1, y1) beschneiden (Texturkoordinaten
// anteilig, ohne Teilung bei Breite/Höhe 0) und als Viereck (4 Ecken, Farbe a4, a5, e+0x30) über die Treiberfunktion
// +0xec von view+0x50 abgeben. Liegt das Bild ganz außerhalb (Vergleiche wie im Original, NaN zählt als innen),
// passiert nichts. 1:1 aus dem Maschinencode, weil die Vergleiche die ungerundeten x87-Zwischenwerte nutzen.
// FUNCTION: STTA 0x53b920
__declspec(naked) int __cdecl sprite_quad_clipped_xy_scaled_53b920(void*, void*, const float*, u32, u32, const float*,
                                                                   const float*) {
    __asm {
        sub esp, 0xa0
        mov ecx, dword ptr [esp + 0xa8]
        push esi
        mov esi, dword ptr [esp + 0xa8]
        push edi
        mov eax, dword ptr [ecx + 0x14]
        mov edi, dword ptr [esp + 0xb4]
        mov dword ptr [esp + 0x14], eax
        cdq
        sub eax, edx
        sar eax, 1
        mov dword ptr [esp + 0x8], eax
        mov eax, dword ptr [ecx + 0x18]
        fild dword ptr [esp + 0x8]
        mov dword ptr [esp + 0x20], eax
        cdq
        fsubr dword ptr [edi]
        sub eax, edx
        mov edx, dword ptr [ecx + 0x24]
        sar eax, 1
        fadd dword ptr [esi + 0x20]
        mov dword ptr [esp + 0x8], eax
        mov eax, dword ptr [esp + 0xc0]
        mov dword ptr [esp + 0x28], edx
        mov edx, dword ptr [esp + 0xc4]
        fadd dword ptr [esi + 0x10]
        fstp dword ptr [esp + 0x18]
        fild dword ptr [esp + 0x8]
        fsubr dword ptr [edi + 0x4]
        fadd dword ptr [esi + 0x24]
        fadd dword ptr [esi + 0x14]
        fstp dword ptr [esp + 0x1c]
        fild dword ptr [esp + 0x14]
        fmul dword ptr [eax]
        fstp dword ptr [esp + 0xc]
        fild dword ptr [esp + 0x20]
        fmul dword ptr [eax + 0x4]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [ecx + 0x28]
        fmul dword ptr [eax]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [ecx + 0x2c]
        fmul dword ptr [eax + 0x4]
        mov eax, dword ptr [ecx + 0x20]
        mov dword ptr [esp + 0x34], eax
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [ecx + 0x20]
        fstp dword ptr [esp + 0x8]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [ecx + 0x24]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x18]
        fcomp dword ptr [edx + 0x8]
        fnstsw ax
        test ah, 0x41
        jz done
        fld dword ptr [esp + 0xc]
        fadd dword ptr [esp + 0x18]
        fst dword ptr [esp + 0x24]
        fcomp dword ptr [edx]
        fnstsw ax
        test ah, 0x1
        jnz done
        fld dword ptr [esp + 0x1c]
        fcomp dword ptr [edx + 0xc]
        fnstsw ax
        test ah, 0x41
        jz done
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x1c]
        fst dword ptr [esp + 0x20]
        fcomp dword ptr [edx + 0x4]
        fnstsw ax
        test ah, 0x1
        jnz done
        fld dword ptr [esp + 0x18]
        fcomp dword ptr [edx]
        fnstsw ax
        test ah, 0x1
        jz left_inside
        fld dword ptr [esp + 0xc]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jz left_cut
        mov eax, dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x4c], eax
        mov eax, dword ptr [edx]
        jmp left_done
    left_cut:
        fld dword ptr [edx]
        fsub dword ptr [esp + 0x18]
        mov eax, dword ptr [edx]
        fmul dword ptr [esp + 0x14]
        fdiv dword ptr [esp + 0xc]
        fadd dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x4c]
        jmp left_done
    left_inside:
        mov eax, dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x4c], eax
        mov eax, dword ptr [esp + 0x18]
    left_done:
        fld dword ptr [esp + 0x1c]
        fcomp dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x40], eax
        fnstsw ax
        test ah, 0x1
        jz top_inside
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jz top_cut
        fld dword ptr [esp + 0x28]
        mov eax, dword ptr [edx + 0x4]
        fst dword ptr [esp + 0x50]
        jmp top_done
    top_cut:
        fld dword ptr [edx + 0x4]
        fsub dword ptr [esp + 0x1c]
        mov eax, dword ptr [edx + 0x4]
        fmul dword ptr [esp + 0x2c]
        fdiv dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x28]
        fst dword ptr [esp + 0x50]
        jmp top_done
    top_inside:
        fld dword ptr [esp + 0x28]
        mov eax, dword ptr [esp + 0x1c]
        fst dword ptr [esp + 0x50]
    top_done:
        fld dword ptr [esp + 0x20]
        fcomp dword ptr [edx + 0xc]
        mov dword ptr [esp + 0x44], eax
        mov eax, dword ptr [esp + 0xb8]
        mov dword ptr [esp + 0x48], eax
        mov eax, dword ptr [esp + 0x4c]
        mov edi, dword ptr [esp + 0xbc]
        mov dword ptr [esp + 0x68], eax
        mov eax, dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x3c], edi
        mov dword ptr [esp + 0x5c], eax
        fnstsw ax
        test ah, 0x41
        jnz bottom_inside
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jz bottom_cut
        fld dword ptr [esp + 0x30]
        mov eax, dword ptr [edx + 0xc]
        fst dword ptr [esp + 0x6c]
        jmp bottom_done
    bottom_cut:
        fld dword ptr [esp + 0x20]
        fsub dword ptr [edx + 0xc]
        mov eax, dword ptr [edx + 0xc]
        fmul dword ptr [esp + 0x2c]
        fdiv dword ptr [esp + 0x10]
        fsubr dword ptr [esp + 0x30]
        fst dword ptr [esp + 0x6c]
        jmp bottom_done
    bottom_inside:
        fld dword ptr [esp + 0x30]
        mov eax, dword ptr [esp + 0x20]
        fst dword ptr [esp + 0x6c]
    bottom_done:
        fld dword ptr [esp + 0x24]
        fcomp dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x60], eax
        mov eax, dword ptr [esp + 0xb8]
        mov dword ptr [esp + 0x64], eax
        mov dword ptr [esp + 0x58], edi
        fnstsw ax
        test ah, 0x41
        jnz right_inside
        fld dword ptr [esp + 0xc]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jz right_cut
        fld dword ptr [esp + 0x8]
        mov edx, dword ptr [edx + 0x8]
        fst dword ptr [esp + 0x84]
        mov dword ptr [esp + 0x78], edx
        jmp right_done
    right_cut:
        fld dword ptr [esp + 0x24]
        fsub dword ptr [edx + 0x8]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x78], edx
        fmul dword ptr [esp + 0x14]
        fdiv dword ptr [esp + 0xc]
        fsubr dword ptr [esp + 0x8]
        fst dword ptr [esp + 0x84]
        jmp right_done
    right_inside:
        fld dword ptr [esp + 0x8]
        mov eax, dword ptr [esp + 0x24]
        fst dword ptr [esp + 0x84]
        mov dword ptr [esp + 0x78], eax
    right_done:
        mov edx, dword ptr [esp + 0x60]
        mov eax, dword ptr [esp + 0xb8]
        mov esi, dword ptr [esi + 0x50]
        mov dword ptr [esp + 0x7c], edx
        mov edx, dword ptr [esp + 0x78]
        mov dword ptr [esp + 0x80], eax
        mov eax, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x94], edx
        mov edx, dword ptr [esp + 0xb8]
        mov dword ptr [esp + 0x74], edi
        fxch st(1)
        fstp dword ptr [esp + 0x88]
        mov dword ptr [esp + 0x98], eax
        mov dword ptr [esp + 0x9c], edx
        fstp dword ptr [esp + 0xa0]
        mov dword ptr [esp + 0x90], edi
        fstp dword ptr [esp + 0xa4]
        mov eax, dword ptr [esi + 0x74]
        mov edx, dword ptr [eax + 0x8]
        mov eax, dword ptr [ecx + 0x30]
        push eax
        push 0x1
        lea ecx, [esp + 0x40]
        push 0x4
        push ecx
        push esi
        call dword ptr [edx + 0xec]
        add esp, 0x14
    done:
        pop edi
        pop esi
        add esp, 0xa0
        ret
    }
}
RE_HOOK(0x53b920, sprite_quad_clipped_xy_scaled_53b920, "81 ec a0 00 00 00");

// Spur eines Teils (bone[0]) zur Zeit der beiden Kanäle bone[1]/bone[2] (obj+0xe0, je 0x14 Byte, aktiv mit Bit 0 von
// +0x10, Zeit +8) abtasten: Schlüsselindex bone[3]/bone[4] nachführen, Position zwischen zwei Schlüsseln linear (mal
// Maßstab der Objektart +0x58) nach bone+0x1c, Drehung über quat_nlerp_53cde0 nach bone+0x28 (bone+0x38 bekommt dabei
// das Wort 0x03f80000 wie im Original), vor dem ersten bzw. ab dem letzten Schlüssel dessen Werte (bone+0x38 = 1.0).
// Mit add: Versatz addieren, Drehung mal add+0xc, bone+0x38 mal add+0x1c. Mit override: 8 Wörter nach bone+0x1c
// kopieren. Teile mit Bit 1 im Eintrag
// (+0x28, je 0x7c Byte) bleiben unverändert. Rückgabe wie EAX im Original.
// FUNCTION: STTA 0x53f5d0
int __cdecl anim_track_sample_53f5d0(uint8_t* obj, u32* bone, const float* add, const u32* override_) {
    uint8_t* const type = g_spw_types + at<int>(obj, 0x14) * 0x60;
    const float scale = at<float>(type, 0x58);
    uint8_t* const parts = at<uint8_t*>(at<uint8_t*>(type, 0x28), 0xc);
    if (parts[bone[0] * 0x7c + 0x28] & 2) return static_cast<int>(bone[0]);
    if (override_) {
        memcpy(bone + 7, override_, 0x20);
        return static_cast<int>(bone[0]);
    }
    u32 last = 0xffffffff;
    float* const pos = reinterpret_cast<float*>(bone + 7);
    float* const rot = reinterpret_cast<float*>(bone + 10);
    for (u32 k = 0; k < 2; ++k) {
        const u32 idx = k == 0 ? bone[1] : bone[2];
        u32* const cur = k == 0 ? bone + 3 : bone + 4;
        if (idx == 0xffffffff || idx == last) continue;
        uint8_t* const ch = at<uint8_t*>(obj, 0xe0) + idx * 0x14;
        if (!(ch[0x10] & 1)) continue;
        const float time = at<float>(ch, 8);
        u32* const track = reinterpret_cast<u32*>(at<uint8_t*>(*at<uint8_t**>(ch, 4), 0x20) + bone[0] * 8);
        if (*cur >= track[0]) *cur = 0;
        last = idx;
        const u32 last_key = track[0] - 1;
        const u32* const keys = reinterpret_cast<const u32*>(static_cast<uintptr_t>(track[1]));
        if (!keys) continue;
        const float* rk = rot_key_w161(keys[*cur]);
        const float* pk = pos_key_w161(keys[*cur]);
        if (!(time >= rk[4])) {
            *cur = 0;
            rk = rot_key_w161(keys[0]);
            pk = pos_key_w161(keys[0]);
        }
        const u32 count = track[0];
        if (count < 2) {
            if (count == 0) continue;
        } else {
            const float* const rl = rot_key_w161(keys[last_key]);
            const float* const pl = pos_key_w161(keys[last_key]);
            if (time >= rl[4]) {
                *cur = last_key;
                rk = rl;
                pk = pl;
            } else {
                const float* rn = rot_key_w161(keys[*cur + 1]);
                const float* pn = pos_key_w161(keys[*cur + 1]);
                while (time >= rn[4]) {
                    ++*cur;
                    pk = pn;
                    rk = rn;
                    rn = rot_key_w161(keys[*cur + 1]);
                    pn = pos_key_w161(keys[*cur + 1]);
                }
                const float t = x87_sub_mul_w161(time, rk[4], rk[5]);
                bone[14] = 0x03f80000;
                pos[2] = x87_lerp_scale_w161(pk[2], pn[2], t, scale);
                pos[1] = x87_lerp_scale_w161(pk[1], pn[1], t, scale);
                pos[0] = x87_lerp_scale_w161(pk[0], pn[0], t, scale);
                quat_nlerp_53cde0(rk, const_cast<float*>(rn), rot, t);
                continue;
            }
        }
        memcpy(rot, rk, 0x10);
        pos[0] = scale * pk[0];
        pos[1] = scale * pk[1];
        bone[14] = 0x3f800000;
        pos[2] = scale * pk[2];
    }
    if (!add) return 2;
    pos[0] = pos[0] + add[0];
    pos[1] = add[1] + pos[1];
    pos[2] = add[2] + pos[2];
    quat_mul_53cef0(rot, add + 3, rot);
    reinterpret_cast<float*>(bone)[14] = add[7] * reinterpret_cast<float*>(bone)[14];
    return static_cast<int>(
        reinterpret_cast<uintptr_t>(rot));  // EAX bleibt bone+0x28 (quat_mul_53cef0 lässt EAX unberührt)
}
RE_HOOK(0x53f5d0, anim_track_sample_53f5d0, "55 8b ec 83 ec 24 8b 45 08");

// ---- Welle 17, Paket 7

namespace {
auto& get_private_profile_int_a = re::global<UINT(__stdcall*)(const char*, const char*, INT, const char*)>(0x55c0a8);
// Listen der Tessellierung 0x53db10: je Eintrag Zeiger auf Ecke und auf 4 Farb-Floats, dazu Farb- und Eckenspeicher.
uint8_t& g_clip_list_a_863100 = re::global<uint8_t>(0x863100);
uint8_t& g_clip_list_b_862900 = re::global<uint8_t>(0x862900);
float& g_clip_colors_863900 = re::global<float>(0x863900);
uint8_t& g_clip_verts_864920 = re::global<uint8_t>(0x864920);

// SPPD_*-Name (Adresse des Strings) und Platz in der Treibertabelle von 0x5351e0, in der Reihenfolge der
// GetProcAddress-Aufrufe.
struct SppdImport_w177 {
    uint32_t name;
    uint8_t slot;
};
constexpr SppdImport_w177 k_sppd_imports_w177[] = {
    {0x5acf6c, 6},  {0x5acf60, 7},  {0x5acf50, 8},  {0x5acf3c, 9},  {0x5acf28, 10}, {0x5acf10, 11}, {0x5acefc, 12},
    {0x5acee0, 13}, {0x5aced0, 14}, {0x5acec0, 15}, {0x5aceb4, 16}, {0x5acea4, 17}, {0x5ace94, 18}, {0x5ace84, 19},
    {0x5ace74, 20}, {0x5ace64, 21}, {0x5ace50, 22}, {0x560254, 23}, {0x5ace38, 24}, {0x5ace2c, 25}, {0x5ace20, 26},
    {0x5ace08, 27}, {0x5acdf4, 28}, {0x5acde0, 29}, {0x5acdcc, 30}, {0x5acdb8, 31}, {0x5acd94, 32}, {0x5acd74, 33},
    {0x5acd58, 34}, {0x5acd3c, 35}, {0x5acd24, 53}, {0x5acd04, 60}, {0x5accf4, 57}, {0x5acce0, 58}, {0x5accc0, 59},
    {0x5acca4, 54}, {0x5acc88, 55}, {0x5acc68, 56}, {0x5acc50, 36}, {0x5acc3c, 37}, {0x5acc2c, 61}, {0x5acc14, 62},
    {0x5acc00, 63}, {0x5acbec, 64}, {0x5acbcc, 65}, {0x5acba8, 38}, {0x5acb8c, 39}, {0x5acb7c, 40}, {0x5acb64, 41},
    {0x5acb4c, 42}, {0x5acb34, 43}, {0x5acb1c, 44}, {0x5acb04, 45}, {0x5acae8, 46}, {0x5acad0, 47}, {0x5acabc, 48},
    {0x5acaa8, 49}, {0x5aca94, 50}, {0x5aca80, 51}, {0x5aca60, 52},
};
static_assert(sizeof(k_sppd_imports_w177) / sizeof(k_sppd_imports_w177[0]) == 60);

int ptr_int_w177(const void* p) {
    return static_cast<int>(reinterpret_cast<uintptr_t>(p));
}

// Eintrag der Listen von 0x53db10.
struct ClipPair_w177 {
    uint8_t* vert;
    float* color;
};
}  // namespace

// Anzeige über die Treiber-DLL dll anlegen: 60 SPPD_*-Funktionen per GetProcAddress in eine Tabelle aus 0x42 Zeigern
// holen (Plätze 0 bis 5 bleiben 0), Speicherbedarf (SPPD_GetRequirements) und Startmodus (SPPD_GetDefaultMode, zwei
// Werte) abfragen, Block aus Heap 0x869f18 und Referenzblock 0x537910 anlegen (fehlt einer, den anderen freigeben, 0),
// Tabelle in den Block kopieren, Ansicht 0x535ab0 (Modus, SPPD_VPGet, SPPD_VPSet, Referenzblock) erzeugen, +0x70 = dll,
// zwei Einträge (0x534cd0 mit 0, 0x534d00 mit 0x80000000) einsortieren und SPPD_Create(ansicht, wnd) rufen. Rückgabe:
// die Ansicht, wenn Create 1 liefert, sonst 0.
// FUNCTION: STTA 0x5351e0
void* __cdecl display_create_5351e0(HWND wnd, HMODULE dll) {
    void* table[0x42];
    uint32_t mode[5];
    for (const SppdImport_w177& e : k_sppd_imports_w177)
        table[e.slot] = reinterpret_cast<void*>(GetProcAddress(dll, str_w161(e.name)));
    for (int i = 0; i < 6; ++i) table[i] = nullptr;
    const int size = reinterpret_cast<int(__cdecl*)()>(table[27])();
    reinterpret_cast<void(__cdecl*)(uint32_t*)>(table[28])(mode);
    void* block = heap_alloc(g_heap_869f18_w6, size);
    void* ref = ref_block_new_537910(block, size);
    if (!ref) {
        if (block) heap_free(block);
        return nullptr;
    }
    if (!block) {
        heap_free(ref);
        return nullptr;
    }
    memcpy(block, table, sizeof table);
    uint8_t* view = static_cast<uint8_t*>(view_create_535ab0(0, mode[0], mode[1], ptr_int_w177(table[25]),
                                                             ptr_int_w177(table[26]), static_cast<int*>(ref)));
    at<HMODULE>(view, 0x70) = dll;
    void* first = sorted_entry_add_40_535b80(view, 0x534cd0, 0, 0);
    void* second = sorted_entry_add_40_535b80(view, 0x534d00, static_cast<int>(0x80000000u), 0);
    if (!first || !second) return nullptr;
    const int r = reinterpret_cast<int(__cdecl*)(void*, HWND)>(table[6])(view, wnd);
    return r == 1 ? view : nullptr;
}
RE_HOOK(0x5351e0, display_create_5351e0, "81 ec 1c 01 00 00 53");

// Objektbeschreibung aus der INI-Datei (Pfad über 0x533c60 aus path) für owner laden. Treiberfunktion +0x88 von
// [[owner+0x74]+8] vorher mit 0 aufrufen (Rückgabe merken), Arbeitsverzeichnis setzen, Block 0x539c10(owner) anlegen.
// Dann Abschnitte nach Format 0x5ad034 (0, 1, ...): Text 0x5ad030 (Pfad über 0x533c60) und Zahl 0x5ad02c (Vorgabe -1)
// als Eintrag 0x539d80. Danach Abschnitte nach Format 0x560c3c: Schlüssel 0x560c38 mit Name und zwei Zahlen ergibt
// einen Knoten 0x539e00, je Schlüssel nach 0x5ad028 (0, 1, ...) einen Unterknoten 0x539e90 mit 12 Zahlen (+0x08..+0x2c,
// zwei ungenutzt, +0x30 = Feld +8 des Eintrags 0x539d40 zur ersten Zahl oder 0) und bei with_text == 1 dem Namen nach
// +0x34. Zum Schluss Verzeichnis zurück und die Treiberfunktion des Blockbesitzers mit dem gemerkten Wert. Rückgabe:
// der Block. Wie im Original wird der Block am Ende auch dann gelesen, wenn 0x539c10 0 lieferte.
// FUNCTION: STTA 0x53a030
uint8_t* __cdecl fn_53a030(const char* path, u32 owner, u32 with_text) {
    using DrvFn = u32(__cdecl*)(u32);
    char sect[0x104];
    char key[0x64];
    char ini[0x105] = {};
    char nm[0x40];
    char val[0x104];
    char line[0x400];
    char text[0x40];
    uint8_t* obj = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(owner));
    const u32 saved = at<DrvFn>(at<uint8_t*>(at<uint8_t*>(obj, 0x74), 8), 0x88)(0);
    working_dir_copy_533c60(ini, nullptr, ptr_int_w177(path));
    copy_working_dir_533cd0();
    set_working_directory(path);
    uint8_t* const list = static_cast<uint8_t*>(block_with_two_lists_539c10(static_cast<int>(owner)));
    const char* const def = str_w161(0x5b188c);
    if (list) {
        int i = 0;
        crt_sprintf(sect, str_w161(0x5ad034), 0);
        while (get_private_profile_string_a(sect, str_w161(0x5ad030), def, val, 0x104, ini)) {
            const UINT value = get_private_profile_int_a(sect, str_w161(0x5ad02c), -1, ini);
            char* const name = working_dir_copy_533c60(nullptr, nullptr, ptr_int_w177(val));
            owner_entry_add_539d80(list, static_cast<int>(value), ptr_int_w177(name));
            ++i;
            crt_sprintf(sect, str_w161(0x5ad034), i);
        }
        int s = 0;
        crt_sprintf(sect, str_w161(0x560c3c), 0);
        while (get_private_profile_string_a(sect, str_w161(0x560c38), def, line, 0x400, ini)) {
            int a = 0;
            int b = 0;
            if (crt_sscanf_54d6d9(line, str_w161(0x560c28), nm, &a, &b) != 3) break;
            void* const node = named_node_add_539e00(list, nm, a, b);
            if (!node) break;
            int j = 0;
            crt_sprintf(key, str_w161(0x5ad028), 0);
            if (get_private_profile_string_a(sect, key, def, line, 0x400, ini)) {
                for (;;) {
                    int v[12] = {};
                    if (crt_sscanf_54d6d9(line, str_w161(0x5acffc), text, &v[0], &v[1], &v[2], &v[3], &v[4], &v[5],
                                          &v[6], &v[7], &v[8], &v[9], &v[10], &v[11]) != 13)
                        break;
                    const int len = with_text == 1 ? static_cast<int>(strlen(text)) : 0;
                    uint8_t* const n = static_cast<uint8_t*>(list_58_new_node_539e90(node, len));
                    if (n) {
                        at<int>(n, 0x08) = v[1];
                        at<int>(n, 0x0c) = v[2];
                        at<int>(n, 0x10) = v[3];
                        at<int>(n, 0x14) = v[4];
                        at<int>(n, 0x18) = v[5];
                        at<int>(n, 0x20) = v[8];
                        at<int>(n, 0x24) = v[9];
                        at<int>(n, 0x28) = v[10];
                        at<int>(n, 0x2c) = v[11];
                        at<int>(n, 0x1c) = v[0];
                        at<int>(n, 0x30) = 0;
                        void* const f = list_c_find_c_539d40(list, v[0]);
                        if (f) at<int>(n, 0x30) = at<int>(f, 8);
                        if (with_text == 1) strcpy(reinterpret_cast<char*>(n + 0x34), text);
                    }
                    ++j;
                    crt_sprintf(key, str_w161(0x5ad028), j);
                    if (!get_private_profile_string_a(sect, key, def, line, 0x400, ini)) break;
                }
            }
            ++s;
            crt_sprintf(sect, str_w161(0x560c3c), s);
        }
    }
    workdir_restore();
    uint8_t* const own = at<uint8_t*>(list, 0);
    at<DrvFn>(at<uint8_t*>(at<uint8_t*>(own, 0x74), 8), 0x88)(saved);
    return list;
}
RE_HOOK(0x53a030, fn_53a030, "81 ec 3c 08 00 00 53 55 56");

// Polygon (count Ecken ab verts, Abstand uv_count * 8 + 0x14: +4 Farbe RGBA, +8/+0xc/+0x10 Position, ab +0x14 uv_count
// Paare) gegen die Kanten des Begrenzungspolygons boundary (planes Punkte, höchstens 10, sonst Fehler 0x5ad08c und 0)
// beschneiden. Farben als Floats (Bytes 6, 5, 4 mal rgb_scale, Byte 7 mal alpha_scale), Ecken abwechselnd in den Listen
// 0x863100/0x862900; neue Schnittecken in 0x864920, ihre Farben in 0x863900 (bei flags & 1 interpoliert, sonst die der
// vorigen Ecke). Am Ende die Farben über 0x53c640 zurück in die Ecken packen. *count = neue Eckenzahl, Rückgabe: die
// Liste. Innen heißt Abstand > g_volume_min (NaN zählt als außen).
// FUNCTION: STTA 0x53db10
void* __cdecl tessellate_clip_53db10(uint8_t* verts, int uv_count, uint32_t* count, float** boundary, uint32_t planes,
                                     uint32_t flags, float rgb_scale, float alpha_scale) {
    if (planes > 10) {
        bt_fatal(str_w161(0x5ad08c), planes, 10);
        return nullptr;
    }
    const int stride = uv_count * 8 + 0x14;
    uint32_t n = *count;
    ClipPair_w177* cur = reinterpret_cast<ClipPair_w177*>(&g_clip_list_a_863100);
    ClipPair_w177* dst = reinterpret_cast<ClipPair_w177*>(&g_clip_list_b_862900);
    float* color = &g_clip_colors_863900;
    uint8_t* out = &g_clip_verts_864920;
    uint8_t* v = verts;
    for (uint32_t k = 0; k < n; ++k) {
        cur[k].vert = v;
        cur[k].color = color;
        color[0] = static_cast<float>(v[6]) * rgb_scale;
        color[1] = static_cast<float>(cur[k].vert[5]) * rgb_scale;
        color[2] = static_cast<float>(cur[k].vert[4]) * rgb_scale;
        color[3] = static_cast<float>(cur[k].vert[7]) * alpha_scale;
        color += 4;
        v += stride;
    }
    float edge[10][3];
    for (uint32_t i = 0; i < planes; ++i) {
        const float* a = boundary[i];
        const float* b = boundary[i == 0 ? planes - 1 : i - 1];
        edge[i][0] = a[0] - b[0];
        edge[i][1] = a[1] - b[1];
    }
    for (uint32_t i = 0; i < planes; ++i) {
        const float dx = edge[i][0];
        const float dy = edge[i][1];
        uint32_t m = 0;
        ClipPair_w177* o = dst;
        for (uint32_t j = 0; j < n; ++j) {
            const ClipPair_w177 prev = cur[j == 0 ? n - 1 : j - 1];
            const ClipPair_w177 c = cur[j];
            const float* p = boundary[i == 0 ? planes - 1 : i - 1];
            const float px = at<float>(prev.vert, 8);
            const float py = at<float>(prev.vert, 0xc);
            const float s1 = (py - p[1]) * dx - dy * (px - p[0]);
            const float s2 = (at<float>(c.vert, 0xc) - py) * dx - dy * (at<float>(c.vert, 8) - px);
            const int sel = ((s2 + s1) > g_volume_min ? 2 : 0) | (s1 > g_volume_min ? 1 : 0);
            if (sel == 3) {
                *o++ = c;
                ++m;
                continue;
            }
            if (sel == 0) continue;
            o->vert = out;
            o->color = color;
            if (sel == 2) {
                ++o;
                ++m;
                *o = c;
            }
            ++o;
            ++m;
            const float t = -(s1 / s2);
            at<float>(out, 8) = (at<float>(c.vert, 8) - at<float>(prev.vert, 8)) * t + at<float>(prev.vert, 8);
            at<float>(out, 0xc) = (at<float>(c.vert, 0xc) - at<float>(prev.vert, 0xc)) * t + at<float>(prev.vert, 0xc);
            at<float>(out, 0x10) =
                (at<float>(c.vert, 0x10) - at<float>(prev.vert, 0x10)) * t + at<float>(prev.vert, 0x10);
            if (flags & 1) {
                for (int k = 0; k < 4; ++k) color[k] = (c.color[k] - prev.color[k]) * t + prev.color[k];
            } else {
                memcpy(color, prev.color, 16);
            }
            for (int k = 0; k < uv_count; ++k) {
                const int off = 0x14 + k * 8;
                at<float>(out, off) =
                    (at<float>(c.vert, off) - at<float>(prev.vert, off)) * t + at<float>(prev.vert, off);
                at<float>(out, off + 4) =
                    (at<float>(c.vert, off + 4) - at<float>(prev.vert, off + 4)) * t + at<float>(prev.vert, off + 4);
            }
            out += stride;
            color += 4;
        }
        ClipPair_w177* const swap = cur;
        cur = dst;
        dst = swap;
        n = m;
    }
    for (uint32_t k = 0; k < n; ++k)
        pack_floats_to_rgba_53c640(cur[k].color, reinterpret_cast<uint32_t*>(cur[k].vert + 4));
    *count = n;
    return cur;
}
RE_HOOK(0x53db10, tessellate_clip_53db10, "8b 54 24 14 81 ec b4 00 00 00");

// ---- Paket w18_4: große Funktionen aus 0x530000 bis 0x53ffff ----
namespace {
auto* const field60_one_53f960 = re::orig<void* __cdecl(void*)>(0x53f960);
}  // namespace

// SPW_CreateDynamicObjectData: Objekt a2 der Art type (< 700, Tabelle g_spw_types, Schritt 0x60) im Kontext a1
// anlegen: Felder aus der Art, Spurtabellen +0xe0/+0xe4, Listen +0xd4/+0xd8, Einhängen unter parent (+0xac) oder in
// a1+0x28. Arten 0x2ba/0x2bb ohne dynamische Daten (Rückgabe 1). Sonst 1 bzw. 0 nach Speicherfehler; wie im Original
// wird am Ende a2+0x14 auch bei a2 == 0 gelesen.
// FUNCTION: STTA 0x53faa0
int __cdecl spw_create_dynamic_object_data_53faa0(uint32_t a1, void* a2, uint32_t type, uint32_t parent, uint32_t a5,
                                                  uint32_t a6, uint32_t a7) {
    uint8_t* const o = static_cast<uint8_t*>(a2);
    uint8_t* const ctx = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(a1));
    const uint32_t* const init = reinterpret_cast<const uint32_t*>(static_cast<uintptr_t>(a6));
    const char* const err = reinterpret_cast<const char*>(0x5ad148);
    int ok = 1;
    if (a1 != 0 && type < 0x2bc && o != nullptr) {
        const int t = static_cast<int>(type) * 0x60;
        at<uint32_t>(o, 0xcc) = at<uint32_t>(g_spw_types + t, 0x44);
        at<uint32_t>(o, 0xc0) = at<uint32_t>(g_spw_types + t, 0x48);
        at<uint32_t>(o, 0xc4) = at<uint32_t>(g_spw_types + t, 0x4c);
        at<uint32_t>(o, 0xc8) = at<uint32_t>(g_spw_types + t, 0x50);
        if (type == 0x2bb || type == 0x2ba) {
            at<uint32_t>(o, 0x14) = type;
            at<uint32_t>(o, 0xa4) = parent;
            at<uint32_t>(o, 0xa8) = a5;
            field8_set_53bee0(o, static_cast<int>(a5));
            for (int i = 0; i < 8; ++i) at<uint32_t>(o, 0x18 + i * 4) = init[i];
            at<void*>(o, 0x10) = o;
            field60_one_53f960(o + 0x38);
            at<uint32_t>(o, 0xa0) = a7;
            at<int>(o, 0xd0) = 0;
            at<uint32_t>(o, 0xdc) = a1;
            ++at<int>(ctx, 0x10);
            at<int>(o, 0x110) = -1;
            at<uint32_t>(o, 0xc) = at<uint32_t>(g_spw_types + t, 0x38) | 0x10000000;
            list_init(o + 0xac);
            if (parent != 0)
                list_insert_sorted(reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(parent)) + 0xac, o);
            else
                list_push_front(ctx + 0x28, o);
            at<int>(o, 0xf0) = 0;
            at<int>(o, 0xf4) = 0;
            ++at<int>(g_spw_types + t, 0x54);
            at<uint32_t>(o, 0x120) = 0x53f5c0;  // engine_noop
            return 1;
        }
        int bad = 0;
        void* tr = heap_alloc_zero(g_dat_869d48, at<int>(g_spw_types + t, 0x24) * 0x4c);
        at<void*>(o, 0xe4) = tr;
        if (!tr) {
            bad = 1;
            bt_message(err);
        }
        void* nodes = heap_alloc_zero(g_dat_869d48, at<int>(g_spw_types + t, 0x1c) * 0x14);
        at<void*>(o, 0xe0) = nodes;
        if (!nodes) {
            bt_message(err);
            ok = 0;
            bt_message(err);
        } else if (bad) {
            ok = 0;
            bt_message(err);
        } else {
            at<uint32_t>(o, 0xa4) = parent;
            at<int>(o, 0x168) = 0;
            at<uint32_t>(o, 0x14) = type;
            at<uint32_t>(o, 0xa8) = a5;
            field8_set_53bee0(o, static_cast<int>(a5));
            for (int i = 0; i < 8; ++i) at<uint32_t>(o, 0x18 + i * 4) = init[i];
            at<void*>(o, 0x10) = o;
            field60_one_53f960(o + 0x38);
            at<uint32_t>(o, 0xa0) = a7;
            at<int>(o, 0xd0) = 0;
            at<uint32_t>(o, 0xdc) = a1;
            ++at<int>(ctx, 0x10);
            at<uint32_t>(o, 0xc) = at<uint32_t>(g_spw_types + t, 0x38);
            at<int>(o, 0x110) = -1;
            at<uint32_t>(o, 0x124) = 0x3e99999a;  // 0.3f
            at<int>(o, 0x11c) = 0;
            at<int>(o, 0x118) = 0;
            at<int>(o, 0x114) = 0;
            list_init(o + 0xac);
            for (int off = 0x128; off <= 0x144; off += 4) at<uint32_t>(o, off) = 0x437f0000;  // 255.0f
            uint32_t base24 = 0;
            for (uint32_t i = 0, so = 0; i < at<uint32_t>(g_spw_types + t, 0x1c); ++i, so += 0x14, base24 += 0x24) {
                at<void*>(at<uint8_t*>(o, 0xe0) + so, 4) =
                    heap_alloc_zero(g_dat_869d48, at<int>(g_spw_types + t, 0x20) << 2);
                if (at<int>(at<uint8_t*>(o, 0xe0) + so, 4) == 0) {
                    ok = 0;
                    continue;
                }
                for (uint32_t k = 0; k < at<uint32_t>(g_spw_types + t, 0x20); ++k) {
                    uint32_t* const slots = at<uint32_t*>(at<uint8_t*>(o, 0xe0) + so, 4);
                    if (k == 0)
                        slots[0] = at<uint32_t>(g_spw_types + t, 0x2c) + base24;
                    else
                        slots[k] = 0;
                }
                at<int>(at<uint8_t*>(o, 0xe0) + so, 8) = 0;
                at<uint32_t>(at<uint8_t*>(o, 0xe0) + so, 0xc) = 0x3f800000;  // 1.0f
                at<int>(at<uint8_t*>(o, 0xe0) + so, 0x10) = 1;
            }
            const uint32_t n = at<uint32_t>(g_spw_types + t, 0x1c);
            if (n == 0) {
                at<void*>(o, 0xd4) = nullptr;
                at<void*>(o, 0xd8) = nullptr;
            } else {
                at<void*>(o, 0xd8) = heap_alloc_zero(g_dat_869d48, static_cast<int>(n << 2));
                void* lists = heap_alloc_zero(g_dat_869d48, at<int>(g_spw_types + t, 0x1c) << 3);
                at<void*>(o, 0xd4) = lists;
                if (!lists || !at<void*>(o, 0xd8)) {
                    ok = 0;
                    bt_message(err);
                } else {
                    const uint32_t cnt = at<uint32_t>(g_spw_types + t, 0x1c);
                    for (uint32_t k = 0; k < cnt; ++k) {
                        list_init(at<uint8_t*>(o, 0xd4) + k * 8);
                        void* first = list_first(at<uint8_t*>(o, 0xd4) + k * 8);
                        at<void**>(o, 0xd8)[k] = first;
                    }
                }
            }
            for (uint32_t j = 0, jo = 0; j < at<uint32_t>(g_spw_types + t, 0x20); ++j, jo += 0x10) {
                uint32_t cnt = at<uint32_t>(at<uint8_t*>(g_spw_types + t, 0x28) + jo, 0);
                for (uint32_t dsto = 0, srco = 0; cnt != 0; --cnt, dsto += 0x4c, srco += 0x7c) {
                    uint8_t* const dst = at<uint8_t*>(o, 0xe4) + dsto;
                    uint8_t* const src = at<uint8_t*>(at<uint8_t*>(g_spw_types + t, 0x28) + jo, 0xc) + srco;
                    for (int i = 0; i < 8; ++i) at<uint32_t>(dst, 0x1c + i * 4) = at<uint32_t>(src, 0x44 + i * 4);
                    at<int>(dst, 0x40) = -1;
                    at<uint32_t>(dst, 0) = at<uint32_t>(src, 8);
                    const int ref = at<int>(src, 0x24);
                    uint8_t* link = nullptr;
                    if (ref != 0) {
                        const int first = at<int>(at<uint8_t*>(g_spw_types + t, 0x28) + jo, 0xc);
                        link = at<uint8_t*>(o, 0xe4) + ((ref - first) / 0x7c) * 0x4c;
                    }
                    at<uint8_t*>(dst, 0x3c) = link;
                }
            }
            if (parent != 0)
                list_insert_sorted(reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(parent)) + 0xac, o);
            else
                list_push_front(ctx + 0x28, o);
            if (at<uint32_t>(g_spw_types + t, 0x3c) < 1) {
                at<int>(o, 0xf0) = 0;
                at<int>(o, 0xf4) = 0;
            } else {
                bt_fatal(reinterpret_cast<const char*>(0x5ad110), g_spw_types + t + 8);
            }
            ++at<int>(g_spw_types + t, 0x54);
            at<uint32_t>(o, 0x120) = 0x53f5c0;  // engine_noop
        }
    }
    if (at<volatile int>(o, 0x14) == 0) {
        ok = 0;
        bt_message(err);
    }
    return ok;
}
RE_HOOK(0x53faa0, spw_create_dynamic_object_data_53faa0, "83 ec 08 8b 44 24 0c 53");
