// Tests für game/units/unit_anim_table.h (Pakete w6-einheit, w7-strukturen): Namenslisten und Tabellen gegen die Exe,
// Regeln der Animationswahl, Spuren der Strukturen, Licht der Karte, Animationen der Modelle der Installation.
#include "game/units/unit_anim_table.h"
#include "game/units/unit_draw.h"

#include "assets/anim_keys.h"
#include "assets/materials.h"
#include "assets/pdo.h"
#include "core/binary.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "exe_image.h"
#include "game/anim/animation.h"
#include "game/units/attr_table.h"
#include "game/units/model_names.h"
#include "game/units/soldier.h"
#include "game/units/type_catalog.h"
#include "game_data/platoon_file.h"
#include "gfx/model_library.h"
#include "mission/bughole_file.h"
#include "mission/level_table.h"
#include "mission/mission_files.h"
#include "render/scene_sink.h"
#include "render/scene_state.h"
#include "test.h"
#include "world/camera.h"
#include "world/frustum.h"
#include "world/terrain_file.h"
#include "world/units.h"

#include <bit>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "unit_draw_test_support.h"

using namespace restta;
using namespace restta::game::units;
using namespace restta::game::units::draw_test;
namespace anim = restta::game::anim;

namespace {

constexpr bool kScripted = true;  // structure_anim: Wunsch nach dem Anlegen
constexpr bool kAtCreate = false;
constexpr bool kDamaged = true;  // structure_anim: zerstörte Fassung
constexpr bool kIntact = false;

}  // namespace

// Exe-Tabellen

TEST("game: unit_anim Namensliste der Soldaten 0x561884 gleich der Exe") {
    const auto names = soldier_anim_names();
    CHECK_EQ(names.size(), size_t(210));
    CHECK_EQ(soldier_anim_name(0, kSlotRun), std::string_view("H1_run"));
    CHECK_EQ(soldier_anim_name(2, kSlotDeath1), std::string_view("H3_death1"));
    CHECK(soldier_anim_name(3, 0).empty());
    CHECK(soldier_anim_name(0, 70).empty());
    for (int g = 0; g < kSoldierAnimGroups; ++g)
        for (int i = 0; i < kSoldierAnimsPerGroup; ++i) {
            const std::string_view n = names[static_cast<size_t>(g * kSoldierAnimsPerGroup + i)];
            CHECK(n.size() > 3 && n[0] == 'H' && n[1] == static_cast<char>('1' + g) && n[2] == '_');
            CHECK_EQ(n.substr(3), names[static_cast<size_t>(i)].substr(3));
        }
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    for (size_t i = 0; i < names.size(); ++i) {
        const uint32_t ptr = exe.u32(kSoldierAnimNamesAddress + static_cast<uint32_t>(4 * i));
        CHECK_EQ(exe.cstring(ptr), std::string(names[i]));
    }
    // Direkt dahinter beginnt die Liste der Zustände (Ende der Tabelle).
    CHECK_EQ(exe.cstring(exe.u32(kSoldierAnimNamesAddress + 4 * 210)), std::string("ST_TERUNIT_LOWER_NULL"));
}

