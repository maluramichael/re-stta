// Task-Baum und Nachrichten (docs/engine/start-schleife.md 3.5, architektur.md Abschnitt 5).
//
// Belege im Original:
//   table_entry_set 0x537960       Klasse eintragen; ein zweites Eintragen ersetzt den alten Eintrag.
//   table_instance_new 0x5379f0    Instanz anlegen, Sperre 0, hinten an die Kinderliste des Elters (bzw. an die
//                                  Wurzelliste 0x869f24), dann sofort Art 1 zustellen.
//   message_deliver 0x537db0       Zustellung; gesperrt nimmt nur Art 2 und Arten ab 0x13 an.
//   message_queue_add 0x537e20     hinten in die Warteschlange.
//   message_queue_flush 0x537f60   Nachricht erst herausnehmen, dann zustellen, bis die Schlange leer ist.
//   message_queue_clear 0x538080   alles verwerfen.
//   message_deliver_recursive 0x537c50 (über 0x538250)  erst der Knoten, dann seine Kinder von vorn nach hinten.
//   message_send_to_list 0x537e70  eine Nachricht an alle Kinder, von vorn nach hinten.
//   message_on_2_release_notify 0x538140  Standardverhalten bei Art 2 (siehe destroy unten).
//   receivers_block 0x538320 / receivers_unblock 0x538370 mit 0x538300 / 0x538310: Sperrzähler im Teilbaum.
//
// Speicher: Slots mit Generation. Ein beendeter Task bekommt sofort eine neue Generation (get() liefert nullptr),
// das Objekt selbst wird erst gelöscht, wenn kein Aufruf des Kerns mehr läuft. So darf ein Task sich in seinem
// eigenen on_message beenden (destroy_now(self), send(self, Destroy)).
#include "core/tasks.h"

#include "core/log.h"

#include <deque>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace restta {

struct TaskKernel::Impl {
    struct ClassEntry {
        TaskFactory factory;
        std::string name;
    };
    struct Slot {
        std::unique_ptr<Task> task;  // leer = frei
        uint32_t generation = 1;
        uint32_t block_count = 0;      // Sperrzähler wie +0x28 (0x538300 zählt hoch, 0x538310 bis 0 herunter)
        bool dying = false;            // Destroy läuft gerade
        std::vector<TaskId> children;  // Reihenfolge des Anlegens (0x5379f0 hängt hinten an)
    };
    struct Queued {
        TaskId to;
        Msg msg;
        MsgArgs args;
    };

    std::unordered_map<TaskClass, ClassEntry> classes;
    std::vector<Slot> slots;  // Index 0 bleibt unbenutzt, damit TaskId{} nie trifft
    std::vector<uint32_t> free_slots;
    std::vector<TaskId> roots;  // Tasks ohne Elter (0x869f24)
    std::deque<Queued> queue;
    std::vector<std::unique_ptr<Task>> graveyard;  // beendete Tasks, gelöscht bei depth == 0
    int depth = 0;
    size_t live = 0;

    Impl() { slots.emplace_back(); }

    // Slot zur Id oder nullptr. Den Zeiger nie über einen Aufruf in einen Task hinweg halten: spawn kann slots
    // vergrößern.
    Slot* slot(TaskId id) { return slot_in(*this, id); }
    const Slot* slot(TaskId id) const { return slot_in(*this, id); }

    // Gemeinsam für beide slot(): Self ist Impl oder const Impl.
    template <typename Self>
    static auto slot_in(Self& self, TaskId id) -> decltype(&self.slots[0]) {
        if (!id || id.index == 0 || id.index >= self.slots.size()) return nullptr;
        auto& s = self.slots[id.index];
        if (!s.task || s.generation != id.generation) return nullptr;
        return &s;
    }

    void collect() {
        // Task-Destruktoren dürfen den Kern wieder aufrufen; darum in Runden leeren.
        while (!graveyard.empty()) {
            std::vector<std::unique_ptr<Task>> dead;
            dead.swap(graveyard);
            dead.clear();
        }
    }

