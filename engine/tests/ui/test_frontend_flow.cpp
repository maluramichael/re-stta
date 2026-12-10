// Tests für das Front End (ui/frontend): Klickfolgen per erfundenem InputFrame gegen Attrappen von FrontEndHost,
// ScreenHost und TextRenderer. Ohne RESTTA_DATA liegt eine kleine erfundene Interface.b2d im Temp-Ordner (eigene
// Lagen, nur die Steuernamen der Exe-Tabelle); mit RESTTA_DATA bauen die Attrappen die Rahmen aus der echten
// Interface.b2d, und die Klickpunkte aus docs/eingabe.md laufen gegen die echten Rahmen.
#include "../test.h"

#include "assets/b2d.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "core/tasks.h"
#include "game/campaign.h"
#include "game/flow.h"
#include "game/units/platoon_presets.h"
#include "game/units/preset_table.h"
#include "game/units/soldier.h"
#include "game/units/type_catalog.h"
#include "game_data/locale.h"
#include "game_data/platoon_file.h"
#include "input/input_frame.h"
#include "mission/level_table.h"
#include "mission/mission_result.h"
#include "ui/button.h"
#include "ui/editbox.h"
#include "ui/frame_widget.h"
#include "ui/frontend/campaign.h"
#include "ui/frontend/campaign_parts.h"
#include "ui/frontend/front_end.h"
#include "ui/frontend/frontend_screen.h"
#include "ui/frontend/frontend_table.h"
#include "ui/frontend/main_menu.h"
#include "ui/frontend/training_select.h"
#include "ui/screen.h"
#include "ui/text.h"

#include <array>
#include <cstdio>
#include <map>
#include <memory>
#include <optional>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

using namespace restta;
using restta::platform::Event;
using restta::platform::EventType;
using restta::platform::Key;
namespace fe = restta::ui::frontend;

namespace {

// Macht das Register für die Dauer eines Tests zum aktiven (Befehle der Bildschirme melden sich dort an).
class ActiveRegistry {
public:
    explicit ActiveRegistry(debug::Registry& registry) { debug::set_active(&registry); }
    ~ActiveRegistry() { debug::set_active(nullptr); }
    ActiveRegistry(const ActiveRegistry&) = delete;
    ActiveRegistry& operator=(const ActiveRegistry&) = delete;
    ActiveRegistry(ActiveRegistry&&) = delete;
    ActiveRegistry& operator=(ActiveRegistry&&) = delete;
};

// erfundene Interface.b2d (eigene Lagen)
constexpr std::string_view kFakeInterface =
    "[F0]\n"
    "D=\"FederalNetwork\" 400 90\n"
    "B0=\"title\" -1 1 10 10 300 20 0 0 0 0 0 0\n"
    "[F1]\n"
    "D=\"SelectOption\" 400 80\n"
    "PB0=\"ContinueGame\" \"continue\" 0 10 10 40 40\n"
    "PB1=\"NewGame\" \"new_game\" 0 60 10 40 40\n"
    "PB2=\"LoadGame\" \"load_game\" 0 110 10 40 40\n"
    "PB3=\"GameOptions\" \"options_icon\" 0 160 10 40 40\n"
    "PB4=\"ExitGame\" \"quit\" 0 210 10 40 40\n"
    "PB5=\"Training\" \"training_icon\" 0 260 10 40 40\n"
    "[F2]\n"
    "D=\"StarshipTroopersBackground\" 640 480\n"
    "[F3]\n"
    "D=\"TrainingSelect\" 640 480\n"
    "B0=\"i1\" -1 1 50 100 80 80 0 0 0 0 0 0\n"
    "B1=\"l1\" -1 2 50 200 80 20 0 0 0 0 0 0\n"
    "B2=\"i2\" -1 3 200 100 80 80 0 0 0 0 0 0\n"
    "B3=\"l2\" -1 4 200 200 80 20 0 0 0 0 0 0\n"
    "B4=\"i3\" -1 5 350 100 80 80 0 0 0 0 0 0\n"
    "B5=\"l3\" -1 6 350 200 80 20 0 0 0 0 0 0\n"
    "B6=\"i4\" -1 7 500 100 80 80 0 0 0 0 0 0\n"
    "B7=\"l4\" -1 8 500 200 80 20 0 0 0 0 0 0\n"
    "B8=\"head\" -1 9 200 50 240 20 0 0 0 0 0 0\n"
    "PB0=\"TR_1\" \"team select\" 0 60 240 30 20\n"
    "PB1=\"TR_2\" \"team select\" 0 210 240 30 20\n"
    "PB2=\"TR_3\" \"team select\" 0 360 240 30 20\n"
    "PB3=\"TR_4\" \"team select\" 0 510 240 30 20\n"
    "PB4=\"TR_CANCEL\" \"back\" 0 580 420 40 40\n"
    "[F4]\n"
    "D=\"TrainingSelectIcons\" 512 128\n"
    "B0=\"a\" -1 1 0 0 128 128 0 0 0 0 0 0\n"
    "B1=\"b\" -1 2 128 0 128 128 0 0 0 0 0 0\n"
    "B2=\"c\" -1 3 256 0 128 128 0 0 0 0 0 0\n"
    "B3=\"d\" -1 4 384 0 128 128 0 0 0 0 0 0\n"
    "[F5]\n"
    "D=\"TerranSpacePanel\" 400 80\n"
    "B0=\"title\" -1 1 10 5 200 20 0 0 0 0 0 0\n"
    "PB0=\"c4\" \"SaveIcon\" 0 200 30 40 40\n"
    "PB1=\"c5\" \"ok_icon\" 0 250 30 40 40\n"
    "PB2=\"c6\" \"back\" 0 300 30 40 40\n"
    "[F6]\n"
    "D=\"CampaignGame\" 640 480\n"
    "[F7]\n"
    "D=\"PlatoonManagerControlPanel\" 260 120\n"
    "B0=\"title\" -1 1 10 5 200 20 0 0 0 0 0 0\n"
    "PB0=\"MissionBriefing\" \"mission_brief_icon\" 0 10 70 40 40\n"
    "PB1=\"UnitDescription\" \"platoon_setup_icon\" 0 60 70 40 40\n"
    "PB2=\"UnitEquip\" \"unit_setup_icon\" 0 110 70 40 40\n"
    "PB3=\"LaunchTeam\" \"ok_icon\" 0 160 70 40 40\n"
    "PB4=\"ExitCampaign\" \"back\" 0 210 70 40 40\n"
    "[F8]\n"
    "D=\"PlatoonManagerControlPanelDebrief\" 260 120\n"
    "PB0=\"ExitDebrief\" \"ok_icon\" 0 160 70 40 40\n"
    "[F9]\n"
    "D=\"StrikeTeam\" 366 179\n"
    "B0=\"count\" -1 2 75 32 47 8 0 0 0 0 0 0\n"
    "B1=\"auto\" -1 400 214 24 92 8 0 0 0 0 0 0\n"
    "B2=\"title\" -1 1000 60 15 135 9 0 0 0 0 0 0\n"
    "PB0=\"s1\" \"slot\" 0 60 49 32 32\n"
    "PB1=\"s2\" \"slot\" 0 105 49 32 32\n"
    "PB2=\"s19\" \"slot\" 0 309 49 32 32\n"
    "PB3=\"s20\" \"slot\" 0 309 88 32 32\n"
    "PB4=\"s21\" \"slot\" 0 309 128 32 32\n"
    "PB5=\"s19up\" \"small up\" 0 297 55 10 10\n"
    "PB6=\"s19down\" \"small dn\" 0 297 65 10 10\n"
    "PB7=\"AutoSelect\" \"team select\" 0 308 17 34 18\n"
    "PB8=\"STToggleIconDisplay\" \"UnitSwap\" 0 26 73 12 86\n"
    "[F10]\n"
    "D=\"MissionBrief\" 327 355\n"
    "B0=\"info\" -1 400 40 5 256 9 0 0 0 0 0 0\n"
    "B1=\"obj\" -1 1 21 42 230 37 0 0 0 0 0 0\n"
    "B2=\"brief\" -1 2 21 97 229 35 0 0 0 0 0 0\n"
    "B3=\"vert\" -1 1000 312 87 9 206 0 0 0 0 0 0\n"
    "PB0=\"BriefDown\" \"scrolldn\" 0 261 303 18 19\n"
    "PB1=\"BriefUp\" \"scrollup\" 0 261 284 18 18\n"
    "[F14]\n"
    "D=\"MissionMap\" 313 300\n"
    "B0=\"map\" -1 1 36 12 256 256 0 0 0 0 0 0\n"
    "B1=\"title\" -1 1000 177 277 124 9 0 0 0 0 0 0\n"
    "PB0=\"MissionMap\" \"map_icon\" 0 35 270 18 18\n"
    "PB1=\"Xenograph\" \"xenograph_icon\" 0 55 270 18 18\n"
    "[F15]\n"
    "D=\"Xenograph\" 313 301\n"
    "PB0=\"MissionMap\" \"map_icon\" 0 35 270 18 18\n"
    "PB1=\"Xenograph\" \"xenograph_icon\" 0 55 270 18 18\n"
    "[F11]\n"
    "D=\"NewPlatoon\" 640 480\n"
    "B0=\"name1\" -1 3 100 100 200 20 0 0 0 0 0 0\n"
    "B1=\"name2\" -1 4 100 150 200 20 0 0 0 0 0 0\n"
    "B2=\"insignia\" -1 1 400 20 64 64 0 0 0 0 0 0\n"
    "B3=\"face\" -1 2 100 20 64 64 0 0 0 0 0 0\n"
    "PB0=\"NP_OK\" \"ok_icon\" 0 500 400 40 40\n"
    "PB1=\"NP_Cancel\" \"back\" 0 560 400 40 40\n"
    "PB2=\"NP_NameLeft\" \"scrollup\" 0 170 20 18 18\n"
    "PB3=\"NP_NameRight\" \"scrolldn\" 0 170 60 18 18\n"
    "[F12]\n"
    "D=\"Options\" 640 480\n"
    "PB0=\"OP_OK\" \"ok_icon\" 0 500 400 40 40\n"
    "PB1=\"OP_CANCEL\" \"back\" 0 560 400 40 40\n"
    "[F13]\n"
    "D=\"LoadSaveCapaign\" 640 480\n"
    "PB0=\"LS_0\" \" \" 0 100 100 200 16\n"
    "PB1=\"LS_1\" \" \" 0 100 120 200 16\n"
    "PB2=\"LS_LOAD_OK\" \"ok_icon\" 0 500 400 40 40\n"
    "PB3=\"LS_LOAD_CANCEL\" \"back\" 0 560 400 40 40\n"
    "PB4=\"LS_SAVE_OK\" \"ok_icon\" 0 400 400 40 40\n"
    "PB5=\"LS_SAVE_CANCEL\" \"back\" 0 450 400 40 40\n"
    "[F16]\n"
    "D=\"MissionDebrief\" 327 355\n"
    "B0=\"info\" -1 400 40 5 256 8 0 0 0 0 0 0\n"
    "B1=\"obj\" -1 1 21 42 230 37 0 0 0 0 0 0\n"
    "B2=\"text\" -1 2 21 97 229 35 0 0 0 0 0 0\n"
    "B3=\"vert\" -1 1000 312 85 9 208 0 0 0 0 0 0\n"
    "PB0=\"DebriefDown\" \"scrolldn\" 0 261 301 18 19\n"
    "PB1=\"DebriefUp\" \"scrollup\" 0 261 283 18 18\n"
    "[F17]\n"
    "D=\"MissionResults\" 313 301\n"
    "B0=\"name\" -1 1 44 24 240 8 0 0 0 0 0 0\n"
    "B1=\"l30\" -1 30 132 42 78 8 0 0 0 0 0 0\n"
    "B2=\"v31\" -1 31 214 42 52 8 0 0 0 0 0 0\n"
    "B3=\"l40\" -1 40 129 99 78 8 0 0 0 0 0 0\n"
    "B4=\"v41\" -1 41 213 99 52 8 0 0 0 0 0 0\n"
    "B5=\"title\" -1 1000 177 277 125 9 0 0 0 0 0 0\n"
    "B6=\"face\" -1 20 44 110 64 64 0 0 0 0 0 0\n"
    "[F18]\n"
    "D=\"Upgrades\" 313 301\n"
    "B0=\"title\" -1 1000 177 277 125 9 0 0 0 0 0 0\n";

// Erfundene Karten: Bild 0 kleiner als der Platz (mittig), Marke 1 und zwei Marken 3; Symbole 1 und 3.
constexpr std::string_view kFakeTacMaps =
    "[T0]\n"
    "F=\".\\TacMaps\\tm.ppm\"\n"
    "UId=24\n"
    "[F0]\n"
    "D=\"tacmap_c1m1a\" 256 256\n"
    "B0=\"map\" 24 0 0 0 200 100 0 0 0.000000 0.000000 1.000000 1.000000\n"
    "B1=\"start\" -1 1 10 20 10 8 0 0 0 0 0 0\n"
    "B2=\"obj\" -1 3 50 60 11 9 0 0 0 0 0 0\n"
    "B3=\"obj2\" -1 3 70 80 10 10 0 0 0 0 0 0\n"
    "[F1]\n"
    "D=\"tacmap_icons\" 56 14\n"
    "B0=\"i1\" 24 1 0 0 14 14 0 0 0.000000 0.000000 0.250000 1.000000\n"
    "B1=\"i3\" 24 3 28 0 14 14 0 0 0.500000 0.000000 0.250000 1.000000\n";

// Erfundene Symbole: Rang 0 bis 8 (5x5), MiscIcons 1 bis 3, Typsymbole für die Typen, die das Training belegt.
constexpr std::string_view kFakeCommon =
    "[T0]\n"
    "F=\".\\icons.ppm\"\n"
    "UId=5\n"
    "[F0]\n"
    "D=\"RankIcons\" 45 5\n"
    "B0=\"r0\" 5 0 0 0 5 5 0 0 0 0 0.1 0.1\n"
    "B1=\"r1\" 5 1 5 0 5 5 0 0 0 0 0.1 0.1\n"
    "B2=\"r2\" 5 2 10 0 5 5 0 0 0 0 0.1 0.1\n"
    "B3=\"r3\" 5 3 15 0 5 5 0 0 0 0 0.1 0.1\n"
    "B4=\"r4\" 5 4 20 0 5 5 0 0 0 0 0.1 0.1\n"
    "B5=\"r5\" 5 5 25 0 5 5 0 0 0 0 0.1 0.1\n"
    "B6=\"r6\" 5 6 30 0 5 5 0 0 0 0 0.1 0.1\n"
    "B7=\"r7\" 5 7 35 0 5 5 0 0 0 0 0.1 0.1\n"
    "B8=\"r8\" 5 8 40 0 5 5 0 0 0 0 0.1 0.1\n"
    "[F1]\n"
    "D=\"MiscIcons\" 302 64\n"
    "B0=\"m1\" 5 1 0 0 32 32 0 0 0 0 0.1 0.1\n"
    "B1=\"m2\" 5 2 34 0 32 32 0 0 0 0 0.1 0.1\n"
    "B2=\"m3\" 5 3 68 0 32 32 0 0 0 0 0.1 0.1\n"
    "[F2]\n"
    "D=\"UnitTypeIcons\" 814 356\n"
    "B0=\"ST_UNIT_TYPE_TERRAN_CIVILIAN\" -1 103 0 0 32 32 0 0 0 0 0 0\n"
    "B1=\"ST_UNIT_TYPE_TERRAN_MI_0\" 5 115 34 0 32 32 0 0 0.2 0.2 0.1 0.1\n"
    "B2=\"ST_UNIT_TYPE_TERRAN_MI_0_FEM\" 5 116 68 0 32 32 0 0 0.3 0.2 0.1 0.1\n";

// Erfundener Missionstext für C1M1A: ein Ziel, fünf Zeilen Besprechung.
constexpr std::string_view kFakeMissionText =
    "[objectives]\n"
    "line0=Ziel A, Ziel B\n"
    "[briefing]\n"
    "line0=Zeile 1\n"
    "line1=Zeile 2\n"
    "line2=Zeile 3\n"
    "line3=Zeile 4\n"
    "line4=Zeile 5\n";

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

// Attrappe ScreenHost (Stapel ohne Blende)
constexpr int kTextureBase = 1000;  // Texturkennung der Attrappe: kTextureBase + UId

class StackScreens final : public ui::ScreenHost {
public:
    explicit StackScreens(const files::FileSystem& fs) : fs_(fs) {}

