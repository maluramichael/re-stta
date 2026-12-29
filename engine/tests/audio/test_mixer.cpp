// Tests für audio/mixer.h (ton-video.md 5.1 "Mischer deterministisch"). Alle Tests laufen in einem Thread:
// Befehle geben, dann render, dann take_ended. Nur der Ringpuffer-Test nutzt unter Windows einen zweiten Thread.
#include "test.h"

#include "audio/mixer.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <limits>
#include <memory>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace restta;
using namespace restta::audio;

namespace {

// CPU time of the calling thread: unlike wall time it does not grow while other processes have the cores.
// Limit of the mixer timing test: 2.5 times the best of 5 runs measured on a Ryzen 5 5600X, so that a mixer three
// times slower fails. The CPU time depends on the build: each kind has its own measurement.
#if defined(__SANITIZE_ADDRESS__)
constexpr double kMixerLimitMs = 2.5 * 2984.0;  // RelWithDebInfo with AddressSanitizer
#elif !defined(NDEBUG)
constexpr double kMixerLimitMs = 2.5 * 2078.0;  // Debug (the leak check)
#else
constexpr double kMixerLimitMs = 2.5 * 312.0;  // Release
#endif

double thread_cpu_ms() {
#ifdef _WIN32
    FILETIME created{}, exited{}, kernel{}, user{};
    GetThreadTimes(GetCurrentThread(), &created, &exited, &kernel, &user);
    const auto ticks = [](const FILETIME& t) {
        return (static_cast<uint64_t>(t.dwHighDateTime) << 32) | t.dwLowDateTime;
    };
    return static_cast<double>(ticks(kernel) + ticks(user)) / 10000.0;  // 100 ns units, updated every 15.6 ms
#else
    timespec t{};
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
    return static_cast<double>(t.tv_sec) * 1000.0 + static_cast<double>(t.tv_nsec) / 1e6;
#endif
}

std::shared_ptr<const PcmBuffer> make_pcm(int rate, int channels, std::vector<int16_t> samples) {
    auto p = std::make_shared<PcmBuffer>();
    p->rate = rate;
    p->channels = channels;
    p->samples = std::move(samples);
    return p;
}

std::shared_ptr<const PcmBuffer> constant(int rate, int frames, int16_t value) {
    return make_pcm(rate, 1, std::vector<int16_t>(static_cast<size_t>(frames), value));
}

std::vector<int16_t> sine(int frames, double freq, double rate, double amp) {
    std::vector<int16_t> s(static_cast<size_t>(frames));
    for (int i = 0; i < frames; ++i)
        s[static_cast<size_t>(i)] = static_cast<int16_t>(std::lround(amp * std::sin(2.0 * kPi * freq * i / rate)));
    return s;
}

std::vector<int16_t> render(Mixer& m, int frames) {
    std::vector<int16_t> out(static_cast<size_t>(frames) * static_cast<size_t>(m.device_channels()), int16_t{-1});
    m.render(out.data(), frames);
    return out;
}

// Zählerquelle: liefert 0, 1, 2, ... (je Kanal mit Versatz), insgesamt total Frames.
class CounterStream : public StreamSource {
public:
    CounterStream(int rate, int channels, int total) : rate_(rate), channels_(channels), total_(total) {}
    int rate() const override { return rate_; }
    int channels() const override { return channels_; }
    int read(int16_t* out, int max_frames) override {
        ++reads_;
        int n = max_frames;  // weniger als verlangt heißt Ende, also nur am Schluss kürzen
        if (n > total_ - pos_) n = total_ - pos_;
        for (int i = 0; i < n; ++i)
            for (int c = 0; c < channels_; ++c)
                out[i * channels_ + c] = static_cast<int16_t>((pos_ + i) % 30000 + c * 1000);
        pos_ += n;
        return n;
    }
    int reads() const { return reads_; }

private:
    int rate_, channels_, total_, pos_ = 0;
    int reads_ = 0;
};

}  // namespace

