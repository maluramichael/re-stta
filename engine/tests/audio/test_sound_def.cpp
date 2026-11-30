// sound/sounddef.txt: selbst gebaute Texte (Kommentarkopf, CRLF und LF, Lücken, kaputte Zeilen, leerer Wert) und mit
// RESTTA_DATA die Datei der Installation (812 Einträge, Stichproben aus ton-video.md 5.2) sowie die Konstanten gegen
// die Exe (Format, Abschnitt, Schlüssel, Pfad in sound_init_4f3ab0).
#include "test.h"

#include "exe_image.h"

#include "audio/sound_def.h"
#include "core/files.h"

#include <map>
#include <string>

using namespace restta;
using namespace restta::audio;

namespace {

// Vollständige Datei mit erfundenen Werten: File<n>=<n % 256>,<100 + n % 100>,<n>.5,<2 * n>,<1 + n % 7>   ;N<n>
std::string full_text(const char* eol, int skip = -1) {
    std::string t = ";+------+";
    t += eol;
    t += ";Priority,Volume,Min Distance,Max Distance";
    t += eol;
    t += "[SoundEffectRunTimeBindingData]";
    t += eol;
    for (int n = 0; n < kSoundDefCount; ++n) {
        if (n == skip) continue;
        t += "File" + std::to_string(n) + "=" + std::to_string(n % 256) + "," + std::to_string(100 + n % 100) + "," +
             std::to_string(n) + ".5," + std::to_string(2 * n) + "," + std::to_string(1 + n % 7) + "   ;N" +
             std::to_string(n) + eol;
    }
    return t;
}

int count_code(const Diagnostics& d, const char* code) {
    int n = 0;
    for (const auto& x : d) n += x.code == code ? 1 : 0;
    return n;
}

void check_defaults(const EffectParams& e) {
    const EffectParams def{};
    CHECK_EQ(e.priority, def.priority);
    CHECK_EQ(e.volume, def.volume);
    CHECK_EQ(e.min_distance, def.min_distance);
    CHECK_EQ(e.max_distance, def.max_distance);
    CHECK_EQ(e.max_instances, def.max_instances);
    CHECK(!e.from_file);
}

}  // namespace

TEST("audio: sounddef vollständig, CRLF und LF") {
    for (const char* eol : {"\r\n", "\n"}) {
        Diagnostics diag;
        auto t = parse_sounddef(full_text(eol), &diag);
        REQUIRE(t.ok());
        CHECK(diag.empty());
        CHECK_EQ(t->size(), kSoundDefCount);
        CHECK_EQ(t->read_count, kSoundDefCount);
        const EffectParams& e = t->at(300);
        CHECK_EQ(e.priority, 300 % 256);
        CHECK_EQ(e.volume, 100);
        CHECK_EQ(e.min_distance, 300.5f);
        CHECK_EQ(e.max_distance, 600.0f);
        CHECK_EQ(e.max_instances, 1 + 300 % 7);
        CHECK_EQ(e.name, std::string("N300"));
        CHECK(e.from_file);
        CHECK_EQ(t->at(811).name, std::string("N811"));
        // Außerhalb der Tabelle: Vorgaben.
        check_defaults(t->at(-1));
        check_defaults(t->at(kSoundDefCount));
    }
}

TEST("audio: sounddef Vorgaben der Struktur") {
    const EffectParams def{};
    CHECK_EQ(def.priority, 128);
    CHECK_EQ(def.volume, 255);
    CHECK_EQ(def.min_distance, 1.0f);
    CHECK_EQ(def.max_distance, 0.0f);
    CHECK_EQ(def.max_instances, 10000);
    CHECK(def.name.empty());
}

TEST("audio: sounddef Lücke und fehlende Schlüssel am Ende") {
    {
        Diagnostics diag;
        auto t = parse_sounddef(full_text("\r\n", 5), &diag);
        REQUIRE(t.ok());
        CHECK_EQ(t->read_count, kSoundDefCount - 1);
        check_defaults(t->at(5));
        CHECK(t->at(5).name.empty());
        CHECK_EQ(t->at(6).priority, 6);
        REQUIRE(diag.size() == 1);
        CHECK_EQ(diag[0].code, std::string("sounddef-missing"));
        CHECK(diag[0].text.find("File5 ") == 0);
    }
    {
        // Nur drei Einträge: File3 bis File811 fehlen, eine Diagnose für den ganzen Bereich.
        Diagnostics diag;
        auto t = parse_sounddef("[SoundEffectRunTimeBindingData]\nFile0=1,2,3,4,5\nFile1=1,2,3,4,5\nFile2=1,2,3,4,5\n",
                                &diag);
        REQUIRE(t.ok());
        CHECK_EQ(t->size(), kSoundDefCount);
        CHECK_EQ(t->read_count, 3);
        CHECK_EQ(t->at(2).max_instances, 5);
        check_defaults(t->at(3));
        check_defaults(t->at(811));
        REQUIRE(diag.size() == 1);
        CHECK_EQ(diag[0].code, std::string("sounddef-missing"));
        CHECK(diag[0].text.find("File3 bis File811") == 0);
    }
}

