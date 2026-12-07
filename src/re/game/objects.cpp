// Je Spielobjekt aufgerufene Funktionen der fünf Objektphasen von game_frame. Beleg: ghidra/dump.py 0x536a90
// 0x537010 0x536c70 0x536a00 0x536b10, Beschreibung in docs/objekte.md.
#include "list.h"
#include "motion.h"
#include "re.h"

#include <cmath>
#include <cstdint>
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
uint8_t*& g_spw_types =
    re::global<uint8_t*>(0x869d24);  // je Art 0x60 Byte: +0x28 Knochenliste, +0x2c Breakpoint-Spuren
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const heap_alloc = re::orig<void* __cdecl(void* heap, int size)>(0x532310);
uint8_t*& g_anim_table = re::global<uint8_t*>(0x869d54);  // je Animationssatz 180 Byte, +0x38: Längen je Spur
void*& g_event_heap = re::global<void*>(0x869d30);
constexpr float kPi = 3.14159274f, kTwoPi = 6.28318548f, kInvTwoPi = 0.159154937f;

// Betrag wie im Original: negiert wird, was nicht größer als 0 ist.
float fabs_like(float v) {
    return v > 0.0f ? v : -v;
}
// Winkel außerhalb (-pi, pi] um ganze Umdrehungen verschieben (Anzahl abgeschnitten wie __ftol).
void wrap_angle(float& a) {
    if (a > kPi || !(a >= -kPi)) a -= static_cast<float>(static_cast<int>(a * kInvTwoPi)) * kTwoPi;
}
auto* const list_free_all = re::orig<int __cdecl(void* list)>(0x53bf50);
auto* const list_delete = re::orig<int __cdecl(void* node)>(0x53c010);
float& g_frame_seconds_avg = re::global<float>(0x5bca4c);
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);

// Zeit t in einem Schlüssel: seit Schlüsselbeginn prev (in), Rest bis zum Ende der Dauer dur (rest). Ist die Dauer
// schon um, zählt in ab ihrem Ende. Differenzen wie FILD + FSUB(R): exakt gerechnet, einmal auf float gerundet.
void key_offsets(float t, uint32_t prev, uint32_t dur, float& in, float& rest) {
    const float x = static_cast<float>(static_cast<double>(t) - prev);
    in = x;
    rest = 0.0f;
    if (dur == 0) return;
    if (static_cast<double>(dur) > x) {
        rest = static_cast<float>(dur - static_cast<double>(x));
        in = 0.0f;
    } else {
        in = static_cast<float>(x - static_cast<double>(dur));
    }
}
}  // namespace

// Stub im Original: gibt -1 zurück und schreibt nichts (auch nicht in die Matrix des Aufrufers).
// FUNCTION: STTA 0x534cc0
int __cdecl node_matrix(void*, int, int, int, float*, int) {
    return -1;
}
RE_HOOK(0x534cc0, node_matrix, "83 c8 ff c3 90");  // 4 Byte + Füll-NOP, Sprung passt

// Punkt v (x, y, z, 1) mal 4x4-Matrix in Zeilenform (Logik in motion.h).
// FUNCTION: STTA 0x53c760
void __cdecl vec3_transform(const float* m, const float* v, float* out) {
    re::motion::vec3_transform(m, v, out);
}
RE_HOOK(0x53c760, vec3_transform, "55 8b ec 53 8b 5d 08 8b 4d 0c");

// Tempo +0xc des Breakpoint-Slots slot setzen, wenn der Knoten existiert und slot unter der Slotzahl der Art
// (g_spw_types[art +0x14] +0x1c) liegt; dann 1, sonst 0.
// FUNCTION: STTA 0x540300
int __cdecl spw_set_slot_speed(uint8_t* n, uint32_t slot, float speed) {
    if (!n || slot >= at<uint32_t>(g_spw_types + at<int>(n, 0x14) * 0x60, 0x1c)) return 0;
    at<float>(at<uint8_t*>(n, 0xe0) + slot * 0x14, 0x0c) = speed;
    return 1;
}
RE_HOOK(0x540300, spw_set_slot_speed, "8b 4c 24 04 85 c9 75 03");

