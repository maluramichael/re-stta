// Punktfarben dobjsample.dat einer Karte (Schnittstelle und Belege in world/terrain_file.h).
#include "world/terrain_file.h"

#include "data/scan.h"

#include <algorithm>
#include <string>

namespace restta::world {

Result<PointSamples> parse_point_samples(std::span<const uint8_t> bytes, Diagnostics* diag) {
    // fscanf(f, " %d %d ", &w, &h) mit "rb" (0x5853cc, 0x560a74 in terrain_load_4efc80); w und h sind vorher 0.
    const std::string_view text(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    data::Scanner sc(text);
    int32_t w = 0, h = 0;
    sc.space().i32(w).space().i32(h).space();
    if (sc.fields() < 2 && diag)
        diag->push_back(
            {0, "dobjsample.dat", "Kopf \" %d %d \" nicht lesbar (" + std::to_string(sc.fields()) + " Werte)"});
    PointSamples s;
    s.width = static_cast<uint32_t>(w);
    s.height = static_cast<uint32_t>(h);
    const size_t start = text.size() - sc.rest().size();
    s.rgb.assign(bytes.begin() + static_cast<std::ptrdiff_t>(start), bytes.end());
    return s;
}

std::vector<uint32_t> point_colours(const PointSamples& s, uint32_t points_x, uint32_t points_y) {
    // terrain_load_4efc80: Puffer mit Nullen für alle Gitterpunkte, gelesen werden min(Punkte, Breite·Höhe) Pixel
    // (fread liest bei kurzer Datei, was da ist). fn_544720: Pixel (min(x, w-1), min(y, h-1)), alles in uint32.
    const uint32_t points = points_x * points_y;
    uint32_t n = points;
    const uint32_t wh = s.height * s.width;
    if (!(n < wh)) n = wh;
    std::vector<uint8_t> buf(static_cast<size_t>(points) * 3, 0);
    const size_t copy = std::min(static_cast<size_t>(n) * 3, s.rgb.size());
    std::copy(s.rgb.begin(), s.rgb.begin() + static_cast<std::ptrdiff_t>(copy), buf.begin());

    std::vector<uint32_t> out(points);
    size_t k = 0;
    for (uint32_t y = 0; y < points_y; ++y) {
        for (uint32_t x = 0; x < points_x; ++x, ++k) {
            const uint32_t cx = x < s.width - 1 ? x : s.width - 1;
            const uint32_t cy = y < s.height - 1 ? y : s.height - 1;
            const uint32_t ci = (cy * s.width + cx) * 3;
            // ABWEICHUNG: Ist das Bild breiter als das Gitter, liest das Original hinter dem Puffer; hier schwarz.
            if (static_cast<size_t>(ci) + 2 >= buf.size()) {
                out[k] = kMissingPointColour;
                continue;
            }
            out[k] = 0xff000000u | (static_cast<uint32_t>(buf[ci]) << 16) | (static_cast<uint32_t>(buf[ci + 1]) << 8) |
                     buf[ci + 2];
        }
    }
    return out;
}

}  // namespace restta::world
