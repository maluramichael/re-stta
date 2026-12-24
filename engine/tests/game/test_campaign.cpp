// Tests für game/campaign (Nachbesprechung und Fortschreiben des Zugs, Belege im Kopf von game/campaign.h).
// Ohne Spieldaten: Züge von Hand gebaut, Ergebnisse von Hand gerechnet. Mit RESTTA_DATA: Tabelle 0x56d3c0, die
// Levelnamen der Sonderregeln und die Namenstabellen der Rekruten gegen die Nvidia-Exe (test::ExeImage; die Namen
// selbst bleiben im Test und kommen nicht ins Repo).
#include "test.h"

#include "campaign_test_support.h"

#include "core/files.h"
#include "core/random.h"
#include "exe_image.h"
#include "game/campaign.h"
#include "game/units/loadout.h"
#include "game/units/platoon_presets.h"
#include "game/units/preset_table.h"
#include "game/units/promote_table.h"
#include "game/units/rank_table.h"
#include "game/units/soldier.h"
#include "game/units/type_catalog.h"
#include "game_data/mission_interface.h"
#include "game_data/platoon_file.h"
#include "mission/level_table.h"
#include "ui/frontend/frontend_table.h"

#include <cstdio>
#include <ctime>
#include <optional>
#include <string>
#include <vector>

using namespace restta;
namespace u = restta::game::units;
using restta::game::CampaignResult;
using restta::game::CampaignTables;
using restta::game::InstalledCampaign;

namespace {

// Tabellen ohne Spieldateien: Attributzeilen leer, Beförderung mit erfundenen Zuwächsen, Typkatalog der Exe-Tabelle.
struct Tables {
    u::AttrTable attr;
    u::PromoteTable promote;
    u::LoadoutCatalog catalog = u::loadout_catalog(u::type_table());
    u::TypeCatalog types{u::type_table()};
    std::vector<std::string> asked;  // Namen, die die Quelle geliefert hat

    Tables() {
        promote.rows[1] = {10, 10, 10, 10, 0, 10, 0};
        promote.rows[2] = {1, 2, 3, 4, 5, 6, 7};
    }
    CampaignTables view() {
        return CampaignTables{
            attr, promote, catalog, types, [this](bool female, int first, int last) -> std::optional<std::string> {
                std::string n = std::string(female ? "F" : "M") + std::to_string(first) + "_" + std::to_string(last);
                asked.push_back(n);
                return n;
            }};
    }
};

struct SoldierSpec {
    std::string_view name;
    int rank;
    int exp;
    int kills;
    int missions;
};

u::Soldier soldier(const SoldierSpec& spec) {
    u::Soldier s;
    s.name = std::string(spec.name);
    s.rank = spec.rank;
    s.experience = spec.exp;
    s.level = u::level_for_experience(spec.exp).level;
    s.kills = spec.kills;
    s.missions = spec.missions;
    s.stats = {10, 20, 30, 100, 5, 6, 7};
    return s;
}

// Zug mit Soldaten auf den angegebenen Plätzen (Kopf wie ein neuer Kampagnenzug).
game_data::PlatoonFile platoon(const Tables& t, const std::vector<std::pair<int, u::Soldier>>& soldiers,
                               std::string_view level, int up = 5) {
    game_data::PlatoonFile p;
    p.save_name = "Test";
    p.lieutenant = "Rico";
    p.platoon_name = "Alpha";
    p.current_level = std::string(level);
    p.upgrade_points = up;
    for (const auto& [slot, s] : soldiers) p.units[static_cast<size_t>(slot)] = u::to_saved(s, t.types);
    return p;
}

const game_data::SavedUnit& at(const game_data::PlatoonFile& p, int slot) {
    REQUIRE(p.units[static_cast<size_t>(slot)].has_value());
    return *p.units[static_cast<size_t>(slot)];
}

int count(const game_data::PlatoonFile& p, int first, int n) {
    int c = 0;
    for (int i = first; i < first + n; ++i) c += p.units[static_cast<size_t>(i)] ? 1 : 0;
    return c;
}

// Ints der Unit-Zeile: rank, kills, experience, missions, face (soldier.h).
constexpr size_t kRank = 0, kKills = 1, kExp = 2, kMissions = 3;
constexpr size_t kStr = 0, kAcc = 1, kRange = 2, kHp = 3;

}  // namespace

TEST("game: Kampagne Punkte nach Tötungen (Tabelle 0x56d3c0)") {
    CHECK_EQ(game::kill_bonus(0), 1);
    CHECK_EQ(game::kill_bonus(9), 1);
    CHECK_EQ(game::kill_bonus(10), 2);
    CHECK_EQ(game::kill_bonus(49), 5);
    CHECK_EQ(game::kill_bonus(50), 7);
    CHECK_EQ(game::kill_bonus(90), 15);
    CHECK_EQ(game::kill_bonus(1000000), 15);
    CHECK_EQ(game::kill_bonus(1000001), 0);  // über der letzten Höchstzahl: nichts
    CHECK_EQ(game::kill_bonus(-5), 1);       // Vergleich mit Vorzeichen (jle)
}

TEST("game: Kampagne Nachschub nach dem Level (0x51fa36, ORIGINAL ohne 3)") {
    CHECK_EQ(game::recruits_after("c1m2"), 0);
    CHECK_EQ(game::recruits_after("C1M2"), 0);
    CHECK_EQ(game::recruits_after("c3m7"), 0);
    CHECK_EQ(game::recruits_after("C1M3"), 6);
    // ORIGINAL: c1m7 und c2m7 bekommen wie alle anderen 6 (der Zweig mit 3 ist unerreichbar).
    CHECK_EQ(game::recruits_after("c1m7"), 6);
    CHECK_EQ(game::recruits_after("c2m7"), 6);
    CHECK_EQ(game::recruits_after("ENDGAME"), 6);
}

