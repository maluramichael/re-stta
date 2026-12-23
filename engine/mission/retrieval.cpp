// Rückholzonen und Rückholung des Strike-Teams wie MISSCONT (mission/retrieval.h; Paket w8-rueckholung).
//
// Gelesen am Nachbau (Nvidia-Stand, Basis 0x400000): src/re/game/text_4f.cpp (table_add_entry_4f2a80,
// rzone_table_update_4f2b10, table_entry_flag4_set_4f2d00, table_entry_deactivate_4f2da0,
// missioncont_unlock_rzone_4f3180, misscont_lock_rzone_4f3290, missioncont_count_unit_4f3470, rwall_check_4f3620,
// find_rzone_4f2c90, unit_mark_and_copy_4f26e0, table_set_flag80_4f33e0, table_value_not_positive_4f2cc0),
// text_4f_w151.cpp (table_entries_update_4f2ea0, table_entry_set_state_4f3020), text_4a.cpp (owner_flag28_bit7_4adea0,
// owner_flag28_bit8_4aded0), text_4a_w201.cpp (command_buttons_update: 0x4aa161 COM10 nur ohne Bit 0x80, 0x4aa6c7
// "call retrieval" nur ohne Bit 0x100, dann 0x928 an MISSCONT), text_42.cpp und text_42_w201.cpp (Zähler beim Anlegen
// unit_ai_init_4299a0 und bei Nachricht 0x225 in 0x427ad0), text_w23_1.cpp (node_find_rzone_4b8230, link_dir0/1_cb
// 0x4d4c10/0x4d4c70, link_open_except_name_4f06f0, node_match_count_4f36b0).
//
// Tabelle 0x5b8620 (Zähler 0x5b8684 direkt dahinter), höchstens 5 Einträge (table_add_entry_4f2a80: cmp eax, 5),
// je 0x14 Byte:
//   +0x00  Bits    0x1 Rückholzone (Argument b), 0x2 ohne Ruf/Einsteigen beim Betreten (Argument c), 0x4 aktiv
//                  (4f2d00, gelöscht von 4f2da0), 0x8 Leutnant nah (4f2ea0 je Bild), 0x10 gesperrt (4f3290),
//                  0x20 offen (4f3180), 0x40 Tür einmal von selbst gesperrt (4f2ea0), 0x80 Tür meldet nichts (4f33e0)
//   +0x04  Knoten  Region "RZone" (Skripte: "RZone" direkt oder erster Nachbar "RZone" einer Tür, 0x4b8230)
//   +0x08  Zähler  Terraner (Einheit +0x18 Bit 0x10000, attr_table kFlagTerran) in der Region des Knotens oder einer
//                  angrenzenden "RWall": +1 beim Betreten, -1 beim Verlassen (rzone_table_update_4f2b10 aus
//                  find_entry_containing_point_488dc0), Einsteigen zählt herunter (4f3470)
//   +0x0c  Zustand 0 bis 5 (table_entry_set_state_4f3020), Anfang 0
//   +0x10  Griff   Symbol am Knoten (list_entry_add_flags_400_4f78f0), freigegeben von 4f2da0 (nur Darstellung)
//
// Zustände (+0x0c) und HUD-Schalter +0x28 des Besitzers (Bit 0x100 sperrt "call retrieval", Bit 0x80 sperrt COM10
// "retrieval zone"; owner_flag28_bit8/bit7 mit 1 geben frei, mit 0 sperren). Nur Einträge mit Bit 0x1 setzen sie und
// zeigen die Meldung locale 0x1dc + n - 1 (send_72b_4add70):
//   n  Engine      Ruf  COM10  Meldung (Locale)                Bedingung in table_entries_update_4f2ea0
//   0  Off         zu   zu     -                               angelegt; Deactivate (Engine, ABWEICHUNG unten)
//   1  Waiting     zu   frei   0x1dc Get To The Retrieval Zone  aktiv, Bit 0x2 oder Leutnant weiter als 40 m
//   2  Blocked     zu   frei   0x1dd Clear The Retrieval Zone   Leutnant nah, Zähler +8 > 0 (Ton 0x32b)
//   3  Ready       frei frei   0x1de You Are Cleared For ...    Leutnant nah, Zähler 0
//   4  Locked      zu   zu     0x1df Awaiting Retrieval         Bit 0x10 (Lock)
//   5  Open        zu   frei   0x1e0 Board Retrieval Boat       Bit 0x20 (Unlock), je Bild Einsteigen (4f3470)
// Ein Wechsel nur, wenn n sich ändert (4f3020 kehrt bei gleichem Zustand sofort zurück).
//
// Türen (Einträge ohne Bit 0x1, z.B. C1M4 T1DOOR/T2DOOR, C1M5 CDoor): solange aktiv und der Zähler 0 ist, sperrt
// 4f2ea0 sie einmal (Bit 0x40, misscont_lock_rzone_4f3290) und schickt 0x937 an die Mission; hier RetrievalState
// Locked. Ist die Tür offen (0x20) und ohne 0x80, meldet 4f2b10 jede betretende Einheit des Spielers mit 0x938 und
// löscht sie (0x114); hier UnitRetrieved (vermutet: Einheiten verlassen die Karte durch die Tür, erst C3M3).
//
// Einsteigen (unit_mark_and_copy_4f26e0): Platz im Zug +0x44 Bit 1, Block zurück in den Zug (0x4f2640), 0x114 an UNIMAN
// (Einheit gelöscht). Wege: Unlock und je Bild im Zustand 5 alle Mitglieder des Strike-Teams in der Zone
// (missioncont_count_unit_4f3470, lebend: Antwort auf 0x21c ist 0, Zone über rwall_check_4f3620); außerdem jede
// Einheit des Spielers, die eine aktive Zone mit 0x20 oder (0x2 und Zustand 1) betritt (4f2b10). Nur Einheiten mit
// Platz im Zug steigen tatsächlich ein (Platz über slot_by_field40_164_4b03a0).
//
// Wegnetz (Einhänger der Integration, nicht hier): Lock sperrt alle Kanten des Zonenknotens und aller Kanten der
// angrenzenden "RWall" (link_dir0_cb_4d4c10 über rwall_foreach_others_4d4c10_4f3250); Unlock sperrt die RWall-Kanten
// ebenso und öffnet die Kanten des Zonenknotens zu allen Nachbarn außer "RWall" mit Kostenklasse 0
// (link_open_except_name_4f06f0); Deactivate öffnet die RWall-Kanten (link_dir1_cb_4d4c70). Unlock schickt außerdem
// 0x114 an Objekte im Raster um den Knoten (grid_visit_cells_4a6e40, Abstand² <= 400 = 0x43c80000, Filter 0x20000 und
// 0x4088; vermutet: Arachniden im Umkreis von 20 m verschwinden). Beides nicht umgesetzt (Bericht).
#include "mission/retrieval.h"

