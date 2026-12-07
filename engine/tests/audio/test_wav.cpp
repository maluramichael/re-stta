// WAV-Leser: selbst gebaute Dateien (PCM 8/16, MS ADPCM, ungerade data-Länge ohne Füllbyte, Blöcke nach data,
// ohne fact, kaputte Köpfe) und mit RESTTA_DATA alle WAV der Installation.
#include "test.h"

#include "audio/adpcm.h"
#include "audio/wav.h"
#include "core/binary.h"
#include "core/files.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::audio;

namespace {

void put16(std::vector<uint8_t>& v, int x) {
    v.push_back(static_cast<uint8_t>(x & 0xff));
    v.push_back(static_cast<uint8_t>((x >> 8) & 0xff));
}
void put32(std::vector<uint8_t>& v, uint32_t x) {
    uint8_t b[4];
    store_le32(b, x);
    v.insert(v.end(), b, b + 4);
}

// RIFF-Datei aus Blöcken; pad_before_data: Füllbyte bei ungerader Länge nur vor data (wie RIFF verlangt).
struct WavBuilder {
    std::vector<uint8_t> bytes{'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E'};

    WavBuilder& chunk(const char* id, const std::vector<uint8_t>& body, bool pad = true,
                      uint32_t size_field = 0xffffffff) {
        bytes.insert(bytes.end(), id, id + 4);
        put32(bytes, size_field == 0xffffffff ? static_cast<uint32_t>(body.size()) : size_field);
        bytes.insert(bytes.end(), body.begin(), body.end());
        if (pad && (body.size() & 1)) bytes.push_back(0);
        return *this;
    }
    std::vector<uint8_t> done() {
        store_le32(bytes.data() + 4, static_cast<uint32_t>(bytes.size() - 8));
        return bytes;
    }
};

std::vector<uint8_t> fmt_pcm(int channels, int rate, int bits) {
    std::vector<uint8_t> f;
    put16(f, 1);
    put16(f, channels);
    put32(f, static_cast<uint32_t>(rate));
    put32(f, static_cast<uint32_t>(rate * channels * bits / 8));
    put16(f, channels * bits / 8);
    put16(f, bits);
    return f;
}

// fmt wie in der Installation: 50 Byte, sieben Standardpaare.
std::vector<uint8_t> fmt_adpcm(int channels, int rate, int block_align, int num_coefs = 7, int spb = -1) {
    std::vector<uint8_t> f;
    put16(f, 2);
    put16(f, channels);
    put32(f, static_cast<uint32_t>(rate));
    put32(f, 0);
    put16(f, block_align);
    put16(f, 4);
    put16(f, 32);
    put16(f, spb >= 0 ? spb : adpcm::frames_in_block(static_cast<size_t>(block_align), channels));
    put16(f, num_coefs);
    for (int i = 0; i < 7; ++i) {
        put16(f, adpcm::kStandardCoefs[static_cast<size_t>(i)].c1);
        put16(f, adpcm::kStandardCoefs[static_cast<size_t>(i)].c2);
    }
    return f;
}

std::vector<uint8_t> u32le(uint32_t v) {
    std::vector<uint8_t> b;
    put32(b, v);
    return b;
}

// Mono-ADPCM-Block: Prädiktor 0, Delta 16, Sample 1 = s1, Sample 2 = s2, dann nibble_bytes Byte 0x11
// (jedes Nibble +1 * 16).
std::vector<uint8_t> adpcm_mono_block(int s1, int s2, size_t nibble_bytes) {
    std::vector<uint8_t> b{0};
    put16(b, 16);
    put16(b, s1);
    put16(b, s2);
    b.insert(b.end(), nibble_bytes, uint8_t{0x11});
    return b;
}

bool has_code(const Diagnostics& d, const char* code) {
    for (const auto& x : d)
        if (x.code == code) return true;
    return false;
}

}  // namespace

