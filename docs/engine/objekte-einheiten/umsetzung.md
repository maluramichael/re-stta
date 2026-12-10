# Objekte und Einheiten (Spezifikation für den Neubau): Umsetzung (4)

Teil von [docs/engine/objekte-einheiten.md](../objekte-einheiten.md).

## 4. Vorschlag für die saubere Umsetzung

### 4.1 Grundsätze

- Alles in diesem Subsystem außer dem Zeichnen ist reine Logik: keine OpenGL-, keine Plattformaufrufe. Es gehört in die Bibliothek `restta_core` (wie die Tests) und läuft damit unverändert auf XP, Linux und macOS.
- Dateien nur über `core/files.h` (Grundlage). Parser arbeiten auf `std::string_view` mit dem Dateiinhalt, damit Tests ohne Dateisystem laufen.
- Keine Strukturen per `memcpy` aus Dateien; Felder einzeln lesen. Laufzeitobjekte haben benannte Felder statt Offsets.
- Die Nachrichtenkennungen des Originals (`0x219`, `0x21a`, `0x283`, `0x1c13` bis `0x1c15`, `0x113`, ...) werden zu typisierten Aufrufen oder Ereignissen. Jede Stelle nennt im Kommentar die alte Kennung als Beleg.
- Tabellen aus der Exe (2.7): Empfehlung sind eigene, kleine Tabellen der Engine mit Quellenadresse im Kommentar, damit die Engine keine Daten aus der Original-Exe liest. Entscheidung offen (Frage 1 in Abschnitt 7).
- Gemeinsame Typen aus der Grundlage: `restta::vec3` und `restta::mat4` aus `core/math.h`, Log `core/log.h`, Dateien `core/files.h`. `Random` aus `core/random.h` (neu, gibt es in der Grundlage noch nicht). C++20 laut `engine/CMakeLists.txt`, `std::span` ist also erlaubt.
- Zufall über eine Schnittstelle; ein Backend bildet MSVC-`rand` nach, damit Vergleichsläufe mit gleichem Startwert gleiche Rekruten liefern.

### 4.2 Module und Header

```
engine/core/random.h               Zufallsquelle (MSVC-LCG und freie Quelle), falls die Grundlage keine hat
engine/game/units/unit_types.h     Typkatalog (TypeId, Kategorie, Klassenkennung, Modellkürzel, Tragepunkte, Vorgaben)
engine/game/units/attr_table.h     st_db_attr.txt: Satz, Flags, Parser
engine/game/units/weapon_mods.h    st_weaponmods.txt: Faktortabelle, Parser
engine/game/units/progression.h    Stufentabelle, Rang, Höchstzahlen, st_promote.txt, Beförderung, Auszeichnungen
engine/game/units/soldier.h        Soldat des Platoons, Werteblock, Codec der Unit%d-Zeile
engine/game/units/loadout.h        Ausrüstungsprüfung, Tragfähigkeit, Aufrüstungen, Vorgaben
engine/game/units/damage.h         Schadensberechnung, Panzerung/Gesundheit, wenig Leben
engine/game/units/unit.h           Laufzeiteinheit, Fabrik, Kinder, Takt-Schnittstelle
engine/game/anim/anim_states.h     30 Animationszustände, Namen, Auswahlregeln der Einheit
engine/game/anim/anim_player.h     Spur-Wiedergabe, Ereignisse, Breakpoints (gegen eine abstrakte Spurquelle)
engine/game/units/model_names.h    Dateinamen der Modelle aus Typ, Geschlecht, Tragepunkt, Stufe
```

### 4.3 Kernschnittstellen (Skizze, keine Implementierung)

