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

## Offen

- Unterfunktionen `0x5366e0`, `0x536680`, `0x537080`, `0x536fb0`, `0x536900`, `0x536bb0`.
- `view_draw` `0x5363c0`, Profiler `0x534930`, `0x534960`, `0x534ae0`, `0x534af0`, `0x534c10`.
