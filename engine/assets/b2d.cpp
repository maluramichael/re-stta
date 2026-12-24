// B2D-Dokument, Regeln und Belege im Kopf von assets/b2d.h.
#include "assets/b2d.h"

#include "core/files.h"
#include "core/text.h"
#include "data/ini.h"
#include "data/scan.h"

#include <cstdio>
#include <map>
#include <optional>
#include <ranges>
#include <utility>

namespace restta::assets {

namespace {

// Wertpuffer der Lader: F in fn_53a030 0x104, D/B/PB 0x400 (fn_53a030, 0x404e50).
constexpr size_t kPathBuffer = 0x104;
constexpr size_t kLineBuffer = 0x400;

std::string lower(std::string_view s) {
    std::string r(s);
    for (char& c : r)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return r;
}

std::string numbered(const char* prefix, int n) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%s%d", prefix, n);  // wie sprintf mit "T%d" (0x5ad034) usw.
    return buf;
}

// Index aus "T12", "B3" usw.: Vorsilbe ohne Groß-/Kleinschreibung, dann genau die Ziffern, die sprintf("%d") für
// eine nicht negative Zahl schreibt (keine führende Null). Sonst -1.
int index_of(std::string_view name, std::string_view prefix) {
    if (name.size() <= prefix.size() || !files::iequals(name.substr(0, prefix.size()), prefix)) return -1;
    const std::string_view digits = name.substr(prefix.size());
    if (digits.size() > 9 || (digits.size() > 1 && digits[0] == '0')) return -1;
    int n = 0;
    for (const char c : digits) {
        if (c < '0' || c > '9') return -1;
        n = n * 10 + (c - '0');
    }
    return n;
}

// Zeilennummern für Diagnostics: data::Ini kennt keine Zeilen. Erstes Vorkommen jedes Abschnitts und darin jedes
// Schlüssels (dieselbe Regel "erster gilt" wie in data::Ini); nur gebaut, wenn jemand Diagnostics sammelt.
class LineIndex {
public:
    explicit LineIndex(std::string_view text) {
        text::LineReader r(text);
        std::string_view line;
        std::string section;
        bool first_occurrence = false;
        while (r.next(line)) {
            std::string_view name, key, value;
            const std::string_view t = text::trim(line);
            if (!t.empty() && t.front() == '[' && text::parse_section(t, name)) {
                section = lower(name);
                first_occurrence = !sections_.contains(section);
                if (first_occurrence) sections_[section] = r.line_number();
            } else if (first_occurrence && !t.empty() && t.front() != ';' && text::parse_key_value(t, key, value)) {
                keys_.emplace(std::make_pair(section, lower(key)), r.line_number());
            }
        }
    }
    int section(std::string_view s) const {
        const auto it = sections_.find(lower(s));
        return it == sections_.end() ? 0 : it->second;
    }
    int key(std::string_view s, std::string_view k) const {
        const auto it = keys_.find({lower(s), lower(k)});
        return it == keys_.end() ? section(s) : it->second;
    }

private:
    std::map<std::string, int> sections_;
    std::map<std::pair<std::string, std::string>, int> keys_;
};

class Parser {
public:
    Parser(std::string_view text, Diagnostics* diag) : ini_(data::Ini::parse(text)), diag_(diag) {
        if (diag_) lines_.emplace(text);
    }

    Result<B2dDocument> run() {
        read_textures();
        read_frames();
        check_uids();
        if (doc_.textures.empty() && doc_.frames.empty())
            return Error{"B2D ohne Inhalt: kein [T0] mit F= und kein [F0] mit lesbarem D="};
        return std::move(doc_);
    }

private:
    void note(int line, const char* code, std::string text) {
        if (diag_) diag_->push_back({line, code, std::move(text)});
    }
    int line_of(std::string_view section, std::string_view key) const { return lines_ ? lines_->key(section, key) : 0; }

