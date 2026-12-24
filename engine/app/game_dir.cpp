// app/game_dir.h.
#include "app/game_dir.h"

#include "core/files.h"

namespace restta::app {

std::string missing_game_folders(const std::string& dir) {
    const files::FileSystem fs(dir);
    std::string missing;
    for (const char* folder : {"Locale", "units", "missions"})
        if (!fs.is_dir(folder)) missing += (missing.empty() ? "" : ", ") + std::string(folder);
    return missing;
}

bool looks_like_game_dir(const std::string& dir) {
    return missing_game_folders(dir).empty();
}

}  // namespace restta::app
