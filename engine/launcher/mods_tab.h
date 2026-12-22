// Reiter "Mods" des Launchers (docs/modding.md, Handbuch 36): alle Ordner unter mods/ mit Haken, Reihenfolge (oben
// gewinnt), Beschreibung, Konflikten und Hinweisen. Schreibt mods/load_order.txt, nur wenn sich Haken oder Reihenfolge
// geändert haben. Lesen, Konflikte und Schreiben liegen in mods/mod_set.h (dort getestet), hier nur das Fenster.
#pragma once

#include <windows.h>

#include "mods/mod_set.h"

#include <string>
#include <vector>

namespace restta::launcher {

// Kennungen der Elemente des Reiters (neben denen aus launcher_ids.h, nur in C++ gebraucht).
inline constexpr int kModsFolder = 210, kModsList = 211, kModsUp = 212, kModsDown = 213, kModsReload = 214,
                     kModsDetails = 215, kModsConflicts = 216;

class ModsTab {
public:
    // Legt Liste, Knöpfe und Texte auf der Reiterseite an (unter ihnen bleibt Platz für die Startschalter).
    void create(HWND page);
    // Liest dir neu, wenn sich Ordner oder Sprache geändert haben. language_ext für die Konflikte der Texte.
    void load(const std::string& dir, const std::string& language_ext);
    void command(int id);                                       // WM_COMMAND der Knöpfe
    LRESULT notify(NMHDR* header);                              // WM_NOTIFY der Liste
    bool set_enabled(const std::string& folder, bool enabled);  // -set mods/<ordner>=0|1
    bool save();                                                // false: load_order.txt nicht geschrieben

private:
    void scan();
    void populate(int select);
    void show_details();
    void show_conflicts();
    int selected() const;

    HWND page_ = nullptr, list_ = nullptr;
    bool populating_ = false;
    std::string dir_, language_, saved_;  // saved_: load_order-Stand beim Lesen
    std::vector<mods::ModInfo> mods_;
};

}  // namespace restta::launcher
