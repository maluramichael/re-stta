// Tests für game/units/loadout (row_check_4b1050, row_slot_set_4b1180, table_row_for_object_4b0ff0, 0x4b0420,
// 0x4aeec0, 0x4b1560, Aufrüstungen 0x4b1750/0x4b17e0/0x4b1830) mit erfundenen Typen und den Exe-Tabellen.
#include "test.h"

#include "game/units/attr_table.h"
#include "game/units/loadout.h"
#include "game/units/loadout_table.h"
#include "game/units/soldier.h"

#include <array>

using namespace restta;
using namespace restta::game::units;

namespace {

// Erfundene Gegenstände je Tragepunktbit 0..3 (Typ 150 + Bit), dazu ein Spezialistengegenstand und ein
// nicht ausrüstbarer Gegenstand.
constexpr TypeId kBase = 122;
constexpr TypeId kSuit0 = 92, kSuit1 = 93, kSuit2 = 94, kSuitBad = 95;
constexpr TypeId kSpec = 116;
constexpr TypeId kItemBit[4] = {150, 151, 152, 153};
constexpr TypeId kSpecItem = 154;
constexpr TypeId kNoPlayerItem = 155;

struct World {
    AttrTable attr;
    LoadoutCatalog catalog;

    // Typ mit Rang 1 und Klasse 0.
    void add(TypeId id, uint32_t flags, uint32_t hardpoints) {
        AttrRecord& r = attr.rows[static_cast<size_t>(id)];
        r.id = id;
        r.flags = flags;
        r.grade_needed = 1;
        r.class_index = 0;
        attr.present[static_cast<size_t>(id)] = true;
        catalog.types[static_cast<size_t>(id)].hardpoints = hardpoints;
    }
    // Anzug der Klasse cls.
    void add_suit(TypeId id, int cls) {
        add(id, kFlagSuit, 15);
        attr.rows[static_cast<size_t>(id)].class_index = cls;
    }

    World() {
        add(kBase, kFlagTerran, 15);
        add(123, kFlagTerran, 15);
        add_suit(kSuit0, 0);
        add_suit(kSuit1, 1);
        add_suit(kSuit2, 2);
        add_suit(kSuitBad, 4);
        add(kSpec, kFlagSpecialist, 15);
        for (int b = 0; b < 4; ++b) add(kItemBit[b], kFlagPlayerItem | kFlagWeapon, 1u << b);
        add(kSpecItem, kFlagPlayerItem | kFlagWeapon | kFlagSpecialist, 1);
        add(kNoPlayerItem, kFlagWeapon, 1);
        add(kHarnessType, kFlagPlayerItem, 0);
        // Aufrüstbare Paare aus der Tabelle 0x56d318: Waffen 156/157 (Bit 0), Technik 204/205.
        add(156, kFlagPlayerItem | kFlagWeapon, 1);
        add(157, kFlagPlayerItem | kFlagWeapon, 1);
        add(204, kFlagPlayerItem, 0);
        add(205, kFlagPlayerItem, 0);
    }
    LoadoutContext ctx(int switch_3 = 0) const { return {attr, catalog, LoadoutRules{switch_3}}; }
};

Soldier soldier(int level = 10) {
    Soldier s;
    s.level = level;
    return s;
}

}  // namespace

TEST("game: Ausrüstung, alle sechs Tragfähigkeitszeilen wie 0x4b0ff0 und 0x4b1050") {
    const World w;
    const auto ctx = w.ctx();
    struct Case {
        const char* what;
        TypeId suit, spec;
        bool harness;
        CarryRowId row;
    };
    const Case cases[] = {
        {"ohne", kNoType, kNoType, false, CarryRowId::Plain},
        {"Kampfgeschirr", kNoType, kNoType, true, CarryRowId::Harness},
        {"Anzug Class 0", kSuit0, kNoType, false, CarryRowId::SuitClass0},
        {"Anzug Class 1", kSuit1, kNoType, true, CarryRowId::SuitClass1},  // Anzug vor Kampfgeschirr
        {"Anzug Class 2", kSuit2, kNoType, false, CarryRowId::SuitClass2},
        {"Spezialist", kSuit0, kSpec, true, CarryRowId::Specialist},  // Spezialist vor allem
    };
    for (const Case& c : cases) {
        Soldier s = soldier();
        s.suit = c.suit;
        s.specialist = c.spec;
        if (c.harness) s.equipment[kTech1] = kHarnessType;
        const CarryRow* row = carry_row_for(s, ctx);
        REQUIRE(row == &carry_row(c.row));
        for (int b = 0; b < 4; ++b) {
            const int32_t v = row->slots[static_cast<size_t>(b)];
            const EquipCheck want = v == 0               ? EquipCheck::NotApplicable
                                    : v > row->max_slots ? EquipCheck::TooMany
                                                         : EquipCheck::Ok;
            if (check_item(s, kItemBit[b], ctx) != want)
                test::fail(__FILE__, __LINE__, std::string(c.what) + ": Bit " + std::to_string(b));
        }
    }
}

