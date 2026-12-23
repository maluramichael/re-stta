// Licht der Karte für die Laufzeiteinheiten (object_sample_rgb_4970c0, obj_fade_497250, color_approach_544dd0):
// Versatz der Farbe je Level und die Rechnung aus Bodenfarbe und Versatz. Gehört zum Zeichnen der Einheiten
// (game/units/unit_draw.h); Datentest in tests/game/test_unit_draw.cpp.
#pragma once

#include "core/math.h"

#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string_view>

namespace restta::game::units {

// Licht der Karte (object_sample_rgb_4970c0)
// Versatz der Farbe je Level: Leveltabelle 0x596478 + i · 0xc8, Felder +0x28, +0x2c, +0x30 (float, Skala 0..255),
// beim Start nach 0x5b7f28 kopiert; object_sample_rgb_4970c0 und obj_fade_497250 addieren ihn zur Bodenfarbe.
struct LevelLight {
    std::string_view level;  // +0x04
    vec3 offset;
};
inline constexpr uint32_t kLevelTableAddress = 0x596478;
inline constexpr uint32_t kLevelEntryBytes = 0xc8;
inline constexpr uint32_t kLevelLightOffset = 0x28;
std::span<const LevelLight> level_lights();             // 25 Einträge in Reihenfolge der Leveltabelle
const LevelLight* level_light(std::string_view level);  // ohne Groß-/Kleinschreibung, nullptr ohne

// Farbe am Ort aus Bodenfarbe und Versatz wie object_sample_rgb_4970c0: je Kanal (Bodenfarbe + Versatz), unter 0
// (und NaN) 0, ab 255 255.0.
vec3 map_light_sample(uint32_t ground_argb, vec3 offset);
// Ziel der Angleichung je Tick wie color_approach_544dd0 mit Farbe: map_light_sample, dann (c - 120) · 0.627451 + 120
// (0x55c51c, 0x55ca18).
vec3 map_light_target(uint32_t ground_argb, vec3 offset);
// Ein Schritt der Angleichung: jeder Kanal höchstens um step, bezogen auf den größten Unterschied (Richtung bleibt);
// ist der größte Unterschied höchstens step, gleich das Ziel (color_approach_544dd0; Zusammenfassung des Nachbaus).
vec3 map_light_approach(vec3 current, vec3 target, float step);
inline constexpr float kMapLightStep = 10.0f;  // obj_fade_497250

// Licht der Welt je Level (Leveltabelle 0x596478 + i · 0xc8, Kopf von unit_draw.h, "Seit Welle 10"), Kanäle 0..255.
struct LevelSceneLight {
    std::string_view level;  // +0x04
    vec3 object_colour;      // +0x34 Grundfarbe der Objekte ohne eigene Farbe
    vec3 sun_colour;         // +0x40
    vec3 sun_position;       // +0x4c, Richtung zur Sonne (nicht normiert)
};
inline constexpr uint32_t kLevelObjectColourOffset = 0x34;
inline constexpr uint32_t kLevelSunColourOffset = 0x40;
inline constexpr uint32_t kLevelSunPositionOffset = 0x4c;
std::span<const LevelSceneLight> level_scene_lights();  // 25 Einträge in Reihenfolge der Leveltabelle
// Ohne Groß-/Kleinschreibung, nullptr ohne.
const LevelSceneLight* level_scene_light(std::string_view level);

// Licht der Karte (Kopf von unit_draw.h). ground: Bodenfarbe 0xAARRGGBB am Punkt, wenn er über dem Boden liegt (Höhe +
// radius > z, terrain_color_at_545150), sonst leer (die Farbe bleibt). In der Engine aus world::World
// (Heightfield::colour_at und Bodenhöhe). offset: Versatz des Levels (level_light(name)->offset). scene:
// level_scene_light(name); nullptr: ohne Sonne, Objekte mit der Grundfarbe aus set_lighting.
struct MapLight {
    std::function<std::optional<uint32_t>(vec3 point, float radius)> ground;
    vec3 offset;
    const LevelSceneLight* scene = nullptr;
};

}  // namespace restta::game::units
