// Autopilot: Spielerbefehle aus Skripten statt Mausklicks (seit der Vorbereitung von Welle 9, Entscheidung 13.46,
// Handbuch 29; eingefroren, Umsetzung w9-autopilot in mission/autopilot.cpp, Platzhalter meldet keine Befehle an).
//
// Die Befehle erzeugen genau die mission::Command, die HUD und Gesten erzeugen (from_player = true, dieselben Prüfungen
// in apply_command: nur lebende, eigene, wählbare Einheiten ohne UnitScripted). Sie sind Befehle eines Spielers und in
// Abnahmeläufen erlaubt (13.46 ergänzt 13.13); sie lesen keinen verborgenen Zustand, den ein Spieler nicht sieht,
// außer Kennungen und Lagen, die auch "units" und "nodes" zeigen. Wahl der Einheiten setzt UnitSelected wie das HUD.
//
// Befehle (Debug-Schnittstelle, docs/engine.md "Speed-Modus"; Ausgabe "schlüssel: wert"):
//   select WER                 Auswahl ersetzen. WER: team (lebendes Strike-Team), leader, unit:ID, label:NAME,
//                              squad:N, Liste mit Komma ("unit:14,unit:15")
//   order move X,Y [F]         Bewegen der Auswahl zum Weltpunkt (Bodenhöhe aus der Welt), F = Formation 0..3
//   order attack unit:ID       Angriff der Auswahl auf eine Einheit (auch Strukturen wie Wanzenlöcher)
//   order follow unit:ID | order stop | order behaviour normal|stealth|aggressive|berserk | order formation F
//   team                       je Soldat des Strike-Teams: Kennung, Lage, Gesundheit, Auftrag, Ziel (nur lesen)
//   nearest bug|bughole|structure [X,Y]   nächster lebender Gegner zum Schwerpunkt des Teams bzw. zum Punkt
// Entwicklerbefehle, nur mit --dev (nie in Abnahmeläufen; jede Benutzung schreibt "Entwicklerbefehl: ..." ins Log und
// markiert den Einsatz, sein Ergebnis trägt dann "(dev)"):
//   teleport unit:ID X,Y       Einheit ohne Überblendung versetzen (Unit::place)
//   god on|off                 Strike-Team unverwundbar (UnitInvulnerable)
// Warten auf Befehlsausgaben meldet der Autopilot als eigenen Befehl an (Outcome::pending):
//   waitcmd "BEFEHL" "TEXT" [T]   bis die Ausgabe von BEFEHL den TEXT enthält (Zeitüberschreitung T wie waitfor)
// Ablaufsteuerung der Skripte (repeat N ... end, while cmd "BEFEHL" "TEXT" ... end, if cmd ... else ... end) liegt in
// core/debug_script.h (w9-autopilot); die Integration hängt sie in debug::Runner ein (core/debug_commands.* gehört
// keinem Paket, fast jedes Paket linkt es).
#pragma once

#include "core/debug_commands.h"
#include "core/math.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/commands.h"

#include <functional>
#include <optional>
#include <vector>

namespace restta::nav {
class NavMesh;
}

namespace restta::mission {

class Autopilot {
public:
    using GroundFn = std::function<std::optional<float>(float x, float y)>;

    // units, sink, events leben länger als der Autopilot (MissionRuntime). mesh darf nullptr sein. dev: --dev.
    Autopilot(game::units::UnitList& units, CommandSink& sink, game::EventQueue& events, const nav::NavMesh* mesh,
              GroundFn ground, bool dev);
    Autopilot(const Autopilot&) = delete;
    Autopilot& operator=(const Autopilot&) = delete;

    // Befehle oben an reg anmelden (die Engine über debug::active(), Tests mit eigenem Register).
    void register_debug(debug::Registry& reg);
    // Ein Entwicklerbefehl wurde benutzt (Ergebnis "(dev)").
    bool dev_used() const { return dev_used_; }

private:
    game::units::UnitList& units_;
    CommandSink& sink_;
    game::EventQueue& events_;
    const nav::NavMesh* mesh_ = nullptr;
    GroundFn ground_;
    bool dev_ = false;
    bool dev_used_ = false;
    std::vector<debug::Registration> regs_;
};

}  // namespace restta::mission
