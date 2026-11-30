# Subsystem Grafik-Assets: Bilder, Texturen, B2D, Schriften, Materialien, Modelle (Spezifikation für den Neubau)

Stand 30.11.2026, Nvidia-Stand (`StarshipTroopers.exe` Basis `0x400000`, `D3D.dll` Basis `0x10000000`). Grundlage: Nachbau in `src/re/game/*.cpp` (Marker `// FUNCTION: STTA 0x...`) und `src/d3d/game/*.cpp` (Marker `// FUNCTION: D3D 0x...`), Strings und Konstanten aus `StarshipTroopers.exe` und `D3D_orig.dll` im Testordner, Messungen an allen Dateien der Installation `D:/Games/stta/restta` (Skripte nur lokal, nicht eingecheckt).

Kennzeichnung: **belegt** heißt mit Adresse, String oder Messung an der Installation nachgewiesen. **Vermutet** heißt plausibel, aber nicht geprüft. "Daten" als Beleg heißt: an allen Dateien der Installation gemessen, Zahlen stehen dabei.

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

## 4. Vorschlag für die saubere Umsetzung

### 4.1 Module

```
engine/assets/            reine Logik, ohne OpenGL, ohne Plattformcode, alles testbar
  image.h/.cpp            PPM P6/P7 dekodieren, Mip-Kette auf der CPU
  profile_ini.h/.cpp      INI-Leser mit der Semantik von GetPrivateProfileString (B2D)
  b2d.h/.cpp              B2D-Dokument (T, F/D, B, PB)
  font.h/.cpp             Schrifttabelle aus einem B2D-Rahmen
  pow.h/.cpp              POW-Container (Blöcke, Einträge), MATS-Satz
  materials.h/.cpp        materials.dat
  anim_keys.h/.cpp        tset.dat, qtset.dat, gepackte Schlüssel
  pdo.h/.cpp              PDO-Modell (Indizes statt Zeiger)
engine/gfx/
  texture_registry.h/.cpp Name -> TextureId, Namensregeln, Zustände, Alpha-Flag; GPU über TextureBackend
  model_library.h/.cpp    Name -> geladenes Modell (einmal je Name), Material -> TextureId, Maßstab
engine/render/            (Renderer-Agent) gl_texture_backend.cpp implementiert gfx::TextureBackend
engine/tools/b2d_compose  Werkzeug: Rahmen eines B2D als Bild ausgeben (Vergleich ohne Spiel)
```

`profile_ini` kann auch nach `engine/core/` wandern, wenn andere Subsysteme (Optionen, Spielstand `.plt`) dieselbe Semantik brauchen; das klärt die Integration.

### 4.2 Kernschnittstellen (Skizze, keine Implementierung)

```cpp
// engine/assets/image.h
namespace restta::assets {

enum class PixelFormat : uint8_t { rgb8, rgba8 };

struct Image {
    int width = 0;
    int height = 0;
    PixelFormat format = PixelFormat::rgb8;
    std::vector<uint8_t> pixels;  // Zeilen in Dateireihenfolge, oberste zuerst (= UV v 0), kein Zeilenabstand
    int channels() const { return format == PixelFormat::rgba8 ? 4 : 3; }
};

struct PpmHeader { bool alpha = false; int width = 0; int height = 0; int maxval = 0; size_t data_offset = 0; };

// Nur Kopf (für das Alpha-Flag beim Registrieren, wie texture_slot_register_10011060).
std::optional<PpmHeader> read_ppm_header(std::span<const uint8_t> data, std::string* error = nullptr);
// Ganz: P6 und P7 in der Form von pnm_load_1000ee60 (P7 ohne PAM-Kopf). Fehler bei maxval != 255,
// Breite/Höhe keine Zweierpotenz, zu wenig Daten.
std::optional<Image> decode_ppm(std::span<const uint8_t> data, std::string* error = nullptr);
// Stufenzahl wie 0x100105c0: (int)(ln(w) * 1.442695041) - 2, mindestens 0.
int original_mip_count(int width);
// Box-Filter 2x2, Stufe 1..count (Stufe 0 ist das Bild selbst). GL 2.1 hat kein glGenerateMipmap.
std::vector<Image> build_mips(const Image& base, int count);
Image to_rgba(const Image& img);  // P6 mit Alpha 255

}  // namespace restta::assets
```

```cpp
// engine/assets/profile_ini.h
namespace restta::assets {

// Semantik von GetPrivateProfileStringA: Abschnitte/Schlüssel ohne Groß-/Kleinschreibung, erster Treffer gilt,
// Wert getrimmt, umschließende Anführungszeichen nur entfernt, wenn der Wert mit '"' beginnt und endet,
// höchstens 0x3ff Zeichen (Puffer 0x400 in fn_53a030), Zeilen mit ';' sind Kommentar.
class ProfileIni {
public:
    explicit ProfileIni(std::string_view text);
    std::optional<std::string_view> get(std::string_view section, std::string_view key) const;
    int get_int(std::string_view section, std::string_view key, int fallback) const;  // wie GetPrivateProfileIntA
};

}  // namespace restta::assets
```

