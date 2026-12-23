// Kampagne: Seiten der Nachbesprechung, Zählung und Aufrüstungen (Belege im Kopf von campaign.h).
#include "game/campaign.h"

#include <string>

namespace restta::game {

namespace u = units;

namespace {

size_t idx(int i) {
    return static_cast<size_t>(i);
}

}  // namespace

// Zählung der Nachbesprechung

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

// Aufrüstungen der Nachbesprechung

namespace {

// [UPGRADES] aus den Merkern neu, in Typreihenfolge.
void set_upgrade_names(game_data::PlatoonFile& p, const u::PlatoonUpgrades& up,
                       const game_data::UnitTypeLookup& types) {
    p.upgrades.clear();
    for (int t = 0; t < u::kTypeCount; ++t)
        if (up.unlocked[idx(t)]) p.upgrades.push_back(std::string(types.name_of(t)));
}

}  // namespace

UpgradeRow upgrade_row(const UpgradePage& page, int row, const game_data::UnitTypeLookup& types,
                       const u::LoadoutRules& rules) {
    if (row < 0 || row >= u::kUpgradeCount) return UpgradeRow::Locked;
    const u::UpgradeEntry& e = u::upgrade_table()[idx(row)];
    if (u::upgrade_unlocked(platoon_upgrades(page.before, types), e.base) || !page.allowed) return UpgradeRow::Locked;
    const u::PlatoonUpgrades now = platoon_upgrades(page.after, types);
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

}  // namespace restta::game
