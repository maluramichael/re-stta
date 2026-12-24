// Die zwei Teile der Effekttabelle 0x597c78 (Aufbau und Quelle in audio/sound_tables.cpp). effect_table() fügt sie
// am Stück zusammen.
#pragma once

#include "audio/sound_tables.h"

#include <array>

namespace restta::audio {

// Effekte 0 bis 396: Front End, Einsätze und Sprecherprofile.
inline constexpr int kMissionEffectCount = 397;
// Effekte 397 bis 811: Soldaten, Waffen, Bugs, Fahrzeuge, Bauten und Umgebung.
inline constexpr int kUnitEffectCount = kEffectCount - kMissionEffectCount;

extern const std::array<EffectDef, kMissionEffectCount> mission_effects;  // sound_effects_missions.cpp
extern const std::array<EffectDef, kUnitEffectCount> unit_effects;        // sound_effects_units.cpp

}  // namespace restta::audio
