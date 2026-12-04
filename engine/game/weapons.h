// Waffen im Einsatz: Ausrüsten, Zielwahl nach Auftrag und Verhaltensmodus, Feuern im Takt, Nahkampf, Klappziele
// (docs/engine/objekte-einheiten.md 3.4, 3.10, 3.11; docs/engine/ki-missionen.md 3.4; Paket w6-waffen).
//
// Belegt aus dem Original (Nachbau und Ghidra, Nvidia-Stand), Einzelheiten in weapons.cpp und game/weapon_table.h:
// - Feuern ist Nachricht 0x23b an das Waffenobjekt. Jede Waffenklasse prüft mit attack_check_flags_42d650:
//   Bit 4 außer Reichweite (Abstand > RANGE der Waffe), 2 zu nah (Mindestabstand der Klasse), 0x10 keine Munition,
//   0x20 nicht ausgerichtet (Kegel cos 10 Grad), 0x40 Abklingzeit läuft, 8 keine Sichtlinie (fn_4a6340), 0x80 verfehlt
//   (rand() % 100 + 1 > trunc(ACC des Trägers) + 40). Der Wurf fällt bei jedem Versuch, auch wenn ein anderes Bit
//   schon gesetzt ist. Nur Ergebnis 0 trifft; 0x80 allein verbraucht Munition, setzt die Abklingzeit aber nicht zurück.
// - Sofortschüsse (Leichtgewehr, Smart Rifle) treffen ohne Geschoss: fn_4a5280(Waffe, Ziel, Abstand 0, ...).
// - Zielwahl ohne Auftrag (unit_command_update_424f70 Fall 0, target_find_nearest_423260): nächster Gegner der
//   anderen Partei innerhalb RANGE des Trägers mal Sichtfaktor des Gegners (Tarnung 0.5), lebend, ohne die Typen 29, 30,
//   45; in den Modi Tarnung und Normal ohne die Typen 16 (Chariot) und 27 (Arbeiter-Bug). Unterwegs (Auftrag Move)
//   nach dispatch_by_mode64_429e90: Tarnung feuert nur bis 7.5 m, Angriffslust bis 12 m, Normal und Berserker auf
//   jeden erfassten Gegner.
//
// Modi: Original +0x64 & 3 mit 0 Tarnung, 1 Normal, 2 Angriffslust, 3 Berserker (0x21e; C1M1A prüft 0, 2, 3 über
// send_255_equals_4e88e0). units::Behaviour hat eine andere Reihenfolge; Umrechnung nur über original_mode.
//
// Seit Welle 8 (w8-waffen), Einzelheiten in weapons.cpp:
// - Zielwahl nach Waffe und Ziel wie cmd_allowed_for_type_429d40 (game/weapon_table.h weapon_may_target): gefangene
//   Bugs sind nie Ziel, das Fanggewehr nimmt nur fangbare Bugs. Wanzenlöcher (Typ 0x22) beschießen alle übrigen Waffen
//   auch ohne Befehl (target_find_nearest_423260 ruft cmd_allowed_for_type_429d40, das für 0x22 1 liefert).
// - Fanggewehr (Klasse 0xd8): Netz als Geschoss (ProjectileSystem, BugCaptured). Abholen: request_pickup startet die
//   Sequenz des Fangschiffs (SequenceStart, wie entry_e1_message_493700 auf 0xf13), deren Befehl "CapShipPickUpBug"
//   als SequenceMessage den Bug abholt (CaptureCollected). Ein gefangener Bug feuert nicht und bleibt stehen.
// - Klappziele zählen den Typ der Schadensquelle (Waffe des Schützen oder 0x53 für Geschosse, 0x473b10), nicht die
//   erste Waffe des Schützen.
// - Granaten fliegen im Bogen zum Zielpunkt (ProjectileFlight::Ballistic), Plasma-Bugs feuern ohne Schaden.
//
// Befund C3M4 (Durchlauf Welle 7: elf Soldaten tot in 10 s, 26 Schadensereignisse, zusammen 733,2, kein Bug im Bild):
// Nachgestellt mit restta (Stand Vorbereitung Welle 8, --mission C3M4 --seed 1, Debug "weapons" nach 90 Bildern):
// der Leutnant (Einheit 67, Granatwerfer 160) zielt auf einen Bauwagen ST_UNIT_TYPE_PE_CONSTRUCTION_VEHICLE der Partei
// Computer (Einheit 49, Platzierung "P ... 2", 73 m entfernt), "schüsse 3", "treffer 25", "tote 11". Die Granate flog
// gerade aus 1.2 m Höhe und traf den nächsten Kameraden der Keilform als Einheitenkreis (0.5 + 0.1 m), Explosion mit
// RANGE 15 der Granate 80 (HP -50, ARM -30, Flag 0x100: ungeteilt) mitten im Team. Im Original fliegt die Granate im
// Bogen (0x453ec0) und prüft im Flug nur Karte und Kartenobjekte, nicht Einheiten. Plasma-Bugs waren nicht beteiligt
// (sechs auf der Karte, alle über 300 m entfernt) und machen im Original keinen Schaden (Klasse 0xac hat keinen Fall für
// 0x23b, die Kugel der Klasse 0xad ruft fn_4a5280 nie). Die Zielwahl selbst ist wie im Original: der Bauwagen (Typ
// 0x37, Klasse 0xbc antwortet auf 0x21c immer 0) ist ein gültiges Ziel. Korrektur: Bogenflug, Test in
// test_weapons_combat.cpp mit den Werten der Installation (kein Schaden am Team in 10 s).
//
// Phase: tick in Phase C (Waffen und Schaden, architektur.md 14 Verbindungen 2), nach Bewegung und KI.
#pragma once

