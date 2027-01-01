# Subsystem Oberfläche: Frames, Menüs, Bildschirme, Knöpfe, Dialoge, HUD (Spezifikation für den Neubau): Verhalten des Originals (3)

Teil von [docs/engine/oberflaeche.md](../oberflaeche.md).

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
| `0x34` | `pause_menu_message_52b9f0` | 0x2c | Pausenmenü des Einsatzes (3.9): setzt `0x5b18a8`, sperrt Empfänger, liest und speichert die Lautstärken | belegt |
| `0x35` | `mission_result_message_530d80` | | Ergebnisbild eines verlorenen Einsatzes mit Retry (3.9) | belegt |
| `0x36` | `entry_36_message_5270d0` | 0x158 | Optionen | belegt (`options_video_menu_init_527f60`, `options_apply_reinit_5286b0`) |
| `0x3a` | `fadeblank_message_403b00` | 0x34 | Blende (`sprites/effects/fadeblank.ppm`), Nachrichten 0x1013 bis 0x1018 | belegt |
| `0x3b` | `entry_3b_message_52c400` | 0x234 | Ladebildschirm mit Balken | belegt (Rahmenliste `0x58cec0`) |
| `0xc3` | `entry_c3_message_405c90` | 0xe0 | `GUI_PUSHBUTTON` (`0x56097c`) | belegt |
| `0xc4` | `entry_c4_message_407060` | 0x344 | `GUI_EDITBOX` (`0x560970`) | belegt |
| `0xc5` | `fn_4a73d0` | 0x307c | HUD (Strike-Team-Leiste, Befehle, Info) | belegt (`hud/hud.b2d`) |
| `0xc6`, `0xc7` | `entry_c6_message_4f7c90`, `entry_c7_message_4f5a10` | 0x14d0, 0x14f0 | kleine und große Taktikkarte | belegt |
| `0xd6` | `entry_d6_message_4966e0` | 0x90 | Symbole über Einheiten (Rang, Panzerung oder Gesundheit, Munition, Energie; 3.9) | belegt (`hud/uniticon.b2d`) |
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

Die Zahlenwerte der Blende (1.0 und 0.4, bei `0x34` auch 0.7 = `0x3f333333`) sind belegt, ihre Bedeutung (Zieldeckkraft, Dauer in Sekunden) ist **vermutet**: `input_dispatch_1014_4041a0(a, b, c, d, e)` baut `{d, a, b, c}` und gibt `e` als zweites Argument mit (Code in `text_40.cpp`). Für `0x34` ist 0.7 die Zielhelligkeit (am Original gemessen: 0,702). Während der Blende regelt `fadeblank_message_403b00` die Effektlautstärke (`sound_set_sfx_master_volume_4f5720`, belegt), Verlauf offen.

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

### 3.8a Xenograph und Tooltips der Kampagne

- **Xenograph** (Seite `0x29`, `fn_51cc70` `0x51cc70`, Zeichner `crossfade_texts_draw_51dc70` `0x51dc70`): Liste sind die Bugs unter `[bugs]` der `interface.txt` in Typreihenfolge, beim Öffnen der erste. `XenographBugUp` (`0x0d`, `0x52b550`) und `XenographBugDown` (`0x0e`, `0x52b520`) blättern ohne Umlauf, gezählt ab dem gezeigten Bug. Der alte blendet in 1/3 s aus (`+0xb38` = -3.0, `+0xb34` von 1 auf 0), der neue ein. Bild: das Bild mit dem Typnamen im Rahmen `BugIcon` an Bild 1; Name (Locale-Zeile des Typs bis `:`, rot) an Bild 2, Beschreibung in Bild 3, Titel Locale `0x435` über Bild 1000. Für `XenographTextUp/Down` gibt es im Rahmen keine Knöpfe.
- **Keine weitere Einheitendatenbank**: Rahmenliste und Handler haben nur `Xenograph`/`BugIcon` und das Soldatenblatt `UnitDescription`; eine Fan-FAQ von 2000 nennt als Nachschlagewerk ebenfalls nur den Xenograph.
- **Tooltips** (Nachricht `0x82e`): Die Knöpfe der Ausrüstung nennen den Gegenstand, den sie zeigen (Locale-Zeile des Typs, `campaign_equipment_message_522140`). Plätze von Strike Team (`0x520b60`) und Reserve (`0x5201d0`): leer Locale `0x405`, sonst "Rang Name", bei einer Hauptwaffe mit Locale `0x404` dahinter. Alle anderen Knöpfe: Locale `0xd8 + 1 + Kennung`.

