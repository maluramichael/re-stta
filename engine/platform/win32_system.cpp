// Win32-Teil der Plattformschicht ohne Fenster (ab Windows XP): Zeit, Dateisystem. Teil von restta_core.
#include "platform/platform.h"

#include <windows.h>

#include <cstdlib>

namespace restta::platform {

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