TEST("game: unit_anim Namenslisten und Modelle der Bug-Klassen gleich der Exe") {
    const auto tables = bug_anim_tables();
    CHECK_EQ(tables.size(), size_t(14));
    for (int c = 140; c <= 153; ++c) CHECK(bug_anim_table(c) != nullptr);
    CHECK(bug_anim_table(146)->names.size() == 14);
    CHECK(bug_anim_table(147)->names.size() == 13);
    CHECK_EQ(bug_model_path(*bug_anim_table(140), 13), std::string_view("Export/Pows/brain.pow"));
    CHECK_EQ(bug_model_path(*bug_anim_table(140), 14), std::string_view("Export/Pows/mutantholland.pow"));
    // Jede Bug-Art des Typkatalogs (13 bis 28) hat eine Tabelle.
    for (TypeId t = 13; t <= 28; ++t) CHECK(bug_anim_table(type_table()[static_cast<size_t>(t)].class_id) != nullptr);
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    for (const BugAnimTable& t : tables) {
        for (size_t i = 0; i < t.names.size(); ++i)
            CHECK_EQ(exe.cstring(exe.u32(t.names_address + static_cast<uint32_t>(4 * i))), std::string(t.names[i]));
        CHECK_EQ(exe.cstring(t.model_address), std::string(t.model));
        if (!t.model_alt.empty()) CHECK_EQ(exe.cstring(t.model_alt_address), std::string(t.model_alt));
        // Der Klassencode lädt die Liste mit mov edi/esi, Liste (Opcode 0xbf bzw. 0xbe, Adresse danach): gesucht wird
        // die Adresse als Wort im Code der Klassenfunktion (die ersten 0x1000 Byte).
        bool found = false;
        const auto code = exe.bytes(t.handler, 0x1000);
        for (size_t o = 1; !found && o + 4 <= code.size(); ++o)
            found = (code[o - 1] == 0xbf || code[o - 1] == 0xbe) && load_le32(code.data() + o) == t.names_address;
        CHECK(found);
    }
    // Faktor 0.4 der Klasse 0x8c (0x55c34c).
    CHECK_EQ(exe.f32(0x55c34c), bug_anim_table(140)->model_scale);
    CHECK_EQ(exe.f32(0x55c32c), bug_anim_table(151)->model_scale);  // tanker
}

TEST("game: unit_anim Konstanten des Tempos gleich der Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    // Lauf: v · 0.167 höchstens 1.75; Schleichen: v · 0.333 höchstens 1.0; Warrior v · 0.1, Arbeiter v · 0.3.
    CHECK_EQ(soldier_anim({UnitAnim::Run, Behaviour::Normal, 0, 1.0f}).speed, exe.f32(0x55c414));
    CHECK_EQ(soldier_anim({UnitAnim::Run, Behaviour::Normal, 0, 100.0f}).speed, exe.f32(0x55c410));
    CHECK_EQ(soldier_anim({UnitAnim::Walk, Behaviour::Stealth, 0, 1.0f}).speed, exe.f32(0x55c40c));
    CHECK_EQ(soldier_anim({UnitAnim::Walk, Behaviour::Stealth, 0, 100.0f}).speed, exe.f32(0x55c30c));
    CHECK_EQ(bug_anim(*bug_anim_table(146), UnitAnim::Walk, 1.0f).speed, exe.f32(0x55c33c));
    CHECK_EQ(bug_anim(*bug_anim_table(147), UnitAnim::Walk, 1.0f).speed, exe.f32(0x55c320));
    // Detailstufen der Einheiten: Schwellen 0x55c9dc (800) und 0x55c740 (3600), Faktor 0x55c9e0 mit tan(20°) gleich 1.
    CHECK_EQ(unit_lod_level(exe.f32(0x55c9dc), 8), 1u);
    CHECK_EQ(unit_lod_level(std::nextafter(exe.f32(0x55c9dc), 0.0f), 8), 0u);
    CHECK_EQ(unit_lod_level(exe.f32(0x55c740), 8), 2u);
    CHECK_NEAR(exe.f32(0x55c9e0) * std::tan(world::kMissionHfov * 0.5f), 1.0f, 1e-6);
}

// Regeln

