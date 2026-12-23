// Tests für game/units/soldier (Soldat, Werteblock 0x4b04e0/0x4b1430, Anlegen 0x4aef70/0x4aeff0, Soldat aus und nach
// game_data::SavedUnit wie fn_4af440/fn_4afa00). Erfundene Typen und Namen; die Spielstände der Installation nur zur
// Laufzeit (RESTTA_DATA). Den Rundlauf ganzer Spielstände prüft test_platoon_soldier.cpp.
#include "test.h"

#include "core/files.h"
#include "core/random.h"
#include "exe_image.h"
#include "game/units/attr_table.h"
#include "game/units/loadout.h"
#include "game/units/promote_table.h"
#include "game/units/rank_table.h"
#include "game/units/soldier.h"
#include "game_data/platoon_file.h"
#include "game_data/unit_type_lookup.h"

#include <array>
#include <optional>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::game::units;

namespace {

// Geschlecht für save_slot.
constexpr Sex kFemale = Sex::Female;
constexpr Sex kMale = Sex::Male;

std::string upper(std::string_view s) {
    std::string u(s);
    for (char& c : u)
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    return u;
}

// Erfundener Katalog: Name "TYPE_<n>" für jeden Index, ohne Groß-/Kleinschreibung.
class FakeLookup : public game_data::UnitTypeLookup {
public:
    FakeLookup() {
        for (int i = 0; i < kTypeCount; ++i) names_.push_back("TYPE_" + std::to_string(i));
    }
    std::optional<int> index_of(std::string_view name) const override {
        const std::string u = upper(name);
        for (size_t i = 0; i < names_.size(); ++i)
            if (names_[i] == u) return static_cast<int>(i);
        return std::nullopt;
    }
    std::string_view name_of(int index) const override {
        return index >= 0 && index < kTypeCount ? std::string_view(names_[static_cast<size_t>(index)]) : "";
    }

private:
    std::vector<std::string> names_;
};

// Typnamen aus dem Katalog 0x58e9f0 der Exe (nur im Test, +0x00 zeigt auf den Namen).
class ExeLookup : public game_data::UnitTypeLookup {
public:
    explicit ExeLookup(const test::ExeImage& exe) {
        for (int i = 0; i < kTypeCount; ++i)
            names_.push_back(exe.cstring(exe.u32(0x58e9f0 + static_cast<uint32_t>(i) * 32)));
    }
    std::optional<int> index_of(std::string_view name) const override {
        const std::string u = upper(name);
        for (size_t i = 0; i < names_.size(); ++i)
            if (upper(names_[i]) == u) return static_cast<int>(i);
        return std::nullopt;
    }
    std::string_view name_of(int index) const override {
        return index >= 0 && index < kTypeCount ? std::string_view(names_[static_cast<size_t>(index)]) : "";
    }

private:
    std::vector<std::string> names_;
};

std::string f6(float v) {
    return game_data::format_crt_f6(v);
}

bool has_code(const Diagnostics& d, std::string_view code) {
    for (const auto& x : d)
        if (x.code == code) return true;
    return false;
}

// Erfundene Welt: 122 Grundtyp (Tragepunkte 0b111, Vorgabewaffe 190), 190 Waffe (Bit 0), 92 Anzug (Class 1),
// 116 Spezialist.
struct World {
    AttrTable attr;
    LoadoutCatalog catalog;
    PromoteTable promote;

