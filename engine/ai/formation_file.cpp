#include "ai/formation_file.h"

#include "core/text.h"
#include "data/scan.h"

#include <cmath>
#include <utility>

namespace restta::ai {

namespace {

void add(Diagnostics& diag, int line, const char* code, std::string text) {
    diag.push_back(Diagnostic{line, code, std::move(text)});
}

// " [ %s ] " (0x56b7fc): ein Feld genügt, die schließende Klammer prüft sscanf nicht mehr.
bool scan_section(std::string_view line, std::string& name) {
    data::Scanner s(line);
    s.space();
    s.literal('[');
    s.word(name);
    return s.fields() == 1;
}

// " Orientation [ %d ] = ( %f , %f , %f) " (0x56b7d4) bzw. " Offset [ ... " (0x56b7b0).
bool scan_vector(std::string_view line, std::string_view key, int& index, vec3& v) {
    data::Scanner s(line);
    s.space();
    s.literal(key);
    s.space();
    s.literal('[');
    s.i32(index);
    s.space();
    s.literal(']');
    s.space();
    s.literal('=');
    s.space();
    s.literal('(');
    s.f32(v.x);
    s.space();
    s.literal(',');
    s.f32(v.y);
    s.space();
    s.literal(',');
    s.f32(v.z);
    return s.fields() == 4;
}

// " Count = %d " (0x56b7a0).
bool scan_count(std::string_view line, int& count) {
    data::Scanner s(line);
    s.space();
    s.literal("Count");
    s.space();
    s.literal('=');
    s.i32(count);
    return s.fields() == 1;
}

// Zustand beim Lesen von formations.txt.
struct FormationReader {
    Diagnostics& diag;
    FormationFile file;
    // ORIGINAL: ein Puffer und ein Count für die ganze Datei, nur einmal vorbelegt (0x4991fc). Ein Abschnitt ohne
    // eigene Werte erbt Plätze und Count des vorigen.
    FormationSlot buffer[kFormationSlots];
    int count = 0;
    Formation cur;
    bool have = false;
    int line_no = 0;

    void finish();
    void read_line(std::string_view line);
    bool read_section(std::string_view line);
    bool read_vector(std::string_view line);
    bool read_count(std::string_view line);
};

void FormationReader::finish() {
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
}

bool FormationReader::read_section(std::string_view line) {
    std::string name;
    if (!scan_section(line, name)) return false;
    if (have) finish();
    have = true;
    cur.name = std::move(name);
    cur.line = line_no;
    cur.count = count;
    return true;
}

bool FormationReader::read_vector(std::string_view line) {
    int index = 0;
    vec3 v;
    const bool orient = scan_vector(line, "Orientation", index, v);
    const bool offset = !orient && scan_vector(line, "Offset", index, v);
    if (!orient && !offset) return false;
    if (!have) add(diag, line_no, "formation.orphan", "Zeile vor dem ersten Abschnitt");
    // ABWEICHUNG: Index außerhalb des Puffers wird übergangen (Original schreibt ohne Prüfung auf den Stapel).
    if (index < 0 || index >= kFormationSlots) {
        add(diag, line_no, "formation.index", "Index " + std::to_string(index) + " außerhalb 0..39");
        return true;
    }
    if (orient) {
        buffer[index].orientation = v;
        if (have) cur.orientation_indices.push_back(index);
    } else {
        buffer[index].offset = v;
        if (have) cur.offset_indices.push_back(index);
    }
    return true;
}

bool FormationReader::read_count(std::string_view line) {
    int c = 0;
    if (!scan_count(line, c)) return false;
    if (!have) add(diag, line_no, "formation.orphan", "Count vor dem ersten Abschnitt");
    count = c;
    if (have) {
        cur.count = c;
        cur.count_given = true;
    }
    return true;
}

void FormationReader::read_line(std::string_view line) {
    // ORIGINAL: file_read_line_497ef0 mit 0x100 Byte behält 255 Zeichen, der Rest der Zeile entfällt.
    if (line.size() > 255) {
        add(diag, line_no, "formation.long", "Zeile über 255 Zeichen gekürzt");
        line = line.substr(0, 255);
    }
    if (read_section(line) || read_vector(line) || read_count(line)) return;
    if (!text::trim(line).empty()) {
        std::string shown(text::trim(line));
        if (shown.size() > 80) shown = shown.substr(0, 80) + "...";
        add(diag, line_no, "formation.line", "Zeile übergangen: " + shown);
    }
}

}  // namespace

const Formation* FormationFile::find(std::string_view name) const {
    for (const Formation& f : formations) {
        if (f.name == name) return &f;
    }
    return nullptr;
}

Result<FormationFile> parse_formation_file(std::string_view text, Diagnostics* diag_out) {
    Diagnostics local;
    FormationReader reader{diag_out ? *diag_out : local};
    size_t pos = 0;
    while (pos < text.size()) {
        size_t end = text.find('\n', pos);
        if (end == std::string_view::npos) end = text.size();
        const std::string_view line = text.substr(pos, end - pos);
        pos = end + 1;
        ++reader.line_no;
        reader.read_line(line);
    }
    if (reader.have) reader.finish();
    if (reader.file.formations.empty()) return Error{"formations.txt ohne Abschnitt"};
    return std::move(reader.file);
}

Result<FormationFile> load_formation_file(const files::FileSystem& fs, Diagnostics* diag) {
    const auto text = fs.read_text("formations.txt");  // 0x56b880
    if (!text) return Error{"formations.txt fehlt"};
    return parse_formation_file(*text, diag);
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
