// Routen für den Autopiloten (app/route.h): erlaubte Verben, abgewiesene Verben, Hilfen, gap, PLAY_FROM und PLAY_TO,
// Spielstand nach jedem Abschnitt. Ohne Spieldaten und ohne Fenster.
#include "test.h"

#include "app/route.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace route = restta::app::route;
using restta::app::HelpKind;

namespace {

using Strings = std::vector<std::string>;

route::Plan plan_of(const std::vector<route::Source>& sources, const route::Options& options = {}) {
    return route::make_plan(sources, options);
}

route::Plan one(const std::string& text) {
    return plan_of({{"01_x", text}});
}

bool contains(const Strings& lines, const std::string& line) {
    return std::find(lines.begin(), lines.end(), line) != lines.end();
}

int count_of(const Strings& lines, const std::string& line) {
    return static_cast<int>(std::count(lines.begin(), lines.end(), line));
}

// Zeilen eines Abschnitts: hinter "step NAME" bis vor die Marke "route: ende NAME" bzw. das Ende des Skripts.
Strings body_of(const route::Plan& p, const std::string& name) {
    Strings out;
    bool in = false;
    for (const std::string& l : p.script) {
        if (l == "step " + name) {
            in = true;
            continue;
        }
        if (in && l == "echo \"route: ende " + name + "\"") break;
        if (in) out.push_back(l);
    }
    return out;
}

void check_rejected(const std::string& line, const std::string& reason_part = "") {
    const route::Plan p = one(line + "\n");
    if (p.ok()) {
        test::fail(__FILE__, __LINE__, "nicht abgewiesen: " + line);
        return;
    }
    CHECK_EQ(p.errors.front().where, std::string("01_x:1"));
    CHECK(p.script.empty());
    if (!reason_part.empty() && p.errors.front().message.find(reason_part) == std::string::npos)
        test::fail(__FILE__, __LINE__, "Grund '" + p.errors.front().message + "' nennt nicht '" + reason_part + "'");
}

}  // namespace

TEST("app: Route, erlaubte Verben werden gelesen und in Befehle der Debug-Schnittstelle übersetzt") {
    const route::Plan p =
        one("# Kommentar\n"
            "click NewGame\n"
            "click world:594.3,145.3 right\n"
            "click unit:Reid\n"
            "click 389,445 left\n"
            "drag 395,40 395,366 right 5\n"
            "key Space\n"
            "key KpPlus 3\n"
            "select team\n"
            "select squad:2\n"
            "move 576,456 5\n"
            "attack 296.5,376\n"
            "formation 7\n"
            "behaviour berserk\n"
            "weapon 2\n"
            "hold\n"
            "stop\n"
            "waitticks 60\n"
            "waitfor ui LaunchTeam 600\n"
            "waitfor text \"Mission Briefing\" 300\n"
            "expect log \"SUCCESS\" 3000\n"
            "step Mission 2\n"
            "shot c1m2-start\n"
            "echo Hallo Welt\n");
    REQUIRE(p.ok());
    const Strings want = {"click NewGame",
                          "click world:594.3,145.3 right",
                          "click unit:Reid",
                          "click 389,445",
                          "drag 395,40 395,366 right 5",
                          "key Space",
                          "key KpPlus 3",
                          "select team",
                          "select squad:2",
                          "order move 576,456 5",
                          "order attack 296.5,376",
                          "order formation 7",
                          "order behaviour berserk",
                          "order weapon 2",
                          "order hold",
                          "order stop",
                          "waitticks 60",
                          "waitfor ui LaunchTeam 600",
                          "waitfor text \"Mission Briefing\" 300",
                          "waitfor log \"SUCCESS\" 3000",
                          "step Mission 2",
                          "shot c1m2-start",
                          "echo \"Hallo Welt\""};
    CHECK(body_of(p, "01_x") == want);
    CHECK_EQ(p.helps.count(), 0);  // nichts davon ist eine Hilfe, auch die Prüfung am Ende nicht
    CHECK(p.script.back() == "quit 0");
    CHECK(contains(p.script, "echo \"route: fertig\""));
}