### 3.9 Ingame-Dialoge und HUD

- Rahmen aus `Game.b2d` (Klasse `0x04` lädt sie): `Pause` 171x167, `GameOver` 364x146, Kameraleiste `CameraBar`; Tabelle der Rahmen `0x584bf8`, der Knopfnamen `0x584c20`. Beim Verlassen speichert die Missionssteuerung Zug und Abschüsse (`[MISSCONT]`-Logzeilen).
- **Pausenmenü (`0x34`)**: Esc (losgelassen) schickt der Missionssteuerung `0x925`, sie legt `0x34` an. Das Menü steht in der Bildschirmmitte, die Welt steht (`0x5b18a8`), das ganze Bild samt HUD blendet in 0,4 s auf 70 % (gemessen: 0,702). Knopf-Ids: 0 weiter (auch Esc), 1 Einsatz verlassen (`0x924(0)`, Hauptmenü), 2 neu starten (`0x924(4)`). Pfeile 3 bis 8: Effekte, Musik, Sprache je leiser und lauter, Schritt 0,1, am Ende der Skala grau; die B2D-Namen `...UP` und `...DOWN` sind dabei vertauscht. Beschriftung Locale 493, 495, 494, die Lautstärketitel stehen als Text in der Exe; Tooltips Locale 493 + Id.
- **Ergebnisbild (`0x35`)**: statt des Einsatzendes, wenn ein Ziel verfehlt (`0x924(2)`) oder der Leutnant tot ist (`0x924(3)`). Blende auf 70 % in 1,2 s, Musikstück 2, Titel Locale 465 bzw. 464, Text 468 (oder die Ergebniszeile des Skripts) bzw. 467, bei Rest-Retries 466 dahinter, Bild des Leutnants. Ids: 9 neu starten, 10 Retry (zwei je Einsatz, grau ohne Rest), 11 verlassen (Ergebnis 2 bzw. 3). Retry: Leutnant steht auf, Bugs der Typen aus `0x584bd8` im Umkreis 15 um jeden Soldaten verschwinden, das Skript bekommt `0x939` "Resurrect", keine Ausbaupunkte in der Nachbesprechung.
- Engine: `ui/ingame/mission_menu`, verdrahtet in `app/mission_systems`; F10 (internes Menü) liegt darüber und stellt den Pausenstand wieder her. Vermutet: volles Leben nach dem Retry, nur lebende Bugs verschwinden. Ohne Spieler (`--sweep`) endet der Einsatz sofort.
- HUD (Klasse `0xc5`, `hud.b2d`): 22 Rahmen (`StrikeTeam` 321x138, `Command` 89x332, `UnitInfo`, `InfoBar`, Gesundheits- und Munitionsbalken, `commands_std`, `commands_unique`, `formation`, `agression_icon`, `compass`, `psi_bar`, `GreyOutFrame` ...), 21 Platzknöpfe, 3 Gruppen, 17 Befehle, Waffe/Technik, 4 Aggressionsstufen, 8 Formationen. `panel_build_4ad2a0` baut 21 Objekte mit je drei Strukturkopien, `command_buttons_update_4a98f0` schaltet Befehlsknöpfe nach Auswahl und laufendem Befehl (Tabellen `0x4aafb4`, `0x4ab070`, `0x4aaff8`), `greyout.ppm` graut gesperrte Knöpfe aus.
- Kompass: `hud_draw_cb_4a90f0` `0x4a90f0` zeichnet ihn mit `draw_rotated_quad_4adbc0` `0x4adbc0` um die Mitte (W - Rahmenbreite · s, H - Höhe StrikeTeam - Höhe Kompass), s = 0.5 unter 1024 Pixel Breite. Der Winkel ist Kamera `+0x3c` (Nachricht `0x639` an die Verwaltung, weiter als `0x621` an die aktuelle Kamera), das `camera_update_47bfa0` `0x47bfa0` aus `+0x4c` kopiert: das Blickgieren (Orbit-Gieren + pi), im Uhrzeigersinn gedreht. Blick nach Norden: Pfeil oben, nach Osten: Pfeil links (`Hud::set_compass`).
- Taktikkarten (`0xc6` klein, `0xc7` groß): Hintergrund aus `Interface/FrontEndTacMaps.b2d`, Rahmen `tacmap_<einsatz>` (mit zweitem Teil `_b`), Zeiger, Radar, Knöpfe für Größe und Sichtbarkeit.
- Einheitensymbole (`0xd6`, `uniticon.b2d`): Rang (`unit_icons`, 17 Boxen), Balken 23x3, Energiepunkt, Leutnantrahmen; Regel im Abschnitt "Marken über lebenden Einheiten" unten.
- Fehlersuche-Anzeigen (`debug_overlay_draw_403e30`, `snooper_hud_draw_41eed0`, `panel_draw_46a9c0`) sind Entwicklerwerkzeuge und gehören nicht in den Neubau.

