// Liste aller Startschalter (app/command_line.h, switch_table; seit der Vorbereitung von Welle 9). Eigene Datei ohne
// weitere Abhängigkeiten, damit der Launcher (engine/launcher) sie ohne den Parser und dessen Anzeige-Rechnung
// linkt.
#include "app/command_line.h"

namespace restta::app {

namespace {

using config::LauncherTab;
constexpr LauncherTab kGame = LauncherTab::Game, kGfx = LauncherTab::Graphics, kCtl = LauncherTab::Controls,
                      kDev = LauncherTab::Developer, kMods = LauncherTab::Mods;

// Reihenfolge: Originalschalter, dann eigene Schalter wie im Kopf von command_line.h.
constexpr SwitchInfo kSwitches[] = {
    {"sound", SwitchArg::Int, {}, "0", kGame, "Sound on (original switch)"},
    {"sounddevice", SwitchArg::Int, {}, "0", kGame, "Sound device (original switch)"},
    {"soundsoftwareonly", SwitchArg::None, {}, {}, kGame, "Software sound only (original switch)"},
    {"soundsetlatency", SwitchArg::Int, {}, "0", kGame, "Sound latency (original switch)"},
    {"nonexclusive", SwitchArg::None, {}, {}, kCtl, "Non-exclusive input (original switch)"},
    {"nomovies", SwitchArg::None, {}, {}, kGame, "No intro movies (original switch)"},
    {"debuglog", SwitchArg::None, {}, {}, kDev, "Debug log (original switch)"},
    {"cbugeye", SwitchArg::None, {}, {}, kDev, "cbugeye (original switch, meaning unknown)"},
    {"--frames", SwitchArg::Int, {}, "600", kDev, "Quit after N frames"},
    {"--ticks", SwitchArg::Int, {}, "900", kDev, "Quit after N logic ticks"},
    {"--data", SwitchArg::Text, {}, "E:/stta", kGame, "Game folder"},
    {"--mods", SwitchArg::Text, {}, "D:/mods", kMods, "Mods folder for this run"},
    {"--nomods", SwitchArg::None, {}, {}, kMods, "Start without mods"},
    {"--fullscreen", SwitchArg::None, {}, {}, kGfx, "Fullscreen (old switch)"},
    {"-skipintro", SwitchArg::None, {}, {}, kGame, "Skip intro movies"},
    {"--background", SwitchArg::None, {}, {}, kDev, "Background mode (no focus, no sound, never fullscreen)"},
    {"--tone", SwitchArg::None, {}, {}, kDev, "Test tone at start"},
    {"--nosound", SwitchArg::None, {}, {}, kGame, "No sound"},
    {"--novsync", SwitchArg::None, {}, {}, kGfx, "No VSync for this run"},
    {"--debug", SwitchArg::None, {}, {}, kDev, "Debug log level"},
    {"--settings", SwitchArg::Text, {}, "restta.ini", kDev, "Settings file for this run"},
    {"--click", SwitchArg::List, {}, "389,445,150", kDev, "Click X,Y after frame"},
    {"--key", SwitchArg::List, {}, "Esc,100", kDev, "Key NAME after frame"},
    {"--shot", SwitchArg::List, {}, "60", kDev, "Screenshot after frame"},
    {"--script", SwitchArg::Text, {}, "run.txt", kDev, "Debug script"},
    {"--debug-dir", SwitchArg::Text, {}, "dbg", kDev, "Live debug folder"},
    {"--log", SwitchArg::Text, {}, "restta.log", kDev, "Log file for this run"},
    {"--mission", SwitchArg::Text, {}, "C1M2", kDev, "Start mission directly"},
    {"--seed", SwitchArg::Int, {}, "1", kDev, "Random seed"},
    // Autopilot (Handbuch 30): mit einfachem Strich geschrieben, die Engine nimmt auch "--" (app/command_line.h).
    {"-autopilot-seed", SwitchArg::Int, {}, "1", kDev, "Autopilot seed (random start value of the run)"},
    {"-autopilot-from", SwitchArg::Text, {}, "04", kDev, "Autopilot: start at this section (needs a green run)"},
    {"-autopilot-to", SwitchArg::Text, {}, "05", kDev, "Autopilot: stop after this section"},
    {"--sweep", SwitchArg::Int, {}, "300", kDev, "Run all missions for N ticks each"},
    {"--mode", SwitchArg::Choice, "window|borderless|fullscreen", "borderless", kGfx, "Display mode for this run"},
    {"--res", SwitchArg::Text, {}, "1280x960", kGfx, "Resolution for this run"},
    {"--integer", SwitchArg::Int, {}, "1", kGfx, "Integer scaling for this run"},
    {"--borders", SwitchArg::Choice, "blur|black", "black", kGfx, "Borders for this run"},
    {"--mousecapture", SwitchArg::Int, {}, "0", kCtl, "Hold mouse in missions for this run"},
    {"--speed", SwitchArg::Int, {}, "8", kDev, "Speed factor (0 = as fast as possible)"},
    {"--headless", SwitchArg::None, {}, {}, kDev, "Headless (no window, no sound)"},
    {"--shot-tick", SwitchArg::List, {}, "300", kDev, "Screenshot after logic tick"},
    {"--dev", SwitchArg::None, {}, {}, kDev, "Developer commands (teleport, god; never in acceptance runs)"},
    {"--record", SwitchArg::Text, {}, "run.rinp", kDev, "Record mission input"},
    {"--replay", SwitchArg::Text, {}, "run.rinp", kDev, "Replay mission input (snapshot)"},
    {"--platoon", SwitchArg::Text, {}, "platoons/test.plt", kDev, "Platoon file for --mission"},
    // Schaufenster (Handbuch 31): mit einfachem Strich geschrieben, die Engine nimmt auch "--" (app/command_line.h).
    {"-showcase", SwitchArg::None, {}, {}, kDev, "Showcase: visible run in a tile, no focus, no mouse capture"},
    {"-showcase-window", SwitchArg::Text, {}, "0,0,960,540", kDev, "Showcase window x,y,w,h (outer pixels)"},
    {"-showcase-speed", SwitchArg::Choice, "1|2|4|8|16|32|64|128|max", "4", kDev, "Showcase speed"},
    {"-showcase-sound", SwitchArg::None, {}, {}, kDev, "Showcase with sound (otherwise silent)"},
    {"-showcase-hold", SwitchArg::None, {}, {}, kDev, "Showcase: keep the window open at the end"},
    {"-showcase-nomusic", SwitchArg::None, {}, {}, kDev, "No background music, no movies (video recording)"},
    {"-showcase-tempo", SwitchArg::Text, {}, "3.0", kDev, "Recording: mission speed (menus and dialogues 1x)"},
    {"-showcase-classicview", SwitchArg::None, {}, {}, kDev, "Recording: 640x480 mission view (autopilot routes)"},
    {"-showcase-record",
     SwitchArg::Text,
     {},
     "run.mp4",
     kDev,
     "Record the run as MP4 (hidden, with sound, needs ffmpeg)"},
};

}  // namespace

std::span<const SwitchInfo> switch_table() {
    return kSwitches;
}

}  // namespace restta::app
