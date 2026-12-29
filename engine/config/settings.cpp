// restta.ini lesen, schreiben und beim Start anlegen (Kopf und Regeln in config/settings.h).
#include "config/settings.h"

#include "config/setting_keys.h"
#include "core/text.h"
#include "data/ini.h"
#include "platform/platform.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <vector>

namespace restta::config {

namespace {

constexpr const char* kGame = "Game";
constexpr const char* kDisplay = "Display";
constexpr const char* kOptions = "Options";

// Sprachkennungen in der Reihenfolge der Locale-Tabelle des Originals (Index 0 = eng, locale_find_by_ext 0x401960).
constexpr std::array<const char*, 4> kLanguages = {"eng", "ger", "fre", "spa"};

void add(Diagnostics* diag, const char* code, std::string text, int line = 0) {
    if (diag) diag->push_back({line, code, std::move(text)});
}

std::string where(std::string_view section, std::string_view key) {
    return "[" + std::string(section) + "] " + std::string(key);
}

// Erlaubte Werte einer Ganzzahl, beide Grenzen eingeschlossen.
struct IntRange {
    int32_t lo = INT32_MIN;
    int32_t hi = INT32_MAX;
};

// Liest Schlüssel eines Abschnitts; fehlend oder kaputt: Vorgabe bleibt stehen, Diagnose.
class Reader {
public:
    Reader(const data::Ini& ini, Diagnostics* diag) : ini_(ini), diag_(diag) {}

    std::optional<std::string_view> raw(const char* section, const char* key) {
        const auto v = ini_.get(section, key);
        if (!v) add(diag_, "settings.missing", where(section, key) + " fehlt, Vorgabe");
        return v;
    }
    void bad(const char* section, const char* key, std::string_view v) {
        add(diag_, "settings.bad_value", where(section, key) + " = \"" + std::string(v) + "\" ungültig, Vorgabe",
            ini_.line_of(section, key));
    }

    void i32(const char* section, const char* key, int32_t& out, IntRange range = {}) {
        const auto v = raw(section, key);
        if (!v) return;
        int32_t x = 0;
        if (!text::parse_int(*v, x) || x < range.lo || x > range.hi) return bad(section, key, *v);
        out = x;
    }
    void u32(const char* section, const char* key, uint32_t& out) {
        const auto v = raw(section, key);
        if (!v) return;
        uint32_t x = 0;
        if (!text::parse_u32(*v, x)) return bad(section, key, *v);
        out = x;
    }
    void f32(const char* section, const char* key, float& out) {
        const auto v = raw(section, key);
        if (!v) return;
        float x = 0;
        if (!text::parse_float(*v, x) || !std::isfinite(x)) return bad(section, key, *v);
        out = x;
    }
    void flag(const char* section, const char* key, bool& out) {
        const auto v = raw(section, key);
        if (!v) return;
        if (*v == "1" || files::iequals(*v, "true") || files::iequals(*v, "yes")) {
            out = true;
        } else if (*v == "0" || files::iequals(*v, "false") || files::iequals(*v, "no")) {
            out = false;
        } else {
            bad(section, key, *v);
        }
    }

    // Wort aus einer festen Liste (parse liefert nullopt für Unbekanntes). true: gelesen.
    template <typename T, typename Parse>
    bool choice(const char* section, const char* key, T& out, Parse parse) {
        const auto v = raw(section, key);
        if (!v) return false;
        const auto x = parse(*v);
        if (!x) {
            bad(section, key, *v);
            return false;
        }
        out = *x;
        return true;
    }

