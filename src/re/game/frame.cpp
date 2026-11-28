// Bausteine von game_frame: Objektphasen, Zeit, FPU-Steuerwort, Profiler-Klammern.
// Beleg: ghidra/dump.py 0x536ad0 0x537040 0x536d20 0x536a50 0x536b70 0x536630 0x533f30 0x533f80 0x533fd0
// 0x537790 0x534a80 0x534ab0 0x533fe0, Beschreibung in docs/frame.md.
#include "re.h"

#include <cstdint>

namespace {
void*& g_objects = re::global<void*>(0x869d58);       // Liste aller Spielobjekte (angelegt in heap_pools_init)
float& g_time_scale = re::global<float>(0x869d50);    // Zeitfaktor eines Frames, 1.0 = 30 ms, höchstens 10
float& g_frame_seconds = re::global<float>(0x5bca48);  // Dauer des letzten Frames in Sekunden
void* (&g_systems)[2] = re::global<void* [2]>(0x5bc314);  // [0] "System", [1] "DObject system"
uint32_t& g_time_prev = re::global<uint32_t>(0x869f70);
uint32_t& g_time_now = re::global<uint32_t>(0x869f54);
uint32_t& g_time_total_lo = re::global<uint32_t>(0x869f4c);  // aufsummierte Zeit, 64 Bit (lo/hi)
uint32_t& g_time_total_hi = re::global<uint32_t>(0x869f40);
uint32_t& g_time_total_prev = re::global<uint32_t>(0x869f58);

auto* const list_first = re::orig<void* __cdecl(void* list)>(0x53c140);
auto* const list_next = re::orig<void* __cdecl(void* list, void* node)>(0x53bf90);
auto* const time_ticks = re::orig<uint32_t __cdecl()>(0x531b70);
auto* const profile_start = re::orig<void __cdecl(void* timer)>(0x534930);
auto* const profile_stop = re::orig<void __cdecl(void* timer)>(0x534960);
// Je Objekt aufgerufen von den fünf Objektphasen (Bedeutung noch offen)
auto* const object_phase_a = re::orig<void __cdecl(void*)>(0x536a90);
auto* const object_phase_b = re::orig<void __cdecl(void*)>(0x537010);
auto* const object_phase_c = re::orig<void __cdecl(void*)>(0x536c70);
auto* const object_phase_d = re::orig<void __cdecl(void*)>(0x536a00);
auto* const object_phase_e = re::orig<void __cdecl(void*)>(0x536b10);
// 0x53f5c0 ist eine leere Funktion (ein Byte "ret"); sie bleibt original, ein Hook passt dort nicht hin.
auto* const engine_noop = re::orig<void __cdecl()>(0x53f5c0);

void for_each_object(void(__cdecl* f)(void*)) {
    for (void* o = list_first(g_objects); o; o = list_next(g_objects, o)) f(o);
}
}  // namespace

// FUNCTION: STTA 0x536ad0
void __cdecl objects_phase_a() {
    for_each_object(object_phase_a);
}
RE_HOOK(0x536ad0, objects_phase_a, "a1 58 9d 86 00 56 50 e8");

// FUNCTION: STTA 0x537040
void __cdecl objects_phase_b() {
    for_each_object(object_phase_b);
}
RE_HOOK(0x537040, objects_phase_b, "a1 58 9d 86 00 56 50 e8");

// FUNCTION: STTA 0x536d20
int __cdecl objects_phase_c() {
    for_each_object(object_phase_c);
    return 1;
}
RE_HOOK(0x536d20, objects_phase_c, "a1 58 9d 86 00 56 50 e8");

// FUNCTION: STTA 0x536a50
void __cdecl objects_phase_d() {
    for_each_object(object_phase_d);
}
RE_HOOK(0x536a50, objects_phase_d, "a1 58 9d 86 00 56 50 e8");

// FUNCTION: STTA 0x536b70
void __cdecl objects_phase_e() {
    for_each_object(object_phase_e);
}
RE_HOOK(0x536b70, objects_phase_e, "a1 58 9d 86 00 56 50 e8");

