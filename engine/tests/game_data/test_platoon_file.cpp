// Tests für game_data/platoon_file.h. Synthetische Spielstände mit erfundenen Namen und Typen; mit RESTTA_DATA
// zusätzlich der Rundlauf von inplay.plt und training.plt (nur zur Laufzeit gelesen) und der Abgleich der Konstanten
// mit der Exe. Unter Windows Differenztests gegen msvcrt.dll (printf "%f") und rpcrt4.dll (UuidFromStringA).
#include "test.h"

#include "core/files.h"
#include "core/random.h"
#include "exe_image.h"
#include "game_data/platoon_file.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <ctime>
#include <limits>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace restta;
using namespace restta::game_data;

namespace {

std::vector<uint8_t> bytes_of(std::string_view s) { return std::vector<uint8_t>(s.begin(), s.end()); }

// Text ohne die 4 Byte Prüfsumme.
std::string body_of(const std::vector<uint8_t>& file) { return std::string(file.begin(), file.end() - 4); }

// Text mit '\n' in CRLF umsetzen und gültige Prüfsumme anhängen.
std::vector<uint8_t> make_file(std::string_view text_lf) {
    std::vector<uint8_t> out;
    for (const char c : text_lf) {
        if (c == '\n') out.push_back('\r');
        out.push_back(static_cast<uint8_t>(c));
    }
    const uint32_t sum = platoon_checksum(out);
    for (int i = 0; i < 4; ++i) out.push_back(static_cast<uint8_t>(sum >> (8 * i)));
    return out;
}

// Rohtext (CRLF schon drin) mit gültiger Prüfsumme.
std::vector<uint8_t> with_checksum(const std::string& body) {
    std::vector<uint8_t> out = bytes_of(body);
    const uint32_t sum = platoon_checksum(out);
    for (int i = 0; i < 4; ++i) out.push_back(static_cast<uint8_t>(sum >> (8 * i)));
    return out;
}

std::string replace_once(std::string s, std::string_view from, std::string_view to) {
    const size_t at = s.find(from);
    REQUIRE(at != std::string::npos);
    s.replace(at, from.size(), to);
    return s;
}

SavedUnit make_unit(const std::string& name, float base) {
    SavedUnit u;
    u.name = name;
    u.flags = 0x10;
    for (size_t i = 0; i < u.values.size(); ++i) u.values[i] = base + 0.25f * static_cast<float>(i);
    u.ints_a = {1, 0, 6000, -3, 42};
    u.type_names = {"TYP_SOLDAT", "NULL", "NULL", "TYP_GEWEHR", "NULL", "NULL", "NULL"};
    u.ints_b = {0, 1, 2, 3, 4, 5, 6, 7};
    return u;
}

PlatoonFile sample() {
    PlatoonFile p;
    p.created = "Mon Nov 30 15:55:49 2026\n";
    p.save_name = "Probestand";
    p.lieutenant = "Anna Probe";
    p.platoon_name = "Testzug";
    p.profile = 2;
    p.insignia = 9;
    p.current_level = "T1M1";
    p.upgrade_points = 5;
    p.units[0] = make_unit("Bert Muster", 19.5f);
    p.units[7] = make_unit("Carla Beispiel", 50.25f);
    p.units[56] = make_unit("Dora Letzte", 0.5f);
    p.upgrades = {"TYP_GEWEHR", "TYP_PANZER"};
    return p;
}

std::string code_of(const Result<PlatoonFile>& r) { return std::string(platoon_error_code(r.error())); }

bool has_code(const Diagnostics& d, std::string_view code) {
    for (const auto& x : d) {
        if (x.code == code) return true;
    }
    return false;
}

// Attrappe des Typkatalogs (erfundene Namen).
class FakeTypes : public UnitTypeLookup {
public:
    std::optional<int> index_of(std::string_view name) const override {
        static const std::map<std::string, int, std::less<>> kTypes = {
            {"TYP_SOLDAT", 0}, {"TYP_GEWEHR", 1}, {"TYP_PANZER", 2}};
        const auto it = kTypes.find(name);
        if (it == kTypes.end()) return std::nullopt;
        return it->second;
    }
    std::string_view name_of(int) const override { return {}; }
};

}  // namespace

