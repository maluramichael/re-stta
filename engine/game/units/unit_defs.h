// Grundtypen der Laufzeiteinheit (game/units/unit.h): Kennung, Partei, Art, Zustand, Befehl, Waffenplatz, Flags,
// Richtung und Gutschrift. Eigene Datei, damit unit.h nur die Einheit und ihren Behälter trägt.
#pragma once

#include "core/interp.h"
#include "core/math.h"
#include "game/units/unit_types.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace restta::game::units {

// Kennung einer Laufzeiteinheit: Platz im Behälter + 1, innerhalb eines Einsatzes nie wieder vergeben. 0 = keine.
using UnitId = uint32_t;
inline constexpr UnitId kNoUnit = 0;

// Partei wie die Spielertabelle der Platzierung (C-Zeile; Maske 1 Mensch, 2 Computer, mission/mission_files.h).
enum class Side : uint8_t { Human = 0, Computer = 1 };
constexpr uint32_t side_mask(Side s) {
    return 1u << static_cast<uint32_t>(s);
}
inline constexpr uint32_t kAllSides = 0x3;

// Art der Einheit. Die Zuordnung der Typbereiche des Typkatalogs (0x58e9f0) belegt das Paket, das Einheiten anlegt.
enum class UnitKind : uint8_t {
    Soldier,    // Strike-Team und andere Menschen (Major Reid in C1M1A)
    Bug,        // Bugs aller Arten (KI ai/bug_ai)
    Vehicle,    // Fahrzeuge, Geschütze
    Structure,  // Einheiten mit Typ ohne eigene Bewegung (Zielscheiben, Wanzenlöcher)
    Object,     // dynamisches Objekt ohne Typ, nur Modell (z.B. Käfig c1m1_bugcage.pow, c1m1a_create_bugcage_4e84e0)
};

enum class UnitState : uint8_t { Idle, Moving, Attacking, Dying, Dead };

// Verhaltensmodus (HUD-Knöpfe). Namen nach den Logzeilen von C1M1A (fn_4e7bd0 0x4e7bd0: "Stealth mode" 0x200000,
// "Aggressive mode" 0x400000, "Berserk mode" 0x800000); Wirkung auf Bewegung und Waffen belegen die Pakete.
enum class Behaviour : uint8_t { Normal, Stealth, Aggressive, Berserk };

enum class OrderKind : uint8_t {
    None,
    Move,          // zum Punkt point (Formation formation, Blick facing)
    Attack,        // auf target
    Stop,          // anhalten, Befehl verwerfen ("Stop pressed", C1M1A)
    Hold,          // stehen bleiben, nur zurückschießen
    Follow,        // target folgen
    Heal,          // target heilen (Sanitäter, game/specialists.h)
    Repair,        // Panzerung von target reparieren (Combat Engineer)
    LayMines,      // throw mines at point (Combat Engineer, game/mines.h)
    UseTech,       // use the tech item of slot tech_slot at point or on target (game/tech.h)
    Man,           // man the turret target, seat at point (game/turrets.h)
    MicroRockets,  // fire one salvo at target, or at point without one (Marauder, game/micro_rockets.h)
    Artillery,     // one shot of the weapon in hand at point (game/weapons_artillery.cpp)
};

// Befehle, bei denen die Einheit an target herangeht und es behandelt.
constexpr bool is_treatment(OrderKind k) {
    return k == OrderKind::Heal || k == OrderKind::Repair;
}

// Name für Log-Zeilen.
constexpr const char* order_kind_name(OrderKind k) {
    switch (k) {
        case OrderKind::None:
            return "None";
        case OrderKind::Move:
            return "Move";
        case OrderKind::Attack:
            return "Attack";
        case OrderKind::Stop:
            return "Stop";
        case OrderKind::Hold:
            return "Hold";
        case OrderKind::Follow:
            return "Follow";
        case OrderKind::Heal:
            return "Heal";
        case OrderKind::Repair:
            return "Repair";
        case OrderKind::LayMines:
            return "LayMines";
        case OrderKind::UseTech:
            return "UseTech";
        case OrderKind::Man:
            return "Man";
        case OrderKind::MicroRockets:
            return "MicroRockets";
        case OrderKind::Artillery:
            return "Artillery";
    }
    return "?";
}

struct UnitOrder {
    OrderKind kind = OrderKind::None;
    vec3 point;                // Move, Artillery
    UnitId target = kNoUnit;   // Attack, Follow
    int formation = -1;        // 0..3 (V, C, X, Z; input::Action::Formation), -1 ohne
    vec3 facing;               // Blickrichtung am Ziel, Nullvektor = keine
    uint32_t serial = 0;       // fortlaufend je erteiltem Befehl (Systeme erkennen daran einen neuen Befehl)
    int tech_slot = -1;        // UseTech: 0 or 1
    bool route = false;        // Move: a leg of the unit's Route (game/route.h)
    bool attack_move = false;  // Move: stop to fight every enemy in reach, then walk on (not in the original)
    bool from_mod = false;     // given to a bug by a Lua mod: ai::BugAi leaves it alone until the order is done
};

// Values a Lua mod can raise or lower for a while (unit.modify, docs/modding.md). The original has no such thing.
enum class UnitStat : uint8_t { Accuracy, Sight, Speed, DamageDealt, DamageTaken };
inline constexpr const char* kUnitStatNames[] = {"accuracy", "sight", "speed", "damage_dealt", "damage_taken"};
inline constexpr int kUnitStats = 5;
struct StatFactor {
    float factor = 1.0f;
    uint32_t ticks = 0;  // left until the factor is 1 again, 0: not set
};
struct StatFactors {
    std::array<StatFactor, kUnitStats> by_stat{};
    float of(UnitStat s) const { return by_stat[static_cast<size_t>(s)].factor; }
};

