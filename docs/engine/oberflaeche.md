# Subsystem Oberfläche: Frames, Menüs, Bildschirme, Knöpfe, Dialoge, HUD (Spezifikation für den Neubau)

Stand 30.11.2026, Nvidia-Stand (`StarshipTroopers.exe`, Basis 0x400000, MD5 `1e9e6dcbc359de814ab4956b254bb993`, gleich der Datei in `stta-community-patch/work/nvidia`). Grundlage: Nachbau in `src/re/game/*.cpp` (Funktionen mit `// FUNCTION: STTA 0x...`), `docs/frame.md`, `docs/eingabe.md`, `docs/objekte.md`, `docs/locale.md`, `docs/renderer.md`, Datenabschnitt der Exe (Strings und Tabellen per Skript gelesen) und die Dateien der Installation `D:/Games/stta/restta`.

Kennzeichnung: **belegt** heißt mit Adresse, Datei oder Zählung an der Installation nachgewiesen. **Vermutet** heißt plausibel, aber nicht geprüft. Viele Bildschirm-Handler sind im Nachbau nur als naked asm 1:1 vorhanden (`text_w24_*.cpp`, `text_w23_*.cpp`); ihre Logik ist dort nicht in Worte gefasst. Was hier über sie steht, stammt aus Aufruflisten, Konstanten und Strings und ist entsprechend markiert.

Originalcodes (Nachrichtennummern, Tabellenkennungen, Offsets) stehen nur als Beleg. Der Neubau bekommt eigene Namen und Strukturen (Regel aus `docs/engine.md`).

## 1. Zweck und Grenzen

### 1.1 Was die Oberfläche im Original ist

Die Oberfläche ist kein eigenes Modul mit klarer Schnittstelle, sondern setzt sich aus fünf Schichten zusammen:

1. **B2D-Dateien** (`*.b2d`, INI-Text): Texturliste, benannte Rahmen ("Frames") mit Bildausschnitten ("Boxes") und Knöpfen ("PushButtons"). Lader der Engine `fn_53a030` (alle Rahmen) und `named_node_load_ini_53a460` (ein Rahmen), Knopflader des Spiels `b2d_ini_load_404e50`. Belegt (Abschnitt 2).
2. **Empfänger und Nachrichten** (allgemeines Objektsystem, `docs/frame.md`): Jeder Bildschirm, jeder Knopf und jedes HUD-Teil ist eine Instanz eines Tabelleneintrags ("Klasse") mit Kennung, Nachrichtenfunktion und Datengröße (`table_entry_set_537960`, Instanz `table_instance_new_5379f0`, Zustellung `message_deliver` `0x537db0`, Warteschlange `message_queue_flush` `0x537f60`). Belegt.
3. **GUI-Knotenbaum** (`0x403b00` bis `0x407910`): Knoten mit Rechteck, Flags und Kindern; Treffertest, Hover, Fokus, Knopf `GUI_PUSHBUTTON` (Klasse `0xc3`), Eingabefeld `GUI_EDITBOX` (Klasse `0xc4`). Belegt (Abschnitt 3.3 bis 3.5).
4. **Ansichten und Ebenen** (`view_node_create_535ce0`, `views_render` `0x5361e0`, `view_draw` `0x5363c0`): Zeichenknoten mit Sortierschlüssel aus der Ebenentabelle `0x560990`, Zeichenrückrufe je Bildschirm (`sorted_entry_add_38_535c60`). Belegt (Abschnitt 3.6).
5. **2D-Zeichnen und Schrift** (`0x538550` bis `0x53bc60`): Bildausschnitte als texturierte Vierecke über den Renderer (`SPPD_RenderFVFPolygonPhysical`, Tabelle `+0xec`), Text aus Glyphentabellen. Belegt (Abschnitt 3.7).

Darauf sitzen die Bildschirme des Front Ends (Klassen `0x21` bis `0x3b`), die Ingame-Dialoge der Missionssteuerung (Klasse `0x04`, `Game.b2d`), das HUD (Klassen `0xc5`, `0xc6`, `0xc7`, `0xd6`) sowie Mauszeiger und Tooltips (Klasse `0x02`, vermutet).

### 1.2 Abgrenzung für den Neubau

Zur Oberfläche gehören:

- B2D-Parser und Rahmenbibliothek (Rahmen nach Name, Box nach Kennung, Knöpfe).
- Widget-Baum mit Treffertest, Hover, Fokus/Capture und Ereignisfolge; Knopf, Eingabefeld, unsichtbare Zeilenknöpfe.
- Bildschirmverwaltung: Erzeugen, Eltern-Kind-Beziehung, Ergebnis an den Elternbildschirm, Ein- und Ausblende, Ladebildschirm.
- Alle Front-End-Bildschirme, Optionsmenü, Laden/Speichern, Trainingsauswahl, Kampagnenseiten (Briefing, Ausrüstung, Debriefing usw.) als Darstellung und Bedienung.
- Ingame-Dialoge (Pause, Game Over), HUD-Leisten, Taktikkarten (Darstellung), Einheitensymbole, Mauszeiger, Tooltips.
- Schriftmetrik (Glyphentabelle aus `Fonts_<sprache>.b2d`), Textbreite, Umbruch, Ausrichtung.

Nachbarn (eigene Spezifikationen, hier nur Schnittstelle):

