// Tests für data/ini.h. Erwartete Werte gemessen am 30.11.2026 mit GetPrivateProfileStringA/IntA unter Windows 11;
// unter Windows prüfen die Differenztests jede Regel gegen die API selbst (synthetische Dateien und mit RESTTA_DATA
// alle INI-Dateien der Installation).
#include "test.h"

#include "core/files.h"
#include "data/ini.h"

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

using restta::data::Ini;

namespace {

std::string str(std::optional<std::string_view> v) {
    return v ? std::string(*v) : std::string("<fehlt>");
}

std::vector<std::string> strings(const std::vector<std::string_view>& v) {
    std::vector<std::string> r;
    r.reserve(v.size());
    for (auto s : v) r.emplace_back(s);
    return r;
}

std::string join(const std::vector<std::string>& v) {
    std::string r;
    for (const auto& s : v) r += "[" + s + "]";
    return r;
}

}  // namespace

TEST("data: Ini Abschnitte und Schlüssel ohne Groß-/Kleinschreibung, erster Treffer") {
    const Ini ini = Ini::parse(
        "; Kopf\r\n"
        "[Sec]\r\n"
        "  Key  =  wert mit  Leerzeichen  \r\n"
        "key=zweiter\r\n"
        "[sec]\r\n"
        "nur2=x\r\n");
    CHECK_EQ(str(ini.get("Sec", "key")), std::string("wert mit  Leerzeichen"));
    CHECK_EQ(str(ini.get("SEC", "KEY")), std::string("wert mit  Leerzeichen"));
    CHECK_EQ(str(ini.get(" Sec ", " key ")), std::string("wert mit  Leerzeichen"));  // Abfrage: Leerzeichen fallen weg
    CHECK(!ini.get("\tSec", "key"));                                                 // Tabulator nicht
    CHECK(!ini.get("Sec", "key\t"));
    CHECK(!ini.get("sec", "nur2"));  // nur der erste gleichnamige Abschnitt wird durchsucht
    CHECK(ini.has_section("SEC"));
    CHECK(!ini.has_section("Kopf"));
    CHECK_EQ(join(strings(ini.sections())), std::string("[Sec][sec]"));
    CHECK_EQ(join(strings(ini.keys("sec"))), std::string("[Key][key]"));
    // Groß-/Kleinschreibung nur für ASCII (0xc4/0xe4 sind verschieden).
    const Ini lat = Ini::parse("[S]\r\n\xc4K=upper\r\n");
    CHECK_EQ(str(lat.get("s", "\xc4k")), std::string("upper"));
    CHECK(!lat.get("s", "\xe4k"));
}

TEST("data: Ini Zeilen, Kommentare, Anführungszeichen") {
    const Ini ini = Ini::parse(
        "vorher=1\r\n"
        "[S]\r\n"
        "q1=\"quoted\"\r\n"
        "q2=\"a\" 1 \"b\"\r\n"
        "q3='single'\r\n"
        "q4=\"offen\r\n"
        "q5=\"\r\n"
        "q6=\"\"\r\n"
        "q7= \" innen \" \r\n"
        "q8='gemischt\"\r\n"
        "q9='\"x\"'\r\n"
        "ohne\r\n"
        "ohne=later\r\n"
        ";c=kommentar\r\n"
        "  ;d=kommentar\r\n"
        "#h=raute\r\n"
        "a;b=1\r\n"
        "leer=\r\n"
        "=nokey\r\n"
        "eq=a=b\r\n"
        "\x01k\x1a=\x02v\x10\r\n"
        "x7f=\x7fv\x7f\r\n");
    CHECK_EQ(str(ini.get("S", "q1")), std::string("quoted"));
    CHECK_EQ(str(ini.get("S", "q2")), std::string("a\" 1 \"b"));
    CHECK_EQ(str(ini.get("S", "q3")), std::string("single"));
    CHECK_EQ(str(ini.get("S", "q4")), std::string("\"offen"));
    CHECK_EQ(str(ini.get("S", "q5")), std::string("\""));
    CHECK_EQ(str(ini.get("S", "q6")), std::string(""));
    CHECK_EQ(str(ini.get("S", "q7")), std::string(" innen "));
    CHECK_EQ(str(ini.get("S", "q8")), std::string("'gemischt\""));
    CHECK_EQ(str(ini.get("S", "q9")), std::string("\"x\""));
    CHECK_EQ(str(ini.get("S", "ohne")), std::string("later"));  // Zeile ohne '=' zählt nicht
    CHECK(!ini.get("S", ";c"));
    CHECK(!ini.get("S", ";d"));
    CHECK_EQ(str(ini.get("S", "#h")), std::string("raute"));
    CHECK_EQ(str(ini.get("S", "a;b")), std::string("1"));
    CHECK_EQ(str(ini.get("S", "leer")), std::string(""));
    CHECK_EQ(str(ini.get("S", "")), std::string("nokey"));
    CHECK_EQ(str(ini.get("S", "eq")), std::string("a=b"));
    CHECK_EQ(str(ini.get("S", "k")), std::string("v"));  // Bytes <= 0x20 am Rand fallen weg
    CHECK_EQ(str(ini.get("S",
                         "\x7f"
                         "x7f")),
             std::string("<fehlt>"));
    CHECK_EQ(str(ini.get("S", "x7f")), std::string("\x7fv\x7f"));  // 0x7f ist kein Leerraum
    CHECK(!ini.get("", "vorher"));
    CHECK_EQ(join(strings(ini.keys("S"))),
             std::string("[q1][q2][q3][q4][q5][q6][q7][q8][q9][ohne][#h][a;b][leer][][eq][k][x7f]"));
}

