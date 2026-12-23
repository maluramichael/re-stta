// Datendateien der Bugs (Belege im Kopf von bug_data_file.h).
//
// Exe-Tabelle (Entscheidung 13.1, architektur.md 15). Stand: StarshipTroopers.exe Nvidia-Stand (PE-Zeitstempel
// 0x3bdd24e3), Basis 0x400000; v1.0 und v1.1 nicht geprüft. Datentest jedes Eintrags gegen die Exe:
// tests/mission/test_mission_files.cpp.
// - Schlüsseltabelle der Bugdaten 0x564658: 7 Einträge zu 4 Byte (bis 0x564674), je ein Zeiger auf den Schlüssel.
//   Gelesen von parse_state_lines_43e670 (strncmp mit der Länge des Tabellennamens), Index für fn_43dec0.
#include "mission/bug_data_file.h"

#include "data/scan.h"
#include "mission/file_text.h"

#include <array>
#include <string>

namespace restta::mission {

namespace {

using file_text::add;
using file_text::key_eq;
using file_text::printable;

// 0x564658
constexpr std::array<std::string_view, kBugDataKeyCount> kBugDataKeys = {
    "//", "state", "group", "group_dist", "aggression", "psi_level", "brain_bughole_group",
};

// Logzeilen des Originals (ohne Zeilenende).
constexpr std::string_view kBugUnknownLog = "Fail to recognise string: ";  // 0x564734
constexpr std::string_view kBugUnknownTail = " in(bughole:stBugHole_PlaceStringParsing)";
constexpr std::string_view kNotBrainLog =
    "[BUG_UNIT] Bug text file contains brain_bughole_group but bug is not a brain.";  // 0x5646e4
constexpr std::string_view kParseFailedLog = "[BUG_UNIT] Failed to parse line: ";     // 0x5646bc

// "%s = %d"; Rückgabe der Felder von sscanf.
int scan_value(std::string_view s, int32_t& v) {
    data::Scanner sc(s);
    std::string name;
    key_eq(sc, name).i32(v);
    return sc.fields();
}

// fn_43dec0 über die Zeilen einer Datei für eine Einheit vom Typ unit_type.
class BugDataReader {
public:
    BugDataReader(int unit_type, Diagnostics* diag) : unit_type_(unit_type), diag_(diag) {}

    void line(std::string_view s, int line) {
        int k = 0;
        while (k < kBugDataKeyCount && !file_text::starts_with(s, kBugDataKeys[static_cast<size_t>(k)])) ++k;
        switch (k) {
            case 0:  // Kommentar
                break;
            case 1:
                read_state(s, line);
                break;
            case 2:
                read_group(s, line);
                break;
            case 3:  // group_dist: nie erreicht, "group" steht davor und ist ein Präfix
                break;
            case 4:
                read_aggression(s, line);
                break;
            case 5:
                read_psi_level(s, line);
                break;
            case 6:
                read_brain_group(s, line);
                break;
            default:
                add(diag_, line, "bug.unknown",
                    std::string(kBugUnknownLog) + printable(s) + std::string(kBugUnknownTail));
                break;
        }
    }

    BugData finish() { return std::move(out_); }

private:
    // "%s = %i": Präfix prüfen, dann lesen.
    int scan_radix_value(std::string_view s, int line, int32_t& v) {
        data::Scanner sc(s);
        std::string name;
        key_eq(sc, name);
        file_text::check_radix(sc.rest(), line, diag_, "bug.radix");
        sc.i32(v);
        return sc.fields();
    }

    // state "%s = %d", nur 1 oder 2
    void read_state(std::string_view s, int line) {
        int32_t v = 0;
        if (scan_value(s, v) == 2 && static_cast<uint32_t>(v) < 3 && v != 0) {
            out_.state = v;
        } else {
            // ABWEICHUNG bei zu wenigen Feldern: das Original prüft den nicht belegten Stapelwert.
            add(diag_, line, "bug.no_effect", "state ohne Wert 1 oder 2: " + printable(s));
        }
    }

    // group "%s = %d"; ORIGINAL: trifft auch group_dist
    void read_group(std::string_view s, int line) {
        int32_t v = 0;
        if (scan_value(s, v) == 2) {
            out_.groups.push_back(v);
        } else {
            // ABWEICHUNG: Das Original trägt den nicht belegten Stapelwert als Gruppe ein.
            add(diag_, line, "bug.no_effect", "group ohne Zahl: " + printable(s));
        }
    }

    // aggression "%s = %i" direkt nach +0x54
    void read_aggression(std::string_view s, int line) {
        int32_t v = 0;
        if (scan_radix_value(s, line, v) == 2) {
            out_.level_54 = v;
        } else {
            add(diag_, line, "bug.no_effect", "aggression ohne Zahl: " + printable(s));
        }
    }

    // psi_level "%s = %i", höchstens 5, nach +0x54
    void read_psi_level(std::string_view s, int line) {
        int32_t v = 0;
        if (scan_radix_value(s, line, v) == 2) {
            if (v > 5) v = 5;
            out_.level_54 = v;
            out_.psi_level = v;
        } else {
            // ABWEICHUNG: Das Original schreibt den nicht belegten Stapelwert nach +0x54.
            add(diag_, line, "bug.no_effect", "psi_level ohne Zahl: " + printable(s));
        }
    }

    // brain_bughole_group
    void read_brain_group(std::string_view s, int line) {
        if (!bug_type_has_brain(unit_type_)) {
            add(diag_, line, "bug.not_brain", std::string(kNotBrainLog));
            return;
        }
        int32_t v = 0;
        if (scan_value(s, v) == 2) {
            out_.brain_bughole_group = v;
        } else {
            add(diag_, line, "bug.parse_failed", std::string(kParseFailedLog) + printable(s) + ".");
        }
    }

    BugData out_;
    int unit_type_;
    Diagnostics* diag_;
};

}  // namespace

std::span<const std::string_view> bug_data_keys() {
    return kBugDataKeys;
}

Result<BugData> parse_bug_data(std::string_view text, int unit_type, Diagnostics* diag) {
    BugDataReader reader(unit_type, diag);
    std::string buf;
    int line = 1;
    const size_t size = text.size();
    // Wie parse_state_lines_43e670: i läuft bis zur Dateilänge einschließlich; an i == Länge endet die letzte Zeile.
    // ABWEICHUNG: Das Original liest dort ein Byte hinter dem Puffer (es wird durch die Null ersetzt). Puffer ohne die
    // Grenze von 1024 Byte des Originals.
    for (size_t i = 0; i <= size; ++i) {
        const char c = i < size ? text[i] : '\0';
        buf.push_back(file_text::lower(c));
        const bool newline = i < size && c == '\n';
        if (!newline && i != size) continue;
        buf.back() = '\0';
        reader.line(file_text::c_text(buf), line);
        buf.clear();
        if (newline) ++line;
    }
    return reader.finish();
}

}  // namespace restta::mission
