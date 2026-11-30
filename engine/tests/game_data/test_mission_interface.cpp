// Tests für game_data/mission_interface.h: Abschnitte wie 0x52b5d0, "%s %d", Auflösung über UnitTypeLookup.
#include "test.h"

#include "core/files.h"
#include "game_data/mission_interface.h"

#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace restta;
using namespace restta::game_data;

namespace {

int count_code(const Diagnostics& d, std::string_view code) {
    return static_cast<int>(std::count_if(d.begin(), d.end(), [&](const Diagnostic& x) { return x.code == code; }));
}

// Attrappe des Typkatalogs: Index = Position in der Liste, Suche ohne Groß-/Kleinschreibung wie _strcmpi.
class FakeTypes : public UnitTypeLookup {
public:
    explicit FakeTypes(std::vector<std::string> names) : names_(std::move(names)) {}
    std::optional<int> index_of(std::string_view name) const override {
        for (size_t i = 0; i < names_.size(); ++i) {
            if (files::iequals(names_[i], name)) return static_cast<int>(i);
        }
        return std::nullopt;
    }
    std::string_view name_of(int index) const override {
        return (index >= 0 && static_cast<size_t>(index) < names_.size()) ? std::string_view(names_[static_cast<size_t>(index)])
                                                                          : std::string_view{};
    }

private:
    std::vector<std::string> names_;
};

}  // namespace

TEST("game_data: interface.txt fünf Abschnitte") {
    Diagnostics d;
    auto mi = parse_mission_interface(
        "[BUGS]\r\nline0=BUG_A\r\nline1=BUG_B \r\n"
        "[tech]\r\nline0=TECH_A 3\r\nline1=TECH_B   12\r\nline2= TECH_C\t7 rest\r\n"
        "[mandatory]\r\n"
        "[excluded]\r\nline0=WEAPON_A\r\n"
        "[visitors]\r\n",
        &d);
    REQUIRE(mi.ok());
    CHECK_EQ(mi->bugs, (std::vector<std::string>{"BUG_A", "BUG_B"}));  // Leerraum am Ende fällt mit der INI-Regel
    REQUIRE(mi->tech.size() == 3);
    CHECK_EQ(mi->tech[0], (InterfaceUnit{"TECH_A", 3}));
    CHECK_EQ(mi->tech[1], (InterfaceUnit{"TECH_B", 12}));
    CHECK_EQ(mi->tech[2], (InterfaceUnit{"TECH_C", 7}));  // Rest hinter %d übergeht sscanf
    CHECK(mi->mandatory.empty());
    CHECK_EQ(mi->excluded, (std::vector<std::string>{"WEAPON_A"}));
    CHECK(mi->visitors.empty());
    CHECK(d.empty());
}

TEST("game_data: interface.txt Abschnitt endet an der ersten leeren Zeile") {
    Diagnostics d;
    auto mi = parse_mission_interface(
        "[bugs]\nline0=A\nline1=\nline2=C\n"
        "[excluded]\nline1=ohne line0\n"
        "[mandatory]\nline0=M 2\nline3=danach\nanders=x\n",
        &d);
    REQUIRE(mi.ok());
    CHECK_EQ(mi->bugs, (std::vector<std::string>{"A"}));
    CHECK(mi->excluded.empty());
    REQUIRE(mi->mandatory.size() == 1);
    CHECK_EQ(mi->mandatory[0], (InterfaceUnit{"M", 2}));
    CHECK_EQ(count_code(d, "interface.ignored"), 4);
    for (const auto& x : d) {
        if (x.text.rfind("[bugs] line2", 0) == 0) CHECK_EQ(x.line, 4);
        if (x.text.rfind("[excluded] line1", 0) == 0) CHECK_EQ(x.line, 6);
        if (x.text.rfind("[mandatory] anders", 0) == 0) CHECK_EQ(x.line, 10);
    }
}

TEST("game_data: interface.txt Fehlerbedingungen und Abweichungen") {
    CHECK(!parse_mission_interface("").ok());
    CHECK(!parse_mission_interface("[Objectives]\nline0=x\n").ok());
    CHECK(parse_mission_interface("[visitors]\n").ok());  // ein Abschnitt genügt, auch leer
    Diagnostics d;
    const std::string long_name(300, 'N');
    auto mi = parse_mission_interface("[tech]\nline0=OHNE_ZAHL\nline1=X abc\nline2=" + long_name + " 4\n", &d);
    REQUIRE(mi.ok());
    REQUIRE(mi->tech.size() == 3);
    // ABWEICHUNG: Original übernimmt den uninitialisierten Stapelwert; hier 0 mit Diagnose.
    CHECK_EQ(mi->tech[0], (InterfaceUnit{"OHNE_ZAHL", 0}));
    CHECK_EQ(mi->tech[1], (InterfaceUnit{"X", 0}));
    CHECK_EQ(mi->tech[2].type.size(), size_t{300});  // ABWEICHUNG: Original überläuft den Puffer von 0x100 Byte
    CHECK_EQ(mi->tech[2].count, 4);
    CHECK_EQ(count_code(d, "interface.count"), 2);
    CHECK_EQ(count_code(d, "interface.name_long"), 1);
    for (const auto& x : d) {
        if (x.code == "interface.name_long") CHECK_EQ(x.line, 4);
    }
}

