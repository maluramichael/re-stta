#include "riff_builder.h"
#include "test.h"

#include "core/binary.h"
#include "core/files.h"
#include "video/avi.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::video;

namespace {

using test::avi::Pad;
using test::avi::Riff;

enum class IndexMode { Relative, Absolute, None };

struct Options {
    IndexMode index = IndexMode::Relative;
    Pad pad = Pad::Yes;     // Füllbyte nach ungeraden Chunks in movi
    bool rec_list = false;  // Chunks in LIST rec, mit JUNK in movi
    bool pcm16 = false;     // Ton als PCM mit strf von 16 Byte (WAVEFORMAT ohne cbSize, wie Hasbro) statt MS ADPCM
};

struct Payload {
    const char* id;
    std::vector<uint8_t> data;
};

// Ein Video- und ein Tonstrom, fünf Chunks: Ton 6 Byte, Video 5 (ungerade), Video 2, Ton 4, Video 7 (ungerade).
std::vector<Payload> payloads() {
    return {{"01wb", {1, 2, 3, 4, 5, 6}},
            {"00dc", {10, 11, 12, 13, 14}},
            {"00dc", {20, 21}},
            {"01wb", {30, 31, 32, 33}},
            {"00dc", {40, 41, 42, 43, 44, 45, 46}}};
}

void write_avih(Riff& r) {
    const size_t avih = r.begin("avih");
    for (const uint32_t v : {40000u, 0u, 0u, kAvifHasIndex, 3u, 0u, 2u, 4096u, 32u, 16u, 0u, 0u, 0u, 0u}) r.u32(v);
    r.end(avih);
}

// Strom 0: Video, strh mit 64 Byte (rcFrame als 4 x int32, wie die Videos der Installation)
void write_video_strl(Riff& r) {
    const size_t strl = r.begin_list("strl");
    const size_t strh = r.begin("strh");
    r.id("vids");
    r.id("IV50");
    for (const uint32_t v : {0u}) r.u32(v);  // flags
    r.u16(0);                                // priority
    r.u16(0);                                // language
    for (const uint32_t v : {0u, 1u, 25u, 0u, 3u, 4096u, 10000u, 0u}) r.u32(v);
    for (const uint32_t v : {0u, 0u, 32u, 16u}) r.u32(v);
    r.end(strh);
    const size_t strf = r.begin("strf");
    r.u32(40);
    r.u32(32);
    r.u32(16);
    r.u16(1);
    r.u16(24);
    r.id("IV50");
    for (const uint32_t v : {1536u, 0u, 0u, 0u, 0u}) r.u32(v);
    r.end(strf);
    r.chunk("strn", {'v', 'i', 'd', 0});
    r.end(strl);
}

// strf des Tons: PCM mit 16 Byte (WAVEFORMAT ohne cbSize) oder MS ADPCM mit sieben Koeffizientenpaaren.
void write_audio_strf(Riff& r, bool pcm16) {
    const size_t strf = r.begin("strf");
    if (pcm16) {
        r.u16(kWaveFormatPcm);
        r.u16(2);
        r.u32(22050);
        r.u32(88200);
        r.u16(4);
        r.u16(16);
    } else {
        r.u16(kWaveFormatMsAdpcm);
        r.u16(2);
        r.u32(44100);
        r.u32(44359);
        r.u16(2048);
        r.u16(4);
        r.u16(32);    // cbSize
        r.u16(2036);  // Samples je Block
        r.u16(7);
        const int16_t coefs[7][2] = {{256, 0}, {512, -256}, {0, 0}, {192, 64}, {240, 0}, {460, -208}, {392, -232}};
        for (const auto& c : coefs) {
            r.u16(static_cast<uint16_t>(c[0]));
            r.u16(static_cast<uint16_t>(c[1]));
        }
    }
    r.end(strf);
}

// Strom 1: MS ADPCM stereo, strh mit 56 Byte (rcFrame als 4 x int16)
void write_audio_strl(Riff& r, bool pcm16) {
    const size_t strl = r.begin_list("strl");
    const size_t strh = r.begin("strh");
    r.id("auds");
    r.u32(0);  // handler: vier Nullbyte wie in der Installation
    r.u32(0);
    r.u16(0);
    r.u16(0);
    for (const uint32_t v : {1u, 2048u, 44359u, 0u, 2u, 2048u, 10000u, 2048u}) r.u32(v);
    for (int i = 0; i < 4; ++i) r.u16(0);
    r.end(strh);
    write_audio_strf(r, pcm16);
    r.end(strl);
}

// movi mit den Chunks aus payloads(); heads erhält die Lage jedes Chunkkopfs, Rückgabe: Lage der Kennung "movi".
size_t write_movi(Riff& r, const Options& o, std::vector<size_t>& heads) {
    const size_t movi = r.begin_list("movi");
    size_t rec = 0;
    if (o.rec_list) {
        r.chunk("JUNK", {0, 0, 0});
        rec = r.begin_list("rec ");
    }
    for (const Payload& p : payloads()) {
        heads.push_back(r.b.size());
        r.chunk(p.id, p.data, o.pad);
    }
    if (o.rec_list) r.end(rec);
    r.end(movi);
    return movi;
}

void write_idx1(Riff& r, const Options& o, const std::vector<size_t>& heads, size_t movi_id) {
    const size_t idx = r.begin("idx1");
    const auto pl = payloads();
    for (size_t i = 0; i < pl.size(); ++i) {
        r.id(pl[i].id);
        const bool video = pl[i].id[2] == 'd';
        r.u32(video ? (i == 1 ? 0x12u : 0x02u) : 0u);
        r.u32(static_cast<uint32_t>(o.index == IndexMode::Relative ? heads[i] - movi_id : heads[i]));
        r.u32(static_cast<uint32_t>(pl[i].data.size()));
    }
    r.end(idx);
}

std::vector<uint8_t> make_avi(const Options& o = {}) {
    Riff r;
    const size_t riff = r.begin("RIFF");
    r.id("AVI ");

    const size_t hdrl = r.begin_list("hdrl");
    write_avih(r);
    write_video_strl(r);
    write_audio_strl(r, o.pcm16);
    r.end(hdrl);

    const size_t junk = r.begin("JUNK");
    for (int i = 0; i < 12; ++i) r.u8(0);
    r.end(junk);

    std::vector<size_t> heads;
    const size_t movi_id = write_movi(r, o, heads);  // Position der Kennung "movi"
    if (o.index != IndexMode::None) write_idx1(r, o, heads, movi_id);
    r.end(riff);
    return r.b;
}

Result<AviFile> open_bytes(const std::vector<uint8_t>& bytes, const char* name = "t.avi") {
    static int counter = 0;
    static const std::string dir = test::temp_dir("video_avi");  // einmal je Lauf, Dateien mit laufender Nummer
    files::FileSystem fs(dir);
    const std::string path = std::to_string(counter++) + name;
    if (!fs.write_all(path, bytes)) return Error{"Testdatei nicht geschrieben"};
    return AviFile::open(fs, path);
}

// Alle Chunks lesen und gegen payloads() vergleichen.
void check_payloads(AviFile& f) {
    const auto pl = payloads();
    REQUIRE(f.index().size() == pl.size());
    for (size_t i = 0; i < pl.size(); ++i) {
        std::vector<uint8_t> out;
        const Status st = f.read_chunk(f.index()[i], out);
        CHECK(st.ok());
        CHECK_EQ(fourcc_text(f.index()[i].id), std::string(pl[i].id));
        CHECK(out == pl[i].data);
    }
    CHECK_EQ(f.chunk_count(0), size_t{3});
    CHECK_EQ(f.chunk_count(1), size_t{2});
    CHECK_EQ(f.chunk_count(2), size_t{0});
    CHECK(f.chunk(0, 3) == nullptr);
    auto last = f.read_chunk(0, 2);
    REQUIRE(last.ok());
    CHECK(*last == pl[4].data);
    CHECK(!f.read_chunk(1, 2).ok());
    CHECK(!f.read_chunk(5, 0).ok());
}

bool has_code(const AviFile& f, const char* code) {
    for (const Diagnostic& d : f.diagnostics()) {
        if (d.code == code) return true;
    }
    return false;
}

}  // namespace

