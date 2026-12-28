// Mods: Ladereihenfolge, Überlagerung je Datei, Textzeile und Tabellenzelle, Lua-Ereignisse und Grenzen, und die
// Namen der Schnittstelle gegen docs/modding.md.
#include "test.h"

#include "core/files.h"
#include "mission/commands.h"
#include "mods/menu_scripts.h"
#include "mods/mod_scripts.h"
#include "mods/mod_set.h"

#include <algorithm>
#include <string>
#include <vector>

using namespace restta;

namespace {

void put(const std::string& root, const std::string& path, const std::string& content) {
    files::FileSystem fs(root);
    REQUIRE(fs.write_text(path, content));
}

bool has(const std::vector<std::string>& lines, const std::string& part) {
    return std::any_of(lines.begin(), lines.end(),
                       [&](const std::string& l) { return l.find(part) != std::string::npos; });
}

constexpr const char* kTable =
    "// Type,Operator,RANK,...\r\n"
    " 16   4  0 0 0 5 10 50 0 0 0 0 100 0 0 5 75 0 0 1.2 1 3.14 3.14 0.1 0.9 1 2.5  7\r\n"
    " 17   4  0 0 0 5 10 50 0 0 0 0 200 0 0 5 75 0 0 1.2 1 3.14 3.14 0.1 0.9 1 2.5  7\r\n";

}  // namespace

TEST("mods: load_order lesen und schreiben") {
    const auto lines = mods::parse_load_order(
        "\xEF\xBB\xBF"
        "beta\r\n# alpha\r\n\r\n..\\evil\r\nBETA\r\n#\r\n");
    REQUIRE(lines.size() == 2);
    CHECK_EQ(lines[0].folder, std::string("beta"));
    CHECK(lines[0].enabled);
    CHECK_EQ(lines[1].folder, std::string("alpha"));
    CHECK(!lines[1].enabled);
    const auto again = mods::parse_load_order(mods::format_load_order(lines));
    REQUIRE(again.size() == 2);  // die Kopfzeilen ("##") sind Kommentare
    CHECK_EQ(again[0].folder, std::string("beta"));
    CHECK(!again[1].enabled);
}

TEST("mods: Spalten und Zellen von st_db_attr") {
    CHECK_EQ(mods::attr_column("hp"), 12);
    CHECK_EQ(mods::attr_column("SPD"), 15);
    CHECK_EQ(mods::attr_column("Type"), -1);
    CHECK_EQ(mods::attr_column("Relationships"), -1);
    std::vector<mods::CellKey> used;
    const std::string out = mods::patch_attr_table(kTable, {{{16, 12}, "999"}, {{99, 12}, "1"}}, &used);
    CHECK(out.find(" 16   4  0 0 0 5 10 50 0 0 0 0 999 0 0 5 75") != std::string::npos);
    CHECK(out.find(" 17   4  0 0 0 5 10 50 0 0 0 0 200 ") != std::string::npos);
    CHECK_EQ(used.size(), static_cast<size_t>(1));
    CHECK_EQ(mods::patch_attr_table(kTable, {}), std::string(kTable));
}

