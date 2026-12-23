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
//   anderen Partei innerhalb RANGE des Trägers mal Sichtfaktor des Gegners (Tarnung 0.5), lebend, ohne die Typen 29,
//   30, 45; in den Modi Tarnung und Normal ohne die Typen 16 (Chariot) und 27 (Arbeiter-Bug). Unterwegs (Auftrag Move)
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
// Seit Welle 9 (w9-gefecht), das Gefecht aus der Nähe (Belege aus Ghidra, Nvidia-Stand, Einzelheiten in weapons.cpp):
// - Vergeltung: Das Original gibt Soldaten den Angreifer NICHT als Ziel. Nachricht 0x219 (entry_c8_message_413930)
// setzt
//   nur +0x6c (getroffen) und tauscht eine Sonderwaffe in der Hand gegen eine gewöhnliche (select_best_entry_42b8b0,
//   Bit 0x100 in +0x2c), bis sich das Ziel ändert (target_find_nearest_423260 stellt die alte Waffe wieder her). Den
//   Angreifer nehmen nur Bugs (msg_335_handle_43db70, siehe ai/bug_ai.h).
// - Zielwahl: Ein neues Ziel hält 0,4 s (kTargetRetainSeconds), danach gewinnt wieder der nächste erfasste Gegner; nur
//   Berserker bleiben an ihrem Ziel. Ein Wanzenloch hält also niemanden fest, wenn ein Krieger näher kommt.
// - Sonderwaffen (Granatwerfer, Raketen, Fanggewehr; is_special_weapon) feuern nur auf einen Befehl Attack, einen
//   Schuss je Befehl; Berserker wechseln dafür auf eine gewöhnliche Waffe. Eine Prüfung auf Kameraden neben dem Ziel
//   gibt es im Original nicht.
// - Aktive Waffe: Unit::active_weapon (im Original der erste Eintrag der Liste +0xd0); bei leerer Waffe Wechsel auf die
//   nächste mit Munition (list_select_next_423a40).
// - Anhalten zum Kämpfen (dispatch_by_mode64_429e90): Ein Soldat unterwegs (Auftrag Move) bleibt stehen, in Tarnung und
//   Normal sobald er getroffen wurde und das Ziel in Reichweite ist, in Angriffslust sobald das Ziel unter 12 m ist;
//   der Auftrag bleibt und läuft weiter, wenn die Lage vorbei ist. Hier: state = Attacking bei Auftrag Move (halted()).
//   Die Bewegung (mission/move) muss dann stehen bleiben (Verbindung der Integration).
//
// Seit Welle 10 (w10-gefecht-original), am Original ausgerichtet (Adressen in weapons.cpp und game/weapon_table.h):
// - Angriffstakt der Bugs aus der Angriffsanimation (Krieger 1 / SPD plus "attackpause" = 2,8 s statt 1,6 s), Treffer
//   im Bild des Ereignisses 0x21b; Spucker spucken (Geschoss 78 im Bogen mit Vorhalt) statt wirkungslos zu feuern.
// - Niederschlag: Ein Treffer mit Typflag 0x200 hält einen Soldaten für die Länge der Animation fest ("liegt"); Bugs
//   zucken (zurückgestoßen von Quellen mit 0x400, sonst ab 10 Schaden in 200 ms), das bricht ihren Angriff ab.
// - Sichtlinie gegen die Dreiecke der Modelle (units::UnitBodies, fn_4a6340), ohne Modelle ein Rumpfzylinder.
// - Anhalten nur mit freier Sicht, ein neuer Befehl hebt es auf; Strukturen halten an wie jedes Ziel.
//
// Befund C3M4 (Durchlauf Welle 7, Granate im Team): docs/engine/objekte-einheiten.md 3.12.
//
// Phase: tick in Phase C (Waffen und Schaden, architektur.md 14 Verbindungen 2), nach Bewegung und KI.
#pragma once

