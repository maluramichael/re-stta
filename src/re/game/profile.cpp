// Profiler-Grundlagen (Nvidia-Stand). Beleg: stta-community-patch/docs/fix-zeitmessung.md, ghidra/dump.py 0x534830 0x534800 0x5348c0.
#include "re.h"
#include "tsc.h"

#include <windows.h>
#include <intrin.h>

#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstring>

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

namespace {
// Zeitmesser des Profilers (0xe0 Byte, ab system+0x28 der Frame-Messer, ab system+0x108 die Slots)
struct ProfileTimer {
    uint8_t pad[0x24];
    int running;          // +0x24
    int index;            // +0x28 Ringposition 0..9
    uint8_t pad2[4];
    uint64_t start[10];   // +0x30
    uint64_t stop[10];    // +0x80
    uint32_t last;        // +0xd0 Ticks der letzten Messung (niedriges Wort)
    uint32_t average;     // +0xd4
    float ms;             // +0xd8 Ticks * 100 / TSC-Rate
    float share;          // +0xdc Ticks * 100 / Frame-Ticks
};
static_assert(offsetof(ProfileTimer, start) == 0x30 && offsetof(ProfileTimer, last) == 0xd0 &&
              sizeof(ProfileTimer) == 0xe0);
uint32_t& g_tsc_rate = re::global<uint32_t>(0x5bca68);

ProfileTimer* frame_timer(uint8_t* system) {
    return reinterpret_cast<ProfileTimer*>(system + 0x28);
}
ProfileTimer* slot_timer(uint8_t* system, int i) {
    return reinterpret_cast<ProfileTimer*>(system + 0x108 + i * 0xe0);
}
}  // namespace

// FUNCTION: STTA 0x534930
void __cdecl profile_start(ProfileTimer* t) {
    t->start[t->index] = __rdtsc();
    t->running = 1;
}
RE_HOOK(0x534930, profile_start, "55 8b ec 83 ec 08 0f 31");

// FUNCTION: STTA 0x5349d0
void __cdecl profile_measure(ProfileTimer* t) {
    t->last = static_cast<uint32_t>(t->stop[t->index] - t->start[t->index]);
}
RE_HOOK(0x5349d0, profile_measure, "55 8b ec 83 ec 18 8b 4d 08");

// Soll wohl über die 10 Messungen mitteln, addiert aber zehnmal die letzte (Originalfehler, nachgebildet):
// Ergebnis = letzte Messung.
// FUNCTION: STTA 0x534a20
void __cdecl profile_average(ProfileTimer* t) {
    uint64_t sum = 0;
    for (int i = 0; i < 10; ++i) sum += t->last;
    t->average = static_cast<uint32_t>(sum / 10);
}
RE_HOOK(0x534a20, profile_average, "55 8b ec 83 ec 10 33 c0 56");

// FUNCTION: STTA 0x534960
void __cdecl profile_stop(ProfileTimer* t) {
    t->stop[t->index] = __rdtsc();
    profile_measure(t);
    profile_average(t);
    if (++t->index == 10) t->index = 0;
    t->running = 0;
}
RE_HOOK(0x534960, profile_stop, "55 8b ec 83 ec 08 56 0f 31");

// FUNCTION: STTA 0x534ae0
void __cdecl profile_frame_begin(uint8_t* system) {
    profile_start(frame_timer(system));
}
RE_HOOK(0x534ae0, profile_frame_begin, "8b 44 24 04 83 c0 28 50");

namespace {
// Rechnung wie die x87-FPU unter D3D7 (24 Bit): Produkt Ticks * 100 einmal auf float gerundet, Quotient ebenso.
// Über double, weil (float)ticks schon vor dem Produkt runden würde.
void profile_rates(ProfileTimer* t, uint32_t frame_ticks) {
    const double scaled = static_cast<float>(static_cast<double>(static_cast<int>(t->average)) * 100.0);
    t->ms = static_cast<float>(scaled / static_cast<double>(g_tsc_rate));
    t->share = static_cast<float>(scaled / static_cast<double>(static_cast<int>(frame_ticks)));
}
}  // namespace