// Knoten löschen, wenn es ihn gibt: list_delete (aushängen, freigeben), sonst 0.
// FUNCTION: STTA 0x539000
int __cdecl list_delete_safe(Node* n) {
    return n ? list_delete(n) : 0;
}
RE_HOOK(0x539000, list_delete_safe, "8b 4c 24 04 33 c0 85 c9");

// Bewegungsgeschwindigkeit begrenzen (Logik in motion.h).
// FUNCTION: STTA 0x536d60
int __cdecl motion_clamp_velocity(uint8_t* n) {
    return re::motion::clamp_velocity(n);
}
RE_HOOK(0x536d60, motion_clamp_velocity, "8b 4c 24 04 56 33 f6 3b ce");

// Drehgeschwindigkeit begrenzen (Logik in motion.h).
// FUNCTION: STTA 0x536eb0
int __cdecl motion_clamp_spin(uint8_t* n) {
    return re::motion::clamp_spin(n);
}
RE_HOOK(0x536eb0, motion_clamp_spin, "8b 4c 24 04 56 33 f6 3b ce");

// Weltposition +0xb0 = Position +0x18, bei Bezug auf einen Elternknoten (+0xa0) mit dessen Matrix (0x534cc0)
// umgerechnet (0x53c760). Danach den Zeicheneintrag +0xc8 aus seiner Liste nehmen und an die Liste +0x18 des Ziels
// hängen: Knoten der Art +0x14 = 0x2ba nach vorn, alle anderen ans Ende.
// FUNCTION: STTA 0x54d190
void __cdecl anim_node_place(uint8_t* target, uint8_t* n) {
    float* const world = &at<float>(n, 0xb0);
    if (at<int>(n, 0xa0)) {
        float m[16] = {}, out[3];  // ABWEICHUNG: node_matrix füllt nichts, das Original rechnet mit Stackresten
        node_matrix(n, -1, 0, -1, m, 0);
        vec3_transform(m, &at<float>(n, 0x18), out);
        std::memcpy(world, out, sizeof out);
    } else {
        std::memcpy(world, &at<float>(n, 0x18), 3 * sizeof(float));
    }
    if (Node* e = at<Node*>(n, 0xc8)) {
        l::remove(e);
        auto* list = &at<Node>(target, 0x18);
        if (at<int>(n, 0x14) == 0x2ba)
            l::insert_after(list, e);
        else
            l::insert_before(list, e);
    }
}
RE_HOOK(0x54d190, anim_node_place, "83 ec 4c 56 8b 74 24 58");

