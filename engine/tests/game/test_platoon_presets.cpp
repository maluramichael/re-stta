// Neuer Zug aus einer Vorlage (game/units/platoon_presets.h): Aufbau mit erfundenen Werten ohne Spieldateien,
// byte-gleicher Rundlauf über game_data::write_platoon, parse_platoon und load_platoon, Abgleich mit
// platoons/training.plt der Installation (RESTTA_DATA).
#include "test.h"

#include "core/files.h"
#include "core/random.h"
#include "exe_image.h"
#include "game/units/platoon_presets.h"
#include "game/units/type_catalog.h"
#include "game_data/platoon_file.h"

#include <cstdint>
#include <cstdio>
#include <ctime>
#include <optional>
#include <set>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::game::units;

namespace {

constexpr bool kMale = false;
constexpr bool kFemale = true;

// Erfundene Tabellen: Grundtypen 122 und 123, die drei Waffen der Vorlagen, Beförderung mit festen Zuwächsen.
struct FakeData {
    AttrTable attr;
    PromoteTable promote;
    LoadoutCatalog catalog = loadout_catalog(type_table());
    TypeCatalog types{type_table()};

    FakeData() {
        auto add = [&](TypeId id, uint32_t flags, float base) {
            AttrRecord& r = attr.rows[static_cast<size_t>(id)];
            r.id = id;
            r.flags = flags;
            r.stats.str = base;
            r.stats.acc = base + 1;
            r.stats.range = base + 2;
            r.stats.hp = base + 3;
            r.stats.spd = base + 4;
            r.stats.psi = base + 5;
            r.stats.arm = base + 6;
            attr.present[static_cast<size_t>(id)] = true;
        };
        add(122, 0, 20);
        add(123, 0, 19);
        const TypeId weapons[] = {190, 167, 170};
        for (const TypeId w : weapons) add(w, kFlagPlayerItem | kFlagWeapon, 0);
        for (int r = 1; r <= kPromoteRanks; ++r)
            for (int c = 0; c < kPromoteColumns; ++c)
                promote.rows[static_cast<size_t>(r)][static_cast<size_t>(c)] = static_cast<float>(r + c);
    }
};

// Text "T<Adresse>" für jeden Eintrag.
std::optional<std::string> fake_name(const PresetText& t) {
    return "T" + std::to_string(t.source);
}

std::tm fixed_time() {
    std::tm t{};
    t.tm_year = 2026 - 1900;
    t.tm_mon = 10;  // November
    t.tm_mday = 30;
    t.tm_hour = 15;
    t.tm_min = 55;
    t.tm_sec = 49;
    t.tm_wday = 1;  // Montag
    return t;
}

int used(const PresetUnits& u) {
    int n = 0;
    for (const PresetUnit& e : u) n += e.used() ? 1 : 0;
    return n;
}

// Schreiben, lesen, schreiben: dieselben Bytes, Lesen ohne Diagnose, Typnamen bekannt.
void check_round_trip(const game_data::PlatoonFile& p, const game_data::UnitTypeLookup& types,
                      const std::string& what) {
    Diagnostics d;
    const std::vector<uint8_t> bytes = game_data::write_platoon(p, p.created, &d);
    for (const auto& x : d) test::fail(__FILE__, __LINE__, what + " schreiben: " + x.code + " " + x.text);
    Diagnostics r;
    auto back = game_data::parse_platoon(bytes, &r);
    if (!back.ok()) {
        test::fail(__FILE__, __LINE__, what + ": " + back.error());
        return;
    }
    for (const auto& x : r) test::fail(__FILE__, __LINE__, what + " lesen: " + x.code + " " + x.text);
    Diagnostics c;
    CHECK(game_data::check_platoon_types(*back, types, &c).ok());
    for (const auto& x : c) test::fail(__FILE__, __LINE__, what + " Typen: " + x.code + " " + x.text);
    const std::vector<uint8_t> again = game_data::write_platoon(*back, back->created);
    if (again != bytes) test::fail(__FILE__, __LINE__, what + ": Bytes nach dem Rundlauf verschieden");

    // Über die Dateischicht als training.plt und mit load_platoon zurück.
    const std::string dir = test::temp_dir("platoon_presets");
    files::FileSystem fs(dir);
    CHECK(game_data::save_platoon(fs, game_data::kSlotTraining, p, p.created).ok());
    auto loaded = game_data::load_platoon(fs, game_data::kSlotTraining);
    REQUIRE(loaded.ok());
    CHECK(game_data::write_platoon(*loaded, loaded->created) == bytes);
}

}  // namespace

