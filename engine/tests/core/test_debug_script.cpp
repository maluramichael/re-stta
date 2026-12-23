// Tests der Ablaufsteuerung der Debug-Skripte (core/debug_script.h): Schleifen, Bedingungen, Verschachtelung, Fehler
// mit Zeile, stille Abfragen und waitcmd. Der kleine Abarbeiter hier führt die Schritte aus wie debug::Runner nach dem
// Einhängen (core/debug_script.h, Kopf).
#include "../test.h"

#include "core/debug_commands.h"
#include "core/debug_script.h"

#include <string>
#include <vector>

using namespace restta;

namespace {

constexpr bool kLineNumbers = true;  // Echo mit Zeilennummer wie die Befehle eines Skripts

struct Bench {
    debug::Registry reg;
    std::vector<std::string> said;  // Argumente von "say" in Reihenfolge
    int value = 0;                  // "add" zählt hoch, "get" zeigt "wert: N"
    debug::Output out;

    Bench() {
        reg.add("say", "say X", [this](const debug::Args& a, debug::Output&) {
            said.push_back(a.join(0));
            return debug::Outcome::done();
        });
        reg.add("add", "add", [this](const debug::Args&, debug::Output&) {
            ++value;
            return debug::Outcome::done();
        });
        reg.add("zero", "zero", [this](const debug::Args&, debug::Output&) {
            value = 0;
            return debug::Outcome::done();
        });
        reg.add("get", "get [X]", [this](const debug::Args& a, debug::Output& o) {
            o.print("wert: %d;", value);
            if (!a.empty()) o.line("arg: " + a[0]);
            return debug::Outcome::done();
        });
        reg.add("boom", "boom", [](const debug::Args&, debug::Output&) { return debug::Outcome::failed("kaputt"); });
        reg.add("sleep", "sleep", [](const debug::Args&, debug::Output&) { return debug::Outcome::frames(3); });
        reg.add("bye", "bye", [](const debug::Args&, debug::Output&) { return debug::Outcome::quit(0); });
    }

    struct Result {
        int yields = 0;
        int failed_line = 0;
        std::string error;  // leer: durchgelaufen
    };
    // Einen Befehlsschritt ausführen; false bei einem Zerlegefehler (steht dann in r).
    bool run_command(const debug::Script::Step& step, Result& r) {
        auto p = debug::parse_line(step.text);
        if (!p) {
            r.failed_line = step.line;
            r.error = p.error();
            return false;
        }
        if (p->name.empty()) return true;
        const debug::Handler* h = reg.find(p->name);
        REQUIRE(h != nullptr);
        (void)(*h)(p->args, out);
        return true;
    }

    Result run(debug::Script& s, int max_steps = 1000) {
        Result r;
        for (int i = 0; i < max_steps; ++i) {
            const debug::Script::Step step = s.next(reg, out, kLineNumbers);
            switch (step.kind) {
                case debug::Script::Kind::Done:
                    return r;
                case debug::Script::Kind::Yield:
                    ++r.yields;
                    break;
                case debug::Script::Kind::Failed:
                    r.failed_line = step.line;
                    r.error = step.text;
                    return r;
                case debug::Script::Kind::Command:
                    if (!run_command(step, r)) return r;
                    break;
            }
        }
        r.error = "zu viele Schritte";
        return r;
    }
    Result run(const std::vector<std::string>& lines) {
        debug::Script s;
        int n = 0;
        for (const std::string& l : lines) s.add(++n, l);
        return run(s);
    }
    std::string joined() const {
        std::string all;
        for (const std::string& w : said) all += (all.empty() ? "" : " ") + w;
        return all;
    }
};

}  // namespace

TEST("core: debug_script repeat, geschachtelt und null mal") {
    Bench b;
    const auto r = b.run({"say a", "repeat 3", "  say b", "  repeat 2", "    say c", "  end", "end", "repeat 0",
                          "  say nie", "end", "say d"});
    CHECK_EQ(r.error, std::string());
    CHECK_EQ(b.joined(), std::string("a b c c b c c b c c d"));
    // Je Rücksprung ein Schritt Pause: außen zweimal, innen dreimal je einmal.
    CHECK_EQ(r.yields, 5);
}

