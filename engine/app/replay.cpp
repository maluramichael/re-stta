// Aufzeichnung und Wiederholung der Eingabe (Kopf und Dateiformat in replay.h).
#include "app/replay.h"

#include "core/files.h"
#include "core/log.h"
#include "core/text.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <initializer_list>
#include <utility>

namespace restta::app {

namespace {

constexpr std::string_view kMagic = "restta-input";
constexpr int kVersion = 1;
// Die logische Uhr rechnet die Taktlänge als Differenz zweier Zeiten, sie schwankt in den letzten Bits.
constexpr double kDtNoise = 1e-9;

using Frame = input::InputFrameData;
using KeySet = std::array<bool, 256>;

// Schreiben

template <typename T>
void append_number(std::string& out, T value, int base = 10) {
    char buf[32];
    const auto r = std::to_chars(buf, buf + sizeof buf, value, base);
    out.append(buf, r.ptr);
}

void append_double(std::string& out, double value) {
    char buf[40];
    const auto r = std::to_chars(buf, buf + sizeof buf, value);  // kürzeste Form mit demselben double
    out.append(buf, r.ptr);
}

void field(std::string& out, std::string_view name) {
    out += ' ';
    out += name;
    out += '=';
}

void int_field(std::string& out, std::string_view name, int value) {
    field(out, name);
    append_number(out, value);
}

void int_list(std::string& out, std::string_view name, std::initializer_list<int> values) {
    field(out, name);
    bool first = true;
    for (const int v : values) {
        if (!first) out += ',';
        first = false;
        append_number(out, v);
    }
}

void set_field(std::string& out, std::string_view name, const KeySet& keys) {
    field(out, name);
    bool first = true;
    for (size_t i = 0; i < keys.size(); ++i) {
        if (!keys[i]) continue;
        if (!first) out += ',';
        first = false;
        append_number(out, static_cast<unsigned>(i), 16);
    }
    if (first) out += '-';
}

// Tastenfelder von now, die von base abweichen.
void append_key_changes(std::string& out, const Frame& base, const Frame& now) {
    if (now.down != base.down) set_field(out, "down", now.down);
    if (now.pressed != base.pressed) set_field(out, "pressed", now.pressed);
    if (now.released != base.released) set_field(out, "released", now.released);
    if (now.presses != base.presses) {
        field(out, "keys");
        if (now.presses.empty()) out += '-';
        for (size_t i = 0; i < now.presses.size(); ++i) {
            if (i) out += ',';
            append_number(out, static_cast<unsigned>(input::key_index(now.presses[i])), 16);
        }
    }
    if (now.mods != base.mods) int_field(out, "mods", now.mods);
}

// Mausfelder von now, die von base abweichen.
void append_mouse_changes(std::string& out, const input::MouseFrame& b, const input::MouseFrame& m) {
    if (m.x != b.x || m.y != b.y) int_list(out, "pos", {m.x, m.y});
    if (m.dx != b.dx || m.dy != b.dy) int_list(out, "move", {m.dx, m.dy});
    if (m.wheel != b.wheel) int_field(out, "wheel", m.wheel);
    if (m.buttons != b.buttons) int_field(out, "mb", m.buttons);
    if (m.pressed != b.pressed) int_field(out, "mbp", m.pressed);
    if (m.released != b.released) int_field(out, "mbr", m.released);
}

// Übrige Felder (Text, Taktlänge, Fläche, Schalter) von now, die von base abweichen.
void append_state_changes(std::string& out, const Frame& base, const Frame& now) {
    if (now.text != base.text) {
        field(out, "text");
        if (now.text.empty()) out += '-';
        for (const char c : now.text) {
            const unsigned u = static_cast<unsigned char>(c);
            if (u < 0x10) out += '0';
            append_number(out, u, 16);
        }
    }
    if (now.dt != base.dt) {
        field(out, "dt");
        append_double(out, now.dt);
    }
    const input::Rect& a = now.area;
    const input::Rect& o = base.area;
    if (a.x != o.x || a.y != o.y || a.w != o.w || a.h != o.h) int_list(out, "area", {a.x, a.y, a.w, a.h});
    if (now.yz_swapped != base.yz_swapped) int_field(out, "yz", now.yz_swapped ? 1 : 0);
    if (now.focus_lost != base.focus_lost) int_field(out, "lost", now.focus_lost ? 1 : 0);
    if (now.focused != base.focused) int_field(out, "focus", now.focused ? 1 : 0);
}

// Alle Felder von now, die von base abweichen.
void append_changes(std::string& out, const Frame& base, const Frame& now) {
    append_key_changes(out, base, now);
    append_mouse_changes(out, base.mouse, now.mouse);
    append_state_changes(out, base, now);
}

// Lesen

template <typename T>
bool parse_unsigned(std::string_view s, T& out, int base = 10) {
    T v{};
    const auto r = std::from_chars(s.data(), s.data() + s.size(), v, base);
    if (s.empty() || r.ec != std::errc() || r.ptr != s.data() + s.size()) return false;
    out = v;
    return true;
}

bool parse_byte(std::string_view s, uint8_t& out, int base = 10) {
    unsigned v = 0;
    if (!parse_unsigned(s, v, base) || v > 0xff) return false;
    out = static_cast<uint8_t>(v);
    return true;
}

bool parse_bool(std::string_view s, bool& out) {
    if (s != "0" && s != "1") return false;
    out = s == "1";
    return true;
}

// Genau count ganze Zahlen mit Komma.
bool parse_ints(std::string_view s, int* out, size_t count) {
    const std::vector<std::string_view> f = text::split(s, ',');
    if (f.size() != count) return false;
    for (size_t i = 0; i < count; ++i)
        if (!text::parse_int(f[i], out[i])) return false;
    return true;
}

bool parse_keys(std::string_view s, std::vector<input::Key>& out) {
    out.clear();
    if (s == "-") return true;
    for (const std::string_view f : text::split(s, ',')) {
        uint8_t code = 0;
        if (!parse_byte(f, code, 16)) return false;
        out.push_back(static_cast<input::Key>(code));
    }
    return true;
}

bool parse_set(std::string_view s, KeySet& out) {
    std::vector<input::Key> keys;
    if (!parse_keys(s, keys)) return false;
    out.fill(false);
    for (const input::Key k : keys) out[input::key_index(k)] = true;
    return true;
}

bool parse_text_bytes(std::string_view s, std::string& out) {
    out.clear();
    if (s == "-") return true;
    if (s.size() % 2 != 0) return false;
    for (size_t i = 0; i < s.size(); i += 2) {
        uint8_t b = 0;
        if (!parse_byte(s.substr(i, 2), b, 16)) return false;
        out.push_back(static_cast<char>(b));
    }
    return true;
}

// Felder der Tasten; nullopt: kein Tastenfeld.
std::optional<bool> apply_key_field(std::string_view name, std::string_view value, Frame& frame) {
    if (name == "down") return parse_set(value, frame.down);
    if (name == "pressed") return parse_set(value, frame.pressed);
    if (name == "released") return parse_set(value, frame.released);
    if (name == "keys") return parse_keys(value, frame.presses);
    if (name == "mods") return parse_byte(value, frame.mods);
    return std::nullopt;
}

// Felder der Maus; nullopt: kein Mausfeld.
std::optional<bool> apply_mouse_field(std::string_view name, std::string_view value, input::MouseFrame& m) {
    int v[2] = {};
    if (name == "pos") {
        if (!parse_ints(value, v, 2)) return false;
        m.x = v[0];
        m.y = v[1];
        return true;
    }
    if (name == "move") {
        if (!parse_ints(value, v, 2)) return false;
        m.dx = v[0];
        m.dy = v[1];
        return true;
    }
    if (name == "wheel") return text::parse_int(value, m.wheel);
    if (name == "mb") return parse_byte(value, m.buttons);
    if (name == "mbp") return parse_byte(value, m.pressed);
    if (name == "mbr") return parse_byte(value, m.released);
    return std::nullopt;
}

// Übrige Felder; false auch bei unbekanntem Namen.
bool apply_state_field(std::string_view name, std::string_view value, Frame& frame) {
    if (name == "text") return parse_text_bytes(value, frame.text);
    if (name == "dt") {
        double dt = 0;
        if (!text::parse_double(value, dt) || !std::isfinite(dt) || dt < 0) return false;
        frame.dt = dt;
        return true;
    }
    if (name == "area") {
        int v[4] = {};
        if (!parse_ints(value, v, 4) || v[2] < 1 || v[3] < 1) return false;
        frame.area = input::Rect{v[0], v[1], v[2], v[3]};
        return true;
    }
    if (name == "yz") return parse_bool(value, frame.yz_swapped);
    if (name == "lost") return parse_bool(value, frame.focus_lost);
    if (name == "focus") return parse_bool(value, frame.focused);
    return false;
}

// Ein Feld name=wert in frame eintragen; false bei unbekanntem Namen oder kaputtem Wert.
bool apply_field(std::string_view name, std::string_view value, Frame& frame) {
    if (const std::optional<bool> r = apply_key_field(name, value, frame)) return *r;
    if (const std::optional<bool> r = apply_mouse_field(name, value, frame.mouse)) return *r;
    return apply_state_field(name, value, frame);
}

// Wörter einer Zeile bis zum Kommentar.
std::vector<std::string_view> words_of(std::string_view line) {
    std::vector<std::string_view> words = text::split_ws(line);
    for (size_t i = 0; i < words.size(); ++i) {
        if (words[i].front() != '#') continue;
        words.resize(i);
        break;
    }
    return words;
}

Error line_error(int line, const std::string& what) {
    return Error{"Eingabeaufzeichnung, Zeile " + std::to_string(line) + ": " + what};
}

// Kopfzeilen nach der Kennung, als Bits für "genau einmal".
enum HeaderBit : unsigned { kLevel = 1, kSeed = 2, kTraining = 4, kPlatoon = 8, kArea = 16, kEnd = 32, kAll = 63 };

unsigned header_bit(std::string_view key) {
    if (key == "level") return kLevel;
    if (key == "seed") return kSeed;
    if (key == "training") return kTraining;
    if (key == "platoon") return kPlatoon;
    if (key == "area") return kArea;
    if (key == "end") return kEnd;
    return 0;
}

bool is_sep(char c) {
    return c == '/' || c == '\\';
}

std::string with_sep(std::string dir) {
    if (!dir.empty() && !is_sep(dir.back())) dir += '/';
    return dir;
}

// "lauf.rinp" -> "lauf-2.rinp" (ab dem zweiten Einsatz eines Laufs).
std::string numbered_path(const std::string& path, int number) {
    if (number < 2) return path;
    size_t dot = path.find_last_of('.');
    const size_t sep = path.find_last_of("/\\");
    if (dot == std::string::npos || (sep != std::string::npos && dot < sep)) dot = path.size();
    return path.substr(0, dot) + "-" + std::to_string(number) + path.substr(dot);
}

unsigned long long ull(uint64_t v) {
    return static_cast<unsigned long long>(v);
}

}  // namespace

// Takte

input::InputFrameData held_frame(const input::InputFrameData& frame) {
    Frame f = frame;
    f.pressed.fill(false);
    f.released.fill(false);
    f.presses.clear();
    f.text.clear();
    f.mouse.dx = f.mouse.dy = f.mouse.wheel = 0;
    f.mouse.pressed = f.mouse.released = 0;
    f.focus_lost = false;
    return f;
}

bool same_frame(const input::InputFrameData& a, const input::InputFrameData& b) {
    const input::MouseFrame& m = a.mouse;
    const input::MouseFrame& n = b.mouse;
    return a.down == b.down && a.pressed == b.pressed && a.released == b.released && a.mods == b.mods && m.x == n.x &&
           m.y == n.y && m.dx == n.dx && m.dy == n.dy && m.wheel == n.wheel && m.buttons == n.buttons &&
           m.pressed == n.pressed && m.released == n.released && a.presses == b.presses && a.text == b.text &&
           a.dt == b.dt && a.area.x == b.area.x && a.area.y == b.area.y && a.area.w == b.area.w &&
           a.area.h == b.area.h && a.yz_swapped == b.yz_swapped && a.focus_lost == b.focus_lost &&
           a.focused == b.focused;
}

// Datei

std::string format_input_log(const InputLog& log) {
    const InputLogHeader& h = log.header;
    std::string out;
    out += kMagic;
    out += ' ';
    append_number(out, h.version);
    out += "\nlevel " + h.level + "\nseed ";
    append_number(out, h.seed);
    out += "\ntraining ";
    out += h.training ? '1' : '0';
    out += "\nplatoon " + (h.platoon.empty() ? std::string("-") : h.platoon) + "\narea ";
    append_number(out, h.area_width);
    out += ' ';
    append_number(out, h.area_height);
    out += "\nend ";
    append_number(out, log.end_tick);
    out += '\n';
    Frame base;
    for (const InputLogEntry& e : log.entries) {
        out += "t ";
        append_number(out, e.tick);
        append_changes(out, base, e.frame);
        out += '\n';
        base = held_frame(e.frame);
    }
    return out;
}

namespace {

// Zustand beim Lesen einer Eingabeaufzeichnung.
struct LogParser {
    InputLog log;
    bool magic = false;
    unsigned seen = 0;  // HeaderBit
    uint64_t last_tick = 0;
    Frame base;
};

std::optional<Error> parse_magic(LogParser& p, const std::vector<std::string_view>& w, int n) {
    if (w.size() != 2 || w[0] != kMagic) return line_error(n, "Kennung \"restta-input 1\" erwartet");
    if (!text::parse_int(w[1], p.log.header.version) || p.log.header.version != kVersion)
        return line_error(n, "Version " + std::string(w[1]) + " wird nicht gelesen");
    p.magic = true;
    return std::nullopt;
}

std::optional<Error> parse_tick(LogParser& p, const std::vector<std::string_view>& w, int n) {
    if (p.seen != kAll) return line_error(n, "t vor dem vollständigen Kopf");
    InputLogEntry e;
    if (w.size() < 2 || !parse_unsigned(w[1], e.tick)) return line_error(n, "Tick erwartet");
    if (e.tick <= p.last_tick) return line_error(n, "Tick nicht aufsteigend ab 1");
    if (e.tick > p.log.end_tick) return line_error(n, "Tick hinter end");
    p.last_tick = e.tick;
    e.frame = p.base;
    for (size_t i = 2; i < w.size(); ++i) {
        std::string_view name, value;
        if (!text::parse_key_value(w[i], name, value) || !apply_field(name, value, e.frame))
            return line_error(n, "Feld " + std::string(w[i]) + " nicht lesbar");
    }
    p.base = held_frame(e.frame);
    p.log.entries.push_back(std::move(e));
    return std::nullopt;
}

// Wert einer Kopfzeile in den Kopf; false, wenn er nicht lesbar ist.
bool parse_header_value(InputLog& log, unsigned bit, std::string_view line, const std::vector<std::string_view>& w) {
    InputLogHeader& h = log.header;
    switch (bit) {
        case kLevel:
            if (w.size() != 2) return false;
            h.level = std::string(w[1]);
            return true;
        case kSeed:
            return w.size() == 2 && text::parse_u32(w[1], h.seed);
        case kTraining:
            return w.size() == 2 && parse_bool(w[1], h.training);
        case kPlatoon: {
            // Rest der Zeile: Pfade dürfen Leerzeichen und '#' enthalten.
            std::string_view rest = text::trim(line);
            rest.remove_prefix(w[0].size());
            rest = text::trim(rest);
            if (rest.empty()) return false;
            if (rest != "-") h.platoon = std::string(rest);
            return true;
        }
        case kArea:
            return w.size() == 3 && text::parse_int(w[1], h.area_width) && text::parse_int(w[2], h.area_height) &&
                   h.area_width > 0 && h.area_height > 0;
        case kEnd:
            return w.size() == 2 && parse_unsigned(w[1], log.end_tick);
        default:
            return false;
    }
}

std::optional<Error> parse_header(LogParser& p, std::string_view line, const std::vector<std::string_view>& w, int n) {
    const unsigned bit = header_bit(w[0]);
    if (!bit) return line_error(n, "unbekannte Zeile " + std::string(w[0]));
    if (p.seen & bit) return line_error(n, std::string(w[0]) + " doppelt");
    if (!p.log.entries.empty()) return line_error(n, "Kopfzeile nach dem ersten t");
    p.seen |= bit;
    if (!parse_header_value(p.log, bit, line, w)) return line_error(n, std::string(w[0]) + " nicht lesbar");
    return std::nullopt;
}

}  // namespace

Result<InputLog> parse_input_log(std::string_view source) {
    LogParser p;
    text::LineReader lines(source);
    std::string_view line;
    while (lines.next(line)) {
        const int n = lines.line_number();
        const std::vector<std::string_view> w = words_of(line);
        if (w.empty()) continue;
        std::optional<Error> error;
        if (!p.magic)
            error = parse_magic(p, w, n);
        else if (w[0] == "t")
            error = parse_tick(p, w, n);
        else
            error = parse_header(p, line, w, n);
        if (error) return std::move(*error);
    }
    if (!p.magic) return line_error(lines.line_number(), "leere Datei");
    if (p.seen != kAll) return line_error(lines.line_number(), "Kopf unvollständig");
    return std::move(p.log);
}

// Steuerung

ReplayControl::ReplayControl(CommandLine cl, Links links) : cl_(std::move(cl)), links_(std::move(links)) {}

Status ReplayControl::load() {
    if (debug::Registry* r = debug::active()) register_debug(*r);
    const std::string& path = cl_.replay_path;
    if (path.empty()) return Ok{};
    const std::optional<std::string> source = links_.read_file ? links_.read_file(path) : std::nullopt;
    if (!source) return Error{"--replay: " + path + " nicht lesbar"};
    Result<InputLog> parsed = parse_input_log(*source);
    if (!parsed) return Error{"--replay " + path + ": " + parsed.error()};
    replay_ = parsed.take();
    replay_pending_ = replay_->end_tick > 0;
    log::info("Wiederholung geladen: %s, %llu Ticks, %zu Einträge", path.c_str(), ull(replay_->end_tick),
              replay_->entries.size());
    return Ok{};
}

const InputLogHeader* ReplayControl::replay_header() const {
    return replay_ ? &replay_->header : nullptr;
}

void ReplayControl::mission_started(const InputLogHeader& header) {
    recording_ = !cl_.record_path.empty() || commands_registered_;
    record_ = InputLog{};
    record_.header = header;
    record_frame_ = Frame{};
    in_mission_ = true;
    mission_tick_ = 0;
    release_check_ = false;
    replay_mission_ = replay_pending_;
    if (!replay_mission_ || !replay_) return;
    replay_next_ = 0;
    replay_frame_ = Frame{};
    area_warned_ = false;
    const InputLogHeader& r = replay_->header;
    if (!files::iequals(r.level, header.level) || r.seed != header.seed)
        log::warn("Wiederholung: Aufzeichnung gehört zu %s mit Saat %u, es startet %s mit Saat %u", r.level.c_str(),
                  r.seed, header.level.c_str(), header.seed);
}

void ReplayControl::mission_ended() {
    if (!in_mission_) return;
    in_mission_ = false;
    if (replay_mission_ && replay_) {
        if (mission_tick_ < replay_->end_tick)
            log::warn("Wiederholung: Einsatz endet bei Einsatztick %llu von %llu", ull(mission_tick_),
                      ull(replay_->end_tick));
        finish_replay();
    }
    if (cl_.record_path.empty()) return;
    if (record_.end_tick == 0) {
        log::warn("Aufzeichnung: Einsatz ohne Takt, nichts geschrieben");
        return;
    }
    const std::string path = numbered_path(cl_.record_path, records_written_ + 1);
    if (write_log(path, record_)) ++records_written_;
}

input::InputFrame ReplayControl::filter(const input::InputFrame& sampled, bool in_mission, uint64_t tick) {
    if (!in_mission_ || !in_mission) return sampled;
    ++mission_tick_;
    if (!recording_ && !replay_mission_ && !release_check_) return sampled;
    if (mission_tick_ == 1 || mission_tick_ % kTickLogInterval == 0)
        log::info("Eingabe: Einsatztick %llu (Spieltick %llu)", ull(mission_tick_), ull(tick));

    const Frame frame = replay_mission_ && replay_ ? replayed_frame(*replay_, sampled) : live_frame(sampled);
    if (recording_) record(frame);
    return input::InputFrame::from_data(frame);
}

input::InputFrameData ReplayControl::replayed_frame(const InputLog& replay, const input::InputFrame& sampled) {
    replay_frame_ = held_frame(replay_frame_);
    if (replay_next_ < replay.entries.size() && replay.entries[replay_next_].tick == mission_tick_)
        replay_frame_ = replay.entries[replay_next_++].frame;
    Frame frame = replay_frame_;
    // Die Taktlänge gehört zur laufenden Uhr, wie FrameTime desselben Ticks.
    frame.dt = sampled.dt();
    const input::Rect& now = sampled.area();
    if (!area_warned_ && (now.w != frame.area.w || now.h != frame.area.h)) {
        area_warned_ = true;
        log::warn("Wiederholung: Fläche %dx%d, aufgezeichnet %dx%d; Klicks und Kamera treffen anders", now.w, now.h,
                  frame.area.w, frame.area.h);
    }
    if (mission_tick_ >= replay.end_tick) {
        finish_replay();
        release_check_ = true;
    }
    return frame;
}

input::InputFrameData ReplayControl::live_frame(const input::InputFrame& sampled) {
    Frame frame = sampled.data();
    if (release_check_) {
        release_check_ = false;
        bool stuck = (replay_frame_.mouse.buttons & ~frame.mouse.buttons) != 0;
        for (size_t i = 0; i < frame.down.size(); ++i) stuck = stuck || (replay_frame_.down[i] && !frame.down[i]);
        if (stuck) frame.focus_lost = true;
    }
    return frame;
}

bool ReplayControl::replaying() const {
    return replay_pending_;
}

void ReplayControl::finish_replay() {
    replay_mission_ = false;
    replay_pending_ = false;
    log::info("Wiederholung zu Ende bei Einsatztick %llu", ull(mission_tick_));
}

void ReplayControl::record(const input::InputFrameData& frame) {
    Frame held = held_frame(record_frame_);
    if (std::fabs(frame.dt - held.dt) < kDtNoise) held.dt = frame.dt;
    if (!same_frame(frame, held)) record_.entries.push_back({mission_tick_, frame});
    record_frame_ = frame;
    record_.end_tick = mission_tick_;
}

bool ReplayControl::write_log(const std::string& path, const InputLog& log) const {
    if (!links_.write_file || !links_.write_file(path, format_input_log(log))) {
        log::error("Aufzeichnung: %s nicht geschrieben", path.c_str());
        return false;
    }
    log::info("Aufzeichnung: %s (%s, Saat %u, %llu Ticks, %zu Einträge)", path.c_str(), log.header.level.c_str(),
              log.header.seed, ull(log.end_tick), log.entries.size());
    return true;
}

// Debug-Befehle

std::string ReplayControl::resolve(std::string_view path) const {
    if (links_.resolve_path) return links_.resolve_path(path);
    if (path.size() >= 2 && path[0] == '~' && is_sep(path[1])) {
        const char* home = std::getenv("USERPROFILE");
        if (!home || !*home) home = std::getenv("HOME");
        if (home && *home) {
            std::string full = with_sep(home) + std::string(path.substr(2));
            std::replace(full.begin(), full.end(), '\\', '/');
            return full;
        }
    }
    const bool absolute = !path.empty() && (is_sep(path[0]) || (path.size() >= 2 && path[1] == ':'));
    if (absolute) return std::string(path);
    std::string base;
    if (!cl_.script_path.empty()) {
        const size_t sep = cl_.script_path.find_last_of("/\\");
        if (sep != std::string::npos) base = cl_.script_path.substr(0, sep + 1);
    } else {
        base = with_sep(cl_.debug_dir);
    }
    return base + std::string(path);
}

debug::Outcome ReplayControl::snapshot_command(const debug::Args& args, debug::Output& out) const {
    if (args.size() != 2 || args[0] != "save") return debug::Outcome::failed("snapshot save PFAD");
    if (!recording_ || record_.end_tick == 0) return debug::Outcome::failed("keine Eingabe eines Einsatzes");
    const std::string path = resolve(args[1]);
    if (!write_log(path, record_)) return debug::Outcome::failed("nicht geschrieben: " + path);
    out.print("snapshot: %s", path.c_str());
    out.print("end_tick: %llu", ull(record_.end_tick));
    out.print("einträge: %zu", record_.entries.size());
    return debug::Outcome::done();
}

void ReplayControl::register_debug(debug::Registry& reg) {
    commands_registered_ = true;
    reg_replay_ =
        debug::Registration(reg, reg.add("replay", "replay: Aufzeichnung und Wiederholung der Eingabe (nur lesen)",
                                         [this](const debug::Args&, debug::Output& out) {
                                             out.print("aufnahme: %s", in_mission_ && recording_ ? "an" : "aus");
                                             out.print("wiederholung: %s", replaying() ? "an" : "aus");
                                             out.print("tick: %llu", ull(mission_tick_));
                                             out.print("end_tick: %llu", ull(replay_ ? replay_->end_tick : 0));
                                             out.print("einträge: %zu", record_.entries.size());
                                             return debug::Outcome::done();
                                         }));
    reg_snapshot_ = debug::Registration(
        reg, reg.add("snapshot", "snapshot save PFAD: bisherige Eingabe des Einsatzes als Datei für --replay",
                     [this](const debug::Args& a, debug::Output& out) { return snapshot_command(a, out); }));
}

}  // namespace restta::app
