// Kameragruppen der Spielkamera (world/camera.h, GameCamera::set_members; Paket w6-einsatzeinheiten): Gruppenbildung
// wie cluster_groups_47a930, Wechsel per CameraControl::center_next_group, Schwerpunkt und dynamischer Abstand wie
// camera_update_47bfa0, Richtung der Gruppe wie list_avg_vec3_47bb20 und camera_pitch_from_list_47c3f0.
#include "test.h"

#include "core/math.h"
#include "input/camera_control.h"
#include "world/camera.h"
#include "world/heightfield.h"

#include <cmath>
#include <cstdint>
#include <vector>

using namespace restta;
using namespace restta::world;

namespace {

// Ebenes Höhenfeld (Höhe h) mit cells x cells Zellen.
Heightfield flat_field(uint32_t cells, float h) {
    HeightfieldDesc d;
    d.cells_x = cells;
    d.cells_y = cells;
    const uint32_t p = cells * 4 + 1;
    d.heights.assign(static_cast<size_t>(p) * p, h);
    Heightfield f;
    const Status st = f.build(d);
    if (!st) test::fail(__FILE__, __LINE__, st.error());
    return f;
}

GameCamera::Member member(uint32_t id, vec3 p, vec3 dir = {1.0f, 0.0f, 0.0f}) {
    GameCamera::Member m;
    m.unit = id;
    m.position = p;
    m.direction = dir;
    return m;
}

// Quelle mit fester Liste (Lage änderbar über den Zeiger).
GameCamera::MembersFn source(const std::vector<GameCamera::Member>* list) {
    return [list](std::vector<GameCamera::Member>& out) { out = *list; };
}

}  // namespace

TEST("world: Kameragruppen ohne Quelle wie Welle 5") {
    const Heightfield f = flat_field(30, 0.0f);
    GameCamera cam(f);
    bool created = false;
    CHECK_EQ(cam.next_group(-1, created), -1);
    CHECK(!created);
    vec3 dir;
    CHECK(!cam.group_direction(0, dir));
    // Mit Quelle ohne Mitglieder: eine neue Gruppe (L_47ae26), danach bleibt sie.
    const std::vector<GameCamera::Member> none;
    cam.set_members(source(&none));
    CHECK_EQ(cam.next_group(-1, created), 0);
    CHECK(created);
    created = false;
    CHECK_EQ(cam.next_group(0, created), 0);
    CHECK(!created);
    CHECK(!cam.group_direction(0, dir));
}

TEST("world: Kameragruppen bilden wie cluster_groups_47a930") {
    const Heightfield f = flat_field(30, 0.0f);
    GameCamera cam(f);
    // A bei 100; B 15 m von A (dazu); C 30 m von A, aber nur 15 von B: beginnt eine neue Gruppe (Abstand zum ersten
    // Mitglied zählt); D genau 20 m von A (400 ist nicht kleiner als 400: neue Häufung, beginnt aber erst nach C);
    // E 19,9 m von A (dazu).
    const std::vector<GameCamera::Member> list = {
        member(1, {100.0f, 100.0f, 0.0f}), member(2, {115.0f, 100.0f, 0.0f}), member(3, {130.0f, 100.0f, 0.0f}),
        member(4, {100.0f, 120.0f, 0.0f}), member(5, {100.0f, 80.1f, 0.0f}),
    };
    cam.set_members(source(&list));
    bool created = false;
    // Gruppen: 0 = {1, 2, 5}; C beginnt Gruppe 1, D ist von C 36 m weg und beginnt Gruppe 2.
    CHECK_EQ(cam.next_group(-1, created), 0);
    CHECK_EQ(cam.next_group(0, created), 1);
    CHECK_EQ(cam.next_group(1, created), 2);
    CHECK_EQ(cam.next_group(2, created), 0);  // nach der letzten wieder die erste
    CHECK(!created);

    // Schwerpunkt der Gruppe 0 (z + 2.0, 0x55c358).
    input::CameraPose pose;
    cam.follow(pose, 0, 0, 1.0 / 30.0);
    CHECK_NEAR(pose.target.x, (100.0f + 115.0f + 100.0f) / 3.0f, 1e-4);
    CHECK_NEAR(pose.target.y, (100.0f + 100.0f + 80.1f) / 3.0f, 1e-4);
    CHECK_NEAR(pose.target.z, 2.0f, 1e-5);
    // Gruppe 2 ist D allein.
    cam.follow(pose, 0, 2, 1.0 / 30.0);
    CHECK_NEAR(pose.target.x, 100.0f, 1e-5);
    CHECK_NEAR(pose.target.y, 120.0f, 1e-5);
    // Gruppe ohne Mitglieder: Ziel bleibt (centroid_or_cleanup_47c470 ohne Treffer).
    cam.follow(pose, 0, 7, 1.0 / 30.0);
    CHECK_NEAR(pose.target.x, 100.0f, 1e-5);
    CHECK_NEAR(pose.target.y, 120.0f, 1e-5);
}

