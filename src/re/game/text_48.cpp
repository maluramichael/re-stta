// Nachbauten aus dem Adressbereich 0x480000 bis 0x48ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdarg>
#include <cstdint>
#include <cstring>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
auto* const global_5b7ed0_get = re::orig<void* __cdecl()>(0x4f0040);
auto* const list_init = re::orig<int __cdecl(void*)>(0x53bf30);
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_remove = re::orig<int __cdecl(void*)>(0x53c030);
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const list_delete = re::orig<int __cdecl(void*)>(0x53c010);
auto* const display_get = re::orig<int __cdecl()>(0x402450);
auto* const obj_5b7f08_field30 = re::orig<int __cdecl()>(0x4a7250);

// Ersten Knoten der Liste bei p+offset aushängen und zurückgeben (0, wenn leer).
void* pop_first(void* p, int offset) {
    void* n = list_first(static_cast<uint8_t*>(p) + offset);
    if (n) list_remove(n);
    return n;
}
}  // namespace

// Setzt Bit 6 in Feld +0xc der acht Zeiger ab +0xd4 (Objekt über global_5b7ed0, +0x2c, +8). Rückgabe wie im
// Original: der zuletzt gelesene Zeiger (Platz 7).
// FUNCTION: STTA 0x480d10
int __cdecl set_flag40_slots_480d10() {
    void* g = global_5b7ed0_get();
    int* slot = &at<int>(at<void*>(at<void*>(g, 0x2c), 8), 0xd4);
    int v = 0;
    for (int i = 0; i < 8; ++i) {
        v = slot[i];
        if (v) at<uint32_t>(reinterpret_cast<void*>(v), 0xc) |= 0x40;
    }
    return v;
}
RE_HOOK(0x480d10, set_flag40_slots_480d10, "e8 2b f3 06 00 8b 40 2c");

// FUNCTION: STTA 0x4873a0
int __cdecl lists_init_4873a0(int a) {
    re::global<int>(0x5b2460) = a;
    list_init(reinterpret_cast<void*>(0x5b2458));
    return list_init(reinterpret_cast<void*>(0x5b2450));
}
RE_HOOK(0x4873a0, lists_init_4873a0, "8b 44 24 04 68 58 24 5b 00");

// Bit 31 in Feld +0xc setzen (flag != 0) oder löschen; Rückgabe p.
// FUNCTION: STTA 0x4884e0
void* __cdecl set_flag_bit31_4884e0(void* p, int flag) {
    uint32_t v = at<uint32_t>(p, 0xc);
    at<uint32_t>(p, 0xc) = flag ? (v | 0x80000000u) : (v & 0x7fffffffu);
    return p;
}
RE_HOOK(0x4884e0, set_flag_bit31_4884e0, "8b 44 24 08 85 c0");

// FUNCTION: STTA 0x48a220
int __cdecl lists_init_48a220(void* p) {
    list_init(static_cast<uint8_t*>(p) + 0x1c);
    return list_init(static_cast<uint8_t*>(p) + 0x24);
}
RE_HOOK(0x48a220, lists_init_48a220, "56 8b 74 24 08 8d 46 1c");

// FUNCTION: STTA 0x48aec0
void* __cdecl list_pop_first_30_48aec0(void* p) {
    return pop_first(p, 0x30);
}
RE_HOOK(0x48aec0, list_pop_first_30_48aec0, "8b 44 24 04 56 83 c0 30");

// FUNCTION: STTA 0x48b160
int __cdecl free_with_two_buffers_48b160(void* p) {
    if (!p) return 0;
    heap_free(at<void*>(p, 4));
    heap_free(at<void*>(p, 8));
    return heap_free(p);
}
RE_HOOK(0x48b160, free_with_two_buffers_48b160, "56 8b 74 24 08 85 f6");

// FUNCTION: STTA 0x48b190
void* __cdecl list_pop_first_28_48b190(void* p) {
    return pop_first(p, 0x28);
}
RE_HOOK(0x48b190, list_pop_first_28_48b190, "8b 44 24 04 56 83 c0 28");

// FUNCTION: STTA 0x48b2c0
void* __cdecl list_pop_first_18_48b2c0(void* p) {
    return pop_first(p, 0x18);
}
RE_HOOK(0x48b2c0, list_pop_first_18_48b2c0, "8b 44 24 04 56 83 c0 18");

// Vier Werte ab src+0x4c nach dst kopieren; Rückgabe der letzte Wert (EAX).
// FUNCTION: STTA 0x48d9b0
int __cdecl copy_4_from_4c_48d9b0(int, void* src, int* dst) {
    const int* s = &at<int>(src, 0x4c);
    dst[0] = s[0];
    dst[1] = s[1];
    dst[2] = s[2];
    dst[3] = s[3];
    return s[3];
}
RE_HOOK(0x48d9b0, copy_4_from_4c_48d9b0, "8b 44 24 08 8b 4c 24 0c");

// Wert +0x64 des Objekts (global_5b7ed0 -> +0x2c -> +8) nach *out, wenn dessen Flags +0x5c Bit 3 und 4 tragen.
// Wie im Original wird +0x2c ohne Nullprüfung gelesen.
// FUNCTION: STTA 0x481240
int __cdecl obj_value64_if_flags_481240(int* out) {
    void* g = global_5b7ed0_get();
    void* o = at<void*>(at<void*>(g, 0x2c), 8);
    if (g && o) {
        const uint32_t f = at<uint32_t>(o, 0x5c);
        if ((f & 8) && (f & 0x10)) {
            *out = at<int>(o, 0x64);
            return 1;
        }
    }
    return 0;
}
RE_HOOK(0x481240, obj_value64_if_flags_481240, "e8 fb ed 06 00 8b 48 2c");

// Bit 6 in Flags +0x5c des Objekts setzen (dabei +0x28 auf 0) oder löschen. Rückgabe wie im Original EAX.
// FUNCTION: STTA 0x4812c0
int __cdecl obj_set_flag40_4812c0(int on) {
    void* g = global_5b7ed0_get();
    void* o = at<void*>(at<void*>(g, 0x2c), 8);
    if (!g || !o) return reinterpret_cast<int>(g);
    uint32_t f = at<uint32_t>(o, 0x5c);
    if (on) {
        f |= 0x40;
        at<int>(o, 0x28) = 0;
    } else {
        f &= 0xffffffbfu;
    }
    at<uint32_t>(o, 0x5c) = f;
    return static_cast<int>(f);
}
RE_HOOK(0x4812c0, obj_set_flag40_4812c0, "e8 7b ed 06 00 8b 48 2c");

// out[2] = -m[1]; out[0] = a * m[0x11] * m[1]; out[1] = -(b * m[0x12] * m[1]). Rückgabe m (EAX unverändert).
// FUNCTION: STTA 0x481300
__declspec(naked) void* __cdecl vec3_from_scale_481300(void* m, float a, float b, float* out) {
    __asm {
        mov eax, dword ptr [esp + 4]
        mov ecx, dword ptr [esp + 0x10]
        fld dword ptr [eax + 4]
        fchs
        fstp dword ptr [ecx + 8]
        fld dword ptr [esp + 8]
        fmul dword ptr [eax + 0x44]
        fmul dword ptr [eax + 4]
        fstp dword ptr [ecx]
        fld dword ptr [esp + 0xc]
        fmul dword ptr [eax + 0x48]
        fmul dword ptr [eax + 4]
        fchs
        fstp dword ptr [ecx + 4]
        ret
    }
}
RE_HOOK(0x481300, vec3_from_scale_481300, "8b 44 24 04 8b 4c 24 10 d9 40 04");

// Zeichenroutine [display->+0x74->+8 -> +0x7c] mit (display, "sprites/fonts/rom.ppm", 0x5b1ed8, 1) aufrufen.
// FUNCTION: STTA 0x4815e0
int __cdecl display_call_rom_ppm_4815e0() {
    if (!display_get()) return 0;
    void* const d = reinterpret_cast<void*>(display_get());
    void* const fn = at<void*>(at<void*>(d, 0x74), 8);
    auto* const f = reinterpret_cast<int(__cdecl*)(int, int, int, int)>(at<int>(fn, 0x7c));
    return f(display_get(), 0x569038, 0x5b1ed8, 1);
}
RE_HOOK(0x4815e0, display_call_rom_ppm_4815e0, "e8 6b 0e f8 ff 85 c0 74 25");

// Alle Einträge (8 Byte) der Tabelle bei +0x2c leeren (Wert 0, erstes Byte des Zeigers 0), +0x1c auf 0.
// FUNCTION: STTA 0x481ad0
int __cdecl table_clear_481ad0(void* p) {
    if (!p) return 0;
    int i = 0;
    while (i < at<int>(p, 0x14)) {
        ++i;
        at<int>(at<void*>(p, 0x2c), i * 8 - 8) = 0;
        *at<uint8_t*>(at<void*>(p, 0x2c), i * 8 - 4) = 0;
    }
    at<int>(p, 0x1c) = 0;
    return i;
}
RE_HOOK(0x481ad0, table_clear_481ad0, "8b 4c 24 04 85 c9 74 2d");

// Zähler +8 senken; bei 0 Puffer +0x114 freigeben und Knoten löschen. Rückgabe +8 (wie im Original nach dem Löschen
// gelesen).
// FUNCTION: STTA 0x487500
int __cdecl refcount_release_487500(void* p) {
    if (!p) return 0;
    int c = at<int>(p, 8);
    if (c) {
        --c;
        at<int>(p, 8) = c;
        if (c == 0) {
            heap_free(at<void*>(p, 0x114));
            list_delete(p);
        }
    }
    return at<int>(p, 8);
}
RE_HOOK(0x487500, refcount_release_487500, "56 8b 74 24 08 85 f6 75 04");

// Knoten der Liste bei p+8 suchen, dessen Objekt (+8) an Byte +0xe den Wert x hat.
// FUNCTION: STTA 0x488520
void* __cdecl list_find_byte_e_488520(void* p, uint32_t x) {
    void* l = static_cast<uint8_t*>(p) + 8;
    void* n = list_first(l);
    while (n && x != at<uint8_t>(at<void*>(n, 8), 0xe)) n = list_next(l, n);
    return n;
}
RE_HOOK(0x488520, list_find_byte_e_488520, "8b 44 24 04 56 57 8d 70 08");

// Objekt (Knoten +8) der Liste bei p+8 suchen, dessen Feld +8 gleich x ist; 0 wenn nicht gefunden.
// FUNCTION: STTA 0x48bc40
void* __cdecl list_find_obj_field8_48bc40(void* p, int x) {
    void* l = static_cast<uint8_t*>(p) + 8;
    void* n = list_first(l);
    while (n) {
        void* o = at<void*>(n, 8);
        if (at<int>(o, 8) == x) return o;
        n = list_next(l, n);
    }
    return nullptr;
}
RE_HOOK(0x48bc40, list_find_obj_field8_48bc40, "8b 44 24 04 56 57 8d 70 08");

// Ruft die Funktion +0xe4 des Objekts b mit (a, c+0x10, d+0x10, &{0xfffff800}, 0).
// FUNCTION: STTA 0x48cd20
int __cdecl call_e4_with_flags_48cd20(int a, void* b, int c, int d) {
    int local = static_cast<int>(0xfffff800u);
    auto* const f = reinterpret_cast<int(__cdecl*)(int, int, int, int*, int)>(at<int>(b, 0xe4));
    return f(a, c + 0x10, d + 0x10, &local, 0);
}
RE_HOOK(0x48cd20, call_e4_with_flags_48cd20, "51 8b 4c 24 14 8b 54 24 10");

// Vergleichsfunktion (qsort): Eintrag, dessen Objekt +0x10 gleich obj_5b7f08_field30 ist, kommt zuerst, sonst nach
// +0x58.
// FUNCTION: STTA 0x48dc40
int __cdecl compare_by_58_48dc40(void** a, void** b) {
    const int k = obj_5b7f08_field30();
    void* ea = *a;
    void* eb = *b;
    if (k == at<int>(ea, 0x10)) return -1;
    if (k == at<int>(eb, 0x10)) return 1;
    return at<int>(ea, 0x58) - at<int>(eb, 0x58);
}
RE_HOOK(0x48dc40, compare_by_58_48dc40, "e8 0b 96 01 00 8b 4c 24 04");

// Alle von 0 verschiedenen Werte (Offset 0x1c im 0x20-Byte-Eintrag der Tabelle +0x48, Anzahl +0x68) nach out; Rückgabe:
// Anzahl.
// FUNCTION: STTA 0x48e7b0
int __cdecl collect_nonzero_entries_48e7b0(void* p, int* out) {
    int n = 0;
    uint32_t i = 0;
    if (at<uint32_t>(p, 0x68) != 0) {
        int off = 0;
        do {
            const int v = at<int>(at<uint8_t*>(p, 0x48) + off, 0x1c);
            if (v) {
                *out++ = v;
                ++n;
            }
            ++i;
            off += 0x20;
        } while (i < at<uint32_t>(p, 0x68));
    }
    return n;
}
RE_HOOK(0x48e7b0, collect_nonzero_entries_48e7b0, "53 56 8b 74 24 0c 33 c0");

namespace {
using ListCb4 = int(__cdecl*)(void*, void*, int, int);
auto* const send_11b_49adc0 = re::orig<void* __cdecl()>(0x49adc0);
auto* const global_5b7eac_get = re::orig<int __cdecl()>(0x4f0010);
auto* const fieldc_set_535c50 = re::orig<int __cdecl(int)>(0x535c50);
auto* const fieldc_clear_535c40 = re::orig<int __cdecl(int)>(0x535c40);
auto* const get_main_window = re::orig<HWND __cdecl()>(0x533af0);
auto* const resource_module = &re::resource_module;  // statt get_instance 0x533ad0 bei Ressourcen
auto* const list_free_all = re::orig<int __cdecl(void*)>(0x53bf50);
auto* const list_push_front = re::orig<int __cdecl(void*, void*)>(0x53c0c0);
auto* const list_prev = re::orig<void* __cdecl(void*, void*)>(0x53bfb0);
auto* const list_delete_safe = re::orig<int __cdecl(void*)>(0x539000);
auto* const strncmp_54e4b0 = re::orig<int __cdecl(const char*, const char*, int)>(0x54e4b0);
auto* const strcmpi_crt = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
int& g_5d2220 = re::global<int>(0x5d2220);
int& g_5b208c = re::global<int>(0x5b208c);
int& g_5b2190 = re::global<int>(0x5b2190);
int& g_5b234c = re::global<int>(0x5b234c);
int& g_5b21f0 = re::global<int>(0x5b21f0);
int& g_5b21ec = re::global<int>(0x5b21ec);
void* const list_5b2450 = reinterpret_cast<void*>(0x5b2450);
void* const list_5b2458 = reinterpret_cast<void*>(0x5b2458);
}  // namespace

// Kleinster Wert +0x44 des Objekts +0xc4 über alle Knoten mit Flag 0x800000 (+0x18) der Liste bei send_11b+0xc, Start
// 10010.0. NaN ersetzt den Wert (FCOMP + TEST AH,1).
// FUNCTION: STTA 0x4811e0
float __cdecl min_dist_4811e0() {
    float best = 10010.0f;
    void* p = send_11b_49adc0();
    if (p) {
        void* l = static_cast<uint8_t*>(p) + 0xc;
        for (void* n = list_first(l); n; n = list_next(l, n)) {
            if (at<uint32_t>(n, 0x18) & 0x800000) {
                float v = at<float>(at<void*>(n, 0xc4), 0x44);
                if (v < best || v != v) best = v;
            }
        }
    }
    return best;
}
RE_HOOK(0x4811e0, min_dist_4811e0, "51 56 c7 44 24 04 00 68 1c 46");

// Bit 3 in +0x5c des Objekts (global_5b7ed0 +0x2c, +8): x != 0 setzt es und kopiert +0x48/+0x4c als Float nach
// +0x120/+0x124, x == 0 löscht es und setzt +0x64 = 0. Rückgabe: neue Flags (EAX), sonst wie im Original.
// FUNCTION: STTA 0x481270
int __cdecl obj_flag8_set_481270(int x) {
    void* g = global_5b7ed0_get();
    if (!g) return 0;
    void* o = at<void*>(at<void*>(g, 0x2c), 8);
    if (!o) return reinterpret_cast<int>(g);
    uint32_t f = at<uint32_t>(o, 0x5c);
    if (x != 0) {
        f |= 8;
        at<uint32_t>(o, 0x5c) = f;
        at<float>(o, 0x120) = static_cast<float>(at<int>(o, 0x48));
        at<float>(o, 0x124) = static_cast<float>(at<int>(o, 0x4c));
        return static_cast<int>(f);
    }
    f &= ~8u;
    at<int>(o, 0x64) = 0;
    at<uint32_t>(o, 0x5c) = f;
    return static_cast<int>(f);
}
RE_HOOK(0x481270, obj_flag8_set_481270, "e8 cb ed 06 00 8b 48 2c");

// fieldc_set (x == 1) oder fieldc_clear (sonst) auf global_5b7eac, merkt sich x in 0x5d2220, Rückgabe der alte Wert.
// FUNCTION: STTA 0x481b10
int __cdecl fieldc_toggle_481b10(int x) {
    int old = g_5d2220;
    if (x == 1)
        fieldc_set_535c50(global_5b7eac_get());
    else
        fieldc_clear_535c40(global_5b7eac_get());
    g_5d2220 = x;
    return old;
}
RE_HOOK(0x481b10, fieldc_toggle_481b10, "56 8b 35 20 22 5d 00 57");

// Dialog 0x93 (Dialogprozedur 0x4855c0) modal öffnen, wenn beide Zeiger gesetzt sind. 1, wenn DialogBoxParamA nicht 0
// liefert.
// FUNCTION: STTA 0x485260
int __cdecl dialog_93_485260(int a, int b) {
    if (!a || !b) return 0;
    g_5b208c = a;
    g_5b2190 = b;
    HWND w = get_main_window();
    HINSTANCE h = static_cast<HINSTANCE>(re::resource_module());
    return DialogBoxParamA(h, MAKEINTRESOURCEA(0x93), w, reinterpret_cast<DLGPROC>(0x4855c0), 0) != 0 ? 1 : 0;
}
RE_HOOK(0x485260, dialog_93_485260, "8b 4c 24 04 56 33 f6 85 c9");

// Wie dialog_93, Dialog 0x91 (Dialogprozedur 0x486a00) mit drei Zeigern (0x5b234c, 0x5b21f0, 0x5b21ec).
// FUNCTION: STTA 0x486130
int __cdecl dialog_91_486130(int a, int b, int c) {
    if (!a || !b || !c) return 0;
    g_5b234c = a;
    g_5b21f0 = b;
    g_5b21ec = c;
    HWND w = get_main_window();
    HINSTANCE h = static_cast<HINSTANCE>(re::resource_module());
    return DialogBoxParamA(h, MAKEINTRESOURCEA(0x91), w, reinterpret_cast<DLGPROC>(0x486a00), 0) != 0 ? 1 : 0;
}
RE_HOOK(0x486130, dialog_91_486130, "8b 54 24 04 56 33 f6 85 d2");

// Zu jedem Knoten der Liste 0x5b2450 den Puffer +0x114 freigeben, dann beide Listen (0x5b2458, 0x5b2450) leeren.
// FUNCTION: STTA 0x4873d0
int __cdecl free_lists_4873d0() {
    for (void* n = list_first(list_5b2450); n; n = list_next(list_5b2450, n)) heap_free(at<void*>(n, 0x114));
    list_free_all(list_5b2458);
    return list_free_all(list_5b2450);
}
RE_HOOK(0x4873d0, free_lists_4873d0, "56 68 50 24 5b 00");

// Knoten der Liste 0x5b2450 mit Namen (+0xc, bis 0x104 Zeichen) gleich s, sonst 0.
// FUNCTION: STTA 0x487420
void* __cdecl find_by_name_487420(const char* s) {
    for (void* n = list_first(list_5b2450); n; n = list_next(list_5b2450, n)) {
        if (strncmp_54e4b0(reinterpret_cast<const char*>(static_cast<uint8_t*>(n) + 0xc), s, 0x104) == 0) return n;
    }
    return nullptr;
}
RE_HOOK(0x487420, find_by_name_487420, "56 57 68 50 24 5b 00");

// Liste bei a+8 durchlaufen; für Knoten, deren Eintrag (+8) den Namen (+0x44, ohne Groß/Klein) name hat, cb(a, eintrag,
// 0, d) rufen, bei Rückgabe 0 abbrechen. Rückgabe immer 0 (EAX am Ende).
// FUNCTION: STTA 0x488170
int __cdecl list_foreach_named_488170(void* a, const char* name, ListCb4 cb, int d) {
    void* l = static_cast<uint8_t*>(a) + 8;
    for (void* n = list_first(l); n; n = list_next(l, n)) {
        void* e = at<void*>(n, 8);
        if (strcmpi_crt(name, reinterpret_cast<const char*>(static_cast<uint8_t*>(e) + 0x44)) == 0) {
            if (cb(a, e, 0, d) == 0) break;
        }
    }
    return 0;
}
RE_HOOK(0x488170, list_foreach_named_488170, "53 8b 5c 24 08 55 56");

// Ab dem Knoten node den nächsten der Liste bei a+8, dessen Eintrag (+8) dasselbe Byte +0xe hat. Rückgabe: Knoten oder
// 0.
// FUNCTION: STTA 0x488560
void* __cdecl next_same_byte_488560(void* a, void* node) {
    uint8_t c = at<uint8_t>(at<void*>(node, 8), 0xe);
    void* l = static_cast<uint8_t*>(a) + 8;
    void* n = list_next(l, node);
    while (n && c != at<uint8_t>(at<void*>(n, 8), 0xe)) n = list_next(l, n);
    return n;
}
RE_HOOK(0x488560, next_same_byte_488560, "8b 44 24 08 33 d2 56 57 8b 48 08");

// Bit 0 in o+0xc löschen und rekursiv über die Knoten der Liste o (Eintrag +8, die andere Seite +0xc/+0x10)
// wiederholen.
// FUNCTION: STTA 0x488ee0
int __cdecl clear_flag1_rec_488ee0(void* a, void* o) {
    uint32_t f = at<uint32_t>(o, 0xc);
    if (!(f & 1)) return static_cast<int>(f);
    at<uint32_t>(o, 0xc) = f & ~1u;
    for (void* n = list_first(o); n; n = list_next(o, n)) {
        void* e = at<void*>(n, 8);
        void* x = at<void*>(e, 0xc);
        if (x == o) x = at<void*>(e, 0x10);
        clear_flag1_rec_488ee0(a, x);
    }
    return 0;
}
RE_HOOK(0x488ee0, clear_flag1_rec_488ee0, "56 57 8b 7c 24 10 8b 47 0c");

// Baum (+0x18, +0x1c) rekursiv abbauen: Knoten ohne +0x20 freigeben, die anderen leeren (+0x18, +0x1c = 0) und in die
// Liste a vorn einhängen.
// FUNCTION: STTA 0x489740
int __cdecl tree_release_489740(void* a, void* o) {
    if (at<void*>(o, 0x18)) tree_release_489740(a, at<void*>(o, 0x18));
    if (at<void*>(o, 0x1c)) tree_release_489740(a, at<void*>(o, 0x1c));
    if (!at<void*>(o, 0x20)) return heap_free(o);
    at<int>(o, 0x18) = 0;
    at<int>(o, 0x1c) = 0;
    return list_push_front(a, o);
}
RE_HOOK(0x489740, tree_release_489740, "56 8b 74 24 0c 57 8b 7c 24 0c");

// Baum (+0x18, +0x1c) rekursiv freigeben, dabei +0x34 des Elternzeigers (+0x20) auf 0 setzen.
// FUNCTION: STTA 0x489be0
int __cdecl tree_free_489be0(void* a, void* o) {
    if (at<void*>(o, 0x18)) tree_free_489be0(a, at<void*>(o, 0x18));
    if (at<void*>(o, 0x1c)) tree_free_489be0(a, at<void*>(o, 0x1c));
    void* parent = at<void*>(o, 0x20);
    if (parent) at<int>(parent, 0x34) = 0;
    return heap_free(o);
}
RE_HOOK(0x489be0, tree_free_489be0, "56 8b 74 24 0c 57 8b 7c 24 0c");

// 1, wenn die Werte +8 der Objekte bei o+0xc und o+0x10 das Paar (v >> 16, v & 0xffff) in beliebiger Reihenfolge
// ergeben.
// FUNCTION: STTA 0x48a7e0
int __cdecl edge_matches_48a7e0(void* o, uint32_t v) {
    uint32_t hi = v >> 16;
    uint32_t lo = v & 0xffff;
    uint32_t a = at<uint32_t>(at<void*>(o, 0xc), 8);
    uint32_t b = at<uint32_t>(at<void*>(o, 0x10), 8);
    if (a == hi) return b == lo ? 1 : 0;
    return (b == hi && a == lo) ? 1 : 0;
}
RE_HOOK(0x48a7e0, edge_matches_48a7e0, "8b 44 24 08 56 8b 74 24 08");

// Knoten node in der Liste bei a+0x18 hinter den ersten Vorgänger (rückwärts) verschieben, dessen Wert +0x20 kleiner
// ist (NaN bricht ab); ohne solchen Knoten nach vorn. Rückgabe wie list_push_front.
// FUNCTION: STTA 0x48b1e0
int __cdecl list_reinsert_by_f20_48b1e0(void* a, void* node) {
    void* l = static_cast<uint8_t*>(a) + 0x18;
    void* n = list_prev(l, node);
    while (n) {
        if (!(at<float>(n, 0x20) >= at<float>(node, 0x20))) break;
        n = list_prev(l, n);
    }
    list_remove(node);
    return list_push_front(n ? n : l, node);
}
RE_HOOK(0x48b1e0, list_reinsert_by_f20_48b1e0, "8b 44 24 04 53 8b 5c 24 0c 56 57");

// Eintrag (Knoten +8) der Liste l, dessen Objekt bei +0xc oder +0x10 den Wert key in +8 hat, sonst 0.
// FUNCTION: STTA 0x48b840
void* __cdecl find_edge_by_end_48b840(void* l, int key) {
    for (void* n = list_first(l); n; n = list_next(l, n)) {
        void* e = at<void*>(n, 8);
        if (at<int>(at<void*>(e, 0xc), 8) == key || at<int>(at<void*>(e, 0x10), 8) == key) return e;
    }
    return nullptr;
}
RE_HOOK(0x48b840, find_edge_by_end_48b840, "56 57 8b 7c 24 0c");

// Bis zu max Gegenstellen (+0xc, bzw. +0x10, wenn +0xc die Liste l selbst ist) der Einträge der Liste l nach out
// schreiben. Rückgabe: Anzahl.
// FUNCTION: STTA 0x48d7c0
uint32_t __cdecl list_collect_others_48d7c0(void* a, void* l, void** out, uint32_t max) {
    (void)a;
    uint32_t count = 0;
    void* n = list_first(l);
    while (n && count < max) {
        void* e = at<void*>(n, 8);
        void* x = at<void*>(e, 0xc);
        if (x == l) x = at<void*>(e, 0x10);
        *out++ = x;
        count++;
        n = list_next(l, n);
    }
    return count;
}
RE_HOOK(0x48d7c0, list_collect_others_48d7c0, "53 55 56 8b 74 24 14 57 56");

// cb(a, eintrag, 0, d) für die Knoten der Liste a+8, bis cb 0 liefert. Rückgabe immer 0.
// FUNCTION: STTA 0x48d900
int __cdecl list_foreach_48d900(void* a, ListCb4 cb, int d) {
    void* l = static_cast<uint8_t*>(a) + 8;
    for (void* n = list_first(l); n; n = list_next(l, n)) {
        if (cb(a, at<void*>(n, 8), 0, d) == 0) break;
    }
    return 0;
}
RE_HOOK(0x48d900, list_foreach_48d900, "53 55 56 57 8b 7c 24 14 8d 47 08");

// cb(a, gegenstelle, eintrag, d) für die Einträge der Liste l (Gegenstelle: +0xc, bzw. +0x10, wenn +0xc l ist), bis cb
// 0 liefert. Rückgabe immer 0.
// FUNCTION: STTA 0x48d950
int __cdecl list_foreach_others_48d950(void* a, void* l, ListCb4 cb, int d) {
    for (void* n = list_first(l); n; n = list_next(l, n)) {
        void* e = at<void*>(n, 8);
        void* x = at<void*>(e, 0xc);
        if (l == x) x = at<void*>(e, 0x10);
        if (cb(a, x, reinterpret_cast<int>(e), d) == 0) break;
    }
    return 0;
}
RE_HOOK(0x48d950, list_foreach_others_48d950, "53 55 56 57 8b 7c 24 18 57");

// Eintrag o: bei flag +0x38 freigeben (und auf 0), +8 = 0, aus seiner Liste lösen und in die Liste a+0x20 vorn
// einhängen.
// FUNCTION: STTA 0x48f860
int __cdecl entry_move_to_list20_48f860(void* a, void* o, int flag) {
    if (flag && at<void*>(o, 0x38)) {
        list_delete_safe(at<void*>(o, 0x38));
        at<int>(o, 0x38) = 0;
    }
    at<int>(o, 8) = 0;
    list_remove(o);
    return list_push_front(static_cast<uint8_t*>(a) + 0x20, o);
}
RE_HOOK(0x48f860, entry_move_to_list20_48f860, "8b 44 24 0c 56 8b 74 24 0c 85 c0");

// ---- Funktionen von 101 bis 160 Byte (Paket w7_1) ----------------------------------------------------------------
#include <cmath>
#include <cstring>
#include "switch_tables.h"