TEST("game_data: plt Prüfsumme von Hand") {
    const std::vector<uint8_t> b = {1, 2, 255, 0x80};
    CHECK_EQ(platoon_checksum(b), 1u + 2u + 255u + 128u);  // ohne Vorzeichen addiert (0x403450)
    std::vector<uint8_t> f = {10, 20, 30, 60, 0, 0, 0};
    CHECK(platoon_checksum_ok(f));   // 10 + 20 + 30 = 60 als 4 Byte little endian
    f[4] = 1;
    CHECK(!platoon_checksum_ok(f));
    CHECK(platoon_checksum_ok(std::vector<uint8_t>{0, 0, 0, 0}));  // leerer Text, Summe 0
    CHECK(!platoon_checksum_ok(std::vector<uint8_t>{0, 0, 0}));     // unter 4 Byte (ABWEICHUNG)
    std::vector<uint8_t> big(0x1000000 / 255 + 10, 0xff);           // Summe über 2^24, bleibt genau
    CHECK_EQ(platoon_checksum(big), static_cast<uint32_t>(big.size() * 255u));
}

TEST("game_data: plt UUID-Text") {
    CHECK_EQ(format_uuid(kPlatoonGuid), std::string("b7d192be-d3ee-4126-a5f1-5e0045ff9897"));
    const auto a = parse_uuid("b7d192be-d3ee-4126-a5f1-5e0045ff9897");
    REQUIRE(a.has_value());
    CHECK(*a == kPlatoonGuid);
    const auto b = parse_uuid("B7D192BE-D3EE-4126-A5F1-5E0045FF9897");
    REQUIRE(b.has_value());
    CHECK(*b == kPlatoonGuid);
    CHECK(!parse_uuid("{b7d192be-d3ee-4126-a5f1-5e0045ff9897}"));
    CHECK(!parse_uuid("b7d192be-d3ee-4126-a5f1-5e0045ff989"));
    CHECK(!parse_uuid("b7d192be-d3ee-4126-a5f1-5e0045ff98977"));
    CHECK(!parse_uuid("b7d192bed-3ee-4126-a5f1-5e0045ff9897"));
    CHECK(!parse_uuid("g7d192be-d3ee-4126-a5f1-5e0045ff9897"));
    CHECK(!parse_uuid(""));
}

TEST("game_data: plt %f wie die MSVC-CRT") {
    CHECK_EQ(format_crt_f6(0.0f), std::string("0.000000"));
    CHECK_EQ(format_crt_f6(-0.0f), std::string("-0.000000"));
    CHECK_EQ(format_crt_f6(19.6f), std::string("19.600000"));
    CHECK_EQ(format_crt_f6(std::nextafter(19.6f, 0.0f)), std::string("19.599998"));
    CHECK_EQ(format_crt_f6(110.8f), std::string("110.800003"));
    CHECK_EQ(format_crt_f6(-2.5f), std::string("-2.500000"));
    CHECK_EQ(format_crt_f6(0.0078125f), std::string("0.007813"));    // 2^-7, Gleichstand: aufwärts
    CHECK_EQ(format_crt_f6(-0.0078125f), std::string("-0.007813"));  // vom Betrag her aufwärts
    CHECK_EQ(format_crt_f6(9.9999999e-8f), std::string("0.000000"));
    CHECK_EQ(format_crt_f6(-1e-9f), std::string("-0.000000"));
    CHECK_EQ(format_crt_f6(9.9999996e-7f), std::string("0.000001"));
    CHECK_EQ(format_crt_f6(999999.94f), std::string("999999.937500"));
    CHECK_EQ(format_crt_f6(16777216.0f), std::string("16777216.000000"));
    // Über 17 gültige Stellen: Nullen statt der genauen Ziffern (1e20f = 100000002004087734272).
    CHECK_EQ(format_crt_f6(1e20f), std::string("100000002004087730000.000000"));
    CHECK_EQ(format_crt_f6(std::numeric_limits<float>::quiet_NaN()), std::string("0.000000"));
    CHECK_EQ(format_crt_f6(std::numeric_limits<float>::infinity()), std::string("0.000000"));
    // Kleinste Zahl ohne Vorzeichenprobleme.
    CHECK_EQ(format_crt_f6(std::numeric_limits<float>::denorm_min()), std::string("0.000000"));
}

TEST("game_data: plt Pfade der Spielstände") {
    CHECK_EQ(platoon_path(0), std::string_view("platoons/sg0.plt"));
    CHECK_EQ(platoon_path(10), std::string_view("platoons/sg10.plt"));
    CHECK_EQ(platoon_path(kSlotInPlay), std::string_view("platoons/inplay.plt"));
    CHECK_EQ(platoon_path(kSlotTraining), std::string_view("platoons/training.plt"));
    CHECK(platoon_path(11).empty());
    CHECK(platoon_path(-3).empty());
}

