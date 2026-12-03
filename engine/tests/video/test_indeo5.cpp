// Tests des Indeo-5-Dekoders (video/indeo5.h): Bitleser, Kodebücher und Tabellen an erfundenen Daten, Robustheit
// gegen Müll; mit RESTTA_DATA alle Bilder der drei Videos der Installation.
#include "test.h"

#include "core/files.h"
#include "core/random.h"
#include "video/avi.h"
#include "video/indeo5.h"
#include "video/video_table.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::video;

namespace {

// Schreibt Bits wie der Bitleser sie liest: erstes Bit in Bit 0 des ersten Bytes.
struct BitWriter {
    std::vector<uint8_t> bytes;
    size_t pos = 0;
    void bit(bool b) {
        if ((pos >> 3) >= bytes.size()) bytes.push_back(0);
        if (b) bytes[pos >> 3] = static_cast<uint8_t>(bytes[pos >> 3] | (1u << (pos & 7)));
        ++pos;
    }
    void bits(uint32_t v, int n) {
        for (int i = 0; i < n; ++i) bit(((v >> i) & 1) != 0);
    }
    // Symbol nach der Zeilenbeschreibung (Einsen, Null außer in der letzten Zeile, Zusatzbits höchstes zuerst).
    void symbol(const indeo5::CodebookDesc& d, int sym) {
        int first = 0;
        for (int r = 0; r < d.rows; ++r) {
            const int n = 1 << d.extra_bits[static_cast<size_t>(r)];
            if (sym < first + n) {
                for (int i = 0; i < r; ++i) bit(true);
                if (r != d.rows - 1) bit(false);
                const int j = sym - first;
                for (int i = d.extra_bits[static_cast<size_t>(r)] - 1; i >= 0; --i) bit(((j >> i) & 1) != 0);
                return;
            }
            first += n;
        }
    }
};

uint64_t fnv1a(uint64_t h, const std::vector<uint8_t>& v) {
    for (uint8_t b : v) {
        h ^= b;
        h *= 0x100000001b3ull;
    }
    return h;
}

bool uniform(const std::vector<uint8_t>& v) {
    if (v.empty()) return true;
    const auto [lo, hi] = std::minmax_element(v.begin(), v.end());
    return *lo == *hi;
}

std::string slug(std::string_view path) {
    std::string s(path);
    std::transform(s.begin(), s.end(), s.begin(), [](char c) { return c == ' ' ? '_' : c; });
    return s;
}

}  // namespace

TEST("video: indeo5 Bitleser liest ab Bit 0, gibt hinter dem Ende Nullbits") {
    const uint8_t data[] = {0xb5, 0x3c, 0xff};  // 1011 0101, 0011 1100
    indeo5::BitReader br(data);
    CHECK_EQ(br.bits(3), 5u);       // Bits 0..2 von 0xb5: 101
    CHECK(!br.bit());               // Bit 3: 0
    CHECK_EQ(br.bits(8), 0xcbu);    // Bits 4..7 von 0xb5 (1011) und 0..3 von 0x3c (1100)
    CHECK_EQ(br.position(), 12u);
    br.align();
    CHECK_EQ(br.position(), 16u);
    CHECK_EQ(br.bits(8), 0xffu);
    CHECK(!br.overrun());
    CHECK_EQ(br.bits(5), 0u);
    CHECK(br.overrun());

    const uint8_t word[] = {0x78, 0x56, 0x34, 0x12};
    indeo5::BitReader w(word);
    CHECK_EQ(w.bits(32), 0x12345678u);
    indeo5::BitReader z(word);
    CHECK_EQ(z.bits(0), 0u);
    CHECK_EQ(z.position(), 0u);
}

TEST("video: indeo5 Vorzeichen im niedrigsten Bit") {
    CHECK_EQ(indeo5::to_signed(0), 0);
    CHECK_EQ(indeo5::to_signed(1), 1);
    CHECK_EQ(indeo5::to_signed(2), -1);
    CHECK_EQ(indeo5::to_signed(3), 2);
    CHECK_EQ(indeo5::to_signed(4), -2);
    CHECK_EQ(indeo5::to_signed(16383), 8192);
}