```cpp
// engine/assets/b2d.h
namespace restta::assets {

struct B2dTexture { int uid = -1; std::string path; };  // [T<n>]: F=, UId= ; path wie in der Datei

struct B2dBitmap {                 // B<n>= (13 Felder)
    std::string name;
    int texture_uid = -1;          // -1: ohne Textur
    int id = 0;                    // Zeichencode bzw. 100/101/102 bei Knopfrahmen
    int x = 0, y = 0;              // Lage im Rahmen
    int w = 0, h = 0;              // Größe in Bildschirmpixeln
    int src_x = 0, src_y = 0;      // Editorwerte, vom Original verworfen
    float u = 0, v = 0, du = 0, dv = 0;
};

struct B2dButton {                 // PB<n>= (7 Felder)
    std::string name, frame;
    int value = 0;
    int x = 0, y = 0, w = 0, h = 0;
};

struct B2dFrame {
    std::string name;              // D= "Name" w h
    int width = 0, height = 0;
    std::vector<B2dBitmap> bitmaps;  // Dateireihenfolge
    std::vector<B2dButton> buttons;
    const B2dBitmap* find_id(int id) const;          // erster in Dateireihenfolge
};

struct B2dDocument {
    std::vector<B2dTexture> textures;
    std::vector<B2dFrame> frames;
    const B2dFrame* find_frame(std::string_view name) const;  // ohne Groß-/Kleinschreibung
    const B2dTexture* find_texture(int uid) const;
};

// Folgen T<n>, F<n>, B<n>, PB<n> enden am ersten fehlenden Index bzw. an der ersten Zeile mit falscher Feldzahl.
std::optional<B2dDocument> parse_b2d(std::string_view text, std::string* error = nullptr);
// Texturpfad relativ zum Ordner der .b2d auflösen (".\Textures\x.ppm" -> "fonts/textures/x.ppm").
std::string b2d_resolve_path(std::string_view b2d_path, std::string_view texture_path);

}  // namespace restta::assets
```

```cpp
// engine/assets/font.h
namespace restta::assets {

struct Glyph {
    bool present = false;          // id != 0 und Textur vorhanden: wird gezeichnet
    int w = 0, h = 0;              // w ist auch der Vorschub
    float u = 0, v = 0, du = 0, dv = 0;
    int texture_uid = -1;
};

struct Font {
    int max_w = 0, max_h = 0;      // wie +4 / +0 der Tabelle aus 0x5383e0
    std::array<Glyph, 256> glyphs{};
    int advance(uint8_t c) const { return glyphs[c].w; }
    int text_width(std::string_view s) const;   // Summe der Vorschübe (0x5384b0)
};

// Rahmen frame aus doc; nullopt, wenn er fehlt (Original: fataler Fehler 0x5acfcc).
std::optional<Font> build_font(const B2dDocument& doc, std::string_view frame);
inline constexpr const char* kFontFrames[4] = {"FrontEnd", "text blocks", "BigItalicFont", "Verdana20PT"};

}  // namespace restta::assets
```

```cpp
// engine/assets/anim_keys.h, materials.h
namespace restta::assets {

struct PosKey { vec3 p; };
struct RotKey { vec4 q; float time; float inv_duration; };  // q = (x, y, z, w), Zeit in Ticks (4800/s)

inline uint32_t rot_index(uint32_t packed) { return packed & 0xffffu; }
inline uint32_t pos_index(uint32_t packed) { return packed >> 16; }

struct KeyPools {
    std::vector<PosKey> pos;   // tset.dat
    std::vector<RotKey> rot;   // qtset.dat
};
std::optional<KeyPools> load_key_pools(const files::FileSystem& fs, std::string* error = nullptr);
inline constexpr int kTicksPerSecond = 4800;

struct MaterialNames { std::vector<std::string> paths; };  // Index = Materialindex der PDO-Dreiecke
std::optional<MaterialNames> load_materials(const files::FileSystem& fs, std::string* error = nullptr);

}  // namespace restta::assets
```

