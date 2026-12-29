# Neubau: Eingabe (Maus, Tastatur, Tastenbelegung, Kamerasteuerung)

Spezifikation für den Neubau in `engine/` (Branch `engine`, #3251). Grundlage: `docs/eingabe.md` (Geräteschicht BTINPUT), der 1:1-Nachbau in `src/re/game/*.cpp` und die Exe des Nvidia-Stands (`<game folder>/StarshipTroopers.exe`, SHA-1 `1e1ae372967b745f863bbb544d4cc2052ed85501`, gleich `stta-community-patch/work/nvidia`). Adressen gelten für den Nvidia-Stand. Funktionsnamen wie im Nachbau (`symbols/nvidia-StarshipTroopers-code.txt`, `progress/nvidia-StarshipTroopers-functions.csv`). Sprungmarken `L_xxxxxx` im naked asm des Nachbaus tragen die Adresse des Originalbefehls und dienen hier als Beleg für einzelne Zweige.

Bits: "Bit n" ist die Bitnummer (Bit 0 = Wert 1, Bit 2 = Wert 4), "Bit `0x..`" oder "Wert `0x..`" ist der Maskenwert.

Kennzeichnung: **belegt** heißt aus Code oder Datei gelesen, mit Adresse. **Vermutet** heißt Deutung ohne Beleg im Code; das steht dann ausdrücklich da.

Hinweis zum Namen `input_dispatch` (`0x5381c0`): Das ist nicht Eingabe-spezifisch, sondern das allgemeine Nachrichtensenden `message_deliver(ziel, nullptr, art, a, b)` mit rund 650 Aufrufern (`docs/frame.md`). Hier heißt es "Nachricht senden".

## Teile

- [Zweck und Formate (1, 2)](eingabe/dateien-und-verhalten.md): 1. Zweck und Grenzen im Original; 2. Dateien der Installation und Formate
- [Verhalten des Originals (3)](eingabe/verhalten.md)
- [Umsetzung (4)](eingabe/umsetzung.md): 4. Vorschlag für die saubere Umsetzung
- [Tests, Arbeitspakete, offene Fragen (5 bis 7)](eingabe/tests-und-pakete.md): 5. Testideen; 6. Arbeitspakete; 7. Offene Fragen
