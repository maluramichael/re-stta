// POSIX-Teil der Plattformschicht ohne Fenster (Linux, macOS): Zeit, Dateisystem. Teil von restta_core.
#include "platform/platform.h"

#include <unistd.h>

#include <climits>
#include <cstdlib>

namespace restta::platform {

std::string current_dir() {
    char buf[PATH_MAX];
    if (!getcwd(buf, sizeof buf)) return "./";
    std::string dir(buf);
    if (dir.empty() || dir.back() != '/') dir += '/';
    return dir;
}

std::string user_config_dir() {
    const auto env = [](const char* name) -> std::string {
        const char* v = std::getenv(name);
        return v ? std::string(v) : std::string();
    };
    const auto with_slash = [](std::string d) {
        if (!d.empty() && d.back() != '/') d += '/';
        return d;
    };
    const std::string home = env("HOME");
#ifdef __APPLE__
    if (home.empty()) return {};
    return with_slash(home) + "Library/Application Support/restta/";
#else
    const std::string xdg = env("XDG_CONFIG_HOME");
    if (!xdg.empty() && xdg.front() == '/') return with_slash(xdg) + "restta/";  // XDG: nur absolute Pfade gelten
    if (home.empty()) return {};
    return with_slash(home) + ".config/restta/";
#endif
}

bool set_env(const char* name, const char* value) {
    if (!value || !*value) return unsetenv(name) == 0;
    return setenv(name, value, 1) == 0;
}

}  // namespace restta::platform