// Zeitfaktor aus der Frame-Dauer in ms: ms * 0.03333 (also ms / 30), höchstens 10. 0 ändert nichts.
// Wie im Original: Produkt in höherer Genauigkeit, als float gespeichert, verglichen wird das ungerundete Produkt.
// FUNCTION: STTA 0x536630
void __cdecl set_time_scale(uint32_t frame_ms) {
    if (!frame_ms) return;
    double scale = static_cast<double>(frame_ms) * static_cast<double>(0.03333f);
    g_time_scale = static_cast<float>(scale);
    if (scale > 10.0) g_time_scale = 10.0f;
}
RE_HOOK(0x536630, set_time_scale, "8b 44 24 04 83 ec 08 85");

// Dauer des letzten Frames in ms, abgeschnitten (__ftol).
// FUNCTION: STTA 0x533f30
int __cdecl frame_time_ms() {
    return static_cast<int>(static_cast<double>(g_frame_seconds) * 1000.0);
}
RE_HOOK(0x533f30, frame_time_ms, "d9 05 48 ca 5b 00");

// Sichert das FPU-Steuerwort nach *saved. Ist es nicht "einfache Genauigkeit, alle Ausnahmen maskiert, Runden zum
// Nächsten", wird es so gesetzt und 1 zurückgegeben (der Aufrufer stellt danach mit fpu_restore zurück).
// FUNCTION: STTA 0x533f80
int __cdecl fpu_set_render_mode(uint16_t* saved) {
    uint16_t cw = 0;
    __asm fstcw cw
    *saved = cw;
    bool fits = (cw & 0x300) == 0 && (cw & 0x3f) == 0x3f && (cw & 0xc00) == 0;
    if (fits) return 0;
    uint16_t want = static_cast<uint16_t>(((cw & 0xfcff) | 0x3f) & 0xf3ff);
    __asm fldcw want
    return 1;
}
RE_HOOK(0x533f80, fpu_set_render_mode, "55 8b ec 83 ec 08 33 c0");

// FUNCTION: STTA 0x533fd0
void __cdecl fpu_restore(uint32_t cw) {
    uint16_t w = static_cast<uint16_t>(cw);
    __asm fldcw w
}
RE_HOOK(0x533fd0, fpu_restore, "55 8b ec d9 6d 08 5d c3");

// Zeitbasis pro Frame: Differenz der Ticks auf eine 64-Bit-Summe addieren.
// FUNCTION: STTA 0x537790
void __cdecl time_update() {
    g_time_prev = g_time_now;
    g_time_now = time_ticks();
    uint32_t old = g_time_total_lo;
    g_time_total_prev = old;
    g_time_total_lo = old + (g_time_now - g_time_prev);
    if (old > g_time_total_lo) ++g_time_total_hi;
}
RE_HOOK(0x537790, time_update, "a1 54 9f 86 00 56 a3 70");

// FUNCTION: STTA 0x533fe0
void* __cdecl system_get(int index) {
    return g_systems[index];
}
RE_HOOK(0x533fe0, system_get, "8b 44 24 04 8b 04 85 14");

// Profiler-Klammer: Zeitmesser slot eines Systems (je 0xe0 Byte ab +0x108) starten bzw. stoppen.
// FUNCTION: STTA 0x534a80
void __cdecl profile_begin(void* system, int slot) {
    profile_start(static_cast<uint8_t*>(system) + 0x108 + slot * 0xe0);
}
RE_HOOK(0x534a80, profile_begin, "8b 44 24 08 8b 54 24 04");

// FUNCTION: STTA 0x534ab0
void __cdecl profile_end(void* system, int slot) {
    profile_stop(static_cast<uint8_t*>(system) + 0x108 + slot * 0xe0);
}
RE_HOOK(0x534ab0, profile_end, "8b 44 24 08 8b 54 24 04");

// Damit progress.py den Namen der leeren Funktion übernimmt (kein Hook, siehe oben).
[[maybe_unused]] static auto* const keep_engine_noop = engine_noop;
