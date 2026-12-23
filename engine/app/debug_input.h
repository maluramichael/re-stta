// Eingabebefehle der Debug-Schnittstelle (app/debug_console.h, docs/engine.md Abschnitt Debug-Schnittstelle),
// angemeldet von app/debug_engine.cpp:
//   click NAME|ID|X,Y [right]     Klick wie --click; NAME und ID über ui zur Mitte aufgelöst
//   drag X1,Y1 X2,Y2 [left|right] [SCHRITTE]   Ziehen, je Schritt ein Tick mit MouseMove und MouseDelta
//   key NAME [TICKS]              Taste wie --key (key_from_name), TICKS Ticks gehalten (Vorgabe 1)
//   shot PFAD                     Rückpuffer als PNG
#pragma once

#include "app/debug_console.h"
#include "core/debug_commands.h"

namespace restta::render {
class Renderer;
}

namespace restta::app {

// Was die Eingabebefehle und waitfor ui von der Engine brauchen; alle drei leben so lange wie die Konsole.
struct DebugInputContext {
    DebugConsole& con;
    const debug::Registry& registry;
    const render::Renderer& renderer;
};

// Meldet click, drag, key und shot in dieser Reihenfolge an.
void add_input_commands(debug::Registry& r, const DebugInputContext& ctx);

}  // namespace restta::app
