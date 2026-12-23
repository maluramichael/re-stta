// Einsatz-Task, Klasse 4 (mission/mission_task.h). Beleg: Handler fn_4edb00 (Nachbau src/re/game/text_w24_9.cpp,
// Zeilenangaben dort), eingetragen von tables_register_all_4ed8e0 (table_entry_set_537960(4, 0x4edb00, 8, 0x814));
// Logtexte aus der Nvidia-Exe. docs/engine/start-schleife.md 3.4.1, 3.7, 3.9, 3.10; ki-missionen.md 3.1, 3.5;
// welt-terrain.md 3.1.
//
// Create im Original (Art 1, ab L_4edb41), Reihenfolge:
//   1. 0x5b7e88 = self, Block 0x5b7e90 (0x205 Wörter) nullen; Optionen +0x10 an den Renderer; ObjectCull und
//      ObjectRadius aus der Registry (Vorgaben 157 und 4); Frame-Zeitgeber timer_add_537610(self, 1, 0, 1) nach
//      0x5b7e90.
//   2. Übergang: send_1117_to_5b191c_52c9c0(10) (TransitionFlagA = 10 Schritte), send_1118_to_5b191c_52c9f0(0),
//      Text 1 = Locale 0x415, frame_step_402410 (Bild 1).
//   3. Zug laden (fn_4af440(0x5bb1a8) nach 0x5b7f24), Level +0xd8 in der Leveltabelle suchen und nach 0x5b7f28
//      kopieren (table_596478_entry_by_name_4f03e0; ohne Treffer kopiert das Original aus Adresse 0: Absturz),
//      Text 2 = Titel des Levels (0x1116 mit +0x08), Bild 2.
//   4. Szene, Kartenobjekt-Behälter, Ansicht mit Eintrag 6 der Tabelle 0x560990, Zeichenrückrufe (abgeschaltet,
//      fieldc_clear_535c40), Flag B = 2, Locale 0x416, Bild 3.
//   5. terrain_precache_4024e0, B = 3, 0x417, Bild 4.  6. terrain_load_4efc80 und Terrain-Detailstufe, B = 4, 0x418,
//      Bild 5.  7. net_construct_48da00 (Wegnetz), B = 5, 0x419, Bild 6.  8. Verwaltungsobjekte (Klassen 0x89, 0x84,
//      0x81, 0x80, 0xf3, 0x86, 0x82, 0xf2, 0xd3), zone_reset_4f29c0, B = 6, 0x41a, Bild 7.  9. Töne und Sprache
//      (voice_samples_load_4f45d0), B = 7, 0x41b, Bild 8.  10. weitere Objekte, placement_file_import_487a90,
//      Features, Wanzenlöcher, B = 8, 0x41c, Bild 9.  11. misscont_create_units_4f00e0 (Strike-Team), HUD-Objekte,
//      Game/Game.b2d, B = 9, 0x41d, Bild 10.  12. Missionsskript (Klasse = Leveltabelle +0), B = 10, 0x41e, Bild 11.
//   13. unk_5b18a8_set(1) (0x402470: Welt angehalten), receivers_block_538320(self) (Einsatz gesperrt), Zeichenrückrufe
//      wieder an (fieldc_set_535c50), 0x727 an 0x5b7f08, 0x5b7f10 = 1.0 (Dauer der Schlussblende).
//   Die Profiler-Stellen dazwischen sind im Nvidia-Stand leer (engine_noop 0x53f5c0), es gibt keine Marken mit Namen.
//   Create schreibt keine Logzeile (nur bt_fatal 0x5851f4, wenn die Sprache fehlt) und ruft kein frame_stats_warmup.
//
// Gelöst werden Sperre und Pause von der Wurzel bei TransitionNext des Übergangs von 0x22 (0x4025f0 ab 0x402b3b:
// unk_5b18a8_set(0), receivers_unblock_538370(0x5b7e88); game/flow.cpp on_transition_next). Bis dahin nimmt der
// Einsatz keine Zeitgeber an (Art 8 < 0x13, start-schleife.md 3.5.3) und die Objektphasen ruhen (3.4 Schritt 6);
// gezeichnet wird die Welt schon unter dem Ausblenden des Übergangs (Rückrufe seit Schritt 13 an).
//
// Ende im Original: Nachricht 0x924(code) an den Einsatz (L_4ef58c, nur einmal, Merker 0x5b8608) mit Logzeile je code:
//   0 Spieler bricht ab (0x585048)            -> Blende, Ergebnis 0
//   1 Ziele erreicht (0x584fbc)               -> Blende, Ergebnis 1
//   2 Ziele verfehlt (0x584f40)               -> Bildschirm 0x35 (Handler 0x530d80) mit 2, Musik 2
//   3 Leutnant tot (0x584ee0)                 -> Bildschirm 0x35 mit 3, Musik 2 (über 0x919 an den Einsatz, den
//                                                der eigene Art-8-Zeitgeber bei L_4ef08a schickt; die Logzeile nennt
//                                                das HUD als Absender)
//   4 Neustart (0x584e74)                     -> Blende, Ergebnis 4
//   sonst bt_fatal "Unknown mission controller exit code! [%d]" (0x584e48).
// Endet 0x35 (Art 5, L_4eef28), geht sein Ergebnis b weiter: 0, 2, 3 -> Blende mit b; 4 -> 0x924(4); 5 -> Blende mit 5;
// 1 -> nichts. Pausenmenü 0x34: b = 1 -> 0x924(0), b = 2 -> 0x924(4). Die Blende ist
// input_dispatch_1014_5b7e88_4f2140(code): auf 0.0 in 0x5b7f10 Sekunden (1.0), Rückmeldung an den Einsatz mit x = 1,
// y = code. Bei FadeDone (L_4ef820) mit y = 5 geht der Einsatz weiter (Blende zurück auf 1.0), sonst
// 0x5b7bd8 = y, message_queue_add_norc_5381f0(self, 2, &0x5b7bd8, 0) und frame_stats_warmup. Die Wurzel liest das
// Ergebnis darum über einen Zeiger (*b, start-schleife.md 3.7).
//
// Destroy im Original (L_4eea3c): ">Exiting mission controller<", Missionsskript, HUD, Bildschirme, Töne, Tonströme,
// bei Ergebnis 1 Abschussdaten und Zug speichern (0x58518c, 0x585150), Zug frei (0x585120), Verwaltungsobjekte,
// Wegnetz, Szene, Ansicht, Zeitgeber, ">!Exiting mission controller<" (0x585100), ">Purging all texture data..."
// (0x5850e0) mit Texturen frei beim Renderer (Renderertabelle +0xc4 und +0x98 nach sub_402450), 0x5b7e88 = 0,
// Einsatzzähler 0x5b86c4 + 1. Die Pause der Welt bleibt, wie sie ist. Die Texturen gibt im Neubau die Engine frei
// (app::Engine, beim Rundruf GraphicsReload der Wurzel direkt danach, der die Oberfläche neu lädt), weil MissionHost
// dafür keinen Aufruf hat; der Task schreibt nur die Logzeile an ihrer Stelle.
//
// Seit Welle 6 (w6-zusammenbau): Text 1 des Ladebildschirms je Abschnitt (MissionHost::set_loading_text), Schlussblende
// vor dem Ende (begin_end_fade, abgefragt über einen Einhänger von MissionHost::add_tick, der auch bei Pause und Sperre
// läuft), Ausgang "Leutnant tot" (3).
#include "mission/mission_task.h"

