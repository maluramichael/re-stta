// Wegnetz-Datei missions/<m>/bstarnetwork.txt: verlustfreier Parser und Schreiber (docs/engine/ki-missionen.md 2.2).
//
// Belege (Nvidia-Stand):
// - Leser fn_48c240: Zeile für Zeile (read_line_48bf30, nur '\n' beendet eine Zeile), Zeilenart nach dem ersten Zeichen
//   ohne führende Leerzeichen und Tabs (0x48bf90): '/' 1, 'N' 2, 'L' 3, 'F' 4, 'B' 5, 'A' 6, '*' 7, sonst 0.
// - Lesen per sscanf: N 0x48c040 " %c %d %d ( %f , %f , %f ) %f " (7 Felder und 'N'), L 0x48c0a0 " %c %d %d %d %f %d "
//   (ohne letztes Feld gilt 1), F 0x48c150 " %c %s ", B 0x48c1a0 " %c %d %d ", A 0x48c1f0 " %c %d %s ".
// - Schreiber 0x48c5d0 (Editor): "%c%c Generated network file\n\n" (0x56aa90), "%c %d %d (%f,%f,%f) %f\n" (0x56aa78),
//   "\t%c %d %d %d %f %d\n" (0x56aa64), "\t%c %s\n" (0x56aa5c), "\t%c %d %d\n" (0x56aa50), "\t%c %d %s\n" (0x56aa44),
//   "\n\n%c%c Nodes = %d, Links = %d, FConnections=%d\n" (0x56aa14). Datei im Textmodus "w", darum CRLF auf der Platte.
//
// Das Original loggt beim Lesen nichts; die Kennungen der Diagnosen ("bstar.*") sind eigene. Die Datei bleibt hier roh:
// was das Original beim Laden wegmaskiert (loaded_node_flags, loaded_link_flags), steht als Hilfsfunktion daneben.
#pragma once

#include "core/files.h"
#include "core/math.h"
#include "core/result.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace restta::nav {

// Zeilenart wie 0x48bf90 (Werte wie im Original).
enum class LineKind : uint8_t {
    Other = 0,
    Comment = 1,
    Node = 2,
    Link = 3,
    Object = 4,
    Binding = 5,
    Note = 6,
    End = 7
};
LineKind line_kind(std::string_view line);

// L-Zeile: Kante aus Sicht des Knotens, unter dem sie steht. Jede Kante steht zweimal in der Datei (0x48c5d0).
struct FileLink {
    int32_t from = 0;        // Feld 1, eigene Kennung (das Original liest sie, nutzt sie aber nicht: 0x48bc80)
    int32_t to = 0;          // Feld 2, Nachbar
    uint32_t flags = 0;      // Feld 3, roh (Dateien: 0, 4, 256); beim Laden & 7 (0x48c124), siehe loaded_link_flags
    float weight = 0;        // Feld 4, Gewicht in dieser Richtung
    int32_t cost_class = 1;  // Feld 5 (Dateien: 0..6); fehlt es, gilt 1 (0x48c11c)
};

// N-Zeile mit den folgenden L-, F-, B- und A-Zeilen.
struct FileNode {
    int32_t id = 0;
    uint32_t flags = 0;  // roh: Bits 16..23 Typ, 24..31 Schalter (ki-missionen.md 2.2)
    vec3 pos;
    float radius = 0;
    std::vector<FileLink> links;
    std::vector<std::string> objects;  // F: Namen von Weltobjekten, Reihenfolge wie in der Datei
    uint32_t binding = 0;              // B: (hi << 16) | lo, 0 = keine (0x48c240 übernimmt nur Werte ungleich 0)
    std::string note;                  // A: Notiz ohne Leerraum, leer = keine
    int line = 0;                      // Zeile der N-Zeile (1-basiert), nur für Meldungen; zählt nicht zum Inhalt
};

// Fußzeile "// Nodes = n, Links = l, FConnections=f" (Zähler des Schreibers 0x48c5d0).
struct NavFooter {
    bool present = false;
    int32_t nodes = 0;
    int32_t links = 0;
    int32_t fconnections = 0;
};

struct NavFile {
    std::vector<FileNode> nodes;
    NavFooter footer;

