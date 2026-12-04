// Ereignisse des Einsatzes zwischen den Systemen (Vorbereitung Welle 6, architektur.md 5 und 7).
//
// Eingefroren seit der Vorbereitung von Welle 6. Nur Header. Ersetzt im Einsatz die Nachrichten des Originals zwischen
// Einheiten, Missionssteuerung, HUD und Ton (z.B. 0x93a an die Mission, c1m1a_dispatch_93a_4e8360: der Stop-Knopf,
// "Stop pressed", Befund w6-missionsskript; als OrderIssued mit OrderKind::Stop;
// Tod einer Einheit an das Skript, "C1M1A: Worker bug killed ID=%d" 0x57ae60; Ende eines Sprechkopfs,
// "C1M1A: TalkingHead dialogue finished" 0x57ace0). Die Nummern stehen nur als Kommentar an der Art (architektur.md 5).
//
// Regeln:
// - Erzeuger rufen push; Kennung (seq) und Tick setzt die Warteschlange.
// - Jeder Leser hält einen eigenen Zeiger (cursor, Anfang 0) und liest mit read() alles ab dort. Wer jeden Tick liest,
//   verpasst nichts, auch Ereignisse, die nach ihm im selben Tick entstehen (er sieht sie im nächsten Tick).
// - Der Besitzer (Szene des Einsatzes) ruft begin_tick am Anfang jedes Ticks; dabei fallen Ereignisse weg, die älter
//   als der vorige Tick sind.
#pragma once

#include "core/math.h"
#include "game/units/unit.h"

#include <cstdint>
#include <deque>
#include <string>
#include <utility>

namespace restta::game {

enum class EventKind : uint16_t {
    // Einheiten
    UnitCreated,     // unit
    UnitRemoved,     // unit
    UnitDamaged,     // unit = getroffen, other = Schütze, value = Schaden
    UnitKilled,      // unit = Opfer, other = Schütze (kNoUnit ohne), a = Typ des Opfers
    UnitAwake,       // unit ("Terran awake", 0x57adb0)
    OrderIssued,     // unit, a = units::OrderKind, b = serial; einmal je Einheit eines Befehls
    UnitArrived,     // unit hat das Ziel eines Move-Befehls erreicht (Nachricht 0x17, object_follow_route_49d030)
    UnitStopped,     // unit steht (Geschwindigkeit unter der Grenze, C1M1A speed_sq_below_limit_4e83a0)
    ModeChanged,     // unit, a = units::Behaviour
    // Kampf
    WeaponFired,     // unit = Schütze, a = Waffenplatz, b = Waffentyp, pos = Mündung
    ProjectileHit,   // unit = Schütze, other = getroffene Einheit (kNoUnit: Welt), a = Instanz der Karte (-1), pos
    BugSpawned,      // unit = neuer Bug, other = Wanzenloch (Einheit), a = Typ
    // Spieler und Oberfläche
    SelectionChanged,  // a = Zahl der gewählten Einheiten
    HudCommand,        // a = Befehlsknopf (Bit wie 0x727 b, input::Action::HudCommand), b = 1 gedrückt
    CameraRotated,     // Kamera mit der rechten Maustaste gedreht (C1M1A "Mouse look", c1m1a_get_rmb_event_4e8480)
    // Missionssteuerung und Ton
    DialogueStarted,   // a = Dialog-Nummer des Skripts, text = Name ("C1M1A_Dialogue_SS1")
    DialogueFinished,  // a = Dialog-Nummer, text = Name (Sprechkopf fertig, 0x57ace0)
    SoundFinished,     // a = Kanal, b = Ton (0x57a9d0)
    ObjectiveChanged,  // a = Zielnummer, b = Locale-Zeile des Zieltexts (-1 ohne)
    ScriptSignal,      // freie Marke eines Skripts: a, b, text
};

struct GameEvent {
    EventKind kind = EventKind::ScriptSignal;
    units::UnitId unit = units::kNoUnit;
    units::UnitId other = units::kNoUnit;
    int32_t a = 0;
    int32_t b = 0;
    float value = 0.0f;
    vec3 pos;
    std::string text;
    uint64_t seq = 0;   // von push gesetzt, ab 1 fortlaufend
    uint64_t tick = 0;  // von push gesetzt: Tick des Erzeugens
};

class EventQueue {
public:
    // Am Anfang jedes Ticks (Besitzer): Ereignisse vor dem vorigen Tick fallen weg.
    // Seit der Vorbereitung von Welle 7 (Befund Integration Welle 6): Ereignisse, die vor dem ersten begin_tick
    // entstanden sind (Ladeschritte und Create des Skripts, Tick 0), bekommen beim ersten Aufruf dessen Tick und leben
    // damit wie Ereignisse des ersten Ticks. Vorher verwarf der erste begin_tick des Einsatzes (globaler Tick der
    // Spiel-Uhr, weit über 1) sie, bevor ein Leser sie sah.
    void begin_tick(uint64_t tick) {
        if (!started_) {
            started_ = true;
            for (GameEvent& e : events_) e.tick = tick;
        }
        tick_ = tick;
        while (!events_.empty() && events_.front().tick + 1 < tick) events_.pop_front();
    }
    uint64_t tick() const { return tick_; }

    uint64_t push(GameEvent e) {
        e.seq = ++last_seq_;
        e.tick = tick_;
        events_.push_back(std::move(e));
        return last_seq_;
    }
    // Kurzform für die häufigen Fälle.
    uint64_t push(EventKind kind, units::UnitId unit = units::kNoUnit, units::UnitId other = units::kNoUnit,
                  int32_t a = 0, int32_t b = 0) {
        GameEvent e;
        e.kind = kind;
        e.unit = unit;
        e.other = other;
        e.a = a;
        e.b = b;
        return push(std::move(e));
    }

    // fn(const GameEvent&) für alle Ereignisse mit seq >= cursor in Reihenfolge; danach steht cursor hinter dem
    // letzten. Ereignisse, die fn dabei erzeugt, werden im selben Aufruf mitgelesen.
    template <typename Fn>
    void read(uint64_t& cursor, Fn&& fn) const {
        for (size_t i = 0; i < events_.size(); ++i) {
            if (events_[i].seq < cursor) continue;
            const GameEvent e = events_[i];  // Kopie: fn darf push rufen
            cursor = e.seq + 1;
            fn(e);
        }
    }
    uint64_t next_seq() const { return last_seq_ + 1; }  // Zeiger für einen Leser, der nur Neues will
    const std::deque<GameEvent>& events() const { return events_; }
    void clear() { events_.clear(); }

private:
    std::deque<GameEvent> events_;
    uint64_t last_seq_ = 0;
    uint64_t tick_ = 0;
    bool started_ = false;  // erster begin_tick gelaufen
};

}  // namespace restta::game
