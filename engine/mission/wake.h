// Wecken schlafender Einheiten (Vorbereitung Welle 10, architektur.md 7, Entscheidung 13.75; Umsetzung w10-wecken in
// mission/wake.cpp). Eingefroren: Signaturen nicht ändern.
//
// Die Regel gehört zu den Einheiten, nicht zu einem Missionsskript: WakeSystem läuft je Tick für alle Einsätze in
// Phase A nach der Bewegung und meldet jedes Wecken als EventKind::UnitAwake (unit = Geweckter, other = Wecker).
//
// ---------------------------------------------------------------- Belege (Nvidia-Stand, Nachbau src/re/game)
//
// Aufruf: die Nachrichtenfunktionen der acht Infanterieklassen 0xc8 bis 0xcd, 0xd5 und 0xe5 (entry_c8_message_413930
// ... entry_e5_message_40a2b0; Klassenkennung des Typkatalogs 200 bis 205, 213, 229: alle Anzüge und Terraner samt
// Zivilisten und Zombies, keine Bugs und Fahrzeuge). Bei Nachricht 0x213 (je Bild, object_message_tree_497d00) und
// Animationszustand ungleich 8 und 9 (Sterben, tot) läuft bei gesetztem Steuerfeld +0x7c (Wert von Nachricht 0x225)
// unit_order_step_41fce0 statt unit_command_update_424f70.
//
// Bedingungen in unit_order_step_41fce0 (0x41fcea bis 0x41fd99):
//   - Flag +0x18 Bit 0x1000000 (schläft; Nachricht 0x225, unit_message_427ad0 L_427bf8),
//   - Steuerfeld +0x228 == 0 (Nachricht 0x226, "DormantActivity" der Datendateien; ungleich 0: nie durch Nähe),
//   - 0x5b7e84 == 1 (Einsatz läuft, gesetzt bei 0x4ef90e),
//   - Kandidat aus der Wahrnehmungsliste +0xf0 (Zahl +0xf4): Spielermaske +0x14 überschneidet die Maske der eigenen
//     Spielerliste (a1 + 8), also gleiche Partei; nicht er selbst; Kennung nicht in der Ignorierliste +0x22c (Zahl
//     +0x24c, Nachricht 0x227); Abstand² in 3D (vec3_dist_sq_53c960 der Lagen +0x20) höchstens 0x55c318 = 100.0, also
//     10 m. Der erste Treffer zählt.
// Die Wahrnehmungsliste (grid_collect_in_range_497ac0, entry_89_message_497f50) reicht bis Attribut RANGE des
// Schläfers plus SIZE des anderen; ihre Ausschlussmaske +0x3c ist bei diesen Klassen 0x88 (unit_ai_init_4299a0), im
// Original wecken also auch schlafende Einheiten derselben Partei. Skripte verhindern das mit 0x227
// (send_227_to_group_4c9c50, send_227_to_object_4df480).
//
// Wirkung: Liegt die Einheit verwundet (+0x2c Bit 0x20, Nachricht 0x41e 1), steht sie erst auf (0x41e 0), dann folgt
// am Ereignis der Animation dasselbe (unit_event_cb_4207c0). Mit den Bits aus +0x28 (Nachricht 0x41c verodert sie,
// Vorgabe 0 aus unit_ai_init_4299a0):
//   ohne 0x40000  Eintrag im Zug anlegen (entity_create_7b_41fc80, unit_slot_assign_4f1fa0), danach 0x11f an UNIMAN
//   mit  0x80000  Meldung 0x927 an die Mission (in den Skripten "Terran awake", z.B. 0x57adb0)
//   immer         0x225 mit 0 an sich selbst: die Regel selbst beendet den Schlaf
// Einen Ton spielt die Regel nicht (C1M3 spielt 0x183 im Skript).
//
// Werte der Skripte und Daten: C1M3 0x226 0 und 0x41c 0xc0000 (c1m3_create_in_game_units_4b4070), C1M1C Reid 0x226 0
// und 0x41c 0x80000. DormantActivity 1 steht in den Datendateien von C1M7, C2M4, C2M6, C2M7, C3M3 und C3M4: Solche
// Einheiten weckt ihr Skript direkt (0x225 mit 0, ohne 0x927) oder es gibt sie erst für die Nähe frei: C2M4 Munroe
// 0x226 0 und 0x41c 0x80000 (world_icon_at_object_4c9ce0), C3M4 Cheng nach dem Ausstieg 0x226 0 und 0x41c 0xc0000
// (unit_dispatch_226_41c_4de710), beide mit ihren Begleitern in der Ignorierliste (c2m4_find_special_units_4c7460,
// c3m4_find_special_units_4de220). C1M3 und C3M1 nennen keine DormantActivity.
//
// ---------------------------------------------------------------- Umsetzung
//
// Schläfer: lebende Einheit der Art Soldier (Typen 92 bis 142 und 211 bis 213) mit UnitAsleep und ohne UnitHidden,
// UnitInvulnerable und UnitScripted, deren letzte DormantActivity 0 ist. Wecker: andere lebende, wache, sichtbare
// Einheit derselben Partei (nicht Art Object) im Abstand der Regeln. Das System löscht UnitAsleep selbst und meldet
// UnitAwake für jede geweckte Einheit; weil das Flag vor der Meldung fällt, kommt sie nie doppelt. Wer die Einheit ins
// Strike-Team nimmt, Ton und Symbol setzt, bleibt beim Missionsskript.
//
// DormantActivity: Unit hat kein Feld dafür. Das System liest EventKind::UnitControl mit a =
// kUnitControlDormantActivity und b = Wert (Nachricht 0x226) aus der Warteschlange, bis zum Ende von Welle 10 auch die
// alte Marke "c1m7_unit_msg" (13.73); ohne Meldung gilt 0.
//
// ABWEICHUNG: UnitHidden, UnitInvulnerable und UnitScripted halten einen Schläfer fest. Die Engine drückt damit aus,
//   dass ein Skript die Einheit führt (verborgen, an Bord, geschützt), wo das Original DormantActivity 1 setzt.
// ABWEICHUNG: Wer selbst schon geschlafen hat, weckt nur als Mitglied des Strike-Teams; Schlafende wecken nie. Das
//   ersetzt die Ignorierliste 0x227, mit der die Skripte verhindern, dass schlafende Gruppen und Begleiter einander
//   wecken.
// ABWEICHUNG: Die Reichweite der Wahrnehmung (RANGE, bei einigen Anzügen 0) begrenzt das Wecken nicht; es gelten
//   immer die 10 m. Eine verwundete Einheit erwacht ohne Animation des Aufstehens sofort. UnitAwake kommt für jede
//   geweckte Einheit, nicht nur mit Bit 0x80000; Leser filtern nach der Kennung. Den Zugeintrag ohne Bit 0x40000
//   legt das System nicht an (in den belegten Skripten betrifft das Reid in C1M1C).
#pragma once