// Waypoints of a soldier (count +0xec, next +0xf0, direction +0xf4, points +0xf8). They outlive other orders; an order
// with UnitOrder::route walks them (game/route.h).
struct Route {
    std::vector<vec3> points;  // at most game::kMaxRoutePoints
    int next = 0;
    bool back = false;  // ping-pong: walking towards the first point
    bool once = false;  // "goto": ends at the last point and forgets the route, otherwise patrol
};

// Tech item of a soldier (+0x90, +0x94; message 0x240), game/tech.h. Two slots in the original, two more for the extra
// device places of mods.
struct TechSlot {
    TypeId type = kNoType;
    bool used = false;  // bits 0x80, 0x100 of the soldier's +0x44
};
inline constexpr int kTechSlots = 4;

// Was die Logik zeigen will; das Zeichnen wählt dazu die Animation des Modells (game/units/unit_draw).
// Launch to Fall: the air clips of the hopper (ai/bug_flight.cpp). Leap to LeapLand: the royal warrior's pounce
// (ai/bug_pounce.cpp).
enum class UnitAnim : uint8_t {
    Idle,
    Walk,
    Run,
    Fire,
    Hit,
    Die,
    Dead,
    Special,
    Treat,
    // Mind control of the brain bug (ai/bug_hive.cpp): its "psyattack", and the soldier's "gotopossessed",
    // "possessed" and "outofpossessed".
    Psi,
    GotoPossessed,
    Possessed,
    OutOfPossessed,
    Launch,
    Flap,
    Glide,
    Dive,
    Strike,
    Fall,
    // Gunner of a Twin50 (game/turrets.h): standing at the gun, stepping round it while it turns.
    TurretHold,
    ShuffleLeft,
    ShuffleRight,
    Leap,
    LeapLoop,
    LeapLand
};

// Waffenplatz. Die Waffenwerte setzt game::WeaponSystem beim Ausrüsten (Paket w6-waffen); KI und HUD lesen nur.
struct WeaponState {
    TypeId type = kNoType;   // Waffentyp im Typkatalog, kNoType = leer
    float range = 0.0f;      // m
    float min_range = 0.0f;  // m
    int32_t ammo = -1;       // -1 = unbegrenzt
    // Höchstvorrat beim Ausrüsten (seit der Vorbereitung von Welle 9, Wunsch w8-hud; Nenner des Munitionsbalkens statt
    // des höchsten gesehenen Vorrats, 13.37 c). -1 = unbegrenzt bzw. unbekannt. Setzt game::WeaponSystem::equip.
    int32_t max_ammo = -1;
    int32_t cooldown_ticks = 0;
    uint32_t shots = 0;  // abgegebene Schüsse (Zählung für Log und Debug)
};
inline constexpr int kWeaponSlots = 4;
// ST_UNIT_TYPE_BUG_CONSORT.
inline constexpr TypeId kConsortType = 0x12;

inline constexpr uint32_t kTypeFlagAvoids = 0x200000u;    // checks for overlaps
inline constexpr uint32_t kTypeFlagObstacle = 0x400000u;  // found by grid queries

enum UnitFlag : uint32_t {
    UnitSelected = 0x1,       // vom Spieler gewählt (HUD)
    UnitDead = 0x2,           // tot; bleibt bis remove im Behälter (Leiche, Zählungen)
    UnitHidden = 0x4,         // nicht zeichnen, nicht wählbar
    UnitInvulnerable = 0x8,   // nimmt keinen Schaden (Skript)
    UnitScripted = 0x10,      // Skript lenkt; Befehle des Spielers gelten nicht
    UnitStrikeTeam = 0x20,    // aus dem Zug (Platz platoon_slot); zählt für Kamera und Rückholung
    UnitNoSelect = 0x40,      // nicht wählbar (Zielscheiben, Objekte)
    UnitLeader = 0x80,        // Leutnant (Ausgang "Leutnant tot", mission_task.h)
    UnitAsleep = 0x100,       // schläft bis zum Wecken (C1M1A "Terran awake", 0x57adb0)
    UnitCameraGroup = 0x200,  // zählt für die Kameragruppen (im Original Flag 23, list_collect_flag23_47a860)
    UnitUsable = 0x400,       // ein Klick bedient es (Tor: 0x24f liefert Modus 4, rect_click_apply_47f4d0 sendet 0x22f)
    UnitPassable = 0x800,     // pushes nobody: a script cleared type flag 0x400000 in the unit's +0x18
    UnitNoAvoid = 0x1000,     // does not seek overlaps: type flag 0x200000 cleared
};

// Richtung als eigener Typ, damit Interpolated über den kürzeren Winkel überblendet (core/interp.h).
struct Heading {
    float rad = 0.0f;
};
inline Heading interpolate(const Heading& a, const Heading& b, float t) {
    return {interpolate_angle(a.rad, b.rad, t)};
}

inline constexpr TypeId kBugholeType = 0x22;  // ST_UNIT_TYPE_PE_BUGHOLE

// Gutschrift für die Nachbesprechung (#3251): Zählerblock +0x158 des Originals, den die Nachricht 0x235 füllt. Die
// Abschüsse zählt weiter Unit::killer.
struct MissionCredit {
    int32_t bugholes = 0;    // +0x08
    int32_t captured = 0;    // +0x0c
    int32_t experience = 0;  // +0x14
    bool evacuated = false;  // dead, but the medevac boat is ordered (flag 8 of the slot, game/medevac.h)
};

// Switch of the MISt cloak (game/cloak.h).
enum class Cloak : uint8_t { Off, On };

}  // namespace restta::game::units
