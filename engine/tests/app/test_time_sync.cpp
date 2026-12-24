// Pflichttests der einen Zeitquelle (Karte 3472, Handbuch 28, Entscheidung 13.76): Ton und Bild stehen an derselben
// Stelle nach dem Überspringen, nach dem Laden, nach einem Szenenwechsel, im Spieltakt über 10 Minuten und im
// Zeitraffer. Ohne Spieldateien, ohne Fenster und ohne Tongerät: die Schleife ohne Fenster (app::TickRunner) mit dem
// Ton des Einsatzes und der Filmausgabe über das echte Tonsystem, selbst erzeugte Töne und ein Ton-Doppel, das wie ein
// Gerät in echter Zeit spielt und blockweise vorausmischt.
//
// "Bild" ist beim Sprechkopf der Zustand von audio::Voice (daraus zeichnet das HUD), beim Film die Filmzeit des Debug-
// Befehls "movie". Die hörbare Stelle von Sprache und Filmton steht im gemischten Signal selbst: die Töne sind Rampen,
// der Sample-Wert ist die Nummer des Frames (Lautstärken 1). Die Musik zählt der Strom (SoundSystem::music_frames).
#include "test.h"

#include "app/mission_audio.h"
#include "app/movie_output.h"
#include "app/tick_runner.h"
#include "audio/sound_def.h"
#include "audio/sound_system.h"
#include "audio/sound_tables.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "video/video_table.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

using namespace restta;

