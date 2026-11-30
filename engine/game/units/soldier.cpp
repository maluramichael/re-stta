#include "game/units/soldier.h"

#include "data/scan.h"
#include "game/units/loadout.h"
#include "game/units/rank_table.h"

#include <cmath>
#include <cstdio>

namespace restta::game::units {

namespace {

constexpr std::string_view kNullType = "NULL";  // 0x56da1c
constexpr float kScaleBase = 105.0f;            // 0x55c840
constexpr float kScaleStep = 0.01f;             // 0x55c370
constexpr int kReserveFirstSlot = 54;           // fn_4afa00: Plätze 0x36..0x38
constexpr int kReserveLastSlot = 56;

void note(Diagnostics* diag, std::string code, std::string text) {
    if (diag) diag->push_back(Diagnostic{0, std::move(code), std::move(text)});
}

std::string cap_name(std::string_view name, Diagnostics* diag) {
    if (name.size() <= static_cast<size_t>(kSoldierNameMax)) return std::string(name);
    note(diag, "name", "Name länger als 63 Zeichen, gekürzt");
    return std::string(name.substr(0, static_cast<size_t>(kSoldierNameMax)));
}

TypeId type_from_name(const std::string& name, const game_data::UnitTypeLookup& types, Diagnostics* diag) {
    const auto idx = types.index_of(name);
    if (idx && valid_type(*idx)) return static_cast<TypeId>(*idx);
    // unit_type_index_by_name_49b890 liefert -1 ohne Meldung; "NULL" ist der Normalfall für "keiner".
    if (name != kNullType) note(diag, "typname", "unbekannter Typname " + name);
    return kNoType;
}

std::string_view type_name(TypeId t, const game_data::UnitTypeLookup& types) {
    if (t == kNoType) return kNullType;
    const std::string_view n = types.name_of(t);
    return n.empty() ? kNullType : n;  // ABWEICHUNG siehe soldier.h
}

void append_int(std::string& out, int32_t v) {
    char buf[16];
    const int n = std::snprintf(buf, sizeof buf, " %d", v);
    out.append(buf, static_cast<size_t>(n));
}

// "%f" der CRT: sechs Nachkommastellen, gerundet. Für die Werte der Spielstände (Betrag unter 1e17) liefern die CRT
// des Originals und heutige Laufzeiten dieselben Ziffern.
// ABWEICHUNG: Nicht endliche Werte werden 0.000000 (VC6 schreibt "1.#QNAN0", das der eigene Leser als 1 liest und
// danach mit weniger als 29 Feldern abbricht).
void append_float(std::string& out, float v) {
    if (!std::isfinite(v)) v = 0.0f;
    char buf[80];
    const int n = std::snprintf(buf, sizeof buf, " %f", static_cast<double>(v));
    for (int i = 0; i < n; ++i)
        if (buf[i] == ',') buf[i] = '.';  // Dezimalzeichen unabhängig vom Gebietsschema
    out.append(buf, static_cast<size_t>(n));
}

}  // namespace

TypeId Soldier::effective_type() const {
    if (specialist != kNoType) return specialist;
    if (suit != kNoType) return suit;
    return base;
}

SoldierStats attr_block(const AttrRecord& r) {
    const AttrStats& a = r.stats;
    return {a.str, a.acc, a.range, a.hp, a.spd, a.psi, a.arm};
}

SoldierStats effective_stats(const Soldier& s, const AttrTable& attr) {
    SoldierStats out = s.stats;
    if (s.suit == kNoType && s.specialist == kNoType) return out;
    const TypeId extra = s.specialist == kNoType ? s.suit : s.specialist;
    const SoldierStats add = attr_block(attr[extra]);
    for (int i = 0; i < kSoldierStatCount; ++i)
        out[static_cast<size_t>(i)] = out[static_cast<size_t>(i)] + add[static_cast<size_t>(i)];  // floats7_add_4b13e0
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

void apply_ranks(Soldier& s, int target_rank, const PromoteTable& promote) {
    while (s.rank < target_rank) {
        ++s.rank;
        const auto& gain = promote.gain(s.rank);
        for (int k = 0; k < kSoldierStatCount; ++k)
            s.stats[static_cast<size_t>(k)] = gain[static_cast<size_t>(k)] + s.stats[static_cast<size_t>(k)];
    }
    s.level = level_for_experience(s.experience).level;
}

void reset_level(Soldier& s, const PromoteTable& promote) {
    s.experience = first_level_of_rank(s.rank).xp_threshold;
    s.level = level_for_experience(s.experience).level;
    s.rank = 0;
    apply_ranks(s, level_for_experience(s.experience).rank, promote);  // promote_to_table_level_4ae680
}

Soldier new_soldier(const SoldierTables& t, MsvcRand& rng) {
    Soldier s;  // Name "Name", +0x40 = 0, Grundtyp 122, Anzug und Spezialist -1, Gesicht 22, Rang 0
    copy_scaled_stats(s, t.attr, stat_scale(rng));
    reset_level(s, t.promote);
    const LoadoutContext ctx{t.attr, t.catalog, {}};
    assign_type(s, kDefaultSoldierType, false, ctx, nullptr);  // Grundtyp ist gesetzt, female ohne Wirkung
    return s;
}

Soldier make_soldier(TypeId type, int rank, int face, std::string_view name, const SoldierTables& t, MsvcRand& rng) {
    Soldier s = new_soldier(t, rng);
    if (!name.empty()) s.name = cap_name(name, nullptr);
    s.face = face;
    s.rank = rank;
    const LoadoutContext ctx{t.attr, t.catalog, {}};
    assign_type(s, type, false, ctx, nullptr);  // Grundtyp ist gesetzt (122 aus new_soldier), female ohne Wirkung
    copy_scaled_stats(s, t.attr, stat_scale(rng));
    reset_level(s, t.promote);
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

Result<Soldier> parse_unit_value(std::string_view value, const game_data::UnitTypeLookup& types, Diagnostics* diag) {
    Soldier s;
    std::string name;
    int32_t flags = 0;
    std::array<std::string, 7> names;
    data::Scanner sc(value);
    sc.quoted(name).space().i32(flags);
    for (float& f : s.stats) sc.space().f32(f);
    sc.space().i32(s.rank).space().i32(s.kills).space().i32(s.experience).space().i32(s.missions).space().i32(s.face);
    for (std::string& n : names) sc.space().word(n);
    for (int32_t& a : s.awards) sc.space().i32(a);
    if (sc.result() != kUnitLineFields)
        return Error{"Unit-Zeile: " + std::to_string(sc.result()) + " von 29 Feldern (Meldung 0x56d55c)"};

    s.name = cap_name(name, diag);
    s.flags = static_cast<uint32_t>(flags);
    s.base = type_from_name(names[0], types, diag);
    s.suit = type_from_name(names[1], types, diag);
    s.specialist = type_from_name(names[2], types, diag);
    for (int i = 0; i < kEquipmentSlots; ++i)
        s.equipment[static_cast<size_t>(i)] = type_from_name(names[static_cast<size_t>(3 + i)], types, diag);
    if (s.base == kNoType && s.suit == kNoType && s.specialist == kNoType)
        note(diag, "0x56d644", "kein gültiger Typ für den Soldaten");
    if (s.base == kNoType) note(diag, "0x56d5e0", "kein gültiger Grundtyp für den Soldaten");
    s.level = level_for_experience(s.experience).level;
    return s;
}

std::string format_unit_value(const Soldier& s, const game_data::UnitTypeLookup& types, Diagnostics* diag) {
    const std::string_view n_base = type_name(s.base, types);
    const std::string_view n_suit = type_name(s.suit, types);
    const std::string_view n_spec = type_name(s.specialist, types);
    if (n_base == kNullType && n_suit == kNullType && n_spec == kNullType)
        note(diag, "0x56d9f4", "Typname zur Kennung fehlt");
    if (n_base == kNullType) note(diag, "0x56d9d8", "kein Grundtyp");

    std::string out;
    out.reserve(256);
    out += '"';
    out += s.name;
    out += '"';
    append_int(out, static_cast<int32_t>(s.flags));
    for (float f : s.stats) append_float(out, f);
    append_int(out, s.rank);
    append_int(out, s.kills);
    append_int(out, s.experience);
    append_int(out, s.missions);
    append_int(out, s.face);
    for (std::string_view n : {n_base, n_suit, n_spec}) {
        out += ' ';
        out += n;
    }
    for (TypeId e : s.equipment) {
        out += ' ';
        out += type_name(e, types);
    }
    for (int32_t a : s.awards) append_int(out, a);
    return out;
}

bool saved_as_empty(const Soldier& s) { return (s.flags & kSoldierNotSaved) != 0 || s.name.empty(); }

void prepare_for_save(Soldier& s, int slot, bool female) {
    s.flags &= kSoldierSaveMask;
    if (slot >= kReserveFirstSlot && slot <= kReserveLastSlot && s.base == kNoType)
        s.base = static_cast<TypeId>(kReserveBaseType + (female ? 1 : 0));
}

}  // namespace restta::game::units