namespace {
inline void* x7_ptr(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(static_cast<uint32_t>(v)));
}
auto* const list_push_back = re::orig<int __cdecl(void*, void*)>(0x53c0e0);
auto* const list_last = re::orig<void* __cdecl(void*)>(0x53c160);
auto* const list_append_all = re::orig<int __cdecl(void*, void*)>(0x53c1b0);
auto* const strncpy_crt = re::orig<char* __cdecl(char*, const char*, size_t)>(0x54d500);
auto* const bt_log = re::orig<int __cdecl(const char*, ...)>(0x531e00);
auto* const send_11a_49ad60 = re::orig<int __cdecl(int)>(0x49ad60);
auto* const input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
float& g_volume_min = re::global<float>(0x55c324);
float& g_float_one = re::global<float>(0x55c30c);
float& x7_const_55c308 = re::global<float>(0x55c308);
float& x7_const_55c530 = re::global<float>(0x55c530);
float& x7_const_55c5bc = re::global<float>(0x55c5bc);
void*& x7_g_5b313c = re::global<void*>(0x5b313c);
void*& x7_g_5b3140 = re::global<void*>(0x5b3140);
float& x7_g_5b3114 = re::global<float>(0x5b3114);
}  // namespace

// Test eines Punktes gegen eine Ebene/Kugel aus den Feldern +0x20..+0x2c (Ergebnis 1, wenn die Summe nicht unter
// g_volume_min liegt; NaN: 0).
// FUNCTION: STTA 0x480c20
int __cdecl vec_test_480c20(void* a, const float* v, const float* o) {
    if (!a) return 0;
    float t = at<float>(a, 0x28) + at<float>(a, 0x2c);
    float c = at<float>(a, 0x2c);
    float x = c * v[0] + at<float>(a, 0x20);
    float y = c * v[1] + at<float>(a, 0x24);
    float z = c * v[2] + t;
    float sum = (z - o[2]) * v[2] + (y - o[1]) * v[1];
    sum = sum + (x - o[0]) * v[0];
    return sum >= g_volume_min ? 1 : 0;
}
RE_HOOK(0x480c20, vec_test_480c20, "8b 44 24 04 83 ec 0c 85 c0");

// Bildschirmpunkt (px, py) in einen Richtungsvektor umrechnen; Matrixwerte kommen über eine Methode des Anzeigeobjekts.
// FUNCTION: STTA 0x481330
float* __cdecl screen_ray_dir_481330(float px, float py, float* out) {
    uint8_t buf[0x60] = {};
    void* d = x7_ptr(display_get());
    void* vt = at<void*>(at<void*>(d, 0x74), 8);
    at<void(__cdecl*)(void*)>(vt, 0x78)(buf);
    float da = at<float>(x7_ptr(display_get()), 0x18);
    float db = at<float>(x7_ptr(display_get()), 0x1c);
    float b4 = at<float>(buf, 4);
    float b44 = at<float>(buf, 0x44);
    float b48 = at<float>(buf, 0x48);
    float t = da * px;
    out[0] = ((t + t) - g_float_one) * b44 * b4;
    float u = db * py;
    out[1] = -(((u + u) - g_float_one) * b48 * b4);
    out[2] = -b4;
    return out;
}
RE_HOOK(0x481330, screen_ray_dir_481330, "83 ec 64 e8 18 11 f8 ff");

// Eintrag mit (+0xc, +8) == (a, b) in der Liste 0x5b2458 suchen und den Namen (Eintrag +0x10, ab +0xc) nach out
// kopieren. Nicht gefunden: erstes Byte von out aus 0x5b188c.
// FUNCTION: STTA 0x487640
int __cdecl list_name_lookup_487640(int a, int b, char* out, size_t n) {
    void* list = x7_ptr(0x5b2458);
    for (void* it = list_first(list); it; it = list_next(list, it)) {
        if (at(it, 8) == b && at(it, 0xc) == a) {
            void* rec = at<void*>(it, 0x10);
            if (rec) strncpy_crt(out, static_cast<const char*>(rec) + 0xc, n);
            return 1;
        }
    }
    *out = *static_cast<char*>(x7_ptr(0x5b188c));
    return 0;
}
RE_HOOK(0x487640, list_name_lookup_487640, "56 57 68 58 24 5b 00");

// In allen Slots [b+0x30 .. +b+0x2c) von a+0x18 mit passender ID (Bits 2..21) Bits aus clear löschen und set setzen.
// FUNCTION: STTA 0x4882c0
unsigned __cdecl slots_update_bits_4882c0(void* a, void* b, void* c, uint32_t clear, uint32_t set) {
    for (uint32_t i = 0; i < at<uint32_t>(b, 0x2c); ++i) {
        uint32_t* s = at<uint32_t*>(a, 0x18) + (i + at<uint32_t>(b, 0x30));
        uint32_t v = *s;
        if (((v >> 2) & 0xfffff) == at<uint32_t>(c, 8)) {
            *s = ~clear & v;
            uint32_t* s2 = at<uint32_t*>(a, 0x18) + (i + at<uint32_t>(b, 0x30));
            *s2 |= set;
        }
    }
    return at<uint32_t>(b, 0x2c);
}
RE_HOOK(0x4882c0, slots_update_bits_4882c0, "56 8b 74 24 0c 33 d2 8b 46 2c");

// Rückgabe in ST0.
// FUNCTION: STTA 0x489350
double __cdecl clamp_dist_489350(void* a, float v) {
    float x = v - at<float>(a, 0x3c);
    double y = static_cast<double>(v) - static_cast<double>(at<float>(a, 0x38));
    const float mn = g_volume_min;
    if (x >= mn) {
        if (!(y >= mn)) return mn;
    } else {
        x = -x;
        if (!(y >= mn)) y = -y;
    }
    if (!(x >= y)) return x;
    return y;
}
RE_HOOK(0x489350, clamp_dist_489350, "8b 44 24 04 d9 44 24 08 d8 60 3c");

// Rückgabe in ST0.
// FUNCTION: STTA 0x489e40
double __cdecl radius_blend_489e40(int, void* a, void* b) {
    double r = at<float>(a, 0x14);
    double dx = static_cast<double>(at<float>(b, 8)) - at<float>(a, 8);
    double dy = static_cast<double>(at<float>(b, 0xc)) - at<float>(a, 0xc);
    double dz = static_cast<double>(at<float>(b, 0x10)) - at<float>(a, 0x10);
    float s = at<float>(b, 0x14);
    float d = static_cast<float>(std::sqrt((dz * dz + dy * dy) + dx * dx));
    if (r >= s) {
        if (r - s > d) return r;
    } else if (s - r > d) {
        return s;
    }
    return ((r + d) + s) * x7_const_55c308;
}
RE_HOOK(0x489e40, radius_blend_489e40, "8b 44 24 08 8b 4c 24 0c d9 40 14");

// Listen +0x18 und +0x20 an +0x28 anhängen, Zähler +0x10/+0x14 um 2 erhöhen; bei Überlauf von +0x14 beide
// zurücksetzen (2 / 3) und in allen Einträgen der Liste (*p)+8 das Feld +0x20 der Objekte löschen.
// FUNCTION: STTA 0x48af10
unsigned __cdecl lists_merge_bump_48af10(void* p) {
    list_append_all(static_cast<uint8_t*>(p) + 0x28, static_cast<uint8_t*>(p) + 0x18);
    list_append_all(static_cast<uint8_t*>(p) + 0x28, static_cast<uint8_t*>(p) + 0x20);
    at<uint32_t>(p, 0x10) += 2;
    uint32_t old = at<uint32_t>(p, 0x14);
    uint32_t nw = old + 2;
    if (nw >= old) {
        at<uint32_t>(p, 0x14) = nw;
        return old;
    }
    at<uint32_t>(p, 0x10) = 2;
    at<uint32_t>(p, 0x14) = 3;
    void* head = static_cast<uint8_t*>(at<void*>(p, 0)) + 8;
    for (void* n = list_first(head); n; n = list_next(static_cast<uint8_t*>(at<void*>(p, 0)) + 8, n))
        at<int>(at<void*>(n, 8), 0x20) = 0;
    return 0;
}
RE_HOOK(0x48af10, lists_merge_bump_48af10, "56 8b 74 24 08 57 8d 46 18");

// Eintrag nach dem Feld +0x20 (float) sortiert in die Liste +0x18 einfügen.
// FUNCTION: STTA 0x48b250
int __cdecl sorted_insert_f20_48b250(void* owner, void* item) {
    void* list = static_cast<uint8_t*>(owner) + 0x18;
    void* last = list_last(list);
    if (last && at<float>(last, 0x20) > at<float>(item, 0x20)) {
        void* n = list_first(list);
        while (!(at<float>(n, 0x20) >= at<float>(item, 0x20))) n = list_next(list, n);
        return list_push_back(n, item);
    }
    return list_push_back(list, item);
}
RE_HOOK(0x48b250, sorted_insert_f20_48b250, "8b 44 24 04 56 57 8d 70 18");

// Manhattan-Abstand zum Objekt in 0x5b313c; merkt sich das nächste Objekt in 0x5b3140/0x5b3114. Rückgabe in ST0.
// FUNCTION: STTA 0x48b320
double __cdecl track_nearest_manhattan_48b320(void* item) {
    void* ref = x7_g_5b313c;
    double dx = static_cast<double>(at<float>(ref, 0x10)) - at<float>(item, 0x10);
    float dy = at<float>(ref, 0x14) - at<float>(item, 0x14);
    float dz = at<float>(ref, 0x18) - at<float>(item, 0x18);
    const float mn = g_volume_min;
    if (!(dx >= mn)) dx = -dx;
    float ady = dy;
    if (!(dy >= mn)) ady = -dy;
    double sum = dx + ady;
    float adz = dz;
    if (!(dz >= mn)) adz = -dz;
    sum = sum + adz;
    if (x7_g_5b3140 == nullptr || !(sum >= x7_g_5b3114)) {
        x7_g_5b3114 = static_cast<float>(sum);
        x7_g_5b3140 = item;
    }
    return sum;
}
RE_HOOK(0x48b320, track_nearest_manhattan_48b320, "83 ec 0c a1 3c 31 5b 00 8b 4c 24 10");

// Verbindung zwischen den Listen a und b (Objekt mit +0xc/+0x10 == a/b in beliebiger Reihenfolge) in beiden Listen
// aushängen und freigeben.
// FUNCTION: STTA 0x48b950
int __cdecl link_remove_48b950(int, void* a, void* b) {
    void* it = list_first(a);
    if (!it) return 0;
    do {
        void* o = at<void*>(it, 8);
        if ((at<void*>(o, 0xc) == a && at<void*>(o, 0x10) == b) ||
            (at<void*>(o, 0x10) == a && at<void*>(o, 0xc) == b)) {
            for (void* n = list_first(b); n; n = list_next(b, n)) {
                if (at<void*>(n, 8) == o) {
                    list_delete(it);
                    list_delete(n);
                    return heap_free(o);
                }
            }
        }
        it = list_next(a, it);
    } while (it);
    return 0;
}
RE_HOOK(0x48b950, link_remove_48b950, "53 55 56 8b 74 24 14 57");

// Zeilentyp nach dem ersten Zeichen ohne führende Leerzeichen/Tabs: '/' 1, 'N' 2, 'L' 3, 'F' 4, 'B' 5, 'A' 6, '*' 7.
// FUNCTION: STTA 0x48bf90
int __cdecl line_kind_48bf90(const char* s) {
    unsigned i = 0;
    while ((s[i] == ' ' || s[i] == '\t') && i < 3000) ++i;
    switch (s[i]) {
        case '*':
            return 7;
        case '/':
            return 1;
        case 'A':
            return 6;
        case 'B':
            return 5;
        case 'F':
            return 4;
        case 'L':
            return 3;
        case 'N':
            return 2;
        default:
            return 0;
    }
}
RE_HOOK(0x48bf90, line_kind_48bf90, "8b 54 24 04 33 c9 8a 04 11 3c 20");

// Quelle q als Herkunft von p merken (+0x64). Hat q eine Richtung (+0x60), wird sie nach p kopiert (+0x50..+0x5c).
// FUNCTION: STTA 0x48db10
int __cdecl source_set_48db10(void* p, void* q) {
    if (at<int>(q, 0x60) == 0) {
        at<void*>(p, 0x64) = q;
        at<int>(p, 0x60) = 0;
        return bt_log(static_cast<const char*>(x7_ptr(0x56ab88)), static_cast<uint8_t*>(q) + 8);
    }
    at<int>(p, 0x50) = at<int>(q, 0x50);
    at<int>(p, 0x54) = at<int>(q, 0x54);
    at<int>(p, 0x58) = at<int>(q, 0x58);
    at<int>(p, 0x5c) = at<int>(q, 0x5c);
    at<int>(p, 0x60) = 1;
    at<void*>(p, 0x64) = q;
    return bt_log(static_cast<const char*>(x7_ptr(0x56ab5c)), static_cast<uint8_t*>(q) + 8,
                  static_cast<double>(at<float>(q, 0x50)), static_cast<double>(at<float>(q, 0x54)));
}
RE_HOOK(0x48db10, source_set_48db10, "8b 44 24 08 8b 48 60 85 c9");

// Gegenstück zu source_set_48db10: Richtung von p an die bisherige Quelle (+0x64) zurückgeben, falls diese nicht q ist.
// FUNCTION: STTA 0x48dba0
int __cdecl source_release_48dba0(void* p, void* q) {
    void* cur = at<void*>(p, 0x64);
    if (cur != q) {
        if (!cur) {
            at<void*>(p, 0x64) = nullptr;
            return 0;
        }
        if (at<int>(p, 0x60) != 0) {
            at<int>(cur, 0x50) = at<int>(p, 0x50);
            at<int>(cur, 0x54) = at<int>(p, 0x54);
            at<int>(cur, 0x58) = at<int>(p, 0x58);
            at<int>(at<void*>(p, 0x64), 0x5c) = at<int>(p, 0x5c);
            at<int>(at<void*>(p, 0x64), 0x60) = 1;
            int r = bt_log(static_cast<const char*>(x7_ptr(0x56abd8)), static_cast<uint8_t*>(at<void*>(p, 0x64)) + 8,
                           static_cast<double>(at<float>(p, 0x50)), static_cast<double>(at<float>(p, 0x54)));
            at<void*>(p, 0x64) = nullptr;
            return r;
        }
    }
    int r = 0;
    if (cur) r = bt_log(static_cast<const char*>(x7_ptr(0x56abb0)), static_cast<uint8_t*>(cur) + 8);
    at<void*>(p, 0x64) = nullptr;
    return r;
}
RE_HOOK(0x48dba0, source_release_48dba0, "8b 4c 24 08 56 8b 74 24 08 8b 46 64");

// Feld-Array (+0x48, Stride 0x20, Anzahl +0x68) verdichten: Einträge mit +0x1c == 0 entfernen. Rückgabe: alte Anzahl.
// FUNCTION: STTA 0x48e620
unsigned __cdecl array_compact_48e620(void* p) {
    uint32_t count = at<uint32_t>(p, 0x68);
    uint32_t kept = 0;
    if (count == 0) {
        at<uint32_t>(p, 0x68) = 0;
        return 0;
    }
    uint32_t src = 0, dst = 0;
    for (uint32_t i = 0; i < at<uint32_t>(p, 0x68); ++i) {
        uint8_t* base = at<uint8_t*>(p, 0x48);
        if (at<int>(base + src, 0x1c) != 0) {
            if (i != kept) std::memcpy(base + dst, base + src, 0x20);
            ++kept;
            dst += 0x20;
        }
        src += 0x20;
    }
    count = at<uint32_t>(p, 0x68);
    at<uint32_t>(p, 0x68) = kept;
    return count;
}
RE_HOOK(0x48e620, array_compact_48e620, "51 8b 54 24 08 53 55 33 db");

// Pro Eintrag des Arrays (+0x48, Stride 0x20): +0x1c auf das Objekt zu Handle +0x18 setzen, wenn dieses Objekt die
// Nachricht 0x21c verneint; mit skip != 0 überall 0. Rückgabe: Anzahl.
// FUNCTION: STTA 0x48e690
unsigned __cdecl array_resolve_handles_48e690(int, void* p, int skip) {
    uint32_t i = 0;
    if (at<uint32_t>(p, 0x68) != 0) {
        uint32_t off = 0;
        do {
            int obj = 0;
            if (skip == 0) {
                obj = send_11a_49ad60(at<int>(at<uint8_t*>(p, 0x48) + off, 0x18));
                if (obj != 0 && input_dispatch(at<int>(x7_ptr(obj), 0xcc), 0x21c, 0, 0) != 0) obj = 0;
            }
            ++i;
            at<int>(at<uint8_t*>(p, 0x48) + off, 0x1c) = obj;
            off += 0x20;
        } while (i < at<uint32_t>(p, 0x68));
    }
    return at<uint32_t>(p, 0x68);
}
RE_HOOK(0x48e690, array_resolve_handles_48e690, "53 8b 5c 24 0c 55 33 ed");

// Vergleichsfunktion für zwei Zeiger auf Objektzeiger: erst nach dem Wert +0x88 des ersten Eintrags der Liste +0xd0
// (fehlt der Eintrag, der Wert aus 0x55c530), bei Gleichstand nach +0x10 (unsigned) mit Ergebnis -1 / 1.
// FUNCTION: STTA 0x48e7f0
int __cdecl compare_by_list_value_48e7f0(void** a, void** b) {
    void* n = list_first(static_cast<uint8_t*>(*a) + 0xd0);
    list_first(static_cast<uint8_t*>(*b) + 0xd0);
    float v = x7_const_55c530;
    if (n) v = at<float>(n, 0x88);
    float r = v - v;
    if (r < g_volume_min || r > g_volume_min) {
        int bits;
        std::memcpy(&bits, &r, 4);
        return bits;
    }
    return at<uint32_t>(*b, 0x10) < at<uint32_t>(*a, 0x10) ? -1 : 1;
}
RE_HOOK(0x48e7f0, compare_by_list_value_48e7f0, "53 56 57 8b 7c 24 10 8b 07");

// Teilchen aus Quelle q nach p initialisieren (+0x40/+0x44, Zähler +0x20, vier mal vier Bytes ab +0x48 = 255 / n).
// FUNCTION: STTA 0x48f4c0
int __cdecl particle_init_48f4c0(void* p, void* q) {
    void* r = at<void*>(q, 0x3c);
    double t = (static_cast<double>(at<float>(q, 0x34)) * x7_const_55c5bc) * at<float>(r, 0x70);
    double v = t + at<float>(r, 0x6c);
    at<float>(p, 0x40) = static_cast<float>(v);
    at<float>(p, 0x44) = static_cast<float>(v);
    float fs = frame_seconds_avg();
    at<float>(p, 0x20) = static_cast<float>(static_cast<double>(fs) * at<float>(q, 0x40) + at<float>(p, 0x20));
    uint32_t d = 1;
    if (at<float>(q, 0x34) > g_float_one) d = static_cast<uint32_t>(static_cast<int>(at<float>(q, 0x34)));
    uint8_t b = static_cast<uint8_t>(0xffu / d);
    for (int k = 0; k < 16; ++k) at<uint8_t>(p, 0x48 + k) = b;
    return 1;
}
RE_HOOK(0x48f4c0, particle_init_48f4c0, "56 8b 74 24 0c 57 8b 7c 24 0c");

// Alle Einträge der Liste +8, deren Objekt (+8) das Bit 2 in +8 nicht hat, nach vorn in die Liste +0x10 verschieben.
// 0, wenn die Liste leer ist, sonst 1.
// FUNCTION: STTA 0x48ff00
int __cdecl list_move_unflagged_48ff00(void* p) {
    void* head = static_cast<uint8_t*>(p) + 8;
    void* it = list_first(head);
    void* keep = nullptr;
    if (!it) return 0;
    for (;;) {
        void* rec = at<void*>(it, 8);
        void* next;
        if ((at<uint8_t>(rec, 8) & 2) == 0) {
            at<int>(it, 0xc) = 0;
            list_remove(it);
            list_push_front(static_cast<uint8_t*>(p) + 0x10, it);
            next = keep ? list_next(head, keep) : list_first(head);
        } else {
            keep = it;
            next = list_next(head, it);
        }
        it = next;
        if (!it) return 1;
    }
}
RE_HOOK(0x48ff00, list_move_unflagged_48ff00, "8b 44 24 04 53 55 56 8d 68 08");

// ---- Runde w8_2 (Pakete 0x48)

namespace {
auto* const heap_alloc = re::orig<void* __cdecl(int heap, int size)>(0x532310);
auto* const heap_alloc_zero = re::orig<void* __cdecl(int heap, int size)>(0x5323e0);
auto* const heap_init = re::orig<void* __cdecl(void*, uint32_t, const char*)>(0x532210);
auto* const memcpy_backward_545550 = re::orig<void* __cdecl(void*, const void*, int)>(0x545550);
int& g_5b2928 = re::global<int>(0x5b2928);
int& g_5b2474 = re::global<int>(0x5b2474);

// Zuordnung Bit in +0xc -> ID des Kontrollkästchens (Bits 24 bis 31).
struct DlgFlagBit {
    uint32_t bit;
    int id;
};
const DlgFlagBit kDlgFlagBits[] = {
    {0x1000000u, 0x42b},  {0x2000000u, 0x432},  {0x4000000u, 0x431},  {0x8000000u, 0x42c},
    {0x10000000u, 0x42d}, {0x20000000u, 0x42e}, {0x40000000u, 0x42f}, {0x80000000u, 0x430},
};
}  // namespace

// Callback 0x488460 über die Einträge der Liste l mit dem Zeiger auf den dritten Parameter als Zusatzwert.
// FUNCTION: STTA 0x488480
int __cdecl foreach_others_cb_488460_488480(void* a, void* l, int c) {
    return list_foreach_others_48d950(a, l, reinterpret_cast<ListCb4>(0x488460), reinterpret_cast<int>(&c));
}
RE_HOOK(0x488480, foreach_others_cb_488460_488480, "8b 4c 24 08 8b 54 24 04 8d 44 24 0c");

// Wie 0x488480, vorher Bit 31 in l+0xc setzen (c == 0) oder löschen (c != 0).
// FUNCTION: STTA 0x4884a0
int __cdecl set_flag31_foreach_4884a0(void* a, void* l, int c) {
    set_flag_bit31_4884e0(l, c == 0);
    return list_foreach_others_48d950(a, l, reinterpret_cast<ListCb4>(0x488460), reinterpret_cast<int>(&c));
}
RE_HOOK(0x4884a0, set_flag31_foreach_4884a0, "56 8b 74 24 10 33 c0 85 f6");

// g_5b2928 = v, g_5b2474 = 0, Callback 0x488140 über die Einträge von a; Rückgabe g_5b2474 (setzt der Callback).
// FUNCTION: STTA 0x488110
int __cdecl foreach_result_488110(void* a, int v) {
    g_5b2928 = v;
    g_5b2474 = 0;
    list_foreach_48d900(a, reinterpret_cast<ListCb4>(0x488140), 0);
    return g_5b2474;
}
RE_HOOK(0x488110, foreach_result_488110, "8b 4c 24 04 8b 44 24 08 6a 00");

// Wurzel der Liste a+0x1c freigeben (tree_free_489be0 ab dem ersten Knoten), dann die Liste leeren. 0, wenn leer.
// FUNCTION: STTA 0x489c30
int __cdecl tree_free_list_1c_489c30(void* a) {
    void* l = static_cast<uint8_t*>(a) + 0x1c;
    void* n = list_first(l);
    if (!n) return 0;
    tree_free_489be0(a, n);
    return list_init(l);
}
RE_HOOK(0x489c30, tree_free_list_1c_489c30, "56 57 8b 7c 24 0c 8d 77 1c 56");

// Wie 0x489c30 für die Liste a+0x24.
// FUNCTION: STTA 0x489c60
int __cdecl tree_free_list_24_489c60(void* a) {
    void* l = static_cast<uint8_t*>(a) + 0x24;
    void* n = list_first(l);
    if (!n) return 0;
    tree_free_489be0(a, n);
    return list_init(l);
}
RE_HOOK(0x489c60, tree_free_list_24_489c60, "56 57 8b 7c 24 0c 8d 77 24 56");

// Einträge a+0x48 (0x20 Byte je Eintrag) aus b+0x48 übernehmen, höchstens a+0x6c Stück; a+0x68 = Anzahl.
// Rückgabe wie memcpy_backward_545550.
// FUNCTION: STTA 0x48e700
void* __cdecl copy_entries_48e700(void* a, void* b) {
    uint32_t n = at<uint32_t>(b, 0x68);
    if (at<uint32_t>(a, 0x6c) < n) n = at<uint32_t>(a, 0x6c);
    void* r = memcpy_backward_545550(at<void*>(a, 0x48), at<void*>(b, 0x48), static_cast<int>(n << 5));
    at<uint32_t>(a, 0x68) = n;
    return r;
}
RE_HOOK(0x48e700, copy_entries_48e700, "8b 4c 24 08 56 57 8b 7c 24 0c");

// Liste dst leeren und für jeden Knoten der Kette src (Nachfolger +0x14) einen Knoten aus self (48aec0) mit Wert
// +8 = src+0x10 vorn in dst einhängen. Rückgabe: Ergebnis der letzten Operation (EAX), 0 bei fehlendem Knoten.
// FUNCTION: STTA 0x48ae30
int __cdecl list_clone_48ae30(void* self, void* src, void* dst) {
    int r = list_init(dst);
    for (void* s = src; s; s = at<void*>(s, 0x14)) {
        void* n = list_pop_first_30_48aec0(self);
        if (n) {
            at<int>(n, 8) = at<int>(s, 0x10);
            r = list_push_front(dst, n);
        } else {
            r = 0;
        }
    }
    return r;
}
RE_HOOK(0x48ae30, list_clone_48ae30, "56 57 8b 7c 24 14 57 e8 f4 10 0b 00");

// Eintrag der Tabelle a+0x48 (0x20 Byte je Eintrag, Anzahl a+0x68) mit dem größten Wert +0x1c (ungleich 0) nach
// compare_by_58_48dc40; *out_index (wenn nicht 0) = sein Index. Rückgabe: dieser Wert +0x1c oder 0.
// FUNCTION: STTA 0x48e740
void* __cdecl best_entry_48e740(void* a, uint32_t* out_index) {
    void* best = nullptr;
    const uint32_t count = at<uint32_t>(a, 0x68);
    if (count == 0) return nullptr;
    uint32_t i = 0;
    do {
        void* item = at<void*>(at<void*>(a, 0x48), static_cast<int>(i * 0x20 + 0x1c));
        if (item) {
            bool take = best == nullptr;
            if (!take) {
                void* cur = best;
                void* cand = item;
                take = compare_by_58_48dc40(&cur, &cand) > 0;
            }
            if (take) {
                best = item;
                if (out_index) *out_index = i;
            }
        }
        ++i;
    } while (i < at<uint32_t>(a, 0x68));
    return best;
}
RE_HOOK(0x48e740, best_entry_48e740, "51 56 57 8b 7c 24 10 33 c0 33 f6");

// Netzwerk-Speicherblock anlegen: Block aus der Halde heap (size Byte), darin eine Halde "BSTAR_NetMB" und ein
// 0x3c3c Byte großes Objekt (+0 = p3, +4 = die neue Halde, Listen über lists_init_48a220, Liste +8). 0 bei Fehler.
// FUNCTION: STTA 0x48b720
void* __cdecl net_heap_create_48b720(int heap, uint32_t size, int p3) {
    void* mem = heap_alloc(heap, static_cast<int>(size));
    if (!mem) return nullptr;
    void* h = heap_init(mem, size, reinterpret_cast<const char*>(0x56a958));
    if (!h) return nullptr;
    void* o = heap_alloc(static_cast<int>(reinterpret_cast<intptr_t>(h)), 0x3c3c);
    if (o) {
        at<void*>(o, 4) = h;
        at<int>(o, 0x18) = 0;
        at<int>(o, 0x14) = 0;
        at<int>(o, 0x10) = 0;
        at<int>(o, 0x3c2c) = 0;
        at<int>(o, 0x3c34) = 0;
        at<int>(o, 0) = p3;
        at<int>(o, 0x3c38) = 0;
        lists_init_48a220(o);
        list_init(static_cast<uint8_t*>(o) + 8);
    }
    return o;
}
RE_HOOK(0x48b720, net_heap_create_48b720, "8b 44 24 04 53 56 8b 74 24 10 57 56");

// Für jedes in p+0xc gesetzte Bit 24 bis 31 das zugehörige Kontrollkästchen anhaken.
// Rückgabe wie im Original: Ergebnis des letzten CheckDlgButton, sonst p+0xc.
// FUNCTION: STTA 0x485f80
int __cdecl dlg_flags_check_485f80(HWND h, void* p) {
    int r = at<int>(p, 0xc);
    for (const DlgFlagBit& e : kDlgFlagBits) {
        if (at<uint32_t>(p, 0xc) & e.bit) r = CheckDlgButton(h, e.id, 1);
    }
    return r;
}
RE_HOOK(0x485f80, dlg_flags_check_485f80, "53 8b 5c 24 0c 56 8b 74 24 0c");

// Gegenstück zu 0x485f80: Bits 24 bis 31 in p+0xc löschen und aus den Kontrollkästchen neu setzen.
// FUNCTION: STTA 0x486070
UINT __cdecl dlg_flags_read_486070(HWND h, void* p) {
    at<uint32_t>(p, 0xc) &= 0xffffffu;
    UINT r = 0;
    for (const DlgFlagBit& e : kDlgFlagBits) {
        r = IsDlgButtonChecked(h, e.id);
        if (r) at<uint32_t>(p, 0xc) |= e.bit;
    }
    return r;
}
RE_HOOK(0x486070, dlg_flags_read_486070, "53 56 8b 74 24 10 57 8b 7c 24 10");

