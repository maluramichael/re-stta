// Datendateien der Einheiten (PLParser; Belege im Kopf von unit_data_file.h).
//
// Exe-Tabelle (Entscheidung 13.1, architektur.md 15). Stand: StarshipTroopers.exe Nvidia-Stand (PE-Zeitstempel
// 0x3bdd24e3), Basis 0x400000; v1.0 und v1.1 nicht geprüft. Datentest jedes Eintrags gegen die Exe:
// tests/mission/test_mission_files.cpp.
// - Schlüsseltabelle des PLParser 0x56aef8: 21 Einträge zu 8 Byte (bis 0x56afa0), +0x00 Zeiger auf den Schlüssel,
//   +0x04 Befehlsnummer (hier überall gleich dem Index). Gelesen von plparse_keyword_492e40 (_strcmpi, erster Treffer).
#include "mission/unit_data_file.h"

#include "core/files.h"
#include "data/scan.h"
#include "mission/file_text.h"

#include <array>

namespace restta::mission {

namespace {

using file_text::add;
using file_text::printable;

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

constexpr std::string_view kInvalidLog = "PLParser: Invalid command [";  // 0x56b06c

constexpr size_t kPlLineMax = 0x100;  // read_line_492df0(..., 0x100)

// atoi der CRT (0x54e83f): Leerraum, Vorzeichen, Ziffern, sonst 0. Über data::scan_i32 (gleiche Regeln, Überlauf
// modulo 2^32 wie atol der CRT).
int32_t crt_atoi(std::string_view s) {
    int32_t v = 0;
    return data::scan_i32(s, v) ? v : 0;
}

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

// plparse_keyword_492e40: Stelle des '=' hinter dem Schlüssel; npos, wenn Leerraum nach dem ersten Zeichen davor
// steht oder kein '=' kommt (Befehl -1).
size_t key_end(std::string_view s) {
    bool started = false;
    for (size_t i = 0; i < s.size(); ++i) {
        if (data::crt_isspace(s[i])) {
            if (started) break;
        } else {
            started = true;
        }
        if (s[i] == '=') return i;
    }
    return std::string_view::npos;
}

const UnitDataKeyName* find_key(std::string_view key) {
    for (const UnitDataKeyName& k : kUnitDataKeys)
        if (files::iequals(k.name, key)) return &k;
    return nullptr;
}

bool clears_flags(UnitDataKey cmd) {
    return cmd == UnitDataKey::AndFlagsC || cmd == UnitDataKey::ExcAndFlagsC || cmd == UnitDataKey::IncAndFlagsC;
}

// plparse_commands_493060 und plparse_scale_493570 über die Zeilen einer Datei.
class UnitDataReader {
public:
    explicit UnitDataReader(Diagnostics* diag) : diag_(diag) {}

    // false: unbekannter Schlüssel, das Lesen endet.
    bool line(std::string_view s, int line) {
        const size_t eq = key_end(s);
        if (eq == std::string_view::npos) {
            // Befehl -1: übergangen. Mit '=' dahinter ("Rank = 7") eine Diagnose, sonst Kommentar.
            if (s.find('=') != std::string_view::npos)
                add(diag_, line, "plparser.skipped", "Leerraum vor '=', Zeile übergangen: " + printable(s));
            return true;
        }
        // Leerraum vor dem Schlüssel gehört zum Schlüssel (der Vergleich beginnt am Zeilenanfang).
        const std::string_view key = s.substr(0, eq);
        const UnitDataKeyName* hit = find_key(key);
        if (!hit) {
            // ORIGINAL: Logzeile 0x56b06c und Ende der Datei (beide Durchläufe 0x493060 und 0x493570).
            add(diag_, line, "plparser.invalid", std::string(kInvalidLog) + printable(key) + "]");
            out_.stopped = true;
            return false;
        }
        const auto cmd = static_cast<UnitDataKey>(hit->command);
        const std::optional<std::string> tok = next_token(s.substr(eq + 1));
        out_.commands.push_back({cmd, tok, line});
        if (!tok) {
            // ABWEICHUNG bei User: Das Original fällt in den Fall Rank durch (Sprungtabelle 0x493514: 0x4930da, dann
            // 0x493114) und ruft string_next_token_492f40 mit dem Nullzeiger, den der erste Aufruf geliefert hat;
            // dort zählt repne scasb (0x492f52) ohne Nullprüfung: Absturz (per dumpbin geprüft). Bei den übrigen
            // Schlüsseln ohne Wirkung wie im Original.
            add(diag_, line, "plparser.no_value", "ohne Wert: " + printable(s));
            return true;
        }
        apply(cmd, *tok, line);
        return true;
    }

