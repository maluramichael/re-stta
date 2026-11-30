// Tests des Übergangs (game/transition.h): Protokoll aus docs/engine/start-schleife.md 3.9.
#include "test.h"

#include "core/tasks.h"
#include "core/timers.h"
#include "game/fade.h"
#include "game/transition.h"

#include <memory>
#include <string>
#include <vector>

using restta::FrameTimers;
using restta::Msg;
using restta::MsgArgs;
using restta::Task;
using restta::TaskClass;
using restta::TaskId;
using restta::TaskKernel;
using namespace restta::game;

namespace {

constexpr float kTick = static_cast<float>(1.0 / 30.0);
constexpr TaskClass kParent = 0x70;

struct Event {
    Msg msg;
    int64_t a;
    int64_t b;
    int tick;
};

struct World {
    std::vector<Event> log;  // was der Elter bekommt
    int tick = 0;
    bool answer_shown = true;  // Elter antwortet auf TransitionShown mit TransitionNext (wie die Wurzel)
    TaskId transition;
};

class Parent : public Task {
public:
    explicit Parent(World& w) : w_(w) {}
    int64_t on_message(TaskKernel& k, Msg msg, const MsgArgs& args) override {
        if (msg == Msg::Create) return 0;
        w_.log.push_back({msg, args.a, args.b, w_.tick});
        if (msg == Msg::TransitionShown && w_.answer_shown) k.send(w_.transition, Msg::TransitionNext);
        return 0;
    }

private:
    World& w_;
};

struct Rig {
    TaskKernel k;
    FrameTimers timers;
    World w;
    TaskId fade;
    TaskId parent;
    int closes = 0;

    Rig() {
        FadeServices fs;
        fs.timers = &timers;
        fs.tick_seconds = [] { return kTick; };
        fs.announce = [this](TaskId id) { fade = id; };
        register_fade_class(k, fs);
        TransitionServices ts;
        ts.timers = &timers;
        ts.tick_seconds = [] { return kTick; };
        ts.fade = [this] { return fade; };
        ts.close_sound_streams = [this] { ++closes; };
        register_transition_class(k, ts);
        k.register_class(kParent, [this] { return std::make_unique<Parent>(w); }, "Elter");
        k.spawn(kFadeClass, {});
        parent = k.spawn(kParent, {});
    }
    TaskId start(int64_t origin, int64_t result) {
        MsgArgs m;
        m.a = origin;
        m.b = result;
        w.transition = k.spawn(kTransitionClass, parent, m);
        return w.transition;
    }
    void tick() {
        ++w.tick;
        timers.update(k, 0);
        k.flush();
    }
    const FadeState& fade_s() const { return *fade_state(k, fade); }
};

// Ticks einer Blende von "from" nach "to" in 0,4 s nach der Regel aus fade.h (Bewegung plus Feststellung).
int fade_ticks(float from, float to) {
    FadeState s;
    s.value = from;
    fade_begin(s, to, kTransitionFadeSeconds);
    for (int n = 1; n < 1000; ++n)
        if (fade_step(s, kTick) == FadeStep::Reached) return n;
    return -1;
}

}  // namespace

TEST("game: Übergang Folge Create, eingeblendet, TransitionNext, ausgeblendet, Ende") {
    Rig r;
    const TaskId t = r.start(0x22, 7);
    REQUIRE(t);
    // Create: Blende auf 1.0 in 0,4 s mit Rückmeldung an den Übergang, x = 0; Tonströme zu, Text leer.
    CHECK_EQ(r.closes, 1);
    CHECK_EQ(r.fade_s().request.mode, 1);
    CHECK(r.fade_s().request.notify == t);
    CHECK_EQ(r.fade_s().request.x, int64_t{0});
    CHECK_EQ(r.fade_s().target, 1.0f);
    CHECK_EQ(r.fade_s().duration, kTransitionFadeSeconds);
    const TransitionState* st = transition_state(r.k, t);
    REQUIRE(st);
    CHECK_EQ(st->origin, int64_t{0x22});
    CHECK_EQ(st->result, int64_t{7});
    CHECK(st->text1.empty());
    CHECK_EQ(st->text_arg, int64_t{-1});

    const int in = fade_ticks(0.0f, 1.0f);
    const int out = fade_ticks(1.0f, 0.0f);
    for (int i = 0; i < in + out + 10; ++i) r.tick();

    // Elter: TransitionShown(0x22, 7) nach dem Einblenden, TransitionNext(0x22, 7) nach dem Ausblenden, dann das Ende.
    REQUIRE(r.w.log.size() == 3);
    CHECK(r.w.log[0].msg == Msg::TransitionShown);
    CHECK_EQ(r.w.log[0].a, int64_t{0x22});
    CHECK_EQ(r.w.log[0].b, int64_t{7});
    CHECK_EQ(r.w.log[0].tick, in);
    CHECK(r.w.log[1].msg == Msg::TransitionNext);
    CHECK_EQ(r.w.log[1].a, int64_t{0x22});
    CHECK_EQ(r.w.log[1].b, int64_t{7});
    CHECK_EQ(r.w.log[1].tick, in + out);
    CHECK(r.w.log[2].msg == Msg::ChildEnded);
    CHECK_EQ(r.w.log[2].a, int64_t{kTransitionClass});
    CHECK_EQ(r.w.log[2].b, int64_t{0});
    CHECK_EQ(r.w.log[2].tick, in + out);  // finish über die Warteschlange, im selben Flush
    CHECK(r.k.get(t) == nullptr);
    CHECK_EQ(r.fade_s().value, 0.0f);  // schwarz; die Wurzel blendet danach die neue Szene ein
    CHECK_EQ(r.fade_s().request.mode, 0);
}