    World() {
        auto set = [&](TypeId id, uint32_t flags, std::array<float, 7> stats) {
            AttrRecord& r = attr.rows[static_cast<size_t>(id)];
            r.id = id;
            r.flags = flags;
            // Reihenfolge der Parameter wie der Soldatenblock: STR, ACC, RANGE, HP, SPD, PSI, ARM.
            r.stats.str = stats[0];
            r.stats.acc = stats[1];
            r.stats.range = stats[2];
            r.stats.hp = stats[3];
            r.stats.spd = stats[4];
            r.stats.psi = stats[5];
            r.stats.arm = stats[6];
            attr.present[static_cast<size_t>(id)] = true;
        };
        set(122, kFlagTerran, {20, 21, 80, 50, 30, 22, 1});
        set(123, kFlagTerran, {19, 20, 79, 49, 29, 21, 0});
        set(190, kFlagPlayerItem | kFlagWeapon, {});
        set(92, kFlagSuit, {5, 6, 7, 8, 9, 10, 11});
        attr.rows[92].class_index = 1;
        set(116, kFlagSpecialist, {100, 200, 300, 400, 500, 600, 700});
        attr.rows[190].grade_needed = 1;
        catalog.types[122].hardpoints = 7;
        catalog.types[122].default_weapons = {190, kNoType};
        catalog.types[123].hardpoints = 7;
        catalog.types[190].hardpoints = 1;
        catalog.types[92].hardpoints = 5;
        catalog.types[116].hardpoints = 15;
        promote.rows[1] = {10, 10, 10, 10, 0, 10, 0};
        promote.rows[2] = {1, 2, 3, 4, 5, 6, 7};
    }
    SoldierTables tables() const { return {attr, catalog, promote}; }
};

// Satz der erfundenen Zeile
//   "Max Muster" 0 19.400000 19.400000 77.599998 48.500000 29.099998 19.400000 0.000000 0 3 120 2 23 TYPE_122 NULL
//   NULL TYPE_190 NULL TYPE_203 NULL 1 0 0 0 0 2 0 0
// so, wie game_data::parse_platoon ihn liefert.
game_data::SavedUnit saved_line() {
    game_data::SavedUnit u;
    u.name = "Max Muster";
    u.flags = 0;
    u.values = {19.4f, 19.4f, 77.599998f, 48.5f, 29.099998f, 19.4f, 0.0f};
    u.ints_a = {0, 3, 120, 2, 23};
    u.type_names = {"TYPE_122", "NULL", "NULL", "TYPE_190", "NULL", "TYPE_203", "NULL"};
    u.ints_b = {1, 0, 0, 0, 0, 2, 0, 0};
    return u;
}

}  // namespace

TEST("game: MSVC-Zufall mit Saat 1 wie crt_rand_54e0bf") {
    MsvcRand r(1);
    CHECK_EQ(r.next(), 41);
    CHECK_EQ(r.next(), 18467);
    CHECK_EQ(r.next(), 6334);
    CHECK_EQ(r.next(), 26500);
    CHECK_EQ(r.next(), 19169);
}

TEST("game: Zufallsfaktor des Werteblocks 0.96 bis 1.05 wie 0x4b04e0") {
    MsvcRand r(12345);
    for (int i = 0; i < 1000; ++i) {
        MsvcRand copy = r;
        const int k = copy.next() % 10;
        const float s = stat_scale(r);
        CHECK_EQ(s, (105.0f - static_cast<float>(k)) * 0.01f);
        CHECK(s >= 0.96f - 1e-6f && s <= 1.05f + 1e-6f);
        CHECK_EQ(r.state(), copy.state());  // genau ein rand()
    }
    // 0.97 (rand() % 10 == 8) mal 20, 80, 50, 30 schreibt "%f" wie die Spielstände: 19.400000 77.599998 48.500000
    // 29.099998.
    const float s97 = (105.0f - 8.0f) * 0.01f;
    CHECK_EQ(f6(s97 * 20.0f), std::string("19.400000"));
    CHECK_EQ(f6(s97 * 80.0f), std::string("77.599998"));
    CHECK_EQ(f6(s97 * 50.0f), std::string("48.500000"));
    CHECK_EQ(f6(s97 * 30.0f), std::string("29.099998"));
}

TEST("game: Werteblock in Soldatenreihenfolge wie 0x4b1430") {
    const World w;
    const SoldierStats b = attr_block(w.attr[122]);
    CHECK_EQ(b[static_cast<size_t>(SoldierStat::Str)], 20.0f);
    CHECK_EQ(b[static_cast<size_t>(SoldierStat::Acc)], 21.0f);
    CHECK_EQ(b[static_cast<size_t>(SoldierStat::Range)], 80.0f);
    CHECK_EQ(b[static_cast<size_t>(SoldierStat::Hp)], 50.0f);
    CHECK_EQ(b[static_cast<size_t>(SoldierStat::Spd)], 30.0f);
    CHECK_EQ(b[static_cast<size_t>(SoldierStat::Psi)], 22.0f);
    CHECK_EQ(b[static_cast<size_t>(SoldierStat::Arm)], 1.0f);
}

