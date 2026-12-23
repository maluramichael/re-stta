// Schaden zwischen Laufzeitobjekten (docs/engine/objekte-einheiten.md 3.7): Rechnung wie fn_4a5280 ("[InflictDamage]"),
// Panzerung und Gesundheit wie float_pair_step_4a5660, Meldung bei wenig Leben wie low_health_notify_42c760.
//
// Die Nachrichten des Originals werden zu Rückgaben: 0x21a (Ziel lehnt ab) prüft der Aufrufer vorher, 0x219 (Treffer
// an das Ziel) und 0x1c13..0x1c15 (Effekte) macht er mit DamageHit, 0x283 (Meldung) mit dem Ergebnis von
// low_health_step.
//
// NaN und 0/0: Das Original vergleicht als !(x >= 0.2), !(R > 0), !(P > 0) (x87 FCOMP, ungeordnet zählt als wahr).
// Diese Formen bleiben (ORIGINAL), Tests in tests/game/test_damage.cpp.
#pragma once

#include "core/math.h"
#include "core/random.h"
#include "core/result.h"
#include "game/units/attr_table.h"
#include "game/units/unit_types.h"
#include "game/units/weapon_mods.h"

#include <cstdint>

namespace restta::game::units {

inline constexpr float kFalloffAtRange = -0.5f;    // 0x55c4cc: Abfall bis auf 0.5 bei voller Reichweite
inline constexpr float kLowHealthRatio = 0.2f;     // 0x55c32c
inline constexpr int kPainChancePercent = 10;      // low_health_notify_42c760: rand() % 100 < 10
inline constexpr uint32_t kNotifyLowHealth = 0x8;  // Wert der Nachricht 0x283
inline constexpr uint32_t kNotifyPain = 0x8000;    // Wert der Nachricht 0x283 bei negativem Schaden
inline constexpr uint32_t kDamageSourceFlags = kFlagWeapon | kFlagProjectile;  // 0x88
inline constexpr uint32_t kDamageFxFlags = kFlagFx800 | kFlagFx1000 | kFlagFx2000;

// Quelle eines Treffers: Werte der Laufzeiteinheit, die aus der Attributzeile stammen (Objekt +0x18 Flags, +0x1c Typ,
// +0x20 Position, +0x80 ARM, +0x84 HP, +0x88 RANGE, +0x90 SPD, +0x94 STR; Versatz der Attributwerte vermutet,
// objekte-einheiten.md 3.9).
struct DamageSource {
    TypeId type = kNoType;
    uint32_t flags = 0;
    float health = 0;    // HP: Schaden an der Gesundheit (Waffen negativ)
    float armor = 0;     // ARM: Schaden an der Panzerung
    float range = 0;     // RANGE: Radius des Abfalls
    float speed = 0;     // SPD: Teiler je Treffer
    float strength = 0;  // STR: Rückstoß
    vec3 position{};

