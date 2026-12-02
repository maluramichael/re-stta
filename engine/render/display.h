// Anzeige ohne OpenGL (docs/engine/renderer.md 3.10, logischer Teil von Arbeitspaket R9): logische Größe der
// Spielfläche (640x480 im Front End, sonst Benutzermodus), Briefkasten-Rechteck im Fenster, Umrechnung zwischen
// logischen Koordinaten und Fensterpixeln, Reihenfolge der Modusliste wie im Original.
//
// Belege:
// - SPPD_Modify (modify_100033f0, D3D.dll): ohne Flag 0x20 gehen Breite, Höhe und ihre Kehrwerte als float an das
//   Ansichtsobjekt (+0x10 Breite, +0x14 Höhe, +0x18 1/Breite, +0x1c 1/Höhe); daran hängen alle Bildschirmansichten.
// - Front End: game_init STTA 0x401e70 setzt 640 x 480 mit Flags 0x83 (renderer.md 3.10).
// - Modusliste: display_mode_compare_10006670 sortiert nach Farbtiefe, dann Breite, dann Höhe (vorzeichenlos);
//   SPPD_GetDisplayMode (get_display_mode_10003f00) liefert den i-ten Eintrag der sortierten Liste.
// - Briefkasten: im Original nicht vorhanden (Rückpuffer in Spielgröße, Blt in den Client-Bereich); der Nachbau
//   zeigt im Vollbild das Bild 4:3 mittig mit schwarzem Rand (#3248, src/d3d/letterbox.h). Hier gilt das für jedes
//   Fenster: logische Fläche so groß wie möglich, mittig, ohne Verzerrung.
//
// Die Rechnung des Rechtecks ist dieselbe wie die des GL-Viewports (render::letterbox in render/blend_state.h, von
// render/gl_backend benutzt); display.cpp ruft sie auf, damit Mausabbildung und Bild nie auseinanderlaufen.
#pragma once

#include "core/math.h"
#include "platform/display_mode.h"  // nur der Datentyp, nicht die Plattform (Modulkarte, architektur.md 2)

#include <optional>
#include <span>
#include <vector>

namespace restta::render {

// Logische Größe des Front Ends (game_init STTA 0x401e70, SPPD_Modify mit Flags 0x83).
inline constexpr int kFrontEndWidth = 640;
inline constexpr int kFrontEndHeight = 480;

// Rechteck in Fensterpixeln, y von oben (wie Mausereignisse). Der GL-Viewport zählt y von unten
// (render::ViewportRect); umgerechnet über y_oben = Fensterhöhe - (y_unten + Höhe).
struct DisplayRect {
    int x = 0, y = 0, width = 0, height = 0;
    bool operator==(const DisplayRect&) const = default;
};

// Logische Fläche logical_w x logical_h so groß wie möglich und mittig ins Fenster, Seitenverhältnis bleibt.
// Ungültige Größen (0 oder negativ): ganzes Fenster.
DisplayRect letterbox_rect(int window_w, int window_h, int logical_w, int logical_h);

class Display {
public:
    Display() = default;

    // Logische Größe wie SPPD_Modify ohne Flag 0x20. ABWEICHUNG: Breite oder Höhe unter 1 werden abgelehnt
    // (Rückgabe false, Größe bleibt); das Original teilt ohne Prüfung durch die Breite und Höhe.
    bool set_logical_size(int width, int height);
    // 640 x 480 wie das Front End.
    void set_front_end_size() { set_logical_size(kFrontEndWidth, kFrontEndHeight); }
    int logical_width() const { return logical_w_; }
    int logical_height() const { return logical_h_; }
    // Kehrwerte als float wie +0x18 und +0x1c des Ansichtsobjekts (1.0f / Breite in float).
    float inv_logical_width() const { return inv_w_; }
    float inv_logical_height() const { return inv_h_; }

    // Größe des Fensterinhalts in Pixeln (je Bild vom Renderer gesetzt). Werte unter 0 gelten als 0.
    void set_window_size(int width, int height);
    int window_width() const { return window_w_; }
    int window_height() const { return window_h_; }

    // Briefkasten: wo die logische Fläche im Fenster liegt (y von oben).
    DisplayRect viewport() const { return letterbox_rect(window_w_, window_h_, logical_w_, logical_h_); }
    // Fensterpixel je logischem Pixel waagrecht und senkrecht (bei unverzerrtem Briefkasten bis auf Rundung gleich).
    float scale_x() const;
    float scale_y() const;

    // Punkt der logischen Fläche (0..Breite, 0..Höhe, y nach unten) auf Fensterkoordinaten und zurück, stetig
    // (Kante zu Kante: logisch 0 ist die linke Kante des Viewports, logisch Breite die rechte).
    vec2 logical_to_window(vec2 p) const;
    vec2 window_to_logical(vec2 p) const;
    // Mitte des logischen Pixels (x, y) im Fenster (logisch x + 0,5).
    vec2 logical_pixel_centre(int x, int y) const {
        return logical_to_window(vec2{static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f});
    }
    // Fensterpixel (x, y) innerhalb der logischen Fläche (nicht auf dem Rand).
    bool in_viewport(int window_x, int window_y) const;

private:
    int logical_w_ = kFrontEndWidth;
    int logical_h_ = kFrontEndHeight;
    float inv_w_ = 1.0f / static_cast<float>(kFrontEndWidth);
    float inv_h_ = 1.0f / static_cast<float>(kFrontEndHeight);
    int window_w_ = kFrontEndWidth;
    int window_h_ = kFrontEndHeight;
};

// Reihenfolge der Modusliste wie display_mode_compare_10006670: Farbtiefe, dann Breite, dann Höhe aufsteigend
// (Bildwiederholrate kennt das Original nicht; bei Gleichstand zählt sie hier aufsteigend, damit die Folge fest ist).
bool mode_less_original(const platform::DisplayMode& a, const platform::DisplayMode& b);
// Sortiert wie das Original und entfernt Einträge mit gleicher Tiefe, Breite und Höhe (der erste bleibt).
void sort_modes_original(std::vector<platform::DisplayMode>& modes);
// i-ter Modus der Liste wie SPPD_GetDisplayMode (get_display_mode_10003f00); außerhalb: leer (Original: 0).
std::optional<platform::DisplayMode> mode_at(std::span<const platform::DisplayMode> modes, int index);

}  // namespace restta::render
