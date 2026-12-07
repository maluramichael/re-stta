// Unscharfe Ränder ohne OpenGL (Handbuch 6, Entscheidung 13.44): das Spielbild auf ein Raster von 32x24 mitteln, auf
// die Hälfte abdunkeln, bilinear über das ganze Fenster strecken und nur die Flächen neben dem Bild damit füllen.
// Der GL-Teil (render/gl_border.cpp) liest eine kleine Mip-Stufe des Bildes zurück, mittelt sie hier und zeichnet die
// Randrechtecke; blur_sample ist dieselbe Abbildung auf der CPU (Referenz für Tests und restta_platformtest).
#pragma once

#include "render/display.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace restta::render {

inline constexpr int kBlurWidth = 32;
inline constexpr int kBlurHeight = 24;

// Raster in RGBA8, Zeilen von oben, schon abgedunkelt.
struct BlurGrid {
    std::array<uint8_t, static_cast<size_t>(kBlurWidth) * kBlurHeight * 4> rgba{};
    const uint8_t* at(int x, int y) const { return rgba.data() + (y * kBlurWidth + x) * 4; }
};

// Flächengenaues Mittel von RGBA8 (w x h) auf das Raster, danach halbe Helligkeit. top zeigt auf die oberste Zeile,
// stride ist der Abstand zur nächsten Zeile in Byte (negativ, wenn das Bild im Speicher unten beginnt wie bei
// OpenGL). Ungültige Größen: schwarzes Raster.
void blur_downsample(const uint8_t* top, int w, int h, std::ptrdiff_t stride, BlurGrid& out);

// Mip-Stufe eines Bildes w x h, aus der das Raster gerechnet wird: die kleinste, die noch mindestens 32x24 Pixel hat
// (0, wenn schon das Bild kleiner ist). Größe der Stufe: max(1, w >> Stufe).
int blur_source_level(int w, int h);

// Flächen des Fensters neben dem Bild: oben und unten (volle Fensterbreite), links und rechts (Höhe des Bildes).
// Leere Flächen haben Breite oder Höhe 0; ragt das Bild auf einer Seite über das Fenster, ist sie leer.
std::array<DisplayRect, 4> border_rects(int window_w, int window_h, const DisplayRect& image);
bool has_borders(int window_w, int window_h, const DisplayRect& image);

// Farbe (R, G, B) des Randpixels (x, y) im Fenster: Raster bilinear über das ganze Fenster gestreckt, außen
// festgehalten (wie GL_LINEAR mit GL_CLAMP_TO_EDGE).
std::array<uint8_t, 3> blur_sample(const BlurGrid& grid, int window_w, int window_h, int x, int y);

}  // namespace restta::render