TEST("game: unit_anim Soldat nach 0x4213a0 mit Ersatz nach 0x423010") {
    AnimChoice c = soldier_anim({UnitAnim::Idle, Behaviour::Normal, 0, 0.0f});
    CHECK_EQ(c.name, std::string("H1_idle_lkaround"));
    CHECK_EQ(c.index, 0);
    CHECK(c.mode == anim::EndMode::Loop);
    c = soldier_anim({UnitAnim::Idle, Behaviour::Normal, 2, 0.0f});
    CHECK_EQ(c.name, std::string("H3_idle_lkaround"));
    CHECK_EQ(c.index, 140);
    CHECK_EQ(soldier_anim({UnitAnim::Idle, Behaviour::Stealth, 0, 0.0f}).name, std::string("H1_stealthlkaround"));
    c = soldier_anim({UnitAnim::Walk, Behaviour::Normal, 1, 6.0f});
    CHECK_EQ(c.name, std::string("H2_run"));
    CHECK_NEAR(c.speed, 6.0f * 0.167f, 1e-5);
    CHECK_NEAR(soldier_anim({UnitAnim::Run, Behaviour::Aggressive, 0, 20.0f}).speed, 1.75f, 1e-6);
    CHECK_NEAR(soldier_anim({UnitAnim::Walk, Behaviour::Normal, 0, 0.0f}).speed, 1.0f, 1e-6);  // ohne Bewegung Tempo 1
    c = soldier_anim({UnitAnim::Walk, Behaviour::Stealth, 0, 6.0f});
    CHECK_EQ(c.name, std::string("H1_stealthwalk"));
    CHECK_NEAR(c.speed, 1.0f, 1e-6);
    c = soldier_anim({UnitAnim::Fire, Behaviour::Normal, 0, 0.0f});
    CHECK_EQ(c.name, std::string("H1_fire1"));
    CHECK_EQ(c.speed, 0.0f);  // ORIGINAL: Oberkörper mit Platz 4 bekommt Tempo 0 (0x421d69)
    c = soldier_anim({UnitAnim::Hit, Behaviour::Normal, 0, 0.0f});
    CHECK_EQ(c.name, std::string("H1_bodyhitF"));
    CHECK(c.mode == anim::EndMode::Hold);
    c = soldier_anim({UnitAnim::Die, Behaviour::Normal, 0, 0.0f});
    CHECK_EQ(c.name, std::string("H1_death1"));
    CHECK(c.mode == anim::EndMode::Hold);
    CHECK(!c.start_at_end);
    c = soldier_anim({UnitAnim::Dead, Behaviour::Normal, 0, 0.0f});
    CHECK_EQ(c.name, std::string("H1_death1"));
    CHECK(c.start_at_end);
    CHECK_EQ(soldier_anim({UnitAnim::Special, Behaviour::Normal, 0, 0.0f}).name, std::string("H1_communicate"));
    // Ersatz: fehlt die Animation, dann Platz der Gruppe, dann Gruppe + 26.
    const HasAnimationFn only_relaxed = [](std::string_view n) { return n == "H2_relaxedlkarnd"; };
    c = soldier_anim({UnitAnim::Walk, Behaviour::Normal, 1, 0.0f}, only_relaxed);
    CHECK_EQ(c.name, std::string("H2_relaxedlkarnd"));
    CHECK_EQ(c.index, 70 + 26);
    const HasAnimationFn idle_and_relaxed = [](std::string_view n) {
        return n == "H1_idle_lkaround" || n == "H1_relaxedlkarnd";
    };
    CHECK_EQ(soldier_anim({UnitAnim::Die, Behaviour::Normal, 0, 0.0f}, idle_and_relaxed).name,
             std::string("H1_idle_lkaround"));
    const HasAnimationFn all = [](std::string_view) { return true; };
    CHECK_EQ(soldier_anim({UnitAnim::Die, Behaviour::Normal, 0, 0.0f}, all).name, std::string("H1_death1"));
}