#### Marken über lebenden Einheiten (RST-7936)

Gelesen in `StarshipTroopers.exe`, Build `nvidia`. Ohne Zusatz belegt aus dem Code, Schlüsse sind als **gefolgert** oder **vermutet** gekennzeichnet; am laufenden Original nicht verglichen. Die Marken der Gefallenen stehen in [spielmechanik.md](../spielmechanik.md).

**1. Welche Einheit bekommt eine Marke?**

| Regel | Adresse |
|---|---|
| Beim Anlegen einer Einheit entsteht ein Eintrag, wenn ihre Seite (`+0x14`) die des Spielers ist. Ausgenommen sind die Typen 110 bis 115, 140, 141 und 142 (Zivilisten, Wissenschaftler, Kind). Bugs haben keine. | `unit_ai_init_4299a0`, `id_in_set_41fb40`, `icon_add_496d70` |
| Gezeichnet wird nur, wer einen Platz im Zug hat. Ohne Platz ist der Statuscode -1, dann erscheint nichts. | `status_code_by_key_496be0`, `object_overlay_draw_495ea0` |
| Ausgewählt heißt Bit `0x800000` in `+0x18` der Einheit. Nur Ausgewählte haben den vollen Satz Balken. | `0x495fb8` |
| Kästchen nur beim Leutnant, beim Soldaten, den das HUD zeigt, und bei den Codes 9 bis 13 (Spezialisten, Besessene), ob ausgewählt oder nicht. Ein gewöhnlicher Soldat trägt keines: ausgewählt nur Balken, sonst nichts. Am Longplay (YouTube UuJrVXvkW0I, 8:00 und 14:45) so zu sehen. | `0x4965b0` |
| Der Soldat, den das HUD zeigt, hat sein Kästchen immer: unter den Ausgewählten der erste auf den Zugplätzen 36, 42 oder 48, sonst der mit dem höchsten Rang. Das HUD meldet ihn je Bild mit `0xd13`. | `slots_scan_best_4a9820`, `hud_draw_cb_4a90f0`, `0x4964e2` |
| Der Eintrag verschwindet mit der Einheit (`0x419`). C3M4 blendet einzelne Einheiten aus (Eintrag `+0xc` Bit 0), Chengs Einheit kommt mit "Enable DropShip" zurück. | `unit_message_427ad0`, `c3m4_find_special_units_cb_4de2b0`, `c3m4_enable_dropship_4df3e0` |

**2. Welches Bild?** Der Statuscode ist die Kennung der Box in `unit_icons`. Die erste passende Zeile gilt (`status_code_by_key_496be0`, Rangtabelle `0x496d44`):