// Fall 1 (von Hand gerechnet wie K P6): Sieg in C1M2 ohne Verluste, drei Soldaten auf 36, 37, 38.
//   Anteil 3/3 * 10 = 10; Tötungen 5 + 3 + 2 = 10 -> 2 Punkte; Wanzenlöcher 1 -> 2; Summe 14; UP 5 + 14 = 19.
//   Erfahrung je Soldat +100 (0 -> 100: Stufe 1 -> 2, HP + 2), Einsätze + 1, Tötungen dazu. Kein Nachschub nach C1M2.
TEST("game: Kampagne Sieg C1M2 -> C1M3 mit Punkten, ohne Nachschub") {
    Tables t;
    const game_data::PlatoonFile p = platoon(t,
                                             {{36, soldier({"A", 0, 0, 0, 0})},
                                              {37, soldier({"B", 0, 0, 1, 2})},
                                              {38, soldier({"C", 0, 0, 0, 0})},
                                              {0, soldier({"R", 0, 0, 0, 0})}},
                                             "c1m2");
    CampaignResult r;
    r.level = "c1m2";
    r.won = true;
    r.stats[0].kills = 5;
    r.stats[0].bugholes = 1;
    r.stats[1].kills = 3;
    r.stats[1].experience = 5;  // aus dem Einsatz, zusätzlich zu den 100 je Einsatz
    r.stats[2].kills = 2;
    MsvcRand rng(1);
    const game::Debriefing d = game::begin_debriefing(p, r, {t.view(), rng});
    CHECK_EQ(d.score, 14);
    CHECK_EQ(d.kills_total, 10);
    CHECK(d.points_awarded);
    CHECK_EQ(d.after.upgrade_points, 19);
    CHECK_EQ(d.recruits, 0);
    CHECK_EQ(d.fallen, 0);
    CHECK_EQ(d.stats[0].experience, 100);
    const game_data::SavedUnit& b = at(d.after, 37);
    CHECK_EQ(b.ints_a[kExp], 105);
    CHECK_EQ(b.ints_a[kKills], 1 + 3);
    CHECK_EQ(b.ints_a[kMissions], 3);
    CHECK_EQ(b.ints_a[kRank], 0);
    CHECK_EQ(b.values[kHp], 102.0f);
    // Reserve bleibt unberührt.
    CHECK_EQ(at(d.after, 0).ints_a[kExp], 0);
    const game_data::PlatoonFile next = game::finish_debriefing(d.after, "C1M3", t.view());
    CHECK_EQ(next.current_level, std::string("C1M3"));
    CHECK_EQ(next.upgrade_points, 19);
    CHECK_EQ(count(next, 36, 21), 3);
    // Zusammen über advance_campaign gleich.
    MsvcRand rng2(1);
    CHECK(game::advance_campaign(p, r, "C1M3", {t.view(), rng2}) == next);
}

// Fall 2: Sieg in C1M3, Soldat C (38) gefallen.
//   Anteil 2/3 * 10 = 6,67 -> 6; Tötungen nur der Überlebenden 5 + 3 = 8 -> 1 Punkt; Summe 7; UP 0 + 7 = 7.
//   C fällt weg (Flag 2 ohne 8), Auszeichnung 0 für C1M3 an A und B, 6 Rekruten auf den Reserveplätzen 1 bis 6.
TEST("game: Kampagne Tote fallen weg, Auszeichnung C1M3, sechs Rekruten") {
    Tables t;
    const game_data::PlatoonFile p = platoon(t,
                                             {{36, soldier({"A", 0, 0, 0, 0})},
                                              {37, soldier({"B", 0, 0, 0, 0})},
                                              {38, soldier({"C", 0, 0, 0, 0})},
                                              {0, soldier({"R", 0, 0, 0, 0})}},
                                             "C1M3", 0);
    CampaignResult r;
    r.level = "C1M3";
    r.won = true;
    r.dead[2] = true;
    r.stats[0].kills = 5;
    r.stats[1].kills = 3;
    r.stats[2].kills = 30;  // zählt nicht: Platz nachher leer
    MsvcRand rng(7);
    const game::Debriefing d = game::begin_debriefing(p, r, {t.view(), rng});
    CHECK_EQ(d.fallen, 1);
    CHECK_EQ(d.score, 7);
    CHECK_EQ(d.after.upgrade_points, 7);
    CHECK((at(d.before, 38).flags & u::kSoldierDead) != 0u);  // so schreibt der Einsatz den Zug
    CHECK(!d.after.units[38].has_value());
    CHECK_EQ(at(d.after, 36).ints_b[0], 1);
    CHECK_EQ(at(d.after, 37).ints_b[0], 1);
    CHECK_EQ(at(d.after, 0).ints_b[0], 0);  // Reserve war nicht im Einsatz
    CHECK_EQ(d.recruits, 6);
    CHECK_EQ(count(d.after, 0, 36), 7);
    for (int i = 1; i <= 6; ++i) {
        const game_data::SavedUnit& rec = at(d.after, i);
        CHECK_EQ(rec.ints_a[kRank], 0);
        CHECK(rec.name[0] == 'M' || rec.name[0] == 'F');  // Name aus der Quelle
        CHECK_EQ(rec.flags, 0u);
    }
    CHECK_EQ(t.asked.size(), size_t{6});
    // Rekruten ohne Namensquelle: Vorgabe "Name" und je eine Diagnose.
    Tables t2;
    CampaignTables v = t2.view();
    v.names = nullptr;
    MsvcRand rng2(7);
    Diagnostics diag;
    const game::Debriefing d2 = game::begin_debriefing(p, r, {v, rng2, &diag});
    CHECK_EQ(at(d2.after, 1).name, std::string(u::kDefaultSoldierName));
    int no_name = 0;
    for (const Diagnostic& x : diag) no_name += x.code == game::kCampaignDiagNoName ? 1 : 0;
    CHECK_EQ(no_name, 6);
    // Gleiche Saat, gleiche Gesichter und Werte (die Namen ausgenommen).
    for (int i = 1; i <= 6; ++i) {
        CHECK_EQ(at(d2.after, i).ints_a[4], at(d.after, i).ints_a[4]);
        CHECK(at(d2.after, i).values == at(d.after, i).values);
    }
}

