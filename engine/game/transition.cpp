// Übergangsbildschirm, Protokoll (docs/engine/start-schleife.md 3.9). Beleg: entry_3b_message_52c400 (Create ab
// 0x52c4a6, Art 8 0x52c5f0, 0x1114 und 0x1016 ab 0x52c600, Texte und Schalter ab 0x52c683).
#include "game/transition.h"

#include "game/fade.h"

#include <memory>
#include <utility>

namespace restta::game {

namespace {

// strncpy(ziel, text, 0x100) des Originals.
// ABWEICHUNG: höchstens 255 Zeichen. Das Original schreibt bei 256 und mehr Zeichen kein Nullbyte, die Zeile liefe
// beim Lesen in das folgende Feld. Ohne Text (Nullzeiger im Original: Absturz) wird die Zeile leer.
std::string clip_text(const MsgArgs& args) {
    const auto* s = static_cast<const std::string*>(args.data.get());
    if (!s) return {};
    std::string r = s->substr(0, kTransitionTextSize - 1);
    // strncpy endet am ersten Nullbyte.
    const size_t nul = r.find('\0');
    if (nul != std::string::npos) r.resize(nul);
    return r;
}

MsgArgs text_args(std::string_view text, int64_t arg) {
    MsgArgs m;
    m.b = arg;
    m.data = std::make_shared<const std::string>(text);
    return m;
}

}  // namespace

TransitionTask::TransitionTask(TransitionServices services) : services_(std::move(services)) {}

// Zeitgeber nur bei Destroy abmelden (wie FadeTask): beim Abbau des Kerns kann FrameTimers schon weg sein.
TransitionTask::~TransitionTask() = default;

int64_t TransitionTask::on_message(TaskKernel& k, Msg msg, const MsgArgs& args) {
    switch (msg) {
        case Msg::Create:
            if (services_.timers) timer_ = services_.timers->add(id(), 1, TimerRepeat);
            state_.elapsed = 0.0f;
            state_.origin = args.a;
            state_.result = args.b;
            if (services_.close_sound_streams) services_.close_sound_streams();
            transition_set_text1(k, id(), "", -1);  // 0x1115 mit dem leeren Text 0x5b188c
            if (services_.fade) fade_start(k, services_.fade(), id(), 0, 0, 1.0f, kTransitionFadeSeconds);
            return 0;
        case Msg::Destroy:
            if (timer_ != 0 && services_.timers) services_.timers->remove(timer_);
            timer_ = 0;
            return 0;
        case Msg::FrameTimer:
            state_.elapsed += services_.tick_seconds ? services_.tick_seconds() : 1.0f / 30.0f;
            return 0;
        case Msg::FadeDone: {
            MsgArgs m;
            m.a = state_.origin;
            m.b = state_.result;
            if (args.a == 1) {
                // Ausgeblendet: Elter sofort benachrichtigen, dann über die Warteschlange beenden (0x5381f0(self, 2, 0,
                // 0)).
                k.send(parent(), Msg::TransitionNext, m);
                k.finish(id(), 0);
            } else if (parent()) {
                k.send(parent(), Msg::TransitionShown, m);
            }
            return 0;
        }
        case Msg::TransitionNext:
            if (services_.fade) fade_start(k, services_.fade(), id(), 1, 0, 0.0f, kTransitionFadeSeconds);
            return 0;
        case Msg::TransitionText1:
            state_.text1 = clip_text(args);
            state_.text_arg = args.b;
            return 0;
        case Msg::TransitionText2:
            state_.text2 = clip_text(args);
            state_.text_arg = args.b;
            return 0;
        case Msg::TransitionFlagA: {
            const int64_t old = state_.flag_a;
            state_.flag_a = args.a;
            return old;
        }
        case Msg::TransitionFlagB: {
            const int64_t old = state_.flag_b;
            state_.flag_b = args.a;
            return old;
        }
        case Msg::TransitionFlagBGet:
            return state_.flag_b;
        case Msg::TransitionStyle:
            state_.style = args.a;
            return 0;
        default:
            return 0;
    }
}

void register_transition_class(TaskKernel& k, TransitionServices services) {
    k.register_class(
        kTransitionClass, [services]() { return std::make_unique<TransitionTask>(services); }, "Transition screen");
}

void transition_set_text1(TaskKernel& k, TaskId t, std::string_view text, int64_t arg) {
    k.send(t, Msg::TransitionText1, text_args(text, arg));
}

void transition_set_text2(TaskKernel& k, TaskId t, std::string_view text, int64_t arg) {
    k.send(t, Msg::TransitionText2, text_args(text, arg));
}

int64_t transition_swap_flag_a(TaskKernel& k, TaskId t, int64_t value) {
    MsgArgs m;
    m.a = value;
    return k.send(t, Msg::TransitionFlagA, m);
}

int64_t transition_swap_flag_b(TaskKernel& k, TaskId t, int64_t value) {
    MsgArgs m;
    m.a = value;
    return k.send(t, Msg::TransitionFlagB, m);
}

void transition_set_style(TaskKernel& k, TaskId t, int64_t style) {
    MsgArgs m;
    m.a = style;
    k.send(t, Msg::TransitionStyle, m);
}

const TransitionState* transition_state(const TaskKernel& k, TaskId t) {
    const Task* task = k.get(t);
    if (!task || task->task_class() != kTransitionClass) return nullptr;
    const auto* tr = dynamic_cast<const TransitionTask*>(task);
    return tr ? &tr->state() : nullptr;
}

}  // namespace restta::game
