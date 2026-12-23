// Gemeinsame Logaufnahme der App-Tests: fängt Logzeilen ab Stufe Info, solange das Objekt lebt, und liest die
// Profiler-Marken daraus; dazu die Marken des vollständigen Startablaufs (start-schleife.md 3.2).
#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "core/log.h"

namespace restta::test_app {

struct LogCapture {
    LogCapture() : before(log::level()) {
        log::set_sink(
            [](log::Level, const char* t, void* u) { static_cast<std::vector<std::string>*>(u)->push_back(t); },
            &lines);
        log::set_level(log::Level::Info);
        log::set_echo(false);
    }
    ~LogCapture() {
        log::set_echo(true);
        log::set_level(before);
        log::set_sink(nullptr, nullptr);
    }
    LogCapture(const LogCapture&) = delete;
    LogCapture& operator=(const LogCapture&) = delete;
    LogCapture(LogCapture&&) = delete;
    LogCapture& operator=(LogCapture&&) = delete;

    // Texte in [BTPROFILE]-Zeilen, in Reihenfolge.
    std::vector<std::string> markers() const {
        std::vector<std::string> out;
        const std::string head = "[BTPROFILE]: [";
        for (const std::string& l : lines) {
            if (l.rfind(head, 0) != 0) continue;
            const size_t end = l.find("]->");
            if (end != std::string::npos) out.push_back(l.substr(head.size(), end - head.size()));
        }
        return out;
    }
    bool has(std::string_view text) const {
        for (const std::string& l : lines)
            if (l == text) return true;
        return false;
    }
    size_t count(std::string_view text) const {
        size_t n = 0;
        for (const std::string& l : lines) n += l == text;
        return n;
    }
    size_t count_prefix(std::string_view prefix) const {
        size_t n = 0;
        for (const std::string& l : lines) n += l.rfind(prefix, 0) == 0;
        return n;
    }
    // Index der ersten Zeile mit text bzw. der Marke name, sonst lines.size().
    size_t index(std::string_view text) const {
        for (size_t i = 0; i < lines.size(); ++i)
            if (lines[i] == text) return i;
        return lines.size();
    }
    size_t marker_index(std::string_view name) const {
        const std::string want = "[BTPROFILE]: [" + std::string(name) + "]->";
        for (size_t i = 0; i < lines.size(); ++i)
            if (lines[i].rfind(want, 0) == 0) return i;
        return lines.size();
    }

    std::vector<std::string> lines;
    log::Level before;
};

// Marken des vollständigen Startablaufs in ihrer Reihenfolge.
inline const std::vector<std::string>& root_markers() {
    static const std::vector<std::string> markers = {"ROOT: Sound Init",
                                                     "START",
                                                     "PRECACHE",
                                                     "ROOT: START",
                                                     "ROOT: Load Fonts",
                                                     "ROOT: Platman Init",
                                                     "ROOT: Transition controller",
                                                     "ROOT: Input task",
                                                     "ROOT: First task created",
                                                     "ROOT: Done",
                                                     "CREATEGAME"};
    return markers;
}

}  // namespace restta::test_app