TEST("game_data: plt ctime-Text") {
    std::tm t{};
    t.tm_year = 126;
    t.tm_mon = 10;
    t.tm_mday = 30;
    t.tm_hour = 15;
    t.tm_min = 55;
    t.tm_sec = 49;
    t.tm_wday = 1;
    CHECK_EQ(ctime_text(t), std::string("Mon Nov 30 15:55:49 2026\n"));
    t.tm_mday = 2;
    t.tm_hour = 7;
    t.tm_min = 5;
    t.tm_sec = 0;
    t.tm_wday = 0;
    CHECK_EQ(ctime_text(t), std::string("Sun Nov 02 07:05:00 2026\n"));
}

TEST("game_data: plt schreiben und lesen rund") {
    const PlatoonFile p = sample();
    Diagnostics d;
    const std::vector<uint8_t> file = write_platoon(p, p.created, &d);
    CHECK(d.empty());
    CHECK(platoon_checksum_ok(file));
    const std::string body = body_of(file);
    // Jedes Zeilenende ist "\r\n", kein einzelnes '\n'.
    for (size_t i = 0; i < body.size(); ++i) {
        if (body[i] == '\n') CHECK(i > 0 && body[i - 1] == '\r');
    }
    CHECK(body.rfind("[END]\r\n") == body.size() - 7);
    // ctime-Text samt '\n' im Wert: die Zeile danach besteht nur aus '"' (dateien-formate.md 2.7).
    CHECK(body.find("l2=\"// Auto-Generated on Mon Nov 30 15:55:49 2026\r\n\"\r\n") != std::string::npos);
    CHECK(body.find("guid=b7d192be-d3ee-4126-a5f1-5e0045ff9897\r\n") != std::string::npos);
    CHECK(body.find("Unit1=\r\n") != std::string::npos);
    CHECK(body.find("Unit0=\"Bert Muster\" 16 19.500000 19.750000 20.000000 ") != std::string::npos);
    CHECK(body.find("unit1=TYP_PANZER\r\n") != std::string::npos);

    Diagnostics d2;
    const auto r = parse_platoon(file, &d2);
    REQUIRE(r.ok());
    CHECK(d2.empty());
    CHECK(*r == p);
    CHECK(write_platoon(*r, r->created) == file);

    // Gleichstand beim Schreiben: 2^-7 wird 0.007813 (die CRT rundet bei '5' aufwärts).
    PlatoonFile q = p;
    q.units[56]->values[0] = 0.0078125f;
    CHECK(body_of(write_platoon(q, q.created)).find("Unit56=\"Dora Letzte\" 16 0.007813 ") != std::string::npos);
}

TEST("game_data: plt Lesen ohne Schreiber") {
    // Von Hand: Großbuchstaben in der GUID, Schlüssel in anderer Schreibung, Einheit mit Flag als Bitmuster.
    const std::string text =
        "[Info]\n"
        "Name=\"Handarbeit\"\n"
        "[GUID]\n"
        "GUID=B7D192BE-D3EE-4126-A5F1-5E0045FF9897\n"
        "[platoon]\n"
        "ltname=\"Anna Probe\"\n"
        "PlatoonName=\"Testzug\"\n"
        "Profile=3\n"
        "Insignia=0\n"
        "CurrentLevel=\"T1M2\"\n"
        "UP=12\n"
        "Unit0=\"Bert Muster\" -1 1.5 2 3 4 5 6 7 1 2 3 4 5 TYP_SOLDAT NULL NULL TYP_GEWEHR NULL NULL NULL 8 7 6 5 4 3 2 1\n"
        "Unit1=\"\"\n"
        "[UPGRADES]\n"
        "unit0=TYP_GEWEHR\n"
        "unit1=TYP_PANZER\n"
        "unit3=TYP_SOLDAT\n"
        "[END]\n";
    Diagnostics d;
    const auto r = parse_platoon(make_file(text), &d);
    REQUIRE(r.ok());
    CHECK(d.empty());
    CHECK(r->created.empty());
    CHECK_EQ(r->save_name, std::string("Handarbeit"));
    CHECK_EQ(r->lieutenant, std::string("Anna Probe"));
    CHECK_EQ(r->profile, 3);
    CHECK_EQ(r->upgrade_points, 12);
    REQUIRE(r->units[0].has_value());
    const SavedUnit& u = *r->units[0];
    CHECK_EQ(u.name, std::string("Bert Muster"));
    CHECK_EQ(u.flags, 0xffffffffu);
    CHECK_EQ(u.values[0], 1.5f);
    CHECK_EQ(u.values[6], 7.0f);
    CHECK_EQ(u.ints_a[4], 5);
    CHECK_EQ(u.type_names[0], std::string("TYP_SOLDAT"));
    CHECK_EQ(u.type_names[1], std::string("NULL"));
    CHECK_EQ(u.ints_b[0], 8);
    CHECK_EQ(u.ints_b[7], 1);
    CHECK(!r->units[1].has_value());   // "" ist wie leer
    CHECK(!r->units[2].has_value());   // fehlt ganz
    REQUIRE(r->upgrades.size() == 2);  // Lücke bei unit2 beendet die Liste
    CHECK_EQ(r->upgrades[1], std::string("TYP_PANZER"));
}

