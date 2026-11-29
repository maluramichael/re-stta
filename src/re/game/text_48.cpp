// Nachbauten aus dem Adressbereich 0x480000 bis 0x48ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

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
void* __cdecl list_pop_first_30_48aec0(void* p) { return pop_first(p, 0x30); }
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
void* __cdecl list_pop_first_28_48b190(void* p) { return pop_first(p, 0x28); }
RE_HOOK(0x48b190, list_pop_first_28_48b190, "8b 44 24 04 56 83 c0 28");

// FUNCTION: STTA 0x48b2c0
void* __cdecl list_pop_first_18_48b2c0(void* p) { return pop_first(p, 0x18); }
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

// Zähler +8 senken; bei 0 Puffer +0x114 freigeben und Knoten löschen. Rückgabe +8 (wie im Original nach dem Löschen gelesen).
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

// Vergleichsfunktion (qsort): Eintrag, dessen Objekt +0x10 gleich obj_5b7f08_field30 ist, kommt zuerst, sonst nach +0x58.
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

// Alle von 0 verschiedenen Werte (Offset 0x1c im 0x20-Byte-Eintrag der Tabelle +0x48, Anzahl +0x68) nach out; Rückgabe: Anzahl.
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
auto* const get_main_window_533af0 = re::orig<HWND __cdecl()>(0x533af0);
auto* const get_instance_533ad0 = re::orig<HINSTANCE __cdecl()>(0x533ad0);
auto* const list_free_all = re::orig<int __cdecl(void*)>(0x53bf50);
auto* const list_push_front = re::orig<int __cdecl(void*, void*)>(0x53c0c0);
auto* const list_prev = re::orig<void* __cdecl(void*, void*)>(0x53bfb0);
auto* const list_delete_safe = re::orig<int __cdecl(void*)>(0x539000);
auto* const strncmp_54e4b0 = re::orig<int __cdecl(const char*, const char*, int)>(0x54e4b0);
auto* const strcmpi_54e130 = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
int& g_5d2220 = re::global<int>(0x5d2220);
int& g_5b208c = re::global<int>(0x5b208c);
int& g_5b2190 = re::global<int>(0x5b2190);
int& g_5b234c = re::global<int>(0x5b234c);
int& g_5b21f0 = re::global<int>(0x5b21f0);
int& g_5b21ec = re::global<int>(0x5b21ec);
void* const list_5b2450 = reinterpret_cast<void*>(0x5b2450);
void* const list_5b2458 = reinterpret_cast<void*>(0x5b2458);
}  // namespace

// Kleinster Wert +0x44 des Objekts +0xc4 über alle Knoten mit Flag 0x800000 (+0x18) der Liste bei send_11b+0xc, Start 10010.0.
// NaN ersetzt den Wert (FCOMP + TEST AH,1).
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

// Bit 3 in +0x5c des Objekts (global_5b7ed0 +0x2c, +8): x != 0 setzt es und kopiert +0x48/+0x4c als Float nach +0x120/+0x124,
// x == 0 löscht es und setzt +0x64 = 0. Rückgabe: neue Flags (EAX), sonst wie im Original.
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

// Dialog 0x93 (Dialogprozedur 0x4855c0) modal öffnen, wenn beide Zeiger gesetzt sind. 1, wenn DialogBoxParamA nicht 0 liefert.
// FUNCTION: STTA 0x485260
int __cdecl dialog_93_485260(int a, int b) {
    if (!a || !b) return 0;
    g_5b208c = a;
    g_5b2190 = b;
    HWND w = get_main_window_533af0();
    HINSTANCE h = get_instance_533ad0();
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
    HWND w = get_main_window_533af0();
    HINSTANCE h = get_instance_533ad0();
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

// Liste bei a+8 durchlaufen; für Knoten, deren Eintrag (+8) den Namen (+0x44, ohne Groß/Klein) name hat, cb(a, eintrag, 0, d)
// rufen, bei Rückgabe 0 abbrechen. Rückgabe immer 0 (EAX am Ende).
// FUNCTION: STTA 0x488170
int __cdecl list_foreach_named_488170(void* a, const char* name, ListCb4 cb, int d) {
    void* l = static_cast<uint8_t*>(a) + 8;
    for (void* n = list_first(l); n; n = list_next(l, n)) {
        void* e = at<void*>(n, 8);
        if (strcmpi_54e130(name, reinterpret_cast<const char*>(static_cast<uint8_t*>(e) + 0x44)) == 0) {
            if (cb(a, e, 0, d) == 0) break;
        }
    }
    return 0;
}
RE_HOOK(0x488170, list_foreach_named_488170, "53 8b 5c 24 08 55 56");

// Ab dem Knoten node den nächsten der Liste bei a+8, dessen Eintrag (+8) dasselbe Byte +0xe hat. Rückgabe: Knoten oder 0.
// FUNCTION: STTA 0x488560
void* __cdecl next_same_byte_488560(void* a, void* node) {
    uint8_t c = at<uint8_t>(at<void*>(node, 8), 0xe);
    void* l = static_cast<uint8_t*>(a) + 8;
    void* n = list_next(l, node);
    while (n && c != at<uint8_t>(at<void*>(n, 8), 0xe)) n = list_next(l, n);
    return n;
}
RE_HOOK(0x488560, next_same_byte_488560, "8b 44 24 08 33 d2 56 57 8b 48 08");

// Bit 0 in o+0xc löschen und rekursiv über die Knoten der Liste o (Eintrag +8, die andere Seite +0xc/+0x10) wiederholen.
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

// Baum (+0x18, +0x1c) rekursiv abbauen: Knoten ohne +0x20 freigeben, die anderen leeren (+0x18, +0x1c = 0) und in die Liste a vorn einhängen.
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

// 1, wenn die Werte +8 der Objekte bei o+0xc und o+0x10 das Paar (v >> 16, v & 0xffff) in beliebiger Reihenfolge ergeben.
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

// Knoten node in der Liste bei a+0x18 hinter den ersten Vorgänger (rückwärts) verschieben, dessen Wert +0x20 kleiner ist
// (NaN bricht ab); ohne solchen Knoten nach vorn. Rückgabe wie list_push_front.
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

// Bis zu max Gegenstellen (+0xc, bzw. +0x10, wenn +0xc die Liste l selbst ist) der Einträge der Liste l nach out schreiben. Rückgabe: Anzahl.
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

// cb(a, gegenstelle, eintrag, d) für die Einträge der Liste l (Gegenstelle: +0xc, bzw. +0x10, wenn +0xc l ist), bis cb 0 liefert.
// Rückgabe immer 0.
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

// Eintrag o: bei flag +0x38 freigeben (und auf 0), +8 = 0, aus seiner Liste lösen und in die Liste a+0x20 vorn einhängen.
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
