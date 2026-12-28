#include "game_data/mod_save.h"

#include <charconv>
#include <optional>
#include <system_error>
#include <utility>
#include <vector>

namespace restta::game_data {
namespace {

constexpr std::string_view kSection = "MODDATA";

size_t cost(std::string_view key, std::string_view value) {
    return key.size() + value.size() + kModEntryBytes;
}

size_t cost(const ModValues& values, std::string_view mod) {
    size_t n = 0;
    for (const auto& [folder, entries] : values) {
        if (!mod.empty() && folder != mod) continue;
        for (const auto& [key, value] : entries) n += cost(key, value);
    }
    return n;
}

// Bytes that would end the token, the line or be read as quotes by the INI rules.
std::string encode(std::string_view s) {
    static constexpr char kHex[] = "0123456789ABCDEF";
    std::string out;
    for (const char ch : s) {
        const auto c = static_cast<unsigned char>(ch);
        if (c > 0x20 && c < 0x7f && c != '%' && c != '"' && c != '\'') {
            out += ch;
        } else {
            out += '%';
            out += kHex[c >> 4];
            out += kHex[c & 15];
        }
    }
    return out;
}

std::optional<std::string> decode(std::string_view s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] != '%') {
            out += s[i];
            continue;
        }
        unsigned byte = 0;
        const char* first = s.data() + i + 1;
        if (i + 2 >= s.size() || std::from_chars(first, first + 2, byte, 16).ptr != first + 2) return std::nullopt;
        out += static_cast<char>(byte);
        i += 2;
    }
    return out;
}

template <typename T>
std::optional<T> number(std::string_view s) {
    T v{};
    const auto r = std::from_chars(s.data(), s.data() + s.size(), v);
    if (s.empty() || r.ec != std::errc() || r.ptr != s.data() + s.size()) return std::nullopt;
    return v;
}

std::vector<std::string_view> tokens(std::string_view line) {
    std::vector<std::string_view> out;
    while (!line.empty() && out.size() < 5) {
        const size_t space = line.find(' ');
        out.push_back(line.substr(0, space));
        line.remove_prefix(space == std::string_view::npos ? line.size() : space + 1);
    }
    return out;
}

// The map that the scope token names; nullptr for an unknown scope or a slot without a soldier.
ModValues* values_of(PlatoonFile& p, std::string_view scope) {
    if (scope == "c") return &p.mod_data.campaign;
    if (scope == "p") return &p.mod_data.platoon;
    if (scope.empty() || scope.front() != 'u') return nullptr;
    const auto slot = number<int>(scope.substr(1));
    if (!slot || *slot < 0 || *slot >= kPlatoonUnitSlots) return nullptr;
    auto& unit = p.units[static_cast<size_t>(*slot)];
    return unit ? &unit->mod_data : nullptr;
}

struct Used {
    std::map<std::string, size_t> per_mod;
    size_t all = 0;
};

bool read_line(std::string_view line, PlatoonFile& p, Used& used) {
    const std::vector<std::string_view> t = tokens(line);
    if (t.size() < 3) return false;
    const auto mod = decode(t[0]);
    if (!mod || mod->empty() || mod->size() > kMaxModFolderBytes) return false;
    if (t[1] == "v") {
        const auto version = number<int32_t>(t[2]);
        if (!version || t.size() != 3) return false;
        p.mod_data.versions.emplace(*mod, *version);
        return true;
    }
    ModValues* values = values_of(p, t[1]);
    if (!values || t.size() != 4) return false;
    const auto key = decode(t[2]);
    auto value = decode(t[3]);
    if (!key || !value || key->empty() || key->size() > kMaxModKeyBytes || value->size() > kMaxModValueBytes)
        return false;
    size_t& mine = used.per_mod[*mod];
    const size_t n = cost(*key, *value);
    if (mine + n > kMaxModBytes || used.all + n > kMaxAllModBytes) return false;
    if ((*values)[*mod].emplace(*key, std::move(*value)).second) {
        mine += n;
        used.all += n;
    }
    return true;
}

}  // namespace

ModSave mod_save_of(const PlatoonFile& p) {
    ModSave save;
    save.data = p.mod_data;
    for (size_t i = 0; i < p.units.size(); ++i)
        if (const auto& unit = p.units[i]) save.soldiers[i] = unit->mod_data;
    return save;
}

void apply_mod_save(const ModSave& save, PlatoonFile& p) {
    p.mod_data = save.data;
    for (size_t i = 0; i < p.units.size(); ++i)
        if (auto& unit = p.units[i]) unit->mod_data = save.soldiers[i];
}

size_t mod_bytes(const ModSave& save, std::string_view mod) {
    size_t n = cost(save.data.campaign, mod) + cost(save.data.platoon, mod);
    for (const ModValues& s : save.soldiers) n += cost(s, mod);
    return n;
}

void write_mod_section(std::string& text, const PlatoonFile& p) {
    std::string lines;
    int n = 0;
    const auto line = [&](std::string_view mod, const std::string& rest) {
        lines += "d" + std::to_string(n++) + "=" + encode(mod) + " " + rest + "\n";
    };
    const auto values = [&](const ModValues& v, const std::string& scope) {
        for (const auto& [mod, entries] : v)
            for (const auto& [key, value] : entries) line(mod, scope + " " + encode(key) + " " + encode(value));
    };
    for (const auto& [mod, version] : p.mod_data.versions) line(mod, "v " + std::to_string(version));
    values(p.mod_data.campaign, "c");
    values(p.mod_data.platoon, "p");
    for (size_t i = 0; i < p.units.size(); ++i) {
        // The same condition as for the Unit line: without one the reader has no soldier for the values.
        const auto& unit = p.units[i];
        if (unit && !unit->name.empty()) values(unit->mod_data, "u" + std::to_string(i));
    }
    if (lines.empty()) return;
    text += "[" + std::string(kSection) + "]\n" + lines;
}

void read_mod_section(const data::Ini& ini, PlatoonFile& p, Diagnostics* diag) {
    Used used;
    size_t dropped = 0;
    for (const std::string_view line : ini.values(kSection))
        if (!read_line(line, p, used)) ++dropped;
    if (dropped != 0 && diag)
        diag->push_back(Diagnostic{0, std::string(kPltDiagModData),
                                   "[MODDATA] " + std::to_string(dropped) + " Zeilen kaputt oder über der Grenze"});
}

}  // namespace restta::game_data
