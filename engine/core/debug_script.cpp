// Ablaufsteuerung der Debug-Skripte (core/debug_script.h).
#include "core/debug_script.h"

#include "core/debug_commands.h"
#include "core/files.h"
#include "core/text.h"

#include <optional>
#include <utility>

namespace restta::debug {

namespace {

std::string quoted(std::string_view s) {
    return "\"" + std::string(s) + "\"";
}

}  // namespace

Result<std::vector<std::string>> run_query(const Registry& registry, std::string_view command_line) {
    Result<ParsedLine> parsed = parse_line(command_line);
    if (!parsed) return Error{parsed.error() + ": " + std::string(command_line)};
    if (parsed->name.empty()) return Error{"leere Abfrage"};
    const Handler* h = registry.find(parsed->name);
    if (!h) return Error{"unbekannter Befehl " + quoted(parsed->name)};
    // Kopie: der Handler darf an- und abmelden, dabei wandern die Einträge des Registers.
    const Handler handler = *h;
    Output silent;
    const Outcome o = handler(parsed->args, silent);
    switch (o.kind()) {
        case Outcome::Kind::Done:
            break;
        case Outcome::Kind::Failed:
            return Error{o.message()};
        case Outcome::Kind::Pending:
            return Error{"Abfrage " + quoted(command_line) + " will warten"};
        case Outcome::Kind::Quit:
            return Error{"Abfrage " + quoted(command_line) + " will beenden"};
    }
    return std::vector<std::string>(silent.lines());
}

bool any_line_contains(std::span<const std::string> lines, std::string_view text) {
    for (const std::string& line : lines)
        if (contains_nocase(line, text)) return true;
    return false;
}

uint32_t add_waitcmd(Registry& registry) {
    const Registry* reg = &registry;
    return registry.add("waitcmd",
                        "waitcmd \"BEFEHL\" \"TEXT\" [T]: warten, bis die Ausgabe von BEFEHL den TEXT enthält",
                        [reg](const Args& a, Output& out) {
                            if (a.size() < 2 || a.size() > 3) return Outcome::failed("waitcmd \"BEFEHL\" \"TEXT\" [T]");
                            int timeout = kDefaultQueryTimeout;
                            if (a.size() == 3) {
                                const std::optional<int> t = a.integer(2);
                                if (!t || *t <= 0) return Outcome::failed("waitcmd: T ist eine Zahl über 0");
                                timeout = *t;
                            }
                            const std::string& command = a[0];
                            const std::string& needle = a[1];
                            const Result<std::vector<std::string>> now = run_query(*reg, command);
                            if (!now) return Outcome::failed("waitcmd: " + now.error());
                            if (any_line_contains(*now, needle)) {
                                out.line("erfüllt");
                                return Outcome::done();
                            }
                            // Das Warten nimmt Kopien mit (die Verweise gelten nur jetzt) und hängt nicht am Anmelder
                            // (Einsatz).
                            return Outcome::pending(
                                [reg, command, needle] {
                                    const Result<std::vector<std::string>> r = run_query(*reg, command);
                                    return r.ok() && any_line_contains(*r, needle);
                                },
                                timeout, "waitcmd " + quoted(command) + " " + quoted(needle));
                        });
}

// Script

namespace {

// Name des Befehls einer Zeile. Eine kaputte Zeile meldet der Abarbeiter, wenn er sie erreicht; ein kaputter
// Blockbefehl fällt aber schon beim Prüfen auf (erstes Wort, klein).
std::string command_name(const Result<ParsedLine>& parsed, std::string_view text) {
    if (parsed) return parsed->name;
    std::string name;
    const std::vector<std::string_view> words = text::split_ws(text);
    if (!words.empty()) name = std::string(words.front());
    for (char& c : name)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return name;
}

// Wiedergabe einer Blockzeile im Log: "> [Nummer] Zeile".
std::string echo_line(int number, std::string_view text, bool line_numbers) {
    std::string echo = "> ";
    if (line_numbers) echo += "[" + std::to_string(number) + "] ";
    echo += text::trim(text);
    return echo;
}

}  // namespace

void Script::add(int number, std::string_view text) {
    Line l;
    l.number = number;
    l.text = std::string(text);
    lines_.push_back(std::move(l));
}

void Script::clear() {
    lines_.clear();
    loops_.clear();
    pc_ = 0;
    checked_ = 0;
    failed_ = false;
    failure_ = Step{};
}

bool Script::report_error(int line, std::string text) {
    failed_ = true;
    failure_ = Step{Kind::Failed, line, std::move(text)};
    return false;
}

Script::Op Script::op_of(std::string_view name) {
    if (name == "repeat") return Op::Repeat;
    if (name == "while") return Op::While;
    if (name == "if") return Op::If;
    if (name == "else") return Op::Else;
    if (name == "end") return Op::End;
    return Op::Plain;
}

bool Script::check() {
    std::vector<size_t> open;  // offene Blöcke
    for (size_t i = checked_; i < lines_.size(); ++i) {
        Line& l = lines_[i];
        const Result<ParsedLine> parsed = parse_line(l.text);
        const Op op = op_of(command_name(parsed, l.text));
        if (op == Op::Plain) continue;
        l.op = op;
        if (!parsed) return report_error(l.number, parsed.error() + ": " + l.text);
        if (!check_block(l, i, parsed->args, open)) return false;
    }
    if (!open.empty()) {
        const Line& head = lines_[open.back()];
        const char* what = head.op == Op::Repeat ? "repeat" : head.op == Op::While ? "while" : "if";
        return report_error(head.number, std::string(what) + " ohne end");
    }
    checked_ = lines_.size();
    return true;
}

bool Script::check_block(Line& l, size_t i, const Args& a, std::vector<size_t>& open) {
    switch (l.op) {
        case Op::Repeat:
            if (!check_repeat(l, a)) return false;
            open.push_back(i);
            break;
        case Op::While:
        case Op::If:
            if (!check_condition(l, a)) return false;
            open.push_back(i);
            break;
        case Op::Else:
            if (!a.empty()) return report_error(l.number, "else ohne Argumente");
            return check_else(l, i, open);
        case Op::End:
            if (!a.empty()) return report_error(l.number, "end ohne Argumente");
            return check_end(l, i, open);
        case Op::Plain:
            break;
    }
    return true;
}

bool Script::check_repeat(Line& l, const Args& a) {
    const std::optional<int> n = a.integer(0);
    if (a.size() != 1 || !n || *n < 0 || *n > kMaxRepeat)
        return report_error(l.number, "repeat N mit N von 0 bis " + std::to_string(kMaxRepeat));
    l.count = *n;
    return true;
}

bool Script::check_condition(Line& l, const Args& a) {
    const std::string usage =
        l.op == Op::While ? "while [not] cmd \"BEFEHL\" \"TEXT\" [MAX]" : "if [not] cmd \"BEFEHL\" \"TEXT\"";
    size_t k = 0;
    if (a.size() > k && !a.quoted(k) && files::iequals(a[k], "not")) {
        l.negate = true;
        ++k;
    }
    if (a.size() < k + 3 || a.quoted(k) || !files::iequals(a[k], "cmd")) return report_error(l.number, usage);
    l.command = a[k + 1];
    l.needle = a[k + 2];
    k += 3;
    l.count = kDefaultLoopLimit;
    if (l.op == Op::While && a.size() == k + 1) {
        const std::optional<int> max = a.integer(k);
        if (!max || *max <= 0 || *max > kMaxRepeat) return report_error(l.number, usage);
        l.count = *max;
        ++k;
    }
    if (a.size() != k) return report_error(l.number, usage);
    l.other = 0;
    return true;
}

bool Script::check_else(Line& l, size_t i, const std::vector<size_t>& open) {
    if (open.empty() || lines_[open.back()].op != Op::If) return report_error(l.number, "else ohne if");
    Line& head = lines_[open.back()];
    if (head.other != 0) return report_error(l.number, "zweites else in einem if");
    head.other = i;  // ein else steht nie in Zeile 0, davor kommt sein if
    l.opener = open.back();
    return true;
}

bool Script::check_end(Line& l, size_t i, std::vector<size_t>& open) {
    if (open.empty()) return report_error(l.number, "end ohne Block");
    const size_t o = open.back();
    open.pop_back();
    Line& head = lines_[o];
    l.opener = o;
    head.end = i;
    if (head.op == Op::If) {
        if (head.other != 0)
            lines_[head.other].end = i;
        else
            head.other = i;
    }
    return true;
}

std::optional<bool> Script::evaluate(const Context& ctx, const Line& line) {
    const Result<std::vector<std::string>> r = run_query(ctx.registry, line.command);
    const std::string echo = echo_line(line.number, line.text, ctx.line_numbers);
    if (!r) {
        ctx.out.line(echo);
        report_error(line.number, "Bedingung: " + r.error());
        return std::nullopt;
    }
    const bool holds = any_line_contains(*r, line.needle) != line.negate;
    ctx.out.line(echo + (holds ? " => ja" : " => nein"));
    return holds;
}

Script::Step Script::next(const Registry& registry, Output& out, bool line_numbers) {
    if (failed_ || (checked_ < lines_.size() && !check())) return failure_;
    const Context ctx{registry, out, line_numbers};
    while (pc_ < lines_.size()) {
        const size_t at = pc_;
        // Verweise in lines_ gelten nur in diesem Durchlauf: ein Handler einer Bedingung darf Zeilen anhängen.
        const Line line = lines_[at];
        if (std::optional<Step> step = advance(ctx, at, line)) return std::move(*step);
    }
    return Step{};
}

std::optional<Script::Step> Script::advance(const Context& ctx, size_t at, const Line& line) {
    switch (line.op) {
        case Op::Plain:
            ++pc_;
            return Step{Kind::Command, line.number, line.text};
        case Op::Repeat:
            ctx.out.line(echo_line(line.number, line.text, ctx.line_numbers));
            if (line.count == 0) {
                pc_ = line.end + 1;
            } else {
                loops_.push_back({at, line.count});
                ++pc_;
            }
            break;
        case Op::While:
            return advance_while(ctx, at, line);
        case Op::If: {
            const std::optional<bool> holds = evaluate(ctx, line);
            if (!holds) return failure_;
            // other ist das else (dann dahinter weiter) oder das end.
            pc_ = *holds ? at + 1 : line.other + 1;
            break;
        }
        case Op::Else:
            pc_ = line.end + 1;
            break;  // Ende des erfüllten Zweigs
        case Op::End:
            return advance_end(line);
    }
    return std::nullopt;
}

std::optional<Script::Step> Script::advance_while(const Context& ctx, size_t at, const Line& line) {
    const std::optional<bool> holds = evaluate(ctx, line);
    if (!holds) return failure_;
    const bool running = !loops_.empty() && loops_.back().opener == at;
    if (!*holds) {
        if (running) loops_.pop_back();
        pc_ = line.end + 1;
        return std::nullopt;
    }
    if (!running) loops_.push_back({at, 0});
    if (++loops_.back().count > line.count) {
        report_error(line.number, "while nach " + std::to_string(line.count) + " Durchläufen ohne Ende");
        return failure_;
    }
    ++pc_;
    return std::nullopt;
}

std::optional<Script::Step> Script::advance_end(const Line& line) {
    const Op head = lines_[line.opener].op;
    if (head == Op::While) {
        pc_ = line.opener;
        return Step{Kind::Yield, line.number, {}};
    }
    if (head == Op::Repeat && !loops_.empty() && loops_.back().opener == line.opener) {
        if (--loops_.back().count > 0) {
            pc_ = line.opener + 1;
            return Step{Kind::Yield, line.number, {}};
        }
        loops_.pop_back();
    }
    ++pc_;
    return std::nullopt;
}

}  // namespace restta::debug
