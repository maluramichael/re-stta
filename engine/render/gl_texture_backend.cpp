// OpenGL-Umsetzung von gfx::TextureBackend (Schnittstelle und Regeln in gl_texture_backend.h).
#include "render/gl_texture_backend.h"

#include "core/log.h"
#include "render/gl_api.h"

#include <vector>

namespace restta::render {

namespace {

int next_pow2(int v) {
    int p = 1;
    while (p < v) p <<= 1;
    return p;
}

// Bindung vor einem Hochladen merken und danach zurücksetzen (GlBackend merkt sich die gebundene Textur).
class BindingGuard {
public:
    explicit BindingGuard(GLuint tex) {
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous_);
        glBindTexture(GL_TEXTURE_2D, tex);
    }
    ~BindingGuard() { glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previous_)); }
    BindingGuard(const BindingGuard&) = delete;
    BindingGuard& operator=(const BindingGuard&) = delete;

private:
    GLint previous_ = 0;
};

bool image_ok(const assets::Image& img) {
    if (img.width <= 0 || img.height <= 0) return false;
    const size_t need =
        static_cast<size_t>(img.width) * static_cast<size_t>(img.height) * static_cast<size_t>(img.channels());
    return img.pixels.size() >= need;
}

GLenum source_format(const assets::Image& img) {
    return img.format == assets::PixelFormat::Rgba8 ? GL_RGBA : GL_RGB;
}

// Stufe 0 bis levels - 1 einer Textur width x height in RGBA8.
size_t chain_bytes(int width, int height, int levels) {
    size_t sum = 0;
    for (int l = 0; l < levels; ++l) {
        sum += static_cast<size_t>(width) * static_cast<size_t>(height) * 4u;
        width = width > 1 ? width / 2 : 1;
        height = height > 1 ? height / 2 : 1;
    }
    return sum;
}

}  // namespace

void GlTextureBackend::apply_params(bool has_mips) const {
    const GLint wrap = params_.wrap == TextureWrap::Repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE;
    const bool linear = params_.filter == TextureFilter::Linear;
    // Wie GlBackend::apply_texture_params: MIPFILTER LINEAR des Originals ist *_MIPMAP_LINEAR.
    GLint min = linear ? GL_LINEAR : GL_NEAREST;
    if (has_mips && params_.use_mipmaps) min = linear ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST_MIPMAP_LINEAR;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, min);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, linear ? GL_LINEAR : GL_NEAREST);
}

gfx::BackendHandle GlTextureBackend::create(const assets::Image& base, std::span<const assets::Image> mips) {
    if (!image_ok(base)) {
        log::error("GlTextureBackend: Bild %dx%d ohne passende Pixel", base.width, base.height);
        return 0;
    }
    // Stufen prüfen: je halb so groß (Kante 1 bleibt 1), gleiches Format, genug Pixel.
    int w = base.width, h = base.height;
    for (const assets::Image& m : mips) {
        w = w > 1 ? w / 2 : 1;
        h = h > 1 ? h / 2 : 1;
        if (m.width != w || m.height != h || m.format != base.format || !image_ok(m)) {
            log::error("GlTextureBackend: Mip-Stufe %dx%d passt nicht (erwartet %dx%d)", m.width, m.height, w, h);
            return 0;
        }
    }
    check_gl_errors("vor GlTextureBackend::create");
    GLuint tex = 0;
    glGenTextures(1, &tex);
    if (!tex) return 0;
    {
        const BindingGuard bind(tex);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, static_cast<GLint>(mips.size()));
        apply_params(!mips.empty());
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, base.width, base.height, 0, source_format(base), GL_UNSIGNED_BYTE,
                     base.pixels.data());
        GLint level = 1;
        for (const assets::Image& m : mips) {
            glTexImage2D(GL_TEXTURE_2D, level++, GL_RGBA8, m.width, m.height, 0, source_format(m), GL_UNSIGNED_BYTE,
                         m.pixels.data());
        }
    }
    if (!check_gl_errors("GlTextureBackend::create")) {
        glDeleteTextures(1, &tex);
        return 0;
    }
    Info info;
    info.width = base.width;
    info.height = base.height;
    info.levels = 1 + static_cast<int>(mips.size());
    textures_[tex] = info;
    return tex;
}

