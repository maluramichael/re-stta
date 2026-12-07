// Nachbauten aus dem Adressbereich 0x440000 bis 0x44ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <bit>
#include <cstdint>
#include <cstring>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
auto* const input_dispatch = re::orig<int __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
}  // namespace

// Ziel +0x308: Nachricht 0x415, bei Ergebnis 0 wird +0x308 gelöscht.
// FUNCTION: STTA 0x441240
int __cdecl dispatch_415_441240(void* p) {
    int r = 0;
    if (at<int>(p, 0x308) != 0) {
        void* t = send_11a_49ad60(at<int>(p, 0x308));
        if (t) {
            r = input_dispatch(at<int>(t, 0xcc), 0x415, nullptr, nullptr);
            if (r == 0) at<int>(p, 0x308) = 0;
        }
    }
    return r;
}
RE_HOOK(0x441240, dispatch_415_441240, "56 8b 74 24 08 8b 86 08 03 00 00");

// Allen Einträgen der Liste (+0xf0, Zähler +0xf4) von p->+0x2c mit Typ 0x53 bis 0x58 und gesetztem Ziel (+0xcc)
// Nachricht 0x426 mit der Adresse p->+0x2c + 0x20 schicken.
// FUNCTION: STTA 0x441de0
void __cdecl send_426_to_entries_441de0(void* p) {
    void* owner = at<void*>(p, 0x2c);
    if (at<int>(owner, 0xf4) <= 0) return;
    int i = 0;
    do {
        void* entry = at<void**>(owner, 0xf0)[i];
        const int target = at<int>(entry, 0xcc);
        if (target != 0) {
            const int type = at<int>(entry, 0x1c);
            if (type >= 0x53 && type <= 0x58) {
                input_dispatch(target, 0x426, nullptr, static_cast<uint8_t*>(owner) + 0x20);
            }
        }
        owner = at<void*>(p, 0x2c);
        ++i;
    } while (i < at<int>(owner, 0xf4));
}
RE_HOOK(0x441de0, send_426_to_entries_441de0, "53 8b 5c 24 08 57 33 ff 8b 43 2c");

// ---- Paket w8_1 (Funktionen bis 250 Byte)
namespace {
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const list_init = re::orig<int __cdecl(void*)>(0x53bf30);
auto* const list_push_front = re::orig<int __cdecl(void*, void*)>(0x53c0c0);
auto* const heap_alloc = re::orig<void* __cdecl(int heap, int size)>(0x532310);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const vec3_dist_sq_53c960 = re::orig<double __cdecl(const float*, const float*)>(0x53c960);
int& g_main_heap = re::global<int>(0x869d3c);
void* as_ptr(int v) {
    return reinterpret_cast<void*>(static_cast<intptr_t>(v));
}
}  // namespace

// Nächster Eintrag der Antwort-Liste (+0xc der Antwort von Nachricht 0x123 auf +0x14) vom Typ 0x22 mit Ziel, dessen
// Antwort auf Nachricht 0x355 gleich 2 ist; Abstandsquadrat unter 1e17.
// FUNCTION: STTA 0x441f40
int __cdecl nearest_type22_441f40(void* p) {
    void* best = nullptr;
    float best_d;
    {
        const uint32_t bits = 0x5bb1a2bc;  // 1e17f
        std::memcpy(&best_d, &bits, sizeof best_d);
    }
    const int owner = input_dispatch(global_5b7ec4_get(), 0x123, as_ptr(at<int>(p, 0x14)), nullptr);
    void* list = static_cast<uint8_t*>(as_ptr(owner)) + 0xc;
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        if (at<int>(n, 0x1c) == 0x22 && at<int>(n, 0xcc) != 0 &&
            input_dispatch(at<int>(n, 0xcc), 0x355, nullptr, nullptr) == 2) {
            const double d = vec3_dist_sq_53c960(&at<float>(p, 0x20), &at<float>(n, 0x20));
            if (!(d >= best_d)) {
                best_d = static_cast<float>(d);
                best = n;
            }
        }
    }
    return reinterpret_cast<int>(best);
}
RE_HOOK(0x441f40, nearest_type22_441f40, "51 53 55 8b 6c 24 10 56 33 db 57");

// Nachricht 0x113 mit einem 16-Wort-Block (Typ 0x10, Kennung +0x14, Position +0x20 des Unterobjekts +0x2c, Rest 0, Wort
// 10 = 1, Wort 11 = 1.0f) bis zu zehnmal an die Antwort schicken; solange sie ein Ziel hat und +0x198 gesetzt ist,
// Nachricht 0x337.
// FUNCTION: STTA 0x441280
void __cdecl dispatch_113_loop_441280(void* p) {
    void* o = at<void*>(p, 0x2c);
    int s[16] = {};
    s[0] = 0x10;
    s[1] = at<int>(o, 0x14);
    s[2] = at<int>(o, 0x20);
    s[3] = at<int>(o, 0x24);
    s[4] = at<int>(o, 0x28);
    s[10] = 1;
    s[11] = 0x3f800000;
    for (int i = 0; i < 10; ++i) {
        const int r = input_dispatch(global_5b7ec4_get(), 0x113, s, nullptr);
        if (r == 0) return;
        const int target = at<int>(as_ptr(r), 0xcc);
        if (target == 0) return;
        if (at<int>(p, 0x198) != 0) input_dispatch(target, 0x337, as_ptr(at<int>(p, 0x198)), as_ptr(1));
    }
}
RE_HOOK(0x441280, dispatch_113_loop_441280, "83 ec 40 53 8b 5c 24 48 56 33 f6");

// Drei Listen (p, p+8, p+0x10) anlegen, je mit einem 0x20 Byte großen Knoten: (+8, +0xc, +0x14) = (0x16, 0x23, 0x15),
// (0, 0x21, -10), (0, 2, -10), +0x10, +0x18, +0x1c = 0. Ergebnis: Rückgabe des letzten list_push_front, 0 wenn die
// Allokation scheitert.
// FUNCTION: STTA 0x448bd0
int __cdecl lists_init_448bd0(void* p) {
    int r = 0;
    list_init(p);
    void* n = heap_alloc(g_main_heap, 0x20);
    if (n) {
        at<int>(n, 8) = 0x16;
        at<int>(n, 0xc) = 0x23;
        at<int>(n, 0x10) = 0;
        at<int>(n, 0x14) = 0x15;
        at<int>(n, 0x18) = 0;
        at<int>(n, 0x1c) = 0;
        r = list_push_front(p, n);
    }
    void* l2 = &at<int>(p, 8);
    list_init(l2);
    n = heap_alloc(g_main_heap, 0x20);
    if (n) {
        at<int>(n, 8) = 0;
        at<int>(n, 0xc) = 0x21;
        at<int>(n, 0x10) = 0;
        at<int>(n, 0x14) = -10;
        at<int>(n, 0x18) = 0;
        at<int>(n, 0x1c) = 0;
        r = list_push_front(l2, n);
    } else {
        r = 0;
    }
    void* l3 = &at<int>(p, 0x10);
    list_init(l3);
    n = heap_alloc(g_main_heap, 0x20);
    if (n) {
        at<int>(n, 8) = 0;
        at<int>(n, 0xc) = 2;
        at<int>(n, 0x10) = 0;
        at<int>(n, 0x14) = -10;
        at<int>(n, 0x18) = 0;
        at<int>(n, 0x1c) = 0;
        r = list_push_front(l3, n);
    } else {
        r = 0;
    }
    return r;
}
RE_HOOK(0x448bd0, lists_init_448bd0, "53 8b 5c 24 08 56 57 53");

// ---- Funktionen bis 300 Byte (Paket w9_11)
namespace {
auto* const vec3_distance_53c990 = re::orig<double __cdecl(const float*, const float*)>(0x53c990);
auto* const array_remove_43ee40 = re::orig<int __cdecl(void*, int)>(0x43ee40);
const float& g_float_one = re::global<const float>(0x55c30c);
const float& g_float_55c310 = re::global<const float>(0x55c310);
}  // namespace

// Für jeden Eintrag der Liste +0x184: Gewicht +0x18 = (1 - 0x55c310 / Abstand(Eintrag+0xc, Objekt +0x2c +0x20)) *
// Gewicht; der Eintrag mit dem größten positiven Gewicht kommt nach +0x194 (sonst 0).
// FUNCTION: STTA 0x4417d0
void __cdecl entry_weights_4417d0(void* p) {
    float best = 0.0f;
    at<int>(p, 0x194) = 0;
    void* head = &at<uint8_t>(p, 0x184);
    for (void* n = list_first(head); n; n = list_next(head, n)) {
        const double d = vec3_distance_53c990(&at<float>(n, 0xc), &at<float>(at<void*>(p, 0x2c), 0x20));
        const double x = (static_cast<double>(g_float_one) - static_cast<double>(g_float_55c310) / d) *
                         static_cast<double>(at<float>(n, 0x18));
        at<float>(n, 0x18) = static_cast<float>(x);
        if (x > static_cast<double>(best)) {
            best = static_cast<float>(x);
            at<void*>(p, 0x194) = n;
        }
    }
}
RE_HOOK(0x4417d0, entry_weights_4417d0, "51 53 56 57 8b 7c 24 14");

// Unter den Einträgen (+0x19c, Zahl +0x1ec) von b den nächsten zu b+0x2c +0x20 wählen, sofern a+0xc noch Platz hat
// (+0x98 < +0x9c); sein erstes Ziel bekommt 0x337 (mit 1), 0x23b und 0x313, sonst wird es aus der Liste genommen.
// Rückgabe: 1 bei Zuteilung, sonst 0.
// FUNCTION: STTA 0x441cc0
int __cdecl nearest_entry_assign_441cc0(void* a, void* b) {
    void* best = nullptr;
    float best_d = 0.0f;
    const uint32_t big = 0x5bb1a2bc;
    std::memcpy(&best_d, &big, 4);
    if (at<int>(b, 0x1ec) > 0) {
        void* c = at<void*>(a, 0xc);
        if (at<int>(c, 0x98) < at<int>(c, 0x9c)) {
            for (int i = 0; i < at<int>(b, 0x1ec); ++i) {
                void* x = at<void*>(b, 0x19c + i * 4);
                const double d = vec3_dist_sq_53c960(&at<float>(x, 0x28), &at<float>(at<void*>(b, 0x2c), 0x20));
                if (!(d >= static_cast<double>(best_d))) {
                    best_d = static_cast<float>(d);
                    best = x;
                }
            }
            if (best) {
                void* t = send_11a_49ad60(at<int>(best, 0x44 + at<int>(best, 0x98) * 4));
                if (t && at<int>(t, 0xcc)) {
                    input_dispatch(at<int>(t, 0xcc), 0x337, at<void*>(a, 0xc), reinterpret_cast<void*>(1));
                    input_dispatch(at<int>(t, 0xcc), 0x23b, nullptr, nullptr);
                    input_dispatch(at<int>(t, 0xcc), 0x313, as_ptr(at<int>(at<void*>(b, 0x2c), 0x10)), nullptr);
                    return 1;
                }
                array_remove_43ee40(best, at<int>(best, 0x44 + at<int>(best, 0x98) * 4));
            }
        }
    }
    return 0;
}
RE_HOOK(0x441cc0, nearest_entry_assign_441cc0, "51 53 55 56 57 8b 7c 24 1c");

// ---- Paket w10_0 (Funktionen bis 400 Byte)
namespace {
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);
auto* const nearest_assign_43f650 = re::orig<void __cdecl(void*)>(0x43f650);
auto* const list_take_first = re::orig<void* __cdecl(void*)>(0x53c100);
auto* const list_push_back = re::orig<int __cdecl(void*, void*)>(0x53c0e0);
auto* const bt_message = re::orig<void __cdecl(const char*, ...)>(0x531e60);
const float& g_const_55c32c = re::global<const float>(0x55c32c);
const float& g_float_55c2f0 = re::global<const float>(0x55c2f0);
}  // namespace

