// AVI-Container lesen (RIFF "AVI "): Hauptkopf (avih), Ströme (strl mit strh, strf, strn), Index (idx1, ohne idx1 ein
// Durchlauf durch movi) und einzelne Chunks je Strom über files::Stream, ohne die Datei ganz zu laden.
//
// Belege: Das Original liest AVIs nicht selbst. Die D3D.dll öffnet sie über DirectShow (video_stream_open 0x10015250,
// AMMultiMediaStream) und holt je Takt ein Bild (video_frame_update 0x10015580), docs/engine/ton-video.md 3.8. Aufbau und
// Formate der drei Videos der Installation (fmv/*.avi) stehen in ton-video.md 2.7; der Datentest in
// engine/tests/video/test_avi.cpp prüft sie.
//
// ABWEICHUNG von der Skizze in ton-video.md 4.2 (AviReader über der ganzen Datei im Speicher): AviFile liest über
// files::Stream nur Kopf und Index; Chunks holt read_chunk einzeln. Das größte Video hat 25 MB, ein Film braucht aber je
// Bild nur einen Chunk.
//
// Fehlermodell: Was ohne Kopf, Ströme oder movi nicht lesbar ist, liefert einen Fehlertext. Kaputte Längen (über das
// Ende der Datei oder des Elternblocks), fehlende Füllbytes, unpassende Indexeinträge und fehlende Formate übersteht
// der Leser und meldet sie in diagnostics().
#pragma once

#include "core/files.h"
#include "core/result.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace restta::video {

using FourCC = std::array<char, 4>;
constexpr FourCC fourcc(const char (&s)[5]) { return {s[0], s[1], s[2], s[3]}; }
// Lesbare Form für Log und Fehlertexte; nicht druckbare Bytes werden '.'.
std::string fourcc_text(const FourCC& f);

// avih (AVIMAINHEADER ohne die 8 Byte Chunk-Kopf, 56 Byte).
struct AviMainHeader {
    uint32_t micro_seconds_per_frame = 0;
    uint32_t max_bytes_per_second = 0;
    uint32_t padding_granularity = 0;
    uint32_t flags = 0;  // kAvifHasIndex usw.
    uint32_t total_frames = 0;
    uint32_t initial_frames = 0;
    uint32_t streams = 0;
    uint32_t suggested_buffer_size = 0;
    uint32_t width = 0;
    uint32_t height = 0;
};
constexpr uint32_t kAvifHasIndex = 0x10;  // alle drei Videos der Installation (ton-video.md 2.7)

enum class StreamType : uint8_t { Video, Audio, Other };

// BITMAPINFOHEADER aus strf eines Videostroms (40 Byte).
struct BitmapInfo {
    uint32_t header_size = 0;
    int32_t width = 0;
    int32_t height = 0;
    uint16_t planes = 0;
    uint16_t bit_count = 0;
    FourCC compression{};  // "IV50" bei Indeo 5
    uint32_t image_size = 0;
    int32_t x_pels_per_meter = 0;
    int32_t y_pels_per_meter = 0;
    uint32_t colors_used = 0;
    uint32_t colors_important = 0;
};

constexpr uint16_t kWaveFormatPcm = 1;
constexpr uint16_t kWaveFormatMsAdpcm = 2;
constexpr int kMaxAdpcmCoefs = 32;  // MS ADPCM nutzt 7; mehr wird mit Meldung abgeschnitten

// WAVEFORMAT bzw. WAVEFORMATEX aus strf eines Tonstroms. Der Inhalt von strf ist derselbe wie der eines "fmt "-Blocks
// einer WAV-Datei; AviStream::format hält ihn roh, so dass auch ein WAV-Leser ihn auswerten kann.
//
// MS ADPCM (format_tag 2): block_align, channels, samples_per_block und die Koeffizienten sind alles, was ein
// Blockdekoder braucht (ton-video.md 4.2). coefs[i][0] ist das Gewicht für Sample 1 (c1), coefs[i][1] das für Sample 2
// (c2), in der Reihenfolge der Datei. Ein Ton-Chunk in movi enthält mehrere Blöcke (in den Videos der Installation
// 20480 Byte = 10 Blöcke zu 2048); zerlegt wird nach block_align.
struct WaveFormat {
    uint16_t format_tag = 0;  // kWaveFormatPcm, kWaveFormatMsAdpcm, ...
    uint16_t channels = 0;
    uint32_t sample_rate = 0;
    uint32_t bytes_per_second = 0;
    uint16_t block_align = 0;
    uint16_t bits_per_sample = 0;
    uint16_t extra_size = 0;     // cbSize; 0, wenn strf nur 16 Byte hat (WAVEFORMAT, so beim PCM-Ton von Hasbro)
    std::vector<uint8_t> extra;  // die Byte nach cbSize, roh (höchstens extra_size, abgeschnitten am Ende von strf)
    // Nur MS ADPCM, aus extra gelesen:
    uint16_t samples_per_block = 0;
    int coef_count = 0;
    int16_t coefs[kMaxAdpcmCoefs][2] = {};
};

