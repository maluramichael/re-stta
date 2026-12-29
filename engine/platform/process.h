// Kindprozess ohne Konsolenfenster und ohne Fokus, dessen Standardeingabe die Engine beschreibt (Aufnahme über ffmpeg,
// app/recorder.h). Umsetzung: win32_system_process.cpp bzw. posix_process.cpp.
#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace restta::platform {

class ChildPipe {
public:
    ChildPipe();
    ~ChildPipe();  // wie finish()
    ChildPipe(const ChildPipe&) = delete;
    ChildPipe& operator=(const ChildPipe&) = delete;
    ChildPipe(ChildPipe&&) = delete;
    ChildPipe& operator=(ChildPipe&&) = delete;

    // args[0] ist das Programm (Suche über PATH), Argumente ohne Anführungszeichen. Ausgaben des Kindes gehen nach
    // log_path (UTF-8). Läuft mit niedrigerer Priorität als die Engine. false, wenn der Start scheitert.
    bool start(const std::vector<std::string>& args, const std::string& log_path);
    bool write(const uint8_t* data, size_t size);
    // Eingabe schließen, auf das Ende warten, Exit-Code (-1 ohne laufendes Kind).
    int finish() { return finish(-1); }
    // The same with a time limit (below 0: none). A child that has not ended after it is ended: kTimedOut.
    static constexpr int kTimedOut = -2;
    int finish(int limit_ms);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace restta::platform
