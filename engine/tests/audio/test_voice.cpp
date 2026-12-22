// Sprache des Sprechkopfs (audio/voice.h): Länge aus dem WAV-Kopf in Ticks, Ende ohne Gerät (Entscheidung 13.11),
// Regel des Originals bei einem zweiten Dialog (0x530700, 0x1713), mit RESTTA_DATA die Sprachdateien von C1M1A.
#include "exe_image.h"
#include "test.h"

#include "audio/sound_def.h"
#include "audio/sound_system.h"
#include "audio/sound_tables.h"
#include "audio/voice.h"
#include "core/files.h"

#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

using namespace restta;

namespace {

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

// PCM 16 Bit mono mit konstantem Wert.
std::vector<uint8_t> pcm_wav(int frames, int rate, int16_t value = 1000) {
    const uint32_t data = static_cast<uint32_t>(frames * 2);
    std::vector<uint8_t> b;
    put_tag(b, "RIFF");
    put32(b, 36 + data);
    put_tag(b, "WAVE");
    put_tag(b, "fmt ");
    put32(b, 16);
    put16(b, 1);
    put16(b, 1);
    put32(b, static_cast<uint32_t>(rate));
    put32(b, static_cast<uint32_t>(rate * 2));
    put16(b, 2);
    put16(b, 16);
    put_tag(b, "data");
    put32(b, data);
    for (int i = 0; i < frames; ++i) put16(b, static_cast<uint16_t>(value));
    return b;
}

// Attrappe: Längen je Effekt, kein Gerät (start liefert immer kNoChannel), zählt Absenken und Stoppen.
class FakeOutput final : public audio::SpeechOutput {
public:
    std::map<int, audio::SpeechLength> lengths;
    std::vector<int> started;
    int duck_on = 0, duck_off = 0, stops = 0;
    bool ducked = false;
    audio::Channel next = audio::kNoChannel;

    std::optional<audio::SpeechLength> length(int effect) override {
        const auto it = lengths.find(effect);
        if (it == lengths.end()) return std::nullopt;
        return it->second;
    }
    audio::Channel start(int effect) override {
        started.push_back(effect);
        return next;
    }
    void stop(audio::Channel channel) override {
        if (channel != audio::kNoChannel) ++stops;
    }
    void duck(bool on) override {
        (on ? duck_on : duck_off)++;
        ducked = on;
    }
};

// Ticks bis zur Ende-Meldung (höchstens limit); -1 ohne Ende.
int ticks_until_finished(audio::Voice& v, int limit = 100000) {
    for (int t = 1; t <= limit; ++t) {
        v.tick();
        if (!v.finished().empty()) return t;
    }
    return -1;
}

const audio::SpeechLine kEnd{audio::kSpeechEndHead, -1, 0};

}  // namespace

TEST("audio: Voice Dauer aus dem WAV-Kopf in Ticks") {
    const auto two = audio::wav_speech_length(pcm_wav(44100, 22050));
    REQUIRE(two.has_value());
    CHECK_EQ(two->frames, 44100u);
    CHECK_EQ(two->rate, 22050);
    CHECK_NEAR(two->seconds(), 2.0, 1e-9);
    CHECK_EQ(audio::speech_ticks(two->frames, two->rate), 60);
    // Aufrunden: ein Frame mehr als 1 s ist ein Tick mehr.
    CHECK_EQ(audio::speech_ticks(22051, 22050), 31);
    CHECK_EQ(audio::speech_ticks(22050, 22050), 30);
    CHECK_EQ(audio::speech_ticks(1, 44100), 1);
    CHECK_EQ(audio::speech_ticks(0, 44100), 1);  // Ende frühestens im nächsten Tick
    CHECK_EQ(audio::speech_ticks(1000, 0), 0);   // keine Rate
    CHECK_EQ(audio::speech_ticks(44100, 22050, 60), 120);
    CHECK_EQ(audio::missing_speech_ticks(), 90);  // 13.11: 3 s
    // Kein WAV: keine Länge.
    const std::vector<uint8_t> junk = {'R', 'I', 'F', 'F', 0, 0};
    CHECK(!audio::wav_speech_length(junk).has_value());
}

