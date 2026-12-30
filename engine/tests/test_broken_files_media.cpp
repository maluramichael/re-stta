// Broken files (broken_files.h) for the readers of engine/video and engine/audio, built like test_broken_files.cpp.
// The readers, one line each:
//
//   AviFile::open (and MoviePlayer on it)   video/avi.cpp             fmv/*.avi
//   parse_wav, decode_wav                   audio/wav.cpp             sound/**/*.wav
//   parse_music (and MusicStream on it)     audio/music_stream.cpp    sound/music/*.wav
//   parse_sounddef                          audio/sound_def.cpp       sound/sounddef.txt
#include "audio/wav_builder.h"
#include "broken_files.h"
#include "test.h"
#include "video/riff_builder.h"

#include "audio/adpcm.h"
#include "audio/music_stream.h"
#include "audio/sound_def.h"
#include "audio/wav.h"
#include "core/files.h"
#include "video/avi.h"
#include "video/movie_player.h"

#include <array>
#include <ctime>
#include <fstream>
#include <string>
#include <vector>

using namespace restta;
using test::broken::Answer;
using test::broken::Bytes;
using test::broken::bytes_of;
using test::broken::Format;

namespace {

// The AVI reader reads from a file, so every input goes to one first. The player uses header, streams and chunks.
Answer read_avi(std::span<const uint8_t> bytes) {
    static const std::string dir = test::temp_dir("broken_avi");
    const std::string path = dir + "broken.avi";
    std::ofstream(path, std::ios::binary | std::ios::trunc)
        .write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    auto avi = video::AviFile::open(files::Stream(path));
    if (!avi) return Answer{avi.error()};
    std::vector<uint8_t> chunk;
    for (size_t s = 0; s < avi->streams().size(); ++s) {
        const int n = avi->streams()[s].number;
        for (size_t i = 0; i < avi->chunk_count(n) && i < 64; ++i) (void)avi->read_chunk(*avi->chunk(n, i), chunk);
    }
    auto movie = video::MoviePlayer::open(files::FileSystem(dir), "broken.avi");
    if (!movie) return {};
    std::array<int16_t, 512> out{};
    for (const double step : {0.0, 0.04, 1.0, 1e9}) {
        (void)movie->advance(step);
        if (const auto audio = movie->audio()) (void)audio->read(out.data(), 128);
    }
    return {};
}

const Format avi_format{read_avi};

Answer read_wav(std::span<const uint8_t> bytes) {
    Diagnostics diag;
    const auto pcm = audio::decode_wav(bytes, &diag);
    return pcm ? Answer{} : Answer{pcm.error()};
}

const Format wav_format{read_wav};

Answer read_music(std::span<const uint8_t> bytes) {
    Diagnostics diag;
    const auto music = audio::parse_music(bytes, &diag);
    if (!music) return Answer{music.error()};
    constexpr bool kLoop = true;
    audio::MusicStream stream(*music, kLoop);
    std::vector<int16_t> out(4096 * static_cast<size_t>(stream.channels()));
    for (int i = 0; i < 4; ++i) (void)stream.read(out.data(), 4096);
    return {};
}

const Format music_format{read_music};

Answer read_sounddef(std::span<const uint8_t> bytes) {
    Diagnostics diag;
    const auto table = audio::parse_sounddef({reinterpret_cast<const char*>(bytes.data()), bytes.size()}, &diag);
    if (!table) return Answer{table.error()};
    (void)table->at(-1);
    (void)table->at(table->size());
    return {};
}

const Format sounddef_format{read_sounddef,
                             nullptr,
                             {"[SoundEffectRunTimeBindingData]", "File0=", "File1=", "File811=", "File999999999=",
                              "128,255,1.0,2.0,3", " ;NAME", ",", "\n"}};

// MS ADPCM with two blocks, the format of the game's sounds.
Bytes valid_adpcm_wav(int channels) {
    constexpr int kAlign = 64;
    std::vector<uint8_t> fmt;
    test::wav::put16(fmt, 2);
    test::wav::put16(fmt, channels);
    test::wav::put32(fmt, 22050);
    test::wav::put32(fmt, 11025);
    test::wav::put16(fmt, kAlign);
    test::wav::put16(fmt, 4);
    test::wav::put16(fmt, 32);
    test::wav::put16(fmt, audio::adpcm::frames_in_block(kAlign, channels));
    test::wav::put16(fmt, static_cast<int>(audio::adpcm::kStandardCoefs.size()));
    for (const audio::adpcm::Coef& c : audio::adpcm::kStandardCoefs) {
        test::wav::put16(fmt, c.c1);
        test::wav::put16(fmt, c.c2);
    }
    std::vector<uint8_t> fact;
    test::wav::put32(fact, 100);
    const std::vector<uint8_t> blocks(2 * kAlign, 0);
    return test::wav::riff(fmt, &fact, blocks);
}

void avi_header(test::avi::Riff& r) {
    const size_t avih = r.begin("avih");
    for (const uint32_t v : {40000u, 0u, 0u, video::kAvifHasIndex, 2u, 0u, 2u, 4096u, 32u, 16u, 0u, 0u, 0u, 0u})
        r.u32(v);
    r.end(avih);
}

void avi_stream(test::avi::Riff& r, const char* type, const char* handler, const std::vector<uint8_t>& strf) {
    const size_t strl = r.begin_list("strl");
    const size_t strh = r.begin("strh");
    r.id(type);
    r.id(handler);
    r.u32(0);
    r.u16(0);
    r.u16(0);
    for (const uint32_t v : {0u, 1u, 25u, 0u, 2u, 4096u, 10000u, 0u}) r.u32(v);  // scale 1, rate 25, length 2
    for (const uint32_t v : {0u, 0u, 32u, 16u}) r.u32(v);
    r.end(strh);
    r.chunk("strf", strf);
    r.end(strl);
}

// A video stream (IV50) and MS ADPCM sound, two chunks of each and an idx1.
Bytes valid_avi() {
    test::avi::Riff video_strf;
    video_strf.u32(40);
    video_strf.u32(32);
    video_strf.u32(16);
    video_strf.u16(1);
    video_strf.u16(24);
    video_strf.id("IV50");
    for (const uint32_t v : {1536u, 0u, 0u, 0u, 0u}) video_strf.u32(v);

    test::avi::Riff audio_strf;
    audio_strf.u16(video::kWaveFormatMsAdpcm);
    audio_strf.u16(1);
    audio_strf.u32(22050);
    audio_strf.u32(11025);
    audio_strf.u16(64);
    audio_strf.u16(4);
    audio_strf.u16(32);
    audio_strf.u16(static_cast<uint16_t>(audio::adpcm::frames_in_block(64, 1)));
    audio_strf.u16(7);
    for (const audio::adpcm::Coef& c : audio::adpcm::kStandardCoefs) {
        audio_strf.u16(static_cast<uint16_t>(c.c1));
        audio_strf.u16(static_cast<uint16_t>(c.c2));
    }

    test::avi::Riff r;
    const size_t riff = r.begin("RIFF");
    r.id("AVI ");
    const size_t hdrl = r.begin_list("hdrl");
    avi_header(r);
    avi_stream(r, "vids", "IV50", video_strf.b);
    avi_stream(r, "auds", "\0\0\0\0", audio_strf.b);
    r.end(hdrl);
    const size_t movi = r.begin_list("movi");
    const size_t movi_type = movi;
    struct Entry {
        const char* id;
        size_t at;
        size_t size;
    };
    std::vector<Entry> entries;
    for (const char* id : {"01wb", "00dc", "01wb", "00dc"}) {
        const std::vector<uint8_t> data(id[1] == '1' ? 128 : 7, 0);
        entries.push_back({id, r.b.size(), data.size()});
        r.chunk(id, data);
    }
    r.end(movi);
    const size_t idx1 = r.begin("idx1");
    for (const Entry& e : entries) {
        r.id(e.id);
        r.u32(video::kAviIfKeyframe);
        r.u32(static_cast<uint32_t>(e.at - movi_type));
        r.u32(static_cast<uint32_t>(e.size));
    }
    r.end(idx1);
    r.end(riff);
    return r.b;
}

}  // namespace

