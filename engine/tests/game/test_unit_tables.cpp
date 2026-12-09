// Tests für die Exe-Tabellen game/units/loadout_table und game/units/rank_table (Entscheidung 13.1,
// docs/engine/architektur.md 15): Suchfunktionen mit festen Zahlen und ein Datentest, der jeden Eintrag mit der
// StarshipTroopers.exe der Installation (Nvidia-Stand) vergleicht.
#include "test.h"

#include "exe_image.h"
#include "game/units/loadout_table.h"
#include "game/units/rank_table.h"

#include <string>

using namespace restta::game::units;

namespace {

constexpr uint32_t kSuitAddr = 0x56cffc;
constexpr uint32_t kCarryAddr = 0x56d288;
constexpr uint32_t kUpgradeAddr = 0x56d318;
constexpr uint32_t kLevelAddr = 0x56ccb8;
constexpr uint32_t kRankLimitAddr = 0x56cfd8;

}  // namespace

TEST("game: Stufentabelle, Stufe zur Erfahrung wie 0x4ae580") {
    CHECK_EQ(level_for_experience(0).level, 1);
    CHECK_EQ(level_for_experience(99).level, 1);
    CHECK_EQ(level_for_experience(100).level, 2);
    CHECK_EQ(level_for_experience(799).level, 6);
    CHECK_EQ(level_for_experience(800).level, 7);
    CHECK_EQ(level_for_experience(800).rank, 1);
    CHECK_EQ(level_for_experience(6000).level, 20);
    CHECK_EQ(level_for_experience(1038999).level, 49);
    CHECK_EQ(level_for_experience(1039000).level, 50);
    CHECK_EQ(level_for_experience(2000000000).level, 50);
    CHECK_EQ(level_for_experience(-5).level, 1);  // ABWEICHUNG: Original liest vor der Tabelle
    // Tabelle aufsteigend, Stufen 1..50 fortlaufend, Ränge nicht fallend.
    for (int i = 0; i < kLevelCount; ++i) {
        const LevelEntry& e = level_table()[static_cast<size_t>(i)];
        CHECK_EQ(e.level, i + 1);
        if (i > 0) {
            CHECK(e.xp_threshold > level_table()[static_cast<size_t>(i - 1)].xp_threshold);
            CHECK(e.rank >= level_table()[static_cast<size_t>(i - 1)].rank);
        }
    }
}

TEST("game: Stufentabelle, erste Stufe eines Rangs wie 0x4ae5d0") {
    CHECK_EQ(first_level_of_rank(0).level, 1);
    CHECK_EQ(first_level_of_rank(1).level, 7);
    CHECK_EQ(first_level_of_rank(1).xp_threshold, 800);
    CHECK_EQ(first_level_of_rank(2).level, 10);
    CHECK_EQ(first_level_of_rank(8).level, 45);
    CHECK_EQ(first_level_of_rank(9).level, 45);  // ABWEICHUNG: geklemmt
    CHECK_EQ(first_level_of_rank(-1).level, 1);
    CHECK_EQ(rank_limit(0), 57);
    CHECK_EQ(rank_limit(1), 6);
    CHECK_EQ(rank_limit(8), 0);
    CHECK_EQ(rank_limit(9), 0);
    CHECK_EQ(rank_locale_line(0), 424);
    CHECK_EQ(rank_locale_line(8), 432);
}

TEST("game: Aufrüstungen, Suche nach Grund- und aufgerüstetem Typ wie 0x4b17a0") {
    const UpgradeEntry* e = find_upgrade(156);
    REQUIRE(e != nullptr);
    CHECK_EQ(e->upgraded, TypeId{157});
    CHECK_EQ(e->cost, 55);
    CHECK(find_upgrade(157) == e);
    CHECK(find_upgrade(209) == &upgrade_table()[13]);
    CHECK(find_upgrade(122) == nullptr);
    CHECK(find_upgrade(kNoType) == nullptr);
    CHECK_EQ(carry_row(CarryRowId::Specialist).max_slots, 2);
    CHECK_EQ(carry_row(CarryRowId::SuitClass0).second_weapon_same, 1);
}

TEST("game: Exe-Tabellen Tragfähigkeit und Aufrüstungen gleich der Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    int compared = 0;
    for (int r = 0; r < kCarryRowCount; ++r) {
        const CarryRow& row = carry_rows()[static_cast<size_t>(r)];
        const uint32_t a = kCarryAddr + static_cast<uint32_t>(r) * 24;
        REQUIRE(exe.bytes(a, 24).size() == 24);
        CHECK_EQ(exe.i32(a), row.max_slots);
        for (int b = 0; b < kHardpointBits; ++b)
            CHECK_EQ(exe.i32(a + 4 + static_cast<uint32_t>(b) * 4), row.slots[static_cast<size_t>(b)]);
        CHECK_EQ(exe.i32(a + 20), row.second_weapon_same);
        ++compared;
    }
    // Zeile 5 endet genau vor den Aufrüstungen.
    CHECK_EQ(kCarryAddr + kCarryRowCount * 24, kUpgradeAddr);
    for (int i = 0; i < kUpgradeCount; ++i) {
        const UpgradeEntry& e = upgrade_table()[static_cast<size_t>(i)];
        const uint32_t a = kUpgradeAddr + static_cast<uint32_t>(i) * 12;
        CHECK_EQ(exe.i32(a), static_cast<int32_t>(e.base));
        CHECK_EQ(exe.i32(a + 4), static_cast<int32_t>(e.upgraded));
        CHECK_EQ(exe.i32(a + 8), e.cost);
        ++compared;
    }
    CHECK_EQ(compared, kCarryRowCount + kUpgradeCount);
}

TEST("game: Exe-Tabelle der Anzüge je Rang gleich der Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    for (int r = 0; r < kSuitRankCount; ++r)
        for (int i = 0; i < kSuitRowLength; ++i) {
            const uint32_t a = kSuitAddr + static_cast<uint32_t>(r * kSuitRowLength + i) * 4;
            CHECK_EQ(exe.i32(a), suit_row(r)[static_cast<size_t>(i)]);
        }
    // Danach 4 Byte Null (Füllung vor der Tragfähigkeit).
    CHECK_EQ(kSuitAddr + kSuitRankCount * kSuitRowLength * 4 + 4, kCarryAddr);
    CHECK_EQ(exe.i32(kCarryAddr - 4), 0);
    CHECK_EQ(suit_row(-1)[0], -1);
    CHECK_EQ(suit_row(9)[0], -1);
}

TEST("game: Exe-Tabellen Stufen und Höchstzahl je Rang gleich der Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    for (int i = 0; i < kLevelCount; ++i) {
        const LevelEntry& e = level_table()[static_cast<size_t>(i)];
        const uint32_t a = kLevelAddr + static_cast<uint32_t>(i) * 16;
        REQUIRE(exe.bytes(a, 16).size() == 16);
        CHECK_EQ(exe.i32(a), e.level);
        CHECK_EQ(exe.i32(a + 4), e.xp_threshold);
        CHECK_EQ(exe.i32(a + 8), e.unknown_08);
        CHECK_EQ(exe.i32(a + 12), e.rank);
    }
    // Die Höchstzahlen folgen direkt auf die Stufentabelle (Grenze 0x56cfdc in 0x4ae580).
    CHECK_EQ(kLevelAddr + kLevelCount * 16, kRankLimitAddr);
    for (int r = 0; r < kRankCount; ++r)
        CHECK_EQ(exe.i32(kRankLimitAddr + static_cast<uint32_t>(r) * 4), rank_limits()[static_cast<size_t>(r)]);
}
