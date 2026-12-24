#include "video/avi.h"

#include "core/binary.h"

#include <algorithm>
#include <span>
#include <utility>

namespace restta::video {

namespace {

constexpr int64_t kChunkHeader = 8;
constexpr uint32_t kMaxHdrlSize = 1u << 20;   // hdrl der Installation: 308 bzw. 342 Byte
constexpr uint32_t kMaxIdx1Size = 64u << 20;  // idx1 der Installation: höchstens 34 208 Byte

bool fourcc_eq(const FourCC& a, const FourCC& b) {
    return a == b;
}

// Kennungen bestehen aus druckbaren ASCII-Zeichen (auch Leerzeichen, "rec ", "AVI "). Grundlage der Prüfung, ob an
// einer Stelle ein Chunk-Kopf steht (fehlendes Füllbyte, Index gegen movi).
bool plausible_id(const FourCC& f) {
    for (const char c : f) {
        const auto u = static_cast<unsigned char>(c);
        if (u < 0x20 || u > 0x7e) return false;
    }
    return true;
}

// Stromnummer aus einer Chunk-Kennung wie "00dc" oder "01wb" (zwei Dezimalziffern), sonst -1.
int stream_of(const FourCC& id) {
    if (id[0] < '0' || id[0] > '9' || id[1] < '0' || id[1] > '9') return -1;
    return (id[0] - '0') * 10 + (id[1] - '0');
}

std::string num(int64_t v) {
    return std::to_string(v);
}

// Kennung und Länge eines Chunk-Kopfs.
struct ChunkHead {
    FourCC id{};
    uint32_t size = 0;
};

// Eintrag aus idx1 mit seinem Strom.
struct Idx1Entry {
    FourCC id;
    uint32_t flags, offset, size;
    int stream;
};

// strh lesen; false, wenn der Block zu kurz ist.
bool read_strh(std::span<const uint8_t> c, AviStream& st) {
    // AVISTREAMHEADER: 48 Byte bis sample_size, dann rcFrame als 4 x int16 (56 Byte, aviriff.h) oder 4 x int32
    // (64 Byte, RECT in vfw.h; so in allen drei Videos der Installation).
    if (c.size() < 48) return false;
    BinaryReader r(c);
    st.fcc_type = fourcc_at(r.bytes(4).data());
    st.handler = fourcc_at(r.bytes(4).data());
    st.flags = r.u32();
    st.priority = r.u16();
    st.language = r.u16();
    st.initial_frames = r.u32();
    st.scale = r.u32();
    st.rate = r.u32();
    st.start = r.u32();
    st.length = r.u32();
    st.suggested_buffer_size = r.u32();
    st.quality = r.u32();
    st.sample_size = r.u32();
    if (c.size() >= 64) {
        st.frame_left = r.i32();
        st.frame_top = r.i32();
        st.frame_right = r.i32();
        st.frame_bottom = r.i32();
    } else if (c.size() >= 56) {
        st.frame_left = r.i16();
        st.frame_top = r.i16();
        st.frame_right = r.i16();
        st.frame_bottom = r.i16();
    }
    if (fourcc_eq(st.fcc_type, fourcc("vids"))) {
        st.type = StreamType::Video;
    } else if (fourcc_eq(st.fcc_type, fourcc("auds"))) {
        st.type = StreamType::Audio;
    }
    return true;
}

// BITMAPINFOHEADER (mindestens 40 Byte).
BitmapInfo read_bitmap_info(std::span<const uint8_t> c) {
    BinaryReader r(c);
    BitmapInfo b;
    b.header_size = r.u32();
    b.width = r.i32();
    b.height = r.i32();
    b.planes = r.u16();
    b.bit_count = r.u16();
    b.compression = fourcc_at(r.bytes(4).data());
    b.image_size = r.u32();
    b.x_pels_per_meter = r.i32();
    b.y_pels_per_meter = r.i32();
    b.colors_used = r.u32();
    b.colors_important = r.u32();
    return b;
}

}  // namespace

// Liest Kopf und Index in ein AviFile. Alle Längen werden gegen das Ende des Elternblocks geprüft.
class AviParser {
public:
    explicit AviParser(AviFile& f) : f_(f), s_(f.stream_) {}