// Fall 3: Wiederholung, Beförderung, Rangsperre, Zuwächse.
//   Soldat P: Erfahrung 700, Rang 0 -> 800 (Stufe 6 -> 7, Rang 1): HP + 2, Rang 1 mit Zuwachs Zeile 1, Anzug abgelegt.
//   Soldat K: 18 Tötungen + 5 = 23 > 20: STR * 1,2; Einsätze 10 + 1 = 11 > 10: ACC, HP, RANGE * 1,2.
//   Wiederholung 2: keine Punkte (UP bleibt 3).
TEST("game: Kampagne Beförderung, Rangsperre, Zuwächse, keine Punkte nach Wiederholung") {
    Tables t;
    u::Soldier pr = soldier({"P", 0, 700, 0, 0});
    pr.suit = 1;  // Anzug wird bei der Beförderung abgelegt
    u::Soldier kk = soldier({"K", 0, 0, 18, 10});
    const game_data::PlatoonFile p = platoon(t, {{36, pr}, {37, kk}}, "C1M4", 3);
    CampaignResult r;
    r.level = "C1M4";
    r.won = true;
    r.retries = 2;
    r.stats[1].kills = 5;
    MsvcRand rng(3);
    const game::Debriefing d = game::begin_debriefing(p, r, {t.view(), rng});
    CHECK(!d.points_awarded);
    CHECK_EQ(d.after.upgrade_points, 3);
    const game_data::SavedUnit& a = at(d.after, 36);
    CHECK_EQ(a.ints_a[kExp], 800);
    CHECK_EQ(a.ints_a[kRank], 1);
    CHECK_EQ(a.values[kStr], 10.0f + 10.0f);
    CHECK_EQ(a.values[kHp], 100.0f + 2.0f + 10.0f);
    CHECK_EQ(a.type_names[1], std::string(game_data::kNoTypeName));
    const game_data::SavedUnit& k = at(d.after, 37);
    CHECK_EQ(k.ints_a[kKills], 23);
    CHECK_EQ(k.ints_a[kMissions], 11);
    CHECK_EQ(k.values[kStr], 10.0f * 1.2f);
    CHECK_EQ(k.values[kAcc], 20.0f * 1.2f);
    CHECK_EQ(k.values[kRange], 30.0f * 1.2f);
    CHECK_EQ(k.values[kHp], 102.0f * 1.2f);  // erst + 2 (Stufe 1 -> 2), dann * 1,2
    CHECK_EQ(k.ints_b[3], 1);
    CHECK_EQ(k.ints_b[4], 1);

    // Rangsperre: sechs Soldaten mit Rang 1 im Zug (Höchstzahl 0x56cfd8[1] = 6), P bleibt Rang 0.
    CHECK_EQ(u::rank_limit(1), 6);
    std::vector<std::pair<int, u::Soldier>> full = {{36, soldier({"P", 0, 700, 0, 0})}};
    for (int i = 0; i < 6; ++i) full.push_back({i, soldier({"V", 1, 900, 0, 0})});
    const game_data::PlatoonFile p2 = platoon(t, full, "C1M4");
    CampaignResult r2;
    r2.level = "C1M4";
    r2.won = true;
    MsvcRand rng2(3);
    const game::Debriefing d2 = game::begin_debriefing(p2, r2, {t.view(), rng2});
    CHECK_EQ(at(d2.after, 36).ints_a[kRank], 0);
    CHECK_EQ(at(d2.after, 36).ints_a[kExp], 800);
}

// Medals 5 and 6 come from the mission scripts and go to the soldier 0x4affd0 picks (highest rank up to 6, reserve
// included); medal 7 goes to a soldier the medevac boat fetched.
TEST("game: Kampagne Orden 5 bis 7 aus dem Einsatz") {
    Tables t;
    const game_data::PlatoonFile p = platoon(
        t, {{36, soldier({"A", 1, 0, 0, 0})}, {37, soldier({"B", 0, 0, 0, 0})}, {0, soldier({"R", 2, 0, 0, 0})}},
        "C2M2");
    CampaignResult r;
    r.level = "C2M2";
    r.won = true;
    r.platoon_medals = (1u << 5) | (1u << 6);
    r.dead[1] = true;
    r.evacuated[1] = true;
    MsvcRand rng(3);
    const game::Debriefing d = game::begin_debriefing(p, r, {t.view(), rng});
    const game_data::SavedUnit& reserve = at(d.after, 0);
    CHECK_EQ(reserve.ints_b[5], 2);  // Reserve: apply_mission only touches the strike team, the mark waits
    CHECK_EQ(at(d.after, 37).ints_b[7], 1);
    CHECK_EQ(at(d.after, 36).ints_b[5], 0);

    // The best soldier in the strike team gets both at once, medal 6 with the health bonus.
    const game_data::PlatoonFile p2 =
        platoon(t, {{36, soldier({"A", 1, 0, 0, 0})}, {37, soldier({"B", 0, 0, 0, 0})}}, "C2M2");
    r.dead[1] = false;
    r.evacuated[1] = false;
    const game::Debriefing d2 = game::begin_debriefing(p2, r, {t.view(), rng});
    CHECK_EQ(at(d2.after, 36).ints_b[5], 1);
    CHECK_EQ(at(d2.after, 36).ints_b[6], 1);
    CHECK_EQ(at(d2.after, 36).values[kHp], (100.0f + 2.0f) * 1.2f);
    CHECK_EQ(at(d2.after, 37).ints_b[5], 0);
}

