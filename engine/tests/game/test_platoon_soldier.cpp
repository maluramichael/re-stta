// Rundlauf der Spielstände über Soldier: game_data::parse_platoon, je Einheit nach Soldier und zurück
// (soldiers_from_platoon, soldiers_to_platoon wie fn_4af440/fn_4afa00), game_data::write_platoon mit dem alten
// ctime-Text. Die Unit-Zeile liest und schreibt dabei nur game_data/platoon_file. Spielstände nur zur Laufzeit
// (RESTTA_DATA); der Typkatalog entsteht parallel (w4-typkatalog), darum nummeriert eine Attrappe die Typnamen der
// Dateien fortlaufend.
#include "test.h"

#include "core/files.h"
#include "game/units/soldier.h"
#include "game_data/platoon_file.h"
#include "game_data/unit_type_lookup.h"

#include <cstdio>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

using namespace restta;
using namespace restta::game::units;

namespace {

// Typnamen in der Reihenfolge ihres ersten Auftretens in den Spielständen, Index 0, 1, 2, ... ("NULL" ausgenommen);
// gesucht wird ohne Groß-/Kleinschreibung wie unit_type_index_by_name_49b890, zurück kommt die erste Schreibweise.
class NumberedLookup : public game_data::UnitTypeLookup {
public:
    void add(std::string_view name) {
        if (files::iequals(name, game_data::kNoTypeName) || index_of(name)) return;
        names_.emplace_back(name);
    }
    size_t size() const { return names_.size(); }
    std::optional<int> index_of(std::string_view name) const override {
        for (size_t i = 0; i < names_.size(); ++i)
            if (files::iequals(names_[i], name)) return static_cast<int>(i);
        return std::nullopt;
    }
    std::string_view name_of(int index) const override {
        return index >= 0 && static_cast<size_t>(index) < names_.size()
                   ? std::string_view(names_[static_cast<size_t>(index)])
                   : std::string_view();
    }

private:
    std::vector<std::string> names_;
};

struct Save {
    std::string name;
    std::vector<uint8_t> bytes;
    game_data::PlatoonFile file;
};

// Alle .plt-Dateien unter platoons, gelesen und geparst.
std::vector<Save> load_saves(const files::FileSystem& fs) {
    std::vector<Save> saves;
    for (const std::string& name : fs.list("platoons")) {
        if (name.size() < 4 || !files::iequals(std::string_view(name).substr(name.size() - 4), ".plt")) continue;
        auto bytes = fs.read_all("platoons/" + name);
        REQUIRE(bytes.has_value());
        Diagnostics d;
        auto p = game_data::parse_platoon(*bytes, &d);
        if (!p.ok()) {
            test::fail(__FILE__, __LINE__, name + ": " + p.error());
            continue;
        }
        CHECK(d.empty());
        saves.push_back({name, std::move(*bytes), std::move(*p)});
    }
    return saves;
}

// Attrappe des Typkatalogs aus allen Typnamen aller Dateien.
void add_type_names(NumberedLookup& types, const std::vector<Save>& saves) {
    for (const Save& s : saves) {
        for (const auto& u : s.file.units)
            if (u)
                for (const std::string& t : u->type_names) types.add(t);
        for (const std::string& t : s.file.upgrades) types.add(t);
    }
}

// Ein Spielstand über Soldier und zurück, Felder und Bytes gleich; Rückgabe: Zahl seiner Einheiten.
int round_trip(const Save& s, const NumberedLookup& types) {
    int units = 0;
    Diagnostics d;
    PlatoonSoldiers soldiers = soldiers_from_platoon(s.file, types, &d);
    for (const auto& x : d) test::fail(__FILE__, __LINE__, s.name + " lesen: " + x.code + " " + x.text);
    for (const auto& so : soldiers) units += so ? 1 : 0;

    game_data::PlatoonFile copy = s.file;
    for (auto& u : copy.units) u.reset();  // nur aus den Soldaten neu füllen
    int female_asked = 0;
    Diagnostics w;
    soldiers_to_platoon(soldiers, copy,
                        {types,
                         [&](int) {
                             ++female_asked;
                             return false;
                         },
                         &w});
    for (const auto& x : w) test::fail(__FILE__, __LINE__, s.name + " schreiben: " + x.code + " " + x.text);
    CHECK_EQ(female_asked, 0);  // die Ersatzregel der Plätze 54..56 greift bei den Dateien nicht
    if (!(copy == s.file)) {
        test::fail(__FILE__, __LINE__, s.name + ": Felder nach dem Rundlauf verschieden");
        return units;
    }
    const std::vector<uint8_t> again = game_data::write_platoon(copy, s.file.created);
    CHECK_EQ(again.size(), s.bytes.size());
    if (again != s.bytes) test::fail(__FILE__, __LINE__, s.name + ": Bytes nach dem Rundlauf verschieden");
    return units;
}

}  // namespace

TEST("game: alle Spielstände laufen über Soldier byte-gleich rund (RESTTA_DATA)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);

    const std::vector<Save> saves = load_saves(fs);
    REQUIRE(!saves.empty());

    NumberedLookup types;
    add_type_names(types, saves);
    REQUIRE(types.size() <= static_cast<size_t>(game_data::kUnitTypeCount));

    int units = 0;
    for (const Save& s : saves) units += round_trip(s, types);
    CHECK(units > 0);
    std::printf("    %zu Spielstände, %d Einheiten, %zu Typnamen\n", saves.size(), units, types.size());
}
