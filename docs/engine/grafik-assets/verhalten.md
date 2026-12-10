# Subsystem Grafik-Assets: Bilder, Texturen, B2D, Schriften, Materialien, Modelle (Spezifikation für den Neubau): Verhalten des Originals (3)

Teil von [docs/engine/grafik-assets.md](../grafik-assets.md).

## 3. Verhalten des Originals

### 3.1 Name zu Textur-ID (`SPPD_TextureGetID` `0x10011450`)

Aufruf aus der Exe in allen gesehenen Aufrufern als `(anzeige, name, &id, 1)` über Platz `+0x7c` der Treibertabelle (Liste der Plätze: `display_create_5351e0` `0x5351e0`, `k_sppd_imports_w177` in `src/re/game/text_53.cpp`; die Tabelle in `docs/renderer.md` ist ab `+0x80` verschoben, siehe Offene Fragen).

Ablauf (belegt, `0x10011450`):

1. `*id = 0`.
2. **Low-Res**: Ist der Schalter "alle Texturen" (`owner+0x1b8`) gesetzt, oder der Schalter "Effekte" (`owner+0x1bc`) und der Name enthält `effects` (`strstr`, mit Groß-/Kleinschreibung, String `0x100286c4`), wird an den Dateinamen vor der Endung `_l` gehängt (`0x100286c0`).
3. **Ersetzen**: Ist eine Ersatzzeichenkette gesetzt (`SPPD_SetTextureReplaceExtension`, `0x100bb96c`) und enthält der klein geschriebene Dateiname die Vergleichszeichenkette (`SPPD_SetTextureComparisonExtension`, `0x100bb868`), wird diese an der Fundstelle ohne Nullbyte überschrieben. Aufrufer in der Exe nicht gefunden (offen); vermutlich ungenutzt.
4. **Eintrag suchen oder anlegen** (`tex_paths_find_10011b70` `0x10011b70`): Pfad klein geschrieben, `/` zu `\`, zerlegt; Ordner ohne Groß-/Kleinschreibung, Dateiname mit Endung bis 0x28 Zeichen. Neue Einträge bekommen die nächste ID (Zähler `+0x8014`, fortlaufend) und werden registriert (`texture_slot_register_10011060` `0x10011060`): Zustand 3, und beim Öffnen der Datei wird der Kopf geprüft; `P7` setzt Flag `0x10` (Alpha). Die Datei selbst wird dabei nicht geladen. Fehlt die Datei, gibt es trotzdem einen Eintrag (Rückgabe 0 aus dem Register, ID gültig).
5. **Vorladen**: Ist der globale Schalter `0x100284a8` gleich 1 (Vorgabe 1, gelesen aus der DLL; Export `SPPD_EnableTexturePreLoad` `0x100116c0`), wird sofort geladen, sonst erst beim ersten Zeichnen.

Die gleiche Datei unter zwei Schreibweisen ergibt dieselbe ID (Schritt 4).

### 3.2 Zustände und Laden einer Textur

Eintrag der Texturtabelle 12 Byte: Zustand in Bit 0 bis 1, Flag `0x10` Alpha, Name, Oberfläche (`texture_slot_load_10010f40` `0x10010f40`). Zustände: 3 nur registriert, 2 Cache-Datei bereit, 1 Oberfläche angelegt, 0 nutzbar. Laden geht stufenweise 3, 2, 1, 0 (`0x1000fd10` Cache, `0x10010c00` Oberfläche, `0x10003800`), Entladen umgekehrt (`texture_slot_unload_10010e80`). Gezeichnet wird über `0x10010f40` beim Wechsel der Textur (`bucket_draw_fans_10009c80` `0x10009c80`, `node_draw_batches_10009b00`); eine verlorene Oberfläche wird neu geladen.

Was beim Fehlschlag gezeichnet wird (fehlende Datei, z.B. `terrain_c3m4_l.ppm`), ist nicht geprüft; vermutet ohne Textur, da `SetTexture` mit leerer Oberfläche läuft.

Mipmaps: nur mit der Treibereinstellung `AutoMipMap` (`owner+0x1a4`, Registry, `d3d_04.cpp` Kommentar zu `0x10007020`). Stufenzahl `(int)(ln(breite) * 1.442695041) - 2` (`0x100105c0`, Konstante `0x10023200`), also bis 8 Pixel herunter, nur wenn größer 0. Vorgabe der Einstellung offen.

Pixelformat: Das Original wählt aus den Formaten der Karte zwei aus (`format_list_pick_1000eb00` `0x1000eb00`, eins für `P6`, eins für `P7`) und setzt die Kanäle per Bitbreiten um; bei Einstellung "Palette" (`owner+0x1b0`) werden `P6`-Bilder auf 8 Bit mit eigener Palette gerechnet (`image_quantize_8bit_1000f0c0`). Ohne 32-Bit-Texturen speichert der Treiber 16 Bit (`d3d_04.cpp`, `0x10007020`). Für Vergleiche mit dem Original heißt das: Farbstufen können dort gröber sein.

### 3.3 Pfade

- Pfade sind relativ zum Arbeitsverzeichnis (Spielordner) bzw. bei B2D relativ zum Ordner der `.b2d`, weil `0x53a030` das Arbeitsverzeichnis dafür umsetzt (`set_working_directory`, `workdir_restore`).
- Mit Install-Option `CDTexture` setzt `install_option_cdtexture` (`0x4010f0`) den L4-Pfad (`SPPD_SetL4Path`, Platz `+0xa0`) auf die CD-Wurzel. Der Treiber baut dann den Quellpfad aus L4-Pfad plus Pfad relativ zum Arbeitsverzeichnis (`tex_paths_build_10011950` `0x10011950`, `PathRelativePathToA`). Im Neubau ist das eine weitere Wurzel der Dateischicht.
- Gemischte Trenner (`EXPORT/Pows/tsource\x.ppm`) und Großschreibung (`EXPORT`) kommen vor; die Installation hat `export/pows/tsource`.

### 3.4 Detailstufe und Low-Res

`0x4edb00` (Nachricht 1, naked asm in `src/re/game/text_w24_9.cpp`) liest Optionsfeld `+0x10` (Vorgabe 2, `options_defaults` `0x402f10`) und setzt (belegt aus dem Code, Platznamen aus `0x5351e0`):

| `+0x10` | `SPPD_SetLowResEffectTextureState` (`+0x98`) | `g_5bca60` (Modelle) | `g_5b86bc` |
|---|---|---|---|
| 0 | 1 | 1 | 1 |
| 1 | 0 | 1 | 1 |
| 2 | 0 | 0 | 0 |

`g_5bca60` wirkt in `0x5344a0`: Ist er gesetzt, ruft der Modell-Lader vor dem Aufbau `SPPD_SetLowResTextureState(1)` (`+0x9c`) und danach den alten Wert, die Modelltexturen kommen also als `_l`. `SPPD_Create` (`display_create_10003110` `0x10003110`) setzt anfangs "alle" = 0 und "Effekte" = 1: Effekte sind also bis zum ersten Aufruf von `0x4edb00` klein. Bedeutung von `g_5b86bc` offen; der Name des Optionsfelds in den Menüs ebenfalls.

### 3.5 B2D laden

- `call_53a030_zero_53a010` (`0x53a010`) = `fn_53a030(pfad, anzeige, 0)`: ganzes Dokument ohne Namen; mit dritten Argument 1 kommt der Name jedes Bildes nach `+0x34` des Knotens.
- Während des Ladens ist Vorladen aus (`SPPD_EnableTexturePreLoad(0)`, Platz `+0x88`, danach alter Wert): Oberflächentexturen werden erst beim ersten Zeichnen geladen.
- `named_node_load_ini_53a460` lädt nur einen Rahmen eines Dokuments nach Namen, ohne Texturen.
- Taktische Karten: Rahmen `tacmap_<name>` aus `Interface/FrontEndTacMaps.b2d` (`src/re/game/text_4f.cpp` um Zeile 3037, `src/re/game/text_51.cpp` Zeile 1536).
- Icons: `common/common.b2d` (`0x56665c`), Aufbau in `src/re/game/text_4a.cpp` Zeile 4716; Tooltip-Rahmen "ToolTipBox" (`text_47.cpp` Zeile 3803).
- Knöpfe: `0x404e50` liest dieselbe Datei ein zweites Mal für `PB`, misst die Zeit und schreibt `[B2D] [%s] took %.2f seconds to load. Percentage spent in GPPS was %%%.2f.` (`0x560bb4`) ins Log.

### 3.6 Modelle laden

`0x5344a0(pfad, anzeige, &index, maßstab)`:

1. Dateiname ohne Endung in der Artentabelle suchen (`0x5456e0`, 700 Plätze zu 0x60 Byte, Name `+8`, Bit 0 von `+0x38`). Gefunden: Index zurück, nichts laden. Ein Modell wird also je Name nur einmal geladen.
2. Sonst `<laufwerk><ordner><name>.pdo` öffnen; fehlt die Datei: Meldung `SPW_PACKDOBJ_LoadObjectFile(): Fail to open file %s` (`0x5ac9d4`), Rückgabe 0.
3. Freien Platz von 699 abwärts suchen, Block lesen, `0x5340e0` aufbauen: Maßstab auf Positionen, Radius und Ausdehnung; Materialindex zu Textur-ID über `materials.dat` (bei `g_5bca60` mit Low-Res, siehe 3.4); Eltern- und Kinderverweise.
4. Freigeben: eine Art `spw_type_release_546f10` (`0x546f10`), alle außer 698 und 700 `spw_types_release_all_546fc0` (`0x546fc0`).

### 3.7 Vorladen und Cache

`terrain_precache_4024e0` (`0x4024e0`) ruft `SPPD_PreCacheTextures(anzeige, "Export/Terrain/<karte>", 0)` (Platz `+0x90`) und loggt `Cached [%d] textures.`; der Treiber geht rekursiv durch alle `.ppm` des Ordners und baut `.txf` neu, wenn `tstamp.txt` nicht zum Gerät passt (`precache_textures_10008e80` `0x10008e80`). `precache_non_terrain` (`0x402480`) misst nur noch eine leere Zeit. Für den Neubau ohne Cache bleibt davon: Feldtexturen einer Karte dürfen beim Laden der Karte vorab geladen werden, Pflicht ist es nicht.

### 3.8 Sprites ohne B2D

Viele Effekte laden ein ganzes Bild als Sprite über `+0x7c` und tragen UV-Werte im Code ein (`effects_sprites_init_407910` `0x407910` mit `sprites/effects/Effects.ppm` und `fx_01.ppm`, `0x539020` mit Vorgaben uv0 (0, 0), Ausdehnung (1, 1)). Das Bild selbst kommt aus diesem Subsystem, die UV-Werte aus dem Effektcode.
