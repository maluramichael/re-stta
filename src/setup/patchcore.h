/*
 * Kern des re-stta-Setups: Nvidia-Stand erkennen, Dateien im Speicher laden und prüfen, Originale sichern,
 * ersetzen, zurückholen. Übernommen aus stta-community-patch 0.2.0 (src/patcher/patchcore.h, MIT, eigenes
 * Repo), angepasst für re-stta:
 *   - Exe und D3D.dll des Nvidia-Stands landen als StarshipTroopers.orig.exe und D3D_orig.dll im Spielordner
 *     (bis #3175 als Abbild bzw. Weiterleitungsziel nötig). StarshipTroopers.exe und D3D.dll kommen als
 *     extra-Dateien vom Setup (Starter stta.exe, eigene D3D.dll).
 *   - keine dinput.dll: Mit ihr blieben input_poll, locale_get_string und cpu_measure_tsc_rate Original.
 *   - Sicherung und Manifest bleiben in sttafix-backup im Format von 0.1.0: Community-Patch und re-stta
 *     schließen sich so gegenseitig aus und entfernen einander vor der eigenen Installation.
 *
 * Wer diese Datei einbindet, definiert vorher:
 *   static void say(const wchar_t *fmt, ...);                         Meldung (Konsole bzw. Fenster)
 *
 * Format von sttafix-backup\files.txt (seit 0.1.0, nicht ändern: sttapatch 0.1.0 und dieser Kern müssen
 * gegenseitig deinstallieren können): eine Zeile pro Datei, "B <pfad>" gesichert, "N <pfad>" neu angelegt,
 * Pfade relativ zum Spielordner, ASCII, CRLF.
 */
#ifndef PATCHCORE_H
#define PATCHCORE_H

#include <windows.h>
#include "sha256.h"

/* SHA256 der beiden Dateien des Nvidia-Patches (29.10.2001), auf dem der Nachbau aufsetzt. Der Test setzt vorher die
   Hashes seiner Testdateien. */
#ifndef NV_EXE_SHA
#define NV_EXE_SHA "e0a4c8ad40ab6b36024c711c39f16ddb7f3534f70324f4f25ecf74b35dc9c74e"
#define NV_D3D_SHA "47da49497be2f0c0688411e01936e530beefc0e3284002c22ed639b109168faa"
#endif

#define BACKUP_DIR L"sttafix-backup"
#define MANIFEST L"sttafix-backup\\files.txt"
#define MAX_TODO 24
#define ORIG_EXE L"StarshipTroopers.orig.exe"
#define ORIG_D3D L"D3D_orig.dll"
/* Eintrag unter "Apps" bzw. "Software" der Systemsteuerung, angelegt vom Setup. Der zweite gehört zum
   Community-Patch: Entfernt re-stta dessen Installation, verschwindet auch sein Eintrag. */
#define UNINSTALL_KEY L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\re-stta"
#define UNINSTALL_KEY_COMMUNITY L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\STTACommunityPatch"

static void say(const wchar_t* fmt, ...);

struct todo {
    const wchar_t* rel;
    unsigned char* data;
    DWORD len;
};

/* out = dir + "\" + rel, 0 wenn zu lang */
/* UI-Skalierung (#3313, #3787, #4022): Das Spiel rendert in Fenstergröße / Faktor, unsere D3D.dll legt den Rückpuffer
   mal Faktor an (Welt in voller Fensterauflösung, nur das Bild wächst) und ergänzt im Fenster die Modi
   Fenster / 2 bis 4 selbst (d3d::add_scaled_modes, gleiche Rechnung und Grenzen). setting 0 = automatisch (Höhe / 720
   abgerundet), sonst der gewünschte Faktor, höchstens 4. Rückgabe ist die Spielauflösung (Breite << 16 | Höhe):
   Fenstergröße / Faktor (abgerundet) ab 640x480, sonst ein kleinerer Faktor, bei 1 die Fenstergröße selbst. list und n
   bleiben für die Aufrufer; die Modi aus der Liste braucht es nicht mehr. */
