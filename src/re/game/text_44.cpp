// Nachbauten aus dem Adressbereich 0x440000 bis 0x44ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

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
void* as_ptr(int v) { return reinterpret_cast<void*>(static_cast<intptr_t>(v)); }
}  // namespace

// Nächster Eintrag der Antwort-Liste (+0xc der Antwort von Nachricht 0x123 auf +0x14) vom Typ 0x22 mit Ziel, dessen Antwort auf
// Nachricht 0x355 gleich 2 ist; Abstandsquadrat unter 1e17.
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

// Nachricht 0x113 mit einem 16-Wort-Block (Typ 0x10, Kennung +0x14, Position +0x20 des Unterobjekts +0x2c, Rest 0, Wort 10 = 1,
// Wort 11 = 1.0f) bis zu zehnmal an die Antwort schicken; solange sie ein Ziel hat und +0x198 gesetzt ist, Nachricht 0x337.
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

// Drei Listen (p, p+8, p+0x10) anlegen, je mit einem 0x20 Byte großen Knoten: (+8, +0xc, +0x14) = (0x16, 0x23, 0x15), (0, 0x21, -10), (0, 2, -10),
// +0x10, +0x18, +0x1c = 0. Ergebnis: Rückgabe des letzten list_push_front, 0 wenn die Allokation scheitert.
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

// Für jeden Eintrag der Liste +0x184: Gewicht +0x18 = (1 - 0x55c310 / Abstand(Eintrag+0xc, Objekt +0x2c +0x20)) * Gewicht;
// der Eintrag mit dem größten positiven Gewicht kommt nach +0x194 (sonst 0).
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

// Zustand +0x198 in {6, 7, 8} (und +0x60 != 4): bei 6 und 7 Felder zurücksetzen (Gleitkommafeld 0, Felder mit 0.5), dann
// +0x198 = 8 und Bit 0 in +0x58; Rückgabe 1, sonst 0.
// FUNCTION: STTA 0x4435b0
int __cdecl state_198_to_8_4435b0(void* p) {
    if (at<int>(p, 0x60) == 4) return 0;
    const int v = at<int>(p, 0x198);
    if (v != 6 && v != 7 && v != 8) return 0;
    if (v != 8) {
        spw_field_set_float_scaled_5402d0(at<void*>(p, 0x1c), at<uint32_t>(p, 0x178), 0.0f);
        spw_entries_set_fields_flags_5405b0(at<void*>(p, 0x1c), at<int>(p, 0x178), 0xffffffffu, 0x53f5d0, 0, 1, 0x3f000000);
    }
    at<int>(p, 0x198) = 8;
    at<uint32_t>(p, 0x58) |= 1;
    return 1;
}
RE_HOOK(0x4435b0, state_198_to_8_4435b0, "56 8b 74 24 08 83 7e 60 04 74 68");

// Hat p ein Ziel +0x198 mit +0x98 < 10 und gibt es per nearest_type22_441f40 einen nächsten Eintrag, dessen Position
// (+0x20) in einer 0x113-Nachricht (Struktur mit Kennung 0x10, Besitzer +0x2c/+0x14) angefragt wird: das Ergebnis erhält
// die Nachricht 0x337 mit dem Ziel +0x198. Rückgabe wie EAX im Original (0, +0x198 bei +0x98 >= 10, sonst Ergebnis der letzten Nachricht).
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

