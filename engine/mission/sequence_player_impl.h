// Private state of the sequence player (mission/sequence_player.h): SequencePlayer::Impl, shared by
// sequence_player.cpp and the files split off it (sequence_actors.cpp, sequence_steps.cpp, sequence_commands.cpp,
// sequence_player_debug.cpp). Evidence at the top of sequence_player.cpp.
#pragma once

#include "core/math.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/sequence_class_table.h"
#include "mission/sequence_player.h"
#include "world/sse_file.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace restta::mission {

namespace sequence_detail {

inline constexpr float kHalfPi = 1.57079632679f;
inline constexpr size_t kNoComponent = static_cast<size_t>(-1);
// Zähler der Befehle (Auftrag +serial), die der Abspieler selbst erteilt: eigener Bereich, damit sie sich nicht mit
// denen der Engine (ab 1) decken.
inline constexpr uint32_t kSequenceOrderSerial = 0x80000000u;
// Marken der Skripte zum Binden an eine laufende Sequenz (c1m4.h, c1m5.h: "c1m4_sse_attach" ...).
inline constexpr std::string_view kAttachSuffix = "_sse_attach";
inline constexpr std::string_view kDetachSuffix = "_sse_detach";

struct Quat {
    float x = 0.0f, y = 0.0f, z = 0.0f, w = 1.0f;
};

}  // namespace sequence_detail

struct SequencePlayer::Impl {
    struct Comp {
        bool camera = false;                               // Bit 1: Kamera
        game::units::UnitId bound = game::units::kNoUnit;  // Bit 2 bzw. 4: gebundenes Objekt oder Darsteller
        bool actor = false;  // bound ist ein Darsteller (Einheit, die nicht nur das Modell ist)
        vec3 pos;
        bool has_pos = false;
        sequence_detail::Quat rot;
        bool has_rot = false;
        bool lock_ground = false;                   // LockZToTerrain
        std::optional<game::units::UnitAnim> anim;  // Animation, die der Darsteller hier behält
        uint64_t anim_since = 0;
        std::vector<bool> done;  // je Befehlsschlüssel: schon ausgeführt (Bit 0 in +4)
    };
    struct Extra {
        game::units::UnitId unit = game::units::kNoUnit;
        size_t comp = sequence_detail::kNoComponent;
    };
    struct Object {
        const SequenceClassEntry* cls = nullptr;  // nullptr: Klasse in der Engine unbekannt
        std::string cls_name;
        std::string name;                                 // Name aus Befehl 7 (Ziel von Befehl 8)
        size_t comp = 0;                                  // Komponente, in der Befehl 7 stand
        game::units::UnitId unit = game::units::kNoUnit;  // Modell
        bool destroy = true;                              // Modell am Ende entfernen (NotDestroy setzt false)
        bool alive = true;
        bool camera_lock = false;
        vec3 lock_offset;
        float lock_yaw = 0.0f;                              // erster Winkel von CameraLock (rad)
        float lock_pitch = 0.0f;                            // dritter Winkel
        game::units::UnitId placed = game::units::kNoUnit;  // mit SpawnAt angelegt, bleibt nach der Sequenz
        std::vector<Extra> extras;  // Statisten und weitere Modelle, verschwinden mit dem Objekt
        bool has_saved = false;     // Lage des ersten Darstellers beim Anlegen (RestoreTerranPos)
        vec3 saved_pos;
        float saved_yaw = 0.0f;
    };
    struct Actor {
        game::units::UnitId id = game::units::kNoUnit;
        bool had_scripted = false;
        size_t comp = 0;
    };
    // A soldier still in the ship and where he walks to.
    struct Passenger {
        game::units::UnitId id = game::units::kNoUnit;
        vec3 place;
    };
    // SSDropShipLeave at work: the sequence is paused while the passengers leave one by one.
    struct Leaving {
        std::vector<Passenger> team;
        std::array<vec3, 2> doors;  // left, right (DL, DR)
        float yaw = 0.0f;           // out of the doors
        size_t object = 0;          // the ship in Seq::objects
        size_t next = 0;
        double timer = 0.0;
        double rate = 1.0;  // of the sequence before the pause
    };
    struct Seq {
        int32_t id = 0;
        std::string path;
        int32_t flags = 0;
        world::SseFile file;
        double time = 0.0;  // Einheiten der Datei
        int32_t prev = 0;   // vorige Zeit in Einheiten (Beginn: -Length wie v = -1.0)
        double rate = 1.0;
        bool loop = false;
        bool camera_driving = false;
        double camera_release = 0.0;  // seconds until the camera goes back to the team (Disembark), 0: not waiting
        std::optional<Leaving> leaving;
        std::array<game::units::UnitId, 2> args{game::units::kNoUnit,
                                                game::units::kNoUnit};  // SequenceStart unit, other
        vec3 origin;  // SequenceStart pos, added to every key position (obj_inner_set_1c_51cb70, 0x51be70)
        std::vector<Comp> comps;
        std::vector<Object> objects;
        std::vector<Actor> actors;
        std::vector<game::units::UnitId> hidden;  // von dieser Sequenz verborgen, am Ende wieder sichtbar
        bool fresh = true;                        // in diesem Tick angelegt: Zeit läuft ab dem nächsten Tick
        bool dead = false;                        // beendet, wird am Ende des Ticks entfernt
        bool camera() const { return (flags & game::kSequenceCamera) != 0; }
    };
    // Message to the mission (SequenceMessage a, b, unit, pos).
    struct Note {
        int32_t message = 0;
        int32_t b = 0;
        game::units::UnitId unit = game::units::kNoUnit;
        vec3 pos;
    };
    // When a class step runs: message 1 of the class (init) or the end of the sequence.
    enum class StepPhase : uint8_t { Init, End };
    // How a sequence ends: SequenceEnded, or stopped (SequenceStop) without it.
    enum class Finish : uint8_t { Ended, Stopped };
    // A class step being run: its object, its entry (kNoComponent: none) and the phase.
    struct StepRun {
        Object& object;
        size_t comp;
        StepPhase phase;
    };
    // 0xc19 der Schiffsklassen: Objekt mit dem Namen suchen oder das Modell der Klasse anlegen.
    struct ModelSpec {
        std::string_view name;   // Name des Objekts
        std::string_view model;  // Eintrag der Tabelle (EndGameCreate), leer: das Modell der Klasse
    };
    // Command 8 (0xc14) to an object as the cases of command() see it.
    struct CommandCall {
        size_t comp = sequence_detail::kNoComponent;  // entry of the command
        Object* object = nullptr;
        const SequenceCommandEntry* entry = nullptr;
        std::string name;                // name of the command
        std::string value;               // its argument
        std::vector<std::string> words;  // words of value (filled by command())
        vec3 where;                      // position of the model, else of the entry (filled by command())
    };