static DWORD ui_game_mode(DWORD w, DWORD h, DWORD setting, const DWORD* list, int n) {
    DWORD s = setting ? setting : h / 720;
    (void)list;
    (void)n;
    if (s > 4) s = 4;
    for (; s > 1; s--)
        if (w / s >= 640 && h / s >= 480) return ((w / s) << 16) | (h / s);
    return (w << 16) | h;
}

/* Im Spiel gewählter Modus (Optionen, Liste mit Fenster / k, #4022): Passt die gespeicherte Spielauflösung game zu
   Fenster / k (k 1 bis 3, win = Breite << 16 | Höhe), aber nicht zur Einstellung ui, übernimmt der Launcher dieses k,
   statt die Wahl beim nächsten Speichern zu überschreiben. Rückgabe: Einstellung 0 (automatisch) bis 3. */
static DWORD ui_scale_from_game(DWORD win, DWORD game, DWORD ui) {
    DWORD k;
    if (ui_game_mode(win >> 16, win & 0xffff, ui, NULL, 0) == game) return ui;
    for (k = 1; k <= 3; k++)
        if (ui_game_mode(win >> 16, win & 0xffff, k, NULL, 0) == game) return k;
    return ui;
}

static int join(wchar_t* out, const wchar_t* dir, const wchar_t* rel) {
    int n = lstrlenW(dir);
    if (n + 1 + lstrlenW(rel) >= MAX_PATH) return 0;
    lstrcpyW(out, dir);
    if (n > 0 && out[n - 1] != L'\\') lstrcatW(out, L"\\");
    lstrcatW(out, rel);
    return 1;
}

