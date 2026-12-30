#include "app/recorder.h"

#include "audio/mixer.h"
#include "core/log.h"

namespace restta::app {

bool Recorder::fail(const std::string& why) {
    log::error("Aufnahme: %s", why.c_str());
    failed_ = true;
    return false;
}

bool Recorder::open(int width, int height) {
    width_ = width;
    height_ = height;
    re::VideoFormat format;
    format.width = width;
    format.height = height;
    format.fps = fps_;
    format.audio_rate = kRecordAudioRate;
    format.pixels = "rgb24";
    format.preset = "veryfast";
    format.filter = "null";  // the size of the window stays: an empty filter would scale to 1920x1080
    if (!video_.open(path_, format)) return fail(video_.error());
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
    for (; owed_ > kFrameDue; owed_ -= 1.0) {
        const size_t pairs = video_.samples_due();
        samples_.resize(pairs * 2);
        if (mixer) mixer->render(samples_.data(), static_cast<int>(pairs));
        if (!video_.frame(rgb.data(), rgb.size(), mixer ? samples_.data() : nullptr)) return fail(video_.error());
    }
    return true;
}

bool Recorder::finish() {
    if (done_) return !failed_;
    done_ = true;
    if (video_.frames() == 0) return fail("kein Bild aufgenommen (" + path_ + ")");
    if (!video_.finish()) return fail(video_.error());
    log::info("Aufnahme fertig: %s, %lld Bilder (%.1f s)", path_.c_str(), video_.frames(), seconds());
    return !failed_;
}

}  // namespace restta::app