TEST("audio: WAV PCM 16 Bit mono") {
    std::vector<uint8_t> data;
    for (int v : {0, 1, -1, 32767, -32768}) put16(data, v);
    auto file = WavBuilder().chunk("fmt ", fmt_pcm(1, 22050, 16)).chunk("data", data).done();
    Diagnostics diag;
    auto info = parse_wav(file, &diag);
    REQUIRE(info.ok());
    CHECK_EQ(info->format, uint16_t{1});
    CHECK_EQ(info->channels, 1);
    CHECK_EQ(info->rate, 22050);
    CHECK_EQ(info->bits, 16);
    CHECK_EQ(info->block_align, 2);
    CHECK(!info->has_fact);
    CHECK_EQ(info->data_offset, size_t{12 + 8 + 16 + 8});
    CHECK_EQ(info->data_size, size_t{10});
    CHECK_EQ(info->frames(), size_t{5});
    auto pcm = decode_wav(file, &diag);
    REQUIRE(pcm.ok());
    CHECK(diag.empty());
    CHECK_EQ(pcm->rate, 22050);
    CHECK_EQ(pcm->channels, 1);
    const std::vector<int16_t> want{0, 1, -1, 32767, -32768};
    CHECK(pcm->samples == want);
}

TEST("audio: WAV PCM 8 Bit stereo ohne Vorzeichen") {
    // 8 Bit ist vorzeichenlos mit Mitte 128: 0 -> -32768, 128 -> 0, 255 -> 32512. Ungerade Länge: halber Frame fällt
    // weg.
    const std::vector<uint8_t> data{0, 255, 128, 129, 64};
    auto file = WavBuilder().chunk("fmt ", fmt_pcm(2, 11025, 8)).chunk("data", data).done();
    auto pcm = decode_wav(file);
    REQUIRE(pcm.ok());
    CHECK_EQ(pcm->channels, 2);
    CHECK_EQ(pcm->frames(), size_t{2});
    const std::vector<int16_t> want{-32768, 32512, 0, 256};
    CHECK(pcm->samples == want);
}

TEST("audio: WAV MS ADPCM wie in der Installation, fact begrenzt") {
    // Zwei volle Blöcke zu 16 Byte (7 Kopf + 9 Nibble-Byte = 20 Frames) und ein Restblock von 10 Byte (8 Frames):
    // data trägt 48 Frames, fact sagt 45.
    std::vector<uint8_t> data;
    for (int i = 0; i < 2; ++i) {
        auto b = adpcm_mono_block(100 * i, 0, 9);
        data.insert(data.end(), b.begin(), b.end());
    }
    auto rest = adpcm_mono_block(-50, -60, 3);
    data.insert(data.end(), rest.begin(), rest.end());
    auto file = WavBuilder().chunk("fmt ", fmt_adpcm(1, 11025, 16)).chunk("fact", u32le(45)).chunk("data", data).done();
    auto info = parse_wav(file);
    REQUIRE(info.ok());
    CHECK_EQ(info->format, uint16_t{2});
    CHECK_EQ(info->bits, 4);
    CHECK_EQ(info->samples_per_block, 20);
    CHECK_EQ(info->coefs.size(), size_t{7});
    CHECK_EQ(info->coefs[5].c1, int16_t{460});
    CHECK_EQ(info->coefs[5].c2, int16_t{-208});
    CHECK(info->has_fact);
    CHECK_EQ(info->fact_frames, 45u);
    CHECK_EQ(info->data_frames(), size_t{48});
    CHECK_EQ(info->frames(), size_t{45});
    Diagnostics diag;
    auto pcm = decode_wav(*info, file, &diag);
    REQUIRE(pcm.ok());
    CHECK(diag.empty());
    REQUIRE(pcm->frames() == 45);
    // Block 1: 0, 100, dann je Nibble +16.
    CHECK_EQ(pcm->samples[20], 0);
    CHECK_EQ(pcm->samples[21], 100);
    CHECK_EQ(pcm->samples[22], 116);
    CHECK_EQ(pcm->samples[39], 100 + 18 * 16);
    // Restblock: -60, -50, -34, ...
    CHECK_EQ(pcm->samples[40], -60);
    CHECK_EQ(pcm->samples[41], -50);
    CHECK_EQ(pcm->samples[44], -50 + 3 * 16);
}

