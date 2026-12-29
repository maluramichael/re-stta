// Attrappen der Front-End-Tests (test_frontend_flow*.cpp): TextRenderer, FrontEndHost und die erfundenen Level.
// Die Bildschirmverwaltung StackScreens und die erfundenen Dateien stehen in test_frontend_flow.cpp.
#pragma once

#include "core/files.h"
#include "game_data/locale.h"
#include "mission/level_table.h"
#include "mission/mission_result.h"
#include "ui/frontend/front_end.h"
#include "ui/frontend/image_source.h"
#include "ui/screen.h"
#include "ui/text.h"

#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace frontend_flow {

using namespace restta;

// Attrappe TextRenderer
struct DrawnText {
    std::string text;
    float x = 0, y = 0;
    ui::FontId font = ui::FontId::FrontEnd;
    ui::TextAlign align = ui::TextAlign::Left;
    ui::Argb colour = 0;
    bool shadow = false;
    bool block = false;
    ui::RectF box;  // nur bei draw_block
};

class FakeText final : public ui::TextRenderer {
public:
    mutable std::vector<DrawnText> drawn;
    int width(ui::FontId, std::string_view text) const override { return static_cast<int>(text.size()) * 6; }
    int line_height(ui::FontId f) const override { return f == ui::FontId::FrontEnd ? 12 : 10; }
    // Eine Zeile je '\n' (Zeilen zeigen in text, wie bei FontSet).
    std::vector<std::string_view> wrap(ui::FontId, std::string_view text, float) const override {
        std::vector<std::string_view> lines;
        size_t start = 0;
        for (size_t i = 0; i <= text.size(); ++i)
            if (i == text.size() || text[i] == '\n') {
                lines.push_back(text.substr(start, i - start));
                start = i + 1;
            }
        return lines;
    }
    // NOLINTNEXTLINE(readability-function-size): Signatur der Schnittstelle ui::TextRenderer
    float draw(ui::Canvas&, std::string_view text, float x, float y, const ui::TextStyle& s) const override {
        const DrawnText d{std::string(text), x, y, s.font, s.align, s.colour, s.shadow, false, {}};
        drawn.push_back(d);
        return static_cast<float>(text.size() * 6);
    }
    float draw_block(ui::Canvas&, std::string_view text, const ui::RectF& box, const ui::TextStyle& s) const override {
        const DrawnText d{std::string(text), box.x0, box.y0, s.font, s.align, s.colour, s.shadow, true, box};
        drawn.push_back(d);
        return 10;
    }
    const DrawnText* find(std::string_view text) const {
        for (const DrawnText& d : drawn)
            if (d.text == text) return &d;
        return nullptr;
    }
};

// Texturkennung der Attrappe ScreenHost: kTextureBase + UId
inline constexpr int kTextureBase = 1000;

// Attrappe FrontEndHost
inline constexpr std::array<mission::LevelEntry, 7> kFakeLevels = {{
    {5, "C1M1A", -1, 0, "", "training"},
    {6, "C1M1D", -1, 0, "", "training"},
    {7, "C1M1B", -1, 0, "", "training"},
    {8, "C1M1C", -1, 0, "", "training"},
    {9, "C1M2", -1, 0, "", "klendathu"},
    {10, "C1M3", -1, 0, "", "klendathu"},
    {29, "ENDGAME", -1, 2, "", "klendathu"},
}};
inline constexpr std::array<std::string_view, 4> kFakeTraining = {"C1M1A", "C1M1D", "C1M1B", "C1M1C"};

// Texturkennung der Attrappe für einzelne Bilder: kImageBase + Platz des Pfads in images.
inline constexpr ui::TextureId kImageBase = 5000;

// Attrappe ScreenHost (Stapel ohne Blende), in test_frontend_flow.cpp
class StackScreens;

// erfundene Interface.b2d (eigene Lagen)
std::string_view fake_interface();

class FakeHost final : public ui::frontend::FrontEndHost, public ui::frontend::ImageSource {
public:
    explicit FakeHost(std::string root) : fs(std::move(root)) {}

    ui::TextureId image(std::string_view game_path) override {
        size_t i = 0;
        while (i < images.size() && images[i] != game_path) ++i;
        if (i == images.size()) images.emplace_back(game_path);
        return kImageBase + static_cast<ui::TextureId>(i);
    }

