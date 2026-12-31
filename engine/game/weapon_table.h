// Waffenwerte, die nur im Code der Exe stehen (Entscheidung 13.1, architektur.md 15; objekte-einheiten.md 3.10).
//
// Das Feuern liegt im Original im Klassencode je Waffenart (Nachrichtenfunktion des Klasseneintrags, Kennung =
// Typkatalog +0x04). Jede Klasse ruft beim Feuern (Nachricht 0x23b) attack_check_flags_42d650 mit eigenen
// Direktwerten: Mindestabstand, Kegel der Ausrichtung, feste Treffsicherheit. Diese Werte stehen als push-Operanden im
// Code, die übrigen Grenzen als float in .rdata. Daten in game/weapon_table.cpp, Datentest jeder Zeile gegen die Exe
// (tests/game/test_weapons.cpp über test::ExeImage).
#pragma once

#include "game/weapon_bugs.h"

#include <bit>
#include <cstdint>
#include <span>
#include <string_view>

namespace restta::game {

// Wie eine Waffenklasse feuert (belegt aus den Nachrichtenfunktionen, Einzelheiten im Kopf von weapon_table.cpp).
enum class FireKind : uint8_t {
    Beam,      // Dauerstrahl: Schaden je Tick mal Bildzeit (SPD 0), Leichtgewehr 0x462c80
    Bullet,    // Sofortschuss: Schaden je Schuss durch SPD, Takt 1 / SPD, Smart Rifle 0x468f70
    Launcher,  // legt ein Geschoss an (Kind der Munition, Nachricht 0x113), Granatwerfer 0x4601e0; das Geschoss fliegt
               // im Bogen zum Zielpunkt (Klasse 0xb0, entry_b0_message_453ec0)
    Melee,     // Nahkampf ohne Geschoss und ohne Treffsicherheitswurf, Bug-Klauen 0x45b800
    // Seit Welle 8 (w8-waffen):
    Capture,  // Fanggewehr (Klasse 0xd8, entry_d8_message_46b9d0): legt das Netz an (Kind der Munition, Klasse 0xd9,
              // entry_d9_message_4526a0), das dem Ziel folgt und es fängt; kein Schaden
    Plasma,   // Waffe des Plasma-Bugs (Klasse 0xac, entry_ac_on_message_45c490): 0x23b ohne Wirkung, die
              // Angriffsanimation schickt 0x23c und legt eine Plasmakugel (Typ 0x4c, Klasse 0xad) ohne Schaden an
    Spit,     // Spucke (Klasse 0xab, entry_ab_message_45d1f0, seit Welle 10): 0x23b legt ein Geschoss (Typ 0x4e,
              // Klasse 0xb2) an, das im Bogen mit Vorhalt fliegt und am Aufschlag im Umkreis Schaden macht
    Flame,    // Flammenwerfer (Klasse 0xa2, entry_a2_message_45f7a0, #3251): Dauerstrahl wie Beam, aber ohne Takt
              // (Argumente 10 und 11 von attack_check_flags_42d650 fest 1.0 und 0), und ein Fehlwurf (Ergebnis 0x80)
              // verbraucht nichts (nur Ergebnis 0 führt in den Zweig mit Munition und Flammenteilchen)
    // Seit #3858 (Waffen der Bugs ohne Treffsicherheitswurf):
    Spark,    // Blitz des Consorts (Klasse 0xaa, entry_aa_message_45cdd0): Dauerschaden, der auf Einheiten beider
              // Parteien überspringt
    Phlegm,   // Schleim der Larve (Klasse 0xa5, larval_phlegm_message_461110): in der Angriffsanimation gespuckt,
              // trifft das Ziel erst nach dem Flug
    Psychic,  // Psychokinese des Brain Bugs (Klasse 0xdb, entry_db_on_message_466ef0): Schaden direkt am Ziel
    Scope,    // sniper rifle (class 0xec, sniper_message_469b30): never fires by itself, only from the scope
              // (game/sniper.h)
};

// Abklingzeit der Klasse: Wert, mit dem attack_check_flags_42d650 die Zeit seit dem letzten Schuss vergleicht.
enum class CooldownRule : uint8_t {
    Spd,         // Takt = SPD der Waffe (0x462c80 übergibt Waffe +0x90 unverändert; SPD 0: jeder Tick)
    InverseSpd,  // Takt = 1 / SPD (0x468f70, 0x4601e0: g_volume_max 1.0 / Waffe +0x90)
    None,        // keine Abklingzeit im Waffencode (Klaue: Takt kommt im Original vom Angreifer)
    Never,  // Waffencode übergibt feste Werte, die nie eine Abklingzeit ergeben (Flamme 0x45f7a0: 1.0 < 0 ist falsch)
};

struct WeaponClassEntry {
    int32_t class_id = 0;  // Klassenkennung (Typkatalog +0x04, Tabelle 0x869f3c)
    uint32_t handler = 0;  // Nachrichtenfunktion der Klasse (nur Beleg)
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

// Klasse der Klappziele (POPTARGET, Rückruf 0x473b10, eingetragen von table_entry_f7_poptarget_473aa0); Typen 42
// bis 44.
inline constexpr int32_t kPopTargetClass = 0xf7;
// Revolver (Typ 185): bucht keine Munition.
inline constexpr int32_t kRevolverClass = 0xa1;
// Sniper rifle (class 0xec), only used from the scope.
inline constexpr int32_t kSniperRifleType = 0xc0;

// Einzelwerte mit Adresse
// Treffer: rand() % 100 + 1 <= trunc(Treffsicherheit) + 40 (attack_check_flags_42d650: ADD EAX,0x28 bei 0x42d750,
// Operand 0x42d752; sonst Ergebnisbit 0x80 "verfehlt").
inline constexpr int kHitChanceBase = 40;
// Kegel der Ausrichtung aller drei Gewehrklassen: 0x3f7c1c82 = 0.98481 (cos 10 Grad).
inline constexpr float kAimConeCos = std::bit_cast<float>(0x3f7c1c82u);
// Kegel des Flammenwerfers (Klasse 0xa2): cos 60 Grad = 0x3f000000 (MOV EDI bei 0x45f8b0, Klasse +0x60).
inline constexpr float kFlameConeCos = 0.5f;
// Flamme des Tankers (Klasse 0xa4, flame_unit_on_message_46c1e0, Typ 193): Nachricht 0x23f meldet "in Reichweite" nur
// bis RANGE der Waffe mal 0x55c308 = 0.5 (FMUL bei 0x46c31c), gemessen zwischen den Lagen von Träger und Ziel.
inline constexpr int32_t kTankerFlameClass = 0xa4;
inline constexpr float kTankerFlameRangeFactor = 0.5f;
// Radius der Flammenteilchen um den Strahl (Klasse +0x68: 0x3fa66666 Flammenwerfer, 0x40400000 Tanker).
inline constexpr float kFlameRadius = 1.3f;
inline constexpr float kTankerFlameRadius = 3.0f;
// Kopf des Tankers (Klasse 0x97): "headup" (5760 Ticks, Tempo 4.0 bei 0x44e199) und "headDown" (6560, Tempo 1.5 bei
// 0x44de69) aus export/pows/tanker.pdo, Ticks zu 1/4800 s.
inline constexpr float kTankerHeadUpSeconds = 5760.0f / 4800.0f / 4.0f;
inline constexpr float kTankerHeadDownSeconds = 6560.0f / 4800.0f / 1.5f;
// Verhaltensmodi (dispatch_by_mode64_429e90 bzw. near_check_42a1b0): Tarnung feuert unterwegs nur bis zu diesem
// Abstand im Quadrat (0x55c46c = 56.25, also 7.5 m), Angriffslust bis 0x55c468 = 144 (12 m).
inline constexpr float kStealthEngageSq = 56.25f;
inline constexpr float kAggressiveEngageSq = 144.0f;
// Tarnung halbiert den Sichtfaktor +0x68 der Einheit (0x21e: +0x68 = 0x3f000000); Gegner erfassen sie nur bis zur
// halben Reichweite (target_find_nearest_423260 multipliziert mit der Antwort auf 0x250).
inline constexpr float kStealthSightFactor = 0.5f;
inline constexpr float kShadowSightFactor = 0.01f;  // psychic shadow, 0x3c23d70a in list3_add_42a200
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

// Seit Welle 8 (w8-waffen)
// Granate im Bogen (Klasse 0xb0, entry_b0_message_453ec0): Flugzeit T = Abstand zum Zielpunkt / SPD des Geschosses,
// waagerecht gleichförmig, Höhe z(t) = z0 + vz t - 4.9 t² mit vz = dz / T + 4.9 T (0x55c5dc = 4.9, 0x55c5f4 = -4.9,
// Nachricht 0x23b und 0x214). Explosion (Nachricht 0x213), sobald der Abstand² zum Zielpunkt <= 0x55c3b0 = 4 ist, die
// Flugzeit um ist oder ein Strahl die Welt trifft (ray_vs_bounds_54a280, ray_sphere_tree_trace_549420); Einheiten
// trifft die Granate im Flug nicht. Schaden an allen Einheiten der Umgebung über fn_4a5280 mit dem Abstand zu ihrer
// Lage plus 0x55c358 = 2 m in z.
inline constexpr float kGrenadeHalfGravity = 4.9f;
inline constexpr float kGrenadeDetonateSq = 4.0f;
inline constexpr float kBlastHeightOffset = 2.0f;
// Fangnetz (Klasse 0xd9, entry_d9_message_4526a0, Nachricht 0x213): fliegt mit 2 · SPD des Geschosses (FADD ST0,ST0 bei
// 0x452eb8) auf die Lage des Ziels zu, bis der Abstand² unter 0x55c404 = 9 liegt; dann fängt es den Bug (0x230 an den
// Bug, der meldet 0x91d). Danach verliert das Netz je Sekunde HP des Geschosstyps mal 0x55c31c = 0.01 an Gesundheit
// und verschwindet bei <= 0 (vermutet ohne fremden Schaden: nach 100 s).
inline constexpr float kNetArriveSq = 9.0f;
inline constexpr float kNetSpeedFactor = 2.0f;
inline constexpr float kNetDecayFactor = 0.01f;
// Plasma-Bug (Klasse 0x98 entry_98_message_448e60, Waffe Klasse 0xac, Kugel Klasse 0xad entry_ad_message_456710):
// Nachricht 0x31c antwortet 0 bei Abstand <= 0x55c3ec = 10, 2 bei > 0x55c4e4 = 15, sonst 1 (Angriff möglich). Die Kugel
// (Typ 0x4c, MOV bei 0x45c52a) fliegt gerade mit SPD und verschwindet über z = 0x55c484 = 250 m oder nach dem Zeitgeber
// 100000 ms (push bei 0x4567ce).
inline constexpr float kPlasmaMinRange = 10.0f;
inline constexpr float kPlasmaMaxRange = 15.0f;
inline constexpr float kPlasmaCeiling = 250.0f;
inline constexpr double kPlasmaLifetimeSeconds = 100.0;
inline constexpr int32_t kPlasmaProjectileType = 0x4c;
// Klappziel (0x473b10, Nachricht 0x219): Ist die Schadensquelle keine Waffe in der Liste +0xd0 einer Einheit (also ein
// Geschoss), gilt sie als Typ 0x53 (MOV EAX,0x53 bei 0x4740a6).
inline constexpr int32_t kPopTargetProjectileType = 0x53;
// Fangschiff (Klasse 0xba, entry_ba_message_50de30): Befehl 3 der Sequenz "CapShipPickUpBug" (Tabelle 0x589dc8, Name
// 0x589e54) hebt den Bug auf und meldet 0x91f; gestartet wird die Sequenz "Export/SSE/Specimen_Capture.SSE" (0x56b0c0)
// von entry_e1_message_493700 (Nachricht 0xf13, aus command_buttons_update_4a98f0 Modus 9) am gefangenen Bug.
inline constexpr std::string_view kCapturePickupCommand = "CapShipPickUpBug";
inline constexpr int32_t kCapturePickupCommandIndex = 3;
inline constexpr int32_t kCapturePickupMessage = 0x91f;
inline constexpr std::string_view kCaptureSequencePath = "Export/SSE/Specimen_Capture.SSE";

// Zielwahl nach Waffe und Ziel (cmd_allowed_for_type_429d40, aus target_find_nearest_423260): Ein gefangener Bug
// (Antwort auf 0x24c ungleich 0) ist nie Ziel. Das Fanggewehr (Waffentypen 0xba, 0xbb) nimmt nur die Bugs 0xd, 0xf,
// 0x10 bis 0x14, 0x17, 0x18, 0x1a bis 0x1c; Waffe 200 (0xc8) keine Kulisse und nicht 0x1e, 0x21, 0x22, 0x24, 0x2d,
// 0x2e, 0x3c, 0x41; alle übrigen Waffen alles außer Typ 0x1e (die Gewehre 0x9e, 0x9f auch 0x1e). Wanzenlöcher (0x22)
// sind damit für alle Waffen außer Fanggewehr und 200 Ziele, auch ohne Befehl.
bool weapon_may_target(int32_t weapon_type, int32_t target_type, bool target_captured);
bool capturable_bug_type(int32_t target_type);

// Seit Welle 9 (w9-gefecht): Gefecht aus der Nähe
// Haltezeit eines neu gewählten Ziels in s (target_find_nearest_423260: MOV [ESI+0x84],0x3ecccccd bei 0x42355d, nur
// außerhalb von Berserker). Danach gewinnt wieder der nächste erfasste Gegner.
inline constexpr float kTargetRetainSeconds = std::bit_cast<float>(0x3ecccccdu);

// Sonderwaffen (first_entry_type_in_set_42cfa0, Typen 0xa0, 0xa1, 0xaa bis 0xad, 0xba, 0xbb, 0xc0: Granatwerfer,
// Raketen, Fanggewehr und weitere): ein Soldat feuert sie nie von selbst, weder im Stand noch unterwegs
// (cmd_target_step_4241d0, dispatch_by_mode64_429e90 kehren ohne Nachricht 0x23b zurück), nur auf einen Befehl. Das ist
// die Antwort des Originals auf Granaten im eigenen Team: Es gibt keine Prüfung auf Kameraden neben dem Ziel.
constexpr bool is_special_weapon(int32_t t) {
    return t == 0xa0 || t == 0xa1 || (t >= 0xaa && t <= 0xad) || t == 0xba || t == 0xbb || t == 0xc0;
}
// Special command Artillery (ui::ingame::SpecialCommand), key F or the middle mouse button.
inline constexpr int32_t kSpecialArtillery = 19;
// Grenade, missile and nuke launcher: ContextSensitiveValue 1, they bring the button Artillery (0x4a98f0) and are the
// only ones that take its order onto a unit (dispatch_248_entries_42b3f0 with flag 4).
constexpr bool is_artillery_weapon(int32_t t) {
    return t == 0xa0 || t == 0xa1 || (t >= 0xaa && t <= 0xad);
}
// What takes the order onto a point (0x42b3f0 with flag 8): the flamers as well.
constexpr bool shoots_at_ground(int32_t t) {
    return is_artillery_weapon(t) || t == 0x9e || t == 0x9f;
}
// The target of the order onto a point lies this far above the clicked ground (0x425a14, 0x55c30c = 1.0).
inline constexpr float kGroundAimLift = 1.0f;
// Ersatzwaffe, die select_best_entry_42b8b0 und list_select_next_423a40 erst zuletzt nehmen (Typ 0xb9).
inline constexpr int32_t kLastResortWeaponType = 0xb9;
// Klauen der Bugs (Typen 144 bis 148, Klasse 0xa6).
constexpr bool is_claw_weapon(int32_t t) {
    return t >= 144 && t <= 148;
}
inline constexpr int32_t kWarriorClawType = 148;
inline constexpr int32_t kHopperBugType = 19;  // ST_UNIT_TYPE_BUG_HOPPER
inline constexpr int32_t kTankerBugType = 25;  // ST_UNIT_TYPE_BUG_TANKER

// Seit Welle 10 (w10-gefecht-original)
// Angriffstakt eines Bugs: Der Angriff beginnt, wenn 0x23f an die Waffe 1 liefert (Reichweite und Kegel,
// approach_target_435c10, Bit 0x2000 sperrt bis zum Ende), die Angriffsanimation schickt im genannten Bild 0x21b (die
// Klaue 0x45b800 trifft dann ohne erneute Prüfung), danach folgt gegebenenfalls eine Pause. Bei den Klauen der Klassen
// 0x8d, 0x92 und 0x95 läuft die Angriffsanimation mit Tempo = Länge in s mal SPD der Klaue (0x442d70, 0x4503df,
// 0x44bc94: Länge / 160 mal 1/30 (0x55c3d4) mal Waffe +0x90), dauert also 1 / SPD Sekunden. Dazu die Dauer der
// Reaktion auf Treffer (msg_335_handle_43db70: Zustand 9 "wounded", 10 "knockedback"). Längen in 1/4800 s aus den
// Modellen der Installation (export/pows/<name>.pdo), Bilder aus den Ereignissen der Klassen.
struct BugTiming {
    int32_t weapon_type = 0;
    double swing_seconds = 0.0;      // Dauer der Angriffsanimation; 0: 1 / SPD der Waffe
    float hit_fraction = 0.0f;       // Anteil der Animation beim Treffer (Bild / Bilder)
    double pause_seconds = 0.0;      // Pause danach (attackpause)
    int hits = 1;                    // Treffer je Animation, gleich verteilt ab hit_fraction
    double wounded_seconds = 0.0;    // "wounded" bei Tempo 1, 0 = Modell ohne
    double knockback_seconds = 0.0;  // "knockedback", 0 = Modell ohne
    // Seitensprung nach dem Angriff (nur Spucker, s. kHopRollModulus), 0 = keiner.
    double hop_seconds = 0.0;
};
// Spucker (Verhalten 7, face_entity_435cc0): Nach jedem Angriff springt er seitwärts, erst nach der einen, dann nach
// der anderen Seite (Zustände 0x11 und 0x10, Animation "jump"). Am Ende jedes Sprungs geht es mit rand() % 3 == 1 zur
// nächsten Seite bzw. zurück zum Angriff (state_7_random_advance_433d70, gerufen aus 0x44cbc0): im Mittel sechs
// Sprünge zwischen zwei Spucken. Nur der Rückruf des Spuckers ruft die Funktion.
inline constexpr int kHopRollModulus = 3;
inline constexpr int kHopSides = 2;
// Takt der Waffe eines Bugs oder nullptr (Waffe ohne gelesenen Takt).
const BugTiming* bug_timing(int32_t weapon_type);
std::span<const BugTiming> bug_timing_table();
// Dauer der Angriffsanimation in s: swing_seconds, sonst 1 / spd (ohne spd 1 s).
double swing_seconds(const BugTiming& t, float spd);

// Reaktion eines Bugs auf Treffer (msg_335_handle_43db70): Quelle und Ziel mit Typflag 0x400 stoßen zurück. Sonst
// "wounded", wenn seit der letzten Reaktion mehr als 1,5 s (0x55c354) vergangen sind und im letzten Fenster des
// Zeitgebers (200 ms, state_reset_433750, field78_shift_43dd20) mehr als 10 (0x55c3ec, classify_float_4a58f0) an
// Gesundheitsschaden ankamen (der errechnete, auch wenn die Panzerung ihn trug).
inline constexpr float kBugWoundPauseSeconds = 1.5f;
inline constexpr float kBugWoundThreshold = 10.0f;
inline constexpr float kBugWoundWindowSeconds = 0.2f;

// Niederschlag eines Soldaten (entry_c8_message_413930 Nachricht 0x219): Nur eine Quelle mit Typflag 0x200 und ohne
// 0x800 wirft um (Klauen, Geschosse, Smart Rifle; nicht Plasma). Gesundheitsschaden ab -50 (0x55c3a4) ist Zustand 6
// ("bodyhitF/B"), darunter Zustand 7 ("knockedoverB/F"). Bis zum Ende der Animation (unit_anim_event_cb_420a00 Fälle
// 6 bis 9) wählt, dreht, schießt und läuft der Soldat nicht (unit_command_update_424f70 kehrt bei Zustand 6 und 7 vor
// der Zielwahl zurück); weiterer Schaden gilt (0x21a lehnt nicht ab), wirft aber nicht neu um.
// Die Richtung der Meldung mal -1 (0x55c3a8) wählt nur das Fallen nach vorn oder hinten, sie schiebt nicht.
//
// ABWEICHUNG (Rückstoß fehlt): Haben Quelle und Ziel das Typflag 0x400 (Explosivgeschosse, Klaue des Rhino 146), gibt
// das Original dem Ziel eine Geschwindigkeit Schub / MASS (Schub = Abfall · STR der Quelle · Richtung, z nie negativ):
// Soldaten Faktor 1 und höchstens 5 m/s (0x414 in 0x427ad0), Bugs Faktor 2 und höchstens 10 m/s (0x43db70), beide
// über vec_accum_clamp_4a66f0. Die Lage gehört mission/move, das keinen Stoß von außen annimmt; wie das Original die
// Geschwindigkeit abbaut (Verhaltensknoten 0x33, 0x4a0630), ist nicht gelesen.
inline constexpr uint32_t kFlagKnockdown = 0x200;
inline constexpr uint32_t kFlagNoKnockdown = 0x800;
inline constexpr float kHeavyHitDamage = -50.0f;
// Längen ohne Modell (Engine: UnitBodies::clip_seconds): "H1_bodyhitF" und "H1_knockedoverF" der Leutnantsmodelle
// (export/pows/tcapmamanims.pdo 5280 und 10880 in 1/4800 s).
inline constexpr float kBodyHitSeconds = 5280.0f / 4800.0f;
inline constexpr float kKnockedOverSeconds = 10880.0f / 4800.0f;

// Spucke (entry_ab_message_45d1f0, entry_b2_message_451d10): Geschoss Typ 0x4e (MOV 0x4e bei 0x45d2dc), waagerechtes
// Tempo 13 m/s mit Vorhalt auf das laufende Ziel (circle_solve_out3_4a5df0 mit 0x41500000), Fall 9 m/s² (0x55c404),
// Zeitgeber 10000 ms; der Aufschlag (obj_place_452200) schadet allem im Umkreis RANGE des Geschosses
// (grid_cb_impact_sound_451bc0), auch Bugs.
inline constexpr int32_t kSpitProjectileType = 0x4e;
inline constexpr float kSpitSpeed = 13.0f;
inline constexpr float kSpitGravity = 9.0f;
inline constexpr double kSpitLifetimeSeconds = 10.0;
// Hopper (Klasse 0x91): 15 m (0x55c4e4) aus dem Flugregler (state_blend_430450, ai/hopper_flight.cpp).
inline constexpr float kHopperPassDistance = 15.0f;

// Soldaten der Anzüge und Pioniere (id_class_41fae0: Typen 0x5c bis 0x5f, 0x62 bis 0x65, 0x68 bis 0x6b, 0x74, 0x75)
// tragen NumHarnessClips Magazine auch ohne Geschirr (mode_value_42e260); ohne Angabe in der Tabelle 5 bzw. 10.
constexpr bool carries_harness_clips(int32_t unit_type) {
    return (unit_type >= 0x5c && unit_type <= 0x5f) || (unit_type >= 0x62 && unit_type <= 0x65) ||
           (unit_type >= 0x68 && unit_type <= 0x6b) || unit_type == 0x74 || unit_type == 0x75;
}
inline constexpr int kDefaultClips = 5;
inline constexpr int kDefaultHarnessClips = 10;

// Raketenwerfer (Klasse 0x9a): Die Typen 172 und 173 haben 50 m Mindestabstand statt 30 m. Die Rakete (Klasse 0xae,
// entry_ae_message_456ad0) folgt ihrem Ziel mit der Geschwindigkeit ihres Bewegers (SPD mal 0,2777778) und explodiert
// bei Abstand² <= 4 (0x55c3b0), an der Welt oder nach 8 s.
inline constexpr float kHeavyRocketMinRange = 50.0f;
constexpr bool is_heavy_rocket_launcher(int32_t t) {
    return t == 0xac || t == 0xad;
}
inline constexpr int32_t kRocketClass = 0xae;
inline constexpr double kRocketLifetimeSeconds = 8.0;

// Wert und Fundstelle eines Einzelwerts (für den Datentest).
enum class ConstantKind : uint8_t { F32, F64, U8, U32 };
struct WeaponConstant {
    std::string_view name;
    uint32_t address = 0;
    ConstantKind kind = ConstantKind::F32;
    double value = 0.0;
};
std::span<const WeaponConstant> weapon_constants();

}  // namespace restta::game
