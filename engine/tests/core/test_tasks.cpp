// Tests des Task-Kerns (core/tasks.h), Testideen aus docs/engine/start-schleife.md 5 (TaskKernel) und Stresstest.
#include "test.h"

#include "core/random.h"
#include "core/tasks.h"

#include <functional>
#include <vector>

using restta::Msg;
using restta::MsgArgs;
using restta::Task;
using restta::TaskClass;
using restta::TaskId;
using restta::TaskKernel;

namespace {

struct Event {
    TaskClass who;
    Msg msg;
    int64_t a;
    int64_t b;
    TaskId task;
};

class Probe;

// Gemeinsamer Zustand der Test-Tasks: Protokoll, Zähler für Konstruktor und Destruktor, optionaler Eingriff.
struct World {
    std::vector<Event> log;
    int constructed = 0;
    int destructed = 0;
    std::function<int64_t(TaskKernel&, Probe&, Msg, const MsgArgs&)> hook;

    size_t count(TaskClass who, Msg msg) const {
        size_t n = 0;
        for (const Event& e : log)
            if (e.who == who && e.msg == msg) ++n;
        return n;
    }
};

class Probe : public Task {
public:
    explicit Probe(World& w) : w_(w) { ++w_.constructed; }
    Probe(const Probe&) = delete;
    Probe& operator=(const Probe&) = delete;
    Probe(Probe&&) = delete;
    Probe& operator=(Probe&&) = delete;
    ~Probe() override { ++w_.destructed; }
    int64_t on_message(TaskKernel& k, Msg msg, const MsgArgs& args) override {
        w_.log.push_back({task_class(), msg, args.a, args.b, args.task});
        if (w_.hook) return w_.hook(k, *this, msg, args);
        return 0;
    }
    // Schreibt in das Objekt, damit ein Zugriff nach dem Löschen auffällt (ASan).
    void touch() { touched_ = 1; }
    int touched() const { return touched_; }

private:
    World& w_;
    int touched_ = 0;
};

void register_probes(TaskKernel& k, World& w, std::initializer_list<TaskClass> classes) {
    for (const TaskClass c : classes) k.register_class(c, [&w] { return std::make_unique<Probe>(w); }, "probe");
}

bool same(const Event& e, TaskClass who, Msg msg) {
    return e.who == who && e.msg == msg;
}

constexpr bool kBlock = true;
constexpr bool kUnblock = false;

// Stresstest: Rückruf, der ChildEnded und Destroy zählt und Tasks der Klasse 4 sich beim Anlegen beenden lässt.
std::function<int64_t(TaskKernel&, Probe&, Msg, const MsgArgs&)> stress_hook(size_t& child_ended, size_t& destroys) {
    return [&child_ended, &destroys](TaskKernel& kk, Probe& self, Msg m, const MsgArgs& a) -> int64_t {
        if (m == Msg::ChildEnded) {
            ++child_ended;
            if (kk.get(a.task) != nullptr) test::fail(__FILE__, __LINE__, "ChildEnded mit lebendem Kind");
            if (a.a < 1 || a.a > 4) test::fail(__FILE__, __LINE__, "ChildEnded mit falscher Klasse");
        }
        if (m == Msg::Destroy) ++destroys;
        // Ab und zu beendet sich ein Task selbst beim Anlegen oder schickt sich etwas.
        if (m == Msg::Create && self.task_class() == 4) kk.finish(self.id(), 0);
        return 0;
    };
}

void stress_spawn(TaskKernel& k, restta::MsvcRand& rng, std::vector<TaskId>& known, std::vector<TaskId>& seen) {
    TaskId parent{};
    if (!known.empty() && rng.next() % 4 != 0) parent = known[static_cast<size_t>(rng.next()) % known.size()];
    const TaskClass cls = static_cast<TaskClass>(1 + rng.next() % 4);
    const TaskId id = k.spawn(cls, parent);
    if (parent && !k.get(parent)) {
        CHECK(!id);
    } else if (id) {
        known.push_back(id);
        seen.push_back(id);
    }
}

// Ein zufälliger Schritt: spawn, finish, destroy_now oder Sperre.
void stress_step(TaskKernel& k, restta::MsvcRand& rng, std::vector<TaskId>& known, std::vector<TaskId>& seen) {
    const int op = rng.next() % 10;
    if (op < 5 || known.empty()) {
        stress_spawn(k, rng, known, seen);
    } else if (op < 8) {
        k.finish(known[static_cast<size_t>(rng.next()) % known.size()], rng.next() % 5);
    } else if (op < 9) {
        k.destroy_now(known[static_cast<size_t>(rng.next()) % known.size()], 1);
    } else {
        k.set_blocked(known[static_cast<size_t>(rng.next()) % known.size()], rng.next() % 2 == 0);
    }
}

// Veraltete Ids aussortieren.
void drop_stale(const TaskKernel& k, std::vector<TaskId>& known) {
    for (size_t j = 0; j < known.size();) {
        if (!k.get(known[j])) {
            known[j] = known.back();
            known.pop_back();
        } else {
            ++j;
        }
    }
}

// Alles beenden: Tasks ohne Elter (oder mit beendetem Elter) über die Warteschlange.
void finish_free_tasks(TaskKernel& k, const std::vector<TaskId>& known) {
    for (const TaskId id : known) {
        const Task* t = k.get(id);
        if (t && !k.get(t->parent())) k.finish(id, 0);
    }
}

void check_all_stale(const TaskKernel& k, const std::vector<TaskId>& seen) {
    for (const TaskId id : seen) {
        if (k.get(id) != nullptr) {
            test::fail(__FILE__, __LINE__, "veraltete Id liefert Task");
            break;
        }
    }
}

}  // namespace

