# Was im Setup steckt, und der Umbau auf "nur die Dateien des Spielers" (#4031)

Anlass: Issue re-stta#4. Ein Katalog für Decomps und Ports listet nur Projekte, die kein urheberrechtlich geschütztes Spielmaterial ausliefern, und bemängelt die Deltas im Setup (Release v0.3.2). Dieser Text belegt, was die Setups enthalten (Stand 15.12.2026), und beschreibt den Umbau auf dem Branch `entwurf-4031-ohne-deltas`.

## Bestand: Release-Setups bis 0.3.2

Ressourcen von `restta-setup-0.3.2.exe` (8 564 224 Byte, von GitHub geladen, RCDATA gelesen; `work/peres.py` ist ein lokales Wegwerfskript):

| ID | Datei | Byte | Herkunft |
|---|---|---|---|
| 2000 | `StarshipTroopers.exe` | 131 584 | eigener Starter `stta.exe` (`src/launcher`) |
| 2001, 2002 | `stta-re.dll`, `D3D.dll` | 2 456 576, 428 032 | eigener Code |
| 2003, 2004 | Lizenz, Hinweis | 11 560, 563 | eigen |
| 2005 | `stta-re-locale.txt` | 1 804 | **74 Menütexte aus den Original-Exes 1.0/1.1**, über das Actions-Secret `RESTTA_LOCALE_B64` in den Build gelegt (`docs/locale.md`) |
| 2006 bis 2013 | acht Deltas `*.dlt` | zusammen 4 727 718 | **Differenzen** zwischen den Dateien von 1.0/1.1 und denen des Nvidia-Stands (siehe unten) |
| 2014 bis 2016 | `DDraw.dll`, `D3DImm.dll`, `dgVoodoo.conf` | 256 000, 208 384, 723 | dgVoodoo 2.87.6, unverändert, Weitergabe einzelner Komponenten erlaubt (Readme von dgVoodoo) |
| 1999 | Zeilenzuordnung für die Zusatztexte | 2 000 | Adressen, keine Texte |

Die Setups 0.1.0 (7,6 MB), 0.2.0 (Entwurf, 8,2 MB), 0.3.0 und 0.3.1 haben dieselbe Bauart (Deltas); die Zusatztexte kamen mit dem Secret ab 05.12.2026 in 0.3.0.

### Was ein Delta enthält

Format `STTADLT1` im bsdiff-Verfahren (`stta-community-patch/src/patcher/delta.h`): Steuerblöcke, "diff"-Bytes, die auf die Originaldatei addiert werden, und "extra"-Bytes, die unverändert in die neue Datei kopiert werden. Ohne die Originaldatei des Spielers ergibt ein Delta keine lauffähige Datei. Gemessen an den Deltas des Community-Patches 0.2.0 (`uv run` mit `struct`, 15.12.2026):

| Delta | Größe | Ziel | diff-Bytes ungleich 0 | extra-Bytes |
|---|---|---|---|---|
| `10-StarshipTroopers.exe` | 1 804 408 | 1 798 144 | 109 834 (6,1 %) | 7 858 |
| `11-StarshipTroopers.exe` | 1 801 480 | 1 798 144 | 92 790 (5,2 %) | 2 057 |
| `10-D3D.dll` / `11-D3D.dll` | 210 792 / 209 328 | 208 896 | 8 920 (4,5 %) / 2 267 (1,1 %) | 10 002 / 2 853 |
| `10-font.ppm`, `10-verdana.ppm` | 262 433, 387 773 | 262 229 | 1 337 (0,5 %), 2 360 (0,9 %) | 0, 2 758 |
| `10-Fonts_eng.b2d`, `10-Fonts_ger.b2d` | 24 303, 27 201 | 24 183, 26 241 | 10, 206 | 9, 621 |

