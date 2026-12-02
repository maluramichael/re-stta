// Tests des Eingabe-Tasks Klasse 2 (fn_479580 0x479580; start-schleife.md 3.5.1, eingabe.md 3.4).
#include "test.h"

#include "core/tasks.h"
#include "game/flow.h"
#include "input/input_task.h"

#include <memory>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::input;
using restta::platform::Event;
using restta::platform::EventType;
using restta::platform::Key;

namespace {

constexpr double kTick = 1.0 / 30.0;
constexpr TaskClass kParentClass = 0x7e;

// Elter, der beendete Kinder mitschreibt.
class ParentTask : public Task {
public:
    explicit ParentTask(std::vector<int64_t>* ended) : ended_(ended) {}
    int64_t on_message(TaskKernel&, Msg msg, const MsgArgs& args) override {
        if (msg == Msg::ChildEnded) ended_->push_back(args.a);
        return 0;
    }

private:
    std::vector<int64_t>* ended_;
};

struct HookLog {
    int reloads = 0;
    std::vector<int> shapes;
    std::vector<std::string> tooltips;
    InputTaskHooks hooks() {
        InputTaskHooks h;
        h.reload_graphics = [this]() { ++reloads; };
        h.cursor_shape = [this](int s) { shapes.push_back(s); };
        h.tooltip = [this](std::string_view t) { tooltips.emplace_back(t); };
        return h;
    }
};

}  // namespace

TEST("input: Eingabe-Task Klassennummer gleich game::kInputTaskClass") {
    static_assert(kInputTaskClass == game::kInputTaskClass);
    CHECK_EQ(kInputTaskClass, game::kInputTaskClass);
    CHECK_EQ(kCursorShapeCount, 31);
}

TEST("input: Eingabe-Task register, spawn, finish ohne Rest") {
    TaskKernel k;
    HookLog log;
    register_input_task_class(k, log.hooks());
    CHECK(k.class_name(kInputTaskClass) == "Input task");

    const TaskId id = k.spawn(kInputTaskClass, {});
    REQUIRE(static_cast<bool>(id));
    CHECK_EQ(k.live_count(), size_t{1});
    InputTask* t = find_input_task(k, id);
    REQUIRE(t != nullptr);
    CHECK_EQ(t->task_class(), kInputTaskClass);
    // Anlage wie L_4795aa: Bilder geladen, Zeigerbild 0, Bereich folgt der Anzeige, Eingabe frei, Ebene 2.
    CHECK(t->enabled());
    CHECK(t->area_follows_display());
    CHECK_EQ(t->cursor_shape(), 0);
    CHECK_EQ(t->cursor_layer(), kCursorLayer);
    CHECK_EQ(t->graphics_loads(), 1);
    CHECK(!t->has_receiver());
    CHECK(!t->has_tooltip());
    CHECK_EQ(log.reloads, 1);
    REQUIRE(log.shapes.size() == 1);
    CHECK_EQ(log.shapes[0], 0);

    // Empfänger mit geteiltem Zustand: nach dem Ende hält niemand mehr einen Verweis.
    auto token = std::make_shared<int>(0);
    t->set_receiver([token](const InputFrame&) { ++*token; });
    CHECK_EQ(token.use_count(), 2L);

    k.finish(id, 0);
    CHECK_EQ(k.live_count(), size_t{1});  // erst beim flush
    k.flush();
    CHECK_EQ(k.live_count(), size_t{0});
    CHECK(find_input_task(k, id) == nullptr);
    CHECK(k.get(id) == nullptr);
    CHECK_EQ(token.use_count(), 1L);
}

TEST("input: Eingabe-Task unter der Wurzel meldet sein Ende") {
    TaskKernel k;
    std::vector<int64_t> ended;
    k.register_class(kParentClass, [&ended]() { return std::make_unique<ParentTask>(&ended); }, "Parent");
    register_input_task_class(k);
    const TaskId parent = k.spawn(kParentClass, {});
    const TaskId id = k.spawn(kInputTaskClass, parent);
    REQUIRE(static_cast<bool>(id));
    CHECK_EQ(k.live_count(), size_t{2});
    CHECK(find_input_task(k, parent) == nullptr);  // andere Klasse

    // Elter beenden: Destroy geht an das Kind, beide weg, kein Rest.
    k.destroy_now(parent, 0);
    k.flush();
    CHECK_EQ(k.live_count(), size_t{0});
    CHECK(find_input_task(k, id) == nullptr);

    // Kind allein beenden: Elter bekommt ChildEnded mit Klasse 2.
    const TaskId parent2 = k.spawn(kParentClass, {});
    const TaskId id2 = k.spawn(kInputTaskClass, parent2);
    k.finish(id2, 0);
    k.flush();
    REQUIRE(!ended.empty());
    CHECK_EQ(ended.back(), static_cast<int64_t>(kInputTaskClass));
    CHECK_EQ(k.live_count(), size_t{1});
    k.destroy_now(parent2, 0);
    k.flush();
    CHECK_EQ(k.live_count(), size_t{0});
}

