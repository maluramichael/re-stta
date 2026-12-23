// Waffenwerte aus dem Code der Exe (Entscheidung 13.1, architektur.md 15).
//
// Stand: StarshipTroopers.exe Nvidia-Stand (PE-Zeitstempel 0x3bdd24e3), Basis 0x400000. Für v1.0 und v1.1 nicht
// geprüft (Code neu übersetzt, Adressen verschieden; Werte vermutet gleich).
//
// Keine zusammenhängende Tabelle: Die Werte stehen als Direktoperanden der Aufrufe von attack_check_flags_42d650 in den
// Nachrichtenfunktionen der Waffenklassen bzw. als float/double in .rdata. Je Klasse ein Eintrag (kClasses), je
// Einzelwert eine Zeile in kConstants (28 Einträge). Gelesen aus den Disassemblies (Ghidra-Projekt nvidia, read-only):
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
//   Klasse 0x9a (Raketenwerfer, Typen 170 bis 173), Rückruf 0x46c360, seit Welle 9: wie 0x9b, Takt 1 / SPD, feste
//     Treffsicherheit 100 (push bei 0x46c682, Kegel push bei 0x46c688), jedes Ergebnis ungleich 0 kehrt zurück;
//     Mindestabstand je Typ in +0x10 beim Anlegen: 30 (MOV bei 0x46c52b), Typen 172 und 173 50 (MOV bei 0x46c537).
//     Legt die Rakete an (Klasse 0xae) und schickt ihr 0x23b mit dem Ziel.
//   Klasse 0xa2 (Flammenwerfer, Typen 158/159), Rückruf 0x45f7a0, Nachricht 0x23b (und 0x23c ohne Zielunit): wie 0x9c
//     ein Dauerstrahl, aber attack_check_flags_42d650 bekommt fest Zeit seit Schuss 1.0 und Takt 0 (push bei 0x45fbb8
//     und 0x45fbb6, also nie Abklingzeit), Mindestabstand 0x3fc00000 = 1.5 (push bei 0x45fbb0), Kegel 0.5 aus der
//     Klasse +0x60 (MOV EDI bei 0x45f8b0). Nur Ergebnis 0 verbraucht: Munition des Magazins +0x98 += Bildzeit * Waffe
//     +0x98 (AMMO, negativ, je Sekunde), Magazin <= 0 wird entfernt; dann generic_flame_emit_48f550 (Flammenteilchen).
//     Ein Fehlwurf (0x80) bucht nichts (anders als bei 0x462c80). Den Schaden machen die Teilchen: je Nachricht 0x213
//     prüft grid_cell_segment_hit_4900f0 jede Einheit im Strahl (Abstand zum Strahl < Radius 0x3fa66666 = 1.3, Klasse
//     +0x68) und ruft fn_4a5280 (SPD 0: Schaden mal Bildzeit, also HP je Sekunde).
//   Klasse 0xa6 (Bug-Klauen, Typen 144 bis 148), Rückruf 0x45b800: Nachricht 0x23f prüft Reichweite
//     (SIZE der Klaue +0xa4 + RANGE der Klaue +0x88 + SIZE des Ziels +0xa4) und Kegel gegen den double 0x55c690
//     (0.98481, FCOMP bei 0x45b9b1; nicht bei Rhino 0x16 und Ziel 0x41); 0x23b ruft fn_4a5280 ohne weitere Prüfung.
//   Seit Welle 8 (w8-waffen):
//   Klasse 0xd8 (Fanggewehr, Typen 186/187 ST_UNIT_TYPE_WEAPON_SPECIMENCAPTURE_0/1), Rückruf 0x46b9d0, Nachricht 0x23b:
//     wie 0x9b, aber Mindestabstand 0x40400000 = 3 (push bei 0x46bcef), Kegelbit nicht verworfen (jedes Ergebnis
//     ungleich 0 kehrt zurück), feste Treffsicherheit 100 (push bei 0x46bcea, Kegel push bei 0x46bcf4); legt das erste
//     Kind der Munition (Typ 11 -> 89 ST_UNIT_TYPE_PROJECTILE_CAPTURE_0) an und schickt ihm 0x23b mit Ziel und Träger.
//   Klasse 0xac (Plasma-Bug-Waffe, Typ 153), Rückruf 0x45c490: kein Fall für 0x23b (geht an den Grundhandler
//     0x538140), also kein Schaden und kein attack_check_flags_42d650; 0x23c (aus 0x21b des Bugs, Animationsereignis 4
//     auf der Spur "attack", entry_98_message_448e60) legt Typ 0x4c an der Stelle "w" mit deren Richtung an.
//   Seit #3858 die Waffen der Bugs 0xa5, 0xa9, 0xaa und 0xdb: siehe die Einträge in kClasses.
//
// Felder ohne Eintrag in einer Klasse (Melee: kein Mindestabstand) sind 0.
#include "game/weapon_table.h"