// Frame-Ende: laufende Slots stoppen, Frame-Messer stoppen, je Messer Anteil an TSC-Rate und Frame berechnen.
// FUNCTION: STTA 0x534af0
void __cdecl profile_frame_end(uint8_t* system) {
    const int slots = *reinterpret_cast<int*>(system + 0x24);
    for (int i = 0; i < slots; ++i)
        if (slot_timer(system, i)->running == 1) profile_stop(slot_timer(system, i));
    ProfileTimer* f = frame_timer(system);
    profile_stop(f);
    profile_rates(f, f->average);
    for (int i = 0; i < slots; ++i) profile_rates(slot_timer(system, i), f->average);
}
RE_HOOK(0x534af0, profile_frame_end, "83 ec 08 53 55 56 8b 74 24 18");

namespace {
uint32_t& g_profile_start_ms = re::global<uint32_t>(0x5bca64);  // Bezug für die Gesamtzeit
uint32_t& g_profile_last_ms = re::global<uint32_t>(0x5bca6c);   // letzter Checkpoint
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const crt_vsnprintf = re::orig<int __cdecl(char*, size_t, const char*, va_list)>(0x54e45b);
}  // namespace

// Zeitmarke im Log: Text (printf-Format) mit Gesamtzeit und Zeit seit der letzten Marke in Sekunden und deren
// Anteil in Prozent. float-Rechnung wie die x87-FPU unter D3D7, ausgegeben als double.
// FUNCTION: STTA 0x534c10
void __cdecl profile_checkpoint(const char* format, ...) {
    const uint32_t now = timeGetTime();
    const uint32_t total = now - g_profile_start_ms;
    const uint32_t delta = now - g_profile_last_ms;
    g_profile_last_ms = now;
    char text[0x400];
    va_list args;
    va_start(args, format);
    crt_vsnprintf(text, sizeof text, format, args);
    va_end(args);
    const float t = static_cast<float>(total);
    const float share = static_cast<float>(static_cast<double>(delta) / t) * 100.0f;
    const float dt = static_cast<float>(static_cast<double>(delta) * static_cast<double>(0.001f));
    bt_log("[BTPROFILE]: [%s]-> ET=[%f], DT=[%f], %%%f\n", text, static_cast<double>(t * 0.001f),
           static_cast<double>(dt), static_cast<double>(share));
}
RE_HOOK(0x534c10, profile_checkpoint, "81 ec 08 04 00 00 56 57");

namespace {
void*& g_main_heap = re::global<void*>(0x869d3c);
auto* const heap_alloc_zero = re::orig<void* __cdecl(void* pool, uint32_t size)>(0x5323e0);
auto* const profile_clock_reset = re::orig<void __cdecl()>(0x534bf0);
}  // namespace

// Profiler starten: Uhr auf jetzt, TSC-Rate messen und als MHz ins Log. Immer 1.
// FUNCTION: STTA 0x534800
int __cdecl profile_init() {
    profile_clock_reset();
    g_tsc_rate = cpu_measure_tsc_rate();
    bt_log("[BTPROFILE]: CPU Speed=%dMHZ\n", g_tsc_rate / 1000000);
    return 1;
}
RE_HOOK(0x534800, profile_init, "e8 eb 03 00 00 e8 26 00 00 00");

// Profiler-System mit count Slots anlegen (0x108 + count * 0xe0 Byte, genullt, aus dem Haupt-Heap): Name
// (strncpy, 32 Zeichen), +0x24 Slotzahl, running des Frame-Messers (+0x4c) und aller Slots (+0x12c + i * 0xe0) auf 0.
// FUNCTION: STTA 0x5348c0
uint8_t* __cdecl system_create(int count, const char* name) {
    auto* s = static_cast<uint8_t*>(heap_alloc_zero(g_main_heap, count * 0xe0 + 0x108));
    if (!s) return nullptr;
#pragma warning(suppress : 4996)  // strncpy_s füllt nicht mit Nullen auf, das Original schon
    std::strncpy(reinterpret_cast<char*>(s), name, 0x20);
    *reinterpret_cast<int*>(s + 0x24) = count;
    frame_timer(s)->running = 0;
    for (int i = 0; i < *reinterpret_cast<int*>(s + 0x24); ++i) slot_timer(s, i)->running = 0;
    return s;
}
RE_HOOK(0x5348c0, system_create, "56 57 8b 7c 24 0c 8b 0d 3c 9d 86 00");
