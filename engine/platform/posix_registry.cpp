// POSIX-Teil von platform/registry.h: keine Registry, jeder Wert fehlt.
#include "platform/registry.h"

namespace restta::platform::registry {

std::optional<std::string> read_string(Root, std::string_view, std::string_view) {
    return std::nullopt;
}
std::optional<uint32_t> read_dword(Root, std::string_view, std::string_view) {
    return std::nullopt;
}
std::optional<std::vector<uint8_t>> read_binary(Root, std::string_view, std::string_view) {
    return std::nullopt;
}
bool is_64bit_windows() {
    return false;
}

}  // namespace restta::platform::registry
