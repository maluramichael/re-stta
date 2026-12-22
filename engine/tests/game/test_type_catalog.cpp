// Tests für game/units/type_catalog.h: Exe-Tabelle 0x58e9f0 (Datentest jedes Felds gegen die Exe), Suche wie
// unit_type_index_by_name_49b890, und TypeCatalog als UnitTypeLookup für Spielstände und interface.txt der
// Installation.
#include "test.h"

#include "core/files.h"
#include "exe_image.h"
#include "game/units/type_catalog.h"
#include "game_data/mission_interface.h"
#include "game_data/platoon_file.h"

#include <initializer_list>
#include <optional>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::game::units;

namespace {

constexpr uint32_t kTableAddr = 0x58e9f0;
constexpr uint32_t kEntrySize = 32;
constexpr uint32_t kEmptyText = 0x5b188c;  // leere Zeichenkette in .data, Ziel von +0x08 ohne Modell

bool starts_with(std::string_view s, std::string_view p) {
    return s.substr(0, p.size()) == p;
}

std::string lower_ascii(std::string_view s) {
    std::string out(s);
    for (char& c : out)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return out;
}

std::string diag_text(const Diagnostics& d) {
    std::string s;
    for (const Diagnostic& x : d) s += " [" + x.code + "] " + x.text;
    return s;
}

}  // namespace

TEST("game: Typkatalog, 214 Einträge, Namen eindeutig, Kategorien nach Index") {
    const auto t = type_table();
    REQUIRE(t.size() == static_cast<size_t>(kTypeCount));
    for (size_t i = 0; i < t.size(); ++i) {
        CHECK(starts_with(t[i].name, "ST_UNIT_TYPE_"));
        for (size_t k = i + 1; k < t.size(); ++k) CHECK(!files::iequals(t[i].name, t[k].name));
    }
    // Kategorien laut Kopf von type_catalog.h (aus den Namen).
    auto in_cat = [&](int from, int to, std::string_view prefix) {
        for (int i = from; i <= to; ++i) {
            if (i == 195 || i == 196) continue;  // Technik zwischen den Waffen
            CHECK(starts_with(t[static_cast<size_t>(i)].name.substr(13), prefix));
        }
    };
    in_cat(0, 12, "AMMO_");
    in_cat(13, 28, "BUG_");
    in_cat(29, 71, "PE_");
    in_cat(72, 91, "PROJECTILE_");
    in_cat(92, 109, "SUIT_");
    in_cat(110, 142, "TERRAN_");
    in_cat(143, 200, "WEAPON_");
    in_cat(195, 196, "TECH_");
    CHECK_EQ(t[195].name, std::string_view("ST_UNIT_TYPE_TECH_NERVEGAS"));
    CHECK_EQ(t[196].name, std::string_view("ST_UNIT_TYPE_TECH_NOVABOMB"));
    in_cat(201, 201, "VEHICLE_");
    in_cat(202, 202, "SCOUT_CAM");
    in_cat(203, 209, "TECH_");
    in_cat(210, 210, "AMMO_");
    in_cat(211, 213, "TERRAN_");
}

TEST("game: Typkatalog, Stichproben und Vorgaben") {
    const auto t = type_table();
    // 122: Mobile Infanterie, Grundtyp neuer Rekruten (unit_new_4aef70).
    CHECK_EQ(t[122].name, std::string_view("ST_UNIT_TYPE_TERRAN_MI_0"));
    CHECK_EQ(t[122].class_id, 200);
    CHECK_EQ(t[122].model, std::string_view("tcap"));
    CHECK_EQ(t[122].mount_bits, 0x7u);
    CHECK_EQ(t[122].default_weapon, TypeId{190});
    CHECK_EQ(t[123].default_weapon, TypeId{167});  // weiblich: andere Vorgabewaffe als 122
    CHECK_EQ(t[156].name, std::string_view("ST_UNIT_TYPE_WEAPON_CHAINCANNON_0"));
    CHECK_EQ(t[156].model, std::string_view("wcc"));
    CHECK_EQ(t[156].mount_bits, 0xcu);
    CHECK_EQ(t[203].name, std::string_view("ST_UNIT_TYPE_TECH_COMBAT_HARNESS"));
    CHECK(t[203].model.empty());
    CHECK_EQ(t[120].default_tech, TypeId{208});  // Sanitäter: Kampfdroge in beiden Technikplätzen
    CHECK_EQ(t[120].default_tech2, TypeId{208});
    // Klassenkennungen der belegten Registrierungen (objekte-einheiten.md 2.7).
    CHECK_EQ(t[192].class_id, 0xec);  // Sniper
    CHECK_EQ(t[188].class_id, 0xed);  // Shotgun
    CHECK_EQ(t[143].class_id, 0xee);  // Luftschlag
    CHECK_EQ(t[198].class_id, 0xf0);  // Twin50
    CHECK_EQ(t[199].class_id, 0xf0);  // Twin80
    int empty_models = 0;
    for (const TypeEntry& e : t) {
        // +0x14: überall -1, darum bleibt der Fehler in unit_apply_type_rows_4b0420 ohne Wirkung.
        CHECK_EQ(e.default_weapon2, kNoType);
        for (const TypeId d : {e.default_weapon, e.default_weapon2, e.default_tech, e.default_tech2})
            CHECK(d == kNoType || valid_type(d));
        // Vorgabewaffe passt an einen gemeinsamen Tragepunkt (sonst meldet 0x523f00 einen Fehler).
        if (e.default_weapon != kNoType)
            CHECK((e.mount_bits & t[static_cast<size_t>(e.default_weapon)].mount_bits) != 0);
        if (e.model.empty()) ++empty_models;
    }
    CHECK_EQ(empty_models, 139);
}

