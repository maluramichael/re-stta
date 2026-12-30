// Leser der Skriptsequenzen export/sse/<level>/*.sse (world/sse_file.h, Paket w8-sequenzen).
//
// Vorbild ist scripted_sequence_load_51ad50 0x51ad50: Die Datei ist eine INI, gelesen über GetPrivateProfileStringA
// und GetPrivateProfileIntA (hier data::Ini mit denselben Regeln), in dieser Reihenfolge:
//   [Definition] NumComponents (0x58aba4), Name (0x56afd4, Puffer 0x20), Length (0x58ab54);
//   je Komponente i < NumComponents Abschnitt "C%d" (0x58ab50): Name (Puffer 0x20), NPK, NRK, NCK
//   (0x58ab4c, 0x58ab48, 0x58ab44), Target (0x58ab3c, Puffer 0x20, setzt Bit 0x10 der Komponente);
//   "P%d" (0x58ab38) mit "%d %f %f %f %f %f %f %f %f %f" (0x58ab18), alle neun Zahlen mal 0.01f (0x55c31c);
//   "R%d" (0x58ab14) mit "%d %f %f %f %f %f %f %f %f" (0x58aaf8);
//   "N%d" (0x58aaf4) mit "%d" (0x5610d4), dann "N%dC%d" (0x58aaec) ab C0, bis ein Schlüssel fehlt oder leer ist.
// Befehle nach der ersten Zahl: 0, 3, 5, 6 mit '%d "%[^"]"' (0x58aae0), 1 und 9 mit "%d %d" (0x56b0b8), 2 und 4 mit
// '%d "%[^"]" "%[^"]"' (0x58aacc), 7 und 8 mit '%d "%[^"]" "%[^"]" "%[^"]"' (0x58aab0); jede andere Nummer meldet
// "SS: [%d] is not a support command!" (0x58aa8c) und legt keinen Befehl an. In den 135 Dateien der Installation
// kommen nur 1, 3, 7 und 8 vor (Datentest).
//
// ABWEICHUNG: Das Original verwirft die ganze Sequenz ("[SS]: Error in Scripted Sequence [%s]!", 0x58a9c0), wenn
// NumComponents oder Length 0 ist, ein Name fehlt oder ein Schlüssel P/R/N fehlt. Der eingefrorene Header verlangt
// einen Error nur ohne [Definition] mit Length; alles andere wird hier eine Diagnostic und übergangen. Ebenso
// behalten im Original Felder eines nicht ganz gelesenen Befehls den Inhalt des vorigen Befehls (Puffer im
// Stapelrahmen); hier sind sie leer.
// ABWEICHUNG: Die Argumente von Befehlen liest das Original ohne Breitenangabe in Puffer zu 0x20 bis 0x200 Byte
// (Pufferüberlauf); hier ohne Grenze.
#include "world/sse_file.h"

#include "core/files.h"
#include "data/ini.h"
#include "data/scan.h"

#include <algorithm>
#include <cstdio>
#include <limits>
#include <string>