    static DamageSource from_attr(const AttrRecord& r, vec3 position);
};

struct DamageTarget {
    TypeId type = kNoType;
    uint32_t flags = 0;
    vec3 position{};
};

// Spielschalter +0x80 (send_122_49ab00): Bit 0x40 macht Terraner (Ziel 0x10000), Bit 0x80 Arachniden (Ziel 0x20000)
// unverwundbar.
struct Invulnerability {
    bool terrans = false;
    bool arachnids = false;
};

// Schadenssatz der Nachricht 0x219 (und der Effektnachrichten).
struct DamageHit {
    float d_health = 0;  // nach Faktor, Abfall, Teiler bzw. Bildzeit
    float d_armor = 0;
    float falloff = 1;           // f
    bool range_clamped = false;  // Abstand über der Reichweite (Logzeile 0x56bc34)
    bool apply = true;           // false bei Unverwundbarkeit: kein apply_hit, Treffer wird trotzdem gemeldet
    vec3 at{};                   // Ort (Vorgabe: Position des Ziels)
    vec3 dir{};                  // Richtung (Vorgabe: Ort - Quelle, normiert wie vec3_normalize_53ca50)
    vec3 normal{0, 0, 1};        // Normale (Vorgabe 0, 0, 1)
    vec3 push{};                 // Rückstoß = f * STR * dir
    bool mark400 = false;        // Flag 0x400 bei Quelle und Ziel
    uint32_t fx_bits = 0;        // gemeinsame Bits 0x800 (Nachricht 0x1c15), 0x1000 (0x1c14), 0x2000 (0x1c13)
    TypeId source_type = kNoType;
    uint32_t source_flags = 0;
};

// Angaben zu einem Treffer für compute_hit. distance ist der Abstand zum Explosionszentrum; at, dir und normal sind
// optional (nullptr: Vorgabe, siehe DamageHit).
struct HitParams {
    float distance = 0;
    const vec3* at = nullptr;
    const vec3* dir = nullptr;
    const vec3* normal = nullptr;
    const WeaponMods& mods;
    // Bildzeit des Dauerschadens (frame_seconds_avg im Original). Das Produkt mit einem float-Schaden ist in double
    // exakt und wird einmal auf float gerundet, also bitgleich zur float-Rechnung, solange der Wert aus einem float
    // stammt.
    double frame_seconds = 0;
    Invulnerability invulnerable{};
};

// Rechnung von fn_4a5280 ohne Seiteneffekte. false (kein Schaden, Rückgabe 0 im Original), wenn die Quelle weder
// Waffe noch Geschoss ist (Logzeile 0x56bc90) oder das Ziel eines ist.
// Ablauf: f = 1 bei !(R > 0), sonst Abstand auf R begrenzt und f = -0.5 / R * Abstand + 1; Faktor m aus mods;
// dHP = m * HP * f, dARM = m * ARM * f; ohne Flag 0x100 bei SPD > 0 beide durch SPD, sonst beide mal frame_seconds
// (Dauerschaden).
bool compute_hit(const DamageSource& src, const DamageTarget& dst, const HitParams& p, DamageHit& out);

// Panzerung und Gesundheit (Steuerung des Ziels: Objekt +0x80, +0x84; Maxima +0x268, +0x25c).
struct Vitals {
    float armor = 0;
    float health = 0;
    float armor_max = 0;
    float health_max = 0;
};

// float_pair_step_4a5660(ziel, {d_health, d_armor}, no_partial): P = armor, G = health.
// !(P > 0): G += dHP. Sonst: dARM == 0 oder NaN: nichts (auch kein Klemmen). t = -P / dARM; P += dARM; !(P > 0):
// G += dHP; sonst ohne no_partial und !(t >= 1): G += t * dHP. Danach G und P mit !(x >= 0) auf 0.
// ORIGINAL: Hält die Panzerung (P > 0 danach), ist t bei negativem dARM immer größer 1; nur bei positivem dARM
// (Panzerung wächst) wird t negativ und G ändert sich um t * dHP. Test in test_damage.cpp.
void apply_hit(Vitals& v, float d_health, float d_armor, bool no_partial = false);

// Typen, bei denen wenig Leben an der Gesundheit statt an der Panzerung gemessen wird (id_in_set_41f9f0).
bool low_health_uses_health(TypeId t);

// Verhältnis unter 0.2 in der Form !(x >= 0.2) (NaN, z.B. 0 / 0, zählt als wenig Leben).
bool low_health(const Vitals& v, bool uses_health);

// Ein Aufruf von low_health_notify_42c760 nach einem Treffer: Ist reported noch false und low_health, wird reported
// gesetzt (Merker +0x2c Bit 0x800) und kNotifyLowHealth geliefert (ohne Zufall). Sonst bei !(d_health >= 0) ein rand():
// % 100 < 10 liefert kNotifyPain. Sonst 0.
struct HitReport {
    Vitals vitals;          // Werte des Ziels nach dem Treffer
    TypeId type = kNoType;  // Typ des Ziels
    float d_health = 0;     // Schaden an der Gesundheit
};
uint32_t low_health_step(bool& reported, const HitReport& hit, MsvcRand& rng);

}  // namespace restta::game::units
