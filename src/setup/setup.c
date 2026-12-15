/*
 * re-stta: Setup und Launcher in einer Datei (Fenster, ohne C-Laufzeit). Übernommen aus stta-community-patch
 * 0.2.0 (src/patcher/sttasetup.c, MIT, eigenes Repo) und für re-stta angepasst (docs/installer.md).
 *
 *   restta-setup.exe                       Setup: Spielordner suchen, re-stta einspielen, Launcher anlegen
 *   restta-launcher.exe (im Spielordner)   Launcher: Einstellungen, Spiel starten, re-stta entfernen
 *   ... /install "<ordner>" [/noshortcut] [/quiet]
 *   ... /uninstall "<ordner>" [/yes] [/quiet]
 *
 * Dieselbe Exe ist beides: Liegt sie in einem Spielordner mit Manifest (sttafix-backup\files.txt), ist sie
 * der Launcher, sonst das Setup. Das Setup kopiert sich selbst als restta-launcher.exe in den Spielordner.
 *
 * Nach der Installation: StarshipTroopers.exe ist der Starter (stta.exe), das Original des Nvidia-Stands liegt
 * als StarshipTroopers.orig.exe daneben, D3D.dll ist die eigene, D3D_orig.dll die des Nvidia-Stands. Alte
 * Verknüpfungen auf StarshipTroopers.exe starten damit re-stta. Icons kommen aus StarshipTroopers.orig.exe.
 * Zum Schluss erzeugt der Starter stta-image.bin (make_image), damit startet das Spiel im eigenen Image (#3175).
 *
 * Payload: Deltas (Daten des Nvidia-Stands aus dem Community-Patch) und die re-stta-Dateien stecken als RCDATA
 * in der Exe (payload.h und payload-<config>.rc erzeugt CMake). Jede Payload-Datei außer *.dlt landet unter
 * ihrem Namen im Spielordner.
 *
 * Setup und re-stta-Dateien laufen ab XP SP3 (#3248: stta.exe, stta-re.dll und D3D.dll bringen eigene Thunks
 * für die Vista-Importe der VS-2022-Laufzeit mit, src/xp).
 *
 * Rechte und Einstellungen wie in 0.2.0: asInvoker, bei Bedarf runas; der Launcher schreibt die Werte des
 * Konfigurationsprogramms in den VirtualStore des Spiels und nach HKLM.
 *
 * Ausgaben auf Englisch (öffentliches Paket), Kommentare deutsch wie im übrigen Repo.
 */
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <stdarg.h>
#include "setup_ids.h"

#ifndef RESTTA_VERSION
#define RESTTA_VERSION "dev"
#endif
#define WIDEN2(x) L##x
#define WIDEN(x) WIDEN2(x)
#define VERSION_W WIDEN(RESTTA_VERSION)

#define TITLE L"re-stta"
#define LAUNCHER_EXE L"restta-launcher.exe"
#define SHORTCUT_NAME L"Starship Troopers (re-stta).lnk"
#define OWN_KEY L"Software\\re-stta"
#define HELP_URL L"https://github.com/maluramichael/re-stta#troubleshooting"
#define BTS_GENERAL L"SPPD\\v1.00.000\\Display\\General"
#define BTS_PREFS L"SPPD\\v1.00.000\\Display\\{5D81DC88-A7D2-4BFE-AF63-9CA4C08B4BEE}\\Preferences"
#ifndef BCM_SETSHIELD
#define BCM_SETSHIELD 0x160C
#endif

static wchar_t logbuf[16384];
static int loglen, mute, quiet, elevated_run;
static wchar_t lastmsg[1100];
static HWND log_hwnd;
static wchar_t self_path[MAX_PATH], self_dir[MAX_PATH];

static void say(const wchar_t* fmt, ...) {
    va_list ap;
    int n;
    va_start(ap, fmt);
    n = wvsprintfW(lastmsg, fmt, ap);
    va_end(ap);
    if (mute || loglen + n + 3 >= (int)(sizeof logbuf / sizeof logbuf[0])) return;
    lstrcpyW(logbuf + loglen, lastmsg);
    loglen += n;
    logbuf[loglen++] = L'\r';
    logbuf[loglen++] = L'\n';
    logbuf[loglen] = 0;
    if (log_hwnd) {
        ShowWindow(log_hwnd, SW_SHOW);
        SetWindowTextW(log_hwnd, logbuf);
        SendMessageW(log_hwnd, EM_LINESCROLL, 0, 0xFFFF);
    }
}

static void write_log(void);

#include "patchcore.h"
#include "payload.h"

static unsigned char* pkg_load(const wchar_t* name, DWORD* len) {
    int i;
    HRSRC r;
    HGLOBAL g;
    unsigned char* buf;
    for (i = 0; i < (int)(sizeof payload / sizeof payload[0]); i++) {
        if (lstrcmpiW(payload[i].name, name)) continue;
        r = FindResourceW(NULL, MAKEINTRESOURCEW(payload[i].id), (LPCWSTR)RT_RCDATA);
        g = r ? LoadResource(NULL, r) : NULL;
        if (!g) return NULL;
        *len = SizeofResource(NULL, r);
        buf = HeapAlloc(GetProcessHeap(), 0, *len ? *len : 1);
        if (buf) CopyMemory(buf, LockResource(g), *len);
        return buf;
    }
    return NULL;
}

/* ---------- kleine Helfer ---------- */

static int is_vista(void) {
    /* GetVersion: ohne Kompatibilitäts-Manifest höchstens 6.2, für ">= Vista" reicht das */
#pragma warning(suppress : 4996)
    return LOBYTE(LOWORD(GetVersion())) >= 6;
}

/* dgVoodoo2 (DDraw.dll, D3DImm.dll, dgVoodoo.conf) ab Windows 7: Ohne Wrapper scheitert unter Windows 10/11 die
   D3D-Initialisierung (kein Fenster, docs/installer.md), dgVoodoo braucht Direct3D 11. Unter XP und Vista läuft das
   Spiel über das DirectDraw des Systems, dort bleiben die Dateien weg. Unsere dgVoodoo.conf hat FullScreenMode = true:
   Damit entscheidet der Registry-Wert "Full Screen" des Launchers (geprüft 3.12.2026: 0 ergibt ein Fenster), der
   Launcher muss die Datei nicht ändern. Das könnte er unter Program Files ohne Adminrechte auch nicht. */
static int is_win7(void) {
#pragma warning(suppress : 4996)
    DWORD v = GetVersion();
    return LOBYTE(LOWORD(v)) > 6 || (LOBYTE(LOWORD(v)) == 6 && HIBYTE(LOWORD(v)) >= 1);
}

static int is_wrapper_file(const wchar_t* name) {
    return !lstrcmpiW(name, L"DDraw.dll") || !lstrcmpiW(name, L"D3DImm.dll") || !lstrcmpiW(name, L"dgVoodoo.conf");
}

static void trim_dir(wchar_t* d) {
    int n = lstrlenW(d);
    while (n > 3 && d[n - 1] == L'\\') d[--n] = 0;
}

static void strip_last(wchar_t* path) {
    wchar_t *p, *slash = NULL;
    for (p = path; *p; p++)
        if (*p == L'\\') slash = p;
    if (slash) *slash = 0;
}

static const wchar_t* last_part(const wchar_t* path) {
    const wchar_t *p, *r = path;
    for (p = path; *p; p++)
        if (*p == L'\\') r = p + 1;
    return r;
}

static int contains(const wchar_t* hay, const wchar_t* needle) {
    int i, j;
    for (i = 0; hay[i]; i++) {
        for (j = 0; needle[j] && hay[i + j] == needle[j]; j++) {
        }
        if (!needle[j]) return 1;
    }
    return 0;
}

