# KI, Wegfindung und Missionen (Spezifikation für den Neubau): Umsetzung, Tests, Pakete (4 bis 7)

Teil von [docs/engine/ki-missionen.md](../ki-missionen.md).

## 4. Vorschlag für die Umsetzung

### 4.1 Grundsätze

- Keine numerischen Nachrichten, keine Offsets: Einheiten, Wanzenlöcher und Skripte sind C++-Typen, Kommunikation über typisierte Ereignisse und Dienste.
- Parser sind reine Funktionen `Text → Struktur + Diagnosen`. Die Diagnosen tragen die Logtexte des Originals sinngemäß (gleiche Kennung in eckigen Klammern), damit `restta.log` gegen `btlog.log` verglichen werden kann.
- Eigenheiten des Originals (Präfixvergleich, ignorierte Schlüssel, `sscanf`-Fehlschläge) werden bewusst nachgebildet und mit `// ORIGINAL:` im Code und je einem Test markiert. Ein Schalter `strict_original` (Standard an) erlaubt später Korrekturen.
- Deterministisch: eigener Zufallsgenerator mit demselben LCG wie die CRT (Saat setzbar), eine Instanz je Spiel, KI und Skripte ziehen nur daraus.
- Kein Plattformcode: Dateien nur über `core/files.h`, Zeit nur über die Spieluhr der Engine. Kein OpenGL in diesem Subsystem; Debugzeichnen des Netzes geht über eine Linienschnittstelle der Grafik.

### 4.2 Module und Header

```
engine/mission/level_table.h       Leveleintrag, Kampagnenreihenfolge
engine/mission/mission_files.h     Parser: placement, interface, missiontext, Einheiten- und Bugdaten, bh_*.txt
engine/nav/nav_file.h              Parser bstarnetwork.txt (roh, verlustfrei, auch Schreiben für Rundlauf)
engine/nav/nav_mesh.h              Netz zur Laufzeit: Knoten, Kanten, Regionen, Kugelbäume, Abfragen
engine/nav/nav_search.h            Wegsuche wie fn_48b3c0, Route
engine/ai/bughole.h                Wanzenloch-Logik
engine/ai/unit_brain.h             Zielwahl und Zustandsautomaten je Einheitenart
engine/ai/formation.h              formations.txt und Formation anwenden
engine/mission/controller.h        MISSCONT-Dienste
engine/mission/script.h            Schnittstelle Missionsskript, Registrierung je Level
engine/mission/scripts/c1m1a.cpp   ... ein Skript je Level
engine/mission/campaign.h          Fortschritt, Debriefing-Punkte
engine/core/rng.h                  LCG wie MSVC-rand (gehört zur Grundlage, hier nur genutzt)
```

### 4.3 Kernschnittstellen (Skizze, keine Implementierung)

