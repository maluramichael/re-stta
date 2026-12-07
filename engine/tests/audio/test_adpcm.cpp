// MS-ADPCM-Blockdekoder: von Hand nachgerechnete Blöcke, Rundlauf mit eigenem Kodierer im Test und (nur Windows)
// unabhängige Gegenprobe mit dem ACM des Systems (msacm32, Codec msadp32.acm), ohne und mit Spieldateien.
#include "test.h"

#include "audio/adpcm.h"
#include "audio/wav.h"
#include "core/binary.h"
#include "core/files.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
// clang-format off
#include <mmsystem.h>
#include <mmreg.h>
#include <msacm.h>
// clang-format on
#pragma comment(lib, "msacm32.lib")
#endif

using namespace restta;
using namespace restta::audio;

namespace {

void put16(std::vector<uint8_t>& v, int x) {
    v.push_back(static_cast<uint8_t>(x & 0xff));
    v.push_back(static_cast<uint8_t>((x >> 8) & 0xff));
}

// Mono-Blockkopf: Prädiktor, Delta, Sample 1, Sample 2.
std::vector<uint8_t> mono_head(int pred, int delta, int s1, int s2) {
    std::vector<uint8_t> b{static_cast<uint8_t>(pred)};
    put16(b, delta);
    put16(b, s1);
    put16(b, s2);
    return b;
}

int decode(const std::vector<uint8_t>& block, int channels, int16_t* out, int max_frames, int spb = 0) {
    return adpcm::decode_block(block.data(), block.size(), channels, spb, adpcm::kStandardCoefs.data(),
                               static_cast<int>(adpcm::kStandardCoefs.size()), out, max_frames);
}

// ---------------------------------------------------------------- eigener Kodierer (nur für den Rundlauf)

constexpr int kAdapt[16] = {230, 230, 230, 230, 307, 409, 512, 614, 768, 614, 512, 409, 307, 230, 230, 230};

struct EncState {
    int c1, c2, delta, s1, s2;
};

// Kodiert frames Frames (verschränkt) als einen Block mit festem Prädiktor; recon erhält die Rekonstruktion des
// Kodierers, die der Dekoder bitgleich liefern muss.
std::vector<uint8_t> encode_block(const int16_t* x, int frames, int channels, int pred, int delta0,
                                  std::vector<int16_t>& recon) {
    std::vector<uint8_t> b;
    EncState st[2];
    for (int ch = 0; ch < channels; ++ch) b.push_back(static_cast<uint8_t>(pred));
    for (int ch = 0; ch < channels; ++ch) put16(b, delta0);
    for (int ch = 0; ch < channels; ++ch) put16(b, x[channels + ch]);  // Sample 1 = Frame 1
    for (int ch = 0; ch < channels; ++ch) put16(b, x[ch]);             // Sample 2 = Frame 0
    for (int ch = 0; ch < channels; ++ch) {
        st[ch] = {adpcm::kStandardCoefs[static_cast<size_t>(pred)].c1,
                  adpcm::kStandardCoefs[static_cast<size_t>(pred)].c2, delta0, x[channels + ch], x[ch]};
        recon.push_back(x[ch]);
    }
    for (int ch = 0; ch < channels; ++ch) recon.push_back(x[channels + ch]);
    std::vector<int> nibbles;
    for (int f = 2; f < frames; ++f) {
        for (int ch = 0; ch < channels; ++ch) {
            EncState& s = st[ch];
            const int predicted = (s.s1 * s.c1 + s.s2 * s.c2) >> 8;
            const int err = x[f * channels + ch] - predicted;
            int n = static_cast<int>(std::lround(static_cast<double>(err) / s.delta));
            n = std::clamp(n, -8, 7);
            const int sample = std::clamp(predicted + n * s.delta, -32768, 32767);
            s.s2 = s.s1;
            s.s1 = sample;
            s.delta = std::max(16, s.delta * kAdapt[n & 15] / 256);
            recon.push_back(static_cast<int16_t>(sample));
            nibbles.push_back(n & 15);
        }
    }
    for (size_t i = 0; i < nibbles.size(); i += 2) {
        const int lo = i + 1 < nibbles.size() ? nibbles[i + 1] : 0;
        b.push_back(static_cast<uint8_t>((nibbles[i] << 4) | lo));
    }
    return b;
}

std::vector<int16_t> sine(int frames, int channels, double period, double amp) {
    std::vector<int16_t> v;
    for (int f = 0; f < frames; ++f)
        for (int ch = 0; ch < channels; ++ch)
            v.push_back(static_cast<int16_t>(std::lround(amp * std::sin((f + ch * 7) * 6.283185307179586 / period))));
    return v;
}

}  // namespace

