# Neubau: Start, Hauptschleife, Spielzustände, Zeit: Umsetzung (4)

Teil von [docs/engine/start-schleife.md](../start-schleife.md).

## 4. Vorschlag für die saubere Umsetzung

### 4.1 Grundentscheidungen

1. **Feste Logik-Taktung als Entwurf, nicht als Beleg.** Das Original hat keine feste Taktung (3.3). Der Neubau soll trotzdem mit einem festen Logik-Tick laufen (Vorschlag 30 Hz, einstellbar), weil sonst Frame-Zeitgeber und Sprite-Animation je nach Bildrate verschieden schnell laufen (3.6.5) und Tests nicht reproduzierbar wären. Gezeichnet wird nach jedem Tick (das Original hat keine Interpolation); bei Rückstand höchstens 5 Ticks nachholen, danach Zeit verwerfen. Ob 30 Hz dem Spielgefühl von 2000 entspricht, ist offen (offene Frage).
2. **Zeitfaktor wie im Original aus der Tick-Dauer**: `scale = tick_ms / 30`, ohne Abschneiden auf ganze ms, höchstens 10. Bei 30 Hz also 1.111, nicht 1.0. Wer 1.0 setzt, lässt die Welt etwa 10 % langsamer laufen als das Original bei 30 Bildern pro Sekunde. Das Abschneiden und die float-Klemmen des Originals werden nicht nachgebildet (ABWEICHUNG, dokumentiert).
3. **Zeitgrößen bleiben als Schnittstelle erhalten**: letzte Dauer, Mittel über drei Ticks, ms-Dauer, FPS, Zeitfaktor, Tick-Zähler, Millisekunden-Summe. Viele Nachbarn brauchen genau diese Werte (über 250 Leser).
4. **Tasks als Klassen mit Handles statt roher Zeiger.** `TaskId` = Index plus Generation; Zugriff auf einen beendeten Task liefert nichts statt eines hängenden Zeigers. Klassennummern des Originals bleiben als `TaskClass`-Werte erhalten (Beleg und Vergleich), Nachrichtenarten als `enum class Msg : uint32_t` mit den Originalwerten.
5. **Ein Thread.** Ton läuft im eigenen Thread der Plattform; dieses Subsystem fasst ihn nicht an.
6. **Plattform nur über `engine/platform/platform.h`**: `now_seconds`, `sleep_ms`, `Window::poll_event`, `Window::swap`, `set_vsync`. Kein `timeGetTime`, kein `PeekMessage` außerhalb der Plattform. Die Plattform muss eine monotone Zeit liefern; die Uhr klemmt negative Differenzen trotzdem auf 0 (ältere Mehrkern-Rechner mit XP).
7. **OpenGL 2.1 / XP**: Das Subsystem ruft kein GL. Moduswechsel (640x480 im Front End, Benutzerauflösung im Einsatz) und das Neuladen von Grafik (`0xe13`) gehen über eine Schnittstelle des Renderers; unter OpenGL bleibt der Kontext beim Moduswechsel erhalten, das Ereignis bleibt trotzdem (Fenstergröße, Vollbild-Umschaltung, Texturen nach Moduswechsel).

### 4.2 Module und Header

| Header | Inhalt | Abhängig von |
|---|---|---|
| `engine/core/clock.h` | `FrameClock` (Statistik, Zeitfaktor), `SubStepper` (3.6.4) | nichts (reine Logik, Zeit wird hineingereicht) |
| `engine/core/timers.h` | `FrameTimers`, `MsTimers` | `tasks.h` (Ziel ist ein `TaskId`) |
| `engine/core/tasks.h` | `TaskKernel`: Klassenregister, Instanzen, Baum, Zustellung, Warteschlange, Sperre | nichts |
| `engine/app/command_line.h` | Startschalter | nichts |
| `engine/app/loop.h` | `MainLoop`: Tick-Takt, Phasen, kleiner Frame, Ende | `clock.h`, `timers.h`, `tasks.h`, `platform.h` |
| `engine/app/startup.h` | Startablauf und Herunterfahren, Reihenfolge wie 3.1 | alle Nachbarn über deren Header |
| `engine/game/flow.h` | Wurzel-Task, Ablaufsteuerung 3.7 | `tasks.h`, Schnittstellen `FlowHost` (Renderer, Ton, Front End, Einsatz) |
| `engine/game/fade.h` | Blende 3.8 (Logik), Zeichnen über einen Rückruf des Renderers | `tasks.h`, `clock.h` |
| `engine/game/transition.h` | Protokoll des Übergangs 3.9, Aussehen beim UI-Nachbarn | `tasks.h`, `fade.h` |
| `engine/core/profile.h` | Marken im Log (`[BTPROFILE]`-Ersatz), Phasenzeiten | `core/log.h`, `platform.h` |

