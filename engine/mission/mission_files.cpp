// Missionsdateien (Belege im Kopf von mission_files.h).
//
// Exe-Tabellen (Entscheidung 13.1, architektur.md 15; ein eigenes *_table.cpp war für dieses Paket nicht vorgesehen,
// die Tabellen stehen darum hier). Stand: StarshipTroopers.exe Nvidia-Stand (PE-Zeitstempel 0x3bdd24e3), Basis
// 0x400000; v1.0 und v1.1 nicht geprüft. Datentest jedes Eintrags gegen die Exe: tests/mission/test_mission_files.cpp.
// - Schlüsseltabelle des PLParser 0x56aef8: 21 Einträge zu 8 Byte (bis 0x56afa0), +0x00 Zeiger auf den Schlüssel,
//   +0x04 Befehlsnummer (hier überall gleich dem Index). Gelesen von plparse_keyword_492e40 (_strcmpi, erster Treffer).
// - Schlüsseltabelle der Bugdaten 0x564658: 7 Einträge zu 4 Byte (bis 0x564674), je ein Zeiger auf den Schlüssel.
//   Gelesen von parse_state_lines_43e670 (strncmp mit der Länge des Tabellennamens), Index für fn_43dec0.
// - Zeilenarten der Platzierung 0x487f24: 16 Byte für 'A' bis 'P' (Wert = Fall der Sprungtabelle 0x487f0c),
//   gelesen von placement_file_import_487a90.
// - Übergangene Platzierungstypen 0x487f3c: 0xc0 Byte für Typ 8 bis 0xc7 (0 = übergehen, 1 = weiter), gelesen von
//   placement_file_import_487a90 (Sprungtabelle 0x487f34). Hier als Liste der sechs Typen mit Wert 0.
#include "mission/mission_files.h"

#include "data/scan.h"

#include <array>
#include <cmath>
#include <cstdio>