TEST("video: AVI synthetisch, idx1 ab movi") {
    auto r = open_bytes(make_avi());
    REQUIRE(r.ok());
    AviFile& f = *r;
    CHECK(f.diagnostics().empty());
    CHECK(f.index_source() == IndexSource::Idx1Relative);
    CHECK_EQ(f.header().micro_seconds_per_frame, 40000u);
    CHECK_EQ(f.header().total_frames, 3u);
    CHECK_EQ(f.header().streams, 2u);
    CHECK_EQ(f.header().flags, kAvifHasIndex);
    CHECK_EQ(f.header().width, 32u);
    CHECK_EQ(f.header().height, 16u);
    REQUIRE(f.streams().size() == 2);

    const AviStream& v = f.streams()[0];
    CHECK(v.type == StreamType::Video);
    CHECK(v.handler == fourcc("IV50"));
    CHECK_EQ(v.rate, 25u);
    CHECK_EQ(v.scale, 1u);
    CHECK_EQ(v.length, 3u);
    CHECK_EQ(v.frame_right, 32);
    CHECK_EQ(v.frame_bottom, 16);
    CHECK_EQ(v.name, std::string("vid"));
    CHECK_EQ(v.format.size(), size_t{40});
    REQUIRE(v.video.has_value());
    CHECK_EQ(v.video->width, 32);
    CHECK_EQ(v.video->height, 16);
    CHECK_EQ(v.video->bit_count, 24);
    CHECK(v.video->compression == fourcc("IV50"));
    CHECK(!v.audio.has_value());

    const AviStream& a = f.streams()[1];
    CHECK(a.type == StreamType::Audio);
    CHECK(a.handler == (FourCC{0, 0, 0, 0}));
    CHECK_EQ(a.format.size(), size_t{50});
    REQUIRE(a.audio.has_value());
    CHECK_EQ(a.audio->format_tag, kWaveFormatMsAdpcm);
    CHECK_EQ(a.audio->channels, 2);
    CHECK_EQ(a.audio->sample_rate, 44100u);
    CHECK_EQ(a.audio->block_align, 2048);
    CHECK_EQ(a.audio->bits_per_sample, 4);
    CHECK_EQ(a.audio->extra_size, 32);
    CHECK_EQ(a.audio->extra.size(), size_t{32});
    CHECK_EQ(a.audio->samples_per_block, 2036);
    REQUIRE(a.audio->coef_count == 7);
    CHECK_EQ(a.audio->coefs[1][0], 512);
    CHECK_EQ(a.audio->coefs[1][1], -256);
    CHECK_EQ(a.audio->coefs[6][1], -232);
    CHECK_EQ(f.find_stream(StreamType::Audio), 1);
    CHECK_EQ(f.find_stream(StreamType::Video), 0);
    CHECK_EQ(f.find_stream(StreamType::Video, 1), -1);

    check_payloads(f);
    CHECK(f.chunk(0, 0)->keyframe());
    CHECK(!f.chunk(0, 1)->keyframe());
    CHECK(!f.chunk(1, 0)->keyframe());
    // Ungerader Chunk mit Füllbyte: der nächste Chunk beginnt dahinter.
    CHECK_EQ(f.chunk(0, 1)->offset, f.chunk(0, 0)->offset + 5 + 1 + 8);
}

