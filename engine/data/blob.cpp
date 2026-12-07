#include "data/blob.h"

#include "core/binary.h"

namespace restta::data {

Result<std::span<const uint8_t>> sized_payload(std::span<const uint8_t> file) {
    if (file.size() < kSizeWordBytes) return Error{"Datei kürzer als das Längenwort"};
    const uint32_t word = load_le32(file.data());
    if (word < kSizeWordBytes) return Error{"Längenwort kleiner als 4: " + std::to_string(word)};
    if (word > file.size())
        return Error{"Längenwort " + std::to_string(word) + " größer als die Datei (" + std::to_string(file.size()) +
                     " Byte)"};
    // ORIGINAL: Wort 4 (keine Nutzdaten) scheitert im Original, weil fread(buf, 0, 1, f) 0 liefert und beide Lader
    // (0x534780 prüft != 0, 0x5346f0 prüft == 1) das als Fehler nehmen.
    if (word == kSizeWordBytes) return Error{"keine Nutzdaten (Längenwort 4)"};
    return file.subspan(kSizeWordBytes, word - kSizeWordBytes);
}

namespace {

bool is_separator(char c) {
    return c == '/' || c == '\\';
}

// Beginn des Dateinamens (nach dem letzten Trenner oder dem Laufwerk) und Beginn der Endung (letzter '.' im
// Dateinamen, sonst Ende), wie _splitpath.
void split_name(std::string_view path, size_t& name_begin, size_t& ext_begin) {
    name_begin = 0;
    for (size_t i = 0; i < path.size(); ++i)
        if (is_separator(path[i]) || (path[i] == ':' && i == 1)) name_begin = i + 1;
    ext_begin = path.size();
    for (size_t i = path.size(); i > name_begin; --i) {
        if (path[i - 1] == '.') {
            ext_begin = i - 1;
            break;
        }
    }
}

}  // namespace

std::string pdo_path_for(std::string_view pow_path) {
    size_t name_begin = 0, ext_begin = 0;
    split_name(pow_path, name_begin, ext_begin);
    std::string out(pow_path.substr(0, ext_begin));
    out += ".pdo";  // _makepath setzt den Punkt vor "pdo" (0x5aca0c)
    return out;
}

std::string model_name_for(std::string_view path) {
    size_t name_begin = 0, ext_begin = 0;
    split_name(path, name_begin, ext_begin);
    return std::string(path.substr(name_begin, ext_begin - name_begin));
}

}  // namespace restta::data