static int game_ok(const wchar_t* dir) {
    wchar_t p[MAX_PATH];
    return dir[0] && join(p, dir, L"StarshipTroopers.exe") && file_exists(p);
}

/* Spielordner nicht beschreibbar und Windows mit UAC: dann muss das Programm mit runas neu starten */
static int needs_elevation(const wchar_t* dir) {
    wchar_t p[MAX_PATH];
    HANDLE f;
    if (!is_vista() || !join(p, dir, L"restta-write-test.tmp")) return 0;
    f = CreateFileW(p, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE,
                    NULL);
    if (f != INVALID_HANDLE_VALUE) {
        CloseHandle(f);
        return 0;
    }
    return GetLastError() == ERROR_ACCESS_DENIED;
}

static int relaunch(const wchar_t* exe, const wchar_t* args, int elevate) {
    SHELLEXECUTEINFOW sei;
    ZeroMemory(&sei, sizeof sei);
    sei.cbSize = sizeof sei;
    sei.fMask = SEE_MASK_NOASYNC;
    sei.lpVerb = elevate ? L"runas" : NULL;
    sei.lpFile = exe;
    sei.lpParameters = args;
    sei.nShow = SW_SHOWNORMAL;
    return ShellExecuteExW(&sei);
}

static int reg_str(HKEY root, const wchar_t* key, const wchar_t* name, wchar_t* out, DWORD chars) {
    HKEY k;
    DWORD size = (chars - 1) * sizeof(wchar_t), type;
    int ok = 0;
    if (RegOpenKeyExW(root, key, 0, KEY_READ, &k) != ERROR_SUCCESS) return 0;
    if (RegQueryValueExW(k, name, NULL, &type, (BYTE*)out, &size) == ERROR_SUCCESS &&
        (type == REG_SZ || type == REG_EXPAND_SZ)) {
        out[size / sizeof(wchar_t)] = 0;
        ok = 1;
    }
    RegCloseKey(k);
    return ok;
}

static void reg_set_str(HKEY k, const wchar_t* name, const wchar_t* v) {
    RegSetValueExW(k, name, 0, REG_SZ, (const BYTE*)v, (lstrlenW(v) + 1) * sizeof(wchar_t));
}

static void reg_set_dword(HKEY k, const wchar_t* name, DWORD v) {
    RegSetValueExW(k, name, 0, REG_DWORD, (const BYTE*)&v, sizeof v);
}

/* ---------- Spielordner finden (Setup) ---------- */

/* Der Original-Installer (InstallShield) nutzt laut value.shl PRODUCT_KEY=StarshipTroopers.exe, also
   vermutlich App Paths\StarshipTroopers.exe. Dazu die Uninstall-Einträge und zwei übliche Ordner.
   Auf dem XP-Testrechner (Original-Installer) findet das Setup den Ordner, welcher Weg greift, ist nicht einzeln
   geprüft. Findet sich nichts, wählt der Spieler den Ordner. */
static int find_game(wchar_t* out) {
    static const wchar_t* guesses[] = {L"\\Hasbro Interactive\\Starship Troopers", L"\\Starship Troopers"};
    const wchar_t* ukey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall";
    wchar_t buf[MAX_PATH], sub[256], key[400];
    HKEY k;
    DWORD i, n;
    int ok = 0;

    if (game_ok(self_dir)) {
        lstrcpyW(out, self_dir);
        return 1;
    }
    if (reg_str(HKEY_LOCAL_MACHINE, L"Software\\Microsoft\\Windows\\CurrentVersion\\App Paths\\StarshipTroopers.exe",
                L"Path", buf, MAX_PATH)) {
        trim_dir(buf);
        if (game_ok(buf)) {
            lstrcpyW(out, buf);
            return 1;
        }
    }
    if (reg_str(HKEY_LOCAL_MACHINE, L"Software\\Microsoft\\Windows\\CurrentVersion\\App Paths\\StarshipTroopers.exe",
                NULL, buf, MAX_PATH)) {
        wchar_t* p = buf;
        if (*p == L'"') {
            p++;
            p[lstrlenW(p) - 1] = 0;
        }
        strip_last(p);
        if (game_ok(p)) {
            lstrcpyW(out, p);
            return 1;
        }
    }
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, ukey, 0, KEY_READ, &k) == ERROR_SUCCESS) {
        for (i = 0; !ok && (n = 256, RegEnumKeyExW(k, i, sub, &n, NULL, NULL, NULL, NULL)) == ERROR_SUCCESS; i++) {
            wsprintfW(key, L"%s\\%s", ukey, sub);
            if (reg_str(HKEY_LOCAL_MACHINE, key, L"DisplayName", buf, MAX_PATH) &&
                contains(buf, L"Starship Troopers") &&
                reg_str(HKEY_LOCAL_MACHINE, key, L"InstallLocation", buf, MAX_PATH)) {
                trim_dir(buf);
                if (game_ok(buf)) {
                    lstrcpyW(out, buf);
                    ok = 1;
                }
            }
        }
        RegCloseKey(k);
        if (ok) return 1;
    }
    for (i = 0; i < 2; i++) {
        if (SHGetSpecialFolderPathW(NULL, buf, CSIDL_PROGRAM_FILES, FALSE) &&
            lstrlenW(buf) + lstrlenW(guesses[i]) < MAX_PATH) {
            lstrcatW(buf, guesses[i]);
            if (game_ok(buf)) {
                lstrcpyW(out, buf);
                return 1;
            }
        }
    }
    return 0;
}

static int browse_for_game(HWND owner, wchar_t* out) {
    BROWSEINFOW bi;
    LPITEMIDLIST pidl;
    int ok;
    ZeroMemory(&bi, sizeof bi);
    bi.hwndOwner = owner;
    bi.lpszTitle = L"Select the Starship Troopers game folder";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    pidl = SHBrowseForFolderW(&bi);
    if (!pidl) return 0;
    ok = SHGetPathFromIDListW(pidl, out);
    CoTaskMemFree(pidl);
    return ok;
}

/* ---------- Installieren und Entfernen ---------- */

static int make_shortcut(const wchar_t* dir, wchar_t* lnk) {
    wchar_t desk[MAX_PATH], target[MAX_PATH], icon[MAX_PATH];
    IShellLinkW* sl;
    IPersistFile* pf;
    int ok = 0;
    if (!SHGetSpecialFolderPathW(NULL, desk, CSIDL_DESKTOPDIRECTORY, TRUE) || !join(lnk, desk, SHORTCUT_NAME)) return 0;
    join(target, dir, LAUNCHER_EXE);
    lstrcpyW(icon, target); /* #3310: eigenes Icon des Launchers */
    if (FAILED(CoCreateInstance(&CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, &IID_IShellLinkW, (void**)&sl))) return 0;
    sl->lpVtbl->SetPath(sl, target);
    sl->lpVtbl->SetWorkingDirectory(sl, dir);
    sl->lpVtbl->SetIconLocation(sl, icon, 0);
    sl->lpVtbl->SetDescription(sl, L"Starship Troopers: Terran Ascendancy with re-stta");
    if (SUCCEEDED(sl->lpVtbl->QueryInterface(sl, &IID_IPersistFile, (void**)&pf))) {
        ok = SUCCEEDED(pf->lpVtbl->Save(pf, lnk, TRUE));
        pf->lpVtbl->Release(pf);
    }
    sl->lpVtbl->Release(sl);
    return ok;
}