#include "core/files.h"
#include "core/log.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <utility>

namespace restta::mission {

namespace {

using game::EventKind;
using game::GameEvent;
using game::units::kNoUnit;
using game::units::Unit;
using game::units::UnitId;

// Höchstzahl der Einträge (table_add_entry_4f2a80: cmp eax, 5 ab 0x4f2a85; Tabelle 0x5b8620 bis 0x5b8684).
constexpr size_t kMaxZones = 5;
// Abstand² Leutnant zu Knoten (0x55c8b0 = 1600.0f, table_entries_update_4f2ea0).
constexpr float kLeaderRangeSq = 1600.0f;
// Ersatz für Hooks::inside ohne Wegnetz: Abstand in der Ebene zum Knoten. Eigene Annahme nach den Daten: die Regionen
// der RZone-Knoten von C1M1C bis C1M7 reichen wenige Meter um den Knoten (Datentest in test_retrieval.cpp).
constexpr float kFallbackRadius = 10.0f;

// Bits des Eintrags (+0x00).
constexpr uint32_t kBitCall = 0x1;
constexpr uint32_t kBitWalkIn = 0x2;
constexpr uint32_t kBitActive = 0x4;
constexpr uint32_t kBitLeaderNear = 0x8;
constexpr uint32_t kBitLocked = 0x10;
constexpr uint32_t kBitOpen = 0x20;
constexpr uint32_t kBitAutoLocked = 0x40;
constexpr uint32_t kBitSilent = 0x80;

bool is_zero(vec3 v) {
    return v.x == 0.0f && v.y == 0.0f && v.z == 0.0f;
}

float dist_sq(vec3 a, vec3 b) {
    const vec3 d = a - b;
    return d.x * d.x + d.y * d.y + d.z * d.z;
}

const char* state_name(RetrievalZoneState s) {
    switch (s) {
        case RetrievalZoneState::Off:
            return "Off";
        case RetrievalZoneState::Waiting:
            return "Waiting";
        case RetrievalZoneState::Blocked:
            return "Blocked";
        case RetrievalZoneState::Ready:
            return "Ready";
        case RetrievalZoneState::Open:
            return "Open";
        case RetrievalZoneState::Locked:
            return "Locked";
    }
    return "?";
}

RetrievalZoneState from_original(int n) {
    switch (n) {
        case 1:
            return RetrievalZoneState::Waiting;
        case 2:
            return RetrievalZoneState::Blocked;
        case 3:
            return RetrievalZoneState::Ready;
        case 4:
            return RetrievalZoneState::Locked;
        case 5:
            return RetrievalZoneState::Open;
        default:
            return RetrievalZoneState::Off;
    }
}

// Terraner im Sinne des Zählers +8 (Typflag 0x10000). Die Laufzeiteinheit trägt die Typflags nicht; Terraner sind
// nach mission/units.h die Arten Soldier (Typen 110..142, 211..213, Anzüge) und Vehicle (201, 198/199), gleich welche
// Partei (vermutet: das Original prüft nur das Typflag). Verborgene Einheiten sind wie mit 0x1000000 aus der Welt
// (Nachricht 0x225 in 0x427ad0 zählt dann herunter).
bool is_terran(const Unit& u) {
    return u.alive() && !u.has(game::units::UnitHidden) &&
           (u.kind == game::units::UnitKind::Soldier || u.kind == game::units::UnitKind::Vehicle);
}

}  // namespace

struct Retrieval::Impl {
    // Engine-Teil je Eintrag neben dem öffentlichen RetrievalZone.
    struct Entry {
        uint32_t bits = 0;  // +0x00
        int count = 0;      // +0x08 (je Tick neu gezählt)
        int state = 0;      // +0x0c, -1: nach Activate neu bestimmen (ABWEICHUNG unten)
        bool has_position = false;
        bool reported = false;  // RetrievalState schon einmal gemeldet
        RetrievalZoneState last = RetrievalZoneState::Off;
        int last_count = 0;                 // zuletzt gemeldeter Zähler +8
        std::vector<UnitId> humans_inside;  // Einheiten des Spielers in der Zone nach dem letzten Tick (Betreten)
    };

