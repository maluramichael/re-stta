# Subsystem Objekte (Nvidia-Stand)

Die fünf Objektphasen von `game_frame` (`docs/frame.md`) laufen über die Objektliste `0x869d58` und rufen je Objekt eine der folgenden Funktionen. Umgesetzt in `src/re/game/objects.cpp`, Beleg: `ghidra/dump.py <adresse>`. Die Unterfunktionen sind noch original, ihre Bedeutung ist offen.

## Objektfelder (Ausschnitt)

| Offset | Inhalt | Beleg |
|---|---|---|
| `+0x20`, `+0x28` | zwei Teilobjekte, bekommen je Frame dt | `0x536a90` |
| `+0x38` | Liste aufgeschobener Aufrufe | `0x536b10` |
| `+0x64` | float, eigener Zeitfaktor | `0x536a90`, `0x537010` |
| `+0x68` | Flags: Bit 2/3 sperren Phase a, Bit 2/5 sperren Phase b | dieselben |
| `+0xd0` | Liste, Knoten mit Flag `+0x10` Bit 3 gehen an `0x536900` | `0x536a00` |
| `+0xd8` | Liste von Einträgen mit Kindern | `0x536c70` |

dt = `g_time_scale` `0x869d50` * `+0x64`, als float (FPU unter D3D7 mit 24 Bit, `docs/architektur.md`).

## Funktionen

| Adresse | Name | Verhalten |
|---|---|---|
| `0x536a90` | `object_phase_a` | ohne Sperre: `0x5366e0(obj+0x20, dt)`, `0x536680(obj+0x28, dt)` |
| `0x537010` | `object_phase_b` | ohne Sperre: `0x537080(obj+0x20, dt)`, dann `0x536fb0(obj, obj+0x20)` |
| `0x536c70` | `object_phase_c` | je Eintrag der Liste `+0xd8`: Rückruf `+0x3c(eintrag)`, je Kind der Liste `eintrag+0x24` Rückruf `+0x40(eintrag, kind)`. Ohne Kinder wird der Eintrag mit `0x536bb0` entfernt, sonst Rückruf `+0x44(eintrag)`. Gibt 1 zurück. |
| `0x536a00` | `object_phase_d` | Liste `+0xd0`, Nachfolger vorher merken, Knoten mit Flag `+0x10` Bit 3 an `0x536900` |
| `0x536b10` | `object_phase_e` | Liste `+0x38` leeren: je Knoten Funktion `+0x18`, Argument `+0x10`, Paar `+0x1c`/`+0x20` sichern, Knoten freigeben, dann `funktion(argument, &paar)` |

Geprüft am 28.11.2026: Hauptmenü im Hintergrund-Modus und Klick ins Optionsmenü (mit Fokus), 125 von 125 C++-Fassungen, sauberes Ende.

## Szenenbaum: `view_draw` `0x5363c0` (umgesetzt, `src/re/game/frame.cpp`)

Aufruf aus `views_render` mit der Szenenliste der Ansicht (`ansicht + 0x48`), Rechteck `(0, 0, ansicht+0x10, ansicht+0x14)` und Versatz `(0, 0)`, alles float. Je Knoten der Liste:

- Rechteck minus Knotenlage (`+0x20`, `+0x24`), Versatz plus Knotenlage; `0x536130(rechteck, knoten+0x10, &clip)` schneidet mit den Knotengrenzen, 0 = nichts sichtbar.
- Sichtbar und nicht ausgeblendet (`+0x34` Bit 2): Ist `+0x4c` > 0, wird nur heruntergezählt. Sonst liefert das Zeichenobjekt `+0x50` über seine Funktion `+0x50(ret, knoten, clip, versatz)` einen Zeichenzustand von 0x34 Byte (per Wert). Bei Bit 0 in Zustand `+0x2c` laufen die Rückrufe der Liste `+0x38` (aktiv `+0xc`, Funktion `+0x10(knoten, &zustand, daten)`, Daten `+0x14` referenzgezählt), nach jedem Tabelle `+0x44` des Zeichenobjekts, danach dessen Funktion `+0x54(knoten, &zustand)`. Dann rekursiv die Kinder `+0x40` mit `clip` und dem neuen Versatz.
- Immer am Ende: Tabelle `+0x48` und `+0x4c` des Zeichenobjekts (Tabelle = `*( *(objekt+0x74) + 8 )`), auch wenn nichts sichtbar war.

Geprüft: Hauptmenü im Hintergrund, Bild mit und ohne `STTA_RE_OFF=view_draw` gleich groß (635037 Byte), 126 von 126.

## Animation und Objektbaum (umgesetzt, `src/re/game/objects.cpp`)

