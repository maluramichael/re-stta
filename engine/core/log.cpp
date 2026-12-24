#include "core/log.h"

#include "platform/platform.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace restta::log {
namespace {

// Zustand des Logs, die erlaubte Global der Engine (architektur.md 6). Konstant initialisiert und ohne Zerstörer, damit
// auch Zerstörer anderer Globals am Programmende noch loggen können; darum bleibt die Datei ein roher FILE*, den erst
// close() oder das Ende des Prozesses schließt.
struct State {
    std::FILE* file = nullptr;
    Level level = Level::Info;
    bool echo = false;
    Sink sink = nullptr;
    void* sink_user = nullptr;
    double start = -1.0;
};

State& state() {
    static constinit State s;
    return s;
}

const char* tag(Level level) {
    switch (level) {
        case Level::Debug:
            return "DEBUG ";
        case Level::Warn:
            return "WARN ";
        case Level::Error:
            return "FEHLER ";
        default:
            return "";
    }
}

void vwrite(Level level, const char* fmt, va_list args) {
    State& s = state();
    if (level < s.level) return;
    char text[2048];
    std::vsnprintf(text, sizeof text, fmt, args);
    if (s.sink) s.sink(level, text, s.sink_user);
    if (!s.file && !s.echo) return;
    const double now = platform::now_seconds();
    if (s.start < 0.0) s.start = now;
    char line[2200];
    int n = std::snprintf(line, sizeof line, "[%8.3f] %s%s\n", now - s.start, tag(level), text);
    if (n < 0) return;
    if (n >= static_cast<int>(sizeof line)) {
        n = static_cast<int>(sizeof line) - 1;
        line[n - 1] = '\n';
    }
    if (s.file) {
        std::fwrite(line, 1, static_cast<size_t>(n), s.file);
        std::fflush(s.file);
    }
    if (s.echo) std::fwrite(line, 1, static_cast<size_t>(n), stderr);
}

}  // namespace

bool open(const std::string& path) {
    close();
    State& s = state();
    s.file = std::fopen(path.c_str(), "w");
    if (s.start < 0.0) s.start = platform::now_seconds();
    return s.file != nullptr;
}

void close() {
    State& s = state();
    if (s.file) std::fclose(s.file);
    s.file = nullptr;
}

void set_level(Level level) {
    state().level = level;
}
Level level() {
    return state().level;
}
void set_echo(bool on) {
    state().echo = on;
}

void set_sink(Sink sink, void* user) {
    State& s = state();
    s.sink = sink;
    s.sink_user = user;
}

void write(Level level, const char* fmt, ...) {
    va_list args{};
    va_start(args, fmt);
    vwrite(level, fmt, args);
    va_end(args);
}

void debug(const char* fmt, ...) {
    va_list args{};
    va_start(args, fmt);
    vwrite(Level::Debug, fmt, args);
    va_end(args);
}

void info(const char* fmt, ...) {
    va_list args{};
    va_start(args, fmt);
    vwrite(Level::Info, fmt, args);
    va_end(args);
}

void warn(const char* fmt, ...) {
    va_list args{};
    va_start(args, fmt);
    vwrite(Level::Warn, fmt, args);
    va_end(args);
}

void error(const char* fmt, ...) {
    va_list args{};
    va_start(args, fmt);
    vwrite(Level::Error, fmt, args);
    va_end(args);
}

}  // namespace restta::log
