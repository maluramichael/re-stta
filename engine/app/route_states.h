// Saves of the last green autopilot run, one per section (RST-3984, handbook 30 "Gezielt testen"): with them
// -autopilot-from enters a route in the middle, with the platoon the player would have there.
//
// A route saves after each section to one of ten slots, which later sections use again. The translated script therefore
// also calls (app/route.h, only there: the route reader rejects the verb in a .route file):
//   route_state store SECTION SLOT   remember platoons/sg<SLOT>.plt as the state after SECTION
//   route_state keep                 the run is green: write the remembered states
//   route_state load SECTION SLOT    put the kept state after SECTION into platoons/sg<SLOT>.plt
// Files: <folder of the saves>/autopilot/seed-<N>/<SECTION>.plt (seed-clock without a fixed seed). A seed only uses its
// own states: with those of another seed the partial run would not repeat the full one.
#pragma once

#include "core/debug_commands.h"
#include "core/files.h"

#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace restta::app {

class RouteStates {
public:
    // Empty: done. Otherwise the reason of the failure.
    using Failure = std::string;

    RouteStates(const std::string& save_dir, std::optional<uint32_t> seed);

    Failure store(std::string_view section, int slot);
    Failure keep();
    Failure load(std::string_view section, int slot);
    // Path below the folder of the saves.
    std::string path_of(std::string_view section) const;

private:
    files::FileSystem files_;
    std::string folder_;
    std::map<std::string, std::vector<uint8_t>, std::less<>> pending_;
};

// Adds route_state to registry. states is asked at each call (the folder of the saves is known only after the start),
// changed runs after a save was written past the file layer of the engine.
void add_route_state_command(debug::Registry& registry, std::function<RouteStates*()> states,
                             std::function<void()> changed);

}  // namespace restta::app