```cpp
// engine/assets/pdo.h
namespace restta::assets {

struct PdoVertex { vec3 pos; vec3 normal; uint32_t colour = 0; float u = 0, v = 0; };
struct PdoTriangle { uint32_t material = 0; vec3 normal; uint32_t flags = 0; uint32_t v[3] = {}; };
inline constexpr uint32_t kTriDoubleSided = 0x1;

struct PdoNode {
    std::string name;
    uint32_t child_count = 0;
    uint32_t bone = 0;             // +0x04
    int parent = -1;               // -1 = Wurzel
    uint32_t kind = 0;             // +0x28: Bit 1 nicht animiert, 2 Anhängepunkt
    uint32_t flags = 0;            // +0x2c
    std::array<uint32_t, 31> raw{};  // ganzer Satz für noch offene Felder
    std::vector<PdoVertex> vertices;
    std::vector<PdoTriangle> triangles;
};

struct PdoLevel { uint32_t param = 0; std::vector<PdoNode> nodes; };  // Abschnitt, +4 = param
struct PdoTrack { std::vector<uint32_t> keys; };                     // gepackt, siehe anim_keys.h
struct PdoAnimation { std::string name; uint32_t rate = 0; uint32_t length_ticks = 0; std::vector<PdoTrack> tracks; };

struct PdoModel {
    std::string name;
    float radius = 0;
    vec3 extent;
    std::vector<PdoAnimation> animations;   // tracks.size() == Knotenzahl
    std::vector<PdoLevel> levels;           // nodes.size() == Knotenzahl
};

// Liest die Datei feldweise (kein memcpy in Strukturen), prüft jeden Offset gegen die Dateigröße und die
// erwartete Lage; Fehler statt Absturz bei kaputten Dateien.
std::optional<PdoModel> parse_pdo(std::span<const uint8_t> data, std::string* error = nullptr);
void apply_scale(PdoModel& m, float scale);   // Positionen, Radius, Ausdehnung wie 0x5340e0

}  // namespace restta::assets
```

```cpp
// engine/assets/pow.h
namespace restta::assets {

struct PowEntry { std::array<char, 4> tag{}; uint32_t offset = 0; uint32_t size = 0; };
struct PowBlock { std::array<char, 4> tag{}; std::vector<PowEntry> entries; };

class PowFile {
public:
    static std::optional<PowFile> parse(std::span<const uint8_t> data, std::string* error = nullptr);
    const std::vector<PowBlock>& blocks() const;
    std::vector<const PowBlock*> find_blocks(std::string_view tag) const;   // in Dateireihenfolge
    std::span<const uint8_t> entry_data(const PowEntry& e) const;
};

struct PowMaterial { std::string name; uint32_t colours[3] = {}; std::string texture_path; };  // MATS, Felder vorläufig
std::optional<PowMaterial> parse_mats(std::span<const uint8_t> entry);

}  // namespace restta::assets
```

```cpp
// engine/gfx/texture_registry.h
namespace restta::gfx {

using TextureId = uint32_t;
inline constexpr TextureId kNoTexture = 0;   // IDs ab 1

// Vom Renderer implementiert (OpenGL 2.1). Bekommt RGBA8-Stufen, gibt einen eigenen Griff zurück.
class TextureBackend {
public:
    virtual ~TextureBackend() = default;
    virtual uintptr_t create(const assets::Image& base, std::span<const assets::Image> mips) = 0;
    virtual void destroy(uintptr_t handle) = 0;
};

struct TextureSettings {
    bool low_res_all = false;      // SPPD_SetLowResTextureState
    bool low_res_effects = true;   // SPPD_SetLowResEffectTextureState, Vorgabe wie SPPD_Create
    bool preload = true;           // SPPD_EnableTexturePreLoad, Vorgabe 1 (0x100284a8)
    bool mipmaps = true;           // AutoMipMap; Vorgabe offen
    bool fallback_to_full = true;  // Abweichung: fehlt <name>_l.ppm, die volle Datei nehmen
};

class TextureRegistry {
public:
    TextureRegistry(const files::FileSystem& fs, TextureBackend* backend);

    // Gegenstück zu SPPD_TextureGetID: Low-Res-Regel (strstr "effects" mit Groß-/Kleinschreibung auf dem
    // übergebenen Namen), Ersetzen, Entdoppeln ohne Groß-/Kleinschreibung, neue ID fortlaufend, Alpha-Flag aus
    // dem Dateikopf. Gibt auch bei fehlender Datei eine ID (wie das Original), die sich dann nicht laden lässt.
    TextureId get_id(std::string_view name);

    bool is_alpha(TextureId id) const;              // P7, entspricht Flag 0x10
    bool ensure_loaded(TextureId id);               // für den Renderer beim ersten Zeichnen
    uintptr_t backend_handle(TextureId id) const;   // 0 = nicht geladen oder fehlgeschlagen
    const std::string& resolved_path(TextureId id) const;

    // Schalter; geben den alten Wert zurück wie die SPPD-Exporte.
    bool set_low_res_all(bool on);
    bool set_low_res_effects(bool on);
    bool set_preload(bool on);
    void set_replace_extension(std::string_view compare, std::string_view replace);

    void purge();                                    // alle GPU-Objekte frei, IDs bleiben (SPPD_PurgeTextures, vermutet)
    void preload_dir(std::string_view dir);          // optional, statt SPPD_PreCacheTextures
};

// Detailstufe (Optionsfeld +0x10) auf Schalter abbilden wie 0x4edb00; models_low_res steuert ModelLibrary.
struct DetailFlags { bool effects_low_res; bool models_low_res; };
DetailFlags detail_flags(int option_detail);

}  // namespace restta::gfx
```