    ui::Screen& open(ui::Screen& parent, std::unique_ptr<ui::Screen> child) override {
        ui::Screen& ref = *child;
        child->attach(this, &parent);
        stack_.push_back(std::move(child));
        ref.on_open();
        return ref;
    }
    void close(ui::Screen& screen, int64_t result) override {
        for (const auto& p : pending_)
            if (p.first == &screen) return;
        pending_.push_back({&screen, result});
    }
    ui::FrameRefs build_frame(ui::Widget& parent, const ui::FrameSpec& spec) override {
        const assets::B2dDocument* doc = document(spec.b2d_path);
        if (!doc) return {};
        const assets::B2dFrame* f = doc->find_frame(spec.frame);
        if (!f) return {};
        ui::FrameRefs refs;
        // Boxen wie ui::build_frame_widget umgekehrt zur Datei; Textur = kTextureBase + UId, wenn es die Textur gibt.
        std::vector<ui::FrameBox> boxes;
        for (const auto& bitmap : std::ranges::reverse_view(f->bitmaps)) {
            ui::FrameBox box;
            box.id = bitmap.id;
            box.rect = ui::RectF::xywh(static_cast<float>(bitmap.x), static_cast<float>(bitmap.y),
                                       static_cast<float>(bitmap.w), static_cast<float>(bitmap.h));
            if (doc->find_texture(bitmap.texture_uid))
                box.texture = static_cast<ui::TextureId>(kTextureBase + bitmap.texture_uid);
            box.uv = ui::RectF{bitmap.u, bitmap.v, bitmap.u + bitmap.du, bitmap.v + bitmap.dv};
            boxes.push_back(box);
        }
        auto& g = parent.emplace<ui::FrameWidget>(
            ui::RectF::xywh(spec.x, spec.y, static_cast<float>(f->width), static_cast<float>(f->height)),
            std::move(boxes), static_cast<float>(f->width), static_cast<float>(f->height));
        g.frame_name = std::string(spec.frame);
        refs.root = &g;
        refs.width = static_cast<float>(f->width);
        refs.height = static_cast<float>(f->height);
        if (spec.buttons) {
            for (const assets::B2dButton& pb : f->buttons) {
                int id = -1;
                for (const ui::NameId& n : spec.names)
                    if (files::iequals(n.name, pb.control)) {
                        id = n.id + spec.id_offset;
                        break;
                    }
                auto& btn = g.emplace<ui::Button>(ui::RectF::xywh(static_cast<float>(pb.x), static_cast<float>(pb.y),
                                                                  static_cast<float>(pb.w), static_cast<float>(pb.h)),
                                                  id);
                refs.buttons.push_back(&btn);
            }
        }
        ++frames_built;
        built.push_back(std::string(spec.frame));
        return refs;
    }
    uint32_t ticks() const override { return ticks_; }
    ui::Screen& set_root(std::unique_ptr<ui::Screen> root) override {
        stack_.clear();
        root->attach(this, nullptr);
        stack_.push_back(std::move(root));
        stack_.front()->on_open();
        return *stack_.front();
    }
    void update(const input::InputFrame& in, float tick_seconds) override {
        ++ticks_;
        if (ui::Screen* t = top()) t->ui().update(in);
        const input::InputFrame idle;
        const size_t n = stack_.size();
        for (size_t i = 0; i < n && i < stack_.size(); ++i) stack_[i]->tick(i + 1 == n ? in : idle, tick_seconds);
        while (!pending_.empty()) {
            const auto [screen, result] = pending_.front();
            pending_.erase(pending_.begin());
            close_now(screen, result);
        }
    }
    void draw(ui::Canvas& canvas) const override {
        for (const auto& s : stack_) s->draw(canvas);
    }
    ui::Screen* top() const override { return stack_.empty() ? nullptr : stack_.back().get(); }
    bool empty() const override { return stack_.empty(); }
    const game::FadeState& fade() const override { return fade_; }

    int frames_built = 0;
    std::vector<std::string> built;  // Rahmennamen in Bau-Reihenfolge
    std::vector<int> closed_kinds;

private:
    const assets::B2dDocument* document(std::string_view path) {
        const std::string key = files::normalize(path);
        auto it = docs_.find(key);
        if (it == docs_.end()) {
            auto r = assets::load_b2d(fs_, path);
            it = docs_.emplace(key, r ? std::optional<assets::B2dDocument>(r.take()) : std::nullopt).first;
        }
        return it->second ? &*it->second : nullptr;
    }
    void close_now(ui::Screen* screen, int64_t result) {
        size_t i = 0;
        while (i < stack_.size() && stack_[i].get() != screen) ++i;
        if (i == stack_.size()) return;
        while (stack_.size() > i + 1) {  // offene Kinder schließen mit
            stack_.back()->on_close();
            stack_.pop_back();
        }
        screen->on_close();
        ui::Screen* parent = screen->parent();
        const int kind = screen->kind();
        std::unique_ptr<ui::Screen> dead = std::move(stack_[i]);
        stack_.erase(stack_.begin() + static_cast<std::ptrdiff_t>(i));
        dead.reset();
        closed_kinds.push_back(kind);
        if (parent) parent->on_child_closed(kind, result);
    }

    const files::FileSystem& fs_;
    std::vector<std::unique_ptr<ui::Screen>> stack_;
    std::vector<std::pair<ui::Screen*, int64_t>> pending_;
    std::map<std::string, std::optional<assets::B2dDocument>> docs_;
    game::FadeState fade_;
    uint32_t ticks_ = 0;
};

// Attrappe FrontEndHost
constexpr std::array<mission::LevelEntry, 7> kFakeLevels = {{
    {5, "C1M1A", -1, 0, "", "training"},
    {6, "C1M1D", -1, 0, "", "training"},
    {7, "C1M1B", -1, 0, "", "training"},
    {8, "C1M1C", -1, 0, "", "training"},
    {9, "C1M2", -1, 0, "", "klendathu"},
    {10, "C1M3", -1, 0, "", "klendathu"},
    {29, "ENDGAME", -1, 2, "", "klendathu"},
}};
constexpr std::array<std::string_view, 4> kFakeTraining = {"C1M1A", "C1M1D", "C1M1B", "C1M1C"};

// Texturkennung der Attrappe für einzelne Bilder: kImageBase + Platz des Pfads in images.
constexpr ui::TextureId kImageBase = 5000;

class FakeHost final : public fe::FrontEndHost, public fe::ImageSource {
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
    std::unique_ptr<ui::ScreenHost> make_screens() override {
        auto s = std::make_unique<StackScreens>(fs);
        screens = s.get();
        ++made;
        return s;
    }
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
    void play_music(int track) override { music.push_back(track); }
    void stop_music() override { ++stops; }
    void mission_selected(std::string_view level, bool training) override {
        selected.push_back({std::string(level), training});
    }
    void load_effects(uint32_t mask) override { effect_groups.push_back({true, mask}); }
    void free_effects(uint32_t mask) override { effect_groups.push_back({false, mask}); }
    void set_tooltip(std::string_view text) override { tooltips.push_back(std::string(text)); }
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
};

// Elter des Front Ends, zeichnet ChildEnded auf.
struct Ended {
    int64_t cls = -1;
    int64_t result = -1;
};
class ProbeTask final : public Task {
public:
    explicit ProbeTask(std::vector<Ended>& log) : log_(log) {}
    int64_t on_message(TaskKernel&, Msg msg, const MsgArgs& args) override {
        if (msg == Msg::ChildEnded) log_.push_back({args.a, args.b});
        return 0;
    }

private:
    std::vector<Ended>& log_;
};
constexpr TaskClass kProbeClass = 0x7e;

// Zusammenbau: Kern, Wurzel-Attrappe, Front End, Eingabe je Takt.
struct Rig {
    // save_dir: eigene Wurzel vor root, in die write_platoon schreibt (Laden und Speichern, Nachbesprechung).
    Rig(std::string root, bool with_data, const std::string& save_dir) : Rig(save_dir, with_data) {
        host.fs.add_root(std::move(root));
        host.persist = true;
        if (data) load_locale();
    }
    explicit Rig(std::string root, bool with_data) : host(std::move(root)), data(with_data) {
        if (data) {
            load_locale();
        } else {
            host.locale_table.set_line(fe::kLineWelcome, "Willkommen");
            host.locale_table.set_line(fe::kLineWelcomeBack, "Hallo %s");
            host.locale_table.set_line(fe::kLineTrainingTitle, "Kopf");
        }
        kernel.register_class(kProbeClass, [this]() { return std::make_unique<ProbeTask>(ended); }, "Probe");
        fe::register_front_end_class(kernel, host);
        probe = kernel.spawn(kProbeClass, TaskId{});
    }

    // Wie die Engine: LocaleData der Sprache, dann die Ergänzung stta-re-locale.txt (Zeilen ab 1002, darunter
    // 0x406, 0x407, 0x433 des Front Ends).
    void load_locale() {
        auto loc = game_data::load_locale(host.fs, game_data::Language::English);
        if (loc) host.locale_table = loc.take();
        if (auto overlay = host.fs.read_text(game_data::kLocaleOverlayFile)) host.locale_table.apply_overlay(*overlay);
    }

    TaskId start(int64_t mode) {
        MsgArgs a;
        a.a = mode;
        front = kernel.spawn(game::kFrontEndClass, probe, a);
        kernel.flush();
        return front;
    }

    void tick() {
        const input::InputFrame f = sampler.end_tick(1.0 / 30.0);
        auto inputs = host.inputs;  // Kopie: Einhänger können sich beim Flush abmelden
        for (auto& [h, fn] : inputs) fn(f, 1.0f / 30.0f);
        kernel.flush();
    }
    void move(int x, int y) {
        mx = x;
        my = y;
        Event e;
        e.type = EventType::MouseMove;
        e.x = x;
        e.y = y;
        sampler.on_event(e);
    }
    void button(bool down) {
        Event e;
        e.type = down ? EventType::MouseDown : EventType::MouseUp;
        e.x = mx;
        e.y = my;
        e.button = platform::MouseLeft;
        sampler.on_event(e);
    }
    // Linksklick an (x, y): ein Takt Drücken, ein Takt Loslassen, ein Takt Ruhe (Schließen am Ende des Takts).
    void click_at(int x, int y) {
        move(x, y);
        button(true);
        tick();
        button(false);
        tick();
        tick();
    }
    void key(Key k) {
        Event e;
        e.type = EventType::KeyDown;
        e.key = k;
        sampler.on_event(e);
        tick();
        e.type = EventType::KeyUp;
        sampler.on_event(e);
        tick();
    }

    ui::Screen* top() const { return host.screens ? host.screens->top() : nullptr; }
    int top_kind() const { return top() ? top()->kind() : -1; }

    static ui::Widget* find(const ui::Widget& w, int id) {
        for (const auto& c : w.children()) {
            if (c->id == id && c->visible()) return c.get();
            if (ui::Widget* r = find(*c, id)) return r;
        }
        return nullptr;
    }
    ui::Widget* widget(int id) const {
        ui::Screen* t = top();
        return t ? find(t->ui().widgets(), id) : nullptr;
    }
    // Klick in die Mitte des Widgets mit der Kennung im obersten Bildschirm.
    bool click(int id) {
        ui::Widget* w = widget(id);
        if (!w) return false;
        const ui::RectF r = w->screen_rect();
        click_at(static_cast<int>((r.x0 + r.x1) / 2), static_cast<int>((r.y0 + r.y1) / 2));
        return true;
    }
    bool enabled(int id) const {
        ui::Widget* w = widget(id);
        return w && w->enabled;
    }
    // Alle Zeichen-Einhänger auf einen frischen Canvas; die Texte der Attrappe gelten dann für dieses Bild.
    ui::RecordingCanvas draw() {
        host.text_renderer.drawn.clear();
        ui::RecordingCanvas c;
        for (auto& [h, fn] : host.draws) fn(c);
        return c;
    }

    FakeHost host;
    bool data;
    std::vector<Ended> ended;
    TaskKernel kernel;
    input::InputSampler sampler;
    TaskId probe;
    TaskId front;
    int mx = 0, my = 0;
};

// Spielordner: RESTTA_DATA oder ein Temp-Ordner mit der erfundenen Interface.b2d.
std::string game_root(const char* name, bool* with_data) {
    std::string dir = test::data_dir();
    if (!dir.empty()) {
        const files::FileSystem probe(dir);
        if (probe.exists(fe::kInterfaceB2d)) {
            *with_data = true;
            return dir;
        }
    }
    *with_data = false;
    const std::string tmp = test::temp_dir(name);
    files::FileSystem fs(tmp);
    fs.write_text(fe::kInterfaceB2d, kFakeInterface);
    fs.write_text(fe::kTacMapsB2d, kFakeTacMaps);
    fs.write_text(fe::kCommonB2d, kFakeCommon);
    fs.write_text("missions/C1M1A/missiontext.eng", kFakeMissionText);
    return tmp;
}

// Nach dem Ende: Task weg, beide Einhänger abgemeldet, genau ein ChildEnded an den Elter.
void check_ended(const Rig& r, int64_t result) {
    CHECK(r.kernel.get(r.front) == nullptr);
    CHECK(r.host.inputs.empty());
    CHECK(r.host.draws.empty());
    CHECK_EQ(r.host.removed, 2);
    REQUIRE(r.ended.size() == 1);
    CHECK_EQ(r.ended[0].cls, static_cast<int64_t>(game::kFrontEndClass));
    CHECK_EQ(r.ended[0].result, result);
}

// Eingabefeld füllen: mit Lage anklicken und tippen (Taste je Takt), der Text muss dann genau typed sein; ohne Lage
// (Bild fehlt in der Datei) direkt setzen.
void fill(Rig& r, ui::EditBox* box, std::initializer_list<Key> keys, std::string_view typed) {
    REQUIRE(box != nullptr);
    if (box->rect.empty()) {
        box->set_text(typed);
        return;
    }
    const ui::RectF s = box->screen_rect();
    r.click_at(static_cast<int>((s.x0 + s.x1) / 2), static_cast<int>((s.y0 + s.y1) / 2));
    for (const Key k : keys) r.key(k);
    CHECK_EQ(box->text(), std::string(typed));
}

std::string expected_level(std::string_view level) {
    const mission::LevelEntry* e = mission::level_by_name(kFakeLevels, level);
    return e ? std::string(e->name) : std::string(level);
}

// Zug als inplay.plt in einen Temp-Spielordner schreiben (nur ohne RESTTA_DATA; der Spielordner bleibt unberührt).
bool write_inplay(const std::string& root, std::string_view level) {
    game_data::PlatoonFile p;
    p.save_name = "Test";
    p.lieutenant = "Rico";
    p.platoon_name = "Alpha";
    p.current_level = std::string(level);
    const std::vector<uint8_t> bytes = game_data::write_platoon(p, "Mon Jan 01 00:00:00 2001");
    files::FileSystem fs(root);
    return fs.write_all(game_data::platoon_path(game_data::kSlotInPlay), bytes);
}

}  // namespace

TEST("ui: frontend Hauptmenü rechts unten, Musik 6, Weiterspielen nur mit inplay.plt") {
    bool data = false;
    const std::string root = game_root("frontend_menu", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.top_kind() == fe::MainMenuScreen::kKind);
    CHECK_EQ(r.host.inputs.size(), size_t{1});
    CHECK_EQ(r.host.draws.size(), size_t{1});
    CHECK_EQ(r.host.settles, 1);
    REQUIRE(!r.host.music.empty());
    CHECK_EQ(r.host.music.back(), fe::kMusicMainMenu);
    auto* menu = static_cast<fe::MainMenuScreen*>(r.top());
    const ui::FrameRefs& b = menu->buttons();
    REQUIRE(static_cast<bool>(b));
    CHECK_EQ(b.root->rect.x0, 640.0f - b.width);
    CHECK_EQ(b.root->rect.y0, 480.0f - b.height);
    CHECK(r.enabled(fe::kNewGame));
    const files::FileSystem fs(r.host.fs);
    CHECK_EQ(r.enabled(fe::kContinueGame), game_data::load_platoon(fs, game_data::kSlotInPlay).ok());
    if (data) {
        // docs/eingabe.md: Optionen 554,445 trifft GameOptions, Training 380,445 trifft Training.
        CHECK_EQ(menu->ui().hit_test(554, 445), static_cast<ui::Widget*>(b.button(fe::kGameOptions)));
        CHECK_EQ(menu->ui().hit_test(380, 445), static_cast<ui::Widget*>(b.button(fe::kTraining)));
    }
    // Begrüßung über Bild 1 von FederalNetwork.
    ui::RecordingCanvas canvas;
    for (auto& [h, fn] : r.host.draws) fn(canvas);
    const bool welcome_back = menu->can_continue();
    const std::string want = welcome_back
                                 ? fe::format_line(r.host.locale_table.line(fe::kLineWelcomeBack),
                                                   game_data::load_platoon(fs, game_data::kSlotInPlay)->lieutenant)
                                 : std::string(r.host.locale_table.line(fe::kLineWelcome));
    bool found = false;
    for (const DrawnText& t : r.host.text_renderer.drawn) found = found || t.text == want;
    CHECK(found);
}