TEST("game: wirksamer Typ und wirksame Werte wie 0x4aea90 und 0x4b1470") {
    const World w;
    Soldier s;
    s.stats = {1, 2, 3, 4, 5, 6, 7};
    CHECK_EQ(s.effective_type(), TypeId{122});
    CHECK(effective_stats(s, w.attr) == s.stats);
    s.suit = 92;
    CHECK_EQ(s.effective_type(), TypeId{92});
    CHECK_EQ(effective_stats(s, w.attr)[0], 6.0f);   // 1 + STR des Anzugs
    CHECK_EQ(effective_stats(s, w.attr)[6], 18.0f);  // 7 + ARM des Anzugs
    s.specialist = 116;
    CHECK_EQ(s.effective_type(), TypeId{116});
    CHECK_EQ(effective_stats(s, w.attr)[0], 101.0f);  // Spezialist vor Anzug, nicht beide
    s.suit = kNoType;
    s.base = kNoType;
    CHECK_EQ(s.effective_type(), TypeId{116});
    s.specialist = kNoType;
    CHECK_EQ(s.effective_type(), kNoType);
}

TEST("game: neuer Soldat wie unit_new_4aef70 zieht ein rand()") {
    const World w;
    MsvcRand rng(7);
    MsvcRand ref(7);
    const Soldier s = new_soldier(w.tables(), rng);
    const float k = (105.0f - static_cast<float>(ref.next() % 10)) * 0.01f;
    CHECK_EQ(rng.state(), ref.state());
    CHECK_EQ(s.name, std::string("Name"));
    CHECK_EQ(s.base, TypeId{122});
    CHECK_EQ(s.suit, kNoType);
    CHECK_EQ(s.face, 22);
    CHECK_EQ(s.rank, 0);
    CHECK_EQ(s.level, 1);
    CHECK_EQ(s.experience, 0);
    CHECK_EQ(s.stats[0], k * 20.0f);
    CHECK_EQ(s.equipment[kWeapon0], TypeId{190});  // Vorgabewaffe des Katalogs
    CHECK_EQ(s.equipment[kWeapon1], kNoType);
}

TEST("game: Soldat mit Rang wie unit_new_named_4aeff0 (zwei rand(), Ränge aus st_promote)") {
    World w;
    for (const uint32_t seed : {1u, 2u, 99u, 123456u}) {
        MsvcRand rng(seed);
        MsvcRand ref(seed);
        const Soldier s = make_soldier({122, 2, 30, "Test Soldat"}, w.tables(), rng);
        ref.next();  // new_soldier
        const float k = (105.0f - static_cast<float>(ref.next() % 10)) * 0.01f;
        CHECK_EQ(rng.state(), ref.state());
        CHECK_EQ(s.name, std::string("Test Soldat"));
        CHECK_EQ(s.face, 30);
        CHECK_EQ(s.rank, 2);
        CHECK_EQ(s.experience, 1800);  // erste Stufe von Rang 2
        CHECK_EQ(s.level, 10);
        const SoldierStats b = attr_block(w.attr[122]);
        for (size_t i = 0; i < 7; ++i) {
            float e = k * b[i];
            e = w.promote.rows[1][i] + e;
            e = w.promote.rows[2][i] + e;
            CHECK_EQ(s.stats[i], e);
        }
        CHECK_EQ(s.equipment[kWeapon0], TypeId{190});
    }
    // Anzug als Typ: Grundtyp bleibt 122, Werte aus dem Grundtyp.
    MsvcRand rng(5);
    const Soldier a = make_soldier({92, 0, 30, ""}, w.tables(), rng);
    CHECK_EQ(a.base, TypeId{122});
    CHECK_EQ(a.suit, TypeId{92});
    CHECK_EQ(a.name, std::string("Name"));  // leerer Name wird nicht übernommen (name == NULL)
    CHECK_EQ(a.experience, 0);
    const std::string long_name(80, 'x');
    const Soldier l = make_soldier({122, 0, 30, long_name}, w.tables(), rng);
    CHECK_EQ(l.name.size(), size_t{63});  // ABWEICHUNG: gekürzt
}