TEST("core: debug_script while über die Ausgabe eines Befehls, auch verneint") {
    Bench b;
    const auto r = b.run({"while not cmd \"get\" \"wert: 3;\"", "  add", "end", "say fertig"});
    CHECK_EQ(r.error, std::string());
    CHECK_EQ(b.value, 3);
    CHECK_EQ(b.joined(), std::string("fertig"));
    CHECK_EQ(r.yields, 3);
    // Die Bedingung steht mit Ergebnis in der Ausgabe, die Ausgabe der Abfrage nicht.
    REQUIRE(b.out.lines().size() == 4);
    CHECK_EQ(b.out.lines()[0], std::string("> [1] while not cmd \"get\" \"wert: 3;\" => ja"));
    CHECK_EQ(b.out.lines()[3], std::string("> [1] while not cmd \"get\" \"wert: 3;\" => nein"));

    // Nicht verneint, ohne Groß-/Kleinschreibung, Befehl mit Argument in Anführungszeichen.
    Bench c;
    const auto s = c.run({"while cmd \"get \\\"Zwei Worte\\\"\" \"ZWEI WORTE\" 2", "add", "end"});
    CHECK_EQ(c.value, 2);
    CHECK_EQ(s.failed_line, 1);
    CHECK(s.error.find("while nach 2 Durchläufen") != std::string::npos);
}

TEST("core: debug_script if mit und ohne else, in einer Schleife") {
    Bench b;
    const auto r = b.run({
        "repeat 4",                             // 1
        "  add",                                // 2
        "  if cmd \"get\" \"wert: 2;\"",        // 3
        "    say zwei",                         // 4
        "  else",                               // 5
        "    if not cmd \"get\" \"wert: 4;\"",  // 6
        "      say x",                          // 7
        "    end",                              // 8
        "  end",                                // 9
        "end",                                  // 10
        "if cmd \"get\" \"nichts\"",            // 11
        "  say nie",                            // 12
        "end",                                  // 13
        "say ende",                             // 14
    });
    CHECK_EQ(r.error, std::string());
    CHECK_EQ(b.joined(), std::string("x zwei x ende"));
}

TEST("core: debug_script while in while setzt den inneren Zähler zurück") {
    Bench b;
    // Der innere Block läuft je äußerem Durchlauf einmal; MAX 1 darf sich dabei nicht aufsummieren.
    const auto r = b.run({"while not cmd \"get\" \"wert: 3;\"", "  while cmd \"get\" \"wert\" 1", "    say i",
                          "    add", "    if cmd \"get\" \"wert\"", "    end", "  end", "end"});
    CHECK_EQ(r.failed_line, 2);  // innen bleibt wahr: nach einem Durchlauf Schluss
    Bench c;
    const auto s =
        c.run({"repeat 3", "  zero", "  while not cmd \"get\" \"wert: 2;\" 2", "    add", "    say w", "  end", "end"});
    CHECK_EQ(s.error, std::string());
    CHECK_EQ(c.joined(), std::string("w w w w w w"));
}

TEST("core: debug_script Aufbau wird vor der ersten Zeile geprüft") {
    struct Case {
        std::vector<std::string> lines;
        int line;
        const char* text;
    };
    const Case cases[] = {
        {{"say a", "end"}, 2, "end ohne Block"},
        {{"say a", "else"}, 2, "else ohne if"},
        {{"say a", "repeat 2", "else", "end"}, 3, "else ohne if"},
        {{"say a", "if cmd \"get\" \"x\"", "else", "else", "end"}, 4, "zweites else"},
        {{"say a", "while cmd \"get\" \"x\"", "say b"}, 2, "while ohne end"},
        {{"repeat 1", "if cmd \"get\" \"x\"", "end"}, 1, "repeat ohne end"},
        {{"say a", "repeat", "end"}, 2, "repeat N"},
        {{"say a", "repeat -1", "end"}, 2, "repeat N"},
        {{"say a", "while \"get\" \"x\"", "end"}, 2, "while [not] cmd"},
        {{"say a", "if cmd \"get\"", "end"}, 2, "if [not] cmd"},
        {{"say a", "if cmd \"get\" \"x\" 5", "end"}, 2, "if [not] cmd"},
        {{"say a", "while cmd \"get\" \"x\" 0", "end"}, 2, "while [not] cmd"},
        {{"say a", "end jetzt"}, 2, "end ohne Argumente"},
        {{"say a", "while cmd \"get", "end"}, 2, "Anführungszeichen"},
    };
    for (const Case& c : cases) {
        Bench b;
        const auto r = b.run(c.lines);
        CHECK_EQ(r.failed_line, c.line);
        CHECK(r.error.find(c.text) != std::string::npos);
        CHECK(b.said.empty());
    }
}

