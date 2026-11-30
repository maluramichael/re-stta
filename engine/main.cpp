// restta.exe: eigene Engine für Starship Troopers: Terran Ascendancy. Liegt im Ordner einer Installation und spielt
// das Spiel mit deren Dateien. Meilenstein 0: Fenster, OpenGL, feste Taktung, Spielordner erkennen.
// Aufruf: restta.exe [--frames N]   (--frames: nach N Bildern beenden, für Tests ohne Eingabe)
#include "platform/platform.h"

#include <windows.h>
#include <GL/gl.h>

#include <cstdlib>
#include <cstring>

namespace {

namespace pf = restta::platform;

// Das Spiel tickt mit 30 Hz (docs/start-und-schleife.md); bis die Spiellogik da ist, nur als Takt der Schleife.
constexpr double kTickSeconds = 1.0 / 30.0;

bool looks_like_game_dir(const std::string& dir) {
    return pf::file_exists(dir + "Locale") && pf::file_exists(dir + "units") && pf::file_exists(dir + "missions");
}

int run(int max_frames) {
    const std::string dir = pf::exe_dir();
    pf::log("restta, Ordner %s", dir.c_str());
    if (!looks_like_game_dir(dir)) pf::log("Kein Spielordner (Locale, units, missions fehlen), weiter ohne Daten");

    pf::Window window;
    if (!window.open({})) return 1;
    const pf::GlInfo gl = window.gl_info();
    pf::log("OpenGL: %s | %s | %s", gl.vendor.c_str(), gl.renderer.c_str(), gl.version.c_str());

    double next = pf::now_seconds();
    int frames = 0;
    while (window.pump()) {
        const double t = pf::now_seconds();
        if (t < next) {
            pf::sleep_ms(1);
            continue;
        }
        next += kTickSeconds;
        if (t - next > 1.0) next = t;  // nach langem Hängen nicht aufholen
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        window.swap();
        if (max_frames > 0 && ++frames >= max_frames) break;
    }
    pf::log("Ende nach %d Bildern", frames);
    return 0;
}

}  // namespace

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR cmdline, int) {
    int max_frames = 0;
    if (const char* p = std::strstr(cmdline, "--frames ")) max_frames = std::atoi(p + 9);
    return run(max_frames);
}
