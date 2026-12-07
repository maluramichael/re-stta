// Zeitgeber (docs/engine/start-schleife.md 3.5.5). Belege: timer_add 0x537610, timer_ms_add 0x5374d0,
// timers_update 0x5376d0, timers_ms_update 0x5377d0, Löschen je Ziel 0x537670 / 0x5375b0.
//
// Gemeinsam für beide Arten:
// - Reihenfolge des Anlegens. Jeder Zeitgeber wird je update höchstens einmal betrachtet.
// - ORIGINAL: Ein Zeitgeber, der während update angelegt wird (im Rückruf eines anderen), kommt im selben Durchlauf
//   noch dran. Das Original nimmt so lange den ersten Eintrag der Liste, bis sie leer ist, und neue Einträge hängen
//   hinten an (0x5376d0, 0x5377d0). Tests "core: FrameTimers neuer Zeitgeber im Rückruf" und
//   "core: MsTimers neuer Zeitgeber im Rückruf".
// - Löschen im eigenen Rückruf (oder in einem fremden) markiert nur; aufgeräumt wird nach dem Durchlauf.
// - ABWEICHUNG: Zeitgeber, deren Ziel nicht mehr lebt, werden beim nächsten update entfernt. Im Original löscht der
//   Handler des Ziels seine Zeitgeber selbst, sonst zeigten sie auf freigegebenen Speicher.
#include "core/timers.h"

#include <vector>

namespace restta {

namespace {

struct Timer {
    uint32_t handle = 0;  // 0 = gelöscht
    TaskId target;
    uint32_t period = 0;
    uint32_t count = 0;  // Frame: Ticks bis zum Auslösen; ms: Restzeit
    uint32_t flags = 0;
};

// Gemeinsame Verwaltung: Liste, Griffe, Löschen während des Durchlaufs.
struct TimerList {
    std::vector<Timer> timers;
    uint32_t next_handle = 1;
    int updating = 0;
    bool dirty = false;

    uint32_t add(TaskId target, uint32_t period, uint32_t flags) {
        Timer t;
        t.handle = next_handle++;
        if (next_handle == 0) next_handle = 1;
        t.target = target;
        t.period = period;
        t.count = period;  // 0x537610 und 0x5374d0 schreiben die Periode in beide Felder
        t.flags = flags;
        timers.push_back(t);
        return t.handle;
    }

    Timer* find(uint32_t handle) {
        if (handle == 0) return nullptr;
        for (Timer& t : timers)
            if (t.handle == handle) return &t;
        return nullptr;
    }

    void kill(Timer& t) {
        t.handle = 0;
        dirty = true;
        compact();
    }

    void remove(uint32_t handle) {
        if (Timer* t = find(handle)) kill(*t);
    }

    void remove_all(TaskId target) {
        for (Timer& t : timers) {
            if (t.handle != 0 && t.target == target) {
                t.handle = 0;
                dirty = true;
            }
        }
        compact();
    }

    void set_paused(uint32_t handle, bool paused) {
        if (Timer* t = find(handle)) {
            if (paused)
                t->flags |= TimerPaused;
            else
                t->flags &= ~static_cast<uint32_t>(TimerPaused);
        }
    }

