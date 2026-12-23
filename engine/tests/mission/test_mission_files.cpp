// Missionsdateien (mission/mission_files.h): Eigenheiten der Platzierung (placement_file_import_487a90), des PLParser
// (0x492e40, 0x493060, 0x493570) und der Bugdaten (0x43e670, 0x43dec0) je ein Test, Exe-Tabellen 0x56aef8, 0x564658,
// 0x487f24, 0x487f3c gegen die Exe, alle Platzierungen und Datendateien der Installation.
#include "exe_image.h"
#include "test.h"

#include "core/files.h"
#include "game/units/type_catalog.h"
#include "mission/level_table.h"
#include "mission/mission_files.h"

#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

using namespace restta;
using namespace restta::mission;

namespace {

const game::units::TypeCatalog& catalog() {
    static const game::units::TypeCatalog c(game::units::type_table());
    return c;
}

int count_code(const Diagnostics& d, std::string_view code) {
    int n = 0;
    for (const Diagnostic& x : d)
        if (x.code == code) ++n;
    return n;
}

Placement placement_ok(std::string_view text, Diagnostics* d = nullptr, const ProjectileTest& p = {}) {
    auto r = parse_placement(text, catalog(), d, p);
    REQUIRE(r.ok());
    return r.take();
}

UnitData unit_ok(std::string_view text, Diagnostics* d = nullptr) {
    auto r = parse_unit_data(text, d);
    REQUIRE(r.ok());
    return r.take();
}

BugData bug_ok(std::string_view text, int type, Diagnostics* d = nullptr) {
    auto r = parse_bug_data(text, type, d);
    REQUIRE(r.ok());
    return r.take();
}

std::string to_lf(const std::string& s) {
    std::string out;
    for (const char c : s)
        if (c != '\r') out += c;
    return out;
}

// Kleine Platzierung im Aufbau der Installation (Zahlen erfunden).
constexpr const char* kSample =
    "#+------------------+\r\n"
    "#+ Info Fields      +\r\n"
    "I 3 2 92\r\n"
    "C Human 1 1 -2 1\r\n"
    "C Computer 2 2 -3 0\r\n"
    "P ST_UNIT_TYPE_PE_DRUM 1 (371.250000,284.500000,14.750000) (0.000000,0.000000,0.000000)\r\n"
    "P ST_UNIT_TYPE_BUG_RHINO 2 (761.5,294.25,10.0) (0.600000,-0.800000,0.000000)\r\n"
    "F .\\MISSIONS\\C9M9\\Rhino_1.txt\r\n"
    "P ST_UNIT_TYPE_BUG_WARRIOR 2 (1,2,3) (0,1,0)\r\n";

}  // namespace

// ---- Platzierung -------------------------------------------------------------------------------------------

TEST("mission: placement CRLF mit Kommentaren, Spielern und F-Zeile") {
    Diagnostics d;
    const Placement p = placement_ok(kSample, &d);
    CHECK(d.empty());
    REQUIRE(p.info.has_value());
    CHECK_EQ(p.info->units, 3);
    CHECK_EQ(p.info->max_unit_id, 92);
    REQUIRE(p.players.size() == 2);
    CHECK_EQ(p.players[0].name, std::string("Human"));
    CHECK_EQ(p.players[0].slot, 0);
    CHECK_EQ(p.players[1].id, 2);
    CHECK_EQ(p.players[1].unknown_18, -3);
    CHECK_EQ(p.players[1].slot, 1);
    REQUIRE(p.units.size() == 3);
    const PlacementUnit& drum = p.units[0];
    CHECK_EQ(drum.type_name, std::string("ST_UNIT_TYPE_PE_DRUM"));
    CHECK_EQ(drum.type, *catalog().index_of("ST_UNIT_TYPE_PE_DRUM"));
    CHECK_EQ(drum.owner_mask, 1u);
    CHECK_EQ(drum.player, 0);
    CHECK_NEAR(drum.position.x, 371.25, 1e-6);
    CHECK_EQ(drum.line, 6);
    CHECK(drum.data_ref.empty());
    CHECK(drum.runs_hp_scale);
    const PlacementUnit& rhino = p.units[1];
    CHECK_EQ(rhino.type, 22);
    CHECK_EQ(rhino.player, 1);
    CHECK_EQ(rhino.data_ref, std::string(".\\MISSIONS\\C9M9\\Rhino_1.txt"));
    CHECK_EQ(rhino.data_line, 8);
    CHECK(rhino.runs_hp_scale);
    // ORIGINAL: Die letzte Einheit entsteht erst am Dateiende, ohne plparse_scale_493570.
    CHECK(!p.units[2].runs_hp_scale);
    CHECK_EQ(p.units[2].facing.y, 1.0f);
}

TEST("mission: placement LF liest gleich wie CRLF") {
    Diagnostics d;
    const Placement a = placement_ok(kSample);
    const Placement b = placement_ok(to_lf(kSample), &d);
    CHECK(d.empty());
    REQUIRE(a.units.size() == b.units.size());
    for (size_t i = 0; i < a.units.size(); ++i) {
        CHECK_EQ(a.units[i].type, b.units[i].type);
        CHECK_EQ(a.units[i].data_ref, b.units[i].data_ref);
        CHECK_EQ(a.units[i].position.z, b.units[i].position.z);
    }
}

