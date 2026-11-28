// Pool-Allokator der Engine ("#MB_uID"-Pools, z.B. SPW_ObjsMem). Reine Logik ohne Spielabhängigkeit, damit
// tests/tests.cpp ihn auf einem lokalen Puffer prüfen kann. Hooks in heap.cpp. Beleg: ghidra/dump.py 0x532210
// 0x5322c0 0x532310 0x5323e0 0x532420 0x532870, Beschreibung in docs/grundbibliothek.md.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace re::heap {

// Kopf jedes Blocks, Nutzdaten folgen direkt dahinter (+0x10).
struct Block {
    void* next;         // +0x0 frei: nächster freier Block; belegt: besitzender Pool
    uint32_t size;      // +0x4 Größe der Nutzdaten (Vielfaches von 4) | Bit 0 belegt | Bit 1 Kennung (g_heap_tag)
    Block* prev;        // +0x8 vorheriger freier Block, nullptr am Listenanfang
    Block* prev_block;  // +0xc physisch vorheriger Block, nullptr am Poolanfang
};
static_assert(sizeof(Block) == 0x10);

struct Pool {
    uint32_t total;   // +0x00 Größe ab Poolanfang (4-Byte-ausgerichtet)
    Pool* self;       // +0x04
    uint32_t total2;  // +0x08 wie total
    Block* free;      // +0x0c Kopf der Freiliste
    char magic[8];    // +0x10 "#MB_uID", nach reset "xxxxxxx"
    char name[0x30];  // +0x18 Poolname, z.B. "SPW_ObjsMem"
    Block first;      // +0x48 erster Block; am Ende des Pools ein belegter Abschlussblock der Größe 0
};
static_assert(sizeof(Pool) == 0x58);
static_assert(offsetof(Pool, first) == 0x48);

inline Block* at(void* p, uint32_t bytes) {
    return reinterpret_cast<Block*>(reinterpret_cast<uint8_t*>(p) + bytes);
}

// Original 0x532210. Legt im Speicher [mem, mem+size) einen Pool an, nullptr wenn kein Platz.
inline Pool* init(void* mem, uint32_t size, const char* name) {
    if (!mem || !size) return nullptr;
    auto start = (reinterpret_cast<uintptr_t>(mem) + 3) & ~uintptr_t{3};
    auto end = (reinterpret_cast<uintptr_t>(mem) + size) & ~uintptr_t{3};
    auto total = static_cast<uint32_t>(end - start);
    if (!total) return nullptr;
    auto* pool = reinterpret_cast<Pool*>(start);
    pool->total = total;
    pool->free = &pool->first;
    pool->first.next = nullptr;
    pool->first.prev = nullptr;
    pool->first.prev_block = nullptr;
    pool->first.size = total - 0x68;
    Block* end_block = at(pool, total - 0x10);
    end_block->next = nullptr;
    end_block->prev = nullptr;
    end_block->prev_block = nullptr;
    end_block->size = 1;
    pool->self = pool;
    pool->total2 = total;
    std::memcpy(pool->magic, "#MB_uID", 8);
    std::memcpy(pool->name, name, std::strlen(name) + 1);  // wie im Original ohne Längenprüfung
    return pool;
}

inline void unlink(Pool* pool, Block* b) {
    if (!b->prev) {
        pool->free = static_cast<Block*>(b->next);
    } else {
        b->prev->next = b->next;
    }
    if (b->next) static_cast<Block*>(b->next)->prev = b->prev;
}

inline void push_free(Pool* pool, Block* b) {
    b->next = pool->free;
    if (pool->free) pool->free->prev = b;
    b->prev = nullptr;
    pool->free = b;
}

// Original 0x532310. First Fit; teilt den Block, wenn mehr als ein Kopf übrig bleibt.
inline void* alloc(Pool* pool, uint32_t size, uint32_t tag) {
    if (!size) return nullptr;
    uint32_t need = (size + 3) & ~3u;
    uint32_t split = need + 0x10;
    for (Block* b = pool->free; b; b = static_cast<Block*>(b->next)) {
        if (need > b->size) continue;
        unlink(pool, b);
        b->next = pool;
        if (split < b->size) {
            Block* rest = at(b, split);
            rest->size = b->size - split;
            b->size = tag | need | 1;
            rest->prev_block = b;
            push_free(pool, rest);
            at(rest, rest->size + 0x10)->prev_block = rest;
        } else {
            b->size |= tag | 1;
        }
        return at(b, 0x10);
    }
    return nullptr;
}

// Original 0x532420. Verschmilzt mit freien Nachbarn. 0 bei nullptr oder nicht ausgerichtetem Zeiger.
inline int free(void* p) {
    auto addr = reinterpret_cast<uintptr_t>(p);
    if ((addr & 3) || !addr) return 0;
    Block* b = at(p, static_cast<uint32_t>(-0x10));
    auto* pool = static_cast<Pool*>(b->next);
    Block* before = b->prev_block;
    b->size &= ~3u;
    Block* after = at(b, b->size + 0x10);
    bool merged = false;
    if (before && !(before->size & 1)) {
        merged = true;
        before->size += 0x10 + b->size;
        after->prev_block = before;
        b = before;
    }
    if (!(after->size & 1)) {
        unlink(pool, after);
        b->size += after->size + 0x10;
        at(after, after->size + 0x10)->prev_block = b;
    }
    if (!merged) {
        b->prev = nullptr;
        b->next = pool->free;
        if (pool->free) pool->free->prev = b;
        pool->free = b;
    }
    return 1;
}

}  // namespace re::heap