// Einträge +0x164 des Objekts +0x1c: Felder setzen (Callback 0x53f5d0, Bits 9, Wert 1.0), Gleitkommafeld auf 0,
// +0x60 auf 0, Bit 0 in +0x58 setzen. Rückgabe der neuen +0x58.
// FUNCTION: STTA 0x44fa80
int __cdecl spw_reset_164_44fa80(void* p) {
    spw_entries_set_fields_flags_5405b0(at<void*>(p, 0x1c), at<int>(p, 0x164), 0xffffffffu, 0x53f5d0, 0, 9, 0x3f800000);
    spw_field_set_float_scaled_5402d0(at<void*>(p, 0x1c), at<uint32_t>(p, 0x164), 0.0f);
    const uint32_t v = at<uint32_t>(p, 0x58) | 1;
    at<int>(p, 0x60) = 0;
    at<uint32_t>(p, 0x58) = v;
    return static_cast<int>(v);
}
RE_HOOK(0x44fa80, spw_reset_164_44fa80, "56 8b 74 24 08 68 00 00 80 3f 6a 09");

// Das Ziel +0x2c/+0x14 per 0x123 bei 0x5b7ec4 erfragen und für jeden Eintrag der Liste (+0xc) vom Typ 0x22 mit Ziel
// (+0xcc) das Ergebnis der Nachricht 0x35a an nearest_assign_43f650 geben. Rückgabe immer 0 (EAX am Ende der Schleife).
// FUNCTION: STTA 0x4413d0
int __cdecl nearest_assign_type22_entries_4413d0(void* p) {
    const int listener = at<int>(at<void*>(p, 0x2c), 0x14);
    const int target = global_5b7ec4_get();
    void* owner = as_ptr(input_dispatch(target, 0x123, as_ptr(listener), nullptr));
    void* list = &at<uint8_t>(owner, 0xc);
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        if (at<int>(n, 0x1c) == 0x22 && at<int>(n, 0xcc) != 0) {
            const int t = input_dispatch(at<int>(n, 0xcc), 0x35a, nullptr, nullptr);
            if (t) nearest_assign_43f650(as_ptr(t));
        }
    }
    return 0;
}
RE_HOOK(0x4413d0, nearest_assign_type22_entries_4413d0, "8b 44 24 04 56 57 6a 00 8b 48 2c");

// Zustand +0x198 in {6, 7, 8} (und +0x60 != 4): bei 6 und 7 Felder zurücksetzen (Gleitkommafeld 0, Felder mit 0.5),
// dann +0x198 = 8 und Bit 0 in +0x58; Rückgabe 1, sonst 0.
// FUNCTION: STTA 0x4435b0
int __cdecl state_198_to_8_4435b0(void* p) {
    if (at<int>(p, 0x60) == 4) return 0;
    const int v = at<int>(p, 0x198);
    if (v != 6 && v != 7 && v != 8) return 0;
    if (v != 8) {
        spw_field_set_float_scaled_5402d0(at<void*>(p, 0x1c), at<uint32_t>(p, 0x178), 0.0f);
        spw_entries_set_fields_flags_5405b0(at<void*>(p, 0x1c), at<int>(p, 0x178), 0xffffffffu, 0x53f5d0, 0, 1,
                                            0x3f000000);
    }
    at<int>(p, 0x198) = 8;
    at<uint32_t>(p, 0x58) |= 1;
    return 1;
}
RE_HOOK(0x4435b0, state_198_to_8_4435b0, "56 8b 74 24 08 83 7e 60 04 74 68");

// Hat p ein Ziel +0x198 mit +0x98 < 10 und gibt es per nearest_type22_441f40 einen nächsten Eintrag, dessen Position
// (+0x20) in einer 0x113-Nachricht (Struktur mit Kennung 0x10, Besitzer +0x2c/+0x14) angefragt wird: das Ergebnis
// erhält die Nachricht 0x337 mit dem Ziel +0x198. Rückgabe wie EAX im Original (0, +0x198 bei +0x98 >= 10, sonst
// Ergebnis der letzten Nachricht).
// FUNCTION: STTA 0x441e60
int __cdecl dispatch_113_337_441e60(void* p) {
    void* t = at<void*>(p, 0x198);
    if (!t) return 0;
    if (at<int>(t, 0x98) >= 10) return static_cast<int>(reinterpret_cast<intptr_t>(t));
    const int near_entry = nearest_type22_441f40(at<void*>(p, 0x2c));
    if (!near_entry) return 0;
    int s[16] = {};
    s[0] = 0x10;
    s[1] = at<int>(at<void*>(p, 0x2c), 0x14);
    std::memcpy(&s[2], &at<uint8_t>(as_ptr(near_entry), 0x20), 12);
    s[10] = 1;
    s[11] = 0x3f800000;
    const int r = input_dispatch(global_5b7ec4_get(), 0x113, s, nullptr);
    if (!r) return 0;
    return input_dispatch(at<int>(as_ptr(r), 0xcc), 0x337, at<void*>(p, 0x198), as_ptr(1));
}
RE_HOOK(0x441e60, dispatch_113_337_441e60, "83 ec 40 56 8b 74 24 48 57 33 ff");

// Laufender Mittelwert der Positionen (+0x20 von b) in den Clustern der Liste a1+0x184: sucht den nächsten Cluster
// (Abstand zum Quadrat unter 400) oder legt einen neuen an (Knoten aus a1+0x18c oder 0x1c Byte vom Heap) und mittelt
// Position (+0xc), zählt +8 hoch und summiert in +0x18 das Gewicht 2 * (b+0x9c * 0x55c2f0 + 1.0) mal Wert der Nachricht
// 0x250. Abbruch, wenn dieser Wert unter 0x55c32c liegt.
// FUNCTION: STTA 0x441660
void __cdecl position_cluster_add_441660(void* a1, void* b) {
    float nearest = 400.0f;
    float* r = reinterpret_cast<float*>(input_dispatch(at<int>(b, 0xcc), 0x250, nullptr, nullptr));
    if (r && !(*r >= g_const_55c32c)) return;
    void* list = &at<uint8_t>(a1, 0x184);
    void* best = nullptr;
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        const double d = vec3_dist_sq_53c960(reinterpret_cast<const float*>(&at<uint8_t>(n, 0xc)),
                                             reinterpret_cast<const float*>(&at<uint8_t>(b, 0x20)));
        if (!(d >= static_cast<double>(nearest))) {
            nearest = static_cast<float>(d);
            best = n;
        }
    }
    if (!best) {
        best = list_take_first(&at<uint8_t>(a1, 0x18c));
        if (!best) {
            best = heap_alloc(g_main_heap, 0x1c);
            if (!best) {
                bt_message(reinterpret_cast<const char*>(0x564a78));
                return;
            }
        }
        at<int>(best, 8) = 0;
        at<int>(best, 0x18) = 0;
        list_push_back(list, best);
    }
    const int count = at<int>(best, 8);
    const double c = static_cast<double>(count);
    const double c1 = static_cast<double>(count + 1);
    for (int k = 0; k < 3; ++k) {
        float& m = at<float>(best, 0xc + 4 * k);
        m = static_cast<float>((c * static_cast<double>(m) + static_cast<double>(at<float>(b, 0x20 + 4 * k))) / c1);
    }
    const float w =
        static_cast<float>(2.0 * (static_cast<double>(at<float>(b, 0x9c)) * static_cast<double>(g_float_55c2f0) +
                                  static_cast<double>(g_float_one)));
    const float* r2 = reinterpret_cast<const float*>(input_dispatch(at<int>(b, 0xcc), 0x250, nullptr, nullptr));
    const double add = static_cast<double>(w) * static_cast<double>(*r2);
    const int n1 = at<int>(best, 8) + 1;
    at<int>(best, 8) = n1;
    at<float>(best, 0x18) = static_cast<float>(add + static_cast<double>(at<float>(best, 0x18)));
}
RE_HOOK(0x441660, position_cluster_add_441660, "51 53 8b 5c 24 10 55 56");

// ---- Paket w11_8
namespace {
auto* const spw_set_slot_speed = re::orig<int __cdecl(void*, uint32_t, float)>(0x540300);
const float& g_volume_min = re::global<const float>(0x55c324);
const float& g_float_55c598 = re::global<const float>(0x55c598);

// Neuer Listeneintrag (0x20 Byte, Wörter 8 bis 0x14 gesetzt, 0x18 und 0x1c auf 0) vorn in die Liste. Rückgabe: Ergebnis
// von list_push_front, bei Speichermangel 0.
int list_entry_push_front(void* list, int w8, int wc, int w10, int w14) {
    void* n = heap_alloc(g_main_heap, 0x20);
    if (!n) return 0;
    at<int>(n, 8) = w8;
    at<int>(n, 0xc) = wc;
    at<int>(n, 0x10) = w10;
    at<int>(n, 0x14) = w14;
    at<int>(n, 0x18) = 0;
    at<int>(n, 0x1c) = 0;
    return list_push_front(list, n);
}
}  // namespace

// Das nächste Typ-22-Objekt (nearest_type22_441f40) merken: seine Kennung +0x10 per Nachricht 0x23b und 0x32c an die
// Ziele der Liste +0x198 (Anzahl +0x98, Zeiger ab +0x48) schicken, ebenso für jeden Eintrag der Liste +0x1f4 (nach
// 0x313), dann an alle Ziele der Antwort auf 0x123 mit Bit 17 und ohne Bit 14, 3 und 7 in +0x18 die Nachricht 0x33f (1,
// 0x14). Rückgabe 0.
// FUNCTION: STTA 0x441fe0
int __cdecl send_23b_32c_to_targets_441fe0(void* p) {
    const int best = nearest_type22_441f40(at<void*>(p, 0x2c));
    if (best != 0) {
        void* arr = at<void*>(p, 0x198);
        if (arr && at<int>(arr, 0x98) > 0) {
            for (int i = 0; i < at<int>(arr, 0x98); ++i) {
                void* t = send_11a_49ad60(at<int>(arr, 0x48 + 4 * i));
                if (t && at<int>(t, 0xcc)) {
                    input_dispatch(at<int>(t, 0xcc), 0x23b, as_ptr(at<int>(as_ptr(best), 0x10)), nullptr);
                    input_dispatch(at<int>(t, 0xcc), 0x32c, nullptr, nullptr);
                }
                arr = at<void*>(p, 0x198);
            }
        }
    }
    void* list = &at<uint8_t>(p, 0x1f4);
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        void* o = at<void*>(n, 0xc);
        if (!o || at<int>(o, 0x98) <= 0) continue;
        for (int i = 0; i < at<int>(o, 0x98); ++i) {
            void* t = send_11a_49ad60(at<int>(o, 0x48 + 4 * i));
            if (t && at<int>(t, 0xcc)) {
                input_dispatch(at<int>(t, 0xcc), 0x313, nullptr, nullptr);
                if (best != 0) {
                    input_dispatch(at<int>(t, 0xcc), 0x23b, as_ptr(at<int>(as_ptr(best), 0x10)), nullptr);
                    input_dispatch(at<int>(t, 0xcc), 0x32c, nullptr, nullptr);
                }
            }
            o = at<void*>(n, 0xc);
        }
    }
    const int r = input_dispatch(global_5b7ec4_get(), 0x123, as_ptr(at<int>(at<void*>(p, 0x2c), 0x14)), nullptr);
    if (r != 0) {
        void* l2 = &at<uint8_t>(as_ptr(r), 0xc);
        for (void* n = list_first(l2); n; n = list_next(l2, n)) {
            const uint32_t fl = at<uint32_t>(n, 0x18);
            if (at<int>(n, 0xcc) != 0 && (fl & 0x20000) && !(fl & 0x4000) && !(fl & 0x88)) {
                input_dispatch(at<int>(n, 0xcc), 0x33f, as_ptr(1), as_ptr(0x14));
            }
        }
    }
    return 0;
}
RE_HOOK(0x441fe0, send_23b_32c_to_targets_441fe0, "51 53 55 56 57 8b 7c 24 18 8b 47 2c");

