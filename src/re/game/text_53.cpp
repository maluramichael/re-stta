// Nachbauten aus dem Adressbereich 0x530000 bis 0x53ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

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

// Legt einen Knoten (n + 0x35 Byte, aus dem Heap 0x869d34) an, initialisiert ihn und hängt ihn vorn in die Liste bei +0x58.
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

// Knoten aus seiner Liste nehmen, field8 neu setzen, in die sortierte Liste des Eigners (+0x48 -> +0x40, sonst +0x50 -> +0x48) einfügen; gibt altes +8 zurück.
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

// Neuer Zeitgeber (0x20 Byte) in g_timers_ms (0x869f48): +8 = a, +0x10/+0x14 = b, +0xc = c (Zähler, wird erhöht), +0x18 = d, +0x1c = e.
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
int __cdecl timers_ms_delete_by_key_5375b0(int key) { return timers_delete_by_key(g_timers_ms, key); }
RE_HOOK(0x5375b0, timers_ms_delete_by_key_5375b0, "a1 48 9f 86 00 53 56 50");

// Neuer Zeitgeber (0x20 Byte) in g_timers (0x869f2c): +8 = a, +0xc = c (Zähler, wird erhöht), +0x10/+0x14 = b, +0x18 = d.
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
int __cdecl timers_delete_by_key_537670(int key) { return timers_delete_by_key(g_timers, key); }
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

// Ruft fn(knoten, ctx) für alle Knoten der Liste und rekursiv ihrer Unterlisten (+0x18); bricht ab, wenn fn oder ein Unteraufruf nicht 1 liefert.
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

// Nachricht (0x1c Byte) in g_message_queue (0x869f20): +8 = a, +0xc = rc (Zähler, wird erhöht), +0x10/+0x14/+0x18 = c, d, e.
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

// Vierervektor normieren: Länge aus Summe der Quadrate (Start g_volume_min), > g_volume_min: auf Länge g_float_one skalieren, sonst alle 0.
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

// Ruft return_zero_53f4f0 auf das erste Element der Liste p+0x54, bis sie leer ist; ein Ergebnis 0 macht den Rückgabewert 0.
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

// Sucht in der Liste obj+0x58 den Knoten, dessen Name bei +0x34 (ohne Groß/Klein) name entspricht. *out_index = Position
// (oder -1), falls out_index != 0. Rückgabe: Knoten oder 0.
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

