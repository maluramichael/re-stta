#include "mods/script_set.h"

#include "core/log.h"
#include "mods/menu_scripts.h"
#include "mods/mod_scripts.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace restta::mods {
namespace {

using re::LuaValue;
using Args = std::vector<LuaValue>;

// UTF-8 to cp1252 (the font of the game): the same code up to U+00FF, everything else '?'.
std::string font_text(const std::string& utf8) {
    std::string out;
    for (size_t i = 0; i < utf8.size() && out.size() < kMaxModTextBytes;) {
        const auto c = static_cast<unsigned char>(utf8[i++]);
        if (c < 0x80) {
            out += static_cast<char>(c);
            continue;
        }
        unsigned code = c & 0x1f;
        if ((c & 0xe0) == 0xc0 && i < utf8.size()) code = (code << 6) | (static_cast<unsigned char>(utf8[i]) & 0x3f);
        out += (c & 0xe0) == 0xc0 && code < 0x100 ? static_cast<char>(code) : '?';
        while (i < utf8.size() && (static_cast<unsigned char>(utf8[i]) & 0xc0) == 0x80) ++i;
    }
    return out;
}

// A draw with its rectangle from the arguments first..first+3.
ModDraw rect_draw(ModDrawKind kind, const Args& a, size_t first) {
    ModDraw d;
    d.kind = kind;
    d.x = int_arg(a, first);
    d.y = int_arg(a, first + 1);
    d.w = int_arg(a, first + 2);
    d.h = int_arg(a, first + 3);
    return d;
}

constexpr ApiFunction<UiContext> kUiApi[] = {
    {"ui", "text",
     [](UiContext& c, const Args& a) {
         ModDraw d;
         d.x = int_arg(a, 0);
         d.y = int_arg(a, 1);
         d.text = font_text(string_arg(a, 2));
         c.ui.add(std::move(d));
         return LuaValue();
     }},
    {"ui", "bar",
     [](UiContext& c, const Args& a) {
         ModDraw d = rect_draw(ModDrawKind::Bar, a, 0);
         d.fraction = static_cast<float>(std::clamp(number_arg(a, 4), 0.0, 1.0));
         c.ui.add(std::move(d));
         return LuaValue();
     }},
    {"ui", "panel",
     [](UiContext& c, const Args& a) {
         c.ui.add(rect_draw(ModDrawKind::Panel, a, 0));
         return LuaValue();
     }},
    {"ui", "image",
     [](UiContext& c, const Args& a) {
         ModDraw d = rect_draw(ModDrawKind::Image, a, 0);
         d.text = string_arg(a, 4).substr(0, kMaxModTextBytes);
         c.ui.add(std::move(d));
         return LuaValue();
     }},
    {"ui", "button",
     [](UiContext& c, const Args& a) {
         const std::string id = c.owner + ':' + string_arg(a, 0).substr(0, kMaxModTextBytes);
         ModDraw d = rect_draw(ModDrawKind::Button, a, 1);
         d.text = font_text(string_arg(a, 5));
         d.button = id;
         c.ui.add(std::move(d));
         return LuaValue::make_bool(c.ui.take_click(id));
     }},
    {"ui", "tooltip",
     [](UiContext& c, const Args& a) {
         ModDraw d = rect_draw(ModDrawKind::Tooltip, a, 0);
         d.text = font_text(string_arg(a, 4));
         c.ui.add(std::move(d));
         return LuaValue();
     }},
    {"ui", "preview",
     [](UiContext& c, const Args& a) {
         ModDraw d = rect_draw(ModDrawKind::Preview, a, 0);
         d.slot = int_arg(a, 4) - 1;  // Lua counts platoon slots from 1
         c.ui.add(std::move(d));
         return LuaValue();
     }},
    {"ui", "width", [](UiContext& c, const Args&) { return LuaValue::make_int(c.width ? c.width() : 640); }},
    {"ui", "height", [](UiContext& c, const Args&) { return LuaValue::make_int(c.height ? c.height() : 480); }},
    {"ui", "scale",
     [](UiContext& c, const Args&) {
         return LuaValue::make_number(c.hud_scale ? static_cast<double>(c.hud_scale()) : 1.0);
     }},
};

}  // namespace

