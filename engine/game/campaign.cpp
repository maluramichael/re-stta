// Kampagne: Zug nach einem gewonnenen Einsatz fortschreiben (Belege im Kopf von campaign.h).
#include "game/campaign.h"

#include "core/files.h"
#include "core/log.h"
#include "game/units/preset_table.h"
#include "game/units/rank_table.h"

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

constexpr std::string_view kRecruitNameSeparator = " ";  // 0x56dcb4

size_t idx(int i) {
    return static_cast<size_t>(i);
}

float& stat(u::Soldier& s, u::SoldierStat k) {
    return s.stats[static_cast<size_t>(k)];
}

// 0x4ae620: Soldaten mit diesem Rang in allen 57 Plätzen.
int count_rank(const u::PlatoonSoldiers& soldiers, int rank) {
    int n = 0;
    for (const auto& s : soldiers)
        if (s && s->rank == rank) ++n;
    return n;
}

// 0x4b0210: belegte Plätze 0..35.
int count_reserve(const u::PlatoonSoldiers& soldiers) {
    int n = 0;
    for (int i = 0; i < kReserveSlotCount; ++i) n += soldiers[idx(i)] ? 1 : 0;
    return n;
}

// 0x4b0190: erster freier Platz 0..35, sonst -1.
int first_free_reserve(const u::PlatoonSoldiers& soldiers) {
    for (int i = 0; i < kReserveSlotCount; ++i)
        if (!soldiers[idx(i)]) return i;
    return -1;
}