#include "game/events.h"
#include "game/units/unit.h"

#include <cstdint>
#include <vector>

namespace restta::mission {

// Nummer des Steuerblocks von EventKind::UnitControl (a): DormantActivity, Nachricht 0x226; b = Wert.
inline constexpr int32_t kUnitControlDormantActivity = 0x226;

struct WakeRules {
    float distance_sq = 100.0f;     // Quadrat des Weckabstands in m² (0x55c318)
    bool planar = false;            // true: Abstand nur in x/y; das Original misst in 3D (0x41fd71)
    bool strike_team_only = false;  // true: nur Einheiten mit UnitStrikeTeam wecken; das Original: jede der Partei
};

class WakeSystem {
public:
    explicit WakeSystem(WakeRules rules = {}) : rules_(rules) {}

    // Je Tick (Phase A, nach der Bewegung): weckt jede lebende Einheit mit UnitAsleep, der eine lebende, wache
    // Einheit des Spielers nach den Regeln nahe kommt, und meldet UnitAwake. Rückgabe: Zahl der Geweckten.
    // Ein WakeSystem gehört zu genau einem Einsatz (es merkt sich Kennungen).
    int update(game::units::UnitList& units, game::EventQueue& events, uint64_t tick);

    const WakeRules& rules() const { return rules_; }

private:
    struct Memory {
        bool slept = false;  // hat in diesem Einsatz geschlafen
        bool held = false;   // letzte DormantActivity ungleich 0
    };

    Memory& memory(game::units::UnitId id);
    Memory recall(game::units::UnitId id) const;
    bool may_wake(const game::units::Unit& waker, const game::units::Unit& sleeper) const;

    WakeRules rules_;
    std::vector<Memory> memory_;  // Index = UnitId
    uint64_t cursor_ = 0;         // Lesezeiger der Ereignisse
};

}  // namespace restta::mission