TEST("mods: Dateien, Texte, Zellen, Konflikte und was nicht lädt") {
    const std::string game = test::temp_dir("mods_game");
    const std::string mods_dir = test::temp_dir("mods_dir");
    put(game, "units/st_db_attr.txt", kTable);
    put(game, "textures/a.ppm", "game");
    put(game, "platoons/inplay.plt", "save");

    put(mods_dir, "top/textures/A.ppm", "top");
    put(mods_dir, "top/text/eng.txt", "; comment\r\nline7=Top\r\nbroken\r\n");
    put(mods_dir, "top/tables/st_db_attr.csv", "type,HP,Operator,nonsense\r\n16,321,,1\r\n");
    put(mods_dir, "top/platoons/inplay.plt", "evil");
    put(mods_dir, "top/readme.md", "x");
    put(mods_dir, "low/textures/a.ppm", "low");
    put(mods_dir, "low/sound/new.wav", "new");
    put(mods_dir, "low/text/eng.txt", "line7=Low\r\nline8=Low eight\r\n");
    put(mods_dir, "low/tables/st_db_attr.csv", "type,HP,SPD\r\n16,111,abc\r\n17,,6.5\r\n99,1,\r\n");
    put(mods_dir, "future/mod.ini", "[mod]\r\nmin_engine = 99\r\n");
    put(mods_dir, "off/textures/b.ppm", "off");
    put(mods_dir, "load_order.txt", "top\r\nlow\r\nfuture\r\nmissing\r\n# off\r\n");

    mods::ModSet set = mods::load_mods(mods_dir, "eng");
    REQUIRE(set.mods.size() == 2);
    CHECK_EQ(set.texts.at(7), std::string("Top"));
    CHECK_EQ(set.texts.at(8), std::string("Low eight"));
    CHECK_EQ(set.files.size(), static_cast<size_t>(2));  // a.ppm und new.wav
    CHECK(has(set.skipped, "needs engine 99"));
    CHECK(has(set.skipped, "missing: folder missing"));
    CHECK(has(set.skipped, "text line without"));
    CHECK(has(set.skipped, "unknown column nonsense"));
    CHECK(has(set.skipped, "not a number: abc"));
    std::vector<std::string> conflicts;
    conflicts.reserve(set.conflicts.size());
    for (const mods::ModConflict& c : set.conflicts) conflicts.push_back(c.what + " " + c.winner + ">" + c.loser);
    CHECK(has(conflicts, "textures/a.ppm top>low"));
    CHECK(has(conflicts, "text line 7 top>low"));
    CHECK(has(conflicts, "st_db_attr 16 HP top>low"));

    files::FileSystem fs(game);
    mods::apply_mods(set, fs);
    CHECK_EQ(*fs.read_text("Textures/A.PPM"), std::string("top"));
    CHECK_EQ(*fs.read_text("sound/new.wav"), std::string("new"));
    CHECK_EQ(*fs.read_text("platoons/inplay.plt"), std::string("save"));  // Stände des Spielers
    const std::string table = *fs.read_text("units/st_db_attr.txt");
    CHECK(table.find(" 16   4  0 0 0 5 10 50 0 0 0 0 321 ") != std::string::npos);
    CHECK(table.find(" 17   4  0 0 0 5 10 50 0 0 0 0 200 0 0 6.5 ") != std::string::npos);
    CHECK(has(set.skipped, "no row for type 99"));
    // Der Spielordner bleibt wie er war.
    CHECK_EQ(*files::FileSystem(game).read_text("units/st_db_attr.txt"), std::string(kTable));
}

TEST("mods: Launcher-Liste, Reihenfolge und Speichern") {
    const std::string mods_dir = test::temp_dir("mods_list");
    put(mods_dir, "b/mod.ini", "[mod]\r\nname = Bee\r\nversion = 2\r\nauthor = me\r\ndescription = d\r\n");
    put(mods_dir, "a/x.txt", "x");
    put(mods_dir, "c/mod.ini", "[mod]\r\nscript = main.lua\r\napi = 2\r\n");
    put(mods_dir, "load_order.txt", "# b\r\ngone\r\n");
    auto list = mods::scan_mods(mods_dir);
    REQUIRE(list.size() == 3);
    CHECK_EQ(list[0].name, std::string("Bee"));
    CHECK(!list[0].enabled);
    CHECK_EQ(list[1].name, std::string("a"));
    CHECK(!list[2].participates);  // api 2 ist neuer als die Engine
    list[1].enabled = true;
    CHECK_EQ(mods::move_mod(list, 1, -5), static_cast<size_t>(0));
    REQUIRE(mods::save_load_order(mods_dir, list));
    const auto again = mods::scan_mods(mods_dir);
    REQUIRE(again.size() == 3);
    CHECK_EQ(again[0].folder, std::string("a"));
    CHECK(again[0].enabled);
    CHECK(!again[1].enabled);
}

namespace {

// Zwei Einheiten (eigene und fremde) und die Skripte eines Mods.
struct LuaRig {
    game::units::UnitList units;
    game::EventQueue events;
    mission::DirectCommandSink commands{units, &events};
    game::units::UnitId own = 0, bug = 0;
    game::units::PlatoonSoldiers soldiers;

    LuaRig() {
        game::units::Unit u;
        u.type = 1;
        u.health = 50;
        u.max_health = 100;
        u.flags = game::units::UnitStrikeTeam;
        own = units.add(u);
        u.side = game::units::Side::Computer;
        u.kind = game::units::UnitKind::Bug;
        u.flags = 0;
        bug = units.add(u);
    }
    mods::ModScripts load(const std::string& source) {
        mods::ModSet set;
        mods::ModInfo info;
        info.name = "test";
        info.script = "main.lua";
        info.script_ok = true;
        info.source = source;
        set.mods.push_back(std::move(info));
        return mods::ModScripts(set, {units, commands, "C1M1A", {}, {}, &soldiers}, 1);
    }
};

}  // namespace

