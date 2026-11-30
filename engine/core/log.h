// Log der Engine: Zeilen mit Zeitstempel und Stufe in eine Datei (restta.log), wahlweise auch nach stderr.
// Jede Zeile geht in einem einzigen fwrite raus und wird sofort geschrieben; die CRT sperrt den FILE* je Aufruf,
// darum dürfen auch andere Threads (Ton) loggen.
#pragma once

#include <string>

#if defined(__GNUC__) || defined(__clang__)
#define RESTTA_PRINTF(a, b) __attribute__((format(printf, a, b)))
#else
#define RESTTA_PRINTF(a, b)
#endif

namespace restta::log {

enum class Level { Debug, Info, Warn, Error };

// Öffnet (überschreibt) die Logdatei. Ohne open() gehen Zeilen nur an stderr (falls eingeschaltet) und die Senke.
bool open(const std::string& path);
void close();

// Zeilen unterhalb dieser Stufe werden verworfen (Standard: Info).
void set_level(Level level);
Level level();

// Zusätzlich nach stderr schreiben (Standard: aus; die Tests schalten es ein).
void set_echo(bool on);

// Zusätzliche Senke, z.B. für Tests. text ist die Zeile ohne Zeitstempel und ohne Zeilenumbruch.
using Sink = void (*)(Level level, const char* text, void* user);
void set_sink(Sink sink, void* user);

void write(Level level, const char* fmt, ...) RESTTA_PRINTF(2, 3);
void debug(const char* fmt, ...) RESTTA_PRINTF(1, 2);
void info(const char* fmt, ...) RESTTA_PRINTF(1, 2);
void warn(const char* fmt, ...) RESTTA_PRINTF(1, 2);
void error(const char* fmt, ...) RESTTA_PRINTF(1, 2);

}  // namespace restta::log
