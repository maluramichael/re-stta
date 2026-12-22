// Musikstrom: selbst gebaute WAV (MS ADPCM mono und stereo, gekürzter letzter Block, fact kleiner, gleich, größer,
// ohne fact, kaputter Block, PCM 8 und 16) gegen decode_wav, Schleife, Ende, Weg durch den Mischer; mit RESTTA_DATA
// alle Musikstücke der Installation als Strom gleich decode_wav und die Nahtstelle der Schleife.
#include "test.h"

#include "audio/adpcm.h"
#include "audio/mixer.h"
#include "audio/music_stream.h"
#include "audio/wav.h"
#include "core/binary.h"
#include "core/files.h"
#include "core/random.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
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
void chunk(std::vector<uint8_t>& f, const char* id, const std::vector<uint8_t>& body) {
    f.insert(f.end(), id, id + 4);
    put32(f, static_cast<uint32_t>(body.size()));
    f.insert(f.end(), body.begin(), body.end());
    if (body.size() & 1) f.push_back(0);
}
std::vector<uint8_t> riff(const std::vector<uint8_t>& fmt, const std::vector<uint8_t>* fact,
                          const std::vector<uint8_t>& data) {
    std::vector<uint8_t> f{'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E'};
    chunk(f, "fmt ", fmt);
    if (fact) chunk(f, "fact", *fact);
    chunk(f, "data", data);
    store_le32(f.data() + 4, static_cast<uint32_t>(f.size() - 8));
    return f;
}

enum class Fact { None, Exact, Less, PlusOne };

struct AdpcmSpec {
    int channels = 1;
    int rate = 22050;
    int block_align = 256;
    int blocks = 10;  // volle Blöcke
    int rest = 0;     // Byte des gekürzten letzten Blocks
    Fact fact = Fact::Exact;
    int bad_block = -1;  // Block mit Prädiktorindex außerhalb der Tabelle
    uint32_t seed = 1;
};

// MS-ADPCM-Datei mit zufälligen Nibbles und gültigen Blockköpfen (Prädiktorindex 0..6).
std::vector<uint8_t> make_adpcm(const AdpcmSpec& s) {
    const int spb = adpcm::frames_in_block(static_cast<size_t>(s.block_align), s.channels);
    std::vector<uint8_t> fmt;
    put16(fmt, 2);
    put16(fmt, s.channels);
    put32(fmt, static_cast<uint32_t>(s.rate));
    put32(fmt, 0);
    put16(fmt, s.block_align);
    put16(fmt, 4);
    put16(fmt, 32);
    put16(fmt, spb);
    put16(fmt, 7);
    for (const auto& c : adpcm::kStandardCoefs) {
        put16(fmt, c.c1);
        put16(fmt, c.c2);
    }
    MsvcRand rnd(s.seed);
    std::vector<uint8_t> data;
    const int nblocks = s.blocks + (s.rest > 0 ? 1 : 0);
    for (int b = 0; b < nblocks; ++b) {
        const int size = b < s.blocks ? s.block_align : s.rest;
        std::vector<uint8_t> blk(static_cast<size_t>(size));
        for (auto& x : blk) x = static_cast<uint8_t>(rnd.next() & 0xff);
        const size_t head = adpcm::header_size(s.channels);
        if (blk.size() >= head) {
            for (int c = 0; c < s.channels; ++c) {
                blk[static_cast<size_t>(c)] = static_cast<uint8_t>(b == s.bad_block ? 7 + c : rnd.next() % 7);
                const int delta = 16 + rnd.next() % 1500;
                blk[static_cast<size_t>(s.channels + 2 * c)] = static_cast<uint8_t>(delta & 0xff);
                blk[static_cast<size_t>(s.channels + 2 * c + 1)] = static_cast<uint8_t>(delta >> 8);
            }
        }
        data.insert(data.end(), blk.begin(), blk.end());
    }
    const size_t frames =
        static_cast<size_t>(s.blocks) * static_cast<size_t>(spb) +
        static_cast<size_t>(std::min(adpcm::frames_in_block(static_cast<size_t>(s.rest), s.channels), spb));
    std::vector<uint8_t> fact;
    switch (s.fact) {
        case Fact::None:
            return riff(fmt, nullptr, data);
        case Fact::Exact:
            put32(fact, static_cast<uint32_t>(frames));
            break;
        case Fact::Less:
            put32(fact, static_cast<uint32_t>(frames - frames / 3));
            break;
        case Fact::PlusOne:
            put32(fact, static_cast<uint32_t>(frames + 1));
            break;
    }
    return riff(fmt, &fact, data);
}

