// Leveltabelle und Levelnamen der Trainingsknöpfe (mission/level_table.h): Aufbau, Suchfunktionen und Datentests
// gegen die Exe und die Installation (docs/engine/architektur.md 15). Titel der Exe werden nur zur Laufzeit
// verglichen, nie in den Test geschrieben (Spieltext).
#include "exe_image.h"
#include "test.h"

#include "core/files.h"
#include "game/medevac.h"
#include "game_data/locale.h"
#include "mission/level_table.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

using namespace restta;

namespace {

constexpr uint32_t kTable = 0x596478;
constexpr uint32_t kEntrySize = 200;

uint32_t entry_va(int i) {
    return kTable + kEntrySize * static_cast<uint32_t>(i);
}

// Zeichenkette hinter dem Zeiger an va; nullopt, wenn der Zeiger 0 ist oder nicht in die Dateidaten zeigt (sonst
// lieferte ExeImage::cstring dafür "" und ein leerer Zusatz würde zufällig passen).
std::optional<std::string> exe_string_at(const test::ExeImage& exe, uint32_t va) {
    const uint32_t ptr = exe.u32(va);
    if (ptr == 0 || exe.bytes(ptr, 1).empty()) return std::nullopt;
    return exe.cstring(ptr);
}

bool exe_bytes_are(const test::ExeImage& exe, uint32_t va, std::vector<uint8_t> want) {
    const auto b = exe.bytes(va, want.size());
    return b.size() == want.size() && std::equal(b.begin(), b.end(), want.begin());
}

// Kampagnenreihenfolge nach ki-missionen.md 2.9.
std::vector<std::string> expected_order() {
    std::vector<std::string> v = {"C1M1A", "C1M1D", "C1M1B", "C1M1C"};
    for (int c = 1; c <= 3; ++c)
        for (int m = (c == 1 ? 2 : 1); m <= 7; ++m) v.push_back("C" + std::to_string(c) + "M" + std::to_string(m));
    v.push_back("ENDGAME");
    return v;
}

}  // namespace

TEST("mission: Leveltabelle hat 25 Einträge, Skriptklassen 5 bis 29 je genau einmal") {
    const auto t = mission::level_table();
    REQUIRE(t.size() == static_cast<size_t>(mission::kLevelCount));
    std::array<int, 30> seen{};
    for (const auto& e : t) {
        REQUIRE(e.script_class >= 5);
        REQUIRE(e.script_class <= 29);
        ++seen[static_cast<size_t>(e.script_class)];
    }
    for (int c = 5; c <= 29; ++c) CHECK_EQ(seen[static_cast<size_t>(c)], 1);
}

TEST("mission: Reihenfolge und Klassen wie ki-missionen.md 2.9") {
    const auto t = mission::level_table();
    const auto order = expected_order();
    REQUIRE(order.size() == t.size());
    for (size_t i = 0; i < t.size(); ++i) CHECK_EQ(std::string(t[i].name), order[i]);
    // Training in Tabellenreihenfolge 5, 8, 6, 7, ab C1M2 = 9 aufsteigend.
    CHECK_EQ(t[0].script_class, 5);
    CHECK_EQ(t[1].script_class, 8);
    CHECK_EQ(t[2].script_class, 6);
    CHECK_EQ(t[3].script_class, 7);
    for (size_t i = 4; i < t.size(); ++i) CHECK_EQ(t[i].script_class, static_cast<int32_t>(i) + 5);
    // Kampagne 0 bis C1M7, 1 für C2, 2 für C3 und ENDGAME; Training spielt in der Welt "training".
    for (size_t i = 0; i < t.size(); ++i) CHECK_EQ(t[i].campaign, i < 10 ? 0 : (i < 17 ? 1 : 2));
    for (size_t i = 0; i < 4; ++i) CHECK_EQ(std::string(t[i].world), std::string("training"));
    // Letzter Eintrag ist ENDGAME (game/flow.h kLastCampaignLevel 0x18).
    CHECK_EQ(std::string(t[0x18].name), std::string("ENDGAME"));
}

TEST("mission: Luftschläge je Level") {
    const auto t = mission::level_table();
    const auto strikes = [&](std::string_view name) { return mission::level_by_name(t, name)->air_strikes; };
    CHECK_EQ(strikes("C1M1A"), 0);
    CHECK_EQ(strikes("C1M2"), 1);
    CHECK_EQ(strikes("C1M7"), 0);
    CHECK_EQ(strikes("C2M2"), 2);
    CHECK_EQ(strikes("C2M4"), 0);  // das Lösungsbuch nennt den Einsatz ausdrücklich ohne Luftschlag
    CHECK_EQ(strikes("C3M2"), 2);
    CHECK_EQ(strikes("C3M7"), 0);
}

TEST("mission: medevac boats per level") {
    const auto t = mission::level_table();
    const auto boats = [&](std::string_view name) { return mission::level_by_name(t, name)->medevacs; };
    CHECK_EQ(boats("C1M1A"), 0);
    CHECK_EQ(boats("C1M2"), 3);
    CHECK_EQ(boats("C1M7"), 0);
    CHECK_EQ(boats("C2M7"), 3);
    CHECK_EQ(boats("C3M7"), 0);
}

