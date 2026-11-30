#include "ai/formation_file.h"

#include "core/text.h"

#include <cmath>

namespace restta::ai {

namespace {

// sscanf-Regeln der MSVC-CRT für die vier Formate des Lesers (wie in nav/nav_file.cpp; zusammenlegen, sobald es einen
// gemeinsamen CRT-Leser gibt). fields() entspricht dem Rückgabewert von sscanf.
class Scan {
public:
    explicit Scan(std::string_view s) : s_(s) {}

    int fields() const { return fields_; }

    void ws() {
        while (pos_ < s_.size() && text::is_space(s_[pos_])) ++pos_;
    }
    void lit(char c) {
        if (failed_) return;
        if (pos_ < s_.size() && s_[pos_] == c) {
            ++pos_;
        } else {
            failed_ = true;
        }
    }
    void word(std::string_view w) {
        for (char c : w) lit(c);
    }
    void integer(int& out) {
        if (failed_) return;
        ws();
        size_t p = pos_;
        bool neg = false;
        if (p < s_.size() && (s_[p] == '+' || s_[p] == '-')) neg = s_[p++] == '-';
        const size_t digits = p;
        uint32_t v = 0;
        while (p < s_.size() && is_digit(s_[p])) v = v * 10u + static_cast<uint32_t>(s_[p++] - '0');
        if (p == digits) {
            failed_ = true;
            return;
        }
        pos_ = p;
        out = static_cast<int>(neg ? 0u - v : v);
        ++fields_;
    }
    void real(float& out) {
        if (failed_) return;
        ws();
        size_t p = pos_;
        if (p < s_.size() && (s_[p] == '+' || s_[p] == '-')) ++p;
        size_t mant = 0;
        while (p < s_.size() && is_digit(s_[p])) {
            ++p;
            ++mant;
        }
        if (p < s_.size() && s_[p] == '.') {
            ++p;
            while (p < s_.size() && is_digit(s_[p])) {
                ++p;
                ++mant;
            }
        }
        if (mant == 0) {
            failed_ = true;
            return;
        }
        if (p < s_.size() && (s_[p] == 'e' || s_[p] == 'E')) {
            size_t q = p + 1;
            if (q < s_.size() && (s_[q] == '+' || s_[q] == '-')) ++q;
            if (q < s_.size() && is_digit(s_[q])) {
                while (q < s_.size() && is_digit(s_[q])) ++q;
                p = q;
            }
        }
        float v = 0;
        if (!text::parse_float(s_.substr(pos_, p - pos_), v)) {
            failed_ = true;
            return;
        }
        pos_ = p;
        out = v;
        ++fields_;
    }
    void str(std::string& out) {
        if (failed_) return;
        ws();
        const size_t start = pos_;
        while (pos_ < s_.size() && !text::is_space(s_[pos_])) ++pos_;
        if (pos_ == start) {
            failed_ = true;
            return;
        }
        out.assign(s_.substr(start, pos_ - start));
        ++fields_;
    }

private:
    static bool is_digit(char c) { return c >= '0' && c <= '9'; }

