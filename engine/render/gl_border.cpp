// Unscharfe Ränder, GL-Teil (GlBorderBlur in gl_backend.h, Rechnung in render/border_blur.h).
#include "render/gl_backend.h"

#include "platform/platform.h"

#include <algorithm>

namespace restta::render {

namespace {

constexpr GLenum kGlGenerateMipmap = 0x8191;  // GL_GENERATE_MIPMAP (1.4)

void clamp_to_edge(GLint min_filter) {
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, min_filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, kGlClampToEdge);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, kGlClampToEdge);
}

#ifdef __APPLE__
constexpr bool kMipAfterCopy = true;
#else
constexpr bool kMipAfterCopy = false;
#endif

// glGenerateMipmap (GL 3.0 bzw. GL_EXT_framebuffer_object) über platform::gl_proc.
void generate_mipmaps() {
    using Fn = void(RESTTA_GL_CALL*)(GLenum);
    static const Fn fn = [] {
        void* p = platform::gl_proc("glGenerateMipmap");
        if (!p) p = platform::gl_proc("glGenerateMipmapEXT");
        return reinterpret_cast<Fn>(p);
    }();
    if (fn) fn(GL_TEXTURE_2D);
}

}  // namespace

void GlBorderBlur::shutdown() {
    if (copy_) glDeleteTextures(1, &copy_);
    if (grid_texture_) glDeleteTextures(1, &grid_texture_);
    copy_ = grid_texture_ = 0;
    copy_w_ = copy_h_ = 0;
    pending_ = grid_valid_ = false;
}

void GlBorderBlur::read_grid() {
    const int level = blur_source_level(copy_w_, copy_h_);
    const int w = std::max(1, copy_w_ >> level), h = std::max(1, copy_h_ >> level);
    const size_t row = static_cast<size_t>(w) * 4;
    pixels_.resize(row * static_cast<size_t>(h));
    glBindTexture(GL_TEXTURE_2D, copy_);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glGetTexImage(GL_TEXTURE_2D, level, GL_RGBA, GL_UNSIGNED_BYTE, pixels_.data());
    // GL legt die unterste Zeile des Bildes zuerst ab.
    blur_downsample(pixels_.data() + static_cast<size_t>(h - 1) * row, PixelSize{w, h},
                    -static_cast<std::ptrdiff_t>(row), grid_);
    glBindTexture(GL_TEXTURE_2D, grid_texture_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, kBlurWidth, kBlurHeight, GL_RGBA, GL_UNSIGNED_BYTE, grid_.rgba.data());
    grid_valid_ = true;
}

void GlBorderBlur::draw(GlBackend& backend, const Display& display) {
    if (!backend.ready()) return;
    const int ww = display.window_width(), wh = display.window_height();
    const DisplayRect image = display.viewport();
    // Sichtbarer Teil des Bildes, falls ein Rechteck über das Fenster ragt (image_rect liefert seit 13.71 keines).
    const int x0 = std::max(image.x, 0), y0 = std::max(image.y, 0);
    const int w = std::min(image.x + image.width, ww) - x0, h = std::min(image.y + image.height, wh) - y0;
    if (!has_borders(ww, wh, image) || w < 1 || h < 1) {
        // Beim nächsten Rand sofort neu rechnen, die alte Kopie zeigt ein anderes Bild.
        pending_ = grid_valid_ = false;
        return;
    }

    const bool resized = w != copy_w_ || h != copy_h_;
    if (!copy_) create_textures();
    ++age_;
    if (resized || !grid_valid_ || age_ >= kInterval) update_grid(DisplayRect{x0, y0, w, h}, wh, resized);
    draw_rects(backend, display);
}

void GlBorderBlur::create_textures() {
    glGenTextures(1, &copy_);
    glGenTextures(1, &grid_texture_);
    glBindTexture(GL_TEXTURE_2D, grid_texture_);
    clamp_to_edge(GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, kGlTextureMaxLevel, 0);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, kBlurWidth, kBlurHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
}

void GlBorderBlur::update_grid(const DisplayRect& visible, int window_h, bool resized) {
    const double t0 = platform::now_seconds();
    if (pending_ && !resized) read_grid();
    glBindTexture(GL_TEXTURE_2D, copy_);
    if (resized) {
        clamp_to_edge(GL_LINEAR_MIPMAP_NEAREST);
        // Apples OpenGL 2.1 stürzt in glCopyTexSubImage2D ab, wenn die Textur GL_GENERATE_MIPMAP trägt (gemessen
        // auf macOS 26, Apple M5): dort entstehen die Mip-Stufen nach dem Kopieren mit glGenerateMipmap.
        if (!kMipAfterCopy) glTexParameteri(GL_TEXTURE_2D, kGlGenerateMipmap, GL_TRUE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, visible.width, visible.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        copy_w_ = visible.width;
        copy_h_ = visible.height;
        grid_valid_ = false;
    }
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, visible.x, window_h - (visible.y + visible.height), visible.width,
                        visible.height);
    if (kMipAfterCopy) generate_mipmaps();
    pending_ = true;
    if (!grid_valid_) read_grid();
    age_ = 0;
    ++stats_.updates;
    stats_.total_ms += (platform::now_seconds() - t0) * 1000.0;
}

void GlBorderBlur::draw_rects(GlBackend& backend, const Display& display) const {
    const int ww = display.window_width(), wh = display.window_height();
    const DisplayRect image = display.viewport();
    // Randrechtecke im Fenster: Das Raster liegt über dem ganzen Fenster, jedes Rechteck zeigt seinen Ausschnitt. Der
    // Vertex-Shader rechnet + 0,5 auf die Pixelmitte, darum liegen die Kanten auf x - 0,5.
    std::vector<ScreenVertex> vertices;
    std::vector<uint16_t> indices;
    const auto corner = [&](int x, int y) {
        ScreenVertex v;
        v.x = static_cast<float>(x) - 0.5f;
        v.y = static_cast<float>(y) - 0.5f;
        v.u = static_cast<float>(x) / static_cast<float>(ww);
        v.v = static_cast<float>(y) / static_cast<float>(wh);
        vertices.push_back(v);
    };
    for (const DisplayRect& r : border_rects(ww, wh, image)) {
        if (r.width <= 0 || r.height <= 0) continue;
        const auto base = static_cast<uint16_t>(vertices.size());
        corner(r.x, r.y);
        corner(r.x + r.width, r.y);
        corner(r.x + r.width, r.y + r.height);
        corner(r.x, r.y + r.height);
        for (const int i : {0, 1, 2, 0, 2, 3}) indices.push_back(static_cast<uint16_t>(base + i));
    }
    // Die Bindungen oben liefen am Backend vorbei.
    backend.invalidate_texture();
    backend.begin_window_space();
    backend.set_wireframe(false);
    backend.set_state(blend_state(BlendMode::Opaque1, kPass5Off), kCullOff);
    backend.bind_texture(grid_texture_, kWithoutMipmaps);
    backend.draw_triangles(vertices, indices);
    backend.invalidate_state();
}

}  // namespace restta::render