TEST("data: Ini Abschnittszeilen") {
    const Ini ini = Ini::parse(
        "[ sp ]\r\nk=sp\r\n"
        "[br]oken\r\nk=broken\r\n"
        "[nobr\r\nk=nobr\r\n"
        "[x]y]\r\nk=xy\r\n"
        "  [T]\r\nk=t\r\n"
        "[U] =x\r\nk=u\r\n"
        ";[V]\r\nv=1\r\n"
        "[\tW\x01]\r\nk=w\r\n"
        "[]\r\nk=leer\r\n"
        "\xef\xbb\xbf[B]\r\nk=bom\r\n");
    CHECK_EQ(join(strings(ini.sections())), std::string("[sp][br][nobr][x][T][U][W][]"));
    CHECK_EQ(str(ini.get("sp", "k")), std::string("sp"));
    CHECK_EQ(str(ini.get("br", "k")), std::string("broken"));
    CHECK_EQ(str(ini.get("nobr", "k")), std::string("nobr"));
    CHECK_EQ(str(ini.get("x", "k")), std::string("xy"));
    CHECK_EQ(str(ini.get("T", "k")), std::string("t"));
    CHECK_EQ(str(ini.get("U", "v")), std::string("1"));  // ";[V]" ist Kommentar, v gehört zu U
    CHECK_EQ(str(ini.get("W", "k")), std::string("w"));
    CHECK_EQ(str(ini.get("", "k")), std::string("leer"));
    // BOM ist kein Leerraum: "\xef\xbb\xbf[B]" ist keine Abschnittszeile, das folgende k gehört noch zu [].
    CHECK_EQ(join(strings(ini.keys(""))), std::string("[k][k]"));
}

TEST("data: Ini Zeilenenden und Binärrest") {
    const Ini a = Ini::parse("[S]\na=1\rb=2\r\nc=3\n\rd=4\r\re=5");
    CHECK_EQ(join(strings(a.keys("S"))), std::string("[a][b][c][d][e]"));
    CHECK_EQ(str(a.get("S", "e")), std::string("5"));
    // Spielstand: Prüfsumme als 4 Byte hinter "[END]\r\n" (dateien-formate.md 2.7).
    const std::string plt = std::string("[Info]\r\nName=\"x\"\r\n[END]\r\n") + std::string("\xc5\x83\x04\x00", 4);
    const Ini b = Ini::parse(plt);
    CHECK_EQ(str(b.get("info", "name")), std::string("x"));
    CHECK(b.has_section("END"));
    CHECK(b.keys("END").empty());
    // Nullbyte und 0x1a mitten im Wert bleiben.
    const Ini c =
        Ini::parse(std::string("[S]\r\na=x\0y\r\nb=1\x1a"
                               "2\r\n",
                               19));
    CHECK_EQ(str(c.get("S", "a")), std::string("x\0y", 3));
    CHECK_EQ(str(c.get("S", "b")), std::string("1\x1a"
                                               "2"));
}