// Addiert die Konstante 0x5ad044 (Rundungstrick) auf vier Floats in[0..3], legt sie als in[2], in[1], in[0], in[3] in die
// Globals 0x5be610 bis 0x5be61c und packt deren unterste Bytes (Byte 0 = in[2], 1 = in[1], 2 = in[0], 3 = in[3]) in *out.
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
        _emit 0x8b // MOV EBP,ESP
        _emit 0xec
        _emit 0x53  // PUSH EBX
        _emit 0x8b // MOV EBX,dword ptr [EBP + 0x8]
        _emit 0x5d
        _emit 0x08
        _emit 0x8b // MOV ECX,dword ptr [EBP + 0xc]
        _emit 0x4d
        _emit 0x0c
        _emit 0x8b // MOV EDX,dword ptr [EBP + 0x10]
        _emit 0x55
        _emit 0x10
        _emit 0xd9 // FLD dword ptr [EBX]
        _emit 0x03
        _emit 0xd8 // FMUL dword ptr [ECX + 0xc]
        _emit 0x49
        _emit 0x0c
        _emit 0xd9 // FLD dword ptr [EBX]
        _emit 0x03
        _emit 0xd8 // FMUL dword ptr [ECX + 0x8]
        _emit 0x49
        _emit 0x08
        _emit 0xd9 // FLD dword ptr [EBX + 0x4]
        _emit 0x43
        _emit 0x04
        _emit 0xd8 // FMUL dword ptr [ECX + 0x8]
        _emit 0x49
        _emit 0x08
        _emit 0xd9 // FLD dword ptr [EBX + 0x4]
        _emit 0x43
        _emit 0x04
        _emit 0xd8 // FMUL dword ptr [ECX + 0xc]
        _emit 0x49
        _emit 0x0c
        _emit 0xd9 // FLD dword ptr [EBX + 0x8]
        _emit 0x43
        _emit 0x08
        _emit 0xd8 // FMUL dword ptr [ECX + 0x4]
        _emit 0x49
        _emit 0x04
        _emit 0xd9 // FLD dword ptr [EBX + 0x8]
        _emit 0x43
        _emit 0x08
        _emit 0xd8 // FMUL dword ptr [ECX]
        _emit 0x09
        _emit 0xd9 // FLD dword ptr [EBX + 0xc]
        _emit 0x43
        _emit 0x0c
        _emit 0xd8 // FMUL dword ptr [ECX]
        _emit 0x09
        _emit 0xd9 // FLD dword ptr [EBX + 0xc]
        _emit 0x43
        _emit 0x0c
        _emit 0xd8 // FMUL dword ptr [ECX + 0x4]
        _emit 0x49
        _emit 0x04
        _emit 0xd9 // FXCH ST3
        _emit 0xcb
        _emit 0xde // FSUBP ST7,ST0
        _emit 0xef
        _emit 0xde // FADDP ST4,ST0
        _emit 0xc4
        _emit 0xde // FSUBP ST4,ST0
        _emit 0xec
        _emit 0xde // FADDP
        _emit 0xc1
        _emit 0xd9 // FXCH
        _emit 0xc9
        _emit 0xde // FADDP ST3,ST0
        _emit 0xc3
        _emit 0xd9 // FLD dword ptr [EBX]
        _emit 0x03
        _emit 0xd8 // FMUL dword ptr [ECX + 0x4]
        _emit 0x49
        _emit 0x04
        _emit 0xd9 // FLD dword ptr [EBX + 0x4]
        _emit 0x43
        _emit 0x04
        _emit 0xd8 // FMUL dword ptr [ECX]
        _emit 0x09
        _emit 0xd9 // FLD dword ptr [EBX]
        _emit 0x03
        _emit 0xd8 // FMUL dword ptr [ECX]
        _emit 0x09
        _emit 0xd9 // FLD dword ptr [EBX + 0x4]
        _emit 0x43
        _emit 0x04
        _emit 0xd8 // FMUL dword ptr [ECX + 0x4]
        _emit 0x49
        _emit 0x04
        _emit 0xd9 // FXCH ST2
        _emit 0xca
        _emit 0xde // FSUBP ST3,ST0
        _emit 0xeb
        _emit 0xd9 // FLD dword ptr [EBX + 0x8]
        _emit 0x43
        _emit 0x08
        _emit 0xd8 // FMUL dword ptr [ECX + 0x8]
        _emit 0x49
        _emit 0x08
        _emit 0xd9 // FXCH
        _emit 0xc9
        _emit 0xde // FADDP ST2,ST0
        _emit 0xc2
        _emit 0xd9 // FLD dword ptr [EBX + 0xc]
        _emit 0x43
        _emit 0x0c
        _emit 0xd8 // FMUL dword ptr [ECX + 0xc]
        _emit 0x49
        _emit 0x0c
        _emit 0xd9 // FLD dword ptr [EBX + 0x8]
        _emit 0x43
        _emit 0x08
        _emit 0xd8 // FMUL dword ptr [ECX + 0xc]
        _emit 0x49
        _emit 0x0c
        _emit 0xd9 // FXCH ST2
        _emit 0xca
        _emit 0xde // FSUBP
        _emit 0xe9
        _emit 0xd9 // FXCH
        _emit 0xc9
        _emit 0xd9 // FLD dword ptr [EBX + 0xc]
        _emit 0x43
        _emit 0x0c
        _emit 0xd8 // FMUL dword ptr [ECX + 0x8]
        _emit 0x49
        _emit 0x08
        _emit 0xd9 // FXCH ST3
        _emit 0xcb
        _emit 0xde // FSUBP ST2,ST0
        _emit 0xea
        _emit 0xde // FADDP ST3,ST0
        _emit 0xc3
        _emit 0xd9 // FXCH
        _emit 0xc9
        _emit 0xde // FADDP ST2,ST0
        _emit 0xc2
        _emit 0xd9 // FXCH ST3
        _emit 0xcb
        _emit 0xde // FSUBP ST2,ST0
        _emit 0xea
        _emit 0xd9 // FXCH ST3
        _emit 0xcb
        _emit 0xd9 // FSTP dword ptr [EDX]
        _emit 0x1a
        _emit 0xd9 // FSTP dword ptr [EDX + 0x4]
        _emit 0x5a
        _emit 0x04
        _emit 0xd9 // FSTP dword ptr [EDX + 0xc]
        _emit 0x5a
        _emit 0x0c
        _emit 0xd9 // FSTP dword ptr [EDX + 0x8]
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

