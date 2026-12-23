// Routen für den Autopiloten (app/route.h): Abschnitte lesen, Bereich wählen, Skript bauen.
#include "app/route.h"

#include "app/route_verbs.h"
#include "core/files.h"
#include "core/text.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <utility>

namespace restta::app::route {

namespace {

constexpr size_t kNone = static_cast<size_t>(-1);
constexpr int kFirstSlot = 1;

// Eine übersetzte Zeile der Route mit ihrer Nummer (für die Hilfen und die Fehler).
struct Item {
    int line = 0;
    std::vector<std::string> script;
    std::vector<Note> helps;
};

struct Section {
    std::string name;
    int number = 0;
    std::vector<Item> items;
    size_t gap_at = kNone;  // Index des ersten Eintrags hinter der Zeile gap (die Probe)
    std::string gap_text;
    bool save = true;

    bool has_gap() const { return gap_at != kNone; }
};

std::string place(const std::string& name, int line) {
    return name + ":" + std::to_string(line);
}

void read_gap(Section& s, const debug::Args& args, const std::string& at, std::vector<Error>& errors) {
    if (s.has_gap()) return errors.push_back({at, "gap steht schon in dieser Route (eine Lücke je Abschnitt)"});
    if (args.empty()) return errors.push_back({at, "gap MELDUNG: die Meldung nennt, woran der Weg hängt"});
    s.gap_at = s.items.size();
    s.gap_text = args.join(0);
}

void read_save(Section& s, const debug::Args& args, const std::string& at, std::vector<Error>& errors) {
    if (args.size() == 1 && files::iequals(args[0], "off")) {
        s.save = false;
        return;
    }
    errors.push_back(
        {at, "save off ist die einzige Form (sonst legt der Lauf nach jedem Abschnitt einen Spielstand ab)"});
}

void read_line(Section& s, int number, std::string_view text, std::vector<Error>& errors) {
    const std::string at = place(s.name, number);
    const Result<debug::ParsedLine> parsed = debug::parse_line(text);
    if (!parsed) return errors.push_back({at, parsed.error()});
    const debug::ParsedLine& line = *parsed;
    if (line.name.empty()) return;
    if (line.name == "gap") return read_gap(s, line.args, at, errors);
    if (line.name == "save") return read_save(s, line.args, at, errors);
    Translation t = translate_line(line);
    if (!t.error.empty()) return errors.push_back({at, t.error});
    s.items.push_back(Item{number, std::move(t.script), std::move(t.helps)});
}

Section read_section(const Source& source, std::vector<Error>& errors) {
    Section s;
    s.name = source.name;
    s.number = section_number(source.name);
    text::LineReader lines(source.text);
    std::string_view line;
    while (lines.next(line)) read_line(s, lines.line_number(), line, errors);
    return s;
}

// Alle Quellen nach Namen sortiert lesen; Namen und Nummern müssen stimmen und eindeutig sein.
std::vector<Section> read_all(const std::vector<Source>& sources, std::vector<Error>& errors) {
    std::vector<Section> out;
    for (const Source& src : sources) {
        if (!valid_section_name(src.name)) {
            errors.push_back({src.name, "Name des Abschnitts muss NN_name sein (zwei Ziffern, Kleinbuchstaben)"});
            continue;
        }
        out.push_back(read_section(src, errors));
    }
    std::sort(out.begin(), out.end(), [](const Section& a, const Section& b) { return a.name < b.name; });
    for (size_t i = 1; i < out.size(); ++i) {
        if (out[i].number == out[i - 1].number)
            errors.push_back(
                {out[i].name, "die Nummer " + std::to_string(out[i].number) + " gehört schon " + out[i - 1].name});
    }
    return out;
}

// Abschnitt zu "02", "2", "02_c1m2" oder "c1m2".
size_t find_section(const std::vector<Section>& sections, std::string_view key) {
    int number = 0;
    const bool numeric = text::parse_int(key, number);
    for (size_t i = 0; i < sections.size(); ++i) {
        const Section& s = sections[i];
        if (files::iequals(s.name, key) || files::iequals(std::string_view(s.name).substr(3), key)) return i;
        if (numeric && s.number == number) return i;
    }
    return kNone;
}

struct Range {
    size_t first = 0;
    size_t last = 0;
    bool ok = false;
};

Range select_range(const std::vector<Section>& sections, const Options& o, std::vector<Error>& errors) {
    Range r;
    if (sections.empty()) {
        errors.push_back({"route", "keine Route gefunden (tests/playthrough/NN_name.route)"});
        return r;
    }
    r.first = 0;
    r.last = sections.size() - 1;
    if (!o.from.empty()) {
        r.first = find_section(sections, o.from);
        if (r.first == kNone) errors.push_back({"route", "-autopilot-from: kein Abschnitt '" + o.from + "'"});
    }
    if (!o.to.empty()) {
        r.last = find_section(sections, o.to);
        if (r.last == kNone) errors.push_back({"route", "-autopilot-to: kein Abschnitt '" + o.to + "'"});
    }
    if (r.first == kNone || r.last == kNone) return r;
    if (r.first > r.last) {
        errors.push_back({"route", "-autopilot-from liegt hinter -autopilot-to"});
        return r;
    }
    if (r.first > 0 && !sections[r.first - 1].save) {
        errors.push_back(
            {"route", "-autopilot-from: " + sections[r.first - 1].name + " legt keinen Stand ab (save off)"});
        return r;
    }
    r.ok = true;
    return r;
}

void add_all(std::vector<std::string>& out, std::initializer_list<std::string> lines) {
    out.insert(out.end(), lines.begin(), lines.end());
}

// Hauptmenü, Laden, Kampagnenübersicht (Namen der Knöpfe wie tools/restta-scripts/kampagne-c1.txt).
void load_block(std::vector<std::string>& out, int slot) {
    const std::string ls = "LS_" + std::to_string(slot);
    add_all(out, {"waitfor ui LoadGame 900", "click LoadGame", "waitfor ui " + ls + " 300", "click " + ls,
                  "waitfor ui LS_LOAD_OK 120", "click LS_LOAD_OK", "waitfor ui c5 600"});
}

std::string two_digits(int n) {
    return std::string(1, static_cast<char>('0' + n / 10 % 10)) + static_cast<char>('0' + n % 10);
}

// Spielstand ablegen (Übersicht c4, Platz, Name "S<NN>" über Tasten, die Vorgabe des Platzes hat acht Zeichen) und
// sofort wieder laden (zurück ins Hauptmenü über c6, dann load_block).
void save_block(std::vector<std::string>& out, const Section& s) {
    const int slot = save_slot(s.number);
    const std::string ls = "LS_" + std::to_string(slot);
    out.push_back("# Zwischenstand nach " + s.name + ": ablegen auf " + ls + " und sofort wieder laden");
    add_all(out,
            {"waitfor ui c4 600", "click c4", "waitfor ui " + ls + " 300", "click " + ls, "waitfor ui LS_SAVE_OK 120"});
    for (int i = 0; i < 8; ++i) out.emplace_back("key Backspace");
    const std::string name = two_digits(s.number);
    add_all(out, {"key S", std::string("key ") + name[0], std::string("key ") + name[1], "waitfor ui LS_SAVE_OK 120",
                  "click LS_SAVE_OK", "waitfor ui c6 600", "click c6"});
    load_block(out, slot);
}

// Kept state of a section (app/route_states.h).
std::string state_command(const char* verb, const Section& s) {
    return std::string("route_state ") + verb + " " + s.name + " " + std::to_string(save_slot(s.number));
}

class Builder {
public:
    Builder(Plan& plan, const std::vector<Section>& sections, const Options& options, Range range)
        : plan_(plan), sections_(sections), options_(options), range_(range) {}

