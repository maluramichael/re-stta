// Tests der Zeitgeber (core/timers.h), Testideen aus docs/engine/start-schleife.md 5 (FrameTimers, MsTimers).
#include "test.h"

#include "core/tasks.h"
#include "core/timers.h"

#include <functional>
#include <vector>

using restta::FrameTimers;
using restta::Msg;
using restta::MsgArgs;
using restta::MsTimers;
using restta::Task;
using restta::TaskId;
using restta::TaskKernel;
using restta::TimerCarry;
using restta::TimerPaused;
using restta::TimerRepeat;

namespace {

constexpr bool kPause = true;
constexpr bool kRun = false;
constexpr bool kBlock = true;
constexpr bool kUnblock = false;

struct Hit {
    TaskId to;
    Msg msg;
    int64_t a;
    int64_t b;
};

struct Rig {
    std::vector<Hit> hits;
    std::function<void(TaskKernel&, Task&, Msg, const MsgArgs&)> hook;
};

class Target : public Task {
public:
    explicit Target(Rig& r) : r_(r) {}
    int64_t on_message(TaskKernel& k, Msg msg, const MsgArgs& args) override {
        if (msg == Msg::FrameTimer || msg == Msg::MsTimer) r_.hits.push_back({id(), msg, args.a, args.b});
        if (r_.hook) r_.hook(k, *this, msg, args);
        return 0;
    }

private:
    Rig& r_;
};

struct Setup {
    Rig rig;
    TaskKernel k;
    Setup() {
        k.register_class(1, [this] { return std::make_unique<Target>(rig); }, "ziel");
    }
    TaskId make() { return k.spawn(1, {}); }
};

// Nummern der update-Aufrufe (ab 1), in denen ein Treffer kam.
std::vector<int> run_frames(Setup& s, FrameTimers& ft, int n) {
    std::vector<int> when;
    for (int i = 1; i <= n; ++i) {
        const size_t before = s.rig.hits.size();
        ft.update(s.k, static_cast<uint32_t>(i));
        for (size_t j = before; j < s.rig.hits.size(); ++j) when.push_back(i);
    }
    return when;
}

std::vector<int> run_ms(Setup& s, MsTimers& mt, int n, uint32_t elapsed) {
    std::vector<int> when;
    uint64_t total = 0;
    for (int i = 1; i <= n; ++i) {
        total += elapsed;
        const size_t before = s.rig.hits.size();
        mt.update(s.k, elapsed, total);
        for (size_t j = before; j < s.rig.hits.size(); ++j) when.push_back(i);
    }
    return when;
}

}  // namespace

TEST("core: FrameTimers Periode 1 jeden Tick, Periode 3 jeden dritten") {
    Setup s;
    const TaskId t = s.make();
    FrameTimers ft;
    const uint32_t h1 = ft.add(t, 1, TimerRepeat);
    CHECK(h1 > 0);
    CHECK_EQ(run_frames(s, ft, 4), (std::vector<int>{1, 2, 3, 4}));
    ft.remove(h1);
    s.rig.hits.clear();
    const uint32_t h3 = ft.add(t, 3, TimerRepeat);
    CHECK(h3 != h1);
    CHECK_EQ(run_frames(s, ft, 9), (std::vector<int>{3, 6, 9}));
    // a = Griff, b = ticks_in_period (hier die Nummer des Aufrufs)
    REQUIRE(!s.rig.hits.empty());
    CHECK_EQ(s.rig.hits[0].a, static_cast<int64_t>(h3));
    CHECK_EQ(s.rig.hits[0].b, int64_t{3});
    CHECK(s.rig.hits[0].msg == Msg::FrameTimer);
}

TEST("core: FrameTimers ohne TimerRepeat einmal, TimerPaused nie") {
    Setup s;
    const TaskId t = s.make();
    FrameTimers ft;
    const uint32_t once = ft.add(t, 2, 0);
    CHECK_EQ(run_frames(s, ft, 6), (std::vector<int>{2}));
    ft.remove(once);  // schon weg, harmlos
    s.rig.hits.clear();
    const uint32_t p = ft.add(t, 1, TimerRepeat | TimerPaused);
    CHECK(run_frames(s, ft, 3).empty());
    ft.set_paused(p, kRun);
    CHECK_EQ(run_frames(s, ft, 2), (std::vector<int>{1, 2}));
    ft.set_paused(p, kPause);
    CHECK(run_frames(s, ft, 2).empty());
}

