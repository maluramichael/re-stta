// Missionsskript und Missionssteuerung als Schnittstellen (docs/engine/ki-missionen.md 3.5, Arbeitspakete K P8, P10;
// Vorbereitung Welle 6, architektur.md 7).
//
// Eingefroren seit der Vorbereitung von Welle 6. Nur Header (abstrakte Klassen und Daten):
// - MissionScript: je Level eine Klasse (Kennung = Leveltabelle +0x00, script_class; im Original table_entry_init mit
//   Handler, z.B. Klasse 5 = C1M1A c1m1a_message_4e6b20 0x4e6b20, Daten 0x90 Byte). Umsetzung je Level unter
//   mission/scripts/ (Paket w6-missionsskript, zuerst C1M1A).
// - ScriptHost: Dienste der Missionssteuerung (MISSCONT) für Skripte. Umsetzung mission::MissionController
//   (mission/controller.h, Paket w6-missionsskript); Ton, Sprechköpfe, HUD-Zeile und Kamera reicht die Steuerung über
//   Einhänger an die Engine weiter (Integration).
// - MissionStatus: was HUD und Debug-Schnittstelle vom Stand des Einsatzes zeigen (reine Daten).
//
// Lebenslauf im Original (ki-missionen.md 3.5, Logzeilen von C1M1A): Create ("C1M1A: Create" 0x57aef8, danach
// create_in_game_units, find_special_units, init_event_icons), je Bild Nachricht 8 mit Zeitzählern und dem Zustand
// des Skripts (c1m1a_update_4e7680), Ereignisse als Nachrichten (Einheit tot, Dialog fertig, HUD-Knopf), Ende über
// 0x924 an den Einsatz (fn_4e7bd0 Ereignis 0x80000000: "C1M1A: Mission completed" 0x57af88, 0x924 mit 1), Destroy.
#pragma once

#include "core/math.h"
#include "core/random.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/level_table.h"
#include "mission/mission_task.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace restta::nav {
class NavMesh;
}
namespace restta::world {
class World;
}