namespace restta::world {

namespace {

constexpr size_t kNameBuffer = 0x20;    // Name, Target (0x51ad50: Puffer 0x20)
constexpr size_t kValueBuffer = 0x400;  // Werte der Schlüssel (0x51ad50: Puffer 0x400)
constexpr float kHundredth = 0.01f;     // 0x55c31c, Zentimeter nach Meter

void note(Diagnostics* diag, int line, const char* code, std::string text) {
    if (diag) diag->push_back(Diagnostic{line, code, std::move(text)});
}

// A count written in the file, never more than there are entries it could count.
int32_t bounded_count(int32_t count, size_t entries, const std::string& what, Diagnostics* diag) {
    if (count < 0 || static_cast<size_t>(count) <= entries) return count;
    note(diag, 0, "sse_count", what + " " + std::to_string(count) + " is more than the file can hold");
    return static_cast<int32_t>(entries);
}

// Whole time units like 0x51c3f0, also for a time outside int (a broken Length or key).
int32_t whole_units(double t) {
    constexpr int32_t kLow = std::numeric_limits<int32_t>::min();
    constexpr int32_t kHigh = std::numeric_limits<int32_t>::max();
    if (!(t > static_cast<double>(kLow))) return kLow;
    return t < static_cast<double>(kHigh) ? static_cast<int32_t>(t) : kHigh;
}

std::string key_name(const char* fmt, int a, int b = 0) {
    char buf[32];
    std::snprintf(buf, sizeof buf, fmt, a, b);
    return buf;
}

// Zahl der gelesenen Felder eines Befehls nach seinem Format (0x51ad50).
int read_command(std::string_view value, SseCommand& out) {
    data::Scanner s(value);
    int32_t op = 0;
    s.i32(op);
    if (s.fields() == 0) return 0;
    out.op = op;
    out.args.clear();
    int want = 0;
    switch (op) {
        case 0:
        case 3:
        case 5:
        case 6:
            want = 1;
            break;
        case 2:
        case 4:
            want = 2;
            break;
        case 7:
        case 8:
            want = 3;
            break;
        case 1:
        case 9: {
            int32_t v = 0;
            s.space().i32(v);
            out.args.push_back(s.fields() >= 2 ? std::to_string(v) : std::string{});
            return s.fields() == 2 ? 2 : -s.fields();
        }
        default:
            return -100;  // kein unterstützter Befehl
    }
    for (int i = 0; i < want; ++i) {
        std::string a;
        s.space().quoted(a);
        out.args.push_back(s.fields() == i + 2 ? a : std::string{});
    }
    return s.fields() == want + 1 ? want + 1 : -s.fields();
}

// Schlüssel P, R und N eines Abschnitts "C%d" in die Komponente c.
struct SseComponentReader {
    const data::Ini& ini;
    const std::string& sec;
    Diagnostics* diag;
    SseComponent& c;

