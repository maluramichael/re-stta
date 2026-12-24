#include "audio/wav.h"

#include "core/binary.h"

#include <algorithm>
#include <cstring>
#include <string>

namespace restta::audio {

namespace {

bool id_is(const uint8_t* p, const char (&id)[5]) {
    return std::memcmp(p, id, 4) == 0;
}

void note(Diagnostics* diag, const char* code, std::string text) {
    if (diag) diag->push_back(Diagnostic{0, code, std::move(text)});
}

// Liest den fmt-Block. Fehlertext oder leer.
std::string parse_fmt(std::span<const uint8_t> chunk, WavInfo& info, Diagnostics* diag) {
    if (chunk.size() < 16) return "fmt-Block zu kurz (" + std::to_string(chunk.size()) + " Byte)";
    BinaryReader r(chunk);
    info.format = r.u16();
    info.channels = r.u16();
    info.rate = static_cast<int>(std::min<uint32_t>(r.u32(), 0x7fffffff));
    r.u32();  // Byte je Sekunde, nicht ausgewertet
    info.block_align = r.u16();
    info.bits = r.u16();

    if (info.channels != 1 && info.channels != 2)
        return "Kanäle " + std::to_string(info.channels) + " nicht unterstützt";
    if (info.rate <= 0) return "Abtastrate 0";

    if (info.format == static_cast<uint16_t>(WavFormat::Pcm)) {
        if (info.bits != 8 && info.bits != 16) return "PCM mit " + std::to_string(info.bits) + " Bit nicht unterstützt";
        if (info.block_align != info.channels * info.bits / 8)
            return "PCM: nBlockAlign " + std::to_string(info.block_align) + " passt nicht zu Kanälen und Bit";
        info.samples_per_block = 1;
        return {};
    }
    if (info.format != static_cast<uint16_t>(WavFormat::MsAdpcm))
        return "Format " + std::to_string(info.format) + " nicht unterstützt (nur PCM und MS ADPCM)";

    if (info.bits != 4) return "MS ADPCM mit " + std::to_string(info.bits) + " Bit nicht unterstützt";
    const int capacity = adpcm::frames_in_block(static_cast<size_t>(info.block_align), info.channels);
    if (capacity <= 2) return "MS ADPCM: nBlockAlign " + std::to_string(info.block_align) + " zu klein";

    if (chunk.size() < 22) {
        // MS-ADPCM-fmt ohne Erweiterung ist nach dem Format ungültig; statt abzulehnen gelten Standardwerte (kommt in
        // der Installation nicht vor).
        info.samples_per_block = capacity;
        info.coefs.assign(adpcm::kStandardCoefs.begin(), adpcm::kStandardCoefs.end());
        note(diag, "wav-adpcm-fmt", "MS ADPCM ohne fmt-Erweiterung, Standardkoeffizienten");
        return {};
    }
    r.u16();  // cbSize; die Blocklänge selbst ist maßgeblich
    info.samples_per_block = r.u16();
    const int num_coefs = r.u16();
    if (info.samples_per_block < 2 || info.samples_per_block > capacity)
        return "MS ADPCM: wSamplesPerBlock " + std::to_string(info.samples_per_block) + " passt nicht zu nBlockAlign " +
               std::to_string(info.block_align);
    if (num_coefs < 1) return "MS ADPCM ohne Koeffizienten";
    if (r.remaining() < static_cast<size_t>(num_coefs) * 4)
        return "MS ADPCM: " + std::to_string(num_coefs) + " Koeffizientenpaare passen nicht in den fmt-Block";
    info.coefs.resize(static_cast<size_t>(num_coefs));
    for (auto& c : info.coefs) {
        c.c1 = r.i16();
        c.c2 = r.i16();
    }
    return r.ok() ? std::string{} : std::string("fmt-Block zu kurz");
}

}  // namespace

size_t adpcm_block_frames(const WavInfo& info, size_t bytes) {
    const int cap = adpcm::frames_in_block(bytes, info.channels);
    return static_cast<size_t>(std::max(0, std::min(cap, info.samples_per_block)));
}

adpcm::BlockFormat adpcm_format(const WavInfo& info) {
    return {info.channels, info.samples_per_block, info.coefs.data(), static_cast<int>(info.coefs.size())};
}

size_t WavInfo::data_frames() const {
    if (channels <= 0 || block_align <= 0) return 0;
    const size_t align = static_cast<size_t>(block_align);
    if (format == static_cast<uint16_t>(WavFormat::Pcm)) return data_size / align;
    const size_t full = data_size / align;
    const size_t rest = data_size % align;
    return full * adpcm_block_frames(*this, align) + (rest ? adpcm_block_frames(*this, rest) : 0);
}

size_t WavInfo::frames() const {
    const size_t n = data_frames();
    return has_fact ? std::min(n, static_cast<size_t>(fact_frames)) : n;
}

namespace {

// Stand beim Lesen der Blöcke vor data.
struct WavParse {
    WavInfo info;
    bool have_fmt = false;
    Diagnostics* diag = nullptr;
};

// data-Block ab body mit der Länge size laut Kopf; die Datei hat ab dort noch avail Byte.
void read_data(WavParse& p, size_t body, size_t size, size_t avail) {
    WavInfo& info = p.info;
    info.data_offset = body;
    info.data_size = size;
    if (size > avail) {
        info.data_size = avail;
        note(p.diag, "wav-data-short",
             "data meldet " + std::to_string(size) + " Byte, Datei hat ab dort " + std::to_string(avail));
    }
    // Was nach data kommt (LIST, cue, smpl), wird nicht gelesen: Bei ungerader Länge fehlt in vielen Dateien das
    // Füllbyte (ton-video.md 2.2).
    if (info.format == static_cast<uint16_t>(WavFormat::MsAdpcm) && !info.has_fact)
        note(p.diag, "wav-no-fact", "MS ADPCM ohne fact-Block, Länge aus den Blöcken");
}

// fmt- oder fact-Block (andere übergeht der Leser). Fehlertext oder leer.
std::string read_chunk(WavParse& p, const uint8_t* head, std::span<const uint8_t> chunk) {
    if (id_is(head, "fmt ")) {
        if (p.have_fmt) {
            note(p.diag, "wav-fmt-twice", "zweiter fmt-Block ignoriert");
            return {};
        }
        std::string err = parse_fmt(chunk, p.info, p.diag);
        if (!err.empty()) return err;
        p.have_fmt = true;
    } else if (id_is(head, "fact") && chunk.size() >= 4 && !p.info.has_fact) {
        p.info.has_fact = true;
        p.info.fact_frames = load_le32(chunk.data());
    }
    return {};
}

// PCM 8 oder 16 Bit: n Werte nach out.
void decode_pcm(const WavInfo& info, const uint8_t* data, size_t n, PcmBuffer& out) {
    if (info.bits == 8) {
        for (size_t i = 0; i < n; ++i) out.samples[i] = static_cast<int16_t>((data[i] - 128) * 256);
    } else {
        for (size_t i = 0; i < n; ++i) out.samples[i] = static_cast<int16_t>(load_le16(data + 2 * i));
    }
}

struct AdpcmDecoded {
    size_t frames = 0;
    int bad_blocks = 0;
};

// MS ADPCM Block für Block, höchstens want Frames nach out.
AdpcmDecoded decode_adpcm(const WavInfo& info, const uint8_t* data, size_t want, PcmBuffer& out) {
    const size_t channels = static_cast<size_t>(info.channels);
    const size_t align = static_cast<size_t>(info.block_align);
    const adpcm::BlockFormat format = adpcm_format(info);
    AdpcmDecoded r;
    for (size_t off = 0; off < info.data_size && r.frames < want; off += align) {
        const size_t bytes = std::min(align, info.data_size - off);
        const size_t block_frames = adpcm_block_frames(info, bytes);
        if (block_frames == 0) break;  // Rest kürzer als ein Blockkopf: trägt nichts
        const int limit = static_cast<int>(std::min(want - r.frames, block_frames));
        int16_t* dst = out.samples.data() + r.frames * channels;
        int got = adpcm::decode_block(data + off, bytes, format, {dst, limit});
        if (got == adpcm::kBadBlock) {
            // Kaputter Block (Prädiktorindex außerhalb der Tabelle): Stille, Länge bleibt.
            ++r.bad_blocks;
            std::fill(dst, dst + static_cast<size_t>(limit) * channels, int16_t{0});
            got = limit;
        }
        r.frames += static_cast<size_t>(got);
    }
    return r;
}

}  // namespace

Result<WavInfo> parse_wav(std::span<const uint8_t> file, Diagnostics* diag) {
    if (file.size() < 12 || !id_is(file.data(), "RIFF") || !id_is(file.data() + 8, "WAVE"))
        return Error{"keine RIFF/WAVE-Datei"};
    // Die Größe im RIFF-Kopf wird nicht ausgewertet: Maßgeblich sind die Blockköpfe und das Dateiende.
    WavParse p;
    p.diag = diag;
    size_t pos = 12;
    while (file.size() - pos >= 8) {
        const uint8_t* head = file.data() + pos;
        const size_t size = load_le32(head + 4);
        const size_t body = pos + 8;
        const size_t avail = file.size() - body;
        if (id_is(head, "data")) {
            if (!p.have_fmt) return Error{"data vor fmt"};
            read_data(p, body, size, avail);
            return std::move(p.info);
        }
        if (size > avail)
            return Error{"Block " + std::string(reinterpret_cast<const char*>(head), 4) + " über das Dateiende"};
        std::string err = read_chunk(p, head, file.subspan(body, size));
        if (!err.empty()) return Error{std::move(err)};
        // Vor data gilt die RIFF-Regel: Blöcke ungerader Länge haben ein Füllbyte.
        pos = body + size + (size & 1);
        if (pos > file.size()) break;
    }
    return Error{p.have_fmt ? "kein data-Block" : "kein fmt-Block"};
}

Result<PcmBuffer> decode_wav(const WavInfo& info, std::span<const uint8_t> file, Diagnostics* diag) {
    if (info.channels != 1 && info.channels != 2) return Error{"Kanäle nicht 1 oder 2"};
    if (info.data_offset > file.size() || info.data_size > file.size() - info.data_offset)
        return Error{"data liegt nicht in der Datei"};
    const uint8_t* data = file.data() + info.data_offset;
    const size_t channels = static_cast<size_t>(info.channels);
    const size_t want = info.frames();

    PcmBuffer out;
    out.rate = info.rate;
    out.channels = info.channels;
    out.samples.resize(want * channels);

    if (info.format == static_cast<uint16_t>(WavFormat::Pcm)) {
        decode_pcm(info, data, want * channels, out);
    } else if (info.format == static_cast<uint16_t>(WavFormat::MsAdpcm)) {
        if (info.coefs.empty() || info.block_align <= 0) return Error{"MS ADPCM ohne Koeffizienten"};
        const AdpcmDecoded r = decode_adpcm(info, data, want, out);
        if (r.bad_blocks)
            note(diag, "wav-bad-block", std::to_string(r.bad_blocks) + " kaputte ADPCM-Blöcke als Stille dekodiert");
        out.samples.resize(r.frames * channels);
    } else {
        return Error{"Format " + std::to_string(info.format) + " nicht unterstützt"};
    }

    // fact nennt bei 227 der 1050 Dateien der Installation genau einen Frame mehr, als die Blöcke tragen (auch der
    // ACM liefert dort einen weniger). Kein Sample wird erfunden; eigene Kennung, damit der Aufrufer diesen bekannten
    // Fall nicht als Warnung loggen muss.
    if (info.has_fact && out.frames() < info.fact_frames) {
        const bool one = out.frames() + 1 == info.fact_frames;
        note(diag, one ? "wav-fact-plus-1" : "wav-short",
             "fact nennt " + std::to_string(info.fact_frames) + " Frames, data trägt " + std::to_string(out.frames()));
    }
    return out;
}

Result<PcmBuffer> decode_wav(std::span<const uint8_t> file, Diagnostics* diag) {
    auto info = parse_wav(file, diag);
    if (!info) return Error{info.error()};
    return decode_wav(*info, file, diag);
}

}  // namespace restta::audio
