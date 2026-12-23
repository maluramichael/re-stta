// Tests für game_data/mission_text.h: Absatzregel 0x4038fc, Abschnittsende, Diagnosen, Dateien der Installation.
#include "test.h"

#include "core/files.h"
#include "game_data/mission_text.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <string>

using namespace restta;
using namespace restta::game_data;

namespace {

int count_code(const Diagnostics& d, std::string_view code) {
    return static_cast<int>(std::count_if(d.begin(), d.end(), [&](const Diagnostic& x) { return x.code == code; }));
}

}  // namespace

TEST("game_data: Missionstext Absatzregel wie 0x4038fc") {
    std::string s;
    append_mission_line(s, "A");
    append_mission_line(s, ".");
    append_mission_line(s, "B");
    append_mission_line(s, ".x");
    append_mission_line(s, "");  // leer: nichts (beendet beim Lesen den Abschnitt)
    CHECK_EQ(s, std::string("\nA\n\nB\n.x"));
}

TEST("game_data: Missionstext Abschnitte ohne Groß-/Kleinschreibung") {
    Diagnostics d;
    auto t = parse_mission_text(
        "[objectives]\r\nline0=Ziel eins\r\nline1=.\r\nline2=^0 Ziel ^1 zwei\r\n"
        "[BRIEFING]\r\nline0= Text mit Rand \r\n"
        "[debriefing]\r\n"
        "[Story]\r\nline0=.\r\n"
        "[time]\r\nline0=0800\r\n",
        &d);
    REQUIRE(t.ok());
    CHECK_EQ(t->objectives, std::string("\nZiel eins\n\n^0 Ziel ^1 zwei\n"));
    CHECK_EQ(t->briefing, std::string("\nText mit Rand\n"));
    CHECK_EQ(t->debriefing, std::string("\n"));  // Abschnitt ohne Zeilen
    CHECK_EQ(t->story, std::string("\n\n"));
    CHECK_EQ(t->time, std::string("\n0800\n"));
    CHECK_EQ(&t->section(MissionSection::Time), &t->time);
    CHECK_EQ(&t->section(MissionSection::Debriefing), &t->debriefing);
    CHECK(d.empty());
}

TEST("game_data: Missionstext endet am ersten leeren oder fehlenden Wert") {
    Diagnostics d;
    auto t = parse_mission_text(
        "[Objectives]\nline0=A\nline1=\nline2=C\n"
        "[Briefing]\nline0=B\nline2=nach Lücke\nnotiz=x\n",
        &d);
    REQUIRE(t.ok());
    CHECK_EQ(t->objectives, std::string("\nA\n"));
    CHECK_EQ(t->briefing, std::string("\nB\n"));
    CHECK_EQ(count_code(d, "mission_text.ignored"), 3);
    for (const auto& x : d) {
        if (x.code != "mission_text.ignored") continue;
        if (x.text.find("line2") != std::string::npos && x.text.find("[Objectives]") != std::string::npos)
            CHECK_EQ(x.line, 4);
        if (x.text.find("line2") != std::string::npos && x.text.find("[Briefing]") != std::string::npos)
            CHECK_EQ(x.line, 7);
        if (x.text.find("notiz") != std::string::npos) CHECK_EQ(x.line, 8);
    }
    // Fehlende Abschnitte: Text "\n" wie bei leerer API-Antwort.
    CHECK_EQ(t->debriefing, std::string("\n"));
    CHECK_EQ(count_code(d, "mission_text.section"), 3);
}

TEST("game_data: Missionstext Fehler und Pufferhinweise") {
    CHECK(!parse_mission_text("").ok());
    CHECK(!parse_mission_text("[bugs]\nline0=x\n").ok());
    Diagnostics d;
    std::string text = "[Story]\n";
    for (int i = 0; i < 11; ++i) text += "line" + std::to_string(i) + "=" + std::string(950, 'a') + "\n";
    text += "line11=" + std::string(1500, 'b') + "\n";
    auto t = parse_mission_text(text, &d);
    REQUIRE(t.ok());
    // ABWEICHUNG: Text bleibt ganz (Original: 10000-Byte-Puffer läuft über); ORIGINAL: Wert auf 999 Zeichen gekürzt.
    CHECK_EQ(t->story.size(), size_t{1 + 11 * 951 + 999 + 1});
    CHECK_EQ(count_code(d, "mission_text.overflow"), 1);
    CHECK_EQ(count_code(d, "mission_text.long"), 1);
    for (const auto& x : d) {
        if (x.code == "mission_text.long") CHECK_EQ(x.line, 13);
    }
}

