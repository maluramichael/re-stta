#include "test.h"

#include "core/files.h"
#include "nav/nav_file.h"

#include <cstdio>
#include <map>
#include <string>

using namespace restta;
using namespace restta::nav;

namespace {

// parse_nav_file muss gelingen; Diagnosen gehen nach diag.
NavFile parse_ok(std::string_view text, Diagnostics& diag) {
    auto r = parse_nav_file(text, &diag);
    REQUIRE(r.ok());
    return r.take();
}

bool has_code(const Diagnostics& diag, const std::string& code, int line = -1) {
    for (const Diagnostic& d : diag) {
        if (d.code == code && (line < 0 || d.line == line)) return true;
    }
    return false;
}

std::string dump(const Diagnostics& diag) {
    std::string s;
    for (const Diagnostic& d : diag) s += "\n  " + std::to_string(d.line) + " " + d.code + " " + d.text;
    return s;
}

// Werte gleich (ohne Zeilennummern, die nur Meldungen dienen).
bool same_values(const NavFile& a, const NavFile& b) {
    if (a.nodes.size() != b.nodes.size()) return false;
    for (size_t i = 0; i < a.nodes.size(); ++i) {
        const FileNode& x = a.nodes[i];
        const FileNode& y = b.nodes[i];
        if (x.id != y.id || x.flags != y.flags || !(x.pos == y.pos) || x.radius != y.radius || x.objects != y.objects ||
            x.binding != y.binding || x.note != y.note || x.links.size() != y.links.size())
            return false;
        for (size_t k = 0; k < x.links.size(); ++k) {
            const FileLink& l = x.links[k];
            const FileLink& m = y.links[k];
            if (l.from != m.from || l.to != m.to || l.flags != m.flags || l.weight != m.weight ||
                l.cost_class != m.cost_class)
                return false;
        }
    }
    return true;
}

// Zeilenende LF statt CRLF beim Schreiben.
constexpr bool kLf = false;

// "/" "/" statt eines Doppelstrichs: die Fußzeile ist Dateiinhalt, kein Kommentar.
constexpr const char* kSmall =
    "// Generated network file\r\n"
    "\r\n"
    "N 5 65536 (1.500000,-2.250000,3.000000) 2.000000\r\n"
    "\tL 5 7 256 10.500000 1\r\n"
    "\tF c1m1ABridge\r\n"
    "\tB 5 458759\r\n"
    "\tA 5 RZone\r\n"
    "N 7 151584768 (0.000000,0.000000,0.000000) 1.200000\r\n"
    "\tL 7 5 4 11.000000 0\r\n"
    "\r\n"
    "\r\n"
    "/"
    "/ Nodes = 2, Links = 2, FConnections=1\r\n";

}  // namespace

TEST("nav: Zeilenart wie 0x48bf90") {
    CHECK(line_kind("N 1 2") == LineKind::Node);
    CHECK(line_kind("\t\tL 1") == LineKind::Link);
    CHECK(line_kind("  F x") == LineKind::Object);
    CHECK(line_kind("B") == LineKind::Binding);
    CHECK(line_kind("A") == LineKind::Note);
    CHECK(line_kind("// x") == LineKind::Comment);
    CHECK(line_kind("*") == LineKind::End);
    CHECK(line_kind("") == LineKind::Other);
    CHECK(line_kind("n 1") == LineKind::Other);
    // ORIGINAL: nur Leerzeichen und Tab zählen als Einzug.
    CHECK(line_kind("\rN 1 2") == LineKind::Other);
    CHECK(line_kind("\vL") == LineKind::Other);
}

TEST("nav: alle Zeilenarten als Daten") {
    Diagnostics diag;
    const NavFile f = parse_ok(kSmall, diag);
    CHECK(diag.empty());
    REQUIRE(f.nodes.size() == 2u);
    const FileNode& a = f.nodes[0];
    CHECK_EQ(a.id, 5);
    CHECK_EQ(a.flags, 65536u);
    CHECK_EQ(node_type(a.flags), 1);
    CHECK_EQ(a.pos.x, 1.5f);
    CHECK_EQ(a.pos.y, -2.25f);
    CHECK_EQ(a.pos.z, 3.0f);
    CHECK_EQ(a.radius, 2.0f);
    REQUIRE(a.links.size() == 1u);
    CHECK_EQ(a.links[0].from, 5);
    CHECK_EQ(a.links[0].to, 7);
    CHECK_EQ(a.links[0].flags, 256u);
    CHECK_EQ(a.links[0].weight, 10.5f);
    CHECK_EQ(a.links[0].cost_class, 1);
    REQUIRE(a.objects.size() == 1u);
    CHECK_EQ(a.objects[0], std::string("c1m1ABridge"));
    CHECK_EQ(a.binding, 458759u);
    CHECK_EQ(binding_hi(a.binding), 7u);
    CHECK_EQ(binding_lo(a.binding), 7u);
    CHECK_EQ(a.note, std::string("RZone"));
    CHECK_EQ(a.line, 3);
    const FileNode& b = f.nodes[1];
    CHECK_EQ(node_type(b.flags), 9);
    CHECK_EQ(node_switches(b.flags), 9);  // 151584768 = 0x09090000: Typ 9, Bits 24 und 27
    CHECK_EQ(b.radius, 1.2f);
    CHECK(b.objects.empty());
    CHECK_EQ(b.binding, 0u);
    CHECK(b.note.empty());
    CHECK(f.footer.present);
    CHECK_EQ(f.footer.nodes, 2);
    CHECK_EQ(f.footer.links, 2);
    CHECK_EQ(f.footer.fconnections, 1);
    CHECK_EQ(f.count_links(), 2);
    CHECK_EQ(f.count_objects(), 1);
    Diagnostics chk;
    check_nav_file(f, chk);
    CHECK(chk.empty());
}

