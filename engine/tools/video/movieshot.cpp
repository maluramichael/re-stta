// restta_movieshot: dekodiert alle Bilder der Intro-Videos (video::intro_movies(), Tabelle 0x58cf04) mit dem eigenen
// Indeo-5-Dekoder (video/indeo5.h, Paket w6-indeo) und schreibt je Video drei Bilder (erstes, mittleres, letztes) als
// PNG. Ohne Fenster und ohne OpenGL; --background wird nur angenommen, damit Aufrufe gleich aussehen wie bei den
// übrigen Werkzeugen.
//
// Aufruf: restta_movieshot [--data ORDNER] [--out ORDNER] [--yuv ORDNER] [--background]
//   --data   Spielordner (sonst RESTTA_DATA)
//   --out    Zielordner der PNG (Vorgabe ~/.claude/screenshots/re-stta/3251, ~ = USERPROFILE bzw. HOME); Namen
//            welle6-indeo-<video>-<bild>.png, <video> ohne Leerzeichen, <bild> ist die Nummer des Chunks
//   --yuv    zusätzlich je Video <video>.yuv: alle neuen Bilder roh als YUV 4:1:0 (Y, U, V je Bild, ohne
//            Null-Bilder), für den Abgleich mit einer unabhängigen Dekodierung; nur außerhalb des Repos ablegen
// Log: restta_movieshot.log neben der Exe, je Video Bilder, Fehler, Null-Bilder, Zeit je Bild (Mittel, größte).
// Exit 0 nur ohne Fehler beim Dekodieren und mit allen PNG.
#include "assets/png.h"
#include "core/files.h"
#include "core/log.h"
#include "platform/platform.h"
#include "video/avi.h"
#include "video/indeo5.h"
#include "video/video_table.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace {

namespace pf = restta::platform;
namespace rlog = restta::log;
namespace files = restta::files;
namespace video = restta::video;

struct Options {
    std::string data;
    std::string out;
    std::string yuv;
};

std::string home_path(const std::string& rest) {
    const char* home = std::getenv("USERPROFILE");
    if (!home || !*home) home = std::getenv("HOME");
    if (!home || !*home) return {};
    std::string h = home;
    for (char& c : h)
        if (c == '\\') c = '/';
    if (h.back() != '/') h.push_back('/');
    return h + rest;
}

Options parse_args(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--background")) continue;
        if (!std::strcmp(argv[i], "--data") && i + 1 < argc) o.data = argv[++i];
        else if (!std::strcmp(argv[i], "--out") && i + 1 < argc) o.out = argv[++i];
        else if (!std::strcmp(argv[i], "--yuv") && i + 1 < argc) o.yuv = argv[++i];
        else rlog::warn("Unbekanntes Argument: %s", argv[i]);
    }
    if (o.data.empty()) {
        if (const char* env = std::getenv("RESTTA_DATA"); env && *env) o.data = env;
    }
    if (o.out.empty()) o.out = home_path(".claude/screenshots/re-stta/3251");
    return o;
}

// "FMV/Hasbro Logo.avi" -> "hasbro-logo"
std::string video_slug(std::string_view path) {
    const size_t slash = path.find_last_of("/\\");
    std::string_view name = slash == std::string_view::npos ? path : path.substr(slash + 1);
    if (const size_t dot = name.rfind('.'); dot != std::string_view::npos) name = name.substr(0, dot);
    std::string s;
    for (char c : name) s.push_back(c == ' ' ? '-' : static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    return s;
}

int finish(int code) {
    rlog::info("Ende, Exit %d", code);
    rlog::close();
    return code;
}

}  // namespace