| Nachbar | Was die Oberfläche braucht | Beleg im Original |
|---|---|---|
| Dateischicht `engine/core/files.h`, `core/text.h` | Pfade ohne Groß-/Kleinschreibung, `..\` und `\` in B2D-Pfaden, INI-Zeilen | `b2d_ini_load_404e50` setzt das Arbeitsverzeichnis auf den Ordner der B2D-Datei |
| Grafik 2D (Meilenstein 2) | P7/P6-Bilder laden, Texturen, Vierecke mit UV und Farbe zeichnen, Beschneiden, Drehen, Ebenen | `quad_submit_53a900`, `sprite_quad_clipped_in_rect_53b120`, `quad_rotated_draw_53aa40` |
| Plattform `engine/platform/platform.h` | Maus- und Tasten-Ereignisse, Texteingabe | `input_poll` `0x533660`, Nachricht 7 an Empfänger (`docs/eingabe.md`) |
| Lokalisierung | Text je Zeilennummer, Sprachendung für `Fonts_<ext>.b2d` | `locale_get_string` `0x401730`, `locale_get_string_offset` `0x401740`, `fonts_load_402dc0` |
| Ton | Klick- und Menügeräusche, Menümusik, Dialogsprache, Lautstärke während der Blende | `sound_play_dialogue_4f4c30`, `sound_set_sfx_master_volume_4f5720` (aus `fadeblank_message_403b00`) |
| Video | Videobildschirm `0x32` ("movieplayer") | `entry_32_message_52d1a0` |
| Spielstand und Kampagne | Zug (`.plt`), Einheiten, Missionsliste, `missions/<name>/interface.txt` | `platoon_files_list_5264f0`, `ini_uuid_check_4af3b0`, `briefing_read_mandatory_52b7a0` |
| Optionen | Optionsblock (Lautstärken, Video) lesen, anwenden, speichern | `options_get` `0x402fd0`, `options_apply` `0x402fe0`, `options_registry_save_402f70` |
| Welt, Kamera, Einheiten | HUD-Daten (Auswahl, Befehle, Gesundheit), Weltkoordinaten zu Bildschirm | `command_buttons_update_4a98f0`, `screen_ray_dir_481330` |
| Objekt- und Nachrichtensystem | wird im Neubau nicht nachgebildet, die Oberfläche bekommt eigene Ereignisse | `docs/frame.md` |

Nicht übernommen wird `interface/textures/tcache/*.txf` und die übrigen `tcache`-Ordner: Das Spiel legt sie selbst an (`docs/installer.md`: nach Deinstallation bleiben nur `btlog.log` und `tcache\*.txf` zurück). Die Engine liest nur die `.ppm`.

## 2. Dateien der Installation und Formate

### 2.1 Übersicht

Ordner der Installation `D:/Games/stta/restta` (gezählt am 30.11.2026):

| Ordner | Inhalt (Oberfläche) |
|---|---|
| `interface/` | `interface.b2d`, `planets.b2d`, `frontendtacmaps.b2d`; `textures/` 179 `.ppm` (plus `tcache/`), `tacmaps/` (`tm_*.ppm`, `tacmapicons.ppm`) |
| `hud/` | `hud.b2d`, `big_tactmap.b2d`, `small_tactmap.b2d`, `uniticon.b2d`; `textures/` 67 `.ppm` |
| `game/` | `game.b2d` (Pause, Kameraleiste, Game Over); `textures/` (u.a. `pause.ppm` 196 KiB, `gameover.ppm`) |
| `common/` | `common.b2d` (Rang-, Orden-, Abzeichen-, Einheitensymbole, Tooltip-Rahmen), `talkinghead.b2d`; `profileicons/`, `unittextures/`, `textures/` (zusammen 426 `.ppm`) |
| `fonts/` | `Fonts_eng.b2d`, `Fonts_ger.b2d`, `font.b2d`, `fonts.b2d`; `textures/font.ppm`, `fonts.ppm`, `verdana.ppm` |
| `sprites/cursor/` | 41 Dateien, Mauszeiger |
| `missions/<name>/interface.txt` | 24 Dateien, erlaubte und gesperrte Ausrüstung je Einsatz (Nachbar Kampagne; Lader in `src/re/game/text_52.cpp` um Zeile 1169, dazu `briefing_read_mandatory_52b7a0`) |

Die 14 B2D-Dateien:

| Datei | Byte | `[T]` | `[F]` | `B` | `PB` | geladen von |
|---|---|---|---|---|---|---|
| `interface/interface.b2d` | 58135 | 99 | 87 | 583 | 206 | `entry_22_message_52abf0`, `entry_32_message_52d1a0`, `entry_3b_message_52c400` (String `0x58caf4`) |
| `interface/planets.b2d` | 15021 | 34 | 11 | 172 | 0 | `entry_27_message_529420` (`0x58b86c`) |
| `interface/frontendtacmaps.b2d` | 9555 | 27 | 27 | 106 | 0 | Taktikkarten `0x4f5a10`, `0x4f7c90` (String `0x586fb4`), dazu Lader in `src/re/game/text_4f.cpp` um Zeile 3037 und `text_51.cpp` um Zeile 1536 (Rahmen `tacmap_<name>`) |
| `hud/hud.b2d` | 15703 | 43 | 40 | 138 | 59 | `fn_4a73d0` (Klasse `0xc5`, `0x56c92c`) |
| `hud/big_tactmap.b2d` | 3426 | 5 | 8 | 39 | 3 | `entry_c7_message_4f5a10` (`0x586fd4`) |
| `hud/small_tactmap.b2d` | 2887 | 4 | 11 | 29 | 5 | `entry_c6_message_4f7c90` (`0x5871e4`) |
| `hud/uniticon.b2d` | 1850 | 2 | 6 | 22 | 0 | `entry_d6_message_4966e0` (`0x56b5ac`) |
| `game/game.b2d` | 4465 | 8 | 8 | 45 | 12 | `fn_4edb00` (Klasse `0x04`, `0x5851e4`) |
| `common/common.b2d` | 30337 | 109 | 7 | 270 | 0 | `icon_tables_load_4ae7e0` (`0x56665c`), `tooltip_boxes_load_47a2a0` |
| `common/talkinghead.b2d` | 826 | 1 | 1 | 9 | 0 | String `Common/TalkingHead.b2d` in der Exe, Lader nicht verfolgt |
| `fonts/Fonts_eng.b2d` | 24183 | 3 | 4 | 336 | 0 | `fonts_load_402dc0` (Format `0x5608f0` `Fonts/Fonts_%s.b2d`) |
| `fonts/Fonts_ger.b2d` | 26241 | 3 | 4 | 364 | 0 | dasselbe, Sprache `ger` |
| `fonts/font.b2d` | 35646 | 2 | 13 | 498 | 0 | kein Dateiname in der Exe (Byte-Suche), vermutet unbenutzt |
| `fonts/fonts.b2d` | 16658 | 1 | 6 | 245 | 0 | kein Dateiname in der Exe, vermutet unbenutzt |
| **Summe** | | **341** | **233** | **2856** | **285** | |

### 2.2 B2D: Aufbau

INI-Text, Latin-1, Zeilenenden `\r\n`, erste Zeile `; Blue Tongue 2D file`, Abschnitt `[Document]` mit Werkzeugangaben (ignoriert). Gelesen wird ausschließlich über `GetPrivateProfileStringA` (Import `0x55c08c`) und `GetPrivateProfileIntA`, je Schlüssel neu. Formatstrings aus der Exe:

| Adresse | Wert | Verwendung |
|---|---|---|
| `0x5ad034` | `T%d` | Texturabschnitte, ab 0 bis zum ersten fehlenden |
| `0x5ad030` | `F` | Pfad der Textur (Puffer 0x104) |
| `0x5ad02c` | `UId` | Kennung der Textur, `GetPrivateProfileInt`, Vorgabe -1 |
| `0x560c3c` | `F%d` | Rahmenabschnitte, ab 0 bis zum ersten fehlenden |
| `0x560c38` | `D` | Kopf des Rahmens |
| `0x560c28` | `"%[^"]" %d %d` | Kopf: Name, Breite, Höhe |
| `0x5ad028` | `B%d` | Boxen eines Rahmens, ab 0 bis zur ersten fehlenden |
| `0x5acffc` | `"%[^"]" %d %d %d %d %d %d %d %d %f %f %f %f` | Box |
| `0x560c20` | `PB%d` | Knöpfe eines Rahmens |
| `0x560c00` | `"%[^"]" "%[^"]" %d %d %d %d %d` | Knopf |

**Textur `[T<n>]`** (Lader `fn_53a030`, Eintrag `owner_entry_add_539d80(liste, UId, pfad)`):

| Schlüssel | Typ | Bedeutung | Beleg |
|---|---|---|---|
| `F` | Text in Anführungszeichen | Pfad relativ zum Ordner der B2D-Datei, mit `\`, `.\` und `..\` (z.B. `"..\INTERFACE\textures\multiplay5.ppm"` in `game.b2d`) | `fn_53a030` setzt das Arbeitsverzeichnis auf den B2D-Pfad, `working_dir_copy_533c60` macht den Pfad absolut |
| `UId` | int | Kennung, auf die Boxen verweisen. **Nicht** der Abschnittsindex (`interface.b2d`: `[T8]` hat `UId=9`) | `list_c_find_c_539d40(liste, uid)` in `fn_53a030` |

**Rahmen `[F<n>]`, Schlüssel `D`:** `"Name" Breite Höhe`. Name mit Leerzeichen kommt vor (`"text blocks"`, `"formation _back"`, `"tooltips frn"`; 12 Fälle). Suche nach Name ohne Groß-/Kleinschreibung (`list_4_find_by_name_539ed0`, `named_node_load_ini_53a460` mit `strcmpi_crt`). Nötig, weil der Code z.B. `tacmap_%s` formatiert (`0x586fa8`), die Datei aber `TacMap_c1m2` und `tacmap_c3m1` mischt.

**Box `B<n>`** (Unterknoten `list_58_new_node_539e90`, Feldablage in `fn_53a030`; Werte 0 bis 7 per `%d`, 8 bis 11 per `%f`):

| Feld | Typ | Ablage im Original | Bedeutung | Beleg |
|---|---|---|---|---|
| Name | Text | `+0x34` (nur mit `with_text == 1`) | frei; bei Schriften das Zeichen als Dezimalzahl (`B0="33"`) | `fn_53a030` |
| 0 | int | `+0x1c` | UId der Textur, -1 = keine (reines Rechteck, z.B. Textfeld) | `list_c_find_c_539d40(liste, v[0])` füllt `+0x30` |
| 1 | int | `+0x08` | Kennung der Box im Rahmen. Bei Knopfrahmen 100/101/102 (Zustände), bei Schriften der Zeichencode 0..255, sonst frei (0, 1000, 1..15 ...) | `list_58_find_next_by_key_539f20(rahmen, 0, 0x64..0x66)` in `b2d_ini_load_404e50`; `font_frames_copy_5383e0` (Index < 0x100) |
| 2, 3 | int | `+0x0c`, `+0x10` | x, y der linken oberen Ecke im Rahmen | Werte (z.B. `uniticon.b2d` `B0 ... 0 0 22 22` im Rahmen 176x66) |
| 4, 5 | int | `+0x14`, `+0x18` | Breite, Höhe in Pixeln; bei Schriften Vorschub = Breite | `glyphs_draw_538550` (x += `+0x14`), `font_frames_copy_5383e0` (Maxima von `+0x14`, `+0x18`) |
| 6, 7 | int | nicht gespeichert | Pixelursprung in der Textur (Werkzeugangabe) | Prüfung: in 2008 von 2008 Boxen mit Textur und u > 0 gilt `px / Texturbreite == u` (Abweichung < 0,0005) |
| 8, 9 | float | `+0x20`, `+0x24` | u, v der linken oberen Ecke, normiert | `sprite_quad_clipped_xy_scaled_53b920` (Texturbereich `+0x20..+0x2c`) |
| 10, 11 | float | `+0x28`, `+0x2c` | Breite und Höhe in UV | dieselbe Stelle |

**Knopf `PB<n>`** (Lader `b2d_ini_load_404e50`, Unterknoten `list_subnode_create_404d60`):

| Feld | Typ | Ablage | Bedeutung | Beleg |
|---|---|---|---|---|
| Name 1 | Text | Name, Kennung `+0x1c` | Steuername; über die Namenstabelle des Bildschirms zur Knopfkennung (`name_table_lookup_4051e0`, -1 ohne Treffer) | `b2d_ini_load_404e50` |
| Name 2 | Text | Boxen `+0x60/+0x64/+0x68` | Name des Rahmens mit den Zustandsbildern (Boxen 100, 101, 102). `" "` = unsichtbarer Knopf (23 Fälle: `OP_M0..10`, `LS_0..10`, `NewButton0`), dann alle drei 0 | `list_58_find_next_by_key_539f20(rahmen, 0, 0x64/0x65/0x66)` |
| Wert 1 | int | `+0x08` | in allen 285 Knöpfen 0; Bedeutung offen | Zählung |
| x, y, w, h | int | `+0x0c..+0x18` | linke obere Ecke relativ zum Rahmenursprung, Größe | `child_nodes_create_405230`: Mitte = `(x + w*0.5, y + h*0.5)` plus Ursprung, Halbmaße `w*0.5`, `h*0.5` (`0x55c308` = 0.5) |

Belegte Eigenheiten des Lesers, die der Neubau nachbilden muss:

- Abschnitte und Schlüssel ohne Groß-/Kleinschreibung (Windows-Profil-API; Annahme nach API-Verhalten, in den 14 Dateien kommen keine doppelten Abschnitte vor, geprüft).
- Ein Wert, der mit `"` beginnt **und** endet, verliert beide Anführungszeichen (API-Verhalten, Annahme). Darum kommt `F=".\Textures\a.ppm"` ohne, `D="Pause" 171 167` dagegen mit dem führenden `"` an, das `"%[^"]"` braucht.
- Aufzählungen (`T%d`, `F%d`, `B%d`, `PB%d`) enden beim ersten fehlenden Schlüssel oder beim ersten `sscanf` mit falscher Feldzahl (`!= 3`, `!= 7`, `!= 13`, Code in `fn_53a030`, `b2d_ini_load_404e50`). In den 14 Dateien gibt es keine Lücken (geprüft).
- Wertpuffer 0x400 Byte, Namen 0x40 Byte (`b2d_ini_load_404e50`: `char name[0x40]`).
- Zeitmessung: `b2d_ini_load_404e50` loggt `[B2D] [%s] took %.2f seconds to load. Percentage spent in GPPS was %%%.2f.` (`0x560bb4`). Für den Neubau ohne Bedeutung.

Knopfrahmen haben drei Zustandsboxen 100, 101, 102 untereinander (z.B. `interface.b2d` `ok_icon` 40x120: 100 bei y 0, 102 bei y 40, 101 bei y 80). Zehn Rahmen haben nur 100 und 101 (`agression_button1..4`, `bh_button`, `bs_button`, `sb_button`, `hide_button`, `hb_button`, `hs_button`); der fehlende Zustand bleibt dann 0 (geprüft per Skript gegen die PB-Verweise).

### 2.3 Bilder `.ppm`

Nachbar Grafik 2D, hier nur, was die Oberfläche voraussetzt. Kopf ASCII: `P7` bzw. `P6`, Kommentarzeile `# File created by Blue Tongue Software's PPM Photoshop format plugin.`, `Breite Höhe`, `255`, dann Pixel. Unter allen `.ppm` der Installation: 694 `P7`, 4864 `P6` (`P6` u.a. in `common/profileicons`). `P7` hat 4 Byte je Pixel: `buttons_final.ppm` 262229 Byte = 85 Byte Kopf + 256 * 256 * 4. Reihenfolge der Kanäle und Alpha-Bedeutung: Sache der Grafik-Spezifikation. Texturgrößen der 341 B2D-Texturen (Kopf gelesen): 16x16, 32x32, 64x64, 128x128, 256x256, alle quadratisch und Potenzen von 2.

### 2.4 Schriften

`fonts_load_402dc0` lädt aus `Fonts/Fonts_<ext>.b2d` (`ext` aus der Sprachtabelle, `docs/locale.md`) vier Rahmen nach `0x5b190c[0..3]`, Zugriff `font_get_402d70(i)` (43 Aufrufer, `i >= 4` ist `bt_fatal`):

| Index | Rahmen (String) | Größe des Rahmens (eng) |
|---|---|---|
| 0 | `FrontEnd` (`0x5608e4`) | 242 x 34 |
| 1 | `text blocks` (`0x5608d8`) | 242 x 34 |
| 2 | `BigItalicFont` (`0x5608c8`) | 232 x 40 |
| 3 | `Verdana20PT` (`0x5608bc`) | 430 x 101 |

`font_frames_copy_5383e0` macht aus einem Rahmen eine Glyphentabelle (0x3408 Byte): Wort 0 = größte Höhe, Wort 1 = größte Breite, ab +8 256 Einträge à 0x34 Byte, Index = Box-Kennung (nur < 0x100). Fehlt der Rahmen: `bt_fatal("Unable to find frame [%s] in font file [%s]!")` (`0x5acfcc`). Texturen: `font.ppm`, `verdana.ppm`, `fonts.ppm` (alle drei Sprachdateien gleich). Es gibt nur `Fonts_eng` und `Fonts_ger`, aber Locale-Dateien für `eng`, `ger`, `fre`, `spa` (offen, Abschnitt 7).

### 2.5 Mauszeiger

Tabelle `0x565e98`, 31 Einträge à 0x24 Byte, geladen von `load_cursor_sprites_47a190` über die Renderer-Funktion `+0x7c` (`SPPD_TextureGetID`) nach `p+0x20`. Belegt sind Pfad und Werte, die Bedeutung der Werte ist vermutet:

| Wort | Beispiel (`hand.ppm`) | Bedeutung (vermutet) |
|---|---|---|
| 0 | Zeiger auf `sprites/cursor/hand.ppm` | Bilddatei (belegt) |
| 1, 2 | -16, -12 | Versatz des Bildes zum Mauspunkt (Hotspot) |
| 3 | 1 (bei Animationen 8 oder 4, z.B. `move2.ppm`, `select_active.ppm`) | Bildzahl |
| 4, 5 | 0; 0.5 bei zweiter Variante desselben Bildes | Start-u, Start-v im Blatt |
| 6, 7 | 0.25, 0.25 bzw. 0.5 | Bildbreite und -höhe in UV |
| 8 | 0.1 oder 0.05 | Sekunden je Bild |

Namen (Reihenfolge = Index): `select2`, `hand`, `move2` (zweimal), `attack2`, `attack_cant`, `select_active` (zweimal), `heal`, `healno`, `repair`, `repair_cant`, `retrieve`, `retrieve_cant`, `airstrike`, `airstrike_cant`, `attack2`, `artillery_cant`, `attack2`, `microrockets_cant`, `guard`, `guard_cant`, `medivac`, `medivac_cant`, `mind_control`, `mind_control_cant`, `lay_mine`, `lay_mine_cant`, `assignwaypoint`, `assignwaypoint_cant`, `attackground`.

### 2.6 Tabellen der Exe, die Bildschirme an B2D-Rahmen binden

`names_lists_create_403610(b2d, besitzer, ansicht, rahmenliste, knopfnamen, anzahl)` ist die zentrale Bindung: lädt die B2D-Datei (`call_53a030_zero_53a010`), sucht jeden Rahmen der Liste, lädt bei vorhandener Knopfnamentabelle die `PB`-Zeilen (`b2d_ini_load_404e50`) und legt für jeden Rahmen der Liste, der Knöpfe hat, Knopfknoten an (`child_nodes_create_405230`). Aufrufe (Argumente aus dem naked asm):

| Aufrufer | Datei | Rahmenliste (12 Byte: Name, a, b) | Knopfnamen (8 Byte: Name, Kennung) | Anzahl |
|---|---|---|---|---|
| `entry_22_message_52abf0` (Front End) | `Interface/Interface.b2d` | `0x58b948` | `0x58bb28` | 40 |
| `entry_3b_message_52c400` (Laden) | `Interface/Interface.b2d` | `0x58cec0`: `load_1`, `LoadingDead`, `LoadingMissionFailed`, `load_bar` | keine | 4 |
| `fn_4a73d0` (HUD) | `hud/hud.b2d` | `0x56bd58` (22 Rahmen) | `0x56be60` (59 Namen) | 22 |
| `fn_4edb00` (Missionssteuerung) | `Game/Game.b2d` | `0x584bf8`: `Pause`, `CameraBar`, `GameOver` | `0x584c20` (12 Namen) | 3 |
| `entry_c7_message_4f5a10` (große Karte) | `hud/big_tactmap.b2d` | `0x586e68`: `big_map`, `pointers`, `radar_frame`, `map_boundary` | `0x586e98`: `mb`, `bh`, `bs` | 4 |
| `entry_c6_message_4f7c90` (kleine Karte) | `hud/small_tactmap.b2d` | `0x587010`: `tacmap_on`, `tacmap_off`, `pointers`, `camera_icon`, `radar_frame` | `0x587050`: `p1`, `h1`, `sb`, `hs`, `hb` | 5 |
| `entry_d6_message_4966e0` (Einheitensymbole) | `hud/uniticon.b2d` | `0x56b4e0`: `Fuel`, `unit_icons`, `health`, `LT_FRAME`, `black_bar`, `bugicon` | Register, nicht gelesen | 6 |

Rahmenliste des Front Ends `0x58b948` (Index: Name; a, b ungleich 0 in Klammern): 0 `FederalNetwork`, 1 `SelectOption`, 2 `Options`, 3 `LoadSaveCapaign`, 4 `CampaignGame`, 5 `TerranSpacePanel`, 6 `StarshipTroopersBackground`, 7 `NewPlatoon`, 8 `MissionMap`, 9 `Xenograph`, 10 `BugIcon`, 11 `UnitDescription`, 12 `PlatoonManagerControlPanel`, 13 `PlatoonManagerControlPanelDebrief`, 14 `PlatoonManagerDialogue`, 15 `LoadingMissionFailed`, 16 `LoadingDead`, 17 `StrikeTeam` (0, 3), 18 `PlatoonSetup` (1, 3), 19 `MissionBrief`, 20 `MissionDebrief`, 21 `WeaponLock`, 22 `UnitEquip`, 23 `UnitEquipFront`, 24 `UnitEquipSuit`, 25 `UnitEquipWeapon` (2, 0), 26 `UnitEquipTech` (3, 0), 27 `UnitEquipWeaponInventory` (4, 4), 28 `UnitEquipTechInventory` (5, 8), 29 `MissionResults`, 30 `DBOverlays`, 31 `Upgrades`, 32 `TrainingSelect`, 33 `TrainingSelectIcons`, 34 `suitupgrade1_2`, 35 `suitupgrade2_3`, 36 `StrikeTeam_b`, 37 `PlatoonSetup_b`, 38 `UnitEquipFront_l`, 39 `UnitEquipFront_r`.

Die Werte a und b schreibt `names_lists_create_403610` in jeden Knopf des Rahmens (`list_set_obj_14_4057a0`, `list_set_obj_18_4057d0`, Felder `+0x14`, `+0x18` der Knopfinstanz). Bedeutung offen; die Paare sehen nach Gruppe/Seite aus (vermutet).

Knopfnamen des Front Ends `0x58bb28` (Name zu Kennung, 203 Einträge `0x58bb28` bis `0x58c178`, Ende bei Name 0). Gruppen:

| Kennung | Namen | Bildschirm (vermutet, außer markiert) |
|---|---|---|
| 0x00..0x05 | `ContinueGame`, `NewGame`, `LoadGame`, `GameOptions`, `ExitGame`, `Training` | Hauptmenü, Rahmen `SelectOption` (belegt durch `interface.b2d` `[F5]`) |
| 0x06..0x11 | `MissionBriefing`, `UnitDescription`, `UnitEquip`, `LaunchTeam`, `ExitCampaign`, `MissionMap`, `Xenograph`, `XenographBug/TextUp/Down`, `ExitDebrief` | Kampagnenleiste |
| 0x12..0x17 | `NP_PlatoonLeft/Right`, `NP_NameLeft/Right`, `NP_OK`, `NP_Cancel` | neuer Zug |
| 0x1a..0x2e | `c4..c6`, `BriefUp/Down`, `DebriefUp/Down`, `UG0..UG13` | Briefing, Debriefing, Aufwertungen |
| 0x2f..0x54 | `STToggleIconDisplay`, `STSquad1..3`, `AutoSelect`, `s1..s21` und Pfeile, `PSSquad1..6` | Strike Team, Platoon Setup |
| 0x55..0x78 | `p1..p36` | Platoon-Plätze |
| 0x79..0x91 | `MedalLeft/Right`, `UEWeapon/TechUp/Down`, `SetDefaultWeapons/Tech`, `eqs1..7`, `eqw1..3`, `eqt1..3`, `eqi1..4` | Ausrüstung |
| 0x92..0x96 | `TR_CANCEL`, `TR_1..TR_4` | Trainingsauswahl (belegt, `docs/eingabe.md`) |
| 0x97, 0x98 | `UG_12`, `UG_23` | Anzuganstieg |
| 0x99..0xa7 | `LS_0..LS_10`, `LS_LOAD_OK/CANCEL`, `LS_SAVE_OK/CANCEL` | Laden/Speichern |
| 0xa8..0xcc | `OP_M0..M10`, `OP_MUP/DOWN`, `OP_TEXTQUAL*`, `OP_32TEXT*`, `OP_32COL*`, `OP_TER*`, `OP_PART*`, `OP_SUR*`, `OP_SOUNDHARDWARE*`, `OP_SOUNDQUAL*`, `OP_SOUNDSFX/MUSIC/SPEECH*`, `OP_OK`, `OP_CANCEL` | Optionen (belegt, `options_video_menu_init_527f60` nutzt 0xa8..0xb4, 0xb7..0xba, 0xc1/0xc2) |

Achtung: `OP_32COLUP` = 0xb9, `OP_32TEXTUP` = 0xb7; die Kennungen folgen nicht der Reihenfolge der Tabelle. Der Neubau übernimmt die Paare als Daten (kurze Bezeichner, keine Spieltexte).

HUD-Knopfnamen `0x56be60`: `slot_1..21` (0..20), `group_1..3` (21..23), `f` (24), `command_1..17` (25..41), `weapon_1/2`, `tech_1/2`, `agg_1..4`, `form_1..8` (42..57), `is` (58). Missionssteuerung `0x584c20`: `PauseResume` 0, `PauseExit` 1, `PauseRestart` 2, `OP_SOUND{SFX,MUSIC,SPEECH}{UP,DOWN}` 3..8, `GameOverRestart` 9, `GameOverRetry` 10, `GameOverExit` 11.

## 3. Verhalten des Originals

### 3.1 Bildschirmklassen

Registriert in `tables_register_all_403110` und darüber `register_entries_all_52ab50`. Größe = Instanzdaten (Wort 3 des Eintrags).

| Klasse | Nachrichtenfunktion | Größe | Inhalt | Beleg / Status |
|---|---|---|---|---|
| `0x02` | `fn_479580` | 0x28c | Mauszeiger und Tooltips, Ziel `g_5b1c28` der Nachrichten 0x14 bis 0x17 | vermutet: Tooltip-Daten `+0x1e0..+0x27c` (`tooltip_boxes_load_47a2a0`, Alpha `+0x27c` in `text_box_draw_47a330`) passen in 0x28c |
| `0x04` | `fn_4edb00` | 0x814 | Missionssteuerung: `Game.b2d` (Pause, Kameraleiste, Game Over), Schattensprites, Speichern von Zug und Abschüssen | belegt (Strings `0x5851e4`, `[MISSCONT]`, `[MISSIONCONTROLLER]`) |
| `0x21` | `entry_21_message_52d700` | 0x48 | Kamera ("Camera", "Object_%d", `fpu_sin/cos`) | Zweck vermutet (Kamerafahrt im Menühintergrund) |
| `0x22` | `entry_22_message_52abf0` | 0x1818 | Wurzel des Front Ends ("Federal Network"): lädt `Interface.b2d`, `training.plt` und Einsätze, legt die übrigen Bildschirme an | belegt (`docs/eingabe.md`, Strings `0x58caf4`, `0x58cab0`) |
| `0x23` | `entry_23_message_529c00` | 0x18 | Hauptmenü (Knopfleiste `SelectOption`) | belegt: legt die Knöpfe bei (640 - Rahmenbreite, 480 - Rahmenhöhe) an (`rect_update_all_405600` mit `0x55c960` = 640.0, `0x55c964` = 480.0), schaltet Knopf 0 `ContinueGame` nur aktiv, wenn `platoons/inplay.plt` existiert und `ini_uuid_check_4af3b0` passt (dann lädt `fn_4af440` den Zug), Knopf 1 `NewGame` abhängig von `0x5d2230` (Bedeutung offen); `TR_CANCEL` führt zurück zu `0x23` (`docs/eingabe.md`) |
| `0x24` | `entry_24_message_5266f0` | 0xb0 | Neuer Zug (Vorgaben "Johnny", "Wildcats") | vermutet |
| `0x25` | `entry_25_message_525b70` | 0x18ec | Laden/Speichern (`platoon_files_list_5264f0`, `fn_4afa00` Spielstand schreiben) | vermutet |
| `0x27` | `entry_27_message_529420` | 0x2c | Einsatz laden: `Interface/planets.b2d`, "Destroying all DObject instances" | belegt als Ziel nach der Trainingsauswahl (`docs/eingabe.md`) |
| `0x28` | `entry_28_message_528870` | 0xb0 | Kampagne (Missionsnamen `c1m1a`...), legt `0x29`..`0x2e` an | belegt (Aufrufe `table_instance_new_5379f0`) |
| `0x29`, `0x2a`, `0x2b`, `0x2c`, `0x2d`, `0x2e` | `0x51cc70`, `0x51e550`, `0x520b60`, `0x5201d0`, `0x524800`, `0x522140` | 0xb4c, 0x310, 0xd94, 0x172c, 0x30, 0xb90 | Kampagnenseiten (Briefing, Einheit, Ausrüstung, Strike Team, Platoon Setup, Karte, Xenograph, Debriefing); Zuordnung offen | Klassen belegt, Zuordnung offen. Zeichenfunktionen in der Nähe: `panel_434_draw_51d900`, `unit_screen_draw_51ecc0`, `unit_stats_screen_draw_51f080`, `debriefing_score_platoon_51f9b0`, `unit_stats_compare_draw_524e90` ("Trooper Profile", `docs/start.md`) |
| `0x31` | `entry_31_message_52a450` | 0x1c | Trainingsauswahl | belegt (`docs/eingabe.md`) |
| `0x32` | `entry_32_message_52d1a0` | 0x2c | Videospieler ("movieplayer") | belegt (String `0x58cf58`) |
| `0x33` | `entry_33_message_52ca80` | 0x1c | unbekannt: Winkelrechnung (`atan_ratio_tan_tan_535640`), sperrt Eingabe (`set_input_locked_52cfe0`), Nachrichten 0x1213..0x1216 | offen |
| `0x34` | `entry_34_message_52b9f0` | 0x2c | setzt `0x5b18a8` (hält die Objektphasen an, `docs/frame.md`), sperrt Empfänger (`receivers_block_538320`), liest Optionen | vermutet Ingame-Optionen |
| `0x36` | `entry_36_message_5270d0` | 0x158 | Optionen | belegt (`options_video_menu_init_527f60`, `options_apply_reinit_5286b0`) |
| `0x3a` | `fadeblank_message_403b00` | 0x34 | Blende (`sprites/effects/fadeblank.ppm`), Nachrichten 0x1013 bis 0x1018 | belegt |
| `0x3b` | `entry_3b_message_52c400` | 0x234 | Ladebildschirm mit Balken | belegt (Rahmenliste `0x58cec0`) |
| `0xc3` | `entry_c3_message_405c90` | 0xe0 | `GUI_PUSHBUTTON` (`0x56097c`) | belegt |
| `0xc4` | `entry_c4_message_407060` | 0x344 | `GUI_EDITBOX` (`0x560970`) | belegt |
| `0xc5` | `fn_4a73d0` | 0x307c | HUD (Strike-Team-Leiste, Befehle, Info) | belegt (`hud/hud.b2d`) |
| `0xc6`, `0xc7` | `entry_c6_message_4f7c90`, `entry_c7_message_4f5a10` | 0x14d0, 0x14f0 | kleine und große Taktikkarte | belegt |
| `0xd6` | `entry_d6_message_4966e0` | 0x90 | Symbole über Einheiten (Rang, Gesundheit, Treibstoff) | belegt (`hud/uniticon.b2d`) |
| `0xd1`, `0xd2` | `0x480d40`, `0x481da0` | 0x140, 4 | `st_UserInput` (Spielsteuerung) bzw. Editor ("Edit(Green)") | Nachbar Eingabe/Spiel, nicht Oberfläche |

### 3.2 Bildschirmfluss im Front End

Belegt aus den Erzeugungsaufrufen (`table_instance_new_5379f0(klasse, eltern, ...)` im naked asm) und `docs/eingabe.md`:

```
Start (game_init 0x401e70: Renderer auf 640x480)
  -> 0x22 Front End (Interface.b2d)
       legt an: 0x23 Hauptmenü, 0x24, 0x25, 0x27, 0x28, 0x31, 0x32, 0x36
       0x23 Hauptmenü --(Training)--> 0x31 Trainingsauswahl, --(GameOptions)--> 0x36 Optionen (Weg über 0x22, Details offen)
       0x31 Trainingsauswahl --(Knopf 0x93..0x96)--> zurück an 0x22 (Nachricht 5, Art 0x31)
            0x22 lädt training.plt und Einsatz aus 0x58bf4c + id*4, legt 0x27 an
       0x31 --(TR_CANCEL 0x92)--> 0x22 öffnet wieder 0x23 (docs/eingabe.md: "0x92 zurück zu 0x23")
       0x28 Kampagne -> legt an: 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e
       0x27 Einsatz laden -> Spiel (Klasse 0x04 Missionssteuerung, HUD 0xc5 ...)
```

Welcher Knopf welche Klasse öffnet, ist außer bei Training, Abbrechen und dem Ziel der Optionen nicht verfolgt (Arbeitspakete U7, U10, U11).

Ablauf eines Bildschirms (belegt für `0x31` in `docs/eingabe.md`, gleiche Aufrufmuster in `0x23`, `0x24`, `0x25`, `0x27`, `0x36`, `0x3b`; die Blende ruft `frame_seconds_get` auf, das stützt Sekunden als Einheit der Blendenwerte):

1. Nachricht 1 (Erzeugen): Ansichtsknoten anlegen (`view_node_create_535ce0` mit Ebene aus `0x560990`), Zeichenrückruf eintragen (`sorted_entry_add_38_535c60`), Zeitgeber anlegen (`timer_add_537610`), Einblende starten: `input_dispatch_1014_4041a0(bildschirm, 0, 0, 1.0f, 0.4f)`.
2. Nachricht 8 (Takt, je Frame): Zeit fortschreiben (`frame_seconds_get`).
3. Eingabe-Ereignisse der Knöpfe: 0x821 (Zeiger über Knopf, Auswahl setzen), 0x823 (Klick).
4. Klick auf einen Knopf, der den Bildschirm verlässt: Ausblende `input_dispatch_1014_p4_404210` mit `(bildschirm, 1, knopfkennung, 0, 0.4f)`.
5. Nachricht 0x1016 (Blende fertig): `message_queue_add_norc_5381f0(bildschirm, 2, knopfkennung, 0)`, also Nachricht 2 (Zerstören) mit der Kennung als Ergebnis über die Warteschlange.
6. Der Elternbildschirm bekommt Nachricht 5 mit der Klasse des Kindes und dem Ergebnis und entscheidet, was folgt.

Nach dem Laden großer Daten rufen die Bildschirme `frame_stats_warmup` `0x533f50` (100-mal `frame_stats_update`, `docs/frame.md`), damit die Frame-Zeit danach nicht springt (belegt durch die Aufruflisten von `0x22`, `0x23`, `0x25`, `0x31`, `0x36`). Im Neubau: Takt nach Ladevorgängen zurücksetzen.

Die Zahlenwerte der Blende (1.0 und 0.4, bei `0x34` auch 0.7 = `0x3f333333`) sind belegt, ihre Bedeutung (Zieldeckkraft, Dauer in Sekunden) ist **vermutet**: `input_dispatch_1014_4041a0(a, b, c, d, e)` baut `{d, a, b, c}` und gibt `e` als zweites Argument mit (Code in `text_40.cpp`). Während der Blende regelt `fadeblank_message_403b00` die Effektlautstärke (`sound_set_sfx_master_volume_4f5720`, belegt), Verlauf offen.

### 3.3 GUI-Knotenbaum

Knoten 0x6c Byte (`child_node_create_404a30`), belegt sind diese Felder:

| Feld | Inhalt | Beleg |
|---|---|---|
| `+0x0c` | Empfänger (Instanz der Knopfklasse), an ihn gehen die GUI-Nachrichten | `message_813_if_changed_404360`, `message_deliver_817_4043b0` |
| `+0x10` | Knopfkennung + Versatz | `child_nodes_create_405230`: `+0x10 = id + a4` |
| `+0x1c` | Ansichtsknoten (Besitzer) | `child_node_create_404a30` |
| `+0x20..+0x2c` | x, y, w, h aus der B2D-Datei (int) | `child_nodes_create_405230` |
| `+0x30..+0x3c` | Rechteck relativ zur Mitte (`-w/2, -h/2, w/2, h/2`, float) | `rect_set_from_parent_405750` |
| `+0x40`, `+0x44` | Mitte (float), Eltern-Versatz eingerechnet | dieselbe |
| `+0x48` | float, beim Anlegen 1.0 (vermutet Deckkraft oder Maßstab) | `child_nodes_create_405230` |
| `+0x4c` | Flags: Bit 0 gesperrt, Bit 1 mit Prüfrückruf `+0x5c`, Bit 2 aktiv | `child_hit_test_4047b0`, `obj_set_flag4_4056e0` |
| `+0x50` | Elternknoten (0 = an der Ansicht) | `child_hit_test_4047b0` |
| `+0x54` | Kinderliste, in Einfügereihenfolge, sortiert nach einem Schlüssel | `child_node_create_404a30` |
| `+0x68` | referenzgezählte Daten | `node_destroy_404b50` |

Regeln (belegt):

- **Treffertest** `child_hit_test_4047b0`: Liste **von hinten** durchsuchen (zuletzt eingefügt = oben), gesperrte (Bit 0) und nicht aktive (ohne Bit 2) überspringen, Punkt ins Koordinatensystem der Ansicht bringen (`view_point_from_root_535a60`), Rechteck mit Versatz prüfen, rekursiv in die Kinder. Erster Treffer gewinnt.
- **Fokus/Capture**: Global `0x5d2224` hält den aktuellen Knoten. `message_813_if_changed_404360(p)`: Ist p schon aktuell, nichts. Sonst den alten mit 0x814 loslassen (`message_deliver_814_404300(0)`); verweigert der alte (Antwort 0, ohne Zwang), bleibt er aktuell. Dann p aktuell und 0x813 an p.
- **Hover**: Global `0x5d222c`. `hit_test_hover_4045d0`: bei Ereignisart 4 und Wechsel 0x817 an den alten, 0x816 an den neuen Knoten; dann Treffer mit 0x815 an den aktuellen, ohne Treffer bei Art 6 0x814.
- **Verteiler** `hit_test_dispatch_404700`: Ereignisart 1 bis 3 an `hit_test_deliver_815_404470`, 4 bis 8 an `hit_test_hover_4045d0`, sonst nichts.
- **Ereignisarten** entstehen in `timed_state_init_47a000` aus den Maustasten-Feldern "neu gedrückt" (`+0x280`) und "losgelassen" (`+0x284`) des Geräts (Arten 4, 6, 5, 8, 7) und in `timed_state_3_begin_47a120` (Art 3). Welche Art welche Taste ist: offen (Arbeitspaket 2 klärt das am Disassembly).
- **Zerstören** `node_destroy_404b50`: aktuellen Knoten erst mit Zwang loslassen (`0x814` mit Flag 1), Hover vergessen, Kinder rekursiv, Daten-Referenz herunterzählen.
- **Alle Knöpfe einer Gruppe** an- oder ausschalten: `input_dispatch_82f_all_4055b0` (0x82f bzw. 0x830), `obj_set_flag4_list_4056a0` (Bit 2).

### 3.4 Knopf `GUI_PUSHBUTTON` (Klasse 0xc3)

Belegt aus `entry_c3_message_405c90` (naked asm) und `child_nodes_create_405230`:

- Anlage: je PB-Zeile ein Knoten, dann dreimal 0x844 mit `(box, zustand)`: Box 100 mit 4, Box 101 mit 2, Box 102 mit 1. Der Knopf kopiert die Box (0x34 Byte) nach `+0x2c` (Zustand 4), `+0x60` (2) bzw. `+0x94` (1). Welcher Zustand normal, Zeiger darüber und gedrückt ist: **vermutet** 100 = normal, 101 = Zeiger darüber, 102 = gedrückt (Reihenfolge der Boxen, Zahl 101 in den zehn Zwei-Zustands-Knöpfen), zu prüfen per Screenshot.
- Unsichtbarer Knopf (`" "`): alle drei Boxen 0, der Knopf ist nur Trefferfläche (Optionszeilen, Spielstandzeilen); der Bildschirm zeichnet den Text selbst.
- Nachrichten, die der Knopf auswertet: 1, 2, 8, 0x813, 0x814..0x817, 0x822, 0x823 und weitere (Sprungtabellen). Nachrichten, die er sendet: 0x818, 0x819, 0x81a, 0x81f, 0x820, 0x821, 0x822, 0x823, 0x82b, 0x82d, 0x82e, 0x82f, 0x843, 0x846.
- **Weg des Klicks**: Die Knopfinstanz wird in `child_node_create_404a30` mit `table_instance_new_5379f0(0xc3, eltern = p3, ...)` angelegt; `child_nodes_create_405230` gibt als p3 den Besitzer aus `names_lists_create_403610` weiter, also den Bildschirm. `table_instance_new_5379f0` legt den Eltern-Empfänger in Instanz `+0x14` ab. Der Knopf schickt 0x823 an genau diesen Empfänger (Knoten `+0xc` -> Instanz -> `+0x14`), also an den Bildschirm (belegt). Die Werte a, b der Rahmenliste landen dagegen in `+0x14`/`+0x18` des GUI-**Knotens** (`list_set_obj_14_4057a0`), einer anderen Struktur.
- **Klickverzögerung**: Beim Auslösen setzt er `+0x10 = time_now() + verzögerung (+0xc)` und legt einen Zeitgeber an (`timer_add_537610`). Bei Nachricht 8 mit `time_now() >= +0x10`: Zeitgeber löschen, 0x823 an den Bildschirm, danach 0x81a (Zeiger noch über dem Knopf, `hit_test_node_404540`) bzw. 0x818. `time_now` liefert `0x5bc82c`, die Kopie des Frame-Zählers, die `frame_stats_update` jede Sekunde auf 0 setzt (`docs/frame.md`). Die Verzögerung zählt also in Frames und ist im Original nicht monoton (über einen Sekundenwechsel hinweg kann sie früher oder später auslösen). Der Neubau zählt in Logikschritten der Engine. Die Verzögerung setzt eine Nachricht mit Wert + 1 (Code bei `0x40654a`); welche und mit welchem Wert: offen.
- Der Bildschirm erfährt den Klick als 0x823 mit dem Knopfknoten, die Kennung steht in dessen `+0x10` (`docs/eingabe.md`: Trainingsauswahl wertet 0x823 auf `0x92..0x96` aus).

### 3.5 Eingabefeld `GUI_EDITBOX` (Klasse 0xc4)

Belegt aus `text_field_keys_406ac0` (aus `entry_c4_message_407060`):

- Liest die Tastatur als Scancode-Zustand (Gerät Maske 2).
- Gehaltene Taste wiederholt nach 0.03 s (`0x55c328`, Zeitstempel `+0x10`, Taste `+0x320`).
- Enter (Scancode 0x1c, 0x9c) sendet 0x8ab, Esc (1) 0x8a5 bzw. 0x8ac.
- Pfeile, Pos1, Ende, Rücktaste (0x0e), Entf bewegen Cursor `+0x324` und Anker `+0x328` im Text `+0x14`, Länge höchstens `+0x32c`; Shift hält den Anker (Auswahl).
- Sonstige Tasten über die Zeichentabelle der Sprache (`char_table_lookup_407010`), nicht mit Strg.
- Verwendet für Namen beim neuen Zug und beim Speichern (vermutet aus den Bildschirmen `0x24`, `0x25`).

**Abweichung im Neubau**: Text kommt aus `EventType::Text` der Plattform (Unicode, Tastaturlayout des Systems), nicht aus Scancode-Tabellen. Erlaubt sind nur Zeichen, die die Schrift hat (Glyphe mit Breite > 0).

### 3.6 Ansichten, Ebenen und Zeichenreihenfolge

- Ebenentabelle `0x560990`, 10 Einträge à 20 Byte (`table_560990_entry` `0x403600`). Wort 4 (`+0x10`) ist der Sortierschlüssel, den die Bildschirme an `view_node_create_535ce0` geben (belegt). Werte: 1100, 1000, 900, 300, 300, 200, 100, 300, 200, 100. Die vier Floats davor (1.0; 2.0 oder 500.0 oder 525.0; zwei kleine Werte wie 0.001 und 0.009) sind vermutet Tiefen- oder Maßstabsangaben.
- `views_render` `0x5361e0` zeichnet je Ansicht die Rückrufe ohne Bit 31 im Schlüssel vor dem Szenenbaum, die übrigen danach (`docs/frame.md`). Bildschirme hängen ihre Zeichenfunktion mit `sorted_entry_add_38_535c60` ein.
- `swap_5b1eb0_resort_47a560(v)` setzt die Ebene des Mauszeigerknotens `g_5b1c30` um (Zeiger über einem Dialog).
- Bildschirmgröße im Front End: 640x480 fest (`game_init` `0x401e70` stellt den Renderer darauf, `docs/start-und-schleife.md`). Rahmen mit 640x480 (`Options`, `CampaignGame`, `StarshipTroopersBackground`, `NewPlatoon`) füllen den Schirm. Wo kleinere Rahmen liegen, legt der Code fest, nicht die B2D-Datei. Beispiel Hauptmenü: `entry_23_message_529c00` verschiebt die Knöpfe von `SelectOption` (453x91) um (640 - 453, 480 - 91) = (187, 389), also rechts unten bündig (belegt, Konstanten `0x55c960`/`0x55c964`). Das passt zu den Testklicks aus `docs/eingabe.md` (Optionen 554,445 trifft `GameOptions` 349,38 + 187,389; Training 380,445 trifft `Training` 181,38).
- Im Spiel nutzt `screen_nodes_create_479a40` die Anzeigegröße (`display +0x10/+0x14`) für den Mauszeigerknoten; ob das HUD an der echten Auflösung oder an 640x480 ausgerichtet ist: offen.

### 3.7 2D-Zeichnen und Schrift

Belegt aus `text_53.cpp`:

- Bild einer Box zeichnen: `quad_submit_53a900` (Box `+0x14/+0x18` Größe, `+0x20..+0x2c` UV, `+0x30` Textur), vier Eckpunkte, Farbe, Renderer `+0xec`. Varianten: beschnitten an einem Rechteck (`sprite_quad_clipped_in_rect_53b120`), zentriert, skaliert, gedreht (`quad_rotated_draw_53aa40`). Beschneiden rechnet UV anteilig mit.
- Text: `glyphs_draw_538550(ansicht, schrift, s, n, x, y, farbe, ...)` zeichnet je Zeichen die Glyphe (nur mit Textur `+0x10` und Fläche), x rückt um die Glyphenbreite vor. Globaler Clip `0x5bcb08..0x5bcb14` und Drehwinkel `0x5bcb18` gelten für alle Textaufrufe (Zustand, im Neubau als Parameter).
- Breite eines Strings: `string_sum_table_1c_5384b0` (Summe der Glyphenbreiten). Ausrichtung rechts bzw. mittig: `string_draw_minus_width_538730`, `string_draw_minus_scaled_width_5386e0`. Schatten: `string_draw_with_shadow_538780` (Optionsmenü: Schatten Größe 1.5, Farbe `0xffcfe1ff`, `options_sound_draw_52bf70`). Mehrzeilig und Umbruch: `text_lines_draw_538950`, `text_lines_draw_spaced_5388d0`, `text_draw_until_width_538c40`, `text_lines_draw_limited_538cd0`, `text_first_word_5389b0`. Die genaue Umbruchregel (Leerzeichen, Zeilenhöhe = größte Glyphenhöhe?) klärt Arbeitspaket 4 am Code.
- Texte kommen aus der Lokalisierung, je Bildschirm über Zeilennummern (`locale_get_string_offset` mit fester Basis, z.B. Optionen 0x1ed bis 0x1ef, `level_select_screen_draw_52a000` 0x1d5/0x1d6 und "Ver %s").

### 3.8 Tooltips, Mauszeiger, sprechender Kopf

- Tooltip-Rahmen: drei Boxen des Rahmens `ToolTipBox` (12x13) aus `common/common.b2d` nach `+0x1e0`, `+0x214`, `+0x248` (`tooltip_boxes_load_47a2a0`); gezeichnet mit Text und Deckkraft `+0x27c` (`text_box_draw_47a330`). Ein Tooltip erscheint beim Verweilen über einem Knopf (geprüft in `docs/eingabe.md`: "Hover und Tooltip am Schraubenschlüssel"); Verzögerung und Ein-/Ausblendzeit: offen.
- Mauszeiger: Bild und Animation aus Abschnitt 2.5; Zeichnen in `sorted_entry_draw_479b20` mit animierter Kachel (Zeit `0x5b1eb4`). Welcher Zeiger wann: Spiel setzt ihn über Nachrichten an `g_5b1c28` (0x14 bis 0x17, `input_dispatch_14_479fe0`, `send_15_479fc0`, `input_dispatch_16_47a150`, `input_dispatch_17_47a170`); Bedeutung der vier Nachrichten offen.
- Sprechender Kopf: `common/talkinghead.b2d` Rahmen `TalkingHeadPanel` 264x78, HUD-Rahmen `talkhead`; Ablauf offen (Nachbar Ton: Dialogsprache).

### 3.9 Ingame-Dialoge und HUD

- Pause und Game Over (Klasse `0x04`, `Game.b2d`): Rahmen `Pause` 171x167 mit Knöpfen `PauseResume`, `PauseRestart`, `PauseExit` und sechs Lautstärkepfeilen, `GameOver` 364x146 mit `GameOverRestart`, `GameOverRetry`, `GameOverExit`, Kameraleiste `CameraBar`. Beim Verlassen speichert die Missionssteuerung Zug und Abschüsse (`[MISSCONT]`-Logzeilen). Pausieren hält die Objektphasen an (`0x5b18a8`, `docs/frame.md`; ob die Pause genau dieses Global setzt: vermutet).
- HUD (Klasse `0xc5`, `hud.b2d`): 22 Rahmen (`StrikeTeam` 321x138, `Command` 89x332, `UnitInfo`, `InfoBar`, Gesundheits- und Munitionsbalken, `commands_std`, `commands_unique`, `formation`, `agression_icon`, `compass`, `psi_bar`, `GreyOutFrame` ...), 21 Platzknöpfe, 3 Gruppen, 17 Befehle, Waffe/Technik, 4 Aggressionsstufen, 8 Formationen. `panel_build_4ad2a0` baut 21 Objekte mit je drei Strukturkopien, `command_buttons_update_4a98f0` schaltet Befehlsknöpfe nach Auswahl und laufendem Befehl (Tabellen `0x4aafb4`, `0x4ab070`, `0x4aaff8`), `greyout.ppm` graut gesperrte Knöpfe aus.
- Taktikkarten (`0xc6` klein, `0xc7` groß): Hintergrund aus `Interface/FrontEndTacMaps.b2d`, Rahmen `tacmap_<einsatz>` (mit zweitem Teil `_b`), Zeiger, Radar, Knöpfe für Größe und Sichtbarkeit.
- Einheitensymbole (`0xd6`, `uniticon.b2d`): Rang (`unit_icons`, 17 Boxen), Gesundheit 23x3, Treibstoff, Leutnantrahmen, Bug-Symbol.
- Fehlersuche-Anzeigen (`debug_overlay_draw_403e30`, `snooper_hud_draw_41eed0`, `panel_draw_46a9c0`) sind Entwicklerwerkzeuge und gehören nicht in den Neubau.

### 3.10 Zeitverhalten (Zusammenfassung)

| Was | Wert | Status |
|---|---|---|
| Takt | Original: kein fester Takt, `game_frame` läuft bei jedem leeren Durchlauf der Nachrichtenschleife, Spieltempo hängt an der Frame-Dauer (`set_time_scale` `0x536630`, Startwert 1/30 in `engine_init`). Neubau: feste 30 Hz (Entscheidung `docs/engine.md`) | belegt (`docs/frame.md`, `docs/start-und-schleife.md`) |
| Klickverzögerung des Knopfes | in Frames, Zähler wird jede Sekunde zurückgesetzt, Wert offen | belegt Einheit, Wert offen |
| Tastenwiederholung Eingabefeld | 0.03 s | belegt (`0x55c328`) |
| Blende | Argumente 1.0 und 0.4 (auch 0.7); Blende liest `frame_seconds_get` | belegt Werte, vermutet Sekunden |
| Mauszeiger-Animation | 0.1 bzw. 0.05 je Bild | vermutet |
| Nach Laden | Frame-Statistik 100-mal aufwärmen | belegt |

## 4. Vorschlag für die saubere Umsetzung

### 4.1 Grundsätze

- Kein Nachrichtensystem mit Nummern. Bildschirme und Widgets sind C++-Klassen mit virtuellen Methoden; Ereignisse sind ein `enum class`. Die Originalnummern stehen nur als Kommentar am Enum-Wert.
- Logische Koordinaten 640x480 für das Front End; die Grafik skaliert und setzt Ränder (wie `docs/renderer.md`, "Menü ohne Strecken"). Das HUD bekommt eine Ankerangabe je Rahmen (links, rechts, oben, unten), damit es bei echter Auflösung an den Rändern bleibt (offene Frage 2).
- Kein OpenGL in `engine/ui/`. Gezeichnet wird über eine schmale Schnittstelle der Grafik-2D-Schicht (Viereck mit Textur, UV, Farbe, Clip, Drehung). Damit ist die Oberfläche ohne Fenster testbar (Aufzeichnung der Zeichenaufrufe).
- Plattform nur über `engine/platform/platform.h` (Ereignisse `MouseMove`, `MouseDown`, `MouseUp`, `KeyDown`, `Text`). Maus in Fensterpixeln wird von der Grafikschicht in logische Koordinaten umgerechnet.
- Dateien nur über `engine/core/files.h`, Textzerlegung über `engine/core/text.h`.
- Feste Taktung 30 Hz: `tick()` je Logikschritt, `draw()` je Bild. Zeiten in Sekunden als `double` aus dem Takt, nicht aus der Uhr.

### 4.2 Module und Header

| Header | Inhalt |
|---|---|
| `engine/ui/profile_ini.h` | Leser mit der Semantik von `GetPrivateProfileString` (Abschnitte, Schlüssel ohne Groß-/Kleinschreibung, erstes Vorkommen, Anführungszeichen-Regel), auf `core/text.h` |
| `engine/ui/b2d.h` | B2D-Datenmodell und Parser, Rahmensuche, Boxsuche |
| `engine/ui/font.h` | Glyphentabelle aus einem B2D-Rahmen, Breite, Umbruch, Zeichnen über `Canvas` |
| `engine/ui/canvas.h` | Schnittstelle zur Grafik 2D (abstrakt), plus `RecordingCanvas` für Tests |
| `engine/ui/widget.h` | `Widget`, Baum, Treffertest, Hover und Fokus (`UiRoot`), `UiEvent` |
| `engine/ui/button.h`, `engine/ui/editbox.h` | Knopf mit Zustandsbildern und Klickverzögerung, Eingabefeld |
| `engine/ui/layout.h` | Bindung Rahmen zu Widgets: Bilder, Knöpfe aus `PB`, Namenstabellen zu Kennungen |
| `engine/ui/screen.h` | `Screen`, `ScreenManager` (Stapel/Baum, Ergebnis an den Eltern, Blende, Ladebildschirm) |
| `engine/ui/cursor.h` | Mauszeiger-Tabelle und Animation, Tooltips |
| `engine/ui/frontend/*.h` | Bildschirme des Front Ends (Hauptmenü, Training, Optionen, Laden/Speichern, neuer Zug, Kampagnenseiten, Ladebildschirm, Video) |
| `engine/ui/ingame/*.h` | Pause, Game Over, HUD, Taktikkarten, Einheitensymbole |

### 4.3 Kernschnittstellen (Skizze, keine Implementierung)

```cpp
// engine/ui/b2d.h
namespace restta::ui {

struct B2dTexture {
    int uid = -1;             // UId (Verweisziel der Boxen), nicht der Abschnittsindex
    std::string path;         // aufgelöst relativ zum Ordner der B2D-Datei, normalisiert (core/files.h)
};

struct B2dBox {               // Zeile B<n>
    std::string name;
    int texture_uid = -1;     // -1: ohne Bild
    int id = 0;               // 100/101/102 bei Knopfrahmen, Zeichencode bei Schriften
    int x = 0, y = 0, w = 0, h = 0;   // linke obere Ecke im Rahmen, Pixel
    int tex_px = 0, tex_py = 0;       // Werkzeugangabe, vom Original nicht genutzt
    float u = 0, v = 0, du = 0, dv = 0;
};

struct B2dButton {            // Zeile PB<n>
    std::string control;      // Steuername, z.B. "GameOptions"
    std::string sprite_frame; // Rahmen mit den Zustandsbildern, " " = unsichtbar
    int flags = 0;            // in allen Dateien 0
    int x = 0, y = 0, w = 0, h = 0;
};

struct B2dFrame {
    std::string name;
    int width = 0, height = 0;
    std::vector<B2dBox> boxes;      // Dateireihenfolge
    std::vector<B2dButton> buttons;
    const B2dBox* box_by_id(int id) const;   // erstes Vorkommen
};

class B2dFile {
public:
    // Liest Text (Latin-1). base_dir: Spielpfad des Ordners der Datei, für die Texturpfade.
    static std::optional<B2dFile> parse(std::string_view text, std::string_view base_dir, std::string* error);
    static std::optional<B2dFile> load(const std::string& game_path);   // über core/files.h
    const B2dFrame* frame(std::string_view name) const;                 // ohne Groß-/Kleinschreibung
    const B2dTexture* texture(int uid) const;
    const std::vector<B2dFrame>& frames() const;
    const std::vector<B2dTexture>& textures() const;
};

}  // namespace restta::ui
```

```cpp
// engine/ui/canvas.h: was die Oberfläche von der Grafik 2D braucht
namespace restta::ui {

struct RectF { float x0, y0, x1, y1; };
using TextureId = uint32_t;   // 0 = keine Textur

class Canvas {
public:
    virtual ~Canvas() = default;
    virtual TextureId texture(const std::string& game_path) = 0;    // lädt .ppm einmal, Cache in gfx2d
    virtual void quad(TextureId tex, RectF dst, RectF uv, uint32_t argb) = 0;
    virtual void quad_rotated(TextureId tex, RectF dst, RectF uv, uint32_t argb, float angle, float px, float py) = 0;
    virtual void push_clip(RectF r) = 0;
    virtual void pop_clip() = 0;
    virtual void set_layer(int sort_key) = 0;   // Ebenen wie Tabelle 0x560990 (größer = weiter hinten, vermutet)
};

}  // namespace restta::ui
```

```cpp
// engine/ui/font.h
namespace restta::ui {

class Font {
public:
    // Aus einem Schriftrahmen: Box-Kennung = Zeichencode (0..255), Breite = Vorschub.
    static Font from_frame(const B2dFile& file, const B2dFrame& frame);
    int max_height() const;
    int advance(uint8_t c) const;             // 0 für fehlende Zeichen
    bool has_glyph(uint8_t c) const;
    int width(std::string_view s) const;      // Summe der Vorschübe
    // Umbruch an Leerzeichen auf max_width; Regel nach Arbeitspaket 4 (text_draw_until_width_538c40).
    std::vector<std::string_view> wrap(std::string_view s, int max_width) const;
    enum class Align { Left, Center, Right };
    void draw(Canvas& c, std::string_view s, float x, float y, uint32_t argb, Align a = Align::Left,
              float scale = 1.0f) const;
    void draw_shadow(Canvas& c, std::string_view s, float x, float y, uint32_t argb, uint32_t shadow, float offset) const;
};

enum class FontId { FrontEnd, TextBlocks, BigItalic, Verdana20 };   // Reihenfolge wie font_get_402d70
class FontSet {
public:
    bool load(std::string_view language_ext);   // Fonts/Fonts_<ext>.b2d, Ersatz siehe offene Fragen
    const Font& get(FontId id) const;
};

}  // namespace restta::ui
```

```cpp
// engine/ui/widget.h
namespace restta::ui {

enum class UiEvent {
    HoverEnter,     // Original 0x816
    HoverLeave,     // 0x817
    FocusGained,    // 0x813
    FocusLost,      // 0x814 (Ablehnung möglich, siehe Widget::release_focus)
    Pressed,        // 0x815
    Click,          // 0x823, nach der Klickverzögerung
    Hover,          // 0x821, Zeiger über einem Knopf (Auswahl in Listen)
    Submit, Cancel, // Eingabefeld: 0x8ab, 0x8a5/0x8ac
};

struct PointerEvent { float x, y; uint8_t buttons_down, buttons_pressed, buttons_released; };

class Widget {
public:
    virtual ~Widget() = default;
    int id = -1;                      // Kennung aus der Namenstabelle (+ Versatz)
    RectF rect{};                     // relativ zum Eltern, logische Pixel
    bool enabled = true;              // Original Bit 0 (gesperrt) invertiert
    bool visible = true;              // Original Bit 2 (aktiv)
    Widget* parent = nullptr;
    std::vector<std::unique_ptr<Widget>> children;   // hinten = oben

    virtual bool hit(float lx, float ly) const;      // Standard: Rechteck
    virtual void on_event(UiEvent, Widget* source) {}
    virtual bool release_focus(bool forced) { return true; }   // false = Fokus behalten (nur ohne Zwang)
    virtual void tick(double dt) {}
    virtual void draw(Canvas&, float ox, float oy) const {}
};

class UiRoot {   // ein Baum je Bildschirm oder Ebene
public:
    Widget* hit_test(float x, float y);              // von hinten, rekursiv, gesperrte/unsichtbare überspringen
    void pointer(const PointerEvent& e);             // Hover, Fokus, Pressed, Click wie Abschnitt 3.3
    void key(platform::Key k, bool down);
    void text(uint32_t codepoint);
    void tick(double dt);
    void draw(Canvas& c) const;
    Widget* focus() const;
    Widget* hover() const;
    std::function<void(Widget&, UiEvent)> on_widget_event;   // an den Bildschirm
};

}  // namespace restta::ui
```

```cpp
// engine/ui/screen.h
namespace restta::ui {

enum class ScreenKind { FrontEnd, MainMenu, NewPlatoon, LoadSave, MissionLoad, Campaign, Training, Video,
                        Options, Loading, Pause, GameOver /* ... */ };

