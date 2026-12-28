#include "mods/mod_store.h"

#include "game_data/platoon_layout.h"

#include "re/lua_host.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <optional>
#include <stdexcept>

namespace restta::mods {
namespace {

using re::LuaValue;
using Args = std::vector<LuaValue>;
using game_data::ModSave;
using game_data::ModValues;

struct Call {
    const std::string& mod;
    const StoreAccess& access;
    const Args& args;
    ModSave* save;  // may be nullptr
};

// A saved value is a type letter and text: the file keeps what kind of Lua value it was.
std::optional<std::string> saved_of(const LuaValue& v) {
    switch (v.type) {
        case LuaValue::Type::Boolean:
            return std::string(v.boolean ? "b1" : "b0");
        case LuaValue::Type::Integer:
            return "i" + std::to_string(v.integer);
        case LuaValue::Type::Number: {
            if (!std::isfinite(v.number)) return std::nullopt;
            char buf[40];
            (void)std::snprintf(buf, sizeof buf, "n%.17g", v.number);
            return std::string(buf);
        }
        case LuaValue::Type::String:
            return "s" + v.text;
        default:
            return std::nullopt;
    }
}

LuaValue lua_of(const std::string& saved) {
    if (saved.empty()) return {};
    const std::string text = saved.substr(1);
    switch (saved.front()) {
        case 'b':
            return LuaValue::make_bool(text == "1");
        case 'i':
            return LuaValue::make_int(std::strtoll(text.c_str(), nullptr, 10));
        case 'n':
            return LuaValue::make_number(std::strtod(text.c_str(), nullptr));
        case 's':
            return LuaValue::make_text(text);
        default:
            return {};  // a hand edited file
    }
}

const std::string& key_arg(const Args& a, size_t i) {
    if (i >= a.size() || a[i].type != LuaValue::Type::String || a[i].text.empty())
        throw std::runtime_error("argument " + std::to_string(i + 1) + " must be a key (a text)");
    return a[i].text;
}

int int_arg(const Args& a, size_t i) {
    if (i < a.size() && a[i].type == LuaValue::Type::Integer && a[i].integer >= -1000000000 &&
        a[i].integer <= 1000000000)
        return static_cast<int>(a[i].integer);
    throw std::runtime_error("argument " + std::to_string(i + 1) + " must be an integer");
}

enum class Scope { Campaign, Platoon, Soldier };

ModValues* values_of(const Call& c, Scope scope) {
    ModSave* save = c.save;
    if (!save) return nullptr;
    if (scope == Scope::Campaign) return &save->data.campaign;
    if (scope == Scope::Platoon) return &save->data.platoon;
    const int id = int_arg(c.args, 0);
    const int slot = c.access.soldier_slot ? c.access.soldier_slot(id) : -1;
    if (slot < 0 || slot >= game_data::kPlatoonSlotCapacity) return nullptr;
    return &save->soldiers[static_cast<size_t>(slot)];
}

LuaValue get(const Call& c, Scope scope) {
    const std::string& key = key_arg(c.args, scope == Scope::Soldier ? 1 : 0);
    const ModValues* values = values_of(c, scope);
    if (!values) return {};
    const auto mine = values->find(c.mod);
    if (mine == values->end()) return {};
    const auto v = mine->second.find(key);
    return v == mine->second.end() ? LuaValue() : lua_of(v->second);
}

// nil removes. false: no save or soldier, a value the file cannot keep, or over a limit; nothing changes then.
LuaValue set(const Call& c, Scope scope) {
    const size_t at = scope == Scope::Soldier ? 1 : 0;
    const std::string& key = key_arg(c.args, at);
    ModValues* values = values_of(c, scope);
    if (!values || key.size() > game_data::kMaxModKeyBytes) return LuaValue::make_bool(false);
    const bool remove = c.args.size() <= at + 1 || c.args[at + 1].type == LuaValue::Type::Nil;
    if (remove) {
        const auto mine = values->find(c.mod);
        if (mine != values->end()) {
            mine->second.erase(key);
            if (mine->second.empty()) values->erase(mine);
        }
        if (c.access.changed) c.access.changed();
        return LuaValue::make_bool(true);
    }
    const auto saved = saved_of(c.args[at + 1]);
    if (!saved || saved->size() > game_data::kMaxModValueBytes) return LuaValue::make_bool(false);
    size_t before = 0;
    if (const auto mine = values->find(c.mod); mine != values->end())
        if (const auto v = mine->second.find(key); v != mine->second.end())
            before = key.size() + v->second.size() + game_data::kModEntryBytes;
    const size_t grown = key.size() + saved->size() + game_data::kModEntryBytes;
    if (game_data::mod_bytes(*c.save, c.mod) - before + grown > game_data::kMaxModBytes ||
        game_data::mod_bytes(*c.save, {}) - before + grown > game_data::kMaxAllModBytes)
        return LuaValue::make_bool(false);
    (*values)[c.mod][key] = *saved;
    if (c.access.changed) c.access.changed();
    return LuaValue::make_bool(true);
}

struct StoreFunction {
    const char* name;
    LuaValue (*call)(const Call& c);
};

constexpr StoreFunction kStore[] = {
    {"campaign", [](const Call& c) { return get(c, Scope::Campaign); }},
    {"set_campaign", [](const Call& c) { return set(c, Scope::Campaign); }},
    {"platoon", [](const Call& c) { return get(c, Scope::Platoon); }},
    {"set_platoon", [](const Call& c) { return set(c, Scope::Platoon); }},
    {"soldier", [](const Call& c) { return get(c, Scope::Soldier); }},
    {"set_soldier", [](const Call& c) { return set(c, Scope::Soldier); }},
    {"version",
     [](const Call& c) {
         if (!c.save) return LuaValue::make_int(0);
         const auto v = c.save->data.versions.find(c.mod);
         return LuaValue::make_int(v == c.save->data.versions.end() ? 0 : v->second);
     }},
    {"set_version",
     [](const Call& c) {
         const int version = int_arg(c.args, 0);
         if (!c.save) return LuaValue::make_bool(false);
         c.save->data.versions[c.mod] = version;
         if (c.access.changed) c.access.changed();
         return LuaValue::make_bool(true);
     }},
};

}  // namespace

std::vector<std::string> store_function_names() {
    std::vector<std::string> out;
    for (const StoreFunction& f : kStore) out.push_back(std::string("store.") + f.name);
    return out;
}

void add_store_functions(re::LuaHost& host, const std::string& mod, const StoreAccess& access) {
    for (const StoreFunction& f : kStore) {
        auto call = f.call;
        host.add_function("store", f.name, [mod, access, call](const Args& a) {
            return call({mod, access, a, access.save ? access.save() : nullptr});
        });
    }
}

}  // namespace restta::mods