#include "core/debug_commands.h"
#include "core/frame_clock.h"
#include "core/random.h"
#include "game/events.h"
#include "game/projectiles.h"
#include "game/rhino_charge.h"
#include "game/units/attr_table.h"
#include "game/units/hit_volume.h"
#include "game/units/type_catalog.h"
#include "game/units/unit.h"
#include "game/units/weapon_mods.h"
#include "game/weapon_runtime.h"
#include "game/weapon_table.h"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace restta::game {

// Modus des Originals (+0x64 & 3): 0 Tarnung, 1 Normal, 2 Angriffslust, 3 Berserker.
int original_mode(units::Behaviour b);

// Anfangsgeschwindigkeit der Spucke wie circle_solve_out3_4a5df0 (seit Welle 10): waagerecht kSpitSpeed auf den Punkt,
// an dem sie das mit target_velocity laufende Ziel trifft (ohne Lösung auf die Lage jetzt), senkrecht
// dz / t + 4,9 t (0x55c5f4). ORIGINAL: Die Flugbahn fällt mit 9 statt 9,8 m/s², die Spucke kommt also etwas zu hoch an.
vec3 spit_velocity(vec3 from, vec3 target, vec3 target_velocity);

// Marken in GameEvent::text für EventKind::ScriptSignal, über die ein Missionsskript die Klappziele steuert, ohne
// WeaponSystem zu kennen (mission::ScriptHost hat dafür keinen Weg): a = Typ, b = 0 oder 1. WeaponSystem liest sie im
// nächsten Tick (Phase C nach dem Skript in Phase D).
inline constexpr std::string_view kSignalPopRaise = "poptarget.raise";    // 0x23b, send_23b_to_computer_type_4e8ae0
inline constexpr std::string_view kSignalPopEnable = "poptarget.enable";  // 0x241, send_241_to_computer_type_4e8b50
// 0x242 (value = Faktor): Gesundheit der Klappziele des Typs a mal Faktor. C1M1A schickt sie beim Anlegen mit 0,08 an
// Rot und 0,065 an Blau (c1m1a_find_special_units_4e81b0); der Text ist der der Marke in mission/scripts/c1m1a.h.
inline constexpr std::string_view kSignalPopScale = "poptarget_242";
// Marke des Klappziels bei falscher Waffe (Nachricht 0x932 an die Mission): unit = Ziel, other = Schütze, a = 0x932,
// b = Waffentyp.
inline constexpr std::string_view kSignalPopWrongWeapon = "poptarget.wrong_weapon";

class WeaponSystem {
public:
    // catalog: Typkatalog (Klassenkennung +0x04, Vorgabewaffe +0x10). projectiles: Geschosse, Schussbilder, Schaden.
    WeaponSystem(const units::TypeCatalog& catalog, const units::AttrTable& attr, const units::WeaponMods& mods,
                 MsvcRand& rng, ProjectileSystem& projectiles, RayTest ray = {});
    ~WeaponSystem();
    WeaponSystem(const WeaponSystem&) = delete;
    WeaponSystem& operator=(const WeaponSystem&) = delete;

    void set_ray_test(RayTest ray) { ray_ = std::move(ray); }
    // Sichtlinie auf Strukturen ohne eigenes Modell (Schneehügel): das Kartenobjekt des Ziels versperrt nicht.
    void set_own_ray_test(OwnRayTest ray) { own_ray_ = std::move(ray); }
    // Seit Welle 10: Körper der Einheiten aus den Modellen (Engine: units::ModelBodies mit UnitDrawer::model_path) für
    // Sichtlinie und Längen des Niederschlags. Ohne: Rumpfzylinder und die Längen aus game/weapon_table.h.
    void set_bodies(std::shared_ptr<units::UnitBodies> bodies) { bodies_ = std::move(bodies); }