    static void erase_id(std::vector<TaskId>& v, TaskId id) {
        for (size_t i = 0; i < v.size(); ++i) {
            if (v[i] == id) {
                v.erase(v.begin() + static_cast<std::ptrdiff_t>(i));
                return;
            }
        }
    }

    // Hält die Aufruftiefe des Kerns; beim Verlassen der äußersten Ebene werden beendete Tasks gelöscht.
    class Guard {
    public:
        explicit Guard(Impl& impl) : impl_(impl) { ++impl_.depth; }
        ~Guard() {
            if (--impl_.depth == 0) impl_.collect();
        }
        Guard(const Guard&) = delete;
        Guard& operator=(const Guard&) = delete;
        Guard(Guard&&) = delete;
        Guard& operator=(Guard&&) = delete;

    private:
        Impl& impl_;
    };
};

TaskKernel::TaskKernel() : impl_(std::make_unique<Impl>()) {}

// Beim Abbau des Kerns werden übrige Tasks ohne Nachrichten gelöscht; geordnetes Beenden ist destroy_now der Wurzel
// vorher (game_shutdown 0x402100 über global_5b1b24_release 0x402d10).
TaskKernel::~TaskKernel() {
    impl_->queue.clear();
    for (auto& s : impl_->slots) {
        if (s.task) impl_->graveyard.push_back(std::move(s.task));
    }
    impl_->collect();
}

void TaskKernel::register_class(TaskClass cls, TaskFactory factory, std::string_view name) {
    impl_->classes[cls] = Impl::ClassEntry{std::move(factory), std::string(name)};
}

std::string_view TaskKernel::class_name(TaskClass cls) const {
    auto it = impl_->classes.find(cls);
    if (it == impl_->classes.end()) return {};
    return it->second.name;
}

TaskId TaskKernel::spawn(TaskClass cls, TaskId parent, const MsgArgs& args) {
    Impl& m = *impl_;
    auto it = m.classes.find(cls);
    if (it == m.classes.end() || !it->second.factory) {
        log::warn("tasks: Klasse 0x%x unbekannt", static_cast<unsigned>(cls));
        return {};
    }
    if (parent) {
        const Impl::Slot* p = m.slot(parent);
        // ABWEICHUNG: Ein beendeter Elter (veraltete Id) oder einer, dessen Destroy gerade läuft, nimmt keine Kinder
        // mehr an. Im Original hinge das Kind an einem freigegebenen Knoten bzw. würde von 0x537e70 je nach Lage
        // übergangen und bliebe übrig.
        if (!p || p->dying) {
            log::warn("tasks: Klasse 0x%x ohne lebenden Elter nicht angelegt", static_cast<unsigned>(cls));
            return {};
        }
    }
    const Impl::Guard guard(m);
    std::unique_ptr<Task> task = it->second.factory();
    if (!task) return {};
    if (parent) {
        const Impl::Slot* p = m.slot(parent);
        if (!p || p->dying) return {};  // die Fabrik hat den Elter beendet
    }

    uint32_t index = 0;
    if (!m.free_slots.empty()) {
        index = m.free_slots.back();
        m.free_slots.pop_back();
    } else {
        index = static_cast<uint32_t>(m.slots.size());
        m.slots.emplace_back();
    }
    Impl::Slot& s = m.slots[index];
    const TaskId id{index, s.generation};
    task->id_ = id;
    task->parent_ = parent;
    task->class_ = cls;
    s.task = std::move(task);
    s.block_count = 0;  // 0x5379f0 setzt +0x28 = 0, auch unter einem gesperrten Elter
    s.dying = false;
    s.children.clear();
    ++m.live;
    if (parent)
        m.slot(parent)->children.push_back(id);
    else
        m.roots.push_back(id);

    deliver(id, Msg::Create, args);
    return id;
}

bool TaskKernel::is_blocked(TaskId id) const {
    const Impl::Slot* s = impl_->slot(id);
    return s && s->block_count > 0;
}

int64_t TaskKernel::send(TaskId to, Msg msg, const MsgArgs& args) {
    const Impl::Guard guard(*impl_);
    return deliver(to, msg, args);
}

