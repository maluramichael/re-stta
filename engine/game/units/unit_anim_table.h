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
// Animation spielen sie nur, wenn ihr Klassencode oder ein Skript eine Spur startet. Seit Welle 7 (w7-strukturen)
// wählen Strukturen mit belegtem Klassencode ihre Spuren nach Namen (structure_anim, bughole_anim unten): Klappziele
// "up"/"down" und zerstört "Down" (Liste 0x565a64), Käfig "open"/"close" (0x57a9b0), Wanzenlöcher
// "bugholeopen"/"close" (0x563b38), Munitionslager "open" (0x565590). object_anim gilt nur noch für Objekte ohne
// eigene Regel (Modelle der Skripte, vermutet).
#pragma once

#include "core/math.h"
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
    kSlotIdleLookAround = 0,        // idle_lkaround, Platz der Gruppe (0x423010)
    kSlotFire1 = 4,                 // fire1 (UPPER_FIRING, 0x421ce1)
    kSlotBodyHitF = 6,              // bodyhitF (TAKINGDAMAGE, +0x54 == 1)
    kSlotBodyHitB = 7,              // bodyhitB
    kSlotDeath1 = 0xa,              // death1 (DEATH)
    kSlotRun = 0x11,                // run (RUNNING)
    kSlotStealthWalk = 0x13,        // stealthwalk (RUNNING ohne +0x64 & 3)
    kSlotWalkBack = 0x14,           // walkback (STEALTHWALKBACKWARDS)
    kSlotStealthLookAround = 0x17,  // stealthlkaround (IDLE ohne +0x64 & 3)
    kSlotRelaxedLookAround = 0x1a,  // relaxedlkarnd, zweiter Ersatz (0x423010: Gruppe + 26)
    kSlotCelebrate = 0x21,          // celebrate (CELEBRATE)
    kSlotCommunicate = 0x24,        // communicate (COMMUNICATE)
    kSlotMedicHeal = 0x25,          // medicheal (Zustände 0x12, 0x13 in 0x4213a0)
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
    int32_t class_id = 0;        // Typkatalog +0x04
    uint32_t handler = 0;        // Klassenfunktion (Eintrag in 0x499db0)
    uint32_t names_address = 0;  // Namensliste (mov edi, ...; Schleife bis names_address + 4 · names.size())
    std::span<const std::string_view> names;
    std::string_view model;      // fester Modellpfad im Klassencode
    uint32_t model_address = 0;  // Adresse der Zeichenkette
    std::string_view model_alt;  // zweites Modell (nur Klasse 0x8c: Typ alt_type), sonst leer
    uint32_t model_alt_address = 0;
    TypeId alt_type = kNoType;
    float model_scale = 1.0f;  // Faktor auf SIZE beim Laden (0x8c: 0.4, 0x55c34c), sonst 1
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
    std::string name;      // Name der Animation im Modell; leer: Animation 0 (Objekte) bzw. keine
    int index = -1;        // Index der Namensliste (Soldat: Gruppe · 70 + Versatz, Bug: Platz)
    int model_index = -1;  // Objekte: Animation dieses Index im Modell statt eines Namens (-1 nein)
    anim::EndMode mode = anim::EndMode::Loop;
    float speed = 1.0f;         // Tempo; 0 hält die Zeit an
    bool start_at_end = false;  // Dead: gleich das letzte Bild (Halt auf der Länge)
};

// Für den Ersatz: true, wenn das Modell eine Animation dieses Namens hat (ohne Groß-/Kleinschreibung).
using HasAnimationFn = std::function<bool(std::string_view name)>;

// Soldat: Regel nach 0x4213a0 mit Ersatz nach 0x423010. speed_mps ist die Geschwindigkeit in m/s (Unit::velocity).
// has: Animationen des Modells für den Ersatz; leer nimmt den Namen ohne Prüfung.
AnimChoice soldier_anim(UnitAnim anim, Behaviour behaviour, int group, float speed_mps, const HasAnimationFn& has = {});
// Bug: Regel nach Namen in der Liste der Klasse (siehe Kopf); speed_mps wie oben.
AnimChoice bug_anim(const BugAnimTable& table, UnitAnim anim, float speed_mps);
// Fahrzeuge, Kulisse, Objekte.
AnimChoice object_anim(UnitAnim anim);