namespace restta::mission {

namespace {

// 0x56aef8
constexpr std::array<UnitDataKeyName, kUnitDataKeyCount> kUnitDataKeys = {{
    {"User", 0},              // 0
    {"Rank", 1},              // 1
    {"AddWeapon", 2},         // 2
    {"AddAmmo", 3},           // 3
    {"HP", 4},                // 4
    {"ARM", 5},               // 5
    {"EXP", 6},               // 6
    {"AndFlagsC", 7},         // 7
    {"OrFlags", 8},           // 8
    {"ExcAndFlagsC", 9},      // 9
    {"ExcOrFlags", 10},       // 10
    {"IncAndFlagsC", 11},     // 11
    {"IncOrFlags", 12},       // 12
    {"ProfileID", 13},        // 13
    {"Label", 14},            // 14
    {"Name", 15},             // 15
    {"Grade", 16},            // 16
    {"SetDormant", 17},       // 17
    {"DormantActivity", 18},  // 18
    {"Visible", 19},          // 19
    {"HPScale", 20},          // 20
}};

// 0x564658
constexpr std::array<std::string_view, kBugDataKeyCount> kBugDataKeys = {
    "//", "state", "group", "group_dist", "aggression", "psi_level", "brain_bughole_group",
};

// 0x487f24, Index = Zeichen - 'A'.
constexpr std::array<uint8_t, 16> kLineKinds = {0, 5, 1, 5, 5, 2, 5, 5, 3, 5, 5, 5, 5, 5, 5, 4};

// 0x487f3c: Typen mit Wert 0.
constexpr std::array<int, 6> kIgnoredTypes = {0x08, 0x22, 0x3f, 0x4f, 0xc6, 0xc7};

constexpr int kKindAppendage = 0;
constexpr int kKindPlayer = 1;
constexpr int kKindData = 2;
constexpr int kKindInfo = 3;
constexpr int kKindUnit = 4;

// Logzeilen des Originals (ohne Zeilenende).
constexpr std::string_view kAppendageLog = "ST_PLACEMENT_LINE_APPENDAGE not implemented yet!";     // 0x56a6f8
constexpr std::string_view kBadUnitLog = "Could not open placed unit, LINE=[";                     // 0x56a72c
constexpr std::string_view kIgnoredLog = "Placement file loader: Ignoring unit type: \"";          // 0x56a754
constexpr std::string_view kProjectileLog = "Placement file loader: Ignoring projectile type \"";  // 0x56a788
constexpr std::string_view kInvalidLog = "PLParser: Invalid command [";                            // 0x56b06c
constexpr std::string_view kBugUnknownLog = "Fail to recognise string: ";                          // 0x564734
constexpr std::string_view kBugUnknownTail = " in(bughole:stBugHole_PlaceStringParsing)";
constexpr std::string_view kNotBrainLog =
    "[BUG_UNIT] Bug text file contains brain_bughole_group but bug is not a brain.";  // 0x5646e4
constexpr std::string_view kParseFailedLog = "[BUG_UNIT] Failed to parse line: ";     // 0x5646bc

constexpr size_t kPlLineMax = 0x100;  // read_line_492df0(..., 0x100)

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

// C-Text: bis zum ersten Nullbyte.
std::string_view c_text(std::string_view s) {
    const size_t n = s.find('\0');
    return n == std::string_view::npos ? s : s.substr(0, n);
}

bool only_space(std::string_view s) {
    for (const char c : s)
        if (!data::crt_isspace(c)) return false;
    return true;
}

int lowest_set_bit(uint32_t v) {  // 0x53c5e0
    if (v == 0) return -1;
    int n = 0;
    while (!(v & 1u)) {
        v >>= 1;
        ++n;
    }
    return n;
}

// atoi der CRT (0x54e83f): Leerraum, Vorzeichen, Ziffern, sonst 0. Über data::scan_i32 (gleiche Regeln, Überlauf
// modulo 2^32 wie atol der CRT).
int32_t crt_atoi(std::string_view s) {
    int32_t v = 0;
    return data::scan_i32(s, v) ? v : 0;
}

char lower(char c) {
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
}

bool starts_with(std::string_view s, std::string_view prefix) {
    return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0;
}

data::Scanner& key_eq(data::Scanner& sc, std::string& name) {
    return sc.word(name).space().literal('=').space();
}

// %i der CRT erkennt die Basis am Präfix; data/scan.h hat dafür keinen Leser, die Engine liest dezimal (ABWEICHUNG
// nur bei führender 0 vor einer Ziffer oder x; in der Installation kommt es nicht vor).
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

// ---- placement.txt -------------------------------------------------------------------------------------------

class PlacementReader {
public:
    PlacementReader(const game_data::UnitTypeLookup& types, Diagnostics* diag, const ProjectileTest& is_projectile)
        : types_(types), diag_(diag), is_projectile_(is_projectile) {
        slot_player_.fill(-1);
    }

    // false: A-Zeile (Abbruch).
    bool line(std::string_view s, int line) {
        // " %c " 0x56a818: Das Zeichen bleibt über die Zeilen erhalten; bei einer Leerzeile liefert sscanf -1 und die
        // vorige Zeilenart gilt noch einmal (ORIGINAL).
        data::Scanner k(s);
        char c = 0;
        k.space().chr(c);
        const bool repeated = k.fields() != 1;
        if (!repeated) kind_char_ = c;
        const int kind = placement_line_kind(kind_char_);
        switch (kind) {
            case kKindAppendage:
                add(diag_, line, "placement.appendage", std::string(kAppendageLog));
                return false;
            case kKindPlayer:
                player(s, line, repeated);
                return true;
            case kKindData:
                data(s, line, repeated);
                return true;
            case kKindInfo:
                info(s, line, repeated);
                return true;
            case kKindUnit:
                unit(s, line);
                return true;
            default:
                if (!repeated && kind_char_ != '#')
                    add(diag_, line, "placement.unknown_line", "Zeilenart übergangen: " + printable(s));
                return true;
        }
    }

