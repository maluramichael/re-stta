// Verben für Spezialaktionen, siehe app/route_special.h. Jede Zeile wird in die Eingaben übersetzt, die der Spieler
// gibt; Ziele prüft die vorhandene Übersetzung von click, die Verben der Route (weapon, attack, formation, move) prüfen
// sich selbst. Es gibt keinen Weg, der Zustand liest oder setzt.
#include "app/route_special.h"

#include "core/files.h"

#include <array>
#include <initializer_list>
#include <string_view>
#include <utility>

namespace restta::app::route {

namespace {

using debug::Args;

constexpr int kFormationTransport = 5;  // F6: Tabelle 0x731(5), Formation 5 (input::Action::HudSlot)
constexpr int kSquadFirst = 1;
constexpr int kSquadLast = 9;
constexpr size_t kPickMax = 12;
constexpr bool kUnquoted = false;  // Debug-Argumente der Verben stehen nie in Anführungszeichen

// Wie ein Spieler zielt: auf eine Figur (unit:NAME) oder einen Punkt der Karte, oder nur auf einen Punkt.
enum class Aim { None, Point, Any };

struct Special {
    std::string_view verb;
    std::string_view key;  // Taste des Sonderbefehls (Name wie key_combo_from_name)
    Aim aim;
};

// Tasten: 0x727(0, b) mit b = Index des Sonderbefehls (hud.b2d, commands_unique; eingabe.md 3.8): H = 0 Heal und 1
// Repair, N = 8 Snipe, L = 6 LayMines, D = 9 DetonateMines, J = 10 Cloak (und 5), Q = 11 PowerShield (und 4), Strg+H =
// 7 Medevac, Strg+A = 13 Airstrike, F = 16 Artillery, Y = 15 MicroRocket, Strg+E = 2 SenseBug, K = 3 ControlMind,
// J = 5 PsychicShadow, E = 14 SpyCam.
constexpr std::array kSpecials = {
    Special{"heal", "H", Aim::Any},         Special{"repair", "H", Aim::Any},
    Special{"snipe", "N", Aim::None},       Special{"spycam", "E", Aim::None},
    Special{"mines", "L", Aim::Point},      Special{"detonate", "D", Aim::None},
    Special{"cloak", "J", Aim::None},       Special{"shield", "Q", Aim::None},
    Special{"medevac", "Ctrl+H", Aim::Any}, Special{"airstrike", "Ctrl+A", Aim::Any},
    Special{"artillery", "F", Aim::Any},    Special{"microrockets", "Y", Aim::Any},
    Special{"sense", "Ctrl+E", Aim::None},  Special{"control", "K", Aim::Any},
    Special{"shadow", "J", Aim::None},
};

void fail(Translation& t, std::string message) {
    t.script.clear();
    t.helps.clear();
    t.error = std::move(message);
}

// Eine Zeile einer anderen Gruppe der Route übersetzen und an t hängen.
bool append(Translation& t, std::string name, std::initializer_list<std::string> words) {
    debug::ParsedLine line;
    line.name = std::move(name);
    for (const std::string& w : words) line.args.push(w, kUnquoted);
    Translation part = translate_line(line);
    if (!part.error.empty()) {
        fail(t, std::move(part.error));
        return false;
    }
    t.script.insert(t.script.end(), part.script.begin(), part.script.end());
    t.helps.insert(t.helps.end(), part.helps.begin(), part.helps.end());
    return true;
}

// Ziel eines Klicks: "unit:NAME", "world:X,Y[,Z]" oder "X,Y" (Meter). Kennungen, Namen aus den Daten und Zielsuche im
// Programm weist die Übersetzung von click ab.
bool click_target(const std::string& word, Aim aim, Translation& t) {
    const bool figure = word.starts_with("unit:");
    if (figure && aim != Aim::Any) {
        fail(t, "dieses Verb zielt auf einen Punkt der Karte (world:X,Y[,Z] oder X,Y), nicht auf eine Figur");
        return false;
    }
    if (word.find(':') != std::string::npos && !figure && !word.starts_with("world:")) {
        fail(t,
             "das Ziel '" + word + "' nennt etwas aus den Daten; ein Spieler zielt auf unit:NAME oder world:X,Y[,Z]");
        return false;
    }
    const std::string target = word.find(':') == std::string::npos ? "world:" + word : word;
    return append(t, "click", {target});
}

// Taste des Sonderbefehls und, je nach Befehl, der Klick auf das Ziel.
void special_verb(const Special& s, const Args& a, Translation& t) {
    const bool aimed = s.aim != Aim::None;
    if (a.size() != (aimed ? 1u : 0u)) {
        fail(t,
             std::string(s.verb) + (aimed ? (s.aim == Aim::Any ? " unit:NAME|world:X,Y[,Z]|X,Y" : " world:X,Y[,Z]|X,Y")
                                          : " ohne Argumente"));
        return;
    }
    if (aimed && !click_target(a[0], s.aim, t)) return;
    t.script.insert(t.script.begin(), "key " + std::string(s.key));
}

// tech 1|2 [TARGET]: tech button tech_1/2 of the current soldier, then the click on the point (nova bomb) or the bug
// hole (nerve gas); a booster needs no target (game/tech.h).
void tech_verb(const Args& a, Translation& t) {
    if (a.empty() || a.size() > 2 || (a[0] != "1" && a[0] != "2"))
        return fail(t, "tech 1|2 [unit:NAME|world:X,Y[,Z]|X,Y]");
    if (!append(t, "click", {"tech_" + a[0]})) return;
    if (a.size() == 2) click_target(a[1], Aim::Any, t);
}

// fly forward|back|stop [TICKS], pan DX,DY [TICKS]: the buttons and the mouse while the spy cam is out.
void camera_verb(std::string_view verb, const Args& a, Translation& t) {
    const bool fly = verb == "fly";
    const bool known = !a.empty() && a.size() <= 2 &&
                       (fly ? a[0] == "forward" || a[0] == "back" || a[0] == "stop"
                            : a[0].find(',') != std::string::npos && a[0].find(':') == std::string::npos);
    if (!known) return fail(t, fly ? "fly forward|back|stop [TICKS]" : "pan DX,DY [TICKS]");
    std::string line = fly ? "spycam fly " : "spycam turn ";
    line += a[0];
    if (a.size() == 2) line += " " + a[1];
    t.script.push_back(std::move(line));
}

// nuke SLOT X,Y: weapon of the slot in hand (button weapon_1/2), then Artillery (key F) and a click at X,Y.
void launch_verb(std::string_view verb, const Args& a, Translation& t) {
    if (a.size() != 2) return fail(t, std::string(verb) + " 1|2 X,Y: Platz der Waffe, Weltpunkt in m");
    if (!append(t, "weapon", {a[0]})) return;
    t.script.emplace_back("key F");
    click_target(a[1], Aim::Point, t);
}

// transport X,Y: Formation F6, Marsch auf den Stein. Der Stein trägt nur, wer in der Formation ankommt (C3M2).
void transport_verb(const Args& a, Translation& t) {
    if (a.size() != 1) return fail(t, "transport X,Y: Weltpunkt des Transportsteins in m");
    const std::string f = std::to_string(kFormationTransport);
    if (!append(t, "formation", {f})) return;
    append(t, "move", {a[0], f});
}

void beacon_verb(const Args& a, Translation& t) {
    if (a.size() != 1) return fail(t, "beacon X,Y: Weltpunkt des Landeplatzes in m");
    append(t, "move", {a[0]});
}

// squad store N: Strg bzw. Alt mit der Ziffer (Alt+N speichert die Auswahl als Trupp N, 0x71c); squad select N: Ziffer.
void squad_verb(const Args& a, Translation& t) {
    const std::string usage = "squad store N | squad select N mit N von 1 bis 9";
    if (a.size() != 2) return fail(t, usage);
    const std::optional<int> n = a.integer(1);
    if (!n || *n < kSquadFirst || *n > kSquadLast) return fail(t, usage);
    if (files::iequals(a[0], "store"))
        t.script.push_back("key Alt+" + a[1]);
    else if (files::iequals(a[0], "select"))
        t.script.push_back("key " + a[1]);
    else
        fail(t, usage);
}

// pickup X,Y: Marsch auf den Platz des Gegenstands. Aufgenommen wird durch Nähe (Dog Tags in C3M1: jede Einheit des
// Spielers unter 3 m, mission/scripts/c3m1.cpp collect_tags); einen Befehl zum Aufnehmen hat der Spieler nicht.
void pickup_verb(const Args& a, Translation& t) {
    if (a.size() != 1) return fail(t, "pickup X,Y: Weltpunkt des Gegenstands in m");
    append(t, "move", {a[0]});
}

// pick unit:NAME [unit:NAME ...]: die Figuren anklicken, die erste ersetzt die Auswahl, jede weitere kommt mit
// gehaltener Umschalttaste dazu (Gesten, MissionGestures::left_click). So wählt der Spieler den Freiwilligen in C2M5
// und die Soldaten eines Trupps. slot_N: the soldier's button in the HUD bar, which adds with Ctrl (Hud::select_slot).
void pick_verb(const Args& a, Translation& t) {
    if (a.empty() || a.size() > kPickMax)
        return fail(t, "pick unit:NAME|slot_N [unit:NAME|slot_N ...], höchstens 12 Figuren");
    for (size_t i = 0; i < a.size(); ++i) {
        const bool slot = a[i].starts_with("slot_");
        if (!slot && !a[i].starts_with("unit:"))
            return fail(t, "pick wählt Figuren nach ihrem Namen (unit:NAME) oder Platz (slot_N), nicht '" + a[i] + "'");
        const size_t before = t.script.size();
        if (!append(t, "click", {a[i]})) return;
        if (i > 0) t.script[before] += slot ? " ctrl" : " shift";
    }
}

// use ZIEL: Linksklick auf das Ziel mit der Auswahl (rect_click_apply_47f4d0: je nach Antwort des Ziels auf 0x24f folgt
// 0x22f bzw. 0x22d an das Ziel).
void use_verb(const Args& a, Translation& t) {
    if (a.size() != 1) return fail(t, "use unit:NAME|world:X,Y,Z");
    click_target(a[0], Aim::Any, t);
}

}  // namespace

bool translate_special(const debug::ParsedLine& line, Translation& out) {
    for (const Special& s : kSpecials) {
        if (s.verb != line.name) continue;
        special_verb(s, line.args, out);
        return true;
    }
    if (line.name == "nuke")
        launch_verb(line.name, line.args, out);
    else if (line.name == "fly" || line.name == "pan")
        camera_verb(line.name, line.args, out);
    else if (line.name == "tech")
        tech_verb(line.args, out);
    else if (line.name == "transport")
        transport_verb(line.args, out);
    else if (line.name == "beacon")
        beacon_verb(line.args, out);
    else if (line.name == "squad")
        squad_verb(line.args, out);
    else if (line.name == "pickup")
        pickup_verb(line.args, out);
    else if (line.name == "pick")
        pick_verb(line.args, out);
    else if (line.name == "use")
        use_verb(line.args, out);
    else
        return false;
    return true;
}

std::string special_verb_names() {
    std::string out;
    for (const Special& s : kSpecials) out += std::string(s.verb) + ", ";
    return out + "fly, pan, tech, nuke, transport, beacon, squad, use, pickup, pick";
}

}  // namespace restta::app::route
