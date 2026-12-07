#include "nav/nav_file.h"

#include "core/text.h"
#include "data/scan.h"

#include <cstdio>
#include <unordered_map>

namespace restta::nav {

namespace {

void add(Diagnostics& diag, int line, const char* code, std::string text) {
    diag.push_back(Diagnostic{line, code, std::move(text)});
}

std::string show(std::string_view line) {
    std::string s(text::trim(line));
    if (s.size() > 80) s = s.substr(0, 80) + "...";
    return s;
}

// N-Zeile wie 0x48c040: sieben Felder und Kennbuchstabe 'N'.
bool scan_node(std::string_view line, FileNode& n) {
    data::Scanner s(line);
    char ch = 0;
    int32_t flags = 0;
    s.space();
    s.chr(ch);
    s.i32(n.id);
    s.i32(flags);
    s.space();
    s.literal('(');
    s.f32(n.pos.x);
    s.space();
    s.literal(',');
    s.f32(n.pos.y);
    s.space();
    s.literal(',');
    s.f32(n.pos.z);
    s.space();
    s.literal(')');
    s.f32(n.radius);
    n.flags = static_cast<uint32_t>(flags);
    return s.fields() == 7 && ch == 'N';
}

// L-Zeile wie 0x48c0a0: erst mit Klasse, sonst ohne (dann 1); Kennbuchstabe 'L'.
bool scan_link(std::string_view line, FileLink& l) {
    const auto attempt = [&](bool with_class, FileLink& out, char& ch) {
        data::Scanner s(line);
        int32_t flags = 0;
        s.space();
        s.chr(ch);
        s.i32(out.from);
        s.i32(out.to);
        s.i32(flags);
        s.f32(out.weight);
        if (with_class) s.i32(out.cost_class);
        out.flags = static_cast<uint32_t>(flags);
        return s.fields();
    };
    char ch = 0;
    FileLink a;
    if (attempt(true, a, ch) == 6) {
        if (ch != 'L') return false;
        l = a;
        return true;
    }
    FileLink b;
    if (attempt(false, b, ch) != 5 || ch != 'L') return false;
    b.cost_class = 1;
    l = b;
    return true;
}

// Fußzeile des Schreibers 0x48c5d0.
bool scan_footer(std::string_view line, NavFooter& f) {
    data::Scanner s(line);
    s.space();
    s.literal("//");
    s.space();
    s.literal("Nodes");
    s.space();
    s.literal('=');
    s.i32(f.nodes);
    s.space();
    s.literal(',');
    s.space();
    s.literal("Links");
    s.space();
    s.literal('=');
    s.i32(f.links);
    s.space();
    s.literal(',');
    s.space();
    s.literal("FConnections");
    s.space();
    s.literal('=');
    s.i32(f.fconnections);
    return s.fields() == 3;
}

void append(std::string& out, const char* s, int n) {
    if (n > 0) out.append(s, static_cast<size_t>(n));
}

// "%f" wie die CRT des Originals. ORIGINAL: genau in der Mitte zwischen zwei sechsten Nachkommastellen wird vom Betrag
// her aufgerundet. Beleg: 113 Zahlen in den 25 Dateien wie 280.2890625 (als float exakt) stehen dort als 280.289063;
// heutige CRTs runden zur geraden Ziffer (280.289062). Für negative Werte vermutet (kein Fall in den Dateien).
void append_f6(std::string& out, float v) {
    char buf[512];
    const int n = std::snprintf(buf, sizeof buf, "%.60f", static_cast<double>(v));  // exakte Dezimaldarstellung
    if (n <= 0 || n >= static_cast<int>(sizeof buf)) return;
    std::string s(buf, static_cast<size_t>(n));
    const size_t dot = s.find('.');
    if (dot == std::string::npos || dot + 7 >= s.size()) {  // inf, nan
        out += s;
        return;
    }
    const bool round_up = s[dot + 7] >= '5';
    s.resize(dot + 7);
    if (round_up) {
        size_t i = s.size();
        while (i > 0) {
            --i;
            if (s[i] == '.') continue;
            if (s[i] == '-') {
                s.insert(i + 1, 1, '1');
                break;
            }
            if (s[i] != '9') {
                ++s[i];
                break;
            }
            s[i] = '0';
            if (i == 0) s.insert(0, 1, '1');
        }
    }
    out += s;
}

}  // namespace

LineKind line_kind(std::string_view line) {
    // ORIGINAL: nur Leerzeichen und Tabs zählen als Einzug (0x48bf90), nicht \r oder andere Steuerzeichen.
    size_t i = 0;
    while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) ++i;
    if (i >= line.size()) return LineKind::Other;
    switch (line[i]) {
        case '/':
            return LineKind::Comment;
        case 'N':
            return LineKind::Node;
        case 'L':
            return LineKind::Link;
        case 'F':
            return LineKind::Object;
        case 'B':
            return LineKind::Binding;
        case 'A':
            return LineKind::Note;
        case '*':
            return LineKind::End;
        default:
            return LineKind::Other;
    }
}

