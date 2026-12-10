# Subsystem Grafik-Assets: Bilder, Texturen, B2D, Schriften, Materialien, Modelle (Spezifikation für den Neubau): Zweck und Formate (1, 2)

Teil von [docs/engine/grafik-assets.md](../grafik-assets.md).

## 1. Zweck und Grenzen

### Was das Subsystem im Original tut

Das Original verteilt die Grafik-Assets auf zwei Module:

- **D3D.dll (Treiber)** lädt Bilder (`.ppm`, Kennung `P6` oder `P7`), führt eine Texturtabelle mit IDs, löst Namen zu IDs auf (Export `SPPD_TextureGetID`, `0x10011450`), wählt Varianten in geringer Auflösung (`_l`), lädt verzögert und legt einen eigenen Cache an (`tcache/*.txf`, `tstamp.txt`). Die Exe sieht nur Textur-IDs.
- **Exe** liest die 2D-Beschreibungen (`.b2d`: Texturliste, Rahmen mit Bildausschnitten, Knöpfe), baut daraus Schrifttabellen, lädt Modelle (`.pdo`, "SPW_PACKDOBJ"), die globalen Animationsschlüssel (`tset.dat`, `qtset.dat`) und die Materialnamen (`materials.dat`), und liest den Blockcontainer "POW" (`terrain.ter`).

### Grenze im Neubau

Zu diesem Subsystem gehören: Dekodieren der Bilder zu CPU-Bildern, das Register Name zu Textur-ID mit allen Namensregeln des Originals (Low-Res, Ersetzen, Entdoppeln, Alpha-Kennung), B2D-Dokumente, Schrifttabellen, das Modellformat PDO samt Materialauflösung, Schlüsselpools, `materials.dat` und der generische POW-Leser. Alles ohne OpenGL.

Nachbarn:

| Nachbar | Was dort liegt | Schnittstelle zu hier |
|---|---|---|
| Dateischicht `engine/core/files.h` | Pfade, Suche ohne Groß-/Kleinschreibung, mehrere Wurzeln (später CD-Ersatz) | Alle Lader lesen nur über `restta::files::FileSystem` |
| Renderer (OpenGL 2.1) | GPU-Upload, Mipmaps auf der Karte, Filter, Zeichnen von Sprites und Dreiecken, Alpha-Durchgang mit Sortierung, Nebel, Licht | implementiert `gfx::TextureBackend`, fragt `TextureRegistry::is_alpha(id)` |
| Oberfläche (Menüs, HUD) | Bedeutung der Knöpfe (`PB`), Bildschirmlayout, Knopfzustände | nutzt `B2dDocument`, `Font` |
| Objekte und Animation | Instanzen, Knochen, Abtasten der Spuren (`anim_track_sample` `0x53f5d0`), Zeichnen der Hierarchie (`0x541200`) | nutzt `PdoModel`, `KeyPools` |
| Terrain | Inhalt von `terrain.ter` (Blöcke `TERR`, `TERI`, `TZFD`, `TSUR`, `FOBF`, `FOBJ`, `FOBI`, `MATF`/`MATS`), `dobjsample.dat`, Feldtexturen `tsource/mar%02d%02d128.ppm` | nutzt `PowFile`, `TextureRegistry` |
| Effekte | Sprite-Einträge mit festen UV-Werten aus dem Code (`list_869d20_add_entry_539020` `0x539020`), Sprites wie `sprites/effects/smoky.ppm` | nutzt `TextureRegistry` |
| Optionen | Detailstufe (Optionsfeld `+0x10`) | setzt Low-Res-Schalter hier |
| Video, Ton, Missionsskripte | `fmv/*.avi`, `export/sse/**/*.sse` (Kopf "Blue Tongue Scripted Sequence Compiler", also Skripte, keine Grafik) | keine |

## 2. Dateien der Installation

### 2.1 Übersicht

Gemessen am 30.11.2026 in `D:/Games/stta/restta` (Größen `du -sk`, gerundet).

