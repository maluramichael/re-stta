// Laufzeiteinheit des Einsatzes und ihr Behälter (docs/engine/objekte-einheiten.md 3.9, Arbeitspaket O E10;
// docs/engine/ki-missionen.md 3.4; Vorbereitung Welle 6, architektur.md 7).
//
// Eingefroren seit der Vorbereitung von Welle 6. Nur Header: reine Daten und der Behälter UnitList (inline), damit alle
// Pakete der Welle 6 (Einheiten anlegen und zeichnen, Bewegung, Waffen, Bugs, Missionsskript, HUD) denselben Zustand
// benutzen und ohne ein Nachbarpaket testen. Die Logik liegt in den Systemen der Pakete, nicht hier:
//
//   Feld(er)                      schreibt                         liest
//   position, yaw, velocity,      Bewegung (mission/move)          alle; Zeichnen über draw_position/draw_yaw
//   draw_position, draw_yaw
//   order                         Befehle (mission/commands.h),    Bewegung, Waffen, KI
//                                 KI (ai/bug_ai), Skript
//   target, weapons               Waffen (game/weapons), KI        HUD, Skript
//   health, flags Dead, killer    Waffen (Schaden)                 alle
//   anim, anim_since_tick         Bewegung, Waffen, KI             Zeichnen (game/units/unit_draw)
//   flags Selected, squad         HUD (ui/ingame)                  Kamera, Befehle
//
// Das Original hält eine Einheit als Objekt mit Nachrichtenfunktion (uniman_create_unit_497420, Daten über 0x400 Byte,
// Typ +0x1c, Lage +0x20, Flags +0x18, Steuerblock unit_ai_init_4299a0). Feldnamen hier nach Bedeutung; die Offsets
// des Originals stehen als Kommentar, wo ein Paket sie belegt hat.
//
// Zwischenbilder (architektur.md 3): Wer Lage oder Richtung im Tick bestimmt, ruft draw_position.store(tick, position)
// und draw_yaw.store(tick, Heading{yaw}); Sprünge (Anlegen, Teleport) über reset. Gezeichnet wird mit at(DrawTime).
#pragma once

#include "core/interp.h"
#include "core/math.h"
#include "game/units/unit_types.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <deque>
#include <optional>
#include <string>
#include <string_view>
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
    Move,      // zum Punkt point (Formation formation, Blick facing)
    Attack,    // auf target (oder den Boden bei point, wenn target kNoUnit)
    Stop,      // anhalten, Befehl verwerfen ("Stop pressed", C1M1A)
    Hold,      // stehen bleiben, nur zurückschießen
    Follow,    // target folgen
    Heal,      // target heilen (Sanitäter, game/specialists.h)
    Repair,    // Panzerung von target reparieren (Combat Engineer)
    LayMines,  // throw mines at point (Combat Engineer, game/mines.h)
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
    }
    return "?";
}

struct UnitOrder {
    OrderKind kind = OrderKind::None;
    vec3 point;               // Move, Attack auf den Boden
    UnitId target = kNoUnit;  // Attack, Follow
    int formation = -1;       // 0..3 (V, C, X, Z; input::Action::Formation), -1 ohne
    vec3 facing;              // Blickrichtung am Ziel, Nullvektor = keine
    uint32_t serial = 0;      // fortlaufend je erteiltem Befehl (Systeme erkennen daran einen neuen Befehl)
};

// Was die Logik zeigen will; das Zeichnen wählt dazu die Animation des Modells (game/units/unit_draw).
enum class UnitAnim : uint8_t { Idle, Walk, Run, Fire, Hit, Die, Dead, Special, Treat };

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

struct Unit {
    UnitId id = kNoUnit;
    TypeId type = kNoType;
    UnitKind kind = UnitKind::Soldier;
    Side side = Side::Human;
    uint32_t flags = 0;
    std::string label;  // Name für Skripte (Label, F-Zeile der Platzierung, Notiz); leer ohne
    std::string model;  // Modellpfad für gfx::ModelLibrary; leer = aus dem Typkatalog
    // Platz in der .plt-Datei (Strike-Team 36..56 ab mission::kStrikeTeamFirstSlot, misscont_create_units_4f00e0),
    // -1 sonst. Platz im Strike-Team 0..20 über mission::strike_team_place (Entscheidung 13.24, bestätigt in der
    // Vorbereitung von Welle 8 als einzige Regel; früher stand hier 0..20).
    int32_t platoon_slot = -1;
    int32_t squad = -1;      // Trupp 0..9 (input::Action::SquadSelect), -1 ohne
    UnitId owner = kNoUnit;  // erzeugt von (Wanzenloch, Fahrzeug), kNoUnit ohne

