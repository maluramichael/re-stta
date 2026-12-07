// Harte Speichergrenze für das Testprogramm (HANDBUCH.md Abschnitt 18), Weiterleitung auf den gemeinsamen Code
// (common/include/re/mem_limit.h, Entscheidung 13.48). Vorgabe 4 GB je Prozess, gilt auch für gestartete Kindprozesse;
// RESTTA_TEST_MEM_MB ändert die Grenze in MB, 0 schaltet ab. Aufruf als erste Zeile von main(), nur unter _WIN32.
#pragma once
#include "re/mem_limit.h"

inline constexpr const char* kTestMemoryEnv = "RESTTA_TEST_MEM_MB";
inline constexpr unsigned long long kTestMemoryDefaultMb = 4096;

inline void limit_test_memory() {
    re::limit_memory(kTestMemoryEnv, kTestMemoryDefaultMb);
}