    std::string_view s_;
    size_t pos_ = 0;
    int fields_ = 0;
    bool failed_ = false;
};

void add(Diagnostics& diag, int line, const char* code, std::string text) {
    diag.push_back(Diagnostic{line, code, std::move(text)});
}

// " [ %s ] " (0x56b7fc): ein Feld genügt, die schließende Klammer prüft sscanf nicht mehr.
bool scan_section(std::string_view line, std::string& name) {
    Scan s(line);
    s.ws();
    s.lit('[');
    s.str(name);
    return s.fields() == 1;
}

// " Orientation [ %d ] = ( %f , %f , %f) " (0x56b7d4) bzw. " Offset [ ... " (0x56b7b0).
bool scan_vector(std::string_view line, std::string_view key, int& index, vec3& v) {
    Scan s(line);
    s.ws();
    s.word(key);
    s.ws();
    s.lit('[');
    s.integer(index);
    s.ws();
    s.lit(']');
    s.ws();
    s.lit('=');
    s.ws();
    s.lit('(');
    s.real(v.x);
    s.ws();
    s.lit(',');
    s.real(v.y);
    s.ws();
    s.lit(',');
    s.real(v.z);
    return s.fields() == 4;
}

// " Count = %d " (0x56b7a0).
bool scan_count(std::string_view line, int& count) {
    Scan s(line);
    s.ws();
    s.word("Count");
    s.ws();
    s.lit('=');
    s.integer(count);
    return s.fields() == 1;
}

}  // namespace

const Formation* FormationFile::find(std::string_view name) const {
    for (const Formation& f : formations) {
        if (f.name == name) return &f;
    }
    return nullptr;
}

FormationFile parse_formation_file(std::string_view text, Diagnostics& diag) {
    FormationFile file;
    // ORIGINAL: ein Puffer und ein Count für die ganze Datei, nur einmal vorbelegt (0x4991fc). Ein Abschnitt ohne eigene
    // Werte erbt Plätze und Count des vorigen.
    FormationSlot buffer[kFormationSlots];
    int count = 0;
    Formation cur;
    bool have = false;

    const auto finish = [&]() {
        // ABWEICHUNG: Count auf 0..40 begrenzt; das Original kopiert Count * 0x20 Byte ab dem Puffer (0x499cd0).
        int n = cur.count;
        if (n < 0 || n > kFormationSlots) {
            add(diag, cur.line, "formation.count",
                "Formation " + cur.name + ": Count " + std::to_string(n) + " außerhalb 0..40");
            n = n < 0 ? 0 : kFormationSlots;
        }
        cur.slots.assign(buffer, buffer + n);
        file.formations.push_back(std::move(cur));
        cur = Formation{};
    };

    size_t pos = 0;
    int line_no = 0;
    while (pos < text.size()) {
        size_t end = text.find('\n', pos);
        if (end == std::string_view::npos) end = text.size();
        std::string_view line = text.substr(pos, end - pos);
        pos = end + 1;
        ++line_no;
        // ORIGINAL: file_read_line_497ef0 mit 0x100 Byte behält 255 Zeichen, der Rest der Zeile entfällt.
        if (line.size() > 255) {
            add(diag, line_no, "formation.long", "Zeile über 255 Zeichen gekürzt");
            line = line.substr(0, 255);
        }

        std::string name;
        int index = 0;
        vec3 v;
        if (scan_section(line, name)) {
            if (have) finish();
            have = true;
            cur.name = std::move(name);
            cur.line = line_no;
            cur.count = count;
            continue;
        }
        const bool orient = scan_vector(line, "Orientation", index, v);
        const bool offset = !orient && scan_vector(line, "Offset", index, v);
        if (orient || offset) {
            if (!have) add(diag, line_no, "formation.orphan", "Zeile vor dem ersten Abschnitt");
            // ABWEICHUNG: Index außerhalb des Puffers wird übergangen (Original schreibt ohne Prüfung auf den Stapel).
            if (index < 0 || index >= kFormationSlots) {
                add(diag, line_no, "formation.index", "Index " + std::to_string(index) + " außerhalb 0..39");
                continue;
            }
            if (orient) {
                buffer[index].orientation = v;
                if (have) cur.orientation_indices.push_back(index);
            } else {
                buffer[index].offset = v;
                if (have) cur.offset_indices.push_back(index);
            }
            continue;
        }
        int c = 0;
        if (scan_count(line, c)) {
            if (!have) add(diag, line_no, "formation.orphan", "Count vor dem ersten Abschnitt");
            count = c;
            if (have) {
                cur.count = c;
                cur.count_given = true;
            }
            continue;
        }
        if (!text::trim(line).empty()) {
            std::string shown(text::trim(line));
            if (shown.size() > 80) shown = shown.substr(0, 80) + "...";
            add(diag, line_no, "formation.line", "Zeile übergangen: " + shown);
        }
    }
    if (have) finish();
    return file;
}

void prepare_formation(Formation& formation) {
    // ABWEICHUNG: ohne Plätze keine Wirkung (das Original liest Platz 0 auch bei Count 0).
    if (formation.slots.empty()) return;
    const vec3 ref = formation.slots[0].offset;
    for (FormationSlot& s : formation.slots) {
        // vec3_normalize_53ca50: Länge im Quadrat gleich 0 (0x55c324) bleibt unverändert, sonst mal 1 / Länge.
        vec3& o = s.orientation;
        const float len2 = o.x * o.x + o.y * o.y + o.z * o.z;
        if (len2 != 0.0f) o *= 1.0f / std::sqrt(len2);
        s.offset -= ref;
    }
}

}  // namespace restta::ai
