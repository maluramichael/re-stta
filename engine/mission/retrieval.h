// Rückholzonen und Rückholung des Strike-Teams (MISSCONT; Vorbereitung Welle 8, architektur.md 7; Umsetzung Paket
// w8-rueckholung).
//
// Eingefroren seit der Vorbereitung von Welle 8. Im Original führt die Missionssteuerung eine Tabelle der Zonen
// (0x5b8620, Einträge über table_add_entry_4f2a80 mit dem Knoten "RZone", "RWall", "RDoor", "T1DOOR" ...; Zähler
// rzone_table_update_4f2b10) und prüft je Bild table_entries_update_4f2ea0: Zone aktiv (table_entry_flag4_set_4f2d00),
// Leutnant (erster Platz des Strike-Teams) höchstens 40 m vom Knoten (Abstand² <= 1600, 0x55c8b0) und kein Gegner in der
// Zone (Wert +8 des Eintrags, vermutet), dann table_entry_set_state_4f3020 Zustand 3 und owner_flag28_bit8_4aded0(1):
// der Sonderbefehl "call retrieval" (0x56c96c) wird frei. Der Leutnant ruft ihn, das HUD schickt 0x928 an die Mission,
// das Skript startet die Sequenz des Rückholboots; ist es gelandet (0x917), öffnet das Skript die Zone
// (missioncont_unlock_rzone_4f3180) und Soldaten in der Zone gehen an Bord (Flags 0x1000000/0x4000;
// missioncont_count_unit_4f3470 zählt die übrigen draußen). Sperren: misscont_lock_rzone_4f3290, abschalten:
// table_entry_deactivate_4f2da0.
//
// Schnittstelle (Entscheidung 13.27):
//   ein   RetrievalZone (a = RetrievalAction, b = Schalter, text = Notiz, pos), RetrievalCalled (vom HUD),
//         RetrievalBoatLanded (vom Abspieler der Sequenzen)
//   aus   RetrievalState (a = Index der Zone, b = RetrievalZoneState) bei jeder Änderung, UnitRetrieved (unit, a = Zone)
// Zurückgeholte Einheiten bekommen UnitHidden und UnitNoSelect und zählen nicht mehr als draußen; ob das Original sie
// entfernt oder nur verbirgt, belegt das Paket (Nachbesprechung braucht sie im Ergebnis als lebend).
//
// Debug: Befehl "retrieval" (nur lesen): je Zone Notiz, Lage, Zustand, Schalter, drinnen, zurückgeholt; dazu
// "ruf_frei: ja|nein" und "draußen: N".
#pragma once

#include "core/debug_commands.h"
#include "core/math.h"
#include "game/events.h"
#include "game/units/unit.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::mission {

// GameEvent::a von RetrievalZone. Die Skripte von Welle 7 nutzten je Level eigene Nummern; diese gilt für alle.
enum class RetrievalAction : int32_t {
    Create = 1,      // table_add_entry_4f2a80: Zone am Knoten anlegen (b = Schalter des Eintrags)
    Activate = 2,    // table_entry_flag4_set_4f2d00: Zone aktiv, Leutnant darf rufen, sobald er nah ist
    Deactivate = 3,  // table_entry_deactivate_4f2da0
    Lock = 4,        // misscont_lock_rzone_4f3290: Zone zu (Wände bzw. Türen im Wegnetz gesperrt)
    Unlock = 5,      // missioncont_unlock_rzone_4f3180: Zone offen, Soldaten darin gehen an Bord
};

// GameEvent::b von RetrievalState (table_entry_set_state_4f3020; 2 und 3 belegt, 0 und 1 vermutet).
enum class RetrievalZoneState : int32_t {
    Off = 0,       // angelegt, nicht aktiv
    Waiting = 1,   // aktiv, Leutnant zu weit weg
    Blocked = 2,   // aktiv, Gegner in der Zone
    Ready = 3,     // aktiv, Leutnant nah, frei: "call retrieval" frei
    Open = 4,      // offen (Unlock), Rückholung läuft (eigene Erweiterung, im Original Bit des Eintrags)
};

struct RetrievalZone {
    int index = 0;
    std::string note;          // Notiz des Knotens
    vec3 position;
    uint32_t flags = 0;        // Schalter aus RetrievalZone::b
    bool active = false;
    bool locked = false;
    RetrievalZoneState state = RetrievalZoneState::Off;
    int inside = 0;            // Mitglieder des Strike-Teams in der Zone
    int retrieved = 0;         // davon an Bord
};

class Retrieval {
public:
    static constexpr float kLeaderRange = 40.0f;  // sqrt(0x55c8b0 = 1600)

    struct Hooks {
        // Lage eines Knotens mit Notiz (ScriptHost::node_position); leer: nur pos aus dem Ereignis.
        std::function<std::optional<vec3>(std::string_view note)> node_position;
        // Liegt p in der Zone (Region des Knotens im Wegnetz, vermutet)? leer: Abstand zum Knoten höchstens kLeaderRange.
        std::function<bool(const RetrievalZone& zone, vec3 p)> inside;
    };

    // units und events müssen länger leben. Ohne debug::active() keine Anmeldung von "retrieval".
    Retrieval(game::units::UnitList& units, game::EventQueue& events, Hooks hooks = {});
    ~Retrieval();
    Retrieval(const Retrieval&) = delete;
    Retrieval& operator=(const Retrieval&) = delete;

    // Je Tick in Phase D nach dem Abspieler der Sequenzen.
    void tick(double seconds);

    // Sonderbefehl "call retrieval" frei (owner_flag28_bit8_4aded0(1)); für das HUD je Tick.
    bool call_enabled() const;
    // Mitglieder des Strike-Teams, die leben und nicht an Bord sind (missioncont_count_unit_4f3470).
    int strike_team_outside() const;
    std::span<const RetrievalZone> zones() const;

    void register_debug(debug::Registry& registry);
    std::vector<std::string> debug_lines() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// Kurzform für Skripte: RetrievalZone schicken.
inline uint64_t retrieval_zone(game::EventQueue& events, RetrievalAction action, std::string_view note,
                               vec3 position = {}, int32_t flags = 0) {
    game::GameEvent e;
    e.kind = game::EventKind::RetrievalZone;
    e.a = static_cast<int32_t>(action);
    e.b = flags;
    e.text = std::string(note);
    e.pos = position;
    return events.push(std::move(e));
}

}  // namespace restta::mission