| Zustand | Code, Box |
|---|---|
| Gefallen: Boot gerufen, Frist läuft, verloren | 14 `Medevac`, 15 `Death`, 16 `Dogtag` |
| Platz-Flag `+0x44` Bit 0 (Bedeutung offen) | -1, nichts |
| Vom Brain Bug besessen (`0x415`: Soldatenzustand `0xf`, siehe [bug-flight.md](../bug-flight.md)) | 13 `Brain` |
| Typ 116, 117 (Pionier) | 12 `Eng` |
| Typ 120, 121 (Sanitäter) | 10 `Medic` |
| Typ 124, 125 (MISt) | 11 `Mist` |
| Typ 126, 127, 132 (Psychiker, Cheng) | 9 `PSI` |
| Rang 0 | 8 `PFC` |
| Rang 1 | 7 `LtCorp` |
| Rang 2 und 3 | 6 `Corp` |
| Rang 4, 5, 6 | 4 `ThirdLt`, 3 `SecondLt`, 2 `FirstLt` |
| Rang 7, 8 | 1 `Major`, 0 `Kernel` |

Die Box 5 `Sgt` kommt nie vor, weil Rang 2 und 3 beide `Corp` ergeben.

| Teil | Wann und wie | Adresse |
|---|---|---|
| Leutnantrahmen `LT_FRAME` | nur der Soldat auf Platz 36 (Zug `+0x1f4`), immer, ausgewählt oder nicht; das Kästchen liegt darüber | `0x496492` |
| Oberer Balken | nur ausgewählt. Panzerung (`+0x80`) über 0,01: Panzerung durch Höchstwert, gelb `0xffffff00`. Sonst Gesundheit (`+0x84`) durch Höchstwert, rot `0xffd40000`. Es gibt also nie beide zugleich. Höchstwerte aus `add_slot_block_4b1470` (ARM, HP), Anteil höchstens 1 | `0x4961d8` |
| Unterer Balken | ausgewählt: **Munition** der Waffe in der Hand, hellblau `0xff79bafd` (Antwort auf `0x247`: `+0x08`, bei Bit 0 von `+0x24` die andere Waffe `+0x0c`, bei Bit 1 leer: erster Gegenstand ist der Revolver, Typ 185; nicht auf 1 begrenzt) | `0x4962da`, `entry_state_collect_42dc10`, `list_e0_ratio_42dab0` |
| Unterer Balken blinkt | 3 s nach jeder Lieferung des Munitionsdepots, im Wechsel 0,25 s an und aus, der schwarze Grund bleibt. In dieser Zeit erscheint er auch bei nicht Ausgewählten, dann ohne den oberen | `list_entry_set_flag8_496fb0`, `unit_refill_in_range_46d0d0`, `0x49635c` |
| Punkt rechts `Fuel` | nur ausgewählt, kein Treibstoff: Schildenergie des Kommandoanzugs (Typ 92 bis 95, Steuerblock `+0x1a8`) oder Ladung des Reparaturgeräts beim Pionier (116, 117; lädt in 4 s). Farbe rot 255, grün 255 - 100 * Anteil, blau 0: voll orange, leer gelb | `0x496011`, `lightning_message_45ee40` (`0x1c15`) |
| Punkt links `Fuel` | nur ausgewählt, Typ 126, 127 oder 132 mit Bit `0x10` in den Flags der Typzeile (`units/st_db_attr.txt`: 126 und 127 haben es, Cheng 132 nicht): Psi-Energie `+0x8c` durch Höchstwert, nur über 0. Farbe rot 74 + 94 * Anteil, grün 0, blau 112 + 142 * Anteil | `0x4960c9` |
| `bugicon` | nie: wird geladen (Instanz `+0x5c`), aber in Klasse `0xd6` liest es niemand | `0x4966e0`, `0x495ea0` |

Unter jedem Balken liegt `black_bar` in voller Breite. Der farbige Balken wird nach dem Anteil in der Breite gekürzt (Bild und Textur) und beginnt links. Fehler des Originals: im Fall "nicht ausgewählt, Lieferung" ist die Höhe des farbigen Balkens nicht gesetzt (Rest vom Stapel, `0x496392`); für den Referenz-Build 1 nehmen.

**3. Lage und Größe** (`object_overlay_draw_495ea0`)

