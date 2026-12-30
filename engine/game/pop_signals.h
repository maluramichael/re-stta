// How a mission script and the pop-up targets of game::WeaponSystem talk, without knowing each other.
#pragma once

#include <string_view>

namespace restta::game {

// Marken in GameEvent::text für EventKind::ScriptSignal, über die ein Missionsskript die Klappziele steuert, ohne
// WeaponSystem zu kennen (mission::ScriptHost hat dafür keinen Weg): a = Typ, b = 0 oder 1. WeaponSystem liest sie im
// nächsten Tick (Phase C nach dem Skript in Phase D).
inline constexpr std::string_view kSignalPopRaise = "poptarget.raise";    // 0x23b, send_23b_to_computer_type_4e8ae0
inline constexpr std::string_view kSignalPopEnable = "poptarget.enable";  // 0x241, send_241_to_computer_type_4e8b50
// 0x242 (value = Faktor): Gesundheit der Klappziele des Typs a mal Faktor. C1M1A schickt sie beim Anlegen mit 0,08 an
// Rot und 0,065 an Blau (c1m1a_find_special_units_4e81b0); der Text ist der der Marke in mission/scripts/c1m1a.h.
inline constexpr std::string_view kSignalPopScale = "poptarget_242";
// Marke des Klappziels bei falscher Waffe (Nachricht 0x932 an die Mission): unit = Ziel, other = Schütze, a = 0x932,
// b = Waffentyp.
inline constexpr std::string_view kSignalPopWrongWeapon = "poptarget.wrong_weapon";

}  // namespace restta::game
