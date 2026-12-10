// Zeichnung der Endsequenz (mission::EndView, Skript ENDGAME, mission/scripts/endgame.h): Namensliste, Schlusstext und
// die Blende des Skripts. Im Original zeichnet der Handler 0x4ecc50 sie in seiner Zeichennachricht (0x10, Art 1;
// name_list_draw_4ed240 0x4ed240) mit Schrift 3 (FontId::Verdana20): erst ein schwarzer Schatten, dann der Text,
// Überschriften in 0xffff3030, Namen in 0xe0ffffff, der Schlusstext (Locale-Zeile 1001) in Rot mit der Deckkraft aus
// +0x24. Die Zeilen der Liste berechnet mission::scripts::endgame_credit_rows. Die Namen stehen nur in der Exe und
// nicht im Repo (endgame.h, Abweichungen): ihre Zeilen bleiben leer.
#pragma once

#include "mission/script.h"
#include "ui/canvas.h"
#include "ui/text.h"

#include <functional>
#include <string>

namespace restta::ui::ingame {

inline constexpr render::Argb kEndTitleColour = 0xffff3030;
inline constexpr render::Argb kEndTextColour = 0x00ff3030;  // ohne Deckkraft, sie kommt aus dem Skript
inline constexpr int kEndLayerText = 330;
inline constexpr int kEndLayerFade = 340;

// Fläche width x height (logische Pixel) und Textquelle der Ansicht. locale liefert die Zeile (cp1252), leer ohne.
struct EndViewTarget {
    const std::function<std::string(int line)>& locale;
    float width;
    float height;
};

// Zeichnet die Ansicht in die Fläche des Ziels.
void draw_end_view(Canvas& canvas, const TextRenderer& text, const mission::EndView& view, const EndViewTarget& target);

// Deckkraft des schwarzen Bildes aus der Blende (1 = sichtbar -> 0, 0 = schwarz -> 255).
uint8_t end_fade_alpha(float fade);

}  // namespace restta::ui::ingame