Das Delta ist also überwiegend Nullbytes, enthält aber die Bytes, in denen sich der Nvidia-Stand von 1.0/1.1 unterscheidet (neuer Code des Nvidia-Patches in der Exe). "Baut die Retail-Dateien nach" ist damit überspitzt, "enthält abgeleitete Bytes der Originaldateien" stimmt.

## Bestand: Repo

Keine Spieldatei und kein Delta im Baum oder in der History (Dateinamen `*.dlt *.exe *.dll *.bin *.ppm *.b2d *.iso *.zip`, `locale.txt`, `LocaleData` über `git log --all --name-only` gesucht, keine Treffer). Deltas und dgVoodoo lädt `tools/build-setup.ps1` beim Bauen aus Releases (SHA256 geprüft). Im Repo stehen außerdem: Symbolnamen und Adressen (`symbols/`), Nachbauten der Funktionen (`src/re/game`), Spielbilder als Belege (`docs/images`, `docs/screenshots`) und kurze Spieltexte als Belege in den Docs.

## Umbau: nur die Dateien des Spielers

Entscheidung des Projektinhabers (15.12.2026): kein Original-Material im Setup, damit das Projekt gelistet wird. Das Setup nimmt nur noch den Nvidia-Stand des Spielers.

- **Deltas raus.** `RESTTA_SETUP_WITH_DELTAS` (CMake, Standard AUS): ohne sie fehlen die Deltas, die Zeilenzuordnung (RCDATA 1999) und die Zusatztexte im Setup, `RESTTA_WITH_DELTAS` ist nicht definiert und `patch_table.h` kennt nur den Nvidia-Stand (`src/setup/patch_table.h`, `setup.c`, `patchcore.h`). `build-setup.ps1` und `build.yml` laden keine Deltas mehr und brauchen das Secret nicht. Das Setup schrumpft von 8,56 MB auf 3,83 MB. Mit `-DRESTTA_SETUP_WITH_DELTAS=ON` baut man den alten Stand (nur für lokale Vergleiche, nicht zum Veröffentlichen).
- **Auslesen der Texte raus.** `locale_extract` (las die Zusatztexte aus der Exe des Spielers) und die Zuordnung (RCDATA 1999) sind gelöscht; das Setup liest nichts mehr aus Spieltexten.
- **Menütexte raus.** Die 74 Zeilen sind in `src/re/game/locale_own.h` eigene Formulierungen (Platzhalter stehen an den Stellen des Spiels, getestet in `tests/tests.cpp`, Mutationsprobe: Platzhalter einer Zeile entfernt, Test schlägt an). `locale_get_string` (`0x401730`) nimmt Text aus `LocaleData`, sonst eine vorhandene `stta-re-locale.txt` (nur für Entwickler), sonst den eigenen Text. Ohne diese Texte wäre das Optionsmenü unbeschriftet. Das ist Übersetzungsarbeit: die Wortwahl weicht vom Original ab, Spielstände und Dateien sind unberührt.
- **1.0 und 1.1.** Das Setup lehnt sie mit Rückgabe 2 ab, ohne etwas zu ändern. Meldung: "Install the official Nvidia patch (29.10.2001), then run this setup again." Der Spieler installiert den Nvidia-Patch selbst (bei 1.0 inklusive Schriften). Wo der Patch heute herunterzuladen ist, ist hier nicht geprüft und steht nicht im Setup.
- **Update einer re-stta-Installation.** Der alte Ablauf deinstalliert erst (Originale zurück, auch 1.0/1.1) und installiert neu. Ohne Deltas ginge das nicht mehr. Darum aktualisiert `core_update` (`patchcore.h`) an Ort und Stelle: Es prüft, dass `StarshipTroopers.orig.exe` und `D3D_orig.dll` die Nvidia-Dateien sind, überschreibt die Dateien des Setups, lässt Sicherung und Manifest stehen und trägt nur neue Dateien ein. Deinstallieren stellt danach wie vorher den Stand vor re-stta her. Gilt auch für Installationen der Setups 0.1.0 bis 0.3.2 (gleiches Manifest).
- **Community-Patch.** Das Setup braucht ihn nicht mehr. Ist er installiert (Manifest, aber keine `StarshipTroopers.orig.exe`), prüft das Setup zuerst die Sicherung des Patches (`core_undo_leads_to_nvidia`): Ist die gesicherte `StarshipTroopers.exe` oder `D3D.dll` nicht der Nvidia-Stand (der Patch lag über 1.0/1.1), lehnt es ab und ändert nichts, sonst entfernt es ihn wie bisher (`core_undo`) und installiert frisch. Das Manifest und die Sicherung des Community-Patches haben dasselbe Format und denselben Ort (`sttafix-backup/files.txt`, `stta-community-patch/src/patcher/patchcore.h`).

