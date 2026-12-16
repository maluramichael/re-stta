// Bausteine von game_frame: Objektphasen, Zeit, FPU-Steuerwort, Profiler-Klammern.
// Beleg: ghidra/dump.py 0x536ad0 0x537040 0x536d20 0x536a50 0x536b70 0x536630 0x533f30 0x533f80 0x533fd0
// 0x537790 0x534a80 0x534ab0 0x533fe0 0x533d10 0x5361e0, Beschreibung in docs/frame.md.
#include "frame_time.h"
#include "list.h"
#include "re.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

#pragma comment(lib, "winmm.lib")

namespace {
void*& g_objects = re::global<void*>(0x869d58);           // Liste aller Spielobjekte (angelegt in heap_pools_init)
float& g_time_scale = re::global<float>(0x869d50);        // Zeitfaktor eines Frames, 1.0 = 30 ms, höchstens 10
float& g_frame_seconds = re::global<float>(0x5bca48);     // Dauer des letzten Frames in Sekunden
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
// 0x53f5c0: leere Funktion, nachgebaut in clock.cpp.
auto* const engine_noop = re::orig<void __cdecl()>(0x53f5c0);

// Bildzeit und FPS (frame_stats_update)
uint32_t& g_frame_start_ms = re::global<uint32_t>(0x5bc310);  // timeGetTime am Frame-Anfang
float& g_frame_start_sec = re::global<float>(0x5bca54);       // dieselbe Zeit in Sekunden
float (&g_frame_hist)[3] = re::global<float[3]>(0x5bc304);    // letzte drei Frame-Dauern
int& g_frame_hist_pos = re::global<int>(0x5bc820);
float& g_frame_seconds_avg = re::global<float>(0x5bca4c);  // Mittel der letzten drei
int& g_fps_frames = re::global<int>(0x5bca58);             // Frames seit Beginn der FPS-Periode
int& g_fps_frames_last = re::global<int>(0x5bc82c);
float& g_fps_period_start = re::global<float>(0x5bca50);
float& g_fps_period_len = re::global<float>(0x5bc828);
uint32_t g_fps_period_start_ms =
    0;  // eigener Stand (#4020): Periodenbeginn in ms, der float darüber ist nur noch Altlast
int& g_fps_periods = re::global<int>(0x5bca5c);
float& g_fps = re::global<float>(0x5bc830);
float& g_fps_min = re::global<float>(0x5bc824);  // erst ab der vierten Periode
float& g_fps_max = re::global<float>(0x5bc300);
auto* const profile_frame_end = re::orig<void __cdecl(void* system)>(0x534af0);
auto* const profile_frame_begin = re::orig<void __cdecl(void* system)>(0x534ae0);

// Ansichten (views_render)
using re::list::Node;
struct RenderCallback {
    Node link;
    uint32_t order;  // +0x08 Sortierschlüssel (list_insert_sorted); Bit 31: erst nach der Szene
    int enabled;     // +0x0c
    int(__cdecl* fn)(void* view, int* data);  // +0x10, Rückgabe ungleich 1 bricht das ganze Rendern ab
    int* data;                                // +0x14 referenzgezählt: [0] Zähler, [2] Puffer
};
struct View {
    Node link;
    uint8_t pad0[8];
    float draw_a, draw_b;  // +0x10, +0x14: gehen an view_draw (Clip-Rechteck rechts unten)
    uint8_t pad1[0x3c - 0x18];
    uint32_t flags;       // +0x3c Bit 2: aus, Bit 8: Zeiger weiterschalten, Bit 9: zeichnen
    Node callbacks;       // +0x40
    uint8_t scene[0x14];  // +0x48 geht an view_draw
    Node* cursor[2];      // +0x5c, +0x60 laufen reihum durch +0x68
    uint32_t pad2;
    Node cursor_list;  // +0x68
};
static_assert(offsetof(View, flags) == 0x3c && offsetof(View, scene) == 0x48 && offsetof(View, cursor_list) == 0x68);
static_assert(offsetof(RenderCallback, data) == 0x14);
void*& g_views = re::global<void*>(0x869f50);
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);

