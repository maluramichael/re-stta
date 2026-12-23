// Widget-Baum der Oberfläche: Treffertest, Hover, Fokus, Zeigerereignisse je Takt (docs/engine/oberflaeche.md 3.3,
// 4.3 Skizze widget.h, Arbeitspaket U2; architektur.md 3 und 5).
//
// Vorbild ist der GUI-Knotenbaum des Originals (0x403b00 bis 0x407910): Knoten mit Rechteck, Flags und Kindern, ein
// globaler Fokus 0x5d2224 (zugleich Capture eines gedrückten Knopfs) und ein Hover-Knoten 0x5d222c. Statt Nachrichten
// mit Nummern gibt es virtuelle Methoden; die Nummern stehen am jeweiligen Aufruf.
//
// Zeit: Zustand ändert sich nur in UiRoot::update (ein Logiktakt, 30 Hz) aus dem InputFrame des Takts. Die
// Oberfläche bewegt sich in ganzen Takten ohne Zwischenbilder (architektur.md 3); draw ist konstant und darf je Bild
// beliebig oft laufen.
//
// Ereignisarten (geklärt am Nachbau, oberflaeche.md 7 Frage 5). timed_state_init_47a000 0x47a000 bildet sie aus dem
// Mausgerät (Typ 1) und schickt sie über hit_test_dispatch_404700 0x404700, timed_state_3_begin_47a120 0x47a120 aus
// dem Tastaturgerät (Typ 2); beide ruft der Zeigerverwalter fn_479580 0x479580 bei Nachricht 7 (je Bild und Gerät):
//   Art 4  Zeigerlage, jedes Bild (Hover; nur wenn der Cursor nicht genau auf (0, 0) steht, Vergleich mit 0.0f
//          bei 0x55c324)
//   Art 6  linke Taste gedrückt   (Gerätefeld +0x280 Bit 0)
//   Art 5  linke Taste losgelassen (+0x284 Bit 0)
//   Art 8  rechte Taste gedrückt  (+0x280 Bit 1)
//   Art 7  rechte Taste losgelassen (+0x284 Bit 1)
//   Art 3  Tastatur, jedes Bild, nur an den Fokus (Eingabefeld: text_field_keys_406ac0 0x406ac0)
// Reihenfolge je Bild 4, 6, 5, 8, 7 (Code 0x47a000). Die mittlere Taste erzeugt keine Art. Arten 1 und 2 kommen nicht
// vor: die sechs Aufrufe von 0x404700 stehen alle in 0x47a000 (5) und 0x47a120 (1). Verteiler 0x404700: Art 1 bis 3
// an hit_test_deliver_815_404470 (nur Fokus), 4 bis 8 an hit_test_hover_4045d0 (Hover, Fokus, Treffer).
#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

#include "input/input_frame.h"
#include "input/keyboard_layout.h"
#include "ui/canvas.h"

namespace restta::ui {

class UiRoot;
class Widget;

// Ereignisart des Treffertests; Werte wie im Original (Zustandsblock +0, timed_state_init_47a000 0x47a000).
enum class PointerKind : uint8_t {
    Keys = 3,       // Tastatur des Takts, nur an den Fokus
    Move = 4,       // Zeigerlage, jeder Takt: Hover-Wechsel, dann an Fokus und Treffer
    LeftUp = 5,     // linke Taste losgelassen
    LeftDown = 6,   // linke Taste gedrückt; ohne Treffer gibt der Fokus mit Zwang ab (0x4045d0)
    RightUp = 7,    // rechte Taste losgelassen
    RightDown = 8,  // rechte Taste gedrückt
};

// Zeigerereignis an ein Widget (Original Nachricht 0x815: an den Fokus, danach an den Treffer).
struct PointerEvent {
    PointerKind kind = PointerKind::Move;
    float x = 0, y = 0;                        // Spielcursor in logischen Pixeln
    Widget* hit = nullptr;                     // oberstes Widget unter dem Zeiger (Treffertest des Takts)
    const input::InputFrame* frame = nullptr;  // Eingabe des Takts (Tasten bei Keys)
};

// Meldungen an den Besitzer des Baums (Bildschirm). Im Original gehen sie an den Elter-Empfänger der Knopfinstanz
// (+0x14, gesetzt von table_instance_new_5379f0), also an den Bildschirm (oberflaeche.md 3.4).
enum class UiEvent : uint8_t {
    PressBegin,   // 0x81f: Knopf zeigt den gedrückten Zustand
    PressEnd,     // 0x820: gedrückter Zustand endet
    HoverBegin,   // 0x821: Knopf zeigt den Zustand "Zeiger darüber" (Auswahl in Listen)
    HoverEnd,     // 0x822
    Click,        // 0x823: Knopf ausgelöst
    Pointer,      // 0x82e: Zeigerereignis, das das Widget nicht selbst auswertet (Art in WidgetEvent::pointer)
    FocusGained,  // 0x831
    FocusLost,    // 0x832
    Submit,       // 0x8ab: Eingabefeld mit Enter bestätigt
    Cancel,       // 0x8ac: Eingabefeld mit Esc abgebrochen
};

struct WidgetEvent {
    UiEvent type = UiEvent::Click;
    Widget* widget = nullptr;                 // Absender
    PointerKind pointer = PointerKind::Move;  // nur bei UiEvent::Pointer
};

using WidgetEventFn = std::function<void(const WidgetEvent&)>;

// Knoten des Baums. Koordinaten relativ zur linken oberen Ecke des Elters, logische Pixel (Front End 640x480).
class Widget {
public:
    Widget() = default;
    explicit Widget(const RectF& rect, int id = -1) : id(id), rect(rect) {}
    virtual ~Widget();
    Widget(const Widget&) = delete;
    Widget& operator=(const Widget&) = delete;
    Widget(Widget&&) = delete;
    Widget& operator=(Widget&&) = delete;

