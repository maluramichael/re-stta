/*
 * Kern des re-stta-Setups: Spieldaten prüfen, Originale sichern, die Engine einspielen, alles zurückholen.
 * Übernommen aus stta-community-patch 0.2.0 (src/patcher/patchcore.h, MIT, eigenes Repo), angepasst für re-stta:
 *   - Die Engine liest nur Spieldaten, keine Exe und keine DLL des Spiels (#5470). Geprüft wird darum, ob die
 *     Daten da sind, nicht welcher Stand der Exe installiert ist.
 *   - Sicherung und Manifest bleiben in sttafix-backup im Format von 0.1.0: Ein vorhandenes Manifest (re-stta mit
 *     Hook-Nachbau bis 0.3.4, Community-Patch oder diese Engine) wird an Ort und Stelle weitergeführt.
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

#define BACKUP_DIR L"sttafix-backup"
#define MANIFEST L"sttafix-backup\\files.txt"
#define MANIFEST_MAX 4096 /* größtes Manifest, das gelesen wird */
#define MAX_TODO 24
/* Eintrag unter "Apps" bzw. "Software" der Systemsteuerung, angelegt vom Setup. Der zweite gehört zum
   Community-Patch: Spielt re-stta darüber, verschwindet auch sein Eintrag. */
#define UNINSTALL_KEY L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\re-stta"
#define UNINSTALL_KEY_COMMUNITY L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\STTACommunityPatch"

static void say(const wchar_t* fmt, ...);

struct todo {
    const wchar_t* rel;
    unsigned char* data;
    DWORD len;
};

/* out = dir + "\" + rel, 0 wenn zu lang */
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

/* nächste Zeile ab *i: Art und Pfad (rel hat MAX_PATH Zeichen). 0 am Ende. */
static int manifest_next(const unsigned char* m, DWORD len, DWORD* i, char* kind, wchar_t* rel) {
    while (*i < len) {
        int r = 0;
        *kind = (char)m[*i];
        *i += 2; /* Art und Leerzeichen */
        while (*i < len && m[*i] != '\r' && m[*i] != '\n' && r < MAX_PATH - 1) rel[r++] = m[(*i)++];
        rel[r] = 0;
        while (*i < len && (m[*i] == '\r' || m[*i] == '\n')) (*i)++;
        if (r) return 1;
    }
    return 0;
}

static int manifest_has(const unsigned char* m, DWORD len, const wchar_t* rel) {
    wchar_t line[MAX_PATH];
    char kind;
    DWORD i = 0;
    while (manifest_next(m, len, &i, &kind, line))
        if (!lstrcmpiW(line, rel)) return 1;
    return 0;
}

static int core_is_installed(const wchar_t* game) {
    wchar_t path[MAX_PATH];
    return join(path, game, MANIFEST) && file_exists(path);
}

/* Hat der Ordner die Daten, die die Engine liest? 0 = ja, 2 = nein (Meldung per say). Fonts\font.b2d liegt auf der CD;
   die Fonts_<sprache>.b2d der Patches nimmt die Engine, wenn sie da sind. */