    game::units::UnitList& units;
    game::EventQueue& events;
    Hooks hooks;
    uint64_t cursor = 0;
    std::vector<RetrievalZone> zones;
    std::vector<Entry> entries;
    std::set<UnitId> retrieved;
    bool call = false;          // owner +0x28 Bit 0x100 gelöscht
    bool zone_command = false;  // owner +0x28 Bit 0x80 gelöscht (vermutet: zu Beginn gesperrt)
    int calls = 0;              // RetrievalCalled gelesen
    UnitId caller = kNoUnit;
    bool boat_landed = false;
    vec3 boat_pos;
    debug::Registration reg;

    Impl(game::units::UnitList& u, game::EventQueue& e, Hooks h)
        : units(u), events(e), hooks(std::move(h)), cursor(e.next_seq()) {}

    bool inside(size_t i, vec3 p) const {
        const RetrievalZone& z = zones[i];
        if (hooks.inside) return hooks.inside(z, p);
        if (!entries[i].has_position) return false;
        return game::units::distance_xy(p, z.position) <= kFallbackRadius;
    }

    std::vector<UnitId> humans_inside(size_t i) {
        std::vector<UnitId> out;
        units.for_each([&](const Unit& u) {
            if (u.alive() && !u.has(game::units::UnitHidden) && u.side == game::units::Side::Human &&
                inside(i, u.position))
                out.push_back(u.id);
        });
        return out;
    }

    // Einträge zu einem Ereignis: gleiche Notiz (ohne Groß-/Kleinschreibung); mit pos die Lage, die pos am nächsten
    // liegt, sonst die des ersten. Alle Einträge mit dieser Notiz und Lage, in Reihenfolge der Tabelle (im Original
    // Einträge mit demselben Knoten).
    std::vector<size_t> match(const GameEvent& e) const {
        std::vector<size_t> cand;
        for (size_t i = 0; i < zones.size(); ++i)
            if (files::iequals(zones[i].note, e.text)) cand.push_back(i);
        if (cand.empty()) return cand;
        size_t best = cand.front();
        if (!is_zero(e.pos)) {
            float bd = dist_sq(zones[best].position, e.pos);
            for (const size_t i : cand) {
                const float d = dist_sq(zones[i].position, e.pos);
                if (d < bd) {
                    bd = d;
                    best = i;
                }
            }
        }
        std::vector<size_t> out;
        for (const size_t i : cand)
            if (zones[i].position.x == zones[best].position.x && zones[i].position.y == zones[best].position.y &&
                zones[i].position.z == zones[best].position.z)
                out.push_back(i);
        return out;
    }

