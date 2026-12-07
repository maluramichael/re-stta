// Blende (docs/engine/start-schleife.md 3.8). Belege: fadeblank_message_403b00 (Handler, Schritt ab 0x403c90,
// Fall 0x1014 ab 0x403dbb), input_dispatch_1014_4041a0, input_dispatch_1014_p4_404210, input_dispatch_1014_zero_4041f0,
// input_dispatch_1018_1017_404250, debug_overlay_draw_403e30 (Zeichnen), Konstanten 0x55c30c = 1.0, 0x55c314 = 255.0.
#include "game/fade.h"

#include "core/log.h"

#include <memory>
#include <utility>

namespace restta::game {

void fade_apply(FadeState& s, const FadeRequest& request, float target, float duration) {
    s.request = request;
    if (request.mode == 1) {
        s.target = target;
        s.duration = duration;
    }
}

void fade_begin(FadeState& s, float target, float duration, TaskId notify, int64_t x, int64_t y) {
    FadeRequest r;
    r.mode = 1;
    r.notify = notify;
    r.x = x;
    r.y = y;
    fade_apply(s, r, target, duration);
}

void fade_halt(FadeState& s) {
    fade_apply(s, FadeRequest{}, 0.0f, 0.0f);
}

FadeStep fade_step(FadeState& s, float tick_seconds, FadeRequest* reached) {
    if (s.request.mode != 1) return FadeStep::Idle;
    // 0x403c90 kopiert {Modus, Ziel, x, y} vor dem Vergleich und hält dann über 0x4041f0 an.
    if (s.value == s.target) {
        if (reached) *reached = s.request;
        fade_halt(s);
        return FadeStep::Reached;
    }
    // ABWEICHUNG: Dauer 0 oder negativ springt sofort aufs Ziel. Das Original teilt durch 0 (Unendlich, klemmt auch
    // aufs Ziel) bzw. bewegt bei negativer Dauer vom Ziel weg und hörte nie auf.
    if (!(s.duration > 0.0f)) {
        s.value = s.target;
        return FadeStep::Moved;
    }
    const float step = tick_seconds / s.duration;
    if (s.value < s.target) {
        s.value += step;
        if (s.value > s.target) s.value = s.target;
    } else {
        s.value -= step;
        if (s.value < s.target) s.value = s.target;
    }
    return FadeStep::Moved;
}

float fade_volume(const FadeState& s) {
    return s.sound_follows == 1 ? s.value : 1.0f;
}

bool fade_draws(const FadeState& s) {
    return s.request.mode == 1 || s.request.mode == 2;
}

uint8_t fade_overlay_alpha(const FadeState& s) {
    if (!fade_draws(s)) return 0;
    // ftol schneidet zur Null hin ab, danach & 0xff. Der Wert liegt im Betrieb in [0, 1].
    const float a = (1.0f - s.value) * 255.0f;
    // ABWEICHUNG: Werte außerhalb [0, 1] (nur über FadeSet mit fremdem Startwert denkbar) werden geklemmt statt per
    // & 0xff umgebrochen.
    if (!(a > 0.0f)) return 0;
    if (a >= 255.0f) return 255;
    return static_cast<uint8_t>(static_cast<int>(a));
}

// --- Task ---

FadeTask::FadeTask(FadeServices services) : services_(std::move(services)) {}

// Zeitgeber nur bei Destroy abmelden: Beim Abbau des Kerns kann FrameTimers schon weg sein; Zeitgeber toter Ziele
// räumt FrameTimers selbst auf (core/timers.cpp).
FadeTask::~FadeTask() = default;

int64_t FadeTask::on_message(TaskKernel& k, Msg msg, const MsgArgs& args) {
    switch (msg) {
        case Msg::Create:
            // 0x403b9a: Global 0x5b1bb0 = Instanz, Vollbild-Ansicht Ebene 10.0 mit Zeichenrückruf 0x403e30 (hier:
            // Zeichner außerhalb), Zeitgeber jeden Frame, anhalten, Ton folgt, 0xe13 an sich selbst.
            if (services_.announce) services_.announce(id());
            if (services_.timers) timer_ = services_.timers->add(id(), 1, TimerRepeat);
            fade_halt(state_);
            state_.sound_follows = 1;
            k.send(id(), Msg::GraphicsReload);
            return 0;
        case Msg::Destroy:
            if (timer_ != 0 && services_.timers) services_.timers->remove(timer_);
            timer_ = 0;
            return 0;
        case Msg::FrameTimer: {
            const float dt = services_.tick_seconds ? services_.tick_seconds() : 1.0f / 30.0f;
            FadeRequest done;
            switch (fade_step(state_, dt, &done)) {
                case FadeStep::Idle:
                    break;
                case FadeStep::Reached:
                    // Sofort zugestellt (input_dispatch); der Empfänger darf dabei schon die nächste Blende starten,
                    // darum hier danach nichts mehr am Zustand ändern (auch keine Lautstärke, wie 0x403cf1
                    // übersprungen).
                    if (done.notify) {
                        MsgArgs m;
                        m.a = done.x;
                        m.b = done.y;
                        m.data = std::make_shared<const FadeRequest>(done);
                        k.send(done.notify, Msg::FadeDone, m);
                    }
                    break;
                case FadeStep::Moved:
                    if (services_.set_sfx_volume) services_.set_sfx_volume(fade_volume(state_));
                    break;
            }
            return 0;
        }
        case Msg::GraphicsReload:
            if (services_.reload_image) services_.reload_image();
            return 0;
        case Msg::FadeGet:
            return pack_task_id(id());
        case Msg::FadeSet: {
            const auto* c = static_cast<const FadeCommand*>(args.data.get());
            // ABWEICHUNG: ohne Auftragsblock nichts tun (Original liest über den Nullzeiger).
            if (!c) {
                log::warn("Blende: FadeSet ohne Auftrag verworfen");
                return 0;
            }
            fade_apply(state_, c->request, c->target, c->duration);
            return 0;
        }
        case Msg::FadeActive:
            return state_.request.mode;
        case Msg::FadeSoundSet:
            state_.sound_follows = static_cast<int32_t>(args.a);
            return 0;
        case Msg::FadeSoundGet:
            return state_.sound_follows;
        default:
            return 0;
    }
}

void register_fade_class(TaskKernel& k, FadeServices services) {
    k.register_class(
        kFadeClass, [services]() { return std::make_unique<FadeTask>(services); }, "Transition controller");
}

void fade_start(TaskKernel& k, TaskId fade, TaskId notify, int64_t x, int64_t y, float target, float duration) {
    auto c = std::make_shared<FadeCommand>();
    c->request.mode = 1;
    c->request.notify = notify;
    c->request.x = x;
    c->request.y = y;
    c->target = target;
    c->duration = duration;
    MsgArgs m;
    m.data = std::move(c);
    k.send(fade, Msg::FadeSet, m);
}

void fade_stop(TaskKernel& k, TaskId fade) {
    MsgArgs m;
    m.data = std::make_shared<const FadeCommand>();
    k.send(fade, Msg::FadeSet, m);
}

const FadeState* fade_state(const TaskKernel& k, TaskId fade) {
    const Task* t = k.get(fade);
    if (!t || t->task_class() != kFadeClass) return nullptr;
    const auto* f = dynamic_cast<const FadeTask*>(t);
    return f ? &f->state() : nullptr;
}

int64_t pack_task_id(TaskId id) {
    return static_cast<int64_t>((static_cast<uint64_t>(id.generation) << 32) | id.index);
}

TaskId unpack_task_id(int64_t packed) {
    const auto u = static_cast<uint64_t>(packed);
    return TaskId{static_cast<uint32_t>(u & 0xffffffffu), static_cast<uint32_t>(u >> 32)};
}

}  // namespace restta::game