TEST("audio: Mischer gibt einen Sinus unverändert aus") {
    Mixer m;  // 44100 stereo
    const auto in = sine(1000, 440.0, 44100.0, 12000.0);
    VoiceStart s;
    s.pcm = make_pcm(44100, 1, in);
    const VoiceId id = m.start(s);
    REQUIRE(id >= 0);
    CHECK(m.playing(id));
    // In drei Stücken rendern: Grenzen dürfen nichts ändern.
    std::vector<int16_t> out;
    for (const int n : {300, 700, 50}) {
        const auto part = render(m, n);
        out.insert(out.end(), part.begin(), part.end());
    }
    REQUIRE(out.size() == 2100u);
    for (size_t i = 0; i < 1000; ++i) {
        CHECK_EQ(out[2 * i], in[i]);
        CHECK_EQ(out[2 * i + 1], in[i]);
    }
    for (size_t i = 2000; i < 2100; ++i) CHECK_EQ(out[i], int16_t{0});
    const auto ended = m.take_ended();
    REQUIRE(ended.size() == 1u);
    CHECK_EQ(ended[0], id);
    CHECK(!m.playing(id));
    CHECK_EQ(m.active_voices(), 0);
}

TEST("audio: Mischer Lautstärke je Bus und Master") {
    Mixer m;
    VoiceStart s;
    s.pcm = constant(44100, 100, 16384);
    const VoiceId a = m.start(s);
    REQUIRE(a >= 0);
    CHECK_EQ(render(m, 1)[0], int16_t{16384});
    m.set_bus_volume(Bus::Sfx, 0.5f);
    CHECK_EQ(render(m, 1)[0], int16_t{8192});
    m.set_master(0.5f);
    CHECK_EQ(render(m, 1)[1], int16_t{4096});
    m.set_bus_volume(Bus::Music, 0.0f);  // anderer Bus: keine Wirkung
    CHECK_EQ(render(m, 1)[0], int16_t{4096});
    m.set_voice_volume(a, 0.5f);
    CHECK_EQ(render(m, 1)[0], int16_t{2048});
    m.set_bus_volume(Bus::Sfx, 2.0f);  // begrenzt auf 1
    CHECK_EQ(m.bus_volume(Bus::Sfx), 1.0f);
    CHECK_EQ(render(m, 1)[0], int16_t{4096});
    m.set_master(std::nanf(""));  // NaN wird 0
    CHECK_EQ(m.master(), 0.0f);
    CHECK_EQ(render(m, 1)[0], int16_t{0});
    // Eine Musikstimme folgt ihrem Bus.
    m.set_master(1.0f);
    m.stop(a);
    s.bus = Bus::Music;
    s.volume = 1.0f;
    const VoiceId b = m.start(s);
    REQUIRE(b >= 0);
    m.set_bus_volume(Bus::Music, 0.25f);
    CHECK_EQ(render(m, 1)[0], int16_t{4096});
}

TEST("audio: mixer counts what it mixes on the video bus") {
    Mixer m;
    VoiceStart s;
    s.stream = std::make_shared<CounterStream>(44100, 2, 100);  // samples 0..99, right channel +1000
    s.bus = Bus::Video;
    REQUIRE(m.start(s) >= 0);
    render(m, 300);
    const MixedVideo mixed = m.take_mixed_video();
    CHECK_EQ(mixed.frames, uint64_t{100});
    CHECK_EQ(mixed.peak, 1099);  // loudest channel at full volume
    CHECK_EQ(m.take_mixed_video().frames, uint64_t{0});
    // Volume 0: still mixed, but nothing to hear.
    m.set_bus_volume(Bus::Video, 0.0f);
    s.stream = std::make_shared<CounterStream>(44100, 2, 100);
    REQUIRE(m.start(s) >= 0);
    render(m, 300);
    CHECK_EQ(m.take_mixed_video().peak, 0);
}

