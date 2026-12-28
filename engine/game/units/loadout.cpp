#include "game/units/loadout.h"

namespace restta::game::units {

namespace {

// Zeilenwert für das Tragepunktbit bit (Index bit + 1 in die 6 int der Zeile, wie row_check_4b1050 und
// row_value_by_type_bit_4b1100). bit -1 (keine gemeinsamen Bits) liest Feld 0, bit 4 Feld 5 wie im Original.
// ABWEICHUNG: Bits über 4 lägen hinter der Zeile, sie ergeben 0.
int32_t row_value(const CarryRow& row, int bit) {
    switch (bit + 1) {
        case 0:
            return row.max_slots;
        case 1:
        case 2:
        case 3:
        case 4:
            return row.slots[static_cast<size_t>(bit)];
        case 5:
            return row.second_weapon_same;
        default:
            return 0;
    }
}

bool has_item(const Soldier& s, TypeId t) {
    for (int place = 0; place < kPlaceCount; ++place)
        if (s.item(place) == t) return true;
    return false;
}

// row_value_by_type_bit_4b1100: Zeilenwert der bisherigen Waffe 0, 0 ohne Waffe 0.
int32_t weapon0_row_value(const Soldier& s, const LoadoutContext& ctx) {
    const CarryRow* row = carry_row_for(s, ctx);
    if (!row || s.equipment[kWeapon0] == kNoType) return 0;
    const uint32_t common = ctx.catalog.common_hardpoints(s.effective_type(), s.equipment[kWeapon0]);
    return row_value(*row, highest_bit(common));
}

}  // namespace

const LoadoutType& LoadoutCatalog::operator[](TypeId t) const {
    static constexpr LoadoutType kEmpty{};
    return valid_type(t) ? types[static_cast<size_t>(t)] : kEmpty;
}

int highest_bit(uint32_t v) {
    int n = 0;
    for (; v; v >>= 1) ++n;
    return n - 1;
}

const CarryRow* carry_row_for(const Soldier& s, const LoadoutContext& ctx) {
    if (s.specialist != kNoType) return &carry_row(CarryRowId::Specialist);
    if (s.suit != kNoType) {
        const int cls = ctx.attr[s.suit].class_index;
        if (cls < 0 || cls > 3) return nullptr;
        return &carry_rows()[static_cast<size_t>(static_cast<int>(CarryRowId::SuitClass0) + cls)];
    }
    return &carry_row(has_item(s, kHarnessType) ? CarryRowId::Harness : CarryRowId::Plain);
}

EquipCheck check_item(const Soldier& s, TypeId item, const LoadoutContext& ctx) {
    const AttrRecord& e = ctx.attr[item];
    const uint32_t f = e.flags;
    if ((f & (kFlagPlayerItem | kFlagWeapon)) != (kFlagPlayerItem | kFlagWeapon)) return EquipCheck::NotApplicable;
    if ((f & kFlagSpecialist) && s.specialist == kNoType) return EquipCheck::NotApplicable;
    const uint32_t common = ctx.catalog.common_hardpoints(s.effective_type(), item);
    if (common == 0) return EquipCheck::NotApplicable;
    const CarryRow* row = carry_row_for(s, ctx);
    if (!row) return EquipCheck::NotApplicable;
    const int32_t v = row_value(*row, highest_bit(common));
    if (v == 0) return EquipCheck::NotApplicable;
    if (v > row->max_slots) return EquipCheck::TooMany;
    if (ctx.rules.switch_3 != 0) return EquipCheck::Ok;
    return s.level < e.grade_needed ? EquipCheck::LevelTooLow : EquipCheck::Ok;
}

bool equip_item(Soldier& s, ItemSlot put, const LoadoutContext& ctx, Diagnostics* diag) {
    const TypeId item = put.item;
    const int slot = put.slot;
    if (check_item(s, item, ctx) != EquipCheck::Ok) return false;
    const bool extra = slot >= kFirstExtraWeaponPlace && slot < kPlaceCount;
    if (slot < 0 || (slot >= kEquipmentSlots && !extra)) return false;
    const CarryRow* row = carry_row_for(s, ctx);  // check_item hat die Zeile schon gefunden
    const int32_t v = row_value(*row, highest_bit(ctx.catalog.common_hardpoints(s.effective_type(), item)));
    if (extra) {  // a further weapon place of a mod takes weapons of one place only
        if (v != 1) return false;
        s.item(slot) = item;
        return true;
    }
    if (v == 1) {
        if (weapon0_row_value(s, ctx) > 1) s.equipment[kWeapon0] = s.equipment[kWeapon1] = kNoType;  // 0x4b1160
        s.equipment[static_cast<size_t>(slot)] = item;
        return true;
    }
    if (v != 2) {
        if (diag) diag->push_back(Diagnostic{0, "0x56dcb8", "Too many slots"});
        return false;
    }
    s.equipment[kWeapon0] = item;
    s.equipment[kWeapon1] = row->second_weapon_same == 1 ? item : kNoType;
    return true;
}

void apply_defaults(Soldier& s, const LoadoutContext& ctx) {
    const LoadoutType& e = ctx.catalog[s.effective_type()];
    s.equipment[kWeapon0] = s.equipment[kWeapon1] = kNoType;
    s.extra.fill(kNoType);
    if (e.default_weapons[0] != kNoType) equip_item(s, {e.default_weapons[0], kWeapon0}, ctx);
    // ORIGINAL: Platz 1 bekommt Vorgabewaffe 0 (unit_apply_type_rows_4b0420 liest +0x10 statt +0x14).
    if (e.default_weapons[1] != kNoType) equip_item(s, {e.default_weapons[0], kWeapon1}, ctx);
    // unit_type_set_fields90_94_4b0490: Katalog des wirksamen Typs, nach dem Eintragen der Waffen.
    const LoadoutType& t = ctx.catalog[s.effective_type()];
    s.equipment[kTech0] = t.default_tech[0];
    s.equipment[kTech1] = t.default_tech[1];
}

TypeId assign_type(Soldier& s, const TypeChange& change, const LoadoutContext& ctx) {
    const TypeId type = change.type;
    const TypeId before = s.effective_type();
    const uint32_t flags = ctx.attr[type].flags;
    if (flags & kFlagSpecialist) {
        s.specialist = type;
    } else {
        s.specialist = kNoType;
        if (flags & kFlagSuit) {
            s.suit = type;
        } else {
            s.suit = kNoType;
            s.base = type;
        }
    }
    if (s.base == kNoType) s.base = change.sex == Sex::Female ? kDefaultSoldierTypeFem : kDefaultSoldierType;
    apply_defaults(s, ctx);
    revalidate_equipment(s, change.platoon, ctx);
    return before;
}

bool revalidate_equipment(Soldier& s, const PlatoonUpgrades* platoon, const LoadoutContext& ctx) {
    const uint32_t flags = s.flags;
    s.flags = 0;
    if ((flags & kSoldierDead) && !(flags & kSoldierFlag8)) return false;
    if (!platoon) return true;
    for (int i = 0; i < kPlaceCount; ++i) {
        const TypeId item = s.item(i);
        if (item == kNoType) continue;
        const UpgradeEntry* e = find_upgrade(item);
        if (!e || !upgrade_unlocked(*platoon, item) || item != e->base) continue;
        if (is_weapon_place(i))
            equip_item(s, {e->upgraded, i}, ctx);  // bleibt der Grundtyp, wenn die Prüfung den aufgerüsteten ablehnt
        else
            s.item(i) = e->upgraded;
    }
    return true;
}

bool upgrade_unlocked(const PlatoonUpgrades& p, TypeId t) {
    const UpgradeEntry* e = find_upgrade(t);
    const TypeId key = (e && e->upgraded == t) ? e->base : t;
    return valid_type(key) && p.unlocked[static_cast<size_t>(key)];
}

bool is_current_variant(const PlatoonUpgrades& p, TypeId t) {
    const UpgradeEntry* e = find_upgrade(t);
    if (!e) return false;
    return upgrade_unlocked(p, t) ? t == e->upgraded : t == e->base;
}

bool upgrade_affordable(const PlatoonUpgrades& p, TypeId base, const LoadoutRules& rules) {
    if (rules.switch_3 == 1) return true;
    for (const UpgradeEntry& e : upgrade_table())
        if (e.base == base && p.points >= e.cost) return true;
    return false;
}

}  // namespace restta::game::units