    // table_entry_set_state_4f3020.
    void set_state(size_t i, int s) {
        Entry& en = entries[i];
        if (en.state == s) return;
        if ((en.bits & kBitCall) && s >= 0 && s <= 5) {
            // Ruf (bit8) nur in 3 frei; COM10 (bit7) in 1, 2, 3, 5 frei, in 0 und 4 gesperrt.
            call = s == 3;
            zone_command = s == 1 || s == 2 || s == 3 || s == 5;
            const RetrievalZoneState st = from_original(s);
            log::info("[MISSCONT] Rückholzone %d (%s): Zustand %d %s, Meldung Locale 0x%x", zones[i].index,
                      zones[i].note.c_str(), s, state_name(st), static_cast<unsigned>(retrieval_state_text(st)));
        }
        en.state = s;
    }

    void board(size_t zone, Unit& u, const char* why) {
        if (retrieved.contains(u.id)) return;
        const bool was_selected = u.selected();
        // Das Original löscht die Einheit (0x114); die Engine behält sie für das Ergebnis. Verborgen überspringen KI,
        // Waffen und Geschosse sie schon; unverwundbar als Ersatz für das Löschen, falls ein System Verborgene trifft.
        u.flags |= game::units::UnitHidden | game::units::UnitNoSelect | game::units::UnitInvulnerable;
        u.flags &= ~static_cast<uint32_t>(game::units::UnitSelected);
        u.order.kind = game::units::OrderKind::None;  // Auftrag gelöscht (serial bleibt, kein neuer Befehl)
        u.order.target = kNoUnit;
        u.target = kNoUnit;
        u.velocity = vec3{};
        retrieved.insert(u.id);
        ++zones[zone].retrieved;
        log::info("[MISSCONT] Rückholung: Einheit %u an Bord (Zone %d %s, %s)", static_cast<unsigned>(u.id),
                  zones[zone].index, zones[zone].note.c_str(), why);
        events.push(EventKind::UnitRetrieved, u.id, kNoUnit, zones[zone].index);
        if (was_selected)
            events.push(EventKind::SelectionChanged, kNoUnit, kNoUnit, static_cast<int32_t>(units.selected().size()));
    }

    // missioncont_count_unit_4f3470(Knoten, 1): nur wenn der erste Eintrag des Knotens Bit 0x1 hat.
    int sweep(size_t i) {
        if (!(entries[i].bits & kBitCall)) return 0;
        int n = 0;
        units.for_each([&](Unit& u) {
            if (!u.has(game::units::UnitStrikeTeam) || retrieved.contains(u.id)) return;
            if (!u.alive()) return;  // "Ignoring dead unit" 0x585ac8
            if (!inside(i, u.position)) return;
            ++n;
            board(i, u, "Zone offen");
        });
        return n;
    }

    // misscont_lock_rzone_4f3290: alle Einträge des Knotens (hier: gleiche Notiz und Lage) bekommen 0x10.
    void lock_group(size_t first) {
        log::info("[MISSCONT]: stMISSCONT_LockRZone() Zone %d %s, Terraner in der Zone %d", zones[first].index,
                  zones[first].note.c_str(), entries[first].count);
        for (size_t i = 0; i < zones.size(); ++i)
            if (files::iequals(zones[i].note, zones[first].note) && zones[i].position.x == zones[first].position.x &&
                zones[i].position.y == zones[first].position.y && zones[i].position.z == zones[first].position.z)
                entries[i].bits |= kBitLocked;
    }

