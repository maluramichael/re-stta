// Tests für das Front End (ui/frontend): Klickfolgen per erfundenem InputFrame gegen Attrappen von FrontEndHost,
// ScreenHost und TextRenderer. Ohne RESTTA_DATA liegt eine kleine erfundene Interface.b2d im Temp-Ordner (eigene
// Lagen, nur die Steuernamen der Exe-Tabelle); mit RESTTA_DATA bauen die Attrappen die Rahmen aus der echten
// Interface.b2d, und die Klickpunkte aus docs/eingabe.md laufen gegen die echten Rahmen.
//
// Diese Datei hält die gemeinsamen Teile (frontend_flow_fakes.h, frontend_flow_rig.h): die erfundenen Dateien, die
// Attrappe StackScreens, den Zusammenbau Rig und die Helfer. Die Tests stehen in test_frontend_flow_*.cpp.
#include "../test.h"

#include "frontend_flow_rig.h"

#include "assets/b2d.h"
#include "core/files.h"
#include "game/units/soldier.h"
#include "game/units/type_catalog.h"
#include "game_data/platoon_file.h"
#include "mission/level_table.h"
#include "ui/button.h"
#include "ui/frame_widget.h"
#include "ui/frontend/frontend_table.h"

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

namespace frontend_flow {

namespace {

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
    "PB9=\"s13\" \"slot\" 0 60 128 32 32\n"
    "PB10=\"s14\" \"slot\" 0 105 128 32 32\n"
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
    "[F20]\n"
    "D=\"PlatoonSetup\" 313 301\n"
    "PB0=\"p1\" \"slot\" 0 52 24 32 32\n"
    "PB1=\"p31\" \"slot\" 0 52 223 32 32\n"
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
    "PB2=\"XenographBugUp\" \"scrollup\" 0 271 148 10 10\n"
    "PB3=\"XenographBugDown\" \"scrolldn\" 0 271 166 10 10\n"
    "B0=\"pic\" -1 1 38 39 252 128 0 0 0 0 0 0\n"
    "B1=\"name\" -1 2 56 201 234 14 0 0 0 0 0 0\n"
    "B2=\"info\" -1 3 39 218 251 48 0 0 0 0 0 0\n"
    "B3=\"title\" -1 1000 176 277 128 9 0 0 0 0 0 0\n"
    "[F19]\n"
    "D=\"BugIcon\" 512 128\n"
    "B0=\"ST_UNIT_TYPE_BUG_WARRIOR\" 77 0 0 0 256 128 0 0 0 0 0.5 1\n"
    "B1=\"ST_UNIT_TYPE_BUG_WORKER\" 77 0 256 0 256 128 0 0 0.5 0 0.5 1\n"
    "[T0]\n"
    "F=\".\\bugs.ppm\"\n"
    "UId=77\n"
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
    "B0=\"box22\" -1 22 258 155 16 8 0 0 0 0 0 0\n"
    "B1=\"box24\" -1 24 258 168 16 8 0 0 0 0 0 0\n"
    "B4=\"box42\" -1 42 258 314 16 8 0 0 0 0 0 0\n"
    "B2=\"box46\" -1 46 489 314 16 8 0 0 0 0 0 0\n"
    "B3=\"box50\" -1 50 489 340 16 8 0 0 0 0 0 0\n"
    "PB0=\"OP_OK\" \"ok_icon\" 0 500 400 40 40\n"
    "PB1=\"OP_CANCEL\" \"back\" 0 560 400 40 40\n"
    "PB2=\"OP_M0\" \"scrollup\" 0 340 119 100 8\n"
    "PB3=\"OP_M1\" \"scrollup\" 0 340 132 100 8\n"
    "PB4=\"OP_M10\" \"scrollup\" 0 340 248 100 8\n"
    "PB5=\"OP_MUP\" \"scrollup\" 0 461 118 10 10\n"
    "PB6=\"OP_MDOWN\" \"scrollup\" 0 462 240 10 10\n"
    "PB7=\"OP_TEXTQUALUP\" \"scrollup\" 0 246 154 10 10\n"
    "PB8=\"OP_TEXTQUALDOWN\" \"scrollup\" 0 285 154 10 10\n"
    "PB9=\"OP_32COLUP\" \"scrollup\" 0 246 167 10 10\n"
    "PB10=\"OP_SOUNDHARDWAREUP\" \"scrollup\" 0 256 313 10 10\n"
    "PB11=\"OP_SOUNDHARDWAREDOWN\" \"scrollup\" 0 286 313 10 10\n"
    "PB12=\"OP_SOUNDSFXUP\" \"scrollup\" 0 477 313 10 10\n"
    "PB13=\"OP_SOUNDSFXDOWN\" \"scrollup\" 0 507 313 10 10\n"
    "PB14=\"OP_SOUNDSPEECHUP\" \"scrollup\" 0 477 339 10 10\n"
    "PB15=\"OP_SOUNDSPEECHDOWN\" \"scrollup\" 0 507 339 10 10\n"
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

}  // namespace

std::string_view fake_interface() {
    return kFakeInterface;
}

// Attrappe ScreenHost (Stapel ohne Blende)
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
        g.set_frame_name(std::string(spec.frame));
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
        ++frames_built_;
        built_.push_back(std::string(spec.frame));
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
    void update(const input::InputFrame& in, double tick_seconds) override {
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

    int frames_built() const { return frames_built_; }
    const std::vector<std::string>& built() const { return built_; }
    const std::vector<int>& closed_kinds() const { return closed_kinds_; }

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
        closed_kinds_.push_back(kind);
        if (parent) parent->on_child_closed(kind, result);
    }

