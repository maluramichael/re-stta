#include "audio/adpcm.h"

#include <algorithm>

namespace restta::audio::adpcm {

namespace {

// Anpassung des Deltas je Nibble (Index = Nibble 0..15 ohne Vorzeichen), Festkomma mit Basis 256.
constexpr int kAdaptation[16] = {230, 230, 230, 230, 307, 409, 512, 614, 768, 614, 512, 409, 307, 230, 230, 230};
constexpr int kMinDelta = 16;
constexpr int kMaxDelta = 0x00ffffff;

struct ChannelState {
    int c1 = 0;
    int c2 = 0;
    int delta = 0;
    int s1 = 0;  // jüngstes Sample
    int s2 = 0;
};

int16_t read_i16(const uint8_t* p) {
    return static_cast<int16_t>(static_cast<uint16_t>(p[0] | (p[1] << 8)));
}

int16_t clamp16(int64_t v) {
    return static_cast<int16_t>(std::clamp<int64_t>(v, -32768, 32767));
}

// Ein Nibble ausdehnen: Vorhersage aus den zwei letzten Samples plus Nibble mal Delta, danach Delta anpassen.
int16_t expand(ChannelState& c, unsigned nibble) {
    const int signed_nibble = nibble >= 8 ? static_cast<int>(nibble) - 16 : static_cast<int>(nibble);
    // Abrunden (arithmetische Verschiebung, in C++20 festgelegt), nicht Richtung 0 abschneiden wie eine C-Division:
    // Nur so bitgleich zum ACM des Systems (msadp32.acm); mit Division lagen negative Samples um 1 daneben (Test
    // "audio: ADPCM bitgleich zum ACM").
    // 64 Bit: Koeffizienten kommen aus der Datei, -32768 * -32768 * 2 passt nicht in int.
    const int64_t predicted = (int64_t{c.s1} * c.c1 + int64_t{c.s2} * c.c2) >> 8;
    const int16_t sample = clamp16(predicted + int64_t{signed_nibble} * c.delta);
    c.s2 = c.s1;
    c.s1 = sample;
    // Obergrenze nur gegen Überlauf bei unsinnigen Daten (Delta wächst je Nibble 8 bis zu 3-fach); gültige Dateien
    // bleiben weit darunter.
    c.delta = static_cast<int>(std::clamp<int64_t>(int64_t{c.delta} * kAdaptation[nibble] / 256, kMinDelta, kMaxDelta));
    return sample;
}

}  // namespace

int frames_in_block(size_t block_size, int channels) {
    if (channels != 1 && channels != 2) return 0;
    const size_t head = header_size(channels);
    if (block_size < head) return 0;
    const size_t nibble_frames = (block_size - head) * 2 / static_cast<size_t>(channels);
    return static_cast<int>(std::min<size_t>(nibble_frames + 2, 0x7fffffff));
}

int decode_block(const uint8_t* block, size_t block_size, const BlockFormat& format, BlockTarget to) {
    const int channels = format.channels;
    const int samples_per_block = format.samples_per_block;
    const Coef* const coefs = format.coefs;
    const int num_coefs = format.num_coefs;
    int16_t* const out = to.out;
    const int max_frames = to.max_frames;
    const int capacity = frames_in_block(block_size, channels);
    if (capacity == 0 || block == nullptr || coefs == nullptr || num_coefs <= 0) return kBadBlock;
    int frames = capacity;
    if (samples_per_block > 0) frames = std::min(frames, samples_per_block);
    frames = std::min(frames, std::max(max_frames, 0));
    if (frames == 0) return 0;

    ChannelState st[2];
    const uint8_t* p = block;
    for (int ch = 0; ch < channels; ++ch) {
        const int index = p[ch];
        if (index >= num_coefs) return kBadBlock;
        st[ch].c1 = coefs[index].c1;
        st[ch].c2 = coefs[index].c2;
    }
    p += channels;
    for (int ch = 0; ch < channels; ++ch) st[ch].delta = read_i16(p + 2 * ch);
    p += 2 * channels;
    for (int ch = 0; ch < channels; ++ch) st[ch].s1 = read_i16(p + 2 * ch);
    p += 2 * channels;
    for (int ch = 0; ch < channels; ++ch) st[ch].s2 = read_i16(p + 2 * ch);
    p += 2 * channels;

    int16_t* o = out;
    // Frame 0: Sample 2, Frame 1: Sample 1.
    for (int ch = 0; ch < channels; ++ch) *o++ = static_cast<int16_t>(st[ch].s2);
    if (frames >= 2)
        for (int ch = 0; ch < channels; ++ch) *o++ = static_cast<int16_t>(st[ch].s1);

    // Nibbles in Ausgabereihenfolge: oberes Nibble zuerst. Mono: zwei Frames je Byte; Stereo: ein Frame je Byte
    // (oben links, unten rechts). Allgemein: Nibble k gehört zu Kanal k % channels.
    const int total_nibbles = (frames - 2) * channels;
    for (int k = 0; k < total_nibbles; ++k) {
        const uint8_t byte = p[k / 2];
        const unsigned nibble = (k % 2 == 0) ? (byte >> 4) : (byte & 0x0f);
        *o++ = expand(st[k % channels], nibble);
    }
    return frames;
}

}  // namespace restta::audio::adpcm
