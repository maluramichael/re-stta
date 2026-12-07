// Tests der Blende (game/fade.h), Testideen aus docs/engine/start-schleife.md 5 (Blende).
#include "test.h"

#include "core/files.h"
#include "core/tasks.h"
#include "core/timers.h"
#include "game/fade.h"

#include <cmath>
#include <memory>
#include <string>
#include <vector>

using restta::FrameTimers;
using restta::Msg;
using restta::MsgArgs;
using restta::Task;
using restta::TaskId;
using restta::TaskKernel;
using restta::TimerRepeat;
using namespace restta::game;

namespace {

constexpr float kTick = static_cast<float>(1.0 / 30.0);  // Tickdauer der Spiel-Uhr als float wie frame_seconds_get

// Unabhängig von fade_step aus der Regel abgeleitet (0x403c90): Schritt = Tick / Dauer, Wert wandert in float und
// wird beim Überschießen aufs Ziel geklemmt; dazu ein Tick, in dem "Wert gleich Ziel" festgestellt wird.
int expected_ticks(float from, float to, float duration) {
    const float step = kTick / duration;
    float v = from;
    int moves = 0;
    while (v != to) {
        v = v < to ? std::fmin(v + step, to) : std::fmax(v - step, to);
        ++moves;
    }
    return moves + 1;
}

// Läuft bis Reached; Rückgabe: Zahl der Ticks mit fade_step (Idle zählt nicht).
int run_until_reached(FadeState& s, int limit = 10000) {
    for (int n = 1; n <= limit; ++n) {
        if (fade_step(s, kTick) == FadeStep::Reached) return n;
    }
    return -1;
}

// Empfänger der Rückmeldungen.
struct Inbox {
    std::vector<MsgArgs> done;
    std::vector<TaskId> restart_on_done;  // FadeDone startet sofort eine neue Blende (wie Übergang und Wurzel)
    TaskId fade;
};

class Receiver : public Task {
public:
    explicit Receiver(Inbox& in) : in_(in) {}
    int64_t on_message(TaskKernel& k, Msg msg, const MsgArgs& args) override {
        if (msg == Msg::FadeDone) {
            in_.done.push_back(args);
            if (!in_.restart_on_done.empty()) {
                in_.restart_on_done.clear();
                fade_start(k, in_.fade, id(), 5, 6, 0.0f, 0.4f);
            }
        }
        return 0;
    }

private:
    Inbox& in_;
};

struct Rig {
    TaskKernel k;
    FrameTimers timers;
    Inbox inbox;
    std::vector<float> volumes;
    int reloads = 0;
    TaskId announced;
    TaskId fade;
    TaskId receiver;

    Rig() {
        FadeServices s;
        s.timers = &timers;
        s.tick_seconds = [] { return kTick; };
        s.set_sfx_volume = [this](float v) { volumes.push_back(v); };
        s.reload_image = [this] { ++reloads; };
        s.announce = [this](TaskId id) { announced = id; };
        register_fade_class(k, s);
        k.register_class(0x70, [this] { return std::make_unique<Receiver>(inbox); }, "Empfänger");
        fade = k.spawn(kFadeClass, {});
        receiver = k.spawn(0x70, {});
        inbox.fade = fade;
    }
    void tick() {
        timers.update(k, 0);
        k.flush();
    }
    const FadeState& state() const { return *fade_state(k, fade); }
};

}  // namespace

TEST("game: Blende Tickzahl aus der Regel") {
    // 0 auf 1 in 0,4 s bei 30 Hz: 12 Schritte zu 1/12 rechnerisch, je nach float-Rundung 12 oder 13, plus ein Tick.
    const int up = expected_ticks(0.0f, 1.0f, 0.4f);
    CHECK(up == 13 || up == 14);
    FadeState s;
    fade_begin(s, 1.0f, 0.4f);
    CHECK_EQ(run_until_reached(s), up);
    CHECK_EQ(s.value, 1.0f);

    const int down = expected_ticks(1.0f, 0.0f, 0.4f);
    CHECK(down == 13 || down == 14);
    fade_begin(s, 0.0f, 0.4f);
    CHECK_EQ(run_until_reached(s), down);
    CHECK_EQ(s.value, 0.0f);

    // 4 s (Einsatz-Ergebnis 2 und 3): 120 oder 121 Schritte plus ein Tick.
    const int slow = expected_ticks(0.0f, 1.0f, 4.0f);
    CHECK(slow == 121 || slow == 122);
    fade_begin(s, 1.0f, 4.0f);
    s.value = 0.0f;
    CHECK_EQ(run_until_reached(s), slow);

    // Teilweg von 0,5 aus.
    const int half = expected_ticks(0.5f, 1.0f, 0.4f);
    s.value = 0.5f;
    fade_begin(s, 1.0f, 0.4f);
    CHECK_EQ(run_until_reached(s), half);
}