| Ort | Inhalt | Anzahl | Größe |
|---|---|---|---|
| `interface/` | `interface.b2d`, `frontendtacmaps.b2d`, `planets.b2d` | 3 | 81 KiB |
| `interface/textures/` | Menübilder | 152 `.ppm` | 42,0 MiB |
| `interface/tacmaps/` | Einsatzkarten der Missionsauswahl | 27 `.ppm` | 5,5 MiB |
| `fonts/` | `font.b2d`, `fonts.b2d`, `Fonts_eng.b2d`, `Fonts_ger.b2d` | 4 | 100 KiB |
| `fonts/textures/` | `font.ppm`, `fonts.ppm`, `verdana.ppm` (alle `P7`, 256 x 256) | 3 | 1,0 MiB |
| `game/` | `game.b2d` (Pause, Spielende) + 11 Bilder in `textures/` | 1 + 11 | 0,8 MiB |
| `hud/` | `hud.b2d`, `big_tactmap.b2d`, `small_tactmap.b2d`, `uniticon.b2d` + 67 Bilder | 4 + 67 | 2,3 MiB |
| `common/` | `common.b2d`, `talkinghead.b2d`; `textures/` 155, `unittextures/` 44, `profileicons/{male,female,special}/` 146 + 54 + 27 | 2 + 426 | 5,2 MiB |
| `sprites/` | `cursor/` 40, `editor/` 5, `effects/` 239, `fonts/` 2 (`rom.ppm`, `numbers.ppm`), `icons/` 4 | 290 `.ppm` | 24,4 MiB |
| `export/pows/` | Modelle `*.pdo`, `tset.dat` (81 KiB), `qtset.dat` (1,0 MiB), `materials.dat` (103 KiB) | 322 + 3 | 14,3 MiB |
| `export/pows/tsource/` | Modelltexturen, 609 Paare Basis + `_l` | 1218 `.ppm` | 54,7 MiB |
| `export/terrain/<karte>/` | 25 Karten: `terrain.ter`, `dobjsample.dat`, `tstamp.txt`, `tsource/*.ppm` | 25 x 3 + 3364 `.ppm` | 209,5 MiB |
| überall `tcache/` | Cache des Treibers, `*.txf` | 375 | 34 MiB |

Alle Bilder zusammen (Daten): 5558 `.ppm`, davon 4864 `P6` und 694 `P7`. Alle quadratisch und Zweierpotenz: 128² 3001, 64² 1199, 32² 767, 256² 520, 16² 48, 8² 13, 4² 10. Maxval ist überall 255. 855 Dateien tragen den Kommentar `# File created by Blue Tongue Software's PPM Photoshop format plugin.`, vier andere Kommentare von Paint Shop Pro bzw. LView Pro.

### 2.2 Bildformat PPM (`P6`, `P7`)

Lader: `pnm_load_1000ee60` (`0x1000ee60`) mit `pnm_read_header_p6_1000ed80`, `pnm_read_header_p7_1000edf0`, `pnm_read_int_1000ecc0`, `pnm_read_char_1000ec50`.

| Teil | Inhalt | Beleg |
|---|---|---|
| Kennung | `P6` (RGB, 3 Byte je Pixel) oder `P7` (RGBA, 4 Byte je Pixel) | `0x1000ee60`: erst P6 versuchen, sonst zurückspulen (`fseek 0`) und P7; Rückgabe 6 bzw. 7 |
| Kopf | drei Dezimalzahlen: Breite, Höhe, Maxval, getrennt durch Leerraum; `#` bis Zeilenende ist Kommentar | `0x1000ec50` überspringt Kommentare, `0x1000ecc0` liest Ziffern |
| Trenner | genau ein Leerraumzeichen nach Maxval, dann die Pixel | Daten: bei allen 5558 Dateien ist Restgröße = Breite x Höhe x 3 bzw. 4 exakt |
| Pixel | zeilenweise, oberste Zeile zuerst in der Datei, Byte-Reihenfolge R, G, B (, A) | `convert_rgb24_1000f410` `0x1000f410`: `p[-1]` geht an die Rot-Bits, `p[0]` Grün, `p[1]` Blau; `convert_rgb32_1000f270` `0x1000f270`: `p[2]` Alpha |

Wichtig für den Neubau:

- **`P7` ist kein Netpbm-PAM.** Der Kopf hat dieselbe Form wie `P6` (`P7`, Breite, Höhe, Maxval), keine `WIDTH`/`TUPLTYPE`-Zeilen. Ein fertiger PAM-Leser scheitert daran. Belegt durch `0x1000edf0` und Daten.
- **Zeilenreihenfolge**: `0x1000ee60` legt die Zeilen von unten nach oben ab (`(h - row - 1) * w`), `0x1000f410`/`0x1000f270` lesen sie mit `(height - y - 1)` wieder zurück. Ergebnis in der D3D-Oberfläche: Dateireihenfolge, erste Dateizeile oben (v = 0). Für OpenGL: Dateizeilen unverändert hochladen und die UV-Werte aus B2D und PDO unverändert nutzen. Wer nur an einer Stelle spiegelt, spiegelt jedes Sprite.
- **Maxval**: Jeder Kanal wird mit `(float)(maxval * 0.003921569)` multipliziert und abgeschnitten (`0x1000ee60`, Konstante `0x100231fc` = 1/255 gelesen aus der DLL). Für 255 ist das die Identität; für andere Werte wäre es falsch (Fehler des Originals, kommt in den Daten nicht vor). Neubau: nur 255 annehmen, sonst Fehler melden.
- **Zweierpotenz** ist Pflicht: `texture_surface_from_memory_100105c0` (`0x100105c0`) lehnt andere Größen mit Meldung ab (-1).
- **Alpha**: `P6` bekommt volles Alpha (`0x1000f410`, Maske `alpha`); einen Farbschlüssel setzt weder die Umsetzung noch das Anlegen der Oberfläche (`0x100105c0`), Renderzustände nicht geprüft. `P7` trägt Alpha im vierten Byte, nicht vormultipliziert (vermutet: die Umsetzung schiebt die Kanäle nur, `0x1000f270`).

### 2.3 Varianten in geringer Auflösung (`_l`)

Belegt durch Daten: 1331 Bilder haben einen Zwilling `<name>_l.ppm` mit genau halber Kantenlänge und gleicher Kennung. Verteilung: `export/pows/tsource` alle 609, `sprites/effects` 119 von 120 (ohne Zwilling: `terrain_c3m4.ppm`), Terraintexturen teilweise (in `c1m1a` z.B. `c1m1beam_l.ppm` ja, die Feldtexturen `mar*.ppm` und `_0.ppm` bis `_17.ppm` nicht). Oberfläche, Schriften, HUD, Cursor und Profilbilder haben keine.

### 2.4 Treiber-Cache `tcache/*.txf` und `tstamp.txt` (nicht übernehmen)

`texture_cache_update_txf_1000f5a0` (`0x1000f5a0`) schreibt zu jeder `.ppm` eine `<ordner>/tcache/<name>.txf` (Kopf `0x5c` Byte mit `SPPD_GUID` `{5D81DC88-A7D2-4BFE-AF63-9CA4C08B4BEE}` ab `+0x1c`, Gerätekennung ab `+0x4c`, dann Pixel im Format der Karte, ggf. 8 Bit mit Palette). `texture_cache_desc_write_10008920` schreibt je Terrainordner `tstamp.txt` (`BTGUID`, `D3DGUID`, `D3DPFSETSIZE`, `D3DPFSET(i)`). Daten: zu jeder der 375 `.txf` liegt die Quell-`.ppm` daneben, die Dateien sind Erzeugnisse des Spiels (Zeitstempel der Installation). Der Neubau liest und schreibt beides nicht.

### 2.5 B2D (2D-Beschreibung)

Textdatei im INI-Format, gelesen mit `GetPrivateProfileStringA` (Lader `fn_53a030` `0x53a030`, `named_node_load_ini_53a460` `0x53a460`, Knöpfe `b2d_ini_load_404e50` `0x404e50`). Kopfzeile `; Blue Tongue 2D file`, Abschnitt `[Document]` mit `User`, `Company`, `Comment` (wird nicht gelesen).