TEST("game: Kampagne Niederlage bleibt im Level, ENDGAME am Ende") {
    Tables t;
    const game_data::PlatoonFile p = platoon(t, {{36, soldier({"A", 0, 0, 0, 0})}}, "C1M5");
    CampaignResult r;
    r.level = "C1M5";
    r.won = false;
    r.dead[0] = true;
    MsvcRand rng(1);
    CHECK(game::advance_campaign(p, r, "C1M6", {t.view(), rng}) == p);
    CHECK_EQ(rng.state(), 1u);  // nichts gezogen
    // ENDGAME: der Aufrufer findet keinen nächsten Level (mission::next_level), der Level bleibt.
    const game_data::PlatoonFile e = platoon(t, {{36, soldier({"A", 0, 0, 0, 0})}}, "ENDGAME");
    CampaignResult w;
    w.level = "ENDGAME";
    w.won = true;
    const game_data::PlatoonFile after = game::advance_campaign(e, w, "", {t.view(), rng});
    CHECK_EQ(after.current_level, std::string("ENDGAME"));
}

TEST("game: Kampagne Punkte ohne Soldaten vorher (ABWEICHUNG statt Division durch 0)") {
    const u::PlatoonSoldiers none;
    const game::StrikeStats stats{};
    Diagnostics diag;
    CHECK_EQ(game::score_rating(none, none, stats, &diag).points, 1);  // nur kill_bonus(0)
    REQUIRE(diag.size() == 1);
    CHECK_EQ(diag[0].code, std::string(game::kCampaignDiagNoStart));
}

TEST("game: Kampagne Truppführer zählen nicht im Anteil (count_slots_4b0590)") {
    u::PlatoonSoldiers before, after;
    before[36] = soldier({"A", 0, 0, 0, 0});
    before[37] = soldier({"B", 0, 0, 0, 0});
    before[54] = soldier({"L", 0, 0, 0, 0});
    after[36] = before[36];
    after[54] = before[54];
    game::StrikeStats stats{};
    stats[18].kills = 12;  // Platz 54 zählt bei den Tötungen
    stats[18].bugholes = 2;
    CHECK_EQ(game::count_strike_rank_slots(before), 2);
    const game::ScoreRating rating = game::score_rating(before, after, stats);
    CHECK_EQ(rating.points, 5 + 2 + 4);  // 1/2 * 10, kill_bonus(12), 2 * 2
    CHECK_EQ(rating.kills, 12);
}

TEST("game: Kampagne Bester an den Gruppenanfang, Reihe 36 bleibt (ORIGINAL 0x4b0850)") {
    u::PlatoonSoldiers s;
    s[0] = soldier({"low", 0, 10, 0, 0});
    s[3] = soldier({"high", 2, 0, 0, 0});
    s[36] = soldier({"r1a", 0, 0, 0, 0});
    s[40] = soldier({"r1b", 5, 0, 0, 0});  // Reihe 1: bleibt hinten
    s[42] = soldier({"r2a", 1, 100, 0, 0});
    s[43] = soldier({"r2b", 1, 200, 0, 0});  // mehr Erfahrung
    s[48] = soldier({"r3a", 1, 100, 3, 0});
    s[49] = soldier({"r3b", 1, 100, 3, 0});  // Gleichstand: der erste bleibt
    s[49]->stats[3] = 100.0f;
    s[6] = soldier({"dead", 8, 0, 0, 0});
    s[6]->flags = u::kSoldierDead;
    s[7] = soldier({"alive", 0, 0, 0, 0});
    game::swap_best(s);
    CHECK_EQ(s[0]->name, std::string("high"));
    CHECK_EQ(s[3]->name, std::string("low"));
    CHECK_EQ(s[36]->name, std::string("r1a"));
    CHECK_EQ(s[40]->name, std::string("r1b"));
    CHECK_EQ(s[42]->name, std::string("r2b"));
    CHECK_EQ(s[48]->name, std::string("r3a"));
    CHECK_EQ(s[6]->name, std::string("alive"));  // Tote sind immer schlechter
    // lesser_soldier: bei Gleichstand der erste, kleinere HP verliert.
    u::Soldier a = soldier({"a", 1, 1, 1, 0}), b = soldier({"b", 1, 1, 1, 0});
    CHECK_EQ(&game::lesser_soldier(a, b), &a);
    b.stats[3] = 50.0f;
    CHECK_EQ(&game::lesser_soldier(a, b), &b);
}

TEST("game: Kampagne Nachschub bis 24 Reserveplätze (0x4b0350)") {
    Tables t;
    u::PlatoonSoldiers s;
    for (int i = 0; i < 23; ++i) s[static_cast<size_t>(i)] = soldier({"R", 0, 0, 0, 0});
    MsvcRand rng(5);
    // 23 belegt: zwei Rekruten (23 und 24 <= 24), dann über der Grenze Schluss.
    CHECK_EQ(game::add_recruits(s, 6, u::PlatoonUpgrades{}, {t.view(), rng}), 2);
    CHECK(s[23].has_value());
    CHECK(s[24].has_value());
    CHECK(!s[25].has_value());
    for (int i = 23; i <= 24; ++i) {
        const u::Soldier& r = *s[static_cast<size_t>(i)];
        CHECK(r.base == u::kDefaultSoldierType || r.base == u::kDefaultSoldierTypeFem);
        CHECK_EQ(r.base == u::kDefaultSoldierTypeFem, r.face >= 84);
    }
}