static int core_detect(const wchar_t* game) {
    static const wchar_t* const need[] = {L"StarshipTroopers.exe", L"Locale", L"units", L"missions",
                                          L"Fonts\\font.b2d"};
    wchar_t path[MAX_PATH];
    int i;
    for (i = 0; i < (int)(sizeof need / sizeof need[0]); i++) {
        if (join(path, game, need[i]) && GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES) continue;
        say(L"%s is missing in %s.", need[i], game);
        return 2;
    }
    return 0;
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

/* Gehört der Eintrag unter "Apps" zum Setup dieses Spielordners? */
static int is_install_location(HKEY k, const wchar_t* game) {
    wchar_t loc[MAX_PATH];
    DWORD size = sizeof loc, type = 0;
    return RegQueryValueExW(k, L"InstallLocation", NULL, &type, (BYTE*)loc, &size) == ERROR_SUCCESS && type == REG_SZ &&
           size < sizeof loc && (loc[size / sizeof(wchar_t)] = 0, !lstrcmpiW(loc, game));
}

/* Spielordner und Desktop-Verknüpfung (NULL = keine neue) im Eintrag festhalten. k braucht KEY_READ | KEY_WRITE.
   Der Wert Shortcut gehört zum Ordner in InstallLocation: Ohne neue Verknüpfung bleibt er nur beim Update desselben
   Ordners, sonst löschte die Deinstallation die Verknüpfung einer anderen Installation (RST-5265). */
static void record_install(HKEY k, const wchar_t* game, const wchar_t* lnk) {
    if (lnk)
        RegSetValueExW(k, L"Shortcut", 0, REG_SZ, (const BYTE*)lnk, (lstrlenW(lnk) + 1) * sizeof(wchar_t));
    else if (!is_install_location(k, game))
        RegDeleteValueW(k, L"Shortcut");
    RegSetValueExW(k, L"InstallLocation", 0, REG_SZ, (const BYTE*)game, (lstrlenW(game) + 1) * sizeof(wchar_t));
}

/* Eintrag in "Apps" und Desktop-Verknüpfung eines Setups entfernen, falls sie zu diesem Spielordner gehören */
static void remove_setup_trace(const wchar_t* game, const wchar_t* key) {
    HKEY k;
    wchar_t lnk[MAX_PATH];
    DWORD size = sizeof lnk, type;
    int mine;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, key, 0, KEY_READ, &k) != ERROR_SUCCESS) return;
    mine = is_install_location(k, game);
    if (mine && RegQueryValueExW(k, L"Shortcut", NULL, &type, (BYTE*)lnk, &size) == ERROR_SUCCESS && type == REG_SZ &&
        size < sizeof lnk) {
        lnk[size / sizeof(wchar_t)] = 0;
        DeleteFileW(lnk);
    }
    RegCloseKey(k);
    if (mine) RegDeleteKeyW(HKEY_CURRENT_USER, key);
}

/* Eine Manifest-Zeile zurücknehmen: "B" aus der Sicherung zurückholen, "N" löschen. 1 = erledigt. */
static int restore_line(const wchar_t* game, char kind, const wchar_t* rel) {
    wchar_t path[MAX_PATH], saved[MAX_PATH], backup[MAX_PATH];
    join(path, game, rel);
    join(backup, game, BACKUP_DIR);
    join(saved, backup, rel);
    SetFileAttributesW(path, FILE_ATTRIBUTE_NORMAL);
    if (kind == 'B') {
        if (CopyFileW(saved, path, FALSE)) return 1;
        say(L"Restoring %s failed (error %lu).", rel, GetLastError());
        return 0;
    }
    if (DeleteFileW(path) || GetLastError() == ERROR_FILE_NOT_FOUND || GetLastError() == ERROR_PATH_NOT_FOUND) return 1;
    say(L"Removing %s failed (error %lu).", rel, GetLastError());
    return 0;
}

/* gesicherte Datei löschen, leere Ordner der Sicherung mit */
static void drop_backup(const wchar_t* game, const wchar_t* rel) {
    wchar_t saved[MAX_PATH], backup[MAX_PATH];
    join(backup, game, BACKUP_DIR);
    join(saved, backup, rel);
    SetFileAttributesW(saved, FILE_ATTRIBUTE_NORMAL); /* CopyFile übernimmt den Schreibschutz */
    DeleteFileW(saved);
    remove_empty_dirs(saved, lstrlenW(backup));
}

/* Programmdateien des Hook-Nachbaus (Setups bis 0.3.4) und des Community-Patches. Die Engine braucht keine davon:
   Ein Setup darüber nimmt sie zurück, auch Wrapper-Dateien, die der Spieler vorher selbst hatte, kommen so wieder. */