TEST("game: Zufallsrekrut Geschlecht und Gesicht wie 0x4b0320") {
    MsvcRand r(1);
    const RecruitRoll a = roll_recruit(r);  // 41 ungerade: weiblich, 18467 % 22 + 84 = 93
    CHECK(a.female);
    CHECK_EQ(a.face, 93);
    CHECK_EQ(a.type, TypeId{123});
    for (int i = 0; i < 500; ++i) {
        const RecruitRoll x = roll_recruit(r);
        if (x.female) {
            CHECK(x.face >= 84 && x.face <= 105);
        } else {
            CHECK(x.face >= 22 && x.face <= 81);
            CHECK_EQ(x.type, TypeId{122});
        }
    }
}

TEST("game: Ränge hochzählen und Stufe zurücksetzen wie 0x4ae720 und 0x4ae7b0") {
    const World w;
    Soldier s;
    s.stats = {};
    s.experience = 850;
    apply_ranks(s, 1, w.promote);
    CHECK_EQ(s.rank, 1);
    CHECK_EQ(s.level, 7);
    CHECK_EQ(s.stats[0], 10.0f);
    apply_ranks(s, 1, w.promote);  // schon erreicht: nichts addieren
    CHECK_EQ(s.stats[0], 10.0f);
    s.rank = 2;
    s.stats = {};
    reset_level(s, w.promote);
    CHECK_EQ(s.experience, 1800);
    CHECK_EQ(s.rank, 2);
    CHECK_EQ(s.stats[0], 11.0f);
    CHECK_EQ(s.stats[6], 7.0f);
}

TEST("game: Soldat aus SavedUnit wie fn_4af440 (jedes Feld an seinem Platz)") {
    const FakeLookup types;
    Diagnostics d;
    const Soldier s = soldier_from_saved(saved_line(), 7, types, &d);
    CHECK(d.empty());
    CHECK_EQ(s.name, std::string("Max Muster"));
    CHECK_EQ(s.slot, 7);  // +0x40 = Schleifenindex
    CHECK_EQ(s.flags, 0u);
    CHECK_EQ(f6(s.stats[2]), std::string("77.599998"));
    CHECK_EQ(s.rank, 0);
    CHECK_EQ(s.kills, 3);
    CHECK_EQ(s.experience, 120);
    CHECK_EQ(s.level, 2);  // aus der Erfahrung (0x4ae580)
    CHECK_EQ(s.missions, 2);
    CHECK_EQ(s.face, 23);
    CHECK_EQ(s.base, TypeId{122});
    CHECK_EQ(s.suit, kNoType);
    CHECK_EQ(s.specialist, kNoType);
    CHECK_EQ(s.equipment[kWeapon0], TypeId{190});
    CHECK_EQ(s.equipment[kWeapon1], kNoType);
    CHECK_EQ(s.equipment[kTech0], TypeId{203});
    CHECK_EQ(s.equipment[kTech1], kNoType);
    CHECK_EQ(s.awards[0], 1);
    CHECK_EQ(s.awards[5], 2);
    CHECK_EQ(s.unknown_b8, 0);
    // Zurück ergibt denselben Satz.
    Diagnostics w;
    CHECK(to_saved(s, types, &w) == saved_line());
    CHECK(w.empty());

    // Jedes Feld mit eigenem Wert: Reihenfolge der Felder 10..14, 15..21 und 22..29.
    game_data::SavedUnit u;
    u.name = "A";
    u.flags = 0x218;
    u.values = {1, 2, 3, 4, 5, 6, 7};
    u.ints_a = {3, 11, 1800, 13, 14};
    u.type_names = {"type_122", "TYPE_92", "TYPE_116", "TYPE_190", "TYPE_191", "TYPE_203", "TYPE_204"};
    u.ints_b = {21, 22, 23, 24, 25, 26, 27, -28};
    const Soldier x = soldier_from_saved(u, 0, types);
    CHECK_EQ(x.flags, 0x218u);
    for (size_t i = 0; i < 7; ++i) CHECK_EQ(x.stats[i], static_cast<float>(i + 1));
    CHECK_EQ(x.rank, 3);
    CHECK_EQ(x.kills, 11);
    CHECK_EQ(x.experience, 1800);
    CHECK_EQ(x.level, 10);
    CHECK_EQ(x.missions, 13);
    CHECK_EQ(x.face, 14);
    CHECK_EQ(x.base, TypeId{122});  // ohne Groß-/Kleinschreibung
    CHECK_EQ(x.suit, TypeId{92});
    CHECK_EQ(x.specialist, TypeId{116});
    CHECK_EQ(x.equipment[kWeapon0], TypeId{190});
    CHECK_EQ(x.equipment[kWeapon1], TypeId{191});
    CHECK_EQ(x.equipment[kTech0], TypeId{203});
    CHECK_EQ(x.equipment[kTech1], TypeId{204});
    for (size_t i = 0; i < 7; ++i) CHECK_EQ(x.awards[i], static_cast<int32_t>(21 + i));
    CHECK_EQ(x.awards[7], -28);
}