void GlTextureBackend::destroy(gfx::BackendHandle handle) {
    const auto it = textures_.find(gl_name(handle));
    if (handle == 0 || it == textures_.end()) return;
    const GLuint tex = it->first;
    glDeleteTextures(1, &tex);
    textures_.erase(it);
}

gfx::StreamingTexture GlTextureBackend::create_streaming(int width, int height) {
    gfx::StreamingTexture out;
    // 4096 deckt jedes Video (die drei der Installation sind kleiner) und liegt unter der Grenze von GL 2.1-Karten.
    if (width <= 0 || height <= 0 || width > 4096 || height > 4096) {
        log::error("GlTextureBackend: Streaming-Textur %dx%d abgelehnt", width, height);
        return out;
    }
    const int pw = next_pow2(width);
    const int ph = next_pow2(height);
    check_gl_errors("vor GlTextureBackend::create_streaming");
    GLuint tex = 0;
    glGenTextures(1, &tex);
    if (!tex) return out;
    {
        const BindingGuard bind(tex);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
        // Rand außerhalb des Bildes schwarz, damit lineares Filtern an u_max/v_max nichts Zufälliges einmischt.
        const std::vector<uint8_t> zero(static_cast<size_t>(pw) * static_cast<size_t>(ph) * 4u, 0);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, pw, ph, 0, GL_RGBA, GL_UNSIGNED_BYTE, zero.data());
        // Immer CLAMP: WRAP würde den schwarzen Rand ins Bild holen.
        const GlTextureParams saved = params_;
        params_.wrap = TextureWrap::Clamp;
        apply_params(false);
        params_ = saved;
    }
    if (!check_gl_errors("GlTextureBackend::create_streaming")) {
        glDeleteTextures(1, &tex);
        return out;
    }
    Info info;
    info.width = pw;
    info.height = ph;
    info.levels = 1;
    info.streaming = true;
    info.image_width = width;
    info.image_height = height;
    textures_[tex] = info;
    out.handle = tex;
    out.width = width;
    out.height = height;
    out.u_max = static_cast<float>(width) / static_cast<float>(pw);
    out.v_max = static_cast<float>(height) / static_cast<float>(ph);
    return out;
}

bool GlTextureBackend::update_rgba(gfx::BackendHandle handle, std::span<const uint8_t> rgba) {
    const auto it = textures_.find(gl_name(handle));
    if (handle == 0 || it == textures_.end() || !it->second.streaming) return false;
    const Info& info = it->second;
    if (rgba.size() != static_cast<size_t>(info.image_width) * static_cast<size_t>(info.image_height) * 4u)
        return false;
    {
        const BindingGuard bind(it->first);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, info.image_width, info.image_height, GL_RGBA, GL_UNSIGNED_BYTE,
                        rgba.data());
    }
    return check_gl_errors("GlTextureBackend::update_rgba");
}

bool GlTextureBackend::has_mipmaps(gfx::BackendHandle handle) const {
    const auto it = textures_.find(gl_name(handle));
    return it != textures_.end() && it->second.levels > 1;
}

size_t GlTextureBackend::live_bytes() const {
    size_t sum = 0;
    for (const auto& entry : textures_) {
        const Info& info = entry.second;
        sum += chain_bytes(info.width, info.height, info.levels);
    }
    return sum;
}

void GlTextureBackend::shutdown() {
    for (const auto& entry : textures_) {
        const GLuint tex = entry.first;
        glDeleteTextures(1, &tex);
    }
    textures_.clear();
}

}  // namespace restta::render
