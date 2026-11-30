// Musikstrom (Schnittstelle und Belege in audio/music_stream.h).
#include "audio/music_stream.h"

#include "audio/adpcm.h"
#include "core/binary.h"

#include <algorithm>
#include <cstring>
#include <string>
#include <utility>

namespace restta::audio {

namespace {

constexpr size_t kPcmChunk = 1024;  // Frames je Nachladen bei PCM-Dateien (Musik der Installation ist ADPCM)

bool is_adpcm(const WavInfo& info) { return info.format == static_cast<uint16_t>(WavFormat::MsAdpcm); }

// Frames eines ADPCM-Blocks von bytes Byte unter der Grenze aus fmt; dieselbe Regel wie decode_wav.
size_t block_frames(const WavInfo& info, size_t bytes) {
    const int cap = adpcm::frames_in_block(bytes, info.channels);
    return static_cast<size_t>(std::max(0, std::min(cap, info.samples_per_block)));
}

}  // namespace

Result<std::shared_ptr<const MusicData>> parse_music(std::vector<uint8_t>&& file, Diagnostics* diag) {
    auto info = parse_wav(file, diag);
    if (!info) return Error{info.error()};
    auto data = std::make_shared<MusicData>();
    data->info = info.take();
    data->frames = data->info.frames();
    if (data->frames == 0) return Error{"keine Frames"};
    if (is_adpcm(data->info) && (data->info.coefs.empty() || data->info.block_align <= 0))
        return Error{"MS ADPCM ohne Koeffizienten"};
    const WavInfo& i = data->info;
    if (i.has_fact && i.data_frames() < i.fact_frames && diag) {
        // Wie decode_wav: kein Sample wird erfunden; bekannte Eigenheit von 227 Dateien der Installation.
        const bool one = i.data_frames() + 1 == i.fact_frames;
        diag->push_back(Diagnostic{0, one ? "wav-fact-plus-1" : "wav-short",
                                   "fact nennt " + std::to_string(i.fact_frames) + " Frames, data trägt " +
                                       std::to_string(i.data_frames())});
    }
    data->file = std::move(file);
    return std::shared_ptr<const MusicData>(std::move(data));
}

Result<std::shared_ptr<const MusicData>> parse_music(std::span<const uint8_t> file, Diagnostics* diag) {
    return parse_music(std::vector<uint8_t>(file.begin(), file.end()), diag);
}

Result<std::shared_ptr<const MusicData>> load_music(const files::FileSystem& fs, std::string_view path,
                                                    Diagnostics* diag) {
    auto bytes = fs.read_all(path);
    if (!bytes) return Error{std::string(path) + " fehlt"};
    auto music = parse_music(std::move(*bytes), diag);
    if (!music) return Error{std::string(path) + ": " + music.error()};
    return music;
}

MusicStream::MusicStream(std::shared_ptr<const MusicData> data, bool loop) : data_(std::move(data)), loop_(loop) {
    if (!data_ || data_->frames == 0 || data_->info.channels <= 0) {
        data_.reset();
        finished_.store(true, std::memory_order_release);
        return;
    }
    const WavInfo& info = data_->info;
    const size_t per_fill = is_adpcm(info) ? static_cast<size_t>(std::max(info.samples_per_block, 1)) : kPcmChunk;
    buf_.assign(per_fill * static_cast<size_t>(info.channels), int16_t{0});
}

int MusicStream::rate() const { return data_ ? data_->info.rate : 22050; }

int MusicStream::channels() const { return data_ ? data_->info.channels : 1; }

bool MusicStream::fill() {
    const MusicData& d = *data_;
    const WavInfo& info = d.info;
    const size_t ch = static_cast<size_t>(info.channels);
    if (done_ >= d.frames) {
        if (!loop_) {
            finished_.store(true, std::memory_order_release);
            return false;
        }
        // Naht: nach dem letzten Frame des Durchlaufs (frames, wie decode_wav) wieder der erste Block.
        offset_ = 0;
        done_ = 0;
        loops_.fetch_add(1, std::memory_order_relaxed);
    }
    const uint8_t* data = d.file.data() + info.data_offset;
    const size_t want = d.frames - done_;
    size_t got = 0;
    if (is_adpcm(info)) {
        const size_t align = static_cast<size_t>(info.block_align);
        const size_t bytes = std::min(align, info.data_size - offset_);
        const size_t limit = std::min(want, block_frames(info, bytes));
        int n = adpcm::decode_block(data + offset_, bytes, info.channels, info.samples_per_block, info.coefs.data(),
                                    static_cast<int>(info.coefs.size()), buf_.data(), static_cast<int>(limit));
        if (n == adpcm::kBadBlock) {
            // Wie decode_wav: kaputter Block (Prädiktorindex außerhalb der Tabelle) wird Stille, Länge bleibt.
            bad_blocks_.fetch_add(1, std::memory_order_relaxed);
            std::fill(buf_.begin(), buf_.begin() + static_cast<std::ptrdiff_t>(limit * ch), int16_t{0});
            n = static_cast<int>(limit);
        }
        got = static_cast<size_t>(std::max(n, 0));
        offset_ += align;
    } else {
        // PCM 8 oder 16 Bit, Umrechnung wie decode_wav.
        got = std::min(want, buf_.size() / ch);
        const size_t n = got * ch;
        const uint8_t* src = data + done_ * static_cast<size_t>(info.block_align);
        if (info.bits == 8) {
            for (size_t k = 0; k < n; ++k) buf_[k] = static_cast<int16_t>((src[k] - 128) * 256);
        } else {
            for (size_t k = 0; k < n; ++k) buf_[k] = static_cast<int16_t>(load_le16(src + 2 * k));
        }
    }
    if (got == 0) {
        // Kann bei einer mit parse_music geprüften Datei nicht vorkommen (frames zählt nur tragende Blöcke); ohne
        // diese Grenze liefe die Schleife hier endlos.
        done_ = d.frames;
        finished_.store(true, std::memory_order_release);
        return false;
    }
    done_ += got;
    buf_frames_ = got;
    buf_pos_ = 0;
    return true;
}

int MusicStream::read(int16_t* out, int max_frames) {
    if (!data_ || out == nullptr || max_frames <= 0) return 0;
    if (finished_.load(std::memory_order_relaxed)) return 0;
    const size_t ch = static_cast<size_t>(data_->info.channels);
    const size_t total = static_cast<size_t>(max_frames);
    size_t written = 0;
    while (written < total) {
        if (buf_pos_ >= buf_frames_ && !fill()) break;
        const size_t n = std::min(total - written, buf_frames_ - buf_pos_);
        std::memcpy(out + written * ch, buf_.data() + buf_pos_ * ch, n * ch * sizeof(int16_t));
        buf_pos_ += n;
        written += n;
    }
    return static_cast<int>(written);
}

VoiceStart music_voice(std::shared_ptr<MusicStream> stream, int volume, int priority) {
    VoiceStart v;
    v.stream = std::move(stream);
    v.bus = Bus::Music;
    v.volume = static_cast<float>(std::clamp(volume, 0, 255)) / 255.0f;
    v.priority = std::clamp(priority, 0, 255);
    return v;
}

}  // namespace restta::audio
