// Zeichenschnittstelle der Welt (Vorbereitung Welle 5, architektur.md 10). Eingefroren seit der Vorbereitung von
// Welle 5; nur Header (die beiden Umsetzungen stehen inline hier).
//
// world::World (Kartenobjekte, Himmel), Modelle (render/mesh_draw, Meilenstein 6) und später Effekte zeichnen über
// SceneSink statt direkt über render::Renderer. So bleiben sie ohne OpenGL testbar: restta_tests linkt den GL-Teil
// nicht (architektur.md 10), und jede Datei außerhalb von gl_*.cpp, die Renderer-Methoden ruft, darf von keinem Test
// gebraucht werden.
//
// - RendererSceneSink: in der Engine und in Werkzeugen; reicht alles an Renderer und TerrainRenderer weiter.
//   Weil die Methoden inline sind, entstehen Verweise auf den GL-Teil nur dort, wo RendererSceneSink benutzt wird.
// - RecordingSceneSink: in Tests; zeichnet nichts, merkt sich jeden Aufruf.
//
// Ablauf einer Ansicht im Einsatz (Ansichtsknoten view_draw 0x5363c0, Zeichenrückrufe aus fn_4edb00 in dieser
// Reihenfolge, welt-terrain.md 3.1): set_view, draw_terrain (Terrain), Kartenobjekte und Himmel als Polygone,
// dynamische Objekte, flush(false), flush_alpha().
#pragma once

#include "render/renderer.h"
#include "render/scene_state.h"
#include "render/terrain_renderer.h"
#include "render/types.h"

#include <cstdint>
#include <span>
#include <vector>

namespace restta::render {

class SceneSink {
public:
    virtual ~SceneSink() = default;

    // Ansicht für alle folgenden Aufrufe (Renderer::set_view, SPPD_SetRenderState mit dem ganzen Block).
    virtual void set_view(const ViewParams& view) = 0;
    virtual const ViewParams& view() const = 0;
    // Polygon mit Punkten im Sichtraum der aktuellen Ansicht (Renderer::submit_polygon). false: nichts gesammelt.
    virtual bool submit_polygon(PolyKind kind, std::span<const PolyVertex> vertices, TextureId texture,
                                uint32_t clip_mask = kAllClipPlanes) = 0;
    // Terrainkacheln des geladenen Stapels sofort zeichnen (TerrainRenderer::draw).
    virtual void draw_terrain(std::span<const uint32_t> tiles) = 0;
    virtual void flush(bool include_hud) = 0;  // Renderer::flush
    virtual void flush_alpha() = 0;            // Renderer::flush_alpha

    // Geometry on several threads, for sinks that take more than one: prepare_polygon does the work of submit_polygon
    // into out (any thread, one out per thread, while nothing else uses the sink), submit_prepared hands out in.
    virtual unsigned threads() const { return 1; }
    virtual bool prepare_polygon(const PolygonCall& /*polygon*/, PreparedPolygons& /*out*/) const { return false; }
    virtual void submit_prepared(const PreparedPolygons& /*prepared*/) {}

protected:
    SceneSink() = default;
    SceneSink(const SceneSink&) = default;
    SceneSink& operator=(const SceneSink&) = default;
    SceneSink(SceneSink&&) = default;
    SceneSink& operator=(SceneSink&&) = default;
};

// In der Engine: Renderer und (wenn vorhanden) TerrainRenderer.
class RendererSceneSink final : public SceneSink {
public:
    explicit RendererSceneSink(Renderer& renderer, TerrainRenderer* terrain = nullptr)
        : renderer_(renderer), terrain_(terrain) {}

    void set_terrain(TerrainRenderer* terrain) { terrain_ = terrain; }

