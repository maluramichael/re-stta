// Tests für ui/ingame/strike_slots.h und die Leiste des HUD (Paket w10-hud): Plätze des Zugs (auch mit Lücken wie nach
// dem Laden), geweckte und angeschlossene Einheiten, neu im Team angelegte, Spezialisten, Nachrücken, Gefallene,
// Typsymbol ohne Gesicht; mit RESTTA_DATA die Symbole der Namensfiguren und die Spezialistentabelle gegen die Exe.
#include "test.h"

#include "exe_image.h"

#include "assets/b2d.h"
#include "core/files.h"
#include "game/events.h"
#include "game/units/equipment_rules.h"
#include "game/units/type_catalog.h"
#include "game/units/unit.h"
#include "mission/commands.h"
#include "mission/script.h"
#include "ui/canvas.h"
#include "ui/ingame/hud.h"
#include "ui/ingame/hud_table.h"
#include "ui/ingame/strike_slots.h"

#include <algorithm>
#include <string>
#include <vector>

namespace restta {
namespace {

namespace units = game::units;
namespace ingame = ui::ingame;

constexpr units::TypeId kTrooper = 122;
constexpr units::TypeId kMedic = 120;
constexpr units::TypeId kOwen = 213;

units::Unit soldier(units::TypeId type, uint32_t flags, int platoon_slot = -1) {
    units::Unit u;
    u.kind = units::UnitKind::Soldier;
    u.side = units::Side::Human;
    u.type = type;
    u.flags = flags;
    u.platoon_slot = platoon_slot;
    u.health = u.max_health = 10.0f;
    return u;
}

// Strike-Team aus dem Zug auf den Plätzen places (0..20, in der Einheit als .plt-Platz 36..56 wie mission/units).
std::vector<units::UnitId> platoon(units::UnitList& list, std::initializer_list<int> places) {
    std::vector<units::UnitId> ids;
    for (const int p : places) ids.push_back(list.add(soldier(kTrooper, units::UnitStrikeTeam, 36 + p)));
    return ids;
}

void join(units::UnitList& list, units::UnitId id) {
    units::Unit* u = list.find(id);
    u->flags &= ~static_cast<uint32_t>(units::UnitAsleep);
    u->flags |= units::UnitStrikeTeam;
}

struct Ranks {
    std::vector<std::pair<units::UnitId, ingame::StrikeSlots::Standing>> of;
    void set(units::UnitId id, const ingame::StrikeSlots::Standing& standing) { of.push_back({id, standing}); }
    ingame::StrikeSlots::StandingSource source() {
        return [this](const units::Unit& u) {
            for (const auto& [id, s] : of)
                if (id == u.id) return s;
            return ingame::StrikeSlots::Standing{0, 0, 0, 0.0f};
        };
    }
};

bool has_line(const std::vector<std::string>& lines, std::string_view part) {
    return std::any_of(lines.begin(), lines.end(),
                       [&](const std::string& l) { return l.find(part) != std::string::npos; });
}

class NoText final : public ui::TextRenderer {
public:
    int width(ui::FontId, std::string_view) const override { return 0; }
    int line_height(ui::FontId) const override { return 0; }
    std::vector<std::string_view> wrap(ui::FontId, std::string_view, float) const override { return {}; }
    // NOLINTNEXTLINE(readability-function-size): Signatur der Schnittstelle ui::TextRenderer
    float draw(ui::Canvas&, std::string_view, float, float, const ui::TextStyle&) const override { return 0; }
    float draw_block(ui::Canvas&, std::string_view, const ui::RectF&, const ui::TextStyle&) const override { return 0; }
};

constexpr std::string_view kHudB2d =
    "; Blue Tongue 2D file\r\n"
    "[T0]\r\nF=\".\\a.ppm\"\r\nUId=1\r\n"
    "[F0]\r\nD=\"StrikeTeam\" 321 138\r\n"
    "PB0=\"slot_1\" \"my_button\" 0 54 12 32 32\r\n"
    "PB1=\"slot_2\" \"my_button\" 0 97 12 32 32\r\n"
    "PB2=\"slot_13\" \"my_button\" 0 54 92 32 32\r\n"
    "[F1]\r\nD=\"Command\" 89 332\r\n"
    "[F2]\r\nD=\"UnitInfo\" 155 156\r\n"
    "B0=\"bg\" 1 0 5 12 150 144 0 0 0.0 0.0 0.5 0.5\r\n"
    "[F3]\r\nD=\"formation_panel\" 61 123\r\n"
    "[F4]\r\nD=\"my_button\" 32 96\r\n"
    "B0=\"n\" 1 100 0 0 32 32 0 0 0.5 0.2 0.125 0.125\r\n";

// UnitTypeIcons mit einem Bild je Typname (u0 0.25 kennzeichnet den Soldaten).
std::string common_with_icon(std::string_view type_name) {
    return "; Blue Tongue 2D file\r\n[T0]\r\nF=\".\\icons.ppm\"\r\nUId=3\r\n[F0]\r\nD=\"UnitTypeIcons\" 256 256\r\n"
           "B0=\"" +
           std::string(type_name) + "\" 3 0 0 0 32 32 0 0 0.25 0.5 0.125 0.125\r\n";
}

constexpr ui::TextureId kSheet = 7;
constexpr ui::TextureId kGrey = 9;

ui::TextureLookup textures() {
    return [](std::string_view p) { return p == ingame::kGreyoutSpritePath ? kGrey : kSheet; };
}

struct Built {
    assets::B2dDocument doc, common;
    ingame::Hud hud;
    explicit Built(int w = 640, int h = 480) {
        auto d = assets::parse_b2d(kHudB2d);
        REQUIRE(d.ok());
        doc = d.take();
        doc.path = "hud/hud.b2d";
        const std::string c = common_with_icon(units::type_table()[kTrooper].name);
        auto cd = assets::parse_b2d(c);
        REQUIRE(cd.ok());
        common = cd.take();
        common.path = "common/common.b2d";
        REQUIRE(hud.build({doc, nullptr, &common}, textures(), w, h));
    }
};

}  // namespace

TEST("ui: ingame Plätze folgen dem Zug, Lücken bleiben (auch nach dem Laden eines Spielstands)") {
    units::UnitList list;
    const auto ids = platoon(list, {0, 1, 6, 13, 18});
    ingame::StrikeSlots slots;
    slots.update(list);
    CHECK_EQ(slots.present(0), ids[0]);
    CHECK_EQ(slots.present(1), ids[1]);
    CHECK_EQ(slots.present(6), ids[2]);
    CHECK_EQ(slots.present(13), ids[3]);
    CHECK_EQ(slots.present(18), ids[4]);
    CHECK_EQ(slots.present(2), units::kNoUnit);
    CHECK(!slots.joined(0));
    CHECK_EQ(slots.homeless(), 0);
    CHECK_EQ(slots.place_of(ids[3]), 13);
}

TEST("ui: ingame Plätze für Geweckte: erster freier Platz wie unit_slot_assign_4f1fa0, Spezialisten rechts") {
    units::UnitList list;
    platoon(list, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11});
    const units::UnitId first = list.add(soldier(kTrooper, units::UnitAsleep));
    const units::UnitId second = list.add(soldier(kTrooper, units::UnitAsleep));
    const units::UnitId medic = list.add(soldier(kMedic, units::UnitAsleep));
    ingame::StrikeSlots slots;
    slots.update(list);
    CHECK_EQ(slots.place_of(first), -1);

