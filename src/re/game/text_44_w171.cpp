// Nachbauten aus dem Adressbereich 0x440000 bis 0x44ffff (Welle 17, Paket w17_2), Beleg ghidra/dump.py <adresse>.
// Drei Listen-Vorgaben für 0x49b150 (lists_init_all): je drei Listen ab p, p+8, p+0x10 mit festen 0x20-Byte-Knoten.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

auto* const list_init = re::orig<int __cdecl(void*)>(0x53bf30);
auto* const list_push_front = re::orig<int __cdecl(void*, void*)>(0x53c0c0);
auto* const heap_alloc = re::orig<void* __cdecl(int heap, int size)>(0x532310);

int& g_main_heap = re::global<int>(0x869d3c);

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

// Drei Listen ab p, p+8, p+0x10 anlegen und mit festen Einträgen füllen (Aufrufer 0x49b150 mit self+0x1a4).
// FUNCTION: STTA 0x44b1d0
int __cdecl fn_44b1d0(void* p) {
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
    rule_node_push_front(b + 8, 0x11, 0x1a, 0x3f800000, 2);
    rule_node_push_front(b + 8, 0x12, 3, 0x3f800000, 3);
    rule_node_push_front(b + 8, 6, 3, 0x3f800000, 6);
    rule_node_push_front(b + 8, 8, 0xc, 0, 7, 1);
    rule_node_push_front(b + 8, 9, 0x19, 0, 9);
    list_init(b + 0x10);
    rule_node_push_front(b + 0x10, 0, 0x17, 0, -10);
    rule_node_push_front(b + 0x10, 0x11, 0x1a, 0x3f800000, 2);
    rule_node_push_front(b + 0x10, 0x12, 3, 0x3f800000, 3);
    rule_node_push_front(b + 0x10, 6, 3, 0x3f800000, 7);
    rule_node_push_front(b + 0x10, 8, 0xc, 0, 8);
    return rule_node_push_front(b + 0x10, 9, 0x19, 0, 9);
}
RE_HOOK(0x44b1d0, fn_44b1d0, "53 55 8b 6c 24 0c 56 57");

// Wie fn_44b1d0 mit anderen Einträgen (Aufrufer 0x49b150 mit self+0x1d4).
// FUNCTION: STTA 0x44c730
int __cdecl fn_44c730(void* p) {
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
    rule_node_push_front(b + 8, 0x11, 0x1a, 0x3f800000, 2);
    rule_node_push_front(b + 8, 6, 3, 0x40200000, 5);
    rule_node_push_front(b + 8, 8, 7, 0, 6);
    rule_node_push_front(b + 8, 8, 7, 0, 7, 1);
    rule_node_push_front(b + 8, 9, 0x19, 0, 9);
    list_init(b + 0x10);
    rule_node_push_front(b + 0x10, 0, 0x17, 0, -10);
    rule_node_push_front(b + 0x10, 0x11, 0x1a, 0x3f800000, 2);
    rule_node_push_front(b + 0x10, 6, 3, 0x3f800000, 7);
    rule_node_push_front(b + 0x10, 8, 7, 0, 8);
    return rule_node_push_front(b + 0x10, 9, 0x19, 0, 9);
}
RE_HOOK(0x44c730, fn_44c730, "53 55 8b 6c 24 0c 56 57");

// Wie fn_44b1d0 mit anderen Einträgen (Aufrufer 0x49b150 mit self+0x174).
// FUNCTION: STTA 0x44f5c0
int __cdecl fn_44f5c0(void* p) {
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
    rule_node_push_front(b + 8, 0x11, 0x1a, 0x3f800000, 2);
    rule_node_push_front(b + 8, 0x12, 3, 0x3f800000, 3);
    rule_node_push_front(b + 8, 6, 3, 0x40000000, 6);
    rule_node_push_front(b + 8, 8, 6, 0, 7, 1);
    rule_node_push_front(b + 8, 9, 0x19, 0, 9);
    list_init(b + 0x10);
    rule_node_push_front(b + 0x10, 0, 0x17, 0, -10);
    rule_node_push_front(b + 0x10, 0x11, 0x1a, 0x3f800000, 2);
    rule_node_push_front(b + 0x10, 0x12, 3, 0x3f800000, 3);
    rule_node_push_front(b + 0x10, 6, 3, 0x40000000, 7);
    rule_node_push_front(b + 0x10, 8, 6, 0, 8);
    return rule_node_push_front(b + 0x10, 9, 0x19, 0, 9);
}
RE_HOOK(0x44f5c0, fn_44f5c0, "53 55 8b 6c 24 0c 56 57");
