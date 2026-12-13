// node_acquire_vertex_batch_10009950 (#3989): lässt sich der frische Puffer nicht sperren, wird er freigegeben und es
// gibt 0 (batch_with_room leert dann und versucht es erneut). Im Original wird in den ungesperrten Puffer geschrieben.
#include <initializer_list>

#include "check.h"

namespace {

int g_released = 0, g_freed = 0, g_linked = 0;
bool g_free_list = false, g_lock_ok = false;
uint8_t g_batch[0x40], g_cached[0x40];

uint32_t* p32(uint32_t v) {
    return reinterpret_cast<uint32_t*>(static_cast<uintptr_t>(v));
}
uint32_t u32(const void* p) {
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p));
}
auto list_is_empty_10015ff0() {
    return +[](uint32_t*) -> int { return g_free_list ? 0 : 1; };
}
auto list_first_10015fd0() {
    return +[](uint32_t*) -> uint32_t { return u32(g_cached); };
}
auto list_unlink_10015f00() {
    return +[](uint32_t*) -> int { return 0; };
}
auto list_push_back_10015ec0() {
    return +[](uint32_t*, uint32_t*) -> uint32_t { return ++g_linked, 1u; };
}
int vertex_buffer_lock_10009280(void* p, int) {
    return p && g_lock_ok ? 1 : 0;
}
uint8_t* vertex_batch_create_100091d0(uint8_t*, uint32_t, uint32_t) {
    return g_batch;
}
void vertex_buffer_unlock_100092e0(void*) {}
uint32_t vertex_buffer_release_10009160(void*) {
    return ++g_released;
}
int object_free_with_buffer2c_100088f0(uint32_t, uint8_t*) {
    return ++g_freed;
}
using FeatureCb2 = void (*)(uint8_t*, uint32_t);
uint16_t& g_100b9fd8() {
    static uint16_t v = 0;
    return v;
}

#include "extract.h"

}  // namespace

int main() {
    uint8_t node[0x40] = {}, type[0x40] = {}, owner[0x140] = {};
    at<void*>(node, 0x14) = type;
    at<void*>(type, 0x3c) = owner;
    for (const bool free_list : {false, true}) {
        g_free_list = free_list;
        g_released = g_freed = g_linked = 0;
        g_lock_ok = false;
        CHECK(node_acquire_vertex_batch_10009950(node, 1000, 3000) == nullptr);
        CHECK(g_released == 1 && g_freed == 1 && g_linked == 0 && at<uint32_t>(node, 0x10) == 0);
    }
    g_free_list = false;
    g_lock_ok = true;
    CHECK(node_acquire_vertex_batch_10009950(node, 1000, 3000) == g_batch && g_linked == 2);
    return g_fail;
}