| Abschnitt / Schlüssel | Form | Bedeutung | Beleg |
|---|---|---|---|
| `[T<n>]`, n = 0, 1, ... | | Texturen, Folge endet am ersten fehlenden Abschnitt | Format `T%d` `0x5ad034`, Schleife in `0x53a030` |
| `F=` | `".\Textures\font.ppm"` | Bildpfad relativ zum Ordner der `.b2d` | Schlüssel `F` `0x5ad030`; Arbeitsverzeichnis wird auf den Ordner der Datei gesetzt, Pfad über `0x533c60` |
| `UId=` | Ganzzahl, Vorgabe -1 | Kennung, auf die die Bilder verweisen; nicht der Abschnittsindex (`common.b2d`: `[T0]` hat `UId=9`) | `0x5ad02c`, `GetPrivateProfileIntA`; Eintrag nur bei `UId >= 0` mit Textur-ID über `SPPD_TextureGetID` (`owner_entry_add_539d80` `0x539d80`) |
| `[F<n>]`, n = 0, 1, ... | | Rahmen (Gruppe von Bildern) | Format `F%d` `0x560c3c` |
| `D=` | `"Name" b h` | Rahmenname, Breite, Höhe des Rahmens | `"%[^"]" %d %d` `0x560c28`; Knoten `named_node_add_539e00` `0x539e00` (+0x4c, +0x50) |
| `B<n>=`, n = 0, 1, ... | `"Name" tex id x y w h sx sy u v du dv` (13 Felder) | ein Bildausschnitt, siehe unten | `"%[^"]" %d %d %d %d %d %d %d %d %f %f %f %f` `0x5acffc`; Folge endet am ersten fehlenden Schlüssel oder wenn nicht 13 Felder passen |
| `PB<n>=` | `"Name" "Rahmen" wert x y w h` | Knopf: Name, Rahmen mit den Zustandsbildern, Wert, Lage, Größe | `"%[^"]" "%[^"]" %d %d %d %d %d` `0x560c00`, nur in `0x404e50` |

Felder eines `B`-Eintrags (`0x53a030`; Ziel ist ein Listenknoten, Offsets dort):

| Feld | Knoten | Bedeutung | Beleg |
|---|---|---|---|
| `tex` | `+0x1c` | `UId` der Textur, -1 = ohne Textur | `0x53a030`; `list_c_find_c_539d40` sucht die UId, Textur-ID nach `+0x30` (sonst 0) |
| `id` | `+0x08` | Kennung des Bildes: bei Schriften der Zeichencode, bei Knopfrahmen 100, 101, 102 | `font_frames_copy_5383e0` `0x5383e0` indiziert mit `+0x08`; `0x404e50` sucht 0x64/0x65/0x66 |
| `x`, `y` | `+0x0c`, `+0x10` | Lage im Rahmen (Pixel) | Daten: `game.b2d` Rahmen `CameraBar` 66 x 64 mit Bildern bei x 0, 22, 44 |
| `w`, `h` | `+0x14`, `+0x18` | Größe in Bildschirmpixeln | Sprite-Zeichner `0x53a900`, `0x53b680` lesen `+0x14`/`+0x18` |
| `sx`, `sy` | verworfen | Lage in der Textur in Pixeln (Editorwert) | nicht gespeichert in `0x53a030`; Daten: `u = sx / 256` |
| `u`, `v`, `du`, `dv` | `+0x20`..`+0x2c` (float) | Texturausschnitt: Ecke und Ausdehnung in UV | `0x53a900` baut die vier Ecken daraus; Daten: `font.ppm` ist 256 breit, `B0="33" 0 33 0 1 3 7 4 13 0.015625 0.050781 0.011719 0.027344`: 4/256, 13/256, 3/256, 7/256 |

`PB`: `0x404e50` legt je Eintrag einen Knoten an (`list_subnode_create_404d60` mit x, y, w, h), `+8` = Wert, `+0x1c` = Index des Namens in einer Namentabelle des Aufrufers (`0x4051e0`), und holt aus dem B2D-Dokument den Rahmen mit dem zweiten Namen und darin die Bilder mit `id` 100, 101, 102 (`+0x60`, `+0x64`, `+0x68`). Beispiel `game.b2d`: `PB0="PauseExit" "EndGame" 0 125 83 21 21` und Rahmen `D="EndGame" 21 63` mit drei 21 x 21 großen Bildern der Kennungen 100, 101, 102. Welche Kennung welcher Zustand ist (normal, darüber, gedrückt), ist Sache der Oberfläche und offen.

Zahlen je Datei (Daten, Größe in Byte, Texturen, Rahmen, `B`, `PB`):