// ---------------------------------------------------------------- von Hand nachgerechnet

TEST("audio: ADPCM Mono-Block von Hand nachgerechnet") {
    // Prädiktor 0 (256, 0): Vorhersage = Sample 1. Delta 16, Sample 1 = 100, Sample 2 = 50.
    // Nibbles 1, 2, 0xF (-1), 8 (-8):
    //   1:  100 + 1*16 = 116, Delta 16*230/256 = 14 -> Mindestwert 16
    //   2:  116 + 2*16 = 148, Delta 16
    //   -1: 148 - 16   = 132, Delta 16 (Tabelle[15] = 230)
    //   -8: 132 - 128  = 4,   Delta 16*768/256 = 48
    auto b = mono_head(0, 16, 100, 50);
    b.push_back(0x12);
    b.push_back(0xF8);
    int16_t out[8] = {};
    REQUIRE(decode(b, 1, out, 8) == 6);
    const int16_t want[6] = {50, 100, 116, 148, 132, 4};
    for (int i = 0; i < 6; ++i) CHECK_EQ(out[i], want[i]);
    CHECK_EQ(adpcm::frames_in_block(b.size(), 1), 6);

    // Delta wächst: Prädiktor 1 (512, -256) = 2*s1 - s2. Sample 1 = 10, Sample 2 = 0, Delta 20, Nibbles 7, 7:
    //   7: 2*10 - 0 + 7*20 = 160, Delta 20*614/256 = 47 (Tabelle[7] = 614)
    //   7: 2*160 - 10 + 7*47 = 639, Delta 47*614/256 = 112
    auto c = mono_head(1, 20, 10, 0);
    c.push_back(0x77);
    REQUIRE(decode(c, 1, out, 8) == 4);
    CHECK_EQ(out[2], 160);
    CHECK_EQ(out[3], 639);
}

TEST("audio: ADPCM Vorhersage rundet ab") {
    // Prädiktor 3 (192, 64): Sample 1 = -3, Sample 2 = 0 -> -576/256 = -2,25. Abrunden (>> 8) ergibt -3, eine
    // C-Division (Richtung 0) ergäbe -2. Der ACM des Systems rundet ab (Test "audio: ADPCM bitgleich zum ACM").
    auto b = mono_head(3, 16, -3, 0);
    b.push_back(0x00);  // Nibble 0: Sample = Vorhersage
    int16_t out[4] = {};
    REQUIRE(decode(b, 1, out, 4) == 4);
    CHECK_EQ(out[2], -3);
    // Positiv: 3*192/256 = 2,25 -> 2.
    auto c = mono_head(3, 16, 3, 0);
    c.push_back(0x00);
    REQUIRE(decode(c, 1, out, 4) == 4);
    CHECK_EQ(out[2], 2);
}

TEST("audio: ADPCM Begrenzung auf int16") {
    // Prädiktor 1: 2*30000 - 0 = 60000 -> 32767; danach 2*32767 - 30000 + (-8)*16 = 35406 -> 32767.
    auto b = mono_head(1, 16, 30000, 0);
    b.push_back(0x08);
    int16_t out[4] = {};
    REQUIRE(decode(b, 1, out, 4) == 4);
    CHECK_EQ(out[2], 32767);
    CHECK_EQ(out[3], 32767);
    auto c = mono_head(1, 16, -30000, 0);
    c.push_back(0x00);
    REQUIRE(decode(c, 1, out, 4) == 4);
    CHECK_EQ(out[2], -32768);
}

TEST("audio: ADPCM Stereo-Kopf verschränkt, oberes Nibble links") {
    // Kopf: Prädiktor L=0 R=2, Delta L=16 R=32, Sample 1 L=1000 R=-1000, Sample 2 L=900 R=-900.
    std::vector<uint8_t> b{0, 2};
    put16(b, 16);
    put16(b, 32);
    put16(b, 1000);
    put16(b, -1000);
    put16(b, 900);
    put16(b, -900);
    REQUIRE(b.size() == adpcm::header_size(2));
    b.push_back(0x31);  // L Nibble 3, R Nibble 1
    b.push_back(0xE2);  // L Nibble -2, R Nibble 2
    // L (256, 0): 1000 + 3*16 = 1048 (Delta 16); 1048 - 2*16 = 1016.
    // R (0, 0):   Vorhersage 0: 0 + 1*32 = 32 (Delta 32*230/256 = 28); 0 + 2*28 = 56.
    int16_t out[8] = {};
    REQUIRE(decode(b, 2, out, 4) == 4);
    const int16_t want[8] = {900, -900, 1000, -1000, 1048, 32, 1016, 56};
    for (int i = 0; i < 8; ++i) CHECK_EQ(out[i], want[i]);
}

