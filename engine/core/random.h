// Zufall der Spiellogik: derselbe lineare Kongruenzgenerator wie rand() der MSVC-CRT, Saat setzbar.
//
// Belege: Das Original zieht über CRT-rand mit srand(time) (docs/engine/ki-missionen.md 3.7, Aufruf 0x54e0bf;
// docs/engine/objekte-einheiten.md 3.11). Formel der CRT: state = state * 0x343fd + 0x269ec3, Ergebnis
// (state >> 16) & 0x7fff. Mit gleicher Saat liefern Neubau und Original damit dieselbe Folge (Vergleichsläufe).
//
// Regel (architektur.md, Zustand): eine Instanz je Spiel bzw. Einsatz, Spiellogik zieht nur daraus, nie aus
// std::rand oder einer globalen Quelle.
#pragma once

#include <cstdint>

namespace restta {

class MsvcRand {
public:
    static constexpr int kMax = 0x7fff;  // RAND_MAX der MSVC-CRT

    explicit MsvcRand(uint32_t seed = 1) : state_(seed) {}  // srand-Vorgabe der CRT ist 1
    void seed(uint32_t s) { state_ = s; }
    uint32_t state() const { return state_; }

    // Wie rand(): 0..0x7fff.
    int next() {
        state_ = state_ * 0x343fdu + 0x269ec3u;
        return static_cast<int>((state_ >> 16) & 0x7fffu);
    }

private:
    uint32_t state_;
};

}  // namespace restta
