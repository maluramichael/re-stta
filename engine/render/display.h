// Anzeige ohne OpenGL (docs/engine/renderer.md 3.10, logischer Teil von Arbeitspaket R9; seit Welle 9 Handbuch 4 bis
// 6, Entscheidung 13.44): logische Größe der Spielfläche (640x480 im Front End, sonst Benutzermodus), Bildrechteck im
// Fenster, Umrechnung zwischen logischen Koordinaten und Fensterpixeln, Reihenfolge der Modusliste wie im Original.
//
// Diese Klasse ist die eine Stelle für Bildrechteck und Maus: GL-Viewport (render/gl_backend), Eingabe
// (Engine::on_input), Mausfang (app/display_control) und Testklicks (app/command_line) nehmen alle viewport().
//
// Belege:
// - SPPD_Modify (modify_100033f0, D3D.dll): ohne Flag 0x20 gehen Breite, Höhe und ihre Kehrwerte als float an das
//   Ansichtsobjekt (+0x10 Breite, +0x14 Höhe, +0x18 1/Breite, +0x1c 1/Höhe); daran hängen alle Bildschirmansichten.
// - Front End: game_init STTA 0x401e70 setzt 640 x 480 mit Flags 0x83 (renderer.md 3.10).
// - Modusliste: display_mode_compare_10006670 sortiert nach Farbtiefe, dann Breite, dann Höhe (vorzeichenlos);
//   SPPD_GetDisplayMode (get_display_mode_10003f00) liefert den i-ten Eintrag der sortierten Liste.
// - Skalierung und Ränder: im Original nicht vorhanden (Rückpuffer in Spielgröße, Blt in den Client-Bereich). Hier
//   re::fit aus common/ (ein Faktor für beide Achsen, ganzzahlig mit 25-%-Grenze, unter 1 gebrochen, MaxScale),
//   mittig, ohne Beschnitt: Menü und HUD sind ein Bild mit Knöpfen am Rand, darum wird nie so aufgerundet, dass etwas
//   wegfällt (640x480 in 1600x900 ergibt 1,875; Handbuch 5, Entscheidung 13.71). Das Rechteck liegt immer im Fenster.
#pragma once

#include "core/math.h"
#include "platform/display_mode.h"  // nur der Datentyp, nicht die Plattform (Modulkarte, architektur.md 2)

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace restta::render {

// Logische Größe des Front Ends (game_init STTA 0x401e70, SPPD_Modify mit Flags 0x83).
inline constexpr int kFrontEndWidth = 640;
inline constexpr int kFrontEndHeight = 480;

// Ränder neben dem Bild (Handbuch 6).
enum class Borders : uint8_t {
    Blur,  // Bild auf 32x24 gemittelt, über das ganze Fenster gestreckt, halb so hell (render/border_blur.h)
    Black,
};

// Einstellungen der Anzeige (restta.ini [Display] IntegerScale, MaxScale, Borders; app/display_control setzt sie).
struct DisplayOptions {
    bool integer_scale = true;
    float max_scale = 0.0f;  // 0 = keine Grenze
    Borders borders = Borders::Blur;
    bool operator==(const DisplayOptions&) const = default;
};

// Rechteck in Fensterpixeln, y von oben (wie Mausereignisse). Der GL-Viewport zählt y von unten
// (render::ViewportRect); umgerechnet über y_oben = Fensterhöhe - (y_unten + Höhe).
struct DisplayRect {
    int x = 0, y = 0, width = 0, height = 0;
    bool operator==(const DisplayRect&) const = default;
};

// Größe in Pixeln (Fenster, logische Fläche, Bild).
struct PixelSize {
    int width = 0, height = 0;
};

// Bildrechteck der logischen Fläche im Fenster nach re::fit. Ungültige Größen (0 oder negativ): ganzes Fenster.
DisplayRect image_rect(PixelSize window, PixelSize logical, const DisplayOptions& options);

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

    // Skalierung und Ränder; gilt ab dem nächsten Aufruf von viewport() bzw. dem nächsten Bild.
    void set_options(const DisplayOptions& options) { options_ = options; }
    const DisplayOptions& options() const { return options_; }

    // Wo die logische Fläche im Fenster liegt (y von oben).
    DisplayRect viewport() const {
        return image_rect(PixelSize{window_w_, window_h_}, PixelSize{logical_w_, logical_h_}, options_);
    }
    // Fensterpixel je logischem Pixel waagrecht und senkrecht (bis auf Rundung gleich).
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
    DisplayOptions options_;
};

// Reihenfolge der Modusliste wie display_mode_compare_10006670: Farbtiefe, dann Breite, dann Höhe aufsteigend
// (Bildwiederholrate kennt das Original nicht; bei Gleichstand zählt sie hier aufsteigend, damit die Folge fest ist).
bool mode_less_original(const platform::DisplayMode& a, const platform::DisplayMode& b);
// Sortiert wie das Original und entfernt Einträge mit gleicher Tiefe, Breite und Höhe (der erste bleibt).
void sort_modes_original(std::vector<platform::DisplayMode>& modes);
// i-ter Modus der Liste wie SPPD_GetDisplayMode (get_display_mode_10003f00); außerhalb: leer (Original: 0).
std::optional<platform::DisplayMode> mode_at(std::span<const platform::DisplayMode> modes, int index);

}  // namespace restta::render
