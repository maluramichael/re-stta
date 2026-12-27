// Software-Mischer: 56 Stimmen, vier Busse mit Master, Priorität und Kanalraub, Schleife, lineares Resampling auf die
// Geräterate, Ströme über StreamSource, Ausgabe int16 verschränkt. Spezifikation: docs/engine/ton-video.md 3.4, 3.7,
// 4.2, 4.3 (Paket T5).
//
// Threads (architektur.md 6): Der Mischer hat zwei Seiten.
//   Spielthread: start, stop, stop_all, set_*, poll, take_ended, playing. Er führt einen Spiegel der 56 Plätze
//     (aktuelle VoiceId, Priorität, Startreihenfolge), vergibt darüber die VoiceId sofort und entscheidet den Raub.
//   Ton-Thread: nur render (Rückruf von platform::AudioDevice).
// Dazwischen zwei Ringpuffer mit std::atomic, je ein Schreiber und ein Leser: Befehle Spielthread -> Ton-Thread,
// Rückmeldungen Ton-Thread -> Spielthread. Kein std::mutex, kein std::thread (ton-video.md offene Frage 6); den
// Ton-Thread besitzt die Plattform. configure() nur, solange render nicht läuft.
//
// Ende-Meldungen: take_ended liefert nur natürlich ausgelaufene Stimmen (Sample zu Ende ohne Schleife, Strom zu Ende),
// und nur, wenn der Platz noch dieselbe VoiceId trägt. Gestoppte und geraubte Stimmen melden nichts: Wer stop ruft,
// weiß es selbst, und einen Raub erkennt der Aufrufer am Index der neuen VoiceId, so wie 0x4f4910 vor dem Belegen
// eines Index sample_stop_4f4c70 auf den alten Eintrag desselben Index ruft (Ende-Nachricht 0x1413 dort).
//
// Speicher: Puffer und Ströme werden als shared_ptr übergeben. Der Ton-Thread gibt seine Referenzen nie selbst frei,
// sondern schickt sie über die Rückmeldungen zurück; freigegeben wird im Spielthread (poll).
#pragma once

#include "audio/pcm.h"
#include "audio/spatial.h"
#include "core/math.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