| Datei | Größe | T | F | B | PB |
|---|---|---|---|---|---|
| `interface/interface.b2d` | 58135 | 99 | 87 | 583 | 206 |
| `interface/frontendtacmaps.b2d` | 9555 | 27 | 27 | 106 | 0 |
| `interface/planets.b2d` | 15021 | 34 | 11 | 172 | 0 |
| `fonts/font.b2d` | 35646 | 2 | 13 | 498 | 0 |
| `fonts/fonts.b2d` | 16658 | 1 | 6 | 245 | 0 |
| `fonts/Fonts_eng.b2d` | 24183 | 3 | 4 | 336 | 0 |
| `fonts/Fonts_ger.b2d` | 26241 | 3 | 4 | 364 | 0 |
| `game/game.b2d` | 4465 | 8 | 8 | 45 | 12 |
| `hud/hud.b2d` | 15703 | 43 | 40 | 138 | 59 |
| `hud/big_tactmap.b2d` | 3426 | 5 | 8 | 39 | 3 |
| `hud/small_tactmap.b2d` | 2887 | 4 | 11 | 29 | 5 |
| `hud/uniticon.b2d` | 1850 | 2 | 6 | 22 | 0 |
| `common/common.b2d` | 30337 | 109 | 7 | 270 | 0 |
| `common/talkinghead.b2d` | 826 | 1 | 1 | 9 | 0 |

Alle 2856 `B`-Zeilen haben 13 Felder, alle 285 `PB`-Zeilen 7 (Daten).

INI-Eigenheiten, die der Neubau nachbilden muss (Windows-Verhalten von `GetPrivateProfileStringA`, Annahme, nicht im Nachbau geprüft): Abschnitte und Schlüssel ohne Groß-/Kleinschreibung, bei doppelten gilt der erste, Wert ohne Leerraum am Rand, ein Wert, der mit `"` beginnt und endet, verliert beide Anführungszeichen (betrifft `F=`, nicht `B=`), Puffer 0x400 Zeichen (`0x53a030`), Zeilen mit `;` am Anfang sind Kommentar.

### 2.6 Schrifttabelle (aus B2D abgeleitet)

`fonts_load_402dc0` (`0x402dc0`) lädt vier Schriften aus `Fonts/Fonts_<sprache>.b2d` (Format `0x5608f0`), Rahmen `FrontEnd`, `text blocks`, `BigItalicFont`, `Verdana20PT` (`0x5608e4`, `0x5608d8`, `0x5608c8`, `0x5608bc`), und danach `sprites/fonts/rom.ppm` (`display_call_rom_ppm_4815e0` `0x4815e0`). `font_frames_copy_5383e0` baut je Schrift eine Tabelle von `0x3408` Byte:

| Offset | Typ | Bedeutung | Beleg |
|---|---|---|---|
| `+0x00` | int | größte Höhe (`h`) aller Zeichen | `0x5383e0` |
| `+0x04` | int | größte Breite (`w`) | `0x5383e0` |
| `+0x08 + c * 0x34` | 0x34 Byte | Kopie des `B`-Knotens mit `id == c`, nur `c < 0x100` | `0x5383e0` |

Fehlt der Rahmen: fataler Fehler `Unable to find frame [%s] in font file [%s]!` (`0x5acfcc`). Zeichnen (`glyphs_draw_538550` `0x538550`, `glyphs_draw_538dd0` `0x538dd0`): ein Zeichen wird nur gezeichnet, wenn `id != 0` und eine Textur-ID da ist; der Vorschub ist `w` des Zeichens (auch bei nicht gezeichneten), Breite eines Textes ist die Summe (`0x5384b0`). Bei mehreren `B` mit gleichem `id` gewinnt der in der Datei zuerst stehende (vermutet: neue Knoten kommen vorn in die Liste, `list_58_new_node_539e90` `0x539e90`, und `0x5383e0` überschreibt beim Durchlauf).

### 2.7 `export/pows/materials.dat`

Geladen beim Start von `WinMain` über `loaded_block_5bc1d4_set_5340a0` (`0x5340a0`, strenge Lesart `file_load_sized_strict_5346f0` `0x5346f0`), Pfad `EXPORT/Pows/materials.dat` (docs/start-und-schleife.md, Schritt 7).

| Offset | Typ | Bedeutung | Beleg |
|---|---|---|---|
| `+0x00` | u32 | Dateigröße einschließlich dieses Worts (105824) | `0x5346f0` liest es und dann `size - 4` Byte; Daten |
| `+0x04 + i * 0x104` | char[0x104] | Pfad der Textur zu Material i, nullterminiert | `spw_type_build_5340e0` `0x5340e0`: `names + index * 0x104` an `SPPD_TextureGetID` |