    // Wert wie GetPrivateProfileStringA mit Puffer buffer; leer heißt "fehlt" (Rückgabe 0 im Original).
    std::string value(const std::string& section, const std::string& key, size_t buffer) {
        const auto raw = ini_.get(section, key);
        if (!raw || raw->empty()) return {};
        if (raw->size() > buffer - 1)
            note(line_of(section, key), "b2d.lang",
                 "[" + section + "] " + key + ": Wert auf " + std::to_string(buffer - 1) + " Zeichen gekürzt");
        return ini_.get_string(section, key, {}, buffer);
    }

    // Abschnitte bzw. Schlüssel mit höherem Index als dem, an dem die Folge endete: das Original liest sie nicht.
    void report_skipped(const std::vector<std::string_view>& names, std::string_view prefix, int stop,
                        const std::string& where) {
        for (const std::string_view n : names) {
            const int i = index_of(n, prefix);
            if (i <= stop) continue;
            const int line = lines_ ? (where.empty() ? lines_->section(n) : lines_->key(where, n)) : 0;
            note(line, "b2d.folge",
                 (where.empty() ? std::string() : "[" + where + "] ") + std::string(n) +
                     " übergangen: Folge endet bei " + std::string(prefix) + std::to_string(stop));
        }
    }

    void read_textures() {
        int n = 0;
        for (;; ++n) {
            const std::string sec = numbered("T", n);
            std::string path = value(sec, "F", kPathBuffer);
            if (path.empty()) break;
            B2dTexture t;
            t.index = n;
            t.uid = ini_.get_int(sec, "UId", -1);
            t.path = std::move(path);
            doc_.textures.push_back(std::move(t));
        }
        report_skipped(ini_.sections(), "T", n, {});
    }

    void read_frames() {
        int n = 0;
        for (;; ++n) {
            const std::string sec = numbered("F", n);
            const std::string head = value(sec, "D", kLineBuffer);
            if (head.empty()) break;
            B2dFrame f;
            f.index = n;
            // "%[^"]" %d %d (0x560c28).
            // ABWEICHUNG: Das Original liest den Namen in char[0x40] (fn_53a030, 0x404e50) und kopiert ihn nach +0xc
            // eines 0x60-Byte-Knotens (named_node_add_539e00) ohne Grenze; hier ohne Längengrenze, kein Überlauf.
            data::Scanner s(head);
            s.quoted(f.name).space().i32(f.width).space().i32(f.height);
            if (s.fields() != 3) {
                // Original: break aus der Rahmenschleife, alle weiteren Rahmen fehlen.
                note(line_of(sec, "D"), "b2d.rahmen",
                     "[" + sec + "] D: " + std::to_string(s.fields()) + " statt 3 Felder, Rahmenfolge endet");
                break;
            }
            read_bitmaps(sec, f);
            read_buttons(sec, f);
            doc_.frames.push_back(std::move(f));
        }
        report_skipped(ini_.sections(), "F", n, {});
    }

    void read_bitmaps(const std::string& sec, B2dFrame& f) {
        int n = 0;
        for (;; ++n) {
            const std::string key = numbered("B", n);
            const std::string line = value(sec, key, kLineBuffer);
            if (line.empty()) break;
            // "%[^"]" %d %d %d %d %d %d %d %d %f %f %f %f (0x5acffc); Ablage wie fn_53a030.
            // ABWEICHUNG: Name im Original in char[0x40] ohne Grenze (fn_53a030), hier ohne Längengrenze.
            B2dBitmap b;
            data::Scanner s(line);
            s.quoted(b.name);
            for (int* p : {&b.texture_uid, &b.id, &b.x, &b.y, &b.w, &b.h, &b.src_x, &b.src_y}) s.space().i32(*p);
            for (float* p : {&b.u, &b.v, &b.du, &b.dv}) s.space().f32(*p);
            if (s.fields() != 13) {
                // Original: break aus der Bildschleife dieses Rahmens; der nächste Rahmen wird weiter gelesen.
                note(line_of(sec, key), "b2d.bild",
                     "[" + sec + "] " + key + ": " + std::to_string(s.fields()) + " statt 13 Felder, Bildfolge endet");
                break;
            }
            f.bitmaps.push_back(std::move(b));
        }
        report_skipped(ini_.keys(sec), "B", n, sec);
    }