TEST("data: Ini get_string wie GetPrivateProfileStringA") {
    const Ini ini = Ini::parse("[S]\r\nq=\"quoted\"\r\nlang=" + std::string(2000, 'x') + "\r\n");
    CHECK_EQ(ini.get_string("S", "q", "DEF", 3), std::string("qu"));
    CHECK_EQ(ini.get_string("S", "q", "DEF", 7), std::string("quoted"));
    CHECK_EQ(ini.get_string("S", "q", "DEF", 1), std::string(""));
    CHECK_EQ(ini.get_string("S", "q", "DEF", 0), std::string(""));
    CHECK_EQ(ini.get_string("S", "lang").size(), size_t{0x3ff});  // Puffer 0x400 wie fn_53a030
    CHECK_EQ(ini.get_string("S", "lang", {}, 1000).size(), size_t{999});
    // Vorgabe: Leerzeichen am Ende fallen weg, am Anfang nicht, Anführungszeichen bleiben.
    CHECK_EQ(ini.get_string("S", "fehlt", "def  "), std::string("def"));
    CHECK_EQ(ini.get_string("S", "fehlt", "  def"), std::string("  def"));
    CHECK_EQ(ini.get_string("S", "fehlt", "\"def\""), std::string("\"def\""));
    CHECK_EQ(ini.get_string("S", "fehlt", "longdefault", 5), std::string("long"));
    CHECK_EQ(ini.get_string("S", "fehlt"), std::string(""));
    CHECK_EQ(ini.get_string("fehlt", "q", "d"), std::string("d"));
}

TEST("data: Ini get_int wie GetPrivateProfileIntA") {
    const Ini ini = Ini::parse(
        "[S]\r\na=12abc\r\nb=-1\r\nc=+3\r\nd=  42  \r\ne=abc\r\nf=0x10\r\ng=4294967295\r\nh=3758161984\r\n"
        "i=99999999999\r\nj=\"7\"\r\nk=\r\nl=- 5\r\nm=010\r\nn=0b11\r\no=0o17\r\nq=-2147483648\r\nr=2147483648\r\n"
        "s=--5\r\nu=1e3\r\nv=0X1f\r\nw=0xg\r\nx=12 34\r\ny=-0x10\r\nz=\" 5\"\r\naa=0b102\r\nab=0o19\r\nac=00x5\r\n"
        "ad=\"\x01\x02-5\"\r\nae=\"\"\r\naf=0x\r\n"
        "z255=" +
        std::string(254, '0') + "7\r\nz256=" + std::string(255, '0') + "7\r\n");
    const std::pair<const char*, int32_t> cases[] = {
        {"a", 12},         {"b", -1}, {"c", 3},    {"d", 42},
        {"e", 0},          {"f", 16}, {"g", -1},   {"h", static_cast<int32_t>(0xE0010040u)},
        {"i", 1215752191}, {"j", 7},  {"k", -7},   {"l", 0},
        {"m", 10},         {"n", 3},  {"o", 15},   {"q", INT32_MIN},
        {"r", INT32_MIN},  {"s", 0},  {"u", 1},    {"v", 0},
        {"w", 0},          {"x", 12}, {"y", -16},  {"z", 5},
        {"aa", 2},         {"ab", 1}, {"ac", 0},   {"ad", -5},
        {"ae", -7},        {"af", 0}, {"z255", 7}, {"z256", 0},
        {"fehlt", -7},
    };
    for (const auto& [key, want] : cases) {
        const int32_t got = ini.get_int("S", key, -7);
        if (got != want) test::fail(__FILE__, __LINE__, std::string("get_int ") + key + ": " + std::to_string(got));
    }
}

TEST("data: Ini for_each_line wie ini_read_section 0x403820") {
    const Ini ini =
        Ini::parse("[T]\r\nline0=a\r\nline1=\r\nline2=c\r\nline4=e\r\nline5=" + std::string(1200, 'x') + "\r\n");
    std::vector<std::string> seen;
    auto collect = [&](int n, std::string_view v) {
        seen.push_back(std::to_string(n) + ":" + std::string(v.substr(0, 3)));
        return true;
    };
    // Ohne Grenze: Ende am ersten fehlenden Schlüssel (line3), leere Werte kommen an.
    ini.for_each_line("t", "line", collect);
    CHECK_EQ(join(seen), std::string("[0:a][1:][2:c]"));
    // Rückruf beendet.
    seen.clear();
    ini.for_each_line("T", "line", [&](int n, std::string_view v) {
        collect(n, v);
        return n < 1;
    });
    CHECK_EQ(join(seen), std::string("[0:a][1:]"));
    // ORIGINAL: mit Grenze zählen fehlende und leere Werte gemeinsam und gesamt (nicht in Folge); erst wenn der
    // Zähler die Grenze übersteigt, endet das Lesen. Grenze 2: line1 (leer) 1, line3 (fehlt) 2, line6 (fehlt) 3 ->
    // Ende.
    seen.clear();
    ini.for_each_line("T", "line", collect, 2);
    CHECK_EQ(join(seen), std::string("[0:a][1:][2:c][3:][4:e][5:xxx]"));
    // ORIGINAL: Werte über einen Puffer von 1000 Zeichen, also höchstens 999.
    size_t len5 = 0;
    ini.for_each_line(
        "T", "line",
        [&](int n, std::string_view v) {
            if (n == 5) len5 = v.size();
            return true;
        },
        10);
    CHECK_EQ(len5, size_t{999});
    // Fehlender Abschnitt: mit Grenze 10 kommen 10 leere Werte, dann Ende.
    int calls = 0;
    ini.for_each_line("fehlt", "line", [&](int, std::string_view) { return ++calls < 100; }, 10);
    CHECK_EQ(calls, 10);
}

