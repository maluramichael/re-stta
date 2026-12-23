// Tests der Debug-Schnittstelle (core/debug_commands.h): Zerlegen der Befehlszeilen (Anführungszeichen, Zahlen, X,Y,
// Fehler), Register, Abarbeiter mit Warten, Zeitüberschreitung, Fehler und quit, cp1252 nach UTF-8.
#include "../test.h"

#include "core/debug_commands.h"

#include <string>
#include <vector>

using namespace restta;

namespace {

constexpr bool kLineNumbers = true;  // Echo der Befehle mit Zeilennummer (Skriptdatei)
constexpr bool kNoLineNumbers = false;

}  // namespace

TEST("core: debug parse_line Wörter, Anführungszeichen und Kommentar") {
    auto r = debug::parse_line("  waitfor   text \"Welcome back, Lt\"  600 # Kommentar \"x\"\r");
    REQUIRE(r.ok());
    CHECK_EQ(r->name, std::string("waitfor"));
    REQUIRE(r->args.size() == 3);
    CHECK_EQ(r->args[0], std::string("text"));
    CHECK_EQ(r->args[1], std::string("Welcome back, Lt"));
    CHECK(r->args.quoted(1));
    CHECK(!r->args.quoted(0));
    CHECK_EQ(*r->args.integer(2), 600);
    // Name klein, Argumente unverändert.
    auto c = debug::parse_line("CLICK Training");
    REQUIRE(c.ok());
    CHECK_EQ(c->name, std::string("click"));
    CHECK_EQ(c->args[0], std::string("Training"));
}

TEST("core: debug parse_line Escapes, Windows-Pfade, BOM, leere Zeilen") {
    auto r = debug::parse_line("echo \"a \\\"b\\\" c\\\\d\" \"C:\\tmp\\x.png\"");
    REQUIRE(r.ok());
    CHECK_EQ(r->args[0], std::string("a \"b\" c\\d"));
    CHECK_EQ(r->args[1], std::string("C:\\tmp\\x.png"));  // andere Rückstriche bleiben
    auto bom = debug::parse_line("\xef\xbb\xbfstate");
    REQUIRE(bom.ok());
    CHECK_EQ(bom->name, std::string("state"));
    for (const char* empty : {"", "   ", "# nur Kommentar", "\t\r"}) {
        auto e = debug::parse_line(empty);
        REQUIRE(e.ok());
        CHECK(e->name.empty());
    }
    // Leeres Wort in Anführungszeichen ist ein Argument.
    auto q = debug::parse_line("echo \"\"");
    REQUIRE(q.ok());
    CHECK_EQ(q->args.size(), size_t{1});
    CHECK(q->args[0].empty());
    // '#' mitten im Wort ist kein Kommentar.
    auto h = debug::parse_line("click a#b");
    REQUIRE(h.ok());
    CHECK_EQ(h->args[0], std::string("a#b"));
}

TEST("core: debug parse_line Fehler") {
    CHECK(!debug::parse_line("echo \"offen").ok());
    CHECK(!debug::parse_line("echo \"zu\"x").ok());
    CHECK(!debug::parse_line("\"\" x").ok());  // leerer Befehlsname
}

TEST("core: debug Zahlen und Punkte") {
    int v = 0;
    CHECK(debug::parse_int("42", v) && v == 42);
    CHECK(debug::parse_int("-7", v) && v == -7);
    CHECK(debug::parse_int("+3", v) && v == 3);
    CHECK(debug::parse_int("0x93", v) && v == 0x93);
    CHECK(debug::parse_int("0X1B", v) && v == 0x1b);
    CHECK(!debug::parse_int("", v));
    CHECK(!debug::parse_int("0x", v));
    CHECK(!debug::parse_int("12a", v));
    CHECK(!debug::parse_int("Training", v));
    CHECK(!debug::parse_int("99999999999", v));
    CHECK(debug::parse_int("-2147483648", v) && v == -2147483647 - 1);
    CHECK_EQ(*debug::parse_point("380,445"), (debug::Point{380, 445}));
    CHECK(!debug::parse_point("380").has_value());
    CHECK(!debug::parse_point("380,").has_value());
    CHECK(!debug::parse_point("3 80,1").has_value());
    CHECK(!debug::parse_point("a,b").has_value());
    // In Anführungszeichen ist "1,2" keine Koordinate.
    auto r = debug::parse_line("click \"1,2\" 3,4");
    REQUIRE(r.ok());
    CHECK(!r->args.point(0).has_value());
    CHECK_EQ(*r->args.point(1), (debug::Point{3, 4}));
    CHECK(!r->args.integer(5).has_value());
    CHECK_EQ(r->args.join(0), std::string("1,2 3,4"));
}