    void on_zone(const GameEvent& e) {
        const auto action = static_cast<RetrievalAction>(e.a);
        if (action == RetrievalAction::Create) {
            create(e);
            return;
        }
        const std::vector<size_t> group = match(e);
        if (group.empty()) {
            // Original: table_find findet den Knoten nicht, nichts geschieht.
            log::warn("Rückholung: Aktion %d für unbekannte Zone %s übergangen", e.a, e.text.c_str());
            return;
        }
        const size_t first = group.front();
        Entry& en = entries[first];
        switch (action) {
            case RetrievalAction::Activate:
                en.bits |= kBitActive;
                if (en.bits & kBitCall) {
                    call = false;          // owner_flag28_bit8_4aded0(0)
                    zone_command = false;  // owner_flag28_bit7_4adea0(0)
                }
                // ABWEICHUNG: Im Original bleibt +0xc beim Einschalten stehen; war der Zustand schon 3, bliebe der Ruf
                // nach dem Sperren oben zu, bis sich der Zustand ändert. Hier wird er im nächsten Abgleich neu gesetzt.
                en.state = -1;
                log::info("Rückholzone %d (%s) aktiv", zones[first].index, zones[first].note.c_str());
                break;
            case RetrievalAction::Deactivate:
                en.bits &= ~kBitActive;
                // ABWEICHUNG: Das Original (table_entry_deactivate_4f2da0) lässt +0xc und die HUD-Schalter stehen; ein
                // freier Ruf bliebe nach dem Abschalten frei. Hier Zustand 0 mit gesperrtem Ruf (Entscheidung 13.5).
                set_state(first, 0);
                log::info("Rückholzone %d (%s) abgeschaltet", zones[first].index, zones[first].note.c_str());
                break;
            case RetrievalAction::Lock:
                lock_group(first);
                break;
            case RetrievalAction::Unlock: {
                log::info("[MISSCONT]: stMISSCONT_UnlockRZoneDoor() Zone %d %s, Terraner in der Zone %d",
                          zones[first].index, zones[first].note.c_str(), en.count);
                sweep(first);
                for (const size_t i : group) entries[i].bits |= kBitOpen;
                break;
            }
            default:
                log::warn("Rückholung: unbekannte Aktion %d für %s", e.a, e.text.c_str());
                break;
        }
    }

    // table_add_entry_4f2a80(Knoten, b, c) (+ table_set_flag80_4f33e0).
    void create(const GameEvent& e) {
        if (zones.size() >= kMaxZones) {
            // ORIGINAL: höchstens 5 Einträge, weitere werden ohne Meldung verworfen (Rückgabe 0).
            log::warn("Rückholung: Tabelle voll (%d Zonen), %s nicht angelegt", static_cast<int>(kMaxZones),
                      e.text.c_str());
            return;
        }
        RetrievalZone z;
        z.index = static_cast<int>(zones.size());
        z.note = e.text;
        z.flags = static_cast<uint32_t>(e.b);
        Entry en;
        if (!is_zero(e.pos)) {
            z.position = e.pos;
            en.has_position = true;
        } else if (hooks.node_position) {
            if (const auto p = hooks.node_position(e.text)) {
                z.position = *p;
                en.has_position = true;
            }
        }
        if (e.b & kRetrievalZoneCall) en.bits |= kBitCall;
        if (e.b & kRetrievalZoneWalkIn) en.bits |= kBitWalkIn;
        if (e.b & kRetrievalZoneSilent) en.bits |= kBitSilent;
        if (!en.has_position)
            log::warn("Rückholung: Zone %s ohne Lage (kein pos, kein Knoten); Leutnant nie nah", e.text.c_str());
        zones.push_back(std::move(z));
        entries.push_back(std::move(en));
        const size_t i = zones.size() - 1;
        entries[i].humans_inside = humans_inside(i);
        log::info("Rückholzone %d angelegt: %s (%.2f, %.2f, %.2f), Schalter 0x%x", zones[i].index,
                  zones[i].note.c_str(), static_cast<double>(zones[i].position.x),
                  static_cast<double>(zones[i].position.y), static_cast<double>(zones[i].position.z),
                  static_cast<unsigned>(e.b));
    }

    RetrievalZoneState engine_state(size_t i) const {
        const Entry& en = entries[i];
        if (en.bits & kBitCall) return en.state < 0 ? RetrievalZoneState::Off : from_original(en.state);
        // Türen haben keinen Zustand im Original (4f2ea0 ruft 4f3020 nur für Bit 0x1); abgeleitet aus den Bits.
        if (!(en.bits & kBitActive)) return RetrievalZoneState::Off;
        if (en.bits & kBitOpen) return RetrievalZoneState::Open;
        if (en.bits & kBitLocked) return RetrievalZoneState::Locked;
        return en.count > 0 ? RetrievalZoneState::Blocked : RetrievalZoneState::Ready;
    }

    const Unit* leader() const {
        const Unit* found = nullptr;
        units.for_each([&](const Unit& u) {
            if (!found && u.has(game::units::UnitLeader)) found = &u;
        });
        return found;
    }

    void update() {
        count_inside();
        board_entering();
        // table_entries_update_4f2ea0.
        const Unit* lead = leader();
        for (size_t i = 0; i < zones.size(); ++i) update_entry(i, lead);
        report_states();
    }

