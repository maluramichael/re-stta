// Bildschirmmodus als reiner Datentyp ohne Betriebssystem (Vorbereitung Welle 4, architektur.md 2).
//
// Herausgelöst aus platform/platform.h, damit der Nicht-GL-Teil des Renderers (render/display.h: Reihenfolge der
// Modusliste wie das Original) den Typ kennt, ohne die Plattformschnittstelle einzubinden. platform/platform.h bindet
// diesen Header ein; für Nutzer der Plattform ändert sich nichts.
#pragma once

namespace restta::platform {

// Bildschirmmodus für Optionsmenü und Vollbild (docs/engine/renderer.md R9, XP: EnumDisplaySettings).
struct DisplayMode {
    int width = 0;
    int height = 0;
    int bits = 0;  // Farbtiefe
    int hz = 0;    // 0 = unbekannt
};

}  // namespace restta::platform
