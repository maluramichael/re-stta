// Gemeinsames der Horden-Tests: CHECK und der Zugriff, den die Nachbauten "at" nennen.
#pragma once
#include <cstdint>
#include <cstdio>

inline int g_fail = 0;
#define CHECK(c)                                                       \
    do {                                                               \
        if (!(c)) {                                                    \
            std::printf("FEHLER %s:%d: %s\n", __FILE__, __LINE__, #c); \
            ++g_fail;                                                  \
        }                                                              \
    } while (0)

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

inline uint8_t* bytes_at(void* p, int offset) {
    return static_cast<uint8_t*>(p) + offset;
}