    // Schlüssel, die setting_keys() in diesem Abschnitt nicht kennt (Tippfehler), melden.
    void unknown_keys(const char* section) {
        for (const std::string_view k : ini_.keys(section))
            if (!find_setting_key(section, k))
                add(diag_, "settings.unknown_key", where(section, k) + " unbekannt, übergangen",
                    ini_.line_of(section, k));
    }

private:
    const data::Ini& ini_;
    Diagnostics* diag_;
};

// Kürzeste Dezimalform, die beim Lesen (text::parse_float) genau denselben float ergibt; %.9g reicht immer.
std::string format_float(float v) {
    char buf[48];
    for (int precision = 6; precision <= 9; ++precision) {
        std::snprintf(buf, sizeof buf, "%.*g", precision, static_cast<double>(v));
        for (char* c = buf; *c; ++c)
            if (*c == ',') *c = '.';  // falls doch ein Gebietsschema mit Komma gesetzt ist
        float back = 0;
        if (text::parse_float(buf, back) && back == v) break;
    }
    return buf;
}

// Werte stehen in einer Zeile: Zeilenumbrüche und Nullbytes fallen weg.
std::string one_line(std::string_view s) {
    std::string out;
    for (const char c : s)
        if (c != '\r' && c != '\n' && c != '\0') out += c;
    return out;
}

// Zeilen ohne Zeilenende, gezählt wie data::Ini::line_of (CR LF, CR oder LF).
std::vector<std::string_view> split_lines(std::string_view text) {
    std::vector<std::string_view> lines;
    size_t from = 0;
    while (from <= text.size()) {
        size_t end = text.find_first_of("\r\n", from);
        if (end == std::string_view::npos) end = text.size();
        lines.push_back(text.substr(from, end - from));
        from = end + (text.substr(end, 2) == "\r\n" ? 2 : 1);
    }
    return lines;
}

// Was setting_keys() nicht kennt, je Abschnitt der eigenen Datei und als fremde Abschnitte, Zeilen unverändert.
struct Unknown {
    std::string game, display, options, other;
};

Unknown unknown_lines(std::string_view existing) {
    Unknown out;
    const data::Ini ini = data::Ini::parse(existing);
    const std::vector<std::string_view> lines = split_lines(existing);
    const auto seen = [](std::vector<std::string_view>& list, std::string_view name) {
        for (const std::string_view n : list)
            if (files::iequals(n, name)) return true;
        list.push_back(name);
        return false;
    };
    std::vector<std::string_view> sections;
    for (const std::string_view section : ini.sections()) {
        if (seen(sections, section)) continue;
        std::string block;
        std::vector<std::string_view> keys;
        for (const std::string_view key : ini.keys(section)) {
            if (find_setting_key(section, key) || seen(keys, key)) continue;
            const int n = ini.line_of(section, key);
            if (n < 1 || static_cast<size_t>(n) > lines.size()) continue;
            block += lines[static_cast<size_t>(n - 1)];
            block += "\r\n";
        }
        if (block.empty()) continue;
        if (files::iequals(section, kGame))
            out.game = std::move(block);
        else if (files::iequals(section, kDisplay))
            out.display = std::move(block);
        else if (files::iequals(section, kOptions))
            out.options = std::move(block);
        else
            out.other += "\r\n[" + std::string(section) + "]\r\n" + block;
    }
    return out;
}

constexpr std::array<const char*, 3> kScreenModes = {"window", "borderless", "fullscreen"};  // Reihenfolge ScreenMode
constexpr std::array<const char*, 2> kBorderStyles = {"blur", "black"};                      // Reihenfolge BorderStyle

// The value whose name is v (names in the order of the enum), nullopt for an unknown one.
template <class E, size_t N>
std::optional<E> named(const char* const (&names)[N], std::string_view v) {
    for (size_t i = 0; i < N; ++i)
        if (files::iequals(v, names[i])) return static_cast<E>(i);
    return std::nullopt;
}

}  // namespace

std::optional<ScreenMode> parse_screen_mode(std::string_view v) {
    for (size_t i = 0; i < kScreenModes.size(); ++i)
        if (files::iequals(v, kScreenModes[i])) return static_cast<ScreenMode>(i);
    return std::nullopt;
}

std::optional<BorderStyle> parse_border_style(std::string_view v) {
    for (size_t i = 0; i < kBorderStyles.size(); ++i)
        if (files::iequals(v, kBorderStyles[i])) return static_cast<BorderStyle>(i);
    return std::nullopt;
}

const char* screen_mode_name(ScreenMode m) {
    const auto i = static_cast<size_t>(m);
    return i < kScreenModes.size() ? kScreenModes[i] : kScreenModes[0];
}

const char* border_style_name(BorderStyle b) {
    const auto i = static_cast<size_t>(b);
    return i < kBorderStyles.size() ? kBorderStyles[i] : kBorderStyles[0];
}

std::optional<std::string> normalize_language(std::string_view ext) {
    for (const char* l : kLanguages)
        if (files::iequals(ext, l)) return std::string(l);
    return std::nullopt;
}

std::optional<std::string> normalize_menu_key(std::string_view name) {
    const SettingKey* k = find_setting_key(kGame, "MenuKey");
    if (!k) return std::nullopt;
    for (const std::string_view c : text::split(k->choices, '|'))
        if (files::iequals(name, c)) return std::string(c);
    return std::nullopt;
}

// Ein Wort aus einer festen Liste (normalize liefert nullopt für Unbekanntes), sonst Diagnose und Vorgabe.
static void read_word(Reader& r, const char* key, std::string& out,
                      const std::function<std::optional<std::string>(std::string_view)>& normalize) {
    const auto v = r.raw(kGame, key);
    if (!v) return;
    if (const auto w = normalize(*v)) {
        out = *w;
    } else {
        r.bad(kGame, key, *v);
    }
}

static void parse_game_section(Reader& r, Settings& s) {
    read_word(r, "Language", s.language, normalize_language);
    r.flag(kGame, "SkipIntro", s.skip_intro);
    read_word(r, "MenuKey", s.menu_key, normalize_menu_key);
    r.flag(kGame, "Cheats", s.cheats);
    r.flag(kGame, "AttackMove", s.attack_move);
    if (const auto v = r.raw(kGame, "CdDir")) s.cd_dir = std::string(*v);
    r.unknown_keys(kGame);
}

Result<Settings> parse_settings(std::string_view text, Diagnostics* diag) {
    const data::Ini ini = data::Ini::parse(text);
    if (!ini.has_section(kGame) && !ini.has_section(kDisplay) && !ini.has_section(kOptions))
        return Error{"keiner der Abschnitte [Game], [Display], [Options] vorhanden"};

    Settings s;
    Reader r(ini, diag);
    parse_game_section(r, s);

    DisplaySettings& d = s.display;
    r.i32(kDisplay, "Width", d.width, {kMinWidth, kMaxSide});
    r.i32(kDisplay, "Height", d.height, {kMinHeight, kMaxSide});
    const bool have_mode = r.choice(kDisplay, "Mode", d.mode, parse_screen_mode);
    // Ziel von Alt+Enter ist ein Vollbild: "window" wäre kein Umschalten.
    r.choice(kDisplay, "FullscreenMode", d.fullscreen_mode, [](std::string_view v) {
        const auto m = parse_screen_mode(v);
        return m == ScreenMode::Window ? std::nullopt : m;
    });
    // Alter Schlüssel: zählt nur ohne gültiges Mode (Entscheidung 13.44); fehlt er, ist das keine Diagnose.
    if (ini.get(kDisplay, "Fullscreen")) r.flag(kDisplay, "Fullscreen", d.fullscreen);
    if (!have_mode && d.fullscreen) d.mode = ScreenMode::Fullscreen;
    d.fullscreen = d.mode == ScreenMode::Fullscreen;
    r.flag(kDisplay, "IntegerScale", d.integer_scale);
    r.choice(kDisplay, "Borders", d.borders, parse_border_style);
    r.f32(kDisplay, "MaxScale", d.max_scale);
    if (d.max_scale < 0.0f || d.max_scale > kMaxScaleLimit) {
        r.bad(kDisplay, "MaxScale", ini.get(kDisplay, "MaxScale").value_or(""));
        d.max_scale = 0.0f;
    }
    r.flag(kDisplay, "VSync", d.vsync);
    r.i32(kDisplay, "MaxFps", d.max_fps, {0, kMaxFps});
    r.flag(kDisplay, "MouseCapture", d.mouse_capture);
    r.choice(kDisplay, re::perf::kLevelKey, d.performance,
             [](std::string_view v) { return named<re::perf::Level>(re::perf::kLevelNames, v); });
    r.choice(kDisplay, re::perf::kCornerKey, d.performance_corner,
             [](std::string_view v) { return named<re::perf::Corner>(re::perf::kCornerNames, v); });
    r.unknown_keys(kDisplay);

    // Optionsfelder unter den Namen aus config/options.h; Werte ungeprüft wie im Original (es liest das Blob ohne
    // Bereichsprüfung, options_read 0x402f90), nur Zahlen müssen es sein.
    GameOptions& o = s.options;
    r.i32(kOptions, "detail_10", o.detail_10);
    r.i32(kOptions, "unknown_14", o.unknown_14);
    r.i32(kOptions, "level_18", o.level_18);
    r.i32(kOptions, "flag_1c", o.flag_1c);
    r.i32(kOptions, "sound_quality", o.sound_quality);
    r.i32(kOptions, "hardware_sound", o.hardware_sound);
    r.f32(kOptions, "value_28", o.value_28);
    r.f32(kOptions, "volume_effects", o.volume_effects);
    r.f32(kOptions, "volume_music", o.volume_music);
    r.f32(kOptions, "volume_speech", o.volume_speech);
    r.u32(kOptions, "unknown_38", o.unknown_38);
    r.unknown_keys(kOptions);
    return s;
}

namespace {

// Text der Datei, Zeile für Zeile mit CR LF.
struct Lines {
    void line(std::string_view l) {
        text += l;
        text += "\r\n";
    }
    void kv(std::string_view k, const std::string& v) { line(std::string(k) + "=" + v); }