- `anim_update(liste, dt)` `0x5366e0` (aus Phase a für `obj+0x20`): je Knoten optional `0x54d190(ziel +0xe4, knoten)` (wenn `+0xa0`). Mit Flag `+0xc` Bit 9 wird der Knoten übersprungen (auch seine Kinder). Zeit t = aktuelle Zeit `+0xd0` + dt * Tempo `+0xcc`, mit Bit 19 bleibt t stehen. Länge = `*(0x869d54) + satz(+0x14) * 180`, dort `+0x38` Zeiger auf Längen je Spur (`+0xd8`), als float. Bit 12: t auf die Länge klemmen, sonst so lange Länge abziehen, bis t kleiner ist (bei Länge 0 hängt das Original). Dann `0x54ce40(knoten, t)` mit vorübergehend gelöschtem Bit 2. Ohne Bit 17 und mit `+0x9c` werden Ereignisse ab `+0xe0` in der Ereignisliste `*(+0xdc) + spur * 8` abgearbeitet: Liegt die Ereigniszeit (`ereignis+0x8`) in (alte Zeit, t], beim Umlauf (t < alte Zeit) nach der alten Zeit oder bis t, wird das Ereignis (0x18 Byte) aus dem Heap `0x869d30` kopiert und an die aufgeschobene Liste des Ziels (`*(knoten+0xe4) + 0x38`, siehe Phase e) gehängt; es geht reihum weiter (`list_next_wrap`), bis ein Ereignis nicht passt oder der Start wieder erreicht ist. Kinder (`+0xa8`) bekommen dt * Tempo.
- `object_tree_update(liste, dt)` `0x536680` (Phase a für `obj+0x28`): je Knoten `0x5422a0(knoten)`, dann die Kinder `+0xac`; dt wird nur weitergereicht.
- `rect_intersect(a, b, aus)` `0x536130` (aus `view_draw`): Schnittrechteck, 1 wenn nicht leer.

- `object_tree_notify(obj, liste)` `0x536fb0` (Phase b): je Knoten ohne Flag `+0xc` Bit 8 `0x54d190(obj, knoten)`, dann dessen Kinder `+0xa8`.
- `sprite_anim_step(knoten)` `0x536900` (Phase d): Bildnummer `+0x38` (float) um Tempo `+0x3c` weiter, mit Flag `+0x10` Bit 22 zeitabhängig (`frame_seconds_avg` `0x533f10` * Tempo * 30). Je neu erreichtem Bild rückt der Ausschnitt `+0x30`/`+0x34` im Sprite-Blatt (Beschreibung `+0x8`: Start `+0x10`/`+0x14`, Grenzen `+0x18`/`+0x1c`, Schritt `+0x20`/`+0x24`, Bildgröße `+0x28`/`+0x2c`, Bildzahl `+0x30`) zeilenweise weiter. Am Ende mit Bit 6 Schleife (`fmod`, Ausschnitt zurück auf den Start), sonst Stillstand auf der Bildzahl: mit Bit 19 sofort `0x539000(knoten)`, sonst Rückruf `+0x58(knoten, +0x5c)`, bei 0 ebenfalls `0x539000`.
- `object_item_delete(eintrag)` `0x536bb0` (Phase c): Rückruf `+0x38`, Kinderliste `+0x24` freigeben (Fehlschlag: 0), Daten `+0x30` loslassen, Eintrag aushängen und freigeben; 1 bei Erfolg. Wertet die Rückgabe von `list_free_all` und `list_delete` aus; deren C++-Fassungen waren bis dahin `void` und sind korrigiert.

Geprüft: Hauptmenü im Hintergrund mit 139 von 139, Bilder mit und ohne die neuen C++-Fassungen gleich.

## Bewegung: `motion_update` `0x537080` (umgesetzt)

Phase b, Liste mit Kindern `+0xa8`, rekursiv. Je Knoten ohne Flag `+0xc` Bit 8, Schritt = dt * Faktor `+0x94`:

- Geschwindigkeit `+0x34..+0x3c` += Beschleunigung `+0x40..`, außer bei Flag `+0xc` Bit 13 auch `+0x4c..`; dann `0x536d60(knoten)`. Drehgeschwindigkeit `+0x58..+0x60` += `+0x64..`; dann `0x536eb0(knoten)`.
- Ziel anfahren (`+0xc` Bit 9): Sind die Abstände zur Zielposition `+0x84`/`+0x88` in x und y kleiner als ein Schritt, rastet die Position ein, Geschwindigkeit x/y = 0, `+0x98` Bit 9 wird gelöscht (Flag in `+0xc` geprüft, in `+0x98` gelöscht, wie im Original).
- Zielwinkel (`+0x98` Bit 10): Abstand zu `+0x90` über den kürzeren Weg (2π − d bei d > π), Einrasten wie oben mit Drehgeschwindigkeit z.
- Position `+0x18..+0x20` += Schritt * Geschwindigkeit, mit `+0x98` Bit 11 in die Box `+0x104..+0x10c` (min) / `+0x110..+0x118` (max) geklemmt.
- Winkel `+0x24..+0x2c` += Schritt * Drehgeschwindigkeit, außerhalb (−π, π] um ganze Umdrehungen verschoben (`trunc(w / 2π) * 2π`, Konstanten `0x55c338`, `0x55c47c`, `0x55c4e8`, `0x55c9e8`).
- Kinder bekommen dt, nicht den Schritt.

