// Startschalter (app/command_line.h).
#include "app/command_line.h"

#include "app/sweep.h"
#include "core/files.h"
#include "core/text.h"
#include "data/scan.h"
#include "render/display.h"

#include <algorithm>
#include <cstdint>

namespace restta::app {

namespace {

// Zahl hinter einem Originalschalter wie sscanf("<name> %d") im Original: %d auf das nächste Argument.
// Nur wenn sie passt, wird das Argument verbraucht.
bool next_original_int(std::span<const std::string_view> args, size_t& i, int& out) {
    if (i + 1 >= args.size()) return false;
    int32_t v = 0;
    data::Scanner s(args[i + 1]);
    s.i32(v);
    if (s.fields() != 1) return false;
    out = v;
    ++i;
    return true;
}

// Zahl hinter einem eigenen Schalter: ganzes Argument, nicht negativ.
bool next_own_int(std::span<const std::string_view> args, size_t& i, int& out, CommandLine& cl) {
    const std::string_view name = args[i];
    if (i + 1 >= args.size()) {
        cl.warnings.push_back("Startschalter " + std::string(name) + " ohne Wert");
        return false;
    }
    int32_t v = 0;
    if (!text::parse_int(args[i + 1], v) || v < 0) {
        cl.warnings.push_back("Startschalter " + std::string(name) +
                              ": kein gültiger Wert: " + std::string(args[i + 1]));
        ++i;  // der Wert gehört zum Schalter, auch wenn er nicht passt
        return false;
    }
    out = v;
    ++i;
    return true;
}

// Ganze Zahl eines Felds (getrimmt) mit Untergrenze.
bool field_int(std::string_view f, int lo, int& out) {
    int32_t v = 0;
    if (!text::parse_int(f, v) || v < lo) return false;
    out = v;
    return true;
}

// Wert eines Testschalters: das nächste Argument, sonst Warnung.
std::optional<std::string_view> next_value(std::span<const std::string_view> args, size_t& i, CommandLine& cl) {
    if (i + 1 >= args.size()) {
        cl.warnings.push_back("Startschalter " + std::string(args[i]) + " ohne Wert");
        return std::nullopt;
    }
    return args[++i];
}

// Beginnt wie eine Zahl: Ziffer, oder Vorzeichen und Ziffer (Wert für --sweep, sonst bleibt das Argument stehen).
bool looks_numeric(std::string_view s) {
    const auto digit = [](char c) { return c >= '0' && c <= '9'; };
    if (s.empty()) return false;
    if (digit(s[0])) return true;
    return (s[0] == '-' || s[0] == '+') && s.size() > 1 && digit(s[1]);
}

void bad_value(CommandLine& cl, std::string_view name, std::string_view value, const char* form) {
    cl.warnings.push_back("Startschalter " + std::string(name) + ": kein gültiger Wert: " + std::string(value) +
                          " (erwartet " + form + ")");
}

void parse_click(CommandLine& cl, std::string_view name, std::string_view value) {
    const std::vector<std::string_view> f = text::split(value, ',');
    ScriptedClick c;
    if (f.size() != 3 || !field_int(f[0], 0, c.x) || !field_int(f[1], 0, c.y) || !field_int(f[2], 1, c.frame))
        return bad_value(cl, name, value, "X,Y,BILD");
    cl.clicks.push_back(c);
}

void parse_key(CommandLine& cl, std::string_view name, std::string_view value) {
    const std::vector<std::string_view> f = text::split(value, ',');
    ScriptedKey k;
    if ((f.size() != 2 && f.size() != 3) || !field_int(f[1], 1, k.frame) ||
        (f.size() == 3 && !field_int(f[2], 1, k.hold)))
        return bad_value(cl, name, value, "NAME,BILD[,BILDER]");
    const auto key = key_from_name(text::trim(f[0]));
    if (!key) return bad_value(cl, name, value, "bekannter Tastenname,BILD[,BILDER]");
    k.key = *key;
    cl.keys.push_back(k);
}

void parse_shots(CommandLine& cl, std::string_view name, std::string_view value) {
    std::vector<int> frames;
    for (const std::string_view f : text::split(value, ',')) {
        int n = 0;
        if (!field_int(f, 1, n)) return bad_value(cl, name, value, "BILD[,BILD...]");
        frames.push_back(n);
    }
    cl.shots.insert(cl.shots.end(), frames.begin(), frames.end());
    std::sort(cl.shots.begin(), cl.shots.end());
    cl.shots.erase(std::unique(cl.shots.begin(), cl.shots.end()), cl.shots.end());
}

void parse_shot_ticks(CommandLine& cl, std::string_view name, std::string_view value) {
    std::vector<int> ticks;
    for (const std::string_view f : text::split(value, ',')) {
        int n = 0;
        if (!field_int(f, 1, n)) return bad_value(cl, name, value, "TICK[,TICK...]");
        ticks.push_back(n);
    }
    cl.shot_ticks.insert(cl.shot_ticks.end(), ticks.begin(), ticks.end());
    std::sort(cl.shot_ticks.begin(), cl.shot_ticks.end());
    cl.shot_ticks.erase(std::unique(cl.shot_ticks.begin(), cl.shot_ticks.end()), cl.shot_ticks.end());
}

// 0|1 hinter einem eigenen Schalter.
void parse_flag(CommandLine& cl, std::string_view name, std::string_view value, std::optional<bool>& out) {
    if (value == "0")
        out = false;
    else if (value == "1")
        out = true;
    else
        bad_value(cl, name, value, "0 oder 1");
}

void parse_mode(CommandLine& cl, std::string_view name, std::string_view value) {
    if (files::iequals(value, "window"))
        cl.mode = config::ScreenMode::Window;
    else if (files::iequals(value, "borderless"))
        cl.mode = config::ScreenMode::Borderless;
    else if (files::iequals(value, "fullscreen"))
        cl.mode = config::ScreenMode::Fullscreen;
    else
        bad_value(cl, name, value, "window, borderless oder fullscreen");
}

void parse_borders(CommandLine& cl, std::string_view name, std::string_view value) {
    if (files::iequals(value, "blur"))
        cl.borders = config::BorderStyle::Blur;
    else if (files::iequals(value, "black"))
        cl.borders = config::BorderStyle::Black;
    else
        bad_value(cl, name, value, "blur oder black");
}

void parse_res(CommandLine& cl, std::string_view name, std::string_view value) {
    const size_t x = value.find_first_of("xX");
    int w = 0, h = 0;
    if (x == std::string_view::npos || !field_int(value.substr(0, x), config::kMinWidth, w) ||
        !field_int(value.substr(x + 1), config::kMinHeight, h) || w > config::kMaxSide || h > config::kMaxSide)
        return bad_value(cl, name, value, "BxH ab 640x480");
    cl.res_width = w;
    cl.res_height = h;
}

// "showcase", "showcase-window" ... aus "-showcase..." oder "--showcase..." (showcase.ps1 schickt je nach Eintrag eines
// von beiden); leer, wenn das Argument kein Schalter des Schaufensters ist.
std::string_view showcase_switch(std::string_view a) {
    if (!a.starts_with("-")) return {};
    const std::string_view name = a.starts_with("--") ? a.substr(2) : a.substr(1);
    if (name == "showcase" || name == "showcase-window" || name == "showcase-speed" || name == "showcase-sound" ||
        name == "showcase-hold" || name == "showcase-record" || name == "showcase-nomusic" ||
        name == "showcase-tempo" || name == "showcase-classicview")
        return name;
    return {};
}

bool autopilot_seed_switch(std::string_view a) {
    return a == "-autopilot-seed" || a == "--autopilot-seed";
}

// Target of -autopilot-from and -autopilot-to (with one or two dashes), nullptr for any other argument.
std::string* autopilot_section_switch(CommandLine& cl, std::string_view a) {
    if (a.starts_with("--")) a.remove_prefix(1);
    if (a == "-autopilot-from") return &cl.autopilot_from;
    if (a == "-autopilot-to") return &cl.autopilot_to;
    return nullptr;
}

// Zahl von 0 bis 4294967295 hinter --seed und -autopilot-seed.
void parse_seed_value(CommandLine& cl, std::span<const std::string_view> args, size_t& i,
                      std::optional<uint32_t>& target) {
    const std::string_view a = args[i];
    const auto s = next_value(args, i, cl);
    if (!s) return;
    uint32_t seed_value = 0;
    if (text::parse_u32(*s, seed_value))
        target = seed_value;
    else
        bad_value(cl, a, *s, "Zahl von 0 bis 4294967295");
}

// -autopilot-seed N (auch --autopilot-seed; Handbuch 30, docs/autopilot.md Abschnitt 10): Saat des Zufalls für einen
// Lauf des Autopiloten, N von 0 bis 4294967295. Sie wirkt wie --seed (jeder Einsatz, neue Züge); ist --seed auch da,
// gilt --seed (Warnung bei verschiedenen Werten). Im Hilfenzähler zählt sie als fester Seed ("-autopilot-seed N").
void apply_autopilot_seed(CommandLine& cl) {
    if (!cl.autopilot_seed) return;
    if (!cl.seed) {
        cl.seed = cl.autopilot_seed;
    } else if (*cl.seed != *cl.autopilot_seed) {
        cl.warnings.push_back("-autopilot-seed " + std::to_string(*cl.autopilot_seed) + " wird von --seed " +
                              std::to_string(*cl.seed) + " überstimmt");
    }
}

// -showcase-record: Aufnahme heißt unsichtbar, ein Bild je Tick und 1920x1080 (YouTube), wenn --res nichts sagt.
void apply_record_video(CommandLine& cl) {
    if (cl.record_video_path.empty()) return;
    cl.headless = true;
    if (!cl.res_width) {
        cl.res_width = 1920;
        cl.res_height = 1080;
    }
}

// -showcase-tempo N: 1 to 8 logic ticks per video frame.
void parse_record_tempo(CommandLine& cl, std::span<const std::string_view> args, size_t& i) {
    const std::string_view a = args[i];
    const auto s = next_value(args, i, cl);
    if (!s) return;
    double v = 0;
    if (text::parse_double(*s, v) && v >= 1.0 && v <= 8.0)
        cl.record_tempo = v;
    else
        bad_value(cl, a, *s, "1 bis 8");
}

void parse_showcase_switch(CommandLine& cl, std::span<const std::string_view> args, size_t& i) {
    const std::string_view a = args[i];
    const std::string_view name = showcase_switch(a);
    if (name == "showcase") {
        cl.showcase = true;
    } else if (name == "showcase-sound") {
        cl.showcase_sound = true;
    } else if (name == "showcase-hold") {
        cl.showcase_hold = true;
    } else if (name == "showcase-nomusic") {
        cl.no_music = true;
        cl.no_movies = true;  // the movies have their music baked into the sound track
    } else if (name == "showcase-classicview") {
        cl.classic_view = true;
    } else if (name == "showcase-tempo") {
        parse_record_tempo(cl, args, i);
    } else if (name == "showcase-record") {
        if (const auto s = next_value(args, i, cl)) cl.record_video_path = std::string(*s);
    } else if (name == "showcase-window") {
        if (const auto s = next_value(args, i, cl)) {
            cl.showcase_window = parse_showcase_window(*s);
            if (!cl.showcase_window) bad_value(cl, a, *s, "x,y,b,h mit b und h ab 1 (Außenmaß in Pixeln)");
        }
    } else {  // showcase-speed
        if (const auto s = next_value(args, i, cl)) {
            if (const auto v = parse_showcase_speed(*s))
                cl.showcase_speed = *v;
            else
                bad_value(cl, a, *s, "1 bis 128 oder max");
        }
    }
}

// Schalter ohne Wert, die ein bool setzen (Originalschalter aus game_winmain 0x401b10 und eigene).
struct FlagSwitch {
    std::string_view name;
    bool CommandLine::* flag;
};
constexpr FlagSwitch kFlagSwitches[] = {
    {"soundsoftwareonly", &CommandLine::sound_software_only},
    {"nonexclusive", &CommandLine::nonexclusive},
    {"nomovies", &CommandLine::no_movies},
    {"debuglog", &CommandLine::debug_log},
    {"cbugeye", &CommandLine::cbugeye},
    {"--nomods", &CommandLine::no_mods},
    {"--fullscreen", &CommandLine::fullscreen},
    {"-skipintro", &CommandLine::no_movies},
    {"--skipintro", &CommandLine::no_movies},
    {"--background", &CommandLine::background},
    {"--tone", &CommandLine::tone},
    {"--nosound", &CommandLine::no_sound},
    {"--novsync", &CommandLine::no_vsync},
    {"--debug", &CommandLine::debug},
    {"--headless", &CommandLine::headless},
    {"--dev", &CommandLine::dev},
};

// Schalter mit Text als Wert (Pfad oder Name), der unverändert übernommen wird.
struct TextSwitch {
    std::string_view name;
    std::string CommandLine::* text;
};
constexpr TextSwitch kTextSwitches[] = {
    {"--mods", &CommandLine::mods_dir},
    {"--settings", &CommandLine::settings_path},
    {"--script", &CommandLine::script_path},
    {"--log", &CommandLine::log_path},
    {"--debug-dir", &CommandLine::debug_dir},
    // Prüfung gegen die Leveltabelle erst im Startablauf (resolve_mission), damit ein falscher Name den Start mit
    // Exit-Code ungleich 0 beendet statt nur als Warnung durchzugehen.
    {"--mission", &CommandLine::mission},
    {"--record", &CommandLine::record_path},
    {"--replay", &CommandLine::replay_path},
    {"--platoon", &CommandLine::platoon_path},
};

// Schalter mit Wert, den eine eigene Funktion liest (Warnung bei falschem Wert).
using ValueParser = void (*)(CommandLine& cl, std::string_view name, std::string_view value);
struct ValueSwitch {
    std::string_view name;
    ValueParser parse;
};
constexpr ValueSwitch kValueSwitches[] = {
    {"--click", parse_click}, {"--key", parse_key},         {"--shot", parse_shots},           {"--mode", parse_mode},
    {"--res", parse_res},     {"--borders", parse_borders}, {"--shot-tick", parse_shot_ticks},
};

// Schalter mit 0|1 als Wert.
struct OnOffSwitch {
    std::string_view name;
    std::optional<bool> CommandLine::* flag;
};
constexpr OnOffSwitch kOnOffSwitches[] = {
    {"--integer", &CommandLine::integer_scale},
    {"--mousecapture", &CommandLine::mouse_capture},
};

bool parse_flag_switch(CommandLine& cl, std::string_view a) {
    for (const FlagSwitch& s : kFlagSwitches) {
        if (a != s.name) continue;
        cl.*s.flag = true;
        return true;
    }
    return false;
}

bool parse_value_switch(CommandLine& cl, std::span<const std::string_view> args, size_t& i) {
    const std::string_view a = args[i];
    for (const TextSwitch& t : kTextSwitches) {
        if (a != t.name) continue;
        if (const auto s = next_value(args, i, cl)) cl.*t.text = std::string(*s);
        return true;
    }
    for (const ValueSwitch& v : kValueSwitches) {
        if (a != v.name) continue;
        if (const auto s = next_value(args, i, cl)) v.parse(cl, a, *s);
        return true;
    }
    for (const OnOffSwitch& o : kOnOffSwitches) {
        if (a != o.name) continue;
        if (const auto s = next_value(args, i, cl)) parse_flag(cl, a, *s, cl.*o.flag);
        return true;
    }
    return false;
}

// Originalschalter mit Zahl (sscanf "<name> %d").
bool parse_original_number(CommandLine& cl, std::span<const std::string_view> args, size_t& i) {
    const std::string_view a = args[i];
    int v = 0;
    if (a == "sound") {
        // ORIGINAL: ohne Zahl bleibt der Ton an (sscanf scheitert, die Vorgabe 1 bleibt).
        if (next_original_int(args, i, v)) cl.sound = v != 0;
    } else if (a == "sounddevice") {
        cl.sound_device = next_original_int(args, i, v) ? v : 0;
    } else if (a == "soundsetlatency") {
        cl.sound_latency = next_original_int(args, i, v) ? v : 0;
    } else {
        return false;
    }
    return true;
}

// Eigene Schalter mit ganzer Zahl ab 0.
bool parse_own_number(CommandLine& cl, std::span<const std::string_view> args, size_t& i) {
    const std::string_view a = args[i];
    int v = 0;
    if (a == "--frames") {
        if (next_own_int(args, i, v, cl)) cl.frames = v;
    } else if (a == "--ticks") {
        if (next_own_int(args, i, v, cl)) cl.ticks = v;
    } else if (a == "--speed") {
        if (next_own_int(args, i, v, cl)) cl.speed = v;
    } else {
        return false;
    }
    return true;
}

void parse_data_switch(CommandLine& cl, std::span<const std::string_view> args, size_t& i) {
    if (i + 1 < args.size())
        cl.data_dir = std::string(args[++i]);
    else
        cl.warnings.push_back("Startschalter --data ohne Ordner");
}

// Zahl optional (Kopf von app/command_line.h): nur ein Argument, das wie eine Zahl beginnt, gehört dazu.
void parse_sweep_switch(CommandLine& cl, std::span<const std::string_view> args, size_t& i) {
    const std::string_view a = args[i];
    cl.sweep = kDefaultSweepTicks;
    if (i + 1 >= args.size() || !looks_numeric(args[i + 1])) return;
    const std::string_view s = args[++i];
    int32_t n = 0;
    if (text::parse_int(s, n) && n >= 1)
        cl.sweep = n;
    else
        bad_value(cl, a, s, "Ticks je Einsatz ab 1, es gilt die Vorgabe 300");
}

// Schalter mit eigenem Ablauf: --data, --seed, --sweep, Autopilot und Schaufenster.
bool parse_special_switch(CommandLine& cl, std::span<const std::string_view> args, size_t& i) {
    const std::string_view a = args[i];
    if (a == "--data") {
        parse_data_switch(cl, args, i);
    } else if (a == "--seed") {
        parse_seed_value(cl, args, i, cl.seed);
    } else if (a == "--sweep") {
        parse_sweep_switch(cl, args, i);
    } else if (autopilot_seed_switch(a)) {
        parse_seed_value(cl, args, i, cl.autopilot_seed);
    } else if (std::string* section = autopilot_section_switch(cl, a)) {
        if (const auto s = next_value(args, i, cl)) *section = std::string(*s);
    } else if (!showcase_switch(a).empty()) {
        parse_showcase_switch(cl, args, i);
    } else {
        return false;
    }
    return true;
}

// Ein Schalter ab args[i]; i steht danach auf dem letzten verbrauchten Argument. false: unbekanntes Argument.
// Die Namen sind eindeutig; Autopilot und Schaufenster (Muster statt fester Namen) kommen zuletzt.
bool parse_switch(CommandLine& cl, std::span<const std::string_view> args, size_t& i) {
    return parse_flag_switch(cl, args[i]) || parse_original_number(cl, args, i) || parse_own_number(cl, args, i) ||
           parse_value_switch(cl, args, i) || parse_special_switch(cl, args, i);
}

}  // namespace

CommandLine parse_command_line(std::span<const std::string_view> args) {
    CommandLine cl;
    for (size_t i = 0; i < args.size(); ++i) {
        if (!parse_switch(cl, args, i)) cl.warnings.push_back("Unbekanntes Argument: " + std::string(args[i]));
    }
    apply_autopilot_seed(cl);
    apply_record_video(cl);
    return cl;
}

CommandLine parse_command_line(int argc, const char* const* argv) {
    std::vector<std::string_view> args;
    for (int i = 1; i < argc; ++i) args.emplace_back(argv[i] ? argv[i] : "");
    return parse_command_line(std::span<const std::string_view>(args));
}

std::vector<platform::Event> scripted_events(const CommandLine& cl, uint64_t frame, const render::Display& display) {
    using platform::Event;
    using platform::EventType;
    std::vector<Event> out;
    const auto window_point = [&](int x, int y, Event& e) {
        const input::Point p = logical_to_window(display, x, y);
        e.x = p.x;
        e.y = p.y;
    };
    // Erst das Loslassen aus dem vorigen Bild, dann die neuen Drücke.
    for (const ScriptedClick& c : cl.clicks) {
        if (static_cast<uint64_t>(c.frame) + 1 != frame) continue;
        Event up;
        up.type = EventType::MouseUp;
        up.button = platform::MouseLeft;
        window_point(c.x, c.y, up);
        out.push_back(up);
    }
    for (const ScriptedKey& k : cl.keys) {
        if (static_cast<uint64_t>(k.frame) + static_cast<uint64_t>(k.hold) != frame) continue;
        Event up;
        up.type = EventType::KeyUp;
        up.key = k.key;
        out.push_back(up);
    }
    for (const ScriptedClick& c : cl.clicks) {
        if (static_cast<uint64_t>(c.frame) != frame) continue;
        Event move;
        move.type = EventType::MouseMove;
        window_point(c.x, c.y, move);
        out.push_back(move);
        Event down = move;
        down.type = EventType::MouseDown;
        down.button = platform::MouseLeft;
        out.push_back(down);
    }
    for (const ScriptedKey& k : cl.keys) {
        if (static_cast<uint64_t>(k.frame) != frame) continue;
        Event down;
        down.type = EventType::KeyDown;
        down.key = k.key;
        out.push_back(down);
    }
    return out;
}

input::Point logical_to_window(const render::Display& display, int x, int y) {
    // Erstes Fensterpixel im Briefkasten, das input::window_to_game (durch die Pixelmitte, abgeschnitten) auf den
    // logischen Pixel v abbildet: ceil(v * Größe / logisch - 0,5), ganzzahlig gerechnet.
    const render::DisplayRect r = display.viewport();
    const auto edge = [](int v, int size, int logical) {
        if (logical < 1) return 0;
        return static_cast<int>((2 * static_cast<int64_t>(v) * size + logical - 1) /
                                (2 * static_cast<int64_t>(logical)));
    };
    return {r.x + edge(x, r.width, display.logical_width()), r.y + edge(y, r.height, display.logical_height())};
}

bool wants_shot(const CommandLine& cl, uint64_t frame) {
    return std::find(cl.shots.begin(), cl.shots.end(), static_cast<int>(frame)) != cl.shots.end();
}

int last_scripted_frame(const CommandLine& cl) {
    int last = 0;
    for (const ScriptedClick& c : cl.clicks) last = std::max(last, c.frame + 1);
    for (const ScriptedKey& k : cl.keys) last = std::max(last, k.frame + k.hold);
    for (const int s : cl.shots) last = std::max(last, s);
    return last;
}

Result<MissionChoice> resolve_mission(std::string_view name, std::span<const mission::LevelEntry> levels,
                                      std::span<const std::string_view> training) {
    const std::string_view n = text::trim(name);
    if (n.empty()) return Error{"--mission ohne Namen"};
    MissionChoice c;
    c.level = mission::level_by_name(levels, n);
    if (!c.level) {
        std::string known;
        for (const mission::LevelEntry& e : levels) {
            if (!known.empty()) known += ", ";
            known += std::string(e.name);
        }
        return Error{"--mission: unbekannter Einsatz " + std::string(n) +
                     " (bekannt: " + (known.empty() ? std::string("keiner") : known) + ")"};
    }
    // Training ist, was die Trainingsauswahl 0x31 anbietet (Levelnamen der Knöpfe TR_1 bis TR_4, 0x58bf4c).
    for (const std::string_view t : training)
        if (files::iequals(t, c.level->name)) c.training = true;
    return c;
}

Status check_sweep(const CommandLine& cl) {
    if (cl.sweep <= 0) return Ok{};
    if (!cl.mission.empty())
        return Error{"--sweep und --mission " + cl.mission +
                     " schließen sich aus (--sweep läuft alle Einsätze der Leveltabelle ab dem ersten)"};
    return Ok{};
}

Status check_showcase(const CommandLine& cl) {
    if (cl.showcase && cl.headless)
        return Error{"-showcase und --headless schließen sich aus (kopflos hat kein Fenster zum Zusehen)"};
    return Ok{};
}

std::vector<std::string> showcase_orphans(const CommandLine& cl) {
    std::vector<std::string> out;
    if (cl.showcase) return out;
    if (cl.showcase_window) out.push_back("-showcase-window ohne -showcase: ohne Wirkung");
    if (cl.showcase_speed != 1) out.push_back("-showcase-speed ohne -showcase: ohne Wirkung");
    if (cl.showcase_sound) out.push_back("-showcase-sound ohne -showcase: ohne Wirkung");
    if (cl.showcase_hold) out.push_back("-showcase-hold ohne -showcase: ohne Wirkung");
    return out;
}

SeedChoice mission_seed(const CommandLine& cl, std::time_t now) {
    SeedChoice s;
    if (cl.seed) {
        s.seed = *cl.seed;
        s.from_command_line = true;
    } else {
        // srand(time(NULL)): srand nimmt unsigned int, time_t wird abgeschnitten.
        s.seed = static_cast<uint32_t>(static_cast<uint64_t>(now) & 0xffffffffu);
    }
    return s;
}

bool wants_shot_tick(const CommandLine& cl, uint64_t tick) {
    return tick <= 0x7fffffffu &&
           std::binary_search(cl.shot_ticks.begin(), cl.shot_ticks.end(), static_cast<int>(tick));
}

}  // namespace restta::app