    const files::FileSystem& fs_;
    std::vector<std::unique_ptr<ui::Screen>> stack_;
    std::vector<std::pair<ui::Screen*, int64_t>> pending_;
    std::map<std::string, std::optional<assets::B2dDocument>> docs_;
    game::FadeState fade_;
    uint32_t ticks_ = 0;
    int frames_built_ = 0;
    std::vector<std::string> built_;  // Rahmennamen in Bau-Reihenfolge
    std::vector<int> closed_kinds_;
};

std::unique_ptr<ui::ScreenHost> FakeHost::make_screens() {
    auto s = std::make_unique<StackScreens>(fs);
    screens = s.get();
    ++made;
    return s;
}

// Rig

Rig::Rig(std::string root, bool with_data, const std::string& save_dir) : Rig(save_dir, with_data) {
    host.fs.add_root(std::move(root));
    host.persist = true;
    if (data) load_locale();
}

Rig::Rig(std::string root, bool with_data) : host(std::move(root)), data(with_data) {
    if (data) {
        load_locale();
    } else {
        host.locale_table.set_line(ui::frontend::kLineWelcome, "Willkommen");
        host.locale_table.set_line(ui::frontend::kLineWelcomeBack, "Hallo %s");
        host.locale_table.set_line(ui::frontend::kLineTrainingTitle, "Kopf");
    }
    kernel.register_class(kProbeClass, [this]() { return std::make_unique<ProbeTask>(ended); }, "Probe");
    ui::frontend::register_front_end_class(kernel, host);
    probe = kernel.spawn(kProbeClass, TaskId{});
}

void Rig::load_locale() {
    auto loc = game_data::load_locale(host.fs, game_data::Language::English);
    if (loc) host.locale_table = loc.take();
    if (auto overlay = host.fs.read_text(game_data::kLocaleOverlayFile)) host.locale_table.apply_overlay(*overlay);
}

TaskId Rig::start(int64_t mode) {
    MsgArgs a;
    a.a = mode;
    front = kernel.spawn(game::kFrontEndClass, probe, a);
    kernel.flush();
    return front;
}

void Rig::tick() {
    const input::InputFrame f = sampler.end_tick(1.0 / 30.0);
    auto inputs = host.inputs;  // Kopie: Einhänger können sich beim Flush abmelden
    for (auto& [h, fn] : inputs) fn(f, 1.0f / 30.0f);
    kernel.flush();
}

void Rig::move(int x, int y) {
    mx = x;
    my = y;
    platform::Event e;
    e.type = platform::EventType::MouseMove;
    e.x = x;
    e.y = y;
    sampler.on_event(e);
}

void Rig::button(bool down) {
    platform::Event e;
    e.type = down ? platform::EventType::MouseDown : platform::EventType::MouseUp;
    e.x = mx;
    e.y = my;
    e.button = platform::MouseLeft;
    sampler.on_event(e);
}

