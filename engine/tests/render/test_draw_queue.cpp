// Tests der Zeichen-Warteschlange (docs/engine/renderer.md 3.5, Paket R6).
#include "test.h"

#include "render/draw_queue.h"

#include <array>
#include <cmath>
#include <limits>
#include <vector>

using namespace restta::render;

namespace {

// Polygon mit n Ecken; x zählt die Ecken, y trägt eine Kennung.
std::vector<ScreenVertex> poly(int n, float tag = 0.0f) {
    std::vector<ScreenVertex> v(static_cast<size_t>(n));
    for (int i = 0; i < n; ++i) {
        v[static_cast<size_t>(i)].x = static_cast<float>(i);
        v[static_cast<size_t>(i)].y = tag;
    }
    return v;
}

std::vector<float> zs(int n, float z) {
    return std::vector<float>(static_cast<size_t>(n), z);
}

std::vector<int> passes_of(const DrawList& l) {
    std::vector<int> r;
    r.reserve(l.batches.size());
    for (const DrawBatch& b : l.batches) r.push_back(static_cast<int>(b.pass));
    return r;
}

std::vector<uint32_t> textures_of(const DrawList& l) {
    std::vector<uint32_t> r;
    r.reserve(l.batches.size());
    for (const DrawBatch& b : l.batches) r.push_back(b.texture);
    return r;
}

bool same(const std::vector<int>& a, const std::vector<int>& b) {
    return a == b;
}
bool same(const std::vector<uint32_t>& a, const std::vector<uint32_t>& b) {
    return a == b;
}

// Schalter für DrawQueue::enable_pass.
constexpr bool kPassOn = true;
constexpr bool kPassOff = false;

// Eine Fläche in Durchgang i, Textur = Index + 1.
bool submit_pass_face(DrawQueue& q, int i) {
    const Pass p = static_cast<Pass>(i);
    const auto v = poly(4, static_cast<float>(i));
    if (pass_desc(p).sorted)
        return q.submit_sorted(static_cast<TextureId>(i + 1), v, zs(4, -5.0f), SortParams{1.0f, 0.01f});
    return q.submit(p, static_cast<TextureId>(i + 1), v);
}

// Eine Fläche in jeden Durchgang, Textur = Index + 1.
void fill_all_passes(DrawQueue& q) {
    for (int i = 0; i < kPassCount; ++i) REQUIRE(submit_pass_face(q, i));
}

const std::vector<int> all_unsorted{0, 1, 2, 3, 4, 5, 6, 7, 9, 11, 8, 10};
const std::vector<int> no_hud{0, 1, 2, 3, 4, 5, 6, 7, 9, 11, 8};

}  // namespace

TEST("render: Sortierwert aus Sichtraum-z") {
    const std::array<float, 4> z{-2.0f, -2.0f, -4.0f, -4.0f};
    CHECK_NEAR(sort_value(z, SortParams{1.0f, 0.5f}), 1.0f, 1e-6);  // (3 - 1) * 0.5
    CHECK_NEAR(sort_value(z, SortParams{3.0f, 1.0f}), 0.0f, 1e-6);
    CHECK_EQ(sort_value(std::span<const float>{}, SortParams{}), 0.0f);
}

TEST("render: Fachberechnung, Grenzen und 0x3ff") {
    CHECK_EQ(sort_bin(0.0f), 0);
    CHECK_EQ(sort_bin(0.25f), 256);
    CHECK_EQ(sort_bin(1023.4f / 1024.0f), 1023);
    CHECK_EQ(sort_bin(1.0f), 0x3ff);               // 1024 -> höchstens 0x3ff
    CHECK_EQ(sort_bin(1023.5f / 1024.0f), 0x3ff);  // rundet auf 1024, dann 0x3ff
    CHECK_EQ(sort_bin(5.0f), 0x3ff);
    CHECK_EQ(sort_bin(1e30f), 0x3ff);
    // ABWEICHUNG (Original: Index vor dem Feld): negativ und NaN ergeben Fach 0.
    CHECK_EQ(sort_bin(-0.1f), 0);
    CHECK_EQ(sort_bin(-1e30f), 0);
    CHECK_EQ(sort_bin(std::numeric_limits<float>::quiet_NaN()), 0);
    CHECK_EQ(sort_bin(-0.4f / 1024.0f), 0);
}