// Drei Listen (p, p+8, p+0x10) mit Standardeinträgen (Wörter 8, 0xc, 0x10, 0x14) füllen. Rückgabe: Ergebnis des letzten
// list_push_front, 0 bei Speichermangel.
// FUNCTION: STTA 0x44d890
int __cdecl list_defaults_init_44d890(void* p) {
    list_init(p);
    list_entry_push_front(p, 0x1f, 0x1d, 0, 0);
    list_entry_push_front(p, 0x1c, 0, 0, 0xb);
    list_entry_push_front(p, 0x1d, 1, 0, 0xb);
    list_entry_push_front(p, 0x1e, 0x25, 0, 0xa);
    list_entry_push_front(p, 0x16, 0x23, 0, 0x15);
    void* l2 = &at<uint8_t>(p, 8);
    list_init(l2);
    list_entry_push_front(l2, 0, 2, 0, -10);
    list_entry_push_front(l2, 0x18, 0x29, 0, -5);
    list_entry_push_front(l2, 6, 0xa, 0x3f800000, 7);
    void* l3 = &at<uint8_t>(p, 0x10);
    list_init(l3);
    return list_entry_push_front(l3, 6, 0xa, 0x3f800000, 7);
}
RE_HOOK(0x44d890, list_defaults_init_44d890, "53 8b 5c 24 08 56 57 53");

// Wie list_defaults_init_44d890, andere Einträge in den Listen p+8 und p+0x10. Rückgabe: Ergebnis des letzten
// list_push_front, 0 bei Speichermangel.
// FUNCTION: STTA 0x446930
int __cdecl list_defaults_init_446930(void* p) {
    list_init(p);
    list_entry_push_front(p, 0x1c, 0, 0, 0xb);
    list_entry_push_front(p, 0x1d, 1, 0, 0xb);
    list_entry_push_front(p, 0x1e, 0x25, 0, 0xa);
    list_entry_push_front(p, 0x16, 0x23, 0, 0x15);
    void* l2 = &at<uint8_t>(p, 8);
    list_init(l2);
    list_entry_push_front(l2, 0, 0x2a, 0, -10);
    list_entry_push_front(l2, 0x18, 0x29, 0, -8);
    list_entry_push_front(l2, 6, 0x28, 0x40200000, 6);
    void* l3 = &at<uint8_t>(p, 0x10);
    list_init(l3);
    list_entry_push_front(l3, 0, 0x27, 0, -10);
    return list_entry_push_front(l3, 6, 0xb, 0x3f000000, 8);
}
RE_HOOK(0x446930, list_defaults_init_446930, "53 8b 5c 24 08 56 57 53");

// Animations-Slot (Index in *slot, Tabelle +0x158) nach Tempo wählen: Tempo über 0x55c324: Slot 10 (Bit 4 in +0x5c), 13
// (Bit 0 in +0x154) oder 0, sonst 2 (ohne beide Bits) oder 9. Bei Wechsel (+0x198 anders) Felder des Objekts +0x1c
// setzen, danach Tempo mal 0x55c598 (nur bei Tempo über 0x55c324) auf den Slot.
// FUNCTION: STTA 0x443630
void __cdecl spw_slot_select_speed_443630(void* p, float speed, int* slot) {
    void* h = at<void*>(p, 0x1c);
    if (speed > g_volume_min) {
        if (at<uint8_t>(p, 0x5c) & 0x10) {
            *slot = 10;
            if (at<int>(p, 0x198) != 10) {
                spw_field_set_float_scaled_5402d0(h, at<uint32_t>(p, 0x180), 0.0f);
                spw_entries_set_fields_flags_5405b0(h, at<int>(p, 0x158 + *slot * 4), 0xffffffffu, 0x53f5d0, 0, 1,
                                                    0x3f800000);
                at<uint32_t>(p, 0x154) |= 1;
            }
        } else if (at<uint8_t>(p, 0x154) & 1) {
            *slot = 0xd;
            if (at<int>(p, 0x198) != 0xd) {
                spw_field_set_float_scaled_5402d0(h, at<uint32_t>(p, 0x18c), 0.0f);
                spw_entries_set_fields_flags_5405b0(h, at<int>(p, 0x158 + *slot * 4), 0xffffffffu, 0x53f5d0, 0, 1,
                                                    0x3f800000);
            }
        } else {
            *slot = 0;
            if (at<int>(p, 0x198) != 0) {
                spw_field_set_float_scaled_5402d0(h, at<uint32_t>(p, 0x158), 0.0f);
                spw_entries_set_fields_flags_5405b0(h, at<int>(p, 0x158 + *slot * 4), 0xffffffffu, 0x53f5d0, 0, 1,
                                                    0x3f800000);
            }
        }
        spw_set_slot_speed(h, at<uint32_t>(p, 0x158 + *slot * 4), speed * g_float_55c598);
        return;
    }
    if (!(at<uint8_t>(p, 0x5c) & 0x10) && !(at<uint8_t>(p, 0x154) & 1)) {
        *slot = 2;
        if (at<int>(p, 0x198) != 2) {
            spw_entries_set_fields_flags_5405b0(h, at<int>(p, 0x160), 0xffffffffu, 0x53f5d0, 0, 1, 0x3f800000);
            spw_field_set_float_scaled_5402d0(h, at<uint32_t>(p, 0x158 + *slot * 4), 0.0f);
        }
    } else {
        *slot = 9;
        if (at<int>(p, 0x198) != 9) {
            spw_entries_set_fields_flags_5405b0(h, at<int>(p, 0x17c), 0xffffffffu, 0x53f5d0, 0, 1, 0x3f800000);
            spw_field_set_float_scaled_5402d0(h, at<uint32_t>(p, 0x158 + *slot * 4), 0.0f);
            at<uint32_t>(p, 0x154) |= 1;
        }
    }
}
RE_HOOK(0x443630, spw_slot_select_speed_443630, "d9 44 24 08 d8 1d 24 c3 55 00 56");

// ---- Paket w13_0 (Funktionen bis 800 Byte)
namespace {
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const list_remove = re::orig<int __cdecl(void*)>(0x53c030);
}  // namespace

// Wählt per Zufall einen der Einträge (+0x19c, Zahl +0x1ec) und schickt ihn (Nachricht 0x33b) an das erste Ziel vom Typ
// 0x10 in der Liste von +0x198, das innerhalb des Radius +0x34 von +0x28 liegt. Rückgabe wie EAX: Ergebnis der
// Nachricht, bei fehlender Auswahl der Quotient des Zufalls, bei leerer Liste der Listenzeiger, sonst 0.
// FUNCTION: STTA 0x441450
int __cdecl random_entry_dispatch_441450(void* p) {
    void* list = at<void*>(p, 0x198);
    if (!list) return 0;
    const int count_entries = at<int>(p, 0x1ec);
    if (!count_entries) return 0;
    const int r = crt_rand_54e0bf();
    const int sel = at<int>(p, 0x19c + (r % count_entries) * 4);
    if (!sel) return r / count_entries;
    int i = 0;
    int off = 0x48;
    if (at<int>(list, 0x98) <= 0) return reinterpret_cast<int>(list);
    for (;;) {
        uint8_t* t = static_cast<uint8_t*>(send_11a_49ad60(at<int>(at<void*>(p, 0x198), off)));
        if (t && at<int>(t, 0xcc) != 0 && at<int>(t, 0x1c) == 0x10) {
            void* l = at<void*>(p, 0x198);
            const float radius = at<float>(l, 0x34);
            const double d = vec3_dist_sq_53c960(&at<float>(t, 0x20), &at<float>(l, 0x28));
            const double rr = static_cast<double>(radius) * static_cast<double>(radius);
            if (rr > d) return input_dispatch(at<int>(t, 0xcc), 0x33b, as_ptr(sel), nullptr);
        }
        list = at<void*>(p, 0x198);
        ++i;
        off += 4;
        if (!(i < at<int>(list, 0x98))) return reinterpret_cast<int>(list);
    }
}
RE_HOOK(0x441450, random_entry_dispatch_441450, "51 53 55 56 57 8b 7c 24 18 8b 87 98 01 00 00");

// Setzt die Listenknoten von p+0x184 (Werte +8, +0x18 auf 0) nach p+0x18c um, fragt über die Nachricht 0x123 den
// Besitzer ab und ruft für jedes passende Kind (Typ-Bit 0x400000 und 0x10000 gesetzt, 0x10040c8 frei, Nachricht 0x21c
// verneint) position_cluster_add_441660; danach entry_weights_4417d0. Ohne Besitzer passiert nichts.
// FUNCTION: STTA 0x441540
void __cdecl cluster_collect_441540(void* p) {
    void* owner_list = send_122_49ab00();
    void* o = as_ptr(input_dispatch(global_5b7ec4_get(), 0x123, as_ptr(at<int>(at<void*>(p, 0x2c), 0x14)), nullptr));
    if (!o) return;
    void* in_list = &at<uint8_t>(p, 0x184);
    void* out_list = &at<uint8_t>(p, 0x18c);
    for (void* n = list_first(in_list); n; n = list_first(in_list)) {
        at<int>(n, 8) = 0;
        at<int>(n, 0x18) = 0;
        list_remove(n);
        list_push_front(out_list, n);
    }
    void* head = &at<uint8_t>(owner_list, 0xc);
    for (void* g = list_first(head); g; g = list_next(head, g)) {
        if ((at<uint32_t>(o, 0x18) & at<uint32_t>(g, 8)) == 0) continue;
        void* sub = &at<uint8_t>(g, 0xc);
        for (void* c = list_first(sub); c; c = list_next(sub, c)) {
            const uint32_t f = at<uint32_t>(c, 0x18);
            if ((f & 0x400000) && !(f & 0x10040c8) && (f & 0x10000) &&
                input_dispatch(at<int>(c, 0xcc), 0x21c, nullptr, nullptr) == 0)
                position_cluster_add_441660(p, c);
        }
    }
    entry_weights_4417d0(p);
}
RE_HOOK(0x441540, cluster_collect_441540, "51 53 55 e8 b8 95 05 00 8b 5c 24 10");

// ---- Welle 14: Einträge der Listen +0x184/+0x1f4 und Aufrufe von 0x541970/0x541a60 (0x4410d0 bis 0x44f570)
namespace {
auto* const fn_43eb90 = re::orig<int __cdecl(int, int, const void*, uint32_t, int, int, int, int, int, int)>(0x43eb90);
auto* const list_delete = re::orig<int __cdecl(void*)>(0x53c010);
auto* const move_position_43f940 = re::orig<void __cdecl(void*, const int*)>(0x43f940);
auto* const tree_release_43ed30 = re::orig<int __cdecl(void*)>(0x43ed30);
auto* const tree_time_update_43f270 = re::orig<int __cdecl(void*)>(0x43f270);
auto* const flag0_clear_430d50 = re::orig<void* __cdecl(void*)>(0x430d50);
auto* const entity_init_430d60 = re::orig<int __cdecl(void*, const void*, const void*)>(0x430d60);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const spw_visit_named_children_541970 =
    re::orig<int __cdecl(int, const void*, void*, void*, uint32_t, void*)>(0x541970);
auto* const spw_find_named_child_then_541430_541a60 = re::orig<int __cdecl(int, const void*, void*, void*)>(0x541a60);
auto* const event_insert_type_field_5421a0 = re::orig<int __cdecl(int, int, int, uint32_t, void*)>(0x5421a0);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
const double& g_double_55c590 = re::global<const double>(0x55c590);
const char* const s_BRAIN_BUG_Failed_to_create_swa_564ae8 = &re::global<const char>(0x564ae8);
const char* const s_BRAIN_BUG_Failed_to_allocate_m_564ab0 = &re::global<const char>(0x564ab0);

const void* const g_table_561128 = reinterpret_cast<const void*>(0x561128);
const void* const g_table_5610d0 = reinterpret_cast<const void*>(0x5610d0);

uint8_t* byte_ptr(void* p, int offset) {
    return static_cast<uint8_t*>(p) + offset;
}
void copy_3_words(void* dst, const void* src) {
    at<int>(dst, 0) = static_cast<const int*>(src)[0];
    at<int>(dst, 4) = static_cast<const int*>(src)[1];
    at<int>(dst, 8) = static_cast<const int*>(src)[2];
}
}  // namespace