TEST("app: Route, field:N klickt das N-te Eingabefeld, ohne Kennung des Programms und ohne Hilfe") {
    const route::Plan p = one("waitfor ui field:2 300\nclick field:2\ntype \"rico\"\nclick 0x19\n");
    REQUIRE(p.ok());
    CHECK((body_of(p, "01_x") ==
           Strings{"waitfor ui field:2 300", "click field:2", "key R", "key I", "key C", "key O", "click 0x19"}));
    CHECK_EQ(p.helps.count(), 1);  // nur die Kennung 0x19 zählt, field:2 nicht
    CHECK(p.helps.items()[0].what.find("click 0x19") == 0);
    check_rejected("click field:0", "field:N");
    check_rejected("click field:10", "field:N");
    check_rejected("click field:x", "field:N");
    check_rejected("waitfor ui field:0");
    check_rejected("drag field:1 10,10", "Punkte");  // ein Feld ist kein Ziel zum Ziehen
}

TEST("app: Route, item:NAME klickt einen Gegenstand der Ausrüstungsseite nach dem Namen seines Symbols, ohne Hilfe") {
    const route::Plan p = one("click s2\nclick item:SUIT_SCOUT_2\nclick item:WEAPON_MISSILE_0\nclick eqi1\n");
    REQUIRE(p.ok());
    CHECK((body_of(p, "01_x") ==
           Strings{"click s2", "click item:SUIT_SCOUT_2", "click item:WEAPON_MISSILE_0", "click eqi1"}));
    CHECK_EQ(p.helps.count(), 0);
    check_rejected("click item:", "item:NAME");
    check_rejected("click item:2x", "item:NAME");
    check_rejected("click item:A-B", "item:NAME");
    check_rejected("drag item:SUIT_SCOUT_2 10,10", "Punkte");  // ein Gegenstand wird angeklickt, nicht gezogen
}

TEST("app: Route, type schreibt Buchstaben, Ziffern und Leerzeichen als Tasten") {
    const route::Plan p = one("type \"Ab 1\"\n");
    REQUIRE(p.ok());
    CHECK((body_of(p, "01_x") == Strings{"key A", "key B", "key Space", "key 1"}));
    check_rejected("type \"a-b\"", "nur Buchstaben");
    check_rejected("type", "type");
}

TEST("app: Route, jedes Verb, das ein Spieler nicht hat, wird abgewiesen") {
    // Verben der Debug-Schnittstelle und des Autopiloten.
    for (const char* line : {"state",
                             "units",
                             "objectives",
                             "nodes",
                             "team",
                             "nearest bug",
                             "campaign",
                             "frontend",
                             "result",
                             "retrieval",
                             "ui",
                             "texts",
                             "stats",
                             "helps",
                             "order move 1,2",
                             "teleport unit:1 1,2",
                             "god on",
                             "give x",
                             "set x 1",
                             "waitcmd \"objectives\" \"c1m2_löcher: 4\"",
                             "quit 0",
                             "repeat 3",
                             "while cmd \"a\" \"b\"",
                             "if cmd \"state\" \"x\"",
                             "else",
                             "end"})
        check_rejected(line, "kein Verb eines Spielers");
    // Unbekanntes Verb nennt die erlaubten.
    check_rejected("dance", "unbekanntes Verb");
    check_rejected("dance", "click");
}

TEST("app: Route, verbotene Argumente in erlaubten Verben") {
    check_rejected("click label:2", "Daten");
    check_rejected("click unit:14", "unit:NAME");
    check_rejected("click nearest:bug", "Daten");
    check_rejected("click world:1", "world:");
    check_rejected("click");
    check_rejected("click A B C");
    check_rejected("click NewGame middle", "left oder right");
    check_rejected("drag NewGame 10,10", "Punkte");
    check_rejected("drag 1,2 3,4 sideways");
    check_rejected("select unit:14", "Namen der Daten");
    check_rejected("select label:hole");
    check_rejected("select squad:0");
    check_rejected("attack label:2", "Daten");
    check_rejected("attack unit:3");
    check_rejected("attack nearest:soldier");
    check_rejected("move label:3");
    check_rejected("move 1,2 9", "Formation");
    check_rejected("formation 8", "Formation");
    check_rejected("behaviour wild");
    check_rejected("weapon 3");
    check_rejected("waitfor");
    check_rejected("waitfor picture \"x\"", "kennt text und ui");
    check_rejected("waitfor ui \"zwei Worte\"");
    check_rejected("waitfor text \"x\" 0");
    check_rejected("expect state \"x\"");
    check_rejected("key Gibtsnicht", "unbekannte Taste");
    check_rejected("key Space 0");
    check_rejected("waitticks -1");
    check_rejected("wait 1");  // counts frames outside speed mode
    check_rejected("step Größe", "ASCII");
    check_rejected("hold now");
}