static void register_uninstall(const wchar_t* dir, const wchar_t* lnk) {
    HKEY k;
    wchar_t buf[2 * MAX_PATH + 40];
    if (RegCreateKeyExW(HKEY_CURRENT_USER, UNINSTALL_KEY, 0, NULL, 0, KEY_WRITE, NULL, &k, NULL) != ERROR_SUCCESS) {
        say(L"Could not add the entry to the installed programs list.");
        return;
    }
    reg_set_str(k, L"DisplayName", L"Starship Troopers re-stta");
    reg_set_str(k, L"DisplayVersion", VERSION_W);
    reg_set_str(k, L"Publisher", L"re-stta");
    reg_set_str(k, L"URLInfoAbout", L"https://github.com/maluramichael/re-stta");
    reg_set_str(k, L"InstallLocation", dir);
    wsprintfW(buf, L"\"%s\\%s\" /uninstall \"%s\"", dir, LAUNCHER_EXE, dir);
    reg_set_str(k, L"UninstallString", buf);
    join(buf, dir, LAUNCHER_EXE); /* #3310: eigenes Icon des Launchers */
    lstrcatW(buf, L",0");
    reg_set_str(k, L"DisplayIcon", buf);
    if (lnk) reg_set_str(k, L"Shortcut", lnk);
    reg_set_dword(k, L"NoModify", 1);
    reg_set_dword(k, L"NoRepair", 1);
    RegCloseKey(k);
}

/* Spiel-Icon in den Starter übernehmen: RT_ICON und RT_GROUP_ICON aus StarshipTroopers.orig.exe nach
   StarshipTroopers.exe. Die Icon-Daten kommen so aus der Installation des Spielers, nicht aus dem Repo. */
struct icon_copy {
    HANDLE upd;
    int n;
};

static BOOL CALLBACK icon_lang(HMODULE m, LPCWSTR type, LPCWSTR name, WORD lang, LONG_PTR p) {
    struct icon_copy* c = (struct icon_copy*)p;
    HRSRC r = FindResourceExW(m, type, name, lang);
    HGLOBAL g = r ? LoadResource(m, r) : NULL;
    if (g && UpdateResourceW(c->upd, type, name, lang, LockResource(g), SizeofResource(m, r))) c->n++;
    return TRUE;
}

static BOOL CALLBACK icon_name(HMODULE m, LPCWSTR type, LPWSTR name, LONG_PTR p) {
    EnumResourceLanguagesW(m, type, name, icon_lang, p);
    return TRUE;
}

static void copy_icon(const wchar_t* dir) {
    wchar_t src[MAX_PATH], dst[MAX_PATH];
    struct icon_copy c;
    HMODULE m;
    /* Unter XP nicht: UpdateResourceW von XP SP3 hängt an den Starter (ohne .rsrc, weil stta.exe ohne Manifest gelinkt
       ist) einen leeren Abschnitt und setzt SizeOfImage auf 0, danach startet er nicht mehr
       (XP-Testrechner, 30.11.2026, #3248). Verknüpfungen und Uninstall-Eintrag nehmen ihr Icon ohnehin aus
       StarshipTroopers.orig.exe. */
    if (!is_vista()) return;
    c.n = 0;
    join(src, dir, ORIG_EXE);
    join(dst, dir, L"StarshipTroopers.exe");
    m = LoadLibraryExW(src, NULL, LOAD_LIBRARY_AS_DATAFILE);
    if (!m) return;
    c.upd = BeginUpdateResourceW(dst, FALSE);
    if (c.upd) {
        EnumResourceNamesW(m, (LPCWSTR)RT_ICON, icon_name, (LONG_PTR)&c);
        EnumResourceNamesW(m, (LPCWSTR)RT_GROUP_ICON, icon_name, (LONG_PTR)&c);
        if (!EndUpdateResourceW(c.upd, c.n == 0)) c.n = 0;
    }
    FreeLibrary(m);
    if (!c.n) say(L"Could not copy the game icon to StarshipTroopers.exe (the game works anyway).");
}

/* stta-image.bin (#3175): Der installierte Starter erzeugt sie aus StarshipTroopers.orig.exe, danach läuft das Spiel
   im eigenen Image. Erst ins Manifest ("N"), dann erzeugen: core_undo löscht sie so beim Entfernen und vor jeder
   Neuinstallation, ein neues stta-re.dll bekommt immer ein passendes Image. Scheitert es, startet der Starter das
   Spiel wie bisher über die Original-Exe. */
#define IMAGE_FILE L"stta-image.bin"
#define D3D_IMAGE_FILE L"stta-d3d-image.bin" /* dasselbe für D3D_orig.dll (#3175 Schritt 5) */

