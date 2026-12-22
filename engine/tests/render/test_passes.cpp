// Tests der Durchgangstabelle (docs/engine/renderer.md 3.5, display_create_10003110).
#include "test.h"

#include "render/passes.h"

#include <array>

using namespace restta::render;

namespace {

struct Expect {
    Pass pass;
    int key;
    uint32_t flags;
    BlendMode blend;
    bool cull;
    int field;
};

// Tabelle aus renderer.md 3.5 (Schlüssel, Flags, Mischart, Cull, Feld).
constexpr std::array<Expect, kPassCount> kExpect{{
    {Pass::TerrainFirst, 5, 0x3000001, BlendMode::Opaque1, true, 0x13c},
    {Pass::Layer1, 10, 0x2000002, BlendMode::Additive2, true, 0x140},
    {Pass::TerrainSecond, 15, 0x2000000, BlendMode::Opaque0, true, 0x144},
    {Pass::Layer3, 20, 0x2000007, BlendMode::Alpha7, true, 0x148},
    {Pass::Layer4, 25, 0x2000003, BlendMode::Additive3, true, 0x14c},
    {Pass::Layer5, 50, 0x1000001, BlendMode::Opaque1, false, 0x150},
    {Pass::Layer6, 100, 0x2, BlendMode::Additive2, false, 0x154},
    {Pass::Layer7, 200, 0x0, BlendMode::Opaque0, false, 0x158},
    {Pass::Additive, 600, 0x3, BlendMode::Additive3, false, 0x15c},
    {Pass::World, 400, 0x60506, BlendMode::Alpha6, false, 0x160},
    {Pass::Hud, 800, 0x8, BlendMode::Screen8, false, 0x164},
    {Pass::Layer11, 500, 0x7, BlendMode::Alpha7, false, 0x168},
    {Pass::AlphaSorted, 700, 0x4060506, BlendMode::Alpha6, false, 0x16c},
}};

}  // namespace

TEST("render: Pass-Tabelle wie display_create_10003110") {
    const auto table = pass_table();
    REQUIRE(table.size() == size_t(kPassCount));
    for (size_t i = 0; i < kExpect.size(); ++i) {
        const Expect& e = kExpect[i];
        const PassDesc& d = table[i];
        CHECK(d.pass == e.pass);
        CHECK_EQ(static_cast<int>(d.pass), static_cast<int>(i));
        CHECK_EQ(int(d.key), e.key);
        CHECK_EQ(d.flags, e.flags);
        CHECK(d.blend == e.blend);
        CHECK_EQ(d.cull, e.cull);
        CHECK_EQ(int(d.device_field), e.field);
        // Index = (Feld - 0x13c) / 4 wie SPPD_EnableLayer.
        CHECK_EQ((int(d.device_field) - 0x13c) / 4, static_cast<int>(i));
        CHECK(&pass_desc(e.pass) == &d);
    }
}

TEST("render: nur AlphaSorted ist sortiert, Flag 0x1000000 nur bei 0 und 5") {
    for (const PassDesc& d : pass_table()) {
        CHECK_EQ(d.sorted, d.pass == Pass::AlphaSorted);
        CHECK_EQ(d.release_draws, d.pass == Pass::TerrainFirst || d.pass == Pass::Layer5);
    }
}

TEST("render: Blendfaktoren in den Flags bei Mischart 6") {
    for (const Pass p : {Pass::World, Pass::AlphaSorted}) {
        CHECK_EQ(int(pass_src_blend(pass_desc(p))), int(kD3dBlendSrcAlpha));
        CHECK_EQ(int(pass_dst_blend(pass_desc(p))), int(kD3dBlendInvSrcAlpha));
    }
    CHECK_EQ(int(pass_src_blend(pass_desc(Pass::Hud))), 0);
}

TEST("render: Abschickreihenfolge nach Schlüssel") {
    const std::array<Pass, kPassCount> expect{Pass::TerrainFirst, Pass::Layer1,  Pass::TerrainSecond, Pass::Layer3,
                                              Pass::Layer4,       Pass::Layer5,  Pass::Layer6,        Pass::Layer7,
                                              Pass::World,        Pass::Layer11, Pass::Additive,      Pass::AlphaSorted,
                                              Pass::Hud};
    const auto order = submit_order();
    REQUIRE(order.size() == expect.size());
    for (size_t i = 0; i < expect.size(); ++i) CHECK_EQ(static_cast<int>(order[i]), static_cast<int>(expect[i]));
    for (size_t i = 1; i < order.size(); ++i) CHECK(pass_desc(order[i - 1]).key < pass_desc(order[i]).key);
}

TEST("render: Pass aus Index 0..12") {
    for (int i = 0; i < kPassCount; ++i) {
        const auto p = pass_from_index(i);
        REQUIRE(p.has_value());
        CHECK_EQ(static_cast<int>(*p), i);
    }
    CHECK(!pass_from_index(-1).has_value());
    CHECK(!pass_from_index(13).has_value());
}
