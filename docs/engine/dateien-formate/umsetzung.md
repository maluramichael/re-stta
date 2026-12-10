# Subsystem Dateischicht und Datenformate (Spezifikation für den Neubau): Umsetzung (4)

Teil von [docs/engine/dateien-formate.md](../dateien-formate.md).

## 4. Vorschlag für die saubere Umsetzung

### 4.1 Schichten

```
platform/  (Win32 | POSIX)      list_dir, make_dir, exe_dir, Registry nur Windows
core/      files.h, text.h, binary.h      (vorhanden, Grundlage)
data/      ini.h, scan.h, pow.h, blob.h, text_cache.h        (neu, formatneutral)
game_data/ locale.h, mission_text.h, mission_interface.h, unit_tables.h, platoon_file.h   (neu, Spielformate)
config/    options.h, settings.h, command_line.h, legacy_registry.h   (neu)
```

Regeln:

- Jeder Parser arbeitet auf `std::string_view` bzw. `std::span<const uint8_t>` und kennt kein Dateisystem. Laden über `files::FileSystem` ist eine dünne Funktion daneben. So sind alle Parser ohne Spiel testbar und unabhängig baubar.
- Keine Adressen, keine Spiegelstrukturen des Speicherlayouts. Ergebnisse sind benannte Strukturen; wo ein Dateiformat feste Größen vorgibt (POW-Köpfe), liest `BinaryReader` feldweise.
- Typnamen (`ST_UNIT_TYPE_*`) bleiben in den Daten Text. Die Auflösung Name -> Index macht der Aufrufer mit dem Typregister des Einheiten-Subsystems (Schnittstelle `UnitTypeLookup` unten). Damit hängt dieses Subsystem nicht an der Spiellogik.
- Fehler: kein Abbruch im Parser. Rückgabe `std::optional` bzw. `Result` mit Fehlertext; die Originalmeldungen stehen als Kennung im Fehler, damit das Spiel sie wie das Original zeigen kann.
- Kein `std::filesystem` (unter XP mit dem v141_xp-Laufzeitumfeld nicht sicher, nicht verifiziert): Dateiwege nur über `core/files.h` und `platform/`.
- Zahlen schreiben und lesen ohne Gebietsschema (`%f` unter Linux/macOS mit deutschem Gebietsschema würde ein Komma schreiben): eigene Formatierung bzw. `parse_float` aus `core/text.h`.
- Zeilenende beim Schreiben von `.plt` immer `\r\n`, auch unter Linux und macOS, damit das Original die Datei lesen kann und die Prüfsumme gleich bleibt.

### 4.2 Schnittstellen (Skizzen, keine Implementierung)

`engine/data/ini.h`: INI mit der Semantik von `GetPrivateProfileStringA`.

```cpp
namespace restta::data {

// Einmal geparste INI-Datei. Abschnitte und Schlüssel ohne Groß-/Kleinschreibung, erster Treffer gilt,
// Wert getrimmt und ohne umschließende Anführungszeichen, Zeilen ohne '=' und mit ';' am Anfang zählen nicht.
class Ini {
public:
    static Ini parse(std::string_view text);  // toleriert Binärrest am Ende (Spielstand)

    bool has_section(std::string_view section) const;
    std::optional<std::string_view> get(std::string_view section, std::string_view key) const;
    // Wie GetPrivateProfileStringA: fehlender Schlüssel -> def; Ergebnis auf max_len - 1 Zeichen gekürzt.
    std::string get_string(std::string_view section, std::string_view key, std::string_view def = {},
                           size_t max_len = 1000) const;
    // Wie GetPrivateProfileIntA: führende Ziffern (mit Vorzeichen), sonst def.
    int32_t get_int(std::string_view section, std::string_view key, int32_t def) const;

    // line0, line1, ... wie ini_read_section 0x403820: fn(wert) bis fn false liefert. stop_after_empty > 0:
    // Ende nach so vielen fehlenden Schlüsseln (Original: mehr als 10 bei max != -1).
    void for_each_line(std::string_view section, const std::function<bool(std::string_view)>& fn,
                       int stop_after_empty = -1) const;
};

}  // namespace restta::data
```

`engine/data/scan.h`: Leseregeln der MSVC-CRT, wo die Formate davon abhängen.