    int id = -1;  // Kennung aus der Namenstabelle (+ Versatz), Original Knoten +0x10
    RectF rect;   // Original +0x30..+0x44 (Rechteck um die Mitte plus Mitte); hier linke obere Ecke und Größe
    // Bit 2 "aktiv" der Knotenflags +0x4c (obj_set_flag4_4056e0 0x4056e0). Ohne trifft der Zeiger das Widget nicht
    // (child_hit_test_4047b0 0x4047b0), ein Knopf wird mit dem Normalbild und Farbe mal 0.3 gezeichnet (0x40668c).
    bool enabled = true;

    // Bit 0 der Knotenflags (gesetzt von Nachricht 0x830, gelöscht von 0x82f): unsichtbar heißt nicht gezeichnet
    // (Knopf 0x40668c prüft Bit 0 zuerst) und kein Treffer (0x4047b0), für das Widget und alle Kinder.
    bool visible() const { return visible_; }
    // Verstecken wie 0x830 (Knopf 0x406399): hält das Widget den Fokus, gibt es ihn mit Zwang ab, dann on_hidden;
    // ebenso für alle Kinder. Zeigen wie 0x82f setzt nur das Bit (auch bei den Kindern).
    void set_visible(bool visible);

    Widget* parent() const { return parent_; }
    UiRoot* root() const { return root_; }
    const std::vector<std::unique_ptr<Widget>>& children() const { return children_; }
    // Rechteck in Koordinaten der Wurzel (Summe der Ursprünge aller Eltern).
    RectF screen_rect() const;

    // Hängt child als oberstes Kind an (hinten in der Liste; der Treffertest sucht von hinten, 0x4047b0).
    template <typename T>
    T& add(std::unique_ptr<T> child) {
        T& ref = *child;
        attach(std::move(child));
        return ref;
    }
    template <typename T, typename... Args>
    T& emplace(Args&&... args) {
        return add(std::make_unique<T>(std::forward<Args>(args)...));
    }
    // Zerstört ein Kind samt Unterbaum nach node_destroy_404b50 0x404b50 (Fokus mit Zwang abgeben, Hover vergessen).
    // Läuft gerade UiRoot::update, geschieht es am Ende des Takts (UiRoot::destroy).
    void destroy_child(Widget& child);

    // Prüfrückruf (Original Bit 1 der Knotenflags, Rückruf +0x5c): wird gefragt, wenn der Punkt im (beschnittenen)
    // Rechteck liegt. Koordinaten relativ zur linken oberen Ecke. Vorgabe: getroffen.
    virtual bool hit(float local_x, float local_y) const;
    // Hover-Wechsel (Nachrichten 0x816 bzw. 0x817), nur bei Art Move.
    virtual void on_hover_enter(UiRoot& root);
    virtual void on_hover_leave(UiRoot& root);
    // Zeigerereignis (0x815). true heißt behandelt: Beim Fokus endet damit die Zustellung, sonst bekommt sie noch der
    // Treffer (hit_test_hover_4045d0 0x4045d0).
    virtual bool on_pointer(UiRoot& root, const PointerEvent& e);
    // Fokus erhalten (0x813) bzw. abgeben (0x814). on_focus_lost mit false lehnt die Abgabe ab, das gilt nur ohne
    // Zwang (message_deliver_814_404300 0x404300).
    virtual void on_focus_gained(UiRoot& root);
    virtual bool on_focus_lost(UiRoot& root, bool forced);
    // Nach dem Verstecken (set_visible(false)).
    virtual void on_hidden(UiRoot& root);
    // Je Logiktakt nach den Zeigerereignissen (Original Nachricht 8 über einen Zeitgeber je Bild).
    virtual void tick(UiRoot& root, const input::InputFrame& in);
    // Zeichnen (Knopf: Nachricht 0x833). screen ist rect in Koordinaten der Wurzel. Konstant, ohne Zustand.
    virtual void draw(Canvas& canvas, const RectF& screen) const;

private:
    friend class UiRoot;
    void attach(std::unique_ptr<Widget> child);
    void set_root(UiRoot* root);

