// Aufnahme eines Laufs als MP4 (Startschalter -showcase-record): je Logiktick ein Bild an ffmpeg und 48000 / fps
// Tonframes aus dem Mischer in eine Rohdatei, am Ende zusammengeführt. Bild und Ton hängen nur an Ticks, darum läuft
// die Datei in Echtzeit, egal wie schnell der Lauf rechnet. Es gibt dabei kein Tongerät und kein sichtbares Fenster.
#pragma once

#include "platform/process.h"

#include <cstdint>
#include <fstream>
#include <span>
#include <string>
#include <vector>

namespace restta::audio {
class Mixer;
}

namespace restta::app {

inline constexpr int kRecordAudioRate = 48000;

// ffmpeg-Aufrufe der Aufnahme: Rohbilder rgb24 von stdin nach video, danach video und Rohton (s16le stereo) nach out.
std::vector<std::string> record_video_command(int width, int height, int fps, const std::string& video);
std::vector<std::string> record_mux_command(const std::string& video, const std::string& audio, const std::string& out);

// Idle time may be cut, this lets idle time be cut: a picture without speech that has not changed for limit frames is
// not written again (playbook 42).
struct IdleCut {
    int limit = 0;
    int still = 0;
    bool drop(bool same_picture, bool quiet) {  // quiet: nobody speaks; ambience may be cut
        still = same_picture && quiet ? still + 1 : 0;
        return still > limit;
    }
};

// Das ganze Fenster nach dem Zeichnen von tick.
struct RecordFrame {
    uint64_t tick = 0;
    int width = 0, height = 0;
    std::span<const uint8_t> rgb;
    double tempo = 1.0;  // logic ticks per video frame at this tick
};

class Recorder {
public:
    // path: Zieldatei (UTF-8). Daneben entstehen path.video.mp4, path.audio.s16le und path.ffmpeg.log.
    Recorder(std::string path, int fps) : path_(std::move(path)), fps_(fps) {}

    // True when tick owes at least one video frame at this tempo (drawing and reading back are skipped otherwise).
    bool due(uint64_t tick, double tempo) const {
        return !failed_ && tick > last_tick_ && owed_ + ticks_since(tick) / tempo > kFrameDue;
    }
    // Seit dem letzten Aufruf übersprungene Ticks wiederholen
    // das Bild, damit der Ton nicht wegläuft. mixer == nullptr: Stille. false: Aufnahme abgebrochen (Meldung im Log).
    bool capture(const RecordFrame& frame, audio::Mixer* mixer);
    // Dateien schließen, zusammenführen, Zwischendateien löschen. false, wenn keine fertige MP4 entstanden ist.
    bool finish();
    double seconds() const { return static_cast<double>(frames_) / fps_; }

private:
    static constexpr double kFrameDue = 0.999999;
    static constexpr int kIdleSeconds = 15;  // a still picture stays this long at most
    double ticks_since(uint64_t tick) const { return last_tick_ != 0 ? static_cast<double>(tick - last_tick_) : 1.0; }
    bool fail(const char* what);
    bool open(int width, int height);

    std::string path_;
    int fps_ = 30;
    int width_ = 0, height_ = 0;
    uint64_t last_tick_ = 0, frames_ = 0;
    double owed_ = 0.0;  // video frames still to write
    bool failed_ = false, done_ = false;
    platform::ChildPipe video_;
    std::ofstream audio_;
    std::vector<int16_t> samples_;
    std::vector<uint8_t> last_rgb_;
    IdleCut idle_;
};

}  // namespace restta::app