// Animationszeit +0xd0 auf t setzen. 0, wenn kein Knoten, Flag +0xc Bit 2, t gleich der alten Zeit (oder NaN),
// t nicht kleiner als die Spurlänge oder negativ. Je Kanal (Sätze à 0x20 Byte ab +0xe8, Anzahl Satz+0x1c, Spuren
// à 0x40 Byte ab Satz+0x24): Positionsschlüssel (à 0x54 Byte, Zeit +0x48, Dauer +0x50) und Drehschlüssel (Zeiten
// +0x10, Dauern +0x0c) bis t vorspulen, vorwärts ab dem gemerkten Index (+0x0c/+0x10 des Kanals), rückwärts ab 0.
// Kanal +0x14/+0x18: Zeit im Schlüssel, +0x04/+0x08: Rest der Dauer. Danach +0xe0 = erstes Ereignis der Spur mit
// Zeit nach t (vorwärts ab dem bisherigen, sonst ab dem ersten), keins mehr: das erste der Spur.
// Zeiten sind uint32 und werden wie FILD qword exakt verglichen.
// FUNCTION: STTA 0x54ce40
int __cdecl anim_seek(uint8_t* n, float t) {
    if (!n || (at<uint8_t>(n, 0x0c) & 4)) return 0;
    const float old = at<float>(n, 0xd0);
    if (!(t < old) && !(t > old)) return 0;  // FCOMP, C3: gleich oder ungeordnet
    uint8_t* const set = g_anim_table + at<int>(n, 0x14) * 180;
    const int seq = at<int>(n, 0xd8);
    if (!(static_cast<double>(at<uint32_t*>(set, 0x38)[seq]) > t) || t < 0.0f) return 0;
    const bool forward = t - old >= 0.0f;
    at<float>(n, 0xd0) = t;
    uint8_t* const tracks = at<uint8_t*>(set, 0x24);
    const uint32_t count = at<uint32_t>(set, 0x1c);
    uint8_t* ch = at<uint8_t*>(n, 0xe8);
    for (uint32_t i = 0; i < count; ++i, ch += 0x20) {
        uint8_t* const track = tracks + at<int>(ch, 0) * 0x40;
        uint8_t* const keys = at<uint8_t*>(at<uint8_t*>(track, 0x34) + at<int*>(track, 0x38)[seq] * 8, 4);
        uint8_t* const rot = at<uint8_t*>(track, 0x30) + at<int*>(track, 0x3c)[seq] * 0x38;
        int pk = forward ? at<int>(ch, 0x0c) : 0;
        int rk = forward ? at<int>(ch, 0x10) : 0;

        uint32_t prev = pk ? at<uint32_t>(keys, pk * 0x54 - 0x0c) : 0;  // Zeit des vorigen Schlüssels
        for (uint32_t w; !(static_cast<double>(w = at<uint32_t>(keys, pk * 0x54 + 0x48)) > t); ++pk) prev = w;
        at<int>(ch, 0x0c) = pk;
        key_offsets(t, prev, at<uint32_t>(keys, pk * 0x54 + 0x50), at<float>(ch, 0x14), at<float>(ch, 0x04));

        const uint32_t* const times = at<uint32_t*>(rot, 0x10);
        prev = rk ? times[rk - 1] : 0;
        for (; !(static_cast<double>(times[rk]) > t); ++rk) prev = times[rk];
        at<int>(ch, 0x10) = rk;
        key_offsets(t, prev, at<uint32_t*>(rot, 0x0c)[rk], at<float>(ch, 0x18), at<float>(ch, 0x08));
    }
    Node* const events = reinterpret_cast<Node*>(at<uint8_t*>(n, 0xdc) + seq * 8);
    Node* e = forward ? at<Node*>(n, 0xe0) : l::first(events);
    if (e) {
        while (e && !(at<float>(e, 8) > t)) e = l::next(events, e);
        if (!e) e = l::first(events);
    }
    at<Node*>(n, 0xe0) = e;
    return 1;
}
RE_HOOK(0x54ce40, anim_seek, "83 ec 5c 55 56 8b 74 24 68");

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
        if (at<int>(n, 0xa0)) anim_node_place(at<uint8_t*>(n, 0xe4), n);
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
        anim_seek(n, t);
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

// Gleich (oder ungeordnet) wie FCOMP mit TEST AH,0x40.
static bool fcom_eq(float a, float b) {
    return !(a < b) && !(a > b);
}

float __cdecl frame_seconds_avg();