```cpp
// engine/mission/mission_files.h
namespace restta::mission {

struct Diagnostic { int line; std::string text; };  // Text wie die Logzeile des Originals

struct PlacementPlayer { std::string name; int id, a, b, c; };          // C-Zeile
struct PlacementUnit {
    std::string type_name;   // ST_UNIT_TYPE_...
    int owner_mask;          // 1 Mensch, 2 Computer
    Vec3 position, facing;
    std::string data_file;   // F-Zeile, normalisierter Pfad, leer ohne
};
struct Placement { int info[3]; std::vector<PlacementPlayer> players; std::vector<PlacementUnit> units; };
Placement parse_placement(std::string_view text, std::vector<Diagnostic>& diag);

struct UnitDataCommand { enum class Key { User, Rank, AddWeapon, /* ... */ HPScale } key; std::string value; };
std::vector<UnitDataCommand> parse_unit_data(std::string_view text, std::vector<Diagnostic>& diag);

struct BugData { int state = 0, group = 0; float group_dist_sq = 0; int aggression = 0, psi_level = 0, brain_group = -1; };
BugData parse_bug_data(std::string_view text, std::vector<Diagnostic>& diag);

enum class BugKind : uint8_t { BrainLevel0, Holland, Chameleon, Chariot, Cherrybomber, Consorts, Hopper, Larval,
                               Plasma, Rhino, RoyalWarrior, Spitbug, Tanker, Warrior, PsychoWorker };
struct BugholeMode { int count = 0; int time_ms = 0; };
struct BugholeConfig {
    BugholeMode passive, alert, special;
    std::vector<std::pair<BugKind, int>> types;   // leer = Warrior 100
    bool activated = true; int id = 0; int start_mode = 0;
    bool spawning_point = false, tanker = false, dormant = false, egg_cluster = false, erupted = false, wall = false;
    enum class Cage { None, Cage, Hopper, Training, Queen } cage = Cage::None;
    std::optional<float> threshold; std::optional<int> num_workers, centre_bugs, total_bugs;
};
BugholeConfig parse_bughole(std::string_view text, std::vector<Diagnostic>& diag);

struct MissionText { std::vector<std::string> objectives, briefing, debriefing, story, time; };
MissionText parse_mission_text(std::string_view ini);

struct LoadoutRule { bool bug = false, tech = false, mandatory = false, excluded = false, visitor = false; int tech_max = 0, mandatory_count = 0; };
std::map<std::string, LoadoutRule> parse_interface(std::string_view ini, std::vector<Diagnostic>& diag);
}

// engine/nav/nav_file.h
namespace restta::nav {
struct FileNode { uint32_t id; uint32_t flags; Vec3 pos; float radius; std::vector<std::string> objects;
                  std::optional<uint32_t> binding; std::string note; };
struct FileLink { uint32_t from, to, flags; float weight; uint32_t cost_class; };
struct NavFile { std::vector<FileNode> nodes; std::vector<FileLink> links; struct { int nodes, links, fconn; } footer; };
NavFile parse_nav_file(std::string_view text, std::vector<mission::Diagnostic>& diag);
std::string write_nav_file(const NavFile&);   // Format wie 0x48c5d0, für Rundlauftests
inline uint8_t node_type(uint32_t flags) { return (flags >> 16) & 0xff; }
}

// engine/nav/nav_mesh.h, nav_search.h
namespace restta::nav {
using NodeId = uint32_t; using RegionId = uint32_t;
class NavMesh {
public:
    static std::unique_ptr<NavMesh> build(const NavFile&, const WorldObjects& objects, std::vector<mission::Diagnostic>&);
    std::optional<RegionId> region_at(Vec2 p) const;               // wie 0x488dc0
    std::optional<NodeId> find_by_note(std::string_view note) const;
    void for_each_node_of_type(uint8_t type, const std::function<void(NodeId)>&) const;
    void set_link_blocked(NodeId a, NodeId b, bool blocked);        // Kantenbit 2
    void set_node_flag31(std::string_view note, bool on);
    NodeId add_dynamic_object(Vec3 pos, float radius, std::string_view name);  // wie net_object_add_489930
    Vec3 closest_point_on_portal(RegionId from, RegionId to, Vec3 p, float shrink) const;
};
struct PathQuery { Vec3 from, to; RegionId start, goal; uint32_t max_cost_class; float min_width; };
struct Path { std::vector<RegionId> regions; };
std::optional<Path> find_path(const NavMesh&, const PathQuery&);   // Ablauf wie fn_48b3c0, Manhattan-h

class RouteFollower {   // wie 0x49d030 / 0x49d180, liefert nur Steuerziele
public:
    struct Params { float waypoint_radius, arrive_radius, brake_distance; int look_ahead; };
    struct Step { Vec3 steer_target; bool arrived; };
    Step update(const NavMesh&, const Path&, Vec3 position, const LineOfSight& los);
};
}

// engine/ai/bughole.h
namespace restta::ai {
class Bughole {
public:
    Bughole(const BugholeConfig&, const mission::LevelEntry&, nav::NodeId node, Vec3 pos);
    void on_player_near(bool near);                     // Auslöser für Moduswechsel (Regeln offen, 3.3)
    void tick(GameTime now, Rng&, SpawnSink& out);      // SpawnSink: Bug-Typ und Position an das Einheitensystem
    void destroy();
};
}

// engine/ai/unit_brain.h
namespace restta::ai {
struct Perception { std::span<const UnitRef> visible; };
class UnitBrain {          // eine Ableitung je Verhalten: Trooper, Bug, Gehirn, Hopper, ...
public:
    virtual ~UnitBrain() = default;
    virtual void think(UnitView self, const Perception&, AiContext& ctx, CommandSink& cmds) = 0;
};
UnitRef pick_target(UnitView self, const Perception&, const TargetRules&);   // wie 0x423260
}

// engine/mission/script.h, controller.h
namespace restta::mission {
enum class Outcome { Running, Success, Failure };
class MissionController {   // Dienste für Skripte, ersetzt MISSCONT
public:
    UnitRef find_unit_by_label(std::string_view label);
    std::vector<UnitRef> units_of_type(UnitTypeId type, Owner owner);
    UnitRef spawn(UnitTypeId type, Owner owner, Vec3 pos, Vec3 facing);
    void set_objective(int index); int objective() const;
    void lock_retrieval_zone(std::string_view note); void unlock_retrieval_zone(std::string_view note);
    int count_strike_team_in_zone(std::string_view note) const;
    TimerId start_timer(int ms); void cancel_timer(TimerId);
    void play_dialogue(DialogueId); void start_sequence(SequenceId); void show_event_icon(Vec3 pos, IconKind);
    nav::NavMesh& nav();
    void finish(Outcome);
};
struct MissionEvent { enum class Kind { UnitKilled, BugholeDestroyed, TimerExpired, DialogueFinished, SequenceEnded,
                                        LieutenantCallsRetrieval, TacticalTimerExpired, UnitEnteredZone, PlayerInput } kind;
                      UnitRef unit; int value; };
class MissionScript {
public:
    virtual ~MissionScript() = default;
    virtual void create(MissionController&) {}
    virtual void begin(MissionController&) {}
    virtual void on_event(MissionController&, const MissionEvent&) {}
    virtual void tick(MissionController&, GameTime dt) {}
    virtual void halt(MissionController&) {}
};
using ScriptFactory = std::unique_ptr<MissionScript> (*)();
void register_script(int level_class_id, ScriptFactory);    // Kennung = LevelEntry::class_id
}

// engine/mission/campaign.h
namespace restta::mission {
const LevelEntry* level_by_name(std::string_view name);   // ohne Groß-/Kleinschreibung, wie 0x4f0380
const LevelEntry* next_level(const LevelEntry&);          // nullptr nach ENDGAME (Original prüft nicht)
int debriefing_points(const StrikeTeamResult&);           // wie 0x4b18f0
}
```

