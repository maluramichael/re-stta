// Broken files (broken_files.h) for the readers of engine/data, engine/world and engine/nav, built like
// test_broken_files.cpp; engine/video and engine/audio are in test_broken_files_media.cpp. The readers, one line each:
//
//   Ini::parse               data/ini.cpp                   every text file with sections (b2d, sse, sounddef ...)
//   PowFile::parse           data/pow.cpp                   export/terrain/*/terrain.ter
//   sized_payload            data/blob.cpp                  tset.dat, qtset.dat, materials.dat, *.pdo
//   parse_sse                world/sse_file.cpp             export/sse/*/*.sse
//   parse_point_samples      world/point_samples.cpp        export/terrain/*/dobjsample.dat
//   parse_terrain_ter        world/terrain_file.cpp         export/terrain/*/terrain.ter
//   parse_nav_file           nav/nav_file.cpp               missions/*/bstarnetwork.txt
#include "broken_files.h"
#include "test.h"
#include "world/terrain_writer.h"

#include "data/blob.h"
#include "data/ini.h"
#include "data/pow.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"
#include "world/sse_file.h"
#include "world/terrain_file.h"
#include "world/world.h"

#include <algorithm>
#include <ctime>
#include <string>

using namespace restta;
using test::broken::Answer;
using test::broken::answer;
using test::broken::Bytes;
using test::broken::bytes_of;
using test::broken::Format;

namespace {

std::string_view text_of(std::span<const uint8_t> bytes) {
    return {reinterpret_cast<const char*>(bytes.data()), bytes.size()};
}

// Every section and key asked again, as the readers built on it do.
Answer read_ini(std::span<const uint8_t> bytes) {
    const data::Ini ini = data::Ini::parse(text_of(bytes));
    for (const std::string_view section : ini.sections()) {
        (void)ini.has_section(section);
        for (const std::string_view key : ini.keys(section)) {
            (void)ini.get_string(section, key);
            (void)ini.get_int(section, key, 1);
            (void)ini.line_of(section, key);
        }
        ini.for_each_line(section, "line", [](int, std::string_view) { return true; });
        ini.for_each_line(section, "line", [](int, std::string_view) { return true; }, 10);
    }
    return {};
}

const Format ini_format{read_ini, nullptr, {"[S]", "[s]", "line0=", "line1=", "a=", "=", ";", "\"", "'", "0x", "\r"}};

Answer read_pow(std::span<const uint8_t> bytes) {
    auto pow = data::PowFile::parse(Bytes(bytes.begin(), bytes.end()));
    if (!pow) return Answer{pow.error()};
    for (const data::PowBlock& b : pow->blocks()) {
        for (const data::PowEntry& e : b.entries) {
            if (pow->data(e).size() != e.size) test::fail(__FILE__, __LINE__, "an entry outside of the file");
        }
    }
    return {};
}

const Format pow_format{read_pow};

const Format sized_payload_format{
    [](std::span<const uint8_t> b) { return answer(data::sized_payload(b)); }, test::broken::mend_size_word, {}};

// The consumers ask for the pose of each component at any time.
Answer read_sse(std::span<const uint8_t> bytes) {
    Diagnostics diag;
    const auto sse = world::parse_sse(text_of(bytes), &diag);
    if (!sse) return Answer{sse.error()};
    for (const world::SseComponent& c : sse->components) {
        (void)sse->find(c.name);
        for (const world::SsePositionKey& k : c.positions) {
            for (const double off : {-1.0, 0.0, 1.0})
                (void)world::sse_position_at(c, static_cast<int32_t>(k.time) + off);
        }
        (void)world::sse_position_at(c, sse->seconds() * world::kSseTicksPerSecond / 2);
    }
    return {};
}

const Format sse_format{read_sse,
                        nullptr,
                        {"[Definition]", "[C0]", "[C1]", "Name=", "Length=", "NumComponents=", "NPK=", "NRK=", "NCK=",
                         "P0=", "P1=", "R0=", "N0=", "N0C0=", "7 \"a\" \"b\" \" \"", " 1 1", "\n"}};

Answer read_points(std::span<const uint8_t> bytes) {
    Diagnostics diag;
    const auto s = world::parse_point_samples(bytes, &diag);
    if (!s) return Answer{s.error()};
    (void)world::point_colours(*s, 9, 5);
    return {};
}

const Format points_format{read_points, nullptr, {" ", "\n", "3", "0", "-1", "2147483647"}};

// The world as a mission loads it (height field, instance tree, sky, textures), then rays through it.
Answer read_terrain(std::span<const uint8_t> bytes) {
    Diagnostics diag;
    auto map = world::parse_terrain_ter(bytes, &diag);
    if (!map) return Answer{map.error()};
    world::World w;
    const world::TextureLookup none = [](std::string_view) { return render::TextureId{}; };
    if (!w.load(map.take(), none, &diag).ok()) return {};
    const world::MapFile& m = w.map();
    for (size_t i = 0; i < m.instances.size() && i < 8; ++i) {
        const mat4& to = m.instances[i].to_world;
        const vec3 at{to.at(0, 3), to.at(1, 3), to.at(2, 3)};
        (void)w.raycast({{at.x, at.y, at.z + 100.0f}, {0.0f, 0.0f, -1.0f}}, 1000.0f, 0xffffffffu);
        (void)w.ground_height(at.x, at.y);
    }
    (void)w.raycast({{0.0f, 0.0f, 50.0f}, {1.0f, 1.0f, -0.5f}}, 500.0f, 0xffffffffu);
    return {};
}

const Format terrain_format{read_terrain};

// The mesh the units walk on is built from whatever the reader accepted.
Answer read_nav(std::span<const uint8_t> bytes) {
    Diagnostics diag;
    const auto file = nav::parse_nav_file(text_of(bytes), &diag);
    if (!file) return Answer{file.error()};
    nav::check_nav_file(*file, diag);
    (void)nav::write_nav_file(*file);
    (void)nav::NavMesh::build(*file, &diag);
    return {};
}

const Format nav_format{read_nav,
                        nullptr,
                        {"N 1 0 (0,0,0) 1", "N 2 0 (1,0,0) 1", "\tL 1 2 0 1 1", "\tL 2 1 256 1 1", "\tF a",
                         "\tB 1 65537", "\tA 1 x", "// Nodes = 2, Links = 2, FConnections=1", "*", "\n"}};

Bytes valid_ini() {
    return bytes_of("[S]\r\nline0=a\r\nline1=\"b\"\r\nn=0x10\r\n;c\r\n[T]\r\nkey=-5\r\n");
}

Bytes valid_sse() {
    return bytes_of(
        "; Blue Tongue Scripted Sequence Compiler Version 1.0\n"
        "[C0]\nName=Camera\nTarget=Camera Target\nNPK=2\nNRK=1\nNCK=1\n"
        "P0=0 0 0 0 0 0 0 100 200 300\nP1=4800 1 2 3 4 5 6 700 800 900\nR0=0 0 0 0 1 0 0 0 1\n"
        "N0=0\nN0C0=7 \"Class\" \"Object\" \" \"\nN0C1=1 1\n"
        "[Definition]\nName=\"x\"\nLength=4800\nNumComponents=1\n");
}

Bytes valid_nav() {
    return bytes_of(
        "// Generated network file\n\n"
        "N 1 0 (0.0,0.0,0.0) 1.0\n\tL 1 2 256 1.0 1\n\tL 1 3 256 1.0 1\n"
        "N 2 0 (2.0,0.0,0.0) 1.0\n\tL 2 1 256 1.0 1\n\tL 2 3 256 1.0 1\n\tF thing\n\tB 2 65537\n\tA 2 note\n"
        "N 3 0 (0.0,2.0,0.0) 1.0\n\tL 3 1 256 1.0 1\n\tL 3 2 256 1.0 1\n"
        "// Nodes = 3, Links = 6, FConnections=1\n*\n");
}

Bytes valid_pow() {
    return test::terrain::build_pow(test::terrain::sample_blocks());
}

}  // namespace