void Rig::click_at(int x, int y) {
    move(x, y);
    button(true);
    tick();
    button(false);
    tick();
    tick();
}

void Rig::key(platform::Key k) {
    platform::Event e;
    e.type = platform::EventType::KeyDown;
    e.key = k;
    sampler.on_event(e);
    tick();
    e.type = platform::EventType::KeyUp;
    sampler.on_event(e);
    tick();
}

ui::Screen* Rig::top() const {
    return host.screens ? host.screens->top() : nullptr;
}

ui::Widget* Rig::find(const ui::Widget& w, int id) {
    for (const auto& c : w.children()) {
        if (c->id == id && c->visible()) return c.get();
        if (ui::Widget* r = find(*c, id)) return r;
    }
    return nullptr;
}

bool Rig::click(int id) {
    ui::Widget* w = widget(id);
    if (!w) return false;
    const ui::RectF r = w->screen_rect();
    click_at(static_cast<int>((r.x0 + r.x1) / 2), static_cast<int>((r.y0 + r.y1) / 2));
    return true;
}

ui::RecordingCanvas Rig::draw() {
    host.text_renderer.drawn.clear();
    ui::RecordingCanvas c;
    for (auto& [h, fn] : host.draws) fn(c);
    return c;
}

// Helfer

std::string game_root(const char* name, bool* with_data) {
    std::string dir = test::data_dir();
    if (!dir.empty()) {
        const files::FileSystem probe(dir);
        if (probe.exists(ui::frontend::kInterfaceB2d)) {
            *with_data = true;
            return dir;
        }
    }
    *with_data = false;
    return fake_root(name);
}

ui::frontend::CampaignScreen* continue_to_briefing(Rig& r) {
    r.host.level_span = mission::level_table();
    r.start(game::kFrontEndMainMenu);
    if (!r.click(ui::frontend::kContinueGame) || !r.click(ui::frontend::kOverviewLaunch) ||
        r.top_kind() != ui::frontend::CampaignScreen::kKind)
        return nullptr;
    return static_cast<ui::frontend::CampaignScreen*>(r.top());
}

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

std::string fake_root(const char* name) {
    const std::string tmp = test::temp_dir(name);
    files::FileSystem fs(tmp);
    fs.write_text(ui::frontend::kInterfaceB2d, kFakeInterface);
    fs.write_text(ui::frontend::kTacMapsB2d, kFakeTacMaps);
    fs.write_text(ui::frontend::kCommonB2d, kFakeCommon);
    fs.write_text("missions/C1M1A/missiontext.eng", kFakeMissionText);
    fs.write_text("missions/C1M1A/interface.txt",
                  "[bugs]\nline0=ST_UNIT_TYPE_BUG_WARRIOR\nline1=ST_UNIT_TYPE_BUG_WORKER\n");
    return tmp;
}

void check_ended(const Rig& r, int64_t result) {
    CHECK(r.kernel.get(r.front) == nullptr);
    CHECK(r.host.inputs.empty());
    CHECK(r.host.draws.empty());
    CHECK_EQ(r.host.removed, 2);
    REQUIRE(r.ended.size() == 1);
    CHECK_EQ(r.ended[0].cls, static_cast<int64_t>(game::kFrontEndClass));
    CHECK_EQ(r.ended[0].result, result);
}

void fill(Rig& r, ui::EditBox* box, std::initializer_list<platform::Key> keys, std::string_view typed) {
    REQUIRE(box != nullptr);
    if (box->rect.empty()) {
        box->set_text(typed);
        return;
    }
    const ui::RectF s = box->screen_rect();
    r.click_at(static_cast<int>((s.x0 + s.x1) / 2), static_cast<int>((s.y0 + s.y1) / 2));
    for (const platform::Key k : keys) r.key(k);
    CHECK_EQ(box->text(), std::string(typed));
}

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

std::string debug_text(debug::Registry& reg, const char* name) {
    const debug::Handler* h = reg.find(name);
    if (!h) return {};
    debug::Output out;
    (*h)(debug::Args{}, out);
    std::string all;
    for (const std::string& l : out.lines()) all += l + "\n";
    return all;
}

bool debug_has(debug::Registry& reg, const char* name, std::string_view needle) {
    return debug::contains_nocase(debug_text(reg, name), needle);
}

}  // namespace frontend_flow