TEST("nav: Schreiben im Format von 0x48c5d0") {
    Diagnostics diag;
    const NavFile f = parse_ok(kSmall, diag);
    CHECK_EQ(write_nav_file(f), std::string(kSmall));
    const std::string lf = write_nav_file(f, kLf);
    CHECK(lf.find('\r') == std::string::npos);
    CHECK(lf.rfind("\n\n/"
                   "/ Nodes = 2, Links = 2, FConnections=1\n") != std::string::npos);
    // Zähler der Fußzeile kommen aus den Daten, nicht aus der gelesenen Fußzeile (wie 0x48c5d0).
    NavFile g = f;
    g.footer.nodes = 99;
    g.nodes[0].objects.push_back("Zweites");
    CHECK(write_nav_file(g).find("/"
                                 "/ Nodes = 2, Links = 2, FConnections=2") != std::string::npos);
    Diagnostics d2;
    const NavFile back = parse_ok(write_nav_file(g, kLf), d2);
    CHECK(d2.empty());
    CHECK(same_values(g, back));
}

TEST("nav: %f rundet die Mitte vom Betrag her auf") {
    // ORIGINAL: 280.2890625 ist als float exakt und steht in c1m1b als 280.289063 (heutige CRTs: 280.289062).
    // Genaue Mitten: Vielfache von 1/128 haben sieben Nachkommastellen.
    NavFile f;
    FileNode n;
    n.id = 1;
    n.pos = {280.2890625f, -280.2890625f, 0.0078125f};
    n.radius = 0.9999999f;  // als float 0.99999988..., Übertrag bis vor das Komma
    FileLink l;
    l.from = 1;
    l.to = 1;
    l.weight = -9.9999999f;  // als float -10.0
    n.links.push_back(l);
    f.nodes.push_back(n);
    const std::string s = write_nav_file(f, kLf);
    CHECK(s.find("N 1 0 (280.289063,-280.289063,0.007813) 1.000000\n") != std::string::npos);
    CHECK(s.find("\tL 1 1 0 -10.000000 1\n") != std::string::npos);
    NavFile g;
    FileNode m;
    m.pos = {-0.0000001f, -0.9999999f, 1048576.5f};
    m.radius = 0.0001234f;
    g.nodes.push_back(m);
    const std::string t = write_nav_file(g, kLf);
    CHECK(t.find("N 0 0 (-0.000000,-1.000000,1048576.500000) 0.000123\n") != std::string::npos);
}

TEST("nav: L ohne Klasse gilt 1, Feld 3 roh") {
    Diagnostics diag;
    const NavFile f = parse_ok("N 1 0 (0,0,0) 1\n\tL 1 2 263 3.5\n\tL 1 3 4 1e1 6\n", diag);
    REQUIRE(f.nodes.size() == 1u);
    REQUIRE(f.nodes[0].links.size() == 2u);
    CHECK_EQ(f.nodes[0].links[0].cost_class, 1);
    CHECK_EQ(f.nodes[0].links[0].flags, 263u);
    CHECK_EQ(f.nodes[0].links[1].weight, 10.0f);
    CHECK_EQ(f.nodes[0].links[1].cost_class, 6);
    // Beim Laden bleiben nur Bits 0..2 (0x48c124), Bit 8 (256) geht verloren.
    CHECK_EQ(loaded_link_flags(263u), 7u);
    CHECK_EQ(loaded_link_flags(256u), 0u);
    CHECK_EQ(loaded_link_flags(4u), 4u);
    CHECK_EQ(loaded_node_flags(0xffffffffu), 0xfffffe02u);
    CHECK_EQ(loaded_node_flags(0x09010000u), 0x09010000u);
    CHECK(has_code(diag, "bstar.footer", 0));  // Datei ohne Fußzeile
}