TEST("game_data: plt Fehler plt.checksum") {
    std::vector<uint8_t> f = write_platoon(sample(), "Mon Nov 30 15:55:49 2026\n");
    f[10] ^= 1;
    auto r = parse_platoon(f);
    REQUIRE(!r.ok());
    CHECK_EQ(code_of(r), std::string(kPltChecksum));
    auto s = parse_platoon(std::vector<uint8_t>{1, 2});
    REQUIRE(!s.ok());
    CHECK_EQ(code_of(s), std::string(kPltChecksum));
}

TEST("game_data: plt Fehler plt.no_guid") {
    const std::string body = body_of(write_platoon(sample(), "x\n"));
    for (const char* repl : {"guid=\r\n", "gu_id=b7d192be-d3ee-4126-a5f1-5e0045ff9897\r\n"}) {
        auto r = parse_platoon(with_checksum(replace_once(body, "guid=b7d192be-d3ee-4126-a5f1-5e0045ff9897\r\n", repl)));
        REQUIRE(!r.ok());
        CHECK_EQ(code_of(r), std::string(kPltNoGuid));
    }
}

TEST("game_data: plt Fehler plt.bad_guid") {
    const std::string body = body_of(write_platoon(sample(), "x\n"));
    auto r = parse_platoon(with_checksum(replace_once(body, "guid=b7d192be", "guid={7d192be")));
    REQUIRE(!r.ok());
    CHECK_EQ(code_of(r), std::string(kPltBadGuid));
}

TEST("game_data: plt Fehler plt.old_format") {
    const std::string body = body_of(write_platoon(sample(), "x\n"));
    auto r = parse_platoon(with_checksum(replace_once(body, "guid=b7d192be", "guid=b7d192bf")));
    REQUIRE(!r.ok());
    CHECK_EQ(code_of(r), std::string(kPltOldFormat));
}

TEST("game_data: plt Fehler plt.field") {
    const std::string body = body_of(write_platoon(sample(), "x\n"));
    const std::pair<const char*, const char*> cases[] = {
        {"Name=\"Probestand\"", "Name=\"\""},
        {"LtName=\"Anna Probe\"", "LtNam=\"Anna Probe\""},
        {"PlatoonName=\"Testzug\"", "PlatoonName="},
        {"Profile=2", "Profil=2"},
        {"Insignia=9", "Insignia="},
        {"CurrentLevel=\"T1M1\"", "CurrentLevel=\"\""},
        {"UP=5", "XP=5"},
    };
    for (const auto& [from, to] : cases) {
        auto r = parse_platoon(with_checksum(replace_once(body, from, to)));
        REQUIRE(!r.ok());
        CHECK_EQ(code_of(r), std::string(kPltField));
    }
}

TEST("game_data: plt -1 in Zahlenfeld") {
    // ORIGINAL: GetPrivateProfileIntA mit Vorgabe -1; ein gespeichertes -1 ist vom fehlenden Feld nicht zu trennen.
    const std::string body = body_of(write_platoon(sample(), "x\n"));
    auto r = parse_platoon(with_checksum(replace_once(body, "UP=5", "UP=-1")));
    REQUIRE(!r.ok());
    CHECK_EQ(code_of(r), std::string(kPltField));
    auto ok = parse_platoon(with_checksum(replace_once(body, "UP=5", "UP=-2")));
    REQUIRE(ok.ok());
    CHECK_EQ(ok->upgrade_points, -2);
}

