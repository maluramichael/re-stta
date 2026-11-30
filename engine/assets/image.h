// Bilder: PPM P6 (RGB) und P7 (Blue-Tongue-Variante: Kopf wie P6, 4 Kanäle RGBA, kein Netpbm-PAM), Mip-Kette auf
// der CPU. Einziger Bildleser der Engine (Entscheidung docs/engine/architektur.md: ersetzt render/ppm.h und
// render/mipmap.h der Renderer-Spezifikation). Kein OpenGL hier; der Renderer lädt Image hoch.
//
// Belege: pnm_load_1000ee60 (D3D.dll), texture_slot_register_10011060 (Alpha-Flag aus dem Kopf),
// texture_surface_from_memory_100105c0 (Stufenzahl); docs/engine/grafik-assets.md 2.2, docs/engine/renderer.md 2.1.
// Bestand: 5558 Dateien, 4864 P6, 694 P7, 859 mit Kommentar im Kopf, nur Zweierpotenzen bis 256, Maxval 255.
//
// Umsetzung: Paket w2-ppm (image.cpp). Öffentliche Schnittstelle eingefroren, private Teile frei.
#pragma once

#include "core/result.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace restta::assets {

enum class PixelFormat : uint8_t { Rgb8, Rgba8 };

struct Image {
    int width = 0;
    int height = 0;
    PixelFormat format = PixelFormat::Rgb8;
    std::vector<uint8_t> pixels;  // Zeilen in Dateireihenfolge, oberste zuerst (= UV v 0), ohne Zeilenabstand
    int channels() const { return format == PixelFormat::Rgba8 ? 4 : 3; }
};

struct PpmHeader {
    bool alpha = false;      // P7
    int width = 0;
    int height = 0;
    int maxval = 0;
    size_t data_offset = 0;  // erstes Pixelbyte
};

// Nur der Kopf (Alpha-Flag beim Registrieren einer Textur, ohne das Bild zu dekodieren).
Result<PpmHeader> read_ppm_header(std::span<const uint8_t> data);
// Ganzes Bild. Fehler bei maxval != 255, Breite oder Höhe keine Zweierpotenz, zu wenig Daten.
Result<Image> decode_ppm(std::span<const uint8_t> data);
// RGB mit Alpha 255 erweitern (RGBA bleibt unverändert).
Image to_rgba(const Image& img);
// Stufenzahl wie 0x100105c0: (int)(ln(w) * 1.442695041) - 2, mindestens 0.
int original_mip_count(int width);
// Kastenfilter 2x2, Stufen 1..count (Stufe 0 ist das Bild selbst). GL 2.1 hat kein glGenerateMipmap.
std::vector<Image> build_mips(const Image& base, int count);

}  // namespace restta::assets