namespace restta::mission {

// Sprechkopf-Dialog (STTH_DEF, 6 x int32 = 24 Byte je Eintrag in der Exe; C1M1A ab 0x57a728 je SS-Sequenz ein
// Eintrag, z.B. {0xe, 0x41, 0x38c, -1, -1, 0}). Bedeutung der Felder vermutet, belegt vom Paket w6-missionsskript
// (Tabelle) bzw. w6-ton-einsatz (Abspielen): head = Sprechkopf (Bild), speech = Ton in der Sprachtabelle 0x5a3398,
// text_line = Locale-Zeile des Untertitels.
struct DialogueDef {
    int32_t head = -1;        // +0x00
    int32_t speech = -1;      // +0x04
    int32_t text_line = -1;   // +0x08
    int32_t unknown_0c = -1;  // +0x0c
    int32_t unknown_10 = -1;  // +0x10
    int32_t unknown_14 = 0;   // +0x14
};

// Platz einer Einheit im Strike-Team 0..20 (Zugplatz +0x1f4 + 4 · Platz, misscont_create_units_4f00e0), -1 ohne.
// Ergänzung der Integration Welle 7 (additiv): mission/units.cpp setzt Unit::platoon_slot auf den Platz in der
// .plt-Datei (36..56, kStrikeTeamFirstSlot), game/units/unit.h nennt 0..20; die Skripte zählen die Plätze ab 0.
inline int strike_team_place(const game::units::Unit& u) {
    if (u.platoon_slot < 0) return -1;
    return u.platoon_slot >= 36 ? u.platoon_slot - 36 : u.platoon_slot;
}

// Marken in GameEvent::text für EventKind::ScriptSignal (Ergänzung w6-missionsskript, additiv). Für Nachrichten des
// Originals, die im Ereignissatz von game/events.h kein eigenes Gegenstück haben; Einzelheiten in mission/controller.h.
// Skriptfahrt der Kamera zu Ende (camera_control_setup_4f18b0, Nachricht 0x931 an das Skript).
inline constexpr std::string_view kSignalCamera = "camera";
// Einheit unit betritt die Region eines Knotens mit Schalter 0x2000000 (Bit 25): vehicle_set_node_4a0bf0 0x4a0bf0 ->
// Zuhörer 0x2a (listeners_dispatch_2a_4a0b40) -> UNIMAN entry_89_message_497f50 -> 0x913 an die Mission.
// text = kSignalNodePrefix + Notiz des Knotens ("node:SS4"), a = Kennung des Knotens, pos = Lage des Knotens.
inline constexpr std::string_view kSignalNodePrefix = "node:";

// Eingehende Marke (ScriptSignal) für Esc im Einsatz: 0x934 an die Mission (Eingabe-Aktion SkipSequence,
// input/bindings.cpp). Nur das Skript ENDGAME wertet sie aus (Handler 0x4ecc50 Fall 0x934: Abspann abbrechen).
inline constexpr std::string_view kSignalSkip = "skip";

// Ansicht der Endsequenz (Klasse 0x1d, mission/scripts/endgame.h), die das HUD zeichnet: Blende des Skripts,
// Namensliste und Schlusstext. Im Original zeichnet der Handler 0x4ecc50 beides in seiner Zeichennachricht (0x10, Art
// 1) selbst (name_list_draw_4ed240) und blendet über die Blende der Wurzel; hier trägt MissionStatus die Zahlen.
struct EndView {
    bool active = false;      // das Skript ENDGAME läuft
    bool hud_hidden = false;  // HUD aus (send_714 mit 1 je Bild)
    float fade = 1.0f;        // 1 = Bild voll sichtbar, 0 = schwarz (Blende des Skripts, game/fade.h)
    bool credits = false;     // Namensliste zeichnen (Schalter 0x10)
    bool final_text = false;  // Schlusstext (Locale-Zeile 1001) zeichnen (Schalter 0x40)
    float text_alpha = 0.0f;  // Deckkraft des Schlusstextes 0 bis 1 (+0x24, wächst in 1 s)
    int group = -1;           // Gruppe der Liste (+0x20)
    int line = -1;            // oberste Zeile der Gruppe, -1 = Überschrift (+0x28)
    float scroll = 0.0f;      // Lage der obersten Zeile in Pixeln (+0x40)
};

// Neue Einheit oder neues Objekt für ein Skript.
struct SpawnRequest {
    game::units::TypeId type = game::units::kNoType;  // Typkatalog; kNoType mit model: reines Objekt
    std::string type_name;                            // statt type: "ST_UNIT_TYPE_..." (leer: type gilt)
    std::string model;                                // Modellpfad für Objekte ("Export/Pows/..."), leer = aus dem Typ
    game::units::Side side = game::units::Side::Computer;
    vec3 position;
    float yaw = 0.0f;
    std::string label;
    uint32_t flags = 0;  // zusätzliche units::UnitFlag
};

// Stand des Einsatzes für HUD, Log und Debug-Schnittstelle (Befehl "objectives").
// What a script shows and the simulation never sees: the camera shake (message 0x637) and the emitters of message
// 0x1c13. Display only, so it is no GameEvent (those count into sim_hash).
struct ScriptVisual {
    enum class Kind : uint8_t { Shake, Dust, EndgameDust, Flare, CampSmoke };
    Kind kind = Kind::Shake;
    vec3 at{};              // emitters; a shake is at the camera
    float strength = 0.0f;  // shake
    float seconds = -1.0f;  // shake: at full strength; emitter: how long, below zero to the end of the mission
    float radius = 0.0f;    // shake
};

struct MissionStatus {
    std::string level;                   // "C1M1A"
    std::string script;                  // Name des Skripts, leer ohne
    int objective = 0;                   // Zielnummer des Skripts (C1M1A +0x48)
    int objective_line = -1;             // Locale-Zeile des Zieltexts für die HUD-Zeile (0x72b), -1 ohne
    std::string dialogue;                // laufender Dialog, leer ohne
    uint32_t hud_enabled = 0xffffffffu;  // freigegebene HUD-Knöpfe (Bits wie 0x727 b; Training gibt schrittweise frei)
    MissionOutcome outcome = MissionOutcome::Running;
    std::string outcome_reason;  // "Mission completed", "Mission failed - ..." (Logzeile)
    double seconds = 0.0;        // Spielzeit seit Beginn des Skripts
    // Ergänzung der Vorbereitung von Welle 7 (additiv, Wunsch w6-hud): laufender Sprechkopf für das HUD (Gesicht über
    // DialogueDef::head, Beschriftung über text_line). dialogue_number -1 ohne; gesetzt von
    // MissionController::play_dialogue, gelöscht beim Ende des Dialogs (zusammen mit dialogue).
    int dialogue_number = -1;
    DialogueDef dialogue_def;
    // Ergänzung der Vorbereitung von Welle 8 (additiv, Wünsche der Skript-Pakete von Welle 7): Zieltext mit Zahl, den
    // das Skript selbst zusammensetzt (C1M2 "%s %d %s" 0x56dd30 aus 0x292, Zahl, 0x293), cp1252; leer: objective_line
    // gilt. Gesetzt über ScriptHost::show_objective_text, gelöscht von show_objective.
    std::string objective_text;
    // Locale-Zeile des Ergebnistexts für die Nachbesprechung (C1M1B 0x276, C1M1C 0x282 und 0x2b0, C1M4 0x2a5, C1M5
    // 0x2b0; im Original send_72b an das HUD bzw. Feld des Zugs), -1 ohne. Gesetzt über ScriptHost::set_result_text.
    int result_line = -1;
    // Retries of the result screen in this mission (0x5cee08); not 0: no upgrade points in the debriefing.
    int retries = 0;
    // Medals the script grants the platoon's best soldier, bit k = award k (kAwardPlatoonHero 0x4b1650: +0xac,
    // kAwardCapture 0x4b1680: +0xb0). The debriefing hands them out.
    uint32_t platoon_medals = 0;
    // Ergänzung (#3547, ENDGAME): Blende, Namensliste und Schlusstext der Endsequenz.
    EndView end_view;
};

inline constexpr uint32_t kAwardPlatoonHero = 1u << 5;
inline constexpr uint32_t kAwardCapture = 1u << 6;

// Blick der Kamera für Skripte (Ergänzung der Vorbereitung von Welle 8, Wunsch w7-skripte-c1m2: Explosionen und
// Leuchtkörper neben der Kamera, C1M2 Zustand 4). target = Zielpunkt, eye = Augpunkt, Welt in m.
struct CameraLook {
    vec3 target;
    vec3 eye;
};

class ScriptHost {
public:
    ScriptHost() = default;
    ScriptHost(const ScriptHost&) = default;
    ScriptHost& operator=(const ScriptHost&) = default;
    ScriptHost(ScriptHost&&) = default;
    ScriptHost& operator=(ScriptHost&&) = default;
    virtual ~ScriptHost() = default;

