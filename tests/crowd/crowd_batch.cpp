// batch_with_room (#3989): ein Fächer aus n Ecken braucht 3*(n-2) Indizes, das Original prüft nur n.
#include "check.h"

namespace {

int g_acquired = 0;
uint8_t* node_acquire_vertex_batch_10009950(uint8_t*, uint32_t, uint32_t) {
    ++g_acquired;
    return nullptr;
}
void features_flush_opaque_10009eb0(uint8_t*) {}

#include "extract.h"

}  // namespace

int main() {
    uint8_t batch[0x40] = {}, bucket[0x40] = {};
    at<uint32_t>(batch, 0xc) = 100;  // Platz für 100 Ecken
    at<uint32_t>(batch, 0x1c) = 4;   // und 4 Indizes
    at<void*>(bucket, 0x14) = bucket;

    CHECK(batch_with_room(bucket, batch, 3) == batch && g_acquired == 0);    // 3 Ecken, 3 Indizes
    CHECK(batch_with_room(bucket, batch, 4) == nullptr && g_acquired == 2);  // 4 Ecken, 6 Indizes: neuer Batch

    return g_fail;
}
