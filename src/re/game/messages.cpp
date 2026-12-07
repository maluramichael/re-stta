// Nachrichten und Zeitgeber der Engine. Beleg: ghidra/dump.py 0x537f60 0x5376d0, Beschreibung in docs/frame.md.
#include "re.h"

#include <cstddef>
#include <cstdint>

namespace {

struct Receiver;

// Eintrag der Nachrichtenwarteschlange (7 Wörter, die ersten zwei sind Listenzeiger)
struct Message {
    void* link[2];
    Receiver* target;
    int* data;  // referenzgezählt: [0] Zähler, [2] Puffer; nullptr erlaubt
    int kind, a, b;
};
static_assert(sizeof(Message) == 28);

// Zeitgeber (Ausschnitt)
struct Timer {
    void* link[2];
    Receiver* target;  // +0x08
    int* data;         // +0x0c
    uint32_t period;   // +0x10 Frames
    uint32_t count;    // +0x14 Frames bis zum nächsten Auslösen
    uint8_t flags;     // +0x18 Bit 0: wiederholen, Bit 3: pausiert
};

// Empfänger einer Nachricht (Ausschnitt): Handler bei +0x8, Sperre bei +0x28
struct Receiver {
    void* link[2];
    int(__cdecl* handler)(Receiver* self, int* data, int kind, int a,
                          int b);  // +0x08, (kind, a, b) im Original als Struktur
    uint8_t pad[0x28 - 0x0c];
    int blocked;  // +0x28: nimmt nur Art 2 und Arten ab 0x13 an
};
static_assert(offsetof(Receiver, blocked) == 0x28);

void*& g_message_queue = re::global<void*>(0x869f20);
void*& g_timers = re::global<void*>(0x869f2c);
void*& g_timers_ms = re::global<void*>(0x869f48);                // Zeitgeber in Millisekunden
uint32_t& g_timers_ms_last_hi = re::global<uint32_t>(0x869f60);  // Zeitstand beim letzten Durchlauf
uint32_t& g_timers_ms_last_lo = re::global<uint32_t>(0x869f64);
uint32_t& g_time_total_lo = re::global<uint32_t>(0x869f4c);
uint32_t& g_time_total_hi = re::global<uint32_t>(0x869f40);
constexpr int kTimerEvent = 8;
constexpr int kTimerMsEvent = 6;

auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
auto* const list_init = re::orig<void __cdecl(void* list)>(0x53bf30);
auto* const list_first = re::orig<void* __cdecl(void* list)>(0x53c140);
auto* const list_is_empty = re::orig<int __cdecl(void* list)>(0x53c1a0);
auto* const list_pop_front = re::orig<void __cdecl(void* list)>(0x53c120);
auto* const list_remove = re::orig<void __cdecl(void* node)>(0x53c030);
auto* const list_push_back = re::orig<void __cdecl(void* list, void* node)>(0x53c0e0);
auto* const list_append_all = re::orig<void __cdecl(void* list, void* from)>(0x53c1b0);
auto* const timer_delete = re::orig<void __cdecl(void* timer)>(0x537560);
auto* const time_now = re::orig<int __cdecl()>(0x533ef0);

}  // namespace

// Stellt eine Nachricht zu: Handler des Empfängers aufrufen, außer der Empfänger ist gesperrt und die Art liegt
// unter 0x13 und ist nicht 2. Daten mit Zähler 0 (niemand hält sie) werden danach freigegeben. Im Original geht
// (art, a, b) als 12-Byte-Struktur per Wert, auf dem Stapel dasselbe wie drei ints.
// FUNCTION: STTA 0x537db0
int __cdecl message_deliver(Receiver* to, int* data, uint32_t kind, int a, int b) {
    int r = 0;
    if (kind >= 0x13 || !to->blocked || kind == 2) r = to->handler(to, data, static_cast<int>(kind), a, b);
    if (data && data[0] == 0) {
        heap_free(reinterpret_cast<void*>(static_cast<uintptr_t>(data[2])));
        heap_free(data);
    }
    return r;
}
RE_HOOK(0x537db0, message_deliver, "8b 4c 24 0c 8b 44 24 04 56");

