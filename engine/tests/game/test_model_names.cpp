// Tests für game/units/model_names.h: Pfadformate 0x56b980 und 0x56b960, Tragepunktnamen 0x56b61c, Endung wie
// spw_object_file_load_5344a0, die belegten Nutzer und ein Datentest: jeder erzeugte Name liegt in export/pows.
#include "test.h"

#include "core/files.h"
#include "game/units/attr_table.h"
#include "game/units/model_names.h"
#include "game/units/type_catalog.h"

#include <string>
#include <vector>

using namespace restta;
using namespace restta::game::units;

namespace {

constexpr uint32_t kFlagFemale = 0x2;  // Attributsatz +0x94 Bit 1: weiblich (0x523f00, Klassenfunktionen)
// Geschlecht für anims und setup_model_path.
constexpr bool kFemale = true;
constexpr bool kMale = false;

const TypeEntry& type(int i) {
    return type_table()[static_cast<size_t>(i)];
}

std::string anims(int t, bool female) {
    const auto r = anims_rule(static_cast<TypeId>(t), type(t).class_id);
    return r ? anims_model_path(*r, type_table(), female) : std::string();
}

}  // namespace

TEST("game: Modellnamen, Tragepunktname zum höchsten Bit wie 0x49b7d0") {
    CHECK(hardpoint_name(0).empty());  // ABWEICHUNG: Original liest 0x56b618
    CHECK_EQ(hardpoint_name(1), std::string_view("h1"));
    CHECK_EQ(hardpoint_name(2), std::string_view("h2"));
    CHECK_EQ(hardpoint_name(3), std::string_view("h2"));
    CHECK_EQ(hardpoint_name(4), std::string_view("h3"));
    CHECK_EQ(hardpoint_name(7), std::string_view("h3"));
    CHECK_EQ(hardpoint_name(8), std::string_view("h4"));
    CHECK_EQ(hardpoint_name(0xc), std::string_view("h4"));
    CHECK(hardpoint_name(0x10).empty());  // ABWEICHUNG: Original liest hinter der Tabelle
    CHECK(hardpoint_name(0x80000000u).empty());
}

TEST("game: Modellnamen, Formate 0x56b980 und 0x56b960, Endung pdo") {
    CHECK_EQ(unit_model_path("tcap", kSexMale, kSuffixSetup), std::string("Export/POWs/tcapmahsetup.pow"));
    CHECK_EQ(unit_model_path("tengin", kNoPart, kSuffixEngineerAnims), std::string("Export/POWs/tengineermanims.pow"));
    CHECK_EQ(weapon_model_path("wlr", 1, 0, {kWeaponHires, kNoPart}), std::string("Export/POWs/h1_wlr1h.pow"));
    CHECK_EQ(weapon_model_path("wcc", 8, 1, {kWeaponMission, kHandLeft}), std::string("Export/POWs/h4_wcc2mL.pow"));
    CHECK_EQ(weapon_model_path("wcc", 8, 1, {kWeaponMission, kHandRight}), std::string("Export/POWs/h4_wcc2mR.pow"));
    CHECK_EQ(weapon_model_path("wm", 0xa, 0, {kWeaponHires, kNoPart}), std::string("Export/POWs/h4_wm1h.pow"));
    CHECK(weapon_model_path("wlr", 0, 0, {kWeaponHires, kNoPart}).empty());
    CHECK_EQ(weapon_model_path("x", 1, -1, {"h", ""}), std::string("Export/POWs/h1_x0h.pow"));

    CHECK_EQ(model_file_path("Export/POWs/tcapmahsetup.pow"), std::string("Export/POWs/tcapmahsetup.pdo"));
    CHECK_EQ(model_file_path("Export/POWs/a.b.pow"), std::string("Export/POWs/a.b.pdo"));  // letzter Punkt
    CHECK_EQ(model_file_path("dir.x/name"), std::string("dir.x/name.pdo"));  // Punkt im Ordner ist keine Endung
    CHECK_EQ(model_file_path("dir\\name.pow"), std::string("dir\\name.pdo"));
    CHECK_EQ(model_file_path("name"), std::string("name.pdo"));
    CHECK_EQ(model_key("Export/POWs/tcapmahsetup.pow"), std::string_view("tcapmahsetup"));
    CHECK_EQ(model_key("a\\b.c.pow"), std::string_view("b.c"));
    CHECK_EQ(model_key("plain"), std::string_view("plain"));
}

