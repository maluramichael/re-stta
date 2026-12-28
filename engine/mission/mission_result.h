// Ergebnis eines Einsatzes für Nachbesprechung und Kampagne (Vorbereitung Welle 7, architektur.md 7).
//
// Eingefroren seit der Vorbereitung von Welle 7. Nur Header (Daten und eine inline-Funktion), damit Engine (app, Paket
// w7-ablauf: erzeugt das Ergebnis beim Ende des Einsatzes) und Front End (ui/frontend, Paket w7-kampagne: wertet es in
// der Nachbesprechung aus) ohne einander bauen.
//
// Original: Der Einsatz schreibt seinen Stand in eine Kopie des Zugs (Block +0x304 des Front Ends), die Nachbesprechung
// übernimmt sie (replace_field18_by_field304_51fce0, debriefing_score_platoon_51f9b0; dateien-formate.md 3.5 Absatz
// Missionsende, ki-missionen.md 3.7 "Debriefing"). Welche Felder einer Unit-Zeile das Original dabei fortschreibt
// (Treffer, Tötungen, Wunden, Beförderung), belegt das Paket w7-kampagne am Nachbau; dieses Ergebnis trägt nur, was der
// Laufzeitzustand des Einsatzes weiß. Was fehlt, ist ein Änderungswunsch im Bericht (Ergänzungen nur additiv).
#pragma once

#include "game/units/unit.h"
#include "game_data/mod_save.h"
#include "mission/mission_task.h"
#include "mission/script.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace restta::mission {

// Ein Soldat des Strike-Teams am Ende des Einsatzes.
struct SoldierResult {
    int32_t platoon_slot = -1;  // Unit::platoon_slot (Zählung wie mission/units.h)
    game::units::UnitId unit = game::units::kNoUnit;
    game::units::TypeId type = game::units::kNoType;
    bool alive = true;
    bool leader = false;  // UnitLeader (Leutnant)
    float health = 1.0f;  // Unit::health am Ende
    float max_health = 1.0f;
    int kills = 0;     // Einheiten der Gegenseite mit Unit::killer == unit, ohne Wanzenlöcher
    int bugholes = 0;  // bugholes, captured, experience: Unit::credit
    int captured = 0;
    int experience = 0;
    bool evacuated = false;  // dead, but fetched by the medevac boat (game/medevac.h)
    uint32_t shots = 0;      // Summe WeaponState::shots
};

struct MissionResult {
    std::string level;  // Name der Leveltabelle ("C1M1A")
    MissionOutcome outcome = MissionOutcome::Running;
    std::string outcome_reason;           // MissionStatus::outcome_reason
    bool training = false;                // MissionHost::training
    double seconds = 0.0;                 // MissionStatus::seconds
    std::vector<SoldierResult> soldiers;  // Strike-Team (Side::Human, platoon_slot >= 0), Reihenfolge Kennung
    int enemies_killed = 0;               // tote Einheiten der Partei Computer
    int soldiers_killed = 0;              // tote Soldaten des Strike-Teams
    int retries = 0;                      // MissionStatus::retries
    uint32_t platoon_medals = 0;          // MissionStatus::platoon_medals
    // What Lua mods keep in the save; none without mod scripts. Shared, not copied: on_mission_end runs after
    // the result is taken and still writes into it.
    std::shared_ptr<game_data::ModSave> mod_save;
};

// Outcome as the Lua events on_mission_end and on_debriefing name it (docs/modding.md).
inline const char* outcome_text_en(MissionOutcome outcome) {
    switch (outcome) {
        case MissionOutcome::Won:
            return "won";
        case MissionOutcome::Lost:
        case MissionOutcome::LieutenantDead:
            return "lost";
        case MissionOutcome::Restart:
            return "restart";
        default:
            return "aborted";
    }
}

// Ergebnis aus dem Laufzeitzustand am Ende des Einsatzes (vor dem Abbau der Szene).
inline MissionResult make_mission_result(const game::units::UnitList& units, const MissionStatus& status,
                                         bool training) {
    namespace u = game::units;
    MissionResult r;
    r.level = status.level;
    r.outcome = status.outcome;
    r.outcome_reason = status.outcome_reason;
    r.training = training;
    r.seconds = status.seconds;
    r.retries = status.retries;
    r.platoon_medals = status.platoon_medals;
    units.for_each([&](const u::Unit& unit) {
        if (unit.side == u::Side::Computer && !unit.alive()) ++r.enemies_killed;
        if (unit.side != u::Side::Human || unit.platoon_slot < 0) return;
        SoldierResult s;
        s.platoon_slot = unit.platoon_slot;
        s.unit = unit.id;
        s.type = unit.type;
        s.alive = unit.alive();
        s.leader = unit.has(u::UnitLeader);
        s.health = unit.health;
        s.max_health = unit.max_health;
        for (const u::WeaponState& w : unit.weapons) s.shots += w.shots;
        s.bugholes = unit.credit.bugholes;
        s.captured = unit.credit.captured;
        s.experience = unit.credit.experience;
        s.evacuated = unit.credit.evacuated;
        if (!s.alive) ++r.soldiers_killed;
        r.soldiers.push_back(s);
    });
    for (SoldierResult& s : r.soldiers) {
        units.for_each([&](const u::Unit& victim) {
            if (!victim.alive() && victim.killer == s.unit && victim.side == u::Side::Computer &&
                victim.type != u::kBugholeType)
                ++s.kills;
        });
    }
    return r;
}

}  // namespace restta::mission