void __cdecl fn_441960(void* e, void* owner);  // nachgebaut unten (Paket w15_2)

// Feld +0x198 aus fn_43eb90 (Position p->+0x2c + 0x20) anlegen.
// FUNCTION: STTA 0x441340
int __cdecl field_198_create_441340(void* p) {
    uint8_t* o = at<uint8_t*>(p, 0x2c);
    const int r = fn_43eb90(0, at<int>(o, 0x10), o + 0x20, 0x41a00000, at<int>(o, 0x14), 8, 10, 0, 0, 0);
    at<int>(p, 0x198) = r;
    return r;
}
RE_HOOK(0x441340, field_198_create_441340, "56 8b 74 24 08 6a 00 6a 00");

// +0x198 nachführen: Position übernehmen, Zeit nachziehen, bei Bit 0 von +0x20 das Bit 0x40 in +0x204 setzen.
// FUNCTION: STTA 0x441380
void __cdecl field_198_update_441380(void* p) {
    if (at<int>(p, 0x198) == 0) return;
    move_position_43f940(at<void*>(p, 0x198), reinterpret_cast<const int*>(at<uint8_t*>(p, 0x2c) + 0x20));
    tree_time_update_43f270(at<void*>(p, 0x198));
    if (at<uint8_t>(at<void*>(p, 0x198), 0x20) & 1) at<uint32_t>(p, 0x204) |= 0x40;
}
RE_HOOK(0x441380, field_198_update_441380, "56 8b 74 24 08 8b 86 98 01 00 00");

// Listeneintrag (0x10 Byte) mit fn_43eb90-Ergebnis anlegen und hinten in die Liste +0x1f4 hängen.
// FUNCTION: STTA 0x4418a0
void* __cdecl entry_create_4418a0(void* p) {
    uint8_t* o = at<uint8_t*>(p, 0x2c);
    const int tree = fn_43eb90(0, at<int>(o, 0x10), o + 0x20, 0x41a00000, at<int>(o, 0x14), 8, 6, 1, 0, 0);
    if (tree == 0) {
        uint8_t* q = at<uint8_t*>(p, 0x2c);
        bt_message(s_BRAIN_BUG_Failed_to_create_swa_564ae8, static_cast<double>(at<float>(q, 0x20)),
                   static_cast<double>(at<float>(q, 0x24)), static_cast<double>(at<float>(q, 0x28)));
        return nullptr;
    }
    void* n = heap_alloc(g_main_heap, 0x10);
    if (!n) {
        bt_message(s_BRAIN_BUG_Failed_to_allocate_m_564ab0);
        return nullptr;
    }
    at<int>(n, 8) = 0;
    at<int>(n, 0xc) = tree;
    list_push_back(&at<int>(p, 0x1f4), n);
    fn_441960(n, p);
    return n;
}
RE_HOOK(0x4418a0, entry_create_4418a0, "53 56 57 8b 7c 24 10 6a 00 6a 00");

// Bit 0x40 in +0x204 und +0x194 gesetzt, Liste +0x1f4 leer: Eintrag anlegen.
// FUNCTION: STTA 0x441860
void __cdecl entry_create_if_list_empty_441860(void* p) {
    if ((at<uint8_t>(p, 0x204) & 0x40) == 0 || at<int>(p, 0x194) == 0) return;
    if (list_first(&at<int>(p, 0x1f4)) == nullptr) entry_create_4418a0(p);
}
RE_HOOK(0x441860, entry_create_if_list_empty_441860, "56 8b 74 24 08 f6 86 04 02 00 00 40");

// Zustand 0: Eintrag vorbereiten, bei genug Plätzen zuweisen, sonst prüfen, ob alle Ziele (+0x48...) im Radius +0x34
// liegen (dann Zustand 1). Zustand 1: Position nachziehen, bei Zähler < 1 freigeben und aus der Liste löschen.
// FUNCTION: STTA 0x441bd0
void __cdecl entry_update_441bd0(void* e, void* owner) {
    const int state = at<int>(e, 8);
    if (state == 0) {
        fn_441960(e, owner);
        uint8_t* t = at<uint8_t*>(e, 0xc);
        const int count = at<int>(t, 0x98);
        if (count < at<int>(t, 0x9c)) {
            nearest_entry_assign_441cc0(e, owner);
            return;
        }
        if (count > 0) {
            int i = 0;
            int off = 0x48;
            uint8_t* o = t;
            do {
                void* target = send_11a_49ad60(at<int>(o, off));
                if (target) {
                    uint8_t* cur = at<uint8_t*>(e, 0xc);
                    const float radius = at<float>(cur, 0x34);
                    const double d = vec3_dist_sq_53c960(reinterpret_cast<const float*>(byte_ptr(target, 0x20)),
                                                         reinterpret_cast<const float*>(cur + 0x28));
                    const double rr = static_cast<double>(radius) * static_cast<double>(radius);
                    if (!(rr >= d)) return;  // FCOMPP, C0 (auch ungeordnet): Ziel liegt außerhalb
                }
                o = at<uint8_t*>(e, 0xc);
                ++i;
                off += 4;
            } while (i < at<int>(o, 0x98));
        }
        at<int>(e, 8) = 1;
    } else if (state == 1) {
        if (at<int>(owner, 0x194) != 0)
            move_position_43f940(at<void*>(e, 0xc), reinterpret_cast<const int*>(at<uint8_t*>(owner, 0x194) + 0xc));
        void* t = at<void*>(e, 0xc);
        if (at<int>(t, 0x98) >= 1) return;
        tree_release_43ed30(t);
        list_delete(e);
    }
}
RE_HOOK(0x441bd0, entry_update_441bd0, "53 56 8b 74 24 0c 57 8b 46 08");

// Alle Einträge der Liste +0x1f4 durchgehen (Rückgabe 0: Ende der Liste).
// FUNCTION: STTA 0x441b90
int __cdecl entries_update_441b90(void* p) {
    void* list = &at<int>(p, 0x1f4);
    for (void* n = list_first(list); n; n = list_next(list, n)) entry_update_441bd0(n, p);
    return 0;
}
RE_HOOK(0x441b90, entries_update_441b90, "53 8b 5c 24 08 56 57");

// Grundwerte setzen (Zufallszahl 0 bis 5 in +0x54, Zähler +0x1fc/+0x200 aus +0x2c->+0x8c), Felder löschen, die
// ersten beiden Einträge der Liste +0x2c->+0xd0 merken, Listen +0x184/+0x18c/+0x1f4 leeren.
// FUNCTION: STTA 0x4410d0
int __cdecl object_init_4410d0(void* p) {
    const int r = crt_rand_54e0bf() % 6;
    uint8_t* o = at<uint8_t*>(p, 0x2c);
    at<int>(p, 0x54) = r;
    const int v = static_cast<int>(at<float>(o, 0x8c)) + r * 5;
    at<int>(p, 0x1fc) = v;
    at<int>(p, 0x200) = v;
    at<int>(p, 0x204) = 0;
    at<int>(p, 0x230) = 0;
    for (int i = 0; i < 0x19; ++i) {
        at<int>(p, 0x234 + 4 * i) = 0;
        at<int>(p, 0x298 + 4 * i) = 0;
    }
    at<int>(p, 0x2fc) = 0;
    void* n = list_first(o + 0xd0);
    if (n) at<int>(p, 0x300) = at<int>(n, 0x8c);
    n = list_next(at<uint8_t*>(p, 0x2c) + 0xd0, n);
    if (n) at<int>(p, 0x304) = at<int>(n, 0x8c);
    at<int>(p, 0x308) = 0;
    at<int>(p, 0x1ec) = 0;
    field_198_create_441340(p);
    if (at<uint8_t>(send_122_49ab00(), 0x80) & 1) dispatch_113_loop_441280(p);
    list_init(&at<int>(p, 0x184));
    list_init(&at<int>(p, 0x18c));
    at<int>(p, 0x194) = 0;
    const int last = list_init(&at<int>(p, 0x1f4));
    at<int>(p, 0x30c) = 0;
    at<int>(at<void*>(p, 0x2c), 0x88) = 0x41f00000;
    return last;
}
RE_HOOK(0x4410d0, object_init_4410d0, "56 57 e8 e8 cf 10 00");

// Elfmal 0x5421a0 über die Felder +0x154 + 4*i; Kontext (p, i) für den Rückruf 0x440040. Rückgabe: letztes Ergebnis.
// FUNCTION: STTA 0x4411f0
int __cdecl events_insert_11_4411f0(void* p) {
    int ctx[2] = {reinterpret_cast<int>(p), 0};
    int r = 0;
    for (int i = 0; i < 0xb; ++i) {
        ctx[1] = i;
        r = event_insert_type_field_5421a0(at<int>(p, 0x1c), 0, at<int>(p, 0x154 + 4 * i), 0x440040, ctx);
    }
    return r;
}
RE_HOOK(0x4411f0, events_insert_11_4411f0, "83 ec 08 53 8b 5c 24 10 56 57");

namespace {
// 0x541970 mit Tabelle 0x561128 und Rückruf 0x449a20; Ergebnis steht im ersten Wort der Ergebnisstruktur.
int query_cb_449a20(void* p) {
    int loc[2] = {0, 0};  // [0]: Ergebnis (Argument 6), [1]: 4-Byte-Puffer (Argument 3)
    void* arg = p;
    spw_visit_named_children_541970(at<int>(p, 0x1c), g_table_561128, &loc[1], &arg, 0x449a20, &loc[0]);
    return loc[0];
}
// Wie oben mit Rückruf 0x43b970 und zwei Argumenten (p, q); Ergebnis im dritten Wort der Struktur {0, q, 0}.
int query_cb_43b970(void* p, int q) {
    int ctx[3] = {0, q, 0};
    int args[2] = {reinterpret_cast<int>(p), q};
    spw_visit_named_children_541970(at<int>(p, 0x1c), g_table_561128, &args[0], &args[1], 0x43b970, ctx);
    return ctx[2];
}
}  // namespace

// FUNCTION: STTA 0x4499e0
int __cdecl query_pow_cb_449a20_4499e0(void* p) {
    return query_cb_449a20(p);
}
RE_HOOK(0x4499e0, query_pow_cb_449a20_4499e0, "83 ec 08 8d 44 24 00 8d 4c 24 0c");

// FUNCTION: STTA 0x44f230
int __cdecl query_pow_cb_449a20_44f230(void* p) {
    return query_cb_449a20(p);
}
RE_HOOK(0x44f230, query_pow_cb_449a20_44f230, "83 ec 08 8d 44 24 00 8d 4c 24 0c");

// FUNCTION: STTA 0x449d20
int __cdecl query_pow_cb_43b970_449d20(void* p, int q) {
    return query_cb_43b970(p, q);
}
RE_HOOK(0x449d20, query_pow_cb_43b970_449d20, "83 ec 0c 33 c0 8d 4c 24 00");

// FUNCTION: STTA 0x44f570
int __cdecl query_pow_cb_43b970_44f570(void* p, int q) {
    return query_cb_43b970(p, q);
}
RE_HOOK(0x44f570, query_pow_cb_43b970_44f570, "83 ec 0c 33 c0 8d 4c 24 00");

