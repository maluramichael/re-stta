// Wanzenloch-Dateien bh_*.txt (mission/bughole_file.h): Eigenheiten von bughole_text_parse_43b990 und
// bughole_read_key_43bae0 je ein Test, Exe-Tabellen 0x563b40 und 0x563b98 gegen die Exe, alle 238 Dateien der
// Installation mit genauer Zählung der Diagnosen.
#include "exe_image.h"
#include "test.h"

#include "core/files.h"
#include "mission/bughole_file.h"

#include <map>
#include <string>
#include <string_view>
#include <vector>

using namespace restta;
using namespace restta::mission;

namespace {

int count_code(const Diagnostics& d, std::string_view code) {
    int n = 0;
    for (const Diagnostic& x : d)
        if (x.code == code) ++n;
    return n;
}

BugholeFile parse_ok(std::string_view text, Diagnostics* d = nullptr) {
    auto r = parse_bughole(text, d);
    REQUIRE(r.ok());
    return r.take();
}

}  // namespace

TEST("mission: bh liest Modi, Typen, Zahlen und Flags") {
    Diagnostics d;
    const BugholeFile f = parse_ok(
        "// c9m9\r\n"
        "// bughole setting file\r\n"
        "//\r\n"
        "passive = 5 0\r\n"
        "alert = 2 1500\r\n"
        "special = 3 3000\r\n"
        "bug_type = cherrybomber 60\r\n"
        "bug_type = warrior 40\r\n"
        "activated = false\r\n"
        "id = 7\r\n"
        "startmode = 1\r\n"
        "tanker_hole\r\n"
        "dormant\r\n"
        "egg_cluster\r\n"
        "threshold = 0.25\r\n"
        "num_workers = 4\r\n"
        "centrebugs = 2\r\n"
        "totalbugs = -1\r\n",
        &d);
    CHECK(d.empty());
    REQUIRE(f.modes[0].count.has_value());
    CHECK_EQ(*f.modes[0].count, 5);
    CHECK(!f.modes[0].time_ms.has_value());  // 0 geht nicht als 0x345 raus
    CHECK_EQ(*f.modes[1].count, 2);
    CHECK_EQ(*f.modes[1].time_ms, 1500);
    CHECK_EQ(*f.modes[2].count, 3);
    CHECK_EQ(*f.modes[2].time_ms, 3000);
    CHECK(f.replaces_bug_types);
    REQUIRE(f.bug_types.size() == 2);
    CHECK_EQ(f.bug_types[0].kind, 4);
    CHECK_EQ(f.bug_types[0].percent, 60);
    CHECK_EQ(f.bug_types[0].line, 7);
    CHECK_EQ(f.bug_types[1].kind, kDefaultBugKind);
    CHECK_EQ(f.bug_types[1].percent, 40);
    REQUIRE(f.activated.has_value());
    CHECK(!*f.activated);
    CHECK_EQ(*f.id, 7);
    CHECK_EQ(*f.start_mode, 1);
    CHECK_EQ(f.flags_set, static_cast<uint32_t>(kBugholeTanker | kBugholeDormant | kBugholeEggCluster));
    CHECK_NEAR(*f.threshold, 0.25, 1e-7);
    CHECK_EQ(*f.num_workers, 4);
    CHECK_EQ(*f.centre_bugs, 2);
    CHECK_EQ(*f.total_bugs, -1);
    CHECK(f.designators.empty());
}

TEST("mission: bh ohne bug_type behält die Vorgabe, Leerdatei ohne Diagnose") {
    Diagnostics d;
    const BugholeFile f = parse_ok("", &d);
    CHECK(d.empty());
    CHECK(!f.replaces_bug_types);
    CHECK(f.bug_types.empty());
    CHECK_EQ(bug_kinds()[kDefaultBugKind].name, std::string_view("warrior"));
}

TEST("mission: bh Klebe-Regel, CRLF-Leerzeile verschluckt die nächste Zeile (ORIGINAL)") {
    Diagnostics d;
    const BugholeFile f = parse_ok("id = 1\r\n\r\nid = 2\r\nstartmode = 1\r\n", &d);
    CHECK_EQ(*f.id, 1);  // "id = 2" hängt hinter dem "\r" der Leerzeile und wird nicht gelesen
    CHECK_EQ(*f.start_mode, 1);
    REQUIRE(d.size() == 1);  // nur die verschluckte Zeile 3
    CHECK_EQ(d[0].code, std::string("bughole.unknown"));
    CHECK_EQ(d[0].line, 3);
    CHECK_EQ(d[0].text, std::string("[BUGHOLE] Fail to recognise string: \\r"));
}