#include "game/flow.h"
#include "game/transition.h"

#include <array>
#include <chrono>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

namespace restta::mission {

namespace {

constexpr int kWorldPhaseCount = 5;  // app::Phase::WorldA..WorldE

// Logzeilen des Originals beim Ende (0x924 in fn_4edb00, ohne Zeilenumbruch).
constexpr std::string_view kLogQuit =
    ">[MISSIONCONTROLLER] The mission controller has been informed that the player wants to quit!";  // 0x585048
constexpr std::string_view kLogSuccess =
    ">[MISSIONCONTROLLER] A mission task has informed the mission controller that the missioned objectives have been "
    "met! SUCCESS!! Hooray!!! :)";  // 0x584fbc
constexpr std::string_view kLogFailed =
    ">[MISSIONCONTROLLER] A mission task has informed the mission controller that the missioned objectives have not "
    "been met!";  // 0x584f40
constexpr std::string_view kLogLieutenantDead =
    ">[MISSIONCONTROLLER] The HUD has informed the mission controller that the lieutenant has died!";  // 0x584ee0
constexpr std::string_view kLogRestart =
    ">[MISSIONCONTROLLER] The mission controller has been informed that the player wants to restart the "
    "mission!";                                                           // 0x584e74
constexpr std::string_view kLogExit = ">Exiting mission controller<";     // 0x5851c4 (Destroy, Anfang)
constexpr std::string_view kLogExited = ">!Exiting mission controller<";  // 0x585100 (Destroy, Ende)
constexpr std::string_view kLogPurging = ">Purging all texture data...";  // 0x5850e0 (Destroy, danach)

// Abschnitte und Ladetexte von fn_4edb00: Flag A = 10 (send_1117_to_5b191c_52c9c0(0xa)), Text 1 vor dem ersten Bild
// Locale 0x415, nach Abschnitt k (ab 2) Flag B = k und Text 0x414 + k (0x416 bis 0x41e), nach Abschnitt 1 (Zug) weder
// B noch Text 1 neu (nur Text 2, der Titel des Levels, der im Original nie erscheint, architektur.md 16).
constexpr int kOriginalSections = 10;
constexpr int kFirstLoadingLine = 0x415;
// Schlussblende: 0x5b7f10 = 1.0 am Ende von Create (Dauer für input_dispatch_1014_5b7e88_4f2140).
constexpr float kEndFadeSeconds = 1.0f;

// Flag B nach dem Schritt done (1..n) von n. ORIGINAL: Bei 10 Schritten wie fn_4edb00 bleibt B nach dem ersten
// Abschnitt 0 (B = 1 wird nie gesetzt); sonst zählt B die erledigten Schritte.
int loading_flag_b(int done, int n) {
    if (n == kOriginalSections && done == 1) return 0;
    return done;
}

// Text 1 nach dem Schritt done (0 = vor dem ersten) von n. Bei 10 Schritten genau die Zeilen von fn_4edb00; bei
// anderer Zahl auf die zehn Abschnitte umgerechnet (abgerundet, vermutet passend, das Original kennt nur zehn).
int loading_text_line(int done, int n) {
    const int stage = n == kOriginalSections ? done : (n > 0 ? done * kOriginalSections / n : 0);
    return stage <= 1 ? kFirstLoadingLine : kFirstLoadingLine - 1 + stage;
}

// Name in the log line at the end of a mission, in the order of MissionOutcome.
constexpr std::array<std::string_view, 6> kOutcomeNames = {"läuft",       "gewonnen", "verloren",
                                                           "abgebrochen", "Neustart", "Leutnant tot"};

std::string_view outcome_name(MissionOutcome o) {
    const auto i = static_cast<size_t>(o);
    return i < kOutcomeNames.size() ? kOutcomeNames[i] : "?";
}

// Whether the end writes the line of the original and waits for the closing fade; an abort while loading has no world.
enum class EndKind : uint8_t { Played, LoadAbort };

std::string_view original_end_line(MissionOutcome o) {
    switch (o) {
        case MissionOutcome::Won:
            return kLogSuccess;
        case MissionOutcome::Lost:
            return kLogFailed;
        case MissionOutcome::Aborted:
            return kLogQuit;
        case MissionOutcome::Restart:
            return kLogRestart;
        case MissionOutcome::LieutenantDead:
            return kLogLieutenantDead;
        case MissionOutcome::Running:
            break;
    }
    return {};
}

class MissionTask : public Task {
public:
    MissionTask(TaskKernel& kernel, MissionHost& host) : kernel_(kernel), host_(host) {}
    ~MissionTask() override { unhook(); }  // falls der Kern ohne Destroy abbaut; der Host lebt länger (Header)
    MissionTask(const MissionTask&) = delete;
    MissionTask& operator=(const MissionTask&) = delete;
    MissionTask(MissionTask&&) = delete;
    MissionTask& operator=(MissionTask&&) = delete;