// 0x541a60 füllt einen 0x3c Byte großen Puffer; dessen Vektor (+0x30) wird als Position in eine Struktur
// {x, y, z, 0, 0, 0, 1.0} kopiert und mit Tabelleneintrag 0x1f in die Liste 0xd0 eingetragen.
// FUNCTION: STTA 0x449d70
void* __cdecl list_d0_add_from_541a60_449d70(void* p) {
    uint8_t buf[0x40] = {};
    int arg = reinterpret_cast<int>(p);
    if (spw_find_named_child_then_541430_541a60(at<int>(p, 0x1c), g_table_5610d0, buf, &arg) == 0) return nullptr;
    int frame[8] = {};  // [0]: Zusatzwort (Argument 7), ab [1] die Struktur
    frame[1] = at<int>(buf, 0x30);
    frame[2] = at<int>(buf, 0x34);
    frame[3] = at<int>(buf, 0x38);
    frame[7] = 0x3f800000;
    const int t = table_5bb148_int(0x1f);
    const int g = global_5b7f14_get();
    return list_d0_add_entry_538f00(g, t, &frame[1], 0x41c80000, 0x41c80000, 0x3ecccccd, &frame[0], 0x180a88);
}
RE_HOOK(0x449d70, list_d0_add_from_541a60_449d70, "8b 54 24 04 83 ec 60 8d 44 24 64");

// Wert +0x190 (float): a2 gleich der Konstante 0x55c590 (auch ungeordnet): um frame_seconds_avg * a3 senken, unter
// g_volume_min auf 0 setzen. Sonst: bei genau 100.0 Ton 0x273, dann bis a5 um frame_seconds_avg * a4 anheben.
// FUNCTION: STTA 0x443500
void __cdecl value_step_190_443500(void* p, float a2, float a3, float a4, float a5) {
    const double x = a2;
    if (!(x < g_double_55c590) && !(x > g_double_55c590)) {
        const double nv = static_cast<double>(at<float>(p, 0x190)) -
                          static_cast<double>(frame_seconds_avg()) * static_cast<double>(a3);
        at<float>(p, 0x190) = static_cast<float>(nv);
        if (!(nv >= static_cast<double>(g_volume_min))) at<int>(p, 0x190) = 0;
        return;
    }
    if (at<uint32_t>(p, 0x190) == 0x42c80000) sound_play_slot_plain_4f4870(0x273, at<uint8_t*>(p, 0x2c) + 0x20);
    if (!(at<float>(p, 0x190) >= a5)) {
        const double nv = static_cast<double>(frame_seconds_avg()) * static_cast<double>(a4) +
                          static_cast<double>(at<float>(p, 0x190));
        at<float>(p, 0x190) = static_cast<float>(nv);
        if (nv > static_cast<double>(a5)) at<float>(p, 0x190) = a5;
    }
}
RE_HOOK(0x443500, value_step_190_443500, "d9 44 24 08 dc 1d 90 c5 55 00 56");

// Ohne Bit 0x400000 in +0x58: Vektoren aus p (+0x1b0, +0x1f8, +0x204, +0x210) in die Struktur +0x2c->+0xc4 kopieren
// (Ziele +0x1c, +0x60, +0x54, +0x6c), +0x28 aus +0x1c, +0x34 bis +0x3c löschen. Mit Bit: entity_init_430d60.
// FUNCTION: STTA 0x446b80
int __cdecl vectors_copy_446b80(void* p) {
    if (at<uint32_t>(p, 0x58) & 0x400000)
        return entity_init_430d60(&at<int>(p, 0x190), at<uint8_t*>(p, 0x1c) + 0x24, at<uint8_t*>(p, 0x2c) + 0x20);
    flag0_clear_430d50(&at<int>(p, 0x190));
    auto dst = [&]() { return at<uint8_t*>(at<void*>(p, 0x2c), 0xc4); };
    copy_3_words(dst() + 0x54, byte_ptr(p, 0x204));
    copy_3_words(dst() + 0x60, byte_ptr(p, 0x1f8));
    copy_3_words(dst() + 0x6c, byte_ptr(p, 0x210));
    copy_3_words(dst() + 0x1c, byte_ptr(p, 0x1b0));
    copy_3_words(dst() + 0x28, dst() + 0x1c);
    at<int>(dst(), 0x34) = 0;
    at<int>(dst(), 0x38) = 0;
    at<int>(dst(), 0x3c) = 0;
    return 0;
}
RE_HOOK(0x446b80, vectors_copy_446b80, "56 8b 74 24 08 f7 46 58 00 00 40 00");

// ---- Paket w15_2
namespace {
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const fn_49fc60 =
    re::orig<int __cdecl(void*, int, int, int, const void*, const void*, const void*, void*, void*, int*, int)>(
        0x49fc60);
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);
auto* const node_recycle_to_pool_493de0 = re::orig<int __cdecl(void*)>(0x493de0);
auto* const entry_create_493ca0 =
    re::orig<void* __cdecl(int, void*, int, float, uint32_t, int, int, int, int, const int*)>(0x493ca0);
auto* const fn_4a5280 = re::orig<int __cdecl(void*, void*, uint32_t, const void*, const void*, int)>(0x4a5280);
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
auto* const file_load_dispatch_wrapper_545d20 = re::orig<int __cdecl(const char*, void*, int*, uint32_t)>(0x545d20);
auto* const dynamic_object_create_5400b0 = re::orig<void* __cdecl(int, int, int, int, void*, int)>(0x5400b0);
auto* const spw_find_trace_by_name_5401a0 = re::orig<int __cdecl(void*, const char*)>(0x5401a0);
auto* const list_move_back_14_497300 = re::orig<int __cdecl(void*, void*)>(0x497300);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const list_take_first_14_497330 = re::orig<void* __cdecl(void*)>(0x497330);
auto* const fn_44f270 = re::orig<int __cdecl(void*, int)>(0x44f270);
void*& g_node_5d20fc = re::global<void*>(0x5d20fc);
const float& g_volume_scale = re::global<const float>(0x55c314);
const float& g_float_55c318 = re::global<const float>(0x55c318);
const float& g_float_55c358 = re::global<const float>(0x55c358);
const float& g_float_55c370 = re::global<const float>(0x55c370);
const float& g_float_55c3ec = re::global<const float>(0x55c3ec);
const float& g_float_55c47c = re::global<const float>(0x55c47c);
const float& g_float_55c4ac = re::global<const float>(0x55c4ac);
const float& g_float_55c4c4 = re::global<const float>(0x55c4c4);
const float& const_55c52c = re::global<const float>(0x55c52c);
const float& g_float_55c584 = re::global<const float>(0x55c584);
const char* const& g_ptr_564ff4 = re::global<const char* const>(0x564ff4);
const char* const& g_ptr_explode_564ff8 = re::global<const char* const>(0x564ff8);
const char* const s_Export_Pows_tankergibs_pow_565054 = &re::global<const char>(0x565054);
const char* const s_Export_Pows_tankerexplode_pow_565070 = &re::global<const char>(0x565070);
int int_of(const void* p) {
    return static_cast<int>(reinterpret_cast<intptr_t>(p));
}
}  // namespace

// Eintrag e (+0xc: Zonenknoten) neben owner platzieren: Richtung zum Ziel +0x194 (normiert nach Knoten+0x3c, Abstand
// höchstens Länge + g_float_55c3ec) oder Zufallsrichtung, Abstand Knotenradius + g_float_55c4c4, über fn_49fc60 gegen
// die Welt prüfen, bei Treffer auf den Kreis um den Knoten ziehen, Höhe aus dem Raster, move_position_43f940.
// FUNCTION: STTA 0x441960
void __cdecl fn_441960(void* e, void* owner) {
    int status = 1;  // [esp+8], Ausgabe von fn_49fc60
    float d[3];
    double dist;
    void* t = at<void*>(owner, 0x194);
    if (t) {
        uint8_t* o = at<uint8_t*>(owner, 0x2c);
        d[0] = static_cast<float>(static_cast<double>(at<float>(t, 0xc)) - at<float>(o, 0x20));
        d[1] = static_cast<float>(static_cast<double>(at<float>(t, 0x10)) - at<float>(o, 0x24));
        d[2] = static_cast<float>(static_cast<double>(at<float>(t, 0x14)) - at<float>(o, 0x28));
        const float len = static_cast<float>(vec3_normalize_53ca50(d));
        copy_3_words(byte_ptr(at<void*>(e, 0xc), 0x3c), d);
        dist = static_cast<double>(at<float>(at<void*>(e, 0xc), 0x34)) + g_float_55c4c4;
        const float lim = static_cast<float>(static_cast<double>(len) + g_float_55c3ec);
        if (dist > lim) dist = lim;
    } else {
        const float ang = static_cast<float>(static_cast<double>(crt_rand_54e0bf()) * g_float_55c4ac * g_float_55c47c);
        d[0] = -fpu_sin(ang);
        d[1] = fpu_cos(ang);
        d[2] = 0.0f;
        dist = static_cast<double>(at<float>(at<void*>(e, 0xc), 0x34)) + g_float_55c4c4;
    }
    uint8_t* o = at<uint8_t*>(owner, 0x2c);
    float pos[3];
    pos[0] = static_cast<float>(static_cast<double>(static_cast<float>(dist * d[0])) + at<float>(o, 0x20));
    pos[1] = static_cast<float>(static_cast<double>(static_cast<float>(dist * d[1])) + at<float>(o, 0x24));
    pos[2] = static_cast<float>(static_cast<double>(static_cast<float>(dist * d[2])) + at<float>(o, 0x28));
    int buf1[3] = {};  // [esp+0x24]
    int buf2[3] = {};  // [esp+0x30]
    fn_49fc60(g_node_5d20fc, at<int>(at<void*>(e, 0xc), 0x24), 0x40800000, 1, o + 0x20, pos, d, buf2, buf1, &status, 3);
    if (status == 1) {
        const double dd =
            vec3_distance_53c990(&at<float>(at<void*>(owner, 0x2c), 0x20), &at<float>(at<void*>(e, 0xc), 0x28));
        void* tree = at<void*>(e, 0xc);
        const double k = dd - at<float>(tree, 0x34);
        if (k > g_float_55c358) {
            uint8_t* oo = at<uint8_t*>(owner, 0x2c);
            const float t0 = static_cast<float>(k * d[0]);
            const float t1 = static_cast<float>(k * d[1]);
            const float t2 = static_cast<float>(k * d[2]);
            pos[0] = static_cast<float>(static_cast<double>(t0) + at<float>(oo, 0x20));
            pos[1] = static_cast<float>(static_cast<double>(t1) + at<float>(oo, 0x24));
            pos[2] = static_cast<float>(static_cast<double>(t2) + at<float>(oo, 0x28));
        } else {
            copy_3_words(pos, byte_ptr(tree, 0x28));
        }
    }
    grid_tri_height_544540(global_5b7f14_get(), pos);
    move_position_43f940(at<void*>(e, 0xc), reinterpret_cast<const int*>(pos));
}
RE_HOOK(0x441960, fn_441960, "83 ec 34 56 57 8b 7c 24 44");

