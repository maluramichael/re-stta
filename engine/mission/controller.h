// Missionssteuerung (MISSCONT) zur Laufzeit: setzt ScriptHost für die Missionsskripte um, besitzt MissionStatus und
// das Skript des Levels und meldet den Ausgang an den Einsatz (docs/engine/ki-missionen.md 3.1 Schritt 9 und 3.5;
// architektur.md 14 Welle 6, Verbindungen 1 und 2). Paket w6-missionsskript.
//
// Lebenslauf (Integration, app/mission_scene):
//   MissionController c({level, units, events, rng}, links); // nach dem Wegnetz und den Einheiten
//   dann set_nav und set_world
//   c.load_script();                                         // make_script(level.script_class), fn_4edb00 Schritt 9
//   c.create();                                              // Ende der Ladeschritte: Create des Skripts
//   je Tick in Phase D (WorldD): c.tick(sekunden)            // nach Bewegung, KI und Waffen des Ticks
//   MissionScene::outcome() = c.outcome()
//   am Ende: c.destroy()
//
// Einhänger (Links): Die Steuerung kennt Ton, Sprechköpfe, HUD-Zeile und Kamera nur über std::function. Fehlt ein
// Einhänger, schreibt sie eine Logzeile und nimmt eine Vorgabe, damit Skripte ohne Engine laufen (Tests, Prüfläufe):
//   spawn            Einheit mit Kennung, Typ, Partei, Lage, Label, Flags direkt in die UnitList (UnitCreated)
//   remove           aus der UnitList entfernen (UnitRemoved)
//   show_objective   nur MissionStatus und Ereignis ObjectiveChanged
//   play_dialogue    Dialog endet nach kDefaultDialogueSeconds (Entscheidung 13.11, ohne Datei 3 s) mit
//                    DialogueFinished (a = Nummer, text = Name); mit Einhänger meldet die Engine das Ende selbst
//   camera_move      Fahrt endet nach ihrer Dauer mit ScriptSignal "camera"; mit Einhänger meldet die Engine
//   camera_release   bricht die Vorgabefahrt ab (ohne Ende-Meldung, wie camera_control_end_4f1bc0 vermutet)
//   play_music, play_effect, set_hud_enabled: nur Logzeile bzw. MissionStatus
//   log              restta::log::info
//   locale_text      leer
// Jeder Aufruf schreibt auch MissionStatus und die Ereignisse DialogueStarted und ObjectiveChanged, gleich ob ein
// Einhänger gesetzt ist.
//
// Ereignisse, die die Steuerung selbst erzeugt (mission/script.h):
//   ScriptSignal "node:<Notiz>": eine lebende, bewegliche Einheit (nicht UnitKind::Object oder Structure, seit der
//   Integration von Welle 9) betritt die Region eines Knotens mit
//   Schalter kTriggerNodeFlag. Im Original meldet vehicle_set_node_4a0bf0 0x4a0bf0 den Wechsel des Knotens (+0x9c,
//   Region unter der Einheit) den Zuhörern (0x2a, listeners_dispatch_2a_4a0b40), UNIMAN (entry_89_message_497f50
//   Fall 0x2a) reicht ihn als 0x913 mit Knoten und Einheit an die Mission weiter. Hier prüft die Steuerung je Tick
//   die Region unter jeder Einheit (NavMesh::region_at), weil die Bewegung (mission/move) keinen Knoten führt.
//   Die erste Region einer Einheit zählt als Wechsel (Feld +0x9c beginnt mit 0).
//
// Ausgang: finish() des Skripts (0x924 an den Einsatz), Tod einer Einheit mit UnitLeader (MissionOutcome::
// LieutenantDead; im Original meldet das HUD 0x584ee0). Die Logzeilen ">[MISSIONCONTROLLER] ..." (0x584fbc,
// 0x584f40, 0x585048, 0x584ee0, 0x584e74) schreibt der Einsatz-Task beim Ende (mission/mission_task.cpp), nicht die
// Steuerung, damit sie nur einmal im Log stehen.
//
// Debug (docs/engine.md Debug-Schnittstelle): Befehl "objectives" mit Zeilen level, skript, ziel, zielzeile, dialog,
// ausgang, grund, zeit, strike_team und dem Zustand des Skripts (MissionScript::debug_state).
#pragma once

#include "core/debug_commands.h"
#include "core/math.h"
#include "core/random.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/level_table.h"
#include "mission/mission_task.h"
#include "mission/script.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace restta::nav {
class NavMesh;
}
namespace restta::world {
class World;
}

namespace restta::mission {

class MissionController final : public ScriptHost {
public:
    // Dauer eines Dialogs ohne Einhänger (Entscheidung 13.11: ohne Datei 3 s, Annahme).
    static constexpr double kDefaultDialogueSeconds = 3.0;
    // Knotenschalter, der beim Betreten der Region ein Ereignis auslöst (Bit 25 der Flags, Typ 0; c1m1a: SS1 bis SS8,
    // Look, NoLook). Belegt über fieldc_bit25_4a0be0 in vehicle_set_node_4a0bf0.
    static constexpr uint32_t kTriggerNodeFlag = 0x2000000u;