TEST("mission: placement letzte Zeile ohne Zeilenende fällt weg (ORIGINAL)") {
    Diagnostics d;
    std::string text = kSample;
    text += "P ST_UNIT_TYPE_BUG_WARRIOR 2 (4,5,6) (0,1,0)";  // ohne \r\n
    const Placement p = placement_ok(text, &d);
    CHECK_EQ(p.units.size(), 3u);
    REQUIRE(d.size() == 1);
    CHECK_EQ(d[0].code, std::string("placement.no_newline"));
    CHECK_EQ(d[0].line, 10);
    // Nur Leerraum am Ende: keine Diagnose.
    Diagnostics d2;
    placement_ok(std::string(kSample) + "  ", &d2);
    CHECK(d2.empty());
}

TEST("mission: placement übergangene Typen mit Logzeile, F wandert zur nächsten Einheit (ORIGINAL)") {
    Diagnostics d;
    const Placement p = placement_ok(
        "C Computer 2 2 -3 0\n"
        "P ST_UNIT_TYPE_PE_BUGHOLE 2 (1,1,1) (1,0,0)\n"
        "F .\\MISSIONS\\X\\a.txt\n"
        "P ST_UNIT_TYPE_WEAPON_TWIN50 2 (1,1,1) (1,0,0)\n"
        "P ST_UNIT_TYPE_BUG_WARRIOR 2 (1,1,1) (1,0,0)\n"
        "P ST_UNIT_TYPE_BUG_WARRIOR 2 (2,2,2) (1,0,0)\n",
        &d);
    REQUIRE(p.units.size() == 2);
    CHECK_EQ(p.units[0].data_ref, std::string(".\\MISSIONS\\X\\a.txt"));
    CHECK_EQ(p.units[0].line, 5);
    CHECK(p.units[1].data_ref.empty());
    REQUIRE(d.size() == 2);
    CHECK_EQ(d[0].code, std::string("placement.ignored_type"));
    CHECK_EQ(d[0].text, std::string("Placement file loader: Ignoring unit type: \"ST_UNIT_TYPE_PE_BUGHOLE\""));
    CHECK_EQ(d[0].line, 2);
    CHECK_EQ(d[1].line, 4);
    for (const int t : {8, 0x22, 0x3f, 0x4f, 0xc6, 0xc7}) CHECK(placement_type_ignored(t));
    CHECK(!placement_type_ignored(26));
}

TEST("mission: placement F ohne P gilt für die erste Einheit, von zwei F gilt die letzte") {
    Diagnostics d;
    const Placement p = placement_ok(
        "C Computer 2 2 -3 0\n"
        "F first.txt\n"
        "F second.txt\n"
        "P ST_UNIT_TYPE_BUG_WARRIOR 2 (1,1,1) (1,0,0)\n"
        "P ST_UNIT_TYPE_BUG_WARRIOR 2 (2,2,2) (1,0,0)\n"
        "F third.txt\n"
        "F fourth.txt\n",
        &d);
    REQUIRE(p.units.size() == 2);
    CHECK_EQ(p.units[0].data_ref, std::string("second.txt"));
    CHECK_EQ(p.units[0].data_line, 3);
    CHECK_EQ(p.units[1].data_ref, std::string("fourth.txt"));
    CHECK_EQ(count_code(d, "placement.data_unused"), 2);
    // F am Dateiende ohne wartende Einheit: der Verweis geht verloren.
    Diagnostics d2;
    const Placement q = placement_ok("P ST_UNIT_TYPE_PE_BUGHOLE 2 (1,1,1) (1,0,0)\nF lost.txt\n", &d2);
    CHECK(q.units.empty());
    CHECK_EQ(count_code(d2, "placement.data_unused"), 1);
}

TEST("mission: placement Leerzeile wiederholt die Zeilenart, nach P mit Logzeile (ORIGINAL)") {
    Diagnostics d;
    const Placement p = placement_ok(
        "C Computer 2 2 -3 0\r\n"
        "P ST_UNIT_TYPE_BUG_WARRIOR 2 (1,1,1) (1,0,0)\r\n"
        "\r\n"
        "F data.txt\r\n"
        "P ST_UNIT_TYPE_BUG_RHINO 2 (2,2,2) (1,0,0)\r\n",
        &d);
    REQUIRE(p.units.size() == 2);
    // Die Leerzeile legt den Krieger schon an (ohne Daten); F gilt darum für das Nashorn.
    CHECK(p.units[0].data_ref.empty());
    CHECK_EQ(p.units[1].data_ref, std::string("data.txt"));
    REQUIRE(d.size() == 1);
    CHECK_EQ(d[0].code, std::string("placement.bad_unit"));
    CHECK_EQ(d[0].text, std::string("Could not open placed unit, LINE=[\\r]"));
    CHECK_EQ(d[0].line, 3);
    // Leerzeile nach F, C oder Kommentar: ohne Wirkung und ohne Diagnose.
    Diagnostics d2;
    placement_ok("# x\n\nC Human 1 1 -2 1\n\nF a.txt\n\nP ST_UNIT_TYPE_BUG_WARRIOR 1 (1,1,1) (1,0,0)\n", &d2);
    CHECK(d2.empty());
}

