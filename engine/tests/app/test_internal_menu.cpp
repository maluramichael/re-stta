// Internes Menü (app/internal_menu.h, Handbuch 37): Einträge aus config::setting_keys(), F10, Navigation,
// Änderungen als Einstellungen, Zeichnen über ui::Canvas.
#include "test.h"

#include "app/internal_menu.h"
#include "config/setting_keys.h"

#include <algorithm>
#include <string>

using restta::app::InternalMenu;
using restta::app::MenuMode;
using restta::config::SettingKind;
using restta::config::Settings;
using restta::platform::Key;
namespace menu = re::menu;
namespace ui = restta::ui;

namespace {

constexpr MenuMode kUser{.developer = false, .allowed = true};
constexpr MenuMode kDev{.developer = true, .allowed = true};
constexpr MenuMode kBlocked{.developer = true, .allowed = false};  // Hintergrundmodus, Skript, Aufzeichnung

class StubText final : public ui::TextRenderer {
public:
    mutable std::vector<std::string> drawn;
    int width(ui::FontId, std::string_view text) const override { return static_cast<int>(text.size()) * 6; }
    int line_height(ui::FontId) const override { return 10; }
    std::vector<std::string_view> wrap(ui::FontId, std::string_view text, float) const override { return {text}; }
    // NOLINTNEXTLINE(readability-function-size): Signatur der Schnittstelle ui::TextRenderer
    float draw(ui::Canvas&, std::string_view text, float, float, const ui::TextStyle&) const override {
        drawn.emplace_back(text);
        return 0;
    }
    float draw_block(ui::Canvas&, std::string_view, const ui::RectF&, const ui::TextStyle&) const override { return 0; }
};

// Bis zur ersten Zeile der Art kind im aktuellen Reiter hinunter.
bool go_to_row_here(InternalMenu& m, menu::Kind kind) {
    const std::size_t n = m.menu().rows().size();
    for (std::size_t i = 0; i <= n; ++i) {
        const auto rows = m.menu().rows();
        if (!rows.empty() && rows[static_cast<std::size_t>(m.menu().row())]->kind == kind) return true;
        m.on_key(Key::Down);
    }
    return false;
}

// Dasselbe, nötigenfalls über alle Reiter.
bool go_to_row(InternalMenu& m, menu::Kind kind) {
    for (std::size_t t = 0; t <= m.menu().tabs().size(); ++t) {
        if (go_to_row_here(m, kind)) return true;
        m.on_key(Key::Tab);
    }
    return false;
}

// Zum Reiter name.
bool go_to_tab(InternalMenu& m, std::string_view name) {
    for (std::size_t t = 0; t <= m.menu().tabs().size(); ++t) {
        if (m.menu().tabs()[static_cast<std::size_t>(m.menu().tab())] == name) return true;
        m.on_key(Key::Tab);
    }
    return false;
}

}  // namespace

TEST("app: internes Menü hat nur bedienbare Einstellungen, Developer nur mit --dev") {
    const Settings s;
    InternalMenu plain(s, kUser);
    InternalMenu dev(s, kDev);
    std::size_t operable = 0;
    for (const auto& k : restta::config::setting_keys())
        if (k.kind != SettingKind::Float && k.kind != SettingKind::Text) ++operable;
    CHECK(plain.entry_count() > 0);
    CHECK(plain.entry_count() <= operable);  // Fullscreen (nur Anzeige) fehlt
    CHECK_EQ(plain.entry_count(), dev.entry_count());
    plain.on_key(Key::F10);
    dev.on_key(Key::F10);
    for (std::size_t t = 0; t < dev.menu().tabs().size(); ++t, dev.on_key(Key::Tab))
        for (const menu::Entry* e : dev.menu().rows()) CHECK(e->min <= e->max);
    const auto plain_tabs = plain.menu().tabs();
    const auto dev_tabs = dev.menu().tabs();
    CHECK(std::find(plain_tabs.begin(), plain_tabs.end(), "Developer") == plain_tabs.end());
    // Keine Einstellung gehört heute in den Reiter Developer: auch mit --dev kein Reiter.
    const bool has_dev_keys =
        std::any_of(restta::config::setting_keys().begin(), restta::config::setting_keys().end(),
                    [](const auto& k) { return k.tab == restta::config::LauncherTab::Developer; });
    CHECK_EQ(std::find(dev_tabs.begin(), dev_tabs.end(), "Developer") != dev_tabs.end(), has_dev_keys);
}