namespace {

constexpr double kTick = 1.0 / 30.0;
constexpr int kDeviceRate = 44100;
constexpr int kDeviceBlock = 1024;  // das Doppel mischt höchstens einen Block voraus (23,2 ms)
constexpr int kRampRate = 8000;     // Sprache und Filmton: Rampe passt bis 4 s in int16
constexpr int kMusicRate = 22050;
// Der Mischer liest aus einem Strom bis zu 1026 Frames der Quelle voraus (audio/mixer.cpp kStreamChunk + 2).
constexpr int kStreamReadAhead = 1026;

// Zulässiger Abstand von der Zeitquelle (Karte 3472: höchstens ein Tick plus Puffer): ein Tick plus Puffer des Geräts
// (und beim gezählten Strom der Vorlauf).
constexpr double kHeardTolerance = kTick + static_cast<double>(kDeviceBlock) / kDeviceRate;
constexpr double kMusicTolerance = kHeardTolerance + static_cast<double>(kStreamReadAhead) / kMusicRate;

// Dateien

struct Bytes {
    std::vector<uint8_t> b;
    void u16(uint32_t v) {
        b.push_back(static_cast<uint8_t>(v));
        b.push_back(static_cast<uint8_t>(v >> 8));
    }
    void u32(uint32_t v) {
        u16(v & 0xffff);
        u16(v >> 16);
    }
    void tag(std::string_view t) { b.insert(b.end(), t.begin(), t.end()); }
    // Chunk beginnen; end() trägt die Länge ein.
    size_t begin(std::string_view id) {
        tag(id);
        u32(0);
        return b.size();
    }
    void end(size_t data) {
        const uint32_t size = static_cast<uint32_t>(b.size() - data);
        for (int i = 0; i < 4; ++i) b[data - 4 + static_cast<size_t>(i)] = static_cast<uint8_t>(size >> (8 * i));
        if (size & 1) b.push_back(0);
    }
};

enum class Signal : uint8_t { Ramp, Silence };

// WAV mono 16 Bit: Rampe (Wert = Frame) oder Stille.
std::vector<uint8_t> wav(int frames, int rate, Signal signal) {
    Bytes w;
    const size_t riff = w.begin("RIFF");
    w.tag("WAVE");
    const size_t fmt = w.begin("fmt ");
    w.u16(1);
    w.u16(1);
    w.u32(static_cast<uint32_t>(rate));
    w.u32(static_cast<uint32_t>(rate * 2));
    w.u16(2);
    w.u16(16);
    w.end(fmt);
    const size_t data = w.begin("data");
    for (int i = 0; i < frames; ++i) w.u16(signal == Signal::Ramp ? static_cast<uint32_t>(i) : 0u);
    w.end(data);
    w.end(riff);
    return w.b;
}

constexpr uint32_t kFps = 25;  // Bilder je Sekunde der Probefilme
constexpr uint32_t kPerFrame = kRampRate / kFps;

enum class StreamKind : uint8_t { Video, Audio };

// Strom des Films: Kopf (strh) und Format (strf).
void write_avi_stream(Bytes& a, StreamKind kind, uint32_t frames) {
    const bool video = kind == StreamKind::Video;
    const size_t strl = a.begin("LIST");
    a.tag("strl");
    const size_t strh = a.begin("strh");
    a.tag(video ? "vids" : "auds");
    if (video)
        a.tag("IV50");
    else
        a.u32(0);
    a.u32(0);
    a.u32(0);
    const uint32_t scale = video ? 1u : 2u;
    const uint32_t rate = video ? kFps : kRampRate * 2u;
    const uint32_t length = video ? frames : frames * kPerFrame;
    for (const uint32_t v : {0u, scale, rate, 0u, length, 4096u, 0u, video ? 0u : 2u, 0u, 0u}) a.u32(v);
    a.end(strh);
    const size_t strf = a.begin("strf");
    if (video) {
        a.u32(40);
        a.u32(16);
        a.u32(16);
        a.u16(1);
        a.u16(24);
        a.tag("IV50");
        for (int i = 0; i < 5; ++i) a.u32(0);
    } else {
        a.u16(1);
        a.u16(1);
        a.u32(kRampRate);
        a.u32(kRampRate * 2);
        a.u16(2);
        a.u16(16);
    }
    a.end(strf);
    a.end(strl);
}

// Die Daten (movi) mit je einem Ton- und einem leeren Bildchunk je Bild und der Index dazu (idx1).
void write_avi_frames(Bytes& a, uint32_t frames) {
    Bytes index;
    const size_t movi = a.begin("LIST");
    a.tag("movi");
    for (uint32_t f = 0; f < frames; ++f) {
        auto entry = [&](std::string_view id, uint32_t size) {
            index.tag(id);
            index.u32(0x10);
            index.u32(static_cast<uint32_t>(a.b.size() - movi));
            index.u32(size);
        };
        entry("01wb", kPerFrame * 2);
        const size_t sound = a.begin("01wb");
        for (uint32_t i = 0; i < kPerFrame; ++i) a.u16(f * kPerFrame + i);
        a.end(sound);
        entry("00dc", 0);
        a.end(a.begin("00dc"));
    }
    a.end(movi);
    const size_t idx = a.begin("idx1");
    a.b.insert(a.b.end(), index.b.begin(), index.b.end());
    a.end(idx);
}

// Kleine AVI wie die Filme der Installation, soweit video::MoviePlayer sie braucht: Videostrom IV50 mit 25 Bildern je
// Sekunde (leere Chunks), Tonstrom PCM mono mit Rampe.
std::vector<uint8_t> avi(int seconds) {
    const uint32_t frames = kFps * static_cast<uint32_t>(seconds);
    Bytes a;
    const size_t riff = a.begin("RIFF");
    a.tag("AVI ");
    const size_t hdrl = a.begin("LIST");
    a.tag("hdrl");
    const size_t avih = a.begin("avih");
    for (const uint32_t v : {40000u, 0u, 0u, 0x10u, frames, 0u, 2u, 4096u, 16u, 16u, 0u, 0u, 0u, 0u}) a.u32(v);
    a.end(avih);
    write_avi_stream(a, StreamKind::Video, frames);
    write_avi_stream(a, StreamKind::Audio, frames);
    a.end(hdrl);
    write_avi_frames(a, frames);
    a.end(riff);
    return a.b;
}

int looping_track() {
    for (int i = 0; i < audio::kMusicSlots; ++i)
        if (!audio::music_def(i)->empty() && (audio::music_def(i)->mode & audio::kModeLoop)) return i;
    return -1;
}

// Dialog mit zwei Zeilen (Effekte 65 und 66), ohne Abschlusseintrag: Zeile 1 dauert 3 s, Zeile 2 2 s.
constexpr mission::DialogueDef kTwoLines{14, 65, 908, 14, 66, 908};

// Ton-Doppel

class FakeDevice {
public:
    explicit FakeDevice(audio::Mixer& mixer) : mixer_(mixer), block_(kDeviceBlock * 2), left_(kRing) {}