```cpp
// engine/game/units/unit_types.h
namespace restta::units {

using TypeId = int16_t;               // 0..213, -1 = keiner
constexpr int kTypeCount = 214;       // 0xd6, Schleifen in 0x49b890, 0x4b0980

enum class Category : uint8_t { Ammo, Bug, Prop, Projectile, Suit, Terran, Weapon, Tech, Vehicle, Other };

struct UnitType {
    const char* name;          // Schlüssel in .plt, Katalog +0x00
    uint16_t class_id;         // Klassenkennung, Katalog +0x04
    const char* model;         // Modellkürzel, Katalog +0x08 ("" = keins)
    uint32_t hardpoints;       // Tragepunktbits 0..3, Katalog +0x0c
    TypeId default_weapon[2];  // Katalog +0x10, +0x14
    TypeId default_tech[2];    // Katalog +0x18, +0x1c
};

const UnitType& unit_type(TypeId id);
TypeId find_type(std::string_view name);          // ohne Groß-/Kleinschreibung, -1 (0x49b890)
Category category(TypeId id);
uint32_t common_hardpoints(TypeId a, TypeId b);    // 0x49b780

}  // namespace restta::units
```

```cpp
// engine/game/units/attr_table.h
namespace restta::units {

enum AttrFlag : uint32_t {
    kFlagPlayerItem = 0x1, kFlagSuit = 0x4, kFlagWeapon = 0x8, kFlagSpecialist = 0x10,
    kFlagAmmo = 0x40, kFlagProjectile = 0x80, kFlagInstantDamage = 0x100, kFlagMark400 = 0x400,
    kFlagFx800 = 0x800, kFlagFx1000 = 0x1000, kFlagFx2000 = 0x2000,
    kFlagTerran = 0x10000, kFlagArachnid = 0x20000,
};

struct Stats {                 // Spalten ACC..ARRIVAL, Reihenfolge der Datei
    float acc, mor, arm, hp, range, psi, spd, str, ammo;
    float mass, force, size, ru, nhr, nhl, intel, gnt, ability, arrival;
};

struct AttrRecord {
    TypeId id = -1;
    int operator_kind = 0, rank = 0, grade_needed = 0, experience_value = 0;
    int num_clips = 0, num_harness_clips = 0;
    float context_value = 0;   // Munition: Preis (0x46d0d0)
    int class_index = 0;       // Anzüge: Stufe für die Tragfähigkeit (0x4b0ff0)
    Stats stats{};
    uint32_t flags = 0;
    std::vector<TypeId> links; // Kindtypen, je Zeile höchstens 7
};

struct AttrTable {
    std::array<AttrRecord, kTypeCount> rows{};
    std::array<bool, kTypeCount> present{};
    const AttrRecord& operator[](TypeId id) const;
};

struct ParseError { int line = 0; std::string message; };

// Regeln wie 0x4b0980: "//"-Zeilen überspringen, Ende bei Leerzeile oder < 29 Feldern, gleiche Kennung hängt Verweise an.
bool parse_db_attr(std::string_view text, AttrTable& out, ParseError* err = nullptr);

}  // namespace restta::units
```

```cpp
// engine/game/units/weapon_mods.h
namespace restta::units {

struct WeaponMods {
    std::array<std::array<float, 51>, 48> factor{};
    std::array<int16_t, kTypeCount> source_row{};  // -1 = keine Zeile (0x5cd9c0)
    std::array<int16_t, kTypeCount> target_col{};  // -1 = keine Spalte (0x5cd660)
    float lookup(TypeId source, TypeId target) const;  // 1.0, wenn eins fehlt (0x4a5280)
};

bool parse_weapon_mods(std::string_view text, WeaponMods& out, ParseError* err = nullptr);

}  // namespace restta::units
```

```cpp
// engine/game/units/progression.h
namespace restta::units {

struct LevelEntry { int level; int xp_threshold; int value8; int rank; };  // 0x56ccb8

const LevelEntry& level_for_experience(int xp);    // 0x4ae580
int rank_limit(int rank);                          // 0x56cfd8

struct PromoteTable { std::array<std::array<float, 7>, 9> rows{}; };  // Zeile 0 = 0
bool parse_promote(std::string_view text, PromoteTable& out, ParseError* err = nullptr);

struct Soldier;
struct Platoon;
void apply_ranks(Soldier& s, int target_rank, const PromoteTable& t);  // 0x4ae720

struct MissionTally { int score = 0; int kills = 0; };  // je Teilnehmer, Bedeutung von kills vermutet
// Nach dem Einsatz wie 0x51fad0; mission_name für die drei Sonderauszeichnungen.
void debrief(Platoon& p, std::span<Soldier*> squad, std::span<MissionTally> tally,
             std::string_view mission_name, const PromoteTable& t);

}  // namespace restta::units
```

