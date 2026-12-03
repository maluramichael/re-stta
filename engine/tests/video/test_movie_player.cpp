// Tests des Filmspielers (video/movie_player.h, Paket w7-film).
//
// Ohne Spieldateien: Fehlerfälle und kleine selbst gebaute AVIs (leere Videochunks, die der Dekoder als "Bild wie
// zuvor" annimmt, dazu PCM-Ton mit bekannten Samples) für Bildtakt, Ende, Ringpuffer und Unterlauf.
// Mit RESTTA_DATA: alle drei Filme der Installation vollständig mit advance(1/30), Bilder und Ton gegen einen direkten
// Lauf von AviFile, Indeo5Decoder, yuv410_to_rgba und dem ADPCM-Blockdekoder.
#include "test.h"

#include "audio/adpcm.h"
#include "core/binary.h"
#include "core/files.h"
#include "video/avi.h"
#include "video/indeo5.h"
#include "video/movie_player.h"
#include "video/video_table.h"

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::video;

namespace {

// RIFF-Bytes für kleine Test-AVIs.
struct Riff {
    std::vector<uint8_t> b;

    void u8(uint8_t v) { b.push_back(v); }
    void u16(uint16_t v) {
        u8(static_cast<uint8_t>(v));
        u8(static_cast<uint8_t>(v >> 8));
    }
    void u32(uint32_t v) {
        u16(static_cast<uint16_t>(v));
        u16(static_cast<uint16_t>(v >> 16));
    }
    void id(const char* s) {
        for (int i = 0; i < 4; ++i) u8(static_cast<uint8_t>(s[i]));
    }
    size_t begin(const char* cid) {
        id(cid);
        u32(0);
        return b.size();
    }
    size_t begin_list(const char* type) {
        const size_t d = begin("LIST");
        id(type);
        return d;
    }
    void end(size_t data) {
        const size_t size = b.size() - data;
        store_le32(&b[data - 4], static_cast<uint32_t>(size));
        if (size & 1) u8(0);
    }
};

struct MovieSpec {
    bool video = true;
    const char* handler = "IV50";
    uint32_t rate = 25, scale = 1;
    uint32_t length = 10;        // strh length des Videostroms
    uint32_t video_chunks = 10;  // leere Videochunks in movi
    int width = 32, height = 16;
    bool audio = true;
    uint32_t audio_rate = 22050;
    uint16_t channels = 2;
    std::vector<std::vector<int16_t>> audio_chunks;  // PCM 16 Bit, Kanäle verschränkt
};

std::vector<uint8_t> make_movie(const MovieSpec& s) {
    Riff r;
    const size_t riff = r.begin("RIFF");
    r.id("AVI ");
    const size_t hdrl = r.begin_list("hdrl");
    const size_t avih = r.begin("avih");
    const uint32_t streams = (s.video ? 1u : 0u) + (s.audio ? 1u : 0u);
    for (uint32_t v : {40000u, 0u, 0u, kAvifHasIndex, s.length, 0u, streams, 4096u, static_cast<uint32_t>(s.width),
                       static_cast<uint32_t>(s.height), 0u, 0u, 0u, 0u})
        r.u32(v);
    r.end(avih);
    if (s.video) {
        const size_t strl = r.begin_list("strl");
        const size_t strh = r.begin("strh");
        r.id("vids");
        r.id(s.handler);
        r.u32(0);
        r.u16(0);
        r.u16(0);
        for (uint32_t v : {0u, s.scale, s.rate, 0u, s.length, 4096u, 10000u, 0u}) r.u32(v);
        for (uint32_t v : {0u, 0u, static_cast<uint32_t>(s.width), static_cast<uint32_t>(s.height)}) r.u32(v);
        r.end(strh);
        const size_t strf = r.begin("strf");
        r.u32(40);
        r.u32(static_cast<uint32_t>(s.width));
        r.u32(static_cast<uint32_t>(s.height));
        r.u16(1);
        r.u16(24);
        r.id(s.handler);
        for (uint32_t v : {0u, 0u, 0u, 0u, 0u}) r.u32(v);
        r.end(strf);
        r.end(strl);
    }
    uint32_t audio_frames = 0;
    for (const auto& c : s.audio_chunks) audio_frames += static_cast<uint32_t>(c.size() / s.channels);
    if (s.audio) {
        const size_t strl = r.begin_list("strl");
        const size_t strh = r.begin("strh");
        r.id("auds");
        r.u32(0);
        r.u32(0);
        r.u16(0);
        r.u16(0);
        const uint32_t align = 2u * s.channels;
        for (uint32_t v : {0u, align, s.audio_rate * align, 0u, audio_frames, 4096u, 10000u, align}) r.u32(v);
        for (int i = 0; i < 4; ++i) r.u16(0);
        r.end(strh);
        const size_t strf = r.begin("strf");
        r.u16(kWaveFormatPcm);
        r.u16(s.channels);
        r.u32(s.audio_rate);
        r.u32(s.audio_rate * align);
        r.u16(static_cast<uint16_t>(align));
        r.u16(16);
        r.end(strf);
        r.end(strl);
    }
    r.end(hdrl);

    struct Entry {
        std::string id;
        size_t head;
        uint32_t size;
        uint32_t flags;
    };
    std::vector<Entry> entries;
    const size_t movi = r.begin_list("movi");
    const char* vid = "00dc";
    const char* aid = s.video ? "01wb" : "00wb";
    const size_t n = std::max<size_t>(s.video ? s.video_chunks : 0, s.audio ? s.audio_chunks.size() : 0);
    for (size_t i = 0; i < n; ++i) {
        if (s.audio && i < s.audio_chunks.size()) {
            entries.push_back({aid, r.b.size(), static_cast<uint32_t>(s.audio_chunks[i].size() * 2), 0x10});
            const size_t d = r.begin(aid);
            for (int16_t v : s.audio_chunks[i]) r.u16(static_cast<uint16_t>(v));
            r.end(d);
        }
        if (s.video && i < s.video_chunks) {
            entries.push_back({vid, r.b.size(), 0, 0x10});
            const size_t d = r.begin(vid);
            r.end(d);
        }
    }
    r.end(movi);
    const size_t idx = r.begin("idx1");
    for (const Entry& e : entries) {
        r.id(e.id.c_str());
        r.u32(e.flags);
        r.u32(static_cast<uint32_t>(e.head - movi));
        r.u32(e.size);
    }
    r.end(idx);
    r.end(riff);
    return r.b;
}

// Schreibt bytes in einen frischen Testordner und liefert ein FileSystem darauf.
files::FileSystem write_movie(const char* dir_name, const char* file, const std::vector<uint8_t>& bytes) {
    files::FileSystem fs(test::temp_dir(dir_name));
    REQUIRE(fs.write_all(file, bytes));
    return fs;
}

// PCM-Chunks mit fortlaufenden Werten: Frame f hat links f & 0x7fff, rechts -(f & 0x7fff).
std::vector<std::vector<int16_t>> ramp_chunks(int chunks, int frames_per_chunk) {
    std::vector<std::vector<int16_t>> out;
    int f = 0;
    for (int c = 0; c < chunks; ++c) {
        std::vector<int16_t> v;
        for (int i = 0; i < frames_per_chunk; ++i, ++f) {
            v.push_back(static_cast<int16_t>(f & 0x7fff));
            v.push_back(static_cast<int16_t>(-(f & 0x7fff)));
        }
        out.push_back(std::move(v));
    }
    return out;
}

bool ramp_matches(const std::vector<int16_t>& got, int first_frame) {
    for (size_t i = 0; i + 1 < got.size(); i += 2) {
        const int f = first_frame + static_cast<int>(i / 2);
        if (got[i] != static_cast<int16_t>(f & 0x7fff) || got[i + 1] != static_cast<int16_t>(-(f & 0x7fff)))
            return false;
    }
    return true;
}

}  // namespace

