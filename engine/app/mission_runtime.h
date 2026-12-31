// Laufzeitzustand des Einsatzes ohne GL (app/mission_scene.h, Kopf): Phasen eines Ticks, MissionRuntime und
// strike_team_centre, vollständig inline und in Tests direkt nutzbar.
#pragma once

#include "core/frame_clock.h"
#include "core/random.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/commands.h"
#include "mission/mission_result.h"
#include "mission/script.h"
#include "mission/sim_hash.h"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace restta::app {

// Phasen eines Ticks im Einsatz (architektur.md 3): Input, dann die Welt-Phasen A bis E (app::Phase::WorldA..E).
enum class MissionStage : uint8_t { Input, A, B, C, D, E };
inline constexpr int kMissionStageCount = 6;
// Was die Systeme eines Einsatzes teilen (architektur.md 6: gehört dem Einsatz, endet mit ihm): Einheiten, Ereignisse,
// Zufall (eine Instanz je Einsatz, Entscheidung 13.12), Zustand der Missionssteuerung und die Befehle an die
// Einheiten. Dazu je Phase eine Liste von Einhängern in Reihenfolge des Anmeldens (Abmelden auch aus einem laufenden
// Einhänger heraus).
class MissionRuntime {
public:
    using StageFn = std::function<void(const FrameTime& t)>;

    MissionRuntime(std::string level, uint32_t seed) : rng_(seed), seed_(seed) { status_.level = std::move(level); }
    MissionRuntime(const MissionRuntime&) = delete;
    MissionRuntime& operator=(const MissionRuntime&) = delete;
    MissionRuntime(MissionRuntime&&) = delete;
    MissionRuntime& operator=(MissionRuntime&&) = delete;
    ~MissionRuntime() = default;

    game::units::UnitList& units() { return units_; }
    const game::units::UnitList& units() const { return units_; }
    game::EventQueue& events() { return events_; }
    const game::EventQueue& events() const { return events_; }
    MsvcRand& rng() { return rng_; }
    const MsvcRand& rng() const { return rng_; }
    mission::MissionStatus& status() { return status_; }
    const mission::MissionStatus& status() const { return status_; }
    mission::DirectCommandSink& commands() { return commands_; }
    const mission::DirectCommandSink& commands() const { return commands_; }

    // The burning ground belongs to the weapons (MissionSystems), the hash of the state counts it.
    void set_fire_source(std::function<mission::FireState()> source) { fires_ = std::move(source); }
    uint64_t sim_hash() const {
        return mission::sim_hash(units_, rng_.state(), events_.next_seq() - 1,
                                 fires_ ? fires_() : mission::FireState{});
    }

    uint32_t seed() const { return seed_; }
    uint64_t tick() const { return tick_; }
    // Ausgang des Einsatzes: ein von außen verlangtes Ende (request_end) vor dem Stand der Steuerung
    // (MissionStatus::outcome, den MissionSystems je Tick in Phase D aus der Steuerung kopiert; ein Setzen dort würde
    // überschrieben).
    mission::MissionOutcome outcome() const {
        return requested_ != mission::MissionOutcome::Running ? requested_ : status_.outcome;
    }
    // Ende von außen verlangen (seit Welle 7, w7-ablauf: --sweep endet nach N Ticks mit Neustart, 13.19). Nur das erste
    // Verlangen zählt, Running ist ohne Wirkung. Der Einsatz-Task sieht es nach dem Tick über MissionScene::outcome.
    void request_end(mission::MissionOutcome o) {
        if (o != mission::MissionOutcome::Running && requested_ == mission::MissionOutcome::Running) requested_ = o;
    }
    bool end_requested() const { return requested_ != mission::MissionOutcome::Running; }
    // Ergebnis für die Nachbesprechung (mission/mission_result.h) mit dem Ausgang aus outcome(): bei einem verlangten
    // Ende stünde in status.outcome noch Running.
    mission::MissionResult result(bool training) const {
        mission::MissionStatus s = status_;
        s.outcome = outcome();
        mission::MissionResult r = mission::make_mission_result(units_, s, training);
        r.mod_save = mod_save_;
        return r;
    }
    // The mod data of the save while this mission runs (mods/mod_store.h).
    void set_mod_save(std::shared_ptr<game_data::ModSave> save) { mod_save_ = std::move(save); }