```cpp
// engine/game/units/soldier.h
namespace restta::units {

enum class SoldierStat : uint8_t { Str, Acc, Range, Hp, Spd, Psi, Arm, Count };  // Block +0x5c

struct Soldier {
    std::string name;                   // höchstens 63 Zeichen
    uint32_t flags = 0;                 // +0x44: 2 = tot
    TypeId base = 122, suit = -1, specialist = -1;   // +0x48, +0x4c, +0x50
    int rank = 0;                       // +0x54
    std::array<float, 7> stats{};       // SoldierStat-Reihenfolge
    int kills = 0, experience = 0, missions = 0, face = 22;
    std::array<TypeId, 2> weapons{-1, -1};
    std::array<TypeId, 2> tech{-1, -1};
    std::array<int, 8> awards{};        // +0x98..+0xb4
    TypeId effective_type() const;      // 0x4aea90
};

struct Platoon {
    std::array<std::unique_ptr<Soldier>, 57> slots;  // pl+0x164
    int upgrade_points = 0;                          // UP, pl+0x158
    std::array<bool, kTypeCount> upgraded{};         // [UPGRADES], pl+0x248
};

Soldier make_soldier(TypeId type, int rank, int face, std::string_view name, const AttrTable&, Random& rng);
std::string format_unit_value(const Soldier& s);                 // Teil nach "UnitN=" (0x56d974)
bool parse_unit_value(std::string_view v, Soldier& out);         // Gegenstück, "NULL" = -1
std::array<float, 7> effective_stats(const Soldier&, const AttrTable&);  // 0x4b1470

}  // namespace restta::units
```

```cpp
// engine/game/units/loadout.h
namespace restta::units {

enum class EquipCheck : int8_t { NotApplicable = -1, Ok = 0, RankTooLow = 1, TooMany = 2 };  // 0x4b1050

struct LoadoutRules { bool ignore_rank = false; };  // Schalter table_58cd38_get4(3)

EquipCheck check_item(const Soldier& s, TypeId item, const AttrTable&, const LoadoutRules&);
bool equip_weapon(Soldier& s, TypeId item, int slot, const AttrTable&, const LoadoutRules&);   // 0x4b1180
void apply_defaults(Soldier& s, const AttrTable&);                // 0x4b04c0
void assign_type(Soldier& s, TypeId type, const AttrTable&);      // 0x4aeec0
TypeId upgraded_variant(const Platoon& p, TypeId base);           // 0x56d318, 0x4b17e0
bool upgrade_available(const Platoon& p, TypeId base, const LoadoutRules&);  // 0x4b1830

}  // namespace restta::units
```

```cpp
// engine/game/units/damage.h
namespace restta::units {

struct Vitals { float armor = 0, health = 0, armor_max = 0, health_max = 0; };

struct DamageSource {
    TypeId type; uint32_t flags; float hp, arm, range, spd, str;  // aus der Attributzeile
    vec3 position;
};

struct DamageHit {
    float d_health = 0, d_armor = 0;    // nach Faktor, Abfall, Teiler
    vec3 push{}, at{}, dir{}, normal{0, 0, 1};
    bool mark400 = false;
    uint32_t fx_bits = 0;               // gemeinsame Bits 0x800/0x1000/0x2000
};

struct Invulnerability { bool terrans = false, arachnids = false; };

// Rechnung wie 0x4a5280 ohne Seiteneffekte; false, wenn kein Schaden entsteht.
bool compute_hit(const DamageSource& src, TypeId target_type, uint32_t target_flags, float distance,
                 const vec3* at, const vec3* dir, const vec3* normal, const WeaponMods& mods,
                 float frame_seconds, DamageHit& out);
void apply_hit(Vitals& v, float d_health, float d_armor);   // 0x4a5660
bool low_health(const Vitals& v, bool uses_health);          // Schwelle 0.2, 0x42c760

}  // namespace restta::units
```