TEST("mods: Lua-Ereignisse, Spielzustand, Befehle und Zeichnen") {
    LuaRig rig;
    auto scripts = rig.load(R"lua(
        engine.register_handler("on_mission_start", function(level) engine.log("start " .. level) end)
        engine.register_handler("on_unit_killed", function(id, by, type) engine.log("killed", id, by, type) end)
        engine.register_handler("on_key", function(name) engine.log("key " .. name) end)
        engine.register_handler("on_mission_end", function(outcome) engine.log("end " .. outcome) end)
        engine.register_handler("on_tick", function(tick)
            for i = 1, unit.count() do
                local id = unit.id(i)
                if unit.side(id) == "human" then
                    engine.log("heal", unit.heal(id, 1000), "hurt", unit.hurt(id, 1000), unit.health(id))
                    ui.text(10, 20, "hp " .. unit.kind(id))
                    ui.bar(1, 2, 30, 4, 2.0)
                    engine.log("move", unit.move(id, 3, 4))
                else
                    engine.log("foreign move", unit.move(id, 3, 4), unit.health(999), unit.screen_x(id))
                end
            end
        end)
    )lua");
    REQUIRE(scripts.running() == 1);
    scripts.mission_start();
    rig.events.begin_tick(1);
    rig.events.push(game::EventKind::UnitKilled, rig.bug, rig.own, 16);
    scripts.after_tick(rig.events, 1);
    scripts.key("F5");
    scripts.mission_end("won");
    for (const std::string& m : scripts.messages()) test::fail(__FILE__, __LINE__, m);
    CHECK(has(scripts.output(), "start C1M1A"));
    CHECK(has(scripts.output(), "killed\t2\t1\t16"));
    CHECK(has(scripts.output(), "heal\t50.0\thurt\t99.0\t1.0"));  // Schaden tötet nie
    CHECK(has(scripts.output(), "move\ttrue"));
    CHECK(has(scripts.output(), "foreign move\ttrue\tnil\tnil"));  // bugs take orders of either side
    CHECK(has(scripts.output(), "key F5"));
    CHECK(has(scripts.output(), "end won"));
    CHECK(rig.units.find(rig.own)->order.kind == game::units::OrderKind::Move);
    CHECK(rig.units.find(rig.bug)->order.kind == game::units::OrderKind::Move);
    REQUIRE(scripts.draws().size() == 2);
    CHECK_EQ(scripts.draws()[0].text, std::string("hp soldier"));
    CHECK_NEAR(scripts.draws()[1].fraction, 1.0, 1e-6);
}

TEST("mods: ein Mod mit Fehler oder Endlosschleife wird gestoppt") {
    LuaRig rig;
    auto loop = rig.load("while true do end");
    CHECK_EQ(loop.running(), static_cast<size_t>(0));
    CHECK(has(loop.messages(), "instruction limit"));
    auto typo = rig.load("engine.register_handler('on_tik', function() end)");
    CHECK_EQ(typo.stopped(), static_cast<size_t>(1));
    auto io = rig.load("assert(io == nil and os == nil and require == nil and math.random == nil)");
    CHECK_EQ(io.running(), static_cast<size_t>(1));
}

TEST("mods: Beispiel-Mod läuft und zeichnet einen Balken je Gegner im Bild") {
    const files::FileSystem repo(test::repo_dir());
    const auto source = repo.read_text("docs/examples/health-bars/main.lua");
    REQUIRE(source.has_value());
    LuaRig rig;
    mods::ModSet set;
    mods::ModInfo info;
    info.name = "health-bars";
    info.script = "main.lua";
    info.script_ok = true;
    info.source = *source;
    set.mods.push_back(std::move(info));
    const auto screen = [](vec3) -> std::optional<std::pair<int, int>> { return std::pair<int, int>{100, 50}; };
    mods::ModScripts scripts(set, {rig.units, rig.commands, "C1M1A", screen, {}, nullptr}, 1);
    scripts.after_tick(rig.events, 1);
    CHECK(scripts.messages().empty());
    CHECK_EQ(scripts.draws().size(), static_cast<size_t>(1));
    const auto ini = repo.read_text("docs/examples/health-bars/mod.ini");
    REQUIRE(ini.has_value());
    CHECK(ini->find("api = 1") != std::string::npos);
}

