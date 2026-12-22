// Saves of the last green autopilot run (app/route_states.h).
#include "app/route_states.h"

#include "app/route.h"
#include "game_data/platoon_file.h"

#include <utility>

namespace restta::app {

namespace {

bool valid_slot(int slot) {
    return slot >= 1 && slot <= route::kSaveSlots;
}

debug::Outcome outcome_of(const RouteStates::Failure& failure) {
    return failure.empty() ? debug::Outcome::done() : debug::Outcome::failed("route_state: " + failure);
}

debug::Outcome run_command(RouteStates& states, const debug::Args& args, const std::function<void()>& changed) {
    if (args.size() == 1 && args[0] == "keep") return outcome_of(states.keep());
    const std::optional<int> slot = args.integer(2);
    if (args.size() == 3 && slot && args[0] == "store") return outcome_of(states.store(args[1], *slot));
    if (args.size() == 3 && slot && args[0] == "load") {
        const RouteStates::Failure failure = states.load(args[1], *slot);
        if (failure.empty() && changed) changed();
        return outcome_of(failure);
    }
    return debug::Outcome::failed("route_state store|load ABSCHNITT PLATZ oder route_state keep");
}

}  // namespace

RouteStates::RouteStates(const std::string& save_dir, std::optional<uint32_t> seed)
    : files_(save_dir), folder_("autopilot/seed-" + (seed ? std::to_string(*seed) : std::string("clock")) + "/") {}

std::string RouteStates::path_of(std::string_view section) const {
    return folder_ + std::string(section) + ".plt";
}

RouteStates::Failure RouteStates::store(std::string_view section, int slot) {
    if (!route::valid_section_name(section) || !valid_slot(slot)) return "Abschnitt oder Platz ungültig";
    const std::string save(game_data::platoon_path(slot));
    files_.clear_cache();  // the front end wrote the save through its own file layer
    std::optional<std::vector<uint8_t>> bytes = files_.read_all(save);
    if (!bytes || bytes->empty()) return "Spielstand " + save + " nicht lesbar";
    pending_.insert_or_assign(std::string(section), std::move(*bytes));
    return {};
}

RouteStates::Failure RouteStates::keep() {
    for (const auto& [section, bytes] : pending_)
        if (!files_.write_all(path_of(section), bytes)) return "nicht geschrieben: " + path_of(section);
    pending_.clear();
    return {};
}

RouteStates::Failure RouteStates::load(std::string_view section, int slot) {
    if (!route::valid_section_name(section) || !valid_slot(slot)) return "Abschnitt oder Platz ungültig";
    files_.clear_cache();
    const std::optional<std::vector<uint8_t>> bytes = files_.read_all(path_of(section));
    if (!bytes || bytes->empty())
        return "kein Stand " + path_of(section) + ", zuerst mit derselben Saat grün vom Start bis hierher spielen";
    const std::string save(game_data::platoon_path(slot));
    if (!files_.write_all(save, *bytes)) return "nicht geschrieben: " + save;
    return {};
}

void add_route_state_command(debug::Registry& registry, std::function<RouteStates*()> states,
                             std::function<void()> changed) {
    registry.add("route_state", "route_state store|load ABSCHNITT PLATZ, route_state keep: Stände des Autopiloten",
                 [states = std::move(states), changed = std::move(changed)](const debug::Args& args, debug::Output&) {
                     RouteStates* s = states();
                     if (!s) return debug::Outcome::failed("route_state: kein Ordner für Spielstände");
                     return run_command(*s, args, changed);
                 });
}

}  // namespace restta::app