static void make_image(const wchar_t* dir) {
    wchar_t path[MAX_PATH], cmd[MAX_PATH + 32];
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    unsigned char *m, *out;
    DWORD len, code = 3; /* Starter nicht gestartet: beide fehlen */
    int pos;
    join(path, dir, MANIFEST);
    m = read_file(path, &len);
    if (!m) return;
    out = HeapAlloc(GetProcessHeap(), 0, len + 64);
    if (!out) return;
    CopyMemory(out, m, len);
    HeapFree(GetProcessHeap(), 0, m);
    pos = (int)len;
    /* beim Update steht sie schon drin */
    if (!manifest_has(out, len, IMAGE_FILE)) manifest_add((char*)out, &pos, (int)len + 64, 'N', IMAGE_FILE);
    if (!manifest_has(out, len, D3D_IMAGE_FILE)) manifest_add((char*)out, &pos, (int)len + 64, 'N', D3D_IMAGE_FILE);
    if (!write_file(path, out, (DWORD)pos)) {
        HeapFree(GetProcessHeap(), 0, out);
        return;
    }
    HeapFree(GetProcessHeap(), 0, out);
    join(path, dir, L"StarshipTroopers.exe");
    wsprintfW(cmd, L"\"%s\" --make-image", path);
    ZeroMemory(&si, sizeof si);
    si.cb = sizeof si;
    if (CreateProcessW(path, cmd, NULL, NULL, FALSE, 0, NULL, dir, &si, &pi)) {
        WaitForSingleObject(pi.hProcess, 60000);
        GetExitCodeProcess(pi.hProcess, &code);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    /* Exitcode des Starters: Bit 1 Exe-Image fehlt, Bit 2 D3D-Image fehlt (src/launcher/launcher.cpp) */
    if (code & ~2u)
        say(L"Could not prepare %s (details in stta-re.log). The game starts the old way.", IMAGE_FILE);
    else
        say(L"Prepared %s.", IMAGE_FILE);
    if (code & 2)
        say(L"Could not prepare %s (details in stta-d3d.log). The game uses D3D_orig.dll.", D3D_IMAGE_FILE);
    else
        say(L"Prepared %s.", D3D_IMAGE_FILE);
}

/* stta-re-locale.txt aus der Exe des Spielers (1.0: alle Zusatztexte, 1.1: ein Teil, Nvidia: keine; docs/locale.md).
   Die Zuordnung tools/locale_extra_map.txt steckt als RCDATA 1999 im Setup. 1 = *t gefüllt, 0 = keine Texte. */
#ifndef RESTTA_WITH_DELTAS
static int locale_file(const wchar_t* dir, struct todo* t) {
    (void)dir;
    (void)t;
    return 0; /* ohne Deltas gibt es nur den Nvidia-Stand: keine Zusatztexte in der Exe des Spielers */
}
#else
static int locale_file(const wchar_t* dir, struct todo* t) {
    wchar_t path[MAX_PATH];
    unsigned char* exe;
    DWORD len, map_len, cap = 64 * 1024;
    char hex[65];
    const char* stand = NULL;
    HRSRC r = FindResourceW(NULL, MAKEINTRESOURCEW(1999), (LPCWSTR)RT_RCDATA);
    HGLOBAL g = r ? LoadResource(NULL, r) : NULL;
    if (!g || !join(path, dir, L"StarshipTroopers.exe")) return 0;
    exe = read_file(path, &len);
    if (!exe) return 0;
    map_len = SizeofResource(NULL, r);
    sha256_hex(exe, len, hex);
    if (!lstrcmpA(hex, patch_versions[0].exe_sha))
        stand = "v1.0";
    else if (!lstrcmpA(hex, patch_versions[1].exe_sha))
        stand = "v1.1";
    t->rel = L"stta-re-locale.txt";
    t->data = stand ? HeapAlloc(GetProcessHeap(), 0, cap) : NULL;
    t->len = t->data ? locale_extract(exe, len, LockResource(g), map_len, stand, (char*)t->data, cap) : 0;
    HeapFree(GetProcessHeap(), 0, exe);
    if (t->len)
        say(L"Read the missing menu texts from StarshipTroopers.exe %S.", stand + 1);
    else if (t->data)
        HeapFree(GetProcessHeap(), 0, t->data);
    return t->len != 0;
}
#endif /* RESTTA_WITH_DELTAS */

static int do_install(const wchar_t* dir, int shortcut) {
    struct todo extra[MAX_TODO];
    wchar_t lnk[MAX_PATH];
    int rc, i, n = 0, update = 0;
    /* Payload: alles außer den Deltas kommt unter seinem Namen in den Spielordner */
    for (i = 0; i < (int)(sizeof payload / sizeof payload[0]) && n < MAX_TODO - 1; i++) {
        int len = lstrlenW(payload[i].name);
        if (len > 4 && !lstrcmpiW(payload[i].name + len - 4, L".dlt")) continue;
        if (is_wrapper_file(payload[i].name) && !is_win7()) continue;
        extra[n].rel = payload[i].name;
        extra[n].data = pkg_load(payload[i].name, &extra[n].len);
        if (!extra[n++].data) {
            say(L"%s is missing in the setup. Download it again.", payload[i].name);
            return 2;
        }
    }
    extra[n].rel = LAUNCHER_EXE;
    extra[n].data = read_file(self_path, &extra[n].len);
    if (!extra[n++].data) {
        say(L"Cannot read %s.", self_path);
        return 2;
    }
    if (core_is_installed(dir)) {
#ifdef RESTTA_WITH_DELTAS
        say(L"Removing the installed re-stta or community patch first.");
        if (core_undo(dir, NULL)) return 2;
#else
        /* ohne Deltas lässt sich der Nvidia-Stand nicht neu erzeugen: eine re-stta-Installation (sie hat die
           Original-Exe als .orig) wird an Ort und Stelle aktualisiert, nur der Community-Patch wird wie bisher zuerst
           entfernt */
        wchar_t orig[MAX_PATH];
        update = join(orig, dir, ORIG_EXE) && file_exists(orig);
        if (!update) {
            if (!core_undo_leads_to_nvidia(dir)) return 2;
            say(L"Removing the installed community patch first.");
            if (core_undo(dir, NULL)) return 2;
        }
#endif
    }
    for (i = 0; i < n && lstrcmpiW(extra[i].rel, L"stta-re-locale.txt"); i++) {
    }
    if (i == n && n < MAX_TODO) n += locale_file(dir, &extra[n]); /* Setup ohne die Datei (GitHub) */
    rc = update ? core_update(dir, extra, n) : core_install(dir, extra, n, NULL);
    if (rc) return rc;
    copy_icon(dir);
    make_image(dir);
    if (shortcut && !make_shortcut(dir, lnk)) {
        say(L"Could not create the desktop shortcut.");
        shortcut = 0;
    }
    register_uninstall(dir, shortcut ? lnk : NULL);
    return 0;
}

static int run_uninstall(const wchar_t* dir, DWORD wait_pid, int yes) {
    wchar_t tmp[MAX_PATH], exe[MAX_PATH], args[MAX_PATH + 64];
    int rc;
    if (!core_is_installed(dir)) {
        if (!quiet) MessageBoxW(NULL, L"re-stta is not installed in this folder.", TITLE, MB_ICONINFORMATION);
        return 2;
    }
    if (!yes && !quiet &&
        MessageBoxW(NULL, L"Remove re-stta and restore the original game files?", TITLE, MB_YESNO | MB_ICONQUESTION) !=
            IDYES)
        return 1;
    /* Eine laufende Exe lässt sich nicht löschen: aus dem Spielordner heraus über eine Kopie im Temp-Ordner */
    if (!wait_pid && !lstrcmpiW(self_dir, dir)) {
        GetTempPathW(MAX_PATH, tmp);
        if (!join(exe, tmp, L"restta-uninstall.exe") || !CopyFileW(self_path, exe, FALSE)) {
            say(L"Cannot copy the uninstaller to %s (error %lu).", tmp, GetLastError());
            if (!quiet) MessageBoxW(NULL, logbuf, TITLE, MB_ICONERROR);
            return 2;
        }
        wsprintfW(args, L"/uninstall \"%s\" /yes /wait %lu%s", dir, GetCurrentProcessId(), quiet ? L" /quiet" : L"");
        return relaunch(exe, args, needs_elevation(dir)) ? 0 : 2;
    }
    if (wait_pid) {
        HANDLE p = OpenProcess(SYNCHRONIZE, FALSE, wait_pid);
        if (p) {
            WaitForSingleObject(p, 15000);
            CloseHandle(p);
        }
    }
    if (!elevated_run && needs_elevation(dir)) {
        wsprintfW(args, L"/uninstall \"%s\" /yes /elevated%s", dir, quiet ? L" /quiet" : L"");
        return relaunch(self_path, args, 1) ? 0 : 2;
    }
    rc = core_undo(dir, LAUNCHER_EXE);
    if (wait_pid) MoveFileExW(self_path, NULL, MOVEFILE_DELAY_UNTIL_REBOOT); /* Temp-Kopie, klappt nur als Admin */
    if (!quiet) {
        if (rc)
            MessageBoxW(NULL, logbuf, TITLE L": uninstall failed", MB_ICONERROR);
        else
            MessageBoxW(NULL, L"re-stta was removed. The original game files are back.", TITLE, MB_ICONINFORMATION);
    }
    return rc;
}

/* ---------- Kopfzeile beider Fenster ---------- */

static HFONT title_font, sub_font;
static HICON header_icon;

static HFONT make_font(HDC dc, int pt, int weight) {
    LOGFONTW lf;
    ZeroMemory(&lf, sizeof lf);
    lf.lfHeight = -MulDiv(pt, GetDeviceCaps(dc, LOGPIXELSY), 72);
    lf.lfWeight = weight;
    lf.lfQuality = CLEARTYPE_QUALITY;
    lstrcpyW(lf.lfFaceName, L"Segoe UI");
    return CreateFontIndirectW(&lf);
}

static void header_paint(HWND dlg, const wchar_t* title, const wchar_t* sub) {
    PAINTSTRUCT ps;
    RECT band = {0, 0, 300, 44}, client, line;
    HDC dc = BeginPaint(dlg, &ps);
    HBRUSH b;
    int x;
    MapDialogRect(dlg, &band);
    GetClientRect(dlg, &client);
    band.right = client.right;
    if (!title_font) {
        title_font = make_font(dc, 16, FW_BOLD);
        sub_font = make_font(dc, 9, FW_NORMAL);
    }
    b = CreateSolidBrush(RGB(22, 26, 34));
    FillRect(dc, &band, b);
    DeleteObject(b);
    line = band;
    line.top = band.bottom - (band.bottom / 22 + 1);
    b = CreateSolidBrush(RGB(204, 112, 32));
    FillRect(dc, &line, b);
    DeleteObject(b);
    x = band.bottom / 4;
    if (header_icon) {
        int size = band.bottom * 3 / 5 / 32 * 32; /* ganzzahlig vergrößern, das Spiel-Icon hat nur 32x32 */
        if (size < 32) size = 32;
        DrawIconEx(dc, x, (band.bottom - size) / 2, header_icon, size, size, 0, NULL, DI_NORMAL);
        x += size + band.bottom / 4;
    }
    SetBkMode(dc, TRANSPARENT);
    SelectObject(dc, title_font);
    SetTextColor(dc, RGB(255, 255, 255));
    TextOutW(dc, x, band.bottom / 6, title, lstrlenW(title));
    SelectObject(dc, sub_font);
    SetTextColor(dc, RGB(165, 175, 190));
    TextOutW(dc, x, band.bottom * 3 / 5, sub, lstrlenW(sub));
    EndPaint(dlg, &ps);
}

/* Eigenes Icon (#3310, Ressource 1 aus tools/make-icon.ps1) für Kopfzeile und Fenster: Man sieht sofort, dass re-stta
   läuft. Vorher kam das Spiel-Icon aus StarshipTroopers.orig.exe. */
static void use_own_icon(HWND dlg) {
    HINSTANCE self = GetModuleHandleW(NULL);
    HICON small_icon = (HICON)LoadImageW(self, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON),
                                         GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);
    header_icon = (HICON)LoadImageW(self, MAKEINTRESOURCEW(1), IMAGE_ICON, 48, 48, LR_DEFAULTCOLOR);
    if (header_icon) SendMessageW(dlg, WM_SETICON, ICON_BIG, (LPARAM)header_icon);
    if (small_icon) SendMessageW(dlg, WM_SETICON, ICON_SMALL, (LPARAM)small_icon);
}

