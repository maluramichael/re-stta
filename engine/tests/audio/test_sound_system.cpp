// Tonsystem (audio/sound_system.h): Regeln mit erfundenen Daten (sounddef.txt und kleine PCM-Dateien an den Pfaden
// der echten Exe-Tabellen in einem Temp-Ordner) und mit den Dateien der Installation (RESTTA_DATA).
#include "test.h"

#include "audio/sound_def.h"
#include "audio/sound_system.h"
#include "audio/sound_tables.h"
#include "core/files.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace restta;

namespace {

// Zeile einer erfundenen sounddef.txt: Priorität, Lautstärke, Mindestabstand, Reichweite, Höchstzahl.
struct Def {
    int priority = 200;
    int volume = 255;
    int min_distance = 1;
    int max_distance = 0;
    int max_instances = 10000;
};

void put16(std::vector<uint8_t>& b, uint32_t v) {
    b.push_back(static_cast<uint8_t>(v));
    b.push_back(static_cast<uint8_t>(v >> 8));
}
void put32(std::vector<uint8_t>& b, uint32_t v) {
    put16(b, v & 0xffff);
    put16(b, v >> 16);
}
void put_tag(std::vector<uint8_t>& b, const char* t) {
    b.insert(b.end(), t, t + 4);
}

// PCM 16 Bit mit konstantem Wert.
std::vector<uint8_t> pcm_wav(int frames, int16_t value, int rate = 44100, int channels = 1) {
    const uint32_t data = static_cast<uint32_t>(frames * channels * 2);
    std::vector<uint8_t> b;
    put_tag(b, "RIFF");
    put32(b, 36 + data);
    put_tag(b, "WAVE");
    put_tag(b, "fmt ");
    put32(b, 16);
    put16(b, 1);
    put16(b, static_cast<uint32_t>(channels));
    put32(b, static_cast<uint32_t>(rate));
    put32(b, static_cast<uint32_t>(rate * channels * 2));
    put16(b, static_cast<uint32_t>(channels * 2));
    put16(b, 16);
    put_tag(b, "data");
    put32(b, data);
    for (int i = 0; i < frames * channels; ++i) put16(b, static_cast<uint16_t>(value));
    return b;
}

void write_sounddef(files::FileSystem& fs, const std::map<int, Def>& defs) {
    std::string t = ";Priority,Volume,Min Distance,Max Distance\r\n[SoundEffectRunTimeBindingData]\r\n";
    for (int n = 0; n < audio::kSoundDefCount; ++n) {
        const auto it = defs.find(n);
        const Def d = it == defs.end() ? Def{} : it->second;
        t += "File" + std::to_string(n) + "=" + std::to_string(d.priority) + "," + std::to_string(d.volume) + "," +
             std::to_string(d.min_distance) + "," + std::to_string(d.max_distance) + "," +
             std::to_string(d.max_instances) + "   ;TEST" + std::to_string(n) + "\r\n";
    }
    REQUIRE(fs.write_text(audio::kSoundDefPath, t));
}

void write_effect(files::FileSystem& fs, int id, int frames, int16_t value = 1000) {
    REQUIRE(fs.write_all(audio::effect_def(id)->path, pcm_wav(frames, value)));
}

void write_music(files::FileSystem& fs, int track, int frames, int16_t value = 2000) {
    REQUIRE(fs.write_all(audio::music_def(track)->path, pcm_wav(frames, value, 44100, 2)));
}

// skip-te Effekt-ID mit genau diesem Modus.
int find_effect(uint32_t mode, int skip = 0) {
    for (int id = 0; id < audio::kEffectCount; ++id) {
        if (audio::effect_def(id)->mode != mode) continue;
        if (skip-- == 0) return id;
    }
    return -1;
}

// frames Frames stereo über den Mischer rendern; größter Betrag eines Samples.
int render(audio::SoundSystem& snd, int frames) {
    std::vector<int16_t> buf(static_cast<size_t>(frames) * 2);
    snd.mixer().render(buf.data(), frames);
    int peak = 0;
    for (const int16_t s : buf) peak = std::max(peak, std::abs(static_cast<int>(s)));
    return peak;
}

}  // namespace