### Geprüft am Prototyp (15.12.2026, Kopien in `D:/Games/stta`)

- Setup gebaut: 3 834 880 Byte, Ressourcen nur `stta.exe`, `stta-re.dll`, `D3D.dll`, Lizenz, Hinweis, dgVoodoo (`work/peres.py`). 9 von 9 Tests des Projekts bleiben grün (`re_tests` mit dem neuen Textest).
- 1.1-Kopie: `/install /quiet` endet mit 2, Meldung wie oben, keine Datei geändert.
- Nvidia-Kopie ohne `dinput.dll`: Rückgabe 0, `stta-image.bin` und `stta-d3d-image.bin` erzeugt, Launcher speichert die Videowerte, Spiel startet ins Hauptmenü (3930 von 3940 Funktionen ersetzt), Optionsmenü mit eigenen Beschriftungen (Bild `4031-nvidia-eigene-texte-30s.png`; ohne die Texte ist es leer: `4031-nvidia-ohne-deltas-30s.png`).
- Update über die vorige Installation (Nvidia-Kopie und eine Kopie aus einem Setup mit Deltas): Rückgabe 0, Sicherung unverändert, Manifest ohne doppelte Zeilen für die Images, Hauptmenü und Trainingseinsatz laufen (`update-hauptmenue.png`, `update-einsatz.png`). Test in `src/setup/test_patchcore.c` (`core_update`, doppelter Lauf, fremde Original-Exe abgelehnt).
- Community-Patch nachgestellt (Manifest ohne `.orig`, Platzhalter-`dinput.dll`): auf einer Nvidia-Kopie wird er entfernt und frisch installiert (Rückgabe 0); auf einer 1.1-Kopie mit gesicherter 1.1-Exe lehnt das Setup mit 2 ab, Exe, `dinput.dll` und Sicherung bleiben (Test auch in `test_patchcore.c`).
- Nicht geprüft: echter Community-Patch, XP, echter Mausklick im Launcher, die CI.

## Folgen

- **Spieler mit 1.0 oder 1.1** müssen den Nvidia-Patch vorher selbst einspielen. Das ist die größte Einbuße. Alle Adressen des Nachbaus gelten nur im Nvidia-Stand, ein Setup für 1.0/1.1 ohne Deltas gibt es nicht.
- **Alte Release-Dateien** (0.1.0 bis 0.3.2) enthalten die Deltas und das Secret-Textfile weiter. Löschen oder Ändern von Release-Dateien ist Entscheidung des Projektinhabers und nicht geschehen. Der Katalog verlangt "repo and release assets": ohne Austausch der alten Setups ist die Bedingung nicht erfüllt.
- **0.3.3** kann das Setup ohne Deltas bekommen. Dann liegt der Branch vor dem Tag auf master.
- **Federation War:** Mods ersetzen nur `stta-re.dll` und `D3D.dll`; die Dateinamen und Exporte bleiben (`tests/test_mod_interface.py` läuft auf dem Branch grün zu halten, Prüfung beim Zusammenführen).
