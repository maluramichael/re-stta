// PNG schreiben (nur schreiben, kein Spielformat): Bildvergleiche und Bildschirmfotos der Werkzeuge und der Engine
// (restta_b2d_compose, restta_menushot, restta --shot). Seit der Vorbereitung von Welle 4 aus restta_b2d_compose
// herausgelöst, damit es nur einen PNG-Schreiber gibt.
//
// Format: 8 Bit je Kanal, Farbtyp 2 (RGB) oder 6 (RGBA), ohne Zeilensprung, Filter None, IDAT als zlib-Strom aus
// unkomprimierten Deflate-Blöcken (BTYPE 00), eigene CRC32 und Adler32. Groß, aber ohne Bibliothek und überall gleich.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace restta::assets {

// rgb: Zeilen von oben, w * h * 3 Byte. Leer bei falscher Größe oder w, h unter 1.
std::vector<uint8_t> encode_png_rgb(int w, int h, std::span<const uint8_t> rgb);
// rgba: Zeilen von oben, w * h * 4 Byte. Leer bei falscher Größe oder w, h unter 1.
std::vector<uint8_t> encode_png_rgba(int w, int h, std::span<const uint8_t> rgba);

// Prüfsummen des Formats, für Tests.
uint32_t png_crc32(std::span<const uint8_t> bytes);
uint32_t png_adler32(std::span<const uint8_t> bytes);

}  // namespace restta::assets