TEST("mission: bh Klebe-Regel mit LF, zwei Leerzeilen heben sich auf (ORIGINAL)") {
    {
        Diagnostics d;
        const BugholeFile f = parse_ok("id = 1\n\nid = 2\nstartmode = 2", &d);
        CHECK_EQ(*f.id, 1);
        CHECK_EQ(*f.start_mode, 2);  // letzte Zeile ohne Zeilenende wird gelesen
        REQUIRE(d.size() == 1);
        CHECK_EQ(d[0].code, std::string("bughole.unknown"));
        CHECK_EQ(d[0].line, 3);
        CHECK_EQ(d[0].text, std::string("[BUGHOLE] Fail to recognise string: "));
    }
    {
        // Erste Leerzeile bleibt im Puffer, die zweite schließt ihn ab (Rest "\r"), die dritte Zeile gilt.
        Diagnostics d;
        const BugholeFile f = parse_ok("\r\n\r\nid = 3\r\n", &d);
        CHECK_EQ(*f.id, 3);
        REQUIRE(d.size() == 1);
        CHECK_EQ(d[0].line, 2);
    }
    {
        // Eine Zeile mit einem Zeichen klebt genauso; zwei Zeichen werden ausgewertet.
        Diagnostics d;
        const BugholeFile f = parse_ok("x\nid = 4\nid\n", &d);
        CHECK(!f.id.has_value());
        REQUIRE(d.size() == 2);
        CHECK_EQ(d[0].code, std::string("bughole.unknown"));
        CHECK_EQ(d[0].text, std::string("[BUGHOLE] Fail to recognise string: x"));
        CHECK_EQ(d[1].code, std::string("bughole.no_effect"));  // "id" allein: zu wenige Felder
        CHECK_EQ(d[1].line, 3);
    }
}

TEST("mission: bh Datei endet mit CRLF, kein Rest hinter dem letzten Zeilenende") {
    // Das letzte '\n' schließt die Zeile; das Byte hinter der Datei ergibt einen Puffer von 1 Byte, ohne Auswertung.
    Diagnostics d;
    parse_ok("id = 5\r\n", &d);
    CHECK(d.empty());
}

TEST("mission: bh Typnamen sind Präfixe, larva und worker (ORIGINAL)") {
    {
        Diagnostics d;
        const BugholeFile f = parse_ok("Bug_Type = RoyalWarriors 60\nbug_type = larva 20\nbug_type = larval 20\n", &d);
        CHECK(f.replaces_bug_types);
        REQUIRE(f.bug_types.size() == 2);
        CHECK_EQ(f.bug_types[0].kind, 10);                // Kleinschreibung, "royalwarriors" beginnt mit "royalwarrior"
        CHECK_EQ(f.bug_types[1].kind, 7);                 // larval
        CHECK_EQ(count_code(d, "bughole.no_effect"), 1);  // larva trifft larval nicht
        CHECK_EQ(d[0].line, 2);
    }
    {
        // Nur larva: Nachricht 0x34a ist raus, die Liste bleibt leer (nicht warrior 100).
        Diagnostics d;
        const BugholeFile f = parse_ok("bug_type = larva 100\n", &d);
        CHECK(f.replaces_bug_types);
        CHECK(f.bug_types.empty());
    }
    {
        Diagnostics d;
        const BugholeFile f = parse_ok("bug_type = worker 50\nbug_type = warrior 50\n", &d);
        CHECK(f.replaces_bug_types);
        REQUIRE(f.bug_types.size() == 1);
        REQUIRE(d.size() == 1);
        CHECK_EQ(d[0].code, std::string("bughole.worker"));
        CHECK_EQ(d[0].text,
                 std::string("[BUGHOLE] Worker bug found in offensive bug list in bughole text file, ignoring."));
    }
}

TEST("mission: bh zu wenige sscanf-Felder bleiben ohne Wirkung (ORIGINAL)") {
    Diagnostics d;
    const BugholeFile f = parse_ok(
        "startmode 2\nspecial 0 0\nid=5\nstartmode = 3\nalert = 4\nactivated = yes\nactivated = falsely\n", &d);
    CHECK(!f.start_mode.has_value());
    CHECK(!f.modes[2].count.has_value());
    CHECK(!f.modes[1].count.has_value());
    CHECK(!f.id.has_value());
    REQUIRE(f.activated.has_value());
    CHECK(!*f.activated);  // "falsely" beginnt mit "false"
    CHECK_EQ(count_code(d, "bughole.no_effect"), 6);
    CHECK_EQ(static_cast<int>(d.size()), 6);
}

