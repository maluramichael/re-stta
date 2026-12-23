// Leser der Skriptsequenzen (world/sse_file.h, Paket w8-sequenzen): kleine Texte, Fehlerfälle, Lage zwischen den
// Schlüsseln wie curve_eval_51c5a0, Datentest über alle 135 .sse der Installation und Zeitbasis gegen die Exe.
#include "exe_image.h"
#include "test.h"

#include "core/files.h"
#include "world/sse_file.h"

#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::world;

namespace {

constexpr const char* kSmall =
    "; Blue Tongue Scripted Sequence Compiler Version 1.0 (c) 2000 Blue Tongue Software.\r\n"
    "[C0]\r\n"
    "Name=Scene Root\r\n"
    "NPK=0\r\nNRK=0\r\nNCK=1\r\n"
    "N0=0\r\n"
    "N0C0=7 \"ssc1m4ss1\" \"ssc1m4ss1Task\" \" \"\r\n"
    "N0C1=8 \"ssc1m4ss1Task\" \"StopTrucks\" \" \"\r\n"
    "[C1]\r\n"
    "Name=Camera\r\n"
    "NPK=2\r\nNRK=1\r\nNCK=2\r\n"
    "Target=Camera Target\r\n"
    "P0=0 1.0 2.0 3.0 4.0 5.0 6.0 28915.46 66881.49 1090.59\r\n"
    "P1=4800 0 0 0 0 0 0 100 200 300\r\n"
    "R0=0 -0.1 -0.2 -0.3 0.9 -0.4 -0.5 -0.6 0.7\r\n"
    "N0=0\r\n"
    "N0C0=1 1\r\n"
    "N1=2400\r\n"
    "N1C0=3 \"DS10_4\"\r\n"
    "N1C1=8 \"ssDS10Task1\" \"DropShipSetName\" \"DS10_1\"\r\n"
    "[Definition]\r\n"
    "Name=\"c1m2s2B.max\"\r\n"
    "Length=9600\r\n"
    "NumComponents=2\r\n";

std::string definition(int length, int count) {
    return "[Definition]\nName=x\nLength=" + std::to_string(length) + "\nNumComponents=" + std::to_string(count) + "\n";
}

bool has_code(const Diagnostics& d, const std::string& code) {
    for (const Diagnostic& x : d)
        if (x.code == code) return true;
    return false;
}

bool is_sse(const std::string& name) {
    return name.size() > 4 && files::iequals(name.substr(name.size() - 4), ".sse");
}

// Alle .sse unter export/sse, direkt oder eine Ebene tiefer.
std::vector<std::string> sse_paths(const files::FileSystem& fs) {
    std::vector<std::string> paths;
    for (const std::string& sub : fs.list("export/sse")) {
        const std::string d = "export/sse/" + sub;
        if (fs.is_dir(d)) {
            for (const std::string& name : fs.list(d))
                if (is_sse(name)) paths.push_back(d + "/" + name);
        } else if (is_sse(sub)) {
            paths.push_back(d);
        }
    }
    return paths;
}

struct SseCounts {
    std::map<int, int> ops;         // Befehle je Nummer
    std::set<std::string> classes;  // erste Argumente von Befehl 7
    size_t diagnostics = 0;
};

// Eine Datei laden, ohne Diagnose; Length und NumComponents unabhängig im Text gezählt; Befehle zählen.
void count_sse_file(const files::FileSystem& fs, const std::string& p, SseCounts& counts) {
    Diagnostics diag;
    auto r = load_sse(fs, p, &diag);
    if (!r) {
        test::fail(__FILE__, __LINE__, p + ": " + r.error());
        return;
    }
    counts.diagnostics += diag.size();
    for (const Diagnostic& d : diag) test::fail(__FILE__, __LINE__, p + ": " + d.text);
    // Unabhängige Zählung im Text: Length= und NumComponents= stehen nur in [Definition].
    const std::string text = *fs.read_text(p);
    const auto value = [&](const char* key) {
        const size_t at = text.find(std::string("\n") + key + "=");
        return at == std::string::npos
                   ? -1L
                   : std::strtol(text.c_str() + at + std::char_traits<char>::length(key) + 2, nullptr, 10);
    };
    CHECK_EQ(static_cast<long>(r->length), value("Length"));
    CHECK_EQ(static_cast<long>(r->components.size()), value("NumComponents"));
    for (const SseComponent& c : r->components)
        for (const SseCommandKey& k : c.commands)
            for (const SseCommand& cmd : k.commands) {
                ++counts.ops[cmd.op];
                if (cmd.op == 7 && !cmd.args.empty()) counts.classes.insert(cmd.args[0]);
            }
}

}  // namespace

