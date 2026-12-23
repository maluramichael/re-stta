// Marks for ScriptSignal (text) of the script C1M2, decision 13.27 d (mission/scripts/c1m2.h).
#pragma once

#include <string_view>

namespace restta::mission::scripts {

// Ausgehend (das Skript sendet; ohne eigene Art in game/events.h):
// Den Modus der Wanzenlöcher (computer_state3_send_353_4b2d30) schickt das Skript mit mission::kSignalBugholeMode
// (mission/bugholes.h, a = Datei-id 3, b = Modus 1 alarmiert).
// Dinge der Umgebung in Zustand 4 (nur Darstellung): a = Art (Instanz 0xef Überflug, 0x7b Leuchtkörper, Effekt 0x23
// oder 0x24 Explosion), pos = Ort, value = Größe (nur Explosion).
inline constexpr std::string_view kSignalC1m2Ambient = "c1m2_ambient";
// Kartenobjekt zeigen bzw. verbergen, wenn das Skript keine Welt hat (Tests): a = 0 Klasse "Strange Asthetic Th",
// 1 Instanz "c1m2DamRet2", b = 1 verbergen, 0 zeigen. Mit Welt setzt das Skript world::kInstanceHidden selbst.
inline constexpr std::string_view kSignalC1m2Instance = "c1m2_instance";

// Eingehend (ohne eigene Art): 0x1c14 Überflug zu Ende (Instanz 0xef, angelegt über kSignalC1m2Ambient). Gilt für
// C1M2 und C1M3 (dieselbe Nachricht an jede Mission); niemand sendet sie bisher, das Skript liest sie nur.
inline constexpr std::string_view kSignalFlybyEnd = "flyby_end";

}  // namespace restta::mission::scripts
