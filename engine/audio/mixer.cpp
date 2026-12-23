#include "audio/mixer.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace restta::audio {

namespace {

constexpr int kChunk = 1024;        // Frames je Mischdurchgang (Puffer acc_)
constexpr int kStreamChunk = 1024;  // Frames, die je read von einer StreamSource geholt werden
constexpr int kGainOne = 32768;     // Verstärkung 1,0 in Q15

float unit(float v) {  // 0..1, NaN wird 0 (wie die Lautstärke-Setzer des Originals, ton-video.md 3.7)
    if (!(v == v)) return 0.0f;
    return clamp(v, 0.0f, 1.0f);
}

int32_t to_q15(float g) {
    return static_cast<int32_t>(std::lround(unit(g) * static_cast<float>(kGainOne)));
}

// Lineare Interpolation in Ganzzahlen: w ist der Bruchteil in Q15 (0..32767). (b - a) * w passt in int32
// (65535 * 32767 < 2^31), >> rundet zur kleineren Zahl hin (arithmetisch, C++20).
inline int32_t interp(int32_t a, int32_t b, int32_t w) {
    return a + (((b - a) * w) >> 15);
}

}  // namespace

struct Mixer::Voice {
    VoiceId id = kNoVoice;
    bool active = false;
    bool done = false;  // ausgelaufen, Ende-Meldung steht noch aus
    std::shared_ptr<const PcmBuffer> pcm;
    std::shared_ptr<StreamSource> stream;
    int bus = 0;
    float volume = 1.0f;
    bool loop = false;
    float pan = 0.0f;
    bool positional = false;
    vec3 pos, velocity;
    float min_distance = 1.0f;
    int src_rate = 0;
    int src_channels = 1;
    uint64_t position = 0;  // Leseposition 32.32 in Frames (bei Strömen relativ zum Anfang von sbuf)
    // je render berechnet
    uint64_t step = 0;  // 32.32
    int32_t gain_l = 0, gain_r = 0, gain_mono = 0;
    // Strompuffer
    int16_t sbuf[(kStreamChunk + 2) * 2] = {};
    int sbuf_frames = 0;
    bool stream_end = false;
};

Mixer::Mixer()
    : voices_(std::make_unique<Voice[]>(kVoices)),
      acc_(std::make_unique<int32_t[]>(static_cast<size_t>(kChunk) * 2)),
      commands_(std::make_unique<SpscQueue<Command, kCommandCapacity>>()),
      returns_(std::make_unique<SpscQueue<Return, kReturnCapacity>>()) {}

Mixer::~Mixer() = default;

void Mixer::configure(int device_rate, int device_channels) {
    device_rate_ = device_rate > 0 ? device_rate : 44100;
    device_channels_ = device_channels == 1 ? 1 : 2;
}

// ---------------------------------------------------------------- Spielthread

void Mixer::flush_overflow() {
    size_t n = 0;
    while (n < overflow_.size() && commands_->push(overflow_[n])) ++n;
    if (n) overflow_.erase(overflow_.begin(), overflow_.begin() + static_cast<std::ptrdiff_t>(n));
}

void Mixer::send(Command& c) {
    flush_overflow();
    if (overflow_.empty() && commands_->push(c)) return;
    // Ton-Thread hängt hinterher: Reihenfolge halten, später nachschreiben (poll).
    if (overflow_.size() < kMaxOverflow) {
        overflow_.push_back(std::move(c));
    } else {
        ++dropped_;
    }
}

void Mixer::poll() {
    flush_overflow();
    Return r;
    while (returns_->pop(r)) {
        if (r.type == Ret::Ended) {
            const int i = voice_index(r.id);
            // Nur melden, wenn der Platz noch diese Stimme trägt; sonst wurde sie inzwischen gestoppt oder geraubt.
            if (i >= 0 && i < kVoices && slots_[static_cast<size_t>(i)].id == r.id) {
                slots_[static_cast<size_t>(i)].id = kNoVoice;
                ended_.push_back(r.id);
            }
        }
        r = Return{};  // Puffer und Strom hier im Spielthread freigeben
    }
}

std::vector<VoiceId> Mixer::take_ended() {
    poll();
    std::vector<VoiceId> out;
    out.swap(ended_);
    return out;
}