#include "core/debug_commands.h"
#include "core/frame_clock.h"
#include "core/random.h"
#include "game/events.h"
#include "game/projectiles.h"
#include "game/units/attr_table.h"
#include "game/units/type_catalog.h"
#include "game/units/unit.h"
#include "game/units/weapon_mods.h"
#include "game/weapon_table.h"

#include <array>
#include <cstdint>
#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace restta::game {

// Modus des Originals (+0x64 & 3): 0 Tarnung, 1 Normal, 2 Angriffslust, 3 Berserker.
int original_mode(units::Behaviour b);

// Marken in GameEvent::text für EventKind::ScriptSignal, über die ein Missionsskript die Klappziele steuert, ohne
// WeaponSystem zu kennen (mission::ScriptHost hat dafür keinen Weg): a = Typ, b = 0 oder 1. WeaponSystem liest sie im
// nächsten Tick (Phase C nach dem Skript in Phase D).
inline constexpr std::string_view kSignalPopRaise = "poptarget.raise";    // 0x23b, send_23b_to_computer_type_4e8ae0
inline constexpr std::string_view kSignalPopEnable = "poptarget.enable";  // 0x241, send_241_to_computer_type_4e8b50
// Marke des Klappziels bei falscher Waffe (Nachricht 0x932 an die Mission): unit = Ziel, other = Schütze, a = 0x932,
// b = Waffentyp.
inline constexpr std::string_view kSignalPopWrongWeapon = "poptarget.wrong_weapon";

// Ergebnisbits von attack_check_flags_42d650.
enum FireCheck : uint32_t {
    FireTooClose = 0x2,
    FireOutOfRange = 0x4,
    FireNoSight = 0x8,
    FireNoAmmo = 0x10,
    FireNotAimed = 0x20,
    FireCooldown = 0x40,
    FireMissed = 0x80,
};

// Laufzeit einer Waffe, die WeaponState nicht trägt.
struct WeaponRuntime {
    float since_shot = 0.0f;   // s seit dem letzten Treffer (Waffenobjekt +0x08)
    float interval = 0.0f;     // s, Takt der Klasse (CooldownRule)
    float ammo = -1.0f;        // Munitionseinheiten (Summe aller Magazine), < 0 unbegrenzt
    float ammo_per_shot = 0.0f;  // AMMO der Waffe (Attribut +0x58, negativ = Verbrauch); Strahl: je Sekunde
    int32_t class_id = -1;
    uint32_t last_check = 0;   // Ergebnis des letzten Versuchs
    uint64_t last_fire_tick = 0;
};

