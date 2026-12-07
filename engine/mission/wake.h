// Wecken schlafender Einheiten (Vorbereitung Welle 10, architektur.md 7, Entscheidung 13.75).
//
// Eingefroren seit der Vorbereitung von Welle 10. Umsetzung `w10-wecken` (mission/wake.cpp; die Vorbereitung legt
// einen Platzhalter an, der nichts weckt).
//
// Befund des Code-Audits nach Welle 9: Die Spielregel "eine eigene Einheit kommt einem Schlafenden nahe, er wacht auf"
// (unit_order_step_41fce0, Flag UnitAsleep 0x100, Meldung "Terran awake" 0x57adb0) stand zweimal in Skripten
// (mission/scripts/c1m3.cpp wake_wounded in 3D gegen jede eigene Einheit, c3m4.cpp in 2D nur gegen das Strike-Team) und
// fehlte überall sonst (c2m6 wartet auf UnitAwake, erzeugt es aber nicht). Sie gehört zu den Einheiten, nicht zu einem
// Missionsskript: WakeSystem läuft je Tick für alle Einsätze in Phase A nach der Bewegung und meldet jedes Wecken als
// EventKind::UnitAwake (unit = Geweckter, other = Wecker). Ob das System das Flag selbst löscht oder das Skript (wie
// C1M3 on_awake bisher), legt die Umsetzung am Original fest und schreibt es hier in den Kopf; doppelt melden darf es
// nicht (Test).
//
// Abstand, Ebene (2D oder 3D) und wer wecken darf, belegt w10-wecken an unit_order_step_41fce0 und seinen Aufrufern;
// bis dahin gilt die Vorgabe unten (Werte aus c1m3_values().wake_distance_sq, vermutet).
#pragma once

#include "game/events.h"
#include "game/units/unit.h"

#include <cstdint>

namespace restta::mission {

struct WakeRules {
    float distance_sq = 4.0f;       // Quadrat des Weckabstands in m² (Vorgabe vermutet, Beleg w10-wecken)
    bool planar = false;            // true: Abstand nur in x/y (C3M4 bisher), false: in 3D (C1M3 bisher)
    bool strike_team_only = false;  // true: nur Einheiten mit UnitStrikeTeam wecken
};

class WakeSystem {
public:
    explicit WakeSystem(WakeRules rules = {}) : rules_(rules) {}

    // Je Tick (Phase A, nach der Bewegung): weckt jede lebende Einheit mit UnitAsleep, der eine lebende, wache
    // Einheit des Spielers nach den Regeln nahe kommt, und meldet UnitAwake. Rückgabe: Zahl der Geweckten.
    int update(game::units::UnitList& units, game::EventQueue& events, uint64_t tick);

    const WakeRules& rules() const { return rules_; }

private:
    WakeRules rules_;
};

}  // namespace restta::mission
