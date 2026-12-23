// app/game_dir.h.
#include "app/game_dir.h"

#include "core/files.h"

namespace restta::app {

bool looks_like_game_dir(const std::string& dir) {
    const files::FileSystem fs(dir);
    return fs.is_dir("Locale") && fs.is_dir("units") && fs.is_dir("missions");
}

}  // namespace restta::app