TEST("broken files: Ini") {
    test::broken::made_up(ini_format);
    test::broken::cut_and_damaged(ini_format, valid_ini());
}
TEST("broken files: Ini, game files") {
    test::broken::game_files(ini_format, {".b2d", ".txt"}, 8);
}

// Found by these tests: every lookup walked the whole section, a file of 2 MB of keys held the engine for minutes.
TEST("broken files: Ini, many keys") {
    std::string text;
    for (int i = 0; i < 50000; ++i) text += "[s" + std::to_string(i) + "]\n";
    text += "[lines]\n";
    for (int i = 0; i < 150000; ++i) text += "line" + std::to_string(i) + "=x\n";
    const std::clock_t start = std::clock();
    const data::Ini ini = data::Ini::parse(text);
    int lines = 0;
    ini.for_each_line("LINES", "line", [&lines](int, std::string_view) { return ++lines > 0; });
    CHECK_EQ(lines, 150000);
    for (int i = 0; i < 50000; ++i) CHECK(ini.has_section("S" + std::to_string(i)));
    CHECK(static_cast<double>(std::clock() - start) / CLOCKS_PER_SEC < 30.0);
}

TEST("broken files: PowFile") {
    test::broken::made_up(pow_format);
    test::broken::cut_and_damaged(pow_format, valid_pow());
}
TEST("broken files: PowFile, game files") {
    test::broken::game_files(pow_format, {"terrain.ter"}, 3);
}

TEST("broken files: sized_payload") {
    test::broken::made_up(sized_payload_format);
    test::broken::cut_and_damaged(sized_payload_format, bytes_of(std::string_view("\x08\0\0\0abcd", 8)));
}
TEST("broken files: sized_payload, game files") {
    test::broken::game_files(sized_payload_format, {"tset.dat", "materials.dat", ".pdo"}, 8);
}

