// Locale-Tabelle mit Text-Fix (Schnittstelle und Belege in game_data/locale.h).
#include "game_data/locale.h"

#include "core/text.h"
#include "data/ini.h"
#include "game_data/locale_own.h"

#include <array>
#include <string>
#include <utility>

namespace restta::game_data {

namespace {

constexpr std::array<std::string_view, kLanguageCount> kExt = {"eng", "ger", "spa", "fre"};  // 0x5ac3d0

constexpr std::string_view kSection = "LocaleStrings";  // 0x560310

void add(Diagnostics* diag, int line, const char* code, std::string text) {
    if (diag) diag->push_back({line, code, std::move(text)});
}

bool ini_space(char c) {
    return static_cast<unsigned char>(c) <= 0x20;
}

std::string_view trim_ini(std::string_view s) {
    size_t b = 0;
    size_t e = s.size();
    while (b < e && ini_space(s[b])) ++b;
    while (e > b && ini_space(s[e - 1])) --e;
    return s.substr(b, e - b);
}

}  // namespace

std::string_view language_ext(Language l) {
    const int i = static_cast<int>(l);
    return (i >= 0 && i < kLanguageCount) ? kExt[static_cast<size_t>(i)] : std::string_view{};
}

std::optional<Language> language_from_ext(std::string_view ext) {
    for (int i = 0; i < kLanguageCount; ++i) {
        if (files::iequals(ext, kExt[static_cast<size_t>(i)])) return static_cast<Language>(i);
    }
    return std::nullopt;
}

std::string locale_path(Language l) {
    return "Locale/LocaleData." + std::string(language_ext(l));
}

ColonSplit split_colon(std::string_view text) {
    ColonSplit out;
    const size_t colon = text.find(':');
    if (colon == std::string_view::npos) {
        out.missing_colon = !text.empty();
        return out;
    }
    out.name = text.substr(0, colon);
    out.description = text.substr(colon + 1);
    return out;
}

std::string_view LocaleTable::line(int n) const {
    if (n < 0 || n >= kLineCount) return {};
    return lines_[static_cast<size_t>(n)];
}

void LocaleTable::set_line(int n, std::string text) {
    if (n < 0 || n >= kLineCount) return;
    lines_[static_cast<size_t>(n)] = std::move(text);
}

int LocaleTable::filled_lines() const {
    int n = 0;
    for (const auto& l : lines_) n += l.empty() ? 0 : 1;
    return n;
}

int LocaleTable::apply_overlay(std::string_view overlay_text, int first_line, Diagnostics* diag) {
    // Format des Nachbaus (src/re/game/locale.cpp, load_extra_lines): je Zeile "line<n>=Text", der Text nach '='
    // bleibt roh (kein Trimmen, keine Anführungszeichen-Regel). Eigenes Format, nicht vom Original gelesen.
    int filled = 0;
    text::LineReader reader(overlay_text);
    std::string_view l;
    while (reader.next(l)) {
        if (trim_ini(l).empty()) continue;
        const size_t eq = l.find('=');
        int32_t n = -1;
        if (eq == std::string_view::npos || l.substr(0, 4) != "line" || !text::parse_int(l.substr(4, eq - 4), n) ||
            n < 0) {
            add(diag, reader.line_number(), "overlay.syntax", "Zeile ohne line<n>= übergangen");
            continue;
        }
        if (n < first_line || n >= kLineCount) {
            add(diag, reader.line_number(), "overlay.range",
                "line" + std::to_string(n) + " außerhalb " + std::to_string(first_line) + ".." +
                    std::to_string(kLineCount - 1) + " übergangen");
            continue;
        }
        const std::string_view value = l.substr(eq + 1);
        std::string& dst = lines_[static_cast<size_t>(n)];
        if (!dst.empty() || value.empty()) continue;  // vorhandener Text hat Vorrang
        dst.assign(value.data(), value.size());
        ++filled;
    }
    overlay_lines_ += filled;
    return filled;
}

int LocaleTable::fill_own_texts() {
    int filled = 0;
    for (int n = kOwnLocaleFirst; n < kOwnLocaleFirst + kOwnLocaleCount; ++n) {
        std::string& dst = lines_[static_cast<size_t>(n)];
        if (!dst.empty()) continue;
        dst = own_locale(n);
        ++filled;
    }
    return filled;
}

Result<LocaleTable> parse_locale(std::string_view text, Diagnostics* diag) {
    const data::Ini ini = data::Ini::parse(text);
    if (!ini.has_section(kSection)) return Error{"Abschnitt [LocaleStrings] fehlt"};

    LocaleTable table;
    // 0x4017e0 mit max = -1: jeder Schlüssel line0..line1103 wird abgefragt, fehlende liefern "". for_each_line endet
    // mit stop_after_missing = kLineCount nie an leeren Werten (es sind höchstens kLineCount) und kürzt auf 999
    // Zeichen.
    int missing = 0;
    int first_missing = -1;
    ini.for_each_line(
        kSection, "line",
        [&](int n, std::string_view value) {
            const std::string key = "line" + std::to_string(n);
            if (value.empty() && !ini.get(kSection, key)) {
                if (missing++ == 0) first_missing = n;
            } else if (const auto raw = ini.get(kSection, key); raw && raw->size() > value.size()) {
                // ORIGINAL: Puffer 1000 in 0x403820, längere Werte gekürzt.
                add(diag, detail::ini_key_line(text, kSection, key), "locale.long",
                    key + ": Wert auf 999 Zeichen gekürzt");
            }
            table.set_line(n, std::string(value));
            return n + 1 < LocaleTable::kLineCount;
        },
        LocaleTable::kLineCount);

    if (missing > 0) {
        add(diag, 0, "locale.missing",
            std::to_string(missing) + " von " + std::to_string(LocaleTable::kLineCount) +
                " Zeilen fehlen (leer), erste line" + std::to_string(first_missing));
    }
    for (const std::string_view key : ini.keys(kSection)) {
        const int n = detail::line_key_index(key);
        if (n >= 0 && n < LocaleTable::kLineCount) continue;
        add(diag, detail::ini_key_line(text, kSection, key), "locale.ignored",
            std::string(key) + ": vom Original nicht gelesen");
    }
    if (table.filled_lines() == 0) add(diag, 0, "locale.empty", "alle Zeilen leer");
    return table;
}

Result<LocaleTable> load_locale(const files::FileSystem& fs, Language l, Diagnostics* diag) {
    const std::string path = locale_path(l);
    const auto text = fs.read_text(path);
    if (!text) return Error{"Locale-Datei fehlt: " + path};
    auto table = parse_locale(*text, diag);
    if (!table) return Error{path + ": " + table.error()};
    if (const auto overlay = fs.read_text(kLocaleOverlayFile)) {
        Diagnostics overlay_diag;
        table->apply_overlay(*overlay, kLocaleOverlayFirstLine, &overlay_diag);
        if (diag) {
            for (auto& d : overlay_diag) {
                d.text = std::string(kLocaleOverlayFile) + ": " + d.text;
                diag->push_back(std::move(d));
            }
        }
    }
    table->fill_own_texts();
    return table;
}

namespace detail {

int ini_key_line(std::string_view text, std::string_view section, std::string_view key) {
    // Wie data::Ini: Abschnitt '[' bis ']' oder Zeilenende, nur der erste gleichnamige Abschnitt zählt, Schlüssel
    // getrimmt bis '=', Zeilen mit ';' und ohne '=' zählen nicht, Vergleich ohne Groß-/Kleinschreibung (ASCII).
    text::LineReader reader(text);
    std::string_view raw;
    bool in_section = false;
    bool seen_section = false;
    while (reader.next(raw)) {
        const std::string_view l = trim_ini(raw);
        if (l.empty() || l.front() == ';') continue;
        if (l.front() == '[') {
            std::string_view name = l.substr(1);
            if (const size_t close = name.find(']'); close != std::string_view::npos) name = name.substr(0, close);
            if (seen_section && in_section) return 0;
            in_section = !seen_section && files::iequals(trim_ini(name), section);
            seen_section = seen_section || in_section;
            continue;
        }
        if (!in_section) continue;
        const size_t eq = l.find('=');
        if (eq != std::string_view::npos && files::iequals(trim_ini(l.substr(0, eq)), key)) return reader.line_number();
    }
    return 0;
}

int line_key_index(std::string_view key) {
    if (key.size() < 5 || key.size() > 13 || !files::iequals(key.substr(0, 4), "line")) return -1;
    const std::string_view digits = key.substr(4);
    if (digits.size() > 1 && digits.front() == '0') return -1;  // "line05" ist nicht der Schlüssel line5
    int n = 0;
    for (const char c : digits) {
        if (c < '0' || c > '9') return -1;
        n = n * 10 + (c - '0');
    }
    return n;
}

}  // namespace detail

}  // namespace restta::game_data
