// fn_48b3c0 (#3989): leerer Knotenvorrat heißt "kein Weg" (0) und aufgeräumt, statt durch 0 zu schreiben.
#include <cmath>
#include <cstring>

#include "check.h"

namespace {

void* x7_g_5b313c = nullptr;
void* x7_g_5b3140 = nullptr;
void* g_pool[4];
int g_pool_n = 0, g_merged = 0;
void* g_returned = nullptr;
void* g_open = nullptr;
uint8_t g_edge_item[0x20];
void* g_first_of = nullptr;

void* list_pop_first_28_48b190(void*) {
    return g_pool_n ? g_pool[--g_pool_n] : nullptr;
}
void* list_pop_first_18_48b2c0(void*) {
    void* r = g_open;
    g_open = nullptr;
    return r;
}
void list_push_front_at28_48b2f0(void*, void* n) {
    g_returned = n;
}
void lists_merge_bump_48af10(void*) {
    ++g_merged;
}
void sorted_insert_f20_48b250(void*, void* n) {
    g_open = n;
}
void list_clone_48ae30(void*, void*, void*) {}
void list_reinsert_by_f20_48b1e0(void*, void*) {}
void list_remove_48b310(void*, void*) {}
void list_push_back_at20_48b1c0(void*, void*) {}
double track_nearest_manhattan_48b320(void*) {
    return 1.0;
}
void* list_first(void* list) {
    return list == g_first_of ? g_edge_item : nullptr;
}
void* list_next(void*, void*) {
    return nullptr;
}
double sqrt_guarded_53c9f0(double v) {
    return std::sqrt(v);
}
void copy3(void* dst, const void* src) {
    std::memcpy(dst, src, 12);
}

#include "extract.h"

}  // namespace

int main() {
    uint8_t ctx[0x80] = {}, start[0x40] = {}, goal[0x40] = {}, other[0x40] = {}, edge[0x20] = {}, rec[0x40] = {};
    at<uint32_t>(ctx, 0x14) = 5;
    at<uint32_t>(ctx, 0x10) = 5;

    // Vorrat schon am Start leer
    CHECK(fn_48b3c0(0, ctx, start, goal, nullptr, 100, nullptr, nullptr, 0.0f) == 0);
    CHECK(g_merged == 1 && x7_g_5b313c == nullptr);

    // Vorrat erst beim ersten Nachbarn leer: der Startknoten geht zurück
    g_first_of = start;
    at<void*>(g_edge_item, 8) = edge;
    at<void*>(edge, 0xc) = start;
    at<void*>(edge, 0x10) = other;
    at<float>(other, 0x1c) = 1.0f;
    g_pool[g_pool_n++] = rec;
    g_merged = 0;
    CHECK(fn_48b3c0(0, ctx, start, goal, nullptr, 100, nullptr, nullptr, 0.0f) == 0);
    CHECK(g_returned == rec && g_merged == 1 && x7_g_5b313c == nullptr);
    return g_fail;
}