// Wert +0x190 (0 bis 100) fortschreiben: mit Bit 0x1000000 bis const_55c52c hochzählen, im Zustand 1 über
// value_step_190_443500, sonst hochzählen bis 100 (Klang 0x273 bei 0). Daraus Objekt +0x1c+0x134, Sichtbarkeit
// (Bit 0x40 in +0x1c+0xc, Bit 0x400000 in +0x2c+0x18) und Eintrag +0x104 (entry_create_493ca0) sowie +0xd8.
// FUNCTION: STTA 0x443300
void __cdecl value_190_update_443300(void* p, float a2) {
    if (at<uint32_t>(p, 0x58) & 0x1000000) {
        if (!(at<float>(p, 0x190) >= const_55c52c)) {
            at<float>(p, 0x190) =
                static_cast<float>(static_cast<double>(frame_seconds_avg()) * g_float_55c4c4 + at<float>(p, 0x190));
        }
    } else if (at<int>(p, 0x60) != 1) {
        const float v = at<float>(p, 0x190);
        if (!(v < g_volume_min) && !(v > g_volume_min)) {
            sound_play_slot_plain_4f4870(0x273, at<uint8_t*>(p, 0x2c) + 0x20);
        }
        if (!(at<float>(p, 0x190) >= g_float_55c318)) {
            const double nv = static_cast<double>(frame_seconds_avg()) * g_float_55c4c4 + at<float>(p, 0x190);
            at<float>(p, 0x190) = static_cast<float>(nv);
            if (nv > g_float_55c318) at<uint32_t>(p, 0x190) = 0x42c80000;  // 100.0
        }
    } else if (!(at<uint8_t>(p, 0x5c) & 0x10) && !(at<uint8_t>(p, 0x154) & 1)) {
        value_step_190_443500(p, a2, 10.0f, 30.0f, 80.0f);
    } else {
        value_step_190_443500(p, a2, 10.0f, 10.0f, 20.0f);
    }
    const double a = static_cast<double>(at<float>(p, 0x130)) * g_float_55c370;
    const double b = static_cast<double>(at<float>(p, 0x190)) * g_float_55c370;
    at<float>(at<void*>(p, 0x1c), 0x134) = static_cast<float>(a * b * g_volume_scale);
    const float v = at<float>(p, 0x190);
    if (!(v < g_volume_min) && !(v > g_volume_min)) {
        at<uint32_t>(at<void*>(p, 0x1c), 0xc) |= 0x40;
        at<uint32_t>(at<void*>(p, 0x2c), 0x18) &= 0xffbfffffu;
        if (at<void*>(p, 0x104)) {
            node_recycle_to_pool_493de0(at<void*>(p, 0x104));
            at<int>(p, 0x104) = 0;
        }
    } else {
        at<uint32_t>(at<void*>(p, 0x1c), 0xc) &= ~0x40u;
        at<uint32_t>(at<void*>(p, 0x2c), 0x18) |= 0x400000;
        if (!at<void*>(p, 0x104)) {
            const int dir[2] = {0, static_cast<int>(0xbf800000u)};  // [esp+4]: 0, -1.0
            const float size =
                static_cast<float>(static_cast<double>(at<float>(at<void*>(p, 0x2c), 0xa4)) * g_float_55c584);
            at<void*>(p, 0x104) = entry_create_493ca0(2, at<void*>(p, 0x1c), 0x1f3, size, 0x3ecccccd, 0, 0, 0, 0, dir);
        }
    }
    if (!(at<uint32_t>(p, 0x58) & 0x1000000)) {
        at<float>(p, 0xd8) = static_cast<float>(static_cast<double>(at<float>(p, 0x190)) * g_float_55c370);
    }
}
RE_HOOK(0x443300, value_190_update_443300, "83 ec 08 56 8b 74 24 10");

// Wenn die Liste +0x2c+0xd0 mindestens zwei Einträge hat: für alle Objekte des Feldes +0xf0 (Zähler +0xf4) einer
// anderen Seite (+0x10) ohne Bits 0xc8/0x4000 im Umkreis 2 * +0xa4 fn_4a5280 mit dem zweiten Eintrag, Abstand und
// normierter Richtung aufrufen (Abstand 0: Richtung (1, 0, 0)).
// FUNCTION: STTA 0x44c5c0
void __cdecl neighbor_contacts_44c5c0(void* p) {
    void* first = list_first(at<uint8_t*>(p, 0x2c) + 0xd0);
    if (!first) return;
    void* second = list_next(at<uint8_t*>(p, 0x2c) + 0xd0, first);
    if (!second) return;
    uint8_t* o = at<uint8_t*>(p, 0x2c);
    const float rr = static_cast<float>(static_cast<double>(at<float>(o, 0xa4)) + at<float>(o, 0xa4));
    if (at<uint32_t>(o, 0xf4) == 0) return;
    uint32_t i = 0;
    do {
        void* e = at<void**>(o, 0xf0)[i];
        const uint32_t f = at<uint32_t>(e, 0x18);
        if (at<int>(e, 0x10) != at<int>(o, 0x10) && !(f & 0xc8) && !(f & 0x4000)) {
            float d[3];
            d[0] = static_cast<float>(static_cast<double>(at<float>(e, 0x20)) - at<float>(o, 0x20));
            d[1] = static_cast<float>(static_cast<double>(at<float>(e, 0x24)) - at<float>(o, 0x24));
            const double dz = static_cast<double>(at<float>(e, 0x28)) - at<float>(o, 0x28);
            d[2] = static_cast<float>(dz);
            const double s = (dz * d[2] + static_cast<double>(d[1]) * d[1]) + static_cast<double>(d[0]) * d[0];
            if (!(s >= static_cast<double>(rr) * rr)) {
                const double len = sqrt_guarded_53c9f0(static_cast<float>(s));
                const float lenf = static_cast<float>(len);
                if (!(len < g_volume_min) && !(len > g_volume_min)) {
                    d[0] = 1.0f;
                    d[1] = 0.0f;
                    d[2] = 0.0f;
                } else {
                    const double k = static_cast<double>(g_float_one) / lenf;
                    d[0] = static_cast<float>(k * d[0]);
                    d[1] = static_cast<float>(k * d[1]);
                    d[2] = static_cast<float>(k * d[2]);
                }
                fn_4a5280(second, e, std::bit_cast<uint32_t>(lenf), &at<float>(e, 0x20), d, 0);
            }
        }
        o = at<uint8_t*>(p, 0x2c);
        ++i;
    } while (i < at<uint32_t>(o, 0xf4));
}
RE_HOOK(0x44c5c0, neighbor_contacts_44c5c0, "83 ec 14 53 55 8b 6c 24 20");

// Tanker explodiert: alte Objekte der Liste +0x2c+0x30 freigeben, tankerexplode.pow als Objekt +0x1c (Spur +0x19c,
// Rückruf 0x44dca0) und tankergibs.pow als +0x1a0 (Spur "explode" +0x1b4, Rückruf 0x44dcd0) anlegen, fünf zufällige
// Teile über fn_44f270, Bits am Objekt +0x2c löschen. Rückgabe: list_d0_add_from_541a60_449d70(p).
// FUNCTION: STTA 0x44ef90
void* __cdecl tanker_explode_44ef90(void* p) {
    int blk[8];
    std::memcpy(blk, at<uint8_t*>(p, 0x1c) + 0x18, sizeof blk);
    for (void* n = list_first(at<uint8_t*>(p, 0x2c) + 0x30); n; n = list_first(at<uint8_t*>(p, 0x2c) + 0x30)) {
        void* obj = at<void*>(n, 8);
        list_move_back_14_497300(send_122_49ab00(), n);
        spw_object_free_53f970(obj);
    }
    int h = int_of(p);  // Stapelplatz des Arguments, vom Laden überschrieben
    int ctx[2];
    uint32_t scale = std::bit_cast<uint32_t>(
        static_cast<float>(static_cast<double>(at<float>(at<void*>(p, 0x2c), 0xa4)) * g_const_55c32c));
    file_load_dispatch_wrapper_545d20(s_Export_Pows_tankerexplode_pow_565070, display_get(), &h, scale);
    void* obj = dynamic_object_create_5400b0(global_5b7f14_get(), h, 0, 0, blk, 0);
    at<int>(p, 0x19c) = spw_find_trace_by_name_5401a0(obj, g_ptr_564ff4);
    void* slot = list_take_first_14_497330(send_122_49ab00());
    if (slot) {
        at<void*>(slot, 8) = obj;
        list_push_back(at<uint8_t*>(p, 0x2c) + 0x30, slot);
    }
    at<void*>(p, 0x1c) = obj;
    ctx[0] = int_of(p);
    ctx[1] = 0;
    event_insert_type_field_5421a0(int_of(obj), 0, at<int>(p, 0x19c), 0x44dca0, ctx);
    spw_entries_set_fields_flags_5405b0(at<void*>(p, 0x1c), at<int>(p, 0x19c), 0xffffffffu, 0x53f5d0, 0, 9, 0x3f800000);
    spw_field_set_float_scaled_5402d0(at<void*>(p, 0x1c), at<uint32_t>(p, 0x19c), 0.0f);
    at<uint32_t>(p, 0x188) |= 1;
    at<uint32_t>(at<void*>(p, 0x2c), 0x18) &= 0xfdffffffu;
    at<uint32_t>(at<void*>(p, 0x2c), 0x18) &= 0xfbffffffu;
    const uint32_t count = static_cast<uint32_t>(query_pow_cb_449a20_44f230(p));
    for (int k = 5; k != 0; --k) {
        fn_44f270(p, static_cast<int>(static_cast<uint32_t>(crt_rand_54e0bf()) % count + 1));
    }
    scale = std::bit_cast<uint32_t>(
        static_cast<float>(static_cast<double>(at<float>(at<void*>(p, 0x2c), 0xa4)) * g_const_55c32c));
    file_load_dispatch_wrapper_545d20(s_Export_Pows_tankergibs_pow_565054, display_get(), &h, scale);
    void* gibs = dynamic_object_create_5400b0(global_5b7f14_get(), h, 0, 0, blk, 0);
    at<int>(p, 0x1b4) = spw_find_trace_by_name_5401a0(gibs, g_ptr_explode_564ff8);
    at<void*>(p, 0x1a0) = gibs;
    ctx[0] = int_of(p);
    ctx[1] = 0;
    event_insert_type_field_5421a0(int_of(gibs), 0, at<int>(p, 0x1b4), 0x44dcd0, ctx);
    at<uint32_t>(at<void*>(p, 0x1a0), 0xc) |= 0x2000000;
    for (int off = 0x128; off < 0x138; off += 4) {
        const int g = global_5b7f14_get();
        at<int>(at<void*>(p, 0x1a0), off) = at<int>(reinterpret_cast<void*>(static_cast<intptr_t>(g)), off + 0x10);
        at<int>(p, 0x1a4 + (off - 0x128)) = at<int>(at<void*>(p, 0x1a0), off);
    }
    spw_entries_set_fields_flags_5405b0(at<void*>(p, 0x1a0), at<int>(p, 0x1b4), 0xffffffffu, 0x53f5d0, 0, 1,
                                        0x3f800000);
    spw_field_set_float_scaled_5402d0(at<void*>(p, 0x1a0), at<uint32_t>(p, 0x1b4), 0.0f);
    return list_d0_add_from_541a60_449d70(p);
}
RE_HOOK(0x44ef90, tanker_explode_44ef90, "83 ec 28 b9 08 00 00 00 53");

// ---- Paket w16_1 (Welle 16)
namespace {
auto* const fn_541430 = re::orig<int __cdecl(int, int, int, int, void*, void*)>(0x541430);
auto* const dispatch_113_49ade0 = re::orig<void* __cdecl(const void*, int)>(0x49ade0);
auto* const quat_mul_53cef0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53cef0);
auto* const quat_rotate_vec3_53d050 = re::orig<float* __cdecl(const float*, const float*, float*)>(0x53d050);
auto* const field260_of_dispatch_122_49ab20 = re::orig<int __cdecl()>(0x49ab20);
auto* const event_insert_scaled_542160 =
    re::orig<int __cdecl(void* obj, float key, uint32_t a, int idx, uint32_t b, const void* src)>(0x542160);
const float& x7_const_55c308 = re::global<const float>(0x55c308);
const float& g_float_55c33c = re::global<const float>(0x55c33c);
const float& g_float_55c5a8 = re::global<const float>(0x55c5a8);
const float& g_float_55c5ac = re::global<const float>(0x55c5ac);
const float& g_float_55c5b0 = re::global<const float>(0x55c5b0);
const char* const& g_ptr_564e14 = re::global<const char* const>(0x564e14);
const char* const& g_ptr_explode_564e18 = re::global<const char* const>(0x564e18);
const char* const s_Export_Pows_plasmaxpldngabdmn_po_564e4c = &re::global<const char>(0x564e4c);
const char* const s_Export_Pows_plasmaexplode_pow_564e70 = &re::global<const char>(0x564e70);

