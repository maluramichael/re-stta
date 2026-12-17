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

namespace {

// Ohne RESTTA_DATA oder ohne den Nvidia-Stand überspringt der Test.
test::ExeImage nvidia_exe() {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    return exe;
}

// Wert vom Typ T an der Adresse va; hat die Exe dort nichts, bricht der Test ab.
template <typename T>
T value_at(const test::ExeImage& exe, uint32_t va) {
    const auto bytes = exe.bytes(va, sizeof(T));
    REQUIRE(bytes.size() == sizeof(T));
    T value{};
    std::memcpy(&value, bytes.data(), sizeof(T));
    return value;
}

void check_cone(const test::ExeImage& exe, const WeaponClassEntry& e) {
    if (!e.cone_at) return;
    if (e.cone_double)
        CHECK_NEAR(value_at<double>(exe, e.cone_at), static_cast<double>(e.cone_cos), 1e-7);
    else
        CHECK_EQ(value_at<float>(exe, e.cone_at), e.cone_cos);
}

double constant_in_exe(const test::ExeImage& exe, const WeaponConstant& c) {
    switch (c.kind) {
        case ConstantKind::F32:
            return static_cast<double>(value_at<float>(exe, c.address));
        case ConstantKind::F64:
            return value_at<double>(exe, c.address);
        case ConstantKind::U8:
            return static_cast<double>(value_at<uint8_t>(exe, c.address));
        case ConstantKind::U32:
            return static_cast<double>(exe.u32(c.address));
    }
    return 0.0;
}

}  // namespace

TEST("game: Waffenklassen gegen die Exe") {
    const test::ExeImage exe = nvidia_exe();
    for (const WeaponClassEntry& e : weapon_class_table()) {
        if (e.min_range_at) CHECK_EQ(value_at<float>(exe, e.min_range_at), e.min_range);
        check_cone(exe, e);
        if (e.fixed_accuracy_at) CHECK_EQ(value_at<float>(exe, e.fixed_accuracy_at), e.fixed_accuracy);
        // Die Nachrichtenfunktion beginnt dort (erste Bytes wie im Nachbau: SUB ESP bzw. MOV EAX,[ESP+4]).
        CHECK(exe.bytes(e.handler, 1).size() == 1);
    }
}

TEST("game: Waffen Einzelwerte und Namen gegen die Exe") {
    const test::ExeImage exe = nvidia_exe();
    for (const WeaponConstant& c : weapon_constants()) CHECK_EQ(constant_in_exe(exe, c), c.value);
    CHECK_EQ(exe.cstring(0x56b0c0), std::string(kCaptureSequencePath));
    CHECK_EQ(exe.cstring(0x589e54), std::string(kCapturePickupCommand));
    CHECK_EQ(exe.u32(0x589de0), 0x589e54u);  // Paar (Name, Index) der Befehlstabelle 0x589dc8
}

TEST("game: Waffen Klassen im Typkatalog, wie weapon_class sie erwartet") {
    struct TypeClass {
        TypeId type;
        int32_t class_id;
    };
    // 42 bis 44 Klappziele; 186 bis 80 Fanggewehr, Netz, Plasma-Bug und Granate; 40 Fangschiff
    // ST_UNIT_TYPE_PE_CAPTURESHIP (entry_ba_message_50de30).
    constexpr TypeClass kExpected[] = {
        {167, 0x9c},
        {185, 0xa1},
        {190, 0xa0},
        {160, 0x9b},
        {148, 0xa6},
        {156, 0x9e},
        {157, 0x9e},
        {165, 0x9d},
        {166, 0x9d},
        {176, 0x9f},
        {177, 0x9f},
        {178, 0xda},
        {179, 0xda},
        {188, 0xed},
        {189, 0xed},
        {158, 0xa2},
        {159, 0xa2},
        {186, 0xd8},
        {187, 0xd8},
        {89, 0xd9},
        {153, 0xac},
        {76, 0xad},
        {80, 0xb0},
        {40, 0xba},
        {42, kPopTargetClass},
        {43, kPopTargetClass},
        {44, kPopTargetClass},
    };
    const TypeCatalog cat(type_table());
    for (const TypeClass& t : kExpected) CHECK_EQ(cat.entry(t.type)->class_id, t.class_id);
}