    // Zähler wie der Schreiber: N-Zeilen, L-Zeilen, F-Zeilen.
    int32_t count_nodes() const { return static_cast<int32_t>(nodes.size()); }
    int32_t count_links() const;
    int32_t count_objects() const;
};

// Text (Bytes wie gelesen) in Knoten zerlegen. Zeilen, die das Original übergeht, werden auch hier übergangen; was
// auffällt, landet in diag (Zeile, Kennung, Text):
//   bstar.node       N-Zeile nicht lesbar: folgende L/F/B/A-Zeilen gehören zu keinem Knoten
//   bstar.orphan     L/F/B/A-Zeile ohne gültigen Knoten davor (übergangen)
//   bstar.link       L-Zeile nicht lesbar (übergangen)
//   bstar.link_from  L-Zeile mit fremder eigener Kennung (wie im Original trotzdem übernommen)
//   bstar.object     F-Zeile ohne Namen (übergangen)
//   bstar.binding    B-Zeile nicht lesbar oder mit fremder Kennung (übergangen)
//   bstar.note       A-Zeile nicht lesbar oder mit fremder Kennung (Notiz wird geleert, wie 0x48c1f0)
//   bstar.note_long  Notiz länger als 23 Zeichen (Original: Satzfeld 0x18 Byte ab +0x3c, sscanf ohne Grenze)
//   bstar.duplicate  zweite N-Zeile mit derselben Kennung (Original führt sie zusammen, 0x48bc80)
//   bstar.after_end  Inhalt nach einer '*'-Zeile (Original hört dort auf)
//   bstar.footer     Fußzeile fehlt oder Zähler weichen von den gelesenen Zeilen ab
//   bstar.line       sonstige nicht leere Zeile (übergangen)
// Fehler nur, wenn keine einzige N-Zeile lesbar ist (das Original lädt dann ein leeres Netz; ohne Knoten ist die
// Datei für die Engine unbrauchbar). Signatur wie alle Parser (architektur.md 9).
Result<NavFile> parse_nav_file(std::string_view text, Diagnostics* diag = nullptr);

// missions/<mission>/bstarnetwork.txt über die Dateischicht lesen (Bytes wie gelesen) und parsen.
Result<NavFile> load_nav_file(const files::FileSystem& fs, std::string_view mission, Diagnostics* diag = nullptr);

// Text im Format von 0x48c5d0 (Kopf, Knoten mit L/F/B/A, Fußzeile mit den aktuellen Zählern). crlf: Zeilenende "\r\n"
// wie die Dateien der Installation (Textmodus), sonst "\n". F, B, A nur, wo vorhanden.
std::string write_nav_file(const NavFile& file, bool crlf = true);

// Prüft den Zusammenhang: Kanten zu unbekannten Knoten (bstar.link_target; Original legt dann einen Platzhalterknoten
// mit Bit 1 an, 0x48bc80) und Kanten ohne Gegenstück unter dem Nachbarn (bstar.link_single).
void check_nav_file(const NavFile& file, Diagnostics& diag);

// Knotentyp: Bits 16..23 der Flags (Byte +0xe im Knoten des Originals).
constexpr uint8_t node_type(uint32_t flags) {
    return static_cast<uint8_t>((flags >> 16) & 0xff);
}
// Schalterbits 24..31 (Kontrollkästchen im Editor, 0x485f80).
constexpr uint8_t node_switches(uint32_t flags) {
    return static_cast<uint8_t>(flags >> 24);
}
// Flags, wie sie nach dem Laden im Knoten stehen: Bits 0 und 2..8 gelöscht (fn_48c240, & 0xfffffe02).
constexpr uint32_t loaded_node_flags(uint32_t flags) {
    return flags & 0xfffffe02u;
}
// Kantenflags nach dem Laden: nur Bits 0..2 bleiben (0x48c0a0 maskiert Feld 3 mit 7, 0x48bc80 übernimmt es nach
// Kante +0x14). Bit 2 sperrt die Kante für die Wegsuche (fn_48b3c0).
constexpr uint32_t loaded_link_flags(uint32_t flags) {
    return flags & 7u;
}
// Bindung zerlegen: zwei Knotenkennungen (Bindungsdialog 0x486280).
constexpr uint32_t binding_hi(uint32_t binding) {
    return binding >> 16;
}
constexpr uint32_t binding_lo(uint32_t binding) {
    return binding & 0xffff;
}

}  // namespace restta::nav