TEST("world: sse liest Definition, Komponenten, Schlüssel und Befehle wie 0x51ad50") {
    Diagnostics diag;
    auto r = parse_sse(kSmall, &diag);
    REQUIRE(r.ok());
    const SseFile& f = *r;
    CHECK(diag.empty());
    CHECK_EQ(f.name, std::string("c1m2s2B.max"));  // umschließende Anführungszeichen wie GetPrivateProfileStringA
    CHECK_EQ(f.length, 9600u);
    CHECK_NEAR(f.seconds(), 2.0, 1e-12);
    REQUIRE(f.components.size() == 2u);
    CHECK_EQ(f.components[0].index, 0);
    CHECK_EQ(f.components[0].name, std::string("Scene Root"));
    REQUIRE(f.components[0].commands.size() == 1u);
    REQUIRE(f.components[0].commands[0].commands.size() == 2u);
    const SseCommand& c7 = f.components[0].commands[0].commands[0];
    CHECK_EQ(c7.op, 7);
    REQUIRE(c7.args.size() == 3u);
    CHECK_EQ(c7.args[0], std::string("ssc1m4ss1"));
    CHECK_EQ(c7.args[1], std::string("ssc1m4ss1Task"));
    CHECK_EQ(c7.args[2], std::string(" "));
    const SseCommand& c8 = f.components[0].commands[0].commands[1];
    CHECK_EQ(c8.op, 8);
    CHECK_EQ(c8.args[1], std::string("StopTrucks"));

    const SseComponent* cam = f.find("CAMERA");  // ohne Groß-/Kleinschreibung
    REQUIRE(cam != nullptr);
    CHECK_EQ(cam->target, std::string("Camera Target"));
    REQUIRE(cam->positions.size() == 2u);
    // Alle neun Zahlen mal 0.01f (0x55c31c), auch die Tangenten.
    CHECK_NEAR(cam->positions[0].tangent_in.x, 0.01, 1e-7);
    CHECK_NEAR(cam->positions[0].tangent_out.z, 0.06, 1e-7);
    CHECK_NEAR(cam->positions[0].position.x, 289.1546, 1e-3);
    CHECK_NEAR(cam->positions[0].position.y, 668.8149, 1e-3);
    CHECK_NEAR(cam->positions[0].position.z, 10.9059, 1e-4);
    CHECK_EQ(cam->positions[1].time, 4800u);
    REQUIRE(cam->rotations.size() == 1u);
    CHECK_NEAR(cam->rotations[0].values[3], 0.9, 1e-6);  // roh, ohne Vorzeichenwechsel
    CHECK_NEAR(cam->rotations[0].values[4], -0.4, 1e-6);
    REQUIRE(cam->commands.size() == 2u);
    CHECK_EQ(cam->commands[0].time, 0u);
    REQUIRE(cam->commands[0].commands.size() == 1u);
    CHECK_EQ(cam->commands[0].commands[0].op, 1);
    REQUIRE(cam->commands[0].commands[0].args.size() == 1u);
    CHECK_EQ(cam->commands[0].commands[0].args[0], std::string("1"));
    CHECK_EQ(cam->commands[1].time, 2400u);
    REQUIRE(cam->commands[1].commands.size() == 2u);
    CHECK_EQ(cam->commands[1].commands[0].op, 3);
    CHECK_EQ(cam->commands[1].commands[0].args.size(), size_t{1});
    CHECK_EQ(cam->commands[1].commands[0].args[0], std::string("DS10_4"));
    CHECK_EQ(cam->commands[1].commands[1].args[2], std::string("DS10_1"));
    CHECK(f.find("Gibtsnicht") == nullptr);
}