TEST("audio: WAV ungerade data-Länge ohne Füllbyte, Blöcke nach data ignoriert") {
    // Wie 187 Dateien der Installation (ton-video.md 2.2): data ungerade, der nächste Block (smpl) beginnt direkt
    // dahinter. Dahinter noch ein Block mit Unsinnslänge, den ein Leser nach data nicht anfassen darf.
    auto block = adpcm_mono_block(10, 20, 4);  // 11 Byte, ungerade: 10 Frames
    std::vector<uint8_t> smpl(36 + 24, 0);
    store_le32(smpl.data() + 28, 1);            // eine Schleife
    store_le32(smpl.data() + 36 + 12, 124096);  // Ende passt nicht zu fact (wie moanwind.wav)
    auto file = WavBuilder()
                    .chunk("fmt ", fmt_adpcm(1, 22050, 32))
                    .chunk("fact", u32le(10))
                    .chunk("data", block, /*pad=*/false)
                    .chunk("smpl", smpl)
                    .chunk("LIST", {1, 2, 3}, true, 0x7ffffff0)
                    .done();
    Diagnostics diag;
    auto info = parse_wav(file, &diag);
    REQUIRE(info.ok());
    CHECK_EQ(info->data_size, size_t{11});
    auto pcm = decode_wav(*info, file, &diag);
    REQUIRE(pcm.ok());
    CHECK(diag.empty());
    CHECK_EQ(pcm->frames(), size_t{10});
    CHECK_EQ(pcm->samples[0], 20);
    CHECK_EQ(pcm->samples[1], 10);
    CHECK_EQ(pcm->samples[9], 10 + 8 * 16);
}

TEST("audio: WAV Blöcke vor data mit Füllbyte, ohne fact, data über das Ende") {
    // Unbekannter Block ungerader Länge vor data mit Füllbyte; kein fact; data meldet mehr, als die Datei hat.
    auto block = adpcm_mono_block(1, 2, 9);  // 16 Byte = ein voller Block
    auto file = WavBuilder()
                    .chunk("fmt ", fmt_adpcm(1, 44100, 16))
                    .chunk("junk", {9, 9, 9})
                    .chunk("data", block, false, 1000)
                    .done();
    Diagnostics diag;
    auto info = parse_wav(file, &diag);
    REQUIRE(info.ok());
    CHECK(!info->has_fact);
    CHECK_EQ(info->data_size, size_t{16});
    CHECK(has_code(diag, "wav-data-short"));
    CHECK(has_code(diag, "wav-no-fact"));
    auto pcm = decode_wav(*info, file, &diag);
    REQUIRE(pcm.ok());
    CHECK_EQ(pcm->frames(), size_t{20});
    CHECK_EQ(pcm->rate, 44100);
}

TEST("audio: WAV fact größer als data, Restblock kürzer als Kopf") {
    // fact nennt 100 Frames, data trägt einen Block (20 Frames) und 5 Byte Rest (kein ganzer Kopf, trägt nichts).
    auto data = adpcm_mono_block(0, 0, 9);
    data.insert(data.end(), {0, 16, 0, 0, 0});
    auto file =
        WavBuilder().chunk("fmt ", fmt_adpcm(1, 11025, 16)).chunk("fact", u32le(100)).chunk("data", data).done();
    Diagnostics diag;
    auto pcm = decode_wav(file, &diag);
    REQUIRE(pcm.ok());
    CHECK_EQ(pcm->frames(), size_t{20});
    CHECK(has_code(diag, "wav-short"));
    CHECK(!has_code(diag, "wav-fact-plus-1"));

    // Genau ein Frame mehr in fact (227 Dateien der Installation): eigene Kennung, kein erfundenes Sample.
    auto one = WavBuilder().chunk("fmt ", fmt_adpcm(1, 11025, 16)).chunk("fact", u32le(21)).chunk("data", data).done();
    Diagnostics d1;
    auto p1 = decode_wav(one, &d1);
    REQUIRE(p1.ok());
    CHECK_EQ(p1->frames(), size_t{20});
    CHECK(has_code(d1, "wav-fact-plus-1"));
    CHECK(!has_code(d1, "wav-short"));
}

TEST("audio: WAV MS ADPCM stereo") {
    // Ein Stereo-Block zu 18 Byte: 14 Kopf + 4 Byte = 2 + 4 Frames.
    std::vector<uint8_t> b{0, 0};
    put16(b, 16);
    put16(b, 16);
    put16(b, 500);
    put16(b, -500);
    put16(b, 400);
    put16(b, -400);
    b.insert(b.end(), {0x1F, 0x1F, 0x1F, 0x1F});  // links +1, rechts -1
    auto file = WavBuilder().chunk("fmt ", fmt_adpcm(2, 22050, 18)).chunk("fact", u32le(6)).chunk("data", b).done();
    auto pcm = decode_wav(file);
    REQUIRE(pcm.ok());
    CHECK_EQ(pcm->channels, 2);
    REQUIRE(pcm->frames() == 6);
    const std::vector<int16_t> want{400, -400, 500, -500, 516, -516, 532, -532, 548, -548, 564, -564};
    CHECK(pcm->samples == want);
}