    void build() {
        const Section& first = sections_[range_.first];
        const Section& last = sections_[range_.last];
        line("# übersetzt aus tests/playthrough: " + first.name + " bis " + last.name + " (app/route.h)");
        echo("route: beginn " + first.name + " bis " + last.name);
        if (range_.first > 0) entry(sections_[range_.first - 1]);
        for (size_t i = range_.first; i <= range_.last; ++i) {
            plan_.sections.push_back(sections_[i].name);
            if (!play(sections_[i], i + 1 < sections_.size())) return;
        }
        echo("route: fertig");
        finish_green(0);
    }

private:
    // Only a run from the very start replaces the kept states: after an entry they would build on older ones.
    void finish_green(int code) {
        if (range_.first == 0) line("route_state keep");
        line("quit " + std::to_string(code));
    }

    void line(std::string text) { plan_.script.push_back(std::move(text)); }
    void echo(const std::string& text) { line("echo " + quote_word(text)); }

    // Einstieg mitten in der Strecke: Spielstand des Vorgängers laden (eine Abkürzung, also eine Hilfe).
    void entry(const Section& before) {
        plan_.helps.add(HelpKind::DirectStart, "Einstieg ab " + sections_[range_.first].name + " (-autopilot-from)");
        echo("route: einstieg über " + before.name);
        line(state_command("load", before));
        load_block(plan_.script, save_slot(before.number));
    }