```cpp
namespace restta::data {

// Zahl wie scanf %d der MSVC-CRT: Leerraum überspringen, Vorzeichen, Ziffern; Überlauf ohne Fehler, Bitmuster
// mod 2^32 (vermutet, Test gegen sscanf der CRT unter Windows).
bool scan_i32_wrap(std::string_view& in, uint32_t& out);
bool scan_float(std::string_view& in, float& out);           // wie %f, gerundet auf float
bool scan_quoted(std::string_view& in, std::string& out);    // wie "%[^"]" mit umschließenden Anführungszeichen
bool scan_word(std::string_view& in, std::string& out);      // wie %s

// Textmodus der CRT ("rt", "r"): \r\n -> \n. Ob 0x1A als Dateiende wirkt, ist für keine Spieldatei nötig (keine enthält es).
std::string text_mode(std::string_view raw);

}  // namespace restta::data
```

`engine/data/pow.h`, `engine/data/blob.h`:

```cpp
namespace restta::data {

struct PowEntry { std::array<char, 4> tag; uint32_t size; uint32_t offset; };
struct PowChunk { std::array<char, 4> tag; uint32_t size; uint32_t offset; std::vector<PowEntry> entries; };

class PowFile {
public:
    static std::optional<PowFile> parse(std::span<const uint8_t> file);  // Kopf 0x130, Blockköpfe 0x20, Einträge 0x18
    std::string_view name() const;
    const std::vector<PowChunk>& chunks() const;
    std::vector<const PowChunk*> find(std::string_view tag) const;      // alle Blöcke einer Kennung, in Dateireihenfolge
    std::span<const uint8_t> data(const PowEntry& e) const;             // Ausschnitt, Grenzen geprüft
};

// Datei mit Längenwort (u32 Gesamtlänge inklusive Wort): tset.dat, qtset.dat, materials.dat, .pdo.
std::optional<std::span<const uint8_t>> sized_payload(std::span<const uint8_t> file);

// ".pow"-Pfad des Codes -> ".pdo"-Datei (wie spw_object_file_load_5344a0).
std::string pdo_path_for(std::string_view pow_path);

}  // namespace restta::data
```

`engine/data/text_cache.h`:

```cpp
namespace restta::data {

// Ganze Dateien nach Spielpfad zwischenspeichern (wie find_or_load_by_name_487470). Schlüssel ist der normalisierte
// Pfad ohne Groß-/Kleinschreibung (Original: exakter Vergleich; Abweichung bewusst, weil Datendateien die Schreibweise mischen).
class TextCache {
public:
    explicit TextCache(const files::FileSystem& fs);
    const std::string* get(std::string_view game_path, std::string_view base_dir = {});  // nullptr, wenn sie fehlt
    void clear();  // Missionswechsel
};

}  // namespace restta::data
```

`engine/game_data/locale.h`:

```cpp
namespace restta::game_data {

enum class Language { English, German, Spanish, French };  // Reihenfolge wie g_locale_table 0x5ac3d0
std::string_view language_ext(Language l);                  // "eng", "ger", "spa", "fre"
std::optional<Language> language_from_ext(std::string_view ext);  // ohne Groß-/Kleinschreibung

class LocaleTable {
public:
    static constexpr int kLineCount = 1104;
    // Liest Locale/LocaleData.<ext>, Abschnitt LocaleStrings, genau kLineCount Zeilen (fehlende leer).
    static std::optional<LocaleTable> load(const files::FileSystem& fs, Language l);
    static LocaleTable parse(std::string_view ini_text);
    // Ergänzung leerer Zeilen ab 1002 aus der Text-Fix-Datei (Format lineN=Text), vorhandener Text hat Vorrang.
    void apply_overlay(std::string_view overlay_text, int first_line = 1002);

    std::string_view line(int n) const;               // außerhalb des Bereichs leer (Original: ohne Prüfung)
    std::string_view line(int base, int offset) const; // = line(base + 1 + offset), locale_get_string_offset
    // Name und Beschreibung am ersten ':' (locale_split_colon_51e040).
    std::pair<std::string_view, std::string_view> split_colon(int n) const;
};

struct MissionText {
    std::string objectives, briefing, debriefing, story, time;  // je mit führendem und abschließendem '\n'
};
std::optional<MissionText> load_mission_text(const files::FileSystem& fs, std::string_view mission, Language l);
MissionText parse_mission_text(std::string_view ini_text);

}  // namespace restta::game_data
```

`engine/game_data/unit_tables.h`:

```cpp
namespace restta::game_data {

struct UnitAttributes {          // eine Zeile aus units/st_db_attr.txt
    int32_t type = -1;
    int32_t operator_ = 0, rank = 0, grade_needed = 0, experience_value = 0, num_clips = 0, num_harness_clips = 0;
    float context_sensitive_value = 0;
    int32_t unit_class = 0;
    float acc = 0, mor = 0, arm = 0, hp = 0, range = 0, psi = 0, spd = 0, str = 0, ammo = 0;
    float mass = 0, force = 0, size = 0, ru = 0, nhr = 0, nhl = 0, intel = 0, gnt = 0, ability = 0, arrival = 0;
    uint32_t relationship_mask = 0;
    std::array<int32_t, 8> relationships{};   // gelesen, im Original nicht gespeichert
};

struct UnitTables {
    static constexpr int kTypeCount = 214;
    std::array<std::optional<UnitAttributes>, kTypeCount> attributes;
    std::array<std::array<float, 51>, 48> weapon_mods{};
    std::array<int32_t, kTypeCount> weapon_mod_a{}, weapon_mod_b{};   // Ziele 0x5cd9c0, 0x5cd660 im Original
    std::array<std::array<float, 7>, 9> promotion{};                  // Zeile 0 bleibt 0
};

std::optional<std::vector<UnitAttributes>> parse_unit_attributes(std::string_view text);
bool parse_weapon_mods(std::string_view text, UnitTables& out);
bool parse_promotion(std::string_view text, UnitTables& out);
std::optional<UnitTables> load_unit_tables(const files::FileSystem& fs);

}  // namespace restta::game_data
```

`engine/game_data/platoon_file.h`:

```cpp
namespace restta::game_data {

// Auflösung der Typnamen, bereitgestellt vom Einheiten-Subsystem (Tabelle 0x58e9f0 im Original).
struct UnitTypeLookup {
    virtual ~UnitTypeLookup() = default;
    virtual std::optional<int> index_of(std::string_view name) const = 0;  // ohne Groß-/Kleinschreibung
    virtual std::string_view name_of(int index) const = 0;
};

struct SavedUnit {
    std::string name;
    uint32_t flags = 0;
    std::array<float, 7> values{};
    std::array<int32_t, 5> ints_a{};
    std::array<std::string, 7> type_names;   // nonsuit, suit, specialist, 4 x Ausrüstung; "NULL" = keiner
    std::array<int32_t, 8> ints_b{};
};

struct PlatoonFile {
    static constexpr int kSlots = 57;
    std::string save_name, lieutenant, platoon_name, current_level;
    int32_t profile = -1, insignia = -1, upgrade_points = -1;
    std::array<std::optional<SavedUnit>, kSlots> units;
    std::vector<std::string> upgrades;       // Typnamen in Dateireihenfolge
};

enum class PlatoonError { Missing, BadChecksum, NoGuid, OldFormat, MissingField, BadUnitLine, BadUpgrade };

uint32_t platoon_checksum(std::span<const uint8_t> bytes);   // Byte-Summe, mod 2^32
bool platoon_checksum_ok(std::span<const uint8_t> file);
std::variant<PlatoonFile, PlatoonError> parse_platoon(std::span<const uint8_t> file);
// Erzeugt die Datei samt \r\n und angehängter Prüfsumme; Zeitstempel wie ctime() ("Mon Nov 30 15:55:49 2026\n").
std::vector<uint8_t> write_platoon(const PlatoonFile& p, std::string_view ctime_text);

std::string_view save_slot_path(int slot);   // 0..10 -> "platoons/sg<n>.plt"
inline constexpr std::string_view kInPlayPath = "platoons/inplay.plt";
inline constexpr std::string_view kTrainingPath = "platoons/training.plt";

}  // namespace restta::game_data
```

`engine/game_data/mission_interface.h`:

```cpp
namespace restta::game_data {

struct MissionInterface {
    std::vector<std::string> bugs, excluded, visitors;                  // Typnamen
    std::vector<std::pair<std::string, int>> tech, mandatory;           // Typname, Zahl
};
MissionInterface parse_mission_interface(std::string_view ini_text);   // je Abschnitt bis zur ersten leeren Zeile

}  // namespace restta::game_data
```

`engine/config/options.h`, `settings.h`, `command_line.h`, `legacy_registry.h`:

```cpp
namespace restta::config {

struct GameOptions {                  // Inhalt des Registry-Werts "Options" (0x3c Byte), benannt
    int32_t unknown_10 = 2, unknown_14 = 1;
    int32_t sound_distance_level = 2;  // 0, 1, 2
    int32_t flag_1c = 2;
    int32_t sound_quality = 1;         // 0 = 22 kHz, 1 = 44.1 kHz, 2 = 48 kHz
    int32_t hardware_sound = 1;
    float volume_28 = 1.0f, volume_effects = 1.0f, volume_music = 0.3f, volume_speech = 0.8f;  // Zuordnung vermutet
    uint32_t unknown_38 = 0;
    static std::optional<GameOptions> from_blob(std::span<const uint8_t, 0x3c> blob);  // prüft die Kennung
    std::array<uint8_t, 0x3c> to_blob() const;
};

struct DisplaySettings { bool fullscreen = false; int width = 640, height = 480, bpp = 16; };

struct Settings {                     // eigene Datei im Spielordner, z.B. restta.ini (Name offen)
    GameOptions options;
    std::string language = "eng";
    DisplaySettings display;
    bool no_movies = false;
    bool cd_sound = false, cd_music = false, cd_video = false, cd_texture = false;
    static Settings load(const files::FileSystem& fs);       // fehlt die Datei: Standardwerte, dann Altwerte
    bool save(files::FileSystem& fs) const;
};

struct CommandLine {                  // Schalter wie game_winmain 0x401b10, aber mit Wortgrenzen
    std::optional<int> sound, sound_device, sound_latency;
    bool sound_software_only = false, non_exclusive = false, no_movies = false, debug_log = false, cbugeye = false;
    int frames = 0;                   // Testschalter der Engine (--frames N)
    static CommandLine parse(int argc, char** argv);
};

// Nur unter Windows mit Inhalt: Werte des Originals lesen (VirtualStore zuerst, dann HKLM), nie schreiben.
struct LegacyValues {
    std::optional<std::array<uint8_t, 0x3c>> options;
    std::optional<std::string> current_locale;
    std::optional<DisplaySettings> display;
    std::optional<uint32_t> cd_sound, cd_music, cd_video, cd_texture;
};
LegacyValues read_legacy_registry();   // Implementierung in platform/ (win32: Registry, sonst leer)

}  // namespace restta::config
```

Plattformteil: `platform/platform.h` bekommt eine Funktion `bool registry_read(Hive, std::string_view key, std::string_view value, std::vector<uint8_t>& out)` (Win32 über `RegOpenKeyExW` nur lesend, POSIX liefert immer false). Lesend reicht: Der Neubau schreibt seine Einstellungen nicht mehr in die Registry, damit er unter XP ohne Adminrechte und unter Linux/macOS gleich arbeitet (Entscheidung offen, siehe 7.).

### 4.3 Datenfluss

```
Start: CommandLine::parse -> Settings::load (Datei, sonst LegacyValues, sonst Standard)
     -> FileSystem: Wurzel exe_dir (Spielordner), optional CD-Wurzel nur für sound/, fmv/, Texturen
     -> LocaleTable::load(Sprache) + apply_overlay(stta-re-locale.txt) -> Oberfläche, Spiel
     -> load_unit_tables -> Einheiten-Subsystem (Typregister liefert UnitTypeLookup zurück)
Menü Spielstände: für 0..10 parse_platoon(read_all(save_slot_path(i))) -> Liste
Missionsstart: load_mission_text, parse_mission_interface, TextCache (bh_*, *_data) -> Missionen, Briefing
Missionsende: write_platoon -> write_all(kInPlayPath | kTrainingPath)
Optionsmenü: Settings::save
```

### 4.4 Abhängigkeiten

- Braucht: `core/files.h`, `core/text.h`, `core/binary.h`, `platform/` (Registry lesen), Log (`platform::log`).
- Wird gebraucht von: Oberfläche (Locale, Schrift-Pfade, `.b2d` über `Ini`), Ton (Optionen, `sounddef.txt` über `Ini`, CD-Pfade), Video (`no_movies`, Pfade), Welt (`PowFile`, `sized_payload`, `pdo_path_for`), Spiel (Einheitentabellen, Spielstand, Missionstexte, `interface.txt`, `TextCache`), Renderer (Anzeige-Einstellungen).
- OpenGL: keine Berührung. XP: nur Win32-APIs, die XP hat (`RegOpenKeyExW`, `FindFirstFileW` in `platform/`), kein `std::filesystem`.