TEST("ui: frontend Training bis mission_selected(TR_1, true)") {
    bool data = false;
    const std::string root =
        game_root("frontend_training", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kTraining));
    REQUIRE(r.top_kind() == fe::TrainingSelectScreen::kKind);
    {
        // Vier Symbole, je auf ihren Platz beschnitten; Kopf, Überschrift und vier Beschriftungen als Text.
        auto* ts = static_cast<fe::TrainingSelectScreen*>(r.top());
        ui::RecordingCanvas canvas;
        r.host.text_renderer.drawn.clear();
        for (auto& [h, fn] : r.host.draws) fn(canvas);
        std::vector<ui::RectF> clips;
        for (const ui::DrawCall& c : canvas.calls())
            if (c.kind == ui::DrawCall::Kind::PushClip) clips.push_back(c.dst);
        REQUIRE(clips.size() == 4);
        for (int k = 0; k < 4; ++k) CHECK(clips[static_cast<size_t>(k)] == ts->icon_slot(k));
        CHECK_EQ(canvas.clip_depth(), 0);
        CHECK_EQ(canvas.unbalanced_pops(), 0);
        CHECK_EQ(ts->selection(), -1);
        const std::string_view head = r.host.locale_table.line(fe::kLineTrainingTitle);
        bool head_drawn = head.empty();
        for (const DrawnText& t : r.host.text_renderer.drawn) head_drawn = head_drawn || t.text == head;
        CHECK(head_drawn);
    }
    REQUIRE(r.click(fe::kTraining1));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    CHECK(!r.enabled(fe::kOverviewSave));  // Training: c4 aus
    CHECK(r.enabled(fe::kOverviewLaunch));
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    CHECK_EQ(camp->page(), static_cast<int>(fe::CampaignScreen::kPageBriefing));
    CHECK(!r.enabled(fe::kMissionBriefing));  // C1M1A: 6, 7, 8 aus
    CHECK(!r.enabled(fe::kUnitEquip));
    CHECK(r.host.selected.empty());
    REQUIRE(r.click(fe::kLaunchTeam));
    REQUIRE(r.host.selected.size() == 1);
    CHECK_EQ(r.host.selected[0].first, std::string(kFakeTraining[0]));
    CHECK(r.host.selected[0].second);
    check_ended(r, game::kFrontEndStartMission);
}

TEST("ui: frontend Klickpunkte aus docs/eingabe.md bis mission_selected") {
    bool data = false;
    const std::string root =
        game_root("frontend_points", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    if (!data) SKIP("RESTTA_DATA fehlt");
    r.start(game::kFrontEndMainMenu);
    r.click_at(380, 445);  // Training
    REQUIRE(r.top_kind() == fe::TrainingSelectScreen::kKind);
    r.click_at(112, 318);  // Haken unter dem ersten Training (TR_1)
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    r.click_at(563, 458);  // Haken der Übersicht (c5)
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    r.click_at(156, 474);  // Haken der Einsatzbesprechung (LaunchTeam)
    REQUIRE(r.host.selected.size() == 1);
    CHECK_EQ(r.host.selected[0].first, std::string("C1M1A"));
    CHECK(r.host.selected[0].second);
    check_ended(r, game::kFrontEndStartMission);
}

TEST("ui: frontend neuer Zug über die Kampagne bis mission_selected(c1m2, false)") {
    bool data = false;
    const std::string root =
        game_root("frontend_newgame", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    const int stops_before = r.host.stops;
    REQUIRE(r.click(fe::kNewGame));
    REQUIRE(r.top_kind() == fe::NewPlatoonScreen::kKind);
    CHECK_EQ(r.host.stops, stops_before);  // Ergebnis 1: Musik läuft weiter
    auto* np = static_cast<fe::NewPlatoonScreen*>(r.top());
    CHECK(!r.enabled(fe::kNpOk));  // ohne Leutnant
    // cycle_text_send_8a5_527010: das Zugnamenfeld beginnt mit Locale 0x1bc (Abzeichen 0).
    CHECK_EQ(np->platoon_box()->text(),
             std::string(r.host.locale_table.line(fe::NewPlatoonScreen::kLinePlatoonNameBase, 0)));
    np->platoon_box()->set_text("");
    fill(r, np->platoon_box(), {Key::A, Key::B}, "ab");
    fill(r, np->lieutenant_box(), {Key::C, Key::D}, "cd");
    r.tick();
    CHECK(r.enabled(fe::kNpOk));
    {
        ui::RecordingCanvas canvas;
        r.host.text_renderer.drawn.clear();
        for (auto& [h, fn] : r.host.draws) fn(canvas);
        bool a = false, c = false;
        for (const DrawnText& t : r.host.text_renderer.drawn) {
            a = a || t.text == "ab";
            c = c || t.text == "cd";
        }
        CHECK(a);
        CHECK(c);
    }
    REQUIRE(r.click(fe::kNpOk));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    CHECK(r.enabled(fe::kOverviewSave));                     // kein Training
    CHECK_EQ(r.host.music.back(), fe::kMusicCampaignFirst);  // Kampagne 0
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    CHECK(r.enabled(fe::kMissionBriefing));
    REQUIRE(r.click(fe::kUnitEquip));
    CHECK_EQ(camp->page(), static_cast<int>(fe::CampaignScreen::kPageEquip));
    REQUIRE(r.click(fe::kMissionBriefing));
    CHECK_EQ(camp->page(), static_cast<int>(fe::CampaignScreen::kPageBriefing));
    if (data) {
        // Seit Welle 8 (entry_limits_ok_529300): der neue Zug erfüllt die Pflicht von c1m2 nicht (zwei Raketenwerfer,
        // ein Granatwerfer; im Strike Team steht nur der Leutnant), LaunchTeam bleibt aus.
        CHECK(!r.enabled(fe::kLaunchTeam));
        CHECK(!camp->launch_check().ok);
        CHECK(!camp->launch_check().missing.empty());
        CHECK(r.host.selected.empty());
        // Seit Welle 9: AutoSelect (0x33) füllt das Strike Team aus der Reserve und verteilt die Pflichtausrüstung.
        CHECK_EQ(camp->strike_count(), 1);
        REQUIRE(r.click(fe::kAutoSelect));
        CHECK(camp->launch_check().ok);
        CHECK_EQ(camp->strike_count(), 12);
    }
    // Drücken in 0x28: 0x38 und 0x34.
    const size_t n = r.host.effects.size();
    REQUIRE(r.click(fe::kLaunchTeam));
    bool press = false, click34 = false;
    for (size_t i = n; i < r.host.effects.size(); ++i) {
        press = press || r.host.effects[i] == fe::kEffectPress;
        click34 = click34 || r.host.effects[i] == fe::kEffectCampaignPress;
    }
    CHECK(press);
    CHECK(click34);
    REQUIRE(r.host.selected.size() == 1);
    CHECK_EQ(r.host.selected[0].first, std::string("C1M2"));
    CHECK(!r.host.selected[0].second);
    check_ended(r, game::kFrontEndStartMission);
}

TEST("ui: frontend Weiterspielen mit inplay.plt bis mission_selected") {
    bool data = false;
    const std::string root = game_root("frontend_continue", &data);
    if (!data) REQUIRE(write_inplay(root, "C1M3"));
    Rig r(root, data);
    const files::FileSystem fs(root);
    auto inplay = game_data::load_platoon(fs, game_data::kSlotInPlay);
    if (!inplay) SKIP("platoons/inplay.plt fehlt im Spielordner");
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.enabled(fe::kContinueGame));
    REQUIRE(r.click(fe::kContinueGame));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    REQUIRE(r.click(fe::kLaunchTeam));
    REQUIRE(r.host.selected.size() == 1);
    CHECK_EQ(r.host.selected[0].first, expected_level(inplay->current_level));
    CHECK(!r.host.selected[0].second);
    check_ended(r, game::kFrontEndStartMission);
}

TEST("ui: frontend ExitGame endet mit kFrontEndQuit") {
    bool data = false;
    const std::string root = game_root("frontend_exit", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    const int stops_before = r.host.stops;
    REQUIRE(r.click(fe::kExitGame));
    CHECK(r.host.selected.empty());
    CHECK(r.host.stops > stops_before);  // Ergebnis 4: Musik aus
    check_ended(r, game::kFrontEndQuit);
}

TEST("ui: frontend Abbrechen führt zurück") {
    bool data = false;
    const std::string root =
        game_root("frontend_cancel", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kTraining));
    REQUIRE(r.click(fe::kTrainingCancel));
    CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    REQUIRE(r.click(fe::kNewGame));
    REQUIRE(r.click(fe::kNpCancel));
    CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    REQUIRE(r.click(fe::kGameOptions));
    REQUIRE(r.top_kind() == fe::OptionsScreen::kKind);
    REQUIRE(r.click(fe::kOptionsCancel));
    CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    REQUIRE(r.click(fe::kLoadGame));
    REQUIRE(r.top_kind() == fe::LoadSaveScreen::kKind);
    CHECK(r.widget(fe::kSaveOk) == nullptr);  // Laden: Speicherknöpfe versteckt
    REQUIRE(r.click(fe::kLoadCancel));
    CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    // Übersicht zurück: im Training zur Trainingsauswahl, Kampagne verlassen zur Übersicht.
    REQUIRE(r.click(fe::kTraining));
    REQUIRE(r.click(fe::kTraining1 + 1));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    REQUIRE(r.click(fe::kExitCampaign));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    REQUIRE(r.click(fe::kOverviewBack));
    CHECK_EQ(r.top_kind(), fe::TrainingSelectScreen::kKind);
    REQUIRE(r.click(fe::kTrainingCancel));
    CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    CHECK(r.ended.empty());
    CHECK(r.host.selected.empty());
    // Esc schließt im Front End nichts (keiner der Handler liest Tasten).
    r.key(Key::Escape);
    CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
}

TEST("ui: frontend Modi 3, 4, 1 und unbekannt") {
    bool data = false;
    const std::string root = game_root("frontend_modes", &data);
    {
        Rig r(root, data);
        r.start(game::kFrontEndTraining);
        CHECK_EQ(r.top_kind(), fe::TrainingSelectScreen::kKind);
    }
    {
        // Seit der Vorbereitung von Welle 7: Modus 4 legt den Filmbildschirm 0x32 an (ohne Filmspieler im Test wird
        // jeder Film im ersten Tick übersprungen), nach dem dritten Film das Hauptmenü (Art 5 Fall 6).
        Rig r(root, data);
        r.start(game::kFrontEndMovies);
        CHECK_EQ(r.top_kind(), 0x32);
        for (int i = 0; i < 40 && r.top_kind() != fe::MainMenuScreen::kKind; ++i) r.tick();
        CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    }
    {
        Rig r(root, data);
        r.start(2);
        CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    }
    if (!data) {
        Rig r(root, data);
        r.start(game::kFrontEndCampaign);  // ohne inplay.plt: Hauptmenü
        CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
        REQUIRE(write_inplay(root, "C1M2"));
    }
    const files::FileSystem fs(root);
    if (!game_data::load_platoon(fs, game_data::kSlotInPlay)) return;
    Rig r(root, data);
    r.start(game::kFrontEndCampaign);
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    CHECK_EQ(camp->page(), static_cast<int>(fe::CampaignScreen::kPageDebriefing));
    CHECK(!camp->panel().root->visible());
    CHECK(camp->debrief_panel().root->visible());
    REQUIRE(r.click(fe::kExitDebrief));
    CHECK_EQ(r.top_kind(), fe::OverviewScreen::kKind);
}

TEST("ui: frontend endgame startet den Einsatz direkt aus der Übersicht") {
    const bool data = false;
    const std::string root = test::temp_dir("frontend_endgame");
    {
        files::FileSystem fs(root);
        fs.write_text(fe::kInterfaceB2d, kFakeInterface);
    }
    REQUIRE(write_inplay(root, "endgame"));
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kContinueGame));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    CHECK_EQ(r.host.music.back(), fe::kMusicCampaignFirst + 2);  // ENDGAME: Kampagne 2
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.host.selected.size() == 1);
    CHECK_EQ(r.host.selected[0].first, std::string("ENDGAME"));
    check_ended(r, game::kFrontEndStartMission);
}