static int is_obsolete(const wchar_t* rel) {
    static const wchar_t* const names[] = {L"StarshipTroopers.orig.exe",
                                           L"D3D_orig.dll",
                                           L"D3D.dll",
                                           L"stta-re.dll",
                                           L"stta-image.bin",
                                           L"stta-d3d-image.bin",
                                           L"stta-re-locale.txt",
                                           L"DDraw.dll",
                                           L"D3DImm.dll",
                                           L"dgVoodoo.conf",
                                           L"dinput.dll",
                                           L"sttalauncher.exe"};
    int i;
    for (i = 0; i < (int)(sizeof names / sizeof names[0]); i++)
        if (!lstrcmpiW(rel, names[i])) return 1;
    return 0;
}

/* Zurückgenommene Zeilen fallen aus dem Manifest, gescheiterte bleiben für die Deinstallation stehen. */
static int core_retire(const wchar_t* game) {
    wchar_t path[MAX_PATH], rel[MAX_PATH];
    char manifest[8192], kind;
    unsigned char* m;
    DWORD len, i = 0;
    int pos = 0;
    join(path, game, MANIFEST);
    m = read_file(path, &len);
    if (!m || len >= sizeof manifest) return 2;
    while (manifest_next(m, len, &i, &kind, rel)) {
        if (is_obsolete(rel) && restore_line(game, kind, rel)) {
            say(L"  %s %s", kind == 'B' ? L"restored" : L"removed ", rel);
            if (kind == 'B') drop_backup(game, rel);
            continue;
        }
        manifest_add(manifest, &pos, sizeof manifest, kind, rel);
    }
    HeapFree(GetProcessHeap(), 0, m);
    if (!write_file(path, (unsigned char*)manifest, (DWORD)pos)) {
        say(L"Cannot write %s (error %lu).", MANIFEST, GetLastError());
        return 2;
    }
    return 0;
}

/*
 * re-stta einspielen oder aktualisieren. extra: Dateien des Setups für den Spielordner. Was ein vorhandenes Manifest
 * schon führt, behält seine Sicherung; was neu dazukommt, wird vorher gesichert. Danach gehen die Dateien des
 * Hook-Nachbaus und des Community-Patches zurück. 0 ok, 2 Fehler.
 */
static int core_install(const wchar_t* game, const struct todo* extra, int n_extra) {
    wchar_t path[MAX_PATH], dst[MAX_PATH], backup[MAX_PATH];
    char manifest[8192];
    unsigned char* m = NULL;
    DWORD mlen = 0;
    int i, j, mpos = 0;

    if (core_detect(game)) return 2;
    if (core_is_installed(game)) {
        join(path, game, MANIFEST);
        m = read_file(path, &mlen);
        if (!m || mlen > MANIFEST_MAX) {
            say(L"Cannot read %s.", MANIFEST);
            return 2;
        }
        CopyMemory(manifest, m, mlen);
        mpos = (int)mlen;
    }
    if (n_extra > MAX_TODO) {
        say(L"Too many files in the package.");
        return 2;
    }
    /* jede Datei nur einmal: sonst würde sie doppelt gesichert und die Sicherung mit dem neuen Stand überschrieben */
    for (i = 0; i < n_extra; i++)
        for (j = i + 1; j < n_extra; j++)
            if (!lstrcmpiW(extra[i].rel, extra[j].rel)) {
                say(L"%s is twice in the package.", extra[i].rel);
                return 2;
            }

    /* Sicherung und Manifest zuerst, dann ersetzen */
    join(backup, game, BACKUP_DIR);
    CreateDirectoryW(backup, NULL);
    say(L"Files to write:");
    for (i = 0; i < n_extra; i++) {
        say(L"  %s", extra[i].rel);
        if (m && manifest_has(m, mlen, extra[i].rel)) continue;
        join(path, game, extra[i].rel);
        if (file_exists(path)) {
            join(dst, backup, extra[i].rel);
            make_parent_dirs(dst);
            if (!CopyFileW(path, dst, FALSE)) {
                say(L"Backup of %s failed (error %lu). Nothing was changed.", extra[i].rel, GetLastError());
                return 2;
            }
            manifest_add(manifest, &mpos, sizeof manifest, 'B', extra[i].rel);
        } else {
            manifest_add(manifest, &mpos, sizeof manifest, 'N', extra[i].rel);
        }
    }
    if (m) HeapFree(GetProcessHeap(), 0, m);
    join(path, game, MANIFEST);
    if (!write_file(path, (unsigned char*)manifest, (DWORD)mpos)) {
        say(L"Cannot write %s (error %lu). Nothing was changed.", MANIFEST, GetLastError());
        return 2;
    }
    for (i = 0; i < n_extra; i++) {
        join(path, game, extra[i].rel);
        if (!write_file(path, extra[i].data, extra[i].len)) {
            say(L"Writing %s failed (error %lu). Close the game and run the setup again, or uninstall to restore "
                L"the originals.",
                extra[i].rel, GetLastError());
            return 2;
        }
    }
    if (core_retire(game)) return 2;
    remove_setup_trace(game, UNINSTALL_KEY_COMMUNITY);
    say(L"Done. Starship Troopers now runs on re-stta.");
    say(L"Originals are in %s.", BACKUP_DIR);
    return 0;
}

