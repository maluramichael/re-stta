// The performance display (re/perf.h from anvil) over the finished window picture: one textured quad before the swap,
// never part of the game's own frame, so screenshots and recordings do not contain it.
#pragma once

#include "render/gl_backend.h"

#include <cstdint>

namespace re::perf {
struct Image;
}

namespace restta::render {

class GlOverlay {
public:
    void draw(GlBackend& backend, const re::perf::Image& image);
    void shutdown();  // frees the texture while the GL context lives

private:
    void upload(const re::perf::Image& image);

    GLuint texture_ = 0;
    int width_ = 0, height_ = 0;
    uint32_t revision_ = 0;
};

}  // namespace restta::render
