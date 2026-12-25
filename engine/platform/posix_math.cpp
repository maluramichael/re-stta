// The float math functions of Linux, computed like the 32-bit Windows build computes them: in double, then rounded.
// The MSVC x86 headers define sinf, atan2f, powf and the others as (float)sin((double)x) and so on, glibc has float
// routines of its own that round the last bit differently. One bit in a unit's yaw is enough for a fight with the same
// seed to run differently (RST-6051: C1M7, first difference before the first tick). Defining the symbols here replaces
// those of libm for the whole program; sincosf is what GCC and Clang call for a sin and cos of the same angle.
// ponytail: Linux only. macOS also needs __sincosf_stret and -ffp-contract=off, and a Mac to check it.
// No <cmath>: its declarations of these functions differ per C library. __builtin_sin and co. call the double version.
#ifdef __linux__

extern "C" {

float sinf(float x) noexcept {
    return static_cast<float>(__builtin_sin(x));
}
float cosf(float x) noexcept {
    return static_cast<float>(__builtin_cos(x));
}
float tanf(float x) noexcept {
    return static_cast<float>(__builtin_tan(x));
}
float asinf(float x) noexcept {
    return static_cast<float>(__builtin_asin(x));
}
float acosf(float x) noexcept {
    return static_cast<float>(__builtin_acos(x));
}
float atanf(float x) noexcept {
    return static_cast<float>(__builtin_atan(x));
}
float atan2f(float y, float x) noexcept {
    return static_cast<float>(__builtin_atan2(y, x));
}
float expf(float x) noexcept {
    return static_cast<float>(__builtin_exp(x));
}
float logf(float x) noexcept {
    return static_cast<float>(__builtin_log(x));
}
float log10f(float x) noexcept {
    return static_cast<float>(__builtin_log10(x));
}
float powf(float x, float y) noexcept {
    return static_cast<float>(__builtin_pow(x, y));
}

void sincosf(float x, float* s, float* c) noexcept {
    *s = static_cast<float>(__builtin_sin(x));
    *c = static_cast<float>(__builtin_cos(x));
}

}  // extern "C"

#endif