Bezugspunkt P ist der Ort der Einheit (`+0x20`), 4 m höher (`0x55c3b0`), auf den Schirm gerechnet und auf ganze Pixel abgeschnitten. Hinter der nahen Ebene entfällt die Marke (`0x495f16`).

| Teil | Linke obere Ecke ab P (x rechts, y unten) | Größe |
|---|---|---|
| Kästchen | -11, -25 (`0x55c728`, `0x55c43c`) | 22x22 |
| Leutnantrahmen | -16, -28 (`0x55c568`, `0x55c7a0`) | 32x40 |
| Oberer Balken | -11, -1 (um P zentriert, halbe Größe ganzzahlig, `0x53b3e0`) | 23x3 |
| Unterer Balken | -11, +2 (3 tiefer, `0x55c340`) | 23x3 |
| Punkt rechts | +12, -1 (`0x55c3f0`) | 6x6 |
| Punkt links | -19, -1 (`0x55c434`) | 6x6 |

- Alles sind feste Pixel. Weder Entfernung noch Zoom ändern die Größe (`sprite_quad_clipped_53bc60`), auch nicht die Auflösung.
- Reihenfolge je Einheit: Punkte, oberer Balken, unterer Balken, Rahmen, Kästchen. Die Einheiten folgen der Reihenfolge ihres Anlegens (`list_push_back` in `icon_add_496d70`), nicht der Entfernung.
- Einen Sichttest gegen Gelände oder Wände gibt es im Code nicht. **Gefolgert:** die Marken liegen vor der Welt, denn die Tiefe ist fest 2.0.

**4. In welchen Ansichten?** Die Marken gehören zur Weltansicht `0x5b7e94` (Schlüssel `0x208`, `refblock_draw_list_492170`) und liegen damit unter HUD und Karten (Ebene 100 gegen 300, Abschnitt 3.6). Ein Schalter blendet alle aus: `0xd14` mit 0 setzt Bit 0 in Instanz `+0x60`, mit 1 löscht er es.

| Ansicht | Marken | Adresse |
|---|---|---|
| Normale Ansicht | ja | `0x4966e0`, Nachricht `0x10` |
| Zielfernrohr | nein, aus beim Öffnen und an beim Schließen | `command_buttons_update_4a98f0` (Fall 8, `0x4aa5d7`), `reset_state_9_47df50` |
| Gesperrte Sicht: Sequenz mit Kinobalken, Kamerafahrt des Skripts, Ergebnisbild | nein | `set_input_locked_52cfe0`, `cinema_bars_message_52ca80`, `camera_control_flag1_set_4f19e0` |
| Abspann (ENDGAME) | nein | `endgame_message_4ecc50`, `set_flags_clear_unit_bits_4ed860` |
| Spionkamera | **gefolgert:** ja, mit deren Kamera gerechnet. Sie schaltet HUD und Zeiger ab, schickt aber kein `0xd14` | `scout_cam_message_41e420` |
| Taktikkarten | nicht auf der Karte: sie zeichnen eigene Zeichen. Die Marken der Welt laufen darunter weiter | `big_tactmap_message_4f5a10`, `small_tactmap_message_4f7c90` |

**5. Taste oder Option?** Keine gefunden. `0xd14` senden nur die Stellen aus Punkt 4, und die Instanz `0x5b7ed8` erreichen nur sieben Funktionen, keine davon Eingabe oder Optionen (`global_5b7ed8_get` `0x4eff50`). `0xd15` (`dispatch_d15_496f10`) sperrt nur den Medevac und damit die Frist der Gefallenen. `0xd16` und `0xd17` behandelt `0x4966e0`, ein Absender mit festem Wert fehlt in der Exe, und die gesetzten Bits liest die Klasse nicht.

**Engine (RST-7995).** Regel und Bild stehen in `engine/ui/ingame/unit_marks.*`, die Werte sammelt `engine/app/mission_systems_marks.cpp`. Abweichungen und Annahmen: Das Reparaturgerät der Engine entlädt sich nicht, der Punkt des Pioniers ist darum immer voll. Ein Angeschlossener ohne Zugeintrag hat keinen bekannten Rang und darum kein Rangkästchen. Der "erste Gegenstand" (Revolver) ist der erste Waffenplatz (**vermutet**). Die Marken skalieren mit dem HUD wie die der Gefallenen und folgen der Zwischenbild-Lage der Einheit.