TEST("video: AVI synthetisch, idx1 ab Dateianfang") {
    auto r = open_bytes(make_avi({IndexMode::Absolute}));
    REQUIRE(r.ok());
    CHECK(r->diagnostics().empty());
    CHECK(r->index_source() == IndexSource::Idx1Absolute);
    check_payloads(*r);
}

TEST("video: AVI ohne idx1, Durchlauf durch movi mit LIST rec") {
    for (const bool rec : {false, true}) {
        auto r = open_bytes(make_avi({IndexMode::None, Pad::Yes, rec}));
        REQUIRE(r.ok());
        CHECK(r->diagnostics().empty());
        CHECK(r->index_source() == IndexSource::MoviScan);
        check_payloads(*r);
        CHECK(r->chunk(0, 0)->keyframe());
        CHECK(!r->chunk(0, 1)->keyframe());
        CHECK(r->chunk(1, 1)->keyframe());
    }
}

TEST("video: AVI mit PCM-Ton, strf ohne cbSize") {
    Options o;
    o.pcm16 = true;
    auto r = open_bytes(make_avi(o));
    REQUIRE(r.ok());
    CHECK(r->diagnostics().empty());
    const AviStream& a = r->streams()[1];
    CHECK_EQ(a.format.size(), size_t{16});
    REQUIRE(a.audio.has_value());
    CHECK_EQ(a.audio->format_tag, kWaveFormatPcm);
    CHECK_EQ(a.audio->channels, 2);
    CHECK_EQ(a.audio->sample_rate, 22050u);
    CHECK_EQ(a.audio->bytes_per_second, 88200u);
    CHECK_EQ(a.audio->block_align, 4);
    CHECK_EQ(a.audio->bits_per_sample, 16);
    CHECK_EQ(a.audio->extra_size, 0);
    CHECK(a.audio->extra.empty());
    CHECK_EQ(a.audio->samples_per_block, 0);
    CHECK_EQ(a.audio->coef_count, 0);
    check_payloads(*r);
}

