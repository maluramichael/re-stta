// Widget-Bäume für die Debug-Schnittstelle (docs/engine.md, Abschnitt Debug-Schnittstelle): Auflisten (Befehl ui) und
// Auflösen eines Namens oder einer Kennung zu einem Klickpunkt (Befehle click und waitfor ui).
//
// Reine Logik über ui::UiRoot, ohne Renderer (getestet in tests/ui/test_debug_ui.cpp). Welche Ebenen es gibt, sagt die
// Engine (app/debug_console.h); ein Bildschirm des Front Ends ist eine Ebene, der Ladebildschirm eine weitere, später
// das HUD.
//
// Namen: Ein Widget speichert die Kennung (+0x10 im Original). Für die Anzeige hält Button den Steuernamen der PB-Zeile
// (Button::control_name) und FrameWidget den Rahmennamen (FrameWidget::frame_name), gesetzt von build_frame_widget.
#pragma once

#include "ui/widget.h"

#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::ui {

// Eine Ebene (ein Widget-Baum), oberste zuerst in der Liste, die die Engine liefert.
struct DebugLayer {
    std::string title;             // z.B. "Front End 0x31 TrainingSelectScreen"
    const UiRoot* root = nullptr;
    bool input = false;            // bekommt die Eingabe des Takts; nur hier wirkt ein Klick
    bool closing = false;          // schließt gerade (die Verwaltung gibt ihr keine Eingabe mehr)
};

// Ein Knoten des Baums in Baumreihenfolge (Elter vor den Kindern).
struct DebugNode {
    const Widget* widget = nullptr;
    int depth = 0;           // 0 = Kind der Wurzelgruppe
    std::string type;        // Button, EditBox, FrameWidget, Group, Widget
    int id = -1;
    std::string name;        // Steuername bzw. Rahmenname, leer ohne
    RectF rect;              // Wurzelkoordinaten (logische Pixel)
    bool visible = true;     // selbst und alle Eltern sichtbar
    bool enabled = true;     // selbst und alle Eltern aktiv (sonst trifft der Zeiger nicht, 0x4047b0)
    bool focus = false, hover = false;
    std::string state;       // Knopf: normal, hover, pressed; sonst leer
    std::string label;       // Text eines Eingabefelds (cp1252), sonst leer
};

std::vector<DebugNode> debug_nodes(const UiRoot& root);
std::string debug_type_name(const Widget& w);
std::string debug_widget_name(const Widget& w);

// Ergebnis der Auflösung für click.
struct ClickPoint {
    bool ok = false;
    int x = 0, y = 0;              // logische Pixel (ganzzahlig wie der Spielcursor)
    const Widget* widget = nullptr;
    size_t layer = 0;              // Index in layers
    std::string error;             // bei !ok: warum nicht
};

// target: Kennung (dezimal oder 0x..) oder Name (Steuername oder Rahmenname, ohne Groß-/Kleinschreibung). Gesucht wird
// in allen Ebenen von vorn; geklickt werden darf nur ein Widget, das sichtbar und aktiv ist, auf der Ebene mit Eingabe
// liegt, deren Bildschirm nicht schließt, und an dessen Punkt der Treffertest der Ebene (UiRoot::hit_test) genau dieses
// Widget liefert (ein Rahmen ist darum nie anklickbar). Punkt: die Mitte des Rechtecks (abgerundet); ist sie
// verdeckt, der erste treffende Punkt eines 7x7-Rasters im Rechteck. Gibt es mehrere passende Widgets, gewinnt das erste klickbare; sonst
// nennt error den Grund beim ersten gefundenen (nicht gefunden, unsichtbar, inaktiv, verdeckt, Ebene ohne Eingabe,
// Bildschirm schließt).
ClickPoint resolve_click(std::span<const DebugLayer> layers, std::string_view target);

}  // namespace restta::ui
