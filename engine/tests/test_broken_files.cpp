// Broken files (broken_files.h) for the readers of engine/assets and engine/game_data; data, world and nav are in
// test_broken_files_world.cpp, video and audio in test_broken_files_media.cpp. Per reader: made-up blocks, a small
// valid input cut and damaged, and the game's own files damaged. The readers, one line each:
//
//   parse_pos_keys           assets/anim_keys.cpp           tset.dat
//   parse_rot_keys           assets/anim_keys.cpp           qtset.dat
//   parse_b2d                assets/b2d.cpp                 *.b2d
//   decode_ppm               assets/image.cpp               *.ppm (read_ppm_header inside)
//   parse_materials          assets/materials.cpp           materials.dat
//   parse_pdo                assets/pdo.cpp                 *.pdo
//   parse_locale             game_data/locale.cpp           Locale/LocaleData.*
//   apply_overlay            game_data/locale.cpp           stta-re-locale.txt
//   parse_mission_interface  game_data/mission_interface.cpp  missions/*/interface.txt
//   parse_mission_text       game_data/mission_text.cpp     missions/*/missiontext.*
//   parse_platoon            game_data/platoon_file.cpp     platoons/*.plt, [MODDATA] of game_data/mod_save.cpp
//   parse_uuid               game_data/platoon_file.cpp     the guid line of a .plt
#include "broken_files.h"
#include "test.h"

#include "assets/anim_keys.h"
#include "assets/b2d.h"
#include "assets/font.h"
#include "assets/image.h"
#include "assets/materials.h"
#include "assets/pdo.h"
#include "assets/pdo_writer.h"
#include "core/binary.h"
#include "data/ini.h"
#include "game_data/locale.h"
#include "game_data/mission_interface.h"
#include "game_data/mission_text.h"
#include "game_data/mod_save.h"
#include "game_data/platoon_file.h"
#include "render/mesh_draw.h"

#include <algorithm>
#include <array>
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

// A file of records behind the length word (data/blob.h).
Bytes sized(size_t payload) {
    Bytes bytes(4 + payload);
    for (size_t i = 4; i < bytes.size(); ++i) bytes[i] = static_cast<uint8_t>(i);
    test::broken::mend_size_word(bytes);
    return bytes;
}

Format sized_format(Answer (*read)(std::span<const uint8_t>)) {
    return {read, test::broken::mend_size_word, {}};
}

const Format pos_keys_format =
    sized_format([](std::span<const uint8_t> b) { return answer(assets::parse_pos_keys(b)); });
const Format rot_keys_format =
    sized_format([](std::span<const uint8_t> b) { return answer(assets::parse_rot_keys(b)); });
const Format materials_format =
    sized_format([](std::span<const uint8_t> b) { return answer(assets::parse_materials(b)); });

// The consumers trust the indices parse_pdo has checked and take a level for granted.
Answer read_pdo(std::span<const uint8_t> bytes) {
    auto r = assets::parse_pdo(bytes);
    if (!r) return Answer{r.error()};
    assets::PdoModel m = r.take();
    if (m.levels.empty()) test::fail(__FILE__, __LINE__, "a model without a level");
    for (const assets::PdoLevel& level : m.levels) {
        if (level.nodes.size() != m.node_count) test::fail(__FILE__, __LINE__, "a level with a wrong node count");
        for (const assets::PdoNode& node : level.nodes) {
            if (node.parent >= static_cast<int>(level.nodes.size())) test::fail(__FILE__, __LINE__, "parent outside");
            for (const assets::PdoTriangle& t : node.triangles)
                for (const uint32_t v : t.v)
                    if (v >= node.vertices.size()) test::fail(__FILE__, __LINE__, "vertex outside");
        }
        (void)render::rest_pose(level);
    }
    (void)assets::check_references(m, 1000, 1000, 100);
    assets::apply_scale(m, 2.0f);
    return {};
}

const Format pdo_format{read_pdo, test::broken::mend_size_word, {}};

