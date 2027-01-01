# Subsystem Oberfläche: Frames, Menüs, Bildschirme, Knöpfe, Dialoge, HUD (Spezifikation für den Neubau): Tests, Arbeitspakete, offene Fragen (5 bis 7)

Teil von [docs/engine/oberflaeche.md](../oberflaeche.md).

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

- Gegenüberstellung per Screenshot bei gleichen Klicks: Original über den Haupt-Checkout (`tools/run.py` mit `STTA_RE_CLICK`, `docs/eingabe.md`; dort laufen lassen ist Sache des Integrators, nicht der Bau-Agents), Neubau mit einer eigenen Klickfolge-Option (`--click x,y,frame`, wie `--frames`). Prüfpunkte: Hauptmenü (12 s), Optionsmenü nach Klick 554,445, Trainingsauswahl nach 380,445, Einsatzladen nach Haken `112,318`.
- Lage der Rahmen: Pixelvergleich der Knopfkanten im Hauptmenü (bestätigt `SelectOption` bei 187,389).
- Zustandsbilder 100/101/102: Screenshot bei Zeiger über einem Knopf und bei gedrückter Taste.
- Blende: Bildfolge im Abstand von 1/30 s nach einem Klick (Dauer der Ausblende zählen).
- Klickverzögerung: Frames zwischen Mausklick und Bildschirmwechsel zählen (Original per `STTA_RE_TRACE` im Referenz-Build, Neubau per Log).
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