TEST("game: Blende Ziel erst im folgenden Tick festgestellt, Wert am Ziel geklemmt") {
    FadeState s;
    s.value = 0.9f;
    fade_begin(s, 1.0f, 0.4f);  // Schritt 1/12 > 0,1 - 1/12: zweiter Schritt schießt über
    CHECK(fade_step(s, kTick) == FadeStep::Moved);
    CHECK(s.value < 1.0f);
    CHECK(fade_step(s, kTick) == FadeStep::Moved);
    CHECK_EQ(s.value, 1.0f);  // geklemmt
    CHECK_EQ(s.request.mode, 1);
    FadeRequest done;
    CHECK(fade_step(s, kTick, &done) == FadeStep::Reached);
    CHECK_EQ(done.mode, 1);  // Kopie vor dem Anhalten
    CHECK_EQ(s.request.mode, 0);
    CHECK(fade_step(s, kTick) == FadeStep::Idle);
}

TEST("game: Blende fade_apply übernimmt Ziel und Dauer nur in Modus 1") {
    FadeState s;
    fade_begin(s, 1.0f, 0.4f, TaskId{3, 1}, 7, 8);
    CHECK_EQ(s.target, 1.0f);
    CHECK_EQ(s.duration, 0.4f);
    CHECK_EQ(s.request.x, int64_t{7});
    FadeRequest r;
    r.mode = 2;
    fade_apply(s, r, 0.0f, 9.0f);
    CHECK_EQ(s.request.mode, 2);
    CHECK_EQ(s.target, 1.0f);  // stehen geblieben
    CHECK_EQ(s.duration, 0.4f);
    CHECK(!s.request.notify);                      // die vier Wörter aber übernommen
    CHECK(fade_step(s, kTick) == FadeStep::Idle);  // Modus 2 bewegt sich nicht
    fade_halt(s);
    CHECK_EQ(s.request.mode, 0);
}

TEST("game: Blende Deckkraft (1 - Wert) * 255, Modus 0 zeichnet nichts") {
    FadeState s;
    s.request.mode = 1;
    s.value = 0.0f;
    CHECK_EQ(int{fade_overlay_alpha(s)}, 255);
    s.value = 1.0f;
    CHECK_EQ(int{fade_overlay_alpha(s)}, 0);
    s.value = 0.5f;
    CHECK_EQ(int{fade_overlay_alpha(s)}, 127);  // 127,5 abgeschnitten (__ftol)
    s.value = 0.25f;
    CHECK_EQ(int{fade_overlay_alpha(s)}, 191);
    s.request.mode = 2;
    CHECK(fade_draws(s));
    CHECK_EQ(int{fade_overlay_alpha(s)}, 191);
    // Gestoppte Blende bei Wert 0 (wäre schwarz): zeichnet nichts.
    s.request.mode = 0;
    s.value = 0.0f;
    CHECK(!fade_draws(s));
    CHECK_EQ(int{fade_overlay_alpha(s)}, 0);
    s.request.mode = 3;
    CHECK(!fade_draws(s));
}

TEST("game: Blende Lautstärke folgt dem Wert") {
    FadeState s;
    s.sound_follows = 1;
    s.value = 0.25f;
    CHECK_EQ(fade_volume(s), 0.25f);
    s.sound_follows = 0;
    CHECK_EQ(fade_volume(s), 1.0f);
    s.sound_follows = 2;  // Vergleich == 1
    CHECK_EQ(fade_volume(s), 1.0f);
}

TEST("game: Blende Dauer 0 springt aufs Ziel (ABWEICHUNG)") {
    FadeState s;
    fade_begin(s, 1.0f, 0.0f);
    CHECK(fade_step(s, kTick) == FadeStep::Moved);
    CHECK_EQ(s.value, 1.0f);
    CHECK(fade_step(s, kTick) == FadeStep::Reached);
}