TEST("game: Kampagne Tabellen und Namen gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("keine Nvidia-Exe");
    const auto table = game::kill_bonus_table();
    REQUIRE(table.size() == static_cast<size_t>(game::kKillBonusCount));
    for (size_t i = 0; i < table.size(); ++i) {
        CHECK_EQ(exe.i32(game::kKillBonusTableVa + static_cast<uint32_t>(i) * 8), table[i].max_kills);
        CHECK_EQ(exe.i32(game::kKillBonusTableVa + static_cast<uint32_t>(i) * 8 + 4), table[i].points);
    }
    // 0x56d400 ist das Ende der Tabelle (cmp ecx, 0x56d400 in score_rating_4b18f0).
    CHECK_EQ(game::kKillBonusTableVa + static_cast<uint32_t>(game::kKillBonusCount) * 8, 0x56d400u);
    // Levelnamen der Sonderregeln.
    CHECK_EQ(exe.cstring(0x56d458), std::string("c1m2"));
    CHECK_EQ(exe.cstring(0x58b214), std::string("c3m7"));
    CHECK_EQ(exe.cstring(0x58b20c), std::string("c1m7"));
    CHECK_EQ(exe.cstring(0x58b204), std::string("c2m7"));
    CHECK_EQ(exe.cstring(0x58b2d8), std::string("c1m3"));
    CHECK_EQ(exe.cstring(0x58b2d0), std::string("c2m2"));
    CHECK_EQ(exe.cstring(0x58b2c8), std::string("c3m3"));
    CHECK_EQ(exe.f32(0x55c398), game::kBonusFactor);
    // Namenstabellen: jede Zeile ein nicht leerer Text (Zeiger in die Exe); ein Rekrut mit Namen aus der Exe.
    auto name_at = [&](uint32_t table_va, int i) {
        return exe.cstring(exe.u32(table_va + static_cast<uint32_t>(i) * 4));
    };
    for (int i = 0; i < game::kRecruitMaleNames; ++i) {
        CHECK(!name_at(game::kRecruitFirstMaleVa, i).empty());
        CHECK(!name_at(game::kRecruitLastMaleVa, i).empty());
    }
    for (int i = 0; i < game::kRecruitFemaleNames; ++i) {
        CHECK(!name_at(game::kRecruitFirstFemaleVa, i).empty());
        CHECK(!name_at(game::kRecruitLastFemaleVa, i).empty());
    }
    Tables t;
    CampaignTables v = t.view();
    v.names = [&](bool female, int first, int last) -> std::optional<std::string> {
        const uint32_t a = female ? game::kRecruitFirstFemaleVa : game::kRecruitFirstMaleVa;
        const uint32_t b = female ? game::kRecruitLastFemaleVa : game::kRecruitLastMaleVa;
        return name_at(a, first) + " " + name_at(b, last);
    };
    u::PlatoonSoldiers s;
    MsvcRand rng(11);
    REQUIRE(game::add_recruits(s, 1, u::PlatoonUpgrades{}, {v, rng}) == 1);
    CHECK(s[0]->name.find(' ') != std::string::npos);
    CHECK(s[0]->name != std::string(u::kDefaultSoldierName));
}

// Seit Welle 8 (w8-nachbesprechung)

namespace {

// Nachbesprechung von Hand: Platz 36 lebt mit neuer Medaille 0 (Auszeichnung C1M3), Platz 37 fällt (Flag 8), Platz 39
// lebt ohne Medaille.
game::Debriefing tally_debriefing() {
    game::Debriefing d;
    game_data::SavedUnit a;
    a.name = "A";
    game_data::SavedUnit dead = a;
    dead.name = "B";
    dead.flags = u::kSoldierDead | u::kSoldierFlag8;
    game_data::SavedUnit c = a;
    c.name = "C";
    d.before.units[36] = a;
    d.before.units[37] = dead;
    d.before.units[39] = c;
    game_data::SavedUnit a2 = a;
    a2.ints_b[0] = 1;
    d.after.units[36] = a2;
    d.after.units[39] = c;
    d.after.upgrade_points = 12;
    return d;
}

// Takte zu je 1/30 s, bis cond gilt oder n Takte vorbei sind; Rückgabe Zahl der Takte.
template <class F>
int run_until(game::DebriefTally& t, std::vector<int>& fx, int n, F cond) {
    int k = 0;
    while (k < n && !cond()) {
        t.tick(1.0f / 30.0f, &fx);
        ++k;
    }
    return k;
}

}  // namespace