    // seconds echte Zeit vergehen: das Gerät spielt weiter und mischt blockweise nach.
    void play(double seconds) {
        played_ += seconds * kDeviceRate;
        while (static_cast<double>(rendered_) < played_) {
            mixer_.render(block_.data(), kDeviceBlock);
            for (int i = 0; i < kDeviceBlock; ++i)
                left_[(rendered_ + static_cast<uint64_t>(i)) % kRing] = block_[static_cast<size_t>(2 * i)];
            rendered_ += kDeviceBlock;
        }
    }
    // Linker Kanal an der gerade hörbaren Stelle.
    int heard() const {
        const uint64_t at = static_cast<uint64_t>(played_);
        return at == 0 ? 0 : left_[(at - 1) % kRing];
    }
    double heard_ramp_seconds() const { return static_cast<double>(heard()) / kRampRate; }

private:
    static constexpr uint64_t kRing = 8 * kDeviceBlock;
    audio::Mixer& mixer_;
    std::vector<int16_t> block_;
    std::vector<int16_t> left_;
    double played_ = 0.0;
    uint64_t rendered_ = 0;
};

// Aufbau

struct Finished {
    uint64_t tick = 0;
    int number = 0;
};

struct Rig {
    explicit Rig(const char* name) : fs(test::temp_dir(name)) {
        std::string def = "[SoundEffectRunTimeBindingData]\r\n";
        for (int n = 0; n < audio::kSoundDefCount; ++n)
            def += "File" + std::to_string(n) + "=200,255,1,0,10000   ;T\r\n";
        REQUIRE(fs.write_text(audio::kSoundDefPath, def));
        REQUIRE(fs.write_all(audio::effect_def(65)->path, wav(3 * kRampRate, kRampRate, Signal::Ramp)));
        REQUIRE(fs.write_all(audio::effect_def(66)->path, wav(2 * kRampRate, kRampRate, Signal::Ramp)));
        track = looping_track();
        REQUIRE(track >= 0);
        REQUIRE(fs.write_all(audio::music_def(track)->path, wav(5 * kMusicRate, kMusicRate, Signal::Silence)));
        for (const std::string_view path : video::intro_movies()) REQUIRE(fs.write_all(path, avi(3)));

        audio::SoundConfig config;
        config.dialogue = 1.0f;
        config.music = 0.0f;  // stumm, aber gelesen: so steht nur die Rampe im Signal
        REQUIRE(sound.init(fs, config, {kDeviceRate, 2}).ok());

        // Reihenfolge wie in der Engine: Film in der Eingabe-Phase (Front End), Skript in D, Ton in E.
        runner.add_phase(app::Phase::Input, [this](const FrameTime&) {
            if (movie && movie->playing()) (void)movie->tick(static_cast<float>(kTick));
        });
        runner.add_phase(app::Phase::WorldD, [this](const FrameTime&) { events.begin_tick(runner.time().tick()); });
        runner.add_phase(app::Phase::WorldE, [this](const FrameTime&) {
            if (mission) mission->tick();
            events.read(cursor, [this](const game::GameEvent& e) {
                if (e.kind == game::EventKind::DialogueFinished) finished.push_back({runner.time().tick(), e.a});
            });
            sound.update();
        });
        runner.start(0.0);
    }

