// Tests der Engine-Seite des Filmbildschirms (app/movie_output.h, Paket w7-film): EngineMovieOutput mit einem
// Texturregister über einer Attrappe von TextureBackend, ohne SoundSystem. Debug-Befehl "movie" über ein eigenes
// Register (debug::set_active nur für die Dauer des Tests).
#include "test.h"

#include "app/movie_output.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "core/log.h"
#include "ui/canvas.h"

#include <set>
#include <string>
#include <vector>

using namespace restta;

namespace {

// Zählt create_streaming und update_rgba; legt die Fläche wie ein GL-Backend auf Zweierpotenzen an.
class FakeBackend final : public gfx::TextureBackend {
public:
    int streaming_created = 0, updates = 0, bad_updates = 0;
    std::vector<gfx::BackendHandle> destroyed;
    std::set<gfx::BackendHandle> live;
    gfx::BackendHandle next = 1;
    int last_w = 0, last_h = 0;

    gfx::BackendHandle create(const assets::Image&, std::span<const assets::Image>) override { return 0; }
    void destroy(gfx::BackendHandle h) override {
        destroyed.push_back(h);
        live.erase(h);
    }
    gfx::StreamingTexture create_streaming(int width, int height) override {
        ++streaming_created;
        gfx::StreamingTexture s;
        s.handle = next++;
        s.width = last_w = width;
        s.height = last_h = height;
        int pw = 1, ph = 1;
        while (pw < width) pw *= 2;
        while (ph < height) ph *= 2;
        s.u_max = static_cast<float>(width) / static_cast<float>(pw);
        s.v_max = static_cast<float>(height) / static_cast<float>(ph);
        live.insert(s.handle);
        return s;
    }
    bool update_rgba(gfx::BackendHandle h, std::span<const uint8_t> rgba) override {
        if (!live.count(h) || rgba.size() != static_cast<size_t>(last_w) * last_h * 4u) {
            ++bad_updates;
            return false;
        }
        ++updates;
        return true;
    }
};

std::vector<std::string> g_log;
void capture(log::Level, const char* text, void*) { g_log.emplace_back(text); }
bool logged(const std::string& needle) {
    for (const std::string& l : g_log)
        if (l.find(needle) != std::string::npos) return true;
    return false;
}

// Ausgabe des Debug-Befehls movie als Zeilen.
std::vector<std::string> movie_lines(const debug::Registry& reg) {
    const debug::Handler* h = reg.find("movie");
    if (!h) return {};
    debug::Output out;
    (*h)(debug::Args{}, out);
    return out.lines();
}
bool has_line(const std::vector<std::string>& lines, const std::string& line) {
    for (const std::string& l : lines)
        if (l == line) return true;
    return false;
}

constexpr float kTick = 1.0f / 30.0f;

}  // namespace

TEST("app: Filmausgabe ohne Datei liefert false und zeichnet schwarz") {
    files::FileSystem fs(test::temp_dir("app_movie_output"));
    FakeBackend backend;
    gfx::TextureRegistry textures(fs, &backend);
    debug::Registry reg;
    debug::set_active(&reg);
    {
        app::EngineMovieOutput out(fs, &textures, nullptr);
        debug::set_active(nullptr);
        g_log.clear();
        log::set_sink(&capture, nullptr);
        CHECK(!out.start("FMV/Hasbro Logo.avi"));
        log::set_sink(nullptr, nullptr);
        CHECK(logged("Film nicht abspielbar: FMV/Hasbro Logo.avi"));
        CHECK(!out.playing());
        CHECK(!out.tick(kTick));
        CHECK_EQ(backend.streaming_created, 0);
        ui::RecordingCanvas canvas;
        out.draw(canvas);
        REQUIRE(canvas.quads().size() == 1u);
        CHECK(canvas.quads()[0].texture == ui::kNoTexture);
        CHECK(canvas.quads()[0].dst == ui::RectF::xywh(0, 0, 640, 480));
        CHECK_EQ(canvas.quads()[0].colour, 0xff000000u);
        out.stop();  // ohne Film ohne Wirkung

        const auto lines = movie_lines(reg);
        CHECK(has_line(lines, "datei: FMV/Hasbro Logo.avi"));
        CHECK(has_line(lines, "laeuft: nein"));
        CHECK(has_line(lines, "bild: -1"));
        // Abmelden nur, solange dasselbe Register aktiv ist (Engine zerstört DebugConsole vor der Filmausgabe).
        debug::set_active(&reg);
    }
    CHECK(reg.find("movie") == nullptr);
    debug::set_active(nullptr);
}

