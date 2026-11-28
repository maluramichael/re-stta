// Nachrichten und Zeitgeber der Engine. Beleg: ghidra/dump.py 0x537f60 0x5376d0, Beschreibung in docs/frame.md.
#include "re.h"

#include <cstdint>

namespace {

// Eintrag der Nachrichtenwarteschlange (7 Wörter, die ersten zwei sind Listenzeiger)
struct Message {
    void* link[2];
    int target;
    int* data;  // referenzgezählt: [0] Zähler, [2] Puffer; nullptr erlaubt
    int kind, a, b;
};
static_assert(sizeof(Message) == 28);

// Zeitgeber (Ausschnitt)
struct Timer {
    void* link[2];
    int target;      // +0x08
    int data;        // +0x0c
    uint32_t period;  // +0x10 Frames
    uint32_t count;   // +0x14 Frames bis zum nächsten Auslösen
    uint8_t flags;    // +0x18 Bit 0: wiederholen, Bit 3: pausiert
};

void*& g_message_queue = re::global<void*>(0x869f20);
void*& g_timers = re::global<void*>(0x869f2c);
constexpr int kTimerEvent = 8;

auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
auto* const list_init = re::orig<void __cdecl(void* list)>(0x53bf30);
auto* const list_first = re::orig<void* __cdecl(void* list)>(0x53c140);
auto* const list_is_empty = re::orig<int __cdecl(void* list)>(0x53c1a0);
auto* const list_pop_front = re::orig<void __cdecl(void* list)>(0x53c120);
auto* const list_remove = re::orig<void __cdecl(void* node)>(0x53c030);
auto* const list_push_back = re::orig<void __cdecl(void* list, void* node)>(0x53c0e0);
auto* const list_append_all = re::orig<void __cdecl(void* list, void* from)>(0x53c1b0);
// Stellt eine Nachricht zu; der letzte Teil ist im Original eine 12-Byte-Struktur als Wert (art, a, b).
auto* const message_deliver = re::orig<void __cdecl(int target, void* data, int kind, int a, int b)>(0x537db0);
auto* const timer_delete = re::orig<void __cdecl(void* timer)>(0x537560);
auto* const time_now = re::orig<int __cdecl()>(0x533ef0);

}  // namespace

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
        message_deliver(t->target, reinterpret_cast<void*>(static_cast<uintptr_t>(t->data)), kTimerEvent,
                        static_cast<int>(reinterpret_cast<uintptr_t>(t)), now);
        if (!(t->flags & 1)) timer_delete(t);
    }
    list_append_all(g_timers, done);
}
RE_HOOK(0x5376d0, timers_update, "83 ec 08 8d 44 24 00 56 57");