    // Nur außerhalb eines Durchlaufs: sonst verschieben sich die Indizes der laufenden Schleife.
    void compact() {
        if (updating > 0 || !dirty) return;
        size_t w = 0;
        for (size_t r = 0; r < timers.size(); ++r)
            if (timers[r].handle != 0) timers[w++] = timers[r];
        timers.resize(w);
        dirty = false;
    }
};

// Klammert einen Durchlauf; verschachtelte update-Aufrufe aus einem Rückruf sind erlaubt.
class Pass {
public:
    explicit Pass(TimerList& l) : l_(l) { ++l_.updating; }
    ~Pass() {
        --l_.updating;
        l_.compact();
    }
    Pass(const Pass&) = delete;
    Pass& operator=(const Pass&) = delete;

private:
    TimerList& l_;
};

}  // namespace

// ---------------------------------------------------------------------------------------------------------------
// FrameTimers: zählen Ticks (Original: Bilder, timers_update 0x5376d0).

struct FrameTimers::Impl {
    TimerList list;
};

FrameTimers::FrameTimers() : impl_(std::make_unique<Impl>()) {}
FrameTimers::~FrameTimers() = default;

uint32_t FrameTimers::add(TaskId target, uint32_t period, uint32_t flags) {
    return impl_->list.add(target, period, flags);
}
void FrameTimers::remove(uint32_t handle) {
    impl_->list.remove(handle);
}
void FrameTimers::remove_all(TaskId target) {
    impl_->list.remove_all(target);
}
void FrameTimers::set_paused(uint32_t handle, bool paused) {
    impl_->list.set_paused(handle, paused);
}

void FrameTimers::update(TaskKernel& k, uint32_t ticks_in_period) {
    TimerList& l = impl_->list;
    Pass pass(l);
    // Index statt Iterator: Rückrufe dürfen Zeitgeber anlegen (Vektor wächst) und löschen (nur markiert).
    for (size_t i = 0; i < l.timers.size(); ++i) {
        Timer& t = l.timers[i];
        if (t.handle == 0) continue;
        if (!k.get(t.target)) {
            l.kill(t);
            continue;
        }
        if (t.flags & TimerPaused) continue;
        if (t.count > 1) {
            --t.count;
            continue;
        }
        t.count = t.period;
        const uint32_t handle = t.handle;
        const TaskId target = t.target;
        const bool repeat = (t.flags & TimerRepeat) != 0;
        // ORIGINAL: Keine eigene Prüfung der Sperre (anders als bei den ms-Zeitgebern). Ein gesperrtes Ziel verliert
        // nur die Nachricht (message_deliver 0x537db0 lässt Art 8 nicht durch); gezählt und gelöscht wird trotzdem.
        MsgArgs a;
        a.a = handle;
        a.b = ticks_in_period;  // time_now 0x533ef0
        k.send(target, Msg::FrameTimer, a);
        if (!repeat) l.remove(handle);  // nach dem Rückruf (0x537560); war er schon gelöscht, passiert nichts
    }
}

// ---------------------------------------------------------------------------------------------------------------
// MsTimers: Restzeit in ms gegen die vergangene Zeit (timers_ms_update 0x5377d0).

struct MsTimers::Impl {
    TimerList list;
};

MsTimers::MsTimers() : impl_(std::make_unique<Impl>()) {}
MsTimers::~MsTimers() = default;

uint32_t MsTimers::add(TaskId target, uint32_t period_ms, uint32_t flags) {
    return impl_->list.add(target, period_ms, flags);
}
void MsTimers::remove(uint32_t handle) {
    impl_->list.remove(handle);
}
void MsTimers::remove_all(TaskId target) {
    impl_->list.remove_all(target);
}
void MsTimers::set_paused(uint32_t handle, bool paused) {
    impl_->list.set_paused(handle, paused);
}

void MsTimers::update(TaskKernel& k, uint32_t elapsed_ms, uint64_t total_ms) {
    TimerList& l = impl_->list;
    Pass pass(l);
    for (size_t i = 0; i < l.timers.size(); ++i) {
        Timer& t = l.timers[i];
        if (t.handle == 0) continue;
        if (!k.get(t.target)) {
            l.kill(t);
            continue;
        }
        // Gesperrtes Ziel oder pausiert: steht ganz, auch die Restzeit (0x5377d0 prüft Ziel +0x28 und Bit 3).
        if (k.is_blocked(t.target) || (t.flags & TimerPaused)) continue;
        if (t.count > elapsed_ms) {
            t.count -= elapsed_ms;
            continue;
        }
        const uint32_t handle = t.handle;
        const TaskId target = t.target;
        MsgArgs a;
        a.a = handle;
        // ABWEICHUNG: volle 64 Bit; das Original übergibt nur das niedrige Wort der Summe (0x869f4c).
        a.b = static_cast<int64_t>(total_ms);
        if (!(t.flags & TimerRepeat)) {
            // Einmalig: erst zustellen, dann löschen (0x5377d0).
            k.send(target, Msg::MsTimer, a);
            l.remove(handle);
            continue;
        }
        if (t.flags & TimerCarry) {
            // Überhang mitnehmen: rest + periode - vergangen, nie unter 0. Höchstens ein Auslösen je update.
            const uint64_t r = static_cast<uint64_t>(t.count) + t.period;
            t.count = elapsed_ms < r ? static_cast<uint32_t>(r - elapsed_ms) : 0;
        } else {
            t.count = t.period;
        }
        // Wiederholend: erst neu aufziehen, dann zustellen (0x5377d0).
        k.send(target, Msg::MsTimer, a);
    }
}

}  // namespace restta