// Szenenknoten für view_draw (Ausschnitt)
struct SceneNode {
    Node link;
    uint8_t pad0[8];
    uint8_t bounds[0x10];  // +0x10 Rechteck des Knotens (rect_intersect)
    float x, y;            // +0x20, +0x24 Lage relativ zum Elternknoten
    uint8_t pad1[0x34 - 0x28];
    uint32_t flags;  // +0x34 Bit 2: ausgeblendet
    Node callbacks;  // +0x38 wie RenderCallback, aber fn(knoten, &zustand, daten)
    Node children;   // +0x40
    uint8_t pad2[4];
    int skip_frames;    // +0x4c > 0: diesen Frame nur herunterzählen
    uint8_t* renderer;  // +0x50 Zeichenobjekt: +0x50 Zustand holen, +0x54 nach den Rückrufen, +0x74 Tabelle
};
static_assert(offsetof(SceneNode, x) == 0x20 && offsetof(SceneNode, flags) == 0x34 &&
              offsetof(SceneNode, skip_frames) == 0x4c && offsetof(SceneNode, renderer) == 0x50);
struct NodeDrawState {  // 0x34 Byte, vom Zeichenobjekt per Wert geliefert
    uint8_t pad[0x2c];
    uint32_t flags;  // +0x2c Bit 0: Rückrufe ausführen
    uint8_t pad2[4];
};
static_assert(sizeof(NodeDrawState) == 0x34);
using GetState = NodeDrawState* __cdecl(NodeDrawState* ret, SceneNode* n, const float* clip, const float* offset);
using NodeHook = void __cdecl(SceneNode* n, NodeDrawState* state);
using StateCallback = int __cdecl(SceneNode* n, NodeDrawState* state, int* data);

// Funktion i (Byte-Offset) der Tabelle des Zeichenobjekts: *( *(obj+0x74) + 8 ) zeigt auf die Tabelle
void renderer_call(uint8_t* r, int offset) {
    uint8_t* table = *reinterpret_cast<uint8_t**>(*reinterpret_cast<uint8_t**>(r + 0x74) + 8);
    (*reinterpret_cast<void(__cdecl**)(void*)>(table + offset))(r);
}
}  // namespace

void __cdecl view_draw(Node* list, float x0, float y0, float x1, float y1, float ox, float oy);

// Schnitt zweier Rechtecke (x0, y0, x1, y1): größere linke/obere, kleinere rechte/untere Kante. 1, wenn nicht leer.
// Vergleiche wie die FPU-Sprünge des Originals (ungeordnet, also NaN, wählt jeweils b bzw. zählt als nicht leer).
// FUNCTION: STTA 0x536130
int __cdecl rect_intersect(const float* a, const float* b, float* out) {
    out[1] = a[1] > b[1] ? a[1] : b[1];
    out[0] = a[0] > b[0] ? a[0] : b[0];
    out[2] = !(a[2] >= b[2]) ? a[2] : b[2];
    out[3] = !(a[3] >= b[3]) ? a[3] : b[3];
    if (out[1] >= out[3]) return 0;
    return out[0] >= out[2] ? 0 : 1;
}
RE_HOOK(0x536130, rect_intersect, "8b 4c 24 04 8b 54 24 08 57");

