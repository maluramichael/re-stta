// Indeo-5-Dekoder (video/indeo5.h). Ablauf je Bild:
//   Bildkopf (Startkode, Art, Nummer; bei Schlüsselbildern der GOP-Kopf mit Größe, Bändern, Block- und
//   Makroblockgrößen) -> Pufferwechsel nach Art des vorigen und des aktuellen Bilds -> je Ebene (Y, V, U) und Band:
//   Bandkopf, je Kachel Makroblock-Angaben und Blöcke (Koeffizienten über Huffman und Run/Value, Rücktransformation,
//   Bewegungsausgleich) -> Ausgabe: Helligkeit aus vier Wavelet-Bändern zusammengesetzt (5/3) oder direkt, Farbe direkt.
// Werte in den Bandpuffern sind vorzeichenbehaftet um 0, die Ausgabe addiert 128 und begrenzt auf 0..255.
//
// Abgleich (3.12.): alle 2537 Bilder der drei Videos mit Inhalt gleichen Byte für Byte der Dekodierung von libavcodec
// 7.1.1 (Prüfsummen in tests/video/test_indeo5.cpp). Stellen, an denen dieser Dekoder etwas Unerwartetes tut und das
// Ergebnis darauf beruht, sind mit "wie die Referenz" vermerkt. Der Codec des Originals (Intel) wurde nicht verglichen.
#include "video/indeo5.h"

#include <algorithm>
#include <string>
#include <utility>

