// Altwerte des Originals aus der Registry lesen und in die Einstellungen übernehmen (Kopf in config/legacy_registry.h).
#include "config/legacy_registry.h"

#include "config/settings.h"
#include "platform/registry.h"

#include <array>

namespace restta::config {

namespace reg = platform::registry;

namespace {

void add(Diagnostics* diag, const char* code, std::string text) {
    if (diag) diag->push_back({0, code, std::move(text)});
}

// Orte, an denen das Spiel seine Werte findet, in der Reihenfolge von bts_read (src/setup/setup.c): zuerst der
// VirtualStore (HKCU, unter 64-Bit-Windows mit WOW6432Node im Pfad, weil HKCU\Software\Classes nicht umgeleitet
// wird), dann HKLM\SOFTWARE\BTS (die 32-Bit-Sicht liefert platform/registry.h). Unter XP gibt es keinen VirtualStore;
// der Schlüssel fehlt dann einfach.
struct Base {
    reg::Root root;
    std::string prefix;  // endet auf "BTS\"
};

std::array<Base, 2> bases() {
    const std::string wow = reg::is_64bit_windows() ? "WOW6432Node\\" : "";
    return {{{reg::Root::CurrentUser, "Software\\Classes\\VirtualStore\\MACHINE\\SOFTWARE\\" + wow + "BTS\\"},
             {reg::Root::LocalMachine, "SOFTWARE\\BTS\\"}}};
}

// Erster Treffer über alle Orte, je Wert einzeln wie bts_read.
template <typename T>
std::optional<T> first(const std::array<Base, 2>& where, const std::string& sub, const char* name,
                       std::optional<T> (*fn)(reg::Root, std::string_view, std::string_view)) {
    for (const Base& b : where)
        if (auto v = fn(b.root, b.prefix + sub, name)) return v;
    return std::nullopt;
}

// Treiber-GUID als Teil eines Schlüsselpfads: nur "{...}" ohne Trenner.
bool usable_driver(const std::string& s) {
    return s.size() >= 3 && s.front() == '{' && s.back() == '}' && s.find('\\') == std::string::npos;
}

}  // namespace

LegacyValues RegistrySource::read() {
    const auto where = bases();
    LegacyValues v;
    // Stuff\Options: registry_read_struct 0x5317f0 ("Options" bei 0x560940).
    v.options = first(where, "Stuff", "Options", &reg::read_binary);
    // Locale\CurrentLocale: locale_registry_read_4019a0 (Strings 0x560380, 0x560370).
    v.current_locale = first(where, "Locale", "CurrentLocale", &reg::read_string);
    // Anzeige: die D3D.dll liest General\Driver und darunter <Driver>\Preferences (dateien-formate.md 2.11).
    const std::string display = "SPPD\\v1.00.000\\Display\\";
    v.display_driver = first(where, display + "General", "Driver", &reg::read_string);
    const std::string driver =
        v.display_driver && usable_driver(*v.display_driver) ? *v.display_driver : kDefaultDisplayDriver;
    const std::string prefs = display + driver + "\\Preferences";
    v.width = first(where, prefs, "Width", &reg::read_dword);
    v.height = first(where, prefs, "Height", &reg::read_dword);
    v.bpp = first(where, prefs, "BPP", &reg::read_dword);
    v.full_screen = first(where, prefs, "Full Screen", &reg::read_dword);
    return v;
}

GameOptions options_or_defaults(std::span<const uint8_t> blob, Diagnostics* diag) {
    // ABWEICHUNG: Ein kürzerer Wert füllt im Original nur den Anfang des Puffers (RegQueryValueExA mit 0x3c Byte,
    // registry_read_struct 0x5317f0), der Rest bleibt, was vorher dort stand. Die Engine verwirft ihn. Ein längerer
    // Wert scheitert im Original mit ERROR_MORE_DATA und ergibt die Standardwerte, hier ebenso.
    if (blob.size() != kOptionsBlobSize) {
        add(diag, "options.size",
            "Optionsblob hat " + std::to_string(blob.size()) + " statt 60 Byte, Standardwerte");
        return GameOptions{};
    }
    if (auto o = GameOptions::from_blob(blob.first<kOptionsBlobSize>())) return *o;
    // options_read 0x402f90: Kennung passt nicht -> options_defaults 0x402f10.
    add(diag, "options.guid", "Kennung des Optionsblobs passt nicht, Standardwerte");
    return GameOptions{};
}

void apply_legacy(Settings& s, const LegacyValues& v, Diagnostics* diag) {
    if (v.options) s.options = options_or_defaults(*v.options, diag);
    if (v.current_locale) {
        // ORIGINAL: unbekannte Sprache ergibt Index 0 = eng (locale_find_by_ext 0x401960), also die Vorgabe.
        if (const auto l = normalize_language(*v.current_locale)) {
            s.language = *l;
        } else {
            add(diag, "legacy.locale", "CurrentLocale \"" + *v.current_locale + "\" unbekannt, eng");
        }
    }
    auto side = [diag](const std::optional<uint32_t>& in, int lo, const char* name, int& out) {
        if (!in) return;
        if (*in >= static_cast<uint32_t>(lo) && *in <= static_cast<uint32_t>(kMaxSide)) {
            out = static_cast<int>(*in);
        } else {
            add(diag, "legacy.display", std::string(name) + " = " + std::to_string(*in) + " ungültig, Vorgabe");
        }
    };
    side(v.width, kMinWidth, "Width", s.display.width);
    side(v.height, kMinHeight, "Height", s.display.height);
    if (v.full_screen) s.display.fullscreen = *v.full_screen != 0;
    // BPP bleibt ungenutzt: Farbtiefe und Tiefenpuffer wählt der OpenGL-Kontext (platform).
}

}  // namespace restta::config