TEST("data: Ini leer und nach dem Verschieben") {
    Ini a = Ini::parse("[S]\r\nk=1\r\n");
    const Ini b = std::move(a);
    CHECK_EQ(str(b.get("S", "k")), std::string("1"));
    CHECK(!a.get("S", "k"));  // NOLINT: verschobenes Objekt bleibt benutzbar
    CHECK(a.sections().empty());
    CHECK_EQ(a.get_int("S", "k", 9), 9);
    const Ini e;
    CHECK(!e.has_section("S"));
    CHECK(Ini::parse("").sections().empty());
}

namespace {

// INI-Dateien der Installation (dateien-formate.md 2.3): alle .b2d, locale/localedata.*, missions/*/missiontext.*,
// missions/*/interface.txt, sound/sounddef.txt, platoons/*.plt. Spielpfade mit '/'.
std::vector<std::string> installation_ini_files(const restta::files::FileSystem& fs) {
    std::vector<std::string> out;
    auto ends_with = [](const std::string& s, std::string_view suffix) {
        if (s.size() < suffix.size()) return false;
        return restta::files::iequals(std::string_view(s).substr(s.size() - suffix.size()), suffix);
    };
    auto starts_with = [](const std::string& s, std::string_view prefix) {
        return s.size() >= prefix.size() &&
               restta::files::iequals(std::string_view(s).substr(0, prefix.size()), prefix);
    };
    std::vector<std::string> dirs{""};
    while (!dirs.empty()) {
        const std::string dir = dirs.back();
        dirs.pop_back();
        for (const std::string& name : fs.list(dir)) {
            const std::string path = dir.empty() ? name : dir + "/" + name;
            if (fs.is_dir(path)) {
                dirs.push_back(path);
                continue;
            }
            bool take = ends_with(name, ".b2d");
            take = take || (restta::files::iequals(dir, "locale") && starts_with(name, "localedata."));
            take = take || (starts_with(dir, "missions/") && dir.find('/', 9) == std::string::npos &&
                            (starts_with(name, "missiontext.") || restta::files::iequals(name, "interface.txt")));
            take = take || (restta::files::iequals(dir, "sound") && restta::files::iequals(name, "sounddef.txt"));
            take = take || (restta::files::iequals(dir, "platoons") && ends_with(name, ".plt"));
            if (take) out.push_back(path);
        }
    }
    return out;
}

// Zähler je Dateiart und längster Wert der zeilenweise gelesenen Dateien.
struct IniFileStats {
    int b2d = 0, locale = 0, mtext = 0, iface = 0, sound = 0, plt = 0;
    size_t longest_read_section = 0;  // Werte, die über ini_read_section 0x403820 gelesen werden (Puffer 1000)
    std::string longest_path;
};

void track_longest_value(const Ini& ini, const std::string& p, IniFileStats& st) {
    for (auto s : ini.sections()) {
        for (auto k : ini.keys(s)) {
            const size_t n = ini.get(s, k)->size();
            if (n > st.longest_read_section) {
                st.longest_read_section = n;
                st.longest_path = p;
            }
        }
    }
}

void count_kind(const std::string& p, IniFileStats& st) {
    if (p.size() > 4 && restta::files::iequals(std::string_view(p).substr(p.size() - 4), ".b2d"))
        ++st.b2d;
    else if (p.find("localedata.") != std::string::npos)
        ++st.locale;
    else if (p.find("missiontext.") != std::string::npos)
        ++st.mtext;
    else if (p.find("interface.txt") != std::string::npos)
        ++st.iface;
    else if (p.find("sounddef") != std::string::npos)
        ++st.sound;
    else
        ++st.plt;
}

}  // namespace