Daten: 407 Einträge, alle der Form `EXPORT/Pows/tsource\<name>.ppm` (gemischte Trenner), alle vorhanden, alle mit `_l`-Zwilling, 48 davon `P7`. Höchster Materialindex in allen PDO: 406.

### 2.8 Schlüsselpools `tset.dat` und `qtset.dat`

Geladen beim Start: `tset.dat` über `0x534020` nach `0x5bc1cc`, `qtset.dat` über `0x534060` nach `0x5bc1d0` (beide `file_load_sized_534780` `0x534780`: Längenwort, dann `size - 4` Byte). Gebrauch in `anim_track_sample_53f5d0` (`0x53f5d0`, Helfer `pos_key_w161`, `rot_key_w161` in `src/re/game/text_53.cpp`).

| Datei | Satz | Felder | Anzahl (Daten) |
|---|---|---|---|
| `tset.dat` (82960 Byte) | 12 Byte | `f32 x, y, z` Position | 6913 |
| `qtset.dat` (1074436 Byte) | 24 Byte | `f32 qx, qy, qz, qw`, `f32 zeit` (Ticks), `f32 kehrwert` = 1 / (Zeit des nächsten Schlüssels - zeit), 0 beim letzten | 44768 |

Ein Schlüssel in einer Spur ist ein gepacktes u32: Drehung = `qtset[packed & 0xffff]`, Position = `tset[packed >> 16]`. Das Original rechnet die Position als Byte-Offset `((packed >> 13) & 0x7fff8) * 1.5`; das ist dasselbe (Daten: bei allen 297995 Schlüsseln gleich). Höchste Indizes in allen PDO: 44767 bzw. 6912, also passt jeder Pool genau. Reihenfolge `x, y, z, w` belegt durch den Identitätsschlüssel `(≈0, ≈0, ≈0, 1.0)` am Anfang von `qtset.dat`; Zeiten innerhalb jeder Spur steigen (Daten). Zeitbasis 4800 Ticks je Sekunde (belegt: `spw_animate_object` `0x5422a0` rechnet "mittlere Frame-Dauer * 4800 * Tempo").

### 2.9 Modelle `*.pdo` (SPW_PACKDOBJ)

Lader `spw_object_file_load_5344a0` (`0x5344a0`), Aufbau `spw_type_build_5340e0` (`0x5340e0`). Die Datei ist ein Speicherabbild mit Offsets relativ zum Dateianfang; das Original verschiebt alle Offsets um die Ladeadresse. Daten: alle 322 Dateien lassen sich so lesen, alle Offsets zeigen genau auf die nächste Stelle, Ende = Dateigröße = Wort an `+0`.

Kopf (0x44 Byte):

| Offset | Typ | Bedeutung | Beleg |
|---|---|---|---|
| `+0x00` | u32 | Dateigröße | `0x5344a0`; Daten 322/322 |
| `+0x04` | char[0x14] | Name (z.B. `box`) | `0x5340e0` strcpy nach Art `+8`; `spw_find_type_by_name_5456e0` sucht danach |
| `+0x18` | u32 | Anzahl Animationen A | `0x5340e0` (Art `+0x1c`); Daten 1 bis 183 |
| `+0x1c` | u32 | Anzahl Abschnitte S (vermutet: Detailstufen) | Art `+0x20`; Daten 1 bis 9; in `brain.pdo` (9) und `ccham.pdo` (6) wird jeder folgende Abschnitt kleiner |
| `+0x20` | u32 | Anzahl Knoten N je Abschnitt | Art `+0x24`; Daten 2 bis 74 |
| `+0x24` | u32 | nach Art `+0x34` | Daten: immer `0x3f800000` (1.0f), Bedeutung offen |
| `+0x28` | u32 | nach Art `+0x38`; Bit 0 = Platz belegt | `0x5456e0` prüft Bit 0; Daten immer 1 |
| `+0x2c`, `+0x30` | u32 | nach Art `+0x3c`, `+0x40` | Daten immer 0, offen |
| `+0x34` | f32 | Radius, mal Maßstab | Art `+0x44` |
| `+0x38` | 3 x f32 | Ausdehnung (vermutet: Halbachsen), mal Maßstab | Art `+0x48`..`+0x50` |

