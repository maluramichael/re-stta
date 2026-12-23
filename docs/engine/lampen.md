# Suchscheinwerfer der Soldaten (RST-5835)

In dunklen Einsätzen leuchten die Truppführer und die Scout-Anzüge einen Fleck vor sich auf den Boden. Adressen: `StarshipTroopers.exe` (Nvidia-Stand, Basis `0x400000`), `D3D.dll` (Basis `0x10000000`). Code: `engine/game/lamps.h`, `engine/render/lighting.h`, `engine/render/gl_terrain.cpp`, `engine/game/units/unit_draw.cpp`, Tests `engine/tests/game/test_lamps.cpp`.

## Original

| Frage | Befund |
|---|---|
| Welche Einsätze | Leveltabelle `0x596478`, Feld `+0x5c` Bit `0x80`: C1M2, C1M3, C1M7, C2M3, C2M6, C3M1, C3M2, C3M7. Nur dort bietet `command_buttons_update_4a98f0` COM6 "toggle search light" an (`0x4a9f6f`). |
| Welche Einheiten | Die HUD-Plätze `0x24`, `0x2a`, `0x30` (Truppführer, Strike-Team-Platz 0, 6, 12) und die Typen 104 bis 109 (Scout-Anzüge). Alle anderen schaltet derselbe Befehl aus. |
| Schalten | Nachricht `0x241`, `lights_state_set_408650`. |
| Licht auf Modelle | `lights_setup_408ea0`: Licht mit Radius 25 m, Farbe `0xfffff0d9`, Kegel mit halbem Winkel 35° (Art 3). `object_draw_prepare_540eb0` gibt einem Modell die Stärke `(cos - cos 35°) / (1 - cos 35°)` mal Abfall mit dem Abstand jenseits seines Radius. Position: Einheit plus 2 m (`lights_place_409500`). |
| Fleck auf dem Boden | `light_cone_quad_create_409140`: Viereck 10 m breit und 25 m lang vor der Einheit, Textur `sprites/effects/torchlight.ppm`, schwarz an der Einheit, `0xfffff0d9` am fernen Ende, auf das Gelände projiziert (`tess_object_create_53e340`). |
| Mischung | Die D3D.dll zeichnet das Viereck in Schicht 1 (`node_draw_triangles_10013300`, ONE/ONE) zwischen den beiden Terrainstapeln. Die Oberflächentextur multipliziert also Bodenfarbe plus Lampe, darum ist der Fleck warm und zeigt die Struktur des Bodens. |
| Kartenobjekte | `vertex_light_color_54ba30`: je Eckpunkt `(cos² - cos² 35°) / (1 - cos² 35°) · (1 - d² / 25²)` mal Lichtfarbe, auf 255 begrenzt (`render::lamp_vertex_colour`). |
| Terrainlicht | Die Lichtflecken der übrigen Lichter lassen Art 3 aus (`terrain_render_node_1000e180`). |
| Blendfleck am Helm | `draw_anchor_quads_4087c0`: zwei weiße additive Vierecke am Modellknoten `e` (`light.ppm`, `fx_01.ppm`). |

## Engine

- `game::LampSystem`: an in dunklen Einsätzen ab Einsatzbeginn, die Taste I bzw. der Knopf COM6 schaltet alle Lampen zusammen.
- Der Terrain-Shader addiert je Pixel die Lampentextur auf den ersten Stapel (höchstens 16 Lampen).
- Modelle bekommen ein zusätzliches gerichtetes Licht (`render::lamp_intensity`), Kartenobjekte die Aufhellung je Eckpunkt.
- Der Blendfleck sitzt an der Lampenposition statt am Knoten `e`.

## Annahmen und Lücken

- Dass die Lampen ab Einsatzbeginn brennen, zeigen Videos von C1M2 und C1M7. Der Code, der sie einschaltet, ist nicht gefunden.
- Das Original schaltet einen Truppführer nur, wenn sein HUD-Platz Bit `0x400` trägt; die Bedeutung ist offen. Die Engine schaltet alle zusammen.
- Die Engine blendet den Fleck nicht aus, wenn sein fernes Ende im Gelände steckt (`light_cone_quad_create_409140` mindert dann die Deckung).
