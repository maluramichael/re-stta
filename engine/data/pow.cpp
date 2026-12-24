// POW-Container lesen (Schnittstelle und Aufbau in data/pow.h).
//
// Ablauf wie pow_open_record_54cb50: Dateikopf (pow_read_header_54c8b0), dann je Block der Blockkopf
// (pow_read_chunk_header_54c960) und je Eintrag der Eintragskopf (pow_read_sub_entry_54ca60), die Daten werden
// übersprungen (pow_skip_chunk_data_54cb20 springt um Kopf +0x08 weiter). Daten liefert data() über die
// Dateiposition im Eintragskopf +0x0c, so wie pow_chunk_load_data_54ccd0 per fseek dorthin springt.
//
// ABWEICHUNG: Das Original hält die Datei offen und lädt die Daten eines Eintrags erst bei Bedarf (0x54ccd0, einmal
// je Eintrag). Hier liegt die ganze Datei im Speicher (größte terrain.ter rund 2 MB), data() ist ein Ausschnitt.
//
// ABWEICHUNG: Das Original prüft keine Länge. Ein kurzer Blockkopf lässt 0x54c960 nullptr liefern, das übergeht
// 0x54cb50 und liest die Einträge in den vorigen Block (bzw. stürzt beim ersten Block ab); Längen und Positionen
// werden ungeprüft für fseek/fread genommen. Hier ist jede Länge und Position gegen die Dateigröße geprüft, Fehler
// liefern einen Text statt eines Absturzes.
//
// ABWEICHUNG: Zusätzlich verlangt parse die Werte, die das Original liest, aber nicht nutzt, so wie sie in allen 25
// terrain.ter stehen (geprüft mit dem Datentest in tests/data/test_pow.cpp): Kopf +0x100 plus 0x130 gleich
// Dateigröße, +0x108 gleich Summe der Einträge, Block +0x0c gleich Summe aus 0x18 und Datenlänge je Eintrag,
// Block +0x14 gleich Position des ersten Eintragskopfs, Eintrag +0x0c gleich Position des Kopfs plus 0x18, nichts
// hinter dem letzten Eintrag. Grund: Die Schnittstelle hat keine Diagnosen, und eine Datei, deren Längen sich
// widersprechen, ist kaputt; besser ein Fehler beim Laden als falsche Daten in der Welt.
#include "data/pow.h"

#include "core/binary.h"

#include <utility>

namespace restta::data {
namespace {

// Kopf +0x000: Name, char[256].
constexpr size_t kPowNameSize = 0x100;

std::string hex(uint64_t v) {
    static const char digits[] = "0123456789abcdef";
    std::string s;
    do {
        s.insert(s.begin(), digits[v & 0xf]);
        v >>= 4;
    } while (v);
    return "0x" + s;
}

FourCC read_tag(BinaryReader& r) {
    FourCC t{};
    for (char& c : t) c = static_cast<char>(r.u8());
    return t;
}

// Bereich [offset, offset + size) liegt in einer Datei der Größe n (ohne Überlauf, size_t ist unter Win32 32 Bit).
bool range_ok(uint64_t offset, uint64_t size, uint64_t n) {
    return offset <= n && size <= n - offset;
}

// Block- und Eintragsköpfe hinter dem Dateikopf; n: Dateigröße.
struct PowReader {
    BinaryReader& r;
    size_t n;

