// Internes Menü der Engine (Handbuch 37): die Einstellungen aus config::setting_keys() im laufenden Spiel bearbeiten.
//
// Das Gerüst (Reiter, Navigation, Werte, Zeichnen über Rückrufe) ist re/menu.h aus anvil. Hier entstehen nur die
// Einträge (eine Zeile je bedienbarer Einstellung, dieselbe Tabelle wie im Launcher, Reiter aus der Tabelle), der
// Speicher (ein SettingsModel, app/settings_model.h) und der Zeichner auf ui::Canvas. Kommazahlen und Text haben keine
// Zeile im Menü, sie bleiben im Launcher. Der Reiter Developer erscheint nur mit --dev.
//
// Taste: MenuKey aus restta.ini (Vorgabe F10), im Launcher und im Reiter Controls einstellbar; die neue Taste gilt
// sofort. Im Hintergrundmodus und bei Skript, Aufzeichnung und Wiederholung öffnet das Menü nie (Handbuch 18, 30).
// Änderungen gelten ab dem nächsten Start (wie die Bedienelemente des Launchers); take_changes liefert sie.
//
// Tab Teleporter (only with cheats, app/teleport.h): level, equipment and a row that jumps there.
//
// Reiter Language (die Auswahl Language) und Saves: eine Zeile je Stand (platoons/*.plt außer inplay.plt und
// training.plt) mit Löschen nach zweimaligem Enter. Einen Stand laden oder speichern gibt es hier nicht: die Engine
// hat keine Zwischenstände, Stände entstehen und gelten nur über die Spielmenüs des Front Ends.
#pragma once

#include "app/settings_model.h"
#include "app/teleport.h"
#include "config/settings.h"
#include "platform/platform.h"
#include "ui/canvas.h"
#include "ui/text.h"

#include <re/menu.h>

#include <deque>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace restta::app {

// Taste zum Namen aus der Auswahl von MenuKey (config::normalize_menu_key), nullopt bei Unbekanntem.
std::optional<platform::Key> menu_key_from_name(std::string_view name);

// Spielstände für den Reiter Saves: ihre Dateinamen (ohne Ordner) und das Löschen einer Datei (false: nicht gelöscht).
struct SaveList {
    std::vector<std::string> names;
    std::function<bool(const std::string&)> remove;
};

// Levels of the tab Teleporter (menu labels; empty: no tab) and what a jump does with the chosen row.
struct TeleportMenu {
    std::vector<std::string> levels;
    std::function<void(int level, TeleportKit kit)> jump;
};

// Wie das Menü im Lauf steht: developer = Reiter Developer sichtbar, allowed = false: öffnet nie.
struct MenuMode {
    bool developer = false;
    bool allowed = true;
};

class InternalMenu {
public:
    InternalMenu(const config::Settings& current, MenuMode mode, SaveList saves = {}, TeleportMenu teleport = {});
    // Die Rückrufe des Menüs zeigen auf dieses Objekt: nicht kopier- und nicht verschiebbar.
    InternalMenu(const InternalMenu&) = delete;
    InternalMenu& operator=(const InternalMenu&) = delete;
    InternalMenu(InternalMenu&&) = delete;
    InternalMenu& operator=(InternalMenu&&) = delete;
    ~InternalMenu() = default;

    bool is_open() const { return menu_->is_open(); }
    platform::Key key() const { return key_; }
    // Taste an das Menü. Die Menütaste öffnet und schließt; solange es offen ist, verbraucht es Pfeile, Enter, Tab, Esc
    // (true).
    bool on_key(platform::Key key);
    // Zeichnet auf der w x h großen Fläche; nichts, solange es zu ist.
    void draw(ui::Canvas& canvas, const ui::TextRenderer& text, int width, int height) const;

    // The settings changed outside the menu (Alt+Enter, Ctrl+F11): show them, do not write old values back.
    void reload(const config::Settings& current);

    // Neue Einstellungen, wenn das Menü seit dem letzten Aufruf etwas geändert hat (sonst nullopt).
    std::optional<config::Settings> take_changes(const config::Settings& base);

    // Für Tests.
    const re::menu::Menu& menu() const { return *menu_; }
    std::size_t entry_count() const { return entries_.size(); }

private:
    void build_entries();
    std::string label(std::string_view id) const;
    void write_back();
    void build_saves();
    void build_teleporter();
    void on_action(std::string_view id);

    SettingsModel model_;
    platform::Key key_ = platform::Key::F10;
    SaveList saves_;
    TeleportMenu teleport_;
    std::string armed_;  // Stand, dessen Löschen schon einmal bestätigt wurde (zweiter Enter löscht)
    std::unordered_map<std::string, std::string> save_names_;  // Zeilen-Id zu Dateiname
    std::unordered_map<std::string, bool> removed_;            // Zeilen-Id zu "gelöscht"
    std::deque<std::string> text_;                             // Besitz der Zeichenketten, auf die Einträge zeigen
    std::deque<std::vector<const char*>> name_lists_;          // Besitz der Namenslisten der Auswahlzeilen
    std::vector<re::menu::Entry> entries_;
    std::unordered_map<std::string, std::string> labels_;
    std::unique_ptr<re::menu::Menu> menu_;  // erst nach den Einträgen gebaut
    bool changed_ = false;
};

}  // namespace restta::app
