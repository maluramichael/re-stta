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

## Offen

- Unterfunktionen `0x5366e0`, `0x536680`, `0x537080`, `0x536fb0`, `0x536900`, `0x536bb0`.
- Clip `0x536130`, Profiler `0x534930`, `0x534960`, `0x534ae0`, `0x534af0`, `0x534c10`.