#### Vorräte: Schild, Tarnung, Bounce und Psi (RST-7937)

Gelesen in `StarshipTroopers.exe`, Build `nvidia`. Ohne Zusatz belegt aus dem Code, Schlüsse sind als **gefolgert** gekennzeichnet; am laufenden Original nicht verglichen.

| Vorrat | Einheiten | Anzeige im HUD | Anzeige über der Einheit |
|---|---|---|---|
| Schild des Kommandoanzugs, Steuerblock `+0x1a8` | 92 bis 95 | keine | Punkt rechts, nur ausgewählt |
| Psi-Energie `+0x8c`, daraus auch der Schild des Psychikers | 126, 127, 132 | `psi_bar` am Spezialistenplatz | Punkt links, nur ausgewählt (nicht 132) |
| Tarnung des MISt, Steuerblock `+0x27c` | 124, 125 | keine | keine |
| Bounce, Steuerblock `+0x1a4` | 92 bis 95, 98 bis 101, 104 bis 107 | keine | keine, nur die Flugbahn beim Zielen |

Die Antwort auf `0x247` (`entry_state_collect_42dc10`) ist der gesuchte Infoblock: Bounce `+0x10`, Schild `+0x14`, Reparaturgerät `+0x18`, Minen `+0x1c`, Mikroraketen `+0x20`; -1 heißt bei den ersten drei "hat die Einheit nicht". Alle acht Stellen, die eine Einheit fragen, sind gelesen (`0x495ffc`, `0x4963a3`, `0x4a84dd`, `0x4a9a65`, `0x4ab374`, `0x4abb8b`, `0x4ac044`, `0x4ac7fc`). `+0x14` liest nur `object_overlay_draw_495ea0`, `+0x10` liest keine.

**1. Schild.** Der Punkt `Fuel` rechts über der Einheit ist die einzige Anzeige (`0x496011`), für jeden ausgewählten Kommandoanzug. Er wird nicht kürzer, nur seine Farbe wechselt: voll orange, leer gelb. Lage und Farbe stehen oben bei den Marken. `slot_entry_draw_4ac7a0` (Feld der gewählten Einheit) und `panel_draw_slot_icons_4abe30` (Plätze) zeichnen aus dem Block nur Munition, Leer- und Geschützsymbol.

**2. Tarnung.** Das Original zeigt den Vorrat nirgends: `+0x27c` des MISt lesen und schreiben nur Stellen in `terran_mist_message_416810` (Verbrauch und Laden ab `0x416fb4`), und der Block aus `0x247` hat kein Feld dafür. Ein Balken in der Engine ist also eine Zugabe.

**3. Bounce** ist ein echter Sprung zu einem Punkt.