TEST("mission: Titel nur als Locale-Zeile") {
    for (const auto& e : mission::level_table())
        CHECK(e.title_line == -1 || (e.title_line >= 0 && e.title_line < game_data::LocaleTable::kLineCount));
}

TEST("mission: level_index ohne Groß-/Kleinschreibung, next_level") {
    const auto t = mission::level_table();
    CHECK_EQ(mission::level_index(t, "C1M1A"), 0);
    CHECK_EQ(mission::level_index(t, "c1m1a"), 0);
    CHECK_EQ(mission::level_index(t, "c1M1d"), 1);
    CHECK_EQ(mission::level_index(t, "endgame"), 24);
    CHECK_EQ(mission::level_index(t, "C1M1"), -1);
    CHECK_EQ(mission::level_index(t, "C1M1A "), -1);
    CHECK_EQ(mission::level_index(t, ""), -1);
    CHECK_EQ(mission::level_index(t, "C1M8"), -1);
    for (size_t i = 0; i < t.size(); ++i) CHECK_EQ(mission::level_index(t, t[i].name), static_cast<int>(i));

    const mission::LevelEntry* e = mission::level_by_name(t, "c2m7");
    REQUIRE(e != nullptr);
    CHECK_EQ(std::string(e->name), std::string("C2M7"));
    CHECK(mission::level_by_name(t, "nix") == nullptr);

    // Kette durch die ganze Kampagne; nach ENDGAME nullptr (ABWEICHUNG, Original liest hinter der Tabelle).
    int n = 1;
    for (const mission::LevelEntry* p = &t[0]; (p = mission::next_level(t, *p)) != nullptr;) {
        CHECK(p == &t[static_cast<size_t>(n)]);
        ++n;
    }
    CHECK_EQ(n, mission::kLevelCount);
    CHECK(mission::next_level(t, t[24]) == nullptr);
    CHECK(mission::next_level(t, t[3]) == &t[4]);  // nach dem letzten Training C1M2
}

TEST("mission: Levelnamen der Trainingsknöpfe stehen in der Leveltabelle") {
    const auto tr = mission::training_levels();
    REQUIRE(tr.size() == static_cast<size_t>(mission::kTrainingLevelCount));
    const auto t = mission::level_table();
    // TR_1 bis TR_4 starten die vier Trainings in Tabellenreihenfolge.
    for (size_t i = 0; i < tr.size(); ++i) {
        CHECK_EQ(mission::level_index(t, tr[i]), static_cast<int>(i));
        CHECK_EQ(std::string(t[i].world), std::string("training"));
    }
}

TEST("mission: Leveltabelle gleich der Exe (0x596478)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    const auto t = mission::level_table();
    for (int i = 0; i < mission::kLevelCount; ++i) {
        const auto& e = t[static_cast<size_t>(i)];
        const uint32_t va = entry_va(i);
        CHECK_EQ(exe.i32(va + 0x00), e.script_class);
        CHECK_EQ(exe_string_at(exe, va + 0x04).value_or("<ungültig>"), std::string(e.name));
        // Titel: nur prüfen, dass er da ist; der Vergleich mit der Locale-Zeile steht im eigenen Test.
        CHECK(!exe_string_at(exe, va + 0x08).value_or("").empty());
        CHECK_EQ(exe.i32(va + 0x0c), e.campaign);
        CHECK_EQ(exe_string_at(exe, va + 0x10).value_or("<ungültig>"), std::string(e.suffix));
        CHECK_EQ(exe_string_at(exe, va + 0x14).value_or("<ungültig>"), std::string(e.world));
        CHECK_EQ(exe.i32(va + 0xac), e.bughole_workers);
        CHECK_EQ(exe.i32(va + 0xb0), e.bughole_centrebugs);
        CHECK_EQ(exe.i32(va + 0xb4), e.unknown_b4);
        CHECK_EQ(exe.i32(va + 0xb8), e.timer_b8_ms);
        CHECK_EQ(exe.i32(va + 0xbc), e.timer_bc_ms);
        CHECK_EQ(exe.i32(va + 0xc0), e.total_bugs);
        CHECK_EQ(exe.i32(va + 0xc4), e.unknown_c4);
        CHECK_EQ(exe.u32(va + 0x24), e.level_colour);
        CHECK_EQ(exe.f32(va + 0x58), e.view_distance);
        CHECK_EQ(exe.i32(va + 0x9c), e.air_strikes);
        CHECK_EQ(exe.i32(va + 0x98), e.medevacs);
        CHECK_EQ(exe.i32(va + 0x18), game::kMedevacVoiceGroup);
    }
    // Hinter ENDGAME beginnen bei 0x597800 die Zeichenketten der Tabelle (Weltname von ENDGAME): Grund für die
    // ABWEICHUNG in next_level.
    CHECK_EQ(entry_va(mission::kLevelCount), 0x597800u);
    CHECK_EQ(exe.u32(entry_va(24) + 0x14), 0x597800u);
}