TEST("core: debug utf8_from_cp1252 und contains_nocase") {
    CHECK_EQ(debug::utf8_from_cp1252("abc"), std::string("abc"));
    CHECK_EQ(debug::utf8_from_cp1252("\xe4\xdf"), std::string("\xc3\xa4\xc3\x9f"));  // ä ß
    CHECK_EQ(debug::utf8_from_cp1252("\x80"), std::string("\xe2\x82\xac"));          // Euro
    CHECK_EQ(debug::utf8_from_cp1252("\x92"), std::string("\xe2\x80\x99"));          // rechtes Hochkomma
    CHECK_EQ(debug::utf8_from_cp1252("\x81"), std::string("\xc2\x81"));              // unbelegt
    CHECK(debug::contains_nocase("Welcome back, Lt Rico", "BACK, lt"));
    CHECK(debug::contains_nocase("x", ""));
    CHECK(!debug::contains_nocase("abc", "abcd"));
}

namespace {

struct Bench {
    debug::Registry reg;
    std::vector<std::string> calls;
    bool flag = false;
    Bench() {
        reg.add("echo", "echo TEXT", [this](const debug::Args& a, debug::Output& out) {
            calls.push_back("echo " + a.join(0));
            out.line(a.join(0));
            return debug::Outcome::done();
        });
        reg.add("wait", "wait N", [this](const debug::Args& a, debug::Output&) {
            calls.push_back("wait");
            return debug::Outcome::frames(*a.integer(0));
        });
        reg.add("until", "until [TIMEOUT]", [this](const debug::Args& a, debug::Output&) {
            calls.push_back("until");
            return debug::Outcome::pending([this] { return flag; }, a.integer(0).value_or(0), "flag");
        });
        reg.add("bad", "bad", [](const debug::Args&, debug::Output&) { return debug::Outcome::failed("kaputt"); });
        reg.add("quit", "quit CODE",
                [](const debug::Args& a, debug::Output&) { return debug::Outcome::quit(a.integer(0).value_or(0)); });
    }
};

}  // namespace

TEST("core: debug Output teilt Zeilen, Fehler mit Vorsatz") {
    std::vector<std::string> sunk;
    debug::Output out([&](std::string_view l, bool error) { sunk.push_back((error ? "!" : "") + std::string(l)); });
    out.line("a\nb\r\n");
    out.line("");
    out.error("kaputt");
    out.print("%d,%s", 3, "x");
    REQUIRE(sunk.size() == 5);
    CHECK_EQ(sunk[0], std::string("a"));
    CHECK_EQ(sunk[1], std::string("b"));
    CHECK_EQ(sunk[2], std::string(""));
    CHECK_EQ(sunk[3], std::string("!FEHLER: kaputt"));
    CHECK_EQ(sunk[4], std::string("3,x"));
    CHECK(out.has_error());
}

TEST("core: debug Runner führt bis zum Warten aus und wartet Bilder") {
    Bench b;
    debug::Runner r(b.reg, "Skript", kLineNumbers);
    r.add_text("echo a\n# Kommentar\n\nwait 2\necho b\n");
    debug::Output out;
    CHECK(r.step(out) == debug::Runner::State::Waiting);
    CHECK_EQ(b.calls.size(), size_t{2});
    CHECK_EQ(r.line_number(), 4);
    CHECK(r.step(out) == debug::Runner::State::Waiting);  // 1. Bild
    CHECK(r.step(out) == debug::Runner::State::Idle);     // 2. Bild: weiter
    CHECK_EQ(b.calls.back(), std::string("echo b"));
    CHECK(!r.busy());
    // Ausgabe: Echo mit Zeilennummer, dann die Zeile des Befehls.
    CHECK_EQ(out.lines()[0], std::string("> [1] echo a"));
    CHECK_EQ(out.lines()[1], std::string("a"));
    CHECK(!out.has_error());
    // Später angehängte Zeilen laufen weiter (Nummern zählen fort).
    r.add_line("echo c");
    CHECK(r.step(out) == debug::Runner::State::Idle);
    CHECK_EQ(out.lines()[out.lines().size() - 2], std::string("> [6] echo c"));
}

