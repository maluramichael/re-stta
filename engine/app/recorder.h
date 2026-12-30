// Aufnahme eines Laufs als MP4 (Startschalter -showcase-record): je Logiktick ein Bild und 48000 / fps Tonframes aus
// dem Mischer an re::VideoRecorder (anvil), der ffmpeg startet. Bild und Ton hängen nur an Ticks, darum läuft die
// Datei in Echtzeit, egal wie schnell der Lauf rechnet. Es gibt dabei kein Tongerät und kein sichtbares Fenster.
#pragma once

#include "re/video_recorder.h"

#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace restta::audio {
class Mixer;
}

namespace restta::app {

inline constexpr int kRecordAudioRate = 48000;

// Das ganze Fenster nach dem Zeichnen von tick.
struct RecordFrame {
    uint64_t tick = 0;
    int width = 0, height = 0;
    std::span<const uint8_t> rgb;
    double tempo = 1.0;  // logic ticks per video frame at this tick
};

class Recorder {
public:
    // path: Zieldatei (UTF-8), die Zwischendateien daneben nennt re/video_recorder.h.
    Recorder(std::string path, int fps) : path_(std::move(path)), fps_(fps) {}

    // True when tick owes at least one video frame at this tempo (drawing and reading back are skipped otherwise).
    bool due(uint64_t tick, double tempo) const {
        return !failed_ && tick > last_tick_ && owed_ + ticks_since(tick) / tempo > kFrameDue;
    }
    // Seit dem letzten Aufruf übersprungene Ticks wiederholen
    // das Bild, damit der Ton nicht wegläuft. mixer == nullptr: Stille. false: Aufnahme abgebrochen (Meldung im Log).
    bool capture(const RecordFrame& frame, audio::Mixer* mixer);
    // Bild und Ton zur MP4 zusammenführen. false, wenn die Aufnahme abgebrochen oder keine MP4 entstanden ist.
    bool finish();
    double seconds() const { return static_cast<double>(video_.frames()) / fps_; }

private:
    static constexpr double kFrameDue = 0.999999;
    double ticks_since(uint64_t tick) const { return last_tick_ != 0 ? static_cast<double>(tick - last_tick_) : 1.0; }
    bool fail(const std::string& why);
    bool open(int width, int height);

    std::string path_;
    int fps_ = 30;
    int width_ = 0, height_ = 0;
    uint64_t last_tick_ = 0;
    double owed_ = 0.0;  // video frames still to write
    bool failed_ = false, done_ = false;
    re::VideoRecorder video_;
    std::vector<int16_t> samples_;
};

}  // namespace restta::app
