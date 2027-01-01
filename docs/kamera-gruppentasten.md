# Kamera-Nachziehen und Gruppentasten 1/2/3: Release gegen Original (#4023)

Anlass: Zwei Spieler melden im öffentlichen Issue zum Repo, die Kamera sei beim Marsch langsamer als die Trupps, und die Gruppentasten 1, 2, 3 ließen die Trooper mehrfach neu antreten. #3754 und #3755 hatten nur die Engine geprüft, gespielt wird der Hook-Build (stta.exe mit stta-re.dll). Hier: derselbe Einsatz im Referenz-Build und im Original (C++-Fassungen abgeschaltet), gemessen im laufenden Spiel.

Ergebnis in einem Satz: Kamera und Gruppentasten verhalten sich im Referenz-Build wie im Original, ein Nachziehen der Kamera hinter dem Trupp gibt es in beiden nicht; einen Unterschied gegen den Release v0.3.2 gibt es nur bei der Frame-Dauer (#4020, noch nicht ausgeliefert).

## Was sich seit v0.3.2 geändert hat

`git diff --stat v0.3.2..HEAD -- src/re src/d3d`: Kamera-, Formations- und Einheitencode ist unverändert (`text_47.cpp`, `text_49*.cpp`, `text_w24_6.cpp` ohne Änderung). Geändert sind nur `frame.cpp` und `frame_time.h` (#4020, Frame-Dauer aus Millisekunden-Differenz) und die UI-Skalierung (#4022: `ui_scale.cpp`, `d3d_*`, Maus in `input.cpp`, `text_52.cpp`, `text_53.cpp`). Eine Messung am Stand HEAD gilt damit für Kamera und Gruppentasten auch für v0.3.2; die Frame-Dauer unterscheidet sich (unten).

## Messaufbau

- Einsatz Bughouse 1 (`STTA_RE_CLICK=430,445,400;556,447,1100;158,457,1700`, Laufbefehle als weitere Klicks, Tasten über `STTA_RE_KEYS`), Hintergrund-Modus, ohne Ton.
- Referenz-Build: Stand HEAD wie ausgeliefert. Original: `STTA_RE_OFF=@datei` mit allen C++-Fassungen der Spiellogik (`text_*.cpp`, `frame.cpp`, `objects.cpp`, `small.cpp`, `list.cpp` und weitere, zusammen etwa 3500 von 3940); es bleiben CRT, Eingabe (damit die Testklicks gehen), Fenster, Ton, Dateien. Nur `camera_update_47bfa0` bleibt Referenz-Build, damit die Messung dort hängt: der Rumpf ist ein Dispatcher, alle Teilfunktionen (Schwerpunkt `centroid_or_cleanup_47c470`, Kreisbahn `orbit_pos_47c790`, Nachführung `camera_follow_step_47c050`) laufen im Original-Lauf als Originalcode.
- Messfunktion (lokaler Patch, nicht eingecheckt): je Aufruf von `camera_update_47bfa0` eine Zeile mit QPC-Zeit, Flag Bit 0 in `cam+0xc` (Nachführmodus), Frame-Dauer `0x5bca48`, Mittel `0x5bca4c`, Zeitfaktor `0x869d50`, Kamerazentrum `cam+0x10/+0x14`, Schwerpunkt der Einheiten aus der Liste `cam->+8` `+0x18` (Position `+0x20/+0x24` je Einheit) und alle Einheitenpositionen.
- Tasten und Klicks zählen in Frames der Eingabeabfrage, nicht in Sekunden: im Menü laufen die Frames viel schneller als im Einsatz. Ein Klick vor dem Ende des Einsatzstarts (die Trupps laufen zuerst selbst ein) verpufft; Frame 5200 (etwa 82 s nach Prozessstart) trifft sicher. Das hat die ersten Läufe dieser Karte ungültig gemacht.

## Befunde

- Die Kamera zieht nicht nach. `camera_update_47bfa0` setzt bei gelöschtem Bit 0 in `cam+0xc` die Lage unmittelbar aus Kreisbahn und Zielversatz (`orbit_pos_47c790`, `orbit_target_offset_47bd50`); das Kamerazentrum `cam+0x10` ist der Schwerpunkt der Gruppe aus demselben Frame. Gemessen beim Marsch der 12 Trooper (Referenz-Build Frames 2394 bis 2528, Original 2424 bis 2565): Abstand Kamerazentrum zu Schwerpunkt 0,000 in jedem Frame, im Referenz-Build wie im Original.
- Der Nachführmodus (`camera_follow_step_47c050`, zeitbasiert über `frame_seconds_avg` und `[0x55c340]`) läuft nur beim Einsatzstart: 90 bis 95 Frames (rund 2 s), im Referenz-Build 91, im Original 90. Weder Gruppentasten (1/2/3, einfach und doppelt gedrückt) noch Leertaste (zentrieren, `0x62c`) schalten ihn ein.
- Marschgeschwindigkeit je Sekunde: Referenz-Build 5,93 Welteinheiten/s, Original 5,88; Bewegung aller Einheiten je 0,5 s im Marsch 44, 51, 49, 44 gegen 44, 50, 49, 48 (Bild "vergleich-bewegung-release-original").
- Gruppentaste 3 zweimal (Frame 7300 und 7310): Die gewählte Menge wechselt (Liste 12 auf 6 Einträge beim ersten Wechsel, danach ein Sprung der Liste auf die andere Gruppe) und die Trooper ordnen sich um: Bewegung in der Folgesekunde 18 gegen 18 Welteinheiten, danach Ruhe. Das Umordnen beim Wählen einer Gruppe ist also Verhalten des Originals (`formation_apply_492390`, `unitman_formation_place_492600`, im Original-Lauf ungeändert vorhanden), kein Fehler des Referenz-Builds.

## Der eine Unterschied: Frame-Dauer (#4020)

Das Original (und damit v0.3.2) bildet die Frame-Dauer aus der Differenz zweier float-Sekundenwerte seit Systemstart. Bei 34 Stunden Laufzeit liegt jeder Wert auf dem 7,8-ms-Raster (2^-7 s): im Original-Lauf 100 Prozent der Frames, Spitzen bei 15,6, 23,4 und 31,2 ms (Bild "frame-dauer-release-original"). Im Referenz-Build mit #4020 ist die Dauer die echte Millisekunden-Differenz. Das Raster wächst mit der Laufzeit: ab 36 Stunden 15,6 ms, ab 72 Stunden 31 ms, nach 28,6 Tagen 0,25 s. Der Zeitfaktor der Einheiten (`set_time_scale` `0x536630`, ganze Millisekunden durch 30) und die Nachführung der Kamera (Mittel der letzten drei Dauern) hängen daran. Bei der gemessenen Laufzeit von 34 Stunden und 40 fps ist der Einfluss auf die Marschgeschwindigkeit nicht messbar (5,93 gegen 5,88); bei langer Laufzeit oder hohen Bildraten trifft er stärker, darum gehört #4020 in den nächsten Release. Dass genau das die gemeldete Verzögerung ist, ist nicht belegt.

## Nicht geprüft

- Hohe Bildrate (100 fps und mehr): die Testklicks zählen Frames, bei kleiner Auflösung stimmen die Klickzeiten nicht mehr, ein Lauf kam nicht bis in den Einsatz. Eine Messung mit festem Zeitplan fehlt.
- Zeitauflösung des Systems: Das Original ruft `timeBeginPeriod` nie (Import nur `timeGetTime`). Auf dem Testrechner ist die Auflösung ohnehin fein (ein anderer Prozess fordert sie an; die Frame-Dauer liegt nicht auf dem 15,6-ms-Raster); auf einem Rechner ohne so einen Prozess springt die Dauer bei 60 fps zwischen 1 ms (Klemme) und 15,6 ms. Ungemessen, darum kein Eingriff.
- Spieler mit anderer Hardware: die Meldung bleibt ohne Rückfrage offen, ob Kamera oder Trupps anders aussehen als im Original.