TEST("audio: ADPCM Grenzen: max_frames, samples_per_block, kaputte Blöcke") {
    auto b = mono_head(0, 16, 100, 50);
    b.push_back(0x12);
    b.push_back(0xF8);
    int16_t out[8];
    std::fill(out, out + 8, int16_t{0x5555});
    CHECK_EQ(decode(b, 1, out, 3), 3);  // nur 3 Frames geschrieben
    CHECK_EQ(out[2], 116);
    CHECK_EQ(out[3], 0x5555);
    CHECK_EQ(decode(b, 1, out, 8, 5), 5);  // wSamplesPerBlock begrenzt
    CHECK_EQ(decode(b, 1, out, 1), 1);
    CHECK_EQ(out[0], 50);
    CHECK_EQ(decode(b, 1, out, 0), 0);

    // Gekürzter Block: nur Kopf -> 2 Frames; Kopf unvollständig -> kaputt.
    auto head = mono_head(0, 16, 7, 8);
    CHECK_EQ(decode(head, 1, out, 8), 2);
    CHECK_EQ(out[0], 8);
    CHECK_EQ(out[1], 7);
    head.pop_back();
    CHECK_EQ(decode(head, 1, out, 8), adpcm::kBadBlock);
    // Prädiktorindex 7 bei sieben Paaren.
    auto bad = mono_head(7, 16, 0, 0);
    CHECK_EQ(decode(bad, 1, out, 8), adpcm::kBadBlock);
    // Kanäle außer 1 und 2.
    CHECK_EQ(decode(b, 3, out, 8), adpcm::kBadBlock);
    CHECK_EQ(adpcm::frames_in_block(256, 1), 500);
    CHECK_EQ(adpcm::frames_in_block(2048, 2), 2036);
    CHECK_EQ(adpcm::frames_in_block(13, 2), 0);
}

TEST("audio: ADPCM Rundlauf mit eigenem Kodierer") {
    for (int channels = 1; channels <= 2; ++channels) {
        for (int pred = 0; pred < 7; ++pred) {
            const int frames = 500;
            auto x = sine(frames, channels, 37.0, 12000.0);
            std::vector<int16_t> recon;
            auto block = encode_block(x.data(), frames, channels, pred, 64, recon);
            CHECK_EQ(static_cast<int>(block.size()),
                     static_cast<int>(adpcm::header_size(channels)) + (frames - 2) * channels / 2);
            std::vector<int16_t> out(static_cast<size_t>(frames * channels));
            REQUIRE(decode(block, channels, out.data(), frames) == frames);
            CHECK(out == recon);  // bitgleich zur Rekonstruktion des Kodierers
            if (pred == 1) {      // ein gut passender Prädiktor folgt dem Sinus eng
                double err = 0;
                for (size_t i = 0; i < out.size(); ++i) err += std::fabs(static_cast<double>(out[i]) - x[i]);
                CHECK(err / static_cast<double>(out.size()) < 400.0);
            }
        }
    }
}

// ---------------------------------------------------------------- Gegenprobe ACM (nur Windows)

