// Task-Baum und Nachrichten: das Rückgrat der Ablaufsteuerung (Wurzel, Front End, Einsatz, Blende, Übergang).
// Belege: table_entry_set 0x537960, table_instance_new 0x5379f0, message_deliver 0x537db0,
// message_on_2_release_notify 0x538140, message_queue_flush 0x537f60, receivers_block 0x538320
// (docs/engine/start-schleife.md 3.5).
//
// Geltungsbereich (Entscheidung docs/engine/architektur.md, Abschnitt Tasks und Ereignisse): Der Kern trägt
// Lebenszyklus (anlegen, beenden, Ergebnis an den Elter), Zeitgeber, Sperre, Rundruf (Grafik neu laden) und die
// Protokolle von Blende und Übergang. Innerhalb eines Subsystems (Bildschirme, Einheiten, KI, Missionsskripte)
// gibt es keine Nachrichtennummern, dort gelten typisierte C++-Schnittstellen.
//
// Umsetzung: Paket w2-kern (tasks.cpp). Öffentliche Schnittstelle eingefroren, private Teile frei.
#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <string_view>

namespace restta {

// Nachrichtenarten mit den Werten des Originals (Beleg und Vergleich im Log).
enum class Msg : uint32_t {
    Create = 1,              // angelegt, args aus spawn (table_instance_new 0x5379f0)
    Destroy = 2,             // beenden (0x538140); a = Ergebnis
    ChildEnded = 5,          // an den Elter: a = Klasse des Kindes, b = Ergebnis, task = Id des Kindes
    MsTimer = 6,             // Millisekunden-Zeitgeber fällig: a = Griff, b = Gesamtzeit in ms (0x5377d0)
    FrameTimer = 8,          // Tick-Zeitgeber fällig: a = Griff, b = ticks_in_period (0x5376d0)
    QuitKey = 0x11,          // Wurzel: Alt+F4 (0x402b1d)
    GraphicsReload = 0xe13,  // Rundruf: Grafik neu laden (0x402a07, 0x402e80)
    FadeGet = 0x1013,        // Blende (0x403b00), docs/engine/start-schleife.md 3.8
    FadeSet = 0x1014,
    FadeActive = 0x1015,
    FadeDone = 0x1016,
    FadeSoundSet = 0x1017,
    FadeSoundGet = 0x1018,
    TransitionShown = 0x1113,  // Übergangsbildschirm (0x52c400), 3.9
    TransitionNext = 0x1114,
    TransitionText1 = 0x1115,
    TransitionText2 = 0x1116,
    TransitionFlagA = 0x1117,
    TransitionFlagB = 0x1118,
    TransitionFlagBGet = 0x1119,
    TransitionStyle = 0x111a,
};

// Arten, die ein gesperrter Task noch annimmt (message_deliver 0x537db0): Destroy und alles ab 0x13.
constexpr bool passes_block(Msg m) {
    return m == Msg::Destroy || static_cast<uint32_t>(m) >= 0x13;
}

// Griff auf einen Task: Index plus Generation. Ein beendeter Task liefert über get() nullptr statt eines hängenden
// Zeigers. generation 0 = ungültig.
struct TaskId {
    uint32_t index = 0;
    uint32_t generation = 0;
    explicit operator bool() const { return generation != 0; }
    bool operator==(const TaskId&) const = default;
};

// Klassennummer des Originals (1 Wurzel, 2 Eingabe, 4 Einsatz, 0x22 Front End, 0x3a Blende, 0x3b Übergang, 0xfb Demo).
using TaskClass = uint16_t;

// Nutzdaten: zwei Ganzzahlen wie im Original, die Id eines Tasks (ChildEnded) und optional ein geteilter Block.
struct MsgArgs {
    int64_t a = 0;
    int64_t b = 0;
    TaskId task;
    std::shared_ptr<const void> data;
};

class TaskKernel;

class Task {
public:
    virtual ~Task() = default;
    // Eine Nachricht. Rückgabe wie im Original als Zahl (FadeGet liefert so einen Wert). Destroy kommt hier an,
    // bevor der Kern Kinder und Task abbaut; das Standardverhalten (Kinder beenden, Elter benachrichtigen)
    // macht der Kern selbst, der Task muss es nicht aufrufen.
    virtual int64_t on_message(TaskKernel& k, Msg msg, const MsgArgs& args) = 0;

