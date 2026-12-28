// Mod data in the save game (game_data/mod_data.h). Made up names and types.
#include "test.h"

#include "game/units/soldier.h"
#include "game_data/mod_save.h"

#include <string>
#include <utility>
#include <vector>

using namespace restta;
using namespace restta::game_data;
using namespace std::string_literals;

namespace {

SavedUnit unit(const std::string& name) {
    SavedUnit u;
    u.name = name;
    u.type_names.fill(std::string(kNoTypeName));
    return u;
}

PlatoonFile platoon() {
    PlatoonFile p;
    p.save_name = "Test";
    p.lieutenant = "Anna Probe";
    p.platoon_name = "Testzug";
    p.profile = 1;
    p.insignia = 1;
    p.current_level = "T1M1";
    p.upgrade_points = 0;
    p.units[0] = unit("Bert Muster");
    p.units[36] = unit("Carla Beispiel");
    return p;
}

// Text before [END], with a valid checksum.
std::vector<uint8_t> with_lines(const std::vector<uint8_t>& file, const std::string& lines) {
    std::string body(file.begin(), file.end() - 4);
    body.insert(body.find("[END]"), lines);
    std::vector<uint8_t> out(body.begin(), body.end());
    const uint32_t sum = platoon_checksum(out);
    for (int i = 0; i < 4; ++i) out.push_back(static_cast<uint8_t>(sum >> (8 * i)));
    return out;
}

PlatoonFile parsed(const std::vector<uint8_t>& file, Diagnostics* diag = nullptr) {
    auto r = parse_platoon(file, diag);
    REQUIRE(r.ok());
    return r.take();
}

}  // namespace

TEST("game_data: mod data survives save, load, save") {
    PlatoonFile p = platoon();
    p.mod_data.versions["my mod"] = 3;
    p.mod_data.campaign["my mod"]["kills"] = "i12";
    p.mod_data.platoon["my mod"]["motto"] = "s a=b [x] \"q\" 100%\r\n;\0\xe4 "s;
    p.mod_data.platoon["off"]["k"] = "b1";
    p.units[36]->mod_data["my mod"]["xp"] = "n1.5";

    const std::vector<uint8_t> first = write_platoon(p, p.created);
    Diagnostics diag;
    const PlatoonFile back = parsed(first, &diag);
    CHECK(diag.empty());
    CHECK(back == p);
    CHECK(write_platoon(back, back.created) == first);
}

TEST("game_data: a save without mod data has no section") {
    const std::vector<uint8_t> file = write_platoon(platoon(), "");
    const std::string text(file.begin(), file.end());
    CHECK(text.find("MODDATA") == std::string::npos);
    CHECK(text.find("[UPGRADES]\r\n[END]\r\n") != std::string::npos);
}

TEST("game_data: broken or oversized mod data leaves the save readable") {
    const std::string big(kMaxModValueBytes + 1, 'x');
    std::string lines = "[MODDATA]\r\n";
    const std::vector<std::string> bad = {"",
                                          "m",
                                          "m c k",
                                          "m x k v",
                                          "m u99 k v",
                                          "m u5 k v",
                                          "m u-1 k v",
                                          "m c %G1 v",
                                          "m c k %4",
                                          "m v many",
                                          "m c k v more",
                                          "m c " + std::string(kMaxModKeyBytes + 1, 'k') + " v",
                                          "m c k " + big,
                                          "%00%00 c"};
    int n = 0;
    for (const std::string& line : bad) lines += "d" + std::to_string(n++) + "=" + line + "\r\n";
    lines += "no equals sign\r\ndx=m c good sfine\r\n";
    // 64 KiB per mod: 70 values of 1 KiB do not all fit.
    for (int i = 0; i < 70; ++i)
        lines += "e" + std::to_string(i) + "=hog p k" + std::to_string(i) + " " + std::string(1000, 'x') + "\r\n";

    Diagnostics diag;
    const PlatoonFile p = parsed(with_lines(write_platoon(platoon(), ""), lines), &diag);
    CHECK_EQ(p.current_level, std::string("T1M1"));
    CHECK(p.units[36].has_value());
    CHECK_EQ(p.mod_data.campaign.at("m").size(), static_cast<size_t>(1));
    CHECK_EQ(p.mod_data.campaign.at("m").at("good"), std::string("sfine"));
    CHECK(mod_bytes(mod_save_of(p), "hog") <= kMaxModBytes);
    CHECK(mod_bytes(mod_save_of(p), "hog") > kMaxModBytes - 2000);
    REQUIRE(diag.size() == 1);
    CHECK_EQ(diag[0].code, std::string(kPltDiagModData));
    CHECK(parse_platoon(write_platoon(p, "")).ok());
}

TEST("game_data: mod data of a soldier moves with the soldier") {
    class NoTypes : public UnitTypeLookup {
    public:
        std::optional<int> index_of(std::string_view) const override { return std::nullopt; }
        std::string_view name_of(int) const override { return {}; }
    } const types;
    PlatoonFile p = platoon();
    p.units[36]->mod_data["m"]["xp"] = "i7";

    game::units::PlatoonSoldiers soldiers = game::units::soldiers_from_platoon(p, types);
    std::swap(soldiers[36], soldiers[1]);
    soldiers[0].reset();  // fallen: the data goes with the soldier
    game::units::soldiers_to_platoon(soldiers, p, {types, {}, nullptr});
    CHECK(!p.units[36].has_value());
    REQUIRE(p.units[1].has_value());
    CHECK_EQ(p.units[1]->mod_data.at("m").at("xp"), std::string("i7"));
    const ModSave save = mod_save_of(p);
    CHECK_EQ(save.soldiers[1].at("m").at("xp"), std::string("i7"));
    PlatoonFile other = platoon();
    apply_mod_save(save, other);  // slot 1 is empty there: skipped
    CHECK(!other.units[1].has_value());
}
