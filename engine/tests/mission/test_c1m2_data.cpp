// Datentests des Missionsskripts C1M2 (mission/scripts/c1m2.h) mit RESTTA_DATA: Tabellen, Logmarken und
// Code-Konstanten gegen die Exe, Zieltexte in der Locale, Knoten und Wanzenlöcher im Wegnetz von c1m2. Die Abläufe mit
// der Attrappe stehen in test_c1m2.cpp.
#include "dialogue_check.h"
#include "test.h"
#include "test_exe_code.h"

#include "core/files.h"
#include "exe_image.h"
#include "game_data/locale.h"
#include "mission/bughole_file.h"
#include "mission/scripts/c1m2.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"

#include <cstring>
#include <string>
#include <utility>
#include <vector>

using namespace restta;
using namespace restta::mission;
using namespace restta::mission::scripts;

namespace {

constexpr uint32_t kHandler = 0x4b1a30;  // fn_4b1a30, Handler der Klasse 9
constexpr uint32_t kHandlerSize = 4752;

void check_tables(const test::ExeImage& exe) {
    // Dialoge: vier Einträge am Stück ab 0x56dcd0, jeder im Code von fn_4b1a30 als push.
    const test_mission::CodeIn in_code{exe};
    const auto le32 = test_mission::le32;
    const auto dialogues = c1m2_dialogues();
    REQUIRE(dialogues.size() == static_cast<size_t>(kC1m2DialogueCount));
    for (size_t i = 0; i < dialogues.size(); ++i) {
        const C1m2Dialogue& d = dialogues[i];
        CHECK_EQ(d.number, static_cast<int>(i));
        CHECK_EQ(d.address, 0x56dcd0u + static_cast<uint32_t>(i) * 24);
        test_mission::check_dialogue_head(exe, d.address, d.def);
        CHECK(in_code(kHandler, kHandlerSize, le32(0x68, d.address)));
    }
    for (const C1m2Sequence& s : c1m2_sequences()) {
        CHECK_EQ(exe.cstring(s.address), std::string(s.path));
        CHECK(in_code(kHandler, kHandlerSize, le32(0x68, s.address)));
    }
}

void check_values(const test::ExeImage& exe) {
    const C1m2Values& v = c1m2_values();
    CHECK_EQ(exe.f32(0x55c344), v.first_sound_seconds);
    CHECK_EQ(exe.f32(0x55c4b0), v.trooper_sound_seconds);
    CHECK_EQ(exe.f32(0x55c3ec), v.trooper_move_seconds);
    CHECK_EQ(exe.f32(0x55c3f0), v.win_seconds);
    CHECK_EQ(exe.f32(0x55c308), v.group_a_dx);
    CHECK_EQ(exe.f32(0x55c30c), v.group_b_dx);
    CHECK_EQ(exe.f32(0x55c4ac), v.rand_scale);
    CHECK_EQ(exe.f32(0x55c3ec), v.effect_period_min);
    CHECK_EQ(exe.f32(0x55c310), v.flyby_period_min);
    CHECK_EQ(exe.f32(0x55c640), v.far_offset);
    CHECK_EQ(exe.f32(0x55c47c), v.full_turn);
    CHECK_EQ(exe.f32(0x55c52c), v.near_offset);
    CHECK_EQ(exe.f32(0x55c4c4), v.near_spread);
    CHECK_EQ(exe.f32(0x55c310), v.explosion_height);
    double half = 0.0;
    const auto hb = exe.bytes(0x55c800, 8);
    REQUIRE(hb.size() == 8u);
    std::memcpy(&half, hb.data(), 8);
    CHECK_EQ(half, v.trooper_health);
}

void check_code(const test::ExeImage& exe) {
    const test_mission::CodeIn in_code{exe};
    const auto le32 = test_mission::le32;
    const auto lef = test_mission::le32f;
    const C1m2Values& v = c1m2_values();
    // Zahlen im Code von fn_4b1a30.
    CHECK(in_code(kHandler, kHandlerSize, lef(0, static_cast<float>(v.first_flyby_seconds))));
    CHECK(in_code(kHandler, kHandlerSize, lef(0, v.flare_height)));
    CHECK(in_code(kHandler, kHandlerSize, lef(0, v.asthetic_point.x)));
    CHECK(in_code(kHandler, kHandlerSize, lef(0, v.asthetic_point.y)));
    CHECK(in_code(kHandler, kHandlerSize, lef(0, v.asthetic_point.z)));
    CHECK(in_code(kHandler, kHandlerSize, lef(0, v.damret_point.x)));
    CHECK(in_code(kHandler, kHandlerSize, le32(0x68, 0x134)));                            // UNIMAN: Löcher zählen
    CHECK(in_code(kHandler, kHandlerSize, {0x6a, static_cast<uint8_t>(v.sound_group)}));  // push 0x40
    CHECK(in_code(kHandler, kHandlerSize, {0x6a, static_cast<uint8_t>(v.battle_music)}));
    CHECK(in_code(kHandler, kHandlerSize, {0x6a, static_cast<uint8_t>(v.first_sound)}));
    CHECK(in_code(kHandler, kHandlerSize, {0x6a, static_cast<uint8_t>(v.trooper_sound)}));
    CHECK(in_code(kHandler, kHandlerSize, le32(0x68, static_cast<uint32_t>(v.dropship_sound))));
    CHECK(in_code(kHandler, kHandlerSize, le32(0x68, static_cast<uint32_t>(v.explosion_sound_a))));
    CHECK(in_code(kHandler, kHandlerSize, le32(0x68, static_cast<uint32_t>(v.explosion_sound_b))));
    CHECK(in_code(kHandler, kHandlerSize, {0x6a, static_cast<uint8_t>(v.explosion_effect_a)}));
    CHECK(in_code(kHandler, kHandlerSize, {0x6a, static_cast<uint8_t>(v.explosion_effect_b)}));
    CHECK(in_code(kHandler, kHandlerSize, le32(0x68, static_cast<uint32_t>(v.flyby_instance))));
    CHECK(in_code(kHandler, kHandlerSize, {0x6a, static_cast<uint8_t>(v.flare_instance)}));
    CHECK(in_code(kHandler, kHandlerSize, {0xb9, 0x17, 0, 0, 0}));  // mov ecx, 0x17: rand() % 23
    // Create: table_add_entry_4f2a80(Knoten, 1, 0) als push ebx (0), push 1, push eax (Knoten).
    CHECK(in_code(kHandler, kHandlerSize, {0x53, 0x6a, static_cast<uint8_t>(v.rzone_entry_flags), 0x50}));
    // 0x928: table_instance_new_1f_51ba50(+0x194, 0, 0) (push 0, push 0, push edx); 0x93a und 0x92c im Vergleich.
    CHECK(in_code(kHandler, kHandlerSize, {0x6a, 0x00, 0x6a, 0x00, 0x52}));
    CHECK(in_code(kHandler, kHandlerSize, {0x3d, 0x3a, 0x09, 0, 0}));  // cmp eax, 0x93a
    // Soldaten: spawn_three_troopers_4b2db0 (push 0x17, push 0x7a), Typ der Löcher in computer_state3_send_353_4b2d30.
    CHECK(in_code(0x4b2db0, 429, {0x6a, static_cast<uint8_t>(v.trooper_face)}));
    CHECK(in_code(0x4b2db0, 429, {0x6a, static_cast<uint8_t>(v.trooper_type)}));
    CHECK(in_code(0x4b2db0, 429, le32(0x68, 0x56deb8)));
    // computer_state3_send_353_4b2d30: Typ 0x22, Antwort auf 0x34e gleich 3, dann 0x353 mit 1.
    CHECK(in_code(0x4b2d30, 121, {0x83, 0x7e, 0x1c, static_cast<uint8_t>(v.bughole_type)}));
    CHECK(in_code(0x4b2d30, 121, {0x83, 0xf8, static_cast<uint8_t>(v.alert_bughole_id)}));
    CHECK(in_code(0x4b2d30, 121, {0x6a, 0x00, 0x6a, static_cast<uint8_t>(v.alert_mode), 0x68, 0x53, 0x03, 0, 0}));
    // unit_type22_dispatch_350_4b2d00: 0x350 mit (0x351, 0) an Typ 0x22.
    CHECK(in_code(0x4b2d00, 43, {0x83, 0x78, 0x1c, static_cast<uint8_t>(v.bughole_type)}));
    CHECK(in_code(0x4b2d00, 43, {0x6a, 0x00, 0x68, 0x51, 0x03, 0, 0, 0x68, 0x50, 0x03, 0, 0}));
    // Zufallston an der Kamera: zehn push imm32 in sound_play_random_near_camera_4fe810.
    for (const int id : {0x2c5, 0x2c3, 0x2c4, 0x2b7, 0x2c6, 0x315, 0x316, 0x317, 0x318, 0x319})
        CHECK(in_code(0x4fe810, 0x240, le32(0x68, static_cast<uint32_t>(id))));
}

void check_names(const test::ExeImage& exe) {
    const test_mission::CodeIn in_code{exe};
    const auto le32 = test_mission::le32;
    // Namen und Pfade.
    CHECK_EQ(exe.cstring(0x56ddcc), std::string(kC1m2RZone));
    CHECK_EQ(exe.cstring(0x56ddb8), std::string(kC1m2Ss2));
    CHECK_EQ(exe.cstring(0x56dd9c), std::string(kC1m2Ss2a));
    CHECK_EQ(exe.cstring(0x56ddc4), std::string(kC1m2Ss2b));
    CHECK_EQ(exe.cstring(0x56ddbc), std::string(kC1m2Ss2c));
    CHECK_EQ(exe.cstring(0x56dd80), std::string(kC1m2Ss3));
    CHECK_EQ(exe.cstring(0x56dd68), std::string(kC1m2Ss4));
    CHECK_EQ(exe.cstring(0x56dd50), std::string(kC1m2Ss7));
    CHECK_EQ(exe.cstring(0x56deb8), std::string(kC1m2TrooperLabel));
    CHECK_EQ(exe.cstring(0x56dde0), std::string(kC1m2AstheticName));
    CHECK_EQ(exe.cstring(0x56ddd4), std::string(kC1m2DamRetName));
    CHECK_EQ(exe.cstring(0x56de48), std::string(kC1m2Models[0]));
    CHECK_EQ(exe.cstring(0x56de2c), std::string(kC1m2Models[1]));
    CHECK_EQ(exe.cstring(0x56de10), std::string(kC1m2Models[2]));
    CHECK_EQ(exe.cstring(0x56ddf4), std::string(kC1m2Models[3]));
    CHECK_EQ(exe.cstring(0x56dd30), std::string(kC1m2CountFormat));
    for (const int line :
         {kC1m2TextCleared, kC1m2TextOneLeft, kC1m2TextCountHead, kC1m2TextCountTail, kC1m2TextRetrieval})
        CHECK(in_code(kHandler, kHandlerSize, le32(0x68, static_cast<uint32_t>(line))));
    // Logmarken, die das Skript wörtlich schreibt (ohne Zeilenumbruch).
    const std::vector<std::pair<uint32_t, std::string>> marks = {
        {0x56dda4, "Unit entering SS2!"}, {0x56dd84, "Unit entering SS2A!"}, {0x56dd6c, "Unit entering SS3!"},
        {0x56dd3c, "Unit entering SS6"},  {0x56dd54, "Dropship complete!"},
    };
    for (const auto& [addr, text] : marks) {
        CHECK_EQ(exe.cstring(addr), text + "\n");
        CHECK(in_code(kHandler, kHandlerSize, le32(0x68, addr)));
    }
    // Klasse 9 mit diesem Handler und 0x2a8 Byte Daten (table_register_9_4b19d0, mov [esp+n], imm32).
    CHECK(in_code(0x4b19d0, 0x53, le32(0, kHandler)));
    CHECK(in_code(0x4b19d0, 0x53, le32(0, 0x2a8)));
    CHECK(in_code(0x4b19d0, 0x53, le32(0, 9)));
    // Zeile des Siegs, die der Einsatz nach 0x924 mit 1 schreibt (mission/mission_task.cpp) und auf die
    // tools/restta-scripts/c1m2-sieg.txt wartet.
    const std::string success = exe.cstring(0x584fbc);
    CHECK(success.find("objectives have been met! SUCCESS!! Hooray!!! :)") != std::string::npos);
}

}  // namespace

