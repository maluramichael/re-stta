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