### 4.4 Datenfluss beim Missionsstart

1. Spielstand (`.plt`, Nachbar) liefert `CurrentLevel` → `campaign::level_by_name` → `LevelEntry` (aus der Leveltabelle, siehe offene Frage 1).
2. `nav_file` liest `missions/<m>/bstarnetwork.txt` → `NavMesh::build` mit den Weltobjekten (für `F`-Zeilen braucht es die geladene Welt, Nachbar Welt).
3. `parse_placement` → Einheitensystem legt Einheiten an; Datendateien → `parse_unit_data` (Trooper) oder `parse_bug_data` (Bugs) → Einheitenwerte bzw. `UnitBrain`-Parameter.
4. Typ-9-Knoten → `Bughole` mit `parse_bughole(bh_<Notiz>.txt)`; Uber-Löcher nach Notiz `"%d %d %d"` mit dem Spiel-Rng.
5. `MissionController` legt Strike-Team aus dem Zug an, prüft RZone/RWall, registriert Features.
6. `register_script`-Tabelle → Skript der Level-Klasse → `create`, `begin`.
7. Je Spieltakt: Wahrnehmung → `UnitBrain::think` → Befehle an das Einheitensystem; `Bughole::tick`; Skript `tick` und Ereignisse; bei `finish` Übergang ins Debriefing (Oberfläche) mit `campaign`.

### 4.5 Abhängigkeiten

| Benötigt von | Was |
|---|---|
| Grundlage | `core/files.h` (Pfadnormalisierung 2.1), Log, Mathematik (`Vec2/Vec3`, Quaternion), Rng, Spieluhr |
| Locale | Sprachendung für `missiontext`, Texte der Ziele |
| Einheiten | Typtabelle `ST_UNIT_TYPE_*` (214 Typen, Index wie `0x49b890`), Einheit anlegen, Befehle, Tod, Sicht |
| Welt | Weltobjekte nach Namen (`F`-Zeilen), Geländehöhe, Strahltests (`LineOfSight`) |
| Oberfläche, Ton, Sequenzen | Dialoge, Ereignissymbole, Briefing/Debriefing-Bildschirme |

OpenGL 2.1 und XP betreffen das Subsystem nur indirekt: keine Threads nötig, kein C++-Feature, das die XP-Laufzeit nicht hat (`std::filesystem` meiden, Dateien über die Engine-Schicht), Speicherbedarf gering (größtes Netz 2509 Knoten).

## 5. Testideen

### 5.1 Ohne Spiel (Tests in `engine/tests/`, Daten aus `RESTTA_DATA`, sonst übersprungen)

- Wegnetz: alle 25 Dateien parsen; Anzahl `N`-, `L`- und `F`-Zeilen stimmt je Datei mit der Fußzeile `Nodes/Links/FConnections` überein (Summen 30 808 / 77 780 / 1 482, am 30.11. mit Textwerkzeugen geprüft); jede Kante steht unter beiden Knoten; Typverteilung wie in 2.2. Rundlauf: `write_nav_file(parse(x))` ergibt dieselben Werte (Gleitkommatext mit `%f`).
- Netzaufbau: jede Region hat höchstens 40 Ecken, keine Fehlerzeilen `N%x,L(...)`/`GEx` (oder genau die, die das Original loggt, siehe 5.3); jede Kante ist in beiden Richtungen vorhanden.
- Wegsuche: kleine Netze von Hand (Gitter, gesperrte Kante, zu schmaler Knoten, Kostenklasse) mit erwartetem Pfad; Eigenheit Manhattan-h als eigener Test (Fall, in dem der Pfad nicht kürzest ist).
- Platzierung: 23 Dateien, 977 `P`-Zeilen, 112 `F`-Zeilen, alle Typnamen in der Typtabelle; `A`-Zeile ergibt Fehler; übergangene Typen werden gemeldet.
- Datendateien: alle 69 übrigen `.txt` parsen, kein `Invalid command`; `label=` klein geschrieben wird erkannt; `AddWeapon` ohne Wirkung.
- Wanzenlöcher: alle 238 `bh_*.txt`; Tests für `startmode 2` ohne `=` (keine Wirkung), `bug_type = larva` (übergangen), Datei ohne `bug_type` (Warrior 100), `bh_sample.txt` (nur Logzeilen).
- Bugdaten: `group_dist = 10` ergibt `group = 10` (Original-Eigenheit).
- `missiontext`: 25 `.eng`, 24 `.ger`, je fünf Abschnitte; `interface.txt`: 24 Dateien, jeder Typname bekannt.
- Leveltabelle: 25 Einträge, Reihenfolge, jede Klassen-ID 5..29 genau einmal (Training 5, 8, 6, 7), `next_level` von `C1M1C` ist `C1M2`, von `ENDGAME` nullptr.
- Formationen: 9 Abschnitte, `Count` gleich Anzahl der `Offset`-Indizes, Indizes lückenlos.
- Rng: erste Werte nach `srand(1)` gleich MSVC-`rand` (41, 18467, 6334, ...).
- C1M1A-Zielfolge als reine Tabelle (`next_objective`, `failed_objective`) testen.

