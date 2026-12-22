/*
 * re-stta: Setup und Deinstallation in einer Datei (Fenster, ohne C-Laufzeit). Übernommen aus stta-community-patch
 * 0.2.0 (src/patcher/sttasetup.c, MIT, eigenes Repo) und für re-stta angepasst (docs/installer.md).
 *
 *   restta-setup.exe                       Setup: Spielordner suchen, re-stta einspielen
 *   restta-uninstall.exe (im Spielordner)  Kopie des Setups: neu einspielen oder entfernen
 *   ... /install "<ordner>" [/noshortcut] [/quiet]
 *   ... /uninstall "<ordner>" [/yes] [/quiet]
 *
 * Nach der Installation: restta.exe ist die Engine, restta-launcher.exe ihr Launcher (engine/launcher, Ziel der
 * Verknüpfung). StarshipTroopers.exe ist ebenfalls die Engine, damit alte Verknüpfungen der CD-Installation sie
 * starten; das Original liegt in sttafix-backup. Die Spiel-Icons kommen aus dieser Sicherung. Das Setup fasst außer
 * der Exe keine Datei des Spiels an (die Engine liest nur die Daten).
 *
 * Payload: Die re-stta-Dateien stecken als RCDATA in der Exe (payload.h und payload-<config>.rc erzeugt CMake) und
 * landen unter ihrem Namen im Spielordner. Spieldaten enthält das Setup nicht (#4031).
 *
 * Setup, Engine und Launcher laufen ab XP SP3 (tools/xp_check.py). Rechte wie in 0.2.0: asInvoker, bei Bedarf runas.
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
#define UNINSTALL_EXE L"restta-uninstall.exe"
#define ENGINE_EXE L"restta.exe"
#define SHORTCUT_NAME L"Starship Troopers (re-stta).lnk"
#define HELP_URL L"https://github.com/maluramichael/re-stta#troubleshooting"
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
    wsprintfW(buf, L"\"%s\\%s\" /uninstall \"%s\"", dir, UNINSTALL_EXE, dir);
    reg_set_str(k, L"UninstallString", buf);
    join(buf, dir, LAUNCHER_EXE); /* #3310: eigenes Icon des Launchers */
    lstrcatW(buf, L",0");
    reg_set_str(k, L"DisplayIcon", buf);
    if (lnk) reg_set_str(k, L"Shortcut", lnk);
    reg_set_dword(k, L"NoModify", 1);
    reg_set_dword(k, L"NoRepair", 1);
    RegCloseKey(k);
}

/* Spiel-Icon in die Engine übernehmen: RT_ICON und RT_GROUP_ICON aus der gesicherten StarshipTroopers.exe. Die
   Icon-Daten kommen so aus der Installation des Spielers, nicht aus dem Repo. */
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

static void copy_icon(const wchar_t* dir, const wchar_t* name) {
    wchar_t src[MAX_PATH], dst[MAX_PATH];
    struct icon_copy c;
    HMODULE m;
    /* Unter XP nicht: UpdateResourceW von XP SP3 hat einer Exe ohne .rsrc einen leeren Abschnitt angehängt und
       SizeOfImage auf 0 gesetzt, danach startete sie nicht mehr (XP-Testrechner, 30.11.2026, #3248). Mit der Engine
       unter XP nicht nachgestellt. */
    if (!is_vista()) return;
    c.n = 0;
    join(src, dir, BACKUP_DIR L"\\StarshipTroopers.exe");
    join(dst, dir, name);
    m = LoadLibraryExW(src, NULL, LOAD_LIBRARY_AS_DATAFILE);
    if (!m) return;
    c.upd = BeginUpdateResourceW(dst, FALSE);
    if (c.upd) {
        EnumResourceNamesW(m, (LPCWSTR)RT_ICON, icon_name, (LONG_PTR)&c);
        EnumResourceNamesW(m, (LPCWSTR)RT_GROUP_ICON, icon_name, (LONG_PTR)&c);
        if (!EndUpdateResourceW(c.upd, c.n == 0)) c.n = 0;
    }
    FreeLibrary(m);
    if (!c.n) say(L"Could not copy the game icon to %s (the game works anyway).", name);
}

static int do_install(const wchar_t* dir, int shortcut) {
    struct todo extra[MAX_TODO];
    wchar_t lnk[MAX_PATH];
    int rc, i, n = 0;
    /* Payload: alles kommt unter seinem Namen in den Spielordner */
    for (i = 0; i < (int)(sizeof payload / sizeof payload[0]) && n < MAX_TODO - 1; i++) {
        extra[n].rel = payload[i].name;
        extra[n].data = pkg_load(payload[i].name, &extra[n].len);
        if (!extra[n++].data) {
            say(L"%s is missing in the setup. Download it again.", payload[i].name);
            return 2;
        }
    }
    extra[n].rel = UNINSTALL_EXE;
    extra[n].data = read_file(self_path, &extra[n].len);
    if (!extra[n++].data) {
        say(L"Cannot read %s.", self_path);
        return 2;
    }
    rc = core_install(dir, extra, n);
    if (rc) return rc;
    copy_icon(dir, L"StarshipTroopers.exe");
    copy_icon(dir, ENGINE_EXE);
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
        if (!join(exe, tmp, UNINSTALL_EXE) || !CopyFileW(self_path, exe, FALSE)) {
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
    rc = core_undo(dir, UNINSTALL_EXE);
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
static wchar_t game_dir[MAX_PATH]; /* Spielordner der Deinstallation aus dem Fenster */
#define RUN_UNINSTALL 100          /* Rückgabe eines Fensters: danach deinstallieren */

struct setup_args {
    const wchar_t* dir; /* "" = suchen */
    int noshortcut, autostart;
};

static void setup_refresh(HWND dlg) {
    wchar_t dir[MAX_PATH], status[1400];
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
        if (core_detect(dir)) {
            /* Details ins Protokollfeld und nach %TEMP%\restta-setup.log, damit der Spieler sie melden kann */
            mute = 0;
            loglen = 0;
            logbuf[0] = 0;
            core_detect(dir);
            say(L"Help: " HELP_URL);
            write_log();
            lstrcpyW(status, L"Files of the game are missing in this folder. Details below.");
        } else {
            lstrcpyW(status,
                     L"Found Starship Troopers. Setup installs the re-stta engine and keeps a backup of the files it "
                     L"replaces.");
            can = 1;
        }
        mute = 0;
    }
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
        if (elevated_run) {
            /* Über den Explorer, sonst liefe der Launcher samt Spiel erhöht und speicherte unter Program Files in
               den Spielordner, der normale Start aber in den Benutzerordner. */
            wsprintfW(args, L"\"%s\"", exe);
            relaunch(L"explorer.exe", args, 0);
        } else {
            relaunch(exe, NULL, 0);
        }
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