TEST("video: Filmspieler Fehlerfälle") {
    files::FileSystem empty(test::temp_dir("video_movie_errors"));
    auto missing = MoviePlayer::open(empty, "FMV/gibtsnicht.avi");
    CHECK(!missing.ok());
    CHECK(missing.error().find("FMV/gibtsnicht.avi") != std::string::npos);

    MovieSpec only_audio;
    only_audio.video = false;
    only_audio.audio_chunks = ramp_chunks(2, 100);
    files::FileSystem fs = write_movie("video_movie_noaudio", "ton.avi", make_movie(only_audio));
    auto no_video = MoviePlayer::open(fs, "ton.avi");
    CHECK(!no_video.ok());
    CHECK(no_video.error().find("kein Videostrom") != std::string::npos);

    MovieSpec mjpg;
    mjpg.handler = "MJPG";
    REQUIRE(fs.write_all("mjpg.avi", make_movie(mjpg)));
    auto other = MoviePlayer::open(fs, "mjpg.avi");
    CHECK(!other.ok());
    CHECK(other.error().find("kein Videostrom") != std::string::npos);

    MovieSpec no_rate;
    no_rate.rate = 0;
    REQUIRE(fs.write_all("rate.avi", make_movie(no_rate)));
    CHECK(!MoviePlayer::open(fs, "rate.avi").ok());

    REQUIRE(fs.write_all("kaputt.avi", std::vector<uint8_t>{'R', 'I', 'F', 'F', 0, 0}));
    CHECK(!MoviePlayer::open(fs, "kaputt.avi").ok());
}

