// Kampagne zwischen den Einsätzen: Start-Prüfung, Ausrüstung und Strike Team (Belege im Kopf von platoon_setup.h).
#include "game/platoon_setup.h"

#include "core/log.h"
#include "game/units/preset_table.h"
#include "game/units/rank_table.h"
#include "game_data/platoon_layout.h"

#include <algorithm>
#include <string>
#include <utility>

namespace restta::game {

namespace u = units;

namespace {

size_t idx(int i) {
    return static_cast<size_t>(i);
}

}  // namespace

// Pflichtausrüstung und Start

namespace {

constexpr uint32_t kAttrItemMask = 0x28;  // count_slots_or_matching_529280: Gegenstand (Waffe 8 oder 0x20)
constexpr uint32_t kAttrFemale = 0x2;     // count_slots_of_type_4b05d0: weiblicher Typ, Gegenstück e - 1

// count_matching_88_522050: Stück von t (oder beiden Fassungen seiner Aufrüstung) in den vier Plätzen.
int count_in(const u::Soldier& s, u::TypeId t) {
    u::TypeId a = t, b = t;
    if (const u::UpgradeEntry* e = u::find_upgrade(t)) {
        a = e->base;
        b = e->upgraded;
    }
    int n = 0;
    for (int place = 0; place < u::kPlaceCount; ++place) n += (s.item(place) == a || s.item(place) == b) ? 1 : 0;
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
    for (const int slot : soldiers.layout.trooper_slots())  // count_matching_88_all_5220a0: 0x12 Plätze ab +0x1f4
        if (const auto& s = soldiers[idx(slot)]) n += count_in(*s, t);
    return n;
}

int strike_limit(const game_data::InterfaceTable& it, const u::EquipmentRules* equipment, u::TypeId t) {
    const int mod = equipment ? equipment->limit_of(t) : -1;
    if (!u::valid_type(t) || !it[idx(t)].tech) return mod;
    const int level = it[idx(t)].tech_count;
    return mod < 0 ? level : std::min(mod, level);
}

namespace {

// Every type with a limit: unit types and the devices of the mods.
std::vector<u::TypeId> limited_types(const game_data::InterfaceTable& it, const u::EquipmentRules* equipment) {
    std::vector<u::TypeId> out;
    for (int i = 0; i < u::kTypeCount; ++i)
        if (strike_limit(it, equipment, tid(i)) >= 0) out.push_back(tid(i));
    if (equipment)
        for (const u::ModDevice& d : equipment->devices)
            if (d.limit >= 0) out.push_back(d.id);
    return out;
}

}  // namespace

bool TechContext::full(int slot, u::TypeId t) const {
    const int limit = strike_limit(it, equipment, t);
    return limit >= 0 && game_data::is_strike_slot(slot) && count_equipped(soldiers, t) >= limit;
}

int count_for_launch(const u::PlatoonSoldiers& soldiers, u::TypeId e, const u::AttrTable& attr) {
    const uint32_t f = attr_flags(attr, e);
    if (f & kAttrItemMask) return count_equipped(soldiers, e);
    // count_slots_of_type_4b05d0(Zug, e, 1): wirksamer Typ e oder sein Gegenstück.
    const u::TypeId other = tid((f & kAttrFemale) ? e - 1 : e + 1);
    int n = 0;
    for (const int slot : soldiers.layout.strike_slots())
        if (const auto& s = soldiers[idx(slot)]) {
            const u::TypeId t = s->effective_type();
            n += (t == e || t == other) ? 1 : 0;
        }
    return n;
}

LaunchCheck check_launch(const u::PlatoonSoldiers& soldiers, const game_data::InterfaceTable& it,
                         const u::AttrTable& attr, SquadLimits limits) {
    LaunchCheck c;
    c.max_units = limits.max_units;
    c.max_leaders = limits.max_leaders;
    for (int i = 0; i < u::kTypeCount; ++i) {
        if (!it[idx(i)].mandatory) continue;
        const u::TypeId e = base_of(tid(i));
        if (!u::valid_type(e)) continue;
        if (count_for_launch(soldiers, e, attr) < it[idx(e)].mandatory_count) c.missing.push_back(tid(i));
    }
    for (const u::TypeId t : limited_types(it, limits.equipment))
        if (count_equipped(soldiers, t) > strike_limit(it, limits.equipment, t)) c.too_many.push_back(t);
    c.strike = count_strike_rank_slots(soldiers);
    for (const int slot : soldiers.layout.specialist_slots()) c.leaders += soldiers[idx(slot)] ? 1 : 0;
    // With a full reserve nobody can leave the team, not by AutoSelect and not by hand: it launches as it is.
    const bool fits = c.strike <= limits.max_units && c.leaders <= limits.max_leaders;
    c.ok = c.missing.empty() && c.too_many.empty() && (fits || first_free_reserve(soldiers) < 0);
    return c;
}

// Ausrüstungsbildschirm

namespace {

bool specialist(const u::Soldier& s, const u::AttrTable& attr) {
    return (attr_flags(attr, s.effective_type()) & u::kFlagSpecialist) != 0;
}

// Aufrüstbare Typen nur in der gültigen Fassung (entry_56d318_matches_4b17e0).
bool offered_variant(const u::PlatoonUpgrades& up, u::TypeId t) {
    return !u::find_upgrade(t) || u::is_current_variant(up, t);
}

// A research of a mod keeps a type back, except one the level demands.
bool held_back(const u::PlatoonUpgrades& up, const game_data::InterfaceTable& it, u::TypeId t) {
    return up.locked.contains(t) && !it[idx(t)].mandatory;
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
        if (!offered_variant(up, t) || held_back(up, it, t)) continue;
        out.push_back({t, false});
    }
    return out;
}

std::vector<EquipChoice> tech_choices(const u::Soldier& s, int slot, const TechContext& ctx) {
    std::vector<EquipChoice> out;
    if (specialist(s, ctx.attr)) return out;
    for (int i = 0; i < u::kTypeCount; ++i) {
        const u::TypeId t = tid(i);
        if ((attr_flags(ctx.attr, t) & 0xffu & 0x21u) != 0x21u) continue;  // record_with_flags_21_4b0cb0
        if (!ctx.it[idx(t)].tech) continue;                                // entry1c_if_state1_52b580
        if (!offered_variant(ctx.upgrades, t) || held_back(ctx.upgrades, ctx.it, t)) continue;
        bool blocked = ctx.full(slot, t);
        if (t == u::kHarnessType && (s.suit != u::kNoType || count_in(s, t) > 0)) blocked = true;  // 0xcb
        if ((t == 0xce || t == 0xcf || t == 0xcc || t == 0xcd) && count_in(s, t) > 0) blocked = true;
        out.push_back({t, blocked});
    }
    if (!ctx.equipment) return out;
    for (const u::ModDevice& d : ctx.equipment->devices)  // one of each per soldier
        if (d.fits(s.rank, slot, ctx.equipment->squads) && !ctx.upgrades.locked.contains(d.id))
            out.push_back({d.id, ctx.full(slot, d.id) || count_in(s, d.id) > 0});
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

bool equip_weapon(u::Soldier& s, u::ItemSlot drop, const u::LoadoutContext& ctx, Diagnostics* diag) {
    if (!u::is_weapon_place(drop.slot)) return false;
    return u::equip_item(s, drop, ctx, diag);
}

bool equip_tech(u::Soldier& s, int platoon_slot, u::ItemSlot drop, const TechContext& ctx) {
    if (!u::is_device_place(drop.slot)) return false;
    if (drop.slot >= u::kEquipmentSlots && !(ctx.equipment && ctx.equipment->open(drop.slot))) return false;
    const u::ModDevice* d = ctx.equipment ? ctx.equipment->device(drop.item) : nullptr;
    if (d ? !d->fits(s.rank, platoon_slot) : !u::valid_type(drop.item)) return false;
    if (ctx.full(platoon_slot, drop.item)) return false;
    s.item(drop.slot) = drop.item;  // mov [Soldat + Kennung * 4 - 0x1b0], Typ (0x523239)
    return true;
}

namespace {

// apply_defaults for one half only: the places that pick names keep what they hold.
template <typename Pick>
void defaults_keeping(u::Soldier& s, const u::LoadoutContext& ctx, Pick keep) {
    const u::Soldier before = s;
    u::apply_defaults(s, ctx);
    for (int place = 0; place < u::kPlaceCount; ++place)
        if (keep(place)) s.item(place) = before.item(place);
}

}  // namespace

void default_weapons(u::Soldier& s, const u::PlatoonUpgrades& up, const u::LoadoutContext& ctx) {
    defaults_keeping(s, ctx, u::is_device_place);  // 0x4b0420 ist der Waffenteil von apply_defaults
    u::revalidate_equipment(s, &up, ctx);
}

void default_tech(u::Soldier& s, const u::PlatoonUpgrades& up, const u::LoadoutContext& ctx) {
    defaults_keeping(s, ctx, u::is_weapon_place);  // 0x4b0490 ist der Technikteil von apply_defaults
    u::revalidate_equipment(s, &up, ctx);
}

// Zusammenstellen des Strike Teams

namespace {

constexpr uint32_t kAttrSpecialistMask = 0x11;  // find_active_entry_up_4b0cf0: beide Bits gesetzt
constexpr uint32_t kAttrMandatoryTech = 0x20;   // 0x521ae0: Byte +0x94 & 0x20
constexpr uint32_t kAttrMandatoryWeapon = 0x8;  // 0x521ae0: Byte +0x94 & 8
constexpr int kAutoSelectGuard = 256;           // Grenze je Schleife (ABWEICHUNG, Kopf in platoon_setup.h)

// Was die Schritte der automatischen Auswahl lesen und ändern.
struct AutoRun {
    u::PlatoonSoldiers& soldiers;
    const TeamContext& ctx;
    Diagnostics* diag = nullptr;
};

// Ein Durchgang einer Schleife der automatischen Auswahl: weiter oder Schritt beenden.
enum class Pass { Again, Stop };

using KeptCount = std::array<int, u::kTypeCount>;  // counter_inc_limited_5219c0 je Typ

int count_leader_slots(const u::PlatoonSoldiers& soldiers) {  // count_used_table23c_4b05b0
    int n = 0;
    for (const int slot : soldiers.layout.specialist_slots()) n += soldiers[idx(slot)] ? 1 : 0;
    return n;
}

void assign(u::Soldier& s, u::TypeId t, const TeamContext& ctx) {  // unit_slot_assign_4aeec0
    u::assign_type(s, {t, u::sex_of_face(s.face), &ctx.upgrades}, ctx.loadout);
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
    defaults_keeping(s, ctx.loadout, u::is_device_place);
}

void clear_marks(u::PlatoonSoldiers& soldiers) {  // array164_clear_flag2_521ab0
    for (auto& s : soldiers)
        if (s) s->flags &= ~static_cast<uint32_t>(u::kSoldierDead);
}

// entry1c_field_c_521a60: [mandatory] am Typ selbst, false für -1.
bool mandatory_at(const TeamContext& ctx, u::TypeId t) {
    return u::valid_type(t) && ctx.it[idx(t)].mandatory;
}

// Typ i ist Pflicht und hat das Attributbit (Spezialist, Technik oder Waffe).
bool mandatory_with(const TeamContext& ctx, int i, uint32_t flag) {
    const u::TypeId type = tid(i);
    return mandatory_at(ctx, type) && (attr_flags(ctx.loadout.attr, type) & flag);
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
        const int worst = worst_slot(soldiers, soldiers.layout.trooper_slots());
        const int free = first_free_reserve(soldiers);
        if (worst < 0 || free < 0) break;
        std::swap(soldiers[idx(worst)], soldiers[idx(free)]);
    }
    while (count_strike_rank_slots(soldiers) < ctx.max_units) {
        int free = -1;  // find_free_slot_36_4b0050(Zug, 1)
        for (const int slot : soldiers.layout.trooper_slots())
            if (!soldiers[idx(slot)]) {
                free = slot;
                break;
            }
        const int best = best_slot(soldiers, soldiers.layout.reserve_slots());
        if (free < 0 || best < 0) break;
        std::swap(soldiers[idx(free)], soldiers[idx(best)]);
    }
    // A mission can allow fewer specialists than the team carries over (mods): the last places go to the reserve.
    int leaders = 0;
    for (const int slot : soldiers.layout.specialist_slots())
        if (soldiers[idx(slot)] && ++leaders > ctx.max_leaders)
            move_soldier(soldiers, slot, first_free_reserve(soldiers), ctx);
}

// Erstes Stück von type in den Plätzen 36..53 ablegen (Kampfgeschirr: dazu die Vorgabewaffen); false ohne Stück.
bool remove_tech(u::PlatoonSoldiers& soldiers, u::TypeId type, const TeamContext& ctx) {
    for (const int slot : soldiers.layout.trooper_slots()) {
        auto& s = soldiers[idx(slot)];
        if (!s) continue;
        for (int e = 0; e < u::kPlaceCount; ++e) {
            if (s->item(e) != type) continue;
            if (type == u::kHarnessType) weapon_defaults(*s, ctx);
            s->item(e) = u::kNoType;
            // A weapon over its limit (only mods set one): back to the default weapons, without the limited one.
            if (u::is_weapon_place(e) && s->item(0) == u::kNoType) {
                weapon_defaults(*s, ctx);
                for (const int w : {0, 1})
                    if (s->item(w) == type) s->item(w) = u::kNoType;
            }
            return true;
        }
    }
    return false;
}

// Schritt 2: [tech] (and the limits of the mods) höchstens so oft wie genannt.
void auto_trim_tech(u::PlatoonSoldiers& soldiers, const TeamContext& ctx) {
    for (const u::TypeId type : limited_types(ctx.it, ctx.equipment)) {
        while (count_equipped(soldiers, type) > strike_limit(ctx.it, ctx.equipment, type)) {
            // Die Zählung nimmt beide Fassungen einer Aufrüstung, gesucht wird nur der genannte Typ (das Original
            // läuft dann endlos).
            if (!remove_tech(soldiers, type, ctx)) break;
        }
    }
}

// first_free_slot_23c_4b01e0(Zug, max_leaders): erster freier Führerplatz unter max_leaders, -1 ohne.
int free_leader_slot(const u::PlatoonSoldiers& soldiers, int max_leaders) {
    const std::span<const int> slots = soldiers.layout.specialist_slots();
    for (int k = 0; k < max_leaders && k < static_cast<int>(slots.size()); ++k) {
        const int slot = slots[static_cast<size_t>(k)];
        if (!soldiers[idx(slot)]) return slot;
    }
    return -1;
}

// Ein Führer, dessen eigene Ausbildung Pflicht und noch unter ihrer Zahl ist, behält sie (Merker Flag 2).
bool keeps_training(u::Soldier& s, const TeamContext& ctx, KeptCount& kept) {
    int row = s.effective_type();
    if (u::face_is_female(s.face)) --row;
    if (row < 0 || row >= u::kTypeCount || !ctx.it[idx(row)].mandatory ||
        kept[idx(row)] >= ctx.it[idx(row)].mandatory_count)
        return false;
    ++kept[idx(row)];
    s.flags |= u::kSoldierDead;  // behält seine Ausbildung
    return true;
}

// Ein Durchgang für den Pflicht-Spezialisten i: freier Führerplatz mit dem besten Reservisten, sonst den besten Führer
// umschulen.
Pass place_specialist(const AutoRun& r, int i, KeptCount& kept) {
    int slot = free_leader_slot(r.soldiers, r.ctx.max_leaders);
    if (slot >= 0) {
        const int best = best_slot(r.soldiers, r.soldiers.layout.reserve_slots());
        if (best < 0) {
            auto_select_note(r.diag, "kein Reservist für den Spezialisten " + std::to_string(i));
            return Pass::Stop;
        }
        std::swap(r.soldiers[idx(slot)], r.soldiers[idx(best)]);
    } else {
        slot = best_slot(r.soldiers, r.soldiers.layout.specialist_slots());
        if (slot < 0) return Pass::Stop;
        if (keeps_training(*r.soldiers[idx(slot)], r.ctx, kept)) return Pass::Again;
    }
    u::Soldier& s = *r.soldiers[idx(slot)];
    assign(s, tid(u::face_is_female(s.face) ? i + 1 : i), r.ctx);
    return Pass::Again;
}

// Schritt 3: Pflicht-Spezialisten auf die Führerplätze.
void auto_specialists(const AutoRun& r) {
    KeptCount kept{};
    for (int i = 0; i < u::kTypeCount; ++i) {
        if (!mandatory_with(r.ctx, i, u::kFlagSpecialist)) continue;
        for (int guard = 0; !count_reached(r.soldiers, r.ctx, tid(i)); ++guard) {
            if (r.ctx.max_leaders == 0 || guard >= kAutoSelectGuard) {
                auto_select_note(r.diag, "Pflicht-Spezialist " + std::to_string(i) + " nicht erfüllbar");
                break;
            }
            if (place_specialist(r, i, kept) == Pass::Stop) break;
        }
    }
}

// slot_index_with_unset_90_94_4b00a0: erster Soldat auf 36..53 mit freiem Technikplatz, nullptr ohne.
u::Soldier* open_tech_soldier(u::PlatoonSoldiers& soldiers) {
    for (const int slot : soldiers.layout.trooper_slots()) {
        auto& s = soldiers[idx(slot)];
        if (s && (s->equipment[2] == u::kNoType || s->equipment[3] == u::kNoType)) return &*s;
    }
    return nullptr;
}

// Ersten Technikplatz ohne Pflichtgegenstand mit v belegen; mit v auf beiden Plätzen ist der Soldat versorgt.
void replace_tech(u::Soldier& s, u::TypeId v, const TeamContext& ctx) {
    for (size_t e = 2; e < 4; ++e) {
        if (mandatory_at(ctx, s.equipment[e])) continue;
        if (s.equipment[e] == u::kHarnessType) weapon_defaults(s, ctx);
        s.equipment[e] = v;
        break;
    }
    if (s.equipment[2] == v && s.equipment[3] == v) s.flags |= u::kSoldierDead;
}

// Ein Durchgang für die Pflicht-Technik i (Fassung v): freier Technikplatz, sonst beim besten Soldaten.
Pass place_tech(const AutoRun& r, int i, u::TypeId v) {
    if (u::Soldier* open = open_tech_soldier(r.soldiers)) {
        open->equipment[open->equipment[2] == u::kNoType ? 2 : 3] = v;
        return Pass::Again;
    }
    const int best = best_slot(r.soldiers, r.soldiers.layout.trooper_slots());
    // best_slot liefert nur belegte Plätze.
    // NOLINTNEXTLINE(bugprone-unchecked-optional-access)
    if (best < 0 || (r.soldiers[idx(best)]->flags & u::kSoldierDead)) {
        auto_select_note(r.diag, "kein Technikplatz für Typ " + std::to_string(i));
        return Pass::Stop;
    }
    replace_tech(*r.soldiers[idx(best)], v, r.ctx);  // NOLINT(bugprone-unchecked-optional-access)
    return Pass::Again;
}

// Schritt 4: Pflicht-Technik.
void auto_mandatory_tech(const AutoRun& r) {
    for (int i = 0; i < u::kTypeCount; ++i) {
        if (!mandatory_with(r.ctx, i, kAttrMandatoryTech)) continue;
        const u::TypeId v = current_variant(r.ctx, tid(i));
        for (int guard = 0; !count_reached(r.soldiers, r.ctx, v); ++guard) {
            if (guard >= kAutoSelectGuard) {
                auto_select_note(r.diag, "Pflicht-Technik " + std::to_string(i) + " nicht erfüllbar");
                break;
            }
            if (place_tech(r, i, v) == Pass::Stop) break;
        }
    }
}

// slot_try_assign_row_4b00e0: erster Soldat auf 36..53 ohne Merker, der v tragen kann und dessen zweiter Waffenplatz
// frei ist (pass 1: auch belegt). Rückgabe: sein Platz oder -1.
int try_assign_weapon(u::PlatoonSoldiers& soldiers, u::TypeId v, int pass, const TeamContext& ctx) {
    for (const int slot : soldiers.layout.trooper_slots()) {
        auto& s = soldiers[idx(slot)];
        if (!s || (s->flags & u::kSoldierDead)) continue;
        if (u::check_item(*s, v, ctx.loadout) != u::EquipCheck::Ok) continue;
        if (s->equipment[1] != u::kNoType && pass != 1) continue;
        // find_slot_table88_4b1330 mit Typ 203: erster Platz mit dem Kampfgeschirr.
        int harness = -1;
        for (int e = 0; e < u::kEquipmentSlots && harness < 0; ++e)
            if (s->equipment[idx(e)] == u::kHarnessType) harness = e;
        if (harness == 1) {
            u::equip_item(*s, {v, 1}, ctx.loadout);
            return slot;
        }
        if (pass == 1) {
            u::equip_item(*s, {v, 0}, ctx.loadout);
            return slot;
        }
    }
    return -1;
}

// slot_with_4c_set_50_unset_4b19a0: erster Anzugträger ohne Spezialisten auf 36..53, nullptr ohne.
u::Soldier* suited_soldier(u::PlatoonSoldiers& soldiers) {
    for (const int slot : soldiers.layout.trooper_slots()) {
        auto& s = soldiers[idx(slot)];
        if (s && s->specialist == u::kNoType && s->suit != u::kNoType) return &*s;
    }
    return nullptr;
}

// Pflicht-Waffe i (Fassung v) vergeben, bis ihre Zahl erreicht ist.
void place_weapon(const AutoRun& r, int i, u::TypeId v) {
    int pass = 0;
    for (int guard = 0; !count_reached(r.soldiers, r.ctx, v); ++guard) {
        const int slot = guard < kAutoSelectGuard ? try_assign_weapon(r.soldiers, v, pass, r.ctx) : -1;
        if (slot >= 0) {
            // try_assign_weapon liefert nur belegte Plätze.
            r.soldiers[idx(slot)]->flags |= u::kSoldierDead;  // NOLINT(bugprone-unchecked-optional-access)
            continue;
        }
        if (pass == 0 && guard < kAutoSelectGuard) {
            pass = 1;
            continue;
        }
        // Ein Anzugträger ohne Spezialisten gibt den Anzug ab.
        u::Soldier* suited = suited_soldier(r.soldiers);
        if (!suited || guard >= kAutoSelectGuard) {
            auto_select_note(r.diag, "Pflicht-Waffe " + std::to_string(i) + " nicht erfüllbar");
            break;
        }
        reset_specialist(*suited, r.ctx);  // unit_reset_fields50_4c_notify_4b13c0
        reset_suit(*suited, r.ctx);
        suited->flags &= ~static_cast<uint32_t>(u::kSoldierDead);
        pass = 0;
    }
}

// Schritt 5: Pflicht-Waffen.
void auto_mandatory_weapons(const AutoRun& r) {
    for (int i = 0; i < u::kTypeCount; ++i) {
        if (!mandatory_with(r.ctx, i, kAttrMandatoryWeapon)) continue;
        place_weapon(r, i, current_variant(r.ctx, tid(i)));
    }
}

// Schritte 3 bis 5: nur die Pflicht aus [mandatory]; Flag 2 dient als Merker und wird je Schritt gelöscht.
void auto_mandatory(u::PlatoonSoldiers& soldiers, const TeamContext& ctx, Diagnostics* diag) {
    const AutoRun r{soldiers, ctx, diag};
    auto_specialists(r);
    clear_marks(soldiers);
    auto_mandatory_tech(r);
    clear_marks(soldiers);
    auto_mandatory_weapons(r);
    clear_marks(soldiers);
}

// Vom Führerplatz auf einen Platz 36..53: ein Soldat am Ziel übernimmt den Spezialisten, ein leeres Ziel nur unter
// max_units; der Gezogene verliert ihn. false an der Grenze.
bool leave_leader_slot(const u::PlatoonSoldiers& soldiers, u::Soldier& a, u::Soldier* b, const TeamContext& ctx) {
    if (!b) {
        if (count_strike_rank_slots(soldiers) >= ctx.max_units) return false;
    } else if (a.specialist != u::kNoType) {
        assign(*b, a.specialist, ctx);
    }
    reset_specialist(a, ctx);
    return true;
}

// Auf einen Führerplatz: der Gezogene bekommt den Spezialisten des dortigen Soldaten (der ihn verliert), bei leerem
// Platz den ersten möglichen (nur unter max_leaders). false an der Grenze.
bool enter_leader_slot(const u::PlatoonSoldiers& soldiers, u::Soldier& a, u::Soldier* b, const TeamContext& ctx) {
    if (b) {
        if (b->specialist != u::kNoType) assign(a, b->specialist, ctx);
        reset_specialist(*b, ctx);
        return true;
    }
    if (count_leader_slots(soldiers) >= ctx.max_leaders) return false;
    a.specialist = 0;
    step_specialist(a, 1, ctx);
    // ABWEICHUNG: Ohne möglichen Spezialisten bliebe im Original der Typ 0 stehen.
    if (a.specialist == 0) a.specialist = u::kNoType;
    return true;
}

}  // namespace

int worst_slot(const u::PlatoonSoldiers& soldiers, std::span<const int> slots) {
    int worst = -1;
    for (const int i : slots) {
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
    if (from == to || !soldiers.layout.has(from) || !soldiers.layout.has(to)) return false;
    auto& a = soldiers[idx(from)];
    auto& b = soldiers[idx(to)];
    if (!a) return false;
    u::Soldier* const target = b ? &*b : nullptr;
    if (!game_data::is_strike_slot(to)) {
        if (game_data::is_specialist_slot(from)) reset_specialist(*a, ctx);  // 0x2c
    } else if (game_data::is_specialist_slot(from)) {
        if (!game_data::is_specialist_slot(to) && !leave_leader_slot(soldiers, *a, target, ctx)) return false;
    } else if (game_data::is_specialist_slot(to)) {
        if (!enter_leader_slot(soldiers, *a, target, ctx)) return false;
    } else if (game_data::is_reserve_slot(from) && !b && count_strike_rank_slots(soldiers) >= ctx.max_units) {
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
        return !check_launch(s, ctx.it, ctx.loadout.attr, {ctx.max_units, ctx.max_leaders, ctx.equipment})
                    .missing.empty();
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
