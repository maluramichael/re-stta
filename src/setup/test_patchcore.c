/* Test für patchcore.h (re-stta): frische Installation, Update über einen Hook-Nachbau (Setups bis 0.3.4) und über
   den Community-Patch, Deinstallation. Nach jeder Deinstallation ist der Ordner byte-gleich mit vorher (Vergleich über
   alle Dateien und Ordner). Läuft als ctest "patchcore" und in restta_tests (engine/tests/app/test_installer.cpp). */
#include <windows.h>
#include <stdio.h>
#include <string.h>

static void say(const wchar_t* fmt, ...) {
    (void)fmt;
}
#include "patchcore.h"

static int failures;

static void check(int ok, const char* what) {
    if (!ok) {
        printf("FEHLER: %s\n", what);
        failures++;
    }
}

static void put(const wchar_t* dir, const wchar_t* rel, const char* text) {
    wchar_t p[MAX_PATH];
    join(p, dir, rel);
    check(write_file(p, (const unsigned char*)text, (DWORD)strlen(text)), "Testdatei schreiben");
}

static int has(const wchar_t* dir, const wchar_t* rel, const char* text) {
    wchar_t p[MAX_PATH];
    DWORD len = 0;
    unsigned char* d = NULL;
    int ok = 0;
    join(p, dir, rel);
    d = read_file(p, &len);
    if (!d) return 0;
    ok = len == strlen(text) && !memcmp(d, text, len);
    HeapFree(GetProcessHeap(), 0, d);
    return ok;
}

static int gone(const wchar_t* dir, const wchar_t* rel) {
    wchar_t p[MAX_PATH];
    join(p, dir, rel);
    return GetFileAttributesW(p) == INVALID_FILE_ATTRIBUTES;
}

static void walk(const wchar_t* dir, char* out, int size, int wipe);

static void walk_file(const wchar_t* p, char* out, int size, int wipe) {
    DWORD len = 0;
    unsigned char* d = NULL;
    int n = 0;
    if (wipe) {
        SetFileAttributesW(p, FILE_ATTRIBUTE_NORMAL);
        DeleteFileW(p);
        return;
    }
    d = read_file(p, &len);
    n = (int)strlen(out);
    _snprintf_s(out + n, (size_t)(size - n), _TRUNCATE, "%.*s;", (int)len, d ? (const char*)d : "");
    if (d) HeapFree(GetProcessHeap(), 0, d);
}

static void walk_dir(const wchar_t* p, char* out, int size, int wipe) {
    if (out) strcat_s(out, (size_t)size, "[");
    walk(p, out, size, wipe);
    if (out) strcat_s(out, (size_t)size, "]");
    if (wipe) RemoveDirectoryW(p);
}

