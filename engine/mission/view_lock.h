// Besitz der Ansicht im Einsatz: Kamera, Eingabesperre und Kinobalken (Vorbereitung Welle 10, architektur.md 7,
// Entscheidung 13.74).
//
// Eingefroren seit der Vorbereitung von Welle 10. Nur Header, vollständig umgesetzt (kein Paket schreibt eine .cpp).
//
// Befund des Code-Audits nach Welle 9: Sequenzkamera (kSequenceCamera, 13.28) und Skriptkamera (camera_move,
// camera_release, 13.24) teilten Eingabesperre und Kinobalken ohne Besitzer. Das Ende einer Sequenz gab die Eingabe
// frei und beendete eine laufende Skriptfahrt, camera_release gab die Eingabe mitten in einer Sequenz frei. Im Original
// hält das Kamerasteuerobjekt einen Schalter je Halter (camera_control_flag1_set_4f19e0, camera_control_end_4f1bc0);
// mehrere Halter gleichzeitig kommen dort nicht vor (vermutet), die Engine braucht die Regel aber für ihre zwei Wege.
//
// Regel: Jeder Halter hält die Ansicht höchstens einmal. Gesperrt (Eingabe zu, Kinobalken an) ist, solange irgendein
// Halter hält. acquire meldet, ob die Sperre dadurch begann, release, ob sie dadurch endete; nur dann schaltet der
// Aufrufer Eingabe und Balken. Ein release ohne vorheriges acquire ist ohne Wirkung (der Abspieler meldet "frei" auch
// ohne vorherige Pose).
#pragma once

#include <cstdint>

namespace restta::mission {

enum class ViewOwner : uint8_t {
    Sequence,      // Skriptsequenz mit kSequenceCamera (mission/sequence_player.h)
    ScriptCamera,  // Kamerafahrt des Missionsskripts bis camera_release (ScriptHost::camera_move)
    Count
};

class ViewLock {
public:
    // true, wenn die Sperre mit diesem Halter beginnt (vorher hielt niemand).
    bool acquire(ViewOwner owner) {
        const uint32_t bit = mask(owner);
        const bool was_free = held_ == 0;
        held_ |= bit;
        return was_free;
    }
    // true, wenn die Sperre mit diesem Halter endet (er hielt, danach hält niemand mehr).
    bool release(ViewOwner owner) {
        const uint32_t bit = mask(owner);
        if ((held_ & bit) == 0) return false;
        held_ &= ~bit;
        return held_ == 0;
    }
    bool held() const { return held_ != 0; }
    bool held_by(ViewOwner owner) const { return (held_ & mask(owner)) != 0; }
    // Alle Halter weg (Ende des Einsatzes); true, wenn vorher gesperrt war.
    bool clear() {
        const bool was = held_ != 0;
        held_ = 0;
        return was;
    }

private:
    static constexpr uint32_t mask(ViewOwner owner) { return 1u << static_cast<uint32_t>(owner); }
    uint32_t held_ = 0;
};

}  // namespace restta::mission