    // Lage nach dem letzten Tick (Logik). Welt in m, z oben (world/units.h).
    vec3 position;
    float yaw = 0.0f;        // Blickrichtung um z, Bogenmaß, 0 = +x
    vec3 velocity;           // m/s
    float radius = 0.5f;     // Hüllkreis in der Ebene, m
    float height = 2.0f;     // m
    float max_speed = 0.0f;  // m/s
    bool charging = false;   // rhino charge (game/rhino_charge.h): set by the bug AI, faster and striking

    UnitState state = UnitState::Idle;
    Behaviour behaviour = Behaviour::Normal;
    float health = 1.0f;
    float max_health = 1.0f;
    UnitOrder order;
    UnitId target = kNoUnit;  // aktuelles Ziel von Waffen bzw. KI
    UnitId killer = kNoUnit;  // wer den tödlichen Treffer setzte
    // Consorts sind Ziele, auch die der eigenen Partei (Bug-KI +0x5c Bit 4, Nachricht 0x332); setzt nur C3M4.
    bool targets_consorts = false;
    MissionCredit credit{};
    // Schadensmeldung an das Opfer (seit der Vorbereitung von Welle 9; im Original Nachricht 0x219 an das getroffene
    // Objekt, Grundlage der Vergeltung). Gesetzt bei jedem Treffer mit Schaden von game::ProjectileSystem zugleich mit
    // dem Ereignis UnitDamaged (other = Schütze); Waffen und Bug-KI lesen es für die Zielwahl. kNoUnit bzw. 0 ohne.
    UnitId last_attacker = kNoUnit;
    uint64_t last_hit_tick = 0;
    // Cloak of the MISt, written by game::CloakSystem. unseen: nobody takes the unit as a target (sight factor 0); a
    // change of behaviour ends that while the unit still looks cloaked.
    bool cloaked = false;
    bool unseen = false;
    float opacity = 1.0f;
    std::array<WeaponState, kWeaponSlots> weapons{};
    // Aktiver Waffenplatz 0..kWeaponSlots-1 (seit der Vorbereitung von Welle 9, Wunsch w8-hud): Markierung im HUD,
    // Waffenwahl über HUD und Tasten; die Zielwahl der Waffen bleibt in game::WeaponSystem.
    int32_t active_weapon = 0;

    UnitAnim anim = UnitAnim::Idle;
    uint64_t anim_since_tick = 0;  // Tick, in dem anim gesetzt wurde

    Interpolated<vec3> draw_position;
    Interpolated<Heading> draw_yaw;

    bool alive() const { return (flags & UnitDead) == 0; }
    bool selected() const { return (flags & UnitSelected) != 0; }
    bool has(uint32_t f) const { return (flags & f) != 0; }
    // Animation wechseln (nur bei Änderung, damit anim_since_tick den Beginn behält).
    void set_anim(UnitAnim a, uint64_t tick) {
        if (anim != a) {
            anim = a;
            anim_since_tick = tick;
        }
    }
    // Lage ohne Überblendung setzen (Anlegen, Teleport).
    void place(vec3 p, float new_yaw) {
        position = p;
        yaw = new_yaw;
        draw_position.reset(p);
        draw_yaw.reset(Heading{new_yaw});
    }
};

// Gegner für Zielwahl und Waffen (candidate_valid_43e5d0 STTA 0x43e5d0): die andere Partei, für einen Kämpfer der
// Arena dazu jeder andere Consort.
inline bool hostile(const Unit& a, const Unit& b) {
    return a.id != b.id && (a.side != b.side || (a.targets_consorts && b.type == kConsortType));
}

