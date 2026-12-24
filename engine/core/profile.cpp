// Zeitmarken im Log (core/profile.h).
#include "core/profile.h"

#include "platform/platform.h"

#include <cstdarg>
#include <cstdio>

namespace restta {

std::string format_checkpoint(std::string_view text, double total_seconds, double delta_seconds) {
    // 0x534c10: Anteil = DT / ET * 100. ABWEICHUNG: bei ET = 0 ist der Anteil 0 (Original: 0/0).
    const double share = total_seconds > 0.0 ? delta_seconds / total_seconds * 100.0 : 0.0;
    char line[1200];
    std::snprintf(line, sizeof line, "[BTPROFILE]: [%.*s]-> ET=[%f], DT=[%f], %%%f",
                  static_cast<int>(text.size() > 1024 ? 1024 : text.size()), text.data(), total_seconds, delta_seconds,
                  share);
    return line;
}

Profiler::Profiler(NowFn now) : now_(now ? now : &platform::now_seconds) {
    reset();
}

void Profiler::reset() {
    start_ = last_ = now_();
}

std::string Profiler::checkpoint(const char* fmt, ...) {
    const double now = now_();
    double total = now - start_;
    double delta = now - last_;
    if (total < 0.0) total = 0.0;  // Zeitquelle ist monoton; Schutz für eigene Quellen in Tests
    if (delta < 0.0) delta = 0.0;
    last_ = now;
    char text[0x400];  // wie 0x534c10: Text höchstens 0x400 Byte
    va_list args{};
    va_start(args, fmt);
    std::vsnprintf(text, sizeof text, fmt, args);
    va_end(args);
    std::string line = format_checkpoint(text, total, delta);
    log::info("%s", line.c_str());
    return line;
}

double Profiler::total() const {
    return now_() - start_;
}
double Profiler::since_checkpoint() const {
    return now_() - last_;
}

}  // namespace restta