```cpp
// engine/game/anim/anim_player.h
namespace restta::anim {

enum class State : uint8_t { Null, Idle, Passive, StealthWalk, /* ... 30 wie 0x427990 */ Count };
State state_from_name(std::string_view name);   // ohne Groß-/Kleinschreibung

// Abstrakte Spurquelle, gefüllt vom Subsystem Modelle (.pdo); Tests nutzen synthetische Spuren.
struct TrackSource {
    virtual ~TrackSource() = default;
    virtual int track_count() const = 0;
    virtual int track_by_name(std::string_view name) const = 0;
    virtual uint32_t track_length(int track) const = 0;
    virtual std::span<const struct Key> keys(int track, int channel) const = 0;
    virtual std::span<const struct Event> events(int track) const = 0;
};

struct PlayerState { int track = -1; float time = 0, speed = 1; bool clamp = false, frozen = false; };

// Ein Schritt wie anim_update/anim_seek; Ereignisse in (alt, neu] (mit Umlauf) gehen an sink.
void advance(PlayerState& p, const TrackSource& src, float dt, const std::function<void(const Event&)>& sink);

}  // namespace restta::anim
```

```cpp
// engine/game/units/unit.h
namespace restta::units {

class Unit {   // Laufzeiteinheit
public:
    TypeId type() const;
    uint32_t flags() const;
    vec3 position() const;
    Vitals& vitals();
    Unit* parent() const;
    std::span<Unit* const> children() const;     // Waffe, Munition (Verweise +0x84)
    anim::PlayerState& anim();
    // Ersatz für die Nachrichten an die Steuerung +0xcc:
    virtual bool accepts_damage(const Unit& src) const;   // 0x21a
    virtual int on_damage(const Unit& src, const DamageHit& hit);  // 0x219
    virtual void on_notify(uint32_t bits);                // 0x283 (8 = wenig Leben, 0x8000 = Schmerz)
    virtual void tick(float dt);                          // 0x433970
};

struct SpawnDesc { TypeId type; int owner; vec3 pos; vec3 dir; const Soldier* soldier = nullptr; };

class UnitFactory {
public:
    Unit* spawn(const SpawnDesc& d);   // 0x497420, legt Kinder aus den Verweisen an
    void despawn(Unit* u);
};

}  // namespace restta::units
```

### 4.4 Datenfluss

```
Start:     files -> parse_db_attr / parse_weapon_mods / parse_promote -> UnitData (unveränderlich)
Platoon:   .plt (Dateien) -> parse_unit_value -> Soldier -> loadout/progression -> format_unit_value -> .plt
Einsatz:   Mission/Platzierung -> UnitFactory::spawn(Soldier oder Typ) -> Unit (+ Kinder)
Kampf:     KI/Befehle -> Waffe feuert -> compute_hit -> apply_hit -> on_damage/on_notify -> KI, Ton, Effekte
Animation: KI/Zustand -> anim::State -> Spur der Modelle -> advance -> Ereignisse -> Objektsystem (Aufschub)
Ende:      Missionsergebnis -> debrief -> Soldier
```

### 4.5 Abhängigkeiten

- Benötigt: `core/files.h`, `core/log.h`, Mathematik (vec3, Matrix), Zufall, Objektsystem (Takt, Aufschubliste), Modelle (Spurquelle, Knochen, Zeichnen).
- Wird benutzt von: KI und Befehle, Missionen, Oberfläche (Platoon, Ausrüstung, HUD), Ton, Effekte, Spielstand.
- OpenGL 2.1 und XP: Das Subsystem zeichnet nicht selbst. Kein `std::thread`, keine Abhängigkeit von neueren Windows-APIs; nur Standardbibliothek. Plattformcode nur über `engine/platform`, hier nicht nötig.