/* ---------- Setup-Fenster ---------- */

static int setup_done;
static wchar_t game_dir[MAX_PATH]; /* Spielordner des Launchers bzw. der Deinstallation aus einem Fenster */
#define RUN_UNINSTALL 100          /* Rückgabe eines Fensters: danach deinstallieren */

struct setup_args {
    const wchar_t* dir; /* "" = suchen */
    int noshortcut, autostart;
};

static void setup_refresh(HWND dlg) {
    wchar_t dir[MAX_PATH], status[1400];
    const struct patch_version* v;
    int can = 0, installed = 0;
    GetDlgItemTextW(dlg, IDC_DIR, dir, MAX_PATH);
    trim_dir(dir);
    if (!game_ok(dir)) {
        lstrcpyW(status,
                 L"Choose the folder where Starship Troopers is installed (the one with StarshipTroopers.exe).");
    } else if (core_is_installed(dir)) {
        lstrcpyW(status,
                 L"re-stta or the community patch is installed in this folder. Reinstall re-stta, or uninstall to get "
                 L"the original files back.");
        can = installed = 1;
    } else {
        mute = 1;
        if (core_detect(dir, &v)) {
            /* Details (Hashes) ins Protokollfeld und nach %TEMP%\restta-setup.log, damit der Spieler sie melden kann */
            mute = 0;
            loglen = 0;
            logbuf[0] = 0;
            say(L"Checked %s:", dir);
            core_detect(dir, &v);
            say(L"Fix: install the official Nvidia patch (29.10.2001) for Starship Troopers over this installation, "
                L"then run this "
                L"setup again. "
                L"It replaces StarshipTroopers.exe and D3D.dll with known files. Help: " HELP_URL);
            write_log();
            lstrcpyW(status,
                     L"This game version is not supported. Install the official Nvidia patch (29.10.2001), then run "
                     L"this setup "
                     L"again. Details below.");
        } else {
            wsprintfW(status,
                      L"Found Starship Troopers %s. Setup installs re-stta (based on the Nvidia patch) and keeps a "
                      L"backup of the original files.",
                      v->name);
            can = 1;
        }
        mute = 0;
    }
    if (game_ok(dir) && contains(last_part(dir), L"."))
        lstrcatW(status,
                 L" Warning: the game does not start from a folder with a dot in its name. Rename the folder first.");
    SetDlgItemTextW(dlg, IDC_STATUS, status);
    SetDlgItemTextW(dlg, IDOK, installed ? L"Reinstall" : L"Install");
    EnableWindow(GetDlgItem(dlg, IDOK), can);
    ShowWindow(GetDlgItem(dlg, IDC_UNINSTALL), installed ? SW_SHOW : SW_HIDE);
    SendDlgItemMessageW(dlg, IDOK, BCM_SETSHIELD, 0, can && needs_elevation(dir));
}

static void setup_install(HWND dlg) {
    wchar_t dir[MAX_PATH], args[MAX_PATH + 40], exe[MAX_PATH];
    int shortcut = IsDlgButtonChecked(dlg, IDC_SHORTCUT) == BST_CHECKED, rc;
    GetDlgItemTextW(dlg, IDC_DIR, dir, MAX_PATH);
    trim_dir(dir);
    if (setup_done) {
        join(exe, dir, LAUNCHER_EXE);
        relaunch(exe, NULL, 0);
        EndDialog(dlg, 0);
        return;
    }
    if (!elevated_run && needs_elevation(dir)) {
        wsprintfW(args, L"/install \"%s\"%s", dir, shortcut ? L"" : L" /noshortcut");
        if (relaunch(self_path, args, 1)) EndDialog(dlg, 0);
        return;
    }
    EnableWindow(GetDlgItem(dlg, IDOK), FALSE);
    SetCursor(LoadCursorW(NULL, (LPCWSTR)IDC_WAIT));
    rc = do_install(dir, shortcut);
    if (rc == 0) {
        SetDlgItemTextW(dlg, IDC_STATUS,
                        L"Installed. Start the game with the launcher, from the desktop shortcut or "
                        L"restta-launcher.exe in the game folder.");
        SetDlgItemTextW(dlg, IDOK, L"Start launcher");
        ShowWindow(GetDlgItem(dlg, IDC_UNINSTALL), SW_HIDE);
        EnableWindow(GetDlgItem(dlg, IDC_DIR), FALSE);
        EnableWindow(GetDlgItem(dlg, IDC_BROWSE), FALSE);
        setup_done = 1;
    } else {
        write_log();
        SetDlgItemTextW(
            dlg, IDC_STATUS,
            L"Installation failed, see the details below (also saved as restta-setup.log in your Temp folder).");
    }
    SendDlgItemMessageW(dlg, IDOK, BCM_SETSHIELD, 0, FALSE);
    EnableWindow(GetDlgItem(dlg, IDOK), TRUE);
}

static INT_PTR CALLBACK setup_proc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp) {
    wchar_t dir[MAX_PATH];
    switch (msg) {
        case WM_INITDIALOG: {
            const struct setup_args* a = (const struct setup_args*)lp;
            use_own_icon(dlg);
            log_hwnd = GetDlgItem(dlg, IDC_LOG);
            ShowWindow(log_hwnd, SW_HIDE); /* erscheint mit der ersten Meldung */
            CheckDlgButton(dlg, IDC_SHORTCUT, a->noshortcut ? BST_UNCHECKED : BST_CHECKED);
            if (a->dir[0])
                lstrcpyW(dir, a->dir);
            else if (!find_game(dir))
                dir[0] = 0;
            SetDlgItemTextW(dlg, IDC_DIR, dir); /* löst EN_CHANGE und damit setup_refresh aus */
            setup_refresh(dlg);
            if (a->autostart) PostMessageW(dlg, WM_COMMAND, IDOK, 0);
            return TRUE;
        }
        case WM_PAINT:
            header_paint(dlg, L"Starship Troopers",
                         L"Terran Ascendancy  \x00b7  re-stta " VERSION_W L"  \x00b7  Setup");
            return TRUE;
        case WM_COMMAND:
            switch (LOWORD(wp)) {
                case IDC_DIR:
                    if (HIWORD(wp) == EN_CHANGE) setup_refresh(dlg);
                    return TRUE;
                case IDC_BROWSE:
                    if (browse_for_game(dlg, dir)) SetDlgItemTextW(dlg, IDC_DIR, dir);
                    return TRUE;
                case IDOK:
                    setup_install(dlg);
                    return TRUE;
                case IDC_UNINSTALL:
                    GetDlgItemTextW(dlg, IDC_DIR, game_dir, MAX_PATH);
                    trim_dir(game_dir);
                    EndDialog(dlg, RUN_UNINSTALL); /* run() deinstalliert, wenn das Fenster zu ist */
                    return TRUE;
                case IDCANCEL:
                    EndDialog(dlg, setup_done ? 0 : 1);
                    return TRUE;
                default:
                    break;
            }
            break;
        default:
            break;
    }
    return FALSE;
}

