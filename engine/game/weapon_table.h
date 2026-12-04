// Waffenwerte, die nur im Code der Exe stehen (Entscheidung 13.1, architektur.md 15; objekte-einheiten.md 3.10).
//
// Das Feuern liegt im Original im Klassencode je Waffenart (Nachrichtenfunktion des Klasseneintrags, Kennung =
// Typkatalog +0x04). Jede Klasse ruft beim Feuern (Nachricht 0x23b) attack_check_flags_42d650 mit eigenen
// Direktwerten: Mindestabstand, Kegel der Ausrichtung, feste Treffsicherheit. Diese Werte stehen als push-Operanden im
// Code, die übrigen Grenzen als float in .rdata. Daten in game/weapon_table.cpp, Datentest jeder Zeile gegen die Exe
// (tests/game/test_weapons.cpp über test::ExeImage).
#pragma once

#include <bit>
#include <cstdint>
#include <span>
#include <string_view>

namespace restta::game {

// Wie eine Waffenklasse feuert (belegt aus den Nachrichtenfunktionen, Einzelheiten im Kopf von weapon_table.cpp).
enum class FireKind : uint8_t {
    Beam,      // Dauerstrahl: Schaden je Tick mal Bildzeit (SPD 0), Leichtgewehr 0x462c80
    Bullet,    // Sofortschuss: Schaden je Schuss durch SPD, Takt 1 / SPD, Smart Rifle 0x468f70
    Launcher,  // legt ein Geschoss an (Kind der Munition, Nachricht 0x113), Granatwerfer 0x4601e0
    Melee,     // Nahkampf ohne Geschoss und ohne Treffsicherheitswurf, Bug-Klauen 0x45b800
};

// Abklingzeit der Klasse: Wert, mit dem attack_check_flags_42d650 die Zeit seit dem letzten Schuss vergleicht.
enum class CooldownRule : uint8_t {
    Spd,         // Takt = SPD der Waffe (0x462c80 übergibt Waffe +0x90 unverändert; SPD 0: jeder Tick)
    InverseSpd,  // Takt = 1 / SPD (0x468f70, 0x4601e0: g_volume_max 1.0 / Waffe +0x90)
    None,        // keine Abklingzeit im Waffencode (Klaue: Takt kommt im Original vom Angreifer)
};

struct WeaponClassEntry {
    int32_t class_id = 0;          // Klassenkennung (Typkatalog +0x04, Tabelle 0x869f3c)
    uint32_t handler = 0;          // Nachrichtenfunktion der Klasse (nur Beleg)
    FireKind kind = FireKind::Bullet;
    CooldownRule cooldown = CooldownRule::InverseSpd;
    float min_range = 0.0f;        // m: darunter Ergebnisbit 2 (Argument 13 von attack_check_flags_42d650)
    uint32_t min_range_at = 0;     // Adresse des float-Operanden im Code (Datentest), 0 = keiner
    float cone_cos = 0.0f;         // cos des Kegels: darunter Ergebnisbit 0x20 (Argument 12)
    uint32_t cone_at = 0;          // Adresse des Operanden (float) bzw. der Konstante (double, cone_double)
    bool cone_double = false;      // cone_at ist ein double in .rdata (FCOMP double ptr)
    bool cone_ignored = false;     // Ergebnisbit 0x20 wird verworfen (0x4601e0: AND 0xffffffdf)
    float fixed_accuracy = -1.0f;  // < 0: ACC des Trägers (Träger +0x78), sonst fester Wert (Argument 14)
    uint32_t fixed_accuracy_at = 0;
};

// Klassen, deren Feuerregeln gelesen sind. Andere Waffenklassen feuern als Bullet mit den Vorgaben von
// kFallbackClass (ABWEICHUNG, siehe weapon_table.cpp).
std::span<const WeaponClassEntry> weapon_class_table();
// Eintrag der Klasse; ohne Eintrag kFallbackClass mit class_id = -1.
const WeaponClassEntry& weapon_class(int32_t class_id);

// Klasse der Klappziele (POPTARGET, Rückruf 0x473b10, eingetragen von table_entry_f7_poptarget_473aa0); Typen 42 bis 44.
inline constexpr int32_t kPopTargetClass = 0xf7;

// ---------------------------------------------------------------- Einzelwerte mit Adresse
// Treffer: rand() % 100 + 1 <= trunc(Treffsicherheit) + 40 (attack_check_flags_42d650: ADD EAX,0x28 bei 0x42d750,
// Operand 0x42d752; sonst Ergebnisbit 0x80 "verfehlt").
inline constexpr int kHitChanceBase = 40;
// Kegel der Ausrichtung aller drei Gewehrklassen: 0x3f7c1c82 = 0.98481 (cos 10 Grad).
inline constexpr float kAimConeCos = std::bit_cast<float>(0x3f7c1c82u);
// Verhaltensmodi (dispatch_by_mode64_429e90 bzw. near_check_42a1b0): Tarnung feuert unterwegs nur bis zu diesem
// Abstand im Quadrat (0x55c46c = 56.25, also 7.5 m), Angriffslust bis 0x55c468 = 144 (12 m).
inline constexpr float kStealthEngageSq = 56.25f;
inline constexpr float kAggressiveEngageSq = 144.0f;
// Tarnung halbiert den Sichtfaktor +0x68 der Einheit (0x21e: +0x68 = 0x3f000000); Gegner erfassen sie nur bis zur
// halben Reichweite (target_find_nearest_423260 multipliziert mit der Antwort auf 0x250).
inline constexpr float kStealthSightFactor = 0.5f;
// In Reichweite heißt Abstand < (RANGE der Waffe - 2)², range_flag_update_4235f0 mit 0x55c358 = 2.0.
inline constexpr float kInRangeMargin = 2.0f;
// Leichtgewehr: Zittern des Strahlendes um 0x55c5c0 = 0.15 m (nur Darstellung).
inline constexpr float kBeamJitter = 0.15f;
// Klappziele (0x473b10): Höhe des Zielpunkts über der Lage 0x55c514 = 2.5 (Nachricht 0x24d); Aufklappen, wenn ein
// Terraner näher als sqrt(0x55c438 = 900) = 30 m ist, beim grünen Ziel (Typ 43) sqrt(0x55c740 = 3600) = 60 m
// (dist_check_cb_474690); nach 0x55c3bc = 30 s ohne Nähe klappt es wieder ab.
inline constexpr float kPopTargetAimHeight = 2.5f;
inline constexpr float kPopTargetRadiusSq = 900.0f;
inline constexpr float kPopTargetGreenRadiusSq = 3600.0f;
inline constexpr float kPopTargetHoldSeconds = 30.0f;

// Wert und Fundstelle eines Einzelwerts (für den Datentest).
enum class ConstantKind : uint8_t { F32, F64, U8 };
struct WeaponConstant {
    std::string_view name;
    uint32_t address = 0;
    ConstantKind kind = ConstantKind::F32;
    double value = 0.0;
};
std::span<const WeaponConstant> weapon_constants();

}  // namespace restta::game