    join(list, second);  // wer zuerst geweckt wird, sitzt vorn
    slots.update(list);
    CHECK_EQ(slots.place_of(second), 12);  // Reihenanfang, wie bei 4f1fa0 erlaubt
    CHECK(slots.joined(12));
    join(list, first);
    join(list, medic);
    slots.update(list);
    CHECK_EQ(slots.place_of(first), 13);
    CHECK_EQ(slots.place_of(second), 12);
    CHECK_EQ(slots.place_of(medic), 18);
    // Weitere Ticks ändern nichts.
    slots.update(list);
    CHECK_EQ(slots.place_of(first), 13);
    CHECK_EQ(slots.homeless(), 0);
}

TEST("ui: ingame Plätze für neu im Team Angelegte lassen die Reihenanfänge frei (fn_4f2740, Owen)") {
    units::UnitList list;
    platoon(list, {0, 1, 2, 3, 4, 5});
    ingame::StrikeSlots slots;
    slots.update(list);
    // Colonel Owen erscheint gleich mit dem Flag: Platz 7 statt des Reihenanfangs 6.
    const units::UnitId owen = list.add(soldier(kOwen, units::UnitStrikeTeam));
    slots.update(list);
    CHECK_EQ(slots.place_of(owen), 7);
    CHECK(slots.joined(7));
}

