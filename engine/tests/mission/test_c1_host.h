// Gemeinsamer Teil der Attrappen von ScriptHost für die Tests der Missionsskripte von Kapitel 1 (test_c1m*.cpp).
// Jede Testdatei leitet davon ab und überschreibt, was ihre Mission anders braucht (spawn, Zieltext, Dialog).
// Anonymer Namensraum, damit jede Testdatei ihre eigene Kopie bekommt (architektur.md 7).
#pragma once

#include "core/files.h"
#include "core/random.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/level_table.h"
#include "mission/script.h"
#include "nav/nav_mesh.h"

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Namen, die alle Kapitel-1-Tests brauchen.
using namespace restta;
using namespace restta::mission;
using restta::game::EventKind;
using restta::game::GameEvent;
using restta::game::units::kNoUnit;
using restta::game::units::Side;
using restta::game::units::Unit;
using restta::game::units::UnitId;

namespace {

constexpr double kTick = 1.0 / 30;  // ein Tick des Spiels in s

namespace c1test {

// Eine Kamerafahrt, wie das Skript sie an camera_move gibt.
struct CameraMove {
    restta::vec3 target_from, eye_from, target_to, eye_to;
    double seconds = 0.0;
};

// Was die Attrappe festhält, öffentlich zum Auswerten in den Tests.
struct HostRecord {
    restta::nav::NavMesh* mesh = nullptr;
    restta::world::World* world_ptr = nullptr;
    std::map<std::string, restta::vec3> nodes;
    std::vector<restta::mission::SpawnRequest> spawns;
    std::vector<restta::game::units::UnitId> removed;
    std::vector<int> objective_lines;
    std::vector<int> dialogues;
    std::vector<std::string> dialogue_names;
    restta::mission::DialogueDef last_def;
    std::vector<int> music;
    std::vector<int> effects;
    std::vector<CameraMove> cameras;
    int releases = 0;
    std::vector<std::string> lines;
    restta::mission::MissionOutcome outcome = restta::mission::MissionOutcome::Running;
    std::string outcome_reason;
    uint64_t outcome_tick = 0;
};

// Echte UnitList und EventQueue, alles andere wird nur festgehalten. spawn bleibt der Testdatei überlassen.
class HostBase : public HostRecord, public restta::mission::ScriptHost {
public:
    explicit HostBase(restta::mission::LevelEntry level) : level_(std::move(level)) {}

    restta::game::units::UnitList& units() override { return units_; }
    restta::game::EventQueue& events() override { return events_; }
    restta::MsvcRand& rng() override { return rng_; }
    const restta::mission::LevelEntry& level() const override { return level_; }
    restta::mission::MissionStatus& status() override { return status_; }
    restta::nav::NavMesh* nav() override { return mesh; }
    restta::world::World* world() override { return world_ptr; }
    uint64_t tick() const override { return events_.tick(); }
    const restta::game::units::UnitList& unit_list() const { return units_; }
    bool remove(restta::game::units::UnitId id) override {
        removed.push_back(id);
        return units_.remove(id);
    }
    std::optional<restta::vec3> node_position(std::string_view note) const override {
        for (const auto& [k, v] : nodes)
            if (restta::files::iequals(k, note)) return v;
        return std::nullopt;
    }
    void show_objective(int line) override {
        status_.objective_line = line;
        objective_lines.push_back(line);
    }
    void play_dialogue(int number, std::string_view name, const restta::mission::DialogueDef& def) override {
        dialogues.push_back(number);
        dialogue_names.emplace_back(name);
        last_def = def;
    }
    void play_music(int track) override { music.push_back(track); }
    void play_effect(int effect, std::optional<restta::vec3>) override { effects.push_back(effect); }
    // NOLINTNEXTLINE(readability-function-size): Signatur der Schnittstelle mission::ScriptHost
    void camera_move(restta::vec3 target_from, restta::vec3 eye_from, restta::vec3 target_to, restta::vec3 eye_to,
                     float duration) override {
        cameras.push_back({target_from, eye_from, target_to, eye_to, duration});
    }
    void camera_release() override { ++releases; }
    void set_hud_enabled(uint32_t b) override { status_.hud_enabled = b; }
    void log(std::string_view line) override { lines.emplace_back(line); }
    void finish(restta::mission::MissionOutcome o, std::string_view reason) override {
        if (outcome != restta::mission::MissionOutcome::Running) return;
        outcome = o;
        outcome_reason = std::string(reason);
        outcome_tick = events_.tick();
    }

private:
    restta::mission::LevelEntry level_;
    restta::game::units::UnitList units_;
    restta::game::EventQueue events_;
    restta::MsvcRand rng_{1};
    restta::mission::MissionStatus status_;
};

}  // namespace c1test

}  // namespace