## Nächste Ebene (umgesetzt, #3163)

- `motion_clamp_velocity` `0x536d60` und `motion_clamp_spin` `0x536eb0` (aus `motion_update`, Logik in `src/re/game/motion.h`, Test in `tests/tests.cpp`): 0 ohne Knoten oder ohne Eigentümer `+0xe4`, sonst 1. Begrenzt wird nur, wenn der Eigentümer nicht angehalten ist (`+0x68` Bit 2/5) und der Knoten nicht ruht (`+0xc` Bit 8). Geschwindigkeit: `+0x98` Bit 5 kürzt den 3D-Betrag von `+0x34..+0x3c` auf `+0x70` (Faktor `sqrt(1 / betrag²) * max`, Konstante 1.0 bei `0x55c390`, Beschleunigung `+0x40..+0x48` = 0) und endet; sonst kürzt Bit 3 den x/y-Betrag (`+0x40`/`+0x44` = 0) und Bit 4 klemmt z auf ±`+0x74` (`+0x48` = 0). Drehung: Bit 6/7/8 klemmen `+0x58`/`+0x5c`/`+0x60` auf ±`+0x78`/`+0x7c`/`+0x80`, die Drehbeschleunigung der Achse (`+0x64`/`+0x68`/`+0x6c`) wird 0. NaN bleibt unverändert (Sprünge nach `FCOMP` mit `TEST AH,0x41`).
- `anim_node_place(ziel, knoten)` `0x54d190` (aus `anim_update` und `object_tree_notify`): Weltposition `+0xb0` = Position `+0x18`, mit Elternbezug `+0xa0` über die Matrix aus `0x534cc0(knoten, -1, 0, -1, matrix, 0)` und `0x53c760(matrix, pos, aus)`. Der Zeicheneintrag `+0xc8` wird ausgehängt und an die Liste `ziel+0x18` gehängt, bei Art `+0x14` = `0x2ba` vorn, sonst hinten.
- `anim_seek(knoten, t)` `0x54ce40` (aus `anim_update`): 0 ohne Knoten, bei `+0xc` Bit 2, bei t gleich der alten Zeit `+0xd0` (oder NaN), bei t nicht kleiner als die Spurlänge oder t < 0 (float 0.0 bei `0x55c324`). Sonst `+0xd0` = t; vorwärts heißt t − alt ≥ 0. Je Kanal (Anzahl Satz `+0x1c`, Kanalsätze à 0x20 Byte ab `knoten+0xe8`, Spur `satz+0x24 + kanal.id * 0x40`): Positionsschlüssel `*(spur+0x34 + spur+0x38[spurindex] * 8 + 4)`, à 0x54 Byte, Zeit `+0x48`, Dauer `+0x50`; Drehschlüssel `spur+0x30 + spur+0x3c[spurindex] * 0x38`, Zeiten `+0x10`, Dauern `+0x0c`. Der Index (Kanal `+0x0c` bzw. `+0x10`, rückwärts ab 0) läuft vor, solange die Schlüsselzeit ≤ t ist. Kanal `+0x14`/`+0x18` = t − Beginn, bei abgelaufener Dauer ab deren Ende; `+0x04`/`+0x08` = Rest der Dauer. Zeiten sind uint32 und werden per `FILD qword` exakt verglichen und abgezogen. Am Ende `+0xe0` = erstes Ereignis der Spur mit Zeit > t (vorwärts ab dem bisherigen, sonst ab dem ersten), gibt es keins, das erste.
- `list_delete_safe` `0x539000`: `list_delete`, wenn der Knoten nicht null ist, sonst 0 (20 Aufrufer, u. a. `sprite_anim_step`).

Geprüft am 28.11.2026 im ersten Trainingseinsatz (`tools/run.py --mission`, docs/eingabe.md): 146 von 146 C++-Fassungen, Einsatz läuft, Idle-Animation des Troopers läuft (Pose bei 70, 90, 110 s verschieden). Der Trooper bewegt sich dabei nicht, die Begrenzungen laufen also nur mit Geschwindigkeit 0 durch.

