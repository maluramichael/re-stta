# Subsystem Grafik-Assets: Bilder, Texturen, B2D, Schriften, Materialien, Modelle (Spezifikation für den Neubau): Tests, Arbeitspakete, offene Fragen (5 bis 7)

Teil von [docs/engine/grafik-assets.md](../grafik-assets.md).

## 5. Testideen

### 5.1 Ohne Spiel (Unit-Tests in `engine/tests/`, eigene kleine Byte-Folgen)

- PPM: `P6` und `P7` mit Kommentaren vor und zwischen den Zahlen, genau ein Trenner nach Maxval, zu kurze Daten, Maxval 15 (Fehler), Breite 3 (Fehler), Zeilenreihenfolge (erstes Pixel der Datei landet bei `pixels[0]`).
- Mips: `original_mip_count(256) == 6`, `(8) == 1`, `(4) == 0`; Box-Filter an einem 4 x 4-Muster.
- ProfileIni: Anführungszeichen-Regel (`F="a b"` ohne Anführungszeichen, `B0="x" 1` unverändert), doppelter Abschnitt, Groß-/Kleinschreibung, Kommentarzeilen.
- B2D: Folge bricht an Lücke (`B0`, `B2` ohne `B1` ergibt ein Bild) und an Zeile mit 12 Feldern ab; `UId` statt Abschnittsindex; `tex -1`.
- Schrift: gleicher `id` doppelt, `id 0` nicht gezeichnet, Vorschub ohne Textur, `text_width`.
- Schlüssel: `pos_index(p) == ((p >> 13) & 0x7fff8) / 8` für alle 2^32 Werte stichprobenartig (z.B. 10^6 zufällige und Grenzwerte).
- PDO: von Hand gebautes Minimalmodell (wie `box.pdo` aufgebaut, aber eigene Werte), kaputte Offsets, Index außerhalb.
- POW: Kopf mit 0 Blöcken, Block mit falscher Länge.
- Register: Low-Res-Regel (`sprites/effects/x.ppm` wird `sprites/effects/x_l.ppm` bei Effekte = an; `Sprites/Effects/x.ppm` nicht, wegen `strstr` mit Groß-/Kleinschreibung), Entdoppeln (`A/B.ppm` und `a\b.PPM` gleiche ID), IDs fortlaufend, Alpha-Flag ohne Laden, Fallback auf volle Datei; mit Attrappe als Backend.
- `detail_flags(0/1/2)` gegen die Tabelle in 3.4.

### 5.2 Mit Spieldateien (`RESTTA_DATA` gesetzt, sonst übersprungen)

- Alle 5558 `.ppm` dekodieren: 4864 RGB, 694 RGBA, Größenverteilung wie 2.1.
- Alle 14 `.b2d` lesen: Zahlen je Datei wie in der Tabelle in 2.5; jeder `T`-Pfad existiert; jedes `B` mit `tex >= 0` findet seine `UId` (sonst melden).
- Vier Schriften aus `Fonts_eng.b2d` und `Fonts_ger.b2d` bauen, `max_w`/`max_h` > 0.
- `materials.dat`: 407 Pfade, alle über die Dateischicht auffindbar, alle mit `_l`.
- `tset.dat` 6913, `qtset.dat` 44768 Sätze; Zeiten je Spur steigend.
- Alle 322 `.pdo`: Ende = Dateigröße, Indizes in Grenzen, Materialindex < 407, Schlüsselindizes < Poolgröße.
- Alle 25 `terrain.ter` als POW bis zum Ende lesen, Block `MATF` vorhanden.

### 5.3 Nur im Spiel bzw. gegen das Original