    void make_mission() {
        app::MissionAudioConfig c;
        c.time = &runner.time();
        mission = std::make_unique<app::MissionAudio>(sound, events, fs, c);
        mission->begin();
    }
    void make_movie() {
        movie = std::make_unique<app::EngineMovieOutput>(fs, nullptr, &sound);
        movie->set_time_source(&runner.time());
    }

    // Ein Durchlauf von 1/30 s echter Zeit: das Gerät spielt, dann laufen die fälligen Ticks.
    void pass(int count = 1) {
        for (int i = 0; i < count; ++i) {
            device.play(kTick);
            wall += kTick;
            runner.run_due_ticks(wall);
        }
    }

    uint64_t now() const { return runner.time().tick(); }
    double music_stream_seconds() const { return static_cast<double>(sound.music_frames(track)) / kMusicRate; }

    files::FileSystem fs;
    TaskKernel kernel;
    FrameTimers frame_timers;
    MsTimers ms_timers;
    FrameClock clock{0.0};
    app::TickRunner runner{kernel, frame_timers, ms_timers, clock};
    audio::SoundSystem sound;
    FakeDevice device{sound.mixer()};
    game::EventQueue events;
    std::unique_ptr<app::MissionAudio> mission;
    std::unique_ptr<app::EngineMovieOutput> movie;
    std::vector<Finished> finished;
    uint64_t cursor = 0;
    double wall = 0.0;
    int track = -1;
    int speech_checks = 0;  // wie oft die gehörte Sprache verglichen wurde (die Tests prüfen, dass es geschah)
};

// Filmzeit ("Bild") aus dem Debug-Befehl movie.
double picture_seconds(const debug::Registry& registry) {
    const debug::Handler* h = registry.find("movie");
    if (!h) return -1.0;
    debug::Output out;
    (void)(*h)(debug::Args{}, out);
    for (const std::string& line : out.lines())
        if (line.rfind("zeit: ", 0) == 0) return std::atof(line.c_str() + 6);
    return -1.0;
}

// Musik und, wenn eine Zeile hörbar ist, Sprache und Kopf an der Stelle der Zeitquelle.
void check_mission_in_sync(Rig& r, int line) {
    auto differ = [&](const char* what, double is, double want, double tolerance) {
        if (std::fabs(is - want) > tolerance + 1e-9)
            test::fail(__FILE__, line,
                       std::string(what) + " bei " + std::to_string(is) + " s, Zeitquelle " + std::to_string(want) +
                           " s, Tick " + std::to_string(r.now()));
    };
    const std::optional<double> music = r.mission->music_seconds();
    if (!music)
        test::fail(__FILE__, line, "keine Musik");
    else
        differ("Musik", r.music_stream_seconds(), *music, kMusicTolerance);
    const std::optional<double> speech = r.mission->speech_seconds();
    const audio::Voice& v = r.mission->voice();
    // Nach dem Ende des Samples blendet nur noch der Kopf aus, dann ist nichts zu hören.
    if (!speech || v.speech_ticks_left() <= 0) return;
    const double length = v.line_index() == 0 ? 3.0 : 2.0;
    // Bild: der Kopf zählt den Starttick eines Ablaufs mit (audio/voice.h), darum ein Tick Spiel.
    differ("Kopf", length - static_cast<double>(v.speech_ticks_left()) * kTick, *speech, kTick);
    if (*speech < kHeardTolerance || *speech > length - kHeardTolerance) return;  // Ränder des Samples
    differ("Sprache", r.device.heard_ramp_seconds(), *speech, kHeardTolerance);
    ++r.speech_checks;
}

// Vergleichslauf ohne jeden Sprung: wann der Dialog endet, wenn er im selben Tick beginnt.
uint64_t reference_dialogue_ticks() {
    Rig r("app_timesync_ref");
    r.make_mission();
    r.pass(3);
    const uint64_t start = r.now();
    r.mission->play_dialogue(1, "Ref", kTwoLines);
    for (int i = 0; i < 400 && r.finished.empty(); ++i) r.pass();
    REQUIRE(r.finished.size() == 1u);
    return r.finished[0].tick - start;
}

}  // namespace

