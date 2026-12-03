// Filmspieler (Kopf in movie_player.h, Paket w7-film).
//
// Ablauf: open liest Kopf und Index über AviFile (nur Kopf und Index, Chunks einzeln), sucht den Videostrom "IV50" und
// einen Tonstrom (PCM 16 Bit oder MS ADPCM 4 Bit) und füllt den Ton für die erste Zeit vor. advance rückt die Zeit vor,
// dekodiert alle fälligen Bilder in Dateireihenfolge (auch die, die nicht gezeigt werden: Zwischenbilder bauen auf
// ihren Vorgängern auf), rechnet nur das letzte davon nach RGBA um und füllt den Tonstrom bis (Zeit + kAudioLead) vor.
//
// Original (ton-video.md 3.8): Die D3D.dll spielt über DirectShow (video_stream_open_10015250, AMMultiMediaStream);
// mit Flag 8 (kein eigener Thread, gesetzt vom Filmbildschirm 0x52d1a0) holt video_frame_update_10015580 je Takt ein
// Bild per IDirectDrawStreamSample::Update. Ob Update dort auf die Zeit des Bildes wartet (Uhr des Ton-Renderers), ist
// nicht geprüft (vermutet: ja, DirectShow taktet nach der Uhr des Graphen). Hier gilt die Zeit von außen (advance).
// Am Ende des Videostroms (MS_S_ENDOFSTREAM) stoppt 0x10015800 den ganzen Strom, also auch den Ton: Der Film endet mit
// dem letzten Bild, nicht mit dem Ton.
//
// Ton: Ein eigener Ringpuffer für int16-Frames (ein Schreiber im Spielthread, ein Leser im Ton-Thread, nur Atomics).
// Er gehört der Tonquelle (shared_ptr), nicht dem Spieler, weil der Mischer die Quelle bis zu poll() über das Ende des
// Spielers hinaus halten darf. Koeffizienten des MS ADPCM aus strf: video::WaveFormat::coefs[i][0] ist c1 (Gewicht des
// jüngeren Samples), coefs[i][1] ist c2, genau wie audio::adpcm::Coef{c1, c2} (Frage aus Welle 2, architektur.md 14);
// ohne Koeffizienten im strf der Standardsatz.
#include "video/movie_player.h"

#include "audio/adpcm.h"
#include "core/log.h"
#include "video/avi.h"
#include "video/indeo5.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <utility>
#include <vector>

namespace restta::video {

namespace {

// Ton, der voraus im Ringpuffer liegen soll (mindestens 0,5 s laut Auftrag); 1 s deckt auch den Kopf eines
// Abspielgeräts mit großen Puffern.
constexpr double kAudioLead = 1.0;
// Platz im Ringpuffer in Frames (Zweierpotenz): 2,97 s bei 44 100 Hz, 512 KB bei Stereo.
constexpr uint32_t kRingFrames = 1u << 17;
// Toleranz für fällige Bilder und das Ende: aufaddierte Zeitschritte (1/30 s als float) liegen sonst knapp neben
// den Bildgrenzen.
constexpr double kTimeEpsilon = 1e-6;
// Größe eines Bildes, die der Spieler annimmt (Indeo 5 kennt nichts Größeres; Schutz vor kaputten Köpfen).
constexpr int kMaxSide = 4096;

// Tonquelle mit Ringpuffer. read läuft im Ton-Thread, alles andere im Spielthread.
class MovieAudio final : public audio::StreamSource {
public:
    MovieAudio(int rate, int channels)
        : rate_(rate), channels_(channels), ring_(new int16_t[static_cast<size_t>(kRingFrames) * channels]) {}

    int rate() const override { return rate_; }
    int channels() const override { return channels_; }