TEST("core: debug_script Fehler der Bedingung und kaputte Befehlszeilen") {
    for (const char* query : {"gibtsnicht", "boom", "sleep", "bye", ""}) {
        Bench b;
        debug::Script s;
        s.add(1, "say a");
        s.add(2, std::string("if cmd \"") + query + "\" \"x\"");
        s.add(3, "end");
        const auto r = b.run(s);
        CHECK_EQ(r.failed_line, 2);
        CHECK(r.error.find("Bedingung: ") == 0);
        // Der Fehler bleibt bis clear().
        CHECK(s.next(b.reg, b.out, kLineNumbers).kind == debug::Script::Kind::Failed);
        s.clear();
        CHECK(!s.pending());
        CHECK(s.next(b.reg, b.out, kLineNumbers).kind == debug::Script::Kind::Done);
    }
    // Eine kaputte gewöhnliche Zeile meldet erst der Abarbeiter, wenn er sie erreicht.
    Bench b;
    const auto r = b.run({"say a", "say \"offen"});
    CHECK_EQ(r.failed_line, 2);
    CHECK_EQ(b.joined(), std::string("a"));
}

TEST("core: debug_script angehängte Zeilen und nächste Zeile") {
    Bench b;
    debug::Script s;
    CHECK(!s.pending());
    CHECK_EQ(s.next_line(), 0);
    s.add(1, "# nur ein Kommentar");
    s.add(2, "say a");
    CHECK_EQ(s.next_line(), 1);
    CHECK_EQ(b.run(s).error, std::string());
    CHECK(!s.pending());
    // Später angehängt (Live-Kanal): wieder als eigener Abschnitt geprüft.
    s.add(3, "repeat 2");
    s.add(4, "say b");
    s.add(5, "end");
    CHECK(s.pending());
    CHECK_EQ(b.run(s).error, std::string());
    CHECK_EQ(b.joined(), std::string("a b b"));
}

TEST("core: debug_script run_query und waitcmd") {
    Bench b;
    const auto q = debug::run_query(b.reg, "get abc");
    REQUIRE(q.ok());
    CHECK_EQ(q->size(), size_t{2});
    CHECK(debug::any_line_contains(*q, "ARG: ABC"));
    CHECK(!debug::any_line_contains(*q, "wert: 0;arg"));  // je Zeile
    CHECK(b.out.lines().empty());
    CHECK(!debug::run_query(b.reg, "boom").ok());

    b.reg.remove(debug::add_waitcmd(b.reg));
    CHECK(b.reg.find("waitcmd") == nullptr);
    debug::add_waitcmd(b.reg);

    // Sofort erfüllt.
    debug::Runner now(b.reg, "Skript", kLineNumbers);
    now.add_text("waitcmd \"get\" \"wert: 0;\"\nsay a\n");
    debug::Output out;
    CHECK(now.step(out) == debug::Runner::State::Idle);
    CHECK_EQ(b.joined(), std::string("a"));

    // Wartet, bis die Ausgabe passt.
    debug::Runner later(b.reg, "Skript", kLineNumbers);
    later.add_text("waitcmd \"get\" \"wert: 2;\" 50\nsay b\n");
    for (int i = 0; i < 4; ++i) CHECK(later.step(out) == debug::Runner::State::Waiting);
    b.value = 2;
    CHECK(later.step(out) == debug::Runner::State::Idle);
    CHECK_EQ(b.joined(), std::string("a b"));

    // Zeitüberschreitung.
    debug::Runner never(b.reg, "Skript", kLineNumbers);
    never.add_text("waitcmd \"get\" \"wert: 7;\" 3\n");
    debug::Output err;
    debug::Runner::State state = never.step(err);
    for (int i = 0; i < 3; ++i) state = never.step(err);
    CHECK(state == debug::Runner::State::Failed);
    CHECK(debug::any_line_contains(err.lines(), "Zeitüberschreitung"));

    // Falsche Aufrufe scheitern sofort.
    for (const char* bad :
         {"waitcmd \"get\"", "waitcmd \"get\" \"x\" 0", "waitcmd \"get\" \"x\" y", "waitcmd \"gibtsnicht\" \"x\""}) {
        debug::Runner r(b.reg, "Skript", kLineNumbers);
        r.add_line(bad);
        debug::Output o;
        CHECK(r.step(o) == debug::Runner::State::Failed);
    }
}