    Placement finish() {
        create_pending(false);
        if (data_pending_)
            add(diag_, data_line_, "placement.data_unused", "F-Verweis ohne Einheit: " + printable(data_ref_));
        return std::move(out_);
    }

private:
    void player(std::string_view s, int line, bool repeated) {
        // " %c %s %d %d %d %d " 0x56a7f4, nur mit 6 Feldern
        data::Scanner sc(s);
        char c = 0;
        PlacementPlayer p;
        sc.space()
            .chr(c)
            .space()
            .word(p.name)
            .space()
            .i32(p.id)
            .space()
            .i32(p.unknown_14)
            .space()
            .i32(p.unknown_18)
            .space()
            .i32(p.unknown_1c)
            .space();
        if (sc.fields() != 6) {
            if (!repeated) add(diag_, line, "placement.bad_player", "C-Zeile übergangen: " + printable(s));
            return;
        }
        p.slot = lowest_set_bit(static_cast<uint32_t>(p.id));
        p.line = line;
        // ABWEICHUNG: Das Original schreibt auch bei Platz -1 (Kennung 0) in seine Tabelle, vor ihren Anfang.
        if (p.slot >= 0) slot_player_[static_cast<size_t>(p.slot)] = static_cast<int>(out_.players.size());
        out_.players.push_back(std::move(p));
    }

    void data(std::string_view s, int line, bool repeated) {
        // " %c %s " 0x56a7ec, nur mit 2 Feldern; setzt nur Merker und Namen (ebp, esp+0x124).
        data::Scanner sc(s);
        char c = 0;
        std::string ref;
        sc.space().chr(c).space().word(ref).space();
        if (sc.fields() != 2) {
            if (!repeated) add(diag_, line, "placement.bad_data", "F-Zeile übergangen: " + printable(s));
            return;
        }
        if (data_pending_)
            add(diag_, data_line_, "placement.data_unused",
                "F-Verweis von einer späteren F-Zeile ersetzt: " + printable(data_ref_));
        data_pending_ = true;
        data_ref_ = std::move(ref);
        data_line_ = line;
    }

    void info(std::string_view s, int line, bool repeated) {
        // " %c %d %d %d " 0x56a808
        data::Scanner sc(s);
        char c = 0;
        PlacementInfo i;
        sc.space().chr(c).space().i32(i.units).space().i32(i.players).space().i32(i.max_unit_id).space();
        if (sc.fields() != 4) {
            if (!repeated) add(diag_, line, "placement.bad_info", "I-Zeile übergangen: " + printable(s));
            return;
        }
        i.line = line;
        out_.info = i;
    }

    void unit(std::string_view s, int line) {
        // Zuerst die wartende Einheit der vorigen P-Zeile anlegen (auch bei einer Leerzeile, die P wiederholt).
        create_pending(true);
        // " %c %s %d ( %f , %f , %f ) ( %f , %f, %f )" 0x56a7c0; vor dem letzten Komma kein Leerraum erlaubt.
        data::Scanner sc(s);
        char c = 0;
        PlacementUnit u;
        sc.space()
            .chr(c)
            .space()
            .word(u.type_name)
            .space()
            .u32_wrap(u.owner_mask)
            .space()
            .literal('(')
            .space()
            .f32(u.position.x)
            .space()
            .literal(',')
            .space()
            .f32(u.position.y)
            .space()
            .literal(',')
            .space()
            .f32(u.position.z)
            .space()
            .literal(')')
            .space()
            .literal('(')
            .space()
            .f32(u.facing.x)
            .space()
            .literal(',')
            .space()
            .f32(u.facing.y)
            .literal(',')
            .space()
            .f32(u.facing.z)
            .space()
            .literal(')');
        if (sc.fields() < 9) {
            add(diag_, line, "placement.bad_unit", std::string(kBadUnitLog) + printable(s) + "]");
            return;
        }
        u.line = line;
        const int slot = lowest_set_bit(u.owner_mask);
        if (slot >= 0) u.player = slot_player_[static_cast<size_t>(slot)];
        if (u.player < 0)
            add(diag_, line, "placement.no_player", "kein Spieler für Maske " + std::to_string(u.owner_mask));
        const std::optional<int> type = types_.index_of(u.type_name);
        if (!type) {
            // ABWEICHUNG: Das Original rechnet mit Typ -1 weiter (Attributsatz vor der Tabelle) und legt die Einheit
            // je nach Speicherinhalt an; hier entsteht keine.
            add(diag_, line, "placement.unknown_type", "Typname unbekannt: " + printable(u.type_name));
            return;
        }
        u.type = *type;
        bool create = true;
        if (is_projectile_ && is_projectile_(u.type)) {
            add(diag_, line, "placement.projectile", std::string(kProjectileLog) + u.type_name + "\"");
            create = false;
        }
        if (placement_type_ignored(u.type)) {
            add(diag_, line, "placement.ignored_type", std::string(kIgnoredLog) + u.type_name + "\"");
            create = false;
        }
        if (create) pending_ = std::move(u);
    }