Danach in dieser Reihenfolge:

1. **A Animationen** zu 0x24 Byte: `char name[0x18]` (z.B. `walk`, `death1`), `u32 +0x18` (Daten: 30 in allen 4048, vermutet Bilder je Sekunde der Vorlage), `u32 +0x1c` Länge in Ticks (belegt `0x5422a0`: "Spurlänge, Spur à 0x24, Länge +0x1c"), `u32 +0x20` Offset der Spurtabelle.
2. **Je Animation die Spurtabelle**: N Paare `(u32 anzahl, u32 offset)`, offset 0 bei anzahl 0 (`0x5340e0`), danach die Schlüssel aller Knoten (anzahl x u32 gepackt, siehe 2.8).
3. **S Abschnitte** zu 0x10 Byte: `u32 +0` (Daten: = N), `u32 +4` (Daten 1 bis 10, offen), `u32 +8` (Daten 0), `u32 +0xc` Offset der Knotensätze. Auswahl des Abschnitts zur Laufzeit über `g_index_5c0110` (`spw_instance_draw_recursive_541200` `0x541200`, vermutet LOD).
4. **Je Abschnitt N Knotensätze** zu 0x7c Byte, danach je Knoten seine Eckpunkte und Dreiecke.

Knotensatz (0x7c):

| Offset | Typ | Bedeutung | Beleg |
|---|---|---|---|
| `+0x00` | u32 | Anzahl Kinder | `tree_flatten_children_546e30` `0x546e30` schreibt es; `0x5340e0` zählt Kinder damit |
| `+0x04` | u32 | Knochen-Nummer (Index in die Knochen der Instanz, 0x4c Byte je Knochen) | `0x541200`, `0x5422a0` |
| `+0x08` | u32 | offen | |
| `+0x0c` | char[0x14] | Knotenname (`Scene Root`, `Rectangle01`) | `spw_find_named_child_541890` `0x541890` vergleicht ihn |
| `+0x20` | u32 | erstes Kind, nur zur Laufzeit gesetzt | `0x5340e0` |
| `+0x24` | u32 | Index des Elternknotens; zeigt er auf sich selbst, ist es die Wurzel | `0x5340e0` |
| `+0x28` | u32 | Art: Bit 1 = nicht animiert, Wert 2 = benannter Anhängepunkt | `0x53f5d0` (Bit 1), `0x541890` (== 2); Daten: 0 5084x, 2 2508x, 1 512x |
| `+0x2c` | u32 | Flags; Bit 2 schaltet die Ausblendung über `+0x78` ab | `SPPD_RenderNode` `0x1000ccf0`; Daten immer 0 |
| `+0x30` | u32 | offen (Wurzel in `box.pdo`: -1) | |
| `+0x34` | u32 | Anzahl Eckpunkte | `0x5340e0` |
| `+0x38` | u32 | Anzahl Dreiecke | `0x5340e0`, `render_node_non_clipped_1000c9b0` |
| `+0x3c`..`+0x60` | | offen (in `box.pdo` u.a. Kopien der Anzahlen und 1.0f-Werte) | |
| `+0x64` | u32 | Offset der Eckpunkte | `0x5340e0`, `0x1000ccf0` |
| `+0x68` | u32 | Offset der Dreiecke | `0x5340e0`, `0x1000c930` |
| `+0x6c`..`+0x78` | 4 x f32 | vermutet: Mittelpunkt und Wert für Ausblendung bzw. Hülle (`box.pdo`: Mittelpunkt der Eckpunkte stimmt) | `0x1000ccf0` liest `+0x78` |

Eckpunkt (0x24):

| Offset | Typ | Bedeutung | Beleg |
|---|---|---|---|
| `+0x00` | 3 x f32 | Position, beim Laden mal Maßstab | `0x5340e0` |
| `+0x0c` | 3 x f32 | vermutet: Eckpunktnormale (Daten: Länge 1) | wird in `0x1000bec0` nicht gelesen |
| `+0x18` | u32 | vermutet: Farbe; Daten: immer `0x00ffffff` | |
| `+0x1c`, `+0x20` | 2 x f32 | Texturkoordinaten u, v | `asm_1000bec0` kopiert `[v+0x1c]`, `[v+0x20]` in den Vertex |

