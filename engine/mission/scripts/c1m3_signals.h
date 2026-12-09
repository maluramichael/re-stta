// Marken für ScriptSignal (Text) des Skripts C1M3, Entscheidung 13.27 d (mission/scripts/c1m3.h).
#pragma once

#include <string_view>

namespace restta::mission::scripts {

// Ausgehend (ohne eigene Art in game/events.h):
// Lagerfeuer i (send_1c13_light_4b4ae0 und spawn_smoke_c1m3_4b4910): a = i, pos = Feuer, value = Lichtweite.
inline constexpr std::string_view kSignalC1m3Fire = "c1m3_fire";
// Hindernis im Wegnetz (net_object_add_489930 an Feuer 3 und 4, Radius 3.0): pos, value = Radius.
inline constexpr std::string_view kSignalC1m3Obstacle = "c1m3_obstacle";
// Platz aus der Sequenz c1m3init ("Trooper%02d", 0x24b an die Einheit): unit, a = Nummer.
inline constexpr std::string_view kSignalC1m3Place = "c1m3_place";
// Ereignissymbol über einem Verwundeten (world_icon_add_4948e0 Art 2), a = Platz 0..5, b = 1 an, 0 weg, unit, pos.
inline constexpr std::string_view kSignalC1m3Icon = "c1m3_icon";
// Zeiger (list_entry_add_4f9b40): a = 0..2 Plasma-Bug, 3 Lager (Feuer 3); b = 1 zeigen, 0 verbergen; unit, pos.
inline constexpr std::string_view kSignalC1m3Pointer = "c1m3_pointer";
// Verwundeter schließt sich dem Strike-Team an (unit_slot_assign_4f1fa0): unit.
inline constexpr std::string_view kSignalC1m3Join = "c1m3_join";
// Uhr der Taktikkarte (set_view_params_4f9ce0, send_b1d_via_5b7efc_4f9d90): value = Sekunden, b = 1 läuft, 0 steht.
inline constexpr std::string_view kSignalC1m3Timer = "c1m3_timer";
// Explosion bzw. Leuchtkörper wie C1M2 (Art in a, pos, value).
inline constexpr std::string_view kSignalC1m3Ambient = "c1m3_ambient";
// Eingehend nur "flyby_end" (kSignalFlybyEnd in c1m2.h, 0x1c14, nur Logzeile).

}  // namespace restta::mission::scripts
