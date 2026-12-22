// Win32-Teil der Plattformschicht ohne Fenster (ab Windows XP): Zeit, Dateisystem. Teil von restta_core.
#include "platform/platform.h"

#include <windows.h>

#include <cstdlib>

namespace restta::platform {

double now_seconds() {
    static const double freq = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return static_cast<double>(f.QuadPart);
    }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) / freq;
}

void sleep_ms(int ms) {
    Sleep(ms > 0 ? static_cast<DWORD>(ms) : 0);
}

PathKind path_kind(const std::string& path) {
    const DWORD a = GetFileAttributesA(path.c_str());
    if (a == INVALID_FILE_ATTRIBUTES) return PathKind::None;
    return (a & FILE_ATTRIBUTE_DIRECTORY) ? PathKind::Dir : PathKind::File;
}

bool file_exists(const std::string& path) {
    return path_kind(path) != PathKind::None;
}

bool list_dir(const std::string& dir, std::vector<DirEntry>& out) {
    std::string pattern = dir;
    if (!pattern.empty() && pattern.back() != '\\' && pattern.back() != '/') pattern += '\\';
    pattern += '*';
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pattern.c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return GetLastError() == ERROR_FILE_NOT_FOUND;  // leerer Ordner
    do {
        const char* n = fd.cFileName;
        if (n[0] == '.' && (n[1] == 0 || (n[1] == '.' && n[2] == 0))) continue;
        out.push_back({n, (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0});
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    return true;
}

bool make_dir(const std::string& path) {
    return CreateDirectoryA(path.c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS;
}

bool remove_file(const std::string& path) {
    return DeleteFileA(path.c_str()) != 0;
}
bool rename_file(const std::string& from, const std::string& to) {
    return MoveFileExA(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
}
bool remove_dir(const std::string& path) {
    return RemoveDirectoryA(path.c_str()) != 0;
}

std::string exe_dir() {
    char path[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    const std::string dir(path);
    return dir.substr(0, dir.find_last_of("\\/") + 1);
}

std::string current_dir() {
    char path[MAX_PATH] = {};
    const DWORD n = GetCurrentDirectoryA(MAX_PATH, path);
    std::string dir(path, n < MAX_PATH ? n : 0);
    if (!dir.empty() && dir.back() != '\\' && dir.back() != '/') dir += '\\';
    return dir;
}

std::string user_config_dir() {
    // %APPDATA% (Roaming) gibt es ab Windows 2000; GetEnvironmentVariableA statt SHGetFolderPath, damit restta_core
    // ohne shell32 auskommt.
    char path[MAX_PATH] = {};
    const DWORD n = GetEnvironmentVariableA("APPDATA", path, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) return {};
    std::string dir(path, n);
    if (dir.back() != '\\' && dir.back() != '/') dir += '\\';
    return dir + "restta\\";
}

bool set_env(const char* name, const char* value) {
    // _putenv_s ändert die Umgebung der CRT (std::getenv) und des Prozesses (Kindprozesse erben sie); leerer Wert
    // löscht die Variable. Gibt es in der statischen CRT ab XP.
    return _putenv_s(name, value ? value : "") == 0;
}

}  // namespace restta::platform