TEST("game: Kampagne Zählung der Nachbesprechung wie 0x51e550 Art 8 und 0x51f6e0") {
    const game::Debriefing d = tally_debriefing();
    game::DebriefTally t;
    t.start(d, "C1M3", 0);
    std::vector<int> fx;
    CHECK_EQ(t.state(), static_cast<int>(game::DebriefTally::kWaiting));
    CHECK_EQ(t.slot(), -1);
    CHECK(t.upgrades());
    CHECK_EQ(t.points_shown(), 12.0f);
    // Zustand 0: 2 s Warten (+0x2e8 > 2.0), also im 61. Takt Soldat 0.
    const int wait = run_until(t, fx, 200, [&] { return t.state() == game::DebriefTally::kSoldiers; });
    CHECK_EQ(wait, 61);
    CHECK_EQ(t.slot(), 0);
    CHECK_EQ(t.step(), static_cast<int>(game::DebriefTally::kCounting));
    // Zählen: Faktor = +0x2ec * 2/3, nach 0,75 s etwa 0,5; Werte abgeschnitten.
    run_until(t, fx, 23, [] { return false; });
    CHECK(t.factor() > 0.45f && t.factor() < 0.55f);
    CHECK_EQ(t.counted(10), static_cast<int>(10.0 * static_cast<double>(t.factor())));
    // Nach 1,5 s Pause 0,5 s, dann die neue Medaille 0 mit Ton 0x3d.
    run_until(t, fx, 200, [&] { return t.step() == game::DebriefTally::kMedal; });
    CHECK_EQ(t.medal(), 0);
    REQUIRE(!fx.empty());
    CHECK_EQ(fx.back(), game::kEffectMedal);
    CHECK(t.medal_announced(0));
    CHECK_EQ(t.medal_colour(0), 0xff323232u);  // min(0 * 255 + 50, 255) = 0x32
    t.tick(0.25f, &fx);
    CHECK_EQ(t.medal_colour(0), 0xff000000u | (113u << 16) | (113u << 8) | 113u);  // 0,25 * 255 + 50 = 113,75
    CHECK_EQ(t.medal_colour(1), game::kMedalGrey);
    CHECK_EQ(t.factor(), 1.0f);
    // Medaille: 0,5 s Einblenden, 3 s Pause, dann Soldat 1 (gefallen, Flag 8: Ton 0x40).
    run_until(t, fx, 400, [&] { return t.slot() == 1; });
    CHECK_EQ(t.slot(), 1);
    CHECK_EQ(fx.back(), game::kEffectFallenFlag8);
    CHECK(t.fallen(1));
    CHECK_EQ(t.factor(), 0.0f);
    CHECK_EQ(t.fallen_overlay(), 3);
    CHECK_EQ(t.medal_colour(0), game::kMedalGrey);  // Gefallene: alle grau
    run_until(t, fx, 10, [] { return false; });
    CHECK(t.fallen_alpha() > 0.3f);
    // Platz 38 ist leer, danach Platz 39 (Index 3), dann Zustand 2.
    run_until(t, fx, 400, [&] { return t.slot() == 3; });
    CHECK_EQ(t.slot(), 3);
    run_until(t, fx, 400, [&] { return t.state() == game::DebriefTally::kUpgrades; });
    CHECK_EQ(t.state(), static_cast<int>(game::DebriefTally::kUpgrades));
    // UP läuft mit 50 je Sekunde auf das Ziel zu.
    t.set_points_target(2);
    t.tick(0.1f);
    CHECK_EQ(t.points_shown(), 7.0f);
    t.tick(1.0f);
    CHECK_EQ(t.points_shown(), 2.0f);
}

TEST("game: Kampagne Escape und Leertaste überspringen die Zählung (ORIGINAL 0x51ea72)") {
    const game::Debriefing d = tally_debriefing();
    game::DebriefTally t;
    t.start(d, "C1M2", 0);
    CHECK(!t.upgrades());  // nach c1m2 keine Aufrüstungen (0x51fd40)
    std::vector<int> fx;
    t.skip(&fx);  // schon im Zustand 0
    CHECK_EQ(t.state(), static_cast<int>(game::DebriefTally::kUpgrades));
    CHECK_EQ(t.slot(), 3);  // letzter Soldat, +0x2f4 bleibt stehen
    // Der Gefallene meldet sich beim Überspringen mit seinem Ton.
    REQUIRE(fx.size() == 1);
    CHECK_EQ(fx[0], game::kEffectFallenFlag8);
    fx.clear();
    t.skip(&fx);  // im Zustand 2 ohne Wirkung
    CHECK(fx.empty());
    CHECK(!game::upgrades_allowed("C3M7", 0));
    CHECK(game::upgrades_allowed("C1M3", 0));
    CHECK(!game::upgrades_allowed("C1M3", 1));
    // Ohne Soldaten geht Zustand 0 direkt in Zustand 2 über.
    game::DebriefTally empty;
    empty.start(game::Debriefing{}, "C1M4", 0);
    for (int i = 0; i < 61; ++i) empty.tick(1.0f / 30.0f);
    CHECK_EQ(empty.state(), static_cast<int>(game::DebriefTally::kUpgrades));
}

TEST("game: Kampagne Aufrüstungen kaufen und zurückgeben (0x51eb9a, 0x4b1880, 0x51fdd0)") {
    constexpr bool kAllowed = true, kForbidden = false;
    const Tables t;
    game_data::PlatoonFile before = platoon(t, {{36, soldier({"A", 0, 0, 0, 0})}}, "C1M3", 100);
    game_data::PlatoonFile after = before;
    const u::UpgradeEntry& e0 = u::upgrade_table()[0];
    CHECK(game::upgrade_row({before, after, kAllowed}, 0, t.types) == game::UpgradeRow::Affordable);
    CHECK(game::upgrade_row({before, after, kForbidden}, 0, t.types) == game::UpgradeRow::Locked);
    REQUIRE(game::toggle_upgrade(after, 0, t.types));
    CHECK_EQ(after.upgrade_points, 100 - e0.cost);
    REQUIRE(after.upgrades.size() == 1);
    CHECK_EQ(after.upgrades[0], std::string(t.types.name_of(e0.base)));
    CHECK(game::upgrade_row({before, after, kAllowed}, 0, t.types) == game::UpgradeRow::Bought);
    // Zweiter Klick: Rückgabe.
    REQUIRE(game::toggle_upgrade(after, 0, t.types));
    CHECK_EQ(after.upgrade_points, 100);
    CHECK(after.upgrades.empty());
    // Zu teuer.
    after.upgrade_points = 0;
    CHECK(game::upgrade_row({before, after, kAllowed}, 0, t.types) == game::UpgradeRow::TooExpensive);
    CHECK(!game::toggle_upgrade(after, 0, t.types));
    // Schon im alten Zug: gesperrt.
    before.upgrades.push_back(std::string(t.types.name_of(e0.base)));
    CHECK(game::upgrade_row({before, after, kAllowed}, 0, t.types) == game::UpgradeRow::Locked);
}