TEST("mods: healing, repair, equipment use and mission result reach Lua once each") {
    LuaRig rig;
    auto scripts = rig.load(R"lua(
        engine.register_handler("on_unit_healed", function(id, by, points) engine.log("healed", id, by, points) end)
        engine.register_handler("on_unit_repaired", function(id, by, points) engine.log("repaired", id, by, points) end)
        engine.register_handler("on_equipment_used", function(id, item) engine.log("used", id, item) end)
        engine.register_handler("on_mission_end", function(outcome, lost, kills) engine.log("end", outcome, lost, kills) end)
    )lua");
    rig.events.begin_tick(1);
    game::GameEvent e;
    e.kind = game::EventKind::UnitHealed;
    e.unit = rig.own;
    e.other = rig.bug;
    e.value = 12.5f;
    rig.events.push(e);
    e.kind = game::EventKind::UnitRepaired;
    e.value = 4.0f;
    rig.events.push(e);
    rig.events.push(game::EventKind::TechUsed, rig.own, game::units::kNoUnit, 195);
    scripts.after_tick(rig.events, 1);
    scripts.after_tick(rig.events, 2);  // nothing is delivered twice
    scripts.mission_end("won", 2, 31);
    CHECK(scripts.messages().empty());
    REQUIRE(scripts.output().size() == 4);
    CHECK(has(scripts.output(), "healed\t1\t2\t12.5"));
    CHECK(has(scripts.output(), "repaired\t1\t2\t4.0"));
    CHECK(has(scripts.output(), "used\t1\t195"));
    CHECK(has(scripts.output(), "end\twon\t2\t31"));
}

TEST("mods: soldier.* reads the platoon record of the unit") {
    LuaRig rig;
    game::units::Soldier s;
    s.rank = 3;
    s.level = 17;
    s.experience = 1234;
    s.kills = 22;
    s.missions = 5;
    s.awards[3] = 1;
    s.equipment[game::units::kTech0] = 195;
    rig.soldiers[36] = s;
    rig.units.find(rig.own)->platoon_slot = 36;
    auto scripts = rig.load(R"lua(
        engine.register_handler("on_tick", function()
            local me, bug = unit.id(1), unit.id(2)
            engine.log(soldier.rank(me), soldier.level(me), soldier.experience(me), soldier.kills(me), soldier.missions(me))
            engine.log(soldier.award(me, 4), soldier.award(me, 1), soldier.award(me, 9))
            engine.log(soldier.equipment(me, 3), soldier.equipment(me, 1), soldier.equipment(me, 0))
            engine.log(soldier.rank(bug), soldier.rank(999))
        end)
    )lua");
    scripts.after_tick(rig.events, 1);
    CHECK(scripts.messages().empty());
    CHECK(has(scripts.output(), "3\t17\t1234\t22\t5"));
    CHECK(has(scripts.output(), "1\t0\tnil"));
    CHECK(has(scripts.output(), "195\tnil\tnil"));
    CHECK(has(scripts.output(), "nil\tnil"));
}

// Jeder Name der Schnittstelle steht in docs/modding.md (Handbuch 36: nur erweitern, nie still ändern).
TEST("mods: Schnittstelle steht in docs/modding.md") {
    const files::FileSystem repo(test::repo_dir());
    const auto doc = repo.read_text("docs/modding.md");
    REQUIRE(doc.has_value());
    for (const std::string& name : mods::mod_api_names())
        if (doc->find("`" + name + "(") == std::string::npos) test::fail(__FILE__, __LINE__, "fehlt: " + name);
    for (const char* event : mods::kModEvents)
        if (doc->find("`" + std::string(event) + "`") == std::string::npos)
            test::fail(__FILE__, __LINE__, std::string("fehlt: ") + event);
    for (const std::string& name : mods::menu_api_names())
        if (doc->find("`" + name + "(") == std::string::npos) test::fail(__FILE__, __LINE__, "fehlt: " + name);
    for (const char* event : mods::kMenuEvents)
        if (doc->find("`" + std::string(event) + "`") == std::string::npos)
            test::fail(__FILE__, __LINE__, std::string("fehlt: ") + event);
    for (const char* key : {"name", "version", "author", "description", "min_engine", "script", "api"})
        CHECK(doc->find("\n" + std::string(key) + " = ") != std::string::npos);
    for (const char* key : {"platoon", "strike_team", "specialists", "squads", "troopers"})
        CHECK(doc->find("\n" + std::string(key) + " = ") != std::string::npos);
    CHECK(doc->find("Lua API version: " + std::string(mods::kLuaApiVersion)) != std::string::npos);
    CHECK(doc->find("Engine mod version: " + std::string(mods::kEngineVersion)) != std::string::npos);
}