/* ---------- Launcher ---------- */

static DWORD modes[64]; /* Breite << 16 | Höhe, aufsteigend */
static int n_modes;
static const wchar_t* lang_code[] = {L"eng", L"ger", L"fre", L"spa"};
static const wchar_t* lang_name[] = {L"English", L"Deutsch",
                                     L"Fran\x00e7"
                                     L"ais",
                                     L"Espa\x00f1"
                                     L"ol"};

/* i = 0: VirtualStore des Spiels (ab Vista), i = 1: HKLM\SOFTWARE\BTS (unter 64 Bit WOW6432Node) */
static int bts_open(int i, const wchar_t* sub, int write, HKEY* k) {
    wchar_t path[300];
    BOOL wow = FALSE;
    if (i == 0) {
        if (!is_vista()) return 0;
        IsWow64Process(GetCurrentProcess(), &wow);
        wsprintfW(path, L"Software\\Classes\\VirtualStore\\MACHINE\\SOFTWARE\\%sBTS\\%s", wow ? L"WOW6432Node\\" : L"",
                  sub);
    } else {
        wsprintfW(path, L"SOFTWARE\\BTS\\%s", sub);
    }
    if (write)
        return RegCreateKeyExW(i ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER, path, 0, NULL, 0, KEY_WRITE, NULL, k,
                               NULL) == ERROR_SUCCESS;
    return RegOpenKeyExW(i ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER, path, 0, KEY_READ, k) == ERROR_SUCCESS;
}

/* Wert so lesen, wie das Spiel ihn sieht: erst VirtualStore, dann HKLM. 1 = gefunden. */
static int bts_read(const wchar_t* sub, const wchar_t* name, void* out, DWORD size) {
    HKEY k;
    int i, ok = 0;
    for (i = 0; i < 2 && !ok; i++) {
        DWORD s = size;
        if (!bts_open(i, sub, 0, &k)) continue;
        ok = RegQueryValueExW(k, name, NULL, NULL, (BYTE*)out, &s) == ERROR_SUCCESS;
        RegCloseKey(k);
    }
    return ok;
}

static DWORD bts_dword(const wchar_t* sub, const wchar_t* name, DWORD def) {
    DWORD v;
    return bts_read(sub, name, &v, sizeof v) ? v : def;
}

struct bts_value {
    const wchar_t *sub, *name;
    DWORD type, dword;
    const wchar_t* str;
    int fill; /* nur schreiben, wo der Wert in diesem Speicher fehlt (Vorgabe für Werte des Konfigurationsprogramms) */
};

static void bts_add(struct bts_value* v, int* n, const wchar_t* sub, const wchar_t* name, DWORD dword,
                    const wchar_t* str) {
    v[*n].sub = sub;
    v[*n].name = name;
    v[*n].type = str ? REG_SZ : REG_DWORD;
    v[*n].dword = dword;
    v[*n].str = str;
    v[*n].fill = 0;
    (*n)++;
}

/* 1, wenn der Wert in genau diesem Speicher (0 VirtualStore, 1 HKLM) steht */
static int bts_has(int i, const wchar_t* sub, const wchar_t* name) {
    HKEY k = NULL;
    DWORD size = 0;
    if (!bts_open(i, sub, 0, &k)) return 0;
    const int ok = RegQueryValueExW(k, name, NULL, NULL, NULL, &size) == ERROR_SUCCESS;
    RegCloseKey(k);
    return ok;
}

/* an beide Stellen schreiben, 1 wenn mindestens eine ganz geklappt hat. Die Vorgaben (fill) gehen in jeden Speicher,
   dem sie fehlen: Legt das Spiel einen Zweig im VirtualStore an, sieht es dort nur noch dessen Werte und nicht mehr
   die aus HKLM (#4024). */
static int bts_write(const struct bts_value* v, int n) {
    HKEY k;
    int i, j, ok = 0;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < n; j++) {
            if (v[j].fill && bts_has(i, v[j].sub, v[j].name)) continue;
            if (!bts_open(i, v[j].sub, 1, &k)) break;
            if (v[j].type == REG_DWORD)
                reg_set_dword(k, v[j].name, v[j].dword);
            else
                reg_set_str(k, v[j].name, v[j].str);
            RegCloseKey(k);
        }
        if (j == n) ok = 1;
    }
    return ok;
}

/* 1, wenn mindestens eine Zeile "lineN=<text>" nicht leer ist */
static int locale_has_text(const wchar_t* path) {
    DWORD len, i;
    unsigned char* d = read_file(path, &len);
    int found = 0;
    if (!d) return 0;
    for (i = 0; i + 5 < len && !found; i++) {
        if ((i == 0 || d[i - 1] == '\n') && d[i] == 'l' && d[i + 1] == 'i' && d[i + 2] == 'n' && d[i + 3] == 'e') {
            DWORD j = i + 4;
            while (j < len && d[j] >= '0' && d[j] <= '9') j++;
            found = j + 1 < len && d[j] == '=' && d[j + 1] != '\r' && d[j + 1] != '\n';
        }
    }
    HeapFree(GetProcessHeap(), 0, d);
    return found;
}

static void collect_modes(void) {
    DEVMODEW dm;
    DWORD i, m;
    int j, k;
    ZeroMemory(&dm, sizeof dm);
    dm.dmSize = sizeof dm;
    for (i = 0; EnumDisplaySettingsW(NULL, i, &dm) && n_modes < 64; i++) {
        if (dm.dmPelsWidth < 640 || dm.dmPelsHeight < 480 || (dm.dmBitsPerPel != 16 && dm.dmBitsPerPel != 32)) continue;
        m = dm.dmPelsWidth << 16 | dm.dmPelsHeight;
        for (j = 0; j < n_modes && modes[j] != m; j++) {
        }
        if (j < n_modes) continue;
        for (k = n_modes++; k > 0 && modes[k - 1] > m; k--) modes[k] = modes[k - 1]; /* sortiert einfügen */
        modes[k] = m;
    }
}

/* DWORD aus HKCU\Software\re-stta, fallback wenn er fehlt */
static DWORD own_dword(const wchar_t* name, DWORD fallback) {
    DWORD v = fallback, size = sizeof v;
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, OWN_KEY, 0, KEY_READ, &k) == ERROR_SUCCESS) {
        if (RegQueryValueExW(k, name, NULL, NULL, (BYTE*)&v, &size) != ERROR_SUCCESS) v = fallback;
        RegCloseKey(k);
    }
    return v;
}