namespace restta::video {

// ================================================================== Bausteine

namespace indeo5 {

uint32_t BitReader::bits(int n) {
    uint32_t v = 0;
    int got = 0;
    while (got < n) {
        const size_t byte = pos_ >> 3;
        const int off = static_cast<int>(pos_ & 7);
        const int take = std::min(8 - off, n - got);
        uint32_t b = 0;
        if (byte < data_.size())
            b = data_[byte];
        else
            overrun_ = true;
        v |= ((b >> off) & ((1u << take) - 1u)) << got;
        got += take;
        pos_ += static_cast<size_t>(take);
    }
    return v;
}

bool BitReader::bit() {
    const size_t byte = pos_ >> 3;
    const int off = static_cast<int>(pos_ & 7);
    ++pos_;
    if (byte >= data_.size()) {
        overrun_ = true;
        return false;
    }
    return ((data_[byte] >> off) & 1) != 0;
}

void BitReader::align() { pos_ = (pos_ + 7) & ~static_cast<size_t>(7); }

Result<Codebook> Codebook::make(const CodebookDesc& desc) {
    if (desc.rows < 1 || desc.rows > 16) return Error{"Kodebuch mit " + std::to_string(desc.rows) + " Zeilen"};
    Codebook cb;
    cb.desc_ = desc;
    int count = 0;
    for (int r = 0; r < desc.rows; ++r) {
        cb.first_[static_cast<size_t>(r)] = static_cast<uint16_t>(count);
        if (count >= kMaxSymbols) continue;  // Zeile ohne Symbole: nur bis 256 wird gezählt
        const int extra = desc.extra_bits[static_cast<size_t>(r)];
        if (extra > 15) return Error{"Kodebuch: Zeile mit mehr als 15 Zusatzbits"};
        const int length = r + extra + (r == desc.rows - 1 ? 0 : 1);
        if (length > kMaxCodeBits) return Error{"Kodebuch: Kode mit " + std::to_string(length) + " Bit"};
        count = std::min(kMaxSymbols, count + (1 << extra));
    }
    cb.symbols_ = count;
    return cb;
}

int Codebook::decode(BitReader& br) const {
    const int rows = desc_.rows;
    if (rows < 1) return -1;
    int r = 0;
    while (r < rows - 1 && br.bit()) ++r;
    const int extra = desc_.extra_bits[static_cast<size_t>(r)];
    if (rows == 1 && extra == 0) {
        // Ein Kodebuch mit genau einem Symbol: der Kode ist ein einzelnes Nullbit (Länge 0 gibt es nicht).
        return br.bit() ? -1 : 0;
    }
    int j = 0;
    for (int i = 0; i < extra; ++i) j = (j << 1) | (br.bit() ? 1 : 0);
    const int sym = first_[static_cast<size_t>(r)] + j;
    return sym < symbols_ ? sym : -1;
}

namespace {

// Zickzack über n x n: Diagonalen von links oben, auf ungeraden Diagonalen nach unten, auf geraden nach oben.
template <int N>
constexpr std::array<uint8_t, N * N> make_zigzag() {
    std::array<uint8_t, N * N> z{};
    int k = 0;
    for (int d = 0; d < 2 * N - 1; ++d) {
        for (int i = 0; i <= d; ++i) {
            const int row = (d & 1) ? i : d - i;
            const int col = d - row;
            if (row < N && col < N) z[static_cast<size_t>(k++)] = static_cast<uint8_t>(row * N + col);
        }
    }
    return z;
}

constexpr std::array<uint8_t, 64> make_columns8() {
    std::array<uint8_t, 64> z{};
    for (int k = 0; k < 64; ++k) z[static_cast<size_t>(k)] = static_cast<uint8_t>((k % 8) * 8 + k / 8);
    return z;
}

constexpr std::array<uint8_t, 64> make_rows8() {
    std::array<uint8_t, 64> z{};
    for (int k = 0; k < 64; ++k) z[static_cast<size_t>(k)] = static_cast<uint8_t>(k);
    return z;
}

constexpr std::array<uint8_t, 64> kZigzag8 = make_zigzag<8>();
constexpr std::array<uint8_t, 16> kZigzag4 = make_zigzag<4>();
constexpr std::array<uint8_t, 64> kColumns8 = make_columns8();
constexpr std::array<uint8_t, 64> kRows8 = make_rows8();

}  // namespace

const std::array<uint8_t, 64>& zigzag8() { return kZigzag8; }
const std::array<uint8_t, 16>& zigzag4() { return kZigzag4; }
const std::array<uint8_t, 64>& columns8() { return kColumns8; }

}  // namespace indeo5

// ================================================================== Rücktransformationen

namespace {

using namespace indeo5;

// Slant-Transformation über 8 Werte. c: Koeffizienten im Abstand cs, o: Ergebnis im Abstand os; round halbiert mit
// Rundung (zweite Stufe der 2D-Transformation und die 1D-Transformationen) oder lässt den Wert (erste Stufe).
template <typename In, typename Out>
inline void slant8(const In* c, ptrdiff_t cs, Out* o, ptrdiff_t os, bool round) {
    const int c0 = c[0], c1 = c[cs], c2 = c[2 * cs], c3 = c[3 * cs];
    const int c4 = c[4 * cs], c5 = c[5 * cs], c6 = c[6 * cs], c7 = c[7 * cs];
    // Drehung des Paars (c1, c3) mit den Gewichten 1/2 und 7/8
    const int r13a = c3 + ((4 * c1 - c3 + 4) >> 3);
    const int r13b = c1 + ((-c1 - 4 * c3 + 4) >> 3);
    // erste Summen und Differenzen
    int e0 = c0 + r13b, e4 = c0 - r13b;
    const int e1 = c4 + c5, e5 = c4 - c5;
    const int e6 = c7 + c6, e2 = c7 - c6;
    int e3 = r13a + c2, e7 = r13a - c2;
    // zweite Stufe: gerade Hälfte und Spiegelungen mit den Gewichten 1/2 und 5/4
    const int f0 = e0 + e1, f1 = e0 - e1;
    const int f3 = ((e3 + 2 * e2 + 2) >> 2) + e3;
    const int f2 = ((2 * e3 - e2 + 2) >> 2) - e2;
    const int f4 = e4 + e5, f5 = e4 - e5;
    const int f7 = ((e7 + 2 * e6 + 2) >> 2) + e7;
    const int f6 = ((2 * e7 - e6 + 2) >> 2) - e6;
    e0 = f0 + f3;
    e3 = f0 - f3;
    const int g1 = f1 + f2, g2 = f1 - f2;
    e4 = f4 + f7;
    e7 = f4 - f7;
    const int g5 = f5 + f6, g6 = f5 - f6;
    const int res[8] = {e0, g1, g2, e3, e4, g5, g6, e7};
    for (int i = 0; i < 8; ++i) {
        const int v = round ? (res[i] + 1) >> 1 : res[i];
        o[i * os] = static_cast<Out>(v);
    }
}

// Slant-Transformation über 4 Werte, Aufbau wie slant8.
template <typename In, typename Out>
inline void slant4(const In* c, ptrdiff_t cs, Out* o, ptrdiff_t os, bool round) {
    const int c0 = c[0], c1 = c[cs], c2 = c[2 * cs], c3 = c[3 * cs];
    const int s = c0 + c2, d = c0 - c2;
    const int m1 = ((c1 + 2 * c3 + 2) >> 2) + c1;
    const int m3 = ((2 * c1 - c3 + 2) >> 2) - c3;
    const int res[4] = {s + m1, d + m3, d - m3, s - m1};
    for (int i = 0; i < 4; ++i) {
        const int v = round ? (res[i] + 1) >> 1 : res[i];
        o[i * os] = static_cast<Out>(v);
    }
}

enum class Xform : uint8_t {
    Slant8,     // 2D, Helligkeit ohne Wavelet und Wavelet-Band 0
    SlantRow8,  // nur Zeilen, Wavelet-Band 1
    SlantCol8,  // nur Spalten, Wavelet-Band 2
    Copy8,      // keine Transformation, Wavelet-Band 3
    Slant4,     // 2D 4x4, Farbe
};

// Koeffizienten (Zeile * n + Spalte) in den Bandpuffer.
void inverse_transform(Xform x, const int32_t* in, int16_t* out, int pitch) {
    switch (x) {
    case Xform::Slant8: {
        int tmp[64];
        for (int col = 0; col < 8; ++col) slant8(in + col, 8, tmp + col, 8, false);
        for (int row = 0; row < 8; ++row) slant8(tmp + row * 8, 1, out + row * pitch, 1, true);
        break;
    }
    case Xform::SlantRow8:
        for (int row = 0; row < 8; ++row) slant8(in + row * 8, 1, out + row * pitch, 1, true);
        break;
    case Xform::SlantCol8:
        for (int col = 0; col < 8; ++col) slant8(in + col, 8, out + col, pitch, true);
        break;
    case Xform::Copy8:
        for (int row = 0; row < 8; ++row)
            for (int col = 0; col < 8; ++col) out[row * pitch + col] = static_cast<int16_t>(in[row * 8 + col]);
        break;
    case Xform::Slant4: {
        int tmp[16];
        for (int col = 0; col < 4; ++col) slant4(in + col, 4, tmp + col, 4, false);
        for (int row = 0; row < 4; ++row) slant4(tmp + row * 4, 1, out + row * pitch, 1, true);
        break;
    }
    }
}

// Block ohne Koeffizienten in einem Intra-Makroblock: nur der (vorhergesagte) Gleichanteil dc.
void dc_only(Xform x, int32_t dc, int16_t* out, int pitch, int n) {
    for (int row = 0; row < n; ++row) std::fill(out + row * pitch, out + row * pitch + n, int16_t{0});
    switch (x) {
    case Xform::Slant8:
    case Xform::Slant4: {
        const auto v = static_cast<int16_t>((dc + 1) >> 1);
        for (int row = 0; row < n; ++row) std::fill(out + row * pitch, out + row * pitch + n, v);
        break;
    }
    case Xform::SlantRow8:
        std::fill(out, out + n, static_cast<int16_t>((dc + 1) >> 1));
        break;
    case Xform::SlantCol8:
        for (int row = 0; row < n; ++row) out[row * pitch] = static_cast<int16_t>((dc + 1) >> 1);
        break;
    case Xform::Copy8:
        out[0] = static_cast<int16_t>(dc);
        break;
    }
}

// Bewegungsausgleich für einen n x n-Block. kind: 0 ganzer Punkt, 1 halber Punkt waagerecht, 2 senkrecht, 3 beides.
// add: zum Rest der Transformation addieren (Block mit Koeffizienten), sonst setzen.
void motion_block(int16_t* dst, const int16_t* ref, int pitch, int n, int kind, bool add) {
    for (int row = 0; row < n; ++row) {
        const int16_t* a = ref + row * pitch;
        const int16_t* b = a + pitch;
        int16_t* d = dst + row * pitch;
        for (int col = 0; col < n; ++col) {
            int v;
            switch (kind) {
            case 1: v = (a[col] + a[col + 1]) >> 1; break;
            case 2: v = (a[col] + b[col]) >> 1; break;
            case 3: v = (a[col] + a[col + 1] + b[col] + b[col + 1]) >> 2; break;
            default: v = a[col]; break;
            }
            d[col] = static_cast<int16_t>(add ? d[col] + v : v);
        }
    }
}

// Bewegungsvektor eines Bands mit kleineren Makroblöcken aus dem Bezugsband ableiten (wie die Referenz).
int scale_mv(int mv, int shift) { return (mv + (mv > 0 ? 1 : 0) + (shift - 1)) >> shift; }

uint8_t clip_byte(int v) { return static_cast<uint8_t>(v < 0 ? 0 : (v > 255 ? 255 : v)); }

// ------------------------------------------------------------------ Zustand

struct MbInfo {
    int x = 0, y = 0;  // Lage im Band
    int offset = 0;    // Index im Bandpuffer
    uint8_t type = 0;  // 0 intra, 1 inter
    uint8_t cbp = 0;   // Bit je Block: Koeffizienten vorhanden
    int q_delta = 0;
    int mv_x = 0, mv_y = 0;  // in Halb- bzw. Ganzpunkten nach halfpel des Bands
};

struct Tile {
    int x = 0, y = 0, w = 0, h = 0;
    std::vector<MbInfo> mbs;
    int ref = -1;  // Kachel gleicher Lage in Band 0 der Helligkeit, -1 für dieses selbst
};

struct Band {
    int plane = 0, index = 0;
    int width = 0, height = 0;
    int pitch = 0, rows = 0;  // Puffer: Breite und Höhe auf 16 (Helligkeit) bzw. 8 (Farbe) aufgerundet
    std::array<std::vector<int16_t>, 3> bufs;

    // aus dem GOP-Kopf
    bool halfpel = false;
    int mb_size = 0, blk_size = 0;
    Xform xform = Xform::Slant8;
    const uint8_t* scan = nullptr;
    bool predict_dc = false;  // Gleichanteil wird über die Intra-Blöcke einer Kachel aufsummiert (2D-Transformation)
    const uint16_t* base_intra = nullptr;
    const uint16_t* base_inter = nullptr;
    const uint8_t* level_intra = nullptr;
    const uint8_t* level_inter = nullptr;
    std::vector<Tile> tiles;

    // aus dem Bandkopf
    bool inherit_mv = false, inherit_q = false, q_present = false;
    int quant = 0;
    Codebook codebook;
    RunValueMap map{};