namespace restta::audio {

// Ringpuffer für genau einen Schreiber und einen Leser. N Zweierpotenz. Kein Zugriff auf das System.
// head_ und tail_ liegen auf eigenen Cache-Zeilen; die dafür nötige Auffüllung ist gewollt (MSVC-Warnung C4324).
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4324)
#endif
template <typename T, uint32_t N>
class SpscQueue {  // NOLINT(clang-analyzer-optin.performance.Padding): own cache lines on purpose
    static_assert(N >= 2 && (N & (N - 1)) == 0, "N muss eine Zweierpotenz sein");
    static_assert(std::atomic<uint32_t>::is_always_lock_free, "Ringpuffer braucht sperrfreie Atomics");

public:
    // Schreiber: false, wenn voll (dann bleibt v unverändert).
    bool push(T& v) {
        const uint32_t head = head_.load(std::memory_order_relaxed);
        const uint32_t tail = tail_.load(std::memory_order_acquire);
        if (head - tail >= N) return false;
        slots_[head & (N - 1)] = std::move(v);
        head_.store(head + 1, std::memory_order_release);
        return true;
    }
    // Leser: false, wenn leer.
    bool pop(T& out) {
        const uint32_t tail = tail_.load(std::memory_order_relaxed);
        const uint32_t head = head_.load(std::memory_order_acquire);
        if (head == tail) return false;
        out = std::move(slots_[tail & (N - 1)]);
        tail_.store(tail + 1, std::memory_order_release);
        return true;
    }
    // Belegte Plätze (vom Schreiber gesehen eine Obergrenze, vom Leser eine Untergrenze).
    uint32_t size() const { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    // Freie Plätze, nur vom Schreiber verlässlich (untere Grenze).
    uint32_t free_space() const { return N - size(); }
    static constexpr uint32_t capacity() { return N; }

private:
    std::array<T, N> slots_{};
    alignas(64) std::atomic<uint32_t> head_{0};  // nur der Schreiber ändert
    alignas(64) std::atomic<uint32_t> tail_{0};  // nur der Leser ändert
};
#ifdef _MSC_VER
#pragma warning(pop)
#endif

// Tonquelle, die stückweise liefert (Musikstrom T6, Videoton T11). Wird nur im Ton-Thread gelesen: read darf keine
// Datei öffnen, nicht sperren und nicht blockieren. rate() und channels() fragt start() im Spielthread ab und müssen
// über die Lebensdauer gleich bleiben. Schleifen erledigt die Quelle selbst (VoiceStart::loop gilt nur für PcmBuffer).
// Besitz: Nach start() gehört die Quelle dem Ton-Thread, bis die Stimme endet. Wann er zuletzt liest, erfährt der
// Spielthread nicht (die zurückgeschickte Referenz verfällt still in poll). Der Spielthread darf eine gestartete
// Quelle darum nie mehr anfassen (kein Spulen, kein Zurücksetzen); ein Neustart, z.B. derselbe Musikplatz, braucht
// eine neue Instanz.
class StreamSource {
public:
    virtual ~StreamSource() = default;
    virtual int rate() const = 0;      // Hz, > 0
    virtual int channels() const = 0;  // 1 oder 2
    // Schreibt höchstens max_frames Frames verschränkt nach out; weniger als max_frames heißt Ende des Stroms.
    virtual int read(int16_t* out, int max_frames) = 0;

protected:
    StreamSource() = default;
    StreamSource(const StreamSource&) = default;
    StreamSource& operator=(const StreamSource&) = default;
    StreamSource(StreamSource&&) = default;
    StreamSource& operator=(StreamSource&&) = default;
};

enum class Bus : uint8_t { Sfx, Dialogue, Music, Video };
constexpr int kBusCount = 4;

// Gruppen des Originals (ton-video.md 3.7): SFX 0x5b86d8, Musik 0x5b9f64, Dialog 0x5b86dc, Master 0x5b92ac.
// Video ist neu (ton-video.md 3.9.4). Der Mischer startet alle mit 1,0; die Vorgaben der Optionen (Musik 0,3,
// Dialog 0,8) setzt SoundSystem.

struct VoiceStart {
    std::shared_ptr<const PcmBuffer> pcm;  // entweder pcm ...
    std::shared_ptr<StreamSource> stream;  // ... oder stream (stream hat Vorrang, wenn beide gesetzt)
    Bus bus = Bus::Sfx;
    float volume = 1.0f;  // 0..1, Grundlautstärke des Eintrags (Spalte 2 / 255)
    int priority = 128;   // 0..255, größer ist wichtiger (Schleifen 230, Hintergrund 50; ton-video.md 3.4)
    bool loop = false;    // nur für pcm: ganzes Sample endlos (Modus-Bit 2, ton-video.md 2.4)
    float pan = 0.0f;     // nur ohne positional: -1 links .. +1 rechts
    bool positional = false;
    vec3 pos;
    vec3 velocity;
    float min_distance = 1.0f;  // Spalte 3 der sounddef.txt
};

// Index in den unteren 12 Bit (< kVoices) und Generation darüber, wie das FMOD-Handle, dessen Index 0x4f4910 mit
// handle & 0xfff bildet. Immer >= 0 für eine gültige Stimme, -1 für keine.
using VoiceId = int32_t;
constexpr VoiceId kNoVoice = -1;
constexpr int kVoices = 56;  // Kanaltabelle 0x5cdd60, 56 Einträge zu 0x4c Byte
constexpr int voice_index(VoiceId id) {
    return id < 0 ? -1 : static_cast<int>(id & 0xfff);
}

// What the audio thread really mixed on the video bus: device frames with a video voice and the loudest sample after
// all volumes (0 with a volume of zero).
struct MixedVideo {
    uint64_t frames = 0;
    int peak = 0;
};

class Mixer {
public:
    Mixer();
    ~Mixer();
    Mixer(const Mixer&) = delete;
    Mixer& operator=(const Mixer&) = delete;
    Mixer(Mixer&&) = delete;
    Mixer& operator=(Mixer&&) = delete;

    // Geräterate (Hz) und Kanäle (1 oder 2). Vorgabe 44100 stereo. Nur aufrufen, solange render nicht läuft.
    void configure(int device_rate, int device_channels);
    int device_rate() const { return device_rate_; }
    int device_channels() const { return device_channels_; }

    // Spielthread
    // Startet eine Stimme. Freier Platz zuerst (kleinster Index); sonst wird die Stimme mit der kleinsten Priorität
    // geraubt, wenn diese nicht größer als die neue ist, bei Gleichstand die älteste. Annahme nach FMOD-3-Doku
    // (FSOUND_FREE, ton-video.md 3.4), das Verhalten bei Gleichstand ist nicht gemessen (offene Frage 7.4).
    // kNoVoice: kein Platz, ungültige Quelle oder Befehlspuffer voll.
    VoiceId start(const VoiceStart& s);
    void stop(VoiceId id);
    void stop_all();  // 0x4f4d60 stoppt alle 56
    // Stand des Spiegels: läuft, bis stop, Raub oder eine von poll abgeholte Ende-Meldung.
    bool playing(VoiceId id) const;
    bool bus_busy(Bus b) const {
        return std::ranges::any_of(slots_, [b](const Slot& s) { return s.id != kNoVoice && s.bus == b; });
    }
    int active_voices() const;
    void set_voice_volume(VoiceId id, float volume);
    void set_voice_spatial(VoiceId id, const vec3& pos, const vec3& velocity);
    void set_listener(const Listener& l);
    void set_bus_volume(Bus b, float v);  // 0..1, NaN wird 0 (wie die Setzer 0x4f5620, 0x4f56a0, 0x4f5770)
    float bus_volume(Bus b) const { return bus_volume_[static_cast<int>(b)]; }
    void set_master(float v);  // 0..1
    float master() const { return master_; }