TEST("mission: placement A-Zeile bricht ab wie bt_fatal") {
    Diagnostics d;
    auto r = parse_placement("C Human 1 1 -2 1\nA something\n", catalog(), &d);
    CHECK(!r.ok());
    CHECK_EQ(r.error(), std::string("ST_PLACEMENT_LINE_APPENDAGE not implemented yet!"));
    REQUIRE(d.size() == 1);
    CHECK_EQ(d[0].code, std::string("placement.appendage"));
    CHECK_EQ(d[0].line, 2);
}

TEST("mission: placement Geschosse, unbekannte Typen, Spieler und Zeilenarten") {
    Diagnostics d;
    const int rhino = 22;
    const Placement p = placement_ok(
        "C Human 1 1 -2 1\n"
        "P ST_UNIT_TYPE_BUG_RHINO 1 (1,1,1) (1,0,0)\n"  // als Geschoss erklärt
        "F a.txt\n"
        "P ST_UNIT_TYPE_NO_SUCH 1 (1,1,1) (1,0,0)\n"      // unbekannt
        "P st_unit_type_bug_warrior 4 (1,1,1) (1,0,0)\n"  // Typname ohne Groß-/Kleinschreibung, Platz 2 ohne Spieler
        "p ST_UNIT_TYPE_BUG_WARRIOR 1 (1,1,1) (1,0,0)\n"  // Kleinbuchstabe: Zeilenart übergangen
        "X egal\n",
        &d, [&](int type) { return type == rhino; });
    REQUIRE(p.units.size() == 1);
    CHECK_EQ(p.units[0].type, 26);
    CHECK_EQ(p.units[0].player, -1);
    CHECK_EQ(p.units[0].data_ref, std::string("a.txt"));
    CHECK_EQ(count_code(d, "placement.projectile"), 1);
    CHECK_EQ(count_code(d, "placement.unknown_type"), 1);
    CHECK_EQ(count_code(d, "placement.no_player"), 1);  // Maske 4: Platz 2 ohne C-Zeile
    CHECK_EQ(count_code(d, "placement.unknown_line"), 2);
    CHECK_EQ(d[0].text, std::string("Placement file loader: Ignoring projectile type \"ST_UNIT_TYPE_BUG_RHINO\""));
    CHECK_EQ(placement_line_kind('A'), 0);
    CHECK_EQ(placement_line_kind('P'), 4);
    CHECK_EQ(placement_line_kind('#'), 5);
    CHECK_EQ(placement_line_kind('Q'), 5);
    CHECK_EQ(placement_line_kind(static_cast<char>(0xc1)), 5);
}

TEST("mission: placement Format der Blickrichtung, Leerraum vor dem letzten Komma verboten") {
    Diagnostics d;
    const Placement p = placement_ok(
        "C Human 1 1 -2 1\n"
        "P ST_UNIT_TYPE_BUG_WARRIOR 1 ( 1 , 2 , 3 ) ( 0.6 , 0.8, 5 )\n"
        "P ST_UNIT_TYPE_BUG_WARRIOR 1 (1,2,3) (0.6 , 0.8 , 5)\n"
        "P ST_UNIT_TYPE_BUG_WARRIOR 1 (1,2,3)\n",
        &d);
    REQUIRE(p.units.size() == 1);
    CHECK_EQ(p.units[0].facing.z, 5.0f);  // gelesen wie in der Datei
    CHECK_EQ(count_code(d, "placement.bad_unit"), 2);
    CHECK_EQ(d[0].line, 3);
    const vec3 f = placement_facing(p.units[0].facing);
    CHECK_NEAR(f.x, 0.6, 1e-6);
    CHECK_NEAR(f.y, 0.8, 1e-6);
    CHECK_EQ(f.z, 0.0f);
    const vec3 up = placement_facing({0, 0, 1});
    CHECK_EQ(up.x, 1.0f);
    CHECK_EQ(up.y, 0.0f);
    const vec3 g = placement_facing({3, -4, 0});
    CHECK_NEAR(g.x, 0.6, 1e-6);
    CHECK_NEAR(g.y, -0.8, 1e-6);
}

TEST("mission: placement Pfade der F-Verweise über die Dateischicht") {
    CHECK_EQ(data_file_path(".\\MISSIONS\\C1M7\\Zim_Data.txt"), std::string("MISSIONS/C1M7/Zim_Data.txt"));
    CHECK_EQ(placement_path("C1M2"), std::string("missions/C1M2/placement.txt"));
    const std::string dir = test::temp_dir("mission_files_path");
    files::FileSystem fs(dir);
    REQUIRE(fs.write_text("missions/c1m7/zim_data.txt", "Rank= 7\r\n"));
    CHECK(fs.exists(data_file_path(".\\MISSIONS\\C1M7\\Zim_Data.txt")));
}

// ---- PLParser ----------------------------------------------------------------------------------------------