TEST("video: indeo5 Kodebuch aus erfundener Beschreibung") {
    // Zeile 0: 2 Kodes "0x", Zeile 1: 4 Kodes "10xx", Zeile 2 (letzte): 1 Kode "11"
    indeo5::CodebookDesc d;
    d.rows = 3;
    d.extra_bits = {1, 2, 0};
    auto cb = indeo5::Codebook::make(d);
    REQUIRE(cb.ok());
    CHECK_EQ(cb->symbols(), 7);

    BitWriter bw;
    const int seq[] = {0, 1, 2, 3, 4, 5, 6, 6, 0, 5};
    for (int s : seq) bw.symbol(d, s);
    // Kode 3 ist "1001": nach Zeile 1 (Einsen 1, Null) die Zusatzbits 01 höchstes zuerst
    indeo5::BitReader br(bw.bytes);
    for (int s : seq) CHECK_EQ(cb->decode(br), s);
    CHECK_EQ(br.position(), bw.pos);

    // Bitmuster von Hand: "0 1" = Symbol 1, "1 0 1 1" = Symbol 5, "1 1" = Symbol 6
    BitWriter hand;
    for (bool b : {false, true, true, false, true, true, true, true}) hand.bit(b);
    indeo5::BitReader hb(hand.bytes);
    CHECK_EQ(cb->decode(hb), 1);
    CHECK_EQ(cb->decode(hb), 5);
    CHECK_EQ(cb->decode(hb), 6);
}

TEST("video: indeo5 Kodebuch prüft Länge, Zeilen und die Grenze von 256 Symbolen") {
    indeo5::CodebookDesc too_long;
    too_long.rows = 2;
    too_long.extra_bits = {12, 1};  // erste Zeile: 12 + Null = 13 Bit, erlaubt; zweite: 1 + 1 = 2
    CHECK(indeo5::Codebook::make(too_long).ok());
    too_long.extra_bits = {13, 1};  // 14 Bit
    CHECK(!indeo5::Codebook::make(too_long).ok());
    indeo5::CodebookDesc none;
    CHECK(!indeo5::Codebook::make(none).ok());

    // Mehr als 256 Kodes: Zeilen danach zählen nicht, ihr Kode liefert -1 (und ist nicht zu lang)
    indeo5::CodebookDesc big;
    big.rows = 3;
    big.extra_bits = {8, 8, 15};
    auto cb = indeo5::Codebook::make(big);
    REQUIRE(cb.ok());
    CHECK_EQ(cb->symbols(), 256);
    BitWriter bw;
    bw.bit(false);
    bw.bits(0xff, 8);  // Symbol 255 (Zusatzbits alle 1)
    bw.bit(true);
    bw.bit(false);
    bw.bits(0, 8);  // Zeile 1: Symbol 256, gibt es nicht
    indeo5::BitReader br(bw.bytes);
    CHECK_EQ(cb->decode(br), 255);
    CHECK_EQ(cb->decode(br), -1);

    // Ein Symbol ohne Zusatzbits: Kode ist ein Nullbit
    indeo5::CodebookDesc one;
    one.rows = 1;
    auto c1 = indeo5::Codebook::make(one);
    REQUIRE(c1.ok());
    const uint8_t bits[] = {0x02};  // 0, dann 1
    indeo5::BitReader b1(bits);
    CHECK_EQ(c1->decode(b1), 0);
    CHECK_EQ(c1->decode(b1), -1);
}

TEST("video: indeo5 Tabellen des Formats") {
    for (const auto* set : {&indeo5::kMacroblockCodebooks, &indeo5::kBlockCodebooks}) {
        for (const indeo5::CodebookDesc& d : *set) {
            auto cb = indeo5::Codebook::make(d);
            CHECK(cb.ok());
            int expect = 0;
            for (int r = 0; r < d.rows; ++r) expect += 1 << d.extra_bits[static_cast<size_t>(r)];
            if (cb.ok()) CHECK_EQ(cb->symbols(), std::min(expect, 256));
        }
    }
    for (const indeo5::RunValueMap& m : indeo5::kRunValueMaps) {
        CHECK(m.end_symbol != m.escape_symbol);
        CHECK_EQ(m.entries[m.end_symbol].run, 0);
        CHECK_EQ(m.entries[m.escape_symbol].run, 0);
        int zero_runs = 0;
        for (const indeo5::RunValue& e : m.entries) zero_runs += e.run == 0 ? 1 : 0;
        CHECK_EQ(zero_runs, 2);
    }
    CHECK_EQ(indeo5::kStandardSizes[0].width, 640);
    CHECK_EQ(indeo5::kStandardSizes[0].height, 480);

    const uint8_t zz4[16] = {0, 1, 4, 8, 5, 2, 3, 6, 9, 12, 13, 10, 7, 11, 14, 15};
    for (int i = 0; i < 16; ++i) CHECK_EQ(indeo5::zigzag4()[static_cast<size_t>(i)], zz4[i]);
    const uint8_t zz8_head[10] = {0, 1, 8, 16, 9, 2, 3, 10, 17, 24};
    for (int i = 0; i < 10; ++i) CHECK_EQ(indeo5::zigzag8()[static_cast<size_t>(i)], zz8_head[i]);
    CHECK_EQ(indeo5::zigzag8()[63], 63);
    CHECK_EQ(indeo5::columns8()[1], 8);
    CHECK_EQ(indeo5::columns8()[8], 1);
}

