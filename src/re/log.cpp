#include "re.h"

#include <cstdarg>
#include <cstdio>

namespace re {

static FILE* g_log = nullptr;

void log_open(const char* path) {
    if (!g_log) fopen_s(&g_log, path, "w");
}

void log(const char* fmt, ...) {
    if (!g_log) return;
    va_list ap;
    va_start(ap, fmt);
    vfprintf(g_log, fmt, ap);
    va_end(ap);
    fflush(g_log);
}

}  // namespace re
