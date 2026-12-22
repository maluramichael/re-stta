// restta-launcher: Startfenster der Engine (Handbuch 11, Entscheidung 13.47). Reiter Game, Graphics, Controls,
// Developer, Mods (mods_tab.h); Spielordner oben; Save, Play, Exit. Welche Einstellung und welcher Startschalter
// welches Bedienelement hat, steht in app/launcher_model.h; hier ist nur das Fenster.
//
// Eigenes Programm neben der Engine, darum Win32 hier und nicht in engine/platform (architektur.md 2). Durchweg die
// ANSI-Fassungen: Die Engine liest __argv und öffnet Dateien mit denselben Pfaden.
//
// Aufruf: restta-launcher [Startschalter der Engine] [-background] [-select REITER] [-set KENNUNG=WERT] [-shot PNG]
//                         [-save] [-play] [-quit]
// Startschalter der Engine belegen die Bedienelemente vor. -set setzt ein Element ("Display/Width=800", "--seed=3").
// -shot und -quit schalten den Hintergrundmodus ein (Handbuch 18): Fenster außerhalb des Bildschirms ohne Fokus,
// RESTTA_BACKGROUND für die Engine, restta.ini nur mit --settings; -play wartet dann auf die Engine und übernimmt
// ihren Exit-Code. Protokoll: restta-launcher.log neben der Exe.
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0501  // Windows XP: keine neueren Funktionen aus Versehen
#endif

#include <windows.h>

// Nach windows.h (eigener Block, damit die Sortierung sie nicht davor stellt).
#include <commctrl.h>
#include <shlobj.h>

#include "app/background.h"
#include "app/launcher_model.h"
#include "app/screenshot.h"
#include "config/legacy_registry.h"
#include "core/log.h"
#include "game_data/locale.h"
#include "launcher_ids.h"
#include "mods_tab.h"
#include "platform/platform.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// Manifest: Der Linker erzeugt es selbst (asInvoker ist seine Vorgabe), hier kommt nur Common Controls 6 dazu. Ein
// eigenes RT_MANIFEST in launcher.rc stieße mit ihm zusammen (CVT1100); das DPI-Bewusstsein setzt WinMain.
#pragma comment(linker,                                                                        \
                "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' " \
                "version='6.0.0.0' processorArchitecture='x86' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace {

using restta::app::LauncherControl;
using restta::app::LauncherControlKind;
using restta::config::LauncherTab;
namespace app = restta::app;
namespace config = restta::config;
namespace pf = restta::platform;
namespace rlog = restta::log;

constexpr int kTabs = 5;
// Maße in Dialogeinheiten auf einer Reiterseite.
constexpr int kMargin = 6, kGap = 10, kRow = 13, kHeaderRow = 14;
constexpr const char* kEngineExe = "restta.exe";
constexpr const char* kNotSet = "(not set)";
constexpr int kExitFailed = 2;

struct Launcher {
    HINSTANCE instance = nullptr;
    app::LauncherOptions options;
    app::LauncherModel model;
    bool background = false;
    bool ready = false;  // Fenster fertig: Änderungen zählen erst dann
    HWND dialog = nullptr, tooltip = nullptr;
    HWND pages[kTabs] = {};
    std::vector<HWND> widgets;  // je Element des Modells sein Fenster
    restta::launcher::ModsTab mods;
    std::optional<config::SettingsLocation> location;
    app::LauncherSettings loaded;
    int exit_code = 0;
};

Launcher* g_launcher = nullptr;

void set_status(Launcher& l, const std::string& text) {
    SetDlgItemTextA(l.dialog, IDC_STATUS, text.c_str());
    if (!text.empty()) rlog::info("%s", text.c_str());
}

std::string window_text(HWND w) {
    const int n = GetWindowTextLengthA(w);
    std::string s(static_cast<size_t>(n) + 1, '\0');
    const int got = GetWindowTextA(w, s.data(), n + 1);
    s.resize(static_cast<size_t>(got > 0 ? got : 0));
    return s;
}

