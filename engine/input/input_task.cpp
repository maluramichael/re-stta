// Eingabe-Task Klasse 2 (Beleg: fn_479580 0x479580, table_entry_02_479520 0x479520; Nvidia-Stand).
#include "input/input_task.h"

#include <memory>
#include <utility>

namespace restta::input {

InputTask::InputTask(InputTaskHooks hooks) : hooks_(std::move(hooks)) {}

int64_t InputTask::on_message(TaskKernel& /*k*/, Msg msg, const MsgArgs& /*args*/) {
    switch (msg) {
        case Msg::Create:
            // L_4795aa: 0x5b1c28 = self (hier find_input_task), 0xe13 an sich selbst (Bilder laden), Zeigerbild 0
            // (input_dispatch_14_479fe0(0)), Zeitgeber je Bild (timer_add_537610(self, 1, 0, 1), Tooltip-Verzögerung:
            // ui::MouseCursor), Empfänger beim Eingabedienst (input_listener_add_533730(1, 3, self): die Engine ruft
            // deliver), Wartezeit, Empfänger, Tooltip-Anker und -Text auf 0, dann swap_5b1cd0_47a520(1),
            // swap_5b1cd4_47a540(1), swap_5b1eb0_resort_47a560(2).
            reload_graphics();
            set_cursor_shape(0);
            receiver_ = nullptr;
            tooltip_.clear();
            has_tooltip_ = false;
            set_area_follows_display(true);
            set_enabled(true);
            set_cursor_layer(kCursorLayer);
            return 0;
        case Msg::Destroy:
            // L_479661: Tooltip-Liste 0x5b1e04, Empfänger beim Eingabedienst, Datenblock, Zeitgeber und Knoten
            // freigeben, 0x5b1c28 = 0. Der Kern gibt den Task danach frei; hier bleibt nur der Empfänger zu lösen.
            receiver_ = nullptr;
            tooltip_.clear();
            has_tooltip_ = false;
            return 0;
        case Msg::GraphicsReload:  // 0x479982: Bildschirmknoten, Zeigerbilder, Tooltip-Rahmen neu
            reload_graphics();
            return 0;
        default:
            // Nachricht 8 (Tooltip-Verzögerung, L_4797ca) läuft in ui::MouseCursor über input::HoverTimer.
            return 0;
    }
}

bool InputTask::deliver(const InputFrame& in, InputSampler& sampler, int display_w, int display_h) {
    // L_4796e1: ohne 0x5b1cd4 = 1 keine Wirkung, auch keine Weitergabe.
    if (!enabled_) return false;
    // L_479717 (Maus, Typ 1): Bereich nur, wenn 0x5b1cd0 = 1; Breite und Höhe der Anzeige über __ftol (abgeschnitten).
    // Die Merkwerte für die Tooltip-Verzögerung (0x5b1cd8 bis 0x5b1cec) und die Zeigeranimation
    // (timed_state_init_47a000, bei Tastatur timed_state_3_begin_47a120) führt ui::MouseCursor.
    if (area_follows_display_) sampler.set_cursor_area(Rect{0, 0, display_w, display_h});
    // L_479799: weiter an den Empfänger 0x5b1c4c, wenn einer gesetzt ist.
    if (!receiver_) return false;
    receiver_(in);
    return true;
}

InputReceiver InputTask::set_receiver(InputReceiver receiver) {
    InputReceiver old = std::move(receiver_);
    receiver_ = std::move(receiver);
    return old;
}

bool InputTask::set_enabled(bool on) {
    const bool old = enabled_;
    enabled_ = on;
    clear_tooltip();  // call_47a170_47a510(0)
    return old;
}

bool InputTask::set_area_follows_display(bool on) {
    const bool old = area_follows_display_;
    area_follows_display_ = on;
    clear_tooltip();  // call_47a170_47a510(0)
    return old;
}

int InputTask::set_cursor_shape(int shape) {
    if (static_cast<unsigned>(shape) >= static_cast<unsigned>(kCursorShapeCount)) return 0;
    const int old = cursor_shape_;
    cursor_shape_ = shape;
    if (hooks_.cursor_shape) hooks_.cursor_shape(shape);
    return old;
}

void InputTask::set_tooltip(std::string_view text) {
    if (text.empty()) {
        clear_tooltip();
        return;
    }
    // Das Original kopiert bis zur Endnull (repne scasb); ein Text mit eingebetteter 0 endet dort.
    const size_t nul = text.find('\0');
    if (nul != std::string_view::npos) text = text.substr(0, nul);
    if (text.size() > kTooltipMaxLength) text = text.substr(0, kTooltipMaxLength);
    tooltip_.assign(text);
    has_tooltip_ = true;
    if (hooks_.tooltip) hooks_.tooltip(tooltip_);
}

void InputTask::clear_tooltip() {
    // input_dispatch_17_47a170(0): Zweig L_47997a, 0x5b1dfc = 0 (der Puffer selbst bleibt).
    tooltip_.clear();
    has_tooltip_ = false;
    if (hooks_.tooltip) hooks_.tooltip(std::string_view{});
}

int InputTask::set_cursor_layer(int layer) {
    const int old = cursor_layer_;
    cursor_layer_ = layer;
    return old;
}

void InputTask::reload_graphics() {
    ++graphics_loads_;
    if (hooks_.reload_graphics) hooks_.reload_graphics();
}

void register_input_task_class(TaskKernel& kernel, InputTaskHooks hooks) {
    kernel.register_class(kInputTaskClass, [hooks]() { return std::make_unique<InputTask>(hooks); }, kInputTaskName);
}

InputTask* find_input_task(TaskKernel& kernel, TaskId id) {
    Task* t = kernel.get(id);
    if (!t || t->task_class() != kInputTaskClass) return nullptr;
    return dynamic_cast<InputTask*>(t);  // nullptr, wenn eine andere Fabrik Klasse 2 belegt (Attrappe)
}

}  // namespace restta::input