std::vector<uint8_t> make_pcm(int channels, int bits, int frames, uint32_t seed) {
    std::vector<uint8_t> fmt;
    put16(fmt, 1);
    put16(fmt, channels);
    put32(fmt, 11025);
    put32(fmt, static_cast<uint32_t>(11025 * channels * bits / 8));
    put16(fmt, channels * bits / 8);
    put16(fmt, bits);
    MsvcRand rnd(seed);
    std::vector<uint8_t> data(static_cast<size_t>(frames * channels * bits / 8));
    for (auto& x : data) x = static_cast<uint8_t>(rnd.next() & 0xff);
    return riff(fmt, nullptr, data);
}

// Liest den Strom in Stücken der Größen aus sizes (reihum) bis max_total Frames oder bis zum Ende.
std::vector<int16_t> read_all(MusicStream& s, const std::vector<int>& sizes, size_t max_total,
                              bool* short_mid = nullptr) {
    std::vector<int16_t> out;
    const size_t ch = static_cast<size_t>(s.channels());
    std::vector<int16_t> buf;
    size_t total = 0;
    for (size_t k = 0; total < max_total; ++k) {
        int want = sizes[k % sizes.size()];
        want = static_cast<int>(std::min<size_t>(static_cast<size_t>(want), max_total - total));
        buf.assign(static_cast<size_t>(want) * ch, int16_t{0x5555});
        const int got = s.read(buf.data(), want);
        if (got < 0 || got > want) {
            test::fail(__FILE__, __LINE__, "read liefert " + std::to_string(got) + " bei " + std::to_string(want));
            break;
        }
        out.insert(out.end(), buf.begin(), buf.begin() + static_cast<std::ptrdiff_t>(static_cast<size_t>(got) * ch));
        total += static_cast<size_t>(got);
        if (got < want) {
            if (short_mid) *short_mid = true;
            break;
        }
    }
    return out;
}

const std::vector<int> kSizes[] = {{1}, {7}, {1012}, {4096}, {1, 1026, 3, 500, 2036, 17, 999}};

// Strom ohne Schleife gleich decode_wav, danach 0 und finished; mit Schleife immer volle Stücke und zyklisch gleich.
void check_against_decode(const std::vector<uint8_t>& file, uint32_t expect_bad = 0) {
    auto ref = decode_wav(file);
    REQUIRE(ref.ok());
    Diagnostics diag;
    auto data = parse_music(std::span<const uint8_t>(file), &diag);
    REQUIRE(data.ok());
    CHECK_EQ((*data)->frames, ref->frames());
    const size_t ch = static_cast<size_t>(ref->channels);
    for (const auto& sizes : kSizes) {
        MusicStream s(*data, false);
        CHECK_EQ(s.rate(), ref->rate);
        CHECK_EQ(s.channels(), ref->channels);
        bool short_read = false;
        const auto got = read_all(s, sizes, ref->frames() + 100000, &short_read);
        CHECK(short_read);
        CHECK(got == ref->samples);
        int16_t tmp[8] = {};
        CHECK_EQ(s.read(tmp, 4), 0);
        CHECK(s.finished());
        CHECK_EQ(s.loops(), 0u);
        CHECK_EQ(s.bad_blocks(), expect_bad);
    }
    for (const auto& sizes : kSizes) {
        MusicStream s(*data, true);
        const size_t want = ref->frames() * 5 / 2 + 3;
        bool short_read = false;
        const auto got = read_all(s, sizes, want, &short_read);
        CHECK(!short_read);
        REQUIRE(got.size() == want * ch);
        bool same = true;
        for (size_t i = 0; i < got.size() && same; ++i) same = got[i] == ref->samples[i % ref->samples.size()];
        CHECK(same);
        CHECK_EQ(s.loops(), 2u);
        CHECK(!s.finished());
    }
}

}  // namespace

TEST("audio: Musikstrom gleich decode_wav (ADPCM mono und stereo)") {
    check_against_decode(make_adpcm({1, 22050, 256, 10, 100, Fact::Exact, -1, 1}));
    check_against_decode(make_adpcm({2, 44100, 512, 7, 37, Fact::Exact, -1, 2}));
    check_against_decode(make_adpcm({2, 44100, 2048, 3, 0, Fact::Exact, -1, 3}));
    check_against_decode(make_adpcm({1, 11025, 256, 1, 0, Fact::Exact, -1, 4}));  // ein einziger Block
}

TEST("audio: Musikstrom fact begrenzt, fehlt oder nennt einen Frame mehr") {
    check_against_decode(make_adpcm({2, 22050, 1024, 6, 300, Fact::Less, -1, 5}));
    check_against_decode(make_adpcm({1, 22050, 512, 5, 77, Fact::None, -1, 6}));
    const auto plus = make_adpcm({1, 22050, 256, 4, 0, Fact::PlusOne, -1, 7});
    check_against_decode(plus);
    Diagnostics diag;
    REQUIRE(parse_music(std::span<const uint8_t>(plus), &diag).ok());
    REQUIRE(diag.size() == 1);
    CHECK_EQ(diag[0].code, std::string("wav-fact-plus-1"));
}