TEST("render: Fach rundet zur geraden Zahl") {
    // ORIGINAL: fistp im Vorgabemodus (bucket_insert_sorted_1000d040).
    CHECK_EQ(sort_bin(0.5f / 1024.0f), 0);
    CHECK_EQ(sort_bin(1.5f / 1024.0f), 2);
    CHECK_EQ(sort_bin(2.5f / 1024.0f), 2);
    CHECK_EQ(sort_bin(3.5f / 1024.0f), 4);
    CHECK_EQ(sort_bin(2.6f / 1024.0f), 3);
}

TEST("render: Fächer in Dreiecke, Reihenfolge der Indizes") {
    DrawQueue q;
    REQUIRE(q.submit(Pass::World, 7, poly(5)));
    REQUIRE(q.submit(Pass::World, 7, poly(3)));
    DrawList out;
    q.flush(FlushKind::All, out);
    REQUIRE(out.batches.size() == 1u);
    const DrawBatch& b = out.batches[0];
    CHECK(b.primitive == Primitive::Triangles);
    CHECK_EQ(b.texture, 7u);
    CHECK_EQ(b.vertex_count, 8u);
    const std::vector<uint16_t> expect{0, 1, 2, 0, 2, 3, 0, 3, 4, 5, 6, 7};
    REQUIRE(b.index_count == expect.size());
    for (size_t i = 0; i < expect.size(); ++i) CHECK_EQ(out.indices[b.first_index + i], expect[i]);
    CHECK(b.blend == BlendMode::Alpha6);
    CHECK(!b.cull);
}

TEST("render: Batchteilung an 1000 Vertices") {
    DrawQueue q;
    for (int i = 0; i < 250; ++i) REQUIRE(q.submit(Pass::World, 1, poly(4)));
    DrawList out;
    q.flush(FlushKind::All, out);
    REQUIRE(out.batches.size() == 1u);
    CHECK_EQ(out.batches[0].vertex_count, 1000u);
    CHECK_EQ(out.batches[0].index_count, 1500u);

    out.clear();
    for (int i = 0; i < 251; ++i) REQUIRE(q.submit(Pass::World, 1, poly(4)));
    q.flush(FlushKind::All, out);
    REQUIRE(out.batches.size() == 2u);
    CHECK_EQ(out.batches[0].vertex_count, 1000u);
    CHECK_EQ(out.batches[1].vertex_count, 4u);
    CHECK_EQ(out.batches[1].texture, 1u);
    // Indizes zählen ab dem ersten Vertex des Batches.
    CHECK_EQ(out.indices[out.batches[1].first_index], 0);

    out.clear();
    for (int i = 0; i < 334; ++i) REQUIRE(q.submit(Pass::World, 1, poly(3)));
    q.flush(FlushKind::All, out);
    REQUIRE(out.batches.size() == 2u);
    CHECK_EQ(out.batches[0].vertex_count, 999u);
    CHECK_EQ(out.batches[1].vertex_count, 3u);
}

