// Je Spielobjekt aufgerufene Funktionen der fünf Objektphasen von game_frame. Beleg: ghidra/dump.py 0x536a90
// 0x537010 0x536c70 0x536a00 0x536b10, Beschreibung in docs/objekte.md.
#include "list.h"
#include "re.h"

#include <cstdint>
#include <cmath>
#include <cstring>

namespace {
using re::list::Node;
namespace l = re::list;

template <class T>
T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(base) + offset);
}

float& g_time_scale = re::global<float>(0x869d50);

// Unterfunktionen, Bedeutung noch offen (Namen folgen mit ihrem Nachbau)
auto* const sub_54d190 = re::orig<void __cdecl(void* target, void* node)>(0x54d190);
auto* const sub_54ce40 = re::orig<void __cdecl(void* node, float t)>(0x54ce40);
auto* const sub_5422a0 = re::orig<void __cdecl(void* node)>(0x5422a0);
auto* const heap_alloc = re::orig<void* __cdecl(void* heap, int size)>(0x532310);
uint8_t*& g_anim_table = re::global<uint8_t*>(0x869d54);  // je Animationssatz 180 Byte, +0x38: Längen je Spur
void*& g_event_heap = re::global<void*>(0x869d30);
auto* const sub_536d60 = re::orig<void __cdecl(void* node)>(0x536d60);
auto* const sub_536eb0 = re::orig<void __cdecl(void* node)>(0x536eb0);
constexpr float kPi = 3.14159274f, kTwoPi = 6.28318548f, kInvTwoPi = 0.159154937f;

// Betrag wie im Original: negiert wird, was nicht größer als 0 ist.
float fabs_like(float v) {
    return v > 0.0f ? v : -v;
}
// Winkel außerhalb (-pi, pi] um ganze Umdrehungen verschieben (Anzahl abgeschnitten wie __ftol).
void wrap_angle(float& a) {
    if (a > kPi || !(a >= -kPi)) a -= static_cast<float>(static_cast<int>(a * kInvTwoPi)) * kTwoPi;
}
auto* const sub_539000 = re::orig<void __cdecl(void* node)>(0x539000);
auto* const list_free_all = re::orig<int __cdecl(void* list)>(0x53bf50);
auto* const list_delete = re::orig<int __cdecl(void* node)>(0x53c010);
float& g_frame_seconds_avg = re::global<float>(0x5bca4c);
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
}  // namespace

// Animationsknoten (Liste mit Kindern +0xa8), rekursiv. Je Knoten: optional 0x54d190(ziel +0xe4, knoten).
// Ohne Flag +0xc Bit 9: Zeit t = aktuelle Zeit +0xd0 plus dt * Tempo +0xcc (Bit 19: angehalten, kein Zuwachs).
// Länge = Tabelle 0x869d54[satz +0x14].längen[spur +0xd8]; Bit 12: auf die Länge klemmen, sonst Schleife.
// 0x54ce40(knoten, t) mit vorübergehend gelöschtem Bit 2. Ereignisse ab +0xe0 (Liste +0xdc + spur*8), deren Zeit
// zwischen alter Zeit und t liegt (beim Umlauf: danach oder bis t), werden kopiert und an die aufgeschobene Liste
// des Ziels (+0xe4, dort +0x38, siehe object_phase_e) gehängt. Kinder bekommen dt * Tempo.
// FUNCTION: STTA 0x5366e0
void __cdecl anim_update(Node* list, float dt) {
    for (Node* it = l::first(list); it; it = l::next(list, it)) {
        auto* n = reinterpret_cast<uint8_t*>(it);
        if (at<int>(n, 0xa0)) sub_54d190(at<void*>(n, 0xe4), n);
        const uint32_t flags = at<uint32_t>(n, 0x0c);
        if (flags & 0x200) continue;
        uint8_t* set = g_anim_table + at<int>(n, 0x14) * 180;
        const float len = static_cast<float>(at<uint32_t*>(set, 0x38)[at<int>(n, 0xd8)]);
        const float cur = at<float>(n, 0xd0);
        const float step = dt * at<float>(n, 0xcc);
        float t = (flags & 0x80000) ? cur : step + cur;
        if (flags & 0x1000) {
            if (t > len) t = len;
        } else if (t >= len) {
            do t -= len;  // Länge 0 hängt hier wie im Original
            while (t >= len);
        }
        at<uint32_t>(n, 0x0c) = flags & ~4u;
        sub_54ce40(n, t);
        at<uint32_t>(n, 0x0c) = flags;
        Node* const start = at<Node*>(n, 0xe0);
        if (!(flags & 0x20000) && at<int>(n, 0x9c) && start) {
            Node* const events = reinterpret_cast<Node*>(at<uint8_t*>(n, 0xdc) + at<int>(n, 0xd8) * 8);
            for (Node* e = start;;) {
                const float when = at<float>(e, 0x8);
                const bool fire = t >= cur ? (!(when > t) && when > cur) : (when > cur || !(when > t));
                if (!fire) break;
                Node* next = l::next_wrap(events, e);
                if (auto* copy = static_cast<Node*>(heap_alloc(g_event_heap, 0x18))) {
                    std::memcpy(copy, e, 0x18);
                    l::insert_before(reinterpret_cast<Node*>(at<uint8_t*>(n, 0xe4) + 0x38), copy);
                }
                e = next;
                if (e == start) break;
            }
        }
        auto* children = &at<Node>(n, 0xa8);
        if (!l::empty(children)) anim_update(children, step);
    }
}
RE_HOOK(0x5366e0, anim_update, "8b 44 24 04 83 ec 18 53 50");