// Laufender Mittelwert der Positionen (+0x20 von b) in den Clustern der Liste a1+0x184: sucht den nächsten Cluster (Abstand
// zum Quadrat unter 400) oder legt einen neuen an (Knoten aus a1+0x18c oder 0x1c Byte vom Heap) und mittelt Position (+0xc),
// zählt +8 hoch und summiert in +0x18 das Gewicht 2 * (b+0x9c * 0x55c2f0 + 1.0) mal Wert der Nachricht 0x250. Abbruch, wenn
// dieser Wert unter 0x55c32c liegt.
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
    const float w = static_cast<float>(2.0 * (static_cast<double>(at<float>(b, 0x9c)) * static_cast<double>(g_float_55c2f0) +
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

// Neuer Listeneintrag (0x20 Byte, Wörter 8 bis 0x14 gesetzt, 0x18 und 0x1c auf 0) vorn in die Liste. Rückgabe: Ergebnis von
// list_push_front, bei Speichermangel 0.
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

// Das nächste Typ-22-Objekt (nearest_type22_441f40) merken: seine Kennung +0x10 per Nachricht 0x23b und 0x32c an die Ziele
// der Liste +0x198 (Anzahl +0x98, Zeiger ab +0x48) schicken, ebenso für jeden Eintrag der Liste +0x1f4 (nach 0x313), dann
// an alle Ziele der Antwort auf 0x123 mit Bit 17 und ohne Bit 14, 3 und 7 in +0x18 die Nachricht 0x33f (1, 0x14). Rückgabe 0.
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

// Animations-Slot (Index in *slot, Tabelle +0x158) nach Tempo wählen: Tempo über 0x55c324: Slot 10 (Bit 4 in +0x5c), 13 (Bit 0
// in +0x154) oder 0, sonst 2 (ohne beide Bits) oder 9. Bei Wechsel (+0x198 anders) Felder des Objekts +0x1c setzen, danach
// Tempo mal 0x55c598 (nur bei Tempo über 0x55c324) auf den Slot.
// FUNCTION: STTA 0x443630
void __cdecl spw_slot_select_speed_443630(void* p, float speed, int* slot) {
    void* h = at<void*>(p, 0x1c);
    if (speed > g_volume_min) {
        if (at<uint8_t>(p, 0x5c) & 0x10) {
            *slot = 10;
            if (at<int>(p, 0x198) != 10) {
                spw_field_set_float_scaled_5402d0(h, at<uint32_t>(p, 0x180), 0.0f);
                spw_entries_set_fields_flags_5405b0(h, at<int>(p, 0x158 + *slot * 4), 0xffffffffu, 0x53f5d0, 0, 1, 0x3f800000);
                at<uint32_t>(p, 0x154) |= 1;
            }
        } else if (at<uint8_t>(p, 0x154) & 1) {
            *slot = 0xd;
            if (at<int>(p, 0x198) != 0xd) {
                spw_field_set_float_scaled_5402d0(h, at<uint32_t>(p, 0x18c), 0.0f);
                spw_entries_set_fields_flags_5405b0(h, at<int>(p, 0x158 + *slot * 4), 0xffffffffu, 0x53f5d0, 0, 1, 0x3f800000);
            }
        } else {
            *slot = 0;
            if (at<int>(p, 0x198) != 0) {
                spw_field_set_float_scaled_5402d0(h, at<uint32_t>(p, 0x158), 0.0f);
                spw_entries_set_fields_flags_5405b0(h, at<int>(p, 0x158 + *slot * 4), 0xffffffffu, 0x53f5d0, 0, 1, 0x3f800000);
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

// Wählt per Zufall einen der Einträge (+0x19c, Zahl +0x1ec) und schickt ihn (Nachricht 0x33b) an das erste Ziel vom Typ 0x10
// in der Liste von +0x198, das innerhalb des Radius +0x34 von +0x28 liegt. Rückgabe wie EAX: Ergebnis der Nachricht, bei
// fehlender Auswahl der Quotient des Zufalls, bei leerer Liste der Listenzeiger, sonst 0.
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

// Setzt die Listenknoten von p+0x184 (Werte +8, +0x18 auf 0) nach p+0x18c um, fragt über die Nachricht 0x123 den Besitzer
// ab und ruft für jedes passende Kind (Typ-Bit 0x400000 und 0x10000 gesetzt, 0x10040c8 frei, Nachricht 0x21c verneint)
// position_cluster_add_441660; danach entry_weights_4417d0. Ohne Besitzer passiert nichts.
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
