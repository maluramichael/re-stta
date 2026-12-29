// What UnitDrawer counts in a frame (debug command, tests).
#pragma once

#include "game/units/unit.h"
#include "game/units/unit_anim_table.h"

#include <cstdint>
#include <optional>
#include <string>

namespace restta::game::units {

struct UnitDrawStats {
    uint32_t units = 0;         // Einheiten in der Liste
    uint32_t drawn = 0;         // gezeichnet
    uint32_t culled = 0;        // von der Sichtpyramide verworfen
    uint32_t hidden = 0;        // UnitHidden
    uint32_t no_model = 0;      // ohne geladenes Modell (nicht vorbereitet oder Datei fehlt)
    uint32_t polygons = 0;      // vom Sink angenommen (Modelle, Waffen, Markierungen)
    uint32_t rejected = 0;      // vom Sink abgelehnt
    uint32_t weapons = 0;       // gezeichnete Waffenmodelle
    uint32_t markers = 0;       // Auswahlmarkierungen
    uint32_t nodes_hidden = 0;  // Knoten nah an der Kamera (render::MeshDrawStats)
    uint32_t nodes_faded = 0;
    // Seit Welle 7: ohne eigenes Modell, weil das Original keins zeichnet (NoModelReason); nicht in no_model.
    uint32_t no_own_model = 0;
    uint32_t parts = 0;  // weitere Teile von Strukturen (Twin80)
    UnitDrawStats& operator+=(const UnitDrawStats& o);
};

// Zählung je Typ (Debug, Tests).
struct UnitTypeCount {
    TypeId type = kNoType;
    uint32_t count = 0;
    std::optional<NoModelReason> reason;  // gesetzt bei ohne eigenes Modell
};

}  // namespace restta::game::units
