// Missions-Auswahl interface.txt (Schnittstelle und Belege in game_data/mission_interface.h).
#include "game_data/mission_interface.h"

#include "data/ini.h"
#include "data/scan.h"
#include "game_data/locale.h"

#include <string>
#include <utility>

namespace restta::game_data {

namespace {

// Abschnitte in der Lesereihenfolge von 0x52b5d0.
constexpr std::string_view kBugs = "bugs";            // 0x58cb58
constexpr std::string_view kTech = "tech";            // 0x58cb50
constexpr std::string_view kMandatory = "mandatory";  // 0x58cb44
constexpr std::string_view kExcluded = "excluded";    // 0x58cb38
constexpr std::string_view kVisitors = "visitors";    // 0x58cb2c

// Namenspuffer in 0x52b720 und 0x52b7a0: 0x100 Byte einschließlich Nullbyte.
constexpr size_t kNameBuffer = 0x100;

void add(Diagnostics* diag, int line, const char* code, std::string text) {
    if (diag) diag->push_back({line, code, std::move(text)});
}

// Die gelesene Datei: Abschnitte, Rohtext für Zeilennummern, Diagnosen.
struct Source {
    const data::Ini& ini;
    std::string_view text;
    Diagnostics* diag;
};

// Liest einen Abschnitt wie 0x403820 mit max = -1 und einem Rückruf, der bei leerem Wert 0 liefert. fn bekommt
// (Schlüssel, Wert) für jeden nicht leeren Wert. Meldet danach Schlüssel, die nicht mehr gelesen werden.
template <typename Fn>
void read_section(const Source& src, std::string_view section, Fn fn) {
    const data::Ini& ini = src.ini;
    int end = 0;
    ini.for_each_line(section, "line", [&](int n, std::string_view value) {
        end = n;
        if (value.empty()) return false;
        const std::string key = "line" + std::to_string(n);
        if (const auto raw = ini.get(section, key); raw && raw->size() > value.size()) {
            // ORIGINAL: Puffer 1000 in 0x403820, längere Werte gekürzt.
            add(src.diag, detail::ini_key_line(src.text, section, key), "interface.long",
                "[" + std::string(section) + "] " + key + ": Wert auf 999 Zeichen gekürzt");
        }
        fn(key, value);
        end = n + 1;
        return true;
    });
    for (const std::string_view key : ini.keys(section)) {
        const int n = detail::line_key_index(key);
        if (n >= 0 && n <= end) continue;  // end ist, falls vorhanden, der leere Wert, an dem der Abschnitt endete
        add(src.diag, detail::ini_key_line(src.text, section, key), "interface.ignored",
            "[" + std::string(section) + "] " + std::string(key) + ": vom Original nicht gelesen");
    }
}

// "%s %d" (0x58cc24) wie sscanf in 0x52b720/0x52b7a0.
InterfaceUnit scan_unit(const Source& src, std::string_view section, const std::string& key, std::string_view value) {
    InterfaceUnit u;
    data::Scanner s(value);
    s.word(u.type).space().i32(u.count);
    if (s.fields() < 2) {
        u.count = 0;
        add(src.diag, detail::ini_key_line(src.text, section, key), "interface.count",
            "[" + std::string(section) + "] " + key + ": keine Zahl hinter dem Typnamen, 0 angenommen");
    }
    if (u.type.size() >= kNameBuffer) {
        add(src.diag, detail::ini_key_line(src.text, section, key), "interface.name_long",
            "[" + std::string(section) + "] " + key + ": Typname länger als 255 Zeichen");
    }
    return u;
}

}  // namespace

std::string mission_interface_path(std::string_view mission) {
    return "missions/" + std::string(mission) + "/interface.txt";
}

Result<MissionInterface> parse_mission_interface(std::string_view text, Diagnostics* diag) {
    const data::Ini ini = data::Ini::parse(text);
    if (!ini.has_section(kBugs) && !ini.has_section(kTech) && !ini.has_section(kMandatory) &&
        !ini.has_section(kExcluded) && !ini.has_section(kVisitors)) {
        return Error{"keiner der Abschnitte bugs, tech, mandatory, excluded, visitors vorhanden"};
    }
    MissionInterface out;
    const Source src{ini, text, diag};
    read_section(src, kBugs, [&](const std::string&, std::string_view v) { out.bugs.emplace_back(v); });
    read_section(src, kTech, [&](const std::string& key, std::string_view v) {
        out.tech.push_back(scan_unit(src, kTech, key, v));
    });
    read_section(src, kMandatory, [&](const std::string& key, std::string_view v) {
        out.mandatory.push_back(scan_unit(src, kMandatory, key, v));
    });
    read_section(src, kExcluded, [&](const std::string&, std::string_view v) { out.excluded.emplace_back(v); });
    read_section(src, kVisitors, [&](const std::string&, std::string_view v) { out.visitors.emplace_back(v); });
    return out;
}

Result<MissionInterface> load_mission_interface(const files::FileSystem& fs, std::string_view mission,
                                                Diagnostics* diag) {
    const std::string path = mission_interface_path(mission);
    const auto text = fs.read_text(path);
    if (!text) return Error{"interface.txt fehlt: " + path};
    auto out = parse_mission_interface(*text, diag);
    if (!out) return Error{path + ": " + out.error()};
    return out;
}

InterfaceTable resolve_mission_interface(const MissionInterface& mi, const UnitTypeLookup& types, Diagnostics* diag) {
    InterfaceTable table{};
    const auto unknown = [&](std::string_view section, std::string_view name, const char* message) {
        add(diag, 0, "interface.unknown",
            "[" + std::string(section) + "] unbekannter Typ " + std::string(name) + " beendet den Abschnitt (Meldung " +
                message + ")");
    };
    // Rückrufe 0x52b6d0, 0x52b850, 0x52b8a0: Name ganz (sscanf nur in tech/mandatory).
    const auto flags = [&](const std::vector<std::string>& names, std::string_view section, const char* message,
                           bool InterfaceEntry::* field) {
        for (const auto& name : names) {
            const auto i = types.index_of(name);
            if (!i || *i < 0 || *i >= kUnitTypeCount) {
                unknown(section, name, message);
                return;
            }
            table[static_cast<size_t>(*i)].*field = true;
        }
    };
    // Rückrufe 0x52b720, 0x52b7a0.
    const auto units = [&](const std::vector<InterfaceUnit>& list, std::string_view section, const char* message,
                           bool InterfaceEntry::* field, int32_t InterfaceEntry::* count) {
        for (const auto& u : list) {
            const auto i = types.index_of(u.type);
            if (!i || *i < 0 || *i >= kUnitTypeCount) {
                unknown(section, u.type, message);
                return;
            }
            table[static_cast<size_t>(*i)].*field = true;
            table[static_cast<size_t>(*i)].*count = u.count;
        }
    };
    flags(mi.bugs, kBugs, "0x58cb9c", &InterfaceEntry::bug);
    units(mi.tech, kTech, "0x58cbe0", &InterfaceEntry::tech, &InterfaceEntry::tech_count);
    units(mi.mandatory, kMandatory, "0x58cc2c", &InterfaceEntry::mandatory, &InterfaceEntry::mandatory_count);
    flags(mi.excluded, kExcluded, "0x58cca8", &InterfaceEntry::excluded);
    flags(mi.visitors, kVisitors, "0x58ccf0", &InterfaceEntry::visitor);
    return table;
}

}  // namespace restta::game_data