    // Zustand
    virtual game::units::UnitList& units() = 0;
    virtual game::EventQueue& events() = 0;
    virtual MsvcRand& rng() = 0;  // eine Instanz je Einsatz (architektur.md 6)
    virtual const LevelEntry& level() const = 0;
    virtual MissionStatus& status() = 0;
    virtual nav::NavMesh* nav() = 0;    // nullptr ohne Wegnetz
    virtual world::World* world() = 0;  // nullptr ohne Karte (Tests)
    virtual uint64_t tick() const = 0;  // laufender Tick

    // Einheiten
    // Neue Einheit (Werte aus dem Typkatalog, Ausrüstung, Modell); kNoUnit bei Fehler (Logzeile).
    virtual game::units::UnitId spawn(const SpawnRequest& req) = 0;
    virtual bool remove(game::units::UnitId id) = 0;
    // Lage eines Knotens des Wegnetzes mit dieser Notiz ("SS1", "RZone"; foreach_result_488110); leer ohne.
    virtual std::optional<vec3> node_position(std::string_view note) const = 0;

    // Oberfläche, Ton, Kamera
    // Zieltext in der HUD-Zeile (send_72b_4add70 mit locale_get_string_offset(0x261, n)); -1 löscht.
    virtual void show_objective(int locale_line) = 0;
    // Sprechkopf mit Sprache und Untertitel; Ende kommt als GameEvent DialogueFinished mit a = number.
    virtual void play_dialogue(int number, std::string_view name, const DialogueDef& def) = 0;
    virtual void play_music(int track) = 0;
    virtual void play_effect(int effect, std::optional<vec3> position = std::nullopt) = 0;
    // Skriptfahrt der Kamera (camera_control_setup_4f18b0: Ziel und Auge von, nach, Dauer in s); Ende als
    // GameEvent ScriptSignal mit text "camera".
    virtual void camera_move(vec3 target_from, vec3 eye_from, vec3 target_to, vec3 eye_to, double seconds) = 0;
    virtual void camera_release() = 0;  // camera_control_end_4f1bc0
    virtual void show(const ScriptVisual& visual) { (void)visual; }
    // Pose der Kamera halten, ohne die Eingabe zu sperren und ohne Kinobalken (ENDGAME: orbit_camera_update_4ed6e0
    // setzt die Pose des Kameraknotens je Bild direkt; Esc bleibt frei). Vorgabe: Skriptfahrt ohne Dauer.
    virtual void camera_hold(vec3 target, vec3 eye) { camera_move(target, eye, target, eye, 0.0f); }
    virtual void set_hud_enabled(uint32_t buttons) = 0;

