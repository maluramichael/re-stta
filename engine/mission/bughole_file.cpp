// Wanzenloch-Dateien bh_<Notiz>.txt (Belege im Kopf von bughole_file.h).
//
// Exe-Tabellen (Entscheidung 13.1, architektur.md 15; ein eigenes bughole_table.cpp war für dieses Paket nicht
// vorgesehen, die Tabellen stehen darum hier). Stand: StarshipTroopers.exe Nvidia-Stand (PE-Zeitstempel 0x3bdd24e3),
// Basis 0x400000; v1.0 und v1.1 nicht geprüft.
// - Schlüsseltabelle 0x563b40: 22 Einträge zu 4 Byte, je ein Zeiger auf den Schlüssel (bis 0x563b98). Gelesen von
//   bughole_text_parse_43b990 (Schleife bis 0x563b98, Index = Schlüsselnummer für bughole_read_key_43bae0).
// - Typtabelle 0x563b98: 15 Einträge zu 8 Byte, +0x00 Zeiger auf den Typnamen, +0x04 Zeiger auf ein Kürzel. Gelesen
//   von bughole_read_key_43bae0 (Fall 4, nur +0x00, Index = erster Wert der Nachricht 0x34b).
// Datentest jedes Eintrags gegen die Exe: tests/mission/test_bughole_file.cpp.
#include "mission/bughole_file.h"

#include "data/scan.h"

#include <cstdio>

namespace restta::mission {

namespace {

// 0x563b40, Index = BugholeKey.
constexpr std::array<std::string_view, kBugholeKeyCount> kKeys = {
    "//",              // 0
    "passive",         // 1
    "alert",           // 2
    "special",         // 3
    "bug_type",        // 4
    "activated",       // 5
    "id",              // 6
    "startmode",       // 7
    "spawning_point",  // 8
    "tanker_hole",     // 9
    "dormant",         // 10
    "threshold",       // 11
    "egg_cluster",     // 12
    "num_workers",     // 13
    "centrebugs",      // 14
    "totalbugs",       // 15
    "cage",            // 16
    "hopper_cage",     // 17
    "training_cage",   // 18
    "queen",           // 19
    "erupted",         // 20
    "wall",            // 21
};

// 0x563b98.
constexpr std::array<BugKindName, kBugKindCount> kKinds = {{
    {"brain_level_0", "bl0"},  // 0
    {"holland", "h1"},         // 1
    {"chameleon", "c"},        // 2
    {"chariot", "bl1"},        // 3
    {"cherrybomber", "b"},     // 4
    {"consorts", "o"},         // 5
    {"hopper", "h"},           // 6
    {"larval", "l"},           // 7
    {"plasma", "p"},           // 8
    {"rhino", "i"},            // 9
    {"royalwarrior", "r"},     // 10
    {"spitbug", "s"},          // 11
    {"tanker", "t"},           // 12
    {"warrior", "w"},          // 13
    {"psycho_worker", "pw"},   // 14
}};

// Logzeilen des Originals (ohne Zeilenende).
constexpr std::string_view kUnknownLog = "[BUGHOLE] Fail to recognise string: ";  // 0x563f64
constexpr std::string_view kWorkerLog =
    "[BUGHOLE] Worker bug found in offensive bug list in bughole text file, ignoring.";    // 0x5643e8
constexpr std::string_view kThresholdLog = "[BUGHOLE] Failed to read threshold value.";    // 0x56434c
constexpr std::string_view kNumWorkersLog = "[BUGHOLE] Failed to read NumWorkers value.";  // 0x564318
constexpr std::string_view kCentreBugsLog = "[BUGHOLE] Failed to read CentreBugs value.";  // 0x5642ec
constexpr std::string_view kTotalBugsLog = "[BUGHOLE] Failed to read TotalBugs value.";    // 0x5642c0

void add(Diagnostics* diag, int line, const char* code, std::string text) {
    if (diag) diag->push_back({line, code, std::move(text)});
}

// tolower 0x54e2c2 im Gebietsschema "C": nur A bis Z.
char lower(char c) {
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
}

// Steuerzeichen für Diagnosen sichtbar machen ("\r" statt des Bytes).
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

bool starts_with(std::string_view s, std::string_view prefix) {
    // strncmp(s, prefix, strlen(prefix)) == 0 bei einem C-Text s ohne Nullbyte
    return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0;
}

// "%s = " des Formats: Schlüsselwort, Leerraum, '=', Leerraum.
data::Scanner& key_eq(data::Scanner& sc, std::string& name) {
    return sc.word(name).space().literal('=').space();
}

// %i der CRT erkennt die Basis am Präfix (0x: 16, 0: 8). data/scan.h hat dafür keinen Leser; die Engine liest
// dezimal. ABWEICHUNG nur bei führender 0 vor einer Ziffer oder x, das meldet diese Prüfung (in der Installation
// kommt es nicht vor, Datentest).
void check_radix(std::string_view rest, int line, Diagnostics* diag) {
    size_t i = 0;
    while (i < rest.size() && data::crt_isspace(rest[i])) ++i;
    if (i < rest.size() && (rest[i] == '+' || rest[i] == '-')) ++i;
    if (i + 1 < rest.size() && rest[i] == '0') {
        const char n = rest[i + 1];
        if ((n >= '0' && n <= '9') || n == 'x' || n == 'X')
            add(diag, line, "bughole.radix", "%i mit Präfix wird dezimal gelesen: " + printable(rest));
    }
}

class Parser {
public:
    Parser(BugholeFile& out, Diagnostics* diag) : out_(out), diag_(diag) {}

