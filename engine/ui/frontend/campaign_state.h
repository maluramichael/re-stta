// Kampagnenzustand des Front Ends (CampaignState) und was die Kampagne zuletzt getan hat (CampaignInfo), aus
// frontend_screen.h, das beide im FrontEndContext hält.
#pragma once

#include "game_data/platoon_file.h"

#include <optional>
#include <string>

namespace restta::ui::frontend {

// Kampagnenzustand
// Was das Original in Globals und im Block des Front Ends hält: 0x5bb1a4 (Training), Block +0x18 (der Zug aus der
// Datei 0x5bb1a8), Block +0x20 (Vorlage des neuen Zugs aus 0x5266f0). Die Mission ist immer der Name +0xd8 des Zugs
// ("CurrentLevel"); keine Seite wählt sie, 0x28 bestätigt sie mit LaunchTeam.
struct CampaignState {
    bool training = false;                          // 0x5bb1a4 == 1
    std::optional<game_data::PlatoonFile> platoon;  // geladener Zug (Weiterspielen, Laden)
    std::string level;                              // Name +0xd8 des Zugs, z.B. "C1M1A" oder "c1m2"
    std::string lieutenant;                         // Vorlage +0x00 (aus dem Eingabefeld 0x19)
    std::string platoon_name;                       // Vorlage +0x40 (aus dem Eingabefeld 0x18)
    int insignia = 0;                               // Vorlage +0x80: Zugabzeichen (NP_PlatoonLeft/Right, 0..8)
    int profile = 0;                                // Vorlage +0x84: Gesicht des Leutnants (NP_NameLeft/Right, 2..0x13)
};

// Was die Kampagne zuletzt getan hat (Befehl campaign, seit Welle 7).
struct CampaignInfo {
    std::string last_level;  // Level des letzten Ergebnisses (FrontEndHost::last_mission_result)
    std::string outcome;     // Ausgang des letzten Einsatzes ("Sieg", "Niederlage" ...), leer ohne Ergebnis
    bool debriefed = false;  // Nachbesprechung hat den Zug fortgeschrieben
    int score = 0;           // Punkte der letzten Nachbesprechung (score_rating_4b18f0)
    bool points_awarded = false;
    int recruits = 0;
    int fallen = 0;
    std::string next_level;  // Level nach der Nachbesprechung
    // Seit Welle 8: offener Bildschirm des Kampagnenwegs ("Übersicht", "Besprechung", "Nachbesprechung", "Ausrüstung")
    // und der Knopf, der dort weiterführt (Steuername für click, oder "key Space"); leer außerhalb.
    std::string page;
    std::string next_click;
};

}  // namespace restta::ui::frontend