// Breakpoint-Spuren eines Knotens fortschreiben (Logtext nennt spsystem:SPW_AnimateObjects). Ohne Flag +0xc Bit 9:
// - Bit 21 (Neustart): Bit 17 und 21 löschen, Fortschritt +0xe8 = 0, je Knochen der Art (Liste g_spw_types[art +0x14]
//   +0x28: Anzahl +0, Einträge à 0x7c ab +0xc, Knochen-ID +4; Knochen à 0x4c ab +0xe4) Slot +4 = Slot +8, Bit 28
//   setzen.
// - Bit 17: Fortschritt += Zeitfaktor * Tempo +0xec, ab 1.0 auf 1.0 und Bit 21 setzen.
// - Bit 28: aktive Liste +0x168 neu aufbauen (Slots à 0x14 ab +0xe0, Bit 5 = eingereiht) aus den Slots +4/+8 der
//   Knochen mit +0x14 != 0, dann Bit 28 löschen.
// - Je aktivem Slot mit *(+4) != 0, Tempo +0xc > 0 und Bit 0: Position +8 += mittlere Frame-Dauer * 4800 * Tempo.
//   Ab Spurlänge (Art +0x2c, Spur à 0x24, Länge +0x1c): mit Bit 3 0x540300(knoten, slot, 0), Rückruf +0x120 und
//   Stillstand auf der Länge, sonst je Umlauf Länge abziehen und Rückruf +0x120. Breakpoints der Spur (Ringliste
//   +0xd4 + slot*8, nächster in +0xd8[slot], Zeit +8), die zwischen alter und neuer Position liegen (beim Umlauf
//   danach oder bis dahin, Zeit 0 bei Position 0 zählt), gehen als Kopie (0x24 Byte, Heap 0x869d30) an die
//   aufgeschobene Liste +0x38 des Ziels +0xdc.
// FUNCTION: STTA 0x5422a0
void __cdecl spw_animate_object(uint8_t* n) {
    if (at<uint32_t>(n, 0x0c) & 0x200) return;
    auto bones = [n]() { return at<uint32_t*>(g_spw_types + at<int>(n, 0x14) * 0x60, 0x28); };
    auto bone = [n, &bones](uint32_t i) {
        return at<uint8_t*>(n, 0xe4) + at<int>(reinterpret_cast<uint8_t*>(bones()[3]) + i * 0x7c, 4) * 0x4c;
    };
    if (at<uint32_t>(n, 0x0c) & 0x200000) {
        at<uint32_t>(n, 0x0c) &= ~0x220000u;
        at<uint32_t>(n, 0xe8) = 0;
        for (uint32_t i = 0; i < bones()[0]; ++i) at<int>(bone(i), 4) = at<int>(bone(i), 8);
        at<uint32_t>(n, 0x0c) |= 0x10000000;
    }
    if (at<uint32_t>(n, 0x0c) & 0x20000) {
        const float v = g_time_scale * at<float>(n, 0xec) + at<float>(n, 0xe8);
        at<float>(n, 0xe8) = v;
        if (v >= 1.0f) {
            at<uint32_t>(n, 0x0c) |= 0x200000;
            at<float>(n, 0xe8) = 1.0f;
        }
    }
    uint8_t*& active = at<uint8_t*>(n, 0x168);
    if (at<uint32_t>(n, 0x0c) & 0x10000000) {
        for (uint8_t* s = active; s; s = at<uint8_t*>(s, 0)) at<uint32_t>(s, 0x10) &= ~0x20u;
        active = nullptr;
        for (uint32_t i = 0; i < bones()[0]; ++i) {
            uint8_t* const b = bone(i);
            if (!at<int>(b, 0x14)) continue;
            for (int off : {4, 8}) {
                const int k = at<int>(b, off);
                if (k == -1) continue;
                uint8_t* const s = at<uint8_t*>(n, 0xe0) + k * 0x14;
                if (at<uint8_t>(s, 0x10) & 0x20) continue;
                at<uint8_t*>(s, 0) = active;
                active = s;
                at<uint32_t>(s, 0x10) |= 0x20;
            }
        }
        at<uint32_t>(n, 0x0c) &= ~0x10000000u;
    }
    for (uint8_t* s = active; s; s = at<uint8_t*>(s, 0)) {
        const int slot = static_cast<int>(s - at<uint8_t*>(n, 0xe0)) / 0x14;
        const float speed = at<float>(s, 0x0c);
        if (!*at<int*>(s, 4) || !(speed > 0.0f) || !(at<uint8_t>(s, 0x10) & 1)) continue;
        const float cur = at<float>(s, 8);
        uint8_t* const tracks = at<uint8_t*>(g_spw_types + at<int>(n, 0x14) * 0x60, 0x2c);
        const float len = static_cast<float>(at<uint32_t>(tracks, slot * 0x24 + 0x1c));
        float t = frame_seconds_avg() * 4800.0f * speed + cur;
        auto done = [n] { at<void(__cdecl*)(void*)>(n, 0x120)(n); };  // Zeiger bei jedem Aufruf neu lesen
        if (at<uint8_t>(s, 0x10) & 8) {
            if (t >= len) {
                t = len;
                spw_set_slot_speed(n, slot, 0.0f);
                done();
            }
        } else {
            while (t >= len) {  // Länge 0 hängt hier wie im Original
                t -= len;
                done();
            }
        }
        if (fcom_eq(t, cur)) continue;
        Node** const next = &at<Node**>(n, 0xd8)[slot];
        if (Node* const first = *next) {
            Node* const ring = reinterpret_cast<Node*>(at<uint8_t*>(n, 0xd4) + slot * 8);
            Node* e = first;
            do {
                const float w = at<float>(e, 8);
                const bool fire = !(t >= cur)  // FCOMP C0: kleiner oder ungeordnet
                                      ? (w > cur || !(w > t))
                                      : ((!(w > t) && w > cur) || (fcom_eq(w, 0.0f) && fcom_eq(cur, 0.0f)));
                if (!fire) break;
                Node* const after = l::next_wrap(ring, e);
                if (auto* copy = static_cast<Node*>(heap_alloc(g_event_heap, 0x24))) {
                    std::memcpy(copy, e, 0x24);
                    l::insert_before(reinterpret_cast<Node*>(at<uint8_t*>(n, 0xdc) + 0x38), copy);
                } else {
                    bt_log("Failure to create breakpoint memory\nin(spsystem:SPW_AnimateObjects)");
                }
                e = after;
            } while (e != first);
            *next = e;
        }
        at<float>(s, 8) = t;
    }
}
RE_HOOK(0x5422a0, spw_animate_object, "83 ec 1c 53 55 8b 6c 24 28");