TEST("broken files: AviFile") {
    test::broken::made_up(avi_format);
    test::broken::cut_and_damaged(avi_format, valid_avi());
}
TEST("broken files: AviFile, game files") {
    test::broken::game_files(avi_format, {".avi"}, 2);
}

// Found by these tests: a video stream of 2147483647 frames at 4294967295 per second held advance() for minutes.
TEST("broken files: AviFile, huge frame count") {
    Bytes bytes = valid_avi();
    // strh of the video stream: scale, rate and length follow "vids", handler, flags, two words and initial frames.
    const std::string_view text(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    const size_t strh = text.find("vids");
    REQUIRE(strh != std::string_view::npos);
    store_le32(bytes.data() + strh + 24, 0xffffffffu);  // rate
    store_le32(bytes.data() + strh + 32, 0x7fffffffu);  // length
    const std::clock_t start = std::clock();
    CHECK(!read_avi(bytes));
    CHECK(static_cast<double>(std::clock() - start) / CLOCKS_PER_SEC < 3.0);
}

TEST("broken files: parse_wav") {
    test::broken::made_up(wav_format);
    test::broken::cut_and_damaged(wav_format, test::wav::pcm_wav({200, 22050, 2, 5}));
    test::broken::cut_and_damaged(wav_format, valid_adpcm_wav(1));
    test::broken::cut_and_damaged(wav_format, valid_adpcm_wav(2));
}
TEST("broken files: parse_wav, game files") {
    test::broken::game_files(wav_format, {".wav"}, 12);
}

TEST("broken files: parse_music") {
    test::broken::made_up(music_format);
    test::broken::cut_and_damaged(music_format, test::wav::pcm_wav({200, 22050, 2, 5}));
    test::broken::cut_and_damaged(music_format, valid_adpcm_wav(2));
}
TEST("broken files: parse_music, game files") {
    test::broken::game_files(music_format, {".wav"}, 12);
}

TEST("broken files: parse_sounddef") {
    test::broken::made_up(sounddef_format);
    test::broken::cut_and_damaged(sounddef_format, bytes_of("[SoundEffectRunTimeBindingData]\n"
                                                            "File0=128,255,1.0,2.0,3 ;CLICK\nFile1=1,2,3,4,5\n"));
}
TEST("broken files: parse_sounddef, game files") {
    test::broken::game_files(sounddef_format, {"sounddef.txt"}, 1);
}