TEST("game: TypeCatalog, Suche ohne Groß-/Kleinschreibung wie 0x49b890") {
    const TypeCatalog cat(type_table());
    const game_data::UnitTypeLookup& lookup = cat;
    for (int i = 0; i < kTypeCount; ++i) {
        const std::string_view n = lookup.name_of(i);
        REQUIRE(!n.empty());
        CHECK_EQ(lookup.index_of(n), std::optional<int>(i));
        CHECK_EQ(lookup.index_of(lower_ascii(n)), std::optional<int>(i));
        CHECK(cat.entry(i) == &type_table()[static_cast<size_t>(i)]);
    }
    CHECK_EQ(lookup.index_of("st_unit_type_Terran_MI_0"), std::optional<int>(122));
    CHECK(!lookup.index_of("NULL"));  // "keiner" im Spielstand, Sache des Aufrufers
    CHECK(!lookup.index_of(""));
    CHECK(!lookup.index_of("ST_UNIT_TYPE_TERRAN_MI_0 "));
    CHECK(!lookup.index_of("ST_UNIT_TYPE_TERRAN_MI"));
    CHECK(!lookup.index_of("ST_UNIT_TYPE_TERRAN_MI_00"));
    CHECK(!lookup.index_of(std::string_view("ST_UNIT_TYPE_TERRAN_MI_0\0x", 26)));  // C-Text endete am Nullbyte
    CHECK(lookup.name_of(-1).empty());
    CHECK(lookup.name_of(kTypeCount).empty());
    CHECK(cat.entry(-1) == nullptr);
    CHECK(cat.entry(kTypeCount) == nullptr);
    CHECK_EQ(cat.entries().size(), static_cast<size_t>(kTypeCount));
}

TEST("game: TypeCatalog mit eigener Tabelle, erster Treffer, höchstens 214 Einträge") {
    // Erster Treffer gewinnt (Schleife ab 0); ohne Groß-/Kleinschreibung sind "Abc" und "ABC" gleich.
    const std::vector<TypeEntry> small = {{"Abc"}, {"ABC"}, {"x_y"}};
    const TypeCatalog a(small);
    CHECK_EQ(a.index_of("abc"), std::optional<int>(0));
    CHECK_EQ(a.index_of("X_Y"), std::optional<int>(2));
    CHECK(!a.index_of("x-y"));  // nur A bis Z werden gefaltet
    CHECK_EQ(a.name_of(1), std::string_view("ABC"));
    CHECK(a.name_of(3).empty());  // außerhalb der kleinen Tabelle
    CHECK(a.entry(3) == nullptr);
    // Einträge ab 214 sucht das Original nicht (Schleife bis 0xd6) und die Schnittstelle kennt sie nicht.
    std::vector<TypeEntry> big(static_cast<size_t>(kTypeCount) + 2, TypeEntry{"Y"});
    big[static_cast<size_t>(kTypeCount)].name = "BEYOND";
    big[0].name = "FIRST";
    const TypeCatalog b(big);
    CHECK(!b.index_of("BEYOND"));
    CHECK_EQ(b.index_of("first"), std::optional<int>(0));
    CHECK_EQ(b.index_of("y"), std::optional<int>(1));
    CHECK(b.name_of(kTypeCount).empty());
    CHECK(b.entry(kTypeCount) == nullptr);
    const TypeCatalog empty(std::span<const TypeEntry>{});
    CHECK(!empty.index_of("FIRST"));
    CHECK(empty.name_of(0).empty());
}