class WeaponSystem {
public:
    // catalog: Typkatalog (Klassenkennung +0x04, Vorgabewaffe +0x10). projectiles: Geschosse, Schussbilder, Schaden.
    WeaponSystem(const units::TypeCatalog& catalog, const units::AttrTable& attr, const units::WeaponMods& mods,
                 MsvcRand& rng, ProjectileSystem& projectiles, RayTest ray = {});
    ~WeaponSystem();
    WeaponSystem(const WeaponSystem&) = delete;
    WeaponSystem& operator=(const WeaponSystem&) = delete;

    void set_ray_test(RayTest ray) { ray_ = std::move(ray); }

    // ---------------------------------------------------------------- Ausrüsten
    // Waffen aus dem Typ: Vorgabewaffe des Katalogs (+0x10), sonst die Verweise des Attributsatzes mit Flag 0x8
    // (Klaue eines Bugs, uniman_create_unit_497420 legt die Kinder aus +0x84 an). Rückgabe: Zahl der belegten Plätze.
    int equip(units::Unit& u);
    // Waffen aus der Ausrüstung eines Soldaten (Plätze 0 und 1 des Zugs, Soldier::equipment); harness: Kampfgeschirr
    // (Typ 203) in der Ausrüstung, dann NumHarnessClips statt NumClips Magazine (vermutet).
    int equip(units::Unit& u, std::span<const units::TypeId> weapons, bool harness = false);
    // Ein Platz: Reichweite (RANGE der Waffe), Mindestabstand (Klasse), Munition, Takt.
    units::WeaponState make_weapon(units::TypeId weapon, bool harness = false) const;

    // ---------------------------------------------------------------- Je Tick (Phase C)
    void tick(units::UnitList& units, EventQueue& events, const FrameTime& time, uint64_t tick);

    // ---------------------------------------------------------------- Klappziele (Klasse 0xf7, 0x473b10)
    // Nachricht 0x23b an alle Computer-Einheiten des Typs (send_23b_to_computer_type_4e8ae0): aufklappen bzw.
    // abklappen. Rückgabe: Zahl der Ziele.
    int raise_targets(units::UnitList& units, units::TypeId type, bool up, uint64_t tick);
    // Nachricht 0x241 (send_241_to_computer_type_4e8b50): 1 erlaubt Aufklappen bei Nähe eines Terraners, 0 sperrt es.
    int enable_targets(units::UnitList& units, units::TypeId type, bool on);
    bool is_pop_target(const units::Unit& u) const;
    bool target_raised(units::UnitId id) const;

    // ---------------------------------------------------------------- Abfragen
    // Abstand, bis zu dem die erste Waffe als "in Reichweite" gilt: RANGE - 2 (range_flag_update_4235f0); 0 ohne
    // Waffe. Für die Bewegung beim Auftrag Attack.
    float attack_range(const units::Unit& u) const;
    // Darf a b als Ziel nehmen (Partei, lebend, Typfilter, Klappziel oben)? explicit_order: Auftrag Attack (ohne die
    // Typfilter der Modi).
    bool valid_target(const units::Unit& a, const units::Unit& b, bool explicit_order) const;
    const WeaponRuntime* runtime(units::UnitId id, int slot) const;

    // ---------------------------------------------------------------- Fang (seit Welle 8)
    // Kennung der Sequenz des Fangschiffs in SequenceStart::a: Basis plus Kennung des Bugs (vom Paket gewählt, je
    // Einsatz eindeutig, Entscheidung 13.27 b).
    static constexpr int32_t kCaptureSequenceBase = 0x0e10000;
    // Abholen anfordern (entry_e1_message_493700 Nachricht 0xf13, im Original aus command_buttons_update_4a98f0 Modus 9
    // mit einem gefangenen Bug als Ziel): SequenceStart mit text = kCaptureSequencePath, a = Kennung, unit = Bug, pos =
    // Lage des Bugs. Rückgabe die Kennung, 0 ohne Fang, schon abgeholt, schon angefordert oder ohne Netz. Das Abholen
    // selbst kommt mit dem Befehl "CapShipPickUpBug" der Sequenz (SequenceMessage, siehe weapons.cpp).
    int32_t request_pickup(units::UnitList& units, EventQueue& events, units::UnitId bug);
    bool captured(units::UnitId bug) const { return projectiles_.captured(bug); }