static int file_exists(const wchar_t* path) {
    DWORD a = GetFileAttributesW(path);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

/* ganze Datei lesen, NULL wenn nicht vorhanden oder nicht lesbar. Freigabe mit HeapFree. */
static unsigned char* read_file(const wchar_t* path, DWORD* len) {
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    unsigned char* buf;
    DWORD got = 0;
    if (f == INVALID_HANDLE_VALUE) return NULL;
    *len = GetFileSize(f, NULL);
    buf = *len == INVALID_FILE_SIZE ? NULL : HeapAlloc(GetProcessHeap(), 0, *len ? *len : 1);
    if (buf && (!ReadFile(f, buf, *len, &got, NULL) || got != *len)) {
        HeapFree(GetProcessHeap(), 0, buf);
        buf = NULL;
    }
    CloseHandle(f);
    return buf;
}

/* fehlende Ordner auf dem Weg zu path anlegen */
static void make_parent_dirs(const wchar_t* path) {
    wchar_t dir[MAX_PATH];
    int i;
    lstrcpyW(dir, path);
    for (i = 3; dir[i]; i++) { /* nach "X:\" bzw. "\\" anfangen */
        if (dir[i] == L'\\') {
            dir[i] = 0;
            CreateDirectoryW(dir, NULL);
            dir[i] = L'\\';
        }
    }
}

/* über eine Zwischendatei schreiben, dann ersetzen. Schreibschutz (CD-Kopien) vorher entfernen. */
static int write_file(const wchar_t* path, const unsigned char* data, DWORD len) {
    wchar_t tmp[MAX_PATH];
    HANDLE f;
    DWORD done = 0;
    if (lstrlenW(path) + 5 >= MAX_PATH) return 0;
    lstrcpyW(tmp, path);
    lstrcatW(tmp, L".new");
    make_parent_dirs(path);
    f = CreateFileW(tmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return 0;
    if (!WriteFile(f, data, len, &done, NULL) || done != len) {
        CloseHandle(f);
        DeleteFileW(tmp);
        return 0;
    }
    CloseHandle(f);
    SetFileAttributesW(path, FILE_ATTRIBUTE_NORMAL);
    if (!MoveFileExW(tmp, path, MOVEFILE_REPLACE_EXISTING)) {
        DeleteFileW(tmp);
        return 0;
    }
    return 1;
}

static int same_hash(const unsigned char* data, DWORD len, const char* expect) {
    char hex[65];
    sha256_hex(data, len, hex);
    return lstrcmpA(hex, expect) == 0;
}

/* Zeile "B <pfad>" bzw. "N <pfad>" an den Manifest-Puffer hängen (Pfade sind ASCII) */
static void manifest_add(char* buf, int* pos, int size, char kind, const wchar_t* rel) {
    int i;
    if (*pos + lstrlenW(rel) + 4 >= size) return;
    buf[(*pos)++] = kind;
    buf[(*pos)++] = ' ';
    for (i = 0; rel[i]; i++) buf[(*pos)++] = (char)rel[i];
    buf[(*pos)++] = '\r';
    buf[(*pos)++] = '\n';
}

static int core_is_installed(const wchar_t* game) {
    wchar_t path[MAX_PATH];
    return join(path, game, MANIFEST) && file_exists(path);
}

/* Liegt im Ordner der Nvidia-Stand? 0 = ja, 2 = Fehler (Meldung per say). */
static int core_detect(const wchar_t* game) {
    wchar_t path[MAX_PATH];
    unsigned char *exe, *d3d;
    DWORD exe_len, d3d_len;
    char exe_hex[65], d3d_hex[65];

    join(path, game, L"StarshipTroopers.exe");
    exe = read_file(path, &exe_len);
    join(path, game, L"D3D.dll");
    d3d = read_file(path, &d3d_len);
    if (!exe || !d3d) {
        say(L"Cannot read StarshipTroopers.exe or D3D.dll in %s", game);
        if (exe) HeapFree(GetProcessHeap(), 0, exe);
        if (d3d) HeapFree(GetProcessHeap(), 0, d3d);
        return 2;
    }
    sha256_hex(exe, exe_len, exe_hex);
    sha256_hex(d3d, d3d_len, d3d_hex);
    HeapFree(GetProcessHeap(), 0, exe);
    HeapFree(GetProcessHeap(), 0, d3d);
    if (lstrcmpA(exe_hex, NV_EXE_SHA) != 0) {
        say(L"Unknown StarshipTroopers.exe (SHA256 %S, D3D.dll %S).", exe_hex, d3d_hex);
        say(L"Supported: the Nvidia patch (29.10.2001). Install it over your game first, then run this setup again.");
        return 2;
    }
    if (lstrcmpA(d3d_hex, NV_D3D_SHA) != 0) {
        say(L"StarshipTroopers.exe is the Nvidia patch, but D3D.dll does not belong to it (SHA256 %S).", d3d_hex);
        say(L"Restore the original D3D.dll of that version and try again.");
        return 2;
    }
    return 0;
}

/* Ziel einer Datei des Nvidia-Stands: Exe und D3D.dll bekommen ihren re-stta-Namen, der Rest bleibt */
static const wchar_t* orig_name(const wchar_t* rel) {
    if (!lstrcmpiW(rel, L"StarshipTroopers.exe")) return ORIG_EXE;
    if (!lstrcmpiW(rel, L"D3D.dll")) return ORIG_D3D;
    return rel;
}

/* Datei des Nvidia-Stands aus dem Spielordner unverändert als .orig übernehmen */
static int add_current(struct todo* todo, int* n_todo, const wchar_t* game, const wchar_t* rel, const char* sha) {
    wchar_t path[MAX_PATH];
    join(path, game, rel);
    todo[*n_todo].data = read_file(path, &todo[*n_todo].len);
    if (!todo[*n_todo].data || !same_hash(todo[*n_todo].data, todo[*n_todo].len, sha)) {
        say(L"%s is missing or modified.", rel);
        return 0;
    }
    todo[(*n_todo)++].rel = orig_name(rel);
    return 1;
}

/*
 * re-stta einspielen. extra: Dateien des Setups für den Spielordner (StarshipTroopers.exe = Starter, D3D.dll,
 * stta-re.dll, Launcher, ...), landen im Manifest. confirm: Rückfrage vor dem Schreiben (NULL = ohne).
 * 0 ok, 1 abgebrochen, 2 Fehler.
 */
static int core_install(const wchar_t* game, const struct todo* extra, int n_extra, int (*confirm)(void)) {
    wchar_t path[MAX_PATH], src_path[MAX_PATH], backup[MAX_PATH];
    char manifest[4096];
    struct todo todo[MAX_TODO];
    int n_todo = 0, i, j, mpos = 0;

    if (core_detect(game)) return 2;
    say(L"Found: Starship Troopers Nvidia patch in %s", game);

    /* alles im Speicher laden und prüfen, bevor etwas geschrieben wird */
    if (!add_current(todo, &n_todo, game, L"StarshipTroopers.exe", NV_EXE_SHA) ||
        !add_current(todo, &n_todo, game, L"D3D.dll", NV_D3D_SHA))
        return 2;
    for (i = 0; i < n_extra; i++) {
        if (n_todo == MAX_TODO) {
            say(L"Too many files in the package.");
            return 2;
        }
        todo[n_todo++] = extra[i];
    }
    /* jede Datei nur einmal: sonst würde sie doppelt gesichert und die Sicherung mit dem neuen Stand überschrieben */
    for (i = 0; i < n_todo; i++)
        for (j = i + 1; j < n_todo; j++)
            if (!lstrcmpiW(todo[i].rel, todo[j].rel)) {
                say(L"%s is twice in the package.", todo[i].rel);
                return 2;
            }

    say(L"Files to write:");
    for (i = 0; i < n_todo; i++) say(L"  %s", todo[i].rel);
    if (confirm && !confirm()) return 1;

    /* Sicherung und Manifest zuerst, dann ersetzen */
    join(backup, game, BACKUP_DIR);
    CreateDirectoryW(backup, NULL);
    for (i = 0; i < n_todo; i++) {
        join(path, game, todo[i].rel);
        if (file_exists(path)) {
            join(src_path, backup, todo[i].rel);
            make_parent_dirs(src_path);
            if (!CopyFileW(path, src_path, FALSE)) {
                say(L"Backup of %s failed (error %lu). Nothing was changed.", todo[i].rel, GetLastError());
                return 2;
            }
            manifest_add(manifest, &mpos, sizeof manifest, 'B', todo[i].rel);
        } else {
            manifest_add(manifest, &mpos, sizeof manifest, 'N', todo[i].rel);
        }
    }
    join(path, game, MANIFEST);
    if (!write_file(path, (unsigned char*)manifest, (DWORD)mpos)) {
        say(L"Cannot write %s (error %lu). Nothing was changed.", MANIFEST, GetLastError());
        return 2;
    }
    for (i = 0; i < n_todo; i++) {
        join(path, game, todo[i].rel);
        if (!write_file(path, todo[i].data, todo[i].len)) {
            say(L"Writing %s failed (error %lu). Uninstall the patch to restore the originals.", todo[i].rel,
                GetLastError());
            return 2;
        }
    }
    say(L"Done. Starship Troopers now runs on re-stta.");
    say(L"Originals are in %s.", BACKUP_DIR);
    return 0;
}

/* Manifest-Zeile "<K> <rel>" vorhanden? */
static int manifest_has(const unsigned char* m, DWORD len, const wchar_t* rel) {
    DWORD i = 0;
    while (i < len) {
        int k = 0;
        int same = 1;
        i += 2; /* Art und Leerzeichen */
        while (i < len && m[i] != '\r' && m[i] != '\n') {
            if (!rel[k] || (wchar_t)m[i] != rel[k]) same = 0;
            i++;
            k++;
        }
        if (same && !rel[k]) return 1;
        while (i < len && (m[i] == '\r' || m[i] == '\n')) i++;
    }
    return 0;
}

/*
 * Update einer bestehenden re-stta-Installation an Ort und Stelle (#4031): Originale zurückholen und neu aufsetzen
 * ginge bei einer Installation über 1.0/1.1 (Setups bis 0.3.2) nicht. Die Sicherung der Originale und das Manifest
 * bleiben, die Dateien des Setups werden überschrieben, neue kommen ins Manifest.
 * Voraussetzung: StarshipTroopers.orig.exe und D3D_orig.dll liegen da und sind die Dateien des Nvidia-Stands.
 * 0 ok, 2 Fehler (vor dem Schreiben, es ist nichts geändert).
 */
static int core_update(const wchar_t* game, const struct todo* extra, int n_extra) {
    wchar_t path[MAX_PATH], dst[MAX_PATH], backup[MAX_PATH];
    char manifest[8192];
    unsigned char* m = NULL;
    unsigned char* d = NULL;
    DWORD mlen = 0;
    DWORD dlen = 0;
    int i = 0;
    int j = 0;
    int mpos = 0;
    int ok = 0;

    join(path, game, MANIFEST);
    m = read_file(path, &mlen);
    if (!m || mlen > 4096 || n_extra > MAX_TODO) {
        say(L"Cannot read the manifest of the installed re-stta.");
        return 2;
    }
    for (i = 0; i < 2; i++) {
        join(path, game, i ? ORIG_D3D : ORIG_EXE);
        d = read_file(path, &dlen);
        ok = d && same_hash(d, dlen, i ? NV_D3D_SHA : NV_EXE_SHA);
        if (d) HeapFree(GetProcessHeap(), 0, d);
        if (!ok) {
            say(L"%s is missing or not the file of the Nvidia patch. Uninstall first, install the official Nvidia "
                L"patch (29.10.2001) over the game and run this setup again.",
                i ? ORIG_D3D : ORIG_EXE);
            HeapFree(GetProcessHeap(), 0, m);
            return 2;
        }
    }
    for (i = 0; i < n_extra; i++)
        for (j = i + 1; j < n_extra; j++)
            if (!lstrcmpiW(extra[i].rel, extra[j].rel)) {
                say(L"%s is twice in the package.", extra[i].rel);
                HeapFree(GetProcessHeap(), 0, m);
                return 2;
            }
    memcpy(manifest, m, mlen);
    mpos = (int)mlen;
    join(backup, game, BACKUP_DIR);
    CreateDirectoryW(backup, NULL);
    say(L"Files to write:");
    for (i = 0; i < n_extra; i++) {
        say(L"  %s", extra[i].rel);
        if (manifest_has(m, mlen, extra[i].rel)) continue; /* schon im Manifest: Sicherung bleibt */
        join(path, game, extra[i].rel);
        if (file_exists(path)) {
            join(dst, backup, extra[i].rel);
            make_parent_dirs(dst);
            if (!CopyFileW(path, dst, FALSE)) {
                say(L"Backup of %s failed (error %lu). Nothing was changed.", extra[i].rel, GetLastError());
                HeapFree(GetProcessHeap(), 0, m);
                return 2;
            }
            manifest_add(manifest, &mpos, sizeof manifest, 'B', extra[i].rel);
        } else {
            manifest_add(manifest, &mpos, sizeof manifest, 'N', extra[i].rel);
        }
    }
    HeapFree(GetProcessHeap(), 0, m);
    join(path, game, MANIFEST);
    if (!write_file(path, (unsigned char*)manifest, (DWORD)mpos)) {
        say(L"Cannot write %s (error %lu). Nothing was changed.", MANIFEST, GetLastError());
        return 2;
    }
    for (i = 0; i < n_extra; i++) {
        join(path, game, extra[i].rel);
        SetFileAttributesW(path, FILE_ATTRIBUTE_NORMAL);
        if (!write_file(path, extra[i].data, extra[i].len)) {
            say(L"Writing %s failed (error %lu). Uninstall re-stta to restore the originals.", extra[i].rel,
                GetLastError());
            return 2;
        }
    }
    say(L"Done. re-stta was updated, the backup of the original files is unchanged.");
    return 0;
}

/*
 * Community-Patch (oder anderes Manifest ohne .orig) vor dem Entfernen: Gesicherte Exe oder D3D.dll, die nicht die
 * Nvidia-Dateien sind (1.0/1.1), kämen durch core_undo zurück, und darauf setzt das Setup nichts auf.
 * Dann nichts anfassen. 1 = Entfernen und frisch installieren geht, 0 = abgelehnt (Meldung per say).
 */
static int core_undo_leads_to_nvidia(const wchar_t* game) {
    static const wchar_t* const names[2] = {L"StarshipTroopers.exe", L"D3D.dll"};
    wchar_t path[MAX_PATH];
    int i = 0;
    for (i = 0; i < 2; i++) {
        unsigned char* d = NULL;
        DWORD len = 0;
        int ok = 0;
        wchar_t sub[MAX_PATH];
        lstrcpyW(sub, BACKUP_DIR L"\\");
        lstrcatW(sub, names[i]);
        join(path, game, sub);
        if (!file_exists(path)) continue; /* nicht gesichert: die Datei im Ordner bleibt, wie sie ist */
        d = read_file(path, &len);
        ok = d && same_hash(d, len, i ? NV_D3D_SHA : NV_EXE_SHA);
        if (d) HeapFree(GetProcessHeap(), 0, d);
        if (!ok) {
            say(L"The installed patch was put over an original %s that is not the Nvidia patch version. Removing it "
                L"would bring that file back. Nothing was changed. Install the official Nvidia patch (29.10.2001) "
                L"over the game, uninstall the other patch there, then run this setup again.",
                names[i]);
            return 0;
        }
    }
    return 1;
}

/* leere Ordner von path aufwärts bis stop entfernen */
static void remove_empty_dirs(const wchar_t* path, int stop_len) {
    wchar_t dir[MAX_PATH];
    int i;
    lstrcpyW(dir, path);
    for (i = lstrlenW(dir) - 1; i > stop_len; i--) {
        if (dir[i] == L'\\') {
            dir[i] = 0;
            if (!RemoveDirectoryW(dir)) return;
        }
    }
}

/* Eintrag in "Apps" und Desktop-Verknüpfung eines Setups entfernen, falls sie zu diesem Spielordner gehören */
static void remove_setup_trace(const wchar_t* game, const wchar_t* key) {
    HKEY k;
    wchar_t loc[MAX_PATH], lnk[MAX_PATH];
    DWORD size = sizeof loc, type;
    int mine;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, key, 0, KEY_READ, &k) != ERROR_SUCCESS) return;
    mine = RegQueryValueExW(k, L"InstallLocation", NULL, &type, (BYTE*)loc, &size) == ERROR_SUCCESS && type == REG_SZ &&
           size < sizeof loc && (loc[size / sizeof(wchar_t)] = 0, !lstrcmpiW(loc, game));
    size = sizeof lnk;
    if (mine && RegQueryValueExW(k, L"Shortcut", NULL, &type, (BYTE*)lnk, &size) == ERROR_SUCCESS && type == REG_SZ &&
        size < sizeof lnk) {
        lnk[size / sizeof(wchar_t)] = 0;
        DeleteFileW(lnk);
    }
    RegCloseKey(k);
    if (mine) RegDeleteKeyW(HKEY_CURRENT_USER, key);
}

