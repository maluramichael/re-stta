// Microsoft ADPCM (wFormatTag 2, 4 Bit): Blockdekoder ohne Zustand zwischen Blöcken.
//
// Nutzer: WAV-Dekoder (audio/wav.h), Musikstrom (blockweise im Ton-Thread) und später der AVI-Ton der Videos
// (docs/engine/ton-video.md 2.7: zwei der drei Filme haben MS-ADPCM-Ton).
//
// Eigene Umsetzung nach der öffentlichen Beschreibung des Formats (Microsoft, "Multimedia Standards Update",
// Abschnitt Microsoft ADPCM), nichts aus anderem Code übernommen. Das Original dekodiert nicht selbst: Es lädt die
// Dateien über FMOD 3.20 (FSOUND_Sample_LoadWav, sample_effect_load 0x4f42d0; FSOUND_Stream_OpenWav,
// sound_stream_open 0x4f50f0). Ob FMOD dafür den ACM des Systems nutzt, ist nicht geprüft.
//
// Aufbau eines Blocks (alle Werte little endian):
//   Kopf, bei Stereo feldweise verschränkt (erst links, dann rechts):
//     Prädiktorindex u8 je Kanal, Delta i16 je Kanal, Sample 1 i16 je Kanal, Sample 2 i16 je Kanal
//   danach Nibbles, oberes Nibble eines Bytes zuerst; bei Stereo oberes Nibble links, unteres rechts.
//   Ausgabe beginnt mit Sample 2, dann Sample 1 (Sample 2 ist das ältere), dann ein Frame je Nibble und Kanal.
// Je Nibble: Vorhersage (s1*c1 + s2*c2) >> 8 (abgerundet), plus Nibble mit Vorzeichen mal Delta, auf int16 begrenzt;
// neues Delta = Delta * Anpassung[Nibble] / 256, mindestens 16. Bitgleich zum ACM des Systems (msadp32.acm) für alle
// 1050 WAV der Installation (Test "audio: ADPCM bitgleich zum ACM (Spieldateien)").
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace restta::audio::adpcm {

// Koeffizientenpaar, Festkomma mit Basis 256.
struct Coef {
    int16_t c1 = 0;  // Gewicht für Sample 1 (das jüngere)
    int16_t c2 = 0;  // Gewicht für Sample 2
};

// Standardsatz der Spezifikation; alle 1050 WAV der Installation tragen genau diese sieben (ton-video.md 2.2).
inline constexpr std::array<Coef, 7> kStandardCoefs{
    {{256, 0}, {512, -256}, {0, 0}, {192, 64}, {240, 0}, {460, -208}, {392, -232}}};

// Rückgabe von decode_block bei kaputtem Block (Kopf unvollständig, Prädiktorindex außerhalb der Tabelle).
inline constexpr int kBadBlock = -1;

// Kopfgröße eines Blocks in Byte.
constexpr size_t header_size(int channels) {
    return 7 * static_cast<size_t>(channels);
}

// Frames, die ein Block von block_size Byte trägt: 2 aus dem Kopf und 2 je Byte und Kanal danach.
// 0, wenn der Kopf nicht hineinpasst oder channels nicht 1 oder 2 ist.
int frames_in_block(size_t block_size, int channels);

// Format der Blöcke laut fmt-Block.
struct BlockFormat {
    int channels = 1;
    // Frames eines vollen Blocks (wSamplesPerBlock); der Block liefert höchstens
    // min(samples_per_block, frames_in_block(block_size, channels)) Frames. <= 0: keine Grenze.
    int samples_per_block = 0;
    const Coef* coefs = nullptr;  // Koeffiziententabelle aus dem fmt-Block (oder kStandardCoefs)
    int num_coefs = 0;
};

// Ziel des Dekodierens: höchstens max_frames Frames nach out (Platz in out und Rest bis fact).
struct BlockTarget {
    int16_t* out = nullptr;
    int max_frames = 0;
};

// Dekodiert einen Block (auch einen gekürzten letzten Block einer Datei) nach to.out, Kanäle verschränkt.
// Liefert die Zahl der geschriebenen Frames oder kBadBlock.
int decode_block(const uint8_t* block, size_t block_size, const BlockFormat& format, BlockTarget to);

}  // namespace restta::audio::adpcm
