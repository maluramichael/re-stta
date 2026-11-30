// Startweg von stta.exe (#3175): eigenes Image oder Hook-Betrieb in der Original-Exe.
#pragma once

namespace launcher {

// image_file: stta-image.bin liegt im Spielordner. image_env: Wert von STTA_IMAGE ("" = nicht gesetzt).
// off_or_poison: STTA_RE_OFF oder STTA_RE_POISON gesetzt. Beides braucht den Originalcode, im Image sind die
// Rümpfe gelöscht und re_image_start setzt alle Hooks, darum dann immer Hook-Betrieb.
inline bool use_image(bool image_file, const char* image_env, bool off_or_poison) {
    if (off_or_poison || (image_env[0] == '0' && !image_env[1])) return false;
    return image_file || (image_env[0] == '1' && !image_env[1]);
}

}  // namespace launcher
