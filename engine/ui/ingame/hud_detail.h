// Gemeinsame Helfer der Teile des HUD (hud.cpp, hud_input.cpp, hud_draw.cpp, hud_debug.cpp, talking_head.cpp); nur
// für ui/ingame.
#pragma once

#include "core/log.h"
#include "game/units/unit.h"
#include "ui/canvas.h"
#include "ui/frame_widget.h"

#include <array>
#include <string>
#include <vector>

namespace restta::ui::ingame::hud_detail {

using render::kWhite;
// Kinobalken: Höhe Zustand · 64 (0x55c6a0).
inline constexpr float kLetterboxHeight = 64.0f;
inline constexpr float kTickSeconds = 1.0f / 30.0f;

// Box mit der Kennung id, nullptr ohne.
const FrameBox* find_in(const std::vector<FrameBox>& boxes, int id);
// Box b in das Rechteck dst (nur mit Textur).
void draw_box_in(Canvas& canvas, const FrameBox& b, const RectF& dst, Argb colour);
// printf in einen String (höchstens 511 Zeichen).
std::string format(const char* fmt, ...) RESTTA_PRINTF(1, 2);
// Kennungen mit Komma getrennt, "-" ohne.
std::string id_list(const std::vector<game::units::UnitId>& ids);
// Platz eines Knopfs der Gruppe g (0..2): sechs Plätze der Reihe und der rechte Platz (slots_dispatch_6_plus_1_4ace30;
// Lage der PB-Zeilen in hud.b2d: slot_1..6 und slot_19 in Reihe 1).
std::array<int, 7> group_slots(int g);  // places of squad g: six troopers and a specialist
// Platz der Waffe in der Hand: Unit::active_weapon, wenn belegt, sonst der erste belegte, -1 ohne. Dieselbe Regel wie
// game::WeaponSystem::active_slot (im Original Bit 0 von +0x24 der Antwort auf 0x247, entry_flag1_or_minus1_4ab320).
int hand_slot(const game::units::Unit& u);
// Munition durch den Höchstvorrat beim Ausrüsten; unbegrenzt oder ohne Höchstwert 1, 0 ohne Waffe.
float ammo_share(const game::units::WeaponState& w);

}  // namespace restta::ui::ingame::hud_detail