// Baum mit Kindern +0xac: je Knoten spw_animate_object(knoten), dann die Kinder (dt wird nur weitergereicht).
// FUNCTION: STTA 0x536680
void __cdecl object_tree_update(Node* list, float dt) {
    for (Node* it = l::first(list); it; it = l::next(list, it)) {
        spw_animate_object(reinterpret_cast<uint8_t*>(it));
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
            anim_node_place(static_cast<uint8_t*>(obj), reinterpret_cast<uint8_t*>(n));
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
    const float add =
        (at<uint32_t>(n, 0x10) & 0x400000) ? frame_seconds_avg() * at<float>(n, 0x3c) * 30.0f : at<float>(n, 0x3c);
    at<float>(n, 0x38) += add;
    uint32_t last = ftol(at<float>(n, 0x38));
    for (++frame; frame <= last; ++frame) {
        if (frame >= ftol(at<float>(sheet, 0x30))) {
            if (!(at<uint8_t>(n, 0x10) & 0x40)) {
                at<float>(n, 0x38) = at<float>(sheet, 0x30);
                if (at<uint32_t>(n, 0x10) & 0x80000) {
                    list_delete_safe(reinterpret_cast<Node*>(n));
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
        if (!done(n, at<void*>(n, 0x5c))) list_delete_safe(reinterpret_cast<Node*>(n));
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
        motion_clamp_velocity(n);
        for (int i = 0; i < 3; ++i) f(0x58 + 4 * i) = f(0x64 + 4 * i) + f(0x58 + 4 * i);
        motion_clamp_spin(n);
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
                if (!(p > f(0x104 + 4 * i)))
                    p = f(0x104 + 4 * i);
                else if (!(p < f(0x110 + 4 * i)))
                    p = f(0x110 + 4 * i);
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