TEST("game: Kampagne Start nach entry_limits_ok_529300 (Pflicht, Technik, Plätze)") {
    Tables t;
    // Erfundene Attributzeilen: 150 Waffe (Gegenstand), 160 Technik (0x20), 122/123 Soldaten (Paar).
    auto row = [&](u::TypeId id, uint32_t flags) {
        t.attr.rows[static_cast<size_t>(id)].id = id;
        t.attr.rows[static_cast<size_t>(id)].flags = flags;
        t.attr.present[static_cast<size_t>(id)] = true;
    };
    row(150, u::kFlagWeapon | u::kFlagPlayerItem);
    row(160, 0x21);
    row(122, 0);
    row(123, 0x2);
    u::PlatoonSoldiers s;
    u::Soldier a = soldier({"A", 0, 0, 0, 0});
    a.base = 122;
    u::Soldier b = a;
    b.base = 123;
    s[36] = a;
    s[37] = b;
    s[54] = a;  // Führer zählen bei Gegenständen nicht, bei Soldaten schon
    game_data::InterfaceTable it{};
    it[150].mandatory = true;
    it[150].mandatory_count = 1;
    game::LaunchCheck c = game::check_launch(s, it, t.attr, {18, 1});
    CHECK(!c.ok);
    REQUIRE(c.missing.size() == 1);
    CHECK_EQ(c.missing[0], 150);
    s[54]->equipment[0] = 150;  // Führerplatz: zählt nicht (count_matching_88_all_5220a0 nur 36..53)
    CHECK(!game::check_launch(s, it, t.attr, {18, 1}).ok);
    s[37]->equipment[1] = 150;
    c = game::check_launch(s, it, t.attr, {18, 1});
    CHECK(c.ok);
    CHECK_EQ(c.strike, 2);
    CHECK_EQ(c.leaders, 1);
    // Soldatentyp als Pflicht: 122 zählt 122 und 123 (count_slots_of_type_4b05d0) über 36..56.
    it[122].mandatory = true;
    it[122].mandatory_count = 3;
    CHECK(game::check_launch(s, it, t.attr, {18, 1}).ok);
    it[122].mandatory_count = 4;
    CHECK(!game::check_launch(s, it, t.attr, {18, 1}).ok);
    it[122].mandatory = false;
    // Technik über der Zahl.
    it[160].tech = true;
    it[160].tech_count = 1;
    s[36]->equipment[2] = 160;
    s[37]->equipment[3] = 160;
    c = game::check_launch(s, it, t.attr, {18, 1});
    CHECK(!c.ok);
    REQUIRE(c.too_many.size() == 1);
    CHECK_EQ(c.too_many[0], 160);
    it[160].tech_count = 2;
    CHECK(game::check_launch(s, it, t.attr, {18, 1}).ok);
    // Plätze über den Grenzen des Levels.
    CHECK(!game::check_launch(s, it, t.attr, {1, 1}).ok);
    CHECK(!game::check_launch(s, it, t.attr, {18, 0}).ok);
}

TEST("game: Kampagne Pflichtausrüstung der Installation (Vorlagen, Spielstände, alle interface.txt)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto attr = u::load_db_attr(fs);
    auto promote = u::load_promote(fs);
    REQUIRE(attr.ok());
    REQUIRE(promote.ok());
    const u::LoadoutCatalog catalog = u::loadout_catalog(u::type_table());
    const u::TypeCatalog types{u::type_table()};
    const u::PresetContext pc{*attr, *promote, catalog, types, {}};
    auto table_of = [&](std::string_view level) {
        auto mi = game_data::load_mission_interface(fs, level);
        return mi ? game_data::resolve_mission_interface(*mi, types) : game_data::InterfaceTable{};
    };
    // Grenzen +0x90 und +0x94 der Leveltabelle 0x596478 aus der Exe.
    test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("keine Nvidia-Exe");
    auto limits_of = [&](std::string_view level) {
        for (uint32_t i = 0; i < 25; ++i) {
            const uint32_t e = 0x596478 + i * 0xc8;
            if (files::iequals(exe.cstring(exe.u32(e + 4)), level))
                return std::pair<int, int>{exe.i32(e + 0x90), exe.i32(e + 0x94)};
        }
        return std::pair<int, int>{0, 0};
    };
    auto check = [&](const game_data::PlatoonFile& p, std::string_view level) {
        const auto [max_units, max_leaders] = limits_of(level);
        const u::PlatoonSoldiers s = u::soldiers_from_platoon(p, types);
        const game::LaunchCheck c = game::check_launch(s, table_of(level), *attr, {max_units, max_leaders});
        std::string missing;
        for (const int t : c.missing) missing += " " + std::string(types.name_of(t));
        for (const int t : c.too_many) missing += " zu viel " + std::string(types.name_of(t));
        std::printf("  %s: %s (Plätze %d/%d, Führer %d/%d)%s\n", std::string(level).c_str(), c.ok ? "frei" : "gesperrt",
                    c.strike, c.max_units, c.leaders, c.max_leaders, missing.c_str());
        return c;
    };
    // Trainingsvorlagen 0..3 auf ihrem Level: der Weg TR_1 bis TR_4 muss starten können (C1M1B und C1M1D sind
    // gesperrte Level ohne Ausrüstung, C1M1A ist Meilenstein 6).
    for (int preset = 0; preset < 4; ++preset) {
        MsvcRand rng(1);
        const std::tm now{};
        auto p = u::new_platoon_from_preset(preset, {pc, rng}, now);
        REQUIRE(p.ok());
        const game::LaunchCheck c = check(*p, p->current_level);
        // C1M1C (Vorlage 2) verlangt das Fanggewehr; der Ausrüstungsbildschirm ist dort frei (0x528870).
        if (!files::iequals(p->current_level, "c1m1c")) CHECK(c.ok);
    }
    // Spielstände der Installation auf ihrem Level (inplay.plt: C1M2, Weg der Abnahme von Meilenstein 7).
    for (const int slot : {game_data::kSlotInPlay, game_data::kSlotTraining}) {
        auto p = game_data::load_platoon(fs, slot);
        if (!p) continue;
        check(*p, p->current_level);
    }
    // Neuer Kampagnenzug (C1M2).
    MsvcRand rng(1);
    const std::tm now{};
    const game_data::PlatoonFile fresh =
        u::new_platoon_from_template(u::PlatoonTemplate{"Rico", "Alpha", 0, 2}, {pc, rng}, now);
    check(fresh, fresh.current_level);
}

