// Die Attrappe des Missionsrahmens für die Tests der Kapitelskripte (test_chapter_host.h baut den Lauf darauf).
// Anonymer Namensraum, damit jede Testdatei ihre eigene Kopie bekommt (architektur.md 7).
#pragma once

#include "test.h"

#include "core/files.h"
#include "core/random.h"
#include "mission/level_table.h"
#include "mission/retrieval.h"
#include "mission/script.h"
#include "mission/scripts/chapter_script.h"
#include "nav/nav_mesh.h"
#include "test_chapter_tables.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <map>
#include <span>
#include <string>
#include <vector>

namespace {

namespace chaptertest {

using restta::vec3;
using restta::game::EventKind;
using restta::game::GameEvent;
using restta::game::units::kNoUnit;
using restta::game::units::Side;
using restta::game::units::TypeId;
using restta::game::units::Unit;
using restta::game::units::UnitId;
using restta::game::units::UnitKind;
namespace mission = restta::mission;
namespace files = restta::files;
namespace nav = restta::nav;
using restta::mission::scripts::kBugholeOnlyFirst;
using restta::mission::scripts::kBugholeOnlyLast;

constexpr double kTick = 1.0 / 30;

// Was die Attrappe festhält, öffentlich zum Auswerten in den Tests.
struct HostRecord {
    nav::NavMesh* mesh = nullptr;
    bool with_locale = false;
    std::map<std::string, vec3> nodes;
    std::vector<mission::SpawnRequest> spawns;
    std::vector<UnitId> spawned;
    std::vector<UnitId> removed;
    std::vector<int> objectives;
    std::vector<int> dialogues;
    std::map<int, std::string> dialogue_names;
    mission::DialogueDef last_def;
    std::vector<int> music;
    std::vector<int> effects;
    std::vector<double> camera_moves;
    int camera_releases = 0;
    std::vector<std::string> lines;
    mission::MissionOutcome outcome = mission::MissionOutcome::Running;
    std::string outcome_reason;
    int finish_calls = 0;
};

class FakeHost final : public HostRecord, public mission::ScriptHost {
public:
    restta::game::units::UnitList& units() override { return units_; }
    restta::game::EventQueue& events() override { return events_; }
    restta::MsvcRand& rng() override { return rng_; }
    const mission::LevelEntry& level() const override { return level_; }
    mission::MissionStatus& status() override { return status_; }
    nav::NavMesh* nav() override { return mesh; }
    restta::world::World* world() override { return nullptr; }
    uint64_t tick() const override { return events_.tick(); }
    UnitId spawn(const mission::SpawnRequest& req) override {
        Unit u;
        u.type = req.type;
        u.side = req.side;
        u.model = req.model;
        u.label = req.label;
        u.flags = req.flags;
        u.kind = req.side == Side::Human ? UnitKind::Soldier : UnitKind::Bug;
        u.place(req.position, req.yaw);
        spawns.push_back(req);
        const UnitId id = units_.add(u);
        spawned.push_back(id);
        return id;
    }
    bool remove(UnitId id) override {
        removed.push_back(id);
        return units_.remove(id);
    }
    std::optional<vec3> node_position(std::string_view note) const override {
        if (mesh) {
            const nav::NodeIndex n = mesh->find_by_note(note);
            if (n != nav::kNoIndex) return mesh->node(n).pos;
            return std::nullopt;
        }
        for (const auto& [k, v] : nodes)
            if (files::iequals(k, note)) return v;
        return std::nullopt;
    }
    void show_objective(int line) override {
        status_.objective_line = line;
        status_.objective_text.clear();
        objectives.push_back(line);
    }
    void play_dialogue(int number, std::string_view name, const mission::DialogueDef& def) override {
        dialogues.push_back(number);
        dialogue_names[number] = std::string(name);
        last_def = def;
        status_.dialogue = std::string(name);
    }
    void play_music(int track) override { music.push_back(track); }
    void play_effect(int effect, std::optional<vec3>) override { effects.push_back(effect); }
    // NOLINTNEXTLINE(readability-function-size): Signatur der Schnittstelle mission::ScriptHost
    void camera_move(vec3, vec3, vec3, vec3, double duration) override { camera_moves.push_back(duration); }
    void camera_release() override { ++camera_releases; }
    void set_hud_enabled(uint32_t b) override { status_.hud_enabled = b; }
    void log(std::string_view line) override { lines.emplace_back(line); }
    void finish(mission::MissionOutcome o, std::string_view reason) override {
        ++finish_calls;
        if (outcome != mission::MissionOutcome::Running) return;
        outcome = o;
        outcome_reason = std::string(reason);
    }
    std::string locale_text(int line) const override {
        return with_locale ? "L" + std::to_string(line) : std::string();
    }

private:
    mission::LevelEntry level_{};
    restta::game::units::UnitList units_;
    restta::game::EventQueue events_;
    restta::MsvcRand rng_{1};
    mission::MissionStatus status_;
};

}  // namespace chaptertest

}  // namespace