    // Zähler +8 und Mitglieder in der Zone je Tick neu (statt +1/-1 beim Wechsel der Region wie 4f2b10).
    void count_inside() {
        for (size_t i = 0; i < zones.size(); ++i) {
            int count = 0, team = 0;
            units.for_each([&](const Unit& u) {
                if (!is_terran(u) && !(u.has(game::units::UnitStrikeTeam) && u.alive())) return;
                if (!inside(i, u.position)) return;
                if (is_terran(u)) ++count;
                if (u.has(game::units::UnitStrikeTeam) && u.alive() && !retrieved.contains(u.id)) ++team;
            });
            entries[i].count = count;
            zones[i].inside = team;
        }
    }

    // Betreten (rzone_table_update_4f2b10 mit add = 1): aktive Zone, offen oder (0x2 und Zustand 1).
    void board_entering() {
        for (size_t i = 0; i < zones.size(); ++i) {
            Entry& en = entries[i];
            std::vector<UnitId> now = humans_inside(i);
            const bool acts =
                (en.bits & kBitActive) && ((en.bits & kBitOpen) || ((en.bits & kBitWalkIn) && en.state == 1));
            if (acts) board_new(i, now);
            en.humans_inside = std::move(now);
        }
    }

    // Einheiten in now, die nach dem letzten Tick noch nicht in der Zone i waren.
    void board_new(size_t i, const std::vector<UnitId>& now) {
        const Entry& en = entries[i];
        for (const UnitId id : now) {
            if (std::find(en.humans_inside.begin(), en.humans_inside.end(), id) != en.humans_inside.end()) continue;
            Unit* u = units.find(id);
            if (!u) continue;
            if (en.bits & kBitCall) {
                // unit_mark_and_copy_4f26e0: nur mit Platz im Zug.
                if (u->has(game::units::UnitStrikeTeam)) board(i, *u, "betreten");
            } else if (!(en.bits & kBitSilent)) {
                // 0x938 an die Mission und 0x114: die Einheit verlässt die Karte durch die Tür (vermutet).
                board(i, *u, "Tür");
            }
        }
    }

    // Ein Eintrag in table_entries_update_4f2ea0.
    void update_entry(size_t i, const Unit* lead) {
        Entry& en = entries[i];
        if (!(en.bits & kBitActive)) return;
        if (!en.has_position && !hooks.inside) return;  // ohne Knoten übergangen (+4 == 0)
        if (en.bits & kBitCall) {
            update_call_zone(i, lead);
        } else if (en.count > 0) {
            // Ton 0x32b (Alarm) im Original; Ton der Engine, nicht nachgebildet.
        } else if (!(en.bits & kBitAutoLocked)) {
            en.bits |= kBitAutoLocked;
            lock_group(i);  // dazu 0x937 an die Mission: hier RetrievalState Locked
        }
    }

    // Leutnant nah an Zone i (Bit 0x8).
    bool leader_near(size_t i, const Unit* lead) const {
        // ABWEICHUNG: Ohne Leutnant (send_11a_49ad60 liefert 0) bleibt Bit 0x8 im Original stehen; ein toter,
        // verborgener oder eingestiegener Leutnant gilt hier als fern, damit er den Ruf nicht freigibt.
        if (!lead || !lead->alive() || lead->has(game::units::UnitHidden) || retrieved.contains(lead->id) ||
            !entries[i].has_position)
            return false;
        // ORIGINAL: Abstand² im Raum, "nicht größer als" (NaN gilt als nah, fcomp ohne Ordnung).
        return !(dist_sq(lead->position, zones[i].position) > kLeaderRangeSq);
    }

    // Rückholzone (Bit 0x1): Zustand nach den Bits.
    void update_call_zone(size_t i, const Unit* lead) {
        Entry& en = entries[i];
        if (en.bits & kBitWalkIn) {
            set_state(i, 1);
            return;
        }
        if (leader_near(i, lead))
            en.bits |= kBitLeaderNear;
        else
            en.bits &= ~kBitLeaderNear;
        if (en.bits & kBitOpen) {
            set_state(i, 5);
            sweep(i);
        } else if (en.bits & kBitLocked) {
            set_state(i, 4);
        } else if (en.bits & kBitLeaderNear) {
            set_state(i, en.count > 0 ? 2 : 3);
        } else {
            set_state(i, 1);
        }
    }

