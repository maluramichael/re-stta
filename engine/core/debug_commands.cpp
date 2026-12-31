// Befehle der Debug-Schnittstelle (core/debug_commands.h).
#include "core/debug_commands.h"

#include <algorithm>
#include <cctype>
#include <climits>
#include <cstdarg>
#include <cstdio>
#include <memory>
#include <ranges>

namespace restta::debug {

namespace {

// Platz des aktiven Registers. ABWEICHUNG von architektur.md 6, Begründung im Kopf des Headers.
Registry*& active_slot() {
    static constinit Registry* slot = nullptr;
    return slot;
}

constexpr bool kPlainLine = false;
constexpr bool kErrorLine = true;

bool is_blank(char c) {
    return c == ' ' || c == '\t';
}

// UTF-8-Kennung (BOM) am Anfang und Zeilenende weg.
std::string_view strip_line(std::string_view line) {
    if (line.size() >= 3 && static_cast<uint8_t>(line[0]) == 0xef && static_cast<uint8_t>(line[1]) == 0xbb &&
        static_cast<uint8_t>(line[2]) == 0xbf)
        line.remove_prefix(3);
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) line.remove_suffix(1);
    return line;
}

// Wort in Anführungszeichen; line[i] ist das öffnende, danach steht i hinter dem schließenden. Darin gelten \" und \\.
Result<std::string> read_quoted(std::string_view line, size_t& i) {
    std::string word;
    ++i;
    while (i < line.size()) {
        const char c = line[i];
        if (c == '\\' && i + 1 < line.size() && (line[i + 1] == '"' || line[i + 1] == '\\')) {
            word += line[i + 1];
            i += 2;
            continue;
        }
        if (c == '"') {
            ++i;
            if (i < line.size() && !is_blank(line[i]))
                return Error{"Zeichen direkt hinter dem schließenden Anführungszeichen"};
            return word;
        }
        word += c;
        ++i;
    }
    return Error{"Anführungszeichen ohne Ende"};
}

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

// The value of c as a digit of base 10 or 16, -1 if it is none.
int digit_value(char c, int base) {
    if (c >= '0' && c <= '9') return c - '0';
    if (base != 16) return -1;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

}  // namespace

bool parse_int(std::string_view s, int& out) {
    if (s.empty()) return false;
    const bool neg = s[0] == '-';
    if (neg || s[0] == '+') s.remove_prefix(1);
    int base = 10;
    if (s.size() > 1 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        base = 16;
        s.remove_prefix(2);
    }
    if (s.empty()) return false;
    long long v = 0;
    for (const char c : s) {
        const int d = digit_value(c, base);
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

// Args

void Args::push(std::string word, bool quoted) {
    words_.push_back(std::move(word));
    quoted_.push_back(quoted);
}

const std::string& Args::operator[](size_t i) const {
    static const std::string no_word;
    return i < words_.size() ? words_[i] : no_word;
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

// Zeile zerlegen

Result<ParsedLine> parse_line(std::string_view line) {
    line = strip_line(line);
    ParsedLine out;
    bool have_name = false;
    size_t i = 0;
    while (i < line.size()) {
        while (i < line.size() && is_blank(line[i])) ++i;
        if (i >= line.size()) break;
        if (line[i] == '#') break;  // Kommentar bis zum Ende
        std::string word;
        const bool quoted = line[i] == '"';
        if (quoted) {
            Result<std::string> q = read_quoted(line, i);
            if (!q) return Error{q.error()};
            word = q.take();
        } else {
            while (i < line.size() && !is_blank(line[i])) word += line[i++];
        }
        if (have_name) {
            out.args.push(std::move(word), quoted);
            continue;
        }
        out.name = lower(word);
        have_name = true;
        if (out.name.empty()) return Error{"leerer Befehlsname"};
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

// Output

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
        emit(part, kPlainLine);
        if (nl == std::string_view::npos) break;
        start = nl + 1;
    }
}

void Output::error(std::string_view text) {
    emit("FEHLER: " + std::string(text), kErrorLine);
}

void Output::print(const char* fmt, ...) {
    char buf[2048];
    va_list ap{};
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    line(buf);
}

// Outcome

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

// Registry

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
    for (const Target& t : std::views::reverse(targets_)) {
        if (t.kind != kind) continue;
        kind_known = true;
        error.clear();
        std::optional<Point> p = t.resolver ? t.resolver(word.substr(colon + 1), error) : std::nullopt;
        if (!p && error.empty()) error = "Ziel " + std::string(word) + " nicht gefunden";
        return p;
    }
    return std::nullopt;
}

std::vector<Registry::Info> Registry::targets() const {
    std::vector<Info> out;
    for (const Target& t : std::views::reverse(targets_)) {
        if (std::any_of(out.begin(), out.end(), [&](const Info& i) { return i.name == t.kind; })) continue;
        out.push_back({t.kind, t.usage});
    }
    std::sort(out.begin(), out.end(), [](const Info& a, const Info& b) { return a.name < b.name; });
    return out;
}

const Handler* Registry::find(std::string_view name) const {
    const std::string n = lower(name);
    for (const Entry& e : std::views::reverse(entries_))
        if (e.name == n) return &e.handler;
    return nullptr;
}

std::vector<Registry::Info> Registry::list() const {
    std::vector<Info> out;
    for (const Entry& e : std::views::reverse(entries_)) {
        if (std::any_of(out.begin(), out.end(), [&](const Info& i) { return i.name == e.name; })) continue;
        out.push_back({e.name, e.usage});
    }
    std::sort(out.begin(), out.end(), [](const Info& a, const Info& b) { return a.name < b.name; });
    return out;
}

Registry* active() {
    return active_slot();
}
void set_active(Registry* registry) {
    active_slot() = registry;
}

// Runner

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
    static const std::string nothing;
    return waiting_ ? waiting_->message() : nothing;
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

bool Runner::poll_waiting(Output& out) {
    if (!waiting_) return true;
    ++waited_;
    if (waiting_->poll()) {
        waiting_.reset();
        return true;
    }
    if (waiting_->timeout_frames() > 0 && waited_ >= waiting_->timeout_frames()) {
        fail(out, "Zeitüberschreitung nach " + std::to_string(waited_) + " Bildern: " + waiting_->message());
        return false;
    }
    state_ = State::Waiting;
    return false;
}

void Runner::wait_for(Outcome o) {
    waiting_ = std::move(o);
    waited_ = 0;
    state_ = State::Waiting;
}

std::string Runner::echo_text(const Script::Step& line) const {
    std::string echo = "> ";
    if (line_numbers_) echo += "[" + std::to_string(line.line) + "] ";
    // Zeile ohne Kommentar und ohne Zeilenende wiedergeben.
    std::string_view shown = line.text;
    while (!shown.empty() && (shown.back() == '\r' || shown.back() == ' ' || shown.back() == '\t'))
        shown.remove_suffix(1);
    while (!shown.empty() && (shown.front() == ' ' || shown.front() == '\t')) shown.remove_prefix(1);
    echo += shown;
    return echo;
}

bool Runner::run(const Script::Step& line, Output& out) {
    if (line.kind == Script::Kind::Failed) {
        fail(out, line.text);
        return false;
    }
    if (line.kind == Script::Kind::Yield) {  // nächster Schleifendurchlauf im nächsten Bild bzw. Tick
        wait_for(Outcome::pending([] { return true; }, 0, "Schleife"));
        return false;
    }
    const Result<ParsedLine> parsed = parse_line(line.text);
    if (!parsed) {
        fail(out, parsed.error() + ": " + line.text);
        return false;
    }
    if (parsed->name.empty()) return true;
    out.line(echo_text(line));
    const Handler* h = registry_.find(parsed->name);
    if (!h) {
        fail(out, "unbekannter Befehl \"" + parsed->name + "\" (help listet alle)");
        return false;
    }
    return finish((*h)(parsed->args, out), out);
}

bool Runner::finish(Outcome o, Output& out) {
    switch (o.kind()) {
        case Outcome::Kind::Done:
            return true;
        case Outcome::Kind::Failed:
            fail(out, o.message());
            return false;
        case Outcome::Kind::Quit:
            quit_code_ = o.code();
            state_ = State::Quit;
            return false;
        case Outcome::Kind::Pending:
            wait_for(std::move(o));
            return false;
    }
    return true;
}

Runner::State Runner::step(Output& out) {
    if (state_ == State::Failed || state_ == State::Quit) return state_;
    if (!poll_waiting(out)) return state_;
    for (;;) {
        const Script::Step line = script_.next(registry_, out, line_numbers_);
        if (line.kind == Script::Kind::Done) break;
        current_ = line.line;
        if (!run(line, out)) return state_;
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