TEST("nav: Fehlerzeilen ergeben Diagnosen statt Abbruch") {
    const char* text =
        "\tL 0 1 0 1.0 1\n"                   // 1 ohne Knoten
        "N 1 65536 (1,2,3)\n"                 // 2 N ohne Radius: nicht lesbar
        "\tL 1 2 0 1.0 1\n"                   // 3 gehört zu keinem Knoten
        "N 1 65536 (1,2,3) 2\n"               // 4
        "\tL 1 x 0 1.0 1\n"                   // 5 nicht lesbar
        "\tL 9 2 0 1.0 1\n"                   // 6 fremde eigene Kennung, wird übernommen
        "\tB 2 99\n"                          // 7 fremde Kennung
        "\tB 1 0\n"                           // 8 Wert 0: keine Bindung, keine Meldung
        "\tA 1 Notiz\n"                       // 9
        "\tA 2 Anders\n"                      // 10 fremde Kennung: Notiz geleert
        "\tF\n"                               // 11 ohne Namen
        "Quatsch\n"                           // 12 übergangen
        "N 1 0 (0,0,0) 1\n"                   // 13 doppelte Kennung
        "\tA 1 ABCDEFGHIJKLMNOPQRSTUVWXYZ\n"  // 14 zu lang für das Satzfeld
        "N 2 0 (0,0,0) 1\n"                   // 15
        "*\n"                                 // 16 Ende
        "N 3 0 (0,0,0) 1\n"                   // nicht mehr gelesen
        "/"
        "/ Nodes = 9, Links = 9, FConnections=9\n";
    Diagnostics diag;
    const NavFile f = parse_ok(text, diag);
    CHECK(has_code(diag, "bstar.orphan", 1));
    CHECK(has_code(diag, "bstar.node", 2));
    CHECK(has_code(diag, "bstar.orphan", 3));
    CHECK(has_code(diag, "bstar.link", 5));
    CHECK(has_code(diag, "bstar.link_from", 6));
    CHECK(has_code(diag, "bstar.binding", 7));
    CHECK(!has_code(diag, "bstar.binding", 8));
    CHECK(has_code(diag, "bstar.note", 10));
    CHECK(has_code(diag, "bstar.object", 11));
    CHECK(has_code(diag, "bstar.line", 12));
    CHECK(has_code(diag, "bstar.duplicate", 13));
    CHECK(has_code(diag, "bstar.note_long", 14));
    CHECK(has_code(diag, "bstar.after_end", 16));
    CHECK(has_code(diag, "bstar.footer"));  // Fußzeile steht hinter '*' und wird nicht gelesen
    CHECK(!f.footer.present);
    REQUIRE(f.nodes.size() == 3u);
    CHECK_EQ(f.nodes[0].id, 1);
    REQUIRE(f.nodes[0].links.size() == 1u);
    CHECK_EQ(f.nodes[0].links[0].from, 9);
    CHECK_EQ(f.nodes[0].binding, 0u);
    // ORIGINAL: die unpassende A-Zeile (Zeile 10) hat die Notiz aus Zeile 9 gelöscht (0x48c1f0).
    CHECK(f.nodes[0].note.empty());
    CHECK_EQ(f.nodes[1].note, std::string("ABCDEFGHIJKLMNOPQRSTUVWXYZ"));
    CHECK_EQ(f.nodes[2].id, 2);
}

TEST("nav: Fußzeile weicht ab") {
    Diagnostics diag;
    const NavFile f = parse_ok(
        "N 1 0 (0,0,0) 1\n/"
        "/ Nodes = 2, Links = 0, FConnections=0",
        diag);
    CHECK(f.footer.present);
    CHECK_EQ(f.footer.nodes, 2);
    REQUIRE(diag.size() == 1u);
    CHECK_EQ(diag[0].code, std::string("bstar.footer"));
}

TEST("nav: Zusammenhang der Kanten") {
    Diagnostics diag;
    const NavFile f = parse_ok(
        "N 1 0 (0,0,0) 1\n\tL 1 2 0 1 1\n\tL 1 3 0 1 1\nN 2 0 (0,0,0) 1\n// Nodes = 2, Links = 2, FConnections=0\n",
        diag);
    CHECK(diag.empty());
    Diagnostics chk;
    check_nav_file(f, chk);
    CHECK(has_code(chk, "bstar.link_single"));  // 1 -> 2 ohne 2 -> 1
    CHECK(has_code(chk, "bstar.link_target"));  // 1 -> 3, Knoten 3 fehlt
    CHECK_EQ(chk.size(), static_cast<size_t>(2));
}