TEST("audio: WAV kaputte Köpfe liefern Fehler") {
    const auto good_fmt = fmt_adpcm(1, 11025, 16);
    const auto block = adpcm_mono_block(0, 0, 9);
    auto bad = [](const std::vector<uint8_t>& f) { return !parse_wav(f).ok() && !decode_wav(f).ok(); };

    CHECK(bad({}));
    CHECK(bad({'R', 'I', 'F', 'F', 0, 0, 0, 0, 'A', 'V', 'I', ' '}));
    CHECK(bad(WavBuilder().chunk("data", block).done()));                              // data vor fmt
    CHECK(bad(WavBuilder().chunk("fmt ", good_fmt).done()));                           // kein data
    CHECK(bad(WavBuilder().chunk("fmt ", {1, 0, 1, 0}).chunk("data", block).done()));  // fmt zu kurz
    CHECK(bad(WavBuilder().chunk("fmt ", fmt_pcm(3, 11025, 16)).chunk("data", block).done()));
    CHECK(bad(WavBuilder().chunk("fmt ", fmt_pcm(1, 11025, 24)).chunk("data", block).done()));
    CHECK(bad(WavBuilder().chunk("fmt ", fmt_pcm(1, 0, 16)).chunk("data", block).done()));
    auto ieee = fmt_pcm(1, 11025, 32);
    ieee[0] = 3;  // IEEE float
    CHECK(bad(WavBuilder().chunk("fmt ", ieee).chunk("data", block).done()));
    CHECK(bad(WavBuilder().chunk("fmt ", fmt_adpcm(1, 11025, 7)).chunk("data", block).done()));          // Block = Kopf
    CHECK(bad(WavBuilder().chunk("fmt ", fmt_adpcm(1, 11025, 16, 0)).chunk("data", block).done()));      // 0 Paare
    CHECK(bad(WavBuilder().chunk("fmt ", fmt_adpcm(1, 11025, 16, 9)).chunk("data", block).done()));      // 9 > Platz
    CHECK(bad(WavBuilder().chunk("fmt ", fmt_adpcm(1, 11025, 16, 7, 21)).chunk("data", block).done()));  // spb > 20
    CHECK(bad(WavBuilder().chunk("fmt ", good_fmt, true, 4000).done()));  // fmt über das Ende

    // Kaputter Block mitten in den Daten (Prädiktor 9): Stille statt Abbruch, Länge bleibt.
    auto data = block;
    auto broken = adpcm_mono_block(0, 0, 9);
    broken[0] = 9;
    data.insert(data.end(), broken.begin(), broken.end());
    Diagnostics diag;
    auto pcm =
        decode_wav(WavBuilder().chunk("fmt ", good_fmt).chunk("fact", u32le(40)).chunk("data", data).done(), &diag);
    REQUIRE(pcm.ok());
    CHECK_EQ(pcm->frames(), size_t{40});
    CHECK_EQ(pcm->samples[39], 0);
    CHECK(has_code(diag, "wav-bad-block"));
}

TEST("audio: WAV jede gekürzte und verfälschte Fassung ohne Absturz") {
    // Jede Vorsilbe einer gültigen Datei und zufällig verfälschte Bytes: parse_wav und decode_wav dürfen Fehler
    // liefern, aber nie außerhalb der Daten lesen.
    std::vector<uint8_t> data;
    for (int i = 0; i < 3; ++i) {
        auto b = adpcm_mono_block(i, -i, 9);
        data.insert(data.end(), b.begin(), b.end());
    }
    const auto file =
        WavBuilder().chunk("fmt ", fmt_adpcm(1, 11025, 16)).chunk("fact", u32le(60)).chunk("data", data).done();
    size_t ok_prefixes = 0;
    for (size_t n = 0; n <= file.size(); ++n) {
        std::vector<uint8_t> cut(file.begin(), file.begin() + static_cast<ptrdiff_t>(n));
        auto pcm = decode_wav(cut);
        if (pcm.ok()) {
            ++ok_prefixes;
            CHECK(pcm->frames() <= 60);
        }
    }
    CHECK(ok_prefixes > 0);
    uint32_t seed = 7;
    for (int round = 0; round < 3000; ++round) {
        auto f = file;
        for (int k = 0; k < 4; ++k) {
            seed = seed * 1103515245u + 12345u;
            const size_t at = (seed >> 8) % f.size();
            seed = seed * 1103515245u + 12345u;
            f[at] = static_cast<uint8_t>(seed >> 16);
        }
        auto pcm = decode_wav(f);
        if (pcm.ok()) CHECK(pcm->channels == 1 || pcm->channels == 2);
    }
}

