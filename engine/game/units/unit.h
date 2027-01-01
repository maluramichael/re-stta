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
#include "game/units/unit_defs.h"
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

struct Unit {
    UnitId id = kNoUnit;
    TypeId type = kNoType;
    UnitKind kind = UnitKind::Soldier;
    Side side = Side::Human;
    uint32_t flags = 0;
    std::string label;  // Name für Skripte (Label, F-Zeile der Platzierung, Notiz); leer ohne
    std::string model;  // Modellpfad für gfx::ModelLibrary; leer = aus dem Typkatalog
    // Platz in der .plt-Datei (game_data::kStrikeSlots, misscont_create_units_4f00e0),
    // -1 sonst. Platz im Strike-Team 0..20 über mission::strike_team_place (Entscheidung 13.24).
    int32_t platoon_slot = -1;
    uint32_t squads = 0;     // bit n: in squad n, 1..9 (keys 1 to 9); from the start see game_data::starting_squads
    UnitId owner = kNoUnit;  // erzeugt von (Wanzenloch, Fahrzeug), kNoUnit ohne

    // Lage nach dem letzten Tick (Logik). Welt in m, z oben (world/units.h).
    vec3 position;
    float yaw = 0.0f;        // Blickrichtung um z, Bogenmaß, 0 = +x
    vec3 velocity;           // m/s
    float radius = 0.5f;     // Hüllkreis in der Ebene, m
    float height = 2.0f;     // m
    float max_speed = 0.0f;  // m/s
    bool charging = false;   // rhino charge (game/rhino_charge.h): set by the bug AI, faster and striking
    // Flight of the hopper (ai/bug_flight.cpp) and pounce (ai/bug_pounce.cpp): the AI moves an airborne unit,
    // movement leaves it alone and weapons only deliver the strike of a pass.
    bool airborne = false;
    UnitId strike = kNoUnit;
    bool landing = false;  // the royal warrior comes down this tick (game/pounce.h)
    // Tanker coming out of its hole (mission::Bugholes sets -1, ai::BugAi counts it down): no orders, no fire.
    float emerge_left = 0.0f;

    UnitState state = UnitState::Idle;
    Behaviour behaviour = Behaviour::Normal;
    float health = 1.0f;
    float max_health = 1.0f;
    float mass = 0.0f;  // MASS (attribute column 19, +0x5c), unit +0x9c (copied by 0x497390)
    float psi = 0.0f;   // PSI value (attribute column 15, soldiers with their rank): energy of the psychic
    UnitOrder order;
    Route route;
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
    // Shield domes over the unit (game::ShieldSystem): no damage, it does not move, orders are ignored.
    uint8_t shields = 0;
    // Mind control of a brain bug (ai/bug_hive.cpp): he stands, takes no order and does not fire.
    bool possessed = false;
    float possessed_left = 0.0f;  // s left to hold him (+0x70); 0 lets him go
    // Psychic powers (game::PsychicSystem): a controlled bug fights for the player's side, a soldier in the shadow is
    // almost not seen.
    bool controlled = false;
    bool shadowed = false;
    std::array<WeaponState, kWeaponSlots> weapons{};
    std::array<TechSlot, kTechSlots> tech{};
    // Aktiver Waffenplatz 0..kWeaponSlots-1 (seit der Vorbereitung von Welle 9, Wunsch w8-hud): Markierung im HUD,
    // Waffenwahl über HUD und Tasten; die Zielwahl der Waffen bleibt in game::WeaponSystem.
    int32_t active_weapon = 0;

    UnitAnim anim = UnitAnim::Idle;
    uint64_t anim_since_tick = 0;  // Tick, in dem anim gesetzt wurde

    StatFactors factors;  // of Lua mods, aged by mods::ModScripts
    Interpolated<vec3> draw_position;
    Interpolated<Heading> draw_yaw;

    bool alive() const { return (flags & UnitDead) == 0; }
    bool selected() const { return (flags & UnitSelected) != 0; }
    bool has(uint32_t f) const { return (flags & f) != 0; }
    bool shielded() const { return shields != 0; }
    bool held() const { return shielded() || possessed; }  // stands and takes no order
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

// Side the unit fights for; its side stays what it was spawned with.
inline Side allegiance(const Unit& u) {
    return u.controlled ? Side::Human : u.side;
}

// Gegner für Zielwahl und Waffen (candidate_valid_43e5d0 STTA 0x43e5d0): die andere Partei, für einen Kämpfer der
// Arena dazu jeder andere Consort.
inline bool hostile(const Unit& a, const Unit& b) {
    return a.id != b.id && (allegiance(a) != allegiance(b) || (a.targets_consorts && b.type == kConsortType));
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
    const Unit* find(UnitId id) const {
        const Slot* s = slot(id);
        return s ? &s->unit : nullptr;
    }
    // Erste Einheit mit diesem Label (ohne Groß-/Kleinschreibung bei A bis Z, wie _strcmpi im Original).
    Unit* find_label(std::string_view label) {
        for (Slot& s : slots_)
            if (s.used && equal_nocase(s.unit.label, label)) return &s.unit;
        return nullptr;
    }
    const Unit* find_label(std::string_view label) const {
        for (const Slot& s : slots_)
            if (s.used && equal_nocase(s.unit.label, label)) return &s.unit;
        return nullptr;
    }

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
            if (s.used && s.unit.alive() && (side_mask(allegiance(s.unit)) & sides) != 0 &&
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
            if (!s.used || !s.unit.alive() || s.unit.id == exclude || (side_mask(allegiance(s.unit)) & sides) == 0)
                continue;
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
    const Slot* slot(UnitId id) const {
        if (id == kNoUnit || id > slots_.size()) return nullptr;
        const Slot& s = slots_[id - 1];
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