```cpp
// engine/gfx/model_library.h
namespace restta::gfx {

using ModelId = int32_t;   // -1 = keins

struct LoadedModel {
    assets::PdoModel model;                 // Materialindizes schon zu TextureId umgesetzt
    float scale = 1.0f;
};

class ModelLibrary {
public:
    ModelLibrary(const files::FileSystem& fs, TextureRegistry& textures, const assets::MaterialNames& materials);
    // Wie 0x5344a0: Name ohne Endung entscheidet; ".pow" und andere Endungen werden zu ".pdo"; ein Name wird nur
    // einmal geladen. models_low_res lädt die Texturen mit _l (g_5bca60).
    ModelId load(std::string_view path, float scale);
    ModelId find(std::string_view name) const;
    const LoadedModel* get(ModelId id) const;
    void set_models_low_res(bool on);
    void release(ModelId id);
    void release_all();
};

}  // namespace restta::gfx
```

### 4.3 Datenfluss

```
Start:   FileSystem ─► load_materials ─► MaterialNames
                    └► load_key_pools ─► KeyPools ─────────────► Objekte/Animation (Abtasten)
Menü:    "Fonts/Fonts_eng.b2d" ─► ProfileIni ─► parse_b2d ─► B2dDocument ─► build_font ─► Font ─► Oberfläche
                                                          └► T-Pfade ─► TextureRegistry::get_id ─► TextureId
Zeichnen: Renderer ─► ensure_loaded(id) ─► decode_ppm ─► build_mips ─► TextureBackend::create (GL)
Einsatz: ModelLibrary::load("export/pows/x.pow") ─► .pdo ─► parse_pdo ─► apply_scale ─► Material ─► get_id
         Terrain ─► PowFile ─► MATS ─► get_id
```

### 4.4 Hinweise für OpenGL 2.1 und XP

- Texturen als `GL_RGBA8` hochladen, `P6` vorher auf RGBA erweitern (`to_rgba`), `glPixelStorei(GL_UNPACK_ALIGNMENT, 1)` für Breiten 4 und 8.
- Mipmaps auf der CPU (`build_mips`) und `GL_TEXTURE_MAX_LEVEL` auf die Stufenzahl setzen (GL 1.2), sonst ist die Textur unvollständig, wenn weniger Stufen als bis 1 x 1 da sind. Alternative `GL_GENERATE_MIPMAP` (GL 1.4) erzeugt alle Stufen bis 1 x 1, das weicht in der Ferne leicht ab.
- Größte Textur ist 256 x 256, alle Zweierpotenzen: keine Erweiterung nötig, auch nicht für die GeForce 7800 unter XP.
- Speicher: alle 5558 Bilder voll entpackt sind 88,96 Mio. Pixel, als RGBA rund 340 MiB, mit Mipmaps rund 450 MiB (aus der Größenverteilung in 2.1). Darum verzögert laden wie das Original und Karten-Texturen beim Kartenwechsel freigeben (`purge`).
- Keine Datei wird direkt mit `fopen` geöffnet, nur über `files::FileSystem` (Groß-/Kleinschreibung unter Linux und macOS).

### 4.5 Abhängigkeiten

- braucht: `core/files.h`, `core/binary.h` (`BinaryReader`), `core/text.h` (`LineReader`, `parse_int`, `parse_float`), `core/math.h` (`vec3`, `vec4`), `core/log.h`.
- wird gebraucht von: Renderer (Backend, Alpha-Flag), Oberfläche (B2D, Schriften), Objekte (Modelle, Schlüssel), Terrain (POW, Texturen), Effekte (Texturen), Optionen (Detailstufe).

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
- **Textur-Spur**: im 1:1-Nachbau (`src/d3d/game/d3d_0e.cpp`, `texture_get_id_10011450`) ein Log der Namen und IDs einschalten, ein Menü und den Trainingseinsatz durchlaufen und die Liste (Reihenfolge, IDs, aufgelöste `_l`-Namen) mit `TextureRegistry` gegen dieselben Aufrufe vergleichen. Erst wenn ein Lauf des Nachbaus erlaubt ist (anderer Agent oder Integration).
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