TEST("core: FrameTimers Löschen im eigenen Rückruf") {
    Setup s;
    const TaskId t = s.make();
    FrameTimers ft;
    uint32_t self = 0, other = 0;
    s.rig.hook = [&](TaskKernel&, Task&, Msg m, const MsgArgs& a) {
        if (m == Msg::FrameTimer && static_cast<uint32_t>(a.a) == self) {
            ft.remove(self);
            ft.remove(other);  // steht weiter hinten, darf in diesem Durchlauf nicht mehr kommen
        }
    };
    self = ft.add(t, 1, TimerRepeat);
    other = ft.add(t, 1, TimerRepeat);
    CHECK_EQ(run_frames(s, ft, 3), (std::vector<int>{1}));
    CHECK_EQ(s.rig.hits[0].a, static_cast<int64_t>(self));
    // remove_all
    s.rig.hook = nullptr;
    s.rig.hits.clear();
    const TaskId u = s.make();
    ft.add(t, 1, TimerRepeat);
    ft.add(u, 1, TimerRepeat);
    ft.add(t, 1, TimerRepeat);
    ft.remove_all(t);
    run_frames(s, ft, 1);
    REQUIRE(s.rig.hits.size() == 1);
    CHECK(s.rig.hits[0].to == u);
}

TEST("core: FrameTimers neuer Zeitgeber im Rückruf kommt im selben Durchlauf (ORIGINAL)") {
    Setup s;
    const TaskId t = s.make();
    FrameTimers ft;
    uint32_t first = 0, added = 0;
    s.rig.hook = [&](TaskKernel&, Task&, Msg m, const MsgArgs& a) {
        if (m == Msg::FrameTimer && static_cast<uint32_t>(a.a) == first && added == 0) added = ft.add(t, 1, 0);
    };
    first = ft.add(t, 5, 0);
    for (int i = 0; i < 20; ++i) ft.add(t, 100, 0);  // Vektor wächst beim Anlegen im Rückruf
    CHECK_EQ(run_frames(s, ft, 5), (std::vector<int>{5, 5}));
    REQUIRE(s.rig.hits.size() == 2);
    CHECK_EQ(s.rig.hits[1].a, static_cast<int64_t>(added));
}

TEST("core: FrameTimers gesperrtes Ziel verliert die Nachricht, Zeitgeber läuft weiter (ORIGINAL)") {
    Setup s;
    const TaskId t = s.make();
    FrameTimers ft;
    ft.add(t, 1, 0);            // einmalig
    ft.add(t, 2, TimerRepeat);  // zählt weiter
    s.k.set_blocked(t, kBlock);
    CHECK(run_frames(s, ft, 3).empty());
    s.k.set_blocked(t, kUnblock);
    // Der einmalige ist verbraucht (Aufruf 1, verloren); der wiederholende hat bei 2 ausgelöst (verloren), stand nach 3
    // auf 1 und kommt im ersten Aufruf nach dem Entsperren (insgesamt 4.), danach wieder zwei später.
    CHECK_EQ(run_frames(s, ft, 3), (std::vector<int>{1, 3}));
}

TEST("core: FrameTimers Ziel beendet, Zeitgeber verschwindet") {
    Setup s;
    const TaskId t = s.make();
    FrameTimers ft;
    ft.add(t, 1, TimerRepeat);
    s.k.destroy_now(t, 0);
    const TaskId u = s.make();  // gleicher Platz, neue Generation
    CHECK_EQ(u.index, t.index);
    CHECK(run_frames(s, ft, 3).empty());
}

