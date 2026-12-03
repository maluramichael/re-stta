// Indeo Video 5 (FourCC "IV50") dekodieren: eigener Dekoder für die drei Videos der Installation (Paket w6-indeo,
// Entscheidung 13.3, docs/engine/ton-video.md T10). Der Filmspieler (Streaming-Textur, Ton, Abbruch) kommt später.
//
// Belege: Das Original dekodiert nicht selbst; die D3D.dll spielt die Videos über DirectShow mit dem Indeo-Codec des
// Systems (video_stream_open 0x10015250, ton-video.md 3.8). Aufbau des Bitstroms nach öffentlichen Beschreibungen des
// Formats (Wavelet-Bänder, Makroblöcke, Huffman-Kodebücher aus Zeilenbeschreibungen, Run/Value-Tabellen,
// Bewegungsausgleich mit Halbpunkten) und dem Dekoder von libavcodec (indeo5.c, ivi.c, ivi_dsp.c, LGPL), der nur
// gelesen wurde; Struktur, Namen und Code sind eigen. Zahlentabellen des Formats stehen in indeo5_tables.cpp.
//
// Was die Videos der Installation nutzen (gemessen 3.12. mit einem eigenen Durchlauf über die Bildköpfe):
//   hasbro logo.avi        640x480, Größe aus der Standardtabelle (Index 0), je Ebene ein Band, nur Schlüsselbilder,
//                          Helligkeit Makroblock 16 mit 8x8-Blöcken, Farbe Makroblock 4 mit 4x4-Blöcken
//   bluetongue logo.avi    640x344 und starship troopers.avi 640x256: Größe im Kopf, vier Helligkeitsbänder
//                          (Wavelet 5/3), ein Farbband (Makroblock 8, Blöcke 4x4), alle fünf Bildarten, Halbpunkte
// Ohne Kacheln (eine Kachel je Band), GOP-Flags 0x81. Kacheln werden trotzdem verarbeitet.
//
// Ausgabe: YUV 4:1:0 (YVU9) wie im Strom, ein Farbwert je 4x4 Bildpunkte. Im Strom folgen die Ebenen in der
// Reihenfolge Y, V, U. Umrechnung nach RGBA mit frei wählbarem Zeilenabstand (Streaming-Textur 1024 breit).
//
// Fehlermodell: decode liefert bei kaputten Daten einen Fehler, liest nie über Puffergrenzen und stürzt nicht ab.
// Nach einem Fehler gelten Zwischenbilder als nicht dekodierbar, bis ein Schlüsselbild gelingt; frame() zeigt bis
// dahin das letzte fertige Bild.
// ABWEICHUNG: Wie der Indeo-Codec des Systems, den das Original über DirectShow nutzte, auf kaputte Daten reagiert, ist
// nicht bekannt; hier wird jeder Fehler gemeldet und überstanden (Entscheidung 13.5), geprüft mit gekippten Bits in
// echten Bildern (tests/video/test_indeo5.cpp).
#pragma once

#include "core/result.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace restta::video {

// ------------------------------------------------------------------ Bausteine des Formats (öffentlich für Tests)
namespace indeo5 {

// Bitleser des Formats: Felder ab dem niedrigsten Bit eines Bytes, das erste gelesene Bit ist Bit 0 des Ergebnisses.
// Hinter dem Ende liefert er Nullbits und merkt sich das (overrun).
class BitReader {
public:
    BitReader() = default;
    explicit BitReader(std::span<const uint8_t> data) : data_(data) {}

    uint32_t bits(int n);  // n von 0 bis 32
    bool bit();
    void align();  // zur nächsten Bytegrenze
    void skip(size_t n) { pos_ += n; }

    size_t position() const { return pos_; }  // in Bit ab dem Anfang
    size_t size_bits() const { return data_.size() * 8; }
    bool overrun() const { return overrun_ || pos_ > size_bits(); }

private:
    std::span<const uint8_t> data_;
    size_t pos_ = 0;
    bool overrun_ = false;
};

// Huffman-Kodebuch als Zeilenbeschreibung: Zeile r hat 2^extra_bits[r] Kodes. Ein Kode der Zeile r beginnt mit r
// Einsen, außer in der letzten Zeile gefolgt von einer Null, danach extra_bits[r] Bits (höchstes zuerst gelesen).
// Die Symbole werden über alle Zeilen durchgezählt; mehr als 256 gibt es nicht (der Rest der Zeilen entfällt).
struct CodebookDesc {
    uint8_t rows = 0;
    std::array<uint8_t, 16> extra_bits{};
};
constexpr int kMaxCodeBits = 13;  // längster erlaubter Kode
constexpr int kMaxSymbols = 256;

class Codebook {
public:
    Codebook() = default;
    // Prüft die Beschreibung: 1 bis 16 Zeilen, kein Kode über kMaxCodeBits Bit.
    static Result<Codebook> make(const CodebookDesc& desc);