TEST("render: Batchteilung an den Indizes (Terrain 0x100 / 0x300)") {
    // 10 Vertices und 0x60 Indizes je Aufruf: nach 8 Aufrufen sind 0x300 Indizes voll, Vertices erst 80 von 0x100.
    std::vector<uint16_t> idx;
    for (int t = 0; t < 32; ++t) {
        idx.push_back(0);
        idx.push_back(static_cast<uint16_t>(1 + t % 8));
        idx.push_back(static_cast<uint16_t>(2 + t % 8));
    }
    REQUIRE(idx.size() == 0x60u);
    DrawQueue q;
    for (int i = 0; i < 9; ++i)
        REQUIRE(q.submit_triangles(Pass::TerrainSecond, 4, {poly(10), idx}, kTerrainBatchLimits));
    DrawList out;
    q.flush(FlushKind::All, out);
    REQUIRE(out.batches.size() == 2u);
    CHECK_EQ(out.batches[0].vertex_count, 80u);
    CHECK_EQ(out.batches[0].index_count, 0x300u);
    CHECK_EQ(out.batches[1].vertex_count, 10u);
    CHECK_EQ(out.batches[1].index_count, 0x60u);
    // Zweiter Aufruf im ersten Batch: Indizes um 10 verschoben.
    CHECK_EQ(out.indices[out.batches[0].first_index + 0x60 + 1], 11);
    CHECK_EQ(out.indices[out.batches[1].first_index + 1], 1);
    CHECK(out.batches[0].cull);
}

TEST("render: großes Polygon bekommt eigenen Batch") {
    DrawQueue q;
    REQUIRE(q.submit(Pass::World, 1, poly(4)));
    REQUIRE(q.submit(Pass::World, 1, poly(1200)));
    DrawList out;
    q.flush(FlushKind::All, out);
    REQUIRE(out.batches.size() == 2u);
    CHECK_EQ(out.batches[1].vertex_count, 1200u);
    CHECK_EQ(out.batches[1].index_count, 3u * 1198u);
}

TEST("render: Texturen in Reihenfolge der ersten Nutzung") {
    DrawQueue q;
    REQUIRE(q.submit(Pass::World, 3, poly(3)));
    REQUIRE(q.submit(Pass::World, 1, poly(3)));
    REQUIRE(q.submit(Pass::World, 3, poly(4)));
    REQUIRE(q.submit(Pass::World, 2, poly(3)));
    REQUIRE(q.submit(Pass::World, 1, poly(3)));
    DrawList out;
    q.flush(FlushKind::All, out);
    CHECK(same(textures_of(out), std::vector<uint32_t>{3, 1, 2}));
    REQUIRE(out.batches.size() == 3u);
    CHECK_EQ(out.batches[0].vertex_count, 7u);
    CHECK_EQ(out.batches[1].vertex_count, 6u);
    // Nach dem Flush beginnt die Reihenfolge neu.
    out.clear();
    REQUIRE(q.submit(Pass::World, 2, poly(3)));
    REQUIRE(q.submit(Pass::World, 3, poly(3)));
    q.flush(FlushKind::All, out);
    CHECK(same(textures_of(out), std::vector<uint32_t>{2, 3}));
}

TEST("render: ausgeschaltete Pässe verwerfen beim Flush") {
    DrawQueue q;
    CHECK(q.pass_enabled(Pass::World));
    q.enable_pass(Pass::World, kPassOff);
    REQUIRE(q.submit(Pass::World, 1, poly(4)));
    REQUIRE(q.submit(Pass::Additive, 1, poly(4)));
    DrawList out;
    q.flush(FlushKind::All, out);
    CHECK(same(passes_of(out), std::vector<int>{8}));
    CHECK_EQ(q.pending_vertices(Pass::World), 0u);
    // Wieder an: nichts nachgeliefert, der Inhalt ist weg.
    q.enable_pass(Pass::World, kPassOn);
    out.clear();
    q.flush(FlushKind::All, out);
    CHECK(out.batches.empty());

    // Maßgeblich ist der Zustand beim Flush, nicht beim Sammeln.
    REQUIRE(q.submit(Pass::World, 1, poly(4)));
    q.enable_pass(Pass::World, kPassOff);
    q.flush(FlushKind::All, out);
    CHECK(out.batches.empty());
    q.enable_pass(Pass::World, kPassOn);

    // Sortierter Pass ebenso.
    REQUIRE(q.submit_sorted(1, poly(4), zs(4, -3.0f), SortParams{1.0f, 0.1f}));
    q.enable_pass(Pass::AlphaSorted, kPassOff);
    q.flush(FlushKind::Alpha, out);
    CHECK(out.batches.empty());
    CHECK_EQ(q.pending_vertices(Pass::AlphaSorted), 0u);
    q.enable_pass(Pass::AlphaSorted, kPassOn);
    q.flush(FlushKind::Alpha, out);
    CHECK(out.batches.empty());
}