TEST("app: internes Menü F10 öffnet, verbraucht Tasten und schließt mit Esc") {
    InternalMenu m(Settings{}, kUser);
    CHECK(!m.on_key(Key::Down));  // zu: Tasten gehören dem Spiel
    CHECK(!m.is_open());
    CHECK(m.on_key(Key::F10));
    CHECK(m.is_open());
    CHECK(m.on_key(Key::A));  // offen: auch unbekannte Tasten verbraucht
    CHECK(m.on_key(Key::Escape));
    CHECK(!m.is_open());
    CHECK(m.on_key(Key::F10));
    CHECK(m.on_key(Key::F10));
    CHECK(!m.is_open());
}

TEST("app: internes Menü öffnet nie, wenn es nicht erlaubt ist") {
    InternalMenu m(Settings{}, kBlocked);  // Hintergrundmodus, Skript, Aufzeichnung
    m.on_key(Key::F10);
    CHECK(!m.is_open());
    ui::RecordingCanvas canvas;
    const StubText text;
    m.draw(canvas, text, 640, 480);
    CHECK(canvas.calls().empty());
}

TEST("app: internes Menü Änderung wird zu Einstellungen, ohne Änderung nichts") {
    const Settings base;
    InternalMenu m(base, kUser);
    m.on_key(Key::F10);
    CHECK(!m.take_changes(base).has_value());
    REQUIRE(go_to_row(m, menu::Kind::Toggle));
    const auto rows = m.menu().rows();
    const std::string id = rows[static_cast<std::size_t>(m.menu().row())]->id;
    const int before = m.menu().value(id.c_str());
    m.on_key(Key::Right);
    CHECK_EQ(m.menu().value(id.c_str()), before ? 0 : 1);
    const auto next = m.take_changes(base);
    REQUIRE(next.has_value());
    CHECK(!m.take_changes(*next).has_value());  // nur einmal gemeldet
    m.on_key(Key::Right);                       // zurück
    const auto back = m.take_changes(*next);
    REQUIRE(back.has_value());
    CHECK_EQ(restta::app::settings_differ(*back, base), false);
}

TEST("app: internes Menü zeichnet Fenster und Zeilen mit den Beschriftungen des Launchers") {
    InternalMenu m(Settings{}, kUser);
    ui::RecordingCanvas canvas;
    StubText text;
    m.draw(canvas, text, 640, 480);
    CHECK(canvas.calls().empty() && text.drawn.empty());  // zu: nichts
    m.on_key(Key::F10);
    m.draw(canvas, text, 640, 480);
    CHECK(!canvas.calls().empty());
    CHECK(std::find(text.drawn.begin(), text.drawn.end(), "Game") != text.drawn.end());  // Reiter
    const auto key = restta::config::setting_keys().front();
    CHECK(std::any_of(text.drawn.begin(), text.drawn.end(),
                      [&](const std::string& t) { return t == std::string(key.label); }));
}

TEST("app: internes Menü öffnet mit der eingestellten Taste, nicht mehr mit F10") {
    Settings s;
    s.menu_key = "F9";
    InternalMenu m(s, kUser);
    CHECK(m.key() == Key::F9);
    CHECK(!m.on_key(Key::F10));  // frei für das Spiel
    CHECK(!m.is_open());
    CHECK(m.on_key(Key::F9));
    CHECK(m.is_open());
    CHECK(m.on_key(Key::F9));
    CHECK(!m.is_open());
    // Unbekannter Name in der Datei fällt schon beim Lesen auf die Vorgabe zurück; hier gilt dann F10.
    CHECK(!restta::config::normalize_menu_key("F13").has_value());
    CHECK_EQ(*restta::config::normalize_menu_key("insert"), "Insert");
    CHECK(restta::config::menu_key_from_name("Pause") == Key::Pause);
}

