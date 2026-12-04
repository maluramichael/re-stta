#include "test.h"

#include "ai/formation_file.h"
#include "core/files.h"

#include <algorithm>
#include <string>

using namespace restta;
using namespace restta::ai;

namespace {

// parse_formation_file muss gelingen; Diagnosen gehen nach diag.
FormationFile parse_ok(std::string_view text, Diagnostics& diag) {
    auto r = parse_formation_file(text, &diag);
    REQUIRE(r.ok());
    return r.take();
}


bool has_code(const Diagnostics& diag, const std::string& code, int line = -1) {
    for (const Diagnostic& d : diag) {
        if (d.code == code && (line < 0 || d.line == line)) return true;
    }
    return false;
}

bool near3(vec3 a, vec3 b) { return near_equal(a.x, b.x) && near_equal(a.y, b.y) && near_equal(a.z, b.z); }

}  // namespace

TEST("ai: Formationen mit Indizes aus den Klammern") {
    const char* text =
        "[ Erste ]\r\n"
        "Count =  3\r\n"
        "Offset[ 0] = ( 15, 23,0.0)\r\n"
        "Orientation[ 0] = ( 0, 1,0.0)\r\n"
        "Offset[ 2] = ( 13, 21,0.0)\r\n"
        "Orientation[ 2] = ( .609710760849692,-.7926239891046,0.0)\r\n"
        "Offset[ 1] = ( 17.3, 21,0.0)\r\n"
        "Orientation[ 1] = (-1, 0,0.0)\r\n"
        "\r\n"
        "[ Zweite ]\r\n"
        "Count = 1\r\n"
        "Offset[ 0] = ( 1, 2, 3)\r\n"
        "Orientation[ 0] = ( 0, 0, 1)\r\n";
    Diagnostics diag;
    const FormationFile f = parse_ok(text, diag);
    CHECK(diag.empty());
    REQUIRE(f.formations.size() == 2u);
    const Formation& a = f.formations[0];
    CHECK_EQ(a.name, std::string("Erste"));
    CHECK_EQ(a.count, 3);
    CHECK(a.count_given);
    CHECK_EQ(a.line, 1);
    REQUIRE(a.slots.size() == 3u);
    CHECK((a.offset_indices == std::vector<int>{0, 2, 1}));
    CHECK((a.orientation_indices == std::vector<int>{0, 2, 1}));
    CHECK((a.slots[1].offset == vec3{17.3f, 21.0f, 0.0f}));
    CHECK((a.slots[2].offset == vec3{13.0f, 21.0f, 0.0f}));
    CHECK_EQ(a.slots[2].orientation.x, 0.609710760849692f);
    CHECK_EQ(a.slots[2].orientation.y, -0.7926239891046f);
    CHECK((a.slots[1].orientation == vec3{-1.0f, 0.0f, 0.0f}));
    const Formation& b = f.formations[1];
    CHECK_EQ(b.name, std::string("Zweite"));
    REQUIRE(b.slots.size() == 1u);
    CHECK((b.slots[0].offset == vec3{1.0f, 2.0f, 3.0f}));
    CHECK(f.find("Zweite") == &b);
    CHECK(f.find("zweite") == nullptr);
}

TEST("ai: Formationen erben Puffer und Count des vorigen Abschnitts") {
    // ORIGINAL: Puffer und Count gelten für die ganze Datei (0x4991fc, esi in 0x4991cc ff.).
    const char* text =
        "[ A ]\n"
        "Count = 2\n"
        "Offset[ 0] = ( 1, 1, 1)\n"
        "Offset[ 1] = ( 2, 2, 2)\n"
        "Orientation[ 1] = ( 1, 0, 0)\n"
        "[ B ]\n"
        "Offset[ 1] = ( 5, 5, 5)\n";
    Diagnostics diag;
    const FormationFile f = parse_ok(text, diag);
    CHECK(diag.empty());
    REQUIRE(f.formations.size() == 2u);
    const Formation& b = f.formations[1];
    CHECK_EQ(b.count, 2);
    CHECK(!b.count_given);
    REQUIRE(b.slots.size() == 2u);
    CHECK((b.slots[0].offset == vec3{1.0f, 1.0f, 1.0f}));     // aus A
    CHECK((b.slots[0].orientation == vec3{0.0f, -1.0f, 0.0f}));  // Vorbelegung
    CHECK((b.slots[1].offset == vec3{5.0f, 5.0f, 5.0f}));
    CHECK((b.slots[1].orientation == vec3{1.0f, 0.0f, 0.0f}));  // aus A
    CHECK((b.offset_indices == std::vector<int>{1}));
}

TEST("ai: Abschnittsname wie sscanf %s") {
    // ORIGINAL: " [ %s ] " liest bis zum Leerraum, die schließende Klammer gehört ohne Leerzeichen zum Namen.
    Diagnostics diag;
    const FormationFile f = parse_ok("[Dicht]\nCount = 0\n  [  Weit   ]  \n", diag);
    REQUIRE(f.formations.size() == 2u);
    CHECK_EQ(f.formations[0].name, std::string("Dicht]"));
    CHECK_EQ(f.formations[1].name, std::string("Weit"));
    CHECK(f.formations[0].slots.empty());
}

