// Time per system of a tick, for restta_simbench (docs/engine/scale.md). Off (one branch per scope) until a collector
// is set. Game thread only. A zone counts its own time: what a nested zone takes goes to that zone, so the columns of
// one tick add up.
#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>

namespace restta::prof {

enum class Zone : uint8_t {
    Movement,
    Separation,  // neighbour checks of the movement
    Paths,       // path search
    Projectiles,
    BugAi,
    Bugholes,
    Weapons,
    TargetSearch,  // weapons and bug AI
    SightCheck,
    Specials,  // tech, specialists, air strikes, mines, turrets, cloak, medevac, sniper, spy cam
    Script,    // mission script, sequences, retrieval, signals
    Hud,
    Effects,  // effects, sound, animation state
    Count
};

inline constexpr size_t kZones = static_cast<size_t>(Zone::Count);
inline constexpr std::array<const char*, kZones> kZoneNames{
    "movement",      "separation",  "paths",    "projectiles", "bug ai", "bugholes", "weapons",
    "target search", "sight check", "specials", "script",      "hud",    "effects"};

struct Totals {
    std::array<uint64_t, kZones> ns{};
    std::array<uint64_t, kZones> calls{};
};

class Scope {
public:
    // Collector of the run; nullptr switches the zones off.
    static void collect(Totals* totals) { collector = totals; }

    explicit Scope(Zone zone) : zone_(zone), on_(collector != nullptr) {
        if (!on_) return;
        parent_ = innermost;
        innermost = this;
        start_ = std::chrono::steady_clock::now();
    }
    ~Scope() {
        if (!on_) return;
        const auto spent = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - start_).count());
        innermost = parent_;
        if (parent_) parent_->nested_ += spent;
        if (!collector) return;
        collector->ns[static_cast<size_t>(zone_)] += spent - nested_;
        ++collector->calls[static_cast<size_t>(zone_)];
    }
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;
    Scope(Scope&&) = delete;
    Scope& operator=(Scope&&) = delete;

private:
    static inline Totals* collector = nullptr;
    static inline Scope* innermost = nullptr;
    Zone zone_;
    bool on_;
    Scope* parent_ = nullptr;
    uint64_t nested_ = 0;
    std::chrono::steady_clock::time_point start_;
};

}  // namespace restta::prof