    // Waffen aus dem Typ: Vorgabewaffe des Katalogs (+0x10), sonst die Verweise des Attributsatzes mit Flag 0x8
    // (Klaue eines Bugs, uniman_create_unit_497420 legt die Kinder aus +0x84 an). Rückgabe: Zahl der belegten Plätze.
    int equip(units::Unit& u);
    // Waffen aus der Ausrüstung eines Soldaten (Plätze 0 und 1 des Zugs, Soldier::equipment); harness: Kampfgeschirr
    // (Typ 203) in der Ausrüstung, dann NumHarnessClips statt NumClips Magazine (vermutet).
    int equip(units::Unit& u, std::span<const units::TypeId> weapons, bool harness = false);
    // Ein Platz: Reichweite (RANGE der Waffe), Mindestabstand (Klasse), Munition, Takt.
    units::WeaponState make_weapon(units::TypeId weapon, bool harness = false) const;

    // Je Tick (Phase C).
    void tick(units::UnitList& units, EventQueue& events, const FrameTime& time, uint64_t tick);

    // Klappziele (Klasse 0xf7, 0x473b10): Nachricht 0x23b an alle Computer-Einheiten des Typs
    // (send_23b_to_computer_type_4e8ae0): aufklappen bzw. abklappen. Rückgabe: Zahl der Ziele.
    int raise_targets(units::UnitList& units, units::TypeId type, bool up, uint64_t tick);
    // Nachricht 0x241 (send_241_to_computer_type_4e8b50): 1 erlaubt Aufklappen bei Nähe eines Terraners, 0 sperrt es.
    int enable_targets(units::UnitList& units, units::TypeId type, bool on);
    // Nachricht 0x242 (0x473b10): Gesundheit und Höchstwert mal factor.
    int scale_targets(units::UnitList& units, units::TypeId type, float factor) const;
    bool is_pop_target(const units::Unit& u) const;
    bool target_raised(units::UnitId id) const;

    // Munitionsdepot (seit der Integration von Welle 9), Klasse 0xbe (entry_be_message_46d730): Vorrat beim Anlegen =
    // ContextSensitiveValue des Typs (+0x368, +0x36c), je Takt (0x213) unit_refill_in_range_46d0d0. Rest des Vorrats,
    // leer für Einheiten, die kein Depot sind.
    std::optional<float> dump_stock(units::UnitId id) const;

    // Abstand, bis zu dem die aktive Waffe als "in Reichweite" gilt: RANGE - 2 (range_flag_update_4235f0); 0 ohne
    // Waffe. Für die Bewegung beim Auftrag Attack.
    static float attack_range(const units::Unit& u);
    // The last shot of the weapon in hand found no line of sight (bit 8 of attack_check_flags_42d650). With an attack
    // order the original then walks on to the target (cmd_target_step_4241d0 returns 3, case 1 of
    // unit_command_update_424f70 calls dispatch_by_mode64_429e90).
    bool no_sight(const units::Unit& u) const;
    // Platz der Waffe in der Hand: Unit::active_weapon, wenn belegt, sonst der erste belegte; -1 ohne Waffe.
    static int active_slot(const units::Unit& u);
    // Die Einheit soll stehen bleiben: unterwegs zum Kämpfen angehalten (seit Welle 9), seit Welle 10 auch ein
    // niedergeschlagener Soldat und ein Bug im Angriff oder beim Zucken.
    bool halted(units::UnitId id) const;
    // Niedergeschlagen (Zustand 6 oder 7 des Originals).
    bool down(units::UnitId id) const;
    // Darf a b als Ziel nehmen (Partei, lebend, Typfilter, Klappziel oben)? explicit_order: Auftrag Attack (ohne die
    // Typfilter der Modi).
    bool valid_target(const units::Unit& a, const units::Unit& b, bool explicit_order) const;
    const WeaponRuntime* runtime(units::UnitId id, int slot) const;