// Datei path vollständig in einen Haldenblock lesen (heap_alloc auf heap); *out_size = Größe, 0 bei Fehler.
// Bei fehlgeschlagenem Öffnen liefert das Original zusätzlich nicht initialisierten Stapelinhalt, hier 0.
// FUNCTION: STTA 0x4872d0
void* __cdecl file_read_all_4872d0(int heap, const char* path, DWORD* out_size) {
    char name[0x104];
    strncpy_crt(name, path, 0x104);
    HANDLE f = CreateFileA(name, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    *out_size = 0;
    if (f == INVALID_HANDLE_VALUE) return nullptr;
    const DWORD size = GetFileSize(f, nullptr);
    void* buf = heap_alloc(heap, static_cast<int>(size));
    if (buf) {
        DWORD got;
        if (!ReadFile(f, buf, size, &got, nullptr)) {
            heap_free(buf);
            CloseHandle(f);
            return nullptr;
        }
        *out_size = size;
    }
    CloseHandle(f);
    return buf;
}
RE_HOOK(0x4872d0, file_read_all_4872d0, "8b 44 24 08 81 ec 08 01 00 00");

// Zweistufige Liste (a+8, Einträge +8 sind Listen): cb(a, 0, eintrag, d) für jeden Eintrag, dessen Bit 0x80 in +0x14
// nicht gesetzt ist (danach gesetzt), bis cb 0 liefert; zum Schluss Bit 0x80 überall wieder löschen. Rückgabe 0.
// FUNCTION: STTA 0x48d810
int __cdecl foreach_unvisited_48d810(void* a, ListCb4 cb, int d) {
    void* outer = static_cast<uint8_t*>(a) + 8;
    int r = 1;
    void* n = list_first(outer);
    while (n && r) {
        void* inner = at<void*>(n, 8);
        void* m = list_first(inner);
        while (m && r) {
            void* e = at<void*>(m, 8);
            if (!(at<uint8_t>(e, 0x14) & 0x80)) {
                r = cb(a, nullptr, reinterpret_cast<int>(e), d);
                at<uint32_t>(e, 0x14) |= 0x80u;
            }
            m = list_next(inner, m);
        }
        n = list_next(outer, n);
    }
    for (n = list_first(outer); n; n = list_next(outer, n)) {
        void* inner = at<void*>(n, 8);
        for (void* m = list_first(inner); m; m = list_next(inner, m))
            at<uint32_t>(at<void*>(m, 8), 0x14) &= 0xffffff7fu;
    }
    return 0;
}
RE_HOOK(0x48d810, foreach_unvisited_48d810, "83 ec 08 53 8b 5c 24 10 55 56");

// Verbindung zwischen den Listen la und lb suchen (in beiden Richtungen, Einträge +0xc/+0x10); fehlt sie, mit
// Knoten in beiden Listen anlegen (0x1c Byte aus der Halde self+4, Werte +0/+4 = 1000.0 außer bei den Bits 1 und 2
// in src+8, die sie aus src+0xc nehmen). Rückgabe: Eintrag oder 0 bei Speichermangel.
// FUNCTION: STTA 0x48bb40
void* __cdecl link_find_or_create_48bb40(void* self, void* la, void* lb, void* src) {
    for (void* n = list_first(la); n; n = list_next(la, n)) {
        void* e = at<void*>(n, 8);
        if ((at<void*>(e, 0xc) == la && at<void*>(e, 0x10) == lb) ||
            (at<void*>(e, 0x10) == la && at<void*>(e, 0xc) == lb))
            return e;
    }
    const int heap = at<int>(self, 4);
    void* n1 = heap_alloc(heap, 0xc);
    void* n2 = heap_alloc(heap, 0xc);
    void* z = heap_alloc_zero(heap, 0x1c);
    if (!n1 || !n2 || !z) return nullptr;
    at<void*>(n1, 8) = z;
    at<void*>(n2, 8) = z;
    list_push_back(la, n1);
    list_push_back(lb, n2);
    at<int>(z, 0x18) = at<int>(src, 0x14);
    const uint32_t flags = at<uint32_t>(src, 8);
    at<uint32_t>(z, 0x14) = flags;
    at<uint32_t>(z, 4) = 0x447a0000u;
    at<uint32_t>(z, 0) = 0x447a0000u;
    at<void*>(z, 0xc) = la;
    at<void*>(z, 0x10) = lb;
    at<int>(z, 8) = at<int>(src, 0x10);
    if (!(flags & 1)) at<int>(z, 4) = at<int>(src, 0xc);
    if (!(flags & 2)) at<int>(z, 0) = at<int>(src, 0xc);
    return z;
}
RE_HOOK(0x48bb40, link_find_or_create_48bb40, "53 55 56 57 8b 7c 24 18 57");

// Baum: Knoten, deren Kugel (Radius +0x14) den Punkt g_5b3124 enthält, in die Liste g_5b2934 (Zaehler g_5b2940)
// sammeln; rekursiv über +0x18, Geschwister +0x1c.
// FUNCTION: STTA 0x489170
__declspec(naked) void __cdecl collect_in_range_489170(void* node) {
    __asm {
        mov edx, dword ptr ds:[0x5b2940]
        mov eax, ds:[0x5b3118]
        cmp edx, eax
        push esi
        jz L489221
        mov esi, dword ptr [esp + 0x8]
        mov ecx, dword ptr ds:[0x5b3124]
    L48918e:
        fld dword ptr [ecx]
        fsub dword ptr [esi + 0x8]
        fld dword ptr [ecx + 0x4]
        fsub dword ptr [esi + 0xc]
        fld dword ptr [ecx + 0x8]
        fsub dword ptr [esi + 0x10]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st(0)
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st(0)
        fld dword ptr ds:[0x5b2930]
        fadd dword ptr [esi + 0x14]
        fmul dword ptr [esi + 0x14]
        fadd dword ptr ds:[0x5b292c]
        fcompp
        fstp st(0)
        fnstsw ax
        fstp st(0)
        test ah, 0x41
        fstp st(0)
        jnz L489221
        mov eax, dword ptr [esi + 0x20]
        test eax, eax
        jz L4891f1
        mov ecx, dword ptr ds:[0x5b2934]
        mov dword ptr [ecx + edx*4], eax
        mov eax, ds:[0x5b2940]
        mov ecx, dword ptr ds:[0x5b3124]
        inc eax
        mov ds:[0x5b2940], eax
    L4891f1:
        mov eax, dword ptr [esi + 0x18]
        test eax, eax
        jz L489207
        push eax
        mov eax, 0x489170
        call eax
        mov ecx, dword ptr ds:[0x5b3124]
        add esp, 0x4
    L489207:
        mov esi, dword ptr [esi + 0x1c]
        test esi, esi
        jz L489221
        mov edx, dword ptr ds:[0x5b2940]
        mov eax, ds:[0x5b3118]
        cmp edx, eax
        jnz L48918e
    L489221:
        pop esi
        ret
    }
}
RE_HOOK(0x489170, collect_in_range_489170, "8b 15 40 29 5b 00 a1 18 31 5b 00");

// Lage von c zur Strecke a-b: 1 (links bzw. weiter weg), 0 (c im Abschnitt), -1 sonst.
// FUNCTION: STTA 0x4888f0
__declspec(naked) int __cdecl orient_cmp_4888f0(const float* a, const float* b, const float* c) {
    __asm {
        push ecx
        mov ecx, dword ptr [esp + 0xc]
        mov eax, dword ptr [esp + 0x8]
        fld dword ptr [ecx]
        fsub dword ptr [eax]
        fstp dword ptr [esp + 0x8]
        fld dword ptr [ecx + 0x4]
        fsub dword ptr [eax + 0x4]
        mov ecx, dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0xc]
        fld dword ptr [ecx]
        fsub dword ptr [eax]
        fstp dword ptr [esp]
        fld dword ptr [ecx + 0x4]
        fsub dword ptr [eax + 0x4]
        fst dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x8]
        fld dword ptr [esp]
        fmul dword ptr [esp + 0xc]
        fld st(1)
        fcomp st(1)
        fnstsw ax
        test ah, 0x41
        jnz L488943
        fstp st(0)
        fstp st(0)
        mov eax, 0x1
        pop ecx
        ret
    L488943:
        fxch st(1)
        fcomp st(1)
        fnstsw ax
        test ah, 0x1
        fstp st(0)
        jnz L4889b2
        fld dword ptr [esp]
        fmul dword ptr [esp + 0x8]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jnz L4889b2
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0xc]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jnz L4889b2
        fld dword ptr [esp + 0xc]
        fmul dword ptr [esp + 0xc]
        fld dword ptr [esp + 0x8]
        fmul dword ptr [esp + 0x8]
        faddp st(1), st(0)
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp]
        fmul dword ptr [esp]
        faddp st(1), st(0)
        fcompp
        fnstsw ax
        test ah, 0x41
        jnz L4889ae
        mov eax, 0x1
        pop ecx
        ret
    L4889ae:
        xor eax, eax
        pop ecx
        ret
    L4889b2:
        or eax, 0xffffffff
        pop ecx
        ret
    }
}
RE_HOOK(0x4888f0, orient_cmp_4888f0, "51 8b 4c 24 0c 8b 44 24 08 d9 01");

// ---- Paket w9_13
namespace {
inline int p2i(const void* p) {
    return static_cast<int>(reinterpret_cast<uintptr_t>(p));
}
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const tree_leaf_reset_field_ec_54a500 = re::orig<void __cdecl(void*)>(0x54a500);
auto* const send_12f_48dc90 = re::orig<int __cdecl(int, const char*)>(0x48dc90);
auto* const global_5b7b3c_get = re::orig<int __cdecl()>(0x4b08d0);
auto* const copy_fields_38_to_block_4b1430 = re::orig<void* __cdecl(void*, void*)>(0x4b1430);
auto* const floats7_add_4b13e0 = re::orig<float* __cdecl(float*, const float*, const float*)>(0x4b13e0);
auto* const unit_type_entry = re::orig<int __cdecl(int)>(0x49b770);
auto* const fill_bytes_backward_5455a0 = re::orig<void* __cdecl(void*, int, int)>(0x5455a0);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);  // Rückgabe in ST0
int& g_message_queue_5b1f20 = re::global<int>(0x5b1f20);
}  // namespace

// FUNCTION: STTA 0x481ba0
int __cdecl free_lists_and_post_2_481ba0() {
    free_lists_4873d0();
    return message_queue_add_norc_5381f0(g_message_queue_5b1f20, 2, 0, 0);
}
RE_HOOK(0x481ba0, free_lists_and_post_2_481ba0, "e8 2b 58 00 00 a1 20 1f 5b 00");

// FUNCTION: STTA 0x48d9e0
int __cdecl object_free_48d9e0(void* p) {
    tree_leaf_reset_field_ec_54a500(at<void*>(p, 0x3c30));
    return heap_free(at<void*>(p, 0));
}
RE_HOOK(0x48d9e0, object_free_48d9e0, "56 8b 74 24 08 8b 86 30 3c 00 00");

// Bits 22..25 in beiden Richtungen der Verbindung p (+0xc/+0x10) setzen; Rückgabe der alten Zahl aus +8.
// FUNCTION: STTA 0x488330
int __cdecl link_set_bits22_488330(void* a, void* p, int v) {
    int old = at<int>(p, 8);
    if (old != v) {
        uint32_t bits = static_cast<uint32_t>(v) << 0x16;
        slots_update_bits_4882c0(a, at<void*>(p, 0xc), at<void*>(p, 0x10), 0x3c00000, bits);
        slots_update_bits_4882c0(a, at<void*>(p, 0x10), at<void*>(p, 0xc), 0x3c00000, bits);
        old = at<int>(p, 8);
        at<int>(p, 8) = v;
    }
    return old;
}
RE_HOOK(0x488330, link_set_bits22_488330, "53 8b 5c 24 10 56 8b 74 24 10");

// Alle vier Tests vec_test_480c20 (gegen b, c, d, e mit f) müssen 1 ergeben.
// FUNCTION: STTA 0x480ca0
int __cdecl vec_test4_480ca0(void* a, const float* b, const float* c, const float* d, const float* e, const float* f) {
    if (!vec_test_480c20(a, b, f)) return 0;
    if (!vec_test_480c20(a, c, f)) return 0;
    if (!vec_test_480c20(a, d, f)) return 0;
    return vec_test_480c20(a, e, f) != 0 ? 1 : 0;
}
RE_HOOK(0x480ca0, vec_test4_480ca0, "8b 44 24 08 56 8b 74 24 1c 57");

// Richtungsbit (+0x14 Bit 2) der Verbindung p umschalten, wenn v zum aktuellen Zustand passt; Rückgabe v oder (v == 0).
// FUNCTION: STTA 0x488240
unsigned __cdecl link_set_dir_488240(void* a, void* p, unsigned v) {
    unsigned isz = v == 0 ? 1u : 0u;
    if ((((~at<uint32_t>(p, 0x14)) >> 2) & 1u) != isz) return v;
    uint32_t clear = v != 0 ? 2u : 0u;
    uint32_t set = v != 1 ? 2u : 0u;
    slots_update_bits_4882c0(a, at<void*>(p, 0xc), at<void*>(p, 0x10), clear, set);
    slots_update_bits_4882c0(a, at<void*>(p, 0x10), at<void*>(p, 0xc), clear, set);
    at<uint32_t>(p, 0x14) ^= 4;
    return isz;
}
RE_HOOK(0x488240, link_set_dir_488240, "8b 44 24 0c 57 8b 7c 24 0c 33 c9");

// FUNCTION: STTA 0x48e890
int __cdecl send_prog_list_48e890(int a) {
    int buf[40];
    int h = send_12f_48dc90(a, reinterpret_cast<const char*>(0x56ac58));
    if (!h) return h;
    array_resolve_handles_48e690(a, x7_ptr(h), 0);
    array_compact_48e620(x7_ptr(h));
    unsigned n = static_cast<unsigned>(collect_nonzero_entries_48e7b0(x7_ptr(h), buf));
    int r = input_dispatch(a, 0x11e, 0, 0);
    for (unsigned i = 0; i < n; ++i) r = input_dispatch(a, 0x11f, buf[i], 0);
    return r;
}
RE_HOOK(0x48e890, send_prog_list_48e890, "81 ec a0 00 00 00 53 56 57");

// Eintrag q aus der Liste p+8 entfernen: alle Verbindungen lösen, Knoten und Eintrag freigeben.
// FUNCTION: STTA 0x48b9e0
int __cdecl list_remove_item_48b9e0(int p, int q) {
    void* head = x7_ptr(p + 8);
    void* node = list_first(head);
    while (node) {
        if (at<int>(node, 8) == q) break;
        node = list_next(head, node);
    }
    if (!node) return 0;
    void* item = x7_ptr(q);
    void* l;
    while ((l = list_first(item)) != nullptr) {
        void* link = at<void*>(l, 8);
        int other = at<int>(link, 0xc);
        if (other == q) other = at<int>(link, 0x10);
        link_remove_48b950(p, item, x7_ptr(other));
    }
    list_delete(node);
    return heap_free(item);
}
RE_HOOK(0x48b9e0, list_remove_item_48b9e0, "8b 44 24 04 53 55 56 8d 58 08");

// Zeiger p aus den Zeigerfeldern (+0x28, Anzahl im ersten Wort) der Nachbarn lösen und umgekehrt.
// Rückgabe 1, wenn p in irgendeinem Nachbarfeld gefunden wurde.
// FUNCTION: STTA 0x48ac00
int __cdecl unlink_back_refs_48ac00(int a, void* p) {
    int flag = 0;
    if (!a || !p || !at<uint32_t>(p, 0x24)) return 0;
    const uint32_t self = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p));
    for (;;) {
        void* edi = at<void**>(p, 0x28)[0];
        if (edi) {
            uint32_t* arr = at<uint32_t*>(edi, 0x28);
            if (arr) {
                uint32_t n = arr[0];
                uint32_t i = 0;
                for (; i < n; ++i) {
                    if (arr[1 + i] == self) {
                        flag = 1;
                        break;
                    }
                }
                if (flag) {
                    if (n <= 1) {
                        heap_free(arr);
                        at<void*>(edi, 0x28) = nullptr;
                    } else {
                        uint32_t k = i + 1;
                        if (k < n) {
                            do {
                                uint32_t* a2 = at<uint32_t*>(edi, 0x28);
                                ++k;
                                a2[k - 1] = a2[k];
                            } while (k < n);
                        }
                        --at<uint32_t*>(edi, 0x28)[0];
                    }
                    uint32_t cnt = at<uint32_t>(p, 0x24);
                    if (cnt) {
                        uint32_t j = 0, off = 0;
                        const uint32_t e = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(edi));
                        for (;;) {
                            uint32_t* base = at<uint32_t*>(p, 0x28);
                            if (base[j] == e) {
                                ++off;
                                if (--cnt == 0) {
                                    heap_free(base);
                                    at<void*>(p, 0x28) = nullptr;
                                    break;
                                }
                            }
                            base[j] = base[off];
                            ++off;
                            ++j;
                            if (!(j < at<uint32_t>(p, 0x24))) break;
                        }
                    }
                    at<uint32_t>(p, 0x24) = cnt;
                }
            }
        }
        if (at<uint32_t>(p, 0x24) == 0) return flag;
    }
}
RE_HOOK(0x48ac00, unlink_back_refs_48ac00, "51 8b 44 24 08 55 33 ed");

// Eintrag idx = obj+0x1c der Tabelle global_5b7b3c (je 0x9c Byte): sendet 0x233 mit dem Block, 0x23c bei Typ 0x87/0x88.
// FUNCTION: STTA 0x488000
int __cdecl unit_send_pos_488000(void* obj) {
    float b38[7];
    float b1c[7];
    int g = global_5b7b3c_get();
    uint8_t* e = reinterpret_cast<uint8_t*>(g) + at<int>(obj, 0x1c) * 0x9c;
    int r = at<int>(e, 0x94);
    if (r & 0x10000) {
        if ((r & 0x14) == 0) {
            copy_fields_38_to_block_4b1430(b38, e);
        } else {
            int g2 = global_5b7b3c_get();
            unsigned idx = ((~static_cast<unsigned>(at<int>(e, 0x94)) & 2u) | 0xf4u) >> 1;
            copy_fields_38_to_block_4b1430(b38, reinterpret_cast<uint8_t*>(g2) + idx * 0x9c);
            copy_fields_38_to_block_4b1430(b1c, e);
            floats7_add_4b13e0(b38, b38, b1c);
            int* name = reinterpret_cast<int*>(unit_type_entry(at<int>(obj, 0x1c)));
            bt_log(reinterpret_cast<const char*>(0x56a844), *name);
        }
        r = input_dispatch(at<int>(obj, 0xcc), 0x233, p2i(b38), 0);
    }
    if (at<int>(e, 0) == 0x87) r = input_dispatch(at<int>(obj, 0xcc), 0x23c, 0xbe, 0);
    if (at<int>(e, 0) == 0x88) r = input_dispatch(at<int>(obj, 0xcc), 0x23c, 0xa7, 0);
    return r;
}
RE_HOOK(0x488000, unit_send_pos_488000, "83 ec 38 56 57 8b 7c 24 44");

// Punkt pt (x, y) im Polygon p (Eckenzeiger a+0x14[p+0x30 ...], Anzahl p+0x2c, Box +0x4c..+0x58, Ecken ab +0x10).
// FUNCTION: STTA 0x489230
int __cdecl point_in_polygon_489230(void* a, void* p, const float* pt) {
    if (!(at<float>(p, 0x58) >= pt[1])) return 0;
    if (at<float>(p, 0x50) > pt[1]) return 0;
    if (at<float>(p, 0x4c) > pt[0]) return 0;
    if (!(at<float>(p, 0x54) >= pt[0])) return 0;
    uint32_t count = at<uint32_t>(p, 0x2c);
    uint32_t start = at<uint32_t>(p, 0x30);
    void** verts = at<void**>(a, 0x14) + start;
    if (count == 0) return 0;
    const float* prev = reinterpret_cast<const float*>(static_cast<uint8_t*>(verts[count - 1]) + 0x10);
    int prev_ge = prev[1] >= pt[1] ? 1 : 0;
    int inside = 0;
    for (uint32_t i = 0; i < count; ++i) {
        const float* cur = reinterpret_cast<const float*>(static_cast<uint8_t*>(verts[i]) + 0x10);
        int cur_ge = cur[1] >= pt[1] ? 1 : 0;
        if (cur_ge != prev_ge) {
            double A = (static_cast<double>(prev[0]) - cur[0]) * (static_cast<double>(cur[1]) - pt[1]);
            double B = (static_cast<double>(prev[1]) - cur[1]) * (static_cast<double>(cur[0]) - pt[0]);
            int le = !(B > A) ? 1 : 0;
            if (le == cur_ge) inside = !inside;
        }
        prev = cur;
        prev_ge = cur_ge;
    }
    return inside ? 1 : 0;
}
RE_HOOK(0x489230, point_in_polygon_489230, "8b 4c 24 08 53 8b 5c 24 10 56");

// Mittelpunkt der Ecken (a+0x14[p+0x30 ...], Anzahl p+0x2c, Position +0x10) nach center, größter Abstand nach radius.
// FUNCTION: STTA 0x489ac0
float* __cdecl poly_centroid_radius_489ac0(void* a, void* p, float* center, float* radius) {
    float c[3] = {0, 0, 0};
    uint32_t start = at<uint32_t>(p, 0x30);
    uint32_t n = at<uint32_t>(p, 0x2c);
    void** verts = at<void**>(a, 0x14) + start;
    for (uint32_t i = 0; i < n; ++i) {
        c[0] += at<float>(verts[i], 0x10);
        c[1] += at<float>(verts[i], 0x14);
        c[2] += at<float>(verts[i], 0x18);
    }
    double inv = static_cast<double>(g_float_one) / static_cast<double>(n);
    c[0] = static_cast<float>(inv * c[0]);
    c[1] = static_cast<float>(inv * c[1]);
    c[2] = static_cast<float>(inv * c[2]);
    float maxd = 0.0f;
    for (uint32_t i = 0; i < n; ++i) {
        double d0 = static_cast<double>(c[0]) - at<float>(verts[i], 0x10);
        double d1 = static_cast<double>(c[1]) - at<float>(verts[i], 0x14);
        double d2 = static_cast<double>(c[2]) - at<float>(verts[i], 0x18);
        double s = d2 * d2 + d1 * d1 + d0 * d0;
        if (s > maxd) maxd = static_cast<float>(s);
    }
    *radius = static_cast<float>(sqrt_guarded_53c9f0(maxd));
    center[0] = c[0];
    center[1] = c[1];
    center[2] = c[2];
    return center;
}
RE_HOOK(0x489ac0, poly_centroid_radius_489ac0, "83 ec 14 8d 44 24 08 53 56");

// Strahl (Ursprung o, Richtung d) gegen die Kugel p (Mitte +0x10, Radius +0x1c); Treffer nach out_pt, Abstand^2 nach
// out_d.
// FUNCTION: STTA 0x48d540
int __cdecl ray_hit_sphere_48d540(void* a, void* p, const float* o, const float* d, float* out_pt, float* out_d) {
    (void)a;
    if (at<uint8_t>(p, 0xc) & 0x10) return 0;
    double lx = static_cast<double>(at<float>(p, 0x10)) - o[0];
    double ly = static_cast<double>(at<float>(p, 0x14)) - o[1];
    double lz = static_cast<double>(at<float>(p, 0x18)) - o[2];
    float t = static_cast<float>(lx * d[0] + lz * d[2] + ly * d[1]);
    float l2 = static_cast<float>(lz * lz + ly * ly + lx * lx);
    if (!(t >= g_volume_min)) return 0;
    double t2 = static_cast<double>(t) * t;
    float r = at<float>(p, 0x1c);
    float r2 = static_cast<float>(static_cast<double>(r) * r);
    double v = static_cast<double>(l2) - t2;
    if (!(v >= r2)) {
        if (!(t2 >= *out_d)) {
            out_pt[0] = t * d[0];
            out_pt[1] = t * d[1];
            out_pt[2] = t * d[2];
            out_pt[0] = o[0] + out_pt[0];
            out_pt[1] = o[1] + out_pt[1];
            out_pt[2] = o[2] + out_pt[2];
            *out_d = static_cast<float>(t2);
            return 1;
        }
        return 0;
    }
    if (l2 >= r2) return 0;
    *out_d = l2;
    out_pt[0] = o[0];
    out_pt[1] = o[1];
    out_pt[2] = o[2];
    return 1;
}
RE_HOOK(0x48d540, ray_hit_sphere_48d540, "56 8b 74 24 0c f6 46 0c 10");

// ---- Funktionen bis 400 Byte (Paket w10_3, Bereich 0x48) ---------------------------------------------------------
namespace {
auto* const vec3_distance_53c990 = re::orig<float __cdecl(const float*, const float*)>(0x53c990);
auto* const ref_block_new_537910 = re::orig<void* __cdecl(void*, int)>(0x537910);
auto* const sorted_entry_add_38_535c60 = re::orig<void* __cdecl(void*, int, int, void*)>(0x535c60);
auto* const view_node_create_535ce0 =
    re::orig<void* __cdecl(int, int, const int*, const int*, int, int*, uint8_t*, uint8_t*, int, int*)>(0x535ce0);
int& g_main_heap = re::global<int>(0x869d3c);
int& g_5b2460 = re::global<int>(0x5b2460);
int& g_5b2940 = re::global<int>(0x5b2940);
float& g_5b2930 = re::global<float>(0x5b2930);
int& g_5b2934 = re::global<int>(0x5b2934);
float& g_5b292c = re::global<float>(0x5b292c);
int& g_5b3118 = re::global<int>(0x5b3118);
int& g_5b3124 = re::global<int>(0x5b3124);
int& g_5b3120 = re::global<int>(0x5b3120);
uint32_t& g_5d2100 = re::global<uint32_t>(0x5d2100);
uint32_t& g_5d2064 = re::global<uint32_t>(0x5d2064);
uint32_t (&g_5d2080)[30] = re::global<uint32_t[30]>(0x5d2080);
int& g_5b1f18 = re::global<int>(0x5b1f18);
int& g_5b1f1c = re::global<int>(0x5b1f1c);
int& g_5b312c = re::global<int>(0x5b312c);
int& g_5b1ed8 = re::global<int>(0x5b1ed8);
}  // namespace

// Wenn beide Zeiger gesetzt sind und unlink_back_refs gelingt, Bits 0 und 1 in +0x20 löschen.
// FUNCTION: STTA 0x481d20
int __cdecl unlink_clear_bits_481d20(int a, void* p) {
    if (!p) return 0;  // Original: EAX undefiniert
    if (!a) return 0;
    if (!unlink_back_refs_48ac00(a, p)) return 0;
    uint32_t v = at<uint32_t>(p, 0x20) & ~3u;
    at<uint32_t>(p, 0x20) = v;
    return static_cast<int>(v);
}
RE_HOOK(0x481d20, unlink_clear_bits_481d20, "56 8b 74 24 0c 85 f6 74 1e");

// FUNCTION: STTA 0x489900
int __cdecl list_remove_item_clear_20_489900(int a, void* b) {
    int r = list_remove_item_48b9e0(a, at<int>(b, 0x20));
    at<int>(b, 0x20) = 0;
    at<int>(reinterpret_cast<void*>(a), 0x3c38) = 1;
    return r;
}
RE_HOOK(0x489900, list_remove_item_clear_20_489900, "56 8b 74 24 0c 57 8b 7c 24 0c");

// Zwei Strecken (a,b) und (c,d) schneiden sich (oder berühren sich), wenn auf beiden Seiten die Vorzeichen nicht gleich
// sind.
// FUNCTION: STTA 0x4889c0
int __cdecl segments_intersect_4889c0(const float* a, const float* b, const float* c, const float* d) {
    int s1 = orient_cmp_4888f0(a, b, c);
    int s2 = orient_cmp_4888f0(a, b, d);
    if (s1 * s2 > 0) return 0;
    int s3 = orient_cmp_4888f0(c, d, a);
    int s4 = orient_cmp_4888f0(c, d, b);
    if (s3 * s4 > 0) return 0;
    return 1;
}
RE_HOOK(0x4889c0, segments_intersect_4889c0, "53 8b 5c 24 08 55 56 8b 74 24 18");

// Eintrag nach Namen suchen, sonst laden (Datei über g_5b2460) und vorn in Liste list_5b2450 einhängen.
// FUNCTION: STTA 0x487470
void* __cdecl find_or_load_by_name_487470(const char* name) {
    void* e = find_by_name_487420(name);
    if (e) return e;
    e = heap_alloc_zero(g_5b2460, 0x118);
    if (!e) return nullptr;
    void* data = file_read_all_4872d0(g_5b2460, name, &at<DWORD>(e, 0x110));
    at<void*>(e, 0x114) = data;
    if (!data) {
        heap_free(e);
        return nullptr;
    }
    at<int>(e, 8) = 0;
    strncpy_crt(&at<char>(e, 0xc), name, 0x104);
    list_push_front(list_5b2450, e);
    return e;
}
RE_HOOK(0x487470, find_or_load_by_name_487470, "56 57 8b 7c 24 0c 57 e8 a4 ff ff ff");

// Setzt die Suchparameter in globale Felder und sammelt alle Knoten der Liste obj+0x24 (collect_in_range).
// FUNCTION: STTA 0x489410
int __cdecl collect_all_in_range_489410(void* obj, int p2, float r, int p4, int p5) {
    void* list = &at<uint8_t>(obj, 0x24);
    g_5b2940 = 0;
    void* n = list_first(list);
    if (n) {
        g_5b2930 = r + r;
        g_5b2934 = p5;
        g_5b3118 = p4;
        g_5b292c = r * r;
        g_5b3124 = p2;
        g_5b3120 = reinterpret_cast<int>(obj);
        collect_in_range_489170(n);
        for (n = list_next(list, n); n; n = list_next(list, n)) collect_in_range_489170(n);
    }
    return g_5b2940;
}
RE_HOOK(0x489410, collect_all_in_range_489410, "53 8b 5c 24 08 56 57 8d 7b 24");

