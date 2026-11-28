# Subsystem Objekte (Nvidia-Stand)

Die fünf Objektphasen von `game_frame` (`docs/frame.md`) laufen über die Objektliste `0x869d58` und rufen je Objekt eine der folgenden Funktionen. Nachgebaut in `src/re/game/objects.cpp`, Beleg: `ghidra/dump.py <adresse>`. Die Unterfunktionen sind noch original, ihre Bedeutung ist offen.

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

Geprüft am 28.11.2026: Hauptmenü im Hintergrund-Modus und Klick ins Optionsmenü (mit Fokus), 125 von 125 Nachbauten, sauberes Ende.

## Szenenbaum: `view_draw` `0x5363c0` (nachgebaut, `src/re/game/frame.cpp`)

Aufruf aus `views_render` mit der Szenenliste der Ansicht (`ansicht + 0x48`), Rechteck `(0, 0, ansicht+0x10, ansicht+0x14)` und Versatz `(0, 0)`, alles float. Je Knoten der Liste:

- Rechteck minus Knotenlage (`+0x20`, `+0x24`), Versatz plus Knotenlage; `0x536130(rechteck, knoten+0x10, &clip)` schneidet mit den Knotengrenzen, 0 = nichts sichtbar.
- Sichtbar und nicht ausgeblendet (`+0x34` Bit 2): Ist `+0x4c` > 0, wird nur heruntergezählt. Sonst liefert das Zeichenobjekt `+0x50` über seine Funktion `+0x50(ret, knoten, clip, versatz)` einen Zeichenzustand von 0x34 Byte (per Wert). Bei Bit 0 in Zustand `+0x2c` laufen die Rückrufe der Liste `+0x38` (aktiv `+0xc`, Funktion `+0x10(knoten, &zustand, daten)`, Daten `+0x14` referenzgezählt), nach jedem Tabelle `+0x44` des Zeichenobjekts, danach dessen Funktion `+0x54(knoten, &zustand)`. Dann rekursiv die Kinder `+0x40` mit `clip` und dem neuen Versatz.
- Immer am Ende: Tabelle `+0x48` und `+0x4c` des Zeichenobjekts (Tabelle = `*( *(objekt+0x74) + 8 )`), auch wenn nichts sichtbar war.

Geprüft: Hauptmenü im Hintergrund, Bild mit und ohne `STTA_RE_OFF=view_draw` gleich groß (635037 Byte), 126 von 126.

## Animation und Objektbaum (nachgebaut, `src/re/game/objects.cpp`)

- `anim_update(liste, dt)` `0x5366e0` (aus Phase a für `obj+0x20`): je Knoten optional `0x54d190(ziel +0xe4, knoten)` (wenn `+0xa0`). Mit Flag `+0xc` Bit 9 wird der Knoten übersprungen (auch seine Kinder). Zeit t = aktuelle Zeit `+0xd0` + dt * Tempo `+0xcc`, mit Bit 19 bleibt t stehen. Länge = `*(0x869d54) + satz(+0x14) * 180`, dort `+0x38` Zeiger auf Längen je Spur (`+0xd8`), als float. Bit 12: t auf die Länge klemmen, sonst so lange Länge abziehen, bis t kleiner ist (bei Länge 0 hängt das Original). Dann `0x54ce40(knoten, t)` mit vorübergehend gelöschtem Bit 2. Ohne Bit 17 und mit `+0x9c` werden Ereignisse ab `+0xe0` in der Ereignisliste `*(+0xdc) + spur * 8` abgearbeitet: Liegt die Ereigniszeit (`ereignis+0x8`) in (alte Zeit, t], beim Umlauf (t < alte Zeit) nach der alten Zeit oder bis t, wird das Ereignis (0x18 Byte) aus dem Heap `0x869d30` kopiert und an die aufgeschobene Liste des Ziels (`*(knoten+0xe4) + 0x38`, siehe Phase e) gehängt; es geht reihum weiter (`list_next_wrap`), bis ein Ereignis nicht passt oder der Start wieder erreicht ist. Kinder (`+0xa8`) bekommen dt * Tempo.
- `object_tree_update(liste, dt)` `0x536680` (Phase a für `obj+0x28`): je Knoten `0x5422a0(knoten)`, dann die Kinder `+0xac`; dt wird nur weitergereicht.
- `rect_intersect(a, b, aus)` `0x536130` (aus `view_draw`): Schnittrechteck, 1 wenn nicht leer.

