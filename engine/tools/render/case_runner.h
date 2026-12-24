// Prüffälle der GL-Werkzeuge (restta_gltest, restta_texview): je Bild ein Fall reihum, Prüfungen per glReadPixels.
#pragma once

#include "core/log.h"
#include "platform/platform.h"
#include "render/blend_state.h"
#include "render/gl_api.h"
#include "render/gl_backend.h"
#include "tools/tool_checks.h"
#include "tools/tool_window.h"

#include <cstddef>
#include <vector>

namespace restta::tools {

// Durchgang 5 (Multiplikation) für render::blend_state.
enum class Pass5 { Off, On };

inline render::BlendState blend_for(render::BlendMode mode, Pass5 pass5) {
    return render::blend_state(mode, pass5 == Pass5::On);
}

inline constexpr bool kNoMipmaps = false;

// Keine Textur gebunden (Name 0).
inline void unbind_texture(render::GlBackend& gl) {
    gl.bind_texture(0, kNoMipmaps);
}

enum class GlOpened { Yes, NoWindow, NoApi, NoBackend };

// Fenster, GL-Funktionen und GlBackend öffnen. Fehler mit Logzeile, danach ist das Fenster wieder zu.
inline GlOpened open_gl_backend(platform::Window& window, render::GlApi& api, render::GlBackend& backend,
                                const WindowSpec& spec) {
    if (!open_window(window, spec)) return GlOpened::NoWindow;
    if (const Status st = render::load_gl_api(api); !st) {
        log::error("GL-API: %s", st.error().c_str());
        window.close();
        return GlOpened::NoApi;
    }
    if (const Status st = backend.init(api); !st) {
        log::error("GL-Backend: %s", st.error().c_str());
        window.close();
        return GlOpened::NoBackend;
    }
    return GlOpened::Yes;
}

template <class Context>
struct Case {
    const char* name;
    void (*run)(Context&);
};

struct CaseRuns {
    int frames = 0;
    int missing = 0;  // Fälle, die nie liefen
};

// Fälle reihum, bis max_frames Bilder (0: ohne Grenze), Esc oder das Fenster zu ist. Der erste Lauf eines Falls
// loggt jede Prüfung, spätere nur Fehler. Context braucht window, check (PixelChecker*), win_w und win_h.
template <class Context, size_t N>
CaseRuns run_cases(Context& ctx, const Case<Context> (&cases)[N], int max_frames) {
    constexpr int kCount = static_cast<int>(N);
    PixelChecker& check = *ctx.check;
    platform::Window& window = *ctx.window;
    std::vector<int> runs(N, 0);
    CaseRuns out;
    bool running = true;
    while (running && (max_frames <= 0 || out.frames < max_frames) && window.pump()) {
        platform::Event e;
        while (window.poll_event(e)) {
            if (e.type == platform::EventType::KeyDown && e.key == platform::Key::Escape) running = false;
        }
        window.size(ctx.win_w, ctx.win_h);
        const int k = out.frames % kCount;
        check.verbose = runs[k] == 0;
        if (check.verbose) log::info("Fall %d: %s", k + 1, cases[k].name);
        cases[k].run(ctx);
        ++runs[k];
        check.plain(render::check_gl_errors(cases[k].name), "keine OpenGL-Fehler");
        window.swap();
        ++out.frames;
    }
    for (int k = 0; k < kCount; ++k) {
        if (runs[k] == 0) {
            log::error("Fall %s nicht gelaufen (zu wenige Bilder)", cases[k].name);
            ++out.missing;
        }
    }
    return out;
}

// Schlusszeile der Fall-Werkzeuge; true, wenn alles passt.
inline bool report_cases(const CaseRuns& runs, const PixelChecker& check) {
    const bool pass = check.failed == 0 && runs.missing == 0;
    log::write(pass ? log::Level::Info : log::Level::Error,
               "Ende nach %d Bildern: %d Prüfungen ok, %d Fehler, %d Fälle fehlen: %s", runs.frames, check.ok,
               check.failed, runs.missing, pass ? "alles ok" : "FEHLER");
    return pass;
}

}  // namespace restta::tools
