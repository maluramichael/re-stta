// Tests für game/units/soldier (Soldat, Werteblock 0x4b04e0/0x4b1430, Anlegen 0x4aef70/0x4aeff0, Unit-Zeile
// 0x56d6a8/0x56d974). Erfundene Typen und Namen; die Spielstände der Installation nur zur Laufzeit (RESTTA_DATA).
#include "test.h"

#include "core/files.h"
#include "core/random.h"
#include "core/text.h"
#include "exe_image.h"
#include "game/units/attr_table.h"
#include "game/units/loadout.h"
#include "game/units/promote_table.h"
#include "game/units/rank_table.h"
#include "game/units/soldier.h"
#include "game_data/unit_type_lookup.h"

#include <cstdio>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::game::units;

namespace {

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

// Ohne Exe: vergibt Indizes in der Reihenfolge des ersten Auftretens (reicht für den Rundlauf).
class GrowingLookup : public game_data::UnitTypeLookup {
public:
    std::optional<int> index_of(std::string_view name) const override {
        for (size_t i = 0; i < names_.size(); ++i)
            if (upper(names_[i]) == upper(name)) return static_cast<int>(i);
        if (name == "NULL" || names_.size() >= static_cast<size_t>(kTypeCount)) return std::nullopt;
        names_.emplace_back(name);
        return static_cast<int>(names_.size() - 1);
    }
    std::string_view name_of(int index) const override {
        return index >= 0 && static_cast<size_t>(index) < names_.size() ? std::string_view(names_[static_cast<size_t>(index)])
                                                                          : "";
    }

private:
    mutable std::vector<std::string> names_;
};

std::string f6(float v) {
    char b[64];
    std::snprintf(b, sizeof b, "%f", static_cast<double>(v));
    return b;
}

bool has_code(const Diagnostics& d, const char* code) {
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

const char* kLine =
    "\"Max Muster\" 0 19.400000 19.400000 77.599998 48.500000 29.099998 19.400000 0.000000 0 3 120 2 23 TYPE_122 NULL "
    "NULL TYPE_190 NULL TYPE_203 NULL 1 0 0 0 0 2 0 0";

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
    World w;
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
    World w;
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
    World w;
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
    for (uint32_t seed : {1u, 2u, 99u, 123456u}) {
        MsvcRand rng(seed);
        MsvcRand ref(seed);
        const Soldier s = make_soldier(122, 2, 30, "Test Soldat", w.tables(), rng);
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
    const Soldier a = make_soldier(92, 0, 30, "", w.tables(), rng);
    CHECK_EQ(a.base, TypeId{122});
    CHECK_EQ(a.suit, TypeId{92});
    CHECK_EQ(a.name, std::string("Name"));  // leerer Name wird nicht übernommen (name == NULL)
    CHECK_EQ(a.experience, 0);
    const Soldier l = make_soldier(122, 0, 30, std::string(80, 'x'), w.tables(), rng);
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
    World w;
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

TEST("game: Unit-Zeile Rundlauf mit erfundener Zeile (Format 0x56d6a8/0x56d974)") {
    FakeLookup types;
    Diagnostics d;
    auto s = parse_unit_value(kLine, types, &d);
    REQUIRE(s.ok());
    CHECK(d.empty());
    CHECK_EQ(s->name, std::string("Max Muster"));
    CHECK_EQ(s->flags, 0u);
    CHECK_NEAR(s->stats[2], 77.599998, 1e-5);
    CHECK_EQ(s->rank, 0);
    CHECK_EQ(s->kills, 3);
    CHECK_EQ(s->experience, 120);
    CHECK_EQ(s->level, 2);  // aus der Erfahrung (0x4ae580)
    CHECK_EQ(s->missions, 2);
    CHECK_EQ(s->face, 23);
    CHECK_EQ(s->base, TypeId{122});
    CHECK_EQ(s->suit, kNoType);
    CHECK_EQ(s->equipment[kWeapon0], TypeId{190});
    CHECK_EQ(s->equipment[kTech0], TypeId{203});
    CHECK_EQ(s->awards[0], 1);
    CHECK_EQ(s->awards[5], 2);
    CHECK_EQ(format_unit_value(*s, types), std::string(kLine));
}

TEST("game: Unit-Zeile Randfälle") {
    FakeLookup types;
    // Leerraum wie sscanf, Typnamen ohne Groß-/Kleinschreibung; Ausgabe normalisiert.
    const std::string messy =
        "\"A\"\t2  1 2 3 4 5 6 7\r\n 1 0 0 0 22 type_122 TYPE_92 TYPE_116 NULL NULL NULL NULL 0 0 0 0 0 0 0 0 ";
    auto s = parse_unit_value(messy, types);
    REQUIRE(s.ok());
    CHECK_EQ(s->flags, 2u);
    CHECK_EQ(s->suit, TypeId{92});
    CHECK_EQ(s->specialist, TypeId{116});
    CHECK_EQ(format_unit_value(*s, types),
             std::string("\"A\" 2 1.000000 2.000000 3.000000 4.000000 5.000000 6.000000 7.000000 1 0 0 0 22 TYPE_122 "
                         "TYPE_92 TYPE_116 NULL NULL NULL NULL 0 0 0 0 0 0 0 0"));

    // 28 Felder: Fehler (Original bricht das Laden des Platoons ab, 0x56d55c).
    std::string short_line = kLine;
    short_line.resize(short_line.rfind(' '));
    CHECK(!parse_unit_value(short_line, types).ok());
    CHECK(!parse_unit_value("", types).ok());
    CHECK(!parse_unit_value("\"\" 0 1 2 3 4 5 6 7 0 0 0 0 0 A B C D E F G 0 0 0 0 0 0 0 0", types).ok());
    CHECK(!parse_unit_value(" \"A\" 0 1 2 3 4 5 6 7 0 0 0 0 0 A B C D E F G 0 0 0 0 0 0 0 0", types).ok());

    // Unbekannte Typen werden -1, alle drei leer: beide Meldungen.
    Diagnostics d;
    auto n = parse_unit_value("\"A\" 0 1 2 3 4 5 6 7 0 0 0 0 0 NULL FOO NULL NULL NULL NULL NULL 0 0 0 0 0 0 0 0", types,
                              &d);
    REQUIRE(n.ok());
    CHECK_EQ(n->base, kNoType);
    CHECK_EQ(n->suit, kNoType);
    CHECK(has_code(d, "typname"));
    CHECK(has_code(d, "0x56d644"));
    CHECK(has_code(d, "0x56d5e0"));
    Diagnostics w;
    CHECK(format_unit_value(*n, types, &w).find(" NULL NULL NULL NULL NULL NULL NULL ") != std::string::npos);
    CHECK(has_code(w, "0x56d9f4"));
    CHECK(has_code(w, "0x56d9d8"));

    // Name über 63 Zeichen: gekürzt (ABWEICHUNG).
    Diagnostics dn;
    auto lng = parse_unit_value("\"" + std::string(70, 'n') + "\"" + std::string(kLine).substr(12), types, &dn);
    REQUIRE(lng.ok());
    CHECK_EQ(lng->name.size(), size_t{63});
    CHECK(has_code(dn, "name"));

    // Negative und große Werte, Flags als %d.
    Soldier x;
    x.flags = 0x21a;
    x.stats = {-1.5f, 1234567.0f, 0.0000004f, 0.0000006f, 0, 0, 0};
    x.awards[7] = -3;
    const std::string out = format_unit_value(x, types);
    CHECK(out.find("\"Name\" 538 -1.500000 1234567.000000 0.000000 0.000001 ") == 0);
    CHECK(out.rfind(" -3") == out.size() - 3);
    auto back = parse_unit_value(out, types);
    REQUIRE(back.ok());
    CHECK_EQ(format_unit_value(*back, types), out);
    // ABWEICHUNG: nicht endliche Werte werden 0.000000.
    x.stats[0] = std::numeric_limits<float>::quiet_NaN();
    CHECK(format_unit_value(x, types).find("\"Name\" 538 0.000000 ") == 0);
}

TEST("game: Vorbereitung zum Schreiben wie fn_4afa00") {
    Soldier s;
    s.flags = 0xffffffffu;
    s.base = kNoType;
    prepare_for_save(s, 53, true);
    CHECK_EQ(s.flags, 0x21au);
    CHECK_EQ(s.base, kNoType);
    prepare_for_save(s, 54, false);
    CHECK_EQ(s.base, TypeId{116});
    s.base = kNoType;
    prepare_for_save(s, 56, true);
    CHECK_EQ(s.base, TypeId{117});
    s.base = 122;
    prepare_for_save(s, 55, true);
    CHECK_EQ(s.base, TypeId{122});
    CHECK(!saved_as_empty(s));
    s.flags = kSoldierNotSaved;
    CHECK(saved_as_empty(s));
    s.flags = 0;
    s.name.clear();
    CHECK(saved_as_empty(s));
}

namespace {

// Werte "Unit%d=" aller Spielstände der Installation (Zeilen, die mit "Unit" beginnen und einen Wert haben).
struct UnitLine {
    std::string file;
    std::string key;
    std::string value;
};

std::vector<UnitLine> unit_lines(const files::FileSystem& fs) {
    std::vector<UnitLine> out;
    for (const std::string& name : fs.list("platoons")) {
        if (name.size() < 4 || upper(name.substr(name.size() - 4)) != ".PLT") continue;
        const auto text = fs.read_text("platoons/" + name);
        if (!text) continue;
        text::LineReader lr(*text);
        std::string_view line;
        while (lr.next(line)) {
            if (line.substr(0, 4) != "Unit") continue;
            const size_t eq = line.find('=');
            if (eq == std::string_view::npos) continue;
            const std::string_view v = text::trim(line.substr(eq + 1));
            if (v.empty()) continue;
            out.push_back({name, std::string(line.substr(0, eq)), std::string(v)});
        }
    }
    return out;
}

}  // namespace

TEST("game: Unit-Zeilen aller Spielstände laufen rund (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    const test::ExeImage exe(dir);
    std::unique_ptr<game_data::UnitTypeLookup> types;
    if (exe.is_nvidia())
        types = std::make_unique<ExeLookup>(exe);
    else
        types = std::make_unique<GrowingLookup>();
    const auto lines = unit_lines(fs);
    REQUIRE(!lines.empty());
    int ok = 0;
    for (const UnitLine& l : lines) {
        Diagnostics d;
        auto s = parse_unit_value(l.value, *types, &d);
        if (!s.ok()) {
            test::fail(__FILE__, __LINE__, l.file + " " + l.key + ": " + s.error());
            continue;
        }
        if (exe.is_nvidia()) CHECK(d.empty());
        if (format_unit_value(*s, *types) == l.value)
            ++ok;
        else
            test::fail(__FILE__, __LINE__, l.file + " " + l.key + " läuft nicht rund");
    }
    CHECK_EQ(ok, static_cast<int>(lines.size()));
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
    std::optional<Soldier> unit1;
    for (const UnitLine& l : unit_lines(fs)) {
        if (upper(l.file) != "INPLAY.PLT" || l.key != "Unit1") continue;
        auto s = parse_unit_value(l.value, types);
        REQUIRE(s.ok());
        unit1 = *s;
    }
    REQUIRE(unit1.has_value());
    CHECK_EQ(unit1->base, TypeId{123});
    CHECK_EQ(unit1->rank, 0);
    // Faktor suchen, mit dem copy_scaled_stats dieselben Zahlen schreibt wie der Spielstand.
    int match = -1;
    for (int r = 0; r < 10; ++r) {
        Soldier t = *unit1;
        copy_scaled_stats(t, *attr, (105.0f - static_cast<float>(r)) * 0.01f);
        bool same = true;
        for (size_t i = 0; i < 7; ++i) same = same && f6(t.stats[i]) == f6(unit1->stats[i]);
        if (same) match = r;
    }
    CHECK_EQ(match, 8);  // (105 - 8) * 0.01 = 0.97
}