    game::units::UnitList& units;
    game::EventQueue& events;
    Loader loader;
    Hooks hooks;
    uint64_t cursor = 0;
    double dt = 0.0;  // Dauer des laufenden Ticks (Geschwindigkeit der Darsteller)
    debug::Registration reg;
    std::vector<std::unique_ptr<Seq>> seqs;
    std::set<std::string> logged;
    SequenceCollapses collapses;
    uint32_t order_serial = sequence_detail::kSequenceOrderSerial;
    std::vector<game::units::UnitId> aboard;  // strike team hidden in the dropship

    Impl(game::units::UnitList& u, game::EventQueue& e, Loader l, Hooks h)
        : units(u), events(e), loader(std::move(l)), hooks(std::move(h)), cursor(e.next_seq()) {}

    // Logzeile je Inhalt einmal (unbekannte Klassen, Befehle, Namen).
    void once(const std::string& key, const std::string& line);
    // Art, Licht und Lage einer Einheit für "sequences". Licht: Objekte zeichnet das Original mit der Weltfarbe des
    // Levels, Soldaten und Bugs mit der Bodenfarbe (game/units/unit_draw.h); die Farbe selbst liefert hooks.light.
    std::string describe(const game::units::Unit& u) const;
    void push_ended(int32_t id, const std::string& path);
    void push_message(const Note& note, std::string text);
    void camera(Seq& s, std::optional<CameraLook> look) const;
    vec3 object_position(const Seq& s, const Object& o) const;
    static size_t component(const Seq& s, std::string_view name);