TEST("input: Eingabe-Task verteilt den Takt an den Empfänger") {
    TaskKernel k;
    register_input_task_class(k);
    const TaskId id = k.spawn(kInputTaskClass, {});
    InputTask* t = find_input_task(k, id);
    REQUIRE(t != nullptr);

    InputSampler sampler;
    Event e;
    e.type = EventType::KeyDown;
    e.key = Key::Space;
    sampler.on_event(e);
    const InputFrame frame = sampler.end_tick(kTick);

    // Ohne Empfänger: nichts, aber der Bereich folgt der Anzeige (L_479717 vor L_479799).
    CHECK(!t->deliver(frame, sampler, 1024, 768));
    CHECK_EQ(sampler.cursor_area().w, 1024);
    CHECK_EQ(sampler.cursor_area().h, 768);

    int a = 0, b = 0;
    bool saw_space = false;
    InputReceiver old = t->set_receiver([&](const InputFrame& in) {
        ++a;
        saw_space = in.pressed(Key::Space);
    });
    CHECK(!old);
    CHECK(t->deliver(frame, sampler, 800, 600));
    CHECK_EQ(a, 1);
    CHECK(saw_space);
    CHECK_EQ(sampler.cursor_area().w, 800);

    // Tauschen liefert den bisherigen (Bildschirm merkt ihn und setzt ihn beim Schließen zurück).
    old = t->set_receiver([&](const InputFrame&) { ++b; });
    CHECK(t->deliver(frame, sampler, 800, 600));
    CHECK_EQ(b, 1);
    t->set_receiver(std::move(old));
    CHECK(t->deliver(frame, sampler, 800, 600));
    CHECK_EQ(a, 2);

    // Bereich folgt nicht: bleibt.
    CHECK(t->set_area_follows_display(false));
    CHECK(t->deliver(frame, sampler, 640, 480));
    CHECK_EQ(sampler.cursor_area().w, 800);
    CHECK(!t->set_area_follows_display(true));

    // Gesperrt (0x5b1cd4 = 0): weder Bereich noch Empfänger.
    CHECK(t->set_enabled(false));
    CHECK(!t->deliver(frame, sampler, 320, 200));
    CHECK_EQ(a, 3);
    CHECK_EQ(sampler.cursor_area().w, 800);
    CHECK(!t->set_enabled(true));
    CHECK(t->deliver(frame, sampler, 320, 200));
    CHECK_EQ(a, 4);
    CHECK_EQ(sampler.cursor_area().w, 320);
}

TEST("input: Eingabe-Task Zeigerbild, Tooltip, Grafik neu laden") {
    TaskKernel k;
    HookLog log;
    register_input_task_class(k, log.hooks());
    const TaskId id = k.spawn(kInputTaskClass, {});
    InputTask* t = find_input_task(k, id);
    REQUIRE(t != nullptr);
    log.shapes.clear();
    log.tooltips.clear();

    // 0x14: Rückgabe das bisherige; ab 0x1f (auch negativ, vorzeichenlos) nicht gesendet.
    CHECK_EQ(t->set_cursor_shape(5), 0);
    CHECK_EQ(t->set_cursor_shape(30), 5);
    CHECK_EQ(t->set_cursor_shape(31), 0);
    CHECK_EQ(t->set_cursor_shape(-1), 0);
    CHECK_EQ(t->cursor_shape(), 30);
    REQUIRE(log.shapes.size() == 2);
    CHECK_EQ(log.shapes[1], 30);

    // 0x17: Text kopiert, leer löscht; ABWEICHUNG: höchstens 255 Byte.
    t->set_tooltip("Tooltip");
    CHECK(t->has_tooltip());
    CHECK(t->tooltip() == "Tooltip");
    t->set_tooltip(std::string(300, 'x'));
    CHECK_EQ(t->tooltip().size(), kTooltipMaxLength);
    t->set_tooltip(std::string_view("ab\0cd", 5));
    CHECK(t->tooltip() == "ab");
    t->set_tooltip({});
    CHECK(!t->has_tooltip());
    // Die Schalter löschen den Tooltip (call_47a170_47a510(0)).
    t->set_tooltip("x");
    t->set_enabled(true);
    CHECK(!t->has_tooltip());
    t->set_tooltip("y");
    t->set_area_follows_display(true);
    CHECK(!t->has_tooltip());
    CHECK(!log.tooltips.empty());
    CHECK(log.tooltips.back().empty());

    // Ebene des Zeigers.
    CHECK_EQ(t->set_cursor_layer(4), kCursorLayer);
    CHECK_EQ(t->cursor_layer(), 4);

    // Rundruf 0xe13 über den Kern: Bilder neu.
    k.broadcast(id, Msg::GraphicsReload);
    CHECK_EQ(t->graphics_loads(), 2);
    CHECK_EQ(log.reloads, 2);
    k.send(id, Msg::GraphicsReload);
    CHECK_EQ(t->graphics_loads(), 3);
    // Andere Arten: keine Wirkung.
    MsgArgs args;
    args.a = 1;
    CHECK_EQ(k.send(id, Msg::FrameTimer, args), 0);
    CHECK_EQ(t->cursor_shape(), 30);

    k.finish(id, 0);
    k.flush();
    CHECK_EQ(k.live_count(), size_t{0});
}