// Klasse der Animationswahl aus der Art der Einheit.
AnimClass anim_class(UnitKind kind);

// Name eines UnitAnim für Log und Debug ("Idle", "Walk", ...).
std::string_view unit_anim_name(UnitAnim anim);

// ---------------------------------------------------------------- Strukturen und feste Modelle (Paket w7-strukturen)
//
// Modelle der Einheiten ohne Modellkürzel im Typkatalog: Der Klassencode des Typs lädt einen festen Pfad über
// file_load_dispatch_wrapper_545d20 und legt das Objekt mit dynamic_object_create_5400b0 an. Belege je Eintrag in
// unit_anim_table.cpp (Klassenfunktion, Adresse der Zeichenkette, Befehl, der sie übergibt). Spuren werden wie im
// Original über spw_find_trace_by_name_5401a0 nach Namen gesucht und mit spw_entries_set_fields_flags_5405b0(Objekt,
// Spur, -1, 0x53f5d0, 0, Kanalflags, Tempo) und spw_field_set_float_scaled_5402d0(Objekt, Spur, 0) ab Bild 0 gestartet;
// Kanalflags 9 hält am Ende (game/anim/animation.h EndMode::Hold), Tempo 0 zeigt Bild 0.

// Zeichenkette der Exe und der Befehl, der sie übergibt (push imm32 0x68 bzw. mov esi, imm32 0xbe).
struct ModelRef {
    std::string_view path;  // wie im Original (".pow" bzw. ".pdo"; geladen wird immer die .pdo, model_names.h)
    uint32_t address = 0;   // Zeichenkette
    uint32_t site = 0;      // Befehl im Klassencode
};

// Wahl der Animation einer Struktur nach UnitAnim (Belegung in structure_anim).
enum class StructureAnims : uint8_t {
    None,       // keine eigene Regel (object_anim)
    Still,      // Animation 0 auf Bild 0 (dynamic_object_create_5400b0, kein Klassencode startet eine Spur)
    OpenClose,  // Munitionslager: Spur "open" auf Bild 0, Tempo 0 (0x46d8f0..0x46d911, Namen 0x565590)
    PopTarget,  // Klappziel: "up"/"down" (0x473b10, flag_toggle_4739f0, Namen 0x565a6c), zerstört "Down" (0x565a68)
    Cage,       // Käfig c1m1_bugcage: "open"/"close" (0x4e84e0, 0x4e8610, 0x4e8a90, Namen 0x57a9b0)
    Bughole,    // Wanzenloch: "bugholeopen"/"close" (0x43c3a0, 0x43afc0, 0x43cfe0, Namen 0x563b38)
};

// Lage des Modells: Drehung um yaw + pi/2 wie die Einheiten (0x420980) oder keine Drehung (0x472440: drumsingle,
// Felsen und Trümmer springen nicht über L_472944 und bekommen die Einheitsdrehung).
enum class StructureRotation : uint8_t { UnitYaw, None };

// Felder in der Reihenfolge der Tabellenzeilen, nicht nach Füllbytes.
struct StructureModel {  // NOLINT(clang-analyzer-optin.performance.Padding)
    TypeId type = kNoType;
    int32_t class_id = 0;              // Typkatalog +0x04
    uint32_t handler = 0;              // Klassenfunktion (Tabelle 0x869f3c)
    std::span<const ModelRef> models;  // Varianten; mehrere nur, wo das Original per rand() wählt
    std::span<const ModelRef> parts;   // weitere Modelle an derselben Lage (Twin80: Kanzel und zwei Rohre)
    ModelRef damaged;                  // zerstörte Fassung (Klappziele), leer ohne
    float scale = 1.0f;                // Maßstab beim Laden bzw. Faktor auf SIZE
    bool scale_by_size = false;        // Maßstab = SIZE der Attributzeile (Einheit +0xa4) · scale
    float lift = 0.0f;                 // z-Versatz zur Lage der Einheit, m
    StructureRotation rotation = StructureRotation::UnitYaw;
    StructureAnims anims = StructureAnims::Still;
};
std::span<const StructureModel> structure_models();
const StructureModel* structure_model(TypeId type);

