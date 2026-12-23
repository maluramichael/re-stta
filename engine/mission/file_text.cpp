// Shared pieces of the mission text file readers (file_text.h).
#include "mission/file_text.h"

#include <cstdio>

namespace restta::mission::file_text {

void add(Diagnostics* diag, int line, const char* code, std::string text) {
    if (diag) diag->push_back({line, code, std::move(text)});
}

std::string printable(std::string_view s) {
    std::string out;
    for (const char c : s) {
        const auto u = static_cast<unsigned char>(c);
        if (c == '\r') {
            out += "\\r";
        } else if (c == '\t') {
            out += "\\t";
        } else if (u < 0x20) {
            char hex[8];
            std::snprintf(hex, sizeof hex, "\\x%02x", u);
            out += hex;
        } else {
            out += c;
        }
    }
    return out;
}

void check_radix(std::string_view rest, int line, Diagnostics* diag, const char* code) {
    size_t i = 0;
    while (i < rest.size() && data::crt_isspace(rest[i])) ++i;
    if (i < rest.size() && (rest[i] == '+' || rest[i] == '-')) ++i;
    if (i + 1 < rest.size() && rest[i] == '0') {
        const char n = rest[i + 1];
        if ((n >= '0' && n <= '9') || n == 'x' || n == 'X')
            add(diag, line, code, "%i mit Präfix wird dezimal gelesen: " + printable(rest));
    }
}

}  // namespace restta::mission::file_text