### 5.2 Nur im Spiel

- Training C1M1A bis C1M1C komplett, Zielwechsel und Fehlversuche.
- Wanzenloch-Modi, Spawnzeiten, Höchstzahlen; Bugs laufen um Hindernisse und durch Portale; gesperrte Brücken (C2M6, C1M7).
- Rückholung: Zone sperren/öffnen, Zählen der Trooper in der Zone, Sieg.

### 5.3 Vergleich mit dem Original

- Das Original loggt viel nach `btlog.log` (`[BUGHOLE] ...`, `MISSCONT: Creating Unit ...`, `C1M3: Plasma bug killed ID=%d (%d left)`, `Opening mission text file`). Der Neubau schreibt dieselben Ereignisse als eigene Zeilen gleicher Kennung; ein Werkzeug vergleicht beide Logs nach Ereignisart und Reihenfolge, nicht nach Zeitstempel.
- Saat festsetzen: Im Hook-Build (Haupt-Checkout, `STTA_RE_*`-Schalter) `srand` auf einen festen Wert setzen, im Neubau dieselbe Saat. Ohne das sind Spawnorte und Uber-Löcher nicht vergleichbar.
- Wegsuche gegen das Original: Im Hook-Build Start, Ziel und Ergebnis von `fn_48b3c0` loggen (nur dort, nicht im Neubau) und dieselben Anfragen offline gegen `find_path` laufen lassen. Unterschiede durch 24-Bit-x87 mit Toleranz bewerten.
- Grenzen: Millisekunden-Zeitgeber gegen Bildtakt (Zeitpunkte verschieben sich um bis zu ein Bild), x87-Genauigkeit, Saat.

## 6. Arbeitspakete für parallele Bau-Agents

Jedes Paket baut gegen die Header aus 4.3, liefert Tests mit und braucht keine anderen Pakete außer der Grundlage (Dateischicht, Log, Mathematik, Rng). Skripte (P10ff.) brauchen P8.

| Nr | Titel | Umfang | Größe | Abnahme |
|---|---|---|---|---|
| P1 | Wegnetz-Datei | `nav_file.h/.cpp`: Parser und Schreiber, Zeilenarten 2.2, Diagnosen | M | Alle 25 Dateien: Zähler gleich Fußzeile, Summe 30 808 Knoten, Rundlauf ohne Wertunterschied, Tests grün |
| P2 | Navigationsnetz | `nav_mesh.h/.cpp`: Regionen (Randverfolgung wie `0x48a830`), Portale (`0x48a240`), Kugelbäume, `region_at`, Notizsuche, Kanten sperren, dynamische Objekte. Vorher `0x48a240` und `0x48a830` im Referenz-Build lesen | L | Für alle 25 Netze: Bau ohne Absturz, Fehlerzeilen gezählt und gemeldet, jeder Typ-0-Knoten liegt in genau einer Region, Testnetze von Hand grün |
| P3 | Wegsuche und Route | `nav_search.h/.cpp`: `find_path` wie `fn_48b3c0` (Kosten, Manhattan-h, Filter, Suchzähler), `RouteFollower` wie `0x49d030`/`0x49d180` | M | Handnetze inkl. Manhattan-Eigenheit, Pfade auf allen 25 Netzen zwischen zufälligen Regionen (feste Saat) ohne Endlosschleife unter 5 ms je Suche auf dem Build-Rechner |
| P4 | Missionsdateien | `mission_files.h/.cpp`: placement, Einheitendaten (PLParser), Bugdaten, missiontext, interface; Eigenheiten aus 2.4, 2.5, 2.7, 2.8 | M | Alle Dateien der Installation ohne unerwartete Diagnose, Eigenheiten je ein Test, Zählungen aus 2.1/2.3 |
| P5 | Wanzenloch-Datei und -Logik | `parse_bughole` (2.6) und `Bughole` (3.3); vorher `entry_b5_message_439d20` und `0x43c3a0` lesen und die Modusregeln hier nachtragen | L | 238 Dateien geparst, Eigenheiten getestet; simulierte Spawnfolge mit fester Saat deterministisch; Modusregeln mit Adressen in dieser Doku ergänzt |
| P6 | Leveltabelle und Kampagne | `level_table.h`, `campaign.h`: 25 Einträge (Felder 2.9), Suche, `next_level`, Debriefing-Punkte (`0x4b18f0`, Schwellen `0x56d3c0`) | M | Tests aus 5.1; Punkteformel gegen 3 handgerechnete Fälle aus dem Referenz-Build |
| P7 | Formationen | Parser `formations.txt`, `formation_apply` wie `0x492390` (Sortierung, Drehung, 24 Plätze) | S | 9 Formationen geladen, Zielpunkte für 5 Trooper und eine Blickrichtung gleich handgerechnetem Ergebnis |
| P8 | Missionssteuerung | `controller.h/.cpp`, `script.h`, Registrierung je Klassen-ID, Ereignisse, Zeitgeber, Rückholzonen (RZone/RWall/RDoor, `0x4f29c0`, `0x4f3180`, `0x4f3290`, `0x4f3470`), Uber-Löcher (`0x4f1330`), Strike-Team-Plätze | L | Testskript mit Attrappen-Einheiten: Zone sperren/öffnen, Zählung, Zeitgeber, `finish(Success)`; Uber-Loch-Notizen aller Netze geparst |
| P9 | Einheiten-KI Grundgerüst | `unit_brain.h`, `pick_target` wie `0x423260`, Bug-Automat (`0x4361e0`, `0x438e40`), Wegpunkte, Patrouille, Hinterhalt; vorher die Automaten im Referenz-Build lesen | XL | Simulation ohne Grafik: Bug findet Trooper in Reichweite, läuft über `RouteFollower` hin, greift an; Hinterhalt startet spätestens nach 20 s |
| P10 | Skript C1M1A | Training Physical Fitness (Klasse 5): Zielfolge (3.5), Käfig, Worker-Respawn, Fehlversuche; Handler `0x4e6b20` und Hilfen `0x4e7ab0` bis `0x4e8d70` lesen | L | Mit Controller-Attrappe und vorgegebener Ereignisfolge: Zielfolge und Logzeilen gleich einem aufgezeichneten `btlog.log` des Originals (Trainingslauf). Spielbarkeit (Meilenstein 6) erst bei der Integration |
| P11 | Skript C1M1D | Formations Drill (Klasse 8, Handler `0x4eb210`, `c1m1d_*`) | L | wie P10 mit eigener Aufzeichnung |
| P12 | Skript C1M1B | Weapon Proficiency (Klasse 6, Handler `0x4e8df0`) | L | wie P10 |
| P13 | Skript C1M1C | Simulate Combat (Klasse 7, Handler `0x4e9b10`) | L | wie P10 |
| P14 bis P34 | je ein Skript: C1M2 bis C1M7, C2M1 bis C2M7, C3M1 bis C3M7, ENDGAME (21 Pakete) | je Level: naked asm im Referenz-Build lesen (`text_w24_*`, `text_4b` bis `text_4e`), Ablauf in `MissionScript` übertragen | L bis XL je Skript | Mit Controller-Attrappe: Sieg- und mindestens ein Niederlagepfad laufen durch, alle `C?M?:`-Logereignisse des Originals für diese Mission werden erzeugt; Spielbarkeit bei der Integration |

