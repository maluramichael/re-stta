// Missionstexte (Schnittstelle und Belege in game_data/mission_text.h).
#include "game_data/mission_text.h"

#include "data/ini.h"

#include <string>
#include <utility>

namespace restta::game_data {

namespace {

// 0x58aedc, 0x58aed0, 0x58aec4, 0x58aebc, 0x58aeb4 (Schreibweise der Exe).
constexpr std::array<std::string_view, kMissionSectionCount> kSectionNames = {"Objectives", "Briefing", "DeBriefing",
                                                                              "Story", "Time"};

// 0x51e130 übergibt max = 10 an 0x403820. Wirkungslos, weil der Rückruf schon am ersten leeren Wert 0 liefert;
// hier trotzdem so übergeben, damit der Ablauf dem Original folgt.
constexpr int kReadMax = 10;

void add(Diagnostics* diag, int line, const char* code, std::string text) {
    if (diag) diag->push_back({line, code, std::move(text)});
}

// Text eines Abschnitts, const wie m.
template <typename Mission>
auto& section_of(Mission& m, MissionSection s) {
    switch (s) {
        case MissionSection::Objectives:
            return m.objectives;
        case MissionSection::Briefing:
            return m.briefing;
        case MissionSection::Debriefing:
            return m.debriefing;
        case MissionSection::Story:
            return m.story;
        case MissionSection::Time:
            break;
    }
    return m.time;
}

}  // namespace

std::string_view mission_section_name(MissionSection s) {
    const auto i = static_cast<size_t>(s);
    return i < kSectionNames.size() ? kSectionNames[i] : std::string_view{};
}

const std::string& MissionText::section(MissionSection s) const {
    return section_of(*this, s);
}

std::string& MissionText::section(MissionSection s) {
    return section_of(*this, s);
}

void append_mission_line(std::string& text, std::string_view value) {
    if (value.empty()) return;
    text += '\n';  // 0x5604e8
    if (value != ".") text.append(value.data(), value.size());
}

std::string mission_text_path(std::string_view mission, Language l) {
    return "missions/" + std::string(mission) + "/missiontext." + std::string(language_ext(l));
}

Result<MissionText> parse_mission_text(std::string_view text, Diagnostics* diag) {
    const data::Ini ini = data::Ini::parse(text);
    MissionText out;
    int present = 0;
    for (int i = 0; i < kMissionSectionCount; ++i) {
        const auto sec = static_cast<MissionSection>(i);
        const std::string_view name = kSectionNames[static_cast<size_t>(i)];
        std::string& dst = out.section(sec);
        if (!ini.has_section(name)) {
            add(diag, 0, "mission_text.section", "Abschnitt [" + std::string(name) + "] fehlt, Text leer");
            continue;
        }
        ++present;
        dst.clear();  // Puffer leeren (0x51e130)
        int end = 0;  // erster Index, den der Abschnitt nicht mehr übernimmt
        ini.for_each_line(
            name, "line",
            [&](int n, std::string_view value) {
                end = n;
                if (value.empty()) return false;  // 0x4038f0: leerer Wert beendet den Abschnitt
                const std::string key = "line" + std::to_string(n);
                if (const auto raw = ini.get(name, key); raw && raw->size() > value.size()) {
                    // ORIGINAL: Puffer 1000 in 0x403820, längere Werte gekürzt.
                    add(diag, detail::ini_key_line(text, name, key), "mission_text.long",
                        "[" + std::string(name) + "] " + key + ": Wert auf 999 Zeichen gekürzt");
                }
                append_mission_line(dst, value);
                end = n + 1;
                return true;
            },
            kReadMax);
        dst += '\n';  // strcat 0x5604e8 am Ende jedes Abschnitts
        if (dst.size() >= kMissionTextBuffer) {
            add(diag, 0, "mission_text.overflow",
                "[" + std::string(name) + "] " + std::to_string(dst.size()) +
                    " Byte, Puffer des Originals 10000 (dort Überlauf)");
        }
        for (const std::string_view key : ini.keys(name)) {
            const int n = detail::line_key_index(key);
            // Der Schlüssel end ist, falls vorhanden, der leere Wert, an dem der Abschnitt endete: gelesen.
            if (n >= 0 && n <= end) continue;
            add(diag, detail::ini_key_line(text, name, key), "mission_text.ignored",
                "[" + std::string(name) + "] " + std::string(key) + ": vom Original nicht gelesen");
        }
    }
    if (present == 0) return Error{"keiner der Abschnitte Objectives, Briefing, DeBriefing, Story, Time vorhanden"};
    return out;
}

Result<MissionText> load_mission_text(const files::FileSystem& fs, std::string_view mission, Language l,
                                      Diagnostics* diag) {
    const std::string path = mission_text_path(mission, l);
    const auto text = fs.read_text(path);
    if (!text) return Error{"Missionstext fehlt: " + path};
    auto out = parse_mission_text(*text, diag);
    if (!out) return Error{path + ": " + out.error()};
    return out;
}

}  // namespace restta::game_data
