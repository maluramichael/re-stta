// Was nur Skripte von Kapitel 2 brauchen (Entscheidung 13.79): der Spiegel der Tore (C2M1, C2M3) und die Fragen nach
// Pionieren (C2M2, C2M4) und nach der Ausrüstung des Trupps (C2M1). Die gemeinsame Grundklasse steht in
// chapter_script.h.
#pragma once

#include "game/units/unit.h"
#include "mission/script.h"

#include <cstdint>
#include <optional>

namespace restta::mission::scripts {

// Direction of a door command: 0x23b opens, 0x23c closes.
enum class DoorMove : uint8_t { Close, Open };

// An icon of the tactical map is shown or hidden (C2M1, C2M3, C2M5, C2M7).
enum class Icon : uint8_t { Hide, Show };

// Spiegel eines Tors der Klasse 0xc1 (fn_46f6c0): Die Engine hat keine Türklasse; das Skript führt Zustand und Dauer
// der Animation selbst und erzeugt daraus die Meldung 0x921 (event_door_921_46f500, offen bzw. zu).
struct C2Door {
    enum class State : uint8_t { Closed, Opening, Open, Closing, Destroyed };
    State state = State::Closed;
    bool usable = false;  // 0x241: der Spieler darf es bedienen
    double left = 0.0;

    // 0x23b (open) bzw. 0x23c: false, wenn zerstört oder schon in dieser Richtung.
    bool command(DoorMove move, double seconds);
    // Zeit weiterführen; ist die Bewegung fertig: true = offen, false = zu.
    std::optional<bool> step(double seconds);
};
// Dauer der Türanimation (vermutet; die Spur des Modells ist nicht gelesen).
inline constexpr float kC2DoorSeconds = 3.0f;

// Trägt ein lebendes Mitglied des Strike-Teams eine Waffe mit Typ von first bis last?
bool c2m_team_has_weapon(ScriptHost& host, game::units::TypeId first, game::units::TypeId last);

// Pionier: Typ 0x74/0x75 (count_units_74_75_4c4e90 liest +0x1c). ABWEICHUNG: Die Engine legt die Pionierrolle als
// Ausrüstung in einen Waffenplatz (Pflichtausrüstung, 13.23) und lässt den Typ des Soldaten; darum zählen beide.
bool c2m_engineer(const game::units::Unit& u);

}  // namespace restta::mission::scripts