TEST("video: Filmspieler Bildtakt und Ende nach strh") {
    MovieSpec s;
    s.audio = false;
    s.rate = 25;
    s.length = 10;
    s.video_chunks = 10;
    files::FileSystem fs = write_movie("video_movie_takt", "takt.avi", make_movie(s));
    auto r = MoviePlayer::open(fs, "takt.avi");
    REQUIRE(r.ok());
    MoviePlayer p = r.take();
    CHECK_EQ(p.info().width, 32);
    CHECK_EQ(p.info().height, 16);
    CHECK_EQ(p.info().frame_count, 10);
    CHECK_NEAR(p.info().frames_per_second, 25.0, 1e-12);
    CHECK_NEAR(p.info().seconds, 0.4, 1e-12);
    CHECK_EQ(p.info().audio_rate, 0);
    CHECK_EQ(p.info().audio_channels, 0);
    CHECK(p.audio() == nullptr);
    CHECK_EQ(p.frame_index(), -1);
    CHECK(p.rgba().empty());

    // Bild i beginnt bei i / 25 s; Zeit 0 zeigt Bild 0.
    CHECK(!p.advance(0.0));  // leere Chunks: Bild wie zuvor, kein neues RGBA
    CHECK_EQ(p.frame_index(), 0);
    p.advance(0.039);
    CHECK_EQ(p.frame_index(), 0);
    p.advance(0.001);
    CHECK_EQ(p.frame_index(), 1);
    p.advance(0.12);  // 0,16 s: Bilder 2 bis 4 auf einmal
    CHECK_EQ(p.frame_index(), 4);
    p.advance(-1.0);  // rückwärts zählt nicht
    CHECK_NEAR(p.time(), 0.16, 1e-12);
    CHECK(!p.finished());
    p.advance(0.2);  // 0,36 s: Bild 9 ist das letzte, läuft bis 0,4 s
    CHECK_EQ(p.frame_index(), 9);
    CHECK(!p.finished());
    p.advance(0.04);
    CHECK(p.finished());
    CHECK_EQ(p.decode_errors(), 0);
    CHECK(p.rgba().empty());

    // Index kürzer als strh length: fehlende Bilder zählen als Fehler, das letzte gute bleibt.
    MovieSpec shorter = s;
    shorter.video_chunks = 7;
    REQUIRE(fs.write_all("kurz.avi", make_movie(shorter)));
    auto k = MoviePlayer::open(fs, "kurz.avi");
    REQUIRE(k.ok());
    k->advance(1.0);
    CHECK(k->finished());
    CHECK_EQ(k->decode_errors(), 3);
    CHECK_EQ(k->frame_index(), 6);
}

TEST("video: Filmspieler Ton im Ringpuffer, Unterlauf und Ende") {
    MovieSpec s;
    s.rate = 25;
    s.length = 75;  // 3 s Bild
    s.video_chunks = 75;
    s.audio_rate = 22050;
    s.audio_chunks = ramp_chunks(6, 11025);  // 6 x 0,5 s Ton
    files::FileSystem fs = write_movie("video_movie_ton", "ton.avi", make_movie(s));
    auto r = MoviePlayer::open(fs, "ton.avi");
    REQUIRE(r.ok());
    MoviePlayer p = r.take();
    CHECK_EQ(p.info().audio_rate, 22050);
    CHECK_EQ(p.info().audio_channels, 2);
    auto src = p.audio();
    REQUIRE(src != nullptr);
    CHECK_EQ(src->rate(), 22050);
    CHECK_EQ(src->channels(), 2);
    // Vorlauf nach open: bis 1 s (zwei Chunks).
    CHECK_EQ(p.audio_frames_queued(), uint64_t{22050});

    std::vector<int16_t> buf(2 * 30000);
    // Mehr lesen als da ist: echter Ton, dann Stille, und trotzdem volle Länge (kein Ende für den Mischer).
    CHECK_EQ(src->read(buf.data(), 30000), 30000);
    CHECK(ramp_matches(std::vector<int16_t>(buf.begin(), buf.begin() + 2 * 22050), 0));
    CHECK(std::all_of(buf.begin() + 2 * 22050, buf.end(), [](int16_t v) { return v == 0; }));

    p.advance(0.0);
    CHECK_EQ(p.audio_frames_queued(), uint64_t{22050});
    p.advance(1.0);  // bis 2 s
    CHECK_EQ(p.audio_frames_queued(), uint64_t{44100});
    std::vector<int16_t> next(2 * 22050);
    CHECK_EQ(src->read(next.data(), 22050), 22050);
    CHECK(ramp_matches(next, 22050));

    // Sprung hinter das Ende: der Rest des Tons bis zum Ende des Films kommt vollständig, dann endet der Strom.
    p.advance(5.0);
    CHECK(p.finished());
    CHECK_EQ(p.frame_index(), 74);
    CHECK_EQ(p.audio_frames_queued(), uint64_t{66150});
    std::vector<int16_t> rest(2 * 30000);
    CHECK_EQ(src->read(rest.data(), 30000), 22050);
    rest.resize(2 * 22050);
    CHECK(ramp_matches(rest, 44100));
    CHECK_EQ(src->read(rest.data(), 100), 0);

    // Nach dem Zerstören des Spielers liefert die Quelle nichts mehr (der Mischer darf sie noch halten).
    MovieSpec s2 = s;
    REQUIRE(fs.write_all("ton2.avi", make_movie(s2)));
    std::shared_ptr<audio::StreamSource> held;
    {
        auto r2 = MoviePlayer::open(fs, "ton2.avi");
        REQUIRE(r2.ok());
        held = r2->audio();
    }
    REQUIRE(held != nullptr);
    std::vector<int16_t> tmp(200);
    CHECK_EQ(held->read(tmp.data(), 100), 0);
}