TEST("audio: Mischer Schleife wiederholt das ganze Sample") {
    Mixer m;
    VoiceStart s;
    s.pcm = make_pcm(44100, 1, {100, 200, 300});
    s.loop = true;
    const VoiceId id = m.start(s);
    REQUIRE(id >= 0);
    const auto out = render(m, 3000);
    for (size_t i = 0; i < 3000; ++i) CHECK_EQ(out[2 * i], static_cast<int16_t>(100 * (1 + i % 3)));
    CHECK(m.take_ended().empty());
    CHECK(m.playing(id));
    m.stop(id);
    CHECK(!m.playing(id));
    const auto rest = render(m, 4);
    for (const int16_t v : rest) CHECK_EQ(v, int16_t{0});
    CHECK(m.take_ended().empty());  // gestoppt meldet nichts
}

TEST("audio: Mischer Kanalraub nach Priorität") {
    Mixer m;
    VoiceStart s;
    s.pcm = constant(44100, 10000, 10);
    s.loop = true;
    std::vector<VoiceId> ids;
    for (int i = 0; i < kVoices; ++i) {
        s.priority = i == 10 ? 50 : 100;
        const VoiceId id = m.start(s);
        REQUIRE(id >= 0);
        CHECK_EQ(voice_index(id), i);
        ids.push_back(id);
    }
    CHECK_EQ(m.active_voices(), kVoices);
    CHECK_EQ(render(m, 1)[0], int16_t{560});
    // 57. Stimme raubt die mit der kleinsten Priorität (Index 10).
    s.priority = 100;
    s.pcm = constant(44100, 10000, 1000);
    const VoiceId thief = m.start(s);
    REQUIRE(thief >= 0);
    CHECK_EQ(voice_index(thief), 10);
    CHECK(thief != ids[10]);
    CHECK(!m.playing(ids[10]));
    CHECK(m.playing(thief));
    CHECK_EQ(render(m, 1)[0], int16_t{560 - 10 + 1000});
    CHECK(m.take_ended().empty());  // Raub meldet nichts (der Aufrufer sieht es am Index)
    // Unwichtigere Stimme bekommt keinen Platz.
    s.priority = 40;
    CHECK_EQ(m.start(s), kNoVoice);
    // Gleichstand: die älteste Stimme (Index 0) wird geraubt.
    s.priority = 100;
    const VoiceId tie = m.start(s);
    CHECK_EQ(voice_index(tie), 0);
    // Alte VoiceId wirkt nicht auf den neuen Inhaber desselben Platzes.
    m.stop(ids[0]);
    m.set_voice_volume(ids[0], 0.0f);
    CHECK(m.playing(tie));
    CHECK_EQ(render(m, 1)[0], int16_t{560 - 20 + 2000});
    // Priorität 255 wird von 200 nicht geraubt.
    m.stop_all();
    CHECK_EQ(m.active_voices(), 0);
    s.priority = 255;
    for (int i = 0; i < kVoices; ++i) REQUIRE(m.start(s) >= 0);
    s.priority = 200;
    CHECK_EQ(m.start(s), kNoVoice);
}

TEST("audio: Mischer Resampling 22050 nach 44100") {
    Mixer m;
    const std::vector<int16_t> in = {0, 1000, 3001, -2000, 5, 32767, -32768, 7};
    VoiceStart s;
    s.pcm = make_pcm(22050, 1, in);
    REQUIRE(m.start(s) >= 0);
    const auto out = render(m, 20);
    for (size_t k = 0; k < in.size(); ++k) {
        CHECK_EQ(out[4 * k], in[k]);  // gerade Ausgabeframes treffen die Eingabe genau
        // ungerade: Mittelwert, zur kleineren Zahl gerundet; nach dem letzten Frame wird gehalten
        const int a = in[k], b = k + 1 < in.size() ? in[k + 1] : in[k];
        const int mid = a + (((b - a) * 16384) >> 15);
        CHECK_EQ(out[4 * k + 2], static_cast<int16_t>(mid));
    }
    for (size_t i = 2 * in.size() * 2; i < out.size(); ++i) CHECK_EQ(out[i], int16_t{0});
    CHECK_EQ(m.take_ended().size(), 1u);
}

