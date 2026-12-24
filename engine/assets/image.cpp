// Bildleser PPM P6/P7 und Mip-Kette (Schnittstelle und Belege in assets/image.h).
//
// Kopf wie im Original (D3D.dll): pnm_read_header_p6_1000ed80 / pnm_read_header_p7_1000edf0 lesen 3 Byte am Stück
// (Magie plus ein ungeprüftes Zeichen), dann drei Zahlen über pnm_read_int_1000ecc0, das Zeichen für Zeichen über
// pnm_read_char_1000ec50 liest ('#' bis Zeilenende ist Kommentar). Die Pixel folgen direkt auf das Zeichen, das die
// dritte Zahl beendet. pnm_load_1000ee60 versucht erst P6, spult sonst zurück und versucht P7; der einzige
// Unterschied ist die Kanalzahl (3 bzw. 4).
#include "assets/image.h"

#include <cmath>
#include <string>

namespace restta::assets {

namespace {

// Liest den Kopf zeichenweise wie die Original-Funktionen, aber auf einem Puffer statt per getc auf einer Datei.
class HeaderScanner {
public:
    explicit HeaderScanner(std::span<const uint8_t> data) : data_(data) {}

    size_t pos() const { return pos_; }

    // Wie fread(buf, 3, 1, f) in 0x1000ed80/0x1000edf0: drei Byte oder Fehlschlag.
    bool take3(uint8_t out[3]) {
        if (data_.size() - pos_ < 3) return false;
        for (int i = 0; i < 3; ++i) out[i] = data_[pos_++];
        return true;
    }

    // Dezimalzahl wie pnm_read_int_1000ecc0: Leerraum überspringen, mindestens eine Ziffer, das erste
    // Nicht-Ziffernzeichen beendet die Zahl und ist danach verbraucht. Dateiende an irgendeiner Stelle (auch direkt
    // nach der letzten Ziffer) ist ein Fehlschlag.
    bool read_int(int& out, std::string& error) {
        int c = 0;
        if (!read_char(c)) return eof(error);
        while (is_space(c)) {
            if (!read_char(c)) return eof(error);
        }
        if (!is_digit(c)) {
            error = "Kopf: Zahl erwartet bei Byte " + std::to_string(pos_ - 1);
            return false;
        }
        long long v = c - '0';
        for (;;) {
            if (!read_char(c)) return eof(error);
            if (!is_digit(c)) break;
            v = v * 10 + (c - '0');
            // ABWEICHUNG: Das Original rechnet in int ohne Prüfung (läuft über); hier Fehler.
            if (v > 0x7fffffff) {
                error = "Kopf: Zahl zu groß";
                return false;
            }
        }
        out = static_cast<int>(v);
        return true;
    }

private:
    int getc() { return pos_ < data_.size() ? data_[pos_++] : -1; }

    // pnm_read_char_1000ec50: ein Zeichen; bei '#' alles bis '\n' oder '\r' überspringen und dieses Zeilenende
    // liefern. false bei Dateiende.
    bool read_char(int& out) {
        int c = getc();
        if (c < 0) return false;
        if (c == '#') {
            do {
                c = getc();
                if (c < 0) return false;
            } while (c != '\n' && c != '\r');
        }
        out = c;
        return true;
    }

    // isspace/isdigit der CRT (0x1001808e, 0x10018066) im C-Gebietsschema. Bytes ab 0x80 gibt das Original als
    // negatives char weiter (Ergebnis der CRT-Tabelle dann vermutet zufällig); hier weder Leerraum noch Ziffer.
    static bool is_space(int c) { return c == ' ' || (c >= 0x09 && c <= 0x0d); }
    static bool is_digit(int c) { return c >= '0' && c <= '9'; }

    static bool eof(std::string& error) {
        error = "Kopf: Dateiende";
        return false;
    }