Answer read_b2d(std::span<const uint8_t> bytes) {
    Diagnostics diag;
    const auto doc = assets::parse_b2d(text_of(bytes), &diag);
    if (!doc) return Answer{doc.error()};
    for (const assets::B2dFrame& frame : doc->frames) {
        const auto font = assets::build_font(*doc, frame.name);
        if (!font) continue;
        std::string all(256, ' ');
        for (size_t i = 0; i < all.size(); ++i) all[i] = static_cast<char>((i + 1) % 256);
        (void)font->text_width(all);
    }
    for (const assets::B2dTexture& t : doc->textures) (void)doc->texture_path(t);
    return {};
}

const Format b2d_format{read_b2d,
                        nullptr,
                        {"[T0]", "[T1]", "[F0]", "[F1]", "F=", "D=", "UId=", "B0=", "B1=", "PB0=", "\"a\"", " 640 480",
                         " 1 65 0 0 10 12 0 0", " 0.5 0.5 1 1", ".ppm", "\n"}};

Answer read_image(std::span<const uint8_t> bytes) {
    const auto img = assets::decode_ppm(bytes);
    if (!img) return Answer{img.error()};
    (void)assets::to_rgba(*img);
    (void)assets::build_mips(*img, assets::original_mip_count(img->width));
    return {};
}

const Format ppm_format{
    read_image, nullptr, {"P6", "P7", "\n", " ", "#", "255", "4", "8", "1024", "65536", "1073741824"}};

Answer read_locale(std::span<const uint8_t> bytes) {
    Diagnostics diag;
    const auto table = game_data::parse_locale(text_of(bytes), &diag);
    if (!table) return Answer{table.error()};
    for (int i = 0; i < game_data::LocaleTable::kLineCount; ++i) (void)game_data::split_colon(table->line(i));
    return {};
}

const Format locale_format{
    read_locale, nullptr, {"[LocaleStrings]", "line0=", "line1=", "line999999999=", "line", "=", "\"a:b\"", ";", "\n"}};

Answer read_overlay(std::span<const uint8_t> bytes) {
    game_data::LocaleTable table;
    Diagnostics diag;
    (void)table.apply_overlay(text_of(bytes), game_data::kLocaleOverlayFirstLine, &diag);
    return {};
}

const Format overlay_format{read_overlay, nullptr, {"line1002=", "line1003=", "line", "=", "text", "\n"}};

// Knows the types that begin with "ST_"; the index is the length of the name.
class AnyType : public game_data::UnitTypeLookup {
public:
    std::optional<int> index_of(std::string_view name) const override {
        if (!name.starts_with("ST_")) return std::nullopt;
        return static_cast<int>(name.size() % game_data::kUnitTypeCount);
    }
    std::string_view name_of(int /*index*/) const override { return "ST_A"; }
};

Answer read_interface(std::span<const uint8_t> bytes) {
    Diagnostics diag;
    const auto parsed = game_data::parse_mission_interface(text_of(bytes), &diag);
    if (!parsed) return Answer{parsed.error()};
    (void)game_data::resolve_mission_interface(*parsed, AnyType{}, &diag);
    return {};
}

const Format interface_format{
    read_interface,
    nullptr,
    {"[bugs]", "[tech]", "[mandatory]", "[excluded]", "[visitors]", "line0=", "line1=", "ST_A", " 3", ".", "\n"}};

Answer read_mission_text(std::span<const uint8_t> bytes) {
    Diagnostics diag;
    return answer(game_data::parse_mission_text(text_of(bytes), &diag));
}

const Format mission_text_format{
    read_mission_text,
    nullptr,
    {"[Objectives]", "[Briefing]", "[DeBriefing]", "[Story]", "[Time]", "line0=", "line1=", "text", ".", "\n"}};

Answer read_platoon(std::span<const uint8_t> bytes) {
    Diagnostics diag;
    auto r = game_data::parse_platoon(bytes, &diag);
    if (!r) return Answer{r.error()};
    const game_data::PlatoonFile p = r.take();
    (void)game_data::check_platoon_types(p, AnyType{}, &diag);
    (void)game_data::mod_bytes(game_data::mod_save_of(p), "");
    (void)game_data::write_platoon(p, "now\n", &diag);
    return {};
}

void mend_checksum(Bytes& bytes) {
    if (bytes.size() < 4) return;
    const size_t n = bytes.size() - 4;
    store_le32(bytes.data() + n, game_data::platoon_checksum(std::span(bytes).first(n)));
}