| Punkt | Verhalten | Adresse |
|---|---|---|
| Wer | Kommandoanzug, Marauder, Scout. Der Knopf wirkt nur, wenn alle Ausgewählten einen solchen Anzug tragen. Pioniere (116, 117) bekommen den Vorrat gesetzt, können aber nicht springen | `slot_flags_collect_4acf70`, `command_buttons_update_4a98f0` (Knopf `0x23`), `id_node_not_flagged_41fbd0` |
| Vorrat | in Metern, am Anfang voll: 250 (Typen 92, 93, 98, 99, 104, 105) oder 150 (94, 95, 100, 101, 106, 107) | `unit_ai_init_4299a0` |
| Laden | 41,67 je Sekunde (leer bis voll 6 s) bzw. 12,5 je Sekunde (12 s), nicht während des Sprungs | `ramp_clamp_42b290`, `field3c_in_10_14` |
| Verbrauch | 30 je Sekunde im Flug, nie unter 0. Bei 0 bricht der Flug nicht ab | `float_decay_42b310`, `unit_command_update_424f70` (`0x42649c`) |
| Zielen | Der Knopf setzt den Zeigermodus 4 mit Befehl 2. Solange der Zeiger auf begehbarem Boden steht, zeigt jede Einheit ihre Bahn: rot und blau, wenn der Vorrat reicht, sonst grau und blassblau | `mode_select_47e220`, `group_align_48dcb0`, `effect_spawn_pair_vec_42bc90` |
| Prüfung | Nachricht `0x280` mit der Entfernung (3D): 0 geht, 1 kann nicht springen, 2 Vorrat zu klein. Scheitert einer der Gruppe, springt keiner | `0x428eb9`, `group_align_48dcb0` |
| Befehl | Loslassen der Maustaste schickt jeder Einheit `0x26e` mit ihrem Punkt, danach endet der Modus. Tote, schon Springende, Besessene und Einheiten unter einer Kuppel nehmen ihn nicht an; auch Zielflächen mit gesetztem Bit 31 in `+0xc` sind gesperrt | `state_flag1_clear_dispatch_47dec0`, `suit_command_message_40e1c0`, ebenso `0x410cf0` und `0x41b920` |
| Ablauf | Zustand 10 Absprung (0,5 s), 11 Flug, 12 Landung | `unit_command_update_424f70` (Fall `0xc`) |
| Bahn | Parabel, waagerecht 30 m/s, Flugzeit T = Entfernung / 30. Beschleunigung nach unten 39,2 m/s² bis T = 2 s, darüber 24,5 / T | `jump_arc_setup_424d90`, `motion_update_427010` |
| Bahn versperrt | **gefolgert:** die Einheit springt ab und landet auf der Stelle, weil die Flugzeit auf -1 gesetzt wird | `arc_path_blocked_426e80`, `jump_arc_setup_424d90` |

**Gefolgert:** 30 je Sekunde bei 30 m/s heißt, ein Meter Sprung kostet einen Meter Vorrat. Der Anteil `+0x10` im Block (Vorrat durch 250 oder 150, `scale_by_mode_42b370`) sieht nach einem geplanten Balken aus, den nie jemand gezeichnet hat. Die Engine springt nicht, siehe [release-gaps.md](../../release-gaps.md).

**4. `psi_bar`** zeigt die Psi-Energie und wird gezeichnet (`panel_draw_slot_icons_4abe30`, `0x4ac0af` bis `0x4ac1a0`; HUD `+0xf60` aus Rahmen 17, `panel_build_4ad2a0`).

- Wo: nur an den drei Spezialistenplätzen 18 bis 20, mittig auf den Boxen 2000, 2001 und 2002 des Rahmens `StrikeTeam` (276, 13 / 53 / 93; je 2x30).
- Wer: Typ 126, 127 und 132 mit PSI-Höchstwert über 0, ausgewählt oder nicht. Das Bit `0x10` der Typzeile, das der Punkt über der Einheit verlangt, wird hier nicht geprüft.
- Wie: Anteil `+0x8c` durch Höchstwert, höchstens 1, bei 0 nichts. Der Balken steht unten fest und sinkt von oben (`draw_quad_scaled_flipv_4ac610`). Farbe wie der linke Punkt: rot 74 + 94 * Anteil, grün 0, blau 112 + 142 * Anteil. Einen Grund darunter zeichnet diese Stelle nicht.

**Zugabe der Engine (RST-7938).** Für den Schild (Kommandoanzug und Psychiker) und die Tarnung des MISt zeichnet die Engine im Feld der gewählten Einheit einen Balken rechts neben dem Munitionsbalken, unter `weapon_2`: schwarzer Grund, gefüllt nach dem Vorrat, beim Schild in der Farbe des Punktes aus dem Original, bei der Tarnung hellgrau (`Hud::draw_store_bar`, `engine/ui/ingame/hud_draw.cpp`). Das Original hat diesen Balken nicht.

#### HUD bei gesperrter Sicht (RST-6349)

Gelesen in `StarshipTroopers.exe`, Build `nvidia`. Ohne Zusatz belegt aus dem Code.