    void read_buttons(const std::string& sec, B2dFrame& f) {
        int n = 0;
        for (;; ++n) {
            const std::string key = numbered("PB", n);
            const std::string line = value(sec, key, kLineBuffer);
            if (line.empty()) break;
            // "%[^"]" "%[^"]" %d %d %d %d %d (0x560c00), eigener Durchlauf in 0x404e50: hängt nicht an den Bildern.
            // ABWEICHUNG: beide Namen im Original in char[0x40] ohne Grenze, hier ohne Längengrenze.
            B2dButton b;
            data::Scanner s(line);
            s.quoted(b.control).space().quoted(b.frame);
            for (int* p : {&b.value, &b.x, &b.y, &b.w, &b.h}) s.space().i32(*p);
            if (s.fields() != 7) {
                note(line_of(sec, key), "b2d.knopf",
                     "[" + sec + "] " + key + ": " + std::to_string(s.fields()) + " statt 7 Felder, Knopffolge endet");
                break;
            }
            f.buttons.push_back(std::move(b));
        }
        report_skipped(ini_.keys(sec), "PB", n, sec);
    }

    // Bild mit UId >= 0 ohne passende Textur: das Original lässt +0x30 auf 0 und zeichnet es nicht (fn_53a030).
    void check_uids() {
        if (!diag_) return;
        for (const B2dFrame& f : doc_.frames) {
            for (size_t i = 0; i < f.bitmaps.size(); ++i) {
                const B2dBitmap& b = f.bitmaps[i];
                if (b.texture_uid < 0 || doc_.find_texture(b.texture_uid)) continue;
                const std::string sec = numbered("F", f.index);
                const std::string key = numbered("B", static_cast<int>(i));
                note(line_of(sec, key), "b2d.uid",
                     "[" + sec + "] " + key + ": keine Textur mit UId " + std::to_string(b.texture_uid));
            }
        }
    }

    data::Ini ini_;
    Diagnostics* diag_;
    std::optional<LineIndex> lines_;
    B2dDocument doc_;
};

}  // namespace

const B2dBitmap* B2dFrame::find_id(int id) const {
    // Liste des Originals ist umgekehrt zur Datei (0x539e90), Suche ab Listenanfang (0x539f20).
    for (const B2dBitmap& b : std::views::reverse(bitmaps))
        if (b.id == id) return &b;
    return nullptr;
}

const B2dFrame* B2dDocument::find_frame(std::string_view name) const {
    for (const B2dFrame& f : frames)
        if (files::iequals(f.name, name)) return &f;
    return nullptr;
}

const B2dTexture* B2dDocument::find_texture(int uid) const {
    if (uid < 0) return nullptr;
    for (const B2dTexture& t : textures)
        if (t.uid == uid) return &t;
    return nullptr;
}

std::string B2dDocument::texture_path(const B2dTexture& t) const {
    return path.empty() ? std::string() : b2d_resolve_path(path, t.path);
}

Result<B2dDocument> parse_b2d(std::string_view text, Diagnostics* diag) {
    return Parser(text, diag).run();
}

Result<B2dDocument> load_b2d(const files::FileSystem& fs, std::string_view b2d_path, Diagnostics* diag) {
    const auto text = fs.read_text(b2d_path);
    if (!text) return Error{"B2D-Datei fehlt: " + std::string(b2d_path)};
    Result<B2dDocument> doc = parse_b2d(*text, diag);
    if (!doc) return Error{std::string(b2d_path) + ": " + doc.error()};
    doc->path = files::normalize(b2d_path);
    return doc;
}

std::string b2d_resolve_path(std::string_view b2d_path, std::string_view texture_path) {
    const bool absolute = (!texture_path.empty() && (texture_path[0] == '/' || texture_path[0] == '\\')) ||
                          (texture_path.size() >= 2 && texture_path[1] == ':');
    if (absolute) return files::normalize(texture_path);
    const std::string base = files::normalize(b2d_path);
    const size_t slash = base.rfind('/');
    if (slash == std::string::npos) return files::normalize(texture_path);
    std::string joined = base.substr(0, slash + 1);
    joined.append(texture_path);
    return files::normalize(joined);
}

}  // namespace restta::assets
