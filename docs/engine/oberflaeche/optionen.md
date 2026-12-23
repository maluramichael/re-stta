# Optionsmenü des Hauptmenüs (Klasse `0x36`)

Der Schraubenschlüssel im Hauptmenü. Adressen: `StarshipTroopers.exe`, Nvidia-Stand. Code: `engine/ui/frontend/options_screen.*`, `engine/app/engine_options.cpp`, Tests `engine/tests/ui/test_frontend_options.cpp` und "the built restta keeps a changed option over a restart" (`engine/tests/app/test_platform.cpp`).

## Original

`entry_36_message_5270d0` legt eine Arbeitskopie des 0x3c-Byte-Optionsblocks an (`+0x2c` im Task), `options_video_menu_init_527f60` blendet die Pfeile ein, der Zeichenrückruf `0x5276e0` schreibt die Texte in die Kästen `0x14` bis `0x32` des Rahmens "Options" aus `Interface.b2d`.

| Zeile | Feld im Optionsblock | Knöpfe (leiser/weniger, lauter/mehr) | Werte |
|---|---|---|---|
| Auflösung | `+0x68`, `+0x6c` (Task) | `0xa8` bis `0xb2` Zeilen, `0xb3`/`0xb4` blättern | Modi ab 640x480, die gewählte Zeile rot |
| Texture Quality | `+0x10` | `0xb5`/`0xb6` | Low, Med, Hi |
| Colour Depth, Texture Depth | `+0x70`, `+0x74` (Task) | `0xb9`/`0xba`, `0xb7`/`0xb8` | 16, 32 Bit |
| Terrain Quality | `+0x14` | `0xbb`/`0xbc` | Low, Med, Hi |
| Particle Quality | `+0x18` | `0xbd`/`0xbe` | Low, Med, Hi |
| Surface Quality | `+0x1c` | `0xbf`/`0xc0` | Low, Med, Hi |
| Use Hardware | `+0x24` | `0xc1`/`0xc2` | No, Yes |
| Sound Quality | `+0x20` | `0xc3`/`0xc4` | Low, Med, Hi |
| SFX, Music, Dialogue Volume | `+0x2c`, `+0x30`, `+0x34` | `0xc5` bis `0xca` | 0 bis 10, Schritt 0,1 (`0x55c33c`) |
| OK, Cancel | | `0xcb`, `0xcc` | |

- Ein Pfeil, der nichts ändern kann, ist grau (`0x528500`, `0x528570`; Bild des Originals). Listenzeilen ohne Modus fehlen.
- Über dem Rahmen "Options" liegt der Kopf "Federal Network" (Rahmen `FederalNetwork`), ohne Begrüßung. Die Auflösungen stehen mittig in ihrer Zeile, die Glyphen beginnen auf halber Zeilenhöhe (am Bild gemessen).
- Die Lautstärken der Arbeitskopie sind sofort zu hören; der rechte und linke Pfeil der Dialoglautstärke spielen dazu Sample `0x3c` auf dem Dialogkanal (`0x4f4c30`).
- **Cancel speichert im Original trotzdem:** Er stellt nur die Lautstärken aus den gespeicherten Optionen ein (`0x402fe0`), die Zerstören-Nachricht ruft aber für beide Knöpfe `options_apply_reinit_5286b0`, das die Arbeitskopie übernimmt und speichert.

Wer die Werte liest:

- `+0x10`: Detailstufe der Texturen beim Einsatzstart (`0x4edb00`).
- `+0x14` (Terrain): kein Leser unter den Aufrufern von `options_get` (`0x402fd0`), außer dem Menü selbst. Vermutet: ohne Wirkung.
- `+0x18`: Partikelfaktor 0.3, 0.6, 1.0 (`emitter_mgr_on_message_4fc750`).
- `+0x1c`: ungleich 0 legt beim Einsatzstart eine Bodenfläche unter einem Objekt an (`global_56078c`, `init_globals_5b7ba0_4f0b40` mit `ground_decal_update_4f0750`, Werte aus der Leveltabelle ab `+0x78`). Vermutet: eine Markierung am Boden; welche, ist offen.
- `+0x20`: Mischrate beim Tonstart (`sound_init_4f3ab0`).

## Engine

- Alle Zeilen des Rahmens, Werte in `restta.ini` (`[Display] Width, Height`, `[Options]`), also dieselben wie im Launcher und im F10-Menü.
- OK speichert und wendet an, Cancel stellt die Lautstärken zurück und speichert nichts (ABWEICHUNG, siehe oben). Ohne Änderung wird nichts geschrieben.
- Lautstärken und Texturdetail wirken sofort, die Auflösung ab dem nächsten Einsatz (das Front End bleibt 640x480 wie im Original) und beim nächsten Start als Fenstergröße. Die Tonqualität wirkt ab dem nächsten Start wie im Original.
- Farb- und Texturtiefe: die Engine zeichnet nur 32 Bit, die Zeilen zeigen "32 Bit" mit grauen Pfeilen (so zeigt das Original eine Karte ohne zweite Tiefe).
- Partikelqualität skaliert beim Einsatzstart die Rate der Emitter (0.3, 0.6, 1.0; in der Engine bisher der Rauch über einem zerstörten Wanzenloch, `game/effects`).
- Terrain- und Oberflächenqualität sowie Hardware-Ton werden angezeigt und gespeichert, wirken aber nicht: zum Terrain ist im Original kein Leser belegt, die Bodenfläche von `ground_decal_update_4f0750` zeichnet die Engine nicht, und sie mischt immer in Software.
- Wer 640x480 wählt, bekommt beim nächsten Start das größte ganze Vielfache als Fenster (Vorgabe der Engine für die Größe 640x480, `app::auto_start_size`).
