// Rückholzonen und Rückholung des Strike-Teams (MISSCONT; Vorbereitung Welle 8, architektur.md 7; Umsetzung Paket
// w8-rueckholung, Belege und Feldtabelle im Kopf von retrieval.cpp).
//
// Eingefroren seit der Vorbereitung von Welle 8. Im Original führt die Missionssteuerung eine Tabelle der Zonen
// (0x5b8620, höchstens 5 Einträge zu 0x14 Byte über table_add_entry_4f2a80 mit dem Knoten "RZone" bzw. dem ersten
// Nachbarn "RZone" einer Tür wie "RDoor", "T1DOOR"; Zähler rzone_table_update_4f2b10) und prüft je Bild
// table_entries_update_4f2ea0: Zone aktiv (table_entry_flag4_set_4f2d00), Leutnant (erster Platz des Strike-Teams)
// höchstens 40 m vom Knoten (Abstand² im Raum <= 1600, 0x55c8b0) und Wert +8 des Eintrags 0, dann
// table_entry_set_state_4f3020 Zustand 3 und owner_flag28_bit8_4aded0(1): der Sonderbefehl "call retrieval" (0x56c96c)
// wird frei. Wert +8 zählt Terraner (Flag 0x10000, auch das Strike-Team und der Leutnant selbst) in der Region der Zone
// (Befund w8-rueckholung; vorher hier als "Gegner" vermutet): die Landefläche muss frei sein ("Clear The Retrieval
// Zone!", Locale 0x1dd). Der Leutnant ruft, das HUD schickt 0x928 an die Mission, das Skript startet die Sequenz des
// Rückholboots; danach öffnet das Skript die Zone (missioncont_unlock_rzone_4f3180) und Soldaten in der Zone gehen an
// Bord (missioncont_count_unit_4f3470). Sperren: misscont_lock_rzone_4f3290, abschalten: table_entry_deactivate_4f2da0.
//
// Schnittstelle (Entscheidung 13.27):
//   ein   RetrievalZone (a = RetrievalAction, b = Schalter kRetrievalZone..., text = Notiz, pos), RetrievalCalled (vom
//         HUD), RetrievalBoatLanded (vom Abspieler der Sequenzen); die beiden letzten nur gemerkt (Debug), die
//         Rückholzone reagiert im Original nicht darauf, das Skript schickt Lock bzw. Unlock
//   aus   RetrievalState (a = Index der Zone, b = RetrievalZoneState, value = Zähler +8: Terraner in der Zone, text =
//         Notiz, pos = Lage) beim Anlegen und bei jeder Änderung von Zustand oder Zähler, UnitRetrieved (unit, a =
//         Zone)
// Zurückgeholte Einheiten bekommen UnitHidden, UnitNoSelect und UnitInvulnerable und zählen nicht mehr als draußen. Das
// Original entfernt sie (0x114 an UNIMAN nach unit_mark_and_copy_4f26e0, Platz im Zug +0x44 Bit 1); die Engine behält
// sie, damit die Nachbesprechung sie im Ergebnis als lebend zählt.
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

namespace restta::nav {
class NavMesh;
}

namespace restta::mission {

// GameEvent::a von RetrievalZone. Die Skripte von Welle 7 nutzten je Level eigene Nummern; diese gilt für alle.
enum class RetrievalAction : int32_t {
    Create = 1,      // table_add_entry_4f2a80: Zone am Knoten anlegen (b = Schalter des Eintrags)
    Activate = 2,    // table_entry_flag4_set_4f2d00: Zone aktiv, Leutnant darf rufen, sobald er nah ist
    Deactivate = 3,  // table_entry_deactivate_4f2da0
    Lock = 4,        // misscont_lock_rzone_4f3290: Zone zu (Wände bzw. Türen im Wegnetz gesperrt)
    Unlock = 5,      // missioncont_unlock_rzone_4f3180: Zone offen, Soldaten darin gehen an Bord
};

// Schalter in RetrievalZone::b bei Create: die Anfangsbits des Eintrags (Tabelle 0x5b8620 +0) wie im Original.
// Seit w8-rueckholung (additiv). b = 0 ist eine Tür ohne Ruf (table_add_entry_4f2a80(Knoten, 0, 0)), keine Rückholzone.
inline constexpr int32_t kRetrievalZoneCall = 0x1;    // Argument b != 0: Rückholzone des Leutnants (Ruf, HUD-Meldung)
inline constexpr int32_t kRetrievalZoneWalkIn = 0x2;  // Argument c != 0: ohne Ruf, Strike-Team steigt beim Betreten ein
                                                      // (C1M7 mit 1, 1)
inline constexpr int32_t kRetrievalZoneSilent = 0x80;  // table_set_flag80_4f33e0: Tür meldet betretende Einheiten nicht
                                                       // (C1M4 T1DOOR/T2DOOR, C1M5 CDoor)

// GameEvent::b von RetrievalState. Die Zahlen 0 bis 3 sind die Zustände des Originals (+0xc,
// table_entry_set_state_4f3020); Open und Locked sind dort 5 und 4 (retrieval_original_state).
enum class RetrievalZoneState : int32_t {
    Off = 0,      // angelegt, nicht aktiv
    Waiting = 1,  // aktiv, Leutnant zu weit weg ("Get To The Retrieval Zone!", Locale 0x1dc)
    Blocked = 2,  // aktiv, Leutnant nah, aber Terraner in der Zone ("Clear The Retrieval Zone!", 0x1dd)
    Ready = 3,    // aktiv, Leutnant nah, Zone frei: "call retrieval" frei (0x1de)
    Open = 4,     // offen (Unlock, Bit 0x20), Soldaten steigen ein (Original 5, "Board Retrieval Boat" 0x1e0)
    Locked = 5,   // gesperrt (Lock, Bit 0x10), Boot im Anflug (Original 4, "Awaiting Retrieval" 0x1df; seit
                  // w8-rueckholung, additiv)
};

// Zustand im Original (+0xc des Eintrags): Off 0, Waiting 1, Blocked 2, Ready 3, Locked 4, Open 5.
constexpr int retrieval_original_state(RetrievalZoneState s) {
    switch (s) {
        case RetrievalZoneState::Open:
            return 5;
        case RetrievalZoneState::Locked:
            return 4;
        default:
            return static_cast<int>(s);
    }
}
// Locale-Zeile der HUD-Meldung beim Wechsel (send_72b_4add70(locale 0x1dc + Zustand - 1) in
// table_entry_set_state_4f3020), -1 für Off (keine Meldung). Nur Rückholzonen (kRetrievalZoneCall) melden.
constexpr int retrieval_state_text(RetrievalZoneState s) {
    const int n = retrieval_original_state(s);
    return n >= 1 && n <= 5 ? 0x1dc + n - 1 : -1;
}

struct RetrievalZone {
    int index = 0;
    std::string note;  // Notiz des Knotens
    vec3 position;
    uint32_t flags = 0;  // Schalter aus RetrievalZone::b
    bool active = false;
    bool locked = false;
    RetrievalZoneState state = RetrievalZoneState::Off;
    int inside = 0;     // Mitglieder des Strike-Teams in der Zone
    int retrieved = 0;  // davon an Bord
};

class Retrieval {
public:
    static constexpr float kLeaderRange = 40.0f;  // sqrt(0x55c8b0 = 1600)