TEST("data: Ini liest alle INI-Dateien der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const restta::files::FileSystem fs(dir);
    const auto paths = installation_ini_files(fs);
    IniFileStats st;
    for (const auto& p : paths) {
        const auto text = fs.read_text(p);
        REQUIRE(text);
        const Ini ini = Ini::parse(*text);
        CHECK(!ini.sections().empty());
        const bool by_lines = p.find("localedata.") != std::string::npos ||
                              p.find("missiontext.") != std::string::npos ||
                              p.find("interface.txt") != std::string::npos;
        if (by_lines) track_longest_value(ini, p, st);
        count_kind(p, st);
    }
    std::printf(
        "    %d .b2d, %d localedata, %d missiontext, %d interface.txt, %d sounddef.txt, %d .plt; "
        "längster Wert über ini_read_section: %zu Zeichen (%s)\n",
        st.b2d, st.locale, st.mtext, st.iface, st.sound, st.plt, st.longest_read_section, st.longest_path.c_str());
    CHECK_EQ(st.b2d, 14);
    CHECK(st.locale >= 4);  // eng, ger, spa, fre; die Testinstallation hat dazu localedata.eng.orig (Sicherung)
    for (const char* ext : {"eng", "ger", "spa", "fre"}) CHECK(fs.exists(std::string("locale/localedata.") + ext));
    // Befund: 49, nicht 50 (dateien-formate.md 5): missions/endgame hat nur missiontext.eng, kein interface.txt.
    CHECK_EQ(st.mtext, 49);
    CHECK_EQ(st.iface, 24);
    CHECK_EQ(st.sound, 1);
    CHECK(st.plt >= 2);
    // Die Kürzung auf 999 Zeichen (ORIGINAL in for_each_line) trifft keine Datei der Installation.
    CHECK(st.longest_read_section <= 999);

    // localedata.eng: line0 bis line1001 lückenlos (dateien-formate.md 2.4).
    const auto loc = fs.read_text("Locale/LocaleData.eng");
    REQUIRE(loc);
    const Ini l = Ini::parse(*loc);
    int last = -1;
    l.for_each_line("LocaleStrings", "line", [&](int n, std::string_view) {
        last = n;
        return true;
    });
    CHECK_EQ(last, 1001);
}

#ifdef _WIN32

namespace {

std::string native(std::string p) {
    for (char& c : p) {
        if (c == '/') c = '\\';
    }
    return p;
}

std::vector<char>& api_buffer() {
    static std::vector<char> b(1 << 20);
    return b;
}

// Eine Abfrage an GetPrivateProfileStringA: Abschnitt, Schlüssel, Vorgabe und Puffergröße.
struct ApiQuery {
    const char* section;
    const char* key;
    const char* def;
    size_t size;
};

std::string api_string(const std::string& file, const ApiQuery& q) {
    auto& b = api_buffer();
    const DWORD n =
        GetPrivateProfileStringA(q.section, q.key, q.def, b.data(), static_cast<DWORD>(q.size), file.c_str());
    return std::string(b.data(), n);
}

std::string listing(const std::vector<std::string_view>& names) {
    std::string r;
    for (auto n : names) {
        r.append(n.data(), n.size());
        r += '\0';
    }
    return r;
}

struct DiffStats {
    int files = 0, sections = 0, keys = 0, calls = 0, mismatches = 0;
};

// Steuerzeichen als \xNN, höchstens 80 Zeichen.
std::string printable(const std::string& s) {
    std::string r;
    for (const unsigned char c : s.substr(0, 80)) {
        char b[8];
        if (c < 32 || c >= 127) {
            std::snprintf(b, sizeof b, "\\x%02x", c);
            r += b;
        } else {
            r += static_cast<char>(c);
        }
    }
    return r;
}

// where: Datei und Abfrage ("datei: was").
void report(DiffStats& st, const std::string& where, const std::string& api, const std::string& mine) {
    if (++st.mismatches <= 30)
        test::fail(__FILE__, __LINE__, where + ": API '" + printable(api) + "' eigen '" + printable(mine) + "'");
}

std::string upper_ascii(std::string s) {
    for (char& c : s) c = (c >= 'a' && c <= 'z') ? static_cast<char>(c - 32) : c;
    return s;
}

// Vergleicht eine Datei mit der API und zählt in st.
class ApiComparer {
public:
    ApiComparer(const std::string& file, const Ini& ini, DiffStats& st)
        : file_(file), label_(file.substr(file.find_last_of('\\') + 1)), ini_(ini), st_(st) {}

    void check(const std::string& what, const std::string& api, const std::string& mine) {
        ++st_.calls;
        if (api != mine) report(st_, label_ + ": " + what, api, mine);
    }
    std::string api(const ApiQuery& q) const { return api_string(file_, q); }