    // Holt Rückmeldungen ab, gibt zurückgeschickte Puffer frei, schreibt liegengebliebene Befehle nach.
    // Einmal je Tick aufrufen (start ruft es auch).
    void poll();
    // Natürlich beendete Stimmen seit dem letzten Aufruf (ruft poll), in der Reihenfolge des Ton-Threads.
    std::vector<VoiceId> take_ended();
    // Befehle, die wegen vollem Überlauf verworfen wurden (nur, wenn der Ton-Thread lange nicht rendert).
    uint64_t dropped_commands() const { return dropped_; }

    // Returns the video bus counters and resets them.
    MixedVideo take_mixed_video() { return {video_frames_.exchange(0), video_peak_.exchange(0)}; }

    // Ton-Thread
    // Übernimmt alle anstehenden Befehle, mischt frames Frames (device_channels() verschränkt) nach out.
    // Gleiche Befehlsfolge und gleiche render-Aufrufe ergeben bitgleich dieselben Samples.
    void render(int16_t* out, int frames);

private:
    enum class CmdType : uint8_t { Start, Stop, StopAll, Volume, Spatial, Listener, BusVolume, Master };
    struct Command {
        CmdType type = CmdType::Stop;
        VoiceId id = kNoVoice;
        int bus = 0;
        float value = 0.0f;
        vec3 pos, velocity;
        Listener listener;
        VoiceStart start;
        int src_rate = 0, src_channels = 0;
    };
    enum class Ret : uint8_t { Ended, Released };
    struct Return {
        Ret type = Ret::Released;
        VoiceId id = kNoVoice;
        std::shared_ptr<const PcmBuffer> pcm;
        std::shared_ptr<StreamSource> stream;
    };
    struct Slot {  // Spiegel im Spielthread
        VoiceId id = kNoVoice;
        uint32_t generation = 0;
        int priority = 0;
        uint64_t order = 0;
        Bus bus = Bus::Sfx;
    };
    struct Voice;  // Zustand im Ton-Thread (mixer.cpp)

    static constexpr uint32_t kCommandCapacity = 1024;
    static constexpr uint32_t kReturnCapacity = 2048;  // > kCommandCapacity + kVoices: Meldungen gehen nie verloren
    static constexpr size_t kMaxOverflow = 16384;

    void send(Command& c);
    void flush_overflow();
    // Freier Platz oder Raubopfer für eine Stimme der Priorität prio, -1 ohne Platz.
    int pick_slot(int prio) const;
    void apply(Command& c);
    Voice* voice_slot(VoiceId id);
    void start_voice(Command& c);
    void update_voice(const Command& c);
    void release_voice(Voice& v, Ret type);
    void report_done();
    void prepare_voice(Voice& v);
    void mix_voice(Voice& v, int32_t* acc, int frames);

    int device_rate_ = 44100;
    int device_channels_ = 2;

    // Spielthread
    std::array<Slot, kVoices> slots_{};
    uint64_t next_order_ = 1;
    float bus_volume_[kBusCount] = {1.0f, 1.0f, 1.0f, 1.0f};
    float master_ = 1.0f;
    std::vector<Command> overflow_;
    std::vector<VoiceId> ended_;
    uint64_t dropped_ = 0;

    // Ton-Thread
    std::atomic<uint64_t> video_frames_{0};  // written by render, read and reset by take_mixed_video
    std::atomic<int> video_peak_{0};
    std::unique_ptr<Voice[]> voices_;
    float mix_bus_[kBusCount] = {1.0f, 1.0f, 1.0f, 1.0f};
    float mix_master_ = 1.0f;
    Listener mix_listener_;
    std::unique_ptr<int32_t[]> acc_;

    // Auf dem Heap, damit ein Mixer auch auf dem Stapel Platz hat (Befehle sind einige hundert Byte groß).
    std::unique_ptr<SpscQueue<Command, kCommandCapacity>> commands_;
    std::unique_ptr<SpscQueue<Return, kReturnCapacity>> returns_;
};

}  // namespace restta::audio
