#include "core/log.h"

#include "platform/platform.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace restta::log {
namespace {

std::FILE* g_file = nullptr;
Level g_level = Level::Info;
bool g_echo = false;
Sink g_sink = nullptr;
void* g_sink_user = nullptr;
double g_start = -1.0;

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
    if (level < g_level) return;
    char text[2048];
    std::vsnprintf(text, sizeof text, fmt, args);
    if (g_sink) g_sink(level, text, g_sink_user);
    if (!g_file && !g_echo) return;
    const double now = platform::now_seconds();
    if (g_start < 0.0) g_start = now;
    char line[2200];
    int n = std::snprintf(line, sizeof line, "[%8.3f] %s%s\n", now - g_start, tag(level), text);
    if (n < 0) return;
    if (n >= static_cast<int>(sizeof line)) {
        n = static_cast<int>(sizeof line) - 1;
        line[n - 1] = '\n';
    }
    if (g_file) {
        std::fwrite(line, 1, static_cast<size_t>(n), g_file);
        std::fflush(g_file);
    }
    if (g_echo) std::fwrite(line, 1, static_cast<size_t>(n), stderr);
}

}  // namespace

bool open(const std::string& path) {
    close();
    g_file = std::fopen(path.c_str(), "w");
    if (g_start < 0.0) g_start = platform::now_seconds();
    return g_file != nullptr;
}

void close() {
    if (g_file) std::fclose(g_file);
    g_file = nullptr;
}

void set_level(Level level) {
    g_level = level;
}
Level level() {
    return g_level;
}
void set_echo(bool on) {
    g_echo = on;
}

void set_sink(Sink sink, void* user) {
    g_sink = sink;
    g_sink_user = user;
}

void write(Level level, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vwrite(level, fmt, args);
    va_end(args);
}

#define RESTTA_LOG_FN(name, lvl)      \
    void name(const char* fmt, ...) { \
        va_list args;                 \
        va_start(args, fmt);          \
        vwrite(lvl, fmt, args);       \
        va_end(args);                 \
    }
RESTTA_LOG_FN(debug, Level::Debug)
RESTTA_LOG_FN(info, Level::Info)
RESTTA_LOG_FN(warn, Level::Warn)
RESTTA_LOG_FN(error, Level::Error)
#undef RESTTA_LOG_FN

}  // namespace restta::log