    // Anfang eines Ticks (Phase Input, architektur.md 14 Verbindungen 2): EventQueue::begin_tick. Mehrfach im selben
    // Tick ohne Wirkung (die Szene ruft es auch in Phase A, falls die Eingabe gesperrt war).
    void begin_tick(uint64_t tick) {
        if (begun_ && tick == tick_) return;
        begun_ = true;
        tick_ = tick;
        events_.begin_tick(tick);
    }

    uint32_t add(MissionStage stage, StageFn fn) {
        const uint32_t h = next_++;
        hooks_[static_cast<size_t>(stage)].push_back(Hook{h, true, std::move(fn)});
        return h;
    }
    void remove(uint32_t handle) {
        for (auto& list : hooks_)
            for (Hook& e : list)
                if (e.handle == handle) e.alive = false;
        if (depth_ == 0) compact();
    }
    size_t count(MissionStage stage) const {
        size_t n = 0;
        for (const Hook& e : hooks_[static_cast<size_t>(stage)]) n += e.alive ? 1 : 0;
        return n;
    }
    // Alle Einhänger der Phase; neue, die währenddessen dazukommen, erst ab dem nächsten Aufruf.
    void run(MissionStage stage, const FrameTime& t) {
        auto& list = hooks_[static_cast<size_t>(stage)];
        ++depth_;
        const size_t n = list.size();
        for (size_t i = 0; i < n && i < list.size(); ++i) {
            if (!list[i].alive || !list[i].fn) continue;
            const StageFn fn = list[i].fn;
            fn(t);
        }
        if (--depth_ == 0) compact();
    }

private:
    struct Hook {
        uint32_t handle = 0;
        bool alive = true;
        StageFn fn;
    };
    void compact() {
        for (auto& list : hooks_) {
            size_t w = 0;
            for (size_t r = 0; r < list.size(); ++r)
                if (list[r].alive) {
                    // Nicht auf sich selbst verschieben: ein std::function nach Selbstzuweisung ist in libc++ leer.
                    if (w != r) list[w] = std::move(list[r]);
                    ++w;
                }
            list.resize(w);
        }
    }

    // Reihenfolge zählt: commands_ hält Referenzen auf units_ und events_.
    game::units::UnitList units_;
    game::EventQueue events_;
    MsvcRand rng_;
    mission::MissionStatus status_;
    mission::DirectCommandSink commands_{units_, &events_};
    uint32_t seed_ = 1;
    uint64_t tick_ = 0;
    bool begun_ = false;
    mission::MissionOutcome requested_ = mission::MissionOutcome::Running;
    std::function<mission::FireState()> fires_;
    std::shared_ptr<game_data::ModSave> mod_save_;
    std::array<std::vector<Hook>, kMissionStageCount> hooks_;
    uint32_t next_ = 1;
    int depth_ = 0;
};

// Ziel der Startpose über dem Strike-Team (architektur.md 14 Verbindungen 4, Entscheidung 13.9: "ab Meilenstein 6
// folgt die Kamera dem Strike-Team"): Mitte der lebenden Einheiten der Partei Human mit Platz im Zug
// (platoon_slot >= 0, misscont_create_units_4f00e0). Leer ohne solche Einheiten (dann gilt 13.9 ohne Einheiten).
// Die Mitte ist vermutet: Das Original setzt die Kamera über die Gruppe (camera_update_47bfa0 mit Auswahl), die
// genaue Regel liefert GameCamera::set_members (w6-einsatzeinheiten).
inline std::optional<vec3> strike_team_centre(const game::units::UnitList& units) {
    vec3 sum;
    int n = 0;
    units.for_each([&](const game::units::Unit& u) {
        if (!u.alive() || u.side != game::units::Side::Human || u.platoon_slot < 0) return;
        sum = sum + u.position;
        ++n;
    });
    if (n == 0) return std::nullopt;
    const float k = 1.0f / static_cast<float>(n);
    return vec3{sum.x * k, sum.y * k, sum.z * k};
}

}  // namespace restta::app
