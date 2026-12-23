// Missionsdateien (Belege im Kopf von mission_files.h).
//
// Exe-Tabellen (Entscheidung 13.1, architektur.md 15; ein eigenes *_table.cpp war für dieses Paket nicht vorgesehen,
// die Tabellen stehen darum hier). Stand: StarshipTroopers.exe Nvidia-Stand (PE-Zeitstempel 0x3bdd24e3), Basis
// 0x400000; v1.0 und v1.1 nicht geprüft. Datentest jedes Eintrags gegen die Exe: tests/mission/test_mission_files.cpp.
// Die Schlüsseltabellen des PLParser (0x56aef8) und der Bugdaten (0x564658) stehen in unit_data_file.cpp und
// bug_data_file.cpp.
// - Zeilenarten der Platzierung 0x487f24: 16 Byte für 'A' bis 'P' (Wert = Fall der Sprungtabelle 0x487f0c),
//   gelesen von placement_file_import_487a90.
// - Übergangene Platzierungstypen 0x487f3c: 0xc0 Byte für Typ 8 bis 0xc7 (0 = übergehen, 1 = weiter), gelesen von
//   placement_file_import_487a90 (Sprungtabelle 0x487f34). Hier als Liste der sechs Typen mit Wert 0.
#include "mission/mission_files.h"

#include "data/scan.h"
#include "mission/file_text.h"

#include <array>
#include <cmath>

namespace restta::mission {

namespace {

using file_text::add;
using file_text::c_text;
using file_text::printable;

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

// " %c %s %d ( %f , %f , %f ) ( %f , %f, %f )" 0x56a7c0 in u; vor dem letzten Komma kein Leerraum erlaubt. Rückgabe
// der Felder von sscanf.
int scan_unit_line(std::string_view s, PlacementUnit& u) {
    data::Scanner sc(s);
    char c = 0;
    sc.space().chr(c).space().word(u.type_name).space().u32_wrap(u.owner_mask).space().literal('(').space();
    sc.f32(u.position.x).space().literal(',').space().f32(u.position.y).space().literal(',').space();
    sc.f32(u.position.z).space().literal(')').space().literal('(').space();
    sc.f32(u.facing.x).space().literal(',').space().f32(u.facing.y).literal(',').space();
    sc.f32(u.facing.z).space().literal(')');
    return sc.fields();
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
        PlacementUnit u;
        if (scan_unit_line(s, u) < 9) {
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
                                 const game_data::UnitTypeLookup& types, Diagnostics* diag) {
    return load_placement(fs, mission, PlacementTypes{types, {}}, diag);
}

Result<Placement> load_placement(const files::FileSystem& fs, std::string_view mission, const PlacementTypes& types,
                                 Diagnostics* diag) {
    const std::string path = placement_path(mission);
    const auto text = fs.read_text(path);
    if (!text) return Error{"Datei fehlt: " + path};
    return parse_placement(*text, types.types, diag, types.is_projectile);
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

// Datendateien und Wanzenloch-Dateien eines Einsatzes in out.
class MissionLoader {
public:
    MissionLoader(const files::FileSystem& fs, MissionFiles& out, Diagnostics* diag)
        : fs_(fs), out_(out), diag_(diag) {}

    // Datendatei der Einheit (je Verweis einmal geladen) und ihre Bugdaten.
    std::optional<BugData> unit_data(PlacementUnit& u, const std::string& ppath) {
        if (u.data_ref.empty()) return std::nullopt;
        const size_t idx = data_file_index(u, ppath);
        u.data_file = static_cast<int>(idx);
        const MissionDataFile& f = out_.data_files[idx];
        if (!f.found || !bug_type_reads_bug_data(u.type)) return std::nullopt;
        Diagnostics dd;
        std::optional<BugData> bug = parse_bug_data(f.text, u.type, &dd).take();
        forward(dd, f.path, diag_);
        return bug;
    }

    void bughole_files(const std::string& dir) {
        for (const std::string& name : fs_.list(dir)) {
            if (!is_bughole_name(name)) continue;
            const std::string path = dir + "/" + name;
            const auto text = fs_.read_text(path);
            if (!text) {
                add(diag_, 0, "mission.bughole_read", path + ": nicht lesbar");
                continue;
            }
            Diagnostics d;
            MissionBughole b;
            b.note = name.substr(3, name.size() - 7);
            b.file = parse_bughole(*text, &d).take();
            forward(d, path, diag_);
            out_.bugholes.push_back(std::move(b));
        }
    }

private:
    // Je Verweis einmal laden (find_by_name_487420 vergleicht die genaue Schreibung).
    size_t data_file_index(const PlacementUnit& u, const std::string& ppath) {
        size_t idx = 0;
        while (idx < out_.data_files.size() && out_.data_files[idx].ref != u.data_ref) ++idx;
        if (idx < out_.data_files.size()) return idx;
        MissionDataFile f;
        f.ref = u.data_ref;
        f.path = data_file_path(u.data_ref);
        if (const auto t = fs_.read_text(f.path)) {
            f.found = true;
            f.text = *t;
            Diagnostics dd;
            f.unit = parse_unit_data(f.text, &dd).take();
            forward(dd, f.path, diag_);
        } else {
            add(diag_, u.data_line, "mission.data_missing", ppath + ": Datendatei fehlt: " + f.ref);
        }
        out_.data_files.push_back(std::move(f));
        return idx;
    }

    const files::FileSystem& fs_;
    MissionFiles& out_;
    Diagnostics* diag_;
};

}  // namespace

Result<MissionFiles> load_mission_files(const files::FileSystem& fs, const LevelEntry& level,
                                        const game_data::UnitTypeLookup& types, Diagnostics* diag) {
    return load_mission_files(fs, level, PlacementTypes{types, {}}, diag);
}

Result<MissionFiles> load_mission_files(const files::FileSystem& fs, const LevelEntry& level,
                                        const PlacementTypes& types, Diagnostics* diag) {
    MissionFiles out;
    out.mission = std::string(level.name);
    const std::string dir = "missions/" + out.mission;
    if (!fs.is_dir(dir)) return Error{"Ordner fehlt: " + dir};

    MissionLoader loader(fs, out, diag);
    const std::string ppath = placement_path(out.mission);
    if (const auto text = fs.read_text(ppath)) {
        Diagnostics d;
        auto placement = parse_placement(*text, types.types, &d, types.is_projectile);
        forward(d, ppath, diag);
        if (!placement) return Error{ppath + ": " + placement.error()};
        out.placement = placement.take();
        for (PlacementUnit& u : out.placement->units) out.unit_bug_data.push_back(loader.unit_data(u, ppath));
    }
    loader.bughole_files(dir);
    return out;
}

}  // namespace restta::mission