#ifdef _WIN32
namespace {

// Wandelt src mit dem ACM von Format from nach Format to (je ganze WAVEFORMATEX samt Erweiterung).
std::optional<std::vector<uint8_t>> acm_convert(const std::vector<uint8_t>& from, const std::vector<uint8_t>& to,
                                                const uint8_t* src, size_t size, std::string& why) {
    std::vector<uint8_t> f = from, t = to;  // ACM will veränderbare Zeiger
    HACMSTREAM has = nullptr;
    MMRESULT mr = acmStreamOpen(&has, nullptr, reinterpret_cast<LPWAVEFORMATEX>(f.data()),
                                reinterpret_cast<LPWAVEFORMATEX>(t.data()), nullptr, 0, 0, ACM_STREAMOPENF_NONREALTIME);
    if (mr != 0) {
        why = "acmStreamOpen " + std::to_string(mr);
        return std::nullopt;
    }
    DWORD out_len = 0;
    mr = acmStreamSize(has, static_cast<DWORD>(size), &out_len, ACM_STREAMSIZEF_SOURCE);
    if (mr != 0) {
        acmStreamClose(has, 0);
        why = "acmStreamSize " + std::to_string(mr);
        return std::nullopt;
    }
    std::vector<uint8_t> in(src, src + size);
    std::vector<uint8_t> out(out_len + 65536);
    ACMSTREAMHEADER h{};
    h.cbStruct = sizeof h;
    h.pbSrc = in.data();
    h.cbSrcLength = static_cast<DWORD>(in.size());
    h.pbDst = out.data();
    h.cbDstLength = static_cast<DWORD>(out.size());
    mr = acmStreamPrepareHeader(has, &h, 0);
    if (mr == 0) mr = acmStreamConvert(has, &h, ACM_STREAMCONVERTF_START | ACM_STREAMCONVERTF_END);
    const DWORD used = h.cbDstLengthUsed;
    acmStreamUnprepareHeader(has, &h, 0);
    acmStreamClose(has, 0);
    if (mr != 0) {
        why = "acmStreamConvert " + std::to_string(mr);
        return std::nullopt;
    }
    out.resize(used);
    return out;
}

std::vector<uint8_t> pcm16_format(int channels, int rate) {
    WAVEFORMATEX w{};
    w.wFormatTag = WAVE_FORMAT_PCM;
    w.nChannels = static_cast<WORD>(channels);
    w.nSamplesPerSec = static_cast<DWORD>(rate);
    w.nBlockAlign = static_cast<WORD>(2 * channels);
    w.nAvgBytesPerSec = w.nSamplesPerSec * w.nBlockAlign;
    w.wBitsPerSample = 16;
    w.cbSize = 0;
    std::vector<uint8_t> v(sizeof w);
    std::memcpy(v.data(), &w, sizeof w);
    return v;
}

std::vector<int16_t> to_i16(const std::vector<uint8_t>& bytes) {
    std::vector<int16_t> v(bytes.size() / 2);
    for (size_t i = 0; i < v.size(); ++i)
        v[i] = static_cast<int16_t>(static_cast<uint16_t>(bytes[2 * i] | (bytes[2 * i + 1] << 8)));
    return v;
}

// Vergleicht die gemeinsame Länge; liefert die Zahl abweichender Samples (und den ersten Index).
size_t count_diff(const std::vector<int16_t>& a, const std::vector<int16_t>& b, size_t& first) {
    size_t n = 0;
    first = SIZE_MAX;
    for (size_t i = 0; i < std::min(a.size(), b.size()); ++i)
        if (a[i] != b[i]) {
            if (first == SIZE_MAX) first = i;
            ++n;
        }
    return n;
}

void write_fmt_chunk(std::vector<uint8_t>& file, const std::vector<uint8_t>& fmt) {
    file.insert(file.end(), {'f', 'm', 't', ' '});
    uint8_t len[4];
    store_le32(len, static_cast<uint32_t>(fmt.size()));
    file.insert(file.end(), len, len + 4);
    file.insert(file.end(), fmt.begin(), fmt.end());
    if (fmt.size() & 1) file.push_back(0);
}

}  // namespace

