/* Test für patchcore.h (re-stta): core_install auf einem Spielordner im Nvidia-Stand legt Exe und D3D.dll als
   .orig ab, setzt die Setup-Dateien darüber und schreibt das Manifest; core_undo stellt den Ordner byte-gleich
   wieder her. Dazu: doppelte Zieldatei wird abgelehnt, ohne etwas zu schreiben. ctest oder direkt starten.
   Statt patch_table.h eine Tabelle mit den Hashes der Testdateien. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "sha256.h"

#define PATCH_TABLE_H
struct patch_step {
    const wchar_t* dst;
    const wchar_t* src;
    const char* src_sha;
    const wchar_t* delta;
    const char* dst_sha;
};
struct patch_version {
    const wchar_t* name;
    const char* exe_sha;
    const char* d3d_sha;
    const struct patch_step* steps;
    int n_steps;
};
static char nv_exe_sha[65], nv_d3d_sha[65];
static struct patch_version patch_versions[] = {{L"Nvidia patch", nv_exe_sha, nv_d3d_sha, 0, 0}};

static void say(const wchar_t* fmt, ...) {
    (void)fmt;
}
static unsigned char* pkg_load(const wchar_t* name, DWORD* len) {
    (void)name;
    (void)len;
    return NULL;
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
    DWORD len;
    unsigned char* d;
    int ok;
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

static struct todo file(const wchar_t* rel, const char* text) {
    struct todo t;
    t.rel = rel;
    t.len = (DWORD)strlen(text);
    t.data = HeapAlloc(GetProcessHeap(), 0, t.len);
    memcpy(t.data, text, t.len);
    return t;
}

int main(void) {
    wchar_t tmp[MAX_PATH], game[MAX_PATH], p[MAX_PATH], vs_root[MAX_PATH], vs_game[MAX_PATH];
    struct todo extra[5];
    GetTempPathW(MAX_PATH, tmp);
    wsprintfW(game, L"%srestta-test-%lu", tmp, GetCurrentProcessId());
    sha256_hex((const unsigned char*)"nv exe", 6, nv_exe_sha);
    sha256_hex((const unsigned char*)"nv d3d", 6, nv_d3d_sha);
    put(game, L"StarshipTroopers.exe", "nv exe");
    put(game, L"D3D.dll", "nv d3d");
    put(game, L"fmod.dll", "fmod");

    /* doppelte Zieldatei: abgelehnt, nichts geschrieben */
    extra[0] = file(L"StarshipTroopers.exe", "starter");
    extra[1] = file(L"stta-re.dll", "re");
    extra[2] = file(L"STTA-RE.DLL", "re2");
    check(core_install(game, extra, 3, NULL) == 2, "doppelte Datei abgelehnt");
    check(!core_is_installed(game) && gone(game, BACKUP_DIR) && has(game, L"StarshipTroopers.exe", "nv exe"),
          "nach Ablehnung nichts geschrieben");

    /* Installation wie vom Setup */
    extra[2] = file(L"D3D.dll", "our d3d");
    extra[3] = file(L"stta-re-locale.txt", "line1=x");
    extra[4] = file(L"restta-launcher.exe", "launcher");
    check(core_install(game, extra, 5, NULL) == 0, "core_install meldet Erfolg");
    check(has(game, ORIG_EXE, "nv exe"), "Original-Exe als StarshipTroopers.orig.exe");
    check(has(game, ORIG_D3D, "nv d3d"), "Original-D3D als D3D_orig.dll");
    check(has(game, L"StarshipTroopers.exe", "starter"), "Starter unter StarshipTroopers.exe");
    check(has(game, L"D3D.dll", "our d3d"), "eigene D3D.dll");
    check(has(game, L"stta-re.dll", "re"), "stta-re.dll");
    check(has(game, MANIFEST,
              "N StarshipTroopers.orig.exe\r\nN D3D_orig.dll\r\nB StarshipTroopers.exe\r\n"
              "N stta-re.dll\r\nB D3D.dll\r\nN stta-re-locale.txt\r\nN restta-launcher.exe\r\n"),
          "Manifest: B nur für Exe und D3D.dll");
    check(has(game, L"sttafix-backup\\StarshipTroopers.exe", "nv exe"), "Sicherung der Exe");

    /* Update über eine bestehende Installation (#4031): Dateien neu, Sicherung und Manifest bleiben, Neues kommt dazu
     */
    extra[1] = file(L"stta-re.dll", "re v2");
    extra[2] = file(L"neu.txt", "neu");
    check(core_update(game, extra, 3) == 0, "core_update meldet Erfolg");
    check(has(game, L"stta-re.dll", "re v2") && has(game, L"neu.txt", "neu") &&
              has(game, L"StarshipTroopers.exe", "starter"),
          "Update: Dateien ersetzt, neue angelegt");
    check(has(game, L"sttafix-backup\\StarshipTroopers.exe", "nv exe") && has(game, ORIG_EXE, "nv exe"),
          "Update: Sicherung und Original unverändert");
    check(has(game, MANIFEST,
              "N StarshipTroopers.orig.exe\r\nN D3D_orig.dll\r\nB StarshipTroopers.exe\r\n"
              "N stta-re.dll\r\nB D3D.dll\r\nN stta-re-locale.txt\r\nN restta-launcher.exe\r\nN neu.txt\r\n"),
          "Update: Manifest um die neue Datei ergänzt, sonst gleich");
    check(core_update(game, extra, 3) == 0 &&
              has(game, MANIFEST,
                  "N StarshipTroopers.orig.exe\r\nN D3D_orig.dll\r\nB StarshipTroopers.exe\r\n"
                  "N stta-re.dll\r\nB D3D.dll\r\nN stta-re-locale.txt\r\nN restta-launcher.exe\r\nN neu.txt\r\n"),
          "Update zweimal: Manifest bleibt gleich");
    put(game, ORIG_EXE, "fremd");
    check(core_update(game, extra, 3) == 2 && has(game, L"stta-re.dll", "re v2"),
          "Update: Original-Exe nicht im Nvidia-Stand, abgelehnt");
    put(game, ORIG_EXE, "nv exe");

    /* Deinstallation (Launcher läuft gerade) und Protokolle des Spiels */
    put(game, L"stta-re.log", "log");
    put(game, L"stta-d3d.log", "log");
    /* VirtualStore-Kopie der Protokolle (Spielordner unter Program Files): LOCALAPPDATA auf einen Testordner */
    wsprintfW(vs_root, L"%srestta-test-vs-%lu", tmp, GetCurrentProcessId());
    SetEnvironmentVariableW(L"LOCALAPPDATA", vs_root);
    wsprintfW(vs_game, L"%s\\VirtualStore\\%s", vs_root, game + 3);
    put(vs_game, L"stta-re.log", "log");
    put(vs_game, L"btlog.log", "game");
    check(core_undo(game, L"restta-launcher.exe") == 0, "core_undo meldet Erfolg");
    check(gone(vs_game, L"stta-re.log") && has(vs_game, L"btlog.log", "game"),
          "Protokoll im VirtualStore entfernt, Datei des Spiels bleibt");
    join(p, vs_game, L"btlog.log");
    DeleteFileW(p);
    join(p, vs_game, L"x");
    remove_empty_dirs(p, lstrlenW(tmp) - 1);
    check(GetFileAttributesW(vs_root) == INVALID_FILE_ATTRIBUTES, "Test-VirtualStore aufgeräumt");
    check(has(game, L"StarshipTroopers.exe", "nv exe") && has(game, L"D3D.dll", "nv d3d") &&
              has(game, L"fmod.dll", "fmod"),
          "Originale zurück");
    check(gone(game, ORIG_EXE) && gone(game, ORIG_D3D) && gone(game, L"stta-re.dll") &&
              gone(game, L"stta-re-locale.txt") && gone(game, L"restta-launcher.exe"),
          "neue Dateien entfernt");
    check(gone(game, L"stta-re.log") && gone(game, L"stta-d3d.log"), "Protokolle entfernt");
    check(gone(game, BACKUP_DIR), "Sicherung entfernt");
    check(core_undo(game, NULL) == 2, "zweites Undo meldet: nicht installiert");

    /* Community-Patch auf 1.0/1.1 (#4031): gesicherte Exe oder D3D.dll nicht im Nvidia-Stand: nichts anfassen */
    check(core_undo_leads_to_nvidia(game), "keine Sicherung: Entfernen geht");
    put(game, L"sttafix-backup\\StarshipTroopers.exe", "1.1 exe");
    check(!core_undo_leads_to_nvidia(game), "Sicherung der Exe ist 1.1: abgelehnt");
    put(game, L"sttafix-backup\\StarshipTroopers.exe", "nv exe");
    check(core_undo_leads_to_nvidia(game), "Sicherung der Exe ist Nvidia: Entfernen geht");
    put(game, L"sttafix-backup\\D3D.dll", "1.0 d3d");
    check(!core_undo_leads_to_nvidia(game), "Sicherung der D3D.dll ist 1.0: abgelehnt");
    join(p, game, L"sttafix-backup\\D3D.dll");
    DeleteFileW(p);
    join(p, game, L"sttafix-backup\\StarshipTroopers.exe");
    DeleteFileW(p);
    join(p, game, BACKUP_DIR);
    RemoveDirectoryW(p);

    /* core_check_steps: Quelle eines Deltas fehlt, ist verändert, ist richtig, oder das Ziel ist schon erreicht */
    {
        static char src_sha[65], dst_sha[65];
        static struct patch_step steps[] = {{L"FONTS\\new.b2d", L"fonts\\font.b2d", src_sha, L"x.dlt", dst_sha}};
        struct patch_version v10 = {L"1.0 (CD)", "", "", steps, 1};
        sha256_hex((const unsigned char*)"font", 4, src_sha);
        sha256_hex((const unsigned char*)"new font", 8, dst_sha);
        check(!core_check_steps(game, &v10), "Schrift fehlt: abgelehnt");
        put(game, L"fonts\\font.b2d", "other font");
        check(!core_check_steps(game, &v10), "Schrift verändert: abgelehnt");
        put(game, L"fonts\\font.b2d", "font");
        check(core_check_steps(game, &v10), "Schrift original: ok");
        put(game, L"fonts\\font.b2d", "other font");
        put(game, L"FONTS\\new.b2d", "new font");
        check(core_check_steps(game, &v10), "Ziel schon im Nvidia-Stand: ok");
        join(p, game, L"fonts\\font.b2d");
        DeleteFileW(p);
        join(p, game, L"FONTS\\new.b2d");
        DeleteFileW(p);
        join(p, game, L"fonts");
        RemoveDirectoryW(p);
    }

    join(p, game, L"StarshipTroopers.exe");
    DeleteFileW(p);
    join(p, game, L"D3D.dll");
    DeleteFileW(p);
    join(p, game, L"fmod.dll");
    DeleteFileW(p);
    RemoveDirectoryW(game);

    { /* UI-Skalierung (#3313): ui_game_mode */
        static const DWORD list[] = {1280u << 16 | 720, 1920u << 16 | 1080, 2560u << 16 | 1440, 3840u << 16 | 2160};
        check(ui_game_mode(2560, 1440, 0, list, 4) == (1280u << 16 | 720), "auto 2560x1440 -> 1280x720 (2x)");
        check(ui_game_mode(3840, 2160, 0, list, 4) == (1280u << 16 | 720), "auto 3840x2160 -> 1280x720 (3x)");
        check(ui_game_mode(1920, 1080, 0, list, 4) == (1920u << 16 | 1080), "auto 1920x1080 -> 1x");
        check(ui_game_mode(1024, 768, 0, list, 4) == (1024u << 16 | 768), "auto 1024x768 -> Fenstergröße");
        check(ui_game_mode(2560, 1440, 1, list, 4) == (2560u << 16 | 1440), "fest 1");
        check(ui_game_mode(3840, 2160, 2, list, 4) == (1920u << 16 | 1080), "fest 2 (1920x1080)");
        /* #3787, #4022: 3440x1440 (21:9): der Modus Fenster / Faktor selbst, die Modusliste des Monitors zählt nicht */
        check(ui_game_mode(3440, 1440, 2, list, 4) == (1720u << 16 | 720), "3440x1440 fest 2 -> 1720x720");
        check(ui_game_mode(3440, 1440, 0, list, 4) == (1720u << 16 | 720), "3440x1440 auto -> 1720x720");
        check(ui_game_mode(3440, 1440, 1, list, 4) == (3440u << 16 | 1440), "3440x1440 fest 1 -> Fenstergröße");
        check(ui_game_mode(3440, 1440, 3, list, 4) == (1146u << 16 | 480),
              "3440x1440 fest 3 -> 1146x480 (füllt, kein 3:2)");
        check(ui_game_mode(1920, 1080, 2, list, 4) == (960u << 16 | 540), "1920x1080 fest 2 -> 960x540");
        check(ui_game_mode(1920, 1080, 3, list, 4) == (960u << 16 | 540), "1920x1080 fest 3: 640x360 zu klein -> 2x");
        check(ui_game_mode(1280, 720, 2, list, 4) == (1280u << 16 | 720), "1280x720 fest 2: 640x360 zu klein -> 1x");
        check(ui_game_mode(2560, 1440, 2, list, 4) == (1280u << 16 | 720), "2560x1440 fest 2 unverändert");
        check(ui_game_mode(3840, 2160, 3, list, 4) == (1280u << 16 | 720), "3840x2160 fest 3 unverändert");
        /* #4022: im Spiel gewählter Modus Fenster / k bleibt im Launcher erhalten */
        check(ui_scale_from_game(3440u << 16 | 1440, 1146u << 16 | 480, 2) == 3,
              "im Spiel 1146x480 gewählt -> 3x statt 2x");
        check(ui_scale_from_game(3440u << 16 | 1440, 1720u << 16 | 720, 3) == 2,
              "im Spiel 1720x720 gewählt -> 2x statt 3x");
        check(ui_scale_from_game(3440u << 16 | 1440, 3440u << 16 | 1440, 0) == 1,
              "im Spiel Fenstergröße gewählt -> 1x statt Auto");
        check(ui_scale_from_game(3440u << 16 | 1440, 1720u << 16 | 720, 0) == 0, "passt schon zu Auto: bleibt Auto");
        check(ui_scale_from_game(3440u << 16 | 1440, 1000u << 16 | 700, 2) == 2,
              "kein Faktor passt: Einstellung bleibt");
    }

    { /* Zusatztexte (#3355): locale_extract auf einer kleinen PE-Datei, Abschnitt RVA 0x1000 ab Rohoffset 0x200 */
        static unsigned char exe[0x300];
        static const char map[] =
            "1004 v1.0 0x401001\r\n1004 v1.1 0x401002\r\n1005 v1.0 0x401007\n"
            "1006 v1.0 0x5000\n1007 v1.0 0x4010fe\nkaputt\n";
        char out[128];
        DWORD n;
        exe[0] = 'M';
        exe[1] = 'Z';
        exe[0x3c] = 0x40;
        CopyMemory(exe + 0x40, "PE\0\0", 4);
        exe[0x46] = 1;             /* ein Abschnitt */
        exe[0x54] = 0xe0;          /* optionaler Header 0xe0 Bytes ab 0x58 */
        exe[0x58 + 28 + 2] = 0x40; /* ImageBase 0x400000 */
        exe[0x138 + 13] = 0x10;    /* VirtualAddress 0x1000 */
        exe[0x138 + 17] = 0x01;    /* SizeOfRawData 0x100 */
        exe[0x138 + 21] = 0x02;    /* PointerToRawData 0x200 */
        CopyMemory(exe + 0x201, "Hello\0Zweiter Text", 18);
        exe[0x2fe] = 'x';
        exe[0x2ff] = 'y'; /* ohne Ende im Abschnitt */
        n = locale_extract(exe, sizeof exe, map, sizeof map - 1, "v1.0", out, sizeof out);
        out[n] = 0;
        check(!strcmp(out, "line1004=Hello\r\nline1005=Zweiter Text\r\n"), "Zusatztexte v1.0");
        n = locale_extract(exe, sizeof exe, map, sizeof map - 1, "v1.1", out, sizeof out);
        out[n] = 0;
        check(!strcmp(out, "line1004=ello\r\n"), "Zusatztexte v1.1 nur eigene Zeilen");
        check(!locale_extract(exe, sizeof exe, map, sizeof map - 1, "v1.0", out, 20), "Puffer zu klein: nichts");
        exe[0x40] = 'X';
        check(!locale_extract(exe, sizeof exe, map, sizeof map - 1, "v1.0", out, sizeof out), "keine PE-Datei: nichts");
    }

    if (failures) return 1;
    printf("patchcore ok\n");
    return 0;
}
