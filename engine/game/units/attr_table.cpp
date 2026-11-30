#include "game/units/attr_table.h"

#include "core/text.h"

#include <cstdlib>
#include <string>

namespace restta::game::units {

// Format 0x56b428 (Nvidia-Exe, wörtlich aus der installierten StarshipTroopers.exe gelesen):
//   " %d    %d %d %d %d %d %d %f %d         %f %f %f %f %f %f %f %f %f     %f %f %f %f %f %f %f %f %f %f   %d   %d %d
//    %d %d %d %d %d %d"
// 37 Umwandlungen (17 %d, 20 %f). fn_4b0980 übergibt 37 Ziele (add esp, 0x9c nach dem sscanf = 39 Argumente).
// Die Flagspalte (Feld 29) wird mit %d gelesen. Der Einlesekern crt_input_54fe69 rechnet %d ohne Überlaufprüfung in
// 32 Bit (ival *= 10; ival += c - '0'; bei '-' ival = 0 - ival) und speichert die 32 Bit. 2684420160 ergibt also das
// Bitmuster 0xa0010040 (als int -1610547136); Werte bis 4294967295 kommen bitgleich an, größere modulo 2^32.
// Der Neubau liest die Spalte darum als uint32 mit derselben Rechnung.
namespace {

enum class Kind : uint8_t { Int, Float };

// Reihenfolge der Umwandlungen in 0x56b428.
constexpr Kind kind_of(int field) {
    if (field == 7) return Kind::Float;                   // ContextSensitiveValue
    if (field >= 9 && field <= 27) return Kind::Float;    // ACC .. ARRIVAL
    return Kind::Int;                                     // Type .. NumHarnessClips, Class, Flags, Verweise
}

constexpr bool is_digit(int c) { return c >= '0' && c <= '9'; }

bool valid_type(int32_t id) { return id >= 0 && id < kTypeCount; }

void note(Diagnostics* diag, int line, std::string text) {
    if (diag) diag->push_back(Diagnostic{line, "st_db_attr", std::move(text)});
}

}  // namespace

namespace detail {

void CrtScanner::skip_space() {
    while (pos_ < text_.size() && text::is_space(text_[pos_])) ++pos_;
}

bool CrtScanner::at_end() {
    skip_space();
    return pos_ >= text_.size();
}

CrtScanner::Got CrtScanner::scan_int(uint32_t& out) {
    skip_space();
    if (peek() < 0) return Got::End;
    bool negative = false;
    if (peek() == '-' || peek() == '+') {
        negative = peek() == '-';
        ++pos_;
    }
    uint32_t v = 0;
    int digits = 0;
    while (is_digit(peek())) {
        // ORIGINAL: keine Überlaufprüfung, Rechnung in 32 Bit (crt_input_54fe69).
        v = v * 10u + static_cast<uint32_t>(peek() - '0');
        ++pos_;
        ++digits;
    }
    if (digits == 0) return peek() < 0 ? Got::End : Got::Mismatch;
    out = negative ? 0u - v : v;
    return Got::Value;
}

CrtScanner::Got CrtScanner::scan_float(float& out) {
    skip_space();
    if (peek() < 0) return Got::End;
    std::string buf;
    if (peek() == '-' || peek() == '+') {
        buf.push_back(static_cast<char>(peek()));
        ++pos_;
    }
    int digits = 0;
    while (is_digit(peek())) {
        buf.push_back(static_cast<char>(peek()));
        ++pos_;
        ++digits;
    }
    if (peek() == '.') {  // Dezimalpunkt der C-Lokale (0x5ad9f0)
        buf.push_back('.');
        ++pos_;
        while (is_digit(peek())) {
            buf.push_back(static_cast<char>(peek()));
            ++pos_;
            ++digits;
        }
    }
    if (digits == 0) return peek() < 0 ? Got::End : Got::Mismatch;
    if (peek() == 'e' || peek() == 'E') {
        // Das 'e' wird auch ohne folgende Ziffern verbraucht; ohne Ziffern zählt nur die Mantisse.
        std::string exp = "e";
        ++pos_;
        if (peek() == '-' || peek() == '+') {
            exp.push_back(static_cast<char>(peek()));
            ++pos_;
        }
        int exp_digits = 0;
        while (is_digit(peek())) {
            exp.push_back(static_cast<char>(peek()));
            ++pos_;
            ++exp_digits;
        }
        if (exp_digits > 0) buf += exp;
    }
    // strtof rundet direkt auf float wie die float-Zuweisung des Originals; das Programm setzt kein Gebietsschema.
    out = std::strtof(buf.c_str(), nullptr);
    return Got::Value;
}

}  // namespace detail

const AttrRecord& AttrTable::operator[](TypeId id) const {
    static const AttrRecord kEmpty;
    const AttrRecord* r = find(id);
    return r ? *r : kEmpty;
}

const AttrRecord* AttrTable::find(TypeId id) const {
    if (!valid_type(id) || !present[static_cast<size_t>(id)]) return nullptr;
    return &rows[static_cast<size_t>(id)];
}

int AttrTable::count() const {
    int n = 0;
    for (bool p : present) n += p ? 1 : 0;
    return n;
}

Result<AttrTable> parse_db_attr(std::string_view text, Diagnostics* diag) {
    AttrTable t;
    size_t pos = 0;
    int line_no = 0;
    int32_t prev = -1;  // Kennung der Vorzeile, Start -1 ([esp+0x14] in fn_4b0980)
    int records = 0;

    for (;;) {
        // Zeile bis '\n' oder Dateiende (fgetc 0x54e4e8); '\r' bleibt in der Zeile.
        // ABWEICHUNG: keine Grenze von 2048 Byte (Stapelpuffer ohne Grenzprüfung im Original).
        if (pos >= text.size()) break;  // Dateiende: Zeile ohne Byte
        const size_t nl = text.find('\n', pos);
        const size_t end = nl == std::string_view::npos ? text.size() : nl;
        const std::string_view line = text.substr(pos, end - pos);
        pos = nl == std::string_view::npos ? text.size() : nl + 1;
        ++line_no;

        if (line.find("//") != std::string_view::npos) continue;  // strstr(zeile, "//"), 0x563db0
        if (line.empty()) {                                        // Zeichenzahl 0 (cmp esi, edi; jle)
            if (!text::trim(text.substr(pos)).empty())
                note(diag, line_no, "leere Zeile beendet das Lesen, danach folgen noch Zeilen");
            break;
        }

        uint32_t iv[kAttrMaxFields] = {};
        float fv[kAttrMaxFields] = {};
        detail::CrtScanner sc(line);
        int got = 0;
        bool input_end = false;
        for (int f = 0; f < kAttrMaxFields; ++f) {
            const auto r = kind_of(f) == Kind::Int ? sc.scan_int(iv[f]) : sc.scan_float(fv[f]);
            if (r == detail::CrtScanner::Got::Value) {
                ++got;
                continue;
            }
            input_end = r == detail::CrtScanner::Got::End;
            break;
        }
        if (got == 0 && input_end) {
            // ORIGINAL: Zeile nur aus Leerraum (etwa "\r" einer Leerzeile mit CRLF): sscanf liefert -1, der Vergleich
            // mit 0x1d ist vorzeichenlos (jc), die Zeile gilt als gelesen. Kennung und Werte bleiben die der Vorzeile,
            // es ändert sich nichts. Das Lesen geht weiter.
            continue;
        }
        if (got < kAttrMinFields) {
            note(diag, line_no, "nur " + std::to_string(got) + " Felder, weniger als 29: Lesen endet");
            break;
        }
        if (!sc.at_end()) note(diag, line_no, "Text nach Feld " + std::to_string(got) + " ignoriert");

        const auto id = static_cast<int32_t>(iv[0]);
        const bool fresh = id != prev;
        prev = id;
        if (!valid_type(id)) {
            // ABWEICHUNG: das Original prüft die Kennung nicht und schreibt außerhalb der Tabelle.
            note(diag, line_no, "Kennung " + std::to_string(id) + " außerhalb 0..213, Zeile übergangen");
            continue;
        }
        AttrRecord& r = t.rows[static_cast<size_t>(id)];
        if (fresh) {
            // ORIGINAL: Vergleich nur mit der Vorzeile. Kommt eine Kennung später noch einmal, wird ihr Satz neu
            // belegt (Liste +0x84 neu angelegt, Flags neu).
            if (t.present[static_cast<size_t>(id)])
                note(diag, line_no, "Kennung " + std::to_string(id) + " kommt erneut vor, Satz neu belegt");
            r = AttrRecord{};
            r.id = static_cast<TypeId>(id);
            r.flags = iv[28];  // +0x94 nur beim Anlegen (fn_4b0980, 0x495990)
            t.present[static_cast<size_t>(id)] = true;
        }
        // Werte: 30 Dwords nach +0xc, bei jeder Zeile (rep movsd).
        r.operator_kind = static_cast<int32_t>(iv[1]);
        r.rank = static_cast<int32_t>(iv[2]);
        r.grade_needed = static_cast<int32_t>(iv[3]);
        r.experience_value = static_cast<int32_t>(iv[4]);
        r.num_clips = static_cast<int32_t>(iv[5]);
        r.num_harness_clips = static_cast<int32_t>(iv[6]);
        r.context_value = fv[7];
        r.class_index = static_cast<int32_t>(iv[8]);
        float* const stats[kAttrStatCount] = {&r.stats.acc,   &r.stats.mor,   &r.stats.arm,     &r.stats.hp,
                                              &r.stats.range, &r.stats.psi,   &r.stats.spd,     &r.stats.str,
                                              &r.stats.ammo,  &r.stats.mass,  &r.stats.force,   &r.stats.size,
                                              &r.stats.ru,    &r.stats.nhr,   &r.stats.nhl,     &r.stats.intel,
                                              &r.stats.gnt,   &r.stats.ability, &r.stats.arrival};
        for (int k = 0; k < kAttrStatCount; ++k) *stats[k] = fv[9 + k];
        // Verweise: je weiterem Feld ein Eintrag an +0x84 (0x495990, got - 0x1d Stück).
        for (int k = kAttrMinFields; k < got; ++k) {
            const auto link = static_cast<int32_t>(iv[k]);
            if (!valid_type(link)) {
                // ABWEICHUNG: das Original nimmt die Adresse des Satzes ohne Bereichsprüfung.
                note(diag, line_no, "Verweis " + std::to_string(link) + " außerhalb 0..213 übergangen");
                continue;
            }
            r.links.push_back(static_cast<TypeId>(link));
        }
        ++records;
    }

    if (records == 0) return Error{"st_db_attr.txt: kein Datensatz gelesen"};
    const int n = t.count();
    if (n < kTypeCount) note(diag, 0, "nur " + std::to_string(n) + " von 214 Typen belegt");
    return t;
}

Result<AttrTable> load_db_attr(const files::FileSystem& fs, Diagnostics* diag) {
    const auto text = fs.read_text("units/st_db_attr.txt");  // 0x56b4b0, Modus "rb"
    if (!text) return Error{"units/st_db_attr.txt fehlt"};
    return parse_db_attr(*text, diag);
}

}  // namespace restta::game::units