int32_t NavFile::count_links() const {
    size_t n = 0;
    for (const FileNode& node : nodes) n += node.links.size();
    return static_cast<int32_t>(n);
}

int32_t NavFile::count_objects() const {
    size_t n = 0;
    for (const FileNode& node : nodes) n += node.objects.size();
    return static_cast<int32_t>(n);
}

Result<NavFile> parse_nav_file(std::string_view text, Diagnostics* diag_out) {
    Diagnostics local;
    Diagnostics& diag = diag_out ? *diag_out : local;
    NavFile file;
    std::unordered_map<int32_t, int> first_line;  // Kennung -> Zeile der ersten N-Zeile
    FileNode* cur = nullptr;                      // gültiger Knoten, zu dem L/F/B/A gehören (have in fn_48c240)
    size_t pos = 0;
    int line_no = 0;
    while (pos < text.size()) {
        // ORIGINAL: nur '\n' beendet eine Zeile (read_line_48bf30); ein '\r' davor bleibt stehen und zählt bei sscanf
        // als Leerraum. ABWEICHUNG: keine Längengrenze (Original: Puffer 3000 Byte ohne Prüfung).
        size_t end = text.find('\n', pos);
        if (end == std::string_view::npos) end = text.size();
        const std::string_view line = text.substr(pos, end - pos);
        pos = end + 1;
        ++line_no;

        switch (line_kind(line)) {
            case LineKind::Node: {
                FileNode n;
                n.line = line_no;
                if (!scan_node(line, n)) {
                    cur = nullptr;
                    add(diag, line_no, "bstar.node", "N-Zeile nicht lesbar: " + show(line));
                    break;
                }
                const auto [it, fresh] = first_line.emplace(n.id, line_no);
                if (!fresh) {
                    add(diag, line_no, "bstar.duplicate",
                        "Knoten " + std::to_string(n.id) + " schon in Zeile " + std::to_string(it->second));
                }
                file.nodes.push_back(std::move(n));
                cur = &file.nodes.back();
                break;
            }
            case LineKind::Link: {
                if (!cur) {
                    add(diag, line_no, "bstar.orphan", "L-Zeile ohne Knoten");
                    break;
                }
                FileLink l;
                if (!scan_link(line, l)) {
                    add(diag, line_no, "bstar.link", "L-Zeile nicht lesbar: " + show(line));
                    break;
                }
                if (l.from != cur->id) {
                    add(diag, line_no, "bstar.link_from",
                        "L-Zeile nennt " + std::to_string(l.from) + " unter Knoten " + std::to_string(cur->id));
                }
                // ABWEICHUNG: keine Grenze von 3000 Kanten je Knoten (Stapelrahmen von fn_48c240).
                cur->links.push_back(l);
                break;
            }
            case LineKind::Object: {
                if (!cur) {
                    add(diag, line_no, "bstar.orphan", "F-Zeile ohne Knoten");
                    break;
                }
                // 0x48c150: " %c %s", zwei Felder; der Kennbuchstabe wird nicht geprüft.
                data::Scanner s(line);
                char ch = 0;
                std::string name;
                s.space();
                s.chr(ch);
                s.word(name);
                if (s.fields() != 2) {
                    add(diag, line_no, "bstar.object", "F-Zeile ohne Namen");
                    break;
                }
                // ABWEICHUNG: keine Grenze von 1000 Objekten je Knoten (Stapelrahmen von fn_48c240).
                cur->objects.push_back(std::move(name));
                break;
            }
            case LineKind::Binding: {
                if (!cur) {
                    add(diag, line_no, "bstar.orphan", "B-Zeile ohne Knoten");
                    break;
                }
                // 0x48c1a0: drei Felder und erste Zahl gleich der Knotenkennung; fn_48c240 übernimmt nur Werte != 0.
                data::Scanner s(line);
                char ch = 0;
                int32_t id = 0, value = 0;
                s.space();
                s.chr(ch);
                s.i32(id);
                s.i32(value);
                if (s.fields() != 3 || id != cur->id) {
                    add(diag, line_no, "bstar.binding", "B-Zeile passt nicht zu Knoten " + std::to_string(cur->id));
                    break;
                }
                if (value != 0) cur->binding = static_cast<uint32_t>(value);
                break;
            }
            case LineKind::Note: {
                if (!cur) {
                    add(diag, line_no, "bstar.orphan", "A-Zeile ohne Knoten");
                    break;
                }
                // 0x48c1f0: drei Felder und Zahl gleich der Knotenkennung, sonst wird die Notiz per sprintf aus dem
                // Text bei 0x5b188c überschrieben (in der Exe-Datei leer, zur Laufzeit vermutet leer).
                data::Scanner s(line);
                char ch = 0;
                int32_t id = 0;
                std::string note;
                s.space();
                s.chr(ch);
                s.i32(id);
                s.word(note);
                if (s.fields() != 3 || id != cur->id) {
                    // ORIGINAL: eine unpassende A-Zeile löscht die Notiz.
                    cur->note.clear();
                    add(diag, line_no, "bstar.note", "A-Zeile passt nicht zu Knoten " + std::to_string(cur->id));
                    break;
                }
                if (note.size() > 23) {
                    add(diag, line_no, "bstar.note_long", "Notiz länger als 23 Zeichen: " + note);
                }
                cur->note = std::move(note);
                break;
            }
            case LineKind::End: {
                if (!text::trim(text.substr(pos < text.size() ? pos : text.size())).empty()) {
                    add(diag, line_no, "bstar.after_end", "Inhalt nach '*' übergangen");
                }
                pos = text.size();
                break;
            }
            case LineKind::Comment: {
                NavFooter f;
                if (scan_footer(line, f)) {
                    f.present = true;
                    file.footer = f;
                }
                break;
            }
            case LineKind::Other:
                if (!text::trim(line).empty()) add(diag, line_no, "bstar.line", "Zeile übergangen: " + show(line));
                break;
        }
    }

    if (!file.footer.present) {
        add(diag, 0, "bstar.footer", "Fußzeile fehlt");
    } else if (file.footer.nodes != file.count_nodes() || file.footer.links != file.count_links() ||
               file.footer.fconnections != file.count_objects()) {
        add(diag, 0, "bstar.footer",
            "Fußzeile " + std::to_string(file.footer.nodes) + "/" + std::to_string(file.footer.links) + "/" +
                std::to_string(file.footer.fconnections) + ", gelesen " + std::to_string(file.count_nodes()) + "/" +
                std::to_string(file.count_links()) + "/" + std::to_string(file.count_objects()));
    }
    if (file.nodes.empty()) return Error{"Wegnetz ohne lesbare N-Zeile"};
    return file;
}