TEST("render: Flush-Arten liefern genau ihre Pässe") {
    {
        DrawQueue q;
        fill_all_passes(q);
        DrawList out;
        q.flush(FlushKind::All, out);
        CHECK(same(passes_of(out), all_unsorted));
        CHECK_EQ(q.pending_vertices(Pass::AlphaSorted), 4u);  // nicht betroffen
        q.flush(FlushKind::Alpha, out);                       // an dieselbe Liste angehängt
        std::vector<int> expect = all_unsorted;
        expect.push_back(12);
        CHECK(same(passes_of(out), expect));
        // Bereiche bleiben nach dem Anhängen gültig.
        const DrawBatch& last = out.batches.back();
        CHECK(last.primitive == Primitive::Fan);
        CHECK_EQ(last.vertex_count, 4u);
        CHECK_EQ(last.index_count, 0u);
        CHECK_EQ(out.vertices[last.first_vertex].y, 12.0f);
        for (const DrawBatch& b : out.batches) CHECK_EQ(out.vertices[b.first_vertex].y, static_cast<float>(b.pass));
    }
    {
        DrawQueue q;
        fill_all_passes(q);
        DrawList out;
        q.flush(FlushKind::NoHud, out);
        CHECK(same(passes_of(out), no_hud));
        CHECK_EQ(q.pending_vertices(Pass::Hud), 4u);
        out.clear();
        q.flush(FlushKind::Hud, out);
        CHECK(same(passes_of(out), std::vector<int>{10}));
    }
    {
        DrawQueue q;
        fill_all_passes(q);
        DrawList out;
        q.flush(FlushKind::Alpha, out);
        CHECK(same(passes_of(out), std::vector<int>{12}));
        for (int i = 0; i < kPassCount; ++i) {
            if (i != 12) CHECK_EQ(q.pending_vertices(static_cast<Pass>(i)), 4u);
        }
    }
    {
        DrawQueue q;
        fill_all_passes(q);
        DrawList out;
        q.flush(FlushKind::Hud, out);
        CHECK(same(passes_of(out), std::vector<int>{10}));
    }
    {
        DrawQueue q;
        fill_all_passes(q);
        DrawList out;
        q.flush(FlushKind::EndScene, out);
        std::vector<int> expect = all_unsorted;
        expect.push_back(12);
        CHECK(same(passes_of(out), expect));
        for (int i = 0; i < kPassCount; ++i) CHECK_EQ(q.pending_vertices(static_cast<Pass>(i)), 0u);
    }
}

TEST("render: Maler-Reihenfolge fern nach nah mit überlappenden Alpha-Quads") {
    DrawQueue q;
    const SortParams sp{1.0f, 1.0f / 99.0f};  // near 1, far 100
    // Nah zuerst abgeschickt, dann fern, dann Mitte.
    REQUIRE(q.submit_sorted(1, poly(4, 1.0f), zs(4, -2.0f), sp));
    REQUIRE(q.submit_sorted(2, poly(4, 2.0f), zs(4, -10.0f), sp));
    REQUIRE(q.submit_sorted(3, poly(4, 3.0f), zs(4, -5.0f), sp));
    // Ecken verschieden tief: Mittel zählt (-20 und -60 -> 40, am weitesten).
    REQUIRE(q.submit_sorted(4, poly(4, 4.0f), std::vector<float>{-20.0f, -60.0f, -20.0f, -60.0f}, sp));
    DrawList out;
    q.flush(FlushKind::Alpha, out);
    CHECK(same(textures_of(out), std::vector<uint32_t>{4, 2, 3, 1}));
    for (const DrawBatch& b : out.batches) {
        CHECK(b.pass == Pass::AlphaSorted);
        CHECK(b.primitive == Primitive::Fan);
        CHECK(b.blend == BlendMode::Alpha6);
        CHECK_EQ(b.vertex_count, 4u);
        CHECK_EQ(out.vertices[b.first_vertex].y, static_cast<float>(b.texture));
    }
}