### C1M1A-Skriptmarken

- `mouse_look` (Nvidia, `0x481270` und `0x4e8480`): Die Eingabe meldet `CameraRotated`. Das Skript nimmt das Ereignis
  nur bei aktiver Mausblickprüfung an und löscht diese nach dem Auswerten oder bei `NoLook`. Die zusätzliche
  Skriptmarke hatte keinen Leser und wurde entfernt. Der Test `C1M1A GetRMBEvent` prüft die Annahme der Ereignisse.
- `poptarget_242` (Nvidia, `0x4e81b0` und `0x4e8bc0`): Der bestehende Leser `WeaponSystem::PopTick` skaliert die
  Gesundheit der Ziele. Sender und Leser verwenden dieselbe Konstante aus `game/pop_signals.h`. Die Tests prüfen
  den Versand für Rot und Blau sowie aktuelle und maximale Gesundheit nach der Verarbeitung.

### C1M2 (RST-8004)

- `c1m2_instance` (Nvidia, `0x4b1a30`, `0x54aa40`, `0x54ad00`): Die Instanzsuche läuft nach Klassen- oder
  Instanzname. Die Engine setzt und löscht `world::kInstanceHidden` direkt. Die entfernte Marke wurde nur ohne
  geladene Welt gesendet. `C1M2 hides and reveals map objects through world flags` prüft beide Wechsel.
