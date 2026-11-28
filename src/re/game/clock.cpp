// Kleine Blattfunktionen rund um Zeit, Zeitgeber und Engine-Start (#3167). Beleg: ghidra/dump.py <adresse>,
// Beschreibung in docs/frame.md, Abschnitt Blattfunktionen.
#include "re.h"

#include <windows.h>
#include <mmsystem.h>

#include <cstdint>
#include <cstring>

namespace {
uint32_t& g_time_total_lo = re::global<uint32_t>(0x869f4c);  // aufsummierte Zeit, 64 Bit (lo/hi), siehe frame.cpp
uint32_t& g_time_total_hi = re::global<uint32_t>(0x869f40);
int& g_fps_frames_last = re::global<int>(0x5bc82c);
uint32_t& g_profile_start_ms = re::global<uint32_t>(0x5bca64);
uint32_t& g_profile_last_ms = re::global<uint32_t>(0x5bca6c);
auto* const frame_stats_update = re::orig<void __cdecl()>(0x533d10);
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
auto* const list_delete = re::orig<int __cdecl(void* node)>(0x53c010);
}  // namespace

// Leere Funktion (nur ret), aus game_frame, game_shutdown, engine_shutdown und drei weiteren gerufen.
// FUNCTION: STTA 0x53f5c0
void __cdecl engine_noop() {}
RE_HOOK(0x53f5c0, engine_noop, "c3 90 90 90 90");  // 1 Byte + Füll-NOPs bis 0x53f5d0

// Gibt immer 1 zurück; engine_init und game_init prüfen das wie einen Erfolg.
// FUNCTION: STTA 0x5383d0
int __cdecl always_true() {
    return 1;
}
RE_HOOK(0x5383d0, always_true, "b8 01 00 00 00 c3");

// timeGetTime.
// FUNCTION: STTA 0x531b70
DWORD __cdecl time_ticks() {
    return timeGetTime();
}
RE_HOOK(0x531b70, time_ticks, "51 ff 15 30 c2 55 00");

// Liefert 0x5bc82c (in frame_stats_update geschrieben, Aufrufer timers_update nutzt es als Zeitstempel).
// FUNCTION: STTA 0x533ef0
int __cdecl time_now() {
    return g_fps_frames_last;
}
RE_HOOK(0x533ef0, time_now, "a1 2c c8 5b 00 c3");

// Aufsummierte Zeit als 64 Bit, aber mit vertauschten Hälften: EAX = hohes Wort (0x869f40), EDX = niedriges
// (0x869f4c). So im Original; die Gegenstelle ist time_diff_hi.
// FUNCTION: STTA 0x5374a0
uint64_t __cdecl time_total_swapped() {
    return (static_cast<uint64_t>(g_time_total_lo) << 32) | g_time_total_hi;
}
RE_HOOK(0x5374a0, time_total_swapped, "8b 15 4c 9f 86 00");

// Differenz zweier Werte aus time_total_swapped (je zwei Wörter: erst EAX, dann EDX): b.eax - a.eax, minus 1,
// wenn b.edx - a.edx ohne Vorzeichen überläuft.
// FUNCTION: STTA 0x5374b0
uint32_t __cdecl time_diff_hi(uint32_t a_eax, uint32_t a_edx, uint32_t b_eax, uint32_t b_edx) {
    return b_eax - a_eax - (b_edx - a_edx > b_edx ? 1 : 0);
}
RE_HOOK(0x5374b0, time_diff_hi, "8b 4c 24 10 8b 44 24 08");

// frame_stats_update 100-mal, damit die gemittelten Bildzeiten nach dem Start gefüllt sind.
// FUNCTION: STTA 0x533f50
void __cdecl frame_stats_warmup() {
    for (int i = 0; i < 100; ++i) frame_stats_update();
}
RE_HOOK(0x533f50, frame_stats_warmup, "56 be 64 00 00 00 e8");

// Start- und letzten Checkpoint-Zeitpunkt des Profilers auf jetzt setzen.
// FUNCTION: STTA 0x534bf0
void __cdecl profile_clock_reset() {
    g_profile_start_ms = g_profile_last_ms = timeGetTime();
}
RE_HOOK(0x534bf0, profile_clock_reset, "ff 15 30 c2 55 00");

// Namen (höchstens 32 Zeichen, strncpy) der Phase index eines Systems setzen: system + 0x108 + index * 0xe0.
// FUNCTION: STTA 0x534bc0
void __cdecl system_set_phase_name(uint8_t* system, int index, const char* name) {
#pragma warning(suppress : 4996)  // strncpy_s füllt nicht mit Nullen auf, das Original schon
    std::strncpy(reinterpret_cast<char*>(system + 0x108 + index * 0xe0), name, 0x20);
}
RE_HOOK(0x534bc0, system_set_phase_name, "8b 44 24 0c 6a 20 50");

// Zeitgeber freigeben: gehaltene Daten +0xc loslassen (Referenzzähler +0, Puffer +8), dann list_delete.
// 0 ohne Zeitgeber.
// FUNCTION: STTA 0x537560
int __cdecl timer_delete(void* timer) {
    if (!timer) return 0;
    auto*& d = *reinterpret_cast<int**>(static_cast<uint8_t*>(timer) + 0xc);
    if (d && --d[0] == 0) {
        heap_free(reinterpret_cast<void*>(static_cast<uintptr_t>(d[2])));
        heap_free(d);
        d = nullptr;
    }
    return list_delete(timer);
}
RE_HOOK(0x537560, timer_delete, "56 8b 74 24 08 33 c0");