    // laufendes Bild
    int16_t* cur = nullptr;
    const int16_t* ref = nullptr;
    size_t size() const { return static_cast<size_t>(pitch) * static_cast<size_t>(rows); }
};

struct Plane {
    int width = 0, height = 0;
    std::vector<Band> bands;
};

struct PicConfig {
    int width = 0, height = 0, tile_w = 0, tile_h = 0, luma_bands = 0, chroma_bands = 0;
    bool operator==(const PicConfig&) const = default;
};

Error err(std::string text) { return Error{std::move(text)}; }

}  // namespace

struct Indeo5Decoder::State {
    PicConfig config;
    bool config_valid = false;  // false bis zum ersten gültigen GOP-Kopf und nach einem kaputten
    bool scalable = false;
    uint8_t gop_flags = 0;
    std::array<Plane, 3> planes;  // Y, V, U wie im Strom

    Indeo5FrameType type = Indeo5FrameType::Intra;
    Indeo5FrameType prev_type = Indeo5FrameType::Intra;
    int number = 0;
    uint8_t frame_flags = 0;
    Codebook mb_codebook;

    // Pufferwechsel: toggle wechselt zwischen 0 und 1 für die Hauptkette, Puffer 2 nur bei Skalierbarkeit
    int toggle = 0, dst = 0, ref = 1, spare = 0;
    bool scal_chain = false;
    bool need_intra = true;

    std::array<Codebook, 8> mb_books, blk_books;
    YuvFrame out;

    State(int width, int height) {
        for (size_t i = 0; i < 8; ++i) {
            mb_books[i] = Codebook::make(kMacroblockCodebooks[i]).take();
            blk_books[i] = Codebook::make(kBlockCodebooks[i]).take();
        }
        // Größe aus dem AVI-Kopf nur für das schwarze Anfangsbild; Grenze wie beim GOP-Kopf
        set_output_size(std::clamp(width, 0, 4096), std::clamp(height, 0, 4096));
    }

    void set_output_size(int w, int h) {
        if (out.width == w && out.height == h && !out.y.empty()) return;
        out.width = w;
        out.height = h;
        out.chroma_width = (w + 3) >> 2;
        out.chroma_height = (h + 3) >> 2;
        out.y.assign(static_cast<size_t>(w) * static_cast<size_t>(h), 16);  // schwarz (Annahme Bereich 16..235)
        out.u.assign(static_cast<size_t>(out.chroma_width) * static_cast<size_t>(out.chroma_height), 128);
        out.v.assign(out.u.size(), 128);
    }