// Warum ein Typ der Einsätze kein eigenes Modell zeichnet (Beleg in unit_anim_table.cpp).
enum class NoModelReason : uint8_t {
    MapObject,          // Klasse 0xeb (0x494d30): schaltet nur Kartenobjekte mit diesem Klassennamen um
    HiddenPlaceholder,  // Festungswand 0xbf (0x471d50): Platzhalter mit Objekt +0xc |= 0x40 (verborgen, 0x471f67)
    HiddenEffect,       // Teleporter 0xc2 (teleporter_init_475370): Effekt mit +0xc |= 0x240 bis zur Aktivierung
    BugholeState,       // Wanzenloch: Modell erst beim Ausbruch bzw. als Käfig (0x43c3a0 nur aus 0x43afc0, 0x43cfe0)
};
std::string_view no_model_reason_name(NoModelReason reason);

struct StructureWithoutModel {  // NOLINT(clang-analyzer-optin.performance.Padding)
    TypeId type = kNoType;
    int32_t class_id = 0;
    uint32_t handler = 0;
    NoModelReason reason = NoModelReason::MapObject;
    uint32_t evidence = 0;                // Adresse des Belegs
    std::string_view map_object;          // Klassenname der Karteninstanz (Tabelle 0x58d190 + 4 · Typ), leer ohne
    std::string_view map_object_damaged;  // zerstörte Instanz (Tabelle 0x58d4e8 + 4 · Typ), leer ohne
};
inline constexpr uint32_t kMapObjectNames = 0x58d190;         // Zeiger je Typ (obj_nearest_by_name1c_c8_54ab50)
inline constexpr uint32_t kMapObjectDamagedNames = 0x58d4e8;  // Zeiger je Typ
std::span<const StructureWithoutModel> structures_without_model();
const StructureWithoutModel* structure_without_model(TypeId type);

// Wanzenlöcher (Typ 0x22): Modell nach den Bezeichnern der bh-Datei (fn_43c3a0, Bits in Loch +0x18).
enum class BugholeShape : uint8_t { Dynamic, Cage, HopperCage, TrainingCage, Queen };
// Zustand des Lochs für das Zeichnen (mission::Bugholes kennt ihn; die Integration bildet HoleState ab).
enum class BugholePhase : uint8_t {
    None,      // kein Modell (Feature-Loch, Erzeugungspunkt, dynamisches Loch vor dem Ausbruch, zerstört)
    Closed,    // "bugholeopen" Bild 0, Tempo 0 (Käfige, entries_reset_if_flags_43cfe0)
    Erupting,  // "bugholeopen" mit Tempo 0.3, hält am Ende (erupt_start_43afc0 Zustand 1)
    Open,      // "close" Bild 0, Tempo 0 (erupt_start_43afc0 mit a3, Zustand 2); nach einem Ausbruch bleibt das Bild
};
struct BugholeDraw {
    BugholeShape shape = BugholeShape::Dynamic;
    BugholePhase phase = BugholePhase::None;
};
struct BugholeModel {
    BugholeShape shape = BugholeShape::Dynamic;
    ModelRef model;
    float scale = 1.0f;  // Maßstab (Aufruf mit 0: 0 + 1.0; Königin mal 2.5, 0x55c514)
};
inline constexpr float kBugholeEruptSpeed = 0.3f;  // 0x3e99999a in erupt_start_43afc0
std::span<const BugholeModel> bughole_models();
const BugholeModel& bughole_model(BugholeShape shape);
std::string_view bughole_shape_name(BugholeShape shape);
std::string_view bughole_phase_name(BugholePhase phase);

// Namenslisten der Spuren (Zeigerlisten der Exe).
struct TraceNames {
    uint32_t address = 0;
    std::span<const std::string_view> names;
};
TraceNames pop_target_traces();  // 0x565a64: "up", "Down" (zerstört, +0x54/+0x58), "up", "down" (+0x0c/+0x10)
TraceNames bughole_traces();     // 0x563b38: "bugholeopen", "close"
TraceNames open_close_traces();  // 0x565590: "open", "close" (Munitionslager)
TraceNames cage_traces();        // 0x57a9b0: "open", "close" (Käfig C1M1A)
TraceNames wound_traces();       // 0x5613a8: "wounded", "helpMe", "getup", "pullrope" (wound_events_init_42bfd0)