TEST("game_data: plt Fehler plt.unit") {
    const std::string body = body_of(write_platoon(sample(), "x\n"));
    // 28 Felder: letzte Zahl fehlt.
    const size_t at = body.find("Unit7=");
    REQUIRE(at != std::string::npos);
    const size_t end = body.find("\r\n", at);
    std::string b28 = body;
    b28.erase(b28.rfind(' ', end), end - b28.rfind(' ', end));
    auto r = parse_platoon(with_checksum(b28));
    REQUIRE(!r.ok());
    CHECK_EQ(code_of(r), std::string(kPltUnit));
    CHECK(r.error().find("Unit7") != std::string::npos);
    // Buchstaben statt Zahl im dritten Feld.
    auto s = parse_platoon(with_checksum(replace_once(body, "Unit0=\"Bert Muster\" 16 19.500000",
                                                      "Unit0=\"Bert Muster\" 16 abc")));
    REQUIRE(!s.ok());
    CHECK_EQ(code_of(s), std::string(kPltUnit));
    // Ohne Anführungszeichen: "%[^\"]" scheitert schon am ersten Zeichen.
    auto t = parse_platoon(with_checksum(replace_once(body, "Unit0=\"Bert Muster\"", "Unit0=Bert")));
    REQUIRE(!t.ok());
    CHECK_EQ(code_of(t), std::string(kPltUnit));
}

TEST("game_data: plt Fehler plt.upgrade") {
    PlatoonFile p = sample();
    const FakeTypes types;
    Diagnostics d;
    CHECK(check_platoon_types(p, types, &d).ok());
    CHECK(d.empty());
    p.upgrades.push_back("TYP_UNBEKANNT");
    const Status s = check_platoon_types(p, types);
    REQUIRE(!s.ok());
    CHECK_EQ(std::string(platoon_error_code(s.error())), std::string(kPltUpgrade));
}

TEST("game_data: plt Fehler plt.missing") {
    const std::string dir = test::temp_dir("plt_missing");
    const files::FileSystem fs(dir);
    auto r = load_platoon(fs, 3);
    REQUIRE(!r.ok());
    CHECK_EQ(code_of(r), std::string(kPltMissing));
    auto s = load_platoon(fs, 99);
    REQUIRE(!s.ok());
    CHECK_EQ(code_of(s), std::string(kPltMissing));
}

TEST("game_data: plt Typprüfung meldet Grundtypen") {
    PlatoonFile p = sample();
    p.units[7]->type_names[0] = "NULL";
    p.units[56]->type_names = {"NULL", "TYP_X", "NULL", "NULL", "NULL", "NULL", "NULL"};
    const FakeTypes types;
    Diagnostics d;
    CHECK(check_platoon_types(p, types, &d).ok());   // Original: Meldung, kein Abbruch
    int no_types = 0, no_base = 0;
    for (const auto& x : d) {
        if (x.code == kPltDiagNoTypes) ++no_types;
        if (x.code == kPltDiagNoBase) ++no_base;
    }
    CHECK_EQ(no_types, 2);
    CHECK_EQ(no_base, 2);
}

TEST("game_data: plt Diagnostics beim Lesen") {
    const std::string body = body_of(write_platoon(sample(), "x\n"));
    {
        Diagnostics d;
        auto r = parse_platoon(with_checksum(replace_once(body, "Name=\"Probestand\"\r\n", "")), &d);
        REQUIRE(r.ok());
        CHECK_EQ(r->save_name, std::string("UnNamed"));
        CHECK(has_code(d, kPltDiagName));
    }
    {
        Diagnostics d;
        auto r = parse_platoon(with_checksum(replace_once(body, "Unit1=\r\n", "Unit1=\"Eva\" 0 1 2 3 4 5 6 7 1 2 3 4 5 "
                                                                              "A B C D E F G 1 2 3 4 5 6 7 8 Rest\r\n")),
                               &d);
        REQUIRE(r.ok());
        CHECK(r->units[1].has_value());
        CHECK(has_code(d, kPltDiagUnitRest));
    }
    {
        std::string ups;
        for (int k = 0; k <= kPlatoonMaxUpgrades; ++k) ups += "unit" + std::to_string(k) + "=TYP_GEWEHR\r\n";
        const size_t a = body.find("[UPGRADES]\r\n") + 12;
        const size_t e = body.find("[END]");
        std::string b = body;
        b.replace(a, e - a, ups);
        Diagnostics d;
        auto r = parse_platoon(with_checksum(b), &d);
        REQUIRE(r.ok());
        CHECK_EQ(r->upgrades.size(), static_cast<size_t>(kPlatoonMaxUpgrades));
        CHECK(has_code(d, kPltDiagUpgrades));
    }
    {
        // Namen bis 63 Zeichen (Puffer 0x40 in fn_4af440), Einheitenzeile bis 1023.
        const std::string long_name(80, 'L');
        auto r = parse_platoon(with_checksum(replace_once(body, "Probestand", long_name)));
        REQUIRE(r.ok());
        CHECK_EQ(r->save_name, std::string(63, 'L'));
    }
}

