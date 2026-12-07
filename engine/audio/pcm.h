// Dekodierter Ton: von WAV-Dekoder, AVI-Ton, Mischer und Musikstrom gemeinsam genutzt.
// Format der Ausgabe: int16, Kanäle verschränkt (wie platform::AudioDevice).
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace restta::audio {

struct PcmBuffer {
    int rate = 0;                  // Abtastrate in Hz (Spieldateien: 11025, 22050, 44100)
    int channels = 0;              // 1 oder 2
    std::vector<int16_t> samples;  // verschränkt
    size_t frames() const { return channels > 0 ? samples.size() / static_cast<size_t>(channels) : 0; }
};

}  // namespace restta::audio