TEST("ui: ingame Plätze rücken nach: der ranghöchste Soldat des Zugs steht vorn in Reihe 2 und 3") {
    units::UnitList list;
    const auto ids = platoon(list, {0, 7, 8});
    Ranks ranks;
    ranks.set(ids[1], {2, 900});  // der Rang geht vor der Erfahrung
    ranks.set(ids[2], {5});
    const units::UnitId wounded = list.add(soldier(kTrooper, units::UnitAsleep));
    ingame::StrikeSlots slots;
    slots.update(list, ranks.source());
    CHECK_EQ(slots.place_of(ids[1]), 7);
    join(list, wounded);
    slots.update(list, ranks.source());
    // Angeschlossen auf Platz 1; Reihe 2: der Rang 5 tauscht an den Anfang (Platz 6), Reihe 1 bleibt.
    CHECK_EQ(slots.place_of(wounded), 1);
    CHECK_EQ(slots.place_of(ids[2]), 6);
    CHECK_EQ(slots.place_of(ids[1]), 7);
    CHECK_EQ(slots.place_of(ids[0]), 0);
}

TEST("ui: ingame Plätze rücken nach: Lebende vor Gefallenen, dann Erfahrung, Abschüsse, Gesundheitswert") {
    units::UnitList list;
    const auto ids = platoon(list, {6, 7, 8, 9, 12, 13});
    Ranks ranks;
    ranks.set(ids[0], {8});  // ranghöchster, aber gefallen
    ranks.set(ids[1], {1, 10, 3});
    ranks.set(ids[2], {1, 20, 1});  // mehr Erfahrung
    ranks.set(ids[3], {1, 20, 2});  // bei gleicher Erfahrung mehr Abschüsse
    ranks.set(ids[4], {2, 5, 5, 40.0f});
    ranks.set(ids[5], {2, 5, 5, 55.0f});  // nur der Gesundheitswert höher
    const units::UnitId wounded = list.add(soldier(kTrooper, units::UnitAsleep));
    ingame::StrikeSlots slots;
    slots.update(list, ranks.source());
    list.find(ids[0])->flags |= units::UnitDead;
    join(list, wounded);
    slots.update(list, ranks.source());
    CHECK_EQ(slots.place_of(ids[3]), 6);
    CHECK_EQ(slots.place_of(ids[0]), 9);  // getauscht mit dem bisherigen Platz des Besten
    CHECK_EQ(slots.place_of(ids[5]), 12);
    CHECK_EQ(slots.place_of(ids[4]), 13);
    CHECK_EQ(slots.fallen(9), ids[0]);
}

TEST("ui: ingame Plätze: Gefallene behalten ihren Platz, Versteckte fehlen, entfernte geben frei") {
    units::UnitList list;
    const auto ids = platoon(list, {0, 1, 2});
    ingame::StrikeSlots slots;
    slots.update(list);
    list.find(ids[1])->flags |= units::UnitDead;
    list.find(ids[2])->flags |= units::UnitHidden;
    const units::UnitId late = list.add(soldier(kTrooper, 0));
    slots.update(list);
    CHECK_EQ(slots.present(1), units::kNoUnit);
    CHECK_EQ(slots.fallen(1), ids[1]);
    CHECK_EQ(slots.present(2), units::kNoUnit);
    CHECK_EQ(slots.holder(2), ids[2]);
    join(list, late);
    slots.update(list);
    CHECK_EQ(slots.place_of(late), 3);  // nicht auf die Plätze der Gefallenen und Versteckten

    // Abgegeben (C2M3) und zurück: derselbe Platz.
    list.find(late)->flags &= ~static_cast<uint32_t>(units::UnitStrikeTeam);
    slots.update(list);
    CHECK_EQ(slots.present(3), units::kNoUnit);
    CHECK_EQ(slots.holder(3), late);
    join(list, late);
    slots.update(list);
    CHECK_EQ(slots.present(3), late);

    list.remove(late);
    slots.update(list);
    CHECK_EQ(slots.holder(3), units::kNoUnit);
}

