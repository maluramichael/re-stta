// The Lua machines of one kind (mission or menu): one per mod with "script" and a matching "api", sandboxed and limited
// by re::LuaHost. A mod that errors or breaks a limit is stopped with one log line; the others and the game go on.
// Events run the lowest mod first, the top mod (which wins files) last. One script runs in both kinds, so each machine
// accepts the event names of both and simply never sends the others.
#pragma once

#include "mods/mod_set.h"
#include "mods/mod_ui.h"
#include "re/lua_host.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace restta::mods {

// One function of the Lua API, "table.name".
template <typename Context>
struct ApiFunction {
    const char* table;
    const char* name;
    re::LuaValue (*call)(Context& c, const std::vector<re::LuaValue>& args);
};

// Argument checks of the API functions; they throw, which becomes a Lua error.
double number_arg(const std::vector<re::LuaValue>& a, size_t i);
int int_arg(const std::vector<re::LuaValue>& a, size_t i);
const std::string& string_arg(const std::vector<re::LuaValue>& a, size_t i);

// The ui.* functions, the same in both kinds of machine.
struct UiContext {
    ModUi& ui;
    std::string owner;                 // prefix of the button ids, one per mod
    std::function<int()> width;        // logical picture size; may be empty (tests)
    std::function<int()> height;       //
    std::function<float()> hud_scale;  // HUD scale factor, empty: 1
};
void add_ui_functions(re::LuaHost& host, UiContext& context);
std::vector<std::string> ui_api_names();

class ScriptSet {
public:
    struct Script {
        std::string name;
        std::string folder;
        uint32_t state = 1;  // xorshift32 behind engine.random
        int slow_calls = 0;  // in a row, see warn_slow_calls
        bool slow_reported = false;
        std::unique_ptr<re::LuaHost> host;
    };
    // Adds the functions of one machine, before its script loads.
    using Register = std::function<void(Script& script)>;

    ScriptSet(const ModSet& set, uint32_t seed, const Register& add);
    ~ScriptSet() = default;
    // The host callbacks point at this object.
    ScriptSet(const ScriptSet&) = delete;
    ScriptSet& operator=(const ScriptSet&) = delete;
    ScriptSet(ScriptSet&&) = delete;
    ScriptSet& operator=(ScriptSet&&) = delete;

    void emit(const char* event, const std::vector<re::LuaValue>& args);
    // Report a script once whose call takes longer than ms twice in a row (0, the default: never).
    void warn_slow_calls(double ms) { slow_ms_ = ms; }

    size_t running() const;
    size_t stopped() const;  // stopped or never loaded
    const std::vector<std::string>& messages() const { return messages_; }
    const std::vector<std::string>& output() const { return output_; }  // print and engine.log, at most 1000

private:
    void add(const ModInfo& mod, uint32_t seed, const Register& add);
    void note(const std::string& text);

    std::vector<std::unique_ptr<Script>> scripts_;
    std::vector<std::string> messages_, output_;
    size_t failed_ = 0;
    double slow_ms_ = 0.0;
};

}  // namespace restta::mods
