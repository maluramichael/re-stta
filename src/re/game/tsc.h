// Reine Rechenlogik der CPU-Taktmessung, getrennt vom Hook, damit sie testbar ist (tests/tests.cpp).
#pragma once
#include <cstdint>

namespace re {

// TSC-Ticks pro Sekunde aus TSC-Differenz, QPC-Frequenz und QPC-Differenz. 0, wenn nicht messbar,
// höchstens 0xFFFFFFFF. Das Original (0x534830) rechnet imul/div in 32 Bit und stürzt mit c0000095 ab,
// wenn die QPC-Frequenz über 2^31 liegt (Windows XP mit TSC als QPC) oder der Takt über 4,29 GHz.
inline uint32_t tsc_rate(uint64_t tsc_delta, uint64_t qpc_freq, uint64_t qpc_delta) {
    if (qpc_delta == 0 || qpc_freq == 0) return 0;
    // tsc_delta * qpc_freq / qpc_delta ohne 64-Bit-Überlauf: in Ganzteil und Rest zerlegen.
    uint64_t whole = tsc_delta / qpc_delta;
    uint64_t rest = tsc_delta % qpc_delta;
    if (whole != 0 && qpc_freq > UINT64_MAX / whole) return 0xFFFFFFFFu;
    uint64_t result = whole * qpc_freq;
    // rest < qpc_delta; rest * qpc_freq kann überlaufen, dann über double (Genauigkeit reicht für MHz).
    uint64_t part = (qpc_freq != 0 && rest > UINT64_MAX / qpc_freq)
                        ? static_cast<uint64_t>(static_cast<double>(rest) * static_cast<double>(qpc_freq) /
                                                static_cast<double>(qpc_delta))
                        : rest * qpc_freq / qpc_delta;
    result += part;
    return result > 0xFFFFFFFFu ? 0xFFFFFFFFu : static_cast<uint32_t>(result);
}

}  // namespace re