TEST("app: Route, mehrere Fehler stehen mit Abschnitt und Zeile da, das Skript bleibt leer") {
    const route::Plan p =
        plan_of({{"01_a", "click A\nstate\n"}, {"02_b", "waitticks 1\nteleport unit:1 1,2\ngod on\n"}});
    CHECK(!p.ok());
    CHECK_EQ(p.errors.size(), 3u);
    CHECK_EQ(p.errors[0].where, std::string("01_a:2"));
    CHECK_EQ(p.errors[1].where, std::string("02_b:2"));
    CHECK_EQ(p.errors[2].where, std::string("02_b:3"));
    CHECK(p.script.empty());
    CHECK(p.sections.empty());
}

TEST("app: Route, Hilfen werden gezählt, je Zeile eine") {
    const route::Plan p =
        one("click 0x19\n"  // Zeile 1: Kennung statt Name
            "waitfor state \"bildschirmblende: aus\" 300\n"
            "waitfor state \"bildschirmblende: aus\" 300\n"  // gleicher Text, andere Zeile: zählt noch einmal
            "waitfor log \"Ladebildschirm aus\"\n"
            "attack nearest:bughole\n"
            "expect log \"SUCCESS\"\n"  // Prüfung, keine Hilfe
            "click NP_OK\n");
    REQUIRE(p.ok());
    CHECK_EQ(p.helps.count(), 5);
    CHECK_EQ(p.helps.count(HelpKind::Insight), 5);
    CHECK_EQ(p.helps.summary(), std::string("Hilfen: 5 (Zustandswissen 5)"));
    CHECK(p.helps.items()[0].what.find("click 0x19") == 0);
    CHECK(p.helps.items()[0].what.find("(01_x:1)") != std::string::npos);
    CHECK(p.helps.items()[2].what.find("(01_x:3)") != std::string::npos);
    CHECK(p.helps.items()[4].what.find("attack nearest:bughole") == 0);
    // Die übersetzten Zeilen sind trotzdem da.
    CHECK(contains(p.script, "waitfor state \"bildschirmblende: aus\" 300"));
    CHECK(contains(p.script, "order attack nearest:bughole"));
}

TEST("app: Route, hilfenfreie Route zählt null") {
    const route::Plan p = one("click NewGame\nwaitfor ui NP_Cancel 300\nwaitticks 5\nkey R\n");
    REQUIRE(p.ok());
    CHECK_EQ(p.helps.count(), 0);
    CHECK_EQ(p.helps.summary(), std::string("Hilfen: 0"));
}

TEST("app: Route, gap beendet den Lauf mit eigenem Code, Zeilen dahinter gelten nur in der Probe") {
    const std::vector<route::Source> src = {
        {"01_a", "click A\n"},
        {"02_b", "click B\ngap Marsch: Ankunft nur über Zustand erkennbar\nwaitfor log \"x\"\nclick C\n"},
        {"03_c", "click D\n"}};
    const route::Plan p = plan_of(src);
    REQUIRE(p.ok());
    CHECK((p.sections == Strings{"01_a", "02_b"}));
    CHECK_EQ(p.gap, std::string("02_b: Marsch: Ankunft nur über Zustand erkennbar"));
    CHECK((body_of(p, "02_b") == Strings{"click B",
                                         "echo \"route: gap 02_b: Marsch: Ankunft nur über Zustand erkennbar\"",
                                         "route_state keep", "quit 20"}));
    CHECK(p.script.back() == "quit 20");
    CHECK(!contains(p.script, "click C"));
    CHECK(!contains(p.script, "click D"));
    CHECK(!contains(p.script, "quit 0"));
    CHECK_EQ(p.helps.count(), 0);  // die Zeile hinter gap wird nicht gespielt, ihre Hilfe zählt nicht
    // Vor der Lücke legt der Lauf einen Spielstand ab, in der Lücke nicht.
    CHECK(contains(p.script, "click LS_SAVE_OK"));
    CHECK_EQ(count_of(p.script, "click LS_SAVE_OK"), 1);
    CHECK_EQ(route::kExitGap, 20);
}