// Wert des Modells ins Fenster.
void push(Launcher& l, size_t i) {
    const LauncherControl& c = l.model.controls()[i];
    HWND w = l.widgets[i];
    if (!w) return;
    if (c.kind == LauncherControlKind::Check) {
        SendMessageA(w, BM_SETCHECK, c.value == "1" ? BST_CHECKED : BST_UNCHECKED, 0);
    } else if (c.kind == LauncherControlKind::Choice) {
        const LRESULT at = c.value.empty() ? 0
                                           : SendMessageA(w, CB_FINDSTRINGEXACT, static_cast<WPARAM>(-1),
                                                          reinterpret_cast<LPARAM>(c.value.c_str()));
        SendMessageA(w, CB_SETCURSEL, at == CB_ERR ? 0 : static_cast<WPARAM>(at), 0);
    } else {
        SetWindowTextA(w, c.value.c_str());
    }
}

// Alle Fenster ins Modell.
void pull(Launcher& l) {
    for (size_t i = 0; i < l.widgets.size(); ++i) {
        const LauncherControl& c = l.model.controls()[i];
        HWND w = l.widgets[i];
        if (!w || c.read_only) continue;
        std::string value;
        if (c.kind == LauncherControlKind::Check) {
            value = SendMessageA(w, BM_GETCHECK, 0, 0) == BST_CHECKED ? "1" : "0";
        } else if (c.kind == LauncherControlKind::Choice) {
            const LRESULT at = SendMessageA(w, CB_GETCURSEL, 0, 0);
            // Bei Startschaltern ist der erste Eintrag "(not set)".
            if (at != CB_ERR && !(c.option && at == 0)) {
                char text[64] = {};
                if (SendMessageA(w, CB_GETLBTEXTLEN, static_cast<WPARAM>(at), 0) < static_cast<LRESULT>(sizeof text))
                    SendMessageA(w, CB_GETLBTEXT, static_cast<WPARAM>(at), reinterpret_cast<LPARAM>(text));
                value = text;
            }
        } else {
            value = window_text(w);
        }
        l.model.set(c.id(), value);
    }
}

std::string value_of(const Launcher& l, const char* id) {
    const LauncherControl* c = l.model.find(id);
    return c ? c->value : std::string();
}

std::string engine_command(const Launcher& l, std::vector<std::string>* errors) {
    return app::join_windows_command_line(l.model.arguments(errors));
}

void update_preview(Launcher& l) {
    pull(l);
    const std::string args = engine_command(l, nullptr);
    SetDlgItemTextA(l.dialog, IDC_COMMAND, (std::string(kEngineExe) + (args.empty() ? "" : " ") + args).c_str());
}

// Liste des Reiters Mods: --mods bzw. mods/ neben dem Launcher (wie die Engine).
void reload_mods(Launcher& l) {
    std::string dir = value_of(l, "--mods");
    if (dir.empty()) dir = pf::exe_dir() + "mods";
    const auto language =
        restta::game_data::language_from_ext(l.loaded.settings.language).value_or(restta::game_data::Language::English);
    l.mods.load(dir, std::string(restta::game_data::language_ext(language)));
}

void save_mods(Launcher& l) {
    if (!l.mods.save()) set_status(l, "Could not write mods/load_order.txt");
}