// Breitensuche über die Knotenliste g_5d2080 (Länge g_5d2064, Leseposition g_5d2100): erster Knoten, der den Punkt
// enthält, sonst werden die Nachbarn (Verbindungen mit Feldern +0xc/+0x10, Bit 0 in +0xc als besucht) angehängt.
// FUNCTION: STTA 0x488e30
void* __cdecl find_node_containing_488e30(void* a, const float* pt) {
    while (g_5d2100 < g_5d2064) {
        void* node = reinterpret_cast<void*>(g_5d2080[g_5d2100]);
        g_5d2100 = g_5d2100 + 1;
        if (point_in_polygon_489230(a, node, pt)) return node;
        for (void* n = list_first(node); n; n = list_next(node, n)) {
            if (g_5d2064 < 0x1e) {
                void* link = at<void*>(n, 8);
                void* other = at<void*>(link, 0xc);
                if (other == node) other = at<void*>(link, 0x10);
                uint32_t f = at<uint32_t>(other, 0xc);
                if (!(f & 1)) {
                    at<uint32_t>(other, 0xc) = f | 1;
                    g_5d2080[g_5d2064] = reinterpret_cast<uint32_t>(other);
                    g_5d2064 = g_5d2064 + 1;
                }
            }
        }
    }
    return nullptr;
}
RE_HOOK(0x488e30, find_node_containing_488e30, "a1 00 21 5d 00 8b 0d 64 20 5d 00");

// Für alle Verbindungen von Knoten list (Feld +8) zu Nachbarn ungleich b: Verbindung b-nachbar anlegen/aktualisieren
// (Kopie der Felder +0, +4, +0x14).
// FUNCTION: STTA 0x48b890
void* __cdecl links_copy_to_48b890(int self, void* b, void* list) {
    void* n = list_first(list);
    while (n) {
        void* lk = at<void*>(n, 8);
        void* other = at<void*>(lk, 0xc);
        if (other == list) other = at<void*>(lk, 0x10);
        if (other != b) {
            uint32_t loc[6];
            fill_bytes_backward_5455a0(loc, 0, 0x18);
            loc[1] = at<uint32_t>(b, 8);
            loc[5] = 0;
            loc[0] = at<uint32_t>(other, 8);
            loc[2] = at<uint32_t>(lk, 0x14);
            loc[3] = at<uint32_t>(lk, 0);
            loc[4] = at<uint32_t>(lk, 8);
            void* nl = link_find_or_create_48bb40(reinterpret_cast<void*>(self), b, other, loc);
            at<uint32_t>(nl, 0) = at<uint32_t>(lk, 0);
            at<uint32_t>(nl, 4) = at<uint32_t>(lk, 4);
            at<uint32_t>(nl, 0x14) = at<uint32_t>(lk, 0x14);
        }
        n = list_next(list, n);
    }
    return nullptr;
}
RE_HOOK(0x48b890, links_copy_to_48b890, "8b 44 24 0c 83 ec 18 55 50");

// Lädt den Eintrag "Prog_0" und den benannten, kopiert dessen Einträge/Richtung in den Zweiten.
// FUNCTION: STTA 0x48e910
int __cdecl store_prog_direction_48e910(int a, const char* name) {
    int src = send_12f_48dc90(a, reinterpret_cast<const char*>(0x56ac58));
    int dst = send_12f_48dc90(a, name);
    if (!src || !dst) return dst;
    void* s = reinterpret_cast<void*>(src);
    void* d = reinterpret_cast<void*>(dst);
    array_resolve_handles_48e690(a, s, 0);
    array_compact_48e620(s);
    copy_entries_48e700(d, s);
    if (at<int>(s, 0x60) == 1) {
        bt_log(reinterpret_cast<const char*>(0x56ac80), &at<char>(d, 8), static_cast<double>(at<float>(s, 0x50)),
               static_cast<double>(at<float>(s, 0x54)));
        at<int>(d, 0x50) = at<int>(s, 0x50);
        at<int>(d, 0x54) = at<int>(s, 0x54);
        int e = at<int>(s, 0x58);
        at<int>(d, 0x58) = e;
        at<int>(d, 0x5c) = at<int>(s, 0x5c);
        at<int>(d, 0x60) = 1;
        return e;
    }
    int r = bt_log(reinterpret_cast<const char*>(0x56ac60), &at<char>(d, 8));
    at<int>(d, 0x60) = 0;
    return r;
}
RE_HOOK(0x48e910, store_prog_direction_48e910, "53 8b 5c 24 08 56 57 68 58 ac 56 00");

// Verbindung (b,c) entfernen und stattdessen b-d und c-d mit Abstand und Wert e anlegen.
// FUNCTION: STTA 0x48ba70
void* __cdecl link_split_48ba70(int self, void* b, void* c, void* d, int e) {
    link_remove_48b950(self, b, c);
    uint32_t loc[6];
    fill_bytes_backward_5455a0(loc, 0, 0x18);
    loc[1] = at<uint32_t>(b, 8);
    loc[0] = at<uint32_t>(d, 8);
    loc[5] = 0;
    loc[2] = 0;
    float dist = vec3_distance_53c990(&at<float>(d, 0x10), &at<float>(b, 0x10));
    at<float>(loc, 0xc) = dist;
    loc[4] = static_cast<uint32_t>(e);
    link_find_or_create_48bb40(reinterpret_cast<void*>(self), b, d, loc);
    fill_bytes_backward_5455a0(loc, 0, 0x18);
    loc[0] = at<uint32_t>(d, 8);
    loc[1] = at<uint32_t>(c, 8);
    loc[5] = 0;
    loc[2] = 0;
    dist = vec3_distance_53c990(&at<float>(d, 0x10), &at<float>(c, 0x10));
    at<float>(loc, 0xc) = dist;
    loc[4] = static_cast<uint32_t>(e);
    return link_find_or_create_48bb40(reinterpret_cast<void*>(self), c, d, loc);
}
RE_HOOK(0x48ba70, link_split_48ba70, "83 ec 18 53 8b 5c 24 24 55");

// Schwerpunkt (Felder +0x30..0x38) und Radius (+0x3c) über die Knoten der Liste this+8 berechnen.
// FUNCTION: STTA 0x48ff80
void __cdecl centroid_radius_48ff80(void* self) {
    void* list = &at<uint8_t>(self, 8);
    const uint8_t bit4 = at<uint8_t>(self, 4) & 4;
    float cnt = 0.0f;
    at<float>(self, 0x30) = 0.0f;
    at<float>(self, 0x34) = 0.0f;
    at<float>(self, 0x38) = 0.0f;
    auto pos = [&](void* n) -> const float* {
        void* item = at<void*>(n, 8);
        return bit4 ? &at<float>(item, 0x24) : &at<float>(at<void*>(item, 0x38), 0x14);
    };
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        const float* p = pos(n);
        at<float>(self, 0x30) = static_cast<float>(static_cast<double>(p[0]) + at<float>(self, 0x30));
        at<float>(self, 0x34) = static_cast<float>(static_cast<double>(p[1]) + at<float>(self, 0x34));
        at<float>(self, 0x38) = static_cast<float>(static_cast<double>(p[2]) + at<float>(self, 0x38));
        cnt = static_cast<float>(static_cast<double>(cnt) + g_float_one);
    }
    const double s = static_cast<double>(g_float_one) / static_cast<double>(cnt);
    at<float>(self, 0x30) = static_cast<float>(s * at<float>(self, 0x30));
    at<float>(self, 0x34) = static_cast<float>(s * at<float>(self, 0x34));
    at<float>(self, 0x38) = static_cast<float>(s * at<float>(self, 0x38));
    float maxv = 0.0f;
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        const float* p = pos(n);
        const double d0 = static_cast<double>(p[0]) - at<float>(self, 0x30);
        const double d1 = static_cast<double>(p[1]) - at<float>(self, 0x34);
        const double d2 = static_cast<double>(p[2]) - at<float>(self, 0x38);
        const double r = at<float>(self, 0x68);
        const double total = d2 * d2 + d1 * d1 + d0 * d0 + r * r;
        if (total > static_cast<double>(maxv)) maxv = static_cast<float>(total);
    }
    at<float>(self, 0x3c) = static_cast<float>(sqrt_guarded_53c9f0(maxv));
}
RE_HOOK(0x48ff80, centroid_radius_48ff80, "51 53 56 8b 74 24 10 57");

// Rückgabe wie das zuletzt in EAX gehaltene Feld je Fall (Original liefert keinen belegten Wert).
// FUNCTION: STTA 0x481bc0
int __cdecl init_entry_by_mode_481bc0(uint32_t* p, const uint32_t* q, uint32_t flags) {
    fill_bytes_backward_5455a0(p, 0, 0x54);
    auto copy_zero = [&]() {
        p[2] = q[0];
        p[3] = q[1];
        p[4] = q[2];
        p[8] = 0;
        p[0xb] = 0;
        p[9] = 0;
        p[6] = 0;
    };
    switch (g_5b1f18) {
        case 0:
            p[0] = static_cast<uint32_t>(g_5b312c);
            g_5b312c = g_5b312c + 1;
            p[1] = flags & 0xff00ffffu;
            p[5] = 0x40a00000u;
            copy_zero();
            return static_cast<int>(q[2]);
        case 1:
            p[0] = static_cast<uint32_t>(g_5b312c);
            g_5b312c = g_5b312c + 1;
            p[1] = (flags & 0xff01ffffu) | 0x10000u;
            break;
        case 2:
            p[0] = static_cast<uint32_t>(g_5b312c);
            g_5b312c = g_5b312c + 1;
            p[1] = (flags & 0xff02ffffu) | 0x20000u;
            p[5] = 0x40000000u;
            copy_zero();
            return static_cast<int>(q[1]);
        case 3:
            p[0] = static_cast<uint32_t>(g_5b312c);
            g_5b312c = g_5b312c + 1;
            p[1] = (static_cast<uint32_t>(g_5b1f1c + 3) << 16) | (flags & 0xff00ffffu);
            break;
        default:
            return g_5b1f18;
    }
    p[5] = 0x40000000u;
    copy_zero();
    return static_cast<int>(reinterpret_cast<uintptr_t>(p + 2));
}
RE_HOOK(0x481bc0, init_entry_by_mode_481bc0, "56 8b 74 24 08 57 33 ff 6a 54");

// Raster-Objekt (w*h Zellen) anlegen, Ansichtsknoten mit Rechteck aus +0x10/+0x14 (mal x7_const_55c308) erzeugen und
// zwei sortierte Einträge (Callbacks 0x481770, 0x481830) hinzufügen.
// FUNCTION: STTA 0x481610
void* __cdecl grid_object_create_481610(int a1, int a2, int w, int h, int a5, int a6, const int* color, int a8) {
    (void)a5;
    if (!a6) a6 = g_5b1ed8;
    uint8_t* o = static_cast<uint8_t*>(heap_alloc(g_main_heap, 0x34));
    if (color) {
        at<int>(o, 0x20) = *color;
    } else {
        at<uint8_t>(o, 0x20) = 0xff;
        at<uint8_t>(o, 0x21) = 0xff;
        at<uint8_t>(o, 0x22) = 0xff;
        at<uint8_t>(o, 0x23) = 0xff;
    }
    at<int>(o, 0x28) = a6;
    at<int>(o, 0x24) = a8;
    at<int>(o, 0x1c) = 0;
    at<int>(o, 0x14) = w;
    at<int>(o, 0x18) = h;
    at<int>(o, 0) = a1;
    at<void*>(o, 0x2c) = heap_alloc_zero(g_main_heap, w * h * 8);
    at<void*>(o, 0x30) = heap_alloc_zero(g_main_heap, w * h);
    int ofs = 0;
    for (int i = 0; i < w; ++i) {
        at<int>(at<void*>(o, 0x2c), i * 8) = 0;
        at<int>(at<void*>(o, 0x2c), i * 8 + 4) = ofs + at<int>(o, 0x30);
        ofs += h;
    }
    uint8_t* owner = reinterpret_cast<uint8_t*>(a1);
    const float f0 = static_cast<float>(static_cast<double>(at<float>(owner, 0x10)) * x7_const_55c308);
    const float f1 = static_cast<float>(static_cast<double>(at<float>(owner, 0x14)) * x7_const_55c308);
    float loc[6] = {f0, f1, -f0, -f1, f0, f1};
    void* rb = ref_block_new_537910(o, 0x34);
    void* node =
        view_node_create_535ce0(a2, 0, reinterpret_cast<const int*>(&loc[2]), reinterpret_cast<const int*>(&loc[0]), 0,
                                nullptr, owner, nullptr, 0, static_cast<int*>(rb));
    at<void*>(o, 4) = node;
    at<void*>(o, 8) = sorted_entry_add_38_535c60(node, 0x481770, 0, nullptr);
    at<void*>(o, 0xc) = sorted_entry_add_38_535c60(at<void*>(o, 4), 0x481830, 1, nullptr);
    return o;
}
RE_HOOK(0x481610, grid_object_create_481610, "83 ec 18 53 55 56 57 8b 7c 24 40");

// ---- Welle 11, Paket 1 (Funktionen bis 600 Byte, Bereich 0x48) ---------------------------------------------------
namespace {
auto* const table_instance_new_5379f0 = re::orig<uint8_t* __cdecl(int, uint8_t*, int, int, int)>(0x5379f0);
auto* const field8_inc_487540 = re::orig<int __cdecl(void*)>(0x487540);
auto* const bt_message = re::orig<void __cdecl(const char*, ...)>(0x531e60);
auto* const heap_realloc_5324d0 = re::orig<void* __cdecl(void*, int)>(0x5324d0);
void*& g_node_5d20fc = re::global<void*>(0x5d20fc);
uint8_t& g_5b188c = re::global<uint8_t>(0x5b188c);
int& g_5b311c = re::global<int>(0x5b311c);
float& g_5b3128 = re::global<float>(0x5b3128);
int& g_5b2938 = re::global<int>(0x5b2938);
const float& g_float_55c3b0 = re::global<const float>(0x55c3b0);
inline int ptr_to_int(const void* p) {
    return static_cast<int>(reinterpret_cast<uintptr_t>(p));
}
}  // namespace

// Legt die Nachrichtenwarteschlange (Tabelleneintrag 0xd2) an, initialisiert die Listen und ruft fieldc_toggle(0).
// FUNCTION: STTA 0x481b70
int __cdecl message_queue_create_481b70() {
    g_message_queue_5b1f20 = ptr_to_int(table_instance_new_5379f0(0xd2, nullptr, 0, 0, 0));
    lists_init_4873a0(at<int>(g_node_5d20fc, 4));
    return fieldc_toggle_481b10(0);
}
RE_HOOK(0x481b70, message_queue_create_481b70, "33 c0 33 c9 50 51 51 51");

// Sucht den Eintrag (+0xc == a, +8 == b) in der Liste 0x5b2458 (legt ihn an, falls er fehlt) und setzt seinen
// Namensverweis (+0x10): Name leer oder gleich dem Puffer 0x5b188c gibt den Verweis frei, sonst wird er neu gesetzt.
// FUNCTION: STTA 0x487560
int __cdecl list_5b2458_entry_set_487560(int a, int b, const char* name) {
    void* n = list_first(list_5b2458);
    while (n) {
        if (at<int>(n, 8) == b && at<int>(n, 0xc) == a) break;
        n = list_next(list_5b2458, n);
    }
    if (!n) {
        n = heap_alloc(g_5b2460, 0x14);
        if (!n) return 0;
        list_push_front(list_5b2458, n);
        at<int>(n, 0xc) = a;
        at<int>(n, 8) = b;
        at<int>(n, 0x10) = 0;
    }
    if (!name || strncmp_54e4b0(name, reinterpret_cast<const char*>(&g_5b188c), 0x104) == 0) {
        int r = refcount_release_487500(at<void*>(n, 0x10));
        at<int>(n, 0x10) = 0;
        return r;
    }
    void* d = find_or_load_by_name_487470(name);
    void* old = at<void*>(n, 0x10);
    if (old == d) return ptr_to_int(d);
    refcount_release_487500(old);
    at<void*>(n, 0x10) = d;
    return field8_inc_487540(d);
}
RE_HOOK(0x487560, list_5b2458_entry_set_487560, "53 56 57 68 58 24 5b 00");

// Verknüpft zwei Objekte gegenseitig (Zeigerfelder +0x28 mit Zähler vor den Einträgen bei a, Zähler +0x24 bei b).
// 0, wenn ein Argument fehlt, sonst immer 1.
// FUNCTION: STTA 0x48ad00
int __cdecl obj_link_pair_48ad00(uint8_t* ctx, uint8_t* a, uint8_t* b) {
    if (!ctx || !a || !b) return 0;
    uint8_t* cls = at<uint8_t*>(b, 0xb4);
    if (!(at<uint8_t>(cls, 0x40) & 0x80))
        bt_message(reinterpret_cast<const char*>(0x56a914), b + 8, cls + 0x1c, static_cast<double>(at<float>(a, 0x10)),
                   static_cast<double>(at<float>(a, 0x14)));
    uint32_t cnt = at<uint32_t>(b, 0x24);
    if (cnt) {
        uint8_t** arr = at<uint8_t**>(b, 0x28);
        for (uint32_t i = 0; i < cnt; ++i)
            if (arr[i] == a) return 1;
    }
    int* av = at<int*>(a, 0x28);
    if (!av) {
        int* nv = static_cast<int*>(heap_alloc(at<int>(ctx, 4), 8));
        at<int*>(a, 0x28) = nv;
        if (nv) {
            nv[0] = 1;
            nv[1] = ptr_to_int(b);
        }
    } else {
        int n = av[0] + 1;
        int* nv = static_cast<int*>(heap_realloc_5324d0(av, n * 4 + 4));
        if (nv) {
            at<int*>(a, 0x28) = nv;
            nv[n] = ptr_to_int(b);
            *at<int*>(a, 0x28) = n;
        }
    }
    int* bv = at<int*>(b, 0x28);
    if (!bv) {
        int* nv = static_cast<int*>(heap_alloc(at<int>(ctx, 4), 4));
        if (nv) {
            at<int*>(b, 0x28) = nv;
            nv[0] = ptr_to_int(a);
            at<int>(b, 0x24) = 1;
        }
    } else {
        int c = at<int>(b, 0x24);
        int* nv = static_cast<int*>(heap_realloc_5324d0(bv, c * 4 + 4));
        if (nv) {
            at<int*>(b, 0x28) = nv;
            nv[c] = ptr_to_int(a);
            at<int>(b, 0x24) = at<int>(b, 0x24) + 1;
        }
    }
    return 1;
}
RE_HOOK(0x48ad00, obj_link_pair_48ad00, "53 55 8b 6c 24 0c 56 85 ed 57");

// Strahl-Kugel-Test gegen den Knoten p (Mitte +8, Radius +0x14): trifft der Strahl (Start 0x5b3124, Richtung 0x5b311c),
// wird der nächste Treffer in 0x5b3128/0x5b2938 vermerkt und über +0x18 und +0x1c rekursiv abgestiegen.
// Rückgabe im Original unbestimmt (kein Aufrufer wertet sie aus), hier void.
// FUNCTION: STTA 0x4894b0
void __cdecl ray_sphere_collect_4894b0(uint8_t* p) {
    const float* P = reinterpret_cast<const float*>(g_5b3124);
    const float* D = reinterpret_cast<const float*>(g_5b311c);
    const double dx = static_cast<double>(at<float>(p, 8)) - P[0];
    const double dy = static_cast<double>(at<float>(p, 0xc)) - P[1];
    const double dz = static_cast<double>(at<float>(p, 0x10)) - P[2];
    const double r = at<float>(p, 0x14);
    const float r2 = static_cast<float>(r * r);
    const double d2 = dz * dz + dy * dy + dx * dx;
    const float l4 = static_cast<float>(d2);
    const double zero = g_volume_min;
    if (d2 >= static_cast<double>(r2)) {  // Start außerhalb der Kugel (NaN zählt als innen)
        const double t = dz * D[2] + dy * D[1] + dx * D[0];
        if (!(t >= zero)) return;
        if (static_cast<double>(l4) - t * t >= static_cast<double>(r2)) return;
    }
    if (at<int>(p, 0x20)) {
        const double a = P[0] - static_cast<double>(at<float>(p, 8));
        const double b = P[1] - static_cast<double>(at<float>(p, 0xc));
        const double c = P[2] - static_cast<double>(at<float>(p, 0x10));
        const double u2 = (c * D[2] + b * D[1] + a * D[0]) * 2.0;
        const float T = static_cast<float>(u2);
        const double disc = u2 * static_cast<double>(T) -
                            (static_cast<double>(l4) - static_cast<double>(r2)) * static_cast<double>(g_float_55c3b0);
        const float l8 = static_cast<float>(disc);
        if (disc >= zero) {
            const double s = sqrt_guarded_53c9f0(l8);
            const double h = x7_const_55c308;
            const float r1 = static_cast<float>((s - static_cast<double>(T)) * h);
            const double R2 = (-static_cast<double>(T) - s) * h;
            double v;
            if (!(static_cast<double>(r1) >= R2) && static_cast<double>(r1) >= zero) {
                v = r1;
            } else {
                v = R2;
                if (!(v > zero)) return;
            }
            if (!(v > static_cast<double>(g_5b3128))) {
                g_5b3128 = static_cast<float>(v);
                g_5b2938 = at<int>(p, 0x20);
            }
        }
    }
    void* c1 = at<void*>(p, 0x18);
    if (c1) collect_in_range_489170(c1);
    void* c2 = at<void*>(p, 0x1c);
    if (c2) collect_in_range_489170(c2);
}
RE_HOOK(0x4894b0, ray_sphere_collect_4894b0, "83 ec 08 8b 0d 24 31 5b 00 56");

// Umschließende Kugel zweier Kugeln a (Parameter 2) und b (Parameter 3) in einem neuen Block (0x24 Byte, genullt):
// +8..+0x14 Mitte und Radius, +0x18 = a, +0x1c = b, +0x20 = 0. 0, wenn die Allokation scheitert.
// FUNCTION: STTA 0x489c90
void* __cdecl bounding_sphere_merge_489c90(uint8_t* ctx, uint8_t* a, uint8_t* b) {
    uint8_t* n = static_cast<uint8_t*>(heap_alloc_zero(at<int>(ctx, 4), 0x24));
    if (!n) return nullptr;
    const float ra = at<float>(a, 0x14);
    const float rb = at<float>(b, 0x14);
    const float dx = static_cast<float>(static_cast<double>(at<float>(b, 8)) - at<float>(a, 8));
    const float dy = static_cast<float>(static_cast<double>(at<float>(b, 0xc)) - at<float>(a, 0xc));
    const float dz = static_cast<float>(static_cast<double>(at<float>(b, 0x10)) - at<float>(a, 0x10));
    const double ds = static_cast<double>(dz) * dz + static_cast<double>(dy) * dy + static_cast<double>(dx) * dx;
    const float dist = static_cast<float>(std::sqrt(ds));
    const double zero = g_volume_min;
    uint8_t* src = nullptr;
    if (!(ra >= rb)) {
        if (static_cast<double>(rb) - ra > dist) src = b;
    } else {
        if (static_cast<double>(ra) - rb > dist || (!(dist < zero) && !(dist > zero))) src = a;
    }
    at<uint32_t>(n, 0x20) = 0;
    at<void*>(n, 0x1c) = b;
    at<void*>(n, 0x18) = a;
    if (src) {
        at<uint32_t>(n, 8) = at<uint32_t>(src, 8);
        at<uint32_t>(n, 0xc) = at<uint32_t>(src, 0xc);
        at<uint32_t>(n, 0x10) = at<uint32_t>(src, 0x10);
        at<uint32_t>(n, 0x14) = at<uint32_t>(src, 0x14);
        return n;
    }
    const double q = (static_cast<double>(rb) - ra) / dist;
    const float X = static_cast<float>((static_cast<double>(at<float>(a, 8)) + at<float>(b, 8)) + q * dx);
    const float Y = static_cast<float>((static_cast<double>(at<float>(a, 0xc)) + at<float>(b, 0xc)) + q * dy);
    const double Z = (static_cast<double>(at<float>(a, 0x10)) + at<float>(b, 0x10)) + q * dz;
    const double h = x7_const_55c308;
    at<float>(n, 8) = static_cast<float>(static_cast<double>(X) * h);
    at<float>(n, 0xc) = static_cast<float>(static_cast<double>(Y) * h);
    at<float>(n, 0x10) = static_cast<float>(Z * h);
    at<float>(n, 0x14) = static_cast<float>(((static_cast<double>(dist) + rb) + ra) * h);
    return n;
}
RE_HOOK(0x489c90, bounding_sphere_merge_489c90, "8b 44 24 04 83 ec 0c 8b 48 04 56 57");

// Legt eine Gruppe aus drei Pools an (Kopf 0x50 Byte; n Einträge à 0x24, c4 à 0xc, c5 à 0x14, Listen +0x28, +0x30,
// +0x38). Findet sich für n Einträge kein Speicher, wird n in Schritten von 0x14 gesenkt (bis 200). Bei Fehlern alles
// freigeben, 0.
// FUNCTION: STTA 0x48af90
void* __cdecl pool_group_create_48af90(uint8_t* ctx, uint32_t n, int c3, int c4, int c5) {
    if (!n || !ctx || !c3 || !c5) return nullptr;
    const int heap = at<int>(ctx, 4);
    uint8_t* node = static_cast<uint8_t*>(heap_alloc(heap, 0x50));
    uint8_t* a2 = static_cast<uint8_t*>(heap_alloc(heap, c4 * 0xc));
    uint8_t* a3 = static_cast<uint8_t*>(heap_alloc(heap, c5 * 0x14));
    uint32_t sz = n * 0x24;
    uint8_t* a4;
    for (;;) {
        a4 = static_cast<uint8_t*>(heap_alloc(heap, static_cast<int>(sz)));
        if (a4 || n <= 200) break;
        n -= 0x14;
        sz -= 0x2d0;
    }
    if (node) {
        if (a4 && a2 && a3) {
            at<uint8_t*>(node, 8) = a2;
            at<int>(node, 0x44) = c3;
            at<uint32_t>(node, 0x40) = n;
            at<int>(node, 0x48) = c5;
            at<int>(node, 0x4c) = c4;
            at<uint8_t*>(node, 0) = ctx;
            at<uint8_t*>(node, 4) = a4;
            at<int>(node, 0x10) = 2;
            at<int>(node, 0x14) = 3;
            list_init(node + 0x28);
            list_init(node + 0x18);
            list_init(node + 0x20);
            list_init(node + 0x30);
            list_init(node + 0x38);
            for (uint32_t i = n; i; --i) {
                at<uint8_t*>(a4, 0xc) = node;
                list_push_back(node + 0x28, a4);
                a4 += 0x24;
            }
            for (uint32_t i = static_cast<uint32_t>(c3); i; --i) {
                list_push_back(node + 0x30, a2);
                a2 += 0xc;
            }
            for (uint32_t i = static_cast<uint32_t>(c5); i; --i) {
                list_push_back(node + 0x38, a3);
                a3 += 0x14;
            }
            return node;
        }
        heap_free(node);
        node = nullptr;
    }
    if (a4) heap_free(a4);
    if (a2) heap_free(a2);
    if (a3) heap_free(a3);
    return node;
}
RE_HOOK(0x48af90, pool_group_create_48af90, "51 53 55 56 57 8b 7c 24 1c 33 c0");

namespace {
auto* const heap_reset = re::orig<int __cdecl(int)>(0x5322c0);
auto* const bt_fatal = re::orig<void __cdecl(const char*, ...)>(0x531f30);
auto* const list_is_empty = re::orig<int __cdecl(void*)>(0x53c1a0);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const dispatch_113_49ade0 = re::orig<int __cdecl(const void*, int)>(0x49ade0);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
const float& g_float_55c4ac = re::global<const float>(0x55c4ac);
const float& g_scale_55c568 = re::global<const float>(0x55c568);

// Gleich oder unordnet (x87 TEST AH,0x40 nach FCOMP): wahr bei a == b und bei NaN.
bool eq_or_unordered(float a, float b) {
    return !(a < b) && !(a > b);
}

// Aus der Liste l den Eintrag mit dem kleinsten radius_blend_489e40 zu x wählen (erster Eintrag gewinnt bei Gleichstand
// oder wenn der bisher beste Wert 0 ist). Gemeinsamer Teil von 0x4897a0, 0x489ed0 und 0x48a080.
void* tree_nearest_pick(int a, void* l, void* x) {
    void* best = nullptr;
    float best_value = 0.0f;
    for (void* it = list_first(l); it; it = list_next(l, it)) {
        const double v = radius_blend_489e40(a, it, x);
        if (eq_or_unordered(best_value, g_volume_min) || best_value > v) {
            best_value = static_cast<float>(v);
            best = it;
        }
    }
    return best;
}

// x aus l schon entnommen: solange l nicht leer ist, den nächsten Eintrag mit x zu einer umschließenden Kugel
// verschmelzen, das Ergebnis hinten in l einhängen und das erste Element als neues x nehmen. false, wenn die Allokation
// scheitert.
bool tree_merge_loop(int a, void* l, void*& x) {
    while (!list_is_empty(l)) {
        void* best = tree_nearest_pick(a, l, x);
        list_remove(best);
        void* n = bounding_sphere_merge_489c90(reinterpret_cast<uint8_t*>(a), static_cast<uint8_t*>(x),
                                               static_cast<uint8_t*>(best));
        if (!n) return false;
        list_push_back(l, n);
        x = list_first(l);
        list_remove(x);
    }
    return true;
}

// (a / b) * s mit x87-Genauigkeit nach int abschneiden (FLD, FDIV, FMUL, __ftol 0x54dd50).
__declspec(naked) int __cdecl ftol_ratio_scaled_helper(float, float, float) {
    __asm {
        fld dword ptr [esp + 4]
        fdiv dword ptr [esp + 8]
        fmul dword ptr [esp + 0xc]
        mov eax, 0x54dd50
        call eax
        ret
    }
}

// Zeiger auf die Kante (Eintrag +0xc oder +0x10 des Eintrags es) anpassen, wenn dessen Knoten node (+8) trifft.
void edge_fix_flags(uint8_t* es, uint8_t* node, int value) {
    if (at<int>(at<uint8_t*>(es, 0xc), 8) == at<int>(node, 8) && (at<uint32_t>(es, 0x14) & 2)) {
        at<uint32_t>(es, 0x14) &= ~2u;
        at<int>(es, 0) = value;
    }
    if (at<int>(at<uint8_t*>(es, 0x10), 8) == at<int>(node, 8) && (at<uint32_t>(es, 0x14) & 1)) {
        at<uint32_t>(es, 0x14) &= ~1u;
        at<int>(es, 4) = value;
    }
}
}  // namespace