TEST("mission: bh Lesefehler mit den Logzeilen des Originals") {
    Diagnostics d;
    const BugholeFile f = parse_ok("threshold = x\nnum_workers = \ncentrebugs\ntotalbugs = ?\n", &d);
    CHECK(!f.threshold.has_value());
    REQUIRE(d.size() == 4);
    CHECK_EQ(d[0].text, std::string("[BUGHOLE] Failed to read threshold value."));
    CHECK_EQ(d[1].text, std::string("[BUGHOLE] Failed to read NumWorkers value."));
    CHECK_EQ(d[2].text, std::string("[BUGHOLE] Failed to read CentreBugs value."));
    CHECK_EQ(d[3].text, std::string("[BUGHOLE] Failed to read TotalBugs value."));
    CHECK_EQ(d[3].code, std::string("bughole.total_bugs"));
}

TEST("mission: bh Bezeichner in Dateireihenfolge, unbekannte Schlüssel gemeldet") {
    Diagnostics d;
    const BugholeFile f = parse_ok("queen\ncage\nhopper_cage\nbug_limit = 4\nwall\nerupted\nspawning_point\n", &d);
    REQUIRE(f.designators.size() == 6);
    CHECK(f.designators[0].key == BugholeKey::Queen);
    CHECK(f.designators[1].key == BugholeKey::Cage);
    CHECK(f.designators[2].key == BugholeKey::HopperCage);
    CHECK(f.designators[3].key == BugholeKey::Wall);
    CHECK_EQ(f.designators[3].line, 5);
    CHECK(f.designators[4].key == BugholeKey::Erupted);
    CHECK(f.designators[5].key == BugholeKey::SpawningPoint);
    REQUIRE(d.size() == 1);
    CHECK_EQ(d[0].text, std::string("[BUGHOLE] Fail to recognise string: bug_limit = 4"));
    CHECK_EQ(d[0].line, 4);
}

TEST("mission: bh %i mit führender 0 wird gemeldet") {
    Diagnostics d;
    const BugholeFile f = parse_ok("totalbugs = 010\nnum_workers = 0\n", &d);
    CHECK_EQ(*f.total_bugs, 10);  // %i der CRT läse 8
    CHECK_EQ(*f.num_workers, 0);
    REQUIRE(d.size() == 1);
    CHECK_EQ(d[0].code, std::string("bughole.radix"));
}

TEST("mission: bh Pfad und Laden über die Dateischicht") {
    CHECK_EQ(bughole_path("C1M2", "B_1"), std::string("missions/C1M2/bh_B_1.txt"));
    const std::string dir = test::temp_dir("bughole_file");
    files::FileSystem fs(dir);
    REQUIRE(fs.write_text("missions/c1m2/bh_b_1.txt", "id = 9\r\n"));
    auto r = load_bughole(fs, "C1M2", "B_1");
    REQUIRE(r.ok());
    CHECK_EQ(*r->id, 9);
    CHECK(!load_bughole(fs, "C1M2", "B_2").ok());
}

TEST("mission: bh Schlüssel- und Typtabelle gegen die Exe (0x563b40, 0x563b98)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    const auto keys = bughole_keys();
    REQUIRE(keys.size() == static_cast<size_t>(kBugholeKeyCount));
    for (uint32_t i = 0; i < keys.size(); ++i) CHECK_EQ(exe.cstring(exe.u32(0x563b40 + 4 * i)), std::string(keys[i]));
    CHECK_EQ(0x563b40u + 4 * kBugholeKeyCount, 0x563b98u);  // Schleifenende cmp esi, 0x563b98
    const auto kinds = bug_kinds();
    REQUIRE(kinds.size() == static_cast<size_t>(kBugKindCount));
    for (uint32_t i = 0; i < kinds.size(); ++i) {
        CHECK_EQ(exe.cstring(exe.u32(0x563b98 + 8 * i)), std::string(kinds[i].name));
        CHECK_EQ(exe.cstring(exe.u32(0x563b98 + 8 * i + 4)), std::string(kinds[i].code));
    }
    // Formate und Texte, auf die sich der Parser stützt.
    CHECK_EQ(exe.cstring(0x564640), std::string("missions/%s/bh_%s.txt"));
    CHECK_EQ(exe.cstring(0x564450), std::string("%s = %i %d"));
    CHECK_EQ(exe.cstring(0x564444), std::string("%s = %s %d"));
    CHECK_EQ(exe.cstring(0x5643e0), std::string("%s = %s"));
    CHECK_EQ(exe.cstring(0x5643c8), std::string("%s = %d"));
    CHECK_EQ(exe.cstring(0x564378), std::string("%s = %f"));
    CHECK_EQ(exe.cstring(0x564344), std::string("%s = %i"));
    CHECK_EQ(exe.cstring(0x56443c), std::string("worker"));
    CHECK_EQ(exe.cstring(0x5643d8), std::string("true"));
    CHECK_EQ(exe.cstring(0x5643d0), std::string("false"));
    CHECK_EQ(exe.cstring(0x5604e8), std::string("\n"));
    // Logzeilen: Diagnosetext = Format bis "%s" bzw. ohne Zeilenende.
    Diagnostics d;
    parse_bughole("x_unbekannt\nbug_type = worker 1\nthreshold\nnum_workers\ncentrebugs\ntotalbugs\n", &d);
    REQUIRE(d.size() == 6);
    const std::string unknown = exe.cstring(0x563f64);
    CHECK_EQ(unknown, std::string("[BUGHOLE] Fail to recognise string: %s\n"));
    CHECK_EQ(d[0].text, unknown.substr(0, unknown.find("%s")) + "x_unbekannt");
    const uint32_t logs[] = {0x5643e8, 0x56434c, 0x564318, 0x5642ec, 0x5642c0};
    for (size_t i = 0; i < 5; ++i) {
        std::string want = exe.cstring(logs[i]);
        if (!want.empty() && want.back() == '\n') want.pop_back();
        CHECK_EQ(d[i + 1].text, want);
    }
}