TEST("game: Vorlagenzug, Aufbau und Zufall wie 0x4af160") {
    const FakeData f;
    const PresetContext ctx{f.attr, f.promote, f.catalog, f.types, fake_name};
    for (int w = 0; w < kPresetCount; ++w) {
        const PlatoonPreset& v = platoon_presets()[static_cast<size_t>(w)];
        MsvcRand rng(1234);
        Diagnostics d;
        auto p = new_platoon_from_preset(w, {ctx, rng, &d}, fixed_time());
        REQUIRE(p.ok());
        for (const auto& x : d) test::fail(__FILE__, __LINE__, x.code + " " + x.text);

        // zwei rand() je Soldat
        MsvcRand expect(1234);
        for (int i = 0; i < 2 * used(v.units); ++i) expect.next();
        CHECK_EQ(rng.state(), expect.state());

        CHECK_EQ(p->created, std::string("Mon Nov 30 15:55:49 2026\n"));
        CHECK_EQ(p->save_name, std::string("NoName"));
        CHECK_EQ(p->current_level, std::string(v.level));
        CHECK_EQ(p->lieutenant, "T" + std::to_string(v.units[36].name.source));  // Johnny führt
        CHECK_EQ(p->profile, 2);
        CHECK_EQ(p->insignia, 9);
        CHECK_EQ(p->platoon_name, "T" + std::to_string(kPresetPlatoonName.source));
        CHECK_EQ(p->upgrade_points, 0);
        CHECK(p->upgrades.empty());
        for (int s = 0; s < kPresetSlots; ++s) {
            const PresetUnit& e = v.units[static_cast<size_t>(s)];
            const auto& u = p->units[static_cast<size_t>(s)];
            CHECK_EQ(u.has_value(), e.used());
            if (!u) continue;
            CHECK_EQ(u->name, "T" + std::to_string(e.name.source));
            CHECK_EQ(u->flags, 0u);
            CHECK_EQ(u->ints_a[0], e.rank);
            CHECK_EQ(u->ints_a[4], e.face);
            CHECK_EQ(u->type_names[0],
                     std::string(face_is_female(e.face) ? "ST_UNIT_TYPE_TERRAN_MI_0_FEM" : "ST_UNIT_TYPE_TERRAN_MI_0"));
            CHECK_EQ(u->type_names[1], std::string("NULL"));
            CHECK_EQ(u->type_names[2], std::string("NULL"));
        }
        check_round_trip(*p, f.types, "Vorlage " + std::to_string(w));
    }
}

TEST("game: Vorlagenzug ohne Namensquelle nimmt die Vorgaben") {
    const FakeData f;
    const PresetContext ctx{f.attr, f.promote, f.catalog, f.types, {}};
    MsvcRand rng(1);
    Diagnostics d;
    auto p = new_platoon_from_preset(0, {ctx, rng, &d}, fixed_time());
    REQUIRE(p.ok());
    REQUIRE(p->units[36].has_value());
    CHECK_EQ(p->units[36]->name, std::string("Name"));
    CHECK_EQ(p->lieutenant, std::string("Name"));
    CHECK_EQ(p->platoon_name, std::string("PlatName"));
    CHECK_EQ(d.size(), 2u);
    for (const auto& x : d) CHECK_EQ(x.code, std::string(kPresetDiagNoText));

    // Locale-Quelle: Zeile 471 trägt Johnny, der Zugname hat keine Zeile.
    game_data::LocaleTable locale;
    locale.set_line(471, "Johnny");
    const PresetContext lctx{f.attr, f.promote, f.catalog, f.types, locale_name_source(locale)};
    Diagnostics d2;
    auto q = new_platoon_from_preset(0, {lctx, rng, &d2}, fixed_time());
    REQUIRE(q.ok());
    CHECK_EQ(q->lieutenant, std::string("Johnny"));
    CHECK_EQ(q->platoon_name, std::string("PlatName"));
    CHECK_EQ(d2.size(), 1u);
}

