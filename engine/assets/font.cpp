// Schrifttabelle, Belege im Kopf von assets/font.h.
#include "assets/font.h"

#include <algorithm>
#include <climits>
#include <cstdint>
#include <ranges>

namespace restta::assets {

int Font::text_width(std::string_view s) const {
    int64_t sum = 0;  // the widths come from the file
    for (const char c : s) {
        if (c == '\0') break;
        sum += glyphs[static_cast<uint8_t>(c)].w;
    }
    return static_cast<int>(std::clamp<int64_t>(sum, INT_MIN, INT_MAX));
}

Result<Font> build_font(const B2dDocument& doc, std::string_view frame) {
    const B2dFrame* f = doc.find_frame(frame);
    if (!f) {
        return Error{"Rahmen [" + std::string(frame) + "] fehlt in der Schriftdatei [" + doc.path + "]"};
    }
    Font font;
    // In der Reihenfolge der Liste des Originals (umgekehrt zur Datei) überschreiben: das erste Bild der Datei bleibt.
    for (const B2dBitmap& b : std::views::reverse(f->bitmaps)) {
        if (static_cast<uint32_t>(b.id) >= 0x100) continue;
        font.max_h = std::max(font.max_h, b.h);
        font.max_w = std::max(font.max_w, b.w);
        Glyph& g = font.glyphs[static_cast<size_t>(b.id)];
        g.present = b.id != 0 && doc.find_texture(b.texture_uid) != nullptr;
        g.w = b.w;
        g.h = b.h;
        g.u = b.u;
        g.v = b.v;
        g.du = b.du;
        g.dv = b.dv;
        g.texture_uid = b.texture_uid;
        g.frame_x = b.x;
        g.frame_y = b.y;
    }
    return font;
}

std::string font_file_path(std::string_view language_ext) {
    return "Fonts/Fonts_" + std::string(language_ext) + ".b2d";
}

}  // namespace restta::assets