    Result<PowBlock> read_block(uint32_t b, uint32_t block_count);
    Result<PowEntry> read_entry(const std::string& where, uint32_t e, uint32_t entry_count);
};

Result<PowBlock> PowReader::read_block(uint32_t b, uint32_t block_count) {
    const size_t block_pos = r.pos();
    if (!r.has(kPowBlockHeaderSize))
        return Error{"POW: Blockkopf " + std::to_string(b) + " von " + std::to_string(block_count) + " an " +
                     hex(block_pos) + " hinter dem Dateiende"};
    PowBlock block;
    r.skip(8);                             // +0x00, +0x04: Zeigerreste
    block.tag = read_tag(r);               // +0x08
    block.size = r.u32();                  // +0x0c
    const uint32_t entry_count = r.u32();  // +0x10
    block.offset = r.u32();                // +0x14
    r.skip(8);                             // +0x18, +0x1c: im Speicher Listenzeiger
    if (!r.ok()) return Error{"POW: Blockkopf " + std::to_string(b) + " nicht lesbar"};

    const std::string where = "POW: Block " + std::to_string(b) + " (" + fourcc_text(block.tag) + ")";
    if (block.offset != r.pos())
        return Error{where + ": Position +0x14 " + hex(block.offset) + " statt " + hex(r.pos())};
    if (!range_ok(block.offset, block.size, n))
        return Error{where + ": Länge " + hex(block.size) + " ab " + hex(block.offset) +
                     " reicht hinter das Dateiende " + hex(n)};

    uint64_t block_bytes = 0;
    for (uint32_t e = 0; e < entry_count; ++e) {
        Result<PowEntry> entry_read = read_entry(where, e, entry_count);
        if (!entry_read.ok()) return Error{entry_read.error()};
        block_bytes += kPowEntryHeaderSize + uint64_t{entry_read->size};
        block.entries.push_back(*entry_read);
    }
    if (block_bytes != block.size)
        return Error{where + ": Länge +0x0c " + hex(block.size) + " statt Summe der Einträge " + hex(block_bytes)};
    return block;
}

Result<PowEntry> PowReader::read_entry(const std::string& where, uint32_t e, uint32_t entry_count) {
    const size_t entry_pos = r.pos();
    if (!r.has(kPowEntryHeaderSize))
        return Error{where + ": Eintragskopf " + std::to_string(e) + " von " + std::to_string(entry_count) + " an " +
                     hex(entry_pos) + " hinter dem Dateiende"};
    PowEntry entry;
    r.skip(4);                // +0x00: Zeigerrest
    entry.tag = read_tag(r);  // +0x04
    entry.size = r.u32();     // +0x08
    entry.offset = r.u32();   // +0x0c
    r.skip(8);                // +0x10, +0x14: im Speicher Verkettung und Datenpuffer
    if (!r.ok()) return Error{where + ": Eintragskopf " + std::to_string(e) + " nicht lesbar"};

    const std::string ewhere = where + ", Eintrag " + std::to_string(e) + " (" + fourcc_text(entry.tag) + ")";
    if (!range_ok(entry.offset, entry.size, n))
        return Error{ewhere + ": Daten " + hex(entry.size) + " Byte ab " + hex(entry.offset) +
                     " reichen hinter das Dateiende " + hex(n)};
    if (entry.offset != r.pos())
        return Error{ewhere + ": Datenposition +0x0c " + hex(entry.offset) + " statt " + hex(r.pos())};
    // Daten überspringen wie pow_skip_chunk_data_54cb20.
    if (!r.skip(entry.size)) return Error{ewhere + ": Daten reichen hinter das Dateiende"};
    return entry;
}

}  // namespace

Result<PowFile> PowFile::parse(std::vector<uint8_t> file) {
    const size_t n = file.size();
    if (n < kPowHeaderSize)
        return Error{"POW: Datei zu kurz für den Kopf (" + std::to_string(n) + " von " + hex(kPowHeaderSize) +
                     " Byte)"};

    PowFile pow;
    BinaryReader r(file.data(), n);

    // Dateikopf (pow_read_header_54c8b0 liest +0x100, +0x104, +0x108 und +0x128; der Name kommt aus der Datei).
    pow.name_ = r.fixed_string(kPowNameSize);
    const uint32_t data_size = r.u32();    // +0x100
    const uint32_t block_count = r.u32();  // +0x104
    const uint32_t entry_total = r.u32();  // +0x108
    r.seek(kPowHeaderSize);                // +0x10c bis +0x12f: Reste des Exporters, +0x128 = 0x130 (nicht gebraucht)
    if (!r.ok()) return Error{"POW: Kopf nicht lesbar"};
    if (uint64_t{data_size} + kPowHeaderSize != n)
        return Error{"POW: Kopf +0x100 (" + hex(data_size) + ") plus 0x130 passt nicht zur Dateigröße " + hex(n)};

    // Kein reserve mit Zahlen aus der Datei: Ein falsches +0x104 darf keinen großen Speicher anfordern. Jeder Block
    // braucht mindestens seinen Kopf, also endet die Schleife bei kaputter Zahl spätestens am Dateiende.
    PowReader reader{r, n};
    uint64_t entries_seen = 0;
    for (uint32_t b = 0; b < block_count; ++b) {
        Result<PowBlock> block = reader.read_block(b, block_count);
        if (!block.ok()) return Error{block.error()};
        entries_seen += block->entries.size();
        pow.blocks_.push_back(block.take());
    }

    if (entries_seen != entry_total)
        return Error{"POW: Kopf +0x108 nennt " + std::to_string(entry_total) + " Einträge, gelesen " +
                     std::to_string(entries_seen)};
    if (!r.at_end())
        return Error{"POW: " + std::to_string(r.remaining()) + " Byte hinter dem letzten Block an " + hex(r.pos())};

    pow.bytes_ = std::move(file);
    return pow;
}

std::vector<const PowBlock*> PowFile::find(std::string_view tag) const {
    // Wie die Kette gleicher Kennungen (chain_114_find_by_key_54cc00, field1c_or_zero_54cc40): Dateireihenfolge.
    std::vector<const PowBlock*> out;
    for (const auto& b : blocks_)
        if (fourcc_is(b.tag, tag)) out.push_back(&b);
    return out;
}

std::span<const uint8_t> PowFile::data(const PowEntry& e) const {
    // Erneut geprüft: PowEntry ist ein offener Typ, der Aufrufer kann fremde Werte übergeben.
    if (!range_ok(e.offset, e.size, bytes_.size())) return {};
    return std::span<const uint8_t>(bytes_).subspan(e.offset, e.size);
}

}  // namespace restta::data
