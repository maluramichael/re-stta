# Subsystem Oberfläche: Frames, Menüs, Bildschirme, Knöpfe, Dialoge, HUD (Spezifikation für den Neubau): Zweck und Formate (1, 2)

Teil von [docs/engine/oberflaeche.md](../oberflaeche.md).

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

Nicht übernommen wird `interface/textures/tcache/*.txf` und die übrigen `tcache`-Ordner: Das Spiel legt sie selbst an (`docs/archiv/installer-hook-nachbau.md`: nach Deinstallation bleiben nur `btlog.log` und `tcache\*.txf` zurück). Die Engine liest nur die `.ppm`.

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
