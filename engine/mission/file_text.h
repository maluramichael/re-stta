// Shared pieces of the mission text file readers (bughole_file.cpp, mission_files.cpp, unit_data_file.cpp,
// bug_data_file.cpp): diagnostics, the "C" locale tolower, prefix compare and the "%s = " head of the sscanf formats.
#pragma once

#include "core/result.h"
#include "data/scan.h"

#include <string>
#include <string_view>

namespace restta::mission::file_text {

// Diagnostic with line and code; nothing without diag.
void add(Diagnostics* diag, int line, const char* code, std::string text);

// Control characters made visible for diagnostics ("\r" instead of the byte).
std::string printable(std::string_view s);

// tolower 0x54e2c2 in the "C" locale: only A to Z.
inline char lower(char c) {
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
}

// strncmp(s, prefix, strlen(prefix)) == 0 for a C string s without a null byte.
inline bool starts_with(std::string_view s, std::string_view prefix) {
    return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0;
}

// C string: up to the first null byte.
inline std::string_view c_text(std::string_view s) {
    const size_t n = s.find('\0');
    return n == std::string_view::npos ? s : s.substr(0, n);
}

// "%s = " of the format: keyword, white space, '=', white space.
inline data::Scanner& key_eq(data::Scanner& sc, std::string& name) {
    return sc.word(name).space().literal('=').space();
}

// %i of the CRT takes the radix from the prefix (0x: 16, 0: 8). data/scan.h has no reader for that; the engine reads
// decimal. ABWEICHUNG only with a leading 0 before a digit or x, which this check reports under code (it does not
// occur in the installation, data test).
void check_radix(std::string_view rest, int line, Diagnostics* diag, const char* code);

}  // namespace restta::mission::file_text