TEST("game: Ausrüstung, Prüfregeln von row_check_4b1050") {
    World w;
    Soldier s = soldier(3);
    CHECK(check_item(s, kNoPlayerItem, w.ctx()) == EquipCheck::NotApplicable);  // (f & 9) != 9
    CHECK(check_item(s, kHarnessType, w.ctx()) == EquipCheck::NotApplicable);   // keine Waffe
    CHECK(check_item(s, 17, w.ctx()) == EquipCheck::NotApplicable);             // keine Attributzeile
    CHECK(check_item(s, kSpecItem, w.ctx()) == EquipCheck::NotApplicable);      // 0x10 ohne Spezialist
    s.specialist = kSpec;
    CHECK(check_item(s, kSpecItem, w.ctx()) == EquipCheck::Ok);
    s.specialist = kNoType;
    // Keine gemeinsamen Tragepunktbits.
    w.catalog.types[kBase].hardpoints = 2;
    CHECK(check_item(s, kItemBit[0], w.ctx()) == EquipCheck::NotApplicable);
    // Höchstes gemeinsames Bit entscheidet: Gegenstand mit Bits 0 und 2 an einem Soldaten mit Kampfgeschirr nimmt die
    // Spalte für Bit 2 (2 Plätze, Zeile 0x56d2a0), eingetragen in Platz 0 statt im angefragten Platz 1.
    w.catalog.types[kBase].hardpoints = 15;
    w.catalog.types[kItemBit[0]].hardpoints = 5;
    s.equipment[kTech0] = kHarnessType;
    Soldier t = s;
    CHECK(equip_item(t, {kItemBit[0], kWeapon1}, w.ctx()));
    CHECK_EQ(t.equipment[kWeapon0], kItemBit[0]);
    CHECK_EQ(t.equipment[kWeapon1], kNoType);  // Zeile [5] = 0
    w.catalog.types[kItemBit[0]].hardpoints = 1;
    // Stufe zu niedrig: 1 nur, wenn der Schalter 0 ist (jeder andere Wert gilt als "Stufe egal").
    w.attr.rows[kItemBit[0]].grade_needed = 5;
    CHECK(check_item(s, kItemBit[0], w.ctx(0)) == EquipCheck::LevelTooLow);
    CHECK(check_item(s, kItemBit[0], w.ctx(1)) == EquipCheck::Ok);
    CHECK(check_item(s, kItemBit[0], w.ctx(2)) == EquipCheck::Ok);
    s.level = 5;
    CHECK(check_item(s, kItemBit[0], w.ctx(0)) == EquipCheck::Ok);
    Soldier low = soldier(3);
    CHECK(!equip_item(low, {kItemBit[0], kWeapon0}, w.ctx()));  // nur bei Prüfung 0
    CHECK_EQ(low.equipment[kWeapon0], kNoType);
    // ABWEICHUNG: Anzug mit Class 4 hat keine Zeile.
    Soldier bad = soldier();
    bad.suit = kSuitBad;
    CHECK(carry_row_for(bad, w.ctx()) == nullptr);
    CHECK(check_item(bad, kItemBit[0], w.ctx()) == EquipCheck::NotApplicable);
}

TEST("game: Ausrüstung, TooMany kommt mit den Tabellen der Exe nie vor") {
    // Befund: In allen sechs Zeilen 0x56d288..0x56d317 ist kein Platzwert größer als die Höchstzahl [0];
    // row_check_4b1050 liefert 2 darum mit den Daten des Originals nie.
    for (const CarryRow& r : carry_rows())
        for (const int32_t v : r.slots) CHECK(v <= r.max_slots);
}