- `object_tree_notify(obj, liste)` `0x536fb0` (Phase b): je Knoten ohne Flag `+0xc` Bit 8 `0x54d190(obj, knoten)`, dann dessen Kinder `+0xa8`.
- `sprite_anim_step(knoten)` `0x536900` (Phase d): Bildnummer `+0x38` (float) um Tempo `+0x3c` weiter, mit Flag `+0x10` Bit 22 zeitabhängig (`frame_seconds_avg` `0x533f10` * Tempo * 30). Je neu erreichtem Bild rückt der Ausschnitt `+0x30`/`+0x34` im Sprite-Blatt (Beschreibung `+0x8`: Start `+0x10`/`+0x14`, Grenzen `+0x18`/`+0x1c`, Schritt `+0x20`/`+0x24`, Bildgröße `+0x28`/`+0x2c`, Bildzahl `+0x30`) zeilenweise weiter. Am Ende mit Bit 6 Schleife (`fmod`, Ausschnitt zurück auf den Start), sonst Stillstand auf der Bildzahl: mit Bit 19 sofort `0x539000(knoten)`, sonst Rückruf `+0x58(knoten, +0x5c)`, bei 0 ebenfalls `0x539000`.
- `object_item_delete(eintrag)` `0x536bb0` (Phase c): Rückruf `+0x38`, Kinderliste `+0x24` freigeben (Fehlschlag: 0), Daten `+0x30` loslassen, Eintrag aushängen und freigeben; 1 bei Erfolg. Wertet die Rückgabe von `list_free_all` und `list_delete` aus; deren Nachbauten waren bis dahin `void` und sind korrigiert.

Geprüft: Hauptmenü im Hintergrund mit 139 von 139, Bilder mit und ohne die neuen Nachbauten gleich.

## Bewegung: `motion_update` `0x537080` (nachgebaut)

Phase b, Liste mit Kindern `+0xa8`, rekursiv. Je Knoten ohne Flag `+0xc` Bit 8, Schritt = dt * Faktor `+0x94`:

- Geschwindigkeit `+0x34..+0x3c` += Beschleunigung `+0x40..`, außer bei Flag `+0xc` Bit 13 auch `+0x4c..`; dann `0x536d60(knoten)`. Drehgeschwindigkeit `+0x58..+0x60` += `+0x64..`; dann `0x536eb0(knoten)`.
- Ziel anfahren (`+0xc` Bit 9): Sind die Abstände zur Zielposition `+0x84`/`+0x88` in x und y kleiner als ein Schritt, rastet die Position ein, Geschwindigkeit x/y = 0, `+0x98` Bit 9 wird gelöscht (Flag in `+0xc` geprüft, in `+0x98` gelöscht, wie im Original).
- Zielwinkel (`+0x98` Bit 10): Abstand zu `+0x90` über den kürzeren Weg (2π − d bei d > π), Einrasten wie oben mit Drehgeschwindigkeit z.
- Position `+0x18..+0x20` += Schritt * Geschwindigkeit, mit `+0x98` Bit 11 in die Box `+0x104..+0x10c` (min) / `+0x110..+0x118` (max) geklemmt.
- Winkel `+0x24..+0x2c` += Schritt * Drehgeschwindigkeit, außerhalb (−π, π] um ganze Umdrehungen verschoben (`trunc(w / 2π) * 2π`, Konstanten `0x55c338`, `0x55c47c`, `0x55c4e8`, `0x55c9e8`).
- Kinder bekommen dt, nicht den Schritt.

## Offen

- Unterfunktionen `0x536d60`, `0x536eb0`, `0x54d190`, `0x54ce40`, `0x5422a0`, `0x539000`.
- Prüfung im Spielablauf: Bisher nur Hauptmenü und Optionsmenü getestet, dort bewegen sich kaum Objekte. Bewegung, Animation und Ereignisse brauchen einen Test in einer Mission (Testhilfe zum Starten einer Mission fehlt noch).