TEST("ui: frontend Töne bei Zeiger und Drücken") {
    bool data = false;
    const std::string root = game_root("frontend_sound", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    ui::Widget* w = r.widget(fe::kTraining);
    REQUIRE(w != nullptr);
    const ui::RectF s = w->screen_rect();
    r.move(static_cast<int>(s.x0) + 2, static_cast<int>(s.y0) + 2);
    r.tick();
    REQUIRE(!r.host.effects.empty());
    CHECK_EQ(r.host.effects.back(), fe::kEffectHover);
    r.button(true);
    r.tick();
    CHECK_EQ(r.host.effects.back(), fe::kEffectPress);
}

// ORIGINAL: 0x528870 schaltet Briefing, Platoon Setup und Ausrüstung nur für c1m3, c1m1a, c1m1b, c1m1d aus; c1m1c
// fehlt in der Liste (0x58b2d8, 0x58b800, 0x58b7f8, 0x58b7f0).
TEST("ui: frontend gesperrte Level der Kampagnenleiste") {
    CHECK(fe::CampaignScreen::restricted_level("c1m1a"));
    CHECK(fe::CampaignScreen::restricted_level("C1M1B"));
    CHECK(fe::CampaignScreen::restricted_level("c1m1d"));
    CHECK(fe::CampaignScreen::restricted_level("C1M3"));
    CHECK(!fe::CampaignScreen::restricted_level("C1M1C"));
    CHECK(!fe::CampaignScreen::restricted_level("C1M2"));
    CHECK(!fe::CampaignScreen::restricted_level(""));
}

TEST("ui: frontend format_line ersetzt das erste %s") {
    CHECK_EQ(fe::format_line("Hallo Leutnant %s!", "Rico"), std::string("Hallo Leutnant Rico!"));
    CHECK_EQ(fe::format_line("100%% %s %s", "a"), std::string("100% a %s"));
    CHECK_EQ(fe::format_line("ohne", "x"), std::string("ohne"));
}

TEST("ui: frontend ohne Bildschirmverwaltung endet sofort") {
    // make_screens liefert nullptr: Fehler im Log, Ende mit kFrontEndQuit statt eines toten Front Ends.
    class NoScreens final : public fe::FrontEndHost {
    public:
        files::FileSystem fs;
        game_data::LocaleTable loc;
        FakeText text_renderer;
        std::vector<std::pair<std::string, bool>> selected;
        int added = 0;
        const files::FileSystem& files() const override { return fs; }
        const game_data::LocaleTable& locale() const override { return loc; }
        game_data::Language language() const override { return game_data::Language::English; }
        const ui::TextRenderer& text() const override { return text_renderer; }
        std::span<const mission::LevelEntry> levels() const override { return kFakeLevels; }
        std::span<const std::string_view> training_levels() const override { return kFakeTraining; }
        std::unique_ptr<ui::ScreenHost> make_screens() override { return nullptr; }
        uint32_t add_input(InputFn) override { return static_cast<uint32_t>(++added); }
        uint32_t add_draw(DrawFn) override { return static_cast<uint32_t>(++added); }
        void remove(uint32_t) override {}
        void mission_selected(std::string_view l, bool t) override { selected.push_back({std::string(l), t}); }
    };
    NoScreens host;
    std::vector<Ended> ended;
    TaskKernel kernel;
    kernel.register_class(kProbeClass, [&ended]() { return std::make_unique<ProbeTask>(ended); }, "Probe");
    fe::register_front_end_class(kernel, host);
    const TaskId probe = kernel.spawn(kProbeClass, TaskId{});
    kernel.spawn(game::kFrontEndClass, probe);
    kernel.flush();
    REQUIRE(ended.size() == 1);
    CHECK_EQ(ended[0].result, game::kFrontEndQuit);
    CHECK_EQ(host.added, 0);
}
// Welle 6 (w6-oberflaeche)

namespace {

// Hauptmenü -> Training -> TR_1 -> Übersicht -> c5: Kampagnenseite 0x28 mit der Besprechung von C1M1A.
fe::CampaignScreen* to_training_campaign(Rig& r) {
    r.start(game::kFrontEndMainMenu);
    if (!r.click(fe::kTraining) || !r.click(fe::kTraining1) || !r.click(fe::kOverviewLaunch)) return nullptr;
    return r.top_kind() == fe::CampaignScreen::kKind ? static_cast<fe::CampaignScreen*>(r.top()) : nullptr;
}

// Geschriebene Bytes lesen und neu schreiben: dieselben Bytes (fn_4af440 gegen fn_4afa00).
std::optional<game_data::PlatoonFile> check_written(const std::vector<uint8_t>& bytes) {
    auto p = game_data::parse_platoon(bytes);
    CHECK(p.ok());
    if (!p) return std::nullopt;
    CHECK(game_data::write_platoon(*p, p->created) == bytes);
    return p.take();
}

const ui::DrawCall* quad_with(const ui::RecordingCanvas& c, ui::TextureId tex, const ui::RectF& dst) {
    for (const ui::DrawCall& q : c.calls())
        if (q.kind == ui::DrawCall::Kind::Quad && q.texture == tex && q.dst == dst) return &q;
    return nullptr;
}

}  // namespace

TEST("ui: frontend Ladegruppe 8 beim Anlegen und Beenden (0x52abf0)") {
    bool data = false;
    const std::string root =
        game_root("frontend_groups", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.host.effect_groups.size() == 1);
    CHECK(r.host.effect_groups[0].first);
    CHECK_EQ(r.host.effect_groups[0].second, 8u);
    REQUIRE(r.click(fe::kExitGame));
    check_ended(r, game::kFrontEndQuit);
    REQUIRE(r.host.effect_groups.size() == 2);
    CHECK(!r.host.effect_groups[1].first);
    CHECK_EQ(r.host.effect_groups[1].second, 8u);
}

TEST("ui: frontend Tooltip je Takt über dem Knopf, Text Locale 0xd8 + 1 + Kennung (0x52b3f3)") {
    bool data = false;
    const std::string root =
        game_root("frontend_tooltip", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    if (!data) r.host.locale_table.set_line(fe::kLineTooltipBase + 1 + fe::kTraining, "Tipp Training");
    r.start(game::kFrontEndMainMenu);
    ui::Widget* w = r.widget(fe::kTraining);
    REQUIRE(w != nullptr);
    const ui::RectF s = w->screen_rect();
    r.move(static_cast<int>(s.x0) + 3, static_cast<int>(s.y0) + 3);
    r.tick();
    REQUIRE(!r.host.tooltips.empty());
    const std::string want(r.host.locale_table.line(fe::kLineTooltipBase, fe::kTraining));
    CHECK_EQ(r.host.tooltips.back(), want);
    if (!data) CHECK_EQ(want, std::string("Tipp Training"));
    // Ruht der Zeiger, kommt der Text in jedem Takt neu (der Mauszeiger löscht ihn bei jeder Bewegung).
    const size_t n = r.host.tooltips.size();
    r.tick();
    CHECK_EQ(r.host.tooltips.size(), n + 1);
    // Abseits der Knöpfe kein Tooltip.
    r.move(3, 3);
    r.tick();
    r.tick();
    CHECK_EQ(r.host.tooltips.size(), n + 1);
}

TEST("ui: frontend Versionszeile des Hauptmenüs (0x52a000: 0x58b900 mit 0x560bb0)") {
    bool data = false;
    const std::string root =
        game_root("frontend_version", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    CHECK_EQ(fe::MainMenuScreen::version_line(), std::string("Ver: 1.1"));
    r.draw();
    const DrawnText* v = r.host.text_renderer.find("Ver: 1.1");
    REQUIRE(v != nullptr);
    CHECK(v->font == ui::FontId::TextBlocks);
    CHECK(v->align == ui::TextAlign::Right);
    CHECK_EQ(v->x, 320.0f);
    CHECK_EQ(v->y, 480.0f - static_cast<float>(r.host.text_renderer.line_height(ui::FontId::TextBlocks)));
    CHECK_EQ(v->colour, 0xffffffffu);
    CHECK(!v->shadow);
}

TEST("ui: frontend Training schreibt training.plt nach der Auswahl und bei LaunchTeam, byte-gleich lesbar") {
    bool data = false;
    const std::string root =
        game_root("frontend_write_training", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kTraining));
    CHECK(r.host.written.empty());
    REQUIRE(r.click(fe::kTraining1));
    REQUIRE(r.host.written.size() == 1);
    CHECK_EQ(r.host.written[0].first, std::string("training.plt"));
    const auto p = check_written(r.host.written[0].second);
    REQUIRE(p.has_value());
    CHECK(files::iequals(p->current_level, "C1M1A"));  // Vorlage 0 (0x58c198)
    int used = 0;
    for (const auto& u : p->units) used += u ? 1 : 0;
    CHECK(used > 0);
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.click(fe::kLaunchTeam));
    REQUIRE(r.host.written.size() == 2);
    CHECK_EQ(r.host.written[1].first, std::string("training.plt"));
    const auto q = check_written(r.host.written[1].second);
    REQUIRE(q.has_value());
    // Gleicher Zug, nur die Kopfzeile l2 trägt die Zeit des Schreibens.
    game_data::PlatoonFile a = *p, b = *q;
    a.created.clear();
    b.created.clear();
    CHECK(a == b);
    CHECK_EQ(r.host.selected.size(), size_t{1});
}

TEST("ui: frontend TR_1 bis TR_4 nehmen die Vorlagen 0, 3, 1, 2 (0x58c198)") {
    bool data = false;
    const std::string root = game_root("frontend_presets", &data);
    for (int k = 0; k < 4; ++k) {
        Rig r(root, data);
        r.start(game::kFrontEndTraining);
        REQUIRE(r.click(fe::kTraining1 + k));
        REQUIRE(r.host.written.size() == 1);
        const auto p = check_written(r.host.written[0].second);
        REQUIRE(p.has_value());
        CHECK(files::iequals(p->current_level, kFakeTraining[static_cast<size_t>(k)]));
    }
}

TEST("ui: frontend neuer Zug schreibt inplay.plt aus der Vorlage (0x4af050)") {
    bool data = false;
    const std::string root =
        game_root("frontend_write_new", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kNewGame));
    auto* np = static_cast<fe::NewPlatoonScreen*>(r.top());
    np->platoon_box()->set_text("");
    fill(r, np->platoon_box(), {Key::A, Key::B}, "ab");
    fill(r, np->lieutenant_box(), {Key::C, Key::D}, "cd");
    r.tick();
    REQUIRE(r.click(fe::kNpOk));
    REQUIRE(r.host.written.size() == 1);
    CHECK_EQ(r.host.written[0].first, std::string("inplay.plt"));
    const auto p = check_written(r.host.written[0].second);
    REQUIRE(p.has_value());
    CHECK_EQ(p->lieutenant, std::string("cd"));
    CHECK_EQ(p->platoon_name, std::string("ab"));
    CHECK_EQ(p->current_level, std::string("c1m2"));
    CHECK_EQ(p->profile, 2);            // NP_Name beginnt bei 2
    REQUIRE(p->units[36].has_value());  // Platz 36 nimmt den Namen der Vorlage
    CHECK_EQ(p->units[36]->name, std::string("cd"));
}

TEST("ui: frontend Besprechung 0x29: Text links, Karte rechts, Texte mit Schrift 1") {
    bool data = false;
    const std::string root =
        game_root("frontend_briefing", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    fe::CampaignScreen* camp = to_training_campaign(r);
    REQUIRE(camp != nullptr);
    REQUIRE(camp->page() == fe::CampaignScreen::kPageBriefing);
    // MissionBrief ohne rect_update bei (0, 0); MissionMap und Xenograph bei (640 - w, 0); Modus 0 zeigt die Karte.
    REQUIRE(static_cast<bool>(camp->page_frame()));
    CHECK_EQ(camp->page_frame().root->rect.x0, 0.0f);
    CHECK_EQ(camp->page_frame().root->rect.y0, 0.0f);
    REQUIRE(static_cast<bool>(camp->map_frame()));
    CHECK_EQ(camp->map_frame().root->rect.x0, 640.0f - camp->map_frame().width);
    CHECK_EQ(camp->map_frame().root->rect.y0, 0.0f);
    CHECK(camp->map_frame().root->visible());
    REQUIRE(static_cast<bool>(camp->xenograph_frame()));
    CHECK(!camp->xenograph_frame().root->visible());
    CHECK_EQ(camp->map_mode(), 0);

    const ui::RecordingCanvas c = r.draw();
    const files::FileSystem fs(r.host.fs);
    const auto doc = assets::load_b2d(fs, fe::kInterfaceB2d);
    REQUIRE(doc.ok());
    const assets::B2dFrame* brief = doc->find_frame("MissionBrief");
    REQUIRE(brief != nullptr);
    // Ziele in Bild 1, Besprechung in Bild 2, beide als Block mit Schrift 1 in 0xffcfe1ff.
    int blocks = 0;
    for (const DrawnText& d : r.host.text_renderer.drawn) {
        if (!d.block) continue;
        ++blocks;
        CHECK(d.font == ui::FontId::TextBlocks);
        CHECK_EQ(d.colour, 0xffcfe1ffu);
    }
    CHECK_EQ(blocks, 2);
    for (const int id : {1, 2}) {
        const assets::B2dBitmap* b = brief->find_id(id);
        REQUIRE(b != nullptr);
        bool found = false;
        for (const DrawnText& d : r.host.text_renderer.drawn)
            found = found || (d.block && d.box == ui::RectF::xywh(static_cast<float>(b->x), static_cast<float>(b->y),
                                                                  static_cast<float>(b->w), static_cast<float>(b->h)));
        CHECK(found);
    }
    if (!data) {
        CHECK(r.host.text_renderer.find("\nZiel A, Ziel B\n") != nullptr);
        CHECK(r.host.text_renderer.find("\nZeile 1\nZeile 2\nZeile 3\nZeile 4\nZeile 5\n") != nullptr);
    }
    // Überschrift der Karte (Locale 0x434) mit Schrift 2 mittig über Bild 1000 von MissionMap.
    const assets::B2dFrame* mapf = doc->find_frame("MissionMap");
    REQUIRE(mapf != nullptr);
    const assets::B2dBitmap* t = mapf->find_id(1000);
    REQUIRE(t != nullptr);
    const std::string map_title(r.host.locale_table.line(fe::CampaignScreen::kLineMapTitle));
    if (!map_title.empty()) {
        const DrawnText* d = r.host.text_renderer.find(map_title);
        REQUIRE(d != nullptr);
        CHECK(d->font == ui::FontId::BigItalic);
        CHECK(d->align == ui::TextAlign::Center);
        CHECK_EQ(d->colour, 0xff3b3b3bu);
        const int centre_x = t->x + t->w / 2;
        CHECK_EQ(d->x, 640.0f - static_cast<float>(mapf->width) + static_cast<float>(centre_x));
    }
    // Karte: Bild 0 von tacmap_c1m1a mittig in Bild 1 von MissionMap (0x51d900).
    const ui::RectF want = data ? ui::RectF::xywh(363, 12, 256, 256) : ui::RectF::xywh(391, 90, 200, 100);
    CHECK(camp->map_rect() == want);
    CHECK(quad_with(c, static_cast<ui::TextureId>(kTextureBase + 24), want) != nullptr);
    if (!data) {
        // Marke 1 (Mitte 15, 24, Symbol 14x14) und zwei Marken 3; Deckkraft im ersten Bild (sin(2t) + 1) * 127.5.
        CHECK(quad_with(c, static_cast<ui::TextureId>(kTextureBase + 24),
                        ui::RectF::xywh(391 + 15 - 7, 90 + 24 - 7, 14, 14)) != nullptr);
        CHECK(quad_with(c, static_cast<ui::TextureId>(kTextureBase + 24),
                        ui::RectF::xywh(391 + 55 - 7, 90 + 64 - 7, 14, 14)) != nullptr);
        CHECK(quad_with(c, static_cast<ui::TextureId>(kTextureBase + 24),
                        ui::RectF::xywh(391 + 75 - 7, 90 + 85 - 7, 14, 14)) != nullptr);
    }
    // Xenograph und zurück (set_mode_b30_51e0c0).
    REQUIRE(r.click(fe::kXenograph));
    CHECK_EQ(camp->map_mode(), 1);
    CHECK(!camp->map_frame().root->visible());
    CHECK(camp->xenograph_frame().root->visible());
    REQUIRE(r.click(fe::kMissionMap));
    CHECK_EQ(camp->map_mode(), 0);
    CHECK(camp->map_frame().root->visible());
}

TEST("ui: frontend Besprechung rollt zwischen 0 und +0x20 (BriefUp, BriefDown)") {
    bool data = false;
    const std::string root =
        game_root("frontend_scroll", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    fe::CampaignScreen* camp = to_training_campaign(r);
    REQUIRE(camp != nullptr);
    if (!data) CHECK_EQ(camp->scroll_max(), 4);  // 7 Zeilen, 3 passen mit Schrift 0 (Höhe 12) in 35
    for (int i = 0; i < camp->scroll_max() + 2; ++i) REQUIRE(r.click(fe::kBriefDown));
    CHECK_EQ(camp->scroll(), camp->scroll_max());
    for (int i = 0; i < camp->scroll_max() + 2; ++i) REQUIRE(r.click(fe::kBriefUp));
    CHECK_EQ(camp->scroll(), 0);
    if (!data) {
        REQUIRE(r.click(fe::kBriefDown));
        REQUIRE(r.click(fe::kBriefDown));
        r.draw();
        CHECK(r.host.text_renderer.find("Zeile 2\nZeile 3\nZeile 4\nZeile 5\n") != nullptr);
    }
}

// ORIGINAL: fn_51cc70 rechnet +0x20 mit Schrift 0; passen alle Zeilen, ist +0x20 die Zahl aller Zeilen.
TEST("ui: frontend Rollgrenze der Besprechung wie fn_51cc70") {
    const FakeText t;                                   // eine Zeile je '\n', Schrift 0 mit Höhe 12
    const std::string_view text = "\na\nb\nc\nd\ne\n";  // 7 Zeilen
    CHECK_EQ(fe::CampaignScreen::briefing_scroll_max(t, text, 100, 35), 4);  // 0, 12, 24 < 35: 3 passen
    CHECK_EQ(fe::CampaignScreen::briefing_scroll_max(t, text, 100, 36), 4);  // 36 ist nicht kleiner als 36
    CHECK_EQ(fe::CampaignScreen::briefing_scroll_max(t, text, 100, 37), 3);
    CHECK_EQ(fe::CampaignScreen::briefing_scroll_max(t, text, 100, 1000), 7);  // alle passen: alle
    CHECK_EQ(fe::CampaignScreen::briefing_scroll_max(t, text, 100, 0), 7);     // keine passt
    CHECK_EQ(fe::CampaignScreen::skip_lines(t, ui::FontId::TextBlocks, "a\nb\nc", 100, 0), std::string_view("a\nb\nc"));
    CHECK_EQ(fe::CampaignScreen::skip_lines(t, ui::FontId::TextBlocks, "a\nb\nc", 100, 1), std::string_view("b\nc"));
    CHECK_EQ(fe::CampaignScreen::skip_lines(t, ui::FontId::TextBlocks, "a\nb\nc", 100, 3), std::string_view());
}

TEST("ui: frontend Strike Team 0x2b zeigt die Plätze 36 bis 56 des Zugs") {
    bool data = false;
    const std::string root =
        game_root("frontend_strike", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    fe::CampaignScreen* camp = to_training_campaign(r);
    REQUIRE(camp != nullptr);
    REQUIRE(!r.host.written.empty());
    const auto p = check_written(r.host.written[0].second);
    REQUIRE(p.has_value());
    const ui::FrameRefs& st = camp->strike_team();
    REQUIRE(static_cast<bool>(st));
    CHECK_EQ(st.root->rect.x0, 640.0f - st.width);
    CHECK_EQ(st.root->rect.y0, 480.0f - st.height);
    int used = 0;
    for (int i = 0; i < fe::CampaignScreen::kStrikeSlots; ++i) {
        const auto& u = p->units[static_cast<size_t>(fe::CampaignScreen::kStrikeFirstSlot + i)];
        const fe::CampaignScreen::StrikeSlot& s = camp->strike_slots()[static_cast<size_t>(i)];
        CHECK_EQ(s.used, u.has_value());
        if (!u) continue;
        ++used;
        CHECK_EQ(s.rank, u->ints_a[0]);
        const ui::Button* b = st.button(fe::kStrikeSlot1 + i);
        if (!b) continue;  // die erfundene Datei hat nur s1, s2, s19 bis s21
        CHECK(!b->image(ui::ButtonState::Pressed).has_value());
        CHECK(!b->image(ui::ButtonState::Hover).has_value());
        CHECK_EQ(b->image(ui::ButtonState::Normal).has_value(), !s.icon.empty());
        CHECK_EQ(b->hover_fallback, 0xffc8c8ffu);
        CHECK_EQ(b->pressed_fallback, 0xffc8c8c8u);
        if (!(u->flags & 2u)) {
            // Typsymbol des letzten gültigen Grundtyps; die erfundene Datei und common.b2d haben beide Trooper-Typen.
            std::string base;
            for (int k = 2; k >= 0 && base.empty(); --k)
                if (u->type_names[static_cast<size_t>(k)] != game_data::kNoTypeName)
                    base = u->type_names[static_cast<size_t>(k)];
            CHECK_EQ(s.icon, base);
        }
    }
    CHECK(used > 0);
    CHECK_EQ(camp->strike_count(), used);
    CHECK_EQ(camp->strike_limit(), 1);  // C1M1A +0x90
    // C1M1A +0x94 = 0: drei freie Führerplätze werden ausgeschaltet.
    for (int k = 0; k < 3; ++k)
        if (!camp->strike_slots()[static_cast<size_t>(18 + k)].used) CHECK(!r.enabled(fe::kStrikeSlot19 + k));
    const ui::RecordingCanvas c = r.draw();
    const std::string counter = std::to_string(used) + "/1";
    const DrawnText* d = r.host.text_renderer.find(counter);
    REQUIRE(d != nullptr);
    CHECK(d->shadow);
    CHECK_EQ(d->colour, used <= 1 ? 0xffcfe1ffu : 0xffff0000u);
    // Rangsymbol rechts oben im ersten belegten Platz (x = rechts - Breite - 2, y = oben + 2).
    if (const ui::Button* b = st.button(fe::kStrikeSlot1); b && camp->strike_slots()[0].used) {
        const ui::RectF sr = b->screen_rect();
        bool rank = false;
        for (const ui::DrawCall& q : c.quads()) rank = rank || (q.dst.x1 == sr.x1 - 2.0f && q.dst.y0 == sr.y0 + 2.0f);
        CHECK(rank);
    }
    // Symbolart wechselt im Kreis 0 bis 4 (STToggleIconDisplay).
    if (r.widget(fe::kStToggleIconDisplay)) {
        REQUIRE(r.click(fe::kStToggleIconDisplay));
        CHECK_EQ(camp->icon_mode(), 1);
    }
}

TEST("ui: frontend draw_text_rotated dreht jede Glyphe um den Startpunkt (0x538550 mit 0x5bcb18)") {
    ui::FontSet fonts;
    assets::Font f;
    assets::Glyph& g = f.glyphs[static_cast<uint8_t>('A')];
    g.present = true;
    g.w = 6;
    g.h = 8;
    g.u = 0.25f;
    g.v = 0.5f;
    g.du = 0.01f;
    g.dv = 0.02f;
    f.max_w = 6;
    f.max_h = 8;
    fonts.set_font(ui::FontId::BigItalic, f, 7);
    ui::RecordingCanvas c;
    CHECK(fe::draw_text_rotated(fonts, c, "AA", ui::FontId::BigItalic, 100, 50, 1.5707964f, 0xff3b3b3b));
    const auto q = c.quads();
    REQUIRE(q.size() == 2);
    CHECK(q[0].kind == ui::DrawCall::Kind::QuadRotated);
    CHECK(q[0].dst == ui::RectF::xywh(100, 50, 6, 8));
    CHECK(q[1].dst == ui::RectF::xywh(106, 50, 6, 8));
    CHECK_EQ(q[1].pivot_x, 100.0f);
    CHECK_EQ(q[1].pivot_y, 50.0f);
    CHECK_EQ(q[0].angle, 1.5707964f);
    CHECK_EQ(q[0].colour, 0xff3b3b3bu);
    // Ohne FontSet keine Glyphen: nichts gezeichnet.
    const FakeText t;
    ui::RecordingCanvas none;
    CHECK(!fe::draw_text_rotated(t, none, "AA", ui::FontId::BigItalic, 0, 0, 1.0f, 0));
    CHECK(none.calls().empty());
}
TEST("ui: frontend Debug-Befehl frontend zeigt Zug, geschriebene Züge und Kampagnenseite") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_debug", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    fe::CampaignScreen* camp = to_training_campaign(r);
    REQUIRE(camp != nullptr);
    const debug::Handler* h = reg.find("frontend");
    REQUIRE(h != nullptr);
    debug::Output out;
    CHECK((*h)(debug::Args{}, out).kind() == debug::Outcome::Kind::Done);
    std::string all;
    for (const std::string& l : out.lines()) all += l + "\n";
    CHECK(debug::contains_nocase(all, "level: C1M1A"));
    CHECK(debug::contains_nocase(all, "training: ja"));
    CHECK(debug::contains_nocase(all, "zugdatei: training.plt"));
    CHECK(debug::contains_nocase(all, "geschrieben: training.plt ("));
    CHECK(debug::contains_nocase(all, "seite: 1 (Besprechung)"));
    CHECK(debug::contains_nocase(all, "strike: " + std::to_string(camp->strike_count()) + "/1"));
    CHECK(debug::contains_nocase(all, "platz 36: "));
    // Nach dem Ende des Front Ends ist der Befehl abgemeldet.
    REQUIRE(r.click(fe::kLaunchTeam));
    CHECK(reg.find("frontend") == nullptr);
}
TEST("ui: frontend Übersicht zeichnet die Geschichte mit Schrift 1 (fn_5298f0, Kommas)") {
    bool data = false;
    const std::string root = game_root("frontend_story", &data);
    if (!data) SKIP("RESTTA_DATA fehlt (planets.b2d)");
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kTraining));
    REQUIRE(r.click(fe::kTraining1));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    r.draw();
    int blocks = 0;
    for (const DrawnText& d : r.host.text_renderer.drawn) {
        if (!d.block) continue;
        ++blocks;
        CHECK(d.font == ui::FontId::TextBlocks);
    }
    CHECK_EQ(blocks, 1);
}

