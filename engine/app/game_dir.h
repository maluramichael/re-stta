// Is this the folder of an installed game? Used by the engine (find_game_dir) and by restta-launcher.
#pragma once

#include <string>

namespace restta::app {

// The folder has Locale/, units/ and missions/ (names without regard to case). dir is a native path.
bool looks_like_game_dir(const std::string& dir);

}  // namespace restta::app
