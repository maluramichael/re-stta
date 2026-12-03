// Welche Animation eines Modells zu welchem Zustand einer Laufzeiteinheit gehört (game::units::UnitAnim), je Klasse
// (Soldat, Bug je Art, Fahrzeug, Objekt). Exe-Tabellen nach architektur.md 15 (Namenslisten) und belegte Regeln
// (Zustand zu Name); Paket w6-einheit.
//
// Belege (Nvidia-Stand, Basis 0x400000; Nachbau src/re/game/text_42.cpp, text_w24_2.cpp, text_w24_3.cpp):
//
// Soldaten (Terraner mit Animationsmodell "...manims", game/units/model_names.h anims_rule):
// - Namensliste 0x561884: 210 Zeiger = 3 Gruppen zu 70 (0x46) Namen "H1_..", "H2_..", "H3_..". unit_ai_init_4299a0
//   (0x4299a0) schickt sie mit Meldung 0x13c und der Zahl 0xd2 an das Modell; das legt je Name den Index der Animation
//   (oder -1) nach Steuerblock +0x9c ab ("Platz").
// - Gruppe: set_value_a0_422f10 (0x422f10) setzt +0xa0 = 0, 0x46 oder 0x8c nach der Antwort 0, 1, 2 der ersten Waffe
//   (Liste +0xd0) auf Meldung 0x241; für die Typen 0x5c, 0x5d, 0x62, 0x63, 0x68, 0x69, 0x74, 0x75 immer 0.
// - Platz eines Zustands: table_entry_at_423040 (0x423040) liest Platz[Gruppe + Versatz]; ist er -1, nimmt
//   table_entry_423010 (0x423010) Platz[Gruppe] (idle_lkaround), ist auch der -1, Platz[Gruppe + 26] (relaxedlkarnd).
//   Das ist der belegte Ersatz für Animationen, die ein Modell nicht hat.
// - Zustandsautomat unit_anim_state_update_4213a0 (0x4213a0): Unterkörper +0x3c (Namen 0x561bcc
//   ST_TERUNIT_LOWER_*, Sprungtabelle 0x421de4, Fall = Zustand - 1), Oberkörper +0x38 (ST_TERUNIT_UPPER_*, 0x421e48).
//   Belegte Versätze: IDLE 0 (idle_lkaround, mit Steuerblock +0x64 & 3 == 0 und Typ außerhalb von id_in_set_41f960
//   0x17 stealthlkaround, 0x42164f); RUNNING 0x11 run (Tempo = Geschwindigkeit · 0.167 0x55c414, höchstens 1.75
//   0x55c410) bzw. ohne +0x64 & 3 0x13 stealthwalk (Tempo · 0.333 0x55c40c, höchstens 1.0), 0x42172f..0x421848;
//   STEALTHWALKBACKWARDS 0x14 walkback; TAKINGDAMAGE 6 bodyhitF bzw. 7 bodyhitB (+0x54, 0x42188c); DEATH 0xa death1
//   (0x421981, 0x4219a9); DEAD nichts; CELEBRATE 0x21, COMMUNICATE 0x24, SALUTE 0x44; UPPER_FIRING 4 fire1 mit Tempo 0
//   (0x421ce1, 0x421d69: ist die Oberkörper-Animation Platz 4, bekommt sie Tempo 0).
//
// Bugs: Jede Bug-Klasse (Klassenkennung = Typkatalog +0x04, Klassentabelle über 0x499db0) hat eine eigene Namensliste
// und lädt ihr Modell über einen festen Pfad (BugAnimTable unten). Die Zustände wählt der Klassencode über die Plätze
// (Steuerdaten +0x154 + 4 · i, laufender Platz in +0x18c bzw. +0x188). Belegt am Warrior (entry 0x92, 0x44fc80):
// Gehen Platz 0 walk mit Tempo Geschwindigkeit · 0.1 (0x55c33c, 0x4500b7), Stehen Platz 6 stationary (0x4500e3,
// Kanalflags 1), Angriff Platz 3 attack1 oder 11 attack2 per Zufall (0x45030b, Kanalflags 9), Tod Platz 5, 10 oder 13
// (death1, death2, death3) per Zufall (0x45062f, Kanalflags 9). Arbeiter (entry 0x93, 0x450da0): Gehen Platz 0 walk mit
// Tempo · 0.3 (0x55c320, 0x4512f5), Stehen Platz 2 stationary (0x451392), mit Last carrywalk / carrystationary
// (0x45126d, 0x451290), Tod Platz 8 death1 (0x45177d, Kanalflags 9); eine Angriffsanimation hat die Liste nicht.
// Kanalflags 9 an spw_entries_set_fields_flags_5405b0 enthalten Bit 3 (Halt am Ende, game/anim/animation.h EndMode),
// 1 läuft im Kreis. Für die übrigen Bug-Arten gilt dieselbe Regel nach Namen (vermutet, Code nicht einzeln gelesen).
//
// Fahrzeuge, Kulisse, Objekte: ein neues Objekt tastet Animation 0 zur Zeit 0 ab (0x5400b0, render/mesh_draw.h); eine
// Animation spielen sie nur, wenn ein Skript sie startet (Käfig c1m1_bugcage "open"/"close"). Die Klappziele
// (mitarg*.pdo: "up", "down") nennen ihre Animationen über die Liste 0x565a64 ("up", "Down", "up", "down",
// mitarg_damaged_effect_create_474480); die Bewegung zurück ist in diesen Modellen Animation 1. Regel unten.
#pragma once

