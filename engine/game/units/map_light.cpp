// Licht der Karte für die Laufzeiteinheiten (Belege in map_light.h).
#include "game/units/map_light.h"

#include "core/files.h"

#include <algorithm>
#include <cmath>

namespace restta::game::units {

namespace {

// Leveltabelle 0x596478, Felder +0x04 (Name) und +0x28..+0x30.
constexpr LevelLight kLevelLights[] = {
    {"C1M1A", {0.0f, 0.0f, 0.0f}},          // 0
    {"C1M1D", {0.0f, 0.0f, 0.0f}},          // 1
    {"C1M1B", {0.0f, 0.0f, 0.0f}},          // 2
    {"C1M1C", {0.0f, 0.0f, 0.0f}},          // 3
    {"C1M2", {-28.0f, -34.0f, -129.0f}},    // 4
    {"C1M3", {-28.0f, -34.0f, -129.0f}},    // 5
    {"C1M4", {-133.0f, -99.0f, -111.0f}},   // 6
    {"C1M5", {-94.0f, -95.0f, -99.0f}},     // 7
    {"C1M6", {-63.0f, -59.0f, -64.0f}},     // 8
    {"C1M7", {36.0f, 7.0f, -5.0f}},         // 9
    {"C2M1", {-44.0f, -52.0f, -36.0f}},     // 10
    {"C2M2", {-54.0f, -37.0f, -21.0f}},     // 11
    {"C2M3", {-46.0f, -66.0f, -142.0f}},    // 12
    {"C2M4", {-66.0f, -77.0f, -89.0f}},     // 13
    {"C2M5", {-20.0f, -19.0f, -24.0f}},     // 14
    {"C2M6", {-10.0f, -31.0f, -42.0f}},     // 15
    {"C2M7", {-90.0f, -78.0f, -78.0f}},     // 16
    {"C3M1", {-11.0f, -25.0f, -20.0f}},     // 17
    {"C3M2", {-13.0f, -9.0f, -10.0f}},      // 18
    {"C3M3", {-33.0f, -46.0f, -72.0f}},     // 19
    {"C3M4", {-68.0f, -87.0f, -117.0f}},    // 20
    {"C3M5", {-55.0f, -70.0f, -53.0f}},     // 21
    {"C3M6", {-65.0f, -72.0f, -82.0f}},     // 22
    {"C3M7", {-24.0f, -54.0f, -26.0f}},     // 23
    {"ENDGAME", {-65.0f, -72.0f, -82.0f}},  // 24
};

// Licht der Welt je Level: Leveltabelle 0x596478 + i · 0xc8, +0x34 Grundfarbe, +0x40 Sonnenfarbe, +0x4c Lage der
// Sonne (Datentest gegen die Exe).
constexpr LevelSceneLight kSceneLights[] = {
    {"C1M1A", {109.0f, 111.0f, 101.0f}, {70.0f, 70.0f, 90.0f}, {24610.0977f, 39094.2656f, 16150.8252f}},
    {"C1M1D", {109.0f, 111.0f, 101.0f}, {70.0f, 70.0f, 90.0f}, {24610.0977f, 39094.2656f, 16150.8252f}},
    {"C1M1B", {109.0f, 111.0f, 101.0f}, {100.0f, 80.0f, 100.0f}, {24610.0977f, 39094.2656f, 16150.8252f}},
    {"C1M1C", {109.0f, 111.0f, 101.0f}, {70.0f, 70.0f, 90.0f}, {42460.5469f, 14025.8926f, 17368.2012f}},
    {"C1M2", {75.0f, 100.0f, 109.0f}, {50.0f, 50.0f, 90.0f}, {33290.9805f, 29494.0312f, 16651.2168f}},
    {"C1M3", {75.0f, 100.0f, 109.0f}, {50.0f, 50.0f, 90.0f}, {31016.3262f, 30230.8906f, 17348.709f}},
    {"C1M4", {131.0f, 148.0f, 134.0f}, {140.0f, 140.0f, 100.0f}, {32276.2305f, 26878.3125f, 18586.5f}},
    {"C1M5", {158.0f, 173.0f, 125.0f}, {150.0f, 150.0f, 150.0f}, {36690.6367f, -24315.0742f, 16484.9941f}},
    {"C1M6", {164.0f, 171.0f, 160.0f}, {180.0f, 180.0f, 100.0f}, {32153.9707f, -27680.1992f, 18373.9297f}},
    {"C1M7", {118.0f, 120.0f, 76.0f}, {0.0f, 0.0f, 0.0f}, {100.0f, 100.0f, 100.0f}},
    {"C2M1", {172.0f, 172.0f, 195.0f}, {100.0f, 100.0f, 150.0f}, {26510.2871f, -36354.8242f, 15637.5615f}},
    {"C2M2", {150.0f, 127.0f, 125.0f}, {120.0f, 80.0f, 80.0f}, {100.0f, 100.0f, 100.0f}},
    {"C2M3", {45.0f, 45.0f, 50.0f}, {80.0f, 80.0f, 80.0f}, {100.0f, 100.0f, 100.0f}},
    {"C2M4", {182.0f, 178.0f, 166.0f}, {80.0f, 80.0f, 80.0f}, {35322.3633f, -26190.0938f, 17336.498f}},
    {"C2M5", {160.0f, 175.0f, 176.0f}, {80.0f, 60.0f, 80.0f}, {35712.418f, -27745.4824f, 14662.207f}},
    {"C2M6", {132.0f, 97.0f, 68.0f}, {80.0f, 70.0f, 60.0f}, {32391.166f, 30698.7363f, 16277.915f}},
    {"C2M7", {144.0f, 142.0f, 146.0f}, {60.0f, 60.0f, 60.0f}, {32326.7812f, -26444.8672f, 18941.3906f}},
    {"C3M1", {52.0f, 69.0f, 46.0f}, {0.0f, 0.0f, 0.0f}, {100.0f, 100.0f, 100.0f}},
    {"C3M2", {162.0f, 161.0f, 184.0f}, {0.0f, 0.0f, 0.0f}, {30449.0586f, 32211.7695f, 16176.4385f}},
    {"C3M3", {150.0f, 136.0f, 102.0f}, {100.0f, 100.0f, 90.0f}, {34106.1484f, -24974.332f, 17654.1113f}},
    {"C3M4", {150.0f, 107.0f, 67.0f}, {80.0f, 80.0f, 80.0f}, {32148.3965f, -29735.7734f, 16305.4004f}},
    {"C3M5", {200.0f, 185.0f, 202.0f}, {0.0f, 0.0f, 0.0f}, {100.0f, 100.0f, 100.0f}},
    {"C3M6", {186.0f, 153.0f, 106.0f}, {80.0f, 80.0f, 80.0f}, {100.0f, 100.0f, 100.0f}},
    {"C3M7", {78.0f, 57.0f, 39.0f}, {0.0f, 0.0f, 0.0f}, {100.0f, 100.0f, 100.0f}},
    {"ENDGAME", {217.0f, 153.0f, 106.0f}, {80.0f, 80.0f, 80.0f}, {100.0f, 100.0f, 100.0f}},
};

constexpr float kTargetCentre = 120.0f;       // 0x55c51c
constexpr float kTargetContrast = 0.627451f;  // 0x55ca18 (160 / 255)

// Kanal wie object_sample_rgb_4970c0: unter 0 oder NaN 0 (FCOMP/TEST AH,0x41), ab 255 255.0.
float clamp_channel(float v) {
    if (!(v > 0.0f)) return 0.0f;
    return v >= 255.0f ? 255.0f : v;
}

}  // namespace

std::span<const LevelSceneLight> level_scene_lights() {
    return kSceneLights;
}

const LevelSceneLight* level_scene_light(std::string_view level) {
    for (const LevelSceneLight& l : kSceneLights)
        if (files::iequals(l.level, level)) return &l;
    return nullptr;
}

std::span<const LevelLight> level_lights() {
    return kLevelLights;
}

const LevelLight* level_light(std::string_view level) {
    for (const LevelLight& l : kLevelLights)
        if (files::iequals(l.level, level)) return &l;
    return nullptr;
}

vec3 map_light_sample(uint32_t ground_argb, vec3 offset) {
    const float r = static_cast<float>((ground_argb >> 16) & 0xff);
    const float g = static_cast<float>((ground_argb >> 8) & 0xff);
    const float b = static_cast<float>(ground_argb & 0xff);
    return {clamp_channel(r + offset.x), clamp_channel(g + offset.y), clamp_channel(b + offset.z)};
}

vec3 map_light_target(uint32_t ground_argb, vec3 offset) {
    const vec3 c = map_light_sample(ground_argb, offset);
    return {(c.x - kTargetCentre) * kTargetContrast + kTargetCentre,
            (c.y - kTargetCentre) * kTargetContrast + kTargetCentre,
            (c.z - kTargetCentre) * kTargetContrast + kTargetCentre};
}

vec3 map_light_approach(vec3 current, vec3 target, float step) {
    const vec3 d = target - current;
    const float m = std::max(std::fabs(d.x), std::max(std::fabs(d.y), std::fabs(d.z)));
    if (!(m > step)) return target;
    const float k = step / m;
    return {clamp_channel(current.x + d.x * k), clamp_channel(current.y + d.y * k), clamp_channel(current.z + d.z * k)};
}

}  // namespace restta::game::units