TEST("game: unit_anim Gruppe der Namensliste nach 0x422f10") {
    const auto types = type_table();
    auto weapon = [&](TypeId t) { return &types[static_cast<size_t>(t)]; };
    CHECK_EQ(soldier_anim_group(kTypeMi0, nullptr), 0);
    CHECK_EQ(soldier_anim_group(kTypeMi0, weapon(kTypeLightRifle)), 0);  // 0x9c antwortet 0
    CHECK_EQ(soldier_anim_group(kTypeMi0, weapon(170)), 1);              // Rakete, 0x9a antwortet 1
    CHECK_EQ(soldier_anim_group(kTypeMi0, weapon(156)), 2);              // Kettenkanone, 0x9e antwortet 2
    CHECK_EQ(soldier_anim_group(kTypeMi0, weapon(159)), 2);              // Flammenwerfer Stufe 1
    CHECK_EQ(soldier_anim_group(kTypeMi0, weapon(158)), 0);              // Flammenwerfer Stufe 0
    for (const int t : {0x5c, 0x5d, 0x62, 0x63, 0x68, 0x69, 0x74, 0x75})
        CHECK_EQ(soldier_anim_group(static_cast<TypeId>(t), weapon(156)), 0);
    // Gelesene Antworten der Waffenklassen auf 0x241 (Kopf von unit_anim_table.h) gegen die Regel über das niedrigste
    // Tragepunktbit, für jede Waffe des Katalogs mit dieser Klasse. "_1"-Typen: Menge id_in_set_42d420.
    auto stage1 = [](TypeId t) {
        for (const int s : {0x9d, 0x9f, 0xa1, 0xa6, 0xa8, 0xab, 0xad, 0xaf, 0xb1, 0xb3, 0xbb, 0xbd, 0xbf})
            if (t == s) return true;
        return false;
    };
    struct Reply {
        int32_t cls;
        int reply;  // -1: Stufe 1 ergibt 2, sonst 0
    };
    constexpr Reply kReplies[] = {{0x9a, 1}, {0x9b, 0},  {0x9c, 0},  {0x9e, 2}, {0xa0, 0},
                                  {0xa1, 0}, {0xa2, -1}, {0xd8, -1}, {0xec, 0}, {0xed, 0}};
    int checked = 0;
    for (TypeId t = 143; t <= 200; ++t) {
        const TypeEntry& e = types[static_cast<size_t>(t)];
        for (const Reply& r : kReplies) {
            if (e.class_id != r.cls) continue;
            const int expect = r.reply >= 0 ? r.reply : (stage1(t) ? 2 : 0);
            CHECK_EQ(soldier_anim_group(kTypeMi0, &e), expect);
            ++checked;
        }
    }
    CHECK(checked >= 16);
}

TEST("game: unit_anim Bugs nach Namensliste, Warrior und Arbeiter belegt") {
    const BugAnimTable& warrior = *bug_anim_table(146);
    const BugAnimTable& worker = *bug_anim_table(147);
    AnimChoice c = bug_anim(warrior, UnitAnim::Idle, 0.0f);
    CHECK_EQ(c.name, std::string("stationary"));
    CHECK_EQ(c.index, 6);
    c = bug_anim(warrior, UnitAnim::Walk, 20.0f);
    CHECK_EQ(c.name, std::string("walk"));
    CHECK_EQ(c.index, 0);
    CHECK_NEAR(c.speed, 2.0f, 1e-5);
    CHECK_EQ(bug_anim(warrior, UnitAnim::Run, 0.0f).name, std::string("aggressivewalk"));
    c = bug_anim(warrior, UnitAnim::Fire, 0.0f);
    CHECK_EQ(c.name, std::string("attack1"));
    CHECK_EQ(c.index, 3);
    CHECK(c.mode == anim::EndMode::Hold);
    c = bug_anim(warrior, UnitAnim::Die, 0.0f);
    CHECK_EQ(c.name, std::string("death1"));
    CHECK_EQ(c.index, 5);
    CHECK(c.mode == anim::EndMode::Hold);
    CHECK(bug_anim(warrior, UnitAnim::Dead, 0.0f).start_at_end);
    CHECK_EQ(bug_anim(warrior, UnitAnim::Hit, 0.0f).name, std::string("knockedback"));
    CHECK_EQ(bug_anim(worker, UnitAnim::Idle, 0.0f).index, 2);
    CHECK_EQ(bug_anim(worker, UnitAnim::Die, 0.0f).index, 8);
    c = bug_anim(worker, UnitAnim::Fire, 0.0f);  // Ersatz: keine Angriffsanimation in 0x5650e0
    CHECK_EQ(c.name, std::string("stationary"));
    CHECK(c.mode == anim::EndMode::Loop);
    CHECK_EQ(bug_anim(*bug_anim_table(145), UnitAnim::Die, 0.0f).name, std::string("injureddeath"));
    CHECK_EQ(bug_anim(*bug_anim_table(151), UnitAnim::Die, 0.0f).name, std::string("death"));
    CHECK_EQ(bug_anim(*bug_anim_table(152), UnitAnim::Walk, 0.0f).name, std::string("stationary"));
    CHECK_EQ(bug_anim(*bug_anim_table(153), UnitAnim::Fire, 0.0f).name, std::string("attack"));
    // Jede Klasse hat Idle und Die.
    for (const BugAnimTable& t : bug_anim_tables()) {
        CHECK(!bug_anim(t, UnitAnim::Idle, 0.0f).name.empty());
        CHECK(!bug_anim(t, UnitAnim::Walk, 0.0f).name.empty());
    }
}