void TaskKernel::post(TaskId to, Msg msg, const MsgArgs& args) {
    impl_->queue.push_back({to, msg, args});
}

void TaskKernel::broadcast(TaskId root, Msg msg, const MsgArgs& args) {
    const Impl::Guard guard(*impl_);
    broadcast_rec(root, msg, args);
}

void TaskKernel::flush() {
    Impl& m = *impl_;
    const Impl::Guard guard(m);
    // Wie 0x537f60: vorn herausnehmen, dann zustellen. Was während der Zustellung dazukommt, läuft in derselben
    // Schleife mit; clear_queue oder ein verschachteltes flush während der Zustellung sind damit unschädlich.
    while (!m.queue.empty()) {
        const Impl::Queued q = std::move(m.queue.front());
        m.queue.pop_front();
        deliver(q.to, q.msg, q.args);  // veraltete Ids verfallen hier (Original: 0x538110 beim Freigeben)
    }
}

void TaskKernel::clear_queue() {
    impl_->queue.clear();
}

void TaskKernel::finish(TaskId self, int64_t result) {
    // Original: message_queue_add_norc_5381f0(self, 2, ergebnis, 0).
    MsgArgs a;
    a.a = result;
    post(self, Msg::Destroy, a);
}

void TaskKernel::destroy_now(TaskId self, int64_t result) {
    MsgArgs a;
    a.a = result;
    send(self, Msg::Destroy, a);
}

void TaskKernel::set_blocked(TaskId subtree, bool blocked) {
    Impl& m = *impl_;
    Impl::Slot* s = m.slot(subtree);
    if (!s) return;
    // ORIGINAL: Sperre ist ein Zähler (0x538300 erhöht, 0x538310 senkt bis 0). Zweimal sperren braucht zweimal
    // entsperren. Reihenfolge wie list_walk_recursive 0x537b60 (Knoten, dann Kinder von vorn nach hinten).
    if (blocked)
        ++s->block_count;
    else if (s->block_count > 0)
        --s->block_count;
    const std::vector<TaskId> children = s->children;
    for (const TaskId c : children) set_blocked(c, blocked);
}

Task* TaskKernel::get(TaskId id) {
    Impl::Slot* s = impl_->slot(id);
    return s ? s->task.get() : nullptr;
}

const Task* TaskKernel::get(TaskId id) const {
    const Impl::Slot* s = impl_->slot(id);
    return s ? s->task.get() : nullptr;
}

size_t TaskKernel::live_count() const {
    return impl_->live;
}

void TaskKernel::for_each_task(const std::function<void(const Task& task, int depth)>& fn) const {
    if (!fn) return;
    const std::function<void(TaskId, int)> visit = [&](TaskId id, int depth) {
        const Impl::Slot* s = impl_->slot(id);
        if (!s) return;
        fn(*s->task, depth);
        for (const TaskId c : s->children) visit(c, depth + 1);
    };
    for (const TaskId r : impl_->roots) visit(r, 0);
}

// --- private Teile ---

int64_t TaskKernel::deliver(TaskId to, Msg msg, const MsgArgs& args) {
    Impl& m = *impl_;
    Impl::Slot* s = m.slot(to);
    if (!s) return 0;
    // message_deliver 0x537db0: gesperrt nur Destroy und Arten ab 0x13.
    if (s->block_count > 0 && !passes_block(msg)) return 0;
    // Jeder Handler des Originals endet in 0x538140; Destroy löst den Abbau darum auf jedem Weg aus (send, flush,
    // broadcast, destroy_now).
    if (msg == Msg::Destroy) return destroy(to, args);
    Task* t = s->task.get();
    const Impl::Guard guard(m);
    return t->on_message(*this, msg, args);
}