VoiceId Mixer::start(const VoiceStart& s) {
    poll();
    int rate = 0, channels = 0;
    if (s.stream) {
        rate = s.stream->rate();
        channels = s.stream->channels();
    } else if (s.pcm) {
        rate = s.pcm->rate;
        channels = s.pcm->channels;
    }
    if (rate <= 0 || (channels != 1 && channels != 2)) return kNoVoice;
    if (static_cast<unsigned>(s.bus) >= static_cast<unsigned>(kBusCount)) return kNoVoice;
    if (!overflow_.empty() || commands_->free_space() == 0) return kNoVoice;

    const int prio = clamp(s.priority, 0, 255);
    int index = -1;
    for (int i = 0; i < kVoices; ++i) {
        if (slots_[static_cast<size_t>(i)].id == kNoVoice) {
            index = i;
            break;
        }
    }
    if (index < 0) {
        // Raub: kleinste Priorität, bei Gleichstand die älteste; nur wenn sie nicht wichtiger ist als die neue.
        for (int i = 0; i < kVoices; ++i) {
            const Slot& c = slots_[static_cast<size_t>(i)];
            if (c.priority > prio) continue;
            if (index < 0) {
                index = i;
                continue;
            }
            const Slot& b = slots_[static_cast<size_t>(index)];
            if (c.priority < b.priority || (c.priority == b.priority && c.order < b.order)) index = i;
        }
        if (index < 0) return kNoVoice;
    }

    Slot& slot = slots_[static_cast<size_t>(index)];
    slot.generation = (slot.generation + 1) & 0x7ffff;  // 19 Bit, Bit 31 bleibt frei
    if (slot.generation == 0) slot.generation = 1;
    const VoiceId id = static_cast<VoiceId>((slot.generation << 12) | static_cast<uint32_t>(index));
    slot.id = id;
    slot.priority = prio;
    slot.order = next_order_++;

    Command c;
    c.type = CmdType::Start;
    c.id = id;
    c.start = s;
    c.start.priority = prio;
    c.start.volume = unit(s.volume);
    if (c.start.stream) c.start.pcm.reset();  // Strom hat Vorrang; Referenz hier im Spielthread lösen
    c.src_rate = rate;
    c.src_channels = channels;
    if (!commands_->push(c)) {  // kann nicht passieren (oben geprüft, nur ein Schreiber)
        slot.id = kNoVoice;
        return kNoVoice;
    }
    return id;
}

bool Mixer::playing(VoiceId id) const {
    const int i = voice_index(id);
    return i >= 0 && i < kVoices && slots_[static_cast<size_t>(i)].id == id;
}

int Mixer::active_voices() const {
    int n = 0;
    for (const Slot& s : slots_) n += s.id != kNoVoice ? 1 : 0;
    return n;
}

void Mixer::stop(VoiceId id) {
    if (!playing(id)) return;
    slots_[static_cast<size_t>(voice_index(id))].id = kNoVoice;
    Command c;
    c.type = CmdType::Stop;
    c.id = id;
    send(c);
}

void Mixer::stop_all() {
    for (Slot& s : slots_) s.id = kNoVoice;
    Command c;
    c.type = CmdType::StopAll;
    send(c);
}

void Mixer::set_voice_volume(VoiceId id, float volume) {
    if (!playing(id)) return;
    Command c;
    c.type = CmdType::Volume;
    c.id = id;
    c.value = unit(volume);
    send(c);
}

void Mixer::set_voice_spatial(VoiceId id, const vec3& pos, const vec3& velocity) {
    if (!playing(id)) return;
    Command c;
    c.type = CmdType::Spatial;
    c.id = id;
    c.pos = pos;
    c.velocity = velocity;
    send(c);
}

void Mixer::set_listener(const Listener& l) {
    Command c;
    c.type = CmdType::Listener;
    c.listener = l;
    send(c);
}

void Mixer::set_bus_volume(Bus b, float v) {
    const int i = static_cast<int>(b);
    if (i < 0 || i >= kBusCount) return;
    bus_volume_[i] = unit(v);
    Command c;
    c.type = CmdType::BusVolume;
    c.bus = i;
    c.value = bus_volume_[i];
    send(c);
}

void Mixer::set_master(float v) {
    master_ = unit(v);
    Command c;
    c.type = CmdType::Master;
    c.value = master_;
    send(c);
}

// ---------------------------------------------------------------- Ton-Thread

void Mixer::release_voice(Voice& v, bool natural) {
    Return r;
    r.type = natural ? Ret::Ended : Ret::Released;
    r.id = v.id;
    r.pcm = std::move(v.pcm);
    r.stream = std::move(v.stream);
    // Platz ist vorher geprüft (render); schlägt es trotzdem fehl, gibt r die Referenzen hier frei.
    returns_->push(r);
    v.pcm.reset();
    v.stream.reset();
    v.active = false;
    v.done = false;
    v.id = kNoVoice;
}