// Kampagne (seit Welle 7, w7-kampagne)

namespace {

// Kampagnenzug mit vier Soldaten auf 36 bis 39 und einem auf 0 (ohne RESTTA_DATA).
game_data::PlatoonFile campaign_platoon(std::string_view level) {
    namespace u = game::units;
    const u::TypeCatalog types{u::type_table()};
    game_data::PlatoonFile p;
    p.save_name = "Test";
    p.lieutenant = "Rico";
    p.platoon_name = "Alpha";
    p.current_level = std::string(level);
    p.upgrade_points = 4;
    for (const int i : {36, 37, 38, 39, 0}) {
        u::Soldier s;
        s.name = "S" + std::to_string(i);
        s.stats = {10, 20, 30, 100, 5, 6, 7};
        p.units[static_cast<size_t>(i)] = u::to_saved(s, types);
    }
    return p;
}

bool put_platoon(const std::string& root, int slot, const game_data::PlatoonFile& p) {
    files::FileSystem fs(root);
    return fs.write_all(game_data::platoon_path(slot), game_data::write_platoon(p, "Mon Jan 01 00:00:00 2001\n"));
}

// Ergebnis eines Sieges: alle Soldaten des Strike Teams leben, je zwei Tötungen; dead_slot fällt (-1 keiner).
mission::MissionResult won_result(const game_data::PlatoonFile& p, std::string_view level, int dead_slot) {
    mission::MissionResult r;
    r.level = std::string(level);
    r.outcome = mission::MissionOutcome::Won;
    for (int slot = 36; slot <= 56; ++slot) {
        if (!p.units[static_cast<size_t>(slot)]) continue;
        mission::SoldierResult s;
        s.platoon_slot = slot;
        s.alive = slot != dead_slot;
        s.kills = 2;
        r.soldiers.push_back(s);
        r.soldiers_killed += s.alive ? 0 : 1;
    }
    return r;
}

int strike_count(const game_data::PlatoonFile& p) {
    int n = 0;
    for (int slot = 36; slot <= 56; ++slot) n += p.units[static_cast<size_t>(slot)] ? 1 : 0;
    return n;
}

std::string debug_text(debug::Registry& reg, const char* name) {
    const debug::Handler* h = reg.find(name);
    if (!h) return {};
    debug::Output out;
    (*h)(debug::Args{}, out);
    std::string all;
    for (const std::string& l : out.lines()) all += l + "\n";
    return all;
}

}  // namespace

TEST("ui: frontend Nachbesprechung schreibt inplay.plt mit dem nächsten Level (Modus 1, Sieg C1M2)") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_debrief", &data);
    if (!data) REQUIRE(put_platoon(root, game_data::kSlotInPlay, campaign_platoon("c1m2")));
    Rig r(root, data, test::temp_dir("frontend_debrief_saves"));
    r.host.level_span = mission::level_table();
    const auto before = game_data::load_platoon(r.host.fs, game_data::kSlotInPlay);
    REQUIRE(before.ok());
    REQUIRE(files::iequals(before->current_level, "c1m2"));
    int first = -1;
    for (int slot = 36; slot <= 56 && first < 0; ++slot)
        if (before->units[static_cast<size_t>(slot)]) first = slot;
    REQUIRE(first >= 36);
    r.host.result = won_result(*before, "C1M2", first);
    r.start(game::kFrontEndCampaign);
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    REQUIRE(camp->debriefing().has_value());
    const game::Debriefing d = *camp->debriefing();
    CHECK_EQ(d.fallen, 1);
    CHECK_EQ(d.recruits, 0);  // nach C1M2 kein Nachschub (0x51fa36)
    CHECK(d.points_awarded);
    CHECK_EQ(d.after.upgrade_points, before->upgrade_points + d.score);
    // Rahmen wie 0x51e550: MissionDebrief links, MissionResults rechts, Strike Team versteckt.
    CHECK_EQ(camp->page_frame().root->rect.x0, 0.0f);
    if (camp->results_frame()) CHECK_EQ(camp->results_frame().root->rect.x0, 640.0f - camp->results_frame().width);
    CHECK(!camp->strike_team().root->visible());
    // Zählung (game::DebriefTally): 2 s Warten im Zustand 0, dann der erste Soldat.
    CHECK_EQ(camp->debrief_state(), 0);
    CHECK_EQ(camp->result_slot(), -1);
    for (int i = 0; i < 61; ++i) r.tick();
    CHECK_EQ(camp->debrief_state(), 1);
    CHECK_EQ(camp->result_slot(), first - 36);
    CHECK(r.widget(fe::kExitDebrief) == nullptr);  // erst im Zustand 2
    // Werte des gezeigten Soldaten: Gefallener mit Faktor 0.
    r.draw();
    const std::string fe_text = debug_text(reg, "frontend");
    CHECK(debug::contains_nocase(fe_text, "seite: 2 (Nachbesprechung)"));
    CHECK(debug::contains_nocase(fe_text, "nachbesprechung: Level C1M2"));
    CHECK(debug::contains_nocase(fe_text, "soldat " + std::to_string(first) + ": "));
    CHECK(debug::contains_nocase(fe_text, "gefallen"));
    // Je Soldat 1,5 s Zählen und 0,5 s Pause (keine Medaillen nach C1M2), Gefallene ebenso.
    int ticks = 0;
    for (; ticks < 21 * 100 && !r.widget(fe::kExitDebrief); ++ticks) r.tick();
    CHECK(ticks >= (strike_count(*before) - 1) * 60);
    CHECK_EQ(camp->debrief_state(), 2);
    REQUIRE(r.widget(fe::kExitDebrief) != nullptr);
    // Nach c1m2 keine Aufrüstungen (0x51fd40): alle UG-Knöpfe aus.
    CHECK(!camp->tally().upgrades());
    for (int id = fe::kUpgrade0; id <= fe::kUpgrade13; ++id) CHECK(r.widget(id) == nullptr);
    REQUIRE(r.click(fe::kExitDebrief));
    // Geschrieben: inplay.plt mit C1M3, ohne den Gefallenen, byte-gleich wieder gelesen.
    REQUIRE(!r.host.written.empty());
    CHECK_EQ(r.host.written.back().first, std::string("inplay.plt"));
    const auto after = check_written(r.host.written.back().second);
    REQUIRE(after.has_value());
    CHECK_EQ(after->current_level, std::string("C1M3"));
    CHECK_EQ(after->upgrade_points, before->upgrade_points + d.score);
    CHECK_EQ(strike_count(*after), strike_count(*before) - 1);
    // Die Dateischicht sieht den neuen Stand (erste Wurzel, 13.14).
    const auto reread = game_data::load_platoon(r.host.fs, game_data::kSlotInPlay);
    REQUIRE(reread.ok());
    CHECK_EQ(reread->current_level, std::string("C1M3"));
    // Übersicht mit dem nächsten Level, LaunchTeam meldet ihn.
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    const std::string camp_text = debug_text(reg, "campaign");
    CHECK(debug::contains_nocase(camp_text, "level: C1M3"));
    CHECK(debug::contains_nocase(camp_text, "naechster_level: C1M4"));
    CHECK(debug::contains_nocase(camp_text, "training: nein"));
    CHECK(debug::contains_nocase(camp_text, "letzter_einsatz: C1M2"));
    CHECK(debug::contains_nocase(camp_text, "ausgang: Sieg"));
    CHECK(debug::contains_nocase(camp_text, "gespeichert: inplay.plt ("));
    CHECK(debug::contains_nocase(camp_text, "plaetze: " + std::to_string(strike_count(*after)) + " belegt"));
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    CHECK_EQ(static_cast<fe::CampaignScreen*>(r.top())->page(), static_cast<int>(fe::CampaignScreen::kPageBriefing));
    REQUIRE(r.click(fe::kLaunchTeam));
    REQUIRE(r.host.selected.size() == 1);
    CHECK_EQ(r.host.selected[0].first, std::string("C1M3"));
    CHECK(!r.host.selected[0].second);
    check_ended(r, game::kFrontEndStartMission);
}

TEST("ui: frontend Niederlage und Abbruch führen ins Hauptmenü und schreiben nichts (Tabelle 3.7)") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_debrief_lost", &data);
    if (!data) REQUIRE(put_platoon(root, game_data::kSlotInPlay, campaign_platoon("C1M2")));
    Rig r(root, data, test::temp_dir("frontend_debrief_lost_saves"));
    const auto before = game_data::load_platoon(r.host.fs, game_data::kSlotInPlay);
    REQUIRE(before.ok());
    mission::MissionResult res = won_result(*before, "C1M2", -1);
    for (const mission::MissionOutcome o : {mission::MissionOutcome::Lost, mission::MissionOutcome::Aborted}) {
        res.outcome = o;
        r.host.result = res;
        // Die Wurzel legt nach Niederlage und Abbruch Modus 0 an (game/flow.cpp, 0x402bc8); kommt trotzdem Modus 1,
        // führt auch er ins Hauptmenü.
        for (const int64_t mode : {game::kFrontEndMainMenu, game::kFrontEndCampaign}) {
            r.start(mode);
            CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
            const std::string text = debug_text(reg, "campaign");
            CHECK(debug::contains_nocase(text, "letzter_einsatz: C1M2"));
            CHECK(debug::contains_nocase(
                text, o == mission::MissionOutcome::Lost ? "ausgang: Niederlage" : "ausgang: Abbruch"));
            CHECK(r.host.written.empty());
            REQUIRE(r.click(fe::kExitGame));
        }
    }
    CHECK(r.host.written.empty());
    const auto after = game_data::load_platoon(r.host.fs, game_data::kSlotInPlay);
    REQUIRE(after.ok());
    CHECK_EQ(after->current_level, before->current_level);
}

TEST("ui: frontend Nachbesprechung: Ergebnis eines anderen Levels schreibt nichts fort") {
    bool data = false;
    const std::string root = game_root("frontend_debrief_other", &data);
    const std::string saves = test::temp_dir("frontend_debrief_other_saves");
    const game_data::PlatoonFile p = campaign_platoon("C1M3");
    REQUIRE(put_platoon(saves, game_data::kSlotInPlay, p));  // erste Wurzel: Zug schon in C1M3
    Rig r(root, data, saves);
    r.host.level_span = mission::level_table();
    r.host.result = won_result(p, "C1M2", -1);  // altes Ergebnis aus C1M2
    r.start(game::kFrontEndCampaign);
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    CHECK(!static_cast<fe::CampaignScreen*>(r.top())->debriefing().has_value());
    REQUIRE(r.click(fe::kExitDebrief));
    CHECK(r.host.written.empty());
    const auto again = game_data::load_platoon(r.host.fs, game_data::kSlotInPlay);
    REQUIRE(again.ok());
    CHECK_EQ(again->current_level, std::string("C1M3"));
    CHECK_EQ(again->upgrade_points, p.upgrade_points);
}