TEST("game: Übergang wartet nach dem Einblenden auf TransitionNext") {
    Rig r;
    r.w.answer_shown = false;
    const TaskId t = r.start(4, 0);
    for (int i = 0; i < 100; ++i) r.tick();
    REQUIRE(r.w.log.size() == 1);
    CHECK(r.w.log[0].msg == Msg::TransitionShown);
    CHECK(r.k.get(t) != nullptr);
    CHECK_EQ(r.fade_s().value, 1.0f);
    // Laufzeit zählt die Ticks (Art 8: += frame_seconds_get).
    CHECK_NEAR(transition_state(r.k, t)->elapsed, 100.0 / 30.0, 1e-3);
    r.k.send(t, Msg::TransitionNext);
    CHECK_EQ(r.fade_s().target, 0.0f);
    CHECK_EQ(r.fade_s().request.x, int64_t{1});
    for (int i = 0; i < 100; ++i) r.tick();
    REQUIRE(r.w.log.size() == 3);
    CHECK(r.w.log[1].msg == Msg::TransitionNext);
    CHECK_EQ(r.w.log[1].a, int64_t{4});
    CHECK(r.k.get(t) == nullptr);
}

TEST("game: Übergang Texte und Schalter") {
    Rig r;
    const TaskId t = r.start(4, 0);
    transition_set_text1(r.k, t, "Zeile eins", 5);
    transition_set_text2(r.k, t, "Zeile zwei", 6);
    const TransitionState* st = transition_state(r.k, t);
    REQUIRE(st);
    CHECK_EQ(st->text1, std::string("Zeile eins"));
    CHECK_EQ(st->text2, std::string("Zeile zwei"));
    CHECK_EQ(st->text_arg, int64_t{6});
    CHECK_EQ(transition_swap_flag_a(r.k, t, 1), int64_t{0});
    CHECK_EQ(transition_swap_flag_a(r.k, t, 3), int64_t{1});
    CHECK_EQ(transition_swap_flag_b(r.k, t, 10), int64_t{0});
    CHECK_EQ(r.k.send(t, Msg::TransitionFlagBGet), int64_t{10});
    transition_set_style(r.k, t, 2);
    CHECK_EQ(st->flag_a, int64_t{3});
    CHECK_EQ(st->style, int64_t{2});
}

TEST("game: Übergang Text höchstens 255 Zeichen (ABWEICHUNG)") {
    Rig r;
    const TaskId t = r.start(4, 0);
    transition_set_text1(r.k, t, std::string(300, 'x'), 0);
    CHECK_EQ(transition_state(r.k, t)->text1.size(), kTransitionTextSize - 1);
    r.k.send(t, Msg::TransitionText2);  // ohne Text
    CHECK(transition_state(r.k, t)->text2.empty());
    transition_set_text2(r.k, t, std::string("ab\0cd", 5), 0);  // strncpy endet am Nullbyte
    CHECK_EQ(transition_state(r.k, t)->text2, std::string("ab"));
}

TEST("game: Übergang ohne Elter meldet nichts") {
    Rig r;
    MsgArgs m;
    m.a = 0x22;
    const TaskId t = r.k.spawn(kTransitionClass, {}, m);
    for (int i = 0; i < 40; ++i) r.tick();
    CHECK(r.k.get(t) != nullptr);
    CHECK(r.w.log.empty());
    CHECK(transition_state(r.k, r.parent) == nullptr);
}