    UnitData finish() {
        if (scale_found_) out_.hp_scale = scale_;
        return std::move(out_);
    }

private:
    void apply(UnitDataKey cmd, const std::string& v, int line) {
        switch (cmd) {
            case UnitDataKey::User:
                out_.user = v;
                break;
            case UnitDataKey::Rank:
                out_.rank = crt_atoi(v);
                break;
            case UnitDataKey::AndFlagsC:
            case UnitDataKey::ExcAndFlagsC:
            case UnitDataKey::IncAndFlagsC:
            case UnitDataKey::OrFlags:
            case UnitDataKey::ExcOrFlags:
            case UnitDataKey::IncOrFlags:
                edit_flags(cmd, v);
                break;
            case UnitDataKey::ProfileId:
                out_.profile_id = crt_atoi(v);
                break;
            case UnitDataKey::Label:
                // ABWEICHUNG: 0x49b310 kopiert ohne Grenze nach +0x100; hier ein eigener Text.
                out_.label = v;
                break;
            case UnitDataKey::Name:
                read_name(v, line);
                break;
            case UnitDataKey::SetDormant:
            case UnitDataKey::Visible:
                read_bool(cmd, v, line);
                break;
            case UnitDataKey::DormantActivity:
                out_.dormant_activity = crt_atoi(v);
                break;
            case UnitDataKey::HpScale:
                read_hp_scale(v);
                break;
            case UnitDataKey::AddWeapon:
            case UnitDataKey::AddAmmo:
            case UnitDataKey::Hp:
            case UnitDataKey::Arm:
            case UnitDataKey::Exp:
            case UnitDataKey::Grade:
                break;  // gelesen, ohne Wirkung
        }
    }

    void edit_flags(UnitDataKey cmd, const std::string& v) {
        FlagEdit& e = cmd == UnitDataKey::AndFlagsC || cmd == UnitDataKey::OrFlags         ? out_.flags_18
                      : cmd == UnitDataKey::ExcAndFlagsC || cmd == UnitDataKey::ExcOrFlags ? out_.flags_3c
                                                                                           : out_.flags_38;
        const auto bits = static_cast<uint32_t>(crt_atoi(v));
        if (clears_flags(cmd)) {
            e.keep &= ~bits;
            e.set &= ~bits;
        } else {
            e.set |= bits;
        }
    }

    void read_name(const std::string& v, int line) {
        data::Scanner sc(v);  // "%d %d" 0x56b0b8
        int32_t a = 0, b = 0;
        sc.i32(a).space().i32(b);
        if (sc.fields() != 2) {
            // ABWEICHUNG: Das Original schickt die nicht gelesenen Zahlen als nicht belegte Stapelwerte.
            add(diag_, line, "plparser.bad_value", "Name ohne zwei Zahlen: " + printable(v));
            return;
        }
        out_.name = std::make_pair(a, b);
    }

    void read_bool(UnitDataKey cmd, const std::string& v, int line) {
        const int b = crt_bool(v);
        if (b < 0) {
            add(diag_, line, "plparser.bad_value", "weder true noch false: " + printable(v));
            return;
        }
        (cmd == UnitDataKey::SetDormant ? out_.dormant : out_.visible) = b == 1;
    }

    void read_hp_scale(const std::string& v) {
        // plparse_scale_493570: sscanf "%f" 0x569208 lässt scale bei Fehlschlag stehen; geprüft wird danach.
        std::string_view in = v;
        float f = 0;
        if (data::scan_float(in, f)) scale_ = f;
        if (scale_ > 0.0f && scale_ < 100.0f) scale_found_ = true;
    }

    UnitData out_;
    Diagnostics* diag_;
    // Zustand von plparse_scale_493570: Faktor ab 1.0, gilt, sobald einmal 0 < f < 100 gelesen wurde.
    float scale_ = 1.0f;
    bool scale_found_ = false;
};

}  // namespace

std::span<const UnitDataKeyName> unit_data_keys() {
    return kUnitDataKeys;
}

Result<UnitData> parse_unit_data(std::string_view text, Diagnostics* diag) {
    UnitDataReader reader(diag);
    PlLines lines(text);
    std::string buf;
    int line = 0;
    bool long_line = false;
    while (lines.next(buf, line, long_line)) {
        if (long_line) add(diag, line, "plparser.long_line", "Zeile über 0x100 Zeichen geteilt");
        if (!reader.line(buf, line)) break;
    }
    return reader.finish();
}

}  // namespace restta::mission
