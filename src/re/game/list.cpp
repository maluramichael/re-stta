// Hooks der Listenbibliothek (Logik in list.h). Funktionen mit Freigabe nutzen den Spiel-Heap.
#include "list.h"

#include "re.h"

namespace {
namespace l = re::list;
using Node = l::Node;
void*& g_list_pool = re::global<void*>(0x869f34);  // Pool für Listenköpfe
auto* const heap_alloc = re::orig<void* __cdecl(void*, int)>(0x532310);
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
}  // namespace

// Datum eines Knotens bei +8.
// FUNCTION: STTA 0x53bf00
void* __cdecl list_node_data(Node* n) {
    return *reinterpret_cast<void**>(reinterpret_cast<uint8_t*>(n) + 8);
}
RE_HOOK(0x53bf00, list_node_data, "8b 44 24 04 8b 40 08 c3");

// Neuen leeren Listenkopf aus dem Listen-Pool.
// FUNCTION: STTA 0x53bf10
Node* __cdecl list_create() {
    auto* h = static_cast<Node*>(heap_alloc(g_list_pool, 8));
    if (h) h->next = h->prev = h;
    return h;
}
RE_HOOK(0x53bf10, list_create, "a1 34 9f 86 00 6a 08 50");

// FUNCTION: STTA 0x53bf30
int __cdecl list_init(Node* h) {
    return l::init(h);
}
RE_HOOK(0x53bf30, list_init, "8b 44 24 04 85 c0 74 0b");

// Alle Knoten freigeben (Abbruch, wenn eine Freigabe scheitert), Kopf leeren. Rückgabe: Ergebnis der letzten
// Freigabe, 1 bei leerer Liste (0x536bb0 wertet das aus).
// FUNCTION: STTA 0x53bf50
int __cdecl list_free_all(Node* h) {
    int ok = 1;
    for (Node* n = h->next; n != h && ok == 1;) {
        Node* nx = n->next;
        ok = heap_free(n);
        n = nx;
    }
    h->next = h->prev = h;
    return ok;
}
RE_HOOK(0x53bf50, list_free_all, "56 57 8b 7c 24 0c b8 01 00 00 00");

// FUNCTION: STTA 0x53bf80
int __cdecl list_init_unchecked(Node* h) {
    h->next = h->prev = h;
    return 1;
}
RE_HOOK(0x53bf80, list_init_unchecked, "8b 44 24 04 89 00 89 40 04");

// FUNCTION: STTA 0x53bf90
Node* __cdecl list_next(Node* h, Node* n) {
    return l::next(h, n);
}
RE_HOOK(0x53bf90, list_next, "8b 44 24 08 85 c0 74 15");

// FUNCTION: STTA 0x53bfb0
Node* __cdecl list_prev(Node* h, Node* n) {
    return l::prev(h, n);
}
RE_HOOK(0x53bfb0, list_prev, "8b 44 24 08 85 c0 74 16");

// FUNCTION: STTA 0x53bfe0
Node* __cdecl list_next_wrap(Node* h, Node* n) {
    return l::next_wrap(h, n);
}
RE_HOOK(0x53bfe0, list_next_wrap, "8b 44 24 08 85 c0 74 18");

// Aushängen und freigeben, Rückgabe von heap_free.
// FUNCTION: STTA 0x53c010
int __cdecl list_delete(Node* n) {
    l::unlink(n);
    return heap_free(n);
}
RE_HOOK(0x53c010, list_delete, "8b 44 24 04 50 8b 08 8b 50 04");

// FUNCTION: STTA 0x53c030
int __cdecl list_remove(Node* n) {
    return l::remove(n);
}
RE_HOOK(0x53c030, list_remove, "8b 44 24 04 8b 08 8b 50 04");

// FUNCTION: STTA 0x53c050
int __cdecl list_insert_sorted(Node* h, Node* n) {
    return l::insert_sorted(h, n);
}
RE_HOOK(0x53c050, list_insert_sorted, "56 8b 74 24 08 33 c0 57");

// FUNCTION: STTA 0x53c0c0
int __cdecl list_push_front(Node* pos, Node* n) {
    return l::insert_after(pos, n);
}
RE_HOOK(0x53c0c0, list_push_front, "8b 44 24 04 8b 4c 24 08");

// FUNCTION: STTA 0x53c0e0
int __cdecl list_push_back(Node* pos, Node* n) {
    return l::insert_before(pos, n);
}
RE_HOOK(0x53c0e0, list_push_back, "8b 4c 24 08 8b 44 24 04");

// FUNCTION: STTA 0x53c100
Node* __cdecl list_take_first(Node* h) {
    return l::take_first(h);
}
RE_HOOK(0x53c100, list_take_first, "8b 4c 24 04 8b 01 3b c1 74 0a");

// Ersten aushängen und freigeben; Rückgabe von heap_free, 0 wenn leer.
// FUNCTION: STTA 0x53c120
int __cdecl list_pop_front(Node* h) {
    Node* n = l::take_first(h);
    return n ? heap_free(n) : 0;
}
RE_HOOK(0x53c120, list_pop_front, "8b 4c 24 04 8b 01 3b c1 74 13");

// FUNCTION: STTA 0x53c140
Node* __cdecl list_first(Node* h) {
    return l::first(h);
}
RE_HOOK(0x53c140, list_first, "8b 54 24 04 8b 0a 8b c1");

// FUNCTION: STTA 0x53c160
Node* __cdecl list_last(Node* h) {
    return l::last(h);
}
RE_HOOK(0x53c160, list_last, "8b 54 24 04 8b 4a 04 8b c1");

// FUNCTION: STTA 0x53c180
int __cdecl list_count(Node* h) {
    return l::count(h);
}
RE_HOOK(0x53c180, list_count, "8b 54 24 04 33 c0 8b 0a");

// FUNCTION: STTA 0x53c1a0
int __cdecl list_is_empty(Node* h) {
    return l::empty(h);
}
RE_HOOK(0x53c1a0, list_is_empty, "8b 44 24 04 33 c9 39 00");

// FUNCTION: STTA 0x53c1b0
Node* __cdecl list_append_all(Node* dst, Node* src) {
    return l::append_all(dst, src);
}
RE_HOOK(0x53c1b0, list_append_all, "8b 4c 24 08 8b 11 3b d1 74 24");