    // Schlüsselliste und jeder Wert mit großem Puffer, mit 0x400 und 1000, dazu GetPrivateProfileIntA.
    void compare_keys(const std::string& sec) {
        check("Schlüssel [" + sec + "]", api({sec.c_str(), nullptr, "", api_buffer().size()}), listing(ini_.keys(sec)));
        for (const auto key_view : ini_.keys(sec)) {
            const std::string key(key_view);
            if (key.empty() || key.find('\0') != std::string::npos) continue;
            ++st_.keys;
            const std::string what = "[" + sec + "] " + key;
            check(what, api({sec.c_str(), key.c_str(), "DEF", 65536}), ini_.get_string(sec, key, "DEF", 65536));
            check(what + " (0x400)", api({sec.c_str(), key.c_str(), "DEF", 0x400}), ini_.get_string(sec, key, "DEF"));
            check(what + " (1000)", api({sec.c_str(), key.c_str(), "DEF", 1000}),
                  ini_.get_string(sec, key, "DEF", 1000));
            check(what + " (Int)",
                  std::to_string(
                      static_cast<int32_t>(GetPrivateProfileIntA(sec.c_str(), key.c_str(), -7, file_.c_str()))),
                  std::to_string(ini_.get_int(sec, key, -7)));
        }
    }