// Einstellungsdatei zum Spielordner und zu --settings. force: auch bei gleichem Ort neu lesen und Vorgaben zeigen,
// wenn es keine Datei gibt; sonst bleiben die Elemente stehen, wenn am neuen Ort keine Datei liegt.
void reload(Launcher& l, bool force) {
    pull(l);
    const std::string folder = value_of(l, "--data");
    const std::string settings = value_of(l, "--settings");
    const bool folder_ok = !folder.empty() && pf::path_kind(folder) == pf::PathKind::Dir;
    std::optional<config::SettingsLocation> location;
    if (folder_ok || !settings.empty())
        location = app::launcher_settings_location(folder, pf::user_config_dir(), settings, l.background,
                                                   config::dir_writable);
    const bool same =
        location.has_value() == l.location.has_value() && (!location || location->path() == l.location->path());
    if (force || !same) {
        config::RegistrySource legacy;
        l.location = location;
        l.loaded = app::load_launcher_settings(location, legacy);
        for (const std::string& n : l.loaded.notes) rlog::warn("Einstellungen: %s", n.c_str());
        if (force || l.loaded.from_file) {
            l.model.load(l.loaded.settings);
            for (size_t i = 0; i < l.widgets.size(); ++i)
                if (l.model.controls()[i].setting) push(l, i);
        }
    }

    std::string info;
    if (!folder_ok) info = "Game folder not found. ";
    if (!location)
        info += l.background ? "Background mode without --settings: restta.ini is neither read nor written."
                             : "No settings file.";
    else if (l.loaded.broken)
        info += location->path() + " is not a settings file (only Save overwrites it)";
    else
        info += "Settings: " + location->path() + (l.loaded.from_file ? "" : " (not yet created)");
    SetDlgItemTextA(l.dialog, IDC_LOCATION, info.c_str());
    reload_mods(l);
}

// Knopf Save. false: nicht gespeichert, obwohl es sollte.
bool save(Launcher& l) {
    pull(l);
    std::vector<std::string> errors;
    const config::Settings s = l.model.apply(l.loaded.settings, &errors);
    if (!errors.empty()) {
        set_status(l, errors.front());
        return false;
    }
    save_mods(l);
    if (!l.location) {
        set_status(l, "Nothing written: no settings file for this run.");
        return true;
    }
    if (!app::save_launcher_settings(*l.location, s)) {
        set_status(l, "Could not write " + l.location->path());
        return false;
    }
    l.loaded.settings = s;
    l.loaded.from_file = true;
    l.loaded.broken = false;
    set_status(l, "Saved " + l.location->path());
    return true;
}

