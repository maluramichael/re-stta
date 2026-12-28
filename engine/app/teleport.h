// Teleporter for testers (F10 menu, tab Teleporter, only with [Game] Cheats=1): the levels a jump can reach and the
// squad it starts with. The squad lives in memory only, a jump never writes a saved game. No counterpart in the
// original.
#pragma once

#include "app/mission_host.h"
#include "core/files.h"
#include "core/result.h"
#include "game/platoon_rules.h"
#include "game_data/locale.h"
#include "mission/level_table.h"

#include <cstdint>
#include <string>
#include <vector>

namespace restta::app {

// What the squad has after a jump. Carried: the saved platoon of the campaign (platoons/inplay.plt; a training level
// its own platoons/training.plt), without one as a new game. NewGame: a new platoon as the game makes it. Everything:
// that with every soldier at the top rank, every upgrade and the best suit the chapter allows.
enum class TeleportKit : uint8_t { Carried, NewGame, Everything };
inline constexpr int kTeleportKits = 3;

// The levels of the level table (0x596478) whose folder missions/<name> the installation has, in campaign order.
std::vector<const mission::LevelEntry*> teleport_levels(const files::FileSystem& fs);

// Menu label: "C1M2  <title>" with the title from the locale table where the level has one.
std::string teleport_label(const mission::LevelEntry& level, const game_data::LocaleTable& locale);

struct TeleportRequest {
    const mission::LevelEntry& level;
    TeleportKit kit = TeleportKit::Carried;
    uint32_t seed = 0;
    const game::PlatoonRules* rules = nullptr;  // of the mods
};
Result<MissionPlatoon> teleport_platoon(const files::FileSystem& fs, const game_data::LocaleTable& locale,
                                        const TeleportRequest& req, Diagnostics* diag = nullptr);

}  // namespace restta::app
