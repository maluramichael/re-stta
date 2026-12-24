// Gemeinsames der Werkzeuge unter engine/tools (je Datei eine Exe mit restta_main): Argumente lesen, Spielordner aus
// RESTTA_DATA, Ende mit Exit-Code im Log.
#pragma once

#include "core/log.h"

#include <cstdlib>
#include <cstring>
#include <string>

namespace restta::tools {

// Liest argv der Reihe nach. Eine Option mit Wert gilt nur, wenn ein Wert folgt; sonst passt sie nicht und das
// Argument endet als unbekannt (wie die frühere Kette aus strcmp und i + 1 < argc).
class ArgReader {
public:
    ArgReader(int argc, char** argv) : argc_(argc), argv_(argv) {}

    bool next() { return ++index_ < argc_; }
    const char* current() const { return argv_[index_]; }
    bool is(const char* name) const { return !std::strcmp(argv_[index_], name); }
    bool has_value() const { return index_ + 1 < argc_; }
    const char* peek_value() const { return argv_[index_ + 1]; }  // nur mit has_value()
    const char* take_value() { return argv_[++index_]; }

    // Schalter ohne Wert: setzt on.
    bool flag(const char* name, bool& on) const {
        if (!is(name)) return false;
        on = true;
        return true;
    }
    bool value(const char* name, std::string& out) {
        if (!is(name) || !has_value()) return false;
        out = take_value();
        return true;
    }
    bool value(const char* name, int& out) {
        if (!is(name) || !has_value()) return false;
        out = std::atoi(take_value());
        return true;
    }
    bool value(const char* name, float& out) {
        if (!is(name) || !has_value()) return false;
        out = static_cast<float>(std::atof(take_value()));
        return true;
    }
    void unknown() const { log::warn("Unbekanntes Argument: %s", current()); }

private:
    int argc_ = 0;
    char** argv_ = nullptr;
    int index_ = 0;
};

// Werkzeuge, die nur --frames N und --background kennen.
struct FrameOptions {
    int max_frames = 0;
    bool background = false;
};

// frames: Vorgabe für --frames.
inline FrameOptions parse_frame_options(int argc, char** argv, int frames) {
    FrameOptions o;
    o.max_frames = frames;
    for (ArgReader a(argc, argv); a.next();) {
        if (!a.value("--frames", o.max_frames) && !a.flag("--background", o.background)) a.unknown();
    }
    return o;
}

// Ohne --data der Spielordner aus RESTTA_DATA (leer bleibt leer).
inline void data_from_env(std::string& data) {
    if (!data.empty()) return;
    if (const char* env = std::getenv("RESTTA_DATA"); env && *env) data = env;
}

// Letzte Logzeile mit dem Exit-Code, Log schließen.
inline int finish(int code) {
    log::info("Ende, Exit %d", code);
    log::close();
    return code;
}

}  // namespace restta::tools
