// The key that opens the internal menu, as restta.ini names it: the names of re/key_names.h (what the shared launcher
// control writes), as far as the engine has the key.
#pragma once

#include "platform/platform.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace restta::config {

// The key of a name, in any case; nullopt for a name the engine has no key for.
std::optional<platform::Key> menu_key_from_name(std::string_view name);
// The name as the engine writes it, nullopt as above.
std::optional<std::string> normalize_menu_key(std::string_view name);
// The name of a key, empty for a key that cannot be the menu key.
std::string menu_key_name(platform::Key key);
// Every name a menu key can have.
std::vector<std::string> menu_key_names();

}  // namespace restta::config