TEST("app: Route, Probe der Lücken: läuft der Abschnitt durch, ist das ein eigener Code") {
    const std::vector<route::Source> src = {{"01_a", "click B\ngap Weg fehlt\nwaitfor log \"x\"\nclick C\n"},
                                            {"02_b", "click D\n"}};
    route::Options o;
    o.probe_gaps = true;
    const route::Plan p = plan_of(src, o);
    REQUIRE(p.ok());
    CHECK((body_of(p, "01_a") == Strings{"click B", "echo \"route: probe 01_a: Weg fehlt\"", "waitfor log \"x\"",
                                         "click C", "echo \"route: gap geschlossen 01_a: Weg fehlt\"", "quit 21"}));
    CHECK(p.gap.empty());
    CHECK_EQ(p.helps.count(), 1);  // in der Probe zählen auch die Zeilen hinter gap
    CHECK_EQ(route::kExitGapClosed, 21);
}

TEST("app: Route, Probe ohne Zeilen hinter gap bleibt eine bekannte Lücke") {
    route::Options o;
    o.probe_gaps = true;
    const route::Plan p = plan_of({{"01_a", "click B\ngap Weg fehlt\n"}}, o);
    REQUIRE(p.ok());
    CHECK(p.script.back() == "quit 20");
    CHECK_EQ(p.gap, std::string("01_a: Weg fehlt"));
}

TEST("app: Route, gap: Fehler hinter der Lücke und falsche Formen fallen auf") {
    CHECK(!one("click A\ngap Lücke\nstate\n").ok());  // abgewiesen wird auch, was nur die Probe spielt
    CHECK(!one("gap\n").ok());
    CHECK(!one("gap Eins\ngap Zwei\n").ok());
    CHECK(!one("save on\n").ok());
    CHECK(!one("save\n").ok());
}

TEST("app: Route, nach jedem Abschnitt außer dem letzten ein Spielstand, der sofort wieder geladen wird") {
    const std::vector<route::Source> src = {{"01_a", "click A\n"}, {"02_b", "click B\n"}, {"03_c", "click C\n"}};
    const route::Plan p = plan_of(src);
    REQUIRE(p.ok());
    CHECK_EQ(count_of(p.script, "click LS_SAVE_OK"), 2);
    CHECK_EQ(count_of(p.script, "click LS_LOAD_OK"), 2);
    CHECK(p.script.back() == "quit 0");
    // Aufbau des ersten Blocks (Platz 1 nach 01_a): Übersicht c4, Platz, Name S01 über Tasten, zurück ins Hauptmenü,
    // laden, wieder in der Übersicht.
    const auto from = std::find(p.script.begin(), p.script.end(), "echo \"route: ende 01_a\"");
    const auto to = std::find(from, p.script.end(), "waitfor ui c5 600");
    REQUIRE(from != p.script.end() && to != p.script.end());
    const Strings block(from, to + 1);
    CHECK(contains(block, "waitfor ui c4 600"));
    CHECK(contains(block, "key S"));
    CHECK(contains(block, "key 0"));
    CHECK(contains(block, "key 1"));
    CHECK_EQ(count_of(block, "key Backspace"), 8);
    CHECK_EQ(count_of(block, "click LS_1"), 2);  // ablegen und laden
    CHECK(contains(block, "click c6"));
    CHECK(contains(block, "click LoadGame"));
    CHECK_EQ(body_of(p, "01_a").size(), 1u);
    // Reihenfolge im ersten Block: ablegen vor Hauptmenü vor Laden.
    const auto at = [&](const std::string& l) { return std::find(block.begin(), block.end(), l) - block.begin(); };
    CHECK(at("click c4") < at("click LS_SAVE_OK"));
    CHECK(at("click LS_SAVE_OK") < at("click c6"));
    CHECK(at("click c6") < at("click LoadGame"));
    CHECK(at("click LoadGame") < at("click LS_LOAD_OK"));
}