TEST("mission: PLParser Schlüssel ohne Groß-/Kleinschreibung, Werte und Wirkung") {
    Diagnostics d;
    const UnitData u = unit_ok(
        "label= \"ZIM\"\r\n"
        "SetDormant= TRUE\r\n"
        "DormantActivity= 1\r\n"
        "Rank= 7\r\n"
        "AddWeapon= \"ST_UNIT_TYPE_WEAPON_SMARTRIFLE_0\"\r\n"
        "Grade= 4\r\n"
        "Name= \"61 62\"\r\n"
        "ProfileID=10\r\n"
        "Visible= false\r\n"
        "User= \"two words\"\r\n"
        "OrFlags= 12\r\n"
        "AndFlagsC= 4\r\n"
        "IncOrFlags=1\r\n",
        &d);
    CHECK(d.empty());
    CHECK(!u.stopped);
    CHECK_EQ(u.commands.size(), 13u);
    CHECK(u.commands[0].key == UnitDataKey::Label);
    CHECK_EQ(*u.label, std::string("ZIM"));
    CHECK(*u.dormant);
    CHECK_EQ(*u.dormant_activity, 1);
    CHECK_EQ(*u.rank, 7);
    REQUIRE(u.name.has_value());
    CHECK_EQ(u.name->first, 61);
    CHECK_EQ(u.name->second, 62);
    CHECK_EQ(*u.profile_id, 10);
    CHECK(!*u.visible);
    CHECK_EQ(*u.user, std::string("two words"));
    CHECK_EQ(u.flags_18.apply(1), 9u);  // (1 & ~4) | (12 & ~4)
    CHECK_EQ(u.flags_38.apply(0), 1u);
    CHECK(u.flags_3c == FlagEdit{});
    CHECK(!u.hp_scale.has_value());
}

TEST("mission: PLParser unbekannter Schlüssel beendet die Datei mit Logzeile (ORIGINAL)") {
    Diagnostics d;
    const UnitData u = unit_ok("Rank=1\nFoo=2\nRank=3\n", &d);
    CHECK(u.stopped);
    CHECK_EQ(*u.rank, 1);
    REQUIRE(d.size() == 1);
    CHECK_EQ(d[0].code, std::string("plparser.invalid"));
    CHECK_EQ(d[0].text, std::string("PLParser: Invalid command [Foo]"));
    CHECK_EQ(d[0].line, 2);
    // Leerraum vor dem Schlüssel gehört zum Schlüssel.
    Diagnostics d2;
    const UnitData v = unit_ok("  Rank=5\nRank=6\n", &d2);
    CHECK(v.stopped);
    CHECK(!v.rank.has_value());
    REQUIRE(d2.size() == 1);
    CHECK_EQ(d2[0].text, std::string("PLParser: Invalid command [  Rank]"));
}

TEST("mission: PLParser Leerraum vor '=' und Kommentare werden übergangen") {
    Diagnostics d;
    const UnitData u = unit_ok("// Kommentar\r\n\r\nRank = 7\r\ngroup = 2\r\nnote without equals\r\n", &d);
    CHECK(!u.rank.has_value());
    CHECK(u.commands.empty());
    CHECK_EQ(count_code(d, "plparser.skipped"), 2);
    CHECK_EQ(static_cast<int>(d.size()), 2);
}

TEST("mission: PLParser Schlüssel ohne Wert, falsche Werte") {
    Diagnostics d;
    const UnitData u = unit_ok("User=\nRank=\nLabel=\"open\nSetDormant= maybe\nName= \"7\"\nRank=\"\"\n", &d);
    CHECK(!u.user.has_value());  // ABWEICHUNG: Absturz im Original
    CHECK(!u.label.has_value());
    CHECK(!u.dormant.has_value());
    CHECK(!u.name.has_value());
    CHECK_EQ(*u.rank, 0);  // leere Anführungszeichen sind ein Wert, atoi("") = 0
    CHECK_EQ(count_code(d, "plparser.no_value"), 3);
    CHECK_EQ(count_code(d, "plparser.bad_value"), 2);
    CHECK_EQ(u.commands.size(), 6u);
    CHECK(!u.commands[0].value.has_value());
}

TEST("mission: PLParser HPScale wie plparse_scale_493570 (ORIGINAL)") {
    CHECK_NEAR(*unit_ok("HPScale= 0.65\r\n").hp_scale, 0.65, 1e-6);
    CHECK(!unit_ok("HPScale= 200\r\n").hp_scale.has_value());
    CHECK(!unit_ok("HPScale= 0\r\n").hp_scale.has_value());
    // Einmal gültig gelesen: am Ende zählt der zuletzt gelesene Wert, auch ein ungültiger.
    CHECK_NEAR(*unit_ok("HPScale=0.5\nHPScale=200\n").hp_scale, 200.0, 1e-4);
    // Fehlgeschlagenes sscanf lässt den Wert stehen.
    CHECK_NEAR(*unit_ok("HPScale=0.5\nHPScale=abc\n").hp_scale, 0.5, 1e-6);
}

