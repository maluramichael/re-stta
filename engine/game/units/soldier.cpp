#include "game/units/soldier.h"

#include "core/files.h"
#include "game/units/loadout.h"
#include "game/units/rank_table.h"
#include "game_data/platoon_layout.h"

#include <algorithm>
#include <string>
#include <tuple>
#include <utility>

namespace restta::game::units {

namespace {

constexpr float kScaleBase = 105.0f;  // 0x55c840
constexpr float kScaleStep = 0.01f;   // 0x55c370

// Indizes in SavedUnit::ints_a und type_names (Feldfolge der Unit-Zeile, soldier.h).
enum IntA : size_t { kRank, kKills, kExperience, kMissions, kFace };
enum TypeField : size_t { kBase, kSuit, kSpecialist, kEquipment0 };
static_assert(std::tuple_size_v<decltype(game_data::SavedUnit::ints_a)> == 5);
static_assert(std::tuple_size_v<decltype(game_data::SavedUnit::type_names)> == 3 + kEquipmentSlots);
static_assert(std::tuple_size_v<decltype(game_data::SavedUnit::ints_b)> == kAwardCount);
static_assert(std::tuple_size_v<decltype(game_data::SavedUnit::values)> == kSoldierStatCount);

void note(Diagnostics* diag, std::string_view code, std::string text) {
    if (diag) diag->push_back(Diagnostic{0, std::string(code), std::move(text)});
}

std::string slot_prefix(int slot) {
    return "Unit" + std::to_string(slot) + ": ";
}

std::string cap_name(std::string_view name, Diagnostics* diag, const std::string& prefix = {}) {
    if (name.size() <= static_cast<size_t>(kSoldierNameMax)) return std::string(name);
    note(diag, kSoldierDiagNameCut, prefix + "Name länger als 63 Zeichen, gekürzt");
    return std::string(name.substr(0, static_cast<size_t>(kSoldierNameMax)));
}

TypeId type_from_name(const std::string& name, const game_data::UnitTypeLookup& types, Diagnostics* diag,
                      const std::string& prefix) {
    // "NULL" ist kein Typname, unit_type_index_by_name_49b890 liefert dafür -1 wie für jeden unbekannten Namen.
    if (files::iequals(name, game_data::kNoTypeName)) return kNoType;
    const auto idx = types.index_of(name);
    if (idx && valid_type(*idx)) return static_cast<TypeId>(*idx);
    note(diag, kSoldierDiagTypeName, prefix + "unbekannter Typname " + name);
    return kNoType;
}

std::string type_name(TypeId t, const game_data::UnitTypeLookup& types, Diagnostics* diag) {
    if (t == kNoType) return std::string(game_data::kNoTypeName);
    const std::string_view n = valid_type(t) ? types.name_of(t) : std::string_view();
    if (!n.empty()) return std::string(n);
    // ABWEICHUNG siehe soldier.h (to_saved).
    note(diag, kSoldierDiagBadType, "Typ " + std::to_string(t) + " ohne Namen, geschrieben als NULL");
    return std::string(game_data::kNoTypeName);
}

}  // namespace

TypeId Soldier::effective_type() const {
    if (specialist != kNoType) return specialist;
    if (suit != kNoType) return suit;
    return base;
}

std::vector<const ModDevice*> acting_devices(const Soldier& s, const EquipmentRules& rules) {
    std::vector<const ModDevice*> out;
    for (int place = 0; place < kPlaceCount; ++place) {
        if (!rules.open(place)) continue;
        if (const ModDevice* d = rules.device(s.item(place));
            d && (!d->leader_only || is_squad_leader(s.slot, rules.squads)))
            out.push_back(d);
    }
    return out;
}

SoldierStats attr_block(const AttrRecord& r) {
    const AttrStats& a = r.stats;
    return {a.str, a.acc, a.range, a.hp, a.spd, a.psi, a.arm};
}

namespace {

// Percent of every device that reaches the soldier, added up per stat: the own ones and those of squad mates.
void add_devices(SoldierStats& out, const Soldier& s, const Gear& gear) {
    const EquipmentRules& rules = *gear.rules;
    std::vector<const ModDevice*> acting = acting_devices(s, rules);
    SoldierStats percent{};
    for (const ModDevice* d : acting)
        for (size_t i = 0; i < percent.size(); ++i) percent[i] += d->percent[i];
    // acc and range are read on every shot; the other stats are fixed when the unit appears.
    for (const TypeId t : gear.from_squad) {
        const ModDevice* d = rules.device(t);
        if (!d || std::find(acting.begin(), acting.end(), d) != acting.end()) continue;
        acting.push_back(d);
        for (const SoldierStat shared : {SoldierStat::Acc, SoldierStat::Range})
            percent[static_cast<size_t>(shared)] += d->percent[static_cast<size_t>(shared)];
    }
    for (size_t i = 0; i < percent.size(); ++i) out[i] *= 1.0f + percent[i] * 0.01f;
}

// What the Unit line cannot hold goes into the engine's [MODDATA] section under a name no mod folder can have: mod
// devices on places 0..3 (the line says NULL there) and everything on places 4..7. Key: the place, value: the type name
// or "<mod>:<id>".
constexpr const char* kPlacesData = ".equipment";

void read_places(Soldier& s, const game_data::UnitTypeLookup& types, Diagnostics* diag, const std::string& prefix) {
    const auto found = s.mod_data.find(kPlacesData);
    if (found == s.mod_data.end()) return;
    for (const auto& [key, value] : found->second) {
        if (key.size() != 1 || key[0] < '0' || key[0] >= '0' + kPlaceCount) continue;
        const int place = key[0] - '0';
        if (s.item(place) != kNoType) continue;  // the line wins
        s.item(place) =
            value.find(':') == std::string::npos ? type_from_name(value, types, diag, prefix) : mod_item_id(value);
    }
    s.mod_data.erase(found);
}

void write_places(const Soldier& s, game_data::SavedUnit& u, const game_data::UnitTypeLookup& types,
                  Diagnostics* diag) {
    u.mod_data.erase(kPlacesData);
    for (int place = 0; place < kPlaceCount; ++place) {
        const TypeId t = s.item(place);
        if (is_mod_item(t))
            u.mod_data[kPlacesData][std::to_string(place)] = std::string(mod_item_key(t));
        else if (place >= kEquipmentSlots && t != kNoType)
            u.mod_data[kPlacesData][std::to_string(place)] = type_name(t, types, diag);
    }
}

}  // namespace

SoldierStats effective_stats(const Soldier& s, const AttrTable& attr, const CareerRules* career, const Gear& gear) {
    SoldierStats out = s.stats;
    if (s.suit != kNoType || s.specialist != kNoType) {
        const TypeId worn = s.specialist == kNoType ? s.suit : s.specialist;
        const SoldierStats add = attr_block(attr[worn]);
        for (size_t i = 0; i < out.size(); ++i) out[i] = out[i] + add[i];  // floats7_add_4b13e0
    }
    apply_bonus(out, bonus_of({s.rank, s.awards, s.mod_data}, career));
    if (gear.rules) add_devices(out, s, gear);
    return out;
}

float stat_scale(MsvcRand& rng) {
    const int r = rng.next() % 10;
    return (kScaleBase - static_cast<float>(r)) * kScaleStep;
}

void copy_scaled_stats(Soldier& s, const AttrTable& attr, float scale) {
    const SoldierStats block = attr_block(attr[s.base]);
    for (int i = 0; i < kSoldierStatCount; ++i) s.stats[static_cast<size_t>(i)] = scale * block[static_cast<size_t>(i)];
}

void apply_ranks(Soldier& s, int target_rank, const PromoteTable& promote, const CareerRules* career) {
    while (s.rank < target_rank) {
        ++s.rank;
        const auto& gain = promote.gain(s.rank);
        for (int k = 0; k < kSoldierStatCount; ++k)
            s.stats[static_cast<size_t>(k)] = gain[static_cast<size_t>(k)] + s.stats[static_cast<size_t>(k)];
    }
    s.level = level_of(s.experience, career);
}

void reset_level(Soldier& s, const PromoteTable& promote, const CareerRules* career) {
    s.experience = rank_xp(s.rank, career);
    s.level = level_of(s.experience, career);
    s.rank = 0;
    const int rank = std::min(rank_for_experience(s.experience, career), kRankCount - 1);
    apply_ranks(s, rank, promote, career);  // promote_to_table_level_4ae680
}

Soldier new_soldier(const SoldierTables& t, MsvcRand& rng) {
    Soldier s;  // Name "Name", +0x40 = 0, Grundtyp 122, Anzug und Spezialist -1, Gesicht 22, Rang 0
    copy_scaled_stats(s, t.attr, stat_scale(rng));
    reset_level(s, t.promote, t.career);
    const LoadoutContext ctx{t.attr, t.catalog, {}};
    assign_type(s, {kDefaultSoldierType, Sex::Male, nullptr}, ctx);  // Grundtyp ist gesetzt, sex ohne Wirkung
    return s;
}

Soldier make_soldier(const SoldierSpec& spec, const SoldierTables& t, MsvcRand& rng) {
    Soldier s = new_soldier(t, rng);
    if (!spec.name.empty()) s.name = cap_name(spec.name, nullptr);
    s.face = spec.face;
    s.rank = spec.rank;
    const LoadoutContext ctx{t.attr, t.catalog, {}};
    // Grundtyp ist gesetzt (122 aus new_soldier), sex ohne Wirkung.
    assign_type(s, {spec.type, Sex::Male, nullptr}, ctx);
    copy_scaled_stats(s, t.attr, stat_scale(rng));
    reset_level(s, t.promote, t.career);
    apply_defaults(s, ctx);
    return s;
}

RecruitRoll roll_recruit(MsvcRand& rng) {
    RecruitRoll r;
    r.female = (rng.next() & 1) != 0;  // rand() % 2, rand() ist nie negativ
    r.face = r.female ? rng.next() % 22 + 84 : rng.next() % 60 + 22;
    r.type = static_cast<TypeId>(kDefaultSoldierType + (r.female ? 1 : 0));
    return r;
}

Soldier soldier_from_saved(const game_data::SavedUnit& u, int slot, const game_data::UnitTypeLookup& types,
                           Diagnostics* diag) {
    const std::string prefix = slot_prefix(slot);
    Soldier s;
    s.name = cap_name(u.name, diag, prefix);
    s.slot = slot;
    s.flags = u.flags;
    s.stats = u.values;
    s.rank = u.ints_a[kRank];
    s.kills = u.ints_a[kKills];
    s.experience = u.ints_a[kExperience];
    s.missions = u.ints_a[kMissions];
    s.face = u.ints_a[kFace];
    s.base = type_from_name(u.type_names[kBase], types, diag, prefix);
    s.suit = type_from_name(u.type_names[kSuit], types, diag, prefix);
    s.specialist = type_from_name(u.type_names[kSpecialist], types, diag, prefix);
    for (size_t i = 0; i < static_cast<size_t>(kEquipmentSlots); ++i)
        s.equipment[i] = type_from_name(u.type_names[kEquipment0 + i], types, diag, prefix);
    s.awards = u.ints_b;
    // Meldungen wie fn_4af440: erst 0x56d644 (alle drei -1), dann unabhängig davon 0x56d5e0 (Grundtyp -1).
    if (s.base == kNoType && s.suit == kNoType && s.specialist == kNoType)
        note(diag, game_data::kPltDiagNoTypes, prefix + "kein gültiger Typ für den Soldaten (0x56d644)");
    if (s.base == kNoType) note(diag, game_data::kPltDiagNoBase, prefix + "kein gültiger Grundtyp (0x56d5e0)");
    s.level = level_for_experience(s.experience).level;
    s.mod_data = u.mod_data;
    read_places(s, types, diag, prefix);
    return s;
}

game_data::SavedUnit to_saved(const Soldier& s, const game_data::UnitTypeLookup& types, Diagnostics* diag) {
    game_data::SavedUnit u;
    u.name = s.name;
    u.flags = s.flags;
    u.values = s.stats;
    u.ints_a[kRank] = s.rank;
    u.ints_a[kKills] = s.kills;
    u.ints_a[kExperience] = s.experience;
    u.ints_a[kMissions] = s.missions;
    u.ints_a[kFace] = s.face;
    u.type_names[kBase] = type_name(s.base, types, diag);
    u.type_names[kSuit] = type_name(s.suit, types, diag);
    u.type_names[kSpecialist] = type_name(s.specialist, types, diag);
    for (size_t i = 0; i < static_cast<size_t>(kEquipmentSlots); ++i)
        u.type_names[kEquipment0 + i] = type_name(is_mod_item(s.equipment[i]) ? kNoType : s.equipment[i], types, diag);
    u.ints_b = s.awards;
    // fn_4afa00 vergleicht die Namen mit "NULL" (ohne Groß-/Kleinschreibung) und meldet nur, geschrieben wird trotzdem.
    auto is_null = [&](size_t k) { return files::iequals(u.type_names[k], game_data::kNoTypeName); };
    if (is_null(kBase) && is_null(kSuit) && is_null(kSpecialist))
        note(diag, kSoldierDiagSaveNoTypes, "Typname zur Kennung fehlt (0x56d9f4)");
    if (is_null(kBase)) note(diag, kSoldierDiagSaveNoBase, "kein Grundtyp (0x56d9d8)");
    u.mod_data = s.mod_data;
    write_places(s, u, types, diag);
    return u;
}

std::optional<game_data::SavedUnit> save_slot(Soldier& s, SaveSlot at, const game_data::UnitTypeLookup& types,
                                              Diagnostics* diag) {
    const int slot = at.slot;
    // fn_4afa00: Platz leer, wenn kein Satz, Bit 2 in +0x44 oder Name leer; dann "Unit%d=" (0x56d968).
    if ((s.flags & kSoldierNotSaved) != 0 || s.name.empty()) return std::nullopt;
    s.flags &= game_data::kSavedFlagsMask;  // u+0x44 &= 0x21a, bleibt am Soldaten
    if (game_data::is_specialist_slot(slot) && s.base == kNoType)
        s.base = static_cast<TypeId>(kReserveBaseType + (at.sex == Sex::Female ? 1 : 0));  // 0x4aeab0(u) + 0x74
    Diagnostics own;
    game_data::SavedUnit u = to_saved(s, types, diag ? &own : nullptr);
    if (diag) {
        const std::string prefix = slot_prefix(slot);
        for (Diagnostic& d : own) {
            d.text = prefix + d.text;
            diag->push_back(std::move(d));
        }
    }
    return u;
}

PlatoonSoldiers soldiers_from_platoon(const game_data::PlatoonFile& p, const game_data::UnitTypeLookup& types,
                                      Diagnostics* diag, const PlatoonRead& read) {
    PlatoonSoldiers out;
    out.layout = read.layout;
    for (int i = 0; i < game_data::kPlatoonSlotCapacity; ++i) {
        const auto& u = p.units[static_cast<size_t>(i)];
        if (!u || !read.layout.has(i)) continue;
        Soldier& s = out[static_cast<size_t>(i)].emplace(soldier_from_saved(*u, i, types, diag));
        s.level = level_of(s.experience, read.career);
    }
    return out;
}

void soldiers_to_platoon(PlatoonSoldiers& soldiers, game_data::PlatoonFile& out, const PlatoonWrite& w) {
    for (int i = 0; i < game_data::kPlatoonSlotCapacity; ++i) {
        if (!soldiers.layout.has(i)) continue;
        auto& s = soldiers[static_cast<size_t>(i)];
        auto& slot = out.units[static_cast<size_t>(i)];
        slot.reset();
        if (!s) continue;
        // Gesicht nur fragen, wenn save_slot es braucht (Plätze 54..56 ohne Grundtyp).
        const bool needs_female = game_data::is_specialist_slot(i) && s->base == kNoType;
        const bool female = needs_female && w.face_female && w.face_female(s->face);
        slot = save_slot(*s, {i, sex_from(female)}, w.types, w.diag);
    }
}

}  // namespace restta::game::units