TEST("world: sse Fehlerfälle und Diagnosen") {
    // Ohne [Definition] bzw. ohne Length: Error (Kopf von world/sse_file.h).
    CHECK(!parse_sse("[C0]\nName=x\n").ok());
    CHECK(!parse_sse("[Definition]\nName=x\nNumComponents=1\n[C0]\nName=x\n").ok());
    CHECK(!parse_sse(definition(0, 1) + "[C0]\nName=x\n").ok());
    CHECK(!parse_sse("").ok());

    // Fehlende Komponente, fehlender Name, fehlende Schlüssel: Diagnostic, Rest wird gelesen.
    Diagnostics diag;
    auto r = parse_sse(definition(100, 3) +
                           "[C0]\nNPK=2\nP1=50 0 0 0 0 0 0 100 0 0\nNCK=1\n[C2]\nName=b\nNRK=1\n"
                           "R0=0 1 2\n",
                       &diag);
    REQUIRE(r.ok());
    CHECK_EQ(r->components.size(), size_t{2});
    CHECK(has_code(diag, "sse_component"));  // [C0] ohne Name, [C1] fehlt
    CHECK(has_code(diag, "sse_position"));   // P0 fehlt
    CHECK(has_code(diag, "sse_command"));    // N0 fehlt
    CHECK(has_code(diag, "sse_rotation"));   // R0 unvollständig
    REQUIRE(r->components[0].positions.size() == 1u);
    CHECK_EQ(r->components[0].positions[0].time, 50u);
    CHECK_EQ(r->components[1].index, 2);
    CHECK_EQ(r->components[1].rotations.size(), size_t{1});

    // Befehl ohne Unterstützung (0x58aa8c) wird übergangen; Befehle bis zum ersten fehlenden Schlüssel.
    Diagnostics d2;
    auto r2 =
        parse_sse(definition(100, 1) + "[C0]\nName=a\nNCK=1\nN0=10\nN0C0=12 \"x\"\nN0C1=3 \"y\"\nN0C3=3 \"z\"\n", &d2);
    REQUIRE(r2.ok());
    REQUIRE(r2->components[0].commands.size() == 1u);
    REQUIRE(r2->components[0].commands[0].commands.size() == 1u);
    CHECK_EQ(r2->components[0].commands[0].commands[0].args[0], std::string("y"));
    CHECK(has_code(d2, "sse_command"));

    // Unvollständige Argumente: Diagnostic, fehlende Argumente leer.
    Diagnostics d3;
    auto r3 = parse_sse(definition(100, 1) + "[C0]\nName=a\nNCK=1\nN0=0\nN0C0=8 \"t\" \"Cmd\"\n", &d3);
    REQUIRE(r3.ok());
    REQUIRE(r3->components[0].commands[0].commands.size() == 1u);
    const SseCommand& c = r3->components[0].commands[0].commands[0];
    REQUIRE(c.args.size() == 3u);
    CHECK_EQ(c.args[1], std::string("Cmd"));
    CHECK(c.args[2].empty());
    CHECK(has_code(d3, "sse_command"));

    // ORIGINAL: Name und Target in Puffern zu 0x20 Byte (0x51ad50), längere Namen auf 31 Zeichen gekürzt.
    auto r4 = parse_sse(definition(100, 1) + "[C0]\nName=0123456789012345678901234567890123456789\n");
    REQUIRE(r4.ok());
    CHECK_EQ(r4->components[0].name, std::string("0123456789012345678901234567890"));
}

TEST("world: sse Lage zwischen den Schlüsseln wie curve_eval_51c5a0") {
    SseComponent c;
    CHECK(sse_position_at(c, 10.0) == vec3{});
    SsePositionKey a;
    a.time = 0;
    a.tangent_out = {0.01f, 0.0f, 0.0f};  // 1 cm je Einheit
    a.position = {0.0f, 0.0f, 0.0f};
    c.positions.push_back(a);
    CHECK(sse_position_at(c, 500.0) == vec3{});  // ein Schlüssel: dessen Lage
    SsePositionKey b;
    b.time = 300;
    b.position = {1.0f, 2.0f, 0.0f};
    c.positions.push_back(b);
    // Von Hand: d = 300 / 3 = 100, C1 = (1, 0, 0), C2 = P1 = (1, 2, 0); bei u = 0,5:
    // x = 0,125 * 0 + 0,375 * 1 + 0,375 * 1 + 0,125 * 1 = 0,875; y = 0,375 * 2 + 0,125 * 2 = 1,0.
    const vec3 m = sse_position_at(c, 150.0);
    CHECK_NEAR(m.x, 0.875, 1e-6);
    CHECK_NEAR(m.y, 1.0, 1e-6);
    // ORIGINAL: Zeit wird auf ganze Einheiten abgeschnitten (0x51c3f0).
    CHECK(sse_position_at(c, 150.9) == m);
    // Vor dem ersten und nach dem letzten Schlüssel: deren Lage.
    CHECK(sse_position_at(c, -20.0) == a.position);
    CHECK(sse_position_at(c, 300.0) == b.position);
    CHECK(sse_position_at(c, 9999.0) == b.position);
    // Am Anfang genau P0, kurz davor bleibt die Kurve stetig.
    CHECK(sse_position_at(c, 0.0) == a.position);
    CHECK_NEAR(sse_position_at(c, 299.0).y, 2.0, 0.001);
}