TEST("app: Zeitquelle (a) Ton und Bild synchron nach dem Überspringen") {
    const uint64_t length = reference_dialogue_ticks();
    debug::Registry registry;
    Rig r("app_timesync_skip");

    // Film überspringen: der nächste beginnt bei 0, Ton und Bild (Fehlerbild: Ton startet bei der alten Stelle).
    debug::set_active(&registry);
    r.make_movie();
    debug::set_active(nullptr);
    const auto movies = video::intro_movies();
    r.pass(3);
    REQUIRE(r.movie->start(movies[0]));
    uint64_t start = r.now();
    r.pass(40);
    CHECK_NEAR(picture_seconds(registry), r.runner.time().seconds_since(start), kHeardTolerance);
    CHECK_NEAR(r.device.heard_ramp_seconds(), r.runner.time().seconds_since(start), kHeardTolerance);
    CHECK(r.device.heard() > 0);
    const uint64_t jumps = r.runner.time().jumps();
    r.movie->stop();  // Abbruch wie MovieScreen bei Escape, Leertaste oder Klick
    CHECK_EQ(r.runner.time().jumps(), jumps + 1);
    CHECK(r.runner.time_lines().at(5).rfind("letzter_sprung: Überspringen", 0) == 0);
    REQUIRE(r.movie->start(movies[1]));
    start = r.now();
    for (int i = 0; i < 60; ++i) {
        r.pass();
        CHECK_NEAR(picture_seconds(registry), r.runner.time().seconds_since(start), kHeardTolerance);
        CHECK_NEAR(r.device.heard_ramp_seconds(), r.runner.time().seconds_since(start), kHeardTolerance);
    }
    r.movie->stop();
    r.movie.reset();

    // Im Einsatz 2,5 s überspringen: der Kopf steht danach, wo er ohne Sprung zur selben Zeit stünde; die alte Zeile
    // spielt nicht verspätet weiter, die Musik zählt neu.
    r.make_mission();
    REQUIRE(r.mission->play_music(r.track));
    r.pass(3);
    start = r.now();
    r.mission->play_dialogue(1, "Sprung", kTwoLines);
    r.pass(30);
    CHECK_EQ(r.mission->voice().line_index(), 0);
    check_mission_in_sync(r, __LINE__);
    r.runner.time().jump(r.now() + 75, JumpReason::Skip);
    CHECK_EQ(r.mission->voice().line_index(), 1);
    CHECK(!r.mission->speech_seconds().has_value());
    CHECK(r.mission->music_seconds().value_or(-1.0) == 0.0);
    CHECK(r.sound.music_active(r.track));
    CHECK_EQ(r.sound.active_voices(), 1);  // nur die Musik: keine Zeile, die hinterherläuft
    for (int i = 0; i < 100 && r.finished.empty(); ++i) {
        r.pass();
        check_mission_in_sync(r, __LINE__);
        if (i > 1) CHECK_EQ(r.device.heard(), 0);  // Rest der Zeile bleibt stumm
    }
    REQUIRE(r.finished.size() == 1u);
    CHECK_EQ(r.finished[0].tick - start, length);
}

