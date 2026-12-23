// Befehle der Debug-Schnittstelle, die Zustand der Engine brauchen (app/debug_console.h, docs/engine.md Abschnitt
// Debug-Schnittstelle). Nutzt den Renderer (shot, stats): Diese Datei darf kein Test brauchen (architektur.md 10).
//
// Befehle (Wartezeiten in gezeichneten Bildern, Eingaben in Logikticks):
//   help                          alle Befehle
//   echo TEXT                     TEXT ausgeben
//   wait N                        N Bilder warten
//   quit [CODE]                   Engine beenden, Exit-Code CODE (Vorgabe 0)
//   ui                            Widget-Bäume aller Ebenen, oberste zuerst
//   texts                         Texte des letzten Bildes (Zeichenschicht ui::FontSet)
//   click NAME|ID|X,Y [right]     Klick wie --click; NAME und ID über ui zur Mitte aufgelöst
//   drag X1,Y1 X2,Y2 [left|right] [SCHRITTE]   Ziehen, je Schritt ein Tick mit MouseMove und MouseDelta
//   key NAME [TICKS]              Taste wie --key (key_from_name), TICKS Ticks gehalten (Vorgabe 1)
//   shot PFAD                     Rückpuffer als PNG
//   state                         Bildschirme, Tasks, Einsatz, Kamera, Bild- und Tickzahl
//   stats                         Zählungen des letzten Bildes
//   waitfor text|ui|log|state "X" [TIMEOUT]   warten, bis die Bedingung gilt (Vorgabe 900 Bilder)
//   sweep                         Stand des Durchlaufs (--sweep, app/sweep.h; seit Welle 7)
//   result                        Ergebnis des zuletzt beendeten Einsatzes (app/mission_host.h; seit Welle 7)
//
// Seit Welle 6 (w6-zusammenbau): click, drag und waitfor ui lösen zuerst Klickziele "art:name" auf
// (debug::Registry::add_target, resolve_target_point in app/debug_console.h), dann wie bisher. Die Engine meldet das
// Klickziel world:X,Y[,Z] an (Punkt der Karte im zuletzt gezeichneten Bild des Einsatzes); unit: meldet
// w6-einsatzeinheiten an. help listet die Klickziele. state hat im Einsatz die Zeilen einheiten, gewählt (Auswahl der
// Einheiten), ziel, ausgang, saat, eingabe_frei, schlussblende; die Wahl des Einsatzes heißt jetzt einsatzwahl.
#include "app/engine.h"

#include "app/key_combo.h"
#include "app/route_host.h"
#include "app/screenshot.h"
#include "app/speed.h"
#include "core/debug_script.h"
#include "core/files.h"
#include "core/log.h"
#include "game/fade.h"
#include "ui/debug_ui.h"
#include "ui/loading_screen.h"

#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <typeinfo>