TEST("app: Filmausgabe spielt Bluetongue mit Streaming-Textur bis zum Ende (Spieldateien)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    files::FileSystem fs(dir);
    FakeBackend backend;
    gfx::TextureRegistry textures(fs, &backend);
    debug::Registry reg;
    debug::set_active(&reg);
    app::EngineMovieOutput out(fs, &textures, nullptr);
    g_log.clear();
    const log::Level level = log::level();
    log::set_level(log::Level::Info);  // Film gestartet/zu Ende/abgebrochen sind Info-Zeilen
    log::set_sink(&capture, nullptr);

    REQUIRE(out.start("FMV/Bluetongue Logo.avi"));
    CHECK(out.playing());
    CHECK(logged("Film gestartet: FMV/Bluetongue Logo.avi (640x344, 379 Bilder, 29.97 B/s, Ton 44100 Hz)"));
    CHECK_EQ(backend.streaming_created, 1);
    CHECK_EQ(backend.last_w, 640);
    CHECK_EQ(backend.last_h, 344);
    CHECK_EQ(backend.updates, 1);  // Bild 0 schon beim Start
    const gfx::TextureId id = textures.find("movie:FMV/Bluetongue Logo.avi");
    REQUIRE(id != gfx::kNoTexture);
    REQUIRE(textures.info(id) != nullptr);
    CHECK(textures.info(id)->streaming);

    int steps = 0;
    while (out.tick(kTick) && steps < 1000) ++steps;
    CHECK(!out.playing());
    CHECK(steps > 370 && steps < 390);  // 12,65 s bei 30 Takten
    CHECK(backend.updates > 300);       // je neues Bild ein Hochladen (Null-Bilder nicht)
    CHECK(backend.updates <= 379);
    CHECK_EQ(backend.bad_updates, 0);
    CHECK(logged("Film zu Ende: FMV/Bluetongue Logo.avi, 379 Bilder"));

    // Nach dem Ende bleibt das letzte Bild bis stop (Ausblende des Bildschirms): schwarz, dann das Bild mittig 1:1.
    ui::RecordingCanvas canvas;
    out.draw(canvas);
    const auto quads = canvas.quads();
    REQUIRE(quads.size() == 2u);
    CHECK(quads[0].texture == ui::kNoTexture);
    CHECK_EQ(quads[0].colour, 0xff000000u);
    CHECK(quads[1].texture == id);
    CHECK(quads[1].dst == ui::RectF::xywh(0, 68, 640, 344));
    CHECK(quads[1].uv == (ui::RectF{0, 0, 640.0f / 1024.0f, 344.0f / 512.0f}));
    CHECK_EQ(quads[1].colour, 0xffffffffu);
    CHECK_EQ(canvas.clip_depth(), 0);

    auto lines = movie_lines(reg);
    CHECK(has_line(lines, "datei: FMV/Bluetongue Logo.avi"));
    CHECK(has_line(lines, "bild: 378"));
    CHECK(has_line(lines, "bilder: 379"));
    CHECK(has_line(lines, "laeuft: nein"));
    CHECK(has_line(lines, "fertig: ja"));
    CHECK(has_line(lines, "tonframes: 555828"));
    CHECK(has_line(lines, "fehler: 0"));

    out.stop();
    CHECK_EQ(backend.destroyed.size(), 1u);
    CHECK(textures.state(id) == gfx::TextureState::Failed);  // freigegeben
    CHECK(!logged("Film abgebrochen"));                      // natürliches Ende, kein Abbruch
    ui::RecordingCanvas after;
    out.draw(after);
    CHECK_EQ(after.quads().size(), 1u);

    // Zweiter Start desselben Films (Knopf Movies im Hauptmenü): eigener Texturname, Abbruch mitten im Film.
    REQUIRE(out.start("FMV/Bluetongue Logo.avi"));
    CHECK_EQ(backend.streaming_created, 2);
    CHECK(textures.find("movie:FMV/Bluetongue Logo.avi#2") != gfx::kNoTexture);
    for (int i = 0; i < 30; ++i) CHECK(out.tick(kTick));
    lines = movie_lines(reg);
    CHECK(has_line(lines, "laeuft: ja"));
    CHECK(has_line(lines, "fertig: nein"));
    CHECK(has_line(lines, "bild: 29"));
    out.stop();
    CHECK(!out.playing());
    CHECK(logged("Film abgebrochen: FMV/Bluetongue Logo.avi bei Bild 29"));
    CHECK_EQ(backend.destroyed.size(), 2u);
    CHECK(backend.live.empty());
    lines = movie_lines(reg);
    CHECK(has_line(lines, "laeuft: nein"));
    CHECK(has_line(lines, "fertig: nein"));

    // Ohne Texturregister: Film läuft ohne Bild.
    app::EngineMovieOutput blind(fs, nullptr, nullptr);
    REQUIRE(blind.start("FMV/Hasbro Logo.avi"));
    for (int i = 0; i < 10; ++i) CHECK(blind.tick(kTick));
    ui::RecordingCanvas black;
    blind.draw(black);
    CHECK_EQ(black.quads().size(), 1u);
    blind.stop();

    log::set_sink(nullptr, nullptr);
    log::set_level(level);
    debug::set_active(nullptr);
}