// Baum mit Kindern +0xac: je Knoten 0x5422a0(knoten), dann die Kinder (dt wird nur weitergereicht).
// FUNCTION: STTA 0x536680
void __cdecl object_tree_update(Node* list, float dt) {
    for (Node* it = l::first(list); it; it = l::next(list, it)) {
        sub_5422a0(it);
        auto* children = &at<Node>(it, 0xac);
        if (!l::empty(children)) object_tree_update(children, dt);
    }
}
RE_HOOK(0x536680, object_tree_update, "53 8b 5c 24 08 56 53 e8");

// Baum mit Kindern +0xa8: je Knoten ohne Flag +0xc Bit 8 0x54d190(obj, knoten), dann dessen Kinder.
// FUNCTION: STTA 0x536fb0
void __cdecl object_tree_notify(void* obj, Node* list) {
    for (Node* n = l::first(list); n;) {
        Node* next = l::next(list, n);
        if (!(at<uint32_t>(n, 0x0c) & 0x100)) {
            sub_54d190(obj, n);
            auto* children = &at<Node>(n, 0xa8);
            if (!l::empty(children)) object_tree_notify(obj, children);
        }
        n = next;
    }
}
RE_HOOK(0x536fb0, object_tree_notify, "55 8b 6c 24 0c 56 55 e8");

// Mittlere Frame-Dauer der letzten drei Frames in Sekunden (frame_stats_update).
// FUNCTION: STTA 0x533f10
float __cdecl frame_seconds_avg() {
    return g_frame_seconds_avg;
}
RE_HOOK(0x533f10, frame_seconds_avg, "d9 05 4c ca 5b 00");