TEST("audio: Mischer Resampling 11025 nach 44100 erhält die Länge") {
    Mixer m;
    VoiceStart s;
    s.pcm = constant(11025, 100, 500);
    REQUIRE(m.start(s) >= 0);
    const auto out = render(m, 450);
    int nonzero = 0;
    for (size_t i = 0; i < 450; ++i) nonzero += out[2 * i] != 0 ? 1 : 0;
    CHECK_EQ(nonzero, 400);
    for (size_t i = 0; i < 400; ++i) CHECK_EQ(out[2 * i], int16_t{500});
    // Und 44100 nach 22050: halbe Länge.
    Mixer h;
    h.configure(22050, 2);
    s.pcm = constant(44100, 100, 500);
    REQUIRE(h.start(s) >= 0);
    const auto half = render(h, 60);
    nonzero = 0;
    for (size_t i = 0; i < 60; ++i) nonzero += half[2 * i] != 0 ? 1 : 0;
    CHECK_EQ(nonzero, 50);
}

TEST("audio: Mischer begrenzt bei Übersteuerung") {
    Mixer m;
    VoiceStart s;
    s.pcm = make_pcm(44100, 1, {30000, -30000, 100});
    for (int i = 0; i < 4; ++i) REQUIRE(m.start(s) >= 0);
    const auto out = render(m, 3);
    CHECK_EQ(out[0], int16_t{32767});
    CHECK_EQ(out[2], int16_t{-32768});
    CHECK_EQ(out[4], int16_t{400});
}

TEST("audio: Mischer meldet nur natürliche Enden der aktuellen Stimme") {
    Mixer m;
    VoiceStart s;
    s.pcm = constant(44100, 10, 1);
    const VoiceId a = m.start(s);
    s.pcm = constant(44100, 1000, 1);
    const VoiceId b = m.start(s);
    REQUIRE(a >= 0);
    REQUIRE(b >= 0);
    m.stop(b);
    render(m, 100);
    auto ended = m.take_ended();
    REQUIRE(ended.size() == 1u);
    CHECK_EQ(ended[0], a);
    // a2 läuft während render aus, wird aber gestoppt, bevor die Meldung abgeholt ist: keine Meldung.
    s.pcm = constant(44100, 10, 1);
    const VoiceId a2 = m.start(s);
    REQUIRE(a2 >= 0);
    render(m, 100);
    CHECK(m.playing(a2));  // Spiegel kennt das Ende erst nach poll
    m.stop(a2);
    s.pcm = constant(44100, 1000, 7);
    const VoiceId c = m.start(s);  // bekommt denselben Platz
    CHECK_EQ(voice_index(c), voice_index(a2));
    CHECK(c != a2);
    CHECK(m.take_ended().empty());
    m.stop(a2);  // alte Kennung: darf c nicht treffen
    CHECK(m.playing(c));
    CHECK_EQ(render(m, 1)[0], int16_t{7});
}