**Wer blendet aus?** Jede Sperre der Eingabe, nicht nur der Landeflug: `set_input_locked_52cfe0` mit 0 ruft `owner_flag40000_set_4ae280`, das setzt Bit `0x40000` im HUD-Objekt (`+0x28`) und schickt `0x714`. Freigeben löscht das Bit und schickt `0x713`.

| Auslöser | HUD aus | HUD wieder an |
|---|---|---|
| Kamerafahrt des Skripts | sofort, `camera_control_flag1_set_4f19e0` | sofort beim Ende, die Balken laufen noch 0,5 s aus (`camera_control_end_4f1bc0`) |
| Landeflug mit Ausstieg | wie jede Sequenz | sofort, wenn der letzte Soldat draußen ist (`ssdropship_leave_message_50f730`, Nachricht 2, Bit `0x10`) |
| Jede Sequenz, die die Kamera bindet (`SSCOMMAND_BINDCAMERA` in `ss_sequence_update_51be70`, `0x926` mit 0 an `0x4edb00`, von dort `0x1213` an `cinema_bars_message_52ca80`) | sofort | beim Lösen der Kamera oder am Ende der Sequenz, aber erst wenn die Balken ganz weg sind (`0x52ca80`, Nachricht 8) |
| Ergebnisbild `0x530d80`, Abspann `0x4ecc50` | sofort | nicht untersucht |

`0x714` schicken sonst nur das Zielfernrohr (`0x4a98f0`), die Spionkamera (`0x41e420`), die Missionssteuerung nach dem Anlegen des HUD (`0x4edb00`) und die Tab-Taste (`0x715`).

**Was verschwindet?** `0x714` nimmt Leiste, Befehle und Einheitenfeld weg (`hud_draw_cb_4a90f0` endet bei `+0x18` = 0). Kompass, Infoleiste und Zielzeile hängen nur am Bit `0x40000`: Tab lässt sie stehen, die Sperre nicht. Karten und Marken schalten eigene Nachrichten ab (`0xb2c`, `0xd14`).

**Was bleibt?** Die Balken und der Sprechkopf. Er ist eine eigene Klasse, sein Zeichner `widget_draw_530ae0` fragt die Sperre nicht ab und nimmt nur die Balkenhöhe (`0x1215`).

**Aufnahmen des Originals:** [C2M1, 1:48:50 bis 1:49:17](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=6530s) Landeflug ohne HUD, [C1M2, 9:18 bis 9:36](https://www.youtube.com/watch?v=9sBTR0uEeWE&t=558s) Sequenz im Einsatz ohne HUD, [C1M1A, 0:58 bis 1:12](https://www.youtube.com/watch?v=5YZCFLFycWg&t=58s) Kamerafahrt mit Sprechkopf und ohne HUD.

**Engine:** `Hud::view_locked` gilt, solange eine Sequenz oder Skriptfahrt die Sicht hält. Abweichungen: Das HUD kommt immer sofort mit der Eingabe zurück, auch bei `0x926`. Wer es vorher mit Tab ausgeblendet hat, bekommt es danach nicht zurück (das Original schaltet es mit `0x713` ein).

### 3.10 Zeitverhalten (Zusammenfassung)

| Was | Wert | Status |
|---|---|---|
| Takt | Original: kein fester Takt, `game_frame` läuft bei jedem leeren Durchlauf der Nachrichtenschleife, Spieltempo hängt an der Frame-Dauer (`set_time_scale` `0x536630`, Startwert 1/30 in `engine_init`). Neubau: feste 30 Hz (Entscheidung `docs/engine.md`) | belegt (`docs/frame.md`, `docs/start-und-schleife.md`) |
| Klickverzögerung des Knopfes | in Frames, Zähler wird jede Sekunde zurückgesetzt, Wert offen | belegt Einheit, Wert offen |
| Tastenwiederholung Eingabefeld | 0.03 s | belegt (`0x55c328`) |
| Blende | Argumente 1.0 und 0.4 (auch 0.7); Blende liest `frame_seconds_get` | belegt Werte, vermutet Sekunden |
| Mauszeiger-Animation | 0.1 bzw. 0.05 je Bild | vermutet |
| Nach Laden | Frame-Statistik 100-mal aufwärmen | belegt |