    std::span<const uint8_t> data_;
    size_t pos_ = 0;
};

bool is_pow2(int v) {
    return v > 0 && (v & (v - 1)) == 0;
}

}  // namespace

Result<PpmHeader> read_ppm_header(std::span<const uint8_t> data) {
    HeaderScanner s(data);
    uint8_t magic[3];
    if (!s.take3(magic)) return Error{"Kopf: kürzer als 3 Byte"};
    if (magic[0] != 'P' || (magic[1] != '6' && magic[1] != '7')) return Error{"Kopf: weder P6 noch P7"};
    // ORIGINAL: Das dritte Byte (sonst der Zeilenumbruch nach der Magie) wird ungeprüft verbraucht (fread mit 3 Byte
    // in 0x1000ed80/0x1000edf0). "P6#..." scheitert darum, "P6x 4 4 255" geht durch.
    PpmHeader h;
    h.alpha = magic[1] == '7';
    std::string error;
    if (!s.read_int(h.width, error) || !s.read_int(h.height, error) || !s.read_int(h.maxval, error)) {
        return Error{error};
    }
    h.data_offset = s.pos();
    return h;
}

Result<Image> decode_ppm(std::span<const uint8_t> data) {
    auto header = read_ppm_header(data);
    if (!header) return Error{header.error()};
    const PpmHeader& h = *header;
    // ABWEICHUNG: pnm_load_1000ee60 skaliert jeden Kanal mit (float)(maxval * 1/255) (Konstante 0x100231fc) und
    // schneidet ab; das ist nur für 255 die Identität. In den Daten kommt nur 255 vor, alles andere ist ein Fehler.
    if (h.maxval != 255) return Error{"Maxval " + std::to_string(h.maxval) + " statt 255"};
    // texture_surface_from_memory_100105c0 lehnt Größen ab, die keine Zweierpotenz sind (next_pow2_1000e8e0).
    if (!is_pow2(h.width) || !is_pow2(h.height)) {
        return Error{"Größe " + std::to_string(h.width) + "x" + std::to_string(h.height) + " keine Zweierpotenz"};
    }
    Image img;
    img.width = h.width;
    img.height = h.height;
    img.format = h.alpha ? PixelFormat::Rgba8 : PixelFormat::Rgb8;
    const uint64_t need =
        static_cast<uint64_t>(h.width) * static_cast<uint64_t>(h.height) * static_cast<uint64_t>(img.channels());
    const uint64_t have = data.size() - h.data_offset;
    // ABWEICHUNG: Das Original liest am Dateiende weiter (getc liefert -1, ergibt 0xff je Kanal); hier Fehler.
    // Bytes nach dem Bild ignoriert es wie das Original.
    if (have < need) {
        return Error{"zu wenig Pixeldaten: " + std::to_string(have) + " statt " + std::to_string(need) + " Byte"};
    }
    // pnm_load_1000ee60 legt die Zeilen von unten nach oben ab, convert_rgb24_1000f410/convert_rgb32_1000f270 lesen
    // sie wieder von unten: in der Oberfläche steht die erste Dateizeile oben. Hier gleich in Dateireihenfolge.
    const auto* first = data.data() + h.data_offset;
    img.pixels.assign(first, first + static_cast<size_t>(need));
    return img;
}

Image to_rgba(const Image& img) {
    if (img.format == PixelFormat::Rgba8) return img;
    Image out;
    out.width = img.width;
    out.height = img.height;
    out.format = PixelFormat::Rgba8;
    const size_t n = img.pixels.size() / 3;
    out.pixels.resize(n * 4);
    for (size_t i = 0; i < n; ++i) {
        out.pixels[i * 4 + 0] = img.pixels[i * 3 + 0];
        out.pixels[i * 4 + 1] = img.pixels[i * 3 + 1];
        out.pixels[i * 4 + 2] = img.pixels[i * 3 + 2];
        out.pixels[i * 4 + 3] = 255;  // P6 bekommt volles Alpha (0x1000f410)
    }
    return out;
}

int original_mip_count(int width) {
    // Aus surface_desc_fill in texture_surface_from_memory_100105c0: FLDLN2/FYL2X auf die Breite (nur die Breite,
    // auch bei nicht quadratischen Bildern), mal 1.442695041 (double 0x10023200, etwas größer als 1/ln 2, darum
    // landen Zweierpotenzen nicht knapp unter der ganzen Zahl), abgeschnitten; Stufen = n - 2 nur bei n > 2.
    // ABWEICHUNG: Breite 0 ergäbe im Original ln 0 = -unendlich und einen Unsinnswert; hier 0.
    if (width < 1) return 0;
    const int n = static_cast<int>(std::log(static_cast<double>(width)) * 1.442695041);
    return n > 2 ? n - 2 : 0;
}

namespace {

// Nächste Stufe aus prev: Kastenfilter 2x2, gerundet; Kante 1 bleibt 1.
Image half_image(const Image& prev, int ch) {
    Image next;
    next.format = prev.format;
    next.width = prev.width > 1 ? prev.width / 2 : 1;
    next.height = prev.height > 1 ? prev.height / 2 : 1;
    next.pixels.resize(static_cast<size_t>(next.width) * static_cast<size_t>(next.height) * ch);
    const size_t stride = static_cast<size_t>(prev.width) * ch;
    for (int y = 0; y < next.height; ++y) {
        // Kante 1 bleibt 1: dann zählt dieselbe Zeile bzw. Spalte doppelt.
        const int y0 = y * 2;
        const int y1 = prev.height > 1 ? y0 + 1 : y0;
        for (int x = 0; x < next.width; ++x) {
            const int x0 = x * 2;
            const int x1 = prev.width > 1 ? x0 + 1 : x0;
            const uint8_t* a = &prev.pixels[y0 * stride + static_cast<size_t>(x0) * ch];
            const uint8_t* b = &prev.pixels[y0 * stride + static_cast<size_t>(x1) * ch];
            const uint8_t* c = &prev.pixels[y1 * stride + static_cast<size_t>(x0) * ch];
            const uint8_t* d = &prev.pixels[y1 * stride + static_cast<size_t>(x1) * ch];
            uint8_t* o = &next.pixels[(static_cast<size_t>(y) * next.width + x) * ch];
            for (int k = 0; k < ch; ++k) o[k] = static_cast<uint8_t>((a[k] + b[k] + c[k] + d[k] + 2) / 4);
        }
    }
    return next;
}

}  // namespace

std::vector<Image> build_mips(const Image& base, int count) {
    // ABWEICHUNG: Das Original füllt die Stufen per Blt aus Stufe 0 mit dem Filter des Treibers
    // (copy_to_attached_surface_10010540, DDBLT_WAIT | DDBLT_DDFX); hier Kastenfilter 2x2 aus der jeweils vorigen
    // Stufe, gerundet, Alpha wie jeder andere Kanal (nicht vormultipliziert).
    std::vector<Image> out;
    if (count <= 0 || base.width <= 0 || base.height <= 0) return out;
    const int ch = base.channels();
    if (base.pixels.size() < static_cast<size_t>(base.width) * static_cast<size_t>(base.height) * ch) return out;
    out.reserve(static_cast<size_t>(count));
    const Image* prev = &base;
    for (int level = 1; level <= count; ++level) {
        // Unter 1x1 geht es nicht weiter; OpenGL braucht keine Stufen danach.
        if (prev->width == 1 && prev->height == 1) break;
        out.push_back(half_image(*prev, ch));
        prev = &out.back();
    }
    return out;
}

}  // namespace restta::assets
