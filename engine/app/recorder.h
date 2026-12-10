// Aufnahme eines Laufs als MP4 (Startschalter -showcase-record): je Logiktick ein Bild an ffmpeg und 48000 / fps
// Tonframes aus dem Mischer in eine Rohdatei, am Ende zusammengeführt. Bild und Ton hängen nur an Ticks, darum läuft
// die Datei in Echtzeit, egal wie schnell der Lauf rechnet. Es gibt dabei kein Tongerät und kein sichtbares Fenster.
#pragma once

#include "platform/process.h"

#include <cstdint>
#include <cstdio>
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

class Recorder {
public:
    // path: Zieldatei (UTF-8). Daneben entstehen path.video.mp4, path.audio.s16le und path.ffmpeg.log.
    Recorder(std::string path, int fps) : path_(std::move(path)), fps_(fps) {}
    ~Recorder();
    Recorder(const Recorder&) = delete;
    Recorder& operator=(const Recorder&) = delete;
    Recorder(Recorder&&) = delete;
    Recorder& operator=(Recorder&&) = delete;

    bool due(uint64_t tick) const { return !failed_ && tick > last_tick_; }
    // Nach dem Zeichnen von tick, rgb ist das ganze Fenster. Seit dem letzten Aufruf übersprungene Ticks wiederholen
    // das Bild, damit der Ton nicht wegläuft. mixer == nullptr: Stille. false: Aufnahme abgebrochen (Meldung im Log).
    bool capture(uint64_t tick, int width, int height, std::span<const uint8_t> rgb, audio::Mixer* mixer);
    // Dateien schließen, zusammenführen, Zwischendateien löschen. false, wenn keine fertige MP4 entstanden ist.
    bool finish();

private:
    bool fail(const char* what);
    bool open(int width, int height);

    std::string path_;
    int fps_ = 30;
    int width_ = 0, height_ = 0;
    uint64_t last_tick_ = 0, frames_ = 0;
    bool failed_ = false, done_ = false;
    platform::ChildPipe video_;
    std::FILE* audio_ = nullptr;
    std::vector<int16_t> samples_;
};

}  // namespace restta::app