// Knoten (0x20 Byte vom Haupt-Heap) mit +8..+0x18 = a..e und +0x1c = 0 vorn in die Liste; Rückgabe list_push_front
// bzw. 0, wenn heap_alloc scheitert (EAX der Originale nach jedem Block).
int rule_node_push_front(void* list, int a, int b, uint32_t c, int d, int e = 0) {
    void* n = heap_alloc(g_main_heap, 0x20);
    if (!n) return 0;
    at<int>(n, 0x8) = a;
    at<int>(n, 0xc) = b;
    at<uint32_t>(n, 0x10) = c;
    at<int>(n, 0x14) = d;
    at<int>(n, 0x18) = e;
    at<int>(n, 0x1c) = 0;
    return list_push_front(list, n);
}
}  // namespace

// Drei Listen ab p, p+8, p+0x10 anlegen und mit festen Einträgen füllen (Aufrufer 0x49b150 mit self+0xe4).
// FUNCTION: STTA 0x443890
int __cdecl fn_443890(void* p) {
    uint8_t* b = static_cast<uint8_t*>(p);
    list_init(b);
    rule_node_push_front(b, 0x1f, 0x1d, 0, 0);
    rule_node_push_front(b, 0x1c, 0, 0, 0xb);
    rule_node_push_front(b, 0x1d, 1, 0, 0xb);
    rule_node_push_front(b, 0x1e, 0x25, 0, 0xa);
    rule_node_push_front(b, 0x16, 0x23, 0, 0x15);
    list_init(b + 8);
    rule_node_push_front(b + 8, 0, 0x17, 0, -10);
    rule_node_push_front(b + 8, 5, 0x15, 0, -9);
    rule_node_push_front(b + 8, 2, 0x12, 0, -8);
    rule_node_push_front(b + 8, 0x18, 0x29, 0, -5);
    rule_node_push_front(b + 8, 0x11, 0x1a, 0x3f800000, 8);
    rule_node_push_front(b + 8, 6, 0x26, 0, 0xa);
    list_init(b + 0x10);
    rule_node_push_front(b + 0x10, 0, 0x17, 0, -10);
    return rule_node_push_front(b + 0x10, 0x11, 0x1a, 0x3f800000, 2);
}
RE_HOOK(0x443890, fn_443890, "53 8b 5c 24 08 55 56 57");

// Ein Teil der Plasma-Explosion: Spur q (0x449d20) im Objekt +0x1c suchen (fn_541430), über Nachricht 0x123 an
// 0x5b7ec4 und 0x49ade0 ein Teilobjekt erzeugen, dessen Geschwindigkeit (Lage der Spur, zufällig gedreht und
// skaliert) per Nachricht 0x1c13 setzen, dann zehnmal 0x1c13 mit Partikelwerten an field260_of_dispatch_122.
// Rückgabe: EAX beim RET (Ergebnis des letzten Aufrufs bzw. 0).
// FUNCTION: STTA 0x449a30
int __cdecl spawn_part_1c13_449a30(void* p, int q) {
    const int r = query_pow_cb_43b970_449d20(p, q);
    if (r == 0) return 0;
    float buf[16] = {};  // esp+0xc4, Vektor bei +0x30
    int scratch = 0;     // esp+0x70
    if (fn_541430(at<int>(p, 0x1c), r, 0, -1, buf, &scratch) == 0) return 0;
    const int h = input_dispatch(global_5b7ec4_get(), 0x123,
                                 reinterpret_cast<void*>(at<intptr_t>(at<void*>(p, 0x2c), 0x14)), nullptr);
    if (h == 0) return 0;
    uint32_t s[20] = {};  // esp+0x74; nicht gesetzte Wörter sind im Original unbestimmt
    s[0] = 0x34;
    s[1] = at<uint32_t>(at<void*>(p, 0x2c), 0x14);
    std::memcpy(&s[2], &buf[12], 12);
    s[8] = static_cast<uint32_t>(h + 0xc);
    s[9] = 0;
    s[10] = 1;
    s[14] = 100;
    s[15] = 0;
    uint8_t* t = static_cast<uint8_t*>(dispatch_113_49ade0(s, 0));
    if (!t) return 0;
    float v[3] = {buf[0], buf[1], buf[2]};
    auto rnd = []() {
        const double x = static_cast<double>(crt_rand_54e0bf()) * g_float_55c4ac;
        return static_cast<float>((x + x - g_float_one) * g_float_55c5b0);
    };
    const float rx = rnd();
    const float ry = rnd();
    const float ax = static_cast<float>(static_cast<double>(rx) * x7_const_55c308);
    float q1[4];
    q1[0] = fpu_sin(ax);
    q1[1] = 0.0f;
    q1[2] = 0.0f;
    q1[3] = fpu_cos(ax);
    const float ay = static_cast<float>(static_cast<double>(ry) * x7_const_55c308);
    float q2[4];
    q2[0] = 0.0f;
    q2[1] = fpu_sin(ay);
    q2[2] = 0.0f;
    q2[3] = fpu_cos(ay);
    float rq[4];
    quat_mul_53cef0(q1, q2, rq);
    quat_rotate_vec3_53d050(rq, v, v);
    const double sc = static_cast<double>(crt_rand_54e0bf()) * g_float_55c4ac * g_float_55c5ac + g_float_55c5a8;
    v[0] = static_cast<float>(sc * v[0]);
    v[1] = static_cast<float>(sc * v[1]);
    v[2] = static_cast<float>(sc * v[2]);
    input_dispatch(at<int>(t, 0xcc), 0x1c13, v, nullptr);
    uint8_t* o = at<uint8_t*>(p, 0x2c);
    uint32_t m[13] = {at<uint32_t>(o, 0x20),
                      at<uint32_t>(o, 0x24),
                      at<uint32_t>(o, 0x28),
                      0,
                      0,
                      0xbf800000,
                      0,
                      0,
                      0x3f800000,
                      static_cast<uint32_t>(int_of(o)),
                      0x40e00000,
                      0x41a00000,
                      0x3ecccccd};
    int last = 0;
    for (int i = 10; i != 0; --i) last = input_dispatch(field260_of_dispatch_122_49ab20(), 0x1c13, m, nullptr);
    return last;
}
RE_HOOK(0x449a30, spawn_part_1c13_449a30, "8b 44 24 08 81 ec fc 00 00 00");

// Plasma-Explosion: alte Objekte der Liste +0x2c+0x30 freigeben, plasmaexplode.pow als Objekt +0x1c (Spur +0x168,
// Rückruf 0x448dd0 bei 0, 35 und 117) anlegen, 15 zufällige Teile über 0x449a30, plasmaxpldngabdmn.pow als +0x16c
// (Spur "explode" +0x180, Rückruf 0x448e30). Gleicher Aufbau wie tanker_explode_44ef90.
// Rückgabe: list_d0_add_from_541a60_449d70(p).
// FUNCTION: STTA 0x4496f0
void* __cdecl plasma_explode_4496f0(void* p) {
    int blk[8];
    std::memcpy(blk, at<uint8_t*>(p, 0x1c) + 0x18, sizeof blk);
    for (void* n = list_first(at<uint8_t*>(p, 0x2c) + 0x30); n; n = list_first(at<uint8_t*>(p, 0x2c) + 0x30)) {
        void* obj = at<void*>(n, 8);
        list_move_back_14_497300(send_122_49ab00(), n);
        spw_object_free_53f970(obj);
    }
    int h = int_of(p);  // Stapelplatz des Arguments, vom Laden überschrieben
    int ctx[2];
    uint32_t scale = std::bit_cast<uint32_t>(
        static_cast<float>(static_cast<double>(at<float>(at<void*>(p, 0x2c), 0xa4)) * g_float_55c33c));
    file_load_dispatch_wrapper_545d20(s_Export_Pows_plasmaexplode_pow_564e70, display_get(), &h, scale);
    void* obj = dynamic_object_create_5400b0(global_5b7f14_get(), h, 0, 0, blk, 0);
    at<int>(p, 0x168) = spw_find_trace_by_name_5401a0(obj, g_ptr_564e14);
    void* slot = list_take_first_14_497330(send_122_49ab00());
    if (slot) {
        at<void*>(slot, 8) = obj;
        list_push_back(at<uint8_t*>(p, 0x2c) + 0x30, slot);
    }
    at<void*>(p, 0x1c) = obj;
    ctx[0] = int_of(p);
    ctx[1] = 0;
    event_insert_type_field_5421a0(int_of(obj), 0, at<int>(p, 0x168), 0x448dd0, ctx);
    ctx[1] = 2;
    event_insert_scaled_542160(at<void*>(p, 0x1c), 35.0f, 0, at<int>(p, 0x168), 0x448dd0, ctx);
    ctx[1] = 2;
    event_insert_scaled_542160(at<void*>(p, 0x1c), 117.0f, 0, at<int>(p, 0x168), 0x448dd0, ctx);
    spw_entries_set_fields_flags_5405b0(at<void*>(p, 0x1c), at<int>(p, 0x168), 0xffffffffu, 0x53f5d0, 0, 9, 0x3f800000);
    spw_field_set_float_scaled_5402d0(at<void*>(p, 0x1c), at<uint32_t>(p, 0x168), 0.0f);
    at<uint32_t>(p, 0x164) |= 2;
    at<uint32_t>(at<void*>(p, 0x2c), 0x18) &= 0xfdffffffu;
    at<uint32_t>(at<void*>(p, 0x2c), 0x18) &= 0xfbffffffu;
    const uint32_t count = static_cast<uint32_t>(query_pow_cb_449a20_4499e0(p));
    for (int k = 15; k != 0; --k) {
        spawn_part_1c13_449a30(p, static_cast<int>(static_cast<uint32_t>(crt_rand_54e0bf()) % count + 1));
    }
    scale = std::bit_cast<uint32_t>(
        static_cast<float>(static_cast<double>(at<float>(at<void*>(p, 0x2c), 0xa4)) * g_float_55c33c));
    file_load_dispatch_wrapper_545d20(s_Export_Pows_plasmaxpldngabdmn_po_564e4c, display_get(), &h, scale);
    void* gibs = dynamic_object_create_5400b0(global_5b7f14_get(), h, 0, 0, blk, 0);
    at<int>(p, 0x180) = spw_find_trace_by_name_5401a0(gibs, g_ptr_explode_564e18);
    at<void*>(p, 0x16c) = gibs;
    ctx[0] = int_of(p);
    ctx[1] = 0;
    event_insert_type_field_5421a0(int_of(gibs), 0, at<int>(p, 0x180), 0x448e30, ctx);
    at<uint32_t>(at<void*>(p, 0x16c), 0xc) |= 0x2000000;
    for (int off = 0x128; off < 0x138; off += 4) {
        const int g = global_5b7f14_get();
        at<int>(at<void*>(p, 0x16c), off) = at<int>(reinterpret_cast<void*>(static_cast<intptr_t>(g)), off + 0x10);
        at<int>(p, 0x170 + (off - 0x128)) = at<int>(at<void*>(p, 0x16c), off);
    }
    spw_entries_set_fields_flags_5405b0(at<void*>(p, 0x16c), at<int>(p, 0x180), 0xffffffffu, 0x53f5d0, 0, 1,
                                        0x3f800000);
    spw_field_set_float_scaled_5402d0(at<void*>(p, 0x16c), at<uint32_t>(p, 0x180), 0.0f);
    return list_d0_add_from_541a60_449d70(p);
}
RE_HOOK(0x4496f0, plasma_explode_4496f0, "83 ec 28 b9 08 00 00 00 53");