TEST("audio: Voice Ende ohne Gerät nach Länge und Ausblenden") {
    FakeOutput out;
    out.lengths[65] = {44100, 22050};  // 2 s = 60 Ticks
    audio::Voice v(out);
    const audio::SpeechLine lines[] = {{14, 65, 908}, kEnd};
    v.play(1, "C1M1A_Dialogue_SS1", lines);
    CHECK(v.active());
    CHECK(out.ducked);
    REQUIRE(v.line() != nullptr);
    CHECK_EQ(v.line()->head, 14);
    CHECK_EQ(v.line()->caption_line, 908);
    CHECK_EQ(v.speech_ticks_left(), 60);
    CHECK_EQ(v.remaining_ticks(), 68);
    CHECK_EQ(v.channel(), audio::kNoChannel);  // kein Gerät
    // 60 Ticks Ton, das Ende setzt am Schluss von Tick 60 das Ziel 0, die Deckkraft fällt in 8 Schritten zu 0,1333
    // (0x530700, +0x40 = 0,25 s), also Ende in Tick 68.
    const int t = ticks_until_finished(v);
    CHECK_EQ(t, 68);
    REQUIRE(v.finished().size() == 1u);
    CHECK_EQ(v.finished()[0].number, 1);
    CHECK_EQ(v.finished()[0].name, std::string("C1M1A_Dialogue_SS1"));
    CHECK_EQ(v.finished()[0].end_value, -1);
    CHECK_EQ(v.finished()[0].ticks, 68);
    CHECK(!v.active());
    CHECK(!out.ducked);  // 0x1715: Lautstärken zurück
    CHECK_EQ(out.duck_on, 1);
    CHECK_EQ(out.duck_off, 1);
    CHECK_EQ(v.finished_count(), 1u);
    v.tick();
    CHECK(v.finished().empty());  // nur im Tick des Endes
}

TEST("audio: Voice Deckkraft wie 0x530700") {
    FakeOutput out;
    out.lengths[1] = {44100 * 10, 44100};  // 10 s
    audio::Voice v(out);
    const audio::SpeechLine lines[] = {{0, 1, 0}, kEnd};
    v.play(0, "a", lines);
    CHECK_NEAR(v.alpha(), 0.0, 1e-6);
    for (int i = 0; i < 7; ++i) v.tick();
    CHECK(v.alpha() < 1.0f);
    v.tick();
    CHECK_NEAR(v.alpha(), 1.0, 1e-6);  // nach 8 Ticks ganz sichtbar
    for (int i = 0; i < 50; ++i) v.tick();
    CHECK_NEAR(v.alpha(), 1.0, 1e-6);
}

TEST("audio: Voice ohne Datei nach 3 s") {
    FakeOutput out;  // keine Längen
    audio::Voice v(out);
    const audio::SpeechLine lines[] = {{14, 500, 908}, kEnd};
    v.play(3, "x", lines);
    CHECK_EQ(v.speech_ticks_left(), 90);
    CHECK_EQ(ticks_until_finished(v), 98);
}

TEST("audio: Voice kurzer Ton blendet vor dem vollen Einblenden aus") {
    for (int n = 1; n <= 20; ++n) {
        FakeOutput out;
        out.lengths[7] = {static_cast<uint64_t>(n) * 1000, 30000};  // genau n Ticks
        audio::Voice v(out);
        const audio::SpeechLine lines[] = {{1, 7, 1}, kEnd};
        v.play(0, "k", lines);
        const int64_t predicted = v.remaining_ticks();
        CHECK_EQ(ticks_until_finished(v), static_cast<int>(predicted));
    }
    // n = 3: Deckkraft 0,13, 0,27, 0,4, dann endet der Ton; 0,27, 0,13, rechnerisch 0 im 6. Tick. In float bleibt
    // nach drei Schritten zu 0,1333 ein Rest über 0, die Klemme greift erst im 7. (das Original rechnet ebenso in
    // float).
    FakeOutput out;
    out.lengths[7] = {3000, 30000};
    audio::Voice v(out);
    const audio::SpeechLine lines[] = {{1, 7, 1}, kEnd};
    v.play(0, "k", lines);
    const int t = ticks_until_finished(v);
    CHECK(t == 6 || t == 7);
}

TEST("audio: Voice Zeilen eines Ablaufs nacheinander, Abschlusswert") {
    FakeOutput out;
    out.lengths[10] = {30000, 30000};  // 30 Ticks
    out.lengths[11] = {60000, 30000};  // 60 Ticks
    audio::Voice v(out);
    const audio::SpeechLine lines[] = {{1, 10, 5}, {2, 11, 6}, {audio::kSpeechEndHead, 42, 0}};
    v.play(9, "zwei", lines);
    CHECK_EQ(v.line_count(), 2);
    CHECK_EQ(v.remaining_ticks(), (30 + 8) + (60 + 8));
    CHECK_EQ(v.line_index(), 0);
    for (int i = 0; i < 38; ++i) v.tick();
    // Nach dem Ausblenden der ersten Zeile läuft die zweite (0x1716), mit neuem Einblenden ab 0.
    REQUIRE(v.line() != nullptr);
    CHECK_EQ(v.line_index(), 1);
    CHECK_EQ(v.line()->head, 2);
    CHECK_EQ(out.started.size(), 2u);
    CHECK_EQ(ticks_until_finished(v), 68);
    REQUIRE(v.finished().size() == 1u);
    CHECK_EQ(v.finished()[0].end_value, 42);  // 0x1717 meldet +0x04 des Abschlusseintrags
    CHECK_EQ(out.duck_on, 1);                 // einmal für den ganzen Ablauf
    CHECK_EQ(out.duck_off, 1);
}