    // Darsteller (sequence_actors.cpp)
    bool bind_unit(Seq& s, size_t ci, game::units::UnitId id);
    void unbind_actor(Seq& s, size_t ci);
    void bind_default_actor(Seq& s, game::units::UnitId id, std::initializer_list<std::string_view> names);
    void release_actors(Seq& s);
    void remove_unit(game::units::UnitId id);
    static void forget(Seq& s, game::units::UnitId id);
    static void unbind_model(Seq& s, game::units::UnitId id);
    void resume(const game::GameEvent& e);
    void bind_by_script(Seq& s, size_t ci, game::units::UnitId unit, bool on);
    void attach_event(const game::GameEvent& e);
    void attach_mark(const game::GameEvent& e);

    // Eingang, Anlegen und Ende (sequence_player.cpp)
    std::vector<game::GameEvent> read_input();
    void handle(const game::GameEvent& e, double seconds);
    void start(const game::GameEvent& e, double seconds);
    void stop(int32_t id);
    void set_rate(const game::GameEvent& e);
    void dropship_done(game::units::UnitId id);
    void remove_extras(Object& o);
    void end_object(Seq& s, Object& o);
    void finish(Seq& s, Finish how);

    // Zeit (sequence_player.cpp)
    static int32_t clamp_time(const Seq& s, double t);
    void advance(Seq& s, double seconds);
    static const world::SseComponent* evaluate(Seq& s, size_t i, int32_t now);
    void apply(Seq& s, size_t i, const world::SseComponent* target, int32_t now);
    void step(Seq& s, int32_t prev, int32_t now);
    static CameraLook component_look(const Seq& s, size_t i, const world::SseComponent* target, int32_t now);
    void run_due_commands(Seq& s, size_t i, int32_t prev, int32_t now);

    // Befehle der Datei (sequence_player.cpp)
    void execute(Seq& s, size_t ci, const world::SseCommand& cmd);
    static Object* find_object(Seq& s, const std::string& name);
    game::units::UnitId find_model(Seq& s, const std::string& name);
    void create_object(Seq& s, size_t ci, const std::string& cls_name, const std::string& name);
    void create_model(Seq& s, size_t ci, Object& o, const ModelSpec& spec);

    // Schritte der Klassen (sequence_steps.cpp)
    static float component_yaw(const Seq& s, size_t ci);
    game::units::UnitId spawn(const SpawnRequest& req, vec3 pos, float yaw, const std::string& what);
    void make_extra(game::units::UnitId id);
    void run_step(Seq& s, Object& o, const SequenceStep& st, StepPhase phase);
    void spawn_step(Seq& s, const SequenceStep& st, const StepRun& run);
    void bind_team_points(Seq& s);
    void launch(const Seq& s, size_t ci);
    void spawn_at(Object& o, const SequenceStep& st);
    void order_placed(const Object& o, const SequenceStep& st);

    // Befehl 8 an ein Objekt (sequence_commands.cpp)
    void command(Seq& s, CommandCall c);
    bool ship_command(Seq& s, const CommandCall& c);
    void actor_command(Seq& s, const CommandCall& c);
    void push_landed(game::EventKind kind, const CommandCall& c);
    static void camera_lock(Seq& s, const CommandCall& c);
    void disembark(Seq& s, Object& o, std::string_view command);
    // SSDropShipLeave (sequence_disembark.cpp)
    void start_leaving(Seq& s, Object& o, std::string_view command);
    void leave_tick(Seq& s, double seconds);
    bool step_out(game::units::UnitId id);
    void everyone_out(Seq* s);
    void create_bound_model(Seq& s, const CommandCall& c);
    void anim(Seq& s, const CommandCall& c);
    void release_state(Seq& s);
    void set_actor_pos(const Seq& s, const CommandCall& c);
    void hide(Seq& s, const CommandCall& c);
    void create_unit(Seq& s, const CommandCall& c);
    void destroy_extra(const Seq& s, const CommandCall& c);
    static void lock_ground(Seq& s, const CommandCall& c);
    void door(const Seq& s, const CommandCall& c);
    static size_t argument_component(const Seq& s, const std::vector<std::string>& w, size_t at, size_t ci);
    static void take_camera(Seq& s, Object& o, std::string_view name);

    // Debug (sequence_player_debug.cpp)
    void debug_sequence(const Seq& s, std::vector<std::string>& out) const;
    void debug_object(const Seq& s, const Object& o, std::vector<std::string>& out) const;
};

}  // namespace restta::mission