// Wie fn_443890 mit anderen Einträgen (Aufrufer 0x49b150 mit self+0x15c).
// FUNCTION: STTA 0x449e10
int __cdecl fn_449e10(void* p) {
    uint8_t* b = static_cast<uint8_t*>(p);
    list_init(b);
    rule_node_push_front(b, 0x1f, 0x1d, 0, 7);
    rule_node_push_front(b, 0x1c, 0, 0, 0xb);
    rule_node_push_front(b, 0x1d, 1, 0, 0xb);
    rule_node_push_front(b, 0x1e, 0x25, 0, 0xa);
    rule_node_push_front(b, 0x16, 0x23, 0, 0x15);
    list_init(b + 8);
    rule_node_push_front(b + 8, 0, 0x17, 0, -10);
    rule_node_push_front(b + 8, 5, 0x15, 0, -9);
    rule_node_push_front(b + 8, 2, 0x12, 0, -8);
    rule_node_push_front(b + 8, 0x18, 0x29, 0, -5);
    rule_node_push_front(b + 8, 0x11, 0x1a, 0x3f800000, 2);
    rule_node_push_front(b + 8, 0x12, 3, 0x3f800000, 3);
    rule_node_push_front(b + 8, 6, 3, 0x40000000, 6);
    rule_node_push_front(b + 8, 8, 6, 0, 7, 1);
    rule_node_push_front(b + 8, 9, 0x19, 0, 9);
    list_init(b + 0x10);
    return rule_node_push_front(b + 0x10, 0, 2, 0, -10);
}
RE_HOOK(0x449e10, fn_449e10, "53 55 56 57 8b 7c 24 14");

// Wie fn_443890 mit anderen Einträgen (Aufrufer 0x49b150 mit self+0x18c); ein Eintrag des dritten Blocks geht in
// die zweite Liste (p+8), wie im Original.
// FUNCTION: STTA 0x44a1b0
int __cdecl fn_44a1b0(void* p) {
    uint8_t* b = static_cast<uint8_t*>(p);
    list_init(b);
    rule_node_push_front(b, 0x1f, 0x1d, 0, 0);
    rule_node_push_front(b, 0x1c, 0, 0, 0xb);
    rule_node_push_front(b, 0x1d, 1, 0, 0xb);
    rule_node_push_front(b, 0x1e, 0x25, 0, 0xa);
    rule_node_push_front(b, 0x16, 0x23, 0, 0x15);
    list_init(b + 8);
    rule_node_push_front(b + 8, 0, 0x24, 0, -10);
    rule_node_push_front(b + 8, 0x18, 0x29, 0, -5);
    rule_node_push_front(b + 8, 0x12, 3, 0x3e4ccccd, 2);
    rule_node_push_front(b + 8, 6, 3, 0x3e4ccccd, 7);
    rule_node_push_front(b + 8, 8, 9, 0, 8);
    list_init(b + 0x10);
    rule_node_push_front(b + 0x10, 0, 0x17, 0, -10);
    rule_node_push_front(b + 0x10, 0x11, 0x1a, 0x3f800000, 2);
    rule_node_push_front(b + 8, 0x12, 3, 0x3e4ccccd, 5);
    rule_node_push_front(b + 0x10, 6, 3, 0x3e4ccccd, 7);
    rule_node_push_front(b + 0x10, 8, 9, 0, 8);
    return rule_node_push_front(b + 0x10, 9, 0x19, 0, 9);
}
RE_HOOK(0x44a1b0, fn_44a1b0, "53 8b 5c 24 08 55 56 57");

// ---- Paket w17_1 (Welle 17)
namespace {
// Wie list_entry_push_front, zusätzlich Wort 0x18. Rückgabe: Ergebnis von list_push_front, bei Speichermangel 0.
int list_entry_push_front_w18(void* list, int w8, int wc, int w10, int w14, int w18) {
    void* n = heap_alloc(g_main_heap, 0x20);
    if (!n) return 0;
    at<int>(n, 8) = w8;
    at<int>(n, 0xc) = wc;
    at<int>(n, 0x10) = w10;
    at<int>(n, 0x14) = w14;
    at<int>(n, 0x18) = w18;
    at<int>(n, 0x1c) = 0;
    return list_push_front(list, n);
}
}  // namespace

// Drei Listen (p, p+8, p+0x10) mit festen Einträgen füllen (Wörter 8, 0xc, 0x10, 0x14). Rückgabe: Ergebnis des letzten
// list_push_front, 0 bei Speichermangel.
// FUNCTION: STTA 0x4421c0
int __cdecl fn_4421c0(void* p) {
    list_init(p);
    list_entry_push_front(p, 0x1f, 0x1d, 0, 0);
    list_entry_push_front(p, 0x1c, 0, 0, 0xb);
    list_entry_push_front(p, 0x1d, 1, 0, 0xb);
    list_entry_push_front(p, 0x1e, 0x25, 0, 0xa);
    list_entry_push_front(p, 0x16, 0x23, 0, 0x15);
    void* l2 = &at<uint8_t>(p, 8);
    list_init(l2);
    list_entry_push_front(l2, 0, 2, 0, -10);
    list_entry_push_front(l2, 0x18, 0x29, 0, -8);
    list_entry_push_front(l2, 6, 3, 0x41c80000, -4);
    list_entry_push_front(l2, 8, 6, 0, -3);
    list_entry_push_front(l2, 0x19, 0x22, 0, 2);
    list_entry_push_front(l2, 0x1a, 0xe, 0x3f000000, 4);
    list_entry_push_front(l2, 0x1b, 0xd, 0x3f000000, 6);
    void* l3 = &at<uint8_t>(p, 0x10);
    list_init(l3);
    list_entry_push_front(l3, 0, 0x17, 0, -10);
    list_entry_push_front(l3, 0x11, 0x1a, 0x3f800000, 2);
    list_entry_push_front(l3, 6, 3, 0x41c80000, 7);
    return list_entry_push_front(l3, 8, 6, 0, 8);
}
RE_HOOK(0x4421c0, fn_4421c0, "53 55 8b 6c 24 0c 56 57");

// Wie fn_4421c0, andere Einträge in p+8 und p+0x10 (zwei davon mit Wort 0x18). Rückgabe: Ergebnis des letzten
// list_push_front, 0 bei Speichermangel.
// FUNCTION: STTA 0x444590
int __cdecl fn_444590(void* p) {
    list_init(p);
    list_entry_push_front(p, 0x1f, 0x1d, 0, 0);
    list_entry_push_front(p, 0x1c, 0, 0, 0xb);
    list_entry_push_front(p, 0x1d, 1, 0, 0xb);
    list_entry_push_front(p, 0x1e, 0x25, 0, 0xa);
    list_entry_push_front(p, 0x16, 0x23, 0, 0x15);
    void* l2 = &at<uint8_t>(p, 8);
    list_init(l2);
    list_entry_push_front(l2, 0, 0x17, 0, -10);
    list_entry_push_front(l2, 5, 0x15, 0, -9);
    list_entry_push_front(l2, 2, 0x12, 0, -8);
    list_entry_push_front(l2, 0x18, 0x29, 0, -5);
    list_entry_push_front(l2, 0x11, 0x1a, 0x3f800000, 2);
    list_entry_push_front(l2, 0x12, 3, 0x3f800000, 3);
    list_entry_push_front(l2, 6, 3, 0x40200000, 5);
    list_entry_push_front_w18(l2, 8, 8, 0, 6, 1);
    list_entry_push_front_w18(l2, 0x15, 0x11, 0, 8, 0x32);
    list_entry_push_front(l2, 9, 0x19, 0, 9);
    void* l3 = &at<uint8_t>(p, 0x10);
    list_init(l3);
    list_entry_push_front(l3, 0, 0x17, 0, -10);
    list_entry_push_front(l3, 0x12, 3, 0x3f800000, 3);
    list_entry_push_front(l3, 6, 3, 0x40200000, 6);
    list_entry_push_front(l3, 8, 0x11, 0, 7);
    return list_entry_push_front(l3, 9, 0x19, 0, 9);
}
RE_HOOK(0x444590, fn_444590, "53 55 8b 6c 24 0c 56 57");

// Wie fn_4421c0, andere Einträge in p+8 und p+0x10. Rückgabe: Ergebnis des letzten list_push_front, 0 bei
// Speichermangel.
// FUNCTION: STTA 0x445840
int __cdecl fn_445840(void* p) {
    list_init(p);
    list_entry_push_front(p, 0x1f, 0x1d, 0, 0);
    list_entry_push_front(p, 0x1c, 0, 0, 0xb);
    list_entry_push_front(p, 0x1d, 1, 0, 0xb);
    list_entry_push_front(p, 0x1e, 0x25, 0, 0xa);
    list_entry_push_front(p, 0x16, 0x23, 0, 0x15);
    void* l2 = &at<uint8_t>(p, 8);
    list_init(l2);
    list_entry_push_front(l2, 0, 0x17, 0, -10);
    list_entry_push_front(l2, 5, 0x15, 0, -9);
    list_entry_push_front(l2, 0x18, 0x29, 0, -5);
    list_entry_push_front(l2, 0x11, 0x1a, 0x3f800000, 2);
    list_entry_push_front(l2, 0x12, 3, 0x3f800000, 3);
    list_entry_push_front(l2, 6, 3, 0x40200000, 6);
    list_entry_push_front_w18(l2, 8, 6, 0, 7, 1);
    list_entry_push_front(l2, 9, 0x19, 0, 9);
    void* l3 = &at<uint8_t>(p, 0x10);
    list_init(l3);
    list_entry_push_front(l3, 0, 0x17, 0, -10);
    list_entry_push_front(l3, 0x11, 0x1a, 0x3f800000, 2);
    list_entry_push_front(l3, 0x12, 3, 0x3f800000, 3);
    list_entry_push_front(l3, 6, 3, 0x40200000, 7);
    list_entry_push_front(l3, 8, 6, 0, 8);
    return list_entry_push_front(l3, 9, 0x19, 0, 9);
}
RE_HOOK(0x445840, fn_445840, "53 55 8b 6c 24 0c 56 57");

// Wie fn_4421c0, andere Einträge in p+8 und p+0x10. Rückgabe: Ergebnis des letzten list_push_front, 0 bei
// Speichermangel.
// FUNCTION: STTA 0x447cb0
int __cdecl fn_447cb0(void* p) {
    list_init(p);
    list_entry_push_front(p, 0x1f, 0x1d, 0, 0);
    list_entry_push_front(p, 0x1c, 0, 0, 0xb);
    list_entry_push_front(p, 0x1d, 1, 0, 0xb);
    list_entry_push_front(p, 0x1e, 0x25, 0, 0xa);
    list_entry_push_front(p, 0x16, 0x23, 0, 0x15);
    void* l2 = &at<uint8_t>(p, 8);
    list_init(l2);
    list_entry_push_front(l2, 0, 0x17, 0, -10);
    list_entry_push_front(l2, 5, 0x15, 0, -9);
    list_entry_push_front(l2, 2, 0x12, 0, -8);
    list_entry_push_front(l2, 0x18, 0x29, 0, -5);
    list_entry_push_front(l2, 0x11, 0x1a, 0x3f800000, 2);
    list_entry_push_front(l2, 0xb, 0x18, 0, 5);
    list_entry_push_front(l2, 6, 3, 0x3f800000, 7);
    list_entry_push_front_w18(l2, 8, 6, 0, 8, 1);
    void* l3 = &at<uint8_t>(p, 0x10);
    list_init(l3);
    list_entry_push_front(l3, 0, 0x17, 0, -10);
    list_entry_push_front(l3, 0x11, 0x1a, 0x3f800000, 2);
    list_entry_push_front(l3, 0xb, 0x18, 0, 5);
    list_entry_push_front(l3, 6, 3, 0x3f800000, 7);
    return list_entry_push_front(l3, 8, 6, 0, 8);
}
RE_HOOK(0x447cb0, fn_447cb0, "53 55 8b 6c 24 0c 56 57");