int restta_main(int argc, char** argv) {
    rlog::open(pf::exe_dir() + "restta_movieshot.log");
    const Options opt = parse_args(argc, argv);
    rlog::info("restta_movieshot: --data %s --out %s", opt.data.c_str(), opt.out.c_str());
    if (opt.data.empty()) {
        rlog::error("Kein Spielordner: --data ORDNER oder RESTTA_DATA");
        return finish(2);
    }
    if (opt.out.empty()) {
        rlog::error("Kein Zielordner: --out ORDNER (USERPROFILE und HOME fehlen)");
        return finish(2);
    }
    const files::FileSystem fs(opt.data);
    files::FileSystem out(opt.out);
    const std::string out_shown = opt.out.back() == '/' || opt.out.back() == '\\' ? opt.out : opt.out + "/";
    files::FileSystem yuv_out(opt.yuv);

    int failures = 0;
    for (std::string_view path : video::intro_movies()) {
        const std::string slug = video_slug(path);
        auto file = video::AviFile::open(fs, path);
        if (!file.ok()) {
            rlog::error("%.*s: %s", static_cast<int>(path.size()), path.data(), file.error().c_str());
            ++failures;
            continue;
        }
        const int vs = file->find_stream(video::StreamType::Video);
        if (vs < 0 || !file->streams()[static_cast<size_t>(vs)].video) {
            rlog::error("%s: kein Videostrom", slug.c_str());
            ++failures;
            continue;
        }
        const video::BitmapInfo& bi = *file->streams()[static_cast<size_t>(vs)].video;
        const size_t count = file->chunk_count(vs);
        const size_t shots[3] = {0, count / 2, count ? count - 1 : 0};

        video::Indeo5Decoder dec(bi.width, bi.height);
        std::vector<uint8_t> raw;
        int errors = 0, nulls = 0, written = 0;
        double total = 0, worst = 0;
        for (size_t i = 0; i < count; ++i) {
            auto chunk = file->read_chunk(vs, i);
            if (!chunk.ok()) {
                rlog::error("%s Bild %zu: %s", slug.c_str(), i, chunk.error().c_str());
                ++errors;
                continue;
            }
            const double t0 = pf::now_seconds();
            auto r = dec.decode(*chunk);
            const double dt = pf::now_seconds() - t0;
            total += dt;
            worst = std::max(worst, dt);
            if (!r.ok()) {
                if (errors < 20) rlog::error("%s Bild %zu: %s", slug.c_str(), i, r.error().c_str());
                ++errors;
            } else if (!r->changed) {
                ++nulls;
            } else if (!opt.yuv.empty()) {
                const video::YuvFrame& f = dec.frame();
                raw.insert(raw.end(), f.y.begin(), f.y.end());
                raw.insert(raw.end(), f.u.begin(), f.u.end());
                raw.insert(raw.end(), f.v.begin(), f.v.end());
            }
            if (std::find(std::begin(shots), std::end(shots), i) == std::end(shots)) continue;
            const video::YuvFrame& f = dec.frame();
            const std::vector<uint8_t> rgba = video::yuv410_to_rgba(f);
            const std::vector<uint8_t> png = restta::assets::encode_png_rgba(f.width, f.height, rgba);
            char name[160];
            std::snprintf(name, sizeof(name), "welle6-indeo-%s-%04zu.png", slug.c_str(), i);
            if (png.empty() || !out.write_all(name, png)) {
                rlog::error("%s nicht geschrieben", name);
                ++failures;
            } else {
                ++written;
                rlog::info("%s%s (%dx%d)", out_shown.c_str(), name, f.width, f.height);
            }
        }
        if (!opt.yuv.empty() && !yuv_out.write_all(slug + ".yuv", raw)) {
            rlog::error("%s.yuv nicht geschrieben", slug.c_str());
            ++failures;
        }
        const double per = count ? total / static_cast<double>(count) : 0.0;
        rlog::info("%s: %zu Bilder, %d Fehler, %d Null-Bilder, %d PNG, %dx%d%s, Zeit je Bild %.2f ms (größte %.2f ms)",
                   slug.c_str(), count, errors, nulls, written, dec.width(), dec.height(),
                   dec.scalable() ? " mit Wavelet-Bändern" : "", per * 1000.0, worst * 1000.0);
        failures += errors;
    }
    return finish(failures ? 1 : 0);
}
