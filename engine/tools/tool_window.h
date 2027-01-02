// Fenster und Renderer der Werkzeuge unter engine/tools, für die Bildwerkzeuge dazu das Texturregister.
#pragma once

#include "core/files.h"
#include "core/log.h"
#include "gfx/texture_registry.h"
#include "platform/platform.h"
#include "render/gl_texture_backend.h"
#include "render/renderer.h"

#include <optional>
#include <vector>

namespace restta::tools {

struct WindowSpec {
    const char* title = "";
    int width = 640;
    int height = 480;
    bool background = false;  // Fenster ohne Fokus
};

// Fenster mit OpenGL-Kontext öffnen; false mit Logzeile.
inline bool open_window(platform::Window& window, const WindowSpec& spec) {
    platform::WindowConfig wc;
    wc.width = spec.width;
    wc.height = spec.height;
    wc.title = spec.title;
    wc.activate = !spec.background;
    if (window.open(wc)) return true;
    log::error("Fenster oder OpenGL-Kontext nicht geöffnet");
    return false;
}

// Alle gepufferten Ereignisse des Fensters.
inline std::vector<platform::Event> drain(platform::Window& window) {
    std::vector<platform::Event> out;
    platform::Event e;
    while (window.poll_event(e)) out.push_back(e);
    return out;
}

enum class Opened { Yes, NoWindow, NoRenderer };

// Fenster und Renderer öffnen. Fehler mit Logzeile; scheitert der Renderer, ist das Fenster wieder zu.
inline Opened open_renderer(platform::Window& window, render::Renderer& renderer, const WindowSpec& spec) {
    if (!open_window(window, spec)) return Opened::NoWindow;
    if (const Status st = renderer.init(window); !st) {
        log::error("Renderer: %s", st.error().c_str());
        window.close();
        return Opened::NoRenderer;
    }
    return Opened::Yes;
}

// GL-Textur einer Kennung des Registers (lädt sie bei Bedarf).
inline render::TextureResolver registry_resolver(gfx::TextureRegistry& registry) {
    return [&registry](render::TextureId id) -> render::GlTextureRef {
        if (!registry.ensure_loaded(id)) return {};
        return {render::GlTextureBackend::gl_name(registry.backend_handle(id)), registry.has_mipmaps(id)};
    };
}

// Fenster, Renderer und Texturregister der Bildwerkzeuge; der Renderer holt Texturen und Alpha aus dem Register.
struct ToolGl {
    platform::Window window;
    render::Renderer renderer;
    render::GlTextureBackend textures;
    std::optional<gfx::TextureRegistry> registry;

    bool open(const files::FileSystem& fs, const WindowSpec& spec) {
        if (open_renderer(window, renderer, spec) != Opened::Yes) return false;
        gfx::TextureRegistry& reg = registry.emplace(fs, &textures);
        renderer.set_texture_resolver(registry_resolver(reg));
        renderer.set_texture_alpha_query([&reg](render::TextureId id) { return reg.is_alpha(id); });
        return true;
    }
    // Register, GL-Texturen, Renderer, Fenster.
    void close() {
        if (registry) registry->unload_all();
        textures.shutdown();
        renderer.shutdown();
        window.close();
    }
};

// Rechteck x0..x1, y0..y1 in Pixeln.
struct Box {
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
};

// Bildschirmquad (HUD) über b mit Tiefe z (positiv), UV 0..1.
inline std::vector<render::PolyVertex> screen_quad(const Box& b, float z, render::Argb c) {
    const auto at = [&](float x, float y, float u, float v) {
        render::PolyVertex p;
        p.pos = vec3{x, y, z};
        p.colour = c;
        p.u = u;
        p.v = v;
        return p;
    };
    return {at(b.x0, b.y0, 0, 0), at(b.x1, b.y0, 1, 0), at(b.x1, b.y1, 1, 1), at(b.x0, b.y1, 0, 1)};
}

inline constexpr bool kClearColour = true;
inline constexpr bool kClearDepth = true;

// Farbe und Tiefe löschen (render::Renderer oder render::GlBackend).
template <class Target>
void clear_colour_depth(Target& target, render::Argb colour) {
    target.clear(kClearColour, kClearDepth, colour);
}

enum class PassState { Off, On };

inline void set_pass(render::Renderer& renderer, render::Pass pass, PassState state) {
    renderer.enable_pass(pass, state == PassState::On);
}

}  // namespace restta::tools
