// Befehle der Debug-Schnittstelle (core/debug_commands.h).
#include "core/debug_commands.h"

#include <algorithm>
#include <cctype>
#include <climits>
#include <cstdarg>
#include <cstdio>
#include <memory>

namespace restta::debug {

namespace {

Registry* g_active = nullptr;  // ABWEICHUNG von architektur.md 6, Begründung im Kopf des Headers

std::string lower(std::string_view s) {
    std::string out(s);
    for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

// Windows-1252, 0x80 bis 0x9f; 0 = dort nicht belegt (dann gilt der gleichnamige Codepunkt).
constexpr uint16_t kCp1252High[32] = {
    0x20ac, 0,      0x201a, 0x0192, 0x201e, 0x2026, 0x2020, 0x2021, 0x02c6, 0x2030, 0x0160,
    0x2039, 0x0152, 0,      0x017d, 0,      0,      0x2018, 0x2019, 0x201c, 0x201d, 0x2022,
    0x2013, 0x2014, 0x02dc, 0x2122, 0x0161, 0x203a, 0x0153, 0,      0x017e, 0x0178,
};

void append_utf8(std::string& out, uint32_t cp) {
    if (cp < 0x80) {
        out += static_cast<char>(cp);
    } else if (cp < 0x800) {
        out += static_cast<char>(0xc0 | (cp >> 6));
        out += static_cast<char>(0x80 | (cp & 0x3f));
    } else {
        out += static_cast<char>(0xe0 | (cp >> 12));
        out += static_cast<char>(0x80 | ((cp >> 6) & 0x3f));
        out += static_cast<char>(0x80 | (cp & 0x3f));
    }
}

}  // namespace

bool parse_int(std::string_view s, int& out) {
    if (s.empty()) return false;
    bool neg = false;
    size_t i = 0;
    if (s[0] == '+' || s[0] == '-') {
        neg = s[0] == '-';
        i = 1;
    }
    int base = 10;
    if (s.size() > i + 1 && s[i] == '0' && (s[i + 1] == 'x' || s[i + 1] == 'X')) {
        base = 16;
        i += 2;
    }
    if (i >= s.size()) return false;
    long long v = 0;
    for (; i < s.size(); ++i) {
        const char c = s[i];
        int d = -1;
        if (c >= '0' && c <= '9')
            d = c - '0';
        else if (base == 16 && c >= 'a' && c <= 'f')
            d = c - 'a' + 10;
        else if (base == 16 && c >= 'A' && c <= 'F')
            d = c - 'A' + 10;
        if (d < 0) return false;
        v = v * base + d;
        if (v > static_cast<long long>(INT_MAX) + 1) return false;
    }
    if (neg) v = -v;
    if (v > INT_MAX || v < INT_MIN) return false;
    out = static_cast<int>(v);
    return true;
}

std::optional<Point> parse_point(std::string_view s) {
    const size_t comma = s.find(',');
    if (comma == std::string_view::npos) return std::nullopt;
    Point p;
    if (!parse_int(s.substr(0, comma), p.x) || !parse_int(s.substr(comma + 1), p.y)) return std::nullopt;
    return p;
}

// ---------------------------------------------------------------- Args

void Args::push(std::string word, bool quoted) {
    words_.push_back(std::move(word));
    quoted_.push_back(quoted);
}

const std::string& Args::operator[](size_t i) const {
    static const std::string kEmpty;
    return i < words_.size() ? words_[i] : kEmpty;
}

bool Args::quoted(size_t i) const {
    return i < quoted_.size() && quoted_[i];
}

std::optional<int> Args::integer(size_t i) const {
    int v = 0;
    if (i >= words_.size() || quoted(i) || !parse_int(words_[i], v)) return std::nullopt;
    return v;
}

std::optional<Point> Args::point(size_t i) const {
    if (i >= words_.size() || quoted(i)) return std::nullopt;
    return parse_point(words_[i]);
}

std::string Args::join(size_t from) const {
    std::string out;
    for (size_t i = from; i < words_.size(); ++i) {
        if (i > from) out += ' ';
        out += words_[i];
    }
    return out;
}

// ---------------------------------------------------------------- Zeile zerlegen

Result<ParsedLine> parse_line(std::string_view line) {
    if (line.size() >= 3 && static_cast<uint8_t>(line[0]) == 0xef && static_cast<uint8_t>(line[1]) == 0xbb &&
        static_cast<uint8_t>(line[2]) == 0xbf)
        line.remove_prefix(3);
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.remove_suffix(1);

    ParsedLine out;
    bool have_name = false;
    size_t i = 0;
    const auto blank = [](char c) { return c == ' ' || c == '\t'; };
    while (i < line.size()) {
        while (i < line.size() && blank(line[i])) ++i;
        if (i >= line.size()) break;
        if (line[i] == '#') break;  // Kommentar bis zum Ende
        std::string word;
        bool quoted = false;
        if (line[i] == '"') {
            quoted = true;
            ++i;
            bool closed = false;
            while (i < line.size()) {
                const char c = line[i];
                if (c == '\\' && i + 1 < line.size() && (line[i + 1] == '"' || line[i + 1] == '\\')) {
                    word += line[i + 1];
                    i += 2;
                    continue;
                }
                if (c == '"') {
                    closed = true;
                    ++i;
                    break;
                }
                word += c;
                ++i;
            }
            if (!closed) return Error{"Anführungszeichen ohne Ende"};
            if (i < line.size() && !blank(line[i]))
                return Error{"Zeichen direkt hinter dem schließenden Anführungszeichen"};
        } else {
            while (i < line.size() && !blank(line[i])) word += line[i++];
        }
        if (!have_name) {
            out.name = lower(word);
            have_name = true;
            if (out.name.empty()) return Error{"leerer Befehlsname"};
        } else {
            out.args.push(std::move(word), quoted);
        }
    }
    return out;
}

std::string utf8_from_cp1252(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    for (const char ch : text) {
        const uint8_t c = static_cast<uint8_t>(ch);
        uint32_t cp = c;
        if (c >= 0x80 && c < 0xa0 && kCp1252High[c - 0x80] != 0) cp = kCp1252High[c - 0x80];
        append_utf8(out, cp);
    }
    return out;
}

bool contains_nocase(std::string_view haystack, std::string_view needle) {
    if (needle.empty()) return true;
    if (needle.size() > haystack.size()) return false;
    const auto eq = [](char a, char b) {
        return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
    };
    return std::search(haystack.begin(), haystack.end(), needle.begin(), needle.end(), eq) != haystack.end();
}

// ---------------------------------------------------------------- Output

void Output::emit(std::string_view text, bool error) {
    lines_.emplace_back(text);
    if (error) ++errors_;
    if (sink_) sink_(lines_.back(), error);
}

void Output::line(std::string_view text) {
    // Ein Zeilenende am Schluss ergibt keine leere Zeile mehr.
    if (!text.empty() && text.back() == '\n') text.remove_suffix(1);
    size_t start = 0;
    while (true) {
        const size_t nl = text.find('\n', start);
        std::string_view part = text.substr(start, nl == std::string_view::npos ? std::string_view::npos : nl - start);
        if (!part.empty() && part.back() == '\r') part.remove_suffix(1);
        emit(part, false);
        if (nl == std::string_view::npos) break;
        start = nl + 1;
    }
}

void Output::error(std::string_view text) {
    emit("FEHLER: " + std::string(text), true);
}

void Output::print(const char* fmt, ...) {
    char buf[2048];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    line(buf);
}

// ---------------------------------------------------------------- Outcome

Outcome Outcome::failed(std::string message) {
    Outcome o(Kind::Failed);
    o.message_ = std::move(message);
    return o;
}

Outcome Outcome::quit(int code) {
    Outcome o(Kind::Quit);
    o.code_ = code;
    return o;
}

Outcome Outcome::pending(std::function<bool()> poll, int timeout_frames, std::string what) {
    Outcome o(Kind::Pending);
    o.poll_ = std::move(poll);
    o.timeout_ = timeout_frames;
    o.message_ = std::move(what);
    return o;
}

Outcome Outcome::frames(int n) {
    if (n <= 0) return done();
    auto count = std::make_shared<int>(0);
    return pending([count, n] { return ++*count >= n; }, 0, "wait " + std::to_string(n));
}

// ---------------------------------------------------------------- Registry

Registry::Handle Registry::add(std::string_view name, std::string_view usage, Handler handler) {
    Entry e;
    e.handle = next_++;
    e.name = lower(name);
    e.usage = std::string(usage);
    e.handler = std::move(handler);
    entries_.push_back(std::move(e));
    return entries_.back().handle;
}

void Registry::remove(Handle handle) {
    entries_.erase(std::remove_if(entries_.begin(), entries_.end(), [&](const Entry& e) { return e.handle == handle; }),
                   entries_.end());
    targets_.erase(
        std::remove_if(targets_.begin(), targets_.end(), [&](const Target& e) { return e.handle == handle; }),
        targets_.end());
}

Registry::Handle Registry::add_target(std::string_view kind, std::string_view usage, TargetResolver resolver) {
    Target e;
    e.handle = next_++;
    e.kind = lower(kind);
    e.usage = std::string(usage);
    e.resolver = std::move(resolver);
    targets_.push_back(std::move(e));
    return targets_.back().handle;
}

std::optional<Point> Registry::resolve_target(std::string_view word, std::string& error, bool& kind_known) const {
    kind_known = false;
    const size_t colon = word.find(':');
    if (colon == std::string_view::npos || colon == 0) return std::nullopt;
    const std::string kind = lower(word.substr(0, colon));
    for (auto it = targets_.rbegin(); it != targets_.rend(); ++it) {
        if (it->kind != kind) continue;
        kind_known = true;
        error.clear();
        std::optional<Point> p = it->resolver ? it->resolver(word.substr(colon + 1), error) : std::nullopt;
        if (!p && error.empty()) error = "Ziel " + std::string(word) + " nicht gefunden";
        return p;
    }
    return std::nullopt;
}

std::vector<Registry::Info> Registry::targets() const {
    std::vector<Info> out;
    for (auto it = targets_.rbegin(); it != targets_.rend(); ++it) {
        if (std::any_of(out.begin(), out.end(), [&](const Info& i) { return i.name == it->kind; })) continue;
        out.push_back({it->kind, it->usage});
    }
    std::sort(out.begin(), out.end(), [](const Info& a, const Info& b) { return a.name < b.name; });
    return out;
}

const Handler* Registry::find(std::string_view name) const {
    const std::string n = lower(name);
    for (auto it = entries_.rbegin(); it != entries_.rend(); ++it)
        if (it->name == n) return &it->handler;
    return nullptr;
}

std::vector<Registry::Info> Registry::list() const {
    std::vector<Info> out;
    for (auto it = entries_.rbegin(); it != entries_.rend(); ++it) {
        if (std::any_of(out.begin(), out.end(), [&](const Info& i) { return i.name == it->name; })) continue;
        out.push_back({it->name, it->usage});
    }
    std::sort(out.begin(), out.end(), [](const Info& a, const Info& b) { return a.name < b.name; });
    return out;
}

Registry* active() {
    return g_active;
}
void set_active(Registry* registry) {
    g_active = registry;
}

// ---------------------------------------------------------------- Runner

Runner::Runner(const Registry& registry, std::string label, bool line_numbers)
    : registry_(registry), label_(std::move(label)), line_numbers_(line_numbers) {}

void Runner::add_line(std::string_view line) {
    script_.add(++numbered_, line);
}

void Runner::add_text(std::string_view text) {
    size_t start = 0;
    while (start <= text.size()) {
        const size_t nl = text.find('\n', start);
        if (nl == std::string_view::npos) {
            if (start < text.size()) add_line(text.substr(start));
            break;
        }
        add_line(text.substr(start, nl - start));
        start = nl + 1;
    }
}

const std::string& Runner::waiting_for() const {
    static const std::string kNone;
    return waiting_ ? waiting_->message() : kNone;
}

void Runner::fail(Output& out, std::string_view text) {
    std::string msg = label_;
    if (line_numbers_ && current_ > 0) msg += " Zeile " + std::to_string(current_);
    msg += ": ";
    msg += text;
    out.error(msg);
    waiting_.reset();
    state_ = State::Failed;
}

Runner::State Runner::step(Output& out) {
    if (state_ == State::Failed || state_ == State::Quit) return state_;
    if (waiting_) {
        ++waited_;
        if (!waiting_->poll()) {
            if (waiting_->timeout_frames() > 0 && waited_ >= waiting_->timeout_frames()) {
                fail(out, "Zeitüberschreitung nach " + std::to_string(waited_) + " Bildern: " + waiting_->message());
                return state_;
            }
            state_ = State::Waiting;
            return state_;
        }
        waiting_.reset();
    }
    for (;;) {
        const Script::Step line = script_.next(registry_, out, line_numbers_);
        if (line.kind == Script::Kind::Done) break;
        current_ = line.line;
        if (line.kind == Script::Kind::Failed) {
            fail(out, line.text);
            return state_;
        }
        if (line.kind == Script::Kind::Yield) {  // nächster Schleifendurchlauf im nächsten Bild bzw. Tick
            waiting_ = Outcome::pending([] { return true; }, 0, "Schleife");
            waited_ = 0;
            state_ = State::Waiting;
            return state_;
        }
        Result<ParsedLine> parsed = parse_line(line.text);
        if (!parsed) {
            fail(out, parsed.error() + ": " + line.text);
            return state_;
        }
        if (parsed->name.empty()) continue;
        std::string echo = "> ";
        if (line_numbers_) echo += "[" + std::to_string(line.line) + "] ";
        // Zeile ohne Kommentar und ohne Zeilenende wiedergeben.
        std::string_view shown = line.text;
        while (!shown.empty() && (shown.back() == '\r' || shown.back() == ' ' || shown.back() == '\t'))
            shown.remove_suffix(1);
        while (!shown.empty() && (shown.front() == ' ' || shown.front() == '\t')) shown.remove_prefix(1);
        echo += shown;
        out.line(echo);
        const Handler* h = registry_.find(parsed->name);
        if (!h) {
            fail(out, "unbekannter Befehl \"" + parsed->name + "\" (help listet alle)");
            return state_;
        }
        Outcome o = (*h)(parsed->args, out);
        switch (o.kind()) {
            case Outcome::Kind::Done:
                break;
            case Outcome::Kind::Failed:
                fail(out, o.message());
                return state_;
            case Outcome::Kind::Quit:
                quit_code_ = o.code();
                state_ = State::Quit;
                return state_;
            case Outcome::Kind::Pending:
                waiting_ = std::move(o);
                waited_ = 0;
                state_ = State::Waiting;
                return state_;
        }
    }
    state_ = State::Idle;
    return state_;
}

void Runner::abandon(std::string_view reason, Output& out) {
    if (state_ == State::Failed || state_ == State::Quit) return;
    if (!busy()) return;
    std::string what(reason);
    if (waiting_)
        what += " (wartet auf: " + waiting_->message() + ")";
    else if (script_.pending())
        what += " (nächste Zeile " + std::to_string(script_.next_line()) + ")";
    fail(out, what);
}

void Runner::clear() {
    script_.clear();
    waiting_.reset();
    waited_ = 0;
    state_ = State::Idle;
    quit_code_ = 0;
}

}  // namespace restta::debug