    Widget* parent_ = nullptr;
    UiRoot* root_ = nullptr;
    bool visible_ = true;
    bool dying_ = false;  // Zerstören aufgeschoben bis zum Ende des Takts
    std::vector<std::unique_ptr<Widget>> children_;
};

// Gruppe: wird selbst nie getroffen, nur ihre Kinder.
class Group : public Widget {
public:
    using Widget::Widget;
    bool hit(float local_x, float local_y) const override;
};

// Wurzel eines Baums (ein Bildschirm oder eine Ebene) mit Fokus, Hover und Ereigniszustellung.
class UiRoot {
public:
    // bounds: Fläche der Wurzel, zugleich das erste Clip-Rechteck des Treffertests (Original die Anzeigegröße,
    // hit_test_deliver_815_404470 übergibt (0, 0, Breite, Höhe)). Front End 640x480.
    explicit UiRoot(const RectF& bounds = RectF::xywh(0, 0, 640, 480));
    // Zerstört alle Widgets wie destroy, aber ohne Meldungen an den Besitzer (set_on_event).
    ~UiRoot();
    UiRoot(const UiRoot&) = delete;
    UiRoot& operator=(const UiRoot&) = delete;
    UiRoot(UiRoot&&) = delete;
    UiRoot& operator=(UiRoot&&) = delete;

    // Gruppe der obersten Widgets (rect = bounds).
    Group& widgets() { return base_; }
    const Group& widgets() const { return base_; }
    template <typename T>
    T& add(std::unique_ptr<T> child) {
        return base_.add(std::move(child));
    }
    template <typename T, typename... Args>
    T& emplace(Args&&... args) {
        return base_.emplace<T>(std::forward<Args>(args)...);
    }
    // Zerstört w samt Unterbaum (node_destroy_404b50 0x404b50): hält ein Widget des Unterbaums den Fokus, gibt es ihn
    // mit Zwang ab; Hover wird ohne Meldung vergessen. Während update erst am Ende des Takts; bis dahin trifft der
    // Zeiger den Unterbaum nicht mehr.
    void destroy(Widget& w);

    // Oberstes Widget unter (x, y) wie child_hit_test_4047b0 0x4047b0, oder nullptr.
    Widget* hit_test(float x, float y) const;

    // Ein Logiktakt: Zeigerlage (Art 4), linke Taste gedrückt (6) und losgelassen (5), rechte gedrückt (8) und
    // losgelassen (7), dann Tastatur an den Fokus (3), dann tick aller Widgets in Baumreihenfolge.
    void update(const input::InputFrame& in);
    // Zeichnet sichtbare Widgets in Baumreihenfolge (Elter vor den Kindern, erstes Kind zuerst).
    void draw(Canvas& canvas) const;

    Widget* focus() const { return focus_; }
    Widget* hover() const { return hover_; }
    // message_813_if_changed_404360 0x404360: ist w schon Fokus, nichts; sonst den alten Fokus ohne Zwang abgeben
    // (lehnt er ab, bleibt er und das Ergebnis ist false), dann w als Fokus und on_focus_gained. nullptr gibt nur ab.
    bool set_focus(Widget* w);
    // message_deliver_814_404300 0x404300: on_focus_lost an den Fokus; mit Zwang oder Zustimmung ist danach keiner
    // Fokus (true), sonst bleibt er (false). Ohne Fokus true.
    bool release_focus(bool forced);

    // Meldung an den Besitzer (Rückruf aus set_on_event).
    void notify(Widget& sender, UiEvent type, PointerKind pointer = PointerKind::Move);
    void set_on_event(WidgetEventFn fn) { on_event_ = std::move(fn); }

    // Tastaturlage für Eingabefelder (Zeichen aus den Positionscodes, input::TextEdit).
    input::Layout layout() const { return layout_; }
    void set_layout(input::Layout layout) { layout_ = layout; }

    const RectF& bounds() const { return base_.rect; }
    // Zahl der ausgeführten Takte (update); Zeitbasis der Klickverzögerung.
    uint32_t ticks() const { return ticks_; }
    // Zeigerlage des letzten Takts.
    float pointer_x() const { return pointer_x_; }
    float pointer_y() const { return pointer_y_; }

private:
    friend class Widget;
    void dispatch(PointerKind kind, const input::InputFrame& in);
    void forget_tree(Widget& w);
    static void remove(Widget& w);
    void flush_destroyed();
    void tick_tree(Widget& w, const input::InputFrame& in);
    void draw_tree(const Widget& w, Canvas& canvas, float ox, float oy) const;
    // Punkt in Koordinaten der Wurzel.
    struct Point {
        float x = 0, y = 0;
    };
    // origin: linke obere Ecke von w in Koordinaten der Wurzel.
    Widget* hit_in(const Widget& w, const RectF& clip, Point origin, Point at) const;
    void forget_silently(const Widget& w);

    Group base_;
    Widget* focus_ = nullptr;
    Widget* hover_ = nullptr;
    input::Layout layout_ = input::Layout::English;
    uint32_t ticks_ = 0;
    float pointer_x_ = 0, pointer_y_ = 0;
    bool updating_ = false;
    std::vector<Widget*> dying_;
    WidgetEventFn on_event_;
};

}  // namespace restta::ui