- `c1m2_ambient` (Nvidia, `0x4b1a30`, Nachricht 8, Zustand 4): Überflüge, Leuchtkörper und Luftexplosionen gehören
  zur Darstellung. Das Skript spielt den Explosionston getrennt ab. Die visuellen Signale haben keinen Leser,
  siehe [offene Missionseffekte](../../release-gaps.md#mission-effects-still-missing).

### C1M3 (RST-8005, Nvidia)

- `c1m3_place` (`0x4b4490`, Nachricht `0x24b`): Das Skript setzt bis zu 18 Soldaten in Listenreihenfolge auf
  `Trooper01` bis `Trooper18` der Startsequenz. Der Abspieler liest für `SequencePlace` die Lage und die gedrehte
  Y-Achse als Blickrichtung. Die Einheit bleibt frei. Der Test `C1M3 places the team once` vertauscht die Einträge
  in der Datei und bewegt den Leutnant anschließend vom Platz weg.
- `c1m3_obstacle` (`0x4b4490`, `0x489930`): Nur Feuer 3 und 4 bekommen je eine Hinderniskugel mit 3 m Radius.
  `C1M3 only fires three and four repel walkers` prüft den Schub an allen vier Stellen über `obstacle_repel`.
- `c1m3_join` (`0x4b2fe0`, Nachricht `0x927`, `0x4f1fa0`): Beim Aufwachen setzt das Skript `UnitStrikeTeam`.
  `StrikeSlots::place_homeless` vergibt damit bereits den ersten freien Platz der passenden Gruppe. Die zusätzliche
  Marke entfällt. Der HUD-Test `ingame Plätze für Geweckte` prüft beide Gruppen.
- `c1m3_icon` (`0x4b4270`, `0x4b43c0`), `c1m3_fire` (`0x4b4ae0`, `0x4b4bc0`) und `c1m3_ambient` (`0x4b4f60`)
  bleiben für den Renderer offen. Die [fehlenden Missionseffekte](../../release-gaps.md#mission-effects-still-missing)
  beschreiben die Weltsymbole, das flackernde Licht und die Effekte am Himmel.

### C1M6 and C1M7 (RST-8006, Nvidia)

- `c1m6_fortwalls` (`0x4e3430`, `0x4e3d70`) clears both grid bits on human type 0x41 at creation and restores
  them after Owen dies or his timer expires. The engine uses the inverse switches `UnitNoAvoid` and `UnitPassable`.
  Walls have no mover. Grid searches (`0x4a6e40`) for mines, airstrikes and micro rockets read the current bits.
- `c1m6_sound` (`0x4e35f0`) closes the streams at SS3 (`0x4f5230`) and plays sample 0x9f through the dialogue
  channel (`0x4f4c30`) only from state 5. States 6 to 8 omit this sequence music. The positional sample
  0x9e starts nine seconds after S3 ends and stops at SS4 (`0x4f4c70`).
- `c1m7_stop_sound` (`0x4cffb0`, `0x4d1470`) stops DeSilva's beacon at rescue or teardown. Both missions keep
  one beacon channel in `MissionAudio`. The test `MissionAudio sequence sample` checks the mixer without a device.
- `c1m7_unit_flags` (`0x4d1bb0`) wakes Zim and the five troopers at SS7, clears strike team membership
  (0x10000000) and clears selection and camera membership (both bit 23 in the original, `0x495fb8`, `0x47a860`).
- `c1m7_flare` (`0x4d2330`) still needs a radial light. The model and particles (`0x4d29d0`) already have
  separate paths. See [missing mission effects](../../release-gaps.md#mission-effects-still-missing).

### Scripted units and collision (RST-8007, RST-7970, Nvidia)

The addresses below refer to StarshipTroopers.exe. Clearing bit `0x400000` at unit offset `+0x18`
sets `UnitPassable` in the engine. A passable unit cannot push a neighbour. Setting the bit
restores collision independently of selection or script control.

| Place | Address | Original bit | Engine |
|---|---|---|---|
| Shared, `ChapterScript::join_team` | `0x4be785`, `0x4bef95`, `0x4bf393`, `0x4ba745`, `0x4ba805` | Set on joining | Clear `UnitPassable` |
| Shared, `make_extra` | `0x503ace`, `0x50afc9` | Clear for new Terran extras and the temporary Peatree | Set `UnitPassable` until removal |
| Shared, C2M3Terran first actor | `0x5038e4`, `0x50395c` | Clear on creation, set at sequence end | Make the first actor passable for this class only |
| C1M1A, enable Reid | `0x4e880e` | Clear | Set `UnitPassable` |
| C1M1D, find Reid | `0x4ec420` | Clear | Set `UnitPassable` |
| C1M1D, enable Reid | `0x4ecb3e` | Clear again | Set `UnitPassable` again |
| C1M2, both trooper groups | `0x4b2f2f` | Clear at spawn | Spawn passable |
| C1M2, SS2 and SS2A | `0x4b279f`, `0x4b284f` | Set for group A and B respectively | Clear `UnitPassable` for the alerted group |
| C1M3, six wounded troopers | `0x4b415b`, `0x4b3639` | Clear at spawn, set on wake (0x927) | Passable until rescued |
| C1M4, parked trucks | `0x4b5761`, `0x4b5dc1` | Clear when parked, set when driving | matches, `set_truck_parked` switches between Object (excluded by `movable`) and Vehicle |
| C1M4, wreck | `0x4b60a2` | Clear | matches, hidden wrecks cannot push |
| C1M4, pickup | `0x4b635c` | Clear before removal | matches, trucks removed |
| C1M5, engineers and family | `0x4b7dc0` | Clear | matches, `kActorFlags` already includes `UnitPassable` |
| C1M6, fort walls | `0x4e3430`, `0x4e3d70` | Toggle with the gate | matches, `fortwalls` switches `UnitPassable` |
| C1M7, enable Zim and Sigma 5 | `0x4d1c2f`, `0x4d1cbe` | Clear for Zim and five troopers | Set `UnitPassable` when they start moving |
| C2M1, Bishop at spawn | `0x4ce925` | Clear | Include `UnitPassable` in `kBishopOutOfTeam` |
| C2M1, disembark | `0x4cd921` | Set before the move order | Restore collision before the six-second timer |
| C2M1, join | `0x4ce952` | Set again | Clear `kBishopOutOfTeam` |
| C2M1, leave at SS3 | `0x4cc606` | Clear | Set `kBishopOutOfTeam` |
| C2M1, return at SS3 | `0x4cc872` | Set | Clear `kBishopOutOfTeam` |
| C2M1, door walls | `0x4cdb80`, `0x4cc042`, `0x4cd14d`, `0x4cc6dc`, `0x4cd314` | Clear while inactive, set when targetable | Include `UnitPassable` in `kWallOff` |
| C2M2, four oil workers | `0x4c4e20` | Clear at spawn | Include `UnitPassable` in `kBusy` |
| C2M2, OILW1 or FEN | `0x4c3b34`, `0x4c3cae` | Set on either path | Restore collision, keep scripted orders |
| C2M2, start repair | `0x4c460f` | Clear | Set `kBusy` on the engineer |
| C2M2, finish repair | `0x4c4437` | Set | Clear `kBusy` |
| C3M1, sleeping zombies | `0x493192` | Both zombie stats files clear the bit with `AndFlagsC` on placement | Set `UnitPassable` at creation |
| C3M1, Peatree sequence ends | `0x4d4cd8` | Set for types 135 through 138 | Clear `UnitPassable` when waking survivors |
| C3M1, temporary Peatree | `0x50afc9` | Clear | matches, shared sequence extra |
| C3M2, island checks | `0x4d6fda`, `0x4d6ff7` | Read only | matches, no script toggle |
| C3M3, technicians | `0x4da17c`, `0x4daaa5` | Clear at spawn, set individually before movement | Set `UnitPassable` until each gets an order |
| C3M3, students | `0x4da288`, `0x4dab7d`, `0x4dad46` | Clear at spawn and SS7, only avoidance returns on the walk to the truck | Keep students passable through boarding |
| C3M3, student truck | `0x4da32c`, `0x4dc5e6`, `0x4dc5c7` | Clear at spawn and with user control off, set with control on | The truck is a vehicle. Set `UnitPassable` until player control and again when disabled |
| C3M3, Cheng at SS1 and Terran wake | `0x4db755`, `0x4d8309` | Set | Clear `UnitPassable` on release or wake |
| C3M4, Cheng aboard and disembarking | `0x4de2b0`, `0x4df3e0` | No direct change | matches, `kAboard` hides Cheng and keeps him out of separation |
| C3M4, Terran wake and Cheng at SS5 | `0x4dd4f9`, `0x4dfd58` | Set | Clear `UnitPassable` on wake, which triggers SS5 for Cheng |
| C3M4, repair crew | `0x4dfbe0`, `0x4df99f`, `0x4dd242`, `0x4df9df` | Clear at the assigned repair node, set on reassignment after 15 s | Toggle `UnitPassable` only for the assigned engineer, picking a random starting slot for reassignment |
| C3M4, victorious consort on retry | `0x4dffdf`, `0x4dd359`, `0x4e0022` | Clear, set again after more than 10 s | Make the surviving victor passable during that interval |
| C3M5, scripted consort and attack | `0x4e18a0`, `0x4e14e7`, `0x4e23d0` | Neither changes the bit | matches, `UnitScripted` alone leaves collision intact |
| C3M5, consort on retry | `0x4e2359`, `0x4e0995`, `0x4e239c` | Clear, set again after more than 10 s | Same interval for the surviving leader |
| C3M5, Cheng on landing and Terran wake | `0x4e2272`, `0x4e0bef` | Set | Clear `UnitPassable` on landing or wake |
| C3M6, twelve base soldiers | `0x4e4f8f` | Set at spawn | matches, scripted soldiers still push |
| C3M7, mission and queen | `0x4e5600`, `0x4e63c0`, `0x4e6790` | No script write to this bit | matches, no toggle |
| Bug target search | `0x435830`, `0x4a6f5d`, `0x423260` | Yes, the normal search skips units with the bit clear | Hole influence already skips them. Bug target selection still needs the [rule](../../release-gaps.md#mission-effects-still-missing) |

Both grid searches in `0x435830` request this bit (`0x4358c7`, `0x43590f`). The grid rejects a candidate
without a matching bit at `0x4a6f5d`. The nearest-target search reads the sight list at `+0xf0/+0xf4`.
For observers with type bit `0x200000`, `0x4975bf` shifts it into the default inclusion mask
`0x400000` at `+0x38`. The unit manager builds the list with that mask (`0x498101`, `0x497a7e`).
This establishes how new targets are found, not when an existing attack ends.

### Scripted units and collision, C2M3 to C2M7 (RST-8010, Nvidia)

Same bit as above. "matches" means the engine already did what the original does, "changed" names the new
behaviour. Places without an address leave the bit alone in the original: neither the mission functions nor
the masks they keep in registers clear it there.

| Place | Address | Original bit | Engine |
|---|---|---|---|
| C2M3, Bishop at spawn | `0x4bd76f` | Set | matches, never passable |
| C2M3, `take_over` of the soldier at SS4 | none | Unchanged | matches, not passable |
| C2M3, `hand_back` of that soldier after 9 s | `0x4bb828` | Set | matches, never cleared before |
| C2M3, Bishop alone from SS7 | `0x4bc04c` | Clear | changed: `UnitPassable` |
| C2M3, Bishop back at SS7C | `0x4bc2aa` | Set | changed: clear `UnitPassable` |
| C2M4, engineer starts the repair at SS3 (`kBusy`) | `0x4c6e81` | Clear | changed: `UnitPassable` |
| C2M4, repair complete | `0x4c6df5` | Set | changed: clear `UnitPassable` |
| C2M4, settlers, Munroe and camera men at spawn (`kWaiting`) | `0x4c8c28` (settlers) | Unchanged | matches |
| C2M4, settler released towards Munroe | `0x4c8e51` | Clear, never set again | changed: `UnitPassable` |
| C2M4, settler released between pad and house | `0x4c8df5` | Unchanged | matches |
| C2M4, settler arrives (`farm_arrivals`) | `0x4c902a` | Unchanged | matches |
| C2M4, camera crew joins the strike team | `0x4c9db6`, `0x4c9e02` | Set | matches, never cleared before |
| C2M5, Bishop, Nixon and four troopers at spawn (`kNotYet`) | `0x4bf7d3` | Clear | changed: spawn with `UnitPassable` |
| C2M5, Schmidt and the volunteer figure at spawn | `0x4bf86b`, `0x4bf8dd` | Clear, never set again | changed: spawn with `UnitPassable` |
| C2M5, the group joins the team | `0x4be785` | Set | matches, `join_team` clears it |
| C2M5, Bishop goes into the lab at SS5 | `0x4bed5b` | Clear | changed: `UnitPassable` |
| C2M5, volunteer goes into the lab | `0x4bedfe` | Clear | changed: `UnitPassable` |
| C2M5, Bishop back in the team (`bishop_back`) | `0x4bef95`, `0x4bf393`, `0x4bfd9e` | Set | matches, `join_team` clears it |
| C2M6, Bishop, Chaplin and Kursov at spawn (`kNotYet`) | none | Unchanged | matches, not passable |
| C2M6, they join the team | `0x4ba745`, `0x4ba7a5`, `0x4ba805` | Set | matches |
| C2M7, Bishop at spawn (`kBusy`) | none | Unchanged | matches, not passable |
| C2M7, scientists at spawn (`kBusy`) | `0x4c26c1` | Set | matches |
| C2M7, pens open | `0x4c0ea4` | Set | matches |
| C2M7, boat called, scientists wait for it (`boat_in`) | `0x4c2b93` | Clear | changed: `UnitPassable` |
| C2M7, boat landed, scientists walk to it | `0x4c2014` | Set | changed: clear `UnitPassable` |

## 7. Offene Fragen

1. **Leveltabelle und andere Daten aus der Exe**: Die 25 Leveleinträge (Welt- und Wanzenlochparameter), die Schlüsseltabellen und die Typtabelle stehen nur in der Exe. Schlüsselwörter sind Formatsyntax und gehören in den Code. Die Zahlenwerte der Level sind Spielinhalt: von Hand in eine eigene Datei übertragen (Regel "keine Inhalte des Spiels nachbilden") oder zur Laufzeit aus der vorhandenen Exe lesen (Offsets je Stand verschieden, `nvidia`/`1.1`/`1.0`, Ordner ohne Exe möglich)? Entscheidung.
2. Bedeutung der Knotentypen 5, 6, 8, 10..14, 32 und der Schalterbits 25..27; Kantenbit 8 (Wert 256).
3. Moduswechsel der Wanzenlöcher (passiv, alarmiert, speziell) und Zählung `totalbugs`/`centrebugs`: Regeln stehen nur im naked asm von `entry_b5_message_439d20`.
4. Wie werden die Missionsklassen 9..0xc, 0xe..0x19 registriert (nicht über das geprüfte `table_entry_init`-Muster)? Wo und wann schaltet das normale Spiel Level frei (die Debug-Auswahl prüft nur die Registrierung)?
5. Bedingung `table_58cd38_entry(...)+4 == 0` vor dem Anlegen des Skripts: Spielmodus oder etwas anderes?
6. Original-Eigenheiten (`group_dist` → `group`, `larva`, `startmode` ohne `=`): im Spiel bestätigen, dann entscheiden, ob der Neubau sie dauerhaft behält.
7. `missiontext`: Bedeutung von `^n` und der Zeile `.`; Verhalten ohne `.ger` (ENDGAME im deutschen Spiel).
8. Saat für Vergleichsläufe: Darf der Hook-Build im Haupt-Checkout einen Schalter für eine feste `srand`-Saat bekommen?
9. `F`-Zeilen der Platzierung nennen Dateien mit anderer Schreibung als auf der Platte; gibt es Verweise auf fehlende Dateien (dann Logzeile `Could not open placed unit`)? Prüfung gehört in P4.
10. Felder `+0x18` bis `+0xa8` der Leveltabelle gehören zur Welt; welches Subsystem besitzt den `LevelEntry` (hier oder Welt)?