    TaskId id() const { return id_; }
    TaskId parent() const { return parent_; }
    TaskClass task_class() const { return class_; }

protected:
    Task() = default;
    Task(const Task&) = default;
    Task& operator=(const Task&) = default;
    Task(Task&&) = default;
    Task& operator=(Task&&) = default;

private:
    friend class TaskKernel;
    TaskId id_;
    TaskId parent_;
    TaskClass class_ = 0;
};

// Fabrik je Klasse. std::function, damit Fabriken Dienste mitnehmen können (z.B. FlowHost der Wurzel).
using TaskFactory = std::function<std::unique_ptr<Task>()>;

class TaskKernel {
public:
    TaskKernel();
    ~TaskKernel();
    TaskKernel(const TaskKernel&) = delete;
    TaskKernel& operator=(const TaskKernel&) = delete;
    TaskKernel(TaskKernel&&) = delete;
    TaskKernel& operator=(TaskKernel&&) = delete;

    void register_class(TaskClass cls, TaskFactory factory, std::string_view name);
    std::string_view class_name(TaskClass cls) const;  // leer, wenn unbekannt

    // Anlegen, an den Elter hängen (ohne Elter: Wurzelebene), sofort Msg::Create mit args zustellen.
    // Ungültige Id bei unbekannter Klasse.
    TaskId spawn(TaskClass cls, TaskId parent, const MsgArgs& args = {});
    // Sofort zustellen (input_dispatch 0x5381c0). Rückgabe 0, wenn der Empfänger fehlt oder gesperrt ist.
    int64_t send(TaskId to, Msg msg, const MsgArgs& args = {});
    // Hinten in die Warteschlange (message_queue_add_norc 0x5381f0), zugestellt beim nächsten flush.
    void post(TaskId to, Msg msg, const MsgArgs& args = {});
    // An einen Task und seinen ganzen Teilbaum, sofort (0x538250).
    void broadcast(TaskId root, Msg msg, const MsgArgs& args = {});
    // Warteschlange zustellen, auch Nachrichten, die während des Zustellens dazukommen (0x537f60).
    void flush();
    void clear_queue();  // (0x538080)

    // Beenden über die Warteschlange (Original: post(self, Destroy, ergebnis)). Beim flush: Destroy an die Kinder,
    // Task abbauen, Elter bekommt sofort ChildEnded{a = Klasse, b = result, task = Id}.
    void finish(TaskId self, int64_t result);
    // Sofort beenden (nur Herunterfahren, Original: global_5b1b24_release 0x402d10).
    void destroy_now(TaskId self, int64_t result);
    // Sperre für einen Teilbaum (0x538320 / 0x538370): gesperrte Tasks nehmen nur passes_block-Arten an.
    void set_blocked(TaskId subtree, bool blocked);
    // Ergänzt (w2-kern): Ist der Task gesperrt? false für unbekannte Ids. Braucht MsTimers (0x5377d0 prüft +0x28).
    bool is_blocked(TaskId id) const;

    Task* get(TaskId id);
    const Task* get(TaskId id) const;
    size_t live_count() const;
    // Ergänzt (Debug-Schnittstelle, 3.12.): alle lebenden Tasks in Baumreihenfolge (Wurzelebene in Reihenfolge des
    // Anlegens, je Task erst er selbst, dann seine Kinder), depth 0 für die Wurzelebene. Nur lesen; fn darf den Kern
    // nicht verändern.
    void for_each_task(const std::function<void(const Task& task, int depth)>& fn) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;

    int64_t deliver(TaskId to, Msg msg, const MsgArgs& args);
    int64_t destroy(TaskId id, const MsgArgs& args);
    void broadcast_rec(TaskId id, Msg msg, const MsgArgs& args);
};

}  // namespace restta
