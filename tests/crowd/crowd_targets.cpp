// targets_notify_43f190 und follow_node_437790 (#3989): nimmt die Zielgruppe niemanden auf (20 Plätze voll), läuft die
// Schleife nicht mehr endlos, und der Folgebefehl bleibt für den nächsten Takt stehen.
#include <cstring>

#include "check.h"

namespace {

int g_dispatched = 0, g_deleted = 0;
bool g_accept = false;
uint8_t g_target[0x100];

void* list_first(void*) {
    return nullptr;
}
void* list_next(void*, void*) {
    return nullptr;
}
void* send_11a_49ad60(int) {
    return g_target;
}
void array_remove_43ee40(void* p, int) {
    --at<int>(p, 0x98);
}
void* g_p = nullptr;
int input_dispatch(int, int, void*, void*) {
    if (g_accept) --at<int>(g_p, 0x98);
    // Im Original endet die Schleife nie: nach 100 Runden von außen abbrechen.
    if (++g_dispatched > 100) at<int>(g_p, 0x98) = 0;
    return 0;
}
int fn_43e730(void*, float*) {
    return 1;
}
float* fptr(void* p, int offset) {
    return reinterpret_cast<float*>(bytes_at(p, offset));
}
void delta_from_obj(void*, int, void*, int) {}
void target_stop_43e890(void*) {}
void bt_message(const char*) {}
void list_delete_wrapped_4392a0(void*) {
    ++g_deleted;
}

#include "extract.h"

}  // namespace

int main() {
    uint8_t group[0x100] = {}, t[0x100] = {}, p[0x100] = {}, parent[0x40] = {}, node[0x40] = {};
    g_p = group;
    at<int>(g_target, 0xcc) = 1;
    at<int>(group, 0x98) = 2;
    CHECK(targets_notify_43f190(group, nullptr) == 2 && g_dispatched == 1);

    g_accept = true;
    g_dispatched = 0;
    at<int>(group, 0x98) = 2;
    CHECK(targets_notify_43f190(group, nullptr) == 0 && g_dispatched == 2);

    // Stufe 4: t (mit den Zielen) wird an die Gruppe e = t+0x10 übergeben; e trägt Bit 1.
    at<int>(t, 0x10) = reinterpret_cast<int>(parent);
    at<uint8_t>(parent, 0x20) = 1;
    at<int>(parent, 0x10) = reinterpret_cast<int>(group);
    at<int>(p, 0xf8) = 4;
    g_accept = false;
    g_dispatched = 0;
    g_p = t;
    at<int>(t, 0x98) = 1;
    follow_node_437790(p, node, t);
    CHECK(g_deleted == 0 && at<int>(p, 0xf8) == 4);

    g_accept = true;
    at<int>(p, 0xf8) = 4;
    at<int>(t, 0x98) = 1;
    follow_node_437790(p, node, t);
    CHECK(g_deleted == 1);
    return g_fail;
}