    const files::FileSystem& files() const override { return fs; }
    const game_data::LocaleTable& locale() const override { return locale_table; }
    game_data::Language language() const override { return game_data::Language::English; }
    const ui::TextRenderer& text() const override { return text_renderer; }
    std::span<const mission::LevelEntry> levels() const override { return level_span; }
    std::span<const std::string_view> training_levels() const override { return kFakeTraining; }
    std::unique_ptr<ui::ScreenHost> make_screens() override;
    uint32_t add_input(InputFn fn) override {
        inputs[next] = std::move(fn);
        return next++;
    }
    uint32_t add_draw(DrawFn fn) override {
        draws[next] = std::move(fn);
        return next++;
    }
    void remove(uint32_t handle) override { removed += static_cast<int>(inputs.erase(handle) + draws.erase(handle)); }
    void settle_clock() override { ++settles; }
    void play_effect(int id) override { effects.push_back(id); }
    // Options page
    ui::frontend::OptionsValues options_values() const override { return options; }
    std::vector<ui::frontend::ScreenSize> screen_sizes() const override { return sizes; }
    void preview_volumes(const ui::ingame::MenuVolumes& v) override { previews.push_back(v); }
    void store_options(const ui::frontend::OptionsValues& v) override { stored.push_back(v); }
    void play_dialogue(int id) override { dialogue.push_back(id); }
    ui::frontend::OptionsValues options;
    std::vector<ui::frontend::ScreenSize> sizes;
    std::vector<ui::ingame::MenuVolumes> previews;
    std::vector<ui::frontend::OptionsValues> stored;
    std::vector<int> dialogue;
    void play_music(int track) override { music.push_back(track); }
    void stop_music() override { ++stops; }
    void mission_selected(std::string_view level, bool training) override {
        selected.push_back({std::string(level), training});
    }
    void load_effects(uint32_t mask) override { effect_groups.push_back({true, mask}); }
    void free_effects(uint32_t mask) override { effect_groups.push_back({false, mask}); }
    void set_tooltip(std::string_view text) override { tooltips.push_back(std::string(text)); }
    const game::PlatoonRules* platoon_rules() const override { return platoon; }
    const game::PlatoonRules* platoon = nullptr;  // of a test mod
    const game::Research* research() const override { return research_tree; }
    const game::Research* research_tree = nullptr;  // of a test mod
    const game::units::EquipmentRules* equipment_rules() const override { return equipment; }
    const game::units::EquipmentRules* equipment = nullptr;  // of a test mod
    // Schreibt nie in den Spielordner (RESTTA_DATA bleibt unberührt), zeichnet nur auf. Mit persist zusätzlich nach
    // platoons/ der ersten Wurzel (ein Temp-Ordner vor dem Spielordner, wie Entscheidung 13.14).
    bool write_platoon(std::string_view file_name, std::span<const uint8_t> bytes) override {
        written.push_back({std::string(file_name), std::vector<uint8_t>(bytes.begin(), bytes.end())});
        if (persist) {
            if (!fs.write_all("platoons/" + std::string(file_name), bytes)) return false;
            fs.clear_cache();
        }
        return true;
    }
    mods::MenuScripts* menu_scripts() override { return mods; }
    // Ergebnis des letzten Einsatzes (seit Welle 7, Engine-Seite w7-ablauf).
    const mission::MissionResult* last_mission_result() const override { return result ? &*result : nullptr; }

    files::FileSystem fs;
    game_data::LocaleTable locale_table;
    FakeText text_renderer;
    StackScreens* screens = nullptr;
    int made = 0;
    std::map<uint32_t, InputFn> inputs;
    std::map<uint32_t, DrawFn> draws;
    uint32_t next = 1;
    int removed = 0;
    int settles = 0;
    std::vector<int> effects;
    std::vector<int> music;
    int stops = 0;
    std::vector<std::pair<std::string, bool>> selected;
    std::vector<std::pair<bool, uint32_t>> effect_groups;  // (laden, Maske)
    std::vector<std::string> tooltips;
    std::vector<std::pair<std::string, std::vector<uint8_t>>> written;
    std::vector<std::string> images;  // je geladenes Bild ein Pfad (ImageSource)
    std::span<const mission::LevelEntry> level_span = kFakeLevels;
    std::optional<mission::MissionResult> result;
    bool persist = false;
    mods::MenuScripts* mods = nullptr;
};

}  // namespace frontend_flow