    void play_items(const Section& s, size_t from, size_t to) {
        for (size_t i = from; i < to; ++i) {
            const Item& item = s.items[i];
            for (const std::string& l : item.script) line(l);
            for (const Note& n : item.helps) plan_.helps.add(n.kind, n.what + " (" + place(s.name, item.line) + ")");
        }
    }

    // false: der Lauf endet in diesem Abschnitt (Lücke).
    bool play(const Section& s, bool more_follow) {
        echo("route: abschnitt " + s.name);
        line("route_section");
        line("step " + s.name);
        if (!s.has_gap()) {
            play_items(s, 0, s.items.size());
            echo("route: ende " + s.name);
            if (s.save && more_follow) {
                save_block(plan_.script, s);
                line(state_command("store", s));
            }
            return true;
        }
        play_items(s, 0, s.gap_at);
        // Ohne Zeilen hinter gap gibt es nichts zu proben: der Abschnitt endet an der Lücke.
        const bool probe = options_.probe_gaps && s.gap_at < s.items.size();
        if (!probe) {
            plan_.gap = s.name + ": " + s.gap_text;
            echo("route: gap " + plan_.gap);
            finish_green(kExitGap);
            return false;
        }
        echo("route: probe " + s.name + ": " + s.gap_text);
        play_items(s, s.gap_at, s.items.size());
        echo("route: gap geschlossen " + s.name + ": " + s.gap_text);
        line("quit " + std::to_string(kExitGapClosed));
        return false;
    }

    Plan& plan_;
    const std::vector<Section>& sections_;
    const Options& options_;
    Range range_;
};

}  // namespace

std::string Plan::text() const {
    std::string out;
    for (const std::string& l : script) {
        out += l;
        out += '\n';
    }
    return out;
}

bool valid_section_name(std::string_view name) {
    if (name.size() < 4 || name[2] != '_') return false;
    if (!std::isdigit(static_cast<unsigned char>(name[0])) || !std::isdigit(static_cast<unsigned char>(name[1])))
        return false;
    for (const char c : name.substr(3)) {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
        if (!ok) return false;
    }
    return true;
}

int section_number(std::string_view name) {
    if (!valid_section_name(name)) return -1;
    return (name[0] - '0') * 10 + (name[1] - '0');
}

int save_slot(int number) {
    return (std::max(number, kFirstSlot) - kFirstSlot) % kSaveSlots + kFirstSlot;
}

Plan make_plan(const std::vector<Source>& sources, const Options& options) {
    Plan plan;
    const std::vector<Section> sections = read_all(sources, plan.errors);
    const Range range = select_range(sections, options, plan.errors);
    if (!plan.ok() || !range.ok) return plan;
    Builder(plan, sections, options, range).build();
    return plan;
}

}  // namespace restta::app::route