TEST("game: Soldat nach SavedUnit wie fn_4afa00 (jedes Feld an seinem Platz)") {
    const FakeLookup types;
    Soldier s;
    s.name = "B";
    s.flags = 0x10;  // to_saved maskiert nicht, das tut save_slot
    s.stats = {-1.5f, 1234567.0f, 0.0000004f, 0.0000006f, 5, 6, 7};
    s.rank = 4;
    s.kills = 41;
    s.experience = 42;
    s.missions = 43;
    s.face = 44;
    s.base = 123;
    s.suit = 92;
    s.specialist = kNoType;
    s.equipment = {190, kNoType, 203, 204};
    s.awards = {1, 2, 3, 4, 5, 6, 7, -8};
    Diagnostics d;
    const game_data::SavedUnit u = to_saved(s, types, &d);
    CHECK(d.empty());
    CHECK_EQ(u.name, std::string("B"));
    CHECK_EQ(u.flags, 0x10u);
    CHECK(u.values == s.stats);
    CHECK(u.ints_a == (std::array<int32_t, 5>{4, 41, 42, 43, 44}));
    CHECK(u.type_names ==
          (std::array<std::string, 7>{"TYPE_123", "TYPE_92", "NULL", "TYPE_190", "NULL", "TYPE_203", "TYPE_204"}));
    CHECK(u.ints_b == s.awards);
    // Rückweg über den Text der .plt (einziger Leser und Schreiber: game_data/platoon_file).
    game_data::PlatoonFile p;
    p.save_name = "S";
    p.lieutenant = "L";
    p.platoon_name = "P";
    p.current_level = "C1M1A";
    p.units[3] = u;
    const auto bytes = game_data::write_platoon(p, "Thu Jan 01 00:00:00 1970\n");
    const std::string text(bytes.begin(), bytes.end() - 4);
    CHECK(text.find("Unit3=\"B\" 16 -1.500000 1234567.000000 0.000000 0.000001 5.000000 6.000000 7.000000 4 41 42 43 "
                    "44 TYPE_123 TYPE_92 NULL TYPE_190 NULL TYPE_203 TYPE_204 1 2 3 4 5 6 7 -8\r\n") !=
          std::string::npos);
    auto back = game_data::parse_platoon(bytes);
    REQUIRE(back.ok());
    REQUIRE(back->units[3].has_value());
    const Soldier t = soldier_from_saved(*back->units[3], 3, types);
    CHECK(back->units[3]->type_names == u.type_names);
    CHECK_EQ(t.stats[0], -1.5f);
    CHECK_EQ(t.stats[1], 1234567.0f);
    CHECK_EQ(t.stats[2], 0.0f);  // %f mit 6 Nachkommastellen
    CHECK_EQ(t.stats[3], 0.000001f);
    CHECK_EQ(t.face, 44);
    CHECK_EQ(t.awards[7], -8);
}