TEST("audio: SoundSystem ohne sounddef.txt scheitert") {
    const files::FileSystem fs(test::temp_dir("audio_snd_nodef"));
    audio::SoundSystem snd;
    CHECK(!snd.init(fs, audio::SoundConfig{}, 44100, 2).ok());
    CHECK(!snd.ready());
    CHECK_EQ(snd.play(0), audio::kNoChannel);
    CHECK(!snd.music_play(audio::kMainMenuMusic));
    CHECK_EQ(snd.load_effects(audio::kFrontEndLoadMask), 0);
}

TEST("audio: SoundSystem Höchstzahl je Effekt") {
    files::FileSystem fs(test::temp_dir("audio_snd_max"));
    const int id = find_effect(audio::kModeFlat);
    REQUIRE(id >= 0);
    Def d;
    d.max_instances = 2;
    write_sounddef(fs, {{id, d}});
    write_effect(fs, id, 4000);
    audio::SoundSystem snd;
    REQUIRE(snd.init(fs, audio::SoundConfig{}, 44100, 2).ok());
    const audio::Channel a = snd.play(id);
    const audio::Channel b = snd.play(id);
    CHECK(a != audio::kNoChannel);
    CHECK(b != audio::kNoChannel);
    CHECK(a != b);
    CHECK_EQ(snd.play(id), audio::kNoChannel);  // Zähler 0x5b92b0 hat Spalte 5 erreicht
    CHECK_EQ(snd.active_voices(), 2);
    snd.stop(a);
    CHECK_EQ(snd.active_voices(), 1);
    const audio::Channel c = snd.play(id);
    CHECK(c != audio::kNoChannel);
    snd.stop(a);  // alter Griff (ABWEICHUNG: Generation muss passen) stoppt nichts
    CHECK_EQ(snd.active_voices(), 2);
    CHECK_EQ(snd.play(id), audio::kNoChannel);
    snd.stop_all();
    CHECK_EQ(snd.active_voices(), 0);
    CHECK(snd.play(id) != audio::kNoChannel);
}

TEST("audio: SoundSystem Zähler sinkt nach dem Ende") {
    files::FileSystem fs(test::temp_dir("audio_snd_end"));
    const int id = find_effect(audio::kModeFlat);
    Def d;
    d.max_instances = 1;
    write_sounddef(fs, {{id, d}});
    write_effect(fs, id, 100);
    audio::SoundSystem snd;
    REQUIRE(snd.init(fs, audio::SoundConfig{}, 44100, 2).ok());
    CHECK(snd.play(id) != audio::kNoChannel);
    CHECK_EQ(snd.play(id), audio::kNoChannel);
    render(snd, 2048);  // Sample (100 Frames) läuft aus
    snd.update();       // ABWEICHUNG: gibt den Eintrag in jedem Tick frei, auch im Front End
    CHECK_EQ(snd.active_voices(), 0);
    CHECK(snd.play(id) != audio::kNoChannel);
}

TEST("audio: SoundSystem Priorität nur bei positionierten Effekten") {
    files::FileSystem fs(test::temp_dir("audio_snd_prio"));
    const int p = find_effect(audio::kModePositional);                     // 200, belegt alle 56 Kanäle
    const int q = find_effect(audio::kModePositional, 1);                  // 50, ohne Schleife
    const int l = find_effect(audio::kModePositional | audio::kModeLoop);  // 50, Schleife -> 230
    const int f = find_effect(audio::kModeFlat);                           // 250, aber 2D -> FMOD-Vorgabe
    REQUIRE(p >= 0 && q >= 0 && l >= 0 && f >= 0);
    const std::set<std::string_view> paths = {audio::effect_def(p)->path, audio::effect_def(q)->path,
                                              audio::effect_def(l)->path, audio::effect_def(f)->path};
    REQUIRE(paths.size() == 4u);
    Def dp;
    dp.max_instances = audio::kVoices;
    Def low;
    low.priority = 50;
    Def high;
    high.priority = 250;
    write_sounddef(fs, {{p, dp}, {q, low}, {l, low}, {f, high}});
    for (const int id : {p, q, l, f}) write_effect(fs, id, 44100);
    audio::SoundSystem snd;
    REQUIRE(snd.init(fs, audio::SoundConfig{}, 44100, 2).ok());

    std::set<int> indices;
    for (int i = 0; i < audio::kVoices; ++i) {
        const audio::Channel c = snd.play_at(p, vec3{static_cast<float>(i), 0.0f, 0.0f});
        REQUIRE(c != audio::kNoChannel);
        indices.insert(audio::voice_index(c));
    }
    CHECK_EQ(indices.size(), static_cast<size_t>(audio::kVoices));
    CHECK_EQ(snd.play(p), audio::kNoChannel);  // Höchstzahl 56 erreicht
    CHECK_EQ(snd.play(q), audio::kNoChannel);  // 50 raubt keine 200
    CHECK_EQ(snd.play(f), audio::kNoChannel);  // ORIGINAL: Spalte 1 (250) wirkt ohne kModePositional nicht
    CHECK(snd.play(l) != audio::kNoChannel);   // Schleife: 230 raubt eine 200
    // Der geraubte Eintrag gab seinen Zähler frei (sample_stop_4f4c70 aus 0x4f4910): p spielt wieder.
    CHECK(snd.play(p) != audio::kNoChannel);
    CHECK_EQ(snd.active_voices(), audio::kVoices);
}