TEST("video: AVI ohne strf bleibt lesbar") {
    auto bytes = make_avi();
    for (size_t i = 0; i + 4 <= bytes.size(); ++i) {
        if (bytes[i] == 's' && bytes[i + 1] == 't' && bytes[i + 2] == 'r' && bytes[i + 3] == 'f') bytes[i] = 'x';
    }
    auto r = open_bytes(bytes);
    REQUIRE(r.ok());
    CHECK(has_code(*r, "avi-strf"));
    REQUIRE(r->streams().size() == 2);
    CHECK(r->streams()[0].type == StreamType::Video);
    CHECK(!r->streams()[0].video.has_value());
    CHECK(r->streams()[1].type == StreamType::Audio);
    CHECK(!r->streams()[1].audio.has_value());
    CHECK(r->streams()[1].format.empty());
    check_payloads(*r);
}

TEST("video: AVI ohne Füllbyte nach ungeraden Chunks") {
    // Mit idx1: die Offsets stimmen, nur der Index zählt.
    auto r = open_bytes(make_avi({IndexMode::Relative, Pad::No}));
    REQUIRE(r.ok());
    CHECK(r->index_source() == IndexSource::Idx1Relative);
    check_payloads(*r);
    // Ohne idx1: der Durchlauf erkennt das fehlende Füllbyte am Kopf direkt hinter den Daten.
    auto s = open_bytes(make_avi({IndexMode::None, Pad::No}));
    REQUIRE(s.ok());
    CHECK(has_code(*s, "avi-pad"));
    check_payloads(*s);
}