TEST("audio: Mischer spielt Ströme") {
    // Gleiche Rate: bitgleich, über viele read-Aufrufe hinweg.
    Mixer m;
    m.configure(22050, 1);
    auto st = std::make_shared<CounterStream>(22050, 1, 5000);
    VoiceStart s;
    s.stream = st;
    s.bus = Bus::Music;
    const VoiceId id = m.start(s);
    REQUIRE(id >= 0);
    std::vector<int16_t> out;
    for (int i = 0; i < 6; ++i) {
        const auto part = render(m, 1000);
        out.insert(out.end(), part.begin(), part.end());
    }
    for (int i = 0; i < 5000; ++i) CHECK_EQ(out[static_cast<size_t>(i)], static_cast<int16_t>(i % 30000));
    for (size_t i = 5000; i < out.size(); ++i) CHECK_EQ(out[i], int16_t{0});
    CHECK(st->reads() > 1);
    const auto ended = m.take_ended();
    REQUIRE(ended.size() == 1u);
    CHECK_EQ(ended[0], id);
    // Stereo-Strom 22050 nach 44100 stereo: gerade Frames gleich der Quelle, Kanäle getrennt.
    Mixer m2;
    auto st2 = std::make_shared<CounterStream>(22050, 2, 3000);
    s.stream = st2;
    REQUIRE(m2.start(s) >= 0);
    const auto o2 = render(m2, 6100);
    for (int i = 0; i < 3000; ++i) {
        CHECK_EQ(o2[static_cast<size_t>(4 * i)], static_cast<int16_t>(i));
        CHECK_EQ(o2[static_cast<size_t>(4 * i + 1)], static_cast<int16_t>(i + 1000));
    }
    CHECK_EQ(o2[static_cast<size_t>(2 * 6000)], int16_t{0});
    CHECK_EQ(m2.take_ended().size(), 1u);
    // Ungültige Quellen
    VoiceStart bad;
    CHECK_EQ(m2.start(bad), kNoVoice);
    bad.pcm = make_pcm(0, 1, {1});
    CHECK_EQ(m2.start(bad), kNoVoice);
    bad.pcm = make_pcm(22050, 3, {1, 2, 3});
    CHECK_EQ(m2.start(bad), kNoVoice);
}

TEST("audio: Mischer positionierte Stimme und Mono-Ausgabe") {
    Mixer m;
    VoiceStart s;
    s.pcm = constant(44100, 100, 10000);
    s.positional = true;
    s.pos = vec3{20, 0, 0};  // rechts, doppelter Mindestabstand
    s.min_distance = 10.0f;
    const VoiceId id = m.start(s);
    REQUIRE(id >= 0);
    auto out = render(m, 1);
    // Verstärkung 10 / (10 + 4 * 10) = 0,2, ganz rechts
    CHECK_EQ(out[0], int16_t{0});
    CHECK_NEAR(out[1], 2000, 1);
    // Hörer dreht sich um: Quelle jetzt links.
    Listener l;
    l.forward = vec3{0, 0, 1};
    m.set_listener(l);
    out = render(m, 1);
    CHECK_NEAR(out[0], 2000, 1);
    CHECK_EQ(out[1], int16_t{0});
    // Quelle unter den Mindestabstand: volle Lautstärke.
    m.set_voice_spatial(id, vec3{0, 0, 5}, vec3{});
    out = render(m, 1);
    CHECK_EQ(out[0], int16_t{10000});
    CHECK_EQ(out[1], int16_t{10000});
    // Mono-Gerät, Stereoquelle: Mittel beider Kanäle.
    Mixer mono;
    mono.configure(44100, 1);
    VoiceStart st;
    st.pcm = make_pcm(44100, 2, {1000, 3000, 1000, 3000});
    REQUIRE(mono.start(st) >= 0);
    const auto o = render(mono, 2);
    CHECK_EQ(o[0], int16_t{2000});
    CHECK_EQ(o[1], int16_t{2000});
}

TEST("audio: Mischer ist deterministisch") {
    auto run = [](const std::vector<int>& blocks) {
        Mixer m;
        VoiceStart s;
        s.pcm = make_pcm(22050, 1, sine(5000, 300.0, 22050.0, 9000.0));
        s.loop = true;
        s.positional = true;
        s.pos = vec3{30, 0, -40};
        s.velocity = vec3{0, 0, 20};
        s.min_distance = 10.0f;
        m.start(s);
        s.pcm = make_pcm(11025, 1, sine(3000, 500.0, 11025.0, 7000.0));
        s.positional = false;
        s.pan = -0.3f;
        m.start(s);
        std::vector<int16_t> all;
        for (const int n : blocks) {
            const auto part = render(m, n);
            all.insert(all.end(), part.begin(), part.end());
        }
        return all;
    };
    const auto a = run({1024, 1024, 1024});
    const auto b = run({1024, 1024, 1024});
    CHECK(a == b);
    // Stückelung innerhalb eines render ändert nichts (Verstärkungen gelten je render).
    const auto c = run({3072});
    CHECK(a == c);
}