    std::string text;
};

std::string flag_text(bool v) {
    return std::string(v ? "1" : "0");
}

std::string number_text(int64_t v) {
    return std::to_string(v);
}

void format_game(Lines& out, const Settings& s) {
    out.line("[Game]");
    out.line("; Language: eng, ger, fre or spa (Locale/LocaleData.<language>)");
    out.kv("Language", s.language);
    out.line("; SkipIntro: 1 = start in the main menu, 0 = play the intro movies (sound only so far)");
    out.kv("SkipIntro", flag_text(s.skip_intro));
    out.line("; MenuKey: key that opens the internal menu (F10, F9, F11, F12, F8, F7, F6, Insert, Home, Pause)");
    out.kv("MenuKey", s.menu_key);
    out.line("; Cheats: 1 = the internal menu has a tab Teleporter into every level, for testers");
    out.kv("Cheats", flag_text(s.cheats));
    out.line("; AttackMove: 1 = Ctrl + click on the ground moves and fights on the way (not in the original)");
    out.kv("AttackMove", flag_text(s.attack_move));
    out.line("; CdDir: folder used in place of the CD, empty = none");
    const std::string cd = one_line(s.cd_dir);
    out.kv("CdDir", cd.empty() ? std::string() : "\"" + cd + "\"");  // Anführungszeichen schützen Leerzeichen am Rand
}

void format_display(Lines& out, const DisplaySettings& d) {
    out.line("[Display]");
    out.line("; Width, Height: size of the window (or full screen) and game resolution in missions");
    out.kv("Width", number_text(d.width));
    out.kv("Height", number_text(d.height));
    out.line("; Mode: window, borderless or fullscreen (exclusive)");
    out.kv("Mode", screen_mode_name(d.mode));
    out.line("; FullscreenMode: what Alt+Enter switches to, borderless or fullscreen");
    out.kv("FullscreenMode", screen_mode_name(d.fullscreen_mode));
    out.line("; Fullscreen: old key, only read when Mode is missing");
    out.kv("Fullscreen", flag_text(d.mode == ScreenMode::Fullscreen));
    out.line("; IntegerScale: 1 = whole scale factors (never crops, never shrinks by more than a quarter)");
    out.kv("IntegerScale", flag_text(d.integer_scale));
    out.line("; Borders: blur or black");
    out.kv("Borders", border_style_name(d.borders));
    out.line("; MaxScale: upper limit of the scale factor, 0 = none");
    out.kv("MaxScale", format_float(d.max_scale));
    out.kv("VSync", flag_text(d.vsync));
    out.line("; MaxFps: frame limit without VSync, 0 = none");
    out.kv("MaxFps", number_text(d.max_fps));
    out.line("; MouseCapture: 1 = hold the mouse inside the window during missions");
    out.kv("MouseCapture", flag_text(d.mouse_capture));
    out.line("; performance_display: off, small or detailed (Ctrl+F11 in the game)");
    out.kv(re::perf::kLevelKey, re::perf::kLevelNames[static_cast<size_t>(d.performance)]);
    out.line("; performance_corner: top_left, top_right, bottom_left or bottom_right");
    out.kv(re::perf::kCornerKey, re::perf::kCornerNames[static_cast<size_t>(d.performance_corner)]);
}

void format_options(Lines& out, const GameOptions& o) {
    out.line("[Options]");
    out.line("; Game options of the original (registry value Options); names with an offset are not yet understood.");
    out.kv("detail_10", number_text(o.detail_10));
    out.kv("unknown_14", number_text(o.unknown_14));
    out.kv("level_18", number_text(o.level_18));
    out.kv("flag_1c", number_text(o.flag_1c));
    out.line("; sound_quality: 0 = 22 kHz, 2 = 48 kHz, otherwise 44.1 kHz");
    out.kv("sound_quality", number_text(o.sound_quality));
    out.kv("hardware_sound", number_text(o.hardware_sound));
    out.kv("value_28", format_float(o.value_28));
    out.kv("volume_effects", format_float(o.volume_effects));
    out.kv("volume_music", format_float(o.volume_music));
    out.kv("volume_speech", format_float(o.volume_speech));
    out.kv("unknown_38", number_text(o.unknown_38));
}

std::string format_file(const Settings& s, const Unknown& unknown) {
    Lines out;
    out.line(std::string("; ") + kSettingsFile + ": settings of the restta engine.");
    out.line("; Created on the first start (from the registry values of the original game, if present).");
    out.line("; Missing or invalid values fall back to defaults; restta.log names them.");
    out.line("");
    format_game(out, s);
    out.text += unknown.game;
    out.line("");
    format_display(out, s.display);
    out.text += unknown.display;
    out.line("");
    format_options(out, s.options);
    out.text += unknown.options;
    out.text += unknown.other;
    return out.text;
}

}  // namespace

std::string format_settings(const Settings& s) {
    return format_file(s, Unknown{});
}

std::string format_settings(const Settings& s, std::string_view existing) {
    return format_file(s, unknown_lines(existing));
}

Result<Settings> load_settings(const files::FileSystem& fs, Diagnostics* diag) {
    return load_settings(fs, kSettingsFile, diag);
}

Result<Settings> load_settings(const files::FileSystem& fs, std::string_view file, Diagnostics* diag) {
    const auto text = fs.read_text(file);
    if (!text) return Error{std::string(file) + " fehlt oder ist nicht lesbar"};
    return parse_settings(*text, diag);
}

bool save_settings(files::FileSystem& fs, const Settings& s) {
    return save_settings(fs, kSettingsFile, s);
}

bool save_settings(files::FileSystem& fs, std::string_view file, const Settings& s) {
    const auto old = fs.read_text(file);
    return fs.write_text(file, old ? format_settings(s, *old) : format_settings(s));
}

Settings load_or_create_settings(files::FileSystem& fs, LegacySource& legacy, Diagnostics* diag) {
    return load_or_create_settings(fs, kSettingsFile, legacy, diag);
}

Settings load_or_create_settings(files::FileSystem& fs, std::string_view file, LegacySource& legacy,
                                 Diagnostics* diag) {
    if (fs.exists(file)) {
        auto r = load_settings(fs, file, diag);
        if (r) return r.take();
        add(diag, "settings.unusable", r.error() + ", Vorgaben (Datei bleibt unverändert)");
        return Settings{};
    }
    // Erster Start: einmal die Altwerte, dann sofort die eigene Datei.
    // ABWEICHUNG: Das Original schreibt fehlende oder ungültige Optionen mit Standardwerten in die Registry zurück
    // (options_read 0x402f90 -> options_registry_save_402f70); die Engine schreibt nur restta.ini (Entscheidung 13.4).
    Settings s;
    const LegacyValues v = legacy.read();
    if (v.empty()) {
        add(diag, "legacy.none", "keine Werte des Originals gefunden, Vorgaben");
    } else {
        apply_legacy(s, v, diag);
        if (s.display.fullscreen) s.display.mode = ScreenMode::Fullscreen;  // "Full Screen" des Originals (13.44)
    }
    if (!save_settings(fs, file, s)) add(diag, "settings.write", std::string(file) + " nicht geschrieben");
    return s;
}

// Ort der Datei

namespace {

bool is_sep(char c) {
    return c == '/' || c == '\\';
}

std::string with_sep(std::string dir) {
    if (!dir.empty() && !is_sep(dir.back())) dir += platform::kPathSep;
    return dir;
}

}  // namespace

const char* settings_place_name(SettingsPlace p) {
    switch (p) {
        case SettingsPlace::CommandLine:
            return "Startschalter --settings";
        case SettingsPlace::GameDir:
            return "Spielordner";
        case SettingsPlace::UserDir:
            return "Benutzerordner";
    }
    return "?";
}

SettingsLocation choose_settings_location(const std::string& game_dir, const std::string& user_dir,
                                          std::string_view override_path, const WritableCheck& writable) {
    SettingsLocation loc;
    if (!override_path.empty()) {
        // Ordner und Name am letzten Trenner; ohne Trenner relativ zum Arbeitsverzeichnis.
        size_t cut = override_path.size();
        while (cut > 0 && !is_sep(override_path[cut - 1])) --cut;
        loc.place = SettingsPlace::CommandLine;
        loc.dir = cut == 0 ? std::string("./") : std::string(override_path.substr(0, cut));
        loc.file = std::string(override_path.substr(cut));
        if (loc.file.empty()) loc.file = kSettingsFile;  // nur ein Ordner angegeben
        return loc;
    }
    loc.file = kSettingsFile;
    loc.dir = with_sep(game_dir);
    loc.place = SettingsPlace::GameDir;
    // Vorhandene Datei im Spielordner gilt, auch wenn er schreibgeschützt ist (lesen genügt, geschrieben wird sie
    // nur beim ersten Start).
    if (files::FileSystem(game_dir).exists(kSettingsFile)) return loc;
    if (writable && writable(game_dir)) return loc;
    if (user_dir.empty()) return loc;  // kein Benutzerordner: Schreiben scheitert mit Diagnose
    loc.dir = with_sep(user_dir);
    loc.place = SettingsPlace::UserDir;
    return loc;
}

bool dir_writable(const std::string& dir) {
    if (platform::path_kind(dir) != platform::PathKind::Dir) return false;
    files::FileSystem fs(dir);
    if (!fs.write_text(kWriteProbeFile, "restta")) return false;
    const auto native = fs.find(kWriteProbeFile);
    if (native) platform::remove_file(*native);
    return true;
}

Settings load_or_create_settings_at(const SettingsLocation& loc, LegacySource& legacy, Diagnostics* diag) {
    // Ordner anlegen (Benutzerordner beim ersten Start, Ordner von --settings); scheitert es, meldet das Schreiben.
    if (platform::path_kind(loc.dir) == platform::PathKind::None) platform::make_dir(loc.dir);
    files::FileSystem fs(loc.dir);
    return load_or_create_settings(fs, loc.file, legacy, diag);
}

}  // namespace restta::config
