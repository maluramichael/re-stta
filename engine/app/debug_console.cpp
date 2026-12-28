// Debug-Schnittstelle der Engine (app/debug_console.h).
#include "app/debug_console.h"

#include "app/screenshot.h"
#include "app/speed.h"
#include "core/log.h"
#include "core/text.h"
#include "platform/platform.h"
#include "render/projection.h"
#include "render/scene_state.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <span>
#include <thread>

namespace restta::app {

// Klickziele

TargetPoint resolve_target_point(const debug::Registry& registry, std::string_view word, int width, int height) {
    TargetPoint r;
    bool known = false;
    const std::optional<debug::Point> p = registry.resolve_target(word, r.error, known);
    r.target = known;
    if (!known) {
        r.error.clear();
        return r;
    }
    if (!p) {
        if (r.error.empty()) r.error = "Ziel nicht gefunden";
        return r;
    }
    if (p->x < 0 || p->y < 0 || p->x >= width || p->y >= height) {
        r.error = "Punkt " + std::to_string(p->x) + "," + std::to_string(p->y) + " außerhalb der Fläche " +
                  std::to_string(width) + "x" + std::to_string(height);
        return r;
    }
    r.ok = true;
    r.x = p->x;
    r.y = p->y;
    r.error.clear();
    return r;
}

std::optional<debug::Point> world_to_screen(const world::CameraView& cv, vec3 p, std::string& error) {
    // Sichtraum mit Blick entlang -z (world/camera.h); die nahe Ebene liegt bei z = -near.
    const vec3 v = transform_point(cv.world_to_view, p);
    if (!(v.z < -cv.view.near_z)) {
        error = "Punkt liegt nicht vor der Kamera";
        return std::nullopt;
    }
    const render::ScreenVertex s = render::project(render::derive_terms(cv.view), v);
    if (!std::isfinite(s.x) || !std::isfinite(s.y)) {
        error = "Punkt nicht abbildbar";
        return std::nullopt;
    }
    // Pixelmitten liegen auf ganzen Zahlen (render/projection.h): Runden ergibt den Pixel.
    const long x = std::lround(s.x), y = std::lround(s.y);
    if (x < 0 || y < 0 || x >= cv.width || y >= cv.height) {
        error = "Punkt außerhalb des Bildes (" + std::to_string(x) + "," + std::to_string(y) + ")";
        return std::nullopt;
    }
    return debug::Point{static_cast<int>(x), static_cast<int>(y)};
}

std::optional<vec3> parse_world_point(std::string_view spec, const GroundQuery& ground, std::string& error) {
    const std::vector<std::string_view> f = text::split(spec, ',');
    float c[3] = {0.0f, 0.0f, 0.0f};
    if (f.size() < 2 || f.size() > 3) {
        error = "world:X,Y[,Z] erwartet (Meter)";
        return std::nullopt;
    }
    for (size_t i = 0; i < f.size(); ++i) {
        if (!text::parse_float(text::trim(f[i]), c[i]) || !std::isfinite(c[i])) {
            error = "world: keine Zahl: " + std::string(f[i]);
            return std::nullopt;
        }
    }
    if (f.size() == 2) {
        const std::optional<float> z = ground ? ground(c[0], c[1]) : std::nullopt;
        if (!z) {
            error = "world: keine Bodenhöhe bei " + std::string(spec);
            return std::nullopt;
        }
        c[2] = *z;
    }
    return vec3{c[0], c[1], c[2]};
}

namespace {

constexpr const char* kLogPrefix = "dbg| ";
constexpr size_t kLogLinesMax = 50000;
constexpr size_t kLogSearchesMax = 64;

bool read_native(const std::string& path, std::string& out) {
    std::optional<std::string> text = read_native_file(path);
    if (!text) return false;
    out = std::move(*text);
    return true;
}

// Zeilennummern in der Ausgabe des Abarbeiters: beim Skript ja, beim Live-Kanal nein.
constexpr bool kScriptLineNumbers = true;
constexpr bool kLiveLineNumbers = false;

bool is_sep(char c) {
    return c == '/' || c == '\\';
}

std::string dir_of(const std::string& path) {
    for (size_t i = path.size(); i-- > 0;)
        if (is_sep(path[i])) return path.substr(0, i + 1);
    return {};
}

std::string with_sep(std::string dir) {
    if (!dir.empty() && !is_sep(dir.back())) dir += '/';
    return dir;
}

bool is_absolute(std::string_view p) {
    if (p.empty()) return false;
    if (is_sep(p[0])) return true;
    return p.size() >= 2 && p[1] == ':';
}

// Spinsperre um die Logzeilen (Senke aus jedem Thread).
struct SpinGuard {
    std::atomic_flag& f;
    explicit SpinGuard(std::atomic_flag& flag) : f(flag) {
        while (f.test_and_set(std::memory_order_acquire)) std::this_thread::yield();
    }
    ~SpinGuard() { f.clear(std::memory_order_release); }
    SpinGuard(const SpinGuard&) = delete;
    SpinGuard& operator=(const SpinGuard&) = delete;
    SpinGuard(SpinGuard&&) = delete;
    SpinGuard& operator=(SpinGuard&&) = delete;
};

}  // namespace

const char* font_name(ui::FontId font) {
    switch (font) {
        case ui::FontId::FrontEnd:
            return "FrontEnd";
        case ui::FontId::TextBlocks:
            return "TextBlocks";
        case ui::FontId::BigItalic:
            return "BigItalic";
        case ui::FontId::Verdana20:
            return "Verdana20";
    }
    return "?";
}

const char* align_name(ui::TextAlign align) {
    switch (align) {
        case ui::TextAlign::Left:
            return "links";
        case ui::TextAlign::Center:
            return "mitte";
        case ui::TextAlign::Right:
            return "rechts";
    }
    return "?";
}

DebugConsole::DebugConsole(Config config, Hooks hooks)
    : config_(std::move(config)),
      hooks_(std::move(hooks)),
      script_(registry_, "Skript", kScriptLineNumbers),
      live_(registry_, "Live", kLiveLineNumbers) {}

DebugConsole::~DebugConsole() {
    log::set_sink(nullptr, nullptr);
    if (debug::active() == &registry_) debug::set_active(nullptr);
    if (out_.is_open()) out_.close();
}

bool DebugConsole::open() {
    if (!config_.out_file.empty()) {
        out_.open(config_.out_file, std::ios::binary | std::ios::trunc);
        if (!out_.is_open()) log::warn("Debug: %s nicht beschreibbar, Ausgabe nur ins Log", config_.out_file.c_str());
    }
    log::set_sink(&DebugConsole::log_sink, this);
    debug::set_active(&registry_);
    if (config_.script_text) add_route_commands();
    // "wait" counts drawn frames outside speed mode; scripts and routes of the repository use this one
    // (tools/test_scripts.py).
    registry_.add("waitticks", "waitticks N: wait N logic ticks", [this](const debug::Args& a, debug::Output&) {
        const auto n = a.integer(0);
        if (!n || *n < 0 || a.size() != 1) return debug::Outcome::failed("waitticks N expects a number from 0");
        if (*n == 0) return debug::Outcome::done();
        const uint64_t until = ticks() + static_cast<uint64_t>(*n);
        return debug::Outcome::pending([this, until] { return ticks() >= until; }, 0, "waitticks " + a[0]);
    });

    if (!config_.debug_dir.empty()) {
        live_dir_ = with_sep(config_.debug_dir);
        if (platform::path_kind(config_.debug_dir) == platform::PathKind::None) platform::make_dir(config_.debug_dir);
        // Reste eines früheren Laufs: eine alte Anfrage würde sonst sofort ausgeführt, eine alte Antwort gelesen.
        for (const char* name : {"cmd.txt", "cmd.tmp", "out.txt", "out.txt.tmp"})
            platform::remove_file(live_dir_ + name);
        log::info("Debug: Live-Kanal %scmd.txt -> out.txt", live_dir_.c_str());
    }
    if (!config_.script_error.empty()) {
        log::error("Debug: %s", config_.script_error.c_str());
        return false;
    }
    if (!config_.script_path.empty()) {
        std::string text;
        if (config_.script_text) {
            text = *config_.script_text;
        } else if (!read_native(config_.script_path, text)) {
            log::error("Debug: Skript %s nicht lesbar", config_.script_path.c_str());
            return false;
        }
        script_dir_ = dir_of(config_.script_path);
        script_feed_.assign(text);
        if (const char* path = std::getenv("RESTTA_FOLLOW")) {
            follow_path_ = path;  // a route ends by saving and quitting: the file takes over before that
            const auto end = std::find_if(script_feed_.lines.rbegin(), script_feed_.lines.rend(),
                                          [](const std::string& l) { return l.starts_with("echo \"route: ende"); });
            if (end != script_feed_.lines.rend()) {  // the end of the last section played, earlier ones run through
                script_feed_.lines.erase(std::prev(end.base()), script_feed_.lines.end());
            }
        }
        log::info("Debug: Skript %s", config_.script_path.c_str());
    }
    if (out_.is_open()) log::info("Debug: Ausgabe auch nach %s", config_.out_file.c_str());
    return true;
}

// Zeichenschicht

void DebugConsole::record_text(const ui::DrawnText& t) {
    RecordedText r;
    r.text = std::string(t.text);
    r.x = t.x;
    r.y = t.y;
    r.width = t.width;
    r.height = t.height;
    r.font = t.font;
    r.align = t.align;
    r.colour = t.colour;
    r.scale = t.scale;
    r.block = t.block;
    current_texts_.push_back(std::move(r));
}

bool DebugConsole::text_visible(std::string_view needle) const {
    for (const RecordedText& t : last_texts_)
        if (debug::contains_nocase(debug::utf8_from_cp1252(t.text), needle)) return true;
    return false;
}

// Log

void DebugConsole::log_sink(log::Level level, const char* text, void* user) {
    auto* self = static_cast<DebugConsole*>(user);
    if (!self || !text || std::strncmp(text, kLogPrefix, std::strlen(kLogPrefix)) == 0) return;
    // Seit Welle 7 (w7-ablauf): Fehlerzeilen der Engine zählen (--sweep, Spalte "Fehler"); die eigenen Zeilen "dbg| "
    // zählen nicht.
    if (level == log::Level::Error) self->log_errors_.fetch_add(1, std::memory_order_relaxed);
    const SpinGuard g(self->log_lock_);
    if (self->log_lines_.size() >= kLogLinesMax) {
        self->log_lines_.erase(self->log_lines_.begin());
        ++self->log_first_;
    }
    self->log_lines_.emplace_back(text);
}

void DebugConsole::add_route_commands() {
    registry_.add("route_section", "route_section: a route section begins, waitfor log reads from here",
                  [this](const debug::Args&, debug::Output&) {
                      mark_log_section();
                      return debug::Outcome::done();
                  });
    // Orders of a player with no mission running (it has ended, the debrief is up) do nothing, like input on that
    // screen. A running mission registers its own select and order later, which hide these (mission/autopilot.h).
    for (const char* name : {"select", "order"})
        registry_.add(name, std::string(name) + ": ignored without a mission",
                      [](const debug::Args&, debug::Output& out) {
                          out.line("eingabe: kein Einsatz");
                          return debug::Outcome::done();
                      });
}

bool DebugConsole::log_contains(std::string_view needle) const {
    const SpinGuard g(log_lock_);
    return search_log(needle, 0);
}

bool DebugConsole::section_log_contains(std::string_view needle) const {
    const SpinGuard g(log_lock_);
    return search_log(needle, log_section_);
}

void DebugConsole::mark_log_section() {
    const SpinGuard g(log_lock_);
    log_section_ = log_first_ + log_lines_.size();
}

bool DebugConsole::search_log(std::string_view needle, uint64_t from) const {
    LogSearch* search = nullptr;
    for (LogSearch& s : log_searches_)
        if (s.needle == needle && s.from == from) search = &s;
    if (!search) {
        if (log_searches_.size() >= kLogSearchesMax) log_searches_.erase(log_searches_.begin());
        log_searches_.push_back({std::string(needle), from, from, false});
        search = &log_searches_.back();
    }
    const uint64_t end = log_first_ + log_lines_.size();
    for (uint64_t i = search->next > log_first_ ? search->next : log_first_; !search->found && i < end; ++i)
        search->found = debug::contains_nocase(log_lines_[static_cast<size_t>(i - log_first_)], needle);
    search->next = end;
    return search->found;
}

// Eingaben

void DebugConsole::inject(const platform::Event& e) const {
    if (hooks_.inject) hooks_.inject(e);
}

void DebugConsole::schedule(const platform::Event& e, uint64_t after_tick) {
    scheduled_.push_back({after_tick, e});
}

std::vector<ui::DebugLayer> DebugConsole::layers() const {
    std::vector<ui::DebugLayer> out;
    for (const LayerSource& s : layer_sources_)
        if (s) s(out);
    return out;
}

// Ausgabe

void DebugConsole::write_line(std::string_view line, LineKind kind, std::string* response) {
    if (kind == LineKind::Error)
        log::warn("%s%.*s", kLogPrefix, static_cast<int>(line.size()), line.data());
    else
        log::info("%s%.*s", kLogPrefix, static_cast<int>(line.size()), line.data());
    if (out_.is_open()) {
        out_.write(line.data(), static_cast<std::streamsize>(line.size()));
        out_.put('\n');
        out_.flush();
    }
    if (response) {
        response->append(line);
        response->push_back('\n');
    }
}

namespace {

// Bilder unter ~/.claude/screenshots sind Belege: jeder Prozess schreibt dort in einen eigenen Unterordner mit
// Zeitstempel, ein zweites Bild gleichen Namens bekommt -2, -3. So überschreibt kein Lauf ein vorhandenes Bild.
std::string keep_evidence(std::string file) {
    static const std::string run = [] {
        const auto now = std::chrono::system_clock::now();
        const std::time_t t = std::chrono::system_clock::to_time_t(now);
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000;
        char stamp[32] = "";
        if (const std::tm* lt = std::localtime(&t)) std::strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", lt);
        return "lauf-" + std::string(stamp) + "-" + std::to_string(ms) + "/";
    }();
    file.insert(file.rfind('/') + 1, run);
    const size_t dot = std::min(file.rfind('.'), file.size());
    const std::string stem = file.substr(0, dot);
    const std::string ext = file.substr(dot);
    // platform::file_exists statt std::filesystem: dessen MSVC-Laufzeit importiert Funktionen, die XP nicht hat.
    for (int n = 2; platform::file_exists(file); ++n) file = stem + "-" + std::to_string(n) + ext;
    return file;
}

}  // namespace

std::string DebugConsole::resolve_path(std::string_view path) const {
    // "~/" am Anfang: Benutzerordner (USERPROFILE unter Windows, sonst HOME), damit Skripte im Repo keinen
    // Benutzernamen enthalten.
    if (path.size() >= 2 && path[0] == '~' && is_sep(path[1])) {
        const char* home = std::getenv("USERPROFILE");
        if (!home || !*home) home = std::getenv("HOME");
        if (home && *home) {
            const std::string h = with_sep(home);
            std::string full = h + std::string(path.substr(2));
            for (char& c : full)
                if (c == '\\') c = '/';
            return full.find("/.claude/screenshots/") == std::string::npos ? full : keep_evidence(std::move(full));
        }
    }
    if (path.empty() || is_absolute(path) || base_dir_.empty()) return std::string(path);
    return base_dir_ + std::string(path);
}

void DebugConsole::quit_with(int code) {
    if (!exit_code_) exit_code_ = code;
    if (hooks_.request_quit) hooks_.request_quit();
}

// Ablauf

void DebugConsole::Feed::assign(std::string_view text) {
    *this = Feed{};
    size_t start = 0;
    while (start <= text.size()) {  // dieselbe Teilung wie debug::Runner::add_text, damit die Zeilennummern passen
        const size_t nl = text.find('\n', start);
        if (nl == std::string_view::npos) {
            if (start < text.size()) lines.emplace_back(text.substr(start));
            break;
        }
        lines.emplace_back(text.substr(start, nl - start));
        start = nl + 1;
    }
}

// Fällige Eingaben in der Reihenfolge des Anmeldens.
void DebugConsole::deliver_scheduled() {
    if (scheduled_.empty()) return;
    const uint64_t now = ticks();
    std::vector<Scheduled> keep;
    std::vector<platform::Event> due;
    for (const Scheduled& s : scheduled_) {
        if (now >= s.after_tick)
            due.push_back(s.event);
        else
            keep.push_back(s);
    }
    scheduled_.swap(keep);
    for (const platform::Event& e : due) inject(e);
}

void DebugConsole::after_frame(uint64_t frame) {
    frame_ = frame;
    // Speed mode: a frame the console did not ask for (video recording, --shot-tick) must not change the texts the
    // script reads, or waitfor text fires earlier than in a run without it.
    if (per_tick_ && !wants_draw_) {
        current_texts_.clear();
        return;
    }
    last_texts_.swap(current_texts_);
    current_texts_.clear();

    if (per_tick_) {
        // Nur, was in after_tick auf dieses Bild gewartet hat.
        if (script_feed_.in_frame) {
            script_feed_.in_frame = false;
            step_script(true);
        }
        if (live_feed_.in_frame) {
            live_feed_.in_frame = false;
            step_live(true);
        }
        wants_draw_ = false;
        return;
    }
    deliver_scheduled();
    if (!live_dir_.empty()) poll_live();
    step_script(true);
    if (!live_dir_.empty()) step_live(true);
}

void DebugConsole::after_tick(uint64_t tick) {
    const bool first = !per_tick_;
    per_tick_ = true;
    wants_draw_ = false;
    if (first && tick == 0) return;

    deliver_scheduled();
    if (!live_dir_.empty()) poll_live();
    script_feed_.in_frame = script_feed_.picture_block;
    if (!script_feed_.in_frame) step_script(false);
    live_feed_.in_frame = live_feed_.picture_block;
    if (!live_dir_.empty() && !live_feed_.in_frame) step_live(false);
    wants_draw_ = needs_picture(script_, script_feed_, tick) || needs_picture(live_, live_feed_, tick);
}

void DebugConsole::restart_watch() {
    script_feed_.since = ticks();
    live_feed_.since = ticks();
}

bool DebugConsole::needs_picture(const debug::Runner& runner, const Feed& feed, uint64_t tick) {
    if (runner.state() == debug::Runner::State::Failed || runner.state() == debug::Runner::State::Quit) return false;
    if (feed.in_frame) return true;
    return runner.state() == debug::Runner::State::Waiting && feed.every > 0 && tick > feed.since &&
           (tick - feed.since) % static_cast<uint64_t>(feed.every) == 0;
}

// Authoring of routes (tools/record_c1m7.py): the script goes on with the lines appended to the file RESTTA_FOLLOW, and
// the game stands still until a whole line is there. Speed mode only. 10 minutes without one end the engine (exit 3).
void DebugConsole::follow() {
    const auto give_up = std::chrono::steady_clock::now() + std::chrono::minutes(10);
    while (std::chrono::steady_clock::now() < give_up) {
        std::string text;
        const size_t end = read_native(follow_path_, text) ? text.rfind('\n') : std::string::npos;
        if (end != std::string::npos && end >= follow_read_) {
            script_feed_.assign(std::string_view(text).substr(follow_read_, end + 1 - follow_read_));
            follow_read_ = end + 1;
            return;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    script_feed_.assign("quit 3");
}

debug::Runner::State DebugConsole::run(debug::Runner& runner, Feed& feed, debug::Output& out, bool picture) {
    using State = debug::Runner::State;
    if (!per_tick_) {
        // Je Bild wie bisher: alles auf einmal an den Abarbeiter.
        while (feed.pending()) runner.add_line(feed.lines[feed.next++]);
        return runner.step(out);
    }
    while (true) {
        if (runner.state() == State::Failed || runner.state() == State::Quit) return runner.state();
        if (runner.state() == State::Waiting) {
            const State st = runner.step(out);  // genau eine Abfrage je Tick
            if (st != State::Idle) return st;
            feed.every = 0;
            feed.picture_block = false;
            continue;
        }
        if (const std::optional<State> st = run_chunk(runner, feed, out, picture)) return *st;
    }
}

std::optional<debug::Runner::State> DebugConsole::run_chunk(debug::Runner& runner, Feed& feed, debug::Output& out,
                                                            bool picture) {
    using State = debug::Runner::State;
    if (!feed.pending() && &feed == &script_feed_ && !follow_path_.empty()) follow();
    if (!feed.pending()) return runner.state();
    const ScriptChunk chunk = next_chunk(feed.lines, feed.next);
    if (chunk.need != PictureNeed::None && !picture) {
        feed.in_frame = true;
        return runner.state();
    }
    for (size_t i = 0; i < chunk.lines; ++i) runner.add_line(feed.lines[feed.next++]);
    const State st = runner.step(out);
    if (st == State::Waiting) {
        feed.since = ticks();
        feed.picture_block = chunk.block && chunk.need != PictureNeed::None;
        feed.every = 0;
        if (!chunk.block && chunk.need == PictureNeed::Input) feed.every = 1;
        if (!chunk.block && chunk.need == PictureNeed::Watch) feed.every = kWatchPictureTicks;
        return st;
    }
    if (st != State::Idle) return st;
    return std::nullopt;
}

void DebugConsole::step_script(bool picture) {
    if (config_.script_path.empty()) return;
    const debug::Runner::State before = script_.state();
    if (before == debug::Runner::State::Failed || before == debug::Runner::State::Quit) return;
    if (!script_.busy() && !script_feed_.pending() && follow_path_.empty()) {
        if (!script_done_logged_ && before == debug::Runner::State::Idle) {
            script_done_logged_ = true;
            write_line("Skript zu Ende (ohne quit läuft die Engine weiter)", LineKind::Info, nullptr);
        }
        return;
    }
    base_dir_ = script_dir_;
    debug::Output out([this](std::string_view line, bool error) { write_line(line, line_kind(error), nullptr); });
    const debug::Runner::State st = run(script_, script_feed_, out, picture);
    base_dir_.clear();
    if (st == debug::Runner::State::Failed && !follow_path_.empty()) {
        script_.clear();  // recording: the driver sees the error and leaves the line out
    } else if (st == debug::Runner::State::Failed) {
        write_line("Skript abgebrochen, Exit-Code " + std::to_string(kExitScriptFailed), LineKind::Error, nullptr);
        quit_with(kExitScriptFailed);
    } else if (st == debug::Runner::State::Quit) {
        quit_with(script_.quit_code());
    }
}

void DebugConsole::poll_live() {
    // Erst eine fertige Antwort loswerden (Umbenennen kann scheitern, solange der Client out.txt offen hat).
    if (response_ready_) publish_response();
    if (live_open_ || response_ready_) return;
    const std::string cmd = live_dir_ + "cmd.txt";
    if (platform::path_kind(cmd) != platform::PathKind::File) return;
    std::string text;
    if (!read_native(cmd, text)) return;  // gerade gesperrt: nächstes Bild
    platform::remove_file(cmd);

    request_token_ = "-";
    // Erste Zeile "@req KENNUNG" (vom Client), sonst ohne Kennung.
    if (text.rfind("@req ", 0) == 0) {
        const size_t nl = text.find('\n');
        std::string tok = text.substr(5, nl == std::string::npos ? std::string::npos : nl - 5);
        while (!tok.empty() && (tok.back() == '\r' || tok.back() == ' ')) tok.pop_back();
        if (!tok.empty()) request_token_ = tok;
        text = nl == std::string::npos ? std::string() : text.substr(nl + 1);
    }
    live_.clear();
    live_feed_.assign(text);
    live_open_ = true;
    live_failed_ = false;
    response_.clear();
    ++sequence_;
    response_ = "@antwort " + std::to_string(sequence_) + " " + request_token_ + "\n";
}

void DebugConsole::step_live(bool picture) {
    if (!live_open_) return;
    base_dir_ = live_dir_;
    debug::Output out([this](std::string_view line, bool error) { write_line(line, line_kind(error), &response_); });
    const debug::Runner::State st = run(live_, live_feed_, out, picture);
    base_dir_.clear();
    if (st == debug::Runner::State::Waiting) return;
    if (st == debug::Runner::State::Idle && (live_.busy() || live_feed_.pending())) return;
    live_failed_ = st == debug::Runner::State::Failed;
    response_ += live_failed_ ? "@ende fehler\n" : "@ende ok\n";
    live_open_ = false;
    response_ready_ = true;
    publish_response();
    if (st == debug::Runner::State::Quit) quit_with(live_.quit_code());
}

void DebugConsole::publish_response() {
    if (!response_ready_) return;
    const std::string target = live_dir_ + "out.txt";
    const std::span<const uint8_t> bytes(reinterpret_cast<const uint8_t*>(response_.data()), response_.size());
    if (!write_native_file(target, bytes)) return;  // nächstes Bild noch einmal
    response_ready_ = false;
    response_.clear();
}

int DebugConsole::finish(int loop_code) {
    if (!config_.script_path.empty() && script_.state() != debug::Runner::State::Failed &&
        script_.state() != debug::Runner::State::Quit) {
        debug::Output out([this](std::string_view line, bool error) { write_line(line, line_kind(error), nullptr); });
        // Noch nicht übergebene Zeilen bis zum ersten Befehl an den Abarbeiter, damit abandon ihn nennt; Leerzeilen und
        // Kommentare am Ende machen das Skript nicht unfertig.
        while (!script_.busy() && script_feed_.pending()) {
            const ScriptChunk chunk = next_chunk(script_feed_.lines, script_feed_.next);
            for (size_t i = 0; i < chunk.lines; ++i) script_.add_line(script_feed_.lines[script_feed_.next++]);
            if (!chunk.command) script_.step(out);
        }
        if (script_.busy()) {
            script_.abandon("Engine beendet, Skript nicht fertig", out);
            if (!exit_code_) exit_code_ = kExitScriptUnfinished;
        }
    }
    if (live_open_) {
        debug::Output out(
            [this](std::string_view line, bool error) { write_line(line, line_kind(error), &response_); });
        live_.abandon("Engine beendet", out);
        response_ += "@ende fehler\n";
        live_open_ = false;
        response_ready_ = true;
    }
    if (response_ready_) publish_response();
    return exit_code_.value_or(loop_code);
}

}  // namespace restta::app
