#include "test.h"

#include "render/opengl_message.h"

#include <string>

TEST("OpenGL: the message for an old driver names driver, version found and version needed") {
    const std::string text = restta::render::old_opengl_message("GDI Generic", "1.1.0");
    CHECK(text.find("GDI Generic") != std::string::npos);
    CHECK(text.find("1.1.0") != std::string::npos);
    CHECK(text.find("2.1") != std::string::npos);
}