TEST("game: Typnamen und Namen beim Umwandeln (Diagnostics)") {
    const FakeLookup types;
    // Unbekannte Typen werden -1 mit Meldung, "NULL" in jeder Schreibweise ohne; alle drei Grundtypen -1: beide
    // Meldungen wie fn_4af440 (0x56d644, dann 0x56d5e0).
    game_data::SavedUnit u = saved_line();
    u.type_names = {"null", "FOO", "NULL", "NULL", "NULL", "NULL", "NULL"};
    Diagnostics d;
    const Soldier s = soldier_from_saved(u, 5, types, &d);
    CHECK_EQ(s.base, kNoType);
    CHECK_EQ(s.suit, kNoType);
    int type_name_notes = 0;
    for (const auto& x : d) {
        if (x.code == kSoldierDiagTypeName) ++type_name_notes;
        CHECK(x.text.rfind("Unit5: ", 0) == 0);
    }
    CHECK_EQ(type_name_notes, 1);  // nur FOO
    CHECK(has_code(d, game_data::kPltDiagNoTypes));
    CHECK(has_code(d, game_data::kPltDiagNoBase));
    // Dieselbe Prüfung in game_data kommt zum selben Ergebnis.
    game_data::PlatoonFile p;
    p.units[5] = u;
    Diagnostics c;
    CHECK(game_data::check_platoon_types(p, types, &c).ok());
    CHECK(has_code(c, game_data::kPltDiagNoTypes));
    CHECK(has_code(c, game_data::kPltDiagNoBase));

    // Nur der Grundtyp fehlt: nur 0x56d5e0.
    u.type_names[1] = "TYPE_92";
    Diagnostics d2;
    soldier_from_saved(u, 0, types, &d2);
    CHECK(!has_code(d2, game_data::kPltDiagNoTypes));
    CHECK(has_code(d2, game_data::kPltDiagNoBase));

    // Schreiber: drei Typen NULL meldet beide (0x56d9f4, 0x56d9d8), geschrieben wird trotzdem.
    Diagnostics w;
    const game_data::SavedUnit back = to_saved(s, types, &w);
    CHECK_EQ(back.type_names[0], std::string("NULL"));
    CHECK(has_code(w, kSoldierDiagSaveNoTypes));
    CHECK(has_code(w, kSoldierDiagSaveNoBase));
    // ABWEICHUNG: Typ außerhalb des Katalogs wird NULL mit Meldung.
    Soldier bad;
    bad.equipment[kTech1] = 300;
    Diagnostics wb;
    CHECK_EQ(to_saved(bad, types, &wb).type_names[6], std::string("NULL"));
    CHECK(has_code(wb, kSoldierDiagBadType));
    CHECK(!has_code(wb, kSoldierDiagSaveNoBase));

    // Name über 63 Zeichen: gekürzt (ABWEICHUNG).
    u.name = std::string(70, 'n');
    Diagnostics dn;
    CHECK_EQ(soldier_from_saved(u, 0, types, &dn).name.size(), size_t{63});
    CHECK(has_code(dn, kSoldierDiagNameCut));
}

TEST("game: Regeln des Schreibers je Platz wie fn_4afa00") {
    const FakeLookup types;
    Soldier s;
    s.flags = 0xfffffffbu;  // alles außer Bit 2
    s.base = kNoType;
    Diagnostics d;
    auto u = save_slot(s, {53, kFemale}, types, &d);
    REQUIRE(u.has_value());
    CHECK_EQ(s.flags, 0x21au);  // bleibt am Soldaten
    CHECK_EQ(u->flags, 0x21au);
    CHECK_EQ(s.base, kNoType);  // Platz 53: kein Ersatz
    CHECK(has_code(d, kSoldierDiagSaveNoBase));
    CHECK(d.front().text.rfind("Unit53: ", 0) == 0);
    u = save_slot(s, {54, kMale}, types);
    CHECK_EQ(s.base, TypeId{116});
    CHECK_EQ(u->type_names[0], std::string("TYPE_116"));
    s.base = kNoType;
    save_slot(s, {56, kFemale}, types);
    CHECK_EQ(s.base, TypeId{117});
    s.base = 122;
    save_slot(s, {55, kFemale}, types);
    CHECK_EQ(s.base, TypeId{122});
    // Bit 2 oder leerer Name: Platz leer, Soldat unverändert.
    s.flags = kSoldierNotSaved | 0x1;
    CHECK(!save_slot(s, {0, kMale}, types).has_value());
    CHECK_EQ(s.flags, kSoldierNotSaved | 0x1u);
    s.flags = 0x1;
    s.name.clear();
    CHECK(!save_slot(s, {0, kMale}, types).has_value());
    CHECK_EQ(s.flags, 0x1u);
}

