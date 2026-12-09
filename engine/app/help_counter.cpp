// Zähler für die Hilfen eines Laufs (app/help_counter.h).
#include "app/help_counter.h"

#include <algorithm>

namespace restta::app {

std::string_view help_kind_name(HelpKind kind) {
    switch (kind) {
        case HelpKind::FixedSeed:
            return "fester Seed";
        case HelpKind::DirectStart:
            return "Direktstart";
        case HelpKind::DataTamper:
            return "Eingriff in Daten";
        case HelpKind::Cheat:
            return "Cheat";
        case HelpKind::Insight:
            return "Zustandswissen";
    }
    return "?";
}

bool HelpCounter::add(HelpKind kind, std::string_view what) {
    const bool known =
        std::any_of(items_.begin(), items_.end(), [&](const Help& h) { return h.kind == kind && h.what == what; });
    if (known) return false;
    items_.push_back(Help{kind, std::string(what)});
    return true;
}

void HelpCounter::add_from_command_line(const CommandLine& cl) {
    if (cl.seed) {
        const bool autopilot = cl.autopilot_seed && cl.autopilot_seed == cl.seed;  // sonst gilt --seed
        add(HelpKind::FixedSeed, std::string(autopilot ? "-autopilot-seed " : "--seed ") + std::to_string(*cl.seed));
    }
    if (!cl.mission.empty()) add(HelpKind::DirectStart, "--mission " + cl.mission);
    if (cl.sweep > 0) add(HelpKind::DirectStart, "--sweep");
    if (!cl.replay_path.empty()) add(HelpKind::DirectStart, "--replay");
    if (!cl.platoon_path.empty()) add(HelpKind::DataTamper, "--platoon " + cl.platoon_path);
}

bool HelpCounter::add_cheat(std::string_view command) {
    return add(HelpKind::Cheat, command);
}

void HelpCounter::merge(const HelpCounter& other) {
    for (const Help& h : other.items_) add(h.kind, h.what);
}

int HelpCounter::count(HelpKind kind) const {
    return static_cast<int>(
        std::count_if(items_.begin(), items_.end(), [kind](const Help& h) { return h.kind == kind; }));
}

std::string HelpCounter::summary() const {
    std::string out = "Hilfen: " + std::to_string(count());
    std::string parts;
    for (const HelpKind kind :
         {HelpKind::FixedSeed, HelpKind::DirectStart, HelpKind::DataTamper, HelpKind::Cheat, HelpKind::Insight}) {
        const int n = count(kind);
        if (n == 0) continue;
        if (!parts.empty()) parts += ", ";
        parts += std::string(help_kind_name(kind)) + " " + std::to_string(n);
    }
    if (!parts.empty()) out += " (" + parts + ")";
    return out;
}

}  // namespace restta::app