TEST("video: indeo5 Müll und leere Chunks ohne Absturz") {
    Indeo5Decoder dec(64, 48);
    CHECK_EQ(dec.width(), 64);
    CHECK_EQ(dec.frame().chroma_width, 16);
    CHECK_EQ(dec.frame().chroma_height, 12);
    auto empty = dec.decode({});
    REQUIRE(empty.ok());
    CHECK(!empty->changed);

    MsvcRand rng(7);
    std::vector<uint8_t> junk(300);
    for (int round = 0; round < 200; ++round) {
        for (uint8_t& b : junk) b = static_cast<uint8_t>(rng.next());
        if (round & 1) junk[0] = static_cast<uint8_t>(0x1f | (junk[0] & 0xe0));  // gültiger Startkode
        if (round % 4 == 1) junk[0] = 0x1f;                                     // Schlüsselbild
        auto r = dec.decode(junk);
        (void)r;  // Ergebnis gleich, nur kein Absturz
    }
    // Startkode fehlt
    const uint8_t bad[] = {0x00, 0x00};
    CHECK(!dec.decode(bad).ok());
    // Zwischenbild ohne Schlüsselbild
    Indeo5Decoder fresh(32, 32);
    const uint8_t inter[] = {0x3f, 0x00, 0x00, 0x00};
    CHECK(!fresh.decode(inter).ok());
    // Null-Bild ohne Schlüsselbild: Bild bleibt, kein Fehler
    const uint8_t null_frame[] = {0x9f, 0x00};
    auto n = fresh.decode(null_frame);
    CHECK(n.ok());
    if (n.ok()) CHECK(!n->changed);
}

TEST("video: indeo5 YUV 4:1:0 nach RGBA mit Zeilenabstand") {
    YuvFrame f;
    f.width = 8;
    f.height = 4;
    f.chroma_width = 2;
    f.chroma_height = 1;
    f.y.assign(32, 126);
    f.u.assign(2, 128);
    f.v.assign(2, 128);
    f.y[0] = 16;
    f.y[1] = 235;
    std::vector<uint8_t> out(16 * 4 * 4, 0x11);
    REQUIRE(yuv410_to_rgba(f, out, 16 * 4));
    CHECK_EQ(out[0], 0);    // Y 16 ist schwarz
    CHECK_EQ(out[4], 255);  // Y 235 ist weiß
    CHECK_EQ(out[8], 128);  // grau
    CHECK_EQ(out[9], 128);
    CHECK_EQ(out[10], 128);
    CHECK_EQ(out[11], 255);
    CHECK_EQ(out[8 * 4], 0x11);       // hinter der Bildbreite unberührt
    CHECK_EQ(out[16 * 4 + 3], 255);   // zweite Zeile beginnt beim Zeilenabstand
    CHECK(!yuv410_to_rgba(f, std::span<uint8_t>(out.data(), 100), 16 * 4));
    CHECK(!yuv410_to_rgba(f, out, 7 * 4));

    // Farbe: U hoch macht Blau, V hoch macht Rot
    f.u = {255, 128};
    f.v = {128, 255};
    const std::vector<uint8_t> rgba = yuv410_to_rgba(f);
    REQUIRE(rgba.size() == 8 * 4 * 4);
    CHECK(rgba[2 * 4 + 2] > rgba[2 * 4 + 0]);  // x = 2: noch ganz im ersten Farbwert
    CHECK(rgba[7 * 4 + 0] > rgba[7 * 4 + 2]);  // x = 7: im zweiten
}