    struct Hooks {
        // Lage eines Knotens mit Notiz (ScriptHost::node_position); leer: nur pos aus dem Ereignis.
        std::function<std::optional<vec3>(std::string_view note)> node_position;
        // Liegt p in der Zone (Region des Knotens im Wegnetz und angrenzende "RWall", retrieval_nav_inside)? leer:
        // Abstand in der Ebene zum Knoten höchstens 10 m (Ersatz ohne Wegnetz, Größe der RZone-Regionen; nicht
        // kLeaderRange, sonst stünde ein naher Leutnant immer in der Zone und sie bliebe Blocked).
        std::function<bool(const RetrievalZone& zone, vec3 p)> inside;
    };

    // units und events müssen länger leben. Ohne debug::active() keine Anmeldung von "retrieval".
    Retrieval(game::units::UnitList& units, game::EventQueue& events, Hooks hooks = {});
    ~Retrieval();
    Retrieval(const Retrieval&) = delete;
    Retrieval& operator=(const Retrieval&) = delete;
    Retrieval(Retrieval&&) = delete;
    Retrieval& operator=(Retrieval&&) = delete;

    // Je Tick in Phase D nach dem Abspieler der Sequenzen.
    void tick(double seconds);

    // Sonderbefehl "call retrieval" frei (owner_flag28_bit8_4aded0(1)); für das HUD je Tick.
    bool call_enabled() const;
    // Mitglieder des Strike-Teams, die leben und nicht an Bord sind (missioncont_count_unit_4f3470).
    int strike_team_outside() const;
    std::span<const RetrievalZone> zones() const;

    // Befehl COM10 "retrieval zone" (0x56cabc) frei: HUD-Schalter +0x28 Bit 0x80 gelöscht (owner_flag28_bit7_4adea0(1),
    // command_buttons_update 0x4aa161). Seit w8-rueckholung (additiv).
    bool zone_command_enabled() const;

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

// Wegnetz (seit w8-rueckholung, additiv)
// Einhänger für die Integration: Zone über das Wegnetz wie im Original. Der Knoten der Zone ist eine Region (Typ 0).

// Knoten der Zone (nav::NodeIndex, 0xffffffff ohne): Notiz "RZone" direkt (bei mehreren der nächste zu position),
// sonst die Tür mit dieser Notiz (nächste zu position) und ihr erster Nachbar "RZone" (node_find_rzone_4b8230);
// ohne Treffer der Saatknoten der Region unter position. Vergleich ohne Groß-/Kleinschreibung (Daten: "T1Door").
uint32_t retrieval_zone_node(const nav::NavMesh& mesh, std::string_view note, vec3 position);
// Liegt p in der Zone mit dem Knoten zone_node: Region unter p ist die der Zone oder eine "RWall", die an die Zone
// grenzt (rwall_check_4f3620, find_rzone_4f2c90).
bool retrieval_zone_contains(const nav::NavMesh& mesh, uint32_t zone_node, vec3 p);
// Hooks::inside über das Wegnetz (Knoten je Zone beim ersten Aufruf bestimmt). mesh muss länger leben.
std::function<bool(const RetrievalZone& zone, vec3 p)> retrieval_nav_inside(const nav::NavMesh& mesh);

}  // namespace restta::mission
