// Bausteine der Audio-Tests für selbst gebaute RIFF/WAV-Dateien: Felder in Little Endian, Blöcke mit Füllbyte,
// PCM-Dateien mit konstantem Wert, dazu das Einsammeln aller WAV einer Installation.
#pragma once

#include "core/binary.h"
#include "core/files.h"

#include <cstdint>
#include <string>
#include <vector>

namespace test::wav {

inline void put16(std::vector<uint8_t>& out, int value) {
    out.push_back(static_cast<uint8_t>(value & 0xff));
    out.push_back(static_cast<uint8_t>((value >> 8) & 0xff));
}

inline void put32(std::vector<uint8_t>& out, uint32_t value) {
    uint8_t le[4];
    restta::store_le32(le, value);
    out.insert(out.end(), le, le + 4);
}

// Block mit Kennung, Länge und Inhalt; nach ungerader Länge ein Füllbyte (wie RIFF verlangt).
inline void chunk(std::vector<uint8_t>& out, const char* id, const std::vector<uint8_t>& body) {
    out.insert(out.end(), id, id + 4);
    put32(out, static_cast<uint32_t>(body.size()));
    out.insert(out.end(), body.begin(), body.end());
    if (body.size() & 1) out.push_back(0);
}

// RIFF/WAVE aus fmt, optional fact und data; die RIFF-Länge wird am Ende eingetragen.
inline std::vector<uint8_t> riff(const std::vector<uint8_t>& fmt, const std::vector<uint8_t>* fact,
                                 const std::vector<uint8_t>& data) {
    std::vector<uint8_t> out{'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'A', 'V', 'E'};
    chunk(out, "fmt ", fmt);
    if (fact) chunk(out, "fact", *fact);
    chunk(out, "data", data);
    restta::store_le32(out.data() + 4, static_cast<uint32_t>(out.size() - 8));
    return out;
}

// fmt-Block für PCM (16 Byte, ohne cbSize).
inline std::vector<uint8_t> fmt_pcm(int channels, int rate, int bits) {
    std::vector<uint8_t> fmt;
    put16(fmt, 1);
    put16(fmt, channels);
    put32(fmt, static_cast<uint32_t>(rate));
    put32(fmt, static_cast<uint32_t>(rate * channels * bits / 8));
    put16(fmt, channels * bits / 8);
    put16(fmt, bits);
    return fmt;
}

struct PcmSpec {
    int frames = 0;
    int rate = 44100;
    int channels = 1;
    int16_t value = 0;  // jedes Sample
};

// PCM 16 Bit mit konstantem Wert, ohne fact.
inline std::vector<uint8_t> pcm_wav(const PcmSpec& spec) {
    std::vector<uint8_t> samples;
    const int count = spec.frames * spec.channels;
    samples.reserve(static_cast<size_t>(count) * 2);
    for (int i = 0; i < count; ++i) put16(samples, static_cast<uint16_t>(spec.value));
    return riff(fmt_pcm(spec.channels, spec.rate, 16), nullptr, samples);
}

// Alle .wav unter dir (rekursiv) in der Reihenfolge der Dateischicht.
inline void collect_wavs(const restta::files::FileSystem& fs, const std::string& dir, std::vector<std::string>& out) {
    for (const auto& name : fs.list(dir)) {
        const std::string path = dir + "/" + name;
        if (fs.is_dir(path)) {
            collect_wavs(fs, path, out);
        } else if (name.size() > 4 && restta::files::iequals(name.substr(name.size() - 4), ".wav")) {
            out.push_back(path);
        }
    }
}

}  // namespace test::wav