/* Originale zurückholen. skip: Datei, die nicht gelöscht werden kann, weil sie gerade läuft (NULL = keine),
   bleibt stehen und wird beim nächsten Neustart gelöscht. 0 ok, 2 Fehler. */
static int core_undo(const wchar_t* game, const wchar_t* skip) {
    wchar_t path[MAX_PATH], rel[MAX_PATH];
    unsigned char* m;
    char kind;
    DWORD len, i = 0;
    int failed = 0;

    join(path, game, MANIFEST);
    m = read_file(path, &len);
    if (!m) {
        say(L"Neither re-stta nor the community patch is installed in %s (no %s).", game, MANIFEST);
        return 2;
    }
    while (manifest_next(m, len, &i, &kind, rel)) {
        if (kind == 'N' && skip && !lstrcmpiW(rel, skip)) {
            join(path, game, rel);
            if (!DeleteFileW(path)) MoveFileExW(path, NULL, MOVEFILE_DELAY_UNTIL_REBOOT);
        } else if (!restore_line(game, kind, rel)) {
            failed = 1;
            continue;
        }
        say(L"  %s %s", kind == 'B' ? L"restored" : L"removed ", rel);
    }
    if (failed) {
        HeapFree(GetProcessHeap(), 0, m);
        say(L"Some files could not be restored. The backup in %s was kept.", BACKUP_DIR);
        return 2;
    }
    /* Sicherung erst aufräumen, wenn alles zurück ist */
    for (i = 0; manifest_next(m, len, &i, &kind, rel);)
        if (kind == 'B') drop_backup(game, rel);
    HeapFree(GetProcessHeap(), 0, m);
    join(path, game, MANIFEST);
    DeleteFileW(path);
    join(path, game, BACKUP_DIR);
    RemoveDirectoryW(path);
    /* Protokolle: Engine und ihr Launcher (dazu dessen gemerkter Spielordner), dazu die alten des Hook-Nachbaus. sttafix.log (Community-Patch) bleibt.
       Unter Program Files schrieb der Nachbau (ohne Manifest, also virtualisiert) nach
       %LOCALAPPDATA%\VirtualStore\<Pfad ohne Laufwerk>, dort ebenfalls entfernen (Dateien des Spiels bleiben). */
    {
        static const wchar_t* logs[] = {L"stta-re.log", L"stta-d3d.log", L"stta-re-image.log", L"restta.log",
                                        L"restta-launcher.log",
                                        L"restta-launcher.ini"};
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
    remove_setup_trace(game, UNINSTALL_KEY);
    remove_setup_trace(game, UNINSTALL_KEY_COMMUNITY);
    say(L"Done. The original files are back.");
    return 0;
}

#endif
