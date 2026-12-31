// Internes Menü (app/internal_menu.h, Handbuch 37): Einträge aus config::setting_keys(), F10, Navigation,
// Änderungen als Einstellungen, Zeichnen über ui::Canvas.
#include "test.h"

#include "app/internal_menu.h"
#include "app/volumes.h"
#include "audio/sound_system.h"
#include "config/setting_keys.h"

#include <re/menu_standard.h>

#include <algorithm>
#include <string>

using restta::app::InternalMenu;
using restta::app::MenuMode;
using restta::config::Settings;
using restta::platform::Key;
namespace menu = re::menu;
namespace ui = restta::ui;

namespace {

constexpr MenuMode kUser{.allowed = true};
constexpr MenuMode kBlocked{.allowed = false};  // Hintergrundmodus, Skript, Aufzeichnung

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

TEST("app: the menu follows the family standard and shows only rows it can operate") {
    restta::app::SaveList saves;
    saves.names = {"sg1.plt"};
    Settings s;
    s.cheats = true;
    InternalMenu m(s, kUser, saves, {{"C1M2"}, nullptr});
    const auto& entries = m.entries();
    for (const std::string& problem : menu::standard_problems(entries.data(), entries.size()))
        test::fail(__FILE__, __LINE__, problem);
    m.on_key(Key::F10);
    CHECK(m.menu().tabs() == std::vector<std::string>({"Game", "Picture", "Sound", "Controls", "Saves", "Cheats"}));
    for (const menu::Entry& e : entries) {
        CHECK(e.min <= e.max);
        CHECK(!e.developer);
        const std::string_view id = e.id;
        CHECK(id != "Options/value_28" && id != "Options/unknown_38" && id != "Game/cheats");
    }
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
    REQUIRE(go_to_row_here(m, menu::Kind::Key));
    CHECK_EQ(m.menu().shown(*m.menu().rows()[static_cast<size_t>(m.menu().row())]), std::string("K"));
    // Changing another row leaves the key as it is.
    REQUIRE(go_to_tab(m, "Game"));
    m.on_key(Key::Right);
    const auto next = m.take_changes(s);
    REQUIRE(next.has_value());
    CHECK_EQ(next->menu_key, "K");
}

TEST("app: a key taken in the menu row is the menu key at once and after a new start") {
    const Settings base;
    InternalMenu m(base, kUser);
    m.on_key(Key::F10);
    REQUIRE(go_to_tab(m, "Controls"));
    REQUIRE(go_to_row_here(m, menu::Kind::Key));
    m.on_key(Key::Enter);  // waits for a key
    CHECK(m.menu().capturing());
    m.on_key(Key::Down);  // the keys of the menu itself are no menu key
    m.on_key(Key::Enter);
    CHECK(m.menu().capturing());
    m.on_key(Key::F9);
    CHECK(!m.menu().capturing());
    const auto next = m.take_changes(base);
    REQUIRE(next.has_value());
    CHECK_EQ(next->menu_key, "F9");
    CHECK(m.key() == Key::F9);

    const auto saved = restta::config::parse_settings(restta::config::format_settings(*next));
    REQUIRE(saved.ok());
    InternalMenu again(saved.value(), kUser);
    CHECK(again.key() == Key::F9);
    again.on_key(Key::F9);
    REQUIRE(go_to_tab(again, "Controls"));
    REQUIRE(go_to_row_here(again, menu::Kind::Key));
    CHECK_EQ(again.menu().shown(*again.menu().rows()[static_cast<size_t>(again.menu().row())]), std::string("F9"));
    // Esc gives up the capture and keeps the menu open.
    again.on_key(Key::Enter);
    again.on_key(Key::Escape);
    CHECK(!again.menu().capturing());
    CHECK(again.is_open());
    CHECK(!again.take_changes(saved.value()).has_value());
}

TEST("app: a volume row moves in steps of 5 and reaches the mixer") {
    const Settings base;  // music 30
    InternalMenu m(base, kUser);
    m.on_key(Key::F10);
    REQUIRE(go_to_tab(m, "Sound"));
    REQUIRE(go_to_row_here(m, menu::Kind::Number));
    CHECK_EQ(std::string_view(m.menu().rows()[static_cast<size_t>(m.menu().row())]->id), "music_volume");
    CHECK_EQ(m.menu().value("music_volume"), 30);
    m.on_key(Key::Right);
    CHECK_EQ(m.menu().value("music_volume"), 35);
    const auto next = m.take_changes(base);
    REQUIRE(next.has_value());
    restta::audio::SoundSystem sound;
    restta::app::set_volumes(sound, restta::app::volumes_of(next->options));
    CHECK_EQ(sound.set_music(0), 0.35F);
}

TEST("app: a volume between two whole numbers is shown rounded and kept") {
    Settings base;
    base.options.volume_music = 0.335F;
    InternalMenu m(base, kUser);
    m.on_key(Key::F10);
    CHECK_EQ(m.menu().value("music_volume"), 34);
    REQUIRE(go_to_row(m, menu::Kind::Toggle));
    m.on_key(Key::Right);
    const auto next = m.take_changes(base);
    REQUIRE(next.has_value());
    CHECK_EQ(next->options.volume_music, 0.335F);
}

TEST("app: internes Menü löscht Stände erst nach dem zweiten Enter") {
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

TEST("app: the tab Cheats only with the setting cheats, Jump reports level and equipment and closes the menu") {
    Settings s;
    int level = -1;
    auto kit = restta::app::TeleportKit::Carried;
    const restta::app::TeleportMenu teleport{{"C1M2", "C1M3"},
                                             [&](int l, restta::app::TeleportKit k) { level = l, kit = k; }};
    InternalMenu without(s, kUser, {}, teleport);
    without.on_key(Key::F10);
    CHECK(!go_to_tab(without, "Cheats"));

    s.cheats = true;
    InternalMenu m(s, kUser, {}, teleport);
    m.on_key(Key::F10);
    REQUIRE(go_to_tab(m, "Cheats"));
    REQUIRE(m.menu().rows().size() == 3);
    m.on_key(Key::Right);  // second level
    m.on_key(Key::Down);
    m.on_key(Key::Right);  // second equipment
    m.on_key(Key::Down);
    m.on_key(Key::Enter);
    CHECK_EQ(level, 1);
    CHECK(kit == restta::app::TeleportKit::NewGame);
    CHECK(!m.is_open());
    // The rows of the teleporter are no settings.
    CHECK(!m.take_changes(s).has_value());
}