void Mixer::report_done() {
    for (int i = 0; i < kVoices; ++i) {
        Voice& v = voices_[static_cast<size_t>(i)];
        if (!v.active || !v.done) continue;
        if (returns_->free_space() == 0) return;  // nächstes render versucht es wieder, die Stimme schweigt solange
        release_voice(v, true);
    }
}

void Mixer::apply(Command& c) {
    switch (c.type) {
        case CmdType::Start: {
            const int i = voice_index(c.id);
            if (i < 0 || i >= kVoices) return;
            Voice& v = voices_[static_cast<size_t>(i)];
            if (v.active) release_voice(v, false);  // Raub oder Wiederbelegung
            const VoiceStart& s = c.start;
            v.id = c.id;
            v.active = true;
            v.done = false;
            v.stream = std::move(c.start.stream);
            v.pcm = std::move(c.start.pcm);  // start() hat pcm geleert, wenn ein Strom gesetzt ist
            v.bus = static_cast<int>(s.bus);
            v.volume = s.volume;
            v.loop = s.loop && !v.stream;
            v.pan = s.pan;
            v.positional = s.positional;
            v.pos = s.pos;
            v.velocity = s.velocity;
            v.min_distance = s.min_distance;
            v.src_rate = c.src_rate;
            v.src_channels = c.src_channels;
            v.position = 0;
            v.sbuf_frames = 0;
            v.stream_end = false;
            return;
        }
        case CmdType::Stop: {
            const int i = voice_index(c.id);
            if (i < 0 || i >= kVoices) return;
            Voice& v = voices_[static_cast<size_t>(i)];
            if (v.active && v.id == c.id) release_voice(v, false);
            return;
        }
        case CmdType::StopAll:
            for (int i = 0; i < kVoices; ++i) {
                Voice& v = voices_[static_cast<size_t>(i)];
                if (v.active) release_voice(v, false);
            }
            return;
        case CmdType::Volume:
        case CmdType::Spatial: {
            const int i = voice_index(c.id);
            if (i < 0 || i >= kVoices) return;
            Voice& v = voices_[static_cast<size_t>(i)];
            if (!v.active || v.id != c.id) return;
            if (c.type == CmdType::Volume) {
                v.volume = c.value;
            } else {
                v.pos = c.pos;
                v.velocity = c.velocity;
            }
            return;
        }
        case CmdType::Listener:
            mix_listener_ = c.listener;
            return;
        case CmdType::BusVolume:
            mix_bus_[c.bus] = c.value;
            return;
        case CmdType::Master:
            mix_master_ = c.value;
            return;
    }
}

void Mixer::prepare_voice(Voice& v) {
    float gain = v.volume * mix_bus_[v.bus] * mix_master_;
    float pan = v.pan;
    float pitch = 1.0f;
    if (v.positional) {
        const Spatial sp = compute_spatial(mix_listener_, v.pos, v.velocity, v.min_distance);
        gain *= sp.gain;
        pan = sp.pan;
        pitch = sp.pitch;
    }
    const PanGains pg = pan_gains(pan);
    v.gain_l = to_q15(gain * pg.left);
    v.gain_r = to_q15(gain * pg.right);
    v.gain_mono = to_q15(gain);
    if (pitch == 1.0f) {
        v.step = (static_cast<uint64_t>(v.src_rate) << 32) / static_cast<uint64_t>(device_rate_);
    } else {
        const double st = static_cast<double>(v.src_rate) / static_cast<double>(device_rate_) *
                          static_cast<double>(pitch) * 4294967296.0;
        v.step = st >= 1.0 ? static_cast<uint64_t>(st) : 1;
    }
    if (v.step == 0) v.step = 1;
}