struct AviStream {
    int number = 0;  // Stromnummer = Position in hdrl, Präfix der Chunk-Kennung ("01wb" gehört zu Strom 1)
    StreamType type = StreamType::Other;
    FourCC fcc_type{};  // "vids", "auds", ...
    FourCC handler{};   // Video: Codec ("IV50"); Ton in den Videos der Installation: vier Nullbyte
    uint32_t flags = 0;
    uint16_t priority = 0;
    uint16_t language = 0;
    uint32_t initial_frames = 0;
    uint32_t scale = 0;
    uint32_t rate = 0;  // rate / scale = Einheiten je Sekunde (Bilder bzw. Blöcke)
    uint32_t start = 0;
    uint32_t length = 0;  // in Einheiten von rate / scale (Video: Bilder)
    uint32_t suggested_buffer_size = 0;
    uint32_t quality = 0;
    uint32_t sample_size = 0;
    int32_t frame_left = 0, frame_top = 0, frame_right = 0, frame_bottom = 0;  // rcFrame (16- oder 32-Bit-Felder)

    std::vector<uint8_t> format;        // strf roh
    std::optional<BitmapInfo> video;    // nur Video, wenn strf lesbar
    std::optional<WaveFormat> audio;    // nur Ton, wenn strf lesbar
    std::string name;                   // strn, sonst leer
    std::vector<uint32_t> chunks;       // Positionen in AviFile::index(), in Dateireihenfolge

    double units_per_second() const { return scale ? static_cast<double>(rate) / scale : 0.0; }
    double seconds() const { return rate ? static_cast<double>(length) * scale / rate : 0.0; }
};

constexpr uint32_t kAviIfList = 0x01;
constexpr uint32_t kAviIfKeyframe = 0x10;

struct AviChunk {
    FourCC id{};          // "00dc", "01wb", ...
    int stream = -1;      // Index in AviFile::streams()
    uint32_t flags = 0;   // Flags aus idx1 (kAviIfKeyframe); beim Durchlauf ohne idx1 siehe IndexSource::MoviScan
    int64_t offset = 0;   // Dateiposition der Daten (hinter dem 8-Byte-Kopf)
    uint32_t size = 0;    // Länge der Daten ohne Füllbyte
    bool keyframe() const { return (flags & kAviIfKeyframe) != 0; }
};

enum class IndexSource : uint8_t {
    Idx1Relative,  // Offsets in idx1 ab der Kennung "movi" (alle drei Videos der Installation)
    Idx1Absolute,  // Offsets in idx1 ab Dateianfang
    MoviScan,      // kein brauchbarer idx1: Chunks aus movi; Ton-Chunks und der erste Chunk je Videostrom gelten
                   // als Schlüsselbild, die übrigen Video-Chunks nicht (unbekannt)
};

class AviFile {
public:
    // Liest Kopf und Index. Übernimmt den Strom (bleibt für read_chunk offen).
    static Result<AviFile> open(files::Stream stream);
    // Öffnet path über die Dateischicht (ohne Groß-/Kleinschreibung).
    static Result<AviFile> open(const files::FileSystem& fs, std::string_view path);

    AviFile(AviFile&&) noexcept = default;
    AviFile& operator=(AviFile&&) noexcept = default;
    AviFile(const AviFile&) = delete;
    AviFile& operator=(const AviFile&) = delete;

    const AviMainHeader& header() const { return header_; }
    const std::vector<AviStream>& streams() const { return streams_; }
    const std::vector<AviChunk>& index() const { return index_; }
    IndexSource index_source() const { return index_source_; }
    const Diagnostics& diagnostics() const { return diagnostics_; }
    int64_t file_size() const { return stream_.size(); }

    // Nummer des n-ten Stroms dieser Art, sonst -1.
    int find_stream(StreamType type, int nth = 0) const;
    // Zahl der Chunks eines Stroms; 0 für unbekannte Ströme.
    size_t chunk_count(int stream) const;
    // n-ter Chunk eines Stroms oder nullptr.
    const AviChunk* chunk(int stream, size_t n) const;

    // Liest die Daten eines Chunks nach out (Größe size). Prüft Grenzen und den Kopf in der Datei (Kennung); bei
    // Fehler bleibt out leer. Die Länge aus dem Index gilt (wie ihn der Leser abgelegt hat).
    Status read_chunk(const AviChunk& chunk, std::vector<uint8_t>& out);
    Result<std::vector<uint8_t>> read_chunk(int stream, size_t n);

private:
    AviFile() = default;
    friend class AviParser;

    files::Stream stream_;
    AviMainHeader header_;
    std::vector<AviStream> streams_;
    std::vector<AviChunk> index_;
    IndexSource index_source_ = IndexSource::MoviScan;
    Diagnostics diagnostics_;
};

}  // namespace restta::video