// Hängt den Knoten n aus seiner Liste aus, verschiebt alle Einträge seiner Unterliste (+8, Einträge liegen 8 Byte vor dem
// Listenknoten) an den Anfang der Liste bei (n->0x10)->0xe0 + 0x1dfc und fügt n hinten in die Liste (n->0x10) + 0xf8 ein.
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
int __cdecl return16_double_plus_48_532860() { return return_16_532850() * 2 + 0x48; }
RE_HOOK(0x532860, return16_double_plus_48_532860, "e8 eb ff ff ff 8d 44 00 48");

// Zähler +0x1900 des Matrixstapels auf 0, Matrix 0 (am Anfang) auf Einheitsmatrix. Gibt p zurück.
// FUNCTION: STTA 0x53c850
void* __cdecl matrix_stack_reset_53c850(uint8_t* p) {
    at(p, 0x1900) = 0;
    return matrix4_identity_53c600(p);
}
RE_HOOK(0x53c850, matrix_stack_reset_53c850, "8b 44 24 04 50");

// FUNCTION: STTA 0x530c90
int __cdecl input_dispatch_1714_530c90(void* a) { return input_dispatch(a, 0x1714, 0, 0); }
RE_HOOK(0x530c90, input_dispatch_1714_530c90, "8b 44 24 04 6a 00 6a 00");

// FUNCTION: STTA 0x530ce0
int __cdecl input_dispatch_1716_530ce0(void* a) { return input_dispatch(a, 0x1716, 0, 0); }
RE_HOOK(0x530ce0, input_dispatch_1716_530ce0, "8b 44 24 04 6a 00 6a 00");

// FUNCTION: STTA 0x530d00
int __cdecl input_dispatch_1718_530d00(void* a) { return input_dispatch(a, 0x1718, 0, 0); }
RE_HOOK(0x530d00, input_dispatch_1718_530d00, "8b 44 24 04 6a 00 6a 00");

// Byte idx&0xff der Tabelle bei +0x280 (nullerweitert).
// FUNCTION: STTA 0x533550
uint32_t __cdecl table280_byte_533550(void* p, uint32_t idx) { return at<uint8_t*>(p, 0x280)[idx & 0xff]; }
RE_HOOK(0x533550, table280_byte_533550, "8b 4c 24 04 8b 44 24 08");

// Wie timer_ms_add_5374d0 mit letztem Argument 0.
// FUNCTION: STTA 0x537530
void* __cdecl timer_ms_add_e0_537530(int a, int b, int* c, int d) { return timer_ms_add_5374d0(a, b, c, d, 0); }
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
int __cdecl message_queue_add_norc_5381f0(int a, int c, int d, int e) { return message_queue_add_537e20(a, nullptr, c, d, e); }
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
int __cdecl shift_down_533860(void* p) { return table280_bit7_533480(p, 0x2a) == 1 || table280_bit7_533480(p, 0x36) == 1; }
RE_HOOK(0x533860, shift_down_533860, "56 8b 74 24 08 6a 2a 56");

// Taste 0x1d oder 0x9d gedrückt (Strg links/rechts, Vermutung).
// FUNCTION: STTA 0x533890
int __cdecl ctrl_down_533890(void* p) { return table280_bit7_533480(p, 0x1d) == 1 || table280_bit7_533480(p, 0x9d) == 1; }
RE_HOOK(0x533890, ctrl_down_533890, "56 8b 74 24 08 6a 1d 56");

// Taste 0x38 oder 0xb8 gedrückt (Alt links/rechts, Vermutung).
// FUNCTION: STTA 0x5338d0
int __cdecl alt_down_5338d0(void* p) { return table280_bit7_533480(p, 0x38) == 1 || table280_bit7_533480(p, 0xb8) == 1; }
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

