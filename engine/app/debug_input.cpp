// Eingabebefehle der Debug-Schnittstelle (app/debug_input.h).
#include "app/debug_input.h"

#include "app/command_line.h"
#include "app/key_combo.h"
#include "app/screenshot.h"
#include "core/files.h"
#include "render/renderer.h"
#include "ui/debug_ui.h"

#include <optional>
#include <string>
#include <vector>

namespace restta::app {

namespace {

constexpr int kInputTimeout = 600;  // Bilder, bis eine Eingabe verarbeitet sein muss
constexpr int kDefaultDragSteps = 10;

// Woher point_arg Punkte nimmt: Klickziele des Registers, Argumente des Befehls und die logische Fläche.
struct PointSource {
    const debug::Registry& registry;
    const debug::Args& args;
    int width = 0;
    int height = 0;
};

// Punkt eines Arguments für click und drag: zuerst ein Klickziel "art:name" (seit Welle 6), dann "X,Y". Leer mit
// error, wenn das Wort ein Ziel ist, das nicht passt, oder weder Ziel noch Punkt ist (dann error leer).
std::optional<debug::Point> point_arg(const PointSource& src, size_t i, std::string& error) {
    error.clear();
    const debug::Args& a = src.args;
    if (!a.quoted(i)) {
        const TargetPoint t = resolve_target_point(src.registry, a[i], src.width, src.height);
        if (t.target) {
            if (!t.ok) {
                error = a[i] + ": " + t.error;
                return std::nullopt;
            }
            return debug::Point{t.x, t.y};
        }
    }
    return a.point(i);
}

// Ereignis an den Fensterpunkt zum logischen Pixel (x, y) wie bei --click.
void place_event(const render::Display& d, debug::Point p, platform::Event& e) {
    const input::Point w = logical_to_window(d, p.x, p.y);
    e.x = w.x;
    e.y = w.y;
}

// Zusätze von click.
struct ClickOptions {
    uint8_t button = platform::MouseLeft;
    std::optional<platform::Key> modifier;  // gehalten von vor dem Klick bis einen Tick danach
};

// Fehlertext bei einem unbekannten Zusatz.
std::optional<std::string> parse_click_options(const debug::Args& a, ClickOptions& o) {
    for (size_t i = 1; i < a.size(); ++i) {
        if (files::iequals(a[i], "right"))
            o.button = platform::MouseRight;
        else if (files::iequals(a[i], "shift"))
            o.modifier = platform::Key::LeftShift;
        else if (files::iequals(a[i], "ctrl"))
            o.modifier = platform::Key::LeftCtrl;
        else if (!files::iequals(a[i], "left"))
            return "click: left, right, shift oder ctrl, nicht " + a[i];
    }
    return std::nullopt;
}

// Punkt des Klicks: Klickziel, X,Y oder Widget über ui (Ausgabe "klick ..."). Fehlertext, wenn nichts passt.
std::optional<std::string> click_point(const DebugInputContext& ctx, const debug::Args& a, debug::Output& out,
                                       debug::Point& p) {
    const render::Display& d = ctx.renderer.display();
    const TargetPoint target = resolve_target_point(ctx.registry, a[0], d.logical_width(), d.logical_height());
    if (target.target && !a.quoted(0)) {
        // Klickziel "art:name" (unit:Reid, world:300,150): nur der Bildschirmpunkt, geklickt wird wie X,Y.
        if (!target.ok) return "click " + a[0] + ": " + target.error;
        p = debug::Point{target.x, target.y};
        out.print("klick %s -> %d,%d", a[0].c_str(), p.x, p.y);
        return std::nullopt;
    }
    if (const auto q = a.point(0)) {
        p = *q;
        if (p.x < 0 || p.y < 0 || p.x >= d.logical_width() || p.y >= d.logical_height())
            return "click: Punkt außerhalb der Fläche " + std::to_string(d.logical_width()) + "x" +
                   std::to_string(d.logical_height());
        out.print("klick %d,%d", p.x, p.y);
        return std::nullopt;
    }
    const std::vector<ui::DebugLayer> layers = ctx.con.layers();
    const ui::ClickPoint cp = ui::resolve_click(layers, a[0]);
    if (!cp.ok) return "click " + a[0] + ": " + cp.error;
    p = debug::Point{cp.x, cp.y};
    out.print("klick %s -> %d,%d (%s)", a[0].c_str(), p.x, p.y, layers[cp.layer].title.c_str());
    return std::nullopt;
}

// Bewegen und Drücken sofort, Loslassen nach einem Tick, die gehaltene Taste davor und danach. Rückgabe: Tick, ab dem
// der Klick verarbeitet ist.
uint64_t inject_click(const DebugInputContext& ctx, debug::Point p, const ClickOptions& o) {
    DebugConsole& con = ctx.con;
    platform::Event move;
    move.type = platform::EventType::MouseMove;
    place_event(ctx.renderer.display(), p, move);
    platform::Event down = move;
    down.type = platform::EventType::MouseDown;
    down.button = o.button;
    platform::Event up = move;
    up.type = platform::EventType::MouseUp;
    up.button = o.button;
    const uint64_t t0 = con.ticks();
    if (o.modifier) {
        platform::Event hold;
        hold.type = platform::EventType::KeyDown;
        hold.key = *o.modifier;
        con.inject(hold);
        hold.type = platform::EventType::KeyUp;
        con.schedule(hold, t0 + 2);  // nach dem Loslassen der Maustaste
    }
    con.inject(move);
    con.inject(down);
    con.schedule(up, t0 + 1);  // nachdem ein Tick das Drücken gesehen hat
    return t0 + (o.modifier ? 3 : 2);
}

debug::Outcome click_command(const DebugInputContext& ctx, const debug::Args& a, debug::Output& out) {
    if (a.empty() || a.size() > 3) return debug::Outcome::failed("click NAME|ID|X,Y [right] [shift|ctrl]");
    ClickOptions o;
    if (auto e = parse_click_options(a, o)) return debug::Outcome::failed(std::move(*e));
    if (!ctx.renderer.ready()) return debug::Outcome::failed("click: keine Anzeige");
    debug::Point p;
    if (auto e = click_point(ctx, a, out, p)) return debug::Outcome::failed(std::move(*e));
    const uint64_t end = inject_click(ctx, p, o);
    DebugConsole& con = ctx.con;
    return debug::Outcome::pending([&con, end] { return con.ticks() >= end; }, kInputTimeout,
                                   "Klick verarbeitet (Ticks laufen nicht)");
}

// Zusätze von drag.
struct DragOptions {
    uint8_t button = platform::MouseLeft;
    int steps = kDefaultDragSteps;
};

// Fehlertext bei einem unbekannten Zusatz.
std::optional<std::string> parse_drag_options(const debug::Args& a, DragOptions& o) {
    for (size_t i = 2; i < a.size(); ++i) {
        if (files::iequals(a[i], "left"))
            o.button = platform::MouseLeft;
        else if (files::iequals(a[i], "right"))
            o.button = platform::MouseRight;
        else if (const auto n = a.integer(i); n && *n >= 1 && *n <= 1000)
            o.steps = *n;
        else
            return "drag: unbekanntes Argument " + a[i];
    }
    return std::nullopt;
}

struct DragPath {
    debug::Point from, to;
};

// Drücken am Anfang, je Schritt ein Tick mit MouseDelta und MouseMove, Loslassen am Ende. Rückgabe: Tick, ab dem das
// Ziehen verarbeitet ist.
uint64_t inject_drag(const DebugInputContext& ctx, const DragPath& path, const DragOptions& o) {
    DebugConsole& con = ctx.con;
    const render::Display& d = ctx.renderer.display();
    const debug::Point p1 = path.from, p2 = path.to;
    const int steps = o.steps;
    const uint64_t t0 = con.ticks();
    platform::Event move;
    move.type = platform::EventType::MouseMove;
    place_event(d, p1, move);
    platform::Event down = move;
    down.type = platform::EventType::MouseDown;
    down.button = o.button;
    con.inject(move);
    con.inject(down);
    debug::Point last = p1;
    for (int i = 1; i <= steps; ++i) {
        platform::Event m;
        m.type = platform::EventType::MouseMove;
        const debug::Point at{p1.x + (p2.x - p1.x) * i / steps, p1.y + (p2.y - p1.y) * i / steps};
        place_event(d, at, m);
        // Rohbewegung wie WM_INPUT (Kamera dreht über InputFrame dx/dy, input/mission_input.cpp).
        platform::Event delta;
        delta.type = platform::EventType::MouseDelta;
        // In logical pixels, not window pixels: a drag turns the camera by the same angle at every window size.
        delta.dx = at.x - last.x;
        delta.dy = at.y - last.y;
        last = at;
        con.schedule(delta, t0 + static_cast<uint64_t>(i));
        con.schedule(m, t0 + static_cast<uint64_t>(i));
    }
    platform::Event up;
    up.type = platform::EventType::MouseUp;
    up.button = o.button;
    place_event(d, p2, up);
    con.schedule(up, t0 + static_cast<uint64_t>(steps) + 1);
    return t0 + static_cast<uint64_t>(steps) + 2;
}

debug::Outcome drag_command(const DebugInputContext& ctx, const debug::Args& a, debug::Output& out) {
    if (a.size() < 2 || a.size() > 4) return debug::Outcome::failed("drag X1,Y1 X2,Y2 [left|right] [SCHRITTE]");
    DragOptions o;
    if (auto e = parse_drag_options(a, o)) return debug::Outcome::failed(std::move(*e));
    if (!ctx.renderer.ready()) return debug::Outcome::failed("drag: keine Anzeige");
    const render::Display& d = ctx.renderer.display();
    // Klickziele zuerst (seit Welle 6), dann X,Y.
    const PointSource src{ctx.registry, a, d.logical_width(), d.logical_height()};
    std::string e1, e2;
    const auto p1 = point_arg(src, 0, e1);
    const auto p2 = point_arg(src, 1, e2);
    if (!p1 || !p2) {
        const std::string why = !e1.empty() ? e1 : e2;
        return debug::Outcome::failed(why.empty() ? std::string("drag X1,Y1 X2,Y2 [left|right] [SCHRITTE]")
                                                  : "drag " + why);
    }
    const uint64_t end = inject_drag(ctx, DragPath{*p1, *p2}, o);
    out.print("ziehen %d,%d -> %d,%d, %s, %d Schritte", p1->x, p1->y, p2->x, p2->y,
              o.button == platform::MouseRight ? "rechts" : "links", o.steps);
    DebugConsole& con = ctx.con;
    return debug::Outcome::pending([&con, end] { return con.ticks() >= end; }, kInputTimeout + o.steps * 4,
                                   "Ziehen verarbeitet (Ticks laufen nicht)");
}

debug::Outcome key_command(DebugConsole& con, const debug::Args& a, debug::Output& out) {
    if (a.empty() || a.size() > 2) return debug::Outcome::failed("key NAME [TICKS]");
    const auto combo = key_combo_from_name(a[0]);
    if (!combo) return debug::Outcome::failed("key: unbekannter Tastenname " + a[0]);
    int hold = 1;
    if (a.size() == 2) {
        const auto n = a.integer(1);
        if (!n || *n < 1) return debug::Outcome::failed("key: TICKS ab 1");
        hold = *n;
    }
    const uint64_t t0 = con.ticks();
    for (const TimedKeyEvent& e : key_combo_events(*combo, hold)) {
        if (e.after_ticks == 0)
            con.inject(e.event);
        else
            con.schedule(e.event, t0 + e.after_ticks);
    }
    out.print("taste %s, %d Ticks", a[0].c_str(), hold);
    const uint64_t end = t0 + key_combo_ticks(*combo, hold);
    return debug::Outcome::pending([&con, end] { return con.ticks() >= end; }, kInputTimeout + hold * 4,
                                   "Taste verarbeitet (Ticks laufen nicht)");
}

debug::Outcome shot_command(const DebugInputContext& ctx, const debug::Args& a, debug::Output& out) {
    if (a.size() != 1) return debug::Outcome::failed("shot PFAD");
    if (!ctx.renderer.ready()) return debug::Outcome::failed("shot: keine Anzeige");
    const render::Display& d = ctx.renderer.display();
    const std::vector<uint8_t> rgb = ctx.renderer.read_logical_rgb();
    const std::string path = ctx.con.resolve_path(a[0]);
    if (!write_png_file(path, d.logical_width(), d.logical_height(), rgb))
        return debug::Outcome::failed("shot: " + path + " nicht geschrieben");
    out.print("bild %llu -> %s (%dx%d)", static_cast<unsigned long long>(ctx.con.frame()), path.c_str(),
              d.logical_width(), d.logical_height());
    return debug::Outcome::done();
}

}  // namespace

void add_input_commands(debug::Registry& r, const DebugInputContext& ctx) {
    r.add("click",
          "click NAME|ID|X,Y|ART:ZIEL [right] [shift|ctrl]: Klick (Klickziel, Name/Kennung über ui zur Mitte), "
          "wartet bis zum Loslassen; shift und ctrl halten die Taste während des Klicks (Auswahl ergänzen)",
          [ctx](const debug::Args& a, debug::Output& out) { return click_command(ctx, a, out); });
    r.add("drag",
          "drag X1,Y1|ART:ZIEL X2,Y2|ART:ZIEL [left|right] [SCHRITTE]: Ziehen, je Schritt ein Tick (Vorgabe 10)",
          [ctx](const debug::Args& a, debug::Output& out) { return drag_command(ctx, a, out); });
    DebugConsole& con = ctx.con;
    r.add("key",
          "key NAME [TICKS]: Taste drücken (auch Ctrl+A, Alt+3, Shift+F1), TICKS Ticks halten (Vorgabe 1), wartet bis "
          "zum Loslassen",
          [&con](const debug::Args& a, debug::Output& out) { return key_command(con, a, out); });
    r.add("shot", "shot PFAD: Rückpuffer als PNG (relativ: Ordner des Skripts bzw. des Live-Kanals)",
          [ctx](const debug::Args& a, debug::Output& out) { return shot_command(ctx, a, out); });
}

}  // namespace restta::app
