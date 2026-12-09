// Höhe platzierter Einheiten (mission/units.cpp, spawn_placement): Bauwerke behalten die z der Platzierungszeile.
#include "../test.h"

#include "game/units/attr_table.h"
#include "game/units/type_catalog.h"
#include "game/units/unit.h"
#include "mission/mission_files.h"
#include "mission/units.h"

#include <optional>
#include <string_view>

using namespace restta;
using namespace restta::mission;
namespace units = restta::game::units;

TEST("mission: Bauwerke der Platzierung behalten ihre Höhe, auch wo ein Kartenobjekt den Boden anhebt") {
    static const units::TypeCatalog catalog(units::type_table());
    const units::AttrTable attr;
    MissionFiles files;
    files.mission = "C9M9";
    Placement pl;
    PlacementUnit mound;  // Schneehügel (Typ 0x1e): Zeile von C2M1, 26,7 m; die Bodenhöhe mit Objekten läge 10 m höher
    mound.type_name = "ST_UNIT_TYPE_PE_SNOW_MOUND";
    mound.type = 0x1e;
    mound.owner_mask = 2;
    mound.position = {285.0f, 851.0f, 26.7f};
    PlacementUnit flat = mound;  // ohne Höhe in der Zeile gilt der Boden
    flat.position = {10.0f, 20.0f, 0.0f};
    PlacementUnit bug = mound;
    bug.type_name = "ST_UNIT_TYPE_BUG_WARRIOR";
    bug.type = 15;
    pl.units = {mound, flat, bug};
    files.placement = pl;
    SpawnContext ctx{catalog, attr};
    ctx.files = &files;
    ctx.ground = [](float x, float) -> std::optional<float> { return x > 100.0f ? 36.5f : 4.0f; };
    ctx.log = [](std::string_view) {};
    units::UnitList list;
    SpawnReport report;
    REQUIRE(spawn_placement(list, ctx, &report) == 3);
    REQUIRE(report.placement_units.size() == 3u);
    const units::Unit* m = list.find(report.placement_units[0].second);
    const units::Unit* f = list.find(report.placement_units[1].second);
    const units::Unit* b = list.find(report.placement_units[2].second);
    REQUIRE(m != nullptr);
    REQUIRE(f != nullptr);
    REQUIRE(b != nullptr);
    CHECK(m->kind == units::UnitKind::Structure);
    CHECK_NEAR(m->position.z, 26.7, 1e-4);
    CHECK_NEAR(f->position.z, 4.0, 1e-4);   // Bauwerk ohne Höhe: Boden
    CHECK_NEAR(b->position.z, 36.5, 1e-4);  // Bugs bleiben beim Boden
}
