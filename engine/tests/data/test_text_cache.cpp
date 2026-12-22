// Tests für data::TextCache: eigener Baum im Temp-Ordner und Pfade aus der Installation.
#include "test.h"

#include "core/files.h"
#include "data/text_cache.h"

#include <cstddef>
#include <string>

using namespace restta;
using data::TextCache;

TEST("data: text_cache Schlüssel") {
    // Schreibweise einer F-Zeile in missions/c1m7/placement.txt (dateien-formate.md 2.2).
    CHECK_EQ(TextCache::key(".\\MISSIONS\\C1M7\\Zim_Data.txt"), std::string("missions/c1m7/zim_data.txt"));
    CHECK_EQ(TextCache::key("missions/c1m7/bh_1_1.txt"), std::string("missions/c1m7/bh_1_1.txt"));
    CHECK_EQ(TextCache::key("./a//B\\c.TXT"), std::string("a/b/c.txt"));
    // Relativ zu einer Basis (Form aus game/game.b2d: "..\INTERFACE\textures\...").
    CHECK_EQ(TextCache::key("..\\INTERFACE\\textures\\x.ppm", "game"), std::string("interface/textures/x.ppm"));
    CHECK_EQ(TextCache::key(".\\Textures\\y.ppm", "Game/"), std::string("game/textures/y.ppm"));
    CHECK_EQ(TextCache::key("", ""), std::string(""));
}

TEST("data: text_cache liest einmal und liefert denselben Zeiger") {
    const std::string root = test::temp_dir("text_cache");
    files::FileSystem fs(root);
    REQUIRE(fs.write_text("missions/m1/zim_data.txt", "id = 1\r\n"));
    REQUIRE(fs.write_text("missions/m1/bh_1.txt", "bug_type = warrior 100\r\n"));
    REQUIRE(fs.write_text("interface/a.txt", "A"));

    TextCache cache(fs);
    const std::string* a = cache.get(".\\MISSIONS\\M1\\Zim_Data.txt");
    REQUIRE(a != nullptr);
    CHECK_EQ(*a, std::string("id = 1\r\n"));  // Bytes unverändert, \r\n bleibt
    CHECK_EQ(cache.size(), size_t{1});

    // Zweiter Zugriff, auch in anderer Schreibweise: derselbe Eintrag aus dem Speicher.
    CHECK(cache.get(".\\MISSIONS\\M1\\Zim_Data.txt") == a);
    CHECK(cache.get("missions/m1/zim_data.txt") == a);
    CHECK(cache.get("Missions/M1/../M1/ZIM_DATA.TXT") == a);
    CHECK(cache.get("zim_data.txt", "missions\\m1") == a);
    CHECK_EQ(cache.size(), size_t{1});

    // Weitere Einträge verschieben vorhandene nicht.
    const std::string* bh = cache.get("missions/m1/bh_1.txt");
    REQUIRE(bh != nullptr);
    const std::string* ia = cache.get("..\\INTERFACE\\a.txt", "game");
    REQUIRE(ia != nullptr);
    CHECK_EQ(*ia, std::string("A"));
    CHECK(cache.get("missions/m1/zim_data.txt") == a);
    CHECK_EQ(*a, std::string("id = 1\r\n"));
    CHECK_EQ(cache.size(), size_t{3});

    // Inhalt kommt aus dem Speicher, auch wenn sich die Datei inzwischen ändert (wie die Liste 0x5b2450).
    REQUIRE(fs.write_text("missions/m1/bh_1.txt", "anders"));
    CHECK_EQ(*cache.get("missions/m1/bh_1.txt"), std::string("bug_type = warrior 100\r\n"));

    // Fehlende Datei: nullptr, nichts gemerkt; taucht sie später auf, wird sie gelesen.
    CHECK(cache.get("missions/m1/bh_2.txt") == nullptr);
    CHECK(cache.get("") == nullptr);
    CHECK_EQ(cache.size(), size_t{3});
    REQUIRE(fs.write_text("missions/m1/bh_2.txt", "neu"));
    const std::string* bh2 = cache.get("MISSIONS/M1/BH_2.TXT");
    REQUIRE(bh2 != nullptr);
    CHECK_EQ(*bh2, std::string("neu"));

    // clear (Missionswechsel): alles neu von der Platte.
    cache.clear();
    CHECK_EQ(cache.size(), size_t{0});
    const std::string* bh_neu = cache.get("missions/m1/bh_1.txt");
    REQUIRE(bh_neu != nullptr);
    CHECK_EQ(*bh_neu, std::string("anders"));
}

TEST("data: text_cache Dateien aus der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    TextCache cache(fs);

    // So steht der Pfad in missions/c1m7/placement.txt (F-Zeile), relativ zum Spielordner.
    const std::string* zim = cache.get(".\\MISSIONS\\C1M7\\Zim_Data.txt");
    REQUIRE(zim != nullptr);
    const auto raw = fs.read_all("missions/c1m7/zim_data.txt");
    REQUIRE(raw.has_value());
    CHECK_EQ(zim->size(), raw->size());
    CHECK(cache.get(".\\MISSIONS\\C1M7\\Zim_Data.txt") == zim);
    CHECK(cache.get("missions/c1m7/zim_data.txt") == zim);

    // Bug-Loch wie missions/%s/bh_%s.txt (0x564640).
    const std::string* bh = cache.get("missions/c1m7/bh_1_1.txt");
    REQUIRE(bh != nullptr);
    const auto bh_raw = fs.read_all("missions/c1m7/bh_1_1.txt");
    REQUIRE(bh_raw.has_value());
    CHECK_EQ(bh->size(), bh_raw->size());
    CHECK(bh->find("bug_type") != std::string::npos);  // Schlüssel aus 0x563d94
    CHECK(cache.get("missions/c1m7/bh_1_1.txt") == bh);
    CHECK(cache.get("MISSIONS\\C1M7\\BH_1_1.TXT") == bh);
    CHECK_EQ(cache.size(), size_t{2});
}