TEST("game_data: plt Schreiber ersetzt leere Namen") {
    PlatoonFile p = sample();
    p.save_name.clear();
    p.lieutenant.clear();
    p.platoon_name.clear();
    p.units[0]->name.clear();
    p.units[7]->type_names[2].clear();
    p.units[7]->values[3] = std::numeric_limits<float>::quiet_NaN();
    Diagnostics d;
    const std::vector<uint8_t> f = write_platoon(p, "x\n", &d);
    int empty_names = 0;
    for (const auto& x : d) {
        if (x.code == kPltDiagEmptyName) ++empty_names;
    }
    CHECK_EQ(empty_names, 3);
    CHECK(has_code(d, kPltDiagNotFinite));
    const auto r = parse_platoon(f);
    REQUIRE(r.ok());
    CHECK_EQ(r->save_name, std::string("NoName"));
    CHECK_EQ(r->lieutenant, std::string("LtName"));
    CHECK_EQ(r->platoon_name, std::string("PlatName"));
    CHECK(!r->units[0].has_value());   // leerer Name: "Unit0="
    REQUIRE(r->units[7].has_value());
    CHECK_EQ(r->units[7]->type_names[2], std::string("NULL"));
    CHECK_EQ(r->units[7]->values[3], 0.0f);
}

TEST("game_data: plt Zahlen laufen über Text rund") {
    // Geschriebener Text wird gelesen und wieder gleich geschrieben (auch wo der float selbst nicht rund läuft).
    MsvcRand rnd(7);
    PlatoonFile p = sample();
    for (int n = 0; n < 2000; ++n) {
        SavedUnit& u = *p.units[7];
        for (float& f : u.values) {
            const uint32_t bits = static_cast<uint32_t>(rnd.next()) << 17 ^ static_cast<uint32_t>(rnd.next()) << 2 ^
                                  static_cast<uint32_t>(rnd.next() & 3);
            std::memcpy(&f, &bits, 4);
            if (!std::isfinite(f) || std::fabs(f) > 1e9f) f = static_cast<float>(rnd.next()) / 7.0f;
        }
        u.flags = static_cast<uint32_t>(rnd.next()) << 17 | static_cast<uint32_t>(rnd.next());
        u.ints_a[0] = -rnd.next();
        const std::vector<uint8_t> f1 = write_platoon(p, "x\n");
        const auto r = parse_platoon(f1);
        REQUIRE(r.ok());
        CHECK_EQ(r->units[7]->flags, u.flags);
        CHECK_EQ(r->units[7]->ints_a[0], u.ints_a[0]);
        const std::vector<uint8_t> f2 = write_platoon(*r, "x\n");
        if (f2 != f1) {
            CHECK(f2 == f1);
            break;
        }
    }
}

TEST("game_data: plt speichern und laden über die Dateischicht") {
    const std::string dir = test::temp_dir("plt_save");
    files::FileSystem fs(dir);
    const PlatoonFile p = sample();
    REQUIRE(save_platoon(fs, 4, p, p.created).ok());
    REQUIRE(save_platoon(fs, kSlotTraining, p, p.created).ok());
    CHECK(fs.exists("platoons/sg4.plt"));
    const auto r = load_platoon(fs, 4);
    REQUIRE(r.ok());
    CHECK(*r == p);
    const auto t = load_platoon(fs, kSlotTraining);
    REQUIRE(t.ok());
    CHECK(*t == p);
    CHECK(!save_platoon(fs, 11, p, p.created).ok());
}