### 4.3 Kernschnittstellen (Skizze, keine Implementierung)

```cpp
// engine/core/clock.h: Zeit eines Ticks; Regeln wie frame_stats_update 0x533d10 und set_time_scale 0x536630.
namespace restta::core {

struct FrameTime {
    double seconds = 1.0 / 30.0;      // Dauer des letzten Ticks, auf [0.001, 1.0] geklemmt
    double seconds_avg = 1.0 / 30.0;  // Mittel der letzten drei Ticks
    double ms = 0.0;                  // seconds * 1000, nicht abgeschnitten (ABWEICHUNG)
    double scale = 1.0;               // Zeitfaktor der Welt: ms / 30, höchstens 10; gilt ab dem nächsten Tick
    uint32_t tick = 0;                // fortlaufender Tick-Zähler (ABWEICHUNG: im Original gibt es keinen)
    uint32_t ticks_in_period = 0;     // wie time_now 0x533ef0: Ticks seit Beginn der FPS-Periode (Art 8, Wert b)
    uint64_t total_ms = 0;            // aufsummierte Zeit (time_update 0x537790)
};

struct FpsStats {
    double fps = 0.0, fps_min = 0.0, fps_max = 0.0;  // fps_min erst ab der vierten Periode (wie 0x533d10)
};

class FrameClock {
public:
    explicit FrameClock(double start_seconds);
    // Neuer Tick zum Zeitpunkt now (Sekunden, monoton). Rückwärts laufende Zeit zählt als 0.
    void begin_tick(double now);
    // Game clock: a tick of fixed length, independent of how long the program has been running (RST-3984).
    void begin_step(double seconds);
    // Zeitfaktor aus der zuletzt gemessenen Dauer übernehmen (Original: nach den Objektphasen, nur ohne Pause).
    void commit_scale();
    // Historie mit kleinen Werten füllen, damit nach Laden kein Zeitsprung kommt (frame_stats_warmup 0x533f50).
    void settle(double now);
    void settle_steps();  // the same for begin_step
    const FrameTime& time() const;
    const FpsStats& fps() const;
};

// Zerlegt eine Restzeit in Teilschritte (time_step 0x49bdf0 / 0x49ea90).
class SubStepper {
public:
    SubStepper(double lower, double upper, double fixed_step);
    void start(double remaining);
    // false, wenn nichts mehr übrig ist; sonst Schrittweite und Kehrwert.
    bool next(double& dt, double& inv_dt);
};

}  // namespace restta::core
```