- **B2D-Komposit ohne Spiel**: Werkzeug `b2d_compose` setzt einen Rahmen (z.B. Hauptmenü aus `interface.b2d`) aus Bildern und UV zusammen und schreibt eine PPM/PNG. Vergleich mit vorhandenen Screenshots in `~/.claude/screenshots/re-stta/` (Lage, Spiegelung, Ausschnitt). Kein Spielstart nötig.
- **Textur-Spur**: im Referenz-Build (`src/d3d/game/d3d_0e.cpp`, `texture_get_id_10011450`) ein Log der Namen und IDs einschalten, ein Menü und den Trainingseinsatz durchlaufen und die Liste (Reihenfolge, IDs, aufgelöste `_l`-Namen) mit `TextureRegistry` gegen dieselben Aufrufe vergleichen. Erst wenn ein Lauf des Referenz-Builds erlaubt ist (anderer Agent oder Integration).
- **Bildvergleich**: Hauptmenü und Schrift in `restta.exe` gegen Screenshots des Originals; Farbstufen können wegen 16-Bit-Texturen im Original abweichen (3.2), Lage und Ausschnitt müssen pixelgleich sein.
- **Detailstufe**: Option auf 0, 1, 2 setzen und im Log der Textur-Spur prüfen, welche Texturen als `_l` kommen.

## 6. Arbeitspakete

Reihenfolge nach Meilensteinen: Pakete 1 bis 6 braucht Meilenstein 2 (Hauptmenü und Schrift), 7 bis 11 Meilenstein 5 (Welt).

| Nr | Titel | Umfang | Größe | Abnahme |
|---|---|---|---|---|
| 1 | PPM-Decoder und Mips | `assets/image.h/.cpp`: `read_ppm_header`, `decode_ppm`, `to_rgba`, `original_mip_count`, `build_mips`; Tests 5.1 | S | Unit-Tests grün; mit `RESTTA_DATA` alle 5558 Dateien dekodiert (4864 RGB, 694 RGBA, Größen wie 2.1), keine Fehler |
| 2 | Profile-INI | `assets/profile_ini.h/.cpp` mit der Semantik aus 2.5; Tests | S | Unit-Tests zu Anführungszeichen, Groß-/Kleinschreibung, erstem Treffer, Kommentar, Länge grün |
| 3 | B2D-Parser | `assets/b2d.h/.cpp` auf Paket 2 (bis dahin gegen dessen Header), `b2d_resolve_path` | M | Unit-Tests grün; mit `RESTTA_DATA` alle 14 Dateien mit den Zahlen der Tabelle 2.5, alle `T`-Pfade auffindbar |
| 4 | Schrifttabelle | `assets/font.h/.cpp`, `build_font`, `text_width` | S | Unit-Tests; mit `RESTTA_DATA` vier Schriften je Sprache gebaut, `kFontFrames` alle gefunden |
| 5 | Texturregister | `gfx/texture_registry.h/.cpp` ohne GL, Attrappe als Backend, `detail_flags` | M | Unit-Tests aus 5.1 (Low-Res, Entdoppeln, IDs, Alpha, Fallback, Vorladen, Schalter mit altem Wert) grün |
| 6 | Werkzeug `b2d_compose` | kleines CMake-Ziel: B2D + Rahmenname rein, PPM/PNG raus (Software-Blit mit UV, ohne GL) | S | Hauptmenü-Rahmen aus `interface.b2d` und ein Schrifttext als Bild erzeugt, Sichtvergleich mit Screenshot dokumentiert |
| 7 | Schlüsselpools und Materialien | `assets/anim_keys.h/.cpp`, `assets/materials.h/.cpp` | S | mit `RESTTA_DATA`: 6913 / 44768 / 407, `pos_index`-Test, alle Materialpfade auffindbar |
| 8 | PDO-Parser | `assets/pdo.h/.cpp`, `apply_scale`, feldweises Lesen mit Grenzprüfung | M | Unit-Test Minimalmodell; mit `RESTTA_DATA` 322/322 Dateien, Ende = Dateigröße, alle Indizes in Grenzen, Materialindex ≤ 406, Schlüsselindizes < Poolgröße |
| 9 | POW-Container | `assets/pow.h/.cpp`, `parse_mats` vorläufig | S | mit `RESTTA_DATA` 25/25 `terrain.ter` bis zum Ende gelesen; Blockkennungen und Längen wie 2.10 |
| 10 | Modellbibliothek | `gfx/model_library.h/.cpp`: Endung zu `.pdo`, einmal je Name, Maßstab, Material zu `TextureId`, Low-Res je Detailstufe | M | Unit-Tests mit Attrappen; mit `RESTTA_DATA` alle 322 Modelle geladen, Texturen registriert, bei `models_low_res` nur `_l`-Namen |
| 11 | GL-Backend (Renderer-Agent oder hier nach Absprache) | `render/gl_texture_backend.cpp`: RGBA8, Unpack-Alignment 1, Mip-Stufen, `GL_TEXTURE_MAX_LEVEL`, Filter nach Renderer-Vorgabe | S | Hauptmenü-Hintergrund und Schrift in `restta.exe` sichtbar, auf dem Build-Rechner und XP-Testrechner (OpenGL 2.1.2) |