const Format platoon_format{read_platoon, mend_checksum, {"[Info]", "[GUID]", "[Platoon]", "[UPGRADES]", "[MODDATA]",
                                                          "[END]",  "Name=",  "guid=",     "LtName=",    "Profile=1",
                                                          "UP=",    "Unit0=", "unit0=",    "d0=",        "ST_A",
                                                          "\"a\"",  " c ",    " u0 ",      " v ",        "%2",
                                                          "\r\n"}};

Answer read_uuid(std::span<const uint8_t> bytes) {
    return game_data::parse_uuid(text_of(bytes)) ? Answer{} : Answer{"not a uuid"};
}

const Format uuid_format{read_uuid, nullptr, {"b7d192be", "-", "d3ee", "a5f1", "5e0045ff9897"}};

Bytes valid_b2d() {
    return bytes_of(
        "[T0]\r\nUId=1\r\nF=tex.ppm\r\n"
        "[F0]\r\nD=\"FrontEnd\" 640 480\r\n"
        "B0=\"a\" 1 65 0 0 10 12 0 0 0.0 0.0 0.5 0.5\r\n"
        "B1=\"b\" 1 66 8 0 10 12 8 0 0.5 0.0 0.5 0.5\r\n"
        "PB0=\"Button\" \"FrontEnd\" 1 2 3 4 5\r\n");
}

Bytes valid_ppm(std::string_view head, size_t pixel_bytes) {
    Bytes bytes = bytes_of(head);
    bytes.resize(bytes.size() + pixel_bytes, 0x80);
    return bytes;
}

Bytes valid_materials() {
    Bytes bytes = sized(assets::kMaterialPathBytes);
    const std::string_view path = "Export/a.ppm";
    std::fill(bytes.begin() + 4, bytes.end(), uint8_t{0});
    std::copy(path.begin(), path.end(), bytes.begin() + 4);
    return bytes;
}

Bytes valid_platoon() {
    game_data::PlatoonFile p;
    p.save_name = "save";
    p.lieutenant = "Rico";
    p.platoon_name = "Roughnecks";
    p.profile = 1;
    p.insignia = 2;
    p.current_level = "C1M1A";
    p.upgrade_points = 3;
    game_data::SavedUnit unit;
    unit.name = "Ace";
    unit.type_names = {"ST_A", "ST_B", "", "", "", "", ""};
    unit.mod_data["hog"]["k"] = "i1";
    p.units[0] = std::move(unit);
    p.upgrades = {"ST_A"};
    p.mod_data.versions["hog"] = 1;
    p.mod_data.campaign["hog"]["name"] = "s%20";
    return game_data::write_platoon(p, "now\n");
}

}  // namespace

TEST("broken files: parse_pos_keys") {
    test::broken::made_up(pos_keys_format);
    test::broken::cut_and_damaged(pos_keys_format, sized(2 * assets::kPosKeyBytes));
}
TEST("broken files: parse_pos_keys, game files") {
    test::broken::game_files(pos_keys_format, {"tset.dat"}, 1);
}

TEST("broken files: parse_rot_keys") {
    test::broken::made_up(rot_keys_format);
    test::broken::cut_and_damaged(rot_keys_format, sized(2 * assets::kRotKeyBytes));
}
TEST("broken files: parse_rot_keys, game files") {
    test::broken::game_files(rot_keys_format, {"qtset.dat"}, 1);
}

TEST("broken files: parse_materials") {
    test::broken::made_up(materials_format);
    test::broken::cut_and_damaged(materials_format, valid_materials());
}
TEST("broken files: parse_materials, game files") {
    test::broken::game_files(materials_format, {"materials.dat"}, 1);
}

TEST("broken files: parse_pdo") {
    test::broken::made_up(pdo_format);
    test::broken::cut_and_damaged(pdo_format, test::pdo::minimal_model());
}
TEST("broken files: parse_pdo, game files") {
    test::broken::game_files(pdo_format, {".pdo"}, 40);
}