TEST("core: debug Runner Zeitüberschreitung, Fehler und quit") {
    const Bench b;
    debug::Runner r(b.reg, "Skript", kLineNumbers);
    r.add_text("until 3\necho nie\n");
    debug::Output out;
    CHECK(r.step(out) == debug::Runner::State::Waiting);
    CHECK(r.step(out) == debug::Runner::State::Waiting);
    CHECK(r.step(out) == debug::Runner::State::Waiting);
    CHECK(r.step(out) == debug::Runner::State::Failed);  // 3 Bilder ohne Erfolg
    CHECK(out.has_error());
    CHECK(out.lines().back().find("Skript Zeile 1: Zeitüberschreitung nach 3 Bildern: flag") != std::string::npos);
    CHECK(r.step(out) == debug::Runner::State::Failed);  // bleibt stehen
    CHECK_EQ(b.calls.size(), size_t{1});

    // Bedingung erfüllt: weiter im selben Bild.
    Bench b2;
    debug::Runner r2(b2.reg, "Live", kNoLineNumbers);
    r2.add_text("until\necho ok");
    debug::Output out2;
    CHECK(r2.step(out2) == debug::Runner::State::Waiting);
    b2.flag = true;
    CHECK(r2.step(out2) == debug::Runner::State::Idle);
    CHECK_EQ(b2.calls.back(), std::string("echo ok"));
    CHECK_EQ(out2.lines()[0], std::string("> until"));  // ohne Zeilennummer

    // Unbekannter Befehl, Fehler des Handlers, Zerlegefehler.
    for (const char* line : {"gibtsnicht 1", "bad", "echo \"offen"}) {
        const Bench b3;
        debug::Runner r3(b3.reg, "Skript", kLineNumbers);
        r3.add_text(std::string("echo vorher\n") + line + "\necho nachher");
        debug::Output out3;
        CHECK(r3.step(out3) == debug::Runner::State::Failed);
        CHECK_EQ(b3.calls.size(), size_t{1});
        CHECK(out3.lines().back().rfind("FEHLER: Skript Zeile 2: ", 0) == 0);
    }

    // quit beendet mit Code, Rest bleibt liegen.
    const Bench b4;
    debug::Runner r4(b4.reg, "Skript", kLineNumbers);
    r4.add_text("quit 7\necho nie");
    debug::Output out4;
    CHECK(r4.step(out4) == debug::Runner::State::Quit);
    CHECK_EQ(r4.quit_code(), 7);
    CHECK(b4.calls.empty());

    // abandon: Engine endet, Skript wartet noch.
    const Bench b5;
    debug::Runner r5(b5.reg, "Skript", kLineNumbers);
    r5.add_text("until\necho x");
    debug::Output out5;
    r5.step(out5);
    r5.abandon("Engine beendet", out5);
    CHECK(r5.state() == debug::Runner::State::Failed);
    CHECK(out5.lines().back().find("wartet auf: flag") != std::string::npos);
}

TEST("core: debug Registry ohne Groß-/Kleinschreibung, Verdecken und Abmelden") {
    debug::Registry reg;
    int which = 0;
    const auto h1 = reg.add("Units", "units alt", [&](const debug::Args&, debug::Output&) {
        which = 1;
        return debug::Outcome::done();
    });
    {
        const debug::Registration later(reg, reg.add("units", "units neu", [&](const debug::Args&, debug::Output&) {
            which = 2;
            return debug::Outcome::done();
        }));
        debug::Output out;
        REQUIRE(reg.find("UNITS") != nullptr);
        (*reg.find("UNITS"))(debug::Args{}, out);
        CHECK_EQ(which, 2);
        CHECK_EQ(reg.list().size(), size_t{1});
        CHECK_EQ(reg.list()[0].usage, std::string("units neu"));
    }
    debug::Output out;
    (*reg.find("units"))(debug::Args{}, out);
    CHECK_EQ(which, 1);
    reg.remove(h1);
    CHECK(reg.find("units") == nullptr);
    // Aktives Register ist ohne Engine leer.
    CHECK(debug::active() == nullptr);
}

TEST("core: debug Ziele art:name lösen auf, verdecken und melden ab") {
    debug::Registry reg;
    const auto h = reg.add_target("Unit", "unit:LABEL|ID",
                                  [](std::string_view name, std::string& error) -> std::optional<debug::Point> {
                                      if (name == "Reid") return debug::Point{100, 200};
                                      error = "keine Einheit " + std::string(name);
                                      return std::nullopt;
                                  });
    std::string error;
    bool known = false;
    const auto p = reg.resolve_target("UNIT:Reid", error, known);
    CHECK(known);
    REQUIRE(p.has_value());
    CHECK(*p == (debug::Point{100, 200}));
    CHECK(!reg.resolve_target("unit:Bug", error, known).has_value());
    CHECK(known);
    CHECK_EQ(error, std::string("keine Einheit Bug"));
    // Unbekannte Art, kein Doppelpunkt, leere Art: kein Ziel dieser Form.
    CHECK(!reg.resolve_target("world:1,2", error, known).has_value());
    CHECK(!known);
    CHECK(!reg.resolve_target("Training", error, known).has_value());
    CHECK(!known);
    CHECK(!reg.resolve_target(":x", error, known).has_value());
    CHECK(!known);
    {
        const debug::Registration later(reg, reg.add_target("unit", "unit neu", [](std::string_view, std::string&) {
            return std::optional<debug::Point>(debug::Point{1, 2});
        }));
        CHECK(*reg.resolve_target("unit:Reid", error, known) == (debug::Point{1, 2}));
        CHECK_EQ(reg.targets().size(), size_t{1});
        CHECK_EQ(reg.targets()[0].usage, std::string("unit neu"));
    }
    CHECK(*reg.resolve_target("unit:Reid", error, known) == (debug::Point{100, 200}));
    reg.remove(h);
    CHECK(!reg.resolve_target("unit:Reid", error, known).has_value());
    CHECK(!known);
    CHECK(reg.targets().empty());
}