    void line(std::string_view s, int line) {
        int k = 0;
        while (k < kBugholeKeyCount && !starts_with(s, kKeys[static_cast<size_t>(k)])) ++k;
        if (k == kBugholeKeyCount) {
            add(diag_, line, "bughole.unknown", std::string(kUnknownLog) + printable(s));
            return;
        }
        const auto key = static_cast<BugholeKey>(k);
        if (key == BugholeKey::BugType) out_.replaces_bug_types = true;  // Nachricht 0x34a vor dem ersten bug_type
        read_key(key, s, line);
    }

private:
    void no_effect(int line, std::string_view s, const char* why) {
        add(diag_, line, "bughole.no_effect", std::string(why) + ": " + printable(s));
    }

    // %s = %i (Fälle 13 bis 15)
    void read_count(std::string_view s, int line, std::optional<int32_t>& field, const char* code,
                    std::string_view log) {
        data::Scanner sc(s);
        std::string name;
        key_eq(sc, name);
        check_radix(sc.rest(), line, diag_);
        int32_t v = 0;
        sc.i32(v);
        if (sc.fields() != 2) {
            add(diag_, line, code, std::string(log));
            return;
        }
        field = v;
    }

    void read_key(BugholeKey key, std::string_view s, int line) {
        std::string name;
        switch (key) {
            case BugholeKey::Comment:
                return;
            case BugholeKey::Passive:
            case BugholeKey::Alert:
            case BugholeKey::Special: {
                // "%s = %i %d"; nur mit allen drei Feldern (cmp eax, 3).
                data::Scanner sc(s);
                int32_t a = 0, b = 0;
                key_eq(sc, name);
                check_radix(sc.rest(), line, diag_);
                sc.i32(a).space().i32(b);
                if (sc.fields() != 3) {
                    no_effect(line, s, "Modus braucht zwei Werte");
                    return;
                }
                BugholeMode& m = out_.modes[static_cast<size_t>(key) - 1];
                m.count = a;
                if (b != 0) m.time_ms = b;
                return;
            }
            case BugholeKey::BugType: {
                // "%s = %s %d"
                data::Scanner sc(s);
                std::string type;
                int32_t percent = 0;
                key_eq(sc, name).word(type).space().i32(percent);
                if (sc.fields() < 2) {
                    // ABWEICHUNG: Das Original vergleicht dann den nicht beschriebenen Stapelpuffer.
                    no_effect(line, s, "bug_type ohne Typnamen");
                    return;
                }
                if (type == "worker") {  // strcmp 0x5454f0 mit 0x56443c, genau
                    add(diag_, line, "bughole.worker", std::string(kWorkerLog));
                    return;
                }
                for (int i = 0; i < kBugKindCount; ++i) {
                    if (!starts_with(type, kKinds[static_cast<size_t>(i)].name)) continue;
                    if (sc.fields() < 3) {
                        // ABWEICHUNG: Das Original schickt den nicht beschriebenen Stapelwert als Anteil; hier 0.
                        add(diag_, line, "bughole.no_effect", "bug_type ohne Anteil, Anteil 0: " + printable(s));
                    }
                    out_.bug_types.push_back({i, percent, line});
                    return;
                }
                // ORIGINAL: kein Präfix passt ("larva" gegen "larval"), die Zeile bleibt ohne Wirkung.
                no_effect(line, s, "bug_type ohne passenden Typnamen");
                return;
            }
            case BugholeKey::Activated: {
                // "%s = %s", dann strncmp mit "true" (4) bzw. "false" (5)
                data::Scanner sc(s);
                std::string value;
                key_eq(sc, name).word(value);
                if (sc.fields() < 2) {
                    // ABWEICHUNG: Das Original vergleicht dann den nicht beschriebenen Stapelpuffer.
                    no_effect(line, s, "activated ohne Wert");
                    return;
                }
                if (starts_with(value, "true")) {
                    out_.activated = true;
                } else if (starts_with(value, "false")) {
                    out_.activated = false;
                } else {
                    no_effect(line, s, "activated weder true noch false");
                }
                return;
            }
            case BugholeKey::Id: {
                data::Scanner sc(s);
                int32_t v = 0;
                key_eq(sc, name).i32(v);
                if (sc.fields() != 2) {
                    no_effect(line, s, "id ohne Zahl");
                    return;
                }
                out_.id = v;
                return;
            }
            case BugholeKey::StartMode: {
                data::Scanner sc(s);
                int32_t v = 0;
                key_eq(sc, name).i32(v);
                // Nur mit beiden Feldern und 0 bis 2 (vorzeichenlos geprüft).
                if (sc.fields() != 2 || static_cast<uint32_t>(v) >= 3) {
                    no_effect(line, s, "startmode ohne Wert 0 bis 2");
                    return;
                }
                out_.start_mode = v;
                return;
            }
            case BugholeKey::TankerHole:
                out_.flags_set |= kBugholeTanker;
                return;
            case BugholeKey::Dormant:
                out_.flags_set |= kBugholeDormant;
                return;
            case BugholeKey::EggCluster:
                out_.flags_set |= kBugholeEggCluster;
                return;
            case BugholeKey::Threshold: {
                data::Scanner sc(s);
                float v = 0;
                key_eq(sc, name).f32(v);
                if (sc.fields() != 2) {
                    add(diag_, line, "bughole.threshold", std::string(kThresholdLog));
                    return;
                }
                out_.threshold = v;
                return;
            }
            case BugholeKey::NumWorkers:
                read_count(s, line, out_.num_workers, "bughole.num_workers", kNumWorkersLog);
                return;
            case BugholeKey::CentreBugs:
                read_count(s, line, out_.centre_bugs, "bughole.centre_bugs", kCentreBugsLog);
                return;
            case BugholeKey::TotalBugs:
                read_count(s, line, out_.total_bugs, "bughole.total_bugs", kTotalBugsLog);
                return;
            case BugholeKey::SpawningPoint:
            case BugholeKey::Cage:
            case BugholeKey::HopperCage:
            case BugholeKey::TrainingCage:
            case BugholeKey::Queen:
            case BugholeKey::Erupted:
            case BugholeKey::Wall:
                out_.designators.push_back({key, line});
                return;
        }
    }