// Modelle, die Skripte per Pfad anlegen (Unit::model), mit eigener Regel.
inline constexpr ModelRef kBugCageModel{"Export/Pows/c1m1_bugcage.pow", 0x57b354, 0x4e8539};  // 0x4e84e0

// Regel zu einem Modellpfad (Schlüssel ohne Ordner und Endung, ohne Groß-/Kleinschreibung): Käfig, Wanzenloch-Modelle,
// Klappziele, Munitionslager; None für alle übrigen.
StructureAnims model_anim_rule(std::string_view model_path);

// Animation einer Struktur. scripted: der Wunsch kam nach dem Anlegen (Unit::anim_since_tick > 0; zählt nur für den
// Käfig); damaged: die zerstörte Fassung wird gezeichnet. Für Bughole gilt bughole_anim.
AnimChoice structure_anim(StructureAnims rule, UnitAnim anim, bool scripted, bool damaged);
AnimChoice bughole_anim(BugholePhase phase);
// Name der Regel für Log und Debug ("klappziel", "käfig", ...).
std::string_view structure_anims_name(StructureAnims rule);

// Figuren mit festem Modell statt Animationsmodell aus dem Katalog (Klassen 0xe6, 0xe7, 0xe8; Typen 129 bis 131).
// Maßstab SIZE wie die Soldaten (vermutet). Leer, wenn der Typ keinen hat.
ModelRef figure_model(TypeId type);

// Verwundeten-Modell (wounded_pow_load_42bef0): Typ unter 0x78 und über 0x7b "TCapMaMWounded", 0x78 und 0x79
// "TMedicMaMWounded", 0x7b "TCapFeMWounded"; Maßstab SIZE (+0xa4). Die Laufzeiteinheit kennt den Zustand "verwundet"
// noch nicht (Wunsch an game/units/unit.h); gezeichnet wird das Modell darum nicht.
ModelRef wounded_model(TypeId type);

// ---------------------------------------------------------------- Licht der Karte (object_sample_rgb_4970c0)
// Versatz der Farbe je Level: Leveltabelle 0x596478 + i · 0xc8, Felder +0x28, +0x2c, +0x30 (float, Skala 0..255),
// beim Start nach 0x5b7f28 kopiert; object_sample_rgb_4970c0 und obj_fade_497250 addieren ihn zur Bodenfarbe.
struct LevelLight {
    std::string_view level;  // +0x04
    vec3 offset;
};
inline constexpr uint32_t kLevelTableAddress = 0x596478;
inline constexpr uint32_t kLevelEntryBytes = 0xc8;
inline constexpr uint32_t kLevelLightOffset = 0x28;
std::span<const LevelLight> level_lights();             // 25 Einträge in Reihenfolge der Leveltabelle
const LevelLight* level_light(std::string_view level);  // ohne Groß-/Kleinschreibung, nullptr ohne

// Farbe am Ort aus Bodenfarbe und Versatz wie object_sample_rgb_4970c0: je Kanal (Bodenfarbe + Versatz), unter 0
// (und NaN) 0, ab 255 255.0.
vec3 map_light_sample(uint32_t ground_argb, vec3 offset);
// Ziel der Angleichung je Tick wie color_approach_544dd0 mit Farbe: map_light_sample, dann (c - 120) · 0.627451 + 120
// (0x55c51c, 0x55ca18).
vec3 map_light_target(uint32_t ground_argb, vec3 offset);
// Ein Schritt der Angleichung: jeder Kanal höchstens um step, bezogen auf den größten Unterschied (Richtung bleibt);
// ist der größte Unterschied höchstens step, gleich das Ziel (color_approach_544dd0; Zusammenfassung des Nachbaus).
vec3 map_light_approach(vec3 current, vec3 target, float step);
inline constexpr float kMapLightStep = 10.0f;  // obj_fade_497250

}  // namespace restta::game::units