TEST("video: Filmspieler Ton länger als der Film endet mit dem letzten Bild") {
    MovieSpec s;
    s.rate = 25;
    s.length = 25;  // 1 s Bild
    s.video_chunks = 25;
    s.audio_chunks = ramp_chunks(8, 11025);  // 4 s Ton
    files::FileSystem fs = write_movie("video_movie_lang", "lang.avi", make_movie(s));
    auto r = MoviePlayer::open(fs, "lang.avi");
    REQUIRE(r.ok());
    MoviePlayer p = r.take();
    auto src = p.audio();
    REQUIRE(src != nullptr);
    uint64_t read = 0;
    std::vector<int16_t> buf;
    for (int i = 0; i < 40 && !p.finished(); ++i) {
        p.advance(1.0 / 30.0);
        const uint64_t avail = p.audio_frames_queued() - read;
        buf.resize(static_cast<size_t>(avail) * 2);
        CHECK_EQ(src->read(buf.data(), static_cast<int>(avail)), static_cast<int>(avail));
        read += avail;
    }
    CHECK(p.finished());
    // Vorlauf (1 s) über das Ende hinaus ist schon im Strom, danach kommt nichts mehr.
    const uint64_t at_end = p.audio_frames_queued();
    CHECK(at_end >= 22050u);
    CHECK(at_end <= 3u * 22050u);
    p.advance(1.0);
    CHECK_EQ(p.audio_frames_queued(), at_end);
    std::vector<int16_t> tail(2 * 1000);
    CHECK_EQ(src->read(tail.data(), 1000), 0);
}