TEST("game: unit_anim Objekte zeigen Animation 0 (0x5400b0)") {
    AnimChoice c = object_anim(UnitAnim::Idle);
    CHECK_EQ(c.model_index, 0);
    CHECK_EQ(c.speed, 0.0f);
    c = object_anim(UnitAnim::Special);
    CHECK_EQ(c.model_index, 0);
    CHECK(c.mode == anim::EndMode::Hold);
    CHECK(c.speed > 0.0f);
    c = object_anim(UnitAnim::Die);
    CHECK_EQ(c.model_index, 1);
    CHECK(c.mode == anim::EndMode::Hold);
    CHECK(object_anim(UnitAnim::Dead).start_at_end);
    CHECK(c.name.empty());
    CHECK(anim_class(UnitKind::Soldier) == AnimClass::Soldier);
    CHECK(anim_class(UnitKind::Bug) == AnimClass::Bug);
    CHECK(anim_class(UnitKind::Vehicle) == AnimClass::Object);
    CHECK(anim_class(UnitKind::Structure) == AnimClass::Object);
    CHECK(anim_class(UnitKind::Object) == AnimClass::Object);
    CHECK_EQ(unit_anim_name(UnitAnim::Dead), std::string_view("Dead"));
}

namespace {

constexpr bool kMale = false;
constexpr bool kFemale = true;
constexpr UnitAnim kBasicAnims[] = {UnitAnim::Idle, UnitAnim::Walk, UnitAnim::Fire, UnitAnim::Die};

HasAnimationFn has_in(const assets::PdoModel& m) {
    return [&m](std::string_view n) {
        for (const assets::PdoAnimation& a : m.animations)
            if (gfx::model_name_equal(a.name, n) && a.name.size() == n.size()) return true;
        return false;
    };
}

// Je Gruppe, die das Modell hat: Idle, Walk, Fire und Die oder ihr Ersatz.
void check_soldier_groups(const std::string& path, const HasAnimationFn& has) {
    for (int g = 0; g < kSoldierAnimGroups; ++g) {
        bool group_used = false;
        for (int i = 0; i < kSoldierAnimsPerGroup; ++i) group_used |= has(soldier_anim_name(g, i));
        if (!group_used) continue;
        for (const UnitAnim a : kBasicAnims) {
            const AnimChoice c = soldier_anim({a, Behaviour::Normal, g, 0.0f}, has);
            if (!has(c.name))
                test::fail(
                    __FILE__, __LINE__,
                    path + " Gruppe " + std::to_string(g) + ": " + std::string(unit_anim_name(a)) + " ohne Animation");
        }
    }
}

void check_soldier_model(gfx::ModelLibrary& lib, const std::string& path) {
    auto id = lib.load(path);
    REQUIRE(id);
    const assets::PdoModel& m = lib.get(*id)->model;
    const HasAnimationFn has = has_in(m);
    check_soldier_groups(path, has);
}

// Soldaten: jedes Animationsmodell, das ein Typ mit Klassenfunktion lädt; Rückgabe: Zahl der Modelle.
int check_soldier_models(const files::FileSystem& fs, gfx::ModelLibrary& lib, std::span<const TypeEntry> types) {
    int soldier_models = 0;
    for (TypeId t = 92; t <= 213; ++t) {
        const TypeEntry& e = types[static_cast<size_t>(t)];
        const auto rule = anims_rule(t, e.class_id);
        if (!rule) continue;
        for (const bool female : {kMale, kFemale}) {
            const std::string path = anims_model_path(*rule, types, female);
            if (!fs.exists(model_file_path(path))) continue;
            check_soldier_model(lib, path);
            ++soldier_models;
        }
    }
    return soldier_models;
}

void check_bug_model(gfx::ModelLibrary& lib, const BugAnimTable& t, std::string_view path) {
    auto id = lib.load(path);
    REQUIRE(id);
    const HasAnimationFn has = has_in(lib.get(*id)->model);
    for (const UnitAnim a : kBasicAnims) {
        const AnimChoice c = bug_anim(t, a, 0.0f);
        if (!has(c.name))
            test::fail(
                __FILE__, __LINE__,
                std::string(path) + ": " + std::string(unit_anim_name(a)) + " -> " + c.name + " fehlt im Modell");
    }
}

// Bugs: jede Klasse, deren Modell es gibt.
void check_bug_models(const files::FileSystem& fs, gfx::ModelLibrary& lib) {
    for (const BugAnimTable& t : bug_anim_tables()) {
        for (const std::string_view path : {t.model, t.model_alt}) {
            if (path.empty() || !fs.exists(model_file_path(path))) continue;
            check_bug_model(lib, t, path);
        }
    }
}

}  // namespace