class Screen {
public:
    virtual ~Screen() = default;
    virtual ScreenKind kind() const = 0;
    virtual void on_enter() {}                                  // Original Nachricht 1
    virtual void on_leave() {}                                  // Nachricht 2
    virtual void on_child_closed(ScreenKind child, int result) {}   // Nachricht 5
    virtual void on_widget(Widget& w, UiEvent e) {}
    virtual void tick(double dt) {}
    virtual void draw(Canvas& c) const {}
protected:
    void close(int result);            // Ausblende, danach Ergebnis an den Eltern (0x1014, 0x1016, 2, 5)
    Screen& open(std::unique_ptr<Screen> child);
    UiRoot ui;
};

class ScreenManager {
public:
    void set_root(std::unique_ptr<Screen> s);
    void tick(double dt);              // Blende, Schließen erst nach dem Tick (Warteschlange wie 0x5381f0)
    void draw(Canvas& c) const;
    void dispatch(const platform::Event& e);   // nur an den obersten Bildschirm
    struct Fade { double duration = 0.4; float target = 1.0f; };   // Werte belegt, Bedeutung vermutet
};

}  // namespace restta::ui
```

```cpp
// engine/ui/layout.h
namespace restta::ui {

struct NameId { const char* name; int id; };   // Tabellen wie 0x58bb28, als eigene Daten

// Baut aus einem Rahmen Bildwidgets (Boxen mit Textur) und Knöpfe (PB-Zeilen) unter parent, Ursprung origin.
// Knopf-Kennung = Tabelle[PB.control] + id_offset; unbekannte Steuernamen ergeben id -1 (wie name_table_lookup_4051e0).
void build_frame(Widget& parent, const B2dFile& file, const B2dFrame& frame, float origin_x, float origin_y,
                 std::span<const NameId> names, int id_offset, Canvas& canvas);

}  // namespace restta::ui
```

### 4.4 Datenfluss

```
Plattform-Ereignis -> ScreenManager::dispatch -> oberster Screen -> UiRoot::pointer/key/text
   -> Widget::on_event -> UiRoot::on_widget_event -> Screen::on_widget -> Spielzustand / open / close
