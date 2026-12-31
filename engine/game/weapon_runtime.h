// Ergebnisbits und Laufzeitzustand der Waffen, Klappziele und Angriffe (game::WeaponSystem, game/weapons.h).
#pragma once

#include "game/units/unit.h"
#include "game/units/unit_types.h"

#include <array>
#include <cstdint>

namespace restta::game {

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
    float since_shot = 0.0f;     // s seit dem letzten Treffer (Waffenobjekt +0x08)
    float interval = 0.0f;       // s, Takt der Klasse (CooldownRule)
    float ammo = -1.0f;          // Munitionseinheiten (Summe aller Magazine), < 0 unbegrenzt
    float ammo_per_shot = 0.0f;  // AMMO der Waffe (Attribut +0x58, negativ = Verbrauch); Strahl: je Sekunde
    int32_t class_id = -1;
    uint32_t last_check = 0;  // Ergebnis des letzten Versuchs
    uint64_t last_fire_tick = 0;
    // Seit der Integration von Welle 9 (Nachschub am Munitionsdepot, unit_refill_in_range_46d0d0): Munitionstyp (Kind
    // mit Flag 0x40), Inhalt eines Magazins (AMMO der Munition) und voller Vorrat (Magazine mal Inhalt); kNoType ohne.
    units::TypeId ammo_type = units::kNoType;
    float clip = 0.0f;
    float full = 0.0f;
};

// Klappziel (Klasse 0xf7, 0x473b10).
struct PopTarget {
    bool raised = false;
    bool enabled = true;         // Bit 0x10 von +0x38 gelöscht
    bool timer_running = false;  // Lebensbalken sichtbar (+0x40 Bit 0 gelöscht), Zeitzähler +0x4c läuft
    double timer = 0.0;
    bool anim_set = false;  // Animation nach dem Zustand gesetzt (erster Tick)
};

// Laufender Angriff eines Bugs (approach_target_435c10, Bit 0x2000 bis zum Ende der Animation und der Pause).
struct Swing {
    bool active = false;
    double time = 0.0;      // s seit Beginn
    float length = 0.0f;    // s, Animation plus Pause
    float next_hit = 0.0f;  // s des nächsten Treffers
    float hit_step = 0.0f;  // s zwischen den Treffern
    int hits_left = 0;
    int slot = 0;
    units::UnitId target = units::kNoUnit;
};

// Kopf des Tankers (+0x194 und die Animation dazu). Aborting: Senken nach abgebrochenem Heben.
enum class TankerHead : uint8_t { Down, Raising, Up, Lowering, Aborting };

// Was WeaponSystem je Einheit führt: Waffenplätze, Zielhaltezeit, Niederschlag, Zucken, laufender Angriff.
struct UnitSlots {
    std::array<WeaponRuntime, units::kWeaponSlots> slots{};
    bool engaged = false;  // hat im letzten Tick ein Ziel bearbeitet (Zustand Attacking)
    // Seit Welle 9.
    float retain = -1.0f;        // s, Haltezeit des Ziels (+0x84)
    bool hit = false;            // getroffen (+0x6c): gilt, solange das damalige Ziel erfasst bleibt
    uint64_t seen_hit_tick = 0;  // zuletzt ausgewerteter Unit::last_hit_tick
    int switched_from = -1;      // Platz der Sonderwaffe, die ein Treffer weggesteckt hat (Bit 0x100 in +0x2c)
    bool halted = false;         // unterwegs stehen geblieben
    // Seit Welle 10.
    uint32_t seen_serial = 0;  // zuletzt gesehener Befehl: ein neuer löscht hit (0x266: +0x6c = 0)
    float down_left = 0.0f;    // s, Soldat liegt
    Swing swing;
    float flinch_left = 0.0f;  // s, Bug zuckt
    float since_wound = 0.0f;  // s seit der letzten Reaktion (+0x6c)
    float wound_now = 0.0f;    // Schaden im laufenden Fenster (+0x78)
    float wound_last = 0.0f;   // Schaden im letzten Fenster (+0x7c)
    float wound_clock = 0.0f;  // s im laufenden Fenster
    TankerHead head = TankerHead::Down;
    float head_left = 0.0f;      // s, Heben oder Senken läuft
    bool point_blocked = false;  // order Artillery: the last try had no line of sight or was too far, walk on
};

// What the weapons did since the start of the mission, for the debug command "weapons" and the tests.
struct WeaponCounters {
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

}  // namespace restta::game