    // Ton-Thread. Fehlt Ton, der noch kommen soll, wird mit Stille aufgefüllt: Ein kurzes Lesen hieße für den Mischer
    // Ende des Stroms (audio/mixer.h). Kurz liest nur, wer nach dem letzten Ton fragt; nach close immer 0 Frames.
    int read(int16_t* out, int max_frames) override {
        if (max_frames <= 0 || closed_.load(std::memory_order_acquire)) return 0;
        const bool done = done_.load(std::memory_order_acquire);  // vor head lesen: danach ist head endgültig
        const uint32_t tail = tail_.load(std::memory_order_relaxed);
        const uint32_t head = head_.load(std::memory_order_acquire);
        const uint32_t avail = head - tail;
        const uint32_t n = std::min(avail, static_cast<uint32_t>(max_frames));
        copy_out(tail, n, out);
        tail_.store(tail + n, std::memory_order_release);
        if (n == static_cast<uint32_t>(max_frames) || done) return static_cast<int>(n);
        // ABWEICHUNG: Unterlauf (Spielthread kam nicht nach) wird Stille statt Ende; DirectShow hätte gewartet.
        std::memset(out + static_cast<size_t>(n) * channels_, 0,
                    static_cast<size_t>(max_frames - static_cast<int>(n)) * channels_ * sizeof(int16_t));
        return max_frames;
    }

    // Spielthread: höchstens frames Frames anhängen; liefert die angehängten.
    uint32_t push(const int16_t* src, uint32_t frames) {
        const uint32_t head = head_.load(std::memory_order_relaxed);
        const uint32_t tail = tail_.load(std::memory_order_acquire);
        const uint32_t n = std::min(frames, kRingFrames - (head - tail));
        const uint32_t first = std::min(n, kRingFrames - (head & (kRingFrames - 1)));
        const size_t ch = static_cast<size_t>(channels_);
        std::memcpy(&ring_[(head & (kRingFrames - 1)) * ch], src, first * ch * sizeof(int16_t));
        if (n > first) std::memcpy(&ring_[0], src + first * ch, (n - first) * ch * sizeof(int16_t));
        head_.store(head + n, std::memory_order_release);
        return n;
    }
    // Kein weiterer Ton: Der Leser liefert den Rest und dann kurz.
    void finish() { done_.store(true, std::memory_order_release); }
    // Spieler zerstört: ab sofort 0 Frames.
    void close() { closed_.store(true, std::memory_order_release); }

private:
    void copy_out(uint32_t tail, uint32_t n, int16_t* out) const {
        const uint32_t first = std::min(n, kRingFrames - (tail & (kRingFrames - 1)));
        const size_t ch = static_cast<size_t>(channels_);
        std::memcpy(out, &ring_[(tail & (kRingFrames - 1)) * ch], first * ch * sizeof(int16_t));
        if (n > first) std::memcpy(out + first * ch, &ring_[0], (n - first) * ch * sizeof(int16_t));
    }

    const int rate_;
    const int channels_;
    std::unique_ptr<int16_t[]> ring_;
    std::atomic<uint32_t> head_{0};  // nur der Spielthread ändert
    std::atomic<uint32_t> tail_{0};  // nur der Ton-Thread ändert
    std::atomic<bool> done_{false};
    std::atomic<bool> closed_{false};
};

enum class AudioCodec : uint8_t { None, Pcm16, MsAdpcm };

}  // namespace

struct MoviePlayer::Impl {
    explicit Impl(AviFile f, int width, int height) : file(std::move(f)), decoder(width, height) {}

    AviFile file;
    MovieInfo info;
    int video_stream = -1;
    double fps = 0.0;
    Indeo5Decoder decoder;
    std::vector<uint8_t> chunk;  // Lesepuffer für Chunks
    std::vector<uint8_t> rgba;   // leer bis zum ersten Bild
    double time = 0.0;
    int next_frame = 0;   // nächstes zu dekodierendes Bild
    int frame_index = -1; // Bild in rgba
    int decode_errors = 0;