TEST("game_data: Missionstext Pfad und Laden") {
    CHECK_EQ(mission_text_path("c1m7", Language::German), std::string("missions/c1m7/missiontext.ger"));
    CHECK_EQ(mission_section_name(MissionSection::Debriefing), std::string_view("DeBriefing"));
    const std::string dir = test::temp_dir("game_data_mission_text");
    files::FileSystem fs(dir);
    CHECK(!load_mission_text(fs, "c9m9", Language::English).ok());
    REQUIRE(fs.write_text("Missions/C9M9/MissionText.eng", "[time]\r\nline0=Mittag\r\n"));
    auto t = load_mission_text(fs, "c9m9", Language::English);
    REQUIRE(t.ok());
    CHECK_EQ(t->time, std::string("\nMittag\n"));
    CHECK_EQ(MissionText{}.objectives, std::string("\n"));  // Ersatz bei fehlender Datei wie im Original
}

namespace {

// Summen über alle missiontext.* der Installation.
struct MissionTextStats {
    int files_read = 0;
    int diags = 0;
    int files_with_diag = 0;
    std::map<std::string, int> by_code;
    std::string absent;
};

// Eine Datei: jeder Abschnitt mit Zeilenumbruch am Anfang und Ende, unter dem Puffer, ohne Überlauf.
void check_mission_text(const files::FileSystem& fs, const std::string& m, Language l, MissionTextStats& st) {
    Diagnostics d;
    auto t = load_mission_text(fs, m, l, &d);
    REQUIRE(t.ok());
    ++st.files_read;
    st.diags += static_cast<int>(d.size());
    for (int i = 0; i < kMissionSectionCount; ++i) {
        const std::string& s = t->section(static_cast<MissionSection>(i));
        CHECK(!s.empty() && s.front() == '\n' && s.back() == '\n');
        CHECK(s.size() < kMissionTextBuffer);
    }
    CHECK_EQ(count_code(d, "mission_text.overflow"), 0);
    CHECK_EQ(count_code(d, "mission_text.long"), 0);
    if (!d.empty()) {
        ++st.files_with_diag;
        for (const auto& x : d) ++st.by_code[x.code];
    }
}

}  // namespace

TEST("game_data: alle missiontext.* der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    const auto missions = fs.list("missions");
    REQUIRE(!missions.empty());
    MissionTextStats st;
    for (const auto& m : missions) {
        if (!fs.is_dir("missions/" + m)) continue;
        for (const Language l : {Language::English, Language::German, Language::Spanish, Language::French}) {
            const std::string path = mission_text_path(m, l);
            if (!fs.exists(path)) {
                if (l == Language::English || l == Language::German) st.absent += " " + path;
                continue;
            }
            check_mission_text(fs, m, l, st);
        }
    }
    // architektur.md 16: 49 Dateien (25 eng, 24 ger; missions/endgame ohne .ger).
    CHECK_EQ(st.files_read, 49);
    std::printf("    %d missiontext.* gelesen, fehlend:%s\n", st.files_read,
                st.absent.empty() ? " keine" : st.absent.c_str());
    // Befund 30.11.: die .ger-Dateien haben leere Werte mitten im Abschnitt; das Original endet dort, der Rest fehlt
    // im Briefing (mission_text.ignored).
    std::printf("    %d Diagnosen in %d Dateien:", st.diags, st.files_with_diag);
    for (const auto& [code, n] : st.by_code) std::printf(" %s %d", code.c_str(), n);
    std::printf("\n");
}