TEST("game: unit_anim Modelle der Installation haben Idle, Walk, Fire und Die oder den Ersatz") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    gfx::ModelLibrary lib(fs, [](std::string_view) -> render::TextureId { return 1; });
    const auto types = type_table();
    // Soldaten: jedes Animationsmodell, das ein Typ mit Klassenfunktion lädt, je Gruppe, die das Modell hat.
    const int soldier_models = check_soldier_models(fs, lib, types);
    CHECK(soldier_models >= 30);
    // Training: Leutnant und Trupp (MI_0) zeigen ohne Ersatz Laufen, Feuern und Tod.
    {
        const auto rule = anims_rule(kTypeMi0, types[static_cast<size_t>(kTypeMi0)].class_id);
        REQUIRE(rule);
        auto id = lib.load(anims_model_path(*rule, types, kMale));
        REQUIRE(id);
        const HasAnimationFn has = has_in(lib.get(*id)->model);
        for (const UnitAnim a : kBasicAnims) CHECK(has(soldier_anim({a, Behaviour::Normal, 0, 0.0f}).name));
    }
    // Bugs: jede Klasse, deren Modell es gibt; Warrior und Arbeiter (Training) ohne Ausnahme.
    check_bug_models(fs, lib);
    CHECK(fs.exists(model_file_path(bug_anim_table(146)->model)));
    CHECK(fs.exists(model_file_path(bug_anim_table(147)->model)));
}