TEST("app: Route, save off lässt den Spielstand nach dem Abschnitt weg") {
    const route::Plan p = plan_of({{"01_a", "save off\nclick A\n"}, {"02_b", "click B\n"}, {"03_c", "click C\n"}});
    REQUIRE(p.ok());
    CHECK_EQ(count_of(p.script, "click LS_SAVE_OK"), 1);
    CHECK(!contains(p.script, "click LS_1"));
}

TEST("app: Route, Plätze der Spielstände drehen sich") {
    CHECK_EQ(route::save_slot(1), 1);
    CHECK_EQ(route::save_slot(10), 10);
    CHECK_EQ(route::save_slot(11), 1);
    CHECK_EQ(route::save_slot(25), 5);
    CHECK_EQ(route::save_slot(0), 1);
}

TEST("app: Route, RESTTA_PLAY_FROM und RESTTA_PLAY_TO wählen Abschnitte nach Nummer, Name oder Titel") {
    const std::vector<route::Source> src = {
        {"03_c", "click C\n"}, {"01_a", "click A\n"}, {"04_d", "click D\n"}, {"02_b", "click B\n"}};
    // Ohne Angabe: alle, nach dem Namen geordnet, auch wenn die Quellen anders kommen.
    CHECK((plan_of(src).sections == Strings{"01_a", "02_b", "03_c", "04_d"}));
    route::Options o;
    o.from = "02";
    o.to = "03_c";
    CHECK((plan_of(src, o).sections == Strings{"02_b", "03_c"}));
    o.from = "3";
    o.to = "c";  // Titel ohne Nummer
    CHECK((plan_of(src, o).sections == Strings{"03_c"}));
    o.from = "";
    o.to = "02_b";
    const route::Plan to = plan_of(src, o);
    CHECK((to.sections == Strings{"01_a", "02_b"}));
    CHECK_EQ(to.helps.count(), 0);  // kein Einstieg, keine Hilfe
    CHECK_EQ(count_of(to.script, "click LS_SAVE_OK"),
             2);  // nach 02 geht es weiter: ablegen für einen späteren Einstieg
    CHECK(to.script.back() == "quit 0");
}

TEST("app: Route, der Einstieg lädt den Spielstand des Vorgängers und zählt als Direktstart") {
    const std::vector<route::Source> src = {{"01_a", "click A\n"}, {"02_b", "click B\n"}, {"03_c", "click C\n"}};
    route::Options o;
    o.from = "03";
    const route::Plan p = plan_of(src, o);
    REQUIRE(p.ok());
    CHECK((p.sections == Strings{"03_c"}));
    CHECK_EQ(p.helps.count(HelpKind::DirectStart), 1);
    CHECK(p.helps.items()[0].what.find("03_c") != std::string::npos);
    CHECK(p.helps.items()[0].what.find("-autopilot-from") != std::string::npos);
    // Hauptmenü, Laden von Platz 2 (Vorgänger 02), Übersicht, dann der Abschnitt.
    const auto at = [&](const std::string& l) {
        return std::find(p.script.begin(), p.script.end(), l) - p.script.begin();
    };
    CHECK(at("click LoadGame") < at("click LS_2"));
    CHECK(at("click LS_2") < at("click LS_LOAD_OK"));
    CHECK(at("click LS_LOAD_OK") < at("click C"));
    CHECK(!contains(p.script, "click A"));
    CHECK(!contains(p.script, "click B"));
    CHECK_EQ(count_of(p.script, "click LS_SAVE_OK"), 0);  // 03 ist der letzte der ganzen Strecke
    // Der Einstieg im ersten Abschnitt ist keiner.
    route::Options first;
    first.from = "01_a";
    CHECK_EQ(plan_of(src, first).helps.count(), 0);
}