TEST("core: TaskKernel spawn stellt Create mit den Argumenten zu") {
    World w;
    TaskKernel k;
    register_probes(k, w, {1, 0x22});
    k.register_class(0x3a, [&w] { return std::make_unique<Probe>(w); }, "Blende");
    CHECK_EQ(k.class_name(0x3a), std::string_view("Blende"));
    CHECK(k.class_name(0x99).empty());

    const TaskId root = k.spawn(1, {});
    REQUIRE(root);
    MsgArgs args;
    args.a = 4;
    args.b = -7;
    const TaskId fe = k.spawn(0x22, root, args);
    REQUIRE(fe);
    REQUIRE(w.log.size() == 2);
    CHECK(same(w.log[1], 0x22, Msg::Create));
    CHECK_EQ(w.log[1].a, int64_t{4});
    CHECK_EQ(w.log[1].b, int64_t{-7});
    const Task* t = k.get(fe);
    REQUIRE(t != nullptr);
    CHECK(t->id() == fe);
    CHECK(t->parent() == root);
    CHECK_EQ(t->task_class(), TaskClass{0x22});
    CHECK(!k.get(root)->parent());
    CHECK_EQ(k.live_count(), size_t{2});
}

TEST("core: TaskKernel unbekannte Klasse liefert ungültige Id") {
    const World w;
    TaskKernel k;
    const TaskId id = k.spawn(0x55, {});
    CHECK(!id);
    CHECK(k.get(id) == nullptr);
    CHECK_EQ(k.live_count(), size_t{0});
}

// Reihenfolge nach 0x538140 / 0x537e70, siehe Kommentar an TaskKernel::destroy.
TEST("core: TaskKernel Destroy-Reihenfolge (finish über die Warteschlange)") {
    World w;
    TaskKernel k;
    register_probes(k, w, {9, 10, 11, 12, 13});
    const TaskId top = k.spawn(9, {});
    const TaskId p = k.spawn(10, top);
    const TaskId c1 = k.spawn(11, p);
    const TaskId g1 = k.spawn(12, c1);
    const TaskId c2 = k.spawn(13, p);
    REQUIRE(top && p && c1 && g1 && c2);
    w.log.clear();

    k.finish(p, 7);
    CHECK(w.log.empty());  // erst beim flush
    CHECK(k.get(p) != nullptr);
    // Im ChildEnded ist das Kind schon weg.
    bool child_gone = true;
    w.hook = [&](TaskKernel& kk, Probe&, Msg m, const MsgArgs& a) -> int64_t {
        if (m == Msg::ChildEnded && kk.get(a.task) != nullptr) child_gone = false;
        return 0;
    };
    k.flush();

    struct Step {
        TaskClass who;
        Msg msg;
    };
    const std::vector<Step> want = {
        {10, Msg::Destroy},    {11, Msg::Destroy}, {12, Msg::Destroy},    {11, Msg::ChildEnded},
        {10, Msg::ChildEnded}, {13, Msg::Destroy}, {10, Msg::ChildEnded}, {9, Msg::ChildEnded},
    };
    REQUIRE(w.log.size() == want.size());
    for (size_t i = 0; i < want.size(); ++i) {
        CHECK(same(w.log[i], want[i].who, want[i].msg));
        CHECK_EQ(w.log[i].b == 7 || w.log[i].a == 7, true);
    }
    // Destroy trägt das Ergebnis in a an alle Kinder weiter (0x537e70 mit a, b der Art-2-Nachricht).
    CHECK_EQ(w.log[1].a, int64_t{7});
    // ChildEnded: a = Klasse, b = Ergebnis, task = Id des Kindes.
    CHECK_EQ(w.log[3].a, int64_t{12});
    CHECK(w.log[3].task == g1);
    CHECK_EQ(w.log[4].a, int64_t{11});
    CHECK(w.log[4].task == c1);
    CHECK_EQ(w.log[7].a, int64_t{10});
    CHECK_EQ(w.log[7].b, int64_t{7});
    CHECK(w.log[7].task == p);
    CHECK(child_gone);
    CHECK(k.get(p) == nullptr);
    CHECK(k.get(c1) == nullptr);
    CHECK(k.get(g1) == nullptr);
    CHECK(k.get(c2) == nullptr);
    CHECK(k.get(top) != nullptr);
    CHECK_EQ(k.live_count(), size_t{1});
    CHECK_EQ(w.destructed, 4);
}