// Knopf Play: geänderte Einstellungen speichern, dann die Engine aus dem Ordner des Launchers starten.
bool play(Launcher& l) {
    reload(l, false);
    pull(l);
    std::vector<std::string> errors;
    const config::Settings s = l.model.apply(l.loaded.settings, &errors);
    const std::string args = engine_command(l, &errors);
    if (!errors.empty()) {
        set_status(l, errors.front());
        return false;
    }
    // Eine kaputte Datei überschreibt nur Save.
    if (l.location && !l.loaded.broken && app::settings_differ(s, l.loaded.settings) && !save(l)) return false;

    save_mods(l);
    const std::string exe = pf::exe_dir() + kEngineExe;
    if (pf::path_kind(exe) != pf::PathKind::File) {
        set_status(l, std::string(kEngineExe) + " not found next to the launcher");
        return false;
    }
    std::string command = app::join_windows_command_line(std::vector<std::string>{exe});
    if (!args.empty()) command += " " + args;
    rlog::info("Start: %s", command.c_str());

    STARTUPINFOA si = {};
    si.cb = sizeof si;
    if (l.background) {
        // Ersetzt das erste ShowWindow der Engine: ohne Aktivierung (Handbuch 18).
        si.dwFlags = STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_SHOWNOACTIVATE;
    }
    PROCESS_INFORMATION pi = {};
    std::vector<char> line(command.begin(), command.end());
    line.push_back('\0');
    if (!CreateProcessA(exe.c_str(), line.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
        set_status(l, "Could not start " + exe + " (error " + std::to_string(GetLastError()) + ")");
        return false;
    }
    rlog::info("Engine gestartet, Prozess %lu", pi.dwProcessId);
    if (l.background) {
        // Testlauf: auf die eigene Engine warten und ihren Exit-Code weitergeben.
        WaitForSingleObject(pi.hProcess, INFINITE);
        DWORD code = kExitFailed;
        GetExitCodeProcess(pi.hProcess, &code);
        rlog::info("Engine beendet, Exit-Code %lu", code);
        l.exit_code = static_cast<int>(code);
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
}

// ---------------------------------------------------------------- Aufbau

RECT units(HWND window, int x, int y, int w, int h) {
    RECT r = {x, y, x + w, y + h};
    MapDialogRect(window, &r);
    return r;
}

HWND create(Launcher& l, HWND page, const char* cls, const char* text, DWORD style, DWORD ex, int id, int x, int y,
            int w, int h) {
    const RECT r = units(page, x, y, w, h);
    HWND c =
        CreateWindowExA(ex, cls, text, WS_CHILD | WS_VISIBLE | style, r.left, r.top, r.right - r.left, r.bottom - r.top,
                        page, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), l.instance, nullptr);
    if (c) SendMessageA(c, WM_SETFONT, static_cast<WPARAM>(SendMessageA(page, WM_GETFONT, 0, 0)), FALSE);
    return c;
}

void add_tooltip(Launcher& l, HWND page, HWND control, const std::string& text) {
    if (!l.tooltip || !control) return;
    TOOLINFOA info = {};
    info.cbSize = TTTOOLINFOA_V2_SIZE;  // XP lehnt die längere Fassung ab
    info.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
    info.hwnd = page;
    info.uId = reinterpret_cast<UINT_PTR>(control);
    std::string copy = text;  // das Steuerelement kopiert den Text
    info.lpszText = copy.data();
    SendMessageA(l.tooltip, TTM_ADDTOOLA, 0, reinterpret_cast<LPARAM>(&info));
}

// Ein Bedienelement in eine Zeile der Spalte (x, Breite width).
void add_control(Launcher& l, HWND page, size_t i, int x, int y, int width) {
    const LauncherControl& c = l.model.controls()[i];
    const int id = IDC_FIRST_CONTROL + static_cast<int>(i);
    const std::string label(c.label);
    HWND w = nullptr;
    if (c.kind == LauncherControlKind::Check) {
        w = create(l, page, "BUTTON", label.c_str(), BS_AUTOCHECKBOX | WS_TABSTOP, 0, id, x, y + 1, width, 10);
    } else {
        const bool number =
            c.setting ? c.setting->kind != config::SettingKind::Text : c.option->arg == app::SwitchArg::Int;
        const int field = c.kind == LauncherControlKind::Choice ? 74 : number ? 46 : 116;
        create(l, page, "STATIC", label.c_str(), SS_NOPREFIX | SS_ENDELLIPSIS, 0, -1, x, y + 2, width - field - 3, 9);
        const int at = x + width - field;
        if (c.kind == LauncherControlKind::Choice) {
            w = create(l, page, "COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 0, id, at, y, field, 90);
            std::string items = c.option ? std::string(kNotSet) + "|" : std::string();
            items += c.choices;
            for (size_t from = 0; from <= items.size();) {
                size_t to = items.find('|', from);
                if (to == std::string::npos) to = items.size();
                const std::string item = items.substr(from, to - from);
                SendMessageA(w, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item.c_str()));
                from = to + 1;
            }
        } else {
            w = create(l, page, "EDIT", "", ES_AUTOHSCROLL | WS_TABSTOP, WS_EX_CLIENTEDGE, id, at, y, field, 12);
        }
    }
    if (c.read_only) EnableWindow(w, FALSE);
    add_tooltip(l, page, w, c.hint());
    l.widgets[i] = w;
}

// Seite eines Reiters: links die Einstellungen, rechts die Startschalter; ohne Einstellungen die Schalter in zwei
// Spalten.
void fill_page(Launcher& l, int tab) {
    HWND page = l.pages[tab];
    std::vector<size_t> settings, switches;
    const auto controls = l.model.controls();
    for (size_t i = 0; i < controls.size(); ++i) {
        const LauncherControl& c = controls[i];
        if (static_cast<int>(c.tab) != tab || c.id() == "--data") continue;  // --data ist das Feld oben
        (c.setting ? settings : switches).push_back(i);
    }
    RECT client = {};
    GetClientRect(page, &client);
    const RECT unit = units(page, 0, 0, 100, 100);
    const int width = MulDiv(client.right, 100, unit.right);  // Breite der Seite in Dialogeinheiten
    const int column = (width - 2 * kMargin - kGap) / 2;
    const int right = kMargin + column + kGap;
    const auto header = [&](const char* text, int x) {
        create(l, page, "STATIC", text, SS_NOPREFIX, 0, -1, x, 4, column, 9);
    };
    const auto rows = [&](const std::vector<size_t>& list, size_t from, size_t to, int x) {
        int y = 4 + kHeaderRow;
        for (size_t k = from; k < to; ++k, y += kRow) add_control(l, page, list[k], x, y, column);
    };
    if (!settings.empty()) {
        header("Saved in restta.ini", kMargin);
        header("For this start only", right);
        rows(settings, 0, settings.size(), kMargin);
        rows(switches, 0, switches.size(), right);
    } else if (tab == static_cast<int>(LauncherTab::Mods)) {
        l.mods.create(page);
        for (size_t k = 0; k < switches.size(); ++k)
            add_control(l, page, switches[k], kMargin + static_cast<int>(k) * (column + kGap), 200, column);
    } else {
        header("For this start only (not saved)", kMargin);
        const size_t half = (switches.size() + 1) / 2;
        rows(switches, 0, half, kMargin);
        rows(switches, half, switches.size(), right);
    }
    if (tab == static_cast<int>(LauncherTab::Developer)) {
        const int y = 4 + kHeaderRow + kRow * static_cast<int>((switches.size() + 1) / 2) + 1;
        create(l, page, "STATIC", "Warning: --dev (teleport, god) is never used in acceptance runs.", SS_NOPREFIX, 0,
               -1, right, y, column, 9);
    }
}

void show_tab(Launcher& l, int tab) {
    SendDlgItemMessageA(l.dialog, IDC_TABS, TCM_SETCURSEL, static_cast<WPARAM>(tab), 0);
    for (int i = 0; i < kTabs; ++i) ShowWindow(l.pages[i], i == tab ? SW_SHOWNA : SW_HIDE);
}

INT_PTR CALLBACK page_proc(HWND page, UINT message, WPARAM wp, LPARAM lp) {
    if (message == WM_NOTIFY && g_launcher) {
        SetWindowLongPtrA(page, DWLP_MSGRESULT, g_launcher->mods.notify(reinterpret_cast<NMHDR*>(lp)));
        return TRUE;
    }
    if (message == WM_COMMAND) {
        const int id = LOWORD(wp);
        if (g_launcher && id >= restta::launcher::kModsUp && id <= restta::launcher::kModsReload) {
            if (HIWORD(wp) == BN_CLICKED) g_launcher->mods.command(id);
            return TRUE;
        }
        SendMessageA(GetParent(page), WM_COMMAND, wp, lp);
        return TRUE;
    }
    return FALSE;
}

void init_dialog(Launcher& l, HWND dialog) {
    l.dialog = dialog;
    const auto icon = [&](int size) {
        return reinterpret_cast<LPARAM>(LoadImageA(l.instance, MAKEINTRESOURCEA(IDI_APP), IMAGE_ICON,
                                                   GetSystemMetrics(size), GetSystemMetrics(size), LR_SHARED));
    };
    SendMessageA(dialog, WM_SETICON, ICON_BIG, icon(SM_CXICON));
    SendMessageA(dialog, WM_SETICON, ICON_SMALL, icon(SM_CXSMICON));
    l.tooltip = CreateWindowExA(0, TOOLTIPS_CLASSA, nullptr, WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX, CW_USEDEFAULT,
                                CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, dialog, nullptr, l.instance, nullptr);

    HWND tabs = GetDlgItem(dialog, IDC_TABS);
    for (int i = 0; i < kTabs; ++i) {
        std::string name(app::launcher_tab_name(static_cast<LauncherTab>(i)));
        TCITEMA item = {};
        item.mask = TCIF_TEXT;
        item.pszText = name.data();
        SendMessageA(tabs, TCM_INSERTITEMA, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(&item));
    }
    RECT area = {};
    GetWindowRect(tabs, &area);
    MapWindowPoints(nullptr, dialog, reinterpret_cast<POINT*>(&area), 2);
    SendMessageA(tabs, TCM_ADJUSTRECT, FALSE, reinterpret_cast<LPARAM>(&area));

    // Seiten mit dem Hintergrund der Reiter (uxtheme, ab XP; ohne Themen bleibt das Grau).
    using EnableTexture = HRESULT(WINAPI*)(HWND, DWORD);
    EnableTexture texture = nullptr;
    if (HMODULE theme = LoadLibraryA("uxtheme.dll"))
        texture = reinterpret_cast<EnableTexture>(GetProcAddress(theme, "EnableThemeDialogTexture"));

    l.widgets.assign(l.model.controls().size(), nullptr);
    for (int i = 0; i < kTabs; ++i) {
        l.pages[i] = CreateDialogParamA(l.instance, MAKEINTRESOURCEA(IDD_PAGE), dialog, page_proc, 0);
        if (texture) texture(l.pages[i], 0x00000006);  // ETDT_ENABLETAB
        // Nach "Browse" einordnen: über dem Reiter-Element, und die Tabulatorfolge stimmt.
        SetWindowPos(l.pages[i], GetDlgItem(dialog, IDC_BROWSE), area.left, area.top, area.right - area.left,
                     area.bottom - area.top, SWP_NOACTIVATE);
        fill_page(l, i);
    }
    // Der Spielordner ist das Element des Schalters --data.
    for (size_t i = 0; i < l.model.controls().size(); ++i)
        if (l.model.controls()[i].id() == "--data") {
            l.widgets[i] = GetDlgItem(dialog, IDC_FOLDER);
            add_tooltip(l, dialog, l.widgets[i], l.model.controls()[i].hint());
        }
    for (size_t i = 0; i < l.widgets.size(); ++i) push(l, i);
    reload(l, true);
    show_tab(l, 0);
    l.ready = true;
    update_preview(l);
}

void browse(Launcher& l) {
    BROWSEINFOA info = {};
    info.hwndOwner = l.dialog;
    info.lpszTitle = "Folder of the installed game";
    info.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    PIDLIST_ABSOLUTE list = SHBrowseForFolderA(&info);
    if (!list) return;
    char path[MAX_PATH] = {};
    if (SHGetPathFromIDListA(list, path)) {
        SetDlgItemTextA(l.dialog, IDC_FOLDER, path);
        reload(l, false);
        update_preview(l);
    }
    CoTaskMemFree(list);
}

INT_PTR CALLBACK launcher_proc(HWND dialog, UINT message, WPARAM wp, LPARAM lp) {
    Launcher& l = *g_launcher;
    switch (message) {
        case WM_INITDIALOG:
            init_dialog(l, dialog);
            return FALSE;  // keinen Fokus setzen lassen (Handbuch 18)
        case WM_NOTIFY: {
            const NMHDR* n = reinterpret_cast<const NMHDR*>(lp);
            if (n->idFrom == IDC_TABS && n->code == TCN_SELCHANGE)
                show_tab(l, static_cast<int>(SendMessageA(n->hwndFrom, TCM_GETCURSEL, 0, 0)));
            return FALSE;
        }
        case WM_COMMAND: {
            const int id = LOWORD(wp);
            const int code = HIWORD(wp);
            if (id == IDCANCEL) {
                DestroyWindow(dialog);
            } else if (id == IDOK && code == BN_CLICKED) {
                if (play(l) && !l.background) DestroyWindow(dialog);
            } else if (id == IDC_SAVE) {
                save(l);
            } else if (id == IDC_BROWSE) {
                browse(l);
            } else if (l.ready && (id == IDC_FOLDER || id >= IDC_FIRST_CONTROL)) {
                // Ordner oder Einstellungsdatei verlassen: vielleicht gilt jetzt eine andere restta.ini.
                if (code == EN_KILLFOCUS) reload(l, false);
                if (code == EN_CHANGE || code == BN_CLICKED || code == CBN_SELCHANGE) update_preview(l);
            }
            return TRUE;
        }
        case WM_CLOSE:
            DestroyWindow(dialog);
            return TRUE;
        case WM_DESTROY:
            PostQuitMessage(0);
            return FALSE;
        default:
            return FALSE;
    }
}

// ---------------------------------------------------------------- Bild des Dialogs (-shot)

// Sichtbarer Rahmen ohne die unsichtbaren Ränder ab Windows Vista (dwmapi, dort wo es sie gibt).
RECT visible_frame(HWND window, const RECT& full) {
    using GetAttribute = HRESULT(WINAPI*)(HWND, DWORD, void*, DWORD);
    RECT r = full;
    if (HMODULE dwm = LoadLibraryA("dwmapi.dll")) {
        const auto get = reinterpret_cast<GetAttribute>(GetProcAddress(dwm, "DwmGetWindowAttribute"));
        RECT frame = {};
        constexpr DWORD kExtendedFrameBounds = 9;
        if (get && SUCCEEDED(get(window, kExtendedFrameBounds, &frame, sizeof frame))) IntersectRect(&r, &full, &frame);
        FreeLibrary(dwm);
    }
    return IsRectEmpty(&r) ? full : r;
}

bool shot(HWND window, const std::string& path) {
    char cls[16] = {};
    GetClassNameA(window, cls, sizeof cls);
    RECT full = {};
    GetWindowRect(window, &full);
    const int w = full.right - full.left, h = full.bottom - full.top;
    if (w < 1 || h < 1) return false;
    RedrawWindow(window, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);

    BITMAPINFO info = {};
    info.bmiHeader.biSize = sizeof info.bmiHeader;
    info.bmiHeader.biWidth = w;
    info.bmiHeader.biHeight = -h;  // Zeilen von oben
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HDC screen = GetDC(nullptr);
    HDC dc = CreateCompatibleDC(screen);
    HBITMAP bitmap = CreateDIBSection(screen, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    ReleaseDC(nullptr, screen);
    bool ok = false;
    if (dc && bitmap && bits) {
        HGDIOBJ old = SelectObject(dc, bitmap);
        constexpr UINT kRenderFullContent = 2;  // PW_RENDERFULLCONTENT, ab Windows 8.1
        ok = PrintWindow(window, dc, kRenderFullContent) || PrintWindow(window, dc, 0);
        GdiFlush();
        if (ok) {
            const RECT r = visible_frame(window, full);
            const int x0 = r.left - full.left, y0 = r.top - full.top, cw = r.right - r.left, ch = r.bottom - r.top;
            std::vector<uint8_t> rgb;
            rgb.reserve(static_cast<size_t>(cw) * static_cast<size_t>(ch) * 3);
            const auto* pixels = static_cast<const uint32_t*>(bits);
            for (int y = y0; y < y0 + ch; ++y) {
                for (int x = x0; x < x0 + cw; ++x) {
                    const uint32_t p = pixels[static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)];
                    rgb.push_back(static_cast<uint8_t>(p >> 16));
                    rgb.push_back(static_cast<uint8_t>(p >> 8));
                    rgb.push_back(static_cast<uint8_t>(p));
                }
            }
            ok = app::write_png_file(path, cw, ch, rgb);
            if (ok) rlog::info("Bild %dx%d des Fensters der Klasse %s: %s", cw, ch, cls, path.c_str());
        }
        SelectObject(dc, old);
    }
    if (bitmap) DeleteObject(bitmap);
    if (dc) DeleteDC(dc);
    return ok;
}

// ---------------------------------------------------------------- Ablauf

// Schalter -set, -select, -shot, -save, -play in dieser Reihenfolge.
void run_actions(Launcher& l) {
    const app::LauncherOptions& o = l.options;
    for (const auto& [id, value] : o.set) {
        pull(l);
        if (id.starts_with("mods/")) {  // Haken eines Mods, z.B. -set mods/health-bars=1
            if (!l.mods.set_enabled(id.substr(5), value == "1")) {
                rlog::error("-set: kein Mod-Ordner %s", id.c_str());
                l.exit_code = kExitFailed;
            }
            continue;
        }
        if (!l.model.set(id, value)) {
            rlog::error("-set: kein änderbares Bedienelement %s", id.c_str());
            l.exit_code = kExitFailed;
            continue;
        }
        for (size_t i = 0; i < l.widgets.size(); ++i)
            if (l.model.controls()[i].id() == l.model.find(id)->id()) push(l, i);
    }
    if (!o.set.empty()) {
        reload(l, false);
        update_preview(l);
    }
    if (o.select) show_tab(l, static_cast<int>(*o.select));
    if (!o.shot.empty() && !shot(l.dialog, o.shot)) {
        rlog::error("Bild nicht geschrieben: %s", o.shot.c_str());
        l.exit_code = kExitFailed;
    }
    if (o.save && !save(l)) l.exit_code = kExitFailed;
    if (o.play) {
        if (!play(l))
            l.exit_code = kExitFailed;
        else if (!l.background)
            DestroyWindow(l.dialog);
    }
}

int run(HINSTANCE instance, const std::vector<std::string>& args) {
    Launcher l;
    g_launcher = &l;
    l.instance = instance;
    l.options = app::parse_launcher_arguments(args);
    for (const std::string& e : l.options.errors) rlog::error("%s", e.c_str());
    if (!l.options.errors.empty()) l.exit_code = kExitFailed;
    l.background = l.options.background || app::background_mode();
    if (l.background) pf::set_env(app::kBackgroundEnv, "1");  // die Engine erbt den Hintergrundmodus

    for (const std::string& a : l.model.prefill(l.options.engine_args))
        rlog::warn("Unbekanntes Argument: %s", a.c_str());
    if (const LauncherControl* data = l.model.find("--data"); data && data->value.empty()) {
        std::string dir = pf::exe_dir();
        while (dir.size() > 3 && (dir.back() == '\\' || dir.back() == '/')) dir.pop_back();
        l.model.set("--data", dir);
    }

    INITCOMMONCONTROLSEX controls = {sizeof controls,
                                     ICC_TAB_CLASSES | ICC_LISTVIEW_CLASSES | ICC_WIN95_CLASSES | ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&controls);
    const HRESULT com = CoInitialize(nullptr);  // für den Ordnerdialog

    HWND dialog = CreateDialogParamA(instance, MAKEINTRESOURCEA(IDD_LAUNCHER), nullptr, launcher_proc, 0);
    if (!dialog) {
        rlog::error("Dialog nicht angelegt, Fehler %lu", GetLastError());
        l.exit_code = kExitFailed;
    } else {
        if (l.background) {
            // Außerhalb aller Bildschirme, hinten und ohne Aktivierung; SetWindowPos statt ShowWindow, damit die
            // Startangabe des Aufrufers nicht gilt (Handbuch 18).
            RECT r = {};
            GetWindowRect(dialog, &r);
            const int x = GetSystemMetrics(SM_XVIRTUALSCREEN) - (r.right - r.left) - 100;
            SetWindowPos(dialog, HWND_BOTTOM, x, GetSystemMetrics(SM_YVIRTUALSCREEN), 0, 0,
                         SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
        } else {
            ShowWindow(dialog, SW_SHOWNORMAL);
            SetFocus(GetDlgItem(dialog, IDOK));
        }
        run_actions(l);
        if (l.options.quit && IsWindow(dialog)) DestroyWindow(dialog);
        MSG message = {};
        while (GetMessageA(&message, nullptr, 0, 0) > 0) {
            if (l.dialog && IsWindow(l.dialog) && IsDialogMessageA(l.dialog, &message)) continue;
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }
    }
    if (SUCCEEDED(com)) CoUninitialize();
    g_launcher = nullptr;
    return l.exit_code;
}

}  // namespace

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int) {
    // Vor dem ersten Fenster: sonst skaliert Windows ab Vista das Fensterbild unscharf (XP kennt die Funktion nicht).
    using SetAware = BOOL(WINAPI*)();
    if (const auto aware =
            reinterpret_cast<SetAware>(GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDPIAware")))
        aware();
    rlog::open(pf::exe_dir() + "restta-launcher.log");
    const std::vector<std::string> args(__argv + 1, __argv + __argc);
    const int code = run(instance, args);
    rlog::info("Ende, Exit-Code %d", code);
    rlog::close();
    return code;
}
