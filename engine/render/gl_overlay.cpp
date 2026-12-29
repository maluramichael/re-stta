#include "render/gl_overlay.h"

#include <re/perf.h>

#include <array>

namespace restta::render {

namespace {

// GL 1.2: the pixels 0xAARRGGBB go up as they are.
constexpr GLenum kGlBgra = 0x80E1;
constexpr GLenum kGlUnsignedInt8888Rev = 0x8367;

}  // namespace

void GlOverlay::shutdown() {
    if (texture_) glDeleteTextures(1, &texture_);
    texture_ = 0;
    width_ = height_ = 0;
    revision_ = 0;
}

void GlOverlay::upload(const re::perf::Image& image) {
    if (!texture_) {
        glGenTextures(1, &texture_);
        width_ = height_ = 0;
    }
    if (image.width == width_ && image.height == height_ && image.revision == revision_) return;
    glBindTexture(GL_TEXTURE_2D, texture_);
    glTexParameteri(GL_TEXTURE_2D, kGlTextureMaxLevel, 0);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, image.width, image.height, 0, kGlBgra, kGlUnsignedInt8888Rev, image.pixels);
    width_ = image.width;
    height_ = image.height;
    revision_ = image.revision;
}

void GlOverlay::draw(GlBackend& backend, const re::perf::Image& image) {
    if (!backend.ready()) return;
    upload(image);
    // The vertex shader adds 0.5 to reach the pixel centre, so the edges lie at x - 0.5.
    const float left = static_cast<float>(image.x) - 0.5f, top = static_cast<float>(image.y) - 0.5f;
    const float right = left + static_cast<float>(image.width * image.scale);
    const float bottom = top + static_cast<float>(image.height * image.scale);
    const auto corner = [](float x, float y, float u, float v) {
        ScreenVertex out;
        out.x = x;
        out.y = y;
        out.u = u;
        out.v = v;
        return out;
    };
    const std::array<ScreenVertex, 4> vertices{corner(left, top, 0, 0), corner(right, top, 1, 0),
                                               corner(right, bottom, 1, 1), corner(left, bottom, 0, 1)};
    const std::array<uint16_t, 6> indices{0, 1, 2, 0, 2, 3};
    backend.invalidate_texture();  // the upload bound its texture behind the back of the backend
    backend.begin_window_space();
    backend.set_wireframe(false);
    backend.set_state(blend_state(BlendMode::Screen8, kPass5Off), kCullOff);
    backend.bind_texture(texture_, kWithoutMipmaps);
    backend.draw_triangles(vertices, indices);
    backend.invalidate_state();
}

}  // namespace restta::render