TEST("app: Zeitquelle (b) Ton und Bild synchron nach dem Laden") {
    Rig r("app_timesync_load");
    r.make_mission();
    REQUIRE(r.mission->play_music(r.track));
    r.mission->play_dialogue(1, "Alt", kTwoLines);
    r.pass(45);
    check_mission_in_sync(r, __LINE__);
    CHECK(r.music_stream_seconds() > 1.0);

    // Laden eines älteren Stands: der Zähler geht zurück.
    r.runner.time().jump(10, JumpReason::Load);
    CHECK_EQ(r.now(), 10u);
    CHECK(!r.mission->voice().active());
    CHECK_EQ(r.mission->voice().interrupted_count(), 1u);
    CHECK(r.sound.music_active(r.track));  // was laufen soll, läuft wieder
    CHECK_EQ(r.sound.active_voices(), 1);
    CHECK(r.mission->music_seconds().value_or(-1.0) == 0.0);
    CHECK(r.music_stream_seconds() == 0.0);
    for (int i = 0; i < 30; ++i) {
        r.pass();
        check_mission_in_sync(r, __LINE__);
    }
    CHECK(r.finished.empty());  // der alte Dialog meldet kein Ende

    r.mission->play_dialogue(2, "Neu", kTwoLines);
    for (int i = 0; i < 200; ++i) {
        r.pass();
        check_mission_in_sync(r, __LINE__);
    }
    REQUIRE(r.finished.size() == 1u);
    CHECK_EQ(r.finished[0].number, 2);
    CHECK(r.speech_checks > 130);  // beide Zeilen des neuen Dialogs (zusammen 5 s) Tick für Tick
}

TEST("app: Zeitquelle (c) Ton und Bild synchron nach dem Szenenwechsel") {
    const uint64_t length = reference_dialogue_ticks();
    Rig r("app_timesync_scene");
    r.make_movie();
    REQUIRE(r.movie->start(video::intro_movies()[0]));
    r.pass(20);
    r.movie->stop();
    r.movie.reset();

    // Einsatz: Create startet Musik und Dialog, danach lädt der Rest 0,8 s lang ohne einen Tick. Das Gerät spielt
    // weiter, die Zeitquelle steht: ohne Sprung liefe der Ton dem Bild um 0,8 s voraus.
    r.make_mission();
    REQUIRE(r.mission->play_music(r.track));
    r.mission->play_dialogue(7, "Create", kTwoLines);
    r.device.play(0.8);
    r.sound.update();
    CHECK(r.music_stream_seconds() > 0.7);
    r.runner.settle(r.wall);
    r.runner.time().jump(r.now(), JumpReason::SceneChange);
    const uint64_t start = r.now();
    CHECK(r.mission->voice().active());
    CHECK_EQ(r.mission->voice().line_index(), 0);
    CHECK(r.mission->speech_seconds().value_or(-1.0) == 0.0);
    CHECK(r.music_stream_seconds() == 0.0);
    CHECK_EQ(r.sound.active_voices(), 2);  // Musik und die neu begonnene Zeile
    for (int i = 0; i < 200; ++i) {
        r.pass();
        check_mission_in_sync(r, __LINE__);
    }
    REQUIRE(r.finished.size() == 1u);  // der Dialog aus Create geht nicht verloren
    CHECK_EQ(r.finished[0].number, 7);
    CHECK_EQ(r.finished[0].tick - start, length);

    // Zurück ins Front End und in den nächsten Einsatz: neue Instanz, wieder synchron.
    r.mission.reset();
    r.runner.time().jump(r.now(), JumpReason::SceneChange);
    CHECK_EQ(r.sound.active_voices(), 0);
    r.make_mission();
    REQUIRE(r.mission->play_music(r.track));
    r.mission->play_dialogue(8, "Zweiter", kTwoLines);
    for (int i = 0; i < 60; ++i) {
        r.pass();
        check_mission_in_sync(r, __LINE__);
    }
}