TEST("mission: Vergleichsregel der Namenssuche (0x4f0380, __strcmpi 0x54e130)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    // mov esi, 0x59647c (Name von Eintrag 0)
    CHECK(exe_bytes_are(exe, 0x4f0389, {0xbe, 0x7c, 0x64, 0x59, 0x00}));
    // call rel32 nach 0x54e130
    REQUIRE(exe_bytes_are(exe, 0x4f0392, {0xe8}));
    CHECK_EQ(0x4f0397u + exe.u32(0x4f0393), 0x54e130u);
    // add esi, 0xc8 ; inc edi ; cmp esi, 0x597804 (25 Einträge)
    CHECK(exe_bytes_are(exe, 0x4f039e, {0x81, 0xc6, 0xc8, 0x00, 0x00, 0x00, 0x47, 0x81, 0xfe, 0x04, 0x78, 0x59, 0x00}));
    // __strcmpi: C-Locale ([0x5caa40 + 8] == 0) faltet nur A..Z: sub al,'A'; cmp al,26; sbb cl,cl; and cl,0x20;
    // add al,cl; add al,'A' (gleich files::iequals).
    CHECK(exe_bytes_are(exe, 0x54e13c, {0x8d, 0x05, 0x40, 0xaa, 0x5c, 0x00, 0x83, 0x78, 0x08, 0x00}));
    CHECK(exe_bytes_are(exe, 0x54e15a, {0x2c, 0x41, 0x3c, 0x1a, 0x1a, 0xc9, 0x80, 0xe1, 0x20, 0x02, 0xc1, 0x04, 0x41}));
}

TEST("mission: Levelnamen der Trainingsknöpfe gleich der Exe (0x58bf4c, 0x4af398)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    // entry_22_message_52abf0 bei 0x52b06f: mov edi, [ecx*4 + 0x58bf4c]
    CHECK(exe_bytes_are(exe, 0x52b06f, {0x8b, 0x3c, 0x8d, 0x4c, 0xbf, 0x58, 0x00}));
    // platoon_new_preset_4af160: cmp eax, 3 ; ja ; jmp [eax*4 + 0x4af398]
    CHECK(exe_bytes_are(exe, 0x4af170, {0x83, 0xf8, 0x03, 0x77}));
    CHECK(exe_bytes_are(exe, 0x4af175, {0xff, 0x24, 0x85, 0x98, 0xf3, 0x4a, 0x00}));
    const auto t = mission::level_table();
    const auto tr = mission::training_levels();
    for (int k = 0; k < mission::kTrainingLevelCount; ++k) {
        const uint32_t id = 0x93u + static_cast<uint32_t>(k);  // TR_1 .. TR_4
        const uint32_t preset = exe.u32(0x58bf4c + id * 4);
        REQUIRE(preset <= 3);
        const uint32_t target = exe.u32(0x4af398 + preset * 4);
        REQUIRE(exe_bytes_are(exe, target, {0xa1}));  // mov eax, [slot]
        const uint32_t slot = exe.u32(target + 1);
        // slot ist das Namensfeld (+0x04) eines Eintrags der Leveltabelle.
        REQUIRE(slot >= kTable + 4);
        REQUIRE((slot - kTable - 4) % kEntrySize == 0);
        const int index = static_cast<int>((slot - kTable - 4) / kEntrySize);
        REQUIRE(index < mission::kLevelCount);
        CHECK_EQ(index, mission::level_index(t, tr[static_cast<size_t>(k)]));
        CHECK_EQ(exe.cstring(exe.u32(slot)), std::string(tr[static_cast<size_t>(k)]));
    }
}

TEST("mission: title_line gleich dem Titel der Exe (Locale/LocaleData.eng)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    const files::FileSystem fs(dir);
    const auto locale = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(locale.ok());
    const auto t = mission::level_table();
    int set = 0;
    for (int i = 0; i < mission::kLevelCount; ++i) {
        const auto& e = t[static_cast<size_t>(i)];
        const auto title = exe_string_at(exe, entry_va(i) + 0x08);
        REQUIRE(title.has_value());
        REQUIRE(!title->empty());
        // Erste Zeile mit genau diesem Text, -1 ohne Treffer.
        int first = -1;
        for (int n = 0; n < game_data::LocaleTable::kLineCount && first < 0; ++n)
            if (locale->line(n) == *title) first = n;
        if (first != e.title_line)
            test::fail(__FILE__, __LINE__,
                       "title_line von " + std::string(e.name) + ": " + std::to_string(e.title_line) +
                           ", erste passende Zeile " + std::to_string(first));
        if (e.title_line >= 0) ++set;
    }
    CHECK_EQ(set, 2);  // nur C1M1A und C1M1D
}

TEST("mission: jeder Level hat seinen Ordner unter missions/") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    for (const auto& e : mission::level_table()) {
        const std::string m = "missions/" + std::string(e.name);
        if (!fs.is_dir(m)) test::fail(__FILE__, __LINE__, "Ordner fehlt: " + m);
        CHECK(fs.exists(m + "/bstarnetwork.txt"));
        CHECK(fs.exists(m + "/missiontext.eng"));
    }
}
