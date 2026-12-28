#include "mods/menu_scripts.h"

#include "core/log.h"
#include "mods/mod_store.h"
#include "mods/script_set.h"

#include <stdexcept>
#include <utility>

namespace restta::mods {
namespace {

using re::LuaValue;
using Args = std::vector<LuaValue>;
using game::units::Soldier;

constexpr double kSlowCallMs = 2.0;  // a menu call above this twice in a row is reported

struct CampaignContext {
    MenuCampaign campaign;
    const game::units::CareerRules* career = nullptr;
};

// Lua counts platoon slots and research rows from 1.
int index_arg(const Args& a, size_t i) {
    return int_arg(a, i) - 1;
}

// campaign.research and campaign.researched take a row of the screen or an id ("base_3", "my-mod:rounds").
int research_arg(const CampaignContext& c, const Args& a) {
    if (a.empty() || a[0].type != LuaValue::Type::String) return index_arg(a, 0);
    return c.campaign.research_row ? c.campaign.research_row(a[0].text) : -1;
}

LuaValue of(int64_t v) {
    return LuaValue::make_int(v);
}

// A device of a mod is its key "<mod folder>:<id>", as in soldier.equipment: the number is only of this run.
LuaValue item(game::units::TypeId type) {
    if (game::units::is_mod_item(type)) return LuaValue::make_text(std::string(game::units::mod_item_key(type)));
    return type == game::units::kNoType ? LuaValue() : of(type);
}

struct PlaceName {
    const char* name;
    int place;
};
using game::units::kDevicePlaceOrder;
using game::units::kWeaponPlaceOrder;
constexpr PlaceName kPlaces[] = {
    {"weapon1", kWeaponPlaceOrder[0]}, {"weapon2", kWeaponPlaceOrder[1]}, {"weapon3", kWeaponPlaceOrder[2]},
    {"weapon4", kWeaponPlaceOrder[3]}, {"tech1", kDevicePlaceOrder[0]},   {"tech2", kDevicePlaceOrder[1]},
    {"tech3", kDevicePlaceOrder[2]},   {"tech4", kDevicePlaceOrder[3]},   {"suit", kSuitPlace},
};

const PlaceName* find_place(const std::string& name) {
    for (const PlaceName& p : kPlaces)
        if (name == p.name) return &p;
    return nullptr;
}

// One value of a soldier by name; nil for an unknown name.
LuaValue field(const Soldier& s, const std::string& name, const game::units::CareerRules* career) {
    if (name == "name") return LuaValue::make_text(s.name);
    if (name == "rank") return of(game::units::career_rank(s.rank, s.mod_data, career));
    if (name == "level") return of(s.level);
    if (name == "experience") return of(s.experience);
    if (name == "kills") return of(s.kills);
    if (name == "missions") return of(s.missions);
    if (name == "type") return item(s.effective_type());
    if (name == "suit") return item(s.suit);
    if (const PlaceName* p = find_place(name); p && p->place != kSuitPlace) return item(s.item(p->place));
    return LuaValue();
}

int place_arg(const Args& a, size_t i) {
    if (const PlaceName* p = find_place(string_arg(a, i))) return p->place;
    throw std::runtime_error("argument 2 must be weapon1 to weapon4, tech1 to tech4 or suit");
}

// A unit type number, or the key of a mod's device; an unknown key is no item.
int item_arg(const Args& a, size_t i) {
    if (i < a.size() && a[i].type == LuaValue::Type::String) return game::units::find_mod_item(a[i].text);
    return int_arg(a, i);
}

constexpr ApiFunction<CampaignContext> kApi[] = {
    {"campaign", "level",
     [](CampaignContext& c, const Args&) {
         return c.campaign.level ? LuaValue::make_text(c.campaign.level()) : LuaValue();
     }},
    {"campaign", "training",
     [](CampaignContext& c, const Args&) { return LuaValue::make_bool(c.campaign.training && c.campaign.training()); }},
    {"campaign", "soldier",
     [](CampaignContext& c, const Args& a) {
         const int slot = index_arg(a, 0);
         const std::string& name = string_arg(a, 1);
         if (!c.campaign.soldier) return LuaValue();
         const std::optional<Soldier> s = c.campaign.soldier(slot);
         return s ? field(*s, name, c.career) : LuaValue();
     }},
    {"campaign", "award",
     [](CampaignContext& c, const Args& a) {
         const int slot = index_arg(a, 0);
         const int n = int_arg(a, 1);
         if (!c.campaign.soldier || n < 1 || n > game::units::kAwardCount) return LuaValue();
         const std::optional<Soldier> s = c.campaign.soldier(slot);
         return s ? of(s->awards[static_cast<size_t>(n - 1)]) : LuaValue();
     }},
    {"campaign", "selected",
     [](CampaignContext& c, const Args&) {
         const int slot = c.campaign.selected ? c.campaign.selected() : -1;
         return slot >= 0 ? of(slot + 1) : LuaValue();
     }},
    {"campaign", "points",
     [](CampaignContext& c, const Args&) { return of(c.campaign.points ? c.campaign.points() : 0); }},
    {"campaign", "researched",
     [](CampaignContext& c, const Args& a) {
         const int row = research_arg(c, a);
         return LuaValue::make_bool(c.campaign.researched && c.campaign.researched(row));
     }},
    {"campaign", "move",
     [](CampaignContext& c, const Args& a) {
         const int from = index_arg(a, 0), to = index_arg(a, 1);
         return LuaValue::make_bool(c.campaign.move && c.campaign.move(from, to));
     }},
    {"campaign", "equip",
     [](CampaignContext& c, const Args& a) {
         const int slot = index_arg(a, 0);
         const int place = place_arg(a, 1);
         const int type = item_arg(a, 2);
         return LuaValue::make_bool(c.campaign.equip && c.campaign.equip(slot, place, type));
     }},
    {"campaign", "research",
     [](CampaignContext& c, const Args& a) {
         const int row = research_arg(c, a);
         return LuaValue::make_bool(c.campaign.research && c.campaign.research(row));
     }},
};

}  // namespace

std::vector<std::string> menu_api_names() {
    std::vector<std::string> out;
    for (const ApiFunction<CampaignContext>& f : kApi) out.push_back(std::string(f.table) + "." + f.name);
    return out;
}

struct MenuScripts::Impl {
    CampaignContext context;
    game_data::PlatoonLayout layout;  // of the mods (tables/limits.ini)
    game_data::ModSave save;          // the copy store.* works on during one call
    ModUi ui;
    std::vector<std::unique_ptr<UiContext>> ui_contexts;  // one per machine
    std::unique_ptr<ScriptSet> scripts;
    std::string screen;
    std::string shown;    // name of the soldier on_soldier_shown reported last
    bool loaded = false;  // on_campaign_loaded sent for this front end

