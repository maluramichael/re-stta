// Regeln des Speed-Modus (app/speed.h).
#include "app/speed.h"

#include "core/files.h"

#include <cstdio>

namespace restta::app {

namespace {

// Befehle, die Bild oder gezeichnete Ansicht lesen: Rückpuffer (shot), aufgezeichnete Texte (texts, ui), Zählungen und
// Kamera des letzten Bildes (stats, state, camera), Bildschirmlage (units, unit), Zustand des Zeichners (unitdraw,
// hud).
constexpr std::string_view kOnce[] = {"shot",  "texts", "ui",       "stats", "state",
                                      "units", "unit",  "unitdraw", "hud",   "camera"};
constexpr std::string_view kInput[] = {"click", "drag", "key"};
// Teile von "state", die erst beim Zeichnen entstehen (Engine::debug_state_text: Pose der zuletzt gezeichneten Kamera,
// Ladebildschirm, Bildzähler). Alles andere dort ist Zustand der Logik.
constexpr std::string_view kDrawnState[] = {
    "kamera", "ziel=", "auge=", "abstand=", "gieren=", "nicken=", "bild:", "fps:", "ladebildschirm"};
// Logzeilen, die erst eine Zeichenebene schreibt (Engine::draw_loading_screen, take_shot): kopflos kämen sie sonst nie.
constexpr std::string_view kDrawnLog[] = {"ladebildschirm", "bildschirmfoto"};

bool names_one_of(std::string_view needle, std::span<const std::string_view> parts) {
    for (const std::string_view part : parts)
        if (debug::contains_nocase(needle, part)) return true;
    return false;
}

PictureNeed need_of_line(std::string_view command_line) {
    const Result<debug::ParsedLine> p = debug::parse_line(command_line);
    if (!p || p->name.empty()) return PictureNeed::None;
    return picture_need(p->name, p->args);
}

}  // namespace

std::string_view jump_reason_name(JumpReason why) {
    switch (why) {
        case JumpReason::Load:
            return "Laden";
        case JumpReason::Skip:
            return "Überspringen";
        case JumpReason::SceneChange:
            return "Szenenwechsel";
    }
    return "?";
}

std::string speed_summary(uint64_t ticks, double tick_hz, double seconds) {
    const double game = tick_hz > 0.0 ? static_cast<double>(ticks) / tick_hz : 0.0;
    char buf[160];
    std::snprintf(buf, sizeof buf, "Speed-Modus: %.2f s Spielzeit in %.2f s (%.1f-fach, %llu Ticks)", game, seconds,
                  seconds > 0.0 ? game / seconds : 0.0, static_cast<unsigned long long>(ticks));
    return buf;
}

std::string speed_state_text(int speed, bool headless) {
    if (!is_speed_mode(speed, headless)) return {};
    return "speed: " + std::to_string(speed) + "\nkopflos: " + (headless ? "ja" : "nein") + "\n";
}

PictureNeed picture_need(std::string_view name, const debug::Args& args) {
    for (const std::string_view n : kInput)
        if (name == n) return PictureNeed::Input;
    for (const std::string_view n : kOnce)
        if (name == n) return PictureNeed::Once;
    if (name == "waitfor") {
        // waitfor text und ui sehen das letzte Bild; state und log nur bei dem, was erst beim Zeichnen entsteht.
        const bool drawn = files::iequals(args[0], "text") || files::iequals(args[0], "ui") ||
                           (files::iequals(args[0], "state") && names_one_of(args[1], kDrawnState)) ||
                           (files::iequals(args[0], "log") && names_one_of(args[1], kDrawnLog));
        return drawn ? PictureNeed::Watch : PictureNeed::None;
    }
    if (name == "waitcmd") {
        // waitcmd "BEFEHL" "TEXT" (mission/autopilot.h): wie der Befehl darin.
        return need_of_line(args[0]) == PictureNeed::None ? PictureNeed::None : PictureNeed::Watch;
    }
    return PictureNeed::None;
}

namespace {

// Zeile in einem Block: Bedingung "while|if [not] cmd BEFEHL TEXT" (opens) bzw. Befehl im Block.
PictureNeed block_line_need(const debug::ParsedLine& p, bool opens) {
    if (!opens) return picture_need(p.name, p.args);
    PictureNeed need = PictureNeed::None;
    for (size_t a = 0; a + 1 < p.args.size(); ++a)
        if (files::iequals(p.args[a], "cmd")) need = need_of_line(p.args[a + 1]);
    return need;
}

}  // namespace

ScriptChunk next_chunk(std::span<const std::string> lines, size_t first) {
    ScriptChunk c;
    int depth = 0;
    for (size_t i = first; i < lines.size(); ++i) {
        ++c.lines;
        const Result<debug::ParsedLine> p = debug::parse_line(lines[i]);
        if (!p) {  // kaputte Zeile: der Abarbeiter meldet sie
            c.command = true;
            if (depth == 0) break;
            continue;
        }
        const std::string& name = p->name;
        if (name.empty()) {
            if (depth == 0) break;
            continue;
        }
        c.command = true;
        const bool opens = name == "repeat" || name == "while" || name == "if";
        if (opens) {
            ++depth;
            c.block = true;
        }
        if (c.block) {
            if (block_line_need(*p, opens) != PictureNeed::None) c.need = PictureNeed::Once;
        } else {
            c.need = picture_need(name, p->args);
        }
        if (name == "end") --depth;
        if (depth <= 0) break;
    }
    return c;
}

}  // namespace restta::app