TEST("ui: frontend Speichern unter einem Namen und Laden ergibt denselben Zug (0x25)") {
    bool data = false;
    const std::string root = game_root("frontend_loadsave", &data);
    if (!data) REQUIRE(put_platoon(root, game_data::kSlotInPlay, campaign_platoon("C1M4")));
    const std::string saves = test::temp_dir("frontend_loadsave_saves");
    game_data::PlatoonFile saved;
    {
        Rig r(root, data, saves);
        r.start(game::kFrontEndMainMenu);
        REQUIRE(r.click(fe::kContinueGame));
        REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
        REQUIRE(r.click(fe::kOverviewSave));
        REQUIRE(r.top_kind() == fe::LoadSaveScreen::kKind);
        auto* ls = static_cast<fe::LoadSaveScreen*>(r.top());
        CHECK(!r.enabled(fe::kSaveOk));
        REQUIRE(r.click(fe::kLoadSlot0 + 1));
        CHECK_EQ(ls->selection(), 1);
        REQUIRE(ls->name_box() != nullptr);
        ls->name_box()->set_text("Mein Stand");
        r.tick();
        CHECK(r.enabled(fe::kSaveOk));
        REQUIRE(r.click(fe::kSaveOk));
        REQUIRE(!r.host.written.empty());
        CHECK_EQ(r.host.written.back().first, std::string("sg1.plt"));
        const auto p = check_written(r.host.written.back().second);
        REQUIRE(p.has_value());
        CHECK_EQ(p->save_name, std::string("Mein Stand"));
        saved = *p;
        CHECK_EQ(r.top_kind(), fe::OverviewScreen::kKind);  // wie Hauptmenü mit 0: Weiterspielen
    }
    Rig r(root, data, saves);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kLoadGame));
    REQUIRE(r.top_kind() == fe::LoadSaveScreen::kKind);
    auto* ls = static_cast<fe::LoadSaveScreen*>(r.top());
    CHECK_EQ(ls->slot_text(1), std::string("Mein Stand"));
    CHECK(r.widget(fe::kLoadSlot0) == nullptr);  // leerer Platz beim Laden aus
    REQUIRE(r.click(fe::kLoadSlot0 + 1));
    r.tick();
    CHECK(r.enabled(fe::kLoadOk));
    REQUIRE(r.click(fe::kLoadOk));
    REQUIRE(!r.host.written.empty());
    CHECK_EQ(r.host.written.back().first, std::string("inplay.plt"));  // LS_LOAD_OK schreibt den laufenden Zug
    auto loaded = check_written(r.host.written.back().second);
    REQUIRE(loaded.has_value());
    loaded->created.clear();
    saved.created.clear();
    CHECK(*loaded == saved);
    CHECK_EQ(r.top_kind(), fe::OverviewScreen::kKind);
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.click(fe::kLaunchTeam));
    REQUIRE(r.host.selected.size() == 1);
    CHECK(files::iequals(r.host.selected[0].first, saved.current_level));
}

TEST("ui: frontend Besprechung aller 25 Level: Karte, Text, Zugplätze mit Grenze +0x90") {
    bool data = false;
    const std::string root = game_root("frontend_briefings", &data);
    if (!data) SKIP("RESTTA_DATA fehlt");
    const game_data::PlatoonFile base = campaign_platoon("C1M2");
    int maps = 0, texts = 0;
    for (const mission::LevelEntry& e : mission::level_table()) {
        const std::string saves = test::temp_dir(("frontend_brief_" + std::string(e.name)).c_str());
        game_data::PlatoonFile p = base;
        p.current_level = std::string(e.name);
        REQUIRE(put_platoon(saves, game_data::kSlotInPlay, p));
        Rig r(root, data, saves);
        r.host.level_span = mission::level_table();
        r.start(game::kFrontEndMainMenu);
        REQUIRE(r.click(fe::kContinueGame));
        REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
        REQUIRE(r.click(fe::kOverviewLaunch));
        if (files::iequals(e.name, "ENDGAME")) {
            // ENDGAME springt ohne Besprechung in den Einsatz (Kopf von front_end.cpp, 0x58caa8).
            REQUIRE(r.host.selected.size() == 1);
            CHECK_EQ(r.host.selected[0].first, std::string("ENDGAME"));
            continue;
        }
        REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
        auto* camp = static_cast<fe::CampaignScreen*>(r.top());
        CHECK_EQ(camp->page(), static_cast<int>(fe::CampaignScreen::kPageBriefing));
        // Belegt: alle 24 Level außer ENDGAME haben eine Karte in FrontEndTacMaps.b2d und einen Missionstext.
        const bool has_map = !camp->map_rect().empty();
        maps += has_map ? 1 : 0;
        if (!has_map) std::printf("  Karte fehlt: %s\n", std::string(e.name).c_str());
        const fe::LevelTeamLimit* lim = fe::level_team_limit(e.name);
        REQUIRE(lim != nullptr);
        CHECK_EQ(camp->strike_limit(), lim->max_units);
        CHECK_EQ(camp->strike_count(), 4);
        r.draw();
        bool briefing = false;
        for (const DrawnText& t : r.host.text_renderer.drawn) briefing = briefing || t.block;
        texts += briefing ? 1 : 0;
        const std::string counter = "4/" + std::to_string(lim->max_units);
        CHECK(r.host.text_renderer.find(counter) != nullptr);
    }
    CHECK_EQ(maps, 24);
    CHECK_EQ(texts, 24);
}

TEST("ui: frontend Spielstände der Installation byte-gleich gelesen und geschrieben") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    int n = 0;
    for (const std::string& name : fs.list("platoons")) {
        if (name.size() < 4 || !files::iequals(std::string_view(name).substr(name.size() - 4), ".plt")) continue;
        const auto bytes = fs.read_all("platoons/" + name);
        REQUIRE(bytes.has_value());
        CHECK(check_written(*bytes).has_value());
        ++n;
    }
    CHECK(n >= 2);  // inplay.plt und training.plt
}

TEST("ui: frontend Nachbesprechung liest platoon_slot 0..20 wie 36..56") {
    mission::MissionResult r;
    r.level = "C1M3";
    r.outcome = mission::MissionOutcome::Won;
    mission::SoldierResult a;
    a.platoon_slot = 36;
    a.alive = false;
    a.kills = 3;
    a.bugholes = 1;
    a.captured = 2;
    a.experience = 55;
    mission::SoldierResult b;
    b.platoon_slot = 2;  // Zählung von game/units/unit.h
    b.kills = 5;
    r.soldiers = {a, b};
    const game::CampaignResult c = fe::CampaignScreen::campaign_result(r);
    CHECK(c.won);
    CHECK(c.dead[0]);
    CHECK_EQ(c.stats[0].kills, 3);
    CHECK_EQ(c.stats[0].bugholes, 1);
    CHECK_EQ(c.stats[0].captured, 2);
    CHECK_EQ(c.stats[0].experience, 55);
    CHECK(!c.dead[2]);
    CHECK_EQ(c.stats[2].kills, 5);
    CHECK_EQ(c.retries, 0);
}

// Seit Welle 8 (w8-nachbesprechung)

namespace {

// Text eines Debug-Befehls enthält needle (ohne Groß-/Kleinschreibung).
bool debug_has(debug::Registry& reg, const char* name, std::string_view needle) {
    return debug::contains_nocase(debug_text(reg, name), needle);
}

// Typnummer zum Namen (Typkatalog der Exe-Tabelle).
int type_of(std::string_view name) {
    const game::units::TypeCatalog types{game::units::type_table()};
    const auto t = types.index_of(name);
    return t ? *t : -1;
}

// Klickt in der Waffenliste der Ausrüstung den Eintrag type an (mit UEWeaponDown weiterblättern); false ohne Treffer.
bool pick_weapon(Rig& r, fe::CampaignScreen& camp, int type) {
    for (int page = 0; page < 60; ++page) {
        for (int k = 0; k < 3; ++k)
            if (camp.weapon_list()[static_cast<size_t>(k)] == type) return r.click(fe::kEquipWeapon1 + k);
        if (!r.enabled(fe::kWeaponDown) || !r.click(fe::kWeaponDown)) return false;
    }
    return false;
}

}  // namespace

TEST("ui: frontend Sieg C1M2: Leertaste, ExitDebrief, inplay.plt mit C1M3, c5, Besprechung C1M3 (Abnahmeweg)") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_debrief_space", &data);
    if (!data) REQUIRE(put_platoon(root, game_data::kSlotInPlay, campaign_platoon("C1M2")));
    Rig r(root, data, test::temp_dir("frontend_debrief_space_saves"));
    r.host.level_span = mission::level_table();
    const auto before = game_data::load_platoon(r.host.fs, game_data::kSlotInPlay);
    REQUIRE(before.ok());
    REQUIRE(files::iequals(before->current_level, "c1m2"));
    r.host.result = won_result(*before, "C1M2", -1);
    r.start(game::kFrontEndCampaign);
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    REQUIRE(camp->debriefing().has_value());
    r.tick();
    CHECK(debug_has(reg, "campaign", "seite: Nachbesprechung"));
    CHECK(debug_has(reg, "campaign", "weiter: key Space"));
    CHECK(debug_has(reg, "frontend", "aufruestungen: aus"));
    // key Space: Zählung übersprungen, ExitDebrief sofort frei.
    r.key(Key::Space);
    CHECK_EQ(camp->debrief_state(), 2);
    REQUIRE(r.widget(fe::kExitDebrief) != nullptr);
    CHECK(debug_has(reg, "campaign", "weiter: ExitDebrief"));
    REQUIRE(r.click(fe::kExitDebrief));
    // inplay.plt mit C1M3, byte-gleich gelesen und neu geschrieben.
    REQUIRE(!r.host.written.empty());
    CHECK_EQ(r.host.written.back().first, std::string("inplay.plt"));
    const auto after = check_written(r.host.written.back().second);
    REQUIRE(after.has_value());
    CHECK_EQ(after->current_level, std::string("C1M3"));
    const auto reread = game_data::load_platoon(r.host.fs, game_data::kSlotInPlay);
    REQUIRE(reread.ok());
    CHECK(*reread == *after);
    // Übersicht 0x27 mit C1M3, weiter mit c5.
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    CHECK(debug_has(reg, "campaign", "seite: Übersicht"));
    CHECK(debug_has(reg, "campaign", "weiter: c5"));
    CHECK(debug_has(reg, "campaign", "zuletzt_geschrieben: inplay.plt"));
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    camp = static_cast<fe::CampaignScreen*>(r.top());
    CHECK_EQ(camp->page(), static_cast<int>(fe::CampaignScreen::kPageBriefing));
    r.tick();
    CHECK(debug_has(reg, "campaign", "seite: Besprechung"));
    CHECK(debug_has(reg, "frontend", "level: C1M3"));
    if (data) {
        // Karte tacmap_c1m3 und Text aus missions/c1m3 (Bild der Integration: Besprechung C1M3).
        CHECK(!camp->map_rect().empty());
        r.draw();
        bool block = false;
        for (const DrawnText& t : r.host.text_renderer.drawn) block = block || t.block;
        CHECK(block);
        CHECK(debug_has(reg, "frontend", "karte: tacmap_C1M3"));
        // C1M3 hat keine Pflichtausrüstung; LaunchTeam frei.
        CHECK(camp->launch_check().ok);
        CHECK(debug_has(reg, "campaign", "weiter: LaunchTeam"));
    }
    REQUIRE(r.click(fe::kLaunchTeam));
    REQUIRE(r.host.selected.size() == 1);
    CHECK_EQ(r.host.selected[0].first, std::string("C1M3"));
}

TEST("ui: frontend Ausrüstung C1M1C: ohne Pflichtwaffe kein Start, Fanggewehr steht danach im Zug") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_equip_c1m1c", &data);
    if (!data) SKIP("RESTTA_DATA fehlt (st_db_attr.txt, interface.txt)");
    Rig r(root, data, test::temp_dir("frontend_equip_c1m1c_saves"));
    r.host.level_span = mission::level_table();
    r.host.persist = false;
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kTraining));
    REQUIRE(r.click(fe::kTraining4));  // TR_4: Vorlage 2, C1M1C (0x58c1a4)
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    CHECK(debug_has(reg, "frontend", "level: C1M1C"));
    // Pflicht von C1M1C: zwei Raketenwerfer, ein Fanggewehr; Johnny allein trägt keins davon.
    const int capture = type_of("ST_UNIT_TYPE_WEAPON_SPECIMENCAPTURE_0");
    const int missile = type_of("ST_UNIT_TYPE_WEAPON_MISSILE_0");
    REQUIRE(capture >= 0);
    REQUIRE(missile >= 0);
    CHECK(!camp->launch_check().ok);
    CHECK(!r.enabled(fe::kLaunchTeam));
    auto missing = [&](int t) {
        for (const int m : camp->launch_check().missing)
            if (m == t) return true;
        return false;
    };
    CHECK(missing(capture));
    CHECK(missing(missile));
    CHECK(debug_has(reg, "frontend", "pflicht: fehlt"));
    CHECK(debug_has(reg, "frontend", "start: gesperrt"));
    // Ausrüstung: C1M1C ist nicht gesperrt (0x528870).
    REQUIRE(r.enabled(fe::kUnitEquip));
    REQUIRE(r.click(fe::kUnitEquip));
    CHECK_EQ(camp->page(), static_cast<int>(fe::CampaignScreen::kPageEquip));
    CHECK_EQ(camp->selected_slot(), 36);
    REQUIRE(pick_weapon(r, *camp, capture));
    CHECK_EQ(camp->picked_item(), capture);
    REQUIRE(r.click(fe::kEquipSlot1));  // eqi1 = +0x88
    CHECK_EQ(camp->picked_item(), -1);
    // Im Zug: Platz 36 trägt das Fanggewehr auf dem ersten Waffenplatz.
    REQUIRE(r.click(fe::kMissionBriefing));
    CHECK(!missing(capture));
    CHECK(missing(missile));  // Raketenwerfer brauchen weitere Soldaten (Platoon Setup, nicht nachgebaut)
    CHECK(!r.enabled(fe::kLaunchTeam));
    REQUIRE(r.click(fe::kUnitEquip));
    CHECK(debug_has(reg, "frontend", "ausruestung: Platz 36"));
    CHECK(debug_has(reg, "frontend", "Waffen ST_UNIT_TYPE_WEAPON_SPECIMENCAPTURE_0"));
}

TEST("ui: frontend Ausrüstung C1M2: Granatwerfer ablegen gibt den Start frei, der Zug trägt ihn") {
    bool data = false;
    const std::string root = game_root("frontend_equip_c1m2", &data);
    if (!data) SKIP("RESTTA_DATA fehlt (st_db_attr.txt, interface.txt, inplay.plt)");
    const std::string saves = test::temp_dir("frontend_equip_c1m2_saves");
    auto inplay = game_data::load_platoon(files::FileSystem(root), game_data::kSlotInPlay);
    REQUIRE(inplay.ok());
    REQUIRE(files::iequals(inplay->current_level, "c1m2"));
    const int grenade = type_of("ST_UNIT_TYPE_WEAPON_GRENADE_0");
    const int grenade1 = type_of("ST_UNIT_TYPE_WEAPON_GRENADE_1");
    REQUIRE(grenade >= 0);
    // Granatwerfer aus dem Strike Team nehmen: Pflicht von c1m2 ("GRENADE_0 1") nicht erfüllt.
    game_data::PlatoonFile p = *inplay;
    int carrier = -1;
    for (int slot = 36; slot <= 53; ++slot) {
        auto& u = p.units[static_cast<size_t>(slot)];
        if (!u) continue;
        for (size_t k = 3; k < 7; ++k)
            if (u->type_names[k] == "ST_UNIT_TYPE_WEAPON_GRENADE_0" ||
                u->type_names[k] == "ST_UNIT_TYPE_WEAPON_GRENADE_1") {
                u->type_names[k] = std::string(game_data::kNoTypeName);
                if (carrier < 0) carrier = slot;
            }
    }
    REQUIRE(carrier >= 36);
    REQUIRE(put_platoon(saves, game_data::kSlotInPlay, p));
    Rig r(root, data, saves);
    r.host.level_span = mission::level_table();
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kContinueGame));
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    CHECK(!camp->launch_check().ok);
    CHECK(!r.enabled(fe::kLaunchTeam));
    // Soldat wählen (s<n>), Ausrüstung, Granatwerfer auf eqi1.
    REQUIRE(r.click(fe::kUnitEquip));
    REQUIRE(r.click(fe::kStrikeSlot1 + (carrier - 36)) || camp->selected_slot() == carrier);
    CHECK_EQ(camp->selected_slot(), carrier);
    REQUIRE(pick_weapon(r, *camp, grenade) || pick_weapon(r, *camp, grenade1));
    REQUIRE(r.click(fe::kEquipSlot1));
    CHECK(camp->launch_check().ok);
    REQUIRE(r.click(fe::kMissionBriefing));
    CHECK(r.enabled(fe::kLaunchTeam));
    REQUIRE(r.click(fe::kLaunchTeam));
    REQUIRE(r.host.selected.size() == 1);
    CHECK_EQ(r.host.selected[0].first, std::string("C1M2"));
    // LaunchTeam schreibt den Zug (fn_4afa00): der Granatwerfer steht auf +0x88 des Soldaten.
    REQUIRE(!r.host.written.empty());
    CHECK_EQ(r.host.written.back().first, std::string("inplay.plt"));
    const auto launched = check_written(r.host.written.back().second);
    REQUIRE(launched.has_value());
    const auto& u = launched->units[static_cast<size_t>(carrier)];
    REQUIRE(u.has_value());
    CHECK(u->type_names[3] == "ST_UNIT_TYPE_WEAPON_GRENADE_0" || u->type_names[3] == "ST_UNIT_TYPE_WEAPON_GRENADE_1");
}