    // Nächstes Symbol oder -1 bei einem Kode ohne Symbol.
    int decode(BitReader& br) const;
    int symbols() const { return symbols_; }
    const CodebookDesc& desc() const { return desc_; }

private:
    CodebookDesc desc_;
    std::array<uint16_t, 16> first_{};  // erstes Symbol je Zeile
    int symbols_ = 0;
};

// Run/Value-Tabelle für Koeffizienten: Symbol -> (Lauf, Wert); zwei Symbole sind Blockende und Flucht.
struct RunValue {
    uint8_t run;
    int8_t value;
};
struct RunValueMap {
    uint8_t end_symbol;
    uint8_t escape_symbol;
    std::array<RunValue, 256> entries;
};

struct PictureSize {
    uint16_t width;
    uint16_t height;
};

// Zahlentabellen des Formats (indeo5_tables.cpp).
extern const std::array<CodebookDesc, 8> kMacroblockCodebooks;  // Kopf: Index 0..6, ohne Angabe Index 7
extern const std::array<CodebookDesc, 8> kBlockCodebooks;
extern const std::array<RunValueMap, 9> kRunValueMaps;          // ohne Angabe im Bandkopf Index 8
extern const std::array<PictureSize, 15> kStandardSizes;        // Größenindex im GOP-Kopf, 15 = Größe folgt
extern const std::array<std::array<uint16_t, 64>, 5> kBase8Inter;  // Grundmatrizen 8x8 je Band (0: ohne Wavelet)
extern const std::array<std::array<uint16_t, 64>, 5> kBase8Intra;
extern const std::array<uint16_t, 16> kBase4Inter;  // Grundmatrix 4x4 (Farbe)
extern const std::array<uint16_t, 16> kBase4Intra;
extern const std::array<std::array<uint8_t, 24>, 5> kLevel8Inter;  // Quantisierungsstufe 0..23 -> Faktor
extern const std::array<std::array<uint8_t, 24>, 5> kLevel8Intra;
extern const std::array<uint8_t, 24> kLevel4Inter;
extern const std::array<uint8_t, 24> kLevel4Intra;

// Abtastfolgen der Koeffizienten (Position im Block, Zeile * Größe + Spalte), aus Regeln berechnet.
const std::array<uint8_t, 64>& zigzag8();
const std::array<uint8_t, 16>& zigzag4();
const std::array<uint8_t, 64>& columns8();  // spaltenweise: erst Spalte 0 von oben nach unten

// Vorzeichen im niedrigsten Bit: 0, 1, 2, 3, 4 -> 0, 1, -1, 2, -2.
constexpr int to_signed(uint32_t v) {
    return (v & 1) ? static_cast<int>((v >> 1) + 1) : -static_cast<int>(v >> 1);
}

}  // namespace indeo5

// ------------------------------------------------------------------ Bild und Dekoder

// YUV 4:1:0: Helligkeit width x height, Farbe chroma_width x chroma_height ((w + 3) / 4, (h + 3) / 4); Zeilen von
// oben, dicht gepackt.
struct YuvFrame {
    int width = 0;
    int height = 0;
    int chroma_width = 0;
    int chroma_height = 0;
    std::vector<uint8_t> y, u, v;
};

enum class Indeo5FrameType : uint8_t {
    Intra = 0,           // Schlüsselbild mit GOP-Kopf
    Inter = 1,           // Zwischenbild, Bezug für Folgebilder
    InterScalable = 2,   // Zwischenbild der Skalierbarkeit (eigene Bezugskette)
    InterDroppable = 3,  // Zwischenbild ohne Nachfolger
    Null = 4,            // leeres Bild: das vorige bleibt stehen
};

struct Indeo5Frame {
    Indeo5FrameType type = Indeo5FrameType::Intra;
    int number = 0;        // Bildnummer im Kopf (8 Bit, läuft über)
    bool changed = false;  // false: Bild wie zuvor (Null-Bild oder leerer Chunk)
};

class Indeo5Decoder {
public:
    // Größe aus dem AVI-Kopf (strf); der GOP-Kopf des Stroms gilt vor ihr. Anfangs ist das Bild schwarz.
    Indeo5Decoder(int width, int height);
    ~Indeo5Decoder();
    Indeo5Decoder(Indeo5Decoder&&) noexcept;
    Indeo5Decoder& operator=(Indeo5Decoder&&) noexcept;
    Indeo5Decoder(const Indeo5Decoder&) = delete;
    Indeo5Decoder& operator=(const Indeo5Decoder&) = delete;

    // Ein Videochunk ("00dc"). Bei Erfolg liegt das Bild in frame().
    Result<Indeo5Frame> decode(std::span<const uint8_t> chunk);

    const YuvFrame& frame() const;
    int width() const;
    int height() const;
    // Ob der Strom Wavelet-Bänder nutzt (nach dem ersten Schlüsselbild bekannt).
    bool scalable() const;

private:
    struct State;
    std::unique_ptr<State> s_;
};

// YUV 4:1:0 nach RGBA (Alpha 255). Annahme: BT.601 mit begrenztem Bereich (Y 16..235), wie ihn Video for Windows für
// YVU9 üblich nimmt; nicht gegen den Codec des Originals geprüft. Farbe bilinear auf volle Auflösung.
// out: Zeilen von oben, Zeilenabstand pitch in Byte (mindestens width * 4); false bei zu kleinem Ziel.
bool yuv410_to_rgba(const YuvFrame& in, std::span<uint8_t> out, size_t pitch);
std::vector<uint8_t> yuv410_to_rgba(const YuvFrame& in);  // dicht, width * height * 4 Byte

}  // namespace restta::video