    void set_view(const ViewParams& view) override { renderer_.set_view(view); }
    const ViewParams& view() const override { return renderer_.view(); }
    bool submit_polygon(PolyKind kind, std::span<const PolyVertex> vertices, TextureId texture,
                        uint32_t clip_mask = kAllClipPlanes) override {
        return renderer_.submit_polygon(kind, vertices, texture, clip_mask);
    }
    void draw_terrain(std::span<const uint32_t> tiles) override {
        if (terrain_) terrain_->draw(tiles);
    }
    void flush(bool include_hud) override { renderer_.flush(include_hud); }
    void flush_alpha() override { renderer_.flush_alpha(); }
    unsigned threads() const override { return renderer_.threads(); }
    bool prepare_polygon(const PolygonCall& polygon, PreparedPolygons& out) const override {
        return renderer_.prepare_polygon(polygon, out);
    }
    void submit_prepared(const PreparedPolygons& prepared) override { renderer_.submit_prepared(prepared); }

private:
    Renderer& renderer_;
    TerrainRenderer* terrain_ = nullptr;
};

// What a helper thread draws into: polygons go into out and reach target with submit_prepared, nothing else is drawn.
class PreparingSink final : public SceneSink {
public:
    PreparingSink(const SceneSink& target, PreparedPolygons& out) : target_(target), out_(out) {}

    void set_view(const ViewParams& /*view*/) override {}
    const ViewParams& view() const override { return target_.view(); }
    bool submit_polygon(PolyKind kind, std::span<const PolyVertex> vertices, TextureId texture,
                        uint32_t clip_mask = kAllClipPlanes) override {
        return target_.prepare_polygon({kind, vertices, texture, clip_mask}, out_);
    }
    void draw_terrain(std::span<const uint32_t> /*tiles*/) override {}
    void flush(bool /*include_hud*/) override {}
    void flush_alpha() override {}

private:
    const SceneSink& target_;
    PreparedPolygons& out_;
};

// In Tests: merkt sich alle Aufrufe in Reihenfolge.
class RecordingSceneSink final : public SceneSink {
public:
    enum class Call : uint8_t { SetView, Polygon, Terrain, Flush, FlushAlpha };
    struct Polygon {
        PolyKind kind = PolyKind::World;
        std::vector<PolyVertex> vertices;
        TextureId texture = kNoTexture;
        uint32_t clip_mask = kAllClipPlanes;
    };

    std::vector<Call> calls;                     // jeder Aufruf in Reihenfolge
    std::vector<ViewParams> views;               // je set_view
    std::vector<Polygon> polygons;               // je submit_polygon
    std::vector<std::vector<uint32_t>> terrain;  // je draw_terrain die Kacheln
    int flushes = 0, flushes_with_hud = 0, alpha_flushes = 0;
    bool accept = true;  // Rückgabe von submit_polygon
    unsigned takes_threads = 1;
    ViewParams current_view;  // zuletzt gesetzte Ansicht, Rückgabe von view()

    void set_view(const ViewParams& view) override {
        current_view = view;
        views.push_back(view);
        calls.push_back(Call::SetView);
    }
    const ViewParams& view() const override { return current_view; }
    bool submit_polygon(PolyKind kind, std::span<const PolyVertex> vertices, TextureId texture,
                        uint32_t clip_mask = kAllClipPlanes) override {
        polygons.push_back(
            Polygon{kind, std::vector<PolyVertex>(vertices.begin(), vertices.end()), texture, clip_mask});
        calls.push_back(Call::Polygon);
        return accept;
    }
    void draw_terrain(std::span<const uint32_t> tiles) override {
        terrain.emplace_back(tiles.begin(), tiles.end());
        calls.push_back(Call::Terrain);
    }
    void flush(bool include_hud) override {
        ++flushes;
        if (include_hud) ++flushes_with_hud;
        calls.push_back(Call::Flush);
    }
    void flush_alpha() override {
        ++alpha_flushes;
        calls.push_back(Call::FlushAlpha);
    }
    unsigned threads() const override { return takes_threads; }
    bool prepare_polygon(const PolygonCall& p, PreparedPolygons& out) const override {
        out.polygons.push_back({p.texture, static_cast<uint32_t>(out.view.size()),
                                static_cast<uint32_t>(p.vertices.size()), p.clip_mask, p.kind, false});
        out.view.insert(out.view.end(), p.vertices.begin(), p.vertices.end());
        return accept;
    }
    void submit_prepared(const PreparedPolygons& prepared) override {
        const std::span<const PolyVertex> all(prepared.view);
        for (const PreparedPolygons::Polygon& p : prepared.polygons)
            submit_polygon(p.kind, all.subspan(p.first, p.count), p.texture, p.clip_mask);
    }
};

}  // namespace restta::render