// Sprite-Animation (Knoten aus Phase d): Position +0x38 (Bildnummer als float) um Tempo +0x3c weiterschalten, mit
// Flag +0x10 Bit 22 zeitabhängig (* mittlere Frame-Dauer * 30). Für jedes neu erreichte Bild rückt der Ausschnitt
// +0x30/+0x34 im Sprite-Blatt (Beschreibung +0x8: Start +0x10/+0x14, Grenzen +0x18/+0x1c, Schritt +0x20/+0x24,
// Bildgröße +0x28/+0x2c, Bildzahl +0x30) weiter, zeilenweise mit Rücksprung. Am Ende: mit Bit 6 Schleife (fmod),
// sonst auf die Bildzahl stehen bleiben; Bit 19 löscht dann sofort (0x539000), sonst entscheidet der Rückruf +0x58.
// __ftol schneidet ab, Vergleiche ohne Vorzeichen wie im Original.
// FUNCTION: STTA 0x536900
void __cdecl sprite_anim_step(uint8_t* n) {
    auto ftol = [](float f) { return static_cast<uint32_t>(static_cast<int64_t>(f)); };
    uint8_t* sheet = at<uint8_t*>(n, 0x08);
    uint32_t frame = ftol(at<float>(n, 0x38));
    const float add = (at<uint32_t>(n, 0x10) & 0x400000) ? frame_seconds_avg() * at<float>(n, 0x3c) * 30.0f
                                                         : at<float>(n, 0x3c);
    at<float>(n, 0x38) += add;
    uint32_t last = ftol(at<float>(n, 0x38));
    for (++frame; frame <= last; ++frame) {
        if (frame >= ftol(at<float>(sheet, 0x30))) {
            if (!(at<uint8_t>(n, 0x10) & 0x40)) {
                at<float>(n, 0x38) = at<float>(sheet, 0x30);
                if (at<uint32_t>(n, 0x10) & 0x80000) {
                    sub_539000(n);
                    return;
                }
                break;
            }
            at<float>(n, 0x38) = std::fmod(at<float>(n, 0x38), at<float>(sheet, 0x30));
            last = ftol(at<float>(n, 0x38));
            frame = 0;
            at<float>(n, 0x30) = at<float>(sheet, 0x10);
            at<float>(n, 0x34) = at<float>(sheet, 0x14);
        }
        const float x = at<float>(n, 0x30) + at<float>(sheet, 0x20);
        if (x + at<float>(sheet, 0x28) > at<float>(sheet, 0x18)) {
            const float y = at<float>(n, 0x34) + at<float>(sheet, 0x24);
            at<float>(n, 0x34) = (y + at<float>(sheet, 0x2c) > at<float>(sheet, 0x1c)) ? at<float>(sheet, 0x14) : y;
            at<float>(n, 0x30) = at<float>(sheet, 0x10);
        } else {
            at<float>(n, 0x30) = x;
        }
    }
    if (auto* done = at<int(__cdecl*)(void*, void*)>(n, 0x58)) {
        if (!done(n, at<void*>(n, 0x5c))) sub_539000(n);
    }
}
RE_HOOK(0x536900, sprite_anim_step, "53 55 56 8b 74 24 10 57");

// Eintrag aus Phase c ohne Kinder entfernen: Rückruf +0x38, Kinderliste freigeben (scheitert das, 0), gehaltene
// Daten +0x30 loslassen, Eintrag aushängen und freigeben. 1, wenn die Freigabe klappte.
// FUNCTION: STTA 0x536bb0
int __cdecl object_item_delete(uint8_t* n) {
    if (auto* fn = at<void(__cdecl*)(void*)>(n, 0x38)) fn(n);
    if (!list_free_all(n + 0x24)) return 0;
    if (int*& d = at<int*>(n, 0x30); d && --d[0] == 0) {
        heap_free(reinterpret_cast<void*>(static_cast<uintptr_t>(d[2])));
        heap_free(d);
        d = nullptr;
    }
    return list_delete(n) ? 1 : 0;
}
RE_HOOK(0x536bb0, object_item_delete, "56 8b 74 24 08 8b 46 38");