TEST("audio: SoundSystem Lautstärken klemmen und liefern den alten Wert") {
    files::FileSystem fs(test::temp_dir("audio_snd_vol"));
    write_sounddef(fs, {});
    audio::SoundSystem snd;
    audio::SoundConfig cfg;
    cfg.sfx = 1.5f;  // 0x4f3ab0 übernimmt die Option ungeklemmt
    REQUIRE(snd.init(fs, cfg, 44100, 2).ok());
    CHECK_NEAR(snd.mixer().bus_volume(audio::Bus::Sfx), 1.0, 1e-6);
    CHECK_NEAR(snd.mixer().bus_volume(audio::Bus::Music), 0.3, 1e-6);
    CHECK_NEAR(snd.mixer().bus_volume(audio::Bus::Dialogue), 0.8, 1e-6);
    CHECK_NEAR(snd.set_sfx(0.5f), 1.5, 1e-6);
    CHECK_NEAR(snd.set_sfx(2.0f), 0.5, 1e-6);
    CHECK_NEAR(snd.set_sfx(std::numeric_limits<float>::quiet_NaN()), 1.0, 1e-6);
    CHECK_NEAR(snd.mixer().bus_volume(audio::Bus::Sfx), 0.0, 1e-6);  // NaN wird 0
    CHECK_NEAR(snd.set_sfx(0.25f), 0.0, 1e-6);
    CHECK_NEAR(snd.mixer().bus_volume(audio::Bus::Sfx), 0.25, 1e-6);
    CHECK_NEAR(snd.set_music(0.7f), 0.3, 1e-6);
    CHECK_NEAR(snd.set_music(-1.0f), 0.7, 1e-6);
    CHECK_NEAR(snd.mixer().bus_volume(audio::Bus::Music), 0.0, 1e-6);
    CHECK_NEAR(snd.set_dialogue(1.5f), 0.8, 1e-6);
    CHECK_NEAR(snd.mixer().bus_volume(audio::Bus::Dialogue), 1.0, 1e-6);
    CHECK_NEAR(snd.set_dialogue(0.5f), 1.0, 1e-6);
}

TEST("audio: SoundSystem Master nur über die Blende") {
    files::FileSystem fs(test::temp_dir("audio_snd_master"));
    write_sounddef(fs, {});
    audio::SoundSystem snd;
    audio::SoundConfig cfg;
    cfg.master = 0.5f;
    REQUIRE(snd.init(fs, cfg, 44100, 2).ok());
    CHECK_NEAR(snd.mixer().master(), 1.0, 1e-6);  // ORIGINAL: 0x4f3ab0 setzt die Master-Lautstärke nicht
    snd.set_master_fade(1.0f);
    CHECK_NEAR(snd.mixer().master(), 0.5, 1e-6);
    snd.set_master_fade(0.5f);
    CHECK_NEAR(snd.mixer().master(), 0.25, 1e-6);
    snd.set_master_fade(3.0f);
    CHECK_NEAR(snd.mixer().master(), 0.5, 1e-6);
    snd.set_master_fade(std::numeric_limits<float>::quiet_NaN());
    CHECK_NEAR(snd.mixer().master(), 0.0, 1e-6);
}