    // Fang (seit Welle 8): Kennung der Sequenz des Fangschiffs in SequenceStart::a: Basis plus Kennung des Bugs (vom
    // Paket gewählt, je Einsatz eindeutig, Entscheidung 13.27 b).
    static constexpr int32_t kCaptureSequenceBase = 0x0e10000;
    // Abholen anfordern (entry_e1_message_493700 Nachricht 0xf13, im Original aus command_buttons_update_4a98f0 Modus 9
    // mit einem gefangenen Bug als Ziel): SequenceStart mit text = kCaptureSequencePath, a = Kennung, unit = Bug, pos =
    // Lage des Bugs. Rückgabe die Kennung, 0 ohne Fang, schon abgeholt, schon angefordert oder ohne Netz. Das Abholen
    // selbst kommt mit dem Befehl "CapShipPickUpBug" der Sequenz (SequenceMessage, siehe weapons.cpp).
    int32_t request_pickup(units::UnitList& units, EventQueue& events, units::UnitId bug);
    bool captured(units::UnitId bug) const { return projectiles_.captured(bug); }

    struct Counters {
        uint64_t attempts = 0;    // Versuche (Nachricht 0x23b)
        uint64_t shots = 0;       // abgegebene Schüsse (Treffer und Fehlschüsse)
        uint64_t hits = 0;        // Schüsse mit Ergebnis 0
        uint64_t misses = 0;      // Ergebnis 0x80
        uint64_t melee = 0;       // Nahkampftreffer
        uint64_t nets = 0;        // abgefeuerte Fangnetze (seit Welle 8)
        uint64_t pickups = 0;     // angeforderte Abholungen
        uint64_t collected = 0;   // abgeholte Bugs (CaptureCollected)
        uint64_t switches = 0;    // Waffenwechsel (getroffen, leer, Berserker, zurück), seit Welle 9
        uint64_t halts = 0;       // unterwegs zum Kämpfen stehen geblieben, seit Welle 9
        uint64_t knockdowns = 0;  // Niederschläge von Soldaten, seit Welle 10
        uint64_t flinches = 0;    // Zucken oder Rückstoß eines Bugs, seit Welle 10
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
    // Die Listen und die Zeit des Schritts, in dem eine Einheit handelt (Phase C, Tick tick, Bildzeit dt).
    struct Step {
        units::UnitList& units;
        EventQueue& events;
        float dt;
        uint64_t tick;
    };
    // Strecke der Sichtprobe von shooter auf target.
    struct Sightline {
        vec3 from;
        vec3 to;
        units::UnitId shooter = units::kNoUnit;
        units::UnitId target = units::kNoUnit;
    };