TEST("world: sse Datentest über alle 135 Dateien der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    const std::vector<std::string> paths = sse_paths(fs);
    CHECK_EQ(paths.size(), size_t{135});
    SseCounts counts;
    for (const std::string& p : paths) count_sse_file(fs, p, counts);
    CHECK_EQ(counts.diagnostics, size_t{0});
    // Zählung mit einem eigenen Skript über die Installation (Bericht w8-sequenzen): nur die Befehle 1, 3, 7, 8.
    std::map<int, int>& ops = counts.ops;
    CHECK_EQ(ops.size(), size_t{4});
    CHECK_EQ(ops[1], 99);
    CHECK_EQ(ops[3], 88);
    CHECK_EQ(ops[7], 180);
    CHECK_EQ(ops[8], 1118);
    CHECK(counts.classes.count("SSDropShipM") == 1);
    CHECK(counts.classes.count("SSRetrievalBoat") == 1);
    CHECK(counts.classes.count("ssc1m4TRUCKDROPIN") ==
          1);  // in der Exe nicht angemeldet (Abspieler: unbekannte Klasse)

    // C1M2 DropShip: Länge, Kamera mit Ziel, erste Lage der Kamera in m.
    auto d = load_sse(fs, "Export/SSE/c1m2/DropShip.SSE");
    REQUIRE(d.ok());
    CHECK_EQ(d->length, 160000u);
    CHECK_NEAR(d->seconds(), 33.3333333, 1e-6);
    const SseComponent* cam = d->find("Camera");
    REQUIRE(cam != nullptr);
    CHECK_EQ(cam->target, std::string("Camera Target"));
    REQUIRE(!cam->positions.empty());
    CHECK_NEAR(cam->positions[0].position.x, 472.0727, 1e-3);
    CHECK_NEAR(cam->positions[0].position.z, 105.4685, 1e-3);
    CHECK(d->find("Dropship01") != nullptr);
    // c1m2_init: ein Bild zu 30 Hz.
    auto init = load_sse(fs, "export/sse/c1m2/c1m2_init.sse");
    REQUIRE(init.ok());
    CHECK_EQ(init->length, 160u);
    // C1M3: Plätze Trooper01 bis Trooper18 mit je einem Lageschlüssel.
    auto c1m3 = load_sse(fs, "Export/SSE/c1m3/c1m3init.SSE");
    REQUIRE(c1m3.ok());
    REQUIRE(c1m3->find("Trooper18") != nullptr);
    CHECK_EQ(c1m3->find("Trooper01")->positions.size(), size_t{1});
    CHECK(c1m3->find("Trooper19") == nullptr);
    // Fehlende Datei: Error.
    CHECK(!load_sse(fs, "Export/SSE/c1m2/gibtsnicht.SSE").ok());
}

TEST("world: sse Zeitbasis und Faktoren gegen die Exe (0x51ad50, 0x51c5a0)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    // Länge in s = Length * 0x55c95c (= 1/4800 als float), gespeichert in +0x2c der Sequenz.
    CHECK_EQ(exe.f32(0x55c95c), static_cast<float>(1.0 / kSseTicksPerSecond));
    CHECK_EQ(exe.f32(0x55c31c), 0.01f);         // Lage und Tangenten in cm
    CHECK_EQ(exe.f32(0x55c554), 0.333333343f);  // Drittel der Schlüsselspanne für die Kontrollpunkte
    CHECK_EQ(exe.cstring(0x58ab18), std::string("%d %f %f %f %f %f %f %f %f %f"));
    CHECK_EQ(exe.cstring(0x58aaf8), std::string("%d %f %f %f %f %f %f %f %f"));
    CHECK_EQ(exe.cstring(0x58aae0), std::string("%d \"%[^\"]\""));
    CHECK_EQ(exe.cstring(0x58aab0), std::string("%d \"%[^\"]\" \"%[^\"]\" \"%[^\"]\""));
    CHECK_EQ(exe.cstring(0x58ab98), std::string("Definition"));
    CHECK_EQ(exe.cstring(0x58aaec), std::string("N%dC%d"));
}