TEST("game: Typkatalog gegen die Exe, jedes Feld jeder Zeile (0x58e9f0)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    const auto t = type_table();
    for (size_t i = 0; i < t.size(); ++i) {
        const uint32_t a = kTableAddr + static_cast<uint32_t>(i) * kEntrySize;
        const TypeEntry& e = t[i];
        const uint32_t name_ptr = exe.u32(a);
        const uint32_t model_ptr = exe.u32(a + 8);
        CHECK(name_ptr != 0);
        CHECK(model_ptr != 0);  // kein Nullzeiger, auch nicht ohne Modell
        CHECK_EQ(exe.cstring(name_ptr), std::string(e.name));
        CHECK_EQ(exe.i32(a + 4), e.class_id);
        CHECK_EQ(exe.cstring(model_ptr), std::string(e.model));
        if (e.model.empty()) CHECK_EQ(model_ptr, kEmptyText);
        CHECK_EQ(exe.u32(a + 0xc), e.mount_bits);
        CHECK_EQ(exe.i32(a + 0x10), static_cast<int32_t>(e.default_weapon));
        CHECK_EQ(exe.i32(a + 0x14), static_cast<int32_t>(e.default_weapon2));
        CHECK_EQ(exe.i32(a + 0x18), static_cast<int32_t>(e.default_tech));
        CHECK_EQ(exe.i32(a + 0x1c), static_cast<int32_t>(e.default_tech2));
    }
    // Ende der Tabelle: hinter Eintrag 213 beginnt dessen Name, ein 215. Eintrag existiert nicht.
    const uint32_t end = kTableAddr + static_cast<uint32_t>(kTypeCount) * kEntrySize;
    CHECK_EQ(end, 0x5904b0u);
    CHECK_EQ(exe.u32(kTableAddr + 213 * kEntrySize), end);
    // unit_type_entry 0x49b770: shl eax, 5; add eax, 0x58e9f0 (Eintrag i = Start + i * 32).
    const auto code = exe.bytes(0x49b770, 12);
    REQUIRE(code.size() == 12);
    const uint8_t expect[12] = {0x8b, 0x44, 0x24, 0x04, 0xc1, 0xe0, 0x05, 0x05, 0xf0, 0xe9, 0x58, 0x00};
    for (size_t k = 0; k < 12; ++k) CHECK_EQ(static_cast<int>(code[k]), static_cast<int>(expect[k]));
}

TEST("game: TypeCatalog, check_platoon_types über alle platoons/*.plt ohne Diagnose") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    const TypeCatalog cat(type_table());
    int files_checked = 0, units = 0;
    for (const std::string& name : fs.list("platoons")) {
        if (name.size() < 4 || !files::iequals(name.substr(name.size() - 4), ".plt")) continue;
        const std::string path = "platoons/" + name;
        const auto bytes = fs.read_all(path);
        REQUIRE(bytes.has_value());
        Diagnostics parse_diag;
        const auto p = game_data::parse_platoon(*bytes, &parse_diag);
        REQUIRE(p.ok());
        Diagnostics d;
        const Status s = game_data::check_platoon_types(*p, cat, &d);
        if (!s.ok()) test::fail(__FILE__, __LINE__, path + ": " + s.error());
        if (!d.empty()) test::fail(__FILE__, __LINE__, path + ":" + diag_text(d));
        for (const auto& u : p->units) {
            if (!u) continue;
            ++units;
            // Alle sieben Typnamen sind bekannt oder "NULL".
            for (const std::string& tn : u->type_names)
                CHECK(tn == game_data::kNoTypeName || cat.index_of(tn).has_value());
        }
        for (const std::string& up : p->upgrades) CHECK(cat.index_of(up).has_value());
        ++files_checked;
    }
    CHECK(files_checked >= 2);  // inplay.plt, training.plt
    CHECK(units > 0);
}

TEST("game: TypeCatalog, resolve_mission_interface über alle missions/*/interface.txt ohne Diagnose") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    const TypeCatalog cat(type_table());
    int checked = 0;
    std::vector<std::string> without;
    for (const std::string& m : fs.list("missions")) {
        if (!fs.is_dir("missions/" + m)) continue;
        if (!fs.exists(game_data::mission_interface_path(m))) {
            without.push_back(m);
            continue;
        }
        Diagnostics parse_diag;  // interface.ignored u. a. gehören zum Leser, nicht zur Auflösung
        const auto mi = game_data::load_mission_interface(fs, m, &parse_diag);
        REQUIRE(mi.ok());
        Diagnostics d;
        const game_data::InterfaceTable table = game_data::resolve_mission_interface(*mi, cat, &d);
        if (!d.empty()) test::fail(__FILE__, __LINE__, m + ":" + diag_text(d));
        // Jede Zeile hat ihren Eintrag gesetzt.
        for (const auto& b : mi->bugs) {
            const auto i = cat.index_of(b);
            CHECK(i && table[static_cast<size_t>(*i)].bug);
        }
        for (const auto& u : mi->mandatory) {
            const auto i = cat.index_of(u.type);
            CHECK(i && table[static_cast<size_t>(*i)].mandatory);
        }
        ++checked;
    }
    CHECK_EQ(checked, 24);
    // Ausnahme: missions/endgame hat keine interface.txt (dateien-formate.md 2.8, mission_interface.h).
    REQUIRE(without.size() == 1);
    CHECK(files::iequals(without[0], "endgame"));
}
