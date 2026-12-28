#include "core/text.h"

#include <charconv>
#include <cstdlib>

namespace restta::text {

namespace {

bool is_ini_space(char c) {
    return static_cast<unsigned char>(c) <= 0x20;
}

}  // namespace

bool is_space(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' || c == '\f';
}

std::string_view trim(std::string_view s) {
    while (!s.empty() && is_space(s.front())) s.remove_prefix(1);
    while (!s.empty() && is_space(s.back())) s.remove_suffix(1);
    return s;
}

std::string_view trim_ini(std::string_view s) {
    while (!s.empty() && is_ini_space(s.front())) s.remove_prefix(1);
    while (!s.empty() && is_ini_space(s.back())) s.remove_suffix(1);
    return s;
}

std::string_view unquote(std::string_view s) {
    if (s.size() >= 2 && s.front() == '"' && s.back() == '"') return s.substr(1, s.size() - 2);
    return s;
}

std::string upper(std::string_view s) {
    std::string out(s);
    for (char& ch : out)
        if (ch >= 'a' && ch <= 'z') ch = static_cast<char>(ch - 'a' + 'A');
    return out;
}

std::vector<std::string_view> split_ws(std::string_view s) {
    std::vector<std::string_view> out;
    TokenReader r(s);
    std::string_view t;
    while (r.next(t)) out.push_back(t);
    return out;
}

std::vector<std::string_view> split(std::string_view s, char sep) {
    std::vector<std::string_view> out;
    size_t start = 0;
    for (;;) {
        const size_t p = s.find(sep, start);
        out.push_back(s.substr(start, p == std::string_view::npos ? std::string_view::npos : p - start));
        if (p == std::string_view::npos) return out;
        start = p + 1;
    }
}

namespace {

template <typename T>
bool parse_integer(std::string_view s, T& out) {
    s = trim(s);
    if (!s.empty() && s.front() == '+') s.remove_prefix(1);
    if (s.empty()) return false;
    T v{};
    const auto r = std::from_chars(s.data(), s.data() + s.size(), v);
    if (r.ec != std::errc() || r.ptr != s.data() + s.size()) return false;
    out = v;
    return true;
}

// strtod statt from_chars: from_chars für Gleitkomma fehlt in älteren libc++ (macOS). Das Programm setzt nie ein
// Gebietsschema, strtod sieht also immer "C" mit Dezimalpunkt.
bool parse_real(std::string_view s, double& out) {
    s = trim(s);
    if (s.empty() || s.size() >= 64) return false;
    char buf[64];
    s.copy(buf, s.size());
    buf[s.size()] = 0;
    char* end = nullptr;
    const double v = std::strtod(buf, &end);
    if (end != buf + s.size()) return false;
    out = v;
    return true;
}

}  // namespace

bool parse_int(std::string_view s, int32_t& out) {
    return parse_integer(s, out);
}
bool parse_i64(std::string_view s, int64_t& out) {
    return parse_integer(s, out);
}
bool parse_u32(std::string_view s, uint32_t& out) {
    s = trim(s);
    if (!s.empty() && s.front() == '-') return false;
    return parse_integer(s, out);
}

bool parse_double(std::string_view s, double& out) {
    return parse_real(s, out);
}
bool parse_float(std::string_view s, float& out) {
    double d = 0;
    if (!parse_real(s, d)) return false;
    out = static_cast<float>(d);
    return true;
}

bool parse_section(std::string_view line, std::string_view& name) {
    line = trim(line);
    if (line.size() < 2 || line.front() != '[' || line.back() != ']') return false;
    name = trim(line.substr(1, line.size() - 2));
    return true;
}

bool parse_key_value(std::string_view line, std::string_view& key, std::string_view& value) {
    const size_t eq = line.find('=');
    if (eq == std::string_view::npos) return false;
    key = trim(line.substr(0, eq));
    value = trim(line.substr(eq + 1));
    return true;
}

bool LineReader::next(std::string_view& line) {
    if (pos_ >= text_.size()) return false;
    size_t end = pos_;
    while (end < text_.size() && text_[end] != '\n' && text_[end] != '\r') ++end;
    line = text_.substr(pos_, end - pos_);
    if (end < text_.size()) {
        if (text_[end] == '\r' && end + 1 < text_.size() && text_[end + 1] == '\n') ++end;
        ++end;
    }
    pos_ = end;
    ++line_;
    return true;
}

bool LineReader::next_data(std::string_view& line) {
    while (next(line)) {
        if (trim(line).empty() || line.find("//") != std::string_view::npos) continue;
        return true;
    }
    return false;
}

bool TokenReader::next(std::string_view& token) {
    while (pos_ < text_.size() && is_space(text_[pos_])) ++pos_;
    if (pos_ >= text_.size()) return false;
    const size_t start = pos_;
    while (pos_ < text_.size() && !is_space(text_[pos_])) ++pos_;
    token = text_.substr(start, pos_ - start);
    return true;
}

bool TokenReader::next_int(int32_t& out) {
    std::string_view t;
    return next(t) && parse_int(t, out);
}

bool TokenReader::next_u32(uint32_t& out) {
    std::string_view t;
    return next(t) && parse_u32(t, out);
}

bool TokenReader::next_float(float& out) {
    std::string_view t;
    return next(t) && parse_float(t, out);
}

bool TokenReader::at_end() {
    while (pos_ < text_.size() && is_space(text_[pos_])) ++pos_;
    return pos_ >= text_.size();
}

}  // namespace restta::text
