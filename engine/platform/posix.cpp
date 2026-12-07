// POSIX-Teil der Plattformschicht ohne Fenster (Linux, macOS): Zeit, Dateisystem. Teil von restta_core.
#include "platform/platform.h"

#include <dirent.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include <cerrno>
#include <climits>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

namespace restta::platform {

double now_seconds() {
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<double>(ts.tv_sec) + static_cast<double>(ts.tv_nsec) * 1e-9;
}

void sleep_ms(int ms) {
    if (ms <= 0) return;
    timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = static_cast<long>(ms % 1000) * 1000000L;
    while (nanosleep(&ts, &ts) == -1 && errno == EINTR) {
    }
}

PathKind path_kind(const std::string& path) {
    struct stat st;
    if (stat(path.c_str(), &st) != 0) return PathKind::None;
    return S_ISDIR(st.st_mode) ? PathKind::Dir : PathKind::File;
}

bool file_exists(const std::string& path) {
    return path_kind(path) != PathKind::None;
}

bool list_dir(const std::string& dir, std::vector<DirEntry>& out) {
    DIR* d = opendir(dir.empty() ? "." : dir.c_str());
    if (!d) return false;
    std::string base = dir;
    if (!base.empty() && base.back() != '/') base += '/';
    while (dirent* e = readdir(d)) {
        const char* n = e->d_name;
        if (n[0] == '.' && (n[1] == 0 || (n[1] == '.' && n[2] == 0))) continue;
        bool is_dir = false;
#ifdef DT_DIR
        if (e->d_type == DT_DIR)
            is_dir = true;
        else if (e->d_type == DT_UNKNOWN || e->d_type == DT_LNK)
            is_dir = path_kind(base + n) == PathKind::Dir;
#else
        is_dir = path_kind(base + n) == PathKind::Dir;
#endif
        out.push_back({n, is_dir});
    }
    closedir(d);
    return true;
}

bool make_dir(const std::string& path) {
    return mkdir(path.c_str(), 0755) == 0 || errno == EEXIST;
}
bool remove_file(const std::string& path) {
    return unlink(path.c_str()) == 0;
}
bool rename_file(const std::string& from, const std::string& to) {
    return std::rename(from.c_str(), to.c_str()) == 0;
}
bool remove_dir(const std::string& path) {
    return rmdir(path.c_str()) == 0;
}

std::string exe_dir() {
    std::string path;
#ifdef __APPLE__
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    path.resize(size);
    if (_NSGetExecutablePath(path.data(), &size) != 0) path.clear();
    path = path.c_str();
    char real[PATH_MAX];
    if (!path.empty() && realpath(path.c_str(), real)) path = real;
#else
    char buf[PATH_MAX];
    const ssize_t n = readlink("/proc/self/exe", buf, sizeof buf - 1);
    if (n > 0) path.assign(buf, static_cast<size_t>(n));
#endif
    const size_t slash = path.find_last_of('/');
    return slash == std::string::npos ? current_dir() : path.substr(0, slash + 1);
}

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