// Heap des Graphen a (+4) zurücksetzen, neuen Kopf (0x3c3c Byte) darin anlegen, Zeiger auf den Heap und die drei Felder
// +0x10, +0x14, +0x18 nullen, die Poolgruppe bei +0x3c34 (falls vorhanden) neu anlegen, Listen initialisieren. 0 bei
// Fehler.
// FUNCTION: STTA 0x48b7b0
void* __cdecl heap_graph_reset_48b7b0(uint8_t* a) {
    if (!a) return nullptr;
    const int heap = at<int>(a, 4);
    if (!heap) return nullptr;
    heap_reset(heap);
    uint8_t* const n = static_cast<uint8_t*>(heap_alloc(heap, 0x3c3c));
    if (!n) return nullptr;
    void* const old = at<void*>(n, 0x3c34);
    at<int>(n, 4) = heap;
    at<int>(n, 0x18) = 0;
    at<int>(n, 0x14) = 0;
    at<int>(n, 0x10) = 0;
    if (old) {
        const uint32_t c0 = at<uint32_t>(old, 0x40);
        const int c1 = at<int>(old, 0x44);
        const int c2 = at<int>(old, 0x48);
        const int c3 = at<int>(old, 0x4c);
        free_with_two_buffers_48b160(old);
        at<void*>(n, 0x3c34) = pool_group_create_48af90(n, c0, c1, c3, c2);
    }
    lists_init_48a220(n);
    list_init(n + 8);
    return n;
}
RE_HOOK(0x48b7b0, heap_graph_reset_48b7b0, "8b 4c 24 04 53 33 db 33 c0");

// Strahl (Ursprung origin, Richtung dir, Länge *len) gegen den Kugelbaum a (Liste +0x24, Wurzel wird übersprungen)
// laufen lassen: Treffer in 0x5b2938 (Kennung) und 0x5b3128 (Länge). Bei Treffer *id, *len und der Trefferpunkt hit =
// origin + len * dir, Rückgabe 1.
// FUNCTION: STTA 0x489650
int __cdecl tree_ray_cast_489650(uint8_t* a, float* origin, float* dir, float* len, int* id, float* hit) {
    uint8_t* const l = a + 0x24;
    void* it = list_first(l);
    if (!it) return 0;
    g_5b2938 = 0;
    g_5b3124 = reinterpret_cast<int>(origin);
    g_5b3120 = reinterpret_cast<int>(a);
    g_5b311c = reinterpret_cast<int>(dir);
    at<int>(&g_5b3128, 0) = *reinterpret_cast<int*>(len);
    for (it = list_next(l, it); it; it = list_next(l, it)) ray_sphere_collect_4894b0(static_cast<uint8_t*>(it));
    if (!g_5b2938) return 0;
    *id = g_5b2938;
    at<int>(len, 0) = at<int>(&g_5b3128, 0);
    const double t = g_5b3128;
    const float y = static_cast<float>(t * dir[1]);
    const float z = static_cast<float>(t * dir[2]);
    hit[0] = static_cast<float>(t * dir[0] + origin[0]);
    hit[1] = static_cast<float>(static_cast<double>(y) + origin[1]);
    hit[2] = static_cast<float>(static_cast<double>(z) + origin[2]);
    return 1;
}
RE_HOOK(0x489650, tree_ray_cast_489650, "83 ec 0c 53 55 56 8b 74 24 1c");

// Kugelbaum (Liste +0x24) neu aufbauen, wenn +0x3c38 gesetzt ist: erster und zweiter Eintrag werden entnommen, die
// übrigen freigegeben (tree_release), dann wird aus dem Rest wie in tree_build_24_489ed0 verschmolzen. Bei
// Allokationsfehler Rückkehr ohne +0x3c38 zu löschen.
// FUNCTION: STTA 0x4897a0
void __cdecl tree_rebuild_4897a0(uint8_t* a) {
    if (!at<int>(a, 0x3c38)) return;
    uint8_t* const l = a + 0x24;
    void* const first = list_first(l);
    if (first) {
        list_remove(first);
        void* it = list_first(l);
        while (it) {
            void* const next = list_next(l, it);
            list_remove(it);
            tree_release_489740(l, it);
            it = next;
        }
        void* x = list_first(l);
        if (x) {
            list_remove(x);
            if (!tree_merge_loop(reinterpret_cast<int>(a), l, x)) return;
            list_push_front(l, x);
        }
        list_push_front(l, first);
    }
    at<int>(a, 0x3c38) = 0;
}
RE_HOOK(0x4897a0, tree_rebuild_4897a0, "83 ec 08 53 55 56 8b 74 24 18");

// Kugelbaum Liste +0x1c aufbauen: für jeden Eintrag der Liste +8, dessen Objekt in +0xc keine Bits 16 bis 23 hat, einen
// Blattknoten (0x24 Byte) mit Mittelpunkt und Radius (poly_centroid_radius) anlegen, dann paarweise verschmelzen.
// 1 bei Erfolg, -1 bei Speichermangel (bt_fatal, Texte 0x56a8a8 und 0x56a87c).
// FUNCTION: STTA 0x48a080
int __cdecl tree_build_1c_48a080(uint8_t* a) {
    uint8_t* const l = a + 0x1c;
    if (!list_is_empty(l)) tree_free_list_1c_489c30(a);
    for (void* it = list_first(a + 8); it; it = list_next(a + 8, it)) {
        uint8_t* const o = at<uint8_t*>(it, 8);
        if ((at<uint32_t>(o, 0xc) & 0xff0000) == 0) {
            uint8_t* const n = static_cast<uint8_t*>(heap_alloc(at<int>(a, 4), 0x24));
            if (!n) {
                bt_fatal(reinterpret_cast<const char*>(0x56a8a8));
                return -1;
            }
            at<int>(n, 0x1c) = 0;
            at<int>(n, 0x18) = 0;
            at<void*>(n, 0x20) = o;
            poly_centroid_radius_489ac0(a, o, reinterpret_cast<float*>(n + 8), reinterpret_cast<float*>(n + 0x14));
            list_push_back(l, n);
        }
    }
    void* x = list_first(l);
    if (x) {
        list_remove(x);
        if (!tree_merge_loop(reinterpret_cast<int>(a), l, x)) {
            bt_fatal(reinterpret_cast<const char*>(0x56a87c));
            return -1;
        }
        list_push_front(l, x);
    }
    return 1;
}
RE_HOOK(0x48a080, tree_build_1c_48a080, "51 53 55 56 8b 74 24 14 57");

// Wie tree_build_1c_48a080 für die Liste +0x24: nur Objekte mit (Flags +0xc & 0xff0000) == 0x20000, Kugel direkt aus
// Objekt +0x10..+0x18 (Mitte) und +0x1c (Radius).
// FUNCTION: STTA 0x489ed0
int __cdecl tree_build_24_489ed0(uint8_t* a) {
    uint8_t* const l = a + 0x24;
    if (!list_is_empty(l)) tree_free_list_24_489c60(a);
    for (void* it = list_first(a + 8); it; it = list_next(a + 8, it)) {
        uint8_t* const o = at<uint8_t*>(it, 8);
        if ((at<uint32_t>(o, 0xc) & 0xff0000) == 0x20000) {
            uint8_t* const n = static_cast<uint8_t*>(heap_alloc(at<int>(a, 4), 0x24));
            if (!n) {
                bt_fatal(reinterpret_cast<const char*>(0x56a8a8));
                return -1;
            }
            at<int>(n, 0x1c) = 0;
            at<int>(n, 0x18) = 0;
            at<void*>(n, 0x20) = o;
            at<int>(n, 0x14) = at<int>(o, 0x1c);
            at<int>(n, 8) = at<int>(o, 0x10);
            at<int>(n, 0xc) = at<int>(o, 0x14);
            at<int>(n, 0x10) = at<int>(o, 0x18);
            list_push_back(l, n);
        }
    }
    void* x = list_first(l);
    if (x) {
        list_remove(x);
        if (!tree_merge_loop(reinterpret_cast<int>(a), l, x)) {
            bt_fatal(reinterpret_cast<const char*>(0x56a87c));
            return -1;
        }
        list_push_front(l, x);
    }
    return 1;
}
RE_HOOK(0x489ed0, tree_build_24_489ed0, "51 53 55 56 8b 74 24 14 57");

// Bewegte Einträge der Liste p+0x18 fortschreiben: Alter (+0x34) += Frame-Zeit * Faktor (Definition +0xa0), Position =
// Start (+0xc) + Richtung (+0x18) * Alter in das Ziel (+0x24 bei Bit 2 in p+4, sonst Objekt +0x38 +0x14). Abgelaufene
// Einträge (Alter >= Dauer +0x30) setzen mit Bit 0 in +8 und jedem fünften Zufall einen Effekt (Nachricht 0x1c13 an das
// Objekt p+0x4c, das bei Bedarf über Nachricht 0x4f angelegt wird), und wandern mit entry_move_to_list20_48f860 in
// Liste +0x20.
// FUNCTION: STTA 0x48fc80
void __cdecl moving_entries_update_48fc80(uint8_t* p) {
    uint8_t* prev = nullptr;
    uint8_t* e = static_cast<uint8_t*>(list_first(p + 0x18));
    while (e) {
        uint8_t* const def = at<uint8_t*>(p, 0);
        const float dt = frame_seconds_avg();
        at<float>(e, 0x34) = static_cast<float>(static_cast<double>(dt) * at<float>(def, 0xa0) + at<float>(e, 0x34));
        float* dst;
        if (at<uint8_t>(p, 4) & 4) {
            dst = &at<float>(e, 0x24);
            at<int>(e, 0x44) = ftol_ratio_scaled_helper(at<float>(e, 0x34), at<float>(e, 0x30), g_scale_55c568);
        } else {
            dst = reinterpret_cast<float*>(at<uint8_t*>(e, 0x38) + 0x14);
        }
        if (at<float>(e, 0x34) < at<float>(e, 0x30)) {
            for (int i = 0; i < 3; ++i)
                dst[i] = static_cast<float>(static_cast<double>(at<float>(e, 0x18 + 4 * i)) * at<float>(e, 0x34) +
                                            at<float>(e, 0xc + 4 * i));
            prev = e;
            e = static_cast<uint8_t*>(list_next(p + 0x18, e));
            continue;
        }
        if ((at<uint8_t>(e, 8) & 1) && at<int>(def, 0x1c) != 0x98 && crt_rand_54e0bf() % 5 == 0) {
            for (int i = 0; i < 3; ++i)
                dst[i] = static_cast<float>(static_cast<double>(at<float>(e, 0x18 + 4 * i)) * at<float>(e, 0x30) +
                                            at<float>(e, 0xc + 4 * i));
            const int r = crt_rand_54e0bf();
            float v[8];
            v[0] = dst[0];
            v[1] = dst[1];
            v[2] = dst[2];
            v[7] = 0.0f;
            v[6] = static_cast<float>(static_cast<double>(at<float>(def, 0x80)) * x7_const_55c308);
            v[5] = static_cast<float>(static_cast<double>(at<float>(def, 0x84)) * x7_const_55c308);
            const double t = static_cast<double>(r) * g_float_55c4ac;
            v[3] = static_cast<float>(t + t + g_float_one);
            at<int>(&v[4], 0) = 0x41200000;
            v[2] = static_cast<float>(static_cast<double>(v[2]) + v[3]);
            int obj = send_11a_49ad60(at<int>(p, 0x4c));
            bool ok = true;
            if (!obj) {
                const int dev = global_5b7ec4_get();
                uint8_t* const q = reinterpret_cast<uint8_t*>(input_dispatch(dev, 0x123, at<int>(def, 0x14), 0));
                int s[14] = {};
                s[0] = 0x4f;
                s[1] = at<int>(q, 8);
                s[2] = at<int>(def, 0x20);
                s[3] = at<int>(def, 0x24);
                s[4] = at<int>(def, 0x28);
                s[8] = reinterpret_cast<int>(q + 0xc);
                s[9] = 0;
                s[10] = 1;
                s[11] = 0x3f800000;
                s[12] = 0;
                s[13] = 0;
                obj = dispatch_113_49ade0(s, 0);
                at<int>(p, 0x4c) = 0;
                if (obj)
                    at<int>(p, 0x4c) = at<int>(reinterpret_cast<void*>(obj), 0x10);
                else
                    ok = false;
            }
            if (ok) input_dispatch(at<int>(reinterpret_cast<void*>(obj), 0xcc), 0x1c13, reinterpret_cast<int>(v), 0);
        }
        entry_move_to_list20_48f860(p, e, 1);
        e = static_cast<uint8_t*>(prev ? list_next(p + 0x18, prev) : list_first(p + 0x18));
    }
}
RE_HOOK(0x48fc80, moving_entries_update_48fc80, "83 ec 6c 53 55 8b 6c 24 78");

// Knoten mit Kennung tmpl[0] (+8) im Graphen g (Liste +8) suchen oder anlegen (Vorlage tmpl, 0x54 Byte, wird bei
// vorhandenem Knoten mit Flag +0xc Bit 1 und ohne dieses Bit in tmpl[1] übernommen). Dann für jede der count Kanten (je
// 0x18 Byte: Ende,
// ?, Flags, Wert, +0x10, +0x14) die Kante zum Knoten anlegen oder deren Flags und Werte nachziehen, ggf. den
// Gegenknoten rekursiv anlegen. Rückgabe der Knoten.
// FUNCTION: STTA 0x48bc80
void* __cdecl graph_node_find_or_add_48bc80(uint8_t* g, const int* tmpl, uint8_t* edges, uint32_t count) {
    uint8_t* node = nullptr;
    void* it = list_first(g + 8);
    while (it) {
        node = at<uint8_t*>(it, 8);
        if (at<int>(node, 8) == tmpl[0]) {
            if ((at<uint8_t>(node, 0xc) & 2) && !(tmpl[1] & 2)) {
                for (int i = 0; i < 0x15; ++i) at<int>(node, 8 + 4 * i) = tmpl[i];
            }
            break;
        }
        it = list_next(g + 8, it);
    }
    const int heap = at<int>(g, 4);
    if (!it) {
        node = static_cast<uint8_t*>(heap_alloc(heap, 0x5c));
        uint8_t* const cell = static_cast<uint8_t*>(heap_alloc(heap, 0xc));
        if (node && cell) {
            at<void*>(cell, 8) = node;
            for (int i = 0; i < 0x15; ++i) at<int>(node, 8 + 4 * i) = tmpl[i];
            list_init(node);
            list_push_back(g + 8, cell);
        }
    }
    if (!edges || !count) return node;
    do {
        const int value = at<int>(edges, 0xc);
        uint8_t* edge = static_cast<uint8_t*>(find_edge_by_end_48b840(node, at<int>(edges, 0)));
        if (edge) {
            edge_fix_flags(edge, node, value);
        } else {
            int buf[0x15];
            fill_bytes_backward_5455a0(buf, 0, 0x54);
            buf[0] = at<int>(edges, 0);
            buf[1] = 2;
            buf[4] = 0;
            buf[3] = 0;
            buf[2] = 0;
            uint8_t* const other = static_cast<uint8_t*>(graph_node_find_or_add_48bc80(g, buf, nullptr, 0));
            if (other) edge = static_cast<uint8_t*>(find_edge_by_end_48b840(other, at<int>(node, 8)));
            uint8_t* const cell_b = static_cast<uint8_t*>(heap_alloc(heap, 0xc));
            if (!edge) {
                edge = static_cast<uint8_t*>(heap_alloc_zero(heap, 0x1c));
                const uint32_t flags = at<uint32_t>(edges, 8);
                at<uint32_t>(edge, 0x14) = flags;
                at<int>(edge, 0) = 0x447a0000;
                at<int>(edge, 4) = 0x447a0000;
                if (!(flags & 1)) at<int>(edge, 4) = value;
                if (!(flags & 2)) at<int>(edge, 0) = value;
                at<int>(edge, 8) = at<int>(edges, 0x10);
                at<void*>(edge, 0xc) = node;
                at<void*>(edge, 0x10) = other;
                at<int>(edge, 0x18) = at<int>(edges, 0x14);
                uint8_t* const cell_a = static_cast<uint8_t*>(heap_alloc(heap, 0xc));
                if (cell_a && other && edge) {
                    at<void*>(cell_a, 8) = edge;
                    list_push_back(other, cell_a);
                }
            } else {
                edge_fix_flags(edge, node, value);
            }
            if (edge && cell_b && other) {
                at<void*>(cell_b, 8) = edge;
                list_push_back(node, cell_b);
            } else {
                bt_log(reinterpret_cast<const char*>(0x56a964));
            }
        }
        edges += 0x18;
    } while (--count);
    return node;
}
RE_HOOK(0x48bc80, graph_node_find_or_add_48bc80, "83 ec 54 53 55 8b 6c 24 60");

// Strahl (Ursprung param_4, Richtung param_5) gegen die Kante des Eintrags e (Endpunkte e+0xc und e+0x10, Flags +0x14
// Bit 5 überspringt) mit Radius r testen; bei Treffer unter dem bisherigen Quadrat-Bestwert *best Trefferpunkt nach out
// und Rückgabe 1. x87 bitgleich, 1:1 aus dem Maschinencode (Stapelplätze wie im Original, auch die ungenutzten).
// FUNCTION: STTA 0x48d250
__declspec(naked) int __cdecl segment_ray_hit_48d250(int, void*, float, const float*, const float*, float*, float*) {
    __asm {
        sub esp, 0x34
        push ebx
        mov ebx, [esp + 0x40]
        push esi
        push edi
        test byte ptr [ebx + 0x14], 0x20
        jnz L_52c
        mov eax, [ebx + 0x10]
        mov ecx, [ebx + 0xc]
        fld dword ptr [eax + 0x10]
        fsub dword ptr [ecx + 0x10]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [eax + 0x14]
        fsub dword ptr [ecx + 0x14]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [eax + 0x18]
        fsub dword ptr [ecx + 0x18]
        fst dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        faddp st(1), st(0)
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x10]
        faddp st(1), st(0)
        fstp dword ptr [esp + 0xc]
        mov eax, [esp + 0xc]
        push eax
        mov eax, 0x53c9f0
        call eax
        fdivr dword ptr ds:[0x55c30c]
        mov esi, [esp + 0x58]
        fld st(0)
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x14]
        fld st(0)
        fmul dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esi + 4]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esi + 8]
        fsubp st(1), st(0)
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esi + 8]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esi]
        fsubp st(1), st(0)
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esi]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esi + 4]
        fsubp st(1), st(0)
        fst dword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x24]
        faddp st(1), st(0)
        fld dword ptr [esp + 0x20]
        fmul dword ptr [esp + 0x20]
        faddp st(1), st(0)
        fstp dword ptr [esp + 0x4c]
        mov ecx, [esp + 0x4c]
        push ecx
        mov eax, 0x53c9f0
        call eax
        fcom dword ptr ds:[0x55c5f8]
        add esp, 8
        fnstsw ax
        test ah, 0x41
        jnz L_52a
        fdivr dword ptr ds:[0x55c30c]
        mov edi, [esp + 0x50]
        mov eax, [ebx + 0xc]
        fld st(0)
        fmul dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x34]
        fld st(0)
        fmul dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x24]
        fld dword ptr [edi]
        fsub dword ptr [eax + 0x10]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [edi + 4]
        fsub dword ptr [eax + 0x14]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [edi + 8]
        fsub dword ptr [eax + 0x18]
        fst dword ptr [esp + 0x30]
        fmulp st(1), st(0)
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [esp + 0x38]
        faddp st(1), st(0)
        fld dword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x34]
        faddp st(1), st(0)
        fcom dword ptr [esp + 0x4c]
        fnstsw ax
        test ah, 1
        jz L_52a
        fld dword ptr [esp + 0x4c]
        fchs
        fxch st(1)
        fcompp
        fnstsw ax
        test ah, 0x41
        jnz L_52c
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x14]
        mov edx, [esp + 0x48]
        push ecx
        mov [esp + 0x58], edx
        fsubp st(1), st(0)
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [esp + 0x1c]
        fsubp st(1), st(0)
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x14]
        fsubp st(1), st(0)
        fld st(0)
        fmul dword ptr [esp + 0x28]
        fld st(2)
        fmul dword ptr [esp + 0x24]
        faddp st(1), st(0)
        fld st(3)
        fmul dword ptr [esp + 0x20]
        faddp st(1), st(0)
        fstp dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x50]
        fmul dword ptr [esp + 0x50]
        fld st(1)
        fmul st(0), st(2)
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st(0)
        fld st(4)
        fmul st(0), st(5)
        faddp st(1), st(0)
        fsubp st(1), st(0)
        fmul dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x4c]
        faddp st(1), st(0)
        fstp dword ptr [esp]
        fstp st(0)
        fstp st(0)
        fstp st(0)
        mov eax, 0x53c9f0
        call eax
        fld dword ptr [esp + 0x4c]
        fchs
        fcom st(1)
        add esp, 4
        fnstsw ax
        test ah, 0x41
        jnz L_469
        fsubrp st(1), st(0)
        jmp L_46f
    L_469:
        fstp st(0)
        fsub dword ptr [esp + 0x48]
    L_46f:
        fdiv dword ptr [esp + 0x54]
        mov ecx, [esp + 0x5c]
        fld st(0)
        fmul st(0), st(1)
        fld st(0)
        fcomp dword ptr [ecx]
        fnstsw ax
        test ah, 1
        jz L_528
        fld st(1)
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 1
        jnz L_528
        fstp dword ptr [ecx]
        mov eax, [esp + 0x58]
        fld st(0)
        fmul dword ptr [esi]
        fstp dword ptr [eax]
        fld st(0)
        fmul dword ptr [esi + 4]
        fstp dword ptr [eax + 4]
        fmul dword ptr [esi + 8]
        fstp dword ptr [eax + 8]
        fld dword ptr [edi]
        fadd dword ptr [eax]
        fstp dword ptr [eax]
        fld dword ptr [edi + 4]
        fadd dword ptr [eax + 4]
        fstp dword ptr [eax + 4]
        fld dword ptr [edi + 8]
        fadd dword ptr [eax + 8]
        fst dword ptr [eax + 8]
        mov ecx, [ebx + 0xc]
        fld dword ptr [eax]
        fsub dword ptr [ecx + 0x10]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [eax + 4]
        fsub dword ptr [ecx + 0x14]
        fstp dword ptr [esp + 0x38]
        fsub dword ptr [ecx + 0x18]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x14]
        faddp st(1), st(0)
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x10]
        faddp st(1), st(0)
        fld st(0)
        fmul st(0), st(1)
        fcomp dword ptr [esp + 0xc]
        fnstsw ax
        test ah, 0x41
        jz L_52a
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 1
        jnz L_52c
        pop edi
        pop esi
        mov eax, 1
        pop ebx
        add esp, 0x34
        ret
    L_528:
        fstp st(0)
    L_52a:
        fstp st(0)
    L_52c:
        pop edi
        pop esi
        xor eax, eax
        pop ebx
        add esp, 0x34
        ret
    }
}
RE_HOOK(0x48d250, segment_ray_hit_48d250, "83 ec 34 53 8b 5c 24 40 56 57");

// ---- Welle 14, Paket w14_3 (0x48xxxx): Zeilenpuffer, Textparser, Knotensuche, Netzaufbau

namespace {
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const crt_vsnprintf = re::orig<int __cdecl(char*, size_t, const char*, va_list)>(0x54e45b);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);  // sscanf
auto* const fn_54e4e8 = re::orig<int __cdecl(void*)>(0x54e4e8);                                  // fgetc
auto* const fn_54e534 = re::orig<int __cdecl(void*, int, int, void*)>(0x54e534);                 // qsort
auto* const tree_find_by_key_field_ec_54a410 = re::orig<void* __cdecl(void*, const char*)>(0x54a410);
auto* const fn_55ba20 = re::orig<int __cdecl(const char*, const char*, int)>(0x55ba20);
auto* const fn_48e9d0 = re::orig<int __cdecl(int, int, void*, int)>(0x48e9d0);
auto* const fn_48c240 = re::orig<int __cdecl(int, void*, const char*)>(0x48c240);
auto* const fn_48ec90 = re::orig<int __cdecl(void*, int)>(0x48ec90);
auto* const heap_stats_532750 = re::orig<uint32_t* __cdecl(uint32_t*, uint8_t*)>(0x532750);
uint32_t& g_5b3138 = re::global<uint32_t>(0x5b3138);
void* (&g_5b2944)[500] = re::global<void* [500]>(0x5b2944);
void*& g_5d2068 = re::global<void*>(0x5d2068);
uint8_t& g_5d2120 = re::global<uint8_t>(0x5d2120);
const char* str_at(uint32_t addr) {
    return reinterpret_cast<const char*>(static_cast<uintptr_t>(addr));
}
}  // namespace

int __cdecl fn_48a240(void* mesh);  // Nachbau weiter unten (0x48a240, Welle 18)
int __cdecl fn_48dcb0(int target, void* group, int msg, const float* pos, const float* dir, int scale_bits,
                      int propagate);  // Nachbau weiter unten (0x48dcb0, Welle 19)

// Alle Einträge der Liste node+0x1c im Radius um pos (Sammler 0x489170) nach out[] legen und mit 0x4893c0 sortieren.
// Rückgabe: Anzahl (g_5b2940), ohne Liste 0. x87 bitgleich.
// FUNCTION: STTA 0x489a30
__declspec(naked) int __cdecl collect_entries_in_range_489a30(void* node, const float* pos, float radius, int p4,
                                                              void** out) {
    __asm {
        push esi
        mov esi, dword ptr [esp + 8]
        mov dword ptr ds:[0x5b2940], 0
        lea eax, [esi + 0x1c]
        push eax
        mov eax, 0x53c140
        call eax
        add esp, 4
        test eax, eax
        jz Ldone
        fld dword ptr [esp + 0x10]
        fadd st(0), st(0)
        mov ecx, dword ptr [esp + 0x18]
        mov edx, dword ptr [esp + 0x14]
        mov dword ptr ds:[0x5b2934], ecx
        mov ecx, dword ptr [esp + 0xc]
        push eax
        mov dword ptr ds:[0x5b3118], edx
        fstp dword ptr ds:[0x5b2930]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        mov dword ptr ds:[0x5b3124], ecx
        mov dword ptr ds:[0x5b3120], esi
        fstp dword ptr ds:[0x5b292c]
        mov eax, 0x489170
        call eax
        mov edx, dword ptr ds:[0x5b2940]
        mov eax, dword ptr ds:[0x5b2934]
        push 0x4893c0
        push 4
        push edx
        push eax
        mov eax, 0x54e534
        call eax
        add esp, 0x14
    Ldone:
        mov eax, dword ptr ds:[0x5b2940]
        pop esi
        ret
    }
}
RE_HOOK(0x489a30, collect_entries_in_range_489a30, "56 8b 74 24 08");

// Eintrag unter dem Punkt pos: Einträge im Radius 0 sammeln (bis 500) und der Reihe nach mit point_in_polygon_489230
// prüfen. Rückgabe: erster Treffer, sonst 0.
// FUNCTION: STTA 0x488dc0
void* __cdecl find_entry_containing_point_488dc0(void* node, const float* pos) {
    g_5b3138 = static_cast<uint32_t>(collect_entries_in_range_489a30(node, pos, 0.0f, 500, g_5b2944));
    if (g_5b3138 == 0) return nullptr;
    uint32_t i = 0;
    do {
        if (point_in_polygon_489230(node, g_5b2944[i], pos)) return g_5b2944[i];
        ++i;
    } while (i < g_5b3138);
    return nullptr;
}
RE_HOOK(0x488dc0, find_entry_containing_point_488dc0, "53 8b 5c 24 0c 55 8b 6c 24 0c");

// Wie 0x488dc0, aber mit Markierung: mark (wenn nicht 0) bekommt Bit 1 in +0xc, Suche über 0x488e30; findet die nichts
// und ist g_5d2100 gleich 0x1e, dann zählt doch die Suche nach dem Punkt.
// FUNCTION: STTA 0x488f40
void* __cdecl find_node_with_marked_488f40(void* node, void* mark, const float* pt) {
    if (!mark) return find_entry_containing_point_488dc0(node, pt);
    g_5d2100 = 0;
    g_5d2064 = 1;
    g_5d2080[0] = reinterpret_cast<uint32_t>(mark);
    at<uint32_t>(mark, 0xc) |= 1;
    void* r = find_node_containing_488e30(node, pt);
    clear_flag1_rec_488ee0(node, mark);
    if (!r && g_5d2100 == 0x1e) return find_entry_containing_point_488dc0(node, pt);
    return r;
}
RE_HOOK(0x488f40, find_node_with_marked_488f40, "53 55 56 8b 74 24 14 85 f6 57");

