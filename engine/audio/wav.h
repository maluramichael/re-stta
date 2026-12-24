// RIFF/WAVE lesen und nach PcmBuffer dekodieren: PCM 8 und 16 Bit, Microsoft ADPCM mono und stereo.
//
// Bestand der Installation (docs/engine/ton-video.md 2.2, gemessen): alle 1050 WAV sind MS ADPCM mit Blockfolge
// fmt, fact, data; danach bei manchen LIST, cue, smpl. Bei 187 Dateien hat data eine ungerade Länge ohne das von
// RIFF verlangte Füllbyte, ein Leser nach data verrutscht dort um ein Byte. Darum liest parse_wav nur bis
// einschließlich data und ignoriert alles danach (auch smpl-Schleifenpunkte, die nicht zu fact passen).
//
// Das Original lädt WAV über FMOD 3.20 (FSOUND_Sample_LoadWav in 0x4f42d0, FSOUND_Stream_OpenWav in 0x4f50f0),
// liest sie also nicht selbst.
#pragma once

#include "audio/adpcm.h"
#include "audio/pcm.h"
#include "core/result.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace restta::audio {

enum class WavFormat : uint16_t {
    Pcm = 1,
    MsAdpcm = 2,
};

struct WavInfo {
    uint16_t format = 0;             // wFormatTag: 1 PCM, 2 MS ADPCM (andere lehnt parse_wav ab)
    int channels = 0;                // 1 oder 2
    int rate = 0;                    // Abtastrate in Hz
    int bits = 0;                    // Bit je Sample: PCM 8 oder 16, ADPCM 4
    int block_align = 0;             // nBlockAlign: PCM Byte je Frame, ADPCM Byte je Block
    int samples_per_block = 0;       // ADPCM: Frames je vollem Block (wSamplesPerBlock); PCM 1
    std::vector<adpcm::Coef> coefs;  // ADPCM: Koeffizienten aus fmt (Installation: immer kStandardCoefs)
    bool has_fact = false;
    uint32_t fact_frames = 0;  // Frames je Kanal laut fact, 0 ohne fact-Block
    size_t data_offset = 0;    // Anfang der Nutzdaten in der Datei
    size_t data_size = 0;      // Länge der Nutzdaten, auf das Dateiende begrenzt
    // Frames, die die Nutzdaten tragen (ohne Begrenzung durch fact).
    size_t data_frames() const;
    // Frames, die decode_wav liefert: data_frames(), mit fact-Block höchstens fact_frames.
    size_t frames() const;
};

// Liest RIFF-Kopf, fmt, fact und data. Tolerant (Eintrag in diag, falls angegeben): data länger als die Datei
// (gekürzt), ADPCM ohne fact, ADPCM-fmt ohne Erweiterung (Standardkoeffizienten). Fehler: kein RIFF/WAVE, kein fmt
// oder data, fmt nach data, Format außer PCM 8/16 und MS ADPCM 4 Bit, Kanäle nicht 1 oder 2, unpassende Blockgröße.
Result<WavInfo> parse_wav(std::span<const uint8_t> file, Diagnostics* diag = nullptr);

// Dekodiert die Nutzdaten einer mit parse_wav gelesenen Datei. Gekürzter letzter Block wird mitgenommen, fact
// begrenzt die Zahl der Frames. Liefern die Nutzdaten weniger Frames als fact, bleibt es dabei (Eintrag in diag:
// "wav-fact-plus-1" bei genau einem Frame, bekannte Eigenheit von 227 Dateien der Installation, sonst "wav-short").
// Kaputte ADPCM-Blöcke werden Stille ("wav-bad-block").
Result<PcmBuffer> decode_wav(const WavInfo& info, std::span<const uint8_t> file, Diagnostics* diag = nullptr);

// Frames eines MS-ADPCM-Blocks von bytes Byte unter der Grenze samples_per_block aus fmt (nie negativ). Eine Regel
// für decode_wav und den Musikstrom (audio/music_stream.cpp), seit Vorbereitung Welle 4.
size_t adpcm_block_frames(const WavInfo& info, size_t bytes);
// Blockformat für adpcm::decode_block aus dem fmt-Block.
adpcm::BlockFormat adpcm_format(const WavInfo& info);

// parse_wav und decode_wav in einem.
Result<PcmBuffer> decode_wav(std::span<const uint8_t> file, Diagnostics* diag = nullptr);

}  // namespace restta::audio