    // Abfragen in anderer Schreibung, mit Leerzeichen, fehlende Namen und Vorgaben.
    void compare_variants(const std::string& sec, const std::string& key) {
        const std::string upper_sec = upper_ascii(sec), upper_key = upper_ascii(key);
        const std::pair<std::string, std::string> variants[] = {
            {upper_sec, upper_key}, {"  " + sec + " ", " " + key + "  "},
            {"\t" + sec, key},      {sec, key + "\t"},
            {sec, "__fehlt__"},     {"__fehlt__", key},
        };
        for (const auto& [s, k] : variants)
            check("Abfrage [" + s + "] " + k, api({s.c_str(), k.c_str(), "DEF", 65536}),
                  ini_.get_string(s, k, "DEF", 65536));
        for (const char* def : {"def  ", "  d e f  ", "\"q\"", "def\t", "def\x01", ""}) {
            check(std::string("Vorgabe '") + def + "'", api({sec.c_str(), "__fehlt__", def, 65536}),
                  ini_.get_string(sec, "__fehlt__", def, 65536));
        }
        check("Vorgabe (5)", api({sec.c_str(), "__fehlt__", "longdefault", 5}),
              ini_.get_string(sec, "__fehlt__", "longdefault", 5));
    }

private:
    const std::string& file_;
    std::string label_;
    const Ini& ini_;
    DiffStats& st_;
};

bool is_duplicate(const std::vector<std::string>& seen, const std::string& sec) {
    bool dup = false;
    for (const auto& s : seen) dup = dup || restta::files::iequals(s, sec);
    return dup;
}

// Vergleicht eine Datei mit der API: Abschnittsliste, Schlüsselliste je Abschnitt, jeder Wert mit großem Puffer, mit
// 0x400 und 1000, GetPrivateProfileIntA, dazu Abfragen in anderer Schreibung, mit Leerzeichen und fehlende Namen.
void compare_with_api(const std::string& file, const Ini& ini, DiffStats& st) {
    ++st.files;
    ApiComparer cmp(file, ini, st);
    cmp.check("Abschnittsliste", cmp.api({nullptr, nullptr, "", api_buffer().size()}), listing(ini.sections()));
    std::vector<std::string> seen;
    for (const auto sec_view : ini.sections()) {
        const std::string sec(sec_view);
        if (sec.empty() || sec.find('\0') != std::string::npos) continue;  // leerer Name bringt die API zum Absturz
        if (is_duplicate(seen, sec)) continue;
        seen.push_back(sec);
        ++st.sections;
        cmp.compare_keys(sec);
        // Abfragen in anderer Form, nur am ersten Schlüssel (die Regeln hängen nicht am Inhalt).
        const auto keys = ini.keys(sec);
        const std::string key = keys.empty() ? std::string("x") : std::string(keys.front());
        if (key.empty() || key.find('\0') != std::string::npos) continue;
        cmp.compare_variants(sec, key);
    }
}

bool write_file(const std::string& path, const std::string& content) {
    std::ofstream f(path, std::ios::binary);
    if (!f) return false;
    f.write(content.data(), static_cast<std::streamsize>(content.size()));
    return true;
}

// Zeilenregeln: Kommentare, Anführungszeichen, Leerraum, kaputte Abschnittsköpfe.
std::string syntax_case() {
    return "; kommentar=x\r\n[Sec]\r\n  Key  =  value with  spaces  \r\nkey=second\r\nq1=\"quoted\"\r\nq2=\"a\" 1 "
           "\"b\"\r\n"
           "q3='single'\r\nq4=\"open\r\nq5=\"\r\nq6=\"\"\r\nq7= \" spaced \" "
           "\r\nq8='mixed\"\r\nq9='\"x\"'\r\nqa=\"a\"b\"\r\n"
           "qb=''\r\nnoeq\r\nnoeq=later\r\n;c=commented\r\n  ;d=commented2\r\n#h=hash\r\ne=\r\n=novalkey\r\n"
           "tab\t=\tv\t\r\nvt\x0b=\x0bv\x0b\r\nff\x0c=v\r\na b = c d \r\neq=a=b\r\na;b=1\r\n"
           "[ sp ]\r\nk=sp\r\n[sec]\r\nkey=dupsection\r\nonly2=x\r\n[br]oken\r\nk=broken\r\n[nobr\r\nk=nobr\r\n"
           "[x]y]\r\nk=xyy\r\n[]\r\nk=emptysec\r\n  [T]\r\nt=1\r\n[U] =x\r\nu=1\r\n;[V]\r\nv=1\r\n[W]junk=5\r\nw=1\r\n"
           "[ X Y ]\r\nxy=1\r\n[\tT1\t]\r\nk=1\r\n[\x01T2\x01]\r\nk=2\r\n";
}

// Zahlen für GetPrivateProfileIntA.
std::string int_case() {
    return "[S]\r\na=12abc\r\nb=-1\r\nc=+3\r\nd=  42  \r\ne=abc\r\nf=0x10\r\ng=4294967295\r\nh=3758161984\r\n"
           "i=99999999999\r\nj=\"7\"\r\nk=\r\nl=- 5\r\nm=010\r\nn=0b11\r\no=0o17\r\nq=-2147483648\r\nr=2147483648\r\n"
           "s=--5\r\nt=+-5\r\nu=1e3\r\nv=0X1f\r\nw=0xg\r\nx=12 34\r\ny=\t9\r\nz=-0x10\r\naa=\" 5\"\r\nab=0x\r\nac=-\r\n"
           "ad=0xFFFFFFFFF\r\nae=+0b101\r\naf=0b102\r\nag=0o19\r\nah=\"\x01\x02-5\"\r\nai=0x7fffffff\r\naj=\"\"\r\n"
           "ak=0B11\r\nal=-0\r\nam=00x5\r\nao='-0x1f'\r\nap=0xABCdef\r\naq=0b\r\nar=0o\r\n";
}

// Steuerzeichen vor, in und nach Schlüssel und Wert.
std::string control_char_case() {
    std::string t = "[S]\r\n";
    for (const int c0 : {0, 1, 2, 8, 9, 0x0b, 0x0c, 0x0e, 0x10, 0x1a, 0x1b, 0x1f, 0x20, 0x7f, 0x85, 0xa0, 0xff}) {
        char k[8];
        std::snprintf(k, sizeof k, "k%02x", c0);
        const char ch = static_cast<char>(c0);
        t += std::string(1, ch) + k + ch + '=' + ch + 'v' + ch + "\r\n";
    }
    return t;
}

// Lange Zahlen, Werte, Schlüssel und Abschnittsnamen.
std::string long_value_case() {
    std::string t = "[S]\r\n";
    for (const int len : {28, 29, 30, 254, 255, 256, 257, 1000, 1024, 5000})
        t += "z" + std::to_string(len) + "=" + std::string(static_cast<size_t>(len - 1), '0') + "7\r\n";
    for (const int len : {999, 1000, 1023, 1024, 1025, 4000, 40000}) {
        std::string v;
        for (int i = 0; i < len; ++i) v += static_cast<char>('a' + i % 26);
        t += "v" + std::to_string(len) + "=" + v + "\r\n";
        t += "w" + std::to_string(len) + "=\"" + v + "\"\r\n";
    }
    t += "after=ok\r\n" + std::string(300, 'k') + "=long\r\n[" + std::string(300, 's') + "]\r\nk=long\r\n";
    return t;
}

std::vector<std::string> synthetic_cases() {
    std::vector<std::string> c;
    c.push_back(syntax_case());
    c.push_back("[S]\na=1\rb=2\r\nc=3\n\rd=4\r\re=5\n");
    c.push_back("[S]\ra=1\rb=2\r");
    c.push_back("[S]\r\na=1\rb=2\r\nc=3");
    c.push_back(
        std::string("[S]\r\na=1\r\n[END]\r\n\x10\x00"
                    "4\x12\x00z=9\r\n",
                    27));
    c.push_back(std::string("[S]\r\na=x\x00y\r\nb=2\r\n", 17));
    c.push_back(
        "[S]\r\na=x\x1ay\r\nb=2\x1a\r\n\x1a"
        "c=3\r\n");
    c.push_back("a=before\r\n[S]\r\na=in\r\n");
    c.push_back("[S]\r\nlat=\xe4\xf6\xfc\x92\x81\x8d\x8f\x90\x9d\xff\r\n\xc4K=upper\r\n");
    c.push_back(int_case());
    c.push_back(control_char_case());
    c.push_back(long_value_case());
    c.push_back("\xef\xbb\xbf[S]\r\na=1\xc3\xa4\r\n");
    c.push_back(
        "\xef\xbb\xbf"
        "a=0\r\n[S]\r\na=1\r\n");
    c.push_back("");
    c.push_back("[S]");
    c.push_back("[S]\r\nk=\"\r\nl='\r\nm=\"'\r\nn= \"\" \r\no=\" \r\n");
    return c;
}

}  // namespace

