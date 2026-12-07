// CD-Laufwerk finden und Install-Optionen (Daten von CD laden). Beleg: ghidra/dump.py 0x401000 0x401030 0x401160
// 0x4011d0 0x401240 0x4012b0 0x4013c0 0x4f4130 0x4f4150 0x52d0b0, Beschreibung in docs/start-und-schleife.md (Abschnitt
// CD).
#include "re.h"

#include <windows.h>

#include <cstdlib>
#include <cstring>

namespace {
int& g_cd_check_skip = re::global<int>(0x5b1770);
int& g_cd_sound = re::global<int>(0x5b1774);
int& g_cd_music = re::global<int>(0x5b1778);
int& g_cd_video = re::global<int>(0x5b177c);
int& g_cd_found = re::global<int>(0x5b1784);
char (&g_cd_root)[MAX_PATH] = re::global<char[MAX_PATH]>(0x5b1788);  // z.B. "E:\"
char (&g_sound_cd_path)[MAX_PATH] = re::global<char[MAX_PATH]>(0x5baf3c);
char (&g_music_cd_path)[MAX_PATH] = re::global<char[MAX_PATH]>(0x5bb040);
char (&g_video_cd_path)[MAX_PATH] = re::global<char[MAX_PATH]>(0x5bb3b0);
}  // namespace

// Datenpfade auf der CD je Subsystem: strncpy mit 0x104 (füllt mit Nullen auf, ohne Abschluss bei voller Länge).
#pragma warning(push)
#pragma warning(disable : 4996)  // strncpy_s füllt nicht auf, das Original schon
// FUNCTION: STTA 0x4f4130
void __cdecl sound_set_cd_path(const char* path) {
    std::strncpy(g_sound_cd_path, path, MAX_PATH);
}
RE_HOOK(0x4f4130, sound_set_cd_path, "8b 44 24 04 68 04 01 00 00 50 68 3c af 5b 00");

// FUNCTION: STTA 0x4f4150
void __cdecl music_set_cd_path(const char* path) {
    std::strncpy(g_music_cd_path, path, MAX_PATH);
}
RE_HOOK(0x4f4150, music_set_cd_path, "8b 44 24 04 68 04 01 00 00 50 68 40 b0 5b 00");

// FUNCTION: STTA 0x52d0b0
void __cdecl video_set_cd_path(const char* path) {
    std::strncpy(g_video_cd_path, path, MAX_PATH);
}
RE_HOOK(0x52d0b0, video_set_cd_path, "8b 44 24 04 68 04 01 00 00 50 68 b0 b3 5b 00");
#pragma warning(pop)

// Nächsten Eintrag einer Liste "A:\0C:\0\0" (GetLogicalDriveStrings) nach out kopieren, *next dahinter.
// FUNCTION: STTA 0x401000
int __cdecl drive_list_next(const char* list, char* out, const char** next) {
    if (!*list) return 0;
    while (*list) *out++ = *list++;
    *out = 0;
    *next = list + 1;
    return 1;
}
RE_HOOK(0x401000, drive_list_next, "8b 4c 24 04 8a 01 84 c0");

// DWORD aus HKLM\software\BTS\InstallOptions lesen (Schlüssel wird bei Bedarf angelegt), != 0 ergibt 1.
// FUNCTION: STTA 0x401030
int __cdecl install_option_read(const char* name) {
    HKEY software = nullptr, options = nullptr;
    DWORD value = 0, size = 4, disposition = 0, type = 0;
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "software", 0, 0x2001f, &software) == ERROR_SUCCESS &&
        RegCreateKeyExA(software, "BTS\\InstallOptions", 0, nullptr, 0, 0x2001f, nullptr, &options, &disposition) ==
            ERROR_SUCCESS) {
        if (RegQueryValueExA(options, name, nullptr, &type, reinterpret_cast<BYTE*>(&value), &size) != ERROR_SUCCESS) {
            value = 0;
        }
    }
    if (options) RegCloseKey(options);
    if (software) RegCloseKey(software);
    return value != 0;
}
RE_HOOK(0x401030, install_option_read, "83 ec 18 56 8d 44 24 08");

// Sucht ein CD-Laufwerk mit Volume-Label "Troopers"; merkt sich dessen Wurzel (bei mehreren das letzte).
// FUNCTION: STTA 0x4012b0
int __cdecl cd_check() {
    char drives[1024], drive[260], label[260];
    DWORD serial = 0;
    int found = 0;
    GetLogicalDriveStringsA(sizeof drives, drives);
    const char* next = drives;
    while (drive_list_next(next, drive, &next)) {
        if (GetDriveTypeA(drive) == DRIVE_CDROM &&
            GetVolumeInformationA(drive, label, sizeof label, &serial, nullptr, nullptr, nullptr, 0) &&
            _stricmp("Troopers", label) == 0) {
            std::memcpy(g_cd_root, drive, std::strlen(drive) + 1);
            found = 1;
        }
    }
    g_cd_found = found;
    return found;
}
RE_HOOK(0x4012b0, cd_check, "81 ec 10 06 00 00 8d 84 24 10 02 00 00");

// FUNCTION: STTA 0x4013c0
void __cdecl cd_missing_message() {
    MessageBoxA(nullptr, "Please insert Starship Troopers CD and retry", "Failed to find Starship Troopers CD", MB_OK);
}
RE_HOOK(0x4013c0, cd_missing_message, "6a 00 68 c4 00 56 00 68 94 00 56 00");

namespace {
// Gemeinsamer Ablauf der drei Install-Optionen: Schalter aus der Registry (nicht bei g_cd_check_skip), dann
// Wurzel der CD als Datenpfad an das Subsystem.
void install_option(const char* name, int& flag, void(__cdecl* set_path)(const char*)) {
    if (install_option_read(name) && !g_cd_check_skip) {
        flag = 1;
    } else if (!flag) {
        return;
    }
    char path[260];
    _makepath_s(path, g_cd_root, "\\", nullptr, nullptr);
    set_path(path);
}
}  // namespace

// FUNCTION: STTA 0x401160
void __cdecl install_option_cdvideo() {
    install_option("CDVideo", g_cd_video, video_set_cd_path);
}
RE_HOOK(0x401160, install_option_cdvideo, "81 ec 04 01 00 00 68 70 00 56 00");

// FUNCTION: STTA 0x4011d0
void __cdecl install_option_cdsound() {
    install_option("CDSound", g_cd_sound, sound_set_cd_path);
}
RE_HOOK(0x4011d0, install_option_cdsound, "81 ec 04 01 00 00 68 78 00 56 00");

// FUNCTION: STTA 0x401240
void __cdecl install_option_cdmusic() {
    install_option("CDMusic", g_cd_music, music_set_cd_path);
}
RE_HOOK(0x401240, install_option_cdmusic, "81 ec 04 01 00 00 68 80 00 56 00");