    void add_api(ScriptSet::Script& s) {
        for (const ApiFunction<CampaignContext>& f : kApi) {
            auto call = f.call;
            s.host->add_function(f.table, f.name, [this, call](const Args& a) { return call(context, a); });
        }
        ui_contexts.push_back(std::make_unique<UiContext>(UiContext{ui, s.folder, {}, {}, {}}));
        add_ui_functions(*s.host, *ui_contexts.back());
        add_store_functions(*s.host, s.folder, store_access());
    }

    // store.soldier takes a platoon slot, counted from 1 like campaign.*.
    // ponytail: copies the whole mod data per call; cache it per tick if a mod makes that show.
    StoreAccess store_access() {
        return {[this]() -> game_data::ModSave* {
                    std::optional<game_data::ModSave> now =
                        context.campaign.mod_save ? context.campaign.mod_save() : std::nullopt;
                    if (!now) return nullptr;
                    save = std::move(*now);
                    return &save;
                },
                [this] {
                    if (context.campaign.set_mod_save) context.campaign.set_mod_save(save);
                },
                [this](int slot) { return layout.has(slot - 1) ? slot - 1 : -1; }};
    }

    void emit(const char* event, const Args& args = {}) const { scripts->emit(event, args); }

    void report_campaign() {
        if (!loaded && context.campaign.level && !context.campaign.level().empty()) {
            loaded = true;
            emit("on_campaign_loaded");
        }
        const int slot = context.campaign.selected ? context.campaign.selected() : -1;
        const std::optional<Soldier> s =
            slot >= 0 && context.campaign.soldier ? context.campaign.soldier(slot) : std::nullopt;
        const std::string name = s ? std::to_string(slot) + s->name : std::string();
        if (name == shown) return;
        shown = name;
        if (s) emit("on_soldier_shown", {of(slot + 1)});
    }
};

MenuScripts::MenuScripts(const ModSet& set) : impl_(std::make_unique<Impl>()) {
    impl_->context.career = &set.career;
    impl_->layout = set.platoon.layout;
    // A fixed seed: menus have no mission seed, and runs must stay repeatable.
    impl_->scripts = std::make_unique<ScriptSet>(set, 1u, [this](ScriptSet::Script& s) { impl_->add_api(s); });
    impl_->scripts->warn_slow_calls(kSlowCallMs);
    if (impl_->scripts->running() > 0) log::info("Mod-Skripte Menue: %zu laufen, %zu gestoppt", running(), stopped());
}

MenuScripts::~MenuScripts() = default;

void MenuScripts::attach(MenuCampaign campaign) {
    impl_->context.campaign = std::move(campaign);
    impl_->loaded = false;
    impl_->shown.clear();
}

void MenuScripts::detach() {
    tick("");
    impl_->context.campaign = {};
    impl_->ui.begin_tick();
}

void MenuScripts::tick(std::string_view screen) {
    impl_->ui.begin_tick();
    if (screen != impl_->screen) {
        if (!impl_->screen.empty()) impl_->emit("on_screen_close", {LuaValue::make_text(impl_->screen)});
        impl_->screen = screen;
        if (!impl_->screen.empty()) impl_->emit("on_screen_open", {LuaValue::make_text(impl_->screen)});
    }
    if (impl_->screen.empty()) return;
    impl_->report_campaign();
    impl_->emit("on_menu_tick", {LuaValue::make_text(impl_->screen)});
}

void MenuScripts::debriefing(const MenuDebriefing& r) {
    impl_->emit("on_debriefing", {LuaValue::make_text(r.outcome), LuaValue::make_text(r.level), of(r.soldiers_lost),
                                  of(r.enemies_killed)});
    for (const game::Promotion& p : r.promotions)
        impl_->emit("on_promotion", {of(p.slot + 1), of(p.old_rank), of(p.new_rank)});
}

std::optional<Soldier> MenuScripts::soldier(int slot) const {
    const MenuCampaign& c = impl_->context.campaign;
    return c.soldier ? c.soldier(slot) : std::nullopt;
}

ModUi& MenuScripts::ui() {
    return impl_->ui;
}

const ModUi& MenuScripts::ui() const {
    return impl_->ui;
}

size_t MenuScripts::running() const {
    return impl_->scripts->running();
}

size_t MenuScripts::stopped() const {
    return impl_->scripts->stopped();
}

const std::vector<std::string>& MenuScripts::messages() const {
    return impl_->scripts->messages();
}

const std::vector<std::string>& MenuScripts::output() const {
    return impl_->scripts->output();
}

}  // namespace restta::mods