TEST("game: Vorlagenzug, unbekannte Vorlage ist ein Fehler") {
    const FakeData f;
    const PresetContext ctx{f.attr, f.promote, f.catalog, f.types, fake_name};
    MsvcRand rng(1);
    CHECK(!new_platoon_from_preset(-1, {ctx, rng}, fixed_time()).ok());
    CHECK(!new_platoon_from_preset(kPresetCount, {ctx, rng}, fixed_time()).ok());
    CHECK_EQ(rng.state(), 1u);  // nichts gezogen
}

TEST("game: Führer des Vorlagenzugs wie best_slot_le6_4affd0") {
    PlatoonSoldiers s;
    CHECK_EQ(preset_leader_slot(s), -1);
    auto put = [&](int slot, int rank) {
        Soldier x;
        x.rank = rank;
        s[static_cast<size_t>(slot)] = x;
    };
    put(3, 2);
    put(7, 3);
    put(9, 7);   // über 6: nie gewählt, wenn nicht erster
    put(12, 3);  // nicht höher als 3: bleibt bei 7
    CHECK_EQ(preset_leader_slot(s), 7);
    // ORIGINAL: der erste belegte Platz gilt auch mit Rang über 6, ein späterer muss ihn übertreffen.
    PlatoonSoldiers t;
    Soldier a;
    a.rank = 8;
    t[0] = a;
    Soldier b;
    b.rank = 6;
    t[5] = b;
    CHECK_EQ(preset_leader_slot(t), 0);
}

TEST("game: Kampagnenzug wie 0x4af050") {
    const FakeData f;
    const PresetContext ctx{f.attr, f.promote, f.catalog, f.types, fake_name};
    const PlatoonTemplate block{"Lt Block", "Zug Block", 5, 86};
    MsvcRand rng(99);
    Diagnostics d;
    const game_data::PlatoonFile p = new_platoon_from_template(block, {ctx, rng, &d}, fixed_time());
    for (const auto& x : d) test::fail(__FILE__, __LINE__, x.code + " " + x.text);
    MsvcRand expect(99);
    for (int i = 0; i < 2 * 19; ++i) expect.next();
    CHECK_EQ(rng.state(), expect.state());
    CHECK_EQ(p.current_level, std::string("c1m2"));
    CHECK_EQ(p.lieutenant, std::string("Lt Block"));
    CHECK_EQ(p.platoon_name, std::string("Zug Block"));
    CHECK_EQ(p.insignia, 5);
    CHECK_EQ(p.profile, 86);
    REQUIRE(p.units[36].has_value());
    CHECK_EQ(p.units[36]->name, std::string("Lt Block"));  // nicht der Platzhalter 0x593b2c
    CHECK_EQ(p.units[36]->ints_a[4], 86);
    CHECK_EQ(p.units[36]->ints_a[0], 4);
    CHECK_EQ(p.units[36]->type_names[0], std::string("ST_UNIT_TYPE_TERRAN_MI_0_FEM"));  // Gesicht 86 weiblich
    int n = 0;
    for (const auto& u : p.units) n += u ? 1 : 0;
    CHECK_EQ(n, 19);
    check_round_trip(p, f.types, "Kampagnenzug");
}

namespace {

// Die Dateien der Installation für Tests mit den echten Tabellen; ohne Nvidia-Exe fehlen die Texte der Vorlagen.
struct Installed {
    test::ExeImage exe;
    files::FileSystem fs;
    AttrTable attr;
    PromoteTable promote;
    LoadoutCatalog catalog = loadout_catalog(type_table());
    TypeCatalog types{type_table()};