/* Ordnerinhalt als Text: je Eintrag Pfad und Inhalt (die Testdateien sind Text). wipe: stattdessen löschen. */
static void walk(const wchar_t* dir, char* out, int size, int wipe) {
    wchar_t pattern[MAX_PATH], p[MAX_PATH];
    WIN32_FIND_DATAW fd;
    HANDLE h = INVALID_HANDLE_VALUE;
    join(pattern, dir, L"*");
    h = FindFirstFileW(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (!lstrcmpW(fd.cFileName, L".") || !lstrcmpW(fd.cFileName, L"..")) continue;
        join(p, dir, fd.cFileName);
        if (out) {
            const int n = (int)strlen(out);
            _snprintf_s(out + n, (size_t)(size - n), _TRUNCATE, "%ls=", fd.cFileName);
        }
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            walk_dir(p, out, size, wipe);
        else
            walk_file(p, out, size, wipe);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

static char before[16384], after[16384];

static int same_as_before(const wchar_t* game) {
    after[0] = 0;
    walk(game, after, sizeof after, 0);
    if (!strcmp(before, after)) return 1;
    printf("vorher:  %s\nnachher: %s\n", before, after);
    return 0;
}

static void snapshot(const wchar_t* game) {
    before[0] = 0;
    walk(game, before, sizeof before, 0);
}

static void wipe(const wchar_t* dir) {
    walk(dir, NULL, 0, 1);
    RemoveDirectoryW(dir);
}

/* Installation des Spiels, wie sie das Setup vorfindet */
static void make_game(const wchar_t* game) {
    put(game, L"StarshipTroopers.exe", "game exe");
    put(game, L"D3D.dll", "game d3d");
    put(game, L"fmod.dll", "fmod");
    put(game, L"Locale\\localedata.eng", "text");
    put(game, L"units\\st_db_attr.txt", "units");
    put(game, L"missions\\c1m1a.txt", "mission");
    put(game, L"Fonts\\font.b2d", "cd font");
    put(game, L"Fonts\\Fonts_eng.b2d", "font");
}

/* Dateien des Setups */
static struct todo package[5];

static void make_package(void) {
    static const wchar_t* const names[5] = {L"restta.exe", L"StarshipTroopers.exe", L"restta-launcher.exe",
                                            L"re-stta-LICENSE.txt", L"restta-uninstall.exe"};
    static char data[5][16] = {"engine", "engine", "launcher", "license", "setup"};
    int i = 0;
    for (i = 0; i < 5; i++) {
        package[i].rel = names[i];
        package[i].data = (unsigned char*)data[i];
        package[i].len = (DWORD)strlen(data[i]);
    }
}

static int installed(const wchar_t* game) {
    return has(game, L"restta.exe", "engine") && has(game, L"StarshipTroopers.exe", "engine") &&
           has(game, L"restta-launcher.exe", "launcher") && has(game, L"restta-uninstall.exe", "setup") &&
           has(game, L"sttafix-backup\\StarshipTroopers.exe", "game exe") && has(game, L"D3D.dll", "game d3d");
}

#define MANIFEST_NEW                                                                               \
    "N restta.exe\r\nB StarshipTroopers.exe\r\nN restta-launcher.exe\r\nN re-stta-LICENSE.txt\r\n" \
    "N restta-uninstall.exe\r\n"

static void test_fresh(const wchar_t* game) {
    make_game(game);
    snapshot(game);
    package[1].rel = L"RESTTA.EXE";
    check(core_install(game, package, 5) == 2 && same_as_before(game), "doppelte Datei abgelehnt, nichts geschrieben");
    make_package();

    check(core_install(game, package, 5) == 0, "frisch: core_install meldet Erfolg");
    check(installed(game), "frisch: Engine, Launcher, Sicherung, D3D.dll unberührt");
    check(has(game, MANIFEST, MANIFEST_NEW), "frisch: Manifest");
    check(core_install(game, package, 5) == 0 && installed(game) && has(game, MANIFEST, MANIFEST_NEW),
          "zweite Installation: Sicherung und Manifest bleiben");

    /* gespielt: Protokolle weg, Einstellungen und fremde Dateien bleiben */
    put(game, L"restta.log", "log");
    put(game, L"restta-launcher.log", "log");
    check(core_undo(game, L"restta-uninstall.exe") == 0, "frisch: core_undo meldet Erfolg");
    check(same_as_before(game), "frisch: Ordner byte-gleich");
    check(core_undo(game, NULL) == 2, "zweites Undo meldet: nicht installiert");
    wipe(game);
}

/* 1.0 von CD hat keine Fonts_<sprache>.b2d und wird angenommen; ganz ohne Schrift hätte die Engine keine */
static void test_missing_data(const wchar_t* game) {
    wchar_t p[MAX_PATH];
    make_game(game);
    join(p, game, L"Fonts\\Fonts_eng.b2d");
    DeleteFileW(p);
    check(core_detect(game) == 0, "1.0 ohne Fonts_eng.b2d angenommen");
    join(p, game, L"Fonts\\font.b2d");
    DeleteFileW(p);
    snapshot(game);
    check(core_detect(game) == 2, "ohne Schrift erkannt");
    check(core_install(game, package, 5) == 2 && same_as_before(game), "ohne Schrift: abgelehnt, nichts geändert");
    wipe(game);
}

/* Stand, den die Setups bis 0.3.4 hinterlassen: Starter, eigene D3D.dll, Nachbau, dgVoodoo über eigene Wrapper-Datei
   des Spielers, dazu eine Schrift aus einem Delta-Setup (bleibt, die Engine braucht sie) */
static void test_update_from_hooks(const wchar_t* game) {
    make_game(game);
    put(game, L"DDraw.dll", "player ddraw");
    snapshot(game);

    put(game, L"sttafix-backup\\StarshipTroopers.exe", "game exe");
    put(game, L"sttafix-backup\\D3D.dll", "game d3d");
    put(game, L"sttafix-backup\\DDraw.dll", "player ddraw");
    put(game, L"StarshipTroopers.exe", "starter");
    put(game, L"D3D.dll", "our d3d");
    put(game, L"DDraw.dll", "our ddraw");
    put(game, L"StarshipTroopers.orig.exe", "game exe");
    put(game, L"D3D_orig.dll", "game d3d");
    put(game, L"stta-re.dll", "re");
    put(game, L"stta-image.bin", "image");
    put(game, L"stta-d3d-image.bin", "image");
    put(game, L"stta-re-locale.txt", "line1=x");
    put(game, L"D3DImm.dll", "our d3dimm");
    put(game, L"dgVoodoo.conf", "conf");
    put(game, L"restta-launcher.exe", "old setup");
    put(game, L"re-stta-LICENSE.txt", "old license");
    put(game, L"Fonts\\Fonts_ger.b2d", "delta font");
    put(game, MANIFEST,
        "N StarshipTroopers.orig.exe\r\nN D3D_orig.dll\r\nB StarshipTroopers.exe\r\nN stta-re.dll\r\n"
        "B D3D.dll\r\nN Fonts\\Fonts_ger.b2d\r\nN re-stta-LICENSE.txt\r\nN stta-re-locale.txt\r\nB DDraw.dll\r\n"
        "N D3DImm.dll\r\nN dgVoodoo.conf\r\nN restta-launcher.exe\r\nN stta-image.bin\r\nN stta-d3d-image.bin\r\n");

    check(core_install(game, package, 5) == 0, "Update: core_install meldet Erfolg");
    check(installed(game), "Update: Engine und Launcher, D3D.dll wieder die des Spiels");
    check(has(game, L"DDraw.dll", "player ddraw"), "Update: Wrapper-Datei des Spielers zurück");
    check(gone(game, L"StarshipTroopers.orig.exe") && gone(game, L"D3D_orig.dll") && gone(game, L"stta-re.dll") &&
              gone(game, L"stta-image.bin") && gone(game, L"stta-d3d-image.bin") && gone(game, L"stta-re-locale.txt") &&
              gone(game, L"D3DImm.dll") && gone(game, L"dgVoodoo.conf"),
          "Update: Dateien des Hook-Nachbaus entfernt");
    check(gone(game, L"sttafix-backup\\D3D.dll") && gone(game, L"sttafix-backup\\DDraw.dll"),
          "Update: zurückgeholte Sicherungen weg");
    check(has(game, L"Fonts\\Fonts_ger.b2d", "delta font"), "Update: Schrift bleibt");
    check(has(game, MANIFEST,
              "B StarshipTroopers.exe\r\nN Fonts\\Fonts_ger.b2d\r\nN re-stta-LICENSE.txt\r\n"
              "N restta-launcher.exe\r\nN restta.exe\r\nN restta-uninstall.exe\r\n"),
          "Update: Manifest ohne die alten Zeilen");
    check(core_undo(game, NULL) == 0 && same_as_before(game), "Update, dann Deinstallation: Ordner byte-gleich");
    wipe(game);
}

/* Community-Patch: gleiches Manifest, eigene dinput.dll und eigener Launcher; dazu Dateien, die in keinem Manifest
   stehen (Mod-Ordner) */
static void test_over_community_patch(const wchar_t* game) {
    make_game(game);
    put(game, L"FederationWar\\mod.ini", "mod");
    put(game, L"sttafix.log", "old log"); /* nicht von uns: bleibt */
    snapshot(game);

    put(game, L"sttafix-backup\\StarshipTroopers.exe", "game exe");
    put(game, L"sttafix-backup\\D3D.dll", "game d3d");
    put(game, L"StarshipTroopers.exe", "patched exe");
    put(game, L"D3D.dll", "patched d3d");
    put(game, L"dinput.dll", "dinput");
    put(game, L"sttalauncher.exe", "launcher");
    put(game, MANIFEST, "B StarshipTroopers.exe\r\nB D3D.dll\r\nN dinput.dll\r\nN sttalauncher.exe\r\n");

    check(core_install(game, package, 5) == 0 && installed(game), "Community-Patch: Engine darüber");
    check(gone(game, L"dinput.dll") && gone(game, L"sttalauncher.exe"), "Community-Patch: seine Dateien entfernt");
    check(core_undo(game, NULL) == 0 && same_as_before(game), "Community-Patch: Deinstallation byte-gleich");
    wipe(game);
}

/* Protokolle im VirtualStore (Spielordner unter Program Files) */
static void test_virtual_store(const wchar_t* game, const wchar_t* vs_root) {
    wchar_t vs_game[MAX_PATH], old[MAX_PATH];
    DWORD n = 0;
    n = GetEnvironmentVariableW(L"LOCALAPPDATA", old, MAX_PATH);
    SetEnvironmentVariableW(L"LOCALAPPDATA", vs_root);
    wsprintfW(vs_game, L"%s\\VirtualStore\\%s", vs_root, game + 3);
    make_game(game);
    put(vs_game, L"stta-re.log", "log");
    put(vs_game, L"btlog.log", "game");
    check(core_install(game, package, 5) == 0 && core_undo(game, NULL) == 0, "VirtualStore: hin und zurück");
    check(gone(vs_game, L"stta-re.log") && has(vs_game, L"btlog.log", "game"),
          "Protokoll im VirtualStore entfernt, Datei des Spiels bleibt");
    SetEnvironmentVariableW(L"LOCALAPPDATA", n && n < MAX_PATH ? old : NULL);
    wipe(game);
    wipe(vs_root);
}

/* Zwei Installationen, ein Eintrag unter "Apps" (eigener Testschlüssel): Die Deinstallation löscht die Verknüpfung
   nur, wenn sie zum Ordner im Eintrag gehört (RST-5265) */
static void register_at(const wchar_t* key, const wchar_t* game, const wchar_t* lnk) {
    HKEY k = NULL;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, key, 0, NULL, 0, KEY_READ | KEY_WRITE, NULL, &k, NULL) != ERROR_SUCCESS) {
        check(0, "Testschlüssel anlegen");
        return;
    }
    record_install(k, game, lnk);
    RegCloseKey(k);
}

