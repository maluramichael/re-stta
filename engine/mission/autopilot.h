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
//                              squad:N, special bzw. rifles (Waffe in der Hand Sonderwaffe oder nicht, seit der
//                              Integration von Welle 9), Liste mit Komma ("unit:14,unit:15"). Wählbar wie im HUD:
//                              lebende, eigene Einheiten ohne UnitHidden und UnitNoSelect; die übrigen entfallen (auch
//                              alle: dann ist nichts gewählt). Unbekannte Kennung oder unbekanntes Label ist ein
//                              Fehler.
//   order move X,Y [F]         Bewegen der Auswahl zum Weltpunkt (Bodenhöhe aus der Welt; "X,Y,Z" wie bei "nodes"
//                              geht auch, Z zählt nicht). F = Formation 0..7 wie die HUD-Knöpfe form_1..8; ohne F die
//                              zuletzt mit "order formation" gesetzte, sonst keine
//   order attack ZIEL | X,Y    Angriff der Auswahl auf eine Einheit (auch Strukturen wie Wanzenlöcher); X,Y is the
//                              attack button with a click on the ground: the enemy within 5 m, else no order
//   order artillery ZIEL | X,Y one shot of the launcher (or flamer) in hand at the target or at the ground (event
//                              SpecialCommand like key F and a click)
//   order follow ZIEL | order stop | order hold | order behaviour normal|stealth|aggressive|berserk
//   order weapon 1|2           Waffe des Platzes in die Hand wie die HUD-Knöpfe weapon_1/2 (seit Integration Welle 9)
//   order heal|repair ZIEL     Sanitäter bzw. Combat Engineer der Auswahl behandeln ZIEL (Ereignis SpecialCommand wie
//                              Taste H und Klick)
//   order airstrike ZIEL|X,Y   Luftschlag des gewählten Leutnants (Ereignis SpecialCommand wie Strg+A und Klick)
//   order mines X,Y | order detonate   selected Combat Engineers lay mines at the point or blow theirs up (event
//                              SpecialCommand like key L and a click, or key D)
//   order cloak                selected MISt soldiers turn their cloak on or off (event SpecialCommand like key J)
//   order shield               selected command suits and psychics raise or drop their dome (like key Q)
//   order sense|shadow         selected psychics sense bugs (like Ctrl+E) or turn their shadow over (like J)
//   order control ZIEL         a selected psychic takes over a bug (like K and a click)
//   order medevac unit:ID      a selected medic calls the boat for a fallen soldier (event SpecialCommand like
//                              Ctrl+H and a click on the body)
//   order use ZIEL             bedienbares Ziel anklicken (Tor in C2M1, Geschütz; UnitUsable), ohne Auswahl, Ziel wie
//   bei attack order formation F          Formation für die folgenden Bewegungen (meldet HudState wie der HUD-Knopf)
//                              ZIEL: unit:ID, label:NAME oder nearest:bug|fighter|type:N|bughole|structure (nächster
//                              lebender Gegner zum Schwerpunkt der Auswahl, ohne Auswahl des Teams). Ist das Ziel tot,
//                              verborgen oder keins da, geschieht wie beim Klick nichts ("einheiten: 0").
//   team                       je Soldat des Strike-Teams: Kennung, Lage, Gesundheit, Auftrag, Ziel (nur lesen),
//                              dahinter lebend, tot, gewählt, in_bewegung (Auftrag Bewegen oder unterwegs),
//                              schwerpunkt
//   nearest bug|fighter|type:N|bughole|structure [X,Y] [R]   nächster lebender Gegner zum Schwerpunkt des Teams bzw.
//   zum Punkt
//                              ("kennung: -" ohne Treffer). fighter: Bugs, die kämpfen (ohne Arbeiter 0x1b und Fangbug
//                              0x10). Mit RADIUS meldet die Ausgabe "innerhalb: ja|nein" (steht der nächste so nah?).
// Entwicklerbefehle, nur mit --dev (nie in Abnahmeläufen; jede Benutzung schreibt "Entwicklerbefehl: ..." ins Log und
// markiert den Einsatz, sein Ergebnis trägt dann "(dev)"):
//   teleport unit:ID X,Y       Einheit ohne Überblendung versetzen (Unit::place)
//   god on|off                 Strike-Team unverwundbar (UnitInvulnerable); off nimmt nur zurück, was on gesetzt hat
// Warten auf Befehlsausgaben meldet der Autopilot als eigenen Befehl an (Outcome::pending, core/debug_script.h):
//   waitcmd "BEFEHL" "TEXT" [T]   bis die Ausgabe von BEFEHL den TEXT enthält (Zeitüberschreitung T wie waitfor)
// Ablaufsteuerung der Skripte (repeat N ... end, while cmd "BEFEHL" "TEXT" ... end, if cmd ... else ... end) liegt in
// core/debug_script.h (w9-autopilot); die Integration hängt sie in debug::Runner ein (core/debug_commands.* gehört
// keinem Paket, fast jedes Paket linkt es).
#pragma once

#include "core/debug_commands.h"
#include "core/math.h"
#include "core/result.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/commands.h"