TEST("core: TaskKernel gesperrter Task nimmt nur Destroy und Arten ab 0x13") {
    World w;
    TaskKernel k;
    register_probes(k, w, {1, 2});
    w.hook = [](TaskKernel&, Probe&, Msg m, const MsgArgs&) -> int64_t { return m == Msg::FadeGet ? 42 : 1; };
    const TaskId root = k.spawn(1, {});
    const TaskId t = k.spawn(2, root);
    k.set_blocked(t, kBlock);
    CHECK(k.is_blocked(t));
    CHECK(!k.is_blocked(root));
    w.log.clear();
    CHECK_EQ(k.send(t, Msg::QuitKey), int64_t{0});
    CHECK_EQ(k.send(t, Msg::FrameTimer), int64_t{0});
    CHECK_EQ(k.send(t, Msg::ChildEnded), int64_t{0});
    CHECK(w.log.empty());
    CHECK_EQ(k.send(t, Msg::GraphicsReload), int64_t{1});
    CHECK_EQ(k.send(t, Msg::FadeGet), int64_t{42});
    CHECK_EQ(w.log.size(), size_t{2});
    k.post(t, Msg::QuitKey);
    k.flush();
    CHECK_EQ(w.log.size(), size_t{2});
    k.destroy_now(t, 3);  // Destroy kommt durch
    CHECK(same(w.log.back(), 1, Msg::ChildEnded));
    CHECK_EQ(w.count(2, Msg::Destroy), size_t{1});
    CHECK(k.get(t) == nullptr);
}

TEST("core: TaskKernel Sperre wirkt auf den Teilbaum und zählt (ORIGINAL)") {
    World w;
    TaskKernel k;
    register_probes(k, w, {1, 2, 3});
    const TaskId a = k.spawn(1, {});
    const TaskId b = k.spawn(2, a);
    const TaskId c = k.spawn(3, b);
    k.set_blocked(a, kBlock);
    CHECK(k.is_blocked(a) && k.is_blocked(b) && k.is_blocked(c));
    // Kinder, die nach dem Sperren entstehen, sind frei (0x5379f0 setzt +0x28 = 0).
    const TaskId d = k.spawn(3, b);
    CHECK(!k.is_blocked(d));
    // Zähler (0x538300 / 0x538310): zweimal gesperrt braucht zweimal entsperren, darunter nicht unter 0.
    k.set_blocked(b, kBlock);
    k.set_blocked(a, kUnblock);
    CHECK(!k.is_blocked(a));
    CHECK(k.is_blocked(b));
    CHECK(k.is_blocked(c));
    CHECK(!k.is_blocked(d));
    k.set_blocked(b, kUnblock);
    CHECK(!k.is_blocked(b) && !k.is_blocked(c));
    k.set_blocked(b, kUnblock);  // schon 0, bleibt 0
    k.set_blocked(b, kBlock);
    CHECK(k.is_blocked(b));
    k.set_blocked(b, kUnblock);
    CHECK(!k.is_blocked(b));
    CHECK(!k.is_blocked(TaskId{}));
}

TEST("core: TaskKernel gesperrter Elter verpasst ChildEnded (ORIGINAL)") {
    World w;
    TaskKernel k;
    register_probes(k, w, {1, 2});
    const TaskId p = k.spawn(1, {});
    const TaskId c = k.spawn(2, p);
    k.set_blocked(p, kBlock);  // sperrt auch c; Destroy kommt trotzdem an
    w.log.clear();
    k.finish(c, 5);
    k.flush();
    CHECK(k.get(c) == nullptr);
    CHECK_EQ(w.count(2, Msg::Destroy), size_t{1});
    CHECK_EQ(w.count(1, Msg::ChildEnded), size_t{0});
}