#include "game/anim/animation.h"
#include "game/units/type_catalog.h"
#include "game/units/unit.h"
#include "game/units/unit_types.h"

#include <cstdint>
#include <functional>
#include <span>
#include <string>
#include <string_view>

namespace restta::game::units {

// Art der Animationswahl.
enum class AnimClass : uint8_t {
    Soldier,  // Namensliste 0x561884 mit Gruppen
    Bug,      // Namensliste der Bug-Klasse
    Object,   // Fahrzeuge, Kulisse, Objekte: Animation 0
};

// ---------------------------------------------------------------- Soldaten

inline constexpr uint32_t kSoldierAnimNamesAddress = 0x561884;
inline constexpr int kSoldierAnimsPerGroup = 0x46;  // 70, +0xa0 = 0, 0x46, 0x8c (0x422f10)
inline constexpr int kSoldierAnimGroups = 3;
inline constexpr int kSoldierAnimCount = kSoldierAnimsPerGroup * kSoldierAnimGroups;  // 0xd2 (0x4299a0)

// Versätze innerhalb einer Gruppe (Index in die Namensliste), die 0x4213a0, 0x423010 und diese Regel nutzen.
enum SoldierAnimSlot : int {
    kSlotIdleLookAround = 0,      // idle_lkaround, Platz der Gruppe (0x423010)
    kSlotFire1 = 4,               // fire1 (UPPER_FIRING, 0x421ce1)
    kSlotBodyHitF = 6,            // bodyhitF (TAKINGDAMAGE, +0x54 == 1)
    kSlotBodyHitB = 7,            // bodyhitB
    kSlotDeath1 = 0xa,            // death1 (DEATH)
    kSlotRun = 0x11,              // run (RUNNING)
    kSlotStealthWalk = 0x13,      // stealthwalk (RUNNING ohne +0x64 & 3)
    kSlotWalkBack = 0x14,         // walkback (STEALTHWALKBACKWARDS)
    kSlotStealthLookAround = 0x17,  // stealthlkaround (IDLE ohne +0x64 & 3)
    kSlotRelaxedLookAround = 0x1a,  // relaxedlkarnd, zweiter Ersatz (0x423010: Gruppe + 26)
    kSlotCelebrate = 0x21,        // celebrate (CELEBRATE)
    kSlotCommunicate = 0x24,      // communicate (COMMUNICATE)
};

// Die 210 Namen der Liste 0x561884 in Reihenfolge (Index = Gruppe · 70 + Versatz).
std::span<const std::string_view> soldier_anim_names();
// Name zu Gruppe 0..2 und Versatz 0..69; leer außerhalb.
std::string_view soldier_anim_name(int group, int slot);

// Gruppe der Namensliste wie set_value_a0_422f10 (0x422f10): 0 für die Typen 0x5c, 0x5d, 0x62, 0x63, 0x68, 0x69,
// 0x74, 0x75 (holder) und ohne Waffe; sonst die Antwort der Waffe auf Meldung 0x241, höchstens 2.
// Die Antwort liefert der Klassencode der Waffe; gelesen sind 0x9a Rakete 1 (0x46cc5a), 0x9b Granate 0 (0x460a88),
// 0x9c Gewehr 0 (0x46337d), 0x9e Kettenkanone 2 (0x45e498), 0xa0 Smartrifle 0 (0x469a71), 0xa1 Revolver 0 (0x467a67),
// 0xa2 Flammenwerfer und 0xd8 Fanggerät 2 für die Ausbaustufe 1 (id_in_set_42d420), sonst 0 (0x45ff45, 0x46bf3d),
// 0xec Sniper 0 (0x46a10f), 0xed Schrotflinte 0 (0x468905). Alle diese Antworten sind gleich dem Index des niedrigsten
// Tragepunktbits der Waffe (Typkatalog +0x0c); die Funktion rechnet darum so. Für die Klassen ohne gelesenen Zweig
// (0x9d Lichtkanone, 0x9f Plasmakanone, 0xda Plasmagewehr) ist das vermutet; Bits über 2 zählen als 2 (vermutet).
int soldier_anim_group(TypeId holder, const TypeEntry* weapon);

// ---------------------------------------------------------------- Bugs

struct BugAnimTable {
    int32_t class_id = 0;          // Typkatalog +0x04
    uint32_t handler = 0;          // Klassenfunktion (Eintrag in 0x499db0)
    uint32_t names_address = 0;    // Namensliste (mov edi, ...; Schleife bis names_address + 4 · names.size())
    std::span<const std::string_view> names;
    std::string_view model;        // fester Modellpfad im Klassencode
    uint32_t model_address = 0;    // Adresse der Zeichenkette
    std::string_view model_alt;    // zweites Modell (nur Klasse 0x8c: Typ alt_type), sonst leer
    uint32_t model_alt_address = 0;
    TypeId alt_type = kNoType;
    float model_scale = 1.0f;      // Faktor auf SIZE beim Laden (0x8c: 0.4, 0x55c34c), sonst 1
};

// Die 14 Bug-Klassen in Reihenfolge der Klassenkennung.
std::span<const BugAnimTable> bug_anim_tables();
// Tabelle zur Klassenkennung, nullptr ohne.
const BugAnimTable* bug_anim_table(int32_t class_id);
// Modellpfad (".pow" wie im Original) für einen Bug-Typ der Klasse; leer, wenn die Klasse keine Tabelle hat.
std::string_view bug_model_path(const BugAnimTable& table, TypeId type);

// ---------------------------------------------------------------- Wahl

// Was zu einem UnitAnim gezeichnet wird.
struct AnimChoice {
    std::string name;                         // Name der Animation im Modell; leer: Animation 0 (Objekte) bzw. keine
    int index = -1;                           // Index der Namensliste (Soldat: Gruppe · 70 + Versatz, Bug: Platz)
    int model_index = -1;                     // Objekte: Animation dieses Index im Modell statt eines Namens (-1 nein)
    anim::EndMode mode = anim::EndMode::Loop;
    float speed = 1.0f;                       // Tempo; 0 hält die Zeit an
    bool start_at_end = false;                // Dead: gleich das letzte Bild (Halt auf der Länge)
};

// Für den Ersatz: true, wenn das Modell eine Animation dieses Namens hat (ohne Groß-/Kleinschreibung).
using HasAnimationFn = std::function<bool(std::string_view name)>;

// Soldat: Regel nach 0x4213a0 mit Ersatz nach 0x423010. speed_mps ist die Geschwindigkeit in m/s (Unit::velocity).
// has: Animationen des Modells für den Ersatz; leer nimmt den Namen ohne Prüfung.
AnimChoice soldier_anim(UnitAnim anim, Behaviour behaviour, int group, float speed_mps,
                        const HasAnimationFn& has = {});
// Bug: Regel nach Namen in der Liste der Klasse (siehe Kopf); speed_mps wie oben.
AnimChoice bug_anim(const BugAnimTable& table, UnitAnim anim, float speed_mps);
// Fahrzeuge, Kulisse, Objekte.
AnimChoice object_anim(UnitAnim anim);

// Klasse der Animationswahl aus der Art der Einheit.
AnimClass anim_class(UnitKind kind);

// Name eines UnitAnim für Log und Debug ("Idle", "Walk", ...).
std::string_view unit_anim_name(UnitAnim anim);

}  // namespace restta::game::units