namespace {

// Hauptmenü, Weiter, Übersicht, Besprechung: der Bildschirm der Kampagne (nullptr, wenn einer der Schritte scheitert).
fe::CampaignScreen* continue_to_briefing(Rig& r) {
    r.host.level_span = mission::level_table();
    r.start(game::kFrontEndMainMenu);
    if (!r.click(fe::kContinueGame) || !r.click(fe::kOverviewLaunch) || r.top_kind() != fe::CampaignScreen::kKind)
        return nullptr;
    return static_cast<fe::CampaignScreen*>(r.top());
}

// Klickziel item:NAME (Route): der Knopf mit dem Symbol; Waffen blättert die Liste ins Bild.
void check_item_targets(const debug::Registry& reg, Rig& r, const fe::CampaignScreen* camp) {
    std::string err;
    bool known = false;
    const auto scout = reg.resolve_target("item:SUIT_SCOUT_2", err, known);
    CHECK(known);
    REQUIRE(scout.has_value());
    const auto* eqs2 = static_cast<const ui::Widget*>(r.widget(fe::kEquipSuit1 + 1));
    REQUIRE(eqs2 != nullptr);
    const ui::RectF box = eqs2->screen_rect();
    CHECK_EQ(scout->x, static_cast<int>((box.x0 + box.x1) * 0.5f));
    CHECK_EQ(scout->y, static_cast<int>((box.y0 + box.y1) * 0.5f));
    CHECK(reg.resolve_target("item:SUIT_MARAUDER_2", err, known).has_value());
    const int missile = type_of("ST_UNIT_TYPE_WEAPON_MISSILE_0");
    const auto where = reg.resolve_target("item:WEAPON_MISSILE_0", err, known);
    REQUIRE(where.has_value());
    CHECK(camp->weapon_list()[0] == missile || camp->weapon_list()[1] == missile || camp->weapon_list()[2] == missile);
    CHECK(!reg.resolve_target("item:SUIT_COMMAND_2", err, known).has_value());  // Rang 2 trägt ihn nicht
    CHECK(err.find("steht in keiner Liste") != std::string::npos);
}

}  // namespace

TEST("ui: frontend Ausrüstung C1M7: Anzüge nach Rang, Geschlecht und Kapitel, Klick auf eqs legt den Anzug an") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_equip_suit", &data);
    if (!data) SKIP("RESTTA_DATA fehlt (st_db_attr.txt, interface.txt, inplay.plt)");
    const std::string saves = test::temp_dir("frontend_equip_suit_saves");
    auto inplay = game_data::load_platoon(files::FileSystem(root), game_data::kSlotInPlay);
    REQUIRE(inplay.ok());
    game_data::PlatoonFile p = *inplay;
    p.current_level = "C1M7";
    REQUIRE(put_platoon(saves, game_data::kSlotInPlay, p));
    Rig r(root, data, saves);
    fe::CampaignScreen* camp = continue_to_briefing(r);
    REQUIRE(camp != nullptr);
    REQUIRE(r.click(fe::kUnitEquip));
    auto suits = [&] { return camp->suit_list(); };
    // Platz 36 (Johnny, Rang 4, männlich): im ersten Kapitel nur Klasse 2 aus der Zeile des Rangs 4 (98 bis 95):
    // Command 2.
    CHECK_EQ(camp->selected_slot(), 36);
    CHECK_EQ(suits()[0], type_of("ST_UNIT_TYPE_SUIT_COMMAND_2"));
    CHECK_EQ(suits()[1], -1);
    CHECK(r.enabled(fe::kEquipSuit1));
    CHECK(!r.enabled(fe::kEquipSuit1 + 1));
    // Platz 37 (Joey, Rang 2, männlich): Marauder 2 und Scout 2 in Typreihenfolge.
    REQUIRE(r.click(fe::kStrikeSlot1 + 1));
    CHECK_EQ(camp->selected_slot(), 37);
    CHECK_EQ(suits()[0], type_of("ST_UNIT_TYPE_SUIT_MARAUDER_2"));
    CHECK_EQ(suits()[1], type_of("ST_UNIT_TYPE_SUIT_SCOUT_2"));
    CHECK_EQ(suits()[2], -1);
    // Platz 38 (Margaret, Rang 1, weiblich): die weiblichen Fassungen.
    REQUIRE(r.click(fe::kStrikeSlot1 + 2));
    CHECK_EQ(suits()[0], type_of("ST_UNIT_TYPE_SUIT_MARAUDER_2_FEM"));
    CHECK_EQ(suits()[1], type_of("ST_UNIT_TYPE_SUIT_SCOUT_2_FEM"));
    // Platz 39 (Ophelia, Rang 0): kein Anzug erlaubt.
    REQUIRE(r.click(fe::kStrikeSlot1 + 3));
    CHECK_EQ(suits()[0], -1);
    CHECK(!r.enabled(fe::kEquipSuit1));
    // Joey legt den Scout-Anzug an: der Anzug steht im Zug, der Typ des Soldaten ist der Anzug.
    REQUIRE(r.click(fe::kStrikeSlot1 + 1));
    REQUIRE(r.click(fe::kEquipSuit1 + 1));
    CHECK(debug_has(reg, "frontend", "anzug: ST_UNIT_TYPE_SUIT_SCOUT_2 (Rang 2)"));
    check_item_targets(reg, r, camp);
    // Ein Klick auf einen Knopf ohne Anzug ändert nichts.
    REQUIRE(r.click(fe::kEquipSuit1 + 4) || true);
    CHECK(debug_has(reg, "frontend", "anzug: ST_UNIT_TYPE_SUIT_SCOUT_2 (Rang 2)"));
}

TEST("ui: frontend Nachbesprechung zeichnet Medaille, Beförderung und Aufrüstungen (C1M3, erfundener Zug)") {
    bool data = false;
    const std::string root = game_root("frontend_debrief_medal", &data);
    const std::string saves = test::temp_dir("frontend_debrief_medal_saves");
    game_data::PlatoonFile p = campaign_platoon("C1M3");
    p.upgrade_points = 500;
    REQUIRE(put_platoon(saves, game_data::kSlotInPlay, p));
    Rig r(root, data, saves);
    r.host.level_span = mission::level_table();
    r.host.result = won_result(p, "C1M3", -1);
    r.start(game::kFrontEndCampaign);
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    REQUIRE(camp->debriefing().has_value());
    // C1M3 verleiht Medaille 0 an alle Überlebenden (0x51fad0): Ton 0x3d nach Zählen und Pause.
    const size_t n = r.host.effects.size();
    for (int i = 0; i < 61 + 45 + 15 + 2; ++i) r.tick();
    CHECK_EQ(camp->tally().step(), static_cast<int>(game::DebriefTally::kMedal));
    CHECK_EQ(camp->tally().medal(), 0);
    bool medal = false;
    for (size_t i = n; i < r.host.effects.size(); ++i) medal = medal || r.host.effects[i] == game::kEffectMedal;
    CHECK(medal);
    // Zustand 2 mit Aufrüstungen (nach C1M3 erlaubt): UG0 sichtbar, Kauf zieht die Kosten ab.
    r.key(Key::Escape);
    REQUIRE(camp->debrief_state() == 2);
    CHECK(camp->tally().upgrades());
    const int up_before = camp->debriefing()->after.upgrade_points;
    if (data) REQUIRE(r.widget(fe::kUpgrade0) != nullptr);  // echte Upgrades mit UG0 bis UG13
    if (r.widget(fe::kUpgrade0)) {
        REQUIRE(r.click(fe::kUpgrade0));
        CHECK_EQ(camp->debriefing()->after.upgrade_points, up_before - game::units::upgrade_table()[0].cost);
        r.draw();
        REQUIRE(r.click(fe::kExitDebrief));
        REQUIRE(!r.host.written.empty());
        const auto after = check_written(r.host.written.back().second);
        REQUIRE(after.has_value());
        CHECK_EQ(after->upgrade_points, up_before - game::units::upgrade_table()[0].cost);
        CHECK_EQ(after->current_level, std::string("C1M4"));
        REQUIRE(after->upgrades.size() == 1);
    } else {
        // Ohne Rahmen Upgrades (erfundene Interface.b2d ohne UG-Knöpfe) nur der Ausgang.
        REQUIRE(r.click(fe::kExitDebrief));
    }
}

// Seit Welle 9 (w9-kampagne)

namespace {

// Ziehen mit der linken Taste von der Mitte des Widgets from zur Mitte des Widgets to (Platoon Setup, 0x824..0x826).
bool drag(Rig& r, int from, int to) {
    const ui::Widget* a = r.widget(from);
    const ui::Widget* b = r.widget(to);
    if (!a || !b) return false;
    const ui::RectF ra = a->screen_rect(), rb = b->screen_rect();
    r.move(static_cast<int>((ra.x0 + ra.x1) / 2), static_cast<int>((ra.y0 + ra.y1) / 2));
    r.button(true);
    r.tick();
    r.move(static_cast<int>((rb.x0 + rb.x1) / 2), static_cast<int>((rb.y0 + rb.y1) / 2));
    r.tick();
    r.button(false);
    r.tick();
    r.tick();
    return true;
}

fe::CampaignScreen* campaign_top(Rig& r) {
    return r.top_kind() == fe::CampaignScreen::kKind ? static_cast<fe::CampaignScreen*>(r.top()) : nullptr;
}

// Von der Übersicht in die Besprechung, bei Bedarf AutoSelect, LaunchTeam. true, wenn der Einsatz level gewählt ist.
bool launch_from_overview(Rig& r, std::string_view level) {
    if (r.top_kind() != fe::OverviewScreen::kKind || !r.click(fe::kOverviewLaunch)) return false;
    fe::CampaignScreen* camp = campaign_top(r);
    if (!camp || camp->page() != fe::CampaignScreen::kPageBriefing || camp->map_rect().empty()) return false;
    if (!r.click(fe::kAutoSelect)) return false;
    if (!camp->launch_check().ok || !r.enabled(fe::kLaunchTeam) || camp->strike_count() == 0) return false;
    return r.click(fe::kLaunchTeam) && r.host.selected.size() == 1 && r.host.selected[0].first == level &&
           !r.host.selected[0].second;
}

}  // namespace

TEST("ui: frontend Platoon Setup: Reserve, Soldatenblatt, Ziehen, AutoSelect, ExitCampaign verwirft (Daten)") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_setup", &data);
    if (!data) SKIP("RESTTA_DATA fehlt (Interface.b2d, common.b2d, interface.txt)");
    Rig r(root, data, test::temp_dir("frontend_setup_saves"));
    r.host.level_span = mission::level_table();
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kNewGame));
    auto* np = static_cast<fe::NewPlatoonScreen*>(r.top());
    np->lieutenant_box()->set_text("cd");
    CHECK_EQ(np->insignia(), 0);
    REQUIRE(r.click(fe::kNpPlatoonLeft));  // im Kreis auf 8, der Zugname folgt
    CHECK_EQ(np->insignia(), 8);
    CHECK_EQ(np->platoon_box()->text(),
             std::string(r.host.locale_table.line(fe::NewPlatoonScreen::kLinePlatoonNameBase, 8)).substr(0, 14));
    REQUIRE(r.click(fe::kNpPlatoonRight));
    r.draw();  // Abzeichen, Begrüßung und Überschriften
    REQUIRE(r.click(fe::kNpOk));
    REQUIRE(r.click(fe::kOverviewLaunch));
    fe::CampaignScreen* camp = campaign_top(r);
    REQUIRE(camp != nullptr);
    CHECK_EQ(camp->selected_slot(), 36);  // der Leutnant
    REQUIRE(r.click(fe::kUnitDescription));
    CHECK_EQ(camp->page(), static_cast<int>(fe::CampaignScreen::kPagePlatoon));
    const int reserve = camp->roster_count();
    CHECK(reserve > 0);
    CHECK(camp->roster_slots()[0].used);
    CHECK(!camp->roster_slots()[0].icon.empty());
    // Soldatenblatt links, Reserve rechts: beide überlappen nicht.
    CHECK_NEAR(camp->page_frame().root->rect.x0, 0.0, 0.01);
    CHECK(camp->roster().root->rect.x0 > 200.0f);
    r.draw();
    bool name = false;
    for (const DrawnText& t : r.host.text_renderer.drawn) name = name || t.text.find("cd") != std::string::npos;
    CHECK(name);
    CHECK(debug_has(reg, "frontend", "seite: 3 (Platoon Setup)"));
    // Ziehen: ein Reservist auf den zweiten Platz des Strike Teams.
    REQUIRE(drag(r, fe::kRosterSlot1, fe::kStrikeSlot1 + 1));
    CHECK_EQ(camp->strike_count(), 2);
    CHECK_EQ(camp->roster_count(), reserve - 1);
    // Die Auswahl hängt am gezogenen Soldaten.
    CHECK_EQ(camp->selected_slot(), 37);
    // Kasten der Leiste (slot_list_draw_529020): C1M2 verlangt zwei Raketen- und einen Granatwerfer.
    REQUIRE(camp->required().size() == 2);
    for (const auto& q : camp->required()) CHECK(!q.reached);
    // AutoSelect füllt auf 12 und gibt den Start frei.
    REQUIRE(r.click(fe::kAutoSelect));
    CHECK_EQ(camp->strike_count(), 12);
    CHECK(camp->launch_check().ok);
    for (const auto& q : camp->required()) {
        CHECK(q.reached);
        CHECK_EQ(q.have, q.need);
    }
    const ui::RecordingCanvas drawn = r.draw();
    int grey = 0;
    for (const DrawnText& t : r.host.text_renderer.drawn)
        grey += t.text.rfind("2/2 ", 0) == 0 || t.text.rfind("1/1 ", 0) == 0 ? 1 : 0;
    CHECK_EQ(grey, 2);
    // Ausrüstung mit Reserve daneben.
    REQUIRE(r.click(fe::kUnitEquip));
    CHECK_NEAR(camp->page_frame().root->rect.x0, 0.0, 0.01);
    CHECK_EQ(camp->roster_count(), 1 + reserve - 12);
    r.draw();
    // ExitCampaign verwirft: wieder nur der Leutnant im Strike Team.
    REQUIRE(r.click(fe::kExitCampaign));
    REQUIRE(r.click(fe::kOverviewLaunch));
    camp = campaign_top(r);
    REQUIRE(camp != nullptr);
    CHECK_EQ(camp->strike_count(), 1);
    CHECK(!camp->launch_check().ok);
}