    PopTarget& pop(const units::Unit& u);
    static void set_raised(units::Unit& u, PopTarget& p, bool up, uint64_t tick);
    bool terran_near(const units::UnitList& units, const units::Unit& target) const;
    WeaponRuntime make_runtime(units::TypeId weapon, bool harness) const;
    static float sight_factor(const units::Unit& target);
    void tick_pop_targets(units::UnitList& units, EventQueue& events, float dt, uint64_t tick);
    // Tote Cherrybomber, deren Explosion fällig ist (kCherrybomberType).
    void tick_bursts(units::UnitList& units, EventQueue& events, float dt, uint64_t tick);
    // Nachschub an allen Munitionsdepots (unit_refill_in_range_46d0d0); Rückgabe: Zahl der nachgefüllten Magazine.
    int tick_ammo_dumps(units::UnitList& units);
    void on_sequence_message(units::UnitList& units, EventQueue& events, const GameEvent& e, uint64_t tick);
    static void hold_captured(units::Unit& u, uint64_t tick);
    static units::TypeId active_weapon(const units::Unit& u);
    units::UnitId choose_target(units::UnitList& units, units::Unit& u, UnitSlots& s, int mode);
    // Ziel aus dem Auftrag Attack oder (Bugs) aus der KI; leer: freie Zielwahl.
    std::optional<units::UnitId> fixed_target(units::UnitList& units, units::Unit& u) const;
    void switch_weapon(units::Unit& u, int slot);
    // select_best_entry_42b8b0: erster Platz mit gewöhnlicher Waffe und Munition, sonst die Ersatzwaffe 0xb9; -1 ohne.
    static int best_ordinary_slot(const units::Unit& u, const UnitSlots& s);
    // list_select_next_423a40: nächster anderer Platz mit Munition (nicht 0xb9, 0xc0), sonst 0xb9; -1 ohne.
    static int next_loaded_slot(const units::Unit& u, const UnitSlots& s, int from);
    // Auswirkungen der Schadensmeldung und der leeren Waffe auf die Waffe in der Hand, vor der Zielwahl.
    void update_weapon_in_hand(units::Unit& u, UnitSlots& s);
    // Anhalten zum Kämpfen unterwegs (dispatch_by_mode64_429e90).
    void update_halt(const units::UnitList& units, units::Unit& u, UnitSlots& s, const units::Unit* target);
    void update_head(const units::Unit& u, UnitSlots& s, const units::Unit* target, float dt);  // Tanker
    // Vorgemerkte Treffer (Nachricht 0x219) in Niederschlag und Zucken umsetzen.
    void apply_reactions(units::UnitList& units, uint64_t tick);
    // Liegen, Zucken und der laufende Angriff eines Bugs; false: die Einheit handelt in diesem Tick nicht.
    bool update_reaction(const Step& step, units::Unit& u, UnitSlots& s);
    float clip_length(const units::Unit& u, std::string_view clip, float fallback) const;
    // Angriff eines Bugs beginnen (Klaue, Spucke, Plasma) und seine Treffer ausführen.
    void start_swing(const Step& step, units::Unit& u, int slot, units::Unit& target);
    void advance_swing(const Step& step, units::Unit& u, UnitSlots& s);
    void swing_hit(const Step& step, units::Unit& u, int slot, units::Unit& target);
    // Zielwahl, Anhalten und Feuern einer Einheit, die weder liegt noch zuckt.
    void engage(const Step& step, units::Unit& u, UnitSlots& s);
    void fire(units::UnitList& units, EventQueue& events, units::Unit& u, int slot, units::Unit& target, float dt,
              uint64_t tick);
    static vec3 muzzle_of(const units::Unit& u);
    vec3 aim_point(const units::Unit& u) const;
    bool sight_blocked(const units::UnitList& units, const Sightline& line) const;
    // Strahl gegen Welt und Kartenobjekte; das eigene Kartenobjekt des Ziels versperrt nicht.
    bool world_blocks(const vec3& from, const vec3& to, const units::Unit* aim, float len) const;
    void debug_weapons(std::vector<std::string>& out, int& armed) const;
    void debug_pop_targets(std::vector<std::string>& out) const;
    void debug_captures(std::vector<std::string>& out, int& held, int& collected) const;
    void on_pop_target_hit(EventQueue& events, units::Unit& target, units::UnitId shooter, units::TypeId weapon);

    const units::TypeCatalog& catalog_;
    const units::AttrTable& attr_;
    const units::WeaponMods& mods_;
    MsvcRand& rng_;
    ProjectileSystem& projectiles_;
    RayTest ray_;
    OwnRayTest own_ray_;
    std::shared_ptr<units::UnitBodies> bodies_;
    std::unordered_map<units::UnitId, UnitSlots> units_;
    std::unordered_map<units::UnitId, PopTarget> pops_;
    struct Burst {
        units::UnitId bomber = units::kNoUnit;
        float left = 0.0f;  // s bis zum Ende von "attack2"
    };
    std::vector<Burst> bursts_;
    RhinoCharge charge_;
    std::unordered_map<units::UnitId, float> dumps_;      // Munitionsdepot -> Rest des Vorrats (+0x36c)
    std::unordered_map<int32_t, units::UnitId> pending_;  // angeforderte Sequenzen des Fangschiffs: Kennung -> Bug
    const units::UnitList* last_units_ = nullptr;
    Counters counters_;
    friend class SniperRifle;                    // game/sniper_rifle.h
    units::UnitId scope_user_ = units::kNoUnit;  // looks through the sniper scope
    uint64_t last_tick_ = 0;
    uint64_t event_cursor_ = 0;  // Leser der Ereignisse (UnitDamaged an Klappzielen)
    debug::Registration reg_;
};

}  // namespace restta::game