TEST("audio: Ringpuffer ein Schreiber ein Leser") {
    auto q = std::make_unique<SpscQueue<int, 8>>();
    int v = 0;
    CHECK(!q->pop(v));
    for (int i = 0; i < 8; ++i) {
        int x = i;
        CHECK(q->push(x));
    }
    int extra = 99;
    CHECK(!q->push(extra));
    CHECK_EQ(q->size(), 8u);
    for (int i = 0; i < 8; ++i) {
        REQUIRE(q->pop(v));
        CHECK_EQ(v, i);
    }
    CHECK_EQ(q->free_space(), 8u);
#ifdef _WIN32
    // Zwei echte Threads (Windows-API, nur im Test): Reihenfolge und Vollständigkeit über Überläufe des Zählers.
    struct Shared {
        SpscQueue<uint32_t, 64> q;
        uint32_t count = 200000;
    };
    auto sh = std::make_unique<Shared>();
    auto producer = [](void* p) -> DWORD {
        auto* s = static_cast<Shared*>(p);
        for (uint32_t i = 0; i < s->count;) {
            uint32_t x = i;
            if (s->q.push(x)) ++i;
        }
        return 0;
    };
    HANDLE t = CreateThread(nullptr, 0, producer, sh.get(), 0, nullptr);
    REQUIRE(t != nullptr);
    uint32_t expect = 0;
    bool in_order = true;
    while (expect < sh->count) {
        uint32_t x = 0;
        if (!sh->q.pop(x)) continue;
        if (x != expect) in_order = false;
        ++expect;
    }
    WaitForSingleObject(t, INFINITE);
    CloseHandle(t);
    CHECK(in_order);
    CHECK_EQ(expect, sh->count);
#endif
}

TEST("audio: Mischer Rechenzeit 56 Stimmen bei 44,1 kHz") {
    // Messung für T5: 56 Stimmen (gemischte Raten, die Hälfte positioniert mit Doppler), 30 s Ton in Blöcken zu
    // 1024 Frames wie das Gerät. Ergebnis steht im Testlog.
    Mixer m;
    VoiceStart s;
    s.loop = true;
    const int rates[] = {11025, 22050, 44100};
    for (int i = 0; i < kVoices; ++i) {
        const int r = rates[i % 3];
        s.pcm = make_pcm(r, 1, sine(r, 200.0 + 10.0 * i, r, 500.0));
        s.positional = (i % 2) == 0;
        s.pos = vec3{static_cast<float>(i * 7 % 50 - 25), 0, static_cast<float>(-10 - i)};
        s.velocity = vec3{0, 0, static_cast<float>(i % 5) * 3.0f};
        s.min_distance = 10.0f;
        REQUIRE(m.start(s) >= 0);
    }
    const int total = 3 * 441000;  // 30 s: long against the 15.6 ms steps of GetThreadTimes
    std::vector<int16_t> buf(1024 * 2);
    long long sum = 0;
    double ms = std::numeric_limits<double>::max();
    for (int run = 0; run < 5; ++run) {
        const double t0 = thread_cpu_ms();
        for (int done = 0; done < total; done += 1024) {
            const int n = total - done < 1024 ? total - done : 1024;
            m.render(buf.data(), n);
            sum += buf[0];
        }
        ms = std::min(ms, thread_cpu_ms() - t0);
    }
    std::printf(
        "    audio: 56 Stimmen, 30 s Ton bei 44100 Hz stereo: %.1f ms Rechenzeit (%.2f %% Echtzeit, Prüfwert %lld)\n",
        ms, ms / 300.0, sum);
    CHECK(ms < kMixerLimitMs);
    CHECK_EQ(m.active_voices(), kVoices);
}