// ---------------------------------------------------------------- Installation

namespace {

void collect_wavs(const files::FileSystem& fs, const std::string& dir, std::vector<std::string>& out) {
    for (const auto& name : fs.list(dir)) {
        const std::string path = dir + "/" + name;
        if (fs.is_dir(path)) {
            collect_wavs(fs, path, out);
        } else if (name.size() > 4 && files::iequals(name.substr(name.size() - 4), ".wav")) {
            out.push_back(path);
        }
    }
}

}  // namespace

TEST("audio: alle WAV der Installation dekodiert, Frames gleich fact (oder fact - 1)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    files::FileSystem fs(dir);
    std::vector<std::string> wavs;
    collect_wavs(fs, "sound", wavs);
    CHECK_EQ(wavs.size(), size_t{1050});  // ton-video.md 2.1/2.2
    size_t equal_fact = 0, fact_plus_1 = 0, adpcm_files = 0, odd_no_pad = 0, standard_coefs = 0, other_diag = 0;
    double seconds = 0;
    for (const auto& path : wavs) {
        auto bytes = fs.read_all(path);
        if (!bytes) {
            test::fail(__FILE__, __LINE__, path + ": nicht lesbar");
            continue;
        }
        Diagnostics diag;
        auto info = parse_wav(*bytes, &diag);
        if (!info) {
            test::fail(__FILE__, __LINE__, path + ": " + info.error());
            continue;
        }
        auto pcm = decode_wav(*info, *bytes, &diag);
        if (!pcm) {
            test::fail(__FILE__, __LINE__, path + ": " + pcm.error());
            continue;
        }
        for (const auto& d : diag)
            if (d.code != "wav-fact-plus-1") {
                ++other_diag;
                test::fail(__FILE__, __LINE__, path + ": " + d.code + " " + d.text);
            }
        // fact begrenzt; mehr als die Blöcke tragen gibt es nicht.
        CHECK(info->has_fact);
        CHECK_EQ(pcm->frames(), std::min<size_t>(info->fact_frames, info->data_frames()));
        if (pcm->frames() == info->fact_frames)
            ++equal_fact;
        else if (pcm->frames() + 1 == info->fact_frames)
            ++fact_plus_1;
        else
            test::fail(
                __FILE__, __LINE__,
                path + ": " + std::to_string(pcm->frames()) + " Frames, fact " + std::to_string(info->fact_frames));
        if (info->format == 2) ++adpcm_files;
        // Ungerade data-Länge und direkt dahinter ein Block statt Füllbyte 0.
        const size_t end = info->data_offset + info->data_size;
        if ((info->data_size & 1) && end < bytes->size() && (*bytes)[end] != 0) ++odd_no_pad;
        bool std_coefs = info->coefs.size() == 7;
        for (size_t i = 0; std_coefs && i < 7; ++i)
            std_coefs =
                info->coefs[i].c1 == adpcm::kStandardCoefs[i].c1 && info->coefs[i].c2 == adpcm::kStandardCoefs[i].c2;
        if (std_coefs) ++standard_coefs;
        seconds += static_cast<double>(pcm->frames()) / pcm->rate;
    }
    std::printf(
        "    %zu WAV: %zu mit Frames = fact, %zu mit fact = Frames + 1; %zu MS ADPCM, %zu ungerade data ohne "
        "Füllbyte, %.1f s\n",
        wavs.size(), equal_fact, fact_plus_1, adpcm_files, odd_no_pad, seconds);
    CHECK_EQ(equal_fact + fact_plus_1, wavs.size());
    // Gemessen 30.11.: bei 227 Dateien nennt fact einen Frame mehr, als die Blöcke tragen (ACM: ebenso).
    CHECK_EQ(fact_plus_1, size_t{227});
    CHECK_EQ(adpcm_files, wavs.size());
    CHECK_EQ(standard_coefs, wavs.size());
    CHECK_EQ(odd_no_pad, size_t{187});
    CHECK_EQ(other_diag, size_t{0});
    CHECK_NEAR(seconds, 8704.0, 1.0);  // Gesamtdauer laut fact (ton-video.md 2.2)
}
