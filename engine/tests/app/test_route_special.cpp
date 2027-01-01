// Verben für Spezialaktionen in Routen (app/route_special.h): Verb wird gelesen, Ziel wird geprüft, die übersetzte
// Zeile stimmt, ein ungültiges Ziel wird abgewiesen. Ohne Spieldaten und ohne Fenster.
#include "test.h"

#include "app/route.h"

#include <string>
#include <utility>
#include <vector>

namespace route = restta::app::route;

namespace {

using Strings = std::vector<std::string>;

// Zeilen des Abschnitts "01_x" hinter "step 01_x" bis vor die Endemarke.
Strings translated(const std::string& text, route::Plan* out = nullptr) {
    route::Plan p = route::make_plan({{"01_x", text}}, {});
    Strings body;
    bool in = false;
    for (const std::string& l : p.script) {
        if (l == "step 01_x") {
            in = true;
            continue;
        }
        if (in && l == "echo \"route: ende 01_x\"") break;
        if (in) body.push_back(l);
    }
    if (out) *out = std::move(p);
    return body;
}

void check_rejected(const std::string& line, const std::string& reason_part = "") {
    const route::Plan p = route::make_plan({{"01_x", line + "\n"}}, {});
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

TEST("app: Route, Heilen und Reparieren drücken H und klicken das Ziel") {
    route::Plan p;
    CHECK(translated("heal unit:Joe\n", &p) == Strings({"key H", "click unit:Joe"}));
    CHECK_EQ(p.helps.count(), 0);
    CHECK(translated("repair world:300.5,120,8\n") == Strings({"key H", "click world:300.5,120,8"}));
    CHECK(translated("heal 300,120\n") == Strings({"key H", "click world:300,120"}));
    check_rejected("heal", "heal unit:NAME");
    check_rejected("heal unit:Joe unit:Ann");
    check_rejected("heal unit:12", "Kennung");  // eine Kennung des Programms sieht ein Spieler nicht
    check_rejected("heal label:3", "Daten");
    check_rejected("heal nearest:bug", "Daten");
    check_rejected("repair NP_OK");  // ein Widget ist kein Ziel auf der Karte
    check_rejected("repair world:x,y");
}

TEST("app: Route, Snipe, Medevac, Luftschlag, Artillerie und Mikroraketen") {
    CHECK(translated("snipe\n") == Strings({"key N"}));  // opens the scope, no click on a target
    CHECK(translated("look unit:Brain\n") == Strings({"look unit:Brain"}));
    CHECK(translated("look 40,-12 5\n") == Strings({"look 40,-12 5"}));
    check_rejected("snipe unit:Joe", "ohne Argumente");
    check_rejected("look unit:12", "Kennung");
    check_rejected("look 1,2 0", "TICKS");
    CHECK(translated("medevac unit:Joe\n") == Strings({"key Ctrl+H", "click unit:Joe"}));
    CHECK(translated("airstrike 700.5,310\n") == Strings({"key Ctrl+A", "click world:700.5,310"}));
    CHECK(translated("airstrike unit:Tanker\n") == Strings({"key Ctrl+A", "click unit:Tanker"}));
    CHECK(translated("artillery world:10,20\n") == Strings({"key F", "click world:10,20"}));
    CHECK(translated("microrockets 10,20\n") == Strings({"key Y", "click world:10,20"}));
    check_rejected("airstrike", "unit:NAME");
}

TEST("app: Route, Minen legen zielt nur auf einen Punkt, Zünden und Tarnung haben kein Ziel") {
    CHECK(translated("mines 120.5,44\n") == Strings({"key L", "click world:120.5,44"}));
    CHECK(translated("mines world:120.5,44,3\n") == Strings({"key L", "click world:120.5,44,3"}));
    check_rejected("mines unit:Joe", "Punkt der Karte");
    check_rejected("mines");
    CHECK(translated("detonate\n") == Strings({"key D"}));
    CHECK(translated("cloak\n") == Strings({"key J"}));
    check_rejected("detonate 1,2", "ohne Argumente");
    check_rejected("cloak unit:Joe", "ohne Argumente");
}

TEST("app: route, spy cam: key E, then flight and turning, no click on a target") {
    CHECK(translated("spycam\n") == Strings({"key E"}));
    CHECK(translated("fly forward 60\n") == Strings({"spycam fly forward 60"}));
    CHECK(translated("fly stop\n") == Strings({"spycam fly stop"}));
    CHECK(translated("pan 500,-20 30\n") == Strings({"spycam turn 500,-20 30"}));
    check_rejected("spycam unit:Joe");
    check_rejected("fly up");
    check_rejected("pan unit:Joe");
}

TEST("app: Route, Nuke: Waffe in die Hand und Angriff; Technik: Knopf tech_N und Klick auf das Ziel") {
    CHECK(translated("nuke 2 640.5,480\n") == Strings({"order weapon 2", "key F", "click world:640.5,480"}));
    CHECK(translated("tech 1 100,200\n") == Strings({"click tech_1", "click world:100,200"}));
    CHECK(translated("tech 2 unit:Joe\n") == Strings({"click tech_2", "click unit:Joe"}));
    CHECK(translated("tech 2\n") == Strings({"click tech_2"}));
    check_rejected("tech 3", "tech 1|2");
    check_rejected("nuke 3 1,2", "weapon");
    check_rejected("nuke 1", "Platz der Waffe");
    check_rejected("tech 1 label:4", "Daten");
    check_rejected("nuke 1 nearest:bug", "Daten");  // the click of a player has no search for a target
}

TEST("app: Route, Transportstein: Formation F6, dann Marsch auf den Stein in dieser Formation") {
    CHECK(translated("transport 410.2,95.5\n") == Strings({"order formation 5", "order move 410.2,95.5 5"}));
    check_rejected("transport", "Weltpunkt");
    check_rejected("transport abc", "move X,Y");
    check_rejected("transport 1,2,3");
}

TEST("app: Route, Beacon ist ein Marsch auf das Landefeld") {
    CHECK(translated("beacon 55.5,60\n") == Strings({"order move 55.5,60"}));
    check_rejected("beacon", "Landeplatzes");
    check_rejected("beacon unit:Joe", "move X,Y");
}

TEST("app: Route, Trupp speichern (Alt+Ziffer) und wählen (Ziffer)") {
    CHECK(translated("squad store 2\n") == Strings({"key Alt+2"}));
    CHECK(translated("squad select 9\n") == Strings({"key 9"}));
    check_rejected("squad store 0", "von 1 bis 9");
    check_rejected("squad store 10", "von 1 bis 9");
    check_rejected("squad dance 3", "squad store");
    check_rejected("squad 3");
    CHECK(translated("select squad:3\n") == Strings({"select squad:3"}));  // das bisherige Verb bleibt
}

TEST("app: Route, Benutzen ist der Linksklick auf das Ziel") {
    CHECK(translated("use unit:Gate\n") == Strings({"click unit:Gate"}));
    CHECK(translated("use world:300,20,5\n") == Strings({"click world:300,20,5"}));
    CHECK(translated("use 300,20\n") == Strings({"click world:300,20"}));
    check_rejected("use", "use unit:NAME");
    check_rejected("use unit:7", "Kennung");
    check_rejected("use label:Door1", "Daten");
}

TEST("app: Route, die Verben der Spezialaktionen stehen in der Meldung des unbekannten Verbs") {
    for (const char* verb :
         {"heal", "repair", "snipe", "mines", "detonate", "cloak", "medevac", "airstrike", "artillery", "microrockets",
          "tech", "nuke", "transport", "beacon", "squad", "use", "pickup", "pick"})
        check_rejected("dance", verb);
}

TEST("app: Route, Aufnehmen ist der Marsch auf den Platz des Gegenstands") {
    CHECK(translated("pickup 210.5,330\n") == Strings({"order move 210.5,330"}));
    check_rejected("pickup", "Gegenstands");
    check_rejected("pickup unit:Joe", "move X,Y");
    check_rejected("pickup 1,2 3,4");
}

TEST("app: Route, pick wählt Figuren nach Namen, die weiteren mit gehaltener Umschalttaste") {
    CHECK(translated("pick unit:Bishop\n") == Strings({"click unit:Bishop"}));
    CHECK(translated("pick unit:Bishop unit:Joe unit:Ann\n") ==
          Strings({"click unit:Bishop", "click unit:Joe shift", "click unit:Ann shift"}));
    CHECK(translated("pick slot_7 slot_6 slot_12\n") ==
          Strings({"click slot_7", "click slot_6 ctrl", "click slot_12 ctrl"}));
    check_rejected("pick", "unit:NAME");
    check_rejected("pick unit:7", "Kennung");  // keine Kennung des Programms
    check_rejected("pick Joe", "unit:NAME");
    check_rejected("pick label:Joe", "unit:NAME");
    check_rejected("pick unit:A unit:B unit:C unit:D unit:E unit:F unit:G unit:H unit:I unit:J unit:K unit:L unit:M",
                   "höchstens 12");
}