    void read_keys() const;
    void read_position(int32_t k) const;
    void read_rotation(int32_t k) const;
    void read_command_key(int32_t k) const;
    // Befehl "N%dC%d" an ck; false am ersten fehlenden oder leeren Schlüssel.
    bool read_command_at(int32_t k, int j, SseCommandKey& ck) const;
};

void SseComponentReader::read_keys() const {
    const size_t entries = ini.keys(sec).size();
    const auto count = [&](const char* key) {
        return bounded_count(ini.get_int(sec, key, 0), entries, "[" + sec + "] " + key, diag);
    };
    const int32_t npk = count("NPK"), nrk = count("NRK"), nck = count("NCK");
    for (int32_t k = 0; k < npk; ++k) read_position(k);
    for (int32_t k = 0; k < nrk; ++k) read_rotation(k);
    for (int32_t k = 0; k < nck; ++k) read_command_key(k);
}

void SseComponentReader::read_position(int32_t k) const {
    const std::string key = key_name("P%d", k);
    const std::string v = ini.get_string(sec, key, {}, kValueBuffer);
    const int line = ini.line_of(sec, key);
    if (v.empty()) {
        // "Invalid position key [%s] in scripted sequence [%s]!" (0x58aa54)
        note(diag, line, "sse_position", "[" + sec + "] " + key + " fehlt");
        return;
    }
    SsePositionKey p;
    float x[9] = {};
    int32_t t = 0;
    data::Scanner s(v);
    s.i32(t);
    for (float& value : x) s.space().f32(value);
    if (s.fields() != 10) note(diag, line, "sse_position", "[" + sec + "] " + key + ": nicht alle 10 Zahlen");
    p.time = static_cast<uint32_t>(t);
    for (float& value : x) value *= kHundredth;
    p.tangent_in = {x[0], x[1], x[2]};
    p.tangent_out = {x[3], x[4], x[5]};
    p.position = {x[6], x[7], x[8]};
    c.positions.push_back(p);
}

void SseComponentReader::read_rotation(int32_t k) const {
    const std::string key = key_name("R%d", k);
    const std::string v = ini.get_string(sec, key, {}, kValueBuffer);
    const int line = ini.line_of(sec, key);
    if (v.empty()) {
        // "Invalid rotation key [%s] in scripted sequence [%s]!" (0x58aa1c)
        note(diag, line, "sse_rotation", "[" + sec + "] " + key + " fehlt");
        return;
    }
    SseRotationKey r;
    int32_t t = 0;
    data::Scanner s(v);
    s.i32(t);
    for (float& value : r.values) s.space().f32(value);
    if (s.fields() != 9) note(diag, line, "sse_rotation", "[" + sec + "] " + key + ": nicht alle 9 Zahlen");
    r.time = static_cast<uint32_t>(t);
    c.rotations.push_back(r);
}

void SseComponentReader::read_command_key(int32_t k) const {
    const std::string key = key_name("N%d", k);
    const std::string v = ini.get_string(sec, key, {}, kValueBuffer);
    if (v.empty()) {
        // "Invalid command key [%s] in scripted sequence [%s]!" (0x58a9e8)
        note(diag, ini.line_of(sec, key), "sse_command", "[" + sec + "] " + key + " fehlt");
        return;
    }
    SseCommandKey ck;
    int32_t t = 0;
    data::Scanner s(v);
    s.i32(t);
    ck.time = static_cast<uint32_t>(t);
    for (int j = 0; read_command_at(k, j, ck); ++j) {
    }
    c.commands.push_back(std::move(ck));
}

bool SseComponentReader::read_command_at(int32_t k, int j, SseCommandKey& ck) const {
    const std::string ckey = key_name("N%dC%d", k, j);
    const std::string cv = ini.get_string(sec, ckey, {}, kValueBuffer);
    if (cv.empty()) return false;
    SseCommand cmd;
    const int got = read_command(cv, cmd);
    const int line = ini.line_of(sec, ckey);
    if (got == 0) {
        note(diag, line, "sse_command", "[" + sec + "] " + ckey + ": keine Befehlsnummer");
        return true;
    }
    if (got == -100) {
        // "SS: [%d] is not a support command!" (0x58aa8c): kein Eintrag
        note(diag, line, "sse_command",
             "[" + sec + "] " + ckey + ": Befehl " + std::to_string(cmd.op) + " wird nicht unterstützt");
        return true;
    }
    if (got < 0) note(diag, line, "sse_command", "[" + sec + "] " + ckey + ": Argumente unvollständig");
    ck.commands.push_back(std::move(cmd));
    return true;
}

}  // namespace

const SseComponent* SseFile::find(std::string_view component_name) const {
    for (const SseComponent& c : components)
        if (files::iequals(c.name, component_name)) return &c;
    return nullptr;
}

// Lage zur Zeit t wie 0x51be70 mit keyframe_find_fraction_51c3f0 und curve_eval_51c5a0:
// - ORIGINAL: t wird auf ganze Einheiten abgeschnitten (0x51c3f0: (int)(Length * v)).
// - Gesucht wird der erste Schlüssel mit Zeit > t. Vor dem ersten Schlüssel gilt der erste, hinter dem letzten der
//   letzte (lo == hi: Lage ohne Kurve).
// - Dazwischen eine kubische Bézier-Kurve in Bernstein-Form: P0 = Lage lo, C1 = P0 + tangent_out(lo) * d,
//   C2 = P1 + tangent_in(hi) * d, P1 = Lage hi mit d = (Zeit hi - Zeit lo) * 1/3 (0x55c554), Anteil
//   u = (t - Zeit lo) / (Zeit hi - Zeit lo) in double, an die Kurve als float.
vec3 sse_position_at(const SseComponent& c, double t) {
    if (c.positions.empty()) return {};
    if (c.positions.size() == 1) return c.positions.front().position;
    const int32_t ti = whole_units(t);
    size_t i = 0;
    const size_t n = c.positions.size();
    while (i < n && !(ti < static_cast<int32_t>(c.positions[i].time))) ++i;
    if (i == 0) return c.positions.front().position;
    if (i == n) return c.positions.back().position;
    const SsePositionKey& k0 = c.positions[i - 1];
    const SsePositionKey& k1 = c.positions[i];
    const int32_t t0 = static_cast<int32_t>(k0.time), t1 = static_cast<int32_t>(k1.time);
    const int64_t span = int64_t{t1} - t0;
    const float u = static_cast<float>(static_cast<double>(int64_t{ti} - t0) / static_cast<double>(span));
    const float d = static_cast<float>(span) * 0.333333343f;  // 0x55c554
    const vec3 c1 = k0.position + k0.tangent_out * d;
    const vec3 c2 = k1.position + k1.tangent_in * d;
    const double s = 1.0 - static_cast<double>(u), uu = static_cast<double>(u);
    const auto axis = [&](float p0, float a, float b, float p1) {
        const double v = ((s * p0 + 3.0 * uu * a) * s + 3.0 * uu * uu * b) * s + uu * uu * p1 * uu;
        return static_cast<float>(v);
    };
    return {axis(k0.position.x, c1.x, c2.x, k1.position.x), axis(k0.position.y, c1.y, c2.y, k1.position.y),
            axis(k0.position.z, c1.z, c2.z, k1.position.z)};
}

Result<SseFile> parse_sse(std::string_view text, Diagnostics* diag) {
    const data::Ini ini = data::Ini::parse(text);
    constexpr std::string_view kDef = "Definition";  // 0x58ab98
    if (!ini.has_section(kDef)) return Error{"Skriptsequenz ohne Abschnitt [Definition]"};
    const int32_t length = ini.get_int(kDef, "Length", 0);
    if (length <= 0) return Error{"Skriptsequenz ohne Length in [Definition]"};

    SseFile f;
    f.length = static_cast<uint32_t>(length);
    f.name = ini.get_string(kDef, "Name", {}, kNameBuffer);
    if (f.name.empty()) note(diag, ini.line_of(kDef, "Name"), "sse_name", "[Definition] ohne Name");
    int32_t count = ini.get_int(kDef, "NumComponents", 0);
    if (count <= 0) {
        note(diag, ini.line_of(kDef, "NumComponents"), "sse_count", "[Definition] ohne Komponenten (NumComponents)");
        count = 0;
    }
    count = bounded_count(count, ini.sections().size(), "NumComponents", diag);

    for (int32_t i = 0; i < count; ++i) {
        const std::string sec = key_name("C%d", i);
        if (!ini.has_section(sec)) {
            note(diag, 0, "sse_component", "Abschnitt [" + sec + "] fehlt");
            continue;
        }
        SseComponent c;
        c.index = i;
        c.name = ini.get_string(sec, "Name", {}, kNameBuffer);
        if (c.name.empty()) note(diag, 0, "sse_component", "[" + sec + "] ohne Name");
        c.target = ini.get_string(sec, "Target", {}, kNameBuffer);
        const SseComponentReader reader{ini, sec, diag, c};
        reader.read_keys();
        f.components.push_back(std::move(c));
    }
    return f;
}

Result<SseFile> load_sse(const files::FileSystem& fs, std::string_view path, Diagnostics* diag) {
    const auto text = fs.read_text(path);
    if (!text) return Error{"Skriptsequenz " + std::string(path) + " nicht gefunden"};
    auto r = parse_sse(*text, diag);
    if (!r) return Error{"Skriptsequenz " + std::string(path) + ": " + r.error()};
    return r;
}

}  // namespace restta::world
