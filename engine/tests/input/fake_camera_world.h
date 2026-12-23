// Attrappe der Welt für die Tests der Kamerasteuerung (input/camera_control.h) und der Eingabe im Einsatz.
#pragma once

#include "input/camera_control.h"

#include <cstdint>
#include <vector>

namespace camera_test {

// Gruppen 0..count-1, Richtung je Gruppe, follow zählt Aufrufe, merkt sich die Argumente und setzt den Augpunkt wie
// eine Kreisbahn (für die Tests genügt: Augpunkt = Ziel + (0, 0, Abstand)).
struct FakeCameraWorld : restta::input::CameraWorld {
    int count = 2;
    std::vector<restta::vec3> directions{{0, 1, 0}, {1, 0, 0}};
    int follow_calls = 0;
    uint32_t last_flags = 0;
    int last_group = -2;
    double last_dt = -1;  // noch kein follow

    int next_group(int current, bool& created) override {
        if (count == 0) {
            count = 1;
            created = true;
            return 0;
        }
        return current + 1 < count ? current + 1 : 0;
    }
    bool group_direction(int group, restta::vec3& out) const override {
        if (group < 0 || group >= static_cast<int>(directions.size())) return false;
        out = directions[static_cast<size_t>(group)];
        return true;
    }
    void follow(restta::input::CameraPose& pose, uint32_t flags, int group, double dt) override {
        ++follow_calls;
        last_flags = flags;
        last_group = group;
        last_dt = dt;
        pose.eye = pose.target + restta::vec3{0, 0, pose.distance};
    }
};

}  // namespace camera_test