    // Ablauf
    // Logzeile wie das Original ("C1M1A: Begin mission"), ohne Zeilenumbruch.
    virtual void log(std::string_view line) = 0;
    // Einsatz beenden (0x924 an den Einsatz): MissionScene::outcome liefert danach diesen Ausgang.
    virtual void finish(MissionOutcome outcome, std::string_view reason) = 0;

    // Ergänzung w6-missionsskript (additiv, mit Vorgabe): Text einer Locale-Zeile (cp1252) für Logzeilen des Originals
    // wie "C1M1A: Next objective %d (%s)"; leer ohne Locale.
    virtual std::string locale_text(int line) const {
        (void)line;
        return {};
    }

    // Ergänzungen der Vorbereitung von Welle 8 (additiv, mit Vorgabe, damit vorhandene Attrappen weiter bauen):
    // Zieltext, den das Skript aus Locale-Zeilen und Zahlen zusammensetzt (cp1252); setzt MissionStatus::objective_text
    // und meldet ObjectiveChanged mit a = Zielnummer, b = -1, text = Text.
    virtual void show_objective_text(std::string_view text) {
        status().objective_text = std::string(text);
        game::GameEvent e;
        e.kind = game::EventKind::ObjectiveChanged;
        e.a = status().objective;
        e.b = -1;
        e.text = std::string(text);
        events().push(std::move(e));
    }
    // Ergebnistext für die Nachbesprechung (Locale-Zeile, -1 löscht): MissionStatus::result_line.
    virtual void set_result_text(int locale_line) { status().result_line = locale_line; }
    // Blick der Kamera im letzten Tick; leer ohne Kamera (Tests).
    virtual std::optional<CameraLook> camera_look() const { return std::nullopt; }
};

class MissionScript {
public:
    MissionScript() = default;
    MissionScript(const MissionScript&) = default;
    MissionScript& operator=(const MissionScript&) = default;
    MissionScript(MissionScript&&) = default;
    MissionScript& operator=(MissionScript&&) = default;
    virtual ~MissionScript() = default;
    virtual std::string_view name() const = 0;  // "C1M1A"
    // Nach dem Anlegen aller Einheiten (Ende der Ladeschritte, Create des Skripts im Original).
    virtual void create(ScriptHost& host) = 0;
    // Je Tick in der Welt-Phase des Skripts (architektur.md 3, Phase D), erst nach create. Liest neue Ereignisse
    // selbst über host.events().read(cursor, ...).
    virtual void tick(ScriptHost& host, double seconds) = 0;
    // Ende des Einsatzes (Destroy).
    virtual void destroy(ScriptHost& host) { (void)host; }
    // Message 0x939 "Resurrect.": the player took a retry on the result screen (0x4edb00, message 0x1016 code 5).
    virtual void resurrect(ScriptHost& host) { (void)host; }
    // Ergänzung w6-missionsskript (additiv, mit Vorgabe): eigener Zustand für den Debug-Befehl "objectives", Zeilen
    // "schlüssel: wert" durch '\n' getrennt; leer ohne.
    virtual std::string debug_state() const { return {}; }
};

}  // namespace restta::mission