static void launcher_init(HWND dlg) {
    wchar_t buf[64], path[MAX_PATH], cur[8];
    DWORD w = bts_dword(BTS_PREFS, L"Width", 1024), h = bts_dword(BTS_PREFS, L"Height", 768);
    DWORD bpp = bts_dword(BTS_PREFS, L"BPP", 32), want, nomovies = 0, size = sizeof nomovies;
    HKEY k;
    int i, sel = -1, fallback = 0;

    /* #3313: gewählt ist die Fenstergröße (WindowWidth/WindowHeight), das Spiel rendert in Width/Height = Fenster /
     * UI-Faktor */
    const DWORD prefs_mode = w << 16 | h;
    w = own_dword(L"WindowWidth", w);
    h = own_dword(L"WindowHeight", h);
    want = w << 16 | h;
    collect_modes();
    for (i = 0; i < n_modes; i++) {
        wsprintfW(buf, L"%lu x %lu", modes[i] >> 16, modes[i] & 0xffff);
        SendDlgItemMessageW(dlg, IDC_RES, CB_ADDSTRING, 0, (LPARAM)buf);
        if (modes[i] == want) sel = i;
        if (modes[i] == (1024 << 16 | 768)) fallback = i;
    }
    SendDlgItemMessageW(dlg, IDC_RES, CB_SETCURSEL, sel >= 0 ? sel : fallback, 0);
    SendDlgItemMessageW(dlg, IDC_BPP, CB_ADDSTRING, 0, (LPARAM)L"16-bit");
    SendDlgItemMessageW(dlg, IDC_BPP, CB_ADDSTRING, 0, (LPARAM)L"32-bit");
    SendDlgItemMessageW(dlg, IDC_BPP, CB_SETCURSEL, bpp == 16 ? 0 : 1, 0);
    /* Anzeigemodus (#3314): 0 Fenster, 1 randloses Fenster (unsere D3D.dll im Fenstermodus des Spiels), 2 Vollbild
       ("Full Screen" = 1). Ohne eigenen Wert DisplayMode aus "Full Screen" des Spiels. */
    SendDlgItemMessageW(dlg, IDC_DISPMODE, CB_ADDSTRING, 0, (LPARAM)L"Window");
    SendDlgItemMessageW(dlg, IDC_DISPMODE, CB_ADDSTRING, 0, (LPARAM)L"Borderless window");
    SendDlgItemMessageW(dlg, IDC_DISPMODE, CB_ADDSTRING, 0, (LPARAM)L"Full screen");
    {
        DWORD mode = bts_dword(BTS_PREFS, L"Full Screen", 1) ? 2 : 0;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, OWN_KEY, 0, KEY_READ, &k) == ERROR_SUCCESS) {
            DWORD v = 0;
            size = sizeof v;
            if (RegQueryValueExW(k, L"DisplayMode", NULL, NULL, (BYTE*)&v, &size) == ERROR_SUCCESS && v <= 2 &&
                (v == 2) == (mode == 2))
                mode = v;
            RegCloseKey(k);
        }
        SendDlgItemMessageW(dlg, IDC_DISPMODE, CB_SETCURSEL, mode, 0);
    }
    /* UI-Faktor (#3313): 0 automatisch, sonst 1 bis 3; Ränder (#3321): 0 unscharf (Vorgabe), 1 schwarz */
    SendDlgItemMessageW(dlg, IDC_UISCALE, CB_ADDSTRING, 0, (LPARAM)L"Auto");
    SendDlgItemMessageW(dlg, IDC_UISCALE, CB_ADDSTRING, 0, (LPARAM)L"1x");
    SendDlgItemMessageW(dlg, IDC_UISCALE, CB_ADDSTRING, 0, (LPARAM)L"2x");
    SendDlgItemMessageW(dlg, IDC_UISCALE, CB_ADDSTRING, 0, (LPARAM)L"3x");
    DWORD ui = own_dword(L"UiScale", 0) <= 3 ? own_dword(L"UiScale", 0) : 0;
    /* In den Spieloptionen gewählter Fenster-Modus (#4022) behält seinen Faktor, solange kein Vollbild gilt */
    if (!bts_dword(BTS_PREFS, L"Full Screen", 1)) ui = ui_scale_from_game(w << 16 | h, prefs_mode, ui);
    SendDlgItemMessageW(dlg, IDC_UISCALE, CB_SETCURSEL, ui, 0);
    SendDlgItemMessageW(dlg, IDC_BORDERS, CB_ADDSTRING, 0, (LPARAM)L"Blurred");
    SendDlgItemMessageW(dlg, IDC_BORDERS, CB_ADDSTRING, 0, (LPARAM)L"Black");
    SendDlgItemMessageW(dlg, IDC_BORDERS, CB_SETCURSEL, own_dword(L"Borders", 0) == 1 ? 1 : 0, 0);

    /* nur Sprachen anbieten, deren localedata-Datei Text enthält: Die englische CD bringt ger, fre und spa
       als leere Vorlagen mit (1002 Zeilen "lineN=" ohne Text), damit hätte das Spiel keine Menütexte */
    ZeroMemory(cur, sizeof cur);
    if (!bts_read(L"Locale", L"CurrentLocale", cur, sizeof cur - sizeof(wchar_t))) lstrcpyW(cur, L"eng");
    cur[3] = 0;
    sel = 0;
    for (i = 0; i < 4; i++) {
        LRESULT item;
        wsprintfW(buf, L"locale\\localedata.%s", lang_code[i]);
        if (!join(path, game_dir, buf) || !locale_has_text(path)) continue;
        item = SendDlgItemMessageW(dlg, IDC_LANG, CB_ADDSTRING, 0, (LPARAM)lang_name[i]);
        SendDlgItemMessageW(dlg, IDC_LANG, CB_SETITEMDATA, item, i);
        if (!lstrcmpiW(cur, lang_code[i])) sel = (int)item;
    }
    EnableWindow(GetDlgItem(dlg, IDC_LANG), SendDlgItemMessageW(dlg, IDC_LANG, CB_GETCOUNT, 0, 0) > 1);
    SendDlgItemMessageW(dlg, IDC_LANG, CB_SETCURSEL, sel, 0);

    if (RegOpenKeyExW(HKEY_CURRENT_USER, OWN_KEY, 0, KEY_READ, &k) == ERROR_SUCCESS) {
        RegQueryValueExW(k, L"NoMovies", NULL, NULL, (BYTE*)&nomovies, &size);
        RegCloseKey(k);
    }
    CheckDlgButton(dlg, IDC_NOMOVIES, nomovies ? BST_CHECKED : BST_UNCHECKED);
}

static void launcher_defaults(struct bts_value* v, int* n) {
    /* Werte, die sonst nur das Konfigurationsprogramm des Spiels anlegt (#4024). Fehlen sie, startet das Spiel das
       Original-Setup (Video-Konfigurator, Setup.exe) und danach nicht. Als Vorgabe in jeden Speicher, dem sie fehlen:
       Auch bei vorhandener Original-Installation in HKLM legt das Spiel den Zweig "General" im VirtualStore selbst
       leer an, wenn er dort fehlt. Vorhandene Werte bleiben, wie sie sind. */
    const int first = *n;
    bts_add(v, n, BTS_GENERAL, L"Driver", 0, L"{5D81DC88-A7D2-4BFE-AF63-9CA4C08B4BEE}");
    bts_add(v, n, BTS_PREFS, L"DirectDraw", 0, L"{246C510F-1813-11D3-A1CE-000001219738}");
    bts_add(v, n, BTS_PREFS, L"D3D Driver", 0, L"{84E63DE0-46AA-11CF-816F-0000C020156E}");
    bts_add(v, n, BTS_PREFS, L"Z Depth", 16, NULL);
    bts_add(v, n, BTS_PREFS, L"Palette", 0, NULL);
    bts_add(v, n, BTS_PREFS, L"AutoMipMap", 1, NULL);
    for (int i = first; i < *n; i++) v[i].fill = 1; /* nur Vorgaben: vorhandene Werte bleiben */
}