TEST("mission: PLParser Zeilen über 0x100 Zeichen und Nullbyte (ORIGINAL)") {
    Diagnostics d;
    const UnitData u = unit_ok(std::string(256, 'X') + "Rank=5\nProfileID=3\n", &d);
    CHECK_EQ(*u.rank, 5);  // der Rest hinter 0x100 Zeichen ist eine eigene Zeile
    CHECK_EQ(*u.profile_id, 3);
    REQUIRE(d.size() == 1);
    CHECK_EQ(d[0].code, std::string("plparser.long_line"));
    // Genau 0x100 Zeichen und '\n': danach eine leere Zeile, ohne Wirkung.
    Diagnostics d2;
    const UnitData w = unit_ok(std::string(256, 'X') + "\nRank=8\n", &d2);
    CHECK_EQ(*w.rank, 8);
    CHECK_EQ(d2.size(), 1u);
    // Schnitt mitten in der Zeile: "X...XRank" (252 Zeichen X und Rank) hat kein '=', der Rest "=4" hat einen leeren
    // Schlüssel.
    Diagnostics d3;
    const UnitData x = unit_ok(std::string(252, 'X') + "Rank=4\n", &d3);
    CHECK(x.stopped);
    REQUIRE(count_code(d3, "plparser.invalid") == 1);
    CHECK_EQ(d3.back().text, std::string("PLParser: Invalid command []"));
    // Nullbyte: Zeile endet dort, danach Ende der Datei.
    using namespace std::string_literals;
    CHECK_EQ(*unit_ok("Rank=3\0Rank=4\n"s).rank, 3);
    CHECK_EQ(*unit_ok("Rank=1\n\0Rank=2\n"s).rank, 1);
    // Letzte Zeile ohne Zeilenende gilt.
    CHECK_EQ(*unit_ok("Rank=2\r\nRank=9").rank, 9);
}

// ---- Bugdaten ----------------------------------------------------------------------------------------------

TEST("mission: Bugdaten group_dist wird als group gelesen (ORIGINAL)") {
    Diagnostics d;
    const BugData b = bug_ok(
        "/"
        "/*******************************\r\n"
        "//\tKommentar\r\n"
        "/"
        "/*******************************\r\n"
        "\r\n"
        "group = 1\r\n"
        "group_dist = 10",
        22, &d);
    REQUIRE(b.groups.size() == 2);
    CHECK_EQ(b.groups[0], 1);
    CHECK_EQ(b.groups[1], 10);
    REQUIRE(d.size() == 1);  // die Leerzeile
    CHECK_EQ(d[0].code, std::string("bug.unknown"));
    CHECK_EQ(d[0].line, 4);
    CHECK_EQ(d[0].text, std::string("Fail to recognise string: \\r in(bughole:stBugHole_PlaceStringParsing)"));
}

TEST("mission: Bugdaten jede Zeile zählt, auch das Stück hinter dem letzten Zeilenende") {
    Diagnostics d;
    const BugData b = bug_ok("STATE = 2\nstate=1\nstate = 3\n", 26, &d);
    CHECK_EQ(*b.state, 2);  // Kleinschreibung; "state=1" ohne Leerraum: %s schluckt alles
    REQUIRE(d.size() == 3);
    CHECK_EQ(d[0].code, std::string("bug.no_effect"));
    CHECK_EQ(d[1].code, std::string("bug.no_effect"));
    CHECK_EQ(d[2].code, std::string("bug.unknown"));
    CHECK_EQ(d[2].line, 4);
}

TEST("mission: Bugdaten aggression und psi_level teilen ein Feld") {
    const BugData a = bug_ok("aggression = 3\npsi_level = 9", 26);
    CHECK_EQ(*a.level_54, 5);
    CHECK_EQ(*a.psi_level, 5);
    const BugData b = bug_ok("psi_level = 2\naggression = 4", 26);
    CHECK_EQ(*b.level_54, 4);
    CHECK_EQ(*b.psi_level, 2);
}

TEST("mission: Bugdaten brain_bughole_group nur bei Gehirnen") {
    CHECK_EQ(*bug_ok("brain_bughole_group = 12", 13).brain_bughole_group, 12);
    Diagnostics d;
    const BugData b = bug_ok("brain_bughole_group = 12", 22, &d);
    CHECK(!b.brain_bughole_group.has_value());
    REQUIRE(d.size() == 1);
    CHECK_EQ(d[0].text, std::string("[BUG_UNIT] Bug text file contains brain_bughole_group but bug is not a brain."));
    Diagnostics d2;
    bug_ok("brain_bughole_group = x", 14, &d2);
    REQUIRE(d2.size() == 1);
    CHECK_EQ(d2[0].text, std::string("[BUG_UNIT] Failed to parse line: brain_bughole_group = x."));
    CHECK(bug_type_has_brain(13));
    CHECK(!bug_type_has_brain(15));
}

// ---- Alles eines Einsatzes ohne Spieldaten -------------------------------------------------------------------