Takt 30 Hz -> ScreenManager::tick -> Screen::tick -> UiRoot::tick (Klickverzögerung, Tastenwiederholung, Animation)
Bild -> ScreenManager::draw -> Screen::draw (Hintergrund, Texte) + UiRoot::draw -> Canvas -> Grafik 2D -> OpenGL 2.1
Laden -> B2dFile::load (core/files.h) -> Canvas::texture (Grafik 2D lädt .ppm)
```

Abhängigkeiten: `engine/ui` hängt von `core` (Dateien, Text, Log), `platform` (Ereignistypen), Grafik-2D-Schnittstelle (über `Canvas`), Lokalisierung (Textabfrage per Zeile) ab. Front-End- und Ingame-Bildschirme hängen zusätzlich von Spielstand, Kampagne, Optionen, Ton und Video ab; diese Abhängigkeiten nur in `engine/ui/frontend` und `engine/ui/ingame`, nicht im Kern.

XP und OpenGL 2.1: keine Anforderungen über `Canvas` hinaus; die Oberfläche braucht nur texturierte Vierecke mit Alpha, Scissor für Clips und eine Drehung (Matrix oder vorab gedrehte Ecken). Die B2D-Texturen sind quadratische Potenzen von 2 (16 bis 256, Abschnitt 2.3); Texturen anderer Größe (Videobilder, Profilbilder) sind Sache der Grafik-2D-Schicht.

## 5. Testideen

### 5.1 Ohne Spiel (Unit-Tests in `engine/tests/`)

- `profile_ini`: Abschnitte und Schlüssel ohne Groß-/Kleinschreibung, erstes Vorkommen gewinnt, `"abc"` wird `abc`, `"abc" 1 2` bleibt unverändert, Kommentarzeilen mit `;`, `\r\n`, Leerzeichen um `=`.
- B2D-Parser mit kleinen eingebetteten Beispielen (eigene Texte, keine Spieldaten): Aufzählung endet an der ersten Lücke, falsche Feldzahl beendet den Rahmen, Name mit Leerzeichen, UId ungleich Index, `" "` als Knopfrahmen.
- Treffertest und Ereignisfolge mit synthetischen Bäumen: oberstes Kind gewinnt, gesperrt und unsichtbar werden übersprungen, Hover-Wechsel erzeugt HoverLeave vor HoverEnter, Fokus-Ablehnung ohne Zwang, Zerstören eines fokussierten Widgets gibt den Fokus mit Zwang ab.
- Knopf: Click erst nach N Ticks, Zustandsbild je Zustand (über `RecordingCanvas`).
- Eingabefeld: Cursor, Anker, Shift-Auswahl, Rücktaste, Entf, Längengrenze, Wiederholung nach 0.03 s, Submit und Cancel.
- Schrift: Breite = Summe der Vorschübe, Umbruch, Ausrichtung (mit eingebettetem Testrahmen).
- Bildschirmverwaltung: `close(r)` liefert nach der Blende genau einmal `on_child_closed(kind, r)` an den Eltern; Schließen während eines Ticks wird erst danach ausgeführt.
- Namenstabellen: `GameOptions` = 3, `TR_1` = 0x93, `OP_32COLUP` = 0xb9 (Abschreibfehler fangen).

### 5.2 Mit den Dateien der Installation (`RESTTA_DATA`, sonst übersprungen)

- Alle 14 B2D-Dateien parsen; Summen T/F/B/PB = 341/233/2856/285; je Datei wie Tabelle 2.1.
- Jede Textur-`F` lässt sich über `core/files.h` öffnen (geprüft per Skript: 0 fehlend), jede Box mit Textur verweist auf eine vorhandene UId.
- Für alle Boxen mit Textur und u > 0 gilt `tex_px / Texturbreite == u` auf 0,0005 (2008 von 2008), Texturbreite aus dem `.ppm`-Kopf.
- Jeder sichtbare PB-Knopf verweist auf einen Rahmen derselben Datei mit Box 100 und 101; 23 unsichtbare Knöpfe mit `" "`.
- `Fonts_eng.b2d`: vier Rahmen vorhanden, Glyphe für `A` mit Breite > 0, größte Höhe je Schrift.
- Bindungstabellen: jeder Rahmenname aus `0x58b948` (40), `0x58cec0` (4), `0x56bd58` (22), `0x584bf8` (3), `0x586e68` (4), `0x587010` (5), `0x56b4e0` (6) ist in der jeweiligen B2D-Datei vorhanden (per Skript geprüft, 0 fehlend; ohne Groß-/Kleinschreibung).
- Cursor-Tabelle: alle 31 Pfade vorhanden.

### 5.3 Nur im Spiel und Vergleich mit dem Original

- Gegenüberstellung per Screenshot bei gleichen Klicks: Original über den Haupt-Checkout (`tools/run.ps1` mit `STTA_RE_CLICK`, `docs/eingabe.md`; dort laufen lassen ist Sache des Integrators, nicht der Bau-Agents), Neubau mit einer eigenen Klickfolge-Option (`--click x,y,frame`, wie `--frames`). Prüfpunkte: Hauptmenü (12 s), Optionsmenü nach Klick 554,445, Trainingsauswahl nach 380,445, Einsatzladen nach Haken `112,318`.
- Lage der Rahmen: Pixelvergleich der Knopfkanten im Hauptmenü (bestätigt `SelectOption` bei 187,389).
- Zustandsbilder 100/101/102: Screenshot bei Zeiger über einem Knopf und bei gedrückter Taste.
- Blende: Bildfolge im Abstand von 1/30 s nach einem Klick (Dauer der Ausblende zählen).
- Klickverzögerung: Frames zwischen Mausklick und Bildschirmwechsel zählen (Original per `STTA_RE_TRACE` im Nachbau, Neubau per Log).
- Tooltips: Verweildauer bis zum Erscheinen.

## 6. Arbeitspakete für parallele Bau-Agents

Jedes Paket baut gegen die Schnittstellen aus 4.3, schreibt Tests in `engine/tests/` und berührt keine Dateien anderer Pakete außer dem eigenen Header.

| Nr | Titel | Umfang | Größe | Abnahme |
|---|---|---|---|---|
| U1 | Profil-INI und B2D-Parser | `ui/profile_ini.h`, `ui/b2d.h` mit `.cpp`; Pfadauflösung über `core/files.h` | M | Unit-Tests 5.1 (INI, B2D) grün; mit `RESTTA_DATA` alle 14 Dateien, Summen 341/233/2856/285, UV-Prüfung 2008 von 2008, PB-Verweise wie 5.2 |
| U2 | Widget-Baum, Treffertest, Ereignisfolge | `ui/widget.h`; vorher am Disassembly klären, welche Ereignisart (1 bis 8, `timed_state_init_47a000`) welche Maustaste und Phase ist, Ergebnis in diese Datei nachtragen | M | Tests zu Treffer, Hover, Fokus, Zwangsabgabe; Beschreibung der Ereignisarten mit Adresse |
| U3 | Knopf und Eingabefeld | `ui/button.h`, `ui/editbox.h`; Klickverzögerung (Wert aus `entry_c3_message_405c90` ermitteln), Zustandsbilder, Text über `EventType::Text` | M | Tests 5.1 Knopf und Eingabefeld; Verzögerungswert mit Adresse belegt |
| U4 | Schrift | `ui/font.h`; Umbruchregel aus `text_draw_until_width_538c40`, `text_lines_draw_538950`, Zeilenabstand, Schatten | M | Tests Breite, Umbruch, Ausrichtung; mit `RESTTA_DATA` `FontSet::load("eng")` und `("ger")` |
| U5 | Canvas-Brücke | `ui/canvas.h`, `RecordingCanvas`, Adapter auf die Grafik-2D-Schicht (sobald es sie gibt) | S | `RecordingCanvas` zeichnet Aufrufe auf; Adapter zeigt einen Rahmen aus `interface.b2d` im Fenster |
| U6 | Bildschirmverwaltung, Blende, Ladebildschirm | `ui/screen.h`, `ui/layout.h`, Ladebildschirm mit `load_1`/`load_bar` | M | Tests 5.1 Bildschirmverwaltung; Ladebildschirm mit Balken im Fenster |
| U7 | Front End bis zur Trainingsauswahl (Meilenstein 3) | Hintergrund, Hauptmenü (`0x23`, `SelectOption`, `ContinueGame` nur mit gültigem `inplay.plt`), Trainingsauswahl `TrainingSelect`/`TrainingSelectIcons`, Übergang zum Einsatzladen (Rückgabe an den Spielkern); Lage der übrigen Rahmen aus `0x52abf0`, `0x529c00`, `0x52a450` ermitteln | L | Klick 554,445 (logisch) trifft `GameOptions`, 380,445 `Training`; Trainingsauswahl mit vier Einträgen und Abbrechen; Screenshot neben dem Original |
| U8 | Optionen | Bildschirm `0x36`: Video (Modusliste aus der Plattform, Farbtiefe, Texturtiefe), Ton (drei Lautstärken), OK/Abbrechen, Schreiben in den Optionsblock | L | Werte ändern, OK, Neustart zeigt dieselben Werte; Gegenprobe der Beschriftungen mit dem Original |
| U9 | Mauszeiger und Tooltips | `ui/cursor.h`: Tabelle 2.5 als eigene Daten, Animation, Tooltip-Rahmen aus `common.b2d`, Verzögerung aus dem Code ermitteln | S | alle 31 Zeiger ladbar; Tooltip am Optionssymbol erscheint |
| U10 | Laden/Speichern, neuer Zug | Bildschirme `0x25`, `0x24` mit Eingabefeld, Weiterspielen aus dem Hauptmenü; braucht Spielstand-Schnittstelle | L | Spielstand anlegen, speichern, laden; Liste wie im Original |
| U11 | Kampagnenseiten | `0x28` und `0x29`..`0x2e`: Zuordnung klären, Briefing, Einheit, Ausrüstung, Strike Team, Platoon Setup, Karte, Xenograph, Debriefing | XL | jede Seite erreichbar und bedienbar; Zuordnung Klasse zu Seite mit Adressen in dieser Datei |
| U12 | Pause und Game Over | Rahmen aus `game.b2d`, Knöpfe `0x584c20`, Lautstärkepfeile, Pausenzustand an den Spielkern | M | Esc oder Pausenknopf hält das Spiel an, Fortsetzen, Neustart, Beenden |
| U13 | HUD | `hud.b2d`: Strike-Team-Leiste, Befehle, Info, Formation, Aggression; braucht Auswahl- und Befehlsschnittstelle des Spiels | XL | Trainingseinsatz: Trooper wählbar, Befehle sichtbar und ausgegraut wie im Original |
| U14 | Taktikkarten und Einheitensymbole | `0xc6`, `0xc7`, `0xd6` | L | Karte des Trainingseinsatzes klein und groß, Symbole über Einheiten |

Reihenfolge: U1, U2, U4, U5 sofort parallel; U3, U6, U9 nach U2; U7 nach U3 und U6 (Meilenstein 3); U8, U10, U11, U12 danach; U13, U14 mit Meilenstein 6.

## 7. Offene Fragen

1. Es gibt nur `Fonts_eng.b2d` und `Fonts_ger.b2d`, aber Locale-Dateien für `fre` und `spa`. Was tut das Original bei `fre`/`spa` (vermutlich `bt_fatal` beim fehlenden Rahmen über `font_frames_copy_5383e0`)? Vorschlag für den Neubau: Rückfall auf `eng`, im Log melden.
2. HUD-Verankerung: richtet das Original das HUD an der echten Auflösung aus (`screen_nodes_create_479a40` nutzt die Anzeigegröße) oder an 640x480 mit Rand?
3. Bedeutung der Werte a, b in der Rahmenliste `0x58b948` (`StrikeTeam` 0/3, `UnitEquipTechInventory` 5/8), geschrieben nach `+0x14`/`+0x18` jedes GUI-Knotens des Rahmens (nicht der Knopfinstanz).
4. Zustandsbilder 100/101/102: welche Box ist normal, Zeiger darüber, gedrückt (vermutet 100/101/102 in dieser Reihenfolge)?
5. Ereignisarten 1 bis 8 des Treffertests (`timed_state_init_47a000`, `hit_test_dispatch_404700`): welche Taste, Drücken oder Loslassen, Doppelklick?
6. Klickverzögerung des Knopfes: Wert und setzende Nachricht (Code bei `0x40654a`).
7. Blende: sind 0.4 und 0.7 Sekunden? Verlauf linear? Wie stark senkt sie die Effektlautstärke?
8. Zuordnung der Klassen `0x24`, `0x25`, `0x29`..`0x2e`, `0x33`, `0x34`, `0x21` zu den sichtbaren Bildschirmen; Bedeutung von `0x5d2230` (schaltet `NewGame` im Hauptmenü).
9. Lage der Rahmen auf dem Schirm: im Code der Bildschirme, nicht in den B2D-Dateien. Gibt es eine Tabelle (ähnlich `0x58b948`) oder stehen die Koordinaten verstreut im Code?
10. Bedeutung der vier Floats der Ebenentabelle `0x560990` und Richtung des Sortierschlüssels (größer = hinten?).
11. Nachrichten 0x14 bis 0x17 an den Zeigerverwalter `g_5b1c28`: Zeigerart setzen, Tooltip setzen, sperren?
12. `fonts/font.b2d` und `fonts/fonts.b2d`: kein Dateiname in der Exe; unbenutzt oder über einen nicht gefundenen Weg geladen?
13. Sprechender Kopf (`talkinghead.b2d`, HUD-Rahmen `talkhead`): Ablauf und Kopplung an die Dialogsprache.
14. Gibt es Tastenkürzel im Front End (Esc schließt Dialoge)? Nicht untersucht; im Spiel gibt es `(F9)`-Angaben in der Nähe der HUD-Tabelle `0x56be60`.
