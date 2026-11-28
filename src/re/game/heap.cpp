// Hooks des Pool-Allokators (Logik in heap.h).
#include "heap.h"

#include "re.h"

namespace {
uint32_t& g_heap_tag = re::global<uint32_t>(0x5bc1c8);  // wird in Bit 1 der Blockgröße belegter Blöcke gesetzt
}

// FUNCTION: STTA 0x532210
void* __cdecl heap_init(void* mem, uint32_t size, const char* name) {
    return re::heap::init(mem, size, name);
}
RE_HOOK(0x532210, heap_init, "8b 44 24 04 56 33 f6 3b c6");

// FUNCTION: STTA 0x5322c0
int __cdecl heap_reset(re::heap::Pool* pool) {
    re::heap::init(pool, pool->total, "_unused");
    std::memcpy(pool->magic, "xxxxxxx", 8);
    return 1;
}
RE_HOOK(0x5322c0, heap_reset, "56 8b 74 24 08 68 d8 c5 5a 00 8b 06");

// FUNCTION: STTA 0x532310
void* __cdecl heap_alloc(re::heap::Pool* pool, uint32_t size) {
    return re::heap::alloc(pool, size, g_heap_tag);
}
RE_HOOK(0x532310, heap_alloc, "8b 44 24 08 56 85 c0");

// FUNCTION: STTA 0x5323e0
void* __cdecl heap_alloc_zero(re::heap::Pool* pool, uint32_t size) {
    void* p = re::heap::alloc(pool, size, g_heap_tag);
    if (p) std::memset(p, 0, ((size + 3) >> 2) * 4);
    return p;
}
RE_HOOK(0x5323e0, heap_alloc_zero, "8b 44 24 04 56 8b 74 24 0c");

// FUNCTION: STTA 0x532420
int __cdecl heap_free(void* p) {
    return re::heap::free(p);
}
RE_HOOK(0x532420, heap_free, "8b 44 24 04 a8 03 0f 85 9b 00 00 00");

// engine_shutdown: die sechs Pools zurücksetzen (heap_reset) und ihre Zeiger nullen, Reihenfolge wie im Original.
// FUNCTION: STTA 0x532b70
void __cdecl heap_pools_free() {
    for (uint32_t addr : {0x869f10u, 0x869d34u, 0x869d3cu /* g_main_heap */, 0x869d30u /* g_event_heap */, 0x869d64u,
                          0x869d48u}) {
        auto*& pool = re::global<re::heap::Pool*>(addr);
        if (pool) {
            heap_reset(pool);
            pool = nullptr;
        }
    }
}
RE_HOOK(0x532b70, heap_pools_free, "a1 10 9f 86 00 56 33 f6 3b c6");
