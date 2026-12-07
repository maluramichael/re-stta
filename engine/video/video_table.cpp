// Videotabelle (video/video_table.h).
//
// Quelle: StarshipTroopers.exe, Nvidia-Stand (Basis 0x400000), Tabelle 0x58cf04: drei Zeiger zu 4 Byte auf
// nullterminierte Pfade 0x58cf44, 0x58cf2c, 0x58cf10. Befund Welle 3 (docs/engine.md): Hinter dem dritten Zeiger
// steht keine 0 (anders als docs/engine/ton-video.md 2.4); woher das Original die Zahl drei nimmt, ist nicht belegt
// (vermutet eine feste Grenze im Filmbildschirm entry_32_message_52d1a0).
// Gelesen von video_path_52d0d0. Prüfung: tests/video/test_video_table.cpp gegen die Exe der Installation.
#include "video/video_table.h"

#include <array>

namespace restta::video {

namespace {

constexpr std::array<std::string_view, kIntroMovieCount> kIntroMovies = {
    "FMV/Hasbro Logo.avi",        // 0x58cf04 -> 0x58cf44
    "FMV/Bluetongue Logo.avi",    // 0x58cf08 -> 0x58cf2c
    "FMV/Starship Troopers.avi",  // 0x58cf0c -> 0x58cf10
};

}  // namespace

std::span<const std::string_view> intro_movies() {
    return kIntroMovies;
}

}  // namespace restta::video
