// Waffenwerte aus dem Code der Exe (Entscheidung 13.1, architektur.md 15).
//
// Stand: StarshipTroopers.exe Nvidia-Stand (PE-Zeitstempel 0x3bdd24e3), Basis 0x400000. Für v1.0 und v1.1 nicht
// geprüft (Code neu übersetzt, Adressen verschieden; Werte vermutet gleich).
//
// Keine zusammenhängende Tabelle: Die Werte stehen als Direktoperanden der Aufrufe von attack_check_flags_42d650 in den
// Nachrichtenfunktionen der Waffenklassen bzw. als float/double in .rdata. Je Klasse ein Eintrag (4 Einträge), je
// Einzelwert eine Zeile in kConstants (13 Einträge). Gelesen aus den Disassemblies (Ghidra-Projekt nvidia, read-only):
//
//   Klasse 0x9c (Leichtgewehr, Typen 167/168), Rückruf 0x462c80, Nachricht 0x23b:
//     attack_check_flags_42d650(Abstand, Richtung, Waffe, ..., Zeit seit Schuss +0x08, Waffe +0x90 (SPD),
//     0x3f7c1c82 (push bei 0x463151), 0x3fa00000 = 1.25 (push bei 0x46314c), Träger +0x78 (ACC), Träger)
//     Ergebnis 0: Zeit = 0, Munition += Bildzeit * Waffe +0x98 (AMMO), Strahl, fn_4a5280(Waffe, Ziel, 0, ...);
//     Ergebnis 0x80 (verfehlt): nur Munition, Zeit bleibt.
//   Klasse 0xa0 (Smart Rifle, Typen 190/191), Rückruf 0x468f70: wie oben, aber Takt 1.0 / SPD, Mindestabstand
//     0x3fc00000 = 1.5 (push bei 0x4693a4), Kegel push bei 0x4693a9; Munition je Schuss += AMMO (ohne Bildzeit).
//   Klasse 0x9b (Granatwerfer, Typen 160/161), Rückruf 0x4601e0: Takt 1.0 / SPD, Mindestabstand 0x41200000 = 10
//     (push bei 0x4604f1), feste Treffsicherheit 0x42c80000 = 100 (push bei 0x4604ec), Kegelbit verworfen
//     (AND 0xffffffdf); legt das erste Kind der Munition (Attributsatz +0x84) über Nachricht 0x113 an und schickt
//     ihm 0x23b mit dem Zielpunkt.
//   Klasse 0xa6 (Bug-Klauen, Typen 144 bis 148), Rückruf 0x45b800: Nachricht 0x23f prüft Reichweite
//     (SIZE der Klaue +0xa4 + RANGE der Klaue +0x88 + SIZE des Ziels +0xa4) und Kegel gegen den double 0x55c690
//     (0.98481, FCOMP bei 0x45b9b1; nicht bei Rhino 0x16 und Ziel 0x41); 0x23b ruft fn_4a5280 ohne weitere Prüfung.
//
// Felder ohne Eintrag in einer Klasse (Melee: kein Mindestabstand) sind 0.
#include "game/weapon_table.h"

#include <array>

namespace restta::game {

namespace {

constexpr std::array<WeaponClassEntry, 4> kClasses = {{
    // Kennung, Rückruf, Art, Takt, Mindestabstand (Adresse), Kegel (Adresse), double, verworfen, Treffsicherheit
    {0x9b, 0x4601e0, FireKind::Launcher, CooldownRule::InverseSpd, 10.0f, 0x4604f2, kAimConeCos, 0x4604f7, false, true,
     100.0f, 0x4604ed},
    {0x9c, 0x462c80, FireKind::Beam, CooldownRule::Spd, 1.25f, 0x46314d, kAimConeCos, 0x463152, false, false, -1.0f,
     0},
    {0xa0, 0x468f70, FireKind::Bullet, CooldownRule::InverseSpd, 1.5f, 0x4693a5, kAimConeCos, 0x4693aa, false, false,
     -1.0f, 0},
    {0xa6, 0x45b800, FireKind::Melee, CooldownRule::None, 0.0f, 0, 0.98481f, 0x55c690, true, false, -1.0f, 0},
}};

// ABWEICHUNG: Die übrigen Waffenklassen (Kettenkanone, Raketen, Flammenwerfer, Bug-Spucke ...) sind nicht gelesen.
// Sie feuern als Sofortschuss mit Takt 1 / SPD, ohne Mindestabstand, mit dem Kegel der Gewehre (vermutet).
constexpr WeaponClassEntry kFallbackClass = {-1,           0,           FireKind::Bullet, CooldownRule::InverseSpd,
                                             0.0f,         0,           kAimConeCos,      0,
                                             false,        false,       -1.0f,            0};

constexpr std::array<WeaponConstant, 13> kConstants = {{
    {"kHitChanceBase", 0x42d752, ConstantKind::U8, kHitChanceBase},  // ADD EAX,0x28 bei 0x42d750
    {"kAimConeCos", 0x463152, ConstantKind::F32, kAimConeCos},       // push 0x3f7c1c82
    {"kStealthEngageSq", 0x55c46c, ConstantKind::F32, kStealthEngageSq},
    {"kAggressiveEngageSq", 0x55c468, ConstantKind::F32, kAggressiveEngageSq},
    {"kStealthSightFactor", 0x414a6d, ConstantKind::F32, kStealthSightFactor},  // MOV [ESI+0x68],0x3f000000
    {"kInRangeMargin", 0x55c358, ConstantKind::F32, kInRangeMargin},
    {"kBeamJitter", 0x55c5c0, ConstantKind::F32, kBeamJitter},
    {"kPopTargetAimHeight", 0x55c514, ConstantKind::F32, kPopTargetAimHeight},
    {"kPopTargetRadiusSq", 0x55c438, ConstantKind::F32, kPopTargetRadiusSq},
    {"kPopTargetGreenRadiusSq", 0x55c740, ConstantKind::F32, kPopTargetGreenRadiusSq},
    {"kPopTargetHoldSeconds", 0x55c3bc, ConstantKind::F32, kPopTargetHoldSeconds},
    {"interval_numerator", 0x55c30c, ConstantKind::F32, 1.0},  // g_volume_max: Zähler von 1 / SPD
    {"dead_threshold", 0x55c324, ConstantKind::F32, 0.0},      // g_volume_min: tot bei Gesundheit <= 0 (0x21c)
}};

}  // namespace

std::span<const WeaponClassEntry> weapon_class_table() { return kClasses; }

const WeaponClassEntry& weapon_class(int32_t class_id) {
    for (const WeaponClassEntry& e : kClasses)
        if (e.class_id == class_id) return e;
    return kFallbackClass;
}

std::span<const WeaponConstant> weapon_constants() { return kConstants; }

}  // namespace restta::game