double number_arg(const Args& a, size_t i) {
    if (i < a.size() && a[i].type == LuaValue::Type::Integer) return static_cast<double>(a[i].integer);
    if (i < a.size() && a[i].type == LuaValue::Type::Number && std::isfinite(a[i].number)) return a[i].number;
    throw std::runtime_error("argument " + std::to_string(i + 1) + " must be a number");
}

int int_arg(const Args& a, size_t i) {
    return static_cast<int>(std::clamp(number_arg(a, i), -1e9, 1e9));
}

const std::string& string_arg(const Args& a, size_t i) {
    if (i < a.size() && a[i].type == LuaValue::Type::String) return a[i].text;
    throw std::runtime_error("argument " + std::to_string(i + 1) + " must be a string");
}

void add_ui_functions(re::LuaHost& host, UiContext& context) {
    for (const ApiFunction<UiContext>& f : kUiApi) {
        auto call = f.call;
        host.add_function(f.table, f.name, [&context, call](const Args& a) { return call(context, a); });
    }
}

std::vector<std::string> ui_api_names() {
    std::vector<std::string> out;
    for (const ApiFunction<UiContext>& f : kUiApi) out.push_back(std::string(f.table) + "." + f.name);
    return out;
}

ScriptSet::ScriptSet(const ModSet& set, uint32_t seed, const Register& add_api) {
    for (size_t k = set.mods.size(); k-- > 0;) {
        const ModInfo& mod = set.mods[k];
        if (mod.script.empty()) continue;
        if (!mod.script_ok) {
            ++failed_;
            note(mod.name + ": " + mod.note);
            continue;
        }
        add(mod, seed * 2654435761u + static_cast<uint32_t>(k + 1) * 40503u, add_api);
    }
}

void ScriptSet::note(const std::string& text) {
    messages_.push_back(text);
    log::warn("Mod-Skript: %s", text.c_str());
}

void ScriptSet::add(const ModInfo& mod, uint32_t seed, const Register& add_api) {
    auto script = std::make_unique<Script>();
    Script* s = script.get();
    s->name = mod.name;
    s->folder = mod.folder;
    s->state = seed != 0 ? seed : 0x9e3779b9u;
    re::LuaHostOptions o;
    o.name = mod.name;
    o.api_version = kLuaApiVersion;
    o.known_events.assign(std::begin(kModEvents), std::end(kModEvents));
    o.known_events.insert(o.known_events.end(), std::begin(kMenuEvents), std::end(kMenuEvents));
    o.random = [s]() {
        s->state ^= s->state << 13;
        s->state ^= s->state >> 17;
        s->state ^= s->state << 5;
        return s->state;
    };
    o.log = [this, s](const std::string& line) {
        if (output_.size() < 1000) output_.push_back(s->name + ": " + line);
        log::info("Mod %s: %s", s->name.c_str(), line.c_str());
    };
    o.report = [this, s](const re::LuaReport& r) {
        const char* what = r.kind == re::LuaFault::InstructionLimit ? "instruction limit exceeded"
                           : r.kind == re::LuaFault::MemoryLimit    ? "memory limit exceeded"
                                                                    : "error";
        note(s->name + " stopped (" + what + ", " + r.where + "): " + r.message);
    };
    s->host = std::make_unique<re::LuaHost>(std::move(o));
    if (s->host->usable()) {
        add_api(*s);
        s->host->load_script(mod.script, mod.source);
    }
    scripts_.push_back(std::move(script));
}

void ScriptSet::emit(const char* event, const Args& args) {
    using Clock = std::chrono::steady_clock;
    for (const auto& s : scripts_) {
        if (!s->host->usable() || s->host->handler_count(event) == 0) continue;
        const Clock::time_point start = slow_ms_ > 0 ? Clock::now() : Clock::time_point();
        (void)s->host->emit(event, args);
        if (slow_ms_ <= 0 || s->slow_reported) continue;
        const double ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
        s->slow_calls = ms > slow_ms_ ? s->slow_calls + 1 : 0;
        if (s->slow_calls < 2) continue;
        s->slow_reported = true;
        note(s->name + " is slow: " + event + " takes " + std::to_string(static_cast<int>(ms)) + " ms");
    }
}

size_t ScriptSet::running() const {
    return static_cast<size_t>(
        std::count_if(scripts_.begin(), scripts_.end(), [](const auto& s) { return s->host->usable(); }));
}

size_t ScriptSet::stopped() const {
    return failed_ + (scripts_.size() - running());
}

}  // namespace restta::mods