TEST("game: Ausrüstung eintragen wie row_slot_set_4b1180") {
    const World w;
    const auto ctx = w.ctx();
    // Zeilenwert 2 mit Zeile [5] = 1 (Anzug Class 0, Bit 3): beide Waffenplätze gleich.
    Soldier a = soldier();
    a.suit = kSuit0;
    CHECK(equip_item(a, {kItemBit[3], kWeapon1}, ctx));
    CHECK_EQ(a.equipment[kWeapon0], kItemBit[3]);
    CHECK_EQ(a.equipment[kWeapon1], kItemBit[3]);
    // Zeilenwert 2 mit Zeile [5] = 0 (Kampfgeschirr, Bit 2): Waffe 1 wird leer.
    Soldier b = soldier();
    b.equipment[kTech0] = kHarnessType;
    b.equipment[kWeapon1] = kItemBit[0];
    CHECK(equip_item(b, {kItemBit[2], kWeapon1}, ctx));
    CHECK_EQ(b.equipment[kWeapon0], kItemBit[2]);
    CHECK_EQ(b.equipment[kWeapon1], kNoType);
    // Zeilenwert 1, während Waffe 0 zwei Plätze belegt: erst beide Plätze leeren (0x4b1100, 0x4b1160).
    CHECK(equip_item(b, {kItemBit[0], kWeapon1}, ctx));
    CHECK_EQ(b.equipment[kWeapon0], kNoType);
    CHECK_EQ(b.equipment[kWeapon1], kItemBit[0]);
    // Zeilenwert 1, Waffe 0 belegt einen Platz: nur der Zielplatz ändert sich.
    CHECK(equip_item(b, {kItemBit[0], kWeapon0}, ctx));
    CHECK_EQ(b.equipment[kWeapon0], kItemBit[0]);
    CHECK_EQ(b.equipment[kWeapon1], kItemBit[0]);
    // Spezialist: Plätze 2 und 3 lassen sich direkt setzen.
    Soldier c = soldier();
    c.specialist = kSpec;
    CHECK(equip_item(c, {kItemBit[2], kTech0}, ctx));
    CHECK_EQ(c.equipment[kTech0], kItemBit[2]);
    CHECK(!equip_item(c, {kItemBit[2], 4}, ctx));  // ABWEICHUNG: Platz außerhalb 0..3
}

TEST("game: Ausrüstung, Vorgaben aus dem Katalog wie 0x4b0420 und 0x4b0490") {
    World w;
    w.catalog.types[kBase].default_weapons = {kItemBit[0], kItemBit[3]};
    w.catalog.types[kBase].default_tech = {204, kHarnessType};
    Soldier s = soldier();
    s.equipment = {kItemBit[2], kItemBit[2], kNoType, kNoType};
    apply_defaults(s, w.ctx());
    // ORIGINAL: Platz 1 bekommt Vorgabewaffe 0, nicht Vorgabewaffe 1.
    CHECK_EQ(s.equipment[kWeapon0], kItemBit[0]);
    CHECK_EQ(s.equipment[kWeapon1], kItemBit[0]);
    CHECK_EQ(s.equipment[kTech0], TypeId{204});
    CHECK_EQ(s.equipment[kTech1], kHarnessType);
    // Ohne Vorgabewaffe 1 bleibt Platz 1 leer.
    w.catalog.types[kBase].default_weapons = {kItemBit[0], kNoType};
    apply_defaults(s, w.ctx());
    CHECK_EQ(s.equipment[kWeapon1], kNoType);
}

TEST("game: Typ zuweisen wie unit_slot_assign_4aeec0") {
    const World w;
    Soldier s = soldier();
    CHECK_EQ(assign_type(s, {kSuit1, Sex::Male, nullptr}, w.ctx()), kBase);
    CHECK_EQ(s.suit, kSuit1);
    CHECK_EQ(s.base, kBase);
    CHECK_EQ(assign_type(s, {kSpec, Sex::Male, nullptr}, w.ctx()), kSuit1);
    CHECK_EQ(s.specialist, kSpec);
    CHECK_EQ(s.suit, kSuit1);  // Spezialist lässt den Anzug stehen
    CHECK_EQ(assign_type(s, {kSuit0, Sex::Male, nullptr}, w.ctx()), kSpec);
    CHECK_EQ(s.specialist, kNoType);
    CHECK_EQ(s.suit, kSuit0);
    assign_type(s, {123, Sex::Male, nullptr}, w.ctx());
    CHECK_EQ(s.suit, kNoType);
    CHECK_EQ(s.base, TypeId{123});
    // Ohne Grundtyp: 123 bei weiblichem Gesicht, sonst 122.
    Soldier f = soldier();
    f.base = kNoType;
    assign_type(f, {kSuit0, Sex::Female, nullptr}, w.ctx());
    CHECK_EQ(f.base, TypeId{123});
    Soldier m = soldier();
    m.base = kNoType;
    assign_type(m, {kSpec, Sex::Male, nullptr}, w.ctx());
    CHECK_EQ(m.base, TypeId{122});
    // Flags werden dabei gelöscht (slots88_revalidate_4b1560).
    m.flags = 0x21a;
    assign_type(m, {kSpec, Sex::Male, nullptr}, w.ctx());
    CHECK_EQ(m.flags, 0u);
}

