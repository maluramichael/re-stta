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

// ---------------------------------------------------------------- Script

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

bool Script::check() {
    std::vector<size_t> open;  // offene Blöcke
    for (size_t i = checked_; i < lines_.size(); ++i) {
        Line& l = lines_[i];
        Result<ParsedLine> parsed = parse_line(l.text);
        std::string name;
        if (parsed) {
            name = parsed->name;
        } else {
            // Eine kaputte Zeile meldet der Abarbeiter, wenn er sie erreicht; ein kaputter Blockbefehl fällt hier auf.
            const std::vector<std::string_view> words = text::split_ws(l.text);
            if (!words.empty()) name = std::string(words.front());
            for (char& c : name)
                if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        }
        if (name == "repeat")
            l.op = Op::Repeat;
        else if (name == "while")
            l.op = Op::While;
        else if (name == "if")
            l.op = Op::If;
        else if (name == "else")
            l.op = Op::Else;
        else if (name == "end")
            l.op = Op::End;
        else
            continue;
        if (!parsed) return report_error(l.number, parsed.error() + ": " + l.text);
        const Args& a = parsed->args;

        switch (l.op) {
            case Op::Repeat: {
                const std::optional<int> n = a.integer(0);
                if (a.size() != 1 || !n || *n < 0 || *n > kMaxRepeat)
                    return report_error(l.number, "repeat N mit N von 0 bis " + std::to_string(kMaxRepeat));
                l.count = *n;
                open.push_back(i);
                break;
            }
            case Op::While:
            case Op::If: {
                const std::string usage = l.op == Op::While ? "while [not] cmd \"BEFEHL\" \"TEXT\" [MAX]"
                                                            : "if [not] cmd \"BEFEHL\" \"TEXT\"";
                size_t k = 0;
                if (a.size() > k && !a.quoted(k) && files::iequals(a[k], "not")) {
                    l.negate = true;
                    ++k;
                }
                if (a.size() < k + 3 || a.quoted(k) || !files::iequals(a[k], "cmd"))
                    return report_error(l.number, usage);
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
                open.push_back(i);
                break;
            }
            case Op::Else: {
                if (!a.empty()) return report_error(l.number, "else ohne Argumente");
                if (open.empty() || lines_[open.back()].op != Op::If) return report_error(l.number, "else ohne if");
                Line& head = lines_[open.back()];
                if (head.other != 0) return report_error(l.number, "zweites else in einem if");
                head.other = i;  // ein else steht nie in Zeile 0, davor kommt sein if
                l.opener = open.back();
                break;
            }
            case Op::End: {
                if (!a.empty()) return report_error(l.number, "end ohne Argumente");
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
                break;
            }
            case Op::Plain:
                break;
        }
    }
    if (!open.empty()) {
        const Line& head = lines_[open.back()];
        const char* what = head.op == Op::Repeat ? "repeat" : head.op == Op::While ? "while" : "if";
        return report_error(head.number, std::string(what) + " ohne end");
    }
    checked_ = lines_.size();
    return true;
}

bool Script::evaluate(const Registry& registry, Output& out, bool line_numbers, const Line& line, bool& holds) {
    const Result<std::vector<std::string>> r = run_query(registry, line.command);
    std::string echo = "> ";
    if (line_numbers) echo += "[" + std::to_string(line.number) + "] ";
    echo += text::trim(line.text);
    if (!r) {
        out.line(echo);
        return report_error(line.number, "Bedingung: " + r.error());
    }
    holds = any_line_contains(*r, line.needle) != line.negate;
    out.line(echo + (holds ? " => ja" : " => nein"));
    return true;
}

Script::Step Script::next(const Registry& registry, Output& out, bool line_numbers) {
    if (failed_ || (checked_ < lines_.size() && !check())) return failure_;
    while (pc_ < lines_.size()) {
        const size_t at = pc_;
        // Verweise in lines_ gelten nur in diesem Durchlauf: ein Handler einer Bedingung darf Zeilen anhängen.
        const Line line = lines_[at];
        switch (line.op) {
            case Op::Plain:
                ++pc_;
                return Step{Kind::Command, line.number, line.text};
            case Op::Repeat: {
                std::string echo = "> ";
                if (line_numbers) echo += "[" + std::to_string(line.number) + "] ";
                echo += text::trim(line.text);
                out.line(echo);
                if (line.count == 0) {
                    pc_ = line.end + 1;
                } else {
                    loops_.push_back({at, line.count});
                    ++pc_;
                }
                break;
            }
            case Op::While: {
                bool holds = false;
                if (!evaluate(registry, out, line_numbers, line, holds)) return failure_;
                const bool running = !loops_.empty() && loops_.back().opener == at;
                if (!holds) {
                    if (running) loops_.pop_back();
                    pc_ = line.end + 1;
                    break;
                }
                if (!running) loops_.push_back({at, 0});
                if (++loops_.back().count > line.count) {
                    report_error(line.number, "while nach " + std::to_string(line.count) + " Durchläufen ohne Ende");
                    return failure_;
                }
                ++pc_;
                break;
            }
            case Op::If: {
                bool holds = false;
                if (!evaluate(registry, out, line_numbers, line, holds)) return failure_;
                // other ist das else (dann dahinter weiter) oder das end.
                pc_ = holds ? at + 1 : line.other + 1;
                break;
            }
            case Op::Else:
                pc_ = line.end + 1;
                break;  // Ende des erfüllten Zweigs
            case Op::End: {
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
                break;
            }
        }
    }
    return Step{};
}

}  // namespace restta::debug