// Zeigerfeld (count Einträge) mit der Vergleichsfunktion 0x48dc40 sortieren (qsort, Elementgröße 4).
// FUNCTION: STTA 0x48dc70
int __cdecl sort_entries_by_58_48dc70(void* array, int count) {
    return fn_54e534(array, count, 4, reinterpret_cast<void*>(0x48dc40));
}
RE_HOOK(0x48dc70, sort_entries_by_58_48dc70, "8b 44 24 08 8b 4c 24 04");

// Zeilenpuffer (+0x14 Anzahl, +0x18 Zeilengröße, +0x2c Einträge zu 8 Byte: Länge, Zeiger): Zeile index neu formatieren.
// FUNCTION: STTA 0x481a40
int __cdecl text_lines_format_at_481a40(void* lines, uint32_t index, const char* fmt, ...) {
    if (!lines) return 0;
    if (index >= at<uint32_t>(lines, 0x14)) return at<int>(lines, 0x14);
    va_list ap;
    va_start(ap, fmt);
    const int n = crt_vsnprintf(at<char*>(at<uint8_t*>(lines, 0x2c), static_cast<int>(index) * 8 + 4),
                                at<uint32_t>(lines, 0x18), fmt, ap);
    va_end(ap);
    at<int>(at<uint8_t*>(lines, 0x2c), static_cast<int>(index) * 8) = n;
    return n;
}
RE_HOOK(0x481a40, text_lines_format_at_481a40, "56 8b 74 24 08 85 f6 57");

// Wie 0x481a40, aber in die nächste freie Zeile (+0x1c) schreiben und den Zähler erhöhen. Rückgabe: neuer Zähler.
// FUNCTION: STTA 0x481a80
int __cdecl text_lines_append_481a80(void* lines, const char* fmt, ...) {
    if (!lines) return 0;
    if (at<int>(lines, 0x1c) >= at<int>(lines, 0x14)) return at<int>(lines, 0x1c);
    va_list ap;
    va_start(ap, fmt);
    const int n = crt_vsnprintf(at<char*>(at<uint8_t*>(lines, 0x2c), at<int>(lines, 0x1c) * 8 + 4),
                                at<uint32_t>(lines, 0x18), fmt, ap);
    va_end(ap);
    at<int>(at<uint8_t*>(lines, 0x2c), at<int>(lines, 0x1c) * 8) = n;
    const int next = at<int>(lines, 0x1c) + 1;
    at<int>(lines, 0x1c) = next;
    return next;
}
RE_HOOK(0x481a80, text_lines_append_481a80, "56 8b 74 24 08 85 f6 74 38");

// Zeile "%c %d %d": Rückgabe der zweiten Zahl, wenn drei Felder gelesen wurden und die erste Zahl gleich key ist.
// FUNCTION: STTA 0x48c1a0
int __cdecl scan_c_int_int_match_48c1a0(int /*unbenutzt*/, const char* line, int key) {
    char ch = 0;
    int a = 0;
    int b = 0;
    if (crt_sscanf_54d6d9(line, str_at(0x56a9f4), &ch, &a, &b) == 3 && a == key) return b;
    return 0;
}
RE_HOOK(0x48c1a0, scan_c_int_int_match_48c1a0, "83 ec 08 8d 44 24 04 8d 4c 24 00");

// Zeile "%c %d %s": bei drei Feldern und Zahl gleich key bleibt der String in out, sonst wird out per sprintf mit
// dem Text bei 0x5b188c überschrieben. Rückgabe: Zahl bzw. sprintf-Ergebnis.
// FUNCTION: STTA 0x48c1f0
int __cdecl scan_c_int_str_48c1f0(int /*unbenutzt*/, const char* line, int key, char* out) {
    char ch = 0;
    int num = 0;
    if (crt_sscanf_54d6d9(line, str_at(0x56aa00), &ch, &num, out) == 3 && num == key) return num;
    return crt_sprintf(out, reinterpret_cast<const char*>(&g_5b188c));
}
RE_HOOK(0x48c1f0, scan_c_int_str_48c1f0, "8b 54 24 08 56 8b 74 24 14");

// Zeile "%c %s": mit tree nach dem gelesenen Schlüssel suchen (0x54a410), sonst 0.
// FUNCTION: STTA 0x48c150
void* __cdecl tree_find_by_scanned_key_48c150(void* tree, const char* line) {
    char ch = 0;
    char key[3000];
    if (crt_sscanf_54d6d9(line, str_at(0x56a7ec), &ch, key) == 2 && tree)
        return tree_find_by_key_field_ec_54a410(tree, key);
    return nullptr;
}
RE_HOOK(0x48c150, tree_find_by_scanned_key_48c150, "8b 54 24 08 81 ec bc 0b 00 00");

// Satz (0x54 Byte) nullen und aus einer Zeile "%c %d %d ( %f , %f , %f ) %f" lesen. Rückgabe: 1 bei sieben Feldern
// und Kennbuchstabe 'N'.
// FUNCTION: STTA 0x48c040
int __cdecl parse_record_n_48c040(void* rec, const char* line) {
    fill_bytes_backward_5455a0(rec, 0, 0x54);
    char ch = 0;
    const int n = crt_sscanf_54d6d9(line, str_at(0x56a9ac), &ch, &at<int>(rec, 0), &at<int>(rec, 4), &at<float>(rec, 8),
                                    &at<float>(rec, 0xc), &at<float>(rec, 0x10), &at<float>(rec, 0x14));
    if (n != 7) return 0;
    return ch == 'N';
}
RE_HOOK(0x48c040, parse_record_n_48c040, "56 8b 74 24 08 6a 54 6a 00 56");

// Satz aus einer Zeile "%c %d %d %d %f %d" (sonst ohne letztes Feld, dann +0x10 = 1) lesen, Kennbuchstabe 'L'.
// Rückgabe: 1, wenn gelesen; +8 wird auf Bits 0 bis 2 maskiert.
// FUNCTION: STTA 0x48c0a0
int __cdecl parse_record_l_48c0a0(void* rec, const char* line) {
    char ch = 0;
    at<int>(rec, 0x14) = 0;
    const int n = crt_sscanf_54d6d9(line, str_at(0x56a9e0), &ch, &at<int>(rec, 4), &at<int>(rec, 0), &at<int>(rec, 8),
                                    &at<float>(rec, 0xc), &at<int>(rec, 0x10));
    if (n == 6) {
        if (ch != 'L') return 0;
    } else {
        if (crt_sscanf_54d6d9(line, str_at(0x56a9cc), &ch, &at<int>(rec, 4), &at<int>(rec, 0), &at<int>(rec, 8),
                              &at<float>(rec, 0xc)) != 5)
            return 0;
        if (ch != 'L') return 0;
        at<int>(rec, 0x10) = 1;
    }
    at<int>(rec, 8) &= 7;
    return 1;
}
RE_HOOK(0x48c0a0, parse_record_l_48c0a0, "51 53 55 56 8b 74 24 14 8b 4c 24 18");

// Eine Zeile aus der Datei file in buf lesen (ohne Zeilenende). Rückgabe: 1, wenn das Zeilenende erreicht wurde,
// 0 bei Dateiende (Flag 0x10 in +0xc).
// FUNCTION: STTA 0x48bf30
int __cdecl read_line_48bf30(void* file, char* buf) {
    int n = 0;
    int ok = 0;
    if (buf) {
        int c = fn_54e4e8(file);
        if (!(at<uint32_t>(file, 0xc) & 0x10)) {
            while (c != 10) {
                buf[n++] = static_cast<char>(c);
                c = fn_54e4e8(file);
                if (at<uint32_t>(file, 0xc) & 0x10) {
                    buf[n] = 0;
                    return 0;
                }
            }
            ok = 1;
        }
        buf[n] = 0;
    }
    return ok;
}
RE_HOOK(0x48bf30, read_line_48bf30, "53 8b 5c 24 0c 55 56 57 33 ff");

// Wie list_foreach_named_488170, aber mit Längenangabe len für den Namensvergleich (0x55ba20 gegen Eintrag+0x44).
// Ruft cb(owner, eintrag, 0, arg) für jeden Treffer, bis cb 0 liefert. Rückgabe immer 0.
// FUNCTION: STTA 0x4881d0
int __cdecl list_foreach_name_prefix_4881d0(void* owner, const char* name, int(__cdecl* cb)(void*, void*, int, int),
                                            int arg, int len) {
    void* it = list_first(&at<uint8_t>(owner, 8));
    while (it) {
        void* e = at<void*>(it, 8);
        if (fn_55ba20(name, &at<char>(e, 0x44), len) == 0 && cb(owner, e, 0, arg) == 0) break;
        it = list_next(&at<uint8_t>(owner, 8), it);
    }
    return 0;
}
RE_HOOK(0x4881d0, list_foreach_name_prefix_4881d0, "53 8b 5c 24 08 55 56 8d 43 08");

// Objekt "Prog_0" des Ziels target suchen, freigeben, Größe +0x68 = 0x28, Nachricht 0x132 abfragen und an 0x48e9d0
// weitergeben, +0x64 = 0. Rückgabe: das Objekt (oder 0).
// FUNCTION: STTA 0x48ec20
int __cdecl prog0_setup_48ec20(int target) {
    uint8_t buf[0xa0];
    const int node = send_12f_48dc90(target, str_at(0x56ac58));
    if (node) {
        void* p = reinterpret_cast<void*>(node);
        source_release_48dba0(p, nullptr);
        at<int>(p, 0x68) = 0x28;
        const int r = input_dispatch(target, 0x132, reinterpret_cast<int>(buf), 0x28);
        fn_48e9d0(target, node, buf, r);
        at<int>(p, 0x64) = 0;
    }
    return node;
}
RE_HOOK(0x48ec20, prog0_setup_48ec20, "81 ec a0 00 00 00 56 57");

// Objekt (0x24 Byte) aus dem Heap des Graphen g holen, Knoten mit Namen (7 Zeichen) und Position anlegen
// (graph_node_find_or_add_48bc80) und in die Liste g+0x24 hängen. Rückgabe: Objekt, bei Fehler 0.
// FUNCTION: STTA 0x489930
void* __cdecl net_object_add_489930(void* g, const float* pos, int arg3, const char* name) {
    void* obj = heap_alloc_zero(at<int>(g, 4), 0x24);
    if (!obj) return nullptr;
    uint8_t tmpl[0x54];
    fill_bytes_backward_5455a0(tmpl, 0, 0x54);
    at<int>(tmpl, 0) = g_5b312c++;
    at<int>(tmpl, 4) = 0x20000;
    at<int>(tmpl, 0x14) = arg3;
    strncpy_crt(&at<char>(tmpl, 0x3c), name, 7);
    at<char>(tmpl, 0x43) = 0;
    const int* p = reinterpret_cast<const int*>(pos);
    at<int>(tmpl, 8) = p[0];
    at<int>(tmpl, 0xc) = p[1];
    at<int>(tmpl, 0x10) = p[2];
    void* node =
        graph_node_find_or_add_48bc80(static_cast<uint8_t*>(g), reinterpret_cast<const int*>(tmpl), nullptr, 0);
    if (!node) {
        heap_free(obj);
        return nullptr;
    }
    at<int>(obj, 0x1c) = 0;
    at<int>(obj, 0x18) = 0;
    at<void*>(obj, 0x20) = node;
    at<int>(obj, 8) = p[0];
    at<int>(obj, 0xc) = p[1];
    at<int>(obj, 0x10) = p[2];
    at<int>(obj, 0x14) = arg3;
    list_push_back(&at<uint8_t>(g, 0x24), obj);
    at<int>(g, 0x3c38) = 1;
    return obj;
}
RE_HOOK(0x489930, net_object_add_489930, "83 ec 54 55 8b 6c 24 5c 56 57");

// Netzwerkknoten aufbauen: Heap (BSTAR_NetConstructorMB), Netz-Heap, Missionsdatei missions/<mission>/bstarnetwork.txt
// lesen (0x48c240), Pool, Bäume 0x48a240, 0x48a080, 0x489ed0. Ergebnis in g_node_5d20fc. Bei fehlgeschlagener
// Zuweisung liefert das Original einen nicht initialisierten Stapelwert, hier 0.
// FUNCTION: STTA 0x48da00
void* __cdecl net_construct_48da00(int heap_arg, int size, int arg3, const char* mission) {
    g_node_5d20fc = nullptr;
    void* mem = heap_alloc(heap_arg, size);
    if (!mem) return nullptr;
    void* heap = heap_init(mem, static_cast<uint32_t>(size), str_at(0x56ab44));
    uint32_t stats[9];
    const uint32_t* s = heap_stats_532750(stats, static_cast<uint8_t*>(heap));
    std::memmove(stats, s, sizeof stats);
    void* node = net_heap_create_48b720(reinterpret_cast<int>(heap), stats[5], reinterpret_cast<int>(mem));
    if (node) {
        g_5d2120 = 0;
        char path[0x100];
        crt_sprintf(path, str_at(0x569098), mission);
        fn_48c240(arg3, node, path);
        void* pool = pool_group_create_48af90(static_cast<uint8_t*>(node), 800, 2000, 10000, 10);
        at<void*>(node, 0x3c34) = pool;
        at<int>(node, 0x3c30) = arg3;
        g_5d2068 = pool;
        fn_48a240(node);
        tree_build_1c_48a080(static_cast<uint8_t*>(node));
        tree_build_24_489ed0(static_cast<uint8_t*>(node));
    }
    g_node_5d20fc = node;
    return node;
}
RE_HOOK(0x48da00, net_construct_48da00, "8b 44 24 04 81 ec 28 01 00 00");

// Beim ersten Mal ohne Richtung (obj+0x60 == 0, flag != 0) die Richtung aus dem besten Eintrag (+0xc4 -> +0x54) in
// obj+0x50 und +0x5c = k setzen, sonst die gespeicherte nehmen; protokollieren und an 0x48dcb0 weitergeben.
// FUNCTION: STTA 0x48e4f0
void __cdecl align_set_direction_48e4f0(int target, void* obj, int msg, int k, int flag) {
    if (at<uint32_t>(obj, 0x68) == 0) return;
    void* best = best_entry_48e740(obj, nullptr);
    if (!best) return;
    void* info = at<void*>(best, 0xc4);
    float v[3];
    std::memcpy(v, &at<uint8_t>(info, 0x1c), sizeof v);
    float w[3];
    if (at<int>(obj, 0x60) == 0 && flag != 0) {
        info = at<void*>(best, 0xc4);
        std::memcpy(w, &at<uint8_t>(info, 0x54), sizeof w);
        bt_log(str_at(0x56ac24), &at<char>(obj, 8), static_cast<double>(w[0]), static_cast<double>(w[1]));
        at<int>(obj, 0x60) = 1;
        std::memcpy(&at<uint8_t>(obj, 0x50), &w[0], 4);
        std::memcpy(&at<uint8_t>(obj, 0x54), &w[1], 4);
        at<int>(obj, 0x5c) = k;
        std::memcpy(&at<uint8_t>(obj, 0x58), &w[2], 4);
    } else {
        std::memcpy(w, &at<uint8_t>(obj, 0x50), sizeof w);
        bt_log(str_at(0x56abfc), &at<char>(obj, 8), static_cast<double>(w[0]), static_cast<double>(w[1]));
    }
    fn_48dcb0(target, obj, msg, v, w, at<int>(obj, 0x5c), flag);
}
RE_HOOK(0x48e4f0, align_set_direction_48e4f0, "83 ec 18 56 8b 74 24 24 8b 46 68");

// Objekt "Prog_0" des Ziels ausrichten: auf den durch name gefundenen Eintrag ausrichten (Nachricht 0x266 bzw. 0x26e,
// je nach Antwort auf 0x41f), sonst Richtung setzen (0x48e4f0). Rückgabe: 0, wenn eines der beiden Objekte fehlt,
// sonst 1.
// FUNCTION: STTA 0x48edf0
int __cdecl align_prog_to_entry_48edf0(int target, const char* name) {
    const int entry = send_12f_48dc90(target, name);
    const int prog_i = send_12f_48dc90(target, str_at(0x56ac58));
    if (!prog_i || !entry) return 0;
    void* prog = reinterpret_cast<void*>(prog_i);
    array_resolve_handles_48e690(target, prog, 0);
    array_compact_48e620(prog);
    fn_48ec90(prog, entry);
    void* best = best_entry_48e740(prog, nullptr);
    // Ein Block von 48 Byte (SUB ESP,0x30): Nachricht 0x41f füllt ihn ganz, die Position steht ab +0x10. Getrennt als
    // reply[4] und scratch[8] überschrieb die Antwort die Rücksprungadresse.
    int reply[12] = {};
    float* const pos = reinterpret_cast<float*>(&reply[4]);
    if (at<int>(prog, 0x60) && best && input_dispatch(at<int>(best, 0xcc), 0x41f, reinterpret_cast<int>(reply), 0)) {
        if (reply[0] == 3 || reply[0] == 5) {
            fn_48dcb0(target, prog, 0x266, pos, &at<float>(prog, 0x50), at<int>(prog, 0x5c), 1);
            return 1;
        }
        if (reply[0] == 0xc) {
            fn_48dcb0(target, prog, 0x26e, pos, &at<float>(prog, 0x50), at<int>(prog, 0x5c), 1);
            return 1;
        }
    }
    align_set_direction_48e4f0(target, prog, 0x266, 0x3f800000, 1);
    return 1;
}
RE_HOOK(0x48edf0, align_prog_to_entry_48edf0, "8b 44 24 08 83 ec 30 53 56 57");

// ---- Welle 15 (Paket w15_3)
// Text als Quads zeichnen: je Zeichen Atlas-Koordinaten aus den Halbbytes (Schritt 0x55c780), Größe arg5,
// Tab und Zeilenumbruch, Farbe *arg4 oder -1. x87 bitgleich.
// FUNCTION: STTA 0x4813a0
__declspec(naked) int __cdecl text_draw_quads_4813a0(void*, void*, const char*, int*, float) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0xf8
        push ebx
        xor ebx, ebx
        cmp eax, ebx
        push esi
        jz L481551
        mov esi, dword ptr [eax + 0x50]
        push eax
        mov eax, 0x535150
        call eax
        add esp, 0x4
    L4813c2:
        mov eax, dword ptr [esi + 0x74]
        lea edx, [esp + 0xa0]
        push edx
        mov ecx, dword ptr [eax + 0x8]
        call dword ptr [ecx + 0x78]
        mov ecx, dword ptr [esp + 0x110]
        mov edx, dword ptr [esp + 0xcc]
        lea eax, [esp + 0x20]
        push eax
        push ecx
        push edx
        mov eax, 0x53c760  // vec3_transform
        call eax
        mov eax, dword ptr [esp + 0x118]
        add esp, 0x10
        mov dword ptr [esp + 0xc], ebx
        cmp byte ptr [eax], 0x0
        jz L4815c8
        push ebp
        push edi
        mov dword ptr [esp + 0x18], ebx
        mov ebx, dword ptr [esp + 0x118]
        mov edi, eax
        or ebp, 0xffffffff
    L481416:
        mov al, byte ptr [edi]
        cmp al, 0xa
        jz L48159f
        cmp al, 0x9
        jz L4815a3
        mov cl, al
        and cl, 0xf
        movsx edx, cl
        sar al, 0x4
        mov dword ptr [esp + 0x10], edx
        and al, 0xf
        fild dword ptr [esp + 0x10]
        movsx eax, al
        fmul dword ptr ds:[0x55c780]
        mov dword ptr [esp + 0x10], eax
        mov edx, dword ptr [esp + 0x2c]
        fild dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x48], edx
        mov dword ptr [esp + 0x64], edx
        mov dword ptr [esp + 0x80], edx
        fmul dword ptr ds:[0x55c780]
        test ebx, ebx
        fst dword ptr [esp + 0x30]
        fld st(1)
        fadd dword ptr ds:[0x55c780]
        fld st(1)
        fadd dword ptr ds:[0x55c780]
        fild dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x11c]
        fadd dword ptr [esp + 0x24]
        fst dword ptr [esp + 0x34]
        fild dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x11c]
        fadd dword ptr [esp + 0x28]
        fstp dword ptr [esp + 0x1c]
        mov ecx, dword ptr [esp + 0x1c]
        fld st(0)
        fadd dword ptr [esp + 0x11c]
        mov dword ptr [esp + 0x44], ecx
        mov dword ptr [esp + 0x60], ecx
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [esp + 0x11c]
        mov eax, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x5c], eax
        mov dword ptr [esp + 0x78], eax
        mov eax, dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x10]
        fld st(4)
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x4c]
        fld st(1)
        mov dword ptr [esp + 0x7c], ecx
        mov ecx, dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x50]
        mov dword ptr [esp + 0xa4], eax
        mov eax, dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x40]
        fld st(1)
        mov dword ptr [esp + 0x94], ecx
        mov dword ptr [esp + 0x98], edx
        fstp dword ptr [esp + 0x68]
        mov dword ptr [esp + 0x9c], eax
        fstp dword ptr [esp + 0x6c]
        fstp dword ptr [esp + 0x84]
        fstp dword ptr [esp + 0x88]
        fstp dword ptr [esp + 0xa0]
        jnz L48155d
        mov dword ptr [esp + 0x3c], ebp
        mov dword ptr [esp + 0x58], ebp
        mov dword ptr [esp + 0x74], ebp
        mov dword ptr [esp + 0x90], ebp
        jmp L481572
    L481551:
        mov eax, 0x402450  // display_get
        call eax
        mov esi, eax
        jmp L4813c2
    L48155d:
        mov eax, dword ptr [ebx]
        mov dword ptr [esp + 0x3c], eax
        mov dword ptr [esp + 0x58], eax
        mov dword ptr [esp + 0x74], eax
        mov dword ptr [esp + 0x90], eax
    L481572:
        mov ecx, dword ptr [esi + 0x74]
        mov eax, dword ptr ds:[0x5b1ed8]
        push ebp
        push 0x0
        mov edx, dword ptr [ecx + 0x8]
        push eax
        push 0x1
        lea ecx, [esp + 0x48]
        push 0x4
        push ecx
        push esi
        call dword ptr [edx + 0xd4]
        mov eax, dword ptr [esp + 0x30]
        add esp, 0x1c
        inc eax
        mov dword ptr [esp + 0x14], eax
        jmp L4815ba
    L48159f:
        cmp al, 0x9
        jnz L4815a9
    L4815a3:
        inc dword ptr [esp + 0x14]
        jmp L4815ba
    L4815a9:
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x14], 0x0
        dec eax
        mov dword ptr [esp + 0x18], eax
    L4815ba:
        mov al, byte ptr [edi + 0x1]
        inc edi
        test al, al
        jnz L481416
        pop edi
        pop ebp
    L4815c8:
        pop esi
        pop ebx
        add esp, 0xf8
        ret
    }
}
RE_HOOK(0x4813a0, text_draw_quads_4813a0, "8b 44 24 04 81 ec f8 00 00 00");

// KI-Editor: Knoten in die Registry schreiben, Schlüssel HKLM\software (0x560054), "BTS\AI_Edit\v1.00.000" (0x56a300),
// Text 1 der Ressourcen, "Node Type %d" mit dem Byte +0xe; Werte fFlags (+0xc), fRadius (+0x1c), szNote (+0x44,
// REG_SZ). Rückgabe 1, 0 bei jedem Fehler. Schlüssel in der Reihenfolge des Originals schließen.
// FUNCTION: STTA 0x485b40
int __cdecl ai_edit_node_save_registry_485b40(const uint8_t* node) {
    HKEY node_key = nullptr, type_key = nullptr, edit_key = nullptr, software = nullptr;
    DWORD disp = 0;
    int ok = 0;
    char name[0x100];
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, str_at(0x560054), 0, 0x2001f, &software) == 0 &&
        RegCreateKeyExA(software, str_at(0x56a300), 0, nullptr, 0, 0x2001f, nullptr, &edit_key, &disp) == 0 &&
        LoadStringA(static_cast<HINSTANCE>(re::resource_module()), 1, name, 0x100) != 0 &&
        RegCreateKeyExA(edit_key, name, 0, nullptr, 0, 0x2001f, nullptr, &type_key, &disp) == 0) {
        crt_sprintf(name, str_at(0x56a2f0), node[0xe]);
        if (RegCreateKeyExA(type_key, name, 0, nullptr, 0, 0x2001f, nullptr, &node_key, &disp) == 0) {
            ok = 1;
            if (RegSetValueExA(node_key, str_at(0x56a2e8), 0, REG_DWORD, node + 0xc, 4) != 0) ok = 0;
            if (RegSetValueExA(node_key, str_at(0x56a2e0), 0, REG_DWORD, node + 0x1c, 4) != 0) ok = 0;
            const DWORD len = static_cast<DWORD>(std::strlen(reinterpret_cast<const char*>(node + 0x44)) + 1);
            if (RegSetValueExA(node_key, str_at(0x56a2d8), 0, REG_SZ, node + 0x44, len) != 0) ok = 0;
        }
    }
    if (node_key) RegCloseKey(node_key);
    if (type_key) RegCloseKey(type_key);
    if (edit_key) RegCloseKey(edit_key);
    if (software) RegCloseKey(software);
    return ok;
}
RE_HOOK(0x485b40, ai_edit_node_save_registry_485b40, "81 ec 18 01 00 00 53 55 56");

// ---- Paket w16_3 (0x48xxxx): Achsendialog, Platzierungsdatei, nächster Kantenpunkt

namespace {
auto* const scan_value_fmt_5610d4_545330 = re::orig<int __cdecl(const char* str, int* out)>(0x545330);
auto* const scan_value_fmt_569208_545370 = re::orig<int __cdecl(const char* str, int* out)>(0x545370);
auto* const crt_fopen = re::orig<void* __cdecl(const char*, const char*)>(0x54d674);
auto* const crt_fprintf = re::orig<int __cdecl(void*, const char*, ...)>(0x54e502);
auto* const crt_fclose = re::orig<int __cdecl(void*)>(0x54d5fe);
auto* const bit_mask_53c5c0 = re::orig<uint32_t __cdecl(int)>(0x53c5c0);
}  // namespace

// Achsendialog prüfen: Felder 0x427/0x428 (Gleitkomma, nur bei gesetztem Schalter 0x434 bzw. 0x3ed) nach
// vals[0]/vals[1], 0x429 (Ganzzahl 0..4) nach vals[2]. Falsche Eingabe: Meldung nach 0x5b1f8c, Fehlerdialog 0x92
// (Ergebnis 1: Fokus aufs Feld, Rückgabe 0), sonst alten Wert ins Feld zurückschreiben. Danach Bits 0/1/2 von
// g_5b2190+0x14 aus 0x434, 0x3ed und 0x42a; ist keine Achse gewählt: Meldung "Validation Error", 0. Sonst 1.
// FUNCTION: STTA 0x4852b0
int __cdecl dlg_axis_values_validate_4852b0(HWND dlg, float* vals) {
    static const int ids[3] = {0x427, 0x428, 0x429};
    char* const text = reinterpret_cast<char*>(0x5b2090);
    char* const msg = reinterpret_cast<char*>(0x5b1f8c);
    char buf[260];
    for (uint32_t i = 0; i < 3; ++i) {
        const int id = ids[i];
        HWND const item = GetDlgItem(dlg, id);
        GetWindowTextA(item, text, 0x100);
        bool bad = false;
        if (id == 0x427 || id == 0x428) {
            const int k = id - 0x427;
            if (IsDlgButtonChecked(dlg, k == 0 ? 0x434 : 0x3ed) == 0) continue;
            float f = 0.0f;
            if (scan_value_fmt_569208_545370(text, reinterpret_cast<int*>(&f)) != 0) {
                vals[k] = f;
                crt_sprintf(buf, str_at(0x569208), static_cast<double>(f));
            } else {
                crt_sprintf(msg, str_at(0x5691f0));
                bad = true;
            }
        } else if (id == 0x429) {
            int n = 0;
            if (scan_value_fmt_5610d4_545330(text, &n) != 0 && n <= 4 && n >= 0) {
                crt_sprintf(buf, str_at(0x5610d4), n);
                at<int>(vals, 8) = n;
            } else {
                crt_sprintf(msg, str_at(0x56920c), 4);
                bad = true;
            }
        } else {
            continue;
        }
        if (bad) {
            if (DialogBoxParamA(static_cast<HINSTANCE>(re::resource_module()), MAKEINTRESOURCEA(0x92), dlg,
                                reinterpret_cast<DLGPROC>(0x4851e0), 0) == 1) {
                SetFocus(item);
                return 0;
            }
            if (id == 0x429) {
                crt_sprintf(buf, str_at(0x5610d4), at<int>(vals, 8));
            } else {
                crt_sprintf(buf, str_at(0x569208), static_cast<double>(vals[id - 0x427]));
            }
        }
        SetWindowTextA(item, buf);
        InvalidateRect(item, nullptr, FALSE);
    }
    if (IsDlgButtonChecked(dlg, 0x434) != 0) {
        at<uint32_t>(x7_ptr(g_5b2190), 0x14) |= 1;
        at<uint32_t>(x7_ptr(g_5b2190), 0x14) &= ~2u;
        if (IsDlgButtonChecked(dlg, 0x3ed) != 0) at<uint32_t>(x7_ptr(g_5b2190), 0x14) &= ~1u;
    } else {
        if (IsDlgButtonChecked(dlg, 0x3ed) == 0) {
            MessageBoxA(dlg, str_at(0x569198), str_at(0x5691dc), 0);
            return 0;
        }
        at<uint32_t>(x7_ptr(g_5b2190), 0x14) |= 2;
        at<uint32_t>(x7_ptr(g_5b2190), 0x14) &= ~1u;
    }
    if (IsDlgButtonChecked(dlg, 0x42a) != 0) {
        at<uint32_t>(x7_ptr(g_5b2190), 0x14) &= ~4u;
    } else {
        at<uint32_t>(x7_ptr(g_5b2190), 0x14) |= 4;
    }
    return 1;
}
RE_HOOK(0x4852b0, dlg_axis_values_validate_4852b0, "55 8b ec 83 e4 f8 81 ec 1c 01 00 00");

