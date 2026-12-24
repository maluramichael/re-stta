// Is this the folder of an installed game? Used by the engine (find_game_dir) and by restta-launcher.
#pragma once

#include <string>

namespace restta::app {

// The folders of Locale/, units/ and missions/ that dir lacks (names without regard to case), as "Locale, units";
// empty for a game folder. dir is a native path.
std::string missing_game_folders(const std::string& dir);

bool looks_like_game_dir(const std::string& dir);

}  // namespace restta::app
