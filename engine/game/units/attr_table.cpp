#include "game/units/attr_table.h"

#include "core/text.h"
#include "data/scan.h"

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
    if (field == 7) return Kind::Float;                 // ContextSensitiveValue
    if (field >= 9 && field <= 27) return Kind::Float;  // ACC .. ARRIVAL
    return Kind::Int;                                   // Type .. NumHarnessClips, Class, Flags, Verweise
}

void note(Diagnostics* diag, int line, std::string text) {
    if (diag) diag->push_back(Diagnostic{line, "st_db_attr", std::move(text)});
}

// Meldungen zu einer Zeile.
struct LineNote {
    Diagnostics* diag = nullptr;
    int line = 0;
    void operator()(std::string text) const { note(diag, line, std::move(text)); }
};

// Ergebnis des sscanf einer Zeile.
struct RowFields {
    uint32_t iv[kAttrMaxFields] = {};
    float fv[kAttrMaxFields] = {};
    int got = 0;
    int result = 0;
    bool at_end = false;
};

// Zeile bis '\n' oder Dateiende (fgetc 0x54e4e8); '\r' bleibt in der Zeile.
std::string_view next_line(std::string_view text, size_t& pos) {
    const size_t nl = text.find('\n', pos);
    const size_t end = nl == std::string_view::npos ? text.size() : nl;
    const std::string_view line = text.substr(pos, end - pos);
    pos = nl == std::string_view::npos ? text.size() : nl + 1;
    return line;
}

RowFields scan_row(std::string_view line) {
    RowFields row;
    data::Scanner sc(line);
    for (int f = 0; f < kAttrMaxFields && !sc.failed(); ++f) {
        if (kind_of(f) == Kind::Int) {
            sc.u32_wrap(row.iv[f]);
        } else {
            sc.f32(row.fv[f]);
        }
    }
    row.got = sc.fields();
    row.result = sc.result();
    row.at_end = sc.at_end();
    return row;
}

// Werte: 30 Dwords nach +0xc, bei jeder Zeile (rep movsd); danach die Verweise.
void store_values(AttrRecord& r, const RowFields& row, const LineNote& at) {
    r.operator_kind = static_cast<int32_t>(row.iv[1]);
    r.rank = static_cast<int32_t>(row.iv[2]);
    r.grade_needed = static_cast<int32_t>(row.iv[3]);
    r.experience_value = static_cast<int32_t>(row.iv[4]);
    r.num_clips = static_cast<int32_t>(row.iv[5]);
    r.num_harness_clips = static_cast<int32_t>(row.iv[6]);
    r.context_value = row.fv[7];
    r.class_index = static_cast<int32_t>(row.iv[8]);
    float* const stats[kAttrStatCount] = {
        &r.stats.acc, &r.stats.mor,   &r.stats.arm,  &r.stats.hp,      &r.stats.range,  &r.stats.psi, &r.stats.spd,
        &r.stats.str, &r.stats.ammo,  &r.stats.mass, &r.stats.force,   &r.stats.size,   &r.stats.ru,  &r.stats.nhr,
        &r.stats.nhl, &r.stats.intel, &r.stats.gnt,  &r.stats.ability, &r.stats.arrival};
    for (int k = 0; k < kAttrStatCount; ++k) *stats[k] = row.fv[9 + k];
    // Verweise: je weiterem Feld ein Eintrag an +0x84 (0x495990, got - 0x1d Stück).
    for (int k = kAttrMinFields; k < row.got; ++k) {
        const auto link = static_cast<int32_t>(row.iv[k]);
        if (!valid_type(link)) {
            // ABWEICHUNG: das Original nimmt die Adresse des Satzes ohne Bereichsprüfung.
            at("Verweis " + std::to_string(link) + " außerhalb 0..213 übergangen");
            continue;
        }
        r.links.push_back(static_cast<TypeId>(link));
    }
}

// Eine gelesene Zeile in die Tabelle; false, wenn die Kennung außerhalb liegt (Zeile zählt nicht).
bool apply_row(AttrTable& t, const RowFields& row, const LineNote& at, int32_t& prev) {
    const auto id = static_cast<int32_t>(row.iv[0]);
    const bool fresh = id != prev;
    prev = id;
    if (!valid_type(id)) {
        // ABWEICHUNG: das Original prüft die Kennung nicht und schreibt außerhalb der Tabelle.
        at("Kennung " + std::to_string(id) + " außerhalb 0..213, Zeile übergangen");
        return false;
    }
    AttrRecord& r = t.rows[static_cast<size_t>(id)];
    if (fresh) {
        // ORIGINAL: Vergleich nur mit der Vorzeile. Kommt eine Kennung später noch einmal, wird ihr Satz neu
        // belegt (Liste +0x84 neu angelegt, Flags neu).
        if (t.present[static_cast<size_t>(id)])
            at("Kennung " + std::to_string(id) + " kommt erneut vor, Satz neu belegt");
        r = AttrRecord{};
        r.id = static_cast<TypeId>(id);
        r.flags = row.iv[28];  // +0x94 nur beim Anlegen (fn_4b0980, 0x495990)
        t.present[static_cast<size_t>(id)] = true;
    }
    store_values(r, row, at);
    return true;
}

}  // namespace

const AttrRecord& AttrTable::operator[](TypeId id) const {
    static const AttrRecord empty;
    const AttrRecord* r = find(id);
    return r ? *r : empty;
}

const AttrRecord* AttrTable::find(TypeId id) const {
    if (!valid_type(id) || !present[static_cast<size_t>(id)]) return nullptr;
    return &rows[static_cast<size_t>(id)];
}

int AttrTable::count() const {
    int n = 0;
    for (const bool p : present) n += p ? 1 : 0;
    return n;
}

Result<AttrTable> parse_db_attr(std::string_view text, Diagnostics* diag) {
    AttrTable t;
    size_t pos = 0;
    int line_no = 0;
    int32_t prev = -1;  // Kennung der Vorzeile, Start -1 ([esp+0x14] in fn_4b0980)
    int records = 0;

    for (;;) {
        // ABWEICHUNG: keine Grenze von 2048 Byte (Stapelpuffer ohne Grenzprüfung im Original).
        if (pos >= text.size()) break;  // Dateiende: Zeile ohne Byte
        const std::string_view line = next_line(text, pos);
        ++line_no;

        if (line.find("//") != std::string_view::npos) continue;  // strstr(zeile, "//"), 0x563db0
        if (line.empty()) {                                       // Zeichenzahl 0 (cmp esi, edi; jle)
            if (!text::trim(text.substr(pos)).empty())
                note(diag, line_no, "leere Zeile beendet das Lesen, danach folgen noch Zeilen");
            break;
        }

        const RowFields row = scan_row(line);
        if (row.result == -1) {
            // ORIGINAL: Zeile nur aus Leerraum (etwa "\r" einer Leerzeile mit CRLF): sscanf liefert -1, der Vergleich
            // mit 0x1d ist vorzeichenlos (jc), die Zeile gilt als gelesen. Kennung und Werte bleiben die der Vorzeile,
            // es ändert sich nichts. Das Lesen geht weiter.
            continue;
        }
        const LineNote at{diag, line_no};
        if (row.got < kAttrMinFields) {
            at("nur " + std::to_string(row.got) + " Felder, weniger als 29: Lesen endet");
            break;
        }
        if (!row.at_end) at("Text nach Feld " + std::to_string(row.got) + " ignoriert");
        if (apply_row(t, row, at, prev)) ++records;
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