    BugholeFile& out_;
    Diagnostics* diag_;
};

}  // namespace

std::span<const std::string_view> bughole_keys() {
    return kKeys;
}
std::span<const BugKindName> bug_kinds() {
    return kKinds;
}

std::string bughole_path(std::string_view mission, std::string_view note) {
    std::string p = "missions/";
    p += mission;
    p += "/bh_";
    p += note;
    p += ".txt";
    return p;
}

Result<BugholeFile> parse_bughole(std::string_view text, Diagnostics* diag) {
    BugholeFile out;
    Parser parser(out, diag);
    // Puffer wie in bughole_text_parse_43b990. ABWEICHUNG: Das Original hat 1024 Byte auf dem Stapel und läuft bei
    // langen oder (Klebe-Regel) vielen kurzen Zeilen über; hier wächst der Puffer.
    std::string buf;
    int line = 1;
    const size_t size = text.size();
    // i == size: Das Original liest ein Byte hinter der Datei (Schleife bis i <= Länge) und beendet dort die Zeile;
    // das Byte selbst wird durch die Null ersetzt. ABWEICHUNG: kein Lesen hinter den Puffer.
    for (size_t i = 0; i <= size; ++i) {
        const char c = i < size ? text[i] : '\0';
        buf.push_back(lower(c));
        const bool newline = i < size && c == '\n';
        if (newline || i == size) {
            buf.back() = '\0';
            // ORIGINAL: Nur bei mehr als 2 Byte im Puffer wird ausgewertet und geleert (jbe 0x43ba67 überspringt
            // xor edi, edi). Ausgewertet wird der C-Text vom Pufferanfang, also nach einer kurzen Zeile nur sie.
            if (buf.size() > 2) {
                const std::string_view s(buf.data(), buf.find('\0'));
                parser.line(s, line);
                buf.clear();
            }
        }
        if (newline) ++line;
    }
    return out;
}

Result<BugholeFile> load_bughole(const files::FileSystem& fs, std::string_view mission, std::string_view note,
                                 Diagnostics* diag) {
    const std::string path = bughole_path(mission, note);
    const auto text = fs.read_text(path);
    if (!text) return Error{"Datei fehlt: " + path};
    return parse_bughole(*text, diag);
}

}  // namespace restta::mission