TEST("mission: load_mission_files sammelt Platzierung, Datendateien und Wanzenlöcher") {
    const std::string dir = test::temp_dir("mission_files_load");
    files::FileSystem fs(dir);
    REQUIRE(fs.write_text("missions/c9m9/placement.txt", kSample));
    REQUIRE(fs.write_text("missions/c9m9/rhino_1.txt", "\r\ngroup = 4\r\n"));
    REQUIRE(fs.write_text("missions/c9m9/bh_1_1.txt", "id = 3\r\n"));
    REQUIRE(fs.write_text("missions/c9m9/bh_b_1.txt", "bug_type = warrior 100\r\n"));
    REQUIRE(fs.write_text("missions/c8m8/bh_x.txt", "id = 1\r\n"));
    LevelEntry level;
    level.name = "C9M9";
    Diagnostics d;
    auto r = load_mission_files(fs, level, catalog(), &d);
    REQUIRE(r.ok());
    const MissionFiles& m = *r;
    CHECK_EQ(m.mission, std::string("C9M9"));
    REQUIRE(m.placement.has_value());
    REQUIRE(m.placement->units.size() == 3);
    REQUIRE(m.data_files.size() == 1);
    CHECK(m.data_files[0].found);
    CHECK_EQ(m.data_files[0].path, std::string("MISSIONS/C9M9/Rhino_1.txt"));
    CHECK_EQ(m.placement->units[1].data_file, 0);
    CHECK_EQ(m.placement->units[0].data_file, -1);
    REQUIRE(m.unit_bug_data.size() == 3);
    REQUIRE(m.unit_bug_data[1].has_value());
    CHECK_EQ(m.unit_bug_data[1]->groups.size(), 1u);
    CHECK(!m.unit_bug_data[0].has_value());
    REQUIRE(m.bugholes.size() == 2);
    CHECK_EQ(m.bugholes[0].note, std::string("1_1"));
    CHECK_EQ(*m.bugholes[0].file.id, 3);
    CHECK_EQ(m.bugholes[1].note, std::string("b_1"));
    // Diagnosen: PLParser "group = 4" übergangen, Bugdaten Leerzeile 1 und Rest hinter dem letzten '\n'.
    CHECK_EQ(count_code(d, "plparser.skipped"), 1);
    CHECK_EQ(count_code(d, "bug.unknown"), 2);
    CHECK_EQ(static_cast<int>(d.size()), 3);
    CHECK(d[0].text.find("MISSIONS/C9M9/Rhino_1.txt: ") == 0);
    // Ohne placement.txt kein Fehler, ohne Ordner Fehler.
    level.name = "C8M8";
    auto r2 = load_mission_files(fs, level, catalog());
    REQUIRE(r2.ok());
    CHECK(!r2->placement.has_value());
    CHECK_EQ(r2->bugholes.size(), 1u);
    level.name = "C7M7";
    CHECK(!load_mission_files(fs, level, catalog()).ok());
    // Fehlende Datendatei: Einheit ohne Daten, Diagnose.
    REQUIRE(fs.write_text("missions/c8m8/placement.txt",
                          "C Computer 2 2 -3 0\nF none.txt\n"
                          "P ST_UNIT_TYPE_BUG_RHINO 2 (1,1,1) (1,0,0)\n"));
    level.name = "C8M8";
    Diagnostics d3;
    auto r3 = load_mission_files(fs, level, catalog(), &d3);
    REQUIRE(r3.ok());
    REQUIRE(r3->data_files.size() == 1);
    CHECK(!r3->data_files[0].found);
    CHECK(!r3->unit_bug_data[0].has_value());
    CHECK_EQ(count_code(d3, "mission.data_missing"), 1);
}

// ---- Exe-Tabellen ------------------------------------------------------------------------------------------

TEST("mission: Schlüsseltabelle des PLParser gegen die Exe (0x56aef8)") {
    const auto keys = unit_data_keys();
    REQUIRE(keys.size() == static_cast<size_t>(kUnitDataKeyCount));
    for (size_t i = 0; i < keys.size(); ++i) CHECK_EQ(keys[i].command, static_cast<int32_t>(i));
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    for (uint32_t i = 0; i < keys.size(); ++i) {
        CHECK_EQ(exe.cstring(exe.u32(0x56aef8 + 8 * i)), std::string(keys[i].name));
        CHECK_EQ(exe.i32(0x56aef8 + 8 * i + 4), keys[i].command);
    }
    CHECK_EQ(0x56aef8u + 8 * kUnitDataKeyCount, 0x56afa0u);  // Schleifenende in plparse_keyword_492e40
    CHECK_EQ(exe.cstring(0x56b0b8), std::string("%d %d"));
    CHECK_EQ(exe.cstring(0x569208), std::string("%f"));
    CHECK_EQ(exe.f32(0x55c318), 100.0f);
    CHECK_EQ(exe.f32(0x55c324), 0.0f);
    const std::string invalid = exe.cstring(0x56b06c);
    Diagnostics d;
    unit_ok("Bad=1\n", &d);
    REQUIRE(d.size() == 1);
    CHECK_EQ(d[0].text, invalid.substr(0, invalid.find("%s")) + "Bad]");
}

