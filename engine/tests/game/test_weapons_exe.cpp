// Waffenklassen und Einzelwerte der Tabelle gegen die Bytes der Nvidia-Exe (RESTTA_DATA).
#include "test.h"

#include "exe_image.h"
#include "game/units/type_catalog.h"
#include "game/weapon_table.h"

#include <cstdint>
#include <cstring>
#include <string>

using namespace restta;
using namespace restta::game;
using namespace restta::game::units;

// ---------------------------------------------------------------- Werte gegen die Exe

TEST("game: Waffenklassen und Einzelwerte gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    const auto f32 = [&](uint32_t va) {
        const auto b = exe.bytes(va, 4);
        float v = -12345.0f;
        if (b.size() == 4) std::memcpy(&v, b.data(), 4);
        return v;
    };
    const auto f64 = [&](uint32_t va) {
        const auto b = exe.bytes(va, 8);
        double v = -12345.0;
        if (b.size() == 8) std::memcpy(&v, b.data(), 8);
        return v;
    };
    for (const WeaponClassEntry& e : weapon_class_table()) {
        if (e.min_range_at) CHECK_EQ(f32(e.min_range_at), e.min_range);
        if (e.cone_at) {
            if (e.cone_double)
                CHECK_NEAR(f64(e.cone_at), static_cast<double>(e.cone_cos), 1e-7);
            else
                CHECK_EQ(f32(e.cone_at), e.cone_cos);
        }
        if (e.fixed_accuracy_at) CHECK_EQ(f32(e.fixed_accuracy_at), e.fixed_accuracy);
        // Die Nachrichtenfunktion beginnt dort (erste Bytes wie im Nachbau: SUB ESP bzw. MOV EAX,[ESP+4]).
        CHECK(exe.bytes(e.handler, 1).size() == 1);
    }
    // Typkatalog: Klassen der Waffen und Klappziele, wie weapon_class sie erwartet.
    const TypeCatalog cat(type_table());
    CHECK_EQ(cat.entry(167)->class_id, 0x9c);
    CHECK_EQ(cat.entry(185)->class_id, 0xa1);
    CHECK_EQ(cat.entry(190)->class_id, 0xa0);
    CHECK_EQ(cat.entry(160)->class_id, 0x9b);
    CHECK_EQ(cat.entry(148)->class_id, 0xa6);
    CHECK_EQ(cat.entry(156)->class_id, 0x9e);
    CHECK_EQ(cat.entry(157)->class_id, 0x9e);
    CHECK_EQ(cat.entry(165)->class_id, 0x9d);
    CHECK_EQ(cat.entry(166)->class_id, 0x9d);
    CHECK_EQ(cat.entry(176)->class_id, 0x9f);
    CHECK_EQ(cat.entry(177)->class_id, 0x9f);
    CHECK_EQ(cat.entry(178)->class_id, 0xda);
    CHECK_EQ(cat.entry(179)->class_id, 0xda);
    CHECK_EQ(cat.entry(188)->class_id, 0xed);
    CHECK_EQ(cat.entry(189)->class_id, 0xed);
    CHECK_EQ(cat.entry(158)->class_id, 0xa2);
    CHECK_EQ(cat.entry(159)->class_id, 0xa2);
    for (int t = 42; t <= 44; ++t) CHECK_EQ(cat.entry(t)->class_id, kPopTargetClass);
    for (const WeaponConstant& c : weapon_constants()) {
        switch (c.kind) {
            case ConstantKind::F32:
                CHECK_EQ(static_cast<double>(f32(c.address)), c.value);
                break;
            case ConstantKind::F64:
                CHECK_EQ(f64(c.address), c.value);
                break;
            case ConstantKind::U8: {
                const auto b = exe.bytes(c.address, 1);
                REQUIRE(b.size() == 1);
                CHECK_EQ(static_cast<double>(b[0]), c.value);
                break;
            }
            case ConstantKind::U32:
                CHECK_EQ(static_cast<double>(exe.u32(c.address)), c.value);
                break;
        }
    }
    // Seit Welle 8: Fanggewehr, Netz, Plasma-Bug und Granate.
    CHECK_EQ(cat.entry(186)->class_id, 0xd8);
    CHECK_EQ(cat.entry(187)->class_id, 0xd8);
    CHECK_EQ(cat.entry(89)->class_id, 0xd9);
    CHECK_EQ(cat.entry(153)->class_id, 0xac);
    CHECK_EQ(cat.entry(76)->class_id, 0xad);
    CHECK_EQ(cat.entry(80)->class_id, 0xb0);
    CHECK_EQ(cat.entry(40)->class_id, 0xba);  // Fangschiff ST_UNIT_TYPE_PE_CAPTURESHIP (entry_ba_message_50de30)
    CHECK_EQ(exe.cstring(0x56b0c0), std::string(kCaptureSequencePath));
    CHECK_EQ(exe.cstring(0x589e54), std::string(kCapturePickupCommand));
    CHECK_EQ(exe.u32(0x589de0), 0x589e54u);  // Paar (Name, Index) der Befehlstabelle 0x589dc8
}