TEST("video: indeo5 alle Bilder der drei Videos (Daten)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);

    // Prüfsumme: FNV-1a 64 über Y, U, V des Bilds nach jedem Chunk (Null-Bilder wiederholen das vorige). Stand 3.12.:
    // alle Bilder außer den Null-Bildern gleich der Dekodierung von libavcodec 7.1.1 (ffmpeg -f rawvideo -pix_fmt
    // yuv410p), Abgleich außerhalb des Repos; libavcodec gibt für Null-Bilder skalierbarer Ströme kein Bild aus.
    struct Expect {
        size_t frames;
        int width, height;
        bool scalable;
        int nulls;
        uint64_t checksum;
    };
    const Expect expect[] = {{223, 640, 480, false, 0, 0xb7b6cb066935cceaull},
                             {379, 640, 344, true, 1, 0x920038a87ab6a666ull},
                             {1973, 640, 256, true, 37, 0x3983c487d0a16a71ull}};
    const auto movies = intro_movies();
    REQUIRE(movies.size() == 3);

    for (size_t m = 0; m < movies.size(); ++m) {
        auto file = AviFile::open(fs, movies[m]);
        if (!file.ok()) test::fail(__FILE__, __LINE__, std::string(movies[m]) + ": " + file.error());
        REQUIRE(file.ok());
        const int vs = file->find_stream(StreamType::Video);
        REQUIRE(vs >= 0);
        const AviStream& st = file->streams()[static_cast<size_t>(vs)];
        REQUIRE(st.video.has_value());
        CHECK(fourcc_is(st.video->compression, "IV50"));
        const size_t count = file->chunk_count(vs);
        CHECK_EQ(count, expect[m].frames);

        std::vector<std::vector<uint8_t>> chunks(count);
        for (size_t i = 0; i < count; ++i) {
            auto c = file->read_chunk(vs, i);
            REQUIRE(c.ok());
            chunks[i] = c.take();
        }

        uint64_t sums[2] = {};
        for (int run = 0; run < 2; ++run) {
            Indeo5Decoder dec(st.video->width, st.video->height);
            uint64_t h = 0xcbf29ce484222325ull;
            int errors = 0, uniform_frames = 0, nulls = 0;
            bool middle_uniform = true;
            for (size_t i = 0; i < count; ++i) {
                auto r = dec.decode(chunks[i]);
                if (!r.ok()) {
                    if (errors++ < 5)
                        test::fail(__FILE__, __LINE__, slug(movies[m]) + " Bild " + std::to_string(i) + ": " + r.error());
                    continue;
                }
                if (!r->changed) ++nulls;
                const YuvFrame& f = dec.frame();
                h = fnv1a(fnv1a(fnv1a(h, f.y), f.u), f.v);
                if (uniform(f.y)) ++uniform_frames;
                if (i == count / 2) middle_uniform = uniform(f.y);
            }
            CHECK_EQ(errors, 0);
            CHECK_EQ(dec.width(), expect[m].width);
            CHECK_EQ(dec.height(), expect[m].height);
            CHECK_EQ(dec.scalable(), expect[m].scalable);
            CHECK(!middle_uniform);
            CHECK(uniform_frames * 2 < static_cast<int>(count));
            CHECK_EQ(nulls, expect[m].nulls);
            sums[run] = h;
            if (run == 0)
                std::printf("  %s: %zu Bilder, %d leer (Null), %d einfarbig, Prüfsumme %016llx\n", slug(movies[m]).c_str(),
                            count, nulls, uniform_frames, static_cast<unsigned long long>(h));
        }
        CHECK_EQ(sums[0], sums[1]);
        CHECK_EQ(sums[0], expect[m].checksum);

        // Gekippte Bits in echten Bildern: Fehler erlaubt, Absturz nicht
        MsvcRand rng(static_cast<uint32_t>(1234 + m));
        Indeo5Decoder dec(st.video->width, st.video->height);
        for (size_t i = 0; i < std::min<size_t>(count, 60); ++i) {
            std::vector<uint8_t> c = chunks[i];
            if (!c.empty() && i % 3 == 2) {
                for (int k = 0; k < 4; ++k) {
                    const size_t at = static_cast<size_t>(rng.next()) % c.size();
                    c[at] = static_cast<uint8_t>(c[at] ^ (1u << (rng.next() & 7)));
                }
            }
            if (i % 7 == 6) c.resize(c.size() / 2);  // abgeschnitten
            auto r = dec.decode(c);
            (void)r;
        }
    }
}
