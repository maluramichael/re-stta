// Internes Menü (app/internal_menu.h, Handbuch 37): Einträge aus config::setting_keys(), F10, Navigation,
// Änderungen als Einstellungen, Zeichnen über ui::Canvas.
#include "test.h"

#include "app/internal_menu.h"
#include "config/setting_keys.h"

#include <algorithm>
#include <string>

using restta::app::InternalMenu;
using restta::config::SettingKind;
using restta::config::Settings;
using restta::platform::Key;
namespace menu = re::menu;
namespace ui = restta::ui;

namespace {

class StubText final : public ui::TextRenderer {
public:
    mutable std::vector<std::string> drawn;
    int width(ui::FontId, std::string_view text) const override { return static_cast<int>(text.size()) * 6; }
    int line_height(ui::FontId) const override { return 10; }
    std::vector<std::string_view> wrap(ui::FontId, std::string_view text, float) const override { return {text}; }
    float draw(ui::Canvas&, std::string_view text, float, float, const ui::TextStyle&) const override {
        drawn.emplace_back(text);
        return 0;
    }
    float draw_block(ui::Canvas&, std::string_view, const ui::RectF&, const ui::TextStyle&) const override { return 0; }
};

// Bis zur ersten Zeile der Art kind im aktuellen Reiter hinunter.
bool go_to_row(InternalMenu& m, menu::Kind kind) {
    const std::size_t n = m.menu().rows().size();
    for (std::size_t i = 0; i <= n; ++i) {
        const auto rows = m.menu().rows();
        if (!rows.empty() && rows[static_cast<std::size_t>(m.menu().row())]->kind == kind) return true;
        m.on_key(Key::Down);
    }
    return false;
}

}  // namespace

TEST("app: internes Menü hat nur bedienbare Einstellungen, Developer nur mit --dev") {
    const Settings s;
    InternalMenu plain(s, false, true);
    InternalMenu dev(s, true, true);
    std::size_t operable = 0;
    for (const auto& k : restta::config::setting_keys())
        if (k.kind != SettingKind::Float && k.kind != SettingKind::Text) ++operable;
    CHECK(plain.entry_count() > 0);
    CHECK(plain.entry_count() <= operable);  // Fullscreen (nur Anzeige) fehlt
    CHECK_EQ(plain.entry_count(), dev.entry_count());
    plain.on_key(Key::F10);
    dev.on_key(Key::F10);
    const auto plain_tabs = plain.menu().tabs();
    const auto dev_tabs = dev.menu().tabs();
    CHECK(std::find(plain_tabs.begin(), plain_tabs.end(), "Developer") == plain_tabs.end());
    // Einstellungen im Reiter Developer gibt es heute keine (nur Startschalter): dann auch mit --dev kein Reiter.
    const bool has_dev_keys =
        std::any_of(restta::config::setting_keys().begin(), restta::config::setting_keys().end(),
                    [](const auto& k) { return k.tab == restta::config::LauncherTab::Developer; });
    CHECK_EQ(std::find(dev_tabs.begin(), dev_tabs.end(), "Developer") != dev_tabs.end(), has_dev_keys);
}

TEST("app: internes Menü F10 öffnet, verbraucht Tasten und schließt mit Esc") {
    InternalMenu m(Settings{}, false, true);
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
    InternalMenu m(Settings{}, true, false);  // Hintergrundmodus, Skript, Aufzeichnung
    m.on_key(Key::F10);
    CHECK(!m.is_open());
    ui::RecordingCanvas canvas;
    StubText text;
    m.draw(canvas, text, 640, 480);
    CHECK(canvas.calls().empty());
}

TEST("app: internes Menü Änderung wird zu Einstellungen, ohne Änderung nichts") {
    const Settings base;
    InternalMenu m(base, false, true);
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
    InternalMenu m(Settings{}, false, true);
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