    // RetrievalState beim Anlegen und bei jeder Änderung von Zustand oder Zähler.
    void report_states() {
        for (size_t i = 0; i < zones.size(); ++i) {
            RetrievalZone& z = zones[i];
            Entry& en = entries[i];
            z.active = (en.bits & kBitActive) != 0;
            z.locked = (en.bits & kBitLocked) != 0;
            z.state = engine_state(i);
            if (en.reported && en.last == z.state && en.last_count == en.count) continue;
            en.reported = true;
            en.last = z.state;
            en.last_count = en.count;
            GameEvent e;
            e.kind = EventKind::RetrievalState;
            e.a = z.index;
            e.b = static_cast<int32_t>(z.state);
            e.value = static_cast<float>(en.count);  // Zähler +8 (table_value_not_positive_4f2cc0 liest ihn)
            e.text = z.note;
            e.pos = z.position;
            events.push(std::move(e));
        }
    }
};

Retrieval::Retrieval(game::units::UnitList& units, game::EventQueue& events, Hooks hooks)
    : impl_(std::make_unique<Impl>(units, events, std::move(hooks))) {
    if (debug::Registry* r = debug::active()) register_debug(*r);
}

Retrieval::~Retrieval() = default;

void Retrieval::tick(double seconds) {
    (void)seconds;  // das Original zählt keine Zeit (4f2ea0 je Bild)
    Impl& m = *impl_;
    m.events.read(m.cursor, [&](const GameEvent& e) {
        switch (e.kind) {
            case EventKind::RetrievalZone:
                m.on_zone(e);
                break;
            case EventKind::RetrievalCalled:
                // 0x928 geht an die Mission; die Tabelle reagiert nicht (das Skript startet das Boot).
                ++m.calls;
                m.caller = e.unit;
                log::info("Rückholung gerufen von Einheit %u", static_cast<unsigned>(e.unit));
                break;
            case EventKind::RetrievalBoatLanded:
                // 0x917 an die Mission; öffnen muss das Skript (Unlock).
                m.boat_landed = true;
                m.boat_pos = e.pos;
                log::info("Rückholboot gelandet bei (%.2f, %.2f, %.2f)", static_cast<double>(e.pos.x),
                          static_cast<double>(e.pos.y), static_cast<double>(e.pos.z));
                break;
            default:
                break;
        }
    });
    m.update();
}

bool Retrieval::call_enabled() const {
    return impl_->call;
}

bool Retrieval::zone_command_enabled() const {
    return impl_->zone_command;
}

int Retrieval::strike_team_outside() const {
    int n = 0;
    impl_->units.for_each([&](const Unit& u) {
        if (u.alive() && u.has(game::units::UnitStrikeTeam) && !impl_->retrieved.contains(u.id)) ++n;
    });
    return n;
}

std::span<const RetrievalZone> Retrieval::zones() const {
    return impl_->zones;
}

void Retrieval::register_debug(debug::Registry& registry) {
    impl_->reg = debug::Registration(registry,
                                     registry.add("retrieval", "retrieval: Rückholzonen, Ruf frei, Strike-Team draußen",
                                                  [this](const debug::Args&, debug::Output& out) {
                                                      for (const std::string& l : debug_lines()) out.line(l);
                                                      return debug::Outcome::done();
                                                  }));
}

std::vector<std::string> Retrieval::debug_lines() const {
    const Impl& m = *impl_;
    std::vector<std::string> out;
    char buf[320];
    out.push_back("zonen: " + std::to_string(m.zones.size()));
    for (size_t i = 0; i < m.zones.size(); ++i) {
        const RetrievalZone& z = m.zones[i];
        const Impl::Entry& en = m.entries[i];
        std::snprintf(buf, sizeof buf,
                      "zone %d: notiz=%s lage=%.2f,%.2f,%.2f zustand=%s original=%d schalter=0x%x bits=0x%x aktiv=%s "
                      "gesperrt=%s terraner=%d drinnen=%d zurückgeholt=%d",
                      z.index, z.note.c_str(), static_cast<double>(z.position.x), static_cast<double>(z.position.y),
                      static_cast<double>(z.position.z), state_name(z.state), retrieval_original_state(z.state),
                      static_cast<unsigned>(z.flags), static_cast<unsigned>(en.bits), z.active ? "ja" : "nein",
                      z.locked ? "ja" : "nein", en.count, z.inside, z.retrieved);
        out.emplace_back(buf);
    }
    out.push_back(std::string("ruf_frei: ") + (m.call ? "ja" : "nein"));
    out.push_back(std::string("zone_befehl_frei: ") + (m.zone_command ? "ja" : "nein"));
    out.push_back("draußen: " + std::to_string(strike_team_outside()));
    out.push_back("an_bord: " + std::to_string(m.retrieved.size()));
    out.push_back("gerufen: " + std::to_string(m.calls) +
                  (m.calls > 0 ? " (Einheit " + std::to_string(m.caller) + ")" : std::string()));
    if (m.boat_landed) {
        std::snprintf(buf, sizeof buf, "boot_gelandet: ja %.2f,%.2f,%.2f", static_cast<double>(m.boat_pos.x),
                      static_cast<double>(m.boat_pos.y), static_cast<double>(m.boat_pos.z));
        out.emplace_back(buf);
    } else {
        out.push_back("boot_gelandet: nein");
    }
    return out;
}

// Wegnetz

namespace {

// Knoten mit der Notiz n, der position am nächsten liegt; ohne Lage der erste (foreach_result_488110).
nav::NodeIndex nearest_node(const nav::NavMesh& mesh, std::string_view n, vec3 position) {
    nav::NodeIndex best = nav::kNoIndex;
    float bd = 0.0f;
    mesh.for_each_by_note(n, [&](nav::NodeIndex i) {
        if (mesh.node(i).removed) return true;
        if (best == nav::kNoIndex) {
            best = i;
            bd = dist_sq(mesh.node(i).pos, position);
            return !is_zero(position);  // ohne Lage der erste (foreach_result_488110)
        }
        const float d = dist_sq(mesh.node(i).pos, position);
        if (d < bd) {
            bd = d;
            best = i;
        }
        return true;
    });
    return best;
}

// node_find_rzone_4b8230 über list_foreach_others_48d950: erster Nachbar "RZone" der Tür in der Kantenreihenfolge.
nav::NodeIndex door_rzone(const nav::NavMesh& mesh, nav::NodeIndex door) {
    if (door == nav::kNoIndex) return nav::kNoIndex;
    for (const nav::LinkIndex l : mesh.node(door).links) {
        const nav::NodeIndex o = mesh.link(l).other(door);
        if (o != nav::kNoIndex && files::iequals(mesh.node(o).note, "RZone")) return o;
    }
    return nav::kNoIndex;
}

}  // namespace

uint32_t retrieval_zone_node(const nav::NavMesh& mesh, std::string_view note, vec3 position) {
    // "RZone" 0x56ddcc direkt, sonst die Tür mit dieser Notiz.
    const nav::NodeIndex n = files::iequals(note, "RZone") ? nearest_node(mesh, note, position)
                                                           : door_rzone(mesh, nearest_node(mesh, note, position));
    if (n != nav::kNoIndex) return n;
    if (!is_zero(position)) {
        if (const auto r = mesh.region_at(position)) return mesh.region(*r).node;
    }
    return nav::kNoIndex;
}

bool retrieval_zone_contains(const nav::NavMesh& mesh, uint32_t zone_node, vec3 p) {
    if (zone_node == nav::kNoIndex || zone_node >= mesh.nodes().size()) return false;
    const auto r = mesh.region_at(p);
    if (!r) return false;
    const nav::NodeIndex n = mesh.region(*r).node;
    if (n == zone_node) return true;
    // rwall_check_4f3620: Region "RWall" (0x56ed5c), die über eine Kante an die Zone grenzt (node_match_count_4f36b0).
    if (n == nav::kNoIndex || !files::iequals(mesh.node(n).note, "RWall")) return false;
    for (const nav::LinkIndex l : mesh.node(n).links)
        if (mesh.link(l).other(n) == zone_node) return true;
    return false;
}

std::function<bool(const RetrievalZone& zone, vec3 p)> retrieval_nav_inside(const nav::NavMesh& mesh) {
    static constexpr uint32_t kUnresolved = 0xfffffffeu;  // static: die Lambda braucht ihn ohne Einfangen
    auto cache = std::make_shared<std::vector<uint32_t>>();
    const nav::NavMesh* m = &mesh;
    return [m, cache](const RetrievalZone& zone, vec3 p) {
        if (zone.index < 0) return false;
        const size_t i = static_cast<size_t>(zone.index);
        if (cache->size() <= i) cache->resize(i + 1, kUnresolved);
        uint32_t& node = (*cache)[i];
        if (node == kUnresolved) {
            node = retrieval_zone_node(*m, zone.note, zone.position);
            log::info("Rückholzone %d (%s): Knoten im Wegnetz %d", zone.index, zone.note.c_str(),
                      node == nav::kNoIndex ? -1 : static_cast<int>(node));
        }
        return retrieval_zone_contains(*m, node, p);
    };
}

}  // namespace restta::mission