```cpp
// engine/core/tasks.h: Task-Baum und Nachrichten (table_entry_set 0x537960, table_instance_new 0x5379f0,
// message_deliver 0x537db0, message_on_2_release_notify 0x538140, message_queue_flush 0x537f60).
namespace restta::core {

enum class Msg : uint32_t {
    Create = 1, Destroy = 2, ChildEnded = 5, MsTimer = 6, FrameTimer = 8, QuitKey = 0x11,
    GraphicsReload = 0xe13,
    FadeGet = 0x1013, FadeSet = 0x1014, FadeActive = 0x1015, FadeDone = 0x1016, FadeSoundSet = 0x1017, FadeSoundGet = 0x1018,
    TransitionShown = 0x1113, TransitionNext = 0x1114, TransitionText1 = 0x1115, TransitionText2 = 0x1116,
    TransitionFlagA = 0x1117, TransitionFlagB = 0x1118, TransitionFlagBGet = 0x1119, TransitionStyle = 0x111a,
    // weitere Arten definieren die Nachbarn in ihren Headern (Werte aus dem Original)
};
// Arten, die ein gesperrter Task noch annimmt (message_deliver 0x537db0): Destroy und alles ab 0x13.
constexpr bool passes_block(Msg m) { return m == Msg::Destroy || static_cast<uint32_t>(m) >= 0x13; }

struct TaskId {
    uint32_t index = 0, generation = 0;
    explicit operator bool() const { return generation != 0; }
};

using TaskClass = uint16_t;  // Klassennummer des Originals (1 Wurzel, 4 Einsatz, 0x22 Front End, ...)

// Nutzdaten einer Nachricht: zwei Ganzzahlen wie im Original, dazu optional ein geteilter Block.
struct MsgArgs {
    int64_t a = 0, b = 0;
    std::shared_ptr<const void> data;
};

class TaskKernel;

class Task {
public:
    virtual ~Task() = default;
    // Rückgabe wie im Original als int (manche Arten liefern Werte, z. B. FadeGet).
    virtual int64_t on_message(TaskKernel& k, Msg msg, const MsgArgs& args) = 0;
    TaskId id() const;
    TaskId parent() const;
    TaskClass task_class() const;
};

using TaskFactory = std::unique_ptr<Task> (*)();

class TaskKernel {
public:
    void register_class(TaskClass cls, TaskFactory factory, const char* name);
    // Anlegen, an den Elter hängen, sofort Msg::Create mit args zustellen. Ungültige Id bei unbekannter Klasse.
    TaskId spawn(TaskClass cls, TaskId parent, const MsgArgs& args);
    int64_t send(TaskId to, Msg msg, const MsgArgs& args = {});   // sofort (input_dispatch 0x5381c0)
    void post(TaskId to, Msg msg, const MsgArgs& args = {});      // Warteschlange (0x5381f0)
    void broadcast(TaskId root, Msg msg, const MsgArgs& args = {});  // Teilbaum (0x538250)
    void flush();                                                 // Warteschlange zustellen (0x537f60)
    void clear_queue();                                           // (0x538080)
    // Beenden über die Warteschlange (Original: message_queue_add_norc_5381f0(self, 2, ergebnis, 0)): beim nächsten
    // flush Destroy an die Kinder, freigeben, Elter bekommt synchron ChildEnded{a = Klasse des Kindes, b = ergebnis}.
    void finish(TaskId self, int64_t result);
    // Sofort zerstören (nur Herunterfahren, Original: global_5b1b24_release 0x402d10 über input_dispatch).
    void destroy_now(TaskId self, int64_t result);
    void set_blocked(TaskId subtree, bool blocked);              // (0x538320 / 0x538370)
    Task* get(TaskId id);
};

}  // namespace restta::core
```

Abweichung im Protokoll: `ChildEnded` trägt im Neubau die Klasse und die Id des Kindes (`a` = Klasse, `data` = Id), weil das Kind nach dem Beenden nicht mehr gelesen werden darf; das Original liest `Kind+0x0c` aus dem schon freigegebenen Block. Das Ergebnis des Einsatzes ist ein Wert, kein Zeiger.

```cpp
// engine/core/timers.h (timers_update 0x5376d0, timers_ms_update 0x5377d0)
namespace restta::core {

enum TimerFlags : uint32_t { TimerRepeat = 1, TimerCarry = 2, TimerPaused = 8 };

class FrameTimers {
public:
    // Alle period Ticks Msg::FrameTimer an target. Rückgabe: Handle zum Löschen.
    uint32_t add(TaskId target, uint32_t period, uint32_t flags);
    void remove(uint32_t handle);
    void remove_all(TaskId target);
    void update(TaskKernel& k, uint32_t tick);   // einmal je Tick
};

class MsTimers {
public:
    uint32_t add(TaskId target, uint32_t period_ms, uint32_t flags);
    void remove(uint32_t handle);
    void remove_all(TaskId target);
    void update(TaskKernel& k, uint64_t total_ms);  // vergangene Zeit seit dem letzten Aufruf
};

}  // namespace restta::core
```

```cpp
// engine/app/loop.h: ein Tick in der Reihenfolge von game_frame 0x402240.
namespace restta::app {

enum class Phase { Input, WorldA, WorldB, WorldC, WorldD, WorldE, Render };

struct LoopConfig {
    double tick_hz = 30.0;     // Entwurf, siehe 4.1
    int max_catch_up = 5;
    bool vsync = false;
    int max_ticks = 0;         // > 0: nach so vielen Ticks beenden (Tests, --frames)
};

class MainLoop {
public:
    MainLoop(platform::Window& window, core::TaskKernel& kernel, core::FrameTimers& ft, core::MsTimers& mt,
             core::FrameClock& clock);
    // Nachbarn hängen ihre Phase ein (Eingabe, Objektphasen der Welt, Zeichnen).
    void set_phase(Phase phase, std::function<void(const core::FrameTime&)> fn);
    void set_world_paused(bool paused);    // 0x5b18a8: Objektphasen und Zeitfaktor aus
    bool world_paused() const;
    void request_quit();                   // quit_request 0x533f60
    bool quit_requested() const;
    int run(const LoopConfig& config);     // bis quit_requested oder Fenster zu; Rückgabe Exit-Code
    // Kleiner Frame beim Laden (frame_step_402410): Uhr (Tick-Zähler zählt weiter), Zeichnen, swap, Flush.
    // Keine Eingabe, keine Zeitgeber, keine Welt, keine Plattform-Ereignisse (Quit wird erst danach gelesen,
    // das Fenster bleibt so lange stehen). false, wenn beendet werden soll.
    bool loading_frame();
    // frame_stats_warmup 0x533f50: Historie der Uhr auffüllen UND den Tick-Plan auf jetzt setzen, sonst holt die
    // feste Taktung nach jedem Laden bis zu max_catch_up Ticks nach.
    void settle_clock();
};

}  // namespace restta::app
```

