// Nachrichten der Missionsskripte an Wanzenlöcher (mission::Bugholes::control, Belege in mission/bugholes.h).
#pragma once

#include "core/math.h"
#include "game/units/unit_types.h"

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace restta::mission {

// Nachricht 0x353 eines Missionsskripts an alle Löcher mit einer Datei-id (computer_state3_send_353_4b2d30, C1M2 an
// Knoten SS2): ScriptSignal mit diesem Text, a = Datei-id (+0x04), b = HoleMode. Bugholes::tick wertet sie aus; eine
// Marke für alle Level statt einer je Level (Entscheidung 13.27 a).
inline constexpr std::string_view kSignalBugholeMode = "bughole_mode";

// Nachrichten an die Löcher einer Datei-id als BugholeControl::b (neben den Modi 0 bis 2 für 0x353), Nummern wie in
// entry_b5_message_439d20.
inline constexpr int32_t kHoleMsgUnitAtHole = 0x113;  // C1M6 (id 4): neue Einheit vom Typ value am Loch (UNIMAN)
inline constexpr int32_t kHoleMsgSpawn = 0x341;       // einen Bug erzeugen, value = Typ (0: nach den Regeln)
inline constexpr int32_t kHoleMsgActivate = 0x342;
inline constexpr int32_t kHoleMsgDeactivate = 0x343;
inline constexpr int32_t kHoleMsgWake = 0x344;      // Schlaf aus, Modus speziell, Ausbruch
inline constexpr int32_t kHoleMsgTime = 0x345;      // value = Takt im Modus speziell in ms
inline constexpr int32_t kHoleMsgCount = 0x346;     // value = Zahl im Modus speziell
inline constexpr int32_t kHoleMsgDestroy = 0x348;   // Abbau
inline constexpr int32_t kHoleMsgMode = 0x353;      // value = Modus
inline constexpr int32_t kHoleMsgDormant = 0x358;   // value != 0: schläft, 0: wach ohne Ausbruch (C1M4)
inline constexpr int32_t kHoleMsgImmune = 0x35b;    // value != 0: nimmt keinen Schaden (C1M5)
inline constexpr int32_t kHoleMsgRetreat = 0x35c;   // die Bugs des Lochs zurück zum Loch (C1M6)
inline constexpr int32_t kHoleMsgTankerTo = 0x35e;  // den Tanker des Lochs nach pos schicken (C2M1)
// Zusatz zu b, wenn das Original nur ein Loch der Datei-id kennt (mehrere Knoten mit derselben bh-Datei):
inline constexpr int32_t kHoleOnlyFirst = 0x10000;  // das erste nicht zerstörte (C3M1, computer_spawn_markers_4d48f0)
// das zuletzt angelegte (C2M1: computer_register_units_352_4ce980 trägt je Datei-id ein Loch ein, das spätere
// überschreibt; Reihenfolge der Einheitenliste wie beim Anlegen vermutet)
inline constexpr int32_t kHoleOnlyLast = 0x20000;
inline constexpr game::units::TypeId kTankerBugType = 0x19;   // ST_UNIT_TYPE_BUG_TANKER (fn_43c3a0)
inline constexpr float kTankerOffset = 16.0f;                 // 0x55c568: Abstand des Tankers vom Loch
inline constexpr int32_t kConsortHoleId = 5;                  // c3m4_consort_bug_holes_4dfc30: Datei-id der Löcher
inline constexpr size_t kConsortHoles = 3;                    // dort höchstens drei
inline constexpr game::units::TypeId kConsortBugType = 0x12;  // c3m4_send_341_random_consort_4dfcd0

// Nachricht an die Löcher einer Datei-id: Modus 0 bis 2 oder kHoleMsg..., dazu kHoleOnlyFirst bzw. kHoleOnlyLast;
// value ist der Wert der Nachricht, pos das Ziel (nur kHoleMsgTankerTo).
struct HoleMessage {
    int32_t what = 0;
    float value = 0.0f;
    vec3 pos;
};

}  // namespace restta::mission