TEST("game: Modellnamen, Ausrüstungsbildschirm und Einsatz wie 0x523f00 und 0x42d7d0") {
    // 122 (tcap, Bits 7) mit 156 (wcc, Bits 0xc): gemeinsam 4, ein Modell h3.
    CHECK_EQ(setup_model_path(type(122), kMale), std::string("Export/POWs/tcapmahsetup.pow"));
    CHECK_EQ(setup_model_path(type(123), kFemale), std::string("Export/POWs/tcapfehsetup.pow"));
    CHECK(setup_model_path(type(118), kMale).empty());  // Funker ohne Modellkürzel
    CHECK_EQ(common_mount_bits(type(122), type(156)), 4u);
    const auto one = setup_weapon_paths(type(122), type(156), 0);
    REQUIRE(one.size() == 1);
    CHECK_EQ(one[0], std::string("Export/POWs/h3_wcc1h.pow"));
    // 92 (Kommandoanzug Stufe 0, Bits 8) mit 176 (Plasmakanone, Bits 8): links und rechts.
    const auto two = setup_weapon_paths(type(92), type(176), 1);
    REQUIRE(two.size() == 2);
    CHECK_EQ(two[0], std::string("Export/POWs/h4_wpc2hL.pow"));
    CHECK_EQ(two[1], std::string("Export/POWs/h4_wpc2hR.pow"));
    CHECK(setup_weapon_paths(type(92), type(167), 0).empty());  // Bits 8 und 1: nichts gemeinsam
    CHECK_EQ(mission_weapon_path(type(122), type(167), 0, WeaponHand::Single), std::string("Export/POWs/h1_wlr1m.pow"));
    CHECK_EQ(mission_weapon_path(type(92), type(176), 0, WeaponHand::Left), std::string("Export/POWs/h4_wpc1mL.pow"));
    CHECK_EQ(mission_weapon_path(type(92), type(176), 0, WeaponHand::Right), std::string("Export/POWs/h4_wpc1mR.pow"));
    CHECK(mission_weapon_path(type(92), type(167), 0, WeaponHand::Single).empty());  // ABWEICHUNG: kein Absturz
}

TEST("game: Modellnamen, Animationsmodelle der Klassenfunktionen") {
    CHECK_EQ(anims(122, kMale), std::string("Export/POWs/tcapmamanims.pow"));
    CHECK_EQ(anims(123, kFemale), std::string("Export/POWs/tcapfemanims.pow"));
    CHECK_EQ(anims(92, kMale), std::string("Export/POWs/tcom1manims.pow"));  // Anzugstufe 0/1 ohne Geschlecht
    CHECK_EQ(anims(93, kFemale), std::string("Export/POWs/tcom1manims.pow"));
    CHECK_EQ(anims(97, kFemale), std::string("Export/POWs/tcom3femanims.pow"));
    CHECK_EQ(anims(116, kMale), std::string("Export/POWs/tengineermanims.pow"));
    CHECK_EQ(anims(134, kMale), std::string("Export/POWs/tensigndesilanims.pow"));
    CHECK_EQ(anims(136, kFemale), std::string("Export/POWs/tzombieafeanims.pow"));
    CHECK_EQ(anims(142, kMale), std::string("Export/POWs/tchild1manims.pow"));
    // ORIGINAL: Zivilist 3 weiblich (115) nimmt trotzdem "ma" (entry_e5_message_40a2b0, Fall 1).
    CHECK_EQ(anims(115, kFemale), std::string("Export/POWs/tcivil3mamanims.pow"));
    // Typen ohne eigenen Fall nehmen den Ersatztyp der Klasse mit "ma": Funker 118 (Klasse 200, ohne Kürzel) wie 122,
    // Oberst Cheng 132 (Klasse 205) wie 126.
    const auto r118 = anims_rule(118, type(118).class_id);
    REQUIRE(r118.has_value());
    CHECK_EQ(r118->model_type, TypeId{122});
    CHECK(r118->sex == SexPart::Male);
    CHECK_EQ(anims(118, kFemale), std::string("Export/POWs/tcapmamanims.pow"));
    CHECK_EQ(anims(132, kMale), std::string("Export/POWs/tpsykermamanims.pow"));
    // Klassen ohne Modell aus dem Katalog.
    CHECK(!anims_rule(13, type(13).class_id));    // Bug
    CHECK(!anims_rule(156, type(156).class_id));  // Waffe
    CHECK(!anims_rule(0, 0));
    CHECK(anims_model_path(AnimsRule{kNoType, SexPart::None, kSuffixAnims}, type_table(), kMale).empty());
}