Pakete 1, 2, 7, 9 sind ganz unabhängig; 3 braucht nur den Header von 2; 4 den Header von 3; 5 den Header von 1; 8 den Header von 7 (Typen); 10 die Header von 5, 7, 8.

## 7. Offene Fragen

1. Die Offsets der Treibertabelle in `docs/renderer.md` passen nicht zu `display_create_5351e0` (`0x5351e0`): laut der Liste der `GetProcAddress`-Aufrufe ist `+0x7c` `SPPD_TextureGetID`, `+0x80` `SPPD_SetTextureComparisonExtension`, `+0x84` `...ReplaceExtension`, `+0x88` `EnableTexturePreLoad`, `+0x90` `PreCacheTextures`, `+0x94` `PreCacheCount`, `+0x98` `SetLowResEffectTextureState`, `+0x9c` `SetLowResTextureState`, `+0xa0` `SetL4Path`, `+0xc0` `ForceTextureL2`, `+0xc4` `PurgeTextures`, `+0xd4` `RenderFVFPolygon`, `+0xec` `RenderFVFPolygonPhysical`, `+0xf4` `RenderNode`. Die Doku dort sollte korrigiert werden (nicht Teil dieses Auftrags).
2. Vorgabe der Treibereinstellung `AutoMipMap` (`+0x1a4`) und die Filter- und Wiederholmodi (Wrap, Clamp) je Zeichenart: Renderer klären, sonst Mipmaps an und Wrap für Modelle, Clamp für Sprites (Annahme).
3. Was zeichnet das Original, wenn eine Textur fehlt (z.B. `sprites/effects/terrain_c3m4_l.ppm` bei Detailstufe 0, Terraintexturen ohne `_l` bei `models_low_res`)? Bis zur Klärung weicht der Neubau ab und nimmt die volle Datei (`fallback_to_full`).
4. PDO: Bedeutung von Kopf `+0x24`..`+0x30`, Knoten `+0x08`, `+0x30`, `+0x3c`..`+0x60`, `+0x6c`..`+0x78`, Abschnitt `+4`, Animation `+0x18` (immer 30), Eckpunkt `+0x0c` und `+0x18`, Dreieck `+0x20`. Teile davon braucht erst die Animation bzw. das Zeichnen; der Parser hält den ganzen Satz roh vor.
5. Welche Abschnitte (Detailstufen) wählt `g_index_5c0110` wann (Abstand, Option)?
6. Wer ruft `SPPD_SetTextureComparisonExtension`/`...ReplaceExtension`, `SPPD_ForceTextureL2`, `SPPD_PurgeTextures` und wann (Einsatzwechsel)?
7. Bedeutung von `g_5b86bc` in `0x4edb00` und Name des Optionsfelds `+0x10` in den Menüs.
8. Knopfzustände 100, 101, 102 in `PB`-Rahmen: welcher ist normal, darüber, gedrückt (Oberfläche)?
9. `working_dir_copy_533c60` (`0x533c60`): genaue Pfadregel (vermutet `_fullpath` relativ zum gesetzten Arbeitsverzeichnis), wichtig für `F=".\Textures\..."` und `..`-Pfade.
10. `MATS`-Felder und Basisordner der Terraintexturen (Terrain-Agent).
11. Doppelte `id` in Schrift-Rahmen: kommt das in den Daten vor, und gewinnt wirklich der erste (2.6)?
12. Braucht der Neubau den CD-Weg (`CDTexture`, L4-Pfad) überhaupt, oder reicht die Installation? Die Dateischicht kann ihn als zweite Wurzel abbilden.
