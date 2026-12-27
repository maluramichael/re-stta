#include "app/director_camera.h"
#include "app/recorder.h"

#include "test.h"

#include <vector>

using restta::vec3;
using restta::app::DirectorCamera;

namespace {
constexpr bool kSelected = true;
constexpr bool kSame = true;
constexpr bool kQuiet = true;
}

TEST("app: DirectorCamera follows the selected soldiers and keeps its soldier (RST-6388)") {
    DirectorCamera camera;
    restta::input::CameraPose pose;
    std::vector<DirectorCamera::Subject> squad{
        {1, {0.0f, 0.0f, 0.0f}}, {2, {100.0f, 0.0f, 0.0f}, kSelected}, {3, {108.0f, 0.0f, 0.0f}, kSelected}};
    camera.aim(pose, squad, 1.0, {});
    CHECK_EQ(camera.anchor(), 2u);
    CHECK(pose.target.x == 100.0f);
    squad[1].position.x = 105.0f;  // 3 is now as close to the middle: stays with 2
    camera.aim(pose, squad, 1.1, {});
    CHECK_EQ(camera.anchor(), 2u);
    CHECK(pose.target.x > 100.0f && pose.target.x < 105.0f);  // eases, no jump
}

TEST("app: DirectorCamera keeps the pose of the tick without soldiers, stays above the ground (RST-6388)") {
    DirectorCamera camera;
    restta::input::CameraPose pose;
    const vec3 before = pose.eye;
    camera.aim(pose, {}, 1.0, {});
    CHECK(pose.eye.x == before.x && pose.eye.z == before.z);
    const std::vector<DirectorCamera::Subject> squad{{1, {0.0f, 0.0f, 0.0f}}};
    camera.aim(pose, squad, 2.0, [](vec3) { return 50.0f; });
    CHECK(pose.eye.z == 53.0f);
}

TEST("app: DirectorCamera looks down more when a hill hides the soldier, follows the densest group (RST-6388)") {
    DirectorCamera camera;
    restta::input::CameraPose pose;
    const std::vector<DirectorCamera::Subject> squad{
        {1, {0.0f, 0.0f, 0.0f}}, {2, {60.0f, 0.0f, 0.0f}}, {3, {64.0f, 0.0f, 0.0f}}};
    camera.aim(pose, squad, 1.0, {});
    CHECK_EQ(camera.anchor(), 2u);
    CHECK(pose.pitch == 0.6f);
    DirectorCamera hidden;
    // ground 10 m high everywhere but close to the soldier
    hidden.aim(pose, squad, 1.0, [](vec3 p) {
        return restta::distance(vec3{p.x, p.y, 0.0f}, {60.0f, 0.0f, 0.0f}) < 8.0f ? 0.0f : 10.0f;
    });
    CHECK(pose.pitch > 0.6f);
}

TEST("app: IdleCut drops only pictures without speech that stood still too long (RST-6388)") {
    restta::app::IdleCut cut{2};
    CHECK(!cut.drop(!kSame, kQuiet));
    CHECK(!cut.drop(kSame, kQuiet));
    CHECK(!cut.drop(kSame, kQuiet));
    CHECK(cut.drop(kSame, kQuiet));
    CHECK(!cut.drop(kSame, !kQuiet));  // speech: keep
    CHECK(!cut.drop(kSame, kQuiet));
}
