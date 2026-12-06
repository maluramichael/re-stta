// Tabelle der Schlüssel von restta.ini (config/setting_keys.h, Vorbereitung Welle 9).
#include "test.h"

#include "config/setting_keys.h"
#include "config/settings.h"

#include <set>
#include <string>

using restta::config::SettingKey;
using restta::config::SettingKind;

TEST("config: setting_keys eindeutig, Vorgaben passen zu format_settings, wo der Schlüssel schon geschrieben wird") {
    const std::string text = restta::config::format_settings(restta::config::Settings{});
    std::set<std::string> seen;
    int written = 0;
    for (const SettingKey& k : restta::config::setting_keys()) {
        CHECK(seen.insert(std::string(k.section) + "/" + std::string(k.key)).second);
        CHECK(!k.label.empty());
        if (k.kind == SettingKind::Choice) CHECK(!k.choices.empty());
        CHECK(restta::config::find_setting_key(k.section, k.key) == &k);
        // Vorgabe gegen die Datei, die format_settings mit Vorgaben schreibt (Zeile "Key=Wert" mit CRLF). Die neuen
        // Anzeige-Schlüssel der Welle 9 schreibt format_settings erst nach w9-anzeige; der Test prüft sie dann mit.
        const std::string line = "\r\n" + std::string(k.key) + "=";
        const size_t at = text.find(line);
        if (at == std::string::npos) continue;
        ++written;
        const size_t from = at + line.size();
        const std::string value = text.substr(from, text.find("\r\n", from) - from);
        if (k.kind == SettingKind::Float) {
            CHECK_NEAR(std::stod(value), std::stod(std::string(k.def)), 1e-6);
        } else {
            CHECK_EQ(value, std::string(k.def));
        }
    }
    CHECK(written >= 18);  // Game (3), Display (5), Options (11) vor Welle 9, Fullscreen eingeschlossen
    CHECK(restta::config::find_setting_key("display", "mode") != nullptr);
    CHECK(restta::config::find_setting_key("Display", "Gibtsnicht") == nullptr);
}
