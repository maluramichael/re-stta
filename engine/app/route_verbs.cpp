// Verben einer Route (app/route.h, app/route_verbs.h): Prüfung der Argumente und Übersetzung in Befehle der Debug-
// Schnittstelle. Jedes Verb ist eine kleine Funktion in der Tabelle kVerbs; was nicht dort steht, wird abgewiesen.
#include "app/route_verbs.h"

#include "app/command_line.h"
#include "app/route_special.h"
#include "core/files.h"
#include "core/text.h"

#include <array>
#include <cctype>
#include <string_view>
#include <utility>

namespace restta::app::route {

namespace {

using debug::Args;

constexpr int kMaxFormation = 7;
constexpr int kMaxCount = 1000000;
constexpr int kMaxField = 9;  // field:N, Eingabefelder auf einem Bildschirm

void fail(Translation& t, std::string message) {
    t.error = std::move(message);
}

void emit(Translation& t, std::string line) {
    t.script.push_back(std::move(line));
}

void note_help(Translation& t, std::string what) {
    t.helps.push_back(Note{HelpKind::Insight, std::move(what)});
}

bool is_name(std::string_view s) {
    if (s.empty() || std::isdigit(static_cast<unsigned char>(s[0]))) return false;
    for (const char c : s)
        if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_') return false;
    return true;
}

// Dezimalzahl mit Punkt, wahlweise negativ: "594.3", "-12".
bool is_decimal(std::string_view s) {
    float v = 0;
    if (s.empty() || s.find_first_not_of("0123456789.-") != std::string_view::npos) return false;
    return text::parse_float(s, v);
}

// "X,Y" bzw. "X,Y,Z" aus Dezimalzahlen (Meter).
bool is_decimal_list(std::string_view s, size_t min_count, size_t max_count) {
    const std::vector<std::string_view> parts = text::split(s, ',');
    if (parts.size() < min_count || parts.size() > max_count) return false;
    for (const std::string_view p : parts)
        if (!is_decimal(p)) return false;
    return true;
}

bool is_id(std::string_view s) {
    int v = 0;
    return !s.empty() && std::isdigit(static_cast<unsigned char>(s[0])) && debug::parse_int(s, v);
}

enum class Target { Name, Point, World, Unit, Field, Item, Id, Invalid };
struct Classified {
    Target kind = Target::Invalid;
    std::string reason;
};

Classified invalid(std::string reason) {
    return Classified{Target::Invalid, std::move(reason)};
}

Classified classify_prefixed(std::string_view w) {
    if (w.starts_with("world:")) {
        if (is_decimal_list(w.substr(6), 2, 3)) return Classified{Target::World, {}};
        return invalid("world:X,Y[,Z] erwartet Meter mit Dezimalpunkt");
    }
    if (w.starts_with("field:")) {
        int n = 0;
        if (debug::parse_int(w.substr(6), n) && n >= 1 && n <= kMaxField) return Classified{Target::Field, {}};
        return invalid("field:N erwartet die Nummer des Eingabefelds auf dem Bildschirm (1 bis 9)");
    }
    if (w.starts_with("item:")) {
        if (is_name(w.substr(5))) return Classified{Target::Item, {}};
        return invalid("item:NAME erwartet den Namen des Symbols (SUIT_SCOUT_2, WEAPON_MISSILE_0)");
    }
    if (w.starts_with("unit:")) {
        if (is_name(w.substr(5))) return Classified{Target::Unit, {}};
        return invalid(
            "unit:ID ist eine Kennung des Programms; ein Spieler klickt die Figur nach ihrem Namen (unit:NAME)");
    }
    return invalid("das Ziel '" + std::string(w) +
                   "' nennt etwas aus den Daten (label:, nearest:), das ein Spieler nicht sieht");
}

Classified classify_target(std::string_view w) {
    if (w.find(':') != std::string_view::npos) return classify_prefixed(w);
    if (debug::parse_point(w)) return Classified{Target::Point, {}};
    if (is_id(w)) return Classified{Target::Id, {}};
    if (is_name(w)) return Classified{Target::Name, {}};
    return invalid("kein Name, Punkt oder Ziel: '" + std::string(w) + "'");
}

bool is_button_word(std::string_view w) {
    return files::iequals(w, "left") || files::iequals(w, "right");
}

void verb_click(const Args& a, Translation& t) {
    if (a.empty() || a.size() > 2) return fail(t, "click NAME|X,Y|world:X,Y|unit:NAME|field:N|item:NAME [right]");
    const Classified c = classify_target(a[0]);
    if (c.kind == Target::Invalid) return fail(t, "click: " + c.reason);
    if (a.size() == 2 && !is_button_word(a[1])) return fail(t, "click: Taste left oder right");
    if (c.kind == Target::Id) note_help(t, "click " + a[0] + ": Kennung statt sichtbarem Namen");
    emit(t, "click " + a[0] + (a.size() == 2 && files::iequals(a[1], "right") ? " right" : ""));
}

bool is_point_target(std::string_view w) {
    const Classified c = classify_target(w);
    return c.kind == Target::Point || c.kind == Target::World || c.kind == Target::Unit;
}

void verb_drag(const Args& a, Translation& t) {
    if (a.size() < 2 || a.size() > 4) return fail(t, "drag A B [left|right] [SCHRITTE]");
    if (!is_point_target(a[0]) || !is_point_target(a[1]))
        return fail(t, "drag: Anfang und Ende sind Punkte (X,Y, world:X,Y, unit:NAME)");
    std::string line = "drag " + a[0] + " " + a[1];
    size_t next = 2;
    if (next < a.size() && is_button_word(a[next])) line += " " + a[next++];
    if (next < a.size()) {
        const auto steps = a.integer(next);
        if (!steps || *steps < 1 || *steps > 1000) return fail(t, "drag: Schritte von 1 bis 1000");
        line += " " + a[next];
    }
    emit(t, std::move(line));
}

// Hand on the mouse in the sniper scope (game/sniper.h): counts, a figure by its name or a point of the map.
void verb_look(const Args& a, Translation& t) {
    constexpr int kMaxLookTicks = 1000;
    if (a.empty() || a.size() > 2) return fail(t, "look DX,DY|unit:NAME|X,Y,Z [TICKS]");
    const bool map_point = is_decimal_list(a[0], 3, 3);
    if (!map_point && !debug::parse_point(a[0])) {
        const Classified c = classify_target(a[0]);
        if (c.kind != Target::Unit) return fail(t, "look: DX,DY, unit:NAME oder X,Y,Z. " + c.reason);
    }
    std::string line = "look " + a[0];
    if (a.size() == 2) {
        const auto ticks = a.integer(1);
        if (!ticks || *ticks < 1 || *ticks > kMaxLookTicks) return fail(t, "look: TICKS von 1 bis 1000");
        line += " " + a[1];
    }
    emit(t, std::move(line));
}

void verb_key(const Args& a, Translation& t) {
    if (a.empty() || a.size() > 2) return fail(t, "key NAME [TICKS]");
    if (!key_from_name(a[0])) return fail(t, "key: unbekannte Taste '" + a[0] + "'");
    std::string line = "key " + a[0];
    if (a.size() == 2) {
        const auto ticks = a.integer(1);
        if (!ticks || *ticks < 1 || *ticks > kMaxCount) return fail(t, "key: TICKS ab 1");
        line += " " + a[1];
    }
    emit(t, std::move(line));
}

void verb_type(const Args& a, Translation& t) {
    if (a.size() != 1 || a[0].empty()) return fail(t, "type \"TEXT\"");
    std::vector<std::string> keys;
    for (const char c : a[0]) {
        if (c == ' ')
            keys.emplace_back("key Space");
        else if (std::isalnum(static_cast<unsigned char>(c)) && static_cast<unsigned char>(c) < 0x80)
            keys.push_back(std::string("key ") + static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
        else
            return fail(t, "type: nur Buchstaben, Ziffern und Leerzeichen (sonst key NAME)");
    }
    for (std::string& k : keys) emit(t, std::move(k));
}

void verb_waitticks(const Args& a, Translation& t) {
    const auto n = a.integer(0);
    if (a.size() != 1 || !n || *n < 0 || *n > kMaxCount) return fail(t, "waitticks N mit N von 0 bis 1000000");
    emit(t, "waitticks " + a[0]);
}

// Die Wartezeit T (Bilder bzw. Ticks) hinter dem Ziel von waitfor und expect, leer ohne.
bool read_timeout(const Args& a, size_t index, std::string& out, Translation& t) {
    out.clear();
    if (index >= a.size()) return true;
    const auto v = a.integer(index);
    if (!v || *v < 1 || *v > kMaxCount || a.size() != index + 1) {
        fail(t, "Wartezeit T ab 1 hinter dem Ziel");
        return false;
    }
    out = " " + a[index];
    return true;
}

void verb_waitfor(const Args& a, Translation& t) {
    if (a.size() < 2 || a.size() > 3) return fail(t, "waitfor text \"X\" [T] | waitfor ui NAME [T]");
    std::string timeout;
    if (!read_timeout(a, 2, timeout, t)) return;
    const std::string& kind = a[0];
    if (files::iequals(kind, "ui")) {
        if (!is_name(a[1]) && classify_target(a[1]).kind != Target::Field)
            return fail(t, "waitfor ui: Name eines Widgets oder field:N erwartet");
        return emit(t, "waitfor ui " + a[1] + timeout);
    }
    if (a[1].empty()) return fail(t, "waitfor: Text ist leer");
    if (files::iequals(kind, "text")) return emit(t, "waitfor text " + quote_word(a[1]) + timeout);
    if (files::iequals(kind, "state")) {
        note_help(t, "waitfor state \"" + a[1] + "\": Zustand statt sichtbarem Bild");
        return emit(t, "waitfor state " + quote_word(a[1]) + timeout);
    }
    if (files::iequals(kind, "log")) {
        note_help(t, "waitfor log \"" + a[1] + "\": Logzeile statt sichtbarem Bild");
        return emit(t, "waitfor log " + quote_word(a[1]) + timeout);
    }
    fail(t, "waitfor kennt text und ui (state und log zählen als Hilfe), nicht '" + kind + "'");
}

void verb_expect(const Args& a, Translation& t) {
    if (a.size() < 2 || a.size() > 3 || !files::iequals(a[0], "log") || a[1].empty())
        return fail(t, "expect log \"X\" [T]");
    std::string timeout;
    if (!read_timeout(a, 2, timeout, t)) return;
    emit(t, "waitfor log " + quote_word(a[1]) + timeout);
}

void verb_select(const Args& a, Translation& t) {
    if (a.size() != 1) return fail(t, "select team|leader|special|rifles|squad:N");
    const std::string& who = a[0];
    for (const char* ok : {"team", "leader", "special", "rifles"}) {
        if (files::iequals(who, ok)) return emit(t, "select " + who);
    }
    int squad = 0;
    if (who.starts_with("squad:") && debug::parse_int(std::string_view(who).substr(6), squad) && squad >= 1 &&
        squad <= 9)
        return emit(t, "select " + who);
    fail(t, "select kennt team, leader, special, rifles und squad:N, nicht '" + who +
                "' (unit:ID und label:NAME sind Namen der Daten)");
}

bool read_formation(const Args& a, size_t index, std::string& out, Translation& t) {
    const auto f = a.integer(index);
    if (!f || *f < 0 || *f > kMaxFormation) {
        fail(t, "Formation 0 bis 7 (Knöpfe form_1 bis form_8)");
        return false;
    }
    out = a[index];
    return true;
}

void verb_move(const Args& a, Translation& t) {
    if (a.empty() || a.size() > 2 || !is_decimal_list(a[0], 2, 2)) return fail(t, "move X,Y [F] mit Meter");
    std::string line = "order move " + a[0];
    if (a.size() == 2) {
        std::string f;
        if (!read_formation(a, 1, f, t)) return;
        line += " " + f;
    }
    emit(t, std::move(line));
}

void verb_attack(const Args& a, Translation& t) {
    if (a.size() != 1) return fail(t, "attack X,Y");
    if (is_decimal_list(a[0], 2, 2)) return emit(t, "order attack " + a[0]);
    for (const char* kind : {"nearest:bug", "nearest:bughole", "nearest:structure"}) {
        if (!files::iequals(a[0], kind)) continue;
        note_help(t, "attack " + a[0] + ": Zielsuche im Programm statt Klick auf das Ziel");
        return emit(t, "order attack " + a[0]);
    }
    fail(t, "attack nimmt einen Weltpunkt X,Y; das Ziel '" + a[0] + "' nennt etwas aus den Daten (label:, unit:ID)");
}

void verb_formation(const Args& a, Translation& t) {
    if (a.size() != 1) return fail(t, "formation N");
    std::string f;
    if (!read_formation(a, 0, f, t)) return;
    emit(t, "order formation " + f);
}

void verb_behaviour(const Args& a, Translation& t) {
    if (a.size() == 1) {
        for (const char* ok : {"normal", "stealth", "aggressive", "berserk"})
            if (files::iequals(a[0], ok)) return emit(t, "order behaviour " + a[0]);
    }
    fail(t, "behaviour normal|stealth|aggressive|berserk");
}

void verb_weapon(const Args& a, Translation& t) {
    if (a.size() == 1 && (a[0] == "1" || a[0] == "2")) return emit(t, "order weapon " + a[0]);
    fail(t, "weapon 1|2");
}

void verb_hold(const Args& a, Translation& t) {
    if (!a.empty()) return fail(t, "hold ohne Argumente");
    emit(t, "order hold");
}

void verb_stop(const Args& a, Translation& t) {
    if (!a.empty()) return fail(t, "stop ohne Argumente");
    emit(t, "order stop");
}

bool is_plain_text(std::string_view s) {
    for (const char c : s)
        if (static_cast<unsigned char>(c) < 0x20 || static_cast<unsigned char>(c) >= 0x80 || c == '"') return false;
    return true;
}

void verb_step(const Args& a, Translation& t) {
    const std::string text = a.join(0);
    if (text.empty() || !is_plain_text(text))
        return fail(t, "step TEXT: nur ASCII ohne Anführungszeichen (die Schrift liest cp1252)");
    emit(t, "step " + text);
}

void verb_shot(const Args& a, Translation& t) {
    if (a.size() != 1 || a[0].empty() || !is_plain_text(a[0]))
        return fail(t, "shot PFAD (ASCII, ohne Anführungszeichen)");
    emit(t, "shot " + (a[0].find(' ') == std::string::npos ? a[0] : quote_word(a[0])));
}

void verb_echo(const Args& a, Translation& t) {
    const std::string text = a.join(0);
    if (text.empty()) return fail(t, "echo TEXT");
    emit(t, "echo " + quote_word(text));
}

using Handler = void (*)(const Args&, Translation&);
struct Verb {
    std::string_view name;
    Handler handler;
};

constexpr std::array kVerbs = {
    Verb{"click", verb_click},   Verb{"drag", verb_drag},           Verb{"key", verb_key},
    Verb{"type", verb_type},     Verb{"waitticks", verb_waitticks},           Verb{"waitfor", verb_waitfor},
    Verb{"expect", verb_expect}, Verb{"select", verb_select},       Verb{"move", verb_move},
    Verb{"attack", verb_attack}, Verb{"formation", verb_formation}, Verb{"behaviour", verb_behaviour},
    Verb{"weapon", verb_weapon}, Verb{"hold", verb_hold},           Verb{"stop", verb_stop},
    Verb{"step", verb_step},     Verb{"shot", verb_shot},           Verb{"echo", verb_echo},
    Verb{"look", verb_look},
};

struct Forbidden {
    std::string_view name;
    std::string_view reason;
};

// Verben der Debug-Schnittstelle und des Autopiloten, die ein Spieler nicht hat; der Grund steht in der Fehlermeldung.
constexpr std::array kForbidden = {
    Forbidden{"state",
              "liest Zustand, den ein Spieler nicht sieht (sichtbar sind Texte und Widgets: waitfor text, waitfor ui)"},
    Forbidden{"units", "liest Einheitendaten, die ein Spieler nicht sieht"},
    Forbidden{"objectives", "liest Skriptzähler; der Zieltext im Bild zeigt dieselbe Zahl (waitfor text)"},
    Forbidden{"nodes", "liest das Wegnetz, das ein Spieler nicht sieht"},
    Forbidden{"team", "liest den Zustand des Teams; ein Spieler sieht die Leiste (waitfor ui, waitfor text)"},
    Forbidden{"nearest", "Zielsuche im Programm (attack nearest:... zählt als Hilfe)"},
    Forbidden{"campaign", "liest den Stand der Kampagne"},
    Forbidden{"frontend", "liest Zustand der Oberfläche"},
    Forbidden{"result", "liest das Ergebnis des Einsatzes"},
    Forbidden{"retrieval", "liest den Zustand der Rückholung"},
    Forbidden{"ui", "Ausgabe für Entwickler; die Route klickt und wartet auf Widgets"},
    Forbidden{"texts", "Ausgabe für Entwickler; die Route wartet auf Text (waitfor text)"},
    Forbidden{"stats", "Ausgabe für Entwickler"},
    Forbidden{"helps", "Ausgabe für Entwickler"},
    Forbidden{"order", "die Befehle des Spielers heißen move, attack, formation, behaviour, weapon, hold, stop"},
    Forbidden{"teleport", "Cheat: kein Spieler versetzt Einheiten"},
    Forbidden{"god", "Cheat: nur Rollenspiele dürfen unverwundbar sein"},
    Forbidden{"give", "Cheat: kein geschenkter Gegenstand"},
    Forbidden{"set", "setzt Zustand: kein Spieler ändert Variablen"},
    Forbidden{"waitcmd",
              "wartet auf die Ausgabe einer Abfrage (Skriptvariable); der Zieltext im Bild zeigt dieselbe Zahl"},
    Forbidden{"quit", "das Ende bestimmt der Leser (RESTTA_PLAY_TO, gap)"},
    Forbidden{"repeat", "Ablaufsteuerung: sie könnte jede Abfrage einschmuggeln"},
    Forbidden{"while", "Ablaufsteuerung: sie könnte jede Abfrage einschmuggeln"},
    Forbidden{"if", "Ablaufsteuerung: sie könnte jede Abfrage einschmuggeln"},
    Forbidden{"else", "Ablaufsteuerung: sie könnte jede Abfrage einschmuggeln"},
    Forbidden{"end", "Ablaufsteuerung: sie könnte jede Abfrage einschmuggeln"},
};

}  // namespace

std::string quote_word(std::string_view s) {
    std::string out(1, '"');
    for (const char c : s) {
        if (c == '"' || c == '\\') out += '\\';
        out += c;
    }
    out += '"';
    return out;
}

Translation translate_line(const debug::ParsedLine& line) {
    Translation t;
    for (const Verb& v : kVerbs) {
        if (v.name != line.name) continue;
        v.handler(line.args, t);
        if (!t.error.empty()) t = Translation{{}, {}, std::move(t.error)};
        return t;
    }
    if (translate_special(line, t)) {
        if (!t.error.empty()) t = Translation{{}, {}, std::move(t.error)};
        return t;
    }
    for (const Forbidden& f : kForbidden) {
        if (f.name == line.name) {
            t.error = "'" + line.name + "' ist kein Verb eines Spielers: " + std::string(f.reason);
            return t;
        }
    }
    t.error = "unbekanntes Verb '" + line.name +
              "' (erlaubt: click, drag, key, type, select, move, attack, formation, behaviour, weapon, hold, stop, "
              "waitticks, waitfor, expect, step, shot, echo, " +
              special_verb_names() + ")";
    return t;
}

}  // namespace restta::app::route