TEST("audio: Musikstrom Rest kürzer als ein Blockkopf und kaputter Block") {
    check_against_decode(make_adpcm({1, 22050, 256, 5, 3, Fact::None, -1, 8}));      // 3 Byte tragen nichts
    check_against_decode(make_adpcm({2, 22050, 512, 5, 13, Fact::None, -1, 9}));     // 13 < 14 Byte Stereokopf
    check_against_decode(make_adpcm({2, 44100, 512, 6, 0, Fact::Exact, 2, 10}), 1);  // Block 2 wird Stille
}

TEST("audio: Musikstrom PCM 8 und 16 Bit") {
    check_against_decode(make_pcm(1, 8, 3001, 11));
    check_against_decode(make_pcm(2, 16, 2500, 12));
}

TEST("audio: Musikstrom Fehler beim Lesen") {
    const std::vector<uint8_t> junk{'R', 'I', 'F', 'X', 1, 2, 3};
    CHECK(!parse_music(std::span<const uint8_t>(junk)).ok());
    // Gültiger Kopf ohne einen einzigen Frame.
    auto empty = make_adpcm({1, 22050, 256, 0, 0, Fact::None, -1, 13});
    CHECK(!parse_music(std::span<const uint8_t>(empty)).ok());
    const files::FileSystem fs(test::temp_dir("music_none"));
    CHECK(!load_music(fs, "sound/music/fehlt.wav").ok());
    // Strom ohne Daten liefert nie etwas, auch mit Schleife.
    MusicStream s(nullptr, true);
    int16_t tmp[4] = {};
    CHECK_EQ(s.read(tmp, 2), 0);
    CHECK(s.finished());
}

TEST("audio: Musikstrom laden über die Dateischicht") {
    const std::string dir = test::temp_dir("music_load");
    files::FileSystem fs(dir);
    const auto bytes = make_adpcm({2, 44100, 512, 3, 0, Fact::Exact, -1, 14});
    REQUIRE(fs.write_all("Sound/Music/Probe.wav", bytes));
    auto data = load_music(fs, "sound/music/probe.wav");
    REQUIRE(data.ok());
    CHECK((*data)->file == bytes);
    CHECK_EQ((*data)->info.channels, 2);
    // Zwei Ströme teilen dieselben Daten und laufen unabhängig.
    MusicStream a(*data, false), b(*data, false);
    std::vector<int16_t> x(200), y(200);
    CHECK_EQ(a.read(x.data(), 100), 100);
    CHECK_EQ(b.read(y.data(), 100), 100);
    CHECK(x == y);
}

TEST("audio: Musikstrom Stimme für den Mischer") {
    auto data = parse_music(make_adpcm({1, 22050, 256, 2, 0, Fact::Exact, -1, 15}));
    REQUIRE(data.ok());
    auto s = std::make_shared<MusicStream>(*data, true);
    const VoiceStart v = music_voice(s);
    CHECK(v.stream == s);
    CHECK(!v.pcm);
    CHECK(v.bus == Bus::Music);
    CHECK_EQ(v.priority, 255);
    CHECK_EQ(v.volume, 1.0f);
    CHECK(!v.positional);
    const VoiceStart w = music_voice(s, 51, 300);
    CHECK_NEAR(w.volume, 0.2, 1e-6);
    CHECK_EQ(w.priority, 255);
}