TEST("game: unit_anim Spuren der Strukturen (Klappziel, Käfig, Wanzenloch, Lager)") {
    // Klappziel (WeaponSystem: Idle auf, Special ab).
    AnimChoice c = structure_anim(StructureAnims::PopTarget, UnitAnim::Idle, kScripted, kIntact);
    CHECK_EQ(c.name, std::string("up"));
    CHECK(c.mode == anim::EndMode::Hold);
    CHECK_EQ(c.speed, 1.0f);
    // Idle ohne vorigen Wunsch ist ebenfalls "up" (Aufklappen gleich nach Create); "down" beim Anlegen setzt
    // WeaponSystem in seinem ersten Tick.
    CHECK_EQ(structure_anim(StructureAnims::PopTarget, UnitAnim::Idle, kAtCreate, kIntact).name, std::string("up"));
    CHECK_EQ(structure_anim(StructureAnims::PopTarget, UnitAnim::Special, kScripted, kIntact).name,
             std::string("down"));
    c = structure_anim(StructureAnims::PopTarget, UnitAnim::Die, kScripted, kDamaged);
    CHECK_EQ(c.name, std::string("Down"));
    CHECK_EQ(c.speed, 0.0f);
    CHECK_EQ(structure_anim(StructureAnims::PopTarget, UnitAnim::Dead, kAtCreate, kIntact).name, std::string("Down"));
    // Käfig: zu (Bild 0), offen, wieder zu.
    c = structure_anim(StructureAnims::Cage, UnitAnim::Idle, kAtCreate, kIntact);
    CHECK_EQ(c.name, std::string("open"));
    CHECK_EQ(c.speed, 0.0f);
    c = structure_anim(StructureAnims::Cage, UnitAnim::Special, kScripted, kIntact);
    CHECK_EQ(c.name, std::string("open"));
    CHECK_EQ(c.speed, 1.0f);
    CHECK(c.mode == anim::EndMode::Hold);
    CHECK_EQ(structure_anim(StructureAnims::Cage, UnitAnim::Idle, kScripted, kIntact).name, std::string("close"));
    // Wanzenloch.
    CHECK_EQ(bughole_anim(BugholePhase::Closed).name, std::string("bugholeopen"));
    CHECK_EQ(bughole_anim(BugholePhase::Closed).speed, 0.0f);
    CHECK_NEAR(bughole_anim(BugholePhase::Erupting).speed, 0.3f, 1e-6);
    CHECK_EQ(bughole_anim(BugholePhase::Open).name, std::string("close"));
    // Lager und Kulisse.
    CHECK_EQ(structure_anim(StructureAnims::OpenClose, UnitAnim::Idle, kAtCreate, kIntact).name, std::string("open"));
    c = structure_anim(StructureAnims::Still, UnitAnim::Special, kScripted, kIntact);
    CHECK_EQ(c.model_index, 0);
    CHECK_EQ(c.speed, 0.0f);
    // Regel zum Modellpfad.
    CHECK(model_anim_rule("Export/Pows/c1m1_bugcage.pow") == StructureAnims::Cage);
    CHECK(model_anim_rule("EXPORT/POWS/DynamicBughole.pdo") == StructureAnims::Bughole);
    CHECK(model_anim_rule("Export/Pows/mitargreddamaged.pow") == StructureAnims::PopTarget);
    CHECK(model_anim_rule("Export/Pows/ammo_drop.pow") == StructureAnims::OpenClose);
    CHECK(model_anim_rule("Export/Pows/Dropship.pow") == StructureAnims::None);
    // Verwundete und Figuren.
    CHECK_EQ(wounded_model(0x7a).path, std::string_view("Export/Pows/TCapMaMWounded.pow"));
    CHECK_EQ(wounded_model(0x78).path, std::string_view("Export/Pows/TMedicMaMWounded.pow"));
    CHECK_EQ(wounded_model(0x7b).path, std::string_view("Export/Pows/TCapFeMWounded.pow"));
    CHECK(figure_model(122).path.empty());
    CHECK(level_light("c1m2") && level_light("c1m2")->offset.z == -129.0f);
}

TEST("game: unit_anim Licht der Karte wie object_sample_rgb_4970c0 und color_approach_544dd0") {
    // Boden (109, 111, 101) mit Versatz von C1M2: Kanäle unter 0 werden 0.
    vec3 c = map_light_sample(0xff6d6f65u, {-28.0f, -34.0f, -129.0f});
    CHECK_EQ(c.x, 81.0f);
    CHECK_EQ(c.y, 77.0f);
    CHECK_EQ(c.z, 0.0f);
    c = map_light_sample(0xfff0f0f0u, {36.0f, 7.0f, -5.0f});
    CHECK_EQ(c.x, 255.0f);
    CHECK_EQ(c.y, 247.0f);
    // Ziel der Angleichung zur Mitte 120 gestaucht.
    const vec3 t = map_light_target(0xff787878u, {});
    CHECK_NEAR(t.x, 120.0f, 1e-4);
    CHECK_NEAR(map_light_target(0xffff0000u, {}).x, (255.0f - 120.0f) * 0.627451f + 120.0f, 1e-3);
    // Schritt höchstens 10 bezogen auf den größten Unterschied.
    vec3 a = map_light_approach({100.0f, 100.0f, 100.0f}, {140.0f, 120.0f, 100.0f}, 10.0f);
    CHECK_NEAR(a.x, 110.0f, 1e-4);
    CHECK_NEAR(a.y, 105.0f, 1e-4);
    CHECK_NEAR(a.z, 100.0f, 1e-4);
    a = map_light_approach({100.0f, 100.0f, 100.0f}, {105.0f, 95.0f, 100.0f}, 10.0f);
    CHECK_NEAR(a.x, 105.0f, 1e-6);
    CHECK_NEAR(a.y, 95.0f, 1e-6);
}