TEST("ui: frontend Kampagne von vorn: C1M2 bis C1M7 und C2M1, Speichern und Laden nach C1M3 (Daten)") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_chain", &data);
    if (!data) SKIP("RESTTA_DATA fehlt (Interface.b2d, interface.txt, Missionstexte)");
    const std::string saves = test::temp_dir("frontend_chain_saves");
    // Hauptmenü, neue Kampagne, C1M2.
    {
        Rig r(root, data, saves);
        r.host.level_span = mission::level_table();
        r.start(game::kFrontEndMainMenu);
        REQUIRE(r.click(fe::kNewGame));
        static_cast<fe::NewPlatoonScreen*>(r.top())->lieutenant_box()->set_text("cd");
        r.tick();
        REQUIRE(r.click(fe::kNpOk));
        REQUIRE(launch_from_overview(r, "C1M2"));
        check_ended(r, game::kFrontEndStartMission);
    }
    const char* levels[] = {"C1M2", "C1M3", "C1M4", "C1M5", "C1M6", "C1M7", "C2M1"};
    for (int i = 0; i + 1 < 7; ++i) {
        // Der Einsatz endet mit einem Sieg: Modus 1 mit inplay.plt vom Start, ein Soldat ist gefallen.
        Rig r(root, data, saves);
        r.host.level_span = mission::level_table();
        const auto before = game_data::load_platoon(r.host.fs, game_data::kSlotInPlay);
        REQUIRE(before.ok());
        REQUIRE(files::iequals(before->current_level, levels[i]));
        r.host.result = won_result(*before, levels[i], 38);
        r.start(game::kFrontEndCampaign);
        fe::CampaignScreen* camp = campaign_top(r);
        REQUIRE(camp != nullptr);
        REQUIRE(camp->debriefing().has_value());
        CHECK_EQ(camp->debriefing()->fallen, 1);
        r.draw();
        r.key(Key::Space);
        REQUIRE(r.click(fe::kExitDebrief));
        REQUIRE(!r.host.written.empty());
        CHECK_EQ(r.host.written.back().first, std::string("inplay.plt"));
        const auto after = check_written(r.host.written.back().second);
        REQUIRE(after.has_value());
        CHECK(files::iequals(after->current_level, levels[i + 1]));
        REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
        if (std::string_view(levels[i]) == "C1M3") {
            // Speichern auf Platz 1, zurück ins Hauptmenü, Laden: weiter mit C1M4.
            REQUIRE(r.click(fe::kOverviewSave));
            REQUIRE(r.click(fe::kLoadSlot0 + 1));
            REQUIRE(r.click(fe::kSaveOk));
            CHECK_EQ(r.host.written.back().first, std::string("sg1.plt"));
            const auto saved = check_written(r.host.written.back().second);
            REQUIRE(saved.has_value());
            CHECK(files::iequals(saved->current_level, "C1M4"));
            REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
            REQUIRE(r.click(fe::kOverviewBack));
            REQUIRE(r.click(fe::kLoadGame));
            REQUIRE(r.click(fe::kLoadSlot0 + 1));
            REQUIRE(r.click(fe::kLoadOk));
            REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
            CHECK(debug_has(reg, "campaign", "level: C1M4"));
            CHECK_EQ(r.host.written.back().first, std::string("inplay.plt"));
        }
        // Übersicht und Besprechung des nächsten Levels, Start mit AutoSelect.
        REQUIRE(launch_from_overview(r, levels[i + 1]));
    }
    // Die gespeicherte Datei bleibt auf dem Stand nach C1M3.
    const auto sg1 = game_data::load_platoon(files::FileSystem(saves), 1);
    REQUIRE(sg1.ok());
    CHECK(files::iequals(sg1->current_level, "C1M4"));
}

// Seit Welle 10 (w10-frontend)

namespace {

// Das Porträt (face, lit), wie es gezeichnet sein muss: 64x64 mit der ganzen Textur in Weiß an (x, y) (0x4aebb0).
struct Portrait {
    int face;
    bool lit;
    float x, y;
};

bool portrait_drawn(Rig& r, const ui::RecordingCanvas& c, const Portrait& p) {
    const std::string_view path = game::units::face_image(p.face, p.lit);
    if (path.empty()) return false;
    const ui::DrawCall* q = quad_with(c, r.host.image(path), ui::RectF::xywh(p.x, p.y, 64, 64));
    return q != nullptr && q->uv == ui::RectF{0, 0, 1, 1} && q->colour == 0xffffffffu;
}

// Lage des Bildes id im Rahmen frame der Interface.b2d des Laufs (echt oder erfunden).
ui::RectF bitmap_at(Rig& r, int frame, int id) {
    auto doc = assets::load_b2d(r.host.fs, fe::kInterfaceB2d);
    REQUIRE(doc.ok());
    const assets::B2dFrame* f = doc->find_frame(fe::frame_list()[static_cast<size_t>(frame)].name);
    REQUIRE(f != nullptr);
    const assets::B2dBitmap* b = f->find_id(id);
    REQUIRE(b != nullptr);
    return fe::parts::bitmap_rect(b);
}

// Erfundene Namensdatei: alle Vorlagennamen "V<Adresse>", Rekruten "R<i> N<j>" bzw. "W<i> N<j>".
std::string fake_name_file() {
    std::string out = "[preset]\n";
    for (const game::units::PresetUnit& e : game::units::template_units()) {
        if (!e.used()) continue;
        char key[16];
        std::snprintf(key, sizeof key, "0x%x", e.name.source);
        out += std::string(key) + "=V" + std::to_string(e.name.source) + "\n";
    }
    const std::pair<std::string_view, char> tables[] = {{game::units::kNameSectionFirstMale, 'R'},
                                                        {game::units::kNameSectionLastMale, 'N'},
                                                        {game::units::kNameSectionFirstFemale, 'W'},
                                                        {game::units::kNameSectionLastFemale, 'N'}};
    for (const auto& [section, letter] : tables) {
        out += "[" + std::string(section) + "]\n";
        for (int i = 0; i < 79; ++i)
            out += "line" + std::to_string(i) + "=" + std::string(1, letter) + std::to_string(i) + "\n";
    }
    return out;
}

}  // namespace

TEST("ui: frontend Gesicht des Leutnants: Bild 2, NP_NameLeft/Right im Kreis 2..0x13 (0x526d40)") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_face_new", &data);
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kNewGame));
    auto* np = static_cast<fe::NewPlatoonScreen*>(r.top());
    CHECK_EQ(np->face(), 2);
    const ui::RectF o = np->frame().root->screen_rect();
    const ui::RectF at = bitmap_at(r, fe::kFrameNewPlatoon, 2);
    CHECK(portrait_drawn(r, r.draw(), {2, false, o.x0 + at.x0, o.y0 + at.y0}));
    CHECK(debug_has(reg, "frontend", "gesicht: 2 Common/ProfileIcons/Male/PIML_0.ppm (Textur)"));
    REQUIRE(r.click(fe::kNpNameLeft));  // unter 2 auf 0x13
    CHECK_EQ(np->face(), 0x13);
    CHECK(portrait_drawn(r, r.draw(), {0x13, false, o.x0 + at.x0, o.y0 + at.y0}));
    REQUIRE(r.click(fe::kNpNameRight));
    CHECK_EQ(np->face(), 2);
    for (int i = 0; i < 13; ++i) REQUIRE(r.click(fe::kNpNameRight));
    CHECK_EQ(np->face(), 15);  // erstes weibliches Gesicht
    CHECK(portrait_drawn(r, r.draw(), {15, false, o.x0 + at.x0, o.y0 + at.y0}));
    np->platoon_box()->set_text("ab");  // ohne Locale ist die Vorgabe des Abzeichens leer
    np->lieutenant_box()->set_text("cd");
    r.tick();
    REQUIRE(r.click(fe::kNpOk));
    REQUIRE(!r.host.written.empty());
    const auto p = check_written(r.host.written[0].second);
    REQUIRE(p.has_value());
    CHECK_EQ(p->profile, 15);
    REQUIRE(p->units[36].has_value());
    CHECK_EQ(p->units[36]->ints_a[4], 15);
    CHECK_EQ(p->units[36]->type_names[0], std::string("ST_UNIT_TYPE_TERRAN_MI_0_FEM"));
}

TEST("ui: frontend Soldatenblatt zeigt das Gesicht an Bild 401, mit Anzug hervorgehoben (Daten)") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_face_sheet", &data);
    if (!data) SKIP("RESTTA_DATA fehlt (Rahmen UnitDescription)");
    const std::string saves = test::temp_dir("frontend_face_sheet_saves");
    game_data::PlatoonFile p = campaign_platoon("C1M2");
    p.units[36]->ints_a[4] = 4;
    p.units[0]->ints_a[4] = 23;
    p.units[0]->type_names[1] = "ST_UNIT_TYPE_SUIT_MARAUDER_0";  // Anzug
    REQUIRE(put_platoon(saves, game_data::kSlotInPlay, p));
    Rig r(root, data, saves);
    r.host.level_span = mission::level_table();
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kContinueGame));
    REQUIRE(r.click(fe::kOverviewLaunch));
    fe::CampaignScreen* camp = campaign_top(r);
    REQUIRE(camp != nullptr);
    REQUIRE(r.click(fe::kUnitDescription));
    const ui::RectF o = camp->page_frame().root->screen_rect();
    const ui::RectF at = bitmap_at(r, fe::kFrameUnitDescription, 401);
    REQUIRE(r.click(fe::kStrikeSlot1));  // Platz 36
    CHECK(portrait_drawn(r, r.draw(), {4, false, o.x0 + at.x0, o.y0 + at.y0}));
    CHECK(debug_has(reg, "frontend", "gesicht: 4 Common/ProfileIcons/Male/PIML_2.ppm (Textur)"));
    REQUIRE(r.click(fe::kRosterSlot1));  // Platz 0, mit Anzug
    CHECK(portrait_drawn(r, r.draw(), {23, true, o.x0 + at.x0, o.y0 + at.y0}));
    CHECK(debug_has(reg, "frontend", "gesicht: 23 Common/ProfileIcons/Male/PIM_1_H.ppm (Textur)"));
}

TEST("ui: frontend Nachbesprechung zeigt das Gesicht des gezählten Soldaten an Bild 20 (0x51f080)") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_face_debrief", &data);
    const std::string saves = test::temp_dir("frontend_face_debrief_saves");
    game_data::PlatoonFile p = campaign_platoon("C1M2");
    p.units[36]->ints_a[4] = 7;
    REQUIRE(put_platoon(saves, game_data::kSlotInPlay, p));
    Rig r(root, data, saves);
    r.host.level_span = mission::level_table();
    r.host.result = won_result(p, "C1M2", -1);
    r.start(game::kFrontEndCampaign);
    fe::CampaignScreen* camp = campaign_top(r);
    REQUIRE(camp != nullptr);
    for (int i = 0; i < 90 && camp->result_slot() != 0; ++i) r.tick();
    REQUIRE(camp->result_slot() == 0);
    REQUIRE(camp->results_frame().root != nullptr);
    const ui::RectF o = camp->results_frame().root->screen_rect();
    const ui::RectF at = bitmap_at(r, fe::kFrameMissionResults, 20);
    CHECK(portrait_drawn(r, r.draw(), {7, false, o.x0 + at.x0, o.y0 + at.y0}));
    CHECK(debug_has(reg, "frontend", "gesicht: 7 "));
}

TEST("ui: frontend Reservisten und Rekruten heißen wie in der Namensdatei (13.10)") {
    debug::Registry reg;
    const ActiveRegistry active(reg);
    bool data = false;
    const std::string root = game_root("frontend_names", &data);
    const std::string saves = test::temp_dir("frontend_names_saves");
    REQUIRE(files::FileSystem(saves).write_text(game::units::kNameFile, fake_name_file()));
    {
        Rig r(root, data, saves);
        r.host.level_span = mission::level_table();
        r.start(game::kFrontEndMainMenu);
        CHECK(debug_has(reg, "frontend", "namensdatei: gelesen"));
        REQUIRE(r.click(fe::kNewGame));
        auto* np = static_cast<fe::NewPlatoonScreen*>(r.top());
        np->platoon_box()->set_text("ab");  // ohne Locale ist die Vorgabe des Abzeichens leer
        np->lieutenant_box()->set_text("cd");
        r.tick();
        REQUIRE(r.click(fe::kNpOk));
        REQUIRE(!r.host.written.empty());
        const auto p = check_written(r.host.written[0].second);
        REQUIRE(p.has_value());
        for (int slot = 0; slot < 18; ++slot) {
            const auto& unit = p->units[static_cast<size_t>(slot)];
            REQUIRE(unit.has_value());
            CHECK_EQ(unit->name,
                     "V" + std::to_string(game::units::template_units()[static_cast<size_t>(slot)].name.source));
        }
    }
    // Nachschub nach C1M3: Vor- und Nachname aus den Tabellen des Geschlechts.
    game_data::PlatoonFile p = campaign_platoon("C1M3");
    REQUIRE(put_platoon(saves, game_data::kSlotInPlay, p));
    Rig r(root, data, saves);
    r.host.level_span = mission::level_table();
    r.host.result = won_result(p, "C1M3", -1);
    r.start(game::kFrontEndCampaign);
    fe::CampaignScreen* camp = campaign_top(r);
    REQUIRE(camp != nullptr);
    REQUIRE(camp->debriefing().has_value());
    CHECK_EQ(camp->debriefing()->recruits, 6);
    int named = 0;
    for (int slot = 0; slot < 36; ++slot) {
        const auto& unit = camp->debriefing()->after.units[static_cast<size_t>(slot)];
        if (!unit || p.units[static_cast<size_t>(slot)]) continue;
        const char first = game::units::face_is_female(unit->ints_a[4]) ? 'W' : 'R';
        named += unit->name.front() == first && unit->name.find(" N") != std::string::npos ? 1 : 0;
    }
    CHECK_EQ(named, 6);
}

TEST("ui: frontend Speichern ändert den laufenden Zug nicht, der Zugname bleibt nach dem Laden (0x525b70)") {
    bool data = false;
    const std::string root = game_root("frontend_name_after_load", &data);
    const std::string saves = test::temp_dir("frontend_name_after_load_saves");
    REQUIRE(put_platoon(saves, game_data::kSlotInPlay, campaign_platoon("C1M4")));
    {
        Rig r(root, data, saves);
        r.host.level_span = mission::level_table();
        r.start(game::kFrontEndMainMenu);
        REQUIRE(r.click(fe::kContinueGame));
        REQUIRE(r.click(fe::kOverviewSave));
        REQUIRE(r.click(fe::kLoadSlot0 + 1));
        static_cast<fe::LoadSaveScreen*>(r.top())->name_box()->set_text("c1m4");
        r.tick();
        REQUIRE(r.click(fe::kSaveOk));
        const auto slot = check_written(r.host.written.back().second);
        REQUIRE(slot.has_value());
        CHECK_EQ(slot->save_name, std::string("c1m4"));
        CHECK_EQ(slot->platoon_name, std::string("Alpha"));
        // Der laufende Zug behält seinen Namen: Er geht beim Start so nach inplay.plt.
        REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
        REQUIRE(r.click(fe::kOverviewLaunch));
        REQUIRE(r.click(fe::kLaunchTeam));
        CHECK_EQ(r.host.written.back().first, std::string("inplay.plt"));
        const auto running = check_written(r.host.written.back().second);
        REQUIRE(running.has_value());
        CHECK_EQ(running->save_name, std::string("Test"));
        CHECK_EQ(running->platoon_name, std::string("Alpha"));
    }
    // Laden: inplay.plt ist der Stand samt seinem Namen, der Zug heißt weiter "Alpha".
    debug::Registry reg;
    const ActiveRegistry active(reg);
    Rig r(root, data, saves);
    r.host.level_span = mission::level_table();
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kLoadGame));
    REQUIRE(r.click(fe::kLoadSlot0 + 1));
    r.tick();
    REQUIRE(r.click(fe::kLoadOk));
    const auto loaded = check_written(r.host.written.back().second);
    REQUIRE(loaded.has_value());
    CHECK_EQ(loaded->save_name, std::string("c1m4"));
    CHECK_EQ(loaded->platoon_name, std::string("Alpha"));
    CHECK(debug_has(reg, "campaign", "zug: Rico, Alpha, 5 Soldaten"));
}

TEST("ui: frontend Typsymbol wie unit_type_icons_load_4b08e0: ohne Groß/Klein, letztes Bild, nur mit Textur") {
    const std::string dir = test::temp_dir("frontend_type_icon");
    files::FileSystem fs(dir);
    REQUIRE(fs.write_text(fe::kCommonB2d,
                          "[T0]\nF=\".\\icons.ppm\"\nUId=5\n"
                          "[F0]\nD=\"UnitTypeIcons\" 200 40\n"
                          "B0=\"TYPE_A\" 5 1 0 0 32 32 0 0 0 0 0.1 0.1\n"
                          "B1=\"TYPE_A\" 5 2 40 0 32 32 0 0 0 0 0.1 0.1\n"
                          "B2=\"TYPE_B\" 5 3 80 0 32 32 0 0 0 0 0.1 0.1\n"
                          "B3=\"TYPE_B\" -1 4 120 0 32 32 0 0 0 0 0 0\n"));
    auto doc = assets::load_b2d(fs, fe::kCommonB2d);
    REQUIRE(doc.ok());
    ui::Group root(ui::RectF::xywh(0, 0, 640, 480));
    ui::FrameSpec spec;
    spec.b2d_path = fe::kCommonB2d;
    spec.frame = fe::kUnitTypeIcons;
    spec.buttons = false;
    const ui::FrameRefs refs = ui::build_frame_widget(root, *doc, spec, [](std::string_view) { return 9u; });
    REQUIRE(static_cast<bool>(refs));
    const ui::FrameBox* a = fe::parts::type_icon_box(refs, &*doc, "type_a");
    REQUIRE(a != nullptr);
    CHECK_EQ(a->id, 2);                                                 // das letzte der Datei
    CHECK(fe::parts::type_icon_box(refs, &*doc, "TYPE_B") == nullptr);  // der Treffer hat keine Textur
    CHECK(fe::parts::type_icon_box(refs, &*doc, "TYPE_C") == nullptr);
    CHECK(fe::parts::type_icon_box(refs, &*doc, "") == nullptr);
    CHECK(fe::parts::type_icon_box(refs, nullptr, "TYPE_A") == nullptr);
}
