// Zähler für die Hilfen eines Laufs (Handbuch 30: "Jede verbliebene Hilfe wird gezählt und im README genannt, Ziel
// null"; Handbuch 31: die Einblendung des Schaufensters zeigt ihre Zahl).
//
// Eine Hilfe ist alles, was einen Lauf leichter macht, als es ein Spieler vom Programmstart aus hat:
//   - fester Seed: --seed (der Zufall des Gefechts ist festgelegt; Handbuch 30 verlangt mehrere Startwerte zu messen),
//   - Direktstart: --mission, --sweep, --replay (kein Weg durch Launcher, Hauptmenü, Profil und Einsatzwahl),
//   - Eingriff in Daten: --platoon (fester Trupp statt des Zugs der Kampagne),
//   - Cheat: ein benutzter Entwicklerbefehl (teleport, god; nur mit --dev),
//   - Zustandswissen: eine Zeile der Route, die etwas liest, das ein Spieler nicht sieht (waitfor state, Kennung statt
//     Name, Zielsuche im Programm; app/route.h). Der Text nennt die Zeile ("... (02_c1m2:14)"): jede Zeile zählt.
// Zählen tut jede Art und jeder Text einmal; --dev allein ist keine Hilfe, erst der benutzte Befehl.
//
// Nur Rechnung, kein Fenster: Tests in tests/app/test_help_counter.cpp.
#pragma once

#include "app/command_line.h"

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::app {

enum class HelpKind : uint8_t { FixedSeed, DirectStart, DataTamper, Cheat, Insight };

// "fester Seed", "Direktstart", "Eingriff in Daten", "Cheat", "Zustandswissen".
std::string_view help_kind_name(HelpKind kind);

struct Help {
    HelpKind kind = HelpKind::FixedSeed;
    std::string what;  // Schalter bzw. Befehl, z.B. "--seed 5"
};

class HelpCounter {
public:
    // true, wenn die Hilfe neu war (gleiche Art und gleicher Text zählen nur einmal).
    bool add(HelpKind kind, std::string_view what);
    // Hilfen, die die Startschalter selbst bedeuten (siehe Kopf). Mehrfaches Aufrufen ändert nichts.
    void add_from_command_line(const CommandLine& cl);
    // Ein Entwicklerbefehl wurde benutzt ("teleport", "god"): je Befehlsname einmal.
    bool add_cheat(std::string_view command);
    // Alle Hilfen von other dazunehmen (Hilfen einer Route, app/route.h); Doppelte zählen einmal.
    void merge(const HelpCounter& other);

    int count() const { return static_cast<int>(items_.size()); }
    int count(HelpKind kind) const;
    std::span<const Help> items() const { return items_; }

    // "Hilfen: 0" bzw. "Hilfen: 3 (fester Seed 1, Direktstart 1, Cheat 1)", Arten ohne Hilfe fehlen.
    std::string summary() const;

private:
    std::vector<Help> items_;
};

}  // namespace restta::app
