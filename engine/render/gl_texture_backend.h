// OpenGL-2.1-Umsetzung von gfx::TextureBackend (architektur.md 10, grafik-assets.md 4.4, Arbeitspaket 11; Paket
// w3-tex).
//
// - Bilder als GL_RGBA8 (P6 wird beim Hochladen mit Alpha 1 erweitert, das Bild selbst nicht kopiert), Unpack-Alignment
//   1 (Breiten 4 und 8), Mip-Stufen von der CPU (assets::build_mips; GL 2.1 hat kein glGenerateMipmap) und
//   GL_TEXTURE_MAX_LEVEL auf deren Zahl, damit die Textur auch mit weniger Stufen als bis 1x1 vollständig ist.
// - Filter und Adressierung beim Anlegen nach Vorgabe des Aufrufers (set_params); beim Zeichnen setzt sie
//   GlBackend::bind_texture je Mischart neu (in GL Teil des Texturobjekts, in Direct3D Zustand der Stufe).
// - Streaming-Textur für Videos (renderer.md 3.12, Meilenstein 7): auf Zweierpotenzen aufgerundet angelegt, damit
//   auch alte Karten (XP-Testrechner: GeForce 7800 GTX) sie ohne Sonderweg zeichnen; das Bild steht oben links, nutzbar
//   bis u_max/v_max. Neuer Inhalt per glTexSubImage2D.
// - Nur Funktionen bis OpenGL 1.2 (glTexImage2D, glTexSubImage2D, glTexParameteri mit GL_TEXTURE_MAX_LEVEL).
//
// Bindung: Anlegen und Aktualisieren stellen die vorher gebundene Textur wieder her, damit der Zwischenspeicher der
// Bindung in GlBackend stimmt. Nach destroy() kann GL den Namen neu vergeben, während GlBackend ihn noch für gebunden
// hält: nach dem Freigeben GlBackend::invalidate_texture() rufen (seit Vorbereitung Welle 4; vorher
// bind_texture(0, false) vor dem Freigeben, das bleibt ebenfalls richtig).
#pragma once

#include "gfx/texture_registry.h"
#include "render/blend_state.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <unordered_map>

namespace restta::render {

// Filter und Adressierung, die eine neue Textur bekommt.
struct GlTextureParams {
    TextureFilter filter = TextureFilter::Linear;
    TextureWrap wrap = TextureWrap::Clamp;
    bool use_mipmaps = true;  // Mip-Filter, wenn die Textur Stufen hat
};

class GlTextureBackend final : public gfx::TextureBackend {
public:
    GlTextureBackend() = default;
    ~GlTextureBackend() override = default;  // ruft kein GL: shutdown() vor dem Schließen des Fensters
    GlTextureBackend(const GlTextureBackend&) = delete;
    GlTextureBackend& operator=(const GlTextureBackend&) = delete;
    GlTextureBackend(GlTextureBackend&&) = delete;
    GlTextureBackend& operator=(GlTextureBackend&&) = delete;

    // Gibt alle noch lebenden Texturen dieses Backends frei (GL-Kontext muss noch da sein).
    void shutdown();

    void set_params(const GlTextureParams& params) { params_ = params; }
    const GlTextureParams& params() const { return params_; }

    gfx::BackendHandle create(const assets::Image& base, std::span<const assets::Image> mips) override;
    void destroy(gfx::BackendHandle handle) override;
    gfx::StreamingTexture create_streaming(int width, int height) override;
    bool update_rgba(gfx::BackendHandle handle, std::span<const uint8_t> rgba) override;

    // GL-Texturname zum Griff (der Griff ist der Name selbst), für GlBackend::bind_texture.
    static unsigned gl_name(gfx::BackendHandle handle) { return static_cast<unsigned>(handle); }
    bool has_mipmaps(gfx::BackendHandle handle) const;
    size_t live_count() const { return textures_.size(); }  // angelegte, noch nicht freigegebene Texturen
    size_t live_bytes() const;                              // geschätzter Speicher (RGBA8 mit Stufen)

private:
    struct Info {
        int width = 0;  // angelegte Größe
        int height = 0;
        int levels = 1;  // Stufen einschließlich 0
        bool streaming = false;
        int image_width = 0;  // Streaming: Bildgröße
        int image_height = 0;
    };
    void apply_params(bool has_mips) const;

    GlTextureParams params_;
    std::unordered_map<unsigned, Info> textures_;
};

}  // namespace restta::render