TEST("audio: sounddef leerer Wert fehlt") {
    // ORIGINAL: GetPrivateProfileStringA liefert für "File1=" wie für einen fehlenden Schlüssel 0 ("missing entry").
    Diagnostics diag;
    auto t = parse_sounddef("[SoundEffectRunTimeBindingData]\nFile0=1,2,3,4,5\nFile1=   \nFile2=1,2,3,4,5\n", &diag);
    REQUIRE(t.ok());
    check_defaults(t->at(1));
    CHECK(t->at(2).from_file);
    REQUIRE(!diag.empty());
    CHECK_EQ(diag[0].code, std::string("sounddef-missing"));
    CHECK(diag[0].text.find("File1 ") == 0);
}

TEST("audio: sounddef kaputte Zeilen nach sscanf-Regeln") {
    const std::string text =
        "[SoundEffectRunTimeBindingData]\r\n"
        "File0=200,abc,1,0,10000 ;A\r\n"        // 1 Zahl
        "File1=200 ,150,1,0,10000 ;B\r\n"       // Leerraum vor dem Komma: das Format hat dort keinen
        "File2=200, 150, 1, 0, 10000 ;C\r\n"    // Leerraum vor %d/%f ist erlaubt
        "File3=1.5,150,1,0,10000\r\n"           // %d liest 1, dann fehlt das Komma
        "File4=200,150,1,0\r\n"                 // vier Zahlen
        "File5=200,150,.5,1e2,7xyz ;F\r\n"      // %f mit ".5" und Exponent, Rest nach %d stört nicht
        "File6=+200,-150,-1,0,10000;G\r\n"      // Vorzeichen, Kommentar ohne Leerraum
        "File7=;H\r\n"                          // nur Kommentar: sscanf liest nichts
        "File8=99999999999,1,1,1,1\r\n";        // %d-Überlauf modulo 2^32 wie die CRT
    Diagnostics diag;
    auto t = parse_sounddef(text, &diag);
    REQUIRE(t.ok());
    check_defaults(t->at(0));
    CHECK_EQ(t->at(0).name, std::string("A"));  // Name auch bei kaputten Zahlen
    check_defaults(t->at(1));
    CHECK(t->at(2).from_file);
    CHECK_EQ(t->at(2).volume, 150);
    CHECK_EQ(t->at(2).max_instances, 10000);
    CHECK_EQ(t->at(2).name, std::string("C"));
    check_defaults(t->at(3));
    check_defaults(t->at(4));
    CHECK(t->at(5).from_file);
    CHECK_EQ(t->at(5).min_distance, 0.5f);
    CHECK_EQ(t->at(5).max_distance, 100.0f);
    CHECK_EQ(t->at(5).max_instances, 7);
    CHECK(t->at(6).from_file);
    CHECK_EQ(t->at(6).priority, 200);
    CHECK_EQ(t->at(6).volume, -150);
    CHECK_EQ(t->at(6).min_distance, -1.0f);
    CHECK_EQ(t->at(6).name, std::string("G"));
    check_defaults(t->at(7));
    CHECK_EQ(t->at(7).name, std::string("H"));
    CHECK(t->at(8).from_file);
    CHECK_EQ(t->at(8).priority, static_cast<int32_t>(0x4876E7FF));
    CHECK_EQ(t->read_count, 4);
    CHECK_EQ(count_code(diag, "sounddef-broken"), 5);  // File0, 1, 3, 4, 7
    CHECK_EQ(count_code(diag, "sounddef-missing"), 1);  // File9 bis File811
}

