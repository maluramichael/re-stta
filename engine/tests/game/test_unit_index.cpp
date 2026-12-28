#include "game/units/unit_index.h"
#include "test.h"

#include <vector>

using namespace restta::game::units;
using restta::vec3;

TEST("unit index: a box query gives what a filtered for_each gives, in its order") {
    UnitList units;
    const auto add = [&](float x, float y, Side side) {
        Unit u;
        u.position = vec3{x, y, 0.0f};
        u.side = side;
        return units.add(u);
    };
    for (int i = 0; i < 200; ++i)
        add(static_cast<float>((i * 37) % 101) - 50.0f, static_cast<float>((i * 53) % 89),
            i % 3 == 0 ? Side::Human : Side::Computer);
    const UnitId wide = add(300.0f, 300.0f, Side::Computer);
    units.remove(7);

    UnitIndex index;
    index.build(units, [&](const Unit& u) { return u.id == wide ? 20.0f : 1.0f; });
    const UnitId spawned = add(5.0f, 5.0f, Side::Computer);  // after the build

    const IndexBox box{-20.0f, 10.0f, 15.0f, 40.0f};
    std::vector<UnitId> got, want;
    index.each_in(units, box, Side::Human, [&](const Unit& u) {
        const vec3 p = u.position;
        if (p.x >= box.ax && p.x <= box.bx && p.y >= box.ay && p.y <= box.by) got.push_back(u.id);
    });
    units.for_each([&](const Unit& u) {
        const vec3 p = u.position;
        if (u.side != Side::Human && p.x >= box.ax && p.x <= box.bx && p.y >= box.ay && p.y <= box.by)
            want.push_back(u.id);
    });
    REQUIRE(!want.empty());
    CHECK_EQ(got.size(), want.size());
    CHECK(got == want);

    // Wide bodies and units added later come wherever they stand, still in id order.
    std::vector<UnitId> outside;
    index.each_in(units, {1000.0f, 1000.0f, 1001.0f, 1001.0f}, std::nullopt,
                  [&](const Unit& u) { outside.push_back(u.id); });
    CHECK(outside == (std::vector<UnitId>{wide, spawned}));

    index.clear();
    size_t all = 0;
    index.each_in(units, box, Side::Human, [&](const Unit&) { ++all; });
    CHECK_EQ(all, units.size());
}