TEST("game: Aufrüstungen, alle 14 Paare wie 0x4b1750, 0x4b17e0, 0x4b1830") {
    for (const UpgradeEntry& e : upgrade_table()) {
        PlatoonUpgrades p;
        CHECK(!upgrade_unlocked(p, e.base));
        CHECK(!upgrade_unlocked(p, e.upgraded));
        CHECK(is_current_variant(p, e.base));
        CHECK(!is_current_variant(p, e.upgraded));
        p.unlocked[static_cast<size_t>(e.base)] = true;
        CHECK(upgrade_unlocked(p, e.upgraded));  // Merker des Grundtyps
        CHECK(!is_current_variant(p, e.base));
        CHECK(is_current_variant(p, e.upgraded));
        p.points = e.cost - 1;
        CHECK(!upgrade_affordable(p, e.base, {}));
        p.points = e.cost;
        CHECK(upgrade_affordable(p, e.base, {}));
        CHECK(!upgrade_affordable(p, e.upgraded, {}));  // nur über den Grundtyp
        p.points = 0;
        CHECK(upgrade_affordable(p, e.base, LoadoutRules{1}));
        CHECK(!upgrade_affordable(p, e.base, LoadoutRules{2}));  // nur der Wert 1 gibt frei
    }
    PlatoonUpgrades p;
    CHECK(!is_current_variant(p, 122));
    p.unlocked[122] = true;
    CHECK(upgrade_unlocked(p, 122));  // ABWEICHUNG: ohne Eintrag der eigene Merker
}

TEST("game: Ausrüstung nach Aufrüstungen prüfen wie slots88_revalidate_4b1560") {
    World w;
    PlatoonUpgrades p;
    Soldier s = soldier();
    s.equipment = {156, kNoType, 204, kNoType};
    CHECK(revalidate_equipment(s, &p, w.ctx()));
    CHECK_EQ(s.equipment[kWeapon0], TypeId{156});
    p.unlocked[156] = true;
    p.unlocked[204] = true;
    CHECK(revalidate_equipment(s, &p, w.ctx()));
    CHECK_EQ(s.equipment[kWeapon0], TypeId{157});
    CHECK_EQ(s.equipment[kTech0], TypeId{205});
    // Ohne Platoon nichts außer den Flags.
    Soldier t = soldier();
    t.equipment = {156, kNoType, 204, kNoType};
    t.flags = 0x10;
    CHECK(revalidate_equipment(t, nullptr, w.ctx()));
    CHECK_EQ(t.flags, 0u);
    CHECK_EQ(t.equipment[kWeapon0], TypeId{156});
    // Tot ohne Flag 8: verwerfen; mit Flag 8: behalten.
    t.flags = kSoldierDead;
    CHECK(!revalidate_equipment(t, &p, w.ctx()));
    CHECK_EQ(t.flags, 0u);
    CHECK_EQ(t.equipment[kWeapon0], TypeId{156});
    t.flags = kSoldierDead | kSoldierFlag8;
    CHECK(revalidate_equipment(t, &p, w.ctx()));
    // Lehnt die Prüfung den aufgerüsteten Typ ab, bleibt der Grundtyp.
    w.attr.rows[157].grade_needed = 40;
    Soldier u = soldier(3);
    u.equipment = {156, kNoType, kNoType, kNoType};
    CHECK(revalidate_equipment(u, &p, w.ctx()));
    CHECK_EQ(u.equipment[kWeapon0], TypeId{156});
}

TEST("game: höchstes Bit wie 0x49b7b0") {
    CHECK_EQ(highest_bit(0), -1);
    CHECK_EQ(highest_bit(1), 0);
    CHECK_EQ(highest_bit(12), 3);
    CHECK_EQ(highest_bit(0x80000000u), 31);
}