TEST("ui: ingame Plätze: ohne freien Platz bleibt die Einheit ohne Platz (kein Absturz)") {
    units::UnitList list;
    platoon(list, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17});
    const units::UnitId extra = list.add(soldier(kTrooper, units::UnitStrikeTeam));
    ingame::StrikeSlots slots;
    slots.update(list);
    slots.update(list);
    CHECK_EQ(slots.place_of(extra), -1);
    CHECK_EQ(slots.homeless(), 1);
}

TEST("ui: ingame HUD Leiste eines Mod-Zugs: 24 Soldaten und 4 Spezialisten haben Plätze, group_4 den vierten Trupp") {
    game_data::PlatoonLayout layout;
    layout.troopers = 24;
    layout.specialists = 4;
    layout.squads = 4;
    units::UnitList list;
    std::vector<units::UnitId> ids;
    for (const int slot : layout.strike_slots())
        ids.push_back(
            list.add(soldier(game_data::is_specialist_slot(slot) ? kMedic : kTrooper, units::UnitStrikeTeam, slot)));
    REQUIRE(ids.size() == 28);

    constexpr std::string_view kRows =
        "PB3=\"slot_19\" \"my_button\" 0 280 12 32 32\r\n"
        "PB4=\"slot_21\" \"my_button\" 0 280 91 32 32\r\n"
        "PB5=\"group_3\" \"group_button\" 0 87 100 9 18\r\n"
        "[F1]";
    std::string b2d(kHudB2d);
    b2d.replace(b2d.find("[F1]"), 4, kRows);
    auto doc = assets::parse_b2d(b2d);
    REQUIRE(doc.ok());
    doc->path = "hud/hud.b2d";
    ingame::Hud hud;
    hud.set_layout(layout);
    REQUIRE(hud.build({*doc}, textures(), 640, 480));
    hud.update(list, mission::MissionStatus{});

    CHECK_EQ(hud.strike_slots().homeless(), 0);
    for (int place = 0; place < 28; ++place) CHECK(hud.slot_unit(place) != units::kNoUnit);
    CHECK_EQ(hud.slot_unit(28), units::kNoUnit);
    // The fourth row lies one row (39) below the third, under the first row's columns.
    const ui::Button* first = hud.button(ingame::slot_button(0));
    const ui::Button* third = hud.button(ingame::slot_button(12));
    const ui::Button* fourth = hud.button(ingame::slot_button(22));
    REQUIRE(first && third && fourth);
    CHECK_EQ(fourth->control_name(), "slot_23");
    CHECK_EQ(fourth->screen_rect().x0, first->screen_rect().x0);
    CHECK_EQ(fourth->screen_rect().y0, third->screen_rect().y0 + 39.0f);
    CHECK_EQ(third->screen_rect().y0, 480.0f - 177.0f + 92.0f);  // 138 + 39 high, at the bottom
    REQUIRE(hud.button(ingame::group_button(3)) != nullptr);
    CHECK(hud.button(ingame::group_button(3))->enabled);

    // Squad four: the added troopers 19 to 24 and the fourth specialist, led by place 22.
    CHECK_EQ(units::squad_of(game_data::strike_slot(22), 4), 3);
    CHECK_EQ(units::squad_of(game_data::strike_slot(22), 3), -1);
    CHECK(units::is_squad_leader(game_data::strike_slot(22), 4));
    CHECK_EQ(units::squad_of(game_data::strike_slot(21), 4), -1);
}