Dreieck (0x24):

| Offset | Typ | Bedeutung | Beleg |
|---|---|---|---|
| `+0x00` | u32 | Materialindex in `materials.dat`; nach dem Laden die Textur-ID (0, wenn `SPPD_TextureGetID` scheitert) | `0x5340e0` |
| `+0x04` | 3 x f32 | Flächennormale | `0x1000bec0` (Rückseitentest), `light_colour_for_normal_1000bd90` (Licht je Fläche) |
| `+0x10` | u32 | Flags; Bit 0 = beidseitig (Rückseitentest entfällt) | `0x1000bec0`; Daten: 5917x 1, 121513x 0 |
| `+0x14`..`+0x1c` | 3 x u32 | Indizes der Eckpunkte im Knoten | `0x1000bec0` (`idx * 0x24` ab `[node+0x64]`); Daten: alle im Bereich |
| `+0x20` | u32 | Daten: immer 0 | |

### 2.10 POW-Container (`terrain.ter`)

Leser `pow_open_record_54cb50` (`0x54cb50`), `pow_read_header_54c8b0` (`0x54c8b0`), `pow_read_chunk_header_54c960` (`0x54c960`), `pow_read_sub_entry_54ca60` (`0x54ca60`), `pow_chunk_load_data_54ccd0` (`0x54ccd0`). Viele Felder sind Zeigerreste aus dem Werkzeug, das die Datei schrieb (Speicheradressen); sie sind bedeutungslos.

| Teil | Größe | Felder | Beleg |
|---|---|---|---|
| Kopf | 0x130 | `char name[0x100]` (`terrain.ter`), `+0x104` u32 Anzahl Blöcke; `+0x100`, `+0x108`, `+0x128` werden übernommen, Bedeutung offen | `0x54c8b0` |
| Block | 0x20 | `+0x08` Kennung (4 Zeichen, z.B. `TERR`, `FOBF`, `MATF`), `+0x0c` Länge aller Einträge samt Köpfen, `+0x10` Anzahl Einträge, `+0x14` Dateioffset des ersten Eintrags | `0x54c960`; `+0x0c` und `+0x14` an `c1m1a` nachgerechnet |
| Eintrag | 0x18 + Daten | `+0x04` Kennung (z.B. `TERI`, `MATS`), `+0x08` Datenlänge, `+0x0c` Dateioffset der Daten, danach die Daten | `0x54ca60`, `pow_skip_chunk_data_54cb20` |

Daten: alle 25 `terrain.ter` lassen sich so bis genau zum Dateiende lesen. Gleichnamige Blöcke sind verkettet (`0x54c960`, Feld `+0x1c` des Knotens).

`MATS` (0x164 Byte, Block `MATF`, Terrain-Materialien) enthält ab `+0x04` einen Namen (`_0.bmp`), ab `+0x44` drei Farben (`7f7f7f`, `070707`, `ffffff` in `c1m1a`) und ab `+0x64` den Texturpfad (`tsource/_0.ppm`, relativ zum Kartenordner, vermutet). Die Auflösung zu Textur-IDs macht der Terrain-Lader `0x545d60` über `SPPD_TextureGetID`; Feldbelegung offen, gehört dem Terrain.

Die Exe kennt auch POW-Modelle (`%s/%s%s%s.pow` `0x56b980`, Blöcke `DOBF`/`LDOB` `0x5ad37c`/`0x5ad374`). In der Installation gibt es keine `.pow`-Datei. `file_load_dispatch_wrapper_545d20` (`0x545d20`) geht mit Anzeige (`display_get()`, so rufen es z.B. `shockwave_pow_load_491080` `0x491080` und `wounded_pow_load_42bef0` `0x42bef0`) direkt zu `0x5344a0`, und das ersetzt die Endung durch `pdo` (`0x5aca0c`). Nur der Weg ohne Anzeige (`0x5457f0`) läse echte POW-Modelle; im Neubau entfällt er (offen, ob ihn je etwas nimmt).

### 2.11 Nachbar: `dobjsample.dat`

Kopf in Text `" %d %d "` (Breite, Höhe, z.B. `121 81`), dann Breite x Höhe x 3 Byte Farbe (`terrain_load_4efc80` `0x4efc80`). Gehört dem Terrain, hier nur genannt, weil es wie ein Bild aussieht.
