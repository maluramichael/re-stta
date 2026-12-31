// app/game_dir.h.
#include "app/game_dir.h"

#include "core/files.h"
#include "platform/platform.h"

#include <cstdlib>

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

std::string find_game_dir(const std::string& data_dir) {
    if (!data_dir.empty()) return data_dir;
    const char* env = std::getenv("RESTTA_DATA");
    return choose_game_dir("", platform::exe_dir(), env ? env : "", platform::current_dir());
}

std::string choose_game_dir(const std::string& data_dir, const std::string& exe_dir, const std::string& env_data,
                            const std::string& current_dir) {
    if (!data_dir.empty()) return data_dir;
    if (looks_like_game_dir(exe_dir)) return exe_dir;
    if (!env_data.empty() && looks_like_game_dir(env_data)) return env_data;
    return current_dir;
}

}  // namespace restta::app