// Eintrag idx der Zeigertabelle (0x869f3c) belegen (0x34 Byte aus dem Heap 0x869f28 oder den alten Eintrag weiterverwenden:
// dessen Zähler bei +0x10 senken und den Block bei Null freigeben), die 13 Stapelwörter des Aufrufs (Index + 12 Werte) in den
// Eintrag kopieren, den Zähler des neuen Blocks bei +0x10 erhöhen. 1 bei Erfolg, 0 wenn die Belegung scheitert.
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

// Schreibt den Binärwert (data, size) unter dem Namen name nach HKLM\software\BTS\Stuff. 1 bei Aufruf von RegSetValueExA, sonst -1.
// FUNCTION: STTA 0x531740
int __cdecl registry_set_binary_bts_531740(const char* name, const uint8_t* data, uint32_t size) {
    HKEY key_c = nullptr;
    HKEY key_8 = nullptr;
    DWORD disposition;
    int result = -1;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, &re::global<const char>(0x560054), 0, 0x2001f, &key_8) == 0) {
        if (RegCreateKeyExA(key_8, &re::global<const char>(0x5ac444), 0, nullptr, 0, 0x2001f, nullptr, &key_c, &disposition) == 0) {
            RegSetValueExA(key_c, name, 0, REG_BINARY, data, size);
            result = 1;
        }
    }
    if (key_c) RegCloseKey(key_c);
    if (key_8) RegCloseKey(key_8);
    return result;
}
RE_HOOK(0x531740, registry_set_binary_bts_531740, "83 ec 0c 56 8d 44 24 08 57");

// Punkt pt in das Rechteck p (x0 +0x10, y0 +0x14, x1 +0x18, y1 +0x1c) prüfen, out = pt + Versatz (+0x20, +0x24); dann mit
// out gegen den Elter (+0x48) weiter, bis keiner mehr da ist; zuletzt gegen die Grenzen 0..(+0x50)->(+0x10, +0x14). 1 = innerhalb.
// Ungleichungen wie im Original (NaN zählt bei "kleiner als" als wahr).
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
// p+8, +0xc, +0x24, +0x28, +0x40, +0x44, +0x5c, +0x60 (Eckpunkte eines gedrehten Rechtecks). x87-Zwischenwerte wie im Original.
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

// Nachricht an p zustellen (message_deliver 0x537db0) und rekursiv an alle Einträge der Liste p+0x18. Die Nachrichtendaten
// msg (Zähler bei +0) werden für die Dauer gehalten und beim Zähler 0 freigegeben. 0, wenn ein Unteraufruf 0 lieferte, sonst 1.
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

// Neue Ansicht (0x78 Byte, genullt): +0x10/+0x14 = (float)w/(float)h, +0x18/+0x1c = g_float_one / w bzw. / h, +0x3c = 0x600,
// +0x50 = d, +0x54 = e, +0x74 = rc (Zähler wird erhöht), +0xc = Zeiger auf sich selbst, drei Listen (+0x48, +0x40, +0x68),
// field8 = a, einsortiert in g_views.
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

// Quaternion aus zwei Vektoren a und b (3 Floats, Einheitslänge angenommen): d = a . b, c = a x b. Ist d (als int gelesen)
// >= 0x3f7ff959 (fast 1) oder <= etwa -0.99999: out = (0, 0, 0, 1). Sonst w = Wurzel(d * K1 + K1), out = (c * (K3 / (w * K2)), w)
// mit den Konstanten 0x5ad038, 0x5ad03c, 0x5ad040 (vermutlich 0.5, 2.0, 1.0, nicht geprüft). Bytes des Originals, ohne Aufrufe.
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

// Tesselierungs-Verbindung anlegen: Knoten aus den Freilisten p+0x108 (0xc Byte) und p+0x120 (0x1c Byte) oder neu aus dem
// Heap bei p+0x100; verknüpft a (+0x6c, setzt Bit 7 in a+0x44) mit b (+0x88). Bei Fehler "Create tessellation failed" (bt_fatal), 0.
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

// Stufe 0 bis 6 nach der Größe t = ((view->0x54->8->0xa8 * K1)^2 * x): Schwellen 0x55c9dc, 0x55c740, 0x55c9d8, 0x55c9d4,
// 0x55c9d0, 0x55c9cc (t darunter: Stufe 0, 1, 2, ..., sonst 6), höchstens count (vorzeichenlos); count 0 gibt 0. NaN zählt
// als "unter der Schwelle", wie im Original (C0).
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