    Status run();

private:
    void diag(std::string code, std::string text) { f_.diagnostics_.push_back({0, std::move(code), std::move(text)}); }

    // Kopf an pos lesen; false, wenn kein Platz bis end oder Lesefehler.
    bool header_at(int64_t pos, int64_t end, ChunkHead& h) {
        if (pos < 0 || pos + kChunkHeader > end) return false;
        uint8_t raw[8];
        if (!s_.seek(pos) || !s_.read_exact(raw, sizeof raw)) return false;
        h.id = fourcc_at(raw);
        h.size = load_le32(raw + 4);
        return true;
    }
    bool plausible_header_at(int64_t pos, int64_t end) {
        ChunkHead h;
        return header_at(pos, end, h) && plausible_id(h.id);
    }
    bool read_bytes(int64_t pos, uint32_t n, std::vector<uint8_t>& out) {
        out.resize(n);
        return n == 0 || (s_.seek(pos) && s_.read_exact(out.data(), n));
    }

    // Länge eines Chunks an pos auf das Ende des Elternblocks begrenzen (Meldung bei Überlauf).
    uint32_t clamp_size(int64_t pos, const ChunkHead& h, int64_t end, const char* where) {
        const int64_t avail = end - (pos + kChunkHeader);
        if (static_cast<int64_t>(h.size) <= avail) return h.size;
        diag("avi-len", std::string("Chunk ") + fourcc_text(h.id) + " an " + num(pos) + " in " + where + ": Länge " +
                            num(h.size) + " reicht über das Ende, gekürzt auf " + num(avail));
        return static_cast<uint32_t>(avail);
    }

    // Nächster Chunk hinter einem Chunk mit Daten ab data und Länge size. RIFF verlangt ein Füllbyte nach ungerader
    // Länge. Fehlt es (in 187 WAV-Dateien der Installation, ton-video.md 2.2) und steht direkt hinter den Daten ein
    // plausibler Kopf, an der Stelle mit Füllbyte aber keiner, geht es ohne Füllbyte weiter.
    int64_t next_after(int64_t data, uint32_t size, int64_t end) {
        const int64_t plain = data + size;
        if ((size & 1) == 0) return plain;
        const int64_t padded = plain + 1;
        if (padded + kChunkHeader <= end && plausible_header_at(padded, end)) return padded;
        if (plausible_header_at(plain, end)) {
            diag("avi-pad", "Füllbyte nach ungerader Länge fehlt an " + num(plain));
            return plain;
        }
        return padded;
    }

    // RIFF-Kopf prüfen; riff_end: Ende des RIFF-Blocks, auf das Dateiende begrenzt.
    Status read_riff_head(int64_t& riff_end);
    // Chunk an pos auf der obersten Ebene (LIST hdrl, LIST movi, idx1).
    Status top_chunk(int64_t pos, const ChunkHead& h);
    Status list_chunk(int64_t data, uint32_t size);
    void idx1_chunk(int64_t pos, uint32_t size);
    Status check_header() const;
    Status parse_hdrl(std::span<const uint8_t> d);
    Status parse_strl(std::span<const uint8_t> d, int number);
    void parse_strf(AviStream& st);
    void parse_strf_audio(AviStream& st, const std::string& who);
    void parse_adpcm(WaveFormat& w, const std::string& who);
    void build_index();
    bool index_from_idx1();
    std::vector<Idx1Entry> idx1_entries();
    // Bezug der idx1-Offsets (movi oder 0), -1 wenn keiner passt.
    int64_t idx1_base(const std::vector<Idx1Entry>& entries);
    void index_from_movi();
    // Chunk aus movi in den Index (nur Chunks bekannter Ströme).
    void index_movi_chunk(const ChunkHead& h, int64_t data, std::vector<bool>& seen_video);