    explicit Installed(const std::string& dir) : exe(dir), fs(dir) {
        if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand (Texte der Vorlagen)");
        auto a = load_db_attr(fs);
        auto p = load_promote(fs);
        REQUIRE(a.ok());
        REQUIRE(p.ok());
        attr = *a;
        promote = *p;
    }
    // Namen aus den Texten der Exe.
    PresetContext exe_context() const {
        return PresetContext{attr, promote, catalog, types, [this](const PresetText& t) -> std::optional<std::string> {
                                 return exe.cstring(t.source, 64);
                             }};
    }
};

// Zufällig sind nur die sieben Werte je Soldat: Grundwerte mal (105 - rand() % 10) * 0.01, dann die Ränge. Der Wert
// der Datei muss einer der zehn möglichen sein; dann gilt er für den Vergleich. Übernimmt die Werte der Datei in gen
// und liefert die Zahl der Soldaten, bei denen das ging.
int adopt_file_stats(game_data::PlatoonFile& gen, const game_data::PlatoonFile& file, const Installed& in) {
    int matched = 0;
    for (int s = 0; s < kPresetSlots; ++s) {
        auto& g = gen.units[static_cast<size_t>(s)];
        const auto& f = file.units[static_cast<size_t>(s)];
        REQUIRE(g.has_value() == f.has_value());
        if (!g) continue;
        const Soldier so = soldier_from_saved(*g, s, in.types);
        int hit = -1;
        bool gen_ok = false;
        for (int k = 0; k < 10; ++k) {
            Soldier x;
            x.base = so.base;
            x.rank = so.rank;
            copy_scaled_stats(x, in.attr, (105.0f - static_cast<float>(k)) * 0.01f);
            reset_level(x, in.promote);
            if (x.stats == f->values) hit = k;
            if (x.stats == g->values) gen_ok = true;
        }
        CHECK(gen_ok);
        if (hit < 0) {
            test::fail(__FILE__, __LINE__, "Unit" + std::to_string(s) + ": Werte der Datei passen zu keinem Faktor");
            continue;
        }
        g->values = f->values;
        ++matched;
    }
    return matched;
}

// Zusatzwaffen (Vorlagen 1 und 3): Platz 0 jedes Soldaten 36..47 trägt den Typ der Tabelle.
void check_extra_weapons(const game_data::PlatoonFile& p, const TypeCatalog& types) {
    for (const PresetWeapon& wp : preset_extra_weapons()) {
        const auto& u = p.units[static_cast<size_t>(wp.slot)];
        REQUIRE(u.has_value());
        CHECK_EQ(u->type_names[3], std::string(types.name_of(wp.item)));
    }
}

}  // namespace

TEST("game: jede Vorlage mit den Spieldateien ohne Diagnose (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const Installed in(dir);
    const PresetContext ctx = in.exe_context();
    const TypeCatalog& types = in.types;
    for (int w = 0; w < kPresetCount; ++w) {
        MsvcRand rng(static_cast<uint32_t>(w) + 1);
        Diagnostics d;
        auto p = new_platoon_from_preset(w, {ctx, rng, &d}, fixed_time());
        REQUIRE(p.ok());
        for (const auto& x : d) test::fail(__FILE__, __LINE__, "Vorlage " + std::to_string(w) + ": " + x.text);
        CHECK_EQ(p->platoon_name, std::string("OCS Team"));  // kurzer Beleg
        CHECK_EQ(p->lieutenant, std::string("Johnny"));
        check_round_trip(*p, types, "Vorlage " + std::to_string(w));
        if (platoon_presets()[static_cast<size_t>(w)].extra_weapons) check_extra_weapons(*p, types);
    }
    MsvcRand rng(7);
    Diagnostics d;
    const game_data::PlatoonFile c =
        new_platoon_from_template({"Johnny", "Apache", 0, 2}, {ctx, rng, &d}, fixed_time());
    for (const auto& x : d) test::fail(__FILE__, __LINE__, "Kampagnenzug: " + x.text);
    check_round_trip(c, types, "Kampagnenzug");
}

