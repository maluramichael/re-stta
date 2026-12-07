// Widget-Baum der Oberfläche (widget.h).
#include "ui/widget.h"

#include <algorithm>

namespace restta::ui {

// ---------------------------------------------------------------- Widget

Widget::~Widget() {
    // Wer ohne UiRoot::destroy verschwindet (Abbau des ganzen Baums), hinterlässt keine Zeiger auf sich.
    if (root_) root_->forget_silently(*this);
}

void Widget::set_visible(bool visible) {
    visible_ = visible;
    if (!visible && root_) {
        // 0x830 (Knopf 0x406399): Bit 0 setzen, hält der Knoten den Fokus, mit Zwang abgeben (0x404300 mit 1), dann
        // 0x818 an sich selbst (Knopf zurück in den Normalzustand).
        if (root_->focus() == this) root_->release_focus(true);
        on_hidden(*root_);
    }
    // 0x830 bzw. 0x82f geht danach an alle Kinder (Schleifen 0x4063e7, 0x406452).
    for (size_t i = 0; i < children_.size(); ++i) children_[i]->set_visible(visible);
}

RectF Widget::screen_rect() const {
    RectF r = rect;
    for (const Widget* p = parent_; p; p = p->parent_) r = r.offset(p->rect.x0, p->rect.y0);
    return r;
}

void Widget::destroy_child(Widget& child) {
    if (child.parent_ != this) return;
    if (root_) {
        root_->destroy(child);
        return;
    }
    auto it = std::find_if(children_.begin(), children_.end(),
                           [&](const std::unique_ptr<Widget>& c) { return c.get() == &child; });
    if (it != children_.end()) children_.erase(it);
}

bool Widget::hit(float, float) const {
    return true;
}
void Widget::on_hover_enter(UiRoot&) {}
void Widget::on_hover_leave(UiRoot&) {}
bool Widget::on_pointer(UiRoot&, const PointerEvent&) {
    return false;
}
void Widget::on_focus_gained(UiRoot&) {}
bool Widget::on_focus_lost(UiRoot&, bool) {
    return true;
}
void Widget::on_hidden(UiRoot&) {}
void Widget::tick(UiRoot&, const input::InputFrame&) {}
void Widget::draw(Canvas&, const RectF&) const {}

void Widget::attach(std::unique_ptr<Widget> child) {
    if (!child) return;
    child->parent_ = this;
    child->set_root(root_);
    children_.push_back(std::move(child));
}

void Widget::set_root(UiRoot* root) {
    root_ = root;
    for (auto& c : children_) c->set_root(root);
}

bool Group::hit(float, float) const {
    return false;
}

// ---------------------------------------------------------------- UiRoot

UiRoot::UiRoot(const RectF& bounds) {
    base_.rect = bounds;
    base_.root_ = this;
}

UiRoot::~UiRoot() {
    // Beim Abbau keine Meldungen mehr an den Besitzer: der ist oft schon (teilweise) abgebaut.
    on_event = nullptr;
    destroy(base_);
    base_.root_ = nullptr;
}

void UiRoot::destroy(Widget& w) {
    if (w.root_ != this) return;
    if (&w == &base_) {
        // Alle obersten Widgets; die Gruppe selbst bleibt.
        std::vector<Widget*> all;
        for (auto& c : base_.children_) all.push_back(c.get());
        const bool was = updating_;
        updating_ = true;
        for (Widget* c : all) destroy(*c);
        updating_ = was;
        if (!updating_) {
            updating_ = true;
            flush_destroyed();
            updating_ = false;
        }
        return;
    }
    if (w.dying_) return;
    for (const Widget* p = w.parent_; p; p = p->parent_)
        if (p->dying_) return;  // ein Vorfahr geht schon mit
    w.dying_ = true;
    dying_.push_back(&w);
    if (!updating_) {
        // Auch außerhalb des Takts über die Liste: Rückrufe beim Abgeben des Fokus dürfen selbst zerstören, ohne
        // dass sich der Baum unter der laufenden Schleife ändert.
        updating_ = true;
        flush_destroyed();
        updating_ = false;
    }
}

void UiRoot::flush_destroyed() {
    while (!dying_.empty()) {
        std::vector<Widget*> list = std::move(dying_);
        dying_.clear();
        for (Widget* w : list) {
            forget_tree(*w);
            remove(*w);
        }
    }
}

void UiRoot::forget_tree(Widget& w) {
    // node_destroy_404b50 0x404b50: aktueller Knoten -> 0x814 mit Zwang; Hover-Knoten -> ohne Meldung vergessen;
    // dann die Kinder (list_first, bis die Liste leer ist).
    if (&w == focus_) release_focus(true);
    if (&w == hover_) hover_ = nullptr;
    for (size_t i = 0; i < w.children_.size(); ++i) forget_tree(*w.children_[i]);
}

void UiRoot::remove(Widget& w) {
    Widget* parent = w.parent_;
    if (!parent) return;
    auto& list = parent->children_;
    auto it = std::find_if(list.begin(), list.end(), [&](const std::unique_ptr<Widget>& c) { return c.get() == &w; });
    if (it == list.end()) return;
    std::unique_ptr<Widget> doomed = std::move(*it);
    list.erase(it);
    doomed.reset();
}

void UiRoot::forget_silently(const Widget& w) {
    if (focus_ == &w) focus_ = nullptr;
    if (hover_ == &w) hover_ = nullptr;
    dying_.erase(std::remove(dying_.begin(), dying_.end(), &w), dying_.end());
}

Widget* UiRoot::hit_test(float x, float y) const {
    return hit_in(base_, base_.rect, base_.rect.x0, base_.rect.y0, x, y);
}

Widget* UiRoot::hit_in(const Widget& w, const RectF& clip, float ox, float oy, float x, float y) const {
    // child_hit_test_4047b0 0x4047b0: Liste von hinten (zuletzt eingefügt = oben); unsichtbare (Bit 0) und inaktive
    // (ohne Bit 2) überspringen; Rechteck mit dem geerbten Clip schneiden, leerer Schnitt überspringt auch die Kinder;
    // erst die Kinder, dann der Knoten selbst; Punkt halboffen im beschnittenen Rechteck; mit Prüfrückruf (Bit 1)
    // entscheidet er. Erster Treffer gewinnt.
    // ORIGINAL: Kinder sind auf das Rechteck ihres Elters beschnitten, was außerhalb liegt, ist nicht zu treffen.
    for (size_t i = w.children_.size(); i-- > 0;) {
        const Widget& c = *w.children_[i];
        if (!c.visible_ || !c.enabled || c.dying_) continue;
        const RectF abs = c.rect.offset(ox, oy);
        RectF r;
        if (!intersect(clip, abs, &r)) continue;
        if (Widget* h = hit_in(c, r, abs.x0, abs.y0, x, y)) return h;
        if (!r.contains(x, y)) continue;
        if (c.hit(x - abs.x0, y - abs.y0)) return const_cast<Widget*>(&c);
    }
    return nullptr;
}

bool UiRoot::set_focus(Widget* w) {
    if (w == focus_) return true;
    if (!release_focus(false)) return false;
    if (!w) return true;
    focus_ = w;
    w->on_focus_gained(*this);
    return true;
}

bool UiRoot::release_focus(bool forced) {
    Widget* f = focus_;
    if (!f) return true;
    const bool agreed = f->on_focus_lost(*this, forced);
    if (agreed || forced) {
        if (focus_ == f) focus_ = nullptr;
        return true;
    }
    return false;
}

void UiRoot::notify(Widget& sender, UiEvent type, PointerKind pointer) {
    if (!on_event) return;
    WidgetEvent e;
    e.type = type;
    e.widget = &sender;
    e.pointer = pointer;
    on_event(e);
}

void UiRoot::dispatch(PointerKind kind, const input::InputFrame& in) {
    PointerEvent e;
    e.kind = kind;
    e.x = pointer_x_;
    e.y = pointer_y_;
    e.frame = &in;
    e.hit = hit_test(e.x, e.y);
    // hit_test_hover_4045d0 0x4045d0: nur bei Art 4 und Wechsel 0x817 an den alten, dann 0x816 an den neuen.
    if (kind == PointerKind::Move && e.hit != hover_) {
        Widget* old = hover_;
        if (old) old->on_hover_leave(*this);
        if (e.hit) e.hit->on_hover_enter(*this);
        hover_ = e.hit;
    }
    // hit_test_deliver_815_404470 0x404470: zuerst an den Fokus; Ergebnis true beendet die Zustellung.
    Widget* first = focus_;
    if (first && first->on_pointer(*this, e)) return;
    if (kind == PointerKind::Keys) return;  // Arten 1 bis 3 nur an den Fokus (0x404700)
    if (e.hit) {
        // ABWEICHUNG: Ist der Treffer selbst der Fokus, bekommt er das Ereignis im Original ein zweites Mal
        // (0x4045d0 fragt nicht, ob 0x404470 denselben Knoten beliefert hat). Hier nur einmal.
        if (e.hit != first) e.hit->on_pointer(*this, e);
        return;
    }
    // Drücken ins Leere: Fokus mit Zwang abgeben (0x4045d0, Art 6).
    if (kind == PointerKind::LeftDown) release_focus(true);
}

void UiRoot::update(const input::InputFrame& in) {
    updating_ = true;
    ++ticks_;
    pointer_x_ = static_cast<float>(in.mouse().x);
    pointer_y_ = static_cast<float>(in.mouse().y);
    // ABWEICHUNG: Art 4 auch dann, wenn der Cursor genau auf (0, 0) steht (0x47a000 übergeht sie dort, Vergleich mit
    // 0x55c324 = 0.0f); sonst bliebe der Hover in der Ecke stehen.
    dispatch(PointerKind::Move, in);
    const uint8_t pressed = in.mouse().pressed;
    const uint8_t released = in.mouse().released;
    // Reihenfolge wie 0x47a000: 6, 5, 8, 7 (gedrückt vor losgelassen, ein Tipper im Takt ergibt beide).
    if (pressed & platform::MouseLeft) dispatch(PointerKind::LeftDown, in);
    if (released & platform::MouseLeft) dispatch(PointerKind::LeftUp, in);
    if (pressed & platform::MouseRight) dispatch(PointerKind::RightDown, in);
    if (released & platform::MouseRight) dispatch(PointerKind::RightUp, in);
    // Tastatur nach der Maus: input_poll 0x533660 beliefert die Geräte in Listenreihenfolge, input_create_all 0x532d90
    // legt erst die Maus, dann die Tastatur an (docs/eingabe.md; Reihenfolge der Liste vermutet = Anlegereihenfolge).
    if (focus_) dispatch(PointerKind::Keys, in);
    // Nachricht 8 der Zeitgeber kommt im Original nach der Eingabe desselben Bilds (game_frame 0x402240: input_poll vor
    // timers_update, architektur.md 3).
    tick_tree(base_, in);
    flush_destroyed();
    updating_ = false;
}

void UiRoot::tick_tree(Widget& w, const input::InputFrame& in) {
    for (size_t i = 0; i < w.children_.size(); ++i) {
        Widget& c = *w.children_[i];
        if (c.dying_) continue;
        c.tick(*this, in);
        tick_tree(c, in);
    }
}

void UiRoot::draw(Canvas& canvas) const {
    draw_tree(base_, canvas, base_.rect.x0, base_.rect.y0);
}

void UiRoot::draw_tree(const Widget& w, Canvas& canvas, float ox, float oy) const {
    for (const auto& c : w.children_) {
        if (!c->visible_) continue;
        const RectF abs = c->rect.offset(ox, oy);
        c->draw(canvas, abs);
        draw_tree(*c, canvas, abs.x0, abs.y0);
    }
}

}  // namespace restta::ui