TEST("mods: unit.modify holds for its time, then the value is as before") {
    LuaRig rig;
    auto scripts = rig.load(R"lua(
        engine.register_handler("on_tick", function(tick)
            local me = unit.id(1)
            if tick == 1 then
                engine.log("set", unit.modify(me, "accuracy", 2, 1), unit.modify(me, "speed", 99, 1e9))
                engine.log("dead", unit.modify(999, "accuracy", 2, 1))
            end
            if tick == 30 or tick == 31 then engine.log(tick, unit.modifier(me, "accuracy"), unit.modifier(me, "speed")) end
        end)
    )lua");
    for (uint64_t t = 1; t <= 31; ++t) scripts.after_tick(rig.events, t);
    CHECK(scripts.messages().empty());
    CHECK(has(scripts.output(), "set\ttrue\ttrue"));
    CHECK(has(scripts.output(), "dead\tfalse"));
    CHECK(has(scripts.output(), "30\t2.0\t10.0"));  // factors are capped
    CHECK(has(scripts.output(), "31\t1.0\t10.0"));
    auto typo = rig.load("engine.register_handler('on_tick', function() unit.modify(1, 'aim', 2, 1) end)");
    typo.after_tick(rig.events, 1);
    CHECK(has(typo.messages(), "argument 2 must be"));
}

TEST("mods: the leadership example helps the soldiers near the leader until they walk away") {
    const files::FileSystem repo(test::repo_dir());
    const auto source = repo.read_text("docs/examples/leadership/main.lua");
    REQUIRE(source.has_value());
    LuaRig rig;
    game::units::Soldier s;
    s.rank = 5;
    rig.soldiers[36] = s;
    s.rank = 1;
    rig.soldiers[37] = s;
    rig.units.find(rig.own)->platoon_slot = 36;
    game::units::Unit second = *rig.units.find(rig.own);
    second.platoon_slot = 37;
    second.position = {5, 0, 0};
    const game::units::UnitId private_id = rig.units.add(second);
    auto scripts = rig.load(*source);
    const auto accuracy = [&](game::units::UnitId id) {
        return rig.units.find(id)->factors.of(game::units::UnitStat::Accuracy);
    };
    uint64_t tick = 0;
    while (tick < 60) scripts.after_tick(rig.events, ++tick);
    CHECK(scripts.messages().empty());
    CHECK_NEAR(accuracy(private_id), 1.25, 1e-6);
    CHECK_NEAR(rig.units.find(private_id)->factors.of(game::units::UnitStat::DamageTaken), 0.8, 1e-6);
    CHECK_NEAR(accuracy(rig.own), 1.0, 1e-6);  // the leader gets none
    rig.units.find(private_id)->position = {50, 0, 0};
    while (tick < 120) scripts.after_tick(rig.events, ++tick);
    CHECK_NEAR(accuracy(private_id), 1.0, 1e-6);
}

TEST("mods: tables/support.csv and support.* for air strikes and medevacs") {
    const std::string mods_dir = test::temp_dir("mods_support");
    put(mods_dir, "a/tables/support.csv", "level,medevacs,air_strikes\r\n*,4,\r\nc1m2,,2\r\nC1M3,100,x\r\n");
    put(mods_dir, "load_order.txt", "a\r\n");
    const mods::ModSet set = mods::load_mods(mods_dir, "eng");
    const mods::SupportCounts m2 = mods::support_for(set, "C1M2");
    CHECK_EQ(m2.air_strikes.value_or(-1), 2);
    CHECK_EQ(m2.medevacs.value_or(-1), 4);
    CHECK(!mods::support_for(set, "C1M3").air_strikes.has_value());
    CHECK_EQ(mods::support_for(set, "C1M3").medevacs.value_or(-1), 4);
    CHECK_EQ(set.skipped.size(), static_cast<size_t>(2));

    LuaRig rig;
    mods::ModSet lua;
    mods::ModInfo info;
    info.name = "test";
    info.script = "main.lua";
    info.script_ok = true;
    info.source = R"lua(
        engine.register_handler("on_tick", function()
            engine.log(support.airstrikes(), support.medevacs(), support.airstrike(3, 4), support.airstrike(3, 4, 1),
                       support.medevac(2), support.medevac(0))
        end)
    )lua";
    lua.mods.push_back(std::move(info));
    mods::ModMission mission{rig.units, rig.commands, "C1M2", {}, {}, nullptr, {}};
    mission.support.air_strikes_left = [] { return 2; };
    mission.support.air_strike = [](game::units::UnitId caller, float x, float y) {
        return caller == 0 && x == 3.0f && y == 4.0f;
    };
    mission.support.medevac = [](game::units::UnitId body) { return body == 2; };
    mods::ModScripts scripts(lua, mission, 1);
    scripts.after_tick(rig.events, 1);
    CHECK(scripts.messages().empty());
    CHECK(has(scripts.output(), "2\t0\ttrue\tfalse\ttrue\tfalse"));
}