    // Ton
    AudioCodec codec = AudioCodec::None;
    int audio_stream = -1;
    size_t next_audio_chunk = 0;
    int block_align = 0;
    int samples_per_block = 0;
    std::vector<audio::adpcm::Coef> coefs;
    std::shared_ptr<MovieAudio> source;
    std::vector<int16_t> pending;  // dekodiert, noch nicht im Ringpuffer
    size_t pending_pos = 0;        // in Frames
    uint64_t queued = 0;           // in den Ringpuffer gelegte Frames je Kanal
    bool audio_finished = false;   // finish() gerufen
    bool bad_block_logged = false;

    bool finished() const {
        return next_frame >= info.frame_count && time + kTimeEpsilon >= info.seconds;
    }

    // Zahl der Bilder, deren Anfang bis time liegt (Bild i beginnt bei i / fps).
    int due_frames() const {
        const double f = std::floor(time * fps + kTimeEpsilon) + 1.0;
        if (f <= 0.0) return 0;
        return f >= static_cast<double>(info.frame_count) ? info.frame_count : static_cast<int>(f);
    }

    // Dekodiert Bild i; true, wenn danach ein anderes Bild im Dekoder liegt.
    bool decode_frame(int i) {
        const size_t n = static_cast<size_t>(i);
        const AviChunk* c = file.chunk(video_stream, n);
        if (!c) {
            ++decode_errors;  // Index kürzer als strh length: Bild fehlt, das letzte bleibt
            return false;
        }
        const Status read = file.read_chunk(*c, chunk);
        if (!read.ok()) {
            if (decode_errors < 5) log::warn("Film %s Bild %d: %s", info.path.c_str(), i, read.error().c_str());
            ++decode_errors;
            return false;
        }
        const Result<Indeo5Frame> r = decoder.decode(chunk);
        if (!r.ok()) {
            if (decode_errors < 5) log::warn("Film %s Bild %d: %s", info.path.c_str(), i, r.error().c_str());
            ++decode_errors;
            return false;
        }
        frame_index = i;
        return r->changed;
    }

    // Bild im Dekoder nach rgba; false, wenn es nicht passt (rgba bleibt beim letzten Bild).
    bool convert() {
        const YuvFrame& f = decoder.frame();
        if (f.width != info.width || f.height != info.height) {
            // Größe im GOP-Kopf weicht vom AVI-Kopf ab: rgba() bleibt beim letzten passenden Bild.
            if (decode_errors < 5)
                log::warn("Film %s: Bildgröße %dx%d statt %dx%d", info.path.c_str(), f.width, f.height, info.width,
                          info.height);
            ++decode_errors;
            return false;
        }
        rgba.resize(static_cast<size_t>(info.width) * static_cast<size_t>(info.height) * 4u);
        return yuv410_to_rgba(f, rgba, static_cast<size_t>(info.width) * 4u);
    }

    // Ein Ton-Chunk nach pending (pending ist leer).
    void decode_audio_chunk() {
        const AviChunk* c = file.chunk(audio_stream, next_audio_chunk++);
        pending.clear();
        pending_pos = 0;
        if (!c) return;
        const Status read = file.read_chunk(*c, chunk);
        if (!read.ok()) {
            log::warn("Film %s Ton-Chunk %zu: %s", info.path.c_str(), next_audio_chunk - 1, read.error().c_str());
            return;
        }
        const int ch = info.audio_channels;
        if (codec == AudioCodec::Pcm16) {
            const size_t frames = chunk.size() / (2u * static_cast<size_t>(ch));
            pending.resize(frames * static_cast<size_t>(ch));
            for (size_t i = 0; i < pending.size(); ++i)
                pending[i] = static_cast<int16_t>(static_cast<uint16_t>(chunk[2 * i] | (chunk[2 * i + 1] << 8)));
            return;
        }
        // MS ADPCM: Chunk aus ganzen Blöcken zu block_align (der Rest ist ein gekürzter letzter Block).
        const size_t align = static_cast<size_t>(block_align);
        for (size_t pos = 0; pos < chunk.size(); pos += align) {
            const size_t size = std::min(align, chunk.size() - pos);
            const int cap = std::min(samples_per_block, audio::adpcm::frames_in_block(size, ch));
            if (cap <= 0) continue;
            const size_t at = pending.size();
            pending.resize(at + static_cast<size_t>(cap) * static_cast<size_t>(ch));
            const int got = audio::adpcm::decode_block(&chunk[pos], size, ch, samples_per_block, coefs.data(),
                                                       static_cast<int>(coefs.size()), &pending[at], cap);
            if (got == audio::adpcm::kBadBlock) {
                // Kaputter Block wird Stille wie in decode_wav ("wav-bad-block").
                std::fill(pending.begin() + static_cast<std::ptrdiff_t>(at), pending.end(), int16_t{0});
                if (!bad_block_logged) log::warn("Film %s: kaputter ADPCM-Block, Stille", info.path.c_str());
                bad_block_logged = true;
            } else {
                pending.resize(at + static_cast<size_t>(got) * static_cast<size_t>(ch));
            }
        }
    }