namespace {

constexpr size_t kRiffSizeAt = 4;

// RIFF-Länge über das Dateiende: gekürzt, Meldung, sonst wie gehabt.
void check_riff_length_past_end(const std::vector<uint8_t>& good) {
    auto bytes = good;
    store_le32(&bytes[kRiffSizeAt], 0x7ffffff0u);
    auto r = open_bytes(bytes);
    REQUIRE(r.ok());
    CHECK(has_code(*r, "avi-len"));
    check_payloads(*r);
}

// idx1 mit Länge über das Ende und ohne Vielfaches von 16: angehängte Bytes ergeben keinen Eintrag.
void check_idx1_length_past_end(const std::vector<uint8_t>& good) {
    auto bytes = good;
    bytes.insert(bytes.end(), {1, 2, 3, 4, 5});
    // idx1 steht am Ende: Länge um 5 erhöhen, RIFF-Länge passend.
    const size_t idx1 = bytes.size() - 5 - 5 * 16 - 8;
    REQUIRE(bytes[idx1] == 'i');
    store_le32(&bytes[idx1 + 4], 5 * 16 + 5 + 100);
    store_le32(&bytes[kRiffSizeAt], static_cast<uint32_t>(bytes.size() - 8));
    auto r = open_bytes(bytes);
    REQUIRE(r.ok());
    CHECK(has_code(*r, "avi-len"));
    CHECK(has_code(*r, "avi-idx1"));
    check_payloads(*r);
}

// Ein Indexeintrag zeigt hinter movi: wird verworfen, die anderen bleiben.
void check_index_entry_past_movi(const std::vector<uint8_t>& good) {
    auto bytes = good;
    const size_t idx1 = bytes.size() - 5 * 16 - 8;
    store_le32(&bytes[idx1 + 8 + 4 * 16 + 8], 0x00ffffffu);
    auto r = open_bytes(bytes);
    REQUIRE(r.ok());
    CHECK(has_code(*r, "avi-idx1"));
    CHECK_EQ(r->index().size(), size_t{4});
    CHECK_EQ(r->chunk_count(0), size_t{2});
}

// Indexeintrag mit fremder Kennung an der Stelle: read_chunk meldet Fehler statt falscher Daten.
void check_index_entry_wrong_id(const std::vector<uint8_t>& good) {
    auto bytes = good;
    const size_t idx1 = bytes.size() - 5 * 16 - 8;
    const uint32_t first = load_le32(&bytes[idx1 + 8 + 8]);
    store_le32(&bytes[idx1 + 8 + 2 * 16 + 8], first);  // dritter Eintrag (00dc) zeigt auf den ersten (01wb)
    store_le32(&bytes[idx1 + 8 + 2 * 16 + 12], 2);
    auto r = open_bytes(bytes);
    REQUIRE(r.ok());
    std::vector<uint8_t> out;
    CHECK(!r->read_chunk(r->index()[2], out).ok());
    CHECK(out.empty());
    CHECK(r->read_chunk(r->index()[1], out).ok());
}

// idx1 passt nirgends: Durchlauf durch movi.
void check_idx1_unusable(const std::vector<uint8_t>& good) {
    auto bytes = good;
    const size_t idx1 = bytes.size() - 5 * 16 - 8;
    for (int i = 0; i < 5; ++i) store_le32(&bytes[idx1 + 8 + static_cast<size_t>(i) * 16 + 8], 3);
    auto r = open_bytes(bytes);
    REQUIRE(r.ok());
    CHECK(r->index_source() == IndexSource::MoviScan);
    CHECK(has_code(*r, "avi-idx1"));
    check_payloads(*r);
}

// cbSize des ADPCM-strf über das Ende von strf: extra wird auf das Vorhandene gekürzt, Meldung.
void check_strf_cbsize_past_end(const std::vector<uint8_t>& good) {
    auto bytes = good;
    size_t at = 0;
    for (size_t i = 0; i + 4 <= bytes.size(); ++i) {
        if (bytes[i] == 0x02 && bytes[i + 1] == 0 && bytes[i + 2] == 2 && load_le32(&bytes[i + 4]) == 44100) {
            at = i;
            break;
        }
    }
    REQUIRE(at != 0);
    bytes[at + 16] = 200;
    auto r = open_bytes(bytes);
    REQUIRE(r.ok());
    CHECK(has_code(*r, "avi-strf"));
    REQUIRE(r->streams()[1].audio.has_value());
    CHECK_EQ(r->streams()[1].audio->extra.size(), size_t{32});
    CHECK_EQ(r->streams()[1].audio->coef_count, 7);
}

}  // namespace

TEST("video: AVI mit kaputten Längen") {
    const std::vector<uint8_t> good = make_avi();
    check_riff_length_past_end(good);
    check_idx1_length_past_end(good);
    check_index_entry_past_movi(good);
    check_index_entry_wrong_id(good);
    check_idx1_unusable(good);
    check_strf_cbsize_past_end(good);
}

