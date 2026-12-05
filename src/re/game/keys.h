// ABWEICHUNG (#3315): Tastaturzustand bereinigen, bevor die Empfänger aktuellen und vorigen Puffer vergleichen
// (read_keyboard in input.cpp, Kanten "ab"/"los" in docs/engine/eingabe.md 3.8). Tab losgelassen schickt im Einsatz
// 0x715 an das HUD und blendet es bis auf Kompass und Infoleiste aus (st_user_input_47ca70, L_47cc42). Alt+Tab und
// die Rückkehr ins Fenster lösten das aus (Michael 05.12.2026, Nachbau mit dgVoodoo im Fenster; ob das Original
// denselben Fehler hat, ist nicht geprüft).
#pragma once
#include <cstdint>
#include <cstring>

namespace re::keys {

constexpr int kTab = 0x0f, kEnter = 0x1c, kLeftAlt = 0x38, kRightAlt = 0xb8;  // DIK-Codes

// resync: erster Lesevorgang nach einer Pause ohne Fokus. Dann gilt der vorige Stand als gleich dem aktuellen, es
// entsteht keine Kante aus Tasten, die außerhalb des Spiels gedrückt oder losgelassen wurden.
// Solange Alt gedrückt ist, zählen Tab und Enter in beiden Puffern als losgelassen: Alt+Tab ist der Fensterwechsel,
// Alt+Enter der Wechsel Fenster/randlos (#3314, window.cpp).
inline void sanitize(uint8_t* cur, uint8_t* prev, bool resync) {
    if (resync) std::memcpy(prev, cur, 256);
    if ((cur[kLeftAlt] | cur[kRightAlt] | prev[kLeftAlt] | prev[kRightAlt]) & 0x80) cur[kTab] = prev[kTab] = cur[kEnter] = prev[kEnter] = 0;
}

}  // namespace re::keys
