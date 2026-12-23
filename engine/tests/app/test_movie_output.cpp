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
        if (!live.contains(h) || rgba.size() != static_cast<size_t>(last_w) * last_h * 4u) {
            ++bad_updates;
            return false;
        }
        ++updates;
        return true;
    }
};

// Logzeilen der Senke capture; statisch, weil die Senke nach einem Abbruch eingehängt bleiben kann.
std::vector<std::string>& log_lines() {
    static std::vector<std::string> captured;
    return captured;
}
void capture(log::Level, const char* text, void*) {
    log_lines().emplace_back(text);
}
bool logged(const std::string& needle) {
    for (const std::string& l : log_lines())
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
    const files::FileSystem fs(test::temp_dir("app_movie_output"));
    FakeBackend backend;
    gfx::TextureRegistry textures(fs, &backend);
    debug::Registry reg;
    debug::set_active(&reg);
    {
        app::EngineMovieOutput out(fs, &textures, nullptr);
        debug::set_active(nullptr);
        log_lines().clear();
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
