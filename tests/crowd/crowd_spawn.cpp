// spawn_pos_random_439940 (#3989): vom Z-Wert wird genau ein Wort kopiert, wie im Original (00439A54/69). Die frühere
// copy3(&pos[2], &base[2]) schrieb 8 Byte hinter pos[3].
#include <cstring>

#include "check.h"

namespace {

int g_copies = 0;
float g_pos_z = 0.0f;
const float g_float_55c4ac = 0.0f, g_float_55c344 = 0.0f, g_float_55c3ec = 1.0f, g_float_one = 1.0f;
void* g_node_5d20fc = nullptr;

float bitsf(int v) {
    float f;
    std::memcpy(&f, &v, sizeof f);
    return f;
}
void copy3(void* dst, const void* src) {
    ++g_copies;
    std::memcpy(dst, src, 12);
}
int crt_rand_54e0bf() {
    return 0;
}
int input_dispatch(int, int, int, int) {
    return 0;
}
double fpu_cos(double) {
    return 1.0;
}
double fpu_sin(double) {
    return 0.0;
}
void fn_49fc60(void*, int, int, int, float*, float* pos, float*, float*, int*, int*, int) {
    g_pos_z = pos[2];
}

#include "extract.h"

}  // namespace

int main() {
    uint8_t p[0x100] = {}, e[0x100] = {}, c4[0x40] = {};
    at<void*>(p, 0) = p;
    at<int>(p, 0x10) = 2;  // Basis p+0x64
    at<float>(p, 0x6c) = 7.5f;
    at<int>(p, 0x70) = 1;  // mit Gelände
    at<void*>(e, 0xc4) = c4;
    float out[3] = {};
    spawn_pos_random_439940(p, e, out);
    CHECK(g_pos_z == 7.5f);
    CHECK(g_copies == 1);  // nur die Basis, pos[2] ist ein Wert
    return g_fail;
}