TEST("game: Trainingszug aus der Vorlage gleich platoons/training.plt (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const Installed in(dir);
    const files::FileSystem& fs = in.fs;
    auto bytes = fs.read_all(game_data::platoon_path(game_data::kSlotTraining));
    if (!bytes) SKIP("platoons/training.plt fehlt");
    auto file = game_data::parse_platoon(*bytes);
    REQUIRE(file.ok());
    int preset = -1;
    for (int w = 0; w < kPresetCount; ++w)
        if (files::iequals(file->current_level, platoon_presets()[static_cast<size_t>(w)].level)) preset = w;
    if (preset < 0) SKIP("training.plt gehört zu keiner Vorlage (CurrentLevel " + file->current_level + ")");

    const PresetContext ctx = in.exe_context();
    const TypeCatalog& types = in.types;
    MsvcRand rng(1);
    Diagnostics d;
    auto gen = new_platoon_from_preset(preset, {ctx, rng, &d}, fixed_time());
    REQUIRE(gen.ok());
    CHECK(d.empty());
    Diagnostics c;
    CHECK(game_data::check_platoon_types(*gen, types, &c).ok());
    CHECK(c.empty());

    const int matched = adopt_file_stats(*gen, *file, in);
    CHECK(matched > 0);
    // Zeit: nur die Kopfzeile l2.
    gen->created = file->created;
    CHECK(*gen == *file);
    const std::vector<uint8_t> again = game_data::write_platoon(*gen, gen->created);
    CHECK_EQ(again.size(), bytes->size());
    CHECK(again == *bytes);
    std::printf("    Vorlage %d (%s), %d Soldaten bis auf die Werte gleich\n", preset, file->current_level.c_str(),
                matched);
}

// Seit Welle 10 (w10-frontend): Namensdatei (13.10)

namespace {

// Text der Namensdatei aus der Exe, so wie das Werkzeug ihn schreibt (Format im Kopf von platoon_presets.h).
std::string name_file_text(const test::ExeImage& exe) {
    std::string out = "[preset]\n";
    auto add = [&](const PresetText& t) {
        char key[16];
        std::snprintf(key, sizeof key, "0x%x", t.source);
        out += std::string(key) + "=" + exe.cstring(t.source, 64) + "\n";
    };
    add(kPresetPlatoonName);
    for (const PlatoonPreset& p : platoon_presets())
        for (const PresetUnit& e : p.units)
            if (e.used()) add(e.name);
    for (const PresetUnit& e : template_units())
        if (e.used()) add(e.name);
    // random_name_4b0280: 79 männliche, 47 weibliche Vor- und Nachnamen.
    struct Table {
        std::string_view section;
        uint32_t va;
        int count;
    };
    for (const Table& tab :
         {Table{kNameSectionFirstMale, 0x592098, 79}, Table{kNameSectionLastMale, 0x5921d4, 79},
          Table{kNameSectionFirstFemale, 0x592310, 47}, Table{kNameSectionLastFemale, 0x5923cc, 47}}) {
        out += "[" + std::string(tab.section) + "]\n";
        for (int i = 0; i < tab.count; ++i)
            out += "line" + std::to_string(i) + "=" + exe.cstring(exe.u32(tab.va + static_cast<uint32_t>(i) * 4), 64) +
                   "\n";
    }
    return out;
}

// Alle count Paare aus Vor- und Nachname einer Liste, dahinter nichts mehr.
void check_recruit_names(const NameFile& names, bool female, int count) {
    for (int i = 0; i < count; ++i) {
        const auto name = names.recruit(female, i, count - 1 - i);
        REQUIRE(name.has_value());
        CHECK(name->find(' ') != std::string::npos);
    }
    CHECK(!names.recruit(female, count, 0).has_value());
}

}  // namespace

