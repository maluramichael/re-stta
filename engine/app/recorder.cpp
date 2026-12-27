#include "app/recorder.h"

#include "audio/mixer.h"
#include "core/log.h"

#include <algorithm>

namespace restta::app {

std::vector<std::string> record_video_command(int width, int height, int fps, const std::string& video) {
    return {"ffmpeg",
            "-y",
            "-loglevel",
            "error",
            "-f",
            "rawvideo",
            "-pix_fmt",
            "rgb24",
            "-s",
            std::to_string(width) + "x" + std::to_string(height),
            "-r",
            std::to_string(fps),
            "-i",
            "-",
            "-vf",
            "scale=out_color_matrix=bt709,format=yuv420p",
            "-color_primaries",
            "bt709",
            "-color_trc",
            "bt709",
            "-colorspace",
            "bt709",
            "-c:v",
            "libx264",
            "-preset",
            "veryfast",
            "-crf",
            "18",
            video};
}

std::vector<std::string> record_mux_command(const std::string& video, const std::string& audio,
                                            const std::string& out) {
    return {"ffmpeg",    "-y",         "-loglevel", "error", "-i",
            video,       "-f",         "s16le",     "-ar",   std::to_string(kRecordAudioRate),
            "-ac",       "2",          "-i",        audio,   "-c:v",
            "copy",      "-c:a",       "aac",       "-b:a",  "192k",
            "-movflags", "+faststart", out};
}

bool Recorder::fail(const char* what) {
    log::error("Aufnahme: %s (%s, Meldungen von ffmpeg in %s.ffmpeg.log)", what, path_.c_str(), path_.c_str());
    failed_ = true;
    return false;
}

bool Recorder::open(int width, int height) {
    width_ = width;
    height_ = height;
    audio_.open(path_ + ".audio.s16le", std::ios::binary);
    if (!audio_) return fail("Tondatei nicht anlegbar");
    if (!video_.start(record_video_command(width, height, fps_, path_ + ".video.mp4"), path_ + ".ffmpeg.log"))
        return fail("ffmpeg nicht gestartet (im PATH?)");
    log::info("Aufnahme: %dx%d, %d Bilder/s nach %s", width, height, fps_, path_.c_str());
    return true;
}

bool Recorder::capture(const RecordFrame& frame, audio::Mixer* mixer) {
    const auto& [tick, width, height, rgb, tempo] = frame;
    if (!due(tick, tempo)) return !failed_;
    if (rgb.size() != static_cast<size_t>(width) * height * 3 || rgb.empty()) return fail("Bild ohne Inhalt");
    if (width_ == 0 && !open(width, height)) return false;
    if (width != width_ || height != height_) return fail("Fenstergröße hat sich geändert");
    owed_ += ticks_since(tick) / tempo;
    last_tick_ = tick;
    const int per_frame = kRecordAudioRate / fps_;
    samples_.assign(static_cast<size_t>(per_frame) * 2, 0);
    idle_.limit = kIdleSeconds * fps_;
    bool same = std::ranges::equal(rgb, last_rgb_);
    for (; owed_ > kFrameDue; owed_ -= 1.0) {
        if (mixer) mixer->render(samples_.data(), per_frame);
        if (idle_.drop(same, std::ranges::all_of(samples_, [](int16_t s) { return s == 0; }))) continue;
        same = true;
        ++frames_;
        const std::span<const std::byte> sound = std::as_bytes(std::span(samples_));
        audio_.write(reinterpret_cast<const char*>(sound.data()), static_cast<std::streamsize>(sound.size()));
        if (!audio_) return fail("Ton nicht schreibbar");
        if (!video_.write(rgb.data(), rgb.size())) return fail("ffmpeg nimmt keine Bilder mehr an");
    }
    last_rgb_.assign(rgb.begin(), rgb.end());
    return true;
}

bool Recorder::finish() {
    if (done_) return !failed_;
    done_ = true;
    audio_.close();
    if (frames_ == 0) return fail("kein Bild aufgenommen");
    if (video_.finish() != 0) return fail("ffmpeg (Bild) ist gescheitert");
    const std::string video = path_ + ".video.mp4", audio = path_ + ".audio.s16le";
    platform::ChildPipe mux;
    if (!mux.start(record_mux_command(video, audio, path_), path_ + ".ffmpeg.log") || mux.finish() != 0)
        return fail("Zusammenführen ist gescheitert");
    std::remove(video.c_str());
    std::remove(audio.c_str());
    log::info("Aufnahme fertig: %s, %llu Bilder (%.1f s)", path_.c_str(), static_cast<unsigned long long>(frames_),
              static_cast<double>(frames_) / fps_);
    return !failed_;
}

}  // namespace restta::app