// Bewegung der Knoten aus Phase b (Liste mit Kindern +0xa8), rekursiv. Je Knoten ohne Flag +0xc Bit 8, mit
// Schritt = dt * Faktor +0x94: Geschwindigkeit +0x34 += Beschleunigung +0x40 (und +0x4c, außer Flag +0xc Bit 13),
// 0x536d60, Drehgeschwindigkeit +0x58 += +0x64, 0x536eb0. Ziel anfahren (+0xc Bit 9): Ist der Abstand zur
// Zielposition +0x84/+0x88 in x und y kleiner als ein Schritt, Position = Ziel, Geschwindigkeit x/y = 0, Flag
// +0x98 Bit 9 löschen. Zielwinkel (+0x98 Bit 10) ebenso mit +0x90 und Drehgeschwindigkeit z, Abstand über den
// kürzeren Weg (2 pi - d bei d > pi). Position +0x18 += Schritt * Geschwindigkeit, mit +0x98 Bit 11 in die Box
// +0x104..+0x118 geklemmt. Winkel +0x24 += Schritt * Drehgeschwindigkeit, auf eine Umdrehung normiert.
// Kinder bekommen dt (nicht den Schritt). float wie die FPU unter D3D7, Vergleiche wie die Sprünge des Originals.
// FUNCTION: STTA 0x537080
void __cdecl motion_update(Node* list, float dt) {
    for (Node* it = l::first(list); it; it = l::next(list, it)) {
        auto* n = reinterpret_cast<uint8_t*>(it);
        if (at<uint32_t>(n, 0x0c) & 0x100) continue;
        auto f = [n](int off) -> float& { return at<float>(n, off); };
        const float step = dt * f(0x94);
        for (int i = 0; i < 3; ++i) f(0x34 + 4 * i) = f(0x40 + 4 * i) + f(0x34 + 4 * i);
        if (!(at<uint32_t>(n, 0x0c) & 0x2000))
            for (int i = 0; i < 3; ++i) f(0x34 + 4 * i) = f(0x4c + 4 * i) + f(0x34 + 4 * i);
        sub_536d60(n);
        for (int i = 0; i < 3; ++i) f(0x58 + 4 * i) = f(0x64 + 4 * i) + f(0x58 + 4 * i);
        sub_536eb0(n);
        if (at<uint32_t>(n, 0x0c) & 0x200) {
            const float dx = fabs_like(f(0x84) - f(0x18)), dy = fabs_like(f(0x88) - f(0x1c));
            const float sx = fabs_like(step * f(0x34)), sy = fabs_like(step * f(0x38));
            if (!(dx >= sx) && !(dy >= sy)) {  // ungeordnet zählt als kleiner (FCOMP, C0)
                f(0x18) = f(0x84);
                f(0x1c) = f(0x88);
                f(0x34) = f(0x38) = 0.0f;
                at<uint32_t>(n, 0x98) &= ~0x200u;
            }
        }
        if (at<uint32_t>(n, 0x98) & 0x400) {
            float d = fabs_like(f(0x90) - f(0x2c));
            const float s = fabs_like(step * f(0x60));
            if (d > kPi) d = kTwoPi - d;
            if (!(d >= s)) {
                f(0x2c) = f(0x90);
                f(0x60) = 0.0f;
                at<uint32_t>(n, 0x98) &= ~0x400u;
            }
        }
        const bool boxed = at<uint32_t>(n, 0x98) & 0x800;
        for (int i = 0; i < 3; ++i) f(0x18 + 4 * i) = step * f(0x34 + 4 * i) + f(0x18 + 4 * i);
        if (boxed) {
            for (int i = 0; i < 3; ++i) {
                float& p = f(0x18 + 4 * i);
                if (!(p > f(0x104 + 4 * i))) p = f(0x104 + 4 * i);
                else if (!(p < f(0x110 + 4 * i))) p = f(0x110 + 4 * i);
            }
        }
        for (int i = 0; i < 3; ++i) f(0x24 + 4 * i) = step * f(0x58 + 4 * i) + f(0x24 + 4 * i);
        for (int i = 0; i < 3; ++i) wrap_angle(f(0x24 + 4 * i));
        auto* children = &at<Node>(n, 0xa8);
        if (!l::empty(children)) motion_update(children, dt);
    }
}
RE_HOOK(0x537080, motion_update, "83 ec 18 53 55 8b 6c 24 24");

// Phase a: außer bei Flag +0x68 Bit 2/3 die Teile +0x20 und +0x28 mit dt = Zeitfaktor * eigener Faktor +0x64.
// FUNCTION: STTA 0x536a90
void __cdecl object_phase_a(void* obj) {
    if (at<uint8_t>(obj, 0x68) & 0x0c) return;
    const float dt = g_time_scale * at<float>(obj, 0x64);
    anim_update(&at<Node>(obj, 0x20), dt);
    object_tree_update(&at<Node>(obj, 0x28), dt);
}
RE_HOOK(0x536a90, object_phase_a, "56 8b 74 24 08 f6 46 68 0c");

// Phase b: außer bei Flag +0x68 Bit 2/5 Teil +0x20 mit dt, danach 0x536fb0(obj, teil).
// FUNCTION: STTA 0x537010
void __cdecl object_phase_b(void* obj) {
    if (at<uint8_t>(obj, 0x68) & 0x24) return;
    const float dt = g_time_scale * at<float>(obj, 0x64);
    void* part = static_cast<uint8_t*>(obj) + 0x20;
    motion_update(reinterpret_cast<Node*>(part), dt);
    object_tree_notify(obj, reinterpret_cast<Node*>(part));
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
            object_item_delete(reinterpret_cast<uint8_t*>(n));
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
        if (at<uint8_t>(n, 0x10) & 8) sprite_anim_step(reinterpret_cast<uint8_t*>(n));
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