TEST("data: Ini gegen GetPrivateProfileStringA (synthetische Fälle)") {
    const std::string dir = native(test::temp_dir("ini_api"));
    const auto cases = synthetic_cases();
    DiffStats st;
    for (size_t i = 0; i < cases.size(); ++i) {
        // Eine Datei je Fall: Windows hält die zuletzt gelesene INI-Datei zwischengespeichert.
        const std::string path = dir + "fall" + std::to_string(i) + ".ini";
        REQUIRE(write_file(path, cases[i]));
        compare_with_api(path, Ini::parse(cases[i]), st);
    }
    // ABWEICHUNG (gemessen): Werte über 65535 Zeichen liefert Windows nur mit der Länge mod 65536.
    {
        const std::string path = dir + "lang.ini";
        std::string v(70000, 'a');
        v.back() = 'z';
        REQUIRE(write_file(path, "[S]\r\nv=" + v + "\r\n"));
        const std::string api = api_string(path, {"S", "v", "DEF", 100000});
        CHECK_EQ(api.size(), size_t{70000 % 65536});
        CHECK_EQ(Ini::parse("[S]\r\nv=" + v + "\r\n").get_string("S", "v", "DEF", 100000), v);
    }
    std::printf("    %d Dateien, %d Abschnitte, %d Schlüssel, %d Vergleiche, %d Abweichungen\n", st.files, st.sections,
                st.keys, st.calls, st.mismatches);
    CHECK_EQ(st.mismatches, 0);
}

TEST("data: Ini gegen GetPrivateProfileStringA (Installation)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const restta::files::FileSystem fs(dir);
    DiffStats st;
    for (const auto& p : installation_ini_files(fs)) {
        const auto text = fs.read_text(p);
        const auto file = fs.find(p);
        REQUIRE(text && file);
        compare_with_api(native(*file), Ini::parse(*text), st);
    }
    std::printf("    %d Dateien, %d Abschnitte, %d Schlüssel, %d Vergleiche, %d Abweichungen\n", st.files, st.sections,
                st.keys, st.calls, st.mismatches);
    CHECK(st.files >= 93);
    CHECK_EQ(st.mismatches, 0);
}

#endif  // _WIN32

TEST("data: Ini line_of zählt Zeilen wie get findet") {
    // CR LF zählt einmal, CR und LF allein ebenso; Kommentare, Leerzeilen und Zeilen ohne '=' zählen mit.
    const Ini ini = Ini::parse("; Kopf\r\n[A]\r\nx=1\r\n\r\n  Y = 2\rz\n[b]\nx=3\n[a]\nw=4\n");
    CHECK_EQ(ini.line_of("A", "x"), 3);
    CHECK_EQ(ini.line_of("a", "y"), 5);    // ohne Groß-/Kleinschreibung, getrimmter Schlüssel
    CHECK_EQ(ini.line_of(" A ", "x"), 3);  // Abfrage um Leerzeichen gekürzt wie get
    CHECK_EQ(ini.line_of("B", "X"), 8);
    CHECK_EQ(ini.line_of("A", "z"), 0);  // Zeile ohne '=' ist kein Schlüssel
    CHECK_EQ(ini.line_of("A", "w"), 0);  // zweiter Abschnitt [a] bleibt unsichtbar wie bei get
    CHECK_EQ(ini.line_of("C", "x"), 0);
    CHECK_EQ(Ini{}.line_of("A", "x"), 0);
    // Gleiche Antwort wie get: wo get nullopt liefert, ist die Zeile 0, sonst größer 0.
    for (const char* key : {"x", "y", "z", "w", "q"})
        CHECK_EQ(ini.line_of("A", key) > 0, ini.get("A", key).has_value());
}