// Baut die Artentabelle (0x869d24, 0x10680 Byte = 0x2bc Einträge à 0x60) neu: alte freigeben, neu anlegen (genullt), Bit 0 in +0x38
// aller Einträge löschen, dann die Einträge 0x2bb ("Camera", +0x38 = 0x647) und 0x2ba ("DLight", +0x38 = 0x3c7) füllen.
// Gibt das Ergebnis des letzten Namenskopierens zurück.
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
// (Vorgabe 1.0 1.0), +0x20 (Vorgabe 0 0), +0x28 (Vorgabe 1.0 1.0) aus den Zeigern, vorn in die Liste 0x869d20. Gibt den Eintrag zurück.
// FUNCTION: STTA 0x539020
void* __cdecl list_869d20_add_entry_539020(int a, int b, const int* uv0, const int* sc, const int* off, const int* x, int g) {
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

// Wie 0x53c310 (a, b, out), aber bei d fast -1 (gegenläufige Vektoren) wird out = (fallback, 0) mit der Drehachse fallback
// (3 Floats) gesetzt. Bytes des Originals, ohne Aufrufe.
// FUNCTION: STTA 0x53c220
__declspec(naked) void __cdecl quat_from_vectors_fallback_53c220(const float* a, const float* b, const float* fallback, float* out) {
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

// Neuer Eintrag (0x60 Byte, Heap 0x869d34) für q in der Liste p+0xd0: +0xc = p, +0x10 = flags, 7 Werte aus src7 nach +0x14,
// +0x30/+0x34 = q->0x10/0x14, +0x3c = a6, +0x40 = a4, +0x44 = a5, +0x38/+0x58/+0x5c = 0, +8 = q. Farbe +0x48 bis +0x57: ohne col
// alles 0xff, mit col bei flags & 0x8000 vier Werte, sonst das erste Wort viermal. Gibt den Eintrag zurück, 0 ohne p oder q.
// FUNCTION: STTA 0x538f00
void* __cdecl list_d0_add_entry_538f00(uint8_t* p, uint8_t* q, const int* src7, int a4, int a5, int a6, const int* col, uint32_t flags) {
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

// Entfernt Nachrichten, Millisekunden-Zeitgeber und Zeitgeber mit Schlüssel key (wenn != 0). Gibt die Zahl der gelöschten Zeitgeber zurück.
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

// unk_5b18a8 = 0, Empfänger des Objekts (p->0x24)->0x14 freigeben, Nachricht 2 (msg, 0) an p->0x24 in die Warteschlange.
// FUNCTION: STTA 0x531390
int __cdecl obj24_unblock_and_queue_531390(void* p, int msg) {
    unk_5b18a8_set(0);
    void* o = at<void*>(p, 0x24);
    receivers_unblock_538370(at<void*>(o, 0x14));
    return message_queue_add_norc_5381f0(reinterpret_cast<int>(o), 2, msg, 0);
}
RE_HOOK(0x531390, obj24_unblock_and_queue_531390, "56 6a 00 e8 d8 10 ed ff");

// out = (p->0x20, p->0x24) + in (2 Floats); danach out über die Elternkette (p->0x48) zum Wurzelbereich prüfen. Gibt dessen Ergebnis zurück, 0 ohne Eltern.
// FUNCTION: STTA 0x536100
int __cdecl view_offset_to_root_536100(uint8_t* p, const float* in, float* out) {
    out[0] = at<float>(p, 0x20) + in[0];
    out[1] = at<float>(p, 0x24) + in[1];
    uint8_t* parent = at<uint8_t*>(p, 0x48);
    if (!parent) return 0;
    return view_point_to_root_5359a0(parent, out, out);
}
RE_HOOK(0x536100, view_offset_to_root_536100, "8b 44 24 04 8b 54 24 08 8b 4c 24 0c");

// Matrix m aus Position (pq[0..2]) und Quaternion (pq[3..6]): Drehteil über quat_to_matrix4, Verschiebung nach +0x30, letzte Spalte 0, 0, 0, 1. Gibt 0 zurück.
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

// Entfernt der Reihe nach die Objekte der Liste g_list_869d20 (über ihr Feld +0xc); 0, sobald ein Entfernen scheitert, sonst 1.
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

// Neuer Listeneintrag (538f00) für den Eintrag p->0x4854, Größe 1,1,1, Flags 0x809680; Eintrag nach +0x4858, +0x485c = 120.0f. Gibt den Eintrag zurück.
// FUNCTION: STTA 0x530540
void* __cdecl view_entry_add_4854_530540(void* unused, uint8_t* p) {
    const int src7[7] = {};
    void* e = list_d0_add_entry_538f00(global_5b7f14_get(), at<uint8_t*>(p, 0x4854), src7, 0x3f800000, 0x3f800000, 0x3f800000, nullptr, 0x809680);
    at<void*>(p, 0x4858) = e;
    at<int>(p, 0x485c) = 0x42f00000;
    return e;
}
RE_HOOK(0x530540, view_entry_add_4854_530540, "83 ec 1c 8d 44 24 00 56 8b 74 24 28");

// Punkt in der Eingabe in das Koordinatensystem der Ansicht p umrechnen: Elterncursor abziehen (p, p->0x48, ...), dann view_point_to_root. Gibt dessen Ergebnis zurück.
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

// Umkehr von 0x53f580: Quaternion aus -pq[3..5] und pq[6], Matrix daraus, Verschiebung = -(Matrix * pq[0..2]). Gibt 0 zurück.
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

// Leert die Nachrichtenwarteschlange: je Knoten Schlüssel aus der Queue entfernen (538000), Datenblock +0xc mit Zähler freigeben.
// Gibt das letzte Ergebnis von list_is_empty zurück (ungleich 0).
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

// Eintrag des TQS-Stapels (Zähler stack[0], Einträge zu 0x60 Byte ab +4) anlegen: Quaternion = vorheriges * node+0xc, Matrix daraus,
// Position = vorherige + Matrix(vorherig) * node, Kopie der Position nach +0x50. Gibt den neuen Eintrag zurück.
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

// Stellt die Nachricht (a, b, c) allen Einträgen der Liste obj+0x18 rekursiv zu (message_deliver_recursive); die Nachrichtendaten msg
// werden für die Dauer gehalten. 1, wenn alle Zustellungen 1 lieferten (und bei obj == 0), sonst 0.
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

// Verschiebt alle Knoten der Listen p2+0x88 und p2+0x90 samt ihrer Unterliste (+0x10) in die Freilisten von p1 (+0x120 bzw. +0x118), die Listenknoten nach p1+0x108.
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

// Neuer Knoten (0x68 Byte, Heap 0x869f18) für die Ansicht: Rechteck r4 (+0x10), Versatz p2d (+0x20), a5 (+0x28), rc6 (+0x30, Zähler +1),
// a9 (+0x34), parent8 (+0x48), owner7 (+0x50), rc10 (+0x54, Zähler +1), Farbe 0xff000000 (+0x58), a2 (+0x5c); Listen +0x38 und +0x40
// anlegen, field8 = a1 und in die sortierte Liste parent8+0x40 (sonst owner7+0x48) einhängen. 0 ohne owner7 oder wenn rc6 == 0 bei a5 != 0.
// FUNCTION: STTA 0x535ce0
void* __cdecl view_node_create_535ce0(int a1, int a2, const int* r4, const int* p2d, int a5, int* rc6, uint8_t* owner7, uint8_t* parent8, int a9, int* rc10) {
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

// Gibt eine Ansicht samt Unteransichten frei: Zählerblöcke +0x30 und +0x54 senken (bei 0 freigeben), Liste +0x38 (Einträge mit Zählerblock +0x14)
// leeren, Unteransichten der Liste +0x40 rekursiv freigeben, dann den Knoten löschen. Gibt immer 0 zurück.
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

// Sichtbares Rechteck der Ansicht v nach out: Start mit v+0x10 (4 Floats), dann gegen die Rechtecke der Eltern (v->0x48, ...) im
// Koordinatensystem von v geschnitten (Versatz +0x20/+0x24 aufsummiert), zuletzt gegen die Grenzen 0..(+0x50)->(+0x10, +0x14).
// Gibt das Ergebnis des letzten Schnitts zurück, 0 bei leerem Schnitt unterwegs.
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

// Statistik eines Heaps (Blöcke ab heap+0x48, Kopf je 0x10 Byte, Größenwort bei +4 mit Bit 0 = belegt): out[0] = heap[0],
// [1] Summe frei, [2] Summe belegt, [3] Zahl frei, [4] Zahl belegt, [5] größter freier, [6] größter belegter, [7] kleinster freier (0, wenn keiner),
// [8] kleinster belegter (-1, wenn keiner). Ohne Heap alles 0. Gibt out zurück.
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

// Bindet das Objekt p2 an p1 (Tessellation): wenn p2->0x10 & (p1->0xb4)->0x40, einen Knoten (0xc Byte) und einen Eintrag (0x1c Byte) aus den
// Freilisten (p2->0x98 +0x108/+0x118) oder dem Heap nehmen, verknüpfen und in die Listen p1+0xbc und p2+0x90 einhängen. Scheitert das: Meldung
// "Create tessellation failed", 0. Sonst (g_dat_864900 < p2->0xb8) als 0/1.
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

// Neuer Eintrag (538f00, Größe 1,1,1) für p->(0x486c bei Modus 0, 0x4854 bei Modus 1); Farbbytes +0x48 bis +0x57 des Eintrags auf 0,
// +0x4880 und +0x4890 auf 0. Modus steht in p->0x487c. Gibt 0x10 zurück (Modus 0 und 1), sonst den Modus.
// FUNCTION: STTA 0x530590
int __cdecl view_entry_add_by_mode_530590(void* unused, uint8_t* p) {
    const int src7[7] = {};
    int mode = at<int>(p, 0x487c);
    if (mode == 0) {
        void* e = list_d0_add_entry_538f00(global_5b7f14_get(), at<uint8_t*>(p, 0x486c), src7, 0x3f800000, 0x3f800000, 0x3f800000, nullptr, 0x108680);
        at<void*>(p, 0x4864) = e;
        memset(static_cast<uint8_t*>(e) + 0x48, 0, 16);
        at<int>(p, 0x4880) = 0;
        at<int>(p, 0x4890) = 0;
        return 0x10;
    }
    if (mode == 1) {
        void* e = list_d0_add_entry_538f00(global_5b7f14_get(), at<uint8_t*>(p, 0x4854), src7, 0x3f800000, 0x3f800000, 0x3f800000, nullptr, 0x8680);
        at<void*>(p, 0x4868) = e;
        memset(static_cast<uint8_t*>(e) + 0x48, 0, 16);
        at<int>(p, 0x4880) = 0;
        at<int>(p, 0x4890) = 0;
        return 0x10;
    }
    return mode;
}
RE_HOOK(0x530590, view_entry_add_by_mode_530590, "83 ec 1c 53 56 8b 74 24 2c 33 db");

// Quaternion-Interpolation: out = normalize(a + (b' - a) * t), t auf 0..g_float_one begrenzt; ist das Skalarprodukt a.b negativ, wird b zuerst
// negiert (vec4_negate 0x53cf90); Länge auf 0x5ad054 gebracht, danach vec4_negate_if_leading_below (0x53cfb0) auf out. x87 wie im Original,
// die Register-Befehle (FXCH, FMUL ST, FADDP, FDIVRP) als Bytes. Parameter (a, b, out, t) über EBP.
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

// Schwerpunkt der Eckpunkte (n = obj->0x9c, je 0x1c Byte ab +0x20, 3 Floats) nach +0xa4/+0xa8/+0xac (Summe mal 1/n, bei n = 3 und 4 Konstanten
// 0x55c4f8 und 0x55c418), danach größter Abstandsquadrat (vec3_dist_sq 0x53c960) zum Schwerpunkt, Wurzel über sqrt_guarded nach +0xb0.
// x87 wie im Original: die Skalierung bleibt in erweiterter Genauigkeit und die Abstände werden ungerundet verglichen.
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

// Rotationsmatrix m (4x4, Zeilenstrid 4, Elemente 0..2, 4..6, 8..10) in ein Quaternion (x, y, z, w) nach q. Bei Spur > Schwelle (0x55c590, double)
// aus der Spur, sonst über das größte Diagonalelement (Indextabelle bei 0x5ad048); Wurzel über sqrt_guarded, x87 wie im Original.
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