TEST("ui: ingame HUD Leiste: Geweckter mit Typsymbol wählbar, Gefallener grau, Debug hud nennt die Plätze") {
    Built b;
    units::UnitList list;
    const auto ids = platoon(list, {0});
    const units::UnitId wounded = list.add(soldier(kTrooper, units::UnitAsleep));
    b.hud.set_slot_portraits([&](const units::Unit& u) {
        ingame::Hud::SlotPortrait p;
        if (u.platoon_slot >= 0) {
            p.face = 0;
            p.rank = 1;
        }
        return p;
    });
    const mission::MissionStatus status;
    b.hud.update(list, status);
    CHECK_EQ(b.hud.slot_unit(1), units::kNoUnit);
    join(list, wounded);
    b.hud.update(list, status);
    CHECK_EQ(b.hud.slot_unit(0), ids[0]);
    CHECK_EQ(b.hud.slot_unit(1), wounded);
    REQUIRE(b.hud.button(1) != nullptr);
    CHECK(b.hud.button(1)->enabled);
    CHECK(has_line(b.hud.debug_lines(), "platz 2 einheit 2 gesicht -1 typsymbol"));
    CHECK(has_line(b.hud.debug_lines(), "angeschlossen"));
    CHECK(has_line(b.hud.debug_lines(), "plaetze: 2 belegt, 0 gefallen, 1 angeschlossen, 0 ohne platz"));

    // Das Typsymbol liegt quadratisch im Platz.
    const NoText text;
    ui::RecordingCanvas canvas;
    b.hud.draw(canvas, text);
    const ui::RectF slot = b.hud.button(1)->screen_rect();
    const auto quads = canvas.quads();
    const auto icon = std::find_if(quads.begin(), quads.end(),
                                   [&](const ui::DrawCall& q) { return q.uv.x0 == 0.25f && q.dst == slot; });
    CHECK(icon != quads.end());

    // Ohne Zugeintrag zeigt UnitInfo das Symbol der getragenen Waffe (hier das Bild des Typs kTrooper als Waffe).
    list.find(wounded)->weapons[0].type = kTrooper;
    list.select(wounded);
    b.hud.update(list, status);
    CHECK(has_line(b.hud.debug_lines(), "waffe_1: " + std::string(units::type_table()[kTrooper].name)));

    // Gefallen: Platz bleibt, grau darüber, nicht wählbar.
    list.find(wounded)->flags |= units::UnitDead;
    b.hud.update(list, status);
    CHECK_EQ(b.hud.slot_unit(1), units::kNoUnit);
    CHECK(!b.hud.button(1)->enabled);
    CHECK(has_line(b.hud.debug_lines(), "gefallen"));
    CHECK(has_line(b.hud.debug_lines(), "plaetze: 1 belegt, 1 gefallen, 1 angeschlossen, 0 ohne platz"));
    ui::RecordingCanvas dead;
    b.hud.draw(dead, text);
    const auto grey = dead.quads();
    CHECK_EQ(std::count_if(grey.begin(), grey.end(),
                           [&](const ui::DrawCall& q) { return q.texture == kGrey && q.dst == slot; }),
             1);
}

TEST("ui: ingame HUD Symbole der Namensfiguren aus der Installation (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto common = assets::load_b2d(fs, ingame::kCommonB2dPath);
    REQUIRE(common.ok());
    const assets::B2dFrame* icons = common->find_frame(ingame::kUnitTypeIconsFrame);
    REQUIRE(icons != nullptr);
    for (const units::TypeId type : {kTrooper, kMedic, kOwen}) {
        const std::string_view name = units::type_table()[static_cast<size_t>(type)].name;
        CHECK(std::any_of(icons->bitmaps.begin(), icons->bitmaps.end(),
                          [&](const assets::B2dBitmap& bm) { return files::iequals(bm.name, name); }));
    }
}

TEST("ui: ingame Spezialistenplätze gegen die Sprungtabelle der Exe (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    // unit_slot_assign_4f1fa0: Typ - 0x74 bis 16, Bytetabelle 0x4f2054 (0 = rechte Plätze).
    const auto table = exe.bytes(0x4f2054, 17);
    REQUIRE(table.size() == 17);
    for (int k = 0; k < 17; ++k)
        CHECK_EQ(table[static_cast<size_t>(k)] == 0, ingame::is_specialist_slot_type(ingame::kSpecialistTypeBase + k));
    CHECK(!ingame::is_specialist_slot_type(kTrooper));
    CHECK(!ingame::is_specialist_slot_type(kOwen));
    CHECK(ingame::is_specialist_slot_type(kMedic));
}

}  // namespace restta
