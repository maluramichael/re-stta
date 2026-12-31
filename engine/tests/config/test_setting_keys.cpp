// Tabelle der Schlüssel von restta.ini (config/setting_keys.h, Vorbereitung Welle 9).
#include "test.h"

#include "config/setting_keys.h"
#include "config/settings.h"

#include <set>
#include <string>

using restta::config::SettingKey;
using restta::config::SettingKind;

TEST("config: setting_keys eindeutig, format_settings schreibt jeden Schlüssel mit seiner Vorgabe") {
    const std::string text = restta::config::format_settings(restta::config::Settings{});
    std::set<std::string> seen;
    for (const SettingKey& k : restta::config::setting_keys()) {
        CHECK(seen.insert(std::string(k.section) + "/" + std::string(k.key)).second);
        CHECK(!k.label.empty());
        if (k.kind == SettingKind::Choice) CHECK(!k.choices.empty());
        CHECK(restta::config::find_setting_key(k.section, k.key) == &k);
        // Zeile "Key=Wert" mit CRLF im richtigen Abschnitt.
        const std::string line = "\r\n" + std::string(k.key) + "=";
        const size_t section = text.find("\r\n[" + std::string(k.section) + "]\r\n");
        REQUIRE(section != std::string::npos);
        const size_t at = text.find(line, section);
        const size_t next = text.find("\r\n[", section + 3);
        REQUIRE(at != std::string::npos);
        CHECK(next == std::string::npos || at < next);
        const size_t from = at + line.size();
        const std::string value = text.substr(from, text.find("\r\n", from) - from);
        if (k.kind == SettingKind::Float) {
            CHECK_NEAR(std::stod(value), std::stod(std::string(k.def)), 1e-6);
        } else {
            CHECK_EQ(value, std::string(k.def));
        }
    }
    CHECK(restta::config::find_setting_key("display", "WINDOW") != nullptr);
    CHECK(restta::config::find_setting_key("Display", "Mode") == restta::config::find_setting_key("Display", "window"));
    CHECK(restta::config::find_setting_key("Display", "Gibtsnicht") == nullptr);
}

TEST("config: parse_settings kennt jeden Schlüssel der Tabelle mit seiner Vorgabe") {
    std::string text;
    std::string_view section;
    for (const SettingKey& k : restta::config::setting_keys()) {
        if (k.section != section) {
            section = k.section;
            text += "[" + std::string(section) + "]\r\n";
        }
        text += std::string(k.key) + "=" + std::string(k.def) + "\r\n";
    }
    restta::Diagnostics diag;
    const auto r = restta::config::parse_settings(text, &diag);
    REQUIRE(r.ok());
    for (const restta::Diagnostic& d : diag) test::fail(__FILE__, __LINE__, d.code + ": " + d.text);
    CHECK_EQ(restta::config::format_settings(*r), restta::config::format_settings(restta::config::Settings{}));
}