static int launcher_save(HWND dlg) {
    int r = (int)SendDlgItemMessageW(dlg, IDC_RES, CB_GETCURSEL, 0, 0);
    int l = (int)SendDlgItemMessageW(dlg, IDC_LANG, CB_GETCURSEL, 0, 0);
    DWORD m = r >= 0 && r < n_modes ? modes[r] : (1024 << 16 | 768);
    DWORD bpp = SendDlgItemMessageW(dlg, IDC_BPP, CB_GETCURSEL, 0, 0) == 0 ? 16 : 32;
    DWORD nomovies = IsDlgButtonChecked(dlg, IDC_NOMOVIES) == BST_CHECKED;
    DWORD dispmode = (DWORD)SendDlgItemMessageW(dlg, IDC_DISPMODE, CB_GETCURSEL, 0, 0);
    DWORD uiscale = (DWORD)SendDlgItemMessageW(dlg, IDC_UISCALE, CB_GETCURSEL, 0, 0);
    DWORD borders = SendDlgItemMessageW(dlg, IDC_BORDERS, CB_GETCURSEL, 0, 0) == 1;
    /* im echten Vollbild Faktor 1: sonst schaltete der Monitor auf die kleinere Spielauflösung um */
    DWORD game = dispmode == 2 ? m : ui_game_mode(m >> 16, m & 0xffff, uiscale <= 3 ? uiscale : 0, modes, n_modes);
    struct bts_value v[16];
    HKEY k;
    int n = 0;
    bts_add(v, &n, BTS_PREFS, L"Width", game >> 16, NULL);
    bts_add(v, &n, BTS_PREFS, L"Height", game & 0xffff, NULL);
    bts_add(v, &n, BTS_PREFS, L"BPP", bpp, NULL);
    bts_add(v, &n, BTS_PREFS, L"TBPP", bpp, NULL);
    bts_add(v, &n, BTS_PREFS, L"Full Screen", dispmode == 2, NULL);
    if (l >= 0)
        bts_add(v, &n, L"Locale", L"CurrentLocale", 0,
                lang_code[SendDlgItemMessageW(dlg, IDC_LANG, CB_GETITEMDATA, l, 0)]);
    launcher_defaults(v, &n);
    if (RegCreateKeyExW(HKEY_CURRENT_USER, OWN_KEY, 0, NULL, 0, KEY_WRITE, NULL, &k, NULL) == ERROR_SUCCESS) {
        reg_set_dword(k, L"NoMovies", nomovies);
        reg_set_dword(k, L"DisplayMode", dispmode <= 2 ? dispmode : 0);
        reg_set_dword(k, L"WindowWidth", m >> 16);
        reg_set_dword(k, L"WindowHeight", m & 0xffff);
        reg_set_dword(k, L"UiScale", uiscale <= 3 ? uiscale : 0);
        reg_set_dword(k, L"Borders", borders);
        RegCloseKey(k);
    }
    if (bts_write(v, n)) return 1;
    MessageBoxW(dlg, L"Could not save the settings. On Windows XP this needs an administrator account.", TITLE,
                MB_ICONERROR);
    return 0;
}

static int launcher_play(HWND dlg) {
    wchar_t exe[MAX_PATH], cmd[MAX_PATH + 32];
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    join(exe, game_dir, L"StarshipTroopers.exe");
    wsprintfW(cmd, L"\"%s\"%s", exe, IsDlgButtonChecked(dlg, IDC_NOMOVIES) == BST_CHECKED ? L" nomovies" : L"");
    ZeroMemory(&si, sizeof si);
    si.cb = sizeof si;
    if (!CreateProcessW(exe, cmd, NULL, NULL, FALSE, 0, NULL, game_dir, &si, &pi)) {
        wsprintfW(cmd, L"Could not start the game (error %lu).", GetLastError());
        MessageBoxW(dlg, cmd, TITLE, MB_ICONERROR);
        return 0;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return 1;
}

static INT_PTR CALLBACK launcher_proc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp) {
    (void)lp;
    switch (msg) {
        case WM_INITDIALOG:
            use_own_icon(dlg);
            launcher_init(dlg);
            return TRUE;
        case WM_PAINT:
            header_paint(dlg, L"Starship Troopers", L"Terran Ascendancy  \x00b7  re-stta " VERSION_W);
            return TRUE;
        case WM_COMMAND:
            switch (LOWORD(wp)) {
                case IDOK:
                    if (launcher_save(dlg) && launcher_play(dlg)) EndDialog(dlg, 0);
                    return TRUE;
                case IDC_UNINSTALL:
                    EndDialog(dlg, RUN_UNINSTALL);
                    return TRUE;
                case IDCANCEL:
                    launcher_save(dlg);
                    EndDialog(dlg, 0);
                    return TRUE;
                default:
                    break;
            }
            break;
        default:
            break;
    }
    return FALSE;
}

/* ---------- Start ---------- */

static void write_log(void) {
    static char utf8[3 * sizeof logbuf / sizeof logbuf[0]];
    wchar_t tmp[MAX_PATH], path[MAX_PATH];
    HANDLE f;
    DWORD n;
    GetTempPathW(MAX_PATH, tmp);
    if (!join(path, tmp, L"restta-setup.log")) return;
    f = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return;
    n = (DWORD)WideCharToMultiByte(CP_UTF8, 0, logbuf, loglen, utf8, sizeof utf8, NULL, NULL);
    WriteFile(f, utf8, n, &n, NULL);
    CloseHandle(f);
}

static int run(void) {
    wchar_t **argv, dir[MAX_PATH];
    int argc, i, mode = 0, yes = 0, rc;
    DWORD wait_pid = 0;
    struct setup_args a;

    GetModuleFileNameW(NULL, self_path, MAX_PATH);
    lstrcpyW(self_dir, self_path);
    strip_last(self_dir);
    dir[0] = 0;
    ZeroMemory(&a, sizeof a);
    argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    for (i = 1; argv && i < argc; i++) {
        const wchar_t* s = argv[i];
        if (!lstrcmpiW(s, L"/install"))
            mode = 1;
        else if (!lstrcmpiW(s, L"/uninstall"))
            mode = 2;
        else if (!lstrcmpiW(s, L"/quiet"))
            quiet = 1;
        else if (!lstrcmpiW(s, L"/yes"))
            yes = 1;
        else if (!lstrcmpiW(s, L"/noshortcut"))
            a.noshortcut = 1;
        else if (!lstrcmpiW(s, L"/elevated"))
            elevated_run = 1;
        else if (!lstrcmpiW(s, L"/wait") && i + 1 < argc) {
            const wchar_t* p;
            for (p = argv[++i]; *p >= L'0' && *p <= L'9'; p++) wait_pid = wait_pid * 10 + (DWORD)(*p - L'0');
        } else if (s[0] != L'/' && lstrlenW(s) < MAX_PATH) {
            lstrcpyW(dir, s);
            trim_dir(dir);
        }
    }
    if (mode == 1 && !game_ok(dir)) mode = 0; /* ungültiger Ordner: normales Setup-Fenster */
    if (mode == 1) elevated_run = 1;          /* /install kommt vom Setup selbst, nicht noch einmal runas */
    InitCommonControls();
    CoInitialize(NULL);

    if (mode == 2) {
        if (!dir[0]) lstrcpyW(dir, self_dir);
        rc = run_uninstall(dir, wait_pid, yes);
    } else if (mode == 1 && quiet) {
        rc = do_install(dir, !a.noshortcut);
    } else if (mode == 0 && game_ok(self_dir) && core_is_installed(self_dir)) {
        lstrcpyW(game_dir, self_dir);
        rc = (int)DialogBoxParamW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(IDD_LAUNCHER), NULL, launcher_proc, 0);
    } else {
        a.dir = dir;
        a.autostart = mode == 1;
        rc = (int)DialogBoxParamW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(IDD_SETUP), NULL, setup_proc, (LPARAM)&a);
    }
    if (rc == RUN_UNINSTALL) rc = run_uninstall(game_dir, 0, 0);
    write_log(); /* immer: %TEMP%\restta-setup.log, auch für Meldungen aus dem Fenster */
    return rc;
}

void __cdecl entry(void) {
    ExitProcess((UINT)run());
}