TEST("core: TaskKernel post stellt erst bei flush zu, in Reihenfolge, auch Nachgereichtes") {
    World w;
    TaskKernel k;
    register_probes(k, w, {1, 2});
    const TaskId a = k.spawn(1, {});
    const TaskId b = k.spawn(2, {});
    w.log.clear();
    w.hook = [&](TaskKernel& kk, Probe& self, Msg m, const MsgArgs& args) -> int64_t {
        // Während des flush gepostet: kommt im selben flush nach den schon wartenden.
        if (self.task_class() == 1 && m == Msg::FadeSet && args.a == 1) {
            MsgArgs n;
            n.a = 99;
            kk.post(b, Msg::FadeSet, n);
        }
        return 0;
    };
    MsgArgs x;
    x.a = 1;
    k.post(a, Msg::FadeSet, x);
    x.a = 2;
    k.post(b, Msg::FadeSet, x);
    x.a = 3;
    k.post(a, Msg::FadeSet, x);
    CHECK(w.log.empty());
    k.flush();
    REQUIRE(w.log.size() == 4);
    CHECK(w.log[0].who == 1 && w.log[0].a == 1);
    CHECK(w.log[1].who == 2 && w.log[1].a == 2);
    CHECK(w.log[2].who == 1 && w.log[2].a == 3);
    CHECK(w.log[3].who == 2 && w.log[3].a == 99);
    k.flush();
    CHECK_EQ(w.log.size(), size_t{4});
}

TEST("core: TaskKernel clear_queue verwirft, auch während flush") {
    World w;
    TaskKernel k;
    register_probes(k, w, {1});
    const TaskId a = k.spawn(1, {});
    w.log.clear();
    k.post(a, Msg::FadeSet);
    k.clear_queue();
    k.flush();
    CHECK(w.log.empty());
    w.hook = [](TaskKernel& kk, Probe&, Msg m, const MsgArgs&) -> int64_t {
        if (m == Msg::FadeSet) kk.clear_queue();
        return 0;
    };
    k.post(a, Msg::FadeSet);
    k.post(a, Msg::FadeActive);
    k.flush();
    CHECK_EQ(w.log.size(), size_t{1});
}

TEST("core: TaskKernel veraltete Id liefert nullptr") {
    World w;
    TaskKernel k;
    register_probes(k, w, {1});
    const TaskId a = k.spawn(1, {});
    k.destroy_now(a, 0);
    CHECK(k.get(a) == nullptr);
    CHECK_EQ(k.send(a, Msg::FadeGet), int64_t{0});
    const TaskId b = k.spawn(1, {});  // gleicher Platz, neue Generation
    REQUIRE(b);
    CHECK_EQ(b.index, a.index);
    CHECK(b.generation != a.generation);
    CHECK(k.get(a) == nullptr);
    CHECK(k.get(b) != nullptr);
    // Nachricht an die alte Id in der Warteschlange verfällt.
    w.log.clear();
    k.post(a, Msg::FadeSet);
    k.flush();
    CHECK(w.log.empty());
    CHECK(k.get(TaskId{}) == nullptr);
    CHECK(k.get(TaskId{1000, 1}) == nullptr);
}

TEST("core: TaskKernel broadcast erreicht den Teilbaum in Vorordnung") {
    World w;
    TaskKernel k;
    register_probes(k, w, {1, 2, 3, 4, 5});
    const TaskId r = k.spawn(1, {});
    const TaskId c1 = k.spawn(2, r);
    k.spawn(3, c1);
    k.spawn(4, r);
    k.spawn(5, {});  // außerhalb
    w.log.clear();
    k.broadcast(r, Msg::GraphicsReload);
    REQUIRE(w.log.size() == 4);
    CHECK(same(w.log[0], 1, Msg::GraphicsReload));
    CHECK(same(w.log[1], 2, Msg::GraphicsReload));
    CHECK(same(w.log[2], 3, Msg::GraphicsReload));
    CHECK(same(w.log[3], 4, Msg::GraphicsReload));
    // Gesperrte im Teilbaum bekommen nur passes_block-Arten.
    k.set_blocked(c1, kBlock);
    w.log.clear();
    k.broadcast(r, Msg::QuitKey);
    CHECK_EQ(w.log.size(), size_t{2});
    // Destroy als Rundruf baut den Teilbaum genau einmal ab.
    w.log.clear();
    k.broadcast(r, Msg::Destroy, MsgArgs{1, 0, {}, {}});
    CHECK_EQ(w.count(1, Msg::Destroy) + w.count(2, Msg::Destroy) + w.count(3, Msg::Destroy) + w.count(4, Msg::Destroy),
             size_t{4});
    CHECK_EQ(k.live_count(), size_t{1});
}

