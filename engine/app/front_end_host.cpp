// ui::frontend::FrontEndHost der Engine (app/front_end_host.h).
#include "app/front_end_host.h"

#include "core/log.h"

#include <algorithm>

namespace restta::app {

namespace {

// Schrift, solange die Integration keine einsteckt: misst 0, zeichnet nichts, bricht nicht um.
class NoText final : public ui::TextRenderer {
public:
    int width(ui::FontId, std::string_view) const override { return 0; }
    int line_height(ui::FontId) const override { return 0; }
    std::vector<std::string_view> wrap(ui::FontId, std::string_view text, float) const override {
        if (text.empty()) return {};
        return {text};
    }
    float draw(ui::Canvas&, std::string_view, float, float, const ui::TextStyle&) const override { return 0.0f; }
    float draw_block(ui::Canvas&, std::string_view, const ui::RectF&, const ui::TextStyle&) const override {
        return 0.0f;
    }
};

const NoText kNoText{};

}  // namespace

EngineFrontEndHost::EngineFrontEndHost(const files::FileSystem& files, const game_data::LocaleTable& locale)
    : files_(files), locale_(locale) {}

EngineFrontEndHost::~EngineFrontEndHost() = default;

const ui::TextRenderer& EngineFrontEndHost::text() const {
    if (links_.text)
        if (const ui::TextRenderer* t = links_.text()) return *t;
    return kNoText;
}

std::span<const mission::LevelEntry> EngineFrontEndHost::levels() const {
    return links_.levels ? links_.levels() : std::span<const mission::LevelEntry>();
}

std::span<const std::string_view> EngineFrontEndHost::training_levels() const {
    return links_.training_levels ? links_.training_levels() : std::span<const std::string_view>();
}

std::unique_ptr<ui::ScreenHost> EngineFrontEndHost::make_screens() {
    std::unique_ptr<ui::ScreenHost> s = links_.make_screens ? links_.make_screens() : nullptr;
    if (!s) log::error("Front End: keine Bildschirmverwaltung (ui::ScreenManager nicht eingesteckt)");
    return s;
}

uint32_t EngineFrontEndHost::add_input(InputFn fn) {
    const uint32_t h = next_handle_++;
    inputs_.push_back(Entry{h, true, std::move(fn), {}});
    return h;
}

uint32_t EngineFrontEndHost::add_draw(DrawFn fn) {
    const uint32_t h = next_handle_++;
    draws_.push_back(Entry{h, true, {}, std::move(fn)});
    return h;
}

void EngineFrontEndHost::remove(uint32_t handle) {
    for (std::vector<Entry>* list : {&inputs_, &draws_})
        for (Entry& e : *list)
            if (e.handle == handle) e.alive = false;
    if (depth_ == 0) compact();
}

void EngineFrontEndHost::compact() {
    const auto dead = [](const Entry& e) { return !e.alive; };
    inputs_.erase(std::remove_if(inputs_.begin(), inputs_.end(), dead), inputs_.end());
    draws_.erase(std::remove_if(draws_.begin(), draws_.end(), dead), draws_.end());
}

void EngineFrontEndHost::settle_clock() {
    if (links_.settle_clock) links_.settle_clock();
}

void EngineFrontEndHost::play_effect(int effect_id) {
    if (links_.play_effect) links_.play_effect(effect_id);
}

void EngineFrontEndHost::play_music(int track) {
    if (links_.play_music) links_.play_music(track);
}

void EngineFrontEndHost::stop_music() {
    if (links_.stop_music) links_.stop_music();
}

void EngineFrontEndHost::load_effects(uint32_t mask) {
    if (links_.load_effects) links_.load_effects(mask);
}

void EngineFrontEndHost::free_effects(uint32_t mask) {
    if (links_.free_effects) links_.free_effects(mask);
}

void EngineFrontEndHost::set_tooltip(std::string_view text) {
    if (links_.set_tooltip) links_.set_tooltip(text);
}

void EngineFrontEndHost::mission_selected(std::string_view level_name, bool training) {
    selection_ = Selection{std::string(level_name), training};
    log::info("Front End: Einsatz gewählt: %.*s%s", static_cast<int>(level_name.size()), level_name.data(),
              training ? " (Training)" : "");
}

void EngineFrontEndHost::deliver_input(const input::InputFrame& in, float tick_seconds) {
    ++depth_;
    // Je Eintrag eine Kopie des Empfängers: meldet er währenddessen einen neuen an, darf der Vektor wachsen.
    const size_t n = inputs_.size();
    for (size_t i = 0; i < n && i < inputs_.size(); ++i) {
        if (!inputs_[i].alive || !inputs_[i].input) continue;
        const InputFn fn = inputs_[i].input;
        fn(in, tick_seconds);
    }
    if (--depth_ == 0) compact();
}

void EngineFrontEndHost::draw_on(ui::Canvas& canvas) {
    ++depth_;
    const size_t n = draws_.size();
    for (size_t i = 0; i < n && i < draws_.size(); ++i) {
        if (!draws_[i].alive || !draws_[i].draw) continue;
        const DrawFn fn = draws_[i].draw;
        fn(canvas);
    }
    if (--depth_ == 0) compact();
}

bool EngineFrontEndHost::draw_surface() {
    ui::Canvas* canvas = links_.canvas ? links_.canvas() : nullptr;
    if (!canvas) return false;
    draw_on(*canvas);
    return true;
}

size_t EngineFrontEndHost::input_count() const {
    return static_cast<size_t>(std::count_if(inputs_.begin(), inputs_.end(), [](const Entry& e) { return e.alive; }));
}

size_t EngineFrontEndHost::draw_count() const {
    return static_cast<size_t>(std::count_if(draws_.begin(), draws_.end(), [](const Entry& e) { return e.alive; }));
}

}  // namespace restta::app
