// Videotabelle der Exe (Entscheidung 13.1, docs/engine/architektur.md 15): die drei Intro-Filme, die das Original
// ohne Startschalter nomovies zeigt (Bildschirm 0x32, entry_32_message_52d1a0; Pfad über video_path_52d0d0).
//
// Seit der Vorbereitung von Welle 4 die einzige Liste der Filme: game/flow.h (kIntroMovies) und app/startup.h
// (intro_movies) führten bis Welle 3 je eine eigene Kopie; das Paket w4-zusammenbau stellt beide auf diese Tabelle um.
// Bis Meilenstein 7 werden die Filme übersprungen (Entscheidung 13.3).
#pragma once

#include <span>
#include <string_view>

namespace restta::video {

inline constexpr int kIntroMovieCount = 3;

// Spielpfade in der Reihenfolge der Tabelle 0x58cf04, relativ zum Spielordner (das Original setzt den CD-Ordner
// g_video_cd_path 0x5bb3b0 davor, ohne CD-Installation leer; docs/engine/ton-video.md 2.5).
std::span<const std::string_view> intro_movies();

}  // namespace restta::video
