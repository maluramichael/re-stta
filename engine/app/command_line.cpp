// Startschalter (app/command_line.h).
#include "app/command_line.h"

#include "core/text.h"
#include "data/scan.h"

#include <cstdint>

namespace restta::app {

namespace {

// Zahl hinter einem Originalschalter wie sscanf("<name> %d") im Original: %d auf das nächste Argument.
// Nur wenn sie passt, wird das Argument verbraucht.
bool next_original_int(std::span<const std::string_view> args, size_t& i, int& out) {
    if (i + 1 >= args.size()) return false;
    int32_t v = 0;
    data::Scanner s(args[i + 1]);
    s.i32(v);
    if (s.fields() != 1) return false;
    out = v;
    ++i;
    return true;
}

// Zahl hinter einem eigenen Schalter: ganzes Argument, nicht negativ.
bool next_own_int(std::span<const std::string_view> args, size_t& i, int& out, CommandLine& cl) {
    const std::string_view name = args[i];
    if (i + 1 >= args.size()) {
        cl.warnings.push_back("Startschalter " + std::string(name) + " ohne Wert");
        return false;
    }
    int32_t v = 0;
    if (!text::parse_int(args[i + 1], v) || v < 0) {
        cl.warnings.push_back("Startschalter " + std::string(name) + ": kein gültiger Wert: " +
                              std::string(args[i + 1]));
        ++i;  // der Wert gehört zum Schalter, auch wenn er nicht passt
        return false;
    }
    out = v;
    ++i;
    return true;
}

}  // namespace

CommandLine parse_command_line(std::span<const std::string_view> args) {
    CommandLine cl;
    for (size_t i = 0; i < args.size(); ++i) {
        const std::string_view a = args[i];
        int v = 0;
        // Originalschalter in der Reihenfolge von game_winmain 0x401b10.
        if (a == "sound") {
            // ORIGINAL: ohne Zahl bleibt der Ton an (sscanf scheitert, die Vorgabe 1 bleibt).
            if (next_original_int(args, i, v)) cl.sound = v != 0;
        } else if (a == "sounddevice") {
            cl.sound_device = next_original_int(args, i, v) ? v : 0;
        } else if (a == "soundsoftwareonly") {
            cl.sound_software_only = true;
        } else if (a == "soundsetlatency") {
            cl.sound_latency = next_original_int(args, i, v) ? v : 0;
        } else if (a == "nonexclusive") {
            cl.nonexclusive = true;
        } else if (a == "nomovies") {
            cl.no_movies = true;
        } else if (a == "debuglog") {
            cl.debug_log = true;
        } else if (a == "cbugeye") {
            cl.cbugeye = true;
        }
        // Eigene Schalter.
        else if (a == "--frames") {
            if (next_own_int(args, i, v, cl)) cl.frames = v;
        } else if (a == "--ticks") {
            if (next_own_int(args, i, v, cl)) cl.ticks = v;
        } else if (a == "--data") {
            if (i + 1 < args.size()) cl.data_dir = std::string(args[++i]);
            else cl.warnings.push_back("Startschalter --data ohne Ordner");
        } else if (a == "--fullscreen") {
            cl.fullscreen = true;
        } else if (a == "--background") {
            cl.background = true;
        } else if (a == "--tone") {
            cl.tone = true;
        } else if (a == "--nosound") {
            cl.no_sound = true;
        } else if (a == "--novsync") {
            cl.no_vsync = true;
        } else if (a == "--debug") {
            cl.debug = true;
        } else {
            cl.warnings.push_back("Unbekanntes Argument: " + std::string(a));
        }
    }
    return cl;
}

CommandLine parse_command_line(int argc, const char* const* argv) {
    std::vector<std::string_view> args;
    for (int i = 1; i < argc; ++i) args.emplace_back(argv[i] ? argv[i] : "");
    return parse_command_line(std::span<const std::string_view>(args));
}

}  // namespace restta::app