// Platzierungsdatei "missions/%s/placement.txt" schreiben: 32 Listen aus Meldung 0x123 (Bitmaske je Spieler), Kopf mit
// Anzahl Einheiten, Listen und größtem Wert +0x10, je Spieler eine Zeile 'C', je Einheit (außer Typ 8, 0x22, 0x3f,
// 0x4f, 0x80, 0xc6, 0xc7) eine Zeile 'P' mit Typname, +0x14, Position +0x20 und Ausrichtung (Meldung 0x218), dazu 'F'
// mit dem Namen aus 0x487640. 0, wenn die Datei nicht aufgeht, sonst 1.
// FUNCTION: STTA 0x4876c0
int __cdecl placement_file_export_4876c0(const char* mission) {
    char path[260];
    crt_sprintf(path, str_at(0x56a6dc), mission);
    bt_log(str_at(0x56a6b8), path);
    void* const f = crt_fopen(path, str_at(0x56a6b4));
    if (f == nullptr) return 0;
    void* lists[32];
    int units = 0;
    int used = 0;
    uint32_t top = 0;
    for (int i = 0; i < 0x20; ++i) {
        const uint32_t mask = bit_mask_53c5c0(i);
        const int g = global_5b7ec4_get();
        void* const l = reinterpret_cast<void*>(input_dispatch(g, 0x123, static_cast<int>(mask), 0));
        lists[i] = l;
        if (l != nullptr) {
            ++used;
            void* const lst = static_cast<uint8_t*>(l) + 0xc;
            for (void* n = list_first(lst); n != nullptr; n = list_next(lst, n)) {
                if (at<uint32_t>(n, 0x10) > top) top = at<uint32_t>(n, 0x10);
                ++units;
            }
        }
    }
    const char* const line = str_at(0x56a654);
    crt_fprintf(f, line, '#');
    crt_fprintf(f, str_at(0x56a5f4), '#');
    crt_fprintf(f, line, '#');
    crt_fprintf(f, str_at(0x56a5e4), 'I', units, used, top);
    crt_fprintf(f, line, '#');
    crt_fprintf(f, str_at(0x56a584), '#');
    crt_fprintf(f, line, '#');
    for (int i = 0; i < 0x20; ++i) {
        void* const e = lists[i];
        if (e != nullptr) {
            crt_fprintf(f, str_at(0x56a570), 'C', static_cast<char*>(e) + 0x20, at<int>(e, 8), at<int>(e, 0x14),
                        at<int>(e, 0x18), at<int>(e, 0x1c));
        }
    }
    crt_fprintf(f, line, '#');
    crt_fprintf(f, str_at(0x56a510), '#');
    crt_fprintf(f, line, '#');
    char name[0x104];
    for (int i = 0; i < 0x20; ++i) {
        if (lists[i] == nullptr) continue;
        void* const lst = static_cast<uint8_t*>(lists[i]) + 0xc;
        for (void* n = list_first(lst); n != nullptr; n = list_next(lst, n)) {
            switch (at<int>(n, 0x1c)) {  // Sprungtabelle 0x4879bc/0x4879c4 (geprüft): diese Typen auslassen
                case 0x8:
                case 0x22:
                case 0x3f:
                case 0x4f:
                case 0x80:
                case 0xc6:
                case 0xc7:
                    continue;
                default:
                    break;
            }
            float dir[4] = {};
            input_dispatch(at<int>(n, 0xcc), 0x218, reinterpret_cast<int>(dir), 0);
            const char* const* const type = reinterpret_cast<const char* const*>(unit_type_entry(at<int>(n, 0x1c)));
            crt_fprintf(f, str_at(0x56a4f0), 'P', type[0], at<int>(n, 0x14), static_cast<double>(at<float>(n, 0x20)),
                        static_cast<double>(at<float>(n, 0x24)), static_cast<double>(at<float>(n, 0x28)),
                        static_cast<double>(dir[0]), static_cast<double>(dir[1]), static_cast<double>(dir[2]));
            if (list_name_lookup_487640(at<int>(n, 0x14), at<int>(n, 0x10), name, 0x104) != 0) {
                crt_fprintf(f, str_at(0x56a4e8), 'F', name);
            }
        }
    }
    crt_fclose(f);
    return 1;
}
RE_HOOK(0x4876c0, placement_file_export_4876c0, "55 8b ec 83 e4 f8 81 ec a4 02 00 00");

// Nächster Punkt zu pt auf den Kanten des Netzes mesh (Einträge ab key+0x30, Anzahl key+0x2c; Kante gilt, wenn Bits 0/1
// von Eintrag & 0x56a858 frei und (Eintrag >> 2) & 0xfffff == tri+8): Strecke zwischen den Knotenpunkten (+0x10) um
// shrink an beiden Enden gekürzt (nur wenn länger als 2 * shrink), z = 0. Bester Punkt nach out, Abstandsquadrat nach
// *best; 1 bei Treffer, sonst 0. x87 bitgleich (Befehlsfolge des Originals).
// FUNCTION: STTA 0x4885b0
__declspec(naked) int __cdecl edge_nearest_point_4885b0(void* mesh, void* key, void* tri, const float* pt, float shrink,
                                                        float* out, float* best) {
    __asm {
        sub esp, 0x4c
        mov edx, dword ptr [esp + 0x54]
        push ebx
        push esi
        xor esi, esi
        mov eax, dword ptr [edx + 0x30]
        mov dword ptr [esp + 0x10], esi
        lea ecx, [eax * 4 + 0x0]
        mov eax, dword ptr [esp + 0x58]
        mov ebx, dword ptr [eax + 0x14]
        mov eax, dword ptr [eax + 0x18]
        add ebx, ecx
        add eax, ecx
        mov ecx, dword ptr [edx + 0x2c]
        cmp ecx, esi
        jbe L_4888e8
        mov edx, ebx
        push ebp
        mov ebp, dword ptr [esp + 0x74]
        sub edx, eax
        push edi
        mov edi, dword ptr [esp + 0x74]
        lea ecx, [ecx * 4 - 0x4]
        mov dword ptr [esp + 0x10], eax
        mov dword ptr [esp + 0x1c], edx
    L_4885ff:
        mov eax, dword ptr [esp + 0x10]
        mov eax, dword ptr [eax]
        mov edx, eax
        and edx, dword ptr ds:[0x56a858]
        test dl, 0x3
        jnz L_4888b6
        mov edx, dword ptr [esp + 0x68]
        shr eax, 0x2
        and eax, 0xfffff
        cmp eax, dword ptr [edx + 0x8]
        jnz L_4888b6
        mov eax, dword ptr [ecx + ebx]
        add eax, 0x10
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x20], ecx
        mov ecx, dword ptr [esp + 0x1c]
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x24], edx
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x28], eax
        mov eax, dword ptr [ecx + edx]
        add eax, 0x10
        mov dword ptr [esp + 0x28], 0x0
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x2c], ecx
        push ecx
        fld dword ptr [esp + 0x30]
        fsub dword ptr [esp + 0x24]
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x34], edx
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x34]
        fsub dword ptr [esp + 0x28]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x38], eax
        mov dword ptr [esp + 0x38], 0x0
        fst dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x3c]
        faddp st(1), st(0)
        fstp dword ptr [esp]
        mov eax, 0x53c9f0  // sqrt_guarded_53c9f0
        call eax
        fld dword ptr [esp + 0x74]
        fadd st(0), st(0)
        fld st(1)
        add esp, 0x4
        fcompp
        fnstsw ax
        test ah, 0x1
        jnz L_4888b4
        fdivr dword ptr [esp + 0x70]
        mov dword ptr [esp + 0x40], 0x0
        mov ecx, dword ptr [esp + 0x6c]
        fld st(0)
        fmul dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x38]
        fadd dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x20]
        fld st(0)
        fadd dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x40]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x2c]
        fsub dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x30]
        fsub st(0), st(1)
        fstp dword ptr [esp + 0x30]
        fstp st(0)
        fld dword ptr [esp + 0x40]
        fchs
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x2c]
        fsub dword ptr [esp + 0x20]
        fst dword ptr [esp + 0x74]
        fld dword ptr [esp + 0x30]
        fsub dword ptr [esp + 0x24]
        fst dword ptr [esp + 0x14]
        fld dword ptr [ecx]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x44]
        fld dword ptr [ecx + 0x4]
        fsub dword ptr [esp + 0x24]
        fst dword ptr [esp + 0x48]
        fmul st(0), st(1)
        fld dword ptr [esp + 0x44]
        fmul st(0), st(3)
        faddp st(1), st(0)
        fst dword ptr [esp + 0x78]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x1
        jz L_4887af
        fstp st(0)
        fstp st(0)
        fld dword ptr [esp + 0x48]
        fmul dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x44]
        fmul dword ptr [esp + 0x44]
        test esi, esi
        faddp st(1), st(0)
        jz L_48878c
        fcom dword ptr [ebp]
        fnstsw ax
        test ah, 0x1
        jz L_4888b4
    L_48878c:
        mov edx, dword ptr [esp + 0x20]
        mov eax, dword ptr [esp + 0x24]
        fstp dword ptr [ebp]
        mov ecx, edi
        mov esi, 0x1
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], edx
        jmp L_4888b6
    L_4887af:
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st(0)
        fstp dword ptr [esp + 0x60]
        fstp st(0)
        fstp st(0)
        fld dword ptr [esp + 0x78]
        fmul dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x60]
        fmul dword ptr [esp + 0x60]
        fld st(1)
        fcompp
        fnstsw ax
        test ah, 0x41
        jnz L_48882e
        fstp st(0)
        fld dword ptr [ecx]
        fsub dword ptr [esp + 0x2c]
        fld dword ptr [ecx + 0x4]
        fsub dword ptr [esp + 0x30]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        test esi, esi
        faddp st(1), st(0)
        fstp st(2)
        fstp st(0)
        jz L_48880b
        fcom dword ptr [ebp]
        fnstsw ax
        test ah, 0x1
        jz L_4888b4
    L_48880b:
        mov ecx, dword ptr [esp + 0x2c]
        mov edx, dword ptr [esp + 0x30]
        fstp dword ptr [ebp]
        mov eax, edi
        mov esi, 0x1
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x34]
        mov dword ptr [eax + 0x4], edx
        mov dword ptr [eax + 0x8], ecx
        jmp L_4888b6
    L_48882e:
        fld dword ptr [esp + 0x48]
        fmul dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x44]
        fmul dword ptr [esp + 0x44]
        test esi, esi
        faddp st(1), st(0)
        fmul dword ptr [esp + 0x60]
        fsubrp st(1), st(0)
        jz L_48885a
        fld dword ptr [esp + 0x60]
        fmul dword ptr [ebp]
        fcomp st(1)
        fnstsw ax
        test ah, 0x41
        jnz L_4888b4
    L_48885a:
        fld dword ptr ds:[0x55c30c]  // g_float_one
        fdiv dword ptr [esp + 0x60]
        mov edx, dword ptr [esp + 0x14]
        mov esi, 0x1
        mov dword ptr [esp + 0x54], edx
        fld st(0)
        fmul dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x74]
        fld dword ptr [esp + 0x34]
        fsub dword ptr [esp + 0x28]
        fstp dword ptr [esp + 0x58]
        fmul st(0), st(1)
        fadd dword ptr [esp + 0x20]
        fstp dword ptr [edi]
        fld dword ptr [esp + 0x54]
        fmul st(0), st(1)
        fadd dword ptr [esp + 0x24]
        fstp dword ptr [edi + 0x4]
        fld dword ptr [esp + 0x58]
        fmul st(0), st(1)
        fadd dword ptr [esp + 0x28]
        fstp dword ptr [edi + 0x8]
        fstp st(0)
        fmul st(0), st(1)
        fstp dword ptr [ebp]
        fstp st(0)
        jmp L_4888b6
    L_4888b4:
        fstp st(0)
    L_4888b6:
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x18]
        add edx, 0x4
        mov dword ptr [esp + 0x10], edx
        mov edx, dword ptr [esp + 0x64]
        lea ecx, [eax * 4 + 0x0]
        inc eax
        cmp eax, dword ptr [edx + 0x2c]
        mov dword ptr [esp + 0x18], eax
        jc L_4885ff
        pop edi
        mov eax, esi
        pop ebp
        pop esi
        pop ebx
        add esp, 0x4c
        ret
    L_4888e8:
        mov eax, esi
        pop esi
        pop ebx
        add esp, 0x4c
        ret
    }
}
RE_HOOK(0x4885b0, edge_nearest_point_4885b0, "83 ec 4c 8b 54 24 54 53 56");

// ---- Welle 18, Paket w18_1 (Adressen 0x48xxxx): Kantenringe und Nachbarschaften des Netzes neu aufbauen
// ----------------
namespace {
auto* const edge_loop_trace_48a830 = re::orig<int __cdecl(void*, const float*, uint32_t, uint32_t, void**)>(0x48a830);

// Grenzwert übernehmen: das Original kopiert den Wert als dword (MOV), nicht über die FPU.
void copy_bits(void* dst, int dst_off, void* src, int src_off) {
    at<uint32_t>(dst, dst_off) = at<uint32_t>(src, src_off);
}
}  // namespace

// Netz mesh (Knotenliste +8, Heap +4): für jeden aktiven Knoten (Bits 0xff0000 in +0xc frei) den Kantenring über
// 0x48a830 (bis 0x1388 Punkte) sammeln, Tabellen +0x14 (Punkte) und +0x18 (Flags, alle 1) neu anlegen, je Knoten +0x2c
// Anzahl und +0x30 Start sowie die Grenzen +0x38/+0x3c (Feld +0x18), +0x4c/+0x54 (+0x10), +0x50/+0x58 (+0x14) setzen;
// Ringe mit 0 oder ab 0x28 Punkten als Fehlerzeile "N%x,L(...)" nach mesh+0x2c (60 Zeilen zu 0x100 Byte, Zähler
// +0x3c2c). Danach gemeinsame Kanten benachbarter Knoten suchen (Kante mit Bit 0x40 in +0x14 als besucht markieren), in
// beiden Flag-Einträgen Bit 0 löschen und Nachbarnummer << 2, Kantennummer << 22 und (Kante+0x14 >> 1) & 2 setzen,
// Punktpaar über 0x48d810 an 0x488420; mehr als ein Treffer je Kante: Zeile "GEx%d:N%x,...". Vorher und zum Schluss
// 0x488400 über 0x48d810. Rückgabe EAX wie im Original.
// FUNCTION: STTA 0x48a240
int __cdecl fn_48a240(void* mesh) {
    void* buf[0x1388];
    uint8_t* const list = static_cast<uint8_t*>(mesh) + 8;
    uint32_t total = 0;
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        uint8_t* const o = at<uint8_t*>(n, 8);
        if ((at<uint32_t>(o, 0xc) & 0xff0000) == 0) {
            total += static_cast<uint32_t>(edge_loop_trace_48a830(mesh, reinterpret_cast<const float*>(o + 0x10),
                                                                  0x1388, at<uint32_t>(o, 0x40), buf));
        }
    }
    if (at<void*>(mesh, 0x14)) {
        heap_free(at<void*>(mesh, 0x14));
        at<void*>(mesh, 0x14) = nullptr;
    }
    if (at<void*>(mesh, 0x18)) {
        heap_free(at<void*>(mesh, 0x18));
        at<void*>(mesh, 0x18) = nullptr;
    }
    at<int>(mesh, 0x10) = 0;
    at<int>(mesh, 0x3c2c) = 0;
    at<void*>(mesh, 0x14) = heap_alloc(at<int>(mesh, 4), static_cast<int>(total * 4));
    void* const flags = heap_alloc_zero(at<int>(mesh, 4), static_cast<int>(total * 4));
    at<void*>(mesh, 0x18) = flags;
    if (!flags || !at<void*>(mesh, 0x14)) {
        if (flags) {
            heap_free(flags);
            at<void*>(mesh, 0x18) = nullptr;
        }
        void* const pts = at<void*>(mesh, 0x14);
        if (!pts) return 0;
        const int r = heap_free(pts);
        at<void*>(mesh, 0x14) = nullptr;
        return r;
    }

    at<uint32_t>(mesh, 0x10) = total;
    uint32_t base = 0;
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        uint8_t* const o = at<uint8_t*>(n, 8);
        at<int>(o, 0x2c) = 0;
        at<int>(o, 0x3c) = 0;
        at<int>(o, 0x38) = 0;
        if (at<uint32_t>(o, 0xc) & 0xff0000) continue;
        const uint32_t cnt = static_cast<uint32_t>(
            edge_loop_trace_48a830(mesh, reinterpret_cast<const float*>(o + 0x10), 0x1388, at<uint32_t>(o, 0x40), buf));
        if (cnt < 0x28 && cnt != 0) {
            at<uint32_t>(o, 0x2c) = cnt;
            at<uint32_t>(o, 0x30) = base;
            memcpy_backward_545550(at<void**>(mesh, 0x14) + base, buf, static_cast<int>(cnt * 4));
            at<uint32_t>(o, 0x50) = 0x461c4000;  // 10000.0f
            at<uint32_t>(o, 0x4c) = 0x461c4000;
            at<uint32_t>(o, 0x38) = 0xc47a0000;  // -1000.0f
            at<uint32_t>(o, 0x58) = 0xc61c4000;  // -10000.0f
            at<uint32_t>(o, 0x54) = 0xc61c4000;
            at<uint32_t>(o, 0x3c) = 0x447a0000;  // 1000.0f
            for (uint32_t i = 0; i < cnt; ++i) {
                void* const p = buf[i];
                // FCOMP mit TEST AH,0x41: nur bei echt größer (NaN nie); mit TEST AH,1: bei kleiner oder NaN.
                if (at<float>(p, 0x18) > at<float>(o, 0x38)) copy_bits(o, 0x38, p, 0x18);
                if (!(at<float>(p, 0x18) >= at<float>(o, 0x3c))) copy_bits(o, 0x3c, p, 0x18);
                if (!(at<float>(p, 0x10) >= at<float>(o, 0x4c))) copy_bits(o, 0x4c, p, 0x10);
                if (at<float>(p, 0x10) > at<float>(o, 0x54)) copy_bits(o, 0x54, p, 0x10);
                if (!(at<float>(p, 0x14) >= at<float>(o, 0x50))) copy_bits(o, 0x50, p, 0x14);
                if (at<float>(p, 0x14) > at<float>(o, 0x58)) copy_bits(o, 0x58, p, 0x14);
            }
            base += cnt;
        } else {
            const int k = at<int>(mesh, 0x3c2c);
            if (k != 0x3c) {
                at<int>(mesh, 0x3c2c) = k + 1;
                crt_sprintf(static_cast<char*>(mesh) + k * 0x100 + 0x2c, str_at(0x56a8f8), at<int>(o, 8),
                            static_cast<double>(at<float>(o, 0x10)), static_cast<double>(at<float>(o, 0x14)),
                            static_cast<double>(at<float>(o, 0x18)));
            }
            at<int>(o, 0x2c) = 0;
            at<int>(o, 0x30) = 0;
        }
    }
    for (uint32_t i = 0; i < base; ++i) at<int*>(mesh, 0x18)[i] = 1;
    foreach_unvisited_48d810(mesh, reinterpret_cast<ListCb4>(0x488400), 0);

    for (void* n = list_first(list); n; n = list_next(list, n)) {
        uint8_t* const o = at<uint8_t*>(n, 8);
        if (at<uint32_t>(o, 0xc) & 0xff0000) continue;
        for (void* e = list_first(o); e; e = list_next(o, e)) {
            uint8_t* const edge = at<uint8_t*>(e, 8);
            const uint32_t ef = at<uint32_t>(edge, 0x14);
            if (ef & 0x40) continue;
            at<uint32_t>(edge, 0x14) = ef | 0x40;
            uint8_t* other = at<uint8_t*>(edge, 0xc);
            if (other == o) other = at<uint8_t*>(edge, 0x10);
            const uint32_t base_a = at<uint32_t>(o, 0x30);
            const uint32_t base_b = at<uint32_t>(other, 0x30);
            uint32_t matches = 0;
            const uint32_t cnt_a = at<uint32_t>(o, 0x2c);
            if (cnt_a == 0) continue;
            // Kante (a[i-1], a[i]) gegen (b[j], b[j-1]); Vorgänger von Index 0 ist der letzte Punkt des Rings.
            uint32_t prev_i = cnt_a - 1;
            for (uint32_t i = 0; i < at<uint32_t>(o, 0x2c); prev_i = i, ++i) {
                const uint32_t cnt_b = at<uint32_t>(other, 0x2c);
                if (cnt_b == 0) continue;
                uint32_t prev_j = cnt_b - 1;
                for (uint32_t j = 0; j < at<uint32_t>(other, 0x2c); prev_j = j, ++j) {
                    const int* const pts = at<int*>(mesh, 0x14);
                    if (pts[base_a + prev_i] != pts[base_b + j]) continue;
                    if (pts[base_a + i] != pts[base_b + prev_j]) continue;
                    const uint32_t ia = base_a + i;
                    const uint32_t ib = base_b + j;
                    at<uint32_t*>(mesh, 0x18)[ia] &= 0xfffffffe;
                    at<uint32_t*>(mesh, 0x18)[ia] |= at<uint32_t>(other, 8) << 2;
                    at<uint32_t*>(mesh, 0x18)[ib] &= 0xfffffffe;
                    at<uint32_t*>(mesh, 0x18)[ib] |= at<uint32_t>(o, 8) << 2;
                    int pair[2];
                    pair[0] = at<int*>(mesh, 0x14)[base_a + prev_i];
                    pair[1] = at<int*>(mesh, 0x14)[ia];
                    foreach_unvisited_48d810(mesh, reinterpret_cast<ListCb4>(0x488420), reinterpret_cast<int>(pair));
                    at<uint32_t*>(mesh, 0x18)[ib] |= at<uint32_t>(edge, 8) << 0x16;
                    at<uint32_t*>(mesh, 0x18)[ia] |= at<uint32_t>(edge, 8) << 0x16;
                    at<uint32_t*>(mesh, 0x18)[ib] |= (at<uint32_t>(edge, 0x14) >> 1) & 2;
                    at<uint32_t*>(mesh, 0x18)[ia] |= (at<uint32_t>(edge, 0x14) >> 1) & 2;
                    ++matches;
                }
            }
            if (matches > 1) {
                const int k = at<int>(mesh, 0x3c2c);
                if (k != 0x3c) {
                    at<int>(mesh, 0x3c2c) = k + 1;
                    crt_sprintf(static_cast<char*>(mesh) + k * 0x100 + 0x2c, str_at(0x56a8d8), matches, at<int>(o, 8),
                                static_cast<double>(at<float>(o, 0x10)), static_cast<double>(at<float>(o, 0x14)),
                                static_cast<double>(at<float>(o, 0x18)));
                }
            }
        }
    }
    return foreach_unvisited_48d810(mesh, reinterpret_cast<ListCb4>(0x488400), 0);
}
RE_HOOK(0x48a240, fn_48a240, "55 8b ec 83 e4 f8 b8 54 4e 00 00");

// ---- Welle 19, Paket w19_1 (0x48dcb0)

namespace {
auto* const list_take_first = re::orig<void* __cdecl(void*)>(0x53c100);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const timer_258_replace_492270 = re::orig<int __cdecl(void*, int, int, int)>(0x492270);
auto* const quat_from_vectors_fallback_53c220 =
    re::orig<void __cdecl(const float*, const float*, const float*, float*)>(0x53c220);
auto* const quat_to_matrix4_53cb90 = re::orig<void __cdecl(float*, const float*)>(0x53cb90);
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
auto* const fn_49fc60 =
    re::orig<int __cdecl(void*, int, int, int, const void*, const void*, const void*, void*, void*, int*, int)>(
        0x49fc60);
auto* const ground_height_objects_488fd0 = re::orig<int __cdecl(int, void*, int, float*, float*, int)>(0x488fd0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const quat_from_vectors_53c310 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c310);
auto* const effect_spawn_pair_vec_42bc90 = re::orig<int __cdecl(void*, float*, int)>(0x42bc90);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const dynamic_object_create_5400b0 = re::orig<void* __cdecl(int, int, int, int, void*, int)>(0x5400b0);
auto* const quat_mul_53cef0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53cef0);
auto* const list_free_objects_492d90 = re::orig<int __cdecl(void*, int, void*)>(0x492d90);
const float& g_float_55c320 = re::global<const float>(0x55c320);
float (&g_5b3160)[3] = re::global<float[3]>(0x5b3160);  // Zielpunkt des besten Eintrags
}  // namespace