namespace {

// Zählt, was die bh-Dateien ergeben: Typen, Diagnosen und unbekannte Schlüssel.
struct BhTally {
    int files_read = 0;
    int bug_type_lines = 0;
    std::map<std::string, int> codes;
    std::map<std::string, int> unknown_keys;
    std::map<int, int> kinds;

    void read(const files::FileSystem& fs, const std::string& path) {
        const auto text = fs.read_text(path);
        REQUIRE(text.has_value());
        add(*text);
    }
    void add(const std::string& text) {
        Diagnostics d;
        const BugholeFile f = parse_ok(text, &d);
        ++files_read;
        for (const BugholeBugType& t : f.bug_types) ++kinds[t.kind];
        for (const Diagnostic& x : d) {
            ++codes[x.code];
            if (x.code == "bughole.unknown") {
                std::string k = x.text.substr(std::string("[BUGHOLE] Fail to recognise string: ").size());
                k = k.substr(0, k.find_first_of(" ="));
                ++unknown_keys[k];
            }
        }
        bug_type_lines += static_cast<int>(f.bug_types.size());
    }
};

}  // namespace

TEST("mission: bh alle 238 Dateien der Installation, Diagnosen genau gezählt") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    BhTally t;
    for (const std::string& m : fs.list("missions")) {
        for (const std::string& name : fs.list("missions/" + m)) {
            if (name.size() < 7 || !files::iequals(name.substr(0, 3), "bh_")) continue;
            t.read(fs, "missions/" + m + "/" + name);
        }
    }
    CHECK_EQ(t.files_read, 238);
    // Typen (ki-missionen.md 2.6: warrior 160, royalwarrior 58, cherrybomber 25). Mit den 3 Zeilen larva und der
    // Zeile worker sind es die 281 bug_type-Zeilen aus 2.6.
    CHECK_EQ(t.kinds[13], 160);
    CHECK_EQ(t.kinds[10], 58);
    CHECK_EQ(t.kinds[4], 25);
    CHECK_EQ(t.bug_type_lines, 277);
    // Erwartete Diagnosen, sonst keine:
    // - bughole.no_effect: 19 x "startmode 2" ohne '=', 1 x "special 0 0", 3 x "bug_type = larva"
    // - bughole.worker: c1m2/bh_sample.txt
    // - bughole.unknown: Schlüssel, die das Original nicht kennt (ki-missionen.md 2.6), und 14 Reste der
    //   Klebe-Regel (13 x "\r" aus CRLF-Leerzeilen am Dateiende, 1 x leer aus einer LF-Datei)
    CHECK_EQ(t.codes["bughole.no_effect"], 23);
    CHECK_EQ(t.codes["bughole.worker"], 1);
    CHECK_EQ(t.codes["bughole.unknown"], 31);
    CHECK_EQ(static_cast<int>(t.codes.size()), 3);
    CHECK_EQ(t.unknown_keys["\\r"], 13);
    CHECK_EQ(t.unknown_keys[""], 1);
    CHECK_EQ(t.unknown_keys["bugcentre"], 5);
    CHECK_EQ(t.unknown_keys["bugtotal"], 5);
    for (const char* k :
         {"bug_limit", "reserve_bug_limit", "reserve_timer", "normal_timer", "proximity_radius", "visible", "hp"})
        CHECK_EQ(t.unknown_keys[k], 1);
}
