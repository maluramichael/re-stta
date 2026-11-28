// Ringförmige, doppelt verkettete Liste der Engine: Kopf und Knoten beginnen mit {next, prev}, eine leere Liste
// zeigt auf sich selbst. Reine Logik, getestet in tests/tests.cpp; Hooks in list.cpp.
// Beleg: ghidra/dump.py 0x53bf00 .. 0x53c1b0, Beschreibung in docs/frame.md (Abschnitt Listen).
#pragma once
#include <cstdint>

namespace re::list {

struct Node {
    Node* next;
    Node* prev;
};

inline int init(Node* l) {  // 0x53bf30 (mit Nullprüfung), 0x53bf80 (ohne)
    if (!l) return 0;
    l->next = l->prev = l;
    return 1;
}

inline Node* first(Node* l) {  // 0x53c140
    return l->next != l ? l->next : nullptr;
}

inline Node* last(Node* l) {  // 0x53c160
    return l->prev != l ? l->prev : nullptr;
}

inline bool empty(Node* l) {  // 0x53c1a0
    return l->next == l;
}

inline Node* next(Node* l, Node* n) {  // 0x53bf90
    if (!n || !l) return nullptr;
    return n->next != l ? n->next : nullptr;
}

inline Node* prev(Node* l, Node* n) {  // 0x53bfb0
    if (!n || !l) return nullptr;
    return n->prev != l ? n->prev : nullptr;
}

inline Node* next_wrap(Node* l, Node* n) {  // 0x53bfe0: nach dem letzten wieder das erste
    if (!n || !l) return nullptr;
    return n->next == l ? first(l) : n->next;
}

// n vor pos einhängen (pos = Kopf: am Ende anhängen). 0x53c0e0
inline int insert_before(Node* pos, Node* n) {
    n->next = pos;
    n->prev = pos->prev;
    pos->prev->next = n;
    pos->prev = n;
    return 1;
}

// n nach pos einhängen (pos = Kopf: vorn einfügen). 0x53c0c0
inline int insert_after(Node* pos, Node* n) {
    n->prev = pos;
    n->next = pos->next;
    pos->next->prev = n;
    pos->next = n;
    return 1;
}

inline void unlink(Node* n) {
    n->next->prev = n->prev;
    n->prev->next = n->next;
}

inline int remove(Node* n) {  // 0x53c030: aushängen und auf sich selbst zeigen lassen
    unlink(n);
    n->next = n->prev = n;
    return 1;
}

inline Node* take_first(Node* l) {  // 0x53c100: ersten aushängen (ohne Freigabe), nullptr wenn leer
    Node* n = l->next;
    if (n == l) return nullptr;
    n->next->prev = l;
    l->next = n->next;
    return n;
}

inline int count(Node* l) {  // 0x53c180
    int c = 0;
    for (Node* n = l->next; n != l; n = n->next) ++c;
    return c;
}

// Alle Knoten von src hinten an dst hängen, src ist danach leer. 0x53c1b0
inline Node* append_all(Node* dst, Node* src) {
    if (src->next == src) return dst;
    dst->prev->next = src->next;
    src->prev->next = dst;
    src->next->prev = dst->prev;
    dst->prev = src->prev;
    src->next = src->prev = src;
    return dst;
}

// Einfügen nach aufsteigendem Schlüssel (uint32 bei +8), hinter alle mit gleichem Schlüssel. 0x53c050
inline int insert_sorted(Node* l, Node* n) {
    if (!l || !n) return 0;
    auto key = [](Node* x) { return *reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(x) + 8); };
    for (Node* it = first(l); it; it = next(l, it)) {
        if (key(it) > key(n)) return insert_before(it, n);
    }
    return insert_before(l, n);
}

}  // namespace re::list