- `spw_animate_object(knoten)` `0x5422a0` (aus `object_tree_update`; der Logtext bei `0x5ad210` nennt `spsystem:SPW_AnimateObjects`): Breakpoint-Spuren eines Knotens. Ohne `+0xc` Bit 9:
  - Bit 21 (Neustart): Bit 17 und 21 löschen, Fortschritt `+0xe8` = 0, je Knochen der Art (Tabelle `0x869d24`, je Art 0x60 Byte, `+0x28`: Anzahl `+0`, Einträge à 0x7c ab `+0xc`, Knochen-ID `+4`; Knochen à 0x4c ab `knoten+0xe4`) Slot `+4` = Slot `+8`, dann Bit 28 setzen.
  - Bit 17: Fortschritt += Zeitfaktor `0x869d50` * Tempo `+0xec`, ab 1.0 (`0x55c30c`) auf 1.0 und Bit 21 setzen.
  - Bit 28: aktive Liste `+0x168` (Slots à 0x14 ab `+0xe0`, verkettet über `+0`, Bit 5 in `+0x10` = eingereiht) leeren und aus den Slots `+4`/`+8` aller Knochen mit `+0x14` ≠ 0 neu aufbauen (-1 = kein Slot), dann Bit 28 löschen.
  - Je aktivem Slot mit `*(+4)` ≠ 0, Tempo `+0xc` > 0 und Bit 0: Position `+8` += `frame_seconds_avg` * 4800 (`0x55ca0c`) * Tempo. Ab der Spurlänge (`art+0x2c`, Spur à 0x24, Länge `+0x1c`, uint32): mit Bit 3 `0x540300(knoten, slot, 0)`, Rückruf `+0x120(knoten)` und Stillstand auf der Länge, sonst je Umlauf Länge abziehen und Rückruf. Ist die Position neu, laufen die Breakpoints der Spur (Ringliste `+0xd4 + slot * 8`, nächster in `+0xd8[slot]`, Zeit `+8`) reihum, solange einer zwischen alter und neuer Position liegt (vorwärts: in (alt, neu] oder beide Zeiten 0; beim Umlauf: nach alt oder bis neu). Jeder wird als Kopie (0x24 Byte, Heap `0x869d30`) an die aufgeschobene Liste `+0x38` des Ziels `+0xdc` gehängt; ohne Speicher Logzeile statt Kopie.

Geprüft am 28.11.2026: Trainingseinsatz mit 147 von 147 und mit `-Off` der sechs Funktionen dieser Ebene, gleiche Szene, Idle-Animation läuft in beiden.

## Helfer (umgesetzt, #3166)

- `node_matrix` `0x534cc0`: Stub, `or eax,-1; ret`. Schreibt nichts, auch nicht in die Matrix, die `anim_node_place` übergibt. Im Original rechnet `anim_node_place` mit Elternbezug (`+0xa0`) darum mit Stackresten; der Referenz-Build setzt die Matrix vorher auf 0 (ABWEICHUNG, im Code markiert). Der Hook überschreibt die 4 Byte und ein Füll-NOP (dahinter 12 NOPs bis `0x534cd0`).
- `vec3_transform(m, v, aus)` `0x53c760`: aus = (v.x, v.y, v.z, 1) * m, Matrix zeilenweise, Summe je Spalte `((v.x*m[i] + v.y*m[4+i]) + v.z*m[8+i]) + m[12+i]`. Alle Werte werden gelesen, bevor geschrieben wird, aus darf v sein. Logik in `motion.h`, Test in `tests/tests.cpp`.
- `spw_set_slot_speed(knoten, slot, tempo)` `0x540300`: 0 ohne Knoten oder bei slot ≥ Slotzahl der Art (`g_spw_types[art] + 0x1c`), sonst Tempo `+0xc` des Slots (`+0xe0 + slot * 0x14`) setzen und 1.

Geprüft am 28.11.2026 mit Bewegung (`tools/run.py --mission`, Laufbefehl siehe docs/eingabe.md): 150 von 150, und mit `--off` der 14 Bewegungs- und Animationsfunktionen (`motion_update`, beide Begrenzungen, `anim_update`, `anim_seek`, `anim_node_place`, `object_tree_update`, `object_tree_notify`, `spw_animate_object`, `spw_set_slot_speed`, `vec3_transform`, `node_matrix`, `list_delete_safe`, `sprite_anim_step`). Bilder bei 80 s (Trooper läuft) und 95 s (Trooper am Ziel) stimmen in Lage, Pose und Kamera überein.

## Offen

- Aufrufer der Objektphasen und ihre Unterfunktionen sind durch. Nächste Kandidaten im Objektsystem: weitere Aufrufer von `spw_set_slot_speed` und `vec3_transform` (je über 10), Auswahl über `progress/nvidia-StarshipTroopers-functions.csv`.