// Stellt alle wartenden Nachrichten zu (nach jeder Phase von game_frame). Die Nachricht wird vor der Zustellung
// aus der Warteschlange genommen; die Daten werden freigegeben, wenn ihr Zähler auf 0 fällt.
// FUNCTION: STTA 0x537f60
void __cdecl message_queue_flush() {
    while (!list_is_empty(g_message_queue)) {
        Message m = *static_cast<Message*>(list_first(g_message_queue));
        list_pop_front(g_message_queue);
        message_deliver(m.target, m.data, m.kind, m.a, m.b);
        if (m.data && --m.data[0] == 0) {
            heap_free(reinterpret_cast<void*>(static_cast<uintptr_t>(m.data[2])));
            heap_free(m.data);
        }
    }
}
RE_HOOK(0x537f60, message_queue_flush, "a1 20 9f 86 00 83 ec 1c 56 57");

// Zählt alle Zeitgeber herunter; ein fälliger schickt Ereignis 8 (Zeitgeber, aktuelle Zeit) an sein Ziel und wird
// gelöscht, wenn er nicht wiederholt. Jeder Zeitgeber wird dafür kurz in eine eigene Liste umgehängt.
// FUNCTION: STTA 0x5376d0
void __cdecl timers_update() {
    uint8_t done[8];
    list_init(done);
    while (auto* t = static_cast<Timer*>(list_first(g_timers))) {
        list_remove(t);
        list_push_back(done, t);
        if (t->flags & 8) continue;
        if (t->count > 1) {
            --t->count;
            continue;
        }
        t->count = t->period;
        int now = time_now();
        message_deliver(t->target, t->data, kTimerEvent, static_cast<int>(reinterpret_cast<uintptr_t>(t)), now);
        if (!(t->flags & 1)) timer_delete(t);
    }
    list_append_all(g_timers, done);
}
RE_HOOK(0x5376d0, timers_update, "83 ec 08 8d 44 24 00 56 57");

// Zeitgeber in Millisekunden (Liste 0x869f48): Restzeit +0x14 um die seit dem letzten Durchlauf vergangene Zeit
// verringern; fällig schickt Ereignis 6 (Zeitgeber, Gesamtzeit). Flag Bit 1: Überhang in die nächste Periode
// mitnehmen (Takt bleibt erhalten), sonst Restzeit = Periode. Gesperrte Empfänger (+0x28) und pausierte Zeitgeber
// bleiben stehen. Die Differenz ist im Original 64 Bit (0x5374b0); verwendet wird nur das niedrige Wort.
// FUNCTION: STTA 0x5377d0
void __cdecl timers_ms_update() {
    uint8_t done[8];
    list_init(done);
    const uint32_t elapsed = g_time_total_lo - g_timers_ms_last_lo;
    g_timers_ms_last_hi = g_time_total_hi;
    g_timers_ms_last_lo = g_time_total_lo;
    while (auto* t = static_cast<Timer*>(list_first(g_timers_ms))) {
        list_remove(t);
        list_push_back(done, t);
        if (t->target->blocked || (t->flags & 8)) continue;
        if (t->count > elapsed) {
            t->count -= elapsed;
            continue;
        }
        const int now = static_cast<int>(g_time_total_lo);
        const int self = static_cast<int>(reinterpret_cast<uintptr_t>(t));
        if (!(t->flags & 1)) {
            message_deliver(t->target, t->data, kTimerMsEvent, self, now);
            timer_delete(t);
            continue;
        }
        if (t->flags & 2) {
            const uint32_t r = t->count + t->period;
            t->count = elapsed < r ? r - elapsed : 0;
        } else {
            t->count = t->period;
        }
        message_deliver(t->target, t->data, kTimerMsEvent, self, now);
    }
    list_append_all(g_timers_ms, done);
}
RE_HOOK(0x5377d0, timers_ms_update, "83 ec 10 53 56 8d 44 24 08");

// Nachricht ohne Daten sofort zustellen: message_deliver(to, nullptr, kind, a, b). Rund 650 Aufrufer.
// FUNCTION: STTA 0x5381c0
int __cdecl input_dispatch(Receiver* to, uint32_t kind, int a, int b) {
    return message_deliver(to, nullptr, kind, a, b);
}
RE_HOOK(0x5381c0, input_dispatch, "8b 44 24 08 56 8b 4c 24 10");