TEST("ai: Formationen, Fehlerzeilen ergeben Diagnosen") {
    const std::string long_line = "Count = 1" + std::string(300, ' ') + "x";
    const std::string text = "Count = 1\n"                      // 1 vor dem ersten Abschnitt
                             "[ A ]\n"                          // 2
                             "Offset[ 40] = ( 1, 1, 1)\n"       // 3 außerhalb
                             "Orientation[ -1] = ( 1, 1, 1)\n"  // 4 außerhalb
                             "Offset[ 3] = ( 1, 1)\n"           // 5 nur drei Felder: übergangen
                             "Unsinn\n"                         // 6
                             "Count = 50\n"                     // 7 zu groß
                             "[ B ]\n"                          // 8
                             "Count = -2\n"                     // 9 negativ
                             "[ C ]\n"                          // 10
                             + long_line + "\n";                // 11 gekürzt, Count 1
    Diagnostics diag;
    const FormationFile f = parse_ok(text, diag);
    CHECK(has_code(diag, "formation.orphan", 1));
    CHECK(has_code(diag, "formation.index", 3));
    CHECK(has_code(diag, "formation.index", 4));
    CHECK(has_code(diag, "formation.line", 5));
    CHECK(has_code(diag, "formation.line", 6));
    CHECK(has_code(diag, "formation.count", 2));
    CHECK(has_code(diag, "formation.count", 8));
    CHECK(has_code(diag, "formation.long", 11));
    REQUIRE(f.formations.size() == 3u);
    CHECK_EQ(f.formations[0].count, 50);
    CHECK_EQ(f.formations[0].slots.size(), static_cast<size_t>(kFormationSlots));
    CHECK_EQ(f.formations[1].count, -2);
    CHECK(f.formations[1].slots.empty());
    CHECK_EQ(f.formations[2].count, 1);
    CHECK_EQ(f.formations[2].slots.size(), static_cast<size_t>(1));
}

TEST("ai: Formation vorbereiten wie nach dem Laden") {
    Formation f;
    f.slots.resize(3);
    f.slots[0].offset = {15, 23, 0};
    f.slots[0].orientation = {0, 2, 0};
    f.slots[1].offset = {17, 21, 0};
    f.slots[1].orientation = {3, 4, 0};
    f.slots[2].offset = {13, 21, 1};
    f.slots[2].orientation = {0, 0, 0};
    prepare_formation(f);
    CHECK(near3(f.slots[0].offset, {0, 0, 0}));
    CHECK(near3(f.slots[1].offset, {2, -2, 0}));
    CHECK(near3(f.slots[2].offset, {-2, -2, 1}));
    CHECK(near3(f.slots[0].orientation, {0, 1, 0}));
    CHECK(near3(f.slots[1].orientation, {0.6f, 0.8f, 0}));
    CHECK((f.slots[2].orientation == vec3{0, 0, 0}));  // Länge 0 bleibt
    Formation empty;
    prepare_formation(empty);
    CHECK(empty.slots.empty());
}

TEST("ai: formations.txt der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    files::FileSystem fs(dir);
    const auto text = fs.read_text("formations.txt");
    REQUIRE(text.has_value());
    Diagnostics diag;
    const FormationFile f = parse_ok(*text, diag);
    CHECK(diag.empty());
    const char* const names[] = {"Launch_V",      "TPL_ArrowHead", "TPL_SingleFile", "TPL_ExtendedLine", "TPL_Spearhead",
                                 "TPL_TwinFile",  "TPL_Circle",    "TPL_SemiCircle", "TPL_Scatter"};
    REQUIRE(f.formations.size() == 9u);
    for (size_t i = 0; i < 9; ++i) {
        const Formation& m = f.formations[i];
        CHECK_EQ(m.name, std::string(names[i]));
        CHECK(m.count_given);
        CHECK_EQ(static_cast<size_t>(m.count), m.offset_indices.size());
        CHECK_EQ(m.slots.size(), m.offset_indices.size());
        // Indizes lückenlos 0..Count-1, je einmal, für Versatz und Blickrichtung.
        std::vector<int> off = m.offset_indices, ori = m.orientation_indices;
        std::sort(off.begin(), off.end());
        std::sort(ori.begin(), ori.end());
        for (size_t k = 0; k < off.size(); ++k) CHECK_EQ(off[k], static_cast<int>(k));
        CHECK(ori == off);
        Formation p = m;
        prepare_formation(p);
        CHECK(near3(p.slots[0].offset, {0, 0, 0}));
        for (const FormationSlot& s : p.slots) CHECK(near_equal(dot(s.orientation, s.orientation), 1.0f, 1e-4f));
    }
}

TEST("ai: Formationen ohne Abschnitt sind ein Fehler, load_formation_file") {
    CHECK(!parse_formation_file("").ok());
    CHECK(!parse_formation_file("Count = 3\n").ok());
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    files::FileSystem fs(dir);
    const auto f = load_formation_file(fs);
    REQUIRE(f.ok());
    CHECK_EQ(f->formations.size(), size_t{9});
}