TEST("audio: sounddef Schlüssel wie GetPrivateProfileString") {
    // Abschnitt und Schlüssel ohne Groß-/Kleinschreibung, erster Treffer gilt, Kommentarzeilen zählen nicht,
    // File812 und höher werden nie gelesen.
    const std::string text =
        "; Kopf\n[soundeffectruntimebindingdata]\nfile0=1,2,3,4,5 ;X\nFILE0=9,9,9,9,9\n;File1=7,7,7,7,7\n"
        "File812=1,1,1,1,1\nFile1=2,3,4,5,6\n[Andere]\nFile2=1,1,1,1,1\n";
    Diagnostics diag;
    auto t = parse_sounddef(text, &diag);
    REQUIRE(t.ok());
    CHECK_EQ(t->at(0).priority, 1);
    CHECK_EQ(t->at(0).name, std::string("X"));
    CHECK_EQ(t->at(1).priority, 2);
    check_defaults(t->at(2));
    CHECK_EQ(count_code(diag, "sounddef-extra"), 1);
}

TEST("audio: sounddef Fehler ohne Abschnitt oder ohne Eintrag") {
    CHECK(!parse_sounddef("").ok());
    CHECK(!parse_sounddef("File0=1,2,3,4,5\n").ok());  // vor jedem Abschnitt
    CHECK(!parse_sounddef("[Other]\nFile0=1,2,3,4,5\n").ok());
    Diagnostics diag;
    auto t = parse_sounddef("[SoundEffectRunTimeBindingData]\nFile0=kaputt\n", &diag);
    CHECK(!t.ok());
    CHECK(!t.error().empty());
}

TEST("audio: sounddef laden ohne Datei") {
    const std::string dir = test::temp_dir("sounddef_none");
    const files::FileSystem fs(dir);
    CHECK(!load_sounddef(fs).ok());
}

TEST("audio: sounddef der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    Diagnostics diag;
    auto t = load_sounddef(fs, &diag);
    REQUIRE(t.ok());
    for (const auto& d : diag) test::fail(__FILE__, __LINE__, "Diagnose " + d.code + ": " + d.text);
    CHECK_EQ(t->size(), 812);
    CHECK_EQ(t->read_count, 812);
    // Stichproben ton-video.md 5.2.
    const EffectParams& e52 = t->at(52);
    CHECK_EQ(e52.priority, 200);
    CHECK_EQ(e52.volume, 150);
    CHECK_EQ(e52.min_distance, 1.0f);
    CHECK_EQ(e52.max_distance, 0.0f);
    CHECK_EQ(e52.max_instances, 10000);
    CHECK_EQ(e52.name, std::string("BUTTON_CLICK1"));
    const EffectParams& e811 = t->at(811);
    CHECK_EQ(e811.priority, 200);
    CHECK_EQ(e811.volume, 160);
    CHECK_EQ(e811.min_distance, 100.0f);
    CHECK_EQ(e811.max_distance, 500.0f);
    CHECK_EQ(e811.max_instances, 1);
    // Verteilung der Spalten 1 und 5 wie in ton-video.md 2.3 gemessen; jeder Eintrag hat einen Namen.
    std::map<int, int> prio, inst;
    int named = 0;
    for (const EffectParams& e : t->effects) {
        ++prio[e.priority];
        ++inst[e.max_instances];
        named += e.name.empty() ? 0 : 1;
        CHECK(e.volume >= 0 && e.volume <= 255);
    }
    CHECK_EQ(named, 812);
    CHECK_EQ(prio.size(), size_t{6});
    CHECK_EQ(prio[50], 76);
    CHECK_EQ(prio[150], 121);
    CHECK_EQ(prio[180], 83);
    CHECK_EQ(prio[190], 71);
    CHECK_EQ(prio[200], 460);
    CHECK_EQ(prio[255], 1);
    CHECK_EQ(inst.size(), size_t{7});
    CHECK_EQ(inst[1], 29);
    CHECK_EQ(inst[2], 302);
    CHECK_EQ(inst[3], 59);
    CHECK_EQ(inst[4], 21);
    CHECK_EQ(inst[5], 6);
    CHECK_EQ(inst[6], 5);
    CHECK_EQ(inst[10000], 390);
}

TEST("audio: sounddef Konstanten gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    // Zeichenketten, die sound_init_4f3ab0 an GetPrivateProfileStringA und sscanf übergibt.
    CHECK_EQ(exe.cstring(0x585fc0), std::string("%d,%d,%f,%f,%d"));
    CHECK_EQ(exe.cstring(0x585fd0), std::string(kSoundDefSection));
    CHECK_EQ(exe.cstring(0x585ff0), std::string(kSoundDefKeyPrefix) + "%d");
    CHECK(files::iequals(exe.cstring(0x586038), kSoundDefPath));
}
