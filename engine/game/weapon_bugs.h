// Werte der Waffen der Bugs ohne Treffsicherheitswurf und der Explosion des Cherrybombers (Stand wie
// game/weapon_table.cpp: Nvidia).
#pragma once

#include <bit>
#include <cstdint>

namespace restta::game {

// Gaswolke des Cherrybombers (Klasse 0xa9, entry_a9_message_45c2c0, Typ 152 BUGFART): 0x23f meldet "in Reichweite" bis
// RANGE der Waffe mal 0x55c3f4 = 0.7 (FMUL bei 0x45c44f), 0x23c stößt Teilchen wie die Flammen aus, Radius +0x68 =
// 3.0 (MOV bei 0x45c3ab). Kein Wurf, kein Kegel, kein Takt.
inline constexpr int32_t kBugGasClass = 0xa9;
inline constexpr float kBugGasRangeFactor = std::bit_cast<float>(0x3f333333u);
inline constexpr float kBugGasRadius = 3.0f;
// Blitz des Consorts: Der Strahl wird in Stücken von 0x55c340 = 3 m gezogen (line_subdivide_45c7b0), an jedem Knick
// springt er auf die nächste Einheit (nearest_unit_cb_45c700, ohne Rücksicht auf die Partei), höchstens 4 Einheiten
// (vier Plätze +0x40). Jede nimmt den vollen Schaden je Sekunde (entry_aa_message_45cdd0 Nachricht 0x213).
inline constexpr float kSparkSegment = 3.0f;
inline constexpr int kSparkForks = 3;  // neben dem Ziel
// Schleim der Larve: Der Zähler wächst je Sekunde um 0x55c6b0 = 56 und trifft bei 28 - 1
// (beam_quad_draw_expire_460cb0, PUSH 0x1c bei 0x4611e5).
inline constexpr float kPhlegmFlightSeconds = 27.0f / 56.0f;
// Cherrybomber (Typ 17, Klasse 0x8f, entry_8f_message_444bf0): Beim Tod wählt Zustand 0xb mit rand() % 5 die Animation,
// 0 "death1", 1 "death2", sonst "attack2". Deren Ende (anim_event_444a60 Fall 8) schickt 0x360: Er wird durch ein
// Objekt Typ 151 BUGEXPLODE (Klasse 0xa8) ersetzt, das beim Anlegen allen Einheiten im Umkreis RANGE schadet
// (grid_push_away_45ba30). Die Engine legt kein Objekt an. ABWEICHUNG: Die Leiche zeigt "death1" statt "attack2".
inline constexpr int32_t kCherrybomberType = 0x11;
inline constexpr int32_t kBugExplosionType = 151;
inline constexpr int kBurstRoll = 5;
inline constexpr int kBurstFrom = 2;  // rand() % 5 >= 2
// Länge von "attack2" aus export/pows/cchem.pdo (ohne Modell).
inline constexpr float kBurstSeconds = 2.0f;

}  // namespace restta::game