    void create_pending(bool in_loop) {
        if (!pending_) return;
        PlacementUnit u = std::move(*pending_);
        pending_.reset();
        if (data_pending_) {
            u.data_ref = std::move(data_ref_);
            u.data_line = data_line_;
            data_ref_.clear();
            data_pending_ = false;
        }
        u.runs_hp_scale = in_loop;  // ORIGINAL: L_487eaf ruft plparse_scale_493570 nicht
        out_.units.push_back(std::move(u));
    }

    const game_data::UnitTypeLookup& types_;
    Diagnostics* diag_;
    const ProjectileTest& is_projectile_;
    Placement out_;
    std::array<int, 32> slot_player_{};
    // ABWEICHUNG: Im Original ist das Zeichen vor der ersten Zeile nicht belegt; hier 0 (Zeile übergangen).
    char kind_char_ = 0;
    std::optional<PlacementUnit> pending_;
    bool data_pending_ = false;
    std::string data_ref_;
    int data_line_ = 0;
};

// ---- PLParser ------------------------------------------------------------------------------------------------

// read_line_492df0 mit n = 0x100 über dem Dateiinhalt. ABWEICHUNG: Das Original liest bis zu einem Nullbyte, das im
// geladenen Puffer nicht steht (find_or_load_by_name_487470 legt genau die Dateilänge an); hier endet der Text an
// seinem Ende.
class PlLines {
public:
    explicit PlLines(std::string_view text) : text_(text) {}