TEST("game: Blende-Task Create meldet sich an, lädt das Bild, Ton folgt") {
    Rig r;
    REQUIRE(r.fade);
    CHECK(r.announced == r.fade);
    CHECK_EQ(r.reloads, 1);
    CHECK_EQ(r.state().request.mode, 0);
    CHECK_EQ(r.state().sound_follows, 1);
    CHECK_EQ(r.k.send(r.fade, Msg::FadeSoundGet), int64_t{1});
    CHECK_EQ(r.k.send(r.fade, Msg::FadeActive), int64_t{0});
    CHECK(unpack_task_id(r.k.send(r.fade, Msg::FadeGet)) == r.fade);
    r.k.broadcast(r.fade, Msg::GraphicsReload);
    CHECK_EQ(r.reloads, 2);
}

TEST("game: Blende-Task FadeDone genau einmal, Ton folgt je Tick") {
    Rig r;
    fade_start(r.k, r.fade, r.receiver, 11, 12, 1.0f, 0.4f);
    CHECK_EQ(r.k.send(r.fade, Msg::FadeActive), int64_t{1});
    const int expected = expected_ticks(0.0f, 1.0f, 0.4f);
    int ticks = 0;
    while (r.inbox.done.empty() && ticks < 100) {
        r.tick();
        ++ticks;
    }
    CHECK_EQ(ticks, expected);
    // Lautstärke nur in den Bewegungs-Ticks, gleich dem Wert, zuletzt 1.0.
    REQUIRE(r.volumes.size() == static_cast<size_t>(expected - 1));
    for (size_t i = 1; i < r.volumes.size(); ++i) CHECK(r.volumes[i] > r.volumes[i - 1]);
    CHECK_EQ(r.volumes.back(), 1.0f);
    for (int i = 0; i < 20; ++i) r.tick();
    REQUIRE(r.inbox.done.size() == 1);
    const MsgArgs& d = r.inbox.done[0];
    CHECK_EQ(d.a, int64_t{11});
    CHECK_EQ(d.b, int64_t{12});
    const auto* req = static_cast<const FadeRequest*>(d.data.get());
    REQUIRE(req);
    CHECK_EQ(req->mode, 1);
    CHECK(req->notify == r.receiver);
    CHECK_EQ(r.state().request.mode, 0);
    CHECK_EQ(int{fade_overlay_alpha(r.state())}, 0);
    CHECK_EQ(r.volumes.size(), static_cast<size_t>(expected - 1));  // angehalten: keine weiteren Lautstärken
}

TEST("game: Blende-Task ohne Ton-Kopplung setzt Lautstärke 1") {
    Rig r;
    MsgArgs off;
    off.a = 0;
    r.k.send(r.fade, Msg::FadeSoundSet, off);
    fade_start(r.k, r.fade, {}, 0, 0, 0.0f, 0.4f);
    // Startwert 0 = Ziel: sofort Reached, keine Lautstärke; danach mit Weg.
    r.tick();
    CHECK(r.volumes.empty());
    fade_start(r.k, r.fade, {}, 0, 0, 1.0f, 0.4f);
    r.tick();
    REQUIRE(r.volumes.size() == 1);
    CHECK_EQ(r.volumes[0], 1.0f);
    CHECK(r.state().value > 0.0f);
}

TEST("game: Blende-Task neue Blende im Rückruf läuft weiter") {
    Rig r;
    r.inbox.restart_on_done.push_back(r.fade);
    fade_start(r.k, r.fade, r.receiver, 1, 2, 1.0f, 0.4f);
    for (int i = 0; i < 100 && r.inbox.done.size() < 2; ++i) r.tick();
    REQUIRE(r.inbox.done.size() == 2);
    CHECK_EQ(r.inbox.done[1].a, int64_t{5});
    CHECK_EQ(r.state().value, 0.0f);
    CHECK_EQ(r.state().request.mode, 0);
}

TEST("game: Blende-Task FadeSet ohne Auftrag wird verworfen (ABWEICHUNG)") {
    Rig r;
    fade_start(r.k, r.fade, {}, 0, 0, 1.0f, 0.4f);
    r.k.send(r.fade, Msg::FadeSet);
    CHECK_EQ(r.state().request.mode, 1);
    fade_stop(r.k, r.fade);
    CHECK_EQ(r.state().request.mode, 0);
    CHECK(fade_state(r.k, r.receiver) == nullptr);
}

TEST("game: Blende Bild in der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const restta::files::FileSystem fs(dir);
    CHECK(fs.exists(kFadeImagePath));
}
