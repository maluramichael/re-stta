#include "mods_tab.h"

// Nach windows.h (eigener Block, damit die Sortierung sie nicht davor stellt).
#include <commctrl.h>

#include "core/log.h"

#include <algorithm>

namespace restta::launcher {
namespace {

constexpr size_t kMaxConflictLines = 2;
constexpr const char* kColumns[] = {"Mod", "Version", "Author", "Type"};
constexpr int kColumnWidths[] = {190, 44, 90, 58};  // Dialogeinheiten

// mod.ini ist ASCII oder UTF-8, die Fenster sind ANSI. Was kein UTF-8 ist (Ordnernamen), bleibt wie es ist.
std::string ansi(const std::string& s) {
    if (s.empty()) return s;
    const int n = static_cast<int>(s.size());
    const int wide_size = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), n, nullptr, 0);
    if (wide_size <= 0) return s;
    std::wstring wide(static_cast<size_t>(wide_size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), n, wide.data(), wide_size);
    const int size = WideCharToMultiByte(CP_ACP, 0, wide.data(), wide_size, nullptr, 0, nullptr, nullptr);
    std::string out(static_cast<size_t>(std::max(size, 0)), '\0');
    WideCharToMultiByte(CP_ACP, 0, wide.data(), wide_size, out.data(), size, nullptr, nullptr);
    return out;
}

const char* type_text(const mods::ModInfo& m) {
    if (!m.participates) return "Not loadable";
    if (m.script.empty()) return "Data";
    return m.script_ok ? "Lua" : "Script problem";
}

// Lage in Dialogeinheiten in Pixel.
RECT pixels(HWND page, RECT units) {
    MapDialogRect(page, &units);
    return units;
}

// Ein Element der Seite; at in Dialogeinheiten als x, y, Breite, Höhe.
struct Element {
    const char* cls;
    const char* text;
    DWORD style;
    int id;
    RECT at;
};

HWND add(HWND page, const Element& e) {
    const RECT r = pixels(page, {e.at.left, e.at.top, e.at.left + e.at.right, e.at.top + e.at.bottom});
    const bool list = e.id == kModsList;
    auto* instance = reinterpret_cast<HINSTANCE>(GetWindowLongPtrA(page, GWLP_HINSTANCE));
    HWND c = CreateWindowExA(list ? WS_EX_CLIENTEDGE : 0, e.cls, e.text, WS_CHILD | WS_VISIBLE | e.style, r.left, r.top,
                             r.right - r.left, r.bottom - r.top, page,
                             reinterpret_cast<HMENU>(static_cast<INT_PTR>(e.id)), instance, nullptr);
    if (c) SendMessageA(c, WM_SETFONT, static_cast<WPARAM>(SendMessageA(page, WM_GETFONT, 0, 0)), FALSE);
    return c;
}

void set_cell(HWND list, int row, int column, std::string text) {
    LVITEMA item = {};
    item.iSubItem = column;
    item.pszText = text.data();
    SendMessageA(list, LVM_SETITEMTEXTA, static_cast<WPARAM>(row), reinterpret_cast<LPARAM>(&item));
}

}  // namespace

void ModsTab::create(HWND page) {
    page_ = page;
    add(page, {"STATIC", "", SS_NOPREFIX | SS_PATHELLIPSIS, kModsFolder, {6, 4, 468, 9}});
    list_ = add(
        page,
        {WC_LISTVIEWA, "", LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_TABSTOP, kModsList, {6, 16, 402, 108}});
    SendMessageA(list_, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT);
    for (int i = 0; i < 4; ++i) {
        std::string title = kColumns[i];
        LVCOLUMNA column = {};
        column.mask = LVCF_TEXT | LVCF_WIDTH;
        column.pszText = title.data();
        column.cx = pixels(page, {0, 0, kColumnWidths[i], 0}).right;
        SendMessageA(list_, LVM_INSERTCOLUMNA, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(&column));
    }
    add(page, {"BUTTON", "Move up", WS_TABSTOP, kModsUp, {414, 16, 60, 15}});
    add(page, {"BUTTON", "Move down", WS_TABSTOP, kModsDown, {414, 34, 60, 15}});
    add(page, {"BUTTON", "Reload", WS_TABSTOP, kModsReload, {414, 52, 60, 15}});
    add(page, {"STATIC", "", SS_NOPREFIX, kModsDetails, {6, 129, 468, 36}});
    add(page, {"STATIC",
               "Conflicts (same file, text line or table cell, the upper mod wins):",
               SS_NOPREFIX,
               -1,
               {6, 169, 468, 9}});
    add(page, {"STATIC", "", SS_NOPREFIX, kModsConflicts, {6, 179, 468, 18}});
}

void ModsTab::load(const std::string& dir, const std::string& language_ext) {
    if (dir == dir_ && language_ext == language_) return;
    dir_ = dir;
    language_ = language_ext;
    scan();
}

void ModsTab::scan() {
    mods_ = mods::scan_mods(dir_);
    saved_ = mods::format_load_order(mods::to_lines(mods_));
    SetDlgItemTextA(page_, kModsFolder, ("Mods folder: " + dir_).c_str());
    populate(mods_.empty() ? -1 : 0);
}

