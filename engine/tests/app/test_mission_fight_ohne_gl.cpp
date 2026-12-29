// Ersatz der GL-Fassade für restta_tests (Paket w10-gefecht-test). Übergang, bis die Integration die Aufrufe aus
// app/mission_scene.cpp hinter eine Schnittstelle legt (Bericht des Pakets); dann entfällt diese Datei.
//
// Warum: app::run_fight nutzt EngineMissionScene und MissionSystems selbst (13.77). Beide rufen render::Renderer und
// render::TerrainRenderer, deren Umsetzung in render/gl_*.cpp liegt, und restta_tests linkt den GL-Teil nie
// (architektur.md 10). Ohne diese 14 Funktionen fehlen dem Linker die Symbole.
//
// Was sie tun: nichts zeichnen. ready() ist false, damit EngineMissionScene::draw sofort zurückkehrt; display() trägt
// die logische Fläche für Kamera, Treffertests und HUD (die Klasse render::Display selbst ist die echte, ohne GL).
// Hier stehen Funktionen aus render/renderer.h und render/terrain_renderer.h: Doppelte Symbole gibt es nur, wenn die
// Tests je restta_gl bekämen, und dann gehört diese Datei weg.
#include "render/renderer.h"
#include "render/terrain_renderer.h"

#include <memory>

namespace restta::render {

struct Renderer::Impl {
    Display display;
    ViewParams view;
};

Renderer::Renderer() : impl_(std::make_unique<Impl>()) {}
Renderer::~Renderer() = default;

Display& Renderer::display() {
    return impl_->display;
}

const Display& Renderer::display() const {
    return impl_->display;
}

// NOLINTNEXTLINE(readability-convert-member-functions-to-static): Ersatz der Methode von render::Renderer
bool Renderer::ready() const {
    return false;
}

void Renderer::set_view(const ViewParams& view) {
    impl_->view = view;
}

const ViewParams& Renderer::view() const {
    return impl_->view;
}

// NOLINTNEXTLINE(readability-convert-member-functions-to-static): Ersatz der Methode von render::Renderer
bool Renderer::submit_polygon(PolyKind, std::span<const PolyVertex>, TextureId, uint32_t) {
    return false;
}

// NOLINTNEXTLINE(readability-convert-member-functions-to-static): Ersatz der Methode von render::Renderer
bool Renderer::prepare_polygon(const PolygonCall&, PreparedPolygons&) const {
    return false;
}

// NOLINTNEXTLINE(readability-convert-member-functions-to-static): Ersatz der Methode von render::Renderer
void Renderer::submit_prepared(const PreparedPolygons&) {}

// NOLINTNEXTLINE(readability-convert-member-functions-to-static): Ersatz der Methode von render::Renderer
unsigned Renderer::threads() const {
    return 1;
}

void Renderer::flush(bool) {}
void Renderer::flush_alpha() {}

// NOLINTNEXTLINE(readability-convert-member-functions-to-static): Ersatz der Methode von render::TerrainRenderer
Status TerrainRenderer::upload(const TerrainBatch&) {
    return Error{"kein OpenGL in restta_tests"};
}

void TerrainRenderer::release() {}
void TerrainRenderer::draw(std::span<const uint32_t>) {}
void TerrainRenderer::set_lamps(std::span<const Lamp>, TextureId) {}

// NOLINTNEXTLINE(readability-convert-member-functions-to-static): Ersatz der Methode von render::TerrainRenderer
const TerrainDrawStats& TerrainRenderer::stats() const {
    static const TerrainDrawStats none;
    return none;
}

}  // namespace restta::render
