// Die eine Zeitquelle für Logik, Bild und Ton (Vorbereitung Welle 10, Karte 3472, Handbuch 28, architektur.md 4 und 7,
// Entscheidung 13.76).
//
// Eingefroren seit der Vorbereitung von Welle 10. Nur Header, vollständig umgesetzt; das Einbinden in Schleife,
// Einsatz, Ton, Sequenzen und Filme ist Paket `w10-zeitquelle`.
//
// Regel (Handbuch 28): Die Logik zählt Ticks, Bild und Ton leiten ihre Zeit daraus ab und fragen nie selbst die Uhr.
// Wer eine eigene Position führt (Musikstrom, Sprechkopf, Film, Skriptsequenz, Animation), meldet sich mit on_jump an
// und richtet sich bei jedem Sprung neu aus. Laden, Überspringen und Szenenwechsel gehen alle über jump(), es gibt
// keinen zweiten Weg. Anlass: in einem anderen Projekt kam der Ton nach dem Überspringen des Intros Minuten zu spät,
// weil der Tonausgang seinen Startpunkt beim ersten Bild gemerkt hatte.
//
// Grundlage ist re::Timeline aus common/ (re/timeline.h): Zählung, Sekunden und Sprung (samt Grund) laufen dort. Eigene
// Zuhörerliste bleibt hier, weil die der Timeline Abmelden im Rückruf nicht verträgt (Einsatzsysteme leben kürzer als
// die Schleife und melden sich beim Sprung ab, Test "erlaubt Abmelden im eigenen Rückruf") und weil die Rückrufe die
// TimeSource und JumpReason sehen sollen. Die Timeline-eigenen Zuhörer (on_jump, JumpSubscription) bleiben ungenutzt.
// Der feste Takt von 30 Hz und der Zeitraffer bleiben in app/loop (FixedClock, --speed); TimeSource zählt nur, was
// tatsächlich gelaufen ist.
#pragma once

#include "re/timeline.h"

#include <cstdint>
#include <functional>
#include <utility>
#include <vector>

namespace restta {

enum class JumpReason : uint8_t {
    Load,         // Spielstand geladen, Wiederholung begonnen
    Skip,         // Überspringen (Film, Sprechkopf, Sequenz, Zeitraffer bis Tick)
    SceneChange,  // Wechsel Front End <-> Einsatz, neuer Einsatz
};

class TimeSource {
public:
    using Listener = std::function<void(const TimeSource&, JumpReason)>;
    using ListenerId = uint32_t;

    explicit TimeSource(double hz = 30.0) : timeline_(hz) {}

    // Ein Logikschritt ist gelaufen (TickRunner, je Tick genau einmal, auch im Zeitraffer).
    void step() { timeline_.step(); }
    uint64_t tick() const { return timeline_.tick(); }
    double hz() const { return timeline_.hz(); }
    double seconds() const { return timeline_.seconds(); }
    // Sekunden seit dem Tick from (Positionen von Ton und Bild, nie aus der Uhr).
    double seconds_since(uint64_t from) const {
        return from >= tick() ? 0.0 : static_cast<double>(tick() - from) / hz();
    }

    // Der einzige Weg für Sprünge: neuer Stand, alle Zuhörer richten sich in Anmeldereihenfolge neu aus.
    void jump(uint64_t new_tick, JumpReason why) {
        timeline_.jump(new_tick, to_jump(why));  // why() der Timeline bleibt stimmig
        ++jumps_;
        // Kopie: ein Zuhörer darf sich im Rückruf abmelden.
        const std::vector<Entry> now = listeners_;
        for (const Entry& e : now)
            if (e.fn) e.fn(*this, why);
    }
    uint64_t jumps() const { return jumps_; }

    ListenerId on_jump(Listener fn) {
        listeners_.push_back(Entry{++last_id_, std::move(fn)});
        return last_id_;
    }
    void remove_listener(ListenerId id) {
        for (size_t i = 0; i < listeners_.size(); ++i)
            if (listeners_[i].id == id) {
                listeners_.erase(listeners_.begin() + static_cast<std::ptrdiff_t>(i));
                return;
            }
    }
    size_t listener_count() const { return listeners_.size(); }

private:
    static re::Jump to_jump(JumpReason why) {
        switch (why) {
            case JumpReason::Load:
                return re::Jump::Load;
            case JumpReason::Skip:
                return re::Jump::Skip;
            case JumpReason::SceneChange:
                break;
        }
        return re::Jump::Scene;
    }
    struct Entry {
        ListenerId id = 0;
        Listener fn;
    };
    re::Timeline timeline_;
    std::vector<Entry> listeners_;
    ListenerId last_id_ = 0;
    uint64_t jumps_ = 0;
};

}  // namespace restta