TEST("audio: SoundSystem music_play schließt nur seinen Platz") {
    files::FileSystem fs(test::temp_dir("audio_snd_music"));
    write_sounddef(fs, {});
    write_music(fs, 6, 2000);
    write_music(fs, 2, 2000);
    audio::SoundSystem snd;
    REQUIRE(snd.init(fs, audio::SoundConfig{}, 44100, 2).ok());
    CHECK(snd.music_play(6));
    CHECK(snd.music_play(2));
    CHECK(snd.music_active(6));
    CHECK(snd.music_active(2));
    CHECK_EQ(snd.active_voices(), 2);
    CHECK(snd.music_play(6));  // schließt nur Platz 6 (0x4f5260 ruft 0x4f51e0(6))
    CHECK(snd.music_active(2));
    CHECK(snd.music_active(6));
    CHECK_EQ(snd.active_voices(), 2);
    snd.music_stop(6);
    CHECK(!snd.music_active(6));
    CHECK(snd.music_active(2));
    CHECK_EQ(snd.music_frames(6), uint64_t{0});
    snd.music_stop_all();
    CHECK(!snd.music_active(2));
    CHECK_EQ(snd.active_voices(), 0);
    CHECK(!snd.music_play(7));   // Datei fehlt
    CHECK(!snd.music_play(30));  // leerer Eintrag, kein Stromplatz
    CHECK(!snd.music_play(-1));
    CHECK(!snd.music_active(30));
}

TEST("audio: SoundSystem stop_all lässt die Musik laufen") {
    files::FileSystem fs(test::temp_dir("audio_snd_stopall"));
    const int id = find_effect(audio::kModeFlat);
    write_sounddef(fs, {});
    write_effect(fs, id, 4000);
    write_music(fs, 6, 4000);
    audio::SoundSystem snd;
    REQUIRE(snd.init(fs, audio::SoundConfig{}, 44100, 2).ok());
    REQUIRE(snd.music_play(6));
    CHECK(snd.play(id) != audio::kNoChannel);
    CHECK_EQ(snd.active_voices(), 2);
    snd.stop_all();  // ORIGINAL: sample_stop_all_4f4d60 kennt nur die 56 Effektkanäle
    CHECK(snd.music_active(6));
    CHECK_EQ(snd.active_voices(), 1);
}

TEST("audio: SoundSystem Musik mit und ohne Schleife") {
    files::FileSystem fs(test::temp_dir("audio_snd_loop"));
    write_sounddef(fs, {});
    write_music(fs, 0, 1000);  // DropshipSequence: einmal
    write_music(fs, 6, 1000);  // Genric theme: Schleife
    audio::SoundSystem snd;
    REQUIRE(snd.init(fs, audio::SoundConfig{}, 44100, 2).ok());
    REQUIRE(snd.music_play(0));
    REQUIRE(snd.music_play(6));
    CHECK(render(snd, 4096) > 0);
    snd.update();
    CHECK(!snd.music_active(0));
    CHECK_EQ(snd.music_frames(0), uint64_t{1000});
    CHECK(snd.music_active(6));
    CHECK(snd.music_frames(6) >= uint64_t{4096});
    CHECK_EQ(snd.active_voices(), 1);
}

TEST("audio: SoundSystem Sprachfassung zuerst") {
    files::FileSystem fs(test::temp_dir("audio_snd_lang"));
    const int id = find_effect(audio::kModeFlat);
    const int only_ger = find_effect(audio::kModeFlat, 1);
    REQUIRE(audio::effect_def(id)->path != audio::effect_def(only_ger)->path);
    write_sounddef(fs, {});
    write_effect(fs, id, 4000, 1000);
    REQUIRE(fs.write_all(audio::localized_sound_path(audio::effect_def(id)->path, "ger"), pcm_wav(4000, 3000)));
    REQUIRE(fs.write_all(audio::localized_sound_path(audio::effect_def(only_ger)->path, "ger"), pcm_wav(4000, 500)));
    {
        audio::SoundSystem snd;
        audio::SoundConfig cfg;
        cfg.language_ext = "ger";
        REQUIRE(snd.init(fs, cfg, 44100, 2).ok());
        REQUIRE(snd.play(id) != audio::kNoChannel);
        const int peak = render(snd, 256);
        CHECK(peak > 2900 && peak < 3100);
        CHECK(snd.load_effect(only_ger));
    }
    {
        audio::SoundSystem snd;
        REQUIRE(snd.init(fs, audio::SoundConfig{}, 44100, 2).ok());  // eng: nie die Sprachfassung
        REQUIRE(snd.play(id) != audio::kNoChannel);
        const int peak = render(snd, 256);
        CHECK(peak > 900 && peak < 1100);
        CHECK(!snd.load_effect(only_ger));
    }
}