// Gruppe group (Einträge +0x48, je 0x20 Byte: +0 Punkt, +0xc Versatz, +0x1c Einheit; Anzahl +0x68) auf pos mit Richtung
// dir ausrichten. Objekte der Liste mgr+0x250 (mgr = target+0x2c -> +8) nach Art (+8 -> +0x14) sortieren: mgr+0x240,
// mgr+0x244, sonst Objekt freigeben und den Knoten merken; dann 0x492270. Drehung von (0,-1,0) nach dir als Matrix; je
// Eintrag Punkt a und Versatz b drehen, b * scale (Float-Bits), Ziel c = pos + b, über 0x49fc60 (Nachricht 0x21 der
// Einheit +0xc8) auf den Boden im Bereich von pos (0x488dc0) legen: Treffer -> Bodenpunkt und Normale (0x488fd0),
// Drehung von (0,0,1) zur Normalen; ohne Treffer pos + b und keine Drehung. msg 0x26e: Punkte merken, Abstand über
// 0x280 melden (Antwort 0: 0x42bc90(..., 1), 2: 0x42bc90(..., 0), 1 und 2: am Ende nichts senden); sonst bei propagate
// 0x1f (a) und msg (Ziel) an die Einheit. Markierungsobjekt je Eintrag aus den sortierten Listen oder neu (Vorlage
// mgr+0x248 bzw. +0x24c), Lage und Ziel setzen, zurück in mgr+0x250. Beim besten Eintrag das Ziel nach 0x5b3160. Am
// Ende bei msg 0x26e, propagate und ohne Abbruch alle gemerkten Punkte senden; übrige Knoten über 0x492d90 entsorgen
// (Rückgabe des letzten Aufrufs, 0 ohne besten Eintrag oder Bereich).
// FUNCTION: STTA 0x48dcb0
int __cdecl fn_48dcb0(int target, void* group, int msg, const float* pos, const float* dir, int scale_bits,
                      int propagate) {
    int ok = 1;
    void* best = best_entry_48e740(group, nullptr);
    if (!best) return 0;
    void* area = find_entry_containing_point_488dc0(at<void*>(at<void*>(at<void*>(best, 0xc4), 0xc), 0x28), pos);
    if (!area) return 0;
    uint8_t* mgr = at<uint8_t*>(at<void*>(reinterpret_cast<void*>(target), 0x2c), 8);
    float fwd[3] = {0.0f, -1.0f, 0.0f};
    const float up[3] = {0.0f, 0.0f, 1.0f};
    uint32_t list_244[2];
    uint32_t list_240[2];
    uint32_t list_free[2];
    list_init(list_244);
    list_init(list_240);
    list_init(list_free);
    for (void* node = list_take_first(mgr + 0x250); node; node = list_take_first(mgr + 0x250)) {
        void* obj = at<void*>(node, 8);
        const int kind = at<int>(obj, 0x14);
        if (kind == at<int>(mgr, 0x240)) {
            list_push_front(list_240, node);
        } else if (kind == at<int>(mgr, 0x244)) {
            list_push_front(list_244, node);
        } else {
            spw_object_free_53f970(obj);
            at<void*>(node, 8) = nullptr;
            list_push_front(list_free, node);
        }
    }
    timer_258_replace_492270(mgr, target, 1, 0);
    float z_axis[3] = {0.0f, 0.0f, 1.0f};
    float quat[4];
    struct {
        uint8_t scratch[12];  // Puffer für 0x49fc60, wie im Original direkt vor der Matrix
        float matrix[16];
    } fr;
    float* const matrix = fr.matrix;
    quat_from_vectors_fallback_53c220(fwd, dir, z_axis, quat);
    quat_to_matrix4_53cb90(matrix, quat);
    float scale;
    std::memcpy(&scale, &scale_bits, sizeof scale);
    float a[3], b[3], c[3], d[3], e[3], n[3], q[4];
    float init[8];  // Startwerte für 0x5400b0; init + 3 dient danach als Drehung zum Eintrag (wie im Original)
    float* const q_entry = init + 3;
    int flag = 0;
    int use_240 = 0;
    float saved_a[40][3];
    float saved_d[40][3];
    for (uint32_t i = 0; i < at<uint32_t>(group, 0x68); ++i) {
        matrix_transform_vec3_53c7d0(matrix, reinterpret_cast<const float*>(at<uint8_t*>(group, 0x48) + i * 0x20), a);
        matrix_transform_vec3_53c7d0(matrix, reinterpret_cast<const float*>(at<uint8_t*>(group, 0x48) + i * 0x20 + 0xc),
                                     b);
        b[0] = b[0] * scale;
        b[1] = b[1] * scale;
        b[2] = b[2] * scale;
        c[0] = b[0] + pos[0];
        void* unit = at<void*>(at<uint8_t*>(group, 0x48) + i * 0x20, 0x1c);
        c[1] = b[1] + pos[1];
        c[2] = b[2] + pos[2];
        uint8_t* info = at<uint8_t*>(unit, 0xc4);
        const int disp = input_dispatch(at<int>(unit, 0xc8), 0x21, 0, 0);
        const int hit = fn_49fc60(at<void*>(at<void*>(info, 0xc), 0x28), reinterpret_cast<int>(area),
                                  at<int>(info, 0x10), disp, pos, c, info + 0x34, d, fr.scratch, &flag, 3);
        if (hit == 0) {
            e[0] = b[0] + pos[0];
            use_240 = 0;
            q[0] = 0.0f;
            q[1] = 0.0f;
            q[2] = 0.0f;
            q[3] = 1.0f;
            e[1] = b[1] + pos[1];
            d[0] = e[0];
            e[2] = b[2] + pos[2];
            d[1] = e[1];
            d[2] = e[2];
        } else {
            e[0] = b[0] + pos[0];
            use_240 = flag == 0;
            e[1] = b[1] + pos[1];
            e[2] = b[2] + pos[2];
            void* world = at<void*>(at<void*>(at<void*>(unit, 0xc4), 0xc), 0x28);
            ground_height_objects_488fd0(at<int>(world, 0x3c30), world, hit, e, n, 0);
            if (flag != 0) {
                world = at<void*>(at<void*>(at<void*>(unit, 0xc4), 0xc), 0x28);
                ground_height_objects_488fd0(at<int>(world, 0x3c30), world, hit, d, nullptr, 0);
            } else {
                d[2] = e[2];
            }
            if (!(n[2] >= g_float_55c320)) {  // kleiner oder NaN
                n[0] = 0.0f;
                n[1] = 0.0f;
                n[2] = 1.0f;
            } else {
                vec3_normalize_53ca50(n);
            }
            quat_from_vectors_53c310(up, n, q);
        }
        if (msg == 0x26e) {
            std::memcpy(saved_a[i], a, sizeof a);
            std::memcpy(saved_d[i], d, sizeof d);
            float dist = vec3_distance_53c990(&at<float>(unit, 0x20), d);
            const int r = input_dispatch(at<int>(unit, 0xcc), 0x280, reinterpret_cast<int>(&dist), 0);
            if (r == 0) {
                effect_spawn_pair_vec_42bc90(unit, d, 1);
            } else if (r == 1 || r == 2) {
                if (r == 2) effect_spawn_pair_vec_42bc90(unit, d, 0);
                ok = 0;
                use_240 = 0;
            }
        } else if (propagate != 0) {
            input_dispatch(at<int>(unit, 0xc8), 0x1f, reinterpret_cast<int>(a), 0);
            input_dispatch(at<int>(unit, 0xcc), msg, reinterpret_cast<int>(d), 0);
        }
        if (unit == best) {
            g_5b3160[0] = d[0];
            g_5b3160[1] = d[1];
            g_5b3160[2] = d[2];
        }
        void* node = list_take_first(use_240 ? list_240 : list_244);
        if (!node) {
            node = list_take_first(list_free);
            if (!node) node = heap_alloc_zero(at<int>(mgr, 0), 0xc);
            if (node) {
                init[3] = 0.0f;
                init[4] = 0.0f;
                init[5] = 0.0f;
                init[6] = 1.0f;
                init[0] = 0.0f;
                init[1] = 0.0f;
                init[2] = 0.0f;
                init[7] = 1.0f;
                const int templ = at<int>(mgr, use_240 ? 0x248 : 0x24c);
                const int scene = global_5b7f14_get();
                void* obj = dynamic_object_create_5400b0(scene, templ, 0, 0, init, 0);
                at<void*>(node, 8) = obj;
                if (obj) {
                    at<uint32_t>(obj, 0xc) |= 0x82000000u;
                    at<uint32_t>(at<void*>(node, 8), 0x128) = 0x43340000u;  // 180.0
                    at<uint32_t>(at<void*>(node, 8), 0x12c) = 0x43340000u;
                    at<uint32_t>(at<void*>(node, 8), 0x130) = 0x43340000u;
                    at<uint32_t>(at<void*>(node, 8), 0x134) = 0x43340000u;
                }
            }
        }
        if (node) {
            if (at<void*>(node, 8)) {
                z_axis[0] = 0.0f;
                z_axis[1] = 0.0f;
                z_axis[2] = 1.0f;
                vec3_normalize_53ca50(fwd);
                vec3_normalize_53ca50(a);
                quat_from_vectors_fallback_53c220(fwd, a, z_axis, q_entry);
                quat_mul_53cef0(q, q_entry, &at<float>(at<void*>(node, 8), 0x24));
                at<uint32_t>(at<void*>(node, 8), 0x34) = 0x3f800000u;  // 1.0
                std::memcpy(at<uint8_t*>(node, 8) + 0x18, e, sizeof e);
            }
            list_push_back(mgr + 0x250, node);
            uint8_t* obj = at<uint8_t*>(node, 8);
            at<float>(obj, 0x20) = at<float>(obj, 0x20) + g_float_55c320;
        }
    }
    if (propagate != 0 && msg == 0x26e && ok != 0) {
        for (uint32_t i = 0; i < at<uint32_t>(group, 0x68); ++i) {
            void* unit = at<void*>(at<uint8_t*>(group, 0x48) + i * 0x20, 0x1c);
            input_dispatch(at<int>(unit, 0xc8), 0x1f, reinterpret_cast<int>(saved_a[i]), 0);
            input_dispatch(at<int>(unit, 0xcc), 0x26e, reinterpret_cast<int>(saved_d[i]), 0);
        }
    }
    list_free_objects_492d90(mgr, target, list_244);
    list_free_objects_492d90(mgr, target, list_240);
    return list_free_objects_492d90(mgr, target, list_free);
}
RE_HOOK(0x48dcb0, fn_48dcb0, "81 ec f4 04 00 00 53 57");

// ---- Welle 21, Paket 0: Funktionen mit Sprungtabellen als naked asm 1:1 ----
namespace {
auto* const scan_value_fmt_56a388_5452f0 = re::orig<int __cdecl(const char*, uint32_t*)>(0x5452f0);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const lowest_set_bit_53c5e0 = re::orig<int __cdecl(uint32_t v)>(0x53c5e0);
auto* const plparse_scale_493570 = re::orig<void __cdecl(int a, int b)>(0x493570);
auto* const unit_type_index_by_name_49b890 = re::orig<int __cdecl(const char*)>(0x49b890);
}  // namespace

// Dialog: die sieben Eingabefelder 0x412 bis 0x426 lesen, prüfen und in entry schreiben (Bytetabellen
// 0x486968/0x48699c), bei Fehler Meldungsdialog 0x92 und Fokus aufs Feld. Rückgabe 1 (alles übernommen) oder 0. Ablauf
// als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix, call
// über Zeiger bzw. direkt und Sprungtabellen als cmp/je-Kette).
// FUNCTION: STTA 0x486430
__declspec(naked) int __cdecl placement_dlg_apply_fields_486430(HWND /*dlg*/, void* /*entry*/) {
    __asm {
        push ebp
        mov ebp, esp
        and esp, 0xfffffff8
        sub esp, 0x13c
        push ebx
        mov ebx, dword ptr ds:[0x55c1a8]
        push esi
        lea eax, dword ptr [esp + 0x28]
        push edi
        mov edi, dword ptr [ebp + 0xc]
        mov dword ptr [esp + 0x2c], 0x412
        mov dword ptr [esp + 0x30], 0x413
        mov dword ptr [esp + 0x34], 0x414
        mov dword ptr [esp + 0x38], 0x415
        mov dword ptr [esp + 0x3c], 0x417
        mov dword ptr [esp + 0x40], 0x426
        mov dword ptr [esp + 0x44], 0x421
        mov dword ptr [esp + 0x18], 0x0
        mov dword ptr [esp + 0x14], eax
    L_486490:
        mov ecx, dword ptr [esp + 0x14]
        mov edx, dword ptr [ebp + 0x8]
        mov eax, dword ptr [ecx]
        push eax
        push edx
        call dword ptr ds:[0x55c1c8]
        mov esi, eax
        push 0x100
        push 0x5b2350
        push esi
        call dword ptr ds:[0x55c214]
        mov eax, dword ptr [esp + 0x14]
        mov eax, dword ptr [eax]
        add eax, 0xfffffbee
        cmp eax, 0x14
        mov dword ptr [esp + 0x28], eax
        ja L_486913
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_486968]
        cmp ecx, 0
        je L_4864db
        cmp ecx, 1
        je L_48654a
        cmp ecx, 2
        je L_4865a8
        cmp ecx, 3
        je L_4865f0
        cmp ecx, 4
        je L_486638
        cmp ecx, 5
        je L_486730
        cmp ecx, 6
        je L_486913
        int 3  // Sprungtabelle 0x48694c (7 Einträge), ecx vorher geprüft
    L_4864db:
        lea edx, dword ptr [esp + 0x10]
        push edx
        push 0x5b2350
        call dword ptr [scan_value_fmt_5610d4_545330]
        add esp, 0x8
        test eax, eax
        jz L_48652e
        mov eax, dword ptr [esp + 0x10]
        cmp eax, 0xff
        jg L_48652e
        push eax
        lea eax, dword ptr [esp + 0x4c]
        push 0x5610d4
        push eax
        call dword ptr [crt_sprintf]
        mov ecx, dword ptr [edi + 0x4]
        mov edx, dword ptr [esp + 0x1c]
        and ecx, 0xff00ffff
        add esp, 0xc
        shl edx, 0x10
        or ecx, edx
        lea eax, dword ptr [esp + 0x48]
        mov dword ptr [edi + 0x4], ecx
        push eax
        jmp L_486905
    L_48652e:
        push 0xff
        push 0x56920c
        push 0x5b21f4
        call dword ptr [crt_sprintf]
        add esp, 0xc
        jmp L_4867b9
    L_48654a:
        lea ecx, dword ptr [esp + 0xc]
        push ecx
        push 0x5b2350
        call dword ptr [scan_value_fmt_569208_545370]
        add esp, 0x8
        test eax, eax
        jz L_48659e
        fld dword ptr [esp + 0xc]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_48659e
        fld dword ptr [esp + 0xc]
        sub esp, 0x8
        lea edx, dword ptr [esp + 0x50]
        fstp qword ptr [esp]
        push 0x569208
        push edx
        call dword ptr [crt_sprintf]
        mov eax, dword ptr [esp + 0x1c]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x48]
        mov dword ptr [edi + 0x14], eax
        push ecx
        jmp L_486905
    L_48659e:
        push 0x56a408
        jmp L_4867ac
    L_4865a8:
        lea edx, dword ptr [esp + 0xc]
        push edx
        push 0x5b2350
        call dword ptr [scan_value_fmt_569208_545370]
        add esp, 0x8
        test eax, eax
        jnz L_4865c8
        push 0x5691f0
        jmp L_4867ac
    L_4865c8:
        fld dword ptr [edi + 0x30]
        fcomp dword ptr [esp + 0xc]
        fnstsw ax
        test ah, 0x1
        jz L_4865e0
        push 0x56a3e4
        jmp L_4867ac
    L_4865e0:
        mov eax, dword ptr [esp + 0xc]
        fld dword ptr [esp + 0xc]
        mov dword ptr [edi + 0x34], eax
        jmp L_4868e8
    L_4865f0:
        lea eax, dword ptr [esp + 0xc]
        push eax
        push 0x5b2350
        call dword ptr [scan_value_fmt_569208_545370]
        add esp, 0x8
        test eax, eax
        jnz L_486610
        push 0x5691f0
        jmp L_4867ac
    L_486610:
        fld dword ptr [edi + 0x34]
        fcomp dword ptr [esp + 0xc]
        fnstsw ax
        test ah, 0x41
        jnz L_486628
        push 0x56a3c4
        jmp L_4867ac
    L_486628:
        mov ecx, dword ptr [esp + 0xc]
        fld dword ptr [esp + 0xc]
        mov dword ptr [edi + 0x30], ecx
        jmp L_4868a7
    L_486638:
        mov ecx, dword ptr [ebp + 0x8]
        push 0x416
        push ecx
        call dword ptr ds:[0x55c210]
        test eax, eax
        jz L_486913
        lea edx, dword ptr [esp + 0x10]
        push edx
        push 0x5b2350
        call dword ptr [scan_value_fmt_56a388_5452f0]
        add esp, 0x8
        test eax, eax
        jz L_486729
        mov eax, dword ptr [esp + 0x10]
        test eax, eax
        jl L_486729
        push eax
        mov eax, dword ptr ds:[0x5b234c]
        push eax
        call list_find_obj_field8_48bc40
        add esp, 0x8
        test eax, eax
        jnz L_4866a4
        mov ecx, dword ptr [esp + 0x10]
        push ecx
        push 0x56a374
        push 0x5b21f4
        call dword ptr [crt_sprintf]
        add esp, 0xc
        jmp L_4867b9
    L_4866a4:
        mov edx, dword ptr [eax + 0xc]
        and edx, 0xff0000
        cmp edx, 0x10000
        jnz L_48670d
        mov eax, dword ptr [esp + 0x14]
        cmp dword ptr [eax], 0x417
        jnz L_4866d9
        mov ecx, dword ptr [edi + 0x38]
        mov eax, dword ptr [esp + 0x10]
        mov edx, ecx
        xor edx, eax
        and edx, 0xffff
        xor edx, ecx
        mov dword ptr [edi + 0x38], edx
        jmp L_4866f0
    L_4866d9:
        mov eax, dword ptr [esp + 0x10]
        mov edx, dword ptr [edi + 0x38]
        mov ecx, eax
        and edx, 0xffff
        shl ecx, 0x10
        or ecx, edx
        mov dword ptr [edi + 0x38], ecx
    L_4866f0:
        push eax
        lea eax, dword ptr [esp + 0x4c]
        push 0x56a388
        push eax
        call dword ptr [crt_sprintf]
        add esp, 0xc
        lea ecx, dword ptr [esp + 0x48]
        push ecx
        jmp L_486905
    L_48670d:
        mov edx, dword ptr [esp + 0x10]
        push edx
        push 0x56a35c
        push 0x5b21f4
        call dword ptr [crt_sprintf]
        add esp, 0xc
        jmp L_4867b9
    L_486729:
        push 0x56a340
        jmp L_4867ac
    L_486730:
        lea eax, dword ptr [esp + 0x24]
        lea ecx, dword ptr [esp + 0x20]
        push eax
        lea edx, dword ptr [esp + 0x20]
        push ecx
        push edx
        push 0x56a3b4
        push 0x5b2350
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x14
        cmp eax, 0x3
        jnz L_4867a7
        fld dword ptr [esp + 0x24]
        mov ecx, dword ptr [esp + 0x1c]
        sub esp, 0x8
        mov edx, dword ptr [esp + 0x28]
        lea eax, dword ptr [edi + 0x8]
        fstp qword ptr [esp]
        fld dword ptr [esp + 0x28]
        sub esp, 0x8
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x34]
        fstp qword ptr [esp]
        fld dword ptr [esp + 0x2c]
        sub esp, 0x8
        mov dword ptr [eax + 0x4], edx
        lea edx, dword ptr [esp + 0x60]
        fstp qword ptr [esp]
        push 0x56a3a8
        push edx
        mov dword ptr [eax + 0x8], ecx
        call dword ptr [crt_sprintf]
        add esp, 0x20
        lea eax, dword ptr [esp + 0x48]
        push eax
        jmp L_486905
    L_4867a7:
        push 0x56a38c
    L_4867ac:
        push 0x5b21f4
        call dword ptr [crt_sprintf]
        add esp, 0x8
    L_4867b9:
        mov ecx, dword ptr [ebp + 0x8]
        push 0x0
        push 0x486200
        push ecx
        push 0x92
        call dword ptr [resource_module]
        push eax
        call dword ptr ds:[0x55c1b4]
        cmp eax, 0x1
        jz L_48693c
        mov eax, dword ptr [esp + 0x28]
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_48699c]
        cmp edx, 0
        je L_4868c6
        cmp edx, 1
        je L_4868e5
        cmp edx, 2
        je L_4868a4
        cmp edx, 3
        je L_486882
        cmp edx, 4
        je L_486823
        cmp edx, 5
        je L_4867f1
        cmp edx, 6
        je L_486913
        int 3  // Sprungtabelle 0x486980 (7 Einträge), edx vorher geprüft
    L_4867f1:
        fld dword ptr [edi + 0x10]
        sub esp, 0x8
        lea ecx, dword ptr [esp + 0x50]
        fstp qword ptr [esp]
        fld dword ptr [edi + 0xc]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [edi + 0x8]
        sub esp, 0x8
        fstp qword ptr [esp]
        push 0x56a3a8
        push ecx
        call dword ptr [crt_sprintf]
        add esp, 0x20
        jmp L_486900
    L_486823:
        mov eax, dword ptr [edi + 0x38]
        test eax, eax
        jz L_48686e
        mov ecx, dword ptr [esp + 0x14]
        cmp dword ptr [ecx], 0x417
        jnz L_486853
        and eax, 0xffff
        lea edx, dword ptr [esp + 0x48]
        push eax
        push 0x56a388
        push edx
        call dword ptr [crt_sprintf]
        add esp, 0xc
        jmp L_486900
    L_486853:
        shr eax, 0x10
        push eax
        lea eax, dword ptr [esp + 0x4c]
        push 0x56a388
        push eax
        call dword ptr [crt_sprintf]
        add esp, 0xc
        jmp L_486900
    L_48686e:
        lea ecx, dword ptr [esp + 0x48]
        push 0x5b188c
        push ecx
        call dword ptr [crt_sprintf]
        add esp, 0x8
        jmp L_486900
    L_486882:
        fld dword ptr [edi + 0x30]
        sub esp, 0x8
        lea eax, dword ptr [esp + 0x50]
        fstp qword ptr [esp]
        push 0x569208
        push eax
        call dword ptr [crt_sprintf]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x48]
        push ecx
        jmp L_486905
    L_4868a4:
        fld dword ptr [edi + 0x34]
    L_4868a7:
        sub esp, 0x8
        lea edx, dword ptr [esp + 0x50]
        fstp qword ptr [esp]
        push 0x569208
        push edx
        call dword ptr [crt_sprintf]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x48]
        push eax
        jmp L_486905
    L_4868c6:
        xor ecx, ecx
        lea edx, dword ptr [esp + 0x48]
        mov cl, byte ptr [edi + 0x6]
        push ecx
        push 0x5610d4
        push edx
        call dword ptr [crt_sprintf]
        add esp, 0xc
        lea eax, dword ptr [esp + 0x48]
        push eax
        jmp L_486905
    L_4868e5:
        fld dword ptr [edi + 0x14]
    L_4868e8:
        sub esp, 0x8
        lea ecx, dword ptr [esp + 0x50]
        fstp qword ptr [esp]
        push 0x569208
        push ecx
        call dword ptr [crt_sprintf]
        add esp, 0x10
    L_486900:
        lea edx, dword ptr [esp + 0x48]
        push edx
    L_486905:
        push esi
        call ebx
        push 0x0
        push 0x0
        push esi
        call dword ptr ds:[0x55c1ac]
    L_486913:
        mov eax, dword ptr [esp + 0x18]
        mov edx, dword ptr [esp + 0x14]
        inc eax
        add edx, 0x4
        cmp eax, 0x7
        mov dword ptr [esp + 0x18], eax
        mov dword ptr [esp + 0x14], edx
        jc L_486490
        mov eax, 0x1
        pop edi
        pop esi
        pop ebx
        mov esp, ebp
        pop ebp
        ret
    L_48693c:
        push esi
        call dword ptr ds:[0x55c1b0]
        pop edi
        pop esi
        xor eax, eax
        pop ebx
        mov esp, ebp
        pop ebp
        ret
    }
}
RE_HOOK(0x486430, placement_dlg_apply_fields_486430, "55 8b ec 83 e4 f8 81 ec 3c 01 00 00");

// missions/<name>/placement.txt einlesen, je Zeile nach dem ersten Zeichen (Bytetabelle 0x487f24): C ("%c %s %d %d %d
// %d", Eintrag über 0x124 in Slot lowest_set_bit), F (Name für 0x487470/0x487560), I (gelesen, ungenutzt), P (Einheit,
// Typ über 0x49b890, Typen 8/0x22/0x3f/0x4f/0xc6/0xc7 übersprungen über 0x487f3c), A (bt_fatal); Einheiten über
// 0x49ade0 anlegen. Rückgabe 1 (Datei offen) oder 0. Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl
// gegen die Exe verglichen; abweichend nur DS-Präfix, call über Zeiger bzw. direkt und Sprungtabellen als
// cmp/je-Kette).
// FUNCTION: STTA 0x487a90
__declspec(naked) int __cdecl placement_file_import_487a90(const char* /*mission*/) {
    __asm {
        sub esp, 0xc1c
        push ebx
        push ebp
        push esi
        xor ebx, ebx
        push edi
        push ebx
        push ebx
        push 0x115
        xor edi, edi
        xor esi, esi
        xor ebp, ebp
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        call dword ptr [send_122_49ab00]
        mov dword ptr [esp + 0x38], eax
        push 0x80
        lea eax, dword ptr [esp + 0xb8]
        push ebx
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [esp + 0xc4c]
        lea edx, dword ptr [esp + 0x344]
        push ecx
        push 0x56a6dc
        push edx
        call dword ptr [crt_sprintf]
        lea eax, dword ptr [esp + 0x350]
        push eax
        push 0x56a820
        call dword ptr [bt_log]
        lea ecx, dword ptr [esp + 0x358]
        push 0x560a74
        push ecx
        call dword ptr [crt_fopen]
        add esp, 0x38
        cmp eax, ebx
        mov dword ptr [esp + 0x24], eax
        jz L_487eff
        lea edx, dword ptr [esp + 0x42c]
        push edx
        push eax
        call read_line_48bf30
        add esp, 0x8
        test eax, eax
        jz L_487ee2
    L_487b36:
        lea eax, dword ptr [esp + 0x13]
        lea ecx, dword ptr [esp + 0x42c]
        push eax
        push 0x56a818
        push ecx
        call dword ptr [crt_sscanf_54d6d9]
        movsx eax, byte ptr [esp + 0x1f]
        add eax, -0x41
        add esp, 0xc
        cmp eax, 0xf
        ja L_487e55
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_487f24]
        cmp edx, 0
        je L_487e48
        cmp edx, 1
        je L_487b9e
        cmp edx, 2
        je L_487c17
        cmp edx, 3
        je L_487b70
        cmp edx, 4
        je L_487c4c
        cmp edx, 5
        je L_487e55
        int 3  // Sprungtabelle 0x487f0c (6 Einträge), edx vorher geprüft
    L_487b70:
        lea eax, dword ptr [esp + 0x7c]
        lea ecx, dword ptr [esp + 0x78]
        push eax
        lea edx, dword ptr [esp + 0x74]
        push ecx
        lea eax, dword ptr [esp + 0x1b]
        push edx
        push eax
        lea ecx, dword ptr [esp + 0x43c]
        push 0x56a808
        push ecx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x18
        jmp L_487e55
    L_487b9e:
        lea edx, dword ptr [esp + 0x74]
        lea eax, dword ptr [esp + 0x6c]
        push edx
        lea ecx, dword ptr [esp + 0x84]
        push eax
        lea edx, dword ptr [esp + 0x1c]
        push ecx
        lea eax, dword ptr [esp + 0x90]
        push edx
        lea ecx, dword ptr [esp + 0x23]
        push eax
        push ecx
        lea edx, dword ptr [esp + 0x444]
        push 0x56a7f4
        push edx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x20
        cmp eax, 0x6
        jnz L_487e55
        lea eax, dword ptr [esp + 0x84]
        push ebx
        push eax
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esp + 0x24]
        mov esi, eax
        push ecx
        call dword ptr [lowest_set_bit_53c5e0]
        mov edx, dword ptr [esi + 0x8]
        add esp, 0x14
        mov dword ptr [esp + eax*4 + 0xa4], edx
        jmp L_487e55
    L_487c17:
        lea eax, dword ptr [esp + 0x124]
        lea ecx, dword ptr [esp + 0x13]
        push eax
        push ecx
        lea edx, dword ptr [esp + 0x434]
        push 0x56a7ec
        push edx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x10
        cmp eax, 0x2
        jnz L_487e55
        mov ebp, 0x1
        jmp L_487e55
    L_487c4c:
        cmp edi, ebx
        jz L_487cce
        mov eax, dword ptr [esp + 0x30]
        push ebx
        push eax
        push 0x123
        xor esi, esi
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        add eax, 0xc
        cmp ebp, 0x1
        mov dword ptr [esp + 0x4c], eax
        jnz L_487c89
        lea ecx, dword ptr [esp + 0x124]
        push ecx
        call find_or_load_by_name_487470
        add esp, 0x4
        mov esi, eax
    L_487c89:
        lea edx, dword ptr [esp + 0x2c]
        push esi
        push edx
        call dword ptr [dispatch_113_49ade0]
        mov edi, eax
        push edi
        call unit_send_pos_488000
        add esp, 0xc
        cmp esi, ebx
        jz L_487cad
        push edi
        push esi
        call dword ptr [plparse_scale_493570]
        add esp, 0x8
    L_487cad:
        cmp ebp, 0x1
        jnz L_487cca
        mov ecx, dword ptr [edi + 0x10]
        mov edx, dword ptr [edi + 0x14]
        lea eax, dword ptr [esp + 0x124]
        push eax
        push ecx
        push edx
        call list_5b2458_entry_set_487560
        add esp, 0xc
    L_487cca:
        xor edi, edi
        xor ebp, ebp
    L_487cce:
        lea eax, dword ptr [esp + 0x20]
        lea ecx, dword ptr [esp + 0x1c]
        push eax
        lea edx, dword ptr [esp + 0x1c]
        push ecx
        lea eax, dword ptr [esp + 0x44]
        push edx
        lea ecx, dword ptr [esp + 0x44]
        push eax
        lea edx, dword ptr [esp + 0x44]
        push ecx
        lea eax, dword ptr [esp + 0x28]
        push edx
        lea ecx, dword ptr [esp + 0x240]
        push eax
        lea edx, dword ptr [esp + 0x2f]
        push ecx
        push edx
        lea eax, dword ptr [esp + 0x450]
        push 0x56a7c0
        push eax
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x2c
        cmp eax, 0x9
        jl L_487e31
        lea ecx, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x20], 0x0
        push ecx
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jz L_487d56
        mov dword ptr [esp + 0x18], 0x3f800000
        mov dword ptr [esp + 0x1c], 0x0
        mov dword ptr [esp + 0x20], 0x0
    L_487d56:
        mov edx, dword ptr [esp + 0x14]
        push edx
        call dword ptr [lowest_set_bit_53c5e0]
        mov eax, dword ptr [esp + eax*4 + 0xa8]
        lea ecx, dword ptr [esp + 0x22c]
        push ecx
        mov dword ptr [esp + 0x38], eax
        mov dword ptr [esp + 0x58], ebx
        mov dword ptr [esp + 0x5c], 0x1
        call dword ptr [unit_type_index_by_name_49b890]
        mov edx, dword ptr [esp + 0x20]
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x60], edx
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x64], ecx
        mov dword ptr [esp + 0x68], edx
        mov edx, dword ptr [esp + 0x30]
        lea ecx, dword ptr [eax + eax*4]
        shl ecx, 0x3
        mov dword ptr [esp + 0x34], eax
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x6c], ebx
        mov dword ptr [esp + 0x70], ebx
        mov edx, dword ptr [edx + 0xa0]
        sub ecx, eax
        add esp, 0x8
        test byte ptr [edx + ecx*4 + 0x94], 0x80
        jnz L_487de6
        mov edi, 0x1
        jmp L_487dff
    L_487de6:
        lea eax, dword ptr [esp + 0x228]
        push eax
        push 0x56a788
        call dword ptr [bt_log]
        mov eax, dword ptr [esp + 0x34]
        add esp, 0x8
    L_487dff:
        add eax, -0x8
        cmp eax, 0xbf
        ja L_487e55
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_487f3c]
        cmp ecx, 0
        je L_487e18
        cmp ecx, 1
        je L_487e55
        int 3  // Sprungtabelle 0x487f34 (2 Einträge), ecx vorher geprüft
    L_487e18:
        lea edx, dword ptr [esp + 0x228]
        xor edi, edi
        push edx
        push 0x56a754
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_487e55
    L_487e31:
        lea eax, dword ptr [esp + 0x42c]
        push eax
        push 0x56a72c
        call dword ptr [bt_message]
        add esp, 0x8
        jmp L_487e55
    L_487e48:
        push 0x56a6f8
        call dword ptr [bt_fatal]
        add esp, 0x4
    L_487e55:
        mov edx, dword ptr [esp + 0x24]
        lea ecx, dword ptr [esp + 0x42c]
        push ecx
        push edx
        call read_line_48bf30
        add esp, 0x8
        test eax, eax
        jnz L_487b36
        cmp edi, ebx
        jz L_487ee2
        mov eax, dword ptr [esp + 0x30]
        push ebx
        push eax
        push 0x123
        xor esi, esi
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        add eax, 0xc
        cmp ebp, 0x1
        mov dword ptr [esp + 0x4c], eax
        jnz L_487eaf
        lea ecx, dword ptr [esp + 0x124]
        push ecx
        call find_or_load_by_name_487470
        add esp, 0x4
        mov esi, eax
    L_487eaf:
        lea edx, dword ptr [esp + 0x2c]
        push esi
        push edx
        call dword ptr [dispatch_113_49ade0]
        mov esi, eax
        push esi
        call unit_send_pos_488000
        add esp, 0xc
        cmp ebp, 0x1
        jnz L_487ee2
        mov ecx, dword ptr [esi + 0x10]
        mov edx, dword ptr [esi + 0x14]
        lea eax, dword ptr [esp + 0x124]
        push eax
        push ecx
        push edx
        call list_5b2458_entry_set_487560
        add esp, 0xc
    L_487ee2:
        mov eax, dword ptr [esp + 0x24]
        push eax
        call dword ptr [crt_fclose]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc1c
        ret
    L_487eff:
        mov eax, esi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc1c
        ret
    }
}
RE_HOOK(0x487a90, placement_file_import_487a90, "81 ec 1c 0c 00 00 53 55");