```cpp
// engine/game/flow.h: Wurzel-Task (Handler 0x4025f0). Nachbarn kommen über FlowHost, damit die Ablaufsteuerung
// ohne Renderer, Ton und Spieldaten testbar ist.
namespace restta::game {

enum : core::TaskClass { kRoot = 1, kInputTask = 2, kMission = 4, kFrontEnd = 0x22, kFade = 0x3a,
                         kTransition = 0x3b, kDemo = 0xfb };

// Ergebnisse des Einsatzes, Werte aus dem Original; Bedeutung vermutet, Namen vorläufig.
enum class MissionResult : int { R0 = 0, R1 = 1, R2 = 2, R3 = 3, Restart = 4 };

struct FlowHost {
    virtual ~FlowHost() = default;
    virtual bool set_display_front_end() = 0;     // 640x480 (Renderertabelle +0x1c, Flags 0x83)
    virtual bool set_display_game() = 0;          // Benutzerauflösung (Flags 0x40)
    virtual void center_window() = 0;
    virtual void play_stream_after_load() = 0;    // 0x4f2300
    virtual std::string text(int locale_line) = 0;  // z. B. 1044
    virtual bool campaign_started_fresh() = 0;    // 0x5bb1a4 == 1, Bedeutung offen
    virtual bool campaign_at_last_mission() = 0;  // Index 0x18, Bedeutung offen
};

void register_flow_classes(core::TaskKernel& k, FlowHost& host, app::MainLoop& loop, bool play_movies);
core::TaskId start_root(core::TaskKernel& k);

}  // namespace restta::game
```

```cpp
// engine/game/fade.h: Blende (Handler 0x403b00), Logik ohne Grafik.
namespace restta::game {

struct FadeState {
    double value = 1.0;     // 1.0 = Bild sichtbar, 0.0 = schwarz
    double target = 1.0;
    double duration = 0.4;  // Sekunden
    int mode = 0;           // 0 aus (zeichnet nichts), 1 läuft, 2 gezeichnet ohne Bewegung (Setzer offen)
    bool sound_follows = true;
};

// Ein Schritt mit der Tick-Dauer (nur Modus 1). Wert gleich Ziel beim Eintritt: Modus 0, Rückgabe true
// (Rückmeldung fällig). Sonst Wert um tick_seconds / duration Richtung Ziel, beim Überschießen auf das Ziel klemmen;
// festgestellt wird das Ziel erst im folgenden Schritt (wie 0x403c90).
bool fade_step(FadeState& s, double tick_seconds);
// Deckkraft des schwarzen Bildes: (1 - value) * 255 in Modus 1 und 2, sonst 0 (nichts zeichnen).
uint8_t fade_overlay_alpha(const FadeState& s);

}  // namespace restta::game
```

### 4.4 Datenfluss je Tick

```
platform::Window::poll_event --> Eingabe-Nachbar (InputState)
FrameClock.begin_step(1 / tick_hz)
MsTimers.update(total_ms) --> Msg 6 --> Tasks ; kernel.flush
Phase Input (Eingabe-Nachbar) --> Nachrichten an Tasks ; flush
FrameTimers.update(tick) --> Msg 8 (Wurzel, Blende, Übergang, Bildschirme) ; flush
wenn nicht pausiert: Phasen WorldA..E (Objekt-Nachbar, nutzt FrameTime.scale) ; je flush ; clock.commit_scale()
Phase Render (Renderer zeichnet Ansichten, Blende zeichnet als oberste Ebene) ; flush
Window::swap
```

Startreihenfolge im Neubau (aus 3.1, ohne CD und Registry): Log öffnen, Startschalter, Spielordner prüfen, Konfiguration lesen, Locale, Fenster 640x480 und GL, Renderer, Ton, Dateien der Welt (`EXPORT/Pows/*.dat` an den Nachbarn), Task-Klassen registrieren, Wurzel anlegen (Reihenfolge 3.1.3 mit Logmarken gleichen Namens), Schleife, Wurzel zerstören, Nachbarn in umgekehrter Reihenfolge beenden.