// Abnahme w7-film: alle drei Filme vollständig, Bild 0, ein mittleres und das letzte Bild Byte für Byte gleich einem
// direkten Lauf, Ton vollständig und Sample für Sample gleich.
TEST("video: Filmspieler alle drei Filme bitgleich zum direkten Dekoderlauf (Spieldateien)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    files::FileSystem fs(dir);

    for (std::string_view path : intro_movies()) {
        // Direkter Lauf: Bilder 0, Mitte, letztes als RGBA; Ton aller Chunks.
        auto file = AviFile::open(fs, path);
        REQUIRE(file.ok());
        const int vs = file->find_stream(StreamType::Video);
        const int as = file->find_stream(StreamType::Audio);
        REQUIRE(vs >= 0);
        REQUIRE(as >= 0);
        const AviStream& v = file->streams()[static_cast<size_t>(vs)];
        const AviStream& a = file->streams()[static_cast<size_t>(as)];
        REQUIRE(v.video.has_value());
        REQUIRE(a.audio.has_value());
        const int length = static_cast<int>(v.length);
        const int targets[3] = {0, length / 2, length - 1};
        std::vector<uint8_t> ref[3];
        {
            Indeo5Decoder dec(v.video->width, v.video->height);
            for (int i = 0; i < length; ++i) {
                auto c = file->read_chunk(vs, static_cast<size_t>(i));
                REQUIRE(c.ok());
                REQUIRE(dec.decode(*c).ok());
                for (int t = 0; t < 3; ++t)
                    if (targets[t] == i) ref[t] = yuv410_to_rgba(dec.frame());
            }
        }
        const WaveFormat& wf = *a.audio;
        const int ch = wf.channels;
        std::vector<int16_t> ref_audio;
        std::vector<audio::adpcm::Coef> coefs;
        for (int i = 0; i < wf.coef_count; ++i) coefs.push_back({wf.coefs[i][0], wf.coefs[i][1]});
        for (size_t n = 0; n < file->chunk_count(as); ++n) {
            auto c = file->read_chunk(as, n);
            REQUIRE(c.ok());
            if (wf.format_tag == kWaveFormatPcm) {
                for (size_t i = 0; i + 1 < c->size(); i += 2)
                    ref_audio.push_back(static_cast<int16_t>(static_cast<uint16_t>((*c)[i] | ((*c)[i + 1] << 8))));
                continue;
            }
            for (size_t pos = 0; pos < c->size(); pos += wf.block_align) {
                const size_t size = std::min<size_t>(wf.block_align, c->size() - pos);
                std::vector<int16_t> out(static_cast<size_t>(wf.samples_per_block) * ch);
                const int got = audio::adpcm::decode_block(&(*c)[pos], size, ch, wf.samples_per_block, coefs.data(),
                                                           static_cast<int>(coefs.size()), out.data(),
                                                           wf.samples_per_block);
                REQUIRE(got > 0);
                ref_audio.insert(ref_audio.end(), out.begin(), out.begin() + static_cast<ptrdiff_t>(got) * ch);
            }
        }
        // Dauer des Tonstroms aus strh: PCM in Frames, MS ADPCM in Blöcken zu samples_per_block.
        const uint64_t expect_frames = wf.format_tag == kWaveFormatPcm
                                           ? uint64_t{a.length}
                                           : uint64_t{a.length} * static_cast<uint64_t>(wf.samples_per_block);
        CHECK_EQ(ref_audio.size() / static_cast<size_t>(ch), static_cast<size_t>(expect_frames));

        // Spieler mit Takt 1/30 s, der Test liest den Ton wie der Ton-Thread (nur, was schon im Strom liegt).
        auto r = MoviePlayer::open(fs, path);
        if (!r.ok()) test::fail(__FILE__, __LINE__, r.error());
        REQUIRE(r.ok());
        MoviePlayer p = r.take();
        CHECK_EQ(p.info().frame_count, length);
        CHECK_EQ(p.info().width, v.video->width);
        CHECK_EQ(p.info().height, v.video->height);
        CHECK_EQ(p.info().audio_rate, static_cast<int>(wf.sample_rate));
        CHECK_EQ(p.info().audio_channels, ch);
        auto src = p.audio();
        REQUIRE(src != nullptr);
        std::vector<int16_t> got_audio;
        auto drain = [&]() {
            const uint64_t avail = p.audio_frames_queued() - got_audio.size() / static_cast<size_t>(ch);
            const size_t at = got_audio.size();
            got_audio.resize(at + static_cast<size_t>(avail) * ch);
            CHECK_EQ(src->read(got_audio.data() + at, static_cast<int>(avail)), static_cast<int>(avail));
        };
        drain();
        int seen = 0, jumps = 0, compared = 0, last = -1;
        // Schritt 0 zeigt Bild 0 bei Zeit 0 (wie EngineMovieOutput::start), danach je Schritt 1/30 s.
        for (int step = 0; step < 4 * length && !p.finished(); ++step) {
            p.advance(step == 0 ? 0.0 : 1.0 / 30.0);
            drain();
            const int f = p.frame_index();
            if (f != last) {
                if (f != last + 1) ++jumps;
                ++seen;
                last = f;
                for (int t = 0; t < 3; ++t) {
                    if (targets[t] != f) continue;
                    const auto px = p.rgba();
                    CHECK(px.size() == ref[t].size() && std::equal(px.begin(), px.end(), ref[t].begin()));
                    ++compared;
                }
            }
        }
        CHECK(p.finished());
        CHECK_EQ(jumps, 0);
        CHECK_EQ(seen, length);  // jedes Bild genau einmal dekodiert
        CHECK_EQ(p.frame_index(), length - 1);
        CHECK_EQ(compared, 3);
        CHECK_EQ(p.decode_errors(), 0);
        CHECK_EQ(p.audio_frames_queued(), expect_frames);
        // Strom zu Ende: nichts mehr im Puffer, kurzes Lesen.
        std::vector<int16_t> tail(4096 * 2);
        CHECK_EQ(src->read(tail.data(), 4096), 0);
        CHECK(got_audio.size() == ref_audio.size() && got_audio == ref_audio);
    }
}