TEST("mission: Bugdaten-Schlüssel, Zeilenarten und übergangene Typen gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    const auto keys = bug_data_keys();
    REQUIRE(keys.size() == static_cast<size_t>(kBugDataKeyCount));
    for (uint32_t i = 0; i < keys.size(); ++i) CHECK_EQ(exe.cstring(exe.u32(0x564658 + 4 * i)), std::string(keys[i]));
    // 0x487f24: 16 Byte für 'A' bis 'P'
    const auto kinds = exe.bytes(0x487f24, 16);
    REQUIRE(kinds.size() == 16);
    for (int i = 0; i < 16; ++i) CHECK_EQ(placement_line_kind(static_cast<char>('A' + i)), static_cast<int>(kinds[i]));
    // 0x487f3c: 0xc0 Byte für Typ 8 bis 0xc7, 0 = übergehen
    const auto skip = exe.bytes(0x487f3c, 0xc0);
    REQUIRE(skip.size() == 0xc0);
    for (int t = 0; t < 0xd6; ++t) {
        const bool in_table = t >= 8 && t < 8 + 0xc0;
        CHECK_EQ(placement_type_ignored(t), in_table && skip[static_cast<size_t>(t - 8)] == 0);
    }
    // Formate und Logzeilen der Platzierung
    CHECK_EQ(exe.cstring(0x56a6dc), std::string("missions/%s/placement.txt"));
    CHECK_EQ(exe.cstring(0x56a7c0), std::string(" %c %s %d ( %f , %f , %f ) ( %f , %f, %f )"));
    CHECK_EQ(exe.cstring(0x56a7ec), std::string(" %c %s "));
    CHECK_EQ(exe.cstring(0x56a7f4), std::string(" %c %s %d %d %d %d "));
    CHECK_EQ(exe.cstring(0x56a808), std::string(" %c %d %d %d "));
    CHECK_EQ(exe.cstring(0x56a818), std::string(" %c "));
    CHECK_EQ(exe.cstring(0x560a74), std::string("rb"));
    Diagnostics d;
    auto r = parse_placement(
        "P ST_UNIT_TYPE_PE_BUGHOLE 2 (1,1,1) (1,0,0)\nP ST_UNIT_TYPE_BUG_RHINO 2 (1,1,1) (1,0,0)\n"
        "P x\nA\n",
        catalog(), &d, [](int t) { return t == 22; });
    CHECK(!r.ok());
    auto prefix = [&](uint32_t va) {
        const std::string s = exe.cstring(va);
        return s.substr(0, s.find("%s"));
    };
    std::vector<std::string> texts;
    for (const Diagnostic& x : d)
        if (x.code != "placement.no_player") texts.push_back(x.text);
    REQUIRE(texts.size() == 4);
    CHECK(texts[0].find(prefix(0x56a754)) == 0);
    CHECK(texts[1].find(prefix(0x56a788)) == 0);
    CHECK(texts[2].find(prefix(0x56a72c)) == 0);
    std::string fatal = exe.cstring(0x56a6f8);
    fatal.pop_back();  // '\n'
    CHECK_EQ(texts[3], fatal);
    CHECK_EQ(r.error(), fatal);
    // Bugdaten-Logzeilen
    const std::string unknown = exe.cstring(0x564734);
    CHECK_EQ(unknown, std::string("Fail to recognise string: %s\nin(bughole:stBugHole_PlaceStringParsing)"));
    std::string not_brain = exe.cstring(0x5646e4);
    not_brain.pop_back();
    Diagnostics d2;
    bug_ok("brain_bughole_group = 1", 22, &d2);
    REQUIRE(d2.size() == 1);
    CHECK_EQ(d2[0].text, not_brain);
    CHECK_EQ(exe.cstring(0x5646bc), std::string("[BUG_UNIT] Failed to parse line: %s.\n"));
}

// ---- Installation ------------------------------------------------------------------------------------------

namespace {

bool is_mission_data_file(std::string_view name) {
    const auto starts = [&](std::string_view p) {
        return name.size() >= p.size() && files::iequals(name.substr(0, p.size()), p);
    };
    if (starts("bh_") || starts("missiontext.")) return false;
    for (const char* n : {"bstarnetwork.txt", "placement.txt", "interface.txt"})
        if (files::iequals(name, n)) return false;
    return true;
}

// Zeilen unabhängig vom Parser zählen: erstes Zeichen ohne Leerraum davor ist P bzw. F.
void count_command_lines(const std::string& text, int& p_lines, int& f_lines) {
    size_t pos = 0;
    while (pos < text.size()) {
        size_t nl = text.find('\n', pos);
        if (nl == std::string::npos) nl = text.size();
        const std::string_view ln = std::string_view(text).substr(pos, nl - pos);
        const size_t first = ln.find_first_not_of(" \t\r");
        if (first != std::string_view::npos && ln[first] == 'P') ++p_lines;
        if (first != std::string_view::npos && ln[first] == 'F') ++f_lines;
        pos = nl + 1;
    }
}

// Zählt, was der PLParser in den Datendateien findet.
struct DataFileTally {
    int files_read = 0;
    int commands = 0;
    std::map<std::string, int> codes;
    std::set<std::string> skipped_in;

    void read(const files::FileSystem& fs, const std::string& path, const std::string& name) {
        const auto text = fs.read_text(path);
        REQUIRE(text.has_value());
        add(name, *text);
    }
    void add(const std::string& name, const std::string& text) {
        ++files_read;
        Diagnostics d;
        const UnitData u = unit_ok(text, &d);
        CHECK(!u.stopped);
        commands += static_cast<int>(u.commands.size());
        for (const Diagnostic& x : d) {
            ++codes[x.code];
            if (x.code == "plparser.skipped") skipped_in.insert(name);
        }
    }
};

}  // namespace

