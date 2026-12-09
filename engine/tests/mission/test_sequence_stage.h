// Gemeinsamer Prüfstand der Tests des Sequenzabspielers (test_sequence_actors.cpp, test_sequence_collapse.cpp): echte
// UnitList und EventQueue, Hooks als Lambdas, Lader aus Texten im Speicher. Anonymer Namensraum: jede Testdatei bekommt
// ihre eigene Kopie (architektur.md 7).
#pragma once

#include "test.h"

#include "game/events.h"
#include "game/units/unit.h"
#include "mission/sequence_player.h"
#include "world/sse_file.h"

#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace {

namespace seqtest {

namespace units = restta::game::units;
using restta::Error;
using restta::Result;
using restta::vec3;
using restta::game::EventKind;
using restta::game::GameEvent;
using restta::mission::CameraLook;
using restta::mission::SequencePlayer;
using restta::mission::SpawnRequest;

constexpr double kTick = 1.0 / 30.0;

// Kopf einer Sequenzdatei mit Länge in Ticks (1/160 s) und Zahl der Einträge.
inline std::string def(int length, int count) {
    return "[Definition]\nName=\"probe.max\"\nLength=" + std::to_string(length) +
           "\nNumComponents=" + std::to_string(count) + "\n";
}

// Zustand und Schritte, die jeder Prüfstand braucht; die Hooks und der Lader sind Sache der Ableitung.
struct StageBase {
    units::UnitList units;
    restta::game::EventQueue q;
    uint64_t cursor = 0;
    uint64_t tick = 0;
    std::vector<GameEvent> got;
    std::vector<std::optional<CameraLook>> cameras;
    std::vector<SpawnRequest> spawned;
    std::vector<units::UnitId> spawned_ids;
    std::vector<units::UnitId> removed;
    std::map<std::string, std::string> texts;
    std::unique_ptr<SequencePlayer> player;

    StageBase() { q.begin_tick(++tick); }

    // Hooks für Entfernen und Kamera; spawn und die übrigen setzt die Ableitung.
    SequencePlayer::Hooks common_hooks() {
        SequencePlayer::Hooks h;
        h.remove = [this](units::UnitId id) {
            removed.push_back(id);
            return units.remove(id);
        };
        h.camera = [this](std::optional<CameraLook> l) { cameras.push_back(l); };
        return h;
    }
    // Einheit für den Spawn r anlegen (u trägt nur noch Art und Besonderheiten des Prüfstands) und merken.
    units::UnitId add_spawned(const SpawnRequest& r, units::Unit u) {
        spawned.push_back(r);
        u.type = r.type;
        u.side = r.side;
        u.flags = r.flags;
        u.model = r.model;
        const units::UnitId id = units.add(u);
        units.find(id)->place(r.position, r.yaw);
        spawned_ids.push_back(id);
        return id;
    }
    // Lader aus den Texten im Speicher.
    Result<restta::world::SseFile> load_text(std::string_view path) const {
        const auto it = texts.find(std::string(path));
        if (it == texts.end()) return Error{"fehlt: " + std::string(path)};
        return restta::world::parse_sse(it->second);
    }
    void step() {
        player->tick(kTick);
        q.read(cursor, [&](const GameEvent& e) { got.push_back(e); });
        q.begin_tick(++tick);
    }
    void steps(int n) {
        for (int i = 0; i < n; ++i) step();
    }
    int count(EventKind k) const {
        return static_cast<int>(std::count_if(got.begin(), got.end(), [k](const GameEvent& e) { return e.kind == k; }));
    }
};

}  // namespace seqtest

}  // namespace
