// Profiler-Grundlagen (Nvidia-Stand). Beleg: stta-community-patch/docs/fix-zeitmessung.md, ghidra/dump.py 0x534830.
#include "re.h"
#include "tsc.h"

#include <windows.h>
#include <intrin.h>

// Misst TSC-Ticks pro Sekunde über 10 ms Sleep. Ergebnis landet beim Aufrufer in 0x5bca68 und dient nur der
// [BTPROFILE]-Ausgabe. ABWEICHUNG vom Original: überlauffeste Rechnung (siehe tsc.h), sonst gleicher Ablauf.
// FUNCTION: STTA 0x534830
uint32_t __cdecl cpu_measure_tsc_rate() {
    LARGE_INTEGER freq, q0, q1;
    if (!QueryPerformanceFrequency(&freq)) return 0;
    QueryPerformanceCounter(&q0);
    uint64_t t0 = __rdtsc();
    Sleep(10);
    QueryPerformanceCounter(&q1);
    uint64_t t1 = __rdtsc();
    uint32_t rate = re::tsc_rate(t1 - t0, static_cast<uint64_t>(freq.QuadPart),
                                 static_cast<uint64_t>(q1.QuadPart - q0.QuadPart));
    re::log("cpu_measure_tsc_rate: QPC %lld Hz, Ergebnis %u Hz\n", freq.QuadPart, rate);
    return rate;
}
RE_HOOK(0x534830, cpu_measure_tsc_rate, "55 8b ec 83 ec 3c 8d 45 e4 50");
