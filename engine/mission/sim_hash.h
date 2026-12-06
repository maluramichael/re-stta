// Prüfsumme des Spielzustands im Einsatz für den Test auf Determinismus (seit der Vorbereitung von Welle 9,
// Entscheidung 13.43; eingefroren, Umsetzung w9-zeitraffer in mission/sim_hash.cpp, Platzhalter liefert 0).
//
// Gleiche Saat und gleiche Eingabe je Tick ergeben in Echtzeit, im Zeitraffer, kopflos und in der Wiederholung
// denselben Wert. Eingerechnet werden alle Felder der Logik jeder Einheit (Kennung, Typ, Flags, Lage, Richtung,
// Geschwindigkeit, Gesundheit, Zustand, Auftrag, Ziel, Waffenplätze), nicht die Zwischenbilder; dazu der Zustand des
// Zufalls und die Zahl der Ereignisse seit dem Start. Gleitkommazahlen gehen mit ihrem Bitmuster ein.
//
// Debug-Befehl "simhash" (angemeldet in app/mission_systems.cpp): Zeilen "simhash: <16 Hexziffern>", "tick: N".
#pragma once

#include "game/units/unit.h"

#include <cstdint>

namespace restta::mission {

uint64_t sim_hash(const game::units::UnitList& units, uint32_t rng_state, uint64_t events_total);

}  // namespace restta::mission