namespace {

// Callback mit gehaltenen Daten aufrufen; fällt der Zähler danach auf 0, werden die Daten freigegeben.
int run_callback(View* v, RenderCallback* cb) {
    if (cb->data) ++cb->data[0];
    const int r = cb->fn(v, cb->data);
    if (int* d = cb->data; d && --d[0] == 0) {
        heap_free(reinterpret_cast<void*>(static_cast<uintptr_t>(d[2])));
        heap_free(cb->data);
        cb->data = nullptr;
    }
    return r;
}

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
// float-Arithmetik wie die x87-FPU unter D3D7 (24 Bit, siehe frame_stats_update).
// FUNCTION: STTA 0x536630
void __cdecl set_time_scale(uint32_t frame_ms) {
    if (!frame_ms) return;
    const float scale = static_cast<float>(frame_ms) * 0.03333f;
    g_time_scale = scale;
    if (scale > 10.0f) g_time_scale = 10.0f;
}
RE_HOOK(0x536630, set_time_scale, "8b 44 24 04 83 ec 08 85");

// Dauer des letzten Frames in ms, abgeschnitten (__ftol); Produkt in float wie die x87-FPU unter D3D7.
// FUNCTION: STTA 0x533f30
int __cdecl frame_time_ms() {
    return static_cast<int>(g_frame_seconds * 1000.0f);
}
RE_HOOK(0x533f30, frame_time_ms, "d9 05 48 ca 5b 00");

// Sichert das FPU-Steuerwort nach *saved. Ist es nicht "einfache Genauigkeit, alle Ausnahmen maskiert, Runden zum
// Nächsten", wird es so gesetzt und 1 zurückgegeben (der Aufrufer stellt danach mit fpu_restore zurück).
// Einzeiliges __asm endet am Zeilenende; clang-format zöge die nächste Anweisung in die Zeile.
// clang-format off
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
// clang-format on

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

// Frame-Anfang: Profiler-Frame umschalten, Frame-Dauer messen (außerhalb 0.001..1 s gilt 0.001), Mittel der letzten
// drei Frames, und einmal pro Sekunde FPS, Minimum (ab der vierten Periode) und Maximum.
// Genauigkeit: Das Original rechnet auf der x87-FPU, die D3D7 auf 24 Bit Mantisse stellt (Steuerwort 0x007f, per
// Trace im Spiel gemessen). Jede Operation rundet also auf float; das bildet hier float-Arithmetik nach. Bei
// Sekundenwerten um 30000 ist ein float-Schritt etwa 2 ms, schnelle Frames ergeben 0 und werden auf 0.001 geklemmt.
// Abweichung 1: Das Produkt
// Zeit * 0.001 wird über double gerundet statt direkt auf float (doppelte Rundung, nur bei exakten Halbwerten).
// ABWEICHUNG 2 (#4020, Fehler des Originals): Frame-Dauer und FPS-Periode kommen aus der ms-Differenz (frame_time.h).
// Das Original zieht zwei float-Sekundenwerte seit Systemstart ab, bei langer Laufzeit rastet die Dauer auf den
// float-Schritt der absoluten Zeit (28,6 Tage: 0,25 s, ab 36 h 15 ms): Zeitfaktor und Kamera ruckeln.
// FUNCTION: STTA 0x533d10
void __cdecl frame_stats_update() {
    profile_frame_end(system_get(0));
    profile_frame_begin(system_get(0));
    g_fps_frames_last = ++g_fps_frames;
    const uint32_t prev_ms = g_frame_start_ms;
    g_frame_start_ms = timeGetTime();
    const float now = re::ms_to_seconds(g_frame_start_ms);
    g_frame_seconds = re::frame_seconds(prev_ms, g_frame_start_ms);
    g_frame_start_sec = now;  // nur noch für Leser im Original
    g_frame_hist[g_frame_hist_pos] = g_frame_seconds;
    g_frame_hist_pos = (g_frame_hist_pos + 1) % 3;
    float sum = 0.0f;
    for (float f : g_frame_hist) sum += f;
    g_frame_seconds_avg = sum * (1.0f / 3.0f);
    g_fps_period_len = re::ms_to_seconds(g_frame_start_ms - g_fps_period_start_ms);
    if (!(g_fps_period_len > 1.0f)) return;
    const int periods = g_fps_periods++;
    g_fps = static_cast<float>(static_cast<uint32_t>(g_fps_frames)) / g_fps_period_len;
    g_fps_period_start = now;
    g_fps_period_start_ms = g_frame_start_ms;
    if (periods > 2 && g_fps_min >= g_fps) g_fps_min = g_fps;
    if (!(g_fps_max > g_fps)) g_fps_max = g_fps;
    g_fps_frames = 0;
}
RE_HOOK(0x533d10, frame_stats_update, "83 ec 08 6a 00 e8 c6 02 00 00");

// Render-Phase: für jede Ansicht (Liste 0x869f50), die an ist (Bit 9, nicht Bit 2), erst die Callbacks ohne Bit 31,
// dann view_draw, dann die übrigen. Liefert ein Callback nicht 1, endet die ganze Phase sofort. Mit Bit 8 rücken
// die beiden Zeiger +0x5c/+0x60 in ihrer Liste einen Schritt weiter (am Ende wieder vorn).
// FUNCTION: STTA 0x5361e0
void __cdecl views_render() {
    namespace l = re::list;
    auto* views = static_cast<Node*>(g_views);
    for (Node* n = l::first(views); n; n = l::next(views, n)) {
        auto* v = reinterpret_cast<View*>(n);
        const float a = v->draw_a, b = v->draw_b;
        if (!(v->flags & 4) && (v->flags & 0x200)) {
            Node* c = l::first(&v->callbacks);
            for (; c && !(reinterpret_cast<RenderCallback*>(c)->order & 0x80000000u); c = l::next(&v->callbacks, c)) {
                auto* cb = reinterpret_cast<RenderCallback*>(c);
                if (cb->enabled && run_callback(v, cb) != 1) return;
            }
            view_draw(reinterpret_cast<Node*>(v->scene), 0.0f, 0.0f, a, b, 0.0f, 0.0f);
            for (; c; c = l::next(&v->callbacks, c)) {
                auto* cb = reinterpret_cast<RenderCallback*>(c);
                if (cb->enabled && run_callback(v, cb) != 1) return;
            }
        }
        if (v->flags & 0x100) {
            for (Node*& cur : v->cursor)
                if (cur) cur = l::next_wrap(&v->cursor_list, cur);
        }
    }
}
RE_HOOK(0x5361e0, views_render, "83 ec 18 a1 50 9f 86 00 53 55");

// Frame-Anfang in Sekunden (Zeitstempel für die Eingabegeräte), float wie die FPU unter D3D7; Bezugspunkt der erste Frame
// statt Systemstart (#4021, ABWEICHUNG vom Original, frame_time.h).
// FUNCTION: STTA 0x533ec0
float __cdecl frame_start_seconds() {
    static uint32_t base_ms = 0;
    static bool have_base = false;
    if (!have_base) {  // erster Aufruf = erster Frame des Laufs (#4021, frame_time.h stamp_seconds)
        base_ms = g_frame_start_ms;
        have_base = true;
    }
    return re::stamp_seconds(g_frame_start_ms, base_ms);
}
RE_HOOK(0x533ec0, frame_start_seconds, "83 ec 08 a1 10 c3 5b 00");

// Szenenbaum einer Ansicht zeichnen (rekursiv). Je Knoten: Clip-Rechteck und Versatz in Knotenkoordinaten
// (Rechteck minus Lage, Versatz plus Lage), gegen die Knotengrenzen schneiden (rect_intersect). Nicht leer und nicht
// ausgeblendet: Wartet der Knoten noch (+0x4c), nur herunterzählen. Sonst Zeichenzustand vom Zeichenobjekt holen;
// ist dessen Bit 0 gesetzt, laufen die Rückrufe +0x38 (Daten wie bei views_render gehalten, nach jedem Tabelle
// +0x44) und danach +0x54. Dann die Kinder +0x40 mit dem geschnittenen Rechteck. Zum Schluss immer Tabelle +0x48
// und +0x4c des Zeichenobjekts. Rechteck und Versatz in float wie die FPU unter D3D7.
// FUNCTION: STTA 0x5363c0
void __cdecl view_draw(Node* list, float x0, float y0, float x1, float y1, float ox, float oy) {
    namespace l = re::list;
    for (Node* it = l::first(list); it; it = l::next(list, it)) {
        auto* n = reinterpret_cast<SceneNode*>(it);
        const float rect[4] = {x0 - n->x, y0 - n->y, x1 - n->x, y1 - n->y};
        const float offset[2] = {ox + n->x, oy + n->y};
        float clip[4];
        if (rect_intersect(rect, reinterpret_cast<const float*>(n->bounds), clip) && !(n->flags & 4)) {
            if (n->skip_frames) {
                --n->skip_frames;
            } else {
                uint8_t* r = n->renderer;
                if (r && *reinterpret_cast<GetState**>(r + 0x50)) {
                    NodeDrawState ret;
                    NodeDrawState state = *(*reinterpret_cast<GetState**>(r + 0x50))(&ret, n, clip, offset);
                    if (state.flags & 1) {
                        for (Node* c = l::first(&n->callbacks); c; c = l::next(&n->callbacks, c)) {
                            if (!*reinterpret_cast<int*>(reinterpret_cast<uint8_t*>(c) + 0x0c)) continue;
                            int*& data = *reinterpret_cast<int**>(reinterpret_cast<uint8_t*>(c) + 0x14);
                            if (data) ++data[0];
                            (*reinterpret_cast<StateCallback**>(reinterpret_cast<uint8_t*>(c) + 0x10))(n, &state, data);
                            if (int* d = data; d && --d[0] == 0) {
                                heap_free(reinterpret_cast<void*>(static_cast<uintptr_t>(d[2])));
                                heap_free(data);
                                data = nullptr;
                            }
                            renderer_call(n->renderer, 0x44);
                        }
                        if (auto* after = *reinterpret_cast<NodeHook**>(n->renderer + 0x54)) after(n, &state);
                    }
                }
                if (!l::empty(&n->children))
                    view_draw(&n->children, clip[0], clip[1], clip[2], clip[3], offset[0], offset[1]);
            }
        }
        renderer_call(n->renderer, 0x48);
        renderer_call(n->renderer, 0x4c);
    }
}
RE_HOOK(0x5363c0, view_draw, "8b 44 24 04 81 ec 90 00 00 00");
