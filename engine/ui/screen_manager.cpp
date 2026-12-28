// Bildschirmverwaltung (ui/screen_manager.h). Belege im Kopf des Headers und in ui/screen.h.
#include "ui/screen_manager.h"

#include "core/log.h"
#include "ui/frame_widget.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <utility>

namespace restta::ui {

namespace {

std::string doc_key(std::string_view path) {
    std::string k = files::normalize(path);
    for (char& c : k) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return k;
}

const input::InputFrame& no_input() {
    static const input::InputFrame none;
    return none;
}

// Zähler für Aufrufe, in denen Bildschirme Rückrufe bekommen; Zerstörtes wird erst am Ende freigegeben.
struct Busy {
    int& n;
    explicit Busy(int& counter) : n(counter) { ++n; }
    ~Busy() { --n; }
    Busy(const Busy&) = delete;
    Busy& operator=(const Busy&) = delete;
    Busy(Busy&&) = delete;
    Busy& operator=(Busy&&) = delete;
};

}  // namespace

ScreenManager::ScreenManager(const files::FileSystem& fs, TextureLookup textures, double fade_seconds)
    : fs_(fs), textures_(std::move(textures)), fade_seconds_(fade_seconds) {
    // Wie das Anlegen der Blende (fadeblank_message_403b00 Nachricht 1): Daten genullt, angehalten, Ton folgt
    // (input_dispatch_1018_1017_404250). Wert 0.0 heißt schwarz; die erste Einblende kommt also aus dem Schwarzen.
    game::fade_halt(fade_);
    fade_.sound_follows = 1;
}

ScreenManager::~ScreenManager() {
    if (on_destroy_) on_destroy_();
    kill_all();
    graveyard_.clear();
}

int ScreenManager::index_of(const Screen* s) const {
    if (!s) return -1;
    for (size_t i = 0; i < screens_.size(); ++i)
        if (screens_[i].screen.get() == s) return static_cast<int>(i);
    return -1;
}

Screen* ScreenManager::screen(size_t index) const {
    return index < screens_.size() ? screens_[index].screen.get() : nullptr;
}

Screen* ScreenManager::top() const {
    return screens_.empty() ? nullptr : screens_.back().screen.get();
}

bool ScreenManager::closing(const Screen& screen) const {
    if (index_of(&screen) < 0) return false;
    for (const Screen* s = &screen; s; s = s->parent()) {
        const int i = index_of(s);
        if (i >= 0 && screens_[static_cast<size_t>(i)].closing) return true;
    }
    return false;
}

void ScreenManager::fade_in() {
    game::fade_begin(fade_, kFadeInTarget, static_cast<float>(fade_seconds_), {TaskId{}, kFadeInMark, 0});
}

void ScreenManager::bury(std::unique_ptr<Screen> s) {
    if (!s) return;
    s->attach(nullptr, nullptr);
    graveyard_.push_back(std::move(s));
}

void ScreenManager::kill_all() {
    // Von oben nach unten, Kinder vor ihren Eltern; ohne on_close und ohne on_child_closed.
    while (!screens_.empty()) {
        std::unique_ptr<Screen> s = std::move(screens_.back().screen);
        screens_.pop_back();
        bury(std::move(s));
    }
}

void ScreenManager::collect_garbage() {
    if (busy_ == 0) graveyard_.clear();
}

void ScreenManager::clear() {
    kill_all();
    collect_garbage();
}

Screen& ScreenManager::set_root(std::unique_ptr<Screen> root) {
    if (!root) {
        log::error("Bildschirme: set_root ohne Bildschirm");
        std::abort();
    }
    // Vorher zerstören, ohne Meldung. Läuft gerade ein Rückruf (set_root aus einem Bildschirm heraus), wird erst am
    // Ende des äußeren Aufrufs freigegeben.
    kill_all();
    collect_garbage();
    const Busy busy(busy_);
    Screen& ref = *root;
    root->attach(this, nullptr);
    screens_.push_back(Entry{std::move(root)});
    ref.on_open();
    fade_in();
    return ref;
}

Screen& ScreenManager::open(Screen& parent, std::unique_ptr<Screen> child) {
    if (!child) {
        log::error("Bildschirme: open ohne Bildschirm");
        std::abort();
    }
    Screen* p = &parent;
    if (!alive(p)) {
        // Programmierfehler des Aufrufers (ScreenHost verlangt einen offenen Elter); weiterlaufen statt abstürzen.
        log::error("Bildschirme: Elter von Klasse 0x%x ist nicht offen, Bildschirm ohne Elter angelegt",
                   static_cast<unsigned>(child->kind()));
        p = nullptr;
    }
    const Busy busy(busy_);
    // Wie 0x52c400 bei Nachricht 1 (message_deliver_814_404300(1)): ein gefangener Zeiger des bisher obersten
    // Bildschirms wird mit Zwang freigegeben, sonst bliebe sein Knopf gedrückt, während er keine Eingabe mehr bekommt.
    if (Screen* old_top = top()) old_top->ui().release_focus(true);
    Screen& ref = *child;
    child->attach(this, p);
    screens_.push_back(Entry{std::move(child)});
    ref.on_open();
    // Einblende nach on_open wie am Ende von Nachricht 1 (0x404210(self, 0, 0, 1.0f, 0.4f)).
    fade_in();
    return ref;
}

void ScreenManager::close(Screen& screen, int64_t result) {
    const int i = index_of(&screen);
    if (i < 0) {
        log::warn("Bildschirme: close für einen Bildschirm, der nicht offen ist (Klasse 0x%x)",
                  static_cast<unsigned>(screen.kind()));
        return;
    }
    Entry& e = screens_[static_cast<size_t>(i)];
    // ABWEICHUNG: Ein zweiter Aufruf hat keine Wirkung. Im Original startet ein zweiter Klick während der Ausblende
    // 0x404210 neu und überschreibt y, das spätere Ergebnis gewinnt.
    if (e.closing) return;
    e.closing = true;
    e.result = result;
    e.order = ++close_order_;
    // Ausblende 0x404210(self, 1, kennung, 0.0f, 0.4f): vom aktuellen Wert auf 0.
    game::fade_begin(fade_, kFadeOutTarget, static_cast<float>(fade_seconds_), {TaskId{}, kFadeOutMark, result});
}

void ScreenManager::finish(Screen* s, Notify notify) {
    // Offene Kinder zuerst, das oberste zuerst, jedes mit seinem Teilbaum; sie melden sich nicht beim Elter, der ja
    // selbst schließt.
    // ABWEICHUNG: Im Task-Kern des Originals bekommt der sterbende Elter Nachricht 5 für jedes Kind (core/tasks.cpp,
    // TaskKernel::destroy) und sein Destroy vor den Kindern. Hier bekommen die Kinder on_close vor dem Elter und der
    // schließende Elter kein on_child_closed, damit er beim Schließen keine neuen Bildschirme öffnet.
    for (;;) {
        Screen* child = nullptr;
        for (size_t i = screens_.size(); i-- > 0;) {
            if (screens_[i].screen->parent() == s) {
                child = screens_[i].screen.get();
                break;
            }
        }
        if (!child) break;
        finish(child, Notify::No);
    }
    const int i = index_of(s);
    if (i < 0) return;  // on_close eines Kindes hat ihn schon entfernt (set_root)
    const int64_t result = screens_[static_cast<size_t>(i)].result;
    s->on_close();
    const int j = index_of(s);
    if (j < 0) return;
    Screen* parent = s->parent();
    const int kind = s->kind();
    std::unique_ptr<Screen> owned = std::move(screens_[static_cast<size_t>(j)].screen);
    screens_.erase(screens_.begin() + j);
    // Zerstören vor on_child_closed (Vertrag in ui/screen.h). Sofort ist sicher: finish läuft nur aus process_due am
    // Ende des Ticks, kein Rückruf dieses Bildschirms steht mehr auf dem Stapel.
    owned->attach(nullptr, nullptr);
    owned.reset();
    // Nachricht 5 an den Elter (0x538140), genau einmal, nur wenn er offen ist und nicht selbst schließt.
    if (notify == Notify::Yes && parent && alive(parent) && !closing(*parent)) parent->on_child_closed(kind, result);
}

void ScreenManager::process_due() {
    // In der Reihenfolge der close()-Aufrufe; während der Rückrufe kann sich die Liste ändern, darum jedes Mal neu
    // suchen.
    for (;;) {
        Screen* next = nullptr;
        uint64_t best = 0;
        for (const Entry& e : screens_) {
            if (e.due && (!next || e.order < best)) {
                next = e.screen.get();
                best = e.order;
            }
        }
        if (!next) break;
        finish(next, Notify::Yes);
    }
}

void ScreenManager::update(const input::InputFrame& in, double tick_seconds) {
    {
        const Busy busy(busy_);
        tick_all(in, tick_seconds);
    }
    collect_garbage();
}

void ScreenManager::tick_all(const input::InputFrame& in, double tick_seconds) {
    ++ticks_;

    // 1. Eingabe nur an den obersten Bildschirm.
    // ABWEICHUNG: Ein Bildschirm, der schließt (oder dessen Vorfahr schließt), bekommt keine Eingabe mehr. Im
    // Original nimmt er bis zum Ende der Ausblende Klicks an.
    Screen* input_target = top();
    if (input_target && closing(*input_target)) input_target = nullptr;
    if (input_target) input_target->ui().update(in);

    // 2. tick aller offenen Bildschirme von unten nach oben; was in diesem Tick dazukommt, tickt erst im nächsten.
    std::vector<Screen*> snapshot;
    snapshot.reserve(screens_.size());
    for (const Entry& e : screens_) snapshot.push_back(e.screen.get());
    for (Screen* s : snapshot) {
        if (s == nullptr || !alive(s)) continue;
        s->tick(s == input_target ? in : no_input(), tick_seconds);
    }

    // 3. Blende wie fadeblank_message_403b00 bei Art 8 (0x403c90).
    const game::FadeStep step = game::fade_step(fade_, static_cast<float>(tick_seconds));
    if (step == game::FadeStep::Moved) {
        if (volume_sink_) volume_sink_(game::fade_volume(fade_));
    } else {
        // Ziel erreicht (oder Blende steht): alle Bildschirme, die vor diesem Schritt schließen wollten, sind fällig.
        // ABWEICHUNG: Das Original wartet auf FadeDone mit x == 1 an genau diesen Bildschirm. Startet vorher eine
        // Einblende (open) oder ein anderes close die eine Blende neu, geht die Rückmeldung an den neuen Auftraggeber
        // und der Bildschirm bliebe für immer offen. Hier schließt jeder angeforderte Bildschirm, sobald die Blende
        // ihr (letztes) Ziel erreicht hat.
        for (Entry& e : screens_)
            if (e.closing) e.due = true;
    }

    // 4. Fällige Schließungen am Ende des Ticks (Warteschlange wie message_queue_add_norc_5381f0).
    process_due();
}

void ScreenManager::draw(Canvas& canvas) const {
    for (const Entry& e : screens_) e.screen->draw(canvas);
    // Blende als letzte Ebene (debug_overlay_draw_403e30): fadeblank.ppm vollflächig, Farbe (alpha << 24) | 0xffffff.
    if (!game::fade_draws(fade_)) return;
    if (!fade_texture_) fade_texture_ = textures_ ? textures_(game::kFadeImagePath) : kNoTexture;
    const Argb alpha = static_cast<Argb>(game::fade_overlay_alpha(fade_)) << 24;
    // ABWEICHUNG: Ohne fadeblank.ppm wird schwarz ohne Textur gezeichnet; mit 0xffffff ohne Textur wäre die Blende
    // weiß.
    const TextureId tex = *fade_texture_;
    canvas.quad(tex, fade_rect_, RectF{0, 0, 1, 1}, alpha | (tex != kNoTexture ? 0x00ffffffu : 0u));
}

const assets::B2dDocument* ScreenManager::document(std::string_view b2d_path) {
    const std::string key = doc_key(b2d_path);
    if (auto it = documents_.find(key); it != documents_.end()) return it->second.get();
    Diagnostics diag;
    Result<assets::B2dDocument> r = assets::load_b2d(fs_, b2d_path, &diag);
    for (const Diagnostic& d : diag)
        log::warn("[B2D] %s:%d %s %s", std::string(b2d_path).c_str(), d.line, d.code.c_str(), d.text.c_str());
    std::unique_ptr<assets::B2dDocument> doc;
    if (r) {
        doc = std::make_unique<assets::B2dDocument>(r.take());
    } else {
        log::error("[B2D] %s: %s", std::string(b2d_path).c_str(), r.error().c_str());
    }
    const assets::B2dDocument* p = doc.get();
    documents_.emplace(key, std::move(doc));
    return p;
}

TextureId ScreenManager::texture(const std::string& game_path) {
    if (auto it = texture_ids_.find(game_path); it != texture_ids_.end()) return it->second;
    const TextureId id = textures_ ? textures_(game_path) : kNoTexture;
    texture_ids_.emplace(game_path, id);
    return id;
}

void ScreenManager::forget_textures() {
    texture_ids_.clear();
    fade_texture_.reset();
}

FrameRefs ScreenManager::build_frame(Widget& parent, const FrameSpec& spec) {
    const assets::B2dDocument* doc = document(spec.b2d_path);
    if (!doc) {
        log::error("Bildschirme: Rahmen [%s] nicht gebaut, %s fehlt", std::string(spec.frame).c_str(),
                   std::string(spec.b2d_path).c_str());
        return {};
    }
    const TextureLookup lookup = [this](std::string_view path) { return texture(std::string(path)); };
    FrameRefs refs = build_frame_widget(parent, *doc, spec, lookup);
    if (!refs)
        log::error("Bildschirme: Rahmen [%s] fehlt in %s", std::string(spec.frame).c_str(),
                   std::string(spec.b2d_path).c_str());
    return refs;
}

}  // namespace restta::ui