    struct Links {
        std::function<game::units::UnitId(const SpawnRequest& req)> spawn;
        std::function<bool(game::units::UnitId id)> remove;
        std::function<void(int locale_line)> show_objective;
        std::function<void(int number, std::string_view name, const DialogueDef& def)> play_dialogue;
        std::function<void(int track)> play_music;
        std::function<void(int effect, std::optional<vec3> position)> play_effect;
        std::function<void(vec3 target_from, vec3 eye_from, vec3 target_to, vec3 eye_to, double seconds)> camera_move;
        std::function<void()> camera_release;
        std::function<void(const ScriptVisual&)> show;
        std::function<void(uint32_t buttons)> set_hud_enabled;
        std::function<void(std::string_view line)> log;
        std::function<std::string(int line)> locale_text;
        // Ergänzung der Vorbereitung von Welle 8 (additiv): Blick der Kamera für ScriptHost::camera_look; leer: ohne.
        std::function<std::optional<CameraLook>()> camera_look;
        // Ergänzung (#3547, ENDGAME): Pose halten ohne Sperre (ScriptHost::camera_hold); leer: camera_move ohne Dauer.
        std::function<void(vec3 target, vec3 eye)> camera_hold;
    };

    // Parts of the mission scene (architektur.md 6); all of them have to outlive the controller.
    struct Sim {
        const LevelEntry& level;
        game::units::UnitList& units;
        game::EventQueue& events;
        MsvcRand& rng;
    };
    explicit MissionController(const Sim& sim, Links links = {});
    ~MissionController() override;
    MissionController(const MissionController&) = delete;
    MissionController& operator=(const MissionController&) = delete;
    MissionController(MissionController&&) = delete;
    MissionController& operator=(MissionController&&) = delete;

    void set_nav(nav::NavMesh* nav) { nav_ = nav; }
    void set_world(world::World* world) { world_ = world; }
    Links& links() { return links_; }

    // Skript nach der Klasse des Levels (make_script); false ohne Skript (Einsatz ohne Ziele).
    bool load_script();
    void set_script(std::unique_ptr<MissionScript> script);
    MissionScript* script() { return script_.get(); }
    const MissionScript* script() const { return script_.get(); }

    // Nach dem Anlegen aller Einheiten: Create des Skripts. Ein zweiter Aufruf bleibt ohne Wirkung.
    void create();
    // Je Tick in Phase D: Vorgaben ohne Einhänger, Knotenauslöser, eigene Ereignisse, Skript, Spielzeit.
    void tick(double seconds);
    // Ende des Einsatzes: Destroy des Skripts.
    void destroy();
    // Retry of the result screen (0x4edb00, message 0x1016 with code 5): the lieutenant stands up again, the bugs
    // around the team are gone, the mission runs on and the script gets "Resurrect." (0x939).
    void resume_mission();

    MissionOutcome outcome() const { return status_.outcome; }
    const MissionStatus& status_view() const { return status_; }

    struct StrikeTeam {
        int alive = 0;
        int total = 0;
    };
    // Einheiten mit UnitStrikeTeam (wie missioncont_count_unit_4f3470 nur ohne Zone): lebend und gesamt.
    StrikeTeam strike_team() const;

    // Debug-Befehl "objectives" anmelden (im Konstruktor schon, wenn debug::active() gesetzt ist).
    void register_debug(debug::Registry& registry);
    // Ausgabe von "objectives" (Zeilen "schlüssel: wert").
    std::vector<std::string> objectives_lines() const;

    // ScriptHost
    game::units::UnitList& units() override { return units_; }
    game::EventQueue& events() override { return events_; }
    MsvcRand& rng() override { return rng_; }
    const LevelEntry& level() const override { return level_; }
    MissionStatus& status() override { return status_; }
    nav::NavMesh* nav() override { return nav_; }
    world::World* world() override { return world_; }
    uint64_t tick() const override { return events_.tick(); }
    game::units::UnitId spawn(const SpawnRequest& req) override;
    bool remove(game::units::UnitId id) override;
    std::optional<vec3> node_position(std::string_view note) const override;
    void show_objective(int locale_line) override;
    void play_dialogue(int number, std::string_view name, const DialogueDef& def) override;
    void play_music(int track) override;
    void play_effect(int effect, std::optional<vec3> position = std::nullopt) override;
    void show(const ScriptVisual& visual) override {
        if (links_.show) links_.show(visual);
    }
    void camera_move(vec3 target_from, vec3 eye_from, vec3 target_to, vec3 eye_to, double seconds) override;
    void camera_release() override;
    void camera_hold(vec3 target, vec3 eye) override {
        if (links_.camera_hold)
            links_.camera_hold(target, eye);
        else
            camera_move(target, eye, target, eye, 0.0f);
    }
    void set_hud_enabled(uint32_t buttons) override;
    void log(std::string_view line) override;
    void finish(MissionOutcome outcome, std::string_view reason) override;
    std::string locale_text(int line) const override;
    std::optional<CameraLook> camera_look() const override {
        return links_.camera_look ? links_.camera_look() : std::nullopt;
    }

private:
    struct PendingDialogue {
        int number = 0;
        std::string name;
        double left = 0.0;
    };
    void on_event(const game::GameEvent& e);
    void run_defaults(double seconds);
    void check_nodes();
    void read_events();

    const LevelEntry& level_;
    game::units::UnitList& units_;
    game::EventQueue& events_;
    MsvcRand& rng_;
    Links links_;
    nav::NavMesh* nav_ = nullptr;
    world::World* world_ = nullptr;
    std::unique_ptr<MissionScript> script_;
    MissionStatus status_;
    bool created_ = false;
    bool destroyed_ = false;
    uint64_t cursor_ = 0;
    std::vector<PendingDialogue> dialogues_;  // Vorgabe ohne Einhänger play_dialogue
    std::optional<double> camera_left_;       // Vorgabe ohne Einhänger camera_move
    std::vector<uint32_t>
        unit_nodes_;  // je Kennung: Knoten der Region (+0x9c), nav::kNoIndex ohne, kUnseen vor dem ersten Tick
    debug::Registration debug_;
};

// Text eines Ausgangs für Log und Debug ("läuft", "gewonnen", ...).
std::string_view outcome_text(MissionOutcome outcome);

}  // namespace restta::mission