TEST("render: Sortierung im Fach, gleiche Werte stabil") {
    DrawQueue q;
    const SortParams sp{0.0f, 0.001f};
    // z = -10 und -10.2: s = 0.01 und 0.0102, beide in Fach 10.
    CHECK_EQ(sort_bin(sort_value(zs(4, -10.0f), sp)), 10);
    CHECK_EQ(sort_bin(sort_value(zs(4, -10.2f), sp)), 10);
    REQUIRE(q.submit_sorted(1, poly(4), zs(4, -10.0f), sp));
    REQUIRE(q.submit_sorted(2, poly(4), zs(4, -10.2f), sp));
    REQUIRE(q.submit_sorted(3, poly(4), zs(4, -10.0f), sp));
    REQUIRE(q.submit_sorted(4, poly(4), zs(4, -10.2f), sp));
    REQUIRE(q.submit_sorted(5, poly(4), zs(4, -10.0f), sp));
    DrawList out;
    q.flush(FlushKind::Alpha, out);
    CHECK(same(textures_of(out), std::vector<uint32_t>{2, 4, 1, 3, 5}));
}

TEST("render: Schalter Pass 5 macht Mischart 0 zur Multiplikation") {
    DrawQueue q;
    auto fill = [&] {
        REQUIRE(q.submit(Pass::TerrainSecond, 1, poly(3)));
        REQUIRE(q.submit(Pass::Layer7, 1, poly(3)));
        REQUIRE(q.submit(Pass::World, 1, poly(3)));
        REQUIRE(q.submit(Pass::TerrainFirst, 1, poly(3)));
    };
    fill();
    DrawList out;
    q.flush(FlushKind::All, out);
    REQUIRE(out.batches.size() == 4u);
    for (const DrawBatch& b : out.batches) CHECK_EQ(b.multiply, b.blend == BlendMode::Opaque0);
    CHECK(out.batches[1].multiply);  // TerrainSecond (Schlüssel 15)

    // Ausgeschaltet beim Flush: keine Multiplikation, auch wenn beim Sammeln noch an.
    out.clear();
    fill();
    q.enable_pass(Pass::Layer5, kPassOff);
    q.flush(FlushKind::All, out);
    REQUIRE(out.batches.size() == 4u);
    for (const DrawBatch& b : out.batches) CHECK(!b.multiply);
}

