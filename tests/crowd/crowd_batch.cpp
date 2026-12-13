// batch_with_room und asm_1000c410 (#3989): ein Fächer aus n Ecken braucht 3*(n-2) Indizes, das Original prüft nur n.
#include "check.h"

namespace {

int g_acquired = 0;
uint8_t* node_acquire_vertex_batch_10009950(uint8_t*, uint32_t, uint32_t) {
    ++g_acquired;
    return nullptr;
}
void features_flush_opaque_10009eb0(uint8_t*) {}

// Das Asm ruft über Zeiger (va_*): Zuschneiden liefert g_corners Ecken, neue Batches gibt es nicht.
int g_corners = 4;
uint8_t g_vertex[0x40];
void* g_vertices[16];
void* __cdecl clip(void*, int, uint32_t* count, uint32_t, int) {
    *count = static_cast<uint32_t>(g_corners);
    return g_vertices;
}
void* __cdecl no_batch(void*, int, int) {
    ++g_acquired;
    return nullptr;
}
void __cdecl no_flush(void*) {}
uint32_t va_10001b40, va_10009950, va_10009eb0, va_100231b0, va_100231c0, va_10039fb4, va_100b9fe4, va_100b9fec,
    va_100b9ff0, va_100b9ff4, va_100b9ff8, va_100baa94, va_100baa98, va_100baa9c, va_100baaa0, va_100baae4,
    va_100baae8;

#include "extract.h"

uint32_t addr(const void* p) {
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p));
}

}  // namespace

int main() {
    uint8_t batch[0x40] = {}, bucket[0x40] = {};
    at<uint32_t>(batch, 0xc) = 100;  // Platz für 100 Ecken
    at<uint32_t>(batch, 0x1c) = 4;   // und 4 Indizes
    at<void*>(bucket, 0x14) = bucket;

    CHECK(batch_with_room(bucket, batch, 3) == batch && g_acquired == 0);  // 3 Ecken, 3 Indizes
    CHECK(batch_with_room(bucket, batch, 4) == nullptr && g_acquired == 2);  // 4 Ecken, 6 Indizes: neuer Batch

    static uint8_t device[0x200], types[0x40], buckets[0x20], tri[0x40], out_vertices[0x400];
    uint32_t dev_ptr = addr(device), vertex_ptr = addr(g_vertex);
    for (void*& v : g_vertices) v = reinterpret_cast<void*>(vertex_ptr);
    at<void*>(device, 0x160) = types;
    at<void*>(types, 0x2c) = buckets;
    at<void*>(buckets, 0x10) = batch;
    at<void*>(buckets, 0x14) = buckets;
    at<void*>(batch, 0x18) = out_vertices;
    tri[0x10] = 1;  // ohne Rückseitentest
    va_100b9fe4 = addr(&dev_ptr);
    va_10001b40 = addr(reinterpret_cast<void*>(&clip));
    va_10009950 = addr(reinterpret_cast<void*>(&no_batch));
    va_10009eb0 = addr(reinterpret_cast<void*>(&no_flush));
    g_acquired = 0;
    asm_1000c410(tri, 0);
    CHECK(g_acquired == 2);
    return g_fail;
}