    // false am Ende. long_line: die Zeile wurde nach 0x100 Zeichen abgeschnitten (Rest folgt als eigene Zeile).
    bool next(std::string& out, int& line, bool& long_line) {
        out.clear();
        long_line = false;
        line = line_;
        for (;;) {
            const char c = pos_ < text_.size() ? text_[pos_] : '\0';
            if (c == '\0') return !out.empty();  // Nullbyte am Zeilenanfang: Ende; sonst Zeile ohne Zeilenende
            ++pos_;
            if (c == '\n') {
                ++line_;
                return true;
            }
            out.push_back(c);
            if (out.size() >= kPlLineMax) {
                // ORIGINAL: Der Rest der Zeile ist die nächste Zeile. ABWEICHUNG: Das Original schreibt sein Nullbyte
                // dabei ein Byte hinter den Puffer von 0x100 Byte.
                long_line = true;
                return true;
            }
        }
    }

private:
    std::string_view text_;
    size_t pos_ = 0;
    int line_ = 1;
};

// string_next_token_492f40: erstes Wort, Anführungszeichen fassen Leerraum ein und fallen weg; nullopt ohne Wort
// oder bei offenem Anführungszeichen.
std::optional<std::string> next_token(std::string_view s) {
    bool in_quote = false;
    bool started = false;
    size_t start = 0;
    size_t i = 0;
    for (; i < s.size(); ++i) {
        const char c = s[i];
        if (in_quote) {
            if (c == '"') {
                in_quote = false;
                break;
            }
        } else if (data::crt_isspace(c)) {
            if (started) break;
        } else if (!started) {
            started = true;
            if (c == '"') {
                in_quote = true;
                start = i + 1;
            } else {
                start = i;
            }
        }
    }
    if (in_quote || !started) return std::nullopt;
    return std::string(s.substr(start, i - start));
}

// parse_bool_493020: "true" 1, "false" 0 (_strcmpi), sonst -1.
int crt_bool(std::string_view s) {
    if (files::iequals(s, "true")) return 1;
    return files::iequals(s, "false") ? 0 : -1;
}

}  // namespace

// ---- placement.txt -------------------------------------------------------------------------------------------

std::string placement_path(std::string_view mission) {
    std::string p = "missions/";
    p += mission;
    p += "/placement.txt";
    return p;
}

bool placement_type_ignored(int type) {
    for (const int t : kIgnoredTypes)
        if (t == type) return true;
    return false;
}

int placement_line_kind(char c) {
    // movsx: Zeichen mit Vorzeichen, dann - 'A' und vorzeichenlos gegen 0xf.
    const auto i = static_cast<uint32_t>(static_cast<int>(static_cast<signed char>(c)) - 'A');
    return i > 0xf ? 5 : kLineKinds[i];
}

vec3 placement_facing(vec3 facing) {
    // vec3_normalize_53ca50 nach z = 0: Quadrat der Länge als float; ist es 0 (oder NaN), bleibt der Vektor und der
    // Leser setzt (1, 0, 0). Gerechnet in float wie der x87 mit 24 Bit unter D3D7 (ki-missionen.md 3.7).
    const float sq = facing.x * facing.x + facing.y * facing.y;
    if (sq == 0.0f || std::isnan(sq)) return {1.0f, 0.0f, 0.0f};
    const float inv = 1.0f / std::sqrt(sq);
    return {facing.x * inv, facing.y * inv, 0.0f};
}

std::string data_file_path(std::string_view ref) {
    return files::normalize(ref);
}

Result<Placement> parse_placement(std::string_view text, const game_data::UnitTypeLookup& types, Diagnostics* diag,
                                  const ProjectileTest& is_projectile) {
    PlacementReader reader(types, diag, is_projectile);
    size_t pos = 0;
    int line = 1;
    while (pos < text.size()) {
        const size_t nl = text.find('\n', pos);
        if (nl == std::string_view::npos) {
            // ORIGINAL: read_line_48bf30 liefert für die letzte Zeile ohne '\n' 0, sie wird nicht ausgewertet.
            const std::string_view rest = text.substr(pos);
            if (!only_space(c_text(rest)))
                add(diag, line, "placement.no_newline", "letzte Zeile ohne Zeilenende übergangen: " + printable(rest));
            break;
        }
        if (!reader.line(text.substr(pos, nl - pos), line)) return Error{std::string(kAppendageLog)};
        pos = nl + 1;
        ++line;
    }
    return reader.finish();
}

Result<Placement> load_placement(const files::FileSystem& fs, std::string_view mission,
                                 const game_data::UnitTypeLookup& types, Diagnostics* diag,
                                 const ProjectileTest& is_projectile) {
    const std::string path = placement_path(mission);
    const auto text = fs.read_text(path);
    if (!text) return Error{"Datei fehlt: " + path};
    return parse_placement(*text, types, diag, is_projectile);
}

// ---- PLParser ------------------------------------------------------------------------------------------------

std::span<const UnitDataKeyName> unit_data_keys() {
    return kUnitDataKeys;
}

Result<UnitData> parse_unit_data(std::string_view text, Diagnostics* diag) {
    UnitData out;
    // Zustand von plparse_scale_493570: Faktor ab 1.0, gilt, sobald einmal 0 < f < 100 gelesen wurde.
    float scale = 1.0f;
    bool scale_found = false;
    PlLines lines(text);
    std::string buf;
    int line = 0;
    bool long_line = false;
    while (lines.next(buf, line, long_line)) {
        if (long_line) add(diag, line, "plparser.long_line", "Zeile über 0x100 Zeichen geteilt");
        // plparse_keyword_492e40
        const std::string_view s = buf;
        bool started = false;
        size_t eq = std::string_view::npos;
        for (size_t i = 0; i < s.size(); ++i) {
            if (data::crt_isspace(s[i])) {
                if (started) break;
            } else {
                started = true;
            }
            if (s[i] == '=') {
                eq = i;
                break;
            }
        }
        if (eq == std::string_view::npos) {
            // Befehl -1: übergangen. Mit '=' dahinter ("Rank = 7") eine Diagnose, sonst Kommentar.
            if (s.find('=') != std::string_view::npos)
                add(diag, line, "plparser.skipped", "Leerraum vor '=', Zeile übergangen: " + printable(s));
            continue;
        }
        // Leerraum vor dem Schlüssel gehört zum Schlüssel (der Vergleich beginnt am Zeilenanfang).
        const std::string_view key = s.substr(0, eq);
        const UnitDataKeyName* hit = nullptr;
        for (const UnitDataKeyName& k : kUnitDataKeys) {
            if (files::iequals(k.name, key)) {
                hit = &k;
                break;
            }
        }
        if (!hit) {
            // ORIGINAL: Logzeile 0x56b06c und Ende der Datei (beide Durchläufe 0x493060 und 0x493570).
            add(diag, line, "plparser.invalid", std::string(kInvalidLog) + printable(key) + "]");
            out.stopped = true;
            break;
        }
        const auto cmd = static_cast<UnitDataKey>(hit->command);
        const std::optional<std::string> tok = next_token(s.substr(eq + 1));
        out.commands.push_back({cmd, tok, line});
        if (!tok) {
            // ABWEICHUNG bei User: Das Original fällt in den Fall Rank durch (Sprungtabelle 0x493514: 0x4930da, dann
            // 0x493114) und ruft string_next_token_492f40 mit dem Nullzeiger, den der erste Aufruf geliefert hat;
            // dort zählt repne scasb (0x492f52) ohne Nullprüfung: Absturz (per dumpbin geprüft). Bei den übrigen
            // Schlüsseln ohne Wirkung wie im Original.
            add(diag, line, "plparser.no_value", "ohne Wert: " + printable(s));
            continue;
        }
        const std::string& v = *tok;
        switch (cmd) {
            case UnitDataKey::User:
                out.user = v;
                break;
            case UnitDataKey::Rank:
                out.rank = crt_atoi(v);
                break;
            case UnitDataKey::AndFlagsC:
            case UnitDataKey::ExcAndFlagsC:
            case UnitDataKey::IncAndFlagsC:
            case UnitDataKey::OrFlags:
            case UnitDataKey::ExcOrFlags:
            case UnitDataKey::IncOrFlags: {
                FlagEdit& e = cmd == UnitDataKey::AndFlagsC || cmd == UnitDataKey::OrFlags         ? out.flags_18
                              : cmd == UnitDataKey::ExcAndFlagsC || cmd == UnitDataKey::ExcOrFlags ? out.flags_3c
                                                                                                   : out.flags_38;
                const auto bits = static_cast<uint32_t>(crt_atoi(v));
                if (cmd == UnitDataKey::AndFlagsC || cmd == UnitDataKey::ExcAndFlagsC ||
                    cmd == UnitDataKey::IncAndFlagsC) {
                    e.keep &= ~bits;
                    e.set &= ~bits;
                } else {
                    e.set |= bits;
                }
                break;
            }
            case UnitDataKey::ProfileId:
                out.profile_id = crt_atoi(v);
                break;
            case UnitDataKey::Label:
                // ABWEICHUNG: 0x49b310 kopiert ohne Grenze nach +0x100; hier ein eigener Text.
                out.label = v;
                break;
            case UnitDataKey::Name: {
                data::Scanner sc(v);  // "%d %d" 0x56b0b8
                int32_t a = 0, b = 0;
                sc.i32(a).space().i32(b);
                if (sc.fields() != 2) {
                    // ABWEICHUNG: Das Original schickt die nicht gelesenen Zahlen als nicht belegte Stapelwerte.
                    add(diag, line, "plparser.bad_value", "Name ohne zwei Zahlen: " + printable(v));
                    break;
                }
                out.name = std::make_pair(a, b);
                break;
            }
            case UnitDataKey::SetDormant:
            case UnitDataKey::Visible: {
                const int b = crt_bool(v);
                if (b < 0) {
                    add(diag, line, "plparser.bad_value", "weder true noch false: " + printable(v));
                    break;
                }
                (cmd == UnitDataKey::SetDormant ? out.dormant : out.visible) = b == 1;
                break;
            }
            case UnitDataKey::DormantActivity:
                out.dormant_activity = crt_atoi(v);
                break;
            case UnitDataKey::HpScale: {
                // plparse_scale_493570: sscanf "%f" 0x569208 lässt scale bei Fehlschlag stehen; geprüft wird danach.
                std::string_view in = v;
                float f = 0;
                if (data::scan_float(in, f)) scale = f;
                if (scale > 0.0f && scale < 100.0f) scale_found = true;
                break;
            }
            case UnitDataKey::AddWeapon:
            case UnitDataKey::AddAmmo:
            case UnitDataKey::Hp:
            case UnitDataKey::Arm:
            case UnitDataKey::Exp:
            case UnitDataKey::Grade:
                break;  // gelesen, ohne Wirkung
        }
    }
    if (scale_found) out.hp_scale = scale;
    return out;
}

// ---- Bugdaten ------------------------------------------------------------------------------------------------

std::span<const std::string_view> bug_data_keys() {
    return kBugDataKeys;
}

Result<BugData> parse_bug_data(std::string_view text, int unit_type, Diagnostics* diag) {
    BugData out;
    std::string buf;
    int line = 1;
    const size_t size = text.size();
    // Wie parse_state_lines_43e670: i läuft bis zur Dateilänge einschließlich; an i == Länge endet die letzte Zeile.
    // ABWEICHUNG: Das Original liest dort ein Byte hinter dem Puffer (es wird durch die Null ersetzt). Puffer ohne die
    // Grenze von 1024 Byte des Originals.
    for (size_t i = 0; i <= size; ++i) {
        const char c = i < size ? text[i] : '\0';
        buf.push_back(lower(c));
        const bool newline = i < size && c == '\n';
        if (!newline && i != size) continue;
        buf.back() = '\0';
        const std::string_view s = c_text(buf);
        int k = 0;
        while (k < kBugDataKeyCount && !starts_with(s, kBugDataKeys[static_cast<size_t>(k)])) ++k;
        std::string name;
        switch (k) {
            case 0:  // Kommentar
                break;
            case 1: {  // state "%s = %d", nur 1 oder 2
                data::Scanner sc(s);
                int32_t v = 0;
                key_eq(sc, name).i32(v);
                if (sc.fields() == 2 && static_cast<uint32_t>(v) < 3 && v != 0) {
                    out.state = v;
                } else {
                    // ABWEICHUNG bei zu wenigen Feldern: das Original prüft den nicht belegten Stapelwert.
                    add(diag, line, "bug.no_effect", "state ohne Wert 1 oder 2: " + printable(s));
                }
                break;
            }
            case 2: {  // group "%s = %d"; ORIGINAL: trifft auch group_dist
                data::Scanner sc(s);
                int32_t v = 0;
                key_eq(sc, name).i32(v);
                if (sc.fields() == 2) {
                    out.groups.push_back(v);
                } else {
                    // ABWEICHUNG: Das Original trägt den nicht belegten Stapelwert als Gruppe ein.
                    add(diag, line, "bug.no_effect", "group ohne Zahl: " + printable(s));
                }
                break;
            }
            case 3:  // group_dist: nie erreicht, "group" steht davor und ist ein Präfix
                break;
            case 4: {  // aggression "%s = %i" direkt nach +0x54
                data::Scanner sc(s);
                int32_t v = 0;
                key_eq(sc, name);
                check_radix(sc.rest(), line, diag, "bug.radix");
                sc.i32(v);
                if (sc.fields() == 2) {
                    out.level_54 = v;
                } else {
                    add(diag, line, "bug.no_effect", "aggression ohne Zahl: " + printable(s));
                }
                break;
            }
            case 5: {  // psi_level "%s = %i", höchstens 5, nach +0x54
                data::Scanner sc(s);
                int32_t v = 0;
                key_eq(sc, name);
                check_radix(sc.rest(), line, diag, "bug.radix");
                sc.i32(v);
                if (sc.fields() == 2) {
                    if (v > 5) v = 5;
                    out.level_54 = v;
                    out.psi_level = v;
                } else {
                    // ABWEICHUNG: Das Original schreibt den nicht belegten Stapelwert nach +0x54.
                    add(diag, line, "bug.no_effect", "psi_level ohne Zahl: " + printable(s));
                }
                break;
            }
            case 6: {  // brain_bughole_group
                if (!bug_type_has_brain(unit_type)) {
                    add(diag, line, "bug.not_brain", std::string(kNotBrainLog));
                    break;
                }
                data::Scanner sc(s);
                int32_t v = 0;
                key_eq(sc, name).i32(v);
                if (sc.fields() == 2) {
                    out.brain_bughole_group = v;
                } else {
                    add(diag, line, "bug.parse_failed", std::string(kParseFailedLog) + printable(s) + ".");
                }
                break;
            }
            default:
                add(diag, line, "bug.unknown",
                    std::string(kBugUnknownLog) + printable(s) + std::string(kBugUnknownTail));
                break;
        }
        buf.clear();
        if (newline) ++line;
    }
    return out;
}

// ---- Alles eines Einsatzes -----------------------------------------------------------------------------------

namespace {

void forward(const Diagnostics& from, const std::string& path, Diagnostics* to) {
    if (!to) return;
    for (const Diagnostic& d : from) to->push_back({d.line, d.code, path + ": " + d.text});
}

bool is_bughole_name(std::string_view n) {
    return n.size() > 7 && files::iequals(n.substr(0, 3), "bh_") && files::iequals(n.substr(n.size() - 4), ".txt");
}

}  // namespace

Result<MissionFiles> load_mission_files(const files::FileSystem& fs, const LevelEntry& level,
                                        const game_data::UnitTypeLookup& types, Diagnostics* diag,
                                        const ProjectileTest& is_projectile) {
    MissionFiles out;
    out.mission = std::string(level.name);
    const std::string dir = "missions/" + out.mission;
    if (!fs.is_dir(dir)) return Error{"Ordner fehlt: " + dir};

    const std::string ppath = placement_path(out.mission);
    if (const auto text = fs.read_text(ppath)) {
        Diagnostics d;
        auto placement = parse_placement(*text, types, &d, is_projectile);
        forward(d, ppath, diag);
        if (!placement) return Error{ppath + ": " + placement.error()};
        out.placement = placement.take();
        for (PlacementUnit& u : out.placement->units) {
            std::optional<BugData> bug;
            if (!u.data_ref.empty()) {
                // Je Verweis einmal laden (find_by_name_487420 vergleicht die genaue Schreibung).
                size_t idx = 0;
                while (idx < out.data_files.size() && out.data_files[idx].ref != u.data_ref) ++idx;
                if (idx == out.data_files.size()) {
                    MissionDataFile f;
                    f.ref = u.data_ref;
                    f.path = data_file_path(u.data_ref);
                    if (const auto t = fs.read_text(f.path)) {
                        f.found = true;
                        f.text = *t;
                        Diagnostics dd;
                        f.unit = parse_unit_data(f.text, &dd).take();
                        forward(dd, f.path, diag);
                    } else {
                        add(diag, u.data_line, "mission.data_missing", ppath + ": Datendatei fehlt: " + f.ref);
                    }
                    out.data_files.push_back(std::move(f));
                }
                u.data_file = static_cast<int>(idx);
                const MissionDataFile& f = out.data_files[idx];
                if (f.found && bug_type_reads_bug_data(u.type)) {
                    Diagnostics dd;
                    bug = parse_bug_data(f.text, u.type, &dd).take();
                    forward(dd, f.path, diag);
                }
            }
            out.unit_bug_data.push_back(std::move(bug));
        }
    }

    for (const std::string& name : fs.list(dir)) {
        if (!is_bughole_name(name)) continue;
        const std::string path = dir + "/" + name;
        const auto text = fs.read_text(path);
        if (!text) {
            add(diag, 0, "mission.bughole_read", path + ": nicht lesbar");
            continue;
        }
        Diagnostics d;
        MissionBughole b;
        b.note = name.substr(3, name.size() - 7);
        b.file = parse_bughole(*text, &d).take();
        forward(d, path, diag);
        out.bugholes.push_back(std::move(b));
    }
    return out;
}

}  // namespace restta::mission