TEST("render: Flag 0x1000000 zeichnet volle Batches sofort") {
    // ORIGINAL: feature_node_release_10009360 bei Pass 0 und 5.
    DrawQueue q;
    for (int i = 0; i < 250; ++i) REQUIRE(q.submit(Pass::TerrainFirst, 1, poly(4, 1.0f)));  // A voll
    REQUIRE(q.submit(Pass::TerrainFirst, 2, poly(4, 2.0f)));                                // B
    REQUIRE(q.submit(Pass::TerrainFirst, 1, poly(4, 3.0f)));                                // A läuft über
    CHECK_EQ(q.pending_vertices(Pass::TerrainFirst), 8u);
    // Schon abgeschickt: kommt beim nächsten Flush jeder Art zuerst, hier FlushAlpha.
    DrawList out;
    q.flush(FlushKind::Alpha, out);
    REQUIRE(out.batches.size() == 1u);
    CHECK(out.batches[0].pass == Pass::TerrainFirst);
    CHECK_EQ(out.batches[0].texture, 1u);
    CHECK_EQ(out.batches[0].vertex_count, 1000u);
    // Das Fach A behält seinen Platz vor B.
    out.clear();
    q.flush(FlushKind::All, out);
    CHECK(same(textures_of(out), std::vector<uint32_t>{1, 2}));
    REQUIRE(out.batches.size() == 2u);
    CHECK_EQ(out.vertices[out.batches[0].first_vertex].y, 3.0f);

    // Ohne Flag (World) bleibt alles bis zum Flush liegen.
    for (int i = 0; i < 251; ++i) REQUIRE(q.submit(Pass::World, 1, poly(4)));
    out.clear();
    q.flush(FlushKind::Alpha, out);
    CHECK(out.batches.empty());
    CHECK_EQ(q.pending_vertices(Pass::World), 1004u);
    q.clear();

    // Beim Überlauf ausgeschaltet: sofort verworfen, nicht nachgeliefert.
    q.enable_pass(Pass::Layer5, kPassOff);
    for (int i = 0; i < 251; ++i) REQUIRE(q.submit(Pass::Layer5, 1, poly(4)));
    q.enable_pass(Pass::Layer5, kPassOn);
    out.clear();
    q.flush(FlushKind::All, out);
    REQUIRE(out.batches.size() == 1u);
    CHECK_EQ(out.batches[0].vertex_count, 4u);
}

TEST("render: Warteschlange lehnt Ungültiges ab") {
    DrawQueue q;
    CHECK(!q.submit(Pass::World, 1, poly(2)));
    CHECK(!q.submit(Pass::AlphaSorted, 1, poly(4)));
    CHECK(!q.submit_sorted(1, poly(4), zs(3, -2.0f), SortParams{}));
    CHECK(!q.submit_sorted(1, poly(2), zs(2, -2.0f), SortParams{}));
    const std::vector<uint16_t> bad{0, 1, 5};
    CHECK(!q.submit_triangles(Pass::World, 1, {poly(3), bad}, kPolygonBatchLimits));
    const std::vector<uint16_t> two{0, 1};
    CHECK(!q.submit_triangles(Pass::World, 1, {poly(3), two}, kPolygonBatchLimits));
    const std::vector<uint16_t> three{0, 1, 2};
    CHECK(!q.submit_triangles(Pass::AlphaSorted, 1, {poly(3), three}, kPolygonBatchLimits));
    DrawList out;
    q.flush(FlushKind::EndScene, out);
    CHECK(out.batches.empty());
    CHECK(out.vertices.empty());
}

TEST("render: neighbouring fans of one texture become one triangle list in the same order") {
    DrawQueue q;
    const SortParams params{0.0f, 1.0f / 100.0f};
    // Far to near: two of texture 1, one of texture 2, one of texture 1.
    REQUIRE(q.submit_sorted(1, poly(3), zs(3, -40.0f), params));
    REQUIRE(q.submit_sorted(1, poly(4), zs(4, -30.0f), params));
    REQUIRE(q.submit_sorted(2, poly(3), zs(3, -20.0f), params));
    REQUIRE(q.submit_sorted(1, poly(3), zs(3, -10.0f), params));
    DrawList out;
    q.flush(FlushKind::Alpha, out);
    REQUIRE(out.batches.size() == 4u);
    std::vector<uint16_t> indices;
    const FanRun first = join_fans(out, 0, indices);
    CHECK_EQ(first.end, 2u);
    CHECK_EQ(first.vertex_count, 7u);
    const std::vector<uint16_t> expect{0, 1, 2, 3, 4, 5, 3, 5, 6};
    REQUIRE(indices.size() == expect.size());
    for (size_t i = 0; i < expect.size(); ++i) CHECK_EQ(indices[i], expect[i]);
    CHECK_EQ(join_fans(out, 2, indices).end, 3u);
    CHECK_EQ(join_fans(out, 3, indices).end, 4u);
    CHECK_EQ(indices.size(), 3u);
}
