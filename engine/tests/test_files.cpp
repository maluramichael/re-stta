#include "test.h"

#include "core/files.h"
#include "platform/platform.h"

#include <cstdint>
#include <string>
#include <vector>

using namespace restta;
namespace pf = restta::platform;

TEST("files: normalize") {
    CHECK_EQ(files::normalize("units/st_promote.txt"), std::string("units/st_promote.txt"));
    CHECK_EQ(files::normalize("EXPORT\\Pows\\tset.dat"), std::string("EXPORT/Pows/tset.dat"));
    CHECK_EQ(files::normalize("/a//b/./c/"), std::string("a/b/c"));
    CHECK_EQ(files::normalize("a/b/../c"), std::string("a/c"));
    CHECK_EQ(files::normalize("../../a"), std::string("a"));  // nie über die Wurzel hinaus
    CHECK_EQ(files::normalize(""), std::string(""));
    CHECK(files::iequals("LocaleData.ENG", "localedata.eng"));
    CHECK(!files::iequals("units", "unit"));
}

// Eigener Baum mit gemischter Schreibung im Temp-Ordner. Unter Linux (ext4, auch WSL /tmp) prüft das die Suche ohne
// Groß-/Kleinschreibung wirklich; unter Windows findet schon der direkte Zugriff alles.
TEST("files: Suche ohne Groß-/Kleinschreibung") {
    const std::string root = test::temp_dir("files_case");
    files::FileSystem fs(root);
    REQUIRE(fs.write_text("locale/localedata.eng", "[LocaleStrings]\r\nline0=\r\n"));
    REQUIRE(fs.write_text("units/st_promote.txt", "1 2 3"));
    CHECK(pf::path_kind(root + "locale") == pf::PathKind::Dir);  // neu angelegt wie übergeben

    CHECK(fs.exists("locale/localedata.eng"));
    CHECK(fs.exists("Locale/LocaleData.eng"));  // so fragt locale_load 0x4017e0
    CHECK(fs.exists("LOCALE\\LOCALEDATA.ENG"));
    CHECK(fs.is_dir("Units"));
    CHECK(!fs.is_dir("units/ST_PROMOTE.TXT"));
    CHECK(!fs.exists("units/fehlt.txt"));
    CHECK(!fs.exists("locale/localedata.eng/x"));

    const auto found = fs.find("UNITS/St_Promote.TXT");
    REQUIRE(found.has_value());
    CHECK(pf::path_kind(*found) == pf::PathKind::File);
// Windows und macOS (APFS) trennen die Schreibung nicht: der direkte Treffer behält die Schreibung der Anfrage.
#if !defined(_WIN32) && !defined(__APPLE__)
    CHECK(found->find("units/st_promote.txt") != std::string::npos);  // Schreibung wie auf der Platte
#endif

    const auto text = fs.read_text("Units/St_Promote.txt");
    REQUIRE(text.has_value());
    CHECK_EQ(*text, std::string("1 2 3"));

    // Schreiben in einen vorhandenen Ordner mit anderer Schreibung legt keinen zweiten an.
    REQUIRE(fs.write_text("UNITS/neu.txt", "x"));
    CHECK(pf::path_kind(root + "units/neu.txt") == pf::PathKind::File);
    const auto names = fs.list("");
    CHECK_EQ(names.size(), static_cast<size_t>(2));  // locale, units
    const auto unit_files = fs.list("UNITS");
    CHECK_EQ(unit_files.size(), static_cast<size_t>(2));
}

TEST("files: mehrere Wurzeln") {
    const std::string a = test::temp_dir("files_root_a");
    const std::string b = test::temp_dir("files_root_b");
    {
        files::FileSystem fa(a), fb(b);
        REQUIRE(fa.write_text("sound/a.wav", "A"));
        REQUIRE(fb.write_text("Sound/b.wav", "B"));
        REQUIRE(fb.write_text("sound/a.wav", "B"));
    }
    files::FileSystem fs(a);
    fs.add_root(b);                                            // z.B. CD-Ersatz hinter dem Spielordner
    CHECK_EQ(*fs.read_text("sound/a.wav"), std::string("A"));  // erste Wurzel gewinnt
    CHECK_EQ(*fs.read_text("SOUND/B.WAV"), std::string("B"));
    CHECK_EQ(fs.list("sound").size(), static_cast<size_t>(2));  // ohne doppelte
}

