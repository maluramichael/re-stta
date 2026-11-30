# Setup und Launcher für Spieler (Stand 30.11.2026, #3243)

Ziel (#3243): Der Spieler installiert das Spiel normal von CD, legt mit unserem Setup re-stta darüber, die Original-Exe wird gesichert, an ihrer Stelle steht unsere Exe. Gespielt wird über einen Launcher mit Einstellungen. Deinstallieren holt alle Originaldateien zurück.

Grundlage ist Setup und Launcher des Community-Patches 0.2.0 (`stta-community-patch/src/patcher`, MIT, eigenes Repo, Doku dort in `docs/installer.md`). Übernommen nach `src/setup` und angepasst. Bauweise unverändert: C ohne C-Laufzeit, Subsystem 5.01, das Setup startet auch unter XP SP3.

## Spielordner nach der Installation

| Datei | Herkunft | Manifest |
|---|---|---|
| `StarshipTroopers.exe` | unser Starter `stta.exe` (`src/launcher`) | `B` (Original gesichert) |
| `StarshipTroopers.orig.exe` | Exe des Nvidia-Stands: bei 1.0 und 1.1 per Delta des Community-Patches erzeugt, bei Nvidia die vorhandene | `N` |
| `D3D.dll` | eigene D3D.dll (`src/d3d`) | `B` |
| `D3D_orig.dll` | D3D.dll des Nvidia-Stands, wie oben | `N` |
| `stta-re.dll`, `stta-re-locale.txt` | Nachbau und Zusatztexte | `N` |
| `restta-launcher.exe` | Kopie des Setups, ist im Spielordner der Launcher | `N` |
| `FONTS\...` (nur 1.0) | Schriften des Nvidia-Stands per Delta | `B` bzw. `N` |

- Alte Verknüpfungen auf `StarshipTroopers.exe` (Startmenü der CD-Installation) starten damit re-stta.
- `stta.exe` startet `StarshipTroopers.orig.exe`, wenn sie neben ihm liegt, sonst wie bisher `StarshipTroopers.exe` (Entwicklungsordner `D:/Games/stta/restta`). Liegt keine `.orig.exe` daneben und heißt der Starter selbst `StarshipTroopers.exe`, bricht er mit Meldung ab, statt sich selbst zu starten.
- Das Spiel läuft als `StarshipTroopers.orig.exe` (Test 30.11. 09:02, Kartenkommentar #3243). `tools/run.ps1 -Launcher StarshipTroopers.exe -Dir <ordner>` testet einen installierten Ordner und findet den Spielprozess unter beiden Namen.
- Icons: Nach dem Schreiben kopiert das Setup `RT_ICON` und `RT_GROUP_ICON` aus `StarshipTroopers.orig.exe` in den Starter (`copy_icon`, `UpdateResourceW`), das Spiel-Icon kommt so aus der Installation des Spielers und nie ins Repo. Kopfzeile, Verknüpfung und Apps-Eintrag nehmen es direkt aus der `.orig.exe`.
- Keine `dinput.dll`: Mit ihr laufen die drei Fixes des Community-Patches vor den re-stta-Hooks, `input_poll` (`0x533660`), `locale_get_string` und `cpu_measure_tsc_rate` blieben Original (Test 30.11. 08:58, `stta-re.log` meldet drei FEHLER). Maus-, Text- und Zeitfix hat der Nachbau selbst.

## Sicherung und Community-Patch

Sicherung und Manifest liegen wie beim Community-Patch in `sttafix-backup\files.txt` (Format von 0.1.0: `B <pfad>` gesichert, `N <pfad>` neu). Folge: Beide schließen sich aus. Das re-stta-Setup entfernt einen installierten Community-Patch vor der eigenen Installation (samt `dinput.dll`, `sttalauncher.exe` und dessen Apps-Eintrag). Das Setup des Community-Patches 0.2.0 entfernt umgekehrt alle re-stta-Dateien, lässt aber den Apps-Eintrag `re-stta` (Deinstallation zeigt dann auf eine fehlende Exe), eine re-stta-Verknüpfung sowie `stta-re.log` und `stta-d3d.log` stehen: Sein `core_undo` kennt nur den eigenen Eintrag und `sttafix.log`. Beheben lässt sich das nur in einer neuen Fassung des Community-Patches. Eigene Namen: Apps-Eintrag `HKCU\...\Uninstall\re-stta`, Einstellungen `HKCU\Software\re-stta`, Verknüpfung "Starship Troopers (re-stta)". Die Deinstallation löscht auch `stta-re.log` und `stta-d3d.log`.

Gegen doppelte Zieldateien prüft `core_install` vor dem Schreiben, ob jede Datei nur einmal vorkommt (sonst würde die Sicherung mit dem neuen Stand überschrieben). Test: `src/setup/test_patchcore.c` (ctest `patchcore`).

## Windows XP

Das Setup läuft unter XP (`check_xp.py` des Community-Patches: "XP ok"), die re-stta-Dateien nicht: `stta.exe`, `stta-re.dll` und `D3D.dll` importieren über die statische C-Laufzeit von VS 2022 `FlsAlloc`, `InitializeCriticalSectionEx` und weitere Vista-Funktionen (`check_xp.py`, 30.11.). Unter XP lehnt das Setup die Installation deshalb mit Hinweis auf den Community-Patch ab. Nicht auf dem XP-Testrechner getestet.

## Bauen

```sh
cmake --build build --config Release        # build/src/setup/Release/restta-setup.exe (rund 7 MB)
ctest --test-dir build -C Release           # re_tests und patchcore
```

Payload (`src/setup/CMakeLists.txt`, CMake erzeugt `payload.h` und `payload-<config>.rc`): `stta.exe` als `StarshipTroopers.exe`, `stta-re.dll`, `D3D.dll`, `stta-re-locale.txt` aus `RESTTA_SETUP_LOCALE` (Standard: Spielordner, erzeugt von `tools/gen_locale_extra.py`) und die Deltas aus `RESTTA_SETUP_DELTAS` (Standard: `stta-community-patch/build/package/data`, dort von `tools/build.ps1` erzeugt, nur lesen). `patch_table.h` (Hashes der Fassungen) ist eine Kopie aus dem Community-Patch und muss zu diesen Deltas passen. Versionsnummer: `-DRESTTA_VERSION=...`.

## Tests am 30.11.2026 (Build-Rechner, Windows 11)

Kopien der unveränderten Installationen `fresh10` und `fresh11` nach `D:/Games/stta/restta-inst10` und `restta-inst11`, dazu `DDraw.dll`, `D3DImm.dll`, `dgVoodoo.conf` aus `nvidia-dgv`. SHA256 aller Dateien vorher festgehalten, VirtualStore-Zweig `BTS` vorher exportiert.

| Test | Ergebnis |
|---|---|
| 1.0, `restta-setup /install ... /quiet /noshortcut` | Rückgabe 0, 11 Dateien, `StarshipTroopers.orig.exe` und `D3D_orig.dll` mit den Hashes des Nvidia-Stands (`e0a4c8ad...`, `47da4949...`), Apps-Eintrag mit Icon aus der `.orig.exe` |
| 1.0, Spiel über `StarshipTroopers.exe` (`tools/run.ps1 -Launcher StarshipTroopers.exe`) | Hauptmenü nach 20 s, `stta-re.log`: 3930 von 3940 Funktionen ersetzt, kein FEHLER |
| 1.0, `restta-launcher.exe /uninstall ... /quiet` | alle 7636 Dateien byte-gleich mit vorher außer `btlog.log` (schreibt das Spiel), Apps-Eintrag weg |
| 1.1 mit Community-Patch 0.2.0 (`sttafix-setup-0.2.0.exe /install`), dann `restta-setup /install` | entfernt erst 0.2.0 (`dinput.dll`, `sttalauncher.exe`, dessen Apps-Eintrag), installiert dann re-stta |
| 1.1, `restta-setup /install` zweimal (Weg jeder künftigen Aktualisierung) | Rückgabe 0 und 0, der zweite Lauf entfernt erst re-stta, die Sicherung bleibt die 1.1-Exe (`9681f204...`), Spiel bis ins Hauptmenü, 3930 von 3940 ersetzt |
| 1.1, Community-Patch 0.2.0 über re-stta | Rückgabe 0, re-stta-Dateien entfernt, übrig bleiben Apps-Eintrag `re-stta`, `stta-re.log`, `stta-d3d.log` (siehe oben, von Hand entfernt) |
| Setup-Fenster, Ordner `restta-inst11` | Anzeige "re-stta or the community patch is installed in this folder" |
| Launcher, Play (per `WM_COMMAND IDOK`) | Spiel läuft als `StarshipTroopers.orig.exe` bis ins Hauptmenü, 3930 von 3940 ersetzt, kein FEHLER |
| 1.1, Deinstallation über den Launcher | byte-gleich außer `btlog.log` und `interface\textures\tcache\*.txf` (legt das Spiel an) |
| VirtualStore `BTS` nach allen Tests | unverändert |
| 1.1, Setup 0.1.0 mit Icon-Kopie | Icon von `StarshipTroopers.exe` bildgleich mit dem der `.orig.exe`, Spiel bis ins Hauptmenü (3930 von 3940, kein FEHLER), Deinstallation byte-gleich bis auf Dateien des Spiels |

Bilder: `~/.claude/screenshots/re-stta/installer-*.png`.

**Nicht getestet:** Spielordner unter `C:\Program Files` mit UAC (runas-Weg wie in 0.2.0), Windows XP, Desktop-Verknüpfung über die Oberfläche (Code unverändert aus 0.2.0).

**Grenzen:**

- Windows 10/11: Das Spiel startet nur mit einem DirectDraw-Wrapper wie dgVoodoo2. Das Setup bringt keinen mit (wie 0.2.0), für die Tests lagen die Dateien von Hand im Ordner.
- Fehlermeldungen von `stta.exe` sind deutsch.