TEST("app: Zeitquelle (d) über 10 Minuten Spielzeit keine Drift") {
    Rig r("app_timesync_long");
    r.make_mission();
    REQUIRE(r.mission->play_music(r.track));
    const uint64_t start = r.now();
    int dialogues = 0;
    for (int i = 0; i < 18000; ++i) {  // 600 s
        if (i % 300 == 0) r.mission->play_dialogue(++dialogues, "Takt", kTwoLines);
        r.pass();
        if (i % 15 == 14) check_mission_in_sync(r, __LINE__);
    }
    CHECK_NEAR(static_cast<double>(r.now() - start), 18000.0, 1.0);
    CHECK_NEAR(r.runner.time().seconds_since(start), 600.0, kTick);
    CHECK_NEAR(r.music_stream_seconds(), *r.mission->music_seconds(), kMusicTolerance);
    CHECK_EQ(r.finished.size(), static_cast<size_t>(dialogues));
    CHECK(r.speech_checks > 8 * dialogues);  // je Dialog mehrere Vergleiche in beiden Zeilen
    CHECK_EQ(r.runner.time().jumps(), 0u);
    CHECK_EQ(r.runner.dropped_ticks(), 0u);
}

TEST("app: Zeitquelle (e) synchron nach dem Zeitraffer --speed 8 und 0") {
    const uint64_t length = reference_dialogue_ticks();
    for (const int factor : {8, 0}) {
        Rig r(factor == 8 ? "app_timesync_speed8" : "app_timesync_speed0");
        r.make_mission();
        REQUIRE(r.mission->play_music(r.track));
        r.pass(3);
        const uint64_t start = r.now();
        r.mission->play_dialogue(1, "Raffer", kTwoLines);
        r.pass(15);
        check_mission_in_sync(r, __LINE__);

        // Zeitraffer: die Logik läuft voraus, das Gerät spielt weiter in echter Zeit.
        r.runner.set_speed(factor);
        const uint64_t before = r.now();
        r.pass(factor == 8 ? 3 : 1);
        const uint64_t lapsed = r.now() - before;
        CHECK(lapsed >= (factor == 8 ? 24u : 64u));
        CHECK(*r.mission->music_seconds() - r.music_stream_seconds() > 0.4);
        CHECK(r.finished.empty());

        // Ende des Zeitraffers: ein Sprung, alle richten sich neu aus.
        const uint64_t jumps = r.runner.time().jumps();
        r.runner.set_speed(1);
        CHECK_EQ(r.runner.time().jumps(), jumps + 1);
        CHECK(r.mission->music_seconds().value_or(-1.0) == 0.0);
        CHECK(r.music_stream_seconds() == 0.0);
        CHECK(!r.mission->speech_seconds().has_value());
        CHECK_EQ(r.sound.active_voices(), 1);
        for (int i = 0; i < 200 && r.finished.empty(); ++i) {
            r.pass();
            check_mission_in_sync(r, __LINE__);
        }
        // Der Ablauf der Logik hängt nur an Ticks (13.41): der Dialog endet wie ohne Zeitraffer.
        REQUIRE(r.finished.size() == 1u);
        CHECK_EQ(r.finished[0].tick - start, length);
        // Der nächste Dialog ist wieder ganz zu hören.
        r.mission->play_dialogue(2, "Danach", kTwoLines);
        r.pass(45);
        CHECK(r.mission->speech_seconds().has_value());
        CHECK(r.device.heard() > 0);
        check_mission_in_sync(r, __LINE__);
    }
}

TEST("app: Zeitquelle Überspringen ohne Versatz mitten im Tick ändert den Ablauf der Logik nicht") {
    const uint64_t length = reference_dialogue_ticks();
    Rig r("app_timesync_midtick");
    // Wie ein Filmabbruch oder das Ende eines Zeitraffers aus der Eingabe-Phase: nach step(), vor der Ton-Phase.
    bool skip = false;
    r.runner.add_phase(app::Phase::Input, [&](const FrameTime&) {
        if (!skip) return;
        skip = false;
        r.runner.time().jump(r.now(), JumpReason::Skip);
    });
    r.make_mission();
    r.pass(3);
    const uint64_t start = r.now();
    r.mission->play_dialogue(1, "Mitten", kTwoLines);
    r.pass(20);
    skip = true;
    for (int i = 0; i < 400 && r.finished.empty(); ++i) r.pass();
    CHECK(!skip);
    REQUIRE(r.finished.size() == 1u);
    CHECK_EQ(r.finished[0].tick - start, length);
}