    // Tonstrom bis (Zeit + kAudioLead) füllen, so weit der Ringpuffer Platz hat. Nach dem letzten Bild nur noch bis
    // zum Ende des Films (auch nach einem großen Zeitsprung vollständig), dann Ende des Stroms: Der Film endet mit dem
    // letzten Bild, weil 0x10015800 am Ende des Videostroms den ganzen Strom stoppt.
    void fill_audio() {
        if (!source || audio_finished) return;
        const size_t ch = static_cast<size_t>(info.audio_channels);
        const bool end = finished();
        const double horizon = end ? info.seconds : time + kAudioLead;
        const double want = horizon * static_cast<double>(info.audio_rate);
        for (;;) {
            const size_t left = pending.size() / ch - pending_pos;
            if (left > 0) {
                const uint32_t n = source->push(&pending[pending_pos * ch], static_cast<uint32_t>(left));
                pending_pos += n;
                queued += n;
                if (n < left) return;  // Ringpuffer voll, Rest beim nächsten Aufruf
            }
            if (static_cast<double>(queued) >= want) {
                if (!end) return;
                break;
            }
            if (next_audio_chunk >= file.chunk_count(audio_stream)) break;
            decode_audio_chunk();
        }
        source->finish();
        audio_finished = true;
    }
};

MoviePlayer::MoviePlayer() = default;
MoviePlayer::~MoviePlayer() {
    if (impl_ && impl_->source) impl_->source->close();
}
MoviePlayer::MoviePlayer(MoviePlayer&&) noexcept = default;
MoviePlayer& MoviePlayer::operator=(MoviePlayer&& other) noexcept {
    if (this != &other) {
        if (impl_ && impl_->source) impl_->source->close();
        impl_ = std::move(other.impl_);
    }
    return *this;
}

Result<MoviePlayer> MoviePlayer::open(const files::FileSystem& fs, std::string_view path) {
    const std::string name(path);
    Result<AviFile> file = AviFile::open(fs, path);
    if (!file.ok()) return Error{name + ": " + file.error()};

    int vs = -1;
    for (const AviStream& s : file->streams()) {
        if (s.type != StreamType::Video) continue;
        if (s.handler == fourcc("IV50") || (s.video && s.video->compression == fourcc("IV50"))) {
            vs = s.number;
            break;
        }
    }
    if (vs < 0) return Error{name + ": kein Videostrom IV50"};
    const AviStream& v = file->streams()[static_cast<size_t>(vs)];
    if (!v.video) return Error{name + ": Videostrom ohne Format (strf)"};
    const int width = v.video->width;
    const int height = v.video->height < 0 ? -v.video->height : v.video->height;
    if (width <= 0 || height <= 0 || width > kMaxSide || height > kMaxSide)
        return Error{name + ": Bildgröße " + std::to_string(width) + "x" + std::to_string(height) + " unbrauchbar"};
    if (v.rate == 0 || v.scale == 0) return Error{name + ": Bildtakt fehlt (strh rate/scale)"};
    const double fps = static_cast<double>(v.rate) / static_cast<double>(v.scale);
    const int frame_count = static_cast<int>(std::min<uint32_t>(v.length, 0x7fffffffu));

    MoviePlayer p;
    p.impl_ = std::make_unique<Impl>(file.take(), width, height);
    Impl& m = *p.impl_;
    m.video_stream = vs;
    m.fps = fps;
    m.info.path = name;
    m.info.width = width;
    m.info.height = height;
    m.info.frames_per_second = fps;
    m.info.frame_count = frame_count;
    m.info.seconds = static_cast<double>(frame_count) / fps;

    // Ton: erster Tonstrom mit PCM 16 Bit oder MS ADPCM 4 Bit, 1 oder 2 Kanäle; sonst ohne Ton.
    const int as = m.file.find_stream(StreamType::Audio);
    if (as >= 0) {
        const AviStream& a = m.file.streams()[static_cast<size_t>(as)];
        const WaveFormat* w = a.audio ? &*a.audio : nullptr;
        const bool channels_ok = w && (w->channels == 1 || w->channels == 2) && w->sample_rate > 0;
        if (channels_ok && w->format_tag == kWaveFormatPcm && w->bits_per_sample == 16) {
            m.codec = AudioCodec::Pcm16;
        } else if (channels_ok && w->format_tag == kWaveFormatMsAdpcm && w->bits_per_sample == 4 &&
                   w->samples_per_block > 0 &&
                   audio::adpcm::frames_in_block(w->block_align, w->channels) > 0) {
            m.codec = AudioCodec::MsAdpcm;
            m.block_align = w->block_align;
            m.samples_per_block = w->samples_per_block;
            if (w->coef_count > 0) {
                for (int i = 0; i < w->coef_count; ++i)
                    m.coefs.push_back(audio::adpcm::Coef{w->coefs[i][0], w->coefs[i][1]});
            } else {
                m.coefs.assign(audio::adpcm::kStandardCoefs.begin(), audio::adpcm::kStandardCoefs.end());
            }
        } else {
            log::warn("Film %s: Tonformat %u (%u Bit, %u Kanäle) nicht unterstützt, ohne Ton", name.c_str(),
                      w ? w->format_tag : 0u, w ? w->bits_per_sample : 0u, w ? w->channels : 0u);
        }
        if (m.codec != AudioCodec::None) {
            m.audio_stream = as;
            m.info.audio_rate = static_cast<int>(w->sample_rate);
            m.info.audio_channels = w->channels;
            m.source = std::make_shared<MovieAudio>(m.info.audio_rate, m.info.audio_channels);
            m.fill_audio();  // Vorlauf, bevor der Mischer zum ersten Mal liest
        }
    }
    return Result<MoviePlayer>(std::move(p));
}

const MovieInfo& MoviePlayer::info() const { return impl_->info; }

bool MoviePlayer::advance(double seconds) {
    Impl& m = *impl_;
    if (seconds > 0.0 && std::isfinite(seconds)) m.time += seconds;
    const int due = m.due_frames();
    bool changed = false;
    while (m.next_frame < due) {
        if (m.decode_frame(m.next_frame)) changed = true;
        ++m.next_frame;
    }
    // Nur das letzte fällige Bild wird umgerechnet; übersprungene braucht niemand als RGBA.
    const bool fresh = changed && m.convert();
    m.fill_audio();
    return fresh;
}

double MoviePlayer::time() const { return impl_->time; }
int MoviePlayer::frame_index() const { return impl_->frame_index; }
bool MoviePlayer::finished() const { return impl_->finished(); }
std::span<const uint8_t> MoviePlayer::rgba() const { return impl_->rgba; }
std::shared_ptr<audio::StreamSource> MoviePlayer::audio() const { return impl_->source; }
int MoviePlayer::decode_errors() const { return impl_->decode_errors; }
uint64_t MoviePlayer::audio_frames_queued() const { return impl_->queued; }

}  // namespace restta::video