TEST("app: the menu keeps and shows a menu key outside its own choices") {
    Settings s;
    s.menu_key = "K";
    InternalMenu m(s, kUser);
    CHECK(m.key() == Key::K);
    m.on_key(Key::K);
    REQUIRE(go_to_tab(m, "Controls"));
    REQUIRE(go_to_row_here(m, menu::Kind::Choice));
    CHECK_EQ(m.menu().shown(*m.menu().rows()[static_cast<size_t>(m.menu().row())]), std::string("K"));
    // Changing another row leaves the key as it is.
    REQUIRE(go_to_tab(m, "Language"));
    m.on_key(Key::Right);
    const auto next = m.take_changes(s);
    REQUIRE(next.has_value());
    CHECK_EQ(next->menu_key, "K");
}

TEST("app: internes Menü ändert die Taste im Reiter Controls, sofort und als Einstellung") {
    const Settings base;
    InternalMenu m(base, kUser);
    m.on_key(Key::F10);
    // Reiter Controls: dort steht die Auswahl der Taste (die erste Auswahl dort).
    REQUIRE(go_to_tab(m, "Controls"));
    REQUIRE(go_to_row_here(m, menu::Kind::Choice));
    m.on_key(Key::Right);  // F10 -> F9
    const auto next = m.take_changes(base);
    REQUIRE(next.has_value());
    CHECK_EQ(next->menu_key, "F9");
    CHECK(m.key() == Key::F9);
}

TEST("app: internes Menü hat einen Reiter Language und löscht Stände erst nach dem zweiten Enter") {
    std::vector<std::string> removed;
    restta::app::SaveList saves;
    saves.names = {"sg1.plt", "sg2.plt"};
    saves.remove = [&](const std::string& n) {
        removed.push_back(n);
        return true;
    };
    InternalMenu m(Settings{}, kUser, saves);
    m.on_key(Key::F10);
    const auto tabs = m.menu().tabs();
    CHECK(std::find(tabs.begin(), tabs.end(), "Language") != tabs.end());
    REQUIRE(std::find(tabs.begin(), tabs.end(), "Saves") != tabs.end());
    REQUIRE(go_to_tab(m, "Saves"));
    REQUIRE(m.menu().rows().size() == 2);
    m.on_key(Key::Enter);  // erster Enter: nur nachfragen
    CHECK(removed.empty());
    m.on_key(Key::Enter);  // zweiter: löschen
    REQUIRE(removed.size() == 1);
    CHECK_EQ(removed[0], "sg1.plt");
    m.on_key(Key::Enter);  // schon gelöscht: nichts mehr
    m.on_key(Key::Enter);
    CHECK_EQ(removed.size(), 1u);
}

TEST("app: internes Menü lässt Werte stehen, die es nicht darstellen kann") {
    Settings base;
    base.options.unknown_38 = 4000000000U;  // über der Zahlenzeile (int), die Datei kann es tragen
    InternalMenu m(base, kUser);
    m.on_key(Key::F10);
    REQUIRE(go_to_row(m, menu::Kind::Toggle));
    m.on_key(Key::Right);
    const auto next = m.take_changes(base);
    REQUIRE(next.has_value());
    CHECK_EQ(next->options.unknown_38, 4000000000U);
}

TEST("app: the tab Teleporter only with levels, Jump reports level and equipment and closes the menu") {
    const Settings s;
    InternalMenu without(s, kUser);
    without.on_key(Key::F10);
    const auto plain = without.menu().tabs();
    CHECK(std::find(plain.begin(), plain.end(), "Teleporter") == plain.end());

    int level = -1;
    auto kit = restta::app::TeleportKit::Carried;
    InternalMenu m(s, kUser, {}, {{"C1M2", "C1M3"}, [&](int l, restta::app::TeleportKit k) { level = l, kit = k; }});
    m.on_key(Key::F10);
    REQUIRE(go_to_tab(m, "Teleporter"));
    REQUIRE(m.menu().rows().size() == 3);
    m.on_key(Key::Right);  // second level
    m.on_key(Key::Down);
    m.on_key(Key::Right);  // second equipment
    m.on_key(Key::Down);
    m.on_key(Key::Enter);
    CHECK_EQ(level, 1);
    CHECK(kit == restta::app::TeleportKit::NewGame);
    CHECK(!m.is_open());
    // The rows of the teleporter are no settings, and cheats are switched on in the launcher only.
    CHECK(!m.take_changes(s).has_value());
    for (std::size_t t = 0; t < without.menu().tabs().size(); ++t, without.on_key(Key::Tab))
        for (const menu::Entry* e : without.menu().rows()) CHECK(std::string_view(e->id) != "Game/cheats");
}