    int64_t on_message(TaskKernel& k, Msg msg, const MsgArgs& args) override {
        (void)k;
        (void)args;
        switch (msg) {
            case Msg::Create:
                on_create();
                return 0;
            case Msg::Destroy:
                on_destroy();
                return 0;
            default:
                // Art 8, 6, 5, 0x10, 0x913..0x935, 0xc13, 0x1016, 0x1717 gehören im Original Kamera, Rückholzonen,
                // Skript und Schlussblende; hier liegen sie in der Szene (typisierte Aufrufe, architektur.md 5).
                return 0;
        }
    }

private:
    void on_create();
    // Ladeschritte mit Fortschritt; false: abgebrochen (Grund steht im Log, die Szene ist frei).
    bool load(const LevelEntry& level);
    void abort_load(std::string_view reason);
    void hook_scene();
    void unhook();
    // Gesperrt (bis die Wurzel nach TransitionNext entsperrt) oder schon beendet: keine Eingabe, kein Ende.
    bool active() const { return !ended_ && !kernel_.is_blocked(id()); }
    void check_outcome();
    void end(MissionOutcome o, EndKind kind);
    // Schlussblende fertig (oder keine): Ergebnis an die Wurzel.
    void poll_end_fade();
    void finish_now();
    void set_text(int line);
    void on_destroy();