TEST("audio: Voice ersetzt laufenden Ablauf ohne Ende-Meldung (keine Warteschlange)") {
    FakeOutput out;
    out.lengths[1] = {300000, 30000};  // 300 Ticks
    out.lengths[2] = {30000, 30000};   // 30 Ticks
    audio::Voice v(out);
    const audio::SpeechLine a[] = {{1, 1, 1}, kEnd};
    const audio::SpeechLine b[] = {{1, 2, 1}, kEnd};
    v.play(1, "A", a);
    for (int i = 0; i < 10; ++i) {
        v.tick();
        CHECK(v.finished().empty());
    }
    // ORIGINAL: 0x1713 ruft 0x530cb0 -> 0x1715 (Ton aus, Lautstärken zurück), A meldet kein 0x1717.
    v.play(2, "B", b);
    CHECK_EQ(v.interrupted_count(), 1u);
    CHECK_EQ(v.number(), 2);
    CHECK_EQ(out.duck_on, 2);
    CHECK_EQ(out.duck_off, 1);
    CHECK(out.ducked);
    // Die Deckkraft bleibt beim Wechsel stehen (1 nach 10 Ticks), B blendet also nicht neu ein: 30 + 8.
    std::vector<int> ended;
    for (int t = 1; t <= 400; ++t) {
        v.tick();
        for (const audio::VoiceEnd& e : v.finished()) ended.push_back(e.number);
        if (t == 37) CHECK(ended.empty());
        if (t == 38) CHECK_EQ(ended.size(), 1u);
    }
    REQUIRE(ended.size() == 1u);
    CHECK_EQ(ended[0], 2);
    CHECK_EQ(out.duck_off, 2);
    CHECK(!out.ducked);
}

TEST("audio: Voice Ablauf ohne Zeile endet im nächsten Tick") {
    FakeOutput out;
    audio::Voice v(out);
    const audio::SpeechLine lines[] = {{audio::kSpeechEndHead, 7, 0}};
    v.play(4, "leer", lines);
    CHECK(!v.active());
    CHECK(out.started.empty());
    v.tick();
    REQUIRE(v.finished().size() == 1u);
    CHECK_EQ(v.finished()[0].end_value, 7);
    CHECK_EQ(v.finished()[0].ticks, 0);
    CHECK_EQ(out.duck_on, out.duck_off);
}

TEST("audio: Voice stop beendet ohne Meldung") {
    FakeOutput out;
    out.lengths[1] = {30000, 30000};
    out.next = 5;  // ein Kanal
    audio::Voice v(out);
    const audio::SpeechLine lines[] = {{1, 1, 1}, kEnd};
    v.play(1, "s", lines);
    CHECK_EQ(v.channel(), 5);
    v.tick();
    v.stop();
    CHECK(!v.active());
    CHECK_EQ(out.stops, 1);
    CHECK(!out.ducked);
    CHECK_EQ(ticks_until_finished(v, 200), -1);
}