    struct Counters {
        uint64_t attempts = 0;  // Versuche (Nachricht 0x23b)
        uint64_t shots = 0;     // abgegebene Schüsse (Treffer und Fehlschüsse)
        uint64_t hits = 0;      // Schüsse mit Ergebnis 0
        uint64_t misses = 0;    // Ergebnis 0x80
        uint64_t melee = 0;     // Nahkampftreffer
        uint64_t nets = 0;      // abgefeuerte Fangnetze (seit Welle 8)
        uint64_t pickups = 0;   // angeforderte Abholungen
        uint64_t collected = 0; // abgeholte Bugs (CaptureCollected)
    };
    const Counters& counters() const { return counters_; }

    // Debug-Befehl "weapons" (nur lesen, Entscheidung 13.13). Im Engine-Lauf meldet der Konstruktor ihn bei
    // debug::active() an; Tests rufen register_debug mit eigenem Register.
    void register_debug(debug::Registry& registry);
    // Ausgabe des Befehls als Zeilen (auch für Tests).
    std::vector<std::string> debug_lines() const;

    // Vergessen, was zur Einheit gehört (Aufräumen).
    void forget(units::UnitId id);

private:
    struct PopTarget {
        bool raised = false;
        bool enabled = true;         // Bit 0x10 von +0x38 gelöscht
        bool timer_running = false;  // Lebensbalken sichtbar (+0x40 Bit 0 gelöscht), Zeitzähler +0x4c läuft
        float timer = 0.0f;
        bool anim_set = false;       // Animation nach dem Zustand gesetzt (erster Tick)
    };
    struct UnitSlots {
        std::array<WeaponRuntime, units::kWeaponSlots> slots{};
        bool engaged = false;  // hat im letzten Tick ein Ziel bearbeitet (Zustand Attacking)
    };

    PopTarget& pop(const units::Unit& u);
    void set_raised(units::Unit& u, PopTarget& p, bool up, uint64_t tick);
    bool terran_near(const units::UnitList& units, const units::Unit& target) const;
    WeaponRuntime make_runtime(units::TypeId weapon, bool harness) const;
    float sight_factor(const units::Unit& target) const;
    void tick_pop_targets(units::UnitList& units, EventQueue& events, float dt, uint64_t tick);
    void on_sequence_message(units::UnitList& units, EventQueue& events, const GameEvent& e, uint64_t tick);
    void hold_captured(units::Unit& u, uint64_t tick);
    units::TypeId active_weapon(const units::Unit& u) const;
    units::UnitId choose_target(units::UnitList& units, units::Unit& u, int mode);
    void fire(units::UnitList& units, EventQueue& events, units::Unit& u, int slot, units::Unit& target, float dt,
              uint64_t tick);
    vec3 muzzle_of(const units::Unit& u) const;
    vec3 aim_point(const units::Unit& u) const;
    bool sight_blocked(const units::UnitList& units, vec3 from, vec3 to, units::UnitId shooter,
                       units::UnitId target) const;
    void on_pop_target_hit(EventQueue& events, units::Unit& target, units::UnitId shooter, units::TypeId weapon);

    const units::TypeCatalog& catalog_;
    const units::AttrTable& attr_;
    const units::WeaponMods& mods_;
    MsvcRand& rng_;
    ProjectileSystem& projectiles_;
    RayTest ray_;
    std::unordered_map<units::UnitId, UnitSlots> units_;
    std::unordered_map<units::UnitId, PopTarget> pops_;
    std::unordered_map<int32_t, units::UnitId> pending_;  // angeforderte Sequenzen des Fangschiffs: Kennung -> Bug
    const units::UnitList* last_units_ = nullptr;
    Counters counters_;
    uint64_t last_tick_ = 0;
    uint64_t event_cursor_ = 0;  // Leser der Ereignisse (UnitDamaged an Klappzielen)
    debug::Registration reg_;
};

}  // namespace restta::game