    TaskKernel& kernel_;
    MissionHost& host_;
    std::unique_ptr<MissionScene> scene_;
    std::vector<uint32_t> hooks_;
    std::string level_;         // Name für das Log
    bool ended_ = false;        // Ausgang steht fest (0x5b8608 im Original): keine Eingabe, kein zweites Ende
    bool fading_ = false;       // Schlussblende läuft, Ergebnis wartet in result_
    bool finished_ = false;     // Ergebnis an die Wurzel geschickt
    bool tick_hooked_ = false;  // Einhänger über add_tick (sonst fragt die Eingabe die Blende ab)
    int64_t result_ = 0;
    int text_line_ = -1;  // zuletzt gesetzter Text 1
};

void MissionTask::on_create() {
    const LevelEntry* level = host_.selected_level();
    if (!level) {
        // ABWEICHUNG: Das Original sucht den Level des Zugs und kopiert ohne Treffer aus Adresse 0 (Absturz,
        // table_596478_entry_by_name_4f03e0, Nachbau Zeile 450, danach rep movsd). Hier Logzeile und Abbruch nach dem
        // Übergang.
        abort_load("kein Level gewählt");
    } else {
        level_ = std::string(level->name);
        scene_ = host_.make_scene(*level);
        if (!scene_) {
            abort_load("Szene nicht angelegt");
        } else if (load(*level)) {
            scene_->start();
            // ABWEICHUNG: Das Original ruft in Create kein frame_stats_warmup (erst nach der Schlussblende); die feste
            // Uhr der Engine hat nach dem Laden aber einen großen Rückstand, den settle_clock verwirft (architektur.md
            // 3).
            host_.settle_clock();
            hook_scene();
        }
    }
    // Schritt 13: Welt anhalten (0x402470(1)) und sich selbst sperren (receivers_block_538320(self)); beides löst die
    // Wurzel bei TransitionNext von 0x22. Auch nach einem Abbruch, damit der Übergang sein Protokoll zu Ende bringt:
    // Ein Ende noch in Create schickte der Wurzel ChildEnded, bevor der Übergang von 0x22 ausgeblendet hat; ihr neuer
    // Übergang nähme der Blende die Rückmeldung, der alte bliebe für immer stehen.
    host_.set_world_paused(true);
    kernel_.set_blocked(id(), true);
}

bool MissionTask::load(const LevelEntry& level) {
    using Clock = std::chrono::steady_clock;
    const auto t0 = Clock::now();
    const int n = scene_->load_step_count() > 0 ? scene_->load_step_count() : 0;
    const TaskId tr = host_.transition();
    // Werte des Originals: Flag A = 10 (feste Zahl der Abschnitte von fn_4edb00), Flag B = 0, Text 1 = 0x415, dann je
    // Abschnitt vor dem Bild B = 2, 3, ..., 10 (1 fehlt) und Text 0x416 bis 0x41e, 11 Bilder. Hier Flag A = Zahl der
    // Ladeschritte der Szene, ein Bild vor dem ersten und nach jedem Schritt (n + 1 Bilder); mit 10 Schritten (die
    // Szene der Engine folgt den Abschnitten von fn_4edb00) sind Flags, Texte und Bilder dieselben. Der Balken
    // (ui/loading_screen, 0x52c760: B / A) läuft wie im Original von leer bis voll. Text 2 (Titel des Levels, 0x1116)
    // setzt der Task nicht: Er erscheint im Original nie (architektur.md 16).
    game::transition_swap_flag_a(kernel_, tr, n);
    game::transition_swap_flag_b(kernel_, tr, 0);
    set_text(loading_text_line(0, n));
    if (!host_.loading_frame()) {
        abort_load("Programmende beim Laden");
        return false;
    }
    for (int i = 0; i < n; ++i) {
        const std::string name(scene_->load_step_name(i));
        char line[160];
        std::snprintf(line, sizeof line, "Ladeschritt %d/%d: %s", i + 1, n, name.c_str());
        host_.log_line(line);
        Diagnostics diag;
        const Status st = scene_->load_step(i, &diag);
        for (const Diagnostic& d : diag) {
            std::string l = "Einsatz " + level_ + ", " + name + ": ";
            if (!d.code.empty()) l += "[" + d.code + "] ";
            if (d.line > 0) l += "Zeile " + std::to_string(d.line) + ": ";
            l += d.text;
            host_.log_line(l);
        }
        if (!st) {
            abort_load("Ladeschritt " + name + " fehlgeschlagen: " + st.error());
            return false;
        }
        if (const int b = loading_flag_b(i + 1, n); b != 0) game::transition_swap_flag_b(kernel_, tr, b);
        set_text(loading_text_line(i + 1, n));
        if (!host_.loading_frame()) {
            abort_load("Programmende beim Laden");
            return false;
        }
    }
    const double secs = std::chrono::duration<double>(Clock::now() - t0).count();
    char line[160];
    std::snprintf(line, sizeof line, "Einsatz geladen: %.*s, %d Schritte, %.2f s", static_cast<int>(level.name.size()),
                  level.name.data(), n, secs);
    host_.log_line(line);
    return true;
}

void MissionTask::abort_load(std::string_view reason) {
    host_.log_line("Einsatz " + (level_.empty() ? std::string("?") : level_) + " abgebrochen: " + std::string(reason));
    scene_.reset();  // nichts von der Szene bleibt
    // Das Ende kommt nach dem Entsperren durch die Wurzel: ein Einhänger in der letzten Welt-Phase (läuft erst, wenn
    // die Wurzel die Welt fortsetzt), keine Eingabe, kein Zeichnen. Er geht in Destroy wieder ab.
    hooks_.push_back(host_.add_world_phase(kWorldPhaseCount - 1, [this](const FrameTime&) {
        if (active()) end(MissionOutcome::Aborted, EndKind::LoadAbort);
    }));
}

void MissionTask::set_text(int line) {
    if (line == text_line_) return;  // ORIGINAL: nach dem Abschnitt Zug kein neuer Text 1 (gleiche Zeile)
    text_line_ = line;
    host_.set_loading_text(line);
}

void MissionTask::hook_scene() {
    // Je Tick unabhängig von Pause und Sperre (im Original der Art-8-Zeitgeber des Einsatzes, timer_add_537610 in
    // Create): fragt die Schlussblende ab. 0 (Host ohne add_tick): dann fragen Eingabe und letzte Welt-Phase.
    if (const uint32_t h = host_.add_tick([this](const FrameTime&) { poll_end_fade(); }); h != 0) {
        hooks_.push_back(h);
        tick_hooked_ = true;
    }
    // Eingabe: im Original führt der Einsatz die Kamera in seinem Art-8-Zeitgeber (camera_control_timer_4f3950 in
    // L_4eeff0), den die Sperre zurückhält; darum keine Eingabe an die Szene, solange der Task gesperrt ist. Nach dem
    // Ausgang auch nicht mehr (vermutet: das Original nimmt nach 0x924 keine Befehle mehr an, nicht belegt).
    hooks_.push_back(host_.add_input([this](const input::InputFrame& in, const FrameTime& t) {
        if (!tick_hooked_) poll_end_fade();
        if (!active()) return;
        scene_->input(in, t);
        check_outcome();
    }));
    for (int p = 0; p < kWorldPhaseCount; ++p) {
        hooks_.push_back(host_.add_world_phase(p, [this, p](const FrameTime& t) {
            // Während der Schlussblende läuft die Welt weiter (0x924 hält nichts an); nur der Ausgang steht fest.
            if (finished_ || !scene_ || kernel_.is_blocked(id())) return;
            scene_->world_phase(p, t);
            if (p == kWorldPhaseCount - 1 && !ended_) check_outcome();
        }));
    }
    // Zeichnen auch gesperrt: Die Zeichenrückrufe sind ab Schritt 13 an, die Welt erscheint unter dem Übergang.
    hooks_.push_back(host_.add_draw([this](const DrawTime& t) {
        if (scene_) scene_->draw(t);
    }));
}

void MissionTask::unhook() {
    for (const uint32_t h : hooks_) host_.remove(h);
    hooks_.clear();
}

// Ausgang nach jedem Tick: am Ende der letzten Welt-Phase und, solange die Welt angehalten ist, am Ende der Eingabe.
// Begründung: Im Original endet der Einsatz über Nachrichten (0x924, Schlussblende), nicht in einer Phase; ein
// Zeitgeber des Kerns wie dort (timer_add_537610, Art 8) steht dem Task nicht zur Verfügung (register_mission_class
// bekommt keine FrameTimers). Die Eingabe läuft auch bei angehaltener Welt (Pausenmenü, Abbruch aus dem Menü), die
// letzte Welt-Phase sieht den Zustand nach allen Phasen des Ticks.
void MissionTask::check_outcome() {
    const MissionOutcome o = scene_->outcome();
    if (o != MissionOutcome::Running) end(o, EndKind::Played);
}

void MissionTask::end(MissionOutcome o, EndKind kind) {
    if (ended_) return;
    ended_ = true;
    result_ = outcome_result(o);
    if (kind == EndKind::Played) host_.log_line(original_end_line(o));
    char line[160];
    std::snprintf(line, sizeof line, "Einsatz beendet: %s, %.*s, Ergebnis %lld", level_.empty() ? "?" : level_.c_str(),
                  static_cast<int>(outcome_name(o).size()), outcome_name(o).data(), static_cast<long long>(result_));
    host_.log_line(line);
    // Schlussblende wie input_dispatch_1014_5b7e88_4f2140(code): auf Schwarz in 0x5b7f10 = 1.0 s, Ende erst danach
    // (FadeDone, L_4ef820). Ein Abbruch beim Laden (EndKind::LoadAbort) hat keine Welt zu verdunkeln und endet sofort.
    // ABWEICHUNG: Bei 2 (Ziele verfehlt) und 3 (Leutnant tot) zeigt das Original vorher den Bildschirm 0x35 (Handler
    // 0x530d80, Musik 2) und blendet erst nach dessen Ende ab; den Bildschirm gibt es noch nicht, darum gleich die
    // Blende.
    if (kind == EndKind::Played && host_.begin_end_fade(kEndFadeSeconds)) {
        fading_ = true;
        return;
    }
    finish_now();
}

void MissionTask::poll_end_fade() {
    if (!fading_ || finished_) return;
    if (!host_.end_fade_done()) return;
    fading_ = false;
    finish_now();
}

void MissionTask::finish_now() {
    if (finished_) return;
    finished_ = true;
    // Ergebnis als Wert, nicht als Zeiger auf 0x5b7bd8 (Protokoll des Kerns, start-schleife.md 4.3).
    kernel_.finish(id(), result_);
    host_.settle_clock();  // frame_stats_warmup nach dem Einreihen von Destroy (L_4ef935)
}

void MissionTask::on_destroy() {
    ended_ = true;
    finished_ = true;
    host_.log_line(kLogExit);
    unhook();        // erst die Einhänger, damit niemand die Szene mehr ruft
    scene_.reset();  // dann die Szene (Welt, Terrain, Einheiten des Einsatzes)
    host_.log_line(kLogExited);
    // Texturen frei: Die Logzeile steht an ihrer Stelle; freigegeben wird in der Engine beim folgenden GraphicsReload
    // der Wurzel (Kopf dieser Datei).
    host_.log_line(kLogPurging);
}

}  // namespace

int64_t outcome_result(MissionOutcome outcome) {
    switch (outcome) {
        case MissionOutcome::Running:
            return -1;
        case MissionOutcome::Aborted:
            return 0;  // 0x924(0): Spieler bricht ab
        case MissionOutcome::Won:
            return 1;  // 0x924(1): Ziele erreicht
        case MissionOutcome::Lost:
            return 2;  // 0x924(2): Ziele verfehlt
        case MissionOutcome::LieutenantDead:
            return 3;  // 0x924(3): Leutnant tot (Vorbereitung Welle 6)
        case MissionOutcome::Restart:
            return game::kMissionRestart;  // 0x924(4)
    }
    return -1;
}

void register_mission_class(TaskKernel& kernel, MissionHost& host) {
    // tables_register_all_4ed8e0: Klasse 4, Handler 0x4edb00, Flags 8, Daten 0x814 Byte.
    kernel.register_class(
        game::kMissionClass, [&kernel, &host]() { return std::make_unique<MissionTask>(kernel, host); },
        "Mission controller");
}

}  // namespace restta::mission