TEST("game: Namensdatei, Vorlagennamen und Rekruten (erfunden)") {
    CHECK(NameFile().empty());
    CHECK(!NameFile().preset(0x593c54).has_value());
    CHECK(!NameFile().recruit(kMale, 0, 0).has_value());
    const NameFile n = NameFile::parse(
        "[preset]\r\n0x593c54=Erste Probe\r\n0x56d4c0=Probezug\r\n"
        "[first_male]\r\nline0=An\r\nline1=Bo\r\n[last_male]\r\nline0=Cy\r\n"
        "[first_female]\r\nline0=Di\r\n[last_female]\r\nline0=Ed\r\n");
    CHECK(!n.empty());
    CHECK_EQ(n.preset(0x593c54).value_or(""), std::string("Erste Probe"));
    CHECK_EQ(n.preset(kPresetPlatoonName.source).value_or(""), std::string("Probezug"));
    CHECK(!n.preset(0x593c44).has_value());
    CHECK_EQ(n.recruit(kMale, 1, 0).value_or(""), std::string("Bo Cy"));
    CHECK_EQ(n.recruit(kFemale, 0, 0).value_or(""), std::string("Di Ed"));
    CHECK(!n.recruit(kMale, 0, 1).has_value());  // Nachname fehlt

    // Reihenfolge der Quellen: Datei, dann Locale; sonst die Vorgabe des Originals mit Diagnose.
    game_data::LocaleTable locale;
    locale.set_line(471, "Johnny");
    const FakeData f;
    const PresetContext ctx{f.attr, f.promote, f.catalog, f.types, installation_name_source(n, locale)};
    MsvcRand rng(5);
    Diagnostics d;
    const game_data::PlatoonFile p = new_platoon_from_template({"Lt", "Zug", 0, 2}, {ctx, rng, &d}, fixed_time());
    REQUIRE(p.units[0].has_value());
    REQUIRE(p.units[1].has_value());
    CHECK_EQ(p.units[0]->name, std::string("Erste Probe"));
    CHECK_EQ(p.units[1]->name, std::string("Name"));
    CHECK_EQ(d.size(), 17u);  // 18 Reservisten, einer mit Namen
    MsvcRand rng2(5);
    auto training = new_platoon_from_preset(0, {ctx, rng2}, fixed_time());
    REQUIRE(training.ok());
    CHECK_EQ(training->lieutenant, std::string("Johnny"));
    CHECK_EQ(training->platoon_name, std::string("Probezug"));

    // Über die Dateischicht; ohne Datei leer.
    const std::string dir = test::temp_dir("preset_names");
    files::FileSystem fs(dir);
    CHECK(NameFile::load(fs).empty());
    REQUIRE(fs.write_text(kNameFile, "[preset]\n0x593c54=X\n"));
    CHECK_EQ(NameFile::load(fs).preset(0x593c54).value_or(""), std::string("X"));
}

TEST("game: Kampagnenzug mit der Namensdatei der Installation ohne \"Name\" (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const Installed in(dir);
    const TypeCatalog& types = in.types;
    const NameFile names = NameFile::parse(name_file_text(in.exe));
    const game_data::LocaleTable locale;
    const PresetContext ctx{in.attr, in.promote, in.catalog, types, installation_name_source(names, locale)};
    MsvcRand rng(3);
    Diagnostics d;
    const game_data::PlatoonFile p = new_platoon_from_template({"Lt", "Zug", 0, 2}, {ctx, rng, &d}, fixed_time());
    for (const auto& x : d) test::fail(__FILE__, __LINE__, x.code + " " + x.text);
    std::set<std::string> seen;
    for (const auto& u : p.units) {
        if (!u) continue;
        CHECK(u->name != std::string(kDefaultSoldierName));
        seen.insert(u->name);
    }
    CHECK_EQ(seen.size(), 19u);  // alle verschieden
    for (int female = 0; female < 2; ++female) check_recruit_names(names, female != 0, female ? 47 : 79);
    check_round_trip(p, types, "Kampagnenzug mit Namen");
}