TEST("audio: Musikstrom im Mischer gleich PCM-Stimme, Ende und Bus") {
    // 22050 Hz auf ein 44100-Hz-Gerät: der Mischer resampelt, Strom und PcmBuffer gehen denselben Weg.
    for (const bool loop : {false, true}) {
        const auto file = make_adpcm({2, 22050, 1024, 5, 200, Fact::Exact, -1, 16});
        auto data = parse_music(std::span<const uint8_t>(file));
        REQUIRE(data.ok());
        auto pcm = decode_wav(file);
        REQUIRE(pcm.ok());
        auto shared_pcm = std::make_shared<const PcmBuffer>(pcm.take());

        Mixer ma, mb;
        ma.configure(44100, 2);
        mb.configure(44100, 2);
        const VoiceId ia = ma.start(music_voice(std::make_shared<MusicStream>(*data, loop)));
        VoiceStart vb;
        vb.pcm = shared_pcm;
        vb.bus = Bus::Music;
        vb.priority = 255;
        vb.loop = loop;
        const VoiceId ib = mb.start(vb);
        REQUIRE(ia != kNoVoice);
        REQUIRE(ib != kNoVoice);

        const size_t frames = shared_pcm->frames() * 2 * 3 + 1000;  // drei Durchläufe auf Geräterate
        std::vector<int16_t> a(frames * 2), b(frames * 2);
        const int chunk_sizes[] = {256, 1000, 37, 4096};
        size_t pos = 0;
        for (int k = 0; pos < frames; ++k) {
            const int n = static_cast<int>(std::min<size_t>(static_cast<size_t>(chunk_sizes[k % 4]), frames - pos));
            ma.render(a.data() + pos * 2, n);
            mb.render(b.data() + pos * 2, n);
            pos += static_cast<size_t>(n);
        }
        CHECK(a == b);
        bool nonzero = false;
        for (const int16_t x : a) nonzero = nonzero || x != 0;
        CHECK(nonzero);
        const auto ended = ma.take_ended();
        if (loop) {
            CHECK(ended.empty());
            CHECK(ma.playing(ia));
            // Lautstärke nur über den Mischer: Bus Musik auf 0 macht den Strom stumm.
            ma.set_bus_volume(Bus::Music, 0.0f);
            std::vector<int16_t> quiet(2048);
            ma.render(quiet.data(), 1024);
            CHECK(std::all_of(quiet.begin(), quiet.end(), [](int16_t x) { return x == 0; }));
        } else {
            REQUIRE(ended.size() == 1);
            CHECK_EQ(ended[0], ia);
            CHECK(!ma.playing(ia));
        }
    }
}

TEST("audio: Musikstücke der Installation als Strom") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    std::vector<std::string> names;
    for (const std::string& n : fs.list("sound/music")) {
        if (n.size() > 4 && files::iequals(std::string_view(n).substr(n.size() - 4), ".wav")) names.push_back(n);
    }
    CHECK_EQ(names.size(), size_t{18});  // ton-video.md 2.1
    for (const std::string& name : names) {
        const std::string path = "sound/music/" + name;
        Diagnostics diag;
        auto data = load_music(fs, path, &diag);
        REQUIRE(data.ok());
        auto ref = decode_wav((*data)->file);
        REQUIRE(ref.ok());
        const PcmBuffer& pcm = *ref;
        CHECK_EQ(pcm.channels, 2);  // alle Musik stereo 44,1 kHz (ton-video.md 2.1)
        CHECK_EQ(pcm.rate, 44100);
        const size_t ch = static_cast<size_t>(pcm.channels);
        const size_t n = pcm.frames();
        CHECK_EQ((*data)->frames, n);

        // Ohne Schleife: ganzer Strom gleich decode_wav, in Stücken wie der Mischer (kStreamChunk + 2).
        {
            MusicStream s(*data, false);
            bool short_read = false;
            const auto got = read_all(s, {1026, 1024, 2}, n + 10000, &short_read);
            CHECK(short_read);
            if (got != pcm.samples) test::fail(__FILE__, __LINE__, path + ": Strom ungleich decode_wav");
            CHECK(s.finished());
            CHECK_EQ(s.bad_blocks(), 0u);
        }
        // Mit Schleife: über die Naht hinweg folgt auf den letzten Frame genau der erste.
        constexpr size_t kAfter = 4096;
        MusicStream s(*data, true);
        const auto got = read_all(s, {1026}, n + kAfter);
        REQUIRE(got.size() == (n + kAfter) * ch);
        CHECK(std::equal(pcm.samples.begin(), pcm.samples.end(), got.begin()));
        CHECK(std::equal(got.begin() + static_cast<std::ptrdiff_t>(n * ch), got.end(), pcm.samples.begin()));
        CHECK_EQ(s.loops(), 1u);

        // Sprung an der Naht gegen den größten Sprung zwischen zwei Nachbarframes im Stück selbst.
        int seam = 0, max_step = 0;
        for (size_t c = 0; c < ch; ++c) {
            seam = std::max(seam, std::abs(pcm.samples[c] - pcm.samples[(n - 1) * ch + c]));
            for (size_t i = 1; i < n; ++i)
                max_step = std::max(max_step, std::abs(pcm.samples[i * ch + c] - pcm.samples[(i - 1) * ch + c]));
        }
        std::printf("  %-24s frames %8zu  Naht %5d  größter Nachbarsprung %5d\n", name.c_str(), n, seam, max_step);
        // dropshipsequence und endgame schleifen im Original nicht (Modus 0x2000, ton-video.md 2.4).
        const bool loops_in_original =
            !files::iequals(name, "dropshipsequence.wav") && !files::iequals(name, "endgame.wav");
        if (loops_in_original && seam > max_step)
            test::fail(__FILE__, __LINE__,
                       path + ": Sprung an der Naht " + std::to_string(seam) + " größer als jeder im Stück");
    }
}