    AviFile& f_;
    files::Stream& s_;
    bool have_hdrl_ = false;
    bool have_avih_ = false;
    int64_t movi_ = -1;  // Position der Kennung "movi" (Bezug relativer idx1-Offsets)
    int64_t movi_end_ = 0;
    bool have_idx1_ = false;
    std::vector<uint8_t> idx1_;
};

// Chunks eines Puffers (hdrl, strl) durchlaufen: fn(id, Daten) je Chunk, LIST-Chunks mit Typ in den ersten 4 Byte.
template <typename Fn>
static void walk_memory(std::span<const uint8_t> d, const char* where, Diagnostics& diags, Fn fn) {
    size_t pos = 0;
    while (pos + kChunkHeader <= d.size()) {
        const FourCC id = fourcc_at(d.data() + pos);
        uint32_t size = load_le32(d.data() + pos + 4);
        const size_t data = pos + kChunkHeader;
        const size_t avail = d.size() - data;
        if (size > avail) {
            diags.push_back({0, "avi-len",
                             std::string("Chunk ") + fourcc_text(id) + " in " + where + ": Länge " + num(size) +
                                 " reicht über das Ende, gekürzt auf " + num(static_cast<int64_t>(avail))});
            size = static_cast<uint32_t>(avail);
        }
        fn(id, d.subspan(data, size));
        size_t next = data + size;
        if (size & 1) {
            // Füllbyte wie in next_after: ohne es weiter, wenn nur dort ein plausibler Kopf steht.
            const bool padded_ok = next + 1 + kChunkHeader <= d.size() && plausible_id(fourcc_at(d.data() + next + 1));
            const bool plain_ok = next + kChunkHeader <= d.size() && plausible_id(fourcc_at(d.data() + next));
            if (!padded_ok && plain_ok) {
                diags.push_back({0, "avi-pad", std::string("Füllbyte fehlt in ") + where});
            } else {
                ++next;
            }
        }
        pos = next;
    }
}

Status AviParser::read_riff_head(int64_t& riff_end) {
    const int64_t file_size = s_.size();
    uint8_t head[12];
    if (file_size < 12 || !s_.seek(0) || !s_.read_exact(head, sizeof head)) return Error{"AVI: Datei zu kurz"};
    if (!fourcc_eq(fourcc_at(head), fourcc("RIFF"))) return Error{"AVI: kein RIFF"};
    if (!fourcc_eq(fourcc_at(head + 8), fourcc("AVI "))) {
        return Error{"AVI: RIFF-Typ " + fourcc_text(fourcc_at(head + 8)) + " statt AVI"};
    }
    riff_end = kChunkHeader + static_cast<int64_t>(load_le32(head + 4));
    if (riff_end > file_size) {
        diag("avi-len",
             "RIFF-Länge " + num(riff_end - kChunkHeader) + " reicht über das Dateiende (" + num(file_size) + ")");
        riff_end = file_size;
    } else if (file_size - riff_end >= kChunkHeader) {
        // Weitere RIFF-Teile (AVIX, OpenDML) kommen in der Installation nicht vor.
        diag("avi-tail", num(file_size - riff_end) + " Byte hinter dem RIFF-Block ignoriert");
    }
    return Ok{};
}

Status AviParser::run() {
    int64_t riff_end = 0;
    if (Status st = read_riff_head(riff_end); !st) return st;
    int64_t pos = 12;
    while (pos + kChunkHeader <= riff_end) {
        ChunkHead h;
        if (!header_at(pos, riff_end, h)) return Error{"AVI: Lesefehler an " + num(pos)};
        h.size = clamp_size(pos, h, riff_end, "RIFF");
        if (Status st = top_chunk(pos, h); !st) return st;
        pos = next_after(pos + kChunkHeader, h.size, riff_end);
    }
    if (Status st = check_header(); !st) return st;
    if (f_.header_.streams != f_.streams_.size()) {
        diag("avi-streams", "avih nennt " + num(f_.header_.streams) + " Ströme, hdrl enthält " +
                                num(static_cast<int64_t>(f_.streams_.size())));
    }
    build_index();
    return Ok{};
}

Status AviParser::top_chunk(int64_t pos, const ChunkHead& h) {
    const int64_t data = pos + kChunkHeader;
    if (fourcc_eq(h.id, fourcc("LIST")) && h.size >= 4) return list_chunk(data, h.size);
    if (fourcc_eq(h.id, fourcc("idx1"))) idx1_chunk(pos, h.size);
    return Ok{};
}

Status AviParser::list_chunk(int64_t data, uint32_t size) {
    uint8_t t[4];
    if (!s_.seek(data) || !s_.read_exact(t, 4)) return Error{"AVI: Lesefehler an " + num(data)};
    const FourCC type = fourcc_at(t);
    if (fourcc_eq(type, fourcc("hdrl")) && !have_hdrl_) {
        if (size > kMaxHdrlSize) return Error{"AVI: hdrl zu groß (" + num(size) + " Byte)"};
        std::vector<uint8_t> hdrl;
        if (!read_bytes(data + 4, size - 4, hdrl)) return Error{"AVI: hdrl nicht lesbar"};
        if (Status st = parse_hdrl(hdrl); !st) return st;
        have_hdrl_ = true;
    } else if (fourcc_eq(type, fourcc("movi")) && movi_ < 0) {
        movi_ = data;
        movi_end_ = data + size;
    }
    return Ok{};
}

void AviParser::idx1_chunk(int64_t pos, uint32_t size) {
    if (have_idx1_) {
        diag("avi-idx1", "zweiter idx1 an " + num(pos) + " ignoriert");
    } else if (size > kMaxIdx1Size) {
        diag("avi-idx1", "idx1 zu groß (" + num(size) + " Byte), Durchlauf durch movi");
    } else if (!read_bytes(pos + kChunkHeader, size, idx1_)) {
        diag("avi-idx1", "idx1 nicht lesbar, Durchlauf durch movi");
    } else {
        have_idx1_ = true;
    }
}

Status AviParser::check_header() const {
    if (!have_hdrl_) return Error{"AVI: LIST hdrl fehlt"};
    if (!have_avih_) return Error{"AVI: avih fehlt"};
    if (f_.streams_.empty()) return Error{"AVI: keine Ströme in hdrl"};
    if (movi_ < 0) return Error{"AVI: LIST movi fehlt"};
    return Ok{};
}

Status AviParser::parse_hdrl(std::span<const uint8_t> d) {
    Status result = Ok{};
    int number = 0;
    walk_memory(d, "hdrl", f_.diagnostics_, [&](const FourCC& id, std::span<const uint8_t> c) {
        if (!result) return;
        if (fourcc_eq(id, fourcc("avih"))) {
            if (have_avih_) return;
            if (c.size() < 40) {
                result = Error{"AVI: avih zu kurz (" + num(static_cast<int64_t>(c.size())) + " Byte)"};
                return;
            }
            BinaryReader r(c);
            AviMainHeader& h = f_.header_;
            h.micro_seconds_per_frame = r.u32();
            h.max_bytes_per_second = r.u32();
            h.padding_granularity = r.u32();
            h.flags = r.u32();
            h.total_frames = r.u32();
            h.initial_frames = r.u32();
            h.streams = r.u32();
            h.suggested_buffer_size = r.u32();
            h.width = r.u32();
            h.height = r.u32();
            have_avih_ = true;
        } else if (fourcc_eq(id, fourcc("LIST")) && c.size() >= 4 && fourcc_eq(fourcc_at(c.data()), fourcc("strl"))) {
            result = parse_strl(c.subspan(4), number++);
        }
    });
    return result;
}

Status AviParser::parse_strl(std::span<const uint8_t> d, int number) {
    AviStream st;
    st.number = number;
    bool have_strh = false, have_strf = false;
    Status result = Ok{};
    walk_memory(d, "strl", f_.diagnostics_, [&](const FourCC& id, std::span<const uint8_t> c) {
        if (fourcc_eq(id, fourcc("strh")) && !have_strh) {
            if (!read_strh(c, st)) {
                result = Error{"AVI: strh von Strom " + num(number) + " zu kurz (" +
                               num(static_cast<int64_t>(c.size())) + " Byte)"};
                return;
            }
            have_strh = true;
        } else if (fourcc_eq(id, fourcc("strf")) && !have_strf) {
            st.format.assign(c.begin(), c.end());
            have_strf = true;
        } else if (fourcc_eq(id, fourcc("strn")) && st.name.empty()) {
            BinaryReader r(c);
            st.name = r.fixed_string(c.size());  // endet am NUL, auch ohne NUL lesbar
        }
    });
    if (!result) return result;
    if (!have_strh) return Error{"AVI: strh von Strom " + num(number) + " fehlt"};
    if (have_strf) {
        parse_strf(st);
    } else {
        diag("avi-strf", "strf von Strom " + num(number) + " fehlt");
    }
    if (st.scale == 0 || st.rate == 0) {
        diag("avi-rate", "Strom " + num(number) + ": rate " + num(st.rate) + " / scale " + num(st.scale));
    }
    f_.streams_.push_back(std::move(st));
    return Ok{};
}

void AviParser::parse_strf(AviStream& st) {
    const std::span<const uint8_t> c(st.format);
    const std::string who = "strf von Strom " + num(st.number);
    if (st.type == StreamType::Video) {
        if (c.size() < 40) {
            diag("avi-strf", who + ": BITMAPINFOHEADER zu kurz (" + num(static_cast<int64_t>(c.size())) + " Byte)");
            return;
        }
        st.video = read_bitmap_info(c);
    } else if (st.type == StreamType::Audio) {
        parse_strf_audio(st, who);
    }
}

void AviParser::parse_strf_audio(AviStream& st, const std::string& who) {
    const std::span<const uint8_t> c(st.format);
    if (c.size() < 16) {
        diag("avi-strf", who + ": WAVEFORMAT zu kurz (" + num(static_cast<int64_t>(c.size())) + " Byte)");
        return;
    }
    BinaryReader r(c);
    WaveFormat w;
    w.format_tag = r.u16();
    w.channels = r.u16();
    w.sample_rate = r.u32();
    w.bytes_per_second = r.u32();
    w.block_align = r.u16();
    w.bits_per_sample = r.u16();
    if (c.size() >= 18) {
        w.extra_size = r.u16();
        size_t n = w.extra_size;
        if (n > r.remaining()) {
            diag("avi-strf",
                 who + ": cbSize " + num(w.extra_size) + ", vorhanden " + num(static_cast<int64_t>(r.remaining())));
            n = r.remaining();
        }
        const auto e = r.bytes(n);
        w.extra.assign(e.begin(), e.end());
    }
    if (w.format_tag == kWaveFormatMsAdpcm) parse_adpcm(w, who);
    st.audio = std::move(w);
}

void AviParser::parse_adpcm(WaveFormat& w, const std::string& who) {
    // Erweiterung MS ADPCM (wie im "fmt "-Block der WAV-Dateien, ton-video.md 2.2): Samples je Block, Zahl der
    // Koeffizientenpaare, Paare (i16, i16).
    BinaryReader x(w.extra);
    w.samples_per_block = x.u16();
    const int declared = x.u16();
    int n = std::min(declared, kMaxAdpcmCoefs);
    n = std::min(n, static_cast<int>(x.remaining() / 4));
    for (int i = 0; i < n; ++i) {
        w.coefs[i][0] = x.i16();
        w.coefs[i][1] = x.i16();
    }
    w.coef_count = std::max(n, 0);
    if (!x.ok() || w.coef_count != declared) {
        diag("avi-adpcm",
             who + ": " + num(declared) + " Koeffizientenpaare angegeben, " + num(w.coef_count) + " gelesen");
    }
    if (w.block_align == 0 || w.samples_per_block == 0) {
        diag("avi-adpcm",
             who + ": block_align " + num(w.block_align) + ", samples_per_block " + num(w.samples_per_block));
    }
}

void AviParser::build_index() {
    if (!have_idx1_ || !index_from_idx1()) index_from_movi();
    for (uint32_t i = 0; i < f_.index_.size(); ++i) {
        f_.streams_[static_cast<size_t>(f_.index_[i].stream)].chunks.push_back(i);
    }
}

std::vector<Idx1Entry> AviParser::idx1_entries() {
    if (idx1_.size() % 16 != 0) {
        diag("avi-idx1",
             "idx1-Länge " + num(static_cast<int64_t>(idx1_.size())) + " ist kein Vielfaches von 16, Rest ignoriert");
    }
    std::vector<Idx1Entry> entries;
    size_t foreign = 0;
    for (size_t p = 0; p + 16 <= idx1_.size(); p += 16) {
        Idx1Entry e{fourcc_at(&idx1_[p]), load_le32(&idx1_[p + 4]), load_le32(&idx1_[p + 8]), load_le32(&idx1_[p + 12]),
                    -1};
        if ((e.flags & kAviIfList) || fourcc_eq(e.id, fourcc("rec "))) continue;  // Einträge für LIST rec
        e.stream = stream_of(e.id);
        if (e.stream < 0 || e.stream >= static_cast<int>(f_.streams_.size())) {
            ++foreign;
            continue;
        }
        entries.push_back(e);
    }
    if (foreign) diag("avi-idx1", num(static_cast<int64_t>(foreign)) + " idx1-Einträge ohne gültigen Strom ignoriert");
    return entries;
}

int64_t AviParser::idx1_base(const std::vector<Idx1Entry>& entries) {
    // Kopf an movi + offset bzw. an offset muss Kennung und Länge des Eintrags tragen.
    const int64_t file_size = s_.size();
    auto matches = [&](int64_t at, const Idx1Entry& e) {
        ChunkHead h;
        return header_at(at, file_size, h) && h.id == e.id && h.size == e.size;
    };
    for (size_t i = 0; i < entries.size() && i < 8; ++i) {
        if (matches(movi_ + entries[i].offset, entries[i])) {
            f_.index_source_ = IndexSource::Idx1Relative;
            return movi_;
        }
        if (matches(entries[i].offset, entries[i])) {
            f_.index_source_ = IndexSource::Idx1Absolute;
            return 0;
        }
    }
    return -1;
}

// idx1: je Eintrag Kennung, Flags, Offset des Chunk-Kopfs, Länge (16 Byte). Ob die Offsets ab der Kennung "movi" oder
// ab Dateianfang zählen, legt der erste Eintrag fest, dessen Kopf an einer der beiden Stellen passt.
bool AviParser::index_from_idx1() {
    const std::vector<Idx1Entry> entries = idx1_entries();
    if (entries.empty()) {
        diag("avi-idx1", "idx1 ohne verwertbare Einträge, Durchlauf durch movi");
        return false;
    }
    const int64_t base = idx1_base(entries);
    if (base < 0) {
        diag("avi-idx1", "idx1 passt weder ab movi noch ab Dateianfang, Durchlauf durch movi");
        return false;
    }

    size_t dropped = 0;
    f_.index_.reserve(entries.size());
    for (const Idx1Entry& e : entries) {
        const int64_t data = base + e.offset + kChunkHeader;
        if (data < movi_ + 4 || data + e.size > movi_end_) {
            ++dropped;
            continue;
        }
        f_.index_.push_back({e.id, e.stream, e.flags, data, e.size});
    }
    if (dropped) {
        diag("avi-idx1", num(static_cast<int64_t>(dropped)) + " idx1-Einträge zeigen außerhalb von movi, ignoriert");
    }
    return true;
}

void AviParser::index_movi_chunk(const ChunkHead& h, int64_t data, std::vector<bool>& seen_video) {
    const int stream = stream_of(h.id);
    if (stream < 0 || stream >= static_cast<int>(f_.streams_.size())) return;
    const auto si = static_cast<size_t>(stream);
    uint32_t flags = 0;
    if (f_.streams_[si].type == StreamType::Audio) {
        flags = kAviIfKeyframe;
    } else if (f_.streams_[si].type == StreamType::Video && !seen_video[si]) {
        flags = kAviIfKeyframe;
        seen_video[si] = true;
    }
    f_.index_.push_back({h.id, stream, flags, data, h.size});
}

// Ohne idx1: movi der Reihe nach, LIST rec wird betreten, andere Listen, JUNK und ix## übersprungen.
void AviParser::index_from_movi() {
    f_.index_.clear();
    f_.index_source_ = IndexSource::MoviScan;
    std::vector<bool> seen_video(f_.streams_.size(), false);
    int64_t pos = movi_ + 4;
    while (pos + kChunkHeader <= movi_end_) {
        ChunkHead h;
        if (!header_at(pos, movi_end_, h)) {
            diag("avi-movi", "Lesefehler in movi an " + num(pos));
            return;
        }
        if (!plausible_id(h.id)) {
            diag("avi-movi", "kein Chunk-Kopf in movi an " + num(pos) + ", Durchlauf beendet");
            return;
        }
        h.size = clamp_size(pos, h, movi_end_, "movi");
        const int64_t data = pos + kChunkHeader;
        if (!fourcc_eq(h.id, fourcc("LIST"))) {
            index_movi_chunk(h, data, seen_video);
        } else {
            uint8_t t[4];
            if (h.size >= 4 && s_.seek(data) && s_.read_exact(t, 4) && fourcc_eq(fourcc_at(t), fourcc("rec "))) {
                pos = data + 4;  // Inhalt von rec liegt direkt dahinter, gleiche Ebene genügt
                continue;
            }
        }
        pos = next_after(data, h.size, movi_end_);
    }
}

// AviFile

Result<AviFile> AviFile::open(files::Stream stream) {
    if (!stream.is_open()) return Error{"AVI: Datei nicht offen"};
    AviFile f;
    f.stream_ = std::move(stream);
    AviParser p(f);
    if (const Status st = p.run(); !st) return Error{st.error()};
    return f;
}

Result<AviFile> AviFile::open(const files::FileSystem& fs, std::string_view path) {
    files::Stream s = fs.open(path);
    if (!s.is_open()) return Error{"AVI: Datei fehlt: " + std::string(path)};
    auto r = open(std::move(s));
    if (!r) return Error{r.error() + " (" + std::string(path) + ")"};
    return r;
}

int AviFile::find_stream(StreamType type, int nth) const {
    for (const AviStream& s : streams_) {
        if (s.type == type && nth-- == 0) return s.number;
    }
    return -1;
}

size_t AviFile::chunk_count(int stream) const {
    if (stream < 0 || static_cast<size_t>(stream) >= streams_.size()) return 0;
    return streams_[static_cast<size_t>(stream)].chunks.size();
}

const AviChunk* AviFile::chunk(int stream, size_t n) const {
    if (n >= chunk_count(stream)) return nullptr;
    return &index_[streams_[static_cast<size_t>(stream)].chunks[n]];
}

Status AviFile::read_chunk(const AviChunk& c, std::vector<uint8_t>& out) {
    out.clear();
    if (!stream_.is_open()) return Error{"AVI: Datei nicht offen"};
    if (c.offset < kChunkHeader || c.offset + static_cast<int64_t>(c.size) > stream_.size()) {
        return Error{"AVI: Chunk " + fourcc_text(c.id) + " an " + num(c.offset) + " liegt außerhalb der Datei"};
    }
    uint8_t h[8];
    if (!stream_.seek(c.offset - kChunkHeader) || !stream_.read_exact(h, sizeof h)) {
        return Error{"AVI: Lesefehler an " + num(c.offset - kChunkHeader)};
    }
    if (fourcc_at(h) != c.id) {
        return Error{"AVI: an " + num(c.offset - kChunkHeader) + " steht " + fourcc_text(fourcc_at(h)) + " statt " +
                     fourcc_text(c.id)};
    }
    out.resize(c.size);
    if (c.size && !stream_.read_exact(out.data(), c.size)) {
        out.clear();
        return Error{"AVI: Chunk " + fourcc_text(c.id) + " an " + num(c.offset) + " nicht lesbar"};
    }
    return Ok{};
}

Result<std::vector<uint8_t>> AviFile::read_chunk(int stream, size_t n) {
    const AviChunk* c = chunk(stream, n);
    if (!c) return Error{"AVI: Strom " + num(stream) + " hat keinen Chunk " + num(static_cast<int64_t>(n))};
    std::vector<uint8_t> out;
    if (const Status st = read_chunk(*c, out); !st) return Error{st.error()};
    return out;
}

}  // namespace restta::video