static void test_shortcut(const wchar_t* desk) {
    wchar_t key[64], lnk[MAX_PATH];
    wsprintfW(key, L"Software\\restta-test-%lu", GetCurrentProcessId());
    join(lnk, desk, L"game.lnk");

    put(desk, L"game.lnk", "shortcut of A");
    register_at(key, L"E:\\sample\\A", lnk);
    register_at(key, L"E:\\sample\\B", NULL);
    remove_setup_trace(L"E:\\sample\\B", key);
    check(has(desk, L"game.lnk", "shortcut of A"), "B ohne Verknüpfung entfernt: Verknüpfung von A bleibt");

    register_at(key, L"E:\\sample\\A", lnk);
    register_at(key, L"e:\\sample\\a", NULL);
    remove_setup_trace(L"E:\\sample\\A", key);
    check(gone(desk, L"game.lnk"), "Update von A ohne Verknüpfung, dann entfernt: Verknüpfung weg");

    RegDeleteKeyW(HKEY_CURRENT_USER, key);
    wipe(desk);
}

int main(void) {
    wchar_t tmp[MAX_PATH], game[MAX_PATH], vs_root[MAX_PATH];
    failures = 0;
    GetTempPathW(MAX_PATH, tmp);
    wsprintfW(game, L"%srestta-test-%lu", tmp, GetCurrentProcessId());
    wsprintfW(vs_root, L"%srestta-test-vs-%lu", tmp, GetCurrentProcessId());
    make_package();

    test_fresh(game);
    test_missing_data(game);
    test_update_from_hooks(game);
    test_over_community_patch(game);
    test_virtual_store(game, vs_root);
    test_shortcut(vs_root);

    if (failures) return 1;
    printf("patchcore ok\n");
    return 0;
}
