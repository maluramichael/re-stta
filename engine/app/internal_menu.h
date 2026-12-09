// Internes Menü der Engine (Handbuch 37): die Einstellungen aus config::setting_keys() im laufenden Spiel bearbeiten.
//
// Das Gerüst (Reiter, Navigation, Werte, Zeichnen über Rückrufe) ist re/menu.h aus common/. Hier entstehen nur die
// Einträge (eine Zeile je bedienbarer Einstellung, dieselbe Tabelle wie im Launcher, Reiter wie dort), der Speicher
// (ein LauncherModel, also dieselben Werte und Prüfungen wie der Launcher) und der Zeichner auf ui::Canvas. Kommazahlen
// und Text haben keine Zeile im Menü, sie bleiben im Launcher. Der Reiter Developer erscheint nur mit --dev.
//
// Taste F10. Im Hintergrundmodus und bei Skript, Aufzeichnung und Wiederholung öffnet das Menü nie (Handbuch 18, 30).
// Änderungen gelten ab dem nächsten Start (wie die Bedienelemente des Launchers); take_changes liefert sie.
// ponytail: Taste nicht einstellbar (Handbuch 37 verlangt es), dazu fehlt der Schlüssel in config::setting_keys().
#pragma once

#include "app/launcher_model.h"
#include "config/settings.h"
#include "platform/platform.h"
#include "ui/canvas.h"
#include "ui/text.h"

#include <re/menu.h>

#include <deque>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace restta::app {

class InternalMenu {
public:
    // developer: Reiter Developer sichtbar. allowed false: öffnet nie.
    InternalMenu(const config::Settings& current, bool developer, bool allowed);
    InternalMenu(const InternalMenu&) = delete;  // die Rückrufe des Menüs zeigen auf dieses Objekt
    InternalMenu& operator=(const InternalMenu&) = delete;

    bool is_open() const { return menu_->is_open(); }
    // Taste an das Menü. F10 öffnet und schließt; solange es offen ist, verbraucht es Pfeile, Enter, Tab, Esc (true).
    bool on_key(platform::Key key);
    // Zeichnet auf der w x h großen Fläche; nichts, solange es zu ist.
    void draw(ui::Canvas& canvas, const ui::TextRenderer& text, int width, int height) const;

    // Neue Einstellungen, wenn das Menü seit dem letzten Aufruf etwas geändert hat (sonst nullopt).
    std::optional<config::Settings> take_changes(const config::Settings& base);

    // Für Tests.
    const re::menu::Menu& menu() const { return *menu_; }
    std::size_t entry_count() const { return entries_.size(); }

private:
    void build_entries();
    std::string label(std::string_view id) const;
    void write_back();

    LauncherModel model_;
    std::deque<std::string> text_;                     // Besitz der Zeichenketten, auf die Einträge zeigen
    std::deque<std::vector<const char*>> name_lists_;  // Besitz der Namenslisten der Auswahlzeilen
    std::vector<re::menu::Entry> entries_;
    std::unordered_map<std::string, std::string> labels_;
    std::optional<re::menu::Menu> menu_;  // erst nach den Einträgen gebaut
    bool changed_ = false;
};

}  // namespace restta::app