void Mixer::mix_voice(Voice& v, int32_t* acc, int frames) {
    const int ch = v.src_channels;
    const bool stereo_out = device_channels_ == 2;
    const int32_t gl = v.gain_l, gr = v.gain_r, gm = v.gain_mono;
    const bool silent = stereo_out ? (gl == 0 && gr == 0) : gm == 0;

    const int16_t* data = nullptr;
    uint64_t total = 0;  // Frames im PcmBuffer
    if (v.pcm) {
        data = v.pcm->samples.data();
        total = v.pcm->frames();
    }

    const bool is_video = v.bus == static_cast<int>(Bus::Video);

    for (int k = 0; k < frames; ++k) {
        uint64_t i = v.position >> 32;
        uint64_t j = 0;
        if (v.stream) {
            // Nachladen, bis Frame i und i + 1 im Puffer liegen oder der Strom zu Ende ist.
            while (i + 1 >= static_cast<uint64_t>(v.sbuf_frames) && !v.stream_end) {
                const uint64_t drop = std::min<uint64_t>(i, static_cast<uint64_t>(v.sbuf_frames));
                if (drop) {
                    const int keep = v.sbuf_frames - static_cast<int>(drop);
                    std::memmove(v.sbuf, v.sbuf + static_cast<size_t>(drop) * static_cast<size_t>(ch),
                                 static_cast<size_t>(keep) * static_cast<size_t>(ch) * sizeof(int16_t));
                    v.sbuf_frames = keep;
                    v.position -= drop << 32;
                    i -= drop;
                }
                const int want = kStreamChunk + 2 - v.sbuf_frames;
                int got = v.stream->read(v.sbuf + v.sbuf_frames * ch, want);
                got = clamp(got, 0, want);
                if (got < want) v.stream_end = true;
                v.sbuf_frames += got;
            }
            if (i >= static_cast<uint64_t>(v.sbuf_frames)) {
                v.done = true;
                return;
            }
            data = v.sbuf;
            j = i + 1 < static_cast<uint64_t>(v.sbuf_frames) ? i + 1 : i;
        } else {
            if (i >= total) {
                if (!v.loop || total == 0) {
                    v.done = true;
                    return;
                }
                v.position %= total << 32;
                i = v.position >> 32;
            }
            j = i + 1 < total ? i + 1 : (v.loop ? 0 : i);
        }
        if (is_video) video_frames_.fetch_add(1, std::memory_order_relaxed);
        if (!silent) {
            const int32_t w = static_cast<int32_t>((v.position >> 17) & 0x7fff);
            const int16_t* a = data + static_cast<size_t>(i) * static_cast<size_t>(ch);
            const int16_t* b = data + static_cast<size_t>(j) * static_cast<size_t>(ch);
            if (is_video) {  // one writer (the audio thread), so load and store are enough
                const int32_t loud = std::max(std::abs(int32_t{a[0]}), std::abs(int32_t{a[ch - 1]}));
                const int32_t gain = stereo_out ? std::max(gl, gr) : gm;
                const int peak = static_cast<int>((loud * gain) >> 15);
                if (peak > video_peak_.load(std::memory_order_relaxed)) video_peak_.store(peak);
            }
            if (ch == 1) {
                const int32_t s = interp(a[0], b[0], w);
                if (stereo_out) {
                    acc[2 * k] += (s * gl) >> 15;
                    acc[2 * k + 1] += (s * gr) >> 15;
                } else {
                    acc[k] += (s * gm) >> 15;
                }
            } else {
                const int32_t l = interp(a[0], b[0], w);
                const int32_t r = interp(a[1], b[1], w);
                if (stereo_out) {
                    acc[2 * k] += (l * gl) >> 15;
                    acc[2 * k + 1] += (r * gr) >> 15;
                } else {
                    acc[k] += (((l + r) >> 1) * gm) >> 15;
                }
            }
        }
        v.position += v.step;
    }
}

void Mixer::render(int16_t* out, int frames) {
    if (!out || frames <= 0) return;
    // Befehle übernehmen. Jeder Befehl schickt höchstens kVoices Rückmeldungen (StopAll); ist dafür kein Platz,
    // bleiben die übrigen Befehle bis zum nächsten render liegen, damit nie eine Rückmeldung verloren geht.
    Command c;
    while (returns_->free_space() > static_cast<uint32_t>(kVoices) && commands_->pop(c)) {
        apply(c);
        c = Command{};
    }
    report_done();
    for (int i = 0; i < kVoices; ++i) {
        Voice& v = voices_[static_cast<size_t>(i)];
        if (v.active && !v.done) prepare_voice(v);
    }

    const int ch = device_channels_;
    int32_t* acc = acc_.get();
    for (int done = 0; done < frames;) {
        const int n = std::min(kChunk, frames - done);
        std::memset(acc, 0, static_cast<size_t>(n) * static_cast<size_t>(ch) * sizeof(int32_t));
        for (int i = 0; i < kVoices; ++i) {
            Voice& v = voices_[static_cast<size_t>(i)];
            if (v.active && !v.done) mix_voice(v, acc, n);
        }
        int16_t* o = out + static_cast<size_t>(done) * static_cast<size_t>(ch);
        for (int k = 0; k < n * ch; ++k) o[k] = static_cast<int16_t>(clamp<int32_t>(acc[k], -32768, 32767));
        done += n;
    }
    report_done();
}

}  // namespace restta::audio