    Status read_picture_header(BitReader& br);
    Status read_gop_header(BitReader& br);
    Status init_planes(const PicConfig& c);
    Status init_tiles();
    void switch_buffers();
    Status decode_band(Band& band, BitReader& br);
    Status read_band_header(Band& band, BitReader& br);
    Status read_mb_info(Band& band, Tile& tile, BitReader& br);
    Status decode_blocks(Band& band, Tile& tile, BitReader& br);
    Status decode_block(Band& band, BitReader& br, bool intra, int quant, int offset, int32_t& prev_dc);
    Status empty_tile(Band& band, Tile& tile);
    Tile* ref_tile(const Band& band, const Tile& tile);
    void output();
    void recompose53(const Plane& p, uint8_t* dst);
};

// ------------------------------------------------------------------ Kopfdaten

namespace {

Status read_codebook(BitReader& br, bool coded, const std::array<Codebook, 8>& books, Codebook& out) {
    if (!coded) {
        out = books[7];
        return Ok{};
    }
    const uint32_t sel = br.bits(3);
    if (sel != 7) {
        out = books[sel];
        return Ok{};
    }
    CodebookDesc desc;
    desc.rows = static_cast<uint8_t>(br.bits(4));
    if (desc.rows == 0) return err("leeres eigenes Kodebuch");
    for (int i = 0; i < desc.rows; ++i) desc.extra_bits[static_cast<size_t>(i)] = static_cast<uint8_t>(br.bits(4));
    auto cb = Codebook::make(desc);
    if (!cb) return err(cb.error());
    out = cb.take();
    return Ok{};
}

// Erweiterung eines Kopfs überspringen: Folge von Längenbytes, jeweils so viele Bytes, bis Länge 0.
Status skip_extension(BitReader& br) {
    for (;;) {
        const uint32_t len = br.bits(8);
        if (len == 0) return Ok{};
        if (br.position() + 8 * len > br.size_bits()) return err("Kopferweiterung über das Ende");
        br.skip(8 * len);
    }
}

}  // namespace

Status Indeo5Decoder::State::read_picture_header(BitReader& br) {
    if (br.bits(5) != 0x1f) return err("kein Bildstartkode");
    prev_type = type;
    const uint32_t t = br.bits(3);
    if (t > 4) {
        type = Indeo5FrameType::Intra;  // wie die Referenz
        return err("Bildart " + std::to_string(t));
    }
    type = static_cast<Indeo5FrameType>(t);
    number = static_cast<int>(br.bits(8));
    if (type == Indeo5FrameType::Intra) {
        if (Status st = read_gop_header(br); !st) {
            config_valid = false;
            return st;
        }
        config_valid = true;
    }
    if (type == Indeo5FrameType::InterScalable && !scalable) {
        type = Indeo5FrameType::Inter;  // wie die Referenz
        return err("skalierbares Zwischenbild ohne Wavelet-Bänder");
    }
    if (type != Indeo5FrameType::Null) {
        frame_flags = static_cast<uint8_t>(br.bits(8));
        if (frame_flags & 0x01) br.bits(24);  // Länge des Bildkopfs, ungenutzt
        if (frame_flags & 0x10) br.bits(16);  // Prüfsumme des Bilds, ungenutzt
        if (frame_flags & 0x20) {
            if (Status st = skip_extension(br); !st) return st;
        }
        if (Status st = read_codebook(br, (frame_flags & 0x40) != 0, mb_books, mb_codebook); !st) return st;
        br.skip(3);  // Bedeutung unbekannt
    }
    br.align();
    if (br.overrun()) return err("Bildkopf über das Ende");
    return Ok{};
}

Status Indeo5Decoder::State::read_gop_header(BitReader& br) {
    gop_flags = static_cast<uint8_t>(br.bits(8));
    if (gop_flags & 0x01) br.bits(16);  // Länge des GOP-Kopfs, ungenutzt
    if (gop_flags & 0x20) br.bits(32);  // Schlüssel geschützter Ströme (abgelehnt in decode)
    int tile_size = 0;
    if (gop_flags & 0x40) tile_size = 64 << br.bits(2);
    if (tile_size > 256) return err("Kachelgröße " + std::to_string(tile_size));

    PicConfig c;
    c.luma_bands = static_cast<int>(br.bits(2)) * 3 + 1;
    c.chroma_bands = static_cast<int>(br.bits(1)) * 3 + 1;
    const bool is_scalable = c.luma_bands != 1 || c.chroma_bands != 1;
    if (is_scalable && (c.luma_bands != 4 || c.chroma_bands != 1))
        return err("Bänder " + std::to_string(c.luma_bands) + "/" + std::to_string(c.chroma_bands) + " nicht unterstützt");
    const uint32_t size_index = br.bits(4);
    if (size_index == 15) {
        c.height = static_cast<int>(br.bits(13));
        c.width = static_cast<int>(br.bits(13));
    } else {
        c.width = kStandardSizes[size_index].width;
        c.height = kStandardSizes[size_index].height;
    }
    if (c.width < 1 || c.height < 1) return err("Bildgröße 0");
    if (gop_flags & 0x02) return err("Format YV12 nicht unterstützt");
    c.tile_w = tile_size ? tile_size : c.width;
    c.tile_h = tile_size ? tile_size : c.height;

    bool changed = false;
    if (!(c == config) || !config_valid) {
        if (Status st = init_planes(c); !st) return st;
        config = c;
        scalable = is_scalable;
        changed = true;
    }

    for (int p = 0; p <= 1; ++p) {
        const int nb = p == 0 ? c.luma_bands : c.chroma_bands;
        for (int i = 0; i < nb; ++i) {
            Band& band = planes[static_cast<size_t>(p)].bands[static_cast<size_t>(i)];
            band.halfpel = br.bit();
            const bool mb_same = br.bit();
            const int blk = 8 >> br.bits(1);
            const int mb = mb_same ? blk : blk * 2;
            if (p == 0 && blk == 4) return err("4x4-Blöcke in der Helligkeit nicht unterstützt");
            if (mb != band.mb_size || blk != band.blk_size) changed = true;
            band.mb_size = mb;
            band.blk_size = blk;
            if (br.bit()) return err("erweiterte Transformationsangaben nicht unterstützt");

            int transform_size = 8;
            switch ((p << 2) + i) {
            case 0: band.xform = Xform::Slant8; band.scan = kZigzag8.data(); break;
            case 1: band.xform = Xform::SlantRow8; band.scan = kColumns8.data(); break;
            case 2: band.xform = Xform::SlantCol8; band.scan = kRows8.data(); break;
            case 3: band.xform = Xform::Copy8; band.scan = kRows8.data(); break;
            default: band.xform = Xform::Slant4; band.scan = kZigzag4.data(); transform_size = 4; break;
            }
            band.predict_dc = band.xform == Xform::Slant8 || band.xform == Xform::Slant4;
            if (transform_size != blk) return err("Blockgröße passt nicht zur Transformation");

            if (blk == 8) {
                const size_t m = (p == 0 && c.luma_bands > 1) ? static_cast<size_t>(i) + 1 : 0;
                band.base_intra = kBase8Intra[m].data();
                band.base_inter = kBase8Inter[m].data();
                band.level_intra = kLevel8Intra[m].data();
                band.level_inter = kLevel8Inter[m].data();
            } else {
                band.base_intra = kBase4Intra.data();
                band.base_inter = kBase4Inter.data();
                band.level_intra = kLevel4Intra.data();
                band.level_inter = kLevel4Inter.data();
            }
            if (br.bits(2) != 0) return err("Endmarke eines Bands fehlt");
        }
    }
    // zweite Farbebene wie die erste
    for (size_t i = 0; i < planes[2].bands.size(); ++i) {
        const Band& a = planes[1].bands[i];
        Band& b = planes[2].bands[i];
        b.halfpel = a.halfpel;
        b.mb_size = a.mb_size;
        b.blk_size = a.blk_size;
        b.xform = a.xform;
        b.scan = a.scan;
        b.predict_dc = a.predict_dc;
        b.base_intra = a.base_intra;
        b.base_inter = a.base_inter;
        b.level_intra = a.level_intra;
        b.level_inter = a.level_inter;
    }
    if (changed) {
        if (Status st = init_tiles(); !st) return st;
    }

    if (gop_flags & 0x08) {
        if (br.bits(3) != 0) return err("Füllbits im GOP-Kopf nicht 0");
        if (br.bit()) br.bits(24);  // Füllfarbe der Transparenz, ungenutzt
    }
    br.align();
    br.skip(23);  // Bedeutung unbekannt
    if (br.bit()) {
        // Erweiterung: 16-Bit-Wörter, solange Bit 15 gesetzt ist
        uint32_t w;
        do {
            w = br.bits(16);
        } while ((w & 0x8000) && !br.overrun());
    }
    br.align();
    if (br.overrun()) return err("GOP-Kopf über das Ende");
    return Ok{};
}

Status Indeo5Decoder::State::init_planes(const PicConfig& c) {
    if (c.width > 4096 || c.height > 4096) return err("Bildgröße über 4096");
    planes[0].width = c.width;
    planes[0].height = c.height;
    planes[1].width = planes[2].width = (c.width + 3) >> 2;
    planes[1].height = planes[2].height = (c.height + 3) >> 2;
    for (int p = 0; p < 3; ++p) {
        Plane& pl = planes[static_cast<size_t>(p)];
        const int nb = p == 0 ? c.luma_bands : c.chroma_bands;
        pl.bands.assign(static_cast<size_t>(nb), Band{});
        const int bw = nb == 1 ? pl.width : (pl.width + 1) >> 1;
        const int bh = nb == 1 ? pl.height : (pl.height + 1) >> 1;
        const int align = p == 0 ? 16 : 8;
        for (int b = 0; b < nb; ++b) {
            Band& band = pl.bands[static_cast<size_t>(b)];
            band.plane = p;
            band.index = b;
            band.width = bw;
            band.height = bh;
            band.pitch = (bw + align - 1) / align * align;
            band.rows = (bh + align - 1) / align * align;
        }
    }
    return Ok{};
}

Status Indeo5Decoder::State::init_tiles() {
    for (int p = 0; p < 3; ++p) {
        int tw = p == 0 ? config.tile_w : (config.tile_w + 3) >> 2;
        int th = p == 0 ? config.tile_h : (config.tile_h + 3) >> 2;
        if (p == 0 && planes[0].bands.size() == 4) {
            if ((tw & 1) || (th & 1)) return err("ungerade Kachelgröße bei Wavelet-Bändern");
            tw >>= 1;
            th >>= 1;
        }
        if (tw <= 0 || th <= 0) return err("Kachelgröße 0");
        for (Band& band : planes[static_cast<size_t>(p)].bands) {
            if (band.mb_size <= 0) return err("Makroblockgröße fehlt");
            band.tiles.clear();
            int ref_index = 0;
            for (int y = 0; y < band.height; y += th) {
                for (int x = 0; x < band.width; x += tw) {
                    Tile t;
                    t.x = x;
                    t.y = y;
                    t.w = std::min(band.width - x, tw);
                    t.h = std::min(band.height - y, th);
                    const size_t count = static_cast<size_t>((t.w + band.mb_size - 1) / band.mb_size) *
                                         static_cast<size_t>((t.h + band.mb_size - 1) / band.mb_size);
                    t.mbs.assign(count, MbInfo{});
                    if (p != 0 || band.index != 0) {
                        const std::vector<Tile>& base = planes[0].bands[0].tiles;
                        if (ref_index >= static_cast<int>(base.size()) ||
                            base[static_cast<size_t>(ref_index)].mbs.size() != count)
                            return err("Kacheln passen nicht zum Bezugsband");
                        t.ref = ref_index++;
                    }
                    band.tiles.push_back(std::move(t));
                }
            }
        }
    }
    return Ok{};
}

// Welche Puffer das Bild schreibt (dst) und liest (ref), nach der Art des vorigen und des aktuellen Bilds. Puffer 0
// und 1 bilden die Hauptkette, Puffer 2 kommt nur bei aufeinanderfolgenden skalierbaren Zwischenbildern dazu.
void Indeo5Decoder::State::switch_buffers() {
    switch (prev_type) {
    case Indeo5FrameType::Intra:
    case Indeo5FrameType::Inter:
        toggle ^= 1;
        dst = toggle;
        ref = toggle ^ 1;
        break;
    case Indeo5FrameType::InterScalable:
        if (!scal_chain) {
            spare = 2;
            scal_chain = true;
        }
        std::swap(dst, spare);
        ref = spare;
        break;
    case Indeo5FrameType::InterDroppable:
    case Indeo5FrameType::Null:
        break;
    }
    switch (type) {
    case Indeo5FrameType::Intra:
        toggle = 0;
        [[fallthrough]];
    case Indeo5FrameType::Inter:
        scal_chain = false;
        dst = toggle;
        ref = toggle ^ 1;
        break;
    case Indeo5FrameType::InterScalable:
    case Indeo5FrameType::InterDroppable:
    case Indeo5FrameType::Null:
        break;
    }
}

// ------------------------------------------------------------------ Bänder, Kacheln, Makroblöcke

Status Indeo5Decoder::State::read_band_header(Band& band, BitReader& br) {
    const uint32_t flags = br.bits(8);
    if (flags & 0x01) return err("leeres Band");  // wie die Referenz: kommt in gültigen Strömen nicht vor
    if (frame_flags & 0x80) br.bits(24);          // Datenlänge des Bands, ungenutzt
    band.inherit_mv = (flags & 0x02) != 0;
    band.inherit_q = (flags & 0x08) != 0;
    band.q_present = (flags & 0x04) != 0;
    if (!band.q_present) band.inherit_q = true;

    // Vertauschungen in der Run/Value-Tabelle, gelten nur für dieses Band
    std::array<uint8_t, 61 * 2> corr{};
    int corrections = 0;
    if (flags & 0x10) {
        corrections = static_cast<int>(br.bits(8));
        if (corrections > 61) return err("zu viele Tabellenkorrekturen: " + std::to_string(corrections));
        for (int i = 0; i < corrections * 2; ++i) corr[static_cast<size_t>(i)] = static_cast<uint8_t>(br.bits(8));
    }
    const uint32_t map_index = (flags & 0x40) ? br.bits(3) : 8;
    band.map = kRunValueMaps[map_index];
    for (int i = 0; i < corrections; ++i) {
        const uint8_t a = corr[static_cast<size_t>(2 * i)], b = corr[static_cast<size_t>(2 * i + 1)];
        std::swap(band.map.entries[a], band.map.entries[b]);
        uint8_t& e = band.map.end_symbol;
        uint8_t& f = band.map.escape_symbol;
        if (e == a || e == b) e = static_cast<uint8_t>(e ^ a ^ b);
        if (f == a || f == b) f = static_cast<uint8_t>(f ^ a ^ b);
    }

    if (Status st = read_codebook(br, (flags & 0x80) != 0, blk_books, band.codebook); !st) return st;
    if (br.bit()) br.bits(16);  // Prüfsumme des Bands, ungenutzt
    band.quant = static_cast<int>(br.bits(5));
    if (flags & 0x20) {
        br.align();
        if (Status st = skip_extension(br); !st) return st;
    }
    br.align();
    if (br.overrun()) return err("Bandkopf über das Ende");
    return Ok{};
}

Tile* Indeo5Decoder::State::ref_tile(const Band& band, const Tile& tile) {
    if (tile.ref < 0 || (band.plane == 0 && band.index == 0)) return nullptr;
    return &planes[0].bands[0].tiles[static_cast<size_t>(tile.ref)];
}

namespace {

// Liegt ein Makroblock mit seinem Vektor (samt Halbpunkt-Nachbar) im Puffer des Bands?
bool vector_inside(const Band& band, const MbInfo& mb) {
    const int s = band.halfpel ? 1 : 0;
    const int dx = mb.mv_x >> s, dy = mb.mv_y >> s;
    const int cx = mb.mv_x & s, cy = mb.mv_y & s;
    return mb.x + dx >= 0 && mb.x + dx + band.mb_size + cx <= band.pitch && mb.y + dy >= 0 &&
           mb.y + dy + band.mb_size + cy <= band.rows;
}

}  // namespace

Status Indeo5Decoder::State::read_mb_info(Band& band, Tile& tile, BitReader& br) {
    Tile* rt = ref_tile(band, tile);
    const MbInfo* ref_mb = rt ? rt->mbs.data() : nullptr;
    if (!ref_mb && ((band.q_present && band.inherit_q) || band.inherit_mv)) return err("Erbe ohne Bezugsband");
    const int shift = (planes[0].bands[0].mb_size >> 3) - (band.mb_size >> 3);
    if (shift < 0) return err("Makroblock größer als im Bezugsband");
    const bool luma0 = band.plane == 0 && band.index == 0;
    const bool intra_frame = type == Indeo5FrameType::Intra;
    int mv_x = 0, mv_y = 0;

    size_t n = 0;
    for (int y = tile.y; y < tile.y + tile.h; y += band.mb_size) {
        for (int x = tile.x; x < tile.x + tile.w; x += band.mb_size, ++n) {
            MbInfo& mb = tile.mbs[n];
            const MbInfo* rmb = ref_mb ? ref_mb + n : nullptr;
            mb.x = x;
            mb.y = y;
            mb.offset = y * band.pitch + x;
            if (br.bit()) {
                // leerer Makroblock: immer inter, keine Koeffizienten
                if (intra_frame) return err("leerer Makroblock im Schlüsselbild");
                mb.type = 1;
                mb.cbp = 0;
                mb.q_delta = 0;
                if (luma0 && (frame_flags & 0x08)) {
                    const int q = mb_codebook.decode(br);
                    if (q < 0) return err("ungültiger Kode (Quantisierung)");
                    mb.q_delta = to_signed(static_cast<uint32_t>(q));
                }
                mb.mv_x = mb.mv_y = 0;
                if (band.inherit_mv && rmb) {
                    mb.mv_x = shift ? scale_mv(rmb->mv_x, shift) : rmb->mv_x;
                    mb.mv_y = shift ? scale_mv(rmb->mv_y, shift) : rmb->mv_y;
                }
            } else {
                if (band.inherit_mv && rmb)
                    mb.type = rmb->type;
                else if (intra_frame)
                    mb.type = 0;
                else
                    mb.type = static_cast<uint8_t>(br.bit() ? 1 : 0);
                const int blocks = band.mb_size != band.blk_size ? 4 : 1;
                mb.cbp = static_cast<uint8_t>(br.bits(blocks));
                mb.q_delta = 0;
                if (band.q_present) {
                    if (band.inherit_q) {
                        if (rmb) mb.q_delta = rmb->q_delta;
                    } else if (mb.cbp || (luma0 && (frame_flags & 0x08))) {
                        const int q = mb_codebook.decode(br);
                        if (q < 0) return err("ungültiger Kode (Quantisierung)");
                        mb.q_delta = to_signed(static_cast<uint32_t>(q));
                    }
                }
                if (mb.type == 0) {
                    mb.mv_x = mb.mv_y = 0;
                } else if (band.inherit_mv && rmb) {
                    mb.mv_x = shift ? scale_mv(rmb->mv_x, shift) : rmb->mv_x;
                    mb.mv_y = shift ? scale_mv(rmb->mv_y, shift) : rmb->mv_y;
                } else {
                    // Vektoren als Differenz zum vorigen Makroblock der Kachel, erst y, dann x
                    const int dy = mb_codebook.decode(br);
                    const int dx = mb_codebook.decode(br);
                    if (dy < 0 || dx < 0) return err("ungültiger Kode (Bewegungsvektor)");
                    mv_y += to_signed(static_cast<uint32_t>(dy));
                    mv_x += to_signed(static_cast<uint32_t>(dx));
                    mb.mv_x = mv_x;
                    mb.mv_y = mv_y;
                }
            }
            // Referenz (libavcodec): prüft hier schwächer und erst in der Blockschleife so streng; Ergebnis gleich
            if (mb.type != 0 && !vector_inside(band, mb)) return err("Bewegungsvektor außerhalb des Bezugsbilds");
        }
    }
    if (n != tile.mbs.size()) return err("Makroblockzahl der Kachel");
    br.align();
    return Ok{};
}

namespace {

bool block_inside(const Band& band, int offset, int n) {
    return offset >= 0 && static_cast<size_t>(offset) + static_cast<size_t>((n - 1) * band.pitch + n) <= band.size();
}

bool reference_inside(const Band& band, int offset, int n, int kind) {
    const size_t need = static_cast<size_t>((n - 1 + (kind > 1 ? 1 : 0)) * band.pitch + n + (kind & 1));
    return offset >= 0 && static_cast<size_t>(offset) + need <= band.size();
}

}  // namespace

Status Indeo5Decoder::State::decode_block(Band& band, BitReader& br, bool intra, int quant, int offset,
                                          int32_t& prev_dc) {
    const int n = band.blk_size;
    const int count = n * n;
    const uint16_t* base = intra ? band.base_intra : band.base_inter;
    int32_t coef[64] = {};
    int scan_pos = -1;
    int sym = -1;
    for (;;) {
        sym = band.codebook.decode(br);
        if (sym < 0) return err("ungültiger Kode (Koeffizient)");
        if (sym == band.map.end_symbol) break;
        int run, val;
        if (sym == band.map.escape_symbol) {
            // Flucht: Lauf und Wert in drei weiteren Kodes
            const int r = band.codebook.decode(br);
            const int lo = band.codebook.decode(br);
            const int hi = band.codebook.decode(br);
            if (r < 0 || lo < 0 || hi < 0) return err("ungültiger Kode (Flucht)");
            run = r + 1;
            val = to_signed(static_cast<uint32_t>((hi << 6) | lo));
        } else {
            run = band.map.entries[static_cast<size_t>(sym)].run;
            val = band.map.entries[static_cast<size_t>(sym)].value;
        }
        scan_pos += run;
        if (scan_pos >= count || scan_pos < 0) break;
        const int pos = band.scan[scan_pos];
        const int q = (base[pos] * quant) >> 9;
        if (q > 1) {
            // Rundung zur Mitte des Intervalls; Wert 0 bekommt wie bei der Referenz das negative Vorzeichen
            const int half = ((q ^ 1) - 1) >> 1;
            val = val * q + (val > 0 ? half : -half);
        }
        coef[pos] = val;
    }
    if (scan_pos < 0 || (scan_pos >= count && sym != band.map.end_symbol)) return err("kaputte Blockdaten");

    if (intra && band.predict_dc) {
        prev_dc += coef[0];
        coef[0] = prev_dc;
    }
    if (!block_inside(band, offset, n)) return err("Block außerhalb des Bands");
    inverse_transform(band.xform, coef, band.cur + offset, band.pitch);
    return Ok{};
}

Status Indeo5Decoder::State::decode_blocks(Band& band, Tile& tile, BitReader& br) {
    int32_t prev_dc = 0;  // Vorhersage des Gleichanteils, je Kachel neu
    const int n = band.blk_size;
    const int blocks = band.mb_size != n ? 4 : 1;
    for (const MbInfo& mb : tile.mbs) {
        const bool intra = mb.type == 0;
        const int q = std::clamp(band.quant + mb.q_delta, 0, 23);
        const int quant = intra ? band.level_intra[q] : band.level_inter[q];
        int mv_x = 0, mv_y = 0, kind = 0;
        if (!intra) {
            mv_x = mb.mv_x;
            mv_y = mb.mv_y;
            if (band.halfpel) {
                kind = ((mv_y & 1) << 1) | (mv_x & 1);
                mv_x >>= 1;
                mv_y >>= 1;
            }
            if (!vector_inside(band, mb)) return err("Bewegungsvektor außerhalb des Bezugsbilds");
        }
        unsigned cbp = mb.cbp;
        for (int b = 0; b < blocks; ++b, cbp >>= 1) {
            // Blöcke im Makroblock: links oben, rechts oben, links unten, rechts unten
            const int offset = mb.offset + n * ((b & 1) + ((b & 2) ? band.pitch : 0));
            if (!block_inside(band, offset, n)) return err("Block außerhalb des Bands");
            if (cbp & 1) {
                if (Status st = decode_block(band, br, intra, quant, offset, prev_dc); !st) return st;
                if (!intra) {
                    const int ro = offset + mv_y * band.pitch + mv_x;
                    if (!reference_inside(band, ro, n, kind)) return err("Bezugsblock außerhalb");
                    motion_block(band.cur + offset, band.ref + ro, band.pitch, n, kind, true);
                }
            } else if (intra) {
                dc_only(band.xform, prev_dc, band.cur + offset, band.pitch, n);
            } else {
                const int ro = offset + mv_y * band.pitch + mv_x;
                if (!reference_inside(band, ro, n, kind)) return err("Bezugsblock außerhalb");
                motion_block(band.cur + offset, band.ref + ro, band.pitch, n, kind, false);
            }
        }
    }
    br.align();
    return Ok{};
}

// Kachel ohne Daten: Inhalt aus dem Bezugsbild, verschoben um geerbte Vektoren.
Status Indeo5Decoder::State::empty_tile(Band& band, Tile& tile) {
    Tile* rt = ref_tile(band, tile);
    const MbInfo* ref_mb = rt ? rt->mbs.data() : nullptr;
    const int shift = (planes[0].bands[0].mb_size >> 3) - (band.mb_size >> 3);
    if (shift < 0) return err("Makroblock größer als im Bezugsband");
    // wie die Referenz: im ersten Band ohne Quantisierungsangaben steht die Bandstufe als Abweichung
    const bool clear = !band.q_present && band.plane == 0 && band.index == 0;
    bool moved = false;
    size_t n = 0;
    for (int y = tile.y; y < tile.y + tile.h; y += band.mb_size) {
        for (int x = tile.x; x < tile.x + tile.w; x += band.mb_size, ++n) {
            MbInfo& mb = tile.mbs[n];
            mb.x = x;
            mb.y = y;
            mb.offset = y * band.pitch + x;
            mb.type = 1;
            mb.cbp = 0;
            if (clear) {
                mb.q_delta = band.quant;
                mb.mv_x = mb.mv_y = 0;
            }
            if (ref_mb) {
                const MbInfo& r = ref_mb[n];
                if (band.inherit_q) mb.q_delta = r.q_delta;
                if (band.inherit_mv) {
                    mb.mv_x = shift ? scale_mv(r.mv_x, shift) : r.mv_x;
                    mb.mv_y = shift ? scale_mv(r.mv_y, shift) : r.mv_y;
                    moved = moved || mb.mv_x || mb.mv_y;
                    if (!vector_inside(band, mb)) return err("Bewegungsvektor außerhalb des Bezugsbilds");
                }
            }
        }
    }
    if (n != tile.mbs.size()) return err("Makroblockzahl der Kachel");

    const int bn = band.blk_size;
    if (band.inherit_mv && moved) {
        const int blocks = band.mb_size != bn ? 4 : 1;
        for (const MbInfo& mb : tile.mbs) {
            int mv_x = mb.mv_x, mv_y = mb.mv_y, kind = 0;
            if (band.halfpel) {
                kind = ((mv_y & 1) << 1) | (mv_x & 1);
                mv_x >>= 1;
                mv_y >>= 1;
            }
            for (int b = 0; b < blocks; ++b) {
                const int offset = mb.offset + bn * ((b & 1) + ((b & 2) ? band.pitch : 0));
                const int ro = offset + mv_y * band.pitch + mv_x;
                if (!block_inside(band, offset, bn) || !reference_inside(band, ro, bn, kind))
                    return err("Bezugsblock außerhalb");
                motion_block(band.cur + offset, band.ref + ro, band.pitch, bn, kind, false);
            }
        }
    } else {
        for (int row = 0; row < tile.h; ++row) {
            const size_t o = static_cast<size_t>((tile.y + row) * band.pitch + tile.x);
            std::copy(band.ref + o, band.ref + o + tile.w, band.cur + o);
        }
    }
    return Ok{};
}

Status Indeo5Decoder::State::decode_band(Band& band, BitReader& br) {
    if (!scalable && (dst == 2 || ref == 2)) return err("dritter Puffer ohne Wavelet-Bänder");
    for (int i : {dst, ref}) {
        auto& b = band.bufs[static_cast<size_t>(i)];
        if (b.size() != band.size()) b.assign(band.size(), 0);
    }
    band.cur = band.bufs[static_cast<size_t>(dst)].data();
    band.ref = band.bufs[static_cast<size_t>(ref)].data();

    if (Status st = read_band_header(band, br); !st) return st;

    // Kachellänge zählt ab dem Anfang der ersten noch nicht gezählten Kachel (wie die Referenz: leere Kacheln
    // verschieben den Anfang nicht)
    size_t start = br.position();
    for (Tile& tile : band.tiles) {
        if (br.bit()) {
            if (Status st = empty_tile(band, tile); !st) return st;
            continue;
        }
        uint32_t len = 0;
        if (br.bit()) {
            len = br.bits(8);
            if (len == 255) len = br.bits(24);
        }
        br.align();
        if (len == 0) return err("Kachellänge 0");
        if (Status st = read_mb_info(band, tile, br); !st) return st;
        if (Status st = decode_blocks(band, tile, br); !st) return st;
        if (br.overrun()) return err("Kachel über das Ende");
        if ((br.position() - start) / 8 != len)
            return err("Kachellänge " + std::to_string(len) + " statt " + std::to_string((br.position() - start) / 8));
        start += static_cast<size_t>(len) * 8;
    }
    br.align();
    if (br.overrun()) return err("Band über das Ende");
    return Ok{};
}

// ------------------------------------------------------------------ Ausgabe

// Helligkeit aus vier Wavelet-Bändern (LL, HL senkrechter Hochpass, LH waagerechter Hochpass, HH), Synthese 5/3 mit
// Wiederholung am Rand. Je Bandpunkt (i, j) entstehen die vier Bildpunkte (2i, 2j) bis (2i + 1, 2j + 1); Gewichte in
// 1/64.
void Indeo5Decoder::State::recompose53(const Plane& p, uint8_t* dst_y) {
    const Band& b0 = p.bands[0];
    const int pitch = b0.pitch;
    const int16_t* ll = b0.cur;
    const int16_t* hl = p.bands[1].cur;
    const int16_t* lh = p.bands[2].cur;
    const int16_t* hh = p.bands[3].cur;
    const int cols = (p.width + 1) / 2, rows = (p.height + 1) / 2;
    for (int j = 0; j < rows; ++j) {
        const int jm = j > 0 ? j - 1 : 0;
        const int jp = 2 * j + 2 >= p.height ? j : j + 1;
        const int r0 = j * pitch, rm = jm * pitch, rp = jp * pitch;
        for (int i = 0; i < cols; ++i) {
            const int im = i > 0 ? i - 1 : 0;
            const int ip = 2 * i + 2 >= p.width ? i : i + 1;
            // LL: Tiefpass in beide Richtungen
            const int a = ll[r0 + i], b = ll[r0 + ip], c = ll[rp + i], d = ll[rp + ip];
            int p00 = 16 * a, p01 = 8 * (a + b), p10 = 8 * (a + c), p11 = 4 * (a + b + c + d);
            // HL: senkrecht Hochpass, waagerecht Tiefpass
            const int hl_v = hl[rm + i] - 6 * hl[r0 + i] + hl[rp + i];
            const int hl_vn = hl[rm + ip] - 6 * hl[r0 + ip] + hl[rp + ip];
            // Ungerade Zeilen: Gewichte 2, -12, 1 über die Zeilen j - 1, j, j + 1, wie die Referenz; nicht 1, -6, 1 wie
            // beim HH-Band. Gemessen am Intro und am Blue-Tongue-Logo (mittlere Abweichung jeder Zeile vom Mittel ihrer
            // Nachbarn): so sind gerade und ungerade Zeilen gleich scharf (Verhältnis 1,00 bzw. 1,08), mit 1, -6, 1
            // wären ungerade Zeilen glatter (0,68 bzw. 0,78), also Streifen.
            const int hl_odd = hl_v + hl[rm + i] - 6 * hl[r0 + i];
            p00 += 8 * (hl[r0 + i] + hl[rm + i]);
            p01 += 4 * (hl[r0 + i] + hl[rm + i] + hl[rm + ip] + hl[r0 + ip]);
            p10 += 4 * hl_odd;
            p11 += 2 * (hl_odd + hl_vn);
            // LH: senkrecht Tiefpass, waagerecht Hochpass
            const int lh_e = lh[r0 + im] + lh[r0 + i];
            const int lh_o = lh[r0 + im] - 6 * lh[r0 + i] + lh[r0 + ip];
            p00 += 8 * lh_e;
            p01 += 4 * lh_o;
            p10 += 4 * (lh_e + lh[rp + im] + lh[rp + i]);
            p11 += 2 * (lh_o + lh[rp + im] - 6 * lh[rp + i] + lh[rp + ip]);
            // HH: Hochpass in beide Richtungen
            const int h_m = hh[rm + im] + hh[r0 + im];
            const int h_0 = hh[rm + i] + hh[r0 + i];
            const int h_p = hh[rm + ip] + hh[r0 + ip];
            const int v_m = hh[rm + im] - 6 * hh[r0 + im] + hh[rp + im];
            const int v_0 = hh[rm + i] - 6 * hh[r0 + i] + hh[rp + i];
            const int v_p = hh[rm + ip] - 6 * hh[r0 + ip] + hh[rp + ip];
            p00 += 4 * (h_m + h_0);
            p01 += 2 * (h_m - 6 * h_0 + h_p);
            p10 += 2 * (v_m + v_0);
            p11 += v_m - 6 * v_0 + v_p;

            const int x = 2 * i, y = 2 * j;
            uint8_t* o = dst_y + static_cast<size_t>(y) * static_cast<size_t>(p.width) + static_cast<size_t>(x);
            o[0] = clip_byte((p00 >> 6) + 128);
            if (x + 1 < p.width) o[1] = clip_byte((p01 >> 6) + 128);
            if (y + 1 < p.height) {
                o[p.width] = clip_byte((p10 >> 6) + 128);
                if (x + 1 < p.width) o[p.width + 1] = clip_byte((p11 >> 6) + 128);
            }
        }
    }
}

void Indeo5Decoder::State::output() {
    set_output_size(planes[0].width, planes[0].height);
    if (scalable) {
        recompose53(planes[0], out.y.data());
    } else {
        const Band& b = planes[0].bands[0];
        for (int y = 0; y < planes[0].height; ++y)
            for (int x = 0; x < planes[0].width; ++x)
                out.y[static_cast<size_t>(y * planes[0].width + x)] = clip_byte(b.cur[y * b.pitch + x] + 128);
    }
    // Ebene 1 ist V, Ebene 2 ist U (YVU9)
    for (int p = 1; p <= 2; ++p) {
        const Plane& pl = planes[static_cast<size_t>(p)];
        const Band& b = pl.bands[0];
        std::vector<uint8_t>& dst_c = p == 1 ? out.v : out.u;
        for (int y = 0; y < pl.height; ++y)
            for (int x = 0; x < pl.width; ++x)
                dst_c[static_cast<size_t>(y * pl.width + x)] = clip_byte(b.cur[y * b.pitch + x] + 128);
    }
}

// ================================================================== Dekoder

Indeo5Decoder::Indeo5Decoder(int width, int height) : s_(std::make_unique<State>(width, height)) {}
Indeo5Decoder::~Indeo5Decoder() = default;
Indeo5Decoder::Indeo5Decoder(Indeo5Decoder&&) noexcept = default;
Indeo5Decoder& Indeo5Decoder::operator=(Indeo5Decoder&&) noexcept = default;

const YuvFrame& Indeo5Decoder::frame() const { return s_->out; }
int Indeo5Decoder::width() const { return s_->out.width; }
int Indeo5Decoder::height() const { return s_->out.height; }
bool Indeo5Decoder::scalable() const { return s_->scalable; }

Result<Indeo5Frame> Indeo5Decoder::decode(std::span<const uint8_t> chunk) {
    State& s = *s_;
    if (chunk.empty()) return Indeo5Frame{Indeo5FrameType::Null, s.number, false};  // leerer Chunk: Bild bleibt
    BitReader br(chunk);
    if (Status st = s.read_picture_header(br); !st) {
        s.need_intra = true;
        return Error{st.error()};
    }
    if (s.type == Indeo5FrameType::Null && (s.need_intra || !s.config_valid))
        return Indeo5Frame{s.type, s.number, false};  // nichts zu wiederholen, aber auch kein Fehler
    if (!s.config_valid) return Error{"kein gültiger GOP-Kopf, warte auf Schlüsselbild"};
    if (s.gop_flags & 0x20) return Error{"geschützter Strom nicht unterstützt"};
    if (s.need_intra && s.type != Indeo5FrameType::Intra) return Error{"Zwischenbild ohne gültiges Bezugsbild"};

    s.switch_buffers();
    if (s.type == Indeo5FrameType::Null) {
        // Bild bleibt stehen. Referenz (libavcodec): meldet bei skalierbaren Strömen hier einen
        // Fehler und gibt kein Bild aus; der Bezug für das Folgebild ist in beiden Fällen derselbe.
        return Indeo5Frame{s.type, s.number, false};
    }
    for (Plane& pl : s.planes) {
        for (Band& band : pl.bands) {
            if (Status st = s.decode_band(band, br); !st) {
                s.need_intra = true;
                return Error{"Ebene " + std::to_string(band.plane) + " Band " + std::to_string(band.index) + ": " +
                             st.error()};
            }
        }
    }
    s.output();
    s.need_intra = false;
    return Indeo5Frame{s.type, s.number, true};
}

// ================================================================== RGBA

bool yuv410_to_rgba(const YuvFrame& in, std::span<uint8_t> out, size_t pitch) {
    const int w = in.width, h = in.height, cw = in.chroma_width, ch = in.chroma_height;
    if (w < 1 || h < 1 || cw < 1 || ch < 1) return false;
    if (in.y.size() < static_cast<size_t>(w) * static_cast<size_t>(h) ||
        in.u.size() < static_cast<size_t>(cw) * static_cast<size_t>(ch) || in.v.size() < in.u.size())
        return false;
    if (pitch < static_cast<size_t>(w) * 4 || out.size() < pitch * static_cast<size_t>(h - 1) + static_cast<size_t>(w) * 4)
        return false;

    // Farbwert (i, j) gilt für die Bildpunkte 4i..4i+3; seine Mitte liegt bei 4i + 1,5. Position in Achteln.
    struct Tap {
        int i0, i1, w1;  // Gewicht w1 von 8 für i1
    };
    auto taps = [](int n, int cn) {
        std::vector<Tap> t(static_cast<size_t>(n));
        for (int x = 0; x < n; ++x) {
            const int pos = 2 * x - 3;  // (x - 1,5) / 4 in Achteln
            int i0 = pos >> 3;
            int frac = pos & 7;
            if (i0 < 0) {
                i0 = 0;
                frac = 0;
            }
            const int i1 = std::min(i0 + 1, cn - 1);
            if (i0 > cn - 1) i0 = cn - 1;
            t[static_cast<size_t>(x)] = Tap{i0, i1, frac};
        }
        return t;
    };
    const std::vector<Tap> tx = taps(w, cw), ty = taps(h, ch);

    for (int y = 0; y < h; ++y) {
        const Tap& vy = ty[static_cast<size_t>(y)];
        const uint8_t* u0 = in.u.data() + static_cast<size_t>(vy.i0) * static_cast<size_t>(cw);
        const uint8_t* u1 = in.u.data() + static_cast<size_t>(vy.i1) * static_cast<size_t>(cw);
        const uint8_t* v0 = in.v.data() + static_cast<size_t>(vy.i0) * static_cast<size_t>(cw);
        const uint8_t* v1 = in.v.data() + static_cast<size_t>(vy.i1) * static_cast<size_t>(cw);
        const int wy1 = vy.w1, wy0 = 8 - vy.w1;
        const uint8_t* yl = in.y.data() + static_cast<size_t>(y) * static_cast<size_t>(w);
        uint8_t* o = out.data() + static_cast<size_t>(y) * pitch;
        for (int x = 0; x < w; ++x) {
            const Tap& vx = tx[static_cast<size_t>(x)];
            const int wx1 = vx.w1, wx0 = 8 - vx.w1;
            // Farbe in 1/64
            const int u = (u0[vx.i0] * wx0 + u0[vx.i1] * wx1) * wy0 + (u1[vx.i0] * wx0 + u1[vx.i1] * wx1) * wy1;
            const int v = (v0[vx.i0] * wx0 + v0[vx.i1] * wx1) * wy0 + (v1[vx.i0] * wx0 + v1[vx.i1] * wx1) * wy1;
            const int c = (yl[x] - 16) * 64;
            const int d = u - 128 * 64;
            const int e = v - 128 * 64;
            // BT.601, ganzzahlige Faktoren mal 256 (298, 409, 100, 208, 516)
            o[0] = clip_byte((298 * c + 409 * e + 128 * 64) >> 14);
            o[1] = clip_byte((298 * c - 100 * d - 208 * e + 128 * 64) >> 14);
            o[2] = clip_byte((298 * c + 516 * d + 128 * 64) >> 14);
            o[3] = 255;
            o += 4;
        }
    }
    return true;
}

std::vector<uint8_t> yuv410_to_rgba(const YuvFrame& in) {
    std::vector<uint8_t> out(static_cast<size_t>(std::max(in.width, 0)) * static_cast<size_t>(std::max(in.height, 0)) * 4);
    if (!yuv410_to_rgba(in, out, static_cast<size_t>(std::max(in.width, 0)) * 4)) out.clear();
    return out;
}

}  // namespace restta::video