TEST("game: Kampagne Zeiten und Töne der Zählung gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("keine Nvidia-Exe");
    CHECK_EQ(exe.f32(0x55c358), game::kTallyStartWait);
    CHECK_EQ(exe.f32(0x55c354), game::kTallyCountSeconds);
    CHECK_EQ(exe.f32(0x55c738), game::kTallyCountScale);
    CHECK_EQ(exe.f32(0x55c308), game::kTallyMedalFade);
    CHECK_EQ(exe.f32(0x55c52c), game::kTallyPointsPerSecond);
    // obj_mode_update_51f6e0: mov [esi + 0x2f0], 0x3f000000 bzw. 0x40400000.
    CHECK_EQ(game::kTallyPauseAfterCount, 0.5f);
    CHECK_EQ(game::kTallyPauseAfterMedal, 3.0f);
}

// Seit Welle 10 (w10-frontend): Ende von Kapitel 1

TEST("game: Kampagne nach C1M7 folgt C2M1, mit Nachschub und Aufrüstungen") {
    const mission::LevelEntry* c1m7 = mission::level_by_name(mission::level_table(), "C1M7");
    REQUIRE(c1m7 != nullptr);
    const mission::LevelEntry* next = mission::next_level(mission::level_table(), *c1m7);
    REQUIRE(next != nullptr);
    CHECK_EQ(next->name, std::string_view("C2M1"));
    CHECK_EQ(next->campaign, 1);
    // ORIGINAL: c1m7 bekommt 6 Rekruten (der Zweig mit 3 ist unerreichbar) und erlaubt Aufrüstungen.
    CHECK_EQ(game::recruits_after("C1M7"), game::kRecruitsPerMission);
    CHECK(game::upgrades_allowed("C1M7", 0));
}

namespace {

// C2M1 verlangt einen Flammenwerfer: ohne ihn kein Start, AutoSelect verteilt ihn.
void check_flame_start(const InstalledCampaign& in, const game_data::PlatoonFile& after) {
    game_data::InterfaceTable it{};
    u::PlatoonSoldiers t = in.team_of(after, "C2M1", it);
    const auto flame = in.types.index_of("ST_UNIT_TYPE_WEAPON_FLAME_0");
    REQUIRE(flame.has_value());
    const auto flame_type = static_cast<u::TypeId>(*flame);
    CHECK(it[static_cast<size_t>(*flame)].mandatory);
    const ui::frontend::LevelTeamLimit* lim = ui::frontend::level_team_limit("C2M1");
    REQUIRE(lim != nullptr);
    const game::LaunchCheck before = game::check_launch(t, it, in.attr, {lim->max_units, lim->leader_94});
    CHECK(!before.ok);
    REQUIRE(before.missing.size() == 1);
    CHECK_EQ(before.missing.front(), flame_type);
    const u::PlatoonUpgrades up = game::platoon_upgrades(after, in.types);
    Diagnostics diag;
    game::auto_select(t, game::TeamContext{in.loadout(), it, up, lim->max_units, lim->leader_94}, &diag);
    for (const auto& x : diag) test::fail(__FILE__, __LINE__, x.code + " " + x.text);
    CHECK(game::check_launch(t, it, in.attr, {lim->max_units, lim->leader_94}).ok);
    CHECK_EQ(game::count_equipped(t, flame_type), 1);
}

}  // namespace

TEST("game: Kampagne Sieg C1M7, Start C2M1 erst mit dem Flammenwerfer (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt (st_db_attr.txt, st_promote.txt, interface.txt)");
    const InstalledCampaign in(dir);
    const CampaignTables tables = in.tables();

    // Neuer Zug, für C1M7 aufgestellt, Einsatz gewonnen, ein Soldat gefallen.
    MsvcRand rng(10);
    game_data::PlatoonFile p = u::new_platoon_from_template({"Lt", "Zug", 0, 2}, {in.presets(), rng}, std::tm{});
    p.current_level = "C1M7";
    game_data::InterfaceTable it7{};
    u::PlatoonSoldiers s = in.team_of(p, "C1M7", it7);
    const ui::frontend::LevelTeamLimit* lim7 = ui::frontend::level_team_limit("C1M7");
    REQUIRE(lim7 != nullptr);
    const u::PlatoonUpgrades none = game::platoon_upgrades(p, in.types);
    game::auto_select(s, game::TeamContext{in.loadout(), it7, none, lim7->max_units, lim7->leader_94});
    u::soldiers_to_platoon(s, p, {in.types, u::face_is_female});

    CampaignResult r;
    r.level = "C1M7";
    r.won = true;
    r.dead[1] = true;
    const game::Debriefing d = game::begin_debriefing(p, r, {tables, rng});
    CHECK_EQ(d.fallen, 1);
    CHECK_EQ(d.recruits, game::kRecruitsPerMission);
    CHECK(d.points_awarded);
    const mission::LevelEntry* e = mission::level_by_name(mission::level_table(), "C1M7");
    const mission::LevelEntry* next = mission::next_level(mission::level_table(), *e);
    REQUIRE(next != nullptr);
    const game_data::PlatoonFile after = game::finish_debriefing(d.after, next->name, tables);
    CHECK_EQ(after.current_level, std::string("C2M1"));
    CHECK_EQ(after.platoon_name, std::string("Zug"));
    check_flame_start(in, after);
}