TEST("core: MsTimers Überhang mit und ohne TimerCarry") {
    Setup s;
    const TaskId t = s.make();
    {
        MsTimers mt;
        mt.add(t, 100, TimerRepeat);
        CHECK_EQ(run_ms(s, mt, 10, 30), (std::vector<int>{4, 8}));
    }
    s.rig.hits.clear();
    {
        MsTimers mt;
        mt.add(t, 100, TimerRepeat | TimerCarry);
        // 300 ms in 10 Schritten: dreimal, Takt bleibt (rest + periode - vergangen)
        CHECK_EQ(run_ms(s, mt, 10, 30), (std::vector<int>{4, 7, 10}));
    }
    s.rig.hits.clear();
    {
        MsTimers mt;
        mt.add(t, 30, TimerRepeat);  // genau gleich fällt
        CHECK_EQ(run_ms(s, mt, 2, 30), (std::vector<int>{1, 2}));
        REQUIRE(s.rig.hits.size() == 2);
        CHECK(s.rig.hits[1].msg == Msg::MsTimer);
        CHECK_EQ(s.rig.hits[1].b, int64_t{60});  // Gesamtzeit
    }
}

TEST("core: MsTimers Rest nie negativ, höchstens einmal je update") {
    Setup s;
    const TaskId t = s.make();
    MsTimers mt;
    mt.add(t, 10, TimerRepeat | TimerCarry);
    mt.update(s.k, 50, 50);  // fünf Perioden vergangen: einmal, Rest max(0, 10 + 10 - 50) = 0
    CHECK_EQ(s.rig.hits.size(), size_t{1});
    mt.update(s.k, 0, 50);  // Rest 0 ist fällig, auch ohne vergangene Zeit
    CHECK_EQ(s.rig.hits.size(), size_t{2});
    mt.update(s.k, 0, 50);  // jetzt Rest 10 + 0 - 0 = 10
    CHECK_EQ(s.rig.hits.size(), size_t{2});
}

TEST("core: MsTimers einmalig, Pause und gesperrter Empfänger") {
    Setup s;
    const TaskId t = s.make();
    MsTimers mt;
    mt.add(t, 50, 0);
    CHECK_EQ(run_ms(s, mt, 6, 20), (std::vector<int>{3}));
    s.rig.hits.clear();
    const uint32_t h = mt.add(t, 100, TimerRepeat);
    // Gesperrt: bekommt nichts und die Restzeit steht (0x5377d0 prüft die Sperre vor dem Zählen).
    s.k.set_blocked(t, kBlock);
    CHECK(run_ms(s, mt, 3, 60).empty());
    s.k.set_blocked(t, kUnblock);
    CHECK(run_ms(s, mt, 1, 50).empty());
    CHECK_EQ(run_ms(s, mt, 1, 50), (std::vector<int>{1}));
    // Pausiert: ebenso.
    s.rig.hits.clear();
    mt.set_paused(h, kPause);
    CHECK(run_ms(s, mt, 3, 60).empty());
    mt.set_paused(h, kRun);
    CHECK(run_ms(s, mt, 1, 50).empty());
    CHECK_EQ(run_ms(s, mt, 1, 50), (std::vector<int>{1}));
}

TEST("core: MsTimers Löschen im eigenen Rückruf und neuer Zeitgeber im Rückruf (ORIGINAL)") {
    Setup s;
    const TaskId t = s.make();
    MsTimers mt;
    uint32_t self = 0, added = 0;
    s.rig.hook = [&](TaskKernel&, Task&, Msg m, const MsgArgs& a) {
        if (m != Msg::MsTimer || static_cast<uint32_t>(a.a) != self) return;
        mt.remove(self);
        // Neu angelegt im selben Durchlauf: wird sofort mit der vergangenen Zeit verrechnet (20 <= 30) und fällt.
        added = mt.add(t, 20, 0);
    };
    self = mt.add(t, 30, TimerRepeat);
    CHECK_EQ(run_ms(s, mt, 3, 30), (std::vector<int>{1, 1}));
    REQUIRE(s.rig.hits.size() == 2);
    CHECK_EQ(s.rig.hits[1].a, static_cast<int64_t>(added));
    // remove_all
    s.rig.hook = nullptr;
    s.rig.hits.clear();
    mt.add(t, 10, TimerRepeat);
    mt.remove_all(t);
    CHECK(run_ms(s, mt, 2, 10).empty());
}
