// Je Spielobjekt aufgerufene Funktionen der fünf Objektphasen von game_frame. Beleg: ghidra/dump.py 0x536a90
// 0x537010 0x536c70 0x536a00 0x536b10, Beschreibung in docs/objekte.md.
#include "list.h"
#include "re.h"

#include <cstdint>

namespace {
using re::list::Node;
namespace l = re::list;

template <class T>
T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(base) + offset);
}

float& g_time_scale = re::global<float>(0x869d50);

// Unterfunktionen, Bedeutung noch offen (Namen folgen mit ihrem Nachbau)
auto* const sub_5366e0 = re::orig<void __cdecl(void* part, float dt)>(0x5366e0);
auto* const sub_536680 = re::orig<void __cdecl(void* part, float dt)>(0x536680);
auto* const sub_537080 = re::orig<void __cdecl(void* part, float dt)>(0x537080);
auto* const sub_536fb0 = re::orig<void __cdecl(void* obj, void* part)>(0x536fb0);
auto* const sub_536900 = re::orig<void __cdecl(void* node)>(0x536900);
auto* const sub_536bb0 = re::orig<void __cdecl(void* item)>(0x536bb0);
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
}  // namespace

// Phase a: außer bei Flag +0x68 Bit 2/3 die Teile +0x20 und +0x28 mit dt = Zeitfaktor * eigener Faktor +0x64.
// FUNCTION: STTA 0x536a90
void __cdecl object_phase_a(void* obj) {
    if (at<uint8_t>(obj, 0x68) & 0x0c) return;
    const float dt = g_time_scale * at<float>(obj, 0x64);
    sub_5366e0(static_cast<uint8_t*>(obj) + 0x20, dt);
    sub_536680(static_cast<uint8_t*>(obj) + 0x28, dt);
}
RE_HOOK(0x536a90, object_phase_a, "56 8b 74 24 08 f6 46 68 0c");

// Phase b: außer bei Flag +0x68 Bit 2/5 Teil +0x20 mit dt, danach 0x536fb0(obj, teil).
// FUNCTION: STTA 0x537010
void __cdecl object_phase_b(void* obj) {
    if (at<uint8_t>(obj, 0x68) & 0x24) return;
    const float dt = g_time_scale * at<float>(obj, 0x64);
    void* part = static_cast<uint8_t*>(obj) + 0x20;
    sub_537080(part, dt);
    sub_536fb0(obj, part);
}
RE_HOOK(0x537010, object_phase_b, "56 8b 74 24 08 f6 46 68 24");

// Phase c: Einträge der Liste +0xd8. Je Eintrag Rückruf +0x3c(eintrag), für jedes Kind der Liste +0x24 Rückruf
// +0x40(eintrag, kind). Hat der Eintrag keine Kinder (mehr), wird er mit 0x536bb0 entfernt, sonst Rückruf +0x44.
// FUNCTION: STTA 0x536c70
int __cdecl object_phase_c(void* obj) {
    auto* items = &at<Node>(obj, 0xd8);
    for (Node* n = l::first(items); n;) {
        if (auto* pre = at<void(__cdecl*)(Node*)>(n, 0x3c)) pre(n);
        auto* children = &at<Node>(n, 0x24);
        for (Node* c = l::first(children); c; c = l::next(children, c)) {
            if (auto* each = at<void(__cdecl*)(Node*, Node*)>(n, 0x40)) each(n, c);
        }
        if (l::empty(children)) {
            Node* next = l::next(items, n);
            sub_536bb0(n);
            n = next;
        } else {
            if (auto* post = at<void(__cdecl*)(Node*)>(n, 0x44)) post(n);
            n = l::next(items, n);
        }
    }
    return 1;
}
RE_HOOK(0x536c70, object_phase_c, "8b 44 24 04 55 56 8d a8 d8 00 00 00");

// Phase d: Knoten der Liste +0xd0 mit Flag +0x10 Bit 3 an 0x536900 geben (Nachfolger vorher merken).
// FUNCTION: STTA 0x536a00
void __cdecl object_phase_d(void* obj) {
    auto* list = &at<Node>(obj, 0xd0);
    for (Node* n = l::first(list); n;) {
        Node* next = l::next(list, n);
        if (at<uint8_t>(n, 0x10) & 8) sub_536900(n);
        n = next;
    }
}
RE_HOOK(0x536a00, object_phase_d, "8b 44 24 04 55 56 8d a8 d0 00 00 00");

// Phase e: aufgeschobene Aufrufe der Liste +0x38 abarbeiten. Je Knoten: Funktion +0x18, Argument +0x10, zwei Wörter
// +0x1c/+0x20 als Struktur; Knoten löschen, dann funktion(argument, &struktur).
// FUNCTION: STTA 0x536b10
void __cdecl object_phase_e(void* obj) {
    if (!obj) return;
    auto* list = &at<Node>(obj, 0x38);
    while (Node* n = l::first(list)) {
        int pair[2] = {at<int>(n, 0x1c), at<int>(n, 0x20)};
        void* arg = at<void*>(n, 0x10);
        auto* fn = at<void(__cdecl*)(void*, int*)>(n, 0x18);
        l::unlink(n);
        heap_free(n);  // wie list_delete 0x53c010
        if (fn) fn(arg, pair);
    }
}
RE_HOOK(0x536b10, object_phase_e, "8b 44 24 04 83 ec 08 85 c0");