TEST("core: TaskKernel Beenden im eigenen on_message") {
    World w;
    TaskKernel k;
    register_probes(k, w, {1, 2});
    const TaskId p = k.spawn(1, {});
    const TaskId c = k.spawn(2, p);
    int destructed_inside = -1;
    w.hook = [&](TaskKernel& kk, Probe& self, Msg m, const MsgArgs&) -> int64_t {
        if (self.task_class() == 2 && m == Msg::FadeSet) {
            kk.destroy_now(self.id(), 11);
            // Objekt lebt bis zum Ende des äußeren Aufrufs weiter, die Id ist aber schon veraltet.
            self.touch();
            destructed_inside = w.destructed;
            CHECK(kk.get(self.id()) == nullptr);
        }
        return 0;
    };
    const int before = w.destructed;
    k.send(c, Msg::FadeSet);
    CHECK_EQ(destructed_inside, before);
    CHECK_EQ(w.destructed, before + 1);
    CHECK(k.get(c) == nullptr);
    CHECK_EQ(w.count(1, Msg::ChildEnded), size_t{1});
    // Doppeltes finish: das zweite Destroy verfällt, ChildEnded nur einmal.
    const TaskId c2 = k.spawn(2, p);
    w.log.clear();
    w.hook = nullptr;
    k.finish(c2, 1);
    k.finish(c2, 2);
    k.flush();
    CHECK_EQ(w.count(2, Msg::Destroy), size_t{1});
    CHECK_EQ(w.count(1, Msg::ChildEnded), size_t{1});
}

TEST("core: TaskKernel kein Kind unter einem Elter im Abbau") {
    World w;
    TaskKernel k;
    register_probes(k, w, {1, 2});
    const TaskId p = k.spawn(1, {});
    k.spawn(2, p);
    TaskId late{1, 1};
    w.hook = [&](TaskKernel& kk, Probe& self, Msg m, const MsgArgs&) -> int64_t {
        // Der Elter reagiert auf ChildEnded mit einem neuen Kind (wie die Wurzel bei 0x4025f0).
        if (self.task_class() == 1 && m == Msg::ChildEnded) late = kk.spawn(2, self.id());
        return 0;
    };
    k.destroy_now(p, 0);
    CHECK(!late);
    CHECK_EQ(k.live_count(), size_t{0});
    CHECK_EQ(w.constructed, w.destructed);
}

TEST("core: TaskKernel Abbau des Kerns löscht übrige Tasks ohne Nachrichten") {
    World w;
    {
        TaskKernel k;
        register_probes(k, w, {1, 2});
        const TaskId p = k.spawn(1, {});
        k.spawn(2, p);
        k.spawn(2, p);
        k.post(p, Msg::FadeSet);
        w.log.clear();
    }
    CHECK(w.log.empty());
    CHECK_EQ(w.constructed, 3);
    CHECK_EQ(w.destructed, 3);
}

// Stresstest (Abnahme w2-kern): 10000 zufällige spawn/finish/destroy_now mit fester Saat, am Ende kein Task und kein
// Objekt übrig, jede veraltete Id liefert nullptr.
TEST("core: TaskKernel Stresstest 10000 spawn/finish") {
    World w;
    TaskKernel k;
    register_probes(k, w, {1, 2, 3, 4});
    restta::MsvcRand rng(20261130);
    std::vector<TaskId> known;
    std::vector<TaskId> seen;
    size_t child_ended = 0;
    size_t destroys = 0;
    w.hook = stress_hook(child_ended, destroys);
    for (int i = 0; i < 10000; ++i) {
        stress_step(k, rng, known, seen);
        if (rng.next() % 3 == 0) k.flush();
        drop_stale(k, known);
        if (k.live_count() != known.size()) {
            test::fail(__FILE__, __LINE__, "live_count passt nicht zu den lebenden Ids");
            break;
        }
    }
    finish_free_tasks(k, known);
    k.flush();
    CHECK_EQ(k.live_count(), size_t{0});
    CHECK_EQ(w.constructed, w.destructed);
    CHECK(destroys > 1000);
    CHECK(child_ended > 100);
    check_all_stale(k, seen);
}