TEST("game_data: interface.txt Auflösung wie die Rückrufe von 0x52b5d0") {
    const FakeTypes types({"BUG_A", "TECH_A", "TECH_B", "SOLDIER", "WEAPON_A"});
    MissionInterface mi;
    mi.bugs = {"bug_a", "UNBEKANNT", "TECH_A"};      // Ende am unbekannten Namen, TECH_A bleibt ungesetzt
    mi.tech = {{"TECH_A", 3}, {"TECH_B", 5}, {"TECH_A", 7}};  // doppelt: letzte Zahl gilt
    mi.mandatory = {{"SOLDIER", 2}};
    mi.excluded = {"WEAPON_A"};
    mi.visitors = {"NIEMAND"};
    Diagnostics d;
    const InterfaceTable t = resolve_mission_interface(mi, types, &d);
    CHECK(t[0].bug);
    CHECK(!t[1].bug);
    CHECK(t[1].tech);
    CHECK_EQ(t[1].tech_count, 7);
    CHECK(t[2].tech);
    CHECK_EQ(t[2].tech_count, 5);
    CHECK(t[3].mandatory);
    CHECK_EQ(t[3].mandatory_count, 2);
    CHECK(t[4].excluded);
    CHECK(!t[0].visitor && !t[4].visitor);
    CHECK(!t[5].bug && !t[5].tech && !t[5].mandatory && !t[5].excluded && !t[5].visitor);
    REQUIRE(count_code(d, "interface.unknown") == 2);
    CHECK(d[0].text.find("0x58cb9c") != std::string::npos);
    CHECK(d[1].text.find("0x58ccf0") != std::string::npos);
}

TEST("game_data: interface.txt Pfad und Laden") {
    CHECK_EQ(mission_interface_path("c1m7"), std::string("missions/c1m7/interface.txt"));
    const std::string dir = test::temp_dir("game_data_interface");
    files::FileSystem fs(dir);
    CHECK(!load_mission_interface(fs, "c9m9").ok());
    REQUIRE(fs.write_text("MISSIONS/c9m9/Interface.txt", "[bugs]\r\nline0=X\r\n"));
    auto mi = load_mission_interface(fs, "C9M9");
    REQUIRE(mi.ok());
    CHECK_EQ(mi->bugs, (std::vector<std::string>{"X"}));
}

TEST("game_data: alle interface.txt der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    files::FileSystem fs(dir);
    const auto missions = fs.list("missions");
    REQUIRE(!missions.empty());
    int files_read = 0;
    size_t bugs = 0, tech = 0, mandatory = 0, excluded = 0, visitors = 0;
    std::string absent;
    for (const auto& m : missions) {
        if (!fs.is_dir("missions/" + m)) continue;
        if (!fs.exists(mission_interface_path(m))) {
            absent += " " + m;
            continue;
        }
        Diagnostics d;
        auto mi = load_mission_interface(fs, m, &d);
        REQUIRE(mi.ok());
        ++files_read;
        bugs += mi->bugs.size();
        tech += mi->tech.size();
        mandatory += mi->mandatory.size();
        excluded += mi->excluded.size();
        visitors += mi->visitors.size();
        for (const auto& u : mi->tech) CHECK(u.type.rfind("ST_UNIT_TYPE_", 0) == 0);
        for (const auto& u : mi->mandatory) CHECK(u.type.rfind("ST_UNIT_TYPE_", 0) == 0);
        CHECK_EQ(count_code(d, "interface.count"), 0);
        CHECK_EQ(count_code(d, "interface.name_long"), 0);
        for (const auto& x : d) {
            std::printf("    %s:%d %s %s\n", mission_interface_path(m).c_str(), x.line, x.code.c_str(), x.text.c_str());
        }
    }
    CHECK_EQ(files_read, 24);  // dateien-formate.md 2.1: missions/endgame ohne interface.txt
    // ki-missionen.md 2.8 nennt visitors "in allen Dateien leer"; die Installation hat 4 Zeilen (c2m3, c2m6, c2m7,
    // c3m5, je line0), darum keine Prüfung auf 0.
    std::printf("    %d interface.txt gelesen (ohne:%s), bugs %zu, tech %zu, mandatory %zu, excluded %zu, visitors %zu\n",
                files_read, absent.empty() ? " keine" : absent.c_str(), bugs, tech, mandatory, excluded, visitors);
}
