// What a player reads when the graphics driver is too old (check: gl_api.cpp). No OpenGL here: restta_tests does not
// link the GL code.
#pragma once

#include <string>
#include <string_view>

namespace restta::render {

// Error text of load_gl_api for this case, so that the engine can tell it from other renderer errors.
inline constexpr std::string_view kOldOpenGlError = "OpenGL 2.1 fehlt";

inline std::string old_opengl_message(std::string_view renderer, std::string_view version) {
    std::string text = "The graphics driver is too old for this game.\n\nDriver: ";
    text += renderer;
    text += "\nOpenGL version found: ";
    text += version;
    text += "\nOpenGL version needed: 2.1\n\nPlease update the graphics driver.";
    return text;
}

}  // namespace restta::render