namespace {

// Zählt die geprüften Namen; jeder muss als .pdo in fs liegen.
struct FileCheck {
    const files::FileSystem* fs = nullptr;
    int checked = 0;
    void expect(const std::string& pow) {
        REQUIRE(!pow.empty());
        const std::string pdo = model_file_path(pow);
        if (!fs->exists(pdo)) test::fail(__FILE__, __LINE__, "fehlt: " + pdo);
        ++checked;
    }
};

// Soldaten im Ausrüstungsbildschirm: wirksamer Typ ist Grundtyp (116, 117, 122, 123), Anzug (Flag 4) oder
// Spezialist (Flag 0x10 ohne Waffenflag 8; bei Waffen heißt 0x10 "nur für Spezialisten").
std::vector<int> setup_soldiers(const AttrTable& attr) {
    const auto t = type_table();
    std::vector<int> soldiers;
    for (int i = 0; i < kTypeCount; ++i) {
        const uint32_t f = attr[static_cast<TypeId>(i)].flags;
        const bool base = i == 116 || i == 117 || i == 122 || i == 123;
        if ((f & kFlagWeapon) == 0 && (base || (f & (kFlagSuit | kFlagSpecialist)) != 0) &&
            !t[static_cast<size_t>(i)].model.empty())
            soldiers.push_back(i);
    }
    return soldiers;
}

// Ausrüstbare Waffen: (Flags & 9) == 9 (row_check_4b1050) mit Modellkürzel.
std::vector<int> setup_weapons(const AttrTable& attr) {
    const auto t = type_table();
    std::vector<int> weapons;
    for (int i = 0; i < kTypeCount; ++i)
        if ((attr[static_cast<TypeId>(i)].flags & 9u) == 9u && !t[static_cast<size_t>(i)].model.empty())
            weapons.push_back(i);
    return weapons;
}

// Modelle der Waffe we in der Hand von ue: Ausrüstungsbildschirm und Einsatz.
void expect_weapon_files(FileCheck& fc, const TypeEntry& ue, const TypeEntry& we, int32_t rank) {
    for (const std::string& p : setup_weapon_paths(ue, we, rank)) fc.expect(p);
    // Gemeinsame Bits 8 lädt der Einsatz als Paar (Art 1/2, unten); einen Namen ohne Hand gibt es dafür nicht.
    const uint32_t common = common_mount_bits(ue, we);
    if (common != 0 && common != 8) fc.expect(mission_weapon_path(ue, we, rank, WeaponHand::Single));
    if ((we.mount_bits & 8u) != 0) {
        fc.expect(mission_weapon_path(ue, we, rank, WeaponHand::Left));
        fc.expect(mission_weapon_path(ue, we, rank, WeaponHand::Right));
    }
}

}  // namespace

TEST("game: Modellnamen, jeder erzeugte Name liegt in export/pows") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    const auto attr = load_db_attr(fs);
    REQUIRE(attr.ok());
    const auto t = type_table();
    auto female = [&](int i) { return ((*attr)[static_cast<TypeId>(i)].flags & kFlagFemale) != 0; };
    FileCheck fc{&fs};
    const std::vector<int> soldiers = setup_soldiers(*attr);
    CHECK_EQ(soldiers.size(), static_cast<size_t>(28));
    const std::vector<int> weapons = setup_weapons(*attr);
    CHECK(weapons.size() >= 20);
    for (const int u : soldiers) {
        const TypeEntry& ue = t[static_cast<size_t>(u)];
        fc.expect(setup_model_path(ue, female(u)));
        for (const int w : weapons)
            expect_weapon_files(fc, ue, t[static_cast<size_t>(w)], (*attr)[static_cast<TypeId>(w)].rank);
    }
    // Animationsmodelle aller Typen mit Regel.
    int with_rule = 0;
    for (int i = 0; i < kTypeCount; ++i) {
        const auto r = anims_rule(static_cast<TypeId>(i), t[static_cast<size_t>(i)].class_id);
        if (!r) continue;
        ++with_rule;
        fc.expect(anims_model_path(*r, t, female(r->model_type)));
    }
    CHECK_EQ(with_rule, 51);  // Klassen 200 bis 205, 213, 229: Typen 92 bis 128, 132 bis 142, 211 bis 213
    CHECK(fc.checked > 100);
}