TEST("mission: alle Platzierungen der Installation (977 P, 112 F)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    int files_read = 0;
    int p_lines = 0;
    int f_lines = 0;
    int units = 0;
    int bound = 0;
    std::map<std::string, int> types;
    std::map<std::string, int> codes;
    for (const LevelEntry& level : level_table()) {
        const auto text = fs.read_text(placement_path(level.name));
        const bool expected = !files::iequals(level.name, "C1M1A") && !files::iequals(level.name, "ENDGAME");
        CHECK_EQ(text.has_value(), expected);
        if (!text) continue;
        ++files_read;
        count_command_lines(*text, p_lines, f_lines);
        Diagnostics d;
        const Placement p = placement_ok(*text, &d);
        units += static_cast<int>(p.units.size());
        for (const PlacementUnit& u : p.units) {
            ++types[u.type_name];
            if (!u.data_ref.empty()) ++bound;
            CHECK(u.player >= 0);
        }
        for (const Diagnostic& x : d) ++codes[x.code];
        CHECK_EQ(p.players.size(), 2u);
    }
    CHECK_EQ(files_read, 23);
    CHECK_EQ(p_lines, 977);
    CHECK_EQ(f_lines, 112);
    CHECK_EQ(types["ST_UNIT_TYPE_BUG_WARRIOR"], 111);
    CHECK_EQ(types["ST_UNIT_TYPE_PE_DRUM"], 103);
    CHECK_EQ(types["ST_UNIT_TYPE_BUG_LARVAL"], 101);
    CHECK_EQ(types["ST_UNIT_TYPE_BUG_CHAMELEON"], 101);
    // Jede P-Zeile wird Einheit oder übergangener Typ, jede F-Zeile hängt an einer Einheit.
    CHECK_EQ(units + codes["placement.ignored_type"], 977);
    CHECK_EQ(bound, 112);
    for (const auto& [code, n] : codes)
        CHECK_EQ(code + " " + std::to_string(n), "placement.ignored_type " + std::to_string(n));
}

TEST("mission: alle 25 Einsätze über load_mission_files, jede F-Datei gefunden") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    int with_placement = 0;
    int bugholes = 0;
    int data_files = 0;
    int bug_units = 0;
    std::map<std::string, int> codes;
    for (const LevelEntry& level : level_table()) {
        Diagnostics d;
        auto r = load_mission_files(fs, level, catalog(), &d);
        REQUIRE(r.ok());
        if (r->placement) ++with_placement;
        bugholes += static_cast<int>(r->bugholes.size());
        data_files += static_cast<int>(r->data_files.size());
        for (const MissionDataFile& f : r->data_files) {
            CHECK(f.found);
            CHECK(!f.unit.stopped);
        }
        for (const auto& b : r->unit_bug_data)
            if (b) ++bug_units;
        for (const Diagnostic& x : d) ++codes[x.code];
    }
    CHECK_EQ(with_placement, 23);
    CHECK_EQ(bugholes, 238);
    // Verschiedene F-Verweise je Einsatz zusammengezählt (eine Datei nennen zwei Einsätze: 38 Dateien); 31 der 69
    // Datendateien nennt keine F-Zeile.
    CHECK_EQ(data_files, 39);
    CHECK_EQ(bug_units, 62);  // 54 Nashörner, 5 Hopper, 2 Gehirne, 1 Gemahl mit Datei
    // Genau diese Diagnosen, sonst keine:
    // - plparser.skipped: "group = 1" und "group_dist = 10" in 15 verschiedenen Nashorn-Verweisen, dazu
    //   "brain_bughole_group = 12" aus c2m2/brain.txt in zwei Einsätzen: 15 * 2 + 2 = 32.
    // - bug.unknown: je Nashorn die Leerzeile 4 (54), je Hopper-Datei vier Zeilen ohne Bug-Schlüssel und das leere
    //   Stück hinter dem letzten '\n' (5 * 5), die Gemahl-Datei eine Zeile und das leere Stück (2); die Gehirne
    //   (Typ 13, Datei ohne Zeilenende) melden nichts.
    // - bughole.*: wie im Test aller 238 bh-Dateien (tests/mission/test_bughole_file.cpp).
    CHECK_EQ(codes["plparser.skipped"], 32);
    CHECK_EQ(codes["bug.unknown"], 54 + 25 + 2);
    CHECK_EQ(codes["bughole.no_effect"], 23);
    CHECK_EQ(codes["bughole.worker"], 1);
    CHECK_EQ(codes["bughole.unknown"], 31);
    CHECK_EQ(static_cast<int>(codes.size()), 5);
}

TEST("mission: alle 69 Datendateien der Installation mit dem PLParser") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    DataFileTally t;
    for (const std::string& m : fs.list("missions")) {
        for (const std::string& name : fs.list("missions/" + m)) {
            if (!is_mission_data_file(name)) continue;
            t.read(fs, "missions/" + m + "/" + name, name);
        }
    }
    CHECK_EQ(t.files_read, 69);
    CHECK_EQ(t.commands, 296);
    // Nur Zeilen der Bugdateien ("group = 1", "brain_bughole_group = 12") werden übergangen, kein Invalid command.
    CHECK_EQ(t.codes["plparser.skipped"], 40);
    CHECK_EQ(static_cast<int>(t.codes.size()), 1);
    for (const std::string& n : t.skipped_in)
        CHECK(files::iequals(n.substr(0, 5), "rhino") || files::iequals(n.substr(0, 5), "brain"));
}
