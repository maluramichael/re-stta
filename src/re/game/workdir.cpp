// Arbeitsverzeichnis setzen. Beleg: ghidra/dump.py 0x533b60 (Aufrufer u.a. engine_init 0x533910),
// Fehlerbild in stta-community-patch/docs/testaufbau.md ("kein Punkt im Ordnernamen").
#include "re.h"

#include <windows.h>
#include <direct.h>
#include <shlwapi.h>

#include <cstdlib>
#include <cstring>

#pragma comment(lib, "shlwapi.lib")

namespace {
char (&g_working_dir)[MAX_PATH] = re::global<char[MAX_PATH]>(0x5bc840);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
}  // namespace

// Setzt das Arbeitsverzeichnis auf den Ordner von path (Datei) oder auf path selbst (Ordner).
// Das Original nimmt den letzten Pfadteil nur als Ordner, wenn er keine Endung hat. ABWEICHUNG: Ist path ein
// vorhandener Ordner, bleibt er vollständig, auch mit Punkt im Namen (z.B. "STTA v1.1"); im Original landete das
// Spiel dann im übergeordneten Ordner und brach mit "Can't open locale file" ab.
// FUNCTION: STTA 0x533b60
void __cdecl set_working_directory(const char* path) {
    if (!path) return;
    char full[MAX_PATH];
    if (PathIsRelativeA(path)) {
        _fullpath(full, path, MAX_PATH);
        path = full;
    }
    char drive[4], dir[256], fname[256], ext[256];
    _splitpath_s(path, drive, dir, fname, ext);
    const DWORD attr = GetFileAttributesA(path);
    const bool is_dir = attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY);
    char last[512] = {};
    if (fname[0] && (!ext[0] || is_dir)) {
        strcpy_s(last, fname);
        if (is_dir) strcat_s(last, ext);
    }
    _makepath_s(g_working_dir, drive, dir, last[0] ? last : nullptr, nullptr);
    size_t len = std::strlen(g_working_dir);
    if (len && (g_working_dir[len - 1] == '\\' || g_working_dir[len - 1] == '/')) g_working_dir[len - 1] = 0;
    if (_chdir(g_working_dir) != 0) bt_log("Unable to set working directory! [%s]\n", g_working_dir);
}
RE_HOOK(0x533b60, set_working_directory, "81 ec 08 04 00 00 56 8b b4 24 10 04 00 00");