#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace restta::nav {
class NavMesh;
}

namespace restta::mission {

// Zahl der Formationen eines Spielers (HUD-Knöpfe form_1..8, ui::ingame::kFormCount; ein Test hält beide gleich).
inline constexpr int kAutopilotFormations = 8;

class Autopilot {
public:
    using GroundFn = std::function<std::optional<float>(float x, float y)>;

    // units, sink, events leben länger als der Autopilot (MissionRuntime). mesh darf nullptr sein. dev: --dev.
    Autopilot(game::units::UnitList& units, CommandSink& sink, game::EventQueue& events, const nav::NavMesh* mesh,
              GroundFn ground, bool dev);
    // Nach Entwicklerbefehlen steht am Ende des Einsatzes eine Warnung im Log.
    ~Autopilot();
    Autopilot(const Autopilot&) = delete;
    Autopilot& operator=(const Autopilot&) = delete;
    Autopilot(Autopilot&&) = delete;
    Autopilot& operator=(Autopilot&&) = delete;

    // Befehle oben an reg anmelden (die Engine über debug::active(), Tests mit eigenem Register).
    void register_debug(debug::Registry& reg);
    // Ein Entwicklerbefehl wurde benutzt (Ergebnis "(dev)").
    bool dev_used() const { return dev_used_; }
    // Sperre der Eingabe (Kamerafahrt, Sequenz): liefert input_open false, tun select und order nichts, wie ein Klick
    // eines Spielers in dieser Zeit ("eingabe: gesperrt"). Ohne Aufruf ist die Eingabe immer offen.
    void set_input_gate(std::function<bool()> input_open) { input_open_ = std::move(input_open); }

private:
    debug::Outcome select(const debug::Args& args, debug::Output& out);
    debug::Outcome order(const debug::Args& args, debug::Output& out);
    debug::Outcome formation(const debug::Args& args, debug::Output& out);
    debug::Outcome move(const debug::Args& args, debug::Output& out);
    debug::Outcome attack(const debug::Args& args, debug::Output& out);  // "attack" and "follow"
    debug::Outcome stop(const debug::Args& args, debug::Output& out);    // "stop" and "hold"
    debug::Outcome behaviour(const debug::Args& args, debug::Output& out);
    debug::Outcome weapon(const debug::Args& args, debug::Output& out);
    debug::Outcome treat(const debug::Args& args, debug::Output& out);
    debug::Outcome airstrike(const debug::Args& args, debug::Output& out);
    debug::Outcome mines(const debug::Args& args, debug::Output& out);
    debug::Outcome launch(const debug::Args& args, debug::Output& out);  // "microrockets" and "artillery"
    debug::Outcome snipe(const debug::Args& args, debug::Output& out);
    debug::Outcome spycam(const debug::Args& args, debug::Output& out);
    debug::Outcome cloak(const debug::Args& args, debug::Output& out);
    debug::Outcome shield(const debug::Args& args, debug::Output& out);
    debug::Outcome psychic(const debug::Args& args, debug::Output& out);  // "sense", "control" and "shadow"
    debug::Outcome medevac(const debug::Args& args, debug::Output& out);
    debug::Outcome use(const debug::Args& args, debug::Output& out);
    debug::Outcome team(const debug::Args& args, debug::Output& out) const;
    debug::Outcome nearest(const debug::Args& args, debug::Output& out) const;
    debug::Outcome teleport(const debug::Args& args, debug::Output& out);
    debug::Outcome god(const debug::Args& args, debug::Output& out);

    // Ziel eines Befehls. Fehler: Schreibweise, nie vergebene Kennung, unbekanntes Label. kNoUnit mit Grund in why:
    // niemand da, den ein Spieler anklicken könnte.
    Result<game::units::UnitId> target(std::string_view word, std::string& why) const;
    Result<game::units::UnitId> target_unit(std::string_view digits, std::string& why) const;
    Result<game::units::UnitId> target_label(std::string_view label, std::string& why) const;
    Result<game::units::UnitId> target_nearest(std::string_view kind_word, std::string& why) const;
    // Adds the units one word of "select" means to wanted; the text of the error without it.
    std::optional<std::string> add_selection(std::string_view item, std::vector<game::units::UnitId>& wanted) const;
    // Bodenpunkt aus "X,Y" bzw. "X,Y,Z".
    Result<vec3> ground_point(std::string_view word) const;
    // Befehl an die Senke, Ausgabe der betroffenen und übergangenen Einheiten der Auswahl.
    void issue(const Command& cmd, debug::Output& out);
    bool locked(debug::Output& out) const;

    game::units::UnitList& units_;
    CommandSink& sink_;
    game::EventQueue& events_;
    const nav::NavMesh* mesh_ = nullptr;
    GroundFn ground_;
    bool dev_ = false;
    bool dev_used_ = false;
    int formation_ = -1;  // "order formation", wie Hud::formation
    std::function<bool()> input_open_;
    std::vector<game::units::UnitId> god_;   // Einheiten, die "god on" unverwundbar gemacht hat
    std::vector<debug::Registration> regs_;  // zuletzt: meldet vor allem anderen ab
};

}  // namespace restta::mission