namespace restta::app {

namespace {

constexpr int kDefaultWaitTimeout = 900;  // Bilder (bei 30 bis 60 Bildern je Sekunde 15 bis 30 s)
constexpr int kInputTimeout = 600;        // Bilder, bis eine Eingabe verarbeitet sein muss
constexpr int kDefaultDragSteps = 10;

// Klassenname ohne Namensraum aus typeid (MSVC "class a::b::C", GCC/Clang "N1a1b1CE").
std::string short_type_name(const std::type_info& ti) {
    std::string n = ti.name();
    for (const char* p : {"class ", "struct "})
        if (n.rfind(p, 0) == 0) n = n.substr(std::strlen(p));
    if (const size_t c = n.rfind("::"); c != std::string::npos) return n.substr(c + 2);
    if (n.size() > 2 && n.front() == 'N' && n.back() == 'E') {
        // Itanium: Folge aus Länge und Name, der letzte ist die Klasse.
        std::string last;
        size_t i = 1;
        while (i < n.size() - 1 && n[i] >= '0' && n[i] <= '9') {
            size_t len = 0;
            while (i < n.size() && n[i] >= '0' && n[i] <= '9') len = len * 10 + static_cast<size_t>(n[i++] - '0');
            last = n.substr(i, len);
            i += len;
        }
        if (!last.empty()) return last;
    }
    return n;
}

std::string hex(int v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "0x%x", static_cast<unsigned>(v));
    return buf;
}

std::string quote(std::string_view utf8) {
    std::string out = "\"";
    // Eine Zeile je Eintrag: Steuerzeichen als Folge (Texte wie das Datum der Übersicht beginnen mit '\n').
    for (const char c : utf8) {
        if (c == '\n')
            out += "\\n";
        else if (c == '\r')
            out += "\\r";
        else if (c == '\t')
            out += "\\t";
        else {
            if (c == '"' || c == '\\') out += '\\';
            out += c;
        }
    }
    return out + "\"";
}

std::string rect_text(const ui::RectF& r) {
    char buf[96];
    std::snprintf(buf, sizeof buf, "[%g,%g %gx%g]", static_cast<double>(r.x0), static_cast<double>(r.y0),
                  static_cast<double>(r.width()), static_cast<double>(r.height()));
    return buf;
}

// Punkt eines Arguments für click und drag: zuerst ein Klickziel "art:name" (seit Welle 6), dann "X,Y". Leer mit
// error, wenn das Wort ein Ziel ist, das nicht passt, oder weder Ziel noch Punkt ist (dann error leer).
std::optional<debug::Point> point_arg(const debug::Registry& r, const debug::Args& a, size_t i, int w, int h,
                                      std::string& error) {
    error.clear();
    if (!a.quoted(i)) {
        const TargetPoint t = resolve_target_point(r, a[i], w, h);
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

// Wartezeit aus dem Argument i (Bilder), sonst die Vorgabe.
bool timeout_arg(const debug::Args& a, size_t i, int& out) {
    out = kDefaultWaitTimeout;
    if (i >= a.size()) return true;
    const auto v = a.integer(i);
    if (!v || *v < 1) return false;
    out = *v;
    return true;
}

// --script mit einer Route (Datei .route oder Ordner, app/route_host.h): der Leser übersetzt sie, ihre Hilfen kommen in
// den Zähler des Laufs. Ein Fehler (kein Verb eines Spielers, Datei nicht lesbar) lässt den Start scheitern.
void prepare_route(DebugConsole::Config& c, const CommandLine& cl, HelpCounter& helps) {
    const route::Plan plan = load_route(c.script_path, route_options(cl));
    for (const route::Error& e : plan.errors) log::error("Route %s", e.text().c_str());
    if (!plan.ok()) {
        c.script_error = "Route abgewiesen (" + std::to_string(plan.errors.size()) +
                         " Fehler, erster: " + plan.errors.front().text() + ")";
        return;
    }
    c.script_text = plan.text();
    // Für relative Pfade (shot) gilt der Ordner der Route.
    if (platform::path_kind(c.script_path) == platform::PathKind::Dir && c.script_path.back() != '/' &&
        c.script_path.back() != '\\')
        c.script_path += '/';
    helps.merge(plan.helps);
    log::info("Route: %zu Abschnitte, %s", plan.sections.size(), plan.helps.summary().c_str());
    if (!plan.gap.empty()) log::info("Route: endet an der Lücke %s", plan.gap.c_str());
}

}  // namespace

void Engine::open_debug() {
    DebugConsole::Config c;
    c.script_path = command_line_.script_path;
    if (!c.script_path.empty() && is_route_path(c.script_path)) prepare_route(c, command_line_, helps_);
    c.debug_dir = command_line_.debug_dir;
    // debug_out.txt neben die --settings-Datei, sonst in den Live-Ordner; nie in den Spielordner.
    if (!command_line_.settings_path.empty()) {
        const std::string& sp = command_line_.settings_path;
        const size_t sep = sp.find_last_of("/\\");
        c.out_file = (sep == std::string::npos ? std::string() : sp.substr(0, sep + 1)) + "debug_out.txt";
    } else if (!command_line_.debug_dir.empty()) {
        std::string d = command_line_.debug_dir;
        if (d.back() != '/' && d.back() != '\\') d += '/';
        c.out_file = d + "debug_out.txt";
    }
    DebugConsole::Hooks h;
    h.ticks = [this] { return loop_.ticks(); };
    h.inject = [this](const platform::Event& e) { on_event(e); };
    h.request_quit = [this] { request_end(); };  // im Schaufenster erst nach "fertig, Hilfen: n"
    debug_ = std::make_unique<DebugConsole>(std::move(c), std::move(h));
    fonts_.set_observer([this](const ui::DrawnText& t) { debug_->record_text(t); });
    debug_->add_layer_source([this](std::vector<ui::DebugLayer>& out) { debug_layers(out); });
    register_debug_commands();
}

void Engine::debug_layers(std::vector<ui::DebugLayer>& out) const {
    // Oberste zuerst: Ladebildschirm des Übergangs liegt über der Oberfläche (add_draw_layers).
    if (const ui::LoadingScreen* ls = loading_.screen(); ls && loading_.active()) {
        ui::DebugLayer l;
        l.title = "Ladebildschirm " + hex(ls->kind());
        l.root = &ls->ui();
        out.push_back(std::move(l));
    }
    // HUD des Einsatzes (Integration Welle 6, app/mission_systems.h).
    if (active_scene_ && active_scene_->extension()) active_scene_->extension()->debug_layers(out);
    if (screens_) {
        const bool front_end_input = !input_receiver_ && front_end_.input_count() > 0;
        for (size_t i = screens_->size(); i-- > 0;) {
            const ui::Screen* s = screens_->screen(i);
            if (!s) continue;
            ui::DebugLayer l;
            l.title = "Front End " + hex(s->kind()) + " " + short_type_name(typeid(*s));
            l.root = &s->ui();
            l.input = front_end_input && i + 1 == screens_->size();
            l.closing = screens_->closing(*s);
            out.push_back(std::move(l));
        }
    }
}

std::string Engine::debug_state_text() const {
    std::string out;
    char buf[512];
    std::snprintf(buf, sizeof buf, "bild: %llu\ntick: %llu (verworfen %llu)\nfps: %.1f\n",
                  static_cast<unsigned long long>(loop_.frames()), static_cast<unsigned long long>(loop_.ticks()),
                  static_cast<unsigned long long>(loop_.dropped_ticks()), loop_.fps().fps);
    out += buf;
    out += std::string("eingabe: ") + (input_receiver_ ? "einsatz" : "frontend") + "\n";
    out += std::string("welt_pausiert: ") + (loop_.world_paused() ? "ja" : "nein") + "\n";
    // Bildschirmstapel oberster zuerst.
    std::string stack;
    std::string top = "-";
    if (screens_) {
        for (size_t i = screens_->size(); i-- > 0;) {
            const ui::Screen* s = screens_->screen(i);
            if (!s) continue;
            std::string name = hex(s->kind()) + " " + short_type_name(typeid(*s));
            if (screens_->closing(*s)) name += " (schließt)";
            if (i + 1 == screens_->size()) top = name;
            if (!stack.empty()) stack += ", ";
            stack += name;
        }
    }
    out += "bildschirme: " + (stack.empty() ? std::string("-") : stack) + "\n";
    out += "oberster: " + top + "\n";
    out += std::string("ladebildschirm: ") + (loading_.active() ? "an" : "aus") + "\n";
    // Blenden: Deckkraft des schwarzen Bildes 1 bis 255, "aus" bei 0 (Bild voll sichtbar). Die Bildschirmblende gehört
    // der Bildschirmverwaltung (Wechsel zwischen Bildschirmen), die Wurzelblende der Ablaufsteuerung (Wechsel zwischen
    // Front End und Einsatz).
    const auto fade_text = [](const game::FadeState* f) {
        const int a = f && game::fade_draws(*f) ? game::fade_overlay_alpha(*f) : 0;
        return a == 0 ? std::string("aus") : std::to_string(a);
    };
    out += "bildschirmblende: " + fade_text(screens_ ? &screens_->fade() : nullptr) + "\n";
    out += "wurzelblende: " + fade_text(flow_ ? flow_->fade_state() : nullptr) + "\n";
    // Tasks in Baumreihenfolge.
    std::string tasks;
    kernel_.for_each_task([&](const Task& t, int depth) {
        if (!tasks.empty()) tasks += ", ";
        tasks += std::string(static_cast<size_t>(depth), '>');
        if (depth > 0) tasks += ' ';
        const std::string_view cn = kernel_.class_name(t.task_class());
        tasks += hex(t.task_class());
        if (!cn.empty()) tasks += " " + std::string(cn);
        if (kernel_.is_blocked(t.id())) tasks += " (gesperrt)";
    });
    out += "tasks: " + (tasks.empty() ? std::string("-") : tasks) + "\n";
    // Einsatz.
    if (const EngineMissionScene* s = active_scene_) {
        out += "einsatz: " + s->map_name() + (s->started() ? " läuft" : " lädt") + "\n";
        if (s->started()) {
            const input::CameraPose& p = s->stats().pose;
            std::snprintf(
                buf, sizeof buf,
                "kamera: ziel=(%.2f, %.2f, %.2f) auge=(%.2f, %.2f, %.2f) abstand=%.2f gieren=%.3f nicken=%.3f\n",
                static_cast<double>(p.target.x), static_cast<double>(p.target.y), static_cast<double>(p.target.z),
                static_cast<double>(p.eye.x), static_cast<double>(p.eye.y), static_cast<double>(p.eye.z),
                static_cast<double>(p.distance), static_cast<double>(p.yaw), static_cast<double>(p.pitch));
            out += buf;
        }
        // Seit Welle 6 (w6-zusammenbau): Laufzeitzustand des Einsatzes (nur lesen, Entscheidung 13.13).
        const MissionRuntime& rt = s->runtime();
        int human = 0, computer = 0, dead = 0;
        rt.units.for_each([&](const game::units::Unit& u) {
            if (!u.alive())
                ++dead;
            else if (u.side == game::units::Side::Human)
                ++human;
            else
                ++computer;
        });
        std::snprintf(buf, sizeof buf, "einheiten: %zu (mensch %d, computer %d, tot %d)\n", rt.units.size(), human,
                      computer, dead);
        out += buf;
        std::string chosen;
        for (const game::units::UnitId id : rt.units.selected()) {
            const game::units::Unit* u = rt.units.find(id);
            if (!chosen.empty()) chosen += ", ";
            chosen += std::to_string(id);
            if (u && !u->label.empty()) chosen += " " + u->label;
        }
        out += "gewählt: " + std::to_string(rt.units.selected().size()) +
               (chosen.empty() ? std::string() : " (" + chosen + ")") + "\n";
        std::snprintf(buf, sizeof buf, "ziel: %d (zeile %d)\n", rt.status.objective, rt.status.objective_line);
        out += buf;
        // Integration Welle 6: laufender Sprechkopf-Dialog (MissionStatus::dialogue), damit Prüfläufe auf das Ende
        // eines Dialogs warten können, der mehrmals vorkommt (SS3, SS9).
        out += "dialog: " + (rt.status.dialogue.empty() ? std::string("-") : rt.status.dialogue) + "\n";
        static const char* const kOutcome[] = {"läuft",       "gewonnen", "verloren",
                                               "abgebrochen", "neustart", "leutnant tot"};
        // Seit Welle 7: Ausgang der Szene (ein verlangtes Ende wie bei --sweep vor dem Stand der Steuerung).
        const size_t oi = static_cast<size_t>(rt.outcome());
        out += std::string("ausgang: ") + (oi < 6 ? kOutcome[oi] : "?") +
               (rt.status.outcome_reason.empty() ? std::string() : " (" + rt.status.outcome_reason + ")") + "\n";
        std::snprintf(buf, sizeof buf, "saat: %u\n", rt.seed());
        out += buf;
        out += std::string("eingabe_frei: ") + (mission_host_.input_enabled() ? "ja" : "nein") + "\n";
        out += std::string("schlussblende: ") + (mission_host_.end_fade_running() ? "läuft" : "aus") + "\n";
    } else {
        out += "einsatz: nein\n";
    }
    // Wahl des Einsatzes (Front End oder --mission). Bis Welle 5 hieß die Zeile "gewählt"; seit Welle 6 meint
    // "gewählt" die Auswahl der Einheiten im Einsatz (Auftrag w6-zusammenbau).
    if (const auto& sel = front_end_.selection())
        out += "einsatzwahl: " + sel->level + (sel->training ? " (Training)" : "") + "\n";
    // Integration Welle 9 (w9-zeitraffer): nur im Speed-Modus "speed: N" und "kopflos: ja|nein".
    out += speed_state_text(loop_.speed(), command_line_.headless);
    return out;
}

std::string Engine::debug_stats_text() const {
    std::string out;
    char buf[512];
    const render::FrameStats& rs = renderer_.stats();
    std::snprintf(buf, sizeof buf,
                  "bild: %llu\nrenderer: polygone=%u weggeschnitten=%u abgelehnt=%u linien=%u aufrufe=%u ecken=%u\n",
                  static_cast<unsigned long long>(loop_.frames()), rs.polygons, rs.culled, rs.rejected, rs.lines,
                  rs.batches, rs.vertices);
    out += buf;
    if (debug_) out += "texte: " + std::to_string(debug_->last_texts().size()) + "\n";
    if (const EngineMissionScene* s = active_scene_; s && s->started()) {
        const MissionSceneStats& st = s->stats();
        std::snprintf(buf, sizeof buf,
                      "terrain: sichtbar=%u kacheln=%u aufrufe=%u dreiecke=%u\n"
                      "kartenobjekte: gezeichnet=%u verworfen=%u polygone=%u himmel=%s\n",
                      st.visible_tiles, st.terrain.tiles, st.terrain.draws, st.terrain.triangles,
                      st.world.instances_drawn, st.world.instances_culled, st.world.polygons,
                      st.world.sky ? "ja" : "nein");
        out += buf;
        out += mission_stats_line(loop_.frames()) + "\n";
    } else {
        out += "einsatz: nein\n";
    }
    return out;
}

void Engine::register_debug_commands() {
    debug::Registry& r = debug_->registry();
    DebugConsole& con = *debug_;

    r.add("help", "help: alle Befehle und Klickziele", [&r](const debug::Args&, debug::Output& out) {
        for (const debug::Registry::Info& i : r.list()) out.line("  " + i.usage);
        // Klickziele "art:name" für click, drag und waitfor ui (seit Welle 6).
        const std::vector<debug::Registry::Info> targets = r.targets();
        out.line(targets.empty() ? "klickziele: keine" : "klickziele (click, drag, waitfor ui):");
        for (const debug::Registry::Info& i : targets) out.line("  " + i.name + ": " + i.usage);
        return debug::Outcome::done();
    });
    // Integration Welle 9 (w9-autopilot): waitcmd auch außerhalb des Einsatzes (Menüskripte wie kampagne-c1.txt); der
    // Autopilot meldet es im Einsatz noch einmal an (gleiches Verhalten, die spätere Anmeldung gilt).
    (void)debug::add_waitcmd(r);
    add_route_state_command(
        r,
        [this]() -> RouteStates* {
            if (!route_states_ && front_end_.save_root())
                route_states_ = std::make_unique<RouteStates>(front_end_.save_root()->dir, command_line_.seed);
            return route_states_.get();
        },
        [this] { files_.clear_cache(); });

    // Klickziel world:X,Y[,Z] (Entscheidung 13.13: nur der Bildschirmpunkt) aus der zuletzt gezeichneten Ansicht des
    // Einsatzes; ohne Z auf Bodenhöhe mit Kartenobjekten.
    r.add_target("world", "world:X,Y[,Z] Punkt der Karte in m (ohne Z auf dem Boden) im letzten Bild des Einsatzes",
                 [this](std::string_view spec, std::string& error) -> std::optional<debug::Point> {
                     const EngineMissionScene* s = active_scene_;
                     const world::CameraView* view = s ? s->last_view() : nullptr;
                     if (!view) {
                         error = "kein gezeichneter Einsatz";
                         return std::nullopt;
                     }
                     const auto p =
                         parse_world_point(spec, [s](float x, float y) { return s->ground_height(x, y); }, error);
                     if (!p) return std::nullopt;
                     return world_to_screen(*view, *p, error);
                 });
    // Klickziel field:N (Autopilot, docs/autopilot.md 8 Nr. 2): das N-te sichtbare, aktive Eingabefeld der Ebene mit
    // Eingabe in der Reihenfolge des Widget-Baums (Zugname 1, Name des Leutnants 2). Ein Spieler sieht das Feld und
    // klickt hinein; die Kennung des Programms (0x19) braucht er nicht. Die Mitte muss das Feld selbst treffen.
    r.add_target("field", "field:N N-tes Eingabefeld der Ebene mit Eingabe, N ab 1 (Mitte; Zugname, Leutnant, ...)",
                 [&con](std::string_view spec, std::string& error) -> std::optional<debug::Point> {
                     int n = 0;
                     if (!debug::parse_int(spec, n) || n < 1) {
                         error = "field:N erwartet N ab 1";
                         return std::nullopt;
                     }
                     for (const ui::DebugLayer& layer : con.layers()) {
                         if (!layer.input || layer.closing || !layer.root) continue;
                         int seen = 0;
                         for (const ui::DebugNode& node : ui::debug_nodes(*layer.root)) {
                             if (node.type != "EditBox" || !node.visible || !node.enabled || ++seen != n) continue;
                             const int x = static_cast<int>((node.rect.x0 + node.rect.x1) * 0.5f);
                             const int y = static_cast<int>((node.rect.y0 + node.rect.y1) * 0.5f);
                             if (layer.root->hit_test(static_cast<float>(x), static_cast<float>(y)) != node.widget) {
                                 error = "das Eingabefeld ist verdeckt";
                                 return std::nullopt;
                             }
                             return debug::Point{x, y};
                         }
                     }
                     error = "kein Eingabefeld Nr. " + std::to_string(n) + " auf der Ebene mit Eingabe";
                     return std::nullopt;
                 });
    r.add("echo", "echo TEXT: TEXT ausgeben", [](const debug::Args& a, debug::Output& out) {
        out.line(a.join(0));
        return debug::Outcome::done();
    });
    // Schaufenster und Hilfen (app/showcase.h, app/help_counter.h): "step" beschriftet den Weg in der Einblendung (ohne
    // Schaufenster ohne Wirkung, damit dieselbe Route überall läuft; nur ASCII, die Schrift liest cp1252), "helps"
    // nennt die Hilfen dieses Laufs.
    r.add("step", "step TEXT: Schritt des Wegs in der Einblendung des Schaufensters und der Videoaufnahme",
          [this](const debug::Args& a, debug::Output& out) {
              if (showcase_) showcase_->set_step(a.join(0));
              video_step_ = a.join(0);
              out.line("schritt: " + a.join(0));
              return debug::Outcome::done();
          });
    r.add("helps", "helps: Hilfen dieses Laufs (fester Seed, Direktstart, Eingriff in Daten, Cheat)",
          [this](const debug::Args&, debug::Output& out) {
              sync_cheats();
              out.line(helps_.summary());
              for (const Help& h : helps_.items()) out.line("  " + std::string(help_kind_name(h.kind)) + ": " + h.what);
              return debug::Outcome::done();
          });
    r.add("wait", "wait N: N Bilder warten", [](const debug::Args& a, debug::Output&) {
        const auto n = a.integer(0);
        if (!n || *n < 0 || a.size() != 1) return debug::Outcome::failed("wait N erwartet eine Zahl ab 0");
        return debug::Outcome::frames(*n);
    });
    r.add("quit", "quit [CODE]: Engine beenden (Exit-Code, Vorgabe 0)", [](const debug::Args& a, debug::Output& out) {
        int code = 0;
        if (a.size() > 1) return debug::Outcome::failed("quit [CODE]");
        if (a.size() == 1) {
            const auto v = a.integer(0);
            if (!v) return debug::Outcome::failed("quit: CODE ist keine Zahl: " + a[0]);
            code = *v;
        }
        out.print("Ende mit Exit-Code %d", code);
        return debug::Outcome::quit(code);
    });

    r.add("ui", "ui: Widget-Bäume aller Ebenen, oberste zuerst", [this, &con](const debug::Args&, debug::Output& out) {
        const std::vector<ui::DebugLayer> layers = con.layers();
        if (layers.empty()) out.line("ebenen: keine");
        for (size_t li = 0; li < layers.size(); ++li) {
            const ui::DebugLayer& l = layers[li];
            std::string head = "ebene " + std::to_string(li + 1) + ": " + l.title;
            if (li == 0) head += " [oberste]";
            if (l.input) head += " [eingabe]";
            if (l.closing) head += " [schließt]";
            out.line(head);
            if (!l.root) continue;
            for (const ui::DebugNode& n : ui::debug_nodes(*l.root)) {
                std::string s(static_cast<size_t>(n.depth + 1) * 2, ' ');
                s += n.type;
                if (n.id != -1) s += " id=" + hex(n.id);
                if (!n.name.empty()) s += " " + quote(n.name);
                s += " " + rect_text(n.rect);
                if (n.type == "Button" || n.type == "EditBox") {
                    char c[48];
                    std::snprintf(c, sizeof c, " mitte=%d,%d", static_cast<int>((n.rect.x0 + n.rect.x1) * 0.5f),
                                  static_cast<int>((n.rect.y0 + n.rect.y1) * 0.5f));
                    s += c;
                }
                s += n.visible ? " sichtbar" : " unsichtbar";
                s += n.enabled ? " aktiv" : " inaktiv";
                if (!n.state.empty()) s += " " + n.state;
                if (n.focus) s += " fokus";
                if (n.hover) s += " zeiger";
                if (!n.label.empty()) s += " text=" + quote(debug::utf8_from_cp1252(n.label));
                // Beschriftung eines Knopfs: Texte des letzten Bildes, deren Mitte im Rechteck liegt.
                if (n.type == "Button") {
                    for (const RecordedText& t : debug_->last_texts()) {
                        if (n.rect.contains(t.x + t.width * 0.5f, t.y + t.height * 0.5f))
                            s += " text=" + quote(debug::utf8_from_cp1252(t.text));
                    }
                }
                out.line(s);
            }
        }
        return debug::Outcome::done();
    });

    r.add("texts", "texts: Texte des letzten Bildes mit Lage, Schrift und Ausrichtung",
          [&con](const debug::Args&, debug::Output& out) {
              const std::vector<RecordedText>& texts = con.last_texts();
              out.print("texte: %zu (bild %llu)", texts.size(), static_cast<unsigned long long>(con.frame()));
              for (const RecordedText& t : texts) {
                  char buf[160];
                  std::snprintf(buf, sizeof buf, "  x=%g y=%g b=%g h=%g schrift=%s ausrichtung=%s farbe=0x%08x%s ",
                                static_cast<double>(t.x), static_cast<double>(t.y), static_cast<double>(t.width),
                                static_cast<double>(t.height), font_name(t.font), align_name(t.align),
                                static_cast<unsigned>(t.colour), t.block ? " block" : "");
                  out.line(buf + quote(debug::utf8_from_cp1252(t.text)));
              }
              return debug::Outcome::done();
          });

    r.add("click",
          "click NAME|ID|X,Y|ART:ZIEL [right] [shift|ctrl]: Klick (Klickziel, Name/Kennung über ui zur Mitte), "
          "wartet bis zum Loslassen; shift und ctrl halten die Taste während des Klicks (Auswahl ergänzen)",
          [this, &con, &r](const debug::Args& a, debug::Output& out) {
              if (a.empty() || a.size() > 3) return debug::Outcome::failed("click NAME|ID|X,Y [right] [shift|ctrl]");
              uint8_t button = platform::MouseLeft;
              std::optional<platform::Key> modifier;  // gehalten von vor dem Klick bis einen Tick danach
              for (size_t i = 1; i < a.size(); ++i) {
                  if (files::iequals(a[i], "right"))
                      button = platform::MouseRight;
                  else if (files::iequals(a[i], "shift"))
                      modifier = platform::Key::LeftShift;
                  else if (files::iequals(a[i], "ctrl"))
                      modifier = platform::Key::LeftCtrl;
                  else if (!files::iequals(a[i], "left"))
                      return debug::Outcome::failed("click: left, right, shift oder ctrl, nicht " + a[i]);
              }
              if (!renderer_.ready()) return debug::Outcome::failed("click: keine Anzeige");
              const render::Display& d = renderer_.display();
              int x = 0, y = 0;
              const TargetPoint target = resolve_target_point(r, a[0], d.logical_width(), d.logical_height());
              if (target.target && !a.quoted(0)) {
                  // Klickziel "art:name" (unit:Reid, world:300,150): nur der Bildschirmpunkt, geklickt wird wie X,Y.
                  if (!target.ok) return debug::Outcome::failed("click " + a[0] + ": " + target.error);
                  x = target.x;
                  y = target.y;
                  out.print("klick %s -> %d,%d", a[0].c_str(), x, y);
              } else if (const auto p = a.point(0)) {
                  x = p->x;
                  y = p->y;
                  if (x < 0 || y < 0 || x >= d.logical_width() || y >= d.logical_height())
                      return debug::Outcome::failed("click: Punkt außerhalb der Fläche " +
                                                    std::to_string(d.logical_width()) + "x" +
                                                    std::to_string(d.logical_height()));
                  out.print("klick %d,%d", x, y);
              } else {
                  const std::vector<ui::DebugLayer> layers = con.layers();
                  const ui::ClickPoint cp = ui::resolve_click(layers, a[0]);
                  if (!cp.ok) return debug::Outcome::failed("click " + a[0] + ": " + cp.error);
                  x = cp.x;
                  y = cp.y;
                  out.print("klick %s -> %d,%d (%s)", a[0].c_str(), x, y, layers[cp.layer].title.c_str());
              }
              platform::Event move;
              move.type = platform::EventType::MouseMove;
              logical_to_window(d, x, y, move.x, move.y);
              platform::Event down = move;
              down.type = platform::EventType::MouseDown;
              down.button = button;
              platform::Event up = move;
              up.type = platform::EventType::MouseUp;
              up.button = button;
              const uint64_t t0 = con.ticks();
              if (modifier) {
                  platform::Event hold;
                  hold.type = platform::EventType::KeyDown;
                  hold.key = *modifier;
                  con.inject(hold);
                  hold.type = platform::EventType::KeyUp;
                  con.schedule(hold, t0 + 2);  // nach dem Loslassen der Maustaste
              }
              con.inject(move);
              con.inject(down);
              con.schedule(up, t0 + 1);  // nachdem ein Tick das Drücken gesehen hat
              const uint64_t end = t0 + (modifier ? 3 : 2);
              return debug::Outcome::pending([&con, end] { return con.ticks() >= end; }, kInputTimeout,
                                             "Klick verarbeitet (Ticks laufen nicht)");
          });

    r.add("drag",
          "drag X1,Y1|ART:ZIEL X2,Y2|ART:ZIEL [left|right] [SCHRITTE]: Ziehen, je Schritt ein Tick (Vorgabe 10)",
          [this, &con, &r](const debug::Args& a, debug::Output& out) {
              if (a.size() < 2 || a.size() > 4)
                  return debug::Outcome::failed("drag X1,Y1 X2,Y2 [left|right] [SCHRITTE]");
              uint8_t button = platform::MouseLeft;
              int steps = kDefaultDragSteps;
              for (size_t i = 2; i < a.size(); ++i) {
                  if (files::iequals(a[i], "left"))
                      button = platform::MouseLeft;
                  else if (files::iequals(a[i], "right"))
                      button = platform::MouseRight;
                  else if (const auto n = a.integer(i); n && *n >= 1 && *n <= 1000)
                      steps = *n;
                  else
                      return debug::Outcome::failed("drag: unbekanntes Argument " + a[i]);
              }
              if (!renderer_.ready()) return debug::Outcome::failed("drag: keine Anzeige");
              const render::Display& d = renderer_.display();
              // Klickziele zuerst (seit Welle 6), dann X,Y.
              std::string e1, e2;
              const auto p1 = point_arg(r, a, 0, d.logical_width(), d.logical_height(), e1);
              const auto p2 = point_arg(r, a, 1, d.logical_width(), d.logical_height(), e2);
              if (!p1 || !p2) {
                  const std::string why = !e1.empty() ? e1 : e2;
                  return debug::Outcome::failed(why.empty() ? std::string("drag X1,Y1 X2,Y2 [left|right] [SCHRITTE]")
                                                            : "drag " + why);
              }
              const auto window = [&](int x, int y, platform::Event& e) { logical_to_window(d, x, y, e.x, e.y); };
              const uint64_t t0 = con.ticks();
              platform::Event move;
              move.type = platform::EventType::MouseMove;
              window(p1->x, p1->y, move);
              platform::Event down = move;
              down.type = platform::EventType::MouseDown;
              down.button = button;
              con.inject(move);
              con.inject(down);
              int last_x = move.x, last_y = move.y;
              for (int i = 1; i <= steps; ++i) {
                  const int x = p1->x + (p2->x - p1->x) * i / steps;
                  const int y = p1->y + (p2->y - p1->y) * i / steps;
                  platform::Event m;
                  m.type = platform::EventType::MouseMove;
                  window(x, y, m);
                  // Rohbewegung wie WM_INPUT (Kamera dreht über InputFrame dx/dy, input/mission_input.cpp).
                  platform::Event delta;
                  delta.type = platform::EventType::MouseDelta;
                  delta.dx = m.x - last_x;
                  delta.dy = m.y - last_y;
                  last_x = m.x;
                  last_y = m.y;
                  con.schedule(delta, t0 + static_cast<uint64_t>(i));
                  con.schedule(m, t0 + static_cast<uint64_t>(i));
              }
              platform::Event up;
              up.type = platform::EventType::MouseUp;
              up.button = button;
              window(p2->x, p2->y, up);
              con.schedule(up, t0 + static_cast<uint64_t>(steps) + 1);
              out.print("ziehen %d,%d -> %d,%d, %s, %d Schritte", p1->x, p1->y, p2->x, p2->y,
                        button == platform::MouseRight ? "rechts" : "links", steps);
              const uint64_t end = t0 + static_cast<uint64_t>(steps) + 2;
              return debug::Outcome::pending([&con, end] { return con.ticks() >= end; }, kInputTimeout + steps * 4,
                                             "Ziehen verarbeitet (Ticks laufen nicht)");
          });

    r.add("key",
          "key NAME [TICKS]: Taste drücken (auch Ctrl+A, Alt+3, Shift+F1), TICKS Ticks halten (Vorgabe 1), wartet bis "
          "zum Loslassen",
          [&con](const debug::Args& a, debug::Output& out) {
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
          });

    r.add("shot", "shot PFAD: Rückpuffer als PNG (relativ: Ordner des Skripts bzw. des Live-Kanals)",
          [this, &con](const debug::Args& a, debug::Output& out) {
              if (a.size() != 1) return debug::Outcome::failed("shot PFAD");
              if (!renderer_.ready()) return debug::Outcome::failed("shot: keine Anzeige");
              const render::Display& d = renderer_.display();
              const std::vector<uint8_t> rgb = renderer_.read_logical_rgb();
              const std::string path = con.resolve_path(a[0]);
              if (!write_png_file(path, d.logical_width(), d.logical_height(), rgb))
                  return debug::Outcome::failed("shot: " + path + " nicht geschrieben");
              out.print("bild %llu -> %s (%dx%d)", static_cast<unsigned long long>(con.frame()), path.c_str(),
                        d.logical_width(), d.logical_height());
              return debug::Outcome::done();
          });

    r.add("state", "state: Bildschirme, Tasks, Einsatz, Kamera, Bild und Tick",
          [this](const debug::Args&, debug::Output& out) {
              out.line(debug_state_text());
              return debug::Outcome::done();
          });
    r.add("stats", "stats: Zählungen des letzten Bildes (Renderer, Terrain, Kartenobjekte)",
          [this](const debug::Args&, debug::Output& out) {
              out.line(debug_stats_text());
              return debug::Outcome::done();
          });

    r.add("waitfor", "waitfor text|ui|log|state \"X\" [TIMEOUT]: warten, bis X erscheint (Bilder, Vorgabe 900)",
          [this, &con, &r](const debug::Args& a, debug::Output& out) {
              if (a.size() < 2 || a.size() > 3)
                  return debug::Outcome::failed("waitfor text|ui|log|state \"X\" [TIMEOUT]");
              int timeout = 0;
              if (!timeout_arg(a, 2, timeout)) return debug::Outcome::failed("waitfor: TIMEOUT ist keine Zahl ab 1");
              const std::string& kind = a[0];
              const std::string& what = a[1];  // Lambdas fangen eine Kopie
              std::function<bool()> cond;
              if (files::iequals(kind, "text")) {
                  cond = [&con, what] { return con.text_visible(what); };
              } else if (files::iequals(kind, "ui")) {
                  // Dieselben Bedingungen wie ein erfolgreicher click: Klickziel "art:name" (Punkt im Bild), sonst
                  // Widget über ui.
                  cond = [this, &con, &r, what] {
                      if (renderer_.ready()) {
                          const render::Display& d = renderer_.display();
                          const TargetPoint t = resolve_target_point(r, what, d.logical_width(), d.logical_height());
                          if (t.target) return t.ok;
                      }
                      return ui::resolve_click(con.layers(), what).ok;
                  };
              } else if (files::iequals(kind, "log")) {
                  cond = [&con, what] { return con.section_log_contains(what); };
              } else if (files::iequals(kind, "state")) {
                  cond = [this, what] { return debug::contains_nocase(debug_state_text(), what); };
              } else {
                  return debug::Outcome::failed("waitfor: Art text, ui, log oder state, nicht " + kind);
              }
              if (cond()) {
                  out.line("erfüllt");
                  return debug::Outcome::done();
              }
              return debug::Outcome::pending(std::move(cond), timeout, "waitfor " + kind + " " + quote(what));
          });

    // Seit Welle 7 (w7-ablauf, nur lesen): Stand des Durchlaufs (--sweep) und Ergebnis des letzten Einsatzes.
    register_sweep_debug(r, [this] { return sweep_.get(); });
    mission_host_.register_debug(r);
}

}  // namespace restta::app