TEST("mission: C1M2 Tabellen und Logmarken gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    check_tables(exe);
    check_values(exe);
    check_code(exe);
    check_names(exe);
}

TEST("mission: C1M2 Zieltexte stehen in der Locale") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto loc = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(loc.ok());
    // locale_get_string(n) (0x401730) ist Zeile n.
    for (const int line :
         {kC1m2TextCleared, kC1m2TextOneLeft, kC1m2TextCountHead, kC1m2TextCountTail, kC1m2TextRetrieval})
        CHECK(!loc->line(line).empty());
}

TEST("mission: C1M2 Knoten im Wegnetz von c1m2, fünf Wanzenlöcher") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto file = nav::load_nav_file(fs, "c1m2");
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    const nav::NavMesh mesh = built.take();
    // Knoten, auf die das Skript hört, tragen Bit 25 (kTriggerNodeFlag der Steuerung, 0x2000000); auch SS7 (0x914).
    for (const std::string_view note : {kC1m2Ss2, kC1m2Ss2a, kC1m2Ss3, kC1m2Ss4, kC1m2Ss7}) {
        int n = 0;
        mesh.for_each_by_note(note, [&](nav::NodeIndex i) {
            CHECK((mesh.node(i).flags & 0x2000000u) != 0);
            ++n;
            return true;
        });
        if (n == 0) test::fail(__FILE__, __LINE__, std::string("kein Knoten ") + std::string(note));
    }
    // Soldaten und Rückholzone: der erste Knoten mit der Notiz (foreach_result_488110).
    for (const std::string_view note : {kC1m2Ss2b, kC1m2Ss2c, kC1m2RZone})
        CHECK(mesh.find_by_note(note) != nav::kNoIndex);
    // Wanzenlöcher: Typ-9-Knoten mit Bit 24 (misscont_spawn_uber_bugholes_4f1330), kein Uber-Loch (Bit 26).
    int holes = 0, uber = 0;
    mesh.for_each_of_type(9, [&](nav::NodeIndex i) {
        if (mesh.node(i).flags & 0x1000000u) ++holes;
        if (mesh.node(i).flags & 0x4000000u) ++uber;
        return true;
    });
    CHECK_EQ(holes, 5);
    CHECK_EQ(uber, 0);
    // Wanzenloch-Dateien: genau eines hat id 3 (computer_state3_send_353_4b2d30 alarmiert es an SS2).
    int id3 = 0;
    for (const char* note : {"1", "2", "3", "4", "5"}) {
        auto b = load_bughole(fs, "c1m2", note);
        REQUIRE(b.ok());
        if (b->id && *b->id == c1m2_values().alert_bughole_id) ++id3;
    }
    CHECK_EQ(id3, 1);
}