TEST("video: AVI kaputt liefert Fehlertexte") {
    const std::vector<uint8_t> good = make_avi();
    CHECK(!open_bytes({}).ok());
    CHECK(!open_bytes({'R', 'I', 'F', 'F'}).ok());
    {
        auto bytes = good;
        bytes[8] = 'W';  // RIFF WAVE statt AVI
        auto r = open_bytes(bytes);
        REQUIRE(!r.ok());
        CHECK(r.error().find("AVI") != std::string::npos);
    }
    {
        auto bytes = good;
        bytes[0] = 'X';
        CHECK(!open_bytes(bytes).ok());
    }
    // avih, strh, movi umbenannt: jeweils ein Fehler mit Namen des fehlenden Teils.
    for (const char* name : {"avih", "strh", "movi", "hdrl"}) {
        auto bytes = good;
        for (size_t i = 0; i + 4 <= bytes.size(); ++i) {
            if (std::memcmp(&bytes[i], name, 4) == 0) {
                bytes[i] = 'x';
            }
        }
        auto r = open_bytes(bytes);
        REQUIRE(!r.ok());
        CHECK(r.error().find(name) != std::string::npos);
    }
    CHECK(!AviFile::open(files::Stream{}).ok());
    const files::FileSystem fs(test::temp_dir("video_avi_none"));
    auto missing = AviFile::open(fs, "fmv/fehlt.avi");
    REQUIRE(!missing.ok());
    CHECK(missing.error().find("fehlt") != std::string::npos);
}

// Jede Kürzung und jede verdorbene Länge: Fehler oder Ergebnis, nie ein Absturz; jeder Indexeintrag ist lesbar oder
// liefert einen Fehler.
TEST("video: AVI Kürzungen und verdorbene Felder ohne Absturz") {
    const std::vector<uint8_t> good = make_avi();
    int opened = 0;
    auto exercise = [&](const std::vector<uint8_t>& bytes) {
        auto r = open_bytes(bytes);
        if (!r.ok()) {
            CHECK(!r.error().empty());
            return;
        }
        ++opened;
        std::vector<uint8_t> out;
        for (const AviChunk& c : r->index()) {
            if (r->read_chunk(c, out).ok()) CHECK_EQ(out.size(), size_t{c.size});
        }
    };
    for (size_t n = 0; n < good.size(); n += 3) exercise(std::vector<uint8_t>(good.begin(), good.begin() + n));
    for (size_t i = 0; i + 4 <= good.size(); i += 2) {
        for (const uint32_t v : {0u, 1u, 0x7fffffffu, 0xffffffffu}) {
            auto bytes = good;
            store_le32(&bytes[i], v);
            exercise(bytes);
        }
    }
    CHECK(opened > 0);
}

