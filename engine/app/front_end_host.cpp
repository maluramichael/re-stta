// ui::frontend::FrontEndHost der Engine (app/front_end_host.h).
#include "app/front_end_host.h"

#include "app/flow_host.h"
#include "core/log.h"
#include "platform/platform.h"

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

ui::TextureId EngineFrontEndHost::image(std::string_view game_path) {
    if (!links_.image || !files_.exists(game_path)) return ui::kNoTexture;
    return links_.image(game_path);
}

void EngineFrontEndHost::mission_selected(std::string_view level_name, bool training) {
    selection_ = Selection{std::string(level_name), training};
    log::info("Front End: Einsatz gewählt: %.*s%s", static_cast<int>(level_name.size()), level_name.data(),
              training ? " (Training)" : "");
    // 0x5bb1a4 der Wurzel (connect_training_flag): Training 1, sonst 0.
    if (links_.set_training) links_.set_training(training);
}

void EngineFrontEndHost::preselect_mission(std::string_view level_name, bool training, std::string_view origin) {
    selection_ = Selection{std::string(level_name), training};
    log::info("%.*s: Einsatz %.*s%s", static_cast<int>(origin.size()), origin.data(),
              static_cast<int>(level_name.size()), level_name.data(), training ? " (Training)" : "");
    if (links_.set_training) links_.set_training(training);
}

void connect_training_flag(EngineFrontEndHost& front_end, EngineFlowHost& flow) {
    front_end.links().set_training = [&flow](bool training) {
        if (flow.exchange_campaign_fresh_start(training) != training)
            log::info("Wurzel: Training (0x5bb1a4) %d", training ? 1 : 0);
    };
}

void EngineFrontEndHost::set_save_root(const SaveRoot& root) {
    save_root_ = root;
    saves_ = files::FileSystem(root.dir);
}

bool EngineFrontEndHost::write_platoon(std::string_view file_name, std::span<const uint8_t> bytes) {
    const std::string name(file_name);
    if (!save_root_) {
        log::error("Spielstand %s: kein Ort für eigene Stände", name.c_str());
        return false;
    }
    if (!valid_platoon_file_name(file_name) || bytes.empty()) {
        log::error("Spielstand %s: ungültiger Name oder leer (%zu Byte)", name.c_str(), bytes.size());
        return false;
    }
    // Pfad wie im Original "platoons/<Datei>" (0x58b8ec, 0x58cab0), unter der Wurzel nach 13.14.
    const std::string path = "platoons/" + name;
    const bool ok = saves_.write_all(path, bytes);
    if (ok && links_.files_changed) links_.files_changed();
    const std::string native = ok ? saves_.find(path).value_or(path) : save_root_->dir;
    log::info("Spielstand %s %s: %s (%s, %zu Byte)", path.c_str(), ok ? "geschrieben" : "nicht geschrieben",
              native.c_str(), save_place_name(save_root_->place), bytes.size());
    return ok;
}

// ---------------------------------------------------------------- Spielstände (13.14)

SaveRoot choose_save_root(const std::string& game_dir, const std::string& user_dir, const std::string& settings_dir,
                          const std::function<bool(const std::string&)>& writable) {
    if (!settings_dir.empty()) return SaveRoot{settings_dir, SavePlace::SettingsDir};
    if (writable && writable(game_dir)) return SaveRoot{game_dir, SavePlace::GameDir};
    if (!user_dir.empty()) return SaveRoot{user_dir, SavePlace::UserDir};
    return SaveRoot{game_dir, SavePlace::GameDir};
}

const char* save_place_name(SavePlace place) {
    switch (place) {
        case SavePlace::GameDir:
            return "Spielordner";
        case SavePlace::SettingsDir:
            return "neben --settings";
        case SavePlace::UserDir:
            return "Benutzerordner";
    }
    return "?";
}

int take_virtual_store_saves(const std::string& game_dir, const std::string& local_app_data,
                             const std::string& user_dir) {
    if (local_app_data.empty() || user_dir.empty() || game_dir.size() < 4 || game_dir[1] != ':') return 0;
    const files::FileSystem from(local_app_data + "/VirtualStore/" + game_dir.substr(3));
    files::FileSystem to(user_dir);
    if (to.is_dir("platoons")) return 0;
    const std::vector<std::string> names = from.list("platoons");
    if (names.empty() || !platform::make_dir(user_dir)) return 0;
    int copied = 0;
    for (const std::string& name : names) {
        const std::string path = "platoons/" + name;
        const auto bytes = from.read_all(path);
        if (bytes && to.write_all(path, *bytes)) ++copied;
    }
    return copied;
}

bool valid_platoon_file_name(std::string_view name) {
    if (name.empty() || name == "." || name == "..") return false;
    for (const char c : name)
        if (c == '/' || c == '\\' || c == ':' || c == '\0') return false;
    return name.find("..") == std::string_view::npos;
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