TEST("app: Route, a green run from the start keeps the states, an entry loads one and keeps none") {
    const std::vector<route::Source> src = {
        {"01_a", "click A\n"}, {"02_b", "click B\n"}, {"12_c", "click C\n"}, {"13_d", "gap Weg fehlt\n"}};
    const auto at = [](const Strings& s, const std::string& l) { return std::find(s.begin(), s.end(), l) - s.begin(); };
    const Strings full = plan_of(src).script;
    // Slot 2 twice (02 and 12): the state of 02 is stored before 12 overwrites the slot.
    CHECK(at(full, "route_state store 02_b 2") < at(full, "route_state store 12_c 2"));
    CHECK(at(full, "click LS_SAVE_OK") < at(full, "route_state store 01_a 1"));
    CHECK_EQ(count_of(full, "route_state keep"), 1);
    CHECK(at(full, "route_state keep") == static_cast<std::ptrdiff_t>(full.size()) - 2);  // last before quit 20
    CHECK_EQ(full.back(), std::string("quit 20"));
    route::Options o;
    o.from = "12";
    const Strings part = plan_of(src, o).script;
    CHECK(at(part, "route_state load 02_b 2") < at(part, "click LoadGame"));
    CHECK_EQ(count_of(part, "route_state keep"), 0);
    // A closed gap is red: nothing is kept.
    route::Options probe;
    probe.probe_gaps = true;
    CHECK_EQ(count_of(plan_of({{"01_a", "gap x\nclick A\n"}}, probe).script, "route_state keep"), 0);
    // Without a save of the section before there is no entry.
    CHECK(!plan_of({{"01_a", "save off\n"}, {"02_b", "click B\n"}}, o).ok());
    o.from = "02";
    CHECK(!plan_of({{"01_a", "save off\n"}, {"02_b", "click B\n"}}, o).ok());
    check_rejected("route_state keep");
}

TEST("app: Route, falsche Angaben für PLAY_FROM und PLAY_TO und leere Strecke") {
    const std::vector<route::Source> src = {{"01_a", "click A\n"}, {"02_b", "click B\n"}};
    route::Options o;
    o.from = "07";
    CHECK(!plan_of(src, o).ok());
    o = {};
    o.to = "nirgends";
    CHECK(!plan_of(src, o).ok());
    o = {};
    o.from = "02";
    o.to = "01";
    const route::Plan p = plan_of(src, o);
    CHECK(!p.ok());
    CHECK(p.errors.front().message.find("hinter") != std::string::npos);
    CHECK(!route::make_plan({}, {}).ok());
}

TEST("app: Route, Namen der Abschnitte") {
    for (const char* ok : {"01_menue", "02_c1m2", "10_kapitel-2", "99_a_b"}) CHECK(route::valid_section_name(ok));
    for (const char* bad : {"", "1_a", "a1_b", "01-menue", "01_", "01_Menue", "001_a", "01_a b", "01_ä"})
        CHECK(!route::valid_section_name(bad));
    CHECK_EQ(route::section_number("07_x"), 7);
    CHECK_EQ(route::section_number("x"), -1);
    const route::Plan dup = plan_of({{"01_a", "click A\n"}, {"01_b", "click B\n"}});
    CHECK(!dup.ok());
    CHECK(dup.errors.front().message.find("01_a") != std::string::npos);
    CHECK(!plan_of({{"menue", "click A\n"}}).ok());
}

TEST("app: Route, UTF-8-Kennung, Windows-Zeilenenden und Kommentare am Zeilenende") {
    const route::Plan p =
        one("\xEF\xBB\xBF"
            "click NewGame # Hauptmenü\r\nwaitticks 5\r\n\r\n# nur Kommentar\r\n");
    REQUIRE(p.ok());
    CHECK((body_of(p, "01_x") == Strings{"click NewGame", "waitticks 5"}));
}