#include "game/rhino_charge.h"

#include <array>
#include <initializer_list>

namespace restta::game {

namespace {

constexpr std::array<WeaponClassEntry, 21> kClasses = {{
    // Kennung, Rückruf, Art, Takt, Mindestabstand (Adresse), Kegel (Adresse), double, verworfen, Treffsicherheit
    {0x9a, 0x46c360, FireKind::Launcher, CooldownRule::InverseSpd, 30.0f, 0x46c52e, kAimConeCos, 0x46c689, false, false,
     100.0f, 0x46c683},
    {0x9b, 0x4601e0, FireKind::Launcher, CooldownRule::InverseSpd, 10.0f, 0x4604f2, kAimConeCos, 0x4604f7, false, true,
     100.0f, 0x4604ed},
    {0x9c, 0x462c80, FireKind::Beam, CooldownRule::Spd, 1.25f, 0x46314d, kAimConeCos, 0x463152, false, false, -1.0f, 0},
    {0xa0, 0x468f70, FireKind::Bullet, CooldownRule::InverseSpd, 1.5f, 0x4693a5, kAimConeCos, 0x4693aa, false, false,
     -1.0f, 0},
    // Revolver (#3858, 0x467470, Typ 185): Takt 1 / SPD, Mindestabstand 1.0 (push bei 0x467867), Kegel cos 10 Grad
    // (push bei 0x46786c), ACC des Trägers, Sofortschuss mit Strahl wie 0x9c. Das Ergebnisbit 0x10 "keine Munition"
    // wird verworfen (AND 0xffffffef bei 0x4678a5) und nichts gebucht: die Munition ist unbegrenzt.
    {kRevolverClass, 0x467470, FireKind::Beam, CooldownRule::InverseSpd, 1.0f, 0x467868, kAimConeCos, 0x46786d, false,
     false, -1.0f, 0},
    // Kettenkanone (#3858, 0x45dcf0, Typen 156/157) und Schrotflinte (0x468020, Typen 188/189): dieselbe Form wie die
    // Smart Rifle (Takt 1 / SPD, Mindestabstand 1.5, Kegel cos 10 Grad, ACC des Trägers, nur Ergebnis 0 schießt und
    // bucht AMMO je Schuss). Die Kettenkanone nimmt den Kegel cos 30 Grad (0x3f5ddd6e), wenn der Typ der Waffe
    // 0xc2 ist (CMP [Waffe+0xf8 -> +0x1c],0xc2 bei 0x45e087); sie führt diesen Typ nicht, das Zweigziel bleibt nur
    // Beleg. Hochdrehen und Rohrwechsel gibt es im Schusshandler der Kettenkanone nicht (0x23b); der Zufallsversatz
    // rand()%4 verschiebt nur den Endpunkt der Spur, nicht den Treffer.
    {0x9e, 0x45dcf0, FireKind::Bullet, CooldownRule::InverseSpd, 1.5f, 0x45e0f7, kAimConeCos, 0x45e094, false, false,
     -1.0f, 0},
    // Leichtkanone (#3858, 0x461ef0, Typen 165/166): zwei Rohre mit je eigener Zeit (Feld je Rohr in der Nachricht),
    // aber derselbe Aufruf von attack_check_flags_42d650 wie die Smart Rifle: Takt 1 / SPD (FDIV bei 0x462435),
    // Mindestabstand 1.5 (push bei 0x46243f), Kegel cos 10 Grad (MOV bei 0x4623dc; cos 30 Grad bei Typ 0xc2 wie 0x9e),
    // ACC des Trägers; Ergebnis 0 bucht AMMO je Schuss und entfernt das leere Magazin. Das Wechseln der Rohre und die
    // Verzögerung des Schusses (Rückgabe 0x100) sind nicht nachgebaut.
    {0x9d, 0x461ef0, FireKind::Bullet, CooldownRule::InverseSpd, 1.5f, 0x462440, kAimConeCos, 0x4623e0, false, false,
     -1.0f, 0},
    // Plasmakanone (#3858, 0x4651c0, Typen 176/177): derselbe Aufruf wie bei der Leichtkanone: Takt 1 / SPD,
    // Mindestabstand
    // 1.5 (push bei 0x465830), Kegel cos 10 Grad (MOV bei 0x46580f, cos 30 Grad bei Typ 0xc2), ACC des Trägers, AMMO je
    // Schuss. Rohrwechsel und verzögerter Schuss nicht nachgebaut.
    {0x9f, 0x4651c0, FireKind::Bullet, CooldownRule::InverseSpd, 1.5f, 0x465831, kAimConeCos, 0x465813, false, false,
     -1.0f, 0},
    // Plasmagewehr (#3858, 0x465cd0, Typen 178/179): wie die Plasmakanone, Mindestabstand 1.5 (push bei 0x466337),
    // Kegel
    // cos 10 Grad (push bei 0x46633c, kein Sonderfall für Typ 0xc2), ACC des Trägers, AMMO je Schuss.
    {0xda, 0x465cd0, FireKind::Bullet, CooldownRule::InverseSpd, 1.5f, 0x466338, kAimConeCos, 0x46633d, false, false,
     -1.0f, 0},
    {0xed, 0x468020, FireKind::Bullet, CooldownRule::InverseSpd, 1.5f, 0x46845f, kAimConeCos, 0x468464, false, false,
     -1.0f, 0},
    // Flammenwerfer (#3251, 0x45f7a0): Mindestabstand 1.5 (push bei 0x45fbb0), Kegel cos 0.5 (MOV EDI bei 0x45f8b0, in
    // der Klasse +0x60 und Argument 12), kein Takt, ACC des Trägers.
    {0xa2, 0x45f7a0, FireKind::Flame, CooldownRule::Never, 1.5f, 0x45fbb1, kFlameConeCos, 0x45f8b1, false, false, -1.0f,
     0},
    // Flamme des Tankers (#3858, 0x46c1e0, Typ 193): kein Aufruf von attack_check_flags_42d650, also kein Wurf (100 =
    // trifft immer), kein Kegel, kein Mindestabstand, kein Takt. 0x23f prüft nur die Reichweite
    // (kTankerFlameRangeFactor), 0x23c stößt die Teilchen aus (generic_flame_emit_48f550). Der Tanker (Klasse 0x97,
    // entry_97_message_44dd00) sendet 0x23c über 0x21b in jedem Bild, solange sein Feld +0x18c gesetzt ist (Animation
    // "attack2" nach "headup", update_head). Schaden wie beim Flammenwerfer im Radius um den Strahl
    // (kTankerFlameRadius).
    // ABWEICHUNG: ohne Schwenk; die Engine prüft die Sicht zum Ziel (auch Einheiten im Weg sperren), das Original ruft
    // attack_check_flags_42d650 nicht.
    {kTankerFlameClass, 0x46c1e0, FireKind::Flame, CooldownRule::Never, 0.0f, 0, -2.0f, 0, false, true, 100.0f, 0},
    {0xa6, 0x45b800, FireKind::Melee, CooldownRule::None, 0.0f, 0, 0.98481f, 0x55c690, true, false, -1.0f, 0},
    // Spucke (seit Welle 10): 0x23f prüft RANGE und den Kegel der Klaue (FCOMP double 0x55c690), kein Wurf.
    {0xab, 0x45d1f0, FireKind::Spit, CooldownRule::None, 0.0f, 0, 0.98481f, 0x55c690, true, false, -1.0f, 0},
    // Plasma: eine Kugel je Angriffsanimation (bug_timing). Kein Kegel, kein Wurf. Mindestabstand nicht aus der Waffe,
    // sondern aus der Bug-Klasse (0x448e60 Nachricht 0x31c, 0x55c3ec = 10).
    {0xac, 0x45c490, FireKind::Plasma, CooldownRule::None, kPlasmaMinRange, 0x55c3ec, -2.0f, 0, false, true, -1.0f, 0},
    // Seit #3858 die übrigen Waffen der Bugs. Keine ruft attack_check_flags_42d650: kein Wurf (100 = trifft immer).
    // Larve (Typ 163): 0x23f prüft RANGE und den Kegel (FCOMP double 0x55c690), 0x23b spuckt (kPhlegmFlightSeconds).
    {0xa5, 0x461110, FireKind::Phlegm, CooldownRule::None, 0.0f, 0, 0.98481f, 0x55c690, true, false, -1.0f, 0},
    // Cherrybomber (Typ 152): Gaswolke, siehe kBugGasClass.
    {kBugGasClass, 0x45c2c0, FireKind::Flame, CooldownRule::Never, 0.0f, 0, -2.0f, 0, false, true, 100.0f, 0},
    // Consort (Typ 154): 0x23f prüft RANGE und den Kegel (FCOMP double 0x55c690), der Blitz steht während der
    // Angriffsanimation. ABWEICHUNG: hier ohne Animationstakt, solange das Ziel in Reichweite ist.
    {0xaa, 0x45cdd0, FireKind::Spark, CooldownRule::Never, 0.0f, 0, 0.98481f, 0x55c690, true, false, 100.0f, 0},
    // Brain Bug (Typ 182): 0x23f prüft nur den Abstand, 0x23b ruft fn_4a5280 einmal (Richtung mit z = 0.3). Den Takt
    // gibt im Original der Energievorrat des Brain Bugs (+0x200), nicht gelesen. ABWEICHUNG: 1 / SPD.
    {0xdb, 0x466ef0, FireKind::Psychic, CooldownRule::InverseSpd, 0.0f, 0, -2.0f, 0, false, true, 100.0f, 0},
    {0xd8, 0x46b9d0, FireKind::Capture, CooldownRule::InverseSpd, 3.0f, 0x46bcf0, kAimConeCos, 0x46bcf5, false, false,
     100.0f, 0x46bceb},
    // Sniper rifle (type 192): no case for 0x23b and 0x23f, the shot is message 0x427 from the scope, every 1 / SPD
    // while the clip has rounds (trace_hit_effect_46a3d0, game/sniper.h).
    {0xec, 0x469b30, FireKind::Scope, CooldownRule::InverseSpd, 0.0f, 0, -2.0f, 0, false, true, 100.0f, 0},
}};

// Weapon classes that nobody read yet: instant shot every 1 / SPD without a minimum distance, with the cone of the
// rifles (assumption).
constexpr WeaponClassEntry kFallbackClass = {
    -1, 0, FireKind::Bullet, CooldownRule::InverseSpd, 0.0f, 0, kAimConeCos, 0, false, false, -1.0f, 0};

constexpr std::array<WeaponConstant, 42> kConstants = {{
    {"kHitChanceBase", 0x42d752, ConstantKind::U8, kHitChanceBase},                     // ADD EAX,0x28 bei 0x42d750
    {"kAimConeCos", 0x463152, ConstantKind::F32, kAimConeCos},                          // push 0x3f7c1c82
    {"kTankerFlameRangeFactor", 0x55c308, ConstantKind::F32, kTankerFlameRangeFactor},  // FMUL bei 0x46c31c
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
    // Seit Welle 8 (w8-waffen):
    {"kGrenadeHalfGravity", 0x55c5dc, ConstantKind::F32, kGrenadeHalfGravity},             // 0x453ec0 Nachricht 0x214
    {"grenade_lift", 0x55c5f4, ConstantKind::F32, -kGrenadeHalfGravity},                   // 0x453ec0 Nachricht 0x23b
    {"kGrenadeDetonateSq", 0x55c3b0, ConstantKind::F32, kGrenadeDetonateSq},               // 0x453ec0 Nachricht 0x213
    {"kBlastHeightOffset", 0x55c358, ConstantKind::F32, kBlastHeightOffset},               // 0x453ec0 Nachricht 0x213
    {"kNetArriveSq", 0x55c404, ConstantKind::F32, kNetArriveSq},                           // FCOMP bei 0x452cca
    {"kNetDecayFactor", 0x55c31c, ConstantKind::F32, kNetDecayFactor},                     // FMUL bei 0x452814
    {"kBugGasRangeFactor", 0x55c3f4, ConstantKind::F32, kBugGasRangeFactor},               // FMUL bei 0x45c44f
    {"kSparkSegment", 0x55c340, ConstantKind::F32, kSparkSegment},                         // line_subdivide_45c7b0
    {"phlegm_rate", 0x55c6b0, ConstantKind::F32, 56.0},                                    // 0x460cb0
    {"kPlasmaMinRange", 0x55c3ec, ConstantKind::F32, kPlasmaMinRange},                     // 0x448e60 Nachricht 0x31c
    {"kPlasmaMaxRange", 0x55c4e4, ConstantKind::F32, kPlasmaMaxRange},                     // 0x448e60 Nachricht 0x31c
    {"kPlasmaCeiling", 0x55c484, ConstantKind::F32, kPlasmaCeiling},                       // FCOMP bei 0x456999
    {"plasma_lifetime_ms", 0x4567cf, ConstantKind::U32, kPlasmaLifetimeSeconds * 1000.0},  // push 0x186a0
    {"kPlasmaProjectileType", 0x45c52e, ConstantKind::U32, kPlasmaProjectileType},         // MOV [ESP+0x14],0x4c
    {"kPopTargetProjectileType", 0x4740a7, ConstantKind::U32, kPopTargetProjectileType},   // MOV EAX,0x53
    {"kCapturePickupCommandIndex", 0x589de4, ConstantKind::U32, kCapturePickupCommandIndex},  // nach 0x589e54
    // Seit Welle 9 (w9-gefecht):
    {"kTargetRetainSeconds", 0x423563, ConstantKind::F32, kTargetRetainSeconds},  // MOV bei 0x42355d
    {"kHeavyRocketMinRange", 0x46c53a, ConstantKind::F32, kHeavyRocketMinRange},  // MOV bei 0x46c537
    // Seit Welle 10 (w10-gefecht-original):
    {"kHeavyHitDamage", 0x55c3a4, ConstantKind::F32, kHeavyHitDamage},                // 0x413930 Nachricht 0x219
    {"kBugWoundPauseSeconds", 0x55c354, ConstantKind::F32, kBugWoundPauseSeconds},    // 0x43db70
    {"kBugWoundThreshold", 0x55c3ec, ConstantKind::F32, kBugWoundThreshold},          // 0x4a58f0
    {"swing_frames_to_seconds", 0x55c3d4, ConstantKind::F32, 1.0f / 30.0f},           // 0x4503df
    {"kSpitGravity", 0x55c404, ConstantKind::F32, kSpitGravity},                      // 0x451d10 Nachricht 0x214
    {"kSpitSpeed", 0x45d2b3, ConstantKind::F32, kSpitSpeed},                          // push 0x41500000
    {"kHopperPassDistance", 0x55c4e4, ConstantKind::F32, kHopperPassDistance},        // 0x4305a0
    {"kSpitLifetimeMs", 0x451e6b, ConstantKind::U32, kSpitLifetimeSeconds * 1000.0},  // push 10000
    // Rhino charge (game/rhino_charge.h).
    {"kChargeSpeedFactor", 0x55c3b0, ConstantKind::F32, kChargeSpeedFactor},        // FMUL bei 0x4361e0 Zustand 2
    {"kChargeMemorySeconds", 0x55c340, ConstantKind::F32, kChargeMemorySeconds},    // timers_age_45b500
}};

constexpr double ticks(double t) {
    return t / 4800.0;
}

// Waffentyp, Dauer (0 = 1 / SPD), Trefferanteil, Pause, Treffer, wounded, knockedback. Bilder: Ereignisse mit 0x21b
// (event_insert_scaled_542160 in Nachricht 1 der Klasse); Längen aus den .pdo.
constexpr std::array<BugTiming, 10> kBugTimings = {{
    // Chamäleon (Klasse 0x8d): Spur "attackloop", Bilder 0 und 5 von 15, Tempo nach SPD. Vermutet: Schleife.
    {144, 0.0f, 0.0f, 0.0f, 2, 0.0f, ticks(3840)},
    // Hopper (0x91): Anflug statt Animation, Dauer siehe weapons.cpp; "airwounded".
    {145, 0.0f, 0.0f, 0.0f, 1, ticks(5280), 0.0f},
    // Rhino (0x94): "attack1" in Schleife, Bild 25 von 39.
    {146, ticks(6240), 25.0f / 39.0f, 0.0f, 1, ticks(4640), ticks(5760)},
    // Königskrieger (0x95) und Krieger (0x92): "attack1" Bild 7 von 23 oder "attack2" Bild 9 von 26 per Zufall (hier
    // das Mittel), danach "attackpause" (anim_event_44fad0 Fälle 3 und 0xb); "knockedback" mit Tempo 0,6 (0x3f19999a).
    {147, 0.0f, (7.0f / 23.0f + 9.0f / 26.0f) / 2.0f, ticks(3840), 1, ticks(2080), ticks(2720) / 0.6f},
    {kWarriorClawType, 0.0f, (7.0f / 23.0f + 9.0f / 26.0f) / 2.0f, ticks(3840), 1, ticks(2080), ticks(2720) / 0.6f},
    // Funke (Consort, 0x90): "attack1" Bild 19 und 33 (24 Bilder lang; das zweite Ereignis liegt dahinter).
    {154, ticks(3840), 19.0f / 24.0f, 0.0f, 1, ticks(1760), ticks(4800)},
    // Plasma (0x98): "attack" Bild 181 von 308.
    {153, ticks(49280), 181.0f / 308.0f, 0.0f, 1, 0.0f, 0.0f},
    // Spucker (0x96): "attack1" mit Tempo 1,3, Bild 14 von 26; danach Seitensprünge "jump" 2560 mit Tempo 1,3
    // (hop_seconds, state_event_cb_44cbc0 Fälle 2 und 9).
    {155, ticks(4160) / 1.3f, 14.0f / 26.0f, 0.0f, 1, ticks(4000), ticks(3360), ticks(2560) / 1.3f},
    // Larve (0x99): "attack" Bild 16 von 30.
    {163, ticks(4800), 16.0f / 30.0f, 0.0f, 1, ticks(5600), ticks(4960)},
    // Tanker (0x97): Dauerflamme ohne Takt (Klasse 0xa4, kClasses), hier nur die Reaktion.
    {193, -1.0f, 0.0f, 0.0f, 1, ticks(10080), 0.0f},
}};

constexpr bool type_in(int32_t t, std::initializer_list<int32_t> set) {
    for (const int32_t x : set)
        if (x == t) return true;
    return false;
}

}  // namespace

bool capturable_bug_type(int32_t t) {
    // cmd_allowed_for_type_429d40, Fall 0xba/0xbb.
    return type_in(t, {0xd, 0xf, 0x10, 0x11, 0x12, 0x13, 0x14, 0x17, 0x18, 0x1a, 0x1b, 0x1c});
}

bool weapon_may_target(int32_t weapon_type, int32_t target_type, bool target_captured) {
    // cmd_allowed_for_type_429d40: zuerst 0x24c an das Ziel (gefangen: nie).
    if (target_captured) return false;
    switch (weapon_type) {
        case 0xba:
        case 0xbb:
            return capturable_bug_type(target_type);
        case 0xc8: {
            // Kulisse (is_33_36_or_39_3b_4a5730) und die genannten Typen nicht.
            const bool scenery =
                (target_type >= 0x33 && target_type <= 0x36) || (target_type >= 0x39 && target_type <= 0x3b);
            if (scenery) return false;
            return !type_in(target_type, {0x1e, 0x21, 0x22, 0x24, 0x2d, 0x2e, 0x3c, 0x41});
        }
        default:
            if (target_type != 0x1e) return true;
            return weapon_type == 0x9e || weapon_type == 0x9f;
    }
}

std::span<const WeaponClassEntry> weapon_class_table() {
    return kClasses;
}

const WeaponClassEntry& weapon_class(int32_t class_id) {
    for (const WeaponClassEntry& e : kClasses)
        if (e.class_id == class_id) return e;
    return kFallbackClass;
}

std::span<const WeaponConstant> weapon_constants() {
    return kConstants;
}

std::span<const BugTiming> bug_timing_table() {
    return kBugTimings;
}

const BugTiming* bug_timing(int32_t weapon_type) {
    for (const BugTiming& t : kBugTimings)
        if (t.weapon_type == weapon_type) return &t;
    return nullptr;
}

double swing_seconds(const BugTiming& t, float spd) {
    if (t.swing_seconds > 0.0) return t.swing_seconds;
    return spd > 0.0f ? 1.0 / static_cast<double>(spd) : 1.0;
}

}  // namespace restta::game