Result<NavFile> load_nav_file(const files::FileSystem& fs, std::string_view mission, Diagnostics* diag) {
    const std::string path = "missions/" + std::string(mission) + "/bstarnetwork.txt";
    const auto text = fs.read_text(path);
    if (!text) return Error{path + " fehlt"};
    auto file = parse_nav_file(*text, diag);
    if (!file) return Error{path + ": " + file.error()};
    return file;
}

std::string write_nav_file(const NavFile& file, bool crlf) {
    const char* const eol = crlf ? "\r\n" : "\n";
    std::string out;
    out.reserve(file.nodes.size() * 120 + 128);
    char buf[256];
    out += "// Generated network file";
    out += eol;
    out += eol;
    int32_t nodes = 0, links = 0, objects = 0;  // zählt wie 0x48c5d0 je geschriebene Zeile
    for (const FileNode& n : file.nodes) {
        ++nodes;
        append(out, buf, std::snprintf(buf, sizeof buf, "N %d %d (", n.id, static_cast<int32_t>(n.flags)));
        append_f6(out, n.pos.x);
        out += ',';
        append_f6(out, n.pos.y);
        out += ',';
        append_f6(out, n.pos.z);
        out += ") ";
        append_f6(out, n.radius);
        out += eol;
        for (const FileLink& l : n.links) {
            ++links;
            append(out, buf,
                   std::snprintf(buf, sizeof buf, "\tL %d %d %d ", l.from, l.to, static_cast<int32_t>(l.flags)));
            append_f6(out, l.weight);
            append(out, buf, std::snprintf(buf, sizeof buf, " %d", l.cost_class));
            out += eol;
        }
        for (const std::string& o : n.objects) {
            ++objects;
            out += "\tF ";
            out += o;
            out += eol;
        }
        if (n.binding != 0) {
            append(out, buf, std::snprintf(buf, sizeof buf, "\tB %d %d", n.id, static_cast<int32_t>(n.binding)));
            out += eol;
        }
        if (!n.note.empty()) {
            append(out, buf, std::snprintf(buf, sizeof buf, "\tA %d ", n.id));
            out += n.note;
            out += eol;
        }
    }
    out += eol;
    out += eol;
    append(out, buf,
           std::snprintf(buf, sizeof buf, "// Nodes = %d, Links = %d, FConnections=%d", nodes, links, objects));
    out += eol;
    return out;
}

void check_nav_file(const NavFile& file, Diagnostics& diag) {
    std::unordered_map<int32_t, const FileNode*> by_id;
    by_id.reserve(file.nodes.size());
    for (const FileNode& n : file.nodes) by_id.emplace(n.id, &n);
    for (const FileNode& n : file.nodes) {
        for (const FileLink& l : n.links) {
            const auto it = by_id.find(l.to);
            if (it == by_id.end()) {
                add(diag, n.line, "bstar.link_target",
                    "Kante " + std::to_string(n.id) + " -> " + std::to_string(l.to) + ": Knoten fehlt");
                continue;
            }
            bool back = false;
            for (const FileLink& r : it->second->links) {
                if (r.to == n.id) {
                    back = true;
                    break;
                }
            }
            if (!back) {
                add(diag, n.line, "bstar.link_single",
                    "Kante " + std::to_string(n.id) + " -> " + std::to_string(l.to) + " ohne Gegenstück");
            }
        }
    }
}

}  // namespace restta::nav
