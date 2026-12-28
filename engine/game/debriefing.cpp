// Kampagne: Zug nach einem gewonnenen Einsatz fortschreiben (Belege im Kopf von debriefing.h).
#include "game/debriefing.h"
#include "game/research.h"

#include "core/files.h"
#include "core/log.h"
#include "game/units/platoon_presets.h"
#include "game/units/preset_table.h"
#include "game/units/rank_table.h"
#include "game_data/platoon_layout.h"

#include <algorithm>
#include <string>
#include <utility>

namespace restta::game {

namespace u = units;

namespace {

// Tabelle 0x56d3c0 (Nvidia-Stand), 8 Paare int32 (Höchstzahl der Tötungen, Punkte), gelesen von score_rating_4b18f0
// (Zeiger ab 0x56d3c0 in Schritten von 8 bis 0x56d400, Punkte bei +4).
constexpr std::array<KillBonus, kKillBonusCount> kKillBonuses = {{
    {9, 1},
    {19, 2},
    {29, 3},
    {39, 4},
    {49, 5},
    {69, 7},
    {89, 9},
    {1000000, 15},
}};

// Level mit Sonderregeln (Namen aus der Exe, Vergleich ohne Groß-/Kleinschreibung über __strcmpi 0x54e130).
constexpr std::string_view kLevelNoRecruitsA = "c1m2";                              // 0x56d458
constexpr std::string_view kLevelNoRecruitsB = "c3m7";                              // 0x58b214
constexpr std::string_view kLevelRecruits3A = "c1m7";                               // 0x58b20c
constexpr std::string_view kLevelRecruits3B = "c2m7";                               // 0x58b204
constexpr std::array<std::string_view, 3> kAwardLevels = {"c1m3", "c2m2", "c3m3"};  // 0x58b2d8, 0x58b2d0, 0x58b2c8

size_t idx(int i) {
    return static_cast<size_t>(i);
}

float& stat(u::Soldier& s, u::SoldierStat k) {
    return s.stats[static_cast<size_t>(k)];
}

// 0x4ae620: Soldaten mit diesem Rang im ganzen Zug.
int count_rank(const u::PlatoonSoldiers& soldiers, int rank, const u::CareerRules* career) {
    int n = 0;
    for (const auto& s : soldiers)
        if (s && u::career_rank(s->rank, s->mod_data, career) == rank) ++n;
    return n;
}

// 0x4b0210: belegte Plätze 0..35.
int count_reserve(const u::PlatoonSoldiers& soldiers) {
    int n = 0;
    for (const int slot : soldiers.layout.reserve_slots()) n += soldiers[idx(slot)] ? 1 : 0;
    return n;
}

// Soldaten zurück in einen Zug: Kopf und Aufrüstungen von base, Plätze über soldiers_to_platoon (Regeln von fn_4afa00).
game_data::PlatoonFile with_soldiers(const game_data::PlatoonFile& base, u::PlatoonSoldiers& soldiers,
                                     const CampaignTables& t, Diagnostics* diag) {
    game_data::PlatoonFile out = base;
    u::soldiers_to_platoon(soldiers, out, {t.types, u::face_is_female, diag});
    return out;
}

// apply_mission 1., 2.: Erfahrung und HP nach dem Stufensprung.
void add_experience(u::Soldier& s, SlotStats& st, const u::CareerRules* career) {
    const int level_before = u::level_of(s.experience, career);
    st.experience += kMissionExperience;
    s.experience += st.experience;
    const int level_after = u::level_of(s.experience, career);
    stat(s, u::SoldierStat::Hp) += static_cast<float>((level_after - level_before) * 2);
}

// apply_mission 3.: Beförderung bis zum ersten Rang unter seiner Höchstzahl.
void promote(u::Soldier& s, const u::PlatoonSoldiers& soldiers, const MissionAward& award) {
    const u::LoadoutContext ctx{award.tables.attr, award.tables.catalog, {}};
    const u::CareerRules* career = award.tables.career;
    int target = u::rank_for_experience(s.experience, career);
    while (target > u::career_rank(s.rank, s.mod_data, career)) {
        if (count_rank(soldiers, target, career) < u::rank_capacity(target, career)) {
            // Ranks above 8 have no line in st_promote.txt: their gain is the bonus of the table.
            u::apply_ranks(s, std::min(target, u::kRankCount - 1), award.tables.promote, career);
            u::set_career_rank(s.mod_data, target);
            s.suit = u::kNoType;  // unit_reset_field4c_notify_4b1390
            u::assign_type(s, {s.effective_type(), u::sex_of_face(s.face), &award.upgrades}, ctx);
            break;
        }
        --target;
    }
}

// apply_mission 5., 6.: Auszeichnungen der Level c1m3, c2m2, c3m3 und einmalige Zuwächse.
void grant_awards(u::Soldier& s, std::string_view level, const u::CareerRules* career) {
    for (size_t k = 0; k < kAwardLevels.size(); ++k)
        if (files::iequals(level, kAwardLevels[k])) s.awards[k] = 1;
    if (s.kills > 20 && s.awards[3] == 0) {
        stat(s, u::SoldierStat::Str) *= kBonusFactor;
        s.awards[3] = 1;
    }
    if (s.missions > 10 && s.awards[4] == 0) {
        stat(s, u::SoldierStat::Acc) *= kBonusFactor;
        s.awards[4] = 1;
        stat(s, u::SoldierStat::Hp) *= kBonusFactor;
        stat(s, u::SoldierStat::Range) *= kBonusFactor;
    }
    if (s.awards[5] == 2) s.awards[5] = 1;
    if (s.awards[6] == 2) {
        stat(s, u::SoldierStat::Hp) *= kBonusFactor;
        s.awards[6] = 1;
    }
    if (s.awards[7] == 2) s.awards[7] = 1;
    u::award_medals(s.mod_data, {s.kills, s.missions, s.experience}, level, career);
}

// Name des Rekruten aus der Quelle (zwei rand() wie random_name_4b0280); leer ohne Text, dann mit Diagnose.
std::string recruit_name(int slot, bool female_name, const CampaignRun& run) {
    const int modulo = female_name ? kRecruitFemaleNames : kRecruitMaleNames;
    const int first = run.rng.next() % modulo;
    const int last = run.rng.next() % modulo;
    std::string name;
    if (run.tables.names) {
        if (auto text = run.tables.names(female_name, first, last); text && !text->empty()) name = std::move(*text);
    }
    if (name.empty() && run.diag)
        run.diag->push_back({0, std::string(kCampaignDiagNoName),
                             "Rekrut auf Platz " + std::to_string(slot) + ": Name " + std::to_string(first) + "/" +
                                 std::to_string(last) + (female_name ? " weiblich" : " männlich") + " ohne Text"});
    return name;
}

}  // namespace

std::span<const KillBonus> kill_bonus_table() {
    return kKillBonuses;
}

int kill_bonus(int32_t kills) {
    for (const KillBonus& b : kKillBonuses)
        if (kills <= b.max_kills) return b.points;  // cmp esi, [ecx]; jle (mit Vorzeichen)
    return 0;
}

u::PlatoonUpgrades platoon_upgrades(const game_data::PlatoonFile& p, const game_data::UnitTypeLookup& types,
                                    const Research* research) {
    u::PlatoonUpgrades up;
    up.points = p.upgrade_points;
    for (const std::string& name : p.upgrades)
        if (const auto t = types.index_of(name); t && u::valid_type(static_cast<u::TypeId>(*t)))
            up.unlocked[static_cast<size_t>(*t)] = true;
    if (research) up.locked = locked_types(*research, p, types);
    return up;
}

void mark_dead(u::PlatoonSoldiers& soldiers, const CampaignResult& r) {
    constexpr size_t kWounded = 7;  // award +0xb4
    for (const int slot : soldiers.layout.strike_slots()) {
        const int i = game_data::strike_place(slot);
        auto& s = soldiers[idx(slot)];
        if (!s || !r.dead[idx(i)]) continue;
        s->flags |= u::kSoldierDead;
        if (!r.evacuated[idx(i)]) continue;
        s->flags |= u::kSoldierFlag8;
        if (s->awards[kWounded] == 0) s->awards[kWounded] = 2;
    }
}

void grant_platoon_medals(u::PlatoonSoldiers& soldiers, uint32_t mask) {
    const int best = u::preset_leader_slot(soldiers);  // best_slot_le6_4affd0
    if (best < 0) return;
    u::Soldier& s = *soldiers[idx(best)];
    for (const size_t k : {size_t{5}, size_t{6}})
        if ((mask & (1u << k)) && s.awards[k] == 0) s.awards[k] = 2;
}

int count_strike_rank_slots(const u::PlatoonSoldiers& soldiers) {
    int n = 0;
    for (const int slot : soldiers.layout.trooper_slots()) n += soldiers[idx(slot)] ? 1 : 0;
    return n;
}

int first_free_reserve(const u::PlatoonSoldiers& soldiers) {
    for (const int slot : soldiers.layout.reserve_slots())
        if (!soldiers[idx(slot)]) return slot;
    return -1;
}

int free_unrevalidated(u::PlatoonSoldiers& soldiers, const u::PlatoonUpgrades& upgrades, const u::LoadoutContext& ctx) {
    int freed = 0;
    for (auto& s : soldiers) {
        if (!s || u::revalidate_equipment(*s, &upgrades, ctx)) continue;
        s.reset();  // heap_free_4aee60
        ++freed;
    }
    return freed;
}

ScoreRating score_rating(const u::PlatoonSoldiers& before, const u::PlatoonSoldiers& after, const StrikeStats& stats,
                         Diagnostics* diag) {
    const int old_count = count_strike_rank_slots(before);
    const int new_count = count_strike_rank_slots(after);
    int ratio = 0;
    if (old_count > 0) {
        // fild, fdiv (Anzahl vorher als float), fmul 10.0 (0x55c3ec), ftol: abgeschnitten.
        const float r = static_cast<float>(new_count) / static_cast<float>(old_count) * 10.0f;
        ratio = static_cast<int>(r);
    } else if (diag) {
        diag->push_back(
            {0, std::string(kCampaignDiagNoStart), "keine Soldaten auf den Plätzen 36..53 vor dem Einsatz"});
    }
    int kills = 0, bugholes = 0;
    for (const int slot : after.layout.strike_slots()) {
        const int i = game_data::strike_place(slot);
        if (!after[idx(slot)]) continue;
        kills += stats[idx(i)].kills;
        bugholes += stats[idx(i)].bugholes;
    }
    return {ratio + kill_bonus(kills) + bugholes * 2, kills};  // lea eax, [eax + ebp * 2]
}

void apply_mission(u::PlatoonSoldiers& soldiers, StrikeStats& stats, const MissionAward& award) {
    for (const int place_slot : soldiers.layout.strike_slots()) {
        const int i = game_data::strike_place(place_slot);
        auto& slot = soldiers[idx(place_slot)];
        if (!slot || (slot->flags & u::kSoldierDead)) continue;
        u::Soldier& s = *slot;
        SlotStats& st = stats[idx(i)];
        add_experience(s, st, award.tables.career);
        promote(s, soldiers, award);
        // 4.: Tötungen und Einsätze.
        s.kills += st.kills;
        s.missions += 1;
        grant_awards(s, award.level, award.tables.career);
    }
}

int recruits_after(std::string_view level) {
    if (files::iequals(level, kLevelNoRecruitsA) || files::iequals(level, kLevelNoRecruitsB)) return 0;
    // ORIGINAL: 3 nur, wenn der Name gleich c1m7 und gleich c2m7 ist (jne nach beiden Vergleichen bei 0x51fa7c und
    // 0x51fa94); das kommt nie vor.
    if (files::iequals(level, kLevelRecruits3A) && files::iequals(level, kLevelRecruits3B)) return 3;
    return kRecruitsPerMission;
}

bool upgrades_allowed(std::string_view level, int retries) {
    // obj_mode_init_51fd40: _strcmpi gegen 0x58b214 (c3m7), dann 0x56d458 (c1m2); oder 0x5cee08 != 0.
    if (files::iequals(level, kLevelNoRecruitsB) || files::iequals(level, kLevelNoRecruitsA)) return false;
    return retries == 0;
}

int add_recruits(u::PlatoonSoldiers& soldiers, int n, const u::PlatoonUpgrades& upgrades, const CampaignRun& run) {
    const CampaignTables& t = run.tables;
    const u::SoldierTables st{t.attr, t.catalog, t.promote, t.career};
    const u::LoadoutContext ctx{t.attr, t.catalog, {}};
    int added = 0;
    for (int k = 0; k < n; ++k) {
        if (count_reserve(soldiers) > kRecruitReserveLimit) break;
        const int slot = first_free_reserve(soldiers);
        if (slot < 0) continue;
        // random_name_entry_add_4b0320: Geschlecht, Gesicht, Name (zwei rand()), Soldat (zwei rand()).
        const u::RecruitRoll roll = u::roll_recruit(run.rng);
        const bool female_name = u::face_is_female(roll.face);  // random_name_4b0280 fragt 0x4b0040(Gesicht) +4
        const std::string name = recruit_name(slot, female_name, run);
        u::Soldier s = u::make_soldier({roll.type, 0, roll.face, name}, st, run.rng);
        u::revalidate_equipment(s, &upgrades, ctx);  // slots88_revalidate_4b1560(Zug, Soldat)
        s.slot = slot;
        soldiers[idx(slot)] = std::move(s);
        ++added;
    }
    return added;
}

// Die Aufrufer übergeben Plätze des Zugs, die den Aufruf überleben: kein Verweis auf Temporäre.
// NOLINTBEGIN(bugprone-return-const-ref-from-parameter)
const u::Soldier& lesser_soldier(const u::Soldier& a, const u::Soldier& b) {
    if (a.flags & u::kSoldierDead) return a;
    if (b.flags & u::kSoldierDead) return b;
    if (a.flags & u::kSoldierNotSaved) return a;
    if (b.flags & u::kSoldierNotSaved) return b;
    if (a.rank != b.rank) return a.rank < b.rank ? a : b;
    if (a.experience != b.experience) return a.experience < b.experience ? a : b;
    if (a.kills != b.kills) return a.kills < b.kills ? a : b;
    const float ha = a.stat(u::SoldierStat::Hp), hb = b.stat(u::SoldierStat::Hp);
    if (ha == hb || ha < hb) return a;  // fcomp: C3 (gleich) oder C0 (kleiner)
    return b;
}
// NOLINTEND(bugprone-return-const-ref-from-parameter)

int best_slot(const u::PlatoonSoldiers& soldiers, std::span<const int> slots) {
    int best = -1;
    for (const int i : slots) {
        const auto& s = soldiers[idx(i)];
        if (!s) continue;
        // Neuer Bester, wenn noch keiner gewählt ist oder der bisherige der schlechtere ist (0x4b07ad).
        if (best < 0 || &lesser_soldier(*s, *soldiers[idx(best)]) == &*soldiers[idx(best)]) best = i;
    }
    return best;
}

void swap_best(u::PlatoonSoldiers& soldiers) {
    constexpr size_t kGroup = 6;
    auto front = [&](std::span<const int> slots, size_t from) {  // 0x4b07e0 mit Schalter 1
        const std::span<const int> group = slots.subspan(from, std::min(kGroup, slots.size() - from));
        const int best = best_slot(soldiers, group);
        if (best >= 0) std::swap(soldiers[idx(group.front())], soldiers[idx(best)]);
    };
    const std::span<const int> reserve = soldiers.layout.reserve_slots();
    for (size_t g = 0; g < reserve.size(); g += kGroup) front(reserve, g);
    // ORIGINAL: i = 0 übergibt (36, Schalter 0), nur 42 und 48 werden sortiert.
    const std::span<const int> troopers = soldiers.layout.trooper_slots();
    for (size_t g = kGroup; g < troopers.size(); g += kGroup) front(troopers, g);
}

Debriefing begin_debriefing(const game_data::PlatoonFile& platoon, const CampaignResult& result,
                            const CampaignRun& run) {
    const CampaignTables& t = run.tables;
    Debriefing d;
    d.layout = t.layout;
    const u::LoadoutContext ctx{t.attr, t.catalog, {}};
    // Zug, wie ihn der Einsatz mit den Gefallenen schreibt (fn_4afa00 in fn_4edb00) und das Front End liest.
    u::PlatoonSoldiers ended = u::soldiers_from_platoon(platoon, t.types, run.diag, {t.career, t.layout});
    mark_dead(ended, result);
    grant_platoon_medals(ended, result.platoon_medals);
    d.before = with_soldiers(platoon, ended, t, run.diag);
    const u::PlatoonSoldiers before = u::soldiers_from_platoon(d.before, t.types, nullptr, {t.career, t.layout});
    // 1. Kopie: unit_new_4aef70 je belegtem Platz zieht ein rand() (danach überschrieben).
    u::PlatoonSoldiers after = before;
    for (const auto& s : after)
        if (s) (void)run.rng.next();
    u::PlatoonUpgrades upgrades = platoon_upgrades(platoon, t.types);
    // 2. Gefallene ohne Flag 8 entfernen, Flags löschen, Aufrüstungen eintragen.
    d.fallen = free_unrevalidated(after, upgrades, ctx);
    // 3. Erfahrung, Beförderung, Auszeichnungen.
    d.stats = result.stats;
    apply_mission(after, d.stats, {result.level, upgrades, t});
    // 4., 5. Punkte.
    const ScoreRating rating = score_rating(before, after, d.stats, run.diag);
    d.score = rating.points;
    d.kills_total = rating.kills;
    game_data::PlatoonFile out = platoon;
    if (result.retries == 0) {
        out.upgrade_points += d.score;
        d.points_awarded = true;
        log::info(
            "[DEBRIEFING]: The new platoon was awarded [%d] more upgrade points, bringing it a total of [%d] "
            "points",
            d.score, out.upgrade_points);  // 0x58b260
    } else {
        log::info("[DEBRIEFING]: [%d] retries were used so no upgrade points awarded!", result.retries);  // 0x58b21c
    }
    upgrades.points = out.upgrade_points;
    // 6. Nachschub.
    d.recruits = add_recruits(after, recruits_after(result.level), upgrades, run);
    d.after = with_soldiers(out, after, t, run.diag);
    return d;
}

int career_rank(const game_data::SavedUnit& u, const u::CareerRules* career) {
    return u::career_rank(u.ints_a[0], u.mod_data, career);
}

std::vector<Promotion> promotions(const Debriefing& d, const u::CareerRules* career) {
    std::vector<Promotion> out;
    for (const int slot : d.layout.strike_slots()) {
        const auto& before = d.before.units[idx(slot)];
        const auto& after = d.after.units[idx(slot)];
        if (!before || !after) continue;
        const int from = career_rank(*before, career), to = career_rank(*after, career);
        if (to > from) out.push_back({slot, from, to});
    }
    return out;
}

game_data::PlatoonFile finish_debriefing(const game_data::PlatoonFile& after, std::string_view next_level,
                                         const CampaignTables& t, Diagnostics* diag) {
    const u::LoadoutContext ctx{t.attr, t.catalog, {}};
    u::PlatoonSoldiers soldiers = u::soldiers_from_platoon(after, t.types, diag, {t.career, t.layout});
    swap_best(soldiers);
    game_data::PlatoonFile out = after;
    if (!next_level.empty()) out.current_level = std::string(next_level);  // copy_next_name_d8_4b1700
    free_unrevalidated(soldiers, platoon_upgrades(out, t.types), ctx);
    return with_soldiers(out, soldiers, t, diag);
}

game_data::PlatoonFile advance_campaign(const game_data::PlatoonFile& platoon, const CampaignResult& result,
                                        std::string_view next_level, const CampaignRun& run) {
    if (!result.won) return platoon;
    const Debriefing d = begin_debriefing(platoon, result, run);
    return finish_debriefing(d.after, next_level, run.tables, run.diag);
}

}  // namespace restta::game