// Abbau eines Tasks, festgelegt nach message_on_2_release_notify 0x538140 und message_send_to_list 0x537e70:
//   1. Der Task bekommt selbst Destroy(a, b) (der Handler des Originals räumt auf und ruft am Ende 0x538140).
//   2. Destroy mit denselben a und b geht an die Kinder, von vorn nach hinten in der Reihenfolge des Anlegens
//      (0x5379f0 hängt hinten an, 0x537e70 läuft von list_first über list_next). Jedes Kind wird dabei ganz
//      abgebaut, mit seinem Teilbaum, bevor das nächste drankommt: Destroy-Nachrichten also in Vorordnung,
//      Freigaben in Nachordnung.
//   3. Jedes abgebaute Kind meldet sich beim (noch lebenden) Task mit ChildEnded{a = Klasse, b = a, task = Id}.
//   4. Der Task wird freigegeben (ref_release_2c 0x537bc0), danach bekommt sein Elter ChildEnded.
// Beispiel P{C1{G1}, C2}, finish(P, 7): P:Destroy, C1:Destroy, G1:Destroy, C1:ChildEnded(G1), P:ChildEnded(C1),
// C2:Destroy, P:ChildEnded(C2), Elter(P):ChildEnded(P). Test "core: TaskKernel Destroy-Reihenfolge".
//
// Befund 0x537e70: Die Schleife ruft list_next auf dem gerade freigegebenen Kind (list_delete 0x53c010 hängt aus,
// lässt aber next stehen). Dass der Speicher danach noch lesbar ist, ist vermutet (Heap-Pool). Hier dagegen: immer das
// erste noch nicht abgebaute Kind nehmen, bis keines mehr übrig ist.
int64_t TaskKernel::destroy(TaskId id, const MsgArgs& args) {
    Impl& m = *impl_;
    Impl::Slot* s = m.slot(id);
    // ABWEICHUNG: Ein zweites Destroy während des laufenden Abbaus wird verworfen (im Original doppelte Freigabe).
    if (!s || s->dying) return 0;
    s->dying = true;
    const Impl::Guard guard(m);

    MsgArgs child_args;
    child_args.a = args.a;
    child_args.b = args.b;

    const int64_t r = s->task->on_message(*this, Msg::Destroy, args);

    for (;;) {
        s = m.slot(id);
        if (!s) break;  // in on_message von außen freigegeben (nicht möglich, solange dying gilt; nur Vorsicht)
        TaskId next{};
        for (const TaskId c : s->children) {
            const Impl::Slot* cs = m.slot(c);
            if (cs && !cs->dying) {
                next = c;
                break;
            }
        }
        if (!next) break;
        // Destroy kommt auch bei gesperrten Kindern an (passes_block).
        deliver(next, Msg::Destroy, child_args);
    }

    // Freigeben.
    s = m.slot(id);
    if (!s) return r;
    Task* t = s->task.get();
    const TaskId parent = t->parent();
    const TaskClass cls = t->task_class();
    if (Impl::Slot* ps = m.slot(parent))
        Impl::erase_id(ps->children, id);
    else if (!parent)
        Impl::erase_id(m.roots, id);
    m.graveyard.push_back(std::move(s->task));
    if (++s->generation == 0) s->generation = 1;
    s->dying = false;
    s->block_count = 0;
    // Kinder, deren Abbau weiter oben im Stapel noch läuft, bleiben ohne Elter zurück und geben sich selbst frei.
    s->children.clear();
    m.free_slots.push_back(id.index);
    --m.live;

    // ORIGINAL: ChildEnded geht über die normale Zustellung (0x538140 ruft message_deliver mit Art 5); ein gesperrter
    // Elter bekommt es darum nicht. Test "core: TaskKernel gesperrter Elter verpasst ChildEnded".
    if (parent) {
        MsgArgs ended;
        ended.a = cls;
        ended.b = args.a;
        ended.task = id;
        deliver(parent, Msg::ChildEnded, ended);
    }
    return r;
}

void TaskKernel::broadcast_rec(TaskId id, Msg msg, const MsgArgs& args) {
    if (!impl_->slot(id)) return;
    deliver(id, msg, args);
    // Kinder erst nach der Zustellung lesen (wie 0x537c50); was dabei abgebaut wird, fällt über die Generation heraus.
    const Impl::Slot* s = impl_->slot(id);
    if (!s) return;
    const std::vector<TaskId> children = s->children;
    for (const TaskId c : children) broadcast_rec(c, msg, args);
}

}  // namespace restta