TEST("audio: SoundSystemSpeech Länge, Dialogbus und Absenken") {
    files::FileSystem fs(test::temp_dir("audio_voice_sss"));
    // sounddef mit allen Einträgen auf Lautstärke 255.
    std::string def = "[SoundEffectRunTimeBindingData]\r\n";
    for (int n = 0; n < audio::kSoundDefCount; ++n) def += "File" + std::to_string(n) + "=200,255,1,0,10000   ;T\r\n";
    REQUIRE(fs.write_text(audio::kSoundDefPath, def));
    REQUIRE(fs.write_all(audio::effect_def(65)->path, pcm_wav(22050, 22050, 8000)));

    // Ohne Gerät und ohne init: Länge trotzdem aus dem WAV-Kopf (13.11), kein Kanal.
    {
        audio::SoundSystem off;
        audio::SoundSystemSpeech sp(off, fs, "eng");
        const auto len = sp.length(65);
        REQUIRE(len.has_value());
        CHECK_EQ(len->frames, 22050u);
        CHECK_EQ(sp.start(65), audio::kNoChannel);
        CHECK(!sp.length(66).has_value());  // Datei fehlt
        audio::Voice v(sp);
        const audio::SpeechLine lines[] = {{14, 65, 908}, kEnd};
        v.play(1, "ohne", lines);
        CHECK_EQ(ticks_until_finished(v), 38);
    }

    audio::SoundSystem snd;
    audio::SoundConfig cfg;
    cfg.sfx = 0.5f;
    cfg.music = 0.3f;
    cfg.dialogue = 0.8f;
    REQUIRE(snd.init(fs, cfg, 44100, 2).ok());
    audio::SoundSystemSpeech sp(snd, fs, "eng");
    audio::Voice v(sp);
    const audio::SpeechLine lines[] = {{14, 65, 908}, kEnd};
    v.play(1, "mit", lines);
    CHECK(v.channel() != audio::kNoChannel);
    CHECK_EQ(snd.active_voices(), 1);
    CHECK(sp.ducked());
    // sound_volumes_reapply_4f5810: SFX und Musik auf 10 %, Dialog bleibt.
    CHECK_NEAR(snd.mixer().bus_volume(audio::Bus::Sfx), 0.05, 1e-6);
    CHECK_NEAR(snd.mixer().bus_volume(audio::Bus::Music), 0.03, 1e-6);
    CHECK_NEAR(snd.mixer().bus_volume(audio::Bus::Dialogue), 0.8, 1e-6);
    // Die Stimme läuft auf dem Bus Dialog: Dialog stumm schalten macht die Ausgabe still, SFX nicht.
    std::vector<int16_t> buf(2048 * 2);
    snd.mixer().render(buf.data(), 2048);
    int peak = 0;
    for (const int16_t s : buf) peak = std::max(peak, s < 0 ? -static_cast<int>(s) : static_cast<int>(s));
    CHECK(peak > 0);
    snd.set_dialogue(0.0f);
    snd.mixer().render(buf.data(), 2048);
    peak = 0;
    for (const int16_t s : buf) peak = std::max(peak, s < 0 ? -static_cast<int>(s) : static_cast<int>(s));
    CHECK_EQ(peak, 0);
    CHECK_EQ(ticks_until_finished(v), 38);
    CHECK(!sp.ducked());
    CHECK_NEAR(snd.mixer().bus_volume(audio::Bus::Sfx), 0.5, 1e-6);
    CHECK_NEAR(snd.mixer().bus_volume(audio::Bus::Music), 0.3, 1e-6);
    snd.shutdown();
}

TEST("audio: Voice Sprachdateien der Dialoge von C1M1A (Daten)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    const files::FileSystem fs(dir);
    audio::SoundSystem off;  // ohne Gerät: nur Längen
    audio::SoundSystemSpeech sp(off, fs, "eng");
    // STTH_DEF von C1M1A ab 0x57a728, 13 Abläufe zu 24 Byte (c1m1a_message_4e6b20 vergleicht bis 0x57a848).
    constexpr uint32_t kFirst = 0x57a728;
    constexpr int kCount = 13;
    int seen = 0;
    for (int i = 0; i < kCount; ++i) {
        const uint32_t at = kFirst + static_cast<uint32_t>(i) * 24;
        const audio::SpeechLine line{exe.i32(at), exe.i32(at + 4), exe.i32(at + 8)};
        const audio::SpeechLine end{exe.i32(at + 12), exe.i32(at + 16), exe.i32(at + 20)};
        CHECK(line.head >= 0);
        CHECK_EQ(end.head, audio::kSpeechEndHead);
        const audio::EffectDef* def = audio::effect_def(line.effect);
        REQUIRE(def != nullptr);
        CHECK((def->load_mask & 0x4000000u) != 0);  // Ladegruppe von C1M1A
        CHECK(fs.exists(def->path));
        const auto len = sp.length(line.effect);
        REQUIRE(len.has_value());
        CHECK(len->frames > 0);
        CHECK(len->rate > 0);
        const int64_t ticks = audio::speech_ticks(len->frames, len->rate);
        CHECK(ticks > 0);
        CHECK(ticks < 30 * 120);  // unter 2 Minuten
        // Ganzer Ablauf ohne Gerät: Länge plus Ausblenden.
        audio::Voice v(sp);
        const audio::SpeechLine lines[] = {line, end};
        v.play(i, "C1M1A", lines);
        const int64_t predicted = v.remaining_ticks();
        CHECK_EQ(ticks_until_finished(v, 30 * 200), static_cast<int>(predicted));
        ++seen;
    }
    CHECK_EQ(seen, kCount);
    // Hinter dem letzten Ablauf liegen andere Daten (Kamerapunkte als float), kein Kopf -1 an +12.
    CHECK(exe.i32(kFirst + kCount * 24 + 12) != audio::kSpeechEndHead);
}