TEST("broken files: parse_sse") {
    test::broken::made_up(sse_format);
    test::broken::cut_and_damaged(sse_format, valid_sse());
}
TEST("broken files: parse_sse, game files") {
    test::broken::game_files(sse_format, {".sse"}, 15);
}

// Found by these tests: a count written in the file (components, keys) was looped over, 2147483647 of them; two key
// times far apart overflowed int.
TEST("broken files: parse_sse, huge counts") {
    Diagnostics diag;
    const auto r = world::parse_sse(
        "[C0]\nName=a\nNPK=2147483647\nNRK=2147483647\nNCK=2147483647\n"
        "P0=-2147483648 0 0 0 0 0 0 0 0 0\nP1=2147483647 0 0 0 0 0 0 0 0 0\n"
        "[Definition]\nName=x\nLength=1\nNumComponents=2147483647\n",
        &diag);
    REQUIRE(r.ok());
    REQUIRE(r->components.size() == 1);
    CHECK_EQ(r->components[0].positions.size(), size_t{2});
    CHECK(diag.size() < 100);
    (void)world::sse_position_at(r->components[0], 5.0);
}

TEST("broken files: parse_point_samples") {
    test::broken::made_up(points_format);
    test::broken::cut_and_damaged(points_format, bytes_of("2 2\nRGBRGBRGBRGB"));
}
TEST("broken files: parse_point_samples, game files") {
    test::broken::game_files(points_format, {"dobjsample.dat"}, 3);
}

TEST("broken files: parse_terrain_ter") {
    test::broken::made_up(terrain_format);
    test::broken::cut_and_damaged(terrain_format, valid_pow());
}
TEST("broken files: parse_terrain_ter, game files") {
    test::broken::game_files(terrain_format, {"terrain.ter"}, 2);
}

// Found by these tests: an instance whose inverse matrix is zero divided by zero in the ray test.
TEST("broken files: parse_terrain_ter, zero matrix") {
    auto blocks = test::terrain::sample_blocks();
    for (test::terrain::SynBlock& block : blocks) {
        for (test::terrain::SynEntry& e : block.entries) {
            // to_local lies at +0x74 of a FOBI (world/terrain_file.h).
            if (e.tag == "FOBI") std::fill_n(e.data.begin() + 0x74, 64, uint8_t{0});
        }
    }
    CHECK(!read_terrain(test::terrain::build_pow(blocks)));
}

// Found by these tests: a part count from the file was allocated as written, hundreds of gigabytes.
TEST("broken files: parse_terrain_ter, huge part count") {
    auto blocks = test::terrain::sample_blocks();
    for (test::terrain::SynBlock& block : blocks) {
        for (test::terrain::SynEntry& e : block.entries) {
            if (e.tag == "FOBJ") store_le32(e.data.data() + 0x2c, 0xffffffffu);
        }
    }
    CHECK(read_terrain(test::terrain::build_pow(blocks)).has_value());  // no model is left, so no map
}

// A node that names one child twice: a chain of them would walk every branch 2^n times.
TEST("broken files: parse_terrain_ter, shared tree node") {
    auto blocks = test::terrain::sample_blocks();
    std::vector<uint8_t>& fobj = blocks[1].entries[0].data;
    store_le32(fobj.data() + fobj.size() - 4, 0);  // child[1] of the root, the last node
    const auto r = world::parse_terrain_ter(test::terrain::build_pow(blocks));
    REQUIRE(r.ok());
    CHECK(r->models[0].parts[0].nodes.empty());
}

// Found by these tests: an instance entry without its colours still got one per vertex of the model, so many short
// entries multiplied a large model.
TEST("broken files: parse_terrain_ter, short colours") {
    test::terrain::Geo big;
    big.pos.assign(3000, {0, 0, 0});
    big.faces = {{0, 1, 2}};
    auto blocks = test::terrain::sample_blocks();
    blocks[1].entries = {{"FOBJ", test::terrain::fobj({"Big", "Building"}, 1, 0, big)}};
    const std::vector<uint8_t> bare = test::terrain::fobi({"Big01", "Building", 1, mat4{}, {}});
    for (int i = 0; i < 200; ++i) blocks[1].entries.push_back({"FOBI", bare});
    const std::vector<uint8_t> file = test::terrain::build_pow(blocks);
    const auto r = world::parse_terrain_ter(file);
    REQUIRE(r.ok());
    size_t colours = 0;
    for (const world::Instance& i : r->instances) {
        for (const auto& part : i.colours) colours += part.size();
    }
    CHECK(colours <= file.size());
}

TEST("broken files: parse_nav_file") {
    test::broken::made_up(nav_format);
    test::broken::cut_and_damaged(nav_format, valid_nav());
}
TEST("broken files: parse_nav_file, game files") {
    test::broken::game_files(nav_format, {"bstarnetwork.txt"}, 3);
}