// Found by these tests: a model with no level was read, and MissionSystems took levels[0] of it.
TEST("broken files: parse_pdo, no level") {
    test::pdo::Writer w;
    w.u32(0);
    w.name("empty", assets::kPdoNameBytes);
    for (int i = 0; i < 7; ++i) w.u32(0);  // animations, levels, nodes, unknown fields
    for (int i = 0; i < 4; ++i) w.f32(1.0f);
    w.set(0, static_cast<uint32_t>(w.here()));
    const auto r = assets::parse_pdo(w.b);
    CHECK(!r.ok());
}

TEST("broken files: parse_b2d") {
    test::broken::made_up(b2d_format);
    test::broken::cut_and_damaged(b2d_format, valid_b2d());
}
TEST("broken files: parse_b2d, game files") {
    test::broken::game_files(b2d_format, {".b2d"}, 14);
}

// Found by these tests: two glyph widths near INT_MAX overflowed Font::text_width.
TEST("broken files: parse_b2d, huge glyph widths") {
    const auto doc = assets::parse_b2d(
        "[T0]\nUId=1\nF=a.ppm\n[F0]\nD=\"FrontEnd\" 1 1\n"
        "B0=\"a\" 1 65 0 0 2147483647 2147483647 0 0 0 0 1 1\n");
    REQUIRE(doc.ok());
    const auto font = assets::build_font(*doc, "FrontEnd");
    REQUIRE(font.ok());
    CHECK_EQ(font->text_width("AA"), 2147483647);
}

TEST("broken files: decode_ppm") {
    test::broken::made_up(ppm_format);
    test::broken::cut_and_damaged(ppm_format, valid_ppm("P6\n4 2\n255\n", 4 * 2 * 3));
    test::broken::cut_and_damaged(ppm_format, valid_ppm("P7\n4 4\n255\n", 4 * 4 * 4));
}
TEST("broken files: decode_ppm, game files") {
    test::broken::game_files(ppm_format, {".ppm"}, 20);
}

TEST("broken files: parse_locale") {
    test::broken::made_up(locale_format);
    test::broken::cut_and_damaged(locale_format,
                                  bytes_of("[LocaleStrings]\r\nline0=Hello\r\nline1=\"Gun:it fires\"\r\n"));
}
TEST("broken files: parse_locale, game files") {
    test::broken::game_files(locale_format, {"localedata.eng", "localedata.ger", "localedata.fre", "localedata.spa"},
                             2);
}

TEST("broken files: apply_overlay") {
    test::broken::made_up(overlay_format);
    test::broken::cut_and_damaged(overlay_format, bytes_of("line1002=first\nline1003=second\n"));
}

TEST("broken files: parse_mission_interface") {
    test::broken::made_up(interface_format);
    test::broken::cut_and_damaged(interface_format, bytes_of("[bugs]\nline0=ST_BUG\n[tech]\nline0=ST_TECH 3\n"
                                                             "[mandatory]\nline0=ST_MAN 2\n[excluded]\nline0=ST_X\n"
                                                             "[visitors]\nline0=ST_V\n"));
}
TEST("broken files: parse_mission_interface, game files") {
    test::broken::game_files(interface_format, {"interface.txt"}, 10);
}

TEST("broken files: parse_mission_text") {
    test::broken::made_up(mission_text_format);
    test::broken::cut_and_damaged(mission_text_format,
                                  bytes_of("[Objectives]\nline0=a\nline1=.\n[Briefing]\nline0=b\n[DeBriefing]\n"
                                           "line0=c\n[Story]\nline0=d\n[Time]\nline0=e\n"));
}
TEST("broken files: parse_mission_text, game files") {
    test::broken::game_files(mission_text_format, {"missiontext.eng", "missiontext.ger"}, 10);
}

TEST("broken files: parse_platoon") {
    test::broken::made_up(platoon_format);
    test::broken::cut_and_damaged(platoon_format, valid_platoon());
}
TEST("broken files: parse_platoon, game files") {
    test::broken::game_files(platoon_format, {".plt"}, 2);
}

TEST("broken files: parse_uuid") {
    test::broken::made_up(uuid_format);
    test::broken::cut_and_damaged(uuid_format, bytes_of(game_data::format_uuid(game_data::kPlatoonGuid)));
}