// Abstand in der Ebene (x, y); Bewegung, Treffer der Gesten und Nähe nutzen ihn, Höhen zählen nicht.
inline float distance_xy(vec3 a, vec3 b) {
    const float dx = a.x - b.x, dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

// Alle Einheiten eines Einsatzes. Gehört der Szene des Einsatzes (architektur.md 6), lebt bis zum Ende des Tasks.
// Kennungen werden nie wieder vergeben; Zeiger aus find bleiben gültig, solange die Einheit nicht entfernt wird (auch
// über add hinweg: std::deque hängt ohne Umziehen an). Nicht threadsicher (nur Spielthread).
class UnitList {
public:
    // Legt eine Kopie von u an und vergibt die Kennung (u.id wird überschrieben).
    UnitId add(Unit u) {
        u.id = static_cast<UnitId>(slots_.size() + 1);
        slots_.push_back(Slot{true, std::move(u)});
        ++count_;
        return slots_.back().unit.id;
    }
    // Entfernt die Einheit (Kennung bleibt verbraucht). false, wenn es sie nicht gibt.
    bool remove(UnitId id) {
        Slot* s = slot(id);
        if (!s) return false;
        s->used = false;
        s->unit = Unit{};
        --count_;
        return true;
    }
    void clear() {
        slots_.clear();
        count_ = 0;
    }

    Unit* find(UnitId id) {
        Slot* s = slot(id);
        return s ? &s->unit : nullptr;
    }
    const Unit* find(UnitId id) const { return const_cast<UnitList*>(this)->find(id); }
    // Erste Einheit mit diesem Label (ohne Groß-/Kleinschreibung bei A bis Z, wie _strcmpi im Original).
    Unit* find_label(std::string_view label) {
        for (Slot& s : slots_)
            if (s.used && equal_nocase(s.unit.label, label)) return &s.unit;
        return nullptr;
    }
    const Unit* find_label(std::string_view label) const { return const_cast<UnitList*>(this)->find_label(label); }

    size_t size() const { return count_; }  // vorhandene Einheiten (auch tote bis remove)
    UnitId id_limit() const { return static_cast<UnitId>(slots_.size() + 1); }  // alle Kennungen sind kleiner

    // fn(Unit&) für jede vorhandene Einheit in Reihenfolge der Kennungen. Während des Laufs angelegte Einheiten werden
    // nicht mehr besucht, entfernte nicht mehr.
    template <typename Fn>
    void for_each(Fn&& fn) {
        const size_t n = slots_.size();
        for (size_t i = 0; i < n; ++i)
            if (slots_[i].used) fn(slots_[i].unit);
    }
    template <typename Fn>
    void for_each(Fn&& fn) const {
        const size_t n = slots_.size();
        for (size_t i = 0; i < n; ++i)
            if (slots_[i].used) fn(slots_[i].unit);
    }

    // Lebende Einheiten der Parteien side_mask, deren Mitte in der Ebene höchstens radius von centre entfernt liegt,
    // in Reihenfolge der Kennungen.
    std::vector<UnitId> within_xy(vec3 centre, float radius, uint32_t sides = kAllSides) const {
        std::vector<UnitId> out;
        for (const Slot& s : slots_)
            if (s.used && s.unit.alive() && (side_mask(s.unit.side) & sides) != 0 &&
                distance_xy(s.unit.position, centre) <= radius)
                out.push_back(s.unit.id);
        return out;
    }
    // Nächste lebende Einheit der Parteien sides in der Ebene, ohne exclude; leer ohne Kandidaten.
    std::optional<UnitId> nearest_xy(vec3 centre, uint32_t sides, UnitId exclude = kNoUnit,
                                     float max_radius = 1e30f) const {
        std::optional<UnitId> best;
        float best_d = max_radius;
        for (const Slot& s : slots_) {
            if (!s.used || !s.unit.alive() || s.unit.id == exclude || (side_mask(s.unit.side) & sides) == 0) continue;
            const float d = distance_xy(s.unit.position, centre);
            if (d <= best_d && (!best || d < best_d)) {
                best = s.unit.id;
                best_d = d;
            }
        }
        return best;
    }

    // Auswahl (Flag UnitSelected)
    std::vector<UnitId> selected() const {
        std::vector<UnitId> out;
        for (const Slot& s : slots_)
            if (s.used && s.unit.selected()) out.push_back(s.unit.id);
        return out;
    }
    void clear_selection() {
        for (Slot& s : slots_)
            if (s.used) s.unit.flags &= ~static_cast<uint32_t>(UnitSelected);
    }
    // Wählt die Einheit, wenn sie lebt, sichtbar und wählbar ist; false sonst.
    bool select(UnitId id, bool on = true) {
        Unit* u = find(id);
        if (!u) return false;
        if (!on) {
            u->flags &= ~static_cast<uint32_t>(UnitSelected);
            return true;
        }
        if (!u->alive() || u->has(UnitHidden | UnitNoSelect)) return false;
        u->flags |= UnitSelected;
        return true;
    }

private:
    struct Slot {
        bool used = false;
        Unit unit;
    };
    Slot* slot(UnitId id) {
        if (id == kNoUnit || id > slots_.size()) return nullptr;
        Slot& s = slots_[id - 1];
        return s.used ? &s : nullptr;
    }
    static bool equal_nocase(std::string_view a, std::string_view b) {
        if (a.size() != b.size()) return false;
        for (size_t i = 0; i < a.size(); ++i) {
            char x = a[i], y = b[i];
            if (x >= 'A' && x <= 'Z') x = static_cast<char>(x - 'A' + 'a');
            if (y >= 'A' && y <= 'Z') y = static_cast<char>(y - 'A' + 'a');
            if (x != y) return false;
        }
        return true;
    }

    std::deque<Slot> slots_;
    size_t count_ = 0;
};

}  // namespace restta::game::units