TEST("game_data: plt inplay und training laufen byte-gleich rund") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA nicht gesetzt");
    const files::FileSystem fs(dir);
    int checked = 0;
    for (const int slot : {kSlotInPlay, kSlotTraining}) {
        const auto bytes = fs.read_all(platoon_path(slot));
        if (!bytes) continue;
        Diagnostics d;
        const auto r = parse_platoon(*bytes, &d);
        REQUIRE(r.ok());
        CHECK(d.empty());
        CHECK(!r->created.empty());
        CHECK(!r->lieutenant.empty());
        CHECK(!r->platoon_name.empty());
        const std::vector<uint8_t> again = write_platoon(*r, r->created);
        CHECK_EQ(again.size(), bytes->size());
        CHECK(again == *bytes);
        // Auch über die Dateischicht im Temp-Ordner geschrieben und wieder gelesen.
        files::FileSystem out(test::temp_dir("plt_roundtrip"));
        REQUIRE(save_platoon(out, slot, *r, r->created).ok());
        const auto back = out.read_all(platoon_path(slot));
        REQUIRE(back.has_value());
        CHECK(*back == *bytes);
        ++checked;
    }
    // Prüfsumme gegen die in der Datei gespeicherte (dateien-formate.md 2.7). Keine festen Werte: Das Spiel schreibt
    // beide Dateien bei jedem Lauf neu.
    for (const char* path : {"platoons/inplay.plt", "platoons/training.plt"}) {
        const auto b = fs.read_all(path);
        if (!b || b->size() < 4) continue;
        uint32_t stored = 0;
        std::memcpy(&stored, b->data() + b->size() - 4, 4);
        CHECK_EQ(platoon_checksum({b->data(), b->size() - 4}), stored);
    }
    CHECK_EQ(checked, 2);
}

TEST("game_data: plt Konstanten gleich der Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA nicht gesetzt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    const auto guid = exe.bytes(0x55c830, 16);
    REQUIRE(guid.size() == 16);
    CHECK(std::memcmp(guid.data(), kPlatoonGuid.data(), 16) == 0);
    CHECK_EQ(exe.cstring(0x56da1c), std::string(kNoTypeName));
    // Pfadtabelle 0x58b66c: 11 Zeiger auf sg0 bis sg10; inplay und training.
    for (int i = 0; i < kSaveSlotCount; ++i) {
        CHECK_EQ(exe.cstring(exe.u32(0x58b66c + 4u * static_cast<uint32_t>(i))), std::string(platoon_path(i)));
    }
    CHECK_EQ(exe.cstring(0x58b8ec), std::string(platoon_path(kSlotInPlay)));
    CHECK_EQ(exe.cstring(0x58cab0), std::string(platoon_path(kSlotTraining)));
    // Der Schreiber gibt Zeile für Zeile die Formatstrings aus fn_4afa00 wieder (mit eingesetzten Werten).
    const std::string body = body_of(write_platoon(sample(), "ZEIT\n"));
    auto line = [&](uint32_t va) {
        std::string s = exe.cstring(va);
        std::string out;
        for (const char c : s) {
            if (c == '\n') out += '\r';
            out += c;
        }
        return out;
    };
    for (const uint32_t va : {0x56dbd0u, 0x56db6cu, 0x56db44u, 0x56dac0u, 0x56daacu, 0x56da94u, 0x56d95cu, 0x56d948u}) {
        CHECK(body.find(line(va)) != std::string::npos);
    }
    CHECK(body.find(replace_once(line(0x56db24), "%s", "ZEIT\r\n")) != std::string::npos);
    CHECK(body.find(replace_once(line(0x56daa0), "%s", format_uuid(kPlatoonGuid))) != std::string::npos);
    CHECK(body.find(replace_once(line(0x56da38), "%d", "5")) != std::string::npos);
    CHECK(body.find(replace_once(line(0x56d968), "%d", "1")) != std::string::npos);
}

#ifdef _WIN32

namespace {

using SprintfFn = int(__cdecl*)(char*, const char*, ...);
using UuidFromStringFn = long(__stdcall*)(unsigned char*, void*);

SprintfFn msvcrt_sprintf() {
    static const SprintfFn fn = [] {
        HMODULE h = LoadLibraryA("msvcrt.dll");
        return h ? reinterpret_cast<SprintfFn>(reinterpret_cast<void*>(GetProcAddress(h, "sprintf"))) : nullptr;
    }();
    return fn;
}

UuidFromStringFn rpc_uuid_from_string() {
    static const UuidFromStringFn fn = [] {
        HMODULE h = LoadLibraryA("rpcrt4.dll");
        return h ? reinterpret_cast<UuidFromStringFn>(reinterpret_cast<void*>(GetProcAddress(h, "UuidFromStringA")))
                 : nullptr;
    }();
    return fn;
}

std::string crt_f(float v) {
    char buf[128];
    msvcrt_sprintf()(buf, "%f", static_cast<double>(v));
    return buf;
}

}  // namespace