namespace {

// Summen über alle Wegnetze der Installation.
struct NetworkStats {
    int files_found = 0;
    long nodes = 0, links = 0, objects = 0;
    int text_diff_lines = 0;
    std::map<int, int> types;
    std::map<uint32_t, int> link_flags;
    int max_class = 0;
};

// Text: Zeilen, die zwischen gelesenem und geschriebenem Text verschieden sind.
int count_diff_lines(const std::string& orig, const std::string& written) {
    int diff = 0;
    size_t a = 0, b = 0;
    while (a < orig.size() || b < written.size()) {
        size_t ea = orig.find('\n', a), eb = written.find('\n', b);
        if (ea == std::string::npos) ea = orig.size();
        if (eb == std::string::npos) eb = written.size();
        if (orig.compare(a, ea - a, written, b, eb - b) != 0) ++diff;
        a = ea + 1;
        b = eb + 1;
    }
    return diff;
}

void count_types(const NavFile& f, NetworkStats& s) {
    for (const FileNode& n : f.nodes) {
        ++s.types[node_type(n.flags)];
        for (const FileLink& l : n.links) {
            ++s.link_flags[l.flags];
            if (l.cost_class > s.max_class) s.max_class = l.cost_class;
        }
    }
}

// Ein Wegnetz lesen, prüfen, zählen und im Rundlauf schreiben.
void check_network(const std::string& path, const std::string& text, NetworkStats& s) {
    ++s.files_found;
    Diagnostics diag;
    const NavFile f = parse_ok(text, diag);
    if (!diag.empty()) test::fail(__FILE__, __LINE__, path + dump(diag));
    CHECK(f.footer.present);
    CHECK_EQ(f.footer.nodes, f.count_nodes());
    CHECK_EQ(f.footer.links, f.count_links());
    CHECK_EQ(f.footer.fconnections, f.count_objects());
    s.nodes += f.count_nodes();
    s.links += f.count_links();
    s.objects += f.count_objects();
    Diagnostics chk;
    check_nav_file(f, chk);
    if (!chk.empty()) test::fail(__FILE__, __LINE__, path + dump(chk));
    count_types(f, s);

    // Rundlauf: lesen, schreiben, lesen ergibt dieselben Werte.
    const std::string written = write_nav_file(f);
    Diagnostics d2;
    const NavFile back = parse_ok(written, d2);
    CHECK(d2.empty());
    if (!same_values(f, back)) test::fail(__FILE__, __LINE__, path + ": Rundlauf mit Wertunterschied");

    // Text: Zeile für Zeile gleich, bis auf von Hand geänderte Zahlen.
    s.text_diff_lines += count_diff_lines(text, written);
}

}  // namespace

TEST("nav: alle 25 Wegnetze der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    NetworkStats s;
    for (const std::string& m : fs.list("missions")) {
        const std::string path = "missions/" + m + "/bstarnetwork.txt";
        const auto text = fs.read_text(path);
        if (!text) continue;
        check_network(path, *text, s);
    }
    CHECK_EQ(s.files_found, 25);
    CHECK_EQ(s.nodes, 30808L);
    CHECK_EQ(s.links, 77780L);
    CHECK_EQ(s.objects, 1482L);
    // Der Text ist gleich bis auf fünf N-Zeilen, die der Schreiber so nicht erzeugt (vermutet von Hand geändert): vier
    // in c3m2 mit Radius "1.2" statt "1.200000", eine in c1m5 mit z = 33.581766 (als float 33.581764).
    CHECK_EQ(s.text_diff_lines, 5);
    // Typverteilung aus ki-missionen.md 2.2.
    const std::map<int, int> expect_types = {{0, 7222}, {1, 20899}, {2, 216}, {5, 335}, {6, 12},  {7, 54},   {8, 86},
                                             {9, 619},  {10, 150},  {11, 16}, {12, 16}, {13, 63}, {14, 428}, {32, 692}};
    CHECK(s.types == expect_types);
    const std::map<uint32_t, int> expect_flags = {{0u, 59818}, {4u, 148}, {256u, 17814}};
    CHECK(s.link_flags == expect_flags);
    CHECK(s.max_class <= 6);
}

TEST("nav: Wegnetz ohne lesbare N-Zeile ist ein Fehler, load_nav_file") {
    CHECK(!parse_nav_file("").ok());
    CHECK(!parse_nav_file("// Generated network file\nN kaputt\n").ok());
    CHECK(parse_nav_file("N 1 0 (0,0,0) 1\n").ok());
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    const auto f = load_nav_file(fs, "c1m1a");
    REQUIRE(f.ok());
    CHECK(f->count_nodes() > 0);
    CHECK(!load_nav_file(fs, "gibtsnicht").ok());
}