TEST("app: Zeitquelle steht die Welt, läuft die Sprache nicht davon") {
    const uint64_t length = reference_dialogue_ticks();
    Rig r("app_timesync_pause");
    r.make_mission();
    REQUIRE(r.mission->play_music(r.track));

    // Wie im Einsatz: Dialog beim Laden, Sprung Szenenwechsel, dann steht die Welt bis zum Ende der Einblende.
    r.mission->play_dialogue(1, "Laden", kTwoLines);
    r.runner.time().jump(r.now(), JumpReason::SceneChange);
    r.runner.set_world_paused(true);
    r.pass(30);
    r.runner.set_world_paused(false);
    const uint64_t resumed = r.now();  // der nächste Tick ist der erste mit Ton-Phase
    for (int i = 0; i < 200 && r.finished.empty(); ++i) {
        r.pass();
        check_mission_in_sync(r, __LINE__);
    }
    REQUIRE(r.finished.size() == 1u);
    CHECK_EQ(r.finished[0].tick - resumed, length);
    CHECK(r.speech_checks > 100);  // der Dialog war nach der Einblende ganz zu hören

    // Pause mitten in einer Zeile: der Kopf hält an, der Rest der Zeile bleibt stumm, die Länge in Ticks bleibt.
    r.finished.clear();
    const uint64_t start = r.now();
    r.mission->play_dialogue(2, "Pause", kTwoLines);
    r.pass(30);
    r.runner.set_world_paused(true);
    r.pass(15);
    r.runner.set_world_paused(false);
    r.pass(2);
    CHECK(!r.mission->speech_seconds().has_value());
    CHECK_EQ(r.sound.active_voices(), 1);  // nur die Musik
    const int checks = r.speech_checks;
    for (int i = 0; i < 200 && r.finished.empty(); ++i) {
        r.pass();
        check_mission_in_sync(r, __LINE__);
    }
    REQUIRE(r.finished.size() == 1u);
    CHECK_EQ(r.finished[0].tick - start, length + 15);
    CHECK(r.speech_checks > checks + 40);  // die zweite Zeile ist wieder zu hören und passt
}

TEST("app: Zeitquelle Filmzeit folgt den Ticks, ein fremder Sprung verschiebt den Film nicht") {
    debug::Registry registry;
    Rig r("app_timesync_movie");
    debug::set_active(&registry);
    r.make_movie();
    debug::set_active(nullptr);
    REQUIRE(r.movie->start(video::intro_movies()[2]));
    r.pass(10);
    // Die übergebene Dauer zählt nicht mehr: ein zusätzlicher Aufruf im selben Tick ändert nichts.
    const double at = picture_seconds(registry);
    CHECK(r.movie->tick(5.0f));
    CHECK_NEAR(picture_seconds(registry), at, 1e-9);
    r.runner.time().jump(5, JumpReason::Load);  // Zähler zurück
    r.pass(30);
    CHECK_NEAR(picture_seconds(registry), at + 1.0, kTick + 1e-3);
    // Natürliches Ende nach 3 s Filmzeit, danach ist stop kein Überspringen.
    for (int i = 0; i < 90 && r.movie->playing(); ++i) r.pass();
    CHECK(!r.movie->playing());
    const uint64_t jumps = r.runner.time().jumps();
    r.movie->stop();
    CHECK_EQ(r.runner.time().jumps(), jumps);
    const size_t listeners = r.runner.time().listener_count();
    r.movie.reset();
    CHECK_EQ(r.runner.time().listener_count(), listeners - 1);
}