TEST("audio: SoundSystem lädt und gibt nach Maske frei") {
    files::FileSystem fs(test::temp_dir("audio_snd_mask"));
    write_sounddef(fs, {});
    std::vector<int> ids;
    for (int id = 0; id < audio::kEffectCount; ++id) {
        if (!(audio::effect_def(id)->load_mask & audio::kFrontEndLoadMask)) continue;
        ids.push_back(id);
        write_effect(fs, id, 44100);
    }
    REQUIRE(ids.size() == 12u);
    audio::SoundSystem snd;
    REQUIRE(snd.init(fs, audio::SoundConfig{}, 44100, 2).ok());
    CHECK_EQ(snd.load_effects(audio::kFrontEndLoadMask), 12);
    CHECK(snd.play(ids[0]) != audio::kNoChannel);
    CHECK(snd.play(ids[1]) != audio::kNoChannel);
    CHECK_EQ(snd.active_voices(), 2);
    // Annahme: FSOUND_Sample_Free stoppt Kanäle des Samples.
    snd.free_effects(audio::kFrontEndLoadMask);
    CHECK_EQ(snd.active_voices(), 0);
    CHECK(!snd.load_effect(-1));
    CHECK(!snd.load_effect(audio::kEffectCount));
    CHECK_EQ(snd.play(audio::kEffectCount), audio::kNoChannel);
    snd.shutdown();
    CHECK(!snd.ready());
    CHECK_EQ(snd.play(ids[0]), audio::kNoChannel);
}

TEST("audio: SoundSystem mit sounddef.txt der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    if (!fs.exists(audio::kSoundDefPath)) SKIP("keine Installation mit Ton");
    audio::SoundSystem snd;
    Diagnostics diag;
    REQUIRE(snd.init(fs, audio::SoundConfig{}, 44100, 2, &diag).ok());
    CHECK(diag.empty());
    CHECK_EQ(snd.load_effects(audio::kFrontEndLoadMask), 12);
    // Hauptmenü 0x529c00: Nachrichten 0x821 und 0x81f spielen 0x37 bzw. 0x38 über 0x4f4870.
    CHECK(snd.play(0x37) != audio::kNoChannel);
    CHECK(snd.play(0x38) != audio::kNoChannel);
    CHECK(render(snd, 4096) > 0);
    snd.update();
    snd.free_effects(audio::kFrontEndLoadMask);
    CHECK_EQ(snd.active_voices(), 0);
}

TEST("audio: Hauptmenümusik eine Sekunde über Mixer::render") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    if (!fs.exists(audio::kSoundDefPath)) SKIP("keine Installation mit Ton");
    audio::SoundSystem snd;
    REQUIRE(snd.init(fs, audio::SoundConfig{}, 44100, 2).ok());
    REQUIRE(snd.music_play(audio::kMainMenuMusic));
    std::vector<int16_t> buf(1024 * 2);
    int64_t nonzero = 0;
    for (int done = 0; done < 44100; done += 1024) {
        snd.mixer().render(buf.data(), 1024);
        for (const int16_t s : buf) nonzero += s != 0 ? 1 : 0;
        snd.update();
    }
    CHECK(nonzero > 44100);  // gut die Hälfte der 88200 Samples (stereo) einer Sekunde
    CHECK(snd.music_active(audio::kMainMenuMusic));
    CHECK(snd.music_frames(audio::kMainMenuMusic) >= uint64_t{44100});
}