namespace {

// Erwartete Werte eines Videos der Installation.
struct InstalledAvi {
    const char* path;
    uint32_t frames, width, height, rate, scale;
    uint16_t audio_tag, audio_bits;
    uint32_t audio_rate;
    size_t audio_chunks, keyframes;
};

void check_installed_video_stream(const AviFile& f, const InstalledAvi& e, int vi) {
    const AviStream& v = f.streams()[0];
    CHECK(v.handler == fourcc("IV50"));
    CHECK_EQ(v.length, e.frames);
    CHECK_EQ(v.rate, e.rate);
    CHECK_EQ(v.scale, e.scale);
    CHECK_EQ(v.frame_left, 0);  // strh mit 64 Byte: rcFrame als 4 x int32
    CHECK_EQ(static_cast<uint32_t>(v.frame_right), e.width);
    CHECK_EQ(static_cast<uint32_t>(v.frame_bottom), e.height);
    REQUIRE(v.video.has_value());
    CHECK(v.video->compression == fourcc("IV50"));
    CHECK_EQ(static_cast<uint32_t>(v.video->width), e.width);
    CHECK_EQ(static_cast<uint32_t>(v.video->height), e.height);
    CHECK_EQ(f.chunk_count(vi), size_t{e.frames});
    size_t keys = 0;
    for (size_t i = 0; i < f.chunk_count(vi); ++i) keys += f.chunk(vi, i)->keyframe() ? 1 : 0;
    CHECK_EQ(keys, e.keyframes);
    CHECK(f.chunk(vi, 0)->keyframe());
}

void check_installed_audio_stream(const AviFile& f, const InstalledAvi& e, int ai) {
    const AviStream& a = f.streams()[1];
    REQUIRE(a.audio.has_value());
    CHECK_EQ(a.audio->format_tag, e.audio_tag);
    CHECK_EQ(a.audio->channels, 2);
    CHECK_EQ(a.audio->sample_rate, e.audio_rate);
    CHECK_EQ(a.audio->bits_per_sample, e.audio_bits);
    CHECK_EQ(f.chunk_count(ai), e.audio_chunks);
    if (e.audio_tag == kWaveFormatPcm) {
        CHECK_EQ(a.format.size(), size_t{16});  // WAVEFORMAT ohne cbSize
        CHECK_EQ(a.audio->block_align, 4);
    } else {
        CHECK_EQ(a.format.size(), size_t{50});
        CHECK_EQ(a.audio->block_align, 2048);
        CHECK_EQ(a.audio->samples_per_block, 2036);
        CHECK_EQ(a.audio->coef_count, 7);
        CHECK_EQ(a.audio->coefs[5][0], 460);
        CHECK_EQ(a.audio->coefs[5][1], -208);
    }
}

// Erster und letzter Chunk des Stroms s lesbar.
void check_first_and_last_chunk(AviFile& f, int s) {
    for (const size_t n : {size_t{0}, f.chunk_count(s) - 1}) {
        auto c = f.read_chunk(s, n);
        if (!c.ok()) test::fail(__FILE__, __LINE__, c.error());
        REQUIRE(c.ok());
        CHECK_EQ(c->size(), size_t{f.chunk(s, n)->size});
    }
}

void check_installed_avi(const files::FileSystem& fs, const InstalledAvi& e) {
    auto r = AviFile::open(fs, e.path);
    if (!r.ok()) test::fail(__FILE__, __LINE__, r.error());
    REQUIRE(r.ok());
    AviFile& f = *r;
    CHECK(f.diagnostics().empty());
    for (const Diagnostic& d : f.diagnostics()) test::fail(__FILE__, __LINE__, std::string(e.path) + ": " + d.text);
    CHECK(f.index_source() == IndexSource::Idx1Relative);
    CHECK_EQ(f.header().total_frames, e.frames);
    CHECK_EQ(f.header().flags & kAvifHasIndex, kAvifHasIndex);
    CHECK_EQ(f.header().width, e.width);
    CHECK_EQ(f.header().height, e.height);
    REQUIRE(f.streams().size() == 2);

    const int vi = f.find_stream(StreamType::Video);
    const int ai = f.find_stream(StreamType::Audio);
    REQUIRE(vi == 0);
    REQUIRE(ai == 1);
    check_installed_video_stream(f, e, vi);
    check_installed_audio_stream(f, e, ai);

    // Erster und letzter Chunk je Strom lesbar; Ton-Chunks des ADPCM-Tons sind ganze Blöcke.
    for (const int s : {vi, ai}) check_first_and_last_chunk(f, s);
    const uint32_t align = f.streams()[1].audio->block_align;
    for (size_t n = 0; n < f.chunk_count(ai); ++n) CHECK_EQ(f.chunk(ai, n)->size % align, 0u);
}

}  // namespace

// Die drei Videos der Installation (ton-video.md 2.7): Ströme, Formate, Bildzahlen.
TEST("video: AVI der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);

    const InstalledAvi expect[] = {
        {"fmv/hasbro logo.avi", 223, 640, 480, 30, 1, kWaveFormatPcm, 16, 22050, 8, 223},
        {"fmv/bluetongue logo.avi", 379, 640, 344, 2997, 100, kWaveFormatMsAdpcm, 4, 44100, 27, 26},
        {"fmv/starship troopers.avi", 1973, 640, 256, 25, 1, kWaveFormatMsAdpcm, 4, 44100, 165, 132},
    };
    for (const InstalledAvi& e : expect) check_installed_avi(fs, e);
}