static void remove_setup_traces(const wchar_t* game) {
    remove_setup_trace(game, UNINSTALL_KEY);
    remove_setup_trace(game, UNINSTALL_KEY_COMMUNITY);
}

/* Originale zurückholen. skip: Datei, die nicht gelöscht werden kann, weil sie gerade läuft (NULL = keine),
   bleibt stehen und wird beim nächsten Neustart gelöscht. 0 ok, 2 Fehler. */
static int core_undo(const wchar_t* game, const wchar_t* skip) {
    wchar_t path[MAX_PATH], saved[MAX_PATH], backup[MAX_PATH], rel[MAX_PATH];
    unsigned char* m;
    DWORD len, i = 0;
    int failed = 0, pass;

    join(path, game, MANIFEST);
    m = read_file(path, &len);
    if (!m) {
        say(L"Neither re-stta nor the community patch is installed in %s (no %s).", game, MANIFEST);
        return 2;
    }
    join(backup, game, BACKUP_DIR);
    /* 1. Durchgang: zurückholen, 2. Durchgang: Sicherung aufräumen (nur wenn alles geklappt hat) */
    for (pass = 0; pass < 2; pass++) {
        if (pass == 1 && failed) break;
        for (i = 0; i < len;) {
            char kind = (char)m[i];
            int r = 0;
            i += 2;
            while (i < len && m[i] != '\r' && m[i] != '\n' && r < MAX_PATH - 1) rel[r++] = m[i++];
            rel[r] = 0;
            while (i < len && (m[i] == '\r' || m[i] == '\n')) i++;
            if (!r) continue;
            join(path, game, rel);
            join(saved, backup, rel);
            if (pass == 0) {
                SetFileAttributesW(path, FILE_ATTRIBUTE_NORMAL);
                if (kind == 'N' && skip && !lstrcmpiW(rel, skip)) {
                    if (!DeleteFileW(path)) MoveFileExW(path, NULL, MOVEFILE_DELAY_UNTIL_REBOOT);
                    say(L"  removed  %s", rel);
                } else if (kind == 'B' && !CopyFileW(saved, path, FALSE)) {
                    say(L"Restoring %s failed (error %lu).", rel, GetLastError());
                    failed = 1;
                } else if (kind == 'N' && !DeleteFileW(path) && GetLastError() != ERROR_FILE_NOT_FOUND) {
                    say(L"Removing %s failed (error %lu).", rel, GetLastError());
                    failed = 1;
                } else {
                    say(L"  %s %s", kind == 'B' ? L"restored" : L"removed ", rel);
                }
            } else if (kind == 'B') {
                SetFileAttributesW(saved, FILE_ATTRIBUTE_NORMAL); /* CopyFile übernimmt den Schreibschutz */
                DeleteFileW(saved);
                remove_empty_dirs(saved, lstrlenW(backup));
            }
        }
    }
    HeapFree(GetProcessHeap(), 0, m);
    if (failed) {
        say(L"Some files could not be restored. The backup in %s was kept.", BACKUP_DIR);
        return 2;
    }
    join(path, game, MANIFEST);
    DeleteFileW(path);
    RemoveDirectoryW(backup);
    /* Protokolle: dinput.dll des Community-Patches, stta-re.dll, eigene D3D.dll, Rückfall des Starters aus dem
       Image (#3175). Unter Program Files schreibt das Spiel (ohne Manifest, also virtualisiert) sie nach
       %LOCALAPPDATA%\VirtualStore\<Pfad ohne Laufwerk>, dort ebenfalls entfernen (Dateien des Spiels bleiben). */
    {
        static const wchar_t* logs[] = {L"sttafix.log", L"stta-re.log", L"stta-d3d.log", L"stta-re-image.log"};
        wchar_t vs[MAX_PATH];
        int n, k;
        n = (int)GetEnvironmentVariableW(L"LOCALAPPDATA", vs, MAX_PATH);
        if (n > 0 && n < MAX_PATH - 14 && game[0] && game[1] == L':' && game[2] == L'\\') {
            lstrcatW(vs, L"\\VirtualStore");
            if (!join(rel, vs, game + 3)) rel[0] = 0;
        } else {
            rel[0] = 0;
        }
        for (k = 0; k < (int)(sizeof logs / sizeof logs[0]); k++) {
            join(path, game, logs[k]);
            DeleteFileW(path);
            if (rel[0] && join(path, rel, logs[k])) DeleteFileW(path);
        }
    }
    remove_setup_traces(game);
    say(L"Done. The original files are back.");
    return 0;
}

#endif