TEST("audio: ADPCM bitgleich zum ACM (selbst kodiert)") {
    // Der ACM kodiert einen Sinus mit Rauschen nach MS ADPCM; ACM und eigener Dekoder müssen dasselbe liefern.
    for (int channels = 1; channels <= 2; ++channels) {
        const int rate = 22050;
        auto pcm_fmt = pcm16_format(channels, rate);
        DWORD max_fmt = 0;
        REQUIRE(acmMetrics(nullptr, ACM_METRIC_MAX_SIZE_FORMAT, &max_fmt) == 0);
        std::vector<uint8_t> adpcm_fmt(max_fmt);
        auto* dst = reinterpret_cast<LPWAVEFORMATEX>(adpcm_fmt.data());
        dst->wFormatTag = WAVE_FORMAT_ADPCM;
        std::vector<uint8_t> pf = pcm_fmt;
        MMRESULT mr = acmFormatSuggest(nullptr, reinterpret_cast<LPWAVEFORMATEX>(pf.data()), dst, max_fmt,
                                       ACM_FORMATSUGGESTF_WFORMATTAG);
        if (mr != 0) SKIP("kein MS-ADPCM-Codec im ACM");
        adpcm_fmt.resize(sizeof(WAVEFORMATEX) + dst->cbSize);

        // Eingabe: Sinus, dazu Sprünge und Rauschen, damit alle Prädiktoren und Begrenzungen vorkommen.
        const int frames = 30000;
        auto x = sine(frames, channels, 91.0, 9000.0);
        uint32_t seed = 12345;
        for (size_t i = 0; i < x.size(); ++i) {
            seed = seed * 1103515245u + 12345u;
            int v = x[i] + static_cast<int>((seed >> 16) % 4001) - 2000;
            if ((i / 3000) % 4 == 3) v = (i % 50 < 25) ? 32767 : -32768;
            x[i] = static_cast<int16_t>(std::clamp(v, -32768, 32767));
        }
        std::string why;
        auto enc = acm_convert(pcm_fmt, adpcm_fmt, reinterpret_cast<const uint8_t*>(x.data()), x.size() * 2, why);
        if (!enc) SKIP("ACM kodiert nicht: " + why);
        auto dec = acm_convert(adpcm_fmt, pcm_fmt, enc->data(), enc->size(), why);
        REQUIRE(dec.has_value());
        const auto acm = to_i16(*dec);

        // Eigener Dekoder über eine WAV ohne fact.
        std::vector<uint8_t> file{'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E'};
        write_fmt_chunk(file, adpcm_fmt);
        file.insert(file.end(), {'d', 'a', 't', 'a'});
        uint8_t len[4];
        store_le32(len, static_cast<uint32_t>(enc->size()));
        file.insert(file.end(), len, len + 4);
        file.insert(file.end(), enc->begin(), enc->end());
        auto pcm = decode_wav(file);
        REQUIRE(pcm.ok());
        CHECK_EQ(pcm->channels, channels);
        size_t first = 0;
        const size_t diff = count_diff(pcm->samples, acm, first);
        CHECK_EQ(diff, size_t{0});
        if (diff) {
            const size_t lo = first >= 4 ? first - 4 : 0;
            std::printf("    erste Abweichung bei Sample %zu (Blockgröße %u):", first,
                        reinterpret_cast<const WAVEFORMATEX*>(adpcm_fmt.data())->nBlockAlign);
            for (size_t i = lo; i < first + 4 && i < acm.size(); ++i)
                std::printf(" [%zu] %d/%d", i, pcm->samples[i], acm[i]);
            std::printf("\n");
        }
        CHECK_EQ(pcm->samples.size(), acm.size());
        if (pcm->samples.size() != acm.size())
            std::printf("    ACM %zu Samples, eigener Dekoder %zu (Kanäle %d)\n", acm.size(), pcm->samples.size(),
                        channels);
    }
}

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

TEST("audio: ADPCM bitgleich zum ACM (Spieldateien)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    files::FileSystem fs(dir);
    std::vector<std::string> wavs;
    collect_wavs(fs, "sound", wavs);
    REQUIRE(!wavs.empty());

    size_t compared = 0, identical = 0, tail_files = 0;
    for (size_t i = 0; i < wavs.size(); ++i) {
        auto bytes = fs.read_all(wavs[i]);
        REQUIRE(bytes.has_value());
        auto info = parse_wav(*bytes);
        REQUIRE(info.ok());
        auto mine = decode_wav(*info, *bytes);
        REQUIRE(mine.ok());

        // fmt-Block der Datei unverändert als Quellformat für den ACM.
        const uint8_t* fmt = nullptr;
        size_t fmt_size = 0;
        for (size_t pos = 12; pos + 8 <= bytes->size();) {
            const size_t sz = load_le32(bytes->data() + pos + 4);
            if (std::memcmp(bytes->data() + pos, "fmt ", 4) == 0) {
                fmt = bytes->data() + pos + 8;
                fmt_size = sz;
                break;
            }
            pos += 8 + sz + (sz & 1);
        }
        REQUIRE(fmt != nullptr);
        std::vector<uint8_t> src_fmt(fmt, fmt + fmt_size);
        std::string why;
        auto dec = acm_convert(src_fmt, pcm16_format(info->channels, info->rate), bytes->data() + info->data_offset,
                               info->data_size, why);
        if (!dec) {
            test::fail(__FILE__, __LINE__, wavs[i] + ": " + why);
            continue;
        }
        const auto acm = to_i16(*dec);
        size_t first = 0;
        const size_t diff = count_diff(mine->samples, acm, first);
        ++compared;
        if (diff == 0)
            ++identical;
        else
            test::fail(
                __FILE__, __LINE__,
                wavs[i] + ": " + std::to_string(diff) + " Samples verschieden, erstes bei " + std::to_string(first));
        // Länge: der ACM kennt fact nicht und dekodiert alle Blöcke samt gekürztem Restblock, genau data_frames().
        // Das belegt auch die 227 Dateien mit fact = Frames + 1: Auch der ACM findet den letzten Frame nicht.
        CHECK_EQ(acm.size(), info->data_frames() * static_cast<size_t>(info->channels));
        if (acm.size() != mine->samples.size()) ++tail_files;
    }
    std::printf("    %zu Dateien mit dem ACM verglichen, %zu bitgleich, %zu länger als fact erlaubt\n", compared,
                identical, tail_files);
    CHECK_EQ(identical, compared);
}
#endif
