// Text-Leser für die Tabellen und INI-artigen Dateien des Spiels. Arbeitet auf Bytes (Latin-1, keine Umwandlung).
//
// Belegte Eigenheiten der Dateien (docs/formate.md, docs/locale.md, Installation des Spiels):
// - Zeilenenden \r\n (localedata.eng), Leerzeichen am Zeilenende (units/st_db_attr.txt, units/st_promote.txt).
// - Kommentarzeilen: Der Lader von st_db_attr.txt (0x4b0980) überspringt jede Zeile, die "//" irgendwo enthält
// (strstr).
// - Zahlen getrennt durch beliebigen Leerraum, auch über Zeilen hinweg (ST_WeaponMods.txt, Lader 0x495d00, fscanf).
// - INI-Form: "[LocaleStrings]", "line14=Text" (localedata.eng), "Name=\"...\"" (Spielstand .plt).
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace restta::text {

bool is_space(char c);
std::string_view trim(std::string_view s);
// Wie trim, aber jedes Byte bis 0x20 gilt als Leerraum (auch Steuerzeichen), wie bei den INI-Dateien des Originals.
std::string_view trim_ini(std::string_view s);
// Umschließende Anführungszeichen entfernen ("abc" -> abc), sonst unverändert.
std::string_view unquote(std::string_view s);
// ASCII letters in upper case, every other byte as it is.
std::string upper(std::string_view s);

std::vector<std::string_view> split_ws(std::string_view s);
std::vector<std::string_view> split(std::string_view s, char sep);  // leere Felder bleiben erhalten

// Ganzes Feld muss passen (nach trim), sonst false und out unverändert. '+' am Anfang erlaubt wie bei scanf.
bool parse_int(std::string_view s, int32_t& out);
bool parse_i64(std::string_view s, int64_t& out);
bool parse_u32(std::string_view s, uint32_t& out);
bool parse_float(std::string_view s, float& out);  // Dezimalpunkt, unabhängig vom Gebietsschema
bool parse_double(std::string_view s, double& out);

// "[Name]" -> Name (getrimmt).
bool parse_section(std::string_view line, std::string_view& name);
// "key=value" -> beides getrimmt; false ohne '='.
bool parse_key_value(std::string_view line, std::string_view& key, std::string_view& value);

// Zeilenweise: \n, \r\n und einzelnes \r beenden eine Zeile; die Zeile kommt ohne Zeilenende.
class LineReader {
public:
    explicit LineReader(std::string_view text) : text_(text) {}
    bool next(std::string_view& line);
    // Wie next, überspringt aber leere Zeilen (nach trim) und Zeilen, die "//" enthalten.
    bool next_data(std::string_view& line);
    int line_number() const { return line_; }  // 1-basiert, Nummer der zuletzt gelieferten Zeile
    bool at_end() const { return pos_ >= text_.size(); }

private:
    std::string_view text_;
    size_t pos_ = 0;
    int line_ = 0;
};

// Wörter getrennt durch Leerraum, über Zeilen hinweg (wie fscanf mit %d/%f).
class TokenReader {
public:
    explicit TokenReader(std::string_view text) : text_(text) {}
    bool next(std::string_view& token);
    bool next_int(int32_t& out);
    bool next_u32(uint32_t& out);
    bool next_float(float& out);
    bool at_end();  // nur noch Leerraum
    size_t pos() const { return pos_; }

private:
    std::string_view text_;
    size_t pos_ = 0;
};

}  // namespace restta::text