TEST("files: Stream") {
    const std::string root = test::temp_dir("files_stream");
    files::FileSystem fs(root);
    std::vector<uint8_t> data(10000);
    for (size_t i = 0; i < data.size(); ++i) data[i] = static_cast<uint8_t>(i * 7);
    REQUIRE(fs.write_all("big.bin", data));
    auto s = fs.open("BIG.BIN");
    REQUIRE(s.is_open());
    CHECK_EQ(s.size(), static_cast<int64_t>(10000));
    uint8_t buf[100];
    CHECK(s.read_exact(buf, 100));
    CHECK_EQ(buf[99], static_cast<uint8_t>(99 * 7));
    CHECK(s.seek(9990));
    CHECK_EQ(s.read(buf, 100), static_cast<size_t>(10));  // nur noch 10 Byte
    CHECK(s.eof());
    CHECK(!s.seek(10001));
    CHECK(s.seek(5000));
    CHECK(s.skip(-1000));
    CHECK_EQ(s.tell(), static_cast<int64_t>(4000));
    const files::Stream moved = std::move(s);
    CHECK(!s.is_open());  // NOLINT(bugprone-use-after-move,clang-analyzer-cplusplus.Move): geprüft wird der Zustand
                          // nach dem Verschieben
    CHECK(moved.is_open());
    CHECK(!fs.open("fehlt.bin").is_open());
    CHECK(!fs.read_all("fehlt.bin").has_value());
}

TEST("platform: Dateisystem und Zeit") {
    const std::string root = test::temp_dir("platform_fs");
    CHECK(pf::path_kind(root) == pf::PathKind::Dir);
    CHECK(pf::make_dir(root + "sub"));
    CHECK(pf::make_dir(root + "sub"));  // vorhanden ist kein Fehler
    std::vector<pf::DirEntry> entries;
    CHECK(pf::list_dir(root, entries));
    REQUIRE(entries.size() == 1);
    CHECK_EQ(entries[0].name, std::string("sub"));
    CHECK(entries[0].is_dir);
    CHECK(pf::remove_dir(root + "sub"));
    CHECK(!pf::file_exists(root + "sub"));
    entries.clear();
    CHECK(pf::list_dir(root, entries));  // leerer Ordner
    CHECK(entries.empty());
    CHECK(!pf::list_dir(root + "fehlt", entries));
    CHECK(!pf::exe_dir().empty());
    const double t0 = pf::now_seconds();
    pf::sleep_ms(20);
    const double dt = pf::now_seconds() - t0;
    CHECK(dt >= 0.015 && dt < 1.0);
}

TEST("platform: InputState aus Ereignissen") {
    pf::InputState s;
    pf::Event e;
    e.type = pf::EventType::KeyDown;
    e.key = pf::Key::A;
    pf::apply_event(s, e);
    CHECK(s.down(pf::Key::A));
    CHECK_EQ(static_cast<int>(pf::Key::A), 0x1E);       // wie DIK_A
    CHECK_EQ(static_cast<int>(pf::Key::Up), 0xC8);      // wie DIK_UP
    CHECK_EQ(static_cast<int>(pf::Key::Escape), 0x01);  // wie DIK_ESCAPE
    e.type = pf::EventType::MouseDown;
    e.button = pf::MouseLeft;
    e.x = 100;
    e.y = 200;
    pf::apply_event(s, e);
    CHECK_EQ(s.buttons, static_cast<uint8_t>(pf::MouseLeft));
    CHECK_EQ(s.mouse_x, 100);
    e.type = pf::EventType::FocusLost;
    pf::apply_event(s, e);  // ohne Fokus alles loslassen
    CHECK(!s.down(pf::Key::A));
    CHECK_EQ(s.buttons, static_cast<uint8_t>(0));
}

// Mit Spieldateien (RESTTA_DATA): echte Schreibung auf der Platte ist "locale/localedata.eng".
TEST("files: Spielordner (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA nicht gesetzt");
    const files::FileSystem fs(dir);
    CHECK(fs.is_dir("Locale"));
    CHECK(fs.is_dir("units"));
    CHECK(fs.is_dir("missions"));
    const auto locale = fs.read_all("Locale/LocaleData.eng");
    REQUIRE(locale.has_value());
    CHECK(locale->size() > 1000);
    auto s = fs.open("LOCALE/LOCALEDATA.ENG");
    REQUIRE(s.is_open());
    CHECK_EQ(s.size(), static_cast<int64_t>(locale->size()));
    std::vector<uint8_t> chunked;
    uint8_t buf[777];
    while (const size_t n = s.read(buf, sizeof buf)) chunked.insert(chunked.end(), buf, buf + n);
    CHECK(chunked == *locale);
    const auto units = fs.list("UNITS");
    CHECK(units.size() >= 3);  // st_db_attr.txt, st_promote.txt, st_weaponmods.txt
}

TEST("files: Ordner für Benutzereinstellungen") {
    // Entscheidung 13.6 (vom Orchestrator gesetzt): <Ort des Systems>/restta mit abschließendem Trenner.
    const std::string dir = platform::user_config_dir();
    if (dir.empty()) SKIP("Umgebung nennt keinen Ort (APPDATA bzw. HOME fehlt)");
    REQUIRE(dir.size() > 7);
    CHECK(dir.back() == '/' || dir.back() == platform::kPathSep);
    CHECK_EQ(dir.substr(dir.size() - 7, 6), std::string("restta"));
}