TEST("game: ganzer Zug aus und nach PlatoonFile") {
    const FakeLookup types;
    game_data::PlatoonFile p;
    p.units[0] = saved_line();
    p.units[54] = saved_line();
    p.units[54]->type_names[0] = "NULL";
    p.units[54]->ints_a[4] = 90;  // Gesicht
    p.units[55] = saved_line();
    p.units[55]->flags = 0x4;  // gelesen wird er, geschrieben nicht
    Diagnostics d;
    PlatoonSoldiers soldiers = soldiers_from_platoon(p, types, &d);
    CHECK(soldiers[0].has_value());
    CHECK(!soldiers[1].has_value());
    REQUIRE(soldiers[54].has_value());
    CHECK_EQ(soldiers[54]->slot, 54);
    CHECK(has_code(d, game_data::kPltDiagNoBase));
    CHECK(soldiers[55].has_value());

    std::vector<int> asked;
    game_data::PlatoonFile out;
    out.units[1] = saved_line();  // wird überschrieben (Platz 1 ist leer)
    soldiers_to_platoon(soldiers, out,
                        {types,
                         [&](int face) {
                             asked.push_back(face);
                             return face >= 84;
                         },
                         nullptr});
    CHECK(asked == std::vector<int>{90});  // nur Platz 54 ohne Grundtyp
    CHECK(out.units[0] == p.units[0]);
    CHECK(!out.units[1].has_value());
    REQUIRE(out.units[54].has_value());
    CHECK_EQ(out.units[54]->type_names[0], std::string("TYPE_117"));
    CHECK_EQ(soldiers[54]->base, TypeId{117});  // bleibt am Soldaten
    CHECK(!out.units[55].has_value());
    // Ohne Gesichtertabelle gilt männlich.
    soldiers[54]->base = kNoType;
    soldiers_to_platoon(soldiers, out, {types, nullptr});
    CHECK_EQ(out.units[54]->type_names[0], std::string("TYPE_116"));
}

TEST("game: Werte von Unit1 in inplay.plt sind 0.97 mal Zeile 123 (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    const files::FileSystem fs(dir);
    auto attr = load_db_attr(fs);
    REQUIRE(attr.ok());
    const ExeLookup types(exe);
    auto plt = game_data::load_platoon(fs, game_data::kSlotInPlay);
    REQUIRE(plt.ok());
    Diagnostics d;
    const PlatoonSoldiers soldiers = soldiers_from_platoon(*plt, types, &d);
    CHECK(d.empty());  // alle Typnamen der Installation stehen im Katalog der Exe
    REQUIRE(soldiers[1].has_value());
    const Soldier& unit1 = *soldiers[1];
    CHECK_EQ(unit1.base, TypeId{123});
    CHECK_EQ(unit1.rank, 0);
    // Faktor suchen, mit dem copy_scaled_stats dieselben Zahlen schreibt wie der Spielstand.
    int match = -1;
    for (int r = 0; r < 10; ++r) {
        Soldier t = unit1;
        copy_scaled_stats(t, *attr, (105.0f - static_cast<float>(r)) * 0.01f);
        bool same = true;
        for (size_t i = 0; i < 7; ++i) same = same && f6(t.stats[i]) == f6(unit1.stats[i]);
        if (same) match = r;
    }
    CHECK_EQ(match, 8);  // (105 - 8) * 0.01 = 0.97
}