void ModsTab::populate(int select) {
    populating_ = true;
    SendMessageA(list_, LVM_DELETEALLITEMS, 0, 0);
    for (size_t i = 0; i < mods_.size(); ++i) {
        const mods::ModInfo& m = mods_[i];
        const int row = static_cast<int>(i);
        std::string name = ansi(m.name);
        LVITEMA item = {};
        item.mask = LVIF_TEXT;
        item.iItem = row;
        item.pszText = name.data();
        SendMessageA(list_, LVM_INSERTITEMA, 0, reinterpret_cast<LPARAM>(&item));
        set_cell(list_, row, 1, ansi(m.version));
        set_cell(list_, row, 2, ansi(m.author));
        set_cell(list_, row, 3, type_text(m));
        ListView_SetCheckState(list_, row, m.enabled ? TRUE : FALSE);
    }
    populating_ = false;
    if (select >= 0 && static_cast<size_t>(select) < mods_.size())
        ListView_SetItemState(list_, select, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    show_details();
    show_conflicts();
}

int ModsTab::selected() const {
    return static_cast<int>(SendMessageA(list_, LVM_GETNEXTITEM, static_cast<WPARAM>(-1), LVNI_SELECTED));
}

void ModsTab::show_details() {
    const int index = selected();
    std::string text;
    if (index >= 0 && static_cast<size_t>(index) < mods_.size()) {
        const mods::ModInfo& m = mods_[static_cast<size_t>(index)];
        text = m.name;
        if (!m.version.empty()) text += " " + m.version;
        if (!m.author.empty()) text += ", by " + m.author;
        if (!m.description.empty()) text += "\r\n" + m.description;
        if (!m.note.empty()) text += "\r\nNote: " + m.note;
        if (!m.has_ini) text += "\r\n(no mod.ini in this folder)";
    } else if (mods_.empty()) {
        text = "No mods found. Put mod folders (see docs/modding.md) into the folder above and press Reload.";
    }
    SetDlgItemTextA(page_, kModsDetails, ansi(text).c_str());
}

void ModsTab::show_conflicts() {
    const mods::ModSet set = mods::build_mods(dir_, mods::to_lines(mods_), language_);
    std::string text;
    for (size_t i = 0; i < set.conflicts.size() && i < kMaxConflictLines; ++i) {
        const mods::ModConflict& c = set.conflicts[i];
        text += c.what + ": " + c.winner + " wins over " + c.loser;
        if (i + 1 == kMaxConflictLines && set.conflicts.size() > kMaxConflictLines)
            text += " (and " + std::to_string(set.conflicts.size() - kMaxConflictLines) + " more, see restta.log)";
        text += "\r\n";
    }
    if (text.empty()) text = "None.";
    SetDlgItemTextA(page_, kModsConflicts, ansi(text).c_str());
}

void ModsTab::command(int id) {
    if (id == kModsReload) return scan();
    if (id != kModsUp && id != kModsDown) return;
    const int index = selected();
    if (index < 0) return;
    populate(static_cast<int>(mods::move_mod(mods_, static_cast<size_t>(index), id == kModsUp ? -1 : 1)));
}

LRESULT ModsTab::notify(NMHDR* header) {
    if (header->idFrom != kModsList) return 0;
    if (header->code == LVN_ITEMCHANGED) {
        const auto* change = reinterpret_cast<const NMLISTVIEW*>(header);
        const auto row = static_cast<size_t>(change->iItem);
        if (populating_ || !(change->uChanged & LVIF_STATE) || row >= mods_.size()) return 0;
        if ((change->uOldState ^ change->uNewState) & LVIS_STATEIMAGEMASK) {
            mods_[row].enabled = ListView_GetCheckState(list_, change->iItem) != 0;
            show_conflicts();
        }
        if ((change->uNewState & LVIS_SELECTED) && !(change->uOldState & LVIS_SELECTED)) show_details();
        return 0;
    }
    if (header->code == NM_CUSTOMDRAW) {  // Mods mit Problem in Rot
        auto* draw = reinterpret_cast<NMLVCUSTOMDRAW*>(header);
        if (draw->nmcd.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
        const auto row = static_cast<size_t>(draw->nmcd.dwItemSpec);
        if (draw->nmcd.dwDrawStage == CDDS_ITEMPREPAINT && row < mods_.size() && !mods_[row].note.empty()) {
            draw->clrText = RGB(190, 0, 0);
            return CDRF_NEWFONT;
        }
    }
    return CDRF_DODEFAULT;
}

bool ModsTab::set_enabled(const std::string& folder, bool enabled) {
    for (size_t i = 0; i < mods_.size(); ++i)
        if (files::iequals(mods_[i].folder, folder)) {
            mods_[i].enabled = enabled;
            populate(static_cast<int>(i));
            return true;
        }
    return false;
}

bool ModsTab::save() {
    const std::string order = mods::format_load_order(mods::to_lines(mods_));
    if (order == saved_) return true;
    if (!mods::save_load_order(dir_, mods_)) return false;
    saved_ = order;
    log::info("Ladereihenfolge gespeichert: %s/%s", dir_.c_str(), mods::kLoadOrderFile);
    return true;
}

}  // namespace restta::launcher