TEST("game_data: plt %f gegen sprintf (msvcrt.dll)") {
    if (!msvcrt_sprintf()) SKIP("msvcrt.dll ohne sprintf");
    int checked = 0;
    auto check = [&](float v) {
        if (!std::isfinite(v)) return;
        const std::string a = format_crt_f6(v);
        const std::string b = crt_f(v);
        if (a != b) CHECK_EQ(a, b);
        ++checked;
    };
    // Gleichstände: k / 2^n mit n bis 7 liegen genau auf einer halben Millionstel-Stelle oder darüber.
    for (int n = 1; n <= 24; ++n) {
        for (int k = -300; k <= 300; ++k) check(std::ldexp(static_cast<float>(k), -n));
    }
    check(-0.0f);
    // Große Werte (mehr als 17 Stellen), kleine Werte, Denormale.
    for (int e = -149; e <= 127; ++e) {
        for (const float m : {1.0f, 1.5f, 1.9999999f, 1.1234567f}) check(std::ldexp(m, e));
    }
    // Zufällige Bitmuster über alle Exponenten.
    MsvcRand rnd(1234);
    for (int i = 0; i < 300000; ++i) {
        const uint32_t bits = static_cast<uint32_t>(rnd.next()) << 17 ^ static_cast<uint32_t>(rnd.next()) << 2 ^
                              static_cast<uint32_t>(rnd.next() & 3);
        float v = 0;
        std::memcpy(&v, &bits, 4);
        check(v);
    }
    // Werte wie in Spielständen: Hundertstel und Zehntel mal 0.97 usw.
    for (int i = 0; i < 200000; ++i) check(static_cast<float>(i) * 0.01f * 0.97f);
    CHECK(checked > 400000);
}

TEST("game_data: plt ctime-Text gegen asctime (msvcrt.dll)") {
    using AsctimeFn = char*(__cdecl*)(const std::tm*);
    HMODULE h = LoadLibraryA("msvcrt.dll");
    const auto fn = h ? reinterpret_cast<AsctimeFn>(reinterpret_cast<void*>(GetProcAddress(h, "asctime"))) : nullptr;
    if (!fn) SKIP("msvcrt.dll ohne asctime");
    MsvcRand rnd(99);
    for (int i = 0; i < 2000; ++i) {
        std::tm t{};
        t.tm_year = 70 + rnd.next() % 60;
        t.tm_mon = rnd.next() % 12;
        t.tm_mday = 1 + rnd.next() % 28;
        t.tm_hour = rnd.next() % 24;
        t.tm_min = rnd.next() % 60;
        t.tm_sec = rnd.next() % 60;
        t.tm_wday = rnd.next() % 7;
        const char* s = fn(&t);
        REQUIRE(s != nullptr);
        if (ctime_text(t) != s) {
            CHECK_EQ(ctime_text(t), std::string(s));
            break;
        }
    }
}

TEST("game_data: plt UUID gegen UuidFromStringA (rpcrt4.dll)") {
    const UuidFromStringFn fn = rpc_uuid_from_string();
    if (!fn) SKIP("rpcrt4.dll ohne UuidFromStringA");
    const char* cases[] = {
        "b7d192be-d3ee-4126-a5f1-5e0045ff9897",   "B7D192BE-D3EE-4126-A5F1-5E0045FF9897",
        "{b7d192be-d3ee-4126-a5f1-5e0045ff9897}", "b7d192be-d3ee-4126-a5f1-5e0045ff989",
        "b7d192be-d3ee-4126-a5f1-5e0045ff98977",  "b7d192bed3ee-4126-a5f1-5e0045ff9897",
        "b7d192be-d3ee-4126-a5f1-5e0045ff989g",   " b7d192be-d3ee-4126-a5f1-5e0045ff9897",
        "b7d192be-d3ee-4126-a5f1-5e0045ff9897 ",  "00000000-0000-0000-0000-000000000000",
        "b7d192be_d3ee-4126-a5f1-5e0045ff9897",   "+7d192be-d3ee-4126-a5f1-5e0045ff9897",
    };
    for (const char* c : cases) {
        uint8_t raw[16] = {};
        std::string copy = c;
        const bool api_ok = fn(reinterpret_cast<unsigned char*>(copy.data()), raw) == 0;
        const auto mine = parse_uuid(c);
        if (api_ok != mine.has_value()) {
            CHECK_EQ(std::string(c) + (api_ok ? " gültig" : " ungültig"), std::string(c) + " anders");
            continue;
        }
        if (mine) CHECK(std::memcmp(raw, mine->data(), 16) == 0);
    }
}

#endif