// Soldaten zurück in einen Zug: Kopf und Aufrüstungen von base, Plätze über soldiers_to_platoon (Regeln von fn_4afa00).
game_data::PlatoonFile with_soldiers(const game_data::PlatoonFile& base, u::PlatoonSoldiers& soldiers,
                                     const CampaignTables& t, Diagnostics* diag) {
    game_data::PlatoonFile out = base;
    u::soldiers_to_platoon(soldiers, out, t.types, u::face_is_female, diag);
    return out;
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

u::PlatoonUpgrades platoon_upgrades(const game_data::PlatoonFile& p, const game_data::UnitTypeLookup& types) {
    u::PlatoonUpgrades up;
    up.points = p.upgrade_points;
    for (const std::string& name : p.upgrades)
        if (const auto t = types.index_of(name); t && u::valid_type(static_cast<u::TypeId>(*t)))
            up.unlocked[static_cast<size_t>(*t)] = true;
    return up;
}

void mark_dead(u::PlatoonSoldiers& soldiers, const CampaignResult& r) {
    constexpr size_t kWounded = 7;  // award +0xb4
    for (int i = 0; i < kStrikeTeamSlots; ++i) {
        auto& s = soldiers[idx(kStrikeTeamFirstSlot + i)];
        if (!s || !r.dead[idx(i)]) continue;
        s->flags |= u::kSoldierDead;
        if (!r.evacuated[idx(i)]) continue;
        s->flags |= u::kSoldierFlag8;
        if (s->awards[kWounded] == 0) s->awards[kWounded] = 2;
    }
}

int count_strike_rank_slots(const u::PlatoonSoldiers& soldiers) {
    int n = 0;
    for (int i = 0; i < kStrikeRankSlots; ++i) n += soldiers[idx(kStrikeTeamFirstSlot + i)] ? 1 : 0;
    return n;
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

int score_rating(const u::PlatoonSoldiers& before, const u::PlatoonSoldiers& after, const StrikeStats& stats,
                 int* kills_total, Diagnostics* diag) {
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
    for (int i = 0; i < kStrikeTeamSlots; ++i) {
        if (!after[idx(kStrikeTeamFirstSlot + i)]) continue;
        kills += stats[idx(i)].kills;
        bugholes += stats[idx(i)].bugholes;
    }
    if (kills_total) *kills_total = kills;
    return ratio + kill_bonus(kills) + bugholes * 2;  // lea eax, [eax + ebp * 2]
}

void apply_mission(u::PlatoonSoldiers& soldiers, StrikeStats& stats, std::string_view level,
                   const u::PlatoonUpgrades& upgrades, const CampaignTables& t) {
    const u::LoadoutContext ctx{t.attr, t.catalog, {}};
    for (int i = 0; i < kStrikeTeamSlots; ++i) {
        auto& slot = soldiers[idx(kStrikeTeamFirstSlot + i)];
        if (!slot || (slot->flags & u::kSoldierDead)) continue;
        u::Soldier& s = *slot;
        SlotStats& st = stats[idx(i)];
        // 1., 2.: Erfahrung und HP nach dem Stufensprung.
        const int level_before = u::level_for_experience(s.experience).level;
        st.experience += kMissionExperience;
        s.experience += st.experience;
        const int level_after = u::level_for_experience(s.experience).level;
        stat(s, u::SoldierStat::Hp) += static_cast<float>((level_after - level_before) * 2);
        // 3.: Beförderung bis zum ersten Rang unter seiner Höchstzahl.
        int target = u::level_for_experience(s.experience).rank;
        while (target > s.rank) {
            if (count_rank(soldiers, target) < u::rank_limit(target)) {
                u::apply_ranks(s, target, t.promote);
                s.suit = u::kNoType;  // unit_reset_field4c_notify_4b1390
                u::assign_type(s, s.effective_type(), u::face_is_female(s.face), ctx, &upgrades);
                break;
            }
            --target;
        }
        // 4.: Tötungen und Einsätze.
        s.kills += st.kills;
        s.missions += 1;
        // 5.: Auszeichnungen der Level c1m3, c2m2, c3m3.
        for (size_t k = 0; k < kAwardLevels.size(); ++k)
            if (files::iequals(level, kAwardLevels[k])) s.awards[k] = 1;
        // 6.: einmalige Zuwächse.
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
    }
}

int recruits_after(std::string_view level) {
    if (files::iequals(level, kLevelNoRecruitsA) || files::iequals(level, kLevelNoRecruitsB)) return 0;
    // ORIGINAL: 3 nur, wenn der Name gleich c1m7 und gleich c2m7 ist (jne nach beiden Vergleichen bei 0x51fa7c und
    // 0x51fa94); das kommt nie vor.
    if (files::iequals(level, kLevelRecruits3A) && files::iequals(level, kLevelRecruits3B)) return 3;
    return kRecruitsPerMission;
}

int add_recruits(u::PlatoonSoldiers& soldiers, int n, const u::PlatoonUpgrades& upgrades, const CampaignTables& t,
                 MsvcRand& rng, Diagnostics* diag) {
    const u::SoldierTables st{t.attr, t.catalog, t.promote};
    const u::LoadoutContext ctx{t.attr, t.catalog, {}};
    int added = 0;
    for (int k = 0; k < n; ++k) {
        if (count_reserve(soldiers) > kRecruitReserveLimit) break;
        const int slot = first_free_reserve(soldiers);
        if (slot < 0) continue;
        // random_name_entry_add_4b0320: Geschlecht, Gesicht, Name (zwei rand()), Soldat (zwei rand()).
        const u::RecruitRoll roll = u::roll_recruit(rng);
        const bool female_name = u::face_is_female(roll.face);  // random_name_4b0280 fragt 0x4b0040(Gesicht) +4
        const int modulo = female_name ? kRecruitFemaleNames : kRecruitMaleNames;
        const int first = rng.next() % modulo;
        const int last = rng.next() % modulo;
        std::string name;
        if (t.names) {
            if (auto text = t.names(female_name, first, last); text && !text->empty()) name = std::move(*text);
        }
        if (name.empty() && diag)
            diag->push_back({0, std::string(kCampaignDiagNoName),
                             "Rekrut auf Platz " + std::to_string(slot) + ": Name " + std::to_string(first) + "/" +
                                 std::to_string(last) + (female_name ? " weiblich" : " männlich") + " ohne Text"});
        u::Soldier s = u::make_soldier(roll.type, 0, roll.face, name, st, rng);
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

int best_slot(const u::PlatoonSoldiers& soldiers, int first, int count) {
    const int end = count < 0 ? game_data::kPlatoonUnitSlots : first + count;
    int best = -1;
    for (int i = first; i < end && i < game_data::kPlatoonUnitSlots; ++i) {
        const auto& s = soldiers[idx(i)];
        if (!s) continue;
        // Neuer Bester, wenn noch keiner gewählt ist oder der bisherige der schlechtere ist (0x4b07ad).
        if (best < 0 || &lesser_soldier(*s, *soldiers[idx(best)]) == &*soldiers[idx(best)]) best = i;
    }
    return best;
}

void swap_best(u::PlatoonSoldiers& soldiers) {
    auto front = [&](int first) {  // 0x4b07e0 mit Schalter 1
        const int best = best_slot(soldiers, first, 6);
        if (best >= 0) std::swap(soldiers[idx(first)], soldiers[idx(best)]);
    };
    for (int g = 0; g < kReserveSlotCount; g += 6) front(g);
    // ORIGINAL: i = 0 übergibt (36, Schalter 0), nur 42 und 48 werden sortiert.
    front(42);
    front(48);
}

Debriefing begin_debriefing(const game_data::PlatoonFile& platoon, const CampaignResult& result,
                            const CampaignTables& t, MsvcRand& rng, Diagnostics* diag) {
    Debriefing d;
    const u::LoadoutContext ctx{t.attr, t.catalog, {}};
    // Zug, wie ihn der Einsatz mit den Gefallenen schreibt (fn_4afa00 in fn_4edb00) und das Front End liest.
    u::PlatoonSoldiers ended = u::soldiers_from_platoon(platoon, t.types, diag);
    mark_dead(ended, result);
    d.before = with_soldiers(platoon, ended, t, diag);
    const u::PlatoonSoldiers before = u::soldiers_from_platoon(d.before, t.types);
    // 1. Kopie: unit_new_4aef70 je belegtem Platz zieht ein rand() (danach überschrieben).
    u::PlatoonSoldiers after = before;
    for (const auto& s : after)
        if (s) (void)rng.next();
    u::PlatoonUpgrades upgrades = platoon_upgrades(platoon, t.types);
    // 2. Gefallene ohne Flag 8 entfernen, Flags löschen, Aufrüstungen eintragen.
    d.fallen = free_unrevalidated(after, upgrades, ctx);
    // 3. Erfahrung, Beförderung, Auszeichnungen.
    d.stats = result.stats;
    apply_mission(after, d.stats, result.level, upgrades, t);
    // 4., 5. Punkte.
    d.score = score_rating(before, after, d.stats, &d.kills_total, diag);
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
    d.recruits = add_recruits(after, recruits_after(result.level), upgrades, t, rng, diag);
    d.after = with_soldiers(out, after, t, diag);
    return d;
}

game_data::PlatoonFile finish_debriefing(const game_data::PlatoonFile& after, std::string_view next_level,
                                         const CampaignTables& t, Diagnostics* diag) {
    const u::LoadoutContext ctx{t.attr, t.catalog, {}};
    u::PlatoonSoldiers soldiers = u::soldiers_from_platoon(after, t.types, diag);
    swap_best(soldiers);
    game_data::PlatoonFile out = after;
    if (!next_level.empty()) out.current_level = std::string(next_level);  // copy_next_name_d8_4b1700
    free_unrevalidated(soldiers, platoon_upgrades(out, t.types), ctx);
    return with_soldiers(out, soldiers, t, diag);
}

game_data::PlatoonFile advance_campaign(const game_data::PlatoonFile& platoon, const CampaignResult& result,
                                        std::string_view next_level, const CampaignTables& t, MsvcRand& rng,
                                        Diagnostics* diag) {
    if (!result.won) return platoon;
    const Debriefing d = begin_debriefing(platoon, result, t, rng, diag);
    return finish_debriefing(d.after, next_level, t, diag);
}

// ================================================================ Zählung der Nachbesprechung

bool upgrades_allowed(std::string_view level, int retries) {
    // obj_mode_init_51fd40: _strcmpi gegen 0x58b214 (c3m7), dann 0x56d458 (c1m2); oder 0x5cee08 != 0.
    if (files::iequals(level, kLevelNoRecruitsB) || files::iequals(level, kLevelNoRecruitsA)) return false;
    return retries == 0;
}

void DebriefTally::start(const Debriefing& d, std::string_view level, int retries) {
    *this = DebriefTally{};
    started_ = true;
    upgrades_ = upgrades_allowed(level, retries);
    for (int i = 0; i < kStrikeTeamSlots; ++i) {
        const size_t slot = idx(kStrikeTeamFirstSlot + i);
        Entry& e = entries_[idx(i)];
        const auto& b = d.before.units[slot];
        const auto& a = d.after.units[slot];
        e.present = b.has_value();
        e.survived = a.has_value();
        if (b) {
            e.flags = b->flags;
            for (int k = 0; k < kTallyMedals; ++k) e.before[idx(k)] = b->ints_b[idx(k)];
        }
        if (a)
            for (int k = 0; k < kTallyMedals; ++k) e.after[idx(k)] = a->ints_b[idx(k)];
    }
    points_target_ = d.after.upgrade_points;
    points_ = static_cast<float>(d.after.upgrade_points);  // fild +0x158, fstp +0x2fc am Ende von 0x51f9b0
}

int DebriefTally::advance(std::vector<int>* effects) {
    for (int i = slot_ + 1; i < kStrikeTeamSlots; ++i) {
        const Entry& e = entries_[idx(i)];
        if (!e.present) continue;
        slot_ = i;
        medal_ = -1;
        medal_alpha_ = 0;
        fallen_alpha_ = 0;
        wait_time_ = 0;
        step_time_ = 0;
        step_ = kCounting;
        if ((e.flags & u::kSoldierDead) && effects) {
            if (e.flags & u::kSoldierFlag8)
                effects->push_back(kEffectFallenFlag8);
            else if (e.flags & 0x10u)
                effects->push_back(kEffectFallenFlag10);
            else
                effects->push_back(kEffectFallen);
        }
        return i;
    }
    return -1;
}

int DebriefTally::next_medal(std::vector<int>* effects) {
    if (slot_ < 0) return -1;
    const Entry& e = entries_[idx(slot_)];
    if (!e.survived) return -1;  // 0x51f840: ohne Soldat im neuen Zug (other == 0) keine Medaille
    for (int i = medal_ + 1; i < kTallyMedals; ++i) {
        if (e.after[idx(i)] == e.before[idx(i)]) continue;
        medal_ = i;
        step_time_ = 0;
        medal_alpha_ = 0;
        step_ = kMedal;
        if (effects) effects->push_back(kEffectMedal);
        return i;
    }
    return -1;
}

void DebriefTally::finish() {
    state_ = kUpgrades;
}

void DebriefTally::update(float seconds, std::vector<int>* effects) {
    const Entry* e = slot_ >= 0 ? &entries_[idx(slot_)] : nullptr;
    switch (step_) {
        case kCounting:
            if (e && (e->flags & u::kSoldierDead)) {
                fallen_alpha_ += seconds;
                if (fallen_alpha_ > 1.0f) fallen_alpha_ = 1.0f;
            }
            if (step_time_ > kTallyCountSeconds) {
                step_time_ = 0;
                pause_ = kTallyPauseAfterCount;
                step_ = kPause;
            }
            break;
        case kMedal:
            medal_alpha_ += seconds;
            if (medal_alpha_ > 1.0f) medal_alpha_ = 1.0f;
            if (step_time_ > kTallyMedalFade) {
                medal_alpha_ = 1.0f;
                step_time_ = 0;
                pause_ = kTallyPauseAfterMedal;
                step_ = kPause;
            }
            break;
        case kPause:
            if (!(step_time_ > pause_)) break;
            step_time_ = 0;
            if (next_medal(effects) != -1) break;
            if (advance(effects) != -1) break;
            finish();
            break;
        default:
            break;
    }
}

void DebriefTally::tick(float seconds, std::vector<int>* effects) {
    if (!started_) return;
    wait_time_ += seconds;
    step_time_ += seconds;
    switch (state_) {
        case kWaiting:
            if (wait_time_ > kTallyStartWait) {  // fcomp 0x55c358, test ah, 0x41: nur bei echt größer
                wait_time_ = 0;
                step_time_ = 0;
                state_ = kSoldiers;
                if (advance(effects) == -1) finish();
            }
            break;
        case kSoldiers:
            update(seconds, effects);
            break;
        case kUpgrades: {
            // +0x2fc auf die UP zu, 50 je Sekunde, ohne Überschießen (0x51e95d bis 0x51e9e1).
            const float target = static_cast<float>(points_target_);
            if (target < points_) {
                points_ -= seconds * kTallyPointsPerSecond;
                if (points_ < target) points_ = target;
            } else if (target > points_) {
                points_ += seconds * kTallyPointsPerSecond;
                if (points_ > target) points_ = target;
            }
            break;
        }
        default:
            break;
    }
}

void DebriefTally::skip(std::vector<int>* effects) {
    if (!started_ || state_ == kUpgrades) return;
    while (advance(effects) != -1) {
    }
    finish();
}

float DebriefTally::factor() const {
    if (slot_ < 0) return 0.0f;
    if (entries_[idx(slot_)].flags & u::kSoldierDead) return 0.0f;
    if (step_ == kCounting) return step_time_ * kTallyCountScale;
    return 1.0f;
}

int DebriefTally::counted(int value) const {
    // fild Wert, fmul Faktor, ftol 0x54dd50 (abgeschnitten).
    return static_cast<int>(static_cast<double>(value) * static_cast<double>(factor()));
}

bool DebriefTally::fallen(int slot) const {
    return slot >= 0 && slot < kStrikeTeamSlots && (entries_[idx(slot)].flags & u::kSoldierDead) != 0;
}

int DebriefTally::fallen_overlay() const {
    if (!fallen(slot_)) return 0;
    const uint32_t f = entries_[idx(slot_)].flags;
    if (f & u::kSoldierFlag8) return 3;  // 0x58b06c: DBOverlays Bild 3
    if (f & 0x10u) return 2;             // 0x58b060: Bild 2
    return 1;                            // 0x58b054: Bild 1
}

uint32_t DebriefTally::medal_colour(int i) const {
    if (slot_ < 0 || i < 0 || i >= kTallyMedals) return kMedalGrey;
    const Entry& e = entries_[idx(slot_)];
    if (e.flags & u::kSoldierDead) return kMedalGrey;
    if (e.before[idx(i)] == 1) return kMedalWhite;
    if (e.after[idx(i)] != 1) return kMedalGrey;
    if (medal_ > i) return kMedalWhite;
    if (medal_ != i) return kMedalGrey;
    // ftol(min(+0x2e0 * 255 + 50, 255)) (ftol_scaled_clamped mit 0x55c314 = 255, 0x55c52c = 50).
    float v = medal_alpha_ * 255.0f + 50.0f;
    if (v > 255.0f) v = 255.0f;
    const uint32_t c = static_cast<uint32_t>(static_cast<uint8_t>(static_cast<int>(v)));
    return 0xff000000u | (c << 16) | (c << 8) | c;
}

bool DebriefTally::medal_announced(int i) const {
    if (slot_ < 0 || i != medal_ || state_ != kSoldiers) return false;
    const Entry& e = entries_[idx(slot_)];
    return !(e.flags & u::kSoldierDead) && e.before[idx(i)] != 1 && e.after[idx(i)] == 1;
}

// ================================================================ Aufrüstungen der Nachbesprechung

namespace {

// [UPGRADES] aus den Merkern neu, in Typreihenfolge.
void set_upgrade_names(game_data::PlatoonFile& p, const u::PlatoonUpgrades& up,
                       const game_data::UnitTypeLookup& types) {
    p.upgrades.clear();
    for (int t = 0; t < u::kTypeCount; ++t)
        if (up.unlocked[idx(t)]) p.upgrades.push_back(std::string(types.name_of(t)));
}

}  // namespace

UpgradeRow upgrade_row(const game_data::PlatoonFile& before, const game_data::PlatoonFile& after, int row, bool allowed,
                       const game_data::UnitTypeLookup& types, const u::LoadoutRules& rules) {
    if (row < 0 || row >= u::kUpgradeCount) return UpgradeRow::Locked;
    const u::UpgradeEntry& e = u::upgrade_table()[idx(row)];
    if (u::upgrade_unlocked(platoon_upgrades(before, types), e.base) || !allowed) return UpgradeRow::Locked;
    const u::PlatoonUpgrades now = platoon_upgrades(after, types);
    if (u::upgrade_unlocked(now, e.base)) return UpgradeRow::Bought;
    if (u::upgrade_affordable(now, e.base, rules)) return UpgradeRow::Affordable;
    return UpgradeRow::TooExpensive;
}

bool toggle_upgrade(game_data::PlatoonFile& after, int row, const game_data::UnitTypeLookup& types,
                    const u::LoadoutRules& rules) {
    if (row < 0 || row >= u::kUpgradeCount) return false;
    const u::UpgradeEntry& e = u::upgrade_table()[idx(row)];
    u::PlatoonUpgrades up = platoon_upgrades(after, types);
    if (!u::valid_type(e.base)) return false;
    if (u::upgrade_unlocked(up, e.base)) {
        // 0x51ebb8: Kosten zurück, Merker des Grundtyps 0.
        up.unlocked[idx(e.base)] = false;
        after.upgrade_points += e.cost;
    } else {
        // entry_56d318_take_4b1880: nur bezahlbar.
        if (!u::upgrade_affordable(up, e.base, rules)) return false;
        up.unlocked[idx(e.base)] = true;
        after.upgrade_points -= e.cost;
    }
    set_upgrade_names(after, up, types);
    return true;
}

// ================================================================ Pflichtausrüstung und Start

namespace {

constexpr uint32_t kAttrItemMask = 0x28;  // count_slots_or_matching_529280: Gegenstand (Waffe 8 oder 0x20)
constexpr uint32_t kAttrFemale = 0x2;     // count_slots_of_type_4b05d0: weiblicher Typ, Gegenstück e - 1
constexpr int kStrikeEquipSlots = 18;     // count_matching_88_all_5220a0: 0x12 Plätze ab +0x1f4

// count_matching_88_522050: Stück von t (oder beiden Fassungen seiner Aufrüstung) in den vier Plätzen.
int count_in(const u::Soldier& s, u::TypeId t) {
    u::TypeId a = t, b = t;
    if (const u::UpgradeEntry* e = u::find_upgrade(t)) {
        a = e->base;
        b = e->upgraded;
    }
    int n = 0;
    for (u::TypeId x : s.equipment) n += (x == a || x == b) ? 1 : 0;
    return n;
}

u::TypeId tid(int t) {
    return static_cast<u::TypeId>(t);
}

u::TypeId base_of(u::TypeId t) {
    const u::UpgradeEntry* e = u::find_upgrade(t);
    return e ? e->base : t;  // entry_first_or_self_521a40
}

uint32_t attr_flags(const u::AttrTable& attr, u::TypeId t) {
    const u::AttrRecord* r = attr.find(t);
    return r ? r->flags : 0u;
}

}  // namespace

int count_equipped(const u::PlatoonSoldiers& soldiers, u::TypeId t) {
    int n = 0;
    for (int i = 0; i < kStrikeEquipSlots; ++i)
        if (const auto& s = soldiers[idx(kStrikeTeamFirstSlot + i)]) n += count_in(*s, t);
    return n;
}

int count_for_launch(const u::PlatoonSoldiers& soldiers, u::TypeId e, const u::AttrTable& attr) {
    const uint32_t f = attr_flags(attr, e);
    if (f & kAttrItemMask) return count_equipped(soldiers, e);
    // count_slots_of_type_4b05d0(Zug, e, 1): wirksamer Typ e oder sein Gegenstück.
    const u::TypeId other = tid((f & kAttrFemale) ? e - 1 : e + 1);
    int n = 0;
    for (int i = 0; i < kStrikeTeamSlots; ++i)
        if (const auto& s = soldiers[idx(kStrikeTeamFirstSlot + i)]) {
            const u::TypeId t = s->effective_type();
            n += (t == e || t == other) ? 1 : 0;
        }
    return n;
}

LaunchCheck check_launch(const u::PlatoonSoldiers& soldiers, const game_data::InterfaceTable& it,
                         const u::AttrTable& attr, int max_units, int max_leaders) {
    LaunchCheck c;
    c.max_units = max_units;
    c.max_leaders = max_leaders;
    for (int i = 0; i < u::kTypeCount; ++i) {
        if (!it[idx(i)].mandatory) continue;
        const u::TypeId e = base_of(tid(i));
        if (!u::valid_type(e)) continue;
        if (count_for_launch(soldiers, e, attr) < it[idx(e)].mandatory_count) c.missing.push_back(tid(i));
    }
    for (int i = 0; i < u::kTypeCount; ++i) {
        if (!it[idx(i)].tech) continue;
        if (count_equipped(soldiers, tid(i)) > it[idx(i)].tech_count) c.too_many.push_back(tid(i));
    }
    c.strike = count_strike_rank_slots(soldiers);
    for (int i = kStrikeRankSlots; i < kStrikeTeamSlots; ++i)
        c.leaders += soldiers[idx(kStrikeTeamFirstSlot + i)] ? 1 : 0;
    c.ok = c.missing.empty() && c.too_many.empty() && c.strike <= max_units && c.leaders <= max_leaders;
    return c;
}

// ================================================================ Ausrüstungsbildschirm

namespace {

bool specialist(const u::Soldier& s, const u::AttrTable& attr) {
    return (attr_flags(attr, s.effective_type()) & u::kFlagSpecialist) != 0;
}

// Aufrüstbare Typen nur in der gültigen Fassung (entry_56d318_matches_4b17e0).
bool offered_variant(const u::PlatoonUpgrades& up, u::TypeId t) {
    return !u::find_upgrade(t) || u::is_current_variant(up, t);
}

}  // namespace

std::vector<EquipChoice> weapon_choices(const u::Soldier& s, const u::PlatoonUpgrades& up,
                                        const game_data::InterfaceTable& it, const u::LoadoutContext& ctx) {
    std::vector<EquipChoice> out;
    if (specialist(s, ctx.attr)) return out;
    for (int i = 0; i < u::kTypeCount; ++i) {
        const u::TypeId t = tid(i);
        // record_with_flags_9_4b0c70: Byte +0x94 & 9 == 9.
        if ((attr_flags(ctx.attr, t) & 0xffu & 0x9u) != 0x9u) continue;
        if (u::check_item(s, t, ctx) != u::EquipCheck::Ok) continue;
        if (it[idx(t)].excluded) continue;
        if (!offered_variant(up, t)) continue;
        out.push_back({t, false});
    }
    return out;
}

std::vector<EquipChoice> tech_choices(const u::Soldier& s, int slot, const u::PlatoonSoldiers& soldiers,
                                      const u::PlatoonUpgrades& up, const game_data::InterfaceTable& it,
                                      const u::AttrTable& attr) {
    std::vector<EquipChoice> out;
    if (specialist(s, attr)) return out;
    for (int i = 0; i < u::kTypeCount; ++i) {
        const u::TypeId t = tid(i);
        if ((attr_flags(attr, t) & 0xffu & 0x21u) != 0x21u) continue;  // record_with_flags_21_4b0cb0
        if (!it[idx(t)].tech) continue;                                // entry1c_if_state1_52b580
        if (!offered_variant(up, t)) continue;
        bool blocked = count_equipped(soldiers, t) >= it[idx(t)].tech_count && slot >= kStrikeTeamFirstSlot;
        auto carried = [&](u::TypeId x) {
            int n = 0;
            for (u::TypeId e : s.equipment) n += e == x ? 1 : 0;
            return n > 0;
        };
        if (t == u::kHarnessType && (s.suit != u::kNoType || carried(t))) blocked = true;  // 0xcb
        if ((t == 0xce || t == 0xcf || t == 0xcc || t == 0xcd) && count_in(s, t) > 0) blocked = true;
        out.push_back({t, blocked});
    }
    return out;
}

namespace {

// slot_rule_check_4b0f30 für einen Anzugtyp: Eintrag in der Zeile des Rangs, Geschlecht, Klasse gegen Kapitel.
bool suit_allowed(const u::Soldier& s, u::TypeId t, int chapter, const u::AttrTable& attr) {
    const u::AttrRecord* r = attr.find(t);
    if (!r || s.specialist != u::kNoType) return false;
    const bool listed = std::ranges::find(u::suit_row(s.rank), static_cast<int32_t>(t)) != u::suit_row(s.rank).end();
    if (!listed || ((r->flags & kAttrFemale) != 0) != u::face_is_female(s.face)) return false;
    switch (chapter) {
        case 0:
            return r->class_index == 2;
        case 1:
            return r->class_index == 1 || r->class_index == 2;
        case 2:
            return r->class_index >= 0 && r->class_index <= 2;
        default:
            return false;
    }
}

}  // namespace

std::vector<u::TypeId> suit_choices(const u::Soldier& s, int chapter, const u::AttrTable& attr) {
    std::vector<u::TypeId> out;
    if (specialist(s, attr)) return out;
    for (int i = 0; i < u::kTypeCount; ++i) {
        const u::TypeId t = tid(i);
        if ((attr_flags(attr, t) & 0xffu & 0x5u) != 0x5u) continue;  // record_with_flags_5_4b0c30
        if (suit_allowed(s, t, chapter, attr)) out.push_back(t);
    }
    return out;
}

int weapon_slot_count(const u::Soldier& s, const u::LoadoutContext& ctx) {
    const u::CarryRow* r = u::carry_row_for(s, ctx);
    return r ? r->max_slots : 0;
}

bool equip_weapon(u::Soldier& s, u::TypeId item, int slot, const u::LoadoutContext& ctx, Diagnostics* diag) {
    if (slot < 0 || slot > 1) return false;
    return u::equip_item(s, item, slot, ctx, diag);
}

bool equip_tech(u::Soldier& s, int platoon_slot, const u::PlatoonSoldiers& soldiers, u::TypeId item, int slot,
                const game_data::InterfaceTable& it) {
    if (slot < 2 || slot > 3 || !u::valid_type(item)) return false;
    if (platoon_slot >= kStrikeTeamFirstSlot && it[idx(item)].tech &&
        count_equipped(soldiers, item) >= it[idx(item)].tech_count)
        return false;
    s.equipment[idx(slot)] = item;  // mov [Soldat + Kennung * 4 - 0x1b0], Typ (0x523239)
    return true;
}

void default_weapons(u::Soldier& s, const u::PlatoonUpgrades& up, const u::LoadoutContext& ctx) {
    const auto tech = std::array<u::TypeId, 2>{s.equipment[2], s.equipment[3]};
    u::apply_defaults(s, ctx);  // 0x4b0420 ist der Waffenteil von apply_defaults
    s.equipment[2] = tech[0];
    s.equipment[3] = tech[1];
    u::revalidate_equipment(s, &up, ctx);
}

void default_tech(u::Soldier& s, const u::PlatoonUpgrades& up, const u::LoadoutContext& ctx) {
    const auto weapons = std::array<u::TypeId, 2>{s.equipment[0], s.equipment[1]};
    u::apply_defaults(s, ctx);  // 0x4b0490 ist der Technikteil von apply_defaults
    s.equipment[0] = weapons[0];
    s.equipment[1] = weapons[1];
    u::revalidate_equipment(s, &up, ctx);
}

// ================================================================ Zusammenstellen des Strike Teams

namespace {

constexpr uint32_t kAttrSpecialistMask = 0x11;  // find_active_entry_up_4b0cf0: beide Bits gesetzt
constexpr uint32_t kAttrMandatoryTech = 0x20;   // 0x521ae0: Byte +0x94 & 0x20
constexpr uint32_t kAttrMandatoryWeapon = 0x8;  // 0x521ae0: Byte +0x94 & 8
constexpr int kAutoSelectGuard = 256;           // Grenze je Schleife (ABWEICHUNG, Kopf in campaign.h)

bool is_leader_slot(int slot) {
    return slot >= kStrikeLeaderFirstSlot && slot < kStrikeTeamFirstSlot + kStrikeTeamSlots;
}
bool is_strike_slot(int slot) {
    return slot >= kStrikeTeamFirstSlot && slot < kStrikeTeamFirstSlot + kStrikeTeamSlots;
}

int count_leader_slots(const u::PlatoonSoldiers& soldiers) {  // count_used_table23c_4b05b0
    int n = 0;
    for (int i = 0; i < kStrikeLeaderSlots; ++i) n += soldiers[idx(kStrikeLeaderFirstSlot + i)] ? 1 : 0;
    return n;
}

void assign(u::Soldier& s, u::TypeId t, const TeamContext& ctx) {  // unit_slot_assign_4aeec0
    u::assign_type(s, t, u::face_is_female(s.face), ctx.loadout, &ctx.upgrades);
}

void reset_specialist(u::Soldier& s, const TeamContext& ctx) {  // unit_reset_field50_notify_4b1360
    s.specialist = u::kNoType;
    assign(s, s.effective_type(), ctx);
}

void reset_suit(u::Soldier& s, const TeamContext& ctx) {  // unit_reset_field4c_notify_4b1390
    s.suit = u::kNoType;
    assign(s, s.effective_type(), ctx);
}

void weapon_defaults(u::Soldier& s, const TeamContext& ctx) {  // unit_apply_type_rows_4b0420
    const auto tech = std::array<u::TypeId, 2>{s.equipment[2], s.equipment[3]};
    u::apply_defaults(s, ctx.loadout);
    s.equipment[2] = tech[0];
    s.equipment[3] = tech[1];
}

void clear_marks(u::PlatoonSoldiers& soldiers) {  // array164_clear_flag2_521ab0
    for (auto& s : soldiers)
        if (s) s->flags &= ~static_cast<uint32_t>(u::kSoldierDead);
}

// entry1c_field_c_521a60: [mandatory] am Typ selbst, false für -1.
bool mandatory_at(const TeamContext& ctx, u::TypeId t) {
    return u::valid_type(t) && ctx.it[idx(t)].mandatory;
}

// entry_count_reached_5292c0: Zahl des Grundtyps erreicht die Zahl am Eintrag des Grundtyps.
bool count_reached(const u::PlatoonSoldiers& soldiers, const TeamContext& ctx, u::TypeId t) {
    const u::TypeId e = base_of(t);
    if (!u::valid_type(e)) return true;
    return count_for_launch(soldiers, e, ctx.loadout.attr) >= ctx.it[idx(e)].mandatory_count;
}

// entry_pair_value_if_set_521a00: die aufgerüstete Fassung, wenn sie freigeschaltet ist.
u::TypeId current_variant(const TeamContext& ctx, u::TypeId t) {
    const u::UpgradeEntry* e = u::find_upgrade(t);
    return e && u::upgrade_unlocked(ctx.upgrades, t) ? e->upgraded : t;
}

void auto_select_note(Diagnostics* diag, const std::string& text) {
    log::warn("[AUTOSELECT] %s", text.c_str());
    if (diag) diag->push_back({0, std::string(kCampaignDiagAutoSelect), text});
}

// Schritt 1: genau max_units Soldaten auf 36..53, soweit die Reserve reicht.
void auto_fill(u::PlatoonSoldiers& soldiers, const TeamContext& ctx) {
    while (count_strike_rank_slots(soldiers) > ctx.max_units) {
        const int worst = worst_slot(soldiers, kStrikeTeamFirstSlot, kStrikeRankSlots);
        const int free = first_free_reserve(soldiers);
        if (worst < 0 || free < 0) break;
        std::swap(soldiers[idx(worst)], soldiers[idx(free)]);
    }
    while (count_strike_rank_slots(soldiers) < ctx.max_units) {
        int free = -1;  // find_free_slot_36_4b0050(Zug, 1)
        for (int i = 0; i < kStrikeRankSlots && free < 0; ++i)
            if (!soldiers[idx(kStrikeTeamFirstSlot + i)]) free = kStrikeTeamFirstSlot + i;
        const int best = best_slot(soldiers, 0, kReserveSlotCount);
        if (free < 0 || best < 0) break;
        std::swap(soldiers[idx(free)], soldiers[idx(best)]);
    }
}

// Schritt 2: [tech] höchstens so oft wie genannt.
void auto_trim_tech(u::PlatoonSoldiers& soldiers, const TeamContext& ctx) {
    for (int t = 0; t < u::kTypeCount; ++t) {
        if (!ctx.it[idx(t)].tech) continue;
        const u::TypeId type = tid(t);
        while (count_equipped(soldiers, type) > ctx.it[idx(t)].tech_count) {
            bool removed = false;
            for (int k = 0; k < kStrikeRankSlots && !removed; ++k) {
                auto& s = soldiers[idx(kStrikeTeamFirstSlot + k)];
                if (!s) continue;
                for (size_t e = 0; e < s->equipment.size() && !removed; ++e) {
                    if (s->equipment[e] != type) continue;
                    if (type == u::kHarnessType) weapon_defaults(*s, ctx);
                    s->equipment[e] = u::kNoType;
                    removed = true;
                }
            }
            // Die Zählung nimmt beide Fassungen einer Aufrüstung, gesucht wird nur der genannte Typ (das Original
            // läuft dann endlos).
            if (!removed) break;
        }
    }
}

// Schritt 3: Pflicht-Spezialisten auf die Führerplätze.
void auto_specialists(u::PlatoonSoldiers& soldiers, const TeamContext& ctx, Diagnostics* diag) {
    std::array<int, u::kTypeCount> kept{};  // counter_inc_limited_5219c0 je Typ
    for (int i = 0; i < u::kTypeCount; ++i) {
        const u::TypeId type = tid(i);
        if (!mandatory_at(ctx, type) || !(attr_flags(ctx.loadout.attr, type) & u::kFlagSpecialist)) continue;
        for (int guard = 0; !count_reached(soldiers, ctx, type); ++guard) {
            if (ctx.max_leaders == 0 || guard >= kAutoSelectGuard) {
                auto_select_note(diag, "Pflicht-Spezialist " + std::to_string(i) + " nicht erfüllbar");
                break;
            }
            int slot = -1;  // first_free_slot_23c_4b01e0(Zug, max_leaders)
            for (int k = 0; k < ctx.max_leaders && k < kStrikeLeaderSlots && slot < 0; ++k)
                if (!soldiers[idx(kStrikeLeaderFirstSlot + k)]) slot = kStrikeLeaderFirstSlot + k;
            if (slot >= 0) {
                const int best = best_slot(soldiers, 0, kReserveSlotCount);
                if (best < 0) {
                    auto_select_note(diag, "kein Reservist für den Spezialisten " + std::to_string(i));
                    break;
                }
                std::swap(soldiers[idx(slot)], soldiers[idx(best)]);
            } else {
                slot = best_slot(soldiers, kStrikeLeaderFirstSlot, kStrikeLeaderSlots);
                if (slot < 0) break;
                u::Soldier& s = *soldiers[idx(slot)];
                int row = s.effective_type();
                if (u::face_is_female(s.face)) --row;
                if (row >= 0 && row < u::kTypeCount && ctx.it[idx(row)].mandatory &&
                    kept[idx(row)] < ctx.it[idx(row)].mandatory_count) {
                    ++kept[idx(row)];
                    s.flags |= u::kSoldierDead;  // behält seine Ausbildung
                    continue;
                }
            }
            u::Soldier& s = *soldiers[idx(slot)];
            assign(s, tid(u::face_is_female(s.face) ? i + 1 : i), ctx);
        }
    }
}

// Schritt 4: Pflicht-Technik.
void auto_mandatory_tech(u::PlatoonSoldiers& soldiers, const TeamContext& ctx, Diagnostics* diag) {
    for (int i = 0; i < u::kTypeCount; ++i) {
        const u::TypeId type = tid(i);
        if (!mandatory_at(ctx, type) || !(attr_flags(ctx.loadout.attr, type) & kAttrMandatoryTech)) continue;
        const u::TypeId v = current_variant(ctx, type);
        for (int guard = 0; !count_reached(soldiers, ctx, v); ++guard) {
            if (guard >= kAutoSelectGuard) {
                auto_select_note(diag, "Pflicht-Technik " + std::to_string(i) + " nicht erfüllbar");
                break;
            }
            u::Soldier* open = nullptr;  // slot_index_with_unset_90_94_4b00a0
            for (int k = 0; k < kStrikeRankSlots && !open; ++k) {
                auto& s = soldiers[idx(kStrikeTeamFirstSlot + k)];
                if (s && (s->equipment[2] == u::kNoType || s->equipment[3] == u::kNoType)) open = &*s;
            }
            if (open) {
                open->equipment[open->equipment[2] == u::kNoType ? 2 : 3] = v;
                continue;
            }
            const int best = best_slot(soldiers, kStrikeTeamFirstSlot, kStrikeRankSlots);
            // best_slot liefert nur belegte Plätze.
            // NOLINTNEXTLINE(bugprone-unchecked-optional-access)
            if (best < 0 || (soldiers[idx(best)]->flags & u::kSoldierDead)) {
                auto_select_note(diag, "kein Technikplatz für Typ " + std::to_string(i));
                break;
            }
            u::Soldier& s = *soldiers[idx(best)];  // NOLINT(bugprone-unchecked-optional-access)
            for (size_t e = 2; e < 4; ++e) {
                if (mandatory_at(ctx, s.equipment[e])) continue;
                if (s.equipment[e] == u::kHarnessType) weapon_defaults(s, ctx);
                s.equipment[e] = v;
                break;
            }
            if (s.equipment[2] == v && s.equipment[3] == v) s.flags |= u::kSoldierDead;
        }
    }
}

// slot_try_assign_row_4b00e0: erster Soldat auf 36..53 ohne Merker, der v tragen kann und dessen zweiter Waffenplatz
// frei ist (pass 1: auch belegt). Rückgabe: sein Platz oder -1.
int try_assign_weapon(u::PlatoonSoldiers& soldiers, u::TypeId v, int pass, const TeamContext& ctx) {
    for (int k = 0; k < kStrikeRankSlots; ++k) {
        auto& s = soldiers[idx(kStrikeTeamFirstSlot + k)];
        if (!s || (s->flags & u::kSoldierDead)) continue;
        if (u::check_item(*s, v, ctx.loadout) != u::EquipCheck::Ok) continue;
        if (s->equipment[1] != u::kNoType && pass != 1) continue;
        // find_slot_table88_4b1330 mit Typ 203: erster Platz mit dem Kampfgeschirr.
        int harness = -1;
        for (int e = 0; e < u::kEquipmentSlots && harness < 0; ++e)
            if (s->equipment[idx(e)] == u::kHarnessType) harness = e;
        if (harness == 1) {
            u::equip_item(*s, v, 1, ctx.loadout);
            return kStrikeTeamFirstSlot + k;
        }
        if (pass == 1) {
            u::equip_item(*s, v, 0, ctx.loadout);
            return kStrikeTeamFirstSlot + k;
        }
    }
    return -1;
}

// Schritt 5: Pflicht-Waffen.
void auto_mandatory_weapons(u::PlatoonSoldiers& soldiers, const TeamContext& ctx, Diagnostics* diag) {
    for (int i = 0; i < u::kTypeCount; ++i) {
        const u::TypeId type = tid(i);
        if (!mandatory_at(ctx, type) || !(attr_flags(ctx.loadout.attr, type) & kAttrMandatoryWeapon)) continue;
        const u::TypeId v = current_variant(ctx, type);
        int pass = 0;
        for (int guard = 0; !count_reached(soldiers, ctx, v); ++guard) {
            const int slot = guard < kAutoSelectGuard ? try_assign_weapon(soldiers, v, pass, ctx) : -1;
            if (slot >= 0) {
                // try_assign_weapon liefert nur belegte Plätze.
                soldiers[idx(slot)]->flags |= u::kSoldierDead;  // NOLINT(bugprone-unchecked-optional-access)
                continue;
            }
            if (pass == 0 && guard < kAutoSelectGuard) {
                pass = 1;
                continue;
            }
            // slot_with_4c_set_50_unset_4b19a0: ein Anzugträger ohne Spezialisten gibt den Anzug ab.
            u::Soldier* suited = nullptr;
            for (int k = 0; k < kStrikeRankSlots && !suited; ++k) {
                auto& s = soldiers[idx(kStrikeTeamFirstSlot + k)];
                if (s && s->specialist == u::kNoType && s->suit != u::kNoType) suited = &*s;
            }
            if (!suited || guard >= kAutoSelectGuard) {
                auto_select_note(diag, "Pflicht-Waffe " + std::to_string(i) + " nicht erfüllbar");
                break;
            }
            reset_specialist(*suited, ctx);  // unit_reset_fields50_4c_notify_4b13c0
            reset_suit(*suited, ctx);
            suited->flags &= ~static_cast<uint32_t>(u::kSoldierDead);
            pass = 0;
        }
    }
}

// Schritte 3 bis 5: nur die Pflicht aus [mandatory]; Flag 2 dient als Merker und wird je Schritt gelöscht.
void auto_mandatory(u::PlatoonSoldiers& soldiers, const TeamContext& ctx, Diagnostics* diag) {
    auto_specialists(soldiers, ctx, diag);
    clear_marks(soldiers);
    auto_mandatory_tech(soldiers, ctx, diag);
    clear_marks(soldiers);
    auto_mandatory_weapons(soldiers, ctx, diag);
    clear_marks(soldiers);
}

}  // namespace

int worst_slot(const u::PlatoonSoldiers& soldiers, int first, int count) {
    const int end = count < 0 ? game_data::kPlatoonUnitSlots : first + count;
    int worst = -1;
    for (int i = first; i < end && i < game_data::kPlatoonUnitSlots; ++i) {
        const auto& s = soldiers[idx(i)];
        if (!s) continue;
        // Neu, wenn noch keiner gewählt ist oder der neue der schlechtere ist (0x4b06f0).
        if (worst < 0 || &lesser_soldier(*s, *soldiers[idx(worst)]) == &*s) worst = i;
    }
    return worst;
}

u::TypeId next_specialist(const u::Soldier& s, int step, const TeamContext& ctx) {
    if (s.specialist == u::kNoType || step == 0) return u::kNoType;
    const bool female = u::face_is_female(s.face);
    auto fits = [&](int t) {
        const uint32_t f = attr_flags(ctx.loadout.attr, tid(t));
        return (f & kAttrSpecialistMask) == kAttrSpecialistMask && !(f & kAttrItemMask) &&
               ((f & kAttrFemale) != 0) == female && !ctx.it[idx(t)].excluded;
    };
    if (step > 0) {
        for (int t = s.specialist + 1; t < u::kTypeCount; ++t)
            if (fits(t)) return tid(t);
    } else {
        // find_entry_side_down_4b0e60: ab specialist - 1.
        for (int t = s.specialist - 1; t >= 0; --t)
            if (fits(t)) return tid(t);
    }
    return u::kNoType;
}

bool step_specialist(u::Soldier& s, int step, const TeamContext& ctx) {
    const u::TypeId t = next_specialist(s, step, ctx);
    if (t == u::kNoType) return false;
    assign(s, t, ctx);
    return true;
}

bool move_soldier(u::PlatoonSoldiers& soldiers, int from, int to, const TeamContext& ctx) {
    if (from == to || from < 0 || to < 0 || from >= game_data::kPlatoonUnitSlots || to >= game_data::kPlatoonUnitSlots)
        return false;
    auto& a = soldiers[idx(from)];
    auto& b = soldiers[idx(to)];
    if (!a) return false;
    if (!is_strike_slot(to)) {
        if (is_leader_slot(from)) reset_specialist(*a, ctx);  // 0x2c
    } else if (is_leader_slot(from)) {
        if (!is_leader_slot(to)) {
            if (!b) {
                if (count_strike_rank_slots(soldiers) >= ctx.max_units) return false;
            } else if (a->specialist != u::kNoType) {
                assign(*b, a->specialist, ctx);
            }
            reset_specialist(*a, ctx);
        }
    } else if (is_leader_slot(to)) {
        if (!b) {
            if (count_leader_slots(soldiers) >= ctx.max_leaders) return false;
            a->specialist = 0;
            step_specialist(*a, 1, ctx);
            // ABWEICHUNG: Ohne möglichen Spezialisten bliebe im Original der Typ 0 stehen.
            if (a->specialist == 0) a->specialist = u::kNoType;
        } else {
            if (b->specialist != u::kNoType) assign(*a, b->specialist, ctx);
            reset_specialist(*b, ctx);
        }
    } else if (from < kReserveSlotCount && !b && count_strike_rank_slots(soldiers) >= ctx.max_units) {
        return false;
    }
    std::swap(a, b);
    return true;
}

void auto_select(u::PlatoonSoldiers& soldiers, const TeamContext& ctx, Diagnostics* diag) {
    auto_fill(soldiers, ctx);
    auto_trim_tech(soldiers, ctx);
    auto_mandatory(soldiers, ctx, diag);
    swap_best(soldiers);
}

bool complete_mandatory(u::PlatoonSoldiers& soldiers, const TeamContext& ctx, Diagnostics* diag) {
    const auto lacks = [&](const u::PlatoonSoldiers& s) {
        return !check_launch(s, ctx.it, ctx.loadout.attr, ctx.max_units, ctx.max_leaders).missing.empty();
    };
    if (!lacks(soldiers)) return false;
    u::PlatoonSoldiers team = soldiers;
    auto_mandatory(team, ctx, nullptr);
    if (lacks(team)) {  // zu wenige Träger im Team: erst auffüllen (Schritt 1)
        team = soldiers;
        auto_fill(team, ctx);
        auto_mandatory(team, ctx, diag);
    }
    soldiers = team;
    return true;
}

}  // namespace restta::game