TEST("world: Kamera folgt dem Schwerpunkt der Gruppe") {
    const Heightfield f = flat_field(30, 3.0f);
    GameCamera cam(f);
    std::vector<GameCamera::Member> list = {member(1, {200.0f, 250.0f, 3.0f}), member(2, {204.0f, 250.0f, 3.0f})};
    cam.set_members(source(&list));
    // Vor der ersten Leertaste ist Gruppe 0 die aktuelle (Bit 7 in cluster_groups_47a930).
    input::CameraPose pose;
    cam.follow(pose, 0, -1, 1.0 / 30.0);
    CHECK_NEAR(pose.target.x, 202.0f, 1e-4);
    CHECK_NEAR(pose.target.y, 250.0f, 1e-4);
    CHECK_NEAR(pose.target.z, 5.0f, 1e-5);
    // Augpunkt auf der Kreisbahn um das neue Ziel (orbit_pos_47c790), Abstand unverändert ohne Schalter 0x4.
    CHECK_NEAR(pose.distance, 32.5f, 1e-6);
    const float d = length(pose.eye - pose.target);
    CHECK_NEAR(d, 32.5f, 1e-3);
    // Einheiten laufen weiter: das Ziel folgt im nächsten Takt.
    list[0].position.x += 10.0f;
    list[1].position.x += 10.0f;
    cam.follow(pose, 0, -1, 1.0 / 30.0);
    CHECK_NEAR(pose.target.x, 212.0f, 1e-4);
    // Freier Modus: kein Schwerpunkt (camera_update_47bfa0 prüft Schalter 0x1).
    list[0].position.x += 10.0f;
    list[1].position.x += 10.0f;
    cam.follow(pose, input::CameraFree, -1, 1.0 / 30.0);
    CHECK_NEAR(pose.target.x, 212.0f, 1e-4);
}

TEST("world: dynamischer Abstand der Gruppe wie list_max_dist_47c670") {
    const Heightfield f = flat_field(30, 0.0f);
    GameCamera cam(f);
    // Zwei Einheiten 16 m auseinander, gleiche Höhe: größter Abstand vom angehobenen Ziel sqrt(8² + 2²).
    std::vector<GameCamera::Member> list = {member(1, {300.0f, 300.0f, 0.0f}), member(2, {316.0f, 300.0f, 0.0f})};
    cam.set_members(source(&list));
    input::CameraPose pose;
    cam.follow(pose, input::CameraDynamic, 0, 1.0 / 30.0);
    const double expect = std::sqrt(64.0 + 4.0) / std::tan(0.6981317 * 0.5);  // 22,66
    CHECK_NEAR(pose.distance, expect, 1e-3);
    // Klemmen auf [15, 50]: eine Einheit allein ergibt 2 / tan(20 Grad) = 5,5 -> 15.
    list.pop_back();
    cam.follow(pose, input::CameraDynamic, 0, 1.0 / 30.0);
    CHECK_NEAR(pose.distance, 15.0f, 1e-6);
    // Ohne Schalter 0x4 bleibt der Abstand.
    pose.distance = 41.0f;
    cam.follow(pose, 0, 0, 1.0 / 30.0);
    CHECK_NEAR(pose.distance, 41.0f, 1e-6);
}

TEST("world: Richtung der Gruppe und Gieren aus der Gruppe") {
    const Heightfield f = flat_field(30, 0.0f);
    GameCamera cam(f);
    const std::vector<GameCamera::Member> list = {member(1, {300.0f, 300.0f, 0.0f}, {1.0f, 0.0f, 0.0f}),
                                                  member(2, {302.0f, 300.0f, 0.0f}, {0.0f, 1.0f, 0.0f})};
    cam.set_members(source(&list));
    vec3 dir;
    REQUIRE(cam.group_direction(0, dir));
    CHECK_NEAR(dir.x, std::sqrt(0.5), 1e-6);
    CHECK_NEAR(dir.y, std::sqrt(0.5), 1e-6);
    CHECK(!cam.group_direction(1, dir));
    // camera_pitch_from_list_47c3f0: acos(y) negiert bei x > 0, plus pi.
    input::CameraPose pose;
    cam.follow(pose, input::CameraFlag10, 0, 1.0 / 30.0);
    CHECK_NEAR(pose.yaw, -std::acos(std::sqrt(0.5)) + 3.14159274, 1e-5);
    // Voreinstellung über CameraControl (0x61c) nimmt dieselbe Richtung: Nummer 8 = Grundwinkel + 0.
    input::CameraControl control;
    control.preset(8, cam);
    CHECK_NEAR(control.pose().yaw, input::wrap_angle(static_cast<float>(-std::acos(std::sqrt(0.5)))), 1e-5);
}

TEST("world: Gruppenwechsel per center_next_group") {
    const Heightfield f = flat_field(30, 0.0f);
    GameCamera cam(f);
    const std::vector<GameCamera::Member> list = {member(1, {100.0f, 100.0f, 0.0f}), member(2, {400.0f, 400.0f, 0.0f})};
    cam.set_members(source(&list));
    input::CameraControl control;
    control.tick(1.0 / 30.0, cam);
    CHECK_NEAR(control.pose().target.x, 100.0f, 1e-4);  // Gruppe 0 ohne Leertaste
    control.center_next_group(cam);
    CHECK_EQ(control.group(), 0);
    control.tick(1.0 / 30.0, cam);
    CHECK_NEAR(control.pose().target.x, 100.0f, 1e-4);
    control.center_next_group(cam);
    CHECK_EQ(control.group(), 1);
    CHECK(control.take_jump());
    control.tick(1.0 / 30.0, cam);
    CHECK_NEAR(control.pose().target.x, 400.0f, 1e-4);
    CHECK_NEAR(control.pose().target.y, 400.0f, 1e-4);
    control.center_next_group(cam);
    CHECK_EQ(control.group(), 0);
    control.tick(1.0 / 30.0, cam);
    CHECK_NEAR(control.pose().target.x, 100.0f, 1e-4);
    CHECK_EQ(control.groups_created(), 0);
}
